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
 * rdpa_ucast.c
 *
 *  Created on: June 14, 2013
 *      Author: mdemaria
 */

#include <bdmf_dev.h>
#include <rdd.h>
#include <rdpa_api.h>
#include "rdpa_int.h"
#include "rdpa_egress_tm_inline.h"
#include "rdpa_rdd_inline.h"
#include "rdpa_ucast_ex.h"

#include "rdp_drv_qm.h"
#include "rdpa_cpu_ex.h"
#include "rdd_init.h"
#if defined(CONFIG_RNR_IP_ADDR_TABLE)
#include "rdd_ucast.h"
#endif
#include "rdd_defs.h"
#include "rdpa_egress_tm_ex.h"
#include "rdpa_flow_idx_pool.h"

#if defined(CONFIG_BCM_RDPA_CNTXT_EXT_SUPPORT)
#if (RDPA_CMD_LIST_UCAST_LIST_SIZE != 2*RDD_FC_UCAST_FLOW_CONTEXT_ENTRY_COMMAND_LIST_NUMBER)
#error "RDPA_CMD_LIST_UCAST_LIST_SIZE != 2*RDD_FC_UCAST_FLOW_CONTEXT_ENTRY_COMMAND_LIST_NUMBER"
#endif
#else
#if (RDPA_CMD_LIST_UCAST_LIST_SIZE != RDD_FC_UCAST_FLOW_CONTEXT_ENTRY_COMMAND_LIST_NUMBER)
#error "RDPA_CMD_LIST_UCAST_LIST_SIZE != RDD_FC_UCAST_FLOW_CONTEXT_ENTRY_COMMAND_LIST_NUMBER"
#endif
#endif

#if defined(CONFIG_RNR_IP_ADDR_TABLE)
#if (RDPA_UCAST_IP_ADDRESSES_TABLE_SIZE != RDD_FC_FLOW_IP_ADDRESSES_TABLE_SIZE)
#error "RDPA_UCAST_IP_ADDRESSES_TABLE_SIZE != RDD_FC_FLOW_IP_ADDRESSES_TABLE_SIZE"
#endif
#endif

#if (RDPA_CMD_LIST_PACKET_HEADER_MAX_LENGTH != PACKET_HEADER_LENGTH)
#error "RDPA_CMD_LIST_PACKET_HEADER_MAX_LENGTH != PACKET_HEADER_LENGTH"
#endif

#if ((RDPA_CMD_LIST_SBPM_PACKET_HEADER_OFFSET + RDPA_CMD_LIST_PACKET_HEADER_MAX_LENGTH) > RDPA_CMD_LIST_SBPM_BUF_SIZE)
#error "RDPA_CMD_LIST_SBPM_PACKET_HEADER_OFFSET + RDPA_CMD_LIST_PACKET_HEADER_MAX_LENGTH > RDPA_CMD_LIST_SBPM_BUF_SIZE"
#endif
#if ((RDPA_CMD_LIST_TX_ADJUST_MIN < -128) || (RDPA_CMD_LIST_TX_ADJUST_MAX > 127))
#error "RDPA_CMD_LIST_TX_ADJUST_MIN/MAX do not fit the expected tx_adjust values"
#endif


#ifdef RUNNER_EXTENSION_HEADER
#if (CHIP_VER < RDP_GEN_100)
#if (RDPA_EXTENSION_HEADER_FLOW_OFFSET != EXTENSION_HEADER_FLOW_OFFSET)
#error "RDPA_EXTENSION_HEADER_FLOW_OFFSET != EXTENSION_HEADER_FLOW_OFFSET"
#endif

#if (RDPA_EXTENSION_HEADER_IP_HDR_OFFSET_OFFSET != EXTENSION_HEADER_IP_HDR_OFFSET_OFFSET)
#error "RDPA_EXTENSION_HEADER_IP_HDR_OFFSET_OFFSET != EXTENSION_HEADER_IP_HDR_OFFSET_OFFSET"
#endif

#if (RDPA_EXTENSION_HEADER_IP_VER_OFFSET != EXTENSION_HEADER_IP_VER_OFFSET)
#error "RDPA_EXTENSION_HEADER_IP_VER_OFFSET != EXTENSION_HEADER_IP_VER_OFFSET"
#endif

#if (RDPA_EXTENSION_HEADER_IP_VER_F_OFFSET_MOD8 != EXTENSION_HEADER_IP_VER_F_OFFSET_MOD8)
#error "RDPA_EXTENSION_HEADER_IP_VER_F_OFFSET_MOD8 != EXTENSION_HEADER_IP_VER_F_OFFSET_MOD8"
#endif
#else
#if (RDPA_EXTENSION_HEADER_FLOW_OFFSET != EH_EGR_MAC_FLOW_OFFSET)
#error "RDPA_EXTENSION_HEADER_FLOW_OFFSET != EH_EGR_MAC_FLOW_OFFSET"
#endif

#if (RDPA_EXTENSION_HEADER_IP_HDR_OFFSET_OFFSET != EH_EGR_ECN_INFO_IP_HDR_OFFSET_OFFSET)
#error "RDPA_EXTENSION_HEADER_IP_HDR_OFFSET_OFFSET != EH_EGR_ECN_INFO_IP_HDR_OFFSET_OFFSET"
#endif

#if (RDPA_EXTENSION_HEADER_IP_VER_OFFSET != EH_EGR_ECN_INFO_IP_VERSION_OFFSET)
#error "RDPA_EXTENSION_HEADER_IP_VER_OFFSET != EH_EGR_ECN_INFO_IP_VERSION_OFFSET"
#endif

#if (RDPA_EXTENSION_HEADER_IP_VER_F_OFFSET_MOD8 != EH_EGR_ECN_INFO_IP_VERSION_F_OFFSET_MOD8)
#error "RDPA_EXTENSION_HEADER_IP_VER_F_OFFSET_MOD8 != EH_EGR_ECN_INFO_IP_VERSION_F_OFFSET_MOD8"
#endif
#endif
#endif

#ifndef BCM63158
#if (FC_UCAST_FLOW_CONTEXT_TUNNEL_ENTRY_TUNNEL_KEY_OFFSET_OFFSET != FC_UCAST_FLOW_CONTEXT_ENTRY_COMMAND_LIST_OFFSET)
#error "FC_UCAST_FLOW_CONTEXT_ENTRY and FC_UCAST_FLOW_CONTEXT_TUNNEL_ENTRY are not in sync"
#endif
#endif

#if defined(BCM63158)
void flow_result_egress_phy_set(port_drv_priv_t *port, FC_UCAST_FLOW_CONTEXT_ENTRY_STRUCT * rdd_ucast_all,
        FC_UCAST_FLOW_CONTEXT_ETH_XTM_ENTRY_STRUCT * rdd_ucast_eth_xtm, int wan_flow_mode);
#endif

static int is_idx_pool_local;
extern void rdpa_system_is_hw_cso_and_sq_inc(void);
const bdmf_attr_enum_table_t rdpa_fc_accel_mode_enum_table =
{
    .type_name = "rdpa_fc_accel_enum_mode", .help = "Flow Cache Acceleration mode",
    .values = {
        {"layer3", 0},          /**< Layer3 */
        {"layer23", 1},         /**< Layer2 & 3 */
        {NULL, 0}
    }
};

/***************************************************************************
 * ucast object type
 **************************************************************************/

static struct bdmf_object *ucast_object;
static DEFINE_BDMF_FASTLOCK(ucast_lock);
/* static const bdmf_ipv6_t ipv6_null_addr = { {0} }; */

void _ucast_read_rdd_ip_flow_tunnel_result(rdd_fc_context_t *rdd_ip_flow_p, rdpa_ip_flow_result_t *rdpa_result_p)
{
    FC_UCAST_FLOW_CONTEXT_ENTRY_STRUCT *rdd_ucast_all = &rdd_ip_flow_p->fc_ucast_flow_context_entry;
    FC_UCAST_FLOW_CONTEXT_TUNNEL_ENTRY_STRUCT *rdd_ucast_tunnel = &rdd_ip_flow_p->fc_ucast_flow_context_tunnel_entry;
    int index;
    uint32_t *ctx_ptr = (uint32_t *)rdd_ucast_all->command_list;

    for (index = 0; index < TUNNEL_CTX_WORD_NUM; index++)
        SWAPBYTES(((uint8_t *)(ctx_ptr + index)),  sizeof(uint32_t));

    /* general ctx */
    rdpa_result_p->is_tunnel = rdd_ucast_all->is_tunnel;
    rdpa_result_p->cmd_list_length = rdd_ucast_all->command_list_length_32 << 2;
#if CHIP_VER >= RDP_GEN_60
    rdpa_result_p->cmd_list_data_length = (rdd_ucast_all->q_bytes_cnt << 2) -
        offsetof(FC_UCAST_FLOW_CONTEXT_ENTRY_STRUCT, command_list);
#endif
    rdpa_result_p->esp_o_udp = rdd_ucast_tunnel->esp_o_udp;

    /* tunnel ctx / parallel to cmd_list */
    rdpa_result_p->tunnel_inner_pkt_offset =  rdd_ucast_tunnel->tunnel_inner_pkt_offset - PACKET_HEADER_OFFSET;
    rdpa_result_p->tunnel_flowid =  rdd_ucast_tunnel->tunnel_flowid;
    rdpa_result_p->tunnel_key_offset = rdd_ucast_tunnel->tunnel_key_offset;
    rdpa_result_p->tunnel_key_mask = rdd_ucast_tunnel->tunnel_key_mask;
}
#if defined(CONFIG_RNR_UNKNOWN_UCAST_FLOODING)
static int _ucast_read_rdd_master_flow_flood(rdd_fc_context_t *rdd_ip_flow_p, rdpa_ip_flow_result_t *rdpa_result_p)
{
    int32_t i;
    FC_UCAST_FLOW_CONTEXT_ENTRY_STRUCT *rdd_ucast_all = &(rdd_ip_flow_p->fc_ucast_flow_context_entry);
    FC_UCAST_FLOOD_CONTEXT_ENTRY_STRUCT *rdd_ucast_flood = (FC_UCAST_FLOOD_CONTEXT_ENTRY_STRUCT *)rdd_ucast_all;

    rdpa_result_p->port_egress_obj = NULL;
    rdpa_result_p->is_flood = rdd_ucast_all->is_flood;

    rdpa_result_p->max_pkt_len = rdd_ucast_all->max_pkt_len;
    rdpa_result_p->cmd_list_length = rdd_ucast_all->command_list_length_32 << 2;
    rdpa_result_p->policer_obj = NULL;

    for (i = 0; i < RDD_FC_UCAST_FLOOD_CONTEXT_ENTRY_CLIENTS_VECTOR_NUMBER; i++)
    {
        rdpa_result_p->clients_vector[i] = rdd_ucast_flood->clients_vector[i];
    }
    rdpa_result_p->fwd_and_trap = rdd_ucast_flood->fwd_and_trap;
    rdpa_result_p->is_routed = rdd_ucast_flood->is_routed;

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
            rdpa_result_p->policer_obj = NULL;
        }
        else
        {
            bdmf_put(policer);
            rdpa_result_p->policer_obj = policer;
        }
    }
#endif

    /* RDD command list will never be bigger than RDPA command list array size */
    memcpy(rdpa_result_p->cmd_list, rdd_ucast_all->command_list, sizeof(rdd_ucast_all->command_list));

    return BDMF_ERR_OK;
}
#endif


int ucast_read_rdd_ip_flow_result(rdd_fc_context_t *rdd_ip_flow_p, rdpa_ip_flow_result_t *rdpa_result_p)
{
    FC_UCAST_FLOW_CONTEXT_ENTRY_STRUCT *rdd_ucast_all = &rdd_ip_flow_p->fc_ucast_flow_context_entry;
    FC_UCAST_FLOW_CONTEXT_ETH_XTM_ENTRY_STRUCT *rdd_ucast_eth_xtm = &rdd_ip_flow_p->fc_ucast_flow_context_eth_xtm_entry;
    FC_UCAST_FLOW_CONTEXT_WFD_NIC_ENTRY_STRUCT *rdd_ucast_wfd_nic = &rdd_ip_flow_p->fc_ucast_flow_context_wfd_nic_entry;
    FC_UCAST_FLOW_CONTEXT_WFD_DHD_ENTRY_STRUCT *rdd_ucast_wfd_dhd = &rdd_ip_flow_p->fc_ucast_flow_context_wfd_dhd_entry;
    FC_UCAST_FLOW_CONTEXT_RNR_DHD_ENTRY_STRUCT *rdd_ucast_rnr_dhd = &rdd_ip_flow_p->fc_ucast_flow_context_rnr_dhd_entry;
    port_drv_priv_t *port = NULL;
    int skip_egress_info = rdd_ucast_all->drop + rdd_ucast_all->spdsvc_flow;

    if (!rdd_ucast_all->drop)
    {
        rdpa_result_p->port_egress_obj = _port_obj_get_by_vport(rdd_ucast_all->vport);
        if (!rdpa_result_p->port_egress_obj)
            BDMF_TRACE_RET(BDMF_ERR_PARM, "Invalid port object (vport: %d)\n", rdd_ucast_all->vport);
    }

    if (skip_egress_info) /* No Egress info for drop and spdsvc flows */
        goto ucast_read_general_result;

    port = (port_drv_priv_t *)bdmf_obj_data(rdpa_result_p->port_egress_obj);

    switch (port->type)
    {
    case rdpa_port_wlan:
        rdpa_result_p->wfd.nic_ucast.is_wfd = rdd_ucast_all->is_unicast_wfd_any;
        if (rdd_ucast_all->is_unicast_wfd_any)
        {
            /* WFD mode */
            rdpa_result_p->queue_id = BDMF_INDEX_UNASSIGNED;
            rdpa_result_p->wfd.nic_ucast.is_chain = rdd_ucast_all->is_unicast_wfd_nic;

            if (rdd_ucast_all->is_unicast_wfd_nic)
            {
                /* WFD NIC mode */
                rdpa_result_p->wfd.nic_ucast.wfd_prio = rdd_ucast_all->wfd_prio;
                rdpa_result_p->wfd.nic_ucast.wfd_idx = rdd_ucast_all->wfd_idx;
                rdpa_result_p->wfd.nic_ucast.priority = rdd_ucast_all->priority;
                rdpa_result_p->wfd.nic_ucast.chain_idx = rdd_ucast_wfd_nic->chain_idx;
            }
            else
            {
                /* WFD DHD mode */
                rdpa_result_p->wfd.dhd_ucast.wfd_prio = rdd_ucast_all->wfd_prio;
                rdpa_result_p->wfd.dhd_ucast.wfd_idx = rdd_ucast_all->wfd_idx;
                rdpa_result_p->wfd.dhd_ucast.priority = rdd_ucast_all->priority;
                rdpa_result_p->wfd.dhd_ucast.ssid = rdd_ucast_wfd_dhd->wifi_ssid;
                rdpa_result_p->wfd.dhd_ucast.flowring_idx = rdd_ucast_wfd_dhd->flow_ring_id;
#ifdef XRDP_WLAN_L4S
                rdpa_result_p->wfd.dhd_ucast.is_l4s = rdd_ucast_all->coupled_classic_queue;
#endif
            }
        }
        else
        {
            /* Runner DHD offload mode */
            rdpa_result_p->rnr.radio_idx = rdd_ucast_rnr_dhd->radio_idx;
            rdpa_result_p->rnr.priority = rdd_ucast_all->priority;
            rdpa_result_p->rnr.ssid = rdd_ucast_rnr_dhd->wifi_ssid;
            rdpa_result_p->rnr.flowring_idx = rdd_ucast_rnr_dhd->flow_ring_id;
            rdpa_result_p->rnr.llcsnap_flag = rdd_ucast_rnr_dhd->llcsnap_flag;
            rdpa_result_p->rnr.flow_prio = rdd_ucast_all->dhd_flow_priority;
#ifdef XRDP_WLAN_L4S
            rdpa_result_p->rnr.is_l4s = rdd_ucast_all->coupled_classic_queue;
#endif
        }
        break;
    case rdpa_port_cpu:
        rdpa_result_p->queue_id = BDMF_INDEX_UNASSIGNED;
        break;

#if defined(CONFIG_RUNNER_GDX_SUPPORT) /* TX */
    case rdpa_port_gdx:
        if (!rdd_ucast_all->is_gdx_tx)
            BDMF_TRACE_RET(BDMF_ERR_PARM, "Invalid GDX port object\n");
        {
            FC_UCAST_FLOW_CONTEXT_GDX_ENTRY_STRUCT *rdd_ucast_gdx = &rdd_ip_flow_p->fc_ucast_flow_context_gdx_entry;
            rdpa_result_p->is_gdx_tx = 1;
            rdpa_result_p->gdx_prio = rdd_ucast_gdx->gdx_priority;
            rdpa_result_p->gdx_ctx_data = rdd_ucast_gdx->gdx_ctx_data;
        }
        break;
#endif

    case rdpa_port_emac:
    case rdpa_port_sf2_emac:
        rdpa_result_p->queue_id = BDMF_INDEX_UNASSIGNED;
#if (CHIP_VER >= RDP_GEN_100)
        if (rdd_ucast_all->is_service_queue)
        {
            /* On CRDP the final LAN queue (priority) is not in rdd_ucast_eth_xtm->queue —
               * it was stored in SERVICE_Q_TO_EGRESS_Q. Recover it from there. */
              uint32_t local_first_level_q = rdd_ucast_eth_xtm->queue
                  - tm_global_get_qm_base_address(TMGROUP_SERVICE_Q, QM_DS);
              uint32_t priority;
              if (!rdd_get_service_q_to_egress_q(local_first_level_q, &priority))
                  _rdpa_egress_tm_queue_id_by_lan_port_qm_queue(port->type, port->index,
                      (int)priority, &rdpa_result_p->queue_id);
        }
        else
#endif
        _rdpa_egress_tm_queue_id_by_lan_port_qm_queue(port->type, port->index, rdd_ucast_eth_xtm->queue, &rdpa_result_p->queue_id);
#if defined(CONFIG_MULTI_IMP_SF2_LAG_PORT_SUPPORT)
        rdpa_result_p->lag_port = rdd_ucast_eth_xtm->egress_info;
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
        rdpa_result_p->wan_flow = rdd_ucast_eth_xtm->egress_port;
        rdpa_result_p->wan_flow_mode = rdd_ucast_eth_xtm->egress_info & 0x1;
        rdpa_result_p->queue_id = BDMF_INDEX_UNASSIGNED;
        _rdpa_egress_tm_queue_id_by_wan_flow_port_qm_queue(&rdpa_result_p->wan_flow, PORT_OBJECT_VPORT_GET(port), port->type,
            rdd_ucast_eth_xtm->queue, &rdpa_result_p->queue_id);
        break;

    default:
        BDMF_TRACE_RET(BDMF_ERR_PARM, "Invalid port type %s\n", port->name);
    }

    rdpa_result_p->service_q_id = rdd_ucast_all->service_queue_id;
    rdpa_result_p->is_service_queue = rdd_ucast_all->is_service_queue;
    rdpa_result_p->drop_eligibility = !rdd_ucast_all->is_wred_high_prio;
    rdpa_result_p->is_mapt_us = rdd_ucast_all->is_mapt_us;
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
            rdpa_result_p->policer_obj = NULL;
        }
        else
        {
            bdmf_put(policer);
            rdpa_result_p->policer_obj = policer;
        }
    }
