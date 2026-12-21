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

#include <bdmf_dev.h>
#include "rdpa_api.h"
#include "rdpa_common.h"
#include "rdpa_int.h"
#if !defined(BDMF_SYSTEM_SIM) && !defined(RDP_SIM)
#include <bcm_intr.h>
#endif

static int sa_lookup_ref_count;

/* same custom user reasons can't be use by IP_CLASS/INGRESS_CLASS in parallel */
const bdmf_attr_enum_table_t rdpa_ic_trap_reason_enum_table =
{
    .type_name = "ic_trap_reason",
    .values =
    {
        {"no_trap", 0},
        {"ic_trap0", rdpa_cpu_rx_reason_udef_0},
        {"ic_trap1", rdpa_cpu_rx_reason_udef_1},
        {"ic_trap2", rdpa_cpu_rx_reason_udef_2},
        {"ic_trap3", rdpa_cpu_rx_reason_udef_3},
        {"ic_trap4", rdpa_cpu_rx_reason_udef_4},
        {"ic_trap5", rdpa_cpu_rx_reason_udef_5},
        {"ic_trap6", rdpa_cpu_rx_reason_udef_6},
        {"ic_trap7", rdpa_cpu_rx_reason_udef_7},
        {"ic_trap8", rdpa_cpu_rx_reason_udef_8},
        {"ic_trap9", rdpa_cpu_rx_reason_udef_9},
        {"ic_trap10", rdpa_cpu_rx_reason_udef_10},
        {"ic_trap11", rdpa_cpu_rx_reason_udef_11},
        {"ic_trap12", rdpa_cpu_rx_reason_udef_12},
        {"ic_trap13", rdpa_cpu_rx_reason_udef_13},
        {"ic_trap14", rdpa_cpu_rx_reason_udef_14},
        {"ic_trap15", rdpa_cpu_rx_reason_udef_15},
        {NULL, 0}
    }
};

bdmf_error_t rdpa_obj_get(struct bdmf_object **rdpa_objs, int max_rdpa_objs_num, int index,
    struct bdmf_object **mo)
{
    if ((unsigned)index >= max_rdpa_objs_num)
    {
        *mo = NULL;
        return BDMF_ERR_RANGE;
    }

    *mo = rdpa_objs[index];
    if (!(*mo) || (*mo)->state == bdmf_state_deleted)
    {
        *mo = NULL;
        return BDMF_ERR_NOENT;
    }
    bdmf_get(*mo);

    return 0;
}

int rdpa_dir_index_get_next(rdpa_dir_index_t *dir_index, bdmf_index max_index)
{
    if (!dir_index)
        return BDMF_ERR_PARM;
    if (*(bdmf_index *)dir_index == BDMF_INDEX_UNASSIGNED)
    {
        dir_index->dir = rdpa_dir_ds;
        dir_index->index = 0;
    }
    else
    {
        if (++dir_index->index >= max_index)
        {
            if (dir_index->dir == rdpa_dir_us)
                return BDMF_ERR_NO_MORE;
            dir_index->dir = rdpa_dir_us;
            dir_index->index = 0;
        }
    }
    return 0;
}

#ifdef EPON
extern rdpa_epon_mode g_epon_mode;
rdpa_epon_mode _rdpa_epon_mode_get(void)
{
    rdpa_epon_mode mode = rdpa_epon_none;

    if (rdpa_is_epon_or_xepon_mode())
    {
#ifdef BDMF_DRIVER_GPL_LAYER
    	epon_get_mode(&mode);
#else
    	mode = g_epon_mode;
#endif
    	return mode;
    }

    return rdpa_epon_none;
}

bdmf_boolean is_rdpa_epon_ctc_or_cuc_mode(void)
{
   rdpa_epon_mode mode = _rdpa_epon_mode_get();

   return (mode == rdpa_epon_ctc) || (mode == rdpa_epon_ctc_dyn) || 
    (mode == rdpa_epon_cuc) || (mode == rdpa_epon_cuc_dyn);
}

#endif

bdmf_boolean is_sa_mac_use(void)
{
    return (bdmf_boolean)sa_lookup_ref_count;
}

void sa_mac_use_count_up(void)
{
    sa_lookup_ref_count++;
}

void sa_mac_use_count_down(void)
{
    if (sa_lookup_ref_count)
        sa_lookup_ref_count--;
}

