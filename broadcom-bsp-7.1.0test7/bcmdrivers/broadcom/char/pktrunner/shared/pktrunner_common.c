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

#include "pktrunner_shared_arch.h"
#include <rdpa_mw_blog_parse.h>

#include <rdpa_api.h>
#include "pktrunner_common.h"
#include <bcm_util_func.h>
#include "board.h"

#if defined(CONFIG_BCM_SPU_HW_OFFLOAD)
#include "bcmspumsg.h"
#endif

#if defined(PKTRUNNER_TC_INGRESS_CONFIG)
#include <bcm_tc.h>
#endif

bdmf_object_handle system_obj;
static bdmf_boolean pbit_key_mode_enabled_g;

void pktrunner_build_wlan_result(Blog_t *blog_p, rdpa_ip_flow_result_t *ip_flow_result)
{
#if defined(CONFIG_BCM_DSL_XRDP) || defined(BCM_DSL_XRDP) || \
    defined(RDP_UFC)
    /* queue_id not used for WLAN */
    ip_flow_result->queue_id = 0;
#else /* CONFIG_BCM_PON_XRDP */
    char port_name[IFNAMSIZ] = "";
#endif

    __logDebug("Blog info: is_tx_hw_acc_en %d (need accel), is_wfd %d, "
               "is_chain %d\n", blog_p->wfd.nic_ucast.is_tx_hw_acc_en,
               blog_p->wfd.nic_ucast.is_wfd, blog_p->wfd.nic_ucast.is_chain);

    /* is_wfd is shared between all unions so it could be filled in one place */
    ip_flow_result->wfd.nic_ucast.is_wfd = blog_p->wfd.nic_ucast.is_wfd;

    if (blog_p->wfd.nic_ucast.is_wfd)
    {
        /* is_chain, is_wmf_enabled, wfd_idx, and wfd_prio are shared between
         * all unions in the same location, so it could be filled in one place */
        ip_flow_result->wfd.nic_ucast.is_chain = blog_p->wfd.nic_ucast.is_chain;
        ip_flow_result->wfd.nic_ucast.wfd_idx = blog_p->wfd.nic_ucast.wfd_idx;
        ip_flow_result->wfd.nic_ucast.wfd_prio = blog_p->wfd.nic_ucast.wfd_prio;

        /* default is_wmf_enabled = 1, but clear it in multicast +
         * blog_p->is_wmf_enable == 0 case. */
        ip_flow_result->wfd.mcast.is_wmf_enabled = 1;

        if (blog_p->rx.multicast && !blog_p->wfd.nic_ucast.is_wmf_enabled)
        {
            ip_flow_result->wfd.mcast.ssid = blog_p->wfd.mcast.ssid;
#if defined(CONFIG_BCM_DSL_XRDP) || defined(BCM_DSL_XRDP) || \
    defined(RDP_UFC)
            __logDebug("WFD Multicast, wfd_prio %d, wfd_idx %d, ssid %d\n",
                       blog_p->wfd.mcast.wfd_prio, blog_p->wfd.mcast.wfd_idx,
                       blog_p->wfd.mcast.ssid);

#else /* CONFIG_BCM_PON_XRDP */
            /* port_egress_obj is NULL for master flow */
            if (ip_flow_result->port_egress_obj)
            {
                rdpa_port_name_get(ip_flow_result->port_egress_obj, port_name, IFNAMSIZ);
            }
            ip_flow_result->wfd.mcast.ssid = blog_p->wfd.mcast.ssid;
            __logDebug("WFD Multicast, wfd_prio<%d>, wfd_ssid<%d(%d)>, "
                       "wfd_idx %d, result port %s<radio>, skb_tx_prio<%d>\n",
                       blog_p->wfd.mcast.wfd_prio, blog_p->wfd.mcast.ssid,
                       ip_flow_result->ssid, blog_p->wfd.mcast.wfd_idx,
                       port_name,
                       (int)blog_bcmmark_get_q_prio(blog_p));

            ip_flow_result->wfd.mcast.wfd_prio = blog_bcmmark_get_q_prio(blog_p);
#endif
            ip_flow_result->wfd.nic_ucast.is_wmf_enabled = 0;
        }
        else if (blog_p->wfd.nic_ucast.is_chain)
        {
            __logDebug("WFD Chain info: wfd_prio %d, wfd_idx %d, priority %d, "
                       "chain_idx %d\n", blog_p->wfd.nic_ucast.wfd_prio,
                       blog_p->wfd.nic_ucast.wfd_idx, blog_p->wfd.nic_ucast.priority,
                       blog_p->wfd.nic_ucast.chain_idx);
            ip_flow_result->wfd.nic_ucast.priority = blog_p->wfd.nic_ucast.priority;
            ip_flow_result->wfd.nic_ucast.chain_idx = blog_p->wfd.nic_ucast.chain_idx;
#if defined(CONFIG_BCM_PON_XRDP) || defined(BCM_PON_XRDP)
            ip_flow_result->queue_id = blog_p->wfd.nic_ucast.wfd_idx;
#endif
        }
        else
        {
            __logDebug("WFD DHD info: wfd_prio %d, wfd_idx %d, priority %d, "
                       "ssid %d, flowring_idx %d, is_l4s %d\n", blog_p->wfd.dhd_ucast.wfd_prio,
                       blog_p->wfd.dhd_ucast.wfd_idx, blog_p->wfd.dhd_ucast.priority,
                       blog_p->wfd.dhd_ucast.ssid, blog_p->wfd.dhd_ucast.flowring_idx,
                       blog_p->wfd.dhd_ucast.is_l4s);
            ip_flow_result->wfd.dhd_ucast.ssid = blog_p->wfd.dhd_ucast.ssid;
            ip_flow_result->wfd.dhd_ucast.priority = blog_p->wfd.dhd_ucast.priority;
            ip_flow_result->wfd.dhd_ucast.flowring_idx = blog_p->wfd.dhd_ucast.flowring_idx;
            ip_flow_result->wfd.dhd_ucast.is_l4s = blog_p->wfd.dhd_ucast.is_l4s;
#if defined(CONFIG_BCM_PON_XRDP) || defined(BCM_PON_XRDP)
            ip_flow_result->queue_id = blog_p->wfd.dhd_ucast.wfd_idx;
#endif
        }
    }
    else
    {
        __logDebug("DHD offload info: radio_idx %d, priority %d, ssid %d, "
                   "flowring_idx %d, is_l4s %d\n", blog_p->rnr.radio_idx,
                   blog_p->rnr.priority, blog_p->rnr.ssid, blog_p->rnr.flowring_idx,
                   blog_p->rnr.is_l4s);
#if defined(CONFIG_BCM_PON_XRDP) || defined(BCM_PON_XRDP)
        ip_flow_result->queue_id = blog_p->rnr.priority;
#endif
        ip_flow_result->rnr.radio_idx = blog_p->rnr.radio_idx;
        ip_flow_result->rnr.priority = blog_p->rnr.priority;
        ip_flow_result->rnr.ssid = blog_p->rnr.ssid;
        ip_flow_result->rnr.flowring_idx = blog_p->rnr.flowring_idx;
        ip_flow_result->rnr.flow_prio =  blog_p->rnr.flow_prio;
        ip_flow_result->rnr.is_l4s = blog_p->rnr.is_l4s;
    }
}

