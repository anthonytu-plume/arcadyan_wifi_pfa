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
 * :>
 */

#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/bitops.h>

#include "acpe_common.h"
#include "bcm_lib.h"

/**
 * bcm_acpe_sw_probe - Probe function for software-emulated ACPE
 * @pdev: Platform device pointer
 * @priv: ACPE private data structure
 *
 * This function initializes software emulation data structures.
 * No hardware register mapping is performed.
 */
int bcm_acpe_sw_probe(struct platform_device *pdev, struct bcm_acpe_priv *priv)
{
	struct device *dev = &pdev->dev;
	struct acpe_sw_data *sw = &priv->sw;

	dev_info(dev, "ACPE software emulation driver probe\n");

	/* Initialize software emulation data */
	sw->prefetch_count = 0;
	sw->initialized = true;

	dev_info(dev, "ACPE software emulation initialized successfully\n");

	return 0;
}

/**
 * bcm_acpe_sw_remove - Remove function for software-emulated ACPE
 * @pdev: Platform device pointer
 * @priv: ACPE private data structure
 *
 * This function cleans up software emulation resources.
 */
int bcm_acpe_sw_remove(struct platform_device *pdev, struct bcm_acpe_priv *priv)
{
	struct device *dev = &pdev->dev;
	struct acpe_sw_data *sw = &priv->sw;

	dev_info(dev, "ACPE software emulation driver removed\n");
	dev_info(dev, "  Total prefetch operations: %llu\n", sw->prefetch_count);

	sw->initialized = false;

	return 0;
}

/* Prefetch the cache line at one normal offset from the buffer base */
static inline void acpe_sw_prefetch_line(void *base, int offset)
{
	l1_prefetch((char *)base + acpe_default_offsets[offset] * L1_CACHE_BYTES,
		    l1_pref_ld_data_keep_c);
}

/**
 * acpe_sw_prefetch_core - Core software prefetch implementation
 * @vaddr: Buffer base; may carry pnbuff tag bits
 * @rule_wkn: Rule index to apply
 *
 * Prefetches the normal-offset lines of the rule with CPU prefetch
 * instructions. Iterator bits (frag/next/link walks) are ignored. Callers
 * filter rules not in ACPE_RULES_SW.
 */
void acpe_sw_prefetch_core(void *vaddr, acpe_rule_well_known_t rule_wkn)
{
	unsigned long lines;
	void *base;
	int offset;

	base = PNBUFF_2_PBUF(vaddr);
	lines = acpe_rule_table[rule_wkn].bitmap & ACPE_NORMAL_OFFSETS;

	for_each_set_bit(offset, &lines, ACPE_OFFSETS_REGS_SIZE)
		acpe_sw_prefetch_line(base, offset);
}

/**
 * acpe_sw_invoke - Invoke ACPE software prefetch emulation
 * @res: ACPE resource handle
 * @vaddr: Virtual address to prefetch
 * @rule_wkn: Rule index to apply
 *
 * Performs software prefetch emulation using CPU prefetch instructions.
 * This function uses l1_prefetch() to issue prefetch hints to the CPU.
 */
void acpe_sw_invoke(struct acpe_resource *res, void *vaddr,
		    acpe_rule_well_known_t rule_wkn)
{
	acpe_sw_prefetch_core(vaddr, rule_wkn);
}

