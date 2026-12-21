// SPDX-License-Identifier: GPL-2.0+
/*
 * Copyright 2025 Broadcom Ltd.
 */

#include "pmc_drv.h"
#include "pmc_rccore.h"
#include "asm/arch/BPCM.h"

int pmc_rccore_power_up(void)
{
	return PowerOnDevice(PMB_ADDR_RCCGROUP);
}

int pmc_rccore_power_down(void)
{
	return PowerOffDevice(PMB_ADDR_RCCGROUP, 0);
}