#endif
    rdpa_result_p->cpu_reason = rdd_ucast_all->cpu_reason;
    rdpa_result_p->pathstat_idx = rdd_ucast_all->pathstat_idx;
#if defined(SCORE_SUPPORT)
    rdpa_result_p->score_stream_incarn = rdd_ucast_all->score_stream_incarn;
    rdpa_result_p->score_stream_dir = rdd_ucast_all->score_stream_dir;
    rdpa_result_p->score_stream_id = rdd_ucast_all->score_stream_id;
    rdpa_result_p->score_dcp_bitmask = rdd_ucast_all->score_dcp_bitmask;
#endif
    rdpa_result_p->is_ingqos_high_prio = rdd_ucast_all->is_ingqos_high_prio;
    rdpa_result_p->is_flood = rdd_ucast_all->is_flood;

#if defined(CONFIG_DYNAMIC_LB_LAG_SUPPORT)
    if (!rdd_ucast_all->is_tcpspdtest && rdd_ucast_all->is_lag)
    {
        rdpa_result_p->is_lag = rdd_ucast_all->is_lag;
        rdpa_result_p->lag_hash_idx = rdd_ucast_all->lag_hash_idx;
    }
#endif

#if CHIP_VER >= RDP_GEN_60
    rdpa_result_p->tx_adjust = rdd_ucast_all->tx_adjust;
#else
    /* Gen6 HW uses TOS in flow key; Gen3/4/5 put TOS in flow context */
    rdpa_result_p->tos = rdd_ucast_all->tos;
#endif
    rdpa_result_p->cntxt_ext = rdd_ucast_all->overflow;
#if defined(CONFIG_RNR_IP_ADDR_TABLE)
    rdpa_result_p->ip_addresses_table_index = rdd_ucast_all->ip_addresses_table_index;
#else
    rdpa_result_p->ip_addresses_table_index = RDPA_UCAST_IP_ADDRESSES_TABLE_INDEX_INVALID; /* not in use */
#endif

    if (rdd_ucast_all->is_tunnel)
    {
        _ucast_read_rdd_ip_flow_tunnel_result(rdd_ip_flow_p, rdpa_result_p);
    }
    else
#if defined(CONFIG_RNR_UNKNOWN_UCAST_FLOODING)
    /* todo: add l3 flooding support here */

#endif
#if defined(CONFIG_RUNNER_FWD_FLOW_CSO)
    rdpa_result_p->is_hw_cso = rdd_ucast_all->is_hw_cso;
#endif

ucast_read_general_result:

    rdpa_result_p->drop = rdd_ucast_all->drop;
    rdpa_result_p->is_routed = rdd_ucast_all->is_routed;
    rdpa_result_p->is_l2_accel = rdd_ucast_all->is_l2_accel;
    rdpa_result_p->cmd_list_length = rdpa_result_p->cmd_list_length - offsetof(FC_UCAST_FLOW_CONTEXT_ENTRY_STRUCT, command_list);
    rdpa_result_p->max_pkt_len = rdd_ucast_all->max_pkt_len;
    rdpa_result_p->spdsvc = rdd_ucast_all->spdsvc_flow;
    rdpa_result_p->is_tcpspdtest = rdd_ucast_all->is_tcpspdtest;
    if (rdd_ucast_all->is_tcpspdtest)
        rdpa_result_p->tunnel_inner_pkt_offset = rdd_ucast_all->tunnel_inner_pkt_offset;
    rdpa_result_p->spdtest_stream_id = rdd_ucast_all->spdtest_stream_id;
    rdpa_result_p->tcpspdtest_is_upload = rdd_ucast_all->tcpspdtest_is_upload;
#if CHIP_VER >= RDP_GEN_60
    rdpa_result_p->cmd_list_data_length = (rdd_ucast_all->q_bytes_cnt << 2) -
        offsetof(FC_UCAST_FLOW_CONTEXT_ENTRY_STRUCT, command_list);
#endif
#if defined(CONFIG_RUNNER_FPI)
    rdpa_result_p->vtag_check = rdd_ucast_all->vtag_check;
    rdpa_result_p->vtag_value = rdd_ucast_all->vtag;
    rdpa_result_p->ethmac_validate = rdd_ucast_all->ethmac_validate;

    /* IP fragmentation related fields */
    rdpa_result_p->ignore_df = rdd_ucast_all->ignore_df;
    rdpa_result_p->is_ip_frag_eligible = rdd_ucast_all->eligible_for_ip_fragmentation;
    rdpa_result_p->ip_frag_max_ip_payload_size = rdd_ucast_all->ip_frag_max_ip_payload_size;
    rdpa_result_p->ip_frag_fixed_hdr_size = rdd_ucast_all->ip_frag_fixed_hdr_size;
    rdpa_result_p->ip_frag_fragment_ip_hdr_offset = rdd_ucast_all->ip_frag_fragment_ip_hdr_offset;
    rdpa_result_p->ip_frag_outer_ip_hdr_offset = rdd_ucast_all->ip_frag_outer_ip_hdr_offset;
    rdpa_result_p->ip_frag_llcsnap_length_offset = rdd_ucast_all->ip_frag_llcsnap_length_offset;
    rdpa_result_p->insert_ipv4_ipid = rdd_ucast_all->insert_ipv4_ipid;
    rdpa_result_p->ipid_cntr_id = rdd_ucast_all->ipid_cntr_id;
#endif

    /* RDD command list will never be bigger than RDPA command list array size */
    memcpy(rdpa_result_p->cmd_list, rdd_ucast_all->command_list, sizeof(rdd_ucast_all->command_list));

    return BDMF_ERR_OK;
}

static int _ucast_read_rdd_ip_flow(bdmf_index index, rdpa_ip_flow_info_t *info)
{
    rdd_fc_context_t rdd_context_entry = {};
    rdd_l3_flow_key_t rdd_key_entry = {};
    uint32_t rdd_flow_id = index;
    bdmf_index dummy_index = 0; /* Not used but just passed to satisfy function parameters */
    int rc = 0;
    rdd_ctx_size ctx_size;

#if defined(CONFIG_RUNNER_FPI)
    natc_flow_id_t natc_flow_id = {.word = index};
#endif

    /* read the ip flow data from the RDD */
    memset(info, 0, sizeof(*info));

    rc = rdd_connection_entry_get(0, rdd_flow_id, &rdd_key_entry, &dummy_index, &ctx_size);
    if (rc)
    {
        return BDMF_ERR_NOENT;
    }

    memcpy(&info->key.src_ip, &rdd_key_entry.src_ip, sizeof(bdmf_ip_t));
    memcpy(&info->key.dst_ip, &rdd_key_entry.dst_ip, sizeof(bdmf_ip_t));
    info->key.prot = rdd_key_entry.prot;
    info->key.src_port = rdd_key_entry.src_port;
    info->key.dst_port = rdd_key_entry.dst_port;
    info->key.tcp_pure_ack = rdd_key_entry.tcp_pure_ack;
    info->key.is_ctx_ext = rdd_key_entry.is_ctx_ext;
    info->key.port_ingress_obj = _port_obj_get_by_vport(rdd_key_entry.lookup_port);
#if defined(CONFIG_RUNNER_FPI)
    info->key.fpi_mode = natc_tbl_id_to_fpi_mode(natc_flow_id.tbl_idx);
#endif
#if defined(XRDP_RGEN6)
    info->key.vtag_num = rdd_key_entry.vtag_num;
    info->key.pbit = rdd_key_entry.pbit;
    info->key.tos = rdd_key_entry.tos;
#endif

    /* init "cmd_list_length" from ctx_size (see rdd_var_ctx_size_to_cmd_list_len()).
     * Final value for the is_ctx_ext early-return; otherwise re-derived after the context read. */
#if CHIP_VER >= RDP_GEN_60 && defined(USE_NATC_VAR_CONTEXT_LEN)
    info->result.cmd_list_length = rdd_var_ctx_size_to_cmd_list_len(ctx_size, info->key.is_ctx_ext);
#else
    info->result.cmd_list_length = ctx_size * 8;
#endif

#if defined(CONFIG_BCM_RDPA_CNTXT_EXT_SUPPORT)
    if (info->key.is_ctx_ext)
    {
        info->key.dir = rdpa_dir_us;
        /* no static context to read
           dynamic context is not printed */
        return 0;
    }
#endif

    rc = rdd_context_entry_get(rdd_flow_id, &rdd_context_entry);
    if (rc || rdd_context_entry.fc_ucast_flow_context_entry.is_l2_accel ||
        rdd_context_entry.fc_ucast_flow_context_entry.multicast_flag)
    {
        return BDMF_ERR_NOENT;
    }

    /* FIXME: This should be moved to RDD! */
    info->key.dir = rdd_context_entry.fc_ucast_flow_context_entry.connection_direction;

#if defined(CONFIG_RNR_UNKNOWN_UCAST_FLOODING)
    if (rdd_context_entry.fc_ucast_flow_context_entry.is_flood && rdd_key_entry.prot < FLOOD_CLIENT_IDX_BIAS_L3) /* flooding master flow */
    {
        rc = _ucast_read_rdd_master_flow_flood(&rdd_context_entry, &info->result);
        info->result.is_group_master = 1;
    }
    else
#endif
    {
        rc = ucast_read_rdd_ip_flow_result(&rdd_context_entry, &info->result);
#if defined(CONFIG_RNR_UNKNOWN_UCAST_FLOODING)
        if (rdd_context_entry.fc_ucast_flow_context_entry.is_flood)
        {
            info->key.client_idx = rdd_key_entry.client_idx;
        }
#endif
        info->result.is_group_master = 0;
#if defined(CONFIG_RUNNER_SPU_OFFLOAD)
    if (rdd_context_entry.fc_ucast_flow_context_entry.is_spu_flow)
    {
        info->result.spu = 1;
        info->result.crypto_session_id = rdd_context_entry.fc_ucast_flow_context_crypto_session_entry.session_id;
    }
#endif
    }

#if CHIP_VER >= RDP_GEN_60 && defined(USE_NATC_VAR_CONTEXT_LEN)
    /* Override cmd_list_length set by the read helpers above (from the non-host-owned
     * command_list_length_32) with the ctx_size-derived value (see rdd_var_ctx_size_to_cmd_list_len()). */
    info->result.cmd_list_length = rdd_var_ctx_size_to_cmd_list_len(ctx_size, 0);
#endif

    return 0;
}

#if defined(RDP_SIM)
#define dump_flow_data(key) \
    _dump_flow_data(__FUNCTION__, __LINE__, key)
static void _dump_flow_data(const char *func, int line, const rdpa_ip_flow_info_t * const info)
{
    uint8_t *pa;
    port_drv_priv_t *port;

    if (!info->result.port_egress_obj)
        return;
    port = (port_drv_priv_t *)bdmf_obj_data(info->result.port_egress_obj);

    bdmf_trace("egress_port:        %d\n", PORT_OBJECT_VPORT_GET(port));
    bdmf_trace("queue_id:           %d\n", info->result.queue_id);
    bdmf_trace("wan_flow:           %d\n", info->result.wan_flow);
    bdmf_trace("wan_flow_mode:      %d\n", info->result.wan_flow_mode);
    bdmf_trace("is_routed:          %d\n", info->result.is_routed);
    bdmf_trace("is_l2_accel:        %d\n", info->result.is_l2_accel);
    bdmf_trace("drop:               %d\n", info->result.drop);
#if defined(CONFIG_RNR_IP_ADDR_TABLE)
    bdmf_trace("ip_addr_table_idx:  %d\n", info->result.ip_addresses_table_index);
#endif
    bdmf_trace("max_pkt_len:        %d\n", info->result.max_pkt_len);
    bdmf_trace("tos:                %d\n", info->result.tos);
#if defined(CONFIG_MULTI_IMP_SF2_LAG_PORT_SUPPORT)
    bdmf_trace("lag_port:           %d\n", info->result.lag_port);
#endif
    bdmf_trace("wl_metadata:        %d\n", info->result.wl_metadata);
    bdmf_trace("cmd_list_length:    %d\n", info->result.cmd_list_length);
    bdmf_trace("cmd_list_data_length: %d\n", info->result.cmd_list_data_length);
    bdmf_trace("tx_adjust:          %d\n", (int8_t)info->result.tx_adjust);
    pa = (uint8_t *)&(info->key.src_ip.addr.ipv4);
    bdmf_trace("src_ip:             %d.%d.%d.%d\n", pa[3], pa[2], pa[1], pa[0]);
    pa = (uint8_t *)&(info->key.dst_ip.addr.ipv4);
    bdmf_trace("dst_ip:             %d.%d.%d.%d\n", pa[3], pa[2], pa[1], pa[0]);
    bdmf_trace("src_port:           %d\n"    , info->key.src_port);
    bdmf_trace("dst_port:           %d\n"    , info->key.dst_port);
    bdmf_trace("prot:               %d\n"    , info->key.prot);
    bdmf_trace("dir:                %d\n"    , info->key.dir);
}
#endif

