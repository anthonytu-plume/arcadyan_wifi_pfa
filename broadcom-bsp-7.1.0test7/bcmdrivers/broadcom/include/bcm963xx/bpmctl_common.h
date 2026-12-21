
#ifndef __BPMCTL_COMMON_H_INCLUDED__
#define __BPMCTL_COMMON_H_INCLUDED__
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
 * File Name  : bpmctl_common.h
 * Description: This file is common IOCTL interface between kernel and user
 *              space for BPM.
 *******************************************************************************
 */
#include <bcmtypes.h>
#define BPM_DEVNAME             "bpm"

/* BPM Character Device */
#define BPM_DRV_NAME            BPM_DEVNAME
#define BPM_DRV_DEVICE_NAME     "/dev/" BPM_DRV_NAME

#define BPMCTL_ERROR               (-1)
#define BPMCTL_SUCCESS             0

//#define CC_DBG_BPMBUF_PRISTINE
//#define CC_DBG_BPMSKB_PRISTINE
//#define CC_BPM_SKB_POOL_DBG_STATS
//#define CC_DBG_BPMSKB_VERBOSE
//#define CC_BPM_SKB_POOL_SUPPORT
//#define CC_DBG_BPMHW_STATS
/*
 * Ioctl definitions.
 */
typedef enum {
/* IOCTL cmd values 1 and 2 are mapped to FIBMAP and FIGETBSZ on ARM
   processor. Hence start all IOCTL values from 100 to prevent conflicts */
    BPMCTL_IOCTL_SYS = 100,
    BPMCTL_IOCTL_MAX
} bpmctl_ioctl_t;

typedef enum {
    BPMCTL_SUBSYS_STATUS,
    BPMCTL_SUBSYS_THRESH,
    BPMCTL_SUBSYS_BUFFERS,
    BPMCTL_SUBSYS_SKBUFFS,
    BPMCTL_SUBSYS_UT,
#if defined(CONFIG_BCM_BPM_BUF_TRACKING) || defined(BPM_TRACK)
    BPMCTL_SUBSYS_TRACK,
#endif
    BPMCTL_SUBSYS_MAX
} bpmctl_subsys_t;

typedef enum {
    BPMCTL_OP_GET,
    BPMCTL_OP_SET,
    BPMCTL_OP_ADD,
    BPMCTL_OP_REM,
    BPMCTL_OP_DUMP,
    BPMCTL_OP_GET_COR,
    BPMCTL_OP_SET_COR,
    BPMCTL_OP_DROP_DYNBUF,
    BPMCTL_OP_RESET,
    BPMCTL_OP_MAX
} bpmctl_op_t;

typedef struct {
    unsigned int total_run;
    unsigned int mult_num;
    unsigned int test;
#define BPM_UT_TEST_ALL		0
#define BPM_UT_TEST_SINGLE	((unsigned int)-1)
#define BPM_UT_TEST_MULTIPLE	((unsigned int)-2)
} bpmctl_ut_t;

typedef struct {
    int hw_pool_stat_cor;
    int sw_pool_stat_cor;
} bpmctl_cor_t;

#define MODE_STATIC         1
#define MODE_DYNAMIC        2
#if defined(CONFIG_BCM_BPM_HW_ENABLED) || defined(BPMCTL_HW_STATS)
typedef struct {
	uint32_t bpm_max_buf_count;
	uint32_t bpm_max_skb_count;
	int      bpm_ebuf_size;
	int      bpm_total_ebufs;
}bpm_hw_pool_cfg_t;

typedef struct {
    uint32_t buf_alloc_cnt;
    uint32_t buf_free_cnt;
    uint32_t buf_mult_alloc_cnt;
    uint32_t buf_mult_free_cnt;
    uint32_t buf_fail_cnt;
    uint32_t buf_avail_cnt;
    uint32_t skb_alloc_cnt;
    uint32_t skb_free_cnt;
    uint32_t skb_fail_cnt;
    uint32_t skb_mult_alloc_cnt;
    uint32_t skb_fast_free_cnt;
    uint32_t mult_free_skb_and_buf_cnt;
    uint32_t skb_avail_cnt;
    uint32_t max_inuse_skb_wm;
    uint32_t max_inuse_buf_wm;
    uint32_t bpm_avail_tokens;
    uint32_t hwbuf_attach_cnt;
    uint32_t hwbuf_free_cnt;
#if defined(CC_DBG_BPMHW_STATS)
    uint32_t skb_alloc_dbg;
    uint32_t skb_mult_alloc_dbg;
    uint32_t skb_mult_alloc_tot_dbg;
    uint32_t skb_and_data_alloc_dbg;
    uint32_t skb_and_data_mult_alloc_dbg;
    uint32_t skb_and_data_mult_alloc_tot_dbg;
#endif
} bpm_hw_pool_stats_t;
#endif

