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
* File Name  : crossbow_lib.h
*
* Description: Crossbow Driver Common Functions
*
*******************************************************************************
*/

#ifndef __CROSSBOW_LIB_H__
#define __CROSSBOW_LIB_H__

#define CC_CROSSBOW_LIB_BUFFER_TABLE_ERROR_CHECK

typedef uint32_t crossbow_lib_buffer_index_t;

typedef struct {
    volatile crossbow_lib_buffer_index_t *mem_p;
    volatile uint32_t write;
    volatile uint32_t read;
    uint32_t size;
} crossbow_lib_index_pool_t;

#define crossbow_lib_index_pool_full(_pool_p) !crossbow_lib_index_pool_free_entries(_pool_p)

#define crossbow_lib_index_pool_empty(_pool_p)  \
    ( (_pool_p)->write == (_pool_p)->read )

static inline uint32_t crossbow_lib_index_pool_level(crossbow_lib_index_pool_t *pool_p)
{
    return (pool_p->write - pool_p->read);
}

static inline uint32_t crossbow_lib_index_pool_free_entries(crossbow_lib_index_pool_t *pool_p)
{
    return pool_p->size - crossbow_lib_index_pool_level(pool_p);
}

static inline crossbow_lib_buffer_index_t crossbow_lib_index_pool_read(crossbow_lib_index_pool_t *pool_p)
{
    int read_index = pool_p->read++ & (pool_p->size - 1);
    volatile crossbow_lib_buffer_index_t *read_p = &pool_p->mem_p[read_index];

    return *read_p;
}

static inline void crossbow_lib_index_pool_write(crossbow_lib_index_pool_t *pool_p,
                                                 crossbow_lib_buffer_index_t buffer_index)
{
    int write_index = pool_p->write++ & (pool_p->size - 1);
    volatile crossbow_lib_buffer_index_t *write_p = &pool_p->mem_p[write_index];

    *write_p = buffer_index;
}

static inline int crossbow_lib_index_pool_construct(crossbow_lib_index_pool_t *pool_p,
                                                    uint32_t pool_size)
{
    pool_p->mem_p = (volatile crossbow_lib_buffer_index_t *)
        crossbow_mem_kzalloc(sizeof(crossbow_lib_buffer_index_t) * pool_size);

    if(pool_p->mem_p == NULL)
    {
        __logError("Could not crossbow_mem_kzalloc");

        return -1;
    }

    pool_p->write = 0;
    pool_p->read = 0;
    pool_p->size = pool_size;

    return 0;
}

/* Idempotent, so it is safe on a partially constructed owner. */
static inline void crossbow_lib_index_pool_destruct(crossbow_lib_index_pool_t *pool_p)
{
    if(pool_p->mem_p)
    {
        crossbow_mem_kfree((void *)pool_p->mem_p);

        pool_p->mem_p = NULL;
    }

    pool_p->write = 0;
    pool_p->read = 0;
    pool_p->size = 0;
}

