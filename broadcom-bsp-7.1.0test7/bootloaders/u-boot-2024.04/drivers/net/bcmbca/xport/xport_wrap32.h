/* SPDX-License-Identifier: GPL-2.0+ */
/*
 * Copyright (c) 2024 Broadcom Corporation
 * All Rights Reserved
 */

/*
 * xport_wrap32.h
 *
 */

#ifndef _XPORT_WRAP32_H_
#define _XPORT_WRAP32_H_

/*
 * 64-bit register access helpers for 32-bit CPU.
 *
 * xlmac_core and mib_core registers are 64-bit wide.  A 32-bit CPU cannot
 * perform a native 64-bit bus transaction, so the hardware provides a shadow
 * latch pair for each block:
 *
 *   Write sequence:
 *     1. Write upper 32 bits into the DIR_ACC_DATA_WRITE shadow register.
 *     2. Write lower 32 bits to the target register address; the hardware
 *        commits both halves atomically.
 *
 *   Read sequence:
 *     1. Read lower 32 bits from the target register address; the hardware
 *        simultaneously captures the upper 32 bits into DIR_ACC_DATA_READ.
 *     2. Read upper 32 bits from the DIR_ACC_DATA_READ shadow register.
 *
 * xlmac_id is always 0 for the shadow registers on this device.
 */

#if defined(CONFIG_BCM96776)
#include "bcm6776_xport_xlmac_reg_ag.h"
#include "bcm6776_xport_mib_reg_ag.h"
#endif
#include "memory_access.h"

/* --- xlmac_core helpers -------------------------------------------------- */

static inline void xlmac_core_write64(unsigned long addr, uint64_t val)
{
	u32 lo = (u32)(val & 0xFFFFFFFFU);

	ag_drv_xport_xlmac_reg_dir_acc_data_write_set(0, (u32)(val >> 32));
	WRITE_32(addr, lo);
}

static inline void xlmac_core_read64(unsigned long addr, uint64_t *val)
{
	u32 lo, hi;

	READ_32(addr, lo);
	ag_drv_xport_xlmac_reg_dir_acc_data_read_get(0, &hi);
	*val = ((uint64_t)hi << 32) | lo;
}

/* --- mib_core helpers ----------------------------------------------------- */

static inline void mib_core_write64(unsigned long addr, uint64_t val)
{
	u32 lo = (u32)(val & 0xFFFFFFFFU);

	ag_drv_xport_mib_reg_dir_acc_data_write_set(0, (u32)(val >> 32));
	WRITE_32(addr, lo);
}

static inline void mib_core_read64(unsigned long addr, uint64_t *val)
{
	u32 lo, hi;

	READ_32(addr, lo);
	ag_drv_xport_mib_reg_dir_acc_data_read_get(0, &hi);
	*val = ((uint64_t)hi << 32) | lo;
}

#endif /* _XPORT_WRAP32_H_ */

