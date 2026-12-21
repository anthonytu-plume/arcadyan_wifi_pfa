/*
 * <:copyright-BRCM:2013:proprietary:standard
 * 
 *    Copyright (c) 2013 Broadcom 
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
#include "rdd_platform.h"
#include "rdp_drv_natc.h"
#include "rdpa_ip_class_int.h"
#include "rdpa_rdd_map.h"
#include "rdd_ip_class.h"
#include "rdpa_natc_common_ex.h"
#include "rdd_ag_natc.h"
#include "rdpa_api.h"
#include "rdpa_int.h"
#include "data_path_init.h"
#include "rdpa_port_int.h"
#include "rdpa_l2l3_common_ex.h"
#include "rdpa_tunnel.h"

#define IS_CTX_EXT_USE ((info->result.action_vec & rdpa_fc_action_mapt) || \
                        (((info->result.action_vec & rdpa_fc_action_nat) && (info->result.nat_ip.family == bdmf_ip_family_ipv6))))

const bdmf_attr_enum_table_t rdpa_l4_filter_index_enum_table = {
    .type_name = "rdpa_l4_filter_index", .help = "L4 filter index (not supported yet)",
    .values = {
        {NULL, 0}
    }
};

/* ip flow key type to NATC mask map */
uint16_t rdpa_ip_class_key_to_mask_map[] = {NATC_16BYTE_KEY_UCAST_MASK, NATC_16BYTE_KEY_UCAST_MASK, NATC_16BYTE_KEY_UCAST_3_TUPLE_MASK};

extern uint32_t tunnel_flows_num;
extern natc_tbl_config_t g_natc_tbl_cfg[RDD_NATC_NUM_TABLES][NUM_OF_NATC_ENGINES];
extern struct bdmf_object *ip_class_object;
extern rdd_module_t tunnels_parsing;


extern int ip_class_prepare_rdd_ip_flow_params(rdpa_ip_flow_info_t *const info,
    rdd_fc_context_t *rdd_ip_flow_ctx, bdmf_boolean is_new_flow, tunnel_info_t *ti);
void ip_class_prepare_mapt_ctx_ext(rdpa_ip_flow_result_t *result, uint8_t *ctx_ext);
void ip_class_prepare_nat_66_ctx_ext(rdpa_ip_flow_result_t *result, uint8_t *ctx_ext);

static void _ip_class_prepare_rdd_ip_flow_key_params(rdd_l3_flow_key_t *dst_entry, const rdpa_ip_flow_key_t *src_entry)
{
    port_drv_priv_t *port;

    if (src_entry->port_ingress_obj)
    {
        uint8_t egress_vport;

        port = (port_drv_priv_t *)bdmf_obj_data(src_entry->port_ingress_obj);
        rdd_ag_processing_vport_to_lookup_port_mapping_table_get(PORT_OBJECT_VPORT_GET(port), &egress_vport);
        dst_entry->lookup_port = egress_vport;
    }
    else
        dst_entry->lookup_port = 0;

    memcpy(&dst_entry->src_ip, &src_entry->src_ip, sizeof(bdmf_ip_t));
    memcpy(&dst_entry->dst_ip, &src_entry->dst_ip, sizeof(bdmf_ip_t));
    dst_entry->prot = src_entry->prot;
    dst_entry->src_port = src_entry->src_port;
    dst_entry->dst_port = src_entry->dst_port;
    dst_entry->dir = src_entry->dir;
    dst_entry->tcp_pure_ack = src_entry->tcp_pure_ack;
    dst_entry->is_ctx_ext = src_entry->is_ctx_ext;
    dst_entry->pbit = src_entry->pbit;
#if defined(CONFIG_RNR_UNKNOWN_UCAST_FLOODING)   
    dst_entry->client_idx = src_entry->client_idx;
#endif
}


