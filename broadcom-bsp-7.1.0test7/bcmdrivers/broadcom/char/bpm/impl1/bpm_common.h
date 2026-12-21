#ifndef __BPM_COMMON_H_INCLUDED__
#define __BPM_COMMON_H_INCLUDED__

/*
<:copyright-BRCM:2020:proprietary:standard

   Copyright (c) 2020 Broadcom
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
 * File Name  : bpm_common.h
 * Description: This header provides definition of common APIs between pool
 *		manager implementation and BPM driver framework
 *******************************************************************************
 */

#include <bpmctl_common.h>

#if defined(CONFIG_BCM_BPM_HW_ENABLED)
#define CC_BPM_HW_POOL_ENABLED
#endif
#if defined(CONFIG_BCM_BPM_SW_ONLY) || defined(CONFIG_BCM_BPM_SW_BACKUP)
#define CC_BPM_SW_POOL_ENABLED
#endif

#if defined(CONFIG_BCM_BPM_HW_CACHE_SUPPORT)
#define CC_BPM_HW_CACHE_SUPPORT
#endif

/* #define CC_DBG_BPM_BUF_EXPANSION_POOL_UNDERRUN */
#define CC_DBG_BPM_BUF_DOUBLE_FREE
/* #define CC_DBG_BPM_METADATA_INFO_CORRUPTION */
/* #define CC_DBG_BPM_METADATA_DUMP */
/* #define CC_BPM_SKB_FREE_TO_TAIL */
#define CC_BPM_DEBUG_LOG
#if defined(CC_BPM_DEBUG_LOG)
#define BPM_LOG_ERROR(fmt, arg...)  BCM_LOG_ERROR(BCM_LOG_ID_BPM, fmt, ##arg)
#define BPM_LOG_NOTICE(fmt, arg...) BCM_LOG_NOTICE(BCM_LOG_ID_BPM, fmt, ##arg)
#define BPM_LOG_INFO(fmt, arg...)   BCM_LOG_INFO(BCM_LOG_ID_BPM, fmt, ##arg)
#define BPM_LOG_DEBUG(fmt, arg...)  BCM_LOG_DEBUG(BCM_LOG_ID_BPM, fmt, ##arg)
#else
#define BPM_LOG_ERROR(fmt, arg...) 
#define BPM_LOG_NOTICE(fmt, arg...)
#define BPM_LOG_INFO(fmt, arg...)
#define BPM_LOG_DEBUG(fmt, arg...)
#endif

/* BPM BUF Metadata definitions and macros */
#define BASE_POOL_MARKER           0xFFBAFFBA
#define EXP_POOL_MARKER            0xFFBAFFEA
#define INIT_POOL_MARKER           0xDEADBEEF
#define BPM_BUF_STATE_FREE_MARKER  0xB8FF7EE0
#define BPM_BUF_STATE_ALLOC_MARKER 0xB8FA556C
#define BPM_BUF_STATE_INVALID      0xFFFFFFFF
struct _bpm_buf_metadata {
#if defined(CC_DBG_BPM_METADATA_INFO_CORRUPTION)
#define BPM_BUF_METADATA_SIG_START 0xFEDCBA00
#define BPM_BUF_METADATA_SIG_END   0x00ABCDEF
    uint32_t signature_start;
    uint32_t mark;
    uint32_t buffer_state;
    uint32_t signature_end;
#else
    uint32_t  mark;
    uint32_t  buffer_state;
#endif
} ____cacheline_aligned;

typedef struct _bpm_buf_metadata bpm_buf_metadata;

#define CC_BPM_DBG_SKB_DOUBLE_FREE
#if defined(CC_BPM_DBG_SKB_DOUBLE_FREE)
#define MARK_SKB_IN_BPM_SKBPOOL(skb)   (((unsigned long)skb) | ((unsigned long)0x1))
#define CLEAR_SKB_IN_BPM_SKBPOOL(skb)  (((unsigned long)skb) & ((unsigned long)~0x1))
#define IS_SKB_IN_BPM_SKBPOOL(skb)     (((unsigned long)skb) & (unsigned long)0x1)
#else
#define MARK_SKB_IN_BPM_SKBPOOL(skb)   (skb)
#define CLEAR_SKB_IN_BPM_SKBPOOL(skb)  (skb)
#define IS_SKB_IN_BPM_SKBPOOL(skb)     0
#endif

