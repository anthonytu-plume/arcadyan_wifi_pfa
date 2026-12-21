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
 * rdpa_egress_tm_ex.c
 *
 * rdpa_egress_tm interface toward XRDP-specific RDD implementations.
 */
#include "bdmf_dev.h"
#include "rdpa_api.h"
#include "rdpa_common.h"
#include "rdpa_int.h"
#include "rdpa_types.h"
#include "rdd.h"
#include "rdd_complex_scheduler.h"
#include "rdpa_egress_tm_inline.h"
#include "rdpa_egress_tm_ex.h"
#include "rdd_scheduling.h"

#include "rdd_basic_scheduler.h"
#include "rdd_basic_rate_limiter.h"
#include "rdd_complex_rate_limiter.h"

#ifdef XRDP_CODEL
#include "rdd_codel.h"
#endif
#ifdef XRDP_PI2
#include "rdd_pi2.h"
#endif
#ifdef XRDP_DUALQ_L4S
#include "rdd_laqm.h"
#endif

#include "rdp_drv_dqm.h"
#include "rdp_drv_qm.h"
#include "rdp_drv_cnpl.h"
#include "rdp_drv_cntr.h"
#include "data_path_init.h"
#include "rdd_service_queues.h"

/* Per-direction rl usage bitmasks.
 * dual rate represented by two bits */


extern uint64_t rdd_rl_free_mask_pon[2];
extern uint64_t rdd_rl_free_mask_eth[MAX_TM_CORES_PER_DIRECTION][2];

static uint64_t rdd_basic_schedulers_free_mask[MAX_TM_CORES_PER_DIRECTION][2];
static uint64_t rdd_complex_schedulers_free_mask[MAX_TM_CORES_PER_DIRECTION][2];

extern tm_qtm_ctl_t *egress_tm_qtm_ctl_get(struct bdmf_object *mo, tm_channel_t *channel);

static void _rdpa_rdd_check_init(void)
{
    int i;

    /* Called for the 1st time, initialize use_masks in accordance with
     * total number of available schedulers
     */
    if (rdd_basic_schedulers_free_mask[0][rdpa_dir_us] == 0)
    {
        for (i = 0; i < MAX_TM_CORES_PER_DIRECTION; i++)
        {
            rdd_basic_schedulers_free_mask[i][rdpa_dir_us] = mask_according_to_object_size_set(RDD_BASIC_SCHEDULER__NUM_OF);
            rdd_basic_schedulers_free_mask[i][rdpa_dir_ds] = mask_according_to_object_size_set(RDD_BASIC_SCHEDULER__NUM_OF);
            rdd_complex_schedulers_free_mask[i][rdpa_dir_us] = mask_according_to_object_size_set(RDD_COMPLEX_SCHEDULER__NUM_OF);
            rdd_complex_schedulers_free_mask[i][rdpa_dir_ds] = mask_according_to_object_size_set(RDD_COMPLEX_SCHEDULER__NUM_OF);

            rdd_rl_free_mask_eth[i][0] = RDPA_RL_FREE_MASK;
            rdd_rl_free_mask_eth[i][1] = RDPA_RL_FREE_MASK;
        }
        rdd_rl_free_mask_pon[0] = RDPA_RL_FREE_MASK;
        rdd_rl_free_mask_pon[1] = RDPA_RL_FREE_MASK;
    }
}

/* scheduler id stored in tm_channel_t structure encodes both scheduler type and RDD scheduler id.
 * this function is responsible for mapping of rdpa_sched_id --> rdd scheduler type and id
 */
static void _rdpa_rdd_shed_id2sched_type_index(int16_t rdpa_sched_id, rdpa_rdd_sched_type_t *p_type, uint8_t *p_index)
{
    BUG_ON((unsigned)rdpa_sched_id > RDPA_SCHED_ID__MAX);
    if (rdpa_sched_id >= RDD_BASIC_SCHED_ID_OFFSET)
    {
        *p_type = RDD_SCHED_TYPE_BASIC;
        *p_index = rdpa_sched_id - RDD_BASIC_SCHED_ID_OFFSET;
    }
    else
    {
        *p_type = RDD_SCHED_TYPE_COMPLEX;
        *p_index = rdpa_sched_id;
    }
}

/* Destroy scheduler.
 */
void _rdpa_rdd_sched_destroy(tm_channel_t *channel, int16_t *p_rdpa_sched_id)
{
    uint8_t tm_core_id = 0;

    if (channel->dir == rdpa_dir_ds)
    {
        tm_core_id = port_mapping_core_index_get(channel->port_type, channel->channel_id);
    }

    if (*p_rdpa_sched_id != RDPA_SCHED_ID_UNASSIGNED)
    {
        _rdpa_rdd_sched_free(channel->dir, *p_rdpa_sched_id, channel->channel_id, tm_core_id);
        *p_rdpa_sched_id = RDPA_SCHED_ID_UNASSIGNED;
    }
}

/* Destroy rate controller.
 */
void _rdpa_rdd_rl_destroy(struct bdmf_object *mo, rdpa_traffic_dir dir, bdmf_boolean is_sched_level,
    rdpa_tm_rl_rate_mode type, int16_t *p_rdpa_rc_id, uint8_t tm_id)
{
    if (*p_rdpa_rc_id == RDPA_RL_ID_UNASSIGNED)
        return;

    _rdpa_rdd_rl_free(mo, dir, is_sched_level, *p_rdpa_rc_id, tm_id, type);
    *p_rdpa_rc_id = RDPA_RL_ID_UNASSIGNED;
}

/* Create and configure basic / complex rate limiter */
bdmf_error_t _rdpa_rdd_rl_create(struct bdmf_object *mo, rdpa_traffic_dir dir, bdmf_boolean is_sched_level,
    int16_t qm_queue_index, rdpa_tm_rl_rate_mode rl_rate_mode, const rdpa_tm_rl_cfg_t *cfg, int16_t *p_rdpa_rc_id, uint8_t tm_id)
{
    bdmf_error_t err;
    rdpa_tm_rl_rate_mode alloc_rate_mode = rl_rate_mode;
    
#ifdef COMPLEX_SCHEDULER_IN_DS
    /* speaial case for JIRA SWBCACPE-70927 that has dual rate limit on dpi queue and wrong index is allocated*/
    tm_drv_priv_t *tm = (tm_drv_priv_t *)bdmf_obj_data(mo);

 if ((egress_tm_is_wan_service_q(mo)) || ((dir == rdpa_dir_ds) && (tm->upper_level_tm != NULL)))
    {
        /* WAN service queue or DS with upper_level_tm uses dual_rate */
        alloc_rate_mode = rdpa_tm_rl_dual_rate;
    }
#endif /* COMPLEX_SCHEDULER_IN_DS */
   
    /* Allocate RC index with the correct rate mode */
    err = _rdpa_rdd_rl_alloc(mo, dir, is_sched_level, alloc_rate_mode, qm_queue_index, p_rdpa_rc_id, tm_id);
    if (err)
        return err;

    /* Configure rate controller */
    err = _rdpa_rdd_rl_configure(mo, dir, *p_rdpa_rc_id, tm_id, is_sched_level, qm_queue_index, rl_rate_mode, cfg);
    if (err)
        _rdpa_rdd_rl_destroy(mo, dir, is_sched_level, alloc_rate_mode, p_rdpa_rc_id, tm_id);

    return err;
}

