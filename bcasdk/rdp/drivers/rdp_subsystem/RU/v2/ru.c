/*
<:copyright-BRCM:2016:proprietary:standard

   Copyright (c) 2016 Broadcom 
   All Rights Reserved

 This program is the proprietary software of Broadcom and/or its
 licensors, and may only be used, duplicated, modified or distributed pursuant
 to the terms and conditions of a separate, written license agreement executed
 between you and Broadcom (an "Authorized License").  Except as set forth in
 an Authorized License, Broadcom grants no license (express or implied), right
 to use, or waiver of any kind with respect to the Software, and Broadcom
 expressly reserves all rights in and to the Software and all intellectual
 property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.

 Except as expressly set forth in the Authorized License,

 1. This program, including its structure, sequence and organization,
    constitutes the valuable trade secrets of Broadcom, and you shall use
    all reasonable efforts to protect the confidentiality thereof, and to
    use this information only in connection with your use of Broadcom
    integrated circuit products.

 2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
    AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
    WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
    RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
    ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
    FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
    COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
    TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
    PERFORMANCE OF THE SOFTWARE.

 3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
    ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
    INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
    WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
    IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
    OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
    SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
    SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
    LIMITED REMEDY.
:>
*/

/**
 * $Id: //xpon_co_tools/cur/hal_generator/libru/ru.c#15 $
 * $Date: 2020/05/20 $
 */

/**
 * \brief Register Utilities functional implementation
 */

#include "ru.h"
#include "ru_config.h"
#include "ru_chip.h"

#define READ_VALUE_UNAVAILABLE 0xdeadbeef

/* Low-level debug print used for debugging ru itself. */
#define RU_DEBUG_PRINT(...)

static ru_sorted_blocks sorted_blocks;

#if RU_SIMULATION
static int ru_ram_reg_range_enabled = 1;
static uint64_t ru_reg_space[RU_REG_COUNT];
static int ru_sim_udp_socket = -1;

WRITE32_p WRITE32 = ru_sim_driver_write32;
READ32_p READ32 = ru_sim_driver_read32;

WRITE64_p WRITE64 = ru_sim_driver_write64;
READ64_p READ64 = ru_sim_driver_read64;

#endif

#if RU_SIMULATION && RU_INCLUDE_FIELD_DB

/* enabling this shows prints the entire block/register/field list */
#define RU_INIT_VERBOSE 0

/*
 *  fill the off line register values with the default value.
 *  NOTE: must be called after RU_ALL_BLOCKS is set in ru_init().
 */
static void ru_field_defaults_write(void)
{
    const ru_block_rec *blk;
    const ru_reg_rec *reg;
    ru_block_inst blk_inst = 0;
    uint32_t reg_idx;

    do
    {
        blk = RU_ALL_BLOCKS[blk_inst];

#if RU_INIT_VERBOSE
        puts("START BLK");
        printf(" %s addresses=%d regs=%d\n", blk->name, blk->addr_count[RU_CHIP_REV_IDX_GET()], blk->reg_count);

        puts("  START REG");
#endif

        reg_idx = 0;
        for (reg_idx = 0; reg_idx < blk->reg_count; reg_idx++)
        {
            uint32_t fld_idx;

            reg = blk->regs[reg_idx];

#if RU_INIT_VERBOSE
            printf("   %-32s fields=%d\n", reg->name, reg->field_count);
            puts("    START FLD");
#endif

            for (fld_idx = 0; fld_idx < reg->field_count; fld_idx++)
            {
                const ru_field_rec *fld = reg->fields[fld_idx];
                uint64_t reg_read_val;

#if RU_INIT_VERBOSE
                printf("     %-32s 0x%X\n", fld->name, fld->defval);
#endif

                /* finally write the default value to the simulated register */
                ru_reg_space[reg->log_idx] = fld->defval;

                reg_read_val = ru_reg_space[reg->log_idx];
                if (reg_read_val != fld->defval)
                {
                    printf(
                        "ERROR: register read back 0x%" PRIx64 " and compare to default 0x%" PRIx64 "failed\n",
                        reg_read_val,
                        fld->defval);
                }
            }

#if RU_INIT_VERBOSE
            puts("    END FLD");
#endif
        }

#if RU_INIT_VERBOSE
        puts("END REG");
#endif

    } while (RU_ALL_BLOCKS[++blk_inst] != NULL);

#if RU_INIT_VERBOSE
    puts("END BLK\n");
#endif
}
#endif

void ru_init(void)
{
#if RU_SIMULATION && RU_INCLUDE_FIELD_DB
    ru_field_defaults_write();
#endif
}

/******************************************************************************
 * Find by name utilities
 ******************************************************************************/
const ru_block_rec *ru_block_name_find(const char *name)
{
    int blk_idx = 0;
    const ru_block_rec *blk = RU_ALL_BLOCKS[blk_idx];

    while (blk)
    {
        if (strcmp(blk->name, name) == 0)
            break;
        blk = RU_ALL_BLOCKS[++blk_idx];
    }
    return blk;
}

const ru_reg_rec *ru_reg_name_find(
    ru_block_inst blk_inst,
    const ru_block_rec *block,
    const char *name)
{
    int i;
    const ru_reg_rec *reg = NULL;

    for (i = 0; i < block->reg_count; i++)
    {
        if (strcmp(block->regs[i]->name, name) == 0)
        {
            reg = block->regs[i];
            break;
        }
    }
    return reg;
}

