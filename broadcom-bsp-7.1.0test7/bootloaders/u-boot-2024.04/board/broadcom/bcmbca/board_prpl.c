// SPDX-License-Identifier: GPL-2.0+
// Copyright 2026 Broadcom Ltd.
#include <linux/kernel.h>
#include <ubi_uboot.h>
#include <version.h>
#include <prpl/prpl_boot.h>
#include <bootcount.h>
#include "bca_common.h"
#include "tpl_params.h"
#include "tpl_common.h"
#include "spl_env.h"
#include "bca_sdk.h"
#include "bca_common.h"
#include "board_prpl.h"
#include "boot_flash.h"
#include "early_abort.h"

#define DEFAULT_BOOTCOUNT_BOOTLIMIT 2

#if defined(CONFIG_SPL_BUILD)
#if defined(CONFIG_TPL_BUILD)
static char *imgdev_name;

static int get_force_inactive(void)
{
	// if early abort selected the fallback/failover image
	if (tplparams->early_flags & SPL_EA_IMAGE_FB)
		return 1;
#if defined(CONFIG_BCMBCA_MISC_IO)
	u32 *force_inactive = bcmbca_get_ioreg("force-inactive");

	if (force_inactive)
		return readl(force_inactive);
#endif
	return 0;
}

static int get_failover(void)
{
	char *failover = find_spl_env_val(tplparams->environment, "failover");

	if (failover && strcmp(failover, "1") == 0)
		return 1;
	return 0;
}
static int get_bootcount_fail_count(void)
{
	if (get_failover()) {
		if (IS_ENABLED(CONFIG_DM_BOOTCOUNT))
			return bootcount_load();
	}
	return 0;
}

static int get_volume_id_by_media(int media, char *volume_name)
{
	int vol_id = -1;
	bcaspl_part_info info;

	printf("volume [%s]\n", volume_name);

	switch (media) {
	case NAND_MEDIA:
		tpl_get_ubi_info(&info);
		vol_id = ubispl_get_id_by_volume(&info.ubi_info, volume_name);
		printf("fit_vol_id %s %d\n", volume_name, vol_id);
		break;
	case MMC_MEDIA:
		struct blk_desc *desc;
		struct disk_partition info;
		int ret;

		ret = blk_get_device_by_str("mmc", "0", &desc);
		if (ret >= 0) {
			vol_id = part_get_info_by_name(desc, volume_name, &info);
			printf("fit_vol_id %s %d\n", volume_name, vol_id);
		}
		break;
	default:
		vol_id = -1;
		break;
	}
	return vol_id;
}

int get_fit_load_vol_id_by_name(bcaspl_part_info *info, struct bcasdk_ctx *sdk_ctx)
{
	int fit_vol_id = -1;
	unsigned long iargs[4];
	char units[4];
	int n, media;
	int bootcount_bootlimit = DEFAULT_BOOTCOUNT_BOOTLIMIT;

#if defined(CONFIG_BOOTCOUNT_BOOTLIMIT)
	bootcount_bootlimit = CONFIG_BOOTCOUNT_BOOTLIMIT;
#endif

	n = parse_env_string_plus_nums(find_spl_env_val
				       (tplparams->environment, "IMAGE"), &imgdev_name,
				       4, iargs, units);

	if (n > 0) {
		if (strcmp(imgdev_name, "NAND") == 0)
			media = NAND_MEDIA;
		else if (strcmp(imgdev_name, "EMMC") == 0)
			media = MMC_MEDIA;
	}
	if (!get_force_inactive() &&
	    (get_bootcount_fail_count() > bootcount_bootlimit * 2)) {
		//Turn on EOW LED
	}
	if (get_force_inactive() || get_bootcount_fail_count() > bootcount_bootlimit) {
		sdk_ctx->active_image = PRPL_INACTIVE_IMGIDX;
		fit_vol_id = get_volume_id_by_media(media, UBOOT_INACTIVE);

		/* uboot-inactive found, return fit_vol_id immediately */
		if (fit_vol_id >= 0)
			return fit_vol_id;

	} else {
		sdk_ctx->active_image = PRPL_ACTIVE_IMGIDX;
		fit_vol_id = get_volume_id_by_media(media, UBOOT_ACTIVE);

		/* If uboot-active was found, use it, otherwise return
		 * with invalid fit_vol_id to try legacy boot logic
		 */
		return fit_vol_id;
	}

	/* uboot_inactive was not found, try to boot from bootfs1 or bootfs2 */
	if (fit_vol_id < 0) {
		sdk_ctx->active_image = ACTIVE_IMGIDX_1;
		fit_vol_id = get_volume_id_by_media(media, BOOTFS1);
	}

	if (fit_vol_id < 0) {
		sdk_ctx->active_image = ACTIVE_IMGIDX_2;
		fit_vol_id = get_volume_id_by_media(media, BOOTFS2);
	}

	return fit_vol_id;
}
#endif
#else
#define DM_OFFSET_SECTORS 16
#define SECTOR_SIZE_BYTES 512
/*
 * Generates the dm-linear bootargs string.
 *
 * partition_path: e.g., "/dev/mmcblk0p4"
 * part_size_bytes: Total size of the physical partition in bytes
 * out_buf: Buffer to write the resulting string into
 * out_size: Size of the output buffer
 *
 * Returns 0 on success, or -1 if the buffer is too small or partition is invalid.
 */
