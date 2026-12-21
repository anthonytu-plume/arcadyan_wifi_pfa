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
#include "rdpa_int.h"
#include "rdp_drv_policer.h"
#include "rdpa_policer_ex.h"
#include "rdp_drv_cnpl.h"
#include "rdd_data_structures_auto.h"
#include "rdd_ag_processing.h"
#if !defined(HW_POLICER_ONLY)
#include "rdd_ag_timer_common.h"
#endif

extern uint32_t exponent_list[EXPONENT_LIST_LEN];

static struct bdmf_object *global_policer_objects[RDPA_TM_MAX_POLICER];

#if (CHIP_VER == RDP_GEN_62)
/** flow control policers list (has no object, used to handle chnages on low\high power)
 */
rdpa_flow_control_policers_list_t global_flow_control_policers[CNPL_POLICER_FLOW_CONTROL_NUM];

void init_flow_control_policers(void)
{
    int i;
    for (i = 0; i < CNPL_POLICER_FLOW_CONTROL_NUM; i++)
    {
        global_flow_control_policers[i].valid = 0;
    }
}
#endif

#if !defined(HW_POLICER_ONLY)
static bdmf_boolean is_timer_common_waked_up;
#endif
static rdpa_tm_policer_stat_t accumulative_policer_stat[RDPA_TM_MAX_POLICER] = {};

static inline bdmf_boolean is_hw_policer(rdpa_tm_policer_cfg_t *cfg)
{
#if !defined(HW_POLICER_ONLY)
    return (cfg->type != rdpa_tm_policer_single_token_bucket);
#else
    return 1;
#endif
}

static int policer_hw_counter_clr(int policer_hw_index)
{
#if CHIP_VER < RDP_GEN_100
    return drv_cntr_counter_clr(CNTR_GROUP_POLICER, policer_hw_index);
#else
    uint64_t cntr_arr[MAX_NUM_OF_COUNTERS_PER_READ] = {};
    /* red counters*/
    drv_cnpl_counter_read(CNPL_ACC, CNPL_ACC_HW_BLOCK_ID_POLICER_COLORS, cntr_arr, 0, POLICERS_COLORS_RED_OFFSET + policer_hw_index, 1);
    /* yellow counters*/
    drv_cnpl_counter_read(CNPL_ACC, CNPL_ACC_HW_BLOCK_ID_POLICER_COLORS, cntr_arr, 0, POLICERS_COLORS_YELLOW_OFFSET + policer_hw_index, 1);
    /* green counters*/
    drv_cnpl_counter_read(CNPL_ACC, CNPL_ACC_HW_BLOCK_ID_POLICER_COLORS, cntr_arr, 0, POLICERS_COLORS_GREEN_OFFSET + policer_hw_index, 1);
#endif
    return 0;
}

static inline bdmf_boolean is_legacy_hw_policer(rdpa_tm_policer_cfg_t *cfg)
{
#if !defined(HW_POLICER_ONLY)
    return (cfg->type != rdpa_tm_policer_single_token_bucket);
#else
    return 0;
#endif
}

int policer_pre_init_ex(policer_drv_priv_t *policer)
{
    int rc = 0;
    if (drv_policer_state_get() == drv_policers_not_initiated)
    {
        drv_policer_group_init();
#if defined(HW_POLICER_ONLY)
        drv_policer_state_set(drv_policers_hybrid_mode_ready);
#else
        drv_policer_state_set(drv_policers_policers_only);
#endif
    }
    return rc;
}

