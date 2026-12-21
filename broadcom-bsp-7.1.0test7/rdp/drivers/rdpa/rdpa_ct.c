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

#ifdef CONFIG_RNR_HW_FIREWALL

#include "bdmf_dev.h"
#include "rdpa_api.h"
#include "rdpa_common.h"
#include "rdpa_int.h"
#include "rdpa_port_int.h"
#include "rdd_tuple_lkp.h"
#include "rdp_drv_natc.h"

#define RDPA_CT_MAX_ENTRIES     (64*1024)

typedef struct {
    uint32_t num_flows;              /**< Number of configured ct entries */
    rdpa_flow_idx_pool_t *flow_idx_pool_p;
    uint32_t num_ct_expect;          /**< Number of configured ct_expect entries */
    uint32_t miss_counter;
    uint32_t ratelimit_drop_counter;
    bdmf_boolean enable;             /**< Enable firewall */
    bdmf_boolean enable_ct_expect;      /**< Enable ct_expected lookup */
} ct_class_drv_priv_t;

typedef struct
{
    uint32_t natc_control;
    CT_LKP_FLOW_CONTEXT_ENTRY_STRUCT  ct_flow_ctx;
} natc_ct_result_entry_t;

static struct bdmf_object *ct_class_object;
static DEFINE_BDMF_FASTLOCK(ct_class_lock);


static int _is_field_visible(struct bdmf_object *mo, struct bdmf_attr *ad, const void *val,
                                              struct bdmf_aggr_type *aggr, struct bdmf_attr *field)
{
    return !(!strcmp(field->name, "vtag_num") ||
        !strcmp(field->name, "ingress_if") ||
        !strcmp(field->name, "lookup_port") ||
        !strcmp(field->name, "ctx_ext") ||
        !strcmp(field->name, "tos") ||
        !strcmp(field->name, "dir") ||
        !strcmp(field->name, "tcp_pure_ack"));
}

struct bdmf_aggr_type ct_entry_info_type = {
    .name = "ct_entry_info", .struct_name = "rdpa_ct_entry_info_t",
    .help = "CT entry",
    .size = sizeof(rdpa_ct_entry_info_t),
    .fields = (struct bdmf_attr[]) {
        { .name = "key", .help = "IP flow tuple", .type = bdmf_attr_aggregate,
            .ts.aggr_type_name = "ip_flow_key", .offset = offsetof(rdpa_ct_entry_info_t, key),
            .is_field_visible = _is_field_visible,
        },
        { .name = "policer_id", .help = "CT entry ctx policer_id", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ct_entry_info_t, policer_id),
            .flags = BDMF_ATTR_UNSIGNED,
        },
        { .name = "policer_en", .help = "CT entry ctx policer_en", .size = sizeof(uint8_t),
            .type = bdmf_attr_boolean, .offset = offsetof(rdpa_ct_entry_info_t, policer_en),
            .flags = BDMF_ATTR_UNSIGNED,
        },
        BDMF_ATTR_LAST
    }
};
DECLARE_BDMF_AGGREGATE_TYPE(ct_entry_info_type);

static int ct_class_attr_flow_get_next(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index *index)
{
    ct_class_drv_priv_t *ct_class = (ct_class_drv_priv_t *)bdmf_obj_data(mo);

    return rdpa_flow_get_next(ct_class->flow_idx_pool_p, index, RDPA_FLOW_TUPLE_L3);
}