#if defined(CONFIG_RUNNER_GDX_SUPPORT)
void pktrunner_build_gdx_result(Blog_t *blog_p, rdpa_ip_flow_result_t *ip_flow_result)
{
    __logDebug("Blog info: is_gdx_tx %d, gdx_idx %d gdx_prio %d gdx_ifid %d\n", 
        blog_p->gdx.is_gdx_tx, blog_p->gdx.gdx_idx, blog_p->gdx.gdx_prio, blog_p->gdx.gdx_ifid);

    ip_flow_result->queue_id = 0;
    ip_flow_result->is_gdx_tx = blog_p->gdx.is_gdx_tx;
    ip_flow_result->gdx_prio = blog_p->gdx.gdx_prio;
    ip_flow_result->gdx_ctx_data = blog_p->gdx.gdx_ifid;
}
#endif

int pktrunner_blog_parse_mcast_group(Blog_t *blog_p, int is_l2, int include_vid, rdpa_iptv_channel_key_t *key)
{
    uint32_t vlan_id;

    if (is_l2)
    {
        uint32_t is_host = 0; 

        if (blog_p->rx.info.bmap.PLD_IPv4)
        {
            is_host = blog_p->rx.tuple.daddr & htonl(0xff000000);

            if (is_host == 0)
            {
                uint32_t daddr = htonl(blog_p->rx.tuple.daddr);
				
                key->mcast_group.mac.b[0] = 0x1;         
                key->mcast_group.mac.b[1] = 0x0;         
                key->mcast_group.mac.b[2] = 0x5e;         
                key->mcast_group.mac.b[3] = (daddr&0x7f0000)>>16; 
                key->mcast_group.mac.b[4] = (daddr&0xff00)>>8; 
                key->mcast_group.mac.b[5] = daddr&0xff; 
            }
            else
            {
                __logDebug("L2 multicast supported for Host control mode only");
                return BDMF_ERR_NOT_SUPPORTED;
            }
        }
        else if (blog_p->rx.info.bmap.PLD_IPv6)
        {
            is_host = blog_p->tupleV6.daddr.p8[0] & 0xff;

            if (is_host == 0)
            {
                key->mcast_group.mac.b[0] = 0x33;         
                key->mcast_group.mac.b[1] = 0x33;         
                key->mcast_group.mac.b[2] = blog_p->tupleV6.daddr.p8[12];
                key->mcast_group.mac.b[3] = blog_p->tupleV6.daddr.p8[13];
                key->mcast_group.mac.b[4] = blog_p->tupleV6.daddr.p8[14];
                key->mcast_group.mac.b[5] = blog_p->tupleV6.daddr.p8[15];
            }
            else
            {
                __logDebug("L2 multicast supported for Host control mode only");
                return BDMF_ERR_NOT_SUPPORTED;
            }
        }
    }
    else
    {
        /* Retrieve group and source IP addresses. */
        if (blog_p->rx.info.bmap.PLD_IPv4)
        {
            /* IGMP */
            key->mcast_group.l3.gr_ip.family = bdmf_ip_family_ipv4;
            key->mcast_group.l3.gr_ip.addr.ipv4 = htonl(blog_p->rx.tuple.daddr);
            key->mcast_group.l3.src_ip.family = bdmf_ip_family_ipv4;
            key->mcast_group.l3.src_ip.addr.ipv4 = htonl(blog_p->rx.tuple.saddr);
        }
        else
        {
            /* MLD. */
            key->mcast_group.l3.gr_ip.family = bdmf_ip_family_ipv6;
            memcpy(&key->mcast_group.l3.gr_ip.addr.ipv6, &blog_p->tupleV6.daddr, sizeof(bdmf_ipv6_t));
            key->mcast_group.l3.src_ip.family = bdmf_ip_family_ipv6;
            memcpy(&key->mcast_group.l3.src_ip.addr.ipv6, &blog_p->tupleV6.saddr, sizeof(bdmf_ipv6_t));
        }
    }
    if (include_vid)
    {
        vlan_id = ntohl(blog_p->vtag[0]);
        key->vid = vlan_id & RDPA_VID_MASK;
    }

    return 0;
}

