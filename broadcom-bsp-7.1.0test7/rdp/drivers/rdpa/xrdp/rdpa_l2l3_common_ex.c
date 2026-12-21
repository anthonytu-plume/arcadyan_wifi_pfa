/*
 * <:copyright-BRCM:2018:proprietary:standard
 * 
 *    Copyright (c) 2018 Broadcom 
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

#include "bdmf_dev.h"
#include "rdd.h"
#include "rdd_tunnels_parsing.h"
#include "rdd_tuple_lkp.h"
#include "rdp_drv_natc.h"
#include "rdd_natc.h"
#include "rdd_ip_class.h"
#include "rdpa_natc_common_ex.h"
#include "rdpa_ip_class_int.h"
#include "rdd_ag_natc.h"
#include "rdpa_api.h"
#include "data_path_init.h"
#include "rdpa_port_int.h"
#include "rdpa_l2_class_ex.h"
#include "rdpa_ip_class_int.h"
#include "rdpa_l2l3_common_ex.h"
#include "rdpa_egress_tm_inline.h"
#include "rdpa_int.h"
#if defined(RDP_SIM)
#include "rdpa_net_sim.h"
#else
#include <net/ipv6.h>
#include <net/ip.h>
#endif

extern natc_tbl_config_t g_natc_tbl_cfg[RDD_NATC_NUM_TABLES][NUM_OF_NATC_ENGINES];
extern uint32_t tunnel_flows_num;
extern uint32_t tunnel_ip_flows_num;
extern rdd_module_t tunnels_parsing;

uint8_t l2l3_gdx_natc_tbl_idx_get(bdmf_object_handle ingress_port_obj, uint8_t tbl_idx)
{
#if defined(CONFIG_RUNNER_GDX_SUPPORT)
    port_drv_priv_t *ing_port;

    if (!ingress_port_obj)
        return tbl_idx;

    ing_port = (port_drv_priv_t *)bdmf_obj_data(ingress_port_obj);

    if (PORT_IS_GDX(ing_port))
        return NATC_TBL_IDX_US;
#endif
    return tbl_idx;
}

static uint8_t l2l3_flow_get_tx_flow(port_drv_priv_t *port, rdpa_traffic_dir dir, rdpa_ip_flow_result_t *result)
{
    if (PORT_IS_EMAC(port) || PORT_IS_SF2_EMAC(port))
        return PORT_OBJECT_VPORT_GET(port);

    if (PORT_IS_EPON(port) || PORT_IS_EPON_AE(port))
    {
        int rc = 0;
        int channel = 0;
        /* Find channel by wan_flow and queue id. */
        rc = rdpa_llid_queue_id_to_channel_id(result->wan_flow, result->queue_id, &channel);
        if (rc)
        {
            BDMF_TRACE_ERR("Failed to get EPON tx flow at wan flow %d, queue %d", result->wan_flow,
                    result->queue_id);
        }
        else
        {
            return channel;
        }
    }

    if (PORT_IS_PON_OR_DSL(port))
        return result->wan_flow;

    return PORT_OBJECT_VPORT_GET(port);
}

int l2l3_flow_can_change_on_fly_params_ex(rdpa_ip_flow_result_t *result, rdpa_traffic_dir dir,
    rdd_fc_context_t *rdd_ip_flow_ctx)
{
    port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(result->port_egress_obj);

    if ((PORT_IS_WLAN(port) && rdd_ip_flow_ctx->ssid != result->ssid) ||
        (rdd_ip_flow_ctx->tx_flow != l2l3_flow_get_tx_flow(port, dir, result)) ||
        (rdd_ip_flow_ctx->l2_hdr_offset != result->l2_header_offset + RDD_PACKET_HEADROOM_OFFSET))
    {
        return BDMF_ERR_PARM;
    }
    return 0;
}

