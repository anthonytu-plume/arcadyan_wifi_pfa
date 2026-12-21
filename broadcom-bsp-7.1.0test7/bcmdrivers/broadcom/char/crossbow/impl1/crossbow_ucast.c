/*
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
*/

/*
*******************************************************************************
*
* File Name  : crossbow_ucast.c
*
* Description: Translation of Unicast Blogs to L3 Unicast Crossbow Flows
*
*******************************************************************************
*/
#include <linux/module.h>
#include <linux/bcm_log.h>
#include <linux/blog.h>
#include "pktHdr.h"
#include <linux/bcm_skb_defines.h>

#include "bcm_wlan_defs.h"

#include "crossbow_driver.h"
#include "crossbow_socket.h"

#if IS_ENABLED(CONFIG_BCM_SPDSVC)
#include "crossbow_spdsvc.h"
#endif

#include "crossbow_rsb.h"
#define CC_CROSSBOW_PARSER_CONFIG_DEFAULTS
#include "crossbow_parser_defs.h"
#include "crossbow_classifier.h"
#include "crossbow_blog.h"

#include "crossbow_driver.h"
#include "crossbow_wlan.h"
#include "crossbow_cpol.h"

//#include "bcm_archer_dpi.h"
//#include "crossbow_score.h"

#include "cmdlist_api.h"

#if defined(CONFIG_BCM_SPU_HW_OFFLOAD)
#include "bcmspumsg.h"
#endif

int crossbow_ucast_ipv4_addresses_table_add(Blog_t *blog_p,
                                            uint32_t *table_sram_address_p)
{
    *table_sram_address_p = 0;

    return 0;
}

int crossbow_ucast_wlan_egress_port(Blog_t *blog_p, int *egress_port_p)
{
    if(blog_p->rnr.is_wfd)
    {
        if(blog_p->wfd.nic_ucast.is_chain)
        {
            if(blog_p->wfd.nic_ucast.wfd_idx >= CROSSBOW_FLOW_WLAN_PORTS_MAX)
            {
                __logError("Invalid wfd_idx %d (max %d)",
                           blog_p->wfd.nic_ucast.wfd_idx, CROSSBOW_FLOW_WLAN_PORTS_MAX);

                return CROSSBOW_CLASSIFIER_ERROR_INVALID;
            }

            *egress_port_p = blog_p->wfd.nic_ucast.wfd_idx;

            __debug("NIC: wfd_idx %u -> egress_port %u\n",
                    blog_p->wfd.nic_ucast.wfd_idx, *egress_port_p);
        }
        else
        {
            if(blog_p->wfd.dhd_ucast.wfd_idx >= CROSSBOW_FLOW_WLAN_PORTS_MAX)
            {
                __logError("Invalid wfd_idx %d (max %d)",
                           blog_p->wfd.dhd_ucast.wfd_idx, CROSSBOW_FLOW_WLAN_PORTS_MAX);

                return CROSSBOW_CLASSIFIER_ERROR_INVALID;
            }

            *egress_port_p = blog_p->wfd.dhd_ucast.wfd_idx;

            __debug("DHD: wfd_idx %u -> egress_port %u\n",
                    blog_p->wfd.dhd_ucast.wfd_idx, *egress_port_p);
        }
    }
    else
    {
        if(blog_p->rnr.radio_idx >= CROSSBOW_FLOW_WLAN_PORTS_MAX)
        {
            __logError("Invalid wfd_idx %d (max %d)",
                       blog_p->rnr.radio_idx, CROSSBOW_FLOW_WLAN_PORTS_MAX);

            return CROSSBOW_CLASSIFIER_ERROR_INVALID;
        }

        *egress_port_p = blog_p->rnr.radio_idx;

        __debug("DHD: egress_port (radio_idx) = %u\n", *egress_port_p);
    }

    return 0;
}

int crossbow_ucast_wlan_ingress_port(Blog_t *blog_p)
{
    uint32_t hw_port = netdev_path_get_hw_port(BLOG_RX_DEV_P(blog_p));
    uint32_t radio_idx = WLAN_RADIO_GET(hw_port);

    if(radio_idx >= CROSSBOW_FLOW_WLAN_PORTS_MAX)
    {
        __logError("Invalid WLAN radio %u (hw_port %u)\n", radio_idx, hw_port);

        return -1;
    }

    return radio_idx;
}