int policer_post_init_ex(struct bdmf_object *mo)
{
    policer_drv_priv_t *policer = (policer_drv_priv_t *)bdmf_obj_data(mo);
    int rc = 0;
    int i;
    drv_policers_operation_mode_t policer_state;

    /* Find an empty SW index if BDMF_INDEX_UNASSIGNED */
    if (policer->index == BDMF_INDEX_UNASSIGNED)
    {
        for (i = 0; i < RDPA_TM_MAX_POLICER; i++)
        {
            if (policer_hw_index_get(i) < 0)
            {
                policer->index = i;
                break;
            }
        }
        if (policer->index == BDMF_INDEX_UNASSIGNED)
            BDMF_TRACE_RET(BDMF_ERR_PARM, "Too many policers configured! Exceeded %d allowed policers\n", RDPA_TM_MAX_POLICER);
    }
    /* Check there is no already policer with this index */
    if (policer_hw_index_get(policer->index) >= 0)
        BDMF_TRACE_RET(BDMF_ERR_ALREADY, "%s already exists\n", mo->name);

    /* Find and assign free hw index */
    for (i = RDPA_TM_MIN_POLICER_IDX; i < RDPA_TM_MAX_POLICER; i++)
    {
        if (!global_policer_objects[i])
        {
            policer->hw_index = i;
            break;
        }
    }
    /* represent a limitaton of policer operation mode */
    if (policer->hw_index >= CNPL_POLICER_FLOW_CONTROL_OFFSET)
    {
        /* check and set policer operation mode state */
        policer_state = drv_policer_state_get();
        switch (policer_state)
        {
        case drv_policers_hybrid_mode_operated:
            BDMF_TRACE_RET(BDMF_ERR_RANGE,
                           "Trying to configure policer on flow control assignment, reached the limit! %d allowed policers\n",
                           CNPL_POLICER_FLOW_CONTROL_OFFSET);
            break;

        case drv_policers_hybrid_mode_ready:
            drv_policer_state_set(drv_policers_policers_only);
            break;

        default:
            break;
        }
    }

    if ((unsigned)policer->hw_index >= RDPA_TM_MAX_POLICER)
        BDMF_TRACE_RET(BDMF_ERR_PARM, "Too many policers configured! Exceeded %d allowed policers\n", RDPA_TM_MAX_POLICER);

    /* set object name */
    snprintf(mo->name, sizeof(mo->name), "policer/index=%ld", policer->index);

    /* Set default values */
    if (policer->cfg.dei_mode == (uint8_t)RDPA_VALUE_UNASSIGNED)    
        policer->cfg.dei_mode = 0;

    if (policer->cfg.color_aware_enabled == (uint8_t)RDPA_VALUE_UNASSIGNED)
        policer->cfg.color_aware_enabled = 0;

    if (policer->cfg.rl_overhead == (int8_t)RDPA_VALUE_UNASSIGNED)
        policer->cfg.rl_overhead = 0;

    if ((rdpa_tm_policer_single_token_bucket == policer->cfg.type) &&
         ((policer->cfg.dei_mode) || (policer->cfg.color_aware_enabled)))
        return BDMF_ERR_PARM;


    rc = policer_rdd_update(mo, &policer->cfg);
    memset(&accumulative_policer_stat[policer->hw_index], 0, sizeof(rdpa_tm_policer_stat_t));

    if (rc < 0)
        return rc;

    global_policer_objects[policer->hw_index] = mo;

    return 0;
}

int _rdpa_policer_rl_overhead_cfg(bdmf_index policer_index, int8_t rl_overhead)
{
    rl_overhead += 64;

    RDD_POLICER_PARAMS_ENTRY_RL_OVERHEAD_WRITE_G(rl_overhead, RDD_POLICER_PARAMS_TABLE_ADDRESS_ARR, policer_index);

    return BDMF_ERR_OK;
}

