// SPDX-License-Identifier: GPL-2.0+
/*
   Copyright (c) 2024 Broadcom Corporation
   All Rights Reserved
*/

/*
 *  Created on: May 2021
 *      Author: yuval.raviv@broadcom.com
 */

/*
 * Ethernet PHY top registers access for 6888, 6813, 6837
 */

#include "memory_access.h"
#include "dt_access.h"
#include <linux/delay.h>
#include <dm/device_compat.h>
#include <mac_drv.h>
#include <phy_drv.h>
#include "pmc_ethtop.h"
#if IS_BCMCHIP(68375) || IS_BCMCHIP(68565)
#include "smc_xphy.h"
#endif
#if IS_BCMCHIP(4918) || IS_BCMCHIP(6776) || IS_BCMCHIP(6775)
#include "pmc_xphy.h"
#endif

#define MASK_BIT(a)			(1 << (a))

#if IS_BCMCHIP(68880) || IS_BCMCHIP(6837)
#define XPORT_0_IRQ			71
#define XPORT_1_IRQ			72
#define XPORT_2_IRQ			73
#define ETH_PHY_TOP_0_IRQ	74
#define ETH_PHY_TOP_1_IRQ	75
#define ETH_PHY_TOP_2_IRQ	76
#endif
#if IS_BCMCHIP(68375) || IS_BCMCHIP(68565) && 0
#define XPORT_0_IRQ			72
#define XPORT_1_IRQ			73
#define ETH_PHY_TOP_0_IRQ	75
#define ETH_PHY_TOP_1_IRQ	76
#define ETH_PHY_TOP_2_IRQ	77
#endif

static void __iomem *eth_phy_top_base;
static dt_device_t *dt_dev;
static dt_handle_t dt_handle;

static u32 xphy_map;
#define XPHY_MAX_CORES   5
#define ETH_PHY_TOP_BASE							eth_phy_top_base
#if IS_BCMCHIP(4918) || IS_BCMCHIP(6776) || IS_BCMCHIP(6775)
#define ETH_PHY_TOP_REG_R2PMI_LP_BCAST_MODE_CNTRL				0x01b0
#define ETH_PHY_TOP_REG_XPHY_CNTRL						0x1004
#define ETH_PHY_TOP_REG_XPHY_TEST_CNTRL_0					0x100c
#define ETH_PHY_TOP_REG_XPHY_TEST_CNTRL_1					0x1010
#define ETH_PHY_TOP_REG_XPHY_MUX_SEL_CNTRL					0x1094
#define ETH_PHY_TOP_REG_CORE_OFFSET						0x0400

#elif IS_BCMCHIP(6765)
#define ETH_PHY_TOP_REG_XPHY_CNTRL						0x0004
#define ETH_PHY_TOP_REG_XPHY_TEST_CNTRL_0					0x000c
#define ETH_PHY_TOP_REG_XPHY_TEST_CNTRL_1					0x0010
#define ETH_PHY_TOP_REG_XPHY_MUX_SEL_CNTRL					0x0024
#define ETH_PHY_TOP_REG_CORE_OFFSET						0x0000

#elif IS_BCMCHIP(6766) || IS_BCMCHIP(6764)
/* Note, 6766 needs to have lower real PHY_TOP_BASE in dtsi, but not XPHY base like other chip */
#define ETH_PHY_TOP_REG_R2PMI_LP_BCAST_MODE_CNTRL				0x01b0
#else  /* 68880, 68375, 6813 */
#define ETH_PHY_TOP_REG_R2PMI_LP_BCAST_MODE_CNTRL				0x0000
#define ETH_PHY_TOP_REG_XPHY_TEST_CNTRL_0					0x0234
#define ETH_PHY_TOP_REG_XPHY_CNTRL						0x0238