int crossbow_ucast_wlan_egress_queue(Blog_t *blog_p, crossbow_classifier_flow_t *flow_p)
{
    crossbow_natc_context_t *context_p = &flow_p->context;
    crossbow_wq_fwd_t *fwd_p = &context_p->ucast.fwd;
    crossbow_wq_fwd_wlan_t *wlan_p = &fwd_p->wlan;

    if(blog_p->rnr.is_wfd)
    {
        if(blog_p->wfd.nic_ucast.is_chain)
        {
            if(blog_p->wfd.nic_ucast.wfd_idx >= CROSSBOW_FLOW_WLAN_PORTS_MAX)
            {
                __logError("Invalid wfd_idx %d (max %d)",
                           blog_p->wfd.nic_ucast.wfd_idx, CROSSBOW_FLOW_WLAN_PORTS_MAX);

                return CROSSBOW_CLASSIFIER_ERROR_INVALID;
            }

            /* coverity[result_independent_of_operands] */
            if(blog_p->wfd.nic_ucast.wfd_prio >= CROSSBOW_FLOW_WLAN_QUEUES_MAX)
            {
                __logError("Invalid wfd_prio %d (max %d)",
                           blog_p->wfd.nic_ucast.wfd_prio, CROSSBOW_FLOW_WLAN_QUEUES_MAX);

                return CROSSBOW_CLASSIFIER_ERROR_INVALID;
            }

            // wfd_queue index = (wfd_idx << 1) + wfd_prio
            fwd_p->dst_queue_id = ((blog_p->wfd.nic_ucast.wfd_idx * 2) +
                                   blog_p->wfd.nic_ucast.wfd_prio);

            wlan_p->wfd.ucast.nic.is_ucast = 1;
            wlan_p->wfd.ucast.nic.wl_prio = blog_p->wfd.nic_ucast.priority;

            wlan_p->wfd.ucast.nic.wl_chainidx = blog_p->wfd.nic_ucast.chain_idx;

#if IS_ENABLED(CONFIG_BCM_SCORE)
            if(crossbow_score_is_qstat_enabled(context_p->telemetry.dcp_bitmap))
            {
                wlan_p->wfd.ucast.nic.has_pkt_tlm = 1;
            }
#endif
            context_p->llcsnap_flag = blog_p->wfd.nic_ucast.llcsnap_flag;

            __debug("NIC: ucast, egress_queue %u, priority %u, chain_idx %u\n",
                    fwd_p->dst_queue_id, blog_p->wfd.nic_ucast.priority,
                    blog_p->wfd.nic_ucast.chain_idx);
        }
        else
        {
            if(blog_p->wfd.dhd_ucast.wfd_idx >= CROSSBOW_FLOW_WLAN_PORTS_MAX)
            {
                __logError("Invalid wfd_idx %d (max %d)",
                           blog_p->wfd.dhd_ucast.wfd_idx, CROSSBOW_FLOW_WLAN_PORTS_MAX);

                return CROSSBOW_CLASSIFIER_ERROR_INVALID;
            }

            /* coverity[result_independent_of_operands] */
            if(blog_p->wfd.dhd_ucast.wfd_prio >= CROSSBOW_FLOW_WLAN_QUEUES_MAX)
            {
                __logError("Invalid wfd_prio %d (max %d)",
                           blog_p->wfd.dhd_ucast.wfd_prio, CROSSBOW_FLOW_WLAN_QUEUES_MAX);

                return CROSSBOW_CLASSIFIER_ERROR_INVALID;
            }

            // wfd_queue index = (wfd_idx << 1) + wfd_prio
            fwd_p->dst_queue_id = ((blog_p->wfd.dhd_ucast.wfd_idx * 2) +
                                   blog_p->wfd.dhd_ucast.wfd_prio);

            wlan_p->wfd.ucast.dhd.is_ucast = 1;
            wlan_p->wfd.ucast.dhd.wl_prio = blog_p->wfd.dhd_ucast.priority;

            wlan_p->wfd.ucast.dhd.flowring_idx = blog_p->wfd.dhd_ucast.flowring_idx;
            wlan_p->wfd.ucast.dhd.ssid = blog_p->wfd.dhd_ucast.ssid;

            __debug("DHD: ucast, egress_queue %u, priority %u, flowring_idx %u, ssid %u\n",
                    fwd_p->dst_queue_id, blog_p->wfd.dhd_ucast.priority,
                    blog_p->wfd.dhd_ucast.flowring_idx, blog_p->wfd.dhd_ucast.ssid);
        }
    }
    else
    {
        context_p->egress_phy_dhd = 1;

        context_p->llcsnap_flag = blog_p->rnr.llcsnap_flag;

        wlan_p->rnr = blog_p->rnr;

        __debug("DHD: radio_idx %u, flowring_idx %u, llcsnap_flag %u, "
                "priority %u, ssid %u, flow_prio %u\n",
                wlan_p->rnr.radio_idx,
                wlan_p->rnr.flowring_idx,
                wlan_p->rnr.llcsnap_flag,
                wlan_p->rnr.priority,
                wlan_p->rnr.ssid,
                wlan_p->rnr.flow_prio);
    }

    return 0;
}

