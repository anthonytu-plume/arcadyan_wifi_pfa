/*
* <:copyright-BRCM:2019:proprietary:standard
*
*    Copyright (c) 2019 Broadcom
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

#include <rdpa_api.h>
#include "rdpa_mcast_basic.h"
#include "rdpa_mcast_common.h"
#include "rdpa_int.h"
#include "rdd_iptv.h"
#include "rdp_drv_hash.h"
#include "rdp_drv_natc.h"
#include "rdd_natc.h"
#include "rdpa_port_int.h"

extern uint32_t rdpa_is_lookup_method_has_vid(void);

/*******************/
/* Mcast Whitelist */
/*******************/

/* IC CTX and cntr_id are applicable for legacy mode only. With mcast learning mode, values are ignored */
int __rdpa_mcast_common_channel_hash_add(rdd_iptv_entry_t *rdd_iptv_entry, uint32_t *channel_index, uint8_t *ic_ctx,
    uint32_t cntr_id)
{
    IPTV_HASH_LKP_ENTRY_STRUCT hash_key = {};
    IPTV_HASH_RESULT_ENTRY_STRUCT hash_ctx = {};
    hash_result_t hash_res = {};
    uint32_t ctx_idx, head_ctx_idx;
#if (CHIP_VER < RDP_GEN_100)
    uint16_t key_idx = 0;
#else
    uint32_t key_idx = 0;
#endif
    /* We re-use the old APIs which support the legacy mode */
    int rc;

    /* lookup destination ip / mac in hash */
    rdd_iptv_hash_key_entry_compose(&rdd_iptv_entry->rdd_key, &hash_key);
#if (CHIP_VER < RDP_GEN_100)
    rc = drv_hash_find(HASH_TABLE_IPTV, (uint8_t *)&hash_key, &hash_res);
#else
    rc = drv_hash_rule_find(HASH_TABLE_IPTV, (uint8_t *)&hash_key, &hash_res);
#endif
    if (rc)
        goto exit;

    /* check if first entry in linked list */
    if (hash_res.match == HASH_LKP_MISS)
    {
        /* add entry to DDR */
        rc = rdd_iptv_result_entry_add(rdd_iptv_entry, ic_ctx, NULL, cntr_id, &ctx_idx);
        head_ctx_idx = ctx_idx;
        if (rc)
            goto exit;

        WMB();
        /* add hash key + result */
        rdd_iptv_hash_result_entry_compose(ctx_idx, &hash_ctx);
#if (CHIP_VER < RDP_GEN_100)
        rc = drv_hash_rule_add(HASH_TABLE_IPTV, (uint8_t *)&hash_key, NULL, (uint8_t *)&hash_ctx, &key_idx);
#else
        rc = drv_hash_rule_add(HASH_TABLE_IPTV, (uint8_t *)&hash_key,
            (uint8_t *)&hash_ctx, sizeof(hash_ctx), &key_idx);
#endif
        if (rc)
        {
            rdd_iptv_result_entry_delete(ctx_idx, &head_ctx_idx, NULL);
            goto exit;
        }
    }
    else
    {
#if (CHIP_VER < RDP_GEN_100)
        bdmf_boolean skp;
        uint8_t cfg;

        key_idx = hash_res.match_index;
        rc = drv_hash_get_context(hash_res.match_index, HASH_TABLE_IPTV, NULL, (uint8_t *)&hash_ctx, &skp, &cfg);
#else
        key_idx = hash_res.match_idx;
        rc = drv_hash_rule_direct_context_read(HASH_TABLE_IPTV, key_idx, (uint8_t *)&hash_ctx, sizeof(hash_ctx)); 
#endif
        rdd_iptv_hash_result_entry_decompose(hash_ctx, &head_ctx_idx);
        rc = rc ? rc : rdd_iptv_result_entry_add(rdd_iptv_entry, ic_ctx, &head_ctx_idx, cntr_id, &ctx_idx);
        if (rc)
            goto exit;

        WMB();
        /* added index is now the head of the linked list */
        if (head_ctx_idx == ctx_idx)
        {
            rdd_iptv_hash_result_entry_compose(ctx_idx, &hash_ctx);
#if (CHIP_VER < RDP_GEN_100)
            rc = drv_hash_modify_context(HASH_TABLE_IPTV, key_idx, NULL, (uint8_t *)&hash_ctx);
#else
            rc = drv_hash_rule_direct_context_write(HASH_TABLE_IPTV, key_idx, (uint8_t *)&hash_ctx, sizeof(hash_ctx)); 
#endif
        }
    }

exit:
    if (!rc)
    {
        *channel_index = IPTV_CHANNEL_INDEX_GET(key_idx, ctx_idx);
        RDD_BTRACE("** Added channel, Key index in HASH %d, Context index %d, result encoded index %d\n",
            key_idx, ctx_idx, *channel_index);
    }
    else
    {
        BDMF_TRACE_ERR("MCAST WHITELIST ADD FAILED: rc=%d hash_match=%d\n", rc, hash_res.match);
    }

    return rc;
}