#if defined(CAN_GET_VTAGS_FROM_ENCAP)
int blog_hdr_get_vtags_from_encap(BlogHeader_t *bHdr_p, uint16_t *etype, uint32_t *vtag0, uint32_t *vtag1, uint32_t is_mcast)
{
    int i = 0, length = 0, num_of_vtags = 0;
    char *value = (char *)bHdr_p->l2hdr;

    for (i = 0; i<bHdr_p->count; i++)
    {
        switch (bHdr_p->encap[i])
        {
        case PPP_1661:
            length = BLOG_PPP_HDR_LEN;
            break;
        case PPPoE_2516:
#if !defined(RDP_UFC)
            length = BLOG_PPPOE_HDR_LEN;
#else
            if (is_mcast)
                length = 0; /* we need PPPOE type instead of ETYPE for CRC construction */
            else
                length = BLOG_PPPOE_HDR_LEN;
#endif
            break;
        case VLAN_8021Q:
            length = BLOG_VLAN_HDR_LEN;
            *etype = *((uint16_t *)(value + length - 2));
            break;
        case ETH_802x:
            length = BLOG_ETH_HDR_LEN;
            *etype = *((uint16_t *)(value + length - 2));
            break;
/*
 * There is no LLC_SNAP enum in the SIM. But there is LLC_SNAP bitfield there.
 * Solve it by using pktrunner specific PKTRUNNER_LLC_SNAP define.
 */
        case PKTRUNNER_LLC_SNAP:
            length = BLOG_LLC_SNAP_8023_LEN;
            break;
        case BCM_SWC:
            if (*((uint16_t *)(bHdr_p->l2hdr + 12)) == htons(BLOG_ETH_P_BRCM4TAG))
                length = BLOG_BRCM4_HDR_LEN;
            else
                length = BLOG_BRCM6_HDR_LEN;
            *etype = *((uint16_t *)(value + length - 2));
            break;
        default:
            length = -1;
            break;
        }
        if (length == -1)
            break;
        if (bHdr_p->encap[i] == VLAN_8021Q)
        {
            num_of_vtags++;
            if (num_of_vtags == 1)
            {
                if (is_mcast)
                {
                    *vtag0 = *(uint32_t *)(value - 2);
                }
                else
                {
                    *vtag0 = (uint32_t)(*(uint16_t *)(value));
                }
            }
            else if (num_of_vtags == 2)
            {
                if (is_mcast)
                {
                    *vtag1 = *(uint32_t *)(value - 2);
                }
                else
                {
                    *vtag1 = (uint32_t)(*(uint16_t *)(value));
                }
            }
            else
                break;
        }
        value += length;
    }

    return num_of_vtags;
}
#endif /* CAN_GET_VTAGS_FROM_ENCAP */

