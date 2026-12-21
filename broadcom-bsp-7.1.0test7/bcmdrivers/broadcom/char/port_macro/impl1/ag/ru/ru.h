/*
   Copyright (c) 2026 Broadcom Limited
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

#ifndef _RU_H_
#define _RU_H_

#include "ru_config.h"
#include "ru_types.h"

#ifndef WRITE32
#define WRITE32(addr, value) (*((volatile uint32_t *)(uintptr_t)(addr)) = (value))
#endif

#ifndef READ32
#define READ32(addr) (*(volatile uint32_t *)(uintptr_t)(addr))
#endif

#ifndef WRITE64
#define WRITE64(addr, value) (*((volatile uint64_t *)(uintptr_t)(addr)) = (value))
#endif

#ifndef READ64
#define READ64(addr) (*(volatile uint64_t *)(uintptr_t)(addr))
#endif

#ifndef WRITE128
#define WRITE128(addr, value) (*((volatile __uint128_t *)(uintptr_t)(addr)) = (value))
#endif

#ifndef READ128
#define READ128(addr) (*(volatile __uint128_t *)(uintptr_t)(addr))
#endif

/* Utility macros for use by this library. */
#define RU_FLD_VAL_SET(reg, mask, shift, fld) (((reg) & ~(mask)) | (((fld) << (shift)) & (mask)))
#define RU_FLD_VAL_GET(reg, mask, shift) (((reg) & (mask)) >> (shift))
#define RU_REG_OFFSET(b,r) (RU_REG(b, r).addr[0])

#define RU_FLD_MASK(b, r, f) b ## _ ## r ## _ ## f ##_FIELD_MASK
#define RU_FLD_SHIFT(b, r, f) b ## _ ## r ## _ ## f ##_FIELD_SHIFT


/******************************************************************************
 * Register access functions
 ******************************************************************************/

/**
 * \brief Write a register
 *
 * This function writes a value to a register. If debugging is enabled the written value may be logged.
 *
 * \param blk_inst Block instance number
 * \param blk Register block record
 * \param reg Register record
 * \param val Value to write
 *
 * \return 0 if successful
 */
int ru_reg_write(ru_block_inst blk_inst, const ru_block_rec *blk, const ru_reg_rec *reg, uint64_t val);

#define RU_REG_WRITE32(i, b, r, v) WRITE32(RU_BLK(b).addr[i] + RU_REG_OFFSET(b, r), v)
#define RU_REG_WRITE64(i, b, r, v) WRITE64(RU_BLK(b).addr[i] + RU_REG_OFFSET(b, r), v)
#define RU_REG_WRITE(i, b, r, v) (RU_REG(b, r).size == 64) ? RU_REG_WRITE64(i, b, r, v) : RU_REG_WRITE32(i, b, r, (uint32_t)v)

/**
 * \brief Read a register
 *
 * This function reads a register. If debugging is enabled the value read may be logged.
 *
 * \param blk_inst Block instance number
 * \param blk Register block record
 * \param reg Register record
 * \param val Read back register value
 *
 * \return 0 if successful
 */
uint64_t ru_reg_read(ru_block_inst blk_inst, const ru_block_rec *blk, const ru_reg_rec *reg);

#if !RU_FUNCTION_REG_ACCESS
#define RU_REG_READ32(i, b, r) READ32(RU_BLK(b).addr[i] + RU_REG_OFFSET(b, r))
#define RU_REG_READ64(i, b, r) READ64(RU_BLK(b).addr[i] + RU_REG_OFFSET(b, r))
#define RU_REG_READ(i, b, r) ((RU_REG(b, r).size == 64) ? RU_REG_READ64(i, b, r) : RU_REG_READ32(i, b, r))
#else
#define RU_REG_READ(i, b, r) ru_reg_read(i, &RU_BLK(b), &RU_REG(b, r))
#define RU_REG_READ32 RU_REG_READ
#define RU_REG_READ64 RU_REG_READ
#endif
#define RU_REG_READ_IN_PLACE(i, b, r, var) (var = RU_REG_READ(i, b, r))
#define RU_REG_READ_IN_PLACE32(i, b, r, var) (var = RU_REG_READ32(i, b, r))
#define RU_REG_READ_IN_PLACE64(i, b, r, var) (var = RU_REG_READ64(i, b, r))