static int natc_ct_connection_entry_get(uint32_t rdd_flow_id, rdpa_ct_entry_info_t *info)
{
    uint8_t keyword[NATC_MAX_ENTRY_LEN] = {}, result[NATC_MAX_ENTRY_LEN] = {};
    natc_ct_result_entry_t *result_entry;
    rdd_ctx_size ctx_size;
    bdmf_boolean valid = 0;
    bdmf_error_t rc;
    rdd_l3_flow_key_t rdd_key_entry = {};
    rdpa_ip_flow_key_t *nat_cache_lkp_entry = &info->key; 

    rc = drv_natc_key_entry_get(NATC_CT, NATC_TBL_IDX_CT, rdd_flow_id, &valid, keyword);
    if (!valid)
        rc = BDMF_ERR_NOENT;

    rc = rc ? rc : drv_natc_result_entry_get(NATC_CT, NATC_TBL_IDX_CT, rdd_flow_id, result);
    if (rc)
        return rc;

    rdd_ip_class_key_entry_decompose(&rdd_key_entry, NULL, keyword, &ctx_size);

    memcpy(&nat_cache_lkp_entry->src_ip, &rdd_key_entry.src_ip, sizeof(bdmf_ip_t));
    memcpy(&nat_cache_lkp_entry->dst_ip, &rdd_key_entry.dst_ip, sizeof(bdmf_ip_t));
    nat_cache_lkp_entry->prot = rdd_key_entry.prot;
    nat_cache_lkp_entry->src_port = rdd_key_entry.src_port;
    nat_cache_lkp_entry->dst_port = rdd_key_entry.dst_port;
    nat_cache_lkp_entry->tcp_pure_ack = rdd_key_entry.tcp_pure_ack;
    nat_cache_lkp_entry->is_ctx_ext = rdd_key_entry.is_ctx_ext;
    nat_cache_lkp_entry->port_ingress_obj = _port_obj_get_by_vport(rdd_key_entry.lookup_port);

    /* FIXME: This should be moved to RDD! */
    nat_cache_lkp_entry->dir = rdd_key_entry.dir;
    
    /* decompose ct_lkp_ctx */
#ifdef FIRMWARE_LITTLE_ENDIAN
    SWAPBYTES(result, sizeof(natc_ct_result_entry_t));
#endif
    result_entry = (natc_ct_result_entry_t *)result;   
    info->policer_id = result_entry->ct_flow_ctx.policer_id;
    info->policer_en = result_entry->ct_flow_ctx.policer_en;
    
    RDD_BTRACE("ct_lkp context: policer_id= %u, policer_en= %u\n", result_entry->ct_flow_ctx.policer_id, result_entry->ct_flow_ctx.policer_en);
 
    return 0;
}

static int _get_rdd_flow_id(ct_class_drv_priv_t *ct_class, uint32_t rdpa_flow_idx, uint32_t *rdd_flow_id)
{
    uint32_t rdpa_flow_id;

    if (rdpa_flow_get_ids(ct_class->flow_idx_pool_p, rdpa_flow_idx, &rdpa_flow_id, rdd_flow_id, RDPA_FLOW_TUPLE_L3))
    {
        return BDMF_ERR_NOENT;
    }

    return 0;
}

static int _read_flow(ct_class_drv_priv_t *ct_class, uint32_t rdpa_flow_idx, rdpa_ct_entry_info_t *info)
{
    uint32_t rdd_flow_id;
    int rc;

    rc = _get_rdd_flow_id(ct_class, rdpa_flow_idx, &rdd_flow_id);
    if (rc)
        return rc;

    memset(info, 0, sizeof(*info));

    return natc_ct_connection_entry_get(rdd_flow_id, info);
}

static int ct_class_attr_flow_read(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index bdmf_idx, void *val, uint32_t size)
{
    ct_class_drv_priv_t *ct_class = (ct_class_drv_priv_t *)bdmf_obj_data(mo);
    uint32_t rdpa_flow_idx = bdmf_idx;
    rdpa_ct_entry_info_t *info = val;

    return _read_flow(ct_class, rdpa_flow_idx, info);
}

/* Call under ct_class_lock */
static void _ct_expect_control(ct_class_drv_priv_t *ct_class, rdpa_ip_flow_key_t *tuple_entry, int is_add)
{
    int is_expect = 0;

    /* Check and enable 5-tuple lookup */
    RDD_SYSTEM_CONFIGURATION_ENTRY_CT_LOOKUP_ENABLED_WRITE_G(ct_class->num_flows > 0,
        RDD_SYSTEM_CONFIGURATION_ADDRESS_ARR, 0);

    /* Check and enable 3-tuple lookup */
    if (bdmf_ip_is_zero((const bdmf_ip_t *)&tuple_entry->src_ip) && tuple_entry->src_port == 0)
        is_expect = 1;

    if (!is_expect)
        return;

    if (is_add)
        ct_class->num_ct_expect++;
    else
        ct_class->num_ct_expect--;

    BDMF_TRACE_DBG("num_ct_expect: count %d, is_add %d\n", ct_class->num_ct_expect, is_add);

    RDD_SYSTEM_CONFIGURATION_ENTRY_CT_EXPECT_LOOKUP_ENABLED_WRITE_G(ct_class->num_ct_expect > 0,
        RDD_SYSTEM_CONFIGURATION_ADDRESS_ARR, 0);
}