uint32_t mcast_key_exclude_fields = 0;
#define MCAST_KEY_PBITS_MASK    0xE000
#define MCAST_KEY_DEI_MASK      0x1000

int pktrunner_build_mcast_lkp_key(Blog_t *blog_p, rdpa_fc_mcast_flow_key_t *key)
{
    uint32_t vlan_id;
    uint16_t vtag_mask = (uint16_t)RDPA_VLAN_TCI_MASK; /* VID + PBIT */
    char port_name[IFNAMSIZ] = "";

    /* Parse group and source IP address
     * is_l2 = 0; include_vid = 0 */
    pktrunner_blog_parse_mcast_group(blog_p, 0, 1, &(key->key));

    if (mcast_key_exclude_fields & rdpa_mcast_flow_key_exclude_pbit_field)
        vtag_mask &= ~MCAST_KEY_PBITS_MASK;
    if (mcast_key_exclude_fields & rdpa_mcast_flow_key_exclude_dei_field)
        vtag_mask &= ~MCAST_KEY_DEI_MASK;
    __logDebug("vtag_mask <0x%x>\n", vtag_mask);

    /* Get other multi-flow key fields from the blog */
    key->entry_idx = blog_p->client_id; /* 0 for master */
    key->num_vlan_tags = blog_p->vtag_num;

    vlan_id = ntohl(blog_p->vtag[0]);
    key->outer_vlan = vlan_id & RDPA_VLAN_TCI_MASK; /* VID + PBIT */
    vlan_id = ntohl(blog_p->vtag[1]);
    key->inner_vlan = vlan_id & RDPA_VLAN_TCI_MASK; /* VID + PBIT */

    key->etype = ntohs(blog_p->eth_type);
    if (blog_p->rx.info.bmap.PLD_IPv6)
        key->tos = blog_p->tupleV6.rx_tos;
    else
        key->tos = blog_p->rx.tuple.tos;

    if ((key->port_ingress_obj = blog_parse_ingress_port_get(blog_p)) == NULL)
    {
        __logError("Ingress port object NULL rxdev %s", dev_name_or_null(BLOG_RX_DEV_P(blog_p)));
        return -1;
    }

#if defined(CAN_GET_VTAGS_FROM_ENCAP)
    {
        /* WAR: Validate vtags from blog RX encap */
        uint16_t etype;
        uint32_t vtag0, vtag1;
        int num_of_vtags;

        num_of_vtags = blog_hdr_get_vtags_from_encap(&blog_p->rx, &etype, &vtag0, &vtag1, 1);

        key->etype = ntohs(etype);
        if (num_of_vtags > 0)
        {
            key->outer_vlan = ntohl(vtag0);
            __logDebug("Retrieved vtag0<0x%x : 0x%x> from blog_p->rx encap\n", vtag0, key->outer_vlan);
        }
        
        if (key->num_vlan_tags > 1)
        {
            if (num_of_vtags > 1)
            {
                key->inner_vlan = ntohl(vtag1);
                __logDebug("Retrieved vtag1<0x%x : 0x%x> from blog_p->rx encap\n", vtag1, key->inner_vlan);
            }
            else
            {
                BCM_LOGCODE(if(isLogDebug)
                    { bcm_printk("Unexpected RX encap, inner VID not included\n"); blog_dump(blog_p); });
            }
        }
    }
#endif /* CAN_GET_VTAGS_FROM_ENCAP */
#if !defined(RDP_UFC)
    key->outer_vlan &= vtag_mask;
    key->inner_vlan &= vtag_mask;
#endif

    rdpa_port_name_get(key->port_ingress_obj, port_name, IFNAMSIZ);

    __logDebug("Flow Key:\n"
        "\tentry_idx<%d> etype<0x%04x> num_vlan_tags<%u> outer_vlan<0x%04x> inner_vlan<0x%04x>"
        "tos<%d> name <%s>\n",
        key->entry_idx, key->etype, key->num_vlan_tags, key->outer_vlan, key->inner_vlan,
        key->tos, port_name);
    return 0;
}

