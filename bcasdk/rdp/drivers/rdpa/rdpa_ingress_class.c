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
#include "bdmf_dev.h"
#include "rdpa_api.h"
#include "rdpa_int.h"
#include "rdd.h"
#include "rdpa_ingress_class.h"
#include "rdpa_egress_tm_inline.h"
#include "rdpa_rdd_inline.h"
#include "rdpa_ingress_class_int.h"
#include "rdpa_ag_ingress_class.h"
#include "rdpa_port_int.h"
#include "rdpa_system_ex.h"

/* network_layer enum values */
static const bdmf_attr_enum_table_t rdpa_network_layer_enum_table =
{
    .type_name = "ip_version", .help = "IP protocol version",
    .values = {
        {"layer_2", RDPA_L2},
        {"layer_3", RDPA_L3},
        {NULL, 0}
    }
};

static const bdmf_attr_enum_table_t rdpa_ic_fields_enum_table =
{
    .type_name = "configuration_rule", .help = "Configuration rules",
    .values = {
        {"src_ip", RDPA_IC_SRC_IP},
        {"dst_ip", RDPA_IC_DST_IP},
        {"src_port", RDPA_IC_SRC_PORT},
        {"dst_port", RDPA_IC_DST_PORT},
        {"outer_vid", RDPA_IC_OUTER_VID},
        {"inner_vid", RDPA_IC_INNER_VID},
        {"dst_mac", RDPA_IC_DST_MAC},
        {"src_mac", RDPA_IC_SRC_MAC},
        {"etype", RDPA_IC_ETHER_TYPE},
        {"ip_protocol", RDPA_IC_IP_PROTOCOL},
        {"tos", RDPA_IC_TOS},
        {"dscp", RDPA_IC_DSCP},
        {"ssid", RDPA_IC_SSID},
        {"ingress_port", RDPA_IC_INGRESS_PORT},
        {"outer_pbit", RDPA_IC_OUTER_PBIT},
        {"inner_pbit", RDPA_IC_INNER_PBIT},
        {"vlan_num", RDPA_IC_NUM_OF_VLANS},
        {"ipv6_label", RDPA_IC_IPV6_FLOW_LABEL},
        {"outer_tpid", RDPA_IC_OUTER_TPID},
        {"inner_tpid", RDPA_IC_INNER_TPID},
        {"l3_protocol", RDPA_IC_L3_PROTOCOL},
        {"generic_1", RDPA_IC_GENERIC_1},
        {"generic_2", RDPA_IC_GENERIC_2},
#if defined(RDP_UFC)
        {"generic_3", RDPA_IC_GENERIC_3},
        {"generic_4", RDPA_IC_GENERIC_4},
#endif
        {"gem_flow", RDPA_IC_GEM_FLOW},
        {"generic_mask", RDPA_IC_GENERIC_MASK},
        {"generic_2_mask", RDPA_IC_GENERIC_2_MASK},
        {"network_layer", RDPA_IC_NETWORK_LAYER},
        {"any", RDPA_IC_ANY},
        {"outer_cfi", RDPA_IC_OUTER_CFI},
        {"inner_cfi", RDPA_IC_INNER_CFI},
#ifdef PARSER_BC_MC_SUPPORT
        {"bc", RDPA_IC_BC},
        {"mc", RDPA_IC_MC},
        {"mc_l3", RDPA_IC_MC_L3},
#endif
#if defined(RDP_UFC) && defined(GENERIC_CLASS_EXTRA_LKP)
        {"generic_class_extra_lkp", RDPA_IC_GENERIC_CLASS_EXTRA_LKP},
#endif
        {NULL, 0}
    }
};

const bdmf_attr_enum_table_t rdpa_ic_type_enum_table =
{
    .type_name = "configuration_type", .help = "Configuration type - ACL/FLOW/QOS/generic_filter",
    .values = {
        {"acl", RDPA_IC_TYPE_ACL},
        {"flow", RDPA_IC_TYPE_FLOW},
        {"qos", RDPA_IC_TYPE_QOS},
        {"generic_filter", RDPA_IC_TYPE_GENERIC_FILTER},
        {NULL, 0}
    }
};

static const bdmf_attr_enum_table_t rdpa_classification_acl_mode_enum_table =
{
    .type_name = "acl_mode", .help = "ACL action list mode Black/White",
    .values = {
        {"black", RDPA_ACL_MODE_BLACK},
        {"white", RDPA_ACL_MODE_WHITE},
        {NULL, 0}
    }
};

const bdmf_attr_enum_table_t rdpa_traffic_level_enum_table =
{
    .type_name = "traffic_level",
    .values =
    {
        {"all_traffic", RDPA_ALL_TRAFFIC},
        {"flow_miss_traffic", RDPA_FLOW_MISSED_TRAFFIC},
#if defined(GENERIC_CLASS_EXTRA_LKP)
        {"all_traffic_rx", RDPA_ALL_TRAFFIC_RX},
#endif
        {NULL, 0}
    }
};

static struct bdmf_object *ic_objects[RDD_IC_RULE_CFG_TABLE_SIZE];

static int delete_rdd_flow(struct bdmf_object *mo, rdpa_ic_key_t *entry_key, int index,
    struct ingress_classifier *rule);
static void update_key_volatile_fields(const ic_drv_priv_t *priv, const rdpa_ic_key_t *key,
    rdpa_ic_key_t *modified_key);