int policer_rdd_update(struct bdmf_object *mo, rdpa_tm_policer_cfg_t *cfg)
{
    policer_drv_priv_t *policer = (policer_drv_priv_t *)bdmf_obj_data(mo);
    int rc;
    policer_cfg_t policer_cfg = {};
    policer_cfg_t old_policer_cfg = {};
    enum {
        BUCKET_0,
        BUCKET_1,
        BUCKETS_NUM
    };
    uint32_t min_burst_size[BUCKETS_NUM], max_burst_size[BUCKETS_NUM];
#if !defined(HW_POLICER_ONLY)
    uint32_t fw_policer_vec = 0;
    rdd_rl_float_t budget_float;
#endif
    if (cfg == NULL)
        return BDMF_ERR_PARM;

    if (policer->cfg.type != cfg->type)
        BDMF_TRACE_RET_OBJ(BDMF_ERR_PARM, mo, "For changing policer type you must delete and create a new one!\n");

    if (cfg->is_pps)
    {
        cfg->commited_rate = cfg->commited_rate * PPS_TO_BPS;
        cfg->committed_burst_size = cfg->committed_burst_size * POLICER_MTU_DEFAULT_VAL;
    }

    if (cfg->commited_rate < RDPA_POLICER_MIN_SR || cfg->commited_rate > RDPA_POLICER_MAX_SR)
        BDMF_TRACE_RET_OBJ(BDMF_ERR_PARM, mo, "Committed rate is invalid\n");

    drv_cnpl_policer_max_cbs_get(cfg->commited_rate, is_legacy_hw_policer(cfg), &max_burst_size[BUCKET_0]);
    drv_cnpl_policer_min_cbs_get(cfg->commited_rate, is_legacy_hw_policer(cfg), &min_burst_size[BUCKET_0]);


    /* Dual bucket - check peak burst size */
    if ((cfg->type == rdpa_tm_policer_sr_overflow_dual_token_bucket) ||
    (cfg->type == rdpa_tm_policer_tr_dual_token_bucket) ||
    (cfg->type == rdpa_tm_policer_tr_overflow_dual_token_bucket))
    {
        if ((cfg->type == rdpa_tm_policer_tr_dual_token_bucket) || (cfg->type == rdpa_tm_policer_tr_overflow_dual_token_bucket))
        {
            drv_cnpl_policer_max_cbs_get(cfg->peak_rate, is_legacy_hw_policer(cfg), &max_burst_size[BUCKET_1]);
            drv_cnpl_policer_min_cbs_get(cfg->peak_rate, is_legacy_hw_policer(cfg), &min_burst_size[BUCKET_1]);
        }
        else
        {
            max_burst_size[BUCKET_1] = max_burst_size[BUCKET_0];
            min_burst_size[BUCKET_1] = min_burst_size[BUCKET_0];
        }
        /* igor todo: add default bucket size for port rate policers */
        /* if both committed_burst_size and peak_burst_size are not defined choose maximal burst size for both to save profiles */
        if (cfg->peak_burst_size == RDPA_VALUE_UNASSIGNED)
        {
            if (cfg->type != rdpa_tm_policer_sr_overflow_dual_token_bucket)
            {
                drv_cnpl_policer_default_cbs_get(cfg->peak_rate, is_legacy_hw_policer(cfg), &cfg->peak_burst_size);
            }
            else /* single rate 2 dual buckets case: */
            {
                drv_cnpl_policer_default_cbs_get(cfg->commited_rate, is_legacy_hw_policer(cfg), &cfg->peak_burst_size);
            }
            if (cfg->committed_burst_size == RDPA_VALUE_UNASSIGNED)
            {
                drv_cnpl_policer_default_cbs_get(cfg->commited_rate, is_legacy_hw_policer(cfg), &cfg->committed_burst_size);
                if (!is_legacy_hw_policer(cfg))
                {
                    cfg->committed_burst_size = MAX(cfg->committed_burst_size, cfg->peak_burst_size);
                    cfg->peak_burst_size = cfg->committed_burst_size;
                }
            }  
        }
        if (cfg->peak_burst_size > max_burst_size[BUCKET_1])
            BDMF_TRACE_RET_OBJ(BDMF_ERR_PARM, mo, "Max. peak burst size is %dB peak_burst_size %d\n", max_burst_size[BUCKET_1], cfg->peak_burst_size);

        if (cfg->peak_burst_size < min_burst_size[BUCKET_1])
            BDMF_TRACE_RET_OBJ(BDMF_ERR_PARM, mo, "Peak burst size must be larger than %dB peak_burst_size %d\n", min_burst_size[BUCKET_1], cfg->peak_burst_size);
    }

    if (cfg->committed_burst_size == RDPA_VALUE_UNASSIGNED)
    {
        drv_cnpl_policer_default_cbs_get(cfg->commited_rate, is_legacy_hw_policer(cfg), &cfg->committed_burst_size);
    }

    if (cfg->committed_burst_size > max_burst_size[BUCKET_0])
        BDMF_TRACE_RET_OBJ(BDMF_ERR_PARM, mo, "Max. committed burst size is %uB committed_burst_size %d\n", max_burst_size[BUCKET_0], cfg->committed_burst_size);

    if (cfg->committed_burst_size < min_burst_size[BUCKET_0])
        BDMF_TRACE_RET_OBJ(BDMF_ERR_PARM, mo, "Committed burst size must be larger than %uB committed_burst_size %d\n", min_burst_size[BUCKET_0], cfg->committed_burst_size);

    policer_cfg.commited_rate = cfg->commited_rate;
    policer_cfg.committed_burst_size = cfg->committed_burst_size;
    policer_cfg.index = policer->hw_index;

    switch (cfg->type)
    {
    case rdpa_tm_policer_sr_overflow_dual_token_bucket:
        policer_cfg.is_dual = 1;
        policer_cfg.peak_burst_size = cfg->peak_burst_size;
        policer_cfg.overflow = 1;
        break;

    case rdpa_tm_policer_tr_overflow_dual_token_bucket:
        policer_cfg.is_dual = 1;
        policer_cfg.peak_rate = cfg->peak_rate;
        policer_cfg.peak_burst_size = cfg->peak_burst_size;
        policer_cfg.overflow = 1;
        break;

        break;
        
    case rdpa_tm_policer_tr_dual_token_bucket:
        policer_cfg.is_dual = 1;
        policer_cfg.peak_rate = cfg->peak_rate;
        policer_cfg.peak_burst_size = cfg->peak_burst_size;
        break;

    case rdpa_tm_policer_single_token_bucket:
        policer_cfg.is_dual = 0;
        break;

    default:
        return BDMF_ERR_PARM;
    }

    if (is_hw_policer(cfg))
    {
        old_policer_cfg.committed_burst_size = ((mo->state == bdmf_state_active) ? policer->cfg.committed_burst_size : 0);
        old_policer_cfg.peak_burst_size = ((mo->state == bdmf_state_active) ? policer->cfg.peak_burst_size : 0);
        rc = drv_cnpl_policer_set(&policer_cfg, &old_policer_cfg);
    }
    else    /* FW policer */
    {
#if !defined(HW_POLICER_ONLY)
        /* Clear counter in case there was HW policer there before */
        rc = drv_cntr_counter_clr(CNTR_GROUP_FW_POLICER, policer->hw_index);
        /* Set values in timer_common task for fw_policer */
        rc = rc ? rc : rdd_ag_timer_common_fw_policer_cbs_committed_burst_size_set(policer->hw_index, cfg->committed_burst_size);
        budget_float = rdd_rate_limiter_get_floating_point_rep(drv_policer_rate_to_alloc(cfg->commited_rate), exponent_list);
        if ((!budget_float.exponent) && (!budget_float.mantissa))
            return BDMF_ERR_PARM;
        rc = rc ? rc : rdd_ag_timer_common_fw_policer_budget_budget_mantissa_set(policer->hw_index, budget_float.mantissa);
        rc = rc ? rc : rdd_ag_timer_common_fw_policer_budget_budget_exponent_set(policer->hw_index, budget_float.exponent);
        /* In low rates (<10Mbps) need to add budget remainder for policing accuracy */
        if (cfg->commited_rate < 10000000)
        {
            rc = rc ? rc : rdd_ag_timer_common_fw_policer_budget_remainder_set(policer->hw_index,
                                                                               drv_fw_policer_budget_remainder_get(cfg->commited_rate));
        }

        /* wake up timer for periodic fw_policer task and update the vector*/
        if (!is_timer_common_waked_up)
        {
            rc = rc ? rc : common_timer_init();
            is_timer_common_waked_up = 1;
        }
        rc = rc ? rc : rdd_ag_timer_common_fw_policer_vector_get(policer->hw_index/32, &fw_policer_vec);
        fw_policer_vec = fw_policer_vec | (1 << (policer->hw_index % 32));
        rc = rc ? rc : rdd_ag_timer_common_fw_policer_vector_set(policer->hw_index/32, fw_policer_vec);
#endif
    }
    if (rc)
        BDMF_TRACE_RET_OBJ(BDMF_ERR_PARM, mo, "Failed to configure RDD policer %d, error %d\n", (int)policer->index, rc);

    rc = rdd_ag_processing_policer_params_table_dei_mode_set(policer->hw_index, cfg->dei_mode);

#if CHIP_VER >= RDP_GEN_60
    rc = rc ? rc : rdd_ag_processing_policer_params_table_color_aware_enabled_set(policer->hw_index, cfg->color_aware_enabled);
#endif    
    rc = rc ? rc : _rdpa_policer_rl_overhead_cfg(policer->hw_index, cfg->rl_overhead);
#if !defined(HW_POLICER_ONLY)
    if (cfg->type == rdpa_tm_policer_single_token_bucket)
        rc = rc ? rc : rdd_ag_processing_policer_params_table_single_bucket_set(policer->hw_index, 1);
    else
        rc = rc ? rc : rdd_ag_processing_policer_params_table_single_bucket_set(policer->hw_index, 0);
#endif
    return rc;
}

