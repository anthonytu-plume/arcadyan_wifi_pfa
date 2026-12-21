/*
 * <:copyright-BRCM:2023:proprietary:standard
 * 
 *    Copyright (c) 2023 Broadcom 
 *    All Rights Reserved
 * 
 *  This program is the proprietary software of Broadcom and/or its
 *  licensors, and may only be used, duplicated, modified or distributed pursuant
 *  to the terms and conditions of a separate, written license agreement executed
 *  between you and Broadcom (an "Authorized License").  Except as set forth in
 *  an Authorized License, Broadcom grants no license (express or implied), right
 *  to use, or waiver of any kind with respect to the Software, and Broadcom
 *  expressly reserves all rights in and to the Software and all intellectual
 *  property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 *  NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 *  BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
 * 
 *  Except as expressly set forth in the Authorized License,
 * 
 *  1. This program, including its structure, sequence and organization,
 *     constitutes the valuable trade secrets of Broadcom, and you shall use
 *     all reasonable efforts to protect the confidentiality thereof, and to
 *     use this information only in connection with your use of Broadcom
 *     integrated circuit products.
 * 
 *  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
 *     AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
 *     WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
 *     RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
 *     ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
 *     FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
 *     COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
 *     TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
 *     PERFORMANCE OF THE SOFTWARE.
 * 
 *  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
 *     ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
 *     INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
 *     WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
 *     IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
 *     OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
 *     SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
 *     SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
 *     LIMITED REMEDY.
 * :>
 */
/*
*******************************************************************************
* File Name  : archer_lib.h
*
* Description: Archer Common Functions
*
*******************************************************************************
*/

#ifndef __ARCHER_LIB_H__
#define __ARCHER_LIB_H__

#define CC_ARCHER_LIB_BUFFER_TABLE_ERROR_CHECK

typedef uint32_t archer_lib_buffer_index_t;

typedef struct {
    volatile archer_lib_buffer_index_t *mem_p;
    volatile uint32_t write;
    volatile uint32_t read;
    uint32_t size;
} archer_lib_index_pool_t;

typedef struct {
    archer_lib_index_pool_t pool;
    pNBuff_t *mem_p;
    uint32_t writes;
    uint32_t reads;
} archer_lib_buffer_table_t;

#define archer_lib_index_pool_full(_pool_p) !archer_lib_index_pool_free_entries(_pool_p)

#define archer_lib_index_pool_empty(_pool_p)    \
    ( (_pool_p)->write == (_pool_p)->read )

static inline uint32_t archer_lib_index_pool_level(archer_lib_index_pool_t *pool_p)
{
    return (pool_p->write - pool_p->read);
}

static inline uint32_t archer_lib_index_pool_free_entries(archer_lib_index_pool_t *pool_p)
{
    return pool_p->size - archer_lib_index_pool_level(pool_p);
}

static inline archer_lib_buffer_index_t archer_lib_index_pool_read(archer_lib_index_pool_t *pool_p)
{
    int read_index = pool_p->read++ & (pool_p->size - 1);
    volatile archer_lib_buffer_index_t *read_p = &pool_p->mem_p[read_index];

    return *read_p;
}

static inline void archer_lib_index_pool_write(archer_lib_index_pool_t *pool_p,
                                               archer_lib_buffer_index_t buffer_index)
{
    int write_index = pool_p->write++ & (pool_p->size - 1);
    volatile archer_lib_buffer_index_t *write_p = &pool_p->mem_p[write_index];

    *write_p = buffer_index;
}

static inline int archer_lib_index_pool_construct(archer_lib_index_pool_t *pool_p,
                                                  uint32_t pool_size)
{
    pool_p->mem_p = (volatile archer_lib_buffer_index_t *)
        archer_mem_kzalloc(sizeof(archer_lib_buffer_index_t) * pool_size);

    if(pool_p->mem_p == NULL)
    {
        __logError("Could not archer_mem_kzalloc");

        return -1;
    }

    pool_p->write = 0;
    pool_p->read = 0;
    pool_p->size = pool_size;

    return 0;
}