#if RU_INCLUDE_FIELD_DB
const ru_field_rec *ru_field_name_find(const ru_reg_rec *reg, const char *name)
{
    int i;
    const ru_field_rec *fld = NULL;

    for (i = 0; i < reg->field_count; i++)
    {
        if (strcmp(reg->fields[i]->name, name) == 0)
        {
            fld = reg->fields[i];
            break;
        }
    }
    return fld;
}
#endif

/******************************************************************************
 * Find by register address
 ******************************************************************************/
int ru_block_addr_find(intptr_t addr, ru_block_inst *blk_inst, const ru_block_rec **block)
{
    int chip_rev_idx = RU_CHIP_REV_IDX_GET();
    int rc = -1;
    ru_block_inst blk_idx = 0;
    const ru_block_rec *blk = RU_ALL_BLOCKS[blk_idx];
    uint32_t reg_idx;

    while (blk)
    {
        for (reg_idx = 0; reg_idx < blk->reg_count; reg_idx++)
        {
            for (*blk_inst = 0;
                 *blk_inst < blk->addr_count[chip_rev_idx];
                 (*blk_inst)++)
            {
                for (reg_idx = 0; reg_idx < blk->reg_count; ++reg_idx)
                {
                    if (blk->regs[reg_idx]->addr[chip_rev_idx] + blk->addr[chip_rev_idx][*blk_inst] == addr)
                    {
                        *block = blk;
                        return 0;
                    }
                }
            }
        }
        blk = RU_ALL_BLOCKS[++blk_idx];
    }

    return rc;
}

int ru_reg_addr_find(
    intptr_t addr,
    ru_block_inst *blk_inst,
    const ru_block_rec **block,
    const ru_reg_rec **reg)
{
    int chip_rev_idx = RU_CHIP_REV_IDX_GET();
    int rc = -1;
    ru_block_inst blk_idx = 0;
    const ru_block_rec *blk = RU_ALL_BLOCKS[blk_idx];
    uint32_t reg_idx;

    while (blk)
    {
        for (reg_idx = 0; reg_idx < blk->reg_count; reg_idx++)
        {
            for (*blk_inst = 0;
                 *blk_inst < blk->addr_count[chip_rev_idx];
                 (*blk_inst)++)
            {
                for (reg_idx = 0; reg_idx < blk->reg_count; ++reg_idx)
                {
                    if (blk->regs[reg_idx]->addr[chip_rev_idx] + blk->addr[chip_rev_idx][*blk_inst] == addr)
                    {
                        *block = blk;
                        *reg = blk->regs[reg_idx];
                        return 0;
                    }
                }
            }
        }
        blk = RU_ALL_BLOCKS[++blk_idx];
    }

    return rc;
}

/*****************************************************************************
 * Some helpers functions for blocks and registers
 **************************************************************************** */
const ru_block_rec *ru_block_get_next_block(int *itr_idx)
{
    int blk_idx;
    const ru_block_rec *blk = NULL;

    if (*itr_idx < 0)
        blk_idx = 0;
    else if (*itr_idx >= RU_BLOCK_COUNT)
        blk_idx = -1;
    else
        blk_idx = *itr_idx + 1;

    if (blk_idx >= 0)
        blk = RU_ALL_BLOCKS[blk_idx];

    if (blk)
        *itr_idx = blk_idx;
    else
        *itr_idx = -1;

    return blk;
}

const ru_reg_rec *ru_reg_get_next_reg(const ru_block_rec *block, int *itr_idx)
{
    int i;
    const ru_reg_rec *reg = NULL;

    if (*itr_idx < 0)
        i = 0;
    else if (*itr_idx >= block->reg_count - 1)
        i = -1;
    else
        i = *itr_idx + 1;

    if (i >= 0)
        reg = block->regs[i];

    *itr_idx = i;
    return reg;
}

int ru_block_get_block_size(uint32_t blk_idx)
{
    int chip_rev_idx = RU_CHIP_REV_IDX_GET();

    if (blk_idx >= RU_BLOCK_COUNT || !RU_ALL_BLOCKS[blk_idx])
        return 0;

    return RU_ALL_BLOCKS[blk_idx]->size[chip_rev_idx];
}

int ru_block_get_block_size_by_name(const char *name)
{
    int blk_idx = 0;
    const ru_block_rec *blk = RU_ALL_BLOCKS[blk_idx];

    while (blk)
    {
        if (strcmp(blk->name, name) == 0)
            break;
        blk = RU_ALL_BLOCKS[++blk_idx];
    }

    return ru_block_get_block_size(blk_idx);
}

/******************************************************************************
 * Print parsed register value
 ******************************************************************************/
