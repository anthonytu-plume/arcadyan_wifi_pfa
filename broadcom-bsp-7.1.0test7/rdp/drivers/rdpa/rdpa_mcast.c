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
 * rdpa_mcast.c
 *
 *  Created on: April 30, 2013
 *      Author: mdemaria
 */

#include <bdmf_dev.h>
#include <rdd.h>

#include "rdpa_rdd_map.h"

#include <rdpa_api.h>
#include "rdpa_int.h"
#include "rdpa_rdd_inline.h"
#include "rdpa_mcast_common.h"
#include "rdpa_mcast_common_basic.h"
#include "rdpa_mcast_ex.h"
#include "rdp_mm.h"
#include "rdpa_egress_tm_inline.h"
#include "rdpa_flow_idx_pool.h"
#include "rdpa_natc_common_ex.h"


#if defined(BDMF_SYSTEM_SIM)
uint32_t *sim_port_header_buffer_g = NULL;
#endif

#ifndef ARRAYSIZE
#define ARRAYSIZE(a)  (sizeof(a)/sizeof(a[0]))
#endif

/***************************************************************************
 * mcast object type
 **************************************************************************/

#define RDPA_MCAST_MAX_FLOWS (1024+128)


/* mcast object private data */
typedef struct {
    uint32_t num_flows;     /**< Number of configured Multicast flows */
    rdpa_flow_idx_pool_t *flow_idx_pool_p;
    flow_display_info_t  *flow_disp_info_p;
    uint32_t key_exclude_fields; /**< List of fields that should be excluded from mcast key composition */
} mcast_drv_priv_t;

static struct bdmf_object *mcast_object;
static DEFINE_BDMF_FASTLOCK(mcast_lock);
static int is_idx_pool_local = 1;

/* Forward declaration */
static void __remove_all_mcast_flows(void);


/*
 * mcast memory management funtions
 */


/*
 * mcast object callback funtions
 */