/**
 * \brief Write a RAM mapped register
 *
 * This function writes a instace of a RAM mapped register (i.e. a RAM that is an indexable table of identical
 * registers). If debugging is enabled the value written value may be logged.
 *
 * Up to 2 RAM indices are supported.
 * Most RAMs only use a single index (second index = 0).
 *
 * \param blk_inst Block instance number
 * \param ram_idx1 RAM index value 1 (aligned to the size of the register)
 * \param ram_idx2 RAM index value 2 (aligned to the size of the register, usually unused = 0)
 * \param blk Register block record
 * \param reg Register record
 * \param val Value to write
 *
 * \return 0 if successful
 */
int ru_reg_ram_write(
    ru_block_inst blk_inst,
    ru_ram_addr ram_idx1,
    ru_ram_addr ram_idx2,
    const ru_block_rec *blk,
    const ru_reg_rec *reg,
    uint64_t val);

#if !RU_FUNCTION_REG_ACCESS
#define RU_REG_RAM_WRITE32(i, a, b, r, v) WRITE32(RU_BLK(b).addr[i] + RU_REG_OFFSET(b, r) + (RU_REG(b, r).array1.skip * (a)), v)
#define RU_REG_RAM_WRITE64(i, a, b, r, v) WRITE64(RU_BLK(b).addr[i] + RU_REG_OFFSET(b, r) + (RU_REG(b, r).array1.skip * (a)), v)
#define RU_REG_RAM_WRITE128(i, a, b, r, v) WRITE128(RU_BLK(b).addr[i] + RU_REG_OFFSET(b, r) + (RU_REG(b, r).array1.skip * (a)), v)
#define RU_REG_RAM_WRITE(i, a, b, r, v) (RU_REG(b, r).size == 64) ? RU_REG_RAM_WRITE64(i, a, b, r, v) : RU_REG_RAM_WRITE32(i, a, b, r, (uint32_t)v)
#define RU_REG_RAM2_WRITE32(i, a1, a2, b, r, v) WRITE32(RU_BLK(b).addr[i] + RU_REG_OFFSET(b, r) + (RU_REG(b, r).array1.skip * (a1)) + (RU_REG(b, r).array2.skip * (a2)), v)
#define RU_REG_RAM2_WRITE64(i, a1, a2, b, r, v) WRITE64(RU_BLK(b).addr[i] + RU_REG_OFFSET(b, r) + (RU_REG(b, r).array1.skip * (a1)) + (RU_REG(b, r).array2.skip * (a2)), v)
#define RU_REG_RAM2_WRITE128(i, a1, a2, b, r, v) WRITE128(RU_BLK(b).addr[i] + RU_REG_OFFSET(b, r) + (RU_REG(b, r).array1.skip * (a1)) + (RU_REG(b, r).array2.skip * (a2)), v)
#define RU_REG_RAM2_WRITE(i, a1, a2, b, r, v) (RU_REG(b, r).size == 64) ? RU_REG_RAM2_WRITE64(i, a1, a2, b, r, v) : RU_REG_RAM2_WRITE32(i, a1, a2, b, r, (uint32_t)v)
#else
#define RU_REG_RAM_WRITE(i, a, b, r, v) ru_reg_ram_write(i, a, 0, &RU_BLK(b), &RU_REG(b, r), v)
#define RU_REG_RAM_WRITE32 RU_REG_RAM_WRITE
#define RU_REG_RAM_WRITE64 RU_REG_RAM_WRITE
#define RU_REG_RAM_WRITE128 RU_REG_RAM_WRITE
#define RU_REG_RAM2_WRITE(i, a1, a2, b, r, v) ru_reg_ram_write(i, a1, a2, &RU_BLK(b), &RU_REG(b, r), v)
#define RU_REG_RAM2_WRITE32 RU_REG_RAM2_WRITE
#define RU_REG_RAM2_WRITE64 RU_REG_RAM2_WRITE
#define RU_REG_RAM2_WRITE128 RU_REG_RAM2_WRITE
#endif

