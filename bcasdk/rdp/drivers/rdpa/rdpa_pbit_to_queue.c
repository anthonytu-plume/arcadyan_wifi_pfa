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
#include <rdpa_api.h>
#include "rdpa_common.h"
#include "rdpa_int.h"
#include "rdd.h"
#include "rdd_qos_mapper.h"
#include "rdpa_egress_tm_inline.h"
#include "rdpa_rdd_inline.h"
#include "rdpa_pbit_to_queue_ex.h"
#include "rdpa_tcont_ex.h"
#include "rdpa_llid_ex.h"
#include "rdpa_qos_mapper_ex.h"

/***************************************************************************
 * pbit_to_queue object type
 **************************************************************************/
/* This table holds qos mapping of pbit to queue.
 * Each table should be linked to the ports on which this mapping is valid on
 */

static bdmf_object_handle pbit_to_queue_objects[RDPA_PBIT_TO_PRTY_MAX_TABLES];

#define OWNER_TYPE_PORT 1
#define OWNER_TYPE_TCONT 2
#define OWNER_TYPE_LLID 3

static int _pbit_to_queue_set_single_entry(struct bdmf_object *mo, bdmf_boolean set_to_rdd,
    bdmf_object_handle obj, bdmf_index pbit, bdmf_index queue_id, bdmf_boolean link)
{
    pbit_to_queue_drv_priv_t *tbl = (pbit_to_queue_drv_priv_t *)bdmf_obj_data(mo);
    int rc = 0;

    rc = rdpa_qos_to_queue_set_single_entry_ex(mo, set_to_rdd, obj, pbit, queue_id, link, &rdd_pbit_to_queue_entry_set, (int)tbl->index);

    return rc;
}

/** This optional callback is called called at object init time
 *  before initial attributes are set.
 *  If function returns error code !=0, object creation is aborted
 */
