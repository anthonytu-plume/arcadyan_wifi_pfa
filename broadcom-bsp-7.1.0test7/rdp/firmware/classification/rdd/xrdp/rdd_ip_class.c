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


#include "rdd_ip_class.h"

typedef struct
{
    uint32_t       natc_control;
    FLOW_CACHE_CONTEXT_ENTRY_STRUCT flow_cache_context;
} natc_result_entry_t;

void rdd_map_rdpa_to_rdd_actions(uint32_t rdpa_actions_vector, uint32_t *rdd_actions_vector, rdpa_traffic_dir conn_dir,
                                 uint8_t to_eth, rdpa_qos_method qos_method, uint32_t drop_eligibility_en)
{
    uint32_t src_actions_vector = rdpa_actions_vector;
    uint32_t dst_actions_vector = 0;

    if (src_actions_vector & (1 << rdpa_fc_act_no_forward))
        dst_actions_vector |= (1 << FLOW_BASED_ACTION_VECTOR_EXCEPTION);
    if (src_actions_vector & (1 << rdpa_fc_act_policer))
        dst_actions_vector |= (1 << FLOW_BASED_ACTION_VECTOR_POLICER);
    if (src_actions_vector & (1 << rdpa_fc_act_ttl))
        dst_actions_vector |= (1 << FLOW_BASED_ACTION_VECTOR_TTL_DECREMENT);

    if (src_actions_vector & (1 << rdpa_fc_act_dscp_remark))
        dst_actions_vector |= (1 << FLOW_BASED_ACTION_VECTOR_DSCP_REMARK);
    if (src_actions_vector & (1 << rdpa_fc_act_opbit_remark))
        dst_actions_vector |= (1 << FLOW_BASED_ACTION_VECTOR_OUTER_PBITS_REMARKING);
    if (src_actions_vector & (1 << rdpa_fc_act_ipbit_remark))
        dst_actions_vector |= (1 << FLOW_BASED_ACTION_VECTOR_INNER_PBITS_REMARKING);

    if ((src_actions_vector & (1 << rdpa_fc_act_dslite_tunnel)) && (conn_dir == rdpa_dir_us))
    {
        dst_actions_vector |= (1 << FLOW_BASED_ACTION_VECTOR_DSLITE);
    }

    if ((src_actions_vector & (1 << rdpa_fc_act_gre_tunnel)) && (conn_dir == rdpa_dir_us))
    {
        dst_actions_vector |= (1 << FLOW_BASED_ACTION_VECTOR_L2GRE);
    }
    if (src_actions_vector & (1 << rdpa_fc_act_l2tp_tunnel) && (conn_dir == rdpa_dir_us))
    {
        dst_actions_vector |= (1 << FLOW_BASED_ACTION_VECTOR_L2TP);
    }
    if (src_actions_vector & (1 << rdpa_fc_act_pppoe))
        dst_actions_vector |= (1 << FLOW_BASED_ACTION_VECTOR_PPPOE);

    if (src_actions_vector & (1 << rdpa_fc_act_pppoe_passthrough))
        dst_actions_vector |= (1 << FLOW_BASED_ACTION_VECTOR_PPPOE);

    if (src_actions_vector & (1 << rdpa_fc_act_llc_snap_set_len))
        dst_actions_vector |= (1 << FLOW_BASED_ACTION_VECTOR_LLC_SNAP_SET_LEN);

    
    if (src_actions_vector & (1 << rdpa_fc_act_spdsvc))
        dst_actions_vector |= (1 << FLOW_BASED_ACTION_VECTOR_SPDSVC);

   if (src_actions_vector & (1 << rdpa_fc_act_service_q))
        dst_actions_vector |= (1 << FLOW_BASED_ACTION_VECTOR_SERVICE_QUEUE);

    if (qos_method == rdpa_qos_method_pbit)
    {
        /* Note! it should use to_eth and not conn_dir for working correctly in local switching */
        if (to_eth)
            dst_actions_vector |= (1 << FLOW_BASED_ACTION_VECTOR_QOS_MAPPING_DS);
        else
            dst_actions_vector |= (1 << FLOW_BASED_ACTION_VECTOR_QOS_MAPPING_US);
    }

    if (src_actions_vector & (1 << rdpa_fc_act_mapt))
        dst_actions_vector |= (1 << FLOW_BASED_ACTION_VECTOR_MAPT);

    if ((src_actions_vector & (1 << rdpa_fc_act_vxlan_tunnel)) && (conn_dir == rdpa_dir_us))
    {
        dst_actions_vector |= (1 << FLOW_BASED_ACTION_VECTOR_VXLAN);
    }

    if (src_actions_vector & (1 << rdpa_fc_act_spdt_gen))
        dst_actions_vector |= (1 << FLOW_BASED_ACTION_VECTOR_SET_1588);

    if ((src_actions_vector & (1 << rdpa_fc_act_skip_hdr_copy)) && !(src_actions_vector & (1 << rdpa_fc_act_skip_l2_hdr_copy)))
    {
        BDMF_TRACE_ERR("Configuring skip_hdr_copy without skip_l2_hdr_copy is forbidden! rc=%d\n", BDMF_ERR_PERM);
        return;
    }

    if (src_actions_vector & (1 << rdpa_fc_act_skip_l2_hdr_copy))
        dst_actions_vector |= (1 << FLOW_BASED_ACTION_VECTOR_SKIP_L2_HDR_COPY);

    if (src_actions_vector & (1 << rdpa_fc_act_skip_hdr_copy))
        dst_actions_vector |= (1 << FLOW_BASED_ACTION_VECTOR_SKIP_HDR_COPY);

    if (drop_eligibility_en)
    	dst_actions_vector |= (1 << FLOW_BASED_ACTION_VECTOR_DROP_ELIGIBILITY_EN);

    *rdd_actions_vector = dst_actions_vector;
}

