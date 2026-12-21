/*
* <:copyright-BRCM:2012-2015:proprietary:standard
* 
*    Copyright (c) 2012-2015 Broadcom 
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
 * rdpa_xtmchannel.c
 *
 *  Created on: Aug 23, 2012
 */

#include <bdmf_dev.h>
#include "rdpa_api.h"
#include "rdpa_common.h"
#include "rdpa_int.h"
#include "rdpa_platform.h"
#include "rdpa_xtm_ex.h"
#include "rdd.h"
#include "rdpa_port_int.h"


struct bdmf_object *xtmchannel_objects[RDPA_MAX_XTMCHANNEL];

extern struct bdmf_object *xtmflow_objects[RDPA_MAX_XTMFLOW];
extern void egress_tm_dir_set(struct bdmf_object *mo, rdpa_traffic_dir dir);

extern uint32_t max_xtmchannel_number;


/***************************************************************************
 * xtmchannel object type
 **************************************************************************/

/** This optional callback is called called at object init time
 *  before initial attributes are set.
 *  If function returns error code !=0, object creation is aborted
 */
static int xtmchannel_pre_init(struct bdmf_object *mo)
{
    xtmchannel_drv_priv_t *priv = (xtmchannel_drv_priv_t *)bdmf_obj_data(mo);

    priv->index = BDMF_INDEX_UNASSIGNED;
    priv->channel = BDMF_INDEX_UNASSIGNED;
    priv->enable = 1;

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
static int xtmchannel_post_init(struct bdmf_object *mo)
{
    xtmchannel_drv_priv_t *priv = (xtmchannel_drv_priv_t *)bdmf_obj_data(mo);
    int i, rc = 0;

    /* Assign XTMCHANNEL if not assigned */

    /* find empty index */
    if (priv->index < 0)
    {
        for (i = 0; i < max_xtmchannel_number; i++)
        {
            if (!xtmchannel_objects[i])
            {
                priv->index = i;
                break;
            }
        }
    }
    if ((unsigned)priv->index >= max_xtmchannel_number)
        BDMF_TRACE_RET(BDMF_ERR_PARM, "Too many XTMCHANNELs or index %ld is out of range\n", priv->index);
    if (xtmchannel_objects[priv->index])
        BDMF_TRACE_RET(BDMF_ERR_ALREADY, "XTMCHANNEL %ld already exists\n", priv->index);
    priv->channel = rdpa_xtm_xtmchannel_id_to_tm_channel_id(priv->index);
#if defined(TM_C_CODE)
    RDD_BBH_QUEUE_DESCRIPTOR_HW_BBH_QID_WRITE_G((int)priv->channel, RDD_US_TM_BBH_QUEUE_TABLE_ADDRESS_ARR, (int)priv->channel);
    RDD_BBH_QUEUE_DESCRIPTOR_VPORT_WRITE_G(port_mapping_vport_get(rdpa_port_dsl, 0), RDD_US_TM_BBH_QUEUE_TABLE_ADDRESS_ARR, (int)priv->channel);
#endif

    /* set object name */
    snprintf(mo->name, sizeof(mo->name), "xtmchannel/index=%ld", priv->index);

    /* Do cleanup in destroy past this point */
    xtmchannel_objects[priv->index] = mo;
    if (priv->egress_tm)
    {
        egress_tm_dir_set(priv->egress_tm, rdpa_dir_us);
        rc = _rdpa_egress_tm_channel_set(priv->egress_tm, mo, rdpa_port_dsl, priv->channel);
        rc = rc ? rc : _rdpa_egress_tm_orl_prty_set(priv->egress_tm, priv->orl_prty);
        if (priv->enable)
            rc = rc ? rc : _rdpa_egress_tm_enable_set(priv->egress_tm, 1, 0);
        if (rc)
            BDMF_TRACE_RET_OBJ(rc, mo, "Can't set channel or enable egress_tm\n");
    }

    return rc;
}

static void xtmchannel_destroy(struct bdmf_object *mo)
{
    xtmchannel_drv_priv_t *priv = (xtmchannel_drv_priv_t *)bdmf_obj_data(mo);

    /* Only cleanup if xtmchannel setup passed the point of config in DSL stack */
    if ((unsigned)priv->index >= max_xtmchannel_number || xtmchannel_objects[priv->index] != mo)
        return;

    /* Scheduler cleanup */
    if (priv->egress_tm)
    {
        egress_tm_dir_set(priv->egress_tm, rdpa_dir_us);
        _rdpa_egress_tm_channel_set(priv->egress_tm, NULL, rdpa_port_type_none, priv->channel);
    }

    xtmchannel_objects[priv->index] = NULL;
}


/* "egress_tm" attribute "write" callback */
static int xtmchannel_attr_egress_tm_write(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, const void *val, uint32_t size)
{
    xtmchannel_drv_priv_t *xtmchannel = (xtmchannel_drv_priv_t *)bdmf_obj_data(mo);
    bdmf_object_handle egress_tm = *(bdmf_object_handle *)val;
    int rc = 0;

    if (mo->state == bdmf_state_active)
    {
        if (egress_tm)
        {
            egress_tm_dir_set(egress_tm, rdpa_dir_us);
            rc = _rdpa_egress_tm_channel_set(egress_tm, mo, rdpa_port_dsl, xtmchannel->channel);
            rc = rc ? rc : _rdpa_egress_tm_orl_prty_set(egress_tm, xtmchannel->orl_prty);
            if (xtmchannel->enable)
                rc = rc ? rc : _rdpa_egress_tm_enable_set(egress_tm, 1, 0);
        }
        else
        {
            egress_tm_dir_set(xtmchannel->egress_tm, rdpa_dir_us);
            rc = _rdpa_egress_tm_channel_set(xtmchannel->egress_tm, NULL, rdpa_port_type_none, xtmchannel->channel);
            xtmchannel->channel = BDMF_INDEX_ANY;
        }
        if (rc < 0)
            return rc;
    }

    xtmchannel->egress_tm = egress_tm;

    return 0;
}


/* "enable" attribute "write" callback */
static int xtmchannel_attr_enable_write(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, const void *val, uint32_t size)
{
    xtmchannel_drv_priv_t *xtmchannel = (xtmchannel_drv_priv_t *)bdmf_obj_data(mo);
    bdmf_boolean enable = *(bdmf_boolean *)val;
    int rc = 0;

    if (mo->state == bdmf_state_active && xtmchannel->egress_tm && enable != xtmchannel->enable)
    {
        rc = _rdpa_egress_tm_enable_set(xtmchannel->egress_tm, enable, 0);
        if (rc < 0)
            return rc;
    }

    xtmchannel->enable = enable;

    return 0;
}

/* "orl_prty" attribute "write" callback */
static int xtmchannel_attr_orl_prty_write(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, const void *val, uint32_t size)
{
    xtmchannel_drv_priv_t *xtmchannel = (xtmchannel_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_tm_orl_prty orl_prty = *(rdpa_tm_orl_prty *)val;

    if (mo->state == bdmf_state_active && xtmchannel->egress_tm)
    {
        int rc;
        rc = _rdpa_egress_tm_orl_prty_set(xtmchannel->egress_tm, orl_prty);
        if (rc < 0)
            return rc;
    }

    xtmchannel->orl_prty = orl_prty;

    return 0;
}

/* Object attribute descriptors */
static struct bdmf_attr xtmchannel_attrs[] =
{
    { .name = "index", .help = "XTMCHANNEL index", .size = sizeof(bdmf_index),
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE_INIT | BDMF_ATTR_CONFIG | BDMF_ATTR_KEY,
        .type = bdmf_attr_number, .offset = offsetof(xtmchannel_drv_priv_t, index)
    },
    { .name = "egress_tm", .help = "US scheduler object", .size = sizeof(bdmf_object_handle),
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .type = bdmf_attr_object, .ts.ref_type_name = "egress_tm",
        .offset = offsetof(xtmchannel_drv_priv_t, egress_tm),
        .write = xtmchannel_attr_egress_tm_write
    },
    { .name = "enable", .help = "Enable XTMCHANNEL", .size = sizeof(bdmf_boolean),
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .type = bdmf_attr_boolean, .offset = offsetof(xtmchannel_drv_priv_t, enable),
        .write = xtmchannel_attr_enable_write
    },
    { .name = "orl_prty", .help = "Priority for overall rate limiter", .size = sizeof(rdpa_tm_orl_prty),
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .offset = offsetof(xtmchannel_drv_priv_t, orl_prty),
        .type = bdmf_attr_enum, .ts.enum_table = &orl_prty_enum_table, .write = xtmchannel_attr_orl_prty_write
    },
     BDMF_ATTR_LAST
};

static int xtmchannel_drv_init(struct bdmf_type *drv);
static void xtmchannel_drv_exit(struct bdmf_type *drv);

struct bdmf_type xtmchannel_drv = {
    .name = "xtmchannel",
    .parent = "xtm",
    .description = "XTMCHANNEL",
    .drv_init = xtmchannel_drv_init,
    .drv_exit = xtmchannel_drv_exit,
    .pre_init = xtmchannel_pre_init,
    .post_init = xtmchannel_post_init,
    .destroy = xtmchannel_destroy,
    .extra_size = sizeof(xtmchannel_drv_priv_t),
    .aattr = xtmchannel_attrs,
    .max_objs = RDPA_MAX_XTMCHANNEL,
};
DECLARE_BDMF_TYPE(rdpa_xtmchannel, xtmchannel_drv);

/* Init/exit module. Cater for GPL layer */
static int xtmchannel_drv_init(struct bdmf_type *drv)
{
#ifdef BDMF_DRIVER_GPL_LAYER
    f_rdpa_xtmchannel_drv = rdpa_xtmchannel_drv;
    f_rdpa_xtmchannel_get = rdpa_xtmchannel_get;
#endif
    return 0;
}

static void xtmchannel_drv_exit(struct bdmf_type *drv)
{
#ifdef BDMF_DRIVER_GPL_LAYER
    f_rdpa_xtmchannel_drv = NULL;
    f_rdpa_xtmchannel_get = NULL;
#endif
}

/*
 * private enum tables
 */



/*
 * aggregate descriptors
 */


/***************************************************************************
 * Functions declared in auto-generated header
 **************************************************************************/
int rdpa_xtmchannel_get(bdmf_number _index_, bdmf_object_handle *xtmchannel_obj)
{
    if (!xtmchannel_objects[_index_] || xtmchannel_objects[_index_]->state == bdmf_state_deleted)
        return BDMF_ERR_NODEV;
    bdmf_get(xtmchannel_objects[_index_]);
    *xtmchannel_obj = xtmchannel_objects[_index_];
    return 0;
}

/* The function returns xtm channel associated with given xtm flow.
   The function can be called in interrupt context.
   Returns 0 if OK or error < 0  */
int rdpa_xtm_flow_id_to_channel_id(int xtm_flow, int *channel_id)
{
    struct bdmf_object *xtmflow_obj;
    xtmflow_drv_priv_t *xtmflow_priv;
    struct bdmf_object *xtmchannel_object = NULL;
    xtmchannel_drv_priv_t *xtmchannel_priv, *tmp;
    bdmf_number index;

    if ((unsigned)xtm_flow >= RDPA_MAX_XTMFLOW)
        return BDMF_ERR_PARM;

    xtmflow_obj = xtmflow_objects[xtm_flow];
    if (!xtmflow_obj)
        return BDMF_ERR_NOENT;

    xtmflow_priv = (xtmflow_drv_priv_t *)bdmf_obj_data(xtmflow_obj);
    if (!xtmflow_priv->us_cfg.xtmchannel)
        return BDMF_ERR_NOENT;

    tmp = (xtmchannel_drv_priv_t *)bdmf_obj_data(xtmflow_priv->us_cfg.xtmchannel);
    index = tmp->index;
    xtmchannel_object = xtmchannel_objects[index];
    if (!xtmchannel_object)
        return BDMF_ERR_NOENT;

    xtmchannel_priv = (xtmchannel_drv_priv_t *)bdmf_obj_data(xtmchannel_object);

    *channel_id = (int)xtmchannel_priv->channel;

    return 0;
}