/**
 * \brief Read a RAM mapped register
 *
 * This function reads a instace of a RAM mapped register (i.e. a RAM that is an indexable table of identical
 * registers). If debugging is enabled the value read may be logged.
 *
 * Up to 2 RAM indices are supported.
 * Most RAMs only use a single index (second index = 0).
 *
 * \param blk_inst Block instance number
 * \param ram_idx1 RAM index value 1 (aligned to the size of the register)
 * \param ram_idx2 RAM index value 2 (aligned to the size of the register, usually unused = 0)
 * \param blk Register block record
 * \param reg Register record
 * \param val Read back register value
 *
 * \return 0 if successful
 */
uint64_t ru_reg_ram_read(
    ru_block_inst blk_inst,
    ru_ram_addr ram_idx1,
    ru_ram_addr ram_idx2,
    const ru_block_rec *blk,
    const ru_reg_rec *reg);

#if !RU_FUNCTION_REG_ACCESS
#define RU_REG_RAM_READ32(i, a, b, r) READ32(RU_BLK(b).addr[i] + RU_REG_OFFSET(b, r) + (RU_REG(b, r).array1.skip * (a)))
#define RU_REG_RAM_READ64(i, a, b, r) READ64(RU_BLK(b).addr[i] + RU_REG_OFFSET(b, r) + (RU_REG(b, r).array1.skip * (a)))
#define RU_REG_RAM_READ(i, a, b, r) ((RU_REG(b, r).size == 64) ? RU_REG_RAM_READ64(i, a, b, r) : RU_REG_RAM_READ32(i, a, b, r))
#define RU_REG_RAM2_READ32(i, a1, a2, b, r) READ32(RU_BLK(b).addr[i] + RU_REG_OFFSET(b, r) + (RU_REG(b, r).array1.skip * (a1)) + (RU_REG(b, r).array2.skip * (a2)))
#define RU_REG_RAM2_READ64(i, a1, a2, b, r) READ64(RU_BLK(b).addr[i] + RU_REG_OFFSET(b, r) + (RU_REG(b, r).array1.skip * (a1)) + (RU_REG(b, r).array2.skip * (a2)))
#define RU_REG_RAM2_READ(i, a1, a2, b, r) ((RU_REG(b, r).size == 64) ? RU_REG_RAM2_READ64(i, a1, a2, b, r) : RU_REG_RAM2_READ32(i, a1, a2, b, r))
#else
#define RU_REG_RAM_READ(i, a, b, r) ru_reg_ram_read(i, a, 0, &RU_BLK(b), &RU_REG(b, r))
#define RU_REG_RAM_READ32 RU_REG_RAM_READ
#define RU_REG_RAM_READ64 RU_REG_RAM_READ
#define RU_REG_RAM2_READ(i, a1, a2, b, r) ru_reg_ram_read(i, a1, a2, &RU_BLK(b), &RU_REG(b, r))
#define RU_REG_RAM2_READ32 RU_REG_RAM2_READ
#define RU_REG_RAM2_READ64 RU_REG_RAM2_READ
#endif
#define RU_REG_RAM_READ_IN_PLACE(i, a, b, r, var) (var = RU_REG_RAM_READ(i, a, b, r))
#define RU_REG_RAM_READ_IN_PLACE32(i, a, b, r, var) (var = RU_REG_RAM_READ32(i, a, b, r))
#define RU_REG_RAM_READ_IN_PLACE64(i, a, b, r, var) (var = RU_REG_RAM_READ64(i, a, b, r))
#define RU_REG_RAM2_READ_IN_PLACE(i, a1, a2, b, r, var) (var = RU_REG_RAM2_READ(i, a1, a2, b, r))
#define RU_REG_RAM2_READ_IN_PLACE32(i, a1, a2, b, r, var) (var = RU_REG_RAM2_READ32(i, a1, a2, b, r))
#define RU_REG_RAM2_READ_IN_PLACE64(i, a1, a2, b, r, var) (var = RU_REG_RAM2_READ64(i, a1, a2, b, r))

/**
 * \brief Set a register field
 *
 * This function sets a field in a register. The value if applied to the supplied old register value and returned. If
 * debbuging is enabled an assertion will be raised if the field is out of range with range being determined by the
 * width of the field. If the field is out of range it will not be set and the original old value will be returned.
 *
 * \param blk_inst Block instance number
 * \param blk Register block record
 * \param reg Register record
 * \param fld Register field record
 * \param reg_val Old register value to write in to
 * \param fld_val Field value to write
 *
 * \return val with new field value applied
 */
