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
 * :>
 */

/*
 * rdpa_ingress_class_ex.c
 */


#include "bdmf_dev.h"
#include "rdpa_api.h"
#include "rdpa_int.h"
#include "rdd.h"
#include "rdd_tcam_ic.h"
#include "rdpa_int.h"
#include "rdpa_egress_tm_inline.h"
#include "rdpa_rdd_inline.h"
#include "rdpa_port_int.h"
#include "rdpa_ingress_class_int.h"
#include "rdp_drv_natc.h"
#include "data_path_init.h"
#include "rdp_drv_proj_cntr.h"
#include "rdp_drv_cntr.h"
#include "rdp_drv_tcam.h"
#ifdef RULE_BASED_GRE
#include "rdd_tunnels_parsing.h"
#endif

#define TCAM_CONTEXT_SIZE       16
#define UINT8_2_UINT32(entry)  ((entry)[0] | ((entry)[1] << 8) | ((entry)[2] << 16) | ((entry)[3] << 24))
#define FORWARDING_PKT_QOS_FLOW(result)  ((result->qos_method == rdpa_qos_method_flow) && (result->forw_mode == rdpa_forwarding_mode_pkt))

static rdd_ic_context_t ic_contexts[RDPA_MAX_IC_SHARED_RESULTS];
static bdmf_boolean ic_context_busy[RDPA_MAX_IC_SHARED_RESULTS];

/* incluides both packet and bytres counter, they use diffrent index on same data base */
static uint64_t accumulative_tcam_cntrs[PROJ_DEFS_NUMBER_OF_IC_COUNTERS + 1];

uint32_t table_id_ref_cnt[TCAM_IC_MODULE_LAST + 1] = {};
#if CHIP_VER < RDP_GEN_60
uint32_t table_id_to_ref_cnt_index[TCAM_IC_MODULE_LAST + 1] = {TCAM_IC_MODULE_REF_CNT_GENERIC_FILTER_ALL , TCAM_IC_MODULE_REF_CNT_GENERIC_FILTER_MISS};
#endif
extern int rdpa_pbit_to_gem_is_valid(bdmf_number index);



/* Map ingress_class object to IC table */
/* ToDo: the following implementation is temporary and has to be replaced */
static rdd_tcam_table_id _rdpa_ingress_class_to_ic_table(const ic_drv_priv_t *priv)
{
    rdd_tcam_table_id table_id = TCAM_IC_MODULE_FIRST;

#if CHIP_VER < RDP_GEN_60
    switch (priv->cfg.type)
    {
    case RDPA_IC_TYPE_GENERIC_FILTER:
        switch (priv->cfg.generic_filter_location)
        {
        case RDPA_ALL_TRAFFIC:
            table_id = TCAM_IC_MODULE_IP_FLOW;
            break;
        case RDPA_FLOW_MISSED_TRAFFIC:
            table_id = TCAM_IC_MODULE_IP_FLOW_MISS;
            break;
#if defined(GENERIC_CLASS_EXTRA_LKP)
        case RDPA_ALL_TRAFFIC_RX:
            table_id = TCAM_IC_MODULE_GENERIC_CLASS_EXTRA_LKP;
            break;
#endif
        default:
            break;
        }
    default:
        break;
    }
#elif defined(CONFIG_CRDP)
    switch (priv->cfg.generic_filter_location)
    {
    case RDPA_ALL_TRAFFIC:
        table_id = TCAM_IC_MODULE_GENERIC_FILTER;
        break;
    case RDPA_FLOW_MISSED_TRAFFIC:
        table_id = TCAM_IC_MODULE_GENERIC_FILTER;
        break;
#if defined(GENERIC_CLASS_EXTRA_LKP)
    case RDPA_ALL_TRAFFIC_RX:
        table_id = TCAM_IC_MODULE_GENERIC_CLASS_EXTRA_LKP;
        break;
#endif
    default:
        break;
    }
#else
    switch (priv->cfg.generic_filter_location)
    {
    case RDPA_ALL_TRAFFIC:
        table_id = TCAM_IC_MODULE_GENERIC_FILTER;
        break;
    case RDPA_FLOW_MISSED_TRAFFIC:
        table_id = TCAM_IC_MODULE_GENERIC_FILTER;
        break;
#if defined(GENERIC_CLASS_EXTRA_LKP)
    case RDPA_ALL_TRAFFIC_RX:
        table_id = TCAM_IC_MODULE_GENERIC_CLASS_EXTRA_LKP;
        break;
#endif
    default:
        break;
    }
#endif
    return table_id;
}
int32_t rdpa_ic_gen_location_to_ic_table(int32_t location)
{
    ic_drv_priv_t priv = {};

    priv.cfg.generic_filter_location = location;
    priv.cfg.type = RDPA_IC_TYPE_GENERIC_FILTER; /* should be used only for generic filter */

    return _rdpa_ingress_class_to_ic_table(&priv);
}


