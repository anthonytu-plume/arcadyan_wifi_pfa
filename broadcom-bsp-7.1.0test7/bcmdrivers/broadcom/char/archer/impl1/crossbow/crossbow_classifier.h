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

#define SYSPORT_FLOW_TABLE_SIZE       CROSSBOW_FLOW_TABLE_SIZE
#define SYSPORT_FLOW_MAX              CROSSBOW_FLOW_MAX

#if defined(CONFIG_BCM96765)
#define SYSPORT_FLOW_LAN_PORTS_MAX    5
#define SYSPORT_FLOW_WLAN_PORTS_MAX   3
#endif

#if defined(CONFIG_BCM96766)
#define SYSPORT_FLOW_LAN_PORTS_MAX    6
#define SYSPORT_FLOW_WLAN_PORTS_MAX   3
#endif

#define SYSPORT_FLOW_WLAN_SSID_MAX    16
#define SYSPORT_FLOW_WLAN_QUEUES_MAX  2

#define SYSPORT_FLOW_PORTS_MAX        (SYSPORT_FLOW_LAN_PORTS_MAX + SYSPORT_FLOW_WLAN_PORTS_MAX)

#define SYSPORT_FLOW_MCAST_BITMAP_SIZE     CROSSBOW_FLOW_MCAST_BITMAP_SIZE
#define SYSPORT_FLOW_MCAST_BITMAP_SIZE_32  CROSSBOW_FLOW_MCAST_BITMAP_SIZE_32
#define SYSPORT_FLOW_MCAST_CLIENTS_MAX     CROSSBOW_FLOW_MCAST_CLIENTS_MAX

#if !defined(CONFIG_BLOG)
#define BLOG_MCAST_MASTER_CLIENT_ID         0
#define BLOG_MCAST_CLIENT_BITMAP_MAX_WORDS  SYSPORT_FLOW_MCAST_BITMAP_SIZE_32
#endif

#define SYSPORT_FLOW_IS_MCAST_MASTER(_flow_p)                           \
    ( (SYSPORT_RSB_FLOW_TYPE_MCAST == (_flow_p)->tuple.header.flow_type) && \
      (BLOG_MCAST_MASTER_CLIENT_ID == (_flow_p)->tuple.mcast.client_id) )

// FIXME
#define SYSPORT_CMDLIST_INDEX_INVALID    0xFFFF

#define SYSPORT_CLASSIFIER_PATHSTAT_MAX  CROSSBOW_PATHSTAT_TABLE_SIZE

#define sysport_classifier_pathstat_t    crossbow_pathstat_t

typedef union {
    struct {
        uint8_t logical_port;
        uint8_t lookup_port; // Not used in CONFIG_BCM_CROSSBOW
        uint8_t rsb_port;
        uint8_t remap;
    };
    uint32_t u32;
} sysport_classifier_ingress_t;

// The System Port SPE requires command lists to be stored back to back in DDR
typedef struct {
    uint32_t cmdlist[CMDLIST_CMD_LIST_SIZE_MAX_32];
} sysport_cmdlist_table_t;

#define CROSSBOW_FLOW_IS_MCAST_MASTER(_tuple_p)                         \
    ( (SYSPORT_RSB_FLOW_TYPE_MCAST == (_tuple_p)->header.flow_type) &&  \
      (BLOG_MCAST_MASTER_CLIENT_ID == (_tuple_p)->mcast.client_id) )

// FIXME
typedef union {
    struct {
        uint32_t table_index  : 19;
        uint32_t reserved     : 9;
        uint32_t flow_type    : 2;  // SYSPORT_RSB_FLOW_TYPE_MAX
        uint32_t fhw_reserved : 2;
    };
    uint32_t u32;
} crossbow_flow_key_t;

typedef struct {
    uint8_t crypto_id;
    union {
        struct {
            uint8_t  is_enc        : 1;
            uint8_t  esp_o_udp     : 1;
            uint8_t  pkt_mod       : 1;
            uint8_t  reserved      : 5;
        };
        uint8_t u8;
    };
    union {
        uint32_t esp_spi;
        uint32_t tos_word;
        int32_t  blog_chan_id;
    };
} crossbow_cspu_flow_context_t;

typedef struct {
    sysport_rsb_flow_tuple_t tuple;
    crossbow_natc_context_t context;
#if defined(CC_CROSSBOW_CSPU)
    crossbow_cspu_flow_context_t cspu;    
#endif
} crossbow_classifier_flow_t;

typedef struct {
    int found;
    int shown;
} sysport_classifier_flow_dump_stats_t;

typedef struct {
    // Input
    sysport_rsb_flow_type_t flow_type;
    int max;
    // Output
    sysport_classifier_flow_dump_stats_t stats[SYSPORT_RSB_FLOW_TYPE_MAX];
} sysport_classifier_flow_dump_t;

const char *crossbow_ingress_phy_name(sysport_rsb_flow_header_t *header_p);

extern const char *crossbow_egress_phy_name[];

#define SYSPORT_CLASSIFIER_UCAST_L2_IP_TOS_UNKNOWN  0xFF

// RSB Overwrite is not supported in Crossbow
typedef int sysport_classifier_rsb_overwrite_t;

#define sysport_classifier_rsb_overwrite_init(_rsb_overwrite_p)

