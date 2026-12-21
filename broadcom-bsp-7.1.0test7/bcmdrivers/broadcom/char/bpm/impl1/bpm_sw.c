/*
<:copyright-BRCM:2009:proprietary:standard

   Copyright (c) 2009 Broadcom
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

/*
 *******************************************************************************
 * File Name  : bpm_sw.c
 *
 *******************************************************************************
 */
/* -----------------------------------------------------------------------------
 *                      Global Buffer Pool Manager (BPM)
 *                           Software-managed Pool
 * -----------------------------------------------------------------------------
 * When the system boots up all the buffers are owned by BPM.
 *
 * Interface Initialization:
 * ------------------------
 * When an interface is initialized, the interface assigns buffers to
 * descriptors in it's private RX ring by requesting buffer allocation
 * from BPM (APIs: gbpm_alloc_mult_buf() or gbpm_alloc_buf()),
 * and also informs BPM how many buffers were assigned to RX ring
 * (gbpm_resv_rx_buf()).
 *
 * Similarly, when an interface is uninitialized, the interface frees
 * buffers from descriptors in it's private RX ring by requesting buffer
 * free to BPM (APIs: gbpm_free_mult_buf() or gbpm_free_buf()),
 * and also informs BPM how many buffers were freed from RX ring
 * (gbpm_unresv_rx_buf()).
 *
 * Knowing the size of RX ring allows BPM to keep track of the reserved
 * buffers (assigned to rings) and hence find out how many dynamic buffers
 * are available, which can be shared between the interfaces in the system.
 *
 * Buffer Allocation:
 * ------------------
 * When a packet is received, the buffer is not immediately replenished
 * into RX ring, rather a count is incremented, to keep track of how many
 * buffer allocation requests are pending. This is done to delay as much
 * as possible going to BPM because of overheads (locking, cycles, etc.),
 * and it likely that the RX ring will be soon replenished with a recycled
 * buffer.
 *
 * When an interface's RX ring buffers usage (RX DMA queue depth) exceeds
 * the configured threshold (because the earlier used buffers are not yet
 * recycled to RX ring), the interface requests BPM for allocation of
 * more buffers. The buffer request is fullfilled from the available
 * dynamic buffers in BPM. After one or two such buffer allocation requests
 * equilibirium is established where the newly used buffers are replenished
 * with the recycled buffers.
 *
 * Buffer Free/Recycle:
 * --------------------
 *  After a packet is transmitted or dropped, the recycle function of
 *  RX interface is invoked. Recycle function first checks whether there
 *  is a space in the RX ring. If yes, the buffer is recycled to ring.
 *  If not, buffer is freed to BPM.
 *
 *
 * FkBuff_t:
 * Even though a Buffer has a FkBuff_t at the start of a buffer, this FkBuff_t
 * structure is not initialized as in fkb_preinit(). The recycle_key needs to
 * be appropriately setup. An FkBuff_t structure does not have a recycle_flags
 * and the recycle_context field was re-purposed. Need to undo this and use the
 * recycle context to save the &bpm_g.
 *
 *
 * TX Queue Threhsolds:
 * --------------------
 * TX Queue Thresholds are configured for the slower interfaces like XTM,
 * so that a lot of buffers are not held up in the TX queues of
 * these interfaces.
 *
 * There are two TX Q thresholds per queue of an interface: low and high.
 * Only one of the low or high threshold is used to compare against the
 * current queue depth. If the TX Q depth is lower than the compared
 * threshold, the packet is enqueued, else the packet is dropped.
 *
 * The low or high threshold to be used is decided based on the current
 * level of dynamic buffers available in the system
 * (API gbpm_get_dyn_buf_lvl() ). If the current dynamic buffer
 * level is less than the configured threshold, then the low threshold
 * is used else the high threshold is used.
 *
 *
 * Pre-allocated sk_buff Pool
 * --------------------------
 * BPM also supports a preallocated pool of sk_buffs. BPM managed sk_buffs,
 * avoid the need for a kmem skb_head_cache alloc, and reduced memsets of the
 * struct sk_buff and the skb_shared_info. Unlike skb_header_init(), where a
 * skb_shared_info may be relocated, soon after the tail, given a specified
 * tailroom, in a BPM sk_buff, the tailroom will always be beyond the DMA-able
 * region, on a cacheline aligned boundary. BPM sk_buffs may only be attached to
 * BPM buffers (or buffers that follow the bcm_pkt_lengths.h formats).
 *
 *
 * Note: API prototypes are given in gbpm.h file.
 */
#include <asm/io.h>
#include <asm/uaccess.h>
#include <linux/module.h>
#include <linux/skbuff.h>
#include <linux/nbuff.h>
#include <linux/fs.h>
#include <linux/bcm_log_mod.h>
#include <linux/bcm_log.h>
#include <linux/export.h>
#include <board.h>
#include <linux/gbpm.h>
#include <bpmctl_common.h>
#include <bcm_pkt_lengths.h>
#include <bcmPktDma_defines.h>
#include <bpm.h>
#include "bcm_prefetch.h"
#include <linux/kthread.h>
#include <linux/kmemleak.h>
#if defined(CONFIG_BCM_KF_BUZZZ) && defined(CONFIG_BUZZZ_KEVT)
#include <linux/buzzz_kevt.h>
#endif
#include "bpm_common.h"
#include "bpm_dbg_inline.h"
#include "bpm_inline.h"
#if defined(CONFIG_BCM_BPM_BUF_TRACKING)
#include "bpm_track.h"
#endif

/* Support for BPM SKB with HW allocated Buffers */
#if IS_ENABLED(CONFIG_BCM_MPM)
#include "mpm.h"
#endif

#if defined(CC_BPM_SW_POOL_ENABLED) && !defined(CC_BPM_COMMON_CODE)
#define __STATIC__     static
#else
#define __STATIC__
#endif

/* Implementation notes on global instance of bpm_g.
 *
 * 1. Do not use a global pointer in bss to access global object in data.
 * 2. spinlock dynamically initialized in module_init, "after" memset.
 *    If bpm_g needs to be statically initialized as follows,
 *       = { .lock = __SPIN_LOCK_UNLOCKED(.lock), .buf_pool = NULL };
 *    ensure that memset does not re-zero-out spinlock_t lock.
 * 3. Arrange fields to avail of data locality (cacheline).
 * 4. BPM Buf Pool managed using an inverted stack, as opposed to a circular
 *    buffer, with a head, tail, last index.
 * 5. BPM buf alloc request is serviced by a pointer offseted into the buffer.
 *    All buffers will have a fixed FkBuff_t and HEADROOM. Pointer returned is
 *    hence the "data" pointer fed to DMA.
 * 6. All buffers will have a skb_shared_info at the end. Ths skb_shared_info
 *    is not to be relocated, based on the length of a received packet.
 * 7. A BPM based SKB MUST ONLY be attached to a BPM based buffer. BPM manages
 *    sk_buffs with minimal sk_buff initializaton.
 */
struct bpm {

    spinlock_t lock;
    spinlock_t hwbuf_freequeue_lock;   /* Lock to synchronize access to HW module for buffer allocation or free */
    uint32_t   hwbuf_freequeue_index;  /* Free queue to free HW allocated buffer back to the HW module */

    struct kmem_cache *bpmbuff_cache;  /* kmem cache pointer */
#if defined(CONFIG_BCM_BPM_BUF_TRACKING)
    uint32_t last_memsz;
#endif
    /* Primary cache for either HW/SW buffers and SKBs */
    bpm_cache_t bpm_buf_pool;
    bpm_skblist_t bpm_skb_pool;
    uint32_t last_buf_avail_snapshot;
    struct timer_list *soak_timer;
    void **buffers_for_exp;         /* temporary pool for storing buffer ptrs to expand buf_pool */
    void **buffers_to_free;         /* temporary pool for storing buffer ptrs that will be freed for shrinking */
    struct sk_buff * skbs_to_free;  /* temporary list of sk_buff(s) to be freed back to kernel */
    bpm_pool_cfg_t dyn_cfg;
    uint32_t stats_cor;
    bpm_pool_stats_t bpm_stats;
    bpm_pool_stats_t last_bpm_stats;
    uint32_t dyn_buf_lo_thresh;
    uint32_t max_dyn;
    void **mem_pool;
    uint32_t mem_idx;
    uint32_t rxbds;
    uint32_t tot_resv_buf;
} ____cacheline_aligned;

typedef struct bpm bpm_t;

bpm_t bpm_g; /* GLOBAL Instance of a BufferPoolManager */

#define BPM_DEFS()             bpm_t *bpm_pg = &bpm_g
static inline void bpm_buf_expand_post_event(void);
static inline void bpm_skb_expand_post_event(void);
static inline void *_bpm_construct_pdata(void *bpm_pg, gfp_t flags);
static inline void _bpm_destruct_pdata(uint32_t num_bufs, void **pbuf_arry);
static inline struct sk_buff *_bpm_construct_skb(gfp_t flags);
static inline void _bpm_destruct_skb(struct sk_buff *skb);
static int bpm_grow_skb_pool(uint32_t skb_grow, gfp_t flags);
static inline void _bpm_buf_set_default_mark(void *buf_p);
static inline void _bpm_set_buf_state_invalid(void *buf_p, void *ptr, uint32_t buf_idx);
static inline void *_get_buf_md_and_idx(void *buf_p, uint32_t *buf_idx);
static inline void _bpm_buf_set_base_pool_mark(void *buf_p, void *ptr, uint32_t buf_idx);
static inline void _bpm_buf_set_exp_pool_mark(void *buf_p, void *ptr, uint32_t buf_idx);
static inline void _bpm_set_buf_state_free(void *buf_p, void *ptr, uint32_t buf_idx);
static inline void _bpm_set_buf_state_alloc(void *buf_p, void *ptr, uint32_t buf_idx);
static inline bool _is_buf_cached(void *buf_p, void *ptr, uint32_t buf_idx);
static inline bool _is_buf_from_base_pool(void *buf_p, void *ptr, uint32_t buf_idx);
static inline bool _is_buf_state_alloc(void *buf_p, void *ptr, uint32_t buf_idx);
static inline uint32_t _bpm_get_buf_mark(void *buf_p, void *ptr, uint32_t buf_idx);
static inline uint32_t _bpm_get_buf_state(void *buf_p, void *ptr, uint32_t buf_idx);

/* Make sure bpm_cache_inline.h file is included after BPM_DEFS and other macro because
 * above defines are different for the SW/HW caches */
#include "bpm_cache_inline.h"

/* HW Buffer access lock */
#if defined(CONFIG_SMP) || defined(CONFIG_PREEMPT)
#define HWBUF_FQ_LOCK()     spin_lock_bh(&bpm_g.hwbuf_freequeue_lock)
#define HWBUF_FQ_UNLOCK()   spin_unlock_bh(&bpm_g.hwbuf_freequeue_lock)
#else
#define HWBUF_FQ_LOCK()     local_bh_disable()
#define HWBUF_FQ_UNLOCK()   local_bh_enable()
#endif

#if !defined(CC_BPM_COMMON_CODE)
struct task_struct *monitor_task = NULL;
wait_queue_head_t monitor_task_wqh;
volatile uint32_t monitor_task_wakeup;
#endif //CC_BPM_COMMON_CODE


#define HWBUF_FREE_QUEUE_SIZE_LOG2 8 //256
#define BPM_BUF_BULK_FREE_MAX 64


extern void skb_shinforeset(struct skb_shared_info *skb_shinfo);
extern struct sk_buff *skb_header_alloc_flags(gfp_t flags);
extern void skb_header_free(struct sk_buff *skb);
static void bpm_dump_buf_status_counters(void);
static inline void _bpm_buf_set_default_mark(void *buf_p);
static inline struct sk_buff *_bpm_get_skb_from_freelist(void);
static inline void _bpm_put_skb_to_freelist(struct sk_buff *skb);
static inline void _bpm_put_skblist_to_freelist(struct sk_buff *head, struct sk_buff *tail, int count);
static int bpm_calc_num_buf(uint32_t prcnt) __attribute__((unused));

#if IS_ENABLED(CONFIG_BCM_MPM) && !defined(CC_BPM_HW_POOL_ENABLED)
__STATIC__ inline bool _is_hw_buffer(void *buf_p);
#endif


__STATIC__ void bpm_sw_recycle_pNBuff(void *pNBuff, unsigned long context,
                                      uint32_t recycle_action);

#if defined(CONFIG_BCM_BPM_BUF_TRACKING)
/*
 *------------------------------------------------------------------------------
 * function   : bpm_get_buffer_base
 * description: Caculates base address given a pointer into a BPM buffer.
 *------------------------------------------------------------------------------
 */