static int _ip_class_read_rdd_ip_flow_key(bdmf_index flow_idx, rdd_l3_flow_key_t *key)
{
    uint8_t *key_buf = NULL, sub_tbl_id;
    bdmf_boolean valid = 0;
    int rc = 0;
    rdd_ctx_size not_used = 0;
    natc_flow_id_t natc_flow_id = {.word = flow_idx};
    key_buf = bdmf_alloc(g_natc_tbl_cfg[natc_flow_id.tbl_idx][natc_flow_id.natc_id].key_len);
    if (!key_buf)
        return BDMF_ERR_NOMEM;

    rc = drv_natc_key_entry_get(natc_flow_id.natc_id, natc_flow_id.tbl_idx, natc_flow_id.natc_flow_idx, &valid, key_buf);
    if (rc)
        goto exit;

    rdd_ip_class_key_entry_decompose(key, &sub_tbl_id, key_buf, &not_used);
    if (sub_tbl_id != NATC_SUB_TBL_IDX_L3)
    {
        rc = BDMF_ERR_NOENT;
        goto exit;
    }
    key->dir = rdd_natc_tbl_idx_to_dir(natc_flow_id.tbl_idx);

exit:
    bdmf_free(key_buf);
    return rc;
}

int ip_class_attr_flow_delete_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index bdmf_idx)
{
    int rc;
    ip_class_drv_priv_t *ip_class = (ip_class_drv_priv_t *)bdmf_obj_data(mo);
    uint32_t rdpa_flow_idx = bdmf_idx;
    uint32_t rdpa_flow_id;
    uint32_t rdd_flow_id;
    rdd_l3_flow_key_t key_entry;
    bdmf_object_handle port;
    tunnel_info_t ti = {};

    if (rdpa_flow_get_ids(ip_class->flow_idx_pool_p, rdpa_flow_idx, &rdpa_flow_id, &rdd_flow_id, RDPA_FLOW_TUPLE_L3))
        return BDMF_ERR_NOENT;

    ti.tunnel_termination = ip_class->ctx_ext[rdpa_flow_idx].rdpa_use_only & IP_CLASS_TUNNEL_TERMINATION_MASK ? 1 : 0;
    ti.tunnel_ip_idx = ip_class->ctx_ext[rdpa_flow_idx].rdpa_use_only & IP_CLASS_TUNNEL_IP_MASK;
    ti.has_tunnel_ip = ip_class->ctx_ext[rdpa_flow_idx].rdpa_use_only & IP_CLASS_HAS_TUNNEL_IP_MASK ? 1 : 0;
    if (ti.tunnel_termination)
    {
        rc = _ip_class_read_rdd_ip_flow_key(rdd_flow_id, &key_entry);
        if (rc)
            return rc;
    }
    rc = l2l3_flow_delete_ex(mo, ad, rdd_flow_id, ip_class->ctx_ext[rdpa_flow_idx].word, &ti);
    if (!rc)
    {
        if (ti.tunnel_termination)
        {
            port = _port_obj_get_by_vport(key_entry.lookup_port);
            _port_set_tunnel_termination(port, 0);
        }
        ip_class->ctx_ext[rdpa_flow_idx].rdpa_use_only &= ~IP_CLASS_TUNNEL_TERMINATION_MASK;
        ip_class->ctx_ext[rdpa_flow_idx].rdpa_use_only &= ~IP_CLASS_TUNNEL_IP_MASK;
        ip_class->ctx_ext[rdpa_flow_idx].rdpa_use_only &= ~IP_CLASS_HAS_TUNNEL_IP_MASK;
    }
    return rc;
}

static void _ip_class_prepare_rdpa_l3_key_params(rdpa_ip_flow_key_t *dst_entry, const rdd_l3_flow_key_t *src_entry)
{
    memcpy(&dst_entry->src_ip, &src_entry->src_ip, sizeof(bdmf_ip_t));
    memcpy(&dst_entry->dst_ip, &src_entry->dst_ip, sizeof(bdmf_ip_t));
    dst_entry->prot = src_entry->prot;
    dst_entry->src_port = src_entry->src_port;
    dst_entry->dst_port = src_entry->dst_port;
    dst_entry->dir = src_entry->dir;
    dst_entry->tcp_pure_ack = src_entry->tcp_pure_ack;
    dst_entry->is_ctx_ext = src_entry->is_ctx_ext;
    dst_entry->pbit = src_entry->pbit;
#if defined(XRDP_RGEN6)
    dst_entry->vtag_num = key_entry.vtag_num;
    dst_entry->tos = key_entry.tos;
#endif
    dst_entry->port_ingress_obj = _port_obj_get_by_vport(src_entry->lookup_port);
#if defined(CONFIG_RNR_UNKNOWN_UCAST_FLOODING)
    dst_entry->client_idx = src_entry->client_idx;
#endif
}