int __rdpa_mcast_common_whitelist_channel_hash_get(uint32_t channel_index, rdd_iptv_entry_t *rdd_iptv_entry,
    uint8_t *ic_ctx)
{
    int rc;
    IPTV_HASH_LKP_ENTRY_STRUCT hash_key = {};

    /* get dest ip / mac */
#if (CHIP_VER < RDP_GEN_100)
    rc = drv_hash_key_get(HASH_TABLE_IPTV, IPTV_KEY_INDEX_GET(channel_index), (uint8_t *)&hash_key);
#else
    rc = drv_hash_rule_direct_key_read(HASH_TABLE_IPTV, IPTV_KEY_INDEX_GET(channel_index), (uint8_t *)&hash_key);
#endif
    if (rc)
        return rc;

    rdd_iptv_hash_key_entry_decompose(hash_key, &rdd_iptv_entry->rdd_key);

     /* get src ip / mac and vid*/
    rc = rdd_iptv_result_entry_get(IPTV_CTX_INDEX_GET((uint32_t)channel_index), rdd_iptv_entry, ic_ctx);
    if (rc)
        return rc;

    return 0;
}

int __rdpa_mcast_common_channel_hash_del(bdmf_index channel_index, uint32_t *cntr_id)
{
    uint32_t head_ctx_idx, next_ctx_idx;
    IPTV_HASH_RESULT_ENTRY_STRUCT hash_ctx = {};
    bdmf_error_t rc;
#if (CHIP_VER < RDP_GEN_100)
    bdmf_boolean skp;
    uint8_t cfg;

    /* get head ctx index from hash */
    rc = drv_hash_get_context(IPTV_KEY_INDEX_GET(channel_index), HASH_TABLE_IPTV, NULL, (uint8_t *)&hash_ctx, &skp, &cfg);
#else
    rc = drv_hash_rule_direct_context_read(HASH_TABLE_IPTV, IPTV_KEY_INDEX_GET(channel_index),
        (uint8_t *)&hash_ctx, sizeof(hash_ctx));
#endif
    if (rc)
        return rc;
    rdd_iptv_hash_result_entry_decompose(hash_ctx, &head_ctx_idx);

    /* first element in the DDR ctx list need the update the hash result with the new head ctx idx */
    if (head_ctx_idx == IPTV_CTX_INDEX_GET(channel_index))
    {
        rc = rdd_iptv_result_entry_next_idx_get(IPTV_CTX_INDEX_GET(channel_index), &next_ctx_idx);
        if (rc)
            return rc;

        /* no more elements */
#if (CHIP_VER < RDP_GEN_100)
        if (next_ctx_idx == IPTV_CTX_ENTRY_IDX_NULL)
            rc = drv_hash_rule_remove_index(HASH_TABLE_IPTV, IPTV_KEY_INDEX_GET(channel_index));
        else
        {
            rdd_iptv_hash_result_entry_compose(next_ctx_idx, &hash_ctx);
            rc = drv_hash_modify_context(HASH_TABLE_IPTV, IPTV_KEY_INDEX_GET(channel_index), NULL, (uint8_t *)&hash_ctx);
        }
#else
        if (next_ctx_idx == IPTV_CTX_ENTRY_IDX_NULL)
            rc = drv_hash_rule_direct_delete(HASH_TABLE_IPTV, IPTV_KEY_INDEX_GET(channel_index));
        else
        {
            IPTV_HASH_LKP_ENTRY_STRUCT hash_key = {};
            rdd_iptv_hash_result_entry_compose(next_ctx_idx, &hash_ctx);
            rc = drv_hash_rule_direct_key_read(HASH_TABLE_IPTV, IPTV_KEY_INDEX_GET(channel_index), (uint8_t *)&hash_key);
            rc = rc ? rc : drv_hash_rule_modify(HASH_TABLE_IPTV, (uint8_t *)&hash_key,
                (uint8_t *)&hash_ctx, sizeof(hash_ctx));
        }
        WMB();
#endif
    }

    rc = rc ? rc : rdd_iptv_result_entry_delete(IPTV_CTX_INDEX_GET(channel_index), &head_ctx_idx, cntr_id);
    return rc;
}

int __rdpa_mcast_common_channel_hash_find(rdpa_iptv_channel_key_t *key, uint32_t *index)
{
    IPTV_HASH_LKP_ENTRY_STRUCT hash_key = {}; 
    IPTV_HASH_RESULT_ENTRY_STRUCT hash_ctx = {};
    uint32_t ctx_idx = 0;
    uint32_t head_ctx_idx = 0;
    hash_result_t hash_res = {};
    bdmf_error_t rc;
#if (CHIP_VER < RDP_GEN_100)
    bdmf_boolean skp;
    uint8_t cfg;
#endif
    rdd_hash_channel_key_t rdd_iptv_channel_key = {};

    memcpy(&rdd_iptv_channel_key.mcast_group, &key->mcast_group, sizeof(rdd_iptv_channel_key.mcast_group));
    rdd_iptv_channel_key.vid = key->vid;
#if (defined(BCM_DSL_XRDP) || defined(RDP_UFC))
    rdd_iptv_channel_key.inner_vid = key->inner_vid;
    rdd_iptv_channel_key.num_vlan_tags = key->num_vlan_tags;
#endif
    /* lookup destination ip / mac in hash */
    rdd_iptv_hash_key_entry_compose(&rdd_iptv_channel_key, &hash_key);
#if (CHIP_VER < RDP_GEN_100)
    rc = drv_hash_find(HASH_TABLE_IPTV, (uint8_t *)&hash_key, &hash_res);
#else
    rc = drv_hash_rule_find(HASH_TABLE_IPTV, (uint8_t *)&hash_key, &hash_res);
#endif
    if (rc)
        return rc;

    if (hash_res.match == HASH_LKP_MISS)
        return BDMF_ERR_NOENT;

    /* extract rdd iptv ctx index from hash result */
#if (CHIP_VER < RDP_GEN_100)
    rc = drv_hash_get_context(hash_res.match_index, HASH_TABLE_IPTV, NULL, (uint8_t *)&hash_ctx, &skp, &cfg);
#else
    rc = drv_hash_rule_direct_context_read(HASH_TABLE_IPTV, hash_res.match_idx, (uint8_t *)&hash_ctx, sizeof(hash_ctx));
#endif
    rdd_iptv_hash_result_entry_decompose(hash_ctx, &head_ctx_idx);
    if (rc)
        return rc;

    /* further lookup source ip and / or vid */
    rc = rdd_iptv_result_entry_find(&rdd_iptv_channel_key, head_ctx_idx, &ctx_idx);
    if (rc != BDMF_ERR_NOENT)
#if (CHIP_VER < RDP_GEN_100)
        *index = IPTV_CHANNEL_INDEX_GET(hash_res.match_index, ctx_idx);
#else
        *index = IPTV_CHANNEL_INDEX_GET(hash_res.match_idx, ctx_idx);
#endif

    return rc;
}