void *bpm_get_buffer_base(void *buf_p)
{
    int i;
    uint32_t memsz;
    uint8_t *mem_p;
    uint8_t *test_p;
    uintptr_t diff;

    BPM_DEFS();

    if (buf_p == NULL)
        return NULL;

    test_p = (uint8_t *)buf_p;
    for (i = 0; i < bpm_pg->mem_idx; ++i) {
        /* Check if address is in a mem_pool range */
        mem_p = (uint8_t *)bpm_pg->mem_pool[i];
        memsz = (i == bpm_pg->mem_idx - 1) ? bpm_pg->last_memsz :
                                             BPM_MAX_MEMSIZE - L1_CACHE_BYTES;
        if ((test_p >= mem_p) && (test_p < (mem_p + memsz))) {
            diff = (uintptr_t)(test_p - mem_p);
            diff = (diff / BPM_BUF_SIZE) * BPM_BUF_SIZE;
            return (void *)(mem_p + diff);
        }
    }

    /* Invalid address */
    return (void *)NULL;
}

/*
 *------------------------------------------------------------------------------
 * function   : bpm_get_last_idx
 * description: Return the last index of the current active pool.
 *------------------------------------------------------------------------------
 */
int bpm_get_last_idx(void)
{
    BPM_DEFS();
    return BPM_BUF_POOL_TOP_IDX;
}
#endif

static inline void _bpm_buf_set_default_mark(void *buf_p)
{
    bpm_buf_metadata *md_ptr = (bpm_buf_metadata *)((uint8_t *)buf_p + BPM_BUF_TO_METADATA_OFFSET);
#if defined(CC_DBG_BPM_METADATA_INFO_CORRUPTION)
    md_ptr->signature_start = BPM_BUF_METADATA_SIG_START;
    md_ptr->mark            = INIT_POOL_MARKER;
    md_ptr->signature_end   = BPM_BUF_METADATA_SIG_END;
#else
    md_ptr->mark            = INIT_POOL_MARKER;
#endif  /* CC_DBG_BPM_METADATA_INFO_CORRUPTION */
}

/*
 * function   : _get_buf_md_and_idx
 * description: For the given buffer pointer returns meta data pointer and
 * buffer index if applicable.
 */
static inline void *_get_buf_md_and_idx(void *buf_p, uint32_t *buf_idx)
{
    bpm_buf_metadata *md_ptr = (bpm_buf_metadata *)((uint8_t *)buf_p + BPM_BUF_TO_METADATA_OFFSET);
    /* For now buf_idx is not applicable for SW Buffers */
    if (likely(buf_idx != NULL))
        *buf_idx = 0;
    return md_ptr;
}

static inline void _bpm_buf_set_base_pool_mark(void *buf_p, void *ptr, uint32_t buf_idx)
{
    bpm_buf_metadata *md_ptr = (bpm_buf_metadata *)ptr;
    ((bpm_buf_metadata *)md_ptr)->mark             = BASE_POOL_MARKER;
}

static inline bool _is_buf_cached(void *buf_p, void *ptr, uint32_t buf_idx)
{
    bpm_buf_metadata *md_ptr = (bpm_buf_metadata *)ptr;
    return ((md_ptr->mark == BASE_POOL_MARKER) || (md_ptr->mark == EXP_POOL_MARKER));
}

static inline bool _is_buf_from_base_pool(void *buf_p, void *ptr, uint32_t buf_idx)
{
    bpm_buf_metadata *md_ptr = (bpm_buf_metadata *)ptr;
#if defined(CC_DBG_BPM_METADATA_INFO_CORRUPTION)
    if ((md_ptr->signature_start != BPM_BUF_METADATA_SIG_START) || 
        (md_ptr->signature_end != BPM_BUF_METADATA_SIG_END))
    {
        BCM_LOG_ERROR(BCM_LOG_ID_BPM, "buf:%px Metadata corruption detected\n",buf_p);
    }
#endif
    return (md_ptr->mark == BASE_POOL_MARKER);
}

static inline void _bpm_buf_set_exp_pool_mark(void *buf_p, void *ptr, uint32_t buf_idx)
{
    bpm_buf_metadata *md_ptr = (bpm_buf_metadata *)ptr;
    md_ptr->mark             = EXP_POOL_MARKER;
}

static inline void _bpm_set_buf_state_free(void *buf_p, void *ptr, uint32_t buf_idx)
{
#if defined(CC_DBG_BPM_BUF_DOUBLE_FREE)
    bpm_buf_metadata *md_ptr = (bpm_buf_metadata *)ptr;
    md_ptr->buffer_state             = BPM_BUF_STATE_FREE_MARKER;
#endif /* CC_DBG_BPM_BUF_DOUBLE_FREE */
}

static inline void _bpm_set_buf_state_alloc(void *buf_p, void *ptr, uint32_t buf_idx)
{
#if defined(CC_DBG_BPM_BUF_DOUBLE_FREE)
    bpm_buf_metadata *md_ptr = (bpm_buf_metadata *)ptr;
    md_ptr->buffer_state             = BPM_BUF_STATE_ALLOC_MARKER;
#endif /* CC_DBG_BPM_BUF_DOUBLE_FREE */
}

static inline void _bpm_set_buf_state_invalid(void *buf_p, void *ptr, uint32_t buf_idx)
{
#if defined(CC_DBG_BPM_BUF_DOUBLE_FREE)
    bpm_buf_metadata *md_ptr = (bpm_buf_metadata *)ptr;
    md_ptr->buffer_state             = BPM_BUF_STATE_INVALID;
    md_ptr->mark                     = BPM_BUF_STATE_INVALID;
#endif /* CC_DBG_BPM_BUF_DOUBLE_FREE */
}

static inline bool _is_buf_state_alloc(void *buf_p, void *ptr, uint32_t buf_idx)
{
#if defined(CC_DBG_BPM_BUF_DOUBLE_FREE)
    bpm_buf_metadata *md_ptr = (bpm_buf_metadata *)ptr;
    return (md_ptr->buffer_state == BPM_BUF_STATE_ALLOC_MARKER);
#else
    return true;
#endif /* CC_DBG_BPM_BUF_DOUBLE_FREE */
}

static inline uint32_t _bpm_get_buf_state(void *buf_p, void *ptr, uint32_t buf_idx)
{
#if defined(CC_DBG_BPM_BUF_DOUBLE_FREE)
    bpm_buf_metadata *md_ptr = (bpm_buf_metadata *)ptr;
    return (md_ptr->buffer_state);
#else
    return 0;
#endif /* CC_DBG_BPM_BUF_DOUBLE_FREE */
}

static inline uint32_t _bpm_get_buf_mark(void *buf_p, void *ptr, uint32_t buf_idx)
{
    bpm_buf_metadata *md_ptr = (bpm_buf_metadata *)ptr;
#if defined(CC_DBG_BPM_METADATA_INFO_CORRUPTION)
    if ((md_ptr->signature_start != BPM_BUF_METADATA_SIG_START) || 
        (md_ptr->signature_end != BPM_BUF_METADATA_SIG_END))
    {
        BCM_LOG_ERROR(BCM_LOG_ID_BPM, "buf:%px Metadata corruption detected\n",buf_p);
    }
#endif
    return (md_ptr->mark);
}


/*
 *------------------------------------------------------------------------------
 * Function   : bpm_sw_alloc_buf
 * Description: allocates a buffer from SW buffer pool
 *------------------------------------------------------------------------------
 */
__STATIC__ void *bpm_sw_alloc_buf(void)
{
    return _bpm_cache_alloc_buf();
}

/*
 * Function   : bpm_sw_free_buf
 * Description: frees a buffer to SW buffer pool
 */
__STATIC__ void bpm_sw_free_buf(void *buf_p)
{
    uint32_t buf_idx;
    void *ptr = _get_buf_md_and_idx(buf_p, &buf_idx);
    _bpm_cache_free_buf(buf_p, ptr, buf_idx);
}

#define BPM_LOW_ALLOC_THRESH    (1024)

/*
 * Function   : bpm_sw_alloc_mult_buf
 * Description: allocates number of buffer from SW buffer pool with
 *              reservation priority
 */
__STATIC__ int bpm_sw_alloc_mult_buf(uint32_t num, void **buf_p, uint32_t prio)
{
    return _bpm_cache_alloc_mult_buf(num, buf_p, prio);
}

/*
 * Function   : bpm_sw_free_mult_buf
 * Description: frees a buffer to SW buffer pool
 */
__STATIC__ void bpm_sw_free_mult_buf(uint32_t num, void **buf_p)
{
    _bpm_cache_free_mult_buf(num, buf_p);
}

__STATIC__ void bpm_sw_free_hw_buf(void *pStart)
{
#if !IS_ENABLED(CONFIG_BCM_MPM)
    BPM_LOG_ERROR("Wrong path buffer shouldn't be freed here");
	return;
#else
    BPM_DEFS();
    HWBUF_FQ_LOCK();
    mpm_free_buf(bpm_g.hwbuf_freequeue_index, pStart);
    HWBUF_FQ_UNLOCK();
    BPM_STATS_INCR(skb_hwbuf_free_cnt);
#endif
}

__STATIC__ void bpm_sw_free_mult_hw_buf(uint32_t num, void **buf_p)
{
#if !IS_ENABLED(CONFIG_BCM_MPM)
    BPM_LOG_ERROR("Wrong path buffer shouldn't be freed here");
	return;
#else
    BPM_DEFS();
    HWBUF_FQ_LOCK();
    mpm_free_pdata_array(bpm_g.hwbuf_freequeue_index, num, (uint8_t **)buf_p);
    HWBUF_FQ_UNLOCK();
    BPM_STATS_ADD(skb_hwbuf_free_cnt, num);
#endif
}

/*
 *------------------------------------------------------------------------------
 * Function   : bpm_alloc_buf_mem
 * Description: Allocate a large memory chunk for carving out RX buffers
 *  The memory allocated is reset and flushed. A pointer to a cache aligned
 *  address of the requested size is returned. A pointer to the allocated
 *  memory is saved.
 *------------------------------------------------------------------------------
 */
