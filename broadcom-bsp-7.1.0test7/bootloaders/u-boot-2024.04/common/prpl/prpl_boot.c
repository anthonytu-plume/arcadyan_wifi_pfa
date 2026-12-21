// SPDX-License-Identifier: GPL-2.0+
/*
 * Copyright (C) 2026 Paul HENRYS <paul.henrys_ext@softathome.com>
 * Copyright (C) 2026 Mohamed-Nour TOUMI <mohamed.toumi_ext@softathome.com>
 */

#include <env.h>
#include <malloc.h>
#include <linux/libfdt.h>
#include <fdt_support.h>
#include <asm/global_data.h>
#include <image.h>
#include <bootm.h>
#include <prpl/prpl_boot_mmc.h>
#include <prpl/prpl_boot_nand_ubi.h>
#include <fs.h>
#include <blk.h>
#include <part.h>

DECLARE_GLOBAL_DATA_PTR;

#ifndef DEFAULT_BOOTFILE
#define DEFAULT_BOOTFILE "/kernel.itb"
#endif

#ifndef DEFAULT_KERNEL_LOADADDR
#if defined(CONFIG_BCMBCA_PRPL)
#include "bca_common.h"
#include "boot_flash.h"
#define DEFAULT_KERNEL_LOADADDR (CONFIG_SYS_LOAD_ADDR + SZ_32M)
#else
#define DEFAULT_KERNEL_LOADADDR CONFIG_SYS_LOAD_ADDR
#endif
#endif

#define BOOTARGS_EXTRA_LEN 64

int board_read_firmware(const char *volume, char *buf)
{
	int ret = 0;
#if defined(CONFIG_BCMBCA_VFBIO)
#else
	if (strcasecmp_image_media(FLASH_DEV_STR_NAND) == 0)
		ret = board_read_firmware_ubi(volume, buf);
	if (strcasecmp_image_media(FLASH_DEV_STR_EMMC) == 0)
		ret = board_read_firmware_emmc(volume, buf);
#endif
	return ret;
}

long long get_data_size(const char *data_vol)
{
	long long size = 0;
#if defined(CONFIG_BCMBCA_VFBIO)
#else
	if (strcasecmp_image_media(FLASH_DEV_STR_NAND) == 0)
		size = get_data_size_ubi(data_vol);
	if (strcasecmp_image_media(FLASH_DEV_STR_EMMC) == 0)
		size = get_data_size_emmc(data_vol);
#endif
	return size;
}

/**
 * set_root_bootargs() - Set bank information in the bootargs
 *
 * @bank:	Set to 0 for the active bank and 1 for inactive bank
 *
 * @return 0 on success, a negative number otherwise
 */
static int set_root_bootargs(int bank)
{
	int ret = 0;
	char *bootargs = NULL;
	char *new_bootargs = NULL;
	char *root = NULL;
	char *old_root, *p;
	int len;

	if (0 != bank && 1 != bank) {
		ret = -EINVAL;
		goto out;
	}

	bootargs = env_get("bootargs");
	len = bootargs ? strlen(bootargs) : 0;

	new_bootargs = malloc(len + BOOTARGS_EXTRA_LEN);
	if (!new_bootargs) {
		printf("%s: ERROR: Failed to allocate memory for bootargs!\n", __func__);
		ret = -ENOMEM;
		goto out;
	}

	memset(new_bootargs, 0, len + BOOTARGS_EXTRA_LEN);
	root = bank ? "root=PARTLABEL=rootfs-inactive" : "root=PARTLABEL=rootfs-active";

	/* Look for an existing root=PARTLABEL=rootfs-<active|inactive> option (at the start or following a space) */
	old_root = NULL;
	for (p = bootargs; p && *p; p++) {
		if (!strncmp(p, "root=PARTLABEL=rootfs-", 22) && (p == bootargs || *(p - 1) == ' ')) {
			old_root = p;
			break;
		}
	}

	if (old_root) {
		/* Replace the existing root=PARTLABEL=rootfs-* option in place, keeping the rest of the bootargs */
		char *rest = strchr(old_root, ' ');
		int prefix_len = old_root - bootargs;

		memcpy(new_bootargs, bootargs, prefix_len);
		strlcpy(new_bootargs + prefix_len, root, BOOTARGS_EXTRA_LEN);
		if (rest)
			strlcat(new_bootargs, rest, len + BOOTARGS_EXTRA_LEN);
	} else if (bootargs && len) {
		/* No root=PARTLABEL=rootfs-* option yet, append it */
		memcpy(new_bootargs, bootargs, len);
		new_bootargs[len] = ' ';
		strlcpy(new_bootargs + len + 1, root, BOOTARGS_EXTRA_LEN - 1);
	} else {
		strlcpy(new_bootargs, root, BOOTARGS_EXTRA_LEN);
	}

	/* Set updated bootargs in Linux device tree */
	debug("%s: Setting bootargs to %s\n", __func__, new_bootargs);
	env_set("bootargs", new_bootargs);
 out:
	free(new_bootargs);
	return ret;
}

