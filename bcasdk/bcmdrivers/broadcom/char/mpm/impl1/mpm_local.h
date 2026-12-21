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
*
* File Name  : mpm_local.h
*
* Description: Broadcom Memory Pool Manager (MPM) Local Header File
*
*******************************************************************************
*/

#ifndef __MPM_LOCAL_H_INCLUDED__
#define __MPM_LOCAL_H_INCLUDED__

#include <linux/bcm_log.h>
#include "mpm_driver.h"

/* types of pool buffer size calculation */
/* pool#0 = SKB_SIZE, pool#1 = BCM_PKTBUF_SIZE */
#define MPM_POOL_BUFFER_SIZE_SW_BPM_ONLY    1

/* default 1, 2, 4, and 8 pool size */
#define MPM_POOL_BUFFER_SIZE_RUNNER_DEFAULT 2

/* pool#0 = 1, pool#1 = 2, pool#2/#3 = 2048 byte or BCM_PKTBUF_SIZE */
#define MPM_POOL_BUFFER_SIZE_DYNAMIC        3

#if IS_ENABLED(CONFIG_BCM_RDPA)
#define CC_MPM_RUNNER
#define CC_MPM_POOL_BUFFER_SIZE_IMPL   MPM_POOL_BUFFER_SIZE_DYNAMIC

#if defined(CC_MPM_RUNNER) && \
    (CC_MPM_POOL_BUFFER_SIZE_IMPL == MPM_POOL_BUFFER_SIZE_SW_BPM_ONLY)
#error "MPM_RUNNER does not support buffer size based on SW-BPM only"
#endif

#else /* #if IS_ENABLED(CONFIG_BCM_ARCHER) */
#if IS_ENABLED(CONFIG_BCM_CROSSBOW) && defined(CONFIG_BCM_MPM_MULTIPLE_POOL)
#define CC_MPM_POOL_BUFFER_SIZE_IMPL MPM_POOL_BUFFER_SIZE_DYNAMIC
#else
#define CC_MPM_POOL_BUFFER_SIZE_IMPL  MPM_POOL_BUFFER_SIZE_SW_BPM_ONLY 
#endif
#endif
/* Generic MPM buffer pool size implementation. By default its is enabled.*/
#define CC_MPM_DYNAMIC_POOL_GENERIC

#define CC_MPM_SKB_TAIL_END_INIT
#define CC_MPM_DATA_SHINFO_INIT

#define isLogDebug bcmLog_logIsEnabled(BCM_LOG_ID_MPM, BCM_LOG_LEVEL_DEBUG)
#define __logDebug(fmt, arg...)   BCM_LOG_DEBUG(BCM_LOG_ID_MPM, fmt, ##arg)
#define __logInfo(fmt, arg...)    BCM_LOG_INFO(BCM_LOG_ID_MPM, fmt, ##arg)
#define __logNotice(fmt, arg...)  BCM_LOG_NOTICE(BCM_LOG_ID_MPM, fmt, ##arg)
#define __logError(fmt, arg...)   BCM_LOG_ERROR(BCM_LOG_ID_MPM, fmt, ##arg)