uint64_t ru_field_set(
    ru_block_inst blk_inst,
    const ru_block_rec *blk,
    const ru_reg_rec *reg,
    const ru_field_rec *fld,
    uint64_t reg_val,
    uint64_t fld_val);

#if !RU_FUNCTION_REG_ACCESS
#define RU_FIELD_SET(i, b, r, f, rv, fv) \
    (((rv) & ~RU_FLD_MASK(b, r, f)) | ((((uint64_t)fv) << RU_FLD_SHIFT(b, r, f)) & RU_FLD_MASK(b, r, f)))
#else
#define RU_FIELD_SET(i, b, r, f, rv, fv) \
    ru_field_set(i, &RU_BLK(b), &RU_REG(b, r), &RU_FLD(b, r, f), rv, fv)
#endif

/**
 * \brief Get a register field
 *
 * This function gets a field in a register. The value returned is justified to bit [0]. This function does not support
 * any debug features.
 *
 * \param blk_inst Block instance number
 * \param blk Register block record
 * \param reg Register record
 * \param fld Register field record
 * \param reg_val Old register value to read from
 *
 * \return Bit [0] justified field value
 */
uint64_t ru_field_get(
    ru_block_inst blk_inst,
    const ru_block_rec *blk,
    const ru_reg_rec *reg,
    const ru_field_rec *fld,
    uint64_t reg_val);

#if !RU_FUNCTION_REG_ACCESS
#define RU_FIELD_GET(i, b, r, f, rv) \
    (((rv)&RU_FLD_MASK(b, r, f)) >> RU_FLD_SHIFT(b, r, f))
#else
#define RU_FIELD_GET(i, b, r, f, rv) ru_field_get(i, &RU_BLK(b), &RU_REG(b, r), &RU_FLD(b, r, f), rv)
#endif

/**
 * \brief Write a field in a register
 *
 * This function performs a read modify write action on a given register setting the desired field in the process. The
 * same logging and field checking applies as ru_reg_write, ru_reg_read, and ru_field_set. This function should be used
 * when it is desirable to only write a single field in a register.
 *
 * \param blk_inst Block instance number
 * \param blk Register block record
 * \param reg Register record
 * \param fld Register field record
 * \param fld_val Field value to write
 */
void ru_field_write(
    ru_block_inst blk_inst,
    const ru_block_rec *blk,
    const ru_reg_rec *reg,
    const ru_field_rec *fld,
    uint64_t fld_val);

#if !RU_FUNCTION_REG_ACCESS
#define RU_FIELD_WRITE(i, b, r, f, fv)         \
    do                                         \
    {                                          \
        uint64_t rv;                           \
        RU_REG_READ_IN_PLACE(i, b, r, rv);     \
        rv = RU_FIELD_SET(i, b, r, f, rv, fv); \
        RU_REG_WRITE(i, b, r, v);              \
    } while (0)
#else
#define RU_FIELD_WRITE(i, b, r, f, fv) ru_field_write(i, &RU_BLK(b) & RU_REG(b, r), &RU_FLD(b, r, f), fv)
#endif

/**
 * \brief Read a field from a register
 *
 * This function reads a register and returns a given field. The same logging as ru_reg_read applies. This function
 * should be called when on a single field is required from a register.
 *
 * \param blk_inst Block instance number
 * \param blk Register block record
 * \param reg Register record
 * \param fld Register field record
 *
 * \return Bit [0] justified field value
 */
uint64_t ru_field_read(
    ru_block_inst blk_inst,
    const ru_block_rec *blk,
    const ru_reg_rec *reg,
    const ru_field_rec *fld);

#if !RU_FUNCTION_REG_ACCESS
#define RU_FIELD_READ(i, b, r, f) RU_FIELD_GET(i, b, r, f, RU_REG_READ(i, b, r))
#else
#define RU_FIELD_READ(i, b, r, f) ru_field_read(i, &RU_BLK(b), &RU_REG(b, r), &RU_FLD(b, r, f))
#endif

#endif /* End of file ru.h */
