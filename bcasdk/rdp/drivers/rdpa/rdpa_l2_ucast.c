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

/*
 * rdpa_l2_ucast.c
 *
 *  Created on: May 25, 2015
 *      Author: vyadav
 */

#include <bdmf_dev.h>
#include <rdpa_api.h>
#include "rdpa_int.h"
#include <rdd.h>
#include "rdpa_egress_tm_inline.h"
#include "rdpa_rdd_inline.h"
#include "rdp_drv_qm.h"
#include "rdpa_l2_ucast.h"
#include "rdpa_ucast_ex.h"
#include "rdpa_cpu_ex.h"
#include "rdd_init.h"
#include "rdpa_egress_tm_ex.h"
#include "rdp_drv_natc.h"


#include "rdpa_flow_idx_pool.h"
#if CHIP_VER >= RDP_GEN_62
#include "xrdp_autogens.h"
#define MAX_NUM_OF_PATH_STAT 128
typedef struct
{
    uint64_t packets;           /**< Last raw HW packet count */
    uint64_t bytes;             /**< Last raw HW byte count */
    int32_t pkt_wrap_credit;    /**< Wraps seen in the raw count, not yet reported by the overflow FIFO */
    int32_t byte_wrap_credit;
} rdpa_pathstat_t;
rdpa_pathstat_t path_stat_cnt[MAX_NUM_OF_PATH_STAT][NUM_OF_NATC_ENGINES];
/* Adjust these for Redwood 40/48 bits*/
#define RDPA_PATHSTATS_PKT_CNT_BITS     (28)
#define RDPA_PATHSTATS_BYT_CNT_BITS     (36)
#define RDPA_PATHSTATS_PKT_CNT_MAX      (1ULL << RDPA_PATHSTATS_PKT_CNT_BITS)
#define RDPA_PATHSTATS_BYT_CNT_MAX      (1ULL << RDPA_PATHSTATS_BYT_CNT_BITS)
#define RDPA_PATHSTATS_PKT_CNT_MASK     (RDPA_PATHSTATS_PKT_CNT_MAX - 1)
#define RDPA_PATHSTATS_BYT_CNT_MASK     (RDPA_PATHSTATS_BYT_CNT_MAX - 1)

#endif

#if defined(BCM63158)
extern void flow_result_egress_phy_set(port_drv_priv_t *, FC_UCAST_FLOW_CONTEXT_ENTRY_STRUCT *, FC_UCAST_FLOW_CONTEXT_ETH_XTM_ENTRY_STRUCT *, int);
#endif

/***************************************************************************
 * l2_ucast object type
 **************************************************************************/

/* l2_ucast object private data */
typedef struct {
    uint32_t num_flows;     /**< Number of configured L2 flows */
    rdpa_flow_idx_pool_t *flow_idx_pool_p;
    flow_display_info_t  *flow_disp_info_p;
#if defined(CONFIG_BCM_RDPA_CNTXT_EXT_SUPPORT)
    uint32_t             *cntx_ext_flow_idx_p;
#endif
} l2_ucast_drv_priv_t;

static struct bdmf_object *l2_ucast_object;
static DEFINE_BDMF_FASTLOCK(l2_ucast_lock);
static int is_idx_pool_local;

static int _l2_ucast_read_rdd_flow_result(bdmf_index index, rdpa_l2_flow_info_t *info, rdd_fc_context_t *rdd_l2_flow);
#if defined(CONFIG_RNR_UNKNOWN_UCAST_FLOODING)
static int _l2_ucast_read_rdd_master_flow_flood(bdmf_index index, rdpa_l2_flow_info_t *info, rdd_fc_context_t *rdd_l2_flow);
#endif

static void _l2_ucast_prepare_rdpa_ip_flow_key(rdpa_l2_flow_key_t *dst_entry, const rdd_l2_flow_key_t *src_entry)
{
    memcpy(&dst_entry->src_mac, &src_entry->src_mac, sizeof(bdmf_mac_t));
    memcpy(&dst_entry->dst_mac, &src_entry->dst_mac, sizeof(bdmf_mac_t));
    dst_entry->vtag0 = src_entry->vtag0;
    dst_entry->vtag1 =  src_entry->vtag1;
    dst_entry->vtag_num = src_entry->vtag_num;
    dst_entry->eth_type = src_entry->eth_type;
    dst_entry->tos = src_entry->tos;
    dst_entry->dir = src_entry->dir;
    dst_entry->tcp_pure_ack = src_entry->tcp_pure_ack;
    dst_entry->is_llc_snap = src_entry->is_llc_snap;
    dst_entry->is_ctx_ext = src_entry->is_ctx_ext;
    dst_entry->port_ingress_obj = _port_obj_get_by_vport(src_entry->lookup_port);
#if defined(CONFIG_RNR_UNKNOWN_UCAST_FLOODING)
    dst_entry->client_idx = src_entry->client_idx;
#endif
    dst_entry->wan_flow = src_entry->wan_flow;
    dst_entry->reserved_is_flood_mcast = src_entry->reserved_is_flood_mcast;
}

static int _l2_ucast_read_rdd_flow(bdmf_index index, rdpa_l2_flow_info_t *info)
{
    int rc;
    rdd_fc_context_t rdd_l2_flow = {};
    rdd_l2_flow_key_t rdd_key_entry = {};
    rdd_ctx_size ctx_size;
#if defined(CONFIG_RNR_UNKNOWN_UCAST_FLOODING)
    FC_UCAST_FLOW_CONTEXT_ENTRY_STRUCT *rdd_ucast_all = &rdd_l2_flow.fc_ucast_flow_context_entry;
#endif
#if defined(CONFIG_RUNNER_FPI)
    natc_flow_id_t natc_flow_id = {.word = index};
#endif

    memset(info, 0, sizeof(*info));

    rc = rdd_l2_connection_entry_get(index, &rdd_key_entry, &index, &ctx_size);
    if (rc)
    {
        return BDMF_ERR_NOENT;
    }

    _l2_ucast_prepare_rdpa_ip_flow_key(&info->key, &rdd_key_entry);

    /* init "cmd_list_length" from ctx_size (see rdd_var_ctx_size_to_cmd_list_len()).
     * Final value for the is_ctx_ext early-return; otherwise re-derived after the context read. */
#if CHIP_VER >= RDP_GEN_60 && defined(USE_NATC_VAR_CONTEXT_LEN)
    info->result.cmd_list_length = rdd_var_ctx_size_to_cmd_list_len(ctx_size, info->key.is_ctx_ext);
#endif

#if defined(CONFIG_BCM_RDPA_CNTXT_EXT_SUPPORT)
    if (info->key.is_ctx_ext)
    {
        info->key.dir = rdpa_dir_us;
        /* just dynamic context -> no static context to read */
        return 0;
    }
#endif

    rc = rdd_l2_context_entry_get(index, &rdd_l2_flow);
    if (rc || !rdd_l2_flow.fc_ucast_flow_context_entry.is_l2_accel ||
        rdd_l2_flow.fc_ucast_flow_context_entry.multicast_flag)
    {
        return BDMF_ERR_NOENT;
    }

    info->key.dir = rdd_l2_flow.fc_ucast_flow_context_entry.connection_direction;

#if defined(CONFIG_RNR_UNKNOWN_UCAST_FLOODING)
    if (rdd_ucast_all->is_flood && info->key.client_idx == 0)
    {
        info->result.is_group_master = 1;
        rc = _l2_ucast_read_rdd_master_flow_flood(index, info, &rdd_l2_flow);
    }
    else
#endif
    {
        info->result.is_group_master = 0;
        rc = _l2_ucast_read_rdd_flow_result(index, info, &rdd_l2_flow);
    }

#if CHIP_VER >= RDP_GEN_60 && defined(USE_NATC_VAR_CONTEXT_LEN)
    /* Override cmd_list_length set by the read helpers above (from the non-host-owned
     * command_list_length_32) with the ctx_size-derived value (see rdd_var_ctx_size_to_cmd_list_len()). */
    info->result.cmd_list_length = rdd_var_ctx_size_to_cmd_list_len(ctx_size, 0);
#endif

#if defined(CONFIG_RUNNER_FPI)
    info->key.fpi_mode = natc_tbl_id_to_fpi_mode(natc_flow_id.tbl_idx);
#endif
    return rc;
}

#if defined(CONFIG_RNR_UNKNOWN_UCAST_FLOODING)
static int _l2_ucast_read_rdd_master_flow_flood(bdmf_index index, rdpa_l2_flow_info_t *info, rdd_fc_context_t *rdd_l2_flow)
{
    int32_t i;
    FC_UCAST_FLOW_CONTEXT_ENTRY_STRUCT *rdd_ucast_all = &(rdd_l2_flow->fc_ucast_flow_context_entry);
    FC_UCAST_FLOOD_CONTEXT_ENTRY_STRUCT *rdd_ucast_flood = (FC_UCAST_FLOOD_CONTEXT_ENTRY_STRUCT *)rdd_ucast_all;

    info->result.port_egress_obj = NULL; /* There is no egress port for the master flow */
    info->result.is_flood = rdd_ucast_all->is_flood;

    info->result.max_pkt_len = rdd_ucast_all->max_pkt_len;
    info->result.cmd_list_length = rdd_ucast_all->command_list_length_32 << 2;
    info->result.policer_obj = NULL;

    for (i = 0; i < RDPA_FLOOD_CLIENTS_SIZE_32; i++)
    {
        info->result.clients_vector[i] = rdd_ucast_flood->clients_vector[i];
    }
    info->result.fwd_and_trap = rdd_ucast_flood->fwd_and_trap;
    info->result.is_routed = rdd_ucast_flood->is_routed;
#if defined(POLICER_SUPPORT)
    if (rdd_ucast_all->policer_en)
    {
        bdmf_number key;
        bdmf_object_handle policer;
        int rc;

        rc = policer_sw_key_get(rdd_ucast_all->policer_id, &key);
        rc = rc ? rc : rdpa_policer_get(key, &policer);
        if (rc)
        {
            BDMF_TRACE_ERR("Cannot find policer %d , error: %d\n", rdd_ucast_all->policer_id, rc);
            info->result.policer_obj = NULL;
        }
        else
        {
            bdmf_put(policer);
            info->result.policer_obj = policer;
        }
    }
#endif

    /* RDD command list will never be bigger than RDPA command list array size */
    memcpy(info->result.cmd_list, rdd_ucast_all->command_list, sizeof(rdd_ucast_all->command_list));

    return BDMF_ERR_OK;
}
#endif

