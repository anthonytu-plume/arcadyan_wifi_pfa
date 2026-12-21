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
 * rdpa_xtm.c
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

uint32_t max_xtmchannel_number;

/***************************************************************************
 * xtm_object type
 **************************************************************************/

static struct bdmf_object *xtm_object;

/** This optional callback is called called at object init time
 *  before initial attributes are set.
 *  If function returns error code !=0, object creation is aborted
 */
static int xtm_pre_init(struct bdmf_object *mo)
{
    xtm_drv_priv_t *priv = (xtm_drv_priv_t *)bdmf_obj_data(mo);

    priv->index = 0;

    max_xtmchannel_number = RDPA_MAX_XTMCHANNEL;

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
static int xtm_post_init(struct bdmf_object *mo)
{
    int rc = 0, i;

    xtm_object = mo;
    snprintf(mo->name, sizeof(mo->name), "xtm");

    for (i = 0; i < RDPA_MAX_XTM_RX_FLOWS; i++)
    {
        rc = _cfg_ds_xtm_channel(i);
        if (rc)
            BDMF_TRACE_RET(rc, "XTMCHANNEL %d configuration failed\n", i);
    }

    return 0;
}

static void xtm_destroy(struct bdmf_object *mo)
{
    if (xtm_object != mo)
        return;

    /* ToDo: do cleanups here */
    xtm_object = NULL;
}

/** find onu object */
static int xtm_get(struct bdmf_type *drv,
           struct bdmf_object *owner, const char *discr,
           struct bdmf_object **pmo)
{
    if (!xtm_object)
        return BDMF_ERR_NOENT;
    *pmo = xtm_object;
    return 0;
}


/* Object attribute descriptors */
static struct bdmf_attr xtm_attrs[] = {
    { .name = "index", .help = "XTM Index",
        .flags = BDMF_ATTR_READ | BDMF_ATTR_CONFIG,
        .type = bdmf_attr_number, .size = sizeof(bdmf_index),
        .offset = offsetof(xtm_drv_priv_t, index)
    },
    BDMF_ATTR_LAST
};

static int xtm_drv_init(struct bdmf_type *drv);
static void xtm_drv_exit(struct bdmf_type *drv);

struct bdmf_type xtm_drv = {
    .name = "xtm",
    .parent = "system",
    .description = "xDSL Link(s) / CPE",
    .drv_init = xtm_drv_init,
    .drv_exit = xtm_drv_exit,
    .pre_init = xtm_pre_init,
    .post_init = xtm_post_init,
    .destroy = xtm_destroy,
    .get = xtm_get,
    .extra_size = sizeof(xtm_drv_priv_t),
    .aattr = xtm_attrs,
    .max_objs = 1,
};
DECLARE_BDMF_TYPE(rdpa_xtm, xtm_drv);


/* Init/exit module. Cater for GPL layer */
static int xtm_drv_init(struct bdmf_type *drv)
{
#ifdef BDMF_DRIVER_GPL_LAYER
    f_rdpa_xtm_drv = rdpa_xtm_drv;
    f_rdpa_xtm_get = rdpa_xtm_get;
#endif
    return 0;
}

static void xtm_drv_exit(struct bdmf_type *drv)
{
#ifdef BDMF_DRIVER_GPL_LAYER
    f_rdpa_xtm_drv = NULL;
    f_rdpa_xtm_get = NULL;
#endif
}

int rdpa_xtm_get(bdmf_object_handle *xtm_obj)
{
    if (!xtm_object || xtm_object->state == bdmf_state_deleted)
        return BDMF_ERR_NOENT;
    bdmf_get(xtm_object);
    *xtm_obj = xtm_object;
    return 0;
}