int mcast_flow_master_ctx_set_clients_vector(Blog_t *blog_p, rdpa_ip_flow_result_t *result)
{
    int i, ret;

    ret = blog_copy_mcast_client_bitmap(blog_p->group_bitmap_idx, result->clients_vector,
                                        sizeof(result->clients_vector)/4);
    if (ret)
    {
        __logError("Failed to copy mcast client bitmap\n");
    }
    for (i = 0; i < sizeof(result->clients_vector) / 4; i++)
    {
        __logDebug(" 0x%08x ", result->clients_vector[i]);
    }
    return ret;
}

pktRunner_data_t  pktRunner_data_g[PKTRNR_MAX_FHW_ACCEL];    /* Protocol layer global context */

int __init _pktRunnerAccelInit(uint32_t accel, uint32_t num_flows, uint32_t cmd_list_ovrflw, uint32_t ref_count,
    uint32_t mcast_mode)
{
    int ret, idx;   
    pktRunner_data_t *pktRunner_p;
    char owner_name[16];

    snprintf(owner_name, sizeof(owner_name), "PktRnr[%d]",accel);

    pktRunner_p = &pktRunner_data_g[accel];

    pktRunner_p->max_flow_idxs = num_flows;
    /* TODO : Need to use _wrap because rdpa_standalone/UT aren't including CE include file */
    ret = idx_pool_init_wrap(&pktRunner_p->idx_pool, num_flows, owner_name);
    if (ret)
    {
        return ret;
    }

    pktRunner_p->rdpa_flow_key_p = kmalloc(sizeof(*pktRunner_p->rdpa_flow_key_p) * num_flows, GFP_KERNEL);

    if (!pktRunner_p->rdpa_flow_key_p)
    {
        /* TODO : Need to use _wrap because rdpa_standalone/UT aren't including CE include file */
        idx_pool_exit_wrap(&pktRunner_p->idx_pool);
        return -1;
    }

    __pktRunnerFlowTypeInit(pktRunner_p);
    for (idx=0; idx < num_flows; idx++)
    {
        PKTRUNNER_RDPA_KEY(accel, idx) = FHW_TUPLE_INVALID;
        __pktRunnerFlowTypeSet(pktRunner_p, idx, PKTRNR_FLOW_TYPE_INV);
    }


    pktRunner_p->flowResetStats_p = kmalloc(sizeof(*pktRunner_p->flowResetStats_p)* num_flows, GFP_KERNEL);

    if (!pktRunner_p->flowResetStats_p)
    {
        /* TODO : Need to use _wrap because rdpa_standalone/UT aren't including CE include file */
        idx_pool_exit_wrap(&pktRunner_p->idx_pool);
        kfree(pktRunner_p->rdpa_flow_key_p);
        return -1;
    }
    memset(pktRunner_p->flowResetStats_p, 0x0, sizeof(*pktRunner_p->flowResetStats_p) * num_flows);

    if (ref_count)
    {
        pktRunner_p->ref_cnt_p = kmalloc(sizeof(*pktRunner_p->ref_cnt_p) * num_flows, GFP_KERNEL);
        if (!pktRunner_p->ref_cnt_p)
        {
            idx_pool_exit_wrap(&pktRunner_p->idx_pool);
            kfree(pktRunner_p->rdpa_flow_key_p);
            kfree(pktRunner_p->flowResetStats_p);
            return -1;
        }
        memset(pktRunner_p->ref_cnt_p, 0x0, sizeof(*pktRunner_p->ref_cnt_p) * num_flows);
    }

    if (cmd_list_ovrflw)
    {
        pktRunner_p->cmdlist_buffer_pointers = kmalloc(sizeof(*pktRunner_p->cmdlist_buffer_pointers) * num_flows, GFP_KERNEL);

        if (!pktRunner_p->cmdlist_buffer_pointers)
        {
            /* TODO : Need to use _wrap because rdpa_standalone/UT aren't including CE include file */
            idx_pool_exit_wrap(&pktRunner_p->idx_pool);
            kfree(pktRunner_p->rdpa_flow_key_p);
            kfree(pktRunner_p->flowResetStats_p);
            if (pktRunner_p->ref_cnt_p)
                kfree(pktRunner_p->ref_cnt_p);
            return -1;
        }
        memset(pktRunner_p->cmdlist_buffer_pointers, 0x0, sizeof(*pktRunner_p->cmdlist_buffer_pointers) * num_flows);
    }

    PKTRUNNER_STATE(accel).mcast_mode = mcast_mode;
    return ret;
}