static int _l2_ucast_read_rdd_flow_result(bdmf_index index, rdpa_l2_flow_info_t *info, rdd_fc_context_t *rdd_l2_flow)
{
    FC_UCAST_FLOW_CONTEXT_ENTRY_STRUCT *rdd_ucast_all = &(rdd_l2_flow->fc_ucast_flow_context_entry);
    FC_UCAST_FLOW_CONTEXT_ETH_XTM_ENTRY_STRUCT *rdd_ucast_eth_xtm = &(rdd_l2_flow->fc_ucast_flow_context_eth_xtm_entry);
    FC_UCAST_FLOW_CONTEXT_WFD_NIC_ENTRY_STRUCT *rdd_ucast_wfd_nic = &(rdd_l2_flow->fc_ucast_flow_context_wfd_nic_entry);
    FC_UCAST_FLOW_CONTEXT_WFD_DHD_ENTRY_STRUCT *rdd_ucast_wfd_dhd = &(rdd_l2_flow->fc_ucast_flow_context_wfd_dhd_entry);
    FC_UCAST_FLOW_CONTEXT_RNR_DHD_ENTRY_STRUCT *rdd_ucast_rnr_dhd = &(rdd_l2_flow->fc_ucast_flow_context_rnr_dhd_entry);
    FC_UCAST_FLOW_CONTEXT_TUNNEL_ENTRY_STRUCT *rdd_ucast_tunnel = &rdd_l2_flow->fc_ucast_flow_context_tunnel_entry;
    port_drv_priv_t *port = NULL;
    uint32_t *ctx_ptr = (uint32_t *)rdd_ucast_all->command_list;
    int iii;

    if (rdd_ucast_all->drop) /* No Egress info for drop flows */
        goto l2_ucast_read_general_result;

    info->result.port_egress_obj = _port_obj_get_by_vport(rdd_ucast_all->vport);

    if (!info->result.port_egress_obj)
        BDMF_TRACE_RET(BDMF_ERR_PARM, "Invalid port object for vport %i\n", rdd_ucast_all->vport);

    port = (port_drv_priv_t *)bdmf_obj_data(info->result.port_egress_obj);

    switch (port->type)
    {
    case rdpa_port_wlan:
        info->result.wfd.nic_ucast.is_wfd = rdd_ucast_all->is_unicast_wfd_any;
        if (rdd_ucast_all->is_unicast_wfd_any)
        {
            /* WFD mode */
            info->result.queue_id = BDMF_INDEX_UNASSIGNED;
            info->result.wfd.nic_ucast.is_chain = rdd_ucast_all->is_unicast_wfd_nic;

            if (rdd_ucast_all->is_unicast_wfd_nic)
            {
                /* WFD NIC mode */
                info->result.wfd.nic_ucast.wfd_prio = rdd_ucast_all->wfd_prio;
                info->result.wfd.nic_ucast.wfd_idx = rdd_ucast_all->wfd_idx;
                info->result.wfd.nic_ucast.priority = rdd_ucast_all->priority;
                info->result.wfd.nic_ucast.chain_idx = rdd_ucast_wfd_nic->chain_idx;
            }
            else
            {
                /* WFD DHD mode */
                info->result.wfd.dhd_ucast.wfd_prio = rdd_ucast_all->wfd_prio;
                info->result.wfd.dhd_ucast.wfd_idx = rdd_ucast_all->wfd_idx;
                info->result.wfd.dhd_ucast.priority = rdd_ucast_all->priority;
                info->result.wfd.dhd_ucast.ssid = rdd_ucast_wfd_dhd->wifi_ssid;
                info->result.wfd.dhd_ucast.flowring_idx = rdd_ucast_wfd_dhd->flow_ring_id;
#ifdef XRDP_WLAN_L4S
                info->result.wfd.dhd_ucast.is_l4s = rdd_ucast_all->coupled_classic_queue;
#endif
            }
        }
        else
        {
            /* Runner DHD offload mode */
            info->result.rnr.radio_idx = rdd_ucast_rnr_dhd->radio_idx;
            info->result.rnr.priority = rdd_ucast_all->priority;
            info->result.rnr.ssid = rdd_ucast_rnr_dhd->wifi_ssid;
            info->result.rnr.flowring_idx = rdd_ucast_rnr_dhd->flow_ring_id;
            info->result.rnr.llcsnap_flag = rdd_ucast_rnr_dhd->llcsnap_flag;
            info->result.rnr.flow_prio = rdd_ucast_all->dhd_flow_priority;
#ifdef XRDP_WLAN_L4S
            info->result.rnr.is_l4s = rdd_ucast_all->coupled_classic_queue;
#endif
            info->result.port_egress_obj = _port_obj_get_by_vport(RDD_WLAN0_VPORT + rdd_ucast_rnr_dhd->radio_idx);
        }
        break;

#if defined(CONFIG_RUNNER_GDX_SUPPORT) /* TX */
    case rdpa_port_gdx:
        if (!rdd_ucast_all->is_gdx_tx)
            BDMF_TRACE_RET(BDMF_ERR_PARM, "Invalid GDX port object\n");
        {
            FC_UCAST_FLOW_CONTEXT_GDX_ENTRY_STRUCT *rdd_ucast_gdx = &(rdd_l2_flow->fc_ucast_flow_context_gdx_entry);
            info->result.is_gdx_tx = 1;
            info->result.gdx_prio = rdd_ucast_gdx->gdx_priority;
            info->result.gdx_ctx_data = rdd_ucast_gdx->gdx_ctx_data;
        }
        break;
#endif

    case rdpa_port_emac:
    case rdpa_port_sf2_emac:
        info->result.queue_id = BDMF_INDEX_UNASSIGNED;
        _rdpa_egress_tm_queue_id_by_lan_port_qm_queue(port->type, port->index, rdd_ucast_eth_xtm->queue, &info->result.queue_id);

#if defined(CONFIG_MULTI_IMP_SF2_LAG_PORT_SUPPORT)
        info->result.lag_port = rdd_ucast_eth_xtm->egress_info;
#endif
        break;

    case (rdpa_port_epon):
    case (rdpa_port_xepon):
    case (rdpa_port_gpon):
    case (rdpa_port_xgpon):
    case (rdpa_port_hsp):      
    case (rdpa_port_dsl):
    case (rdpa_port_epon_ae):
    case (rdpa_port_emac_ae):
        info->result.wan_flow = rdd_ucast_eth_xtm->egress_port;
        info->result.wan_flow_mode = rdd_ucast_eth_xtm->egress_info & 0x1;
        info->result.queue_id = BDMF_INDEX_UNASSIGNED;
        _rdpa_egress_tm_queue_id_by_wan_flow_port_qm_queue(&info->result.wan_flow, port->index, port->type, rdd_ucast_eth_xtm->queue,
            &info->result.queue_id);

        break;

    default:
        BDMF_TRACE_RET(BDMF_ERR_PARM, "Invalid port type %s\n", port->name);
    }

#if defined(CONFIG_RNR_UNKNOWN_UCAST_FLOODING)
    info->result.is_flood = rdd_ucast_all->is_flood;
#endif
    info->result.service_queue_id = rdd_ucast_all->service_queue_id;
    info->result.drop_eligibility = !rdd_ucast_all->is_wred_high_prio;
    info->result.cpu_reason = rdd_ucast_all->cpu_reason;

    info->result.is_service_queue = rdd_ucast_all->is_service_queue;

    info->result.is_tos_mangle = rdd_ucast_all->is_tos_mangle;
    info->result.cmd_list_length = rdd_ucast_all->command_list_length_32 << 2;
#if defined(POLICER_SUPPORT)
    if (rdd_ucast_all->policer_en)
    {
        bdmf_number key;
        bdmf_object_handle policer;
        int rc;

        rc = policer_sw_key_get(rdd_ucast_all->policer_id, &key);
        rc = rc ? rc : rdpa_policer_get(key, &policer);
        if (rc)
        {
            BDMF_TRACE_ERR("Cannot find policer %d , error: %d\n", rdd_ucast_all->policer_id, rc);
            info->result.policer_obj = NULL;
        }
        else
        {
            bdmf_put(policer);
            info->result.policer_obj = policer;
        }
    }
#endif
    info->result.pathstat_idx = rdd_ucast_all->pathstat_idx;
#if defined(SCORE_SUPPORT)
    info->result.score_stream_incarn = rdd_ucast_all->score_stream_incarn;
    info->result.score_stream_dir = rdd_ucast_all->score_stream_dir;
    info->result.score_stream_id = rdd_ucast_all->score_stream_id;
    info->result.score_dcp_bitmask = rdd_ucast_all->score_dcp_bitmask;
#endif
    info->result.is_ingqos_high_prio = rdd_ucast_all->is_ingqos_high_prio;

#if defined(CONFIG_DYNAMIC_LB_LAG_SUPPORT)
    if (rdd_ucast_all->is_lag)
    {
        info->result.is_lag = rdd_ucast_all->is_lag;
        info->result.lag_hash_idx = rdd_ucast_all->lag_hash_idx;
    }
#endif

#if CHIP_VER >= RDP_GEN_60
    info->result.cmd_list_data_length = (rdd_ucast_all->q_bytes_cnt << 2) -
        offsetof(FC_UCAST_FLOW_CONTEXT_ENTRY_STRUCT, command_list);
    info->result.tx_adjust = rdd_ucast_all->tx_adjust;
#else
    info->result.tos = rdd_ucast_all->tos;
#endif
    info->result.cntxt_ext = rdd_ucast_all->overflow;
    info->result.is_tunnel = rdd_ucast_all->is_tunnel;
    if (info->result.is_tunnel)
    {
        for (iii = 0; iii < TUNNEL_CTX_WORD_NUM; iii++)
            SWAPBYTES(((uint8_t *)(ctx_ptr + iii)),  sizeof(uint32_t));

        info->result.tunnel_inner_pkt_offset = rdd_ucast_tunnel->tunnel_inner_pkt_offset - PACKET_HEADER_OFFSET;
        info->result.tunnel_flowid = rdd_ucast_tunnel->tunnel_flowid;
        info->result.tunnel_key_offset = rdd_ucast_tunnel->tunnel_key_offset;
        info->result.tunnel_key_mask = rdd_ucast_tunnel->tunnel_key_mask;
    }
    else
    {
        /* RDD command list will never be bigger than RDPA command list array size */
        memcpy(info->result.cmd_list, rdd_ucast_all->command_list, sizeof(rdd_ucast_all->command_list));
    }

l2_ucast_read_general_result:

    info->result.drop = rdd_ucast_all->drop;
    info->result.is_routed = rdd_ucast_all->is_routed;
    info->result.is_l2_accel = rdd_ucast_all->is_l2_accel;
    info->result.max_pkt_len = rdd_ucast_all->max_pkt_len;
#if defined(CONFIG_RUNNER_FPI)
    info->result.vtag_check = rdd_ucast_all->vtag_check;
    info->result.vtag_value = rdd_ucast_all->vtag;
#endif
    return 0;
}

#if defined(CONFIG_RNR_UNKNOWN_UCAST_FLOODING) /* override cmd_list memory in case the l2_flooding master flow */
static int l2_ucast_prepare_rdd_ip_flow_flood_master_result(const rdpa_l2_flow_info_t * const info,
                                     rdd_fc_context_t *rdd_l2_flow, bdmf_boolean is_new_flow)
{
    if (is_new_flow)
    {
        int32_t i;
        FC_UCAST_FLOW_CONTEXT_ENTRY_STRUCT *rdd_ucast_all = &rdd_l2_flow->fc_ucast_flow_context_entry;
        FC_UCAST_FLOOD_CONTEXT_ENTRY_STRUCT *rdd_ucast_flood = (FC_UCAST_FLOOD_CONTEXT_ENTRY_STRUCT *)rdd_ucast_all;

        for (i = 0; i < RDPA_FLOOD_CLIENTS_SIZE_32; i++)
        {
            rdd_ucast_flood->clients_vector[i] = info->result.clients_vector[i];
        }
        rdd_ucast_flood->fwd_and_trap = info->result.fwd_and_trap;
        rdd_ucast_flood->is_routed = info->result.is_routed;

        rdd_ucast_all->max_pkt_len = info->result.max_pkt_len;
        rdd_ucast_all->is_flood = info->result.is_flood;
        rdd_ucast_all->is_l2_accel = info->result.is_l2_accel;
        rdd_ucast_all->connection_direction = info->key.dir;
        rdd_ucast_all->multicast_flag = 0;
        /* Explictly mark the valid and direction bit here itself
         * so we don't need to carry the direction all the way to rdd/natc etc. */
        rdd_ucast_all->valid = 1;

#if defined(POLICER_SUPPORT)
        if (info->result.policer_obj)
        {
            bdmf_number policer_idx;
            int rc, policer_hw_idx;

            BDMF_TRACE_DBG("%s:%d: call section:info->result.policer_obj()\n\r", __FUNCTION__, __LINE__);
            rc = rdpa_policer_index_get(info->result.policer_obj, &policer_idx);
            if (rc)
                BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "Cannot find policer %d\n", (int)policer_idx);

            policer_hw_idx = policer_hw_index_get(policer_idx);

            if (policer_hw_idx < 0 || policer_hw_idx >= RDD_POLICER_PARAMS_TABLE_SIZE)
                BDMF_TRACE_RET(BDMF_ERR_RANGE, "Invalid policer hardware index %d\n", policer_hw_idx);

            rdd_ucast_all->policer_id = policer_hw_idx;
            rdd_ucast_all->policer_en = 1;
        }
        else /* policer object destroyed */
            rdd_ucast_all->policer_en = 0;
#endif
    }
    else
    {
        /* TBD... */
    }

    return BDMF_ERR_OK;
}
#endif