static int ingress_class_pre_init(struct bdmf_object *mo)
{
    ic_drv_priv_t *priv = (ic_drv_priv_t *)bdmf_obj_data(mo);

    priv->index = BDMF_INDEX_UNASSIGNED;
    priv->num_flows = 0;

    DLIST_INIT(&priv->rules);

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
static int ingress_class_post_init(struct bdmf_object *mo)
{
    ic_drv_priv_t *priv = (ic_drv_priv_t *)bdmf_obj_data(mo);

    if (priv->index == BDMF_INDEX_UNASSIGNED)
        return BDMF_ERR_PARM;

    ic_objects[priv->index] = mo;

    /* set object name */
    snprintf(mo->name, sizeof(mo->name), "ingress_class/index=%ld", priv->index);

    ingress_class_post_init_ex(mo);

    return 0;
}

static struct {
    rdpa_ic_gen_rule_cfg_t cfg;
    int ref_cnt;
} gen_rule_cfg_arr[NUM_OF_GENERIC_RULE_CFG] = {};

static const bdmf_attr_enum_table_t rdpa_offset_type_enum_table =
{
    .type_name = "offset_type", .help = "Generic rule type",
    .values = {
        {"L2", RDPA_OFFSET_L2},
        {"L3", RDPA_OFFSET_L3},
        {"L4", RDPA_OFFSET_L4},
        {NULL, 0}
    }
};

#define generic_rule_cfg_arr_dump() _generic_rule_cfg_arr_dump(__FUNCTION__, __LINE__)
static void _generic_rule_cfg_arr_dump(const char *func, int line)
{
    int i;

    if (bdmf_global_trace_level < bdmf_trace_level_debug)
        return;

    bdmf_trace("%s:%d   Generic rules table:\n=======================================================\n",
        func, line);
    for (i = 0; i < NUM_OF_GENERIC_RULE_CFG; i++)
    {
        bdmf_trace("Index %d ", i);
        if (!gen_rule_cfg_arr[i].ref_cnt)
        {
            bdmf_trace("NOT IN USE\n");
            continue;
        }
        bdmf_trace("\n\tType %s, Offset %d, mask 0x%x, ref_cnt %d\n",
            bdmf_attr_get_enum_text_hlp(&rdpa_offset_type_enum_table, gen_rule_cfg_arr[i].cfg.type),
            gen_rule_cfg_arr[i].cfg.offset, gen_rule_cfg_arr[i].cfg.mask, gen_rule_cfg_arr[i].ref_cnt);
    }
    bdmf_trace("\n");
}

static inline int rdpa_ic_key_compare_same(ic_drv_priv_t *priv, rdpa_ic_key_t *old_key, rdpa_ic_key_t *new_key)
{
    return memcmp(old_key, new_key, sizeof(rdpa_ic_key_t)) == 0;
}

static int generic_rule_cfg_idx_get(bdmf_index generic_num, rdpa_ic_gen_rule_cfg_t *gen_rule_cfg)
{
#ifndef RDP_UFC
    int i;
#endif
    int idx = BDMF_INDEX_UNASSIGNED;

    if (gen_rule_cfg->offset & 0x1)
    {
        BDMF_TRACE_ERR("Offset value must be even\n");
        return BDMF_INDEX_UNASSIGNED;
    }
#ifndef RDP_UFC
    for (i = 0; i < NUM_OF_GENERIC_RULE_CFG; i++)
    {
        if (!gen_rule_cfg_arr[i].ref_cnt)
        {
            if (idx == BDMF_INDEX_UNASSIGNED)
                idx = i;
            continue;
        }
        if (!memcmp(&gen_rule_cfg_arr[i], gen_rule_cfg, sizeof(rdpa_ic_gen_rule_cfg_t)))
        {
            idx = i;
            break;
        }
    }
#else
    if ((!gen_rule_cfg_arr[generic_num].ref_cnt) ||
        (!memcmp(&gen_rule_cfg_arr[generic_num], gen_rule_cfg, sizeof(rdpa_ic_gen_rule_cfg_t))))
    {
        idx = generic_num;
    }
#endif
    if (idx != BDMF_INDEX_UNASSIGNED)
    {
        if (!gen_rule_cfg_arr[idx].ref_cnt++)
            memcpy(&gen_rule_cfg_arr[idx], gen_rule_cfg, sizeof(rdpa_ic_gen_rule_cfg_t));
    }

    generic_rule_cfg_arr_dump();
    return idx;
}

static void generic_rule_cfg_idx_put(int *idx)
{
    gen_rule_cfg_arr[*idx].ref_cnt--;
    *idx = BDMF_INDEX_UNASSIGNED;
}

static void ingress_class_destroy(struct bdmf_object *mo)
{
    ic_drv_priv_t *priv = (ic_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_ic_cfg_t *cfg = &priv->cfg;
    struct ingress_classifier *rule, *rule_tmp;

    if (ic_objects[priv->index] != mo)
        return;

    /* Update sa mac ref count */
    if (cfg->field_mask & RDPA_IC_MASK_SRC_MAC)
        sa_mac_use_count_down();

    DLIST_FOREACH_SAFE(rule, &priv->rules, list, rule_tmp)
        delete_rdd_flow(mo, &rule->entry_key, rule->index, rule);

    BUG_ON(!DLIST_EMPTY(&priv->rules));

    ic_objects[priv->index] = NULL;

    if (priv->gen_rule_idx1 != BDMF_INDEX_UNASSIGNED)
        generic_rule_cfg_idx_put(&priv->gen_rule_idx1);
    if (priv->gen_rule_idx2 != BDMF_INDEX_UNASSIGNED)
        generic_rule_cfg_idx_put(&priv->gen_rule_idx2);
    if (priv->gen_rule_idx3 != BDMF_INDEX_UNASSIGNED)
        generic_rule_cfg_idx_put(&priv->gen_rule_idx3);
    if (priv->gen_rule_idx4 != BDMF_INDEX_UNASSIGNED)
        generic_rule_cfg_idx_put(&priv->gen_rule_idx4);
    generic_rule_cfg_arr_dump();
}

static bdmf_error_t rdpa_ic_result_to_ic_context(uint32_t context_id, rdpa_ic_result_t *result,
    bdmf_boolean iptv, rdpa_ic_cfg_t *cfg, rdd_ic_context_t *context)
{
    bdmf_error_t rc;

    rc = rdpa_map_to_rdd_classifier_ex(rdpa_dir_ds, result, context, iptv, 1, cfg->type, 0, cfg);
    if (rc)
        BDMF_TRACE_RET(rc, "Mapping RDPA context to rdd context failed\n");
    return BDMF_ERR_OK;
}

static void update_key_volatile_fields(const ic_drv_priv_t *priv, const rdpa_ic_key_t *key, rdpa_ic_key_t *modified_key)
{
    memcpy(modified_key, key, sizeof(rdpa_ic_key_t));
#if CHIP_VER >= RDP_GEN_60
    if (priv->cfg.field_mask & RDPA_IC_MASK_OUTER_TPID)
    {
        /* Valid TPID_idx 1-6; -1 means no matching TPID; 0 is Invalid index */
        int ret_idx = rdpa_system_tpid_idx_get(key->outer_tpid);
        if (ret_idx == -1)
            modified_key->outer_tpid_idx = 0;
        else
            modified_key->outer_tpid_idx = ret_idx;
    }
    if (priv->cfg.field_mask & RDPA_IC_MASK_INNER_TPID)
    {
        int ret_idx = rdpa_system_tpid_idx_get(key->inner_tpid);
        if (ret_idx == -1)
            modified_key->inner_tpid_idx = 0;
        else
            modified_key->inner_tpid_idx = ret_idx;
    }
#endif
#if CHIP_VER >= RDP_GEN_60
#if defined(GENERIC_CLASS_EXTRA_LKP)
    if (priv->cfg.generic_filter_location == RDPA_ALL_TRAFFIC_RX)
    {
        modified_key->reserved_generic_class_extra_lkp = 1;
    }
#endif
#endif
}

static bdmf_error_t configure_rdd_flow(struct bdmf_object *mo, rdpa_ic_info_t *info, bdmf_index index)
{
    ic_drv_priv_t *priv = (ic_drv_priv_t *)bdmf_obj_data(mo);
    bdmf_error_t rc = BDMF_ERR_OK;
    rdpa_ic_key_t key;

    rdd_ic_context_t rdd_context = {};


    if ((priv->cfg.field_mask & RDPA_IC_MASK_DSCP) && (priv->cfg.field_mask & RDPA_IC_MASK_TOS))
        BDMF_TRACE_RET(BDMF_ERR_INVALID_OP, "Can't use tos+dscp fields!");

    if ((priv->cfg.type == RDPA_IC_TYPE_GENERIC_FILTER) && (info->result.action == rdpa_forward_action_forward))
        BDMF_TRACE_RET(BDMF_ERR_INVALID_OP, "Can't configure generic rule + action forward!");
    if ((priv->cfg.type == RDPA_IC_TYPE_GENERIC_FILTER) && (info->result.action == rdpa_forward_action_none))
    {
        info->result.action = rdpa_forward_action_skip;
    }

    update_key_volatile_fields(priv, &info->key, &key);

    /* Map RDPA context to RDD context */
    rc = rdpa_ic_result_to_ic_context(index, &info->result, 0, &priv->cfg, &rdd_context);
    rc = rc ? rc : rdpa_ic_rdd_rule_add(priv, index, &key, &rdd_context);

    return rc;
}

static int delete_rdd_flow(struct bdmf_object *mo, rdpa_ic_key_t *entry_key, int index, struct ingress_classifier *rule)
{
    ic_drv_priv_t *priv = (ic_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_ic_key_t key;
    int rc = 0;

    update_key_volatile_fields(priv, entry_key, &key);

    if (key.port_ingress_obj)
    {
        port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(key.port_ingress_obj);
        key.reserved_ingress_rdd_vport = PORT_OBJECT_VPORT_GET(port);
    }

    rc = rdpa_ic_rdd_rule_delete(priv, &key, index);
    if (rc)
    {
        BDMF_TRACE_ERR("Can't remove ingress classification rule, priority %d. rdd_error = %d\n",
            rdpa_ic_get_prty(priv), rc);
    }


    /* We cannot delete ingress classifcation context, but we can change it by copying unmatched result (action will
     * be "drop"). */
    rdpa_ic_result_delete(index);

    classification_ctx_index_put(index);

    if (rule)
    {
        DLIST_REMOVE(rule, list);
        bdmf_free(rule);
    }
    return rc;
}

struct ingress_classifier *__ic_flow_find_by_index(struct bdmf_object *mo, bdmf_index index)
{
    ic_drv_priv_t *priv = (ic_drv_priv_t *)bdmf_obj_data(mo);
    struct ingress_classifier *rule_tmp, *rule = NULL;

    DLIST_FOREACH_SAFE(rule, &priv->rules, list, rule_tmp)
    {
        if (rule->index == index)
        {
            break;
        }
    }
    return rule;
}

/* "flow" attribute "read" callback */
static int ingress_class_attr_flow_read(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, void *val,
    uint32_t size)
{
    ic_drv_priv_t *priv = (ic_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_ic_info_t  *info = (rdpa_ic_info_t  *)val;
    struct ingress_classifier *rule = NULL;
    rdd_ic_context_t context = {};
    int rc;

    rule = __ic_flow_find_by_index(mo, index);
    if (!rule)
        return BDMF_ERR_NOENT;
    info->key = rule->entry_key;

    rc = rdpa_ic_rdd_rule_get(priv, index, &context);
    if (rc)
        return rc;

    rc = rdpa_map_from_rdd_classifier_ex(rdpa_dir_ds, &info->result, &context,
        priv->cfg.type == RDPA_IC_TYPE_QOS ? 1 : 0, &priv->cfg);
    if (rc)
        BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "failed mapping flow error %d\n", rc);


    return 0;
}

/* "flow" attribute write callback */
static int ingress_class_attr_flow_write(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, const void *val, uint32_t size)
{
    ic_drv_priv_t *priv = (ic_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_ic_info_t  *info = (rdpa_ic_info_t  *)val;
    struct ingress_classifier *rule = NULL;
    rdpa_ic_key_t  key;
    rdd_ic_context_t rdd_context = {};
    bdmf_error_t rc;

    if (mo->state != bdmf_state_active)
        return BDMF_ERR_INVALID_OP;

    if (index >= RDPA_USER_MAX_IC_RESULTS)
        return BDMF_ERR_RANGE;

    rule = __ic_flow_find_by_index(mo, index);
    if (!rule)
        BDMF_TRACE_RET(BDMF_ERR_NO_MORE, "Can't find flow index %d\n", (int)index);

    memcpy(&key, &rule->entry_key, sizeof(rdpa_ic_key_t));

    if (!rdpa_ic_key_compare_same(priv, &key, &info->key))
        BDMF_TRACE_RET(BDMF_ERR_PERM, "Key flow modification is not allowed!\n");

    rc = rdpa_ic_result_to_ic_context(index, &info->result, 0, &priv->cfg, &rdd_context);
    rc = rc ? rc : rdpa_ic_rdd_rule_modify(priv, index, &key, &rdd_context);

    return rc;
}

/* "flow" attribute add callback */
static int ingress_class_attr_flow_add(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index *index, const void *val,
    uint32_t size)
{
    ic_drv_priv_t *priv = (ic_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_ic_info_t *info = (rdpa_ic_info_t *)val;
    struct ingress_classifier *rule_tmp, *rule = NULL;
    int rc, idx, is_rdd_flow_added = 0;

    DLIST_FOREACH_SAFE(rule, &priv->rules, list, rule_tmp)
    {
        if (rdpa_ic_key_compare_same(priv, &rule->entry_key, &info->key))
        {
            BDMF_TRACE_RET(BDMF_ERR_PARM, "Ingress classifier key already configured in ingress_class/index=%d "
                "flow[%d]\n", (int)priv->index, (int)rule->index);
        }
    }

    rc = classification_ctx_index_get(rdpa_flow_ic_type, &idx);
    if (rc < 0)
        BDMF_TRACE_RET(BDMF_ERR_NOMEM, "Cannot get free classification context index\n");

    rc = configure_rdd_flow(mo, info, idx);
    if (rc)
    {
        BDMF_TRACE_ERR("Cannot configure classification context to RDD. error = %s\n", bdmf_strerror(rc));
        goto error;
    }
    is_rdd_flow_added = 1;
    rule = bdmf_alloc(sizeof(*rule));
    if (!rule)
    {
        BDMF_TRACE_ERR("Can't allocate rule list entry");
        goto error;
    }

    rule->entry_key = info->key;
    rule->index = idx;

    DLIST_INSERT_HEAD(&priv->rules, rule, list);

    priv->num_flows++;

    /* set the created flow index, to return */
    *index = rule->index;
    return 0;

error:
    if (is_rdd_flow_added)
        delete_rdd_flow(mo, &info->key, idx, rule);
    classification_ctx_index_put(idx);

    return rc;
}

/* "flow" attribute delete callback */
static int ingress_class_attr_flow_delete(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index)
{
    ic_drv_priv_t *priv = (ic_drv_priv_t *)bdmf_obj_data(mo);
    struct ingress_classifier *rule = NULL;
    int rc = 0;

    if (mo->state != bdmf_state_active)
        return BDMF_ERR_INVALID_OP;

    rule = __ic_flow_find_by_index(mo, index);
    if (!rule)
        BDMF_TRACE_RET(BDMF_ERR_NO_MORE, "Can't find flow index %d\n", (int)index);

    delete_rdd_flow(mo, &rule->entry_key, rule->index, rule);

    priv->num_flows--;

    return rc;
}

/* "flow" attribute find callback.
 * Updates *index, can update *val as well
 */
static int ingress_class_attr_flow_find(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index *index,
    void *val, uint32_t size)
{
    ic_drv_priv_t *priv = (ic_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_ic_info_t  *info = (rdpa_ic_info_t  *)val;
    struct ingress_classifier *rule_tmp, *rule = NULL;
    rdd_ic_context_t context = {};
    int rc = 0;

    if (mo->state != bdmf_state_active)
        return BDMF_ERR_INVALID_OP;

    DLIST_FOREACH_SAFE(rule, &priv->rules, list, rule_tmp)
    {
        if (rdpa_ic_key_compare_same(priv, &rule->entry_key, &info->key))
            break;
    }

    if (!rule)
    {
        BDMF_TRACE_DBG("Can't find specified key\n");
        return BDMF_ERR_NO_MORE;
    }

    *index = rule->index;

    {
        rc = rdpa_ic_rdd_rule_get(priv, rule->index, &context);
        rc = rc ? rc : rdpa_map_from_rdd_classifier(rdpa_dir_ds, &info->result, &context,
            priv->cfg.type == RDPA_IC_TYPE_QOS ? 1 : 0);
    }

    return rc;
}

static int ingress_class_attr_flow_get_next(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index *index)
{
    int i = *index == BDMF_INDEX_UNASSIGNED ? 0 : *index + 1;
    int max = RDPA_USER_MAX_IC_RESULTS;
    struct ingress_classifier *rule = NULL;

    for (; i < max; i++)
    {
        rule = __ic_flow_find_by_index(mo, i);
        if (rule)
        {
            *index = i;
            return 0;
        }
    }

    return BDMF_ERR_NO_MORE;
}

static int ingress_class_attr_flow_stat_read(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, void *val,
    uint32_t size)
{
    uint32_t rc;
    struct ingress_classifier *rule = NULL;

    rule = __ic_flow_find_by_index(mo, index);
    if (!rule)
        return BDMF_ERR_NOENT;

    rc = ingress_class_attr_flow_stat_read_ex(index, (rdpa_stat_t *)val);
    return rc;
}


static int validate_index(bdmf_index *index)
{
    int i;
    int arr_len = ARRAY_LENGTH(ic_objects);

    /* find empty index */
    if (*index < 0)
    {
        for (i = 0; i < arr_len; i++)
        {
            if (!ic_objects[i])
            {
                *index = i;
                break;
            }
        }
        if (i == arr_len)
            BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "Ingress classification configuration parameters table full\n");
    }
    else
    {
        if (*index >= arr_len)
            BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "Ingress classification index %d is out of range\n", (*(int *)index));

        if (ic_objects[*index])
        {
            BDMF_TRACE_RET(BDMF_ERR_PARM, "Ingress class index %d already in use\n",
                (*(int *)index));
        }
    }
    return 0;
}

static int ingress_class_attr_cfg_read(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, void *val,
    uint32_t size)
{
    ic_drv_priv_t *priv = (ic_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_ic_cfg_t *cfg = (rdpa_ic_cfg_t *)val;

    *cfg = priv->cfg;
    
#if CHIP_VER >= RDP_GEN_60
#if defined(GENERIC_CLASS_EXTRA_LKP)
    cfg->field_mask &= ~RDPA_IC_MASK_GENERIC_CLASS_EXTRA_LKP;
#endif
#endif

    return 0;
}

/* "cfg" attribute write callback */
static int ingress_class_attr_cfg_write(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, const void *val, uint32_t size)
{
    ic_drv_priv_t *priv = (ic_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_ic_cfg_t  *cfg = (rdpa_ic_cfg_t  *)val;
    int prty;
    rdpa_ic_cfg_t  old_cfg = priv->cfg;
    int rc = 0;
    int i;
    int arr_len = ARRAY_LENGTH(ic_objects);

    rc = validate_index(&priv->index);
    if (rc)
        return rc;

    priv->gen_rule_idx1 = BDMF_INDEX_UNASSIGNED;
    priv->gen_rule_idx2 = BDMF_INDEX_UNASSIGNED;
    priv->gen_rule_idx3 = BDMF_INDEX_UNASSIGNED;
    priv->gen_rule_idx4 = BDMF_INDEX_UNASSIGNED;

    /* Before we start configuration, update configuration info in the object data.
     * The old value will be restored in case of failure */
    priv->cfg = *cfg;

#if CHIP_VER >= RDP_GEN_60
#if defined(GENERIC_CLASS_EXTRA_LKP)
    priv->cfg.field_mask |= RDPA_IC_MASK_GENERIC_CLASS_EXTRA_LKP;
#endif
#endif

    prty = rdpa_ic_get_prty(priv);

    /*check that no object with same type and same prty exist */
    for (i = 0; i < arr_len; i++)
    {
        if (ic_objects[i])
        {
            ic_drv_priv_t *data = (ic_drv_priv_t *)bdmf_obj_data(ic_objects[i]);

#if CHIP_VER < RDP_GEN_60
            if (cfg->type != RDPA_IC_TYPE_GENERIC_FILTER)
            {
                if (cfg->type == data->cfg.type && prty == rdpa_ic_get_prty(data))
                {
                    BDMF_TRACE_ERR("Can't configure two classification with same type and same priority\n");
                    rc = BDMF_ERR_PARM;
                    goto error;
                }
            }
            else
#endif

            if (cfg->type == data->cfg.type && cfg->generic_filter_location == data->cfg.generic_filter_location &&
                prty == rdpa_ic_get_prty(data) && cfg->field_mask == data->cfg.field_mask)
            {
                BDMF_TRACE_ERR("Can't configure two classification with same type and same priority\n");
                rc = BDMF_ERR_PARM;
                goto error;
            }
        }
    }

    if (priv->cfg.field_mask & RDPA_IC_MASK_GENERIC_1)
    {
        priv->gen_rule_idx1 = generic_rule_cfg_idx_get(0, &cfg->gen_rule_cfg1);
        if (priv->gen_rule_idx1 == BDMF_INDEX_UNASSIGNED)
        {
            BDMF_TRACE_ERR("No available generic rule slot for first generic rule\n");
            rc = BDMF_ERR_INTERNAL;
            goto error;
        }
        rc = rdpa_ic_rdd_generic_rule_cfg(priv, 0, &cfg->gen_rule_cfg1);
        if (rc)
        {
            BDMF_TRACE_ERR("No available generic rule slot for first generic rule. err: %d\n", rc);
            goto error;
        }
    }
    if (priv->cfg.field_mask & RDPA_IC_MASK_GENERIC_2)
    {
        priv->gen_rule_idx2 = generic_rule_cfg_idx_get(1, &cfg->gen_rule_cfg2);
        if (priv->gen_rule_idx2 == BDMF_INDEX_UNASSIGNED)
        {
            BDMF_TRACE_ERR("No available generic rule slot for second generic rule\n");
            rc = BDMF_ERR_INTERNAL;
            goto error;
        }
        rc = rdpa_ic_rdd_generic_rule_cfg(priv, 1, &cfg->gen_rule_cfg2);
        if (rc)
        {
            BDMF_TRACE_ERR("No available generic rule slot for second generic rule. err: %d\n", rc);
            goto error;
        }
    }
#if defined(RDP_UFC)
    if (priv->cfg.field_mask & RDPA_IC_MASK_GENERIC_3)
    {
        priv->gen_rule_idx3 = generic_rule_cfg_idx_get(2, &cfg->gen_rule_cfg3);
        if (priv->gen_rule_idx3 == BDMF_INDEX_UNASSIGNED)
        {
            BDMF_TRACE_ERR("No available generic rule slot for third generic rule\n");
            rc = BDMF_ERR_INTERNAL;
            goto error;
        }
        rc = rdpa_ic_rdd_generic_rule_cfg(priv, 2, &cfg->gen_rule_cfg3);
        if (rc)
        {
            BDMF_TRACE_ERR("No available generic rule slot for third generic rule. err: %d\n", rc);
            goto error;
        }
    }
    if (priv->cfg.field_mask & RDPA_IC_MASK_GENERIC_4)
    {
        priv->gen_rule_idx4 = generic_rule_cfg_idx_get(3, &cfg->gen_rule_cfg4);
        if (priv->gen_rule_idx4 == BDMF_INDEX_UNASSIGNED)
        {
            BDMF_TRACE_ERR("No available generic rule slot for fourth generic rule\n");
            rc = BDMF_ERR_INTERNAL;
            goto error;
        }
        rc = rdpa_ic_rdd_generic_rule_cfg(priv, 3, &cfg->gen_rule_cfg4);
        if (rc)
        {
            BDMF_TRACE_ERR("No available generic rule slot for fourth generic rule. err: %d\n", rc);
            goto error;
        }
    }
#endif

    /* Update the sa lookup ref count*/
    if (priv->cfg.field_mask & RDPA_IC_MASK_SRC_MAC)
        sa_mac_use_count_up();

    return 0;

error:

    if (priv->gen_rule_idx1 != BDMF_INDEX_UNASSIGNED)
        generic_rule_cfg_idx_put(&priv->gen_rule_idx1);
    if (priv->gen_rule_idx2 != BDMF_INDEX_UNASSIGNED)
        generic_rule_cfg_idx_put(&priv->gen_rule_idx2);
    if (priv->gen_rule_idx3 != BDMF_INDEX_UNASSIGNED)
        generic_rule_cfg_idx_put(&priv->gen_rule_idx3);
    if (priv->gen_rule_idx4 != BDMF_INDEX_UNASSIGNED)
        generic_rule_cfg_idx_put(&priv->gen_rule_idx4);
    priv->cfg = old_cfg;
    priv->hit_action = 0;
    priv->miss_action = 0;
    return rc;
}

/* "flush" attribute "write" callback */
static int ingress_class_attr_flush_write(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, const void *val, uint32_t size)
{
    ic_drv_priv_t *priv = (ic_drv_priv_t *)bdmf_obj_data(mo);
    struct ingress_classifier *rule, *rule_tmp;

    DLIST_FOREACH_SAFE(rule, &priv->rules, list, rule_tmp)
        delete_rdd_flow(mo, &rule->entry_key, rule->index, rule);

    priv->num_flows = 0;

    return 0;
}

/* generic_rule aggregate type */
struct bdmf_aggr_type generic_rule_type = {
    .name = "generic_rule", .struct_name = "rdpa_ic_gen_rule_cfg_t",
    .help = "Generic rule",
    .size = sizeof(rdpa_ic_gen_rule_cfg_t),
    .fields = (struct bdmf_attr[]) {
        { .name = "type", .help = "Packet offset type - L2/L3/L4", .type = bdmf_attr_enum,
            .ts.enum_table = &rdpa_offset_type_enum_table,
            .size = sizeof(rdpa_offset_t), .offset = offsetof(rdpa_ic_gen_rule_cfg_t, type)
        },
        { .name = "offset", .help = "Packet offset (according to offset type, must be aligned to 2)",
            .type = bdmf_attr_number, .size = sizeof(uint32_t), .offset = offsetof(rdpa_ic_gen_rule_cfg_t, offset),
        },
        { .name = "mask", .help = "32-bit key mask", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ic_gen_rule_cfg_t, mask),
            .flags = BDMF_ATTR_HEX_FORMAT | BDMF_ATTR_DEPRECATED
        },
        BDMF_ATTR_LAST
    }
};
DECLARE_BDMF_AGGREGATE_TYPE(generic_rule_type);

/* classification_mask aggregate type */
struct bdmf_aggr_type class_configuration_type = {
    .name = "class_configuration", .struct_name = "rdpa_ic_cfg_t",
    .help = "class configuration",
    .size = sizeof(rdpa_ic_cfg_t),
    .fields = (struct bdmf_attr[])
    {
        { .name = "type", .help = "Mask type - ACL/Flow/QoS/IP_flow", .type = bdmf_attr_enum,
            .ts.enum_table = &rdpa_ic_type_enum_table,
            .size = sizeof(rdpa_ic_type), .offset = offsetof(rdpa_ic_cfg_t , type)
        },
        { .name = "fields", .help = "Fields used for classification",
            .type = bdmf_attr_enum_mask, .size = sizeof(uint64_t), .ts.enum_table = &rdpa_ic_fields_enum_table,
            .offset = offsetof(rdpa_ic_cfg_t , field_mask), .flags = BDMF_ATTR_UNSIGNED,
        },
        { .name = "prty", .help = "Classification priority (higher value stands for higher priority)",
            .type = bdmf_attr_number,
            .size = sizeof(uint32_t), .offset = offsetof(rdpa_ic_cfg_t , prty), .min_val = 0,
            .max_val = RDPA_IC_MAX_PRIORITY,
        },
        { .name = "acl_mode", .help = "ACL Black/White list",
            .type = bdmf_attr_enum, .ts.enum_table = &rdpa_classification_acl_mode_enum_table,
            .size = sizeof(rdpa_acl_mode), .offset = offsetof(rdpa_ic_cfg_t , acl_mode),
        },
        { .name = "generic_rule_1", .help = "Generic rule #1 (allows masking by L2/L3/L4 at specified offset",
            .type = bdmf_attr_aggregate, .ts.aggr_type_name = "generic_rule",
            .offset = offsetof(rdpa_ic_cfg_t, gen_rule_cfg1),
        },
        { .name = "generic_rule_2", .help = "Generic rule #2 (allows masking by L2/L3/L4 at specified offset",
            .type = bdmf_attr_aggregate, .ts.aggr_type_name = "generic_rule",
            .offset = offsetof(rdpa_ic_cfg_t, gen_rule_cfg2),
        },
#if defined(RDP_UFC)
        { .name = "generic_rule_3", .help = "Generic rule #3 (allows masking by L2/L3/L4 at specified offset",
            .type = bdmf_attr_aggregate, .ts.aggr_type_name = "generic_rule",
            .offset = offsetof(rdpa_ic_cfg_t, gen_rule_cfg3),
        },
        { .name = "generic_rule_4", .help = "Generic rule #4 (allows masking by L2/L3/L4 at specified offset",
            .type = bdmf_attr_aggregate, .ts.aggr_type_name = "generic_rule",
            .offset = offsetof(rdpa_ic_cfg_t, gen_rule_cfg4),
        },
#endif
        { .name = "generic_filter_location", .help = "All traffic, Only flow missed traffic or all rx traffix",
            .type = bdmf_attr_enum, .ts.enum_table = &rdpa_traffic_level_enum_table,
            .size = sizeof(rdpa_filter_location_t),
            .offset = offsetof(rdpa_ic_cfg_t, generic_filter_location),
        },
        BDMF_ATTR_LAST
    }
};
DECLARE_BDMF_AGGREGATE_TYPE(class_configuration_type);

/* classification_key aggregate type */
struct bdmf_aggr_type classification_key_type = {
    .name = "classification_key", .struct_name = "rdpa_ic_key_t",
    .help = "classification Key",
    .size = sizeof(rdpa_ic_key_t),
    .fields = (struct bdmf_attr[])
    {
        {.name = "src_ip", .help = "Source IPv4/IPv6 address", .size = sizeof(bdmf_ip_t),
            .type = bdmf_attr_ip_addr, .offset = offsetof(rdpa_ic_key_t , src_ip)
        },
        {.name = "src_ip_mask", .help = "Source IPv4/IPv6 address mask", .size = sizeof(bdmf_ip_t),
            .type = bdmf_attr_ip_addr, .offset = offsetof(rdpa_ic_key_t , src_ip_mask)
        },
        {.name = "dst_ip", .help = "Destination IPv4/IPv6 address", .size = sizeof(bdmf_ip_t),
            .type = bdmf_attr_ip_addr, .offset = offsetof(rdpa_ic_key_t , dst_ip)
        },
        {.name = "dst_ip_mask", .help = "Destination IPv4/IPv6 address mask", .size = sizeof(bdmf_ip_t),
            .type = bdmf_attr_ip_addr, .offset = offsetof(rdpa_ic_key_t , dst_ip_mask)
        },
        {.name = "src_port", .help = "Source port", .size = sizeof(uint16_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ic_key_t , src_port),
            .flags = BDMF_ATTR_UNSIGNED
        },
        {.name = "src_port_mask", .help = "Source port mask", .size = sizeof(uint16_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ic_key_t , src_port_mask),
            .flags = BDMF_ATTR_UNSIGNED
        },
        {.name = "dst_port", .help = "Destination port", .size = sizeof(uint16_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ic_key_t , dst_port),
            .flags = BDMF_ATTR_UNSIGNED
        },
        {.name = "dst_port_mask", .help = "Destination port mask", .size = sizeof(uint16_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ic_key_t , dst_port_mask),
            .flags = BDMF_ATTR_UNSIGNED
        },
        {.name = "protocol", .help = "IP protocol", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ic_key_t , protocol),
            .flags = BDMF_ATTR_UNSIGNED
        },
        {.name = "outer_vid", .help = "Outer VID", .size = sizeof(uint16_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ic_key_t , outer_vid)
        },
        {.name = "inner_vid", .help = "Inner VID", .size = sizeof(uint16_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ic_key_t , inner_vid)
        },
        {.name = "dst_mac", .help = "Destination mac", .size = sizeof(bdmf_mac_t),
            .type = bdmf_attr_ether_addr, .offset = offsetof(rdpa_ic_key_t , dst_mac)
        },
        {.name = "dst_mac_mask", .help = "Destination mac mask", .size = sizeof(bdmf_mac_t),
            .type = bdmf_attr_ether_addr, .offset = offsetof(rdpa_ic_key_t , dst_mac_mask)
        },
        {.name = "src_mac", .help = "Source mac", .size = sizeof(bdmf_mac_t),
            .type = bdmf_attr_ether_addr, .offset = offsetof(rdpa_ic_key_t , src_mac)
        },
        {.name = "src_mac_mask", .help = "Source mac mask", .size = sizeof(bdmf_mac_t),
            .type = bdmf_attr_ether_addr, .offset = offsetof(rdpa_ic_key_t , src_mac_mask)
        },
        {.name = "etype", .help = "Etype", .size = sizeof(uint16_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ic_key_t , etype),
            .flags = BDMF_ATTR_HEX_FORMAT
        },
        {.name = "tos", .help = "TOS value", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ic_key_t , tos),
            .min_val = 0, .max_val = 255, .flags = BDMF_ATTR_UNSIGNED,
        },
        {.name = "tos_mask", .help = "TOS mask", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ic_key_t , tos_mask),
            .min_val = 0, .max_val = 255, .flags = BDMF_ATTR_UNSIGNED,
        },
        {.name = "dscp", .help = "DSCP value", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ic_key_t , dscp),
            .min_val = 0, .max_val = 63,
            .flags = BDMF_ATTR_DEPRECATED,
        },
        {.name = "ssid", .help = "SSID", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ic_key_t , ssid)
        },
        { .name = "port_ingress_obj", .help = "Port object handle", .size = sizeof(bdmf_object_handle),
            .ts.ref_type_name = "port", .flags = BDMF_ATTR_NO_REF_USE,
            .type = bdmf_attr_object, .offset = offsetof(rdpa_ic_key_t, port_ingress_obj),
        },
        {.name = "outer_pbit", .help = "Outer pbit", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ic_key_t , outer_pbits),
            .min_val = 0, .max_val = 7,
        },
        {.name = "outer_pbit_mask", .help = "Outer pbit mask", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ic_key_t , outer_pbits_mask),
            .min_val = 0, .max_val = 7,
        },
        {.name = "inner_pbit", .help = "Inner pbit", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ic_key_t , inner_pbits),
            .min_val = 0, .max_val = 7,
        },
        {.name = "inner_pbit_mask", .help = "Inner pbit mask", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ic_key_t , inner_pbits_mask),
            .min_val = 0, .max_val = 7,
        },
        {.name = "outer_cfi", .help = "Outer cfi", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ic_key_t , outer_cfi),
            .min_val = 0, .max_val = 1,
        },
        {.name = "inner_cfi", .help = "Inner cfi", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ic_key_t , inner_cfi),
            .min_val = 0, .max_val = 1,
        },