/* ============================================================================
 * Strongly-typed buffer table
 * ============================================================================
 *
 * A buffer table is a fixed-size array of entries (mem_p[0 .. size-1]) paired
 * with a free-index pool. Producers allocate a slot via _write()/_try_write()
 * and receive an integer buffer_index; consumers later retrieve the entry
 * (and recycle the slot) via _read(buffer_index). _peek() retrieves without
 * recycling.
 *
 * Each entry type gets its own struct + inline-function family generated by
 * one of the DEFINE_BUFFER_TABLE_TYPE[_PTR] macros below. mem_p is a typed
 * (TYPE *), so wrong-type access at a call site is a compile error rather
 * than silent corruption. All accessors are static inline; nothing about the
 * entry type leaks into runtime cost.
 *
 * Two flavors are provided. Pick based on the entry type:
 *
 *   DEFINE_BUFFER_TABLE_TYPE_PTR(NAME, TYPE)
 *     For POINTER entries (e.g. pNBuff_t, struct foo *).
 *     - Slot is cleared to NULL on _read.
 *     - Detects double-write   (writing into a slot that is non-NULL).
 *     - Detects double-read    (reading from a slot that is already NULL).
 *     - On error, _read / _peek return NULL.
 *
 *   DEFINE_BUFFER_TABLE_TYPE(NAME, TYPE)
 *     For VALUE entries (e.g. uint32_t, a plain struct).
 *     - Slot is NOT cleared on _read.
 *     - No double-write / double-read checks (zero is a legal value, so the
 *       NULL-style heuristic does not apply).
 *     - On error, _read / _peek return a zero-initialized TYPE.
 *
 * Both flavors enable the underflow-on-write and range-check / overflow-on-
 * read checks, gated by CC_CROSSBOW_LIB_BUFFER_TABLE_ERROR_CHECK.
 *
 * Generated API (for a given NAME / TYPE):
 *
 *   typedef struct { ... } crossbow_lib_buffer_table_##NAME##_t;
 *
 *   int      crossbow_lib_buffer_table_##NAME##_construct(table_p, size_log2);
 *
 *   crossbow_lib_buffer_index_t
 *            crossbow_lib_buffer_table_##NAME##_write    (table_p, entry);
 *   int      crossbow_lib_buffer_table_##NAME##_try_write(table_p, entry,
 *                                                         &buffer_index);
 *   TYPE     crossbow_lib_buffer_table_##NAME##_read     (table_p, buffer_index);
 *   TYPE     crossbow_lib_buffer_table_##NAME##_peek     (table_p, buffer_index);
 *
 * size / level / not_full are exposed only as type-independent single-arg
 * macros (they touch only the index pool, not mem_p):
 *
 *   crossbow_lib_buffer_table_size(table_p)
 *   crossbow_lib_buffer_table_level(table_p)
 *   crossbow_lib_buffer_table_not_full(table_p)
 *
 * The DEFINE_BUFFER_TABLE_TYPE[_PTR] macro is invoked at file scope and ends
 * with a semicolon, e.g.:
 *
 *     DEFINE_BUFFER_TABLE_TYPE_PTR(nbuff, pNBuff_t);
 *
 * --------------------------------------------------------------------------
 * Example: adding a new value-typed buffer table
 * --------------------------------------------------------------------------
 *
 *   // 1. Define the entry type:
 *   typedef struct {
 *       uint32_t buf_id;
 *       uint16_t flags;
 *       uint16_t length;
 *   } crossbow_gso_entry_t;
 *
 *   // 2. Instantiate the table family at file scope. Use _PTR if TYPE is a
 *   //    pointer; here TYPE is a struct so use the value-type form:
 *   DEFINE_BUFFER_TABLE_TYPE(gso, crossbow_gso_entry_t);
 *
 *   // 3. Embed the typed table in your owning struct:
 *   typedef struct {
 *       ...
 *       crossbow_lib_buffer_table_gso_t buffer_table;
 *   } crossbow_gso_t;
 *
 *   // 4. Use it:
 *   crossbow_gso_t              gso;
 *   crossbow_lib_buffer_index_t idx;
 *   crossbow_gso_entry_t        e_in  = { .buf_id = 42, .flags = 0,
 *                                         .length = 1500 };
 *   crossbow_gso_entry_t        e_out;
 *
 *   crossbow_lib_buffer_table_gso_construct(&gso.buffer_table, SIZE_LOG2);
 *
 *   if (crossbow_lib_buffer_table_gso_try_write(&gso.buffer_table,
 *                                               e_in, &idx) == 0) {
 *       // pass idx to HW
 *   }
 *   e_out = crossbow_lib_buffer_table_gso_read(&gso.buffer_table, idx);
 *
 * For a pointer-typed table, replace step 2 with:
 *     DEFINE_BUFFER_TABLE_TYPE_PTR(my_ptr, my_obj_t *);
 * The existing pNBuff_t table at the bottom of this file is the canonical
 * pointer-typed example.
 * ============================================================================
 */

#define _CROSSBOW_LIB_BT_DECL(NAME, TYPE)                                      \
typedef struct {                                                               \
    crossbow_lib_index_pool_t pool;                                            \
    TYPE *mem_p;                                                               \
    uint32_t writes;                                                           \
    uint32_t reads;                                                            \
} crossbow_lib_buffer_table_##NAME##_t