#if defined(CONFIG_RNR_UNKNOWN_UCAST_FLOODING)
static int32_t _ucast_prepare_l3_flooding_master(rdpa_ip_flow_info_t * const info,
    rdd_fc_context_t *rdd_context_entry)
{
    /* in case of the flooding master replication, it's required to update client vector and fwd and trap flag */
    FC_UCAST_FLOOD_CONTEXT_ENTRY_STRUCT *rdd_ucast_flood = (FC_UCAST_FLOOD_CONTEXT_ENTRY_STRUCT *)rdd_context_entry;
    int32_t i;
    FC_UCAST_FLOW_CONTEXT_ENTRY_STRUCT *rdd_ucast_all = &rdd_context_entry->fc_ucast_flow_context_entry;

    for (i = 0; i < RDD_FC_UCAST_FLOOD_CONTEXT_ENTRY_CLIENTS_VECTOR_NUMBER; i++)
    {
        rdd_ucast_flood->clients_vector[i] = info->result.clients_vector[i];
    }
    rdd_ucast_flood->fwd_and_trap = info->result.fwd_and_trap;
    rdd_ucast_flood->is_routed = info->result.is_routed;

    rdd_ucast_all->is_l2_accel = info->result.is_l2_accel;
    rdd_ucast_all->is_flood = info->result.is_flood;
    rdd_ucast_all->max_pkt_len = info->result.max_pkt_len;


#if defined(POLICER_SUPPORT)
    if (info->result.policer_obj)
    {
        bdmf_number policer_idx;
        int rc;

        rc = rdpa_policer_index_get(info->result.policer_obj, &policer_idx);
        if (rc)
            BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "Cannot find policer %d\n", (int)policer_idx);

        policer_idx = policer_hw_index_get(policer_idx);
        if (policer_idx < 0 || policer_idx >= RDD_POLICER_PARAMS_TABLE_SIZE)
            BDMF_TRACE_RET(BDMF_ERR_RANGE, "Invalid policer hardware index %d\n", (int)policer_idx);

        rdd_ucast_all->policer_id = policer_idx;
        rdd_ucast_all->policer_en = 1;
    }
    else /* policer object destroyed */
        rdd_ucast_all->policer_en = 0;
#endif

#if defined(CONFIG_RNR_IP_ADDR_TABLE)
    rdd_ucast_all->ip_addresses_table_index = info->result.ip_addresses_table_index;
#endif
    /* Mark the context valid bit as well, to avoid the need to mark it in rdd_connection_entry_add() */
    rdd_ucast_all->valid = 1;

    return BDMF_ERR_OK;
}

#endif

void _ucast_prepare_rdd_ip_flow_tunnel_result(rdd_fc_context_t *rdd_context_entry,
    rdpa_ip_flow_result_t *const rdpa_ip_flow_result_p)
{
    FC_UCAST_FLOW_CONTEXT_ENTRY_STRUCT *rdd_ucast_all = &rdd_context_entry->fc_ucast_flow_context_entry;
    FC_UCAST_FLOW_CONTEXT_TUNNEL_ENTRY_STRUCT *rdd_ucast_tunnel = &rdd_context_entry->fc_ucast_flow_context_tunnel_entry;
    int index;
    uint32_t *ctx_ptr;

    rdd_ucast_tunnel->is_inner_hdr_l3 = rdpa_ip_flow_result_p->is_inner_hdr_l3;
    rdd_ucast_tunnel->esp_o_udp = rdpa_ip_flow_result_p->esp_o_udp;
    rdd_ucast_tunnel->tunnel_inner_pkt_offset = rdpa_ip_flow_result_p->tunnel_inner_pkt_offset + PACKET_HEADER_OFFSET;
    rdd_ucast_tunnel->tunnel_flowid = rdpa_ip_flow_result_p->tunnel_flowid;
    rdd_ucast_tunnel->tunnel_key_offset = rdpa_ip_flow_result_p->tunnel_key_offset;
    rdd_ucast_tunnel->tunnel_key_mask = rdpa_ip_flow_result_p->tunnel_key_mask;

#if defined(CONFIG_RUNNER_FPI)
    rdd_ucast_all->vtag_check = rdpa_ip_flow_result_p->vtag_check;
    rdd_ucast_all->vtag = rdpa_ip_flow_result_p->vtag_value;
    rdd_ucast_all->ethmac_validate = rdpa_ip_flow_result_p->ethmac_validate;

    if (rdpa_ip_flow_result_p->ethmac_validate)
    {
        uint8_t macs_crc_buf[8] = {};
        uint32_t mac_crc;

        /* Round each mac to 8 bytes (Padding 2 zero bytes after MAC) */
        memcpy(macs_crc_buf,
               &rdpa_ip_flow_result_p->dst_mac_valid.b[0], sizeof(bdmf_mac_t));
        mac_crc = rdd_crc_buf_calc_crc32(macs_crc_buf, 8);
        rdd_ucast_all->da_crc_valid = mac_crc;

        /* Round each mac to 8 bytes (Padding 2 zero bytes after MAC) */
        memcpy(macs_crc_buf,
               &rdpa_ip_flow_result_p->src_mac_valid.b[0], sizeof(bdmf_mac_t));
        mac_crc = rdd_crc_buf_calc_crc32(macs_crc_buf, 8);
        rdd_ucast_all->sa_crc_valid = mac_crc;
    }
#endif

    ctx_ptr = (uint32_t *)rdd_ucast_all->command_list;
    for (index = 0; index < TUNNEL_CTX_WORD_NUM; index++)
        SWAPBYTES(((uint8_t *)(ctx_ptr + index)),  sizeof(uint32_t));
}

/* Function: _ucast_update_rdd_ip_flow_context_params()
 * Description: Updates the RDD context based on RDPA info */
