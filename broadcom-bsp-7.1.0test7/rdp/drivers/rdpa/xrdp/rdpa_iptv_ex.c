/*
 * <:copyright-BRCM:2015:proprietary:standard
 * 
 *    Copyright (c) 2015 Broadcom 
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

#include "rdpa_iptv_ex.h"
#include "rdd_ic_common.h"
#include "rdd_iptv.h"
#include "rdd_data_structures_auto.h"
#include "rdp_drv_rnr.h"
#include "rdp_drv_hash.h"
#include "rdp_drv_qm.h"
#include "rdp_drv_proj_cntr.h"
#include "rdpa_port_int.h"
#include "rdpa_system_ex.h"
#include "rdpa_mcast_common.h"
#include "rdp_drv_natc.h"

#if !defined(BCM_DSL_XRDP)
#include "rdp_drv_natc_counters.h"
#endif

#define MAC_ADDR_LOW(addr)     ((uint64_t)(addr) & 0xFFFFFFFF)
#define MAC_ADDR_HIGH(addr)    ((uint64_t)(addr) >> 32)
#define IPV4_MCAST_MAC_ADDR_PREFIX  (0x01005E000000)
#define IPV4_MCAST_MAC_ADDR_MASK    (0xFFFFFF800000)
#define IPV6_MCAST_MAC_ADDR_PREFIX  (0x333300000000)
#define IPV6_MCAST_MAC_ADDR_MASK    (0xFFFF00000000)

#if !defined(BCM_DSL_XRDP) && !defined(RDP_UFC)
extern struct bdmf_object *iptv_object;
#endif

static rdpa_iptv_stat_t accumulative_iptv_stat = {};

#define UPDATE_BUF_LENGTH_LEFT(pbuf, size_get, size_left) \
    do {                                                  \
        pbuf += size_get;                                 \
        size_left -= size_get;                            \
    } while (0)

typedef struct
{
    uint32_t counter_id;
    uint32_t offset;
} rdpa_iptv_cntrs_and_offsets_t;

static rdpa_iptv_cntrs_and_offsets_t iptv_cntrs_and_offsets[] =
{
    {COUNTER_IPTV_HASH_LKP_MISS_DROP, offsetof(rdpa_iptv_stat_t, iptv_lkp_miss_drop)},
#if !defined(RDP_UFC)
    {COUNTER_IPTV_INVALID_CTX_ENTRY_DROP, offsetof(rdpa_iptv_stat_t, iptv_invalid_ctx_entry_drop)},
    {COUNTER_IPTV_SRC_IP_VID_LKP_MISS_DROP, offsetof(rdpa_iptv_stat_t, iptv_src_ip_vid_lkp_miss_drop)},
#endif
    {COUNTER_IPTV_FPM_SBPM_ALLOC_NACK_DROP, offsetof(rdpa_iptv_stat_t, iptv_fpm_sbpm_alloc_nack_drop)},
#if !defined(RDP_UFC)
    {COUNTER_IPTV_FIRST_REPL_DISP_ALLOC_NACK_DROP, offsetof(rdpa_iptv_stat_t, iptv_first_repl_disp_nack_drop)},
#endif
    {COUNTER_IPTV_EXCEPTION_DROP, offsetof(rdpa_iptv_stat_t, iptv_exception_drop)},
    {COUNTER_IPTV_OTHER_REPL_DISP_ALLOC_NACK_DROP, offsetof(rdpa_iptv_stat_t, iptv_other_repl_disp_nack_drop)},
    {BDMF_INDEX_UNASSIGNED, BDMF_INDEX_UNASSIGNED}
};

static void mcast_control_ip_filter_set(void)
{
    rnr_quad_parser_ip0 ipv4_filter, ipv6_filter;
    uint32_t quad_idx;

    /* Ipv4 multicast range - 224.0.0.0 to 224.0.0.255, mask = 255.255.255.0.
     * Runner expects to receive in host-order */
    ipv4_filter.ip_address = 0xe0000000;
    ipv4_filter.ip_address_mask = 0xFFFFFF00;
    ipv4_filter.ip_filter0_dip_en = 1;
    ipv4_filter.ip_filter0_valid = 1;

    /* Ipv6 multicast range - FF02:: to FF02:FFFF:FFFF:FFFF:FFFF:FFFF:FFFF:FFFF,
     * mask = FFFF::. By default, MS DW is used. */
    ipv6_filter.ip_address = 0xff020000;
    ipv6_filter.ip_address_mask = 0xffff0000;
    ipv6_filter.ip_filter0_dip_en = 1;
    ipv6_filter.ip_filter0_valid = 1;

    for (quad_idx = 0; quad_idx < NUM_OF_RNR_QUAD; quad_idx++) 
    {
        ag_drv_rnr_quad_parser_ip0_set(quad_idx, &ipv4_filter);
        ag_drv_rnr_quad_parser_ip1_set(quad_idx, &ipv6_filter);
    }
}