#if IS_BCMCHIP(68375) || IS_BCMCHIP(68565) || IS_BCMCHIP(68880)
#define ETH_PHY_TOP_REG_CORE_OFFSET						0x000c
#else
#define ETH_PHY_TOP_REG_CORE_OFFSET						0x0000
#endif

#if defined(CONFIG_BCM96813)
#define ETH_PHY_TOP_REG_XPHY_MUX_SEL_CNTRL					0x01fc
#elif defined(CONFIG_BCM968375) || defined(CONFIG_BCM968565)
#define ETH_PHY_TOP_REG_XPHY_MUX_SEL_CNTRL					0x0270
#else
#define ETH_PHY_TOP_REG_XPHY_MUX_SEL_CNTRL					0x024c
#endif

#endif

#if IS_BCMCHIP(68880) || IS_BCMCHIP(6837) || IS_BCMCHIP(68375) || IS_BCMCHIP(68565)
#define ETH_XPHY_SERDES_INTRL2_CPU_STATUS					0x0c80
#define ETH_XPHY_SERDES_INTRL2_CPU_SET						0x0c84
#define ETH_XPHY_SERDES_INTRL2_CPU_CLEAR					0x0c88
#define ETH_XPHY_SERDES_INTRL2_CPU_MASK_STATUS					0x0c8c
#define ETH_XPHY_SERDES_INTRL2_CPU_MASK_SET					0x0c90
#define ETH_XPHY_SERDES_INTRL2_CPU_MASK_CLEAR					0x0c94

#define ETH_GPHY_RGMII_INTRL2_CPU_STATUS					0x0c40
#define ETH_GPHY_RGMII_INTRL2_CPU_SET						0x0c44
#define ETH_GPHY_RGMII_INTRL2_CPU_CLEAR						0x0c48
#define ETH_GPHY_RGMII_INTRL2_CPU_MASK_STATUS					0x0c4c
#define ETH_GPHY_RGMII_INTRL2_CPU_MASK_SET					0x0c50
#define ETH_GPHY_RGMII_INTRL2_CPU_MASK_CLEAR					0x0c54
#endif

#if IS_BCMCHIP(68880) || IS_BCMCHIP(6837)
#pragma pack(push, 1)
typedef struct {
	u32 link_up_intr_mask:1;
	u32 link_down_intr_mask:1;
	u32 serdes_sd_on_intr_mask:1;
	u32 serdes_sd_off_intr_mask:1;
	u32 serdes_mod_def0_event_intr_mask:1;
	u32 pmd_micro_ext_intr_mask:1;
	u32 rbus_err_mask:1;
	u32 serdes_an_link_status_intr_mask:4;
	u32 xphy_link_up_intr_mask:2;
	u32 xphy_link_down_intr_mask:2;
	u32 ms_intr_mask:1;
	u32 ms_timeout_intr_mask:1;
	u32 mpd_intr_mask:3;
	u32 reserved1:12;
} eth_xphy_serdes_intrl2_cpu_t;
#pragma pack(pop)

#pragma pack(push, 1)
typedef struct {
	u32 qphy_link_up_intr:4;
	u32 qphy_link_down_intr:4;
	u32 qgphy_energy_on_intr:4;
	u32 qgphy_energy_off_mask:4;
	u32 qgphy_intr_mask:4;
	u32 reserved1:5;
	u32 rgmii_link_up_intr_mask:1;
	u32 rgmii_link_down_intr_mask:1;
	u32 mdio_err_intr_mask:1;
	u32 mdio_done_intr_mask:1;
	u32 reserved2:3;
} eth_gphy_rgmii_intrl2_cpu_t;
#pragma pack(pop)
#endif

#if IS_BCMCHIP(68375) || IS_BCMCHIP(68565)
#pragma pack(push, 1)
typedef struct {
	u32 xphy_link_up_intr_mask:1;
	u32 xphy_link_down_intr_mask:1;
	u32 rbus_err_mask:1;
	u32 reserved1:2;
	u32 mpd_intr_mask:2;
	u32 reserved2:25;
} eth_xphy_serdes_intrl2_cpu_t;
#pragma pack(pop)

