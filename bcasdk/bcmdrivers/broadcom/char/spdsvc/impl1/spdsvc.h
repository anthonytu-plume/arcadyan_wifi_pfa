/*
  <:copyright-BRCM:2015:proprietary:standard

     Copyright (c) 2015 Broadcom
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

#ifndef __SPDSVC_H_INCLUDED__
#define __SPDSVC_H_INCLUDED__

/*
*******************************************************************************
*
* File Name  : spdsvc.h
*
* Description: This file contains the Broadcom Speed Service global definitions.
*
*******************************************************************************
*/

#include "spdsvc_defs.h"
#include "spdsvc_gpl.h"

#define SPDSVC_TOTAL_CONNS         256  /* Limit per TR471 UDPST application */
#if defined(CONFIG_BCM_TR471_MFLOW)
#if defined(CONFIG_BCM_CROSSBOW_FULL_OFFLOAD)
/* Crossbow */
#define SPDSVC_MAX_CONN            8 /* Includes HW offload & SW offload connections. */
#define SPDSVC_TR471_MAX_HW_CONN   8
#else
/* Non-Crossbow such as Runner */
#define SPDSVC_MAX_CONN            8 /* Includes HW offload & SW offload connections. */
#define SPDSVC_TR471_MAX_HW_CONN   4
#endif
#else
#define SPDSVC_MAX_CONN            1
#define SPDSVC_TR471_MAX_HW_CONN   1
#endif

#define SPDSVC_CACHE_FLUSH_LEN(data,len)  cache_flush_len(data,len)

/* The following is defined based on how the respective applications control */
#define SPDSVC_DEF_STD_CONN        0
#define SPDSVC_DEF_TR471_CONN      0
#define SPDSVC_ONLY_CONN           1
#define SPDSVC_INVALID_CONN        -1

#define SPDSVC_ADD                 1
#define SPDSVC_DELETE              2

#define SPDSVC_RELEASE             0
#define SPDSVC_RELEASE_INVALIDATE  1

#define SPDSVC_TIMER_HZ                 2500
#define SPDSVC_TIMER_PERIOD_uSEC        (1000000 / SPDSVC_TIMER_HZ)

//#define CC_SPDSVC_DEBUG_ENABLE

#define isLogDebug bcmLog_logIsEnabled(BCM_LOG_ID_SPDSVC, BCM_LOG_LEVEL_DEBUG)
#define __logDebug(fmt, arg...)   BCM_LOG_DEBUG(BCM_LOG_ID_SPDSVC, fmt, ##arg)
#define __logInfo(fmt, arg...)    BCM_LOG_INFO(BCM_LOG_ID_SPDSVC, fmt, ##arg)
#define __logNotice(fmt, arg...)  BCM_LOG_NOTICE(BCM_LOG_ID_SPDSVC, fmt, ##arg)
#define __logError(fmt, arg...)   BCM_LOG_ERROR(BCM_LOG_ID_SPDSVC, fmt, ##arg)

#define __print(fmt, arg...) printk(fmt, ##arg)

