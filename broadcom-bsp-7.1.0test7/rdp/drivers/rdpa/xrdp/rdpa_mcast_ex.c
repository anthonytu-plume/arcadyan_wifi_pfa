/*
 * <:copyright-BRCM:2017:proprietary:standard
 * 
 *    Copyright (c) 2017 Broadcom 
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

#include <rdd.h>
#include <rdpa_api.h>
#include "rdpa_port_int.h"
#include "rdpa_mcast_common.h"
#include "rdpa_mcast_ex.h"
#include "rdpa_iptv_ex.h"
#include "rdpa_egress_tm_inline.h"
#include "rdp_drv_hash.h"
#include "rdpa_natc_common_ex.h"

/* FIXME */
#if 0
#if (RDPA_CMD_LIST_MCAST_L2_LIST_SIZE != RDD_FC_MCAST_PORT_HEADER_BUFFER_SIZE2)
#error "RDPA_CMD_LIST_MCAST_L2_LIST_SIZE != RDD_FC_MCAST_PORT_HEADER_BUFFER_SIZE2"
#endif

#if (RDPA_CMD_LIST_MCAST_L3_LIST_SIZE != RDD_FC_MCAST_FLOW_CONTEXT_ENTRY_L3_COMMAND_LIST_NUMBER)
#error "RDPA_CMD_LIST_MCAST_L3_LIST_SIZE != RDD_FC_MCAST_FLOW_CONTEXT_ENTRY_L3_COMMAND_LIST_NUMBER"
#endif
#endif

#define MCAST_TO_IPTV_VPORT_MASK(vport_mask) ((vport_mask) << 1)

#define IPTV_TO_MCAST_VPORT_MASK(vport_mask) ((vport_mask) >> 1)

static iptv_drv_priv_t iptv_drv_priv_g;
static mcast_dbg_stat_stuct_t accumulative_mcast_stat = {};

typedef struct
{
    uint32_t counter_id;
    uint32_t offset;
} rdpa_mcast_cntrs_and_offsets_t;

static rdpa_mcast_cntrs_and_offsets_t mcast_cntrs_and_offsets[] =
{
    {COUNTER_IPTV_EXCEPTION_DROP, offsetof(mcast_dbg_stat_stuct_t, mcast_exception_drop)},
    {COUNTER_IPTV_FPM_SBPM_ALLOC_NACK_DROP, offsetof(mcast_dbg_stat_stuct_t, mcast_sbpm_nack_drop)},
    {COUNTER_IPTV_OTHER_REPL_DISP_ALLOC_NACK_DROP, offsetof(mcast_dbg_stat_stuct_t, mcast_disp_nack_drop)},
    {COUNTER_FC_MCAST_CLIENT_FLOW_MISS, offsetof(mcast_dbg_stat_stuct_t, mcast_client_lkp_miss_drop)},
    {COUNTER_GROUP_ZERO_CLIENTS, offsetof(mcast_dbg_stat_stuct_t, mcast_master_zero_clients)},
    {BDMF_INDEX_UNASSIGNED, BDMF_INDEX_UNASSIGNED} 
};

int rdpa_mcast_pre_init_ex(void)
{
    /* TODO: All these are not needed once multi-flow migration is complete. mcast_prefix_filter and lookup_method
     * should move to rdpa_mcast_whitelist object to support PON link interface */
    iptv_drv_priv_g.lookup_method = iptv_lookup_method_group_ip_src_ip_vid;
    iptv_drv_priv_g.mcast_prefix_filter = rdpa_mcast_filter_method_mac;
    iptv_drv_priv_g.channels_in_use = 0;
    iptv_drv_priv_g.channels_in_ddr = 0;
    iptv_drv_priv_g.wlan_to_host = 0;

    return 0;
}

int rdpa_mcast_post_init_ex(void)
{
    int rc;

    rc = rdpa_iptv_post_init_ex();
    if (rc)
    {
        BDMF_TRACE_ERR("Could not rdpa_iptv_post_init_ex: %d\n", rc);

        return rc;
    }

    rc = rdpa_iptv_cfg_rdd_update_ex(&iptv_drv_priv_g, &iptv_drv_priv_g, 1);
    if (rc)
    {
        BDMF_TRACE_ERR("Could not rdpa_iptv_cfg_rdd_update_ex: %d\n", rc);

        return rc;
    }

    return rc;
}

void rdpa_mcast_destroy_ex(void)
{
    rdpa_iptv_destroy_ex();

    iptv_drv_priv_g.mcast_prefix_filter = rdpa_mcast_filter_method_none;

    rdpa_iptv_cfg_rdd_update_ex(&iptv_drv_priv_g, &iptv_drv_priv_g, 0);
}

int rdpa_mcast_rdd_flow_read_ex(bdmf_index bdmf_idx, rdpa_flow_idx_pool_t *flow_idx_pool_p, 
                                rdpa_mcast_flow_t *rdpa_mcast_flow_p)
{
    return rdpa_mcast_common_flow_read(bdmf_idx, flow_idx_pool_p, rdpa_mcast_flow_p);
}

