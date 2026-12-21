/*
<:copyright-BRCM:2017:proprietary:standard

   Copyright (c) 2017 Broadcom 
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
* File Name  : archer_ucast_l2.c
*
* Description: Translation of Unicast Blogs into L2 Unicast Archer Flows.
*
*******************************************************************************
*/
#include <linux/module.h>
#include <linux/bcm_log.h>
#include <linux/blog.h>
#include "pktHdr.h"

#include "sysport_rsb.h"
#define CC_SYSPORT_PARSER_CONFIG_DEFAULTS
#include "sysport_parser.h"
#include "sysport_classifier.h"
#include "sysport_driver.h"

#include "archer.h"
#include "archer_driver.h"

#if IS_ENABLED(CONFIG_BCM_FPI)
#include "archer_fpi.h"
#endif

#include "cmdlist_api.h"

#if defined(CC_SYSPORT_PARSER_V2)
#if (SYSPORT_PARSER_CONFIG_UCAST_L2_TOS_UNKNOWN != SYSPORT_CLASSIFIER_UCAST_L2_IP_TOS_UNKNOWN)
#error "SYSPORT_PARSER_CONFIG_UCAST_L2_TOS_UNKNOWN != SYSPORT_CLASSIFIER_UCAST_L2_IP_TOS_UNKNOWN"
#endif
#endif

#if IS_ENABLED(CONFIG_BCM_FPI)

static int archer_ucast_l2_vlan_tag_crc32(int nbr_of_vlans, BlogVlanHdr_t *vlan_header_p,
                                          uint32_t *vlan_tag_crc32_p)
{
    *vlan_tag_crc32_p = 0;

    return 0;
}

#else /* !CONFIG_BCM_FPI */

static int archer_ucast_l2_vlan_tag_crc32(int nbr_of_vlans, BlogVlanHdr_t *vlan_header_p,
                                          uint32_t *vlan_tag_crc32_p)
{
    if(nbr_of_vlans > SYSPORT_RSB_VLAN_TAGS_MAX)
    {
        __logError("Too many VLAN Tags");

        return SYSPORT_CLASSIFIER_ERROR_INVALID;
    }

    if(nbr_of_vlans)
    {
        BlogVlanHdr_t vlan_buffer[SYSPORT_RSB_VLAN_TAGS_MAX];
        BlogVlanHdr_t vlan_mask;
        int nbr_of_vlans_crc32 = 0;
        int i;

        vlan_mask.tpid = 0xFFFF;
        vlan_mask.tci.pbits = 0x7 * SYSPORT_PARSER_CONFIG_PCP_ENABLE;
        vlan_mask.tci.dei = 0x1 * SYSPORT_PARSER_CONFIG_DEI_ENABLE;
        vlan_mask.tci.vid = 0xFFF;

        vlan_mask.u16[0] = ntohs(vlan_mask.u16[0]);
        vlan_mask.u16[1] = ntohs(vlan_mask.u16[1]);

        for(i=0; i<nbr_of_vlans; ++i)
        {
            if(i < SYSPORT_PARSER_CONFIG_UCAST_L2_VLAN_MAX)
            {
                BlogVlanHdr_t vlan_header = { .u32[0] = vlan_header_p[i].u32[0] };

                vlan_buffer[i].u32[0] = vlan_mask.u32[0] & vlan_header.u32[0];

                __debug("vlan_mask 0x%08X & vlan_header 0x%08X = vlan_buffer 0x%08X\n",
                        vlan_mask.u32[0], vlan_header.u32[0], vlan_buffer[i].u32[0]);

                nbr_of_vlans_crc32++;
            }
            else if(SYSPORT_PARSER_CONFIG_UCAST_L2_VLAN_CALC_MODE)
            {
                vlan_buffer[i].u32[0] = 0;

                nbr_of_vlans_crc32++;
            }
        }

        sysport_parser_crc32(vlan_tag_crc32_p, vlan_buffer,
                             (nbr_of_vlans_crc32 * sizeof(BlogVlanHdr_t)));
    }
    else
    {
        *vlan_tag_crc32_p = 0;
    }

    return 0;
}

#endif /* CONFIG_BCM_FPI */