/* Map ingress_class context to RDD result */
static void _rdpa_ic_context_to_rdd_result(bdmf_index index, const ic_drv_priv_t *priv, const rdd_ic_context_t *context, rdp_tcam_context_t *tcam_context)
{
    uint8_t entry[TCAM_CONTEXT_SIZE];

    memset(entry, 0, sizeof(entry));
    rdd_tcam_ic_result_entry_compose(index, context, &entry[0]);

    tcam_context->word[0] = UINT8_2_UINT32(entry);
    tcam_context->word[1] = UINT8_2_UINT32(&entry[4]);
    tcam_context->word[2] = UINT8_2_UINT32(&entry[8]);
    tcam_context->word[3] = UINT8_2_UINT32(&entry[12]);
}

/* Build array of generic key indexes */
static void _rdpa_ic_gen_indexes(const ic_drv_priv_t *priv, uint8_t gen_indexes[])
{
    gen_indexes[0] = (priv->cfg.field_mask & RDPA_IC_MASK_GENERIC_1) ? priv->gen_rule_idx1 : 0xFF;
    gen_indexes[1] = (priv->cfg.field_mask & RDPA_IC_MASK_GENERIC_2) ? priv->gen_rule_idx2 : 0xFF;
#ifdef RDP_UFC
    gen_indexes[2] = (priv->cfg.field_mask & RDPA_IC_MASK_GENERIC_3) ? priv->gen_rule_idx3 : 0xFF;
    gen_indexes[3] = (priv->cfg.field_mask & RDPA_IC_MASK_GENERIC_4) ? priv->gen_rule_idx4 : 0xFF;
#endif
}

/*
 * rdpa_ingress_class-EX interface
 */

int ingress_class_post_init_ex(struct bdmf_object *mo)
{
    bdmf_error_t rc = BDMF_ERR_OK;
#if (CHIP_VER >= RDP_GEN_100)
    rc = rdd_ic_init();
#endif
    return rc;
}

int ingress_class_drv_init_ex(struct bdmf_type *drv)
{
    int i;
    memset(accumulative_tcam_cntrs, 0, sizeof(accumulative_tcam_cntrs));

    for (i = 0; i < ARRAY_SIZE(ic_contexts); i++)
    {
        ic_contexts[i].cntr_id = TCAM_DEF_CNTR_GROUP_INVLID_CNTR;
        ic_contexts[i].bytes_cntr_id = TCAM_DEF_CNTR_GROUP_INVLID_CNTR;
    }
    return BDMF_ERR_OK;
}

bdmf_error_t rdpa_ic_rdd_rule_cfg_modify(const ic_drv_priv_t *priv, uint32_t smallest_prty,
    rdpa_forward_action hit_action, rdpa_forward_action miss_action)
{
    /* ToDo: go over all rules of this object and change the result */
    return 0;
}

void rdpa_ic_cntr_alloc(uint32_t *cntr_id, uint32_t *cntr_disable)
{
    bdmf_error_t rc;
    if (!(*cntr_disable))
    {
        rc = rdpa_cntr_id_alloc(CNTR_GROUP_TCAM_DEF, cntr_id);
        if (rc || *cntr_id == TCAM_DEF_CNTR_GROUP_INVLID_CNTR)
        {
            BDMF_TRACE_INFO("ingress class counter generation failed, not enough counters, rule will be generated without counter\n");
            *cntr_disable = 1;
            if (!rc)
                rdpa_cntr_id_dealloc(CNTR_GROUP_TCAM_DEF, DEF_FLOW_CNTR_SUB_GROUP_ID, *cntr_id); /*release counter*/

            *cntr_id = TCAM_DEF_CNTR_GROUP_INVLID_CNTR;
        }
        else
        {
            accumulative_tcam_cntrs[*cntr_id] = 0;
        }
    }
    else
    {
        *cntr_id = TCAM_DEF_CNTR_GROUP_INVLID_CNTR;
    }
}

