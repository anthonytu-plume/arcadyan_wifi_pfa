// SPDX-License-Identifier: GPL-2.0+
/*
 * Copyright (c) 2026 Broadcom Limited
 * All Rights Reserved
 */

#ifndef _PM_AG_H_
#define _PM_AG_H_

#include "ru_types.h"

#include "PM_AG_PMA10_DIRECT.h"
#include "PM_AG_PMA10_PFB.h"
#include "PM_AG_PMA10_PMA_LED.h"
#include "PM_AG_PMA10_PMA_TOP.h"
#include "PM_AG_PMA10_PM_REGS.h"
#include "PM_AG_PMA10_PM_SBUS.h"
#include "PM_AG_PMA50_DIRECT.h"
#include "PM_AG_PMA50_PFB.h"
#include "PM_AG_PMA50_PMA_LED.h"
#include "PM_AG_PMA50_PMA_TOP.h"
#include "PM_AG_PMA50_PM_REGS.h"
#include "PM_AG_PMA50_PM_SBUS.h"

extern const ru_block_rec *RU_PMA_BLOCKS[];
#define RU_BLOCK_COUNT 12
#define RU_REG_COUNT 226

#endif