int ip_class_attr_flow_read(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index bdmf_idx, void *val, uint32_t size)
{
    rdpa_ip_flow_info_t *info = (rdpa_ip_flow_info_t *)val;
    rdd_l3_flow_key_t key_entry;
    int rc;
    ip_class_drv_priv_t *ip_class = (ip_class_drv_priv_t *)bdmf_obj_data(mo);
    uint32_t rdpa_flow_idx = bdmf_idx;
    uint32_t rdpa_flow_id;
    uint32_t rdd_flow_id;
    tunnel_info_t ti = {};

    if (rdpa_flow_get_ids(ip_class->flow_idx_pool_p, rdpa_flow_idx, &rdpa_flow_id, &rdd_flow_id, RDPA_FLOW_TUPLE_L3))
    {
        return BDMF_ERR_NOENT;
    }

    memset(info, 0, sizeof(*info));

    rc = _ip_class_read_rdd_ip_flow_key(rdd_flow_id, &key_entry);
    if (rc)
        return rc;
    
    _ip_class_prepare_rdpa_l3_key_params(&info->key, &key_entry);

    ti.tunnel_ip_idx = ip_class->ctx_ext[rdpa_flow_idx].rdpa_use_only & IP_CLASS_TUNNEL_IP_MASK;
    ti.has_tunnel_ip = ip_class->ctx_ext[rdpa_flow_idx].rdpa_use_only & IP_CLASS_HAS_TUNNEL_IP_MASK ? 1 : 0;
    ti.tunnel_termination = ip_class->ctx_ext[rdpa_flow_idx].rdpa_use_only & IP_CLASS_TUNNEL_TERMINATION_MASK ? 1 : 0;
    rc = l2l3_read_rdd_flow_context(rdd_flow_id, &info->result, ip_class->ctx_ext[rdpa_flow_idx].word,
        (info->key.dst_ip.family == bdmf_ip_family_ipv6), &ti);

    /* store the rdd_flow_id */
    info->hw_flow_id = rdd_flow_id;

    return rc;
}

int ip_class_attr_flow_write(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index bdmf_idx, const void *val, uint32_t size)
{
    ip_class_drv_priv_t *ip_class = (ip_class_drv_priv_t *)bdmf_obj_data(mo);
    uint32_t rdpa_flow_idx = bdmf_idx;
    uint32_t rdpa_flow_id;
    uint32_t rdd_flow_id;
    tunnel_info_t ti = { 0 };
    rdd_l3_flow_key_t key_entry;
    int rc;

    if (rdpa_flow_get_ids(ip_class->flow_idx_pool_p, rdpa_flow_idx, &rdpa_flow_id, &rdd_flow_id, RDPA_FLOW_TUPLE_L3))
    {
        return BDMF_ERR_NOENT;
    }

    rc = _ip_class_read_rdd_ip_flow_key(rdd_flow_id, &key_entry);
    if (rc)
        return rc;

    ti.tunnel_termination = ip_class->ctx_ext[rdpa_flow_idx].rdpa_use_only & IP_CLASS_TUNNEL_TERMINATION_MASK ? 1 : 0;
    ti.tunnel_ip_idx = ip_class->ctx_ext[rdpa_flow_idx].rdpa_use_only & IP_CLASS_TUNNEL_IP_MASK;
    ti.has_tunnel_ip = ip_class->ctx_ext[rdpa_flow_idx].rdpa_use_only & IP_CLASS_HAS_TUNNEL_IP_MASK ? 1 : 0;
    rc = l2l3_flow_write(mo, rdd_flow_id, val, 0, &ti);
    if (!rc)
    {
        _port_set_tunnel_termination(_port_obj_get_by_vport(key_entry.lookup_port), ti.tunnel_termination ? 1 : 0);
        ip_class->ctx_ext[rdpa_flow_idx].rdpa_use_only = 0;
        ip_class->ctx_ext[rdpa_flow_idx].rdpa_use_only |= (ti.tunnel_termination ? 1 : 0) << IP_CLASS_TUNNEL_TERMINATION_BIT;
        ip_class->ctx_ext[rdpa_flow_idx].rdpa_use_only |= ti.tunnel_ip_idx << IP_CLASS_TUNNEL_IP_BIT;
        ip_class->ctx_ext[rdpa_flow_idx].rdpa_use_only |= (ti.has_tunnel_ip ? 1 : 0) << IP_CLASS_HAS_TUNNEL_IP_BIT;
    }
    return rc;
}