int generate_dm_bootargs(const char *partition_path, u64 part_size_bytes,
			 char *out_buf, size_t out_size)
{
	u64 part_size_sectors;
	u64 mapping_size_sectors;
	int written;

	if (!partition_path || !out_buf || out_size == 0)
		return -1;

	part_size_sectors = part_size_bytes / SECTOR_SIZE_BYTES;

	if (part_size_sectors <= DM_OFFSET_SECTORS)
		return -1;

	mapping_size_sectors = part_size_sectors - DM_OFFSET_SECTORS;
	written = snprintf(out_buf, out_size,
			   " dm-mod.waitfor=%s dm-mod.create=\"lroot,,,ro,0 %llu linear %s %d\" root=/dev/dm-0 ro rootwait",
			   partition_path,
			   (unsigned long long)mapping_size_sectors,
			   partition_path,
			   DM_OFFSET_SECTORS);

	if (written < 0 || (size_t)written >= out_size)
		return -1;

	return 0;
}

char *get_prpl_rootfs_opts(void)
{
	char cmd[128];
	u64 rootfs_size = 0; /* Changed from ulong to u64 to match pointers */
	int rootfs_pnum = 0;
	char *rootfs_opts = NULL;
	int booted_bank;
	int ret = 0;

	booted_bank = prpl_get_booted_bank();
	if (booted_bank < 0) {
		printf("%s: ERROR: Failed to retrieve the booted bank in U-Boot's device tree\n",  __func__);
		ret = -1;
		goto out;
	}

	sprintf(cmd, "rootfs-%s", booted_bank == 0 ? PRPL_ACTIVE_STR : PRPL_INACTIVE_STR);

#if defined(CONFIG_BCMBCA_VFBIO)
	/* add vflash rootfs logic */
	(void)rootfs_pnum;
#else
	if (strcasecmp_image_media(FLASH_DEV_STR_NAND) == 0) {
		ret = nand_get_vol_info(cmd, &rootfs_pnum, &rootfs_size);
		if (!ret)
			sprintf(cmd, "/dev/ubiblock0_%d", rootfs_pnum);
	} else if (strcasecmp_image_media(FLASH_DEV_STR_EMMC) == 0) {
		ret = emmc_get_vol_info(cmd, &rootfs_pnum, &rootfs_size);
		if (!ret)
			sprintf(cmd, "/dev/mmcblk0p%d", rootfs_pnum);
	}
	else
		printf("ERROR: Unknown or unsupported boot media.\n");
#endif

	if (rootfs_size > 0 && !ret) {
		/* Generate dm-linear rootfs_opts */
		rootfs_opts = malloc(1024);
		if (!rootfs_opts) {
			printf("Failed to allocate memory for prpl rootfs_opts!\n");
			return rootfs_opts;
		}
		memset(rootfs_opts, 0, 1024);

		/*
		 * If no ramdisk is detected then create rootfs bootargs for
		 * mounting FIT wrapped prpl rootfs without ramdisk
		 * This code will be dropped when ramdisk is fully working
		 */
		if (!(images.initrd_start && images.initrd_end))
			generate_dm_bootargs(cmd, rootfs_size, rootfs_opts, 1024);
	} else {
		printf("Error! Unable to determine rootfs partition for bank %d\n", booted_bank);
	}

out:
	return rootfs_opts;
}

int prpl_load_uboot(u32 addr)
{
	int booted_bank;
	char part_name[32];

	booted_bank = prpl_get_booted_bank();
	/*
	 * fallback to active.  This is for the first time board boots up
	 * before gpt is written
	 */
	if (booted_bank < 0)
		booted_bank = 0;

	snprintf(part_name, sizeof(part_name), "u-boot-%s", booted_bank == 0 ? "active" : "inactive");

	return load_fit_raw(part_name, addr);
}

int prpl_boot_linux_img(int flag, int argc, char *const argv[])
{
	char cmd[256];
	const void *fdt = gd->fdt_blob;
	char *board_id  = NULL;
	int off, ret = CMD_RET_FAILURE;

	if (fdt_getprop_u32_default(fdt, "/chosen", "safemode", 0)) {
		printf("Booting to Linux disabled in safe mode!!\n");
		return CMD_RET_FAILURE;
	}

	if (argc > 2)
		return CMD_RET_FAILURE;

	if (argc == 2)
		board_id = argv[2];

	off = snprintf(cmd, sizeof(cmd), "bootprpl ");
	if (off < 0)
		return CMD_RET_FAILURE;

	ret = get_img_linux_boot_config(NULL, board_id, &cmd[off], sizeof(cmd) - off);
	if (ret == 0) {
		ret = run_command(cmd, 0);
	} else {
		printf("ERROR: Failed to get linux boot config %d!\n", ret);
		ret = CMD_RET_FAILURE;
	}

	return ret;
}
#endif
