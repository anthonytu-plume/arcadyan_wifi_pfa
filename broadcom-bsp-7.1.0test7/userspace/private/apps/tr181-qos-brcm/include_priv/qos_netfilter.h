/***********************************************************************
 *
 *
<:copyright-BRCM:2026:proprietary:standard

   Copyright (c) 2026 Broadcom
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
 *
 ************************************************************************/

#ifndef __QOS_NETFILTER_H__
#define __QOS_NETFILTER_H__

#include <stdbool.h>
#include <stdint.h>
#include "qos_utils.h"

/*
 * Sentinel values for classification criteria and result fields.
 * -1 means "criterion unused" or "no change" for result fields.
 */
#define QOS_CRITERION_UNUSED  (-1)
#define QOS_RESULT_NO_CHANGE  (-1)
#define QOS_RESULT_AUTO_MARK  (-2)

/*
 * SKB_PRIO_OFFSET: linux skb priority 0~7 used for scheduling;
 * use priority 8~15 for classification marking.
 */
#define SKB_PRIO_OFFSET       8

/*
 * SKBMARK bit-field macros for userspace.
 * Replicated from bcm_skb_defines.h for queue marking.
 */
#ifndef SKBMARK_Q_POS
#define SKBMARK_Q_POS         0
#define SKBMARK_Q_BITS        5
#endif
#ifndef SKBMARK_FLOW_ID_POS
#define SKBMARK_FLOW_ID_POS   11
#define SKBMARK_FLOW_ID_BITS  8
#endif
#ifndef SKBMARK_IFFWAN_MARK_POS
#define SKBMARK_IFFWAN_MARK_POS  27
#define SKBMARK_IFFWAN_MARK_BITS 1
#endif

#ifndef BCM_MASK
#define BCM_MASK(pos, bits) (((1U << (bits)) - 1U) << (pos))
#endif
#ifndef BCM_SET
#define BCM_SET(mark, val, pos, mask) \
    (((mark) & ~(mask)) | (((unsigned int)(val)) << (pos)))
#endif

#ifndef SKBMARK_FLOW_ID_M
#define SKBMARK_FLOW_ID_M    BCM_MASK(SKBMARK_FLOW_ID_POS, SKBMARK_FLOW_ID_BITS)
#endif
#ifndef SKBMARK_Q_M
#define SKBMARK_Q_M          BCM_MASK(SKBMARK_Q_POS, SKBMARK_Q_BITS)
#endif
#ifndef SKBMARK_IFFWAN_MARK_M
#define SKBMARK_IFFWAN_MARK_M BCM_MASK(SKBMARK_IFFWAN_MARK_POS, SKBMARK_IFFWAN_MARK_BITS)
#endif

#ifndef MAKE_FLOW_ID
#define MAKE_FLOW_ID(key)    BCM_SET(0, (key), SKBMARK_FLOW_ID_POS, SKBMARK_FLOW_ID_M)
#endif
#ifndef MAKE_QUEUE_MARK
#define MAKE_QUEUE_MARK(prio, key) \
    BCM_SET(BCM_SET(0, (prio), SKBMARK_Q_POS, SKBMARK_Q_M), \
            (key), SKBMARK_FLOW_ID_POS, SKBMARK_FLOW_ID_M)
#endif

/*
 * Ingress interface classification:
 * Either one of the string tokens below, or a specific interface fullpath.
 */
#define QOS_INTF_LOCAL        "Local"
#define QOS_INTF_LAN          "LAN"
#define QOS_INTF_WAN          "WAN"

typedef enum {
    NF_BACKEND_AUTO,
    NF_BACKEND_NFTABLES,
    NF_BACKEND_EBTABLES,
    NF_BACKEND_IPTABLES
} qos_nf_backend_t;

/*
 * QoS classification info structure.
 * Holds all fields needed for netfilter rule generation.
 */
typedef struct {
    /* Identity */
    bool     enable;
    char     name[64];
    uint32_t key;
    uint32_t order;
    uint32_t instance;

    /* Ingress / Egress */
    char     ingress_intf[256];
    char     egress_intf[32];
    bool     ingress_is_specific_wan;
    bool     ingress_is_specific_lan;

    /* EtherType */
    int32_t  ether_type;
    bool     ether_type_exclude;

    /* IP addresses */
    char     source_ip[64];
    char     source_mask[64];
    bool     source_ip_exclude;
    char     dest_ip[64];
    char     dest_mask[64];
    bool     dest_ip_exclude;

    /* Protocol */
    int32_t  protocol;
    bool     protocol_exclude;

    /* ICMPv6 */
    int32_t  icmpv6_type;
    int32_t  icmpv6_code;
    bool     icmpv6_type_code_exclude;

    /* Ports */
    int32_t  source_port;
    int32_t  source_port_end;
    bool     source_port_exclude;
    int32_t  dest_port;
    int32_t  dest_port_end;
    bool     dest_port_exclude;

    /* MAC addresses */
    char     source_mac[20];
    char     source_mac_mask[20];
    bool     source_mac_exclude;
    char     dest_mac[20];
    char     dest_mac_mask[20];
    bool     dest_mac_exclude;

    /* DSCP */
    int32_t  dscp_check;
    bool     dscp_check_exclude;
    int32_t  dscp_mark;

    /* Ethernet priority / VLAN */
    int32_t  eth_priority_check;
    bool     eth_priority_check_exclude;
    int32_t  eth_priority_mark;
    int32_t  vlan_id_tag;

    /* Queue / Policer binding */
    uint32_t queue_id;
    int32_t  egress_queue_instance;
    int32_t  policer_id;
    int32_t  class_rate;

    /* Resolved queue priority (filled by caller from Queue object) */
    uint32_t queue_priority;
    bool     egress_is_wlan;
} qos_class_info_t;

#ifndef MAX_QOS_LEVELS
#define MAX_QOS_LEVELS          8
#endif

#ifndef ETH_QOS_LEVELS
#define ETH_QOS_LEVELS          MAX_QOS_LEVELS
#endif

#ifndef XTM_QOS_LEVELS
#define XTM_QOS_LEVELS          MAX_QOS_LEVELS
#endif

int qos_nf_class_config(qos_cmd_t cmd, const qos_class_info_t *info);
void qos_nf_default_policies(void);
void qos_nf_default_dscp_mark(qos_cmd_t cmd, int32_t dscp_mark);
int qos_nf_vlan_tag(qos_cmd_t cmd, const qos_class_info_t *info,
                     const char *l2_intf_name);
int qos_nf_rate_limit(qos_cmd_t cmd, const char *queue_intf,
                       uint32_t cls_key, int32_t class_rate_kbps);
int qos_nf_sw_policer(qos_cmd_t cmd, const char *queue_intf,
                       uint32_t cls_key, const char *meter_type,
                       uint32_t committed_rate, uint32_t committed_burst,
                       uint32_t excess_burst, uint32_t peak_rate,
                       uint32_t peak_burst,
                       const char *conforming_action,
                       const char *partial_conforming_action,
                       const char *non_conforming_action);

#endif /* __QOS_NETFILTER_H__ */
