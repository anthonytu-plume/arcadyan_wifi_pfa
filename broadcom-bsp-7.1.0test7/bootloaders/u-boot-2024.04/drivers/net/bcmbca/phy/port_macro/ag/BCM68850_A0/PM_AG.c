// SPDX-License-Identifier: GPL-2.0+
/*
 * Copyright (c) 2026 Broadcom Limited
 * All Rights Reserved
 */

#include "PM_AG.h"

/******************************************************************************
 * Chip: BCM68850_A0
 ******************************************************************************/

const ru_block_rec *RU_PMA_BLOCKS[] =
{
	&PMA10_DIRECT_BLOCK,
	&PMA10_PFB_BLOCK,
	&PMA10_PMA_LED_BLOCK,
	&PMA10_PMA_TOP_BLOCK,
	&PMA10_PM_REGS_BLOCK,
	&PMA10_PM_SBUS_BLOCK,
	&PMA50_DIRECT_BLOCK,
	&PMA50_PFB_BLOCK,
	&PMA50_PMA_LED_BLOCK,
	&PMA50_PMA_TOP_BLOCK,
	&PMA50_PM_REGS_BLOCK,
	&PMA50_PM_SBUS_BLOCK,
	NULL,
};
