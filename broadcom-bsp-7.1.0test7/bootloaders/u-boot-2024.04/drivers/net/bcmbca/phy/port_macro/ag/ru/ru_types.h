// SPDX-License-Identifier: GPL-2.0+
/*
 * Copyright (c) 2026 Broadcom Limited
 * All Rights Reserved
 */

#ifndef _RU_TYPES_H_
#define _RU_TYPES_H_

#include "ru_config.h"

typedef enum
{
    ru_access_read      = 0x01,         /*< Read only */
    ru_access_write     = 0x02,         /*< Write only */
    ru_access_rw        = 0x03          /*< Read/write */
} ru_access;

typedef struct
{
    const char *name;                   /*< Name of field from reg spec */
#if RU_INCLUDE_DESC
    const char *title;                  /*< Short title of the field */
    const char *desc;                   /*< Detail description */
#endif
    uint64_t mask[1];                   /*< Field bit mask (value can differ between chip revs) */
    uint32_t bits[1];                   /*< Field bit width (value can differ between chip revs) */
    uint32_t shift[1];                  /*< Field bit offset (value can differ between chip revs) */
    uint64_t defval;                    /*< Field default value */
#if RU_INCLUDE_ACCESS
    ru_access access;                   /*< Field read/write access */
#endif
} ru_field_rec;                         /*< Field info record */

typedef struct
{
    uint32_t len;                       /*< Number of elements in the array (0 if no array present) */
    uint32_t skip;                      /*< Number of bytes to skip to get to the next array element (0 if no array present) */
} ru_array_info;                        /*< Info about a containing array (can be nested with other arrays) */
typedef struct
{
    const char *name;                   /*< Name of register from reg spec */
#if RU_INCLUDE_DESC
    const char *title;                  /*< Short title of the register */
    const char *desc;                   /*< Detail description */
#endif
    uint32_t size;                      /*< Size of the register in bits */
    uint32_t addr[1];                   /*< Block relative register address */
    ru_array_info array1;               /*< Information about the 1st-level containing array, if present */
    ru_array_info array2;               /*< Information about the 2nd-level containing array, if present */
    uint32_t log_idx;                   /*< Register ID for debug logging */
#if RU_INCLUDE_ACCESS
    ru_access access;                   /*< Register read/write access */
#endif
#if RU_INCLUDE_FIELD_DB
    uint32_t field_count;               /*< Number of fields, private */
    const ru_field_rec **fields;        /*< All fields for register, private */
#endif
} ru_reg_rec;                           /*< Register info record */

typedef struct
{
    const char *name;                   /*< Name of the block */
    uint32_t size[1];                   /*< Full block size in bytes */
    unsigned long *addr;                /*< Block base addresses */
    uint32_t addr_count;                /*< Number of block instances */
    uint32_t reg_count;                 /*< Number of registers, private */
    const ru_reg_rec **regs;            /*< All registers for block, private */
} ru_block_rec;                         /*< Info for a block instance */

#define RU_BLK(b) b##_BLOCK
#define RU_REG(b,r) b##_##r##_REG
#define RU_FLD(b,r,f) b##_##r##_##f##_FIELD

typedef uint8_t ru_block_inst;          /*< Multiple block instance index */
typedef uint32_t ru_ram_addr;           /*< Index for RAM mapped registers */

#endif /* End of file ru_types.h */
