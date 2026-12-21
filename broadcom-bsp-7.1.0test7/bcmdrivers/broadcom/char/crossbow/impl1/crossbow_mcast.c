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
* File Name  : crossbow_mcast.c
*
* Description: Translation of Multicast Blogs into Multicast Crossbow Flows.
*
*******************************************************************************
*/
#include <linux/module.h>
#include <linux/bcm_log.h>
#include <linux/blog.h>
#include "pktHdr.h"
#include <linux/bcm_skb_defines.h>

#include "crossbow_driver.h"
#include "crossbow_socket.h"
#include "crossbow_rsb.h"
#define CC_CROSSBOW_PARSER_CONFIG_DEFAULTS
#include "crossbow_parser_defs.h"
#include "crossbow_parser.h"
#include "crossbow_classifier.h"
#include "crossbow_blog.h"
#include "crossbow_driver.h"
#include "bcm_crossbow.h"

#include "cmdlist_api.h"

#if (CONFIG_BCM_MAX_MCAST_CLIENTS_PER_GROUP > CROSSBOW_FLOW_MCAST_CLIENTS_MAX)
#error "CONFIG_BCM_MAX_MCAST_CLIENTS_PER_GROUP > CROSSBOW_FLOW_MCAST_CLIENTS_MAX"
#endif

/*******************************************************************************
 *
 * Local Functions
 *
 *******************************************************************************/

static int crossbow_mcast_flow_tuple_set(Blog_t *blog_p, crossbow_classifier_flow_t *flow_p,
                                         crossbow_rsb_flow_tuple_info_t *flow_info_p)
{
    crossbow_rsb_flow_mcast_t *mcast_p = &flow_p->tuple.mcast;
    crossbow_natc_context_t *context_p = &flow_p->context;
    int vlan_id;

    mcast_p->header.valid = 1;
    mcast_p->header.flow_type = CROSSBOW_RSB_FLOW_TYPE_MCAST;

    if(CROSSBOW_RX_ENET(blog_p))
    {
        mcast_p->header.ingress_phy = CROSSBOW_RSB_PHY_ENET;
        mcast_p->header.ingress_port = blog_p->rx.info.channel;

        if(CROSSBOW_RX_ENET_WAN(blog_p))
        {
            context_p->ingress_wan = 1;
        }
    }
    else if(CROSSBOW_RX_WLAN(blog_p))
    {
        mcast_p->header.ingress_phy = CROSSBOW_RSB_PHY_ACQ;
        mcast_p->header.ingress_port = crossbow_ucast_wlan_ingress_port(blog_p);
    }
    else if(blog_p->rx.info.phyHdrType == BLOG_GENPHY)
    {
        mcast_p->header.ingress_phy = CROSSBOW_RSB_PHY_ACQ;
        mcast_p->header.ingress_port = CROSSBOW_SOCKET_ID_GDX;
    }
    else
    {
        __logError("Invalid Multicast Source PHY: %d", blog_p->rx.info.phyHdrType);

        return CROSSBOW_CLASSIFIER_ERROR_INVALID;
    }

    if(blog_p->client_id >= CROSSBOW_FLOW_MCAST_BITMAP_SIZE)
    {
        __logError("Invalid Client ID: %d, max %d",
                   blog_p->client_id, CROSSBOW_FLOW_MCAST_BITMAP_SIZE);

        return CROSSBOW_CLASSIFIER_ERROR_INVALID;
    }

    mcast_p->client_id = blog_p->client_id;

    mcast_p->ip_protocol = blog_p->key.protocol;

    mcast_p->ip_tos = blog_get_tos(blog_p, BLOG_DIR_RX_TOS);

    if(blog_p->rx.info.bmap.PLD_IPv6)
    {
        crossbow_parser_crc32(&mcast_p->ip_src_addr,
                              blog_p->tupleV6.saddr.p8,
                              BLOG_IPV6_ADDR_LEN);

        crossbow_parser_crc32(&mcast_p->ip_dst_addr,
                              blog_p->tupleV6.daddr.p8,
                              BLOG_IPV6_ADDR_LEN);

        flow_info_p->l3.is_ipv6 = 1;

        memcpy(flow_info_p->l3.ipv6.src_addr.u8, blog_p->tupleV6.saddr.p8, BLOG_IPV6_ADDR_LEN);
        memcpy(flow_info_p->l3.ipv6.dst_addr.u8, blog_p->tupleV6.daddr.p8, BLOG_IPV6_ADDR_LEN);
    }
    else
    {
        mcast_p->ip_src_addr = ntohl(blog_p->rx.tuple.saddr);

        mcast_p->ip_dst_addr = ntohl(blog_p->rx.tuple.daddr);

        memset(flow_info_p, 0, sizeof(crossbow_rsb_flow_tuple_info_t));
    }

    mcast_p->nbr_of_vlans = blog_p->vtag_num;

    if(blog_p->vtag_num >= 1)
    {
        vlan_id = ntohl(blog_p->vtag[0]);
        mcast_p->outer_vlan_id = vlan_id & 0xFFF;
    }

    if(blog_p->vtag_num >= 2)
    {
        vlan_id = ntohl(blog_p->vtag[1]);
        mcast_p->inner_vlan_id = vlan_id & 0xFFF;
    }

    return 0;
}