void rdd_map_rdd_to_rdpa_actions(uint32_t rdd_actions_vector, uint32_t *rdpa_actions_vector,
    int is_l2_pppoe_passthrough)
{
    uint32_t src_actions_vector = rdd_actions_vector;
    uint32_t dst_actions_vector = 0;

    if (src_actions_vector & (1 << FLOW_BASED_ACTION_VECTOR_EXCEPTION))
        dst_actions_vector |= (1 << rdpa_fc_act_no_forward);
    if (src_actions_vector & (1 << FLOW_BASED_ACTION_VECTOR_POLICER))
        dst_actions_vector |= (1 << rdpa_fc_act_policer);
    if (src_actions_vector & (1 << FLOW_BASED_ACTION_VECTOR_TTL_DECREMENT))
        dst_actions_vector |= (1 << rdpa_fc_act_ttl);
    if (src_actions_vector & (1 << FLOW_BASED_ACTION_VECTOR_DSCP_REMARK))
        dst_actions_vector |= (1 << rdpa_fc_act_dscp_remark);
    if (src_actions_vector & (1 << FLOW_BASED_ACTION_VECTOR_OUTER_PBITS_REMARKING))
        dst_actions_vector |= (1 << rdpa_fc_act_opbit_remark);
    if (src_actions_vector & (1 << FLOW_BASED_ACTION_VECTOR_INNER_PBITS_REMARKING))
        dst_actions_vector |= (1 << rdpa_fc_act_ipbit_remark);
    if (src_actions_vector & (1 << FLOW_BASED_ACTION_VECTOR_DSLITE))
        dst_actions_vector |= (1 << rdpa_fc_act_dslite_tunnel);
    if (src_actions_vector & (1 << FLOW_BASED_ACTION_VECTOR_L2GRE))
        dst_actions_vector |= (1 << rdpa_fc_act_gre_tunnel);
    if (src_actions_vector & (1 << FLOW_BASED_ACTION_VECTOR_PPPOE))
    {
        if (is_l2_pppoe_passthrough)
            dst_actions_vector |= (1 << rdpa_fc_act_pppoe_passthrough);
        else
            dst_actions_vector |= (1 << rdpa_fc_act_pppoe);
    }
    if (src_actions_vector & (1 << FLOW_BASED_ACTION_VECTOR_LLC_SNAP_SET_LEN))
        dst_actions_vector |= (1 << rdpa_fc_act_llc_snap_set_len);
    if (src_actions_vector & (1 << FLOW_BASED_ACTION_VECTOR_SPDSVC))
        dst_actions_vector |= (1 << rdpa_fc_act_spdsvc);
    if (src_actions_vector & (1 << FLOW_BASED_ACTION_VECTOR_SERVICE_QUEUE))
        dst_actions_vector |= (1 << rdpa_fc_act_service_q); 
    if (src_actions_vector & (1 << FLOW_BASED_ACTION_VECTOR_MAPT))
        dst_actions_vector |= (1 << rdpa_fc_act_mapt);    
    if (src_actions_vector & (1 << FLOW_BASED_ACTION_VECTOR_SET_1588))
        dst_actions_vector |= (1 << rdpa_fc_act_spdt_gen);
    if (src_actions_vector & (1 << FLOW_BASED_ACTION_VECTOR_VXLAN))
        dst_actions_vector |= (1 << rdpa_fc_act_vxlan_tunnel);
    if (src_actions_vector & (1 << FLOW_BASED_ACTION_VECTOR_L2TP))
        dst_actions_vector |= (1 << rdpa_fc_act_l2tp_tunnel);
    if (src_actions_vector & (1 << FLOW_BASED_ACTION_VECTOR_SKIP_HDR_COPY))
        dst_actions_vector |= (1 << rdpa_fc_act_skip_hdr_copy);
    if (src_actions_vector & (1 << FLOW_BASED_ACTION_VECTOR_SKIP_L2_HDR_COPY))
        dst_actions_vector |= (1 << rdpa_fc_act_skip_l2_hdr_copy);

    *rdpa_actions_vector = dst_actions_vector;
}

