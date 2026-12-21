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

#define pr_fmt(_fmt)	"[%s:mtd] %s: " _fmt, KBUILD_MODNAME, __func__

#include <linux/types.h>
#include <linux/module.h>
#include <linux/mtd/mtd.h>

#include "tiny_kcore_storage.h"

static int tkcore_mtddev = -1;
module_param_named(mtddev, tkcore_mtddev, int, 0400);
MODULE_PARM_DESC(mtddev, "index of the MTD device to store coredump");

static const char *storage_volname;
static struct mtd_info *mtdi;

/**
 * tkcore_mtd_match() - given MTD can be used as name matches
 * @mtd: MTD partition to verify
 */
static bool tkcore_mtd_match(struct mtd_info *mtd)
{
	static const char crash_mtd[] = "crashdump";

	if (!strncmp(mtd->name, storage_volname, TKCORE_VOLNAME_SIZE))
		return true;

	/* if MTD_OOPS is disabled we may try to claim "crashdump" partition */
	if (IS_ENABLED(CONFIG_MTD_OOPS))
		return false;

	if (!strncmp(mtd->name, crash_mtd, sizeof(crash_mtd))) {
		return true;
	}

	return false;
}

/**
 * tkcore_mtd_add() - notifier called by MTD subsystem when MTD partition becomes available
 * @mtd: newly available MTD partition
 *
 * When MTD partition is to be used for coredump register tkcore_panic_callback(). It also
 * issues a warning when the MTD partition is not empty.
 */
static void tkcore_mtd_add(struct mtd_info *mtd)
{
	if (!tkcore_mtd_match(mtd))
		return;

	mtdi = mtd;
	if (tkcore_setup(mtd->name, mtd->size, false) < 0)
		goto fail;

	pr_info("using mtd%d (%s) for coredump storage\n", mtd->index, mtd->name);
	tkcore_mtddev = mtd->index;
	return;

fail:
	mtdi = NULL;
}

/**
 * tkcore_mtd_remove() - notifier called by MTD subsystem when MTD partition is removed
 * @mtd: removed MTD partition
 *
 * When MTD partition is to be used for coredump unregister tkcore_panic_callback().
 */
static void tkcore_mtd_remove(struct mtd_info *mtd)
{
	if (mtd->index != tkcore_mtddev)
		return;

	tkcore_teardown();
	mtdi = NULL;
}

static struct mtd_notifier tkcore_mtd_notifier = {
	.add	= tkcore_mtd_add,
	.remove	= tkcore_mtd_remove,
};

bool tkcore_mtd_ready(void)
{
	return mtdi ? true : false;
}

void tkcore_print_mtd_info(void)
{
	pr_cont("mtd%d (%s)\n",	mtdi->index, mtdi->name);
}

int tkcore_mtd_write(loff_t to, size_t len, size_t *retlen, const u8 *buf)
{
	return mtd_panic_write(mtdi, to, len, retlen, buf);
}

int tkcore_mtd_read(loff_t from, size_t len, size_t *retlen, u8 *buf)
{
	return mtd_read(mtdi, from, len, retlen, buf);
}

static const struct tkcore_storage_ops mtd_ops = {
	.ready = tkcore_mtd_ready,
	.print_info = tkcore_print_mtd_info,
	.write = tkcore_mtd_write,
	.read = tkcore_mtd_read,
};

/**
 * tkcore_mtd_setup() - initial step if any
 *
 * @volname: volume name of the storage to use.
 */
void tkcore_mtd_setup(struct tkcore_storage_info *tsi, const char *volname)
{
	tkcore_mtddev = -1;
	storage_volname = volname;
	tsi->blocksize = (PAGE_SIZE * 16);
	tsi->ops = &mtd_ops;
	register_mtd_user(&tkcore_mtd_notifier);
	pr_debug("done\n");
}