#define sysport_flow_key_t crossbow_flow_key_t

#define sysport_classifier_flow_stats_t crossbow_natc_stats_t

#define sysport_classifier_flow_port_t crossbow_wq_fwd_t

#define sysport_classifier_wlan_t crossbow_wq_fwd_wlan_t

#define sysport_classifier_flow_context_t crossbow_natc_context_t

#define sysport_classifier_flow_t crossbow_classifier_flow_t

#define SYSPORT_CLASSIFIER_ERROR_INVALID           -1  // Invalid argument
#define SYSPORT_CLASSIFIER_ERROR_CMDLIST_INIT      -2  // Command List Table is Full
#define SYSPORT_CLASSIFIER_ERROR_CMDLIST_FULL      -3  // Command List Table is Full
#define SYSPORT_CLASSIFIER_ERROR_CMDLIST_INTERNAL  -4  // Command List Internal Error
#define SYSPORT_CLASSIFIER_ERROR_FLOW_INIT         -5  // Flow Table is Full
#define SYSPORT_CLASSIFIER_ERROR_FLOW_FULL         -6  // Flow Table is Full
#define SYSPORT_CLASSIFIER_ERROR_FLOW_NOT_FOUND    -7  // Flow Table is Full
#define SYSPORT_CLASSIFIER_ERROR_IPADDR_FULL       -8  // IP Address Table is Full
#define SYSPORT_CLASSIFIER_ERROR_ETHERTYPE_FULL    -9  // Ethertype Table is Full

#define SYSPORT_CLASSIFIER_ERROR_OVERFLOW(_ret)                    \
    ( SYSPORT_CLASSIFIER_ERROR_CMDLIST_FULL == (_ret) ||           \
      SYSPORT_CLASSIFIER_ERROR_FLOW_FULL == (_ret) ||              \
      SYSPORT_CLASSIFIER_ERROR_IPADDR_FULL == (_ret) ||            \
      SYSPORT_CLASSIFIER_ERROR_ETHERTYPE_FULL )

int crossbow_classifier_flow_get(crossbow_flow_key_t flow_key,
                                 crossbow_classifier_flow_t *flow_p);

#define sysport_classifier_flow_get crossbow_classifier_flow_get

int crossbow_classifier_flow_create(crossbow_classifier_flow_t *flow_p,
                                    sysport_rsb_flow_tuple_info_t *flow_info_p,
                                    uint32_t *cmdlist_p, int cmdlist_length,
                                    crossbow_flow_key_t *flow_key_p,
                                    sysport_classifier_rsb_overwrite_t *rsb_overwrite_p);

#define sysport_classifier_flow_create crossbow_classifier_flow_create

void crossbow_classifier_inner_flow_set(uint32_t flowid, uint32_t key, uint32_t *crc32_p);

#define sysport_classifier_inner_flow_set crossbow_classifier_inner_flow_set

int crossbow_classifier_flow_dpi_queue_set(crossbow_flow_key_t flow_key, unsigned int dpi_queue);

#define sysport_classifier_flow_dpi_queue_set crossbow_classifier_flow_dpi_queue_set

int crossbow_classifier_flow_bitmap_set(crossbow_flow_key_t flow_key, uint32_t *bitmap_p);

#define sysport_classifier_flow_bitmap_set crossbow_classifier_flow_bitmap_set

int crossbow_classifier_flow_fwd_trap_set(crossbow_flow_key_t flow_key, int fwd_trap);

#define sysport_classifier_flow_fwd_trap_set crossbow_classifier_flow_fwd_trap_set

int crossbow_classifier_flow_telemetry_set(crossbow_flow_key_t flow_key,
                                           uint32_t score_key,
                                           uint32_t dcp_bitmap);

#define sysport_classifier_flow_telemetry_set crossbow_classifier_flow_telemetry_set

int crossbow_classifier_flow_delete(crossbow_flow_key_t flow_key);

#define sysport_classifier_flow_delete crossbow_classifier_flow_delete

int crossbow_classifier_flow_delete_all(void);

#define sysport_classifier_flow_delete_all crossbow_classifier_flow_delete_all

int crossbow_classifier_flow_stats_get(crossbow_flow_key_t flow_key,
                                       crossbow_natc_stats_t *stats_p);

#define sysport_classifier_flow_stats_get crossbow_classifier_flow_stats_get

int crossbow_classifier_flow_stats_reset(crossbow_flow_key_t flow_key);

#define sysport_classifier_flow_stats_reset crossbow_classifier_flow_stats_reset

int crossbow_classifier_pathstat_get(unsigned int pathstat_index,
                                     uint32_t *packets_p, uint32_t *bytes_p);

#define sysport_classifier_pathstat_get crossbow_classifier_pathstat_get

void crossbow_classifier_flow_table_dump(sysport_classifier_flow_dump_t *dump_p);

#define sysport_classifier_flow_table_dump crossbow_classifier_flow_table_dump

int __init crossbow_classifier_construct(void);

#define sysport_classifier_construct crossbow_classifier_construct

void __exit crossbow_classifier_destruct(void);

#define sysport_classifier_destruct crossbow_classifier_destruct

#endif /* __KERNEL__ */

#endif /* __CROSSBOW_CLASSIFIER_H__ */