/* classification_result aggregate type */
struct bdmf_aggr_type classification_result_type =
{
    .name = "classification_result", .struct_name = "rdpa_ic_result_t ",
    .help = "Ingress classification result",
    .size = sizeof(rdpa_ic_result_t),
    .fields = (struct bdmf_attr[])
    {
        { .name = "qos_method", .help = "QoS classification method", .size = sizeof(rdpa_qos_method),
            .type = bdmf_attr_enum, .ts.enum_table = &rdpa_qos_method_enum_table,
            .offset = offsetof(rdpa_ic_result_t , qos_method)
        },
        { .name = "wan_flow", .help = "WAN Flow instance",
            .type = bdmf_attr_number, /* WAN object can be either GEM or another type, no need for ref_type_name */
            .offset = offsetof(rdpa_ic_result_t , wan_flow), .size = sizeof(uint8_t),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "action", .help = "Forwarding action host/drop or forward (ignored for multicast)",
            .type = bdmf_attr_enum, .ts.enum_table = &rdpa_forward_action_enum_table,
            .size = sizeof(rdpa_forward_action), .offset = offsetof(rdpa_ic_result_t , action)
        },
        { .name = "forw_mode", .help = "DS Forwarding mode",
            .type = bdmf_attr_enum, .ts.enum_table = &rdpa_forward_mode_enum_table,
            .offset = offsetof(rdpa_ic_result_t , forw_mode), .size = sizeof(rdpa_forwarding_mode),
        },
        { .name = "queue_id", .help = "Egress queue id", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_ic_result_t , queue_id),
            .flags = BDMF_ATTR_UNSIGNED
        },

        { .name = "trap_reason", .help = "Trap reason",
            .type = bdmf_attr_enum, .ts.enum_table = &rdpa_ic_trap_reason_enum_table,
            .size = sizeof(rdpa_cpu_reason), .offset = offsetof(rdpa_ic_result_t, trap_reason),
        },
        { .name = "iq_priority", .help = "Ingress QOS priority",
            .type = bdmf_attr_enum, .ts.enum_table = &rdpa_iq_priority_enum_table,
            .size = sizeof(rdpa_iq_priority), .offset = offsetof(rdpa_ic_result_t, iq_priority),
        },
        { .name = "disable_stat", .help = "Disable IC debug statistics, default is false", .type = bdmf_attr_boolean,
            .size = sizeof(bdmf_boolean), .offset = offsetof(rdpa_ic_result_t , disable_stat),
        },
        { .name = "stat_type", .help = "select stat type (packets or packets+bytes)",
                .type = bdmf_attr_enum, .ts.enum_table = &rdpa_stat_type_enum_table,
            .size = sizeof(rdpa_stat_type), .offset = offsetof(rdpa_ic_result_t , stat_type),
        },
#if defined(CONFIG_RNR_HW_FIREWALL)
        { .name = "ct_override", .help = "Trap packets with no entries in CT (conntrack)",
            .type = bdmf_attr_boolean,
            .size = sizeof(bdmf_boolean), .offset = offsetof(rdpa_ic_result_t, ct_override),
        },
#endif
        BDMF_ATTR_LAST
    }
};
DECLARE_BDMF_AGGREGATE_TYPE(classification_result_type);

/*****************************************************************************************************
 * rdpa_common_update_cntr_results_uint32_offset - update accumulative counter result structure and return resulting value
 *
 * INPUT PARAMS:
 *     stat_buf: pointer where to store counters reading result
 *     accumulative_stat_buf: pointer where to store calculated accumulative on counter reading result
 *     stat_offset_in_bytes: offset in bytes from the val or accumulative_val where to store counter result
 *     buf_size: size in bytes of the struct pointed to by stat_buf/accumulative_stat_buf
 *     cntr_result: result of counter read to store.
 * IMPORTANT NOTE: both stat_buf and accumulative_stat_buf stat_offset_in_bytes should be aligned to uint32 size
 *                 otherwise kernel may crash.
 ******************************************************************************************************/