int ru_reg_print(
    ru_block_inst blk_inst,
    const ru_block_rec *block,
    const ru_reg_rec *reg,
    ru_ram_addr reg_inst,
    ru_ram_addr reg_inst2,
    uint64_t value,
    int print_field_db)
{
    int i;
    if (reg->array1.len > 0 && reg->array2.len > 0)
    {
        RU_PRINT(
            "%s.%s[%d][%d/%d][%d/%d]@0x%08lX+%04X{0x%08lX}: 0x%08" PRIx64 "\n",
            block->name,
            reg->name,
            blk_inst,
            reg_inst,
            reg->array1.len,
            reg_inst2,
            reg->array2.len,
            block->addr[RU_CHIP_REV_IDX_GET()][blk_inst],
            reg->addr[RU_CHIP_REV_IDX_GET()] + reg->array1.skip * reg_inst + reg->array2.skip * reg_inst2,
            (block->addr[RU_CHIP_REV_IDX_GET()][blk_inst] + reg->addr[RU_CHIP_REV_IDX_GET()] + reg->array1.skip * reg_inst + reg->array2.skip * reg_inst2),
            value);
    }
    else if (reg->array1.len > 0)
    {
        RU_PRINT(
            "%s.%s[%d][%d/%d]@0x%08lX+%04X{0x%08lX}: 0x%08" PRIx64 "\n",
            block->name,
            reg->name,
            blk_inst,
            reg_inst,
            reg->array1.len,
            block->addr[RU_CHIP_REV_IDX_GET()][blk_inst],
            reg->addr[RU_CHIP_REV_IDX_GET()] + reg->array1.skip * reg_inst,
            (block->addr[RU_CHIP_REV_IDX_GET()][blk_inst] + reg->addr[RU_CHIP_REV_IDX_GET()] + reg->array1.skip * reg_inst),
            value);
    }
    else
    {
        RU_PRINT(
            "%s.%s[%d]@0x%08lX+%04X{0x%08lX}: 0x%08" PRIx64 "\n",
            block->name,
            reg->name,
            blk_inst,
            block->addr[RU_CHIP_REV_IDX_GET()][blk_inst],
            reg->addr[RU_CHIP_REV_IDX_GET()],
            (block->addr[RU_CHIP_REV_IDX_GET()][blk_inst] + reg->addr[RU_CHIP_REV_IDX_GET()]),
            value);
    }
#if RU_INCLUDE_FIELD_DB
    if (print_field_db)
    {
        for (i = 0; i < reg->field_count; i++)
        {
            if (reg->fields[i]->shift[RU_CHIP_REV_IDX_GET()] != RU_NO_FIELD)
            {
                RU_PRINT(
                    "    %s[%d:%d]: 0x%" PRIx64 "\n",
                    reg->fields[i]->name,
                    reg->fields[i]->shift[RU_CHIP_REV_IDX_GET()] + reg->fields[i]->bits[RU_CHIP_REV_IDX_GET()] - 1,
                    reg->fields[i]->shift[RU_CHIP_REV_IDX_GET()],
                    ru_field_get(blk_inst, block, reg, reg->fields[i], value));
            }
        }
    }
#else
    (void)i;
    (void)print_field_db;
#endif
    return 0;
}

int ru_reg_addr_print(intptr_t addr, uint64_t value)
{
    ru_block_inst blk_inst;
    const ru_block_rec *block;
    const ru_reg_rec *reg;
    int rc;

    if (!(rc = ru_reg_addr_find(addr, &blk_inst, &block, &reg)))
        ru_reg_print(blk_inst, block, reg, 0, 0, value, 1);

    return rc;
}

int ru_reg_name_print(ru_block_inst blk_inst, const char *bname, const char *rname, uint64_t value)
{
    const ru_block_rec *block;
    const ru_reg_rec *reg;
    int rc = -1;

    block = ru_block_name_find(bname);
    if (block)
    {
        reg = ru_reg_name_find(blk_inst, block, rname);
        if (reg)
            rc = ru_reg_print(blk_inst, block, reg, 0, 0, value, 1);
    }

    return rc;
}

/******************************************************************************
 * Register logging functions
 ******************************************************************************/

typedef struct
{
    uint32_t timestamp;
    ru_log_type type;
    ru_block_inst inst;
    const ru_block_rec *blk;
    const ru_reg_rec *reg;
    uint64_t val;
} ru_log_node;

typedef struct
{
    uint8_t enabled;
    uint32_t rptr;
    uint32_t wptr;
    ru_log_node log[RU_LOG_SIZE];
} ru_log;

typedef struct
{
    uint32_t ref_count;
    ru_log_type type;
    ru_log_op op;
    uint64_t mask;
    uint64_t val;
} ru_rule;

#if RU_RULE_POOL_SIZE > 0
static ru_rule ru_rule_pool[RU_RULE_POOL_SIZE];
static ru_rule *ru_reg_rules[RU_REG_COUNT];
#endif
#if RU_RULE_POOL_SIZE > 0 || RU_RULE_ALWAYS_MATCH
static uint8_t ru_logging_immediate;
static ru_log ru_reg_log;
#endif

#if RU_FIELD_CHECK_ENABLE
static uint8_t ru_field_check_enable;
#endif

#if RU_RULE_POOL_SIZE > 0
static ru_rule *ru_reg_rule_alloc(
    ru_log_type type,
    ru_log_op op,
    uint64_t mask,
    uint64_t val)
{
    uint32_t i;

    for (i = 0; i < RU_RULE_POOL_SIZE; ++i)
    {
        if (ru_rule_pool[i].type == type &&
            ru_rule_pool[i].op == op &&
            ru_rule_pool[i].mask == mask &&
            ru_rule_pool[i].val == val)
        {
            return &ru_rule_pool[i];
        }
    }
    for (i = 0; i < RU_RULE_POOL_SIZE; ++i)
    {
        if (ru_rule_pool[i].ref_count == 0)
        {
            ru_rule_pool[i].type = type;
            ru_rule_pool[i].op = op;
            ru_rule_pool[i].mask = mask;
            ru_rule_pool[i].val = val;
            return &ru_rule_pool[i];
        }
    }
    return NULL;
}
#endif /* RU_RULE_POOL_SIZE > 0 */