static inline int archer_lib_buffer_table_construct(archer_lib_buffer_table_t *table_p,
                                                    uint32_t table_size_log2)
{
    uint64_t pool_size_max = 1 << ((sizeof(archer_lib_buffer_index_t) * 8) - 1);
    uint32_t pool_size = (1 << table_size_log2);
    archer_lib_buffer_index_t buffer_index;
    int ret;

    if(pool_size > pool_size_max)
    {
        __logError("Buffer Index Pool Size is too large (%d, max %d)",
                   pool_size, pool_size_max);

        return -1;
    }

    table_p->mem_p = (pNBuff_t)archer_mem_kzalloc(sizeof(pNBuff_t) * pool_size);
    if(table_p->mem_p == NULL)
    {
        __logError("Could not archer_mem_kzalloc");

        return -1;
    }

    ret = archer_lib_index_pool_construct(&table_p->pool, pool_size);
    if(ret)
    {
        archer_mem_kfree(table_p->mem_p);

        return ret;
    }

    for(buffer_index=0; buffer_index<pool_size; ++buffer_index)
    {
        BCM_ASSERT(!archer_lib_index_pool_full(&table_p->pool));

        archer_lib_index_pool_write(&table_p->pool, buffer_index);
    }

    BCM_ASSERT(archer_lib_index_pool_full(&table_p->pool));

    return 0;
}

#define archer_lib_buffer_table_size(_table_p)  \
    ( (_table_p)->pool.size )

#define archer_lib_buffer_table_level(_table_p)         \
    archer_lib_index_pool_level(&(_table_p)->pool)

#define archer_lib_buffer_table_not_full(_table_p)      \
    ( !archer_lib_index_pool_empty(&(_table_p)->pool) )

static inline archer_lib_buffer_index_t
archer_lib_buffer_table_write(archer_lib_buffer_table_t *table_p,
                              pNBuff_t pNBuff)
{
    archer_lib_buffer_index_t buffer_index;
    pNBuff_t *entry_p;

#if defined(CC_ARCHER_LIB_BUFFER_TABLE_ERROR_CHECK)
    if(unlikely(archer_lib_index_pool_empty(&table_p->pool)))
    {
        __logError("Free Index Underflow");
    }
#endif

    buffer_index = archer_lib_index_pool_read(&table_p->pool);

    entry_p = &table_p->mem_p[buffer_index];

#if defined(CC_ARCHER_LIB_BUFFER_TABLE_ERROR_CHECK)
    if(unlikely(*entry_p))
    {
        __logError("Double write: buffer_index %d", buffer_index);
    }
#endif

    *entry_p = pNBuff;

    table_p->writes++;

    return buffer_index;
}

static inline int
archer_lib_buffer_table_try_write(archer_lib_buffer_table_t *table_p,
                                  pNBuff_t pNBuff,
                                  archer_lib_buffer_index_t *buffer_index_p)
{
    if(likely(archer_lib_buffer_table_not_full(table_p)))
    {
        *buffer_index_p = archer_lib_buffer_table_write(table_p, pNBuff);

        return 0;
    }

    return -1;
}

static inline pNBuff_t
archer_lib_buffer_table_read(archer_lib_buffer_table_t *table_p,
                             archer_lib_buffer_index_t buffer_index)
{
    pNBuff_t *entry_p = &table_p->mem_p[buffer_index];
    pNBuff_t pNBuff = *entry_p;

#if defined(CC_ARCHER_LIB_BUFFER_TABLE_ERROR_CHECK)
    if(unlikely(buffer_index >= table_p->pool.size))
    {
        __logError("buffer_index >= table_p->pool.size");

        return NULL;
    }

    if(unlikely(archer_lib_index_pool_full(&table_p->pool)))
    {
        __logError("Free Index Overflow: buffer_index %d", buffer_index);

        return NULL;
    }

    if(unlikely(*entry_p == NULL))
    {
        __logError("Double Read: buffer_index %d", buffer_index);

        return NULL;
    }

    *entry_p = NULL;
#endif

    archer_lib_index_pool_write(&table_p->pool, buffer_index);

    table_p->reads++;

    return pNBuff;
}

static inline pNBuff_t
archer_lib_buffer_table_peek(archer_lib_buffer_table_t *table_p,
                             archer_lib_buffer_index_t buffer_index)
{
    pNBuff_t *entry_p = &table_p->mem_p[buffer_index];

#if defined(CC_ARCHER_LIB_BUFFER_TABLE_ERROR_CHECK)
    if(unlikely(buffer_index >= table_p->pool.size))
    {
        __logError("buffer_index >= table_p->pool.size");

        return NULL;
    }

    if(unlikely(archer_lib_index_pool_full(&table_p->pool)))
    {
        __logError("Free Index Overflow: buffer_index %d", buffer_index);

        return NULL;
    }

    if(unlikely(*entry_p == NULL))
    {
        __logError("Double Read: buffer_index %d", buffer_index);

        return NULL;
    }
#endif

    return *entry_p;
}

#endif /* __ARCHER_LIB_H__ */
