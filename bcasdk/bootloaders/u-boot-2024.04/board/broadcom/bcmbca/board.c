// SPDX-License-Identifier: GPL-2.0+
/*
 * Copyright 2019 Broadcom Ltd.
 * (C) Copyright 2022 Broadcom Ltd.
 */

#include <fdtdec.h>
#include <mtd.h>
#include <cli.h>
#include <asm/system.h>
#include <cpu_func.h>

#include <asm/sections.h>
#include <linux/ctype.h>
#include <stdlib.h>
#include <string.h>
#include <env.h>
#if defined(CONFIG_ARM64)
#include <asm/armv8/mmu.h>
#else
#include <asm/armv7.h>
#endif
#include <asm/arch/misc.h>
#include "bca_common.h"
#if defined(CONFIG_BCMBCA_PMC)
#include "pmc_drv.h"
#if defined(CONFIG_BCMBCA_PMC_LATEINIT)
#include "spl_env.h"
#endif
#endif
#if defined(CONFIG_BCMBCA_BUTTON)
#include "bcmbca_button.h"
#endif
#include <linux/io.h>
#if defined(CONFIG_WATCHDOG)
#include <wdt.h>
#if !defined(CONFIG_BCMBCA_STRAP)
#include <dm.h> /* Does not allowed multiple includes */
#endif
#endif
#if defined(CONFIG_BCMBCA_UBUS4)
#include "bcm_ubus4.h"
#endif
#if defined(CONFIG_BCMBCA_STRAP)
#include "bcm_strap_drv.h"
#endif
#ifdef CONFIG_BCMBCA_VFBIO
#include "vfbio.h"
#endif
#if defined(CONFIG_BCMBCA_ITC_RPC)
#include "itc_rpc.h"
#include "ba_svc.h"
void board_prep_linux(struct bootm_headers *images)
{
	rpc_exit();
}
#endif

#include "gpio_jtag.h"

int nand_register(int devnum, struct mtd_info *mtd);

#if defined(CONFIG_BCM_BCA_LED)
void bca_led_probe(void);
#endif

void bcmbca_xrdp_eth_init(void);
#if defined(CONFIG_BCMBCA_BUTTON)
void reset_button_init(void);

/* since btn_poll declaration doesn't match register_cli_job_cb
 * we define this static function to reduce the warnings
 */
static inline void local_btn_poll(void)
{
	btn_poll();
}
#endif

#if defined(CONFIG_BCM_BOOTSTATE)
#include "bcm_bootstate.h"
#endif

#if defined(CONFIG_BCM_THERMAL)
#include "bcm_thermal.h"
#endif

DECLARE_GLOBAL_DATA_PTR;

__weak int set_cpu_freq(int freqMHz)
{
	return 0;
}
/* overrideable callback to insert within board _init */
__weak int board_sdk_init_e(void)
{
	return 0;
}

#if defined(CONFIG_SPI_FLASH) && defined(CONFIG_DM_SPI_FLASH)
void board_spinor_init(void)
{
	struct udevice *dev;
	int ret;

	debug("SPI NOR  enabled in configuration, checking for device\n");
	ret = uclass_get_device_by_driver(UCLASS_SPI_FLASH, DM_DRIVER_GET(jedec_spi_nor), &dev);
	if (ret)
		debug("SPI NOR failed to initialize. (error %d)\n", ret);
	else
		mtd_probe_devices();
}
#endif

__weak void reset_plls(void)
{
}

__weak u32 bcmbca_get_chipid(void)
{
	return (PERF->RevID & CHIP_ID_MASK) >> CHIP_ID_SHIFT;
}

__weak u32 bcmbca_get_chiprev(void)
{
#if defined (CONFIG_SMC_BASED)
	return ((PERF->RevID & REV_ID_MASK) + 0xA0); /* in case revID is 1 (B) print B0 and not 10 and in case 0 print A0. Both case need to add A0 */
#else
	return PERF->RevID & REV_ID_MASK;
#endif
}

__weak void print_chipinfo(void)
{
	unsigned int chipId = bcmbca_get_chipid();
  	unsigned int revId = bcmbca_get_chiprev();
	printf("Chip ID: BCM%X_%X\n",chipId,revId);
}


#if defined (CONFIG_SMC_BASED) && defined(CONFIG_BCMBCA_ITC_RPC)
static void print_smcos_ver_info(void)
{
	smcbl_ver_t  smcbl_ver;
	smcos_ver_t  smcos_ver;

	ba_get_smcbl_ver(&smcbl_ver);
	ba_get_smcos_ver(&smcos_ver);
	ba_get_smcos_inactive_ver(&smcos_ver);
}
#endif

