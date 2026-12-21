// SPDX-License-Identifier: GPL-2.0+
/*
   Copyright (c) 2024 Broadcom Corporation
   All Rights Reserved


*/

/*
 *  Created on: June 2017
 *      Author: dima.mamut@broadcom.com
 */

/*
 * MDIO driver for PON chips
 */

#include <dm/device_compat.h>
#include "os_dep.h"
#include "memory_access.h"
#include "mdio_drv_v1.h"
#include "dt_access.h"
#include "pmc_mdio.h"

void __iomem *mdio_reg_base;
static void __iomem *mdio_manifold_base;

#define MDIO_CMD (void *)(mdio_reg_base)
#define MDIO_CFG (void *)(mdio_reg_base + 4)

u16 slow_clock_divider;
u16 fast_clock_divider;

static int mdio_probe(dt_device_t *pdev)
{
	int ret;
	dt_handle_t dt_handle = dt_dev_get_handle(pdev);
	u32 val3 = 3;

	slow_clock_divider = dt_property_read_u32_default(dt_handle, "clock-divider", 12);
	fast_clock_divider = dt_property_read_u32_default(dt_handle, "clock-divider-fast", FAST_CLOCK_DIVIDER);

	mdio_reg_base = dt_dev_remap(pdev, 0);
	if (IS_ERR(mdio_reg_base)) {
		ret = PTR_ERR(mdio_reg_base);
		mdio_reg_base = NULL;
		dev_err(pdev, "Missing mdio_reg_base entry\n");
		goto Exit;
	}

	ret = pmc_mdio_power_up();
	if (ret) {
		mdio_reg_base = NULL;
		dev_err(pdev, "Failed to power ON the MDIO block\n");
		goto Exit;
	}

	mdio_manifold_base = dt_dev_remap(pdev, 1);
	if (IS_ERR(mdio_manifold_base))
		mdio_manifold_base = NULL;

	if (mdio_manifold_base)
		WRITE_32(mdio_manifold_base, val3);

	dev_info(pdev, "mdio_reg_base=0x%p\n", mdio_reg_base);
	dev_info(pdev, "mdio_manifold_base=%p\n", mdio_manifold_base);
	dev_info(pdev, "clock-divider=%d\n", slow_clock_divider);
	dev_info(pdev, "clock-divider-fast=%d\n", fast_clock_divider);
	dev_info(pdev, "registered\n");

	return mdio_cfg_set(MDIO_CFG, 0, slow_clock_divider);

Exit:
	return ret;
}

static const struct udevice_id mdio_ids[] = {
#if defined(CONFIG_BCM63146) || defined(CONFIG_BCM6813) || defined(CONFIG_BCM4918) || \
	defined(CONFIG_BCM6776) || defined(CONFIG_BCM6775)
	{ .compatible = "brcm,mdio2" },
	{ .compatible = "brcm,mdio-sf2" },      //backward compatible with older dts files
#else
	{ .compatible = "brcm,mdio1" },
#endif
	{ /* end of list */ },
};

U_BOOT_DRIVER(brcm_mdio) = {
	.name	= "brcm-mdio1",
	.id	= UCLASS_MISC,
	.of_match = mdio_ids,
	.probe = mdio_probe,
};

static DEFINE_SPINLOCK(mdio_access);

int32_t mdio_config_get(u16 *probe_mode, u16 *fast_mode)
{
	u16 _probe_mode, _clock_divider;

	mdio_cfg_get(MDIO_CFG, &_probe_mode, &_clock_divider);

	*probe_mode = _probe_mode;
	*fast_mode = _clock_divider != slow_clock_divider;

	return 0;
}

int32_t mdio_config_set(u16 probe_mode, u16 fast_mode)
{
	u16 _probe_mode, _clock_divider;

	_probe_mode = probe_mode;
	_clock_divider = fast_mode ? fast_clock_divider : slow_clock_divider;

	mdio_cfg_set(MDIO_CFG, _probe_mode, _clock_divider);

	return 0;
}

int32_t mdio_read_c22_register(u32 addr, u32 reg, u16 *val)
{
	int ret = MDIO_OK;

	spin_lock_bh(&mdio_access);
	ret = mdio_cmd_read_22(MDIO_CMD, addr, reg, val);
	spin_unlock_bh(&mdio_access);

	return ret;
}
EXPORT_SYMBOL(mdio_read_c22_register);

int32_t mdio_write_c22_register(u32 addr, u32 reg, u16 val)
{
	int ret = MDIO_OK;

	spin_lock_bh(&mdio_access);
	ret = mdio_cmd_write_22(MDIO_CMD, addr, reg, val);
	spin_unlock_bh(&mdio_access);

	return ret;
}
EXPORT_SYMBOL(mdio_write_c22_register);

int32_t mdio_read_c45_register(u32 addr, u32 dev, u16 reg, u16 *val)
{
	int ret = MDIO_OK;

	spin_lock_bh(&mdio_access);
	ret = mdio_cmd_read_45(MDIO_CMD, addr, dev, reg, val);
	spin_unlock_bh(&mdio_access);

	return ret;
}
EXPORT_SYMBOL(mdio_read_c45_register);

int32_t mdio_write_c45_register(u32 addr, u32 dev, u16 reg, u16 val)
{
	int ret = MDIO_OK;

	spin_lock_bh(&mdio_access);
	ret = mdio_cmd_write_45(MDIO_CMD, addr, dev, reg, val);
	spin_unlock_bh(&mdio_access);

	return ret;
}
EXPORT_SYMBOL(mdio_write_c45_register);