int rdpa_mcast_common_whitelist_channel_add(rdpa_iptv_channel_key_t *key, bdmf_index *channel_index)
{
    /* We re-use the old APIs which support the legacy mode */
    rdd_iptv_entry_t rdd_iptv_entry = {};
    uint32_t _channel_index;
    int rc;

    if (!rdpa_is_lookup_method_has_vid())
    {
        key->vid = ANY_VID;
    }

    memcpy(&rdd_iptv_entry.rdd_key.mcast_group, &key->mcast_group, sizeof(rdpa_mcast_group_t));
    rdd_iptv_entry.rdd_key.vid = key->vid;
#if defined(CONFIG_RUNNER_IPTV_LKUP_KEY_INCLUDE_SRC_PORT)
    {
        if (key->port_ingress_obj)
        {
            port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(key->port_ingress_obj);
            rdd_iptv_entry.rdd_key.rdd_vport = PORT_OBJECT_VPORT_GET(port);
        }
    }
#endif
#if defined(BCM_DSL_XRDP) || defined(RDP_UFC)
    rdd_iptv_entry.rdd_key.inner_vid = key->inner_vid;
    rdd_iptv_entry.rdd_key.num_vlan_tags = key->num_vlan_tags;
#endif

    /* Look for existing. If doesn't exist, add new, else update. */
    rc = rdpa_mcast_common_whitelist_channel_index_find(key, channel_index);
    if (rc && rc != BDMF_ERR_NOENT)
        return rc;

    if (rc == BDMF_ERR_NOENT) /* Not found, add new channel to hash */
    {
        rc = __rdpa_mcast_common_channel_hash_add(&rdd_iptv_entry, &_channel_index, NULL, 0);
        if (!rc)
        {
            BDMF_TRACE_INFO("Added channel key, channel_index: %d\n", _channel_index);
            *channel_index = _channel_index;
            dump_mcast_key(key, 0, bdmf_trace_level_debug);
        }
        else
        {
            BDMF_TRACE_INFO("Failed to add channel key, rc = %d\n", rc);
            dump_mcast_key(key, 0, bdmf_trace_level_error);
        }
    }
    else
    {
        BDMF_TRACE_INFO("channel_index already exists %d\n", (uint32_t)*channel_index);
        rc = BDMF_ERR_ALREADY;
    }

    return rc;
}

int rdpa_mcast_common_whitelist_channel_del(bdmf_index channel_index)
{
    return __rdpa_mcast_common_channel_hash_del((uint32_t)channel_index, NULL);
}
   
int rdpa_mcast_common_whitelist_channel_index_find(rdpa_iptv_channel_key_t *key, bdmf_index *channel_index)
{
    uint32_t _channel_index = 0;
    int rc;

    rc = __rdpa_mcast_common_channel_hash_find(key, &_channel_index);
    if (rc)
        return BDMF_ERR_NOENT;

    if (channel_index)
        *channel_index = _channel_index;

    return 0;
}

int rdpa_mcast_common_whitelist_channel_get(uint32_t channel_index, rdpa_iptv_channel_key_t *key)
{
    /* We re-use the old APIs which support the legacy mode */
    rdd_iptv_entry_t rdd_iptv_entry = {};
    int rc;

    rc = __rdpa_mcast_common_whitelist_channel_hash_get(channel_index, &rdd_iptv_entry, NULL);
    if (rc)
        return rc;
   
    if (key)
    {
        memcpy(&key->mcast_group, &rdd_iptv_entry.rdd_key.mcast_group, sizeof(rdpa_mcast_group_t));
        key->vid = rdd_iptv_entry.rdd_key.vid;
#if defined(CONFIG_RUNNER_IPTV_LKUP_KEY_INCLUDE_SRC_PORT)
        key->port_ingress_obj = _port_obj_get_by_vport(rdd_iptv_entry.rdd_key.rdd_vport);
#endif
#if defined(BCM_DSL_XRDP) || defined(RDP_UFC)
        key->inner_vid = rdd_iptv_entry.rdd_key.inner_vid;
        key->num_vlan_tags = rdd_iptv_entry.rdd_key.num_vlan_tags;
#endif
    }

    return 0;
}