#define _CROSSBOW_LIB_BT_CONSTRUCT(NAME, TYPE)                                 \
static inline int                                                              \
crossbow_lib_buffer_table_##NAME##_construct(                                  \
    crossbow_lib_buffer_table_##NAME##_t *table_p, uint32_t table_size_log2)   \
{                                                                              \
    uint64_t pool_size_max =                                                   \
        1ULL << ((sizeof(crossbow_lib_buffer_index_t) * 8) - 1);               \
    uint32_t pool_size = (1u << table_size_log2);                              \
    crossbow_lib_buffer_index_t buffer_index;                                  \
    int ret;                                                                   \
                                                                               \
    if (pool_size > pool_size_max) {                                           \
        __logError("Buffer Index Pool Size is too large (%d, max %lld)",       \
                   pool_size, (long long)pool_size_max);                       \
        return -1;                                                             \
    }                                                                          \
                                                                               \
    table_p->mem_p =                                                           \
        (TYPE *)crossbow_mem_kzalloc(sizeof(TYPE) * pool_size);                \
    if (table_p->mem_p == NULL) {                                              \
        __logError("Could not crossbow_mem_kzalloc");                          \
        return -1;                                                             \
    }                                                                          \
                                                                               \
    ret = crossbow_lib_index_pool_construct(&table_p->pool, pool_size);        \
    if (ret) {                                                                 \
        crossbow_mem_kfree(table_p->mem_p);                                    \
        return ret;                                                            \
    }                                                                          \
                                                                               \
    for (buffer_index = 0; buffer_index < pool_size; ++buffer_index) {         \
        BCM_ASSERT(!crossbow_lib_index_pool_full(&table_p->pool));             \
        crossbow_lib_index_pool_write(&table_p->pool, buffer_index);           \
    }                                                                          \
    BCM_ASSERT(crossbow_lib_index_pool_full(&table_p->pool));                  \
                                                                               \
    table_p->writes = 0;                                                       \
    table_p->reads  = 0;                                                       \
                                                                               \
    return 0;                                                                  \
}

/*
 * size / level / not_full touch only the index pool, which is type-independent.
 * Expose them as generic single-arg macros usable on any
 * crossbow_lib_buffer_table_<NAME>_t.
 */
#define crossbow_lib_buffer_table_size(_table_p)                               \
    ( (_table_p)->pool.size )
#define crossbow_lib_buffer_table_level(_table_p)                              \
    crossbow_lib_index_pool_level(&(_table_p)->pool)
#define crossbow_lib_buffer_table_free_entries(_table_p)                       \
    crossbow_lib_index_pool_free_entries(&(_table_p)->pool)
#define crossbow_lib_buffer_table_not_full(_table_p)                           \
    ( !crossbow_lib_index_pool_empty(&(_table_p)->pool) )

/*
 * Per-type error-check primitives. Outside CC_CROSSBOW_LIB_BUFFER_TABLE_ERROR_CHECK
 * the PTR-flavor checks compile to nothing. The VAL-flavor checks are always
 * empty because zero is a legal value for value types.
 */
#if defined(CC_CROSSBOW_LIB_BUFFER_TABLE_ERROR_CHECK)
# define _CROSSBOW_LIB_BT_DBLW_CHECK_PTR(_idx, _entry_p)                       \
    do {                                                                       \
        if (unlikely(*(_entry_p)))                                             \
            __logError("Double write: buffer_index %d", (_idx));               \
    } while (0)
# define _CROSSBOW_LIB_BT_DBLR_CHECK_PTR(_idx, _entry_p, _ret_on_err)          \
    do {                                                                       \
        if (unlikely(*(_entry_p) == NULL)) {                                   \
            __logError("Double Read: buffer_index %d", (_idx));                \
            return (_ret_on_err);                                              \
        }                                                                      \
    } while (0)
# define _CROSSBOW_LIB_BT_CLEAR_PTR(_entry_p)                                  \
    do { *(_entry_p) = NULL; } while (0)
# define _CROSSBOW_LIB_BT_UNDERFLOW_CHECK(_table_p)                            \
    do {                                                                       \
        if (unlikely(crossbow_lib_index_pool_empty(&(_table_p)->pool)))        \
            __logError("Free Index Underflow");                                \
    } while (0)