/* Create / destroy / configure basic / complex rate limiter */
bdmf_error_t _rdpa_rdd_rl_reconfigure(struct bdmf_object *mo, rdpa_traffic_dir dir,
    bdmf_boolean is_sched_level, int16_t qm_queue_index, rdpa_tm_rl_rate_mode rl_rate_mode,
    rdpa_tm_rl_cfg_t *cfg, int16_t *p_rdpa_rc_id, uint8_t tm_id)
{
    bdmf_error_t err = BDMF_ERR_OK;

    if  ((!cfg) || (cfg->af_rate >= RDD_RATE_UNLIMITED))
        _rdpa_rdd_rl_destroy(mo, dir, is_sched_level, rl_rate_mode, p_rdpa_rc_id, tm_id);
    else
    {
        rdpa_rdd_rl_configure_burst(mo, cfg);

        if (*p_rdpa_rc_id == RDPA_RL_ID_UNASSIGNED)
            err = _rdpa_rdd_rl_create(mo, dir, is_sched_level, qm_queue_index, rl_rate_mode, cfg, p_rdpa_rc_id, tm_id);
        else
            err = _rdpa_rdd_rl_configure(mo, dir, *p_rdpa_rc_id, tm_id, is_sched_level, qm_queue_index, rl_rate_mode, cfg);
    }

    return err;
}

/* Destroy top-level scheduler */
void rdpa_rdd_top_sched_destroy(struct bdmf_object *mo, tm_channel_t *channel)
{
    _rdpa_rdd_sched_destroy(channel, &channel->sched_id);
    _rdpa_rdd_rl_destroy(mo, channel->dir, 1, rdpa_tm_rl_single_rate, &channel->rc_id, channel->tm_id);
}


/* Create top-level scheduler */
bdmf_error_t rdpa_rdd_top_sched_create(struct bdmf_object *mo, tm_channel_t *channel, const rdd_sched_cfg_t *cfg)
{
    tm_drv_priv_t *tm = (tm_drv_priv_t *)bdmf_obj_data(mo);
    bdmf_error_t err = BDMF_ERR_OK;
    int16_t sched_id = RDPA_SCHED_ID_UNASSIGNED;
    rdpa_rdd_sched_type_t sched_type;
    rdpa_tm_rl_cfg_t cfg_rl;
    rdpa_tm_rl_cfg_t *cfg_rl_p;

    _rdpa_rdd_check_init();

    channel->sched_id = RDPA_SCHED_ID_UNASSIGNED;
    channel->rc_id = RDPA_RL_ID_UNASSIGNED;

    /* We allocate complex scheduler if at least 1 of the following conditions is true
     * - egress_tm level (as opposed to q-level)
     * - more than 8 queues for q-level egress_tm
     * - rate_mode = dual
     * - is service queue
     */
    if (cfg->level == rdpa_tm_level_egress_tm                   ||
        cfg->num_queues > RDPA_NUM_QUEUES_IN_BASIC_SCHED        ||
        cfg->rl_rate_mode == rdpa_tm_rl_dual_rate               ||
#ifdef COMPLEX_SCHEDULER_IN_DS
        channel->dir == rdpa_dir_ds                             ||
#endif        
        egress_tm_is_service_q(tm))
    {
        sched_type = RDD_SCHED_TYPE_COMPLEX;
    }
    else
    {
        sched_type = RDD_SCHED_TYPE_BASIC;
    }

    channel->rl_rate_mode = cfg->rl_rate_mode;

    err = _rdpa_rdd_sched_create(mo, channel, sched_type,
        cfg, RDPA_SCHED_ID_UNASSIGNED, &sched_id, &channel->sched_mode, &channel->tm_id);
    if (err)
        return err;

    channel->sched_id = sched_id;

    /* in DS need to allocate RL for LAN port if egress_tm is tm-level.
     * if it is q-level, rdpa_rdd_qtm_ctl_create is about to be called.
     */
    if (channel->dir == rdpa_dir_ds && cfg->level == rdpa_tm_level_egress_tm)
    {
#ifndef COMPLEX_SCHEDULER_IN_DS
        if (cfg->rl_rate_mode != rdpa_tm_rl_single_rate)
            BDMF_TRACE_RET_OBJ(BDMF_ERR_NOT_SUPPORTED, mo, "DS dual_mode rate limiter is not supported\n");
#endif
        cfg_rl_p =  egress_tm_rate_limit_get_by_pointer(tm->rl_cfg, &cfg_rl);
        if (cfg_rl_p)
        {
            err = _rdpa_rdd_rl_create(mo, channel->dir, 1, channel->sched_id,
                rdpa_tm_rl_single_rate, &cfg_rl, &channel->rc_id,  channel->tm_id);
            if (err)
            {
                rdpa_rdd_top_sched_destroy(mo, channel);
                return err;
            }
        }
    }
    return err;
}

/* Map RDD scheduler type and id to rdpa scheduler id */
static void _rdpa_rdd_sched_type_index2sched_id(rdpa_rdd_sched_type_t type, uint8_t index, int16_t *p_rdpa_sched_id)
{
    if (type == RDD_SCHED_TYPE_BASIC)
    {
        BUG_ON(index >= RDD_BASIC_SCHEDULER__NUM_OF);
        *p_rdpa_sched_id = index + RDD_BASIC_SCHED_ID_OFFSET;
    }
    else
    {
        BUG_ON(index >= RDD_COMPLEX_SCHEDULER__NUM_OF);
        *p_rdpa_sched_id = index;
    }
}

/* Allocate scheduler index */
static bdmf_error_t _rdpa_rdd_sched_alloc(rdpa_traffic_dir dir, rdpa_rdd_sched_type_t type, int16_t *p_rdpa_sched_id, int16_t channel_id, uint8_t tm_id)
{
    uint64_t *p_mask;
    int index;

    p_mask = (type == RDD_SCHED_TYPE_BASIC) ?
        &rdd_basic_schedulers_free_mask[tm_id][dir] : &rdd_complex_schedulers_free_mask[tm_id][dir];

    index = brcm_ffsll(*p_mask);

    /* brcm_ffsll returns 1-based bit index. 0=not found */
    if (!index)
        return BDMF_ERR_NORES;
    _rdpa_rdd_sched_type_index2sched_id(type, index-1, p_rdpa_sched_id);
    *p_mask &= ~(1ULL << (index - 1));

    return BDMF_ERR_OK;
}

/* Free scheduler index */
void _rdpa_rdd_sched_free(rdpa_traffic_dir dir, int16_t rdpa_sched_id, int16_t channel_id, uint8_t tm_id)
{
    rdpa_rdd_sched_type_t type;
    uint8_t index;

    _rdpa_rdd_shed_id2sched_type_index(rdpa_sched_id, &type, &index);
    if (type == RDD_SCHED_TYPE_BASIC)
        rdd_basic_schedulers_free_mask[tm_id][dir] |= ((uint64_t)1 << index);
    else
        rdd_complex_schedulers_free_mask[tm_id][dir] |= ((uint64_t)1 << index);
}