/*****************************************************************************************************************/
/* Mcast Flows                                                                                                   */
/*****************************************************************************************************************/
int _rdpa_mcast_common_rdd_flow_key_compose(rdpa_fc_mcast_flow_key_t *key, uint8_t *key_buf)
{
    NAT_CACHE_MC_LKP_ENTRY_STRUCT lkp_entr = {};
    bdmf_error_t rc = BDMF_ERR_OK;
    port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(key->port_ingress_obj);
    uint8_t egress_vport;

    if (key->key.mcast_group.l3.src_ip.family == bdmf_ip_family_ipv4)
    {
        lkp_entr.src_ip = key->key.mcast_group.l3.src_ip.addr.ipv4;
#if CHIP_VER < RDP_GEN_60
        lkp_entr.src_ip_msb = key->key.mcast_group.l3.src_ip.addr.ipv4 >> 31;
#endif
    }
    else
    {
        uint32_t ipv6_src_ip_crc;

        rdd_crc_ipv6_addr_calc(&key->key.mcast_group.l3.src_ip, &ipv6_src_ip_crc);
        lkp_entr.src_ip = ipv6_src_ip_crc;
#if CHIP_VER < RDP_GEN_60
        lkp_entr.src_ip_msb = ipv6_src_ip_crc >> 31;
#endif       
    }

    lkp_entr.client_idx = key->entry_idx;

    if (key->key.mcast_group.l3.gr_ip.family == bdmf_ip_family_ipv4)
    {
        lkp_entr.dst_ip = key->key.mcast_group.l3.gr_ip.addr.ipv4;
        lkp_entr.is_ipv6 = 0;
    }
    else
    {
        uint32_t ipv6_dst_ip_crc;
        rdd_crc_ipv6_addr_calc(&key->key.mcast_group.l3.gr_ip, &ipv6_dst_ip_crc);
        lkp_entr.dst_ip = ipv6_dst_ip_crc;
        lkp_entr.is_ipv6 = 1;
    }

    lkp_entr.vlans_etype_crc = rdd_prepare_vlans_crc(key);

    lkp_entr.valid = 1;
    lkp_entr.num_of_vlans = key->num_vlan_tags;
    rdd_ag_processing_vport_to_lookup_port_mapping_table_get(PORT_OBJECT_VPORT_GET(port), &egress_vport);
    lkp_entr.rx_vport = egress_vport;
    lkp_entr.tos = key->tos;

    RDD_BTRACE("mcast lkp 0x%X 0x%X 0x%X 0x%X\n", lkp_entr.word_32[0], lkp_entr.word_32[1], lkp_entr.word_32[2],
        lkp_entr.word_32[3]);
    _rdd_trace_multicast_flow_key(&lkp_entr);

    memcpy(key_buf, &lkp_entr, sizeof(NAT_CACHE_MC_LKP_ENTRY_STRUCT));
#ifdef FIRMWARE_LITTLE_ENDIAN
    SWAPBYTES(key_buf, sizeof(NAT_CACHE_L3_LKP_ENTRY_STRUCT));
#endif

    if (rc)
        BDMF_TRACE_RET(BDMF_ERR_PERM, "Generating mcast flow key entry failed, error %d\n", rc);
    return 0;
}

#define mcast_flows_indexes_dump(pool) _mcast_flows_indexes_dump(__FUNCTION__, __LINE__, pool)
static void _mcast_flows_indexes_dump(const char *func, int line, rdpa_flow_idx_pool_t *pool)
{
    bdmf_index idx_in_use = BDMF_INDEX_UNASSIGNED;
    uint32_t rdpa_flow_idx = 0;
    uint32_t rdpa_flow_id = 0;
    uint32_t rdd_flow_id = 0;
    int rc;

    if (bdmf_global_trace_level < bdmf_trace_level_debug)
        return;

    while (rdpa_flow_get_next(pool, &idx_in_use, RDPA_FLOW_MC) == 0)
    {
        rdpa_flow_idx = idx_in_use;
        rc = rdpa_flow_get_ids(pool, rdpa_flow_idx, &rdpa_flow_id, &rdd_flow_id, RDPA_FLOW_MC);
        if (!rc)
        {
            bdmf_trace("%d => ", (int)rdd_flow_id);
        }
    }
    bdmf_trace("\n");
}

static int rdpa_mcast_common_flow_index_set(uint32_t rdd_entry_index, uint8_t natc_tbl_idx, rdpa_flow_idx_pool_t *pool,
    bdmf_index *index)
{
    uint32_t rdpa_flow_idx, rdpa_natc_flow_idx, rdpa_flow_id;

    rdpa_natc_flow_idx = build_rdd_flow_id_for_natc(rdd_entry_index, natc_tbl_idx, NATC_MCAST);
    rdpa_flow_id = rdpa_build_flow_id(rdpa_natc_flow_idx, RDPA_FLOW_MC);

    /* Flow added, allocate entry in pool */
    if (rdpa_flow_idx_pool_get_index(pool, &rdpa_flow_idx))
        return BDMF_ERR_NORES;

    if (rdpa_flow_idx_pool_set_id(pool, rdpa_flow_idx, rdpa_flow_id))
    {
        rdpa_flow_idx_pool_return_index(pool, rdpa_flow_idx);
        return BDMF_ERR_NORES;
    }

    *index = rdpa_flow_idx;
    return 0;
}