void l2l3_class_prepare_new_rdd_ip_flow_params_ex(rdpa_ip_flow_result_t *result, rdpa_traffic_dir dir,
    rdd_fc_context_t *rdd_ip_flow_ctx)
{
    port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(result->port_egress_obj);

    rdd_ip_flow_ctx->ssid = result->ssid;
    rdd_ip_flow_ctx->to_eth = !PORT_IS_PON_OR_DSL(port);
    rdd_ip_flow_ctx->tx_flow = rdd_ip_flow_ctx->to_eth ? PORT_OBJECT_VPORT_GET(port) : result->wan_flow;

#if defined(CONFIG_RUNNER_GDX_SUPPORT) /* TX */
    rdd_ip_flow_ctx->is_gdx_tx = result->is_gdx_tx;
    if (rdd_ip_flow_ctx->is_gdx_tx)
    {
        rdd_ip_flow_ctx->tx_flow = RDD_GDX_VPORT;
        rdd_ip_flow_ctx->gdx_ctx_data = result->gdx_ctx_data;
    }
#endif

#if defined(SCORE_SUPPORT)
    rdd_ip_flow_ctx->is_score = result->score_stream_id != 0;
    if (rdd_ip_flow_ctx->is_score)
    {
        rdd_ip_flow_ctx->score_stream_incarn = result->score_stream_incarn;
        rdd_ip_flow_ctx->score_stream_dir = result->score_stream_dir;
        rdd_ip_flow_ctx->score_stream_id = result->score_stream_id;
        rdd_ip_flow_ctx->score_dcp_bitmask = result->score_dcp_bitmask;
    }
#endif

    rdd_ip_flow_ctx->drop_eligibility = result->drop_eligibility;
    rdd_ip_flow_ctx->l2_hdr_offset = result->l2_header_offset + RDD_PACKET_HEADROOM_OFFSET;
    
    rdd_ip_flow_ctx->pathstat_idx = result->pathstat_idx;
    rdd_ip_flow_ctx->max_pkt_len = result->max_pkt_len;
}

void l2l3_class_rdd_ip_flow_cpu_vport_cfg_ex(rdpa_fc_flow_t flow_type, rdpa_ip_flow_result_t *result,
    rdd_fc_context_t *rdd_ip_flow_ctx)
{
    port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(result->port_egress_obj);

    if (!PORT_IS_WLAN(port))
    {
        /* CPU port which doesn't represent WLAN works in WFD mode */
        result->wfd.nic_ucast.is_wfd = 1; 
        result->wfd.nic_ucast.wfd_prio = result->queue_id & 0x7; /* Queue ID serves as TC */
    }

    rdd_ip_flow_ctx->wl_metadata = result->wl_metadata;
    if (!PORT_IS_WLAN(port))
        return;

    if (result->wfd.nic_ucast.is_wfd)
    {
        if (flow_type == rdpa_fc_flow_mcast && result->wfd.nic_ucast.is_wmf_enabled)
        {
            rdd_ip_flow_ctx->wfd.mcast.wfd_prio = result->wfd.mcast.wfd_prio;
            rdd_ip_flow_ctx->wfd.mcast.wfd_idx = result->wfd.mcast.wfd_idx;
        }
        else
        {
            /* Use result->queue_id as skb mark */
            if (result->wfd.nic_ucast.is_chain)
            {
                rdd_ip_flow_ctx->wfd.nic_ucast.is_chain = 1;
                rdd_ip_flow_ctx->wfd.nic_ucast.priority = result->wfd.nic_ucast.priority;
            }
            else
            {
                rdd_ip_flow_ctx->wfd.dhd_ucast.is_chain = 0;
                rdd_ip_flow_ctx->wfd.dhd_ucast.priority = result->wfd.dhd_ucast.priority;
            }
        }
    }
    else
    {
        rdd_ip_flow_ctx->rnr.priority = result->queue_id;
    }
}

