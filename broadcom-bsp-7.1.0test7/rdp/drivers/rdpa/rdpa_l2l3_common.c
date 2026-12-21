/*
* <:copyright-BRCM:2013-2015:proprietary:standard
*
*    Copyright (c) 2013-2015 Broadcom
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
 :>
*/

#include "bdmf_dev.h"
#include "rdpa_api.h"
#include "rdd.h"
#include "rdd_tunnels_parsing.h"
#include "rdpa_rdd_map.h"
#include "rdd_defs.h"
#include "rdd_natc.h"
#include "rdpa_natc_common_ex.h"
#include "rdpa_egress_tm_inline.h"
#include "rdpa_ip_class_int.h"
#include "rdpa_l2l3_common_ex.h"
#include "rdpa_port_int.h"
#include "rdpa_int.h"
#include "rdp_drv_qm.h"

#define RDPA_FC_VARIABLE_ACTIONS (rdpa_fc_action_no_forward | rdpa_fc_action_dscp_remark | \
    rdpa_fc_action_gre_remark | rdpa_fc_action_opbit_remark | rdpa_fc_action_ipbit_remark | \
    rdpa_fc_action_policer | rdpa_fc_action_service_q | rdpa_fc_action_skip_l2_hdr_copy | rdpa_fc_action_skip_hdr_copy)

int l2l3_flow_key_is_field_visible(struct bdmf_object *mo, struct bdmf_attr *ad, const void *val,
    struct bdmf_aggr_type *aggr, struct bdmf_attr *field)
{
#ifdef PBIT_KEY_MODE

    /* mask pbit from output if it isn't part of the key */
    if (!strcmp(field->name, "pbit"))
    {
        return rdd_natc_pbit_key_mode_get();
    }
#endif

    return 1;
}

int l2l3_flow_result_is_field_visible(struct bdmf_object *mo, struct bdmf_attr *ad, const void *val,
    struct bdmf_aggr_type *aggr, struct bdmf_attr *field)
{
    rdpa_ip_flow_result_t *result = (rdpa_ip_flow_result_t *)val;
#if defined(CONFIG_RNR_UNKNOWN_UCAST_FLOODING)
    if (!strcmp(field->name, "is_flood"))
        return 1;

    if (result->is_flood && result->is_group_master)
    {
        if (!strcmp(field->name, "clients_vector") || !strcmp(field->name, "fwd_and_trap") || !strcmp(field->name, "max_pkt_len") ||  !strcmp(field->name, "is_routed"))
            return 1;
   
        return 0;
    }
    else
#endif
    {
        port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(result->port_egress_obj);

        if (!strcmp(field->name, "clients_vector") || !strcmp(field->name, "fwd_and_trap") ||  !strcmp(field->name, "is_routed"))
            return 0;

        if (!strcmp(field->name, "wl_metadata") || !strcmp(field->name, "ssid"))
            return PORT_IS_WLAN(port);

        if (!strcmp(field->name, "wan_flow"))
            return PORT_IS_WAN(port);

        if (!strcmp(field->name, "nat_port") || !strcmp(field->name, "nat_ip"))
            return result->action_vec & rdpa_fc_action_nat ? 1 : 0;

        if (!strcmp(field->name, "opbit_action"))
            return result->action_vec & rdpa_fc_action_opbit_remark ? 1 : 0;

        if (!strcmp(field->name, "ipbit_action"))
            return result->action_vec & rdpa_fc_action_ipbit_remark ? 1 : 0;

        if (!strcmp(field->name, "dscp_value"))
            return result->action_vec & rdpa_fc_action_dscp_remark ? 1 : 0;

        if (!strcmp(field->name, "trap_reason"))
            return result->action_vec & rdpa_fc_action_no_forward ? 1 : 0;

        if (!strcmp(field->name, "spdtest_stream_id") || !strcmp(field->name, "tcpspdtest_is_upload"))
        {
            if (result->is_tcpspdtest || (result->action_vec & rdpa_fc_action_spdsvc))
            {
                /* Will also display stream_id=0 for SpeedService until SWBCACPE-43809 is resolved */
                return 1;
            }
            return 0;
        }

        if (!strcmp(field->name, "mapt_cfg"))
            return result->action_vec & rdpa_fc_action_mapt ? 1 : 0;

        if (!strcmp(field->name, "queue_id"))
            return (result->qos_method != rdpa_qos_method_pbit);
#if defined(CONFIG_RUNNER_GDX_SUPPORT)
        if (!strcmp(field->name, "gdx_prio") || !strcmp(field->name, "gdx_ctx_data"))
        {
            return result->is_gdx_tx;
        }
#endif
    }

