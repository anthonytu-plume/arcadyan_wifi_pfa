/*
* <:copyright-BRCM:2025:DUAL/GPL:standard
*
*    Copyright (c) 2025 Broadcom
*    All Rights Reserved
*
* Unless you and Broadcom execute a separate written software license
* agreement governing use of this software, this software is licensed
* to you under the terms of the GNU General Public License version 2
* (the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
* with the following added to such license:
*
*    As a special exception, the copyright holders of this software give
*    you permission to link this software with independent modules, and
*    to copy and distribute the resulting executable under terms of your
*    choice, provided that you also meet, for each linked independent
*    module, the terms and conditions of the license of that module.
*    An independent module is a module which is not derived from this
*    software.  The special exception does not apply to any modifications
*    of the software.
*
* Not withstanding the above, under no circumstances may you combine
* this software in any way with any other Broadcom software provided
* under a license other than the GPL, without Broadcom's express prior
* written consent.
*
:>
*/

#define pr_fmt(_fmt)	"[%s:mmc] %s: " _fmt, KBUILD_MODNAME, __func__

#include <linux/types.h>
#include <linux/module.h>
#include <linux/mmc/mmc.h>
#include <linux/mmc/card.h>
#include <linux/mmc/host.h>
#include <linux/blkdev.h>

#include "tiny_kcore_storage.h"

#define TKCORE_MMC_NUM_RW_BLOCKS	(128)

/**
 * struct tkcore_mmc_info - info for access to MMC card
 *
 * @proxy: instance for direct mmc access.
 * @block_data: intermediate buffer for sector alignment.
 */
struct tkcore_mmc_info {
	struct mmc_direct_proxy *proxy;
	u8 *block_data;
};

static struct tkcore_mmc_info mmci;
static bool mmc_storage_setup;

/**
 * tkcore_mmc_devname is module parameter that holds the name of the mmc
 * partition block device to be used to store the core dump information.
 * It must be set by userspace, eg. upon uevent when the device is added
 * to the system.
 */
static char tkcore_mmc_devname[20];

/**
 * tkcore_set_mmc_devname() - module parameter set callback
 *
 * @v: new value provided by userspace.
 * @kp: module parameter to be modified.
 */
static int tkcore_set_mmc_devname(const char *v, const struct kernel_param *kp)
{
	struct kernel_param kp_tmp = *kp;
	char devpath[30];
	struct block_device *part;
	struct mmc_direct_proxy *proxy;
	int err;

	/* only handle parameter change if MMC storage setup */
	if (!mmc_storage_setup)
		return -EINVAL;

	/* first see if we pass default string validation */
	err = param_set_copystring(v, &kp_tmp);
	if (err < 0)
		return err;

	/*
	 * expect module parameter to be set to mmc partition block device
	 * so mmcblkXpY.
	 */
	snprintf(devpath, sizeof(devpath), "/dev/%s", strim(tkcore_mmc_devname));
	proxy = mmc_direct_proxy_setup(devpath, 0, 0);
	if (IS_ERR(proxy))
		return PTR_ERR(proxy);

	mmci.proxy = proxy;
	part = proxy->bdev;

	mmci.block_data = kzalloc(proxy->blksz, GFP_KERNEL);
	if (!mmci.block_data) {
		err = -ENOMEM;
		goto fail;
	}

	err = tkcore_setup(proxy->bdev->bd_meta_info->volname,
			   proxy->blksz * proxy->maxblk, true);
	if (err < 0)
		goto fail;

	pr_info("using %pg (%s) for coredump storage\n", part,
		(char*)part->bd_meta_info->volname);
	param_set_copystring(v, kp);
	return 0;

fail:
	kfree(mmci.block_data);
	memset(&mmci, 0, sizeof(mmci));
	mmc_direct_proxy_release(proxy);
	return err;
}

static const struct kernel_param_ops mmc_devname_ops = {
	.set = tkcore_set_mmc_devname,
	.get = param_get_string,
};

static const struct kparam_string __param_string_mmcdev	= {
	sizeof(tkcore_mmc_devname), tkcore_mmc_devname
};
__module_param_call(MODULE_PARAM_PREFIX, mmcdev, &mmc_devname_ops,
	.str = &__param_string_mmcdev, 0600, -1, 0);
__MODULE_PARM_TYPE(name, "string");
MODULE_PARM_DESC(mmcdev, "MMC block device name to store coredump");

/**
 * tkcore_mmc_ready() - storage ready for storing dump info
 */
bool tkcore_mmc_ready(void)
{
	return mmci.proxy ? true : false;
}

/**
 * tkcore_print_mmc_info() - print block device and volume name
 */