#if defined(CC_SPDSVC_DEBUG_ENABLE)
#define __debug(fmt, arg...)                    \
    BCM_LOGCODE(                                \
        if(isLogDebug)                          \
            __print(fmt, ##arg); )

#define __debugAssert(cond)            BCM_ASSERT(cond)
#define SPDSVCLOG_DEBUG(fmt,arg...)   __logDebug(fmt, ##arg)
#define SPDSVCLOG_INFO(fmt,arg...)   __logInfo(fmt, ##arg)

#else
#define __debug(fmt, arg...)
#define __debugAssert(cond)
#define SPDSVCLOG_DEBUG(fmt,arg...)
#define SPDSVCLOG_INFO(fmt,arg...)
#endif

typedef struct {
    uint32_t total_burst_size;       /**< number of packets to send */
    uint32_t full_length_burst_size; /**< number of full length packets to send */
    uint32_t payload_length;         /**< UDP payload length w/o header */
    uint32_t addon_length;           /**< UDP payload length of runt packets w/o header */
    uint32_t packet_length;          /**< packet length */
    uint8_t  is_first_burst;         /**< indicates first burst */
    uint8_t  connindex;              /**< connection index */
    void     *packet_ptr;            /**< pointer to packet data starting at IP header */
    int      is_v6; 
} spdsvc_tr471_generator_t;

typedef struct {
    uint32_t kbps;           /**< Transmit Rate (Kbps) */
    uint32_t mbs;            /**< Maximum Burst Size (bytes)*/
    uint32_t copies;         /**< Stream Packet copies */
    uint32_t total_length;   /**< Total Stream Packet length */
    uint32_t test_time_ms;   /**< Total test time (ms) */
} spdsvc_generator_t;

typedef enum {
    SPDSVC_STATE_OFF = 0,
    SPDSVC_STATE_GENERATOR_SETUP,
    SPDSVC_STATE_GENERATOR_FCWAIT,
    SPDSVC_STATE_GENERATOR_RUNNING_SW,
    SPDSVC_STATE_GENERATOR_RUNNING_HW,
    SPDSVC_STATE_GENERATOR_DONE,
    SPDSVC_STATE_ANALYZER,
    SPDSVC_STATE_MAX,
} spdsvc_state_t;

typedef enum {
    SPDSVC_MATCH_FAIL = 0,      /* Packet tuple did not match */
    SPDSVC_MATCH_UNFRAG,        /* MATCH : Unfragmented packet */
    SPDSVC_MATCH_FRAG_FIRST,    /* MATCH : Fragmented packet + First frag */
    SPDSVC_MATCH_FRAG_NON_FIRST,/* MATCH : Fragmented packet + M/L Frag */
    SPDSVC_MATCH_MAX,
} spdsvc_tuple_match_status_t;

typedef struct {
    spdsvc_ip_family_t family;
    union {
        spdsvc_ipv4_addr_t ipv4;
        spdsvc_ipv6_addr_t ipv6;
    } source_ip_addr;
    union {
        spdsvc_ipv4_addr_t ipv4;
        spdsvc_ipv6_addr_t ipv6;
    } dest_ip_addr;
    union {
        struct {
            uint16_t udp_source_port;  /* UDP src port */
            uint16_t udp_dest_port;  /* UDP dst port */
        };
        uint32_t ports;
    };
} spdsvc_tuple_t;

/* Flow type for buffer recycle: zero_tail only when SPU US (software path) */
#define SPDSVC_CONN_FLOW_TYPE_OTHER   0
#define SPDSVC_CONN_FLOW_TYPE_SPU_US  1

typedef struct {
    spdsvc_tuple_t rx_tuple;
    spdsvc_tuple_t tx_tuple;
    volatile spdsvc_state_t state;
    uint32_t overhead;
    int      frag_id;
    spdsvc_config_tr471_t tr471;
    spdsvc_egress_type_t egress_type;
    spdsvc_transmit_helper_t transmit_helper;
    uint32_t tag;
    uint16_t  is_cpu_engine;
    uint16_t  rx_max_pktlen;
    int16_t   u_connindex;
    uint8_t   is_wait_and_disable_active;
    uint8_t   tr471_generator_is_supported;
    uint8_t   flow_type;  /* SPDSVC_CONN_FLOW_TYPE_SPU_US or SPDSVC_CONN_FLOW_TYPE_OTHER, from blog flowevent tx_phy_spu_us */
} spdsvc_conn_t;

typedef struct {
   signed char l_connindex;
} spdsvc_u_l_map_t;

#if 1
//#define SPDSVC_POOL_LOCK()   spin_lock(&spdsvc_g.buff_pool_lock)
//#define SPDSVC_POOL_UNLOCK() spin_unlock(&spdsvc_g.buff_pool_lock)
#define SPDSVC_POOL_LOCK(flags)   spin_lock_irqsave(&spdsvc_g.buff_pool_lock, flags)
#define SPDSVC_POOL_UNLOCK(flags) spin_unlock_irqrestore(&spdsvc_g.buff_pool_lock, flags)
#else
#define SPDSVC_POOL_LOCK()   
#define SPDSVC_POOL_UNLOCK() 
#endif

#define SPDSVC_BUF_POOL_MAX     (1024)

typedef struct {
    int  free_idx;
    void *free_bufs[SPDSVC_BUF_POOL_MAX];
}spdsvc_buff_pool_t;

typedef struct {
    int                 spdsvc_license_verified;
    spdsvc_direction_t  dir;
    spdsvc_mode_t       mode;
    BlogEthAddr_t       host_mac;
    spinlock_t          buff_pool_lock;
    int                 active_conns;
    int                 active_prev_conns;
    int                 active_us_connidx;
    spdsvc_conn_t       connctx[SPDSVC_MAX_CONN];
    spdsvc_u_l_map_t    u_l_map[SPDSVC_TOTAL_CONNS];
    spdsvc_buff_pool_t  buff_pool;
} spdsvc_t;

extern spdsvc_t spdsvc_g;

int spdsvc_timer_start(unsigned long period);
void spdsvc_timer_stop(void);

int spdsvc_dev_xmit(pNBuff_t pNBuff, void *dev_p);
char *spdsvc_dev_name(void *dev_p);
void spdsvc_dev_hold(void *dev_p);
void spdsvc_dev_put(void *dev_p);
int spdsvc_devops_validchk(void *dev_p);
int spdsvc_complete_packet(pNBuff_t pNBuff);
void spdsvc_remove_brcm_tag(pNBuff_t pNBuff, uint32_t brcm_tag_length);
pNBuff_t spdsvc_nbuff_clone(pNBuff_t pNBuff);
void *spdsvc_nbuff_get_context(pNBuff_t pNBuff, uint8_t **data_p, uint32_t *len_p);
void spdsvc_nbuff_free(pNBuff_t pNBuff);
FkBuff_t *spdsvc_buff_alloc(int context);
void spdsvc_buff_release(pNBuff_t pNBuff, unsigned long context, uint32_t flags);
void spdsvc_buff_pool_recycle(pNBuff_t pNBuff, unsigned long context, uint32_t flags);

int spdsvc_parser(int connindex, pNBuff_t pNBuff, void *dev_p, uint32_t header_type,
                  spdsvc_tuple_t *tuple_p, uint32_t phy_overhead, int is_transmit);
int spdsvc_store_tuple(spdsvc_socket_t *socket_p, spdsvc_tuple_t *tuple_p);
int spdsvc_match_ip_udp_tuple(spdsvc_tuple_t *tuple_p, void *ip_payload_p, int is_v6, int *frag_id);

int spdsvc_hw_tr471_generator_enable(void *param_p);
int spdsvc_hw_tr471_generator_disable(int connindex);
int spdsvc_hw_tr471_analyzer_enable(spdsvc_tuple_t *tuple_p, int connindex);
int spdsvc_hw_tr471_analyzer_disable(int connindex);
int spdsvc_hw_tr471_is_hw_support(int connindex);
int spdsvc_hw_tr471_is_hw_cso_support(void);
int spdsvc_hw_tr471_is_tx_in_progress(int connindex);
void spdsvc_hw_tr471_tx_complete_cb(int connindex);

int spdsvc_hw_analyzer_enable(spdsvc_socket_t *socket_p);
int spdsvc_hw_analyzer_disable(void);
int spdsvc_hw_generator_enable(spdsvc_generator_t *generator_p);
int spdsvc_hw_generator_disable(void);
int spdsvc_hw_get_result(spdsvc_result_t *result_p);
int __init spdsvc_hw_construct(void);
void __exit spdsvc_hw_destruct(void);

int spdsvc_cpu_analyzer_enable(int connindex, spdsvc_socket_t *socket_p);
int spdsvc_cpu_analyzer_disable(int connindex);
int spdsvc_cpu_generator_enable(int connindex, spdsvc_generator_t *generator_p, pNBuff_t pNBuff, void *dev_p);
int spdsvc_cpu_generator_disable(int connindex);
int spdsvc_cpu_get_result(int connindex, spdsvc_result_t *result_p);
void spdsvc_cpu_thread(void *thread_param_p);
int __init spdsvc_cpu_construct(void **thread_param_pp);

int spdsvc_tr471_construct(void);
void spdsvc_tr471_destruct(void);

/* Public API functions */
char* spdsvc_get_state(int connindex);
char* spdsvc_get_mode(void);
int spdsvc_get_active_prev_conns(void);
int spdsvc_get_active_conns(void);

#if defined(TR471_TIME_DATA_DEBUG)
static inline uint64_t spdsvc_get_time_nsec(void)
{
    struct timespec64 cur_time;

    ktime_get_real_ts64(&cur_time);

    return cur_time.tv_sec * 1000000000UL + cur_time.tv_nsec;
}
#define spdsvc_record_time(var) var = spdsvc_get_time_nsec()
#else
#define spdsvc_record_time(var)
#endif

#define SPDSVC_TR471_DEF_L3_PACKET_LEN   0 /* For init purposes. Always overridden after flow learning */
#endif  /* __SPDSVC_H_INCLUDED__ */
