/*
* <:copyright-BRCM:2014:proprietary:standard
* 
*    Copyright (c) 2014 Broadcom 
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


#ifdef RDP_SIM /* Don't include this file if not RDP_SIM */
#ifndef _RDPA_BLOG_H_
#define _RDPA_BLOG_H_

#include "pktrunner_blog.h"
#define BLOG_RX_UNKNOWN_UCAST(b)    (!b->rx.multicast && b->rx.unknown_ucast)
#define BLOG_IS_MASTER(b)           ((BLOG_RX_UNKNOWN_UCAST(b) || b->rx.multicast) && b->client_id == BLOG_MCAST_MASTER_CLIENT_ID)
extern int blog_copy_group_client_bitmap(blog_group_type_t group_type, uint16_t bitmap_idx, uint32_t *dst_p, uint32_t dst_size_words);

typedef struct {
    uint8_t         channel;        /* e.g. port number, txchannel, ... */
    uint8_t         phy_hdr_len;
    uint8_t         phy_hdr_type;
    bdmf_boolean    GRE_ETH;        /* Ethernet over GRE */
    bdmf_boolean    BCM_XPHY;       /* e.g. BCM_XTM */
    bdmf_boolean    BCM_SWC;
    bdmf_boolean    ETH_802x;
    bdmf_boolean    VLAN_8021Q;    
    bdmf_boolean    PPPoE_2516;
    bdmf_boolean    PPP_1661;
    bdmf_boolean    PLD_IPv4;
    bdmf_boolean    PLD_IPv6;
    bdmf_boolean    PPTP;
    bdmf_boolean    L2TP;
    bdmf_boolean    GRE;
    bdmf_boolean    ESP; 
    bdmf_boolean    DEL_IPv4;
    bdmf_boolean    DEL_IPv6;
    bdmf_boolean    DEL_L2;
    bdmf_boolean    PLD_L2;
    bdmf_boolean    VXLAN;
    bdmf_boolean    HDR0_IPv4;
    bdmf_boolean    HDR0_IPv6;
    bdmf_boolean    HDR0_L2;
    bdmf_boolean    GREoESP_type;
    bdmf_boolean    GREoESP;
    bdmf_boolean    NPT6;
    bdmf_boolean    PASS_THRU;
    bdmf_boolean    DEL_DST_OPTS;
    bdmf_boolean    PLD_DST_OPTS;
    bdmf_boolean    LLC_SNAP;
}  rdpa_blog_info_t;
 
 
/** Blog Tuple\n
 * Rx or Tx Tuple type \n
 * \n
 */
typedef struct {
    bdmf_ip_t       src_ip;    /* Source IP address, in GRE mode should be 0 */
    bdmf_ip_t       dst_ip;    /* Destination IP address, in GRE mode should be call ID*/
    uint16_t        src_port;  /* Source port */
    uint16_t        dst_port;  /* Destination port */
    uint8_t         ttl;       /* IP header ttl/hop count*/
    uint8_t         prot;      /* IP header Protocol */
} rdpa_blog_ip_tuple_shared_t;


typedef struct {
    rdpa_blog_ip_tuple_shared_t header;
    uint8_t                     tos;       /* IP header tos */
    uint16_t                    check;     /* checksum */
} rdpa_blog_ipv4_tuple_t;


typedef struct {
    rdpa_blog_ip_tuple_shared_t header;
    uint8_t                     prot;      /* Protocol / next header */
    uint32_t                    word0;
    uint16_t                    length; 
    uint8_t                     tx_hop_limit;
    uint8_t                     exthdrs;        /* Bit field of IPv6 extension headers */
    uint8_t                     rx_tos;
    bdmf_boolean                fragflag;       /* 6in4 Upstream IPv4 fragmentation flag */
    bdmf_boolean                tunnel;         /* Indication of IPv6 tunnel */
    uint16_t                    ipid;           /* 6in4 Upstream IPv4 identification */
    bdmf_ip_t                   addr_npt6;
    uint32_t                    esp_spi;
} rdpa_blog_ipv6_tuple_t;


typedef struct {
    rdpa_blog_ipv4_tuple_t  tuple;                     /* L3+L4 IP Tuple log */
    rdpa_blog_info_t        info;
    bdmf_boolean            unknown_ucast;             /* l2 flooding */
    bdmf_boolean            multicast;                 /* multicast flag */
    bdmf_boolean            fkbInSkb;                  /* FKB in SKB */
    uint8_t                 count;                     /* # of L2 encapsulations */
    uint8_t                 length;                    /* L2 header total length */
    uint32_t                encap[BLOG_ENCAP_MAX];     /* All L2 header types */
    uint8_t                 l2hdr[BLOG_HDRSZ_MAX];     /* Data of all L2 headers */
} rdpa_blog_header_t;