/* Map egress_tm parameters to dwrr_offset */
bdmf_error_t _rdpa_rdd_map_wrr_offset(struct bdmf_object *mo, rdpa_rdd_sched_type_t sched_type,
    rdpa_tm_sched_mode mode, rdpa_tm_num_sp_elem num_sp_elements, uint8_t *p_dwrr_offset)
{
    bdmf_error_t err = BDMF_ERR_OK;

    if (sched_type == RDD_SCHED_TYPE_BASIC)
    {
        if (mode == rdpa_tm_sched_wrr)
            *p_dwrr_offset = basic_scheduler_full_dwrr;
        else if (mode == rdpa_tm_sched_sp_wrr)
        {
            switch (num_sp_elements)
            {
            case rdpa_tm_num_sp_elem_0:
                *p_dwrr_offset = basic_scheduler_full_dwrr;
                break;
            case rdpa_tm_num_sp_elem_2:
                *p_dwrr_offset = basic_scheduler_2sp_6dwrr;
                break;
            case rdpa_tm_num_sp_elem_4:
                *p_dwrr_offset = basic_scheduler_4sp_4dwrr;
                break;
            case rdpa_tm_num_sp_elem_8:
                *p_dwrr_offset = basic_scheduler_full_sp;
                break;
            default:
                BDMF_TRACE_ERR_OBJ(mo, "Unexpected num_sp_elements = %d for basic scheduler\n", num_sp_elements);
                err = BDMF_ERR_PARM;
            }
        }
        else
            *p_dwrr_offset = basic_scheduler_full_sp;
    }
    else
    {
        /* Complex scheduler */
        if (mode == rdpa_tm_sched_wrr)
            *p_dwrr_offset = complex_scheduler_full_dwrr;
        else if (mode == rdpa_tm_sched_sp_wrr)
        {
            switch (num_sp_elements)
            {
            case rdpa_tm_num_sp_elem_0:
                *p_dwrr_offset = complex_scheduler_full_dwrr;
                break;
            case rdpa_tm_num_sp_elem_2:
                *p_dwrr_offset = complex_scheduler_2sp_30dwrr;
                break;
            case rdpa_tm_num_sp_elem_4:
                *p_dwrr_offset = complex_scheduler_4sp_28dwrr;
                break;
            case rdpa_tm_num_sp_elem_8:
                *p_dwrr_offset = complex_scheduler_8sp_24dwrr;
                break;
            case rdpa_tm_num_sp_elem_16:
                *p_dwrr_offset = complex_scheduler_16sp_16dwrr;
                break;
            case rdpa_tm_num_sp_elem_32:
                *p_dwrr_offset = complex_scheduler_full_sp;
                break;
            default:
                BDMF_TRACE_ERR_OBJ(mo, "Unexpected num_sp_elements = %d for complex scheduler\n", num_sp_elements);
                err = BDMF_ERR_PARM;
            }
        }
        else
            *p_dwrr_offset = complex_scheduler_full_sp;
    }

    return err;
}

void rdpa_rdd_qtm_ctl_destroy(struct bdmf_object *mo, tm_qtm_ctl_t *qtm_ctl)
{
    tm_channel_t *channel = qtm_ctl->channel;

    BUG_ON(!qtm_ctl);
    if (!channel)
    {
        BDMF_TRACE_ERR_OBJ(mo, "qm_ctl->channel isn't set\n");
        return;
    }

    /* Release sched_id */
    if (egress_tm_is_lan_service_q(mo))
    {
        _rdpa_rdd_sched_destroy(channel, &qtm_ctl->sched_id);
    }
    else if (qtm_ctl->sched_id != RDPA_SCHED_ID_UNASSIGNED)
    {
        rdpa_rdd_sched_type_t top_sched_type;
        uint8_t top_sched_index;

        /* Release in upper-level complex scheduler */
        _rdpa_rdd_shed_id2sched_type_index(channel->sched_id, &top_sched_type, &top_sched_index);
        if (top_sched_type == RDD_SCHED_TYPE_COMPLEX)
        {
            uint16_t upper_idx;
            if (_rdpa_get_qtm_ctl_upper_index(mo, &upper_idx) == BDMF_ERR_OK)
            {
                rdd_complex_scheduler_block_remove(channel->dir, channel->channel_id, top_sched_index, upper_idx, channel->port_type);
            }
            else
            {
                BDMF_TRACE_ERR_OBJ(mo, "Can't find slot index of subsidiary egress TM\n");
            }
        }
        else
            rdd_basic_scheduler_queue_remove(channel->dir, channel->channel_id, top_sched_index, qtm_ctl->sched_index_in_upper,
                channel->port_type);

        /* Release scheduler bit */
        _rdpa_rdd_sched_destroy(channel, &qtm_ctl->sched_id);
    }

    /* release rate controller, if any */
    _rdpa_rdd_rl_destroy(mo, channel->dir, 1, qtm_ctl->rl_rate_mode, &qtm_ctl->rc_id, qtm_ctl->tm_id);
}