static int ip_flow_key_validate(rdpa_ip_flow_key_t *key, rdd_fc_context_t *fc_ctx)
{
    if (key->prot != IPPROTO_TCP && key->prot != IPPROTO_UDP)
    {
        if (key->prot == IPPROTO_GRE)
        {
            if (key->src_port)
                BDMF_TRACE_RET(BDMF_ERR_PARM, "Source port specified for GRE protocol (%d)\n", key->prot);
        }
        else if (key->prot != IPPROTO_ESP && (key->src_port || key->dst_port))
        {
            BDMF_TRACE_RET(BDMF_ERR_PARM, "%s port specified for non TCP/UDP protocol (%d)\n",
                key->src_port ? "Source" : "Destination", key->prot);
        }
    }
    else
    {
        if (!key->src_port || !key->dst_port)
            BDMF_TRACE_RET(BDMF_ERR_PARM, "Missing %s port\n", key->dst_port ? "Source" : "Destination");
    }

    if (key->dst_ip.family != bdmf_ip_family_ipv4)
    {
        if (key->dir == rdpa_dir_ds && (fc_ctx->actions_vector & rdpa_fc_action_dslite_tunnel))
            BDMF_TRACE_RET(BDMF_ERR_PARM, "Tunnel action is not valid for ipv6 DS connections\n");
    }
    return 0;
}

static inline uint8_t ip_class_natc_tbl_idx_get(const rdpa_ip_flow_info_t *info)
{
    uint8_t tbl_idx = rdd_natc_l2l3_ucast_dir_to_tbl_idx(info->key.dir);

    return l2l3_gdx_natc_tbl_idx_get(info->key.port_ingress_obj, tbl_idx);
}