/**
 * get_booted_bank() - Retrieve booted bank from U-Boot DT
 * @fdt: Pointer to U-Boot device tree blob
 *
 * Reads the "u-boot,booted-bank" property from /chosen node.
 *
 * Returns:
 * 0 if the active was booted, 1 if the inactive bank was booted and
 * -1 if no bank information could be retrieved.
 */
static int get_booted_bank(const void *fdt)
{
	int ret = -1;
	int node;
	int len;
	const char *bank;

	if (!fdt || fdt_check_header(fdt))
		goto out;

	node = fdt_path_offset(fdt, "/chosen");
	if (node < 0)
		goto out;

	bank = fdt_getprop(fdt, node,
			   "u-boot,booted-bank", &len);

	if (!bank || len <= 0)
		goto out;

	if (len >= strlen("active") &&
	    !memcmp(bank, "active", strlen("active")))
		ret = 0;
	else if (len >= strlen("inactive") &&
		 !memcmp(bank, "inactive", strlen("inactive")))
		ret = 1;

 out:
	return ret;
}

/**
 * load_fit_ext4() - Load FIT file from ext4 partition
 * @volume: GPT partition name
 * @filename: FIT filename inside filesystem
 * @loadaddr: RAM address where FIT is loaded
 *
 * Uses filesystem layer (no CLI) to load a FIT image stored
 * inside an ext4 formatted partition.
 *
 * Return:
 * 0 on success
 * Negative error code on failure
 */
static int load_fit_ext4(const char *part_name,
			 const char *filename,
			 ulong loadaddr)
{
	struct blk_desc *desc;
	struct disk_partition info;
	int part;
	loff_t size;
	int ret = 0;

	printf("Loading FIT %s from ext4 partition %s\n",
	       filename, part_name);

	desc = blk_get_dev("mmc", 0);
	if (!desc) {
		printf("Cannot get MMC device\n");
		ret = -ENODEV;
		goto out;
	}

	part = part_get_info_by_name(desc, part_name, &info);
	if (part < 0) {
		printf("Partition %s not found\n", part_name);
		ret = -ENOENT;
		goto out;
	}

	ret = fs_set_blk_dev_with_part(desc, part);
	if (ret) {
		printf("Cannot set block device\n");
		goto out;
	}

	ret = fs_read(filename, loadaddr, 0, 0, &size);
	if (ret) {
		printf("Failed to read file %s\n", filename);
		goto out;
	}

	printf("Loaded %lld bytes\n", size);

 out:
	return ret;
}

/**
 * load_fit_raw() - Load FIT from raw GPT partition
 * @volume: GPT partition name
 * @loadaddr: RAM address where FIT is loaded
 *
 * Uses board_read_firmware() to read the full partition into memory.
 *
 * Return:
 * 0 on success
 * Negative error code on failure
 */
int load_fit_raw(const char *volume, ulong loadaddr)
{
	printf("Loading raw FIT from partition %s\n", volume);

	return board_read_firmware(volume, (char *)loadaddr);
}

/**
 * do_bootprpl() - U-Boot command entrypoint for prpl boot
 * @argc: Argument count
 * @argv: Argument vector
 *
 * This function serves as the exported command entry point.
 * It optionally accepts a configuration.
 *
 * If no configuration is provided, the default one is used.
 *
 * Supports to load a FIT from:
 *   - a raw partition
 *   - a file inside an ext4 partition
 *
 * Returns:
 * 0 on success or a negative value otherwise.
 */