void policer_destroy_ex(struct bdmf_object *mo)
{
    int rc = 0;
    policer_drv_priv_t *policer = (policer_drv_priv_t *)bdmf_obj_data(mo);
    int max_policers = RDPA_TM_MAX_POLICER;
#if !defined(HW_POLICER_ONLY)
    uint32_t fw_policer_vec;
#endif
    policer_cfg_t policer_cfg = {};

    if ((unsigned)policer->hw_index >= max_policers || global_policer_objects[policer->hw_index] != mo)
        return;

    if (is_hw_policer(&policer->cfg))
    {
        /* Delete hw policers configuration */
        policer_cfg.index = policer->hw_index;
        policer_cfg.is_dual = (policer->cfg.type == rdpa_tm_policer_single_token_bucket) ? 0 : 1;
        policer_cfg.committed_burst_size = policer->cfg.committed_burst_size;
        policer_cfg.peak_burst_size = policer->cfg.peak_burst_size;

        rc = drv_cnpl_policer_clr(&policer_cfg);
        /* Delete the CNTR_GROUP_POLICER (green/yellow/red) */
        rc = policer_hw_counter_clr(policer->hw_index);
    }
    else
    {
#if !defined(HW_POLICER_ONLY)
        /* Set 0 in timer_common task */
        rc = rdd_ag_timer_common_fw_policer_cbs_committed_burst_size_set(policer->hw_index, 0);
        rc = rc ? rc : rdd_ag_timer_common_fw_policer_budget_budget_mantissa_set(policer->hw_index, 0);
        rc = rc ? rc : rdd_ag_timer_common_fw_policer_budget_budget_exponent_set(policer->hw_index, 0);
        rc = rc ? rc : rdd_ag_timer_common_fw_policer_budget_remainder_set(policer->hw_index, 0);
        /* update the vector*/
        rc = rc ? rc : rdd_ag_timer_common_fw_policer_vector_get(policer->hw_index/32, &fw_policer_vec);
        fw_policer_vec = fw_policer_vec & (~(1 << policer->hw_index%32));
        rc = rc ? rc : rdd_ag_timer_common_fw_policer_vector_set(policer->hw_index/32, fw_policer_vec);
        /* Clear counter */
        rc = rc ? rc : drv_cntr_counter_clr(CNTR_GROUP_FW_POLICER, policer->hw_index);
#endif
    }

    if (rc)
        BDMF_TRACE_ERR("Cannot clear Policer counter %d; err: %d\n", (int)policer->index, rc);

    global_policer_objects[policer->hw_index] = NULL;
}