int ip_class_attr_flow_add_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index *index, const void *val,
    uint32_t size, bdmf_index *ctx_ext_index, tunnel_info_t *ti)
{
    ip_class_drv_priv_t *ip_class = (ip_class_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_ip_flow_info_t *info = (rdpa_ip_flow_info_t *)val;
    int rc;
    rdd_ip_flow_t rdd_ip_flow = {};
    uint8_t keyword[NATC_MAX_ENTRY_LEN] = {}, result[NATC_MAX_ENTRY_LEN] = {};
    uint8_t tbl_idx;
    uint8_t is_ctx_ext = 0;
    uint32_t natc_ctx_ext_index;

    /* Get the NATC table index based on direction */
    tbl_idx = ip_class_natc_tbl_idx_get(info);

    if ((ip_class->ip_key_type == RDPA_IP_CLASS_3TUPLE) && (info->result.action_vec & rdpa_fc_action_nat))
    {
        BDMF_TRACE_RET(BDMF_ERR_INVALID_OP, "NAT is not supported in 3 tuple mode\n");
    }

    rc = ip_class_prepare_rdd_ip_flow_params(info, &rdd_ip_flow.context_entry, 1, ti);
    if (rc)
        BDMF_TRACE_RET(BDMF_ERR_PERM, "Modifying ip flow parameters failed, error %d\n", rc);

    rc = ip_flow_key_validate(&info->key, &rdd_ip_flow.context_entry);
    if (rc)
        BDMF_TRACE_RET(BDMF_ERR_PERM, "ip flow parameters validation failed, error %d\n", rc);

    _ip_class_prepare_rdd_ip_flow_key_params(&rdd_ip_flow.lookup_entry, &info->key);

    /* remapping ingress_if and sending to rdd for compose */
    rc = rdd_ip_class_key_entry_compose(&rdd_ip_flow.lookup_entry, keyword);
    if (rc)
        BDMF_TRACE_RET(BDMF_ERR_PERM, "Generating ip flow key entry failed, error %d\n", rc);
    if (IS_CTX_EXT_USE)
    {
        uint8_t keyword_ctx_ext[NATC_MAX_ENTRY_LEN] = {}, result_ctx_ext[NATC_MAX_ENTRY_LEN] = {};

        is_ctx_ext = 1;
        if (info->result.action_vec & rdpa_fc_action_mapt)
        {
            rdd_ip_flow.context_entry.actions_vector |= rdpa_fc_action_mapt;
            ip_class_prepare_mapt_ctx_ext(&info->result, result_ctx_ext);
        }
        else if (info->result.action_vec & rdpa_fc_action_nat)
        {
            rdd_ip_flow.context_entry.actions_vector |= rdpa_fc_action_nat;
            rdd_ip_flow.context_entry.nat_ip.family = bdmf_ip_family_ipv6;
            ip_class_prepare_nat_66_ctx_ext(&info->result, result_ctx_ext);
        }

        rdd_ip_flow.lookup_entry.is_ctx_ext = 1;
        /* remapping ingress_if and sending to rdd for compose */
        rc = rdd_ip_class_key_entry_compose(&rdd_ip_flow.lookup_entry, keyword_ctx_ext);
        if (rc)
            BDMF_TRACE_RET(BDMF_ERR_PERM, "Generating context extension key entry failed, error %d\n", rc);

        rdd_ip_flow.lookup_entry.is_ctx_ext = 0;

        rc = drv_natc_key_result_entry_add(NATC_0, tbl_idx, keyword_ctx_ext, result_ctx_ext, &natc_ctx_ext_index);
        if (rc)
            BDMF_TRACE_RET(BDMF_ERR_PERM, "Adding context extension to nat cache failed %d\n", rc);

        *ctx_ext_index = build_rdd_flow_id_for_natc(natc_ctx_ext_index, tbl_idx, NATC_0);
    }

#if defined(CONFIG_RUNNER_GDX_SUPPORT)
    rdd_ip_flow.context_entry.is_gdx_tx = info->result.is_gdx_tx;
    if (info->result.is_gdx_tx)
    {
        rdd_ip_flow.context_entry.tx_flow = RDD_GDX_VPORT;
        rdd_ip_flow.context_entry.gdx_ctx_data = info->result.gdx_ctx_data;
    }
#endif

#if defined(SCORE_SUPPORT)
    rdd_ip_flow.context_entry.is_score = info->result.score_stream_id != 0;
    if (rdd_ip_flow.context_entry.is_score)
    {
        rdd_ip_flow.context_entry.score_stream_incarn = info->result.score_stream_incarn;
        rdd_ip_flow.context_entry.score_stream_dir = info->result.score_stream_dir;
        rdd_ip_flow.context_entry.score_stream_id = info->result.score_stream_id;
        rdd_ip_flow.context_entry.score_dcp_bitmask = info->result.score_dcp_bitmask;
    }
#endif

    rdd_connection_checksum_delta_calc(&info->key, &rdd_ip_flow.context_entry);
#if defined(CONFIG_RNR_UNKNOWN_UCAST_FLOODING)
    if (info->key.client_idx == 0 && info->result.is_flood)
    {
        rdd_ip_class_result_entry_compose_flood_master(&rdd_ip_flow.context_entry, result, info->key.dir);
    }
    else
#endif
    {
        rdd_ip_class_result_entry_compose(&rdd_ip_flow.context_entry, result, info->key.dir);
    }

    /* Get the NATC table index based on direction */
    rc = drv_natc_key_result_entry_add(NATC_0, tbl_idx, keyword, result, &rdd_ip_flow.entry_index);
    if (rc)
    {
        if (is_ctx_ext)
        {
            int rc2;
            /* delete context extension from natc since flow falied to be added */
            rc2 = drv_natc_entry_delete(NATC_0, tbl_idx, natc_ctx_ext_index, 1);
            if (rc2)
                BDMF_TRACE_ERR("NATC ctx_ext_entry deletion %d failed, error=%d\n", (int)natc_ctx_ext_index, rc2);      
        }

        BDMF_TRACE_RET(BDMF_ERR_PERM, "Adding connection to nat cache failed %d\n", rc);
    }
    *index = build_rdd_flow_id_for_natc(rdd_ip_flow.entry_index, tbl_idx, NATC_0);
    return 0;
}

int ip_class_attr_flow_find(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index *index,
    void *val, uint32_t size)
{
    bdmf_error_t rc = BDMF_ERR_OK;
    rdpa_ip_flow_info_t *info = (rdpa_ip_flow_info_t *)val;
    rdd_l3_flow_key_t rdd_lookup_entry = {};
    uint8_t keyword[NATC_MAX_ENTRY_LEN] = {};
    uint32_t hash_index;
    ip_class_drv_priv_t *ip_class = (ip_class_drv_priv_t *)bdmf_obj_data(mo);
    uint32_t rdpa_flow_idx;
    uint32_t rdpa_flow_id;
    uint32_t rdd_flow_id;
    uint8_t tbl_idx;
    uint32_t natc_flow_idx;

    _ip_class_prepare_rdd_ip_flow_key_params(&rdd_lookup_entry, &info->key);

    /* remapping ingress_if and sending to rdd for compose */
    rc = rdd_ip_class_key_entry_compose(&rdd_lookup_entry, keyword);
    if (rc)
        BDMF_TRACE_RET(BDMF_ERR_PERM, "Generating ip flow key entry failed, error %d\n", rc);
    tbl_idx = ip_class_natc_tbl_idx_get(info);
    rc = drv_natc_key_idx_get(NATC_0, tbl_idx, keyword, &hash_index, &natc_flow_idx);
    if (rc == BDMF_ERR_ALREADY)
        rc = BDMF_ERR_OK;
    rdd_flow_id = build_rdd_flow_id_for_natc(natc_flow_idx, tbl_idx, NATC_0);
    /* natc_flow_id is rdd_flow_id */
    rdpa_flow_id = rdpa_build_flow_id(rdd_flow_id, RDPA_FLOW_TUPLE_L3);

    if (rdpa_flow_idx_pool_reverse_get_index(ip_class->flow_idx_pool_p, &rdpa_flow_idx, rdpa_flow_id))
    {
        BDMF_TRACE_ERR("Failed to find rdpa_flow_idx for rdd_flow_id %u\n", rdd_flow_id);
        return BDMF_ERR_NOENT; /* Must never happen */
    }
    /* return the rdpa_flow_idx */
    *index = rdpa_flow_idx;
    return rc;
}

int ip_class_attr_flow_stat_read(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index bdmf_idx, void *val, uint32_t size)
{
    ip_class_drv_priv_t *ip_class = (ip_class_drv_priv_t *)bdmf_obj_data(mo);
    uint32_t rdpa_flow_idx = bdmf_idx;
    uint32_t rdpa_flow_id;
    uint32_t rdd_flow_id;

    if (rdpa_flow_get_ids(ip_class->flow_idx_pool_p, rdpa_flow_idx, &rdpa_flow_id, &rdd_flow_id, RDPA_FLOW_TUPLE_L3))
    {
        return BDMF_ERR_NOENT;
    }
    return l2l3_flow_stat_read_ex(mo, ad, rdd_flow_id, val, size);
}

static uint32_t _ip_class_set_key0_mask_get(rdpa_key_type_value key_type)
{
    uint32_t mask = NATC_KEY0_DEF_MASK, vport_mask;

    /* If key_type is 5 tupple, clear vport */
    if (key_type == RDPA_IP_CLASS_5TUPLE)
    {
        vport_mask = ((1 << NAT_CACHE_L3_LKP_ENTRY_LOOKUP_PORT_F_WIDTH) - 1) << NAT_CACHE_L3_LKP_ENTRY_LOOKUP_PORT_F_OFFSET;
        mask &= ~vport_mask;
    }
    return mask;
}

extern struct bdmf_object *l2_class_object;

/* "key mask" attribute "write" callback */
int ip_class_attr_key_type_write_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    const void *val, uint32_t size)
{    
    uint32_t key_type = *(uint32_t *)val;
    int rc = BDMF_ERR_OK;

    /* L2 FC support and RDPA_IP_CLASS_3TUPLE are mutual exclusive. */
    if (l2_class_object && key_type == RDPA_IP_CLASS_3TUPLE)
        BDMF_TRACE_RET(BDMF_ERR_NOT_SUPPORTED, "IP Class 3-tuple lookup cannot coexist with L2 Class\n");
#if !defined(RDP_UFC)
    rc = rdd_ag_natc_nat_cache_key0_mask_set(_ip_class_set_key0_mask_get(key_type));
#endif

    rc = rc ? rc : drv_natc_set_key_mask(NATC_0, NATC_TBL_IDX_DS, rdpa_ip_class_key_to_mask_map[key_type]);
    rc = rc ? rc : drv_natc_set_key_mask(NATC_0, NATC_TBL_IDX_US, rdpa_ip_class_key_to_mask_map[key_type]);
    return rc;
}