    return 1;
}

/* following parameters cannot change on the fly */
static int l2l3_flow_can_change_on_fly_params(rdpa_ip_flow_result_t *result, rdpa_traffic_dir dir,
    int is_l2_flow, bdmf_ip_family ip_family, rdd_fc_context_t *rdd_ip_flow_ctx)
{
    int rc;
#if !defined(CONFIG_BCM_DPI_WLAN_QOS)
    port_drv_priv_t *port;
#endif

    rc = l2l3_flow_can_change_on_fly_params_ex(result, dir, rdd_ip_flow_ctx);
    if (rc)
        return rc;

    if (rdd_ip_flow_ctx->trap_reason != result->trap_reason)
        return BDMF_ERR_PARM;


    if (!is_l2_flow &&
        (rdd_ip_flow_ctx->actions_vector & rdpa_fc_action_nat) && (ip_family == bdmf_ip_family_ipv4) &&
            ((rdd_ip_flow_ctx->nat_port != result->nat_port) ||
            (rdd_ip_flow_ctx->nat_ip.addr.ipv4 != result->nat_ip.addr.ipv4)))
    {
        return BDMF_ERR_PARM;
    }


    port = (port_drv_priv_t *)bdmf_obj_data(result->port_egress_obj);
    if (PORT_IS_WLAN(port) && (rdd_ip_flow_ctx->wl_metadata != result->wl_metadata))
    	return BDMF_ERR_PARM;

    if ((rdd_ip_flow_ctx->ovid_offset != result->ovid_offset) ||
        (rdd_ip_flow_ctx->l2_hdr_number_of_tags != result->l2_header_number_of_tags) ||
        (rdd_ip_flow_ctx->l2_hdr_size != result->l2_header_size) ||
        ((rdd_ip_flow_ctx->actions_vector & ~RDPA_FC_VARIABLE_ACTIONS) !=
        (result->action_vec & ~RDPA_FC_VARIABLE_ACTIONS)) ||
        (memcmp(rdd_ip_flow_ctx->l2_header, result->l2_header, rdd_ip_flow_ctx->l2_hdr_size)))
    {
        return BDMF_ERR_PARM;
    }

    return 0;
}

extern uint32_t tunnel_flows_num;
extern uint32_t tunnel_ip_flows_num;
extern rdd_module_t tunnels_parsing;

