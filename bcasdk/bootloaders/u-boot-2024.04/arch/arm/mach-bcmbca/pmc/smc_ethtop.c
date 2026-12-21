// SPDX-License-Identifier: GPL-2.0+
/*
   Copyright (c) 2024 Broadcom Corporation
   All Rights Reserved
*/

/****************************************************************************
 *
 * Author: Dima Mamut <dima.mamut@broadcom.com>
*****************************************************************************/

#include "pmc_drv.h"
#include "power_rpc_svc.h"
#include "pmc_ethtop.h"

static char *name[] = {
#if defined(CONFIG_BCM968880) || defined(CONFIG_BCM96837)
	[ETHTOP_COMMON] = "mdio",
#else
	[ETHTOP_COMMON] = "ethtop",
#endif
	[ETHTOP_XPORT0] = "xport0",
	[ETHTOP_XPORT1] = "xport1",
#if defined(CONFIG_BCM68880) || defined (CONFIG_BCM6837)
	[ETHTOP_XPORT2] = "xport2",
#endif
};

int pmc_ethtop_power_up(eth_block_t block_id)
{
	if (block_id >= ETHTOP_LAST) {
		printk("%s ERROR Unsupported block = [%d]\n", __FUNCTION__, block_id);
		return -1;
	}

	return bcm_rpc_pwr_set_domain_state(name[block_id], PWR_DOMAIN_NAME_MAX_LEN, PWR_DOM_STATE_ON, PWR_DOM_RESET_DEASSERT);
}

int pmc_ethtop_power_down(eth_block_t block_id)
{
	if (block_id >= ETHTOP_LAST) {
		printk("%s ERROR Unsupported block = [%d]\n", __FUNCTION__, block_id);
		return -1;
	}

	return bcm_rpc_pwr_set_domain_state(name[block_id], PWR_DOMAIN_NAME_MAX_LEN, PWR_DOM_STATE_OFF, PWR_DOM_RESET_ASSERT);
}