static int l2_ucast_prepare_rdd_ip_flow_result(const rdpa_l2_flow_info_t * const info,
                                     rdd_fc_context_t *rdd_l2_flow, bdmf_boolean is_new_flow)
{
    FC_UCAST_FLOW_CONTEXT_ENTRY_STRUCT *rdd_ucast_all = &rdd_l2_flow->fc_ucast_flow_context_entry;
    FC_UCAST_FLOW_CONTEXT_ETH_XTM_ENTRY_STRUCT *rdd_ucast_eth_xtm = &rdd_l2_flow->fc_ucast_flow_context_eth_xtm_entry;
    FC_UCAST_FLOW_CONTEXT_WFD_NIC_ENTRY_STRUCT *rdd_ucast_wfd_nic = &rdd_l2_flow->fc_ucast_flow_context_wfd_nic_entry;
    FC_UCAST_FLOW_CONTEXT_WFD_DHD_ENTRY_STRUCT *rdd_ucast_wfd_dhd = &rdd_l2_flow->fc_ucast_flow_context_wfd_dhd_entry;
    FC_UCAST_FLOW_CONTEXT_RNR_DHD_ENTRY_STRUCT *rdd_ucast_rnr_dhd = &rdd_l2_flow->fc_ucast_flow_context_rnr_dhd_entry;
#if defined(CONFIG_RUNNER_GDX_SUPPORT) /* TX */
    FC_UCAST_FLOW_CONTEXT_GDX_ENTRY_STRUCT *rdd_ucast_gdx = &rdd_l2_flow->fc_ucast_flow_context_gdx_entry;
#endif
    FC_UCAST_FLOW_CONTEXT_TUNNEL_ENTRY_STRUCT *rdd_ucast_tunnel = &rdd_l2_flow->fc_ucast_flow_context_tunnel_entry;
    int index;
    uint32_t *ctx_ptr;
    int rc_id = 0, rc = 0;
    int priority = 0;
    port_drv_priv_t *port;
    int sq_qm_queue_id = 0;

#if defined(CONFIG_RNR_UNKNOWN_UCAST_FLOODING)
    if (info->result.is_group_master)
    {
        return l2_ucast_prepare_rdd_ip_flow_flood_master_result(info, rdd_l2_flow, is_new_flow);
    }
#endif

    if (is_new_flow) /* when new flow is created all the parameters should be set*/
    {
        /* Explictly mark the valid and direction bit here itself
         * so we don't need to carry the direction all the way to rdd/natc etc. */
        rdd_ucast_all->valid = 1;

        /* common fields that need to be updated before "drop" */
        rdd_ucast_all->is_routed = info->result.is_routed;
        rdd_ucast_all->is_l2_accel = info->result.is_l2_accel;
        rdd_ucast_all->max_pkt_len = info->result.max_pkt_len;

#if defined(CONFIG_RUNNER_FPI)
        rdd_ucast_all->vtag_check = info->result.vtag_check;
        rdd_ucast_all->vtag = info->result.vtag_value;
#endif /* if defined(CONFIG_RUNNER_FPI) */

        rdd_ucast_all->drop = info->result.drop;
        if (rdd_ucast_all->drop)
        {
            return rc;
        }

        port = (port_drv_priv_t *)bdmf_obj_data(info->result.port_egress_obj);
        rdd_ucast_all->vport = PORT_OBJECT_VPORT_GET(port);
#if defined(BCM63158)
        flow_result_egress_phy_set(port, rdd_ucast_all, rdd_ucast_eth_xtm, info->result.wan_flow_mode);
#endif

        rdd_ucast_all->is_tunnel = info->result.is_tunnel;
        if (info->result.is_tunnel)
        {
            rdd_ucast_tunnel->is_inner_hdr_l3 = info->result.is_inner_hdr_l3;
            rdd_ucast_tunnel->tunnel_inner_pkt_offset = info->result.tunnel_inner_pkt_offset + PACKET_HEADER_OFFSET;
            rdd_ucast_tunnel->tunnel_key_offset = info->result.tunnel_key_offset;
            rdd_ucast_tunnel->tunnel_key_mask = info->result.tunnel_key_mask;
            rdd_ucast_tunnel->tunnel_flowid =  info->result.tunnel_flowid;

            ctx_ptr = (uint32_t *)rdd_ucast_all->command_list;
            for (index = 0; index < TUNNEL_CTX_WORD_NUM; index++)
                SWAPBYTES(((uint8_t *)(ctx_ptr + index)),  sizeof(uint32_t));
        }
        rdd_ucast_all->connection_direction = info->key.dir;
        rdd_ucast_all->multicast_flag = 0;
#if defined(CONFIG_RNR_UNKNOWN_UCAST_FLOODING)
        rdd_ucast_all->is_flood = info->result.is_flood;
#else
        rdd_ucast_all->is_flood = 0;
#endif
        rdd_ucast_all->service_queue_id = info->result.service_queue_id;
        rdd_ucast_all->cpu_reason = info->result.cpu_reason;
        rdd_ucast_all->is_tos_mangle = info->result.is_tos_mangle;

        rdd_ucast_all->is_unicast_wfd_any = 0;
        rdd_ucast_all->pathstat_idx = info->result.pathstat_idx;
#if defined(SCORE_SUPPORT)
        rdd_ucast_all->score_stream_incarn = info->result.score_stream_incarn;
        rdd_ucast_all->score_stream_dir = info->result.score_stream_dir;
        rdd_ucast_all->score_stream_id = info->result.score_stream_id;
        rdd_ucast_all->score_dcp_bitmask = info->result.score_dcp_bitmask;
        rdd_ucast_all->is_score = !!rdd_ucast_all->score_stream_id;
#endif
        rdd_ucast_all->is_ingqos_high_prio = info->result.is_ingqos_high_prio;

#if defined(CONFIG_DYNAMIC_LB_LAG_SUPPORT)
    if (info->result.is_lag == 1)
    {
        rdd_ucast_all->is_lag = info->result.is_lag;
        rdd_ucast_all->lag_hash_idx = info->result.lag_hash_idx;
    }
#endif

#if CHIP_VER >= RDP_GEN_60
        rdd_ucast_all->q_bytes_cnt = (info->result.cmd_list_data_length +
            (offsetof(FC_UCAST_FLOW_CONTEXT_ENTRY_STRUCT, command_list))) >> 2;
        rdd_ucast_all->tx_adjust = info->result.tx_adjust;
#else
        /* Gen6 HW uses TOS in flow key; Gen3/4/5 put TOS in flow context */
        rdd_ucast_all->tos = info->result.tos;
#endif
#if defined(RDP_UFC)
        rdd_ucast_all->is_egress_phy_wlan = 0;
#endif

        rdd_ucast_all->is_service_queue = info->result.is_service_queue;
        if (rdd_ucast_all->is_service_queue)
        {
            int channel = RDPA_DS_SERVICE_Q_CHANNEL;
            rc = _rdpa_egress_tm_dir_channel_queue_to_rdd(rdpa_dir_ds, &channel, info->result.service_queue_id,
                &rc_id, &sq_qm_queue_id);
            if (rc)
                BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "Cannot find qm queue associated with service_q_id %d\n", (int)info->result.service_queue_id);
#if (CHIP_VER >= RDP_GEN_100)
            /* For CRDP LAN the first level queue is stored in rdd_ucast_eth_xtm->queue, the second level queue in SERVICE_Q_TO_EGRESS_Q in the TM Runner. */
            rdd_ucast_eth_xtm->queue = sq_qm_queue_id + PORT_OBJECT_VPORT_GET(port);

            /* For CRDP DHD and WFD the first level queue is calculated in the PP based on the qset index stored in rdd_ucast_all->service_queue_id.
             * The latter is only 5 bits so we can't use it to store the full queue_id. The second level queue in SERVICE_Q_TO_EGRESS_Q in the TM Runner. */
             rdd_ucast_all->service_queue_id = (sq_qm_queue_id - drv_qm_get_sq_start()) / SERVICE_Q_QSET_SIZE;
#else
            /* For XRDP the first level queue is stored in rdd_ucast_all->service_queue_id, the second level queue in rdd_ucast_eth_xtm->queue. */
            rdd_ucast_all->service_queue_id = sq_qm_queue_id - drv_qm_get_sq_start();
#endif
        }

        if (PORT_IS_WLAN(port)) /* WLAN-TX i.e. LAN/WAN to WLAN */
        {
#if defined(RDP_UFC)
            rdd_ucast_all->is_egress_phy_wlan = 1;
            rdd_ucast_all->exclude_extension_header = 1;
#endif
            rdd_ucast_all->is_unicast_wfd_any = info->result.rnr.is_wfd;
            rdd_ucast_all->is_wred_high_prio = 0;

            if (info->result.rnr.is_wfd)
            {
                /* common fields, must be in the same location */
                rdd_ucast_all->wfd_prio = info->result.wfd.nic_ucast.wfd_prio;
                rdd_ucast_all->wfd_idx = info->result.wfd.nic_ucast.wfd_idx;

                /* will try to align RDP later */
                rdd_ucast_wfd_nic->is_mcast = ~info->result.wfd.nic_ucast.is_wmf_enabled;


                if (info->result.wfd.nic_ucast.is_chain)
                {
                    /* WFD NIC mode */
                    rdd_ucast_all->is_unicast_wfd_nic = 1;
                    rdd_ucast_all->priority = info->result.wfd.nic_ucast.priority;
                    rdd_ucast_wfd_nic->chain_idx = info->result.wfd.nic_ucast.chain_idx;
                }
                else
                {
                    /* WFD DHD mode */
                    rdd_ucast_all->is_unicast_wfd_nic = 0;
                    rdd_ucast_all->priority = info->result.wfd.dhd_ucast.priority;
                    rdd_ucast_wfd_dhd->wifi_ssid = info->result.wfd.dhd_ucast.ssid;
                    rdd_ucast_wfd_dhd->flow_ring_id = info->result.wfd.dhd_ucast.flowring_idx;
#ifdef XRDP_WLAN_L4S
                    rdd_ucast_all->coupled_classic_queue = info->result.wfd.dhd_ucast.is_l4s;
#endif
                }

#if (CHIP_VER >= RDP_GEN_100)
                if (rdd_ucast_all->is_service_queue == 1)
                {
                    /* For CRDP: the first level queue was stored in service_queue_id (as rdd_ucast_eth_xtm->queue was overloaded),
                     *           the second level queue will be stored in the TM Runner through the SERVICE_Q_TO_EGRESS_Q table (below). */
                    uint32_t local_first_level_q = sq_qm_queue_id - drv_qm_get_sq_start() + SERVICE_Q_QSET_CPU_PORT_OFFSET;
                    rc = rdd_set_service_q_to_egress_q(local_first_level_q, QM_QUEUE_CPU_RX_NORMAL);
                    if (rc)
                        BDMF_TRACE_RET(rc, "ucast: WFD service queue configuration failed (local_first_level_q %u is already paired)\n", local_first_level_q);
                }
#endif
            }
            else
            {
                /* Runner DHD offload mode */
                rdd_ucast_all->is_unicast_wfd_nic = 0;
                rdd_ucast_all->priority = info->result.rnr.priority;
                rdd_ucast_rnr_dhd->radio_idx = info->result.rnr.radio_idx;
                rdd_ucast_rnr_dhd->wifi_ssid = info->result.rnr.ssid;
                rdd_ucast_rnr_dhd->flow_ring_id = info->result.rnr.flowring_idx;
                rdd_ucast_rnr_dhd->llcsnap_flag = info->result.rnr.llcsnap_flag;
                rdd_ucast_all->dhd_flow_priority = info->result.rnr.flow_prio;
#ifdef XRDP_WLAN_L4S
                rdd_ucast_all->coupled_classic_queue = info->result.rnr.is_l4s;
#endif
#if (CHIP_VER >= RDP_GEN_100)
                if (rdd_ucast_all->is_service_queue == 1)
                {
                    /* Force dhd_flow_priority to a fixed value - used in tx_task_sq in the TM RNR */
                    rdd_ucast_all->dhd_flow_priority = CRDP_TM_DEFS_SERVICE_Q_DHD_PRIORITY;

                    /* For CRDP: the first level queue was stored in service_queue_id (as rdd_ucast_eth_xtm->queue was overloaded),
                    *            the second level queue will be stored in the TM Runner through the SERVICE_Q_TO_EGRESS_Q table (below). */
                    uint32_t local_first_level_q = sq_qm_queue_id - drv_qm_get_sq_start() + SERVICE_Q_QSET_DHD_PORT_OFFSET;
                    uint32_t radio_idx;

                    for (radio_idx = 0; radio_idx < 4; radio_idx++)
                    {
                        rc = rc ? rc : rdd_set_service_q_to_egress_q(local_first_level_q+radio_idx, QM_QUEUE_DHD_TX_POST_0+radio_idx);
                    }
                    if (rc)
                        BDMF_TRACE_RET(rc, "ucast: DHD service queue configuration failed (local_first_level_q %u is already paired)\n", local_first_level_q);
                }
#endif
            }
        }
#if defined(CONFIG_RUNNER_GDX_SUPPORT) /* TX */
        else if (rdpa_port_is_port_gdx(info->result.port_egress_obj)) /* GENDEV-TX i.e. LAN/WAN to GENDEV */
        {
            rdd_ucast_all->is_gdx_tx = 1;
#if defined(RDP_UFC)
            rdd_ucast_all->exclude_extension_header = 1;
#endif
            rdd_ucast_gdx->gdx_priority = info->result.gdx_prio;
            rdd_ucast_gdx->gdx_ctx_data = info->result.gdx_ctx_data;

#if (CHIP_VER >= RDP_GEN_100)
            if (rdd_ucast_all->is_service_queue == 1)
            {
                uint32_t local_first_level_q = sq_qm_queue_id - drv_qm_get_sq_start() + SERVICE_Q_QSET_CPU_PORT_OFFSET;
                rc = rdd_set_service_q_to_egress_q(local_first_level_q, QM_QUEUE_CPU_RX_NORMAL);
                if (rc)
                    BDMF_TRACE_RET(rc, "ucast: GDX service queue configuration failed (local_first_level_q %u is already paired)\n", local_first_level_q);
            }
#endif
        }
#endif
        else
        {
            if (PORT_IS_PON_OR_DSL(port)) /* towards WAN */
            {
                rdd_ucast_eth_xtm->egress_port = info->result.wan_flow;

#if defined(CONFIG_BCM_TCONT) && (CHIP_VER >= RDP_GEN_100)
                /* HSP ONU TX only: there EH_EGR.enc_1588_indication means ENC, and the FW sets it
                 * from this bit. On any other port that EH bit is the 1588 indication, so it must
                 * be left clear - hence the explicit HSP check rather than PON_OR_DSL.
                 * CONFIG_BCM_TCONT gates rdpa_gem_flow_id_to_encrypt(), which only links in
                 * projects that build rdpa_gem.c (same pattern as rdpa_egress_tm_inline.h). */
                if (port->type == rdpa_port_hsp)
                {
                    int enc;

                    /* enc is always set, 0 on any lookup error */
                    rdpa_gem_flow_id_to_encrypt((int)info->result.wan_flow, &enc);
                    rdd_ucast_eth_xtm->is_egress_encrypt = enc;
                }
#endif

                if (!info->result.drop)
                {
                    int channel = 0;

                    /* NOTE:  _rdpa_egress_tm_wan_flow_queue_to_rdd returns the hardware (QM) queue number
                       (tm_queue_hash_entry_t.rdp_queue_index) into &priority.
                    */
                    rc = _rdpa_egress_tm_wan_flow_queue_to_rdd(port->type, port->index,
                                info->result.wan_flow, info->result.queue_id, &channel,
                                &rc_id, &priority);
                    if (rc)
                    {
                        BDMF_TRACE_RET(rc, "ucast: US egress queue %u is not configured\n", info->result.queue_id);
                    }
                    rdd_ucast_all->is_wred_high_prio = !info->result.drop_eligibility;
                }
            }
            else /* towards Ethernet LAN */
            {
                rdd_ucast_eth_xtm->egress_port = PORT_OBJECT_VPORT_GET(port);

#if defined(CONFIG_MULTI_IMP_SF2_LAG_PORT_SUPPORT)
                rdd_ucast_eth_xtm->egress_info = info->result.lag_port;
#endif

                if (!info->result.drop)
                {
                    /* This function shall be called to get rc_id and priority,
                     * so that packets are put in the correct Runner queue.
                     */

                    rc = _rdpa_egress_tm_lan_port_queue_to_rdd(port->type, port->index, info->result.queue_id, &rc_id, &priority);
                    if (rc)
                    {
                        BDMF_TRACE_RET(rc, "ucast: DS egress queue %u is not configured\n",
                                       info->result.queue_id);
                    }

                    rdd_ucast_all->is_wred_high_prio = !info->result.drop_eligibility;
                }
            }

#if (CHIP_VER >= RDP_GEN_100)
            if (rdd_ucast_all->is_service_queue == 1)
            {
                /* For CRDP: the first level queue was stored in rdd_ucast_eth_xtm->queue,
                 *           the second level queue will be stored in the TM Runner through the SERVICE_Q_TO_EGRESS_Q table (below).
                 * For XRDP: the first level queue is stored in rdd_ucast_all->service_queue_id,
                 *           the second level queue will be stored in rdd_ucast_eth_xtm->queue (below). */
                uint32_t local_first_level_q = rdd_ucast_eth_xtm->queue - tm_global_get_qm_base_address(TMGROUP_SERVICE_Q, QM_DS /*Single QM*/);
                rc = rdd_set_service_q_to_egress_q(local_first_level_q, priority);
                if (rc)
                {
                    BDMF_TRACE_RET(rc, "l2_ucast: service queue configuration failed (local_first_level_q %u is already paired)\n", local_first_level_q);
                }

                /* For L4S we need to store the low latency queue in the SERVICE_Q_TO_EGRESS_Q table in addition to the classic queue. */
                if (egress_tm_is_coupled_q(TMGROUP_SERVICE_Q, local_first_level_q))
                {
                    rdd_ucast_all->coupled_classic_queue = 1;
                    rc = rdd_set_service_q_to_egress_q(local_first_level_q+1, priority);
                    if (rc)
                    {
                        BDMF_TRACE_RET(rc, "ucast: service queue configuration failed for low latency queue (local_first_level_q %u is already paired)\n", local_first_level_q+1);
                    }
                }
            }
            else
#endif
                rdd_ucast_eth_xtm->queue = priority;

#if (CHIP_VER >= RDP_GEN_100)
            if (rdd_ucast_all->is_service_queue == 0) /* L4S for service queues has been handled earlier. */
            {
                uint16_t local_first_level_q = rdd_ucast_eth_xtm->queue - tm_global_get_qm_base_address(PORT_OBJECT_VPORT_GET(port), QM_DS /*Single QM*/);
                rdd_ucast_all->coupled_classic_queue = egress_tm_is_coupled_q(PORT_OBJECT_VPORT_GET(port), 
                                                                              local_first_level_q);
            }
#elif defined(XRDP_DUALQ_L4S)
            if (PORT_IS_CPU_BOUND(port))
            {
                rdd_ucast_all->coupled_classic_queue = 0;
            }
            else
            {
                if (rdd_ucast_all->is_service_queue)
                {
                    rdd_ucast_all->first_level_coupled_queue = egress_tm_is_coupled_q(sq_qm_queue_id);
                    rdd_ucast_all->second_level_coupled_queue = egress_tm_is_coupled_q(rdd_ucast_eth_xtm->queue);
                }
                else
                {
                    rdd_ucast_all->first_level_coupled_queue = egress_tm_is_coupled_q(rdd_ucast_eth_xtm->queue);
                }
                rdd_ucast_all->coupled_classic_queue = rdd_ucast_all->first_level_coupled_queue ||
                                                       rdd_ucast_all->second_level_coupled_queue;
            }
#endif
        }

#if defined(POLICER_SUPPORT)
        if (info->result.policer_obj)
        {
            bdmf_number policer_idx;
            int policer_hw_idx;

            BDMF_TRACE_DBG("%s:%d: call section:info->result.policer_obj()\n\r", __FUNCTION__, __LINE__);
            rc = rdpa_policer_index_get(info->result.policer_obj, &policer_idx);
            if (rc)
                BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "Cannot find policer %d\n", (int)policer_idx);

            policer_hw_idx = policer_hw_index_get(policer_idx);
            if (policer_hw_idx < 0 || policer_hw_idx >= RDD_POLICER_PARAMS_TABLE_SIZE)
                BDMF_TRACE_RET(BDMF_ERR_RANGE, "Invalid policer hardware index %d\n", policer_hw_idx);

            rdd_ucast_all->policer_id = policer_hw_idx;
            rdd_ucast_all->policer_en = 1;
        }
        else /* policer object destroyed */
            rdd_ucast_all->policer_en = 0;