int crossbow_ucast_common_flow_set(Blog_t *blog_p, crossbow_classifier_flow_t *flow_p,
                                   crossbow_rsb_flow_type_t flow_type,
                                   crossbow_rsb_flow_tuple_info_t *flow_info_p)
{
    crossbow_rsb_flow_header_t *header_p = &flow_p->tuple.header;
    crossbow_natc_context_t *context_p = &flow_p->context;
    int ret;

    memset(flow_p, 0, sizeof(crossbow_classifier_flow_t));

    context_p->ucast.fwd.policer_id = CROSSBOW_POLICER_ID_INVALID;
    if (blog_p) {
        uint32_t idx = blog_bcmmark_get_policer_id(blog_p);
        if (idx != 0 && idx <= CROSSBOW_CPOL_POLICER_MAX) {
            context_p->ucast.fwd.policer_id = (uint8_t)(idx - 1);
        }
    }

    memset(flow_info_p, 0, sizeof(crossbow_rsb_flow_tuple_info_t));

#if IS_ENABLED(CONFIG_BCM_SCORE)
    if(!blog_p->is_tunnel)
    {
#if defined(CC_ARCHER_SCORE_TEST)
        archer_score_test_context_set(context_p);
#else
        context_p->telemetry.score_key = blog_p->score_info.score_key.key;
        context_p->telemetry.dcp_bitmap = blog_p->score_info.score_dcp_bitmask;
#endif
    }
#endif

    if(CROSSBOW_RX_ENET(blog_p))
    {
        header_p->ingress_phy = CROSSBOW_RSB_PHY_ENET;
        header_p->ingress_port = blog_p->rx.info.channel;

        if(CROSSBOW_RX_ENET_WAN(blog_p))
        {
            context_p->ingress_wan = 1;
        }
    }

    if(CROSSBOW_TX_ENET(blog_p))
    {
        if(CROSSBOW_TX_ENET_WAN(blog_p))
        {
            context_p->egress_phy = CROSSBOW_EGRESS_PHY_ENET_WAN;
        }
        else
        {
            context_p->egress_phy = CROSSBOW_EGRESS_PHY_ENET_LAN;
        }

        context_p->egress_port = blog_p->tx.info.channel;

        if(!blog_p->is_tunnel)
        {
            unsigned int priority = blog_bcmmark_get_q_prio(blog_p);
            crossbow_wq_fwd_t *fwd_p = &context_p->ucast.fwd;

            fwd_p->dst_queue_id = priority;

#if IS_ENABLED(CONFIG_BCM_SCORE)
            crossbow_classifier_flow_telemetry_id_set(context_p);
#endif
        }
    }

    if(CROSSBOW_RX_WLAN(blog_p))
    {
        header_p->ingress_phy = CROSSBOW_RSB_PHY_ACQ;
        header_p->ingress_port = crossbow_ucast_wlan_ingress_port(blog_p);
    }

    if(CROSSBOW_TX_WLAN(blog_p))
    {
        int egress_port;

        context_p->egress_phy = CROSSBOW_EGRESS_PHY_WLAN;

        if((ret = crossbow_ucast_wlan_egress_port(blog_p, &egress_port)))
        {
            return ret;
        }

        context_p->egress_port = egress_port;

        if(!blog_p->is_tunnel)
        {
            ret = crossbow_ucast_wlan_egress_queue(blog_p, flow_p);
            if(ret)
            {
                return ret;
            }
        }
    }

#if IS_ENABLED(CONFIG_BCM_SPDSVC)
    if(blog_p->rx.info.phyHdrType == BLOG_SPDTST)
    {
        header_p->ingress_phy  = CROSSBOW_RSB_PHY_ACQ;
        header_p->ingress_port = CROSSBOW_SOCKET_ID_SPDSVC;
    }
#endif

    if(blog_p->rx.info.phyHdrType == BLOG_GENPHY)
    {
        header_p->ingress_phy = CROSSBOW_RSB_PHY_ACQ;
        header_p->ingress_port = CROSSBOW_SOCKET_ID_GDX;
    }

    if(blog_p->tx.info.phyHdrType == BLOG_GENPHY)
    {
        context_p->egress_phy = CROSSBOW_EGRESS_PHY_GDX;
        context_p->egress_port = CROSSBOW_SOCKET_ID_GDX;
        if(!blog_p->is_tunnel)
        {
            crossbow_wq_fwd_t *fwd_p = &context_p->ucast.fwd;

            fwd_p->dst_queue_id = blog_p->gdx.gdx_prio;

            fwd_p->user_value = blog_p->gdx.gdx_ifid;
        }

        // FIXME ?
        // blog_p->gdx.is_gdx_tx
    }

#if defined(CONFIG_BCM_UBUS_SPU_OFFLOAD)
    if(CROSSBOW_RX_SPU_US(blog_p) || CROSSBOW_RX_SPU_DS(blog_p))
    {
        header_p->ingress_phy = CROSSBOW_RSB_PHY_ACQ;
        header_p->ingress_port = CROSSBOW_SOCKET_ID_CRYPTO;
    }

    if(CROSSBOW_TX_SPU_US(blog_p) || CROSSBOW_TX_SPU_DS(blog_p))
    {
        crossbow_wq_fwd_uspu_t *uspu_p;

        /* check if the flow should be offloaded */
        if(CROSSBOW_TX_SPU_US(blog_p) && blog_p->spu.offload_us == 0)
            return -1;

        if(CROSSBOW_TX_SPU_DS(blog_p) &&
           (blog_p->is_tunnel == 0 && blog_p->spu.offload_ds == 0))
            return -1;

        context_p->egress_phy = CROSSBOW_EGRESS_PHY_CRYPTO;
        context_p->egress_port = CROSSBOW_SOCKET_ID_CRYPTO;
        uspu_p = &context_p->ucast.fwd.uspu;
        uspu_p->u32 = 0;

        if(blog_p->spu.offload_us)
        {
            /* encryption flow */
            uspu_p->is_enc = 1;
            uspu_p->session_id = blog_p->spu.session_id;

            /* extract the tos information, required to build the outer IP header for US direction */
            if(TX_IPV6_DEL(blog_p))
                context_p->ucast.fwd.uspu_tos = blog_p->esp6tx_tuple_p->word0;
            else
                context_p->ucast.fwd.uspu_tos = blog_p->esptx_tuple_p->tos;
        }
        else
        {
            /* it is either a tunnel flow or decryption flow */
            if(blog_p->spu.offload_ds)
            {
                uspu_p->session_id = blog_p->spu.session_id;
            }
        }
        __logInfo("%s US %u DS %u blog_p->spu 0x%x\n",
                  __func__, CROSSBOW_TX_SPU_US(blog_p), CROSSBOW_TX_SPU_DS(blog_p),
                  blog_p->spu_bits);
    }
#endif

    if(blog_p->hw_pathstat_idx >= CROSSBOW_PATHSTAT_TABLE_SIZE)
    {
        __logError("Invalid hw_pathstat_idx: %u (max %u)\n",
                   blog_p->hw_pathstat_idx, CROSSBOW_PATHSTAT_TABLE_SIZE);

        return CROSSBOW_CLASSIFIER_ERROR_INVALID;
    }

    context_p->pathstat_index = blog_p->hw_pathstat_idx;

    if(blog_bcmmark_get_sq_en_mark(blog_p))
    {
        context_p->dpi_queue = min_t(u32, blog_bcmmark_get_sq_id_mark(blog_p),
                                     CROSSBOW_DPI_BYPASS_QUEUE);
    }
    else
    {
        context_p->dpi_queue = min(blog_p->dpi_queue, (u8)CROSSBOW_DPI_BYPASS_QUEUE);
    }

#if IS_ENABLED(CONFIG_BCM_FPI)
    context_p->drop = blog_p->pkt_drop;

    if(!memcmp(&blog_p->dst_mac.u8[0], &blog_p->rx.l2hdr[0], BLOG_ETH_ADDR_LEN) &&
       !memcmp(&blog_p->src_mac.u8[0], &blog_p->rx.l2hdr[6], BLOG_ETH_ADDR_LEN))
    {
        context_p->eth_addr_check = 1;

        memcpy(context_p->eth_addr.da.u8, &blog_p->rx.l2hdr[0], BLOG_ETH_ADDR_LEN);
        memcpy(context_p->eth_addr.sa.u8, &blog_p->rx.l2hdr[6], BLOG_ETH_ADDR_LEN);
    }
    context_p->outer_vid_check = blog_p->outVtagCk;
    context_p->outer_vid = blog_p->outer_vtag[0];

#if 0
    /* TODO! temporarily keeping it for the later IP frag/reassembly */
    /* if IP fragmentation is supported for this flow */
    context_p->fpi.u32_0 = 0;
    context_p->fpi.ignore_df = blog_p->ignoreIpDf;
    context_p->fpi.insert_ipid = blog_p->insertIpid;
    if(blog_p->ipFragOk == 1)
    {
        int txAdjust = archer_fpi_ip_frag_ip_hdr_offset_adjust(blog_p);

        context_p->fpi.ip_frag_max_ip_pkt_len = blog_p->ip_frag.max_ip_payload_size;
        context_p->fpi.ip_frag_fixed_hdr_size = blog_p->ip_frag.fixed_hdr_size;
        context_p->telemetry.ip_frag_outer_ip_hdr_offset = blog_p->ip_frag.outer_ip_hdr_offset;
        context_p->fpi.ip_frag_ip_hdr_offset = blog_p->ip_frag.fragment_ip_hdr_offset + txAdjust;
    }
    else if(blog_p->insertIpid)
    {
        /* when the FW needs to insert IPv4 IPID, need the offset of the IPv4 header */
        /* overload it in outer_ip_hdr_offset for non fragment enabled flows */
        context_p->telemetry.ip_frag_outer_ip_hdr_offset = blog_p->tx.length;
    }
    __debug("frag context: frag_ip_hdr_offset %u outer_ip_hdr_offset %u\n",
            context_p->fpi.ip_frag_ip_hdr_offset, context_p->telemetry.ip_frag_outer_ip_hdr_offset);
#endif
#endif

    header_p->valid = 1;
    header_p->flow_type = flow_type;

    {
        int egress_queue;

        if(!blog_p->is_tunnel)
        {
            crossbow_wq_fwd_t *fwd_p = &context_p->ucast.fwd;

            egress_queue = fwd_p->dst_queue_id;
        }
        else
        {
            egress_queue = -1;
        }

        __debug("ingress_phy %s, ingress_port %d, egress_phy %s, egress_port %d, egress_queue %d\n",
                crossbow_ingress_phy_name(header_p), header_p->ingress_port,
                crossbow_egress_phy_name[context_p->egress_phy], context_p->egress_port,
                egress_queue);
    }

    if(blog_p->is_tunnel)
    {
        context_p->is_tunnel = 1;
        context_p->tunnel.inner_pkt_offset = blog_p->tunnel.outer.inner_pkt_offset;
        context_p->tunnel.key_offset = blog_p->tunnel.outer.key_offset;
        context_p->tunnel.key_mask = ntohl(blog_p->tunnel.outer.key_mask);
        context_p->tunnel.flowid = blog_p->tunnel.outer.flowid;
        context_p->tunnel.is_inner_hdr_l3 = blog_p->tunnel.outer.flags.is_inner_hdr_l3;

        __debug("[%s,%u]: TUNNEL: is_tunnel %u, is_inner_flow %u, flowid 0x%08X, "
                "key_mask 0x%08X, key_offset %u, inner_pkt_offset %u, "
                "is_inner_hdr_l3 %u\n", __FUNCTION__, __LINE__,
                context_p->is_tunnel, context_p->is_inner_flow,
                context_p->tunnel.flowid, context_p->tunnel.key_mask,
                context_p->tunnel.key_offset, context_p->tunnel.inner_pkt_offset,
                context_p->tunnel.is_inner_hdr_l3);
    }

    return 0;
}