int rdpa_ic_get_prty(const ic_drv_priv_t *priv)
{
    int prty = priv->cfg.prty;

#if CHIP_VER < RDP_GEN_60
    if (priv->cfg.type != RDPA_IC_TYPE_GENERIC_FILTER)
        return prty;
#endif
    /* prty 0 is lower priority here */
    switch (priv->cfg.generic_filter_location)
    {
    case RDPA_ALL_TRAFFIC_RX:
        prty += 42 + 42;
        break;
    case RDPA_ALL_TRAFFIC:
        prty += 42;
        break;
    default:
        break;
    }

    return prty;
}

bdmf_error_t rdpa_ic_rdd_rule_add(const ic_drv_priv_t *priv, bdmf_index index, rdpa_ic_key_t *key,
    rdd_ic_context_t *context)
{
    rdp_tcam_key_area_t tcam_key, tcam_mask;
    rdp_tcam_context_t tcam_context;
    rdd_tcam_table_id table_id = _rdpa_ingress_class_to_ic_table(priv);
    uint8_t gen_indexes[RDD_TCAM_MAX_GEN_FIELDS_PER_RULE];
    bdmf_error_t rc;

    /* Build array of generic rule indexes */
    _rdpa_ic_gen_indexes(priv, gen_indexes);

    rdpa_ic_cntr_alloc(&context->cntr_id, &context->cntr_disable);
    if (context->cntr_id != TCAM_DEF_CNTR_GROUP_INVLID_CNTR)
    {
        rdpa_ic_cntr_alloc(&context->bytes_cntr_id, &context->bytes_cntr_disable);
    }
    else
        context->bytes_cntr_id = TCAM_DEF_CNTR_GROUP_INVLID_CNTR;

    if (key->port_ingress_obj)
    {
        port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(key->port_ingress_obj);
        key->reserved_ingress_rdd_vport = PORT_OBJECT_VPORT_GET(port);
    }
    /* Add rule to RDD. If successful, add to TCAM */
    _rdpa_ic_context_to_rdd_result(index, priv, context, &tcam_context);
    rc = rdd_tcam_rule_add(table_id, priv->cfg.generic_filter_location, priv->cfg.field_mask, gen_indexes, key, &tcam_key, &tcam_mask);
    rc = rc ? rc : DRV_TCAM_FUNCTION_CALL(drv_tcam_rule_add, (rdp_tcam_table_id)table_id, rdpa_ic_get_prty(priv), &tcam_key, &tcam_mask, &tcam_context);

    if (!rc)
    {
        rc = rdpa_ic_rdd_context_cfg(index, context);
        if (rc)
            rdpa_ic_rdd_rule_delete(priv, key, index);
    }
    else
    {
        BDMF_TRACE_ERR("rc: %d, index %d tcam rule add failed\n", rc, (int32_t)index);
    }

    if (!rc)
    {
#if CHIP_VER < RDP_GEN_60
        if (++table_id_ref_cnt[table_id_to_ref_cnt_index[table_id]] == 1)
            rdd_ic_module_enable(table_id, 1);
#endif
#if defined(GENERIC_CLASS_EXTRA_LKP)
        if (priv->cfg.generic_filter_location == RDPA_ALL_TRAFFIC_RX)
        {
            /* Per-port ref: NULL port_ingress_obj enables extra lookup on all
             * ports; otherwise only on the port given by the flow key. */
            port_generic_class_extra_lkp_ref_inc(key->port_ingress_obj);
        }
#endif
    }

    return rc;
}

bdmf_error_t rdpa_ic_rdd_rule_get(const ic_drv_priv_t *priv, bdmf_index index, rdd_ic_context_t *context)
{
    int rc;
    rc = rdpa_ic_rdd_context_get(index, context);
    if (rc)
        BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "failed reading flow index %d\n", (int)index);
    return rc;
}