# define _CROSSBOW_LIB_BT_RANGE_CHECK(_table_p, _idx, _ret_on_err)             \
    do {                                                                       \
        if (unlikely((_idx) >= (_table_p)->pool.size)) {                       \
            __logError("buffer_index %d >= pool.size %d",                      \
                       (_idx), (_table_p)->pool.size);                         \
            return (_ret_on_err);                                              \
        }                                                                      \
        if (unlikely(crossbow_lib_index_pool_full(&(_table_p)->pool))) {       \
            __logError("Free Index Overflow: buffer_index %d", (_idx));        \
            return (_ret_on_err);                                              \
        }                                                                      \
    } while (0)
#else
# define _CROSSBOW_LIB_BT_DBLW_CHECK_PTR(_idx, _entry_p)                do { } while (0)
# define _CROSSBOW_LIB_BT_DBLR_CHECK_PTR(_idx, _entry_p, _ret_on_err)   do { } while (0)
# define _CROSSBOW_LIB_BT_CLEAR_PTR(_entry_p)                           do { } while (0)
# define _CROSSBOW_LIB_BT_UNDERFLOW_CHECK(_table_p)                     do { } while (0)
# define _CROSSBOW_LIB_BT_RANGE_CHECK(_table_p, _idx, _ret_on_err)      do { } while (0)
#endif

#define _CROSSBOW_LIB_BT_DBLW_CHECK_VAL(_idx, _entry_p)                 do { } while (0)
#define _CROSSBOW_LIB_BT_DBLR_CHECK_VAL(_idx, _entry_p, _ret_on_err)    do { } while (0)
#define _CROSSBOW_LIB_BT_CLEAR_VAL(_entry_p)                            do { } while (0)

/*
 * Generated accessors. The DBLW / DBLR / CLEAR / READ_DEFAULT slots are
 * filled in by DEFINE_BUFFER_TABLE_TYPE[_PTR] below to select PTR- vs
 * VAL-flavor behavior.
 *
 * _read / _peek perform the range check before dereferencing mem_p[idx], so
 * an out-of-range buffer_index is reported and a default value returned
 * without touching memory outside the table.
 */
#define _CROSSBOW_LIB_BT_OPS(NAME, TYPE, DBLW, DBLR, CLEAR, READ_DEFAULT)      \
static inline crossbow_lib_buffer_index_t                                      \
crossbow_lib_buffer_table_##NAME##_write(                                      \
    crossbow_lib_buffer_table_##NAME##_t *table_p, TYPE entry)                 \
{                                                                              \
    crossbow_lib_buffer_index_t buffer_index;                                  \
    TYPE *entry_p;                                                             \
                                                                               \
    _CROSSBOW_LIB_BT_UNDERFLOW_CHECK(table_p);                                 \
                                                                               \
    buffer_index = crossbow_lib_index_pool_read(&table_p->pool);               \
    entry_p      = &table_p->mem_p[buffer_index];                              \
                                                                               \
    DBLW(buffer_index, entry_p);                                               \
                                                                               \
    *entry_p = entry;                                                          \
    table_p->writes++;                                                         \
                                                                               \
    return buffer_index;                                                       \
}                                                                              \
                                                                               \
static inline int                                                              \
crossbow_lib_buffer_table_##NAME##_try_write(                                  \
    crossbow_lib_buffer_table_##NAME##_t *table_p, TYPE entry,                 \
    crossbow_lib_buffer_index_t *buffer_index_p)                               \
{                                                                              \
    if (likely(crossbow_lib_buffer_table_not_full(table_p))) {                 \
        *buffer_index_p =                                                      \
            crossbow_lib_buffer_table_##NAME##_write(table_p, entry);          \
        return 0;                                                              \
    }                                                                          \
    return -1;                                                                 \
}                                                                              \
                                                                               \
static inline TYPE                                                             \
crossbow_lib_buffer_table_##NAME##_read(                                       \
    crossbow_lib_buffer_table_##NAME##_t *table_p,                             \
    crossbow_lib_buffer_index_t buffer_index)                                  \
{                                                                              \
    TYPE *entry_p;                                                             \
    TYPE  entry;                                                               \
                                                                               \
    _CROSSBOW_LIB_BT_RANGE_CHECK(table_p, buffer_index, READ_DEFAULT);         \
                                                                               \
    entry_p = &table_p->mem_p[buffer_index];                                   \
                                                                               \
    DBLR(buffer_index, entry_p, READ_DEFAULT);                                 \
                                                                               \
    entry = *entry_p;                                                          \
    CLEAR(entry_p);                                                            \
                                                                               \
    crossbow_lib_index_pool_write(&table_p->pool, buffer_index);               \
    table_p->reads++;                                                          \
                                                                               \
    return entry;                                                              \
}                                                                              \
                                                                               \
