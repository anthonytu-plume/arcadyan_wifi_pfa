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
#include "rdpa_api.h"
#include "rdpa_iptv_ex.h"
#include "bdmf_dev.h"
#include "rdpa_port_int.h"
#include "rdpa_rdd_map.h"
#include "rdpa_rdd_inline.h"
#include "rdpa_mcast_common.h"
#include "rdpa_mcast_common_basic.h"
#include "rdpa_natc_common_ex.h"

struct bdmf_object *iptv_object;
uint32_t accumulative_iptv_filter_counter;

DEFINE_BDMF_FASTLOCK(iptv_fastlock);

/** This optional callback is called called at object init time
 *  before initial attributes are set.
 *  If function returns error code !=0, object creation is aborted
 */

static int iptv_pre_init(struct bdmf_object *mo)
{
    iptv_drv_priv_t *iptv_cfg = (iptv_drv_priv_t *)bdmf_obj_data(mo);

    iptv_cfg->lookup_method = iptv_lookup_method_mac;
    iptv_cfg->mcast_prefix_filter = rdpa_mcast_filter_method_ip;
    iptv_cfg->channels_in_use = 0;
    iptv_cfg->channels_in_ddr = 0;
    iptv_cfg->wlan_to_host = 0;

    DLIST_INIT(&iptv_cfg->mcast_result_list);
    DLIST_INIT(&iptv_cfg->iptv_channel_list);
    accumulative_iptv_filter_counter = 0;
    iptv_cfg->lookup_miss_action = rdpa_forward_action_drop;
    return 0;
}

/** This optional callback is called at object init time after initial attributes are set.
 * It's work is:
 * - make sure that all necessary attributes are set and make sense
 * - allocate dynamic resources if any
 * - assign object name if not done in pre_init
 * - finalise object creation
 * If function returns error code !=0, object creation is aborted
 */
static int iptv_post_init(struct bdmf_object *mo)
{
    int rc;
    iptv_drv_priv_t *iptv_cfg = (iptv_drv_priv_t *)bdmf_obj_data(mo);

    iptv_object = mo;
    /* set object name */
    snprintf(mo->name, sizeof(mo->name), "iptv");
    rc = rdpa_iptv_post_init_ex();
    rc = rc ? rc : rdpa_iptv_cfg_rdd_update_ex(iptv_cfg, iptv_cfg, 1);

    if (!iptv_cfg->iptv_mcast_flows_idx_pool_p)
    {
        iptv_cfg->iptv_mcast_flows_idx_pool_p = (rdpa_flow_idx_pool_t *)bdmf_alloc(sizeof(rdpa_flow_idx_pool_t));
        if (!iptv_cfg->iptv_mcast_flows_idx_pool_p)
        {
            BDMF_TRACE_ERR("Memory allocation failure for iptv_mcast_flows_idx_pool_p\n");
            return BDMF_ERR_NOMEM;
        }

        rc = rdpa_flow_idx_pool_init(iptv_cfg->iptv_mcast_flows_idx_pool_p, MCAST_DEFS_MAX_FLOWS_IN_TOTAL,
            "iptv_class");
        if (rc)
        {
            bdmf_free(iptv_cfg->iptv_mcast_flows_idx_pool_p);
            iptv_cfg->iptv_mcast_flows_idx_pool_p = NULL;
        }
    }

#if defined(RDP_SIM)
    iptv_cfg->mcast_key_exclude_fields = rdpa_mcast_flow_key_exclude_etype_field;
#endif

    rdd_mcast_key_exclude_fields_set(iptv_cfg->mcast_key_exclude_fields);

    return rc;
}

/** find iptv object */
static int iptv_get(struct bdmf_type *drv, struct bdmf_object *owner, const char *discr, struct bdmf_object **pmo)
{
    if (!iptv_object)
        return BDMF_ERR_NOENT;
    *pmo = iptv_object;
    return 0;
}

/*
 * iptv attribute access
 */