int rdpa_mcast_rdd_flow_add_ex(bdmf_index *index, rdpa_mcast_flow_t *rdpa_mcast_flow_p,
                               rdpa_flow_idx_pool_t *flow_idx_pool_p)
{
    int rc;
    /* TODO: NATC Table ID should come from the Ingress RDPA Port object
     * So, it is not hardcoded and we could easily use the existing Tables
     * Have a variable in port object for this (similar to the one we have to unicast */

    /* check if it the master flow */
    if (rdpa_mcast_flow_p->key.entry_idx == 0)
    {
        rc = rdpa_mcast_common_master_flow_add(rdpa_mcast_flow_p, index, MCAST_NATC_TBL_IDX,
                                               flow_idx_pool_p);
    }
    else
    {
        rc = rdpa_mcast_common_client_flow_add(rdpa_mcast_flow_p, index, MCAST_NATC_TBL_IDX,
                                               flow_idx_pool_p);
    }
    return rc;
}

int rdpa_mcast_rdd_flow_delete_ex(bdmf_index index, rdpa_flow_idx_pool_t *flow_idx_pool_p)
{
    uint32_t channel_index = index;
    int is_master; /* Used by PON */

    BDMF_TRACE_DBG("channel_index 0x%08X, flow_index %lu\n", channel_index, index);

    return rdpa_mcast_common_flow_delete(index, flow_idx_pool_p, &is_master);
}
int rdpa_mcast_rdd_context_modify_ex(bdmf_index index, rdpa_mcast_flow_t *rdpa_mcast_flow_p,
                                     rdpa_flow_idx_pool_t *flow_idx_pool_p)
{
    int rc;
    /* check if it the master flow */
    if (rdpa_mcast_flow_p->key.entry_idx == 0)
    {
        rc = rdpa_mcast_common_master_flow_write(rdpa_mcast_flow_p, index, MCAST_NATC_TBL_IDX,
                                                 flow_idx_pool_p);
    }
    else /* write to client flow */
    {
        rc = rdpa_mcast_common_client_flow_write(rdpa_mcast_flow_p, index, MCAST_NATC_TBL_IDX,
                                                 flow_idx_pool_p);
    }
    return rc;
}
int rdpa_mcast_rdd_flow_find_ex(bdmf_index *index, rdpa_mcast_flow_t *rdpa_mcast_flow_p, 
                                rdpa_flow_idx_pool_t *flow_idx_pool_p)
{
    return rdpa_mcast_common_flow_find(flow_idx_pool_p, rdpa_mcast_flow_p, MCAST_NATC_TBL_IDX, index);
}
int rdpa_mcast_rdd_flow_stats_get_ex(bdmf_index index, rdpa_stat_t *stat, 
                                     rdpa_flow_idx_pool_t *flow_idx_pool_p)
{
    return rdpa_mcast_common_flow_stat_read(flow_idx_pool_p, index, stat);
}


struct bdmf_aggr_type mcast_dbg_stat_type =
{
    .name = "mcast_dbg_stat", .struct_name = "mcast_dbg_stat_stuct_t",
    .help = "System Drop Statistics", .extra_flags = BDMF_ATTR_UNSIGNED,
    .size = sizeof(mcast_dbg_stat_stuct_t),
    .fields = (struct bdmf_attr[])
    {	
        { .name = "mcast_exception_drop", .help = "mcast exception drop",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(mcast_dbg_stat_stuct_t, mcast_exception_drop)
        },
        { .name = "mcast_sbpm_nack_drop", .help = "mcast drop due to no SBPM",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(mcast_dbg_stat_stuct_t, mcast_sbpm_nack_drop)
        },
        { .name = "mcast_disp_nack_drop", .help = "mcast drop due to no dispatcher token",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(mcast_dbg_stat_stuct_t, mcast_disp_nack_drop)
        },
        { .name = "mcast_client_lkp_miss_drop", .help = "mcast client look up miss drop",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(mcast_dbg_stat_stuct_t, mcast_client_lkp_miss_drop)
        },
        { .name = "mcast_master_zeso_clients", .help = "mcast master have no clients",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(mcast_dbg_stat_stuct_t, mcast_master_zero_clients)
        },
        BDMF_ATTR_LAST
    }
};
DECLARE_BDMF_AGGREGATE_TYPE(mcast_dbg_stat_type);


int mcast_attr_dbg_stat_read_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, void *val,
    uint32_t size)
{
    bdmf_error_t rc = BDMF_ERR_OK;
    mcast_dbg_stat_stuct_t *stat = (mcast_dbg_stat_stuct_t *)val;
    int idx = 0;

    memset(stat, 0, sizeof(mcast_dbg_stat_stuct_t));

    while (mcast_cntrs_and_offsets[idx].counter_id != BDMF_INDEX_UNASSIGNED)
    {
        uint32_t counter_id = mcast_cntrs_and_offsets[idx].counter_id;
        uint16_t cntr_val;
        int rc_inner;

        rc_inner = drv_cntr_various_counter_get(counter_id, &cntr_val);

        if (rc_inner)
        {
            BDMF_TRACE_ERR("Error reading counter %d, rc %d\n", counter_id, rc);
            cntr_val = 0; /* will set to resulting statistic the latest good known*/
                          /* accumulated value*/
        }

        rdpa_common_update_cntr_results_uint32_offset(stat, &accumulative_mcast_stat,
            mcast_cntrs_and_offsets[idx].offset, sizeof(mcast_dbg_stat_stuct_t), (uint32_t)cntr_val);

        idx++;
    }

    return rc;
}

/* "stat" attribute "write" callback */
int mcast_attr_dbg_stat_write_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, const void *val,
    uint32_t size)
{
    bdmf_error_t rc = BDMF_ERR_OK;

    memset(&accumulative_mcast_stat, 0, sizeof(mcast_dbg_stat_stuct_t));
    return rc;
}