void tkcore_print_mmc_info(void)
{
	pr_cont("%pg (%s)\n", mmci.proxy->bdev,
		mmci.proxy->bdev->bd_meta_info->volname);
}

/**
 * tkcore_mmc_write() - write operation to MMC card
 *
 * @to: byte offset to write to.
 * @len: number of bytes to write.
 * @retlen: number of bytes written.
 * @buf: data buffer containing the bytes to be written.
 */
int tkcore_mmc_write(loff_t to, size_t len, size_t *retlen, const u8 *buf)
{
	u64 block_to = to;
	loff_t blocks, remain;
	size_t copy_len;
	int err;

	/* all writes must start on block_size boundary */
	if (WARN_ON(do_div(block_to, mmci.proxy->blksz)))
		return -EINVAL;

	err = 0;
	*retlen = 0;

	blocks = len / mmci.proxy->blksz;
	remain = len % mmci.proxy->blksz;

	pr_debug("to %llu blocks %llu remain %llu\n", block_to, blocks, remain);
	if (blocks) {
		if (mmci.proxy->maxblk <= block_to + blocks) {
			blocks = mmci.proxy->maxblk - block_to;
			err = remain ? -ENOSPC : 0;
			remain = 0;
		}
		mmc_panic_write(mmci.proxy, buf, mmci.proxy->blksz,
			block_to, blocks);
		block_to += blocks;
		copy_len = mmci.proxy->blksz * blocks;
		buf += copy_len;
		len -= copy_len;
		*retlen += copy_len;
	}

	if (remain) {
		if (mmci.proxy->maxblk <= block_to)
			return -ENOSPC;
		memset(mmci.block_data, 0, mmci.proxy->blksz);
		memcpy(mmci.block_data, buf, remain);
		mmc_panic_write(mmci.proxy, mmci.block_data,
			mmci.proxy->blksz, block_to, 1);
		*retlen += remain;
	}
	return err;
}

/**
 * tkcore_mmc_read() - read operation from MMC card
 *
 * @from: bytes offset to start reading from.
 * @len: number of bytes to read.
 * @retlen: number of bytes read from card.
 * @buf: buffer to be filled with read bytes.
 */
int tkcore_mmc_read(loff_t from, size_t len, size_t *retlen, u8 *buf)
{
	u64 block_from = from;
	loff_t from_skip;
	loff_t blocks, remain;
	size_t copy_len;

	from_skip = do_div(block_from, mmci.proxy->blksz);

	*retlen = 0;

	pr_debug("from %llu len %zu skip %llu block_from %llu\n", from, len,
		from_skip, block_from);

	/* @from byte offset on block_size boundary? */
	if (from_skip) {
		if (mmci.proxy->maxblk <= block_from)
			return -EIO;
		mmc_direct_read(mmci.proxy, mmci.block_data, mmci.proxy->blksz,
			block_from, 1);
		copy_len = min_t(size_t, len, mmci.proxy->blksz - from_skip);
		memcpy(buf, mmci.block_data + from_skip, copy_len);

		*retlen += copy_len;
		len -= copy_len;
		/* requested length read? */
		if (!len)
			return 0;
		block_from++;
		buf += copy_len;
	}

	blocks = len / mmci.proxy->blksz;
	remain = len % mmci.proxy->blksz;

	pr_debug("blocks %llu remain %llu\n", blocks, remain);
	if (blocks) {
		if (mmci.proxy->maxblk <= block_from + blocks) {
			blocks = mmci.proxy->maxblk - block_from;
			remain = 0;
		}
		mmc_direct_read(mmci.proxy, buf, mmci.proxy->blksz,
			block_from, blocks);
		block_from += blocks;
		copy_len = mmci.proxy->blksz * blocks;
		buf += copy_len;
		len -= copy_len;
		*retlen += copy_len;
	}

	if (remain) {
		if (mmci.proxy->maxblk <= block_from)
			return -EIO;
		mmc_direct_read(mmci.proxy, mmci.block_data, mmci.proxy->blksz,
			block_from, 1);
		memcpy(buf, mmci.block_data, remain);
		*retlen += remain;
	}
	return 0;
}

static const struct tkcore_storage_ops mmc_ops = {
	.ready = tkcore_mmc_ready,
	.print_info = tkcore_print_mmc_info,
	.write = tkcore_mmc_write,
	.read = tkcore_mmc_read,
};

/**
 * tkcore_mmc_setup() - initial step if any
 *
 * @volname: volume name of the storage to use.
 */
void tkcore_mmc_setup(struct tkcore_storage_info *tsi, const char *volname)
{
	tsi->blocksize = (TKCORE_MMC_NUM_RW_BLOCKS * 512);
	tsi->ops = &mmc_ops;
	mmc_storage_setup = true;
	pr_debug("done\n");
}