int __exit _pktRunnerAccelExit(uint32_t accel)
{
    int ret;   
    pktRunner_data_t *pktRunner_p;

    pktRunner_p = &pktRunner_data_g[accel];


    ret = idx_pool_exit_wrap(&pktRunner_p->idx_pool);
    if (ret)
    {
        return ret;
    }

    kfree(pktRunner_p->rdpa_flow_key_p);
    kfree(pktRunner_p->flowResetStats_p);
    if (pktRunner_p->ref_cnt_p)
        kfree(pktRunner_p->ref_cnt_p);
    if (pktRunner_p->cmdlist_buffer_pointers)
    {
        kfree(pktRunner_p->cmdlist_buffer_pointers);
    }

    return ret;
}

int pktrunner_udpspdt_tx_start(Blog_t *blog_p)
{
#if defined(CONFIG_BCM_SPDSVC_SUPPORT)
    bdmf_object_handle bdmf_udpspdtest_obj_h;
    uint32_t spdt_mark_type;
    int rc;

    spdt_mark_type = blog_p->spdt_so_mark & RDPA_UDPSPDTEST_SO_MARK_TYPE_MASK;
    if (spdt_mark_type != RDPA_UDPSPDTEST_SO_MARK_BASIC && spdt_mark_type != RDPA_UDPSPDTEST_SO_MARK_IPERF3)
        return -1;

    rc = rdpa_udpspdtest_get(&bdmf_udpspdtest_obj_h);
    if (rc)
        return -1;

    rc = rdpa_udpspdtest_tx_start_set(bdmf_udpspdtest_obj_h, blog_p->spdt_so_mark);
    bdmf_put(bdmf_udpspdtest_obj_h);
    return 0;
#else
    /* UDP speed test is not supported for RDP platforms */
    return -1;
#endif
}

int is_force_l2_hdr_cpy_set(void)
{
    rdpa_system_cfg_t system_cfg;
    bdmf_boolean is_force_l2_hdr_copy = 0;
    int rc;

    rc = rdpa_system_cfg_get(system_obj, &system_cfg);
    if (rc == BDMF_ERR_OK)
    {
    	is_force_l2_hdr_copy = ((system_cfg.options & (1 << 6)) == (1 << 6));
    }
    return is_force_l2_hdr_copy;
}

#if defined(EH_MAC_FLOW_SIZE_2B)
static uint16_t swap16(uint16_t val)
{
    return (((val>>8) & 0xff) | ((val<<8) & 0xff00));
}
#endif