int rdpa_iptv_post_init_ex(void)
{
    uint16_t fpm_min_pool_size;
    bdmf_error_t rc;
#if !defined(PKTRUNNER_IMPL2)
    iptv_drv_priv_t *iptv_cfg = (iptv_drv_priv_t *)bdmf_obj_data(iptv_object);
#endif
    rc = drv_qm_fpm_min_pool_get(&fpm_min_pool_size);
    if (rc)
        BDMF_TRACE_RET(rc, "Failed to get FPM min pool size\n");

    BDMF_TRACE_DBG("fpm min pool size is: %d\n", fpm_min_pool_size);
    rc = rdd_iptv_ctx_table_ddr_init(fpm_min_pool_size);
    if (rc)
        BDMF_TRACE_RET(rc, "Failed to initialize FPM pool\n");
#if !defined(PKTRUNNER_IMPL2)
    rdd_multicast_filter_cfg(iptv_cfg->mcast_prefix_filter);
    rdd_iptv_status_cfg(1);
#endif
    mcast_control_ip_filter_set();
    memset(&accumulative_iptv_stat, 0, sizeof(rdpa_iptv_stat_t));

#if !defined(PKTRUNNER_IMPL2) && !defined(CONFIG_DISABLE_MCAST_FULL_DUMP)
    iptv_cfg->shadow_array_ptr = (shadow_array_t *)bdmf_calloc(sizeof(shadow_array_t));
    if (!(iptv_cfg->shadow_array_ptr))
    {
        BDMF_TRACE_RET(BDMF_ERR_NOMEM, "Failed to allocate shadow_array_t\n");
    }
#endif

    return 0;
}

void rdpa_iptv_destroy_ex(void)
{
#if !defined(PKTRUNNER_IMPL2) && !defined(CONFIG_DISABLE_MCAST_FULL_DUMP)
    iptv_drv_priv_t *iptv_cfg = (iptv_drv_priv_t *)bdmf_obj_data(iptv_object);
    bdmf_free(iptv_cfg->shadow_array_ptr);
#endif

    rdd_iptv_ctx_table_ddr_destroy();
#if !defined(BCM_DSL_XRDP)
    rdd_iptv_status_cfg(0);
#endif
}

int rdpa_iptv_cfg_rdd_update_ex(iptv_drv_priv_t *iptv_cfg, iptv_drv_priv_t *new_iptv_cfg, bdmf_boolean post_init)
{
    bdmf_error_t rc = BDMF_ERR_OK;

    /* Change only if not equal or init time */
    if (!rc && (iptv_cfg->lookup_method != new_iptv_cfg->lookup_method || post_init))
        rdd_iptv_lkp_method_set(new_iptv_cfg->lookup_method);

    return rc;
}

int rdpa_iptv_rdd_entry_search_ex(rdpa_iptv_channel_key_t *key, uint32_t *index)
{
    return __rdpa_mcast_common_channel_hash_find(key, index);
}

int rdpa_iptv_rdd_entry_get_ex(uint32_t channel_index, rdd_iptv_entry_t *rdd_iptv_entry)
{
    int rc;
#if !defined(BCM_DSL_XRDP)
    uint8_t ic_ctx[RDD_IPTV_RULE_BASED_RESULT_RULE_NUMBER] = {};
#else
    uint8_t *ic_ctx = (uint8_t *)&rdd_iptv_entry->gpe;
#endif

    rc = __rdpa_mcast_common_whitelist_channel_hash_get(channel_index, rdd_iptv_entry, ic_ctx);
    if (rc)
        return rc;


    return rc;
}