bdmf_error_t rdpa_ic_rdd_rule_delete(const ic_drv_priv_t *priv, const rdpa_ic_key_t *key, bdmf_index index)
{
    rdp_tcam_key_area_t tcam_key, tcam_mask;
    rdd_tcam_table_id table_id = _rdpa_ingress_class_to_ic_table(priv);
    uint8_t gen_indexes[RDD_TCAM_MAX_GEN_FIELDS_PER_RULE];
    bdmf_error_t rc;
    rdd_ic_context_t context = {};

    /* Build array of generic rule indexes */
    _rdpa_ic_gen_indexes(priv, gen_indexes);

    /* Find rule, delete from TCAM and them from RDD */
    rc = rdd_tcam_rule_key_get(table_id, priv->cfg.generic_filter_location, priv->cfg.field_mask, gen_indexes, key, &tcam_key, &tcam_mask);
    rc = rc ? rc : DRV_TCAM_FUNCTION_CALL(drv_tcam_rule_delete, (rdp_tcam_table_id)table_id, &tcam_key, &tcam_mask);
    rc = rc ? rc : rdd_tcam_rule_delete(table_id, priv->cfg.generic_filter_location, priv->cfg.field_mask, key, gen_indexes);

    if (!rc)
    {
#if defined(GENERIC_CLASS_EXTRA_LKP)
        if (priv->cfg.generic_filter_location == RDPA_ALL_TRAFFIC_RX)
            port_generic_class_extra_lkp_ref_dec(key->port_ingress_obj);
#endif
    }

    rc = rc ? rc : rdpa_ic_rdd_context_get(index, &context);
    if (rc)
        return rc;

    if (context.cntr_id != TCAM_DEF_CNTR_GROUP_INVLID_CNTR)
        rc = drv_cntr_counter_dealloc(CNTR_GROUP_TCAM_DEF, context.cntr_id);

    if (context.bytes_cntr_id != TCAM_DEF_CNTR_GROUP_INVLID_CNTR)
        rc = drv_cntr_counter_dealloc(CNTR_GROUP_TCAM_DEF, context.bytes_cntr_id);

    rc = rc ? rc : rdpa_ic_rdd_context_delete(index, &context);

#if CHIP_VER < RDP_GEN_60
    if (!rc)
    {
        if (--table_id_ref_cnt[table_id_to_ref_cnt_index[table_id]] == 0)
            rdd_ic_module_enable(table_id, 0);
    }
#endif    
    ic_contexts[index].cntr_id = TCAM_DEF_CNTR_GROUP_INVLID_CNTR;
    ic_contexts[index].bytes_cntr_id = TCAM_DEF_CNTR_GROUP_INVLID_CNTR;


    return rc;
}