static void _map_rdpa_to_rdd_actions(rdd_fc_context_t *ctx, natc_result_entry_t *entry, rdpa_traffic_dir conn_dir)
{
    uint32_t rdd_actions_vector;

    rdd_map_rdpa_to_rdd_actions(ctx->actions_vector, &rdd_actions_vector, conn_dir, ctx->to_eth, ctx->qos_method, ((ctx->drop_eligibility >> 1) & 1));
    if (ctx->actions_vector & (1 << rdpa_fc_act_pppoe_passthrough))
        entry->flow_cache_context.is_l2_pppoe_passthrough = 1;

    if (ctx->actions_vector & (1 << rdpa_fc_act_nat))
    {
        if (ctx->nat_ip.family == bdmf_ip_family_ipv4)
        {
            if (conn_dir == rdpa_dir_ds)
                rdd_actions_vector |= (1 << FLOW_BASED_ACTION_VECTOR_NAT_DS);
            else
                rdd_actions_vector |= (1 << FLOW_BASED_ACTION_VECTOR_NAT_US);
        }
        else
        {
            rdd_actions_vector |= (1 << FLOW_BASED_ACTION_VECTOR_NAT_66);
            entry->flow_cache_context.is_ctx_ext = 1;
        }
    }

    if (ctx->actions_vector & (1 << rdpa_fc_act_mapt))
        entry->flow_cache_context.is_ctx_ext = 1;

    /* service_queue_id and tunnel_index share the same bits / only one of them should be set */
    if (ctx->actions_vector & (1 << rdpa_fc_act_service_q))
        entry->flow_cache_context.service_queue = ctx->service_queue_id;
    else
        entry->flow_cache_context.tunnel_id = ctx->tunnel_index;

    entry->flow_cache_context.actions_vector = rdd_actions_vector;
}

static void _map_rdd_to_rdpa_actions(natc_result_entry_t *entry, rdd_fc_context_t *ctx)
{
    uint32_t rdpa_actions_vector;

    rdd_map_rdd_to_rdpa_actions(entry->flow_cache_context.actions_vector, &rdpa_actions_vector,
        entry->flow_cache_context.is_l2_pppoe_passthrough);

    if ((entry->flow_cache_context.actions_vector & (1 << FLOW_BASED_ACTION_VECTOR_NAT_DS)) || (entry->flow_cache_context.actions_vector & (1 << FLOW_BASED_ACTION_VECTOR_NAT_US)))
    {
        rdpa_actions_vector |= (1 << rdpa_fc_act_nat);
        ctx->nat_ip.family = bdmf_ip_family_ipv4;
    }
    if (entry->flow_cache_context.actions_vector & (1 << FLOW_BASED_ACTION_VECTOR_NAT_66))
    {
        rdpa_actions_vector |= (1 << rdpa_fc_act_nat);
        ctx->nat_ip.family = bdmf_ip_family_ipv6;
    }

    /* service_queue_id and tunnel_index share the same bits / only one of them should be set */
    if (entry->flow_cache_context.actions_vector & (1 << FLOW_BASED_ACTION_VECTOR_SERVICE_QUEUE))
        ctx->service_queue_id = entry->flow_cache_context.service_queue;
    else
        ctx->tunnel_index = entry->flow_cache_context.tunnel_id;

    /* extract qos method based on action vector */
    if ((entry->flow_cache_context.actions_vector & (1 << FLOW_BASED_ACTION_VECTOR_QOS_MAPPING_DS)) ||
        (entry->flow_cache_context.actions_vector & (1 << FLOW_BASED_ACTION_VECTOR_QOS_MAPPING_US)))
        ctx->qos_method = rdpa_qos_method_pbit;
    else
        ctx->qos_method = rdpa_qos_method_flow;

    ctx->actions_vector = rdpa_actions_vector;
}

