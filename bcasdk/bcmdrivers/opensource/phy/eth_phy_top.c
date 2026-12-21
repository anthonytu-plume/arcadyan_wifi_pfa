/*
   Copyright (c) 2016 Broadcom Corporation
   All Rights Reserved

    <:label-BRCM:2016:DUAL/GPL:standard

    Unless you and Broadcom execute a separate written software license
    agreement governing use of this software, this software is licensed
    to you under the terms of the GNU General Public License version 2
    (the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
    with the following added to such license:

       As a special exception, the copyright holders of this software give
       you permission to link this software with independent modules, and
       to copy and distribute the resulting executable under terms of your
       choice, provided that you also meet, for each linked independent
       module, the terms and conditions of the license of that module.
       An independent module is a module which is not derived from this
       software.  The special exception does not apply to any modifications
       of the software.

    Not withstanding the above, under no circumstances may you combine
    this software in any way with any other Broadcom software provided
    under a license other than the GPL, without Broadcom's express prior
    written consent.

:>
*/

/*
 *  Created on: May 2021
 *      Author: yuval.raviv@broadcom.com
 */

/*
 * Ethernet PHY top registers access for 6888, 6813, 6837, 68375
 */


#include "memory_access.h"
#include "dt_access.h"
#include "clk_rst.h"
#include <linux/delay.h>
#include <linux/interrupt.h>
#include <bcm_bca_extintr.h>
#include <mac_drv.h>
#include <phy_drv.h>
#include "pmc_shutdown.h"
#include "pmc_ethtop.h"
#if defined(CONFIG_BCM968375) || defined(CONFIG_BCM968565) || defined(CONFIG_BCM968565B0) || defined(CONFIG_BCM94918) || defined(CONFIG_BCM96775) || defined(CONFIG_BCM96776)
#include "pmc_xphy.h"
#include "shared_utils.h"
#endif

#if defined(CONFIG_BCM94918) || defined(CONFIG_BCM96775)
extern int dsl_cl45phy_wake_timer(int minutes);
#endif

#define MASK_BIT(a)			(1 << (a))
#if defined(CONFIG_BCM968880) || defined(CONFIG_BCM96837)
#define XPORT_0_IRQ			71
#define XPORT_1_IRQ			72
#define XPORT_2_IRQ			73
#define ETH_PHY_TOP_0_IRQ	74
#define ETH_PHY_TOP_1_IRQ	75
#define ETH_PHY_TOP_2_IRQ	76
#endif

static void __iomem *eth_phy_top_base;
static dt_device_t *dt_dev;
static dt_handle_t dt_handle;
#if defined(CONFIG_BCM968880) || defined(CONFIG_BCM96837) || defined(CONFIG_BCM968375) || defined(CONFIG_BCM968565) || defined(CONFIG_BCM968565B0)
static int wake_on_xphy = -1;
#endif

static u32 xphy_map; 
#define XPHY_MAX_CORES   5
#define ETH_PHY_TOP_BASE							eth_phy_top_base

#if defined(CONFIG_BCM94918) || defined(CONFIG_BCM96776) || defined(CONFIG_BCM96775)
#define ETH_PHY_TOP_REG_R2PMI_LP_BCAST_MODE_CNTRL				0x01b0
#define ETH_PHY_TOP_REG_XPHY_CNTRL						0x1004
#define ETH_PHY_TOP_REG_XPHY_TEST_CNTRL_0					0x100c
#define ETH_PHY_TOP_REG_XPHY_TEST_CNTRL_1					0x1010
#define ETH_PHY_TOP_REG_XPHY_MUX_SEL_CNTRL					0x1094
#define ETH_PHY_TOP_REG_CORE_OFFSET						0x0400

#elif defined(CONFIG_BCM96765)
#define ETH_PHY_TOP_REG_XPHY_CNTRL						0x0004
#define ETH_PHY_TOP_REG_XPHY_TEST_CNTRL_0					0x000c
#define ETH_PHY_TOP_REG_XPHY_TEST_CNTRL_1					0x0010
#define ETH_PHY_TOP_REG_XPHY_MUX_SEL_CNTRL					0x0024
#define ETH_PHY_TOP_REG_CORE_OFFSET						0x0000