#endif
#if !defined(CONFIG_BCM_RDPA_CNTXT_EXT_SUPPORT)
        rdd_ucast_all->command_list_length_32 = (info->result.cmd_list_length + 3) >> 2;
        memcpy(rdd_ucast_all->command_list, info->result.cmd_list, sizeof(rdd_ucast_all->command_list));
#endif
    }
    else
    {
        /* TBD... */
    }
    return 0;
}

static void _l2_ucast_prepare_rdd_key_flow_params(rdd_l2_flow_key_t *dst_entry, const rdpa_l2_flow_key_t *src_entry)
{
    port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(src_entry->port_ingress_obj);
    uint8_t lookup_vport;

    memcpy(&dst_entry->src_mac, &src_entry->src_mac, sizeof(bdmf_mac_t));
    memcpy(&dst_entry->dst_mac, &src_entry->dst_mac, sizeof(bdmf_mac_t));
    dst_entry->vtag0 = src_entry->vtag0;
    dst_entry->vtag1 = src_entry->vtag1;
    dst_entry->vtag_num = src_entry->vtag_num;
    dst_entry->eth_type = src_entry->eth_type;
    dst_entry->tos = src_entry->tos;
    dst_entry->dir = src_entry->dir;
    dst_entry->tcp_pure_ack = src_entry->tcp_pure_ack;
    dst_entry->is_llc_snap = src_entry->is_llc_snap;
    dst_entry->is_ctx_ext = src_entry->is_ctx_ext;

    rdd_ag_processing_vport_to_lookup_port_mapping_table_get(PORT_OBJECT_VPORT_GET(port), &lookup_vport);
    dst_entry->is_wan_flow = ((PORT_IS_WAN(port) && !PORT_IS_EMAC(port)) ||
        (!EMAC_ID_IS_AE(port->index) && PORT_IS_EPON_AE(port)));

    dst_entry->lookup_port = lookup_vport;
#if defined(BCM63158)
    if (PORT_IS_GBE_WAN(port)) /* Ethernet WAN */
        dst_entry->wan_flow = port_mapping_bb_rx_id_get(port->type, port->index);
    else
        dst_entry->wan_flow = src_entry->wan_flow;
#else
    dst_entry->wan_flow = src_entry->wan_flow;
#endif
    dst_entry->client_idx = src_entry->client_idx;
#if defined(CONFIG_RUNNER_FPI)
    dst_entry->fpi_mode = src_entry->fpi_mode;
#endif

    if (src_entry->is_inner_flow)
    {
        dst_entry->is_inner_flow = src_entry->is_inner_flow;
        dst_entry->tunnel_key = src_entry->tunnel_key;
        dst_entry->tunnel_key_mask = src_entry->tunnel_key_mask;
        dst_entry->tunnel_flowid = src_entry->tunnel_flowid;
    }
    dst_entry->reserved_is_flood_mcast = src_entry->reserved_is_flood_mcast;
}

static int _l2_ucast_prepare_rdd_flow_params(rdpa_l2_flow_info_t * const info,
    rdd_l2_flow_t *rdd_l2_flow, bdmf_boolean is_new_flow)
{
    int rc;

    _l2_ucast_prepare_rdd_key_flow_params(&rdd_l2_flow->l2_lookup_entry, &info->key);

#if defined(CONFIG_BCM_RDPA_CNTXT_EXT_SUPPORT)
    if (info->key.is_ctx_ext)
        return BDMF_ERR_OK;
#endif

    /* Prepare result/context */
    rc = l2_ucast_prepare_rdd_ip_flow_result(info, &rdd_l2_flow->context_entry, is_new_flow);
    if (rc)
    {
        return rc;
    }

#if defined(CONFIG_RNR_DSL_INTF_SUPPORT)
    if (rdd_l2_flow->l2_lookup_entry.lookup_port == RDD_DSL_WAN_VPORT)
        rdd_l2_flow->l2_lookup_entry.wan_flow = RDD_DSL_RX_FLOW_ID(info->key.wan_flow);
#endif

    return 0;
}

static void _l2_ucast_adjust_reserved_flag(rdpa_l2_flow_info_t *info)
{
#if defined(CONFIG_GPON_UFC) && defined(CONFIG_RNR_UNKNOWN_UCAST_FLOODING)
    if (info->result.is_flood && (info->key.client_idx != 0))
    {
        info->key.reserved_is_flood_mcast = 1;
    }
    else
    {
        info->key.reserved_is_flood_mcast = 0;
    }
#else
    info->key.reserved_is_flood_mcast = 0;
#endif
}

static int _l2_ucast_post_rdd_flow_add_updates(l2_ucast_drv_priv_t *l2_ucast, rdd_l2_flow_t *rdd_l2_flow,
                                            rdpa_l2_flow_info_t *info, uint32_t *rdpa_flow_idx_main_p,
                                            uint32_t rdpa_flow_idx_main)
{
    uint32_t rdpa_flow_idx;
    uint32_t rdpa_flow_id;
    uint32_t rdd_flow_id;
    flow_display_info_t *disp_p;

    if (rdpa_flow_idx_pool_get_index(l2_ucast->flow_idx_pool_p, &rdpa_flow_idx))
    {
        return BDMF_ERR_NORES;
    }

    _l2_ucast_adjust_reserved_flag(info);

    rdd_flow_id = rdd_l2_flow->entry_index;

    rdpa_flow_id = rdpa_build_flow_id(rdd_flow_id, RDPA_FLOW_TUPLE_L2);
    rdpa_flow_idx_pool_set_id(l2_ucast->flow_idx_pool_p, rdpa_flow_idx, rdpa_flow_id);

    /* Store L2 headers */
    disp_p = &l2_ucast->flow_disp_info_p[rdpa_flow_idx];
    disp_p->l2.eth_type = info->key.eth_type;
    disp_p->l2.vtag_num = info->key.vtag_num;
    disp_p->l2.vtag0 = info->key.vtag0;
    disp_p->l2.vtag1 = info->key.vtag1;
    disp_p->l2.is_llc_snap = info->key.is_llc_snap;
#if defined(CONFIG_RNR_UNKNOWN_UCAST_FLOODING)
    disp_p->l2.client_idx = info->key.client_idx;
#endif
    memcpy(&disp_p->l2.sa, &info->key.src_mac, sizeof(bdmf_mac_t));
    memcpy(&disp_p->l2.da, &info->key.dst_mac, sizeof(bdmf_mac_t));

    bdmf_fastlock_lock(&l2_ucast_lock);
    l2_ucast->num_flows++;
    bdmf_fastlock_unlock(&l2_ucast_lock);

    /* Make sure to return the allocated rdpa_flow_idx */
    if (rdpa_flow_idx_main == RDPA_FLOW_IDX_INVALID)
    {
        /* update only main flow idx */
        *rdpa_flow_idx_main_p = rdpa_flow_idx;
    }

#if defined(CONFIG_BCM_RDPA_CNTXT_EXT_SUPPORT)
    /* Initialize current flow next pointer to INVALID */
    l2_ucast->cntx_ext_flow_idx_p[rdpa_flow_idx] = RDPA_FLOW_IDX_INVALID;

    if (rdpa_flow_idx_main != RDPA_FLOW_IDX_INVALID)
    {
        /* To simplify - assuming only 1 extrension posible, update main flow link to extension*/
        l2_ucast->cntx_ext_flow_idx_p[rdpa_flow_idx_main] = rdpa_flow_idx;
    }
#endif

    return BDMF_ERR_OK;
}