static int _ucast_update_rdd_ip_flow_context_params(const rdpa_ip_flow_info_t * const info,
                                                    rdd_fc_context_t *rdd_ip_flow_context)
{
    FC_UCAST_FLOW_CONTEXT_ENTRY_STRUCT *rdd_ucast_all = &rdd_ip_flow_context->fc_ucast_flow_context_entry;
    port_drv_priv_t *port;

#if defined(RDP_SIM)
    dump_flow_data(info);
#endif

    if (info->result.is_tunnel)
    {
        rdd_ucast_all->valid = 1;
        _ucast_prepare_rdd_ip_flow_tunnel_result(rdd_ip_flow_context, (rdpa_ip_flow_result_t * const)&(info->result));
    }

    _ucast_prepare_service_queue_params(info, rdd_ip_flow_context);

    port = (port_drv_priv_t *)bdmf_obj_data(info->result.port_egress_obj);
    rdd_ucast_all->vport = PORT_OBJECT_VPORT_GET(port);

#if defined(SCORE_SUPPORT)
    rdd_ucast_all->score_stream_incarn = info->result.score_stream_incarn;
    rdd_ucast_all->score_stream_dir = info->result.score_stream_dir;
    rdd_ucast_all->score_stream_id = info->result.score_stream_id;
    rdd_ucast_all->score_dcp_bitmask = info->result.score_dcp_bitmask;
    rdd_ucast_all->is_score = !!rdd_ucast_all->score_stream_id;
#endif

#if defined(POLICER_SUPPORT)
    if (info->result.policer_obj)
    {
        bdmf_number policer_idx;
        int rc, policer_hw_idx;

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
    return BDMF_ERR_OK;
}

#if defined(BCM63158)
void flow_result_egress_phy_set(port_drv_priv_t *port, FC_UCAST_FLOW_CONTEXT_ENTRY_STRUCT *rdd_ucast_all,
    FC_UCAST_FLOW_CONTEXT_ETH_XTM_ENTRY_STRUCT *rdd_ucast_eth_xtm, int wan_flow_mode)
{
    switch (port->type)
    {
    case rdpa_port_emac:
    case rdpa_port_sf2_emac:
        rdd_ucast_all->egress_phy = (port->is_wan) ? rdd_egress_phy_eth_wan : rdd_egress_phy_eth_lan;
        break;

    case rdpa_port_dsl:
        rdd_ucast_all->egress_phy = rdd_egress_phy_dsl;
        rdd_ucast_eth_xtm->egress_info = wan_flow_mode;
        break;

#if !defined(RDP_UFC)
    case rdpa_port_gpon:
    case rdpa_port_epon:
    case rdpa_port_xgpon:
    case rdpa_port_xepon:
        rdd_ucast_all->egress_phy = (rdd_egress_phy_gpon & 0x03);
        rdd_ucast_eth_xtm->egress_phy_ext = (rdd_egress_phy_gpon >> 2);
        break;
#endif

    case rdpa_port_wlan:
        rdd_ucast_all->egress_phy = rdd_egress_phy_wlan;
        break;

    default:
        break;
    }
}
#endif

/* Function: ucast_prepare_rdd_ip_flow_result()
 * Description: Prepare RDD flow context based on RDPA flow info */
int ucast_prepare_rdd_ip_flow_result(rdpa_ip_flow_result_t * const rdpa_ip_flow_result_p,
                                     bdmf_object_handle port_ingress_obj,
                                     rdd_fc_context_t *rdd_context_entry)
{
    FC_UCAST_FLOW_CONTEXT_ENTRY_STRUCT *rdd_ucast_all = &rdd_context_entry->fc_ucast_flow_context_entry;
    FC_UCAST_FLOW_CONTEXT_ETH_XTM_ENTRY_STRUCT *rdd_ucast_eth_xtm = &rdd_context_entry->fc_ucast_flow_context_eth_xtm_entry;
    FC_UCAST_FLOW_CONTEXT_WFD_NIC_ENTRY_STRUCT *rdd_ucast_wfd_nic = &rdd_context_entry->fc_ucast_flow_context_wfd_nic_entry;
    FC_UCAST_FLOW_CONTEXT_WFD_DHD_ENTRY_STRUCT *rdd_ucast_wfd_dhd = &rdd_context_entry->fc_ucast_flow_context_wfd_dhd_entry;
    FC_UCAST_FLOW_CONTEXT_RNR_DHD_ENTRY_STRUCT *rdd_ucast_rnr_dhd = &rdd_context_entry->fc_ucast_flow_context_rnr_dhd_entry;
    int rc_id = 0, rc = 0;
    int priority = 0, skip_egress_info;
    port_drv_priv_t *port = NULL;
    int sq_qm_queue_id = 0;

    /* Mark the context valid bit as well, to avoid the need to mark it in rdd_connection_entry_add() */
    rdd_ucast_all->valid = 1;

    /* common fields that need to be updated before "drop" */
    rdd_ucast_all->is_routed = rdpa_ip_flow_result_p->is_routed;
    rdd_ucast_all->is_l2_accel = rdpa_ip_flow_result_p->is_l2_accel;

#if defined(CONFIG_RUNNER_FPI)
    rdd_ucast_all->vtag_check = rdpa_ip_flow_result_p->vtag_check;
    rdd_ucast_all->vtag = rdpa_ip_flow_result_p->vtag_value;
    rdd_ucast_all->ethmac_validate = rdpa_ip_flow_result_p->ethmac_validate;

    if (rdpa_ip_flow_result_p->ethmac_validate)
    {
        uint8_t macs_crc_buf[8] = {};
        uint32_t mac_crc;

        /* Round each mac to 8 bytes (Padding 2 zero bytes after MAC) */
        memcpy(macs_crc_buf,
               &rdpa_ip_flow_result_p->dst_mac_valid.b[0], sizeof(bdmf_mac_t));
        mac_crc = rdd_crc_buf_calc_crc32(macs_crc_buf, 8);
        rdd_ucast_all->da_crc_valid = mac_crc;

        /* Round each mac to 8 bytes (Padding 2 zero bytes after MAC) */
        memcpy(macs_crc_buf,
               &rdpa_ip_flow_result_p->src_mac_valid.b[0], sizeof(bdmf_mac_t));
        mac_crc = rdd_crc_buf_calc_crc32(macs_crc_buf, 8);
        rdd_ucast_all->sa_crc_valid = mac_crc;
    }

    /* IP fragmentation related fields */
    rdd_ucast_all->ignore_df = rdpa_ip_flow_result_p->ignore_df;
    rdd_ucast_all->eligible_for_ip_fragmentation = rdpa_ip_flow_result_p->is_ip_frag_eligible;
    rdd_ucast_all->ip_frag_max_ip_payload_size = rdpa_ip_flow_result_p->ip_frag_max_ip_payload_size;
    rdd_ucast_all->ip_frag_fixed_hdr_size = rdpa_ip_flow_result_p->ip_frag_fixed_hdr_size;
    rdd_ucast_all->ip_frag_fragment_ip_hdr_offset = rdpa_ip_flow_result_p->ip_frag_fragment_ip_hdr_offset;
    rdd_ucast_all->ip_frag_outer_ip_hdr_offset = rdpa_ip_flow_result_p->ip_frag_outer_ip_hdr_offset;
    rdd_ucast_all->ip_frag_llcsnap_length_offset = rdpa_ip_flow_result_p->ip_frag_llcsnap_length_offset;
    rdd_ucast_all->insert_ipv4_ipid = rdpa_ip_flow_result_p->insert_ipv4_ipid;
    rdd_ucast_all->ipid_cntr_id = rdpa_ip_flow_result_p->ipid_cntr_id;
#endif

    rdd_ucast_all->max_pkt_len = rdpa_ip_flow_result_p->max_pkt_len;
    if (rdpa_ip_flow_result_p->spdsvc)
    {
        rdd_ucast_all->spdsvc_flow = 1;
#if defined(RDP_UFC)
        rdd_ucast_all->exclude_extension_header = 1;
#endif
    }
    rdd_ucast_all->is_tcpspdtest = rdpa_ip_flow_result_p->is_tcpspdtest;
    rdd_ucast_all->spdtest_stream_id = rdpa_ip_flow_result_p->spdtest_stream_id;
    rdd_ucast_all->tcpspdtest_is_upload = rdpa_ip_flow_result_p->tcpspdtest_is_upload;
    rdd_ucast_all->drop = rdpa_ip_flow_result_p->drop;
    if (rdpa_ip_flow_result_p->is_tcpspdtest)
        rdd_ucast_all->tunnel_inner_pkt_offset = rdpa_ip_flow_result_p->tunnel_inner_pkt_offset;

    if (!rdd_ucast_all->drop)
    {
        port = (port_drv_priv_t *)bdmf_obj_data(rdpa_ip_flow_result_p->port_egress_obj);
        rdd_ucast_all->vport = PORT_OBJECT_VPORT_GET(port);
#if defined(BCM63158)
        flow_result_egress_phy_set(port, rdd_ucast_all, rdd_ucast_eth_xtm,
                                   rdpa_ip_flow_result_p->wan_flow_mode);
#endif
    }

    skip_egress_info = rdd_ucast_all->drop + rdd_ucast_all->spdsvc_flow;
    if (skip_egress_info)
    {
        return rc;
    }

    rdd_ucast_all->is_tunnel = rdpa_ip_flow_result_p->is_tunnel;
    if (rdpa_ip_flow_result_p->is_tunnel)
    {
        _ucast_prepare_rdd_ip_flow_tunnel_result(rdd_context_entry, rdpa_ip_flow_result_p);
    }

    rdd_ucast_all->service_queue_id = rdpa_ip_flow_result_p->service_q_id;
    rdd_ucast_all->is_mapt_us = rdpa_ip_flow_result_p->is_mapt_us;
    rdd_ucast_all->cpu_reason = rdpa_ip_flow_result_p->cpu_reason;
    rdd_ucast_all->is_flood = rdpa_ip_flow_result_p->is_flood;
    rdd_ucast_all->is_unicast_wfd_any = 0;
    rdd_ucast_all->pathstat_idx = rdpa_ip_flow_result_p->pathstat_idx;
#if defined(SCORE_SUPPORT)
    rdd_ucast_all->score_stream_incarn = rdpa_ip_flow_result_p->score_stream_incarn;
    rdd_ucast_all->score_stream_dir = rdpa_ip_flow_result_p->score_stream_dir;
    rdd_ucast_all->score_stream_id = rdpa_ip_flow_result_p->score_stream_id;
    rdd_ucast_all->score_dcp_bitmask = rdpa_ip_flow_result_p->score_dcp_bitmask;
    rdd_ucast_all->is_score = !!rdd_ucast_all->score_stream_id;
#endif
    rdd_ucast_all->is_ingqos_high_prio = rdpa_ip_flow_result_p->is_ingqos_high_prio;

#if defined(CONFIG_DYNAMIC_LB_LAG_SUPPORT)
    if (!rdpa_ip_flow_result_p->is_tcpspdtest && (rdpa_ip_flow_result_p->is_lag == 1))
    {
        rdd_ucast_all->is_lag = rdpa_ip_flow_result_p->is_lag;
        rdd_ucast_all->lag_hash_idx = rdpa_ip_flow_result_p->lag_hash_idx;
    }
#endif

#if CHIP_VER >= RDP_GEN_60
    rdd_ucast_all->tx_adjust = rdpa_ip_flow_result_p->tx_adjust;
#else
    /* Gen6 HW uses TOS in flow key; Gen3/4/5 put TOS in flow context */
    rdd_ucast_all->tos = rdpa_ip_flow_result_p->tos;
#endif
#if defined(RDP_UFC)
    rdd_ucast_all->is_egress_phy_wlan = 0;
#endif
#if defined(CONFIG_RUNNER_FWD_FLOW_CSO)
    rdd_ucast_all->is_hw_cso = rdpa_ip_flow_result_p->is_hw_cso;
    if (rdpa_ip_flow_result_p->is_hw_cso && rdpa_ip_flow_result_p->is_service_queue)
    {
        BDMF_TRACE_ERR("Illegal HW_SO and service queue settings\n");
        rdpa_system_is_hw_cso_and_sq_inc();
    }
#endif

    rdd_ucast_all->is_service_queue = rdpa_ip_flow_result_p->is_service_queue;
    if (rdd_ucast_all->is_service_queue)
    {
        int channel = RDPA_DS_SERVICE_Q_CHANNEL;
        uint32_t service_q_id = rdpa_ip_flow_result_p->service_q_id;

        rc = _rdpa_egress_tm_dir_channel_queue_to_rdd(rdpa_dir_ds, &channel, service_q_id, &rc_id, &sq_qm_queue_id);
        if (rc)
        {
            bdmf_trace("Cannot find qm queue associated with service_q_id %d. Bypassing service queue.\n",
                (int)rdpa_ip_flow_result_p->service_q_id);
            rdd_ucast_all->is_service_queue = 0;
            rc = 0;
        }
        else
        {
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
    }

    if (!rdpa_ip_flow_result_p->drop) /* No Egress info for drop flows */
    {
        rdd_ucast_eth_xtm->egress_port = PORT_OBJECT_VPORT_GET(port);
        if (PORT_IS_WLAN(port)) /* WLAN-TX i.e. LAN/WAN to WLAN */
        {
#if defined(RDP_UFC)
            rdd_ucast_all->is_egress_phy_wlan = 1;
            rdd_ucast_all->exclude_extension_header = 1;
#endif
            rdd_ucast_all->is_unicast_wfd_any = rdpa_ip_flow_result_p->rnr.is_wfd;
            rdd_ucast_all->is_wred_high_prio = 0;

            if (rdpa_ip_flow_result_p->rnr.is_wfd)
            {
                /* common fields, must be in the same location */
                rdd_ucast_all->wfd_prio = rdpa_ip_flow_result_p->wfd.nic_ucast.wfd_prio;
                rdd_ucast_all->wfd_idx = rdpa_ip_flow_result_p->wfd.nic_ucast.wfd_idx;
                rdd_ucast_wfd_nic->is_mcast = ~rdpa_ip_flow_result_p->wfd.nic_ucast.is_wmf_enabled;

                if (rdpa_ip_flow_result_p->wfd.nic_ucast.is_chain)
                {
                    /* WFD NIC mode */
                    rdd_ucast_all->is_unicast_wfd_nic = 1;
                    rdd_ucast_all->priority = rdpa_ip_flow_result_p->wfd.nic_ucast.priority;
                    rdd_ucast_wfd_nic->chain_idx = rdpa_ip_flow_result_p->wfd.nic_ucast.chain_idx;
                }
                else
                {
                    /* WFD DHD mode */
                    rdd_ucast_all->is_unicast_wfd_nic = 0;
                    rdd_ucast_all->priority = rdpa_ip_flow_result_p->wfd.dhd_ucast.priority;
                    rdd_ucast_wfd_dhd->wifi_ssid = rdpa_ip_flow_result_p->wfd.dhd_ucast.ssid;
                    rdd_ucast_wfd_dhd->flow_ring_id = rdpa_ip_flow_result_p->wfd.dhd_ucast.flowring_idx;
#ifdef XRDP_WLAN_L4S
                    rdd_ucast_all->coupled_classic_queue = rdpa_ip_flow_result_p->wfd.dhd_ucast.is_l4s;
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
                        BDMF_TRACE_RET(rc, "WFD service queue configuration failed - queue %u (local %u) is already paired\n", sq_qm_queue_id, local_first_level_q);
                }
#endif
            }
            else
            {
                /* Runner DHD offload mode */
                rdd_ucast_all->is_unicast_wfd_nic = 0;
                rdd_ucast_all->priority = rdpa_ip_flow_result_p->rnr.priority;
                rdd_ucast_rnr_dhd->radio_idx = rdpa_ip_flow_result_p->rnr.radio_idx;
                rdd_ucast_rnr_dhd->wifi_ssid = rdpa_ip_flow_result_p->rnr.ssid;
                rdd_ucast_rnr_dhd->flow_ring_id = rdpa_ip_flow_result_p->rnr.flowring_idx;
                rdd_ucast_rnr_dhd->llcsnap_flag = rdpa_ip_flow_result_p->rnr.llcsnap_flag;
                rdd_ucast_all->dhd_flow_priority = rdpa_ip_flow_result_p->rnr.flow_prio;
#ifdef XRDP_WLAN_L4S
                rdd_ucast_all->coupled_classic_queue = rdpa_ip_flow_result_p->rnr.is_l4s;
#endif
#if (CHIP_VER >= RDP_GEN_100)
                if (rdd_ucast_all->is_service_queue == 1)
                {
                    /* Force dhd_flow_priority to a fixed value - used in tx_task_sq in the TM RNR */
                    rdd_ucast_all->dhd_flow_priority = CRDP_TM_DEFS_SERVICE_Q_DHD_PRIORITY;

                    /* For CRDP: the first level queue was stored in service_queue_id (as rdd_ucast_eth_xtm->queue was overloaded),
                     *           the second level queue will be stored in the TM Runner through the SERVICE_Q_TO_EGRESS_Q table (below). */
                    uint32_t local_first_level_q = sq_qm_queue_id - drv_qm_get_sq_start() + SERVICE_Q_QSET_DHD_PORT_OFFSET;
                    uint32_t radio_idx;

                    for (radio_idx = 0; radio_idx < 4; radio_idx++)
                    {
                        rc = rc ? rc : rdd_set_service_q_to_egress_q(local_first_level_q+radio_idx, QM_QUEUE_DHD_TX_POST_0+radio_idx);
                    }
                    if (rc)
                        BDMF_TRACE_RET(rc, "DHD service queue configuration failed - queue %u (local %u) is already paired\n", sq_qm_queue_id, local_first_level_q);
                }
#endif
            }
        }
#if defined(CONFIG_RUNNER_GDX_SUPPORT) /* TX */
        else if (rdpa_port_is_port_gdx(rdpa_ip_flow_result_p->port_egress_obj)) /* GENDEV-TX i.e. LAN/WAN to GENDEV */
        {
            FC_UCAST_FLOW_CONTEXT_GDX_ENTRY_STRUCT *rdd_ucast_gdx = &rdd_context_entry->fc_ucast_flow_context_gdx_entry;
            rdd_ucast_all->is_gdx_tx = 1;
#if defined(RDP_UFC)
            rdd_ucast_all->exclude_extension_header = 1;
#endif
            rdd_ucast_gdx->gdx_priority = rdpa_ip_flow_result_p->gdx_prio;
            rdd_ucast_gdx->gdx_ctx_data = rdpa_ip_flow_result_p->gdx_ctx_data;

#if (CHIP_VER >= RDP_GEN_100)
            if (rdd_ucast_all->is_service_queue == 1)
            {
                /* GDX TX packets are handed to the CPU like WFD-NIC service queue packets, so they
                 * share the CPU_PORT_OFFSET slot in the qset (both land on QM_QUEUE_CPU_RX_NORMAL). */
                uint32_t local_first_level_q = sq_qm_queue_id - drv_qm_get_sq_start() + SERVICE_Q_QSET_CPU_PORT_OFFSET;
                rc = rdd_set_service_q_to_egress_q(local_first_level_q, QM_QUEUE_CPU_RX_NORMAL);
                if (rc)
                    BDMF_TRACE_RET(rc, "GDX service queue configuration failed - queue %u (local %u) is already paired\n", sq_qm_queue_id, local_first_level_q);
            }
#endif
        }
#endif
        else
        {
            if (PORT_IS_PON_OR_DSL(port)) /* towards WAN */
            {
                rdd_ucast_eth_xtm->egress_port = rdpa_ip_flow_result_p->wan_flow;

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
                    rdpa_gem_flow_id_to_encrypt((int)rdpa_ip_flow_result_p->wan_flow, &enc);
                    rdd_ucast_eth_xtm->is_egress_encrypt = enc;
                }
#endif

                if ((!rdpa_ip_flow_result_p->drop) && (!rdpa_ip_flow_result_p->is_tcpspdtest))
                {
                    int channel = 0;


                    /* NOTE:  _rdpa_egress_tm_wan_flow_queue_to_rdd returns the hardware (QM) queue number
                       (tm_queue_hash_entry_t.rdp_queue_index) into &priority.
                    */
                    rc = _rdpa_egress_tm_wan_flow_queue_to_rdd(port->type, port->index,
                                rdpa_ip_flow_result_p->wan_flow, rdpa_ip_flow_result_p->queue_id, &channel,
                                &rc_id, &priority);
                    if (rc)
                    {
                        BDMF_TRACE_RET(rc, "ucast: US egress queue %u is not configured\n",
                                       rdpa_ip_flow_result_p->queue_id);
                    }
                    rdd_ucast_all->is_wred_high_prio = !rdpa_ip_flow_result_p->drop_eligibility;
                }
            }
            else /* towards Ethernet LAN */
            {
                rdd_ucast_eth_xtm->egress_port = PORT_OBJECT_VPORT_GET(port);
#if defined(CONFIG_MULTI_IMP_SF2_LAG_PORT_SUPPORT)
                rdd_ucast_eth_xtm->egress_info = rdpa_ip_flow_result_p->lag_port;
#endif

                if ((!rdpa_ip_flow_result_p->drop) &&
                    (!rdpa_ip_flow_result_p->esp_o_udp) &&
#if !defined(RDP_SIM) && defined(CONFIG_RUNNER_SPU_OFFLOAD)
                    (!rdpa_ip_flow_result_p->spu) &&
#endif
                    (!rdpa_ip_flow_result_p->is_tcpspdtest))
                {
                    /* This function shall be called to get rc_id and priority,
                     * so that packets are put in the correct Runner queue.
                     */

                    rc = _rdpa_egress_tm_lan_port_queue_to_rdd(port->type, port->index, rdpa_ip_flow_result_p->queue_id, &rc_id, &priority);
                    if (rc)
                    {
                        BDMF_TRACE_RET(rc, "ucast: DS egress queue %u is not configured\n",
                                       rdpa_ip_flow_result_p->queue_id);
                    }

                    rdd_ucast_all->is_wred_high_prio = !rdpa_ip_flow_result_p->drop_eligibility;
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
                    BDMF_TRACE_RET(rc, "ucast: service queue configuration failed (local_first_level_q %u is already paired)\n", local_first_level_q);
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
            if (PORT_IS_CPU_BOUND(port))
            {
                rdd_ucast_all->coupled_classic_queue = 0;
            }
            else if (rdd_ucast_all->is_service_queue == 0) /* L4S for service queues has been handled earlier. */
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
    }

#if defined(POLICER_SUPPORT)
    if (rdpa_ip_flow_result_p->policer_obj)
    {
        bdmf_number policer_idx;

        rc = rdpa_policer_index_get(rdpa_ip_flow_result_p->policer_obj, &policer_idx);
        if (rc)
            BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "Cannot find policer %d\n", (int)policer_idx);

        policer_idx = policer_hw_index_get(policer_idx);
        if (policer_idx < 0 || policer_idx >= RDD_POLICER_PARAMS_TABLE_SIZE)
            BDMF_TRACE_RET(BDMF_ERR_RANGE, "Invalid policer hardware index %d\n", (int)policer_idx);

        rdd_ucast_all->policer_id = policer_idx;
        rdd_ucast_all->policer_en = 1;
    }
    else /* policer object destroyed */
        rdd_ucast_all->policer_en = 0;
#endif

#if !defined(RDP_SIM)
#if defined(CONFIG_RUNNER_SPU_OFFLOAD)
    if (rdpa_ip_flow_result_p->spu)
    {
        FC_UCAST_FLOW_CONTEXT_CRYPTO_SESSION_ENTRY_STRUCT *rdd_ucast_crypto_session = &rdd_context_entry->fc_ucast_flow_context_crypto_session_entry;
        rdd_ucast_all->is_spu_flow = 1;
#if defined(RDP_UFC)
        rdd_ucast_all->exclude_extension_header = 1;
#endif
        rdd_ucast_crypto_session->session_id = rdpa_ip_flow_result_p->crypto_session_id;
        rdd_esp_filter_set(ACTION_FORWARD);
    }
#endif
#endif

#if defined(CONFIG_RNR_IP_ADDR_TABLE)
    rdd_ucast_all->ip_addresses_table_index = rdpa_ip_flow_result_p->ip_addresses_table_index;
#endif

    return rc;
}

void _ucast_prepare_rdd_ip_flow_key_params(rdd_l3_flow_key_t *dst_entry, const rdpa_ip_flow_key_t *src_entry)
{
    port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(src_entry->port_ingress_obj);
    uint8_t lookup_vport;

    memcpy(&dst_entry->src_ip, &src_entry->src_ip, sizeof(bdmf_ip_t));
    memcpy(&dst_entry->dst_ip, &src_entry->dst_ip, sizeof(bdmf_ip_t));
    dst_entry->prot = src_entry->prot;
    dst_entry->src_port = src_entry->src_port;
    dst_entry->dst_port = src_entry->dst_port;
    dst_entry->dir = src_entry->dir;
    dst_entry->tcp_pure_ack = src_entry->tcp_pure_ack;
#if defined(XRDP_RGEN6)
    dst_entry->vtag_num = src_entry->vtag_num;
    dst_entry->pbit = src_entry->pbit;
    dst_entry->tos = src_entry->tos;
#endif
    dst_entry->is_ctx_ext = src_entry->is_ctx_ext;
    rdd_ag_processing_vport_to_lookup_port_mapping_table_get(PORT_OBJECT_VPORT_GET(port), &lookup_vport);

    if (lookup_vport == 0xFF)
    {
        BDMF_TRACE_ERR("_ucast_prepare_rdd_ip_flow_key_params lookup_vport port is 255\n");
    }

    dst_entry->lookup_port = lookup_vport;
#if defined(CONFIG_RNR_UNKNOWN_UCAST_FLOODING)
    dst_entry->client_idx = src_entry->client_idx;
#endif
#if defined(CONFIG_RUNNER_FPI)
    dst_entry->fpi_mode = src_entry->fpi_mode;
#endif

    /* Tunnel inner flow has new key fields in tuple */
    if (src_entry->is_inner_flow || src_entry->spu_resp)
    {
        dst_entry->is_inner_flow = src_entry->is_inner_flow;
        dst_entry->spu_resp = src_entry->spu_resp;
        dst_entry->tunnel_key = src_entry->tunnel_key;
        dst_entry->tunnel_key_mask = src_entry->tunnel_key_mask;
        dst_entry->tunnel_flowid = src_entry->tunnel_flowid;
    }

#if defined(CONFIG_RUNNER_FPI)
    /* for IPsec offload session associated spu_response flows
    * are not applicable in FPI, make sure it is cleared */
    dst_entry->spu_resp = 0;
#endif
}

/* Function: _ucast_prepare_rdd_ip_flow_params()
 * Description: Prepare RDD flow context and lookup key based on RDPA flow info */
static int _ucast_prepare_rdd_ip_flow_params(rdpa_ip_flow_info_t * const info,
                                             rdd_ip_flow_t *rdd_ip_flow)
{
    int rc;

    /* Note: the direction of the flow is a weird concept.
     * It is not part of lookup key but stored in the context result
     * There is no use of it in context result as well for runner firmware.
     * Most likely usage of direction could be to identify which connection lkup table to use ??? */
    /* Store the direction in rdd context result from rdpa flow key explicitly here */
    rdd_ip_flow->context_entry.fc_ucast_flow_context_entry.connection_direction = info->key.dir;

    _ucast_prepare_rdd_ip_flow_key_params(&rdd_ip_flow->lookup_entry, &info->key);

#if defined(CONFIG_BCM_RDPA_CNTXT_EXT_SUPPORT)
    if (info->key.is_ctx_ext)
        return BDMF_ERR_OK;
#endif

#if defined(CONFIG_RNR_UNKNOWN_UCAST_FLOODING)
    if (info->result.is_group_master)
        rc = _ucast_prepare_l3_flooding_master(info, &rdd_ip_flow->context_entry);
    else
#endif
    {
        /* Prepare result/context */
        rc = ucast_prepare_rdd_ip_flow_result(&info->result, info->key.port_ingress_obj, &rdd_ip_flow->context_entry);
    }

#if defined(RDP_SIM)
    dump_flow_data(info);
#endif

    return rc;
}

/* Function: _ucast_post_rdd_flow_add_updates()
 * Description: Function to do some house keeping stuff post-flow-add to RDD */
static int _ucast_post_rdd_flow_add_updates(ucast_drv_priv_t *ucast, rdd_ip_flow_t *rdd_ip_flow,
                                            rdpa_ip_flow_info_t *info, uint32_t *rdpa_flow_idx_main_p,
                                            uint32_t rdpa_flow_idx_main)
{
    uint32_t rdpa_flow_idx;
    uint32_t rdpa_flow_id;
    uint32_t rdd_flow_id;

    if (rdpa_flow_idx_pool_get_index(ucast->flow_idx_pool_p, &rdpa_flow_idx))
    {
        return BDMF_ERR_NORES;
    }

    rdd_flow_id = rdd_ip_flow->entry_index;
    rdpa_flow_id = rdpa_build_flow_id(rdd_flow_id, RDPA_FLOW_TUPLE_L3);
    rdpa_flow_idx_pool_set_id(ucast->flow_idx_pool_p, rdpa_flow_idx, rdpa_flow_id);


    /* Store the SIP/DIP */
    memcpy(&ucast->flow_disp_info_p[rdpa_flow_idx].l3.sip, &info->key.src_ip, sizeof(bdmf_ip_t));
    memcpy(&ucast->flow_disp_info_p[rdpa_flow_idx].l3.dip, &info->key.dst_ip, sizeof(bdmf_ip_t));

    ucast->flow_disp_info_p[rdpa_flow_idx].l3.src_port = info->key.src_port;
    ucast->flow_disp_info_p[rdpa_flow_idx].l3.dst_port = info->key.dst_port;

#if defined(CONFIG_RUNNER_FPI)
    if (info->result.ethmac_validate)
    {
        memcpy(&ucast->flow_disp_info_p[rdpa_flow_idx].l3.sa,
               &info->result.src_mac_valid, sizeof(bdmf_mac_t));
        memcpy(&ucast->flow_disp_info_p[rdpa_flow_idx].l3.da,
               &info->result.dst_mac_valid, sizeof(bdmf_mac_t));
    }
#endif

    bdmf_fastlock_lock(&ucast_lock);
    ucast->num_flows++;
    bdmf_fastlock_unlock(&ucast_lock);

    /* Make sure to return the allocated rdpa_flow_idx */
    if (rdpa_flow_idx_main == RDPA_FLOW_IDX_INVALID)
    {
        /* update only main flow idx */
        *rdpa_flow_idx_main_p = rdpa_flow_idx;
    }

#if defined(CONFIG_BCM_RDPA_CNTXT_EXT_SUPPORT)
    /* Initialize current flow next pointer to INVALID */
    ucast->cntx_ext_flow_idx_p[rdpa_flow_idx] = RDPA_FLOW_IDX_INVALID;

    if (rdpa_flow_idx_main != RDPA_FLOW_IDX_INVALID)
    {
        /* To simplify - assuming only 1 extrension posible, update main flow link to extension*/
        ucast->cntx_ext_flow_idx_p[rdpa_flow_idx_main] = rdpa_flow_idx;
    }
#endif

    return BDMF_ERR_OK;
}

static void remove_all_flows(struct bdmf_object *mo)
{
    int rc;
    rdd_fc_context_t rdd_ip_flow = {};
    ucast_drv_priv_t *ucast = (ucast_drv_priv_t *)bdmf_obj_data(ucast_object);
    uint32_t rdpa_flow_idx;
    uint32_t rdpa_flow_id;
    uint32_t rdd_flow_id;
    uint32_t max_rdpa_flow_idx = rdpa_flow_idx_pool_get_pool_size(ucast->flow_idx_pool_p);

    for (rdpa_flow_idx = 0; rdpa_flow_idx < max_rdpa_flow_idx && rdpa_flow_idx_pool_num_idx_in_use(ucast->flow_idx_pool_p); rdpa_flow_idx++)
    {
        if (rdpa_flow_get_ids(ucast->flow_idx_pool_p, rdpa_flow_idx, &rdpa_flow_id, &rdd_flow_id, RDPA_FLOW_TUPLE_L3))
        {
            continue;
        }
        rc = rdd_context_entry_get(rdd_flow_id, &rdd_ip_flow);
        if (rc)
        {
            continue;
        }

        if (!rdd_ip_flow.fc_ucast_flow_context_entry.valid)
            continue;

        bdmf_trace("Removing Unicast Flow Index %u\n", rdpa_flow_idx);

        rc = rdpa_ucast_flow_delete(mo, rdpa_flow_idx);
        if (rc)
        {
            bdmf_trace("Unicast flow deletion failed, error=%d\n", rc);
        }
    }
}
/** find ucast object */
static int ucast_get(struct bdmf_type *drv, struct bdmf_object *owner, const char *discr, struct bdmf_object **pmo)
{
    if (!ucast_object)
        return BDMF_ERR_NOENT;
    *pmo = ucast_object;
    return 0;
}

/*
 * ucast attribute access
 */

/* "flow" attribute "read" callback */
static int ucast_attr_flow_read(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, void *val,
    uint32_t size)
{
    rdpa_ip_flow_info_t *info = (rdpa_ip_flow_info_t *)val;
    ucast_drv_priv_t *ucast = (ucast_drv_priv_t *)bdmf_obj_data(ucast_object);
    uint32_t rdpa_flow_idx = index;
    uint32_t rdpa_flow_id;
    uint32_t rdd_flow_id;
    int rc;
    if (rdpa_flow_get_ids(ucast->flow_idx_pool_p, rdpa_flow_idx, &rdpa_flow_id, &rdd_flow_id, RDPA_FLOW_TUPLE_L3))
    {
        return BDMF_ERR_NOENT;
    }

    /* read the ip flow data from the RDD */
    rc = _ucast_read_rdd_ip_flow(rdd_flow_id, info);

    /* Copy the SIP/DIP */
    memcpy(&info->key.src_ip, &ucast->flow_disp_info_p[rdpa_flow_idx].l3.sip, sizeof(bdmf_ip_t));
    memcpy(&info->key.dst_ip, &ucast->flow_disp_info_p[rdpa_flow_idx].l3.dip, sizeof(bdmf_ip_t));

    info->key.src_port = ucast->flow_disp_info_p[rdpa_flow_idx].l3.src_port;
    info->key.dst_port = ucast->flow_disp_info_p[rdpa_flow_idx].l3.dst_port;

#if defined(CONFIG_RUNNER_FPI)
    if (info->result.ethmac_validate)
    {
        memcpy(&info->result.src_mac_valid,
               &ucast->flow_disp_info_p[rdpa_flow_idx].l3.sa, sizeof(bdmf_mac_t));
        memcpy(&info->result.dst_mac_valid,
               &ucast->flow_disp_info_p[rdpa_flow_idx].l3.da, sizeof(bdmf_mac_t));
    }
#endif

    info->hw_flow_id = rdd_flow_id;

    return rc;
}

/* "flow" attribute write callback */
static int ucast_attr_flow_write(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, const void *val,
    uint32_t size)
{
    rdpa_ip_flow_info_t *info = (rdpa_ip_flow_info_t *)val;
    rdd_fc_context_t rdd_ip_flow_context = {};
    int rc;
    ucast_drv_priv_t *ucast = (ucast_drv_priv_t *)bdmf_obj_data(ucast_object);
    uint32_t rdpa_flow_idx = index;
    uint32_t rdpa_flow_id;
    uint32_t rdd_flow_id;

#if defined(CONFIG_BCM_RDPA_CNTXT_EXT_SUPPORT)
    if (info->key.is_ctx_ext)
        return BDMF_ERR_OK;
#endif

    if (rdpa_flow_get_ids(ucast->flow_idx_pool_p, rdpa_flow_idx, &rdpa_flow_id, &rdd_flow_id, RDPA_FLOW_TUPLE_L3))
        return BDMF_ERR_NOENT;

    /* read the ip flow context from the RDD */
    rc = rdd_context_entry_get(rdd_flow_id, &rdd_ip_flow_context);
    if (rc)
        return BDMF_ERR_NOENT;

#if defined(CONFIG_RNR_UNKNOWN_UCAST_FLOODING)
    if (info->result.is_group_master)
        rc =  _ucast_prepare_l3_flooding_master(info, &rdd_ip_flow_context);
    else
#endif
    {
        /* update the flow context to configure in RDD */
        rc = _ucast_update_rdd_ip_flow_context_params(info, &rdd_ip_flow_context);
    }
    if (rc)
        return rc;

    return rdd_context_entry_modify(&rdd_ip_flow_context, rdd_flow_id);
}

int ucast_populate_context_cmd_list_params(rdd_fc_context_t *rdd_context_entry_p,
                                           rdpa_ip_flow_result_t *const result_p,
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
#endif
    p->spdsvc = result_p->spdsvc;
    /* for tunnel header flow, no need cmd_list*/
    p->tunnel_header = result_p->is_tunnel;

    return BDMF_ERR_OK;
}

/* "flow" attribute add callback */
int ucast_attr_flow_add(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index *index, const void *val,
    uint32_t size)
{
    ucast_drv_priv_t *ucast = (ucast_drv_priv_t *)bdmf_obj_data(ucast_object);
    rdpa_ip_flow_info_t *info = (rdpa_ip_flow_info_t *)val;
    rdd_ip_flow_t rdd_ip_flow = {};
    int rc;
    uint32_t rdpa_flow_idx = RDPA_FLOW_IDX_INVALID; /* Initialize - passed to function */
    uint32_t rdd_flow_id;
    cmd_list_update_params_t cmd_list_params = {};
    int overflow = 0; /* Always start with zero i.e. no context overflow */
    int flow_cnt = 0;

    /* prepare ip flow result to configure in RDD;
       Note: Command list and related parameters are not copied */
    rc = _ucast_prepare_rdd_ip_flow_params(info, &rdd_ip_flow);
    if (rc)
        return rc;

    /* Build cmd_list_params structure - for ease of sharing across ucast/l2_ucast/mcast */
    ucast_populate_context_cmd_list_params(&rdd_ip_flow.context_entry, &info->result, &cmd_list_params);

    do
    {
        flow_cnt++;

        /* Mark the overflow bit in the lookup key */
        rdd_ip_flow.lookup_entry.is_ctx_ext = overflow;

        /* Copy over the command list and related parameters except len_64 and q_bytes_cnt */
        rc = rdpa_cmd_list_update_context(&cmd_list_params, &overflow);
        if (rc)
        {
            rc = BDMF_ERR_OVERFLOW;
            goto flow_clean_up_pre_rdd;
        }

        /* TODO: Can't find a way to hide below two statements into some function cleanly */
        /* use "natc_control" field to pass context size */
#if CHIP_VER >= RDP_GEN_60
        rdd_ip_flow.context_entry.fc_ucast_flow_context_dynamic_data_entry.natc_control = cmd_list_params.rdd_cmd_list_len_32;
        rdd_ip_flow.context_entry.fc_ucast_flow_context_entry.q_bytes_cnt = cmd_list_params.rdd_q_bytes_cnt;
#else
        rdd_ip_flow.context_entry.fc_ucast_flow_context_entry.command_list_length_32 = cmd_list_params.rdd_cmd_list_len_32;
#endif

        if (overflow)
        {
            /* Mark the overflow bit in the context of first flow */
            rdd_ip_flow.context_entry.fc_ucast_flow_context_entry.overflow = overflow;
        }
#if CHIP_VER >= RDP_GEN_60
        if (rdd_ip_flow.l2_lookup_entry.is_ctx_ext)
        {
            /* prevent count on both flows */
            rdd_ip_flow.context_entry.fc_ucast_flow_context_entry.pathstat_idx = 0;
        }
#endif
        rc = rdd_connection_entry_add(&rdd_ip_flow, info->key.dir);
        if (rc != BDMF_ERR_OK)
            goto flow_clean_up_pre_rdd;

        rdd_flow_id = rdd_ip_flow.entry_index;

        /* Note: passing rdpa_flow_idx as input by value and by references as well */
        rc = _ucast_post_rdd_flow_add_updates(ucast, &rdd_ip_flow, info, &rdpa_flow_idx, rdpa_flow_idx);
        /* Above function should never fail unless there are no more RDPA flow indexes available */
        if (rc)
            goto flow_clean_up_post_rdd;

        *index = rdpa_flow_idx;
        /* For next iteration */
        /* Note: rdpa_flow_idx with valid value will be used in the second iteration */
    } while (overflow);

    return rc;

flow_clean_up_post_rdd:
    /* Delete the flow currently added */
    rdd_connection_entry_delete(rdd_flow_id);
flow_clean_up_pre_rdd:
    if (flow_cnt > 1) /* Failure during second flow creation */
    {
        /* Clean up the first flow
         * index holds the rdpa_flow_id of first flow */
        rdpa_ucast_flow_delete(mo, *index);
    }
    /* Assign invalid idx_id, important for hash collision case */
    *index = RDPA_FLOW_IDX_INVALID;
    return rc;
}

/* "flow" attribute delete callback */
static int ucast_attr_flow_delete(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index)
{
    ucast_drv_priv_t *ucast = (ucast_drv_priv_t *)bdmf_obj_data(ucast_object);
    int rc;
    uint32_t rdpa_flow_idx = index;
    uint32_t rdpa_flow_id;
    uint32_t rdd_flow_id;

    if (rdpa_flow_get_ids(ucast->flow_idx_pool_p, rdpa_flow_idx, &rdpa_flow_id, &rdd_flow_id, RDPA_FLOW_TUPLE_L3))
    {
        return BDMF_ERR_NOENT;
    }

    rc = rdd_connection_entry_delete(rdd_flow_id);
    if (rc)
        BDMF_TRACE_RET(rc, "Unicast flow deletion failed: index=%u, error=%d\n", rdd_flow_id, rc);

    bdmf_fastlock_lock(&ucast_lock);
    ucast->num_flows--;
    bdmf_fastlock_unlock(&ucast_lock);

    if (rdpa_flow_idx_pool_return_index(ucast->flow_idx_pool_p, rdpa_flow_idx))
    {
        BDMF_TRACE_ERR("Unicast flow deletion : Failed to return index=%u rdd_flow_id=%u\n", rdpa_flow_idx, rdd_flow_id);
    }

    memset(&ucast->flow_disp_info_p[rdpa_flow_idx], 0, sizeof(flow_display_info_t));

#if defined(CONFIG_BCM_RDPA_CNTXT_EXT_SUPPORT)
    /* delete the extention flow */
    if (ucast->cntx_ext_flow_idx_p[rdpa_flow_idx] != RDPA_FLOW_IDX_INVALID)
    {
        /* Note this is a recursive call and cntx_flow_idx_p is updated after this call */
        rdpa_ucast_flow_delete(mo, ucast->cntx_ext_flow_idx_p[rdpa_flow_idx]);
    }
    ucast->cntx_ext_flow_idx_p[rdpa_flow_idx] = RDPA_FLOW_IDX_INVALID;
#endif

    return rc;
}

/* "flow" attribute find callback.
 * Updates *index, can update *val as well
 */
static int ucast_attr_flow_find(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index *index,
    void *val, uint32_t size)
{
    rdpa_ip_flow_info_t *info = (rdpa_ip_flow_info_t *)val;
    rdd_ip_flow_t  rdd_ip_flow = {};
    int rc = 1;
    uint32_t rdd_flow_id;
    uint32_t rdpa_flow_idx;
    uint32_t rdpa_flow_id;
    ucast_drv_priv_t *ucast = (ucast_drv_priv_t *)bdmf_obj_data(ucast_object);

    _ucast_prepare_rdd_ip_flow_key_params(&rdd_ip_flow.lookup_entry, &info->key);

    rc = rdd_connection_entry_search(&rdd_ip_flow, info->key.dir, index);
    if (rc != BDMF_ERR_ALREADY)
        return BDMF_ERR_NOENT;

    rdd_flow_id = *index;

    rdpa_flow_id = rdpa_build_flow_id(rdd_flow_id, RDPA_FLOW_TUPLE_L3);

    rc = rdpa_flow_idx_pool_reverse_get_index(ucast->flow_idx_pool_p, &rdpa_flow_idx, rdpa_flow_id);

    if (rc)
    {
        BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "Could not find rdpa_index for rdd_flow_id=%d, error=%d\n", rdd_flow_id, rc);
        return BDMF_ERR_NOENT;
    }
    *index = rdpa_flow_idx;
    return 0;
}

/* "flow_stat" attribute "read" callback */
static int ucast_attr_flow_stat_read(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, void *val,
    uint32_t size)
{
    rdpa_stat_t *stat = (rdpa_stat_t *)val;
    rdd_fc_context_t rdd_ip_flow = {};
    int rc;
    ucast_drv_priv_t *ucast = (ucast_drv_priv_t *)bdmf_obj_data(ucast_object);
    uint32_t rdpa_flow_idx = index;
    uint32_t rdpa_flow_id;
    uint32_t rdd_flow_id;
    if (rdpa_flow_get_ids(ucast->flow_idx_pool_p, rdpa_flow_idx, &rdpa_flow_id, &rdd_flow_id, RDPA_FLOW_TUPLE_L3))
    {
        return BDMF_ERR_NOENT;
    }

    /* read the ip flow stats from the RDD */
    rc = rdd_context_entry_flwstat_get(rdd_flow_id, &rdd_ip_flow);

    if (rc)
    {
        return BDMF_ERR_NOENT;
    }

    rc = rdd_flow_counters_get(rdd_flow_id, &stat->packets, &stat->bytes);

    return rc;
}

static int ucast_attr_flow_get_next(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index *index)
{
    ucast_drv_priv_t *ucast = (ucast_drv_priv_t *)bdmf_obj_data(ucast_object);

    return rdpa_flow_get_next(ucast->flow_idx_pool_p, index, RDPA_FLOW_TUPLE_L3);
}
static int ucast_attr_flow_stat_get_next(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index *index)
{
    return ucast_attr_flow_get_next(mo, ad, index);
}

/* "ipv6_table" attribute read callback */
#if defined(CONFIG_RNR_IP_ADDR_TABLE)
static int ucast_attr_ip_addresses_table_read(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, void *val,
    uint32_t size)
{
    FC_FLOW_IP_ADDRESSES_ENTRY_STRUCT rdd_ip_addr_entry;
    rdpa_ip_addresses_table_t *rdpa_ip_addr_entry = (rdpa_ip_addresses_table_t *)val;
    int rc;

    /* read the ipv6 table entry from the RDD */
    memset(&rdd_ip_addr_entry, 0, sizeof(FC_FLOW_IP_ADDRESSES_ENTRY_STRUCT));

    rc = rdd_fc_flow_ip_addresses_get(index, &rdd_ip_addr_entry, &rdpa_ip_addr_entry->sram_address);
    if (rc)
    {
        return BDMF_ERR_NOENT;
    }

    if (rdd_ip_addr_entry.is_ipv6_address)
    {
        rdpa_ip_addr_entry->src_addr.family = bdmf_ip_family_ipv6;
        rdpa_ip_addr_entry->dst_addr.family = bdmf_ip_family_ipv6;

        memcpy(rdpa_ip_addr_entry->src_addr.addr.ipv6.data,
               &rdd_ip_addr_entry.sa_da_addresses[0],
               sizeof(bdmf_ipv6_t));

        memcpy(rdpa_ip_addr_entry->dst_addr.addr.ipv6.data,
               &rdd_ip_addr_entry.sa_da_addresses[sizeof(bdmf_ipv6_t)],
               sizeof(bdmf_ipv6_t));
    }
    else
    {
        bdmf_ipv4 *ipv4_p;

        rdpa_ip_addr_entry->src_addr.family = bdmf_ip_family_ipv4;
        rdpa_ip_addr_entry->dst_addr.family = bdmf_ip_family_ipv4;

        ipv4_p = (bdmf_ipv4 *)&rdd_ip_addr_entry.sa_da_addresses[0];
        rdpa_ip_addr_entry->src_addr.addr.ipv4 = ntohl(*ipv4_p);

        ipv4_p = (bdmf_ipv4 *)&rdd_ip_addr_entry.sa_da_addresses[sizeof(bdmf_ipv4)];
        rdpa_ip_addr_entry->dst_addr.addr.ipv4 = ntohl(*ipv4_p);
    }

    rdpa_ip_addr_entry->reference_count = rdd_ip_addr_entry.reference_count;

    return 0;
}

/* "ipv6_table" attribute add callback */
static int ucast_attr_ip_addresses_table_add(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index *index, const void *val,
                                             uint32_t size)
{
    FC_FLOW_IP_ADDRESSES_ENTRY_STRUCT rdd_ip_addr_entry;
    rdpa_ip_addresses_table_t *rdpa_ip_addr_entry = (rdpa_ip_addresses_table_t *)val;
    int rc;

    /* prepare the IPv6 table entry */

    if (rdpa_ip_addr_entry->src_addr.family == bdmf_ip_family_ipv6)
    {
        rdd_ip_addr_entry.is_ipv6_address = 1;

        memcpy(&rdd_ip_addr_entry.sa_da_addresses[0],
               rdpa_ip_addr_entry->src_addr.addr.ipv6.data,
               sizeof(bdmf_ipv6_t));

        memcpy(&rdd_ip_addr_entry.sa_da_addresses[sizeof(bdmf_ipv6_t)],
               rdpa_ip_addr_entry->dst_addr.addr.ipv6.data,
               sizeof(bdmf_ipv6_t));
    }
    else
    {
        bdmf_ipv4 *ipv4_p;

        rdd_ip_addr_entry.is_ipv6_address = 0;

        memset(rdd_ip_addr_entry.sa_da_addresses, 0, RDD_FC_FLOW_IP_ADDRESSES_ENTRY_SA_DA_ADDRESSES_NUMBER);

        ipv4_p = (bdmf_ipv4 *)&rdd_ip_addr_entry.sa_da_addresses[0];
        *ipv4_p = rdpa_ip_addr_entry->src_addr.addr.ipv4;

        ipv4_p = (bdmf_ipv4 *)&rdd_ip_addr_entry.sa_da_addresses[sizeof(bdmf_ipv4)];
        *ipv4_p = rdpa_ip_addr_entry->dst_addr.addr.ipv4;
    }

    rdd_ip_addr_entry.reference_count = 0;

    /* create the IPv6 table entry in the RDD */

    rc = rdd_fc_flow_ip_addresses_add(&rdd_ip_addr_entry, index, &rdpa_ip_addr_entry->sram_address);
    if (rc)
    {
        return BDMF_ERR_NORES;
    }

    return 0;
}

/* "ipv6_table" attribute delete callback */
static int ucast_attr_ip_addresses_table_delete(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index)
{
    int rc;

    /* delete the IPv6 table entry in the RDD */

    rc = rdd_fc_flow_ip_addresses_delete_by_index(index);
    if (rc)
    {
        BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "Could not Delete IPv6 SA/DA Table entry, error=%d\n", rc);

        return BDMF_ERR_NOENT;
    }

    return 0;
}
#else
/* keep empty apis stubs to prevent compilation failures between projects */
static int ucast_attr_ip_addresses_table_read(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, void *val,
    uint32_t size)
{
    return BDMF_ERR_NOENT;
}

/* "ipv6_table" attribute add callback */
static int ucast_attr_ip_addresses_table_add(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index *index, const void *val,
                                             uint32_t size)
{
    return 0;
}

/* "ipv6_table" attribute delete callback */
static int ucast_attr_ip_addresses_table_delete(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index)
{
    return 0;
}
#endif

int ucast_attr_wl_metadata_val_to_s(struct bdmf_object *mo, struct bdmf_attr *ad, const void *val, char *sbuf,
                                    uint32_t size)
{
    return rdpa_wl_metadata_val_to_s(*(uint32_t *)val, sbuf, size, 0);
}

/*  ip_flow_key aggregate type */
struct bdmf_aggr_type ip_flow_key_type = {
    .name = "ip_flow_key", .struct_name = "rdpa_ip_flow_key_t",
    .help = "IP Flow Key",
    .size = sizeof(rdpa_ip_flow_key_t),
    .fields = (struct bdmf_attr[])
    {
        {.name = "src_ip", .help = "Source IPv4/IPv6 address", .size = sizeof(bdmf_ip_t),
            .type = bdmf_attr_ip_addr, .offset = offsetof(rdpa_ip_flow_key_t, src_ip)
        },
        {.name = "dst_ip", .help = "Destination IPv4/IPv6 address", .size = sizeof(bdmf_ip_t),
            .type = bdmf_attr_ip_addr, .offset = offsetof(rdpa_ip_flow_key_t, dst_ip)
        },
        {.name = "prot", .help = "IP protocol",
            .type = bdmf_attr_number, .size = sizeof(uint8_t), .offset = offsetof(rdpa_ip_flow_key_t, prot),
            .flags = BDMF_ATTR_UNSIGNED
        },
        {.name = "src_port", .help = "Source port", .size = sizeof(uint16_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ip_flow_key_t, src_port),
            .flags = BDMF_ATTR_UNSIGNED
        },
        {.name = "dst_port", .help = "Destination port", .size = sizeof(uint16_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ip_flow_key_t, dst_port),
            .flags = BDMF_ATTR_UNSIGNED
        },
        {.name = "dir", .help = "Traffic direction",
            .type = bdmf_attr_enum, .ts.enum_table = &rdpa_traffic_dir_enum_table,
            .size = sizeof(rdpa_traffic_dir), .offset = offsetof(rdpa_ip_flow_key_t, dir)
        },
        { .name = "tcp_pure_ack", .help = "TCP pure ACK flow", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ip_flow_key_t, tcp_pure_ack),
            .flags = BDMF_ATTR_UNSIGNED
        },
#if CHIP_VER >= RDP_GEN_60
        {.name = "vtag_num", .help = "Number of VLAN Tags", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ip_flow_key_t, vtag_num),
            .flags = BDMF_ATTR_UNSIGNED
        },
        {.name = "tos", .help = "ToS", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ip_flow_key_t, tos),
            .flags = BDMF_ATTR_UNSIGNED | BDMF_ATTR_HEX_FORMAT
        },