static int archer_ucast_l2_flow_set(Blog_t *blog_p, sysport_classifier_flow_t *flow_p,
                                    sysport_rsb_flow_tuple_info_t *flow_info_p,
                                    sysport_classifier_rsb_overwrite_t *rsb_overwrite_p)
{
    sysport_rsb_flow_ucast_l2_t *ucast_l2_p = &flow_p->tuple.ucast_l2;
    sysport_classifier_flow_context_t *context_p = &flow_p->context;
    uint32_t *vlan_p = blog_p->vtag;
    int ret;
#if IS_ENABLED(CONFIG_BCM_FPI)
    uint8_t tos = blog_get_l2_rx_tos(blog_p);
#else
    uint8_t tos = blog_get_tos(blog_p, BLOG_DIR_RX_TOS);
#endif
#if IS_ENABLED(CONFIG_BCM_CROSSBOW)
    int ethertype_id;
#endif

#if IS_ENABLED(CONFIG_BCM_FPI)
    if(blog_p->l2_ipv4 || blog_p->l2_ipv6)
    {
        ucast_l2_p->ip_tos = (tos & 0xFC) | (blog_p->vtag_num & 0x3);
    }
    else if(blog_p->vtag_num)
    {
        BlogVlanHdr_t *vlan_header_p = (BlogVlanHdr_t *)vlan_p;
        BlogVlanTci_t tci;

        tci.u16[0] = ntohs(vlan_header_p[0].tci.u16[0]);

        ucast_l2_p->ip_tos = (tci.pbits << 2) | (blog_p->vtag_num & 0x3);
    }
    else
    {
        ucast_l2_p->ip_tos = tos & 0xFC;
    }
#else /* !CONFIG_BCM_FPI */
    if(blog_p->l2_ipv4 || blog_p->l2_ipv6 ||
       blog_p->inner_l2_ipv4 || blog_p->inner_l2_ipv6)
    {
        ucast_l2_p->ip_tos = tos & SYSPORT_PARSER_CONFIG_UCAST_L2_TOS_MASK;
    }
    else if(tos == SYSPORT_CLASSIFIER_UCAST_L2_IP_TOS_UNKNOWN)
    {
        ucast_l2_p->ip_tos = SYSPORT_CLASSIFIER_UCAST_L2_IP_TOS_UNKNOWN;

#if !defined(CC_SYSPORT_PARSER_V2)
        rsb_overwrite_p->parser.ucast_l2.ip_tos = SYSPORT_PARSER_CONFIG_UCAST_L2_TOS_UNKNOWN;
#endif
    }
    else
    {
        __logError("Invalid blog_p->rx.tuple.tos 0x%02x", tos);

        return SYSPORT_CLASSIFIER_ERROR_INVALID;
    }
#endif /* CONFIG_BCM_FPI */

#if IS_ENABLED(CONFIG_BCM_CROSSBOW)
    if(crossbow_parser_elt_add(ntohs(blog_p->eth_type), &ethertype_id))
    {
        __debug("Could not crossbow_parser_elt_add");

        return SYSPORT_CLASSIFIER_ERROR_ETHERTYPE_FULL;
    }

    ucast_l2_p->ethertype_id = ethertype_id;
#else
    ucast_l2_p->ethertype = ntohs(blog_p->eth_type);
#endif

    ret = archer_ucast_l2_vlan_tag_crc32(blog_p->vtag_num, (BlogVlanHdr_t *)vlan_p,
                                         &ucast_l2_p->vlan_tag_crc32);
    if(ret)
    {
        return ret;
    }

    flow_info_p->l2.nbr_of_vlans = blog_p->vtag_num;

    if(blog_p->vtag_num)
    {
        memcpy(&flow_info_p->l2.vlan[0].u8, vlan_p, (blog_p->vtag_num * sizeof(BlogVlanHdr_t)));
    }

    if(blog_p->is_inner_flow)
    {
        context_p->is_inner_flow = 1;

#if !defined(CONFIG_BCM_CROSSBOW_FULL_OFFLOAD)
        rsb_overwrite_p->parser.ucast_l2.vlan_tag_crc32 = ucast_l2_p->vlan_tag_crc32;
#endif
        sysport_classifier_inner_flow_set(blog_p->tunnel.inner.flowid,
                                          blog_p->tunnel.inner.key,
                                          &ucast_l2_p->vlan_tag_crc32);

        if(blog_p->tunnel.match.protocol == IPPROTO_GRE)
        {
            sysport_parser_crc32(&ucast_l2_p->dst_mac_crc32, &blog_p->grerx.l2hdr[0],
                                 BLOG_ETH_ADDR_LEN);

            sysport_parser_crc32(&ucast_l2_p->src_mac_crc32, &blog_p->grerx.l2hdr[6],
                                 BLOG_ETH_ADDR_LEN);

            memcpy(flow_info_p->l2.dst_mac.u8, &blog_p->grerx.l2hdr[0], BLOG_ETH_ADDR_LEN);
            memcpy(flow_info_p->l2.src_mac.u8, &blog_p->grerx.l2hdr[6], BLOG_ETH_ADDR_LEN);
        }
        else if (RX_VXLAN(blog_p))
        {
            sysport_parser_crc32(&ucast_l2_p->dst_mac_crc32, &blog_p->rx.l2hdr[0],
                                 BLOG_ETH_ADDR_LEN);

            sysport_parser_crc32(&ucast_l2_p->src_mac_crc32, &blog_p->rx.l2hdr[6],
                                 BLOG_ETH_ADDR_LEN);

            memcpy(flow_info_p->l2.dst_mac.u8, &blog_p->rx.l2hdr[0], BLOG_ETH_ADDR_LEN);
            memcpy(flow_info_p->l2.src_mac.u8, &blog_p->rx.l2hdr[6], BLOG_ETH_ADDR_LEN);
        }
        else
        {
            __logInfo("Flow Type proto<%d> is not supported", blog_p->tunnel.match.protocol);

            return SYSPORT_CLASSIFIER_ERROR_INVALID;
        }
    }
    else
    {
        sysport_parser_crc32(&ucast_l2_p->dst_mac_crc32, &blog_p->rx.l2hdr[0],
                             BLOG_ETH_ADDR_LEN);

        sysport_parser_crc32(&ucast_l2_p->src_mac_crc32, &blog_p->rx.l2hdr[6],
                             BLOG_ETH_ADDR_LEN);

        memcpy(flow_info_p->l2.dst_mac.u8, &blog_p->rx.l2hdr[0], BLOG_ETH_ADDR_LEN);
        memcpy(flow_info_p->l2.src_mac.u8, &blog_p->rx.l2hdr[6], BLOG_ETH_ADDR_LEN);

#if !IS_ENABLED(CONFIG_BCM_FPI)
        if(blog_p->is_tunnel)
        {
            __logInfo("Tunnel outer flow as a L2 flow, not supported");

            return SYSPORT_CLASSIFIER_ERROR_INVALID;
        }
#endif
    }

#if IS_ENABLED(CONFIG_BCM_FPI)
    if (blog_p->is_tunnel)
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
                context_p->is_tunnel, context_p->is_inner_flow, context_p->tunnel.flowid,
                context_p->tunnel.key_mask, context_p->tunnel.key_offset,
                context_p->tunnel.inner_pkt_offset, context_p->tunnel.is_inner_hdr_l3);
    }
