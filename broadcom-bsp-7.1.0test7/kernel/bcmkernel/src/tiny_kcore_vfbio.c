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
#define DEBUG
#define pr_fmt(_fmt)	"[%s:vfbio] %s: " _fmt, KBUILD_MODNAME, __func__

#include <linux/types.h>
#include <linux/module.h>
#include <linux/blkdev.h>
#include <linux/fs.h>
#include <vfbio.h>

#include "tiny_kcore_storage.h"

#define TKCORE_VFBIO_NUM_RW_BLOCKS	(128)

/**
 * struct tkcore_vfbio_info - info for access to vfbio block device
 *
 * @bdev: opened block device partition.
 * @file: file handle kept for kernel_read() at init time.
 * @block_data: intermediate buffer for block alignment of tail writes.
 * @blksz: logical block size in bytes.
 * @n_blks: total number of logical blocks on the device.
 */
struct tkcore_vfbio_info {
	struct block_device	*bdev;
	struct file		*file;
	u8			*block_data;
	u32			 blksz;
	u32			 n_blks;
};

static struct tkcore_vfbio_info vfbi;
static struct tkcore_storage_info *vfbi_tsi;
static bool vfbio_storage_setup;

/**
 * tkcore_vfbio_devname is a module parameter holding the name of the vfbio
 * partition block device used to store the core dump. It must be set by
 * userspace upon device discovery, e.g. vfbiodev=vfbio0p3.
 */
static char tkcore_vfbio_devname[20];

/**
 * tkcore_set_vfbio_devname() - module parameter set callback
 *
 * @v: new value provided by userspace.
 * @kp: module parameter to be modified.
 */
static int tkcore_set_vfbio_devname(const char *v, const struct kernel_param *kp)
{
	struct kernel_param kp_tmp = *kp;
	char devpath[30];
	struct file *file;
	struct block_device *bdev;
	u32 blksz, n_blks;
	int err;

	/* only handle parameter change if vfbio storage was selected */
	if (!vfbio_storage_setup)
		return -EINVAL;

	/* first see if we pass default string validation */
	err = param_set_copystring(v, &kp_tmp);
	if (err < 0)
		return err;

	snprintf(devpath, sizeof(devpath), "/dev/%s", strim(tkcore_vfbio_devname));
	file = filp_open(devpath, O_RDWR, 0);
	if (IS_ERR(file))
		return PTR_ERR(file);

	if (!S_ISBLK(file_inode(file)->i_mode)) {
		err = -ENOTBLK;
		goto fail;
	}

	bdev = I_BDEV(file->f_mapping->host);
	blksz = bdev_logical_block_size(bdev);
	n_blks = (u32)(get_capacity(bdev->bd_disk) / (blksz >> SECTOR_SHIFT));

	vfbi.block_data = kzalloc(blksz, GFP_KERNEL);
	if (!vfbi.block_data) {
		err = -ENOMEM;
		goto fail;
	}

	vfbi.bdev = bdev;
	vfbi.file = file;
	vfbi.blksz = blksz;
	vfbi.n_blks = n_blks;

	vfbi_tsi->blocksize = TKCORE_VFBIO_NUM_RW_BLOCKS * blksz;

	err = tkcore_setup(bdev->bd_disk->disk_name, (size_t)blksz * n_blks,
			   true);
	if (err < 0)
		goto fail;

	pr_info("using %pg for coredump storage\n", bdev);
	param_set_copystring(v, kp);
	return 0;

fail:
	kfree(vfbi.block_data);
	memset(&vfbi, 0, sizeof(vfbi));
	filp_close(file, NULL);
	return err;
}

static const struct kernel_param_ops vfbio_devname_ops = {
	.set = tkcore_set_vfbio_devname,
	.get = param_get_string,
};

static const struct kparam_string __param_string_vfbiodev	= {
	sizeof(tkcore_vfbio_devname), tkcore_vfbio_devname
};
__module_param_call(MODULE_PARAM_PREFIX, vfbiodev, &vfbio_devname_ops,
	.str = &__param_string_vfbiodev, 0600, -1, 0);
