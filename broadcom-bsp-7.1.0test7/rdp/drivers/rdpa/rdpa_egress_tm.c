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
 * rdpa_egress_tm.c
 *
 *  Created on: Aug 17, 2012
 *      Author: igort
 */

#include "bdmf_dev.h"
#include "rdpa_api.h"
#include "rdpa_common.h"
#include "rdd.h"
#include "rdpa_egress_tm_inline.h"
#include "rdpa_egress_tm_ex.h"
#include "xrdp_drv_qm_ag.h"
#include "rdp_drv_qm.h"
#include "rdd_runner_proj_defs.h"
#include "rdpa_int.h"
#include "rdd_scheduling.h"
#ifdef DCL_SUPPORT
#include "rdp_drv_dcl.h"
#endif
#if defined(CONFIG_BCM_PON) || defined(CONFIG_BCM963158) || defined(CONFIG_BCM96813)
#include <rdpa_epon.h>
#endif


#ifndef FALSE
#define FALSE (0)
#endif

/* Max number of scheduling levels */
#define EGRESS_TM_MAX_SCHED_LEVELS      2

/*us overall rl egress_tm index, used for get us_overall_rl_obj*/
#define OVERALL_RL_TM_INDEX          -1

/***************************************************************************
 * egress_tm object type
 **************************************************************************/

/* Overview:
 * - egress_tm objects form an hierarchy using "subsidiary" attribute
 *   (subs_tms[] in tm_drv_priv_t structure)
 * - top-level object in hierarchy can be "bound" to multiple channels (TCONTs,
 *   PORTs) using _rdpa_egress_tm_channel_set()
 * - channel contexts (tm_channel_t) are pre-allocated in per-direction arrays
 *   pon_channels, eth_channels
 *      - egress_tm and owner fields in unbound channel context are NULL.
 *              - egress_tm is top objecvt in hierarchy
 *              - owner is port/tcont object that "owns" the channel
 *      - each channel context points to LL of dynamically-allocated rate
 *        controller contexts (tm_qtm_ctl_t).
 *      - channel context also contains RDD's channel_id
 * - rate controller context (tm_qtm_ctl_t) is allocated per channel x per
 *   queue-level egress_tm
 *      - rate controller context contains per-queue array of hash entries which
 *        are inserted into global hash table when queue is configured
 *      - rate controller context also contains RDD's rc_id
 * - global hash table tm_queue_hash[] is used for fast mapping
 *   { dir, channel_id, queue_id } --> { rc_id, priority }
 *
 * - RDD-related resources, including rate controller contexts are allocated
 *   when channel is bound
 * - RDD queues are allocated and added to hash, when
 *   queue_cfg[].drop_thresahold on bound egress_tm is set > 0
 */

/* hash table for mapping (channel,queue) --> (egress_tm, queue_index) */

/* hash entry. stored inside tm_drv_priv_t structure.
 * Therefore, tm_drv_priv_t pointer is recoverable given the tm_queue_hash_entry pointer
 */


struct bdmf_object *tm_objects[RDPA_TM_MAX_US_SCHED + RDPA_TM_MAX_DS_SCHED];
struct bdmf_object *us_overall_rl_obj;
extern int _rdpa_rate_limit_add_link(bdmf_object_handle _obj_, struct bdmf_object *egress_tm_obj, int link_to_queue);
extern int _rdpa_rate_limit_remove_all_links(bdmf_object_handle _obj_);
extern int _rdpa_rate_limit_remove_link(bdmf_object_handle _obj_, int queue_or_object);

/* count the number of non service queue egress_tm */
int num_normal_ds_tm;
int num_normal_us_tm;

extern dpi_params_t *p_dpi_cfg;
extern qm_mbr_profile mbr_profile[QM_MBR_PROFILE__NUM_OF];

#ifdef EPON
bdmf_boolean orl_tm_linked_to_llid; /* flag shows if "ORL TM" (only 1 TM configs
                                              ORL) is linked to LLID*/
#endif

/* US / DS / SQ channel contexts */
tm_channel_t pon_channels[RDPA_MAX_US_CHANNELS];
tm_channel_t eth_channels[RDPA_MAX_DS_CHANNELS];
#ifdef TM_C_CODE
/* real require size is 1, but it use same hash as DS this is WA for it*/
tm_channel_t sq_channels[RDPA_MAX_DS_CHANNELS];
#endif
#if (CHIP_VER >= RDP_GEN_100)
tm_channel_t gsu_cpu_rx_channels[RDPA_MAX_DS_CHANNELS];
#endif

int egress_tm_allows_queues(tm_drv_priv_t *tm)
{
#ifdef TM_C_CODE
    /* egress tms of levels "queue" and "secondary" are similar in the sense that both have queues */
    return ((tm->level == rdpa_tm_level_queue) || (tm->level == rdpa_tm_level_secondary));
#else
    return (tm->level == rdpa_tm_level_queue);
#endif
}

rdpa_tm_rl_cfg_t *egress_tm_rate_limit_get_by_pointer(bdmf_object_handle _obj_, rdpa_tm_rl_cfg_t *cfg)
{
    int res;
    res = rdpa_rate_limit_get_data(_obj_, cfg);
    return (res == 0 ? cfg : NULL);
}

static tm_drv_priv_t *egress_tm_get_top(tm_drv_priv_t *tm)
{
    while (tm->upper_level_tm)
        tm = (tm_drv_priv_t *)bdmf_obj_data(tm->upper_level_tm);
    return tm;
}

bdmf_object_handle egress_tm_get_top_object(bdmf_object_handle mo)
{
    tm_drv_priv_t *tm = (tm_drv_priv_t *)bdmf_obj_data(mo);
    return egress_tm_get_top(tm)->this;
}

/* Calculate total number of scheduling levels in hierarchy */
static int egress_tm_num_levels(struct bdmf_object *mo, int level)
{
    tm_drv_priv_t *tm = (tm_drv_priv_t *)bdmf_obj_data(mo);
    int max_sub_levels = 0;
    int sub_levels;
    int ns;

    if (tm->mode == rdpa_tm_sched_disabled)
        return 1;

    if (tm->level != rdpa_tm_level_egress_tm)
        return 1;

    /* Prevent infinite recursion */
    if (level > EGRESS_TM_MAX_SCHED_LEVELS)
        return level;

    for (ns = 0; ns < RDPA_TM_MAX_SCHED_ELEMENTS; ns++)
    {
        if (tm->sub_tms[ns])
        {
            sub_levels = egress_tm_num_levels(tm->sub_tms[ns], level + 1);
            if (sub_levels > max_sub_levels)
                max_sub_levels = sub_levels;
        }
    }

    return max_sub_levels + 1;
}

/* Check total number of levels in hierarchy */
static int egress_tm_check_levels(struct bdmf_object *mo)
{
    int levels = egress_tm_num_levels(egress_tm_get_top_object(mo), 0);
    if (levels > EGRESS_TM_MAX_SCHED_LEVELS)
    {
        BDMF_TRACE_RET_OBJ(BDMF_ERR_NOT_SUPPORTED, mo, "Max number of scheduling levels (%d > %d) exceeded\n",
            levels, EGRESS_TM_MAX_SCHED_LEVELS);
    }
    return 0;
}

/* Check if scheduling element should be WRR-scheduled */
bdmf_boolean egress_tm_is_wrr_elem(tm_drv_priv_t *tm, bdmf_index index)
{
    if (tm->mode == rdpa_tm_sched_wrr)
        return 1;

    /* For SP_WRR mode, scheduling element is WRR if index >= number of SP elements */
    if ((tm->mode == rdpa_tm_sched_sp_wrr) && (index >= tm->num_sp_elements))
        return 1;

    return 0;
}

/* Validate scheduling hierarchy */
static int egress_tm_validate_hierarchy(struct bdmf_object *mo)
{
    tm_drv_priv_t *tm = (tm_drv_priv_t *)bdmf_obj_data(mo);
    int ns;
    int rc = 0;

    /* channel_id must be set for SP/WRR scheduler */
    if (!tm->overall_rl && tm->upper_level_tm && !egress_tm_channel_get_first(mo))
        BDMF_TRACE_RET_OBJ(BDMF_ERR_STATE, mo, "Channel is not set\n");

    /* For WRR scheduler all subsidiary schedulers must have af rate == 0
     * For SP scheduler all subsidiary schedulers must have be rate == 0
     */
    for (ns = 0; ns < RDPA_TM_MAX_SCHED_ELEMENTS && !rc; ns++)
    {
        if (tm->sub_tms[ns])
        {
            tm_drv_priv_t *stm = (tm_drv_priv_t *)bdmf_obj_data(tm->sub_tms[ns]);
            if (egress_tm_is_wrr_elem(tm, ns) &&
                !(stm->weight >= RDPA_MIN_WEIGHT && stm->weight <= RDPA_MAX_WEIGHT))
            {
                BDMF_TRACE_RET_OBJ(BDMF_ERR_PARM, mo, "WRR weight is not set for %s\n",
                    tm->sub_tms[ns]->name);
            }
            if (stm->level == rdpa_tm_level_egress_tm)
                rc = egress_tm_validate_hierarchy(tm->sub_tms[ns]);
        }
    }

    return rc;
}


/*
 * Channel helpers
 */

#ifdef TM_C_CODE
tm_channel_t *egress_tm_channel_get(tm_identifier_e tm_identity, int channel)
{
    tm_channel_t *ch;

    if (channel_is_eth(tm_identity) && (channel < RDPA_MAX_DS_CHANNELS))
        ch = &eth_channels[channel];
    else if (channel_is_pon(tm_identity) && (channel < RDPA_MAX_US_CHANNELS))
        ch = &pon_channels[channel];
    else if (channel_is_eth_sq(tm_identity) && (channel < RDPA_MAX_DS_CHANNELS))
        ch = &sq_channels[channel];
#if (CHIP_VER >= RDP_GEN_100)
    else if (channel_is_cpu_rx(tm_identity) && (channel < RDPA_MAX_DS_CHANNELS))
        ch = &gsu_cpu_rx_channels[channel];
#endif
    else
        ch = NULL;

    return ch;
}

#else
/* Get channel by dir, channel id */
tm_channel_t *egress_tm_channel_get(rdpa_traffic_dir dir, int channel)
{
    tm_channel_t *channels;
    int max_channels;
    if (dir == rdpa_dir_ds)
    {
        max_channels = RDPA_MAX_DS_CHANNELS;
        channels = eth_channels;
    }
    else
    {
        max_channels = RDPA_MAX_US_CHANNELS;
        channels = pon_channels;
    }
    if ((unsigned)channel >= max_channels)
        return NULL;
    return &channels[channel];
}
#endif

#if (CHIP_VER < RDP_GEN_100)
/* Get channel by top object */
int16_t egress_tm_top_channel_get(struct bdmf_object *mo)
{
    uint32_t i;
    tm_drv_priv_t *tm = (tm_drv_priv_t *)bdmf_obj_data(mo);
    int num_channels = (tm->dir == rdpa_dir_ds) ? RDPA_MAX_DS_CHANNELS : RDPA_MAX_US_CHANNELS;
    struct bdmf_object *top = egress_tm_get_top_object(mo);

    for (i = 0; i < num_channels; i++)
    {
#ifndef TM_C_CODE
        tm_channel_t *ch = egress_tm_channel_get(tm->dir, i);
#else
        tm_channel_t *ch = egress_tm_channel_get(tm->tm_identity, i);
#endif
        if ((ch != NULL) && (ch->egress_tm == top))
        {
            return ch->channel_id;
        }
    }
    return -1;
}
#endif /* (CHIP_VER < RDP_GEN_100) */


