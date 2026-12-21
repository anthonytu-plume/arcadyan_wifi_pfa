/* SPDX-License-Identifier: GPL-2.0+ */
/*
 *	Copyright (c) 2025 Broadcom Corporation
 *	All Rights Reserved
 */

#ifndef _SMC_PMA_H
#define _SMC_PMA_H

typedef enum {
	PMA_ID_10,
	PMA_ID_50,
	PMA_MAX_NUM
} pma_id_e;

typedef enum {
	PMA_PORT_0,
	PMA_PORT_1,
	PMA_PORT_2,
	PMA_PORT_3,
	PMA_COMMON,
	PMA_MAX_PORTS
} pma_port_num_e;

int pmc_pm_power_up(pma_id_e pma_id, pma_port_num_e pma_port_id);
int pmc_pm_power_down(pma_id_e pma_id, pma_port_num_e pma_port_id);

#endif