bdmf_error_t rdpa_ic_rdd_rule_modify(const ic_drv_priv_t *priv, bdmf_index index, const rdpa_ic_key_t *key,
    rdd_ic_context_t *context)
{
    rdp_tcam_key_area_t tcam_key, tcam_mask;
    rdd_tcam_table_id table_id = _rdpa_ingress_class_to_ic_table(priv);
    rdp_tcam_context_t tcam_context;
    uint16_t rule_index;
    uint8_t gen_indexes[RDD_TCAM_MAX_GEN_FIELDS_PER_RULE];
    bdmf_error_t rc;

    /* Build array of generic rule indexes */
    _rdpa_ic_gen_indexes(priv, gen_indexes);

    rc = rdd_tcam_rule_key_get(table_id, priv->cfg.generic_filter_location, priv->cfg.field_mask, gen_indexes, key, &tcam_key, &tcam_mask);
    rc = rc ? rc : DRV_TCAM_FUNCTION_CALL(drv_tcam_rule_lkup, (rdp_tcam_table_id)table_id, &tcam_key, &tcam_mask, &rule_index);
    if (rc)
        return rc;

    /* same counter configuration\id which was used on rule creation */
    context->cntr_id = ic_contexts[index].cntr_id;
    context->bytes_cntr_id = ic_contexts[index].bytes_cntr_id;

    /*check if counter enable changed to allocate or delete */
    if ((context->cntr_id == TCAM_DEF_CNTR_GROUP_INVLID_CNTR) && (!(context->cntr_disable)))
    {
        BDMF_TRACE_INFO("allocate counter for IC - %d\n", (int)index);
        rdpa_ic_cntr_alloc(&context->cntr_id, &context->cntr_disable);
    }

    if ((context->cntr_id != TCAM_DEF_CNTR_GROUP_INVLID_CNTR) && (context->bytes_cntr_id == TCAM_DEF_CNTR_GROUP_INVLID_CNTR) && (!(context->bytes_cntr_disable)))
    {
        BDMF_TRACE_INFO("allocate bytes_counter for IC - %d\n", (int)index);
        rdpa_ic_cntr_alloc(&context->bytes_cntr_id, &context->bytes_cntr_disable);
    }

    if ((context->cntr_id != TCAM_DEF_CNTR_GROUP_INVLID_CNTR) && (context->cntr_disable))
    {
        BDMF_TRACE_INFO("delete counter for IC - %d\n", (int)index);
        drv_cntr_counter_dealloc(CNTR_GROUP_TCAM_DEF, context->cntr_id);
        context->cntr_id = TCAM_DEF_CNTR_GROUP_INVLID_CNTR;
    }

    if ((context->bytes_cntr_id != TCAM_DEF_CNTR_GROUP_INVLID_CNTR) && ((context->bytes_cntr_disable) || (context->cntr_id == TCAM_DEF_CNTR_GROUP_INVLID_CNTR)))
    {
        BDMF_TRACE_INFO("delete bytes_counter for IC - %d\n", (int)index);
        drv_cntr_counter_dealloc(CNTR_GROUP_TCAM_DEF, context->bytes_cntr_id);
        context->bytes_cntr_id = TCAM_DEF_CNTR_GROUP_INVLID_CNTR;
    }

    rc = rdpa_ic_rdd_context_cfg(index, context);
    if (!rc)
    {
        _rdpa_ic_context_to_rdd_result(index, priv, context, &tcam_context);
        DRV_TCAM_FUNCTION_CALL(drv_tcam_rule_modify, (rdp_tcam_table_id)table_id, rule_index, &tcam_context);
    }
    return rc;
}

void rdpa_ic_result_delete(uint32_t context_id)
{
    return;
}

bdmf_error_t rdpa_ic_rdd_generic_rule_cfg(const ic_drv_priv_t *priv, bdmf_index index, rdpa_ic_gen_rule_cfg_t *cfg)
{
    rdd_tcam_table_id table_id = _rdpa_ingress_class_to_ic_table(priv);
#ifndef RDP_UFC
    index = (index == 0) ? priv->gen_rule_idx1 : priv->gen_rule_idx2;
#endif
    return rdd_tcam_generic_key_set(table_id, index, cfg);
}

/* Get unused context index */
int classification_ctx_index_get(rdpa_flow_types flow_type, int *ctx_idx)
{
    int i = 0, map_arr_size = 0;

    switch (flow_type)
    {
    case rdpa_flow_iptv_type:
        i = RDD_IC_SHARED_CONTEXT_TABLE_SIZE + RDD_DEFAULT_FLOW_CONTEXT_TABLE_SIZE;
        map_arr_size = RDD_IC_SHARED_CONTEXT_TABLE_SIZE + RDD_DEFAULT_FLOW_CONTEXT_TABLE_SIZE + RDD_IPTV_DDR_CONTEXT_TABLE_SIZE;
        break;

    case rdpa_flow_def_flow_type:
        i = RDD_IC_SHARED_CONTEXT_TABLE_SIZE;
        map_arr_size = RDD_IC_SHARED_CONTEXT_TABLE_SIZE + RDD_DEFAULT_FLOW_CONTEXT_TABLE_SIZE;
        break;

    case rdpa_flow_ic_type:
    default:
        i = 0;
        map_arr_size = RDD_IC_SHARED_CONTEXT_TABLE_SIZE;
        break;
    }

    for (; i < map_arr_size; i++)
    {
        if (!ic_context_busy[i])
        {
            ic_context_busy[i] = 1;
            break;
        }
    }

    if (i == map_arr_size)
        BDMF_TRACE_RET(BDMF_ERR_NO_MORE, "Classification context table is full\n");
    else
        BDMF_TRACE_DBG("[%s] flow_type: %d ; index: %d\n", __FUNCTION__, flow_type, i);

    *ctx_idx = i;

    return 0;
}