#if defined(CONFIG_RNR_UNKNOWN_UCAST_FLOODING)
void rdd_ip_class_result_entry_compose_flood_master(rdd_fc_context_t *ctx, uint8_t *entry, rdpa_traffic_dir dir)
{
    natc_result_entry_t context_entry = {};

    context_entry.flow_cache_context.is_flood = ctx->is_flood;
    context_entry.flow_cache_context.tx_flow = ctx->tx_flow;
    context_entry.flow_cache_context.to_eth = ctx->to_eth; 
    context_entry.flow_cache_context.is_group_master = 1;
    context_entry.flow_cache_context.policer_id = -1;

    context_entry.flow_cache_context.clients_vector = ctx->clients_vector;
    context_entry.flow_cache_context.fwd_and_trap = ctx->fwd_and_trap;
    context_entry.flow_cache_context.is_routed = ctx->is_routed;
    context_entry.flow_cache_context.max_pkt_len = ctx->max_pkt_len;
    context_entry.flow_cache_context.egress_vport = ctx->tx_flow;
    
    memcpy(entry, &context_entry, sizeof(natc_result_entry_t));

#ifdef FIRMWARE_LITTLE_ENDIAN
    SWAPBYTES(entry, sizeof(natc_result_entry_t));
#endif
}
#endif