#if RU_RULE_POOL_SIZE > 0
void ru_reg_rule_set(
    ru_block_inst blk_inst,
    const ru_block_rec *blk,
    const ru_reg_rec *reg,
    ru_log_type type,
    ru_log_op op,
    uint64_t mask,
    uint64_t val)
{
    if (type == ru_log_none && ru_reg_rules[reg->log_idx] != NULL)
    {
        ru_reg_rules[reg->log_idx]->ref_count--;
    }
    else
    {
        ru_reg_rules[reg->log_idx] = ru_reg_rule_alloc(type, op, mask, val);
        ru_reg_rules[reg->log_idx]->ref_count++;
        if (ru_reg_rules[reg->log_idx] == NULL)
        {
            RU_PRINT("ASSERT: Could not allocated logging rule for register %s_%s\n", blk->name, reg->name);
            RU_ASSERT();
        }
        else
        {
            ru_reg_rules[reg->log_idx]->ref_count++;
        }
    }
}
#endif /* RU_RULE_POOL_SIZE > 0 */

#if RU_RULE_POOL_SIZE > 0
void ru_block_rule_set(
    ru_block_inst blk_inst,
    const ru_block_rec *blk,
    ru_log_type type,
    ru_log_op op,
    uint64_t mask,
    uint64_t val)
{
    int reg_idx;

    for (reg_idx = 0; reg_idx < blk->reg_count; reg_idx++)
    {
        ru_reg_rule_set(blk_inst, blk, blk->regs[reg_idx], type, op, mask, val);
    }
}
#endif /* RU_RULE_POOL_SIZE > 0 */

#if RU_RULE_POOL_SIZE > 0
static int ru_reg_rule_exec(
    ru_log_type type,
    ru_block_inst blk_inst,
    const ru_block_rec *blk,
    const ru_reg_rec *reg,
    uint64_t val)
{
    int result = 0;

    if (ru_reg_rules[reg->log_idx] && (ru_reg_rules[reg->log_idx]->type & type))
    {
        val &= ru_reg_rules[reg->log_idx]->mask;
        switch (ru_reg_rules[reg->log_idx]->op)
        {
        case ru_op_equal:
            result = (val == ru_reg_rules[reg->log_idx]->val);
            break;
        case ru_op_not_equal:
            result = (val != ru_reg_rules[reg->log_idx]->val);
            break;
        case ru_op_greater_than:
            result = (val > ru_reg_rules[reg->log_idx]->val);
            break;
        case ru_op_less_than:
            result = (val < ru_reg_rules[reg->log_idx]->val);
            break;
        default:
            result = 0;
            break;
        }
    }

    return result;
}
#endif /* RU_RULE_POOL_SIZE > 0 */

#if RU_RULE_POOL_SIZE > 0 || RU_RULE_ALWAYS_MATCH
static void ru_log_register_unlocked(
    ru_log_type type,
    ru_block_inst blk_inst,
    const ru_block_rec *blk,
    const ru_reg_rec *reg,
    uint64_t val,
    uint64_t **rv)
{
#if RU_RULE_POOL_SIZE > 0
    if (ru_reg_rule_exec(ru_log_write, blk_inst, blk, reg, val))
#elif RU_RULE_ALWAYS_MATCH
    if (1)
#else
    if (0)
#endif
    {
        ru_reg_log.log[ru_reg_log.wptr].timestamp = RU_TIMESTAMP_US();
        ru_reg_log.log[ru_reg_log.wptr].inst = blk_inst;
        ru_reg_log.log[ru_reg_log.wptr].blk = blk;
        ru_reg_log.log[ru_reg_log.wptr].reg = reg;
        ru_reg_log.log[ru_reg_log.wptr].type = type;
        ru_reg_log.log[ru_reg_log.wptr].val = val;
        /* Add the option to log the read value later (by the caller), after this function returns. */
        if (rv)
            *rv = &ru_reg_log.log[ru_reg_log.wptr].val;

        /* Check for buffer wrap */
        ru_reg_log.wptr++;
        ru_reg_log.wptr %= RU_LOG_SIZE;
        if (ru_reg_log.wptr == ru_reg_log.rptr)
        {
            ru_reg_log.rptr++;
            ru_reg_log.rptr %= RU_LOG_SIZE;
        }
    }
}

void ru_log_register(
    ru_log_type type,
    ru_block_inst blk_inst,
    const ru_block_rec *blk,
    const ru_reg_rec *reg,
    uint64_t val,
    uint64_t **rv)
{
    unsigned long flags = RU_FASTLOCK_LOCK();

    ru_log_register_unlocked(type, blk_inst, blk, reg, val, rv);
    RU_FASTLOCK_UNLOCK(flags);

    if (ru_logging_immediate)
    {
        ru_log_dump();
    }
}

static void ru_log_purge(void)
{
    unsigned long flags = RU_FASTLOCK_LOCK();
    while (ru_reg_log.rptr != ru_reg_log.wptr)
    {
        ru_reg_log.rptr++;
        ru_reg_log.rptr %= RU_LOG_SIZE;
    }
    RU_FASTLOCK_UNLOCK(flags);
}
#endif /* RU_RULE_POOL_SIZE > 0 || RU_RULE_ALWAYS_MATCH */