static int iptv_attr_lookup_method_write(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    const void *val, uint32_t size)
{
    iptv_drv_priv_t *iptv_cfg = (iptv_drv_priv_t *)bdmf_obj_data(mo);
    iptv_drv_priv_t new_iptv_cfg;
    rdpa_iptv_lookup_method lookup_method = *(rdpa_iptv_lookup_method *)val;
    bdmf_error_t rc;

    if (iptv_cfg->lookup_method == lookup_method)
        return 0; /* Nothing changed */
    if (iptv_cfg->channels_in_use)
        BDMF_TRACE_RET(BDMF_ERR_PARM, "IPTV: cannot modify lookup method, IPTV table is not empty\n");

    new_iptv_cfg = *iptv_cfg;
    new_iptv_cfg.lookup_method = lookup_method;
    if (mo->state == bdmf_state_active)
    {
        rc = rdpa_iptv_cfg_rdd_update_ex(iptv_cfg, &new_iptv_cfg, 0);
        if (rc < 0)
            return rc;
    }

    iptv_cfg->lookup_method = new_iptv_cfg.lookup_method;
    return 0;
}

static int iptv_attr_mcast_prefix_filter_write(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    const void *val, uint32_t size)
{
    iptv_drv_priv_t *iptv_cfg = (iptv_drv_priv_t *)bdmf_obj_data(mo);
    iptv_drv_priv_t new_iptv_cfg;
    rdpa_mcast_filter_method mcast_prefix_filter = *(rdpa_mcast_filter_method *)val;
    bdmf_error_t rc;

    /* If nothing changed */
    if (iptv_cfg->mcast_prefix_filter == mcast_prefix_filter)
        return 0;

    if (mcast_prefix_filter == rdpa_mcast_filter_method_none)
        BDMF_TRACE_INFO("disabling mcast iptv filter, iptv traffic will be identified by GEM/LLID");

    rdd_multicast_filter_cfg(mcast_prefix_filter);

    if (iptv_cfg->channels_in_use)
        BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "There are channels in use\n");

    if (mo->state == bdmf_state_active)
    {
        new_iptv_cfg = *iptv_cfg;
        new_iptv_cfg.mcast_prefix_filter = mcast_prefix_filter;
        rc = rdpa_iptv_cfg_rdd_update_ex(iptv_cfg, &new_iptv_cfg, 0);
        if (rc < 0)
            return rc;
    }

    /* Update object data */
    iptv_cfg->mcast_prefix_filter = mcast_prefix_filter;
    return 0;
}