static void remove_all_l2_flows(struct bdmf_object *mo)
{
    int rc;
    rdd_fc_context_t rdd_l2_flow = {};
    l2_ucast_drv_priv_t *l2_ucast = (l2_ucast_drv_priv_t *)bdmf_obj_data(l2_ucast_object);
    uint32_t rdpa_flow_idx;
    uint32_t rdpa_flow_id;
    uint32_t rdd_flow_id;
    uint32_t max_rdpa_flow_idx = rdpa_flow_idx_pool_get_pool_size(l2_ucast->flow_idx_pool_p);

    for (rdpa_flow_idx = 0; rdpa_flow_idx < max_rdpa_flow_idx && rdpa_flow_idx_pool_num_idx_in_use(l2_ucast->flow_idx_pool_p); rdpa_flow_idx++)
    {
        if (rdpa_flow_get_ids(l2_ucast->flow_idx_pool_p, rdpa_flow_idx, &rdpa_flow_id, &rdd_flow_id, RDPA_FLOW_TUPLE_L2))
        {
            continue;
        }
        rc = rdd_l2_context_entry_get(rdd_flow_id, &rdd_l2_flow);
        if (rc)
        {
            continue;
        }

        if (!rdd_l2_flow.fc_ucast_flow_context_entry.valid)
            continue;


        bdmf_trace("Removing L2-Unicast Flow Index %u\n", rdpa_flow_idx);

        rc = rdpa_l2_ucast_flow_delete(mo, rdpa_flow_idx);
        if (rc)
        {
            bdmf_trace("L2 Unicast flow deletion failed, error=%d\n", rc);
        }
    }
}

/** find l2_ucast object */
static int l2_ucast_get(struct bdmf_type *drv, struct bdmf_object *owner, const char *discr, struct bdmf_object **pmo)
{
    if (!l2_ucast_object)
        return BDMF_ERR_NOENT;
    *pmo = l2_ucast_object;
    return 0;
}

/*
 * l2_ucast attribute access
 */

/* "flow" attribute "read" callback */
static int l2_ucast_attr_flow_read(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, void *val,
    uint32_t size)
{
    rdpa_l2_flow_info_t *info = (rdpa_l2_flow_info_t *)val;
    l2_ucast_drv_priv_t *l2_ucast = (l2_ucast_drv_priv_t *)bdmf_obj_data(l2_ucast_object);
    uint32_t rdpa_flow_idx = index;
    uint32_t rdpa_flow_id;
    uint32_t rdd_flow_id;
    flow_display_info_t *disp_p;
    int rc;
    if (rdpa_flow_get_ids(l2_ucast->flow_idx_pool_p, rdpa_flow_idx, &rdpa_flow_id, &rdd_flow_id, RDPA_FLOW_TUPLE_L2))
    {
        return BDMF_ERR_NOENT;
    }

    /* read the l2 flow data from the RDD */
    rc = _l2_ucast_read_rdd_flow(rdd_flow_id, info);

    /* Copy the L2 header info */
    disp_p = &l2_ucast->flow_disp_info_p[rdpa_flow_idx];
    memcpy(&info->key.src_mac, &disp_p->l2.sa, sizeof(bdmf_mac_t));
    memcpy(&info->key.dst_mac, &disp_p->l2.da, sizeof(bdmf_mac_t));
    info->key.eth_type = disp_p->l2.eth_type;
    info->key.vtag_num = disp_p->l2.vtag_num;
    info->key.vtag0 = disp_p->l2.vtag0;
    info->key.vtag1 = disp_p->l2.vtag1;
    info->key.is_llc_snap = disp_p->l2.is_llc_snap;
#if defined(CONFIG_RNR_UNKNOWN_UCAST_FLOODING)
    info->key.client_idx = disp_p->l2.client_idx;
#endif
    info->hw_flow_id = rdd_flow_id;

    return rc;
}

#if defined(CONFIG_DYNAMIC_LB_LAG_SUPPORT)
static void _l2_ucast_prepare_queue_mq_params(rdpa_l2_flow_info_t *info, port_drv_priv_t *port,
    rdd_fc_context_t *rdd_l2_flow)
{
    FC_UCAST_FLOW_CONTEXT_ENTRY_STRUCT *rdd_ucast_all = &rdd_l2_flow->fc_ucast_flow_context_entry;
    FC_UCAST_FLOW_CONTEXT_ETH_XTM_ENTRY_STRUCT *rdd_ucast_eth_xtm = &rdd_l2_flow->fc_ucast_flow_context_eth_xtm_entry;
    int channel = 0, priority = 0;
    int rc_id, rc;

    if (PORT_IS_PON_OR_DSL(port))
    {
        rc = _rdpa_egress_tm_wan_flow_queue_to_rdd(port->type, port->index,
                 info->result.wan_flow, info->result.queue_id, &channel, &rc_id, &priority);
    }
    else
    {
        rc = _rdpa_egress_tm_lan_port_queue_to_rdd(port->type, port->index, info->result.queue_id, &rc_id, &priority);
    }
    if (rc)
    {
        BDMF_TRACE_DBG("l2_ucast: egress queue %u is not configured. rc: %d\n", info->result.queue_id, rc);
        return;
    }

    rdd_ucast_all->is_wred_high_prio = !info->result.drop_eligibility;
    rdd_ucast_eth_xtm->queue = priority;
}
#endif

/* "flow" attribute write callback */
static int l2_ucast_attr_flow_write(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, const void *val,
    uint32_t size)
{
    rdpa_l2_flow_info_t *info = (rdpa_l2_flow_info_t *)val;
    rdd_fc_context_t rdd_l2_flow = {};
    FC_UCAST_FLOW_CONTEXT_ENTRY_STRUCT *rdd_ucast_all = &rdd_l2_flow.fc_ucast_flow_context_entry;
#if (CHIP_VER >= RDP_GEN_100) || defined(CONFIG_DYNAMIC_LB_LAG_SUPPORT)
    port_drv_priv_t *port = info->result.port_egress_obj ? (port_drv_priv_t *)bdmf_obj_data(info->result.port_egress_obj) : NULL;
#endif
#if (CHIP_VER >= RDP_GEN_100)
    FC_UCAST_FLOW_CONTEXT_ETH_XTM_ENTRY_STRUCT *rdd_ucast_eth_xtm = &rdd_l2_flow.fc_ucast_flow_context_eth_xtm_entry;
    int priority = 0;
#endif
    int channel = 0, rc_id;
    int rc;
    l2_ucast_drv_priv_t *l2_ucast = (l2_ucast_drv_priv_t *)bdmf_obj_data(l2_ucast_object);
    uint32_t rdpa_flow_idx = index;
    uint32_t rdpa_flow_id;
    uint32_t rdd_flow_id;
    int sq_qm_queue_id = 0;

#if defined(CONFIG_BCM_RDPA_CNTXT_EXT_SUPPORT)
    if (info->key.is_ctx_ext)
        return BDMF_ERR_OK;
#endif

    _l2_ucast_adjust_reserved_flag(info);

    if (rdpa_flow_get_ids(l2_ucast->flow_idx_pool_p, rdpa_flow_idx, &rdpa_flow_id, &rdd_flow_id, RDPA_FLOW_TUPLE_L2))
    {
        return BDMF_ERR_NOENT;
    }

    /* read the l2 flow context from the RDD */
    rc = rdd_l2_context_entry_get(rdd_flow_id, &rdd_l2_flow);

    if (rc)
    {
        return BDMF_ERR_NOENT;
    }

#if defined(POLICER_SUPPORT)
    if (info->result.policer_obj)
    {
        bdmf_number policer_idx;
        int policer_hw_idx;

        rc = rdpa_policer_index_get(info->result.policer_obj, &policer_idx);
        if (rc)
            BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "Cannot find policer %d\n", (int)policer_idx);

        policer_hw_idx = policer_hw_index_get(policer_idx);
        if (policer_hw_idx < 0 || policer_hw_idx >= RDD_POLICER_PARAMS_TABLE_SIZE)
            BDMF_TRACE_RET(BDMF_ERR_RANGE, "Invalid policer hardware index %d\n", policer_hw_idx);

        rdd_ucast_all->policer_id = policer_hw_idx;
        rdd_ucast_all->policer_en = 1;
    }
    else /* policer object destroyed or not set */
        rdd_ucast_all->policer_en = 0;
#endif

    rdd_ucast_all->is_service_queue = info->result.is_service_queue;

#if defined(CONFIG_RNR_UNKNOWN_UCAST_FLOODING)
    /* In case of the flooding master replication */
    if (rdd_l2_flow.fc_ucast_flow_context_entry.is_flood && info->key.client_idx == 0)
    {
        /* Handle L2 master flood flows - they have no specific egress port */
        FC_UCAST_FLOOD_CONTEXT_ENTRY_STRUCT *rdd_ucast_flood = (FC_UCAST_FLOOD_CONTEXT_ENTRY_STRUCT *)(&rdd_l2_flow.fc_ucast_flow_context_entry);
        int32_t i;

        for (i = 0; i < RDPA_FLOOD_CLIENTS_SIZE_32; i++)
        {
            rdd_ucast_flood->clients_vector[i] = info->result.clients_vector[i];
        }
        rdd_ucast_flood->fwd_and_trap = info->result.fwd_and_trap;
        rdd_ucast_flood->is_routed = info->result.is_routed;

        return rdd_l2_context_entry_modify(&rdd_l2_flow, rdd_flow_id);
    }
#endif

#if defined(CONFIG_DYNAMIC_LB_LAG_SUPPORT)
    if (rdd_ucast_all->is_lag)
    {
        rdd_ucast_all->vport = PORT_OBJECT_VPORT_GET(port);

        _l2_ucast_prepare_queue_mq_params(info, port, &rdd_l2_flow);
    }
#endif

    if (info->result.is_service_queue)
    {
        channel = RDPA_DS_SERVICE_Q_CHANNEL;
        rc = _rdpa_egress_tm_dir_channel_queue_to_rdd(rdpa_dir_ds, &channel, info->result.service_queue_id,
            &rc_id, &sq_qm_queue_id);
        if (rc)
            BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "Cannot find qm queue associated with service_q_id %d\n", (int)info->result.service_queue_id);
#if (CHIP_VER >= RDP_GEN_100)
        rdd_ucast_all->service_queue_id = (sq_qm_queue_id - drv_qm_get_sq_start()) / SERVICE_Q_QSET_SIZE;
#else
        rdd_ucast_all->service_queue_id = sq_qm_queue_id - drv_qm_get_sq_start();
#endif
    }

#if (CHIP_VER >= RDP_GEN_100)
    /* Handle WLAN service queue configuration before the PORT_IS_CPU_BOUND return. */
    if (PORT_IS_WLAN(port) && rdd_ucast_all->is_service_queue == 1)
    {
        uint32_t local_first_level_q = sq_qm_queue_id - drv_qm_get_sq_start();
        if (info->result.rnr.is_wfd)
        {
            local_first_level_q += SERVICE_Q_QSET_CPU_PORT_OFFSET;
            rc = rdd_set_service_q_to_egress_q(local_first_level_q, QM_QUEUE_CPU_RX_NORMAL);
        }
        else
        {
            local_first_level_q += SERVICE_Q_QSET_DHD_PORT_OFFSET;
            uint32_t radio_idx;

            for (radio_idx = 0; radio_idx < 4; radio_idx++)
            {
                rc = rc ? rc : rdd_set_service_q_to_egress_q(local_first_level_q+radio_idx, QM_QUEUE_DHD_TX_POST_0+radio_idx);
            }
        }
        if (rc)
        {
            BDMF_TRACE_RET(rc, "ucast: WLAN service queue configuration failed (local_first_level_q %u is already paired)\n", local_first_level_q);
        }
    }
#if defined(CONFIG_RUNNER_GDX_SUPPORT)
    else if (rdpa_port_is_port_gdx(info->result.port_egress_obj) && rdd_ucast_all->is_service_queue == 1)
    {
        uint32_t local_first_level_q = sq_qm_queue_id - drv_qm_get_sq_start() + SERVICE_Q_QSET_CPU_PORT_OFFSET;

        rc = rdd_set_service_q_to_egress_q(local_first_level_q, QM_QUEUE_CPU_RX_NORMAL);
        if (rc)
        {
            BDMF_TRACE_RET(rc, "l2_ucast: GDX service queue configuration failed (local_first_level_q %u is already paired)\n", local_first_level_q);
        }
    }