/* Configure basic / complex scheduler */
bdmf_error_t _rdpa_rdd_sched_create(struct bdmf_object *mo, tm_channel_t *channel,
    rdpa_rdd_sched_type_t sched_type, const rdd_sched_cfg_t *cfg, int index_in_upper,
    int16_t *p_sched_id, int16_t *p_sched_mode, uint8_t *tm_index)
{
    uint8_t index = 0;
    bdmf_error_t err = BDMF_ERR_OK;
    uint8_t bbh_queue, port_type = channel->port_type;
    uint8_t dwrr_offset;
    uint8_t hw_bbh_qid = 0;
        
    *tm_index = 0;

    if ((channel->dir == rdpa_dir_ds) && !egress_tm_is_lan_service_q(mo))
    {
        *tm_index = port_mapping_tm_ds_index_get(channel->port_type, channel->channel_id);
#ifndef XRDP_BBH_PER_LAN_PORT
        bbh_queue = port_mapping_get_bbh_queue_by_channel_id(channel->port_type, channel->channel_id);
#else
        bbh_queue = channel->channel_id;
#endif
    }
    else
    {
        bbh_queue = channel->channel_id;
    }

    if (channel->dir == rdpa_dir_us)
        hw_bbh_qid = _rdpa_channel_to_hw_bbh_qid(mo, bbh_queue);
#if defined(BCM63146) || defined(BCM6813)
    else if (!egress_tm_is_lan_service_q(mo))
        hw_bbh_qid = _rdpa_bbh_queue_to_hw_bbh_qid(mo, bbh_queue);
#endif

    if (!egress_tm_is_lan_service_q(mo))
    {
        int16_t channel_id;

        channel_id = channel->channel_id;
        err = _rdpa_rdd_sched_alloc(channel->dir, sched_type, p_sched_id, channel_id, *tm_index);
        BDMF_TRACE_DBG_OBJ(mo, "_rdpa_rdd_sched_alloc(%d, %d, %d) --> %s\n",
            channel->dir, sched_type, *p_sched_id, bdmf_strerror(err));
        if (err)
        {
            BDMF_TRACE_ERR_OBJ(mo, "Failed to allocate scheduler in dir %d\n", channel->dir);
            return err;
        }
        /* Recover index */
        _rdpa_rdd_shed_id2sched_type_index(*p_sched_id, &sched_type, &index);
    }

    err = _rdpa_rdd_map_wrr_offset(mo, sched_type, cfg->mode, cfg->num_sp_elements, &dwrr_offset);
    if (err)
        return err;

    if (sched_type == RDD_SCHED_TYPE_BASIC)
    {
        /* Top-level basic scheduler or sub-scheduler ? */
        if (channel->sched_id == RDPA_SCHED_ID_UNASSIGNED)
        {
            basic_scheduler_cfg_t basic_scheduler_cfg =
            {
                .dwrr_offset = dwrr_offset,
                .bbh_q_desc_id = bbh_queue,
                .hw_bbh_qid = hw_bbh_qid
            };
      
            err = rdd_basic_scheduler_cfg(channel->dir, channel->channel_id, index, &basic_scheduler_cfg, port_type);
            BDMF_TRACE_DBG_OBJ(mo, "rdd_basic_scheduler_cfg(%d, %d, %d, %d, %u) --> %s\n",
                channel->dir, index, dwrr_offset, bbh_queue, hw_bbh_qid, bdmf_strerror(err));
        }
        else
        {
            /* Basic scheduler is under complex */
            complex_scheduler_block_t sched_block =
            {
                .block_index = index,
                .scheduler_slot_index = index_in_upper,
                .bs_dwrr_offset = dwrr_offset,
                .quantum_number = 1, /* Temporary value. Will be re-assigned further in configuration flow */
                .block_type = complex_scheduler_block_bs,
            };
            rdpa_rdd_sched_type_t upper_type;
            uint8_t upper_index;
            _rdpa_rdd_shed_id2sched_type_index(channel->sched_id, &upper_type, &upper_index);
            BUG_ON(upper_type != RDD_SCHED_TYPE_COMPLEX);
            err = rdd_complex_scheduler_block_cfg(channel->dir, channel->channel_id, upper_index, &sched_block, channel->port_type);
            BDMF_TRACE_DBG_OBJ(mo, "rdd_complex_scheduler_block_cfg(%d, %d, {%u, %u, %u}) --> %s\n",
                channel->dir, upper_index,
                sched_block.block_index, sched_block.scheduler_slot_index, sched_block.quantum_number,
                bdmf_strerror(err));
        }
        *p_sched_mode = dwrr_offset;
    }
    else
    {
        /* complex scheduler */
        complex_scheduler_cfg_t complex_scheduler_cfg =
        {
            .dwrr_offset_sir = dwrr_offset,
            .dwrr_offset_pir = complex_scheduler_full_sp,
            .bbh_q_desc_id = bbh_queue,
            .hw_bbh_qid = hw_bbh_qid,
            .parent_exists = (channel->sched_id != RDPA_SCHED_ID_UNASSIGNED)
        };
        if (cfg->rl_rate_mode == rdpa_tm_rl_dual_rate)
        {
            complex_scheduler_cfg.dwrr_offset_sir = complex_scheduler_full_sp;
            complex_scheduler_cfg.dwrr_offset_pir = dwrr_offset;
        }
        else
        {
            complex_scheduler_cfg.dwrr_offset_sir = dwrr_offset;
        }

        if (egress_tm_is_lan_service_q(mo))
        {
            err = rdd_service_queue_scheduler_cfg(&complex_scheduler_cfg);
            BDMF_TRACE_DBG_OBJ(mo, "rdd_service_queue_scheduler_cfg(%d, %d) --> %s\n",
                complex_scheduler_cfg.dwrr_offset_sir, complex_scheduler_cfg.dwrr_offset_pir,
                bdmf_strerror(err));
        }
        else
        {
            err = rdd_complex_scheduler_cfg(channel->dir, channel->channel_id, index, &complex_scheduler_cfg, port_type, 1);
            BDMF_TRACE_DBG_OBJ(mo, "rdd_complex_scheduler_cfg(%d, %d, %d, %d, %d) --> %s\n",
                channel->dir, index, complex_scheduler_cfg.dwrr_offset_sir, bbh_queue, hw_bbh_qid, bdmf_strerror(err));
        }

        /* Top-level complex scheduler or sub-scheduler ? */
        if (complex_scheduler_cfg.parent_exists)
        {
            /* Complex scheduler is under complex */
            complex_scheduler_block_t sched_block =
            {
                .block_index = index,
                .scheduler_slot_index = index_in_upper,
                .bs_dwrr_offset = dwrr_offset,
                .quantum_number = 1, /* Temporary value. Will be re-assigned further in configuration flow */
                .block_type = complex_scheduler_block_cs,
            };
            rdpa_rdd_sched_type_t upper_type;
            uint8_t upper_index;

            _rdpa_rdd_shed_id2sched_type_index(channel->sched_id, &upper_type, &upper_index);
            if (upper_type != RDD_SCHED_TYPE_COMPLEX)
            {
                BDMF_TRACE_ERR_OBJ(mo, "cannot associate a basic scheduler with a complex scheduler (%d, %d, {%u, %u, %u}). Try configuring more queues.\n",
                    channel->dir, upper_index,
                    sched_block.block_index, sched_block.scheduler_slot_index, sched_block.quantum_number);
                err = BDMF_ERR_PARM;
            }
        
            if (!err)
            {
                err = rdd_complex_scheduler_block_cfg(channel->dir, channel->channel_id, upper_index, &sched_block, channel->port_type);
            }

            BDMF_TRACE_DBG_OBJ(mo, "rdd_complex_scheduler_block_cfg(%d, %d, {%u, %u, %u}) --> %s\n",
                channel->dir, upper_index,
                sched_block.block_index, sched_block.scheduler_slot_index, sched_block.quantum_number,
                bdmf_strerror(err));
        }
        if (cfg->rl_rate_mode == rdpa_tm_rl_single_rate)
            *p_sched_mode = complex_scheduler_cfg.dwrr_offset_sir;
        else
            *p_sched_mode = complex_scheduler_cfg.dwrr_offset_pir;
    }

    if (err)
    {
        BDMF_TRACE_ERR_OBJ(mo, "Failed to configure scheduler type %d in dir %d\n", sched_type, channel->dir);
        _rdpa_rdd_sched_destroy(channel, p_sched_id);
    }

    return err;
}