#endif

    if(!blog_p->is_tunnel)
    {
#if IS_ENABLED(CONFIG_BCM_CROSSBOW)
        ucast_l2_p->tcp_pure_ack = blog_p->key.tcp_pure_ack;
#else
        context_p->tcp_pure_ack = blog_p->key.tcp_pure_ack;
#endif
    }

    context_p->rx_max_pktlen = blog_p->rx_max_pktlen;

    __debug("Dst MAC <%02x:%02x:%02x:%02x:%02x:%02x>\n", 
            flow_info_p->l2.dst_mac.u8[0], flow_info_p->l2.dst_mac.u8[1],
            flow_info_p->l2.dst_mac.u8[2], flow_info_p->l2.dst_mac.u8[3],
            flow_info_p->l2.dst_mac.u8[4], flow_info_p->l2.dst_mac.u8[5]);
    __debug("Src MAC <%02x:%02x:%02x:%02x:%02x:%02x>\n", 
            flow_info_p->l2.src_mac.u8[0], flow_info_p->l2.src_mac.u8[1],
            flow_info_p->l2.src_mac.u8[2], flow_info_p->l2.src_mac.u8[3],
            flow_info_p->l2.src_mac.u8[4], flow_info_p->l2.src_mac.u8[5]);
    __debug("vtag_num = %u, vtag[0] = 0x%08x, vtag[1] = 0x%08x, "
            "eth_type = 0x%04x tos= 0x%02x\n", 
            blog_p->vtag_num, ntohl(blog_p->vtag[0]), ntohl(blog_p->vtag[1]),
            ntohs(blog_p->eth_type), tos);
    __debug("\n");

    return 0;
}