#if defined(CONFIG_RNR_UNKNOWN_UCAST_FLOODING)
static int l2l3_prepare_rdd_flood_master_result(rdpa_fc_flow_t flow_type, rdpa_traffic_dir dir, bdmf_ip_family ip_family,
    rdpa_ip_flow_result_t *result, rdd_fc_context_t *rdd_ip_flow_ctx, bdmf_boolean is_new_flow,
    bdmf_boolean is_ecn_remark_en)
{
    rdd_ip_flow_ctx->is_flood = result->is_flood;
    rdd_ip_flow_ctx->is_routed = result->is_routed;
    rdd_ip_flow_ctx->clients_vector = result->clients_vector[0];
    rdd_ip_flow_ctx->fwd_and_trap = result->fwd_and_trap;
    rdd_ip_flow_ctx->max_pkt_len = result->max_pkt_len;
    rdd_ip_flow_ctx->is_group_master = result->is_group_master;

    return BDMF_ERR_OK;
}
#endif
static int add_tx_tunnel(rdpa_ip_flow_result_t *result, rdd_fc_context_t *rdd_ip_flow_ctx)
{
    int rc;
    bdmf_number tunnel_idx;

    rc = rdpa_tunnel_index_get(result->tunnel_obj, &tunnel_idx);
    if (rc)
        BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "Cannot find tunnel %d\n", (int)tunnel_idx);

    rdd_ip_flow_ctx->tunnel_index = tunnel_idx;
    if (result->action_vec & rdpa_fc_action_dslite_tunnel)
    {
        rdd_ip_flow_ctx->actions_vector |= rdpa_fc_action_dslite_tunnel;
        if (tunnel_flows_num == 0)
        {
            uint8_t quad_idx;

            for (quad_idx = 0; !rc && quad_idx < NUM_OF_RNR_QUAD; quad_idx++)
                ag_drv_rnr_quad_parser_ip_protocol3_set(quad_idx, IPPROTO_IPIP);
        }
    }
    else if (result->action_vec & rdpa_fc_action_gre_tunnel)
    {
        rdd_ip_flow_ctx->actions_vector |= rdpa_fc_action_gre_tunnel;
    }
    else if (result->action_vec & rdpa_fc_action_l2tp_tunnel)
    {
        rdd_ip_flow_ctx->actions_vector |= rdpa_fc_action_l2tp_tunnel;
    }
    else if ((result->action_vec & rdpa_fc_action_vxlan_tunnel))
    {
        rdd_ip_flow_ctx->actions_vector |= rdpa_fc_action_vxlan_tunnel;
    }
    else 
    {
        BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "tunnel index is not configured %d\n", (int)tunnel_idx);   
    }
    ++tunnel_flows_num;
    _rdpa_tunnel_ref_count_increase(result->tunnel_obj);

    return rc;
}
/* converts from RDPA ip flow parameters to RDD ip flow parameters */
int l2l3_prepare_rdd_flow_result(rdpa_fc_flow_t flow_type, rdpa_traffic_dir dir, bdmf_ip_family ip_family,
    rdpa_ip_flow_result_t *result, rdd_fc_context_t *rdd_ip_flow_ctx, bdmf_boolean is_new_flow,
    bdmf_boolean is_ecn_remark_en, tunnel_info_t *ti)
{
    int rc_id = 0, priority = 0;
    int rc = 0;
    port_drv_priv_t *port;

#if defined(CONFIG_RNR_UNKNOWN_UCAST_FLOODING)
    if (result->is_group_master)
    {
        return l2l3_prepare_rdd_flood_master_result(flow_type, dir, ip_family,
                   result, rdd_ip_flow_ctx, is_new_flow, is_ecn_remark_en);
    }
#endif
    /* check for service queue and modify action_vec before setting to runner */
    if (result->action_vec & rdpa_fc_action_service_q)
    {
        int qm_queue_id;
        int svcq_index = egress_tm_svcq_queue_index_get(result->service_q_id);
        int channel = RDPA_DS_SERVICE_Q_CHANNEL;

        if (svcq_index == BDMF_INDEX_UNASSIGNED)
            BDMF_TRACE_RET(BDMF_ERR_PARM, "Service queue %d is not configured\n", (int)result->service_q_id);

        rc = _rdpa_egress_tm_dir_channel_queue_to_rdd(rdpa_dir_ds, &channel, result->service_q_id, &rc_id, &qm_queue_id);
        if (rc)
            BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "Cannot find qm queue associated with service_q_id %d\n", (int)result->service_q_id);
        rdd_ip_flow_ctx->service_queue_id = qm_queue_id - drv_qm_get_sq_start();
    }

    if (is_new_flow) /* when new flow is created all the parameters should be set */
    {
        /* prepare RDD context */
        l2l3_class_prepare_new_rdd_ip_flow_params_ex(result, dir, rdd_ip_flow_ctx);

        rdd_ip_flow_ctx->trap_reason = result->trap_reason;

        rdd_ip_flow_ctx->nat_port = result->nat_port;
        rdd_ip_flow_ctx->drop_eligibility = result->drop_eligibility;

        if (flow_type == rdpa_fc_flow_l3 || flow_type == rdpa_fc_flow_mcast)
        {
            /* Allow DNAT for IP flow and dynamically learned multiocast*/
            rdd_ip_flow_ctx->nat_ip.addr.ipv4 = (ip_family == bdmf_ip_family_ipv6) ?
                0 : result->nat_ip.addr.ipv4;
        }

        rdd_ip_flow_ctx->ovid_offset = result->ovid_offset;

        rdd_ip_flow_ctx->l2_hdr_number_of_tags = result->l2_header_number_of_tags;

        if (result->l2_header_size > RDPA_FLOW_CACHE_L2_HEADER_BYTE_SIZE)
            BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "L2 header size (%u) exceeds maximum size (%d)\n", result->l2_header_size, RDPA_FLOW_CACHE_L2_HEADER_BYTE_SIZE);

        rdd_ip_flow_ctx->l2_hdr_size = result->l2_header_size;
        rdd_ip_flow_ctx->actions_vector = result->action_vec;
        memcpy(rdd_ip_flow_ctx->l2_header, result->l2_header, result->l2_header_size);

        if (result->tunnel_obj)
        {
            rc = add_tx_tunnel(result, rdd_ip_flow_ctx);
            if (rc)
                return rc;
        }
        else /* no tunnel object, disable tunnel action */
        {
            rdd_ip_flow_ctx->actions_vector &=  ~IS_RDPA_TUNNEL_ACTION;
        }

        if (result->has_tunnel_ip)
        {
            bdmf_object_handle tunnel_ip;
            rc = rdpa_tunnel_ip_get(result->tunnel_ip_idx, &tunnel_ip);
            if (rc)
                BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "Cannot find tunnel ip %d\n", (int)result->tunnel_ip_idx);

            ti->tunnel_ip_idx = result->tunnel_ip_idx;
            ti->has_tunnel_ip = 1;
            ti->tunnel_termination = result->tunnel_termination;
            ++tunnel_ip_flows_num;
            _rdpa_tunnel_ip_ref_count_increase(tunnel_ip);
            rdd_tunnels_parsing_enable(&tunnels_parsing, 1);
        }
    }
    else /* Update flow */
    {
        bdmf_object_handle tunnel = NULL;
        bdmf_object_handle tunnel_ip = NULL;

        if (flow_type != rdpa_fc_flow_mcast)
        {
            rc = l2l3_flow_can_change_on_fly_params(result, dir, flow_type == rdpa_fc_flow_l2,
                ip_family, rdd_ip_flow_ctx);
            if (rc)
                return rc;
        }
        rdd_ip_flow_ctx->actions_vector = result->action_vec;

        if (rdd_ip_flow_ctx->actions_vector & IS_RDPA_TUNNEL_ACTION)
        {
            rc = rdpa_tunnel_get(rdd_ip_flow_ctx->tunnel_index, &tunnel);
            if (rc)
                BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "Cannot find tunnel %d\n", rdd_ip_flow_ctx->tunnel_index);
        }
        if (dir == rdpa_dir_us && result->tunnel_obj != tunnel && (result->tunnel_obj != NULL || tunnel != NULL))
        { 
            if (tunnel)
            {
                /* Tunnel object changed. Remove the existing one. */
                _rdpa_tunnel_ref_count_decrease(tunnel);
                tunnel_flows_num--;
            }
            if (result->tunnel_obj)
            {
                /* A new tunnel is added. Update it */
                rc = add_tx_tunnel(result, rdd_ip_flow_ctx);
                if (rc)
                    return rc;
            }
            else
                rdd_ip_flow_ctx->actions_vector &=  ~IS_RDPA_TUNNEL_ACTION;
        }

        if (result->tunnel_ip_idx != ti->tunnel_ip_idx && (ti->has_tunnel_ip || result->has_tunnel_ip))
        {
            ti->tunnel_termination = result->tunnel_termination;
            if (ti->has_tunnel_ip)
            {
                rc = rdpa_tunnel_ip_get(ti->tunnel_ip_idx, &tunnel_ip);
                if (rc)
                    BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "Cannot find tunnel ip %d\n", (int)ti->tunnel_ip_idx);

                /* Tunnel ip change. Remove existing one */
                _rdpa_tunnel_ip_ref_count_decrease(tunnel_ip);
                ti->has_tunnel_ip = 0;
                ti->tunnel_ip_idx = 0;
            }
            if (result->has_tunnel_ip)
            {
                /* A new tunnel ip is added */
                rc = rdpa_tunnel_ip_get(result->tunnel_ip_idx, &tunnel_ip);
                if (rc)
                    BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "Cannot find tunnel ip %d\n", (int)result->tunnel_ip_idx);

                ti->tunnel_ip_idx = result->tunnel_ip_idx;
                ti->has_tunnel_ip = 1;
                
                _rdpa_tunnel_ip_ref_count_increase(tunnel_ip);
                tunnel_ip_flows_num++;
                rdd_tunnels_parsing_enable(&tunnels_parsing, 1);
            }
            else
            {
                tunnel_ip_flows_num--;
                if (!tunnel_ip_flows_num)
                    rdd_tunnels_parsing_enable(&tunnels_parsing, 0);
            }
        }
    }

    rdd_ip_flow_ctx->qos_method = result->qos_method;

    if (result->action != rdpa_forward_action_forward)
        rdd_ip_flow_ctx->fwd_action = rdpa_fwd_act2rdd_fc_fwd_act[result->action];
    if (is_ecn_remark_en)
    {
        rdd_ip_flow_ctx->dscp_value = result->dscp_value >> ECN_IN_TOS_SHIFT; /* Upper layer should provide tos value instead dscp*/
        rdd_ip_flow_ctx->ecn_value = result->dscp_value & ((1 << ECN_IN_TOS_SHIFT) - 1);
    }
    else
    {
        rdd_ip_flow_ctx->dscp_value = result->dscp_value;
        rdd_ip_flow_ctx->ecn_value = 0;
    }
    rdd_ip_flow_ctx->opbit_action = result->opbit_action;
    rdd_ip_flow_ctx->ipbit_action = result->ipbit_action;

    port = (port_drv_priv_t *)bdmf_obj_data(result->port_egress_obj);

    if (result->qos_method != rdpa_qos_method_pbit)
    {
        if (PORT_IS_EMAC(port)) /* WAN->LAN / WiFi->LAN / LAN->LAN */
        {
            rc = _rdpa_egress_tm_lan_port_queue_to_rdd(port->type, port->index, result->queue_id, &rc_id, &priority);
        }
        else if (!PORT_IS_CPU(port) && !PORT_IS_WLAN(port) && !PORT_IS_GDX(port)) /* WAN */
        {
            /* tx_flow already configured for ds */
            int channel = 0;
            rc = _rdpa_egress_tm_wan_flow_queue_to_rdd(port->type, port->index, result->wan_flow, result->queue_id,
                &channel, &rc_id, &priority);
            if ((rdpa_is_epon_or_xepon_mode() || rdpa_is_epon_ae_mode()) && !rc)
                rdd_ip_flow_ctx->tx_flow = channel;
        }
    }

    if (PORT_IS_CPU(port) || PORT_IS_WLAN(port) || PORT_IS_GDX(port))
    {
        rc = 0;
        rc_id = 0;
        priority = 0; /* cpu vport does not have egress_tm */
        l2l3_class_rdd_ip_flow_cpu_vport_cfg_ex(flow_type, result, rdd_ip_flow_ctx);
    }