int policer_attr_stat_read_ex(policer_drv_priv_t *policer, rdpa_tm_policer_stat_t *stat)
{
    int rc = 0;
    uint64_t cntr_arr[MAX_NUM_OF_COUNTERS_PER_READ] = {};

    memset(stat, 0, sizeof(rdpa_tm_policer_stat_t));

#if CHIP_VER < RDP_GEN_100
    rc = drv_cntr_counter_read(CNTR_GROUP_POLICER, policer->hw_index, cntr_arr);
    if (rc)
    {
        BDMF_TRACE_ERR("Could not read Policer counters for context %d. hw_index: %d, err: %d\n", (int)policer->index, (int)policer->hw_index, rc);
        if (rc == BDMF_ERR_PARM)
            return rc;
        memset(cntr_arr, 0, sizeof(cntr_arr));/*set read data to zero to return last known accumulative error*/
    }

    /* 3.1 green counters 0,1 */
    rdpa_common_update_cntr_results_uint32(&(stat->green.packets), &(accumulative_policer_stat[policer->hw_index].green.packets), (uint32_t)cntr_arr[0]);
    rdpa_common_update_cntr_results_uint64(&(stat->green.bytes), &(accumulative_policer_stat[policer->hw_index].green.bytes), (uint64_t)cntr_arr[1]);

    /* 3.2 yellow counters 2,3 */
    rdpa_common_update_cntr_results_uint32(&(stat->yellow.packets), &(accumulative_policer_stat[policer->hw_index].yellow.packets), (uint32_t)cntr_arr[2]);
    rdpa_common_update_cntr_results_uint64(&(stat->yellow.bytes), &(accumulative_policer_stat[policer->hw_index].yellow.bytes), (uint64_t)cntr_arr[3]);

    /* 3.3 red counters 4,5 */
    rdpa_common_update_cntr_results_uint32(&(stat->red.packets), &(accumulative_policer_stat[policer->hw_index].red.packets), (uint32_t)cntr_arr[4]);
    rdpa_common_update_cntr_results_uint64(&(stat->red.bytes), &(accumulative_policer_stat[policer->hw_index].red.bytes), (uint64_t)cntr_arr[5]);
#else

    /* red counters*/
    drv_cnpl_counter_read(CNPL_ACC, CNPL_ACC_HW_BLOCK_ID_POLICER_COLORS, cntr_arr, 0, POLICERS_COLORS_RED_OFFSET + policer->hw_index, 1);

    rdpa_common_update_cntr_results_uint32(&(stat->red.packets), &(accumulative_policer_stat[policer->hw_index].red.packets), (uint32_t)cntr_arr[0]);
    rdpa_common_update_cntr_results_uint64(&(stat->red.bytes), &(accumulative_policer_stat[policer->hw_index].red.bytes), (uint64_t)cntr_arr[1]);

    /* yellow counters*/
    drv_cnpl_counter_read(CNPL_ACC, CNPL_ACC_HW_BLOCK_ID_POLICER_COLORS, cntr_arr, 0, POLICERS_COLORS_YELLOW_OFFSET + policer->hw_index, 1);

    rdpa_common_update_cntr_results_uint32(&(stat->yellow.packets), &(accumulative_policer_stat[policer->hw_index].yellow.packets), (uint32_t)cntr_arr[0]);
    rdpa_common_update_cntr_results_uint64(&(stat->yellow.bytes), &(accumulative_policer_stat[policer->hw_index].yellow.bytes), (uint64_t)cntr_arr[1]);

    /* green counters*/
    drv_cnpl_counter_read(CNPL_ACC, CNPL_ACC_HW_BLOCK_ID_POLICER_COLORS, cntr_arr, 0, POLICERS_COLORS_GREEN_OFFSET + policer->hw_index, 1);
    rdpa_common_update_cntr_results_uint32(&(stat->green.packets), &(accumulative_policer_stat[policer->hw_index].green.packets), (uint32_t)cntr_arr[0]);
    rdpa_common_update_cntr_results_uint64(&(stat->green.bytes), &(accumulative_policer_stat[policer->hw_index].green.bytes), (uint64_t)cntr_arr[1]);

#endif
    return rc;
}
int policer_stat_clr(policer_drv_priv_t *policer)
{
    int32_t rc;

    rc = policer_hw_counter_clr(policer->hw_index);
    if (rc)
        BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "Could not clear Policer counters: %ld\n", policer->index);

    /*clear accumulative */
    /* coverity[tainted_data:SUPPRESS] */
    memset(&accumulative_policer_stat[policer->hw_index], 0, sizeof(rdpa_tm_policer_stat_t));
    
    return rc;
}