int l2l3_flow_delete_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index bdmf_idx, bdmf_index ctx_ext_index,
    tunnel_info_t *ti)
{
    int rc = BDMF_ERR_OK;
    natc_flow_id_t natc_flow_id = {.word = bdmf_idx};
    natc_flow_id_t natc_ctx_ext_idx = {.word = ctx_ext_index};
    rdd_fc_context_t rdd_ip_flow_ctx = {};
    uint8_t result[NATC_MAX_ENTRY_LEN] = {};
    bdmf_object_handle tunnel;

    /* read the ip flow data from the RDD */
    rc = drv_natc_result_entry_get(natc_flow_id.natc_id, natc_flow_id.tbl_idx, natc_flow_id.natc_flow_idx, result);
    if (rc)
        BDMF_TRACE_RET(BDMF_ERR_PERM, "ip flow entry retrieve failed, error %d\n", rc);
    rdd_ip_class_result_entry_decompose(&rdd_ip_flow_ctx, result);

    if (natc_flow_id_initialized(&natc_ctx_ext_idx))
    {
        if (natc_ctx_ext_idx.natc_id != natc_flow_id.natc_id || natc_ctx_ext_idx.tbl_idx != natc_flow_id.tbl_idx)
            return BDMF_ERR_PARM;
        rc = drv_natc_entry_delete_pair(natc_flow_id.natc_id, natc_flow_id.tbl_idx,
            natc_flow_id.natc_flow_idx, natc_ctx_ext_idx.natc_flow_idx);
    }
    else
        rc = drv_natc_entry_delete(natc_flow_id.natc_id, natc_flow_id.tbl_idx, natc_flow_id.natc_flow_idx, 1);
    if (rc)
        BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "IP flow deletion %d failed, error=%d\n", (int)bdmf_idx, rc);

    if (rdd_ip_flow_ctx.actions_vector & IS_RDPA_TUNNEL_ACTION)
    {
        rc = rdpa_tunnel_get(rdd_ip_flow_ctx.tunnel_index, &tunnel);
        if (!rc)
        {
            if (tunnel)
                _rdpa_tunnel_ref_count_decrease(tunnel);
            tunnel_flows_num--;
        }
        else
        {
            BDMF_TRACE_ERR("Cannot find tunnel %d err: %d\n", rdd_ip_flow_ctx.tunnel_index, rc);
        }
    }

    if (ti->has_tunnel_ip)
    {
        bdmf_object_handle tunnel_ip;

        rc = rdpa_tunnel_ip_get(ti->tunnel_ip_idx, &tunnel_ip);
        if (!rc)
        {
            if (tunnel_ip)
                _rdpa_tunnel_ip_ref_count_decrease(tunnel_ip);

            tunnel_ip_flows_num--;

            if (!tunnel_ip_flows_num)
                rdd_tunnels_parsing_enable(&tunnels_parsing, 0);
        }
        else
        {
            /* dslite has no tunnel_ip */
            if (tunnel_ip == NULL)
                BDMF_TRACE_ERR("Cannot find tunnel ip %d err: %d\n", (int)ti->tunnel_ip_idx, rc);
        }
    }

    return 0;
}