#if !defined(PKTRUNNER_IMPL2)
static void _rdpa_iptv_wlan_to_host_check_modify(rdd_vport_vector_t vport_vector, rdpa_forward_action *action)
{
    iptv_drv_priv_t *iptv_cfg = (iptv_drv_priv_t *)bdmf_obj_data(iptv_object);
    uint64_t wlan_ports_mask;
    
    if (!iptv_cfg->wlan_to_host)
        return;

    wlan_ports_mask = (1LL << RDD_WLAN0_VPORT) | (1LL << RDD_WLAN1_VPORT) | (1LL << RDD_WLAN2_VPORT);
    if (vport_vector & wlan_ports_mask)
        *action = rdpa_forward_action_host;
}
#endif

int rdpa_iptv_rdd_entry_add_ex(rdd_iptv_entry_t *rdd_iptv_entry, uint32_t *channel_index)
{
    uint32_t cntr_id = 0;
#if !defined(PKTRUNNER_IMPL2)
    rdd_ic_context_t rdd_ic_ctx = {};
    uint8_t ic_ctx[RDD_IPTV_RULE_BASED_RESULT_RULE_NUMBER] = {};
#else
    uint8_t *ic_ctx = (uint8_t *)&rdd_iptv_entry->gpe;
#endif
    bdmf_error_t rc;

    rdpa_cntr_id_alloc(CNTR_GROUP_IPTV_NATC, &cntr_id);
#if !defined(PKTRUNNER_IMPL2)
    BDMF_TRACE_DBG("NAT CACHE alloc counter for key index=%d\n", (int)cntr_id);

    /* get ic context */
    rc = rdpa_ic_rdd_context_get(rdd_iptv_entry->ic_context, &rdd_ic_ctx);
    if (rc)
        goto exit;

    /* Required explicitly for IPTV action vector */
    rdd_ic_ctx.forw_mode = rdpa_forwarding_mode_pkt;

    /* override action if wlan_to_host flag is set and there is wlan port in egress */
    _rdpa_iptv_wlan_to_host_check_modify(rdd_iptv_entry->egress_port_vector, &rdd_ic_ctx.action);

    rdd_ic_result_entry_compose(rdd_iptv_entry->ic_context, &rdd_ic_ctx, ic_ctx);
#endif

    rc = __rdpa_mcast_common_channel_hash_add(rdd_iptv_entry, channel_index, ic_ctx, cntr_id);

#if !defined(PKTRUNNER_IMPL2)
exit:
#endif
    if (rc)
        rdpa_cntr_id_dealloc(CNTR_GROUP_IPTV_NATC, NONE_CNTR_SUB_GROUP_ID, cntr_id);
    return rc;
}

int rdpa_iptv_result_entry_modify(uint32_t channel_index, rdd_iptv_entry_t *rdd_iptv_entry)
{
#if !defined(BCM_DSL_XRDP) 
    uint8_t ic_ctx[RDD_IPTV_RULE_BASED_RESULT_RULE_NUMBER] = {};
    rdd_ic_context_t rdd_ic_ctx = {};
#else
    uint8_t *ic_ctx = (uint8_t *)&rdd_iptv_entry->gpe;
#endif
    bdmf_error_t rc = BDMF_ERR_OK;

#if !defined(BCM_DSL_XRDP)
    /* get ic context */
    rc = rdpa_ic_rdd_context_get(rdd_iptv_entry->ic_context, &rdd_ic_ctx);
    if (rc)
        return rc;

    /* Required explicitly for IPTV action vector */
    rdd_ic_ctx.forw_mode = rdpa_forwarding_mode_pkt;
    rdd_ic_result_entry_compose(rdd_iptv_entry->ic_context, &rdd_ic_ctx, ic_ctx);
#endif

    rdd_iptv_result_entry_modify(rdd_iptv_entry, ic_ctx, IPTV_CTX_INDEX_GET(channel_index));

    return rc;
}

