/*
   Copyright (c) 2026 Broadcom
   All Rights Reserved

    <:label-BRCM:2026:DUAL/GPL:standard

    Unless you and Broadcom execute a separate written software license
    agreement governing use of this software, this software is licensed
    to you under the terms of the GNU General Public License version 2
    (the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
    with the following added to such license:

       As a special exception, the copyright holders of this software give
       you permission to link this software with independent modules, and
       to copy and distribute the resulting executable under terms of your
       choice, provided that you also meet, for each linked independent
       module, the terms and conditions of the license of that module.
       An independent module is a module which is not derived from this
       software.  The special exception does not apply to any modifications
       of the software.

    Not withstanding the above, under no circumstances may you combine
    this software in any way with any other Broadcom software provided
    under a license other than the GPL, without Broadcom's express prior
    written consent.

:>
*/

#ifndef _XPORT_WRAP32_H_
#define _XPORT_WRAP32_H_

#if defined(XPORT_WRAP32)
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
    uint32_t lo = (uint32_t)(val & 0xFFFFFFFFU);

    ag_drv_xport_xlmac_reg_dir_acc_data_write_set(0, (uint32_t)(val >> 32));
    WRITE_32(addr, lo);
}

static inline void xlmac_core_read64(unsigned long addr, uint64_t *val)
{
    uint32_t lo, hi;

    READ_32(addr, lo);
    ag_drv_xport_xlmac_reg_dir_acc_data_read_get(0, &hi);
    *val = ((uint64_t)hi << 32) | lo;
}

/* --- mib_core helpers ----------------------------------------------------- */

static inline void mib_core_write64(unsigned long addr, uint64_t val)
{
    uint32_t lo = (uint32_t)(val & 0xFFFFFFFFU);

    ag_drv_xport_mib_reg_dir_acc_data_write_set(0, (uint32_t)(val >> 32));
    WRITE_32(addr, lo);
}

static inline void mib_core_read64(unsigned long addr, uint64_t *val)
{
    uint32_t lo, hi;

    READ_32(addr, lo);
    ag_drv_xport_mib_reg_dir_acc_data_read_get(0, &hi);
    *val = ((uint64_t)hi << 32) | lo;
}

#else  // !XPORT_WRAP32

#define xlmac_core_write64(a,v)     WRITE_64(a,v)
#define xlmac_core_read64(a,v)      READ_64(a,*(v))

#define mib_core_write64(a,v)       WRITE_64(a,v)
#define mib_core_read64(a,v)        READ_64(a,*(v))

#endif // !XPORT_WRAP32

#endif /* _XPORT_WRAP32_H_ */