int do_bootprpl(int argc, char *const argv[])
{
	const void *fdt = gd->fdt_blob;
	int bank;
	const char *kernel_part;
	ulong loadaddr;
	char addr_str[64];
	char *bootm_argv[2];
	int ret;

	loadaddr = env_get_hex("loadaddr",
			       DEFAULT_KERNEL_LOADADDR);

	bank = get_booted_bank(fdt);
	if (bank < 0) {
		printf("Failed to retrieve booted bank information in U-Boot DTB\n");
		return -1;
	}

	kernel_part = bank ? "kernel-inactive" : "kernel-active";
	ret = set_root_bootargs(bank);
	if (ret)
		return ret;

	if (CONFIG_IS_ENABLED(PRPL_BOOT_USE_EXT4LOAD)) {
		ret = load_fit_ext4(kernel_part,
				    DEFAULT_BOOTFILE,
				    loadaddr);
	} else {
		ret = load_fit_raw(kernel_part,
				   loadaddr);
	}

	if (ret)
		return ret;

	if (argc > 1)
		snprintf(addr_str, sizeof(addr_str), "0x%lx#%s",
			 loadaddr, argv[1]);
	else
		snprintf(addr_str, sizeof(addr_str), "0x%lx", loadaddr);

	printf("Booting FIT image at %s\n", addr_str);
	bootm_argv[0] = "bootm";
	bootm_argv[1] = addr_str;

	return do_bootm(NULL, 0, 2, bootm_argv);
}

/**
 * ft_system_setup() - Overwrite ft_system_setup()
 *
 * ft_system_setup() is used to pass the booted bank information in the Linux
 * device tree and set the bootargs accordingly.
 *
 * @blob:	Linux device tree pointer
 * @bd:		Board information passed to the Linux kernel
 *
 * @return 0 on success, a negative number otherwise
 */
int prpl_ft_system_setup(void *blob, struct bd_info *bd)
{
	const void *fdt = gd->fdt_blob;
	int nodeoffset, len;
	const char *booted_bank;
	int ret = 0;

	/* Check the booted bank as set in U-Boot device tree */
	nodeoffset = fdt_path_offset(fdt, "/chosen");
	if (nodeoffset < 0) {
		printf("%s: ERROR: Missing chosen node in U-Boot's device tree\n", __func__);
		ret = nodeoffset;
		goto out;
	}
	booted_bank = (const char *)fdt_getprop(fdt, nodeoffset, "u-boot,booted-bank", &len);
	if (!booted_bank) {
		printf("%s: ERROR: Failed to retrieve the booted bank in U-Boot's device tree\n",
		       __func__);
		ret = -1;
		goto out;
	}

	/* Set u-boot,booted-bank in Linux device tree */
	debug("%s: Setting u-boot,booted-bank to %s\n", __func__, booted_bank);
	fdt_find_and_setprop(blob, "/chosen", "u-boot,booted-bank", booted_bank, len, 1);
 out:
	return ret;
}

/**
 * @brief Runs the board-specific boot command when CONFIG_CMDLINE is disabled.
 *
 * This function is called by U-Boot in scenarios where command-line parsing
 * is not available (CONFIG_CMDLINE is disabled). Instead of interpreting
 * a string command, it directly invokes the PRPL boot flow through
 * do_bootprpl().
 *
 * The function ignores the `cmdline` parameter and always calls
 * do_bootprpl() with a single argument, which causes the boot flow
 * to use the default bootfile (DEFAULT_BOOTFILE). After do_bootprpl()
 * returns, execution should never reach the printf statement unless
 * something goes wrong.
 *
 * @param cmdline Pointer to a command line string (ignored).
 *
 * @return Returns the value from do_bootprpl(). Typically, this function
 *         should not return under normal boot flow.
 */
int board_run_command(const char *cmdline)
{
	int ret;
	static char *const bootprpl_argv[] = {
	  "bootprpl",
	  /* Optional: add a second arg to pass the configuration to be used */
	};

	/* cmdline is ignored on purpose (no command line available). */
	(void)cmdline;

	/* argc = 1 => do_bootprpl() will use the configuration */
	ret = do_bootprpl(1, bootprpl_argv);

	printf("%s: something bad happens, no u-boot/kernel has started ...\n",
	       __func__);

	return ret;
}