#define GRE_TERMINATION(blog_p)                                 \
    ( RX_GRE(blog_p) && !((BLOG_L2_FLOW(blog_p)) &&             \
                          RX_GRE(blog_p) && TX_GRE(blog_p)) )

#define FLOW_LKUP_PROTO(blog_p)                                         \
    (blog_p->is_tunnel ? blog_p->tunnel.match.protocol : blog_p->key.protocol)

static int crossbow_ucast_flow_l3_set(Blog_t *blog_p, crossbow_classifier_flow_t *flow_p,
                                      crossbow_rsb_flow_tuple_info_t *flow_info_p)
{
    crossbow_rsb_flow_ucast_l3_t *ucast_l3_p = &flow_p->tuple.ucast_l3;
    crossbow_natc_context_t *context_p = &flow_p->context;

    if(blog_p->is_tunnel)
    {
        // FIXME: VLAN Tag in L3 Tuple?

        if(RX_GRE(blog_p) || RX_VXLAN(blog_p) || RX_L2TP(blog_p))
        {
            if(RX_GRE(blog_p))
            {
                ucast_l3_p->ip_protocol = IPPROTO_GRE;
            }
            else
            {
                ucast_l3_p->ip_protocol = IPPROTO_UDP;
            }

            if(blog_p->rx.info.bmap.DEL_IPv6)
            {
                // Key

                crossbow_parser_crc32(&ucast_l3_p->ip_src_addr,
                                      blog_p->del_tupleV6.saddr.p8,
                                      BLOG_IPV6_ADDR_LEN);

                crossbow_parser_crc32(&ucast_l3_p->ip_dst_addr,
                                      blog_p->del_tupleV6.daddr.p8,
                                      BLOG_IPV6_ADDR_LEN);

                ucast_l3_p->l4_ports.src_port = ntohs(blog_p->del_tupleV6.port.source);
                ucast_l3_p->l4_ports.dst_port = ntohs(blog_p->del_tupleV6.port.dest);

                // Flow Info

                flow_info_p->l3.is_ipv6 = 1;

                memcpy(flow_info_p->l3.ipv6.src_addr.u8,
                       blog_p->del_tupleV6.saddr.p8,
                       BLOG_IPV6_ADDR_LEN);

                memcpy(flow_info_p->l3.ipv6.dst_addr.u8,
                       blog_p->del_tupleV6.daddr.p8,
                       BLOG_IPV6_ADDR_LEN);

                __debug("IPv6 Src " IP6PHEX " (0x%08x)\n", IP6(blog_p->del_tupleV6.saddr.p8),
                        ucast_l3_p->l4_ports.src_port, ucast_l3_p->ip_src_addr);

                __debug("IPv6 Dst " IP6PHEX " (0x%08x)\n", IP6(blog_p->del_tupleV6.daddr.p8),
                        ucast_l3_p->l4_ports.dst_port,  ucast_l3_p->ip_dst_addr);
            }
            else
            {
                // Key

                ucast_l3_p->ip_src_addr = ntohl(blog_p->delrx_tuple.saddr);
                ucast_l3_p->ip_dst_addr = ntohl(blog_p->delrx_tuple.daddr);

                ucast_l3_p->l4_ports.src_port = ntohs(blog_p->delrx_tuple.port.source);
                ucast_l3_p->l4_ports.dst_port = ntohs(blog_p->delrx_tuple.port.dest);

                // Flow Info

                __debug("IPv4 Src <%pI4:%u>\n", &blog_p->delrx_tuple.saddr,
                        ucast_l3_p->l4_ports.src_port);

                __debug("IPv4 Dst <%pI4:%u>\n", &blog_p->delrx_tuple.daddr,
                        ucast_l3_p->l4_ports.dst_port);
            }
        }
        else if(T4in6DN(blog_p))
        {
            // Key

            ucast_l3_p->ip_protocol = IPPROTO_IPIP;

            crossbow_parser_crc32(&ucast_l3_p->ip_src_addr,
                                  blog_p->del_tupleV6.saddr.p8,
                                  BLOG_IPV6_ADDR_LEN);

            crossbow_parser_crc32(&ucast_l3_p->ip_dst_addr,
                                  blog_p->del_tupleV6.daddr.p8,
                                  BLOG_IPV6_ADDR_LEN);

            ucast_l3_p->l4_ports.src_port = ntohs(blog_p->del_tupleV6.port.source);
            ucast_l3_p->l4_ports.dst_port = ntohs(blog_p->del_tupleV6.port.dest);

            // Flow Info

            flow_info_p->l3.is_ipv6 = 1;

            memcpy(flow_info_p->l3.ipv6.src_addr.u8,
                   blog_p->del_tupleV6.saddr.p8,
                   BLOG_IPV6_ADDR_LEN);

            memcpy(flow_info_p->l3.ipv6.dst_addr.u8,
                   blog_p->del_tupleV6.daddr.p8,
                   BLOG_IPV6_ADDR_LEN);

            __debug("IPv6 Src " IP6PHEX " (0x%08x)\n", IP6(blog_p->del_tupleV6.saddr.p8),
                    ucast_l3_p->l4_ports.src_port, ucast_l3_p->ip_src_addr);

            __debug("IPv6 Dst " IP6PHEX " (0x%08x)\n", IP6(blog_p->del_tupleV6.daddr.p8),
                    ucast_l3_p->l4_ports.dst_port,  ucast_l3_p->ip_dst_addr);
        }
        else if(T6in4DN(blog_p))
        {
            // Key

            ucast_l3_p->ip_protocol = IPPROTO_IPV6;
            ucast_l3_p->ip_src_addr = ntohl(blog_p->delrx_tuple.saddr);
            ucast_l3_p->ip_dst_addr = ntohl(blog_p->delrx_tuple.daddr);
            ucast_l3_p->l4_ports.src_port = ntohs(blog_p->delrx_tuple.port.source);
            ucast_l3_p->l4_ports.dst_port = ntohs(blog_p->delrx_tuple.port.dest);

            // Flow Info

            __debug("IPv4 Src <%pI4:%u>\n", &blog_p->delrx_tuple.saddr,
                    ucast_l3_p->l4_ports.src_port);

            __debug("IPv4 Dst <%pI4:%u>\n", &blog_p->delrx_tuple.daddr,
                    ucast_l3_p->l4_ports.dst_port);
        }
        else if(RX_ESPv4oUDP(blog_p))
        {
            // Key

            ucast_l3_p->ip_protocol = FLOW_LKUP_PROTO(blog_p);
            ucast_l3_p->ip_src_addr = ntohl(blog_p->rx.tuple.saddr);
            ucast_l3_p->ip_dst_addr = ntohl(blog_p->rx.tuple.daddr);
            ucast_l3_p->l4_ports.src_port = ntohs(blog_p->rx.tuple.port.source);
            ucast_l3_p->l4_ports.dst_port = ntohs(blog_p->rx.tuple.port.dest);

            // Flow Info

            __debug("IPv4 Src <%pI4:%u>\n", &blog_p->rx.tuple.saddr,
                    ucast_l3_p->l4_ports.src_port);

            __debug("IPv4 Dst <%pI4:%u>\n", &blog_p->rx.tuple.daddr,
                    ucast_l3_p->l4_ports.dst_port);
        }
        else
        {
            __logError("Tunnel not supported");

            return CROSSBOW_CLASSIFIER_ERROR_INVALID;
        }
    }
    else /* normal flow, or tunnel inner flow */
    {
        ucast_l3_p->tcp_pure_ack = blog_p->key.tcp_pure_ack;

        /* L4 protocol is set in the Blog Key for both IPv4 and IPv6 */
        ucast_l3_p->ip_protocol = blog_p->key.protocol;

        __debug("protocol %u\n", ucast_l3_p->ip_protocol);

        if(blog_p->rx.info.bmap.PLD_IPv6 && !(T4in6DN(blog_p)))
        {
            crossbow_parser_crc32(&ucast_l3_p->ip_src_addr,
                                  blog_p->tupleV6.saddr.p8,
                                  BLOG_IPV6_ADDR_LEN);

            crossbow_parser_crc32(&ucast_l3_p->ip_dst_addr,
                                  blog_p->tupleV6.daddr.p8,
                                  BLOG_IPV6_ADDR_LEN);

            ucast_l3_p->l4_ports.src_port = ntohs(blog_p->tupleV6.port.source);
            ucast_l3_p->l4_ports.dst_port = ntohs(blog_p->tupleV6.port.dest);

            flow_info_p->l3.is_ipv6 = 1;
            memcpy(flow_info_p->l3.ipv6.src_addr.u8, blog_p->tupleV6.saddr.p8, BLOG_IPV6_ADDR_LEN);
            memcpy(flow_info_p->l3.ipv6.dst_addr.u8, blog_p->tupleV6.daddr.p8, BLOG_IPV6_ADDR_LEN);

            __debug("IPv6 Src " IP6PHEX " (0x%08x)\n", IP6(blog_p->tupleV6.saddr.p8),
                    ucast_l3_p->l4_ports.src_port, ucast_l3_p->ip_src_addr);

            __debug("IPv6 Dst " IP6PHEX " (0x%08x)\n", IP6(blog_p->tupleV6.daddr.p8),
                    ucast_l3_p->l4_ports.dst_port,  ucast_l3_p->ip_dst_addr);
        }
        else
        {
            ucast_l3_p->ip_src_addr = ntohl(blog_p->rx.tuple.saddr);
            ucast_l3_p->ip_dst_addr = ntohl(blog_p->rx.tuple.daddr);
            ucast_l3_p->l4_ports.src_port = ntohs(blog_p->rx.tuple.port.source);
            ucast_l3_p->l4_ports.dst_port = ntohs(blog_p->rx.tuple.port.dest);

            __debug("IPv4 Src <%pI4:%u>\n", &blog_p->rx.tuple.saddr,
                    ucast_l3_p->l4_ports.src_port);

            __debug("IPv4 Dst <%pI4:%u>\n", &blog_p->rx.tuple.daddr,
                    ucast_l3_p->l4_ports.dst_port);
        }
    }

    if (blog_p->is_inner_flow)
    {
        context_p->is_inner_flow = 1;

        flow_info_p->l3.tunnel.is_inner_flow = 1;
        flow_info_p->l3.tunnel.l4_ports.u32 = ucast_l3_p->l4_ports.u32;

        crossbow_classifier_inner_flow_set(blog_p->tunnel.inner.flowid,
                                           blog_p->tunnel.inner.key,
                                           &ucast_l3_p->l4_ports.u32);
    }

    ucast_l3_p->ip_tos = blog_get_tos(blog_p, BLOG_DIR_RX_TOS);

    ucast_l3_p->ip_tos &= CROSSBOW_PARSER_CONFIG_UCAST_L3_TOS_MASK;

#if IS_ENABLED(CONFIG_BCM_FPI)
    ucast_l3_p->ip_tos = (ucast_l3_p->ip_tos & 0xFC) | (blog_p->vtag_num & 0x3);
#endif

    if(!blog_p->is_tunnel)
    {
        crossbow_wq_fwd_t *fwd_p = &context_p->ucast.fwd;
        uint8_t inner_tos = blog_get_tos(blog_p, BLOG_DIR_TX_TOS);

        fwd_p->l3_type = blog_p->tx.info.bmap.PLD_IPv6;
        fwd_p->ip_tos = blog_get_outer_tx_tos(blog_p);
        fwd_p->aqm = inner_tos & 0x3;
//        fwd_p->ipv4_checksum = ntohs(blog_p->rx.tuple.check); FIXME for DHD?
        fwd_p->ip_offset = blog_p->tx.length;
    }

    __debug("\n");

    /* Check if the flow is routed or bridged */

    context_p->is_routed = 0;

    if(MAPT(blog_p))
    {
        context_p->is_routed = 1;

        /* if(MAPT_UP(blog_p)) */
        /* { */
        /*     context_p->is_mapt_us = 1; */
        /* } */
    }
    else if(CHK4in6(blog_p) || CHK6in4(blog_p) || MAPT(blog_p))
    {
        context_p->is_routed = 1;
    }
    else if(CHK6to6(blog_p))
    {
        if(blog_p->tupleV6.rx_hop_limit != blog_p->tupleV6.tx_hop_limit)
        {
            context_p->is_routed = 1;
        }
    }
    else
    {
        if(CHK4to4(blog_p))
        {
            if(blog_p->rx.tuple.ttl != blog_p->tx.tuple.ttl)
            {
                context_p->is_routed = 1;
            }
        }
        else if(RX_GRE(blog_p) || TX_GRE(blog_p) || RX_VXLAN(blog_p) ||
                TX_VXLAN(blog_p) || RX_L2TP(blog_p) || TX_L2TP(blog_p))
        {
            if(blog_p->rx.tuple.ttl != blog_p->tx.tuple.ttl)
            {
                context_p->is_routed = 1;
            }
        }
#if defined(CONFIG_BCM_SPU_HW_OFFLOAD)
        else if(TX_ESP(blog_p) || RX_ESP(blog_p))
        {
            __logInfo ("TX_ESP %d and RX_ESP %d\n", TX_ESP(blog_p), RX_ESP(blog_p));
            context_p->is_routed = 1;
        }
#endif
        else
        {
            __logError("Unable to determine if the flow is routed or bridged");

            return CROSSBOW_CLASSIFIER_ERROR_INVALID;
        }
    }

    context_p->rx_max_pktlen = blog_p->rx_max_pktlen;

    return 0;
}