//#if defined(CONFIG_BCM_BPM_SW_ONLY) || defined(CONFIG_BCM_BPM_SW_BACKUP) || defined(BPMCTL_SW_STATS)
typedef struct {
    uint32_t mode;
    uint32_t bpm_mem_max_prcnt;
    uint32_t bcm_max_pkt_len;
    uint32_t bpm_buf_size;
    uint32_t bpm_max_buf_count;
    uint32_t bpm_initial_buf_count;
    uint32_t bpm_buf_avail_lower_th;
    uint32_t bpm_buf_expand_step_size;
    uint32_t bpm_buf_shrink_step_size;
    uint32_t bpm_buf_expn_pool_fast_shrink_th;
    uint32_t bpm_skb_pool_enable;
    uint32_t bpm_max_skb_count;
    uint32_t bpm_initial_skb_count;
    uint32_t bpm_skb_avail_lower_th;
    uint32_t bpm_skb_expand_step_size;
    uint32_t bpm_skb_shrink_step_size;
    uint32_t bpm_soak_timer_duration;
} bpm_pool_cfg_t;

typedef struct {
    uint32_t max_buf_wm;    /* maximum buffers watermark (maximum buffer created including expansion, tracks buf_top_idx)*/
    uint32_t max_inuse_buf_wm;    /* maximum buffer use watermark (maximum buffer used, tracks buf_cur_idx )*/
    uint32_t min_skb_avail_cnt;     /* minimum availability that skb pool reached through its lifetime */
    uint32_t max_skb_wm;    /* maximum skb created watermark reached through its lifetime including expansion */
    uint32_t max_inuse_skb_wm;    /* maximum skb in use watermark reached through its lifetime */
} bpm_pool_wm_t;

typedef struct {
    /* cache details */
    uint32_t buf_top_idx;
    uint32_t buf_cur_idx;
    uint32_t exp_buf_top_idx;
    uint32_t exp_buf_cur_idx;
    uint32_t buf_avail_cnt;
    uint32_t skb_avail;
    uint32_t skb_total;
    uint32_t skb_bound;
    /* status counters */
    uint32_t buf_alloc_cnt; /* count of allocated buffers */
    uint32_t buf_free_cnt;  /* count of free buffers (avail?) */
    uint32_t exp_buf_alloc_cnt; /* count of allocated buffers */
    uint32_t exp_buf_free_cnt;  /* count of free buffers (avail?) */
    uint32_t buf_fail_cnt;  /* statistics of allocs requests failures */
    uint32_t min_avail_cnt; /* minimal availability that bpm reached through its lifetime */
    uint32_t buf_expand_cnt;/* number of buffer expansion */
    uint32_t buf_shrink_cnt;/* number of buffer shrinks */
    uint32_t buf_exp_fail_cnt;/* number of buffer expansion failures */
    uint32_t buf_inthr_alloc_cnt; /* number of kernel allocation in bpm buf alloc context*/
#if defined(CC_DBG_BPMBUF_PRISTINE)
    uint32_t buf_pristine_chk_fail_cnt; /* number of BPM buffer pristine check fail count */
#endif //CC_DBG_BPMBUF_PRISTINE
    uint32_t skb_inthr_alloc_cnt; /* number of skb allocation that happens in skb alloc request context*/

    uint32_t skb_alloc_cnt; /* number of allocations serviced from pool */
    uint32_t skb_mult_alloc_cnt; /* number of bulk allocations serviced from pool */
    uint32_t skb_bpm_alloc_cnt; /* number of allocations with SKB */
    uint32_t skb_free_cnt;  /* number of recycles (frees back) to pool */
    uint32_t skb_fast_free_cnt;  /* number of recycles (frees back) to pool */
    uint32_t skb_fail_cnt;  /* number of failures, not essentially errors */
    uint32_t skb_grow_cnt;  /* number of times pool was extended */
    uint32_t skb_shrink_cnt; /* number of times skb pool shrunk */
#if defined(CC_DBG_BPMSKB_PRISTINE)
    uint32_t skb_pristine_chk_fail_cnt; /* number of BPM skb pristine check fail count */
#endif //CC_DBG_BPMSKB_PRISTINE
#if defined(CC_BPM_SKB_POOL_DBG_STATS)
    uint32_t dbg_skb_hdr_reset_cnt;  /* number of skb hdr resets */
    uint32_t dbg_shinfo_reset_cnt;   /* number of skb_shinfo resets */
    uint32_t dbg_full_cache_inv_cnt; /* number of full buffer cache invalidates */
    uint32_t dbg_part_cache_inv_cnt; /* number of partial cache invalidates */
#endif /* CC_BPM_SKB_POOL_DBG_STATS */
    uint32_t skb_hwbuf_attach_cnt;   /* number of SKBs attached with HW buffer */
    uint32_t skb_hwbuf_free_cnt;     /* number of buffers freed back to HW module */
    /* water markers */
    bpm_pool_wm_t wm;
} bpm_pool_stats_t;