uint32_t ru_log_dump(void)
{
    uint32_t count = 0;
#if RU_RULE_POOL_SIZE > 0 || RU_RULE_ALWAYS_MATCH
    ru_log_node *node;
    unsigned long flags = RU_FASTLOCK_LOCK();

    RU_DEBUG_PRINT("rptr=%u, wptr=%u\n", ru_reg_log.rptr, ru_reg_log.wptr);
    while (ru_reg_log.rptr != ru_reg_log.wptr)
    {
        node = &ru_reg_log.log[ru_reg_log.rptr];
        if (node->type == ru_log_read)
        {
            RU_DEBUG_PRINT("%u READ ", node->timestamp);
        }
        else
        {
            RU_DEBUG_PRINT("%u WRITE ", node->timestamp);
        }

        ru_reg_print(node->inst, node->blk, node->reg, 0, 0, node->val, 0);
        ru_reg_log.rptr++;
        ru_reg_log.rptr %= RU_LOG_SIZE;
        count++;
    }
    RU_DEBUG_PRINT("count=%u\n", count);
    RU_FASTLOCK_UNLOCK(flags);
#endif /* RU_RULE_POOL_SIZE > 0 || RU_RULE_ALWAYS_MATCH */
    return count;
}

void ru_immediate_log_enable(int enable)
{
#if RU_RULE_POOL_SIZE > 0 || RU_RULE_ALWAYS_MATCH
    ru_log_purge();
    ru_logging_immediate = enable;
#endif /* RU_RULE_POOL_SIZE > 0 || RU_RULE_ALWAYS_MATCH */
}

void ru_field_bounds_check_enable(int enable)
{
#if RU_FIELD_CHECK_ENABLE
    ru_field_check_enable = enable;
#endif /* RU_FIELD_CHECK_ENABLE */
}

/******************************************************************************
 * Register access functions
 ******************************************************************************/

#if !RU_EXTERNAL_REGISTER_ADDRESSING

static inline void _ru_reg_write_direct(
    uint32_t bit_width,
    volatile intptr_t addr,
    uint64_t val)
{
    if (bit_width == 32)
    {
        WRITE32(addr, val);
    }
    else if (bit_width == 64)
    {
        WRITE64(addr, val);
    }
    else
    {
        RU_PRINT("ASSERT: reg bit width %d is not supported\n", bit_width);
        RU_ASSERT();
    }
}

static inline uint64_t _ru_reg_read_direct(
    uint32_t bit_width,
    volatile intptr_t addr)
{
    if (bit_width == 32)
    {
        return READ32(addr);
    }
    else if (bit_width == 64)
    {
        return READ64(addr);
    }
    else
    {
        RU_PRINT("ASSERT: reg bit width %d is not supported\n", bit_width);
        RU_ASSERT();
        return 0;
    }
}

int ru_reg_write(
    ru_block_inst blk_inst,
    const ru_block_rec *blk,
    const ru_reg_rec *reg,
    uint64_t val)
{
    int chip_rev_idx = RU_CHIP_REV_IDX_GET();
#if RU_RULE_POOL_SIZE > 0 || RU_RULE_ALWAYS_MATCH
    ru_log_register(ru_log_write, blk_inst, blk, reg, val, NULL);
#endif
#if RU_SIMULATION
    if (ru_ram_reg_range_enabled)
    {
        ru_reg_space[reg->log_idx] = val;
        return 0;
    }
#endif
    _ru_reg_write_direct(reg->size, blk->addr[chip_rev_idx][blk_inst] + reg->addr[chip_rev_idx], val);
    return 0;
}

uint64_t ru_reg_read(
    ru_block_inst blk_inst,
    const ru_block_rec *blk,
    const ru_reg_rec *reg)
{
    int chip_rev_idx = RU_CHIP_REV_IDX_GET();
#if RU_SIMULATION
    if (ru_ram_reg_range_enabled)
    {
#if RU_RULE_POOL_SIZE > 0 || RU_RULE_ALWAYS_MATCH
        ru_log_register(
            ru_log_read,
            blk_inst,
            blk, reg,
            ru_reg_space[reg->log_idx],
            NULL);
#endif
        return ru_reg_space[reg->log_idx];
    }
#endif
    uint64_t val;
    uint64_t *rv = &val; // Verify that rv points to something even if the log function does not assign it.

#if RU_RULE_POOL_SIZE > 0 || RU_RULE_ALWAYS_MATCH
    unsigned long flags = RU_FASTLOCK_LOCK();

    /* Because we want to log the read before actually reading (this is essential because the read operation might
     * cause an exception in some circumstances), we log a read value of 0. */
    ru_log_register_unlocked(ru_log_read, blk_inst, blk, reg, READ_VALUE_UNAVAILABLE, &rv);
#endif
    *rv = _ru_reg_read_direct(reg->size, blk->addr[chip_rev_idx][blk_inst] + reg->addr[chip_rev_idx]);

#if RU_RULE_POOL_SIZE > 0 || RU_RULE_ALWAYS_MATCH
    RU_FASTLOCK_UNLOCK(flags);
#endif

    return *rv;
}

int ru_reg_ram_write(
    ru_block_inst blk_inst,
    ru_ram_addr ram_idx1,
    ru_ram_addr ram_idx2,
    const ru_block_rec *blk,
    const ru_reg_rec *reg,
    uint64_t val)
{
    int chip_rev_idx = RU_CHIP_REV_IDX_GET();
#if RU_RULE_POOL_SIZE > 0 || RU_RULE_ALWAYS_MATCH
    ru_log_register(ru_log_write, blk_inst, blk, reg, val, NULL);
#endif
#if RU_SIMULATION
    if (ru_ram_reg_range_enabled)
    {
        /* Not supported */
        return 0;
    }
#endif
    _ru_reg_write_direct(reg->size, blk->addr[chip_rev_idx][blk_inst] + reg->addr[chip_rev_idx] + (reg->array1.skip * ram_idx1) + (reg->array2.skip * ram_idx2), val);
    return 0;
}