void rdd_ip_class_result_entry_compose(rdd_fc_context_t *ctx, uint8_t *entry, rdpa_traffic_dir dir)
{
    natc_result_entry_t context_entry = {};
    uint16_t drop_eligibility;

    _map_rdpa_to_rdd_actions(ctx, &context_entry, dir);

    RDD_BTRACE("dst_actions_vector 0x%x, ctx %px\n", context_entry.flow_cache_context.actions_vector, ctx);

    context_entry.flow_cache_context.to_eth = ctx->to_eth;
    context_entry.flow_cache_context.fwd_action = ctx->fwd_action;
    context_entry.flow_cache_context.cpu_reason = ctx->trap_reason - rdpa_cpu_rx_reason_udef_0;
    context_entry.flow_cache_context.dscp_value = ctx->dscp_value;
    context_entry.flow_cache_context.ecn_value = ctx->ecn_value;
    context_entry.flow_cache_context.nat_port = ctx->nat_port;
    context_entry.flow_cache_context.ip_checksum_delta = ctx->ip_checksum_delta;
    context_entry.flow_cache_context.l4_checksum_delta = ctx->l4_checksum_delta;
    context_entry.flow_cache_context.nat_ip = ctx->nat_ip.addr.ipv4;
#if defined(CONFIG_RUNNER_GDX_SUPPORT)
    context_entry.flow_cache_context.is_gdx_tx = ctx->is_gdx_tx;
#endif
    context_entry.flow_cache_context.ssid = ctx->ssid;
    context_entry.flow_cache_context.outer_vid_offset = ctx->ovid_offset;
    context_entry.flow_cache_context.outer_pbit_remap_action = ctx->opbit_action;
    context_entry.flow_cache_context.inner_pbit_remap_action = ctx->ipbit_action;
    context_entry.flow_cache_context.policer_id = ctx->policer_id;
    context_entry.flow_cache_context.l2_offset = ctx->l2_hdr_offset;
    context_entry.flow_cache_context.l2_size = ctx->l2_hdr_size - RDD_LAYER2_HEADER_MINIMUM_LENGTH;
    context_entry.flow_cache_context.l2_header_number_of_tags = ctx->l2_hdr_number_of_tags;
    context_entry.flow_cache_context.params_union = ctx->traffic_class;  /*queue*/
    context_entry.flow_cache_context.tx_flow = ctx->tx_flow;
    context_entry.flow_cache_context.flow_prio_or_metadata_1_1 = 0;
    context_entry.flow_cache_context.is_ucast = 1; /* default */

    if (ctx->to_eth && (ctx->tx_flow >= RDD_CPU_VPORT_FIRST && ctx->tx_flow <= RDD_CPU_VPORT_LAST))
    {
        uint8_t metadata_0_0 = 0, metadata_0_1 = 0;  /* is_chain indication */
        uint16_t metadata_1_0;
        uint8_t metadata_1_1 = 0, metadata_1_2 = 0;

        /* Today support only WLAN */
        context_entry.flow_cache_context.egress_cpu_vport = 1;

#if defined(CONFIG_RUNNER_GDX_SUPPORT) /* TX */
        if (ctx->is_gdx_tx)
        {
            metadata_0_1 = ctx->gdx_prio;

            metadata_1_0 = ctx->gdx_ctx_data & METADATA_1_0_MASK;
            metadata_1_1 = (ctx->gdx_ctx_data >> METADATA_1_0_WIDTH) & METADATA_1_1_MASK;
            metadata_1_2 = (ctx->gdx_ctx_data >> (METADATA_1_0_WIDTH + METADATA_1_1_WIDTH)) & METADATA_1_2_MASK;

            context_entry.flow_cache_context.gdx_ctx_data_15_14 = metadata_1_1;
            context_entry.flow_cache_context.gdx_cdx_data_3_0 = metadata_1_2;
            context_entry.flow_cache_context.gdx_ctx_data_13_4 = metadata_1_0;
            context_entry.flow_cache_context.gdx_priority = metadata_0_1;
            context_entry.flow_cache_context.tc = metadata_0_1;
        }
        else
#endif
        {
            if (ctx->wfd.nic_ucast.is_wfd) /* Can be either per-client or per-ssid (multicast with WMF disabled) */
            {
                context_entry.flow_cache_context.tc = ctx->wfd.nic_ucast.wfd_prio;
                context_entry.flow_cache_context.is_wfd = 1;
                /* In case of WMF disabled, we have a flow per SSID which is handled as a multicast flow by WFD */
                context_entry.flow_cache_context.is_ucast = ctx->wfd.nic_ucast.is_wmf_enabled;

                if (ctx->wfd.nic_ucast.is_chain)
                {
                    metadata_0_0 = ctx->wfd.nic_ucast.priority;
                    metadata_0_1 = 1; /* is_chain indication */
                    /* break chain_id to metadata */
                    metadata_1_0 = ctx->wfd.nic_ucast.chain_idx & METADATA_1_0_MASK;
                    metadata_1_1 = (ctx->wfd.nic_ucast.chain_idx >> METADATA_1_0_WIDTH) & METADATA_1_1_MASK;
                    metadata_1_2 = (ctx->wfd.nic_ucast.chain_idx >> (METADATA_1_0_WIDTH + METADATA_1_1_WIDTH)) & METADATA_1_2_MASK;
                }
                else
                {
                    metadata_0_0 = ctx->wfd.dhd_ucast.priority;
                    metadata_1_0 = ctx->wfd.dhd_ucast.flowring_idx;
                }
            }
            else
            {
                context_entry.flow_cache_context.is_wfd = 0;
                metadata_0_0 = ctx->rnr.priority;
                metadata_1_0 = ctx->rnr.flowring_idx;
                metadata_1_1 = ctx->rnr.flow_prio;
            }
            context_entry.flow_cache_context.flow_prio_or_metadata_1_1 = metadata_1_1;
            context_entry.flow_cache_context.metadata_1_2 = metadata_1_2;
            context_entry.flow_cache_context.params_union = metadata_0_0 << 11 | metadata_0_1 << 10 | metadata_1_0;
        }
    }
    else
    {
        context_entry.flow_cache_context.tc = 0; /* TODO */
    }

#if defined(CONFIG_BCM_SPDSVC_SUPPORT)
    if (ctx->is_tcpspdtest)
    {
        /* In order to optimize processing path, we want to handle any type of speed service or speed test flows in
         * cpu path after processing is done. For that purpose, we mark a fake the egress_cpu_vport */
        context_entry.flow_cache_context.egress_cpu_vport = 1;
    }
#endif

    context_entry.flow_cache_context.l2_header = ctx->l2_header[0];
    context_entry.flow_cache_context.l2_header_1 = ctx->l2_header[1];
    context_entry.flow_cache_context.l2_header_2 = ctx->l2_header[2];
    context_entry.flow_cache_context.l2_header_3 = ctx->l2_header[3];
    context_entry.flow_cache_context.l2_header_4 = ctx->l2_header[4];
    context_entry.flow_cache_context.l2_header_5 = ctx->l2_header[5];
    context_entry.flow_cache_context.l2_header_6 = ctx->l2_header[6];
    context_entry.flow_cache_context.l2_header_7 = ctx->l2_header[7];
    context_entry.flow_cache_context.l2_header_8 = ctx->l2_header[8];
    context_entry.flow_cache_context.l2_header_9 = ctx->l2_header[9];
    context_entry.flow_cache_context.l2_header_10 = ctx->l2_header[10];
    context_entry.flow_cache_context.l2_header_11 = ctx->l2_header[11];
    context_entry.flow_cache_context.l2_header_12 = ctx->l2_header[12];
    context_entry.flow_cache_context.l2_header_13 = ctx->l2_header[13];
    context_entry.flow_cache_context.l2_header_14 = ctx->l2_header[14];
    context_entry.flow_cache_context.l2_header_15 = ctx->l2_header[15];
    context_entry.flow_cache_context.l2_header_16 = ctx->l2_header[16];
    context_entry.flow_cache_context.l2_header_17 = ctx->l2_header[17];
    context_entry.flow_cache_context.l2_header_18 = ctx->l2_header[18];
    context_entry.flow_cache_context.l2_header_19 = ctx->l2_header[19];
    context_entry.flow_cache_context.l2_header_20 = ctx->l2_header[20];
    context_entry.flow_cache_context.l2_header_21 = ctx->l2_header[21];
    context_entry.flow_cache_context.l2_header_22 = ctx->l2_header[22];
    context_entry.flow_cache_context.l2_header_23 = ctx->l2_header[23];
    context_entry.flow_cache_context.l2_header_24 = ctx->l2_header[24];
    context_entry.flow_cache_context.l2_header_25 = ctx->l2_header[25];
    context_entry.flow_cache_context.l2_header_26 = ctx->l2_header[26];
    context_entry.flow_cache_context.l2_header_27 = ctx->l2_header[27];
    context_entry.flow_cache_context.l2_header_28 = ctx->l2_header[28];
    context_entry.flow_cache_context.l2_header_29 = ctx->l2_header[29];

    drop_eligibility = ctx->drop_eligibility;
    context_entry.flow_cache_context.drop_eligibility_en = (drop_eligibility >> 1) & 0x1;
    context_entry.flow_cache_context.drop_eligibility = drop_eligibility & 0x1;
    
    context_entry.flow_cache_context.pathstat_idx  = ctx->pathstat_idx;

#if defined(CONFIG_RNR_UNKNOWN_UCAST_FLOODING)
    context_entry.flow_cache_context.is_flood = ctx->is_flood;
    if (ctx->is_flood)
        context_entry.flow_cache_context.is_group_master = ctx->is_group_master;
#endif
    
    /* do not overwrite reserved value 0 */
    if ((ctx->pathstat_idx != 0) && (ctx->pathstat_idx < RDD_MAX_PKT_LEN_TABLE_SIZE))
    {
        RDD_BYTES_2_BITS_WRITE_G(ctx->max_pkt_len, RDD_MAX_PKT_LEN_TABLE_ADDRESS_ARR, ctx->pathstat_idx);
    }

#if defined(CONFIG_BCM_SPDSVC_SUPPORT)
    context_entry.flow_cache_context.is_tcpspdtest = ctx->is_tcpspdtest;

    if (ctx->is_tcpspdtest ||
        /* XXX: Need to change the context to store type of the test (tcp/udp/spdsvc) (SWBCACPE-43809) */
        (ctx->actions_vector & (1 << rdpa_fc_act_spdsvc)))
    {
        /* nat_port is not used when rdpa_fc_act_spdsvc is set */
        context_entry.flow_cache_context.nat_port_or_spdtest_stream_id = ((ctx->spdtest_stream_id & 0x7) << 1) | (ctx->tcpspdtest_is_upload & 0x1);
    }
#endif

#if defined(SCORE_SUPPORT)
    context_entry.flow_cache_context.is_score = ctx->is_score;
    if (ctx->is_score)
    {
        /* union with ctx->l2_header */
        context_entry.flow_cache_context.score_stream_incarn = ctx->score_stream_incarn;
        context_entry.flow_cache_context.score_stream_dir = ctx->score_stream_dir;
        context_entry.flow_cache_context.score_stream_id = ctx->score_stream_id;
        context_entry.flow_cache_context.score_dcp_bitmask = ctx->score_dcp_bitmask;
    }
#endif

    memcpy(entry, &context_entry, sizeof(natc_result_entry_t));

#ifdef FIRMWARE_LITTLE_ENDIAN
    SWAPBYTES(entry, sizeof(natc_result_entry_t));
#endif
}