int _rdpa_mcast_common_flow_add_to_natc(uint8_t natc_tbl_idx, rdpa_flow_idx_pool_t *pool,
    uint8_t *keyword, uint8_t *keyword_with_len, uint8_t *result, bdmf_index *index)
{
    int rc;
    uint32_t natc_entry_index;

    if (rdpa_flow_idx_pool_num_idx_in_use(pool) >= MCAST_DEFS_MAX_FLOWS_IN_TOTAL)
        BDMF_TRACE_RET(BDMF_ERR_NORES, "Too many connections\n");

    rc = drv_natc_key_result_entry_var_size_ctx_add(NATC_MCAST, natc_tbl_idx, keyword, keyword_with_len, 
                                                    result, &natc_entry_index);
    if (rc)
        BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "Adding connection to nat cache failed, err %d\n", rc);

    rc = rdpa_mcast_common_flow_index_set(natc_entry_index, natc_tbl_idx, pool, index);
    if (rc)
    {
        drv_natc_entry_delete(NATC_MCAST, natc_tbl_idx, natc_entry_index, 1);
        BDMF_TRACE_RET(BDMF_ERR_NORES, "Failed to allocate flow index, err %d\n", rc);
    }

    mcast_flows_indexes_dump(pool);
    return 0;
}

static int _rdpa_mcast_common_flow_data_get_from_natc(bdmf_index bdmf_idx, rdpa_flow_idx_pool_t *pool,
    uint8_t *key_buf, uint8_t *result, natc_flow_id_t *natc_flow_id)
{
    int rc;
    uint32_t rdpa_flow_idx = (uint32_t)bdmf_idx, rdpa_flow_id, rdd_flow_id;
    natc_flow_id_t _natc_flow_id;

    if (rdpa_flow_get_ids(pool, rdpa_flow_idx, &rdpa_flow_id, &rdd_flow_id, RDPA_FLOW_MC))
    {
        BDMF_TRACE_RET(BDMF_ERR_NOENT, "Failed to find flow id %d in the pool\n", rdpa_flow_idx);
    }
    /* rdd_flow_id is _natc_flow_id */
    _natc_flow_id.word = rdd_flow_id;
    if (key_buf)
    {
        bdmf_boolean valid;

        rc = drv_natc_key_entry_get(_natc_flow_id.natc_id, _natc_flow_id.tbl_idx, _natc_flow_id.natc_flow_idx, &valid, key_buf);
        if (rc)
        {
            BDMF_TRACE_RET(rc, "Failed to get key of natc entry rdpa %d, natc_tbl_idx %d, rdd %d\n",
                rdpa_flow_idx, _natc_flow_id.tbl_idx, _natc_flow_id.natc_flow_idx);
        }
    }
    if (result)
    {
        rc = drv_natc_result_entry_get(_natc_flow_id.natc_id, _natc_flow_id.tbl_idx, _natc_flow_id.natc_flow_idx, result);
        if (rc)
        {
            BDMF_TRACE_RET(rc, "Failed to get result of natc entry rdpa %d, natc_tbl_idx %d, rdd %d\n", rdpa_flow_idx,
                _natc_flow_id.tbl_idx, _natc_flow_id.natc_flow_idx);
        }
    }
    if (natc_flow_id)
        natc_flow_id->word = _natc_flow_id.word;
    return 0;
}

static int _rdpa_mcast_common_master_flow_natc_ctx_compose(rdpa_fc_mcast_flow_t *info, uint8_t *result)
{
    bdmf_number policer_idx = BDMF_INDEX_UNASSIGNED;
    int rc;

    /* check if it the master key */
#if defined(POLICER_SUPPORT)
    if (info->result.policer_obj)
    {
        rc = rdpa_policer_index_get(info->result.policer_obj, &policer_idx);
        if (rc)
            BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "Cannot find policer\n");

        policer_idx = policer_hw_index_get(policer_idx);
        if (policer_idx < 0 || policer_idx >= RDD_POLICER_PARAMS_TABLE_SIZE)
            BDMF_TRACE_RET(BDMF_ERR_RANGE, "Invalid policer hardware index %d\n", (int)policer_idx);
    }
#endif
#if defined(BCM_PON_XRDP) && !defined(RDP_UFC) /* XXX: temporary */
    if (info->result.action_vec & (1 << rdpa_fc_act_service_q))
    {
        int svcq_index = egress_tm_svcq_queue_index_get(info->result.service_q_id);
        if (svcq_index == BDMF_INDEX_UNASSIGNED)
        {
            BDMF_TRACE_RET(BDMF_ERR_PARM, "Failed to assign service queue(%d) to mcast master flow\n", (int)info->result.service_q_id);
        }
        info->result.service_q_id = svcq_index;
    }
#endif

    rc = rdd_mcast_master_flow_ctx_compose(info, result, policer_idx);
    if (rc)
        BDMF_TRACE_RET(rc, "Failed to create master flow context\n");

    return 0;
}

