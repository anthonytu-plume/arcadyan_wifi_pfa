// SPDX-License-Identifier: GPL-2.0+
/*
 * Copyright (c) 2026 Broadcom Limited
 * All Rights Reserved
 */

#include <dm/device_compat.h>
#include "smc_pma.h"
#include <dm/device.h>
#include "pm_drv_phymod.h"

int pm_drv_pm10_cfg_init(void);
int pm_drv_pm50_cfg_init(void);

static int pma_probe(struct udevice *pdev)
{
	int ret;

	ret = phymod_lib_init();
	if (ret) {
		dev_err(pdev, "Loading phymod.bin to memory failed\n");
		goto Exit;
	}

	ret = pmc_pm_power_up(PMA_ID_10, PMA_COMMON);
	if (ret) {
		dev_err(pdev, "PM10 block power up failed\n");
		goto Exit;
	}

	ret = pmc_pm_power_up(PMA_ID_50, PMA_COMMON);
	if (ret) {
		dev_err(pdev, "PM50 block power up failed\n");
		goto Exit;
	}

	ret = pm_drv_pm10_cfg_init();
	if (ret) {
		dev_err(pdev, "PM10 initialization failed\n");
		goto Exit;
	}

	ret = pm_drv_pm50_cfg_init();
	if (ret) {
		dev_err(pdev, "PM50 initialization failed\n");
		goto Exit;
	}

	dev_info(pdev, "registered\n");

Exit:
	return ret;
}

static const struct udevice_id pma_ids[] = {
	{ .compatible = "brcm,pma" },
	{ /* end of list */ },
};

U_BOOT_DRIVER(brcm_pma) = {
	.name = "brcm-pma",
	.id = UCLASS_MISC,
	.of_match = pma_ids,
	.probe = pma_probe,
};
