/* SPDX-License-Identifier: GPL-2.0+ */
/* Copyright 2026 Broadcom Ltd. */

#ifndef __BOARD_PRPL_H__

#define NAND_MEDIA 1
#define MMC_MEDIA  2

#define PRPL_ACTIVE_STR   "active"
#define PRPL_INACTIVE_STR "inactive"

#define UBOOT_PREFIX      "u-boot-"
#define KERNEL_PREFIX     "kernel-"
#define ROOTFS_PREFIX     "rootfs-"

#define UBOOT_ACTIVE      UBOOT_PREFIX PRPL_ACTIVE_STR
#define UBOOT_INACTIVE    UBOOT_PREFIX PRPL_INACTIVE_STR

#define KERNEL_ACTIVE     KERNEL_PREFIX PRPL_ACTIVE_STR
#define KERNEL_INACTIVE   KERNEL_PREFIX PRPL_INACTIVE_STR

#define ROOTFS_ACTIVE     ROOTFS_PREFIX PRPL_ACTIVE_STR
#define ROOTFS_INACTIVE   ROOTFS_PREFIX PRPL_INACTIVE_STR

#define BOOTFS1               "bootfs1"
#define BOOTFS2               "bootfs2"

enum prpl_part {
	PRPL_PART_UBOOT = 0,
	PRPL_PART_KERNEL = 1,
	PRPL_PART_ROOTFS = 2,
	PRPL_PART_MAX = 3
};

int prpl_flash_prepare(void);
int prpl_flash_uboot(ulong addr, ulong size, int img_index);
int prpl_flash_kernel(ulong addr, ulong size, int img_index);
int prpl_flash_rootfs(ulong addr, ulong size, int img_index);
int prpl_flash_swap_bank(void);
int prpl_load_uboot(u32 addr);
int prpl_boot_linux_img(int flag, int argc, char *const argv[]);
char *get_prpl_rootfs_opts(void);

#endif