__MODULE_PARM_TYPE(name, "string");
MODULE_PARM_DESC(vfbiodev, "vfbio block device name to store coredump");

/**
 * tkcore_vfbio_ready() - storage ready for storing dump info
 */
bool tkcore_vfbio_ready(void)
{
	return vfbi.bdev != NULL;
}

/**
 * tkcore_print_vfbio_info() - print block device geometry
 */
void tkcore_print_vfbio_info(void)
{
	pr_cont("%s (%u blks x %u)\n", vfbi.bdev->bd_disk->disk_name,
		vfbi.n_blks, vfbi.blksz);
}

/**
 * tkcore_vfbio_write() - write operation to vfbio block device
 *
 * Must only be called from panic context with a single CPU running.
 *
 * @to: byte offset to write to (must be blksz-aligned).
 * @len: number of bytes to write.
 * @retlen: number of bytes written.
 * @buf: data buffer containing the bytes to be written.
 */
int tkcore_vfbio_write(loff_t to, size_t len, size_t *retlen, const u8 *buf)
{
	u64 block_to = to;
	u32 start_blk, n_blks_write, remain;
	size_t copy_len;
	int err = 0, ret;

	/* all writes must start on blksz boundary */
	if (WARN_ON(do_div(block_to, vfbi.blksz)))
		return -EINVAL;

	start_blk = (u32)block_to;
	n_blks_write = len / vfbi.blksz;
	remain = len % vfbi.blksz;

	*retlen = 0;

	pr_debug("start_blk %u n_blks %u remain %u\n",
		 start_blk, n_blks_write, remain);

	if (n_blks_write) {
		if (vfbi.n_blks <= start_blk + n_blks_write) {
			n_blks_write = vfbi.n_blks - start_blk;
			err = remain ? -ENOSPC : 0;
			remain = 0;
		}
		ret = vfbio_crash_write(vfbi.bdev, start_blk, (void *)buf,
					n_blks_write);
		if (ret < 0)
			return ret;
		start_blk += n_blks_write;
		copy_len = (size_t)n_blks_write * vfbi.blksz;
		buf += copy_len;
		*retlen += copy_len;
	}

	if (remain) {
		if (vfbi.n_blks <= start_blk)
			return -ENOSPC;
		memset(vfbi.block_data, 0, vfbi.blksz);
		memcpy(vfbi.block_data, buf, remain);
		ret = vfbio_crash_write(vfbi.bdev, start_blk, vfbi.block_data,
					1);
		if (ret < 0)
			return ret;
		*retlen += remain;
	}

	return err;
}

/**
 * tkcore_vfbio_read() - read operation from vfbio block device
 *
 * Only called at normal init time (tkcore_setup() header read).
 *
 * @from: byte offset to start reading from.
 * @len: number of bytes to read.
 * @retlen: number of bytes read.
 * @buf: buffer to fill with read bytes.
 */
int tkcore_vfbio_read(loff_t from, size_t len, size_t *retlen, u8 *buf)
{
	loff_t from_pos = from;
	ssize_t ret;

	ret = kernel_read(vfbi.file, buf, len, &from_pos);
	if (ret < 0)
		return (int)ret;
	*retlen = (size_t)ret;
	return 0;
}

static const struct tkcore_storage_ops vfbio_ops = {
	.ready      = tkcore_vfbio_ready,
	.print_info = tkcore_print_vfbio_info,
	.write      = tkcore_vfbio_write,
	.read       = tkcore_vfbio_read,
};

/**
 * tkcore_vfbio_setup() - initial setup for vfbio storage backend
 *
 * @tsi: storage info to populate.
 * @volname: volume name (unused; disk name obtained from bdev at param time).
 */
void tkcore_vfbio_setup(struct tkcore_storage_info *tsi, const char *volname)
{
	vfbi_tsi = tsi;
	tsi->blocksize = TKCORE_VFBIO_NUM_RW_BLOCKS * 512;
	tsi->ops = &vfbio_ops;
	vfbio_storage_setup = true;
	pr_debug("done\n");
}