int policer_attr_stat_write_ex(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, const void *val, uint32_t size)
{
    policer_drv_priv_t *policer = (policer_drv_priv_t *)bdmf_obj_data(mo);
    int rc = 0;

    rc = policer_stat_clr(policer);

    return rc;
}

int policer_hw_index_get(bdmf_number index)
{
    int i;
    for (i = RDPA_TM_MIN_POLICER_IDX; i < RDPA_TM_MAX_POLICER; i++)
    {
       if (global_policer_objects[i])
       {
          policer_drv_priv_t *policer = (policer_drv_priv_t *)bdmf_obj_data(global_policer_objects[i]);

          if (policer->index == index)
             return policer->hw_index;
       }
    }
    return BDMF_ERR_PARM;
}

int policer_sw_key_get(bdmf_number hw_index, bdmf_number *key)
{
    if (global_policer_objects[hw_index])
    {
        policer_drv_priv_t *policer = (policer_drv_priv_t *)bdmf_obj_data(global_policer_objects[hw_index]);
        *key = policer->index;
        return BDMF_ERR_OK;
    }
    return BDMF_ERR_PARM;
}

int rdpa_policer_get_ex(const bdmf_number _key_, bdmf_object_handle *_obj_)
{
    int hw_index = policer_hw_index_get(_key_);
    return rdpa_obj_get(global_policer_objects, RDPA_TM_MAX_POLICER, hw_index, _obj_);
}

#if (CHIP_VER == RDP_GEN_62)
/* After changing UBUS rate dynamically, all policers objects should be reconfigured */
int rdpa_policer_reconfigure_object(void)
{
    int rc = 0, i;
    for (i = RDPA_TM_MIN_POLICER_IDX; i < RDPA_TM_MAX_POLICER; i++)
    {
       if (global_policer_objects[i])
       {
            policer_drv_priv_t *policer = (policer_drv_priv_t *)bdmf_obj_data(global_policer_objects[i]);

            rc = policer_rdd_update(global_policer_objects[i], &policer->cfg);
            if (rc < 0)
                return rc;
       }
    }

    for (i = 0; i < CNPL_POLICER_FLOW_CONTROL_NUM; i++)
    {
        if (global_flow_control_policers[i].valid)
        {
            drv_cnpl_flow_control_policer_set(&global_flow_control_policers[i].policer_cfg, global_flow_control_policers[i].exist_committed_burst_size);
        }
    }
    return BDMF_ERR_OK;
}
#endif