#elif defined(CONFIG_BCM96766) || defined(CONFIG_BCM96764)
#define ETH_PHY_TOP_REG_R2PMI_LP_BCAST_MODE_CNTRL				0x01b0  /* Note, 6766 needs to have lower real PHY_TOP_BASE in dtsi, but not XPHY base like other chip */

#else /* 68880, 68375, 6813 */
#define ETH_PHY_TOP_REG_R2PMI_LP_BCAST_MODE_CNTRL				0x0000
#define ETH_PHY_TOP_REG_XPHY_TEST_CNTRL_0					0x0234
#define ETH_PHY_TOP_REG_XPHY_CNTRL						0x0238

#if defined(CONFIG_BCM968375) || defined(CONFIG_BCM968565) || defined(CONFIG_BCM968565B0) || defined(CONFIG_BCM968880)
#define ETH_PHY_TOP_REG_CORE_OFFSET						0x000c
#else
#define ETH_PHY_TOP_REG_CORE_OFFSET						0x0000
#endif

#if defined(CONFIG_BCM96813)
#define ETH_PHY_TOP_REG_XPHY_MUX_SEL_CNTRL					0x01fc
#elif defined(CONFIG_BCM968375) || defined(CONFIG_BCM968565) || defined(CONFIG_BCM968565B0)
#define ETH_PHY_TOP_REG_XPHY_MUX_SEL_CNTRL					0x0270
#else
#define ETH_PHY_TOP_REG_XPHY_MUX_SEL_CNTRL					0x024c
#endif

#endif

#if defined(CONFIG_BCM968880) || defined(CONFIG_BCM96837) || defined(CONFIG_BCM968375) || defined(CONFIG_BCM968565) || defined(CONFIG_BCM968565B0)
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

#if defined(CONFIG_BCM968880) || defined(CONFIG_BCM96837)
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

#if defined(CONFIG_BCM968375) || defined(CONFIG_BCM968565) || defined(CONFIG_BCM968565B0)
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

/* TODO better to move these exported functions to approrpriate header file
 *  fix for missing prototype */
int bcm_wake_on_lan(mac_dev_t *mac_dev, phy_dev_t *phy_dev, int is_internal, int is_lnk);
int bcm_wake_on_button(void);
int bcm_wake_on_timer(int minutes);
int bcm_wake_on_wan(void);
int bcm_deepsleep_start(void);