int rdpa_iptv_rdd_entry_delete_ex(uint32_t channel_index)
{
    uint32_t cntr_id = 0;
    int rc;

    rc = __rdpa_mcast_common_channel_hash_del(channel_index, &cntr_id);
    if (!rc)
        rdpa_cntr_id_dealloc(CNTR_GROUP_IPTV_NATC, NONE_CNTR_SUB_GROUP_ID, cntr_id);
    else
    {
        BDMF_TRACE_ERR("Failed to delete channel entry from the hash %d\n", rc);
    }
    return rc;
}

#if !defined(BCM_DSL_XRDP)
int rdpa_iptv_ic_result_add_ex(mcast_result_entry_t *entry)
{
    rdd_ic_context_t ic_ctx = {};
    bdmf_error_t rc;

    rc = rdpa_map_to_rdd_classifier(rdpa_dir_ds, &entry->mcast_result, &ic_ctx, 1, 1, RDPA_IC_TYPE_FLOW, 0);
    return rc ? rc : rdpa_ic_rdd_context_cfg(entry->mcast_result_idx, &ic_ctx);
}

void rdpa_iptv_ic_result_delete_ex(uint32_t mcast_result_idx, rdpa_traffic_dir dir)
{
    rdpa_ic_result_delete(mcast_result_idx);
}
#endif

int rdpa_iptv_stat_read_ex(struct bdmf_attr *ad, bdmf_index index, void *val, uint32_t size)
{
    bdmf_error_t rc = BDMF_ERR_OK;
    uint64_t cntr_arr[MAX_NUM_OF_COUNTERS_PER_READ] = {};
    rdpa_iptv_stat_t *stat = (rdpa_iptv_stat_t *)val;
    int idx = 0;

    memset(stat, 0, sizeof(rdpa_iptv_stat_t));
    rc = drv_cntr_counter_read(CNTR_GROUP_GENERAL, GENERAL_COUNTER_RX_IPTV_VALID_PKT, cntr_arr);
    if (rc)
    {
        cntr_arr[0] = 0;
        BDMF_TRACE_ERR("Error reading counter GENERAL_COUNTER_RX_IPTV_VALID_PKT, rc %d\n", rc);
    }
    rdpa_common_update_cntr_results_uint32(&(stat->rx_valid_pkt), &(accumulative_iptv_stat.rx_valid_pkt), (uint32_t)cntr_arr[0]);

    while (iptv_cntrs_and_offsets[idx].counter_id != BDMF_INDEX_UNASSIGNED)
    {
        uint32_t counter_id = iptv_cntrs_and_offsets[idx].counter_id;
        uint16_t cntr_val;
        int rc_inner;

        rc_inner = drv_cntr_various_counter_get(counter_id, &cntr_val);
        if (rc_inner)
        {
            rc = rc_inner;
            BDMF_TRACE_ERR("Error reading counter %d, rc %d\n", counter_id, rc);
            cntr_val = 0; /* will set to resulting statistic the latest good known*/
                          /* accumulated value*/
        }
        rdpa_common_update_cntr_results_uint32_offset(stat, &accumulative_iptv_stat,
            iptv_cntrs_and_offsets[idx].offset, sizeof(rdpa_iptv_stat_t), (uint32_t)cntr_val);

        idx++;
    }

    drv_cntr_counter_read(CNTR_GROUP_GENERAL, GENERAL_COUNTER_RX_IPTV_VALID_BYTES, cntr_arr);
    if (rc)
    {
        cntr_arr[0] = 0;
        BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "can't read RX_IPTV_VALID_BYTES counter, error = %d\n", rc);
    }
    
    rdpa_common_update_cntr_results_uint64(&(stat->rx_valid_bytes), &(accumulative_iptv_stat.rx_valid_bytes), cntr_arr[0]);

    rc = drv_cntr_counter_read(CNTR_GROUP_GENERAL, GENERAL_COUNTER_IPTV_TOTAL_DROP_PKT, cntr_arr);
    if (rc)
    {
        cntr_arr[0] = 0;
        BDMF_TRACE_ERR("Error reading counter GENERAL_COUNTER_IPTV_TOTAL_DROP_PKT, rc %d\n", rc);
    }
    rdpa_common_update_cntr_results_uint32(&(stat->discard_pkt), &(accumulative_iptv_stat.discard_pkt), (uint32_t)cntr_arr[0]);

    rc = drv_cntr_counter_read(CNTR_GROUP_GENERAL, GENERAL_COUNTER_IPTV_TOTAL_DROP_BYTES, cntr_arr);
    if (rc)
    {
        cntr_arr[0] = 0;
        BDMF_TRACE_ERR("Error reading counter GENERAL_COUNTER_IPTV_TOTAL_DROP_BYTES, rc %d\n", rc);
    }
    rdpa_common_update_cntr_results_uint64(&(stat->discard_bytes), &(accumulative_iptv_stat.discard_bytes), cntr_arr[0]);

    stat->rx_crc_error_pkt = 0;

    return rc;
}