bdmf_error_t _rdpa_rdd_rl_configure(struct bdmf_object *mo, rdpa_traffic_dir dir, int16_t rdpa_rc_id, uint8_t tm_id,
    bdmf_boolean is_sched_level, int16_t qm_queue_index, rdpa_tm_rl_rate_mode rl_rate_mode, const rdpa_tm_rl_cfg_t *cfg)
{
    uint8_t block_t;
    uint32_t index = 0;
    uint8_t index_sched;
    bdmf_error_t err = BDMF_ERR_OK;

#ifdef COMPLEX_SCHEDULER_IN_DS
    tm_drv_priv_t *tm = (tm_drv_priv_t *)bdmf_obj_data(mo);
#endif    

    /* Determine rate controller type */
    if (egress_tm_is_lan_service_q(mo))
    {
        if (is_sched_level)
        {
            block_t = rdd_basic_rl_complex_scheduler;
            index = 0;
        }
        else
        {
            block_t = rdd_complex_rl_queue;
            index = qm_queue_index - drv_qm_get_sq_start();
            rl_rate_mode = rdpa_tm_rl_dual_rate;
        }
    }
#ifdef COMPLEX_SCHEDULER_IN_DS
    else if ((egress_tm_is_wan_service_q(mo)) || ((dir == rdpa_dir_ds) && (tm->upper_level_tm != NULL)))
#else
    else if (egress_tm_is_wan_service_q(mo))
#endif
    {
        rdpa_rdd_sched_type_t type = RDD_SCHED_TYPE_COMPLEX;

        if (!is_sched_level)
            return BDMF_ERR_NORES;

        block_t = rdd_complex_rl_complex_scheduler;
        rl_rate_mode = rdpa_tm_rl_dual_rate;

        /* block index contains sched_id. map to sched type and index */
        _rdpa_rdd_shed_id2sched_type_index(qm_queue_index, &type, &index_sched);
        index = index_sched;
    }
    else if (!is_sched_level)
    {
        block_t = rdd_basic_rl_queue;
        index = qm_queue_index;
    }
    else
    {
        rdpa_rdd_sched_type_t type = RDD_SCHED_TYPE_BASIC;
        /* block index contains sched_id. map to sched type and index */
        _rdpa_rdd_shed_id2sched_type_index(qm_queue_index, &type, &index_sched);
        index = index_sched;
        block_t = (type == RDD_SCHED_TYPE_BASIC) ? rdd_basic_rl_basic_scheduler : rdd_basic_rl_complex_scheduler;
        if ((block_t > rdd_basic_rl_basic_scheduler) && (rl_rate_mode == rdpa_tm_rl_dual_rate))
            return BDMF_ERR_NORES;
    }
    if (rl_rate_mode == rdpa_tm_rl_single_rate)
    {
        /* Basic rl */
        rdd_basic_rl_cfg_t rl_cfg =
        {
            .rate = cfg->af_rate / BITS_IN_BYTE,
            .limit = cfg->burst_size,
            .residue = cfg->residue,
            .type = block_t,
            .block_index = index
        };
        if (egress_tm_is_lan_service_q(mo))
        {
            err = rdd_service_queues_basic_rate_limiter_cfg(rdpa_rc_id, &rl_cfg);
            BDMF_TRACE_DBG_OBJ(mo, "rdd_service_queues_basic_rate_limiter_cfg(%d, {%u, %u, %u})\n",
                rdpa_rc_id, rl_cfg.rate, rl_cfg.type, rl_cfg.block_index);
        }
        else
        {
            err = rdd_basic_rate_limiter_cfg(dir, rdpa_rc_id, tm_id, &rl_cfg);
            BDMF_TRACE_DBG_OBJ(mo, "rdd_basic_rate_limiter_cfg(%d, %d, {%u, %u, %u}) --> %s\n",
                dir, rdpa_rc_id, rl_cfg.rate, rl_cfg.type, rl_cfg.block_index, bdmf_strerror(err));
        }
    }
    else
    {
        /* Complex rl */
        rdd_complex_rl_cfg_t rl_cfg =
        {
            .sustain_budget = cfg->af_rate / BITS_IN_BYTE,
            .residue = cfg->residue,
            .peak_limit = cfg->burst_size,
            .peak_rate = cfg->be_rate / BITS_IN_BYTE,
            .type = block_t,
            .block_index = index
        };
        if (egress_tm_is_lan_service_q(mo))
        {
            err = rdd_service_queue_rate_limiter_cfg(rdpa_rc_id, &rl_cfg);
            BDMF_TRACE_DBG_OBJ(mo, "rdd_service_queue_rate_limiter_cfg(%d, {%u, %u, %u, %u}))\n",
                rdpa_rc_id, rl_cfg.sustain_budget, rl_cfg.peak_limit, rl_cfg.peak_rate, rl_cfg.block_index);
        }
        else
        {
            err = rdd_complex_rate_limiter_cfg(dir, rdpa_rc_id, tm_id, &rl_cfg);
            BDMF_TRACE_DBG_OBJ(mo, "rdd_complex_rate_limiter_cfg(%d, %d, {%u, %u, %u, %u}) --> %s\n",
                dir, rdpa_rc_id, rl_cfg.sustain_budget, rl_cfg.peak_limit, rl_cfg.peak_rate,
                rl_cfg.block_index, bdmf_strerror(err));
        }
    }

    return err;
}


/* Re-configure weights and DWRR mode for all blocks of a complex scheduler */
bdmf_error_t _rdpa_rdd_set_sched_weights(struct bdmf_object *mo, tm_channel_t *channel)
{
    uint8_t bbh_index = channel->channel_id;
    tm_qtm_ctl_t *qtm_ctl;
    rdpa_rdd_sched_type_t sched_type, sub_type;
    uint8_t sched_index, sub_index;
    uint32_t total_weight = 0;
    uint8_t hw_bbh_qid = 0;
    bdmf_error_t err = 0;

    if (channel->dir == rdpa_dir_us)
        hw_bbh_qid = _rdpa_channel_to_hw_bbh_qid(mo, bbh_index);
#if defined(BCM63146) || defined(BCM6813)
    else
        hw_bbh_qid = _rdpa_bbh_queue_to_hw_bbh_qid(mo, bbh_index);
#endif

    if (channel->sched_mode == complex_scheduler_full_sp)
        return BDMF_ERR_OK;

    /* Get RDD scheduler type and index */
    if (egress_tm_is_lan_service_q(mo))
    {
        sched_index = RDPA_SCHED_ID_UNASSIGNED;
        sched_type = RDD_SCHED_TYPE_COMPLEX;
    }
    else
    {
        _rdpa_rdd_shed_id2sched_type_index(channel->sched_id, &sched_type, &sched_index);
    }

    /* Go over all sub-schedulers */
    STAILQ_FOREACH(qtm_ctl, &channel->qtm_ctls, list)
    {
        if (qtm_ctl->sched_id == RDPA_SCHED_ID_UNASSIGNED)
            continue;
        total_weight += qtm_ctl->sched_weight;
    }

    STAILQ_FOREACH(qtm_ctl, &channel->qtm_ctls, list)
    {
        complex_scheduler_block_t sched_block = {};

        if (qtm_ctl->sched_id == RDPA_SCHED_ID_UNASSIGNED)
            continue;

        _rdpa_rdd_shed_id2sched_type_index(qtm_ctl->sched_id, &sub_type, &sub_index);
        sched_block.block_index = sub_index;
        sched_block.scheduler_slot_index = qtm_ctl->sched_index_in_upper;
        sched_block.quantum_number = _rdpa_rdd_calc_quantum_number(total_weight, qtm_ctl->sched_weight);
        sched_block.bs_dwrr_offset = qtm_ctl->sched_mode;
        if (sub_type == RDD_SCHED_TYPE_COMPLEX)
            sched_block.block_type = complex_scheduler_block_cs;
        else
            sched_block.block_type = complex_scheduler_block_bs;
        err = rdd_complex_scheduler_block_cfg(channel->dir, channel->channel_id, sched_index, &sched_block, channel->port_type);
        BDMF_TRACE_DBG_OBJ(mo, "rdd_complex_scheduler_block_cfg(%d, %d, {%d, %d, %d}) --> %s\n",
            channel->dir, sched_index,
            sched_block.block_index, sched_block.scheduler_slot_index, sched_block.quantum_number,
            bdmf_strerror(err));
    }

    if (!err)
    {
        complex_scheduler_cfg_t complex_scheduler_cfg =
        {
            .dwrr_offset_sir = channel->sched_mode,
            .dwrr_offset_pir = complex_scheduler_full_sp,
            .bbh_q_desc_id = bbh_index,
            .hw_bbh_qid = hw_bbh_qid,
        };
        if (channel->rl_rate_mode == rdpa_tm_rl_dual_rate)
        {
            complex_scheduler_cfg.dwrr_offset_sir = complex_scheduler_full_sp;
            complex_scheduler_cfg.dwrr_offset_pir = channel->sched_mode;
        }
        err = rdd_complex_scheduler_cfg(channel->dir, channel->channel_id, sched_index, &complex_scheduler_cfg, channel->port_type, 0);
        BDMF_TRACE_DBG_OBJ(mo, "rdd_complex_scheduler_cfg(%d, %d, %d, %d) --> %s\n",
            channel->dir, sched_index, channel->sched_mode, bbh_index, bdmf_strerror(err));
    }

    return err;
}