#pragma pack(push, 1)
typedef struct {
	u32 xphy_link_up_intr_mask:4;
	u32 xphy_link_down_intr_mask:4;
	u32 mdio_err_intr_mask:1;
	u32 mdio_done_intr_mask:1;
	u32 reserved2:22;
} eth_gphy_rgmii_intrl2_cpu_t;
#pragma pack(pop)
#endif

#pragma pack(push, 1)
typedef struct {
	u32 phy_test_en:1;
	u32 tmode_sel:3;
	u32 iso_enable:1;
	u32 tmode:1;
	u32 reserved1:26;
} eth_phy_top_reg_xphy_test_cntrl_t;
#pragma pack(pop)

#pragma pack(push, 1)
typedef struct {
	u32 super_isolate:1;
	u32 phy_reset:1;
	u32 phy_phyad:5;
	u32 refclk_sel:1;
	u32 xtal_bypass:1;
	u32 osc_ctrl:5;
	u32 led_invert:1;
	u32 reserved1:17;
} eth_phy_top_reg_xphy_cntrl_t;
#pragma pack(pop)

static int xphy_init(u32 xphy_family_index, u32 xphy_addr)
{
	xphy_map |= 1 << xphy_family_index;

#ifdef ETH_PHY_TOP_REG_XPHY_CNTRL
#define XPHY_REG(reg, xphy_index) (ETH_PHY_TOP_BASE + (reg) + (xphy_index) * ETH_PHY_TOP_REG_CORE_OFFSET)
	eth_phy_top_reg_xphy_test_cntrl_t eth_phy_top_reg_xphy_test_cntrl;
	eth_phy_top_reg_xphy_cntrl_t eth_phy_top_reg_xphy_cntrl;

#if IS_BCMCHIP(68375) || IS_BCMCHIP(68565)
	pmc_xphy_power_up(XPHY_PORT0 + xphy_family_index, XPHY_HIGH_SPEED);
#endif

	READ_32(XPHY_REG(ETH_PHY_TOP_REG_XPHY_CNTRL, xphy_family_index), eth_phy_top_reg_xphy_cntrl);
	eth_phy_top_reg_xphy_cntrl.phy_reset = 1;
	WRITE_32(XPHY_REG(ETH_PHY_TOP_REG_XPHY_CNTRL, xphy_family_index), eth_phy_top_reg_xphy_cntrl);
	mdelay(100);

	READ_32(XPHY_REG(ETH_PHY_TOP_REG_XPHY_TEST_CNTRL_0, xphy_family_index), eth_phy_top_reg_xphy_test_cntrl);
	eth_phy_top_reg_xphy_test_cntrl.iso_enable = 0;
	eth_phy_top_reg_xphy_test_cntrl.tmode = 0;
	WRITE_32(XPHY_REG(ETH_PHY_TOP_REG_XPHY_TEST_CNTRL_0, xphy_family_index), eth_phy_top_reg_xphy_test_cntrl);
	mdelay(100);

	READ_32(XPHY_REG(ETH_PHY_TOP_REG_XPHY_CNTRL, xphy_family_index), eth_phy_top_reg_xphy_cntrl);
	if (xphy_addr < 32)
		eth_phy_top_reg_xphy_cntrl.phy_phyad = xphy_addr;
	eth_phy_top_reg_xphy_cntrl.phy_reset = 0;
	eth_phy_top_reg_xphy_cntrl.super_isolate = 0;
	WRITE_32(XPHY_REG(ETH_PHY_TOP_REG_XPHY_CNTRL, xphy_family_index), eth_phy_top_reg_xphy_cntrl);
	mdelay(100);
#endif

	return 0;
}

