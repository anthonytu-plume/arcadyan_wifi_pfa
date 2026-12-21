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
#include <linux/io.h>
#if defined(CONFIG_WATCHDOG)
#include <wdt.h>
#endif

#if !defined(CONFIG_TPL_ATF)
__weak void boot_secondary_cpu(unsigned long vector)
{
}

#if !defined(CONFIG_ARM64)
void (*__waitloop_rel)(void) = (void(*)(void))CFG_SMP_PEN_ADDR;
void __iomem *boot_addr_reg;

void __iomem *smp_get_core_boot_addr(void)
{
	const void *fdt = gd->fdt_blob;
	u32 addr = 0;
	int cpus_offset, offset;
	const char *prop;
	const fdt32_t *nodep = NULL;

	cpus_offset = fdt_path_offset(fdt, "/cpus");
	if (cpus_offset < 0)
		return NULL;

	for (offset = fdt_first_subnode(fdt, cpus_offset);
	     offset >= 0;
	     offset = fdt_next_subnode(fdt, offset)) {
		prop = fdt_getprop(fdt, offset, "device_type", NULL);
		if (!prop || strcmp(prop, "cpu"))
			continue;

		nodep = fdt_getprop(fdt, offset, "cpu-release-addr", (int *)&addr);
		if (nodep) {
			addr = fdt32_to_cpu(*nodep);
			printf("Using cpu release address 0x%x\n", addr);
			break;
		}
	}

	return (void __iomem *)addr;
}

/* stack is not available in the below tow functions during
 *   this early smp boost strap code
 */
static void __waitloop(void)
{
	/* use register so secondary cpu don't load the variable from memory again
	 * which may not be valid when linux wait it up
	 */
	register void __iomem *reg = boot_addr_reg;

	while (!readl(reg))
		wfi();
	/* do nonsecure entry */
	__asm__(".arch_extension sec");
	__asm__("mov ip, %0" : : "r" (readl(reg)));
	__asm__("smc #0");
}

void smp_waitloop(unsigned int previous_address)
{
#ifdef CONFIG_ARM_CORTEX_A15_CVE_2017_5715
	/* Enable invalidates of BTB for secondary cpu */
	asm volatile ("mrc p15, 0, r1, c1, c0, 1");
	asm volatile ("orr r1, r1, #0x1");
	asm volatile ("mcr p15, 0, r1, c1, c0, 1");
#endif

	__waitloop_rel();
}
#endif

void board_boot_smp(void)
{
	unsigned long vector;
#if defined(CONFIG_ARM64)
	vector  = (unsigned long)&_start;
#else
	unsigned long aligned_addr;

	vector  = (unsigned long)_smp_pen;
	boot_addr_reg = smp_get_core_boot_addr();
	if (!boot_addr_reg) {
		printf("cpu_release_addr not found, secondary cpu failed to boot\n");
#if defined(CONFIG_BCMBCA_QEMU)
		printf("defaulting to 0xff800568\n");
		boot_addr_reg = (void *)0xff800568;
#else
		return;
#endif
	}
	writel(0, boot_addr_reg);
	/* flush the memory that store this boot_addr variable so other cpu can see it */
	aligned_addr = ALIGN_DOWN(((unsigned long)&boot_addr_reg), CONFIG_SYS_CACHELINE_SIZE);
	flush_dcache_range(aligned_addr, aligned_addr + CONFIG_SYS_CACHELINE_SIZE);

	memcpy(__waitloop_rel, __waitloop, 0x1000);
	flush_dcache_range((unsigned long)__waitloop_rel, (unsigned long)__waitloop_rel + 0x1000);
#endif
	boot_secondary_cpu(vector);
}

void smp_set_core_boot_addr(unsigned long addr, int corenr)
{
}
#endif