bdmf_boolean is_wrr_elem(struct bdmf_object *mo, rdpa_tm_rl_rate_mode rate_mode,
    int16_t sched_id, int16_t sched_mode, int elem_index)
{
    rdpa_rdd_sched_type_t sched_type;
    uint8_t sched_index;
    bdmf_boolean is_wrr = 0;

    if (egress_tm_is_lan_service_q(mo))
    {
        sched_type = RDD_SCHED_TYPE_COMPLEX;
    }
    else
    {
        if ((unsigned)sched_id > RDPA_SCHED_ID__MAX)
            return 0;

        _rdpa_rdd_shed_id2sched_type_index(sched_id, &sched_type, &sched_index);
    }

    if (sched_type == RDD_SCHED_TYPE_BASIC)
    {
        if (sched_mode == basic_scheduler_full_dwrr                             ||
            (sched_mode == basic_scheduler_2sp_6dwrr && elem_index >= 2)        ||
            (sched_mode == basic_scheduler_4sp_4dwrr && elem_index >= 4))
        {
            is_wrr = 1;
        }
    }
    else
    {
        if (sched_mode == complex_scheduler_full_dwrr                           ||
            (sched_mode == complex_scheduler_2sp_30dwrr && elem_index >= 2)     ||
            (sched_mode == complex_scheduler_4sp_28dwrr && elem_index >= 4)     ||
            (sched_mode == complex_scheduler_8sp_24dwrr && elem_index >= 8)     ||
            (sched_mode == complex_scheduler_16sp_16dwrr && elem_index >= 16))
        {
            is_wrr = 1;
        }
    }
    return is_wrr;
}

/* Reconfigure all queues. It is needed when adding new WRR queue or changing weight
 * of the existing WRR queue
 */
bdmf_error_t _rdpa_rdd_tx_queue_reconfigure_all_wrr(struct bdmf_object *mo, tm_qtm_ctl_t *qtm_ctl, uint16_t total_weight)
{
    tm_drv_priv_t *tm = bdmf_obj_data(mo);
    int i;
    bdmf_error_t err = BDMF_ERR_OK;
    for (i = 0; i < RDPA_MAX_EGRESS_QUEUES && !err; i++)
    {
        tm_queue_hash_entry_t *qentry = &qtm_ctl->hash_entry[i];
        if (is_be_queue(mo, qentry))
        {
            tm_qtm_ctl_t *sub_qtm_ctl = egress_tm_qtm_ctl_get(tm->sub_tms[qentry->queue_index], qtm_ctl->channel);
            quantum_number_t quantum_number;
            
            if (!sub_qtm_ctl)
                continue;
            quantum_number = _rdpa_rdd_calc_quantum_number(total_weight, sub_qtm_ctl->sched_weight);
            rdpa_rdd_sched_type_t type;
            uint8_t index;

            _rdpa_rdd_shed_id2sched_type_index(sub_qtm_ctl->sched_id, &type, &index);

            if (qtm_ctl->channel->dir == rdpa_dir_us)
            {
                if (type == RDD_SCHED_TYPE_BASIC)
                    rdd_ag_us_tm_basic_scheduler_table_us_quantum_number_set(index, quantum_number);
                else if (type == RDD_SCHED_TYPE_COMPLEX)
                    rdd_ag_us_tm_complex_scheduler_table_us_quantum_number_set(index, quantum_number);
            }
            else
            {
                /* In DS we either have basic or complex scheduler, but never both at the same time */
#ifdef COMPLEX_SCHEDULER_IN_DS
                if (type != RDD_SCHED_TYPE_COMPLEX)
                    return BDMF_ERR_INTERNAL;
                rdd_ag_ds_tm_complex_scheduler_table_ds_quantum_number_set(index, quantum_number);
#else
                if (type != RDD_SCHED_TYPE_BASIC)
                    return BDMF_ERR_INTERNAL;
                rdd_ag_ds_tm_basic_scheduler_table_ds_quantum_number_set(index, quantum_number);
#endif
            }
        }
        else if (qentry->rdp_queue_index >= 0 && qentry->sched_weight > 0)
        {
            if (_rdpa_rdd_tx_queue_is_aqm(qentry->rdp_queue_index))
                _rdpa_rdd_tx_queue_aqm_disable(mo, qentry->rdp_queue_index);
            err = _rdpa_rdd_tx_queue_bind(mo, qentry, total_weight);
            if (_rdpa_rdd_tx_queue_is_aqm(qentry->rdp_queue_index) && !err)
                err = _rdpa_rdd_tx_queue_aqm_enable(mo, qtm_ctl->channel, qentry->rdp_queue_index);
        }
    }
    return err;
}

