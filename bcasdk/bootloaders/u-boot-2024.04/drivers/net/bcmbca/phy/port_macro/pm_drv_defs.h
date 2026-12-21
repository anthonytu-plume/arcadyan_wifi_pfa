// SPDX-License-Identifier: GPL-2.0+
/*
 * Copyright (c) 2026 Broadcom Limited
 * All Rights Reserved
 */

#ifndef _PM_DRV_DEFS_H_
#define _PM_DRV_DEFS_H_

#define PMD_DEV 1
#define PCS_DEV 3

#if defined(CONFIG_BCM968850)
#define PM10_CORES 1
#define PM10_LANES 4
#define PM50_CORES 1
#define PM50_LANES 8
#else
#error undefined chip
#endif


#if defined(spin_lock_bh)
#undef spin_lock_bh
#endif
#define spin_lock_bh(x)

#if defined(spin_unlock_bh)
#undef spin_unlock_bh
#endif
#define spin_unlock_bh(x)

#endif