void rdpa_common_update_cntr_results_uint32_offset(void *stat_buf, void *accumulative_stat_buf, uint32_t stat_offset_in_bytes, uint32_t buf_size, uint32_t cntr_result)
{
    uint32_t *stat;
    uint32_t *acc;

    if (stat_offset_in_bytes + sizeof(uint32_t) > buf_size)
    {
        BDMF_TRACE_ERR("rdpa_common_update_cntr_results_uint32_offset: offset %u + %zu exceeds buf_size %u, update skipped\n",
            stat_offset_in_bytes, sizeof(uint32_t), buf_size);
        return;
    }

    stat = (uint32_t *)((uint8_t *)stat_buf + stat_offset_in_bytes);
    acc  = (uint32_t *)((uint8_t *)accumulative_stat_buf + stat_offset_in_bytes);

    if (drv_cntr_get_cntr_non_accumulative()) /* clear all accumulative data in case of rdd_shell flag is set*/
        *acc = 0;

    *acc += cntr_result;
    *stat = *acc;
}

void rdpa_common_update_cntr_results_uint32(uint32_t *stat_buf, uint32_t *accumulative_stat_buf, uint32_t cntr_result)
{
    if (drv_cntr_get_cntr_non_accumulative())
        *accumulative_stat_buf = 0;

    *accumulative_stat_buf += cntr_result;
    *stat_buf = *accumulative_stat_buf;
}

void rdpa_common_update_cntr_results_uint64(uint64_t *stat_buf, uint64_t *accumulative_stat_buf, uint64_t cntr_result)
{
    if (drv_cntr_get_cntr_non_accumulative()) /* clear all accumulative data in case of rdd_shell flag is set*/
        *accumulative_stat_buf = 0;

    *accumulative_stat_buf += cntr_result;
    *stat_buf = *accumulative_stat_buf;
}

void rdpa_common_reset_cntr_results_uint32(void *accumulative_stat_buf, uint32_t stat_offset_in_bytes)
{
    *(uint32_t *)((uint8_t *)accumulative_stat_buf + stat_offset_in_bytes) = 0;
}

/*******************************************************************************************************
 * change the ownership of over two bdmf objects
 *
 * INPUT PARAMS:
 *  currenr_mo - will get system_obj as new owner.
 *  new_mo -  will get _owner as owner 
 *******************************************************************************************************/
void replace_ownership(bdmf_object_handle current_mo, bdmf_object_handle new_mo, bdmf_object_handle _owner)
{
    if (current_mo)
    {
        bdmf_object_handle system_obj = _rdpa_system_get();
        bdmf_object_parent_set(current_mo, system_obj);
    }
    if (new_mo)
        bdmf_object_parent_set(new_mo, _owner);
}

int rdpa_flow_get_next(rdpa_flow_idx_pool_t *pool_p, bdmf_index *index, rdpa_flow_t type)
{
    uint32_t rdpa_flow_idx = 0;
    int rc = 0;

    if (!index)
        return BDMF_ERR_INTERNAL;

    if (rdpa_flow_idx_pool_num_idx_in_use(pool_p) == 0)
        return BDMF_ERR_NO_MORE;

    while (!rc)
    {
        if (*index == BDMF_INDEX_UNASSIGNED)
            rc = rdpa_flow_idx_pool_first_in_use(pool_p, &rdpa_flow_idx);
        else
            rc = rdpa_flow_idx_pool_next_in_use(pool_p, *index, &rdpa_flow_idx);

        if (!rc) /* Got next available, check if ip_flow */
        {
            uint32_t rdpa_flow_id = 0;
            *index = rdpa_flow_idx;
            if (!rdpa_flow_idx_pool_get_id(pool_p, rdpa_flow_idx, &rdpa_flow_id))
            {
                if (rdpa_flow_get_type(rdpa_flow_id) == type)
                    break; /* found */
            }
        }
    }

    return rc ? BDMF_ERR_NO_MORE : BDMF_ERR_OK;
}

int rdpa_flow_get_ids(rdpa_flow_idx_pool_t *pool_p, uint32_t rdpa_flow_idx, 
                      uint32_t *rdpa_flow_id, uint32_t *rdd_flow_id, rdpa_flow_t type)
{
    if (rdpa_flow_idx_pool_get_id(pool_p, rdpa_flow_idx, rdpa_flow_id))
    {
        return BDMF_ERR_NOENT;
    }
    if (rdpa_flow_get_type(*rdpa_flow_id) != type)
    {
        return BDMF_ERR_NOENT;
    }
    *rdd_flow_id = rdpa_flow_get_rdd_id(*rdpa_flow_id);
    return BDMF_ERR_OK;
}