#if defined(CONFIG_BCM_BPM_BUF_TRACKING)
#define BPM_TRACKING_HDR        L1_CACHE_BYTES
#define BPM_BUF_SIZE            (BCM_PKTBUF_SIZE + BPM_TRACKING_HDR)
#define BPM_TRK_DEF_LEN         10
#define BPM_TRK_MAX_LEN         100
#else
#define BPM_BUF_SIZE            (BCM_PKTBUF_SIZE + BPM_BUF_METADATA_SIZE)
#endif

/* Constant offset of BCM_PKTBUF_METADATA from pData in a BPM managed buffer */
#define BPM_BUF_TO_METADATA_OFFSET (BCM_MAX_PKT_LEN + BCM_PKT_TAILROOM)
#define BPM_BUF_METADATA_SIZE   sizeof(bpm_buf_metadata)

#define FAST_SHRINK_MULT_FACTOR 4

typedef struct _bpm_cache {
    uint32_t buf_top_idx;   /* true index of last slot in buf_pool */
    uint32_t buf_cur_idx;   /* cur index in inverted stack for allocation */
    void **buf_pool;        /* pool is managed as an inverted stack */
    uint32_t exp_buf_top_idx;   /* expansion buf pool top index where buffers are added/freed to kernel */
    uint32_t exp_buf_cur_idx;   /* expansion buf pool cur index that tracks the allocation/free with other drivers */
    void **exp_buf_pool;        /* pool is managed as an inverted stack */
}bpm_cache_t;

typedef struct _bpm_skb_list {
    uint32_t skb_avail;     /* sk_buff(s) available in free list */
    uint32_t skb_total;     /* total managed by pool. (alloc = total - avail) */
    uint32_t skb_bound;     /* pool total may not extend beyond bound */
    struct sk_buff * skb_freelist;  /* free list of sk_buff(s) in pool */
    struct sk_buff * skb_freelist_tail;  /* Tail of free list of sk_buff(s) in pool */
}bpm_skblist_t;

#define BPM_SOAK_TIMER_DURATION       10000

/* Monitor thread wakeup events */
#define BPM_BUF_EXPAND_EVENT          0x1
#define BPM_SKB_EXPAND_EVENT          0x2
#define BPM_HWBUF_EXPAND_EVENT        0x4
#define BPM_HWSKB_EXPAND_EVENT        0x8
#define BPM_SOAK_TIMER_EXPIRED        0x10

#define BUF_SHRINK                  0x1
#define SKB_SHRINK                  0x2
#define HW_BUF_SHRINK               0x4
#define HW_SKB_SHRINK               0x8

#if !defined(CC_BPM_SW_POOL_ENABLED)
static inline int bpm_sw_pool_init(void *ptr)
{
	return 0;
}

static inline void *bpm_sw_alloc_buf(void)
{
	return NULL;
}

static inline int bpm_sw_alloc_mult_buf(uint32_t num, void **buf_p, uint32_t prio)
{
	return BPM_ERROR;
}

static inline void bpm_sw_free_buf(void *buf_p)
{
	BCM_LOG_ERROR(BCM_LOG_ID_BPM,"Shouldn't be here:Potential buffer leak");
}

static inline void bpm_sw_free_fkb(void *buf_p)
{
	BCM_LOG_ERROR(BCM_LOG_ID_BPM,"Shouldn't be here:Potential buffer leak");
}

static inline void bpm_sw_free_mult_buf(uint32_t num, void **buf_p)
{
	BCM_LOG_ERROR(BCM_LOG_ID_BPM,"Shouldn't be here:Potential buffer leak");
}

static inline void *bpm_sw_alloc_skb(void)
{
	return NULL;
}

static inline void *bpm_sw_alloc_mult_skb(uint32_t request_num)
{
	return NULL;
}

static inline void *bpm_sw_alloc_buf_skb_attach(uint32_t datalen)
{
	return NULL;
}

static inline void *bpm_sw_alloc_mult_buf_skb_attach(uint32_t request_num,
        uint32_t datalen, uint32_t prio)
{
	return NULL;
}

static inline void bpm_sw_free_skb(void *skbp)
{
	BCM_LOG_ERROR(BCM_LOG_ID_BPM,"Shouldn't be here:Potential buffer leak");
}