/* Release context index */
void classification_ctx_index_put(int ctx_idx)
{
    if (ctx_idx >= RDPA_MAX_IC_SHARED_RESULTS)
    {
        BDMF_TRACE_ERR("context_idx %u is out of range\n", ctx_idx);
        return;
    }
    ic_context_busy[ctx_idx] = 0;
}

/* Check if context is allocated */
bdmf_boolean rdpa_ic_rdd_context_index_is_busy(uint32_t ctx_idx)
{
    if (ctx_idx >= RDPA_MAX_IC_SHARED_RESULTS)
        return 0;
    return ic_context_busy[ctx_idx];
}

/* Get context */
bdmf_error_t rdpa_ic_rdd_context_get(uint32_t ctx_idx, rdd_ic_context_t  *ctx)
{
    if (ctx_idx >= RDPA_MAX_IC_SHARED_RESULTS)
        BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "context_idx %u is out of range 0..%d\n", ctx_idx, RDPA_MAX_IC_SHARED_RESULTS);
    *ctx = ic_contexts[ctx_idx];
    return 0;
}

/* Set context */
bdmf_error_t rdpa_ic_rdd_context_cfg(uint32_t ctx_idx, rdd_ic_context_t *ctx)
{
    bdmf_error_t rc = BDMF_ERR_OK;

    if (ctx_idx >= RDPA_MAX_IC_SHARED_RESULTS)
        BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "context_idx %u is out of range 0..%d\n", ctx_idx, RDPA_MAX_IC_SHARED_RESULTS);

    ic_contexts[ctx_idx] = *ctx;   

    return rc;
}

/* Delete context */
bdmf_error_t rdpa_ic_rdd_context_delete(uint32_t ctx_idx, rdd_ic_context_t *ctx)
{
    bdmf_error_t rc = BDMF_ERR_OK;

    if (ctx_idx >= RDPA_MAX_IC_SHARED_RESULTS)
        BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "context_idx %u is out of range 0..%d\n", ctx_idx, RDPA_MAX_IC_SHARED_RESULTS);

    return rc;
}



bdmf_error_t rdpa_map_to_rdd_classifier_ex(rdpa_traffic_dir dir, rdpa_ic_result_t *result, rdd_ic_context_t *context,
    bdmf_boolean iptv, bdmf_boolean iptv_is_init, rdpa_ic_type ic_type, bdmf_boolean skip_tm, rdpa_ic_cfg_t *cfg)
{
    int rc_id = 0, prty = 0, rc = 0;

    context->to_eth = (dir == rdpa_dir_us) ? 0 : 1;
    context->action = result->action;

    context->forw_mode = (dir == rdpa_dir_ds) ? result->forw_mode : rdpa_forwarding_mode_flow;

#if defined(RDP_UFC)
    if (cfg->type == RDPA_IC_TYPE_GENERIC_FILTER && cfg->generic_filter_location == RDPA_FLOW_MISSED_TRAFFIC)
        context->flow_miss = 1;
#endif
    context->trap_reason = 0;

#if defined(BCM_DSL_XRDP) && defined(XRDP_RGEN6)
    if ((result->action == rdpa_forward_action_host) || (result->action == rdpa_forward_action_none) ||
        (result->action == rdpa_forward_action_skip))    
#else    
    if (result->action == rdpa_forward_action_host)
#endif        
    {
        if (result->trap_reason == 0)
            result->trap_reason  = rdpa_cpu_rx_reason_udef_0;
        context->trap_reason = result->trap_reason - rdpa_cpu_rx_reason_udef_0;
    }
    context->iq_priority = result->iq_priority;

#if defined(CONFIG_RNR_HW_FIREWALL)
    context->ct_override = result->ct_override;
#else
    context->ct_override = 0;
#endif
    
    context->cntr_disable  = result->disable_stat;
    context->bytes_cntr_disable  = result->stat_type == rdpa_stat_packets_only;

    prty = result->queue_id;

    if (iptv || FORWARDING_PKT_QOS_FLOW(result))
        context->priority = result->queue_id;
    else
        context->priority = prty;
    BDMF_TRACE_INFO("set context->rate_controller_id=%d, context->priority=%d context->cntr_disable=%d context->bytes_cntr_disable=%d\n",
            (int)rc_id, (int)context->priority, (int)context->cntr_disable, (int)context->bytes_cntr_disable);

    return rc;
}