#endif
        {.name = "pbit", .help = "VLAN pbit", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ip_flow_key_t, pbit),
            .flags = BDMF_ATTR_UNSIGNED
        },
#if defined(CONFIG_BCM_RDPA_CNTXT_EXT_SUPPORT)
        {.name = "ctx_ext", .help = "Context Extended to another flow", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ip_flow_key_t, is_ctx_ext),
            .flags = BDMF_ATTR_UNSIGNED
        },
#endif
        { .name = "client_idx", .help = "client index for flooding", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ip_flow_key_t, client_idx),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "port_ingress_obj", .help = "Port object handle", .size = sizeof(bdmf_object_handle), .ts.ref_type_name = "port",
          .type = bdmf_attr_object, .flags = BDMF_ATTR_NO_REF_USE, .offset = offsetof(rdpa_ip_flow_key_t, port_ingress_obj),
        },

        BDMF_ATTR_LAST
    },
};
DECLARE_BDMF_AGGREGATE_TYPE(ip_flow_key_type);

int ucast_flow_result_is_field_visible(struct bdmf_object *mo, struct bdmf_attr *ad, const void *val,
                                              struct bdmf_aggr_type *aggr, struct bdmf_attr *field)
{
    rdpa_ip_flow_result_t *result_p = (rdpa_ip_flow_result_t *)val;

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

static int ucast_flow_key_is_field_visible(struct bdmf_object *mo, struct bdmf_attr *ad, const void *val,
    struct bdmf_aggr_type *aggr, struct bdmf_attr *field)
{
#if defined(CONFIG_RNR_UNKNOWN_UCAST_FLOODING)
    rdpa_ip_flow_key_t *key_p = (rdpa_ip_flow_key_t *)val;