int rdpa_mcast_common_master_flow_add(rdpa_fc_mcast_flow_t *info, bdmf_index *index, uint8_t natc_tbl_idx,
    rdpa_flow_idx_pool_t *pool)
{
    int rc;
    uint8_t keyword[NATC_MAX_ENTRY_LEN] = {}, result[NATC_MAX_ENTRY_LEN] = {};
    uint8_t keyword_with_ctx_len[NATC_MAX_ENTRY_LEN];

    if (rdpa_flow_idx_pool_num_idx_in_use(pool) >= MCAST_DEFS_MAX_FLOWS_IN_TOTAL)
        BDMF_TRACE_RET(BDMF_ERR_NORES, "Too many connections\n");

    rc = _rdpa_mcast_common_rdd_flow_key_compose(&info->key, keyword);
    if (rc)
        return rc;

    rc = _rdpa_mcast_common_master_flow_natc_ctx_compose(info, result);
    if (rc)
        return rc;


#if defined(USE_NATC_VAR_CONTEXT_LEN)
    /* TODO: Check how to abstract, in next phase of changes */
    memcpy(keyword_with_ctx_len, keyword, sizeof(keyword_with_ctx_len));

    /* compute for the DDR context size and make it 8 byte's multiple, zero-based.
     * Set the value to the least significant nibble of the key. */
    keyword_with_ctx_len[NAT_CACHE_LKP_ENTRY_VAR_SIZE_CTX_VAR_SIZE_CTX_OFFSET] |=
        ((RDD_DDR_CONTEXT_SIZE_ADJUST(sizeof(MASTER_MC_FLOW_CACHE_CONTEXT_ENTRY_STRUCT)) + 7) >> 3) - 1;
#else
    /* TODO: This memcpy and variable allocation could be avoid if these two variable
       don't need different memory location in drv_natc_key_result_entry_var_size_ctx_add()
       for platforms without variable context len support */
    memcpy(keyword_with_ctx_len, keyword, sizeof(keyword_with_ctx_len));
#endif

    return _rdpa_mcast_common_flow_add_to_natc(natc_tbl_idx, pool, keyword, keyword_with_ctx_len, result, index);
}

/**************************************************************************************************
 * rdpa_mcast_common_flow_delete - delete mcast flow from natc
 * Algorithm:
 *     1.  if flow is not master (channel != 0 )
 *         1.1 delete flow from the natc
 *     2.  if flow is master (channel == 0 )
 *         2.1 Verify that all client flows are deleted
 *         2.2 delete master flow from the natc
 * ************************************************************************************************/
int rdpa_mcast_common_flow_delete(bdmf_index index, rdpa_flow_idx_pool_t *pool, int *is_master)
{
    int rc;
    uint8_t keyword[NATC_MAX_ENTRY_LEN] = {}, result[NATC_MAX_ENTRY_LEN] = {};
    NAT_CACHE_MC_LKP_ENTRY_STRUCT *key_lkup;
    int i;
    MASTER_MC_FLOW_CACHE_CONTEXT_ENTRY_STRUCT *master_ctx;
    natc_flow_id_t natc_flow_id;

    rc = _rdpa_mcast_common_flow_data_get_from_natc(index, pool, keyword, result, &natc_flow_id);
    if (rc)
        return rc;

#ifdef FIRMWARE_LITTLE_ENDIAN
    /* Swap everything back to host order */
    SWAPBYTES(((uint8_t *)keyword), sizeof(NAT_CACHE_MC_LKP_ENTRY_STRUCT));
#endif
    
    key_lkup = (NAT_CACHE_MC_LKP_ENTRY_STRUCT *)keyword;

    if (key_lkup->client_idx == 0) /* master case */
    {
#ifdef FIRMWARE_LITTLE_ENDIAN
        /* Swap everything back to host order */
        SWAPBYTES(((uint8_t *)result), sizeof(MASTER_MC_FLOW_CACHE_CONTEXT_ENTRY_STRUCT));
#endif
        master_ctx = (MASTER_MC_FLOW_CACHE_CONTEXT_ENTRY_STRUCT *)result;
        for (i = 0; i < RDD_MASTER_MC_FLOW_CACHE_CONTEXT_ENTRY_CLIENT_IDX_VECTOR_NUMBER; i++)
        {
            if (master_ctx->client_idx_vector[i])
            {
                BDMF_TRACE_RET(BDMF_ERR_INVALID_OP,
                    "cannot delete master flow there is channels in natc: client_idx_vector[%d] = %d\n",
                    i, master_ctx->client_idx_vector[i]);
            }
        }

        *is_master = 1;
    }
    else
    {
        *is_master = 0;
    }

    rc = drv_natc_entry_delete(NATC_MCAST, natc_flow_id.tbl_idx, natc_flow_id.natc_flow_idx, 1);
    if (rc)
        return rc;
    rdpa_flow_idx_pool_return_index(pool, (uint32_t)index);

    return rc;
}

int rdpa_mcast_common_master_flow_write(rdpa_fc_mcast_flow_t *info, bdmf_index index, uint8_t natc_tbl_idx,
    rdpa_flow_idx_pool_t *pool)
{
    int rc;
    uint8_t result[NATC_MAX_ENTRY_LEN] = {};
    natc_flow_id_t natc_flow_id;

    rc = _rdpa_mcast_common_flow_data_get_from_natc(index, pool, NULL, NULL, &natc_flow_id);
    if (rc)
        return rc;

    rc = _rdpa_mcast_common_master_flow_natc_ctx_compose(info, result);
    if (rc)
        return rc;

    rc = drv_natc_result_entry_modify(NATC_MCAST, natc_flow_id.tbl_idx, natc_flow_id.natc_flow_idx, result);
    if (rc)
    {
        BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "Modifying master flow (ID = %d[%d]) failed, error %d\n", (uint32_t)index,
            natc_flow_id.natc_flow_idx, rc);
    }
    return 0;
}