void ip_class_pre_init_ex(struct bdmf_object *mo)
{
    ip_class_drv_priv_t *ip_class = (ip_class_drv_priv_t *)bdmf_obj_data(mo);
    
    ip_class->ip_key_type = RDPA_IP_CLASS_5TUPLE;
}

void ip_class_post_init_ex(struct bdmf_object *mo)
{
    ip_class_drv_priv_t *ip_class = (ip_class_drv_priv_t *)bdmf_obj_data(mo);
#if !defined(RDP_UFC)
    rdd_ag_natc_nat_cache_key0_mask_set(_ip_class_set_key0_mask_get(ip_class->ip_key_type));
#endif
    drv_natc_set_key_mask(NATC_0, NATC_TBL_IDX_DS, rdpa_ip_class_key_to_mask_map[ip_class->ip_key_type]);
    drv_natc_set_key_mask(NATC_0, NATC_TBL_IDX_US, rdpa_ip_class_key_to_mask_map[ip_class->ip_key_type]);
}

void ip_class_destroy_ex(struct bdmf_object *mo)
{
}

int  ip_class_attr_l4_filter_stat_read(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    void *val, uint32_t size)
{
    return BDMF_ERR_NOT_SUPPORTED;
}

int ip_class_attr_l4_filter_cfg_write(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    const void *val, uint32_t size)
{
    rdpa_l4_filter_cfg_t *l4_filter_cfg = (rdpa_l4_filter_cfg_t *)val;
    rdd_action rdd_filter_action;

    /* Map action */
    if (l4_filter_cfg->action == rdpa_forward_action_drop)
        return BDMF_ERR_NOT_SUPPORTED;

    rdd_filter_action =
        (l4_filter_cfg->action == rdpa_forward_action_forward) ? ACTION_FORWARD : ACTION_TRAP;
 
    if (l4_filter_cfg->protocol == IPPROTO_ESP)
    {
        rdd_esp_filter_set(rdd_filter_action);
        return 0;
    }

    return BDMF_ERR_NOT_SUPPORTED;
}