uint64_t ru_reg_ram_read(
    ru_block_inst blk_inst,
    ru_ram_addr ram_idx1,
    ru_ram_addr ram_idx2,
    const ru_block_rec *blk,
    const ru_reg_rec *reg)
{
#if RU_SIMULATION
    if (ru_ram_reg_range_enabled)
    {
        /* Not supported */
        return 0;
    }
#endif
    int chip_rev_idx = RU_CHIP_REV_IDX_GET();
    uint64_t val; //  Verity that rv points to something even if the log function does not assign it.
    uint64_t *rv = &val;

#if RU_RULE_POOL_SIZE > 0 || RU_RULE_ALWAYS_MATCH
    unsigned long flags = RU_FASTLOCK_LOCK();
    /* Because we want to log the read before actually reading (this is essential because the read operation might
     * cause an exception in some circumstances), we log a read value of 0. */
    ru_log_register_unlocked(ru_log_read, blk_inst, blk, reg, READ_VALUE_UNAVAILABLE, &rv);
#endif
    *rv = _ru_reg_read_direct(reg->size, blk->addr[chip_rev_idx][blk_inst] + reg->addr[chip_rev_idx] + (reg->array1.skip * ram_idx1) + (reg->array2.skip * ram_idx2));

#if RU_RULE_POOL_SIZE > 0 || RU_RULE_ALWAYS_MATCH
    RU_FASTLOCK_UNLOCK(flags);
#endif
    return *rv;
}

#endif /* !RU_EXTERNAL_REGISTER_ADDRESSING */

uint64_t ru_field_set(
    ru_block_inst blk_inst,
    const ru_block_rec *blk,
    const ru_reg_rec *reg,
    const ru_field_rec *fld,
    uint64_t reg_val,
    uint64_t fld_val)
{
    int chip_rev_idx = RU_CHIP_REV_IDX_GET();
#if RU_FIELD_CHECK_ENABLE
    if (ru_field_check_enable)
    {
        if (fld_val > (fld->mask[chip_rev_idx] >> fld->shift[chip_rev_idx]))
        {
            RU_ASSERT();
            RU_PRINT(
                "ASSERT: Field value out of range. Max 0x%" PRIx64 ", attempted 0x%" PRIx64 "\n",
                (fld->mask[chip_rev_idx] >> fld->shift[chip_rev_idx]), fld_val);
            RU_PRINT("  In field: %s.%s.%s\n", blk->name, reg->name, fld->name);
            return reg_val;
        }
    }
#endif /* RU_FIELD_CHECK_ENABLE */
    return RU_FLD_VAL_SET(reg_val, fld->mask[chip_rev_idx], fld->shift[chip_rev_idx], fld_val);
}

uint64_t ru_field_get(
    ru_block_inst blk_inst,
    const ru_block_rec *blk,
    const ru_reg_rec *reg,
    const ru_field_rec *fld,
    uint64_t reg_val)
{
    int chip_rev_idx = RU_CHIP_REV_IDX_GET();
    return RU_FLD_VAL_GET(reg_val, fld->mask[chip_rev_idx], fld->shift[chip_rev_idx]);
}

void ru_field_write(
    ru_block_inst blk_inst,
    const ru_block_rec *blk,
    const ru_reg_rec *reg,
    const ru_field_rec *fld,
    uint64_t fld_val)
{
    uint64_t rv;

    rv = ru_reg_read(blk_inst, blk, reg);
    rv = ru_field_set(blk_inst, blk, reg, fld, rv, fld_val);
    ru_reg_write(blk_inst, blk, reg, rv);
}

uint64_t ru_field_read(
    ru_block_inst blk_inst,
    const ru_block_rec *blk,
    const ru_reg_rec *reg,
    const ru_field_rec *fld)
{
    uint64_t rv;

    rv = ru_reg_read(blk_inst, blk, reg);
    return ru_field_get(blk_inst, blk, reg, fld, rv);
}

#if RU_TEST_COMPILE_STUB
int main()
{
}
#endif /* RU_TEST_COMPILE_STUB */

static void find_reg(uint32_t address, const ru_block_rec *blk, int addr_idx, const ru_reg_rec **out_reg, uint32_t *idx1, uint32_t *idx2)
{
    int reg_idx;
    const ru_reg_rec *reg;
    uint32_t i, j;
    int chip_rev_idx = RU_CHIP_REV_IDX_GET();
    uint32_t base_addr = blk->addr[chip_rev_idx][addr_idx];
    *out_reg = NULL;

    for (reg_idx = 0; reg_idx < blk->reg_count; reg_idx++)
    {
        reg = blk->regs[reg_idx];

        for (i = 0; i < (reg->array1.len == 0) ? 1 : reg->array1.len; i++)
        {
            for (j = 0; j < (reg->array2.len == 0) ? 1 : reg->array2.len; j++)
            {
                if (address == base_addr + reg->addr[chip_rev_idx] + (i * reg->array1.skip) + (j * reg->array2.skip))
                {
                    *out_reg = reg;
                    *idx1 = i;
                    *idx2 = j;
                    return;
                }
            }
        }
    }
}