int rdpa_wl_metadata_val_to_s(uint32_t wl_meta, char *sbuf, uint32_t size, int is_mcast)
{
    rdpa_wfd_t *wfd = (rdpa_wfd_t *)&wl_meta;
    rdpa_rnr_t *rnr = (rdpa_rnr_t *)&wl_meta;

    char *p;

    p = sbuf;
    if (wfd->u32 == 0)
    {
        SPRINTF_CHECK_RET(BDMF_ERR_OVERFLOW, p, size, "{0x%08x}", wfd->u32);
        return 0;
    }

    SPRINTF_CHECK_RET(BDMF_ERR_OVERFLOW, p, size, "{wfd=%d", rnr->is_wfd);

    if (rnr->is_wfd)
    {
        /* WFD path */
        if (is_mcast)
        {
            SPRINTF_CHECK_RET(BDMF_ERR_OVERFLOW, p, size, ",chain=%d", wfd->mcast.is_chain);
            SPRINTF_CHECK_RET(BDMF_ERR_OVERFLOW, p, size, ",wfd_prio=%d", wfd->mcast.wfd_prio);
            SPRINTF_CHECK_RET(BDMF_ERR_OVERFLOW, p, size, ",wfd_idx=%d", wfd->mcast.wfd_idx);
            SPRINTF_CHECK_RET(BDMF_ERR_OVERFLOW, p, size, ",ssid=%d", wfd->mcast.ssid);
        }
        else
        {
            SPRINTF_CHECK_RET(BDMF_ERR_OVERFLOW, p, size, ",chain=%d", wfd->nic_ucast.is_chain);
            SPRINTF_CHECK_RET(BDMF_ERR_OVERFLOW, p, size, ",wfd_prio=%d", wfd->nic_ucast.wfd_prio);
            SPRINTF_CHECK_RET(BDMF_ERR_OVERFLOW, p, size, ",wfd_idx=%d", wfd->nic_ucast.wfd_idx);
            SPRINTF_CHECK_RET(BDMF_ERR_OVERFLOW, p, size, ",TX prio=%d", wfd->nic_ucast.priority);
            if (wfd->nic_ucast.is_chain)
            {
                SPRINTF_CHECK_RET(BDMF_ERR_OVERFLOW, p, size, ",chain_idx=%d", wfd->nic_ucast.chain_idx);
            }
            else
            {
                SPRINTF_CHECK_RET(BDMF_ERR_OVERFLOW, p, size, ",ssid=%d", wfd->dhd_ucast.ssid);
                SPRINTF_CHECK_RET(BDMF_ERR_OVERFLOW, p, size, ",flow-ring=%d", wfd->dhd_ucast.flowring_idx);
                SPRINTF_CHECK_RET(BDMF_ERR_OVERFLOW, p, size, ",is_l4s=%d", wfd->dhd_ucast.is_l4s);
            }
        }
    }
    else
    {
        /* DHD Offload path */
        SPRINTF_CHECK_RET(BDMF_ERR_OVERFLOW, p, size, ",radio=%d", rnr->radio_idx);
        SPRINTF_CHECK_RET(BDMF_ERR_OVERFLOW, p, size, ",llc=%d", rnr->llcsnap_flag);
        SPRINTF_CHECK_RET(BDMF_ERR_OVERFLOW, p, size, ",TX prio=%d", rnr->priority);
        SPRINTF_CHECK_RET(BDMF_ERR_OVERFLOW, p, size, ",ssid=%d", rnr->ssid);
        SPRINTF_CHECK_RET(BDMF_ERR_OVERFLOW, p, size, ",flow-prio=%d", rnr->flow_prio);
        SPRINTF_CHECK_RET(BDMF_ERR_OVERFLOW, p, size, ",flow-ring=%d", rnr->flowring_idx);
        SPRINTF_CHECK_RET(BDMF_ERR_OVERFLOW, p, size, ",is_l4s=%d", rnr->is_l4s);
    }
    SPRINTF_CHECK_RET(BDMF_ERR_OVERFLOW, p, size, ",meta=0x%08x}", wfd->u32);
    return 0;
}

#if !defined(BDMF_SYSTEM_SIM) && !defined(RDP_SIM)
int rdpa_irq_get_byname(const char *name)
{
    return bcm_rdpa_irq_get_byname("rdpa_drv", name);
}

int rdpa_irq_get_byname_index(const char *name, int index)
{
    char tmp[32];
    snprintf(tmp, sizeof(tmp), "%s%d", name, index);
    return rdpa_irq_get_byname(tmp);
}
#endif