#ifdef PARSER_BC_MC_SUPPORT
        {.name = "bc", .help = "Broadcast", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ic_key_t , bc),
            .min_val = 0, .max_val = 1,
        },
        {.name = "mc", .help = "Multicast", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ic_key_t , mc),
            .min_val = 0, .max_val = 1,
        },
       {.name = "mc_l3", .help = "Multicast L3", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ic_key_t , mc_l3),
            .min_val = 0, .max_val = 1,
        },
#endif
        {.name = "vlan_num", .help = "Number of VLAN's", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ic_key_t , number_of_vlans)
        },
        {.name = "ipv6_label", .help = "ipv6 flow label", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ic_key_t , ipv6_flow_label)
        },
        {.name = "outer_tpid", .help = "Outer TPID", .size = sizeof(uint16_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ic_key_t , outer_tpid),
            .flags = BDMF_ATTR_HEX_FORMAT
        },
        {.name = "inner_tpid", .help = "Inner TPID", .size = sizeof(uint16_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ic_key_t , inner_tpid),
            .flags = BDMF_ATTR_HEX_FORMAT
        },
        {.name = "l3_protocol", .help = "Layer3 protocol", .size = sizeof(rdpa_ic_l3_protocol),
            .type = bdmf_attr_enum, .ts.enum_table = &rdpa_ip_version_enum_table,
            .offset = offsetof(rdpa_ic_key_t , l3_protocol)
        },
        {.name = "generic_key_1", .help = "Key for first generic rule", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ic_key_t , generic_key_1),
            .flags = BDMF_ATTR_HEX_FORMAT
        },
        {.name = "generic_key_2", .help = "Key for second generic rule", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ic_key_t , generic_key_2),
            .flags = BDMF_ATTR_HEX_FORMAT
        },
        {.name = "generic_key_3", .help = "Key for third generic rule", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ic_key_t , generic_key_3),
            .flags = BDMF_ATTR_HEX_FORMAT
        },
        {.name = "generic_key_4", .help = "Key for fourth generic rule", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ic_key_t , generic_key_4),
            .flags = BDMF_ATTR_HEX_FORMAT
        },
        {.name = "gem_flow", .help = "GEM flow", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ic_key_t , gem_flow),
            .min_val = 0, .max_val = 255,
            .flags = BDMF_ATTR_UNSIGNED
        },
        {.name = "generic_mask", .help = "Generic rule mask 1", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ic_key_t , generic_mask),
            .flags = BDMF_ATTR_HEX_FORMAT
        },
        {.name = "generic_mask_2", .help = "Generic rule mask 2", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ic_key_t , generic_mask_2),
            .flags = BDMF_ATTR_HEX_FORMAT
        },
        {.name = "generic_mask_3", .help = "Generic rule mask 3", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ic_key_t , generic_mask_3),
            .flags = BDMF_ATTR_HEX_FORMAT
        },
        {.name = "generic_mask_4", .help = "Generic rule mask 4", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ic_key_t , generic_mask_4),
            .flags = BDMF_ATTR_HEX_FORMAT
        },
        {.name = "network_layer", .help = "select network layer (L2 or L3)", .size = sizeof(rdpa_network_layer_type_t),
            .type = bdmf_attr_enum, .ts.enum_table = &rdpa_network_layer_enum_table,
            .offset = offsetof(rdpa_ic_key_t , network_layer)
        },