#if defined(SCORE_SUPPORT)
    if (rdd_ip_flow_ctx->is_score && (result->score_stream_id == 0))
    {
        /* delete existing score */
        rdd_ip_flow_ctx->is_score = 0;
        rdd_ip_flow_ctx->score_stream_incarn = 0;
        rdd_ip_flow_ctx->score_stream_dir = 0;
        rdd_ip_flow_ctx->score_stream_id = 0;
        rdd_ip_flow_ctx->score_dcp_bitmask = 0;
    }
    else
    {
        rdd_ip_flow_ctx->is_score = result->score_stream_id != 0;
        if (rdd_ip_flow_ctx->is_score)
        {
            rdd_ip_flow_ctx->score_stream_incarn = result->score_stream_incarn;
            rdd_ip_flow_ctx->score_stream_dir = result->score_stream_dir;
            rdd_ip_flow_ctx->score_stream_id = result->score_stream_id;
            rdd_ip_flow_ctx->score_dcp_bitmask = result->score_dcp_bitmask;
        }
    }
#endif

    if (rc)
    {
        if (PORT_IS_WAN(port))
        {
            BDMF_TRACE_RET(rc, "egress queue %u is not configured on WAN flow %d\n", result->queue_id, (int)result->wan_flow);
        }
        else
        {
            BDMF_TRACE_RET(rc, "egress queue %u is not configured on port %s\n", result->queue_id, port->name);
        }
    }

    rdd_ip_flow_ctx->rate_controller = rc_id;
    rdd_ip_flow_ctx->traffic_class = priority;