static int iptv_attr_iptv_lkp_miss_action_write(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    const void *val, uint32_t size)
{
    iptv_drv_priv_t *iptv_cfg = (iptv_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_forward_action lookup_miss_action = *(rdpa_forward_action *)val;
    bdmf_error_t rc;

    /*check if action has valid values drop/trap*/
    if (lookup_miss_action != rdpa_forward_action_drop &&
        lookup_miss_action != rdpa_forward_action_host)
        return BDMF_ERR_PARM;

    rc = rdpa_iptv_lkp_miss_action_write_ex(lookup_miss_action);

    if (rc)
        return rc;

    /* Update object data */
    iptv_cfg->lookup_miss_action = lookup_miss_action;

    return BDMF_ERR_OK;
}

static int is_iptv_legacy_channel_field_visible(struct bdmf_object *mo, struct bdmf_attr *ad, const void *val,
    struct bdmf_aggr_type *aggr, struct bdmf_attr *field)
{
    return 0;
}

/* iptv lookup miss action method */
static const bdmf_attr_enum_table_t rdpa_iptv_lookup_miss_enum_table =
{
    .type_name = "rdpa_forward_action", .help = "IPTV lookup miss action",
    .values = {
        {"drop", rdpa_forward_action_drop},
        {"host", rdpa_forward_action_host},
        {NULL, 0}
    }
};

static void iptv_channel_list_free(struct iptv_channel_list_t *iptv_channel_list)
{
    iptv_channel_list_entry_t *entry = NULL, *tmp_entry;

    bdmf_fastlock_lock(&iptv_fastlock);
    DLIST_FOREACH_SAFE(entry, iptv_channel_list, list, tmp_entry)
    {
        DLIST_REMOVE(entry, list);
        bdmf_free(entry);
    }
    bdmf_fastlock_unlock(&iptv_fastlock);
}

static iptv_channel_list_entry_t *iptv_channel_entry_get_by_index(bdmf_index index, int need_lock)
{
    iptv_drv_priv_t *iptv_cfg = (iptv_drv_priv_t *)bdmf_obj_data(iptv_object);
    iptv_channel_list_entry_t *channel = NULL, *tmp_channel;

    if (need_lock)
        bdmf_fastlock_lock(&iptv_fastlock);
    DLIST_FOREACH_SAFE(channel, &iptv_cfg->iptv_channel_list, list, tmp_channel)
    {
        if (channel->channel_idx == index)
            break;
    }
    if (need_lock)
        bdmf_fastlock_unlock(&iptv_fastlock);

    return channel;
}

/*  iptv_channel_request aggregate type */
struct bdmf_aggr_type iptv_channel_request_type =
{
    .name = "iptv_channel_request", .struct_name = "rdpa_iptv_channel_request_t", .help = "IPTV channel request entry",
    .size = sizeof(rdpa_iptv_channel_request_t),
    .fields = (struct bdmf_attr[])
    {
        { .name = "channel_key", .help = "Channel Key (L2 / L3 + optional VID)", .type = bdmf_attr_aggregate,
            .ts.aggr_type_name = "channel_key", .offset = offsetof(rdpa_iptv_channel_request_t, key)
        },
        { .name = "mcast_result", .help = "Ingress classification operations for multicast stream",
            .type = bdmf_attr_aggregate, .ts.aggr_type_name = "classification_result",
            .offset = offsetof(rdpa_iptv_channel_request_t, mcast_result),
        },
        BDMF_ATTR_LAST
    }
};
DECLARE_BDMF_AGGREGATE_TYPE(iptv_channel_request_type);

static int iptv_attr_channel_read(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, void *val,
    uint32_t size)
{
    return BDMF_ERR_NOT_SUPPORTED;
}

static int _iptv_attr_channel_get_next(bdmf_index *index, mcast_result_entry_t **entry)
{
    iptv_channel_list_entry_t *channel;
    iptv_drv_priv_t *iptv_cfg = (iptv_drv_priv_t *)bdmf_obj_data(iptv_object);

    bdmf_fastlock_lock(&iptv_fastlock);
    if (*index == BDMF_INDEX_UNASSIGNED)
        channel = DLIST_FIRST(&iptv_cfg->iptv_channel_list);
    else
    {
        channel = iptv_channel_entry_get_by_index(*index, 0);
        if (channel)
            channel = DLIST_NEXT(channel, list);
    }
    bdmf_fastlock_unlock(&iptv_fastlock);
    if (!channel)
        return BDMF_ERR_NO_MORE;
    *index = channel->channel_idx;
    if (entry)
        *entry = channel->mcast_result;
    return BDMF_ERR_OK;
}

/* "channels" iterator function */
static int iptv_attr_channel_get_next(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index *index)
{
    return BDMF_ERR_NOT_SUPPORTED;
}

static int iptv_attr_channel_find(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index *index, void *val,
    uint32_t size)
{
    return BDMF_ERR_NOT_SUPPORTED;
}

static int rdpa_iptv_remove_all_flows(void)
{
    bdmf_index index = BDMF_INDEX_UNASSIGNED;
    iptv_drv_priv_t *iptv_cfg;
    rdpa_fc_mcast_flow_t info;
    int rc;

    iptv_cfg = (iptv_drv_priv_t *)bdmf_obj_data(iptv_object);
    do {
        rc = rdpa_mcast_common_flow_get_next(iptv_cfg->iptv_mcast_flows_idx_pool_p, &index);
        if (rc)
            break;
        rc = iptv_attr_flow_read_ex(iptv_object, NULL, index, &info, sizeof(rdpa_fc_mcast_flow_t));
        if (rc)
            BDMF_TRACE_RET(rc, "Failed to read flow %d context, cleanup failed\r", (uint32_t)index);
        if (!info.key.entry_idx)
        {
            /* Reset the clients vector prior to delete */
            memset(info.result.clients_vector, 0, sizeof(info.result.clients_vector));
            rc = iptv_attr_flow_write_ex(iptv_object, NULL, index, &info, sizeof(rdpa_fc_mcast_flow_t));
            if (rc)
            {
                BDMF_TRACE_RET(rc, "Failed to reset clients vector for master flow %d, cleanup failed\r",
                    (uint32_t)index);
            }
        }

        rc = iptv_attr_flow_delete_ex(iptv_object, NULL, index);
        if (rc)
            BDMF_TRACE_RET(rc, "Failed to delete client flow %d, cleanup failed\r", (uint32_t)index);
        index = BDMF_INDEX_UNASSIGNED;
    } while (1);

    return 0;
}

static void rdpa_iptv_remove_all_channels_in_whitelist(void)
{
    bdmf_index channel_index = BDMF_INDEX_UNASSIGNED;
    bdmf_index channel_index_next = BDMF_INDEX_UNASSIGNED;
    int rc;

    rc = _iptv_attr_channel_get_next(&channel_index, NULL);

    while (rc != BDMF_ERR_NO_MORE && channel_index != BDMF_INDEX_UNASSIGNED)
    {
        channel_index_next = channel_index;
        rc = _iptv_attr_channel_get_next(&channel_index_next, NULL);

        if (rc == BDMF_ERR_NO_MORE)
            channel_index_next = BDMF_INDEX_UNASSIGNED;

        rdpa_mcast_common_whitelist_channel_del(channel_index);
        channel_index = channel_index_next;
    }
}

static void iptv_table_reset(struct bdmf_object *mo)
{
    iptv_drv_priv_t *iptv_cfg;

    if (!iptv_object)
        return;

    iptv_cfg = (iptv_drv_priv_t *)bdmf_obj_data(iptv_object);
    {
        /* First cleanup the whitelist so the flows can be safely removed */
        rdpa_iptv_remove_all_channels_in_whitelist();
        rdpa_iptv_remove_all_flows();
    }
    iptv_channel_list_free(&iptv_cfg->iptv_channel_list);
    iptv_cfg->channels_in_use = 0;
}

static void iptv_destroy(struct bdmf_object *mo)
{
    iptv_drv_priv_t *iptv_cfg;

    if (iptv_object != mo)
        return;
    iptv_table_reset(mo);
    rdpa_iptv_destroy_ex();
    
    iptv_cfg = (iptv_drv_priv_t *)bdmf_obj_data(iptv_object);
    if (iptv_cfg->iptv_mcast_flows_idx_pool_p)
    {
        rdpa_flow_idx_pool_exit(iptv_cfg->iptv_mcast_flows_idx_pool_p);
        bdmf_free(iptv_cfg->iptv_mcast_flows_idx_pool_p);
    }
    iptv_cfg->iptv_mcast_flows_idx_pool_p = NULL;
    iptv_cfg->mcast_prefix_filter = rdpa_mcast_filter_method_none;
    rdpa_iptv_cfg_rdd_update_ex(iptv_cfg, iptv_cfg, 0);
    iptv_object = NULL;
}

static void iptv_ref_changed(struct bdmf_object *mo, struct bdmf_object *ref_obj,
    struct bdmf_attr *ad, bdmf_index index, uint16_t attr_offset)
{
}

static int iptv_channel_ports_val_to_s(struct bdmf_object *mo, struct bdmf_attr *ad, const void *val, char *sbuf,
    uint32_t size)
{
    return 0;
}

static int iptv_channel_mcast_result_val_to_s(struct bdmf_object *mo, struct bdmf_attr *ad, const void *val, char *sbuf,
    uint32_t _size)
{
    return BDMF_ERR_NOT_SUPPORTED;
}

static int is_channel_key_field_visible(struct bdmf_object *mo, struct bdmf_attr *ad, const void *val,
    struct bdmf_aggr_type *aggr, struct bdmf_attr *field)
{
    iptv_drv_priv_t *iptv_cfg = (iptv_drv_priv_t *)bdmf_obj_data(iptv_object);

    if (!strcmp(field->name, "vid"))
        return 0;
    return is_mcast_key_field_visible_by_method(iptv_cfg->lookup_method, field);
}

struct bdmf_aggr_type iptv_channel_type =
{
    .name = "iptv_channel", .struct_name = "rdpa_iptv_channel_t", .help = "IPTV channel entry",
    .size = sizeof(rdpa_iptv_channel_t),
    .fields = (struct bdmf_attr[])
    {
        { .name = "channel_key", .help = "Channel Key (L2 / L3 + optional VID)", .type = bdmf_attr_aggregate,
            .ts.aggr_type_name = "channel_key", .offset = offsetof(rdpa_iptv_channel_t, key),
            .is_field_visible = is_channel_key_field_visible,
        },
        { .name = "ports", .help = "LAN port mask represents the ports currently watching the channel",
            .type = bdmf_attr_buffer,  .size = sizeof(bdmf_object_handle) *  PROJ_DEFS_NUMBER_OF_VPORTS,
            .offset = offsetof(rdpa_iptv_channel_t, ports),
            .val_to_s = iptv_channel_ports_val_to_s,
            .flags = BDMF_ATTR_READ,
        },
        { .name = "mcast_result", .help = "Classification context for IPTV channel",
            .type = bdmf_attr_aggregate, .ts.aggr_type_name = "classification_result",
            .offset = offsetof(rdpa_iptv_channel_t, mcast_result),
            .val_to_s = iptv_channel_mcast_result_val_to_s,
        },
        BDMF_ATTR_LAST
    }
};
DECLARE_BDMF_AGGREGATE_TYPE(iptv_channel_type);

/* "channels_pm_stats" attribute read callback */
static int iptv_attr_channel_pm_stat_read(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, void *val,
    uint32_t size)
{
    return BDMF_ERR_NOT_SUPPORTED;
}

/*  iptv_stat aggregate type */
struct bdmf_aggr_type iptv_stat_type =
{
    .name = "iptv_stat", .struct_name = "rdpa_iptv_stat_t",
    .help = "IPTV Overall Statistics",
    .extra_flags = BDMF_ATTR_UNSIGNED,
    .size = sizeof(rdpa_iptv_stat_t),
    .fields = (struct bdmf_attr[])
    {
        { .name = "rx_valid_pkt", .help = "Received Valid packets", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_iptv_stat_t, rx_valid_pkt)
        },
        { .name = "rx_valid_bytes", .help = "Received Valid bytes", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_iptv_stat_t, rx_valid_bytes)
        },
        { .name = "rx_crc_error_pkt", .help = "Received CRC error packets", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_iptv_stat_t, rx_crc_error_pkt)
        },
        { .name = "discard_pkt", .help = "Filtered Discard Packets", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_iptv_stat_t, discard_pkt)
        },
        { .name = "iptv_lkp_miss_drop", .help = "IPTV lookup miss (DA/DIP) drop",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_iptv_stat_t, iptv_lkp_miss_drop)
        },
        { .name = "iptv_fpm_sbpm_nack_drop", .help = "Uexhaustion of FPM/SBPM buffers drop",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_iptv_stat_t, iptv_fpm_sbpm_alloc_nack_drop)
        },
        { .name = "iptv_first_repl_disp_nack_drop", .help = "Unavilable dispatcher buffer (first replication) drop",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_iptv_stat_t, iptv_first_repl_disp_nack_drop)
        },
        { .name = "iptv_exception_drop", .help = "IPTV exception drop",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_iptv_stat_t, iptv_exception_drop)
        },
        { .name = "iptv_other_repl_disp_nack_drop", .help = "Unavilable dispatcher buffer (non first replication) drop",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_iptv_stat_t, iptv_other_repl_disp_nack_drop)
        },
        { .name = "discard_bytes", .help = "IPTV total discard packets length in bytes", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_iptv_stat_t, discard_bytes)
        },
        { .name = "iptv_src_ip_vid_lkp_miss_drop", .help = "IPTV channel Src IP/VID lookup miss drop",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_iptv_stat_t, iptv_src_ip_vid_lkp_miss_drop)
        },
        { .name = "iptv_invalid_ctx_entry_drop", .help = "IPTV channel invalid ctx entry drop",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_iptv_stat_t, iptv_invalid_ctx_entry_drop)
        },
        BDMF_ATTR_LAST
    }
};
DECLARE_BDMF_AGGREGATE_TYPE(iptv_stat_type);