int pktrunner_prepend_data(BCM_HwAccelPrepend_t *prepend_p)
{
#if defined(CONFIG_RNR_PREPEND_SUPPORT)
#if defined(EH_MAC_FLOW_SIZE_2B)
    uint16_t *mac_flowp;
#endif
    Blog_t *blog_p = (Blog_t*)(prepend_p->blog_p);
    if (!blog_p)
    {
        __logDebug("\nErr: blog_p not set for __prepend_data(void *BCM_runnerPrepend_p %p) \n", prepend_p);
        return -1;
    }

#if defined(RUNNER_EXTENSION_HEADER)
    if (blog_p->tx.info.phyHdrType != BLOG_WLANPHY && blog_p->tx.info.phyHdrType != BLOG_GENPHY &&
        blog_p->tx.info.phyHdrType != BLOG_SPU_DS  && blog_p->tx.info.phyHdrType != BLOG_SPU_US)
    {
        /* Insert Extension Header. */
        uint8_t extension_header[RDPA_EXTENSION_HEADER_BYTE_SIZE] = {0};

        if( prepend_p->size != 0)
        {
            bdmf_trace("\nErr: Can't prepend Extension Header. Must be the first in the prepend buffer. %d bytes of "
                "prepend data already configured\n", prepend_p->size);
            return -1;
        }

        /* MAC_FLOW update */
#ifndef EH_MAC_FLOW_SIZE_2B
        extension_header[RDPA_EXTENSION_HEADER_FLOW_OFFSET] = blog_p->tx.info.channel;
#else
        mac_flowp = (uint16_t *)&extension_header[RDPA_EXTENSION_HEADER_FLOW_OFFSET];
        *mac_flowp = swap16(blog_p->tx.info.channel);
#endif

        if ((blog_p->l2_mode && (blog_p->l2_ipv4 || blog_p->l2_ipv6)) ||
            blog_p->tx.info.bmap.PLD_IPv6 || blog_p->tx.info.bmap.PLD_IPv4)
        {
            uint32_t ipv6 = (blog_p->l2_mode && blog_p->l2_ipv6) || blog_p->tx.info.bmap.PLD_IPv6;

            extension_header[RDPA_EXTENSION_HEADER_IP_HDR_OFFSET_OFFSET] = blog_p->tx.length / 2; /* Adding L3 offset in 2 byte units */
            extension_header[RDPA_EXTENSION_HEADER_IP_VER_OFFSET] |= (ipv6 << RDPA_EXTENSION_HEADER_IP_VER_F_OFFSET_MOD8); /* IP_VER bit is set if IPv6 */
        }

        __copy16((uint16_t *)&(prepend_p->data), (uint16_t *)extension_header, RDPA_EXTENSION_HEADER_BYTE_SIZE / 2);

        prepend_p->size = RDPA_EXTENSION_HEADER_BYTE_SIZE;

        prepend_p->extention_header_present = 1;
    }
#endif


#if defined(CONFIG_RUNNER_GDX_SUPPORT) && !defined(RDP_ARCH_SIM)
    if (blog_p->tx.info.phyHdrType == BLOG_GENPHY)
    {
        bcmFun_t *gdx_prepend_fill_buf_fn = bcmFun_get(BCM_FUN_ID_PREPEND_FILL_BUF);

        if (prepend_p->size != 0)
        {
            bdmf_trace("\nErr: Can't prepend GDX data. Must be the first in the prepend buffer. %d bytes of prepend data "
                "already configured\n", prepend_p->size);
            return -1;
        }

        if (gdx_prepend_fill_buf_fn != NULL)
        {
            GDX_prepend_fill_args_t args;
            args.blog_p = blog_p;
#if defined(CONFIG_RUNNER_FWD_FLOW_CSO)
            if (blog_p->hw_cso)
            {
                /* reserve prepend head area for flow_cso_info stamp */
                args.prepend_data = prepend_p->data + sizeof(flow_cso_info_t);
                args.max_prep_size = BCM_HW_ACCEL_PREPEND_SIZE_MAX - sizeof(flow_cso_info_t);
            }
            else
#endif
            {
                args.prepend_data = prepend_p->data;
                args.max_prep_size = BCM_HW_ACCEL_PREPEND_SIZE_MAX;
            }
            prepend_p->size = gdx_prepend_fill_buf_fn(&args);

            if (prepend_p->size == (unsigned int)-1)
            {
                __logDebug("\nblog_prepend_fill_buf error\n");
                return -1;
            }
        }
        else
        {
            __logError("%s prepend fn NULL\n", __func__);
        }

#if defined(CONFIG_RUNNER_FWD_FLOW_CSO) && defined(RDP_ARCH_BOARD)
        if (blog_p->hw_cso)
        {
            flow_cso_info_t *flow_cso_info = (flow_cso_info_t *)prepend_p->data;

            /* Fill in HWACC cso related info */

            flow_cso_info->prepend_dword_sz = (prepend_p->size + sizeof(flow_cso_info_t)) >> 2;  /* convert byte count into 32bit dword count */
            flow_cso_info->tx_l4_offset = blog_p->tx_l4_offset;
            flow_cso_info->is_tr471_flow = blog_p->is_tr471_flow;

            /* Update prepend_size to reflect insertion of flow_cso_info_t */
            prepend_p->size += sizeof(flow_cso_info_t);
           
            /* Calculate cso psuedo header csum here? */
            if (TX_IPV4(blog_p))
            {
                flow_cso_info->psuedo_hdr_csum =
                    csum_tcpudp_magic(blog_p->tx.tuple.saddr, blog_p->tx.tuple.daddr, 0, blog_p->key.protocol, 0);     
            }
            else if (TX_IPV6(blog_p))
            {
                flow_cso_info->psuedo_hdr_csum =
                    csum_ipv6_magic((struct in6_addr *)&blog_p->tupleV6.saddr,
                                    (struct in6_addr *)&blog_p->tupleV6.daddr,
                                    0, blog_p->key.protocol, 0);
            }
            else
            {
                __logError("%s prepend hw_cso only support ipv4 and ipv6\n", __func__);
            }            
        }
#endif
    }
#endif

#if defined(CONFIG_BCM_SPU_HW_OFFLOAD)
    if (blog_p->spu.offload_us || blog_p->spu.offload_ds)
    {
        bcmFun_t *spu_offload_prepend_get = bcmFun_get(BCM_FUN_ID_SPU_PREPEND_HDR);

        if (spu_offload_prepend_get)
        {
            uint8_t *datap;
            struct spu_offload_prephdr_args args = {};
            int err;

            /* get the flow parameters from SPU driver */
            args.blog_p = blog_p;
            err = spu_offload_prepend_get(&args);
            if (err != 0)
            {
                __logError("%s spu not returning parm, err %d, abort!\n", __func__, err);
            }

            if (args.prepend_size)
            {
                if((prepend_p->size + args.prepend_size) > BCM_HW_ACCEL_PREPEND_SIZE_MAX)
                {
                    __logError("%s Adding spu prepend size %d (total %d) exceeds the allowed maximum of %d bytes\n",
                        __func__, args.prepend_size, (prepend_p->size + args.prepend_size),
                        BCM_HW_ACCEL_PREPEND_SIZE_MAX);
                    return -1;
                }
                /* Validate prepend_size doesn't exceed the source buffer size */
                if (args.prepend_size > sizeof(args.prepend))
                {
                    __logError("%s spu prepend_size %d exceeds prepend_word size %zu\n",
                        __func__, args.prepend_size, sizeof(args.prepend));
                    return -1;
                }
                /* SPU prepend comes after all other prepend data */
                /* prepend_p->size carries the whole length of valid prepend data so far */
                datap = prepend_p->data + prepend_p->size;

                memcpy(datap, args.prepend, args.prepend_size);
                prepend_p->size += args.prepend_size;
    
                __logInfo("SPU prepend data %d bytes, and session_id %d\n", args.prepend_size, blog_p->spu.session_id);
            }
        }
    }
#endif /* CONFIG_BCM_SPU_HW_OFFLOAD */

    if (prepend_p->size > sizeof(prepend_p->data)/sizeof(prepend_p->data[0]) )
    {
        __logDebug("\nErr: Prepend data size %d exceeds the allowed maximum of %d bytes\n", prepend_p->size,
            (int)sizeof(prepend_p->data));
        return -1;
    }
#endif

    return 0;
}