#if defined(CONFIG_BCM_SPDSVC_SUPPORT)
    if (flow_type != rdpa_fc_flow_mcast)
    {
        rdd_ip_flow_ctx->is_tcpspdtest = result->is_tcpspdtest;
        rdd_ip_flow_ctx->spdtest_stream_id = result->spdtest_stream_id;
        if (result->is_tcpspdtest)
        {
            rdd_ip_flow_ctx->tcpspdtest_is_upload = result->tcpspdtest_is_upload;
        }
    }
#endif

    BDMF_TRACE_INFO("ip_class: rc_id=%d traffic_class=%d\n", rc_id, priority);

    if (result->policer_obj)
    {
        bdmf_number policer_idx;

        if (flow_type == rdpa_fc_flow_mcast)
            BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "Cannot set policer to multicast client flow, only to master\n");

        rc = rdpa_policer_index_get(result->policer_obj, &policer_idx);
        if (rc)
            BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "Cannot find policer %d\n", (int)policer_idx);

        policer_idx = policer_hw_index_get(policer_idx);
        if (policer_idx < 0 || policer_idx >= RDD_POLICER_PARAMS_TABLE_SIZE)
            BDMF_TRACE_RET(BDMF_ERR_RANGE, "Invalid policer hardware index %d\n", (int)policer_idx);

        rdd_ip_flow_ctx->policer_id = policer_idx;
        rdd_ip_flow_ctx->actions_vector |= rdpa_fc_action_policer;
    }
    else /* policer object destroyed */
        rdd_ip_flow_ctx->actions_vector &= ~rdpa_fc_action_policer;

#if defined(CONFIG_RNR_UNKNOWN_UCAST_FLOODING)
    rdd_ip_flow_ctx->is_flood = result->is_flood;
#endif

    /* TODO: Add support for WLAN context in WFT mode */
    return 0;
}
