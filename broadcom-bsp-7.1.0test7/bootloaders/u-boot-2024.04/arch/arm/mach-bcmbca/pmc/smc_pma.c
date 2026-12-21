// SPDX-License-Identifier: GPL-2.0+
/*
 *	Copyright (c) 2025 Broadcom Corporation
 *	All Rights Reserved
 */

#include <linux/types.h>
#include <string.h>
#include <stdio.h>
#include "smc_pma.h"
#include "power_rpc_svc.h"

static char *pma_port_names[PMA_MAX_NUM][PMA_MAX_PORTS] = {
	[PMA_ID_50] = {
		"pma50_0",
		"pma50_1",
		"pma50_2",
		"pma50_3",
		"pma50"
	},
	[PMA_ID_10] = {
		"pma10_0",
		"pma10_1",
		"pma10_2",
		"pma10_3",
		"pma10"
	}
};

int pmc_pm_power_up(pma_id_e pma_id, pma_port_num_e pma_port_id)
{
	int ret = 0;
	char *pma_port_name = NULL;

	if (pma_id < 0 || pma_id >= PMA_MAX_NUM)
		return -1;

	if (pma_port_id < 0 || pma_port_id >= PMA_MAX_PORTS)
		return -1;

	pma_port_name = pma_port_names[pma_id][pma_port_id];

	ret = bcm_rpc_pwr_set_domain_state(pma_port_name,
					   PWR_DOMAIN_NAME_MAX_LEN,
					   PWR_DOM_STATE_ON,
					   PWR_DOM_RESET_DEASSERT);
	return ret;
}

int pmc_pm_power_down(pma_id_e pma_id, pma_port_num_e pma_port_id)
{
	int ret = 0;
	char *pma_port_name = NULL;

	if (pma_id < 0 || pma_id >= PMA_MAX_NUM)
		return -1;

	if (pma_port_id < 0 || pma_port_id >= PMA_MAX_PORTS)
		return -1;

	pma_port_name = pma_port_names[pma_id][pma_port_id];

	ret = bcm_rpc_pwr_set_domain_state(pma_port_name,
					   PWR_DOMAIN_NAME_MAX_LEN,
					   PWR_DOM_STATE_OFF,
					   PWR_DOM_RESET_ASSERT);
	return ret;
}
