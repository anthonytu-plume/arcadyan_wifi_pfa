// SPDX-License-Identifier: GPL-2.0+
/*
 * Copyright (c) 2026 Broadcom Limited
 * All Rights Reserved
 */

#ifndef _PM_AG_PMA10_DIRECT_H_
#define _PM_AG_PMA10_DIRECT_H_

#include "ru_types.h"

#define PMA10_DIRECT_PM_DIRECT_DATA_FIELD_MASK 0xFFFFFFFF
#define PMA10_DIRECT_PM_DIRECT_DATA_FIELD_WIDTH 32
#define PMA10_DIRECT_PM_DIRECT_DATA_FIELD_SHIFT 0
extern const ru_reg_rec PMA10_DIRECT_PM_DIRECT_REG;
#define PMA10_DIRECT_PM_DIRECT_REG_OFFSET 0x00000000
#define PMA10_DIRECT_PM_DIRECT_REG_RAM_CNT 2

extern const ru_block_rec PMA10_DIRECT_BLOCK;

#endif