#if defined(RDP_UFC) && defined(GENERIC_CLASS_EXTRA_LKP)
        {.name = "generic_class_extra_lkp", .help = "Generic class extra lookup", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ic_key_t, reserved_generic_class_extra_lkp),
            .min_val = 0, .max_val = 1,
        },
#endif
        BDMF_ATTR_LAST
    }
};
DECLARE_BDMF_AGGREGATE_TYPE(classification_key_type);

static int is_result_visible(struct bdmf_object *mo, struct bdmf_attr *ad, const void *val,
        struct bdmf_aggr_type *aggr, struct bdmf_attr *field)
{
    ic_drv_priv_t *priv = (ic_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_ic_result_t *result = (rdpa_ic_result_t *)val;

    if ((!strcmp(field->name, "trap_reason")) && (result->trap_reason == RDPA_VALUE_UNASSIGNED))
        return 0;

    if ((priv->cfg.type == RDPA_IC_TYPE_GENERIC_FILTER) && (result->action != rdpa_forward_action_forward))
    {
        if (!strcmp(field->name, "iq_priority") && result->iq_priority)
            return 1;

#if defined(CONFIG_RNR_HW_FIREWALL)
        if (!strcmp(field->name, "ct_override"))
            return 1;
#endif

        if ((!strcmp(field->name, "action")) || (!strcmp(field->name, "trap_reason")))
            return 1;
        else
            return 0;
    }

    return 1;
}

static int is_cfg_visible(struct bdmf_object *mo, struct bdmf_attr *ad, const void *val,
        struct bdmf_aggr_type *aggr, struct bdmf_attr *field)
{
    ic_drv_priv_t *priv = (ic_drv_priv_t *)bdmf_obj_data(mo);
    if (priv->cfg.type != RDPA_IC_TYPE_GENERIC_FILTER)
    {
        if (!strcmp(field->name, "generic_filter_location"))
            return 0;
    }
#if defined(RDP_UFC)
    if ((!strcmp(field->name, "generic_rule_1") && !(priv->cfg.field_mask & RDPA_IC_MASK_GENERIC_1)) ||
        (!strcmp(field->name, "generic_rule_2") && !(priv->cfg.field_mask & RDPA_IC_MASK_GENERIC_2)) ||
        (!strcmp(field->name, "generic_rule_3") && !(priv->cfg.field_mask & RDPA_IC_MASK_GENERIC_3)) ||
        (!strcmp(field->name, "generic_rule_4") && !(priv->cfg.field_mask & RDPA_IC_MASK_GENERIC_4)))
#else
    if ((!strcmp(field->name, "generic_rule_1") && !(priv->cfg.field_mask & RDPA_IC_MASK_GENERIC_1)) ||
        (!strcmp(field->name, "generic_rule_2") && !(priv->cfg.field_mask & RDPA_IC_MASK_GENERIC_2)))
#endif
    {
        return 0;
    }