static int crossbow_mcast_flow_context_set(Blog_t *blog_p, crossbow_classifier_flow_t *flow_p,
                                           crossbow_cmdlist_t *cmdlist_p, int *cmdlist_length_p)
{
    crossbow_natc_context_t *context_p = &flow_p->context;
    crossbow_wq_fwd_t *fwd_p = &context_p->ucast.fwd;
    crossbow_wq_fwd_wlan_t *wlan_p = &context_p->ucast.fwd.wlan;
    cmdlist_brcm_tag_t brcm_tag;
    void *buffer_p = NULL;
    int cmdlist_data_length;
    int tx_adjust;
    uint8_t is_routed;
    int ret;

    if(BLOG_MCAST_MASTER_CLIENT_ID == blog_p->client_id)
    {
        // Multicast Master Flow
        ret = blog_copy_mcast_client_bitmap(blog_p->group_bitmap_idx, 
                                            context_p->mcast.bitmap, 
                                            sizeof(context_p->mcast.bitmap)/4);

        if(ret)
        {
            __logError("Failed to copy mcast client bitmap");

            return CROSSBOW_CLASSIFIER_ERROR_INVALID;
        }

        context_p->rx_max_pktlen = blog_p->rx_max_pktlen;

        *cmdlist_length_p = 0;

        return 0;
    }

    // Multicast Client Flow

    if(BLOG_WLANPHY == blog_p->tx.info.phyHdrType)
    {
        if(blog_p->wfd.mcast.is_wmf_enabled ||
           !blog_p->wfd.mcast.is_wfd)
        {
            int egress_port;

            context_p->egress_phy = CROSSBOW_EGRESS_PHY_WLAN;

            if((ret = crossbow_ucast_wlan_egress_port(blog_p, &egress_port)))
            {
                return ret;
            }

            context_p->egress_port = egress_port;

            ret = crossbow_ucast_wlan_egress_queue(blog_p, flow_p);
            if(ret)
            {
                return ret;
            }

            __debug("MCAST WLAN Client: WMF Enabled\n");
        }
        else
        {
            __logInfo("WLAN Multicast Client\n");

            if(blog_p->wfd.mcast.wfd_idx >= CROSSBOW_FLOW_WLAN_PORTS_MAX)
            {
                __logError("Invalid wfd_idx %d (max %d)",
                           blog_p->wfd.mcast.wfd_idx, CROSSBOW_FLOW_WLAN_PORTS_MAX);

                return CROSSBOW_CLASSIFIER_ERROR_INVALID;
            }

            /* coverity[result_independent_of_operands] */
            if(blog_p->wfd.mcast.wfd_prio >= CROSSBOW_FLOW_WLAN_QUEUES_MAX)
            {
                __logError("Invalid wfd_prio %d (max %d)",
                           blog_p->wfd.mcast.wfd_prio, CROSSBOW_FLOW_WLAN_QUEUES_MAX);

                return CROSSBOW_CLASSIFIER_ERROR_INVALID;
            }

            /* coverity[result_independent_of_operands] */
            if(blog_p->wfd.mcast.ssid >= CROSSBOW_FLOW_WLAN_SSID_MAX)
            {
                __logError("SSID %d exceeds the maximum number of SSIDs (%d)",
                           blog_p->wfd.mcast.ssid, CROSSBOW_FLOW_WLAN_SSID_MAX);

                return CROSSBOW_CLASSIFIER_ERROR_INVALID;
            }

            context_p->egress_phy = CROSSBOW_EGRESS_PHY_WLAN;

            context_p->egress_port = blog_p->wfd.mcast.wfd_idx;

            fwd_p->dst_queue_id = ((blog_p->wfd.mcast.wfd_idx * 2) +
                                   blog_p->wfd.mcast.wfd_prio);

            wlan_p->wfd.u32 = 0;
            wlan_p->wfd.mcast.wl_prio = blog_bcmmark_get_q_prio(blog_p);
            wlan_p->wfd.mcast.ssid_vector = (1 << blog_p->wfd.mcast.ssid);

            __debug("MCAST WLAN Client: WMF Disabled\n");
        }
    }
    else if(BLOG_GENPHY == blog_p->tx.info.phyHdrType)
    {
        context_p->egress_phy = CROSSBOW_EGRESS_PHY_GDX;
        context_p->egress_port = CROSSBOW_SOCKET_ID_GDX;
        fwd_p->dst_queue_id = blog_p->gdx.gdx_prio;
        context_p->ucast.fwd.user_value = blog_p->gdx.gdx_ifid;

        // FIXME ?
        // blog_p->gdx.is_gdx_tx
    }
    else if(CROSSBOW_TX_ENET(blog_p))
    {
        crossbow_wq_fwd_t *fwd_p = &context_p->ucast.fwd;

        if(CROSSBOW_TX_ENET_WAN(blog_p))
        {
            context_p->egress_phy = CROSSBOW_EGRESS_PHY_ENET_WAN;
        }
        else
        {
            context_p->egress_phy = CROSSBOW_EGRESS_PHY_ENET_LAN;
        }

        context_p->egress_port = blog_p->tx.info.channel;

        fwd_p->dst_queue_id = blog_bcmmark_get_q_prio(blog_p);

        __logInfo("Ethernet Multicast Client\n");
    }
    else
    {
        __logError("Invalid Multicast Egress Type");

        return CROSSBOW_CLASSIFIER_ERROR_INVALID;
    }

    if(blog_bcmmark_get_sq_en_mark(blog_p))
    {
        context_p->dpi_queue = blog_bcmmark_get_sq_id_mark(blog_p);
    }
    else
    {
        context_p->dpi_queue = CROSSBOW_DPI_BYPASS_QUEUE;
    }

    context_p->rx_max_pktlen = blog_p->rx_max_pktlen;

    ret = crossbow_ucast_brcm_tag_get(flow_p, &brcm_tag);
    if(ret)
    {
        __logError("Could not crossbow_ucast_brcm_tag_get");

        return CROSSBOW_CLASSIFIER_ERROR_INVALID;
    }

    /*
     * Create L2/L3 Command List
     */

    __debug("\n*** Command List ***\n\n");

    cmdlist_init(cmdlist_p->u32, CMDLIST_CMD_LIST_SIZE_MAX, 0);

    ret = cmdlist_ucast_create(blog_p, CMDLIST_CMD_TARGET_SRAM,
                               NULL, &buffer_p, brcm_tag, &tx_adjust);
    if(ret)
    {
        __logInfo("Could not cmdlist_ucast_create");

        return CROSSBOW_CLASSIFIER_ERROR_INVALID;
    }

    *cmdlist_length_p = cmdlist_get_length(&cmdlist_data_length);

    __debug("cmdlist_length = %u, data_length = %u\n", *cmdlist_length_p, cmdlist_data_length);
    if(*cmdlist_length_p)
    {
        __dump_cmdlist(cmdlist_p->u32);
    }

    context_p->is_routed = is_routed;

    return 0;
}