static int ct_class_attr_flow_delete(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index)
{
    ct_class_drv_priv_t *ct_class = (ct_class_drv_priv_t *)bdmf_obj_data(mo);
    uint32_t rdpa_flow_idx = index;
    uint32_t rdd_flow_id;
    int rc;
    rdpa_ct_entry_info_t info;

    rc = _get_rdd_flow_id(ct_class, rdpa_flow_idx, &rdd_flow_id);
    if (rc)
        return rc;

    _read_flow(ct_class, rdpa_flow_idx, &info);

    rc = drv_natc_entry_delete(NATC_CT, NATC_TBL_IDX_CT, rdd_flow_id, 1);
    if (rc)
        BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "CT entry deletion %d failed, error=%d\n", rdd_flow_id, rc);

    bdmf_fastlock_lock(&ct_class_lock);

    rc = rdpa_flow_idx_pool_return_index(ct_class->flow_idx_pool_p, rdpa_flow_idx);
    if (rc)
    {
        BDMF_TRACE_ERR("rdpa_flow_idx %u return failure\n", rdpa_flow_idx);
        goto exit;
    }

    ct_class->num_flows--;
    /* If required, update expect counter so that FW will STOP natc expect lookups */
    _ct_expect_control(ct_class, &info.key, 0);

exit:
    bdmf_fastlock_unlock(&ct_class_lock);

    return 0;
}

static int remove_all_entries(struct bdmf_object *mo)
{
    ct_class_drv_priv_t *ct_class = (ct_class_drv_priv_t *)bdmf_obj_data(mo);
    bdmf_index curr_idx = BDMF_INDEX_UNASSIGNED;
    int rc = 0;

    while (!rc)
    {
        rc = ct_class_attr_flow_get_next(mo, NULL, &curr_idx);
        /* We count on the fact that index even if index is returned to the pool, we still can call for
         * rdpa_flow_idx_pool_next_in_use starting from the same index */
        if (!rc)
            ct_class_attr_flow_delete(mo, NULL, curr_idx);
    }

    BUG_ON(ct_class->num_flows != 0);

    return 0;
}

static int ct_class_attr_flush_write(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, const void *val,
    uint32_t size)
{
    return remove_all_entries(mo);
}

static int natc_ct_entry_ctx_compose(rdpa_ct_entry_info_t *info, uint8_t *result)
{
    bdmf_number policer_idx = BDMF_INDEX_UNASSIGNED;
    natc_ct_result_entry_t *result_entry = (natc_ct_result_entry_t *)result;
    int rc;

    /* allocate policer */
    if (info->policer_obj)
    {
        rc = rdpa_policer_index_get(info->policer_obj, &policer_idx);
        /* Paranoya check */
        if (rc)
            BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "Cannot find policer\n");

        /* compose ct_lkp_ctx */
        result_entry->ct_flow_ctx.policer_id = policer_idx;
        result_entry->ct_flow_ctx.policer_en = 1;
    }
    else
    {
        result_entry->ct_flow_ctx.policer_id = BDMF_INDEX_UNASSIGNED;
        result_entry->ct_flow_ctx.policer_en = 0;
    }

    BDMF_TRACE_INFO("\n\nct_lkp result 0x%X 0x%X 0x%X\n", result_entry->ct_flow_ctx.word_32[0], result_entry->ct_flow_ctx.word_32[1], result_entry->ct_flow_ctx.word_32[2]);
#ifdef FIRMWARE_LITTLE_ENDIAN
    SWAPBYTES(result, sizeof(natc_ct_result_entry_t));
#endif

    return 0;
}