static void _rdpa_mcast_flow_decompose_key(rdpa_fc_mcast_flow_t *info, uint8_t *keyword)
{
    NAT_CACHE_MC_LKP_ENTRY_STRUCT *lkp_entr;
#ifdef FIRMWARE_LITTLE_ENDIAN
    SWAPBYTES(keyword, sizeof(NAT_CACHE_MC_LKP_ENTRY_STRUCT));
#endif
    lkp_entr = (NAT_CACHE_MC_LKP_ENTRY_STRUCT *)keyword;

    memset(info, 0, sizeof(rdpa_fc_mcast_flow_t));

    info->key.entry_idx = lkp_entr->client_idx;
    info->key.key.mcast_group.l3.gr_ip.addr.ipv4 = lkp_entr->dst_ip;

#if CHIP_VER >= RDP_GEN_60
    info->key.key.mcast_group.l3.src_ip.addr.ipv4 = lkp_entr->src_ip;
#else
    info->key.key.mcast_group.l3.src_ip.addr.ipv4 = lkp_entr->src_ip + (lkp_entr->src_ip_msb << 31);
#endif

    info->key.key.mcast_group.l3.gr_ip.family = lkp_entr->is_ipv6 ? bdmf_ip_family_ipv6 :  bdmf_ip_family_ipv4;
    info->key.num_vlan_tags = lkp_entr->num_of_vlans;
    info->key.port_ingress_obj = _port_obj_get_by_vport(lkp_entr->rx_vport);
    info->key.tos = lkp_entr->tos;
}

int rdpa_mcast_common_flow_read(bdmf_index bdmf_idx, rdpa_flow_idx_pool_t *pool, rdpa_fc_mcast_flow_t *info)
{
    uint8_t keyword[NATC_MAX_ENTRY_LEN] = {}, result[NATC_MAX_ENTRY_LEN] = {};
    bdmf_number hw_policer_idx = BDMF_INDEX_UNASSIGNED;
    int rc;

    rc = _rdpa_mcast_common_flow_data_get_from_natc(bdmf_idx, pool, keyword, result, NULL);
    if (rc)
        return rc;

    _rdpa_mcast_flow_decompose_key(info, keyword);
    
#ifdef FIRMWARE_LITTLE_ENDIAN
    SWAPBYTES(result, sizeof(master_mc_flow_cache_context_t));
#endif

    if (info->key.entry_idx == 0) /* master */
    {
        rdd_mcast_decompose_master(result, info, &hw_policer_idx);
    }
    else
    {
#if defined(BCM_PON_XRDP) && !defined(RDP_UFC)
        rc = rdpa_mcast_client_flow_ctx_read(result, info);
#else
        /* Intentionally not use _dsl_client */
        rdd_mcast_decompose_client(result, info);
#endif
    }
    rc = 0;
    if (info->key.entry_idx == 0)
    {
#if defined(POLICER_SUPPORT)
        if (hw_policer_idx != BDMF_INDEX_UNASSIGNED)
        {
            bdmf_number key;
            bdmf_object_handle policer;
            rc = policer_sw_key_get(hw_policer_idx, &key);
            rc = rc ? rc : rdpa_policer_get(key, &policer);
            if (rc)
            {
                BDMF_TRACE_ERR("Cannot find policer %lld , error: %d\n", (long long)hw_policer_idx, rc);
                info->result.policer_obj = NULL;
            }
            else
            {
                bdmf_put(policer);
                info->result.policer_obj = policer;
            }
        }
#endif

#if defined(BCM_PON_XRDP) && !defined(RDP_UFC)
        if (info->result.action_vec & rdpa_fc_action_service_q)
        {
            info->result.service_q_id = egress_tm_svcq_queue_id_get(info->result.service_q_id);
        }
#endif
    }

    return rc;
}

int rdpa_mcast_common_flow_get_next(rdpa_flow_idx_pool_t *pool, bdmf_index *index)
{
    return rdpa_flow_get_next(pool, index, RDPA_FLOW_MC);
}

int rdpa_mcast_common_flow_find(rdpa_flow_idx_pool_t *pool, rdpa_fc_mcast_flow_t *info, uint8_t natc_tbl_idx,
    bdmf_index *index)
{
    int rc;
    uint8_t keyword[NATC_MAX_ENTRY_LEN] = {};
    uint32_t hash_index, natc_flow_idx, rdpa_flow_idx, rdpa_flow_id, rdd_flow_id;
    natc_flow_id_t natc_flow_id;

    rc = _rdpa_mcast_common_rdd_flow_key_compose(&info->key, keyword);
    if (rc)
        BDMF_TRACE_RET(BDMF_ERR_PERM, "Generating Mcast flow key entry failed, error %d\n", rc);

    rc = drv_natc_key_idx_get(NATC_MCAST, natc_tbl_idx, keyword, &hash_index, &natc_flow_idx);
    if (rc != BDMF_ERR_ALREADY)
    {
        rc = BDMF_INDEX_UNASSIGNED;
        *index = (bdmf_index)(-1);
        goto exit;
    }

    natc_flow_id.word =  build_rdd_flow_id_for_natc(natc_flow_idx, natc_tbl_idx, NATC_MCAST);
    /* natc_flow_id is rdd_flow_id */
    rdd_flow_id = natc_flow_id.word;

    rdpa_flow_id = rdpa_build_flow_id(rdd_flow_id, RDPA_FLOW_MC);
    if (rdpa_flow_idx_pool_reverse_get_index(pool, &rdpa_flow_idx, rdpa_flow_id))
    {
        BDMF_TRACE_ERR("Failed to find rdpa_flow_idx for rdd_flow_id %u\n", rdd_flow_id);
        rc = BDMF_ERR_NOENT;
    }
    else
    {
        rc = BDMF_ERR_OK;
    }

    *index = rdpa_flow_idx;

exit:
    return rc;
}