int crossbow_mcast_activate(Blog_t *blog_p, crossbow_flow_key_t *flow_key_p)
{
    crossbow_classifier_flow_t flow;
    crossbow_rsb_flow_tuple_info_t flow_info;
    crossbow_cmdlist_t cmdlist;
    int cmdlist_length;
    int ret;

    BCM_ASSERT(blog_p != BLOG_NULL);

    __logInfo("ACTIVATE");

    if((blog_p->key.protocol != IPPROTO_UDP) &&
       (blog_p->key.protocol != IPPROTO_TCP) &&
       (blog_p->key.protocol != IPPROTO_IPV6) &&
       (blog_p->key.protocol != IPPROTO_IPIP))
    {
        __logInfo("Flow Type proto<%d> is not supported", blog_p->key.protocol);

        return CROSSBOW_CLASSIFIER_ERROR_INVALID;
    }

    if(!CROSSBOW_PARSER_IS_MCAST_IPV4(ntohl(blog_p->rx.tuple.daddr))
       && !CROSSBOW_PARSER_IS_MCAST_IPV6(blog_p->tupleV6.daddr.p8[0]))
    {
        __logError("Not IPv4 or IPv6 Multicast : %pI4, %pI6",
                   &blog_p->rx.tuple.daddr, blog_p->tupleV6.daddr.p8);

        return CROSSBOW_CLASSIFIER_ERROR_INVALID;
    }

    if(blog_p->rx.info.channel == 0xFF)
    {
        __logInfo("LAN to LAN Multicast acceleration is not supported\n");

        return CROSSBOW_CLASSIFIER_ERROR_INVALID;
    }

    __debug("\n%s: ************** Multicast Flow **************\n\n", __FUNCTION__);

    memset(&flow, 0, sizeof(crossbow_classifier_flow_t));
    flow.context.ucast.fwd.policer_id = CROSSBOW_POLICER_ID_INVALID;

    ret = crossbow_mcast_flow_tuple_set(blog_p, &flow, &flow_info);
    if(ret)
    {
        __logError("Could not crossbow_mcast_flow_tuple_set");

        return ret;
    }

    ret = crossbow_mcast_flow_context_set(blog_p, &flow, &cmdlist, &cmdlist_length);
    if(ret)
    {
        __logError("Could not crossbow_mcast_flow_context_set");

        return ret;
    }

    /* Create new Flow */

    ret = crossbow_classifier_flow_create(&flow, &flow_info, cmdlist.u32,
                                          cmdlist_length, flow_key_p);
    if(ret)
    {
        __logInfo("Could not crossbow_classifier_flow_create");

        return ret;
    }

    return 0;
}

int crossbow_mcast_deactivate(crossbow_flow_key_t flow_key)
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