bdmf_error_t rdpa_map_to_rdd_classifier(rdpa_traffic_dir dir, rdpa_ic_result_t *result, rdd_ic_context_t *context,
    bdmf_boolean iptv, bdmf_boolean iptv_is_init, rdpa_ic_type ic_type, bdmf_boolean skip_tm)
{
    return rdpa_map_to_rdd_classifier_ex(dir, result, context, iptv, iptv_is_init, ic_type, skip_tm, 0);
}

int rdpa_map_from_rdd_classifier_ex(rdpa_traffic_dir dir, rdpa_ic_result_t *result, rdd_ic_context_t *context,
    bdmf_boolean qos, rdpa_ic_cfg_t *cfg)
{
    result->qos_method = context->qos_method;
    result->wan_flow = context->to_eth ? 0 : context->tx_flow;
    result->action = context->action;
    result->forw_mode = context->forw_mode;
    result->trap_reason = RDPA_VALUE_UNASSIGNED; /* meaningful only when action == host*/
    result->iq_priority = context->iq_priority;
    result->ct_override = context->ct_override;
    result->queue_id = 0;
    result->disable_stat = context->cntr_disable;
    result->stat_type = context->bytes_cntr_disable ? rdpa_stat_packets_only : rdpa_stat_packets_and_bytes;


#if defined(BCM_DSL_XRDP) && defined(XRDP_RGEN6)
    if ((result->action == rdpa_forward_action_host) || (result->action == rdpa_forward_action_none) ||
        (result->action == rdpa_forward_action_skip))    
#else    
    if (result->action == rdpa_forward_action_host)
#endif        
    {
        result->trap_reason = context->trap_reason + rdpa_cpu_rx_reason_udef_0;
    }

    result->queue_id = context->priority;

    return 0;
}

int rdpa_map_from_rdd_classifier(rdpa_traffic_dir dir, rdpa_ic_result_t *result, rdd_ic_context_t *context,
    bdmf_boolean qos)
{
    return rdpa_map_from_rdd_classifier_ex(dir, result, context, qos, 0);
}

bdmf_error_t ingress_class_attr_flow_stat_read_ex(uint16_t index, rdpa_stat_t *stat)
{
    int rc;
    uint64_t rx_cntr_arr[MAX_NUM_OF_COUNTERS_PER_READ] = {};
    rdd_ic_context_t context = {};

    rc = rdpa_ic_rdd_context_get(index, &context);

    if (rc)
        BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "failed reading flow index %d\n", (int)index);

    if (context.cntr_id == TCAM_DEF_CNTR_GROUP_INVLID_CNTR)
    {
        /* in this case i dont return error as it legal not to have counter, but return 0 in counter value*/
        stat->packets = 0;
        stat->bytes = 0;
        return 0;
    }

    if (context.bytes_cntr_id == TCAM_DEF_CNTR_GROUP_INVLID_CNTR)
    {
        stat->bytes = 0;
    }

    rc = drv_cntr_counter_read(CNTR_GROUP_TCAM_DEF, context.cntr_id, rx_cntr_arr);
    if (rc)
        BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "Could not read CNTR debug counters for context %d. err: %d\n", index, rc);

    if (drv_cntr_get_cntr_non_accumulative())
    {
        accumulative_tcam_cntrs[context.cntr_id] = 0;
    }

    accumulative_tcam_cntrs[context.cntr_id] += rx_cntr_arr[0];
    stat->packets = (uint32_t)accumulative_tcam_cntrs[context.cntr_id];

    if (context.bytes_cntr_id != TCAM_DEF_CNTR_GROUP_INVLID_CNTR)
    {/* we have also bytes counter */
        rc = drv_cntr_counter_read(CNTR_GROUP_TCAM_DEF, context.bytes_cntr_id, rx_cntr_arr);
        if (rc)
            BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "Could not read CNTR debug counters for context %d. err: %d\n", index, rc);

        if (drv_cntr_get_cntr_non_accumulative())
        {
            accumulative_tcam_cntrs[context.bytes_cntr_id] = 0;
        }
        accumulative_tcam_cntrs[context.bytes_cntr_id] += rx_cntr_arr[0];
        stat->bytes = accumulative_tcam_cntrs[context.bytes_cntr_id];
    }
    return rc;
}