bdmf_error_t rdpa_rdd_qtm_ctl_modify(struct bdmf_object *mo, tm_qtm_ctl_t *qtm_ctl,
    rdpa_tm_rl_cfg_t *cfg, int weight, int num_sp_elements, int change_rl)
{
    bdmf_error_t err = BDMF_ERR_OK;
    tm_channel_t *channel = qtm_ctl->channel;
    uint16_t total_weight = 0;

    BUG_ON(!qtm_ctl);
    if (!channel)
        BDMF_TRACE_RET_OBJ(BDMF_ERR_INTERNAL, mo, "qm_ctl->channel isn't set\n");

    /* Update weight if under complex */
    if (weight >= 0)
    {
        if (qtm_ctl->egress_tm != channel->egress_tm  &&
            qtm_ctl->sched_weight != weight)
        {
            qtm_ctl->sched_weight = weight;
            err = _rdpa_rdd_set_sched_weights(mo, qtm_ctl->channel);
            if (err)
                return err;
        }
    }

    /* Update RL.
     * It might be on qtm_ctl or channel level, depending on where scheduler is allocated
     */

    if (change_rl == 1)
    {
        if (qtm_ctl->sched_id == RDPA_SCHED_ID_UNASSIGNED)
        {
            err = _rdpa_rdd_rl_reconfigure(mo, channel->dir, 1, channel->sched_id,
                rdpa_tm_rl_single_rate, cfg, &channel->rc_id, channel->tm_id);
        }
        else
        {
            err = _rdpa_rdd_rl_reconfigure(mo, channel->dir, 1, qtm_ctl->sched_id,
                qtm_ctl->rl_rate_mode, cfg, &qtm_ctl->rc_id, qtm_ctl->tm_id);
        }
    }
    
    /* Update number of SP elements */
    if (num_sp_elements >= 0)
    {
        int16_t sched_id;
        rdpa_rdd_sched_type_t sched_type;
        uint8_t index = 0;
        int16_t *p_sched_mode;
        uint8_t dwrr_offset;

        if (egress_tm_is_lan_service_q(mo))
        {
            sched_type = RDD_SCHED_TYPE_COMPLEX;
            p_sched_mode = &qtm_ctl->sched_mode;
        }
        else
        {
            if (qtm_ctl->sched_id == RDPA_SCHED_ID_UNASSIGNED)
            {
                sched_id = channel->sched_id;
                p_sched_mode = &channel->sched_mode;
            }
            else
            {
                sched_id = qtm_ctl->sched_id;
                p_sched_mode = &qtm_ctl->sched_mode;
            }

            /* Recover index */
            _rdpa_rdd_shed_id2sched_type_index(sched_id, &sched_type, &index);
        }

        err = _rdpa_rdd_map_wrr_offset(mo, sched_type, rdpa_tm_sched_sp_wrr, num_sp_elements, &dwrr_offset);
        if (err)
            return err;

        if (dwrr_offset != *p_sched_mode)
        {
            if (sched_type == RDD_SCHED_TYPE_BASIC)
            {
                err = rdd_basic_scheduler_dwrr_offset_cfg(channel->dir, index, dwrr_offset);
                BDMF_TRACE_DBG_OBJ(mo, "rdd_basic_scheduler_dwrr_offset_cfg(%d, %d, %d) --> %s\n",
                    channel->dir, index, dwrr_offset, bdmf_strerror(err));
            }
            else
            {
                if (egress_tm_is_lan_service_q(mo))
                {
                    err = rdd_ag_service_queues_complex_scheduler_table_dwrr_offset_sir_set(complex_scheduler_full_sp);
                    err = err ? err : rdd_ag_service_queues_complex_scheduler_table_dwrr_offset_pir_set(dwrr_offset);
                }
                else if (channel->dir == rdpa_dir_ds)
                {
#if (defined(COMPLEX_SCHED_ON_BOTH_TM) || defined(COMPLEX_SCHEDULER_IN_DS))
                    err = rdd_ag_ds_tm_complex_scheduler_table_ds_dwrr_offset_sir_set(index, dwrr_offset);
                    err = err ? err : rdd_ag_ds_tm_complex_scheduler_table_ds_dwrr_offset_pir_set(index, complex_scheduler_full_sp);
#else
                    return BDMF_ERR_NOT_SUPPORTED;
#endif
                }
                else
                {
                    COMPLEX_SCHEDULER_DESCRIPTOR_STRUCT *entry;
                    entry = ((COMPLEX_SCHEDULER_DESCRIPTOR_STRUCT *)RDD_COMPLEX_SCHEDULER_TABLE_US_PTR(get_runner_idx(us_tm_runner_image))) + index;
                    RDD_COMPLEX_SCHEDULER_DESCRIPTOR_DWRR_OFFSET_SIR_WRITE(dwrr_offset, entry);
                    RDD_COMPLEX_SCHEDULER_DESCRIPTOR_DWRR_OFFSET_PIR_WRITE(complex_scheduler_full_sp, entry);
                }
                BDMF_TRACE_DBG_OBJ(mo, "rdd_complex_scheduler_dwrr_offset_cfg(%d, %d, {%u, %u}) --> %s\n",
                    channel->dir, index, dwrr_offset, complex_scheduler_full_dwrr, bdmf_strerror(err));
            }

            if (!err)
            {
                *p_sched_mode = dwrr_offset;
                total_weight = _rdpa_rdd_tx_queue_calc_total_weight(mo, qtm_ctl);
                err = _rdpa_rdd_tx_queue_reconfigure_all_wrr(mo, qtm_ctl, total_weight);
            }
        }
    }

    return err;
}


/*
 * Queue management
 */

uint16_t _rdpa_rdd_tx_queue_calc_total_weight(struct bdmf_object *mo, tm_qtm_ctl_t *qtm_ctl)
{
    tm_drv_priv_t *tm = (tm_drv_priv_t *)bdmf_obj_data(mo);
    tm_channel_t *channel = qtm_ctl->channel;
    int16_t sched_id = (qtm_ctl->sched_id != RDPA_SCHED_ID_UNASSIGNED) ? qtm_ctl->sched_id : channel->sched_id;
    int16_t sched_mode = (qtm_ctl->sched_id != RDPA_SCHED_ID_UNASSIGNED) ? qtm_ctl->sched_mode : channel->sched_mode;
    rdpa_rdd_sched_type_t sched_type;
    uint8_t sched_index;
    bdmf_boolean is_wrr_queue;
    uint16_t total_weight = 0;
    int i;

    if (egress_tm_is_lan_service_q(mo))
        sched_type = RDD_SCHED_TYPE_COMPLEX;
    else
        _rdpa_rdd_shed_id2sched_type_index(sched_id, &sched_type, &sched_index);

    if ((sched_type == RDD_SCHED_TYPE_BASIC && sched_mode == basic_scheduler_full_sp) ||
        (sched_type == RDD_SCHED_TYPE_COMPLEX && sched_mode == complex_scheduler_full_sp))
    {
        return BDMF_ERR_OK;
    }

    for (i = 0; i < RDPA_MAX_EGRESS_QUEUES; i++)
    {
        tm_queue_hash_entry_t *qentry = &qtm_ctl->hash_entry[i];
        is_wrr_queue = is_wrr_elem(mo, channel->rl_rate_mode, sched_id, sched_mode, qentry->queue_index);
        if (is_be_queue(mo, qentry))
        {
            tm_qtm_ctl_t *sub_qtm_ctl = egress_tm_qtm_ctl_get(tm->sub_tms[qentry->queue_index], qtm_ctl->channel);
            if (sub_qtm_ctl)
                total_weight += sub_qtm_ctl->sched_weight;
        }
        else if (qentry->rdp_queue_index >= 0 && is_wrr_queue)
        {
            total_weight += qentry->sched_weight;
        }
    }

    return total_weight;
}