static inline void bpm_sw_free_skblist(void *head, void *tail, uint32_t skbnum, uint32_t bufnum, void **bufp_arr)
{
	BCM_LOG_ERROR(BCM_LOG_ID_BPM,"Shouldn't be here:Potential buffer leak");
}

static inline void bpm_sw_free_mult_skb(void *head, void *tail, uint32_t num, uint32_t rst_cnt)
{
	BCM_LOG_ERROR(BCM_LOG_ID_BPM,"Shouldn't be here:Potential buffer leak");
}

static inline int bpm_sw_get_dyn_buf_lvl(void)
{
	return 0;
}

static inline uint32_t bpm_sw_get_total_bufs(void)
{
	return 0;
}

static inline uint32_t bpm_sw_get_avail_bufs(void)
{
	return 0;
}

static inline uint32_t bpm_sw_get_max_dyn_bufs(void)
{
	return 0;
}

static inline uint32_t bpm_sw_avail_skb(void)
{
	return 0;
}

static inline uint32_t bpm_sw_total_skb(void)
{
	return 0;
}

static inline void bpm_sw_read_status(bpm_status_t *pstatus)
{
}

static inline bool bpm_sw_check_if_soak_timer_required(void)
{
	return false;
}

static inline void bpm_sw_reset_status(void)
{
}

static inline int bpm_sw_get_stats_cor(void)
{
	return 0;
}

static inline void bpm_sw_update_stats_cor(int enable)
{
}

static inline void bpm_sw_release_expn_pool_buffers(void)
{
}

static inline void bpm_sw_dump_thresh(void)
{
}

static inline void bpm_sw_dump_buffers(void)
{
}

static inline void bpm_sw_dump_skbuffs(void)
{
}

static inline void check_and_expand_sw_buf_pool(uint32_t *wakeup_event)
{
}

static inline void check_and_expand_sw_skb_pool(uint32_t *wakeup_event)
{
}

static inline void check_and_shrink_sw_pool(uint32_t *wakeup_event)
{
	*wakeup_event = 0;
}

#else
void *bpm_sw_alloc_buf(void);
int bpm_sw_alloc_mult_buf(uint32_t num, void **buf_p, uint32_t prio);
void bpm_sw_free_buf(void *buf_p);
void bpm_sw_free_mult_buf(uint32_t num, void **buf_p);

void *bpm_sw_alloc_skb(void);
void *bpm_sw_alloc_mult_skb(uint32_t request_num);
void *bpm_sw_alloc_buf_skb_attach(uint32_t datalen);
void *bpm_sw_alloc_mult_buf_skb_attach(uint32_t request_num,
        uint32_t datalen, uint32_t prio);
void bpm_sw_free_skb(void *skbp);
void bpm_sw_free_skblist(void *head, void *tail, uint32_t skbnum, uint32_t bufnum, void **bufp_arr);

void bpm_sw_recycle_skb(void *skbv, unsigned long context,
			uint32_t recycle_action);

int bpm_sw_get_dyn_buf_lvl(void);
uint32_t bpm_sw_get_total_bufs(void);
uint32_t bpm_sw_get_avail_bufs(void);
uint32_t bpm_sw_get_max_dyn_bufs(void);
uint32_t bpm_sw_avail_skb(void);
uint32_t bpm_sw_total_skb(void);

void bpm_sw_read_status(bpm_status_t *pstatus);
void bpm_sw_reset_status(void);
void bpm_sw_update_stats_cor(int enable);
int  bpm_sw_get_stats_cor(void);
void bpm_sw_dump_buffers(void);
void bpm_sw_dump_thresh(void);
void bpm_sw_dump_skbuffs(void);
void bpm_sw_release_expn_pool_buffers(void);

int bpm_sw_pool_init(void *timer);
void bpm_sw_pool_exit(void);
void bpm_sw_free_buf_from_spc_skb(const void *skbp, void *bufp);
void bpm_sw_add_skb_hwbuf_attach_cnt(uint32_t num);
bool bpm_sw_is_buf_hw_recycle_capable(void *buf_p);
void bpm_sw_free_mult_skb(void *head, void *tail, uint32_t len, uint32_t rst_cnt);
void bpm_sw_free_hw_buf(void *buf_p);
void bpm_sw_free_mult_hw_buf(uint32_t num, void **buf_p);
bool bpm_sw_check_if_soak_timer_required(void);
void check_and_expand_sw_buf_pool(uint32_t *wakeup_event);
void check_and_expand_sw_skb_pool(uint32_t *wakeup_event);
void check_and_shrink_sw_pool(uint32_t *wakeup_event);
#endif