#endif

    /* Don't proceed any further to set the queue if it is not physical port - rdd_ucast_eth_xtm->queue is in overlay and shouldn't be touched if not in LAN. */
    if (PORT_IS_CPU_BOUND(port))
        return rdd_l2_context_entry_modify(&rdd_l2_flow, rdd_flow_id);

    if (PORT_IS_PON_OR_DSL(port))
    {
        rc = _rdpa_egress_tm_wan_flow_queue_to_rdd(port->type, port->index,
                info->result.wan_flow, info->result.queue_id, &channel, &rc_id, &priority);
    }
    else
    {
        rc = _rdpa_egress_tm_lan_port_queue_to_rdd(port->type, port->index, info->result.queue_id, &rc_id, &priority);
    }
    if (rc)
    {
        BDMF_TRACE_RET(rc, "l2_ucast: egress queue %u is not configured\n", info->result.queue_id);
    }

    if (info->result.is_service_queue)
    {
        /* For CRDP: the first level queue is stored in rdd_ucast_eth_xtm->queue,
         *           the second level queue is stored in the TM Runner through the SERVICE_Q_TO_EGRESS_Q table.
         * For XRDP: the first level queue is stored in rdd_ucast_all->service_queue_id,
         *           the second level queue is stored in rdd_ucast_eth_xtm->queue. */
        rc = rdd_set_service_q_to_egress_q(sq_qm_queue_id + PORT_OBJECT_VPORT_GET(port) - drv_qm_get_sq_start(), priority);
        if (rc)
        {
            BDMF_TRACE_RET(rc, "l2_ucast: service queue reconfiguration failed because new queue is already paired\n");
        }

        rdd_ucast_eth_xtm->queue = sq_qm_queue_id + PORT_OBJECT_VPORT_GET(port);
    }
    else
        rdd_ucast_eth_xtm->queue = priority;
#endif

    return rdd_l2_context_entry_modify(&rdd_l2_flow, rdd_flow_id);
}

static int l2_ucast_populate_context_cmd_list_params(rdd_fc_context_t *rdd_context_entry_p,
                                           rdpa_l2_flow_result_t *const result_p,
                                           cmd_list_update_params_t *p)
{
    FC_UCAST_FLOW_CONTEXT_ENTRY_STRUCT *rdd_ucast_all_p = &rdd_context_entry_p->fc_ucast_flow_context_entry;
#if CHIP_VER >= RDP_GEN_60
    FC_UCAST_FLOW_CONTEXT_DYNAMIC_DATA_ENTRY_STRUCT *rdd_ucast_overflow_p = (FC_UCAST_FLOW_CONTEXT_DYNAMIC_DATA_ENTRY_STRUCT *)&rdd_context_entry_p->fc_ucast_flow_context_entry;
#endif

    p->rdd_cmd_list_p = rdd_ucast_all_p->command_list;
    p->rdpa_cmd_list_p = (uint8_t *)result_p->cmd_list;
    p->rdd_cmd_list_max_size = sizeof(rdd_ucast_all_p->command_list);
    p->rdpa_cmd_list_len = result_p->cmd_list_length;
    p->rdpa_cmd_list_data_len = result_p->cmd_list_data_length;
    p->rdd_cmd_list_offset = offsetof(FC_UCAST_FLOW_CONTEXT_ENTRY_STRUCT, command_list);
#if CHIP_VER >= RDP_GEN_60
    p->rdd_cmd_list1_p = rdd_ucast_overflow_p->command_list_data;
    p->rdd_cmd_list1_offset = offsetof(FC_UCAST_FLOW_CONTEXT_DYNAMIC_DATA_ENTRY_STRUCT, command_list_data);
    /* for tunnel header flow, no need cmd_list*/
    p->tunnel_header = result_p->is_tunnel;
#endif

    return BDMF_ERR_OK;
}

/* "flow" attribute add callback */
static int l2_ucast_attr_flow_add(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index *index, const void *val,
    uint32_t size)
{
    l2_ucast_drv_priv_t *l2_ucast = (l2_ucast_drv_priv_t *)bdmf_obj_data(l2_ucast_object);
    rdpa_l2_flow_info_t *info = (rdpa_l2_flow_info_t *)val;
    rdd_l2_flow_t rdd_l2_flow = {};
    int rc;
    uint32_t rdpa_flow_idx = RDPA_FLOW_IDX_INVALID; /* Initialize - passed to function */
    uint32_t rdd_flow_id;
    cmd_list_update_params_t cmd_list_params = {};
    int overflow = 0; /* Always start with zero i.e. no context overflow */
    int flow_cnt = 0;

    _l2_ucast_adjust_reserved_flag(info);

    /* prepare L2 flow result to configure in RDD;
       Note: Command list and related parameters are not copied */
    rc = _l2_ucast_prepare_rdd_flow_params(info, &rdd_l2_flow, 1);
    if (rc)
        return rc;

    /* Build cmd_list_params structure - for ease of sharing across ucast/l2_ucast/mcast */
    l2_ucast_populate_context_cmd_list_params(&rdd_l2_flow.context_entry, &info->result, &cmd_list_params);

    do
    {
        flow_cnt++;

        /* Mark the overflow bit in the lookup key */
        rdd_l2_flow.l2_lookup_entry.is_ctx_ext = overflow;

        /* Copy over the command list and related parameters except len_64 and q_bytes_cnt */
        rc = rdpa_cmd_list_update_context(&cmd_list_params, &overflow);
        if (rc)
        {
            return BDMF_ERR_OVERFLOW;
        }

        /* TODO: Can't find a way to hide below two statements into some function cleanly */
        /* use "natc_control" field to pass context size */
#if CHIP_VER >= RDP_GEN_60
        rdd_l2_flow.context_entry.fc_ucast_flow_context_dynamic_data_entry.natc_control = cmd_list_params.rdd_cmd_list_len_32;
        rdd_l2_flow.context_entry.fc_ucast_flow_context_entry.q_bytes_cnt = cmd_list_params.rdd_q_bytes_cnt;
#else
        rdd_l2_flow.context_entry.fc_ucast_flow_context_entry.command_list_length_32 = cmd_list_params.rdd_cmd_list_len_32;
#endif

        if (overflow)
        {
#if !defined(RDP_UFC)
            BDMF_TRACE_RET(BDMF_ERR_NOT_SUPPORTED, "Context split is not supported\n");
#endif
            /* Mark the overflow bit in the context of first flow */
            rdd_l2_flow.context_entry.fc_ucast_flow_context_entry.overflow = overflow;
        }
#if CHIP_VER >= RDP_GEN_60
        if (rdd_l2_flow.l2_lookup_entry.is_ctx_ext)
        {
            /* prevent count on both flows */
            rdd_l2_flow.context_entry.fc_ucast_flow_context_entry.pathstat_idx = 0;
        }
#endif
        rc = rdd_l2_connection_entry_add(&rdd_l2_flow, info->key.dir);
        if (rc != BDMF_ERR_OK)
            goto flow_clean_up_pre_rdd;

        rdd_flow_id = rdd_l2_flow.entry_index;

        /* Note: passing rdpa_flow_idx as input by value and by references as well */
        rc = _l2_ucast_post_rdd_flow_add_updates(l2_ucast, &rdd_l2_flow, info, &rdpa_flow_idx, rdpa_flow_idx);
        /* Above function should never fail unless there are no more RDPA flow indexes available */
        if (rc)
        {
            goto flow_clean_up_post_rdd;
        }

        *index = rdpa_flow_idx;
        /* For next iteration */
        /* Note: rdpa_flow_idx with valid value will be used in the second iteration */
    } while (overflow);

    return rc;

flow_clean_up_post_rdd:
    /* Delete the flow currently added */
    rdd_l2_connection_entry_delete(rdd_flow_id);
flow_clean_up_pre_rdd:
    if (flow_cnt > 1) /* Failure during second flow creation */
    {
        /* Clean up the first flow
         * index holds the rdpa_flow_id of first flow */
        rdpa_l2_ucast_flow_delete(mo, *index);
    }
    /* Assign invalid idx_id, important for hash collision case */
    *index = RDPA_FLOW_IDX_INVALID;
    return rc;
}

/* "flow" attribute delete callback */
static int l2_ucast_attr_flow_delete(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index)
{
    l2_ucast_drv_priv_t *l2_ucast = (l2_ucast_drv_priv_t *)bdmf_obj_data(l2_ucast_object);
    int rc;
    uint32_t rdpa_flow_idx = index;
    uint32_t rdpa_flow_id;
    uint32_t rdd_flow_id;
    if (rdpa_flow_get_ids(l2_ucast->flow_idx_pool_p, rdpa_flow_idx, &rdpa_flow_id, &rdd_flow_id, RDPA_FLOW_TUPLE_L2))
    {
        BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "L2 Unicast flow deletion failed: rdpa_flow_idx=%u\n", rdpa_flow_idx);
    }

    rc = rdd_l2_connection_entry_delete(rdd_flow_id);
    if (rc)
        BDMF_TRACE_RET(rc, "L2 Unicast flow deletion failed: index=%u, error=%d\n", rdd_flow_id, rc);

    bdmf_fastlock_lock(&l2_ucast_lock);
    l2_ucast->num_flows--;
    bdmf_fastlock_unlock(&l2_ucast_lock);

    if (rdpa_flow_idx_pool_return_index(l2_ucast->flow_idx_pool_p, rdpa_flow_idx))
    {
        BDMF_TRACE_ERR("Unicast flow deletion : Failed to return index=%u rdd_flow_id=%u\n", rdpa_flow_idx, rdd_flow_id);
    }

    memset(&l2_ucast->flow_disp_info_p[rdpa_flow_idx], 0, sizeof(flow_display_info_t));
#if defined(CONFIG_BCM_RDPA_CNTXT_EXT_SUPPORT)
    /* delete the extention flow */
    if (l2_ucast->cntx_ext_flow_idx_p[rdpa_flow_idx] != RDPA_FLOW_IDX_INVALID)
    {
        /* Note this is a recursive call and cntx_flow_idx_p is updated after this call */
        rdpa_l2_ucast_flow_delete(mo, l2_ucast->cntx_ext_flow_idx_p[rdpa_flow_idx]);
    }
    l2_ucast->cntx_ext_flow_idx_p[rdpa_flow_idx] = RDPA_FLOW_IDX_INVALID;
#endif

    return 0;
}

/* "flow" attribute find callback.
 * Updates *index, can update *val as well
 */
static int l2_ucast_attr_flow_find(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index *index,
    void *val, uint32_t size)
{
    rdpa_l2_flow_info_t *info = (rdpa_l2_flow_info_t *)val;
    rdd_l2_flow_t rdd_l2_flow = {};
    int rc = 1;
    uint32_t rdd_flow_id;
    uint32_t rdpa_flow_idx;
    uint32_t rdpa_flow_id;
    l2_ucast_drv_priv_t *l2_ucast = (l2_ucast_drv_priv_t *)bdmf_obj_data(l2_ucast_object);

    _l2_ucast_adjust_reserved_flag(info);

    _l2_ucast_prepare_rdd_key_flow_params(&rdd_l2_flow.l2_lookup_entry, &info->key);

#if defined(BCM_DSL_XRDP)
    {
    port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(info->key.port_ingress_obj);
    if (PORT_OBJECT_VPORT_GET(port) == RDD_DSL_WAN_VPORT)
        info->key.wan_flow = RDD_DSL_RX_FLOW_ID(info->key.wan_flow);
    }
#endif

    /* search the l2 flow  in RDD, TODO remove casting when RDD is ready */
    rc = rdd_l2_connection_entry_search(&rdd_l2_flow, info->key.dir, index);
    if (rc)
        return BDMF_ERR_NOENT;

    rdd_flow_id = *index;
    rdpa_flow_id = rdpa_build_flow_id(rdd_flow_id, RDPA_FLOW_TUPLE_L2);

    rc = rdpa_flow_idx_pool_reverse_get_index(l2_ucast->flow_idx_pool_p, &rdpa_flow_idx, rdpa_flow_id);

    if (rc)
    {
        BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "Could not find rdpa_index for rdd_flow_id=%d, error=%d\n", rdd_flow_id, rc);
    }
    *index = rdpa_flow_idx;
    return 0;
}

/* "flow_stat" attribute "read" callback */
static int l2_ucast_attr_flow_stat_read(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, void *val,
    uint32_t size)
{
    rdpa_stat_t *stat = (rdpa_stat_t *)val;
    rdd_fc_context_t rdd_l2_flow = {};
    int rc;
    l2_ucast_drv_priv_t *l2_ucast = (l2_ucast_drv_priv_t *)bdmf_obj_data(l2_ucast_object);
    uint32_t rdpa_flow_idx = index;
    uint32_t rdpa_flow_id;
    uint32_t rdd_flow_id;
    if (rdpa_flow_get_ids(l2_ucast->flow_idx_pool_p, rdpa_flow_idx, &rdpa_flow_id, &rdd_flow_id, RDPA_FLOW_TUPLE_L2))
    {
        return BDMF_ERR_NOENT;
    }

    /* read the l2 flow stats from the RDD */
    rc = rdd_l2_context_entry_flwstat_get(rdd_flow_id, &rdd_l2_flow);

    if (rc)
    {
        return BDMF_ERR_NOENT;
    }


    rc = rdd_l2_flow_counters_get(rdd_flow_id, &stat->packets, &stat->bytes);

    return 0;
}