    if (!strcmp(field->name, "prot") && (key_p->prot >= FLOOD_CLIENT_IDX_BIAS_L3) &&
        (key_p->prot <= (FLOOD_CLIENT_IDX_BIAS_L3 + MAX_L2_CLIENTS_NUM)))
        return 0;
    if (!strcmp(field->name, "client_idx") && (key_p->client_idx >= MAX_L2_CLIENTS_NUM))
        return 0;
#endif

#ifdef PBIT_KEY_MODE
    /* mask pbit from output if it isn't part of the key */
    if (!strcmp(field->name, "pbit") && !rdd_natc_pbit_key_mode_get())
        return 0;
#endif

    return 1;
}

/*  ip_flow_result aggregate type */
struct bdmf_aggr_type ip_flow_result_type =
{
    .name = "ip_flow_result", .struct_name = "rdpa_ip_flow_result_t",
    .help = "IP Flow Result",
    .size = sizeof(rdpa_ip_flow_result_t),
    .fields = (struct bdmf_attr[])
    {
        { .name = "port_egress_obj", .help = "Port object handle", .size = sizeof(bdmf_object_handle), .ts.ref_type_name = "port",
          .type = bdmf_attr_object, .flags = BDMF_ATTR_NO_REF_USE, .offset = offsetof(rdpa_ip_flow_result_t, port_egress_obj),
        },
        { .name = "queue_id", .help = "Egress Queue ID", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ip_flow_result_t, queue_id)
        },
        { .name = "service_queue_id", .help = "Service Queue ID", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ip_flow_result_t, service_q_id),
        },
        { .name = "is_service_queue", .help = "1: service queue flow; 0: bypass service queues", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ip_flow_result_t, is_service_queue),
            .flags = BDMF_ATTR_UNSIGNED,
        },
        { .name = "wan_flow", .help = "DSL ATM/PTM US channel", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ip_flow_result_t, wan_flow),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "wan_flow_mode", .help = "xDSL PTM bonded or single", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ip_flow_result_t, wan_flow_mode),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "is_routed", .help = "1: Routed Flow; 0: Bridged Flow", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ip_flow_result_t, is_routed),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "is_l2_accel", .help = "1: L2 Accelerated Flow; 0: L3 Accelerated Flow", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ip_flow_result_t, is_l2_accel),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "is_tcpspdtest", .help = "1: TCPSPD_test Flow; 0: Not TCPSPD_test Flow", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ip_flow_result_t, is_tcpspdtest),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "spdtest_stream_id", .help = "TCPSPD_test stream ID", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ip_flow_result_t, spdtest_stream_id),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "tcpspdtest_is_upload", .help = "1: TCPSPD_test UPLOAD; 0: DOWNLOAD", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ip_flow_result_t, tcpspdtest_is_upload),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "drop_eligibility", .help = "0: High Priority for WRED; 1: Low Priority", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ip_flow_result_t, drop_eligibility),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "is_ingqos_high_prio", .help = "1: High Priority for Ingress QOS; 0: Low Priority", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ip_flow_result_t, is_ingqos_high_prio),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "is_mapt_us", .help = "1: MAP-T Upstream Flow; 0: Not MAP-T Upstream Flow", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ip_flow_result_t, is_mapt_us),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "is_tunnel", .help = "Is tunnel flow", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ip_flow_result_t, is_tunnel),
            .flags = BDMF_ATTR_UNSIGNED
        },
