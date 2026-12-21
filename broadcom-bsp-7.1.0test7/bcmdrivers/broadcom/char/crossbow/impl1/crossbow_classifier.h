/*
  <:copyright-BRCM:2023:proprietary:standard

  Copyright (c) 2023 Broadcom 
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
* File Name  : crossbow_classifier.h
*
* Description: This file contains the Crossbow Classifier definitions
*
*******************************************************************************
*/

#ifndef __CROSSBOW_CLASSIFIER_H__
#define __CROSSBOW_CLASSIFIER_H__

/**********************************************************************************
 *
 * Shared between the Crossbow Driver and the Crossbow FW
 *
 **********************************************************************************/

#define CC_CROSSBOW_CPPA_WAR

#define CROSSBOW_PATHSTAT_TABLE_SIZE    64

typedef struct {
    volatile uint32_t packets;
    volatile uint32_t bytes;
    volatile int32_t reset;
} crossbow_pathstat_t;

/**********************************************************************************
 *
 * Crossbow Driver
 *
 **********************************************************************************/

#if defined(__KERNEL__)

#include "crossbow_natc.h"

#if defined(CONFIG_BCM96776) || defined(CONFIG_BCM96775)
#define CROSSBOW_FLOW_LAN_PORTS_MAX    6
#define CROSSBOW_FLOW_WLAN_PORTS_MAX   3
#endif

#define CROSSBOW_FLOW_WLAN_SSID_MAX    16
#define CROSSBOW_FLOW_WLAN_QUEUES_MAX  2

#define CROSSBOW_FLOW_PORTS_MAX        (CROSSBOW_FLOW_LAN_PORTS_MAX +   \
                                        CROSSBOW_FLOW_WLAN_PORTS_MAX)

#if !defined(CONFIG_BLOG)
#define BLOG_MCAST_MASTER_CLIENT_ID         0
#define BLOG_MCAST_CLIENT_BITMAP_MAX_WORDS  CROSSBOW_FLOW_MCAST_BITMAP_SIZE_32
#endif

#define CROSSBOW_FLOW_IS_MCAST_MASTER(_tuple_p)                         \
    ( (CROSSBOW_RSB_FLOW_TYPE_MCAST == (_tuple_p)->header.flow_type) && \
      (BLOG_MCAST_MASTER_CLIENT_ID == (_tuple_p)->mcast.client_id) )

// FIXME
typedef union {
    struct {
        uint32_t table_index  : 19;
        uint32_t reserved     : 9;
        uint32_t flow_type    : 2;  // CROSSBOW_RSB_FLOW_TYPE_MAX
        uint32_t fhw_reserved : 2;
    };
    uint32_t u32;
} crossbow_flow_key_t;

typedef struct {
    crossbow_rsb_flow_tuple_t tuple;
    crossbow_natc_context_t context;
} crossbow_classifier_flow_t;

typedef struct {
    int found;
    int shown;
} crossbow_classifier_flow_dump_stats_t;

typedef struct {
    // Input
    crossbow_rsb_flow_type_t flow_type;
    int max;
    // Output
    crossbow_classifier_flow_dump_stats_t stats[CROSSBOW_RSB_FLOW_TYPE_MAX];
} crossbow_classifier_flow_dump_t;

const char *crossbow_ingress_phy_name(crossbow_rsb_flow_header_t *header_p);

extern const char *crossbow_egress_phy_name[];

#define CROSSBOW_CLASSIFIER_UCAST_L2_IP_TOS_UNKNOWN  0xFF

#define CROSSBOW_CLASSIFIER_ERROR_INVALID           -1  // Invalid argument
#define CROSSBOW_CLASSIFIER_ERROR_CMDLIST_INIT      -2  // Command List Table is Full
#define CROSSBOW_CLASSIFIER_ERROR_CMDLIST_FULL      -3  // Command List Table is Full
#define CROSSBOW_CLASSIFIER_ERROR_CMDLIST_INTERNAL  -4  // Command List Internal Error
#define CROSSBOW_CLASSIFIER_ERROR_FLOW_INIT         -5  // Flow Table is Full
#define CROSSBOW_CLASSIFIER_ERROR_FLOW_FULL         -6  // Flow Table is Full
#define CROSSBOW_CLASSIFIER_ERROR_FLOW_NOT_FOUND    -7  // Flow Table is Full
#define CROSSBOW_CLASSIFIER_ERROR_IPADDR_FULL       -8  // IP Address Table is Full
#define CROSSBOW_CLASSIFIER_ERROR_ETHERTYPE_FULL    -9  // Ethertype Table is Full

#define CROSSBOW_CLASSIFIER_ERROR_OVERFLOW(_ret)                \
    ( CROSSBOW_CLASSIFIER_ERROR_CMDLIST_FULL == (_ret) ||       \
      CROSSBOW_CLASSIFIER_ERROR_FLOW_FULL == (_ret) ||          \
      CROSSBOW_CLASSIFIER_ERROR_IPADDR_FULL == (_ret) ||        \
      CROSSBOW_CLASSIFIER_ERROR_ETHERTYPE_FULL )

int crossbow_classifier_flow_get(crossbow_flow_key_t flow_key,
                                 crossbow_classifier_flow_t *flow_p);

int crossbow_classifier_flow_create(crossbow_classifier_flow_t *flow_p,
                                    crossbow_rsb_flow_tuple_info_t *flow_info_p,
                                    uint32_t *cmdlist_p, int cmdlist_length,
                                    crossbow_flow_key_t *flow_key_p);

void crossbow_classifier_inner_flow_set(uint32_t flowid, uint32_t key, uint32_t *crc32_p);

int crossbow_classifier_flow_dpi_queue_set(crossbow_flow_key_t flow_key, unsigned int dpi_queue);

int crossbow_classifier_flow_bitmap_set(crossbow_flow_key_t flow_key, uint32_t *bitmap_p);

int crossbow_classifier_flow_fwd_trap_set(crossbow_flow_key_t flow_key, int fwd_trap);

int crossbow_classifier_flow_telemetry_set(crossbow_flow_key_t flow_key,
                                           uint32_t score_key,
                                           uint32_t dcp_bitmap);

/* Sets TFLOW_ID on an ENET-egress flow: its score_key if QSTAT is enabled,
 * else 0.  Non-zero makes TDMA write an FHQ record per packet.  The caller
 * guarantees a non-tunnel unicast context, since ucast.fwd is used. */
void crossbow_classifier_flow_telemetry_id_set(crossbow_natc_context_t *context_p);

int crossbow_classifier_flow_delete(crossbow_flow_key_t flow_key);

int crossbow_classifier_flow_delete_all(void);

int crossbow_classifier_flow_stats_get(crossbow_flow_key_t flow_key,
                                       crossbow_natc_stats_t *stats_p);

int crossbow_classifier_flow_stats_reset(crossbow_flow_key_t flow_key);

int crossbow_classifier_pathstat_get(unsigned int pathstat_index,
                                     uint32_t *packets_p, uint32_t *bytes_p);

void crossbow_classifier_flow_table_dump(crossbow_classifier_flow_dump_t *dump_p);

int __init crossbow_classifier_construct(void);

void __exit crossbow_classifier_destruct(void);

#endif /* __KERNEL__ */

#endif /* __CROSSBOW_CLASSIFIER_H__ */