static int mcast_pre_init(struct bdmf_object *mo)
{
    return rdpa_mcast_pre_init_ex();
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
static int mcast_post_init(struct bdmf_object *mo)
{
    mcast_drv_priv_t *mcast;

    /* save pointer to the mcast object */
    mcast_object = mo;

    /* set object name */
    snprintf(mo->name, sizeof(mo->name), "mcast");

    /* Initialize Flow memory management structures */
    mcast = (mcast_drv_priv_t *)bdmf_obj_data(mcast_object);
    if ((mcast->flow_disp_info_p && !mcast->flow_idx_pool_p) ||
        (!mcast->flow_disp_info_p && mcast->flow_idx_pool_p))
    {
        BDMF_TRACE_ERR("Index pool (%px) and Display pool (%px)\n", mcast->flow_disp_info_p, mcast->flow_idx_pool_p);
        return BDMF_ERR_INTERNAL;
    }

    /* Make sure index pool is initialized */
    if (!mcast->flow_idx_pool_p)
    {
        int err = 0;
        /* initialize the flow_idx_pool */
        mcast->flow_idx_pool_p = (rdpa_flow_idx_pool_t *)bdmf_alloc(sizeof(rdpa_flow_idx_pool_t));
        if (!mcast->flow_idx_pool_p)
        {
            BDMF_TRACE_ERR("Memory allocation failure for rdpa_flow_idx_pool\n");

            return BDMF_ERR_NOMEM;
        }

        err = rdpa_flow_idx_pool_init(mcast->flow_idx_pool_p, RDPA_MCAST_MAX_FLOWS, "mcast");
        if (err)
        {
            bdmf_free(mcast->flow_idx_pool_p);
            mcast->flow_idx_pool_p = NULL;
            return err;
        }

        /* initialize the Display_pool */
        mcast->flow_disp_info_p = (flow_display_info_t *)bdmf_alloc(sizeof(flow_display_info_t)*RDPA_MCAST_MAX_FLOWS);
        if (!mcast->flow_disp_info_p)
        {
            BDMF_TRACE_ERR("Memory allocation failure for flow_disp_info_p\n");
            rdpa_flow_idx_pool_exit(mcast->flow_idx_pool_p);
            bdmf_free(mcast->flow_idx_pool_p);
            return BDMF_ERR_NOMEM;
        }
        memset(mcast->flow_disp_info_p, 0, sizeof(flow_display_info_t)*RDPA_MCAST_MAX_FLOWS);

        is_idx_pool_local = 1;
    }
    else
    {
        /* Index pool already created; Must make sure it is created with enough indexes */
        if (RDPA_MCAST_MAX_FLOWS != rdpa_flow_idx_pool_get_pool_size(mcast->flow_idx_pool_p))
        {
            BDMF_TRACE_ERR("Index pool does not have enough indexes %u > %u\n", 
                           RDPA_MCAST_MAX_FLOWS, rdpa_flow_idx_pool_get_pool_size(mcast->flow_idx_pool_p));

            return BDMF_ERR_INTERNAL;
        }
        /* ASSUMPTION - Display pool is created with correct size */

        is_idx_pool_local = 0;
    }
    return rdpa_mcast_post_init_ex();
}

static void mcast_destroy(struct bdmf_object *mo)
{
    mcast_drv_priv_t *mcast = (mcast_drv_priv_t *)bdmf_obj_data(mcast_object);

    __remove_all_mcast_flows();

    rdpa_mcast_destroy_ex();

    if (is_idx_pool_local)
    {
        rdpa_flow_idx_pool_exit(mcast->flow_idx_pool_p);
        bdmf_free(mcast->flow_idx_pool_p);
        bdmf_free(mcast->flow_disp_info_p);
    }

    mcast_object = NULL;
}

/** find mcast object */
static int mcast_get(struct bdmf_type *drv, struct bdmf_object *owner,
                     const char *discr, struct bdmf_object **pmo)
{
    if (mcast_object == NULL)
    {
        return BDMF_ERR_NOENT;
    }

    *pmo = mcast_object;

    return 0;
}

static int mcast_attr_flow_get_next(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index *index)
{
    mcast_drv_priv_t *mcast_p = (mcast_drv_priv_t *)bdmf_obj_data(mo);
    /*TODO: Add flow-type to mcast rdpa_flow_id as well (i.e. flow_type + rdd_flow_id) */

    rdpa_flow_t flow_type =  RDPA_FLOW_MC;

    return rdpa_flow_get_next(mcast_p->flow_idx_pool_p, index, flow_type);
}

/* "flow" attribute "read" callback */
static int mcast_attr_flow_read(struct bdmf_object *mo, struct bdmf_attr *ad,
                                bdmf_index index, void *val, uint32_t size)
{
    mcast_drv_priv_t *mcast_p = (mcast_drv_priv_t *)bdmf_obj_data(mcast_object);
    rdpa_mcast_flow_t *rdpa_mcast_flow_p = (rdpa_mcast_flow_t *)val;
    uint32_t rdpa_flow_idx = index;
    uint32_t rdd_flow_id;
    int rc;

    if (size != sizeof(rdpa_mcast_flow_t))
    {
        BDMF_TRACE_ERR("%s() : Size difference <%d:%d,%d,%d>\n", __FUNCTION__,
            (int)size, (int)sizeof(rdpa_mcast_flow_t),
            (int)sizeof(rdpa_mcast_flow_key_t), (int)sizeof(rdpa_mcast_flow_result_t));
        return BDMF_ERR_NOENT;
    }
    if (rdpa_flow_idx_pool_get_id(mcast_p->flow_idx_pool_p, rdpa_flow_idx, &rdd_flow_id))
    {
        return BDMF_ERR_NOENT;
    }

    /* Read the RDPA flow context from RDD */
    rc = rdpa_mcast_rdd_flow_read_ex(rdpa_flow_idx, mcast_p->flow_idx_pool_p, rdpa_mcast_flow_p);

    rdpa_mcast_flow_p->hw_flow_id = rdd_flow_id;

    /* Restore the SIP/DIP */
    memcpy(&rdpa_mcast_flow_p->key.key.mcast_group.l3.src_ip, &mcast_p->flow_disp_info_p[rdpa_flow_idx].mc.sip, sizeof(bdmf_ip_t));
    memcpy(&rdpa_mcast_flow_p->key.key.mcast_group.l3.gr_ip, &mcast_p->flow_disp_info_p[rdpa_flow_idx].mc.dip, sizeof(bdmf_ip_t));
    /* Restore VTAG/ETYPE */
    rdpa_mcast_flow_p->key.outer_vlan = mcast_p->flow_disp_info_p[rdpa_flow_idx].mc.vtag0;
    rdpa_mcast_flow_p->key.inner_vlan = mcast_p->flow_disp_info_p[rdpa_flow_idx].mc.vtag1;
    rdpa_mcast_flow_p->key.num_vlan_tags = mcast_p->flow_disp_info_p[rdpa_flow_idx].mc.vtag_num;
    rdpa_mcast_flow_p->key.etype = mcast_p->flow_disp_info_p[rdpa_flow_idx].mc.eth_type;

    return rc;
}

/* "flow" attribute write callback */
static int mcast_attr_flow_write(struct bdmf_object *mo, struct bdmf_attr *ad,
                                 bdmf_index index, const void *val, uint32_t size)
{
    mcast_drv_priv_t *mcast_p = (mcast_drv_priv_t *)bdmf_obj_data(mcast_object);
    rdpa_mcast_flow_t *rdpa_mcast_flow_p = (rdpa_mcast_flow_t *)val;
    uint32_t rdpa_flow_idx = index;

    if (size != sizeof(rdpa_mcast_flow_t))
    {
        BDMF_TRACE_ERR("%s() : Size difference <%d:%d,%d,%d>\n", __FUNCTION__,
            (int)size, (int)sizeof(rdpa_mcast_flow_t),
            (int)sizeof(rdpa_mcast_flow_key_t), (int)sizeof(rdpa_mcast_flow_result_t));
        return BDMF_ERR_NOENT;
    }

    return rdpa_mcast_rdd_context_modify_ex(rdpa_flow_idx, rdpa_mcast_flow_p, mcast_p->flow_idx_pool_p);
}

/* "flow" attribute add callback */
static int mcast_attr_flow_add(struct bdmf_object *mo, struct bdmf_attr *ad,
                               bdmf_index *index, const void *val, uint32_t size)
{
    mcast_drv_priv_t *mcast_p = (mcast_drv_priv_t *)bdmf_obj_data(mcast_object);
    rdpa_mcast_flow_t *rdpa_mcast_flow_p = (rdpa_mcast_flow_t *)val;
    uint32_t rdpa_flow_idx;
    int rc;

    if (size != sizeof(rdpa_mcast_flow_t))
    {
        BDMF_TRACE_ERR("%s() : Size difference <%d:%d,%d,%d>\n", __FUNCTION__,
            (int)size, (int)sizeof(rdpa_mcast_flow_t),
            (int)sizeof(rdpa_mcast_flow_key_t), (int)sizeof(rdpa_mcast_flow_result_t));
        return BDMF_ERR_NOENT;
    }

    /* Add the Multicast flow to RDD */
    rc = rdpa_mcast_rdd_flow_add_ex(index, rdpa_mcast_flow_p, mcast_p->flow_idx_pool_p);
    if (rc)
    {
        return rc;
    }

    /* rdpa_flow_idx is allocated and rdd_flow_id set in the pool by above function */
    rdpa_flow_idx = *index;

    memset(&mcast_p->flow_disp_info_p[rdpa_flow_idx], 0, sizeof(mcast_p->flow_disp_info_p[rdpa_flow_idx]));
    /* Store the SIP/DIP */
    memcpy(&mcast_p->flow_disp_info_p[rdpa_flow_idx].mc.sip, &rdpa_mcast_flow_p->key.key.mcast_group.l3.src_ip, sizeof(bdmf_ip_t));
    memcpy(&mcast_p->flow_disp_info_p[rdpa_flow_idx].mc.dip, &rdpa_mcast_flow_p->key.key.mcast_group.l3.gr_ip, sizeof(bdmf_ip_t));
    /* Store VTAG/ETYPE */
    mcast_p->flow_disp_info_p[rdpa_flow_idx].mc.vtag0 = rdpa_mcast_flow_p->key.outer_vlan;
    mcast_p->flow_disp_info_p[rdpa_flow_idx].mc.vtag1 = rdpa_mcast_flow_p->key.inner_vlan;
    mcast_p->flow_disp_info_p[rdpa_flow_idx].mc.vtag_num = rdpa_mcast_flow_p->key.num_vlan_tags;
    mcast_p->flow_disp_info_p[rdpa_flow_idx].mc.eth_type = rdpa_mcast_flow_p->key.etype;

    bdmf_fastlock_lock(&mcast_lock);
    mcast_p->num_flows++;
    bdmf_fastlock_unlock(&mcast_lock);

    return 0;
}

/* "flow" attribute delete callback */
static int mcast_attr_flow_delete(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index)
{
    mcast_drv_priv_t *mcast_p = (mcast_drv_priv_t *)bdmf_obj_data(mcast_object);
    uint32_t rdpa_flow_idx = index;
    int rc;

    /* Delete the flow from RDD */
    rc = rdpa_mcast_rdd_flow_delete_ex(rdpa_flow_idx, mcast_p->flow_idx_pool_p);
    if (rc)
    {
        return rc;
    }
    /* rdpa_flow_idx is released and rdd_flow_id reset in the pool by above function */
    bdmf_fastlock_lock(&mcast_lock);
    mcast_p->num_flows--;
    bdmf_fastlock_unlock(&mcast_lock);

    memset(&mcast_p->flow_disp_info_p[rdpa_flow_idx], 0, sizeof(flow_display_info_t));
    return 0;
}

/* "flow" attribute find callback.
 * Updates *index, can update *val as well
 */
static int mcast_attr_flow_find(struct bdmf_object *mo, struct bdmf_attr *ad,
                                bdmf_index *index, void *val, uint32_t size)
{
    mcast_drv_priv_t *mcast_p = (mcast_drv_priv_t *)bdmf_obj_data(mcast_object);
    rdpa_mcast_flow_t *rdpa_mcast_flow_p = (rdpa_mcast_flow_t *)val;

    if (size != sizeof(rdpa_mcast_flow_t))
    {
        BDMF_TRACE_ERR("%s() : Size difference <%d:%d,%d,%d>\n", __FUNCTION__,
            (int)size, (int)sizeof(rdpa_mcast_flow_t),
            (int)sizeof(rdpa_mcast_flow_key_t), (int)sizeof(rdpa_mcast_flow_result_t));
        return BDMF_ERR_NOENT;
    }

    return rdpa_mcast_rdd_flow_find_ex(index, rdpa_mcast_flow_p, mcast_p->flow_idx_pool_p);
}

/* "flow_stats" attribute "read" callback */
static int mcast_attr_flow_stats_read(struct bdmf_object *mo, struct bdmf_attr *ad,
                                      bdmf_index index, void *val, uint32_t size)
{
    mcast_drv_priv_t *mcast_p = (mcast_drv_priv_t *)bdmf_obj_data(mcast_object);
    rdpa_stat_t *stat_p = (rdpa_stat_t *)val;
    uint32_t rdpa_flow_idx = index;
    int rc;

    /* Read the flow stats from the RDD */
    rc = rdpa_mcast_rdd_flow_stats_get_ex(rdpa_flow_idx, stat_p, mcast_p->flow_idx_pool_p);

    return rc;
}


int mcast_flow_result_is_field_visible(struct bdmf_object *mo, struct bdmf_attr *ad, const void *val,
                                       struct bdmf_aggr_type *aggr, struct bdmf_attr *field)
{
    rdpa_mcast_flow_result_t *result_p = (rdpa_mcast_flow_result_t *)val;

    if (result_p->is_group_master)
    {
        if (!strcmp(field->name, "service_queue_id"))
            return 1;

        if (!strcmp(field->name, "is_service_queue"))
            return 1;

        if (!strcmp(field->name, "rx_max_pkt_len"))
            return 1;

        if (!strcmp(field->name, "pathstat_idx"))
            return 1;
        /* cmd_list_length will always be zero - remove it after initial testing */
        if (!strcmp(field->name, "cmd_list_length"))
            return 1;

        if (!strcmp(field->name, "is_group_master"))
            return 1;

        if (!strcmp(field->name, "clients_vector"))
            return 1;

        if (!strcmp(field->name, "fwd_and_trap"))
            return 1;

        if (!strcmp(field->name, "is_routed"))
            return 1;

        if (!strcmp(field->name, "policer"))
            return 1;

        return 0;
    }
    else
    {
        if (!strcmp(field->name, "is_l2_accel"))
            return 0;

        if (!strcmp(field->name, "is_tcpspdtest"))
            return 0;

        if (!strcmp(field->name, "spdtest_stream_id"))
            return 0;

        if (!strcmp(field->name, "tcpspdtest_is_upload"))
            return 0;

        if (!strcmp(field->name, "clients_vector"))
            return 0;

        if (!strcmp(field->name, "fwd_and_trap"))
            return 0;

        if (!strcmp(field->name, "is_routed"))
            return 0;

        if (!strcmp(field->name, "rx_max_pkt_len"))
            return 0;
    }
#if CHIP_VER >= RDP_GEN_60
    if (!strcmp(field->name, "tos"))
        return 0;
#endif

    return 1;
}

static int mcast_class_attr_key_exclude_fields_write(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, const void *val,
    uint32_t size)
{
    mcast_drv_priv_t *mcast_cfg = (mcast_drv_priv_t *)bdmf_obj_data(mo);
    uint32_t mcast_key_exclude_fields = *(uint32_t *)val;

    rdd_mcast_key_exclude_fields_set(mcast_key_exclude_fields);


    mcast_cfg->key_exclude_fields = mcast_key_exclude_fields;

    return 0;
}

struct bdmf_aggr_type mcast_flow_type = {
    .name = "mcast_flow", .struct_name = "rdpa_mcast_flow_t",
    .help = "Multicast Flow (key+result)",
    .size = sizeof(rdpa_mcast_flow_t),
    .fields = (struct bdmf_attr[]) {
        { .name = "hw_id", .help = "HW Flow ID",
            .type = bdmf_attr_number, .flags = BDMF_ATTR_READ | BDMF_ATTR_HEX_FORMAT | BDMF_ATTR_UNSIGNED,
            .size = sizeof(uint32_t), .offset = offsetof(rdpa_mcast_flow_t, hw_flow_id)
        },
        { .name = "key", .help = "Multicast flow key", .type = bdmf_attr_aggregate,
            .ts.aggr_type_name = "fc_mcast_flow_key", .offset = offsetof(rdpa_mcast_flow_t, key),
            .is_field_visible = is_mcast_flow_key_field_visible,
        },
        { .name = "result", .help = "Multicast flow result", .type = bdmf_attr_aggregate,
            .ts.aggr_type_name = "ip_flow_result", .offset = offsetof(rdpa_mcast_flow_t, result),
            .is_field_visible = mcast_flow_result_is_field_visible
        },
        BDMF_ATTR_LAST
    }
};
DECLARE_BDMF_AGGREGATE_TYPE(mcast_flow_type);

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
static struct bdmf_attr mcast_attrs[] = {
    { .name = "nflows", .help = "Number of configured Multicast flows",
      .type = bdmf_attr_number, .flags = BDMF_ATTR_READ | BDMF_ATTR_CONFIG,
      .size = sizeof(uint32_t), .offset = offsetof(mcast_drv_priv_t, num_flows)
    },
    { .name = "flow_idx_pool_ptr", .help = "Flow ID Pool Virtual Address", .size = sizeof(void *),
        .type = bdmf_attr_pointer, .offset = offsetof(mcast_drv_priv_t, flow_idx_pool_p),
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE_INIT | BDMF_ATTR_CONFIG,
    },
    { .name = "flow_disp_pool_ptr", .help = "Flow Display Pool Virtual Address", .size = sizeof(void *),
        .type = bdmf_attr_pointer, .offset = offsetof(mcast_drv_priv_t, flow_disp_info_p),
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE_INIT | BDMF_ATTR_CONFIG,
    },
    { .name = "flow", .help = "Multicast flow entry",
      .type = bdmf_attr_aggregate, .ts.aggr_type_name = "mcast_flow", .array_size = RDPA_MCAST_MAX_FLOWS,
      .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG | BDMF_ATTR_NOLOCK,
      .read = mcast_attr_flow_read, .write = mcast_attr_flow_write,
      .add = mcast_attr_flow_add, .del = mcast_attr_flow_delete,
      .find = mcast_attr_flow_find , .get_next = mcast_attr_flow_get_next
    },
    { .name = "flow_stat", .help = "Multicast flow entry statistics",
      .type = bdmf_attr_aggregate, .ts.aggr_type_name = "rdpa_stat", .array_size = RDPA_MCAST_MAX_FLOWS,
      .flags = BDMF_ATTR_READ | BDMF_ATTR_STAT | BDMF_ATTR_NOLOCK,
      .read = mcast_attr_flow_stats_read, .get_next = mcast_attr_flow_get_next
    },
    { .name = "key_exclude_fields", .help = "List of fields to exclude from basic mcast class key, filter applies both to vlan0, vlan1",
        .type = bdmf_attr_enum_mask,  .ts.enum_table = &rdpa_mcast_flow_key_exclude_enum_table,
        .flags = BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG | BDMF_ATTR_READ,
        .size = sizeof(uint32_t), .offset = offsetof(mcast_drv_priv_t , key_exclude_fields),
        .write = mcast_class_attr_key_exclude_fields_write, .data_type_name = "uint32_t"
    },
    { .name = "drop_stat", .help = "Drop statistics",
        .type = bdmf_attr_aggregate, .ts.aggr_type_name = "mcast_dbg_stat",
        .flags = BDMF_ATTR_READ | BDMF_ATTR_STAT | BDMF_ATTR_NO_AUTO_GEN | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .read = mcast_attr_dbg_stat_read_ex, .write = mcast_attr_dbg_stat_write_ex,
        .size = sizeof(mcast_dbg_stat_stuct_t)
    },

    BDMF_ATTR_LAST
};


static int mcast_drv_init(struct bdmf_type *drv);
static void mcast_drv_exit(struct bdmf_type *drv);

struct bdmf_type mcast_drv = {
    .name = "mcast",
    .parent = "system",
    .description = "Multicast Flow Manager",
    .drv_init = mcast_drv_init,
    .drv_exit = mcast_drv_exit,
    .pre_init = mcast_pre_init,
    .post_init = mcast_post_init,
    .destroy = mcast_destroy,
    .get = mcast_get,
    .extra_size = sizeof(mcast_drv_priv_t),
    .aattr = mcast_attrs,
    .max_objs = 1,
};
DECLARE_BDMF_TYPE(rdpa_mcast, mcast_drv);

/* Init module. Cater for GPL layer */
static int mcast_drv_init(struct bdmf_type *drv)
{
#ifdef BDMF_DRIVER_GPL_LAYER
    f_rdpa_mcast_drv = rdpa_mcast_drv;
    f_rdpa_mcast_get = rdpa_mcast_get;
#endif

    return 0;
}

/* Exit module. Cater for GPL layer */
static void mcast_drv_exit(struct bdmf_type *drv)
{
#ifdef BDMF_DRIVER_GPL_LAYER
    f_rdpa_mcast_drv = NULL;
    f_rdpa_mcast_get = NULL;
#endif
}

/***************************************************************************
 * Functions declared in auto-generated header
 **************************************************************************/

/** Get mcast object by key
 * \return  Object handle or NULL if not found
 */
int rdpa_mcast_get(bdmf_object_handle *_obj_)
{
    if (!mcast_object || mcast_object->state == bdmf_state_deleted)
        return BDMF_ERR_NOENT;

    bdmf_get(mcast_object);

    *_obj_ = mcast_object;

    return 0;
}

static void __remove_all_mcast_flows(void)
{
    if (mcast_object == NULL)
    {
        return;
    }

    {
        bdmf_index flow_index = BDMF_INDEX_UNASSIGNED;
        rdpa_mcast_flow_t info;
        int rc;       

        do {
            rc = mcast_attr_flow_get_next(mcast_object, NULL, &flow_index);
            if (rc)
                break;

            /* Read the RDPA flow context from RDD */
            rc = mcast_attr_flow_read(mcast_object, NULL, flow_index, &info, sizeof(rdpa_mcast_flow_t));
            if (rc)
            {
                BDMF_TRACE_ERR("Failed to read flow %d context, cleanup failed, rc = %d\r", (uint32_t)flow_index, rc);
                break;
            }
            if (!info.key.entry_idx)
            {
                /* Reset the clients vector prior to delete */
                memset(info.result.clients_vector, 0, sizeof(info.result.clients_vector));
                rc = mcast_attr_flow_write(mcast_object, NULL, flow_index, &info, sizeof(rdpa_mcast_flow_t));
                if (rc)
                {
                    BDMF_TRACE_ERR("Failed to reset clients vector for master flow %d, cleanup failed, rc = %d\r",
                        (uint32_t)flow_index, rc);
                    break;
                }
            }

            rc = mcast_attr_flow_delete(mcast_object, NULL, flow_index);
            if (rc)
            {
                BDMF_TRACE_ERR("Failed to delete client flow %d, cleanup failed, rc = %d\r", (uint32_t)flow_index, rc);
                break;
            }
            flow_index = BDMF_INDEX_UNASSIGNED;
        } while (1);
    }
}