int archer_ucast_l2_activate(Blog_t *blog_p, sysport_flow_key_t *flow_key_p,
                             BCM_HwAccelPrepend_t *prepend_p)
{
    sysport_classifier_flow_t flow;
    sysport_rsb_flow_tuple_info_t flow_info;
    sysport_classifier_rsb_overwrite_t rsb_overwrite;
    sysport_cmdlist_table_t cmdlist;
    cmdlist_brcm_tag_t brcm_tag;
    void *buffer_p = NULL;
    int cmdlist_data_length = 0;
    int cmdlist_length = 0;
    int tx_adjust = 0;
    int ret;

    sysport_classifier_rsb_overwrite_init(&rsb_overwrite);

    ret = archer_ucast_common_flow_set(blog_p, &flow,
                                       SYSPORT_RSB_FLOW_TYPE_UCAST_L2,
                                       &flow_info, &rsb_overwrite);
#if IS_ENABLED(CONFIG_BCM_CROSSBOW)
    flow.tuple.ucast_l2.ethertype_id = CROSSBOW_PARSER_ELT_CAM_INDEX_INVALID;
#endif
    if(ret)
    {
        __logInfo("Could not archer_ucast_common_flow_set");

        goto abort_activate;
    }

    ret = archer_ucast_l2_flow_set(blog_p, &flow, &flow_info, &rsb_overwrite);
    if(ret)
    {
        __logInfo("Could not archer_ucast_l2_flow_set");

        goto abort_activate;
    }

    ret = archer_ucast_brcm_tag_get(&flow, &brcm_tag);
    if(ret)
    {
        __logInfo("Could not archer_ucast_brcm_tag_get");

        goto abort_activate;
    }

    if(!blog_p->is_tunnel)
    {
        cmdlist_init(cmdlist.cmdlist, CMDLIST_CMD_LIST_SIZE_MAX, 0);

        ret = cmdlist_l2_ucast_create(blog_p, CMDLIST_CMD_TARGET_SRAM,
                                      prepend_p, &buffer_p, brcm_tag, &tx_adjust);
        if(ret)
        {
            __logInfo("Could not cmdlist_l2_ucast_create");

            goto abort_activate;
        }

        cmdlist_length = cmdlist_get_length(&cmdlist_data_length);
    }
    else
    {
        /* when egress phy is crypto, cmdlist is reserved for storage.
         * if it's outer tunnel flow, there is no cmdlist */
        cmdlist_length = 0;
    }

    __debug("cmdlist_length = %u, data_length = %u\n", cmdlist_length, cmdlist_data_length);
    if(cmdlist_length)
    {
        __dump_cmdlist(cmdlist.cmdlist);
    }

    ret = sysport_classifier_flow_create(&flow, &flow_info, cmdlist.cmdlist,
                                         cmdlist_length, flow_key_p, &rsb_overwrite);
    if(ret)
    {
        __logInfo("Could not sysport_classifier_flow_create");

        goto abort_activate;
    }

    return 0;

abort_activate:
#if IS_ENABLED(CONFIG_BCM_CROSSBOW)
    if(flow.tuple.ucast_l2.ethertype_id != CROSSBOW_PARSER_ELT_CAM_INDEX_INVALID)
    {
        crossbow_parser_elt_delete(flow.tuple.ucast_l2.ethertype_id);
    }
#endif
    return ret;
}

int archer_ucast_l2_deactivate(sysport_flow_key_t flow_key)
{
    int ret;
#if IS_ENABLED(CONFIG_BCM_CROSSBOW)
    sysport_classifier_flow_t flow;

    ret = sysport_classifier_flow_get(flow_key, &flow);
    if(ret)
    {
        __logError("Could not sysport_classifier_flow_get (flow_key 0x%08X)",
                   flow_key.u32);
        return ret;
    }

    ret = crossbow_parser_elt_delete(flow.tuple.ucast_l2.ethertype_id);
    if(ret)
    {
        __logError("Could not crossbow_parser_elt_delete (flow_key 0x%08X)",
                   flow_key.u32);

        return SYSPORT_CLASSIFIER_ERROR_INVALID;
    }
#endif

    ret = sysport_classifier_flow_delete(flow_key);
    if(ret)
    {
        __logError("Could not sysport_classifier_flow_delete (flow_key 0x%08X)",
                   flow_key.u32);
        return ret;
    }

    return 0;
}