static inline TYPE                                                             \
crossbow_lib_buffer_table_##NAME##_peek(                                       \
    crossbow_lib_buffer_table_##NAME##_t *table_p,                             \
    crossbow_lib_buffer_index_t buffer_index)                                  \
{                                                                              \
    TYPE *entry_p;                                                             \
                                                                               \
    _CROSSBOW_LIB_BT_RANGE_CHECK(table_p, buffer_index, READ_DEFAULT);         \
                                                                               \
    entry_p = &table_p->mem_p[buffer_index];                                   \
                                                                               \
    DBLR(buffer_index, entry_p, READ_DEFAULT);                                 \
                                                                               \
    return *entry_p;                                                           \
}                                                                              \
struct _crossbow_lib_buffer_table_##NAME##_force_semicolon

/*
 * Public template macros.
 *
 * READ_DEFAULT is what _read / _peek return when an error check trips:
 *   PTR  -> NULL
 *   VAL  -> zero-initialized TYPE via a compound literal
 */
#define DEFINE_BUFFER_TABLE_TYPE_PTR(NAME, TYPE)                               \
    _CROSSBOW_LIB_BT_DECL(NAME, TYPE);                                         \
    _CROSSBOW_LIB_BT_CONSTRUCT(NAME, TYPE)                                     \
    _CROSSBOW_LIB_BT_OPS(NAME, TYPE,                                           \
                         _CROSSBOW_LIB_BT_DBLW_CHECK_PTR,                      \
                         _CROSSBOW_LIB_BT_DBLR_CHECK_PTR,                      \
                         _CROSSBOW_LIB_BT_CLEAR_PTR,                           \
                         NULL)

#define DEFINE_BUFFER_TABLE_TYPE(NAME, TYPE)                                   \
    _CROSSBOW_LIB_BT_DECL(NAME, TYPE);                                         \
    _CROSSBOW_LIB_BT_CONSTRUCT(NAME, TYPE)                                     \
    _CROSSBOW_LIB_BT_OPS(NAME, TYPE,                                           \
                         _CROSSBOW_LIB_BT_DBLW_CHECK_VAL,                      \
                         _CROSSBOW_LIB_BT_DBLR_CHECK_VAL,                      \
                         _CROSSBOW_LIB_BT_CLEAR_VAL,                           \
                         ((TYPE){0}))

/*
 * pNBuff_t is provided by <linux/nbuff_types.h>, which every crossbow .c
 * including this header (transitively, via crossbow_socket.h or crossbow_hw.h)
 * is expected to have already included.
 */
DEFINE_BUFFER_TABLE_TYPE_PTR(nbuff, pNBuff_t);

#if defined(CC_CROSSBOW_TDMA_GSO)
/*
 * TDMA TXQ buffer entry: value-typed because it contains a discriminator
 * (is_tdma / is_dummy) plus a union of either a single pNBuff_t or a
 * (pNBuff, ctx) pair. _PTR flavor would not apply: zero is a legal "dummy"
 * value, so NULL-style double-write/read heuristics do not fit.
 *
 *  - is_dummy=1  : non-EOP fragment in the no-RCQ-suppress fallback. The
 *                  recycle thread skips it without freeing anything.
 *  - is_tdma =1  : TDMA GSO header allocation; tdma.pNBuff holds one
 *                  reference on the master buffer and tdma.ctx is the
 *                  header-pool index packed into a void*. RCQ recycle drops
 *                  the reference and recycles the header slot.
 *  - is_tdma =0  : standard TXQ pNBuff. RCQ recycle calls nbuff_free().
 */
typedef struct {
    uint8_t is_tdma;
    uint8_t is_dummy;
    union {
        pNBuff_t pNBuff;
        struct {
            pNBuff_t pNBuff;
            void    *ctx;
        } tdma;
    };
} crossbow_tdma_txq_buf_entry_t;

DEFINE_BUFFER_TABLE_TYPE(tdma_txq, crossbow_tdma_txq_buf_entry_t);
#endif /* CC_CROSSBOW_TDMA_GSO */

#endif /* __CROSSBOW_LIB_H__ */