int crossbow_ucast_brcm_tag_get(crossbow_classifier_flow_t *flow_p,
                                cmdlist_brcm_tag_t *brcm_tag_p)
{
    *brcm_tag_p = CMDLIST_BRCM_TAG_NONE;

    return 0;
}

#if defined(CONFIG_BCM_UBUS_SPU_OFFLOAD)
static int crossbow_ucast_spu_skip_cmdlst(Blog_t *blog_p)
{
    int skip;
 
    /* should not skip cmdlist if it is non IPsec traffic (TX) */
    if(!CROSSBOW_TX_SPU_US(blog_p) && !CROSSBOW_TX_SPU_DS(blog_p))
        return 0;

    /* Flow TX is SPU devices, check if cmdlist should be skipped */
    skip = 1;

    /* use cmdlist for GRE in IPsec US traffic */
    if(CROSSBOW_TX_SPU_US(blog_p) && (TX_GRE_ETH(blog_p) || TX_GRE(blog_p)))
        skip = 0;

    /* use cmdlist for changes in IP addresses to the inner IP header (NAPT) */
    if(blog_p->rx.info.bmap.PLD_IPv4 && blog_p->tx.info.bmap.PLD_IPv4)
    {
        if((blog_p->rx.tuple.saddr != blog_p->tx.tuple.saddr) ||
           (blog_p->rx.tuple.daddr != blog_p->tx.tuple.daddr) ||
           (blog_p->rx.tuple.ports != blog_p->tx.tuple.ports ) ||
           (blog_p->rx.tuple.tos != blog_p->tx.tuple.tos))
        {
            skip = 0;
        }
    }
    else if(blog_p->rx.info.bmap.PLD_IPv6 && blog_p->tx.info.bmap.PLD_IPv6)
    {
        if(blog_p->rx.info.bmap.NPT6)
        {
            skip = 0;
        }
    }
    return skip;
}
#else
#define crossbow_ucast_spu_skip_cmdlst(_x) 0
#endif