/* "stat" attribute "read" callback IT TODO: check if delete */
static int iptv_attr_stat_read(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, void *val, uint32_t size)
{
    return BDMF_ERR_NOT_SUPPORTED;
}

/* channel_req_key aggregate type */
struct bdmf_aggr_type channel_req_key_type = {
    .name = "channel_req_key", .struct_name = "rdpa_channel_req_key_t",
    .help = "Channel Request Key",
    .size = sizeof(rdpa_channel_req_key_t),
    .fields = (struct bdmf_attr[]) {
        { .name = "channel_index", .help = "Channel index", .type = bdmf_attr_number,
            .size = sizeof(bdmf_index), .offset = offsetof(rdpa_channel_req_key_t, channel_index)
        },
        { .name = "port", .help = "Port Object", .type = bdmf_attr_object,
            .ts.ref_type_name = "port",
            .size = sizeof(bdmf_object_handle), .offset = offsetof(rdpa_channel_req_key_t, port),
        },
        BDMF_ATTR_LAST
    }
};
DECLARE_BDMF_AGGREGATE_TYPE(channel_req_key_type);

static int is_master_flow_field(const char *name)
{
    if (!strcmp(name, "policer") || !strcmp(name, "service_queue_id") ||
        !strcmp(name, "max_pkt_len") || !strcmp(name, "clients_vector") ||
        !strcmp(name, "fwd_and_trap"))
    {
        return 1;
    }
    return 0;
}

