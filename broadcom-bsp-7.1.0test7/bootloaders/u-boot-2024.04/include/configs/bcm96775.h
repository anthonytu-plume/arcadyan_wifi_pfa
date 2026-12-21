/* SPDX-License-Identifier: GPL-2.0+
 *
 * (C) Copyright 2022 Broadcom Ltd.
 *
 */
#ifndef __BCM96775_H
#define __BCM96775_H

#include <linux/sizes.h>

/* UART */
#define CFG_SYS_BAUDRATE_TABLE	{ 9600, 19200, 38400, 57600, 115200, \
					  230400, 500000, 1500000 }

#define CFG_SYS_UBOOT_BASE CONFIG_SPL_TEXT_BASE
#define CFG_ENV_CALLBACK_LIST_STATIC "boardid:boardid,active_port:active_port,voiceboardid:voiceboardid,"

#define CPU_RELEASE_ADDR		0x1000
#define GICD_BASE			0x81001000
#define GICC_BASE			0x81002000

/* RAM */
#define CFG_PHYS_SDRAM_1		0x00000000UL
#define CFG_PHYS_SDRAM_2		0x100000000UL
#define CFG_PHYS_SDRAM_1_SIZE		(2UL * SZ_1G) /* Maximum possible bnk 0 size */
#define CFG_PHYS_SDRAM_2_SIZE		(2UL * SZ_1G) /* Maximum possible bnk 1 size */
#define CFG_SYS_SDRAM_BASE		CFG_PHYS_SDRAM_1

#define CFG_SYS_INIT_STD_32K_ADDR	0xfff80000
#define CFG_SYS_SEC_CRED_ADDR		(CFG_SYS_INIT_STD_32K_ADDR + 0x6B40)
#define CFG_SYS_SEC_VER_ADDR		(CFG_SYS_INIT_STD_32K_ADDR + 0x7FCC)

#if defined(CONFIG_TPL_BUILD)
#define CFG_SYS_INIT_RAM_ADDR		CONFIG_TPL_TEXT_BASE
#define CFG_SYS_INIT_RAM_SIZE		(SZ_16M - SZ_1M)
#define CFG_SYS_PAGETBL_BASE		(CONFIG_TPL_TEXT_BASE + CFG_SYS_INIT_RAM_SIZE)
#define CFG_SYS_PAGETBL_SIZE		0x10000
#elif defined(CONFIG_SPL_BUILD)
/* SPL code,data            0x8a000000 - 0x8a028000 */
/* SPL DDR standalone       0x8a028000 - 0x8a040000 */
/* SPL bss,GD,stack,heap    0x8a040000 - 0x8a050000 */
#define CFG_SYS_INIT_RAM_ADDR		0x8a000000
#define CFG_SYS_INIT_RAM_SIZE		0x00050000
#define CFG_SYS_PAGETBL_BASE		0x7fff0000ULL
#define CFG_SYS_PAGETBL_SIZE		0x10000
/* These definitions are now moved to defconfig. But kept here as comments for easy reference */
//#define CONFIG_SPL_TEXT_BASE          0x8a000000
//#define CONFIG_BCMBCA_DDR_LOADADDR    0x8a028000
//#define CONFIG_SPL_BSS_START_ADDR     0x8a040000
//#define CONFIG_SPL_MAX_SIZE           0x28000
//#define CONFIG_SPL_BSS_MAX_SIZE       0x800
#else
#define CFG_SYS_INIT_RAM_ADDR		CONFIG_TEXT_BASE
#define CFG_SYS_INIT_RAM_SIZE		SZ_16M
#endif

#define CFG_SYS_NAND_BASE		0xff801800
#define CFG_SYS_BOOTMAPSZ		(128 << 20)
#endif