bdmf_error_t _rdpa_rdd_tx_queue_bind(struct bdmf_object *mo, tm_queue_hash_entry_t *qentry, uint16_t total_weight)
{
    tm_qtm_ctl_t *qtm_ctl = egress_tm_hash_entry_container(qentry);
    tm_channel_t *channel = qtm_ctl->channel;
    int16_t sched_id = (qtm_ctl->sched_id != RDPA_SCHED_ID_UNASSIGNED) ? qtm_ctl->sched_id : channel->sched_id;
    tm_drv_priv_t *tm = (tm_drv_priv_t *)bdmf_obj_data(mo);

    rdpa_rdd_sched_type_t sched_type;
    uint8_t sched_index = 0;
    quantum_number_t quantum_number;
    bdmf_error_t err = BDMF_ERR_NOT_SUPPORTED;

    quantum_number = _rdpa_rdd_calc_quantum_number(total_weight, qentry->sched_weight);

    if (egress_tm_is_lan_service_q(mo))
        sched_type = RDD_SCHED_TYPE_COMPLEX;
    else
        _rdpa_rdd_shed_id2sched_type_index(sched_id, &sched_type, &sched_index);

    if (sched_type == RDD_SCHED_TYPE_BASIC)
    {
        basic_scheduler_queue_t sched_queue_cfg =
        {
            .qm_queue_index = qentry->rdp_queue_index,
            .queue_scheduler_index = (tm->upper_level_tm && (tm->mode == rdpa_tm_sched_disabled)) ? qtm_ctl->sched_index_in_upper : qentry->queue_index,
            .quantum_number = quantum_number
        };
        err = rdd_basic_scheduler_queue_cfg(channel->dir, channel->channel_id, sched_index, &sched_queue_cfg, channel->port_type);
        BDMF_TRACE_DBG_OBJ(mo, "rdd_basic_scheduler_queue_cfg(%d, %d, {%d, %d, %d}) -> %s\n",
            channel->dir, sched_index, sched_queue_cfg.qm_queue_index,
            sched_queue_cfg.queue_scheduler_index, sched_queue_cfg.quantum_number, bdmf_strerror(err));
    }
    else
    {
        complex_scheduler_block_t sched_queue_cfg =
        {
            .block_index = qentry->rdp_queue_index,
            .scheduler_slot_index = qentry->queue_index,
            .quantum_number = quantum_number,
            .block_type = complex_scheduler_block_queue,
        };

        if (egress_tm_is_lan_service_q(mo))
        {
            sched_queue_cfg.block_index -= drv_qm_get_sq_start();
            err = rdd_service_queue_scheduler_block_cfg(sched_queue_cfg.block_index, &sched_queue_cfg);
            BDMF_TRACE_DBG_OBJ(mo, "rdd_service_queue_scheduler_block_cfg({%d, %d, %d}) -> %s\n",
                sched_queue_cfg.block_index, sched_queue_cfg.scheduler_slot_index,
                sched_queue_cfg.quantum_number, bdmf_strerror(err));
        }
        else
        {
            err = rdd_complex_scheduler_block_cfg(channel->dir, channel->channel_id, sched_index, &sched_queue_cfg, channel->port_type);
            BDMF_TRACE_DBG_OBJ(mo, "rdd_complex_scheduler_block_cfg(%d, %d, {%d, %d, %d, %d}) -> %s\n",
                channel->dir, sched_index, sched_queue_cfg.block_index,
                sched_queue_cfg.scheduler_slot_index, sched_queue_cfg.quantum_number,
                sched_queue_cfg.block_type, bdmf_strerror(err));
        }
    }

    return err;
}


bdmf_error_t _rdpa_rdd_tx_queue_unbind(struct bdmf_object *mo, tm_queue_hash_entry_t *qentry)
{
    tm_qtm_ctl_t *qtm_ctl = egress_tm_hash_entry_container(qentry);
    tm_channel_t *channel = qtm_ctl->channel;
    int16_t sched_id = (qtm_ctl->sched_id != RDPA_SCHED_ID_UNASSIGNED) ? qtm_ctl->sched_id : channel->sched_id;
    rdpa_rdd_sched_type_t sched_type;
    uint8_t sched_index = 0;
    bdmf_error_t err = BDMF_ERR_NOT_SUPPORTED;

    /* clear queue counter */
    rdpa_rdd_tx_queue_stat_clear(mo, qentry);

    /* disable AQM if enabled */
    _rdpa_rdd_tx_queue_aqm_disable(mo, qentry->rdp_queue_index);

    if (egress_tm_is_lan_service_q(mo))
        sched_type = RDD_SCHED_TYPE_COMPLEX;
    else
        _rdpa_rdd_shed_id2sched_type_index(sched_id, &sched_type, &sched_index);

    if (sched_type == RDD_SCHED_TYPE_BASIC)
    {
        err = rdd_basic_scheduler_queue_remove(channel->dir, channel->channel_id, sched_index, qentry->queue_index, channel->port_type);
        BDMF_TRACE_DBG_OBJ(mo, "rdd_basic_scheduler_queue_remove(%d, %d, %d) -> %s\n",
            channel->dir, sched_index, qentry->queue_index, bdmf_strerror(err));
    }
    else
    {
        if (egress_tm_is_lan_service_q(mo))
        {
            err = rdd_service_queue_scheduler_block_remove(qentry->queue_index);
            BDMF_TRACE_DBG_OBJ(mo, "rdd_service_queue_scheduler_block_remove(%d) -> %s\n",
                qentry->queue_index, bdmf_strerror(err));
        }
        else
        {
            err = rdd_complex_scheduler_block_remove(channel->dir, channel->channel_id, sched_index, qentry->queue_index, channel->port_type);
            BDMF_TRACE_DBG_OBJ(mo, "rdd_complex_scheduler_block_remove(%d, %d, %d) -> %s\n",
                channel->dir, sched_index, qentry->queue_index, bdmf_strerror(err));
        }
    }

    return err;
}

/* Free rl index */
bdmf_error_t _rdpa_rdd_rl_free(struct bdmf_object *mo, rdpa_traffic_dir dir, bdmf_boolean is_sched_level,
    int16_t rdpa_rl_id, uint8_t tm_id, rdpa_tm_rl_rate_mode type)
{
    uint64_t *p_mask;
    int rl_high;
    uint8_t rl_mask_bit_offset;
    if (egress_tm_is_lan_service_q(mo))
    {
        if (is_sched_level)
            rdd_service_queues_basic_rate_limiter_remove(rdpa_rl_id);
        else
            rdd_service_queue_rate_limiter_remove(rdpa_rl_id);
    }
    else
    {
        if (rdpa_rl_id < 64)
        {
            rl_high = 0;
            rl_mask_bit_offset = rdpa_rl_id;
        }
        else
        {
            rl_high = 1;
            rl_mask_bit_offset = rdpa_rl_id - 64;
        }
        if (dir == rdpa_dir_us)
            p_mask = &rdd_rl_free_mask_pon[rl_high];
        else
            p_mask = &rdd_rl_free_mask_eth[tm_id][rl_high];


        if (type == rdpa_tm_rl_single_rate)
        {
            if (rl_mask_bit_offset > 63)
                 return BDMF_ERR_PARM;    
            rdd_basic_rate_limiter_remove(dir, rdpa_rl_id, tm_id);
            *p_mask |= (1ULL << rl_mask_bit_offset);
        }
        else
        {
            if (rl_mask_bit_offset > 62)
                 return BDMF_ERR_PARM;    
            rdd_complex_rate_limiter_remove(dir, rdpa_rl_id, tm_id);
            *p_mask |= (1ULL << rl_mask_bit_offset);
            *p_mask |= (1ULL << (rl_mask_bit_offset + 1));
        }
    }
     return BDMF_ERR_OK;
}