/* "stat" attribute "write" callback */
int iptv_attr_stat_write_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, const void *val,
    uint32_t size)
{
    return BDMF_ERR_NOT_SUPPORTED;  
}

#define _VLAN_ACTION_FMT_  "_vlan_action={vlan_action/dir=ds,index="
bdmf_error_t rdpa_iptv_channel_mcast_result_val_to_str_ex(const void *val, char *sbuf,
    uint32_t _size, rdd_ic_context_t *rdd_classify_ctx, bdmf_object_handle *ports)
{
    return BDMF_ERR_NOT_SUPPORTED;
}

bdmf_error_t rdpa_iptv_lkp_miss_action_write_ex(rdpa_forward_action new_lookup_miss_action)
{
    return rdd_iptv_lkp_miss_action_cfg(new_lookup_miss_action);
}

#if defined(BCM_PON_XRDP) && !defined(RDP_UFC)
static int _mcast_flow_validate(rdpa_fc_mcast_flow_t *info)
{
    if (info->key.key.mcast_group.l3.gr_ip.family != bdmf_ip_family_ipv4)
    {
        if (info->result.action_vec & rdpa_fc_action_nat)
            BDMF_TRACE_RET(BDMF_ERR_PARM, "Nat action is not valid for ipv6 connections\n");
        else if (info->result.action_vec & rdpa_fc_action_dslite_tunnel) /* we assume that direction always DS */
            BDMF_TRACE_RET(BDMF_ERR_PARM, "Tunnel action is not valid for ipv6 DS connections\n");
    }
    return 0;
}

#ifndef CONFIG_DISABLE_MCAST_FULL_DUMP
static int save_shadow_key_values(iptv_drv_priv_t *iptv_cfg, bdmf_index bdmf_idx, rdpa_fc_mcast_flow_t *info)
{
    int rc = BDMF_ERR_OK;

    if (bdmf_idx < MCAST_DEFS_MAX_FLOWS_IN_TOTAL)
    {
        iptv_partial_flow_key_shadow_t *shadow_ptr = 0;

        if (info->key.entry_idx == 0) /* if master flow */
        {
            if ((*(iptv_cfg->shadow_array_ptr))[bdmf_idx])
            {
                /* Update master shadow entry */
                shadow_ptr = (*(iptv_cfg->shadow_array_ptr))[bdmf_idx];
            }
            else
            {
                shadow_ptr = (iptv_partial_flow_key_shadow_t *)bdmf_alloc(sizeof(iptv_partial_flow_key_shadow_t));
            }

            if (!shadow_ptr)
            {
                BDMF_TRACE_ERR("Memory allocation failure for iptv_partial_flow_key_shadow_t\n");
                rc = BDMF_ERR_NOMEM;
            }
            else
            {
                shadow_ptr->l3            = info->key.key.mcast_group.l3;
                shadow_ptr->outer_vlan    = info->key.outer_vlan;
                shadow_ptr->inner_vlan    = info->key.inner_vlan;
                shadow_ptr->etype         = info->key.etype;
            }
        }
        else
        {
            bdmf_index master_flow_bdmf_idx;
            rdpa_fc_mcast_flow_t info_copy = *info;
            info_copy.key.entry_idx = 0;
            rc = rdpa_mcast_common_flow_find(iptv_cfg->iptv_mcast_flows_idx_pool_p, &info_copy, NATC_TBL_IDX_MCAST, &master_flow_bdmf_idx);
            if (rc)
            {
                shadow_ptr = 0;
                BDMF_TRACE_ERR("save_shadow_key_values():: failed to find master flow. error %d\n", rc);
            }
            else
            {
                shadow_ptr = (*(iptv_cfg->shadow_array_ptr))[master_flow_bdmf_idx];
            }
        }

        (*(iptv_cfg->shadow_array_ptr))[bdmf_idx] = shadow_ptr;
    }
    else
    {
        rc = BDMF_ERR_PARM;
    }

    return rc;
}