//#endif
typedef struct {
#if defined(CONFIG_BCM_BPM_HW_ENABLED) || defined(BPMCTL_HW_STATS)
#if defined(CONFIG_BCM_BPM_HW_CACHE_SUPPORT) || defined(BPMCTL_HW_CACHE_SUPPORT)
    bpm_pool_stats_t hw_pool_stats;
#else
	bpm_hw_pool_stats_t hw_pool_stats;
#endif
#endif
#if defined(CONFIG_BCM_BPM_SW_ONLY) || defined(CONFIG_BCM_BPM_SW_BACKUP) || defined(BPMCTL_SW_STATS)
    bpm_pool_stats_t sw_pool_stats;
#endif
}bpm_stats_t;

typedef struct {
#if defined(CONFIG_BCM_BPM_HW_ENABLED) || defined(BPMCTL_HW_STATS)
#if defined(CONFIG_BCM_BPM_HW_CACHE_SUPPORT) || defined(BPMCTL_HW_CACHE_SUPPORT)
    bpm_pool_cfg_t hw_pool_cfg;
#else
	bpm_hw_pool_cfg_t hw_pool_cfg;
#endif
#endif
#if defined(CONFIG_BCM_BPM_SW_ONLY) || defined(CONFIG_BCM_BPM_SW_BACKUP) || defined(BPMCTL_SW_STATS)
    bpm_pool_cfg_t sw_pool_cfg;
#endif
}bpm_cfg_t;

typedef struct {
    bpm_cfg_t   cfg;
    bpm_stats_t stats;
}bpm_status_t;

#if defined(CONFIG_BCM_BPM_BUF_TRACKING) || defined(BPM_TRACK)
typedef enum {
    BPMCTL_TRK_STATUS,
    BPMCTL_TRK_ENABLE,
    BPMCTL_TRK_DISABLE,
    BPMCTL_TRK_DUMP,
    BPMCTL_TRK_PRINT,
    BPMCTL_TRK_BUFFERS,
    BPMCTL_TRK_TRAILS,
    BPMCTL_TRK_INC
} bpmctl_track_cmd_t;

typedef enum {
    BPMCTL_REF_BUFF,
    BPMCTL_REF_FKB,
    BPMCTL_REF_SKB,
    BPMCTL_REF_ANY
} bpmctl_reftype_t;

typedef enum {
    BPMCTL_DRV_BPM,
    BPMCTL_DRV_ETH,
    BPMCTL_DRV_XTM,
    BPMCTL_DRV_BDMF,
    BPMCTL_DRV_KERN
} bpmctl_drv_t;

typedef enum {
    BPMCTL_VAL_UNMARKED,
    BPMCTL_VAL_ALLOC,
    BPMCTL_VAL_CLONE,
    BPMCTL_VAL_RECYCLE,
    BPMCTL_VAL_FREE,
    BPMCTL_VAL_RX,
    BPMCTL_VAL_TX,
    BPMCTL_VAL_ENTER,
    BPMCTL_VAL_EXIT,
    BPMCTL_VAL_INFO,
    BPMCTL_VAL_INIT,
    BPMCTL_VAL_COPY_SRC,
    BPMCTL_VAL_COPY_DST,
    BPMCTL_VAL_XLATE,
} bpmctl_val_t;

typedef struct {
    bpmctl_track_cmd_t cmd;
    unsigned int filters;
    unsigned long long base;
    unsigned long long addr;
    bpmctl_reftype_t reftype;
    bpmctl_drv_t driver;
    bpmctl_val_t value;
    unsigned int info;
    unsigned int idle;
    unsigned int idle_min;
    unsigned int ref;
    unsigned int ref_min;
    unsigned int flip_endian;
    unsigned int len;
} bpmctl_track_t;

#define BPMCTL_TRK_BASE        (1 << 0)
#define BPMCTL_TRK_ADDR        (1 << 1)
#define BPMCTL_TRK_DRIVER      (1 << 2)
#define BPMCTL_TRK_VALUE       (1 << 3)
#define BPMCTL_TRK_INFO        (1 << 4)
#define BPMCTL_TRK_IDLE        (1 << 5)
#define BPMCTL_TRK_IDLEMIN     (1 << 6)
#define BPMCTL_TRK_REF         (1 << 7)
#define BPMCTL_TRK_REFMIN      (1 << 8)
#define BPMCTL_TRK_SET(X, Y)   ((X) |= (Y))
#define BPMCTL_TRK_GET(X, Y)   (((X) & (Y)) != 0)
#define BPMCTL_TRK_MATCH       1
#define BPMCTL_TRK_NOMATCH     -1
#endif

typedef struct {
    bpmctl_subsys_t subsys;
    bpmctl_op_t     op;
    bpmctl_ut_t ut;
    BCM_IOC_PTR(void *, ioctl_data);
#if defined(CONFIG_BCM_BPM_BUF_TRACKING) || defined(BPM_TRACK)
    bpmctl_track_t track;
#endif
} bpmctl_data_t;


#endif /*  __BPMCTL_COMMON_H_INCLUDED__ */