    return 1;
}

static int is_key_visible(struct bdmf_object *mo, struct bdmf_attr *ad, const void *val,
        struct bdmf_aggr_type *aggr, struct bdmf_attr *field)
{
    ic_drv_priv_t *priv = (ic_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_ic_info_t  *info = (rdpa_ic_info_t  *)val;

    if (!strcmp(field->name, "src_ip"))
    {
        return (priv->cfg.field_mask & RDPA_IC_MASK_SRC_IP) != 0ULL;
    }
    if (!strcmp(field->name, "src_ip_mask"))
    {
        return (!bdmf_ip_is_zero(&info->key.src_ip_mask)) != 0ULL;
    }
    if (!strcmp(field->name, "dst_ip"))
    {
        return (priv->cfg.field_mask & RDPA_IC_MASK_DST_IP) != 0ULL;
    }
    if (!strcmp(field->name, "dst_ip_mask"))
    {
        return !bdmf_ip_is_zero(&info->key.dst_ip_mask);
    }
    if (!strcmp(field->name, "src_port"))
    {
        return (priv->cfg.field_mask & RDPA_IC_MASK_SRC_PORT) != 0ULL;
    }
    if (!strcmp(field->name, "src_port_mask"))
    {
        return info->key.src_port_mask;
    }
    if (!strcmp(field->name, "dst_port"))
    {
        return (priv->cfg.field_mask & RDPA_IC_MASK_DST_PORT) != 0ULL;
    }
    if (!strcmp(field->name, "dst_port_mask"))
    {
        return info->key.dst_port_mask;
    }
    if (!strcmp(field->name, "protocol"))
    {
        return (priv->cfg.field_mask & RDPA_IC_MASK_IP_PROTOCOL) != 0ULL;
    }
    if (!strcmp(field->name, "outer_vid"))
    {
        return (priv->cfg.field_mask & RDPA_IC_MASK_OUTER_VID) != 0ULL;
    }
    if (!strcmp(field->name, "inner_vid"))
    {
        return (priv->cfg.field_mask & RDPA_IC_MASK_INNER_VID) != 0ULL;
    }
    if (!strcmp(field->name, "dst_mac"))
    {
        return (priv->cfg.field_mask & RDPA_IC_MASK_DST_MAC) != 0ULL;
    }
    if (!strcmp(field->name, "dst_mac_mask"))
    {
        return (!bdmf_mac_is_zero(&info->key.dst_mac_mask)) != 0ULL;
    }
    if (!strcmp(field->name, "src_mac"))
    {
        return (priv->cfg.field_mask & RDPA_IC_MASK_SRC_MAC) != 0ULL;
    }
    if (!strcmp(field->name, "src_mac_mask"))
    {
        return (!bdmf_mac_is_zero(&info->key.src_mac_mask)) != 0ULL;
    }
    if (!strcmp(field->name, "etype"))
    {
        return (priv->cfg.field_mask & RDPA_IC_MASK_ETHER_TYPE) != 0ULL;
    }
    if (!strcmp(field->name, "tos"))
    {
        return (priv->cfg.field_mask & RDPA_IC_MASK_TOS) != 0ULL;
    }
    if (!strcmp(field->name, "tos_mask"))
    {
        return info->key.tos_mask;
    }
    if (!strcmp(field->name, "dscp"))
    {
        return (priv->cfg.field_mask & RDPA_IC_MASK_DSCP) != 0ULL;
    }
    if (!strcmp(field->name, "ssid"))
    {
        return (priv->cfg.field_mask & RDPA_IC_MASK_SSID) != 0ULL;
    }
    if (!strcmp(field->name, "ingress_port"))
    {
        return (priv->cfg.field_mask & RDPA_IC_MASK_INGRESS_PORT) != 0ULL;
    }
    if (!strcmp(field->name, "outer_pbit"))
    {
        return (priv->cfg.field_mask & RDPA_IC_MASK_OUTER_PBIT) != 0ULL;
    }
    if (!strcmp(field->name, "outer_pbit_mask"))
    {
        return info->key.outer_pbits;
    }
    if (!strcmp(field->name, "inner_pbit"))
    {
        return (priv->cfg.field_mask & RDPA_IC_MASK_INNER_PBIT) != 0ULL;
    }
    if (!strcmp(field->name, "inner_pbit_mask"))
    {
        return info->key.inner_pbits;
    }
    if (!strcmp(field->name, "vlan_num"))
    {
        return (priv->cfg.field_mask & RDPA_IC_MASK_NUM_OF_VLANS) != 0ULL;
    }
    if (!strcmp(field->name, "ipv6_label"))
    {
        return (priv->cfg.field_mask & RDPA_IC_MASK_IPV6_FLOW_LABEL) != 0ULL;
    }
    if (!strcmp(field->name, "outer_tpid"))
    {
        return (priv->cfg.field_mask & RDPA_IC_MASK_OUTER_TPID) != 0ULL;
    }
    if (!strcmp(field->name, "inner_tpid"))
    {
        return (priv->cfg.field_mask & RDPA_IC_MASK_INNER_TPID) != 0ULL;
    }
    if (!strcmp(field->name, "outer_cfi"))
    {
        return (priv->cfg.field_mask & RDPA_IC_MASK_OUTER_CFI) != 0ULL;
    }
    if (!strcmp(field->name, "inner_cfi"))
    {
        return (priv->cfg.field_mask & RDPA_IC_MASK_INNER_CFI) != 0ULL;
    }
#ifdef PARSER_BC_MC_SUPPORT
    if (!strcmp(field->name, "bc"))
    {
        return (priv->cfg.field_mask & RDPA_IC_MASK_BC) != 0ULL;
    }
    if (!strcmp(field->name, "mc"))
    {
        return (priv->cfg.field_mask & RDPA_IC_MASK_MC) != 0ULL;
    }
    if (!strcmp(field->name, "mc_l3"))
    {
        return (priv->cfg.field_mask & RDPA_IC_MASK_MC_L3) != 0ULL;
    }
#endif
    if (!strcmp(field->name, "l3_protocol"))
    {
        return (priv->cfg.field_mask & RDPA_IC_MASK_L3_PROTOCOL) != 0ULL;
    }
    if (!strcmp(field->name, "generic_key_1"))
    {
        return (priv->cfg.field_mask & RDPA_IC_MASK_GENERIC_1) != 0ULL;
    }
    if (!strcmp(field->name, "generic_key_2"))
    {
        return (priv->cfg.field_mask & RDPA_IC_MASK_GENERIC_2) != 0ULL;
    }
#if defined(RDP_UFC)
    if (!strcmp(field->name, "generic_key_3"))
    {
        return (priv->cfg.field_mask & RDPA_IC_MASK_GENERIC_3) != 0ULL;
    }
    if (!strcmp(field->name, "generic_key_4"))
    {
        return (priv->cfg.field_mask & RDPA_IC_MASK_GENERIC_4) != 0ULL;
    }
#endif
    if (!strcmp(field->name, "gem_flow"))
    {
        return (priv->cfg.field_mask & RDPA_IC_MASK_GEM_FLOW) != 0ULL;
    }
    if (!strcmp(field->name, "generic_mask"))
    {
        return (priv->cfg.field_mask & RDPA_IC_MASK_GENERIC_1) != 0ULL;
    }
    if (!strcmp(field->name, "generic_mask_2"))
    {
        return (priv->cfg.field_mask & RDPA_IC_MASK_GENERIC_2) != 0ULL;
    }
#if defined(RDP_UFC)
    if (!strcmp(field->name, "generic_mask_3"))
    {
        return (priv->cfg.field_mask & RDPA_IC_MASK_GENERIC_3) != 0ULL;
    }
    if (!strcmp(field->name, "generic_mask_4"))
    {
        return (priv->cfg.field_mask & RDPA_IC_MASK_GENERIC_4) != 0ULL;
    }
#endif
    if (!strcmp(field->name, "network_layer"))
    {
        return (priv->cfg.field_mask & RDPA_IC_MASK_NETWORK_LAYER) != 0ULL;
    }
#if defined(RDP_UFC) && defined(GENERIC_CLASS_EXTRA_LKP)
    if (!strcmp(field->name, "generic_class_extra_lkp"))
    {
        return 0;
    }
#endif
    return 1;
}

/* classification_info aggregate type */
struct bdmf_aggr_type classification_info_type = {
    .name = "class_info", .struct_name = "rdpa_ic_info_t",
    .help = "Classification Info (key+flow_result+qos_result)",
    .size = sizeof(rdpa_ic_info_t),
    .fields = (struct bdmf_attr[]) {
        { .name = "key", .help = "Ingress classifier key", .type = bdmf_attr_aggregate,
            .ts.aggr_type_name = "classification_key", .offset = offsetof(rdpa_ic_info_t , key),
            .is_field_visible = is_key_visible
        },
        { .name = "result", .help = "Ingress classification result", .type = bdmf_attr_aggregate,
            .ts.aggr_type_name = "classification_result", .offset = offsetof(rdpa_ic_info_t , result),
            .is_field_visible = is_result_visible
        },
        BDMF_ATTR_LAST
    }
};
DECLARE_BDMF_AGGREGATE_TYPE(classification_info_type);


/* Object attribute descriptors */
static struct bdmf_attr ingress_class_attrs[] = {
    { .name = "index", .help = "Ingress class index",
        .type = bdmf_attr_number, .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE_INIT | BDMF_ATTR_KEY | BDMF_ATTR_CONFIG,
        .size = sizeof(bdmf_index), .offset = offsetof(ic_drv_priv_t, index)
    },
    { .name = "cfg", .help = "Ingress class configuration",
        .type = bdmf_attr_aggregate, .ts.aggr_type_name = "class_configuration",
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE_INIT | BDMF_ATTR_CONFIG | BDMF_ATTR_MANDATORY,
        .offset = offsetof(ic_drv_priv_t, cfg),
        .read = ingress_class_attr_cfg_read, .write = ingress_class_attr_cfg_write,
        .is_field_visible = is_cfg_visible
    },
    { .name = "nflow", .help = "Number of associated classification flows",
        .type = bdmf_attr_number, .flags = BDMF_ATTR_READ | BDMF_ATTR_CONFIG,
        .size = sizeof(uint32_t), .offset = offsetof(ic_drv_priv_t, num_flows)
    },
    { .name = "flow", .help = "Ingress class flow entry",
        .type = bdmf_attr_aggregate, .ts.aggr_type_name = "class_info",
        .array_size = RDPA_USER_MAX_IC_RESULTS,
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .read = ingress_class_attr_flow_read, .write = ingress_class_attr_flow_write,
        .add = ingress_class_attr_flow_add, .del = ingress_class_attr_flow_delete,
        .find = ingress_class_attr_flow_find, .get_next = ingress_class_attr_flow_get_next
    },
    { .name = "flow_stat", .help = "Ingress class flow statistics (can be enabled in system object)",
        .type = bdmf_attr_aggregate, .ts.aggr_type_name = "rdpa_stat",
        .array_size = RDPA_USER_MAX_IC_RESULTS,
        .flags = BDMF_ATTR_READ | BDMF_ATTR_STAT | BDMF_ATTR_NOLOCK,
        .read = ingress_class_attr_flow_stat_read, .get_next = ingress_class_attr_flow_get_next
    },
    { .name = "flush", .help = "Flush ingress class table (remove all configured flows)", .size = sizeof(bdmf_boolean),
        .flags = BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .type = bdmf_attr_boolean, .write = ingress_class_attr_flush_write
    },
    BDMF_ATTR_LAST
};

static int ingress_class_drv_init(struct bdmf_type *drv);
static void ingress_class_drv_exit(struct bdmf_type *drv);

struct bdmf_type ingress_class_drv = {
    .name = "ingress_class",
    .parent = "system",
    .description = "Ingress classification",
    .drv_init = ingress_class_drv_init,
    .drv_exit = ingress_class_drv_exit,
    .pre_init = ingress_class_pre_init,
    .post_init = ingress_class_post_init,
    .destroy = ingress_class_destroy,
    .extra_size = sizeof(ic_drv_priv_t),
    .aattr = ingress_class_attrs,
    .max_objs = 0,
};
DECLARE_BDMF_TYPE(rdpa_ingress_class, ingress_class_drv);

/* Init/exit module. Cater for GPL layer */
static int ingress_class_drv_init(struct bdmf_type *drv)
{
#ifdef BDMF_DRIVER_GPL_LAYER
    f_rdpa_ingress_class_drv = rdpa_ingress_class_drv;
    f_rdpa_ingress_class_get = rdpa_ingress_class_get;
#endif
    return ingress_class_drv_init_ex(drv);
}

static void ingress_class_drv_exit(struct bdmf_type *drv)
{
#ifdef BDMF_DRIVER_GPL_LAYER
    f_rdpa_ingress_class_drv = NULL;
    f_rdpa_ingress_class_get = NULL;
#endif
}

/***************************************************************************
 * Functions declared in auto-generated header
 **************************************************************************/
/** Get ingress_class object by key
 * \return  Object handle or NULL if not found
 */
int rdpa_ingress_class_get(bdmf_number index_,
    bdmf_object_handle *ingress_class_obj)
{
    if (index_ < 0 || index_ >= RDD_IC_RULE_CFG_TABLE_SIZE)
        return BDMF_ERR_NODEV;

    if (!ic_objects[index_] || ic_objects[index_]->state == bdmf_state_deleted)
        return BDMF_ERR_NODEV;
    bdmf_get(ic_objects[index_]);
    *ingress_class_obj = ic_objects[index_];
    return 0;
}