static int is_flow_result_field_visible(struct bdmf_object *mo, struct bdmf_attr *ad, const void *val,
        struct bdmf_aggr_type *aggr, struct bdmf_attr *field)
{
    rdpa_ip_flow_result_t *result = (rdpa_ip_flow_result_t *)val;

    if (!strcmp(field->name, "action_vec") || !strcmp(field->name, "pathstat_idx"))
    {
        return 1;
    }
    if (result->is_group_master)
    {
        if ((result->action_vec & rdpa_fc_action_no_forward) && (!strcmp(field->name, "action")))
            return 1; /* Fwd_and_trap */
        if (is_master_flow_field(field->name))
            return 1;
        if (!strcmp(field->name, "is_routed"))
            return 1;

        return 0;
    }
    else
    {
        /* Exclude unicast specific fields and vlan action */
        if (!strcmp(field->name, "is_tcpspdtest") || !strcmp(field->name, "spdtest_stream_id") ||
            !strcmp(field->name, "tcpspdtest_is_upload") || !strcmp(field->name, "vlan_action") ||
            is_master_flow_field(field->name))
        {
            return 0;
        }
        /* For QoS method = pbit, no need to display queueu ID */
        if (!strcmp(field->name, "queue_id") && result->qos_method == rdpa_qos_method_pbit)
            return 0;
        return 1;
    }