int ip_class_attr_l4_filter_cfg_read(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, void *val,
    uint32_t size)
{
    return BDMF_ERR_NOT_SUPPORTED;
}

/* "pathstat" attribute "read" callback */
int ip_class_attr_pathstat_read_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, void *val,
    uint32_t size)
{
    return l2l3_pathstat_read_ex(mo, ad, index, val, size);
}

/* "tcp_ack_prio" attribute "write" callback */
int ip_class_attr_tcp_ack_prio_write_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    const void *val, uint32_t size)
{
    ip_class_drv_priv_t *ip_class = (ip_class_drv_priv_t *)bdmf_obj_data(mo);
    bdmf_boolean tcp_prio = *(bdmf_boolean *)val;

    rdd_tcp_ack_priority_flow_set(tcp_prio);
    ip_class->tcp_ack_prio = tcp_prio;
    return 0;
}

int ip_class_attr_tos_mflows_write_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    const void *val, uint32_t size)
{
    ip_class_drv_priv_t *ip_class = (ip_class_drv_priv_t *)bdmf_obj_data(mo);
    bdmf_boolean tos_mflows = *(bdmf_boolean *)val;

    ip_class->tos_mflows = tos_mflows;
    return 0;
}

void ip_class_prepare_mapt_ctx_ext(rdpa_ip_flow_result_t *result, uint8_t *ctx_ext)
{
    natc_ext_ctx_result_entry_t entry = {};
    FLOW_CACHE_CONTEXT_EXTENSION_ENTRY_STRUCT *p_ctx_ext = (FLOW_CACHE_CONTEXT_EXTENSION_ENTRY_STRUCT *)&(entry.flow_cache_context);
    uint8_t *p_buffer = p_ctx_ext->data;
    uint16_t *port;

    /* In MAP-T US is always IPv6 and DS is always IPv4 */
    /* US */
    if (result->mapt_cfg.src_ip.family == bdmf_ip_family_ipv6)
    {
        struct ipv6hdr *ipv6_hdr_p = (struct ipv6hdr *)p_buffer;
        /* Build the IPv6 Header */
        *((uint16_t *)ipv6_hdr_p) = htons(0x6000 | (result->mapt_cfg.tos_tc << 4));
        *((uint16_t *)ipv6_hdr_p + 1) = 0;
        ipv6_hdr_p->payload_len = 0;
        ipv6_hdr_p->nexthdr = result->mapt_cfg.proto;
        memcpy(&(ipv6_hdr_p->saddr.s6_addr), &(result->mapt_cfg.src_ip.addr.ipv6.data), sizeof(uint8_t)*16);
        memcpy(&(ipv6_hdr_p->daddr.s6_addr), &(result->mapt_cfg.dst_ip.addr.ipv6.data), sizeof(uint8_t)*16);
        ipv6_hdr_p->hop_limit = 0;
        p_ctx_ext->data_length += sizeof(struct ipv6hdr);
        p_buffer += sizeof(struct ipv6hdr);

        port = (uint16_t *)p_buffer;
        /* add L4 ports */
        *port = result->mapt_cfg.src_port; 
        *(port + 1) = result->mapt_cfg.dst_port;
        p_ctx_ext->data_length += sizeof(uint32_t); 
        p_buffer += sizeof(uint32_t);

        /* add L4 checksum */
        p_ctx_ext->optional_data = htons(~(result->mapt_cfg.l4csum));
    }
    /* DS */
    else
    {
        struct iphdr *ipv4Hdr_p = (struct iphdr *)p_buffer;
        /* Build the IPv4 Header */
        ipv4Hdr_p->version = 4;
        ipv4Hdr_p->ihl = 5;
        ipv4Hdr_p->tos = result->mapt_cfg.tos_tc;
        ipv4Hdr_p->tot_len = 0;
        ipv4Hdr_p->id = 0;
        ipv4Hdr_p->ttl = 0;
        ipv4Hdr_p->frag_off = result->is_df ? htons(IP_DF) : 0;
        ipv4Hdr_p->protocol = result->mapt_cfg.proto;
        ipv4Hdr_p->check = result->mapt_cfg.l3csum;
        ipv4Hdr_p->saddr = result->mapt_cfg.src_ip.addr.ipv4;
        ipv4Hdr_p->daddr = result->mapt_cfg.dst_ip.addr.ipv4;
        p_ctx_ext->data_length += sizeof(struct iphdr);
        p_buffer += sizeof(struct iphdr);

        port = (uint16_t *)p_buffer;
        *port = result->mapt_cfg.src_port;
        *(port + 1) = result->mapt_cfg.dst_port;
        p_ctx_ext->data_length += sizeof(uint32_t); /* 2 ports */
        p_buffer += sizeof(uint32_t);

        /* add L4 checksum */
        p_ctx_ext->optional_data = htons(~(result->mapt_cfg.l4csum));
    }

    p_ctx_ext->flags = 0;

#ifdef FIRMWARE_LITTLE_ENDIAN
    SWAPBYTES(p_ctx_ext->data, RDD_FLOW_CACHE_CONTEXT_EXTENSION_ENTRY_DATA_NUMBER);
#endif
    
    memcpy(ctx_ext, &entry, sizeof(natc_ext_ctx_result_entry_t));

#ifdef FIRMWARE_LITTLE_ENDIAN
    SWAPBYTES(ctx_ext, sizeof(natc_ext_ctx_result_entry_t));
#endif
}

void ip_class_prepare_nat_66_ctx_ext(rdpa_ip_flow_result_t *result, uint8_t *ctx_ext)
{
    natc_ext_ctx_result_entry_t entry = {};
    FLOW_CACHE_CONTEXT_EXTENSION_ENTRY_STRUCT *p_ctx_ext = (FLOW_CACHE_CONTEXT_EXTENSION_ENTRY_STRUCT *)&(entry.flow_cache_context);

    uint8_t *p_buffer = p_ctx_ext->data;
    memcpy(p_buffer, (uint8_t *)&(result->nat_ip.addr.ipv6), sizeof(bdmf_ipv6_t));

#ifdef FIRMWARE_LITTLE_ENDIAN
    SWAPBYTES(p_ctx_ext->data, RDD_FLOW_CACHE_CONTEXT_EXTENSION_ENTRY_DATA_NUMBER);
#endif
    
    memcpy(ctx_ext, &entry, sizeof(natc_ext_ctx_result_entry_t));

#ifdef FIRMWARE_LITTLE_ENDIAN
    SWAPBYTES(ctx_ext, sizeof(natc_ext_ctx_result_entry_t));
#endif
}