#if defined(POLICER_SUPPORT)
        { .name = "policer", .help = "Policer object handle", .size = sizeof(bdmf_object_handle), .ts.ref_type_name = "policer",
          .type = bdmf_attr_object, .offset = offsetof(rdpa_ip_flow_result_t, policer_obj),
        },
#endif
        { .name = "drop", .help = "1: Drop packets; 0: Forward packets", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ip_flow_result_t, drop),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "ip_addresses_table_index", .help = "IP Addresses Table index assigned to flow", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ip_flow_result_t, ip_addresses_table_index),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "rx_max_pkt_len", .help = "Max RX packet size according to Egress MTU", .size = sizeof(uint16_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ip_flow_result_t, max_pkt_len),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "tos", .help = "Rx ToS", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ip_flow_result_t, tos),
            .flags = BDMF_ATTR_UNSIGNED | BDMF_ATTR_HEX_FORMAT
        },
        { .name = "wl_metadata", .help = "WLAN metadata ", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ip_flow_result_t, wl_metadata),
            .flags = BDMF_ATTR_UNSIGNED | BDMF_ATTR_HIDDEN,
            .val_to_s = ucast_attr_wl_metadata_val_to_s
        },
        { .name = "tc", .help = "CPU_rx tc", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ip_flow_result_t, cpu_reason),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "pathstat_idx", .help = "Path based Stat table index", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ip_flow_result_t, pathstat_idx),
            .flags = BDMF_ATTR_UNSIGNED
        },
#if defined(SCORE_SUPPORT)
        { .name = "score_stream_incarn", .help = "SCORE stream incarnation", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ip_flow_result_t, score_stream_incarn),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "score_stream_dir", .help = "SCORE stream direction", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ip_flow_result_t, score_stream_dir),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "score_stream_id", .help = "SCORE stream index", .size = sizeof(uint16_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ip_flow_result_t, score_stream_id),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "score_dcp_bitmask", .help = "SCORE Data Collection profiles bitmask", .size = sizeof(uint16_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ip_flow_result_t, score_dcp_bitmask),
            .flags = BDMF_ATTR_UNSIGNED
        },
#endif
        { .name = "spdsvc", .help = "Is speed service", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ip_flow_result_t, spdsvc),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "cntxt_ext", .help = "Context Extension", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ip_flow_result_t, cntxt_ext),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "cmd_list_data_length", .help = "Command List Data Length", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ip_flow_result_t, cmd_list_data_length),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "tx_adjust", .help = "Tx adjust", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ip_flow_result_t, tx_adjust),
            .min_val = RDPA_CMD_LIST_TX_ADJUST_MIN, .max_val = RDPA_CMD_LIST_TX_ADJUST_MAX,
            .flags = 0
        },
        { .name = "cmd_list_length", .help = "Command List Length", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ip_flow_result_t, cmd_list_length),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "cmd_list", .help = "Command List", .size = RDPA_CMD_LIST_UCAST_LIST_SIZE,
            .type = bdmf_attr_buffer, .offset = offsetof(rdpa_ip_flow_result_t, cmd_list)
        },
        { .name = "is_group_master", .help = "Is Multicast/Flooding Master Flow", .size = sizeof(int),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ip_flow_result_t, is_group_master),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "clients_vector", .help = "Clients Vector", .size = (RDPA_MASTER_MC_FLOW_CACHE_CONTEXT_ENTRY_CLIENT_IDX_VECTOR_NUMBER * 4),
            .type = bdmf_attr_buffer, .offset = offsetof(rdpa_ip_flow_result_t, clients_vector),
            .val_to_s = rdpa_clients_vector_val_to_s
        },
        { .name = "fwd_and_trap", .help = "Fwd and Trap", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ip_flow_result_t, fwd_and_trap),
            .flags = 0
        },
        { .name = "tunnel_inner_pkt_offset", .help = "Inner packet offset", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ip_flow_result_t, tunnel_inner_pkt_offset),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "tunnel_key_offset", .help = "Key offset", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ip_flow_result_t, tunnel_key_offset),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "tunnel_key", .help = "First Key", .size = sizeof(uint32_t),
            .type = bdmf_attr_buffer, .offset = offsetof(rdpa_ip_flow_result_t, tunnel_key),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "tunnel_key_mask", .help = "Tunnel key mask", .size = sizeof(uint32_t),
            .type = bdmf_attr_buffer, .offset = offsetof(rdpa_ip_flow_result_t, tunnel_key_mask),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "tunnel_flowid", .help = "Tunnel flow ID", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ip_flow_result_t, tunnel_flowid),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "esp_o_udp", .help = "Is SPU ESP over UDP encapsulation flow", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ip_flow_result_t, esp_o_udp),
            .flags = BDMF_ATTR_UNSIGNED
        },
#if defined(CONFIG_RUNNER_SPU_OFFLOAD)
        { .name = "is_spu", .help = "Is SPU offloaded flow", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ip_flow_result_t, spu),
            .flags = BDMF_ATTR_UNSIGNED
        },
        /* only the session id is stored in the flow */
        { .name = "crypto_session_id", .help = "crypto session id", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ip_flow_result_t, crypto_session_id),
            .flags = BDMF_ATTR_UNSIGNED
        },
#endif
#if defined(CONFIG_RUNNER_GDX_SUPPORT) /* TX */
        { .name = "is_gdx_tx", .help = "Is GDX TX flow", .size = sizeof(uint8_t),
            .type = bdmf_attr_boolean, .offset = offsetof(rdpa_ip_flow_result_t, is_gdx_tx),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "gdx_prio", .help = "GDX priority", .size = sizeof(uint8_t),
            .type = bdmf_attr_boolean, .offset = offsetof(rdpa_ip_flow_result_t, gdx_prio),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "gdx_ctx_data", .help = "GDX contex data", .size = sizeof(uint16_t),
            .type = bdmf_attr_number,
            .offset = offsetof(rdpa_ip_flow_result_t, gdx_ctx_data),
            .flags = BDMF_ATTR_UNSIGNED
        },
#endif
        { .name = "is_flood", .help = "flooding master/client flow", .size = sizeof(uint8_t),
            .type = bdmf_attr_boolean, .offset = offsetof(rdpa_ip_flow_result_t, is_flood),
        },
#if defined(CONFIG_RUNNER_FWD_FLOW_CSO)
        { .name = "is_hw_cso", .help = "Forwarded flow with HW CSO", .size = sizeof(uint8_t),
            .type = bdmf_attr_boolean, .offset = offsetof(rdpa_ip_flow_result_t, is_hw_cso),
            .flags = BDMF_ATTR_UNSIGNED
        },
#endif
#if defined(CONFIG_RUNNER_FPI)
        { .name = "vtag_check", .help = "Check the outer VLAN Tag", .size = sizeof(uint8_t),
            .type = bdmf_attr_boolean, .offset = offsetof(rdpa_ip_flow_result_t, vtag_check),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "vtag_value", .help = "Outer VLAN Tag value to compare", .size = sizeof(uint16_t),
            .type = bdmf_attr_number, .min_val = 0, .max_val = 4095,
            .offset = offsetof(rdpa_ip_flow_result_t, vtag_value),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "ethmac_validate", .help = "Validate ETH MAC Addresses",
            .size = sizeof(uint8_t), .type = bdmf_attr_boolean,
            .offset = offsetof(rdpa_ip_flow_result_t, ethmac_validate),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "src_mac_valid", .help = "SRC MAC address for validation",
            .size = sizeof(bdmf_mac_t), .type = bdmf_attr_ether_addr,
            .offset = offsetof(rdpa_ip_flow_result_t, src_mac_valid)
        },
        { .name = "dst_mac_valid", .help = "SRC MAC address for validation",
            .size = sizeof(bdmf_mac_t), .type = bdmf_attr_ether_addr,
            .offset = offsetof(rdpa_ip_flow_result_t, dst_mac_valid)
        },
        { .name = "ignore_df", .help = "ignore IPv4 DF bit",
            .size = sizeof(uint8_t), .type = bdmf_attr_boolean,
            .offset = offsetof(rdpa_ip_flow_result_t, ignore_df),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "is_ip_frag_eligible", .help = "Is eligible for IP Fragmentation",
            .size = sizeof(uint8_t), .type = bdmf_attr_boolean,
            .offset = offsetof(rdpa_ip_flow_result_t, is_ip_frag_eligible),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "ip_frag_max_ip_payload_size", .help = "IP fragmentation Maximum IP payload size",
            .size = sizeof(uint16_t), .type = bdmf_attr_number,
            .offset = offsetof(rdpa_ip_flow_result_t, ip_frag_max_ip_payload_size),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "ip_frag_fixed_hdr_size", .help = "IP fragmentation fixed common header size",
            .size = sizeof(uint16_t), .type = bdmf_attr_number,
            .offset = offsetof(rdpa_ip_flow_result_t, ip_frag_fixed_hdr_size),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "ip_frag_fragment_ip_hdr_offset", .help = "IP fragmentation IP header offset",
            .size = sizeof(uint16_t), .type = bdmf_attr_number,
            .offset = offsetof(rdpa_ip_flow_result_t, ip_frag_fragment_ip_hdr_offset),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "ip_frag_outer_ip_hdr_offset", .help = "Outer IPheader offset when fragmenting on inner header",
            .size = sizeof(uint8_t), .type = bdmf_attr_number,
            .offset = offsetof(rdpa_ip_flow_result_t, ip_frag_outer_ip_hdr_offset),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "ip_frag_llcsnap_length_offset", .help = "IP fragmentation length before LLCSNAP header",
            .size = sizeof(uint8_t), .type = bdmf_attr_number,
            .offset = offsetof(rdpa_ip_flow_result_t, ip_frag_llcsnap_length_offset),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "insert_ipv4_ipid", .help = "Insert IPv4->ID",
            .size = sizeof(uint8_t), .type = bdmf_attr_boolean,
            .offset = offsetof(rdpa_ip_flow_result_t, insert_ipv4_ipid),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "ipid_cntr_id", .help = "IPv4->ID or IPv6->frag_eh->ID counter ID",
            .size = sizeof(uint16_t), .type = bdmf_attr_number,
            .offset = offsetof(rdpa_ip_flow_result_t, ipid_cntr_id),
            .flags = BDMF_ATTR_UNSIGNED
        },
#endif
#if defined(CONFIG_MULTI_IMP_SF2_LAG_PORT_SUPPORT)
        { .name = "lag_port", .help = "lag_port", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ip_flow_result_t, lag_port),
            .flags = BDMF_ATTR_UNSIGNED
        },
#endif
#if defined(CONFIG_DYNAMIC_LB_LAG_SUPPORT)
        { .name = "is_lag", .help = "Is egress port part of LAG",
            .size = sizeof(uint8_t), .type = bdmf_attr_number,
            .offset = offsetof(rdpa_ip_flow_result_t, is_lag)
        },
        { .name = "lag_hash_idx", .help = "LAG hash index",
            .size = sizeof(uint8_t), .type = bdmf_attr_number,
            .offset = offsetof(rdpa_ip_flow_result_t, lag_hash_idx),
            .flags = BDMF_ATTR_UNSIGNED
        },
#endif
        BDMF_ATTR_LAST
    },
};
DECLARE_BDMF_AGGREGATE_TYPE(ip_flow_result_type);

/*  ip_flow_info aggregate type */
struct bdmf_aggr_type ip_flow_info_type = {
    .name = "ip_flow_info", .struct_name = "rdpa_ip_flow_info_t",
    .help = "Fast IP Connection Info (key+result)",
    .size = sizeof(rdpa_ip_flow_info_t),
    .fields = (struct bdmf_attr[]) {
        { .name = "hw_id", .help = "HW Flow ID",
            .type = bdmf_attr_number, .flags = BDMF_ATTR_READ | BDMF_ATTR_HEX_FORMAT | BDMF_ATTR_UNSIGNED,
            .size = sizeof(uint32_t), .offset = offsetof(rdpa_ip_flow_info_t, hw_flow_id)
        },
        { .name = "key", .help = "IP flow key", .type = bdmf_attr_aggregate,
            .ts.aggr_type_name = "ip_flow_key", .offset = offsetof(rdpa_ip_flow_info_t, key),
            .is_field_visible = ucast_flow_key_is_field_visible
        },
        { .name = "result", .help = "IP flow result", .type = bdmf_attr_aggregate,
            .ts.aggr_type_name = "ip_flow_result", .offset = offsetof(rdpa_ip_flow_info_t, result),
            .is_field_visible = ucast_flow_result_is_field_visible
        },
        BDMF_ATTR_LAST
    }
};
DECLARE_BDMF_AGGREGATE_TYPE(ip_flow_info_type);


/*  fc global cfg aggregate type */
struct bdmf_aggr_type fc_global_cfg_type = {
    .name = "fc_global_cfg_entry", .struct_name = "rdpa_fc_global_cfg_t",
    .help = "Flow global configuration entry",
    .size = sizeof(rdpa_fc_global_cfg_t),
    .fields = (struct bdmf_attr[]) {
        { .name = "fc_accel_mode", .help = "fc accel mode", .type = bdmf_attr_enum,
          .ts.enum_table = &rdpa_fc_accel_mode_enum_table, .size = sizeof(uint8_t),
          .offset = offsetof(rdpa_fc_global_cfg_t, fc_accel_mode)
        },
        { .name = "fc_tcp_ack_mflows", .help = "tcp ack priority flow", .type = bdmf_attr_number,
          .size = sizeof(uint8_t), .offset = offsetof(rdpa_fc_global_cfg_t, fc_tcp_ack_mflows)
        },
        /* ucast object is created on boot. This configuration applies to both L3 and L2.*/
        { .name = "fc_tos_mflows", .help = "tos mflows. common to ucast and l2_ucast", .type = bdmf_attr_number,
          .size = sizeof(uint8_t), .offset = offsetof(rdpa_fc_global_cfg_t, fc_tos_mflows)
        },
        { .name = "fc_pbit_key_mode", .help = "create ucast keys with VLAN's - enable only via scratchpad key PbitKeyMode", .type = bdmf_attr_number,
          .size = sizeof(uint8_t), .offset = offsetof(rdpa_fc_global_cfg_t, fc_pbit_key_mode)
        },
        BDMF_ATTR_LAST
    }
};
DECLARE_BDMF_AGGREGATE_TYPE(fc_global_cfg_type);

/*  table_ip_addresses aggregate type : Table of IP SA/DA Adresses */
struct bdmf_aggr_type ip_addresses_table_type = {
    .name = "ip_addresses_table", .struct_name = "rdpa_ip_addresses_table_t",
    .help = "IP SA/DA Address Table",
    .size = sizeof(rdpa_ip_addresses_table_t),
    .fields = (struct bdmf_attr[]) {
        { .name = "src_addr", .help = "IP Src Address", .size = sizeof(bdmf_ip_t),
          .type = bdmf_attr_ip_addr, .offset = offsetof(rdpa_ip_addresses_table_t, src_addr)
        },
        { .name = "dst_addr", .help = "IP Dst Address", .size = sizeof(bdmf_ip_t),
          .type = bdmf_attr_ip_addr, .offset = offsetof(rdpa_ip_addresses_table_t, dst_addr)
        },
        { .name = "reference_count", .help = "Entry Reference Counter", .size = sizeof(uint16_t),
          .type = bdmf_attr_number, .offset = offsetof(rdpa_ip_addresses_table_t, reference_count),
          .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "sram_address", .help = "Entry SRAM Address", .size = sizeof(uint16_t),
          .type = bdmf_attr_number, .offset = offsetof(rdpa_ip_addresses_table_t, sram_address),
          .flags = BDMF_ATTR_UNSIGNED | BDMF_ATTR_HEX_FORMAT
        },
        BDMF_ATTR_LAST
    }
};
DECLARE_BDMF_AGGREGATE_TYPE(ip_addresses_table_type);