static int eth_phy_top_init(void)
{
	u32 val;
	int i, xphy_addr, ret = 0;
	char xphy_dt_str[16];

	ret |= pmc_ethtop_power_up(ETHTOP_COMMON);
#if IS_BCMCHIP(4918) || IS_BCMCHIP(6776) || IS_BCMCHIP(6775)
	/* we will just enable all the xphy */
	ret |= pmc_xphy_power_up();
#endif

	/* Read driver configuration from device tree */
	for (i = 0; i < XPHY_MAX_CORES; i++) {
		sprintf(xphy_dt_str, "xphy%d-enabled", i);
		if (!dt_property_read_bool(dt_handle, xphy_dt_str))
			continue;
		xphy_map |= 1 << i;
		sprintf(xphy_dt_str, "xphy%d-addr", i);
		xphy_addr = dt_property_read_u32_default(dt_handle, xphy_dt_str, i + 0x9);
		ret |= xphy_init(i, xphy_addr);
	}

	/* Select the source of XPHY LED signal to LED controller */
#if defined(ETH_PHY_TOP_REG_XPHY_MUX_SEL_CNTRL)
	val = 1;
	WRITE_32(ETH_PHY_TOP_BASE + ETH_PHY_TOP_REG_XPHY_MUX_SEL_CNTRL, val);
#endif

	/* Disable broadcast mode for SerDeses PMI */
#if defined(ETH_PHY_TOP_REG_R2PMI_LP_BCAST_MODE_CNTRL)
	READ_32(ETH_PHY_TOP_BASE + ETH_PHY_TOP_REG_R2PMI_LP_BCAST_MODE_CNTRL, val);
	val &= ~MASK_BIT(8);
	WRITE_32(ETH_PHY_TOP_BASE + ETH_PHY_TOP_REG_R2PMI_LP_BCAST_MODE_CNTRL, val);
#endif

	return ret;
}

static int eth_phy_top_probe(dt_device_t *pdev)
{
	int ret;

	dt_dev = pdev;
	dt_handle = pdev->node_;

	if (!dt_is_valid(dt_handle)) {
		dev_err(pdev, "Missing node entry\n");
		return -ENODEV;
	}

	eth_phy_top_base = dt_dev_remap(pdev, 0);
	if (IS_ERR(eth_phy_top_base)) {
		ret = PTR_ERR(eth_phy_top_base);
		eth_phy_top_base = NULL;
		dev_err(pdev, "Missing eth_phy_top_base entry\n");
		return ret;
	}

	dev_dbg(pdev, "eth_phy_top_base=0x%p\n", eth_phy_top_base);
	dev_info(pdev, "registered\n");
	phy_drv_ext3.ethphy_top_cfg = xphy_init;

	return eth_phy_top_init();
}

static const struct udevice_id eth_phy_top_ids[] = {
	{ .compatible = "brcm,eth-phy-top" },
	{ /* end of list */ },
};

U_BOOT_DRIVER(brcm_eth_phy_top) = {
	.name	= "eth-phy-top",
	.id	= UCLASS_MISC,
	.of_match = eth_phy_top_ids,
	.probe = eth_phy_top_probe,
};

/*
 * 10G integrated phy(XPHY) has incorrect default led source that
 * can result into incorrect default state when led driver starts. The LED
 * will stay on until network driver starts and update the led source even
 * when network cable is not plugged in. This fixup correct the source and
 * will be called before the led driver starts.
 */
void xphy_led_fixup(void)
{
#if defined(XPHY_LED_FIXUP)
	u32 val = 1;
	ofnode node;

	if (!eth_phy_top_base) {
		node = ofnode_by_compatible(ofnode_null(), "brcm,eth-phy-top");
		if (ofnode_valid(node))
			eth_phy_top_base = (void __iomem *)ofnode_get_addr(node);
		else
			return;
	}

	/* Select the source of XPHY LED signal to LED controller */
	WRITE_32(ETH_PHY_TOP_BASE + ETH_PHY_TOP_REG_XPHY_MUX_SEL_CNTRL, val);
#endif
}