static int restore_shadow_key_values(iptv_drv_priv_t *iptv_cfg, bdmf_index bdmf_idx, rdpa_fc_mcast_flow_t *info)
{
    int rc = BDMF_ERR_OK;

    if (bdmf_idx < MCAST_DEFS_MAX_FLOWS_IN_TOTAL)
    {
        iptv_partial_flow_key_shadow_t *shadow_ptr = (*(iptv_cfg->shadow_array_ptr))[bdmf_idx];

        if (shadow_ptr)
        {
            info->key.key.mcast_group.l3 = shadow_ptr->l3;
            info->key.key.vid = shadow_ptr->outer_vlan & RDPA_VID_MASK;
            info->key.outer_vlan         = shadow_ptr->outer_vlan;
            info->key.inner_vlan         = shadow_ptr->inner_vlan;
            info->key.etype              = shadow_ptr->etype;
        }
        else
        {
            BDMF_TRACE_ERR("restore_shadow_key_values() Error retrieving shadow_ptr\n");
            rc = BDMF_ERR_NORES;
        }
    }
    else
    {
        rc = BDMF_ERR_PARM;
    }

    return rc;
}
#endif

/* add mcast flow callback */
int iptv_attr_flow_add_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index *index, const void *val,
    uint32_t size)
{ 
    iptv_drv_priv_t *iptv_cfg = (iptv_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_fc_mcast_flow_t *info = (rdpa_fc_mcast_flow_t *)val;
    int rc;

    rc = _mcast_flow_validate(info);
    if (rc)
        BDMF_TRACE_RET(BDMF_ERR_PERM, "mcast flow parameters validation failed, error %d\n", rc);

    /* check if it the master flow */
    if (info->key.entry_idx == 0)
    {
        rc = rdpa_mcast_common_master_flow_add(info, index, NATC_TBL_IDX_MCAST,
            iptv_cfg->iptv_mcast_flows_idx_pool_p);
    }
    else
    {
        rc = rdpa_mcast_common_client_flow_add(info, index, NATC_TBL_IDX_MCAST,
            iptv_cfg->iptv_mcast_flows_idx_pool_p);
    }

#ifndef CONFIG_DISABLE_MCAST_FULL_DUMP
    if (!rc)
    {
        rc = save_shadow_key_values(iptv_cfg, *index, info);
    }
#endif

    return rc;
}

/* delete iptv flow callback */
int iptv_attr_flow_delete_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index)
{
    int rc;
    int is_master;

    iptv_drv_priv_t *iptv_cfg = (iptv_drv_priv_t *)bdmf_obj_data(mo);

#ifndef CONFIG_DISABLE_MCAST_FULL_DUMP
    if ((unsigned long)index >= ARRAY_LENGTH(*(iptv_cfg->shadow_array_ptr)))
        return BDMF_ERR_PARM;
#endif

    rc = rdpa_mcast_common_flow_delete(index, iptv_cfg->iptv_mcast_flows_idx_pool_p, &is_master);
    if (rc)
        return rc;

#ifndef CONFIG_DISABLE_MCAST_FULL_DUMP
    if (is_master)
    {
        bdmf_free((*(iptv_cfg->shadow_array_ptr))[index]);
    }
    (*(iptv_cfg->shadow_array_ptr))[index] = 0;
#endif

    return rc;
}

