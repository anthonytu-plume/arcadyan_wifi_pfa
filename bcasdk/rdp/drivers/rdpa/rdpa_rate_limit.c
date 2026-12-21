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
#include "rdpa_common.h"
#include "rdpa_rate_limit.h"
#include "rdd_scheduling.h"
#if (CHIP_VER >= RDP_GEN_100)
#include "drv_tm_type_mapping.h"
#endif

#ifdef TM_C_CODE
#define MAX_NUMBER_OF_LINKED_OBJECTS 4
#else
#define MAX_NUMBER_OF_LINKED_OBJECTS 1
#endif

static struct bdmf_object *global_rl_objects[RDPA_TM_MAX_RATE_LIMIT];

/* rate_limit object private data */
typedef struct {
    bdmf_index index;            /**< rate_limit index */
    rdpa_rl_cfg_t cfg;           /**< Configuration */
    struct bdmf_object *egress_tm_obj;
    int linked_client[MAX_NUMBER_OF_LINKED_OBJECTS];    /* Queues linked to a given RL object must all be assciated to the same egress_tm */
    int16_t budget_id_sir;           /**< used budget_id_sir for reuse */
    int16_t budget_id_pir;           /**< used budget_id_pir for reuse */
} rate_limit_drv_priv_t;


/** This optional callback is called called at object init time
 *  before initial attributes are set.
 *  If function returns error code !=0, object creation is aborted
 */