typedef struct {
    uint16_t     dosAttack;
    bdmf_boolean dscp2pbit;
    bdmf_boolean dscp2q;
    bdmf_boolean outVtagCk;
    bdmf_boolean spGre;
    bdmf_boolean ipFragOk;
    bdmf_boolean ignoreIpDf;
    bdmf_boolean insertIpid;
} rdpa_blog_feature_set_t;

typedef union {
    uint16_t    u16;
    struct {
            uint16_t csumIe : 1;
            uint16_t rtgIe  : 1;
            uint16_t keyIe  : 1;
            uint16_t seqIe  : 1;
            uint16_t srcRtIe: 1;
            uint16_t recurIe: 3;
            uint16_t ackIe  : 1;

            uint16_t flags  : 4;
            uint16_t ver    : 3;
    };
} rdpa_blog_gre_flags_t;

typedef struct {
    uint16_t  gre_flags;
    uint16_t  hlen;
    uint16_t  ipid;
    uint16_t  l2_hlen;
    uint8_t   l2hdr[ BLOG_HDRSZ_MAX ];    /* Data of all L2 headers */
    uint32_t  key;
    uint32_t  seqNum; 
    uint32_t  ackNum;
    uint16_t  pppInfo;
    uint16_t  pppProto;	
} rdpa_blog_gre_t;

typedef struct {
    uint16_t  l2tp_flags;
    uint16_t  length;
    uint16_t  tunnelId;
    uint16_t  sessionId;
    uint16_t  seqNum;
    uint16_t  expSeqNum;
    uint16_t  offsetSize;
    uint16_t  offsetPad;
    uint16_t  hlen;
    uint16_t  fragflag;
    uint16_t  udpLen;
    uint16_t  udpCheck;
    uint16_t  ipid;
    uint16_t  pppInfo;
    uint16_t  pppProto;	
} rdpa_blog_l2tp_t;

typedef struct {
    uint32_t vni;
    uint8_t  ipv6;
    uint8_t  ipv4;
    uint8_t  length;
    uint8_t  l2len;
    uint8_t  tunnel_data[BLOG_VXLAN_TUNNEL_MAX_LEN];
    uint8_t  outer_tos;
} rdpa_blog_vxlan_t;