static int l2_ucast_attr_flow_get_next(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index *index)
{
    l2_ucast_drv_priv_t *l2_ucast = (l2_ucast_drv_priv_t *)bdmf_obj_data(l2_ucast_object);

    return rdpa_flow_get_next(l2_ucast->flow_idx_pool_p, index, RDPA_FLOW_TUPLE_L2);
}
static int l2_ucast_attr_flow_stat_get_next(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index *index)
{
    return l2_ucast_attr_flow_get_next(mo, ad, index);
}

static int l2_ucast_flow_result_is_field_visible(struct bdmf_object *mo, struct bdmf_attr *ad, const void *val,
                                              struct bdmf_aggr_type *aggr, struct bdmf_attr *field)
{
    rdpa_l2_flow_result_t *result_p = (rdpa_l2_flow_result_t *)val;

    if (!strcmp(field->name, "is_flood") || !strcmp(field->name, "rx_max_pkt_len") || !strcmp(field->name, "is_routed") || !strcmp(field->name, "policer"))
        return 1;

#if CHIP_VER >= RDP_GEN_60
    if (!strcmp(field->name, "tos"))
        return 0;
#endif

    if (!strcmp(field->name, "clients_vector") || !strcmp(field->name, "fwd_and_trap"))
    {
        return result_p->is_group_master;
    }
#if defined(CONFIG_RUNNER_GDX_SUPPORT)
    else if (!strcmp(field->name, "gdx_prio") || !strcmp(field->name, "gdx_ctx_data"))
    {
        return result_p->is_gdx_tx && !result_p->is_group_master;
    }
#endif
    else
    {
        return !(result_p->is_group_master);
    }
}

#if CHIP_VER >= RDP_GEN_62
/* Delta of one NATC engine's wrapping HW counter since the previous read */
static uint64_t pathstat_cntr_delta(uint64_t *prev, uint64_t raw, uint64_t cnt_max, int32_t *wrap_credit, int32_t fifo_ovf)
{
    int64_t delta;

    /* An overflow already accounted for from the raw values must not be added again */
    if (fifo_ovf > 0 && *wrap_credit > 0)
    {
        int32_t matched = (fifo_ovf < *wrap_credit) ? fifo_ovf : *wrap_credit;

        fifo_ovf -= matched;
        *wrap_credit -= matched;
    }

    delta = (int64_t)raw - (int64_t)*prev + (int64_t)fifo_ovf * (int64_t)cnt_max;
    if (delta < 0)
    {
        if (fifo_ovf < 0)
        {
            delta = 0;
        }
        else
        {
            /* Wrap visible in the raw value before the overflow FIFO reported it */
            delta += cnt_max;
            (*wrap_credit)++;
        }
    }
    *prev = raw;
    return (uint64_t)delta;
}
#endif

/* "pathstat" attribute "read" callback */
static int l2_ucast_attr_pathstat_read(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, void *val,
    uint32_t size)
{
    int rc = 0;
    rdpa_stat_t *stat = (rdpa_stat_t *)val;

    /* read the path stats from the RDD */
#if CHIP_VER < RDP_GEN_62
    uint64_t rx_cntr_arr[MAX_NUM_OF_COUNTERS_PER_READ] = {};

    stat->packets = 0;
    stat->bytes   = 0;

    rc = drv_cntr_counter_read(CNTR_GROUP_PATHSTAT, index, rx_cntr_arr);
    if (rc)
    {
        return BDMF_ERR_NOENT;
    }
    stat->packets = (uint32_t)rx_cntr_arr[0];
    stat->bytes   = rx_cntr_arr[1];
#else
    uint32_t data0, data1;
    int32_t byte_cnt_ovf = 0, hit_cnt_ovf = 0;
    rdpa_pathstat_t *prev;
    int natc_index;
    if ((uint8_t)index >= MAX_NUM_OF_PATH_STAT)
        return BDMF_ERR_NOENT;

    stat->packets = 0;
    stat->bytes = 0;

    /* Each NATC engine has its own wrapping counter per path - never sum raw values across engines */
    for (natc_index = 0; natc_index < NUM_OF_NATC_ENGINES; natc_index++)
    {
        prev = &path_stat_cnt[(uint8_t)index][natc_index];
#if (CHIP_VER >= RDP_GEN_100)
        /* Drain before sampling so every reported overflow is already reflected in the sample */
        natc_overflow_manage_hw_fifo(natc_index);
        natc_overflow_get_from_fifo(natc_index, (uint8_t)index, 0, OVER_FLOW_TYPE_PATHSTAT, &byte_cnt_ovf, &hit_cnt_ovf);
#endif
        ag_drv_natc_indir_natc_flow_cntr_indir_addr_reg_set(natc_index, (uint8_t)index, 0);
        ag_drv_natc_indir_natc_flow_cntr_indir_data_reg_get(natc_index, 0, &data0);
        ag_drv_natc_indir_natc_flow_cntr_indir_data_reg_get(natc_index, 1, &data1);

        stat->packets += (uint32_t)pathstat_cntr_delta(&prev->packets, data0 & RDPA_PATHSTATS_PKT_CNT_MASK,
            RDPA_PATHSTATS_PKT_CNT_MAX, &prev->pkt_wrap_credit, hit_cnt_ovf);
        stat->bytes += pathstat_cntr_delta(&prev->bytes,
            ((uint64_t)(data0 >> RDPA_PATHSTATS_PKT_CNT_BITS) +
             ((uint64_t)data1 << (32 - RDPA_PATHSTATS_PKT_CNT_BITS))) & RDPA_PATHSTATS_BYT_CNT_MASK,
            RDPA_PATHSTATS_BYT_CNT_MAX, &prev->byte_wrap_credit, byte_cnt_ovf);
    }
#endif



    return rc;
}

static int l2_ucast_attr_wl_metadata_val_to_s(struct bdmf_object *mo, struct bdmf_attr *ad, const void *val, char *sbuf,
    uint32_t size)
{
    return rdpa_wl_metadata_val_to_s(*(uint32_t *)val, sbuf, size, 0);
}

/*  l2_flow_result aggregate type */
struct bdmf_aggr_type l2_flow_result_type =
{
    .name = "l2_flow_result", .struct_name = "rdpa_l2_flow_result_t",
    .help = "L2 Flow Result",
    .size = sizeof(rdpa_l2_flow_result_t),
    .fields = (struct bdmf_attr[])
    {
        { .name = "port_egress_obj", .help = "Port object handle", .size = sizeof(bdmf_object_handle), .ts.ref_type_name = "port",
          .type = bdmf_attr_object, .flags = BDMF_ATTR_NO_REF_USE, .offset = offsetof(rdpa_l2_flow_result_t, port_egress_obj),
        },
        { .name = "queue_id", .help = "Egress Queue ID", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_l2_flow_result_t, queue_id)
        },
        { .name = "service_queue_id", .help = "Service Queue ID", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_l2_flow_result_t, service_queue_id)
        },
        { .name = "is_service_queue", .help = "1: service queue flow; 0: bypass service queues", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_l2_flow_result_t, is_service_queue),
            .flags = BDMF_ATTR_UNSIGNED,
        },
        { .name = "wan_flow", .help = "DSL ATM/PTM US channel", .size = sizeof(int),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_l2_flow_result_t, wan_flow),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "wan_flow_mode", .help = "xDSL PTM bonded or single", .size = sizeof(int),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_l2_flow_result_t, wan_flow_mode),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "is_flood", .help = "L2 flooding master/client flow", .size = sizeof(uint8_t),
            .type = bdmf_attr_boolean, .offset = offsetof(rdpa_l2_flow_result_t, is_flood),
        },
        { .name = "is_routed", .help = "1: Routed Flow; 0: Bridged Flow", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_l2_flow_result_t, is_routed),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "is_l2_accel", .help = "1: L2 Accelerated Flow ; 0: L3 Accelerated Flow", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_l2_flow_result_t, is_l2_accel),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "drop_eligibility", .help = "0: High Priority for WRED; 1: Low Priority", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_l2_flow_result_t, drop_eligibility),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "is_ingqos_high_prio", .help = "1: High Priority for Ingress QOS; 0: Low Priority", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_l2_flow_result_t, is_ingqos_high_prio),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "is_tunnel", .help = "Is tunnel flow", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_l2_flow_result_t, is_tunnel),
            .flags = BDMF_ATTR_UNSIGNED
        },
#if defined(POLICER_SUPPORT)
        { .name = "policer", .help = "Policer ID", .size = sizeof(bdmf_object_handle), .ts.ref_type_name = "policer",
            .type = bdmf_attr_object, .offset = offsetof(rdpa_l2_flow_result_t, policer_obj),
        },
#endif
        { .name = "drop", .help = "1: Drop packets; 0: Forward packets", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_l2_flow_result_t, drop),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "rx_max_pkt_len", .help = "Max RX packet size according to Egress MTU", .size = sizeof(uint16_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_l2_flow_result_t, max_pkt_len),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "is_tos_mangle", .help = "1: ToS mangle; 0: No ToS mangle", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_l2_flow_result_t, is_tos_mangle),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "tos", .help = "Tx ToS", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_l2_flow_result_t, tos),
            .flags = BDMF_ATTR_UNSIGNED | BDMF_ATTR_HEX_FORMAT
        },
        { .name = "wl_metadata", .help = "WLAN metadata ", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_l2_flow_result_t, wl_metadata),
            .flags = BDMF_ATTR_UNSIGNED,
            .val_to_s = l2_ucast_attr_wl_metadata_val_to_s
        },
        { .name = "tc", .help = "CPU_rx tc", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_l2_flow_result_t, cpu_reason),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "pathstat_idx", .help = "Path based Stat table index", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_l2_flow_result_t, pathstat_idx),
            .flags = BDMF_ATTR_UNSIGNED
        },
#if defined(SCORE_SUPPORT)
        { .name = "score_stream_id", .help = "SCORE stream index", .size = sizeof(uint16_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_l2_flow_result_t, score_stream_id),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "score_dcp_bitmask", .help = "SCORE Data Collection profiles bitmask", .size = sizeof(uint16_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_l2_flow_result_t, score_dcp_bitmask),
            .flags = BDMF_ATTR_UNSIGNED
        },
#endif
        { .name = "cmd_list_data_length", .help = "Command List Data Length", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_l2_flow_result_t, cmd_list_data_length),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "tx_adjust", .help = "Tx adjust", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_l2_flow_result_t, tx_adjust),
            .min_val = RDPA_CMD_LIST_TX_ADJUST_MIN, .max_val = RDPA_CMD_LIST_TX_ADJUST_MAX,
            .flags = 0
        },
        { .name = "cmd_list_length", .help = "Command List Length", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_l2_flow_result_t, cmd_list_length),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "cmd_list", .help = "Command List", .size = RDPA_CMD_LIST_UCAST_LIST_SIZE,
            .type = bdmf_attr_buffer, .offset = offsetof(rdpa_l2_flow_result_t, cmd_list)
        },
        { .name = "clients_vector", .help = "l2 flooding clients vector",
            .size = (RDD_MASTER_MC_FLOW_CACHE_CONTEXT_ENTRY_CLIENT_IDX_VECTOR_NUMBER * sizeof(uint32_t)),
            .flags = BDMF_ATTR_HEX_FORMAT, .type = bdmf_attr_buffer, .offset = offsetof(rdpa_l2_flow_result_t, clients_vector),
            .val_to_s = rdpa_clients_vector_val_to_s
        },
        { .name = "fwd_and_trap", .help = "l2 flooding forward and trap flag",
            .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_l2_flow_result_t, fwd_and_trap)
        },
        { .name = "cntxt_ext", .help = "Context Extension", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_l2_flow_result_t, cntxt_ext),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "tunnel_inner_pkt_offset", .help = "Inner packet offset", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_l2_flow_result_t, tunnel_inner_pkt_offset),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "tunnel_flowid", .help = "Tunnel flow id", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_l2_flow_result_t, tunnel_flowid),
            .flags = BDMF_ATTR_UNSIGNED
        },
#if defined(CONFIG_RNR_UNKNOWN_UCAST_FLOODING)
        { .name = "is_group_master", .help = "Flooding master flow", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_l2_flow_result_t, is_group_master),
            .flags = BDMF_ATTR_UNSIGNED
        },
#endif
#if defined(CONFIG_RUNNER_GDX_SUPPORT) /* TX */
        { .name = "is_gdx_tx", .help = "Is GDX TX flow", .size = sizeof(uint8_t),
            .type = bdmf_attr_boolean, .offset = offsetof(rdpa_l2_flow_result_t, is_gdx_tx),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "gdx_prio", .help = "GDX priority", .size = sizeof(uint8_t),
            .type = bdmf_attr_boolean, .offset = offsetof(rdpa_l2_flow_result_t, gdx_prio),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "gdx_ctx_data", .help = "GDX contex data", .size = sizeof(uint16_t),
            .type = bdmf_attr_number,
            .offset = offsetof(rdpa_l2_flow_result_t, gdx_ctx_data),
            .flags = BDMF_ATTR_UNSIGNED
        },