static int rate_limit_pre_init(struct bdmf_object *mo)
{
    int i;
    rate_limit_drv_priv_t *rate_limit = (rate_limit_drv_priv_t *)bdmf_obj_data(mo);

    rate_limit->index = BDMF_INDEX_UNASSIGNED;
    rate_limit->cfg.af_rate = 0;
    rate_limit->cfg.be_rate = 0;
#if (CHIP_VER >= RDP_GEN_100)
    rate_limit->cfg.burst_size = TM_SHAPING_BURST_SIZE_DEFAULT;
#endif
    rate_limit->budget_id_sir = BDMF_INDEX_UNASSIGNED;
    rate_limit->budget_id_pir = BDMF_INDEX_UNASSIGNED;

    for (i = 0; i < MAX_NUMBER_OF_LINKED_OBJECTS; i++)
        rate_limit->linked_client[i] = RL_LINK_EMPTY;

    rate_limit->egress_tm_obj = NULL;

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
static int rate_limit_post_init(struct bdmf_object *mo)
{
    int i;
    rate_limit_drv_priv_t *rate_limit = (rate_limit_drv_priv_t *)bdmf_obj_data(mo);
    /* Find an empty SW index if BDMF_INDEX_UNASSIGNED */
    if (rate_limit->index == BDMF_INDEX_UNASSIGNED)
    {
        /* Find and assign free hw index */
        for (i = 0; i < RDPA_TM_MAX_RATE_LIMIT; i++)
        {
            if (!global_rl_objects[i])
            {
                rate_limit->index = i;
                break;
            }
        }
    }

    if (rate_limit->index == BDMF_INDEX_UNASSIGNED)
        BDMF_TRACE_RET(BDMF_ERR_PARM, "Too many rate_limits configured! Exceeded %d allowed rate_limits\n", RDPA_TM_MAX_RATE_LIMIT);
     
    /* Check there is no already rate_limit with this index */
    if (global_rl_objects[rate_limit->index])
        BDMF_TRACE_RET(BDMF_ERR_ALREADY, "%s already exists\n", mo->name);
   
    /* set object name */
    snprintf(mo->name, sizeof(mo->name), "rate_limit/index=%ld", rate_limit->index);

    global_rl_objects[rate_limit->index] = mo;
    return 0;
}

extern int egress_tm_attr_rl_object_on_change(struct bdmf_object *mo);
extern int egress_tm_queue_rate_limit_objects_change(struct bdmf_object *mo, int index);
#if (CHIP_VER >= RDP_GEN_100)
extern int egress_tm_detach_rate_limit(struct bdmf_object *mo, bdmf_object_handle rl_obj, int client_index);

static void rate_limit_pre_destroy(struct bdmf_object *mo)
{
    rate_limit_drv_priv_t *rate_limit = (rate_limit_drv_priv_t *)bdmf_obj_data(mo);
    struct bdmf_object *egress_tm_obj = rate_limit->egress_tm_obj;
    int i;

    if (!egress_tm_obj)
        return;

    /* Reset each linked client's rl_cfg to default (NULL) before the rate_limit
     * object is freed, so no client is left with a dangling pointer.
     * egress_tm_detach_rate_limit updates both the hardware scheduler and the
     * stored queue_cfg/rl_cfg field, then clears the linked_client[] entry.
     */
    for (i = 0; i < MAX_NUMBER_OF_LINKED_OBJECTS; i++)
    {
        if (rate_limit->linked_client[i] != RL_LINK_EMPTY)
        {
            int rc = egress_tm_detach_rate_limit(egress_tm_obj, mo, rate_limit->linked_client[i]);
            if (rc < 0)
                BDMF_TRACE_ERR("rate_limit/%ld pre_destroy: failed to detach client %d, rc=%d\n",
                    rate_limit->index, rate_limit->linked_client[i], rc);
        }
    }
}
#endif

static void rate_limit_destroy(struct bdmf_object *mo)
{
    rate_limit_drv_priv_t *rate_limit = (rate_limit_drv_priv_t *)bdmf_obj_data(mo);

    /* In case of object already exist bdmf calls destroy callback with a new object (which is about to be released). We
     * don't want to delete the original object from the global array */
    if (global_rl_objects[rate_limit->index] != mo)
        return;

    global_rl_objects[rate_limit->index] = NULL;
    /* TODO configure runner */
}

/* "cfg" attribute "write" callback */
static int rate_limit_attr_cfg_write(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, const void *val, uint32_t size)
{
    int rc = 0;
    rate_limit_drv_priv_t *rate_limit = (rate_limit_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_rl_cfg_t *cfg = (rdpa_rl_cfg_t *)val;
    memcpy(&rate_limit->cfg, cfg, sizeof(*cfg));

    if (rate_limit->egress_tm_obj) 
    {
        int i;
        for (i = 0; i < MAX_NUMBER_OF_LINKED_OBJECTS; i++)
        {
            if (rate_limit->linked_client[i] != RL_LINK_EMPTY)
            {
                if (rate_limit->linked_client[i] == RL_LINK_OBJECT)
                    rc = egress_tm_attr_rl_object_on_change(rate_limit->egress_tm_obj);                                         /* Change egress_tm scheduler RL config */
                else
                    rc = egress_tm_queue_rate_limit_objects_change(rate_limit->egress_tm_obj, rate_limit->linked_client[i]);    /* Change egress_tm queue(s)  RL config */
            }
        }
    }
    return rc;
}


/* "in_use" attribute "read" callback */
static int rate_limit_in_use(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, void *val, uint32_t size)
{
    rate_limit_drv_priv_t *rate_limit = (rate_limit_drv_priv_t *)bdmf_obj_data(mo);
    if (rate_limit->egress_tm_obj) 
        *((bdmf_boolean *)val) = 1;
    else
        *((bdmf_boolean *)val) = 0;
    return 0;
}

/*  tm_rate_limit_cfg aggregate type : rate_limit configuration */
struct bdmf_aggr_type tm_rate_limit_cfg_type = {
    .name = "tm_rate_limit_cfg", .struct_name = "rdpa_rl_cfg_t",
    .help = "Rate_limit Configuration",
    .size = sizeof(rdpa_rl_cfg_t),
    .fields = (struct bdmf_attr[]) {
        { .name = "af_rate", .help = "AF (assured forwarding) rate min rate - 100,000bps", .type = bdmf_attr_number,
            .size = sizeof(bdmf_rate_t), .offset = offsetof(rdpa_rl_cfg_t, af_rate)
        },
        { .name = "be_rate", .help = "BE (best effort) rate", .type = bdmf_attr_number,
            .size = sizeof(bdmf_rate_t), .offset = offsetof(rdpa_rl_cfg_t, be_rate)
        },
        { .name = "burst_size", .help = "Burst size", .type = bdmf_attr_number,
            .size = sizeof(uint32_t), .offset = offsetof(rdpa_rl_cfg_t, burst_size)
        },
        BDMF_ATTR_LAST
    }
};
DECLARE_BDMF_AGGREGATE_TYPE(tm_rate_limit_cfg_type);

/* Object attribute descriptors */
static struct bdmf_attr rate_limit_attrs[] = {
    { .name = "index", .help = "Rate_limit Index", .type = bdmf_attr_number,
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE_INIT | BDMF_ATTR_CONFIG | BDMF_ATTR_KEY,
        .size = sizeof(bdmf_index), .offset = offsetof(rate_limit_drv_priv_t, index),
        .max_val = (RDPA_TM_MAX_RATE_LIMIT - 1), .min_val = 0
    },
    { .name = "cfg", .help = "Configuration",
        .type = bdmf_attr_aggregate, .ts.aggr_type_name = "tm_rate_limit_cfg",
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .offset = offsetof(rate_limit_drv_priv_t, cfg),
        .write = rate_limit_attr_cfg_write
    },
    { .name = "in_use", .help = "Is object in use",
        .flags = BDMF_ATTR_READ,
        .type = bdmf_attr_boolean,
        .read = rate_limit_in_use
    },
    BDMF_ATTR_LAST
};

static int rate_limit_drv_init(struct bdmf_type *drv);
static void rate_limit_drv_exit(struct bdmf_type *drv);

struct bdmf_type rate_limit_drv = {
    .name = "rate_limit",
    .parent = "system", 
    .description = "Traffic Rate_limit",
    .drv_init = rate_limit_drv_init,
    .drv_exit = rate_limit_drv_exit,
    .pre_init = rate_limit_pre_init,
    .post_init = rate_limit_post_init,
#if (CHIP_VER >= RDP_GEN_100)
    .pre_destroy = rate_limit_pre_destroy,
#endif
    .destroy = rate_limit_destroy,
    .extra_size = sizeof(rate_limit_drv_priv_t),
    .max_objs = RDPA_TM_MAX_RATE_LIMIT,
    .aattr = rate_limit_attrs,
};
DECLARE_BDMF_TYPE(rdpa_rate_limit, rate_limit_drv);

/* Init/exit module. Cater for GPL layer */
static int rate_limit_drv_init(struct bdmf_type *drv)
{
#ifdef BDMF_DRIVER_GPL_LAYER
    f_rdpa_rate_limit_drv = rdpa_rate_limit_drv;
    f_rdpa_rate_limit_get = rdpa_rate_limit_get;
#endif
    return 0;
}

static void rate_limit_drv_exit(struct bdmf_type *drv)
{
#if 0
    f_rdpa_rate_limit_drv = NULL;
    f_rdpa_rate_limit_get = NULL;
#endif
}

/***************************************************************************
 * Functions declared in auto-generated header
 **************************************************************************/

/** Get rate_limit object by key
 * \param[in] rate_limit_key      Object key
 * \param[out] rl_cfg     Object handle
 * \return  0=OK or error <0
 */
int rdpa_rate_limit_get(const bdmf_number _key_, bdmf_object_handle *_obj_)
{
    return rdpa_obj_get(global_rl_objects, RDPA_TM_MAX_RATE_LIMIT, _key_, _obj_);
}

/** Get rate_limit object by key
 * \param[in] rl_cfg        Object handle
 * \param[out] cfg                  Object cfg structure
 * \return  0=OK or error <0
 */
int rdpa_rate_limit_get_data(bdmf_object_handle _obj_, rdpa_tm_rl_cfg_t *cfg)
{
    rate_limit_drv_priv_t *rate_limit;
    if (!_obj_)
        return BDMF_ERR_INTERNAL;

    rate_limit = (rate_limit_drv_priv_t *)bdmf_obj_data(_obj_);
    cfg->af_rate = rate_limit->cfg.af_rate;
    cfg->be_rate = rate_limit->cfg.be_rate;
    cfg->budget_id_sir = rate_limit->budget_id_sir;
    cfg->budget_id_pir = rate_limit->budget_id_pir;
    cfg->burst_size = rate_limit->cfg.burst_size;
    cfg->residue = 0;
    cfg->_obj_ = _obj_;

    BDMF_TRACE_DBG("rl_get = af=%d be=%d budget_id_sir=%d budget_id_pir=%d\n", (int)cfg->af_rate, (int)cfg->be_rate, cfg->budget_id_sir, cfg->budget_id_pir);
    return 0;
}

/** link rate_limit object to egress_tm object
 * \param[in] _obj_             Object handle
 * \param[in] rc_id             exist rc_id
 * \return  0=OK or error <0
 */
int _rdpa_rate_limit_set_budget_id(bdmf_object_handle _obj_, int16_t budget_id, uint8_t sir_pir)
{
    rate_limit_drv_priv_t *rate_limit;
    if (!_obj_) 
        return BDMF_ERR_NOENT;
    rate_limit = (rate_limit_drv_priv_t *)bdmf_obj_data(_obj_);
    if (sir_pir == RL_SIR)
        rate_limit->budget_id_sir = budget_id;
    else
        rate_limit->budget_id_pir = budget_id;
    BDMF_TRACE_DBG("set to rate limit budget_id_sir = %d, budget_id_pir = %d\n", rate_limit->budget_id_sir, rate_limit->budget_id_pir);
    return 0;
}

/** link rate_limit object to egress_tm object
 * \param[in] _obj_             Object handle
 * \param[in] egress_tm_obj     egress_tmObject handle
 * \param[in] link_to_queue     is it queue or RL
 * \return  0=OK or error <0
 */
int _rdpa_rate_limit_add_link(bdmf_object_handle _obj_, struct bdmf_object *egress_tm_obj, int link_to_queue)
{
    rate_limit_drv_priv_t *rate_limit;
    int i;
    int found = 0;
    if ((!_obj_) || (egress_tm_obj == NULL))
        return BDMF_ERR_NOENT;
    rate_limit = (rate_limit_drv_priv_t *)bdmf_obj_data(_obj_);

    if (rate_limit->egress_tm_obj != NULL)
    {
        if (rate_limit->egress_tm_obj != egress_tm_obj)
        {
            BDMF_TRACE_ERR("cant re-use rate_limit object for more then one egress_tm, please create new RL object for that purpose\n");
            return BDMF_ERR_NOT_LINKED;
        }
    }
    rate_limit->egress_tm_obj = egress_tm_obj;

    /* first check if already exist, in case yes, just dont do anything with success return*/
    for (i = 0; i < MAX_NUMBER_OF_LINKED_OBJECTS; i++)
    {
        if (rate_limit->linked_client[i] != RL_LINK_EMPTY)
        {
            if ((link_to_queue == -1) && (rate_limit->linked_client[i] == RL_LINK_OBJECT))  /* RL already linked to the egress_tm (only one linked egress_tm possible)   */
                return 0;
            if ((link_to_queue != -1) && (rate_limit->linked_client[i] == link_to_queue))   /* RL already linked to the refered queues (multiple linked queues possible) */
                return 0;
        }
    }

    /* if we here, we didnt find this entity, now link it if posible*/
    for (i = 0; i < MAX_NUMBER_OF_LINKED_OBJECTS; i++)
    {
        if (rate_limit->linked_client[i] == RL_LINK_EMPTY)
        {
            if (link_to_queue != -1)
            {   /* Link to a queue */
                rate_limit->linked_client[i] = link_to_queue;
            }
            else
            {   /* Link to an egress_tm object */
                rate_limit->linked_client[i] = RL_LINK_OBJECT;
            }
            found = 1;
            break;
        }
    }
    if (!found)
    {
        BDMF_TRACE_ERR("cant use rate limit object more then %d\n", MAX_NUMBER_OF_LINKED_OBJECTS);
        return BDMF_ERR_NOT_LINKED;
    }

    return 0;
}

int _rdpa_rate_limit_remove_link(bdmf_object_handle _obj_, int queue_or_object)
{
    rate_limit_drv_priv_t *rate_limit;
    int reset_rate_limit;
    int i;
    if (!_obj_)
        return BDMF_ERR_NOENT;
    rate_limit = (rate_limit_drv_priv_t *)bdmf_obj_data(_obj_);

    for (i = 0; i < MAX_NUMBER_OF_LINKED_OBJECTS; i++)
    {
        if (rate_limit->linked_client[i] == queue_or_object)
        {
            rate_limit->linked_client[i] = RL_LINK_EMPTY;
        }
    }

    reset_rate_limit = 1;
    for (i = 0; i < MAX_NUMBER_OF_LINKED_OBJECTS; i++)
    {
        if (rate_limit->linked_client[i] != RL_LINK_EMPTY)
        {
            reset_rate_limit = 0;
            break;
        }
    }
    if (reset_rate_limit == 1)
    {
        rate_limit->budget_id_sir = BDMF_INDEX_UNASSIGNED;
        rate_limit->budget_id_pir = BDMF_INDEX_UNASSIGNED;
        rate_limit->egress_tm_obj = NULL;
    }
    return 0;
}

int _rdpa_rate_limit_remove_all_links(bdmf_object_handle _obj_)
{
    rate_limit_drv_priv_t *rate_limit;
    int i;
    if (!_obj_)
        return BDMF_ERR_NOENT;
    rate_limit = (rate_limit_drv_priv_t *)bdmf_obj_data(_obj_);

    rate_limit->egress_tm_obj = NULL;
    for (i = 0; i < MAX_NUMBER_OF_LINKED_OBJECTS; i++)
    {
        rate_limit->linked_client[i] = RL_LINK_EMPTY;
    }
    rate_limit->budget_id_sir = BDMF_INDEX_UNASSIGNED;
    rate_limit->budget_id_pir = BDMF_INDEX_UNASSIGNED;
    return 0;
}