#if !defined(CC_BPM_HW_POOL_ENABLED)
static inline int bpm_hw_pool_init(void *ptr)
{
	return 0;
}

static inline void *bpm_hw_alloc_buf(void)
{
	return NULL;
}

static inline int bpm_hw_alloc_mult_buf(uint32_t num, void **buf_p, uint32_t prio)
{
	return BPM_ERROR;
}

static inline void bpm_hw_free_buf(void *buf_p)
{
#if IS_ENABLED(CONFIG_BCM_MPM) && defined(CONFIG_BCM_BPM_SW_ONLY)
	bpm_sw_free_hw_buf(buf_p);
#else
	BCM_LOG_ERROR(BCM_LOG_ID_BPM,"Shouldn't be here:Potential buffer leak");
#endif
}

static inline void bpm_hw_free_fkb(void *buf_p)
{
	BCM_LOG_ERROR(BCM_LOG_ID_BPM,"Shouldn't be here:Potential buffer leak");
}

static inline void bpm_hw_free_mult_buf(uint32_t num, void **buf_p)
{
#if IS_ENABLED(CONFIG_BCM_MPM) && defined(CONFIG_BCM_BPM_SW_ONLY)
	bpm_sw_free_mult_hw_buf(num, buf_p);
#else
	BCM_LOG_ERROR(BCM_LOG_ID_BPM,"Shouldn't be here:Potential buffer leak");
#endif
}

static inline void *bpm_hw_alloc_skb(void)
{
	return NULL;
}

static inline void *bpm_hw_alloc_mult_skb(uint32_t request_num)
{
	return NULL;
}

static inline void *bpm_hw_alloc_buf_skb_attach(uint32_t datalen)
{
	return NULL;
}

static inline void *bpm_hw_alloc_mult_buf_skb_attach(uint32_t request_num,
        uint32_t datalen, uint32_t prio)
{
	return NULL;
}

static inline void bpm_hw_free_skb(void *skbp)
{
	BCM_LOG_ERROR(BCM_LOG_ID_BPM,"Shouldn't be here:Potential buffer leak");
}

static inline void bpm_hw_free_skblist(void *head, void *tail, uint32_t skbnum, uint32_t bufnum, void **bufp_arr)
{
	BCM_LOG_ERROR(BCM_LOG_ID_BPM,"Shouldn't be here:Potential buffer leak");
}

static inline void bpm_hw_free_mult_skb(void *head, void *tail, uint32_t num, uint32_t rst_cnt)
{
	BCM_LOG_ERROR(BCM_LOG_ID_BPM,"Shouldn't be here:Potential buffer leak");
}

static inline int bpm_hw_get_dyn_buf_lvl(void)
{
	return 0;
}

static inline uint32_t bpm_hw_get_total_bufs(void)
{
	return 0;
}

static inline uint32_t bpm_hw_get_avail_bufs(void)
{
	return 0;
}

static inline uint32_t bpm_hw_get_max_dyn_bufs(void)
{
	return 0;
}

static inline uint32_t bpm_hw_avail_skb(void)
{
	return 0;
}

static inline uint32_t bpm_hw_total_skb(void)
{
	return 0;
}

static inline void bpm_hw_read_status(bpm_status_t *pstatus)
{
}

static inline int bpm_hw_register_hw_pool_api(void *ops_p, void *new_def_ring_id)
{
	return BPM_ERROR;
}

static inline bool bpm_hw_check_if_soak_timer_required(void)
{
	return false;
}

static inline void bpm_hw_reset_status(void)
{
}

static inline int bpm_hw_get_stats_cor(void)
{
	return 0;
}

static inline void bpm_hw_update_stats_cor(int enable)
{
}

static inline void bpm_hw_release_expn_pool_buffers(void)
{
}

static inline void check_and_expand_hw_buf_pool(uint32_t *wakeup_event)
{
}

static inline void check_and_expand_hw_skb_pool(uint32_t *wakeup_event)
{
}

static inline void check_and_shrink_hw_pool(uint32_t *wakeup_event)
{
	*wakeup_event = 0;
}
#else