/* ds_wan_udp_filter aggregate type : DS WAN UDP Filters */
struct bdmf_aggr_type ds_wan_udp_filter_type = {
    .name = "ds_wan_udp_filter_entry", .struct_name = "rdpa_ds_wan_udp_filter_t",
    .help = "DS WAN UDP Filter (Drop on hits, Pass on misses)",
    .size = sizeof(rdpa_ds_wan_udp_filter_t),
    .fields = (struct bdmf_attr[]) {
        { .name = "offset", .help = "UDP Offset (0 is the first byte of the UDP header)", .size = sizeof(uint32_t),
          .type = bdmf_attr_number, .offset = offsetof(rdpa_ds_wan_udp_filter_t, offset),
          .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "value", .help = "Matching Value (32-bit)", .size = sizeof(uint32_t),
          .type = bdmf_attr_number, .offset = offsetof(rdpa_ds_wan_udp_filter_t, value),
          .flags = BDMF_ATTR_UNSIGNED | BDMF_ATTR_HEX_FORMAT
        },
        { .name = "mask", .help = "Matching Mask (32-bit)", .size = sizeof(uint32_t),
          .type = bdmf_attr_number, .offset = offsetof(rdpa_ds_wan_udp_filter_t, mask),
          .flags = BDMF_ATTR_UNSIGNED | BDMF_ATTR_HEX_FORMAT
        },
        { .name = "hits", .help = "Number of packet hits", .size = sizeof(uint32_t),
          .type = bdmf_attr_number, .offset = offsetof(rdpa_ds_wan_udp_filter_t, hits),
          .flags = BDMF_ATTR_UNSIGNED
        },
        BDMF_ATTR_LAST
    }
};
DECLARE_BDMF_AGGREGATE_TYPE(ds_wan_udp_filter_type);

/* Object attribute descriptors */
static struct bdmf_attr ucast_attrs[] = {
    { .name = "nflows", .help = "number of configured 5-tuple based IP flows",
        .type = bdmf_attr_number, .flags = BDMF_ATTR_READ | BDMF_ATTR_CONFIG,
        .size = sizeof(uint32_t), .offset = offsetof(ucast_drv_priv_t, num_flows)
    },
    { .name = "flow_idx_pool_ptr", .help = "Flow ID Pool Virtual Address", .size = sizeof(void *),
        .type = bdmf_attr_pointer, .offset = offsetof(ucast_drv_priv_t, flow_idx_pool_p),
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE_INIT | BDMF_ATTR_CONFIG,
    },
    { .name = "flow_disp_pool_ptr", .help = "Flow Display Pool Virtual Address", .size = sizeof(void *),
        .type = bdmf_attr_pointer, .offset = offsetof(ucast_drv_priv_t, flow_disp_info_p),
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE_INIT | BDMF_ATTR_CONFIG,
    },
    { .name = "flow", .help = "5-tuple based IP flow entry",
        .type = bdmf_attr_aggregate, .ts.aggr_type_name = "ip_flow_info", .array_size = RDPA_L3_UCAST_MAX_FLOWS,
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG | BDMF_ATTR_NOLOCK | BDMF_ATTR_NO_RANGE_CHECK | BDMF_ATTR_NO_PRINT_ERR_NO_MORE,
        .read = ucast_attr_flow_read, .write = ucast_attr_flow_write,
        .add = ucast_attr_flow_add, .del = ucast_attr_flow_delete,
        .find = ucast_attr_flow_find, .get_next = ucast_attr_flow_get_next
    },
    { .name = "flow_stat", .help = "5-tuple based IP flow entry statistics",
        .type = bdmf_attr_aggregate, .ts.aggr_type_name = "rdpa_stat", .array_size = RDPA_L3_UCAST_MAX_FLOWS,
        .flags = BDMF_ATTR_READ | BDMF_ATTR_STAT | BDMF_ATTR_NOLOCK,
        .read = ucast_attr_flow_stat_read, .get_next = ucast_attr_flow_stat_get_next
    },
    { .name = "ip_addresses_table", .help = "IP Addresses Table Entry",
        .type = bdmf_attr_aggregate, .ts.aggr_type_name = "ip_addresses_table", .array_size = RDPA_UCAST_IP_ADDRESSES_TABLE_SIZE,
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE,
        .add = ucast_attr_ip_addresses_table_add, .del = ucast_attr_ip_addresses_table_delete,
        .read = ucast_attr_ip_addresses_table_read
    },
    { .name = "ds_wan_udp_filter", .help = "DS WAN UDP Filter (Drop on hits, Pass on misses)",
        .type = bdmf_attr_aggregate, .ts.aggr_type_name = "ds_wan_udp_filter_entry", .array_size = RDPA_UCAST_MAX_DS_WAN_UDP_FILTERS,
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .add = ucast_attr_ds_wan_udp_filter_add, .del = ucast_attr_ds_wan_udp_filter_delete,
        .read = ucast_attr_ds_wan_udp_filter_read
    },
    { .name = "fc_global_cfg", .help = "Flow Cache Global Configuration",
        .type = bdmf_attr_aggregate, .ts.aggr_type_name = "fc_global_cfg_entry",
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .read = ucast_fc_global_cfg_read, .write = ucast_fc_global_cfg_write
    },

    BDMF_ATTR_LAST
};

static int ucast_pre_init(struct bdmf_object *mo);
static int ucast_post_init(struct bdmf_object *mo);
static void ucast_destroy(struct bdmf_object *mo);
static int ucast_drv_init(struct bdmf_type *drv);
static void ucast_drv_exit(struct bdmf_type *drv);

struct bdmf_type ucast_drv = {
    .name = "ucast",
    .parent = "system",
    .description = "Unicast Flow Manager",
    .drv_init = ucast_drv_init,
    .drv_exit = ucast_drv_exit,
    .pre_init = ucast_pre_init,
    .post_init = ucast_post_init,
    .destroy = ucast_destroy,
    .get = ucast_get,
    .extra_size = sizeof(ucast_drv_priv_t),
    .aattr = ucast_attrs,
    .max_objs = 1,
};
DECLARE_BDMF_TYPE(rdpa_ucast, ucast_drv);

static int ucast_pre_init(struct bdmf_object *mo)
{
    ucast_drv_priv_t *ucast = (ucast_drv_priv_t *)bdmf_obj_data(mo);
    ucast->tos_mflows = 1;
    return 0;
}
/** This optional callback is called at object init time
 * after initial attributes are set.
 * Its work is:
 * - make sure that all necessary attributes are set and make sense
 * - allocate dynamic resources if any
 * - assign object name if not done in pre_init
 * - finalise object creation
 * If function returns error code !=0, object creation is aborted
 */
static int ucast_post_init(struct bdmf_object *mo)
{
    int err = 0;
    uint32_t rdd_headroom = (uint32_t)PACKET_HEADER_OFFSET;

    ucast_drv_priv_t *ucast = (ucast_drv_priv_t *)bdmf_obj_data(mo);
    /* save pointer to the ucast object */
    ucast_object = mo;

    /* set object name */
    snprintf(mo->name, sizeof(mo->name), "ucast");


    if (RDPA_CMD_LIST_HEADROOM != rdd_headroom)
    {
        BDMF_TRACE_ERR("HEADROOM mismatch: RDPA %u, RDD %u\n",
                       RDPA_CMD_LIST_HEADROOM, rdd_headroom);

        return BDMF_ERR_INTERNAL;
    }

    if ((ucast->flow_disp_info_p && !ucast->flow_idx_pool_p) ||
        (!ucast->flow_disp_info_p && ucast->flow_idx_pool_p))
    {
        BDMF_TRACE_ERR("Index pool (%px) and Display pool (%px)\n", ucast->flow_disp_info_p, ucast->flow_idx_pool_p);
        return BDMF_ERR_INTERNAL;
    }

    /* Make sure index pool is initialized */
    if (!ucast->flow_idx_pool_p)
    {
        /* initialize the flow_idx_pool */
        ucast->flow_idx_pool_p = (rdpa_flow_idx_pool_t *)bdmf_alloc(sizeof(rdpa_flow_idx_pool_t));
        if (!ucast->flow_idx_pool_p)
        {
            BDMF_TRACE_ERR("Memory allocation failure for rdpa_flow_idx_pool\n");
            return BDMF_ERR_NOMEM;
        }

        err = rdpa_flow_idx_pool_init(ucast->flow_idx_pool_p, RDPA_L3_UCAST_MAX_FLOWS, "l3-ucast");
        if (err)
        {
            goto clean_on_alloc_err;
        }
        /* initialize the Display_pool */
        ucast->flow_disp_info_p = (flow_display_info_t *)bdmf_alloc(sizeof(flow_display_info_t)*RDPA_L3_UCAST_MAX_FLOWS);
        if (!ucast->flow_disp_info_p)
        {
            BDMF_TRACE_ERR("Memory allocation failure for flow_disp_info_p\n");
            err = BDMF_ERR_NOMEM;
            goto pool_exit_on_err;
        }
        memset(ucast->flow_disp_info_p, 0, sizeof(flow_display_info_t)*RDPA_L3_UCAST_MAX_FLOWS);

        is_idx_pool_local = 1;
    }
    else
    {
        /* Index pool already created; Must make sure it is created with enough indexes */
        if (RDPA_L3_UCAST_MAX_FLOWS != rdpa_flow_idx_pool_get_pool_size(ucast->flow_idx_pool_p))
        {
            BDMF_TRACE_ERR("Index pool does not have enough indexes %u > %u\n",
                           RDPA_L3_UCAST_MAX_FLOWS, rdpa_flow_idx_pool_get_pool_size(ucast->flow_idx_pool_p));

            return BDMF_ERR_INTERNAL;
        }
        /* ASSUMPTION - Display pool is created with correct size */
        is_idx_pool_local = 0;
    }

#if defined(CONFIG_BCM_RDPA_CNTXT_EXT_SUPPORT)
    if (!ucast->cntx_ext_flow_idx_p)
    {
        int idx;

        /* initialize the cntx_ext_flow_idx mapping array */
        ucast->cntx_ext_flow_idx_p = (uint32_t *)bdmf_alloc(sizeof(*(ucast->cntx_ext_flow_idx_p))*RDPA_L3_UCAST_MAX_FLOWS);
        if (!ucast->cntx_ext_flow_idx_p)
        {
            BDMF_TRACE_ERR("Memory allocation failure for cntx_ext_flow_idx_p\n");
            err = BDMF_ERR_NOMEM;
            goto pool_exit_on_err;
        }

        for (idx = 0; idx < RDPA_L3_UCAST_MAX_FLOWS; idx++)
        {
            ucast->cntx_ext_flow_idx_p[idx] = RDPA_FLOW_IDX_INVALID;
        }
    }
#endif

    return 0;

pool_exit_on_err:
    rdpa_flow_idx_pool_exit(ucast->flow_idx_pool_p);

clean_on_alloc_err:
    if (ucast->flow_idx_pool_p)
        bdmf_free(ucast->flow_idx_pool_p);
    ucast->flow_idx_pool_p = NULL;
    if (ucast->flow_disp_info_p)
        bdmf_free(ucast->flow_disp_info_p);
    ucast->flow_disp_info_p = NULL;

    return err;
}

static void ucast_destroy(struct bdmf_object *mo)
{
    ucast_drv_priv_t *ucast = (ucast_drv_priv_t *)bdmf_obj_data(mo);
    remove_all_flows(mo);

    if (is_idx_pool_local)
    {
        if (ucast->flow_idx_pool_p)
        {
            rdpa_flow_idx_pool_exit(ucast->flow_idx_pool_p);
            bdmf_free(ucast->flow_idx_pool_p);
        }
        ucast->flow_idx_pool_p = NULL;
        if (ucast->flow_disp_info_p)
            bdmf_free(ucast->flow_disp_info_p);
        ucast->flow_disp_info_p = NULL;
    }

#if defined(CONFIG_BCM_RDPA_CNTXT_EXT_SUPPORT)
    if (ucast->cntx_ext_flow_idx_p)
        bdmf_free(ucast->cntx_ext_flow_idx_p);
    ucast->cntx_ext_flow_idx_p = NULL;
#endif
    ucast_object = NULL;
}

/* Init/exit module. Cater for GPL layer */
static int ucast_drv_init(struct bdmf_type *drv)
{
    uint32_t rdd_ucast_list_offset = offsetof(FC_UCAST_FLOW_CONTEXT_ENTRY_STRUCT,
                                              command_list);
    uint32_t rdd_packet_buffer_offset = offsetof(PACKET_BUFFER_STRUCT, packet_header);
    uint32_t rdd_packet_header_offset = (uint32_t)PACKET_HEADER_OFFSET;

    if (RDPA_CMD_LIST_UCAST_LIST_OFFSET != rdd_ucast_list_offset)
    {
        BDMF_TRACE_ERR("UCAST_LIST_OFFSET mismatch: RDPA %u, RDD %u\n",
                       (uint32_t)RDPA_CMD_LIST_UCAST_LIST_OFFSET, rdd_ucast_list_offset);

        return BDMF_ERR_INTERNAL;
    }

    if (RDPA_CMD_LIST_PACKET_BUFFER_OFFSET != rdd_packet_buffer_offset)
    {
        BDMF_TRACE_ERR("PACKET_BUFFER_OFFSET mismatch: RDPA %u, RDD %u\n",
                       (uint32_t)RDPA_CMD_LIST_PACKET_BUFFER_OFFSET, rdd_packet_buffer_offset);

        return BDMF_ERR_INTERNAL;
    }

    if (RDPA_CMD_LIST_PACKET_HEADER_OFFSET != rdd_packet_header_offset)
    {
        BDMF_TRACE_ERR("PACKET_HEADER_OFFSET mismatch: RDPA %u, RDD %u\n",
                       (uint32_t)RDPA_CMD_LIST_PACKET_HEADER_OFFSET, rdd_packet_header_offset);

        return BDMF_ERR_INTERNAL;
    }

#ifdef RUNNER_EXTENSION_HEADER
#if (CHIP_VER < RDP_GEN_100) 
    if (RDPA_EXTENSION_HEADER_BYTE_SIZE != sizeof(EXTENSION_HEADER_STRUCT))
    {
        BDMF_TRACE_ERR("RDPA_EXTENSION_HEADER_BYTE_SIZE %u!= "
                       "sizeof(EXTENSION_HEADER_STRUCT) %u\n",
                       RDPA_EXTENSION_HEADER_BYTE_SIZE,
                       (unsigned int)sizeof(EXTENSION_HEADER_STRUCT));

        return BDMF_ERR_INTERNAL;
    }
#else
    if (RDPA_EXTENSION_HEADER_BYTE_SIZE != sizeof(EH_EGR_STRUCT))
    {
        BDMF_TRACE_ERR("RDPA_EXTENSION_HEADER_BYTE_SIZE %u!= "
                       "sizeof(EH_EGR_STRUCT) %u\n",
                       RDPA_EXTENSION_HEADER_BYTE_SIZE,
                       (unsigned int)sizeof(EH_EGR_STRUCT));

        return BDMF_ERR_INTERNAL;
    }
#endif
#endif

    ucast_drv_init_ex();

#ifdef BDMF_DRIVER_GPL_LAYER
    f_rdpa_ucast_drv = rdpa_ucast_drv;
    f_rdpa_ucast_get = rdpa_ucast_get;
#endif

    return 0;
}

static void ucast_drv_exit(struct bdmf_type *drv)
{
#ifdef BDMF_DRIVER_GPL_LAYER
    f_rdpa_ucast_drv = NULL;
    f_rdpa_ucast_get = NULL;
#endif
}

/***************************************************************************
 * Functions declared in auto-generated header
 **************************************************************************/

/** Get ucast object by key
 * \return  Object handle or NULL if not found
 */
int rdpa_ucast_get(bdmf_object_handle *_obj_)
{
    if (!ucast_object || ucast_object->state == bdmf_state_deleted)
        return BDMF_ERR_NOENT;
    bdmf_get(ucast_object);
    *_obj_ = ucast_object;
    return 0;
}