static int pbit_to_queue_pre_init(struct bdmf_object *mo)
{
    pbit_to_queue_drv_priv_t *tbl = (pbit_to_queue_drv_priv_t *)bdmf_obj_data(mo);
    int i;

    /* Set defaults */
    for (i = 0; i < sizeof(tbl->pbit)/sizeof(tbl->pbit[0]); i++)
        tbl->pbit[i] = BDMF_INDEX_UNASSIGNED;
    tbl->index = BDMF_INDEX_UNASSIGNED;
    DLIST_INIT(&tbl->owner_list);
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
static int pbit_to_queue_post_init(struct bdmf_object *mo)
{
    pbit_to_queue_drv_priv_t *tbl = (pbit_to_queue_drv_priv_t *)bdmf_obj_data(mo);

    /* if index is not set explicitly - assign free */
    if (tbl->index < 0)
    {
        int i;
        /* Find and assign free index */
        for (i = 0; i < RDPA_PBIT_TO_PRTY_MAX_TABLES; i++)
        {
            if (!pbit_to_queue_objects[i])
            {
                tbl->index = i;
                break;
            }
        }
    }
    if ((unsigned)tbl->index >= RDPA_PBIT_TO_PRTY_MAX_TABLES)
        BDMF_TRACE_RET_OBJ(BDMF_ERR_PARM, mo, "Table index %u is out of range\n", (unsigned)tbl->index);

    if (pbit_to_queue_objects[tbl->index])
        BDMF_TRACE_RET_OBJ(BDMF_ERR_ALREADY, mo, "%s index %d is already exists\n", mo->name, (int)tbl->index);

    /* set object name */
    snprintf(mo->name, sizeof(mo->name), "pbit_to_queue/table=%ld", tbl->index);

    pbit_to_queue_objects[tbl->index] = mo;

    return 0;
}

static void pbit_to_queue_destroy(struct bdmf_object *mo)
{
    pbit_to_queue_drv_priv_t *tbl = (pbit_to_queue_drv_priv_t *)bdmf_obj_data(mo);
    
    if (tbl->index >= RDPA_PBIT_TO_PRTY_MAX_TABLES)
        return;
                         
    if (pbit_to_queue_objects[tbl->index] == mo) 
        pbit_to_queue_objects[tbl->index] = NULL;
}

/** "pbit_to_queue" attribute's "write" callback */
static int pbit_to_queue_attr_queue_write(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index pbit, const void *val, uint32_t size)
{
    pbit_to_queue_drv_priv_t *tbl = (pbit_to_queue_drv_priv_t *)bdmf_obj_data(mo);
    linked_object_t *tmp_entry, *entry = NULL;
    int rc = 0;
    uint32_t queue_id = *(uint32_t *)val;

    DLIST_FOREACH_SAFE(entry, &tbl->owner_list, list, tmp_entry) 
    {   
        struct bdmf_object *obj = entry->obj;
        rc = _pbit_to_queue_set_single_entry(mo, 1, obj, pbit, queue_id, 1);
        if (rc < 0)
        {
            BDMF_TRACE_ERR("Can't link pbit %d queue %d to object %s , rdd_error = %d\n",
                    (int)pbit, (int)(queue_id), obj->name, rc);
            if (rc != BDMF_ERR_NOENT)
                goto exit;
            else
                rc = 0;
        }
    }
    tbl->pbit[pbit] = queue_id;

exit:

    return rc;
}

/* "pbit_to_queue" attribute "read" callback */
static int pbit_to_queue_attr_queue_read(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index pbit, void *val, uint32_t size)
{
    pbit_to_queue_drv_priv_t *tbl = (pbit_to_queue_drv_priv_t *)bdmf_obj_data(mo);

    if (tbl->pbit[pbit] == BDMF_INDEX_UNASSIGNED)
        return BDMF_ERR_NOENT;

    *(uint32_t *)val = tbl->pbit[pbit];
    return 0;
}

static int get_owner_type(struct bdmf_object *owner)
{
    int type = -1;
    if (owner->drv == rdpa_llid_drv())
        return OWNER_TYPE_LLID;
    if (owner->drv == rdpa_tcont_drv())
        return OWNER_TYPE_TCONT;
    if (owner->drv == rdpa_port_drv())
        return OWNER_TYPE_PORT;
    return type;
}

/* get table from linked object */
static struct bdmf_object *get_owner_table(struct bdmf_object *other, int type)
{
    struct bdmf_object *tmp = NULL;

    switch (type)
    {
    case OWNER_TYPE_PORT:
        tmp = port_pbit_to_queue_get(other);
        break;
    case OWNER_TYPE_TCONT:
        tmp = tcont_pbit_to_queue_get(other);
        break;
    case OWNER_TYPE_LLID:
        tmp = llid_pbit_to_queue_get(other);
        break;
    default:
        BDMF_TRACE_ERR("We should never reach this code\n");
    }
    return tmp;
}

/* set table to linked object */
static void set_owner_table(struct bdmf_object *mo, struct bdmf_object *other, int type)
{
    switch (type)
    {
    case OWNER_TYPE_PORT:
        port_pbit_to_queue_set(other, mo);
        break;
    case OWNER_TYPE_TCONT:
        tcont_pbit_to_queue_set(other, mo);
        break;
    case OWNER_TYPE_LLID:
        llid_pbit_to_queue_set(other, mo);
        break;
    default:
        BDMF_TRACE_ERR("We should never reach this code\n");
    }
}

static bdmf_error_t update_table(struct bdmf_object *mo, struct bdmf_object *other, int type, char add)
{
    pbit_to_queue_drv_priv_t *tbl = (pbit_to_queue_drv_priv_t *)bdmf_obj_data(mo);
    linked_object_t *tmp_entry, *entry = NULL;

    if (add)
    {
        struct bdmf_object *tmp = get_owner_table(other, type);
        if (tmp) 
        {   
            BDMF_TRACE_ERR(" %s already has linked table %s\n", other->name, tmp->name);
            return BDMF_ERR_ALREADY;
        }

        entry = bdmf_alloc(sizeof(linked_object_t));
        if (!entry)
        {
            BDMF_TRACE_ERR("memory allocation failure\n");
            return BDMF_ERR_INTERNAL;
        }           
        entry->obj = other;
        DLIST_INSERT_HEAD(&tbl->owner_list, entry, list); 
        set_owner_table(mo, other, type);
    }
    else
    {   
        /* first remove from owner */
        set_owner_table(NULL, other, type);
    
        DLIST_FOREACH_SAFE(entry, &tbl->owner_list, list, tmp_entry)
        {
            if (entry->obj == other)
            {
                /* removing of the configuration from rdd is done by unlink function */
                DLIST_REMOVE(entry, list);
                bdmf_free(entry);
            }
        }
    }
    return 0;
}

static char check_queue_configured(struct bdmf_object *mo, struct bdmf_object *other, pbit_to_queue_drv_priv_t *pbit_to_queue) 
{
    bdmf_error_t rc = 0; 
    int i; 

    for (i = 0; i < 8; i++)
    {
        if (pbit_to_queue->pbit[i] != BDMF_INDEX_UNASSIGNED)
            rc = _pbit_to_queue_set_single_entry(mo, 0, other, i, pbit_to_queue->pbit[i], 1);

        if (rc)
        {
            BDMF_TRACE_RET_OBJ(BDMF_ERR_INTERNAL, mo, "Can't configure pbit %d to queue %d mapping  not configured on port %s\n",
                i, (int)(pbit_to_queue->pbit[i]), other->name);
        }
    }
    return 0;
}

/** Called when port is linked with port or pbit_to_queue */
static int pbit_to_queue_link_owner(struct bdmf_object *mo, struct bdmf_object *other,
    const char *link_attrs)
{
    pbit_to_queue_drv_priv_t *pbit_to_queue = (pbit_to_queue_drv_priv_t *)bdmf_obj_data(mo);
    int rc = -1, i, type;
    
    type = get_owner_type(other);
    if (type == -1)
    {
        BDMF_TRACE_ERR("Object %s, can't be linked to pbit to queue table\n", other->name);
        return BDMF_ERR_NOT_SUPPORTED;
    }

    rc = update_table(mo, other, type, 1);
    if (rc) 
        return rc;
    
    rc = check_queue_configured(mo, other, pbit_to_queue);
    if (rc) 
        goto exit; 
     
    /* push configuration to runner  */
    for (i = 0; i < 8; i++)
    {
        bdmf_index queue_idx = pbit_to_queue->pbit[i] != BDMF_INDEX_UNASSIGNED ? pbit_to_queue->pbit[i] : 0;

        if (pbit_to_queue->pbit[i] != BDMF_INDEX_UNASSIGNED)
            rc = _pbit_to_queue_set_single_entry(mo, 1, other, i, queue_idx, 1);

        if (rc)
        {
            BDMF_TRACE_RET_OBJ(BDMF_ERR_INTERNAL, mo,
                "Can't link pbit %d to queue %d on  port %s , rdd_error = %d\n", i, (int)queue_idx, 
                other->name, rc);
        }
    }

exit: 
    /* remove refernce in case of error */
    if (rc)
        update_table(mo, other, type, 0);
    return rc;
}

/** Called when port is unlinked from pbit_to_queue */
static void pbit_to_queue_unlink_owner(struct bdmf_object *mo, struct bdmf_object *other)
{
    int rc = 0, i;
    int type = get_owner_type(other);

    
    /* remove refernce  */
    update_table(mo, other, type, 0);

    for (i = 0; i < 8; i++)
    {
        rc = _pbit_to_queue_set_single_entry(mo, 1, other, i, 0, 0);
        if (rc)
            return;
    }

    rdpa_qos_to_queue_unlink_other_ex(other, RDPA_BS_TC_TO_QUEUE_TABLE_SIZE, 1);
}

/* Object attribute descriptors */
static struct bdmf_attr pbit_to_queue_attrs[] = {
    { .name = "table", .help = "Table index", .type = bdmf_attr_number,
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE_INIT | BDMF_ATTR_CONFIG | BDMF_ATTR_KEY,
        .size = sizeof(bdmf_index), .offset = offsetof(pbit_to_queue_drv_priv_t, index)
    },
    { .name = "pbit_map", .help = "Priority array", .type = bdmf_attr_number,
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .size = sizeof(uint32_t), .offset = offsetof(pbit_to_queue_drv_priv_t, pbit),
        .min_val = 0, .array_size = 8,
        .write = pbit_to_queue_attr_queue_write, .read = pbit_to_queue_attr_queue_read
    },

    BDMF_ATTR_LAST
};

static int pbit_to_queue_drv_init(struct bdmf_type *drv);
static void pbit_to_queue_drv_exit(struct bdmf_type *drv);

struct bdmf_type pbit_to_queue_drv = {
    .name = "pbit_to_queue",
    .parent = "system",
    .description = "PBIT to priority mapping table",
    .drv_init = pbit_to_queue_drv_init,
    .drv_exit = pbit_to_queue_drv_exit,
    .pre_init = pbit_to_queue_pre_init,
    .post_init = pbit_to_queue_post_init,
    .destroy = pbit_to_queue_destroy,
    .link_down = pbit_to_queue_link_owner,
    .unlink_down = pbit_to_queue_unlink_owner,
    .link_up = pbit_to_queue_link_owner,
    .unlink_up = pbit_to_queue_unlink_owner,
    .extra_size = sizeof(pbit_to_queue_drv_priv_t),
    .aattr = pbit_to_queue_attrs,
    .flags = BDMF_DRV_FLAG_MUXUP | BDMF_DRV_FLAG_MUXDOWN,
    .max_objs = RDPA_PBIT_TO_PRTY_MAX_TABLES,
};
DECLARE_BDMF_TYPE(rdpa_pbit_to_queue, pbit_to_queue_drv);

/* Init/exit module. Cater for GPL layer */
static int pbit_to_queue_drv_init(struct bdmf_type *drv)
{
#ifdef BDMF_DRIVER_GPL_LAYER
    f_rdpa_pbit_to_queue_drv = rdpa_pbit_to_queue_drv;
    f_rdpa_pbit_to_queue_get = rdpa_pbit_to_queue_get;
#endif
    return 0;
}

static void pbit_to_queue_drv_exit(struct bdmf_type *drv)
{
#ifdef BDMF_DRIVER_GPL_LAYER
    f_rdpa_pbit_to_queue_drv = NULL;
    f_rdpa_pbit_to_queue_get = NULL;
#endif
}

/***************************************************************************
 * Functions declared in auto-generated headers
 **************************************************************************/

/** Get pbit_to_queu object by key */
int rdpa_pbit_to_queue_get(bdmf_number _table_, bdmf_object_handle *_obj_)
{
    if (!pbit_to_queue_objects[_table_] || pbit_to_queue_objects[_table_]->state == bdmf_state_deleted)
        return BDMF_ERR_NOENT;

    bdmf_get(pbit_to_queue_objects[_table_]);

    *_obj_ =  pbit_to_queue_objects[_table_];
    return 0;
}