    return 0;
}

static int is_flow_key_field_visible(struct bdmf_object *mo, struct bdmf_attr *ad, const void *val,
        struct bdmf_aggr_type *aggr, struct bdmf_attr *field)
{
    if (!strcmp(field->name, "tos"))
    {
        return 0;
    }
    return is_mcast_flow_key_field_visible(mo, ad, val, aggr, field);
}


struct bdmf_aggr_type iptv_flow_type =
{
    .name = "iptv_flow", .struct_name = "rdpa_fc_mcast_flow_t", .help = "IPTV client flow entry",
    .size = sizeof(rdpa_fc_mcast_flow_t),
    .fields = (struct bdmf_attr[])
    {
        { .name = "iptv_flow_key", .help = "Per client flow key", .type = bdmf_attr_aggregate,
            .ts.aggr_type_name = "fc_mcast_flow_key", .offset = offsetof(rdpa_fc_mcast_flow_t, key),
            .is_field_visible = is_flow_key_field_visible
        },
        { .name = "iptv_flow_result", .help = "Per client flow result",
            .type = bdmf_attr_aggregate, .ts.aggr_type_name = "ip_flow_result",
            .offset = offsetof(rdpa_fc_mcast_flow_t, result),
            .is_field_visible = is_flow_result_field_visible
        },
        BDMF_ATTR_LAST
    }
};
DECLARE_BDMF_AGGREGATE_TYPE(iptv_flow_type);