static int find_block(uint32_t address)
{
    int chip_rev_idx = RU_CHIP_REV_IDX_GET();
    uint32_t idx;
    ru_sorted_block *sblock, *next_sblock;

    for (idx = 0; idx < sorted_blocks.n - 1; idx++)
    {
        sblock = sorted_blocks.blocks[idx];
        next_sblock = sorted_blocks.blocks[idx + 1];

        if ((address >= sblock->block->addr[chip_rev_idx][sblock->ind]) && (address < next_sblock->block->addr[chip_rev_idx][next_sblock->ind]))
            return idx;
    }
    return sorted_blocks.n - 1;
}

static void insert_sorted(ru_sorted_block *sblock)
{
    int chip_rev_idx = RU_CHIP_REV_IDX_GET();
    int i, j;

    for (i = 0; i < sorted_blocks.n; i++)
    {
        if (sblock->block->addr[chip_rev_idx][sblock->ind] < sorted_blocks.blocks[i]->block->addr[chip_rev_idx][sorted_blocks.blocks[i]->ind])
        {
            for (j = sorted_blocks.n - 1; j >= i; j--)
            {
                sorted_blocks.blocks[j + 1] = sorted_blocks.blocks[j];
            }
            sorted_blocks.blocks[i] = sblock;
            sorted_blocks.n++;
            return;
        }
    }
    sorted_blocks.blocks[sorted_blocks.n] = sblock;
    sorted_blocks.n++;
}

static void init_ru_sorted_block(void)
{
    int chip_rev_idx = RU_CHIP_REV_IDX_GET();
    int n = 0, count;
    const ru_block_rec *block;
    ru_block_inst blk_inst = 0;
    ru_sorted_block *sblock;

    do
    {
        block = RU_ALL_BLOCKS[blk_inst];
        n += block->addr_count[chip_rev_idx];
    } while (RU_ALL_BLOCKS[++blk_inst] != NULL);

    sorted_blocks.n = 0;
    sorted_blocks.blocks = (ru_sorted_block **)malloc(n * sizeof(ru_sorted_block *));

    blk_inst = 0;
    do
    {
        block = RU_ALL_BLOCKS[blk_inst];
        for (count = 0; count < block->addr_count[chip_rev_idx]; count++)
        {
            sblock = malloc(sizeof(ru_sorted_block));
            sblock->block = block;
            sblock->ind = count;
            insert_sorted(sblock);
        }
    } while (RU_ALL_BLOCKS[++blk_inst] != NULL);
}

int ru_print(uint32_t address, uint64_t val, char *str)
{
    int chip_rev_idx = RU_CHIP_REV_IDX_GET();
    const ru_block_rec *blk;
    const ru_reg_rec *reg;
    uint32_t reg_idx1;
    uint32_t reg_idx2;
#if RU_INCLUDE_FIELD_DB
    uint32_t fld_idx;
#endif
    int sblock_idx, addr_idx;
    char tmp[100];
    static int init_sorted_block = 1;

    if (init_sorted_block == 1)
    {
        init_sorted_block = 0;
        init_ru_sorted_block();
    }

    sblock_idx = find_block(address);
    blk = sorted_blocks.blocks[sblock_idx]->block;
    addr_idx = sorted_blocks.blocks[sblock_idx]->ind;
    find_reg(address, blk, addr_idx, &reg, &reg_idx1, &reg_idx2);
    if (reg == NULL)
        return 0;

    strcpy(str, blk->name);
    if (blk->addr_count[chip_rev_idx] > 1)
    {
        sprintf(tmp, ".block[%d/%d]", addr_idx, blk->addr_count[chip_rev_idx]);
        strcat(str, tmp);
    }
    if (reg->array1.len > 0)
    {
        if (reg->array2.len > 0)
        {
            sprintf(tmp, ".reg[%d/%d][%d/%d]", reg_idx1, reg->array1.len, reg_idx2, reg->array2.len);
            strcat(str, tmp);
        }
        else
        {
            sprintf(tmp, ".reg[%d/%d]", reg_idx1, reg->array1.len);
            strcat(str, tmp);
        }
    }
    strcat(str, ".");
    strcat(str, reg->name);
#if RU_INCLUDE_FIELD_DB
    strcat(str, "\n");
    for (fld_idx = 0; fld_idx < reg->field_count; fld_idx++)
    {
        const ru_field_rec *fld = reg->fields[fld_idx];
        sprintf(tmp, "     %-32s 0x%" PRIx64 "\n", fld->name, (val & fld->mask[chip_rev_idx]) >> fld->shift[chip_rev_idx]);
        strcat(str, tmp);
    }
#else
    (void)chip_rev_idx;
    snprintf(tmp + strlen(tmp), sizeof(tmp) - strlen(tmp), " = 0x%" PRIx64 "\n", val);
#endif
    return 1;
}

#if RU_SIMULATION

void ru_sim_driver_write32(volatile intptr_t addr, uint32_t val)
{
#if RU_SIMULATION_ACCESS_PRINT
    printf("RU write: mem[%16lx]=%08x\n", addr, val);
#endif
}

uint32_t ru_sim_driver_read32(volatile intptr_t addr)
{
#if RU_SIMULATION_ACCESS_PRINT
    printf("RU read: mem[%16lx]\n", addr);
#endif
    return 0;
}

void ru_sim_driver_write64(volatile intptr_t addr, uint64_t val)
{
#if RU_SIMULATION_ACCESS_PRINT
    printf("RU write: mem[%16lx]=%016" PRIx64 "\n", addr, val);
#endif
}