bdmf_boolean get_scratch_pad_pbit_key_mode(void)
{
    /* The pbit key mode is en/disabled via the scratchpad */
#if defined(PBIT_KEY_MODE) && !defined(RDP_SIM)

    char buf[4] = {};
    if (kerSysScratchPadGet(RDPA_PBIT_KEY_MODE, buf, sizeof(buf)) > 0)
    {
        buf[1] = 0;
        if (!strcmp(buf ,"1"))
        {
            __logInfo("pbit key mode is enabled");
            return 1;
        }
    }
#endif

    return 0;
}

void set_pbit_key_mode_enabled(bdmf_boolean pbit_key_mode)
{
    pbit_key_mode_enabled_g = pbit_key_mode;
}

bdmf_boolean get_pbit_key_mode_enabled(void)
{
#ifdef PBIT_KEY_MODE
    return pbit_key_mode_enabled_g;
#else
    return 0;
#endif
}

#if defined(POLICER_SUPPORT)
void blog_parse_policer_get(Blog_t *blog_p, bdmf_object_handle *policer)
{
    bdmf_object_handle m_policer;
    bdmf_number index;
    bdmf_index rdpa_index;
    int rc;

    index = blog_bcmmark_get_policer_id(blog_p);

#if defined(PKTRUNNER_TC_INGRESS_CONFIG)
    rdpa_index = (bdmf_index)tc_policer_id_get((int)index);
#else
    rdpa_index = index - 1;
#endif

    rc = rdpa_policer_get(rdpa_index, &m_policer);
    if (rc)
        *policer = NULL;
    else
        *policer = m_policer;
}
#endif