int crossbow_ucast_activate(Blog_t *blog_p, crossbow_flow_key_t *flow_key_p,
                            BCM_HwAccelPrepend_t *prepend_p)
{
    crossbow_classifier_flow_t flow;
    crossbow_rsb_flow_tuple_info_t flow_info;
    crossbow_cmdlist_t cmdlist;
    void *buffer_p = NULL;
    int cmdlist_data_length = 0;
    int cmdlist_length = 0;
    int tx_adjust = 0;
    int ret;

    if((FLOW_LKUP_PROTO(blog_p) != IPPROTO_UDP) &&
       (FLOW_LKUP_PROTO(blog_p) != IPPROTO_TCP) &&
       (FLOW_LKUP_PROTO(blog_p) != IPPROTO_IPV6) &&
       (FLOW_LKUP_PROTO(blog_p) != IPPROTO_IPIP) &&
       (FLOW_LKUP_PROTO(blog_p) != IPPROTO_GRE) &&
       (FLOW_LKUP_PROTO(blog_p) != IPPROTO_ESP))
    {
        __logInfo("Flow Type proto<%d> is not supported", FLOW_LKUP_PROTO(blog_p));

        ret = CROSSBOW_CLASSIFIER_ERROR_INVALID;

        goto abort_activate;
    }

    ret = crossbow_ucast_common_flow_set(blog_p, &flow,
                                         CROSSBOW_RSB_FLOW_TYPE_UCAST_L3,
                                         &flow_info);
    if(ret)
    {
        __logInfo("Could not crossbow_ucast_common_flow_set");

        goto abort_activate;
    }

    ret = crossbow_ucast_flow_l3_set(blog_p, &flow, &flow_info);
    if(ret)
    {
        __logInfo("Could not crossbow_ucast_flow_l3_set");

        goto abort_activate;
    }

    if((!blog_p->is_tunnel) && (crossbow_ucast_spu_skip_cmdlst(blog_p) == 0))
    {
        cmdlist_brcm_tag_t brcm_tag;

        ret = crossbow_ucast_brcm_tag_get(&flow, &brcm_tag);
        if(ret)
        {
            __logInfo("Could not crossbow_ucast_brcm_tag_get");

            goto abort_activate;
        }

        cmdlist_init(cmdlist.u32, CMDLIST_CMD_LIST_SIZE_MAX, 0);

        ret = cmdlist_ucast_create(blog_p, CMDLIST_CMD_TARGET_SRAM,
                                   prepend_p, &buffer_p, brcm_tag, &tx_adjust);
        if(ret)
        {
            __logInfo("Could not cmdlist_create");

            goto abort_activate;
        }
        cmdlist_length = cmdlist_get_length(&cmdlist_data_length);

#if defined(CONFIG_BCM_UBUS_SPU_OFFLOAD)
	if(CROSSBOW_TX_SPU_US(blog_p))
            flow.context.ucast.fwd.uspu.pkt_mod = 1;
#endif
    }
    else
    {
        /* if it's outer tunnel flow or specific IPsec US offload flows, there is no cmdlist */
        cmdlist_length = 0;
    }

    __debug("cmdlist_length = %u, data_length = %u\n", cmdlist_length, cmdlist_data_length);
    if(cmdlist_length)
    {
        __dump_cmdlist(cmdlist.u32);
    }

    ret = crossbow_classifier_flow_create(&flow, &flow_info, cmdlist.u32,
                                          cmdlist_length, flow_key_p);

    if(ret)
    {
        __logInfo("Could not crossbow_classifier_flow_create");

        goto abort_activate;
    }

    return 0;

abort_activate:

    return ret;
}

int crossbow_ucast_deactivate(crossbow_flow_key_t flow_key)
{
    crossbow_classifier_flow_t flow;
    int ret;

    ret = crossbow_classifier_flow_get(flow_key, &flow);
    if(ret)
    {
        __logError("Could not crossbow_classifier_flow_get (flow_key 0x%08X)",
                   flow_key.u32);
        return ret;
    }

    ret = crossbow_classifier_flow_delete(flow_key);
    if(ret)
    {
        __logError("Could not crossbow_classifier_flow_delete (flow_key 0x%08X)",
                   flow_key.u32);
        return ret;
    }

    return 0;
}