static int natc_ct_entry_add(rdpa_ct_entry_info_t *info, uint32_t *rdd_flow_id)
{
    uint8_t keyword[NATC_MAX_ENTRY_LEN], result[NATC_MAX_ENTRY_LEN] = {};
    rdd_l3_flow_key_t rdd_key_entry = {};
    int rc;
    /*port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(info->key.port_ingress_obj)*/

    memcpy(&rdd_key_entry.src_ip, &info->key.src_ip, sizeof(bdmf_ip_t));
    memcpy(&rdd_key_entry.dst_ip, &info->key.dst_ip, sizeof(bdmf_ip_t));
    rdd_key_entry.prot = info->key.prot;
    rdd_key_entry.src_port = info->key.src_port;
    rdd_key_entry.dst_port = info->key.dst_port;
    rdd_key_entry.tcp_pure_ack = info->key.tcp_pure_ack;
    rdd_key_entry.is_ctx_ext = info->key.is_ctx_ext;
    /*rdd_key_entry.lookup_port = PORT_OBJECT_VPORT_GET(port);*/

    /* FIXME: This should be moved to RDD! */
    rdd_key_entry.dir = info->key.dir;

    rc = rdd_ip_class_key_entry_compose(&rdd_key_entry, keyword);
    if (rc)
        BDMF_TRACE_RET(BDMF_ERR_PERM, "Generating ct entry key entry failed, error %d\n", rc);

    rc = natc_ct_entry_ctx_compose(info, result);
    if (rc)
        BDMF_TRACE_RET(BDMF_ERR_PERM, "Generating ct entry context entry failed, error %d\n", rc);

    rc = drv_natc_key_result_entry_add(NATC_CT, NATC_TBL_IDX_CT, keyword, result, rdd_flow_id);
    if (rc == BDMF_ERR_NOENT)
    {
       /* Hash table is full. Skip flow_adding but don't report an error. restore entry_index to INVALID */
       BDMF_TRACE_INFO("Adding connection to nat cache failed due to no_ent, rc = %d\n", rc);
       return BDMF_ERR_IGNORE;
    }
    else if (rc)
       BDMF_TRACE_RET(BDMF_ERR_PERM, "Adding connection to nat cache failed %d\n", rc);

    return rc;
}