bool is_hw_buffer(void *buf);
int bpm_hw_pool_init(void *ptr);
void *bpm_hw_alloc_buf(void);
int bpm_hw_alloc_mult_buf(uint32_t num, void **buf_p, uint32_t prio);
void bpm_hw_free_buf(void *buf_p);
void bpm_hw_free_fkb(void *buf_p);
void bpm_hw_free_mult_buf(uint32_t num, void **buf_p);
void *bpm_hw_alloc_skb(void);
void *bpm_hw_alloc_mult_skb(uint32_t request_num);
void *bpm_hw_alloc_buf_skb_attach(uint32_t datalen);
void *bpm_hw_alloc_mult_buf_skb_attach(uint32_t request_num, uint32_t datalen, uint32_t prio);
void bpm_hw_free_skb(void *skbp);
void bpm_hw_free_skblist(void *head, void *tail, uint32_t skbnum, uint32_t bufnum, void **bufp_arr);
void bpm_hw_free_mult_skb(void *head, void *tail, uint32_t num, uint32_t rst_cnt);
int bpm_hw_get_dyn_buf_lvl(void);
uint32_t bpm_hw_get_total_bufs(void);
uint32_t bpm_hw_get_avail_bufs(void);
uint32_t bpm_hw_get_max_dyn_bufs(void);
uint32_t bpm_hw_avail_skb(void);
uint32_t bpm_hw_total_skb(void);
void bpm_hw_read_status(bpm_status_t *pstatus);
int bpm_hw_register_hw_pool_api(void *ops_p, void *new_def_ring_id);
bool bpm_hw_check_if_soak_timer_required(void);
void bpm_hw_reset_status(void);
void bpm_hw_update_stats_cor(int enable);
int  bpm_hw_get_stats_cor(void);
void bpm_hw_release_expn_pool_buffers(void);
void bpm_hw_add_skb_hwbuf_attach_cnt(uint32_t num);
void bpm_hw_recycle_skb(void *skb_p, uint32_t recycle_context);
void check_and_expand_hw_buf_pool(uint32_t *wakeup_event);
void check_and_expand_hw_skb_pool(uint32_t *wakeup_event);
void check_and_shrink_hw_pool(uint32_t *wakeup_event);
#endif


void wakeup_bpm_monitor_thread(uint32_t event_mask);

/* Common Pool Manager APIs for ioctl */
/*
 * Function   : bpm_read_status
 * Description: function handler for read the status
 */
void bpm_read_status(bpm_status_t *pstatus);

/* Common Pool Manager APIs for ioctl */
/*
 * Function   : bpm_reset_status
 * Description: function handler to reset some of the bpm counters
 */
void bpm_reset_status(void);

/* Common Pool Manager APIs for ioctl */
/*
 * Function   : bpm_get_stats_cor
 * Description: function handler to get clear on read status for the bpm pool
 */
void bpm_get_stats_cor(bpmctl_cor_t *ptr);

/* Common Pool Manager APIs for ioctl */
/*
 * Function   : bpm_update_stats_cor
 * Description: function handler to update clear on read status for bpm pool
 */
void bpm_update_stats_cor(bpmctl_cor_t *ptr);

/*
 * Function   : bpm_dump_buffers
 * Description: function handler for dumping the buffers
 */
void bpm_dump_buffers(void);

/*
 * Function   : bpm_dump_thresh
 * Description: function for dumping the thresh
 */
void bpm_dump_thresh(void);

/*
 * Function   : bpm_dump_skbuffs
 * Description: function handler for dumping the skbuffs pool state
 */
void bpm_dump_skbuffs(void);

/*
 * Function   : bpm_release_expn_pool_buffers
 * Description: function handler for instant release of expansion pool buffers
 */
void bpm_release_expn_pool_buffers(void);

/* Common Pool Manager APIs for initialization and de-initiailization */
/*
 * Function   : bpm_ut_run
 * Description: function handler for starting UT test
 */
int bpm_ut_run(bpmctl_ut_t *ut_param);

int check_bpm_configs(void *ptr);
int bpm_get_nvram_value(char *key_name, unsigned int *value_p);
/* Common Pool Manager APIs for initialization and de-initiailization */
int bpm_pool_manager_init(void);
void bpm_pool_manager_exit(void);

#endif /*  __BPM_COMMON_H_INCLUDED__ */

