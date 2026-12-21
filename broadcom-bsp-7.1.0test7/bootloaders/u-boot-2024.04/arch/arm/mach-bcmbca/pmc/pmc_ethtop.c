// SPDX-License-Identifier: GPL-2.0+
/*
 * Copyright 2025 Broadcom Ltd.
 */

#include "pmc_drv.h"
#include "pmc_ethtop.h"
#include "asm/arch/BPCM.h"

int pmc_ethtop_power_up(eth_block_t block_id)
{
	return PowerOnDevice(PMB_ADDR_ETH);
}

int pmc_ethtop_power_down(eth_block_t block_id)
{
	return PowerOffDevice(PMB_ADDR_ETH, 0);
}