tm_channel_t *get_channel(tm_drv_priv_t *tm, int *num_channels)
{
#ifdef TM_C_CODE
    if (tm->tm_identity == TM_PON_DSL_AE)
    {
        *num_channels = RDPA_MAX_US_CHANNELS;
        return pon_channels;
    }
    else if (tm->tm_identity == TM_ETH_SQ)
    {
        *num_channels = RDPA_MAX_DS_CHANNELS;
        return sq_channels;
    }
#if (CHIP_VER >= RDP_GEN_100)
    else if (tm->tm_identity == TM_CPU_RX)
    {
        *num_channels = RDPA_MAX_DS_CHANNELS;
        return gsu_cpu_rx_channels;
    }
#endif
    else
    {
        *num_channels = RDPA_MAX_DS_CHANNELS;
        return eth_channels;
    }
#else
    if (tm->dir == rdpa_dir_ds)
    {
        *num_channels = RDPA_MAX_DS_CHANNELS;
        return eth_channels;
    }
    else
    {
        *num_channels = RDPA_MAX_US_CHANNELS;
        return pon_channels;
    }
#endif
}

/*
 * egress_tm object management callbacks
 */

/** This optional callback is called called at object init time
 *  before initial attributes are set.
 *  If function returns error code !=0, object creation is aborted
 */
static int egress_tm_pre_init(struct bdmf_object *mo)
{
    tm_drv_priv_t *tm = (tm_drv_priv_t *)bdmf_obj_data(mo);
    int n;

    tm->this = mo;
#ifdef TM_C_CODE
    tm->tm_identity = TM_STILL_NOT_DEFINED;
#endif
    tm->index = BDMF_INDEX_UNASSIGNED;
    tm->level = rdpa_tm_level_egress_tm;
    tm->rl_rate_mode = rdpa_tm_rl_single_rate;
    tm->num_queues = RDPA_DFT_NUM_EGRESS_QUEUES;
    tm->rl_cfg = NULL;
    tm->subsidiary_type = rdpa_subsidiary_generic;

    for (n = 0; n < RDPA_MAX_EGRESS_QUEUES; n++)
    {
        tm->queue_cfg[n].queue_id = BDMF_INDEX_UNASSIGNED;
        /* no special drop algorithm */
        tm->queue_cfg[n].drop_alg = rdpa_tm_drop_alg_dt;
        tm->queue_cfg[n].rl_cfg = NULL;
    }

    for (n = 0; n < RDPA_TM_MAX_SCHED_ELEMENTS; n++)
    {
        tm->sub_tms[n] = NULL;
    }

#if (CHIP_VER < RDP_GEN_100)
    tm->enable_cfg.enable = 1;
#else
    tm->enable_cfg.enable = 0;
#endif

    return 0;
}