/* "flush" attribute "write" callback */
static int iptv_attr_flush_write(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, const void *val,
    uint32_t size)
{
    iptv_table_reset(mo);
    return BDMF_ERR_OK;
}

const bdmf_attr_enum_table_t rdpa_mcast_flow_key_exclude_enum_table = 
{
    .type_name = "mcast_flow_key_exclude", .help = "Key field to be excluded from mcasr flow key, filter applies both to vlan0, vlan1",
    .values = {
        {"pbit", rdpa_mcast_flow_key_exclude_pbit},
        {"dei", rdpa_mcast_flow_key_exclude_dei},
        {"etype", rdpa_mcast_flow_key_exclude_etype},
        {NULL, 0}
    }
};

/* Object attribute descriptors */
static struct bdmf_attr iptv_attrs[] =
{
    { .name = "lookup_method", .help = "IPTV Lookup Method",
        .type = bdmf_attr_enum, .ts.enum_table = &rdpa_iptv_lookup_method_enum_table,
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG | BDMF_ATTR_NOLOCK,
        .offset = offsetof(iptv_drv_priv_t, lookup_method), .size = sizeof(rdpa_iptv_lookup_method),
        .write = iptv_attr_lookup_method_write
    },
    { .name = "mcast_prefix_filter", .help = " Multicast Prefix Filtering Method",
        .type = bdmf_attr_enum, .ts.enum_table = &rdpa_iptv_mcast_prefix_filter_enum_table,
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .size = sizeof(rdpa_mcast_filter_method), .offset = offsetof(iptv_drv_priv_t, mcast_prefix_filter),
        .write = iptv_attr_mcast_prefix_filter_write
    },
    { .name = "lookup_miss_action", .help = "Multicast iptv lookup miss action",
        .type = bdmf_attr_enum, .ts.enum_table = &rdpa_iptv_lookup_miss_enum_table,
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .size = sizeof(rdpa_forward_action), .offset = offsetof(iptv_drv_priv_t, lookup_miss_action),
        .write = iptv_attr_iptv_lkp_miss_action_write
    },
    { .name = "iptv_stat", .help = "IPTV global statistics",
        .type = bdmf_attr_aggregate, .ts.aggr_type_name = "iptv_stat",
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_STAT,
        .read = iptv_attr_stat_read, .write = iptv_attr_stat_write_ex
    },
    { .name = "channel", .help = "IPTV channels table", .type = bdmf_attr_aggregate,
        .ts.aggr_type_name = "iptv_channel",
        .array_size = RDPA_MAX_IPTV_CHANNELS, .flags = BDMF_ATTR_READ | BDMF_ATTR_CONFIG | BDMF_ATTR_NO_RANGE_CHECK | BDMF_ATTR_NO_AUTO_GEN,
        .read = iptv_attr_channel_read, .get_next = iptv_attr_channel_get_next, .find = iptv_attr_channel_find,
        .is_field_visible = is_iptv_legacy_channel_field_visible
    },
    { .name = "channel_pm_stats", .help = "IPTV channels Performance Monitoring statistics",
        .type = bdmf_attr_aggregate,
        .ts.aggr_type_name = "rdpa_stat",
        .array_size = RDPA_MAX_IPTV_CHANNELS,
        .flags = BDMF_ATTR_READ | BDMF_ATTR_STAT | BDMF_ATTR_NO_RANGE_CHECK | BDMF_ATTR_NOLOCK,
        .read = iptv_attr_channel_pm_stat_read, .get_next = iptv_attr_channel_get_next,
    },
    { .name = "flush", .help = "Flush IPTV table (remove all configured channels)", .size = sizeof(bdmf_boolean),
       .flags = BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
       .type = bdmf_attr_boolean, .write = iptv_attr_flush_write
    },
    { .name = "flow", .help = "IPTV client flow entry", .type = bdmf_attr_aggregate,
        .ts.aggr_type_name = "iptv_flow", .array_size = RDPA_MAX_IPTV_FLOWS,
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG | BDMF_ATTR_NO_RANGE_CHECK | BDMF_ATTR_NOLOCK,
        .read = iptv_attr_flow_read_ex, .write = iptv_attr_flow_write_ex,
        .add = iptv_attr_flow_add_ex, .del = iptv_attr_flow_delete_ex,
        .find = iptv_attr_flow_find_ex, .get_next = iptv_attr_flow_get_next_ex
    },
    { .name = "flow_stat", .help = "IPTV client flow entry statistics",
        .type = bdmf_attr_aggregate, .ts.aggr_type_name = "rdpa_stat", .array_size = RDPA_MAX_IPTV_FLOWS,
        .flags = BDMF_ATTR_READ | BDMF_ATTR_STAT | BDMF_ATTR_NOLOCK,
        .read = iptv_attr_flow_stat_read_ex, .get_next = iptv_attr_flow_get_next_ex
    },
    { .name = "wlan_to_host", .help = "Trap channels with WLAN egress port to host",
        .type = bdmf_attr_boolean, .size = sizeof(bdmf_boolean),
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_HIDDEN, .offset = offsetof(iptv_drv_priv_t, wlan_to_host), 
    },
    { .name = "mcast_key_exclude_fields", .help = "List of fields to exclude from basic mcast class key, filter applies both to vlan0, vlan1",
        .type = bdmf_attr_enum_mask,  .ts.enum_table = &rdpa_mcast_flow_key_exclude_enum_table,
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .size = sizeof(uint32_t), .offset = offsetof(iptv_drv_priv_t , mcast_key_exclude_fields),
        .write = mcast_class_attr_key_exclude_fields_write, .data_type_name = "uint32_t"
    },
    BDMF_ATTR_LAST
};