static int xphy_init(u32 xphy_family_index, u32 xphy_addr)
{
	xphy_map |= 1 << xphy_family_index;

#ifdef ETH_PHY_TOP_REG_XPHY_CNTRL
#define XPHY_REG(reg, xphy_index) (ETH_PHY_TOP_BASE + reg + xphy_index * ETH_PHY_TOP_REG_CORE_OFFSET)
	eth_phy_top_reg_xphy_test_cntrl_t eth_phy_top_reg_xphy_test_cntrl;
	eth_phy_top_reg_xphy_cntrl_t eth_phy_top_reg_xphy_cntrl;

#if defined(CONFIG_BCM968375) || defined(CONFIG_BCM968565) || defined(CONFIG_BCM968565B0)
	pmc_xphy_power_down(XPHY_PORT0 + xphy_family_index);
	pmc_xphy_power_up(XPHY_PORT0 + xphy_family_index);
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
static void power_supplies_off(const char *name)
{
#if defined(CONFIG_BCM968880) || defined(CONFIG_BCM96837) || defined(CONFIG_BCM968375) || defined(CONFIG_BCM968565) || defined(CONFIG_BCM968565B0)
	int i = 0;
	struct gpio_descs *gpios = NULL;

	gpios = devm_gpiod_get_array_optional(&dt_dev->dev, name, GPIOD_OUT_HIGH);
	if (IS_ERR_OR_NULL(gpios))
		return;

	printk("power_supplies_off: %s (%d)\n", name, gpios->ndescs);

	for (i = 0; i < gpios->ndescs; i++) {
		struct gpio_desc *gpiod = gpios->desc[i];

		dt_gpio_set_value(gpiod, 0);
	}

	/* coverity[double_unlock] - CID 128141 - devm_* internal devres locking, not a real double-unlock */
	devm_gpiod_put_array(&dt_dev->dev, gpios);
#endif
}

static int eth_phy_top_init(void)
{
	u32 val;
	int i, xphy_addr, ret = 0;
	char xphy_dt_str[16];

	ret |= pmc_ethtop_power_up(ETHTOP_COMMON);
#if defined(CONFIG_BCM94918) || defined(CONFIG_BCM96775) || defined(CONFIG_BCM96776)
	/* we will just enable all the xphy */
	ret |= pmc_xphy_power_down(XPHY_PORT0);
	ret |= pmc_xphy_power_up(XPHY_PORT0);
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

	power_supplies_off("power-default");

	return ret;
}
#if (defined(CONFIG_BCM94918) || defined(CONFIG_BCM96775)) && !defined(CONFIG_BCM_QEMU_SIM)
int bcm_wake_on_timer(int minutes)
{
  	return dsl_cl45phy_wake_timer(minutes);
}
EXPORT_SYMBOL(bcm_wake_on_timer);
#endif

static int eth_phy_top_probe(dt_device_t *pdev)
{
	int ret;

	dt_dev = pdev;
	dt_handle = pdev->dev.of_node;

	if (!dt_is_valid(dt_handle)) {
		dev_err(&pdev->dev, "Missing node entry\n");
		return -ENODEV;
	}

	eth_phy_top_base = dt_dev_remap(pdev, 0);
	if (IS_ERR(eth_phy_top_base)) {
		ret = PTR_ERR(eth_phy_top_base);
		eth_phy_top_base = NULL;
		dev_err(&pdev->dev, "Missing eth_phy_top_base entry\n");
		return ret;
	}

	dev_dbg(&pdev->dev, "eth_phy_top_base=0x%p\n", eth_phy_top_base);
	dev_info(&pdev->dev, "registered\n");
#if defined(PHY_EXT3)
	phy_drv_ext3.ethphy_top_cfg = xphy_init;
#endif

	return eth_phy_top_init();
}

static const struct of_device_id of_platform_table[] = {
	{ .compatible = "brcm,eth-phy-top" },
	{ /* end of list */ },
};

static struct platform_driver of_platform_driver = {
	.driver = {
		.name = "brcm,eth-phy-top",
		.of_match_table = of_platform_table,
	},
	.probe = eth_phy_top_probe,
};
module_platform_driver(of_platform_driver);

#if defined(CONFIG_BCM968880) || defined(CONFIG_BCM96837) || defined(CONFIG_BCM968375) || defined(CONFIG_BCM968565) || defined(CONFIG_BCM968565B0)
#if defined(CONFIG_BCM968880) || defined(CONFIG_BCM96837)
static int bcm_bca_extintr_request_and_mask(void *_dev, struct device_node *np, const char *consumer_name,
	irq_handler_t pfunc, void *param, const char *interrupt_name, irq_handler_t thread_fn, int *irq)
{
#if defined(CONFIG_BCM_BCA_EXTINTR)
    int virq = bcm_bca_extintr_request(_dev, np, consumer_name, pfunc, param, interrupt_name, thread_fn);
#else
    struct device *dev = (struct device *)_dev;
    struct gpio_desc *gpiod;
    int virq, status;
    unsigned long irqflags = 0;
    struct of_phandle_args params;
    char propname[128];
    u32 gpio;

    if (!np)
        np = dev->of_node;
    snprintf(propname, 128, "%s%s", consumer_name, "-gpio");

    /* check if gpio is used by other button. eth wake up usually use existing button */
    status = of_parse_phandle_with_fixed_args(np, propname, 2, 0, &params);
    if (status) {
        dev_err(dev, "failed to get gpio args ret %d\n", status);
        return status;
    }

    gpio = params.args[0];
    virq = bcm_bca_extintr_get_virq_by_gpio(gpio);
    if (virq < 0) {
        gpiod = devm_fwnode_gpiod_get(dev, of_fwnode_handle(np), consumer_name, GPIOD_IN, NULL);
        if (IS_ERR(gpiod)) {
            dev_err(dev, "failed to request %s, err %d, np %px, np name %s\n",
            propname, (int)(PTR_ERR(gpiod)), np, of_node_full_name(np));
            return -PTR_ERR(gpiod);
        }

        virq = gpiod_to_irq(gpiod);
        if (!virq) {
            dev_err(dev, "failed to request gpio irq for gpio %s\n", consumer_name);
            return -ENOENT;
        }
        /* phy port gpio signal always uses falling edge to trigger interrupt */
        irqflags |= IRQF_TRIGGER_FALLING;

        status = devm_request_threaded_irq(dev, virq, pfunc, thread_fn, irqflags, interrupt_name, param);
        if (status) {
            dev_err(dev, "failed to request extintr gpio %s irq %d err %d\n",
                consumer_name, virq, status);
            return status;
        }
    } else {
        dev_warn(dev, "gpio %s %d already associated with irq %d\n", propname, gpio, virq);
    }
#endif

	*irq = bcm_bca_extintr_get_hwirq(virq);

	return periph_intr_mask_set(3, *irq, 1);
}
#elif defined(CONFIG_BCM968375) || defined(CONFIG_BCM968565) || defined(CONFIG_BCM968565B0)
static int bcm_bca_extintr_request_and_mask(void *_dev, struct device_node *np, const char *consumer_name,
	irq_handler_t pfunc, void *param, const char *interrupt_name, irq_handler_t thread_fn, int *gpio)
{
    struct device *dev = (struct device *)_dev;
    struct gpio_desc *gpiod;
    int virq, status;
    unsigned long irqflags = IRQF_SHARED | IRQF_PROBE_SHARED;

    gpiod = devm_fwnode_gpiod_get(dev, of_fwnode_handle(np), consumer_name, GPIOD_IN|GPIOD_FLAGS_BIT_NONEXCLUSIVE, NULL);
    if (IS_ERR(gpiod)) {
        dev_err(dev, "failed to request %s, err %d, np %px, np name %s\n",
            consumer_name, (int)(PTR_ERR(gpiod)), np, of_node_full_name(np));
        return -PTR_ERR(gpiod);
    }

    virq = gpiod_to_irq(gpiod);
    if (!virq) {
        dev_err(dev, "failed to request gpio irq for gpio %s\n", consumer_name);
        return -ENOENT;
    }
    /* phy port gpio signal always uses falling edge to trigger interrupt */
    irqflags |= IRQF_TRIGGER_FALLING;

    status = devm_request_threaded_irq(dev, virq, pfunc, thread_fn, irqflags, interrupt_name, param);
    if (status && (status != -EBUSY)) {
        dev_err(dev, "failed to request extintr gpio %s irq %d err %d\n",
            consumer_name, virq, status);
        return status;
    }

    *gpio = desc_to_gpio(gpiod);

    return 0;
}
#endif

static irqreturn_t dummy_isr(int irq, void *context)
{
	return IRQ_HANDLED;
}

int bcm_wake_on_lan(mac_dev_t *mac_dev, phy_dev_t *phy_dev, int is_internal, int is_lnk)
{
	int rc = 0;
	wake_type_t wake_type = WAKE_NONE;
	int wake_param = 0;
	mac_cfg_t mac_cfg = {};
	phy_speed_t phy_speed = PHY_SPEED_UNKNOWN;
	u32 caps;

	if (mac_dev->mac_drv->mac_type != MAC_TYPE_XPORT)
		return -1;

	if (is_internal) {
		int xlmac_id = mac_dev->mac_id / 4;
#ifdef ETH_PHY_TOP_REG_XPHY_CNTRL
		int xphy_num = -1;
		eth_xphy_serdes_intrl2_cpu_t intr_bits_xphy = {};
#if defined(CONFIG_BCM968375) || defined(CONFIG_BCM968565) || defined(CONFIG_BCM968565B0) 
		eth_gphy_rgmii_intrl2_cpu_t intr_bits_gphy = {};
#endif

#if defined(CONFIG_BCM968375) || defined(CONFIG_BCM968565) || defined(CONFIG_BCM968565B0) 
		if (xlmac_id == 0)
			xphy_num = mac_dev->mac_id == 2 ? 4 : -1;
		else
			xphy_num = mac_dev->mac_id % 4;
#elif defined(CONFIG_BCM968880) 
		if (xlmac_id == 0) {
			if (mac_dev->mac_id == 0)
				xphy_num = 0;
			if (mac_dev->mac_id == 2)
				xphy_num = 1;
		}
#endif

		if (is_lnk) {
			if (xphy_num < 0) {
				printk("bcm_wake_on_lan() xport port number %d does not support internal link wake signal\n",
					mac_dev->mac_id);
				return -1;
			}

			/* Enable the interrupts for internal XPHY link up events */
#if defined(CONFIG_BCM968375) || defined(CONFIG_BCM968565) || defined(CONFIG_BCM968565B0) 
			if (xphy_num == 4)
				intr_bits_xphy.xphy_link_up_intr_mask = 1;
			else
				intr_bits_gphy.xphy_link_up_intr_mask = MASK_BIT(xphy_num);
#else
			intr_bits_xphy.xphy_link_up_intr_mask = MASK_BIT(xphy_num);
#endif
		} else {
			/* Enable the interrupts for XPORT MPD events */
			intr_bits_xphy.mpd_intr_mask = MASK_BIT(xlmac_id);
		}

		WRITE_32(ETH_PHY_TOP_BASE + ETH_XPHY_SERDES_INTRL2_CPU_CLEAR, intr_bits_xphy);
		WRITE_32(ETH_PHY_TOP_BASE + ETH_XPHY_SERDES_INTRL2_CPU_MASK_CLEAR, intr_bits_xphy);

#if defined(CONFIG_BCM968375) || defined(CONFIG_BCM968565) || defined(CONFIG_BCM968565B0) 
		WRITE_32(ETH_PHY_TOP_BASE + ETH_GPHY_RGMII_INTRL2_CPU_CLEAR, intr_bits_gphy);
		WRITE_32(ETH_PHY_TOP_BASE + ETH_GPHY_RGMII_INTRL2_CPU_MASK_CLEAR, intr_bits_gphy);
#endif
		wake_on_xphy = xphy_num;
#endif

		wake_type = WAKE_XPORT;
		wake_param = xlmac_id;
	} else {
		int irq = 0;
		static int dummy_dev_id;

		if (!dt_is_valid(phy_dev->dt_handle)) {
			printk("[%s:%d] Error\n",__FUNCTION__, __LINE__);
			rc = -1;
			goto Exit;
		}

		/* Enable the interrupts for external PHY MPD and link up events */
		if (is_lnk) {
			rc = bcm_bca_extintr_request_and_mask(&dt_dev->dev, phy_dev->dt_handle, "phy-link", dummy_isr,
				&dummy_dev_id, "PHY link up", NULL, &irq);

			if (rc) {
				printk("[%s:%d] Error\n",__FUNCTION__, __LINE__);
				goto Exit;
			}
		} else {
			rc = bcm_bca_extintr_request_and_mask(&dt_dev->dev, phy_dev->dt_handle, "phy-magic", dummy_isr,
				&dummy_dev_id, "PHY MPD", NULL, &irq);

			if (rc) {
				printk("[%s:%d] Error\n",__FUNCTION__, __LINE__);
				goto Exit;
			}
		}

		wake_type = WAKE_IRQ_WOL;
		wake_param = irq;
	}

#if defined(CONFIG_BCM968375) || defined(CONFIG_BCM968565) 
#if defined(ETH_PHY_TOP_REG_XPHY_MUX_SEL_CNTRL)
    {
        /* Workarround for Pine A0 to avoid false link interrupt*/
        uint32_t val = 5;
        WRITE_32(ETH_PHY_TOP_BASE + ETH_PHY_TOP_REG_XPHY_MUX_SEL_CNTRL, val);
    }
#endif
#endif

	msleep(200);
	printk("Disabling link change notifications\n");
	phy_devices_link_change_unregister();

	msleep(200);
	printk("Powering up the PHY\n");
	cascade_phy_dev_power_set(phy_dev, 1);

	msleep(200);
	if ((rc = phy_dev_caps_get(phy_dev, CAPS_TYPE_ADVERTISE, &caps)))
		goto Exit;

	phy_speed = phy_caps_to_max_speed(caps);

	msleep(200);
	printk("Setting PHY speed to %dMbps\n", phy_speed);
	cascade_phy_dev_speed_set(phy_dev, phy_speed, PHY_DUPLEX_FULL);
	phy_dev->link = -1;
	phy_dev->speed = phy_speed;
	phy_dev->duplex = PHY_DUPLEX_FULL;

	msleep(200);
	printk("Setting MAC speed to %dMbps\n", phy_speed);
	mac_dev_disable(mac_dev);
	mac_dev_cfg_get(mac_dev, &mac_cfg);
	mac_cfg.speed = (mac_speed_t) phy_speed;
	mac_cfg.duplex = MAC_DUPLEX_FULL;
	mac_cfg.flag |= phy_dev_is_xgmii_mode(phy_dev) ? MAC_FLAG_XGMII : 0;
	mac_dev_cfg_set(mac_dev, &mac_cfg);
	mac_dev_enable(mac_dev);

#ifdef XPORT_0_IRQ
	rc += periph_intr_mask_set(3, XPORT_0_IRQ, 1);
#endif
#ifdef XPORT_1_IRQ
	rc += periph_intr_mask_set(3, XPORT_1_IRQ, 1);
#endif
#ifdef XPORT_2_IRQ
	rc += periph_intr_mask_set(3, XPORT_2_IRQ, 1);
#endif
#ifdef ETH_PHY_TOP_0_IRQ
	rc += periph_intr_mask_set(3, ETH_PHY_TOP_0_IRQ, 1);
#endif
#ifdef ETH_PHY_TOP_1_IRQ
	rc += periph_intr_mask_set(3, ETH_PHY_TOP_1_IRQ, 1);
#endif
#ifdef ETH_PHY_TOP_2_IRQ
	rc += periph_intr_mask_set(3, ETH_PHY_TOP_2_IRQ, 1);
#endif

	/* Enable the wake function required to reset the chip and then shut down
	 * all the blocks except for SMC and the blocks waiting for wake signals (for example: XPORT)
	 */
	rc = pmc_setup_wake_trig(wake_type, wake_param);

Exit:
	return rc;
}
EXPORT_SYMBOL(bcm_wake_on_lan);

int bcm_wake_on_button(void)
{
	int irq = 0, rc = 0;
	static int wake_initialized = 0;

	if (wake_initialized)
		return 0;

	rc = bcm_bca_extintr_request_and_mask(&dt_dev->dev, dt_handle, "wakeup-trigger-pin", dummy_isr,
		&wake_initialized, "Wake button", NULL, &irq);

	if (rc) {
		printk("[%s:%d] Error\n",__FUNCTION__, __LINE__);
		goto Exit;
	}

	rc = pmc_setup_wake_trig(WAKE_IRQ, irq);

	if (!rc)
		wake_initialized = 1;

Exit:
	return rc;
}
EXPORT_SYMBOL(bcm_wake_on_button);

int bcm_wake_on_timer(int minutes)
{
	return pmc_setup_wake_trig(WAKE_TIMER, minutes);
}
EXPORT_SYMBOL(bcm_wake_on_timer);

int bcm_wake_on_wan(void)
{
	printk("bcm_wake_on_wan\n");
	return 0;
}
EXPORT_SYMBOL(bcm_wake_on_wan);


static int pmc_xphy_power_down_all(void)
{
	int ret = 0;
#if defined(CONFIG_BCM968375) || defined(CONFIG_BCM968565) || defined(CONFIG_BCM968565B0)
	int i = 0;

	for (i = 0; i < XPHY_MAX_CORES; i++) {
		if (xphy_map & (1<<i)) {
			printk("pmc_xphy_power_down XPHY%d\n", i);
			ret |= pmc_xphy_power_down(XPHY_PORT0 + i);
		}
	}
#endif

	return ret;
}

int bcm_deepsleep_start(void)
{
	/* Power down all PHYs power supplies except for the one waiting for wake signal */
	phy_devices_link_change_unregister();
	phy_devices_shutdown();

	/* Power down the WAN power supplies */
	power_supplies_off("power-wan");

	/* Power down the other power supplies */
	power_supplies_off("power-misc");

	/* Power down the XPHY power supplies if not required to for wake signal */
	if (wake_on_xphy == -1)
		power_supplies_off("power-xphy");

	/* Power down all XPHY ports if not used for WoL */
	if (wake_on_xphy == -1)
		pmc_xphy_power_down_all();

	printk("Activating deep sleep mode\n");
	return pmc_deep_sleep();
}
EXPORT_SYMBOL(bcm_deepsleep_start);
#endif