#if defined(CONFIG_BCMBCA_PMC) && defined(CONFIG_BCMBCA_PMC_LATEINIT)
#define AVS_SET_MASK 0x1
static void check_avs_raise_status(void)
{
	void __iomem *misc_periph_sw_nw2;
	int raise_avs = env_get_hex(ENV_AVS_INC_MARGINS, 0);

	misc_periph_sw_nw2 = bcmbca_get_ioreg("misc-periph-sw-nw2");
	if (misc_periph_sw_nw2) {
		if ((readl(misc_periph_sw_nw2) & AVS_SET_MASK) && !raise_avs) {
			env_set_hex(ENV_AVS_INC_MARGINS, 1);
			env_save();
		} else if (raise_avs) {
			writel(readl(misc_periph_sw_nw2) | AVS_SET_MASK, misc_periph_sw_nw2);
		}
	}
}
#endif

int board_init(void)
{
#if defined(CONFIG_BCMBCA_ITC_RPC) && !defined(CONFIG_BCMBCA_IKOS)
	rpc_tunnel_init(RPC_TUNNEL_ARM_SMC_NS, false);
	rpc_tunnel_init(RPC_TUNNEL_VFLASH_SMC_NS, false);
	rpc_tunnel_init(RPC_TUNNEL_AVS_SMC_NS, false);
#endif
#ifdef CONFIG_BCMBCA_VFBIO
	vfbio_init();
#endif
	board_sdk_init_e();

#if defined(CONFIG_BCMBCA_STRAP)
	bcm_strap_drv_reg();
#endif
#if defined(CONFIG_BCMBCA_PMC)
	bcm_pmc_drv_reg();
	pmc_initmode();
	reset_plls();
#if !defined(CONFIG_BCMBCA_PMC_LATEINIT)
	pmc_init();
#endif
#endif

#if defined(CONFIG_BCMBCA_UBUS4)
	bcm_ubus_drv_init();
#endif

#if defined(CONFIG_BCM_BCA_LED)
	bca_led_probe();
#endif

#if defined (CONFIG_SMC_BASED) && defined(CONFIG_BCMBCA_ITC_RPC)
	print_smcos_ver_info();
#endif

	print_chipinfo();
#if defined(BUILD_TAG)
	printf("$Uboot: "BUILD_TAG" $\n");
#endif

#if !defined(CONFIG_TPL_ATF) && !defined(CONFIG_BCMBCA_QEMU)
	board_boot_smp();
#endif

#if defined(CONFIG_BCM_BOOTSTATE)
	bca_bootstate_probe();
#endif

#if defined(CONFIG_BCM_THERMAL)
	bcm_thermal_init();
#endif

#if defined(CONFIG_BCMBCA_BUTTON)
	bcmbca_button_init();
	reset_button_init();
#endif

#if defined(CONFIG_SPI_FLASH) && defined(CONFIG_DM_SPI_FLASH)
	board_spinor_init();
#endif

#if defined(CONFIG_BCMBCA_MISC_IO)
	bcmbca_misc_io_drv_reg();
#endif
	return 0;
}

int board_fix_fdt(void * fdt_addr)
{
	return 0;
}

void board_nand_init(void)
{

#if defined(CONFIG_NAND_BRCMNAND) || defined(CONFIG_MTD_SPI_NAND)
	struct udevice *dev;
	int ret;
	int device = 0;
#endif

#if defined(CONFIG_NAND_BRCMNAND)
	debug("parallel NAND enabled in configuration, checking for device\n");
#if defined(CONFIG_BCMBCA_IKOS) && (defined(CONFIG_BCM6888) || \
	defined (CONFIG_SMC_BASED))
    ret = -1;
#else
	ret = uclass_get_device_by_driver(UCLASS_MTD, DM_DRIVER_GET(brcm_nand), &dev);
#endif
	if (ret < 0)
		debug("parallel NAND failed to initialize. (error %d)\n", ret);
	else
		device++;
#endif

#if defined(CONFIG_MTD_SPI_NAND)
	debug("SPI NAND enabled in configuration, checking for device\n");
	ret = uclass_get_device_by_driver(UCLASS_MTD, DM_DRIVER_GET(spinand), &dev);
	if (ret < 0)
		debug("SPI NAND failed to initialize. (error %d)\n", ret);
	else
	{
		struct mtd_info *mtd = dev_get_uclass_priv(dev);
		nand_register(device, mtd);
	}
#endif
}
__weak int ft_board_setup(void *blob, struct bd_info *bd)
{
	return 0;
}

__weak int board_sdk_late_init_e(void)
{
	return 0;
}

__weak int board_sdk_late_init_l(void)
{
	return 0;
}

void bcmbca_wdt_reset(void);