int iptv_attr_flow_read_ex(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index bdmf_idx, void *val, uint32_t size)
{
    int rc;

    iptv_drv_priv_t *iptv_cfg = (iptv_drv_priv_t *)bdmf_obj_data(mo);

    rc = rdpa_mcast_common_flow_read(bdmf_idx, iptv_cfg->iptv_mcast_flows_idx_pool_p, val);

#ifndef CONFIG_DISABLE_MCAST_FULL_DUMP
    if (!rc)
    {
        rdpa_fc_mcast_flow_t *info = (rdpa_fc_mcast_flow_t *)val;
        rc = restore_shadow_key_values(iptv_cfg, bdmf_idx, info);
    }
#endif

    return rc;
}

int iptv_attr_flow_write_ex(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index bdmf_idx, const void *val, uint32_t size)
{
    iptv_drv_priv_t *iptv_cfg = (iptv_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_fc_mcast_flow_t *info = (rdpa_fc_mcast_flow_t *)val;
    int rc;

    rc = _mcast_flow_validate(info);
    if (rc)
        BDMF_TRACE_RET(BDMF_ERR_PERM, "mcast flow parameters validation failed, error %d\n", rc);

    /* check if it the master flow */
    if (info->key.entry_idx == 0)
    {
        rc = rdpa_mcast_common_master_flow_write(info, bdmf_idx, NATC_TBL_IDX_MCAST,
            iptv_cfg->iptv_mcast_flows_idx_pool_p);
    }
    else
    {
        rc = rdpa_mcast_common_client_flow_write(info, bdmf_idx, NATC_TBL_IDX_MCAST,
            iptv_cfg->iptv_mcast_flows_idx_pool_p);
    }

#ifndef CONFIG_DISABLE_MCAST_FULL_DUMP
    if (!rc)
    {
        rc = save_shadow_key_values(iptv_cfg, bdmf_idx, info);
    }
#endif

    return rc; 
}

int iptv_attr_flow_find_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index *index,
    void *val, uint32_t size)
{
    iptv_drv_priv_t *iptv_cfg = (iptv_drv_priv_t *)bdmf_obj_data(mo);

    return rdpa_mcast_common_flow_find(iptv_cfg->iptv_mcast_flows_idx_pool_p, val, NATC_TBL_IDX_MCAST, index);
}

int iptv_attr_flow_get_next_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index *index)
{
    iptv_drv_priv_t *iptv_cfg = (iptv_drv_priv_t *)bdmf_obj_data(mo);

    return rdpa_mcast_common_flow_get_next(iptv_cfg->iptv_mcast_flows_idx_pool_p, index);
}

int iptv_attr_flow_stat_read_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, void *val,
    uint32_t size)
{
    iptv_drv_priv_t *iptv_cfg = (iptv_drv_priv_t *)bdmf_obj_data(mo);

    return rdpa_mcast_common_flow_stat_read(iptv_cfg->iptv_mcast_flows_idx_pool_p, index, val);
}
#else
int iptv_attr_flow_add_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index *index, const void *val,
    uint32_t size)
{
    return BDMF_ERR_NOT_SUPPORTED;
}

int iptv_attr_flow_delete_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index)
{
    return BDMF_ERR_NOT_SUPPORTED;
}

int iptv_attr_flow_read_ex(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index bdmf_idx, void *val, uint32_t size)
{
    return BDMF_ERR_NOT_SUPPORTED;
}

int iptv_attr_flow_write_ex(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index bdmf_idx, const void *val, uint32_t size)
{
    return BDMF_ERR_NOT_SUPPORTED;
}

int iptv_attr_flow_find_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index *index,
    void *val, uint32_t size)
{
    return BDMF_ERR_NOT_SUPPORTED;
}

int iptv_attr_flow_get_next_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index *index)
{
    return BDMF_ERR_NOT_SUPPORTED;
}

int iptv_attr_flow_stat_read_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, void *val,
    uint32_t size)
{
    return BDMF_ERR_NOT_SUPPORTED;
}
#endif

