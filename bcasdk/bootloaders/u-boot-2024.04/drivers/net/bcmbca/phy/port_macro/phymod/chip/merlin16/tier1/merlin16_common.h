/*
 * Broadcom SDK
 * Copyright (c) 2026 Broadcom Limited
 * Broadcom Proprietary and Confidential. All rights reserved
 */

/** @file merlin16_common.h
 * Defines and Enumerations shared across Merlin16/Falcon16 APIs BUT NOT MICROCODE
 */

#ifndef MERLIN16_API_COMMON_H
#define MERLIN16_API_COMMON_H

#include "merlin16_ipconfig.h"

/** Macro to determine sign of a value */
#define sign(x) ((x>=0) ? 1 : -1)

#define UCODE_MAX_SIZE  (64*1024 + 7168)    /* additional code that could be stored in data ram */

/*
 * IP-Specific Iteration Bounds
 */

#endif