int rdpa_mcast_common_flow_stat_read(rdpa_flow_idx_pool_t *pool, bdmf_index index, rdpa_stat_t *stat)
{
    uint32_t rdpa_flow_idx = (uint32_t)index;
    uint32_t rdpa_flow_id, rdd_flow_id;
    uint64_t hit_count = 0, byte_count = 0;
    natc_flow_id_t natc_flow_id;
    int rc = 0;

    if (rdpa_flow_get_ids(pool, rdpa_flow_idx, &rdpa_flow_id, &rdd_flow_id, RDPA_FLOW_MC))
    {
        return BDMF_ERR_NOENT;
    }
    natc_flow_id.word = rdd_flow_id;

    /* if the entry is in the NAT cache, then the statistics is also kept there */
    rc = drv_natc_entry_counters_get(NATC_MCAST, natc_flow_id.tbl_idx, natc_flow_id.natc_flow_idx, &hit_count, &byte_count);
    if (rc)
        return rc;

    /* XXX: need to change interface to work with 64bit counters */
    stat->packets = (uint32_t)hit_count;
    stat->bytes = byte_count;
    return 0;
}

int rdpa_mcast_common_client_flow_add(rdpa_fc_mcast_flow_t *info, bdmf_index *index, uint8_t natc_tbl_idx,
    rdpa_flow_idx_pool_t *pool)
{
    int rc;
    uint8_t keyword[NATC_MAX_ENTRY_LEN] = {}, result[NATC_MAX_ENTRY_LEN] = {};
    uint8_t keyword_with_ctx_len[NATC_MAX_ENTRY_LEN];

    rc = _rdpa_mcast_common_rdd_flow_key_compose(&info->key, keyword);
    if (rc)
        return rc;

    rc = rdpa_mcast_client_flow_ctx_add(result, info);
    if (rc)
        return rc;

#if defined(USE_NATC_VAR_CONTEXT_LEN)
    /* TODO: Check how to abstract, in next phase of changes */
    memcpy(keyword_with_ctx_len, keyword, sizeof(keyword_with_ctx_len));

    /* compute for the DDR context size and make it 8 byte's multiple, zero-based.
     * Set the value to the least significant nibble of the key. */
    keyword_with_ctx_len[NAT_CACHE_LKP_ENTRY_VAR_SIZE_CTX_VAR_SIZE_CTX_OFFSET] |=
        ((RDD_DDR_CONTEXT_SIZE_ADJUST(offsetof(FC_UCAST_FLOW_CONTEXT_ENTRY_STRUCT, command_list)) +
          info->result.cmd_list_length + 7) >> 3) - 1;
#else
    /* TODO: This memcpy and variable allocation could be avoid if these two variable
       don't need different memory location in drv_natc_key_result_entry_var_size_ctx_add()
       for platforms without variable context len support */
    memcpy(keyword_with_ctx_len, keyword, sizeof(keyword_with_ctx_len));
#endif

    rc = _rdpa_mcast_common_flow_add_to_natc(natc_tbl_idx, pool, keyword, keyword_with_ctx_len, 
                                             result, index);
    if (rc)
    {
        BDMF_TRACE_ERR("Failed to add new client flow, err %d\n", rc);
        return rc;
    }

    return 0;
}

int rdpa_mcast_common_client_flow_write(rdpa_fc_mcast_flow_t *info, bdmf_index index, uint8_t natc_tbl_idx,
    rdpa_flow_idx_pool_t *pool)
{
    uint32_t rdpa_flow_idx = (uint32_t)index;
    uint32_t rdpa_flow_id;
    uint32_t rdd_flow_id;

    if (rdpa_flow_get_ids(pool, rdpa_flow_idx, &rdpa_flow_id, &rdd_flow_id, RDPA_FLOW_MC))
    {
        return BDMF_ERR_NOENT;
    }
    return rdpa_mcast_client_flow_ctx_write(rdd_flow_id, info);
}


void dump_mcast_key(const rdpa_iptv_channel_key_t *key, int is_l2, bdmf_trace_level_t level)
{
    if (bdmf_global_trace_level < level)
        return;
    if (is_l2)
    {
        int i;

        bdmf_trace("MAC:");
        for (i = 0; i < 6; i++)
            bdmf_trace("%02x%s", key->mcast_group.mac.b[i], i < 5 ? ":" : "");
        bdmf_trace("\n");
    }
    else
    {
        bdmf_trace("family IP: %s\n", key->mcast_group.l3.gr_ip.family == bdmf_ip_family_ipv6 ? "ipv6" : "ipv4");
        bdmf_trace("Group IP: %pI4\n", &key->mcast_group.l3.gr_ip.addr.ipv4);
        bdmf_trace("Source IP: %pI4\n", &key->mcast_group.l3.src_ip.addr.ipv4);
    }
    bdmf_trace("VID %d\n", key->vid);
}

