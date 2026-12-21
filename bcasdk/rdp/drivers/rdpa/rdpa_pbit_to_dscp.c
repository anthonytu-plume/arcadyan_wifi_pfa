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

#include <bdmf_dev.h>
#include <rdpa_api.h>
#include "rdpa_common.h"
#include "rdpa_int.h"
#include "rdd.h"
#include "rdpa_egress_tm_inline.h"
#include "rdpa_rdd_inline.h"

/***************************************************************************
 * pbit_to_dscp object type
 **************************************************************************/
 /* This table holds mapping of pbit to dscp.
  * One qos_mapping = yes table exist and used for qos mapping of untagged packet.
  * Other table are used for vlan action and should be linked to the ports
  * on which this mapping is valid on
  */

/* pbit_to_dscp object private data */
typedef struct {
    rdpa_dscp pbit[8];
    rdpa_dscp non_ip;
} pbit_to_dscp_drv_priv_t;

static struct bdmf_object *pbit_to_dscp_object;

/** This optional callback is called called at object init time
 *  before initial attributes are set.
 *  If function returns error code !=0, object creation is aborted
 */
static int pbit_to_dscp_pre_init(struct bdmf_object *mo)
{
    pbit_to_dscp_drv_priv_t *tbl = (pbit_to_dscp_drv_priv_t *)bdmf_obj_data(mo);
    int i;

    /* Set defaults */
    for (i = 0; i < sizeof(tbl->pbit); i++)
        tbl->pbit[i] = 0;

    tbl->non_ip = 0;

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
static int pbit_to_dscp_post_init(struct bdmf_object *mo)
{
    if (pbit_to_dscp_object)
        BDMF_TRACE_RET_OBJ(BDMF_ERR_ALREADY, mo, "%s is already exists\n", mo->name);

    /* enable object */
    GROUP_MWRITE_8(RDD_GLOBAL_PBIT_TO_DSCP_ENABLE_ADDRESS_ARR, 0, 1);

    pbit_to_dscp_object = mo;
    return 0;
}

static void pbit_to_dscp_destroy(struct bdmf_object *mo)
{
    if (pbit_to_dscp_object != mo)
        return;

    pbit_to_dscp_object = NULL;
}

/*
 * pbit_to_dscp attribute access
 */
/** "pbit_to_dscp" attribute's "write" callback */
static int pbit_to_dscp_attr_dscp_write(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, const void *val,
    uint32_t size)
{
    pbit_to_dscp_drv_priv_t *tbl = (pbit_to_dscp_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_dscp dscp = *(rdpa_dscp *)val;

    /* Make sure that dscp is sane */
    if (dscp > 63)
        BDMF_TRACE_RET(BDMF_ERR_PARM, "dscp %d is out of range\n", dscp);

    GROUP_MWRITE_8(RDD_GLOBAL_PBIT_TO_DSCP_TABLE_ADDRESS_ARR, index, dscp);

    tbl->pbit[index] = dscp;
    return 0;
}


static int pbit_to_dscp_nonip_attr_dscp_write(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, const void *val,
    uint32_t size)
{
    pbit_to_dscp_drv_priv_t *tbl = (pbit_to_dscp_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_dscp dscp = *(rdpa_dscp *)val;

    /* Make sure that dscp is sane */
    if (dscp > 63)
        BDMF_TRACE_RET(BDMF_ERR_PARM, "dscp %d is out of range\n", dscp);

    GROUP_MWRITE_8(RDD_GLOBAL_PBIT_TO_DSCP_TABLE_ADDRESS_ARR, PBIT_MAP_NON_IP, dscp);

    tbl->non_ip = dscp;
    return 0;
}



/* Object attribute descriptors */
static struct bdmf_attr pbit_to_dscp_attrs[] = {
    { .name = "pbit_map", .help = "PBIT DSCP array", .type = bdmf_attr_number,
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG, .data_type_name = "rdpa_dscp",
        .size = sizeof(rdpa_pbit), .offset = offsetof(pbit_to_dscp_drv_priv_t, pbit),
        .min_val = 0, .max_val = 63,
        .array_size = 8, .write = pbit_to_dscp_attr_dscp_write
    },
    { .name = "pbit_map_non_ip", .help = "none IP mapping", .type = bdmf_attr_number,
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .size = sizeof(bdmf_index), .offset = offsetof(pbit_to_dscp_drv_priv_t, non_ip),
        .min_val = 0, .max_val = 63, .write = pbit_to_dscp_nonip_attr_dscp_write
    },
    BDMF_ATTR_LAST
};

static int pbit_to_dscp_drv_init(struct bdmf_type *drv);
static void pbit_to_dscp_drv_exit(struct bdmf_type *drv);

struct bdmf_type pbit_to_dscp_drv = {
    .name = "pbit_to_dscp",
    .parent = "system",
    .description = "DSCP to PBIT mapping table",
    .drv_init = pbit_to_dscp_drv_init,
    .drv_exit = pbit_to_dscp_drv_exit,
    .pre_init = pbit_to_dscp_pre_init,
    .post_init = pbit_to_dscp_post_init,
    .destroy = pbit_to_dscp_destroy,
    .extra_size = sizeof(pbit_to_dscp_drv_priv_t),
    .aattr = pbit_to_dscp_attrs,
    .flags = BDMF_DRV_FLAG_MUXUP | BDMF_DRV_FLAG_MUXDOWN,
    .max_objs = 1,
};
DECLARE_BDMF_TYPE(rdpa_pbit_to_dscp, pbit_to_dscp_drv);

/* Init/exit module. Cater for GPL layer */
static int pbit_to_dscp_drv_init(struct bdmf_type *drv)
{
#ifdef BDMF_DRIVER_GPL_LAYER
    f_rdpa_pbit_to_dscp_drv = rdpa_pbit_to_dscp_drv;
    f_rdpa_pbit_to_dscp_get = rdpa_pbit_to_dscp_get;
#endif
    return 0;
}

static void pbit_to_dscp_drv_exit(struct bdmf_type *drv)
{
#ifdef BDMF_DRIVER_GPL_LAYER
    f_rdpa_pbit_to_dscp_drv = NULL;
    f_rdpa_pbit_to_dscp_get = NULL;
#endif
}

/***************************************************************************
 * Functions declared in auto-generated headers
 **************************************************************************/

/** Get pbit_to_dscp object by key */
int rdpa_pbit_to_dscp_get(bdmf_object_handle *_obj_)
{
    if (!pbit_to_dscp_object || pbit_to_dscp_object->state == bdmf_state_deleted)
        return BDMF_ERR_NOENT;
    bdmf_get(pbit_to_dscp_object);
    *_obj_ = pbit_to_dscp_object;
    return 0;
}