uint64_t ru_sim_driver_read64(volatile intptr_t addr)
{
#if RU_SIMULATION_ACCESS_PRINT
    printf("RU read: mem[%16lx]\n", addr);
#endif
    return 0;
}

void ru_sim_set_access_functions(WRITE32_p wr32p, READ32_p rd32p, WRITE64_p wr64p, READ64_p rd64p)
{
    WRITE32 = wr32p;
    READ32 = rd32p;
    WRITE64 = wr64p;
    READ64 = rd64p;
    ru_ram_reg_range_enabled = 0;
}


#define HTONLL(x) ((1==htonl(1)) ? (x) : (((uint64_t)htonl((x) & 0xFFFFFFFFUL)) << 32) | htonl((uint32_t)((x) >> 32)))
#define NTOHLL(x) ((1==ntohl(1)) ? (x) : (((uint64_t)ntohl((x) & 0xFFFFFFFFUL)) << 32) | ntohl((uint32_t)((x) >> 32)))

static void ru_udp_socket_driver_write64(volatile intptr_t addr, uint64_t val)
{
    reg_io_t reg_io;
    int num;
    ssize_t rc;

    reg_io.type = REG_IO_TYPE_WRITE;
    reg_io.address = addr;
    reg_io.value = HTONLL(val);

    if ((num = send(ru_sim_udp_socket, (void *)&reg_io, sizeof(reg_io), MSG_WAITALL)) != sizeof(reg_io))
    {
        printf("Error sending write message to UDP socket, errno=%s\n", strerror(errno));
        return;
    }

    /* We don't care about the respnose, so just flush it */
    rc = recv(ru_sim_udp_socket, (void *)&reg_io, sizeof(reg_io), MSG_WAITALL);
    if (rc < 0)
        printf("recv() returned with an error, errno=%s\n", strerror(errno));
}

static uint64_t ru_udp_socket_driver_read64(volatile intptr_t addr)
{
    reg_io_t reg_io;
    int num;

    reg_io.type = REG_IO_TYPE_READ;
    reg_io.address = addr;
    reg_io.value = 0;

    if ((num = send(ru_sim_udp_socket, (void *)&reg_io, sizeof(reg_io), MSG_WAITALL)) != sizeof(reg_io))
    {
        printf("Error sending read message to UDP socket, errno=%s\n", strerror(errno));
        return -1;
    }

    /* Get the read value */
    if ((num = recv(ru_sim_udp_socket, (void *)&reg_io, sizeof(reg_io), MSG_WAITALL)) != sizeof(reg_io))
    {
        printf("Error getting the read response from UDP socket, errno=%s\n", strerror(errno));
        return -1;
    }

    return NTOHLL(reg_io.value);
}

static void ru_udp_socket_driver_write32(volatile intptr_t addr, uint32_t val)
{
    return ru_udp_socket_driver_write64(addr, val);
}

static uint32_t ru_udp_socket_driver_read32(volatile intptr_t addr)
{
    return (uint32_t)ru_udp_socket_driver_read64(addr);
}

int ru_sim_udp_socket_open(in_addr_t addr, uint16_t port)
{
    struct sockaddr_in sa;

    if (ru_sim_udp_socket >= 0)
    {
        /* There is a current socket so close it before we open a new one */
        close(ru_sim_udp_socket);
        ru_sim_udp_socket = -1;
    }

    memset(&sa, 0, sizeof(sa));
    sa.sin_family = AF_INET; /* Socket type is TCP */
    sa.sin_port = htons(port);
    sa.sin_addr.s_addr = htonl(addr);
    ru_sim_udp_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (ru_sim_udp_socket < 0)
    {
        printf("Failed (%s)\n", strerror(errno));
        return -1;
    }

    printf("Connecting to the external UDP host...");
    if (connect(ru_sim_udp_socket, (struct sockaddr *)&sa, sizeof(struct sockaddr_in)) != 0)
    {
        close(ru_sim_udp_socket);
        ru_sim_udp_socket = -1;
        printf("Failed (%s)\n", strerror(errno));
        return -1;
    }
    printf("Success\n");

    /* Set the write/read to the external UDP socket handling functions */
    WRITE32 = ru_udp_socket_driver_write32;
    READ32 = ru_udp_socket_driver_read32;
    WRITE64 = ru_udp_socket_driver_write64;
    READ64 = ru_udp_socket_driver_read64;
    ru_ram_reg_range_enabled = 0;

    return 0;
}

int ru_sim_udp_socket_close(void)
{
    if (ru_sim_udp_socket >= 0)
    {
        ssize_t rc;

        /* Exit the simulation */
        reg_io_t reg_io;

        reg_io.type = REG_IO_TYPE_EXIT;
        reg_io.address = 0;
        reg_io.value = 0;

        rc = send(ru_sim_udp_socket, (void *)&reg_io, sizeof(reg_io), MSG_WAITALL);
        if (rc < 0)
            printf("send() returned with an error, errno=%s\n", strerror(errno));

        /* There is a current socket so close it before we open a new one */
        close(ru_sim_udp_socket);
        ru_sim_udp_socket = -1;
    }

    /* Set the write/read back to the default simulation functions */
    WRITE32 = ru_sim_driver_write32;
    READ32 = ru_sim_driver_read32;
    WRITE64 = ru_sim_driver_write64;
    READ64 = ru_sim_driver_read64;
    ru_ram_reg_range_enabled = 1;

    return 0;
}

#endif

/* End of file ru.c */