static int iptv_drv_init(struct bdmf_type *drv);
static void iptv_drv_exit(struct bdmf_type *drv);

struct bdmf_type iptv_drv =
{
    .name = "iptv",
    .parent = "system",
    .description = "IPTV",
    .drv_init = iptv_drv_init,
    .drv_exit = iptv_drv_exit,
    .pre_init = iptv_pre_init,
    .post_init = iptv_post_init,
    .destroy = iptv_destroy,
    .ref_changed = iptv_ref_changed,
    .get = iptv_get,
    .extra_size = sizeof(iptv_drv_priv_t),
    .aattr = iptv_attrs,
    .max_objs = 1
};
DECLARE_BDMF_TYPE(rdpa_iptv, iptv_drv);

/* Init/exit module. Cater for GPL layer */
static int iptv_drv_init(struct bdmf_type *drv)
{
#ifdef BDMF_DRIVER_GPL_LAYER
    f_rdpa_iptv_drv = rdpa_iptv_drv;
    f_rdpa_iptv_get = rdpa_iptv_get;
#endif
    return 0;
}

static void iptv_drv_exit(struct bdmf_type *drv)
{
#ifdef BDMF_DRIVER_GPL_LAYER
    f_rdpa_iptv_drv = NULL;
    f_rdpa_iptv_get = NULL;
#endif
}

int mcast_class_attr_key_exclude_fields_write(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, const void *val,
    uint32_t size)
{
    iptv_drv_priv_t *iptv_cfg = (iptv_drv_priv_t *)bdmf_obj_data(mo);
    uint32_t mcast_key_exclude_fields = *(uint32_t *)val;

    if (iptv_cfg->channels_in_use)
    {
        BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "Cannot change flow key type when there are flows configured\n");
    }

    rdd_mcast_key_exclude_fields_set(mcast_key_exclude_fields);
    iptv_cfg->mcast_key_exclude_fields = mcast_key_exclude_fields;

    return 0;
}

/***************************************************************************
 * Functions declared in auto-generated header
 **************************************************************************/

/** Get iptv object by key
 * \param[out] iptv_obj     Object handle
 * \return  0 = OK or error <0
 */
int rdpa_iptv_get(bdmf_object_handle *_obj_)
{
    if (!iptv_object || iptv_object->state == bdmf_state_deleted)
        return BDMF_ERR_NOENT;
    bdmf_get(iptv_object);
    *_obj_ = iptv_object;
    return 0;
}