typedef struct {
    uint32_t                wfd_rnr;
    uint32_t                key;
    bdmf_mac_t              src_mac;         /* Flow src MAC */
    bdmf_mac_t              dst_mac;         /* Flow dst MAC */
    uint8_t                 vtag_num;
    uint8_t                 outer_vtag_num;
    uint8_t                 vtag_tx_num;
    uint8_t                 ucast_vtag_num;
    uint16_t                eth_type;
    uint8_t                 lag_port;        /* LAG port when trunking is done by internal switch/runner */
    uint8_t                 ack_cnt;         /* back to back TCP ACKs for prio */
    bdmf_boolean            is_tunnel;
    bdmf_boolean            is_inner_flow;
    bdmf_boolean            inner_l2_ipv4;
    bdmf_boolean            inner_l2_ipv6;
    bdmf_boolean            l2_pppoe;        /* L2 packet is PPPoE  */
    bdmf_boolean            l2_ipv6;         /* L2 packet is IPv6  */
    bdmf_boolean            l2_ipv4;         /* L2 packet is IPv4  */
    bdmf_boolean            l2_mode;         /* L2 mode */
    bdmf_boolean            ptm_us_bond;     /* PTM US Bonding Mode */
    bdmf_boolean            tos_mode_us;     /* ToS mode for US: fixed, inherit */
    bdmf_boolean            tos_mode_ds;     /* ToS mode for DS: fixed, inherit */
    bdmf_boolean            has_pppoe;
    bdmf_boolean            ack_done;        /* TCP ACK prio decision made */
    bdmf_boolean            nf_dir_pld;
    bdmf_boolean            nf_dir_del;
    bdmf_boolean            pop_pppoa;
    bdmf_boolean            insert_eth;
    bdmf_boolean            iq_prio;
    bdmf_boolean            mc_sync;
    bdmf_boolean            rtp_seq_chk;     /* RTP sequence check enable       */
    bdmf_boolean            fwd_and_trap;
    bdmf_boolean            pkt_drop;
    bdmf_boolean            is_routed;
    bdmf_boolean            fpe_enabled;

    uint32_t                mark;
    uint64_t                bcmmark;
    uint16_t                rx_max_pktlen;
    uint32_t                dpi_queue;
    uint32_t                priority;        /* Tx  priority */    
    uint8_t                 blog_rule_count; /* Count of blog rules (0 or 1 for now) */
    uint8_t                 blog_rule_index; /* Index into our blog rule table.  When we build the actual blog, this will be represented with a pointer. */
    uint32_t                vtag0;
    uint32_t                vtag1;
    uint16_t                grerx_hlen;
    uint16_t                gretx_hlen;
    uint16_t                grerx_l2_hlen;
    uint16_t                gretx_l2_hlen;
    int8_t                  tunl_l2tx_adj;
    uint8_t                 client_id;
    uint16_t                group_bitmap_idx; /* index into mcast bitmap pool */
    rdpa_blog_ipv6_tuple_t  tupleV6;
    rdpa_blog_ipv6_tuple_t  delrx_tupleV6;
    rdpa_blog_header_t      tx;
    rdpa_blog_header_t      rx;
    rdpa_blog_gre_t         gretx;
    rdpa_blog_gre_t         grerx;
    rdpa_blog_l2tp_t        l2tptx;
    rdpa_blog_ipv4_tuple_t  deltx_tuple;
    rdpa_blog_ipv4_tuple_t  delrx_tuple;
    rdpa_blog_vxlan_t       vxlan;

    bdmf_object_handle      tx_dev_p;      /* TX RDPA port object */
    bdmf_object_handle      rx_dev_p;      /* RX RDPA port object */

    rdpa_blog_feature_set_t feature_set;   /* Feature set for per-packet modification */

    uint8_t                 tunnel_outer_ctxt_is_inner_hdr_l3;
    uint8_t                 tunnel_outer_ctxt_inner_pkt_offset;
    uint8_t                 tunnel_outer_ctxt_inner_key_offset;
    uint32_t                tunnel_outer_ctxt_inner_key_mask;
    uint32_t                tunnel_outer_ctxt_inner_flowid;

    uint32_t                tunnel_inner_flowid; /* used for is_inner_flow key */
    uint32_t                tunnel_inner_key;    /* used for is_inner_flow key */
    uint32_t                tunnel_inner_key_mask; /* used for is_inner_flow key */
    uint8_t                 tunnel_inner_pkt_offset; /* used for is_inner_flow key */
    uint8_t                 tunnel_inner_is_hdr_l3; /* used for is_inner_flow key */

    uint8_t                 tunnel_ipid_cntr_id;

    rdpa_blog_flow_info_t   flow_info;  /* FPE flow info for cmdlist generation and testing */

    uint16_t                score_stream_id;    /* SCORE stream ID; non-zero enables is_score in driver */
    uint16_t                score_dcp_bitmask;  /* SCORE Data Collection profiles bitmask */
    uint8_t                 score_stream_incarn; /* SCORE stream incarnation */
    uint8_t                 score_stream_dir;    /* SCORE stream direction */

} rdpa_blog_entry_t;


typedef struct {
    bdmf_boolean    is_wan_port;
} rdpa_blog_logical_port_t;


/* Blog Rule Types for RDPA */
typedef struct {
    uint32_t        nbr_of_vlan_tags;
    uint32_t        has_pppoe_header;
    uint8_t         ipv4_tos_mask;
    uint8_t         ipv4_tos_value;
    uint8_t         ipv4_ip_proto_mask;
    uint8_t         ipv4_ip_proto_value;
    uint8_t         ipv6_tclass_mask;
    uint8_t         ipv6_tclass_value;
    uint8_t         ipv6_next_hdr_mask;
    uint8_t         ipv6_next_hdr_value;
    uint32_t        skb_priority;
    uint16_t        skb_mark_flow_id;
    uint16_t        skb_mark_port;
    uint32_t        flags;
} rdpa_blog_rule_filter_t;

/* Blog Rule Action Type */
/* Note that the actions are passed as a 'buffer' because embedded arrays aren't supported by rdpa. */
/* Size of block rule action structure for use as a 'bdmf_buffer' type. */
#define BLOG_RULE_ACTION_SIZE 10

typedef struct {
    rdpa_blog_rule_filter_t  filter;
    uint32_t                 next_rule;
    uint32_t                 action_count;
    uint8_t                  action[BLOG_RULE_ACTION_MAX * BLOG_RULE_ACTION_SIZE];
    /* For now blog rules here are only 1 deep, but support may be added later to allow for Blog Rule Linked List */
} rdpa_blog_rule_t;


#define BLOG_DIR_RX_TOS                 0
#define BLOG_DIR_TX_TOS                 1 

uint8_t blog_get_l2_rx_tos(Blog_t *blog_p);
uint8_t blog_get_l2_tx_tos(Blog_t *blog_p);
uint8_t blog_get_tos(Blog_t * blog_p, int dir);

#endif /* _RDPA_BLOG_H_ */
#endif /* RDP_SIM */