int board_late_init(void)
{
#if !defined(CONFIG_BCMBCA_IKOS) && !defined(CONFIG_BCMBCA_VFBIO)
	/* Persist a repaired boot-magic location before boot commands change the env. */
	if (env_get("env_boot_magic_updated") && env_get("env_boot_magic")) {
		if (env_set("env_boot_magic_updated", NULL)) {
			printf("Failed to clear env_boot_magic_updated\n");
		} else if (env_save()) {
			/* Keep the in-memory flag if saving failed. */
			env_set("env_boot_magic_updated", "1");
			printf("Failed to save updated env_boot_magic\n");
		}
	}
#endif

	board_sdk_late_init_e();
#if defined(CONFIG_BCMBCA_PMC) && defined(CONFIG_BCMBCA_PMC_LATEINIT)
	check_avs_raise_status();
	pmc_init();
#endif
	init_cli_cb_arr();
	cli_jobs_cb = run_cli_jobs;

#ifdef CONFIG_BCMBCA_XRDP_ETH
	register_cli_job_cb(0, bcmbca_xrdp_eth_init);
#endif

	register_cli_job_cb(1000, bcmbca_wdt_reset);
#if defined(CONFIG_BCMBCA_BUTTON)
	register_cli_job_cb(100, local_btn_poll);
#endif
	board_sdk_late_init_l();

	// this is needed only for 6775 A0 as workaround for a hw bug
	if (CONFIG_IS_ENABLED(BCMBCA_GPIO_JTAG)) {
		if (!bcmbca_gpio_jtag_drv_reg())
			apply_bt_jtag_workaround(0);
	}

	return 0;
}

#if !defined(CONFIG_ARM64)
int fdt_fixup_mem_lpae(void)
{
	const fdt32_t *ptr;
	void *blob = (void *)gd->fdt_blob;
	int len, mem;
#if defined(CONFIG_ARMV7_LPAE)
	u64 start, size;
	u64 reg[2];
#else
	u32 start, size;
	u32 reg[2];
#endif
	mem = fdt_path_offset(blob, "/memory");
	if (mem < 0) {
		debug("%s: Missing /memory node\n", __func__);
		return -EINVAL;
	}

	ptr = fdt_getprop(blob, mem, "reg", &len);
	if (!ptr)
		return -EINVAL;

#if defined(CONFIG_ARMV7_LPAE)
	if (len < 16) {
		start = fdtdec_get_number(ptr, 1);
		size = fdtdec_get_number(ptr + 1, 1);
		printf("LPAE u-Boot fixing up bootfs dtb memory node from non-LPAE TPL!\n");
		reg[0] = cpu_to_fdt64(start);
		reg[1] = cpu_to_fdt64(size);

		if(fdt_setprop(blob, mem, "reg", reg, sizeof(reg)))
			return -EINVAL;
	}
#else
	if (len > 8) {
		printf("non-LPAE u-Boot fixing up bootfs dtb memory node from LPAE TPL!\n");
		start = (u32)fdtdec_get_number(ptr, 2);
		size = (u32)fdtdec_get_number(ptr + 2, 2);
		reg[0] = cpu_to_fdt32(start);
		reg[1] = cpu_to_fdt32(size);

		if(fdt_setprop(blob, mem, "reg", reg, sizeof(reg)))
			return -EINVAL;
	}
#endif

	return 0;
}

#endif

/* FIXME FIXME FIXME
 * This file has a few things that are common to spl and tpl ( move to board_spltpl.c )
 * and a few things that are universal to uboot on bcmbca devices (keep here)
 * and a few things that are specific to the reference SDK's conventions for environment, flash layout, etc..  (move to bcmbca_uboot.c)
 */

__weak void hook_dram_init(void)
{
	return;
}

/* u-boot init the ram size and base based on the dtb memory node */
int dram_init(void)
{

#if !defined(CONFIG_ARM64)
	/*
	 * fixing up the u-boot/linux dtb memory node in case
	 * tpl uses different LPAE setting as u-boot and linux
	 */
	fdt_fixup_mem_lpae();
#endif
	if (fdtdec_setup_mem_size_base() != 0)
		printf("fdtdec_setup_mem_size_base() has failed\n");
	else {
		hook_dram_init();
#if defined(CONFIG_ARM64)
		/* update memory size in mmu table*/
		mem_map[0].virt = mem_map[0].phys = gd->ram_base;
		mem_map[0].size = gd->ram_size;
#endif
	}
	return 0;
}

int dram_init_banksize(void)
{
	fdtdec_setup_memory_banksize();

	hook_dram_init();
	return 0;
}

int print_cpuinfo(void)
{
	return 0;
}

__weak void board_mtdparts_default(const char **mtdids, const char **mtdparts)
{
}

void board_quiesce_devices(void)
{
#if defined(CONFIG_WATCHDOG)
	int diswd = 0;

	diswd = env_get_hex("disable_wdt", 0);
	if (diswd || IS_ENABLED(CONFIG_BCMBCA_IKOS)) {
		// we can also do run_command("wdt dev watchdog");
		// we can also do run_command("wdt stop");
		wdt_stop_all();
		printf("watchdog stoppped\n");
	} else {
		// we can also do run_command("wdt dev watchdog");
		// we can also do run_command("wdt reset");
		/* Pinging WDT last time before linux boot */
		struct udevice *dev;
		struct uclass *uc;

		if(!uclass_get(UCLASS_WDT, &uc)) {
			uclass_foreach_dev(dev, uc) {
				if (!device_active(dev))
					continue;
				wdt_reset(dev);
			}
		}
	}

	return;
#endif
}
__weak void reset_cpu(void)
{
}