int l2l3_flow_write(struct bdmf_object *mo, bdmf_index bdmf_idx, const void *flow_info, rdpa_fc_flow_t flow_type,
    tunnel_info_t *ti)
{
    int rc;
    rdpa_traffic_dir dir;
    rdd_fc_context_t rdd_ip_flow_ctx = {};
    uint8_t result[NATC_MAX_ENTRY_LEN] = {};
    natc_flow_id_t natc_flow_id = {.word = bdmf_idx};
    bdmf_boolean is_ecn_remark_en;

    if (mo && mo->state != bdmf_state_active)
        return BDMF_ERR_INVALID_OP;

    /* read the ip flow data from the RDD */
    rc = drv_natc_result_entry_get(natc_flow_id.natc_id, natc_flow_id.tbl_idx, natc_flow_id.natc_flow_idx, result);
    if (rc)
        BDMF_TRACE_RET(BDMF_ERR_PERM, "Modifying ip flow retrieve failed, error %d\n", rc);
    rdd_ip_class_result_entry_decompose(&rdd_ip_flow_ctx, result);

    /* Update RDD flow context from the input */
    if (flow_type == rdpa_fc_flow_l2)
    {
        rdpa_l2_flow_info_t *info = (rdpa_l2_flow_info_t *)flow_info;
        port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(info->key.port_ingress_obj);

        is_ecn_remark_en = (info->key.eth_type == LAYER2_HEADER_ETHER_TYPE_PPPOE_IPV6 && rdd_ecn_remark_enable_get());
        dir = PORT_IS_WAN(port) ? rdpa_dir_ds : rdpa_dir_us;
        rc = l2l3_prepare_rdd_flow_result(flow_type, dir, 0, /* ip_family is ignored for l2 flow */
            &info->result, &rdd_ip_flow_ctx, 0, is_ecn_remark_en, ti);
    }
    else if (flow_type == rdpa_fc_flow_l3)
    {
        rdpa_ip_flow_info_t *info = (rdpa_ip_flow_info_t *)flow_info;

        is_ecn_remark_en = (info->key.dst_ip.family == bdmf_ip_family_ipv6) && rdd_ecn_remark_enable_get();
        dir = info->key.dir;
        rc = l2l3_prepare_rdd_flow_result(flow_type, dir, info->key.dst_ip.family, &info->result,
            &rdd_ip_flow_ctx, 0, is_ecn_remark_en, ti);
    }
    else /* Multicast */
    {
        rdpa_fc_mcast_flow_t *info = (rdpa_fc_mcast_flow_t *)flow_info;
        bdmf_ip_family ip_family = info->key.key.mcast_group.l3.gr_ip.family;

        if (bdmf_mac_is_zero(&info->key.key.mcast_group.mac)) /* L3 */
            is_ecn_remark_en = (ip_family == bdmf_ip_family_ipv6) && rdd_ecn_remark_enable_get();
        else
            is_ecn_remark_en = 0;

        dir = rdpa_dir_ds; /* Multicast is downstream */
        rc = l2l3_prepare_rdd_flow_result(flow_type, dir, ip_family, &info->result,
            &rdd_ip_flow_ctx, 0, is_ecn_remark_en, ti);
    }

    if (rc)
        BDMF_TRACE_RET(BDMF_ERR_PERM, "Modifying flow parameters failed, error %d\n", rc);

    /* modify the ip flow in the RDD */
#if defined(CONFIG_RNR_UNKNOWN_UCAST_FLOODING)
    if (rdd_ip_flow_ctx.is_group_master && rdd_ip_flow_ctx.is_flood)
    {
        rdd_ip_class_result_entry_compose_flood_master(&rdd_ip_flow_ctx, result, dir);
    }
    else
#endif
    rdd_ip_class_result_entry_compose(&rdd_ip_flow_ctx, result, dir);
    rc = drv_natc_result_entry_modify(natc_flow_id.natc_id, natc_flow_id.tbl_idx, natc_flow_id.natc_flow_idx, result);
    if (rc)
        BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "Modifying ip flow failed, error %d\n", rc);

    return 0;
}
#if defined(CONFIG_RNR_UNKNOWN_UCAST_FLOODING)
static int l2l3_decompose_flow_context_flood_master(rdpa_ip_flow_result_t *result, rdd_fc_context_t *rdd_ip_flow_ctx)
{
    result->is_routed = rdd_ip_flow_ctx->is_routed;
    result->is_flood = rdd_ip_flow_ctx->is_flood;
    result->is_group_master = 1;
    result->clients_vector[0] = rdd_ip_flow_ctx->clients_vector;
    result->fwd_and_trap = rdd_ip_flow_ctx->fwd_and_trap;
    result->max_pkt_len = rdd_ip_flow_ctx->max_pkt_len;

    return BDMF_ERR_OK;
}
#endif
int l2l3_decompose_flow_context(rdpa_ip_flow_result_t *result, uint8_t *result_buf, uint8_t tbl_idx,
    bdmf_index ctx_ext_idx, int is_mcast, int is_ipv6, tunnel_info_t *ti)
{
    rdd_fc_context_t rdd_ip_flow_ctx = {};
    int rc = 0;
    uint8_t ctx_ext_result_buf[NATC_MAX_ENTRY_LEN];
    natc_flow_id_t natc_ctx_ext_idx = {.word = ctx_ext_idx};
    port_drv_priv_t *port;

    rdd_ip_class_result_entry_decompose(&rdd_ip_flow_ctx, result_buf);

#if defined(CONFIG_RNR_UNKNOWN_UCAST_FLOODING)
    if (rdd_ip_flow_ctx.is_group_master && rdd_ip_flow_ctx.is_flood)
    {
        return l2l3_decompose_flow_context_flood_master(result, &rdd_ip_flow_ctx);
    }
#endif
    if (((rdd_ip_flow_ctx.actions_vector & rdpa_fc_action_mapt) || (rdd_ip_flow_ctx.actions_vector & rdpa_fc_action_nat)) &&
        natc_flow_id_initialized(&natc_ctx_ext_idx))
    {
        natc_ext_ctx_result_entry_t entry = {};
        FLOW_CACHE_CONTEXT_EXTENSION_ENTRY_STRUCT *p_ctx_ext; 

        rc = drv_natc_result_entry_get(natc_ctx_ext_idx.natc_id, natc_ctx_ext_idx.tbl_idx, natc_ctx_ext_idx.natc_flow_idx, ctx_ext_result_buf);
        if (rc)
        {
            BDMF_TRACE_RET(rc, "FAILED to read external context from NATC rc: %d\n", rc);
        }

#ifdef FIRMWARE_LITTLE_ENDIAN
        SWAPBYTES(ctx_ext_result_buf, sizeof(natc_ext_ctx_result_entry_t));
#endif
        memcpy(&entry, ctx_ext_result_buf, sizeof(natc_ext_ctx_result_entry_t));

        p_ctx_ext = (FLOW_CACHE_CONTEXT_EXTENSION_ENTRY_STRUCT *)&(entry.flow_cache_context);

#ifdef FIRMWARE_LITTLE_ENDIAN
        SWAPBYTES(p_ctx_ext->data, RDD_FLOW_CACHE_CONTEXT_EXTENSION_ENTRY_DATA_NUMBER);
#endif
        if (rdd_ip_flow_ctx.actions_vector & rdpa_fc_action_mapt)
        {
            if (p_ctx_ext->data_length >= 40)
            {
                struct ipv6hdr *ipv6_hdr_p = (struct ipv6hdr *)p_ctx_ext->data;

                result->mapt_cfg.src_ip.family = bdmf_ip_family_ipv6;
                result->mapt_cfg.dst_ip.family = bdmf_ip_family_ipv6;

                result->mapt_cfg.tos_tc = (*((uint16_t *)ipv6_hdr_p) >> 4) & 0xff;
                memcpy(&(result->mapt_cfg.src_ip.addr.ipv6.data), &(ipv6_hdr_p->saddr.s6_addr), sizeof(uint8_t)*16);
                memcpy(&(result->mapt_cfg.dst_ip.addr.ipv6.data), &(ipv6_hdr_p->daddr.s6_addr), sizeof(uint8_t)*16);

                result->mapt_cfg.proto = ipv6_hdr_p->nexthdr;
                result->mapt_cfg.src_port = *((uint16_t *)(ipv6_hdr_p + 1));
                result->mapt_cfg.dst_port = *((uint16_t *)(ipv6_hdr_p + 1) + 1);

                result->mapt_cfg.l4csum = p_ctx_ext->optional_data;
                result->mapt_cfg.l3csum = 0;
            }
            else
            {
                struct iphdr *ipv4Hdr_p = (struct iphdr *)p_ctx_ext->data;

                result->mapt_cfg.src_ip.family = bdmf_ip_family_ipv4;
                result->mapt_cfg.dst_ip.family = bdmf_ip_family_ipv4;

                result->mapt_cfg.tos_tc = ipv4Hdr_p->tos;
                result->mapt_cfg.proto = ipv4Hdr_p->protocol;
                result->mapt_cfg.l3csum = ipv4Hdr_p->check;      
                result->mapt_cfg.src_ip.addr.ipv4 = ipv4Hdr_p->saddr;
                result->mapt_cfg.dst_ip.addr.ipv4 = ipv4Hdr_p->daddr;
                result->mapt_cfg.src_port = *((uint16_t *)(ipv4Hdr_p + 1));
                result->mapt_cfg.dst_port = *((uint16_t *)(ipv4Hdr_p + 1) + 1);
                result->mapt_cfg.l4csum = p_ctx_ext->optional_data;
            }
        }
        else /* ext data is for nat_66 */
        {
           memcpy(result->nat_ip.addr.ipv6.data, p_ctx_ext->data, sizeof(uint8_t)*16);
           result->nat_ip.family = bdmf_ip_family_ipv6;
        }
    }
    else
    {
        result->nat_ip.addr.ipv4 = rdd_ip_flow_ctx.nat_ip.addr.ipv4;
        result->nat_ip.family = bdmf_ip_family_ipv4;
    }

    result->qos_method = rdd_ip_flow_ctx.qos_method;
    result->action = rdd_ip_flow_ctx.actions_vector & rdpa_fc_action_no_forward ?
        (rdd_ip_flow_ctx.fwd_action == RDD_FC_FWD_ACTION_CPU ?
            rdpa_forward_action_host : rdpa_forward_action_drop) : rdpa_forward_action_forward;
    result->trap_reason = rdd_ip_flow_ctx.trap_reason;

    if (rdd_ecn_remark_enable_get() && is_ipv6) /* ecn remarking works only with ipv6 */
        result->dscp_value = ((rdd_ip_flow_ctx.dscp_value << ECN_IN_TOS_SHIFT) | rdd_ip_flow_ctx.ecn_value);
    else
        result->dscp_value = rdd_ip_flow_ctx.dscp_value;

    result->nat_port = rdd_ip_flow_ctx.nat_port;

    if (rdd_ip_flow_ctx.to_eth)
    {
        result->wan_flow = 0;
        result->port_egress_obj = _port_obj_get_by_vport(rdd_ip_flow_ctx.tx_flow);
    }
    else
    {
        result->wan_flow = rdd_ip_flow_ctx.tx_flow;
        result->port_egress_obj = _port_obj_get_by_vport(RDD_WAN0_VPORT);
    }
    if (result->port_egress_obj)
        port = (port_drv_priv_t *)bdmf_obj_data(result->port_egress_obj);
    else
    {
        BDMF_TRACE_RET(BDMF_ERR_NOENT, "port object is not set\n");
    }

    result->drop_eligibility = rdd_ip_flow_ctx.drop_eligibility;
    result->ssid = rdd_ip_flow_ctx.ssid;
    result->pathstat_idx = rdd_ip_flow_ctx.pathstat_idx;
    result->max_pkt_len = rdd_ip_flow_ctx.max_pkt_len;
    result->queue_id = BDMF_INDEX_UNASSIGNED;


#if defined(CONFIG_BCM_SPDSVC_SUPPORT)
    if (!is_mcast)
    {
        result->is_tcpspdtest = rdd_ip_flow_ctx.is_tcpspdtest;
        result->spdtest_stream_id = rdd_ip_flow_ctx.spdtest_stream_id;
        if (result->is_tcpspdtest)
        {
            result->tcpspdtest_is_upload = rdd_ip_flow_ctx.tcpspdtest_is_upload;
        }
    }
#endif

    if (PORT_IS_CPU(port) || PORT_IS_WLAN(port))
    {
        if (PORT_IS_WLAN(port))
        {
            result->wl_metadata = rdd_ip_flow_ctx.wl_metadata;
            if (rdd_ip_flow_ctx.wfd.nic_ucast.is_wfd)
            {
                if (rdd_ip_flow_ctx.wfd.nic_ucast.is_chain)
                    result->queue_id = rdd_ip_flow_ctx.wfd.nic_ucast.priority;
                else
                    result->queue_id = rdd_ip_flow_ctx.wfd.dhd_ucast.priority;
            }
            else
            {
                result->queue_id = rdd_ip_flow_ctx.rnr.priority;
            }
        }
        else
        {
            result->queue_id = rdd_ip_flow_ctx.wfd.nic_ucast.wfd_prio;  /* Queue ID serves as TC */
        }
    }
#if defined(CONFIG_RUNNER_GDX_SUPPORT)
    else if (PORT_IS_GDX(port))
    {
        result->queue_id = rdd_ip_flow_ctx.gdx_prio;
        if (!rdd_ip_flow_ctx.is_gdx_tx)
            BDMF_TRACE_RET(BDMF_ERR_PARM, "Invalid GDX port object\n");
        result->is_gdx_tx = 1;
        result->gdx_prio = rdd_ip_flow_ctx.gdx_prio;
        result->gdx_ctx_data = rdd_ip_flow_ctx.gdx_ctx_data;
    }
#endif
    else if (tbl_idx != NATC_TBL_IDX_US) /* this good both for l2l3 DS and MCAST flows */
    {
        _rdpa_egress_tm_queue_id_by_lan_port_qm_queue(port->type, port->index, rdd_ip_flow_ctx.traffic_class,
            &result->queue_id);
    }
    else
    {
        int wan_flow = result->wan_flow;

        if (PORT_IS_EMAC(port)) /*check if exit port lan or wan*/
        {
            _rdpa_egress_tm_queue_id_by_lan_port_qm_queue(port->type, port->index, rdd_ip_flow_ctx.traffic_class,
                &result->queue_id);
        }
        else
        {
            _rdpa_egress_tm_queue_id_by_wan_flow_qm_queue(&wan_flow, rdd_ip_flow_ctx.traffic_class,
                &result->queue_id);
        }
        result->wan_flow = wan_flow;
    }

    if ((rdd_ip_flow_ctx.actions_vector & rdpa_fc_action_policer) && !is_mcast)
    {
        bdmf_number key;
        bdmf_object_handle policer;

        rc = policer_sw_key_get(rdd_ip_flow_ctx.policer_id, &key);
        rc = rc ? rc : rdpa_policer_get(key, &policer);
        if (rc)
        {
            BDMF_TRACE_ERR("Cannot find policer %d , error: %d\n", rdd_ip_flow_ctx.policer_id, rc);
            result->policer_obj = NULL;
        }
        else
        {
            bdmf_put(policer);
            result->policer_obj = policer;
        }
    }

    if (PORT_IS_WAN(port) && (rdd_ip_flow_ctx.actions_vector & IS_RDPA_TUNNEL_ACTION))
    {
        bdmf_object_handle tunnel;

        rc = rdpa_tunnel_get(rdd_ip_flow_ctx.tunnel_index, &tunnel);
        if (rc)
        {
            BDMF_TRACE_ERR("Cannot find tunnel %d , error: %d\n", rdd_ip_flow_ctx.tunnel_index, rc);
            rc = BDMF_ERR_INTERNAL;
            result->tunnel_obj = NULL;
        }
        else
        {
            result->tunnel_obj = tunnel;
        }
    }
    result->tunnel_termination = ti->tunnel_termination;
    result->has_tunnel_ip = ti->has_tunnel_ip;
    if (ti->has_tunnel_ip)
    {
        result->tunnel_ip_idx = ti->tunnel_ip_idx;
    }

    result->ovid_offset = rdd_ip_flow_ctx.ovid_offset;
    result->opbit_action = rdd_ip_flow_ctx.opbit_action;
    result->ipbit_action = rdd_ip_flow_ctx.ipbit_action;
    result->l2_header_offset = rdd_ip_flow_ctx.l2_hdr_offset - RDD_PACKET_HEADROOM_OFFSET;
    result->l2_header_size = rdd_ip_flow_ctx.l2_hdr_size;
    result->l2_header_number_of_tags = rdd_ip_flow_ctx.l2_hdr_number_of_tags;
    result->action_vec = rdd_ip_flow_ctx.actions_vector;
    result->action_vec &= ~rdpa_fc_action_policer; /* policer action is used only by RDD */
    result->service_q_id = BDMF_INDEX_UNASSIGNED;
    if ((rdd_ip_flow_ctx.actions_vector & rdpa_fc_action_service_q) && !is_mcast)
    {
        result->action_vec |= rdpa_fc_action_service_q;
        result->service_q_id = egress_tm_svcq_queue_id_get(rdd_ip_flow_ctx.service_queue_id);
    }
#if defined(CONFIG_RNR_UNKNOWN_UCAST_FLOODING)
    result->is_flood = rdd_ip_flow_ctx.is_flood;
#endif
    if (rdd_ip_flow_ctx.l2_hdr_size > sizeof(result->l2_header))
    {
        BDMF_TRACE_RET(BDMF_ERR_PARM, "l2_hdr_size %u exceeds l2_header buffer\n", (unsigned)rdd_ip_flow_ctx.l2_hdr_size);
    }
    memcpy(result->l2_header, rdd_ip_flow_ctx.l2_header, rdd_ip_flow_ctx.l2_hdr_size);

#if defined(SCORE_SUPPORT)
    if (rdd_ip_flow_ctx.is_score)
    {
        result->score_stream_incarn = rdd_ip_flow_ctx.score_stream_incarn;
        result->score_stream_dir = rdd_ip_flow_ctx.score_stream_dir;
        result->score_stream_id = rdd_ip_flow_ctx.score_stream_id;
        result->score_dcp_bitmask = rdd_ip_flow_ctx.score_dcp_bitmask;
    }
#endif
    return BDMF_ERR_OK;
}