#define __debug(fmt, arg...)                    \
    BCM_LOGCODE(                                \
        if(isLogDebug)                          \
            bcm_print(fmt, ##arg); )

#define MPM_MEMBER_SIZEOF(_type, _member)       \
    (sizeof(((_type *)(NULL))->_member))

#if defined(CONFIG_BCM963146)
  #define MPM_EBUF_TOTAL_MAX_SHIFT        17 /* 128K EBUFs */
#elif defined(CONFIG_BCM96813) || defined(CONFIG_BCM96765) || defined(CONFIG_BCM96766) || defined(CONFIG_BCM96776) || defined(CONFIG_BCM96775)
  #if defined(CONFIG_BRCM_QEMU)
    #define MPM_EBUF_TOTAL_MAX_SHIFT        17 /* 128K EBUFs */
  #else
    #define MPM_EBUF_TOTAL_MAX_SHIFT        18 /* 256K EBUFs */
  #endif
#else
    #error "Unknown SoC"
#endif

#if defined(CONFIG_BCM96765) || defined(CONFIG_BCM96766)
#define MPM_MAX_PKT_OVERHEAD_SUPPORTED      (0xFF * 4)
#else
/* Default to 2048 bytes for all other platforms */
#define MPM_MAX_PKT_OVERHEAD_SUPPORTED      (2048)
#endif
#define MPM_EBUF_TOTAL_MAX              (1 << MPM_EBUF_TOTAL_MAX_SHIFT)
#define MPM_NBR_OF_POOLS                4

#define MPM_BUF_SIZE_IMPL               2

#if defined(CONFIG_BCM96813) || defined(CONFIG_BCM963146)
#define MPM_ALLOC_RING_MAX              32
#define MPM_FREE_RING_MAX               12
#elif defined(CONFIG_BCM96765) || defined(CONFIG_BCM96766) || defined(CONFIG_BCM96776) || defined(CONFIG_BCM96775)
#define MPM_ALLOC_RING_MAX              16
#define MPM_FREE_RING_MAX               8
#endif


#if (MPM_BUF_SIZE_IMPL == 1)
#define MPM_BUF_SIZE_DISABLED           0
#define MPM_BUF_SIZE_1                  1
#define MPM_BUF_SIZE_2                  2
#define MPM_BUF_SIZE_3                  3
#define MPM_BUF_SIZE_4                  4
#define MPM_BUF_SIZE_5                  5
#define MPM_BUF_SIZE_8                  6
#define MPM_BUF_SIZE_10                 7
#define MPM_BUF_SIZE_20                 8
#define MPM_BUF_SIZE_40                 9
#define MPM_BUF_SIZE_MAX                10
#define MPM_MAX_EBUF_NUM                40
#else /* if (MPM_BUF_SIZE_IMPL == 2) */
#define MPM_BUF_SIZE_DISABLED           0
#define MPM_BUF_SIZE_1                  1
#define MPM_BUF_SIZE_2                  2
#define MPM_BUF_SIZE_3                  3
#define MPM_BUF_SIZE_4                  4
#define MPM_BUF_SIZE_5                  5
#define MPM_BUF_SIZE_6                  6
#define MPM_BUF_SIZE_7                  7
#define MPM_BUF_SIZE_8                  8
#define MPM_BUF_SIZE_10                 10
#define MPM_BUF_SIZE_20                 20
#define MPM_BUF_SIZE_MAX                20
#define MPM_MAX_EBUF_NUM                20
#endif

#define MPM_SKB_SIZE                    mpm_skb_size()
#define MPM_SKB_USERS_OFFSET            mpm_skb_users_offset()
#define MPM_SKB_USERS_SIZE              mpm_skb_users_size()
#define MPM_SKB_NEXT_OFFSET             mpm_skb_next_offset()
#define MPM_SKB_PREV_OFFSET             mpm_skb_prev_offset()
#define MPM_SKB_HEAD_OFFSET             mpm_skb_head_offset()
#define MPM_SKB_DATA_OFFSET             mpm_skb_data_offset()
#define MPM_SKB_TAIL_OFFSET             mpm_skb_tail_offset()
#define MPM_SKB_END_OFFSET              mpm_skb_end_offset()
#define MPM_SKB_DATA_SIZE               mpm_skb_data_size()

#define MPM_FKB_SIZE                    sizeof(struct fkbuff)
#define MPM_FKB_DATA_OFFSET             mpm_fkb_data_offset()
#define MPM_FKB_NEXT_OFFSET             mpm_fkb_next_offset()
#define MPM_FKB_USERS_OFFSET            mpm_fkb_users_offset()
#define MPM_FKB_USERS_SIZE              MPM_MEMBER_SIZEOF(struct fkbuff, users)

#define MPM_BCM_PKT_HEADROOM            mpm_bcm_pkt_headroom()
#define MPM_BCM_MAX_PKT_LEN             mpm_bcm_max_pkt_len()
#define MPM_BCM_SKB_TAILROOM            mpm_bcm_skb_tailroom()
#define MPM_BCM_SKB_SHAREDINFO          mpm_bcm_skb_sharedinfo()

#define MPM_DATA_FKB_OFFSET             mpm_bcm_pkt_fkb_offset()
#define MPM_DATA_HEAD_OFFSET            mpm_bcm_pkt_headroom_offset()
#define MPM_DATA_PDATA_OFFSET           mpm_bcm_pkt_pdata_offset()
#define MPM_DATA_TAIL_OFFSET            mpm_bcm_pkt_tailroom_offset()
#define MPM_DATA_END_OFFSET             mpm_data_shinfo_offset()
#define MPM_DATA_SHINFO_OFFSET          MPM_DATA_END_OFFSET
#define MPM_DATA_SHINFO_SIZE            MPM_BCM_SKB_SHAREDINFO
#define MPM_DATA_SHINFO_FRAGS_OFFSET    mpm_data_shinfo_frags_offset()
#define MPM_DATA_SHINFO_DATAREF_OFFSET  mpm_data_shinfo_dataref_offset()
#define MPM_DATA_SHINFO_DATAREF_SIZE    mpm_data_shinfo_dataref_size()

typedef struct {
    volatile void *host_unaligned_p; /* Unalligned host address */
    volatile void *host_p;           /* Aligned host address */
    dma_addr_t phys_unaligned_addr;  /* Unaligned physical address */
    dma_addr_t phys_addr;            /* Aligned physical address */
    int size;
} mpm_mem_t;

typedef struct {
    void __iomem *reg_virt_base;
    uintptr_t reg_phys_base;
    uintptr_t phys_base_addr;
    uintptr_t virt_base_addr;
    int total_mem_size; // Bytes
    int ebuf_size;      // Bytes
    int ebuf_total;     // Total number of EBUFs
    int ebuf_total_configured; // Configured total number of EBUFs
    int pool_size[MPM_NBR_OF_POOLS]; // EBUFs
    /* Fixed overhead for each packet used to pick the pool. */
    int fixed_overhead;
    int skb_pool_nbr;
    int data_pool_nbr;
#if defined(CC_MPM_RUNNER)
    int dqm_pool_nbr;
    int runner_xon_thld;
    int runner_xoff_thld;
#endif
} mpm_config_t;

int mpm_driver_coherent_mem_alloc(mpm_mem_t *mem_p, int size, const char *name);

void mpm_driver_coherent_mem_free(mpm_mem_t *mem_p);

int mpm_init(mpm_config_t *config_p);

void mpm_stats_dump(void);

void mpm_reg_dump(void);

int mpm_skb_size(void);

int mpm_skb_users_offset(void);

int mpm_skb_users_size(void);

int mpm_skb_next_offset(void);

int mpm_skb_prev_offset(void);

int mpm_skb_head_offset(void);

int mpm_skb_data_offset(void);

int mpm_skb_tail_offset(void);

int mpm_skb_end_offset(void);

int mpm_skb_data_size(void);

int mpm_bcm_pkt_fkb_offset(void);

int mpm_bcm_pkt_headroom_offset(void);

int mpm_bcm_pkt_headroom(void);

int mpm_bcm_pkt_pdata_offset(void);

int mpm_bcm_max_pkt_len(void);

int mpm_bcm_pkt_tailroom_offset(void);

int mpm_bcm_skb_tailroom(void);

int mpm_bcm_skb_sharedinfo(void);

int mpm_data_shinfo_frags_offset(void);

int mpm_data_shinfo_dataref_offset(void);

int mpm_data_shinfo_dataref_size(void);

int mpm_fkb_data_offset(void);

int mpm_fkb_next_offset(void);

int mpm_fkb_users_offset(void);

void mpm_lock_irqsave(unsigned long *flags_p);

void mpm_unlock_irqsave(unsigned long flags);

#define MPM_LOCK(flags) mpm_lock_irqsave(&flags)
#define MPM_UNLOCK(flags) mpm_unlock_irqsave(flags)

int mpm_get_stats_cor(void);
void mpm_set_stats_cor(int enable);

int mpm_ut_run(mpm_test_t test, void *virt_base, unsigned int mem_size);

#ifdef CONFIG_BCM_MPM_BIND_BPM
int mpm_bpm_hw_pool_init(void);

void mpm_bpm_hw_pool_exit(void);
#endif
#endif  /* __MPM_LOCAL_H_INCLUDED__ */