static void *bpm_alloc_buf_mem(size_t memsz)
{
    BPM_DEFS();
    void *mem_p;

    BCM_LOG_FUNC(BCM_LOG_ID_BPM);

    memsz += L1_CACHE_BYTES;

    if (bpm_pg->mem_idx >= BPM_MAX_MEM_POOL_IX) {
        BPM_LOG_ERROR(
                "too many memory pools %d", bpm_pg->mem_idx);
        return NULL;
    }

#if defined(SUPPORT_32B_BPMBUF_PHYSADDR)
    if ((mem_p = kmalloc(memsz, GFP_ATOMIC | GFP_DMA32)) == NULL) {
#else
    if ((mem_p = kmalloc(memsz, GFP_ATOMIC)) == NULL) {
#endif
        BPM_LOG_ERROR( "kmalloc %d failure", (int)memsz);
        return NULL;
    }

    /* Future kfree */
    bpm_pg->mem_pool[bpm_pg->mem_idx] = mem_p;
    bpm_pg->mem_idx++;

    memset(mem_p, 0, memsz);
    cache_flush_len(mem_p, memsz); /* Flush invalidate */

    mem_p = (void *)L1_CACHE_ALIGN((uintptr_t)mem_p);  /* L1 cache aligned */

    return mem_p;
}
static int bpm_mem_pool_buf_alloc(uint32_t tot_num_buf)
{
    void *mem_p;
    uint32_t tot_mem_pool;
    uint32_t mem_pool_sz;
    uint32_t bufs_per_mem, memsz, i, num;
    void *mem_pool_p = NULL;
    uint8_t *base_p;   /* Start of a buffer where FkBuff_t resides */
    uint8_t *data_p;   /* Start of "data" buffer. Skip FkBuff, headroom */
    uintptr_t shinfo_p; /* Start of skb_shared_info in buffer */
    void *ptr;
    uint32_t buf_idx;
    BPM_DEFS();

    tot_mem_pool = (tot_num_buf / (BPM_MAX_MEMSIZE/BPM_BUF_SIZE));
    tot_mem_pool += ((tot_num_buf % (BPM_MAX_MEMSIZE/BPM_BUF_SIZE))? 1 : 0);
    num = tot_num_buf;

    if (tot_mem_pool > BPM_MAX_MEM_POOL_IX) {
        BPM_LOG_ERROR(
                "too many memory pools %d", tot_mem_pool);
        return BPM_ERROR;
    }

    mem_pool_sz = tot_mem_pool * sizeof(void *);
    if ((mem_pool_p = kmalloc(mem_pool_sz, GFP_ATOMIC)) == NULL) {
        BPM_LOG_ERROR(
            "kmalloc %d failure for mem_pool_p", mem_pool_sz);
        return BPM_ERROR;
    }
    bpm_pg->mem_pool = (void **)mem_pool_p;

    bpm_pg->mem_idx = 0; /* Index into memory pools allocated */

    /* Allocate chunks of memory, carve buffers */
    bufs_per_mem = (BPM_MAX_MEMSIZE - L1_CACHE_BYTES) / BPM_BUF_SIZE;

    while (num) {
        /* Chunk size */
        bufs_per_mem = (bufs_per_mem < num) ? bufs_per_mem : num;
        memsz = bufs_per_mem * BPM_BUF_SIZE;

        if ((mem_p = bpm_alloc_buf_mem(memsz)) == NULL)
            return BPM_ERROR;

        base_p = (uint8_t *)mem_p; /* Buffers are cached */

        for (i = 0; i < bufs_per_mem; i++, base_p += BPM_BUF_SIZE) {
            /* L1 cache aligned */
            base_p = (uint8_t *)L1_CACHE_ALIGN((uintptr_t)base_p );

            data_p = BCM_PSTART_TO_PDATA(base_p);

#if defined(CONFIG_BCM_BPM_BUF_TRACKING)
            data_p += BPM_TRACKING_HDR;
            bpm_pg->last_memsz = memsz;
#endif

            /* skb_shared_info must be cacheline aligned */
            shinfo_p = (uintptr_t)BPM_BUF_TO_PSHINFO(data_p);

            BPM_DBG_ASSERT(IS_ALIGNED(shinfo_p, L1_CACHE_BYTES));

            ptr = _get_buf_md_and_idx(data_p, &buf_idx);
            /* Save the data_p and not the base_p in the buf_pool[] table */
            _add_buf_to_base_pool((void *)data_p, ptr, buf_idx);

        }

        /* BCM_DBG_ASSERT that base_p after loop <= (mem_p + memsz) */

        BPM_LOG_DEBUG(
                      "allocated %4u %8s @ mem_p<%px> memsz<%06u>",
                      bufs_per_mem, "RxBufs", (void *)mem_p, memsz);

        num -= bufs_per_mem;

    }   /* while num */
    BPM_LOG_NOTICE( "tot_mem_pool=%u mem_idx:%u",
                   tot_mem_pool, bpm_pg->mem_idx);
    WARN_ON(bpm_pg->mem_idx < tot_mem_pool);
    BUG_ON(bpm_pg->mem_idx > tot_mem_pool);

    return BPM_SUCCESS;
}

/*
 *------------------------------------------------------------------------------
 * Function   : bpm_init_buf_pool
 * Description: Initialize buffer pool, with num buffers
 *  Pointers to pre-allocated memory pools are saved. See bpm_alloc_buf_mem()
 *
 *  Buffers in buf_pool are managed in an inverted stack, with buf_cur_idx
 *  moving from 0 to buf_top_idx-1. buf_cur_idx will always point to the next
 *  buffer available for allocation. A buffer may be freed by decrementing the
 *  buf_cur_idx (stack grows down). A stack algo is used to reduce the cache
 *  working set and wraparound handling of a <head,tail> index walking the
 *  entire buf_pool with wraparound.
 *------------------------------------------------------------------------------
 */
static int bpm_init_buf_pool(uint32_t tot_num_buf)
{
    uint32_t num;
    BPM_DEFS();
    uint8_t *data_p;   /* Start of "data" buffer. Skip FkBuff, headroom */
    void *ptr;
    uint32_t buf_idx;

    num = tot_num_buf;

    BPM_BUF_POOL_TOP_IDX = 0;
    BPM_STATS_SET(min_avail_cnt,tot_num_buf);
    if (bpm_pg->dyn_cfg.bpm_max_buf_count == tot_num_buf)
        bpm_mem_pool_buf_alloc(tot_num_buf);
    else {
        while (num) {
            if ((data_p = _bpm_construct_pdata(bpm_pg, GFP_KERNEL)) == NULL) {
                BPM_LOG_ERROR( "Kmem_cache_alloc %d failed",
                              (int)num);
                return BPM_ERROR;
            }

            ptr = _get_buf_md_and_idx(data_p, &buf_idx);
            /* Save the data_p and not the base_p in the buf_pool[] table */
            _add_buf_to_base_pool((void *)data_p, ptr, buf_idx);
            num--;
        } /* while num */
    }
    BPM_LOG_NOTICE( "buf_top_idx:%u", BPM_BUF_POOL_TOP_IDX);

#if defined(CONFIG_BCM_BPM_BUF_TRACKING)
    /* Set up static buffer pool */
    if (bpm_track_init_static_pool(bpm_pg->dyn_cfg.bpm_max_buf_count,
                                   BPM_BUF_POOL_TOP_IDX, bpm_pg->bpm_buf_pool.buf_pool))
        return BPM_ERROR;
#endif

    BPM_DBG_ASSERT(BPM_BUF_POOL_TOP_IDX != 0U);
    BPM_DBG_ASSERT(BPM_BUF_POOL_TOP_IDX == tot_num_buf);

    /* Inverted Stack - buf_cur_idx moves from [0 .. buf_top_idx) */
    BPM_BUF_POOL_CUR_IDX = 0U;

    BPM_BUF_POOL_EXP_TOP_IDX = BPM_BUF_POOL_EXP_CUR_IDX = 0;
    bpm_pg->max_dyn = bpm_pg->dyn_cfg.bpm_max_buf_count;
    BPM_WM_SET(max_buf_wm,(BPM_BUF_POOL_TOP_IDX + BPM_BUF_POOL_EXP_TOP_IDX));

    _bpm_upd_dyn_buf_lo_thresh();

    if ((BPM_BUF_POOL_TOP_IDX - BPM_BUF_POOL_CUR_IDX) == 0)
        return BPM_ERROR;
    else
        return BPM_SUCCESS;
}

#ifdef BPM_TEST
/*
 *------------------------------------------------------------------------------
 * Function   : bpm_fini_buf_pool
 * Description: Releases all buffers of the pool
 *------------------------------------------------------------------------------
 */
static void bpm_fini_buf_pool(void)
{
    void *mem_p;
    uint32_t i;
    BPM_DEFS();
    BPM_FLAGS_DEF();

    BCM_LOG_FUNC(BCM_LOG_ID_BPM);

    BPM_LOCK_IRQ();
    /* Release all memory pools allocated */
    if (IS_BPM_DYN_ALLOC_MODE()) {
        while (BPM_BUF_POOL_CUR_IDX == BPM_BUF_POOL_TOP_IDX) {
            mem_p = bpm_pg->bpm_buf_pool.buf_pool[--BPM_BUF_POOL_TOP_IDX];
            if (mem_p) {
#if defined(CONFIG_BCM_BPM_BUF_TRACKING)
                mem_p -= BPM_TRACKING_HDR;
#endif
                kmem_cache_free(bpm_pg->bpmbuff_cache, BCM_PDATA_TO_PSTART(mem_p));
            }
        }
    } else {
        for (i = 0; i < bpm_pg->mem_idx; i++) {
            mem_p = (uint8_t *)bpm_pg->mem_pool[i];
            if (mem_p)
                kfree(mem_p);
        }
    }
#if defined(CONFIG_BCM_BPM_BUF_TRACKING)
    bpm_track_disable();
    bpm_track_free_static_pool();
    bpm_pg->last_memsz = 0;
#endif

    memset((void*)bpm_pg, 0, sizeof(bpm_t));
    BPM_UNLOCK_IRQ();

    return;
}
#endif


#if !defined(CC_BPM_COMMON_CODE)
/* check if the buffer attached to the SKB is hw allocated buffer */
static inline bool _is_skb_with_hw_buf(void *skbp)
{
    struct sk_buff *skb = (struct sk_buff *)skbp;
    /* for now we depend on the recycle_key of the SKB to determine whether
     * the buffer is hw allocated or not */
    return bcm_compare_recycle_key(skb, g_gbpm_recycle_skb_hw_buf_key);
}
#endif

/*
 * Function   : bpm_sw_free_skb
 * Description: Free a sk_buff into free pool
 */
__STATIC__ void bpm_sw_free_skb(void *skbp)
{
    _bpm_cache_free_skb(skbp);
} /* bpm_sw_free_skb() */

#if defined(CONFIG_BCM_BPM_BULK_FREE)
/*
 *------------------------------------------------------------------------------
 * Function   : bpm_sw_free_mult_skb
 * Description: Free a list of sk_buff into free pool
 *------------------------------------------------------------------------------
 */
__STATIC__ void bpm_sw_free_mult_skb(void *head, void *tail, uint32_t len, uint32_t rst_cnt)
{
    _bpm_cache_free_mult_skb(head, tail, len, rst_cnt);
} /* bpm_sw_free_mult_skb */
#endif /* CONFIG_BCM_BPM_BULK_FREE */

#if !defined(CC_BPM_COMMON_CODE)
/*
 * Function   : bpm_sw_free_skblist
 * Description: Free a list of skb into free pool
 */
__STATIC__ void bpm_sw_free_skblist(void *head, void *tail, uint32_t skblistlen,
                                    uint32_t bufnum, void **bufp_arr)
{
#if !defined(CONFIG_BCM_BPM_BULK_FREE)
    BPM_DBG_ASSERT(0);
#else
    /* bulk free buf - single lock operation */
    if (bufnum != 0)
        bpm_sw_free_mult_buf(bufnum, bufp_arr);
    /* bulk free skb */
    if (skblistlen != 0)
        bpm_sw_free_mult_skb(head, tail, skblistlen);

#endif /* CONFIG_BCM_BPM_BULK_FREE */
} /* bpm_sw_free_skblist() */

/* Assumption: skb_list contains only BPM SKB and data buffer is either HW
 * allocated buffer or BPM buffer */
__STATIC__ void bpm_sw_free_mult_skb_and_buf(void *skb_list, uint32_t list_len)
{
    struct sk_buff *head, *tail;
    uint32_t skb_num,buf_num;
    void *buf_arr[BPM_BUF_BULK_FREE_MAX];
    struct sk_buff *freelist = (struct sk_buff *)skb_list;
    struct sk_buff *skb = NULL;

    if (unlikely((freelist == NULL) || (list_len == 0)))
    {
        BPM_LOG_ERROR("freelist is NULL");
        return;
    }

process_skb_list:
    BPM_LOG_DEBUG("list_len:%u\n",list_len);
    head = tail = freelist;
    skb_num = buf_num = 0;
    while (freelist && (buf_num < BPM_BUF_BULK_FREE_MAX))
    {
        skb       = freelist;
        freelist  = freelist->next;
        /* Assert if the skb is not a BPM skb */
        BCM_ASSERT((skb->recycle_flags & SKB_RECYCLE));

        /*
         * spc frags are in shinfo, so free them before shinfo
         * pristine check and reset.
         */
        if (skb->is_spc) {
            _bpm_sw_free_spc_frags(skb);
        }

        /* decouple the buffer from SKB */
        if (_is_skb_with_hw_buf(skb))
        {
           /* free fkb back to hwpool */
           bpm_sw_free_hw_buf(BCM_PHEAD_TO_PFKBUFF(skb->head));
        }
        else
        {
            buf_arr[buf_num++] = _bpm_invalidate_dirtyp(skb);
        }

        skb_num++;
    }
    tail = skb;
    tail->next = NULL;
    BPM_LOG_DEBUG("skb_num:%u, buf_num:%u head:%px tail:%px \n",skb_num, buf_num, head, tail);
    bpm_sw_free_skblist(head, tail, skb_num, buf_num, buf_arr);
    list_len -= skb_num;

    if (freelist != NULL)
        goto process_skb_list;

    if (list_len != 0)
        BPM_LOG_ERROR("Error: Wrong list_len");
}
/*
 * Function   : bpm_sw_invalidate_dirtyp
 * Description: Invalidate dirtyp of a given skb and return
 *              the bufp associated with it
 */
__STATIC__ void *bpm_sw_invalidate_dirtyp(void *p)
{
    return _bpm_invalidate_dirtyp(p);
}

/*
 * Function: bpm_sw_recycle_skb
 * Description: bcm_recycle_key_t hook registered with a skb allocated from the
 * BPM sk_buff pool. A BPM sk_buff, may ONLY be attached to a BPM data buffer.
 *
 * Recycle a data buf or sk_buff from the BPM preallocated buf or sk_buff pool
 *
 * Kernel may invoke the recycle function with recycle_flags either indicating
 * - that the attached BPM buffer needs to be returned into BPM "buf" pool.
 * - that the sk_buff itself needs to be returned to BPM "sk_buff" pool.
 *
 * An fkb_init() data buffer will be returned via:
 *      fkb_p->recycle_key = bdmf_sysb_recycle
 *
 * An fkb may be nbuf_xlate() to a BPM skb (i.e. bpm_sw_recycle_skb), while
 *    inheriting the original FkBuff_t:recycle_flags.
 *
 * The notion of recycle_context in FkBuff_t and sk_buff is INVALID:
 * - recycle_context is 32bit.
 * - FkBuff_t repurposed (union) dhd_pkttag_info_p. "repurpose = blatant hack"
 *
 */
__STATIC__ void bpm_sw_recycle_skb(void *skbv, unsigned long context,
                                   uint32_t recycle_action)
{
    struct sk_buff *skb = (struct sk_buff *)skbv;
    BPM_SKB_POOL_DBG_STATS_BPM_DEFS();

    /* SKB_DATA_RECYCLE action: recycle bpm buf */
    if (recycle_action & SKB_DATA_RECYCLE) {
        void *buf_p = (void*)BCM_PHEAD_TO_PDATA(skb->head);
        struct skb_shared_info *skb_shinfo = skb_shinfo(skb);
#if !defined(CONFIG_BCM_GLB_COHERENCY)
        uint8_t *dirty_p = (uint8_t*)skb_shinfo->dirty_p;
#endif /* !CONFIG_BCM_GLB_COHERENCY */

        /* Audit a BPM skb attached to a BPM buf layout */
        BPM_DBG_ASSERT(BPM_BUF_TO_PSHINFO(buf_p) == skb_shinfo);

        /*
         * spc frags are in shinfo, so free them before shinfo
         * pristine check and reset.
         */
        if (skb->is_spc) {
            _bpm_sw_free_spc_frags(skb);
        }

        /* User chose to clear SKB_BPM_PRISTINE, so full reset */
        if (unlikely((skb->recycle_flags & SKB_BPM_PRISTINE) == 0)) {
            /*TODO: For HWBUF_CACHE_SUPPORT we can free this buffer back to HW
             * but need to take a lock to update the cache top indexes properly
             * */
            skb_shinforeset(skb_shinfo); /* memset 0 and dataref = 1 */
            BPM_SKB_POOL_DBG_STATS_ADD(shinfo_reset_cnt, 1);
#if !defined(CONFIG_BCM_GLB_COHERENCY)
            cache_invalidate_len(buf_p, BCM_MAX_PKT_LEN);
            BPM_SKB_POOL_DBG_STATS_ADD(full_cache_inv_cnt, 1);
#endif /* !CONFIG_BCM_GLB_COHERENCY */
        }

#if !defined(CONFIG_BCM_GLB_COHERENCY)
        else if (dirty_p > (uint8_t *)buf_p) {
            int len = (uint8_t *)(dirty_p) - (uint8_t *)buf_p;
            len = len > BCM_MAX_PKT_LEN ? BCM_MAX_PKT_LEN : len;
            cache_invalidate_len(buf_p, len);
            BPM_SKB_POOL_DBG_STATS_ADD(part_cache_inv_cnt, 1);
        }
#endif /* !CONFIG_BCM_GLB_COHERENCY */

        /* else do nothing */

        skb_shinfo->dirty_p = NULL;

        bpm_sw_free_buf(buf_p); /* buf_p = skb->head + BCM_PKT_HEADROOM */
        return;
    }

    /* SKB_RECYCLE action: recycle sk_buff to BPM sk_buff pool */
    if (recycle_action & SKB_RECYCLE) {

        bpm_sw_free_skb(skb); /* Now free into BPM skb pool */
        return;
    }
    BPM_DBG_ASSERT(0);
}

__STATIC__ bool bpm_sw_is_skb_with_hw_buf(void *skbp)
{
    return _is_skb_with_hw_buf(skbp);
}

/*
 * Function: bpm_sw_recycle_skb_hw_buf
 * Description: bcm_recycle_key_t hook registered with a skb allocated from the
 * BPM sk_buff pool. A BPM sk_buff attached to a MPM data buffer.
 *
 * Recycle a data buf or sk_buff from the BPM preallocated buf or sk_buff pool
 *
 * Kernel may invoke the recycle function with recycle_flags either indicating
 * - that the attached buffer needs to be returned into MPM "buf" pool.
 * - that the sk_buff itself needs to be returned to BPM "sk_buff" pool.
 *
 * An fkb_init() data buffer will be returned via:
 *      fkb_p->recycle_key = bdmf_sysb_recycle
 *
 * An fkb may be nbuf_xlate() to a BPM skb (i.e. bpm_sw_recycle_skb), while
 *    inheriting the original FkBuff_t:recycle_flags.
 *
 * The notion of recycle_context in FkBuff_t and sk_buff is INVALID:
 * - recycle_context is 32bit.
 * - FkBuff_t repurposed (union) dhd_pkttag_info_p. "repurpose = blatant hack"
 *
 */
__STATIC__ void bpm_sw_recycle_skb_hw_buf(void *skbv, unsigned long context,
                                   uint32_t recycle_action)
{
    struct sk_buff *skb = (struct sk_buff *)skbv;
    BPM_SKB_POOL_DBG_STATS_BPM_DEFS();

    /* SKB_DATA_RECYCLE action: recycle bpm buf */
    if (recycle_action & SKB_DATA_RECYCLE) {
        struct skb_shared_info *skb_shinfo = skb_shinfo(skb);
#if !defined(CONFIG_BCM_GLB_COHERENCY)
        void *buf_p = (void*)BCM_PHEAD_TO_PDATA(skb->head);
        uint8_t *dirty_p = (uint8_t*)skb_shinfo->dirty_p;
#endif /* !CONFIG_BCM_GLB_COHERENCY */

        /* Audit a BPM skb attached to a BPM buf layout */
        BPM_DBG_ASSERT(BPM_BUF_TO_PSHINFO(buf_p) == skb_shinfo);

        /*
         * spc frags are in shinfo, so free them before shinfo
         * pristine check and reset.
         */
        if (skb->is_spc) {
            _bpm_sw_free_spc_frags(skb);
        }

        /* User chose to clear SKB_BPM_PRISTINE, so full reset */
        if (unlikely((skb->recycle_flags & SKB_BPM_PRISTINE) == 0)) {
            BCM_ASSERT(!skb->is_spc);
            skb_shinforeset(skb_shinfo); /* memset 0 and dataref = 1 */
            BPM_SKB_POOL_DBG_STATS_ADD(shinfo_reset_cnt, 1);
#if !defined(CONFIG_BCM_GLB_COHERENCY)
            cache_invalidate_len(buf_p, BCM_MAX_PKT_LEN);
            BPM_SKB_POOL_DBG_STATS_ADD(full_cache_inv_cnt, 1);
#endif /* !CONFIG_BCM_GLB_COHERENCY */
        }

#if !defined(CONFIG_BCM_GLB_COHERENCY)
        else if (dirty_p > (uint8_t *)buf_p) {
            int len = (uint8_t *)(dirty_p) - (uint8_t *)buf_p;
            len = len > BCM_MAX_PKT_LEN ? BCM_MAX_PKT_LEN : len;
            cache_invalidate_len(buf_p, len);
            BPM_SKB_POOL_DBG_STATS_ADD(part_cache_inv_cnt, 1);
        }
#endif /* !CONFIG_BCM_GLB_COHERENCY */

        /* else do nothing */

        skb_shinfo->dirty_p = NULL;

        /* Free the buffer back to MPM pool */
        bpm_sw_free_hw_buf(BCM_PHEAD_TO_PSTART(skb->head));
        return;
    }

    /* SKB_RECYCLE action: recycle sk_buff to BPM sk_buff pool */
    if (recycle_action & SKB_RECYCLE) {
        bpm_sw_free_skb(skb); /* Now free into BPM skb pool */
        return;
    }
    BPM_DBG_ASSERT(0);
}

/* Function: bpm_sw_free_buf_from_spc_skb
 * Description: Frees the given buffer associated with the SPC skb
 * skb : Its just for context and we won't update anything here in this SKB
 * bufp: Actual buffer that needs to be freed (if we create an SKB with this
 * bufp, it should be the skb->head ptr)*/
__STATIC__ void bpm_sw_free_buf_from_spc_skb(const void *ptr, void *bufp)
{
    struct sk_buff *skbp = (struct sk_buff *)ptr;
    BCM_ASSERT(skbp->is_spc);
    if (skbp->recycle_flags & SKB_DATA_HW_RECYCLE_CAPABLE)
        bpm_sw_free_hw_buf(BCM_PHEAD_TO_PSTART(bufp));
    else
        bpm_sw_free_buf(BCM_PHEAD_TO_PDATA(bufp));
}

/*
 * Function: _bpm_sw_free_spc_frags
 * Description: SPC SKBs are special WLAN SKBs that have N data
 * frags in shared info. These frags need to be freed to the
 * data pool when an SPC SKB is being recycled. This function
 * does that.
 */
__STATIC__ void bpm_sw_free_spc_frags(struct sk_buff *spc)
{
    uint8_t frag;

    for (frag = 0; frag < skb_shinfo(spc)->nr_frags; frag++) {
        uint8_t *d = (uint8_t *) skb_shinfo(spc)->frags[frag].data;
        uint16_t off = skb_frag_off(&skb_shinfo(spc)->frags[frag]);

        /* rewind fkBuff_t back too for this recycler (aka MPM) */
        bpm_sw_free_buf_from_spc_skb(spc, d - off);
    }

    skb_shinfo(spc)->nr_frags = 0;
    spc->is_spc = false;
    spc->is_spc_candidate = false;
    spc->spc_tot_len = 0;
}

#endif //CC_BPM_COMMON_CODE
/* Function: bpm_sw_add_skb_hwbuf_attach_cnt
 * Description: In case of SPC SKB we are attaching more than one buffer to a
 * single SKB and this API will help update the number of such HW buffers got
 * attached to a BPM SKB.
 * num: number of buffers that are added to the SPC skb apart from the one that
 * is referred by skb->data */
__STATIC__ void bpm_sw_add_skb_hwbuf_attach_cnt(uint32_t num)
{
    BPM_DEFS();
    BPM_STATS_ADD(skb_hwbuf_attach_cnt,num);
}

/*
 * Function   : bpm_sw_total_skb
 * Description: return max number of skbs in pool
 */
__STATIC__ uint32_t bpm_sw_total_skb(void)
{
    BPM_DEFS();
    BPM_LOG_INFO(":%u\n",BPM_SKB_POOL_BOUND);
    return BPM_SKB_POOL_BOUND;
}

/*
 * Function   : bpm_sw_avail_skb
 * Description: return avail number of skbs in free pool
 */
__STATIC__ uint32_t bpm_sw_avail_skb(void)
{
    BPM_DEFS();
    BPM_LOG_DEBUG(":%u\n",((BPM_SKB_POOL_BOUND - BPM_SKB_POOL_TOTAL) + BPM_SKB_POOL_AVAIL));
    return ((BPM_SKB_POOL_BOUND - BPM_SKB_POOL_TOTAL) + BPM_SKB_POOL_AVAIL);
}

#if !defined(CC_BPM_COMMON_CODE)
/*
 * Function   : bpm_sw_attach_skb
 * Description: Attach a BPM allocated sk_buf to a BPM data buffer.
 */
__STATIC__ void bpm_sw_attach_skb(void *skbp, void *buf, uint32_t datalen)
{
    BPM_SKB_POOL_DBG_STATS_BPM_DEFS();
    /* skb control buffer cb[] and wl_cb[] are not zeroed */
    _bpm_attach_skb(skbp, buf, datalen, false, SKB_CB_NOOP);
    BPM_SKB_POOL_DBG_STATS_ADD(shinfo_reset_cnt, 1);
}

/*
 * Function   : bpm_sw_attach_skb_no_shinfo_reset
 * Description: Attach a BPM allocated sk_buf to a BPM data buffer without
 * resetting shared info.
 */
__STATIC__ void bpm_sw_attach_skb_no_shinfo_reset(void *skbp, void *buf, uint32_t datalen)
{
    /* skb control buffer cb[] and wl_cb[] are not zeroed */
    _bpm_attach_skb(skbp, buf, datalen, true, SKB_CB_NOOP);
}

/*
 * Function   : bm_sw_attach_skb_hw_buf
 * Description: Attaches an BPM skb with hw buffer
 */
__STATIC__ inline void bpm_sw_attach_skb_hw_buf(void *skbp, void *buf, uint32_t datalen, uint32_t dataoffset, bool good_sharedinfo)
{
    BPM_DEFS();
    struct sk_buff *skb = (struct sk_buff *)skbp;
    _bpm_attach_skb_hw_buf(skb, buf, datalen, dataoffset, good_sharedinfo);
    skb->recycle_flags |= SKB_DATA_HW_RECYCLE_CAPABLE;
    bcm_set_recycle_key(skb, g_gbpm_recycle_skb_hw_buf_key);
    BPM_STATS_INCR(skb_hwbuf_attach_cnt);
}
#endif //CC_BPM_COMMON_CODE

/*
 * Function   : bpm_sw_alloc_skb
 * Description: Allocate a sk_buff from free pool
 */
__STATIC__ void *bpm_sw_alloc_skb(void)
{
    return _bpm_cache_alloc_skb();
} /* bpm_sw_alloc_skb() */

/*
 * Function   : bpm_sw_alloc_mult_skb
 * Description: Allocate mulitple sk_buff from free pool
 */
__STATIC__ void *bpm_sw_alloc_mult_skb(uint32_t request_num)
{
    return _bpm_cache_alloc_mult_skb(request_num);
} /* bpm_sw_alloc_mult_skb() */

/*
 * Function   : bpm_sw_alloc_buf_skb_attach
 * Description: allocates a buffer, an SKB from global buffer pool
 *              and attaches the SKB to the buffer and return the SKB
 * NOTE: Cut-n-paste from bpm_sw_alloc_buf, bpm_sw_alloc_skb,
 *       to avoid multiple lock/unlock, branch conditionals, prefetch, etc.
 */
__STATIC__ void *bpm_sw_alloc_buf_skb_attach(uint32_t datalen)
{
    return _bpm_cache_alloc_buf_skb_attach(datalen);
}

/*
 * Function   : bpm_sw_alloc_mult_buf_skb_attach
 * Description: allocates multiple buffers and sk_buffs from free pool,
 *              attaches buffers to SKBs and return SKB list linked through next
 */
__STATIC__ void *bpm_sw_alloc_mult_buf_skb_attach(uint32_t request_num,
        uint32_t datalen, uint32_t prio)
{
    struct sk_buff *skb, *next, *skb_list;
    void *buf_arr_p[BPM_ALLOC_MULTI_SKB_LIMIT];
    uint32_t buf_idx;
    BPM_DEFS();

    BPM_PREFETCH();

    BPM_DBG_ASSERT(request_num != 0U);

    if (request_num > BPM_ALLOC_MULTI_SKB_LIMIT) {
        BPM_LOG_ERROR( "BPM request %d is above the limit", request_num);
        goto alloc_fail;
    }

    if (bpm_sw_alloc_mult_buf(request_num, buf_arr_p, prio) != BPM_SUCCESS) {
        goto alloc_fail;
    }

    skb_list = (struct sk_buff *)bpm_sw_alloc_mult_skb(request_num);
    if (unlikely(skb_list == NULL)) {
        /* SKB alloc failed; Release buffers */
        bpm_sw_free_mult_buf(request_num, buf_arr_p);
        goto alloc_fail;
    }

    BPM_STATS_ADD(skb_bpm_alloc_cnt, request_num);

    /* Attach SKBs to the buffers */

    skb     = skb_list;
    buf_idx = 0;

    while (skb) {
        /* _bpm_attach_skb() will reset the skb->next so take a copy */
        next = skb->next;

        /* Attach SKB to buffer */
        /* clearing the shared info region to make sure the attached BPM buffer is pristine */
        _bpm_attach_skb(skb, buf_arr_p[buf_idx++], datalen, false, SKB_CB_ZERO);
        BPM_SKB_POOL_DBG_STATS_ADD(shinfo_reset_cnt, 1);

        skb->next = next;
        skb = next;
    }

    BCM_ASSERT(buf_idx == request_num);
    return (void *)skb_list;

alloc_fail:

    BPM_LOG_DEBUG( "%s: request_num %d failed\n", __func__, request_num);
    return NULL;
}



#ifdef BPM_TEST
/*
 *------------------------------------------------------------------------------
 * Function   : bpm_fini_skb_pool
 * Description: Release all sk_buffs in skb_freelist.
 *              For Use only in a test.
 *------------------------------------------------------------------------------
 */
static void bpm_fini_skb_pool(void)
{
    struct sk_buff *skb, *skb_freelist;
    uint32_t skb_errors, skb_avail, skb_total;
    BPM_DEFS();
    BPM_FLAGS_DEF();

    BCM_LOG_FUNC(BCM_LOG_ID_BPM);

    BPM_LOCK_IRQ();

    skb_freelist = bpm_pg->bpm_skb_pool.skb_freelist;
    skb_avail = BPM_SKB_POOL_AVAIL;
    skb_total = BPM_SKB_POOL_TOTAL;

    BPM_SKB_POOL_TOTAL = 0U;
    BPM_SKB_POOL_BOUND = 0U;
    BPM_SKB_POOL_AVAIL = 0U;
    bpm_pg->bpm_skb_pool.skb_freelist = (struct sk_buff *)NULL;

    BPM_UNLOCK_IRQ();

    /* sk_buffs allocated and not yet freed */
    skb_errors = skb_total - skb_avail;
    if (skb_errors)
        BPM_LOG_ERROR( "fini skb_pool inuse %u", skb_errors);

    /* walk free list releasing sk_buffs back to kmem_cache skbuff_head_cache */
    while ((skb = skb_freelist) != (struct sk_buff *)NULL) {
        skb_freelist = skb->next;

        _bpm_destruct_skb(skb); /* kmem_cache_free skbuff_head_cache */

        if (skb_avail)
            --skb_avail;
        else
            ++skb_errors; /* BPM internal error */
    }

    skb_errors += skb_avail; /* BPM internal error */

    if (skb_errors)
        BPM_LOG_ERROR( "fini skb_pool errors %u", skb_errors);
}
#endif

/*
 *------------------------------------------------------------------------------
 * Function   : bpm_init_skb_pool
 * Description: Initialize sk_buff pool, with  percent of the total buf_pool.
 * But when DYNAMIC_ALLOC is enabled we don't use the percent concept.
 * Preallocate a pool of sk_buff headers that have been preinitialized.
 * These sk_buff headers are not pointing to any data buffers.
 *
 * Assumes Kernel Network is inited (soc_init() --> skb_init() which will
 * setup the kmem_cache skbuff_head_cache, needed for skb_header_alloc()
 *
 *------------------------------------------------------------------------------
 */
static int bpm_init_skb_pool(uint32_t total_num_skb)
{
    struct sk_buff *skb;
    uint32_t skb_avail;
    BPM_DEFS();

    BCM_LOG_FUNC(BCM_LOG_ID_BPM);

    /* NO LOCK */

    bpm_pg->bpm_skb_pool.skb_freelist = NULL;

    for (skb_avail = 0U; skb_avail < total_num_skb; ++skb_avail) {
        skb = _bpm_construct_skb(GFP_KERNEL); /* allocate sk_buff structure */
        if (!skb) {
            BPM_LOG_ERROR( "skb pool init %u failure",
                total_num_skb - skb_avail);
            return BPM_ERROR;
        }

        /* All sk_buffs in BPM pool are in a "pristine" state */
        _bpm_pristine_skb(skb, 1); /* need_reset = 1 */
        BPM_SKB_POOL_DBG_STATS_ADD(skb_hdr_reset_cnt, 1);

        _bpm_put_skb_to_freelist(skb);
    }

    BPM_SKB_POOL_TOTAL = skb_avail;
    BPM_SKB_POOL_BOUND = bpm_pg->dyn_cfg.bpm_max_buf_count;
    BPM_WM_SET(max_skb_wm, BPM_SKB_POOL_TOTAL);
    BPM_WM_SET(min_skb_avail_cnt, BPM_SKB_POOL_AVAIL);
    BPM_LOG_NOTICE("skbs pool inited total %u", skb_avail);

    return BPM_SUCCESS;
}   /* bpm_init_skb_pool() */

/*
 * Function : Recycle BPM based NBuff type buffer
 */
__STATIC__ void bpm_sw_recycle_pNBuff(void *pNBuff, unsigned long context,
                                      uint32_t recycle_action)
{
    _bpm_recycle_pNBuff(pNBuff, context, recycle_action);
}

/*
 * function   : bpm_sw_get_dyn_buf_lvl
 * description: finds the current dynamic buffer level is high or low.
 */
__STATIC__ int bpm_sw_get_dyn_buf_lvl(void)
{
    BPM_DEFS();

    if (BPM_BUF_MAX_AVAIL_CNT(bpm_pg) > bpm_pg->dyn_buf_lo_thresh)
        return 1;
    return 0;
}

/*
 * function   : bpm_sw_get_total_bufs
 * description: Return the total number of buffers managed by BPM
 */
__STATIC__ uint32_t bpm_sw_get_total_bufs(void)
{
    BPM_DEFS();
    BPM_LOG_INFO(":%u\n",bpm_pg->dyn_cfg.bpm_max_buf_count);
    return bpm_pg->dyn_cfg.bpm_max_buf_count;
}

/*
 * function   : bpm_sw_get_avail_bufs
 * description: Return the current number of free buffers in the BPM pool
 */
__STATIC__ uint32_t bpm_sw_get_avail_bufs(void)
{
    BPM_DEFS();
    BPM_LOG_INFO(":%u\n",BPM_BUF_MAX_AVAIL_CNT(bpm_pg));
    return BPM_BUF_MAX_AVAIL_CNT(bpm_pg); /* computed using max_dyn and cur idx */
}

/*
 * function   : bpm_sw_get_max_dyn_bufs
 * description: Return the current number of free buffers in the BPM pool
 */
__STATIC__ uint32_t bpm_sw_get_max_dyn_bufs(void)
{
    BPM_DEFS();
    BPM_LOG_INFO(":%u\n",bpm_pg->max_dyn);
    return bpm_pg->max_dyn;
}

/* TODO: This function is defined temporarily to check with MPM, once the
 * MPM BPM integration is done, we will use the registered API instead of
 * going directly to the MPM.
 */
#if IS_ENABLED(CONFIG_BCM_MPM) && !defined(CC_BPM_HW_POOL_ENABLED)
__STATIC__ inline bool _is_hw_buffer(void *buf_p)
{
    return MPM_IS_MPM_BUFFER(buf_p);
}
#endif

/*
 * function   : bpm_sw_is_buf_hw_recycle_capable
 * description: check if buffer belongs to HW pool
 */
__STATIC__ bool bpm_sw_is_buf_hw_recycle_capable(void *buf_p)
{
#if IS_ENABLED(CONFIG_BCM_MPM) && !defined(CC_BPM_HW_POOL_ENABLED)
    return _is_hw_buffer(buf_p);
#else
    return false;
#endif
}

#if !defined(CC_BPM_COMMON_CODE)
/*
 * function   : bpm_sw_recycle_hw_buf
 * description: recycle buffer back to HW pool
 */
__STATIC__ void bpm_sw_recycle_hw_buf(void *buf_p, uint32_t recycle_context)
{
    bpm_sw_free_hw_buf(buf_p);
}

/*
 * function   : bpm_sw_recycle_hw_skb
 * description: recycle skb back to HW pool
 */
__STATIC__ void bpm_sw_recycle_hw_skb(void *skb_p, uint32_t recycle_context)
{
    /* does not support */
}

/*
 * function   : bpm_sw_register_hw_pool_api
 * description: register APIs to HW Pool management
 */
int bpm_sw_register_hw_pool_api(void *ops_p, void *id_p)
{
    return 0;
}
#endif

#if defined(BPM_TEST) && defined(CC_BPM_SW_POOL_ENABLED)
static void bpm_test(void)
{
    void *buf_p;

    bpm_init_buf_pool(896);
    buf_p = bpm_sw_alloc_buf();
    bpm_sw_free_buf(buf_p);
    bpm_init_skb_pool(896);
    /* bpm_sw_alloc_buf_skb_attach(100); */
    bpm_fini_skb_pool();
    bpm_fini_buf_pool();
}
#endif

void bpm_sw_dump_skbuffs(void)
{
    BPM_DEFS();
    BPM_FLAGS_DEF();

    BPM_LOCK_IRQ();
    printk("\n-------------------- BPM SKB Pool Status -----------------------\n");
    printk("skb_avail                       = %u\n", 
           BPM_SKB_POOL_AVAIL);
    printk("skb_total                       = %u\n", 
           BPM_SKB_POOL_TOTAL);
    printk("skb_bound                       = %u\n", 
           BPM_SKB_POOL_BOUND);
    printk("min_skb_avail_cnt               = %u\n", 
           BPM_WM_GET(min_skb_avail_cnt));
    printk("max_skb_wm                      = %u\n", 
           BPM_WM_GET(max_skb_wm));
    printk("max_inuse_skb_wm                = %u\n", 
           BPM_WM_GET(max_inuse_skb_wm));
#if defined(CC_BPM_SKB_POOL_STATS)
    printk("skb_alloc_cnt                   = %u\n", 
           BPM_STATS_GET(skb_alloc_cnt));
    printk("skb_mult_alloc_cnt              = %u\n", 
           BPM_STATS_GET(skb_mult_alloc_cnt));
    printk("skb_bpm_alloc_cnt               = %u\n", 
           BPM_STATS_GET(skb_bpm_alloc_cnt));
    printk("skb_free_cnt                    = %u\n", 
           BPM_STATS_GET(skb_free_cnt));
    printk("skb_fast_free_cnt               = %u\n", 
           BPM_STATS_GET(skb_fast_free_cnt));
    printk("skb_fail_cnt                    = %u\n", 
           BPM_STATS_GET(skb_fail_cnt));
    printk("skb_grow_cnt                    = %u\n", 
           BPM_STATS_GET(skb_grow_cnt));
    printk("skb_shrink_cnt                  = %u\n", 
           BPM_STATS_GET(skb_shrink_cnt));
#if defined(CC_BPM_SKB_POOL_DBG_STATS)
    printk("dbg_skb_hdr_reset_cnt           = %u\n", 
           BPM_STATS_GET(dbg_skb_hdr_reset_cnt));
    printk("dbg_shinfo_reset_cnt            = %u\n", 
           BPM_STATS_GET(dbg_shinfo_reset_cnt));
    printk("dbg_full_cache_inv_cnt          = %u\n", 
           BPM_STATS_GET(dbg_full_cache_inv_cnt));
    printk("dbg_part_cache_inv_cnt          = %u\n", 
           BPM_STATS_GET(dbg_part_cache_inv_cnt));
#endif /* CC_BPM_SKB_POOL_DBG_STATS */
#endif /* CC_BPM_SKB_POOL_STATS */
    printk("skb_hwbuf_attach_cnt            = %u\n", 
           BPM_STATS_GET(skb_hwbuf_attach_cnt));
    printk("skb_hwbuf_free_cnt              = %u\n", 
           BPM_STATS_GET(skb_hwbuf_free_cnt));
#if defined(CC_DBG_BPMSKB_PRISTINE)
    printk("pristine_chk_fail_cnt           = %u\n", 
           BPM_STATS_GET(skb_pristine_chk_fail_cnt));
#endif
    BPM_UNLOCK_IRQ();
}


void bpm_sw_release_expn_pool_buffers(void)
{
    BPM_DEFS();
    BPM_FLAGS_DEF();
    uint32_t expn_avail_cnt;
    uint32_t temp_buf_size;
    void **temp_buf = NULL;
    BPM_LOCK_IRQ();
    expn_avail_cnt = BPM_BUF_EXP_POOL_AVAIL_CNT(bpm_pg);
    temp_buf_size = (expn_avail_cnt * sizeof(void *));
    if (IS_BPM_DYN_ALLOC_MODE() && (expn_avail_cnt > 0)) {
        temp_buf = kmalloc(temp_buf_size, GFP_ATOMIC);
        if (temp_buf != NULL)
        {
            memcpy(temp_buf, &bpm_pg->bpm_buf_pool.exp_buf_pool[BPM_BUF_POOL_EXP_CUR_IDX], temp_buf_size);
            BPM_BUF_POOL_EXP_TOP_IDX -= expn_avail_cnt;
        }
        else
        {
            printk("Failed to allocate temporary buffer for instant shrink of expansion pool\n");
        }

    }
    BPM_UNLOCK_IRQ();
    if ((temp_buf != NULL) && (expn_avail_cnt > 0))
    {
        _bpm_destruct_pdata(expn_avail_cnt, temp_buf);
        kfree(temp_buf);
    }
    return;
}

void bpm_sw_read_status(bpm_status_t *usr_status)
{
    BPM_DEFS();
    BPM_FLAGS_DEF();
    BPM_LOCK_IRQ();
    BPM_STATS_SET(buf_top_idx,BPM_BUF_POOL_TOP_IDX);
    BPM_STATS_SET(buf_cur_idx,BPM_BUF_POOL_CUR_IDX);
    BPM_STATS_SET(exp_buf_top_idx,BPM_BUF_POOL_EXP_TOP_IDX);
    BPM_STATS_SET(exp_buf_cur_idx,BPM_BUF_POOL_EXP_CUR_IDX);
    BPM_STATS_SET(buf_avail_cnt,BPM_BUF_AVAIL_CNT(bpm_pg));
    BPM_STATS_SET(skb_avail,BPM_SKB_POOL_AVAIL);
    BPM_STATS_SET(skb_total,BPM_SKB_POOL_TOTAL);
    BPM_STATS_SET(skb_bound,BPM_SKB_POOL_BOUND);
    memcpy(&(usr_status->cfg.sw_pool_cfg),&bpm_pg->dyn_cfg,sizeof(bpm_pool_cfg_t));
    _bpm_get_pool_stats(&(usr_status->stats.sw_pool_stats));
    if (bpm_pg->stats_cor)
    {
        _bpm_update_wm();
        memcpy(&bpm_pg->last_bpm_stats,&bpm_pg->bpm_stats,sizeof(bpm_pool_stats_t));
    }
    BPM_UNLOCK_IRQ();

    return;
}

void bpm_sw_reset_status(void)
{
    BPM_DEFS();
    BPM_FLAGS_DEF();
    /* COR is enabled, so nothing to do here */
    if (bpm_pg->stats_cor)
        return;

    BPM_LOCK_IRQ();
    BPM_STATS_CLR(buf_alloc_cnt);
    BPM_STATS_CLR(buf_fail_cnt);
    BPM_STATS_CLR(buf_free_cnt);
    BPM_STATS_CLR(buf_expand_cnt);
    BPM_STATS_CLR(buf_shrink_cnt);
    BPM_STATS_CLR(buf_exp_fail_cnt);
    BPM_STATS_CLR(buf_inthr_alloc_cnt);
    BPM_STATS_CLR(skb_inthr_alloc_cnt);
    BPM_STATS_CLR(skb_alloc_cnt);
    BPM_STATS_CLR(skb_mult_alloc_cnt);
    BPM_STATS_CLR(skb_bpm_alloc_cnt);
    BPM_STATS_CLR(skb_free_cnt);
    BPM_STATS_CLR(skb_fast_free_cnt);
    BPM_STATS_CLR(skb_fail_cnt);
    BPM_STATS_CLR(skb_grow_cnt);
    BPM_STATS_CLR(skb_shrink_cnt);
    BPM_STATS_CLR(skb_hwbuf_attach_cnt);
    BPM_STATS_CLR(skb_hwbuf_free_cnt);
    BPM_STATS_SET(min_avail_cnt, BPM_BUF_AVAIL_CNT(bpm_pg));
    BPM_WM_SET(max_buf_wm, (BPM_BUF_POOL_TOP_IDX + BPM_BUF_POOL_EXP_TOP_IDX));
    BPM_WM_SET(max_inuse_buf_wm, (BPM_BUF_POOL_CUR_IDX + BPM_BUF_POOL_EXP_CUR_IDX));
    BPM_WM_SET(min_skb_avail_cnt, BPM_SKB_AVAIL_CNT(bpm_pg));
    BPM_WM_SET(max_inuse_skb_wm, BPM_SKB_INUSE_CNT(bpm_pg));
#if defined(CC_BPM_SKB_POOL_DBG_STATS)
    BPM_STATS_CLR(dbg_skb_hdr_reset_cnt);
    BPM_STATS_CLR(dbg_shinfo_reset_cnt);
    BPM_STATS_CLR(dbg_full_cache_inv_cnt);
    BPM_STATS_CLR(dbg_part_cache_inv_cnt);
#endif /* CC_BPM_SKB_POOL_DBG_STATS */
    BPM_UNLOCK_IRQ();
    return;
}

void bpm_sw_update_stats_cor(int enable)
{
    _bpm_update_stats_cor(enable);
}

int bpm_sw_get_stats_cor(void)
{
    return _bpm_get_stats_cor();
}

void bpm_sw_dump_buffers(void)
{
    int buf_idx;
    BPM_DEFS();
    BPM_FLAGS_DEF();

    printk("\n----------------- Buffer Pool ----------------\n");
    printk("\n  Idx Address0 Address1 Address2 Address3");
    printk(" Address4 Address5 Address6 Address7\n");

    if (IS_BPM_DYN_ALLOC_MODE())
        buf_idx = BPM_BUF_POOL_CUR_IDX;
    else
        buf_idx = 0;

    /* WARNING:
     * 1. buf_top_idx may not be a multiple of 8.
     * 2. buffers may appear multiple times, in a dump.
     */
    for (; (buf_idx < BPM_BUF_POOL_TOP_IDX); buf_idx += 8) {
        if ((buf_idx % 256) == 0)
            printk("\n");

        BPM_LOCK_IRQ();
        /* NOTE: Pointer to buffer start address is dumped */
        printk("[%3u] %px %px %px %px %px %px %px %px\n", buf_idx,
               BCM_PDATA_TO_PSTART(bpm_pg->bpm_buf_pool.buf_pool[buf_idx + 0]),
               BCM_PDATA_TO_PSTART(bpm_pg->bpm_buf_pool.buf_pool[buf_idx + 1]),
               BCM_PDATA_TO_PSTART(bpm_pg->bpm_buf_pool.buf_pool[buf_idx + 2]),
               BCM_PDATA_TO_PSTART(bpm_pg->bpm_buf_pool.buf_pool[buf_idx + 3]),
               BCM_PDATA_TO_PSTART(bpm_pg->bpm_buf_pool.buf_pool[buf_idx + 4]),
               BCM_PDATA_TO_PSTART(bpm_pg->bpm_buf_pool.buf_pool[buf_idx + 5]),
               BCM_PDATA_TO_PSTART(bpm_pg->bpm_buf_pool.buf_pool[buf_idx + 6]),
               BCM_PDATA_TO_PSTART(bpm_pg->bpm_buf_pool.buf_pool[buf_idx + 7]));
        BPM_UNLOCK_IRQ();
    }

    printk("\n");
    return;
}

const char *strBpmPort[] =
{
    "ETH ",
    "XTM ",
    "FWD ",
    "WLAN",
    "USB ",
    "MAX "
};

void bpm_sw_dump_thresh(void)
{
    BPM_DEFS();

    printk("\n-------------------- BPM Thresh -------------------\n");
    printk("tot_buf tot_resv_buf max_dyn   avail dyn_buf_lo_thr\n");
    printk("%7u %12u %7u %7u %14u\n",
        BPM_BUF_POOL_TOP_IDX, bpm_pg->tot_resv_buf, bpm_pg->max_dyn,
        BPM_BUF_AVAIL_CNT(bpm_pg), bpm_pg->dyn_buf_lo_thresh);
    printk("\n---------------------------------\n");
    printk("\n");
}

/*
 *------------------------------------------------------------------------------
 * function   : bpm_calc_num_buf
 * description: Finds the total memory available on the board, and assigns
 * one-ourth of the total memory to the buffers. Finally calculates the
 * number of buffers to be allocated based on buffer memory and buffer size.
 *------------------------------------------------------------------------------
 */
#if !defined(CONFIG_BRCM_IKOS)
static int bpm_calc_num_buf(uint32_t prcnt)
{
    uint64_t temp_size, tot_mem_size = (totalram_pages() * PAGE_SIZE);
    uint32_t buf_mem_size;

    temp_size = tot_mem_size;
    do_div(temp_size, 100);
    buf_mem_size = temp_size * prcnt;

#if !defined(CONFIG_BCM_BPM_DYNAMIC)
    /* Only print in static mode; Dynamic mode could call this function
     * multiple times */
    printk("BPM: tot_mem_size=%lldB (%lldMB), ", tot_mem_size, tot_mem_size>>20);
    printk("buf_mem_size <%d%%> =%dB (%dMB), ",
           prcnt, buf_mem_size, buf_mem_size>>20);
    printk("num of buffers=%d, buf size=%d\n",
           (unsigned int)(buf_mem_size / BPM_BUF_SIZE),
           (unsigned int)BPM_BUF_SIZE);
#endif

    return (buf_mem_size / BPM_BUF_SIZE);
}
#else
static int bpm_calc_num_buf(uint32_t prcnt)
{
    printk("BPM: CONFIG_BRCM_IKOS num of buffers=100, buf size=%d\n", (unsigned int)BPM_BUF_SIZE);
    return 100;
}
#endif

/*
 * -----------------------------------------------------------------------------
 * function    : _bpm_construct_pdata
 * description : Allocates buffer from bpmbuff_cache of size BPM_BUF_SIZE.
 * These buffers are L1_CACHE_BYTES aligned and it is also invalidated.
 * -----------------------------------------------------------------------------
 */
static inline void *_bpm_construct_pdata(void *bpm_pg, gfp_t flags)
{
    uint8_t *base_p = NULL;
    uint8_t *data_p = NULL; /* Start of "data" buffer. Skip FkBuff, headroom */
    struct skb_shared_info *skb_shinfo;

    /* Buffer from bpmbuff_cache is L1_CACHE_BYTES aligned. */
    if ((base_p = kmem_cache_alloc(((bpm_t *)bpm_pg)->bpmbuff_cache, flags)) == NULL) {
        BPM_LOG_ERROR( "Kmem_cache_alloc failed");
    } else {
        kmemleak_ignore(base_p);
        /*Clear shinfo area. */
        data_p = BCM_PSTART_TO_PDATA(base_p);
#if defined(CONFIG_BCM_BPM_BUF_TRACKING)
        data_p += BPM_TRACKING_HDR;
#endif
        skb_shinfo= BPM_BUF_TO_PSHINFO(data_p);
        skb_shinforeset(skb_shinfo); /* memset 0 and dataref = 1 */

        _bpm_buf_set_default_mark(data_p);
        BPM_DBG_ASSERT(IS_ALIGNED(shinfo_p, L1_CACHE_BYTES));
        cache_flush_len(base_p, BPM_BUF_SIZE);
    }

    return data_p;
}

/*
 * function    : _bpm_destruct_pdata
 * description : Function to free buffer allocated to kmem_cache object. This
 * funciton is called without holding the BPM_LOCK. 
 * */
static inline void _bpm_destruct_pdata(uint32_t num_bufs, void **pbuf_arry)
{
    uint32_t idx;
    BPM_DEFS();
    for(idx = 0; idx < num_bufs; idx++)
    {
        if (pbuf_arry[idx] != NULL)
        {
            /* Free buffer back to bpmbuf kmem_cache object */
#if defined(CONFIG_BCM_BPM_BUF_TRACKING)
            pbuf_arry[idx] -= BPM_TRACKING_HDR;
#endif
            kmem_cache_free(bpm_pg->bpmbuff_cache, BCM_PDATA_TO_PSTART(pbuf_arry[idx]));
            pbuf_arry[idx] = NULL;
        }
    }
    return;
}

static inline struct sk_buff *_bpm_construct_skb(gfp_t flags)
{
    struct sk_buff *skb = NULL;
    skb = skb_header_alloc_flags(flags);
    return skb;
}

static inline void _bpm_destruct_skb(struct sk_buff *skb)
{
    skb_header_free(skb);
}


#if defined(CC_BPM_COMMON_CODE)
bool bpm_sw_check_if_soak_timer_required(void)
{
    return _bpm_start_soak_timer();
}
#endif

static inline void bpm_buf_expand_post_event(void)
{
    BPM_DEFS();
    if (IS_BPM_DYN_ALLOC_MODE() && !IS_BPM_ALLOC_REACHED_MAX()) {
#if defined(CC_BPM_COMMON_CODE)
        wakeup_bpm_monitor_thread(BPM_BUF_EXPAND_EVENT);
#else
        monitor_task_wakeup |= BPM_BUF_EXPAND_EVENT;
        wake_up_interruptible(&monitor_task_wqh);
#endif //CC_BPM_COMMON_CODE
    }
}

static inline void bpm_skb_expand_post_event(void)
{
    BPM_DEFS();
    if (IS_BPM_SKB_DYN_ALLOC_MODE() && !IS_BPM_SKB_ALLOC_REACHED_MAX()) {
#if defined(CC_BPM_COMMON_CODE)
        wakeup_bpm_monitor_thread(BPM_SKB_EXPAND_EVENT);
#else
        monitor_task_wakeup |= BPM_SKB_EXPAND_EVENT;
        wake_up_interruptible(&monitor_task_wqh);
#endif //CC_BPM_COMMON_CODE
    }
}

#if !defined(CC_BPM_COMMON_CODE)
#if (LINUX_VERSION_CODE < KERNEL_VERSION(4,19,0))
static void bpm_soak_timer_handler(unsigned long arg)
#else
static void bpm_soak_timer_handler(struct timer_list *timer)
#endif
{
    monitor_task_wakeup |= BPM_SOAK_TIMER_EXPIRED;
    wake_up_interruptible(&monitor_task_wqh);
}
#endif //CC_BPM_COMMON_CODE

__STATIC__ void check_and_expand_sw_buf_pool(uint32_t *wakeup_event)
{
    BPM_DEFS();
    BPM_FLAGS_DEF();
    uint32_t avail_count = 0;
    uint32_t buffer_count = 0;
    uint32_t expand_num = 0;
    uint32_t act_expansion = 0;
    bpm_pool_cfg_t *dyn_cfg = &bpm_pg->dyn_cfg;
    BPM_LOCK_IRQ();
    avail_count = BPM_BUF_AVAIL_CNT(bpm_pg);
    BPM_UNLOCK_IRQ();
    if (avail_count < dyn_cfg->bpm_buf_avail_lower_th) {
        /* Allocate more buffers.*/
        if (dyn_cfg->bpm_buf_expand_step_size <= BPM_BUF_EXPANSION_ROOM(bpm_pg))
            expand_num = dyn_cfg->bpm_buf_expand_step_size;
        else
            expand_num = BPM_BUF_EXPANSION_ROOM(bpm_pg);
        buffer_count = _bpm_create_mult_bufs(expand_num, bpm_pg->buffers_for_exp);
        BPM_LOCK_IRQ();
        act_expansion = _bpm_add_buf_to_pool(buffer_count, bpm_pg->buffers_for_exp);
        if (unlikely(buffer_count < expand_num))
        {
            /* Could not create requested number of buffers */
            if (BPM_PRINT_FREQ(BPM_STATS_GET(buf_exp_fail_cnt)))
            {
                BPM_LOG_NOTICE(
                        "Could not create requested buffers (%u:%u:%u)",
                        buffer_count, expand_num, BPM_BUF_POOL_EXP_TOP_IDX);
            }
            BPM_STATS_INCR(buf_exp_fail_cnt);
        }
        avail_count = BPM_BUF_AVAIL_CNT(bpm_pg);
        BPM_UNLOCK_IRQ();
    }
    if ((avail_count >= dyn_cfg->bpm_buf_avail_lower_th) || (IS_BPM_ALLOC_REACHED_MAX()))
        *wakeup_event &= ~BPM_BUF_EXPAND_EVENT;
    /* Just now expanded, so no need to do a shrink now */
    *wakeup_event &= ~BPM_SOAK_TIMER_EXPIRED;
    if (unlikely(act_expansion < buffer_count))
    {
        /* Free the buffers back to kernel as there is no space to hold it in 
         * the buf_pool */
        _bpm_destruct_pdata((buffer_count - act_expansion), &bpm_pg->buffers_for_exp[act_expansion]);
    }
}

__STATIC__ void check_and_expand_sw_skb_pool(uint32_t *wakeup_event)
{
    BPM_DEFS();
    BPM_FLAGS_DEF();
    uint32_t avail_count = 0;
    bpm_pool_cfg_t *dyn_cfg = &bpm_pg->dyn_cfg;
    bpm_grow_skb_pool(dyn_cfg->bpm_skb_expand_step_size, GFP_KERNEL);
    BPM_LOCK_IRQ();
    avail_count = BPM_SKB_AVAIL_CNT(bpm_pg);
    if ((avail_count >= dyn_cfg->bpm_skb_avail_lower_th) || (IS_BPM_SKB_ALLOC_REACHED_MAX()))
        *wakeup_event &= ~BPM_SKB_EXPAND_EVENT;
    /* Just now expanded, so no need to do a shrink now */
    *wakeup_event &= ~BPM_SOAK_TIMER_EXPIRED;
    BPM_UNLOCK_IRQ();
}

__STATIC__ void check_and_shrink_sw_pool(uint32_t *wakeup_event)
{
    BPM_DEFS();
    BPM_FLAGS_DEF();
    uint32_t avail_count = 0;
    uint32_t shrink_step = 0;
    int32_t buf_free_count = 0;
    int32_t skb_free_count = 0;
    uint32_t continue_shrink = 0;
    struct sk_buff *free_skb = NULL;
    bpm_pool_cfg_t *dyn_cfg = &bpm_pg->dyn_cfg;
    BPM_LOCK_IRQ();
    avail_count = BPM_BUF_AVAIL_CNT(bpm_pg);
    if (BPM_BUF_EXP_POOL_AVAIL_CNT(bpm_pg) > dyn_cfg->bpm_buf_expn_pool_fast_shrink_th)
        shrink_step = (dyn_cfg->bpm_buf_shrink_step_size * FAST_SHRINK_MULT_FACTOR);
    else
        shrink_step = dyn_cfg->bpm_buf_shrink_step_size;
    BPM_LOG_INFO("avail_count:%u exp_buf_top_idx:%u, exp_buf_cur_idx:%u",avail_count,
            BPM_BUF_POOL_EXP_TOP_IDX,
            BPM_BUF_POOL_EXP_CUR_IDX);
    /* check if we can reduce available buffers */
    if ((avail_count >= bpm_pg->last_buf_avail_snapshot) &&
            (avail_count > dyn_cfg->bpm_buf_avail_lower_th + shrink_step) &&
            (BPM_BUF_POOL_EXP_TOP_IDX > BPM_BUF_POOL_EXP_CUR_IDX)) {
        /* We can free shrink_step_size buffers back to kernel */
        for (buf_free_count = 0;
                buf_free_count < shrink_step;
                buf_free_count++) {
            if ((BPM_BUF_POOL_EXP_TOP_IDX > 0) && ((BPM_BUF_POOL_EXP_TOP_IDX - 1) >= BPM_BUF_POOL_EXP_CUR_IDX))
                bpm_pg->buffers_to_free[buf_free_count] = _release_buf_from_exp_pool();
            else
                break;
        }
        continue_shrink |= (1 << BUF_SHRINK);
    }
    else
        continue_shrink &= ~(1 << BUF_SHRINK);
    bpm_pg->last_buf_avail_snapshot = BPM_BUF_AVAIL_CNT(bpm_pg);

    /*Shrink SKB's */
    shrink_step = dyn_cfg->bpm_skb_shrink_step_size;
    if((BPM_SKB_POOL_TOTAL > dyn_cfg->bpm_initial_skb_count) &&
            (BPM_SKB_POOL_AVAIL > (shrink_step + dyn_cfg->bpm_skb_avail_lower_th)))
    {
        /*create a list of SKB that can be freed back to kernel. */
        for(skb_free_count=0;
                skb_free_count < shrink_step;
                skb_free_count++) {
            free_skb = bpm_pg->bpm_skb_pool.skb_freelist;
            if(free_skb != NULL) {
                bpm_pg->bpm_skb_pool.skb_freelist = (struct sk_buff *)CLEAR_SKB_IN_BPM_SKBPOOL(free_skb->next);
                free_skb->next = bpm_pg->skbs_to_free;
                bpm_pg->skbs_to_free = free_skb;
                BPM_SKB_POOL_AVAIL--;
                BPM_SKB_POOL_TOTAL--;
                if (BPM_SKB_POOL_TOTAL == dyn_cfg->bpm_initial_skb_count)
                    break;
            }
            else
                break;
        }
        if (bpm_pg->skbs_to_free != NULL)
            BPM_STATS_INCR(skb_shrink_cnt);
        continue_shrink |= (1 << SKB_SHRINK);
    }
    else
    {
        continue_shrink &= ~(1 << SKB_SHRINK);
    }

    if (continue_shrink == 0)
        *wakeup_event &= ~(BPM_SOAK_TIMER_EXPIRED);

    BPM_UNLOCK_IRQ();
    /* Free the buffers here. */
    BPM_LOG_INFO( "Freeing %d BPM buffers",
            buf_free_count);
    if (buf_free_count != 0)
    {
        BPM_STATS_INCR(buf_shrink_cnt);
        _bpm_destruct_pdata(buf_free_count, bpm_pg->buffers_to_free);
    }

    /*Free the skbs here */
    BPM_LOG_INFO( "Freeing %d skb",
            skb_free_count);
    while (bpm_pg->skbs_to_free != (struct sk_buff *)NULL) {
        free_skb = bpm_pg->skbs_to_free;
        bpm_pg->skbs_to_free = free_skb->next;
        bcm_set_recycle_key(free_skb, BCM_NULL_RECYCLE_KEY);
        free_skb->recycle_flags = 0;
        _bpm_destruct_skb(free_skb);
    }

}

#if !defined(CC_BPM_COMMON_CODE)
static int bpm_monitor_thread(void *data)
{
    BPM_DEFS();
    BPM_FLAGS_DEF();
    bpm_pool_cfg_t *dyn_cfg = &bpm_pg->dyn_cfg;
    uint32_t wakeup_event;
    uint32_t avail_count = 0;

    while (1) {
        wait_event_interruptible(monitor_task_wqh, monitor_task_wakeup);
        wakeup_event = monitor_task_wakeup;
        monitor_task_wakeup = 0;
        BPM_LOG_INFO( "wakeup_event:%08x", wakeup_event);
        do {
            if (wakeup_event & (BPM_BUF_EXPAND_EVENT)) {
                BPM_LOG_INFO("BUF Expand Event");
                check_and_expand_sw_buf_pool(&wakeup_event);
            }

            if (wakeup_event & (BPM_SKB_EXPAND_EVENT)) {
                BPM_LOG_INFO("SKB Expand Event");
                /* Here BPM SKB pool is expanded in bpm_monitor_thread context
                 * hence GFP_KERNEL */
                check_and_expand_sw_skb_pool(&wakeup_event);
            }

            if (wakeup_event & (BPM_SOAK_TIMER_EXPIRED)) {
                BPM_LOG_INFO("Soak Timer Expired");
                /* Shrink SW pool(buffer and SKB) */
                check_and_shrink_sw_pool(&wakeup_event);
            }
            if (wakeup_event)
                yield();
            BPM_LOG_DEBUG( "wakeup_event:%08x",wakeup_event);
        } while(wakeup_event);
        BPM_LOCK_IRQ();
        avail_count = BPM_BUF_AVAIL_CNT(bpm_pg);
        /* If there is buffer in expansion pool or total skb is more than
         * initial level, then reschedule soak timer */
        if ((avail_count > (dyn_cfg->bpm_buf_avail_lower_th +
                        dyn_cfg->bpm_buf_shrink_step_size)) ||
              (BPM_SKB_POOL_AVAIL > (dyn_cfg->bpm_skb_avail_lower_th +
                                      dyn_cfg->bpm_skb_shrink_step_size)))
            bpm_start_soak_timer();

        BPM_UNLOCK_IRQ();
    }
    return 0;
}
#endif //CC_BPM_COMMON_CODE


static int get_bpm_dynamic_configs(void)
{
    BPM_DEFS();
    bpm_pool_cfg_t *dyn_cfg = &bpm_pg->dyn_cfg;
    unsigned int value;
    int ret = BPM_ERROR; /* Start with ERROR and rely on check_bpm_configs() to set */

#if !defined(CONFIG_BCM_BPM_DYNAMIC)
    value = CONFIG_BCM_BPM_BUF_MEM_PRCNT;
    dyn_cfg->bpm_mem_max_prcnt = value;
    dyn_cfg->bpm_max_buf_count = bpm_calc_num_buf(value);
    dyn_cfg->bpm_initial_buf_count = dyn_cfg->bpm_max_buf_count;
#else /* Dynamic BPM Buffer pool */

#if defined(CONFIG_BCM_BPM_DYNAMIC_TYPE_PRCNT)
    value = CONFIG_BCM_BPM_DYNAMIC_PRCNT_MAX_BUF;
    if (bpm_get_nvram_value(BPM_MAX_PRCNT_BUFFER_PSP_KEY, &value))
        goto config_exit;
    dyn_cfg->bpm_max_buf_count = bpm_calc_num_buf(value);

    value = CONFIG_BCM_BPM_DYNAMIC_PRCNT_INIT_BUF;
    if (bpm_get_nvram_value(BPM_INITIAL_PRCNT_BUFFER_PSP_KEY, &value))
        goto config_exit;
    dyn_cfg->bpm_initial_buf_count = bpm_calc_num_buf(value);
#else
    value = CONFIG_BCM_BPM_DYNAMIC_ABS_MAX_BUF;
    if (bpm_get_nvram_value(BPM_MAX_NUM_BUFFER_PSP_KEY, &value))
        goto config_exit;
    dyn_cfg->bpm_max_buf_count = value;

    value = CONFIG_BCM_BPM_DYNAMIC_ABS_INIT_BUF;
    if (bpm_get_nvram_value(BPM_INITIAL_NUM_BUFFER_PSP_KEY, &value))
        goto config_exit;
    dyn_cfg->bpm_initial_buf_count = value;
#endif

    value = CONFIG_BCM_BPM_DYNAMIC_AVAIL_LOW_TH;
    if (bpm_get_nvram_value(BPM_BUF_AVAIL_LOWER_THRESHOLD_PSP_KEY, &value))
        goto config_exit;
    dyn_cfg->bpm_buf_avail_lower_th = value;

    value = CONFIG_BCM_BPM_DYNAMIC_EXPAND_STEP_SIZE;
    if (bpm_get_nvram_value(BPM_BUF_EXPAND_STEP_PSP_KEY, &value))
        goto config_exit;
    dyn_cfg->bpm_buf_expand_step_size = value;

    value = CONFIG_BCM_BPM_DYNAMIC_SHRINK_STEP_SIZE;
    if (bpm_get_nvram_value(BPM_BUF_SHRINK_STEP_PSP_KEY, &value))
        goto config_exit;
    dyn_cfg->bpm_buf_shrink_step_size = value;

    /* bpm_buf_expn_pool_fast_shrink_th default will be same as
     * bpm_initial_buf_count */
    value = dyn_cfg->bpm_initial_buf_count;
    if (bpm_get_nvram_value(BPM_BUF_EXP_POOL_FAST_SHRINK_TH_PSP_KEY, &value))
        goto config_exit;
    dyn_cfg->bpm_buf_expn_pool_fast_shrink_th = value;

    value = BPM_SOAK_TIMER_DURATION;
    if (bpm_get_nvram_value(BPM_SOAK_TIMER_DURATION_PSP_KEY, &value))
        goto config_exit;
    dyn_cfg->bpm_soak_timer_duration = value;
#endif

    dyn_cfg->bpm_skb_pool_enable      = 1;
    dyn_cfg->bpm_max_skb_count        = dyn_cfg->bpm_max_buf_count;
    dyn_cfg->bpm_initial_skb_count    = dyn_cfg->bpm_initial_buf_count;
    dyn_cfg->bpm_skb_avail_lower_th   = dyn_cfg->bpm_buf_avail_lower_th;
    dyn_cfg->bpm_skb_expand_step_size = dyn_cfg->bpm_buf_expand_step_size;
    dyn_cfg->bpm_skb_shrink_step_size = dyn_cfg->bpm_buf_shrink_step_size;

    ret = check_bpm_configs(dyn_cfg);

#if defined(CONFIG_BCM_BPM_DYNAMIC)
config_exit:
#endif
    return ret;
}

int bpm_sw_pool_init(void *timer)
{
    uint32_t tot_num_buf;
    uint32_t init_num_buf;
    BPM_DEFS();
    uint32_t buf_pool_sz;
    void *buf_pool_p = NULL;
    uint32_t num_objs_per_slab;
    slab_flags_t bpmslab_flags;
#if defined(CC_BPM_SW_POOL_ENABLED) && !defined(CC_BPM_COMMON_CODE)
    uint32_t gbpm_debug = 1;
#endif

    memset((void*)bpm_pg, 0, sizeof(bpm_t));

    if (get_bpm_dynamic_configs() == BPM_ERROR) {
        BPM_LOG_ERROR(
                      "BPM module failed to get its configurations");
        return BPM_ERROR;
    }
    bpm_pg->dyn_cfg.bcm_max_pkt_len = BCM_MAX_PKT_LEN;
    bpm_pg->dyn_cfg.bpm_buf_size    = BPM_BUF_SIZE;
    tot_num_buf = bpm_pg->dyn_cfg.bpm_max_buf_count;
    init_num_buf = bpm_pg->dyn_cfg.bpm_initial_buf_count;

    BPM_LOG_DEBUG( "%s: bpm_pg<0x%px>", __FUNCTION__, bpm_pg);

    spin_lock_init(&bpm_pg->lock);
    /* Create kmem_cache */
#if defined(SUPPORT_32B_BPMBUF_PHYSADDR)
    bpmslab_flags = SLAB_HWCACHE_ALIGN | SLAB_CACHE_DMA32;
#else
    bpmslab_flags = SLAB_HWCACHE_ALIGN;
#endif
    bpm_pg->bpmbuff_cache = kmem_cache_create_usercopy("bpmbuf", BPM_BUF_SIZE,
                                              L1_CACHE_BYTES, bpmslab_flags, 
                                              BCM_PKT_HEADROOM_OFFSET,
                                              (BCM_PKT_HEADROOM + BCM_MAX_PKT_LEN + BCM_SKB_TAILROOM),
                                              NULL);
    if (bpm_pg->bpmbuff_cache == NULL) {
        BPM_LOG_ERROR("Failed to create bpmbuff kmem cache");
        return BPM_ERROR;
    }

    buf_pool_sz = init_num_buf * sizeof(void *);
    /* Base pool */
    if ((buf_pool_p = kmalloc(buf_pool_sz, GFP_KERNEL)) == NULL) {
        BPM_LOG_ERROR(
                      "kmalloc %d failure for buf_pool_p", buf_pool_sz);
        return BPM_ERROR;
    }

    bpm_pg->bpm_buf_pool.buf_pool = (void **)buf_pool_p;

    BPM_LOG_NOTICE( "num_objs_per_slab:%u init_num_buf:%u\n",num_objs_per_slab,init_num_buf);

    if (bpm_init_buf_pool(init_num_buf) == BPM_ERROR) {
        BPM_LOG_ERROR( "init buf_pool %u failure", init_num_buf);
        return BPM_ERROR;
    }

    /* Expansion pool */
    buf_pool_sz = ((tot_num_buf - init_num_buf) * sizeof(void *));
    if ((buf_pool_p = kmalloc(buf_pool_sz, GFP_KERNEL)) == NULL) {
        BPM_LOG_ERROR(
                      "kmalloc %d failure for expansion buf_pool_p", buf_pool_sz);
        return BPM_ERROR;
    }

    bpm_pg->bpm_buf_pool.exp_buf_pool = (void **)buf_pool_p;

    /* Preinitialize a pool of sk_buff(s), as a percent of tot_num_buf */
    if (bpm_init_skb_pool(bpm_pg->dyn_cfg.bpm_initial_skb_count) == BPM_ERROR) {
        BPM_LOG_ERROR( "init skb_pool failure");
        return BPM_ERROR;
    }

    /* Initialize memory for storing the list of buffers that will be freed */
    bpm_pg->buffers_for_exp = kmalloc(bpm_pg->dyn_cfg.bpm_buf_expand_step_size *
                                      sizeof(void *), GFP_KERNEL);
    if (bpm_pg->buffers_for_exp == NULL) {
        BPM_LOG_ERROR( "Kmalloc failure for dynamic expansion "
                                      "buffers_to_free");
        return BPM_ERROR;
    }

    /* Initialize memory for storing the list of buffers that will be freed */
    bpm_pg->buffers_to_free = kmalloc((bpm_pg->dyn_cfg.bpm_buf_shrink_step_size * FAST_SHRINK_MULT_FACTOR) *
                                      sizeof(void *), GFP_KERNEL);
    if (bpm_pg->buffers_to_free == NULL) {
        BPM_LOG_ERROR( "Kmalloc failure for dynamic shrink "
                                      "buffers_to_free");
        return BPM_ERROR;
    }

#if defined(CC_BPM_COMMON_CODE)
    bpm_pg->soak_timer = (struct timer_list *)timer;
#else
    bpm_pg->soak_timer = kmalloc(sizeof(struct timer_list), GFP_KERNEL);
    if (bpm_pg->soak_timer == NULL)
    {
        BPM_LOG_ERROR( "Kmalloc failure for soak timer");
        return BPM_ERROR;
    }
    /* Initialize Soak Timer */
#if (LINUX_VERSION_CODE < KERNEL_VERSION(4,19,0))
    init_timer(bpm_pg->soak_timer);
    bpm_pg->soak_timer->function = bpm_soak_timer_handler;
    bpm_pg->soak_timer->data = (unsigned long)bpm_pg;
#else
    timer_setup(bpm_pg->soak_timer, bpm_soak_timer_handler, 0);
#endif

    /* Initialize the BPM monitor thread */
    init_waitqueue_head(&monitor_task_wqh);
    monitor_task = kthread_create(bpm_monitor_thread, NULL, "bpm_monitor");
    wake_up_process(monitor_task);
#ifdef CC_BPM_SW_POOL_ENABLED
#undef GBPM_DECL
#define GBPM_DECL(HOOKNAME)   bpm_sw_ ## HOOKNAME,
    gbpm_bind(GBPM_BIND() gbpm_debug);
#endif
#endif //CC_BPM_COMMON_CODE

    /* HW buffer related initialization*/
    spin_lock_init(&bpm_pg->hwbuf_freequeue_lock);
#if IS_ENABLED(CONFIG_BCM_MPM) && !defined(CC_BPM_HW_POOL_ENABLED)
    if (mpm_free_ring_alloc(HWBUF_FREE_QUEUE_SIZE_LOG2, &bpm_pg->hwbuf_freequeue_index))
    {
        BPM_LOG_ERROR( "Failed to allocate a MPM free ring queue");
        return BPM_ERROR;
    }
#endif   /*CONFIB_BCM_MPM*/
    /* Enable COR for pool stats */
    bpm_pg->stats_cor = 1;
    return 0;
}

void bpm_sw_pool_exit(void)
{
#if 0
/*
 * need to see how we can properly exit the pool manager, as the allocated
 * buffers can still be in used at the time of exiting.  Need to figure out
 * something.  (Or we don't even need to worry about performing exit)
 */
    BPM_LOG_ERROR( "Cannot remove BPM Module!!!");

        gbpm_unbind();
        bpm_fini_skb_pool();
        bpm_fini_buf_pool();
    BPM_LOG_NOTICE( "BPM Module Exit");
    bpm_drv_destruct();
#endif
}