bdmf_error_t _egress_tm_tm_index_to_dir_map(struct bdmf_object *mo)
{
    tm_drv_priv_t *tm = (tm_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_traffic_dir tm_dir;
    struct bdmf_object *pmo;
    int rc = BDMF_ERR_INTERNAL;

#ifdef TM_C_CODE
    if (tm->tm_identity != TM_STILL_NOT_DEFINED)
        return BDMF_ERR_OK;
#endif

    /* we can only verify rdpa_traffic_dir only if a port parent object is given */
    for (pmo = mo->owner; pmo && pmo->drv == rdpa_egress_tm_drv();)
        pmo = pmo->owner;

    if (pmo && pmo->drv == rdpa_port_drv())
    {
        port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(pmo);
        tm_dir = port_mapping_tm_index_get(port->type, port->index);

#if (defined(TM_C_CODE))
        tm->tm_identity = port_mapping_tm_identity_get(port->type, port->index);
#endif
    }
#ifdef CONFIG_BCM_TCONT
    else if (pmo && pmo->drv == rdpa_tcont_drv())
    {
        tm_dir = port_mapping_tm_index_get(rdpa_port_gpon, 0);
#if (defined(TM_C_CODE))
        tm->tm_identity = TM_PON_DSL_AE;
#endif
    }
#ifdef EPON
    else if (pmo && pmo->drv == rdpa_llid_drv())
    {
        tm_dir = port_mapping_tm_index_get(rdpa_port_epon, 0);
#if (defined(TM_C_CODE))
        tm->tm_identity = TM_PON_DSL_AE;
#endif
    }
#endif
#endif
#if defined(CONFIG_RNR_DSL_INTF_SUPPORT)
    else if (pmo && pmo->drv == rdpa_xtmchannel_drv())
    {
        tm_dir = port_mapping_tm_index_get(rdpa_port_dsl, 0);
#if (defined(TM_C_CODE))
        tm->tm_identity = TM_PON_DSL_AE;
#endif
    }
#endif
    else if (pmo && pmo->drv == rdpa_system_drv())
    {
        if (tm->service_q.enable)
        {
            tm_dir = rdpa_dir_ds;
#if (defined(TM_C_CODE))
            tm->tm_identity = TM_ETH_SQ;
#endif
        }
        else
        {
            /* overall / epon control */
            tm_dir = rdpa_dir_us;
#if (defined(TM_C_CODE))
            tm->tm_identity = TM_STILL_NOT_DEFINED;
#endif
        }
    }
    else
        BDMF_TRACE_RET(rc, "[%s] unkonwn driver\n", __FUNCTION__);

    tm->dir = tm_dir;

    return BDMF_ERR_OK;
}

int rdpa_egress_tm_dir_identity_set(bdmf_object_handle egress_tm)
{
    return _egress_tm_tm_index_to_dir_map(egress_tm);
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
static int egress_tm_post_init(struct bdmf_object *mo)
{
    tm_drv_priv_t *tm = (tm_drv_priv_t *)bdmf_obj_data(mo);
    int max_scheds = RDPA_TM_MAX_DS_SCHED + RDPA_TM_MAX_US_SCHED;
    int rc = 0;

    rc = _egress_tm_tm_index_to_dir_map(mo);
    if (rc)
        return rc;

    /* If egress tm index is set - make sure it is unique.
     * Otherwise, assign free
     */
    if (tm->index < 0)
    {
        int i;
        /* Find and assign free index */
        for (i = 0; i < max_scheds; i++)
        {
            if (!tm_objects[i])
            {
                tm->index = i;
                break;
            }
        }
    }
    if ((unsigned)tm->index >= max_scheds)
        BDMF_TRACE_RET_OBJ(BDMF_ERR_PARM, mo, "Too many egress tms or index %ld is out of range\n", tm->index);

    if (tm->dir == rdpa_dir_ds && num_normal_ds_tm == RDPA_MAX_DS_TM_QUEUE && !egress_tm_is_service_q(tm))
        BDMF_TRACE_RET_OBJ(BDMF_ERR_PARM, mo, "Too many DS egress tms\n");

    if (tm->dir == rdpa_dir_us && num_normal_us_tm == RDPA_MAX_US_TM_QUEUE && !egress_tm_is_service_q(tm))
        BDMF_TRACE_RET_OBJ(BDMF_ERR_PARM, mo, "Too many US egress tms\n");

#if !defined(XRDP_DUALQ_L4S) && (CHIP_VER < RDP_GEN_100)
    if (tm->subsidiary_type == rdpa_subsidiary_l4s)
        BDMF_TRACE_RET_OBJ(BDMF_ERR_PARM, mo, "L4S isn't supported\n");
#else
    if ((tm->subsidiary_type == rdpa_subsidiary_l4s) && (tm->mode != rdpa_tm_sched_wrr))
        BDMF_TRACE_RET_OBJ(BDMF_ERR_PARM, mo, "L4S must use WRR scheduler\n");
#endif

#ifdef TM_C_CODE
    if ((tm->level == rdpa_tm_level_secondary) && (tm->mode == rdpa_tm_sched_sp_wrr))
        BDMF_TRACE_RET_OBJ(BDMF_ERR_PARM, mo, "Secondary level egress tm must use either pure SP or pure WRR\n");

    if ((tm->level == rdpa_tm_level_secondary) && (tm->rl_rate_mode == rdpa_tm_rl_dual_rate))
        BDMF_TRACE_RET_OBJ(BDMF_ERR_PARM, mo, "Secondary level egress tm must use single rate limit mode\n");

    if ((tm->level != rdpa_tm_level_secondary) && (tm->subsidiary_type != rdpa_subsidiary_generic))
        BDMF_TRACE_RET_OBJ(BDMF_ERR_PARM, mo, "non-Secondary level egress tm must the generic/unspecified subsidiary type\n");
#endif

    /* set object name */
    snprintf(mo->name, sizeof(mo->name), "egress_tm/index=%ld", tm->index);

    if (egress_tm_is_service_q(tm))
    {
        tm->wan_type = rdpa_vport_sq;
        if (tm->level == rdpa_tm_level_egress_tm)
            BDMF_TRACE_RET_OBJ(BDMF_ERR_PARM, mo, "Service queue, only queue level TM is supported\n");
        if (tm->num_queues > p_dpi_cfg->number_of_service_queues)
            BDMF_TRACE_RET_OBJ(BDMF_ERR_RANGE, mo, "Service queue, only %d queues are supported [%d]\n", p_dpi_cfg->number_of_service_queues, tm->num_queues);
    }

    if (tm->level == rdpa_tm_level_egress_tm && tm->mode == rdpa_tm_sched_disabled && !tm->overall_rl)
        BDMF_TRACE_RET_OBJ(BDMF_ERR_PARM, mo, "Egress_tm-level object can't be used with disabled scheduling\n");

    if (tm->overall_rl)
    {
        if (tm->dir == rdpa_dir_ds)
            BDMF_TRACE_RET_OBJ(BDMF_ERR_NOT_SUPPORTED, mo, "Overall RL is only supported in the US\n");
        if (us_overall_rl_obj)
            BDMF_TRACE_RET_OBJ(BDMF_ERR_ALREADY, mo, "US overall RL object already exists (%s)\n", us_overall_rl_obj->name);
        if (tm->mode != rdpa_tm_sched_disabled)
            BDMF_TRACE_RET_OBJ(BDMF_ERR_PARM, mo, "Scheduling mode must be \"disabled\" on overall RL object\n");
    }

    if (tm_objects[tm->index])
        BDMF_TRACE_RET_OBJ(BDMF_ERR_ALREADY, mo, "%s already exists\n", mo->name);

    /* Try to set egress_tm on parent object */
    if (mo->owner->drv == rdpa_port_drv())
    {
        rdpa_port_tm_cfg_t tm_cfg;
        port_drv_priv_t   *port = (port_drv_priv_t *)bdmf_obj_data(mo->owner);

        rc = rdpa_port_tm_cfg_get(mo->owner, &tm_cfg);
        tm_cfg.sched = mo;
        rc = rc ? rc : rdpa_port_tm_cfg_set(mo->owner, &tm_cfg);
        tm->wan_type = port->type;
    }
#ifdef CONFIG_BCM_TCONT
    else if (mo->owner->drv == rdpa_tcont_drv())
    {
        rc = rdpa_tcont_egress_tm_set(mo->owner, mo);
    }
#endif
    if (rc)
        BDMF_TRACE_RET_OBJ(rc, mo, "%s: can't set on parent object %s\n", mo->name, mo->owner->name);

    if (egress_tm_is_service_q(tm))
    {
        /* service queue is always enabled */
        tm->enable_cfg.enable = 1;
        if (egress_tm_is_lan_service_q(mo))
            _rdpa_egress_tm_channel_set(mo, mo, tm->wan_type, RDPA_DS_SERVICE_Q_CHANNEL);
    }

    if (tm->mode == rdpa_tm_sched_disabled)
        tm->num_queues = 1;

    if (tm->level == rdpa_tm_level_egress_tm)
        tm->num_queues = 0;

#ifdef TM_C_CODE
    if ((tm->level == rdpa_tm_level_secondary) && (tm->num_queues > RDPA_NUM_QUEUES_IN_SECONDARY_SCHED))
        tm->num_queues = RDPA_NUM_QUEUES_IN_SECONDARY_SCHED;

    if ((tm->subsidiary_type == rdpa_subsidiary_l4s) && (tm->num_queues != RDPA_NUM_QUEUES_IN_L4S_DUALQ))
        tm->num_queues = RDPA_NUM_QUEUES_IN_L4S_DUALQ;
#endif

#if (CHIP_VER >= RDP_GEN_100)
    rc = egress_tm_post_init_ex(mo);                    /* Instantiate egress_tm to HW GSU tree if applicable */
    if (rc)
       goto out_post_init_ex;
#endif

    /* Propagate to RDD if enabled */
    if (tm->enable_cfg.enable)
    {
        rc = egress_tm_enable_set(mo, 1, 0);
        if (rc)
           goto out_post_init_ex;
    }

    if (rc)
       goto out_post_init_ex;

    tm_objects[tm->index] = mo;

    if (egress_tm_is_service_q(tm))
        goto out_post_init_ex;

    if (tm->overall_rl)
        us_overall_rl_obj = mo;

    if (!egress_tm_is_service_q(tm))
    {
        if (tm->dir == rdpa_dir_ds)
            num_normal_ds_tm++;
        else
            num_normal_us_tm++;
    }

out_post_init_ex:

#ifdef DCL_SUPPORT
    tm_dcl_update_occur(tm->tm_identity);
#endif

    return rc;
}

static void egress_tm_channel_cleanup(struct bdmf_object *mo)
{
    int num_channels;
    tm_drv_priv_t *tm = (tm_drv_priv_t *)bdmf_obj_data(mo);
    tm_channel_t *channels = get_channel(tm, &num_channels);
    int i;

    for (i = 0; i < num_channels; i++)
    {
        tm_channel_t *ch = &channels[i];
        if (ch->egress_tm == mo)
        {
            BDMF_TRACE_DBG_OBJ(mo, "egress_tm_channel_cleanup channel_id %d info, E:%d, O:0x%px, E:0x%px)\n",
                ch->channel_id, ch->enable, ch->owner, ch->egress_tm);
            ch->enable = 0;
            ch->egress_tm = NULL;
        }
    }
}

static void egress_tm_destroy(struct bdmf_object *mo)
{
    tm_drv_priv_t *tm = (tm_drv_priv_t *)bdmf_obj_data(mo);
    int max_subs = RDPA_TM_MAX_DS_SCHED + RDPA_TM_MAX_US_SCHED;

    if ((unsigned)tm->index >= max_subs || tm_objects[tm->index] != mo)
        return;

    if (!egress_tm_is_service_q(tm))
    {
        if (tm->dir == rdpa_dir_ds)
            num_normal_ds_tm--;
        else
            num_normal_us_tm--;
    }

    if (tm->enable_cfg.enable)
        egress_tm_enable_set(mo, 0, 0);

#if (CHIP_VER >= RDP_GEN_100)
    /* Remove egress_tm from HW GSU tree if applicable */
    egress_tm_object_cfg_hw_clear(mo, BCMOS_TRUE);
#endif

    /* Unlink rate limiter from Egress TM, if any.
     * This covers the case of an egress tm that wasn't linked to a channel (directly or indirectly).
     * In that case it never got any resources allocated and wasn't freed when the resources were freed.
     */
    if (tm->rl_cfg)
        _rdpa_rate_limit_remove_all_links(tm->rl_cfg);

    /* Unlink queue-level rate limiters so that rate_limit->egress_tm_obj is cleared
     * before this object is freed.  Without this, rate_limit_pre_destroy() would
     * dereference a dangling pointer and panic (SWBCACPE-78306).
     */
    {
        int n;
        for (n = 0; n < RDPA_MAX_EGRESS_QUEUES; n++)
        {
            if (tm->queue_cfg[n].rl_cfg)
                _rdpa_rate_limit_remove_all_links(tm->queue_cfg[n].rl_cfg);
        }
    }

    /* When BDMF destroys children before the parent, this sub-TM's qtm_ctl has
     * already been removed from the channel list by the time the parent TM's
     * egress_tm_rdd_resources_free runs.  Clear the parent's sub_tms[] pointer
     * now so that is_be_queue() returns 0 and _rdpa_rdd_tx_queue_calc_total_weight
     * does not attempt to look up a stale qtm_ctl, preventing a NULL dereference
     * (SWBCACPE-75367).
     */
    if (tm->upper_level_tm)
    {
        tm_drv_priv_t *parent = (tm_drv_priv_t *)bdmf_obj_data(tm->upper_level_tm);
        int ns;

        for (ns = 0; ns < RDPA_TM_MAX_SCHED_ELEMENTS; ns++)
        {
            if (parent->sub_tms[ns] == mo)
            {
                parent->sub_tms[ns] = NULL;
                break;
            }
        }
    }

    egress_tm_rdd_resources_free(mo);
    egress_tm_channel_cleanup(mo);

    tm_objects[tm->index] = NULL;
    if (mo == us_overall_rl_obj)
        us_overall_rl_obj = NULL;
#ifdef DCL_SUPPORT
    tm_dcl_update_occur(tm->tm_identity);
#endif
}

#if (CHIP_VER < RDP_GEN_100)
/** Called when other object is linked with THIS object.
 * Only overall rate limiter supports "link" operation
 */
static int egress_tm_link(struct bdmf_object *this, struct bdmf_object *other,
    const char *link_attrs)
{
    int num_channels;
    tm_drv_priv_t *tm = (tm_drv_priv_t *)bdmf_obj_data(this);
    tm_channel_t *channels = get_channel(tm, &num_channels);
    tm_drv_priv_t *channel_tm;
    int i;
    int rc = 0;

    if (!tm->overall_rl)
        BDMF_TRACE_RET_OBJ(BDMF_ERR_PARM, this, "Can only be linked with overall_rl object: %s\n", other->name);

    /* Set ORL for all channels owned by ""other" */
    for (i = 0; i < num_channels && !rc; i++)
    {
        tm_channel_t *channel = &channels[i];
        if (channel->owner == other)
        {
            channel_tm = (tm_drv_priv_t *)bdmf_obj_data(channel->egress_tm);
            rc = egress_tm_orl_set_on_channel(channel->egress_tm, channel, this, channel_tm->orl_prty);
        }
    }

    return rc;
}

/** Called when object's downlink is disconnected */
static void egress_tm_unlink(struct bdmf_object *this, struct bdmf_object *other)
{
    int num_channels;
    tm_drv_priv_t *tm = (tm_drv_priv_t *)bdmf_obj_data(this);
    tm_channel_t *channels = get_channel(tm, &num_channels);
    int i;

#ifdef EPON
    if (other->drv == rdpa_llid_drv() && is_rdpa_epon_ctc_or_cuc_mode())
        orl_tm_linked_to_llid = 0;
#endif

    /* Clear ORL for all channels owned by ""other" */
    for (i = 0; i < num_channels; i++)
    {
        tm_channel_t *channel = &channels[i];
        if (channel->owner == other)
            egress_tm_orl_set_on_channel(channel->egress_tm, channel, NULL, 0);
    }
}
#endif /* (CHIP_VER < RDP_GEN_100) */


/** "rl" object "write" callback */
static int egress_tm_attr_rl_object_write(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, const void *val, uint32_t size)
{
    return egress_tm_attr_rl_object_write_ex(mo, ad, index, val, size);
}

static int egress_tm_rl_obj_val_to_s(struct bdmf_object *mo, struct bdmf_attr *ad, const void *val, char *sbuf, uint32_t size)
{
   return egress_tm_rl_obj_val_to_s_ex(mo, ad, val, sbuf, size);
}

int egress_tm_attr_rl_rate_mode_read(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, void *val,
    uint32_t size)
{
    tm_drv_priv_t *tm = (tm_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_tm_rl_rate_mode *rl_rate_mode = (rdpa_tm_rl_rate_mode *)val;

    *rl_rate_mode = tm->rl_rate_mode;
    return 0;
}

static int egress_tm_attr_rl_rate_mode_write(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    const void *val, uint32_t size)
{
    tm_drv_priv_t *tm = (tm_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_tm_rl_rate_mode *rl_rate_mode = (rdpa_tm_rl_rate_mode *)val;

    tm->rl_rate_mode = *rl_rate_mode;

    return 0;
}

static int egress_tm_attr_num_queues_read(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, void *val,
    uint32_t size)
{
    tm_drv_priv_t *tm = (tm_drv_priv_t *)bdmf_obj_data(mo);
    uint8_t *p_num_queues = (uint8_t *)val;

    *p_num_queues = tm->num_queues;
    return 0;
}

static int egress_tm_attr_num_queues_write(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    const void *val, uint32_t size)
{
    tm_drv_priv_t *tm = (tm_drv_priv_t *)bdmf_obj_data(mo);
    uint8_t num_queues = *(uint8_t *)val;

    if (!egress_tm_allows_queues(tm))
        return BDMF_ERR_INVALID_OP;

#ifdef TM_C_CODE
    if ((tm->level == rdpa_tm_level_secondary) && (num_queues > RDPA_NUM_QUEUES_IN_SECONDARY_SCHED))
        BDMF_TRACE_RET_OBJ(BDMF_ERR_INVALID_OP, mo, "Secondary egress_tm can have up to %d queues\n", RDPA_NUM_QUEUES_IN_SECONDARY_SCHED);
#endif

    if (egress_tm_is_service_q(tm))
    {
        if (num_queues > p_dpi_cfg->number_of_service_queues)
            return BDMF_ERR_RANGE;
    }

    tm->num_queues = num_queues;

    return 0;
}

static int egress_tm_attr_num_sp_elements_read(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, void *val,
    uint32_t size)
{
    tm_drv_priv_t *tm = (tm_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_tm_num_sp_elem *p_num_sp_elements = (rdpa_tm_num_sp_elem *)val;

    if (tm->mode != rdpa_tm_sched_sp_wrr)
        return BDMF_ERR_NOT_SUPPORTED;

    *p_num_sp_elements = tm->num_sp_elements;
    return 0;
}

static int egress_tm_attr_num_sp_elements_write(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    const void *val, uint32_t size)
{
    tm_drv_priv_t *tm = (tm_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_tm_num_sp_elem num_sp_elements = *(rdpa_tm_num_sp_elem *)val;
    int rc = 0;
    int i;

    if (tm->mode != rdpa_tm_sched_sp_wrr)
        return BDMF_ERR_NOT_SUPPORTED;
    if (tm->level == rdpa_tm_level_queue && num_sp_elements > tm->num_queues)
        return BDMF_ERR_RANGE;
    /* Must be a power of 2 > 0 */
    if (num_sp_elements & (num_sp_elements - 1))
        return BDMF_ERR_PARM;

    /* If TM object is already active, try to change num_sp_elements on the fly */
    if (mo->state == bdmf_state_active)
    {
        /* All WRR elements must have weight */
        if (tm->level == rdpa_tm_level_egress_tm)
        {
            for (i = num_sp_elements; i < tm->num_queues; i++)
            {
                if (tm->sub_tms[i])
                {
                    tm_drv_priv_t *stm = (tm_drv_priv_t *)bdmf_obj_data(tm->sub_tms[i]);
                    if (!(stm->weight >= RDPA_MIN_WEIGHT && stm->weight <= RDPA_MAX_WEIGHT))
                    {
                        BDMF_TRACE_RET_OBJ(BDMF_ERR_PARM, mo, "WRR weight is not set for %s\n",
                            tm->sub_tms[i]->name);
                    }
                }
            }
        }

        rc = egress_tm_num_sp_elements_config(mo, num_sp_elements);
    }

    if (!rc)
        tm->num_sp_elements = num_sp_elements;

    return rc;
}

/* "queue_cfg" attribute "read" callback */
static int egress_tm_attr_queue_cfg_read(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, void *val, uint32_t size)
{
    tm_drv_priv_t *tm = (tm_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_tm_queue_cfg_t *cfg = (rdpa_tm_queue_cfg_t *)val;

    if (!egress_tm_allows_queues(tm))
        return BDMF_ERR_NOT_SUPPORTED;
    if (index >= tm->num_queues)
        return BDMF_ERR_RANGE;
    if (tm->mode == rdpa_tm_sched_disabled && index)
        return BDMF_ERR_RANGE;
    if (!tm->queue_cfg[index].drop_threshold && !tm->queue_id_assigned[index])
        return BDMF_ERR_NOENT;
    *cfg = tm->queue_cfg[index];

    return 0;
}

/* get queue index from queue id */
static int get_queue_index(tm_drv_priv_t *tm, int queue_id)
{
    int i;

    if (queue_id == BDMF_INDEX_UNASSIGNED)
        return BDMF_INDEX_UNASSIGNED;

    for (i = 0; i < tm->num_queues; i++)
        if (tm->queue_cfg[i].queue_id == queue_id)
            return i;

    return BDMF_INDEX_UNASSIGNED;
}

static int egress_tm_location_read(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, void *val, uint32_t size)
{
    tm_drv_priv_t *tm = (tm_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_tm_queue_location_t *loc = (rdpa_tm_queue_location_t *)val;
    int ret = BDMF_ERR_NOENT;
    struct bdmf_object *sub;
    int i;

    for (i = 0; i < RDPA_TM_MAX_SCHED_ELEMENTS; ++i)
    {
        sub = tm->sub_tms[i];
        if (sub)
        {
            ret = egress_tm_location_read(sub, ad, index, val, size);
            if (!ret)
                break;
        }
    }

    if (ret == BDMF_ERR_NOENT && egress_tm_allows_queues(tm))
    {
        loc->queue_idx = get_queue_index(tm, index);

        if (loc->queue_idx != BDMF_INDEX_UNASSIGNED)
        {
            loc->queue_tm = mo;
            ret = BDMF_ERR_OK;
        }
    }

    return ret;
}

static int egress_tm_queue_cfg_val_to_s(struct bdmf_object *mo, struct bdmf_attr *ad, const void *val, char *sbuf, uint32_t size)
{
    rdpa_tm_queue_cfg_t *cfg = (rdpa_tm_queue_cfg_t *)val;
    tm_drv_priv_t *tm = (tm_drv_priv_t *)bdmf_obj_data(mo);
    queue_info_t queue_id_info = {0};
    int queue_index;
    int rc;
    rdpa_tm_rl_cfg_t *cfg_rl_p;
    rdpa_tm_rl_cfg_t cfg_rl = {};


    queue_index = get_queue_index(tm, cfg->queue_id);

    if (queue_index == BDMF_INDEX_UNASSIGNED)
        return BDMF_ERR_NOENT;

    rc = snprintf(sbuf, size, "{queue_id=%d,drop_threshold=%d,weight=%d,drop_alg=%s",
                  cfg->queue_id,
                  cfg->drop_threshold,
                  cfg->weight,
                  bdmf_attr_get_enum_text_hlp(&tm_drop_policy_enum_table, cfg->drop_alg));
    if ((int)size - rc < 0)
        return BDMF_ERR_INTERNAL;
    size -= rc;
    sbuf += rc;
    if (cfg->drop_alg == rdpa_tm_drop_alg_red || cfg->drop_alg == rdpa_tm_drop_alg_wred)
    {
        rc = snprintf(sbuf, size, ",high_class={min_thresh=%d,max_thresh=%d,max_drop_prob=%d},low_class={min_thresh=%d,max_thresh=%d,max_drop_prob=%d}",
                      cfg->high_class.min_threshold,
                      cfg->high_class.max_threshold,
                      cfg->high_class.max_drop_probability,
                      cfg->low_class.min_threshold,
                      cfg->low_class.max_threshold,
                      cfg->low_class.max_drop_probability);
        if ((int)size - rc < 0)
            return BDMF_ERR_INTERNAL;
        size -= rc;
        sbuf += rc;
    }

    if (cfg->drop_alg == rdpa_tm_drop_alg_flow_ctrl)
    {
        rc = snprintf(sbuf, size, ",pause_thresh=%d,hysteresis_thresh=%d",
                      cfg->high_class.min_threshold,
                      cfg->low_class.min_threshold);

        if ((int)size - rc < 0)
            return BDMF_ERR_INTERNAL;
        size -= rc;
        sbuf += rc;
    }

    cfg_rl_p =  egress_tm_rate_limit_get_by_pointer(cfg->rl_cfg, &cfg_rl);

    if (cfg->reserved_packet_buffers)
    {
        rc = snprintf(sbuf, size, ",reserved_packet_buffers=%d",
                    cfg->reserved_packet_buffers);
        if ((int)size - rc < 0)
            return BDMF_ERR_INTERNAL;
        size -= rc;
        sbuf += rc;
    }

    if (cfg_rl_p)
    {
        rc = snprintf(sbuf, size, ",%s{af=%llu,be=%llu,burst_size=%llu}",
            bdmf_object_name(cfg->rl_cfg),
            (long long int)cfg_rl.af_rate,
            (long long int)cfg_rl.be_rate,
            (long long int)cfg_rl.burst_size);
        if ((int)size - rc < 0)
            return BDMF_ERR_INTERNAL;
        size -= rc;
        sbuf += rc;
    }

    if (cfg->best_effort)
    {
        rc = snprintf(sbuf, size, ",best_effort=true");
        if ((int)size - rc < 0)
            return BDMF_ERR_INTERNAL;
        size -= rc;
        sbuf += rc;
    }

    rc = snprintf(sbuf, size, ",active=%s}",
            tm->queue_configured[queue_index] ? "yes" : "no");
    if ((int)size - rc < 0)
        return BDMF_ERR_INTERNAL;
    size -= rc;
    sbuf += rc;

    if (bdmf_trace_level(mo->drv) >= bdmf_trace_level_debug)
    {
        int16_t hashed_channel_id;
        tm_channel_t *ch = egress_tm_channel_get_first(mo);

        if (ch == NULL)
        {
        	rc = snprintf(sbuf, 64, "===>debug info: cant find channel");
            return 0;
        }
        hashed_channel_id = ch->channel_id;

        if (egress_tm_queue_id_info_get(tm->dir, hashed_channel_id, cfg->queue_id, &queue_id_info) == 0)
        {
            rc = snprintf(sbuf, size, "===>debug info: channel=%d queue=%d, rate_controller=%d",
                          queue_id_info.channel, queue_id_info.queue, queue_id_info.rc_id);
        }
        else
        {
            rc = snprintf(sbuf, size, "===>debug get queue_id_info FAILED. params: DIR %d, channel_id %d, queue_id %d\n",
                    tm->dir, ch->channel_id, cfg->queue_id);
        }

        if ((int)size - rc < 0)
            return BDMF_ERR_INTERNAL;
    }
    return 0;
}

int egress_tm_queue_rate_limit_objects_change(struct bdmf_object *mo, int index)
{
    tm_drv_priv_t *tm = (tm_drv_priv_t *)bdmf_obj_data(mo);
    return egress_tm_queue_cfg(mo, index, &tm->queue_cfg[index], tm->enable_cfg.enable);
}

int egress_tm_rl_object_update(struct bdmf_object *mo, bdmf_object_handle new_rl_obj, bdmf_object_handle old_rl_obj,
    bdmf_index index)
{
    int rc = 0;

    if (new_rl_obj)
    {
        /* Replacing rl object with a new one */
        if (old_rl_obj && new_rl_obj != old_rl_obj)
        {
            /* Delete old rl object link before setting the new rl object */
            if (index == -1)
                rc = _rdpa_rate_limit_remove_link(old_rl_obj, RL_LINK_OBJECT);
            else
                rc = _rdpa_rate_limit_remove_link(old_rl_obj, index);

            if (rc < 0)
                return rc;
        }
        /* Add new rl object link */
        rc = _rdpa_rate_limit_add_link(new_rl_obj, mo, index);
        if (rc < 0)
            return rc;
    }
    else
    {
        /* Delete old rl object */
        if (old_rl_obj)
        {
            if (index == -1)
                rc = _rdpa_rate_limit_remove_link(old_rl_obj, RL_LINK_OBJECT);
            else
                rc = _rdpa_rate_limit_remove_link(old_rl_obj, index);
            if (rc < 0)
                return rc;
        }
    }
    return rc;
}

/* "queue_cfg" attribute "write" callback */
static int egress_tm_attr_queue_cfg_write(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, const void *val, uint32_t size)
{
    tm_drv_priv_t *tm = (tm_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_tm_queue_cfg_t cfg = *(rdpa_tm_queue_cfg_t *)val;
    bdmf_error_t rc = 0;

    if (!egress_tm_allows_queues(tm))
        return BDMF_ERR_NOT_SUPPORTED;
    if (tm->mode == rdpa_tm_sched_disabled && index)
        return BDMF_ERR_RANGE;
    if (index >= tm->num_queues)
        return BDMF_ERR_RANGE;

    if (tm->queue_cfg[index].queue_id != BDMF_INDEX_UNASSIGNED &&
        tm->queue_cfg[index].queue_id != cfg.queue_id)
    {
        BDMF_TRACE_RET_OBJ(BDMF_ERR_PARM, mo, "assigned queue_id can not be changed\n");
    }
    if (tm->queue_cfg[index].queue_id != BDMF_INDEX_UNASSIGNED)
    {
        /* best efort configuration cannot be changed, use the existing best effort configuration */
        if (cfg.best_effort != tm->queue_cfg[index].best_effort)
            BDMF_TRACE_INFO("best_effort queue configuration setting cannot be changed, keeping the current configured value\n");
        cfg.best_effort = tm->queue_cfg[index].best_effort;
    }

#ifdef TM_C_CODE
    /* ensure that the index isn't in use by a secondary egress tm */
    if (index < RDPA_TM_MAX_SCHED_ELEMENTS && tm->sub_tms[index])
        BDMF_TRACE_RET_OBJ(BDMF_ERR_PARM, mo, "queue index is already in used by a secondary egress tm\n");
#endif

    rc = egress_tm_rl_object_update(mo, cfg.rl_cfg, tm->queue_cfg[index].rl_cfg, index);
    if (rc < 0)
        return rc;

    if (mo->state != bdmf_state_init)
    {
        /* In this level it's good enough to work in single queue resolution */
        rc = egress_tm_queue_cfg(mo, index, &cfg, tm->enable_cfg.enable);   /* index is the queue input index for the connection to the scheduler */
        if (rc < 0)
        {
#if (CHIP_VER >= RDP_GEN_100)
            /* Roll back the rate-limit link change: egress_tm_rl_object_update already
             * modified rate_limit->linked_client[], but tm->queue_cfg[index].rl_cfg has
             * not been updated yet. Without rollback the two sides become inconsistent,
             * leaving a dangling rl_cfg pointer that crashes on the next access.
             */
            egress_tm_rl_object_update(mo, tm->queue_cfg[index].rl_cfg, cfg.rl_cfg, index);
#endif
            return rc;
        }
    }

    tm->queue_cfg[index] = cfg;
#if (CHIP_VER >= RDP_GEN_100)
    tm->queue_id_assigned[index] = 1;
#endif

#ifdef DCL_SUPPORT
    tm_dcl_update_occur(tm->tm_identity);
#endif
    return 0;
}

#if (CHIP_VER >= RDP_GEN_100)
/* Detach a rate_limit object from this egress_tm, resetting the associated rl_cfg to NULL
 * and pushing the updated (no rate-limit) configuration to the hardware scheduler.
 * Called from rate_limit_pre_destroy before the rate_limit object is freed so that
 * clients are left in a clean state with no dangling rl_cfg pointer.
 * client_index: queue index, or RL_LINK_OBJECT (-2) for object-level rate limiting.
 */
int egress_tm_detach_rate_limit(struct bdmf_object *mo, bdmf_object_handle rl_obj, int client_index)
{
    tm_drv_priv_t *tm = (tm_drv_priv_t *)bdmf_obj_data(mo);
    int rc;

    /* Remove tracking on the rate_limit side (clears linked_client[] entry) */
    rc = egress_tm_rl_object_update(mo, NULL, rl_obj, client_index);
    if (rc < 0)
        BDMF_TRACE_ERR_OBJ(mo, "rate_limit detach: rl_object_update failed for client %d, rc=%d\n",
            client_index, rc);

    if (client_index == RL_LINK_OBJECT)
    {
        tm->rl_cfg = NULL;
        /* Re-apply object-level scheduler config with no rate limiter */
        rc = egress_tm_attr_rl_object_on_change(mo);
        if (rc < 0)
            BDMF_TRACE_ERR_OBJ(mo, "rate_limit detach: rl_on_change failed, rc=%d\n", rc);
    }
    else
    {
        tm->queue_cfg[client_index].rl_cfg = NULL;
        /* Re-apply queue config with no rate limiter */
        rc = egress_tm_queue_rate_limit_objects_change(mo, client_index);
        if (rc < 0)
            BDMF_TRACE_ERR_OBJ(mo, "rate_limit detach: queue_rl_change failed for queue %d, rc=%d\n",
                client_index, rc);
    }

    return rc;
}
#endif

int egress_tm_attr_rl_object_on_change(struct bdmf_object *mo)
{
    tm_drv_priv_t *tm = (tm_drv_priv_t *)bdmf_obj_data(mo);
    int rc = 0;

    if (mo->state != bdmf_state_init && tm->enable_cfg.enable)
    {
        rdpa_tm_rl_cfg_t cfg = {};
        rdpa_tm_rl_cfg_t *cfg_rl_p;
        cfg_rl_p =  egress_tm_rate_limit_get_by_pointer(tm->rl_cfg, &cfg);

        if ((mo->state != bdmf_state_init && tm->enable_cfg.enable))
        {
            rc = egress_tm_rl_config(mo, cfg_rl_p, tm->weight, tm->enable_cfg.enable);
            if (rc < 0)
                return rc;
        }
        BDMF_TRACE_DBG("rl configure object=%s\n", bdmf_object_name(tm->rl_cfg));
    }
    return rc;
}

/* "queue_occupancy" attribute "read" callback */
static int egress_tm_attr_queue_occupancy_read(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, void *val, uint32_t size)
{
    return egress_tm_queue_occupancy_read_ex(mo, ad, index, val, size);
}

bdmf_error_t egress_tm_is_empty_on_channel(bdmf_object_handle tm_obj, bdmf_boolean *is_empty)
{
    return egress_tm_is_empty_on_channel_ex(tm_obj, is_empty);
}

/* "sub_tm" attribute "read" callback */
static int egress_tm_attr_sub_tm_read(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, void *val,
    uint32_t size)
{
    tm_drv_priv_t *tm = (tm_drv_priv_t *)bdmf_obj_data(mo);

#ifndef TM_C_CODE
    if (tm->level == rdpa_tm_level_queue)
    {
        bdmf_object_handle sub_tm = tm->sub_tms[index];
        tm_drv_priv_t *ss = sub_tm ? (tm_drv_priv_t *)bdmf_obj_data(sub_tm) : NULL;

        /* subsidiary service queues are allowed under queue-level tms */
        if (ss && egress_tm_is_service_q(ss))
        {
            *(bdmf_object_handle *)val = sub_tm;
            return 0;
        }

        return BDMF_ERR_NOT_SUPPORTED;
    }
#endif

    if (!tm->sub_tms[index])
        return BDMF_ERR_NOENT;

    *(bdmf_object_handle *)val = tm->sub_tms[index];

    return 0;
}

/* "sub_tm" attribute "find" callback
 * return subsidiary index and its owner */
static int egress_tm_attr_sub_tm_find(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index *index, void *val,
    uint32_t size)
{
    tm_drv_priv_t *owner_tm = NULL;
    bdmf_object_handle sub_tm = *(bdmf_object_handle *)val;
    bdmf_object_handle owner = sub_tm->owner;
    bdmf_index i;

    if (owner->drv != rdpa_egress_tm_drv())
        return BDMF_ERR_NOENT;

    owner_tm = (tm_drv_priv_t *)bdmf_obj_data(owner);

    for (i = 0; i < RDPA_TM_MAX_SCHED_ELEMENTS; i++)
    {
        if (owner_tm->sub_tms[i] == sub_tm)
        {
            *index = i;
            *(bdmf_object_handle *)val = owner;
            return BDMF_ERR_OK;
        }
    }

    BDMF_TRACE_ERR("subsidiary tm not held by owner");
    return BDMF_ERR_INTERNAL;
}

/* "sub_tm" attribute "write" callback */
static int egress_tm_attr_sub_tm_write(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, const void *val,
    uint32_t size)
{
    tm_drv_priv_t *tm = (tm_drv_priv_t *)bdmf_obj_data(mo);
    bdmf_object_handle sub_tm = *(bdmf_object_handle *)val;
    tm_drv_priv_t *ss = sub_tm ? (tm_drv_priv_t *)bdmf_obj_data(sub_tm) : NULL;
    bdmf_object_handle old_sub_tm;
    tm_drv_priv_t *old_ss = NULL;
    bdmf_object_handle old_parent = NULL;
    int enable = tm->enable_cfg.enable;
    bdmf_error_t rc = 0;

#ifdef TM_C_CODE
    if (tm->level == rdpa_tm_level_secondary)
        BDMF_TRACE_RET_OBJ(BDMF_ERR_NOT_SUPPORTED, mo, "Secondary level egress tm doesn't support subsidiaries\n");
#else
    if (tm->level != rdpa_tm_level_egress_tm && ss && !egress_tm_is_service_q(ss))
        BDMF_TRACE_RET_OBJ(BDMF_ERR_NOT_SUPPORTED, mo, "Queue-level egress_tm\n");
#endif

    if (tm->overall_rl && !egress_tm_is_service_q(tm))
        BDMF_TRACE_RET_OBJ(BDMF_ERR_NOT_SUPPORTED, mo, "Overall RL egress_tm\n");

    if (mo == sub_tm)
        BDMF_TRACE_RET_OBJ(BDMF_ERR_PARM, mo, "an egress tm cannot be its own subsidiary\n");

    if (tm->sub_tms[index] == sub_tm)
        return 0; /* Nothing to do */
#if (CHIP_VER >= RDP_GEN_100)
    else if (tm->sub_tms[index] && sub_tm)
        BDMF_TRACE_RET_OBJ(BDMF_ERR_NOT_SUPPORTED, mo, "Secondary level egress replacement not supported (use destroy & new commands)\n");
#endif

#ifdef TM_C_CODE
    /* A subsidiary egress_tm is instead of a queue, make sure the index isn't in use by a queue*/
    if (index < tm->num_queues && tm->queue_cfg[index].queue_id != BDMF_INDEX_UNASSIGNED)
        BDMF_TRACE_RET_OBJ(BDMF_ERR_PARM, mo, "subsidiary index is already in used as a queue index\n");
#endif

    /* Basic validation */
    if (sub_tm && ss)
    {
        if (sub_tm->drv != rdpa_egress_tm_drv())
            BDMF_TRACE_RET_OBJ(BDMF_ERR_PARM, mo, "Wrong object type of %s\n", sub_tm->name);

        if (ss->upper_level_tm)
        {
            BDMF_TRACE_RET_OBJ(BDMF_ERR_PARM, mo, "%s is subsidiary to %s\n", sub_tm->name,
                ss->upper_level_tm->name);
        }

#ifdef TM_C_CODE
        /* subsidirary egress_tm inherits parent's attributes */
        ss->dir = tm->dir;
        ss->tm_identity = tm->tm_identity;
#else
        if (ss->dir != tm->dir)
            BDMF_TRACE_RET_OBJ(BDMF_ERR_NOT_SUPPORTED, sub_tm, "Subsidiary egress tm direction mismatch\n");

        if (egress_tm_is_service_q(tm) && !egress_tm_is_service_q(ss))
            BDMF_TRACE_RET_OBJ(BDMF_ERR_PARM, mo, "Subsidiary of service queue must also be service queue\n");

#endif
    }

    /* Release resources associated with old subsidiary scheduler */
    old_sub_tm = tm->sub_tms[index];
    if (old_sub_tm)
    {
        bdmf_object_handle system_obj = NULL;

        old_ss = (tm_drv_priv_t *)bdmf_obj_data(old_sub_tm);

        if (mo->state != bdmf_state_init)
        {
            if (tm->enable_cfg.enable)
                egress_tm_enable_set(old_sub_tm, 0, 0);

#if (CHIP_VER >= RDP_GEN_100)
                /* Remove egress_tm from HW GSU tree if applicable */
            egress_tm_object_cfg_hw_clear(old_sub_tm, BCMOS_FALSE);
#endif
            egress_tm_rdd_resources_free(old_sub_tm);
        }

        old_ss->upper_level_tm = NULL;

        /* Re-parent to system */
        rdpa_system_get(&system_obj);
        bdmf_object_parent_set(old_sub_tm, system_obj);
        bdmf_put(system_obj);
    }

    /* Set new subsidiary */
    tm->sub_tms[index] = sub_tm;
    if (sub_tm && ss)
    {
#ifdef DCL_SUPPORT
        tm_dcl_update_occur(tm->tm_identity);
#endif

        old_parent = sub_tm->owner;
        ss->wan_type = tm->wan_type;

        /* Make sure that total number of scheduling levels is not exceeded */
        rc = egress_tm_check_levels(mo);
        if (rc)
            goto done;

        /* If root TM is channel group (LLID), each subsidiary is considered top in its hierarchy */
        ss->upper_level_tm = mo;
        bdmf_object_parent_set(sub_tm, mo);

        /* (Re)allocate RDD resources and enable if necessary */
        if (egress_tm_channel_get_first(mo) || egress_tm_is_service_q(tm))
        {
            bdmf_object_handle alloc_tm = sub_tm; /* tm to allocate resources on */

            rc = egress_tm_validate_hierarchy(egress_tm_get_top_object(mo));
            rc = rc ? rc : egress_tm_rdd_resources_alloc(alloc_tm, index);

            rc = rc ? rc : egress_tm_enable_set(alloc_tm, enable, 0);

#if (CHIP_VER >= RDP_GEN_100)
            rc = rc ? rc : egress_tm_object_cfg_hw_write(sub_tm);
#endif
        }

        /* If subsidiary has a rate limit object, reconfigure it */
        if (!rc && ss->rl_cfg)
        {
            rc = egress_tm_attr_rl_object_on_change(sub_tm);
            if (rc)
                BDMF_TRACE_ERR_OBJ(sub_tm, "Failed to reconfigure rate limit on subsidiary, rc=%d\n", rc);
#ifdef DCL_SUPPORT
                tm_dcl_update_occur(tm->tm_identity);
#endif
        }
    }

    /* If the primary scheduler was a WRR scheduler the weight ratios may have changed.
     * It is important to update them *after* the subsidiary was actually created/removed.
     */
    if (!rc)
        rdpa_update_wrr(mo);

done:
    if (rc < 0 && sub_tm)
    {
        egress_tm_rdd_resources_free(sub_tm);
        ss->upper_level_tm = NULL;
        tm->sub_tms[index] = NULL;
        bdmf_object_parent_set(sub_tm, old_parent);
        /* Try to restore old subsidiary if any */
        if (old_sub_tm)
            egress_tm_attr_sub_tm_write(mo, ad, index, &old_sub_tm, size);
        BDMF_TRACE_RET_OBJ(rc, sub_tm, "failed to configure egress tm\n");
    }
    return 0;
}

/** "weight" attribute's "write" callback */
static int egress_tm_attr_weight_write(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, const void *val,
    uint32_t size)
{
    tm_drv_priv_t *tm = (tm_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_tm_rl_cfg_t rl_cfg = {};
    rdpa_tm_rl_cfg_t *cfg_rl_p;
    uint32_t weight = *(uint32_t *)val;

    if (tm->overall_rl)
        return BDMF_ERR_NOT_SUPPORTED;

    if (mo->state != bdmf_state_init && tm->enable_cfg.enable)
    {
        tm_drv_priv_t *upper_tm = tm->upper_level_tm ? (tm_drv_priv_t *)bdmf_obj_data(tm->upper_level_tm) : NULL;
        int is_wrr = upper_tm && egress_tm_is_wrr_elem(upper_tm, index);
        int rc;

        if (is_wrr)
        {
            /* weight is only relevant if upper is WRR.
             * Only validate if relevant, perhaps it is re-configuration in progress */
            if (weight < RDPA_MIN_WEIGHT || weight > RDPA_MAX_WEIGHT)
            {
                BDMF_TRACE_RET_OBJ(BDMF_ERR_RANGE, mo, "WRR weight %u is out of range %d..%d\n",
                    (unsigned)weight, (unsigned)RDPA_MIN_WEIGHT, (unsigned)RDPA_MAX_WEIGHT);
            }
            cfg_rl_p =  egress_tm_rate_limit_get_by_pointer(tm->rl_cfg, &rl_cfg);
            rc = egress_tm_rl_config(mo, cfg_rl_p, weight, tm->enable_cfg.enable);
            if (rc < 0)
                BDMF_TRACE_RET_OBJ(rc, mo, "Can't configure weight %d in RDD\n", weight);
        }
    }

    tm->weight = weight;

    /* If the primary scheduler is a WRR scheduler the weight ratios may have changed. */
    if (tm->upper_level_tm)
    {
        rdpa_update_wrr(tm->upper_level_tm);
    }

    return 0;
}


/* Scheduler level enum values */
bdmf_attr_enum_table_t egress_tm_level_enum_table = {
    .type_name = "rdpa_tm_level_type", .help = "Egress tm level",
    .values = {
        {"queue", rdpa_tm_level_queue},
        {"egress_tm", rdpa_tm_level_egress_tm},
#ifdef TM_C_CODE
        {"secondary", rdpa_tm_level_secondary},
#endif
        {NULL, 0}
    }
};

/* Scheduling type enum values */
bdmf_attr_enum_table_t tm_sched_mode_enum_table = {
    .type_name = "rdpa_tm_sched_mode", .help = "Scheduling mode",
    .values = {
        {"disable",     rdpa_tm_sched_disabled},
        {"sp",          rdpa_tm_sched_sp},
        {"wrr",         rdpa_tm_sched_wrr},
        {"sp_wrr",      rdpa_tm_sched_sp_wrr},
        {NULL, 0}
    }
};

/* Drop policy enum values */
bdmf_attr_enum_table_t tm_drop_policy_enum_table = {
    .type_name = "rdpa_tm_drop_alg", .help = "Drop policy algorithm type",
    .values = {
        {"dt", rdpa_tm_drop_alg_dt},
        {"red", rdpa_tm_drop_alg_red},
        {"wred", rdpa_tm_drop_alg_wred},
        {"flow_ctrl", rdpa_tm_drop_alg_flow_ctrl},
        {"codel", rdpa_tm_drop_alg_codel},
        {"pi2", rdpa_tm_drop_alg_pi2},
        {"dualq_laqm", rdpa_tm_drop_alg_dualq_laqm},
        {NULL, 0}
    }
};

/* Overall rate limiter priority enum values */
bdmf_attr_enum_table_t orl_prty_enum_table = {
    .type_name = "rdpa_tm_orl_prty", .help = "Priority for overall rate limiter",
    .values = {
        {"low", rdpa_tm_orl_prty_low},
        {"high", rdpa_tm_orl_prty_high},
        {NULL, 0}
    }
};

/* Rate limiter mode enum values */
bdmf_attr_enum_table_t tm_rl_mode_enum_table = {
    .type_name = "rdpa_tm_rl_rate_mode", .help = "Rate limiter mode",
    .values = {
        {"single_rate", rdpa_tm_rl_single_rate},
        {"dual_rate", rdpa_tm_rl_dual_rate},
        {NULL, 0}
    }
};

/* Number of SP elements enum values */
bdmf_attr_enum_table_t tm_num_sp_elem_enum_table = {
    .type_name = "rdpa_tm_num_sp_elem", .help = "Number of SP elements for sp_wrr scheduling mode",
    .values = {
        {"0",   rdpa_tm_num_sp_elem_0},
        {"2",   rdpa_tm_num_sp_elem_2},
        {"4",   rdpa_tm_num_sp_elem_4},
        {"8",   rdpa_tm_num_sp_elem_8},
        {"16",  rdpa_tm_num_sp_elem_16},
        {"32",  rdpa_tm_num_sp_elem_32},
        {NULL,  0}
    }
};

bdmf_attr_enum_table_t rdpa_subsidiary_type_enum_table =
{
    .type_name = "rdpa_subsidiary_type", .help = "Subsidiary Egress TM type",
    .values = {
        {"unspecified", rdpa_subsidiary_generic},
        {"l4s", rdpa_subsidiary_l4s},
        {NULL, 0}
    }
};

/*  tm_prio_class_cfg_type aggregate type : wred priority class thresholds */
struct bdmf_aggr_type tm_prio_class_cfg_type = {
    .name = "tm_prio_class_cfg", .struct_name = "rdpa_tm_priority_class_t",
    .help = "priority class Configuration",
    .size = sizeof(rdpa_tm_priority_class_t),
    .fields = (struct bdmf_attr[]) {
        { .name = "min_thresh", .help = "min threshold", .type = bdmf_attr_number,
            .flags = BDMF_ATTR_UNSIGNED, .size = sizeof(uint32_t),
            .offset = offsetof(rdpa_tm_priority_class_t, min_threshold)
        },
        { .name = "max_thresh", .help = "max threshold", .type = bdmf_attr_number,
            .flags = BDMF_ATTR_UNSIGNED, .size = sizeof(uint32_t),
            .offset = offsetof(rdpa_tm_priority_class_t, max_threshold)
        },
        { .name = "max_drop_probability", .help = "max drop probability", .type = bdmf_attr_number,
            .flags = BDMF_ATTR_UNSIGNED, .size = sizeof(uint32_t),
            .offset = offsetof(rdpa_tm_priority_class_t, max_drop_probability),
            .max_val = RDPA_WRED_MAX_DROP_PROBABILITY
        },
        BDMF_ATTR_LAST
    }
};
DECLARE_BDMF_AGGREGATE_TYPE(tm_prio_class_cfg_type);


/* tm_queue_cfg aggregate type : queue configuration */
struct bdmf_aggr_type tm_queue_cfg_type = {
    .name = "tm_queue_cfg", .struct_name = "rdpa_tm_queue_cfg_t",
    .help = "Egress Queue Configuration",
    .size = sizeof(rdpa_tm_queue_cfg_t),
    .fields = (struct bdmf_attr[]) {
        { .name = "queue_id", .help = "Queue id", .type = bdmf_attr_number,
            .size = sizeof(uint32_t),
            .offset = offsetof(rdpa_tm_queue_cfg_t, queue_id)
        },
        { .name = "drop_threshold", .help = "Drop Threshold (queue size)",
            .type = bdmf_attr_number, .flags = BDMF_ATTR_UNSIGNED,
            .size = sizeof(uint32_t),
            .offset = offsetof(rdpa_tm_queue_cfg_t, drop_threshold)
        },
        { .name = "weight", .help = "Weight for WRR scheduling",
            .type = bdmf_attr_number, .size = sizeof(uint32_t),
            .offset = offsetof(rdpa_tm_queue_cfg_t, weight),
            .min_val = RDPA_WEIGHT_UNASSIGNED, .max_val = RDPA_MAX_WEIGHT,
        },
        { .name = "drop_alg", .help = "Drop policy",
            .type = bdmf_attr_enum, .ts.enum_table = &tm_drop_policy_enum_table,
            .size = sizeof(rdpa_tm_drop_alg),
            .offset = offsetof(rdpa_tm_queue_cfg_t, drop_alg)
        },
        { .name = "high_class", .help = "WRED high Thresholds",
            .type = bdmf_attr_aggregate, .ts.aggr_type_name = "tm_prio_class_cfg",
            .flags = BDMF_ATTR_UNSIGNED,
            .offset = offsetof(rdpa_tm_queue_cfg_t, high_class)
        },
        { .name = "low_class", .help = "WRED low Thresholds",
            .type = bdmf_attr_aggregate, .ts.aggr_type_name = "tm_prio_class_cfg",
            .flags = BDMF_ATTR_UNSIGNED,
            .offset = offsetof(rdpa_tm_queue_cfg_t, low_class)
        },
        { .name = "reserved_packet_buffers", .help = "Top priority packet buffer number. 0 - no reservation",
            .type = bdmf_attr_number, .flags = BDMF_ATTR_UNSIGNED,
            .size = sizeof(uint16_t),
            .offset = offsetof(rdpa_tm_queue_cfg_t, reserved_packet_buffers)
        },
        { .name = "best_effort", .help = "Best effort (GEN4 only)",
            .type = bdmf_attr_boolean,
            .size = sizeof(bdmf_boolean),
            .offset = offsetof(rdpa_tm_queue_cfg_t, best_effort)
        },
        { .name = "rate_limit", .help = "Rate Limit object handle", .size = sizeof(bdmf_object_handle), .ts.ref_type_name = "rate_limit",
        .type = bdmf_attr_object, .offset = offsetof(rdpa_tm_queue_cfg_t, rl_cfg),
        },
        BDMF_ATTR_LAST
    }
};
DECLARE_BDMF_AGGREGATE_TYPE(tm_queue_cfg_type);

/* service_queue_stat aggregate type */
struct bdmf_aggr_type service_queue_cfg_type = {
    .name = "service_queue_cfg", .struct_name = "rdpa_tm_service_queue_t",
    .help = "service Queue statistic",
    .size = sizeof(rdpa_tm_service_queue_t),
    .fields = (struct bdmf_attr[]) {
        { .name = "enable", .help = "Enable service queue",
            .type = bdmf_attr_boolean, .size = sizeof(bdmf_boolean),
            .offset = offsetof(rdpa_tm_service_queue_t, enable),
        },
        BDMF_ATTR_LAST
    }
};
DECLARE_BDMF_AGGREGATE_TYPE(service_queue_cfg_type);

/* rdpa_tm_queue aggregate type */
struct bdmf_aggr_type rdpa_tm_queue_location_type = {
    .name = "rdpa_tm_queue_location", .struct_name = "rdpa_tm_queue_location_t",
    .help = "Queue index and its owner",
    .size = sizeof(rdpa_tm_queue_location_t),
    .fields = (struct bdmf_attr[]) {
        { .name = "queue_idx", .help = "Queue Index", .type = bdmf_attr_number,
            .size = sizeof(int),
            .offset = offsetof(rdpa_tm_queue_location_t, queue_idx),
        },
        { .name = "queue_tm", .help = "Queue owner", .type = bdmf_attr_object,
            .size = sizeof(bdmf_object_handle),
            .offset = offsetof(rdpa_tm_queue_location_t, queue_tm),
        },
        BDMF_ATTR_LAST
    }
};
DECLARE_BDMF_AGGREGATE_TYPE(rdpa_tm_queue_location_type);

/* Object attribute descriptors */
static struct bdmf_attr egress_tm_attrs[] = {
    { .name = "dir", .help = "Traffic Direction",
        .type = bdmf_attr_enum, .ts.enum_table = &rdpa_traffic_dir_enum_table,
        .flags = BDMF_ATTR_READ,
        .size = sizeof(rdpa_traffic_dir), .offset = offsetof(tm_drv_priv_t, dir)
    },
    { .name = "wan_type", .help = "WAN type for US",
        .type = bdmf_attr_enum, .ts.enum_table = &rdpa_wan_type_enum_table,
        .flags = BDMF_ATTR_READ | BDMF_ATTR_NO_AUTO_GEN,
        .size = sizeof(rdpa_port_type), .offset = offsetof(tm_drv_priv_t, wan_type)
    },
    { .name = "index", .help = "Egress-TM Index", .type = bdmf_attr_number,
        .flags = BDMF_ATTR_READ | BDMF_ATTR_CONFIG | BDMF_ATTR_WRITE_INIT | BDMF_ATTR_KEY,
        .size = sizeof(bdmf_index), .offset = offsetof(tm_drv_priv_t, index)
    },
    { .name = "level", .help = "Egress-TM Next Level",
        .type = bdmf_attr_enum, .ts.enum_table = &egress_tm_level_enum_table,
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE_INIT | BDMF_ATTR_CONFIG,
        .size = sizeof(rdpa_tm_level_type), .offset = offsetof(tm_drv_priv_t, level)
    },
    { .name = "mode", .help = "Scheduler Operating Mode",
        .type = bdmf_attr_enum, .ts.enum_table = &tm_sched_mode_enum_table,
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE_INIT | BDMF_ATTR_CONFIG,
        .size = sizeof(rdpa_tm_sched_mode), .offset = offsetof(tm_drv_priv_t, mode)
    },
    { .name = "overall_rl", .help = "Overall Rate Limiter",
        .type = bdmf_attr_boolean,
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE_INIT | BDMF_ATTR_CONFIG,
        .size = sizeof(bdmf_boolean), .offset = offsetof(tm_drv_priv_t, overall_rl)
    },
    { .name = "service_queue", .help = "Service Queue Parameters Configuration",
        .type = bdmf_attr_aggregate, .ts.aggr_type_name = "service_queue_cfg",
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE_INIT | BDMF_ATTR_CONFIG,
        .offset = offsetof(tm_drv_priv_t, service_q)
    },
    { .name = "rl_rate_mode", .help = "Subsidiary Rate Limiter Rate Mode",
        .type = bdmf_attr_enum, .ts.enum_table = &tm_rl_mode_enum_table,
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE_INIT | BDMF_ATTR_CONFIG,
        .size = sizeof(rdpa_tm_rl_rate_mode), .offset = offsetof(tm_drv_priv_t, rl_rate_mode),
        .read = egress_tm_attr_rl_rate_mode_read, .write = egress_tm_attr_rl_rate_mode_write
    },
    { .name = "rate_limit", .help = "Rate Limit object handle", .size = sizeof(bdmf_object_handle), .ts.ref_type_name = "rate_limit",
        .type = bdmf_attr_object, .offset = offsetof(tm_drv_priv_t, rl_cfg),
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .write = egress_tm_attr_rl_object_write,
        .val_to_s = egress_tm_rl_obj_val_to_s
    },
    { .name = "num_queues", .help = "Number of Queues",
        .type = bdmf_attr_number, .size = sizeof(uint8_t), .data_type_name = "uint8_t",
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE_INIT | BDMF_ATTR_CONFIG | BDMF_ATTR_UNSIGNED,
        .min_val = 1, .max_val = RDPA_MAX_EGRESS_QUEUES,
        .read = egress_tm_attr_num_queues_read, .write = egress_tm_attr_num_queues_write,
    },
    { .name = "num_sp_elements", .help = "Number of SP Scheduling Elements for SP_WRR Scheduling Mode",
        .type = bdmf_attr_enum, .ts.enum_table = &tm_num_sp_elem_enum_table,
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .size = sizeof(rdpa_tm_num_sp_elem),
        .read = egress_tm_attr_num_sp_elements_read, .write = egress_tm_attr_num_sp_elements_write,
    },
    { .name = "queue_cfg", .help = "Queue Parameters Configuration",
        .type = bdmf_attr_aggregate, .ts.aggr_type_name = "tm_queue_cfg",
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .array_size = RDPA_MAX_EGRESS_QUEUES,
        .read = egress_tm_attr_queue_cfg_read, .write = egress_tm_attr_queue_cfg_write,
        .del = egress_tm_attr_queue_cfg_delete, .val_to_s = egress_tm_queue_cfg_val_to_s,
    },
    { .name = "queue_stat", .help = "Retrieve Egress Queue Statistics",
        .type = bdmf_attr_aggregate, .ts.aggr_type_name = "rdpa_stat_1way",
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_STAT | BDMF_ATTR_UNSIGNED ,
        .array_size = RDPA_MAX_QUEUE_STATS,
        .index_type = bdmf_attr_number,
        .read = egress_tm_attr_queues_stat_read, .write = egress_tm_attr_queue_stat_write,
    },
    { .name = "queue_occupancy", .help = "Retrieve Egress Queue Occupancy",
        .type = bdmf_attr_aggregate, .ts.aggr_type_name = "rdpa_stat",
        .flags = BDMF_ATTR_READ | BDMF_ATTR_STAT,
        .array_size = RDPA_MAX_QUEUE_STATS,
        .index_type = bdmf_attr_number,
        .read = egress_tm_attr_queue_occupancy_read,
    },
    { .name = "subsidiary", .help = "Next Level Egress-TM",
        .type = bdmf_attr_object, .size = sizeof(bdmf_object_handle),
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .ts.ref_type_name = "egress_tm", .array_size = RDPA_TM_MAX_SCHED_ELEMENTS,
        .read = egress_tm_attr_sub_tm_read, .write = egress_tm_attr_sub_tm_write,
        .find = egress_tm_attr_sub_tm_find
    },
    { .name = "weight", .help = "Weight for WRR scheduling (0 for unset)", .type = bdmf_attr_number,
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG | BDMF_ATTR_UNSIGNED,
        .size = sizeof(uint32_t), .offset = offsetof(tm_drv_priv_t, weight),
        .min_val = RDPA_WEIGHT_UNASSIGNED, .max_val = RDPA_MAX_WEIGHT,
        .write = egress_tm_attr_weight_write
    },
    { .name = "queue_location", .help = "Get queue location by qid", .type = bdmf_attr_aggregate,
        .ts.aggr_type_name = "rdpa_tm_queue_location",
        .flags = BDMF_ATTR_READ | BDMF_ATTR_NO_RANGE_CHECK | BDMF_ATTR_DEPRECATED,
        .array_size = RDPA_MAX_EGRESS_QUEUES,
        .read = egress_tm_location_read,
    },
    { .name = "aqm_stats", .help = "Collect AQM statistics",
        .type = bdmf_attr_boolean, .size = sizeof(bdmf_boolean),
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .offset = offsetof(tm_drv_priv_t, aqm_stats),
        .write = egress_tm_attr_aqm_stats_write
    },
    { .name = "subsidiary_type", .help = "Subsidiary Egress TM type",
        .type = bdmf_attr_enum, .ts.enum_table = &rdpa_subsidiary_type_enum_table,
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE_INIT | BDMF_ATTR_CONFIG,
        .size = sizeof(rdpa_subsidiary_type), .offset = offsetof(tm_drv_priv_t, subsidiary_type)
    },

    BDMF_ATTR_LAST
};

static int egress_tm_drv_init(struct bdmf_type *drv);
static void egress_tm_drv_exit(struct bdmf_type *drv);

struct bdmf_type egress_tm_drv = {
    .name = "egress_tm",
    .parent = "system",
    .description = "Hierarchical Traffic Scheduler",
    .drv_init = egress_tm_drv_init,     /* Initialization for the complete drv including all egress_tm's */
    .drv_exit = egress_tm_drv_exit,     /* Exit phase     for the complete drv including all egress_tm's */
    .pre_init = egress_tm_pre_init,     /* Pre -initialization for a given egress_tm */
    .post_init = egress_tm_post_init,   /* Post-initialization for a given egress_tm */
#if (CHIP_VER < RDP_GEN_100)
    .link_up = egress_tm_link,
    .link_down = egress_tm_link,
    .unlink_up = egress_tm_unlink,
    .unlink_down = egress_tm_unlink,
#endif
    .destroy = egress_tm_destroy,
    .extra_size = sizeof(tm_drv_priv_t),
    .aattr = egress_tm_attrs,
    .max_objs = RDPA_TM_MAX_US_SCHED+RDPA_TM_MAX_DS_SCHED,
    .flags = BDMF_DRV_FLAG_MUXUP | BDMF_DRV_FLAG_MUXDOWN
};
DECLARE_BDMF_TYPE(rdpa_egress_tm, egress_tm_drv);

/* Overall driver init/exit */
/* Init/exit module. Cater for GPL layer */
#ifdef BDMF_DRIVER_GPL_LAYER
extern int (*f_rdpa_egress_tm_queue_copy_to_ddr_save_and_disable)(bdmf_object_handle sched, int queue, uint32_t *saved);
extern int (*f_rdpa_egress_tm_queue_copy_to_ddr_restore)(bdmf_object_handle sched, int queue, uint32_t saved);
#endif

int egress_tm_drv_init(struct bdmf_type *drv)
{
#ifdef BDMF_DRIVER_GPL_LAYER
    f_rdpa_egress_tm_drv = rdpa_egress_tm_drv;
    f_rdpa_egress_tm_get = rdpa_egress_tm_get;
    f_rdpa_egress_tm_queue_copy_to_ddr_save_and_disable = rdpa_egress_tm_queue_copy_to_ddr_save_and_disable;
    f_rdpa_egress_tm_queue_copy_to_ddr_restore = rdpa_egress_tm_queue_copy_to_ddr_restore;
#endif

    egress_tm_drv_init_ex();

    return 0;
}

void egress_tm_drv_exit(struct bdmf_type *drv)
{
#ifdef BDMF_DRIVER_GPL_LAYER
    f_rdpa_egress_tm_drv = NULL;
    f_rdpa_egress_tm_get = NULL;
    f_rdpa_egress_tm_queue_copy_to_ddr_save_and_disable = NULL;
    f_rdpa_egress_tm_queue_copy_to_ddr_restore = NULL;
#endif
}


static int rdpa_egress_tm_us_orl_obj_get(bdmf_object_handle *_obj_)
{
    if (!us_overall_rl_obj || us_overall_rl_obj->state == bdmf_state_deleted)
        return BDMF_ERR_NOENT;
    bdmf_get(us_overall_rl_obj);
    *_obj_ = us_overall_rl_obj;
    return 0;
}

/***************************************************************************
 * Functions declared in auto-generated header
 **************************************************************************/

/** Get egress_tm object by key */
int rdpa_egress_tm_get(bdmf_number index, bdmf_object_handle *_obj_)
{
    int max_subs = RDPA_TM_MAX_DS_SCHED + RDPA_TM_MAX_US_SCHED;

    if (index == OVERALL_RL_TM_INDEX)
        return rdpa_egress_tm_us_orl_obj_get(_obj_);

    return rdpa_obj_get(tm_objects, max_subs, index, _obj_);
}

/*************************************************************************
 * Functions in use by other drivers internally
 ************************************************************************/


/* Return TRUE if there is at least one AQM queue in the egress_tm hierarchy */
int egress_tm_if_has_aqm_queues(struct bdmf_object *mo)
{
    tm_drv_priv_t *tm;
    int ret = 0;
    int i;

    if (mo == NULL)
        return 0;

    tm = (tm_drv_priv_t *)bdmf_obj_data(mo);
    /* handle queue case*/

#ifndef TM_C_CODE
    if (tm->level == rdpa_tm_level_queue)
#endif
    {
        for (i = 0; i < tm->num_queues; i++)
        {
            if ((tm->queue_cfg[i].drop_alg == rdpa_tm_drop_alg_codel) ||
                (tm->queue_cfg[i].drop_alg == rdpa_tm_drop_alg_pi2) ||
                (tm->queue_cfg[i].drop_alg == rdpa_tm_drop_alg_dualq_laqm))
            {
                return 1;
            }
        }
    }
#ifndef TM_C_CODE
    if (tm->level == rdpa_tm_level_egress_tm)
#endif
    {
        /* handle subsidiary case recusively*/
        for (i = 0; i < RDPA_TM_MAX_SCHED_ELEMENTS && !ret; i++)
        {
            ret = egress_tm_if_has_aqm_queues(tm->sub_tms[i]);
            if (ret == 1)
                return 1;
        }
    }
    return ret;
}

#if (CHIP_VER < RDP_GEN_100)
void rdpa_rdd_rl_configure_burst(struct bdmf_object *mo, rdpa_tm_rl_cfg_t *cfg)
{
    tm_drv_priv_t *tm = (tm_drv_priv_t *)bdmf_obj_data(mo);
    uint32_t rate_limiter_timer_period;
    uint32_t rate_in_bytes;

    if (cfg->burst_size) 
    {
        return; /* Use the user-provided burst size */
    }

    rate_limiter_timer_period = (tm->dir == rdpa_dir_ds) ? DS_RATE_LIMITER_TIMER_PERIOD_IN_USEC : US_RATE_LIMITER_TIMER_PERIOD_IN_USEC;
    rate_in_bytes = (cfg->af_rate + cfg->be_rate) / BITS_IN_BYTE;
    cfg->burst_size = rdd_rate_to_alloc_unit(rate_in_bytes, rate_limiter_timer_period, &cfg->residue);
    cfg->burst_size *= BURST_SIZE_MULTIPLIER;
}
#endif /* (CHIP_VER < RDP_GEN_100) */

/* This function is used to export qm_queue as a "gloablly unique queue identifier" that is used for resource management and
 * for translation between various identifiers.
 */
int rdpa_egress_tm_lan_port_queue_to_rdd(rdpa_port_type port_type, uint32_t port_index, uint32_t queue_id, uint16_t *qm_queue)
{
    int rc, rc_id, queue = 0;

    rc =  _rdpa_egress_tm_lan_port_queue_to_rdd(port_type, port_index, queue_id, &rc_id, &queue);
    *qm_queue = (uint16_t)queue;
    return rc;
}

int rdpa_egress_tm_wan_port_queue_to_rdd(rdpa_port_type port_type, uint32_t port_index, int wan_flow, uint32_t queue_id, uint16_t *qm_queue)
{
    int rc, rc_id, channel, queue = 0;

    rc = _rdpa_egress_tm_wan_flow_queue_to_rdd(port_type, port_index, wan_flow, queue_id, &channel, &rc_id, &queue);
    *qm_queue = (uint16_t)queue;
    return rc;
}

int rdpa_egress_tm_find_queue_id(bdmf_object_handle egress_tm, uint32_t queue_id, bdmf_object_handle *out_egress_tm, uint8_t *out_index)
{
    tm_drv_priv_t *tm;
    int i, rc;

    *out_egress_tm = NULL;
    *out_index = 0;

    if (egress_tm == NULL)
        return BDMF_ERR_PARM;

    tm = (tm_drv_priv_t *)bdmf_obj_data(egress_tm);

    for (i = 0; i < RDPA_MAX_EGRESS_QUEUES; i++)
    {
        if (tm->queue_cfg[i].queue_id == queue_id)
        {
            *out_egress_tm = egress_tm;
            *out_index = i;
            return BDMF_ERR_OK;
        }
    }

    if (tm->level == rdpa_tm_level_queue)
    {
        for (i = 0; i < RDPA_TM_MAX_SCHED_ELEMENTS; i++)
        {
            if (!tm->sub_tms[i])
                continue;

            rc = rdpa_egress_tm_find_queue_id(tm->sub_tms[i], queue_id, out_egress_tm, out_index);
            if (rc == BDMF_ERR_OK)
            {
                return BDMF_ERR_OK;
            }
        }
    }

    return BDMF_ERR_NOENT;
}

/*
 * MBR (Minimum Buffer Reservation) profile management
 * Moved from xrdp/rdpa_egress_tm_ex.c to allow sharing with crdp
 */

static bdmf_error_t _rdpa_mbr_ug_thresholds_cfg(rdpa_traffic_dir dir)
{
    uint8_t i;
    uint32_t total_ug_reserved_tokens = 0;
    int rc;

    for (i = 0; i < QM_MBR_PROFILE__NUM_OF; i++)
    {
            total_ug_reserved_tokens += mbr_profile[i].attached_us_q_num * mbr_profile[i].token_threshold;
            total_ug_reserved_tokens += mbr_profile[i].attached_ds_q_num * mbr_profile[i].token_threshold;
    }

    p_dpi_cfg->fpm_tokens_allocation.mbr_rsv_fpm_tokens = total_ug_reserved_tokens;
    rc = update_fpm_budget();

#if CHIP_VER >= RDP_GEN_42
    rc = rc ? rc : drv_qm_fpm_buffer_global_res_set(total_ug_reserved_tokens != 0);
#endif

    return rc;
}

/* [Allocate and] configure queue minimum buffer reservation profile */
bdmf_error_t rdpa_rdd_tm_queue_mbr_profile_cfg(struct bdmf_object *mo, rdpa_traffic_dir dir,
    const rdpa_tm_queue_cfg_t *old_queue_cfg, rdpa_tm_queue_cfg_t *new_queue_cfg,
    bdmf_boolean is_new, rdd_queue_profile_id_t *profile, int cur_profile_idx, int qm_q)
{
    int i;
    bdmf_error_t rc = BDMF_ERR_OK;
    uint32_t new_profile_index = QM_MBR_PROFILE__NUM_OF;
    uint32_t total_token_threshold = 0;

#if defined BCM6858
    /* first remove the old configuration if exists */
    if ((!is_new) && (old_queue_cfg->reserved_packet_buffers != 0) && (cur_profile_idx != 0))
    {
        rc = rdpa_rdd_tm_queue_mbr_profile_free_by_index(mo, dir, cur_profile_idx, qm_q);
        if (rc)
            return rc;
    }
#endif

    /* find existing profile or allocate new one. Profile 0 must remain zero (irrelevant for 6858/46, default for 6856) */
    for (i = 1; i < QM_MBR_PROFILE__NUM_OF; i++)
    {
        /* save empty profile index in case we need to allocate new one */
        if ((mbr_profile[i].attached_ds_q_num + mbr_profile[i].attached_us_q_num) == 0)
            new_profile_index = i;

        /* look for existing profile */
        if (((mbr_profile[i].token_threshold + QM_MBR_PROFILE_RESOLUTION - 1)/QM_MBR_PROFILE_RESOLUTION) ==
        		(new_queue_cfg->reserved_packet_buffers + QM_MBR_PROFILE_RESOLUTION - 1)/QM_MBR_PROFILE_RESOLUTION)
        {
            new_profile_index = i;
            break;
        }
    }

    if (new_profile_index == QM_MBR_PROFILE__NUM_OF)
        BDMF_TRACE_RET_OBJ(BDMF_ERR_NO_MORE, mo, "No available minimum buffer reservation profiles left\n");

    /* Update new profile */
    mbr_profile[new_profile_index].token_threshold = new_queue_cfg->reserved_packet_buffers;

    /* check for size of MBR in system*/
    for (i = 1; i < QM_MBR_PROFILE__NUM_OF; i++)
    {
        total_token_threshold += (mbr_profile[i].attached_ds_q_num + mbr_profile[i].attached_us_q_num) * mbr_profile[i].token_threshold;
    }
    if (total_token_threshold > MAX_FPM_TOKENS_FOR_MBR)
    {
        bdmf_trace("WARNING:cant allocate another MBR, it is using %d tokens, more then allowed(%d)\n", total_token_threshold, MAX_FPM_TOKENS_FOR_MBR);
        return 0;
    }

    if (dir)
        mbr_profile[new_profile_index].attached_us_q_num++;
    else
        mbr_profile[new_profile_index].attached_ds_q_num++;

#if (CHIP_VER < RDP_GEN_100) /* CRDP sets full queue context in 1 go */
    rdpa_rdd_tm_set_q_mbr_profile(mo, new_profile_index, qm_q, dir);
#endif
    /* Update UG thresholds*/
    rc = _rdpa_mbr_ug_thresholds_cfg(dir);
    /* Configure in QM */
    rc = rc ? rc : drv_qm_fpm_buffer_reservation_profile_cfg(new_profile_index, new_queue_cfg->reserved_packet_buffers);

    if (rc)
        goto err_cleanup;

    *profile = new_profile_index;

    BDMF_TRACE_DBG_OBJ(mo, "Set queue to new minimum buffer reservation profile dir %s index %d attached ds queues %d us queues %d\n",
        dir ? "us" : "ds", new_profile_index, mbr_profile[new_profile_index].attached_ds_q_num, mbr_profile[new_profile_index].attached_us_q_num);

    return rc;

err_cleanup:
    /* Try to reconfigure previous state */
    if (dir)
        mbr_profile[new_profile_index].attached_us_q_num--;
    else
        mbr_profile[new_profile_index].attached_ds_q_num--;

    _rdpa_mbr_ug_thresholds_cfg(dir);

    /* XXX - just to bypass the queue delete in case of range fails. */
    if (rc == BDMF_ERR_RANGE)
    {
        new_queue_cfg->reserved_packet_buffers = 0;
        *profile = 0;
        return BDMF_ERR_OK;
    }
    return rc;
}

bdmf_error_t rdpa_rdd_tm_queue_mbr_profile_free_by_index(struct bdmf_object *mo, rdpa_traffic_dir dir, uint8_t profile_index, int qm_q_index)
{
    bdmf_error_t rc = BDMF_ERR_OK;
    /* update number of queues */
    if (dir)
        mbr_profile[profile_index].attached_us_q_num--;
    else
        mbr_profile[profile_index].attached_ds_q_num--;

#if (CHIP_VER < RDP_GEN_100) /* CRDP sets full queue context hw in 1 go */
    rdpa_rdd_tm_set_q_mbr_profile(mo, 0, qm_q_index, dir);
#endif
    
    /* no queues using this profile - remove it */
    if ((mbr_profile[profile_index].attached_us_q_num + mbr_profile[profile_index].attached_ds_q_num) == 0)
    {
        mbr_profile[profile_index].token_threshold = 0;
        rc = drv_qm_fpm_buffer_reservation_profile_cfg(profile_index, 0);
    }

    /* update UG thresholds accordingly */
    rc = rc ? rc : _rdpa_mbr_ug_thresholds_cfg(dir);

    BDMF_TRACE_DBG_OBJ(mo, "removed queue from minimum buffer reservation profile dir %s index %d. "
        "remaining attached ds queues %d us queues %d\n", dir ? "us" : "ds", profile_index,
        mbr_profile[profile_index].attached_ds_q_num, mbr_profile[profile_index].attached_us_q_num);
    return rc;
}