static int ct_class_attr_flow_add(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index *index, const void *val,
    uint32_t size)
{
    ct_class_drv_priv_t *ct_class = (ct_class_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_ct_entry_info_t *info = (rdpa_ct_entry_info_t *)val;
    uint32_t rdpa_flow_id;
    uint32_t rdpa_flow_idx;
    uint32_t rdd_flow_id;
    int rc;

    if (rdpa_flow_idx_pool_num_idx_in_use(ct_class->flow_idx_pool_p) >= RDPA_CT_MAX_ENTRIES)
        BDMF_TRACE_RET(BDMF_ERR_NORES, "Too many connections\n");

    rc = natc_ct_entry_add(info, &rdd_flow_id);
    if (rc == BDMF_ERR_IGNORE)
    {
        *index = -1;
        return 0;
    }
    else if (rc)
    {
        return rc;
    }

    if (rdpa_flow_idx_pool_get_index(ct_class->flow_idx_pool_p, &rdpa_flow_idx))
    {
        /* Clean up in natc */
        drv_natc_entry_delete(NATC_CT, NATC_TBL_IDX_CT, rdd_flow_id, 1);
        return BDMF_ERR_NORES;
    }

    /* set the rdpa_flow_id mapping for rdpa_flow_idx */
    rdpa_flow_id = rdpa_build_flow_id(rdd_flow_id, RDPA_FLOW_TUPLE_L3);
    rdpa_flow_idx_pool_set_id(ct_class->flow_idx_pool_p, rdpa_flow_idx, rdpa_flow_id);

    bdmf_fastlock_lock(&ct_class_lock);
    ct_class->num_flows++;
    /* If required, update expect counter so that FW will start natc expect lookups */
    _ct_expect_control(ct_class, &info->key, 1);
    bdmf_fastlock_unlock(&ct_class_lock);

    *index = rdpa_flow_idx;

    return 0;
}

static int ct_class_attr_flow_find(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index *index,
    void *val, uint32_t size)
{
    ct_class_drv_priv_t *ct_class = (ct_class_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_ct_entry_info_t *info = (rdpa_ct_entry_info_t *)val;
    rdd_l3_flow_key_t rdd_key_entry = {};
    uint8_t keyword[NATC_MAX_ENTRY_LEN] = {};
    uint32_t rdd_flow_id;
    uint32_t hash_idx;
    uint32_t rdpa_flow_idx;
    uint32_t rdpa_flow_id;
    int rc;

    /*port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(info->key.port_ingress_obj);*/

    memcpy(&rdd_key_entry.src_ip, &info->key.src_ip, sizeof(bdmf_ip_t));
    memcpy(&rdd_key_entry.dst_ip, &info->key.dst_ip, sizeof(bdmf_ip_t));
    rdd_key_entry.prot = info->key.prot;
    rdd_key_entry.src_port = info->key.src_port;
    rdd_key_entry.dst_port = info->key.dst_port;
    rdd_key_entry.tcp_pure_ack = info->key.tcp_pure_ack;
    rdd_key_entry.is_ctx_ext = info->key.is_ctx_ext;
    /*rdd_key_entry.lookup_port = PORT_OBJECT_VPORT_GET(port);*/

    /* FIXME: This should be moved to RDD! */
    rdd_key_entry.dir = info->key.dir;

    rc = rdd_ip_class_key_entry_compose(&rdd_key_entry, keyword);
    if (rc)
        BDMF_TRACE_RET(BDMF_ERR_PERM, "Generating ct entry key entry failed, error %d\n", rc);

    rc = drv_natc_key_idx_get(NATC_CT, NATC_TBL_IDX_CT, keyword, &hash_idx, &rdd_flow_id);
    if (rc != BDMF_ERR_ALREADY)
        return BDMF_ERR_NOENT;

    rdpa_flow_id = rdpa_build_flow_id(rdd_flow_id, RDPA_FLOW_TUPLE_L3);
    rc = rdpa_flow_idx_pool_reverse_get_index(ct_class->flow_idx_pool_p, &rdpa_flow_idx, rdpa_flow_id);
    if (rc)
    {
        BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "Could not find rdpa_index for rdd_flow_id=%u, rdpa_flow_id=%u error=%d\n",
                rdd_flow_id, rdpa_flow_id, rc);
        return BDMF_ERR_NOENT;
    }
    *index = rdpa_flow_idx;

    return rc;
}

static int ct_miss_counter_read(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    void *val, uint32_t size)
{
    uint64_t cntr_arr[MAX_NUM_OF_COUNTERS_PER_READ] = {};
    uint32_t *miss_counter = (uint32_t *)val;
    int rc;

    rc = drv_cntr_counter_read(CNTR_GROUP_GENERAL, GENERAL_COUNTER_CT_MISS, cntr_arr);
    if (rc)
    {
        cntr_arr[0] = 0;
        BDMF_TRACE_ERR("Error reading counter GENERAL_CT_MISS, rc %d\n", rc);
    }

    *miss_counter = (uint32_t)cntr_arr[0];
    return 0;
}

static int ct_ratelimit_drop_counter_read(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    void *val, uint32_t size)
{
    uint64_t cntr_arr[MAX_NUM_OF_COUNTERS_PER_READ] = {};
    uint32_t *drop_counter = (uint32_t *)val;
    int rc;

    rc = drv_cntr_counter_read(CNTR_GROUP_GENERAL, GENERAL_COUNTER_CPU_RX_DDOS_METER_DROP, cntr_arr);
    if (rc)
    {
        cntr_arr[0] = 0;
        BDMF_TRACE_ERR("Error reading counter GENERAL_CPU_RX_DDOS_METER_DROP, rc %d\n", rc);
    }

    *drop_counter = (uint32_t)cntr_arr[0];
    return 0;
}

static int ct_entry_stat_read(uint32_t rdd_flow_id, rdpa_stat_t *stat)
{
    uint64_t hit_count = 0, byte_count = 0;
    int rc = 0;

    /* if the entry is in the NAT cache, then the statistics is also kept there */
    rc = drv_natc_entry_counters_get(NATC_CT, NATC_TBL_IDX_CT, rdd_flow_id, &hit_count, &byte_count);
    if (rc)
        return rc;

    /* XXX: need to change interface to work with 64bit counters */
    stat->packets = (uint32_t)hit_count;
    stat->bytes = byte_count;

    return BDMF_ERR_OK;
}

static int ct_class_attr_flow_stat_read(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index bdmf_idx, void *val, uint32_t size)
{
    ct_class_drv_priv_t *ct_class = (ct_class_drv_priv_t *)bdmf_obj_data(mo);
    uint32_t rdpa_flow_idx = bdmf_idx;
    uint32_t rdd_flow_id;
    rdpa_stat_t *stat = (rdpa_stat_t *)val;
    int rc;

    rc = _get_rdd_flow_id(ct_class, rdpa_flow_idx, &rdd_flow_id);
    if (rc)
        return rc;

    return ct_entry_stat_read(rdd_flow_id, stat);
}

static int firewall_enable_read(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, void *val, uint32_t size)
{
    ct_class_drv_priv_t *ct_class = (ct_class_drv_priv_t *)bdmf_obj_data(mo);

    *(bdmf_boolean *)val = ct_class->enable;

    return 0;
}

static int firewall_enable_write(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, const void *val, uint32_t size)
{
    ct_class_drv_priv_t *ct_class = (ct_class_drv_priv_t *)bdmf_obj_data(mo);

    ct_class->enable = *(bdmf_boolean *)val;
    RDD_SYSTEM_CONFIGURATION_ENTRY_CT_LOOKUP_ENABLED_WRITE_G(ct_class->enable, RDD_SYSTEM_CONFIGURATION_ADDRESS_ARR, 0);

    return 0;
}

static int firewall_enable_ct_expect_read(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, void *val, uint32_t size)
{
    ct_class_drv_priv_t *ct_class = (ct_class_drv_priv_t *)bdmf_obj_data(mo);

    *(bdmf_boolean *)val = ct_class->enable_ct_expect;

    return 0;
}

static int firewall_enable_ct_expect_write(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, const void *val, uint32_t size)
{
    ct_class_drv_priv_t *ct_class = (ct_class_drv_priv_t *)bdmf_obj_data(mo);

    ct_class->enable_ct_expect = *(bdmf_boolean *)val;
    RDD_SYSTEM_CONFIGURATION_ENTRY_CT_EXPECT_LOOKUP_ENABLED_WRITE_G(ct_class->enable_ct_expect, RDD_SYSTEM_CONFIGURATION_ADDRESS_ARR, 0);

    return 0;
}

static struct bdmf_attr ct_class_attrs[] = {
    { .name = "nflows", .help = "number of configured CT entries",
        .type = bdmf_attr_number, .flags = BDMF_ATTR_READ | BDMF_ATTR_CONFIG,
        .size = sizeof(uint32_t), .offset = offsetof(ct_class_drv_priv_t, num_flows),
    },
    { .name = "flow", .help = "5-tuple based CT entry",
        .type = bdmf_attr_aggregate, .ts.aggr_type_name = "ct_entry_info", .array_size = RDPA_CT_MAX_ENTRIES,
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG | BDMF_ATTR_NOLOCK,
        .read = ct_class_attr_flow_read,
        .add = ct_class_attr_flow_add, .del = ct_class_attr_flow_delete,
        .find = ct_class_attr_flow_find, .get_next = ct_class_attr_flow_get_next,
    },
    { .name = "flush", .help = "Flush entries", .size = sizeof(bdmf_boolean),
        .flags = BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .type = bdmf_attr_boolean, .write = ct_class_attr_flush_write,
    },
    { .name = "ct_miss_counter", .help = "CT miss counter",
        .type = bdmf_attr_number, .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .read = ct_miss_counter_read,
        .size = sizeof(uint32_t), .offset = offsetof(ct_class_drv_priv_t, miss_counter),
    },
    { .name = "ratelimit_drop_counter", .help = "Ratelimit drop counter",
        .type = bdmf_attr_number, .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .read = ct_ratelimit_drop_counter_read,
        .size = sizeof(uint32_t), .offset = offsetof(ct_class_drv_priv_t, ratelimit_drop_counter),
    },
    { .name = "ct_stat", .help = "5-tuple CT entry hit statistics",
        .type = bdmf_attr_aggregate, .ts.aggr_type_name = "rdpa_stat", .array_size = RDPA_CT_MAX_ENTRIES,
        .flags = BDMF_ATTR_READ | BDMF_ATTR_STAT | BDMF_ATTR_NOLOCK,
        .read = ct_class_attr_flow_stat_read, .get_next = ct_class_attr_flow_get_next,
    },
    {
        .name = "enable", 
        .help = "Enable Firewall on WAN ports; when enabled, "
            "TCP/UDP traffic from WAN to LAN not matching CT entries will be dropped", 
        .type = bdmf_attr_boolean,
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .size = sizeof(bdmf_boolean),
        .offset = offsetof(ct_class_drv_priv_t, enable),
        .read = firewall_enable_read,
        .write = firewall_enable_write,
    },
    {
        .name = "enable_ct_expect", .help = "Enable CT_Expected lookup",
        .type = bdmf_attr_boolean,
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .size = sizeof(bdmf_boolean),
        .offset = offsetof(ct_class_drv_priv_t, enable_ct_expect),
        .read = firewall_enable_ct_expect_read,
        .write = firewall_enable_ct_expect_write,
    },
    BDMF_ATTR_LAST
};

/** find ct_class object */
static int ct_class_get(struct bdmf_type *drv, struct bdmf_object *owner, const char *discr, struct bdmf_object **pmo)
{
    if (!ct_class_object)
        return BDMF_ERR_NOENT;
    *pmo = ct_class_object;
    return 0;
}

static int ct_class_pre_init(struct bdmf_object *mo)
{
    ct_class_drv_priv_t *ct_class = (ct_class_drv_priv_t *)bdmf_obj_data(mo);

    ct_class->num_flows = 0;

    return BDMF_ERR_OK;
}

static void ct_class_destroy(struct bdmf_object *mo)
{
    ct_class_drv_priv_t *ct_class = (ct_class_drv_priv_t *)bdmf_obj_data(mo);

    RDD_SYSTEM_CONFIGURATION_ENTRY_CT_LOOKUP_ENABLED_WRITE_G(0, RDD_SYSTEM_CONFIGURATION_ADDRESS_ARR, 0);

    if (ct_class->flow_idx_pool_p) /* XXX: do I actually need to test this */
    {
        remove_all_entries(mo);

        rdpa_flow_idx_pool_exit(ct_class->flow_idx_pool_p);
        bdmf_free(ct_class->flow_idx_pool_p);
    }

    ct_class_object = NULL;
}

static int _flow_idx_pool_init(int num_entries, rdpa_flow_idx_pool_t **flow_idx_pool_p)
{
    int rc;

    *flow_idx_pool_p = (rdpa_flow_idx_pool_t *)bdmf_alloc(sizeof(rdpa_flow_idx_pool_t));
    if (!*flow_idx_pool_p)
    {
        BDMF_TRACE_ERR("Memory allocation failure for rdpa_flow_idx_pool\n");
        return BDMF_ERR_NOMEM;
    }

    rc = rdpa_flow_idx_pool_init(*flow_idx_pool_p, num_entries, "ct_class");
    if (rc)
    {
        bdmf_free(*flow_idx_pool_p);
        *flow_idx_pool_p = NULL;
        return rc;
    }

    return 0;
}

static int ct_class_post_init(struct bdmf_object *mo)
{
    ct_class_drv_priv_t *ct_class = (ct_class_drv_priv_t *)bdmf_obj_data(mo);
    int rc;

    ct_class_object = mo;

    /* set object name */
    snprintf(mo->name, sizeof(mo->name), "ct_class");

    rc = _flow_idx_pool_init(RDPA_CT_MAX_ENTRIES, &ct_class->flow_idx_pool_p);
    if (rc)
        return rc;

    return 0;
}

/* Forward declare for DECLARE_BDMF_TYPE */
static int ct_class_drv_init(struct bdmf_type *drv);
static void ct_class_drv_exit(struct bdmf_type *drv);

struct bdmf_type ct_class_drv = {
    .name = "ct_class",
    .parent = "system",
    .description = "CT entries",
    .drv_init = ct_class_drv_init,
    .drv_exit = ct_class_drv_exit,
    .pre_init = ct_class_pre_init,
    .post_init = ct_class_post_init,
    .destroy = ct_class_destroy,
    .get = ct_class_get,
    .extra_size = sizeof(ct_class_drv_priv_t),
    .aattr = ct_class_attrs,
    .max_objs = 1,
};
DECLARE_BDMF_TYPE(rdpa_ct_class, ct_class_drv);

static int ct_class_drv_init(struct bdmf_type *drv)
{
#ifdef BDMF_DRIVER_GPL_LAYER
    f_rdpa_ct_class_drv = rdpa_ct_class_drv;
    f_rdpa_ct_class_get = rdpa_ct_class_get;
#endif
    return 0;
}

static void ct_class_drv_exit(struct bdmf_type *drv)
{
#ifdef BDMF_DRIVER_GPL_LAYER
    f_rdpa_ct_class_drv = NULL;
    f_rdpa_ct_class_get = NULL;
#endif
}

/***************************************************************************
 * Functions declared in auto-generated header
 **************************************************************************/

/** Get ct_class object by key
 * \return  Object handle or NULL if not found
 */
int rdpa_ct_class_get(bdmf_object_handle *_obj_)
{
    if (!ct_class_object || ct_class_object->state == bdmf_state_deleted)
        return BDMF_ERR_NOENT;
    bdmf_get(ct_class_object);
    *_obj_ = ct_class_object;
    return 0;
}

#endif
