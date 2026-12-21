#ifndef __PKT_RUNNER_PROTO_H_INCLUDED__
#define __PKT_RUNNER_PROTO_H_INCLUDED__

/*
  <:copyright-BRCM:2013:proprietary:standard

  Copyright (c) 2013 Broadcom 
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


#include "pktrunner_common.h"

#if defined(RDP_UFC)
#define PKTRUNNER_BRCM_TAG_MODE  CMDLIST_BRCM_TAG_NONE
#else
#define PKTRUNNER_BRCM_TAG_MODE  CMDLIST_BRCM_TAG_RX_TX
#endif

#define RX_GRE_KEY_ENABLED(blog_p)   (RX_GRE(blog_p) && (blog_p->grerx.gre_flags.u16 & BLOG_GRE_FLAGS_KEY_ENABLE))
#define GRE_TERMINATION(blog_p)      (RX_GRE(blog_p) && !((blog_p->rx.info.bmap.PLD_L2 == 1) && RX_GRE(blog_p) && TX_GRE(blog_p)))

#define FLOW_LKUP_PROTO(blog_p)      (blog_p->is_tunnel ? blog_p->tunnel.match.protocol : blog_p->key.protocol)



/*******************************************************************************
 *
 * Debugging
 *
 *******************************************************************************/

#if !defined(__debug)
#define __debug(fmt, arg...)                    \
    BCM_LOGCODE(                                \
        if(isLogDebug)                          \
            bcm_print(fmt, ##arg); )
#endif

#define __dumpCmdList(_cmdList)                                         \
    BCM_LOGCODE(                                                        \
        if(isLogDebug)                                                  \
            cmdlist_dump((_cmdList), RDPA_CMD_LIST_UCAST_LIST_SIZE_32); )

#define __dumpPartialCmdList()                  \
    BCM_LOGCODE(                                \
        if(isLogDebug)                          \
        {                                       \
            cmdlist_dump_partial();             \
            bcm_print("\n");                    \
        } )

#define __dumpBlog(_blog_p)                     \
    BCM_LOGCODE(                                \
        if(isLogDebug)                          \
        {                                       \
            blog_dump((_blog_p));               \
            bcm_print("\n");                    \
        } )

/*******************************************************************************
 *
 * Functions
 *
 *******************************************************************************/

#ifndef BRCM_TAG_TYPE2_LEN
#define BRCM_TAG_TYPE2_LEN  4
#endif

#ifndef CONFIG_BCM_RUNNER_MAX_FLOWS
#define PKTRUNNER_MAX_L2L3_FLOWS    (16384)
#else
#define PKTRUNNER_MAX_L2L3_FLOWS    (CONFIG_BCM_RUNNER_MAX_FLOWS) 
#endif

#ifdef XRDP
#define PKTRUNNER_MAX_MCAST_FLOWS   1024
#else
#define PKTRUNNER_MAX_MCAST_FLOWS   128
#endif

typedef struct {
    struct {
        rdpa_traffic_dir dir;                   /**< Traffic direction */
        bdmf_object_handle port_ingress_obj;    /**< Ingress interface */
        uint16_t wan_flow;                      /**< WAN Flow, used f ingress port is wan (e.g. gem_flow), ignored otherwise \XRDP_LIMITED */
    } key;
    rdpa_ip_flow_result_t result;
} flowParams_t;


rdpa_mcast_flow_t *__mcastFlowMalloc(void);
void __mcastFlowFree(rdpa_mcast_flow_t *mcastFlow_p);
int __ucastSetFwdAndFilters(Blog_t *blog_p, rdpa_ip_flow_info_t *ip_flow_p);
int __l2ucastSetFwdAndFilters(Blog_t *blog_p, rdpa_l2_flow_info_t *l2_flow_p);
void __set_dpiqos_flow_results(uint8_t *service_queue_id, uint8_t *is_service_queue, uint32_t *queue_id, Blog_t *blog_p);
int get_dpiqos_flow_results(void *_dpi);
void __set_wlan_qos_flow_results(rdpa_ip_flow_result_t *result, Blog_t *blog_p);
int ucastSetResult(Blog_t *blog_p, flowParams_t *flow_params_p, rdpa_ip_flow_result_t *result_p);
int L2L3ParseBlogFlowParams(Blog_t *blog_p, flowParams_t *params_p);

void __pktRunnerIncErr(uint32_t accel, uint32_t flowType);
extern int __pktRunnerClearRstStats(uint32_t pktRunner_Key);

int __init runnerProto_construct(void);
void __exit runnerProto_destruct(void);

int fhwPktRunnerActivate(Blog_t *blog_p, uint32_t *flow_index_p, uint32_t key_in);
#if defined(CONFIG_BCM_FHW)
int fhwPktRunnerDeactivate(uint32_t pktRunner_Key, uint32_t *pktsCnt_p,
                                  uint64_t *octetsCnt_p, struct blog_t *blog_p);
int fhwPktRunnerUpdate(BlogUpdate_t update, uint32_t pktRunner_Key, Blog_t *blog_p);
int fhwPktRunnerRefresh(uint32_t pktRunner_Key, uint32_t *pktsCnt_p, uint64_t *octetsCnt_p);
int fhwPktRunnerRefreshLagStat(uint32_t hashIdx, uint64_t *txBytes_p);
int fhwPktRunnerRefreshPathStat(uint8_t pathIdx, uint32_t *pktsCnt_p, uint64_t *octetsCnt_p);
#endif

#if defined(CONFIG_BCM_FHW) || defined(RDP_SIM)
int fhwPktRunner_get_prepend(Blog_t *blog_p, BCM_HwAccelPrepend_t *prepend_p);
#endif

#define TUNNEL_FLOW_CONTEXT_SIZE         40
#define TUNNEL_OUTER_FLOW_CMDLIST_SIZE   32
#define TUNNEL_OUTER_FLOW_CMDDATA_SIZE   32
#endif  /* defined(__PKT_RUNNER_PROTO_H_INCLUDED__) */