int l2l3_read_rdd_flow_context(bdmf_index flow_idx, rdpa_ip_flow_result_t *result, bdmf_index ctx_ext_idx,
    int32_t is_ipv6, tunnel_info_t *ti)
{
    uint8_t result_buf[NATC_MAX_ENTRY_LEN] = {};
    int rc;
    natc_flow_id_t natc_flow_id = {.word = flow_idx};


    rc = drv_natc_result_entry_get(natc_flow_id.natc_id, natc_flow_id.tbl_idx, natc_flow_id.natc_flow_idx, result_buf);
    rc = rc ? rc : l2l3_decompose_flow_context(result, result_buf, natc_flow_id.tbl_idx, ctx_ext_idx, 0, is_ipv6, ti);

    return rc;
}

int l2l3_flow_stat_read_ex(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index bdmf_idx, void *val, uint32_t size)
{
    rdpa_stat_t *stat = (rdpa_stat_t *)val;
    uint64_t hit_count = 0, byte_count = 0;
    int rc = 0;
    natc_flow_id_t natc_flow_id = {.word = bdmf_idx};

    /* if the entry is in the NAT cache, then the statistics is also kept there */
    rc = drv_natc_entry_counters_get(natc_flow_id.natc_id, natc_flow_id.tbl_idx, natc_flow_id.natc_flow_idx, &hit_count, &byte_count);
    if (rc)
        return rc;

    /* XXX: need to change interface to work with 64bit counters */
    stat->packets = (uint32_t)hit_count;
    stat->bytes = byte_count;
    return BDMF_ERR_OK;
}

int l2l3_pathstat_read_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, void *val, uint32_t size)
{
    int rc;
    rdpa_stat_t *stat = (rdpa_stat_t *)val;
    uint64_t rx_cntr_arr[MAX_NUM_OF_COUNTERS_PER_READ] = {}; /* read the path stats from the RDD */

    stat->packets = 0;
    stat->bytes = 0;    
#if (CHIP_VER < RDP_GEN_62)  
    rc = drv_cntr_counter_read(CNTR_GROUP_TX_FLOW, index + COUNTER_TX_FLOW_GROUP_PATH_STAT_FIRST, rx_cntr_arr);
    if (rc)
        return BDMF_ERR_NOENT;

    stat->packets = (uint32_t)rx_cntr_arr[0];
    stat->bytes = rx_cntr_arr[1];
#endif
    return rc;   
}