#if defined(CONFIG_RNR_UNKNOWN_UCAST_FLOODING)
static void rdd_ip_class_result_entry_decompose_flood_master(rdd_fc_context_t *ctx, natc_result_entry_t *context_entry)
{
    ctx->is_flood = context_entry->flow_cache_context.is_flood;
    ctx->tx_flow = context_entry->flow_cache_context.tx_flow;
    ctx->to_eth = context_entry->flow_cache_context.to_eth; 
    ctx->max_pkt_len = context_entry->flow_cache_context.max_pkt_len; 
    ctx->policer_id = -1;
    ctx->clients_vector = context_entry->flow_cache_context.clients_vector;
    ctx->fwd_and_trap = context_entry->flow_cache_context.fwd_and_trap;
    ctx->is_routed = context_entry->flow_cache_context.is_routed;
    ctx->is_group_master = 1;
}
#endif

void rdd_ip_class_result_entry_decompose(rdd_fc_context_t *ctx, uint8_t *entry)
{
    natc_result_entry_t context_entry;
    uint8_t drop_eligibility;

    RDD_BTRACE("ctx %px, entry %px\n", ctx, entry);

#ifdef FIRMWARE_LITTLE_ENDIAN
    SWAPBYTES(entry, sizeof(natc_result_entry_t));
#endif
    memcpy(&context_entry, entry, sizeof(natc_result_entry_t));
#if defined(CONFIG_RNR_UNKNOWN_UCAST_FLOODING)
    if (context_entry.flow_cache_context.is_flood && context_entry.flow_cache_context.is_group_master)
    {
        return rdd_ip_class_result_entry_decompose_flood_master(ctx, &context_entry);
    }

    ctx->is_flood = context_entry.flow_cache_context.is_flood;
    if (ctx->is_flood)
    {
        ctx->is_group_master = context_entry.flow_cache_context.is_group_master;
    }
#endif
    _map_rdd_to_rdpa_actions(&context_entry, ctx);

    ctx->fwd_action = context_entry.flow_cache_context.fwd_action;
    ctx->trap_reason = context_entry.flow_cache_context.cpu_reason + rdpa_cpu_rx_reason_udef_0;
#if defined(CONFIG_RUNNER_GDX_SUPPORT)
    ctx->is_gdx_tx = context_entry.flow_cache_context.is_gdx_tx;
#endif
    ctx->nat_port = context_entry.flow_cache_context.nat_port;
    ctx->nat_ip.addr.ipv4 = context_entry.flow_cache_context.nat_ip;
    ctx->ovid_offset = context_entry.flow_cache_context.outer_vid_offset;
    ctx->opbit_action = context_entry.flow_cache_context.outer_pbit_remap_action;
    ctx->ipbit_action = context_entry.flow_cache_context.inner_pbit_remap_action;
    ctx->dscp_value = context_entry.flow_cache_context.dscp_value;
    ctx->ecn_value = context_entry.flow_cache_context.ecn_value;
    ctx->policer_id = context_entry.flow_cache_context.policer_id;
    ctx->ssid = context_entry.flow_cache_context.ssid;
    ctx->l2_hdr_offset = context_entry.flow_cache_context.l2_offset;
    ctx->l2_hdr_size = context_entry.flow_cache_context.l2_size + RDD_LAYER2_HEADER_MINIMUM_LENGTH;
    ctx->l2_hdr_number_of_tags = context_entry.flow_cache_context.l2_header_number_of_tags;
    ctx->traffic_class = context_entry.flow_cache_context.params_union; /*queue*/
    ctx->tx_flow = context_entry.flow_cache_context.tx_flow;
    ctx->ip_checksum_delta = context_entry.flow_cache_context.ip_checksum_delta;
    ctx->l4_checksum_delta = context_entry.flow_cache_context.l4_checksum_delta;
    ctx->to_eth = context_entry.flow_cache_context.to_eth;
    
    if (ctx->to_eth && (ctx->tx_flow > RDD_CPU_VPORT_FIRST && ctx->tx_flow <= RDD_CPU_VPORT_LAST))
    {
        uint8_t metadata_0_0, metadata_0_1;
        uint16_t metadata_1_0;
        uint8_t metadata_1_1, metadata_1_2;

        /* Today support only WLAN */
        ctx->wfd.nic_ucast.wfd_prio = context_entry.flow_cache_context.tc;
        ctx->wfd.nic_ucast.is_wfd = context_entry.flow_cache_context.is_wfd;
        ctx->wfd.nic_ucast.is_wmf_enabled = context_entry.flow_cache_context.is_ucast;
        metadata_0_0 = (context_entry.flow_cache_context.params_union & 0x7800) >> 11;
        metadata_0_1 = (context_entry.flow_cache_context.params_union & 0x400) >> 10;
        metadata_1_0 = context_entry.flow_cache_context.params_union & METADATA_1_0_MASK;
        metadata_1_1 = context_entry.flow_cache_context.flow_prio_or_metadata_1_1;
        metadata_1_2 = context_entry.flow_cache_context.metadata_1_2;
        ctx->wfd.nic_ucast.is_chain = metadata_0_1;
        ctx->wfd.nic_ucast.priority = metadata_0_0;
#if defined(CONFIG_RUNNER_GDX_SUPPORT)
        if (ctx->is_gdx_tx)
        {
            ctx->gdx_prio = metadata_0_1;
            ctx->gdx_ctx_data = (metadata_1_2 << (METADATA_1_0_WIDTH + METADATA_1_1_WIDTH)) |
                (metadata_1_1 << METADATA_1_0_WIDTH) | metadata_1_0;
        }
        else
#endif
        {
            if (ctx->wfd.nic_ucast.is_chain)
            {
                ctx->wfd.nic_ucast.chain_idx = (metadata_1_2 << (METADATA_1_0_WIDTH + METADATA_1_1_WIDTH)) |
                    (metadata_1_1 << METADATA_1_0_WIDTH) | (metadata_1_0 & METADATA_1_0_MASK);
            }
            else if (ctx->wfd.nic_ucast.is_wfd)
            {
                ctx->wfd.dhd_ucast.flowring_idx = metadata_1_0;
                ctx->wfd.dhd_ucast.priority = metadata_0_0;
                ctx->wfd.dhd_ucast.wfd_prio = context_entry.flow_cache_context.tc;
            }
            else
            {
                ctx->rnr.flow_prio = metadata_1_1;
                ctx->rnr.priority = metadata_0_0;
                ctx->rnr.flowring_idx = metadata_1_0;
            }
        }
    }

    ctx->l2_header[0] = context_entry.flow_cache_context.l2_header;
    ctx->l2_header[1] = context_entry.flow_cache_context.l2_header_1;
    ctx->l2_header[2] = context_entry.flow_cache_context.l2_header_2;
    ctx->l2_header[3] = context_entry.flow_cache_context.l2_header_3;
    ctx->l2_header[4] = context_entry.flow_cache_context.l2_header_4;
    ctx->l2_header[5] = context_entry.flow_cache_context.l2_header_5;
    ctx->l2_header[6] = context_entry.flow_cache_context.l2_header_6;
    ctx->l2_header[7] = context_entry.flow_cache_context.l2_header_7;
    ctx->l2_header[8] = context_entry.flow_cache_context.l2_header_8;
    ctx->l2_header[9] = context_entry.flow_cache_context.l2_header_9;
    ctx->l2_header[10] = context_entry.flow_cache_context.l2_header_10;
    ctx->l2_header[11] = context_entry.flow_cache_context.l2_header_11;
    ctx->l2_header[12] = context_entry.flow_cache_context.l2_header_12;
    ctx->l2_header[13] = context_entry.flow_cache_context.l2_header_13;
    ctx->l2_header[14] = context_entry.flow_cache_context.l2_header_14;
    ctx->l2_header[15] = context_entry.flow_cache_context.l2_header_15;
    ctx->l2_header[16] = context_entry.flow_cache_context.l2_header_16;
    ctx->l2_header[17] = context_entry.flow_cache_context.l2_header_17;
    ctx->l2_header[18] = context_entry.flow_cache_context.l2_header_18;
    ctx->l2_header[19] = context_entry.flow_cache_context.l2_header_19;
    ctx->l2_header[20] = context_entry.flow_cache_context.l2_header_20;
    ctx->l2_header[21] = context_entry.flow_cache_context.l2_header_21;
    ctx->l2_header[22] = context_entry.flow_cache_context.l2_header_22;
    ctx->l2_header[23] = context_entry.flow_cache_context.l2_header_23;
    ctx->l2_header[24] = context_entry.flow_cache_context.l2_header_24;
    ctx->l2_header[25] = context_entry.flow_cache_context.l2_header_25;
    ctx->l2_header[26] = context_entry.flow_cache_context.l2_header_26;
    ctx->l2_header[27] = context_entry.flow_cache_context.l2_header_27;
    ctx->l2_header[28] = context_entry.flow_cache_context.l2_header_28;
    ctx->l2_header[29] = context_entry.flow_cache_context.l2_header_29;
    drop_eligibility = context_entry.flow_cache_context.drop_eligibility_en << 1;
    drop_eligibility |= context_entry.flow_cache_context.drop_eligibility;
    ctx->drop_eligibility = drop_eligibility;
    
    ctx->pathstat_idx = context_entry.flow_cache_context.pathstat_idx;

    if ((ctx->pathstat_idx != 0) && (ctx->pathstat_idx < RDD_MAX_PKT_LEN_TABLE_SIZE))
    {
        RDD_BYTES_2_BITS_READ_G(ctx->max_pkt_len, RDD_MAX_PKT_LEN_TABLE_ADDRESS_ARR, ctx->pathstat_idx);
    }
    else
    {
        ctx->max_pkt_len = DUMMY_MAX_PKT_LEN;
    }

#if defined(SCORE_SUPPORT)
    ctx->is_score = context_entry.flow_cache_context.is_score;
    if (ctx->is_score)
    {
        ctx->score_stream_incarn = context_entry.flow_cache_context.score_stream_incarn;
        ctx->score_stream_dir = context_entry.flow_cache_context.score_stream_dir;
        ctx->score_stream_id = context_entry.flow_cache_context.score_stream_id;
        ctx->score_dcp_bitmask = context_entry.flow_cache_context.score_dcp_bitmask;
    }
#endif

#if defined(CONFIG_BCM_SPDSVC_SUPPORT)
    ctx->is_tcpspdtest = context_entry.flow_cache_context.is_tcpspdtest;
    if (ctx->is_tcpspdtest || (ctx->actions_vector & (1 << rdpa_fc_act_spdsvc)))
    {
        ctx->spdtest_stream_id = (context_entry.flow_cache_context.nat_port_or_spdtest_stream_id >> 1) & 0x7;
    }
    if (ctx->is_tcpspdtest)
    {
        ctx->tcpspdtest_is_upload = context_entry.flow_cache_context.nat_port_or_spdtest_stream_id & 0x1;
    }
#endif
}