#endif
#if defined(CONFIG_RUNNER_FPI)
        { .name = "vtag_check", .help = "Check the outer VLAN Tag", .size = sizeof(uint8_t),
            .type = bdmf_attr_boolean, .offset = offsetof(rdpa_l2_flow_result_t, vtag_check),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "vtag_value", .help = "Outer VLAN Tag value to compare", .size = sizeof(uint16_t),
            .type = bdmf_attr_number, .min_val = 0, .max_val = 4095,
            .offset = offsetof(rdpa_l2_flow_result_t, vtag_value),
            .flags = BDMF_ATTR_UNSIGNED
        },
#endif
#if defined(CONFIG_MULTI_IMP_SF2_LAG_PORT_SUPPORT)
        { .name = "lag_port", .help = "lag_port", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_l2_flow_result_t, lag_port),
            .flags = BDMF_ATTR_UNSIGNED
        },
#endif
#if defined(CONFIG_DYNAMIC_LB_LAG_SUPPORT)
        { .name = "is_lag", .help = "Is egress port part of LAG",
            .size = sizeof(uint8_t), .type = bdmf_attr_number,
            .offset = offsetof(rdpa_l2_flow_result_t, is_lag)
        },
        { .name = "lag_hash_idx", .help = "LAG hash index",
            .size = sizeof(uint8_t), .type = bdmf_attr_number,
            .offset = offsetof(rdpa_l2_flow_result_t, lag_hash_idx),
            .flags = BDMF_ATTR_UNSIGNED
        },
#endif
        BDMF_ATTR_LAST
    },
};
DECLARE_BDMF_AGGREGATE_TYPE(l2_flow_result_type);

/*  l2_flow_info aggregate type */
struct bdmf_aggr_type l2_flow_info_type = {
    .name = "l2_flow_info", .struct_name = "rdpa_l2_flow_info_t",
    .help = "Fast L2 Connection Info (key+result)",
    .size = sizeof(rdpa_l2_flow_info_t),
    .fields = (struct bdmf_attr[]) {
        { .name = "hw_id", .help = "HW Flow ID",
            .type = bdmf_attr_number, .flags = BDMF_ATTR_READ | BDMF_ATTR_HEX_FORMAT | BDMF_ATTR_UNSIGNED,
            .size = sizeof(uint32_t), .offset = offsetof(rdpa_l2_flow_info_t, hw_flow_id)
        },
        { .name = "key", .help = "L2 flow key", .type = bdmf_attr_aggregate,
            .ts.aggr_type_name = "l2_flow_key", .offset = offsetof(rdpa_l2_flow_info_t, key)
        },
        { .name = "result", .help = "L2 flow result", .type = bdmf_attr_aggregate,
            .ts.aggr_type_name = "l2_flow_result", .offset = offsetof(rdpa_l2_flow_info_t, result),
            .is_field_visible = l2_ucast_flow_result_is_field_visible
        },
        BDMF_ATTR_LAST
    }
};
DECLARE_BDMF_AGGREGATE_TYPE(l2_flow_info_type);

/* Object attribute descriptors */
struct bdmf_attr l2_ucast_attrs[] = {
    { .name = "nflows", .help = "number of configured L2 flows",
        .type = bdmf_attr_number, .flags = BDMF_ATTR_READ | BDMF_ATTR_CONFIG,
        .size = sizeof(uint32_t), .offset = offsetof(l2_ucast_drv_priv_t, num_flows)
    },
    { .name = "flow_idx_pool_ptr", .help = "Flow ID Pool Virtual Address", .size = sizeof(void *),
        .type = bdmf_attr_pointer, .offset = offsetof(l2_ucast_drv_priv_t, flow_idx_pool_p),
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE_INIT | BDMF_ATTR_CONFIG,
    },
    { .name = "flow_disp_pool_ptr", .help = "Flow Display Pool Virtual Address", .size = sizeof(void *),
        .type = bdmf_attr_pointer, .offset = offsetof(l2_ucast_drv_priv_t, flow_disp_info_p),
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE_INIT | BDMF_ATTR_CONFIG,
    },
    { .name = "flow", .help = "l2_ucast flow entry",
        .type = bdmf_attr_aggregate, .ts.aggr_type_name = "l2_flow_info", .array_size = RDPA_L2_UCAST_MAX_FLOWS,
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG | BDMF_ATTR_NOLOCK | BDMF_ATTR_NO_PRINT_ERR_NO_MORE,
        .read = l2_ucast_attr_flow_read, .write = l2_ucast_attr_flow_write,
        .add = l2_ucast_attr_flow_add, .del = l2_ucast_attr_flow_delete,
        .find = l2_ucast_attr_flow_find, .get_next = l2_ucast_attr_flow_get_next
    },
    { .name = "flow_stat", .help = "l2_ucast flow entry statistics",
        .type = bdmf_attr_aggregate, .ts.aggr_type_name = "rdpa_stat", .array_size = RDPA_L2_UCAST_MAX_FLOWS,
        .flags = BDMF_ATTR_READ | BDMF_ATTR_STAT | BDMF_ATTR_NOLOCK,
        .read = l2_ucast_attr_flow_stat_read, .get_next = l2_ucast_attr_flow_stat_get_next
    },
    { .name = "pathstat", .help = "l2_ucast path entry statistics",
        .type = bdmf_attr_aggregate, .ts.aggr_type_name = "rdpa_stat", .array_size = RDPA_UCAST_MAX_PATHS,
        .flags = BDMF_ATTR_READ | BDMF_ATTR_DEPRECATED | BDMF_ATTR_NOLOCK,
        .read = l2_ucast_attr_pathstat_read
    },
    BDMF_ATTR_LAST
};


static int l2_ucast_post_init(struct bdmf_object *mo);
static void l2_ucast_destroy(struct bdmf_object *mo);
static int l2_ucast_drv_init(struct bdmf_type *drv);
static void l2_ucast_drv_exit(struct bdmf_type *drv);

struct bdmf_type l2_ucast_drv = {
    .name = "l2_ucast",
    .parent = "system",
    .description = "L2 Unicast Flow Manager",
    .drv_init = l2_ucast_drv_init,
    .drv_exit = l2_ucast_drv_exit,
    .post_init = l2_ucast_post_init,
    .destroy = l2_ucast_destroy,
    .get = l2_ucast_get,
    .extra_size = sizeof(l2_ucast_drv_priv_t),
    .aattr = l2_ucast_attrs,
    .max_objs = 1,
};
DECLARE_BDMF_TYPE(rdpa_l2_ucast, l2_ucast_drv);

/** This optional callback is called at object init time
 * after initial attributes are set.
 * Its work is:
 * - make sure that all necessary attributes are set and make sense
 * - allocate dynamic resources if any
 * - assign object name if not done in pre_init
 * - finalise object creation
 * If function returns error code !=0, object creation is aborted
 */
static int l2_ucast_post_init(struct bdmf_object *mo)
{
    l2_ucast_drv_priv_t *l2_ucast;
    /* save pointer to the l2_ucast object */
    l2_ucast_object = mo;

    /* set object name */
    snprintf(mo->name, sizeof(mo->name), "l2_ucast");

    /* disable console trace */
    bdmf_trace_level_set(&l2_ucast_drv, bdmf_trace_level_error);
    /* set l2 lookup key exclude fields */
    rdd_l2_key_exclude_fields_set(RDPA_L2_KEY_EXCLUDE_FIELDS);


    l2_ucast = (l2_ucast_drv_priv_t *)bdmf_obj_data(l2_ucast_object);

    if ((l2_ucast->flow_disp_info_p && !l2_ucast->flow_idx_pool_p) ||
        (!l2_ucast->flow_disp_info_p && l2_ucast->flow_idx_pool_p))
    {
        BDMF_TRACE_ERR("Index pool (%px) and Display pool (%px)\n", l2_ucast->flow_disp_info_p, l2_ucast->flow_idx_pool_p);
        return BDMF_ERR_INTERNAL;
    }

    /* Make sure index pool is initialized */
    if (!l2_ucast->flow_idx_pool_p)
    {
        int err = 0;
        /* initialize the flow_idx_pool */
        l2_ucast->flow_idx_pool_p = (rdpa_flow_idx_pool_t *)bdmf_alloc(sizeof(rdpa_flow_idx_pool_t));
        if (!l2_ucast->flow_idx_pool_p)
        {
            BDMF_TRACE_ERR("Memory allocation failure for rdpa_flow_idx_pool\n");

            return BDMF_ERR_NOMEM;
        }

        err = rdpa_flow_idx_pool_init(l2_ucast->flow_idx_pool_p, RDPA_L2_UCAST_MAX_FLOWS, "l2_ucast");
        if (err)
        {
            bdmf_free(l2_ucast->flow_idx_pool_p);
            l2_ucast->flow_idx_pool_p = NULL;
            return err;
        }
        /* initialize the Display_pool */
        l2_ucast->flow_disp_info_p = (flow_display_info_t *)bdmf_alloc(sizeof(flow_display_info_t)*RDPA_L2_UCAST_MAX_FLOWS);
        if (!l2_ucast->flow_disp_info_p)
        {
            BDMF_TRACE_ERR("Memory allocation failure for flow_disp_info_p\n");
            rdpa_flow_idx_pool_exit(l2_ucast->flow_idx_pool_p);
            bdmf_free(l2_ucast->flow_idx_pool_p);
            return BDMF_ERR_NOMEM;
        }
        memset(l2_ucast->flow_disp_info_p, 0, sizeof(flow_display_info_t)*RDPA_L2_UCAST_MAX_FLOWS);

        is_idx_pool_local = 1;
    }
    else
    {
        /* Index pool already created; Must make sure it is created with enough indexes */
        if (RDPA_L2_UCAST_MAX_FLOWS != rdpa_flow_idx_pool_get_pool_size(l2_ucast->flow_idx_pool_p))
        {
            BDMF_TRACE_ERR("Index pool does not have enough indexes %u > %u\n",
                           RDPA_L2_UCAST_MAX_FLOWS, rdpa_flow_idx_pool_get_pool_size(l2_ucast->flow_idx_pool_p));

            return BDMF_ERR_NOMEM;
        }
        /* ASSUMPTION - Display pool is created with correct size */
        is_idx_pool_local = 0;
    }
#if defined(CONFIG_BCM_RDPA_CNTXT_EXT_SUPPORT)
    /* initialize the cntx_ext_flow_idx mapping array */
    l2_ucast->cntx_ext_flow_idx_p = (uint32_t *)bdmf_alloc(sizeof(*(l2_ucast->cntx_ext_flow_idx_p))*RDPA_L2_UCAST_MAX_FLOWS);
    if (!l2_ucast->cntx_ext_flow_idx_p)
    {
        BDMF_TRACE_ERR("Memory allocation failure for cntx_ext_flow_idx_p\n");
        return BDMF_ERR_NOMEM;
    }
    {
        int idx;
        for (idx = 0; idx < RDPA_L2_UCAST_MAX_FLOWS; idx++)
        {
            l2_ucast->cntx_ext_flow_idx_p[idx] = RDPA_FLOW_IDX_INVALID;
        }
    }
#endif

    return 0;
}

static void l2_ucast_destroy(struct bdmf_object *mo)
{
    l2_ucast_drv_priv_t *l2_ucast = (l2_ucast_drv_priv_t *)bdmf_obj_data(l2_ucast_object);
    bdmf_trace_level_set(&l2_ucast_drv, bdmf_trace_level_info);

    remove_all_l2_flows(mo);

    if (is_idx_pool_local)
    {
        rdpa_flow_idx_pool_exit(l2_ucast->flow_idx_pool_p);
        bdmf_free(l2_ucast->flow_idx_pool_p);
        bdmf_free(l2_ucast->flow_disp_info_p);
#if defined(CONFIG_BCM_RDPA_CNTXT_EXT_SUPPORT)
        bdmf_free(l2_ucast->cntx_ext_flow_idx_p);
#endif
    }

    l2_ucast_object = NULL;
}

/* Init/exit module. Cater for GPL layer */
static int l2_ucast_drv_init(struct bdmf_type *drv)
{
#ifdef BDMF_DRIVER_GPL_LAYER
    f_rdpa_l2_ucast_drv = rdpa_l2_ucast_drv;
    f_rdpa_l2_ucast_get = rdpa_l2_ucast_get;
#endif
#if CHIP_VER >= RDP_GEN_62
    memset(path_stat_cnt, 0, sizeof(path_stat_cnt));
#endif
    return 0;
}

static void l2_ucast_drv_exit(struct bdmf_type *drv)
{
#ifdef BDMF_DRIVER_GPL_LAYER
    f_rdpa_l2_ucast_drv = NULL;
    f_rdpa_l2_ucast_get = NULL;
#endif
}

/***************************************************************************
 * Functions declared in auto-generated header
 **************************************************************************/

/** Get l2_ucast object by key
 * \return  Object handle or NULL if not found
 */
int rdpa_l2_ucast_get(bdmf_object_handle *_obj_)
{
    if (!l2_ucast_object || l2_ucast_object->state == bdmf_state_deleted)
        return BDMF_ERR_NOENT;
    bdmf_get(l2_ucast_object);
    *_obj_ = l2_ucast_object;
    return 0;
}
