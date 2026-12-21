/*
    <:copyright-BRCM:2015:DUAL/GPL:standard
    
       Copyright (c) 2015 Broadcom 
       All Rights Reserved
    
    Unless you and Broadcom execute a separate written software license
    agreement governing use of this software, this software is licensed
    to you under the terms of the GNU General Public License version 2
    (the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
    with the following added to such license:
    
       As a special exception, the copyright holders of this software give
       you permission to link this software with independent modules, and
       to copy and distribute the resulting executable under terms of your
       choice, provided that you also meet, for each linked independent
       module, the terms and conditions of the license of that module.
       An independent module is a module which is not derived from this
       software.  The special exception does not apply to any modifications
       of the software.
    
    Not withstanding the above, under no circumstances may you combine
    this software in any way with any other Broadcom software provided
    under a license other than the GPL, without Broadcom's express prior
    written consent.
    
    :>
*/

#include "rdp_drv_dis_reor.h"
#include "rdp_platform.h"
#include "hw_defs.h"
#include "rdd_platform.h"

extern dsptchr_config dsptchr_cfg;
extern uint8_t valid_rnr_core[NUM_OF_PROCESSING_RUNNERS + NUM_OF_TM_RUNNERS];

void drv_dispatcher_reorder_viq_init(uint8_t dsptchr_index, dsptchr_config *cfg, dsptchr_cngs_params *ingress_congs_init,
    dsptchr_cngs_params *egress_congs_init, uint8_t bb_id, uint32_t target_address, dsptchr_wakeup_crdt_t wakeup_crdt,
    bdmf_boolean dest, uint8_t viq_num, uint8_t guaranteed_limit,
    uint16_t common_max_limit, bdmf_boolean is_bbh_queue, runner_task_group_idx_e rnr_group_idx, int32_t *num_of_viqs)
{
    cfg->dsptchr_viq_list[dsptchr_index][viq_num].bb_id = bb_id;
    if (is_bbh_queue)
    {
        cfg->dsptchr_viq_list[dsptchr_index][viq_num].bbh_target_address = ((1 << viq_num) << 7) | target_address;
    }
    else
    {
        cfg->dsptchr_viq_list[dsptchr_index][viq_num].bbh_target_address = target_address;
    }

    cfg->dsptchr_viq_list[dsptchr_index][viq_num].wakeup_crdt = wakeup_crdt;
    cfg->dsptchr_viq_list[dsptchr_index][viq_num].queue_dest = dest; /* 0-disp, 1-reor */
    cfg->dsptchr_viq_list[dsptchr_index][viq_num].common_max_limit = common_max_limit;
    cfg->dsptchr_viq_list[dsptchr_index][viq_num].guaranteed_max_limit = guaranteed_limit;
    cfg->rnr_group_idx[dsptchr_index][viq_num] = rnr_group_idx;

    memcpy(&(cfg->dsptchr_viq_list[dsptchr_index][viq_num].ingress_cngs), ingress_congs_init, sizeof(dsptchr_cngs_params));
    memcpy(&(cfg->dsptchr_viq_list[dsptchr_index][viq_num].egress_cngs), egress_congs_init, sizeof(dsptchr_cngs_params));
    cfg->total_viq_guaranteed_buf[dsptchr_index] += guaranteed_limit;
    num_of_viqs[dsptchr_index]++;
}

/* 
    main init, get veiq list, and configure all viq's and registers
*/
int dispatcher_reorder_init(int dsptchr_index, int num_viqs)
{ 
    dsptchr_reorder_cfg_dsptchr_reordr_cfg dsptchr_reordr_cfg = {};
    bdmf_error_t rc = BDMF_ERR_OK;
    int i;

    dsptchr_cfg.fll_entry[dsptchr_index].count = num_viqs;
    dsptchr_cfg.fll_entry[dsptchr_index].head = num_viqs;
    dsptchr_cfg.fll_entry[dsptchr_index].tail = (DIS_REOR_LINKED_LIST_BUFFER_NUM - 1);
    dsptchr_cfg.fll_entry[dsptchr_index].bfin = DIS_REOR_LINKED_LIST_BUFFER_NUM - num_viqs;
    dsptchr_cfg.fll_entry[dsptchr_index].minbuf = DIS_REOR_LINKED_LIST_BUFFER_NUM;
    dsptchr_cfg.total_viq_guaranteed_buf[dsptchr_index] = 0;

    dsptchr_cfg.cngs_params.frst_lvl = DIS_REOR_LINKED_LIST_BUFFER_NUM - 1;
    dsptchr_cfg.cngs_params.scnd_lvl = DIS_REOR_LINKED_LIST_BUFFER_NUM - 1;
    dsptchr_cfg.cngs_params.hyst_thrs = 16;

    /* configures the threshold to be higher than the number of buffers that are common and therefore guaranteed.*/
    /* but low numbers, becuase we dont expect that too many packets will be accumulated inside the disp */
    dsptchr_cfg.glbl_congs_init.frst_lvl = DSPTCHR_FLL_1ST_LVL;
    dsptchr_cfg.glbl_congs_init.scnd_lvl = DSPTCHR_FLL_2ND_LVL;
    dsptchr_cfg.glbl_congs_init.hyst_thrs = DSPTCHR_FLL_HYST;

    dsptchr_cfg.disp_num_of_credits = 8;
    dsptchr_cfg.dsptcher_reordr_top_intr_ctrl_0_isr.fll_return_buf = 1;
    dsptchr_cfg.dsptcher_reordr_top_intr_ctrl_0_isr.fll_cnt_drp = 1;
    dsptchr_cfg.dsptcher_reordr_top_intr_ctrl_0_isr.unknwn_msg = 1;
    dsptchr_cfg.dsptcher_reordr_top_intr_ctrl_0_isr.fll_overflow = 1;
    dsptchr_cfg.dsptcher_reordr_top_intr_ctrl_0_isr.fll_neg = 1;
    dsptchr_cfg.dsptcher_reordr_top_intr_ctrl_0_isr.reordr_empty_viq = 1;

    drv_dispatcher_cmn_init(&dsptchr_cfg, IMAGE_0_DIRECT_PROCESSING_PD_TABLE_ADDRESS, 0);

    for (i = 0; i < num_viqs; i++)
    {
        drv_dispatcher_chan_viq_cfg_set(dsptchr_index, i, &dsptchr_cfg, 0);
    }

    dsptchr_cfg.pools_limits[dsptchr_index].grnted_pool_lmt = dsptchr_cfg.total_viq_guaranteed_buf[dsptchr_index];
    dsptchr_cfg.pools_limits[dsptchr_index].grnted_pool_size = dsptchr_cfg.total_viq_guaranteed_buf[dsptchr_index];
    dsptchr_cfg.pools_limits[dsptchr_index].cmn_pool_lmt = DSPTCHR_CONG_PARAM_GLOBAL - dsptchr_cfg.total_viq_guaranteed_buf[dsptchr_index] - num_viqs;
    dsptchr_cfg.pools_limits[dsptchr_index].cmn_pool_size = DSPTCHR_CONG_PARAM_GLOBAL - dsptchr_cfg.total_viq_guaranteed_buf[dsptchr_index] - num_viqs;

    rc = ag_drv_dsptchr_congestion_congestn_thrshld_act_set(dsptchr_index, DSPTCHR_ACTION_SEND_TO_FW_TO_ALL_VIQS, DSPTCHR_ACTION_SEND_TO_FW_TO_ALL_VIQS, DSPTCHR_ACTION_SEND_TO_FC_ALL_VIQS);
    BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: dispatcher_init failed. dispatcher index: %d\n", dsptchr_index);

    rc =  ag_drv_dsptchr_congestion_total_egrs_congstn_2nd_set(dsptchr_index, DSPTCHR_TOTAL_EGR_2ND_THRD, DSPTCHR_TOTAL_EGR_2ND_HYST);
    BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: dispatcher_init failed. dispatcher index: %d\n", dsptchr_index);
    
    rc =  ag_drv_dsptchr_congestion_glbl_congstn_2nd_set(dsptchr_index, DSPTCHR_GLOBAL_2ND_THRD, DSPTCHR_GLOBAL_2ND_HYST);
    BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: dispatcher_init failed. dispatcher index: %d\n", dsptchr_index);
    
    rc = ag_drv_dsptchr_congestion_total_egrs_congstn_set(dsptchr_index, dsptchr_index, &dsptchr_cfg.cngs_params);
    BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: dispatcher_init failed. dispatcher index: %d\n", dsptchr_index);

    rc = ag_drv_dsptchr_glbl_cngs_params_set(dsptchr_index, &dsptchr_cfg.glbl_congs_init);
    BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: dispatcher_init failed. dispatcher index: %d\n", dsptchr_index);

    rc = ag_drv_dsptchr_fll_entry_set(dsptchr_index, &dsptchr_cfg.fll_entry[dsptchr_index]);
    BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: dispatcher_init failed. dispatcher index: %d\n", dsptchr_index);
    
    rc = ag_drv_dsptchr_wakeup_control_wkup_thrshld_set(dsptchr_index, dsptchr_cfg.disp_num_of_credits);
    BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: dispatcher_init failed. dispatcher index: %d\n", dsptchr_index);

    rc = ag_drv_dsptchr_dsptcher_reordr_top_intr_ctrl_0_isr_set(dsptchr_index, &dsptchr_cfg.dsptcher_reordr_top_intr_ctrl_0_isr);
    BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: dispatcher_init failed. dispatcher index: %d\n", dsptchr_index);

    rc = ag_drv_dsptchr_pools_limits_set(dsptchr_index, &dsptchr_cfg.pools_limits[dsptchr_index]);
    BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: dispatcher_init failed. dispatcher index: %d\n", dsptchr_index);

    rc = ag_drv_dsptchr_reorder_cfg_dsptchr_reordr_cfg_get(dsptchr_index, &dsptchr_reordr_cfg);
    dsptchr_reordr_cfg.chn_mode = 0;
    dsptchr_reordr_cfg.disp_enable = 1;
    dsptchr_reordr_cfg.per_q_egrs_congst_en = 0;
    dsptchr_reordr_cfg.auto_init_en = 1;
    dsptchr_reordr_cfg.dsp_id = 0;
    dsptchr_reordr_cfg.dsp_half = 0;
    dsptchr_reordr_cfg.dsp_num = dsptchr_index;

    /* auto_init_size:
        FLL_LEN==2048 -> 0 
        FLL_LEN==256  -> 1 
        FLL_LEN==512  -> 2
        FLL_LEN==1024 -> 3
    */
    dsptchr_reordr_cfg.auto_init_size = 0;

    rc = rc ? rc : ag_drv_dsptchr_reorder_cfg_dsptchr_reordr_cfg_set(dsptchr_index, &dsptchr_reordr_cfg);
    return rc;
}

bdmf_error_t drv_dispatcher_cmn_init(dsptchr_config* cfg, uint16_t pd_base_addr, uint16_t pd_offset_addr)
{
    bdmf_error_t rc = BDMF_ERR_OK;
    uint8_t index;
    dsptchr_cmn_task_arb_reord_reord_chn_cfg_chn_mode task_arb_reord_reord_chn_cfg_chn_mode = {};
    dsptchr_cmn_task_arb_reord_task_arb_queue_mapping_rg_prof_sel task_arb_reord_task_arb_queue_mapping_rg_prof_sel;

    rc = ag_drv_dsptchr_cmn_task_arb_reord_reord_cfg_reord_cfg_set(0, 0);
    BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: dispatcher_init failed. cmn dispatcher index: %d\n", 0);

    /* use profile 0 for processing */
    rc = ag_drv_dsptchr_cmn_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof_add_set(0, DISPATCHER_GROUP_PROCESSING, pd_base_addr >> 3, pd_offset_addr >> 3);
    BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: dispatcher_init failed. cmn dispatcher index: %d\n", 0);

      for (index = 0; index < 16; index++)
    {
        dsptchr_cmn_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof mapping_pd_rnr_prof;

        mapping_pd_rnr_prof.rnr_prof_0_1 = DISPATCHER_GROUP_PROCESSING;
        mapping_pd_rnr_prof.rnr_prof_1_1 = DISPATCHER_GROUP_PROCESSING;
        mapping_pd_rnr_prof.rnr_prof_2_1 = DISPATCHER_GROUP_PROCESSING;
        mapping_pd_rnr_prof.rnr_prof_3_1 = DISPATCHER_GROUP_PROCESSING;
        mapping_pd_rnr_prof.rnr_prof_0_2 = DISPATCHER_GROUP_PROCESSING;
        mapping_pd_rnr_prof.rnr_prof_1_2 = DISPATCHER_GROUP_PROCESSING;
        mapping_pd_rnr_prof.rnr_prof_2_2 = DISPATCHER_GROUP_PROCESSING;
        mapping_pd_rnr_prof.rnr_prof_3_2 = DISPATCHER_GROUP_PROCESSING; 

        rc = ag_drv_dsptchr_cmn_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof_set(0, index, &mapping_pd_rnr_prof);
        BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: dispatcher_init failed. cmn dispatcher index: %d ; reg_idx = %d\n", 0, index);
    }

    /* profile select 0/1. profile per runner group */
    task_arb_reord_task_arb_queue_mapping_rg_prof_sel.rnr_g_sel0 = 0;
    task_arb_reord_task_arb_queue_mapping_rg_prof_sel.rnr_g_sel2 = 0;
    task_arb_reord_task_arb_queue_mapping_rg_prof_sel.rnr_g_sel4 = 0;
    task_arb_reord_task_arb_queue_mapping_rg_prof_sel.rnr_g_sel6 = 0;
    task_arb_reord_task_arb_queue_mapping_rg_prof_sel.rnr_g_sel1 = 0;
    task_arb_reord_task_arb_queue_mapping_rg_prof_sel.rnr_g_sel3 = 0;
    task_arb_reord_task_arb_queue_mapping_rg_prof_sel.rnr_g_sel5 = 0;
    task_arb_reord_task_arb_queue_mapping_rg_prof_sel.rnr_g_sel7 = 0;

    ag_drv_dsptchr_cmn_task_arb_reord_task_arb_queue_mapping_rg_prof_sel_set(0, &task_arb_reord_task_arb_queue_mapping_rg_prof_sel);

    
    uint16_t rnr_bb_id = BB_ID_CORE0_RUNNER0_HALF0_ID;
    uint32_t mask;

    rc = ag_drv_dsptchr_cmn_task_arb_reord_task_arb_mask_msk_tsk_1023_0_get(0, DISPATCHER_GROUP_PROCESSING * 32 + (31 - rnr_bb_id/2), &mask);
    mask |= 1 << (16 * (rnr_bb_id % 2)); /* Tasks 0 is used as cpu_rx task */
    rc = ag_drv_dsptchr_cmn_task_arb_reord_task_arb_mask_msk_tsk_1023_0_set(0, DISPATCHER_GROUP_PROCESSING * 32 + (31 - rnr_bb_id/2), mask);
    BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: dispatcher_init failed. cmn dispatcher index: %d\n", 0);
    

    /* TODO task arb: set RR priority mode in dispatcher*/
    rc = ag_drv_dsptchr_cmn_task_arb_reord_task_arb_load_balancing_lb_cfg_set(0, 0, 0); 
    BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: dispatcher_init failed. cmn dispatcher index: %d\n", 0);

    rc = ag_drv_dsptchr_cmn_task_arb_reord_reord_chn_cfg_chn_mode_get(0, &task_arb_reord_reord_chn_cfg_chn_mode);
    BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: dispatcher_init failed. cmn dispatcher index: %d\n", 0);
    task_arb_reord_reord_chn_cfg_chn_mode.chn_crdt_init = 1;
    rc = ag_drv_dsptchr_cmn_task_arb_reord_reord_chn_cfg_chn_mode_set(0, &task_arb_reord_reord_chn_cfg_chn_mode);
    BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: dispatcher_init failed. cmn dispatcher index: %d\n", 0);

    return BDMF_ERR_OK;
}

bdmf_error_t drv_dispatcher_chan_viq_cfg_set(int dsptchr_chan_index, uint8_t viq_index, dsptchr_config* my_dsptchr_cfg, bdmf_boolean reset)
{
    bdmf_error_t rc = BDMF_ERR_OK;

    assert(viq_index < my_dsptchr_cfg->fll_entry[dsptchr_chan_index].count);

    /* update dispatcher channel with viq_index */
    {
        uint32_t viq_mask;

        rc = ag_drv_dsptchr_reorder_cfg_vq_en_get(dsptchr_chan_index, &viq_mask);
        if (reset)
        {
            viq_mask &= ~(1 << viq_index);
        }
        else
        {
            viq_mask |= (1 << viq_index);
        }

        rc = rc ? rc : ag_drv_dsptchr_reorder_cfg_vq_en_set(dsptchr_chan_index, viq_mask);
    }

    /* update relevant rnr_group_idx with viq_index */
    if (my_dsptchr_cfg->rnr_group_idx[dsptchr_chan_index][viq_index] != RUNNER_TASK_GROUP_NONE)
    {
        uint16_t viq_mask;

        rc = rc ? rc : ag_drv_dsptchr_mask_msk_q_get(dsptchr_chan_index, my_dsptchr_cfg->rnr_group_idx[dsptchr_chan_index][viq_index], &viq_mask);
        if (reset)
            viq_mask &= ~(1 << viq_index);
        else
            viq_mask |= (1 << viq_index);

        rc = rc ? rc : ag_drv_dsptchr_mask_msk_q_set(dsptchr_chan_index, my_dsptchr_cfg->rnr_group_idx[dsptchr_chan_index][viq_index], viq_mask);
    }

    if (my_dsptchr_cfg->dsptchr_viq_list[dsptchr_chan_index][viq_index].wakeup_crdt == dsptchr_wakeup_crdt_on_request)
    {
        dsptchr_wakeup_control_wkup_crdt req;
        if (viq_index >=0 && viq_index < 9)
        {
            ag_drv_dsptchr_wakeup_control_wkup_crdt_get(dsptchr_chan_index, &req);
            switch (viq_index)
            {
                case 0: req.q0 = 0; break;
                case 1: req.q1 = 0; break;
                case 2: req.q2 = 0; break;
                case 3: req.q3 = 0; break;
                case 4: req.q4 = 0; break;
                case 5: req.q5 = 0; break;
                case 6: req.q6 = 0; break;
                case 7: req.q7 = 0; break;
                case 8: req.q8 = 0; break;
            }
            ag_drv_dsptchr_wakeup_control_wkup_crdt_set(dsptchr_chan_index, &req);
        }
    }

    rc = rc ? rc: ag_drv_dsptchr_mask_dly_q_set(dsptchr_chan_index, viq_index, reset ? 0 : 1);

    /* remaining per viq config */
    rc = rc ? rc : ag_drv_dsptchr_cngs_params_set(dsptchr_chan_index, viq_index, &(my_dsptchr_cfg->dsptchr_viq_list[dsptchr_chan_index][viq_index].ingress_cngs));
    rc = rc ? rc: ag_drv_dsptchr_congestion_egrs_congstn_set(dsptchr_chan_index, viq_index, &(my_dsptchr_cfg->dsptchr_viq_list[dsptchr_chan_index][viq_index].egress_cngs));
    rc = rc ? rc: ag_drv_dsptchr_queue_mapping_crdt_cfg_set(dsptchr_chan_index, viq_index, my_dsptchr_cfg->dsptchr_viq_list[dsptchr_chan_index][viq_index].bb_id, my_dsptchr_cfg->dsptchr_viq_list[dsptchr_chan_index][viq_index].bbh_target_address);
    rc = rc ? rc: ag_drv_dsptchr_queue_mapping_q_dest_set(dsptchr_chan_index, viq_index, my_dsptchr_cfg->dsptchr_viq_list[dsptchr_chan_index][viq_index].queue_dest);
    rc = rc ? rc: ag_drv_dsptchr_q_limits_params_set(dsptchr_chan_index, viq_index, my_dsptchr_cfg->dsptchr_viq_list[dsptchr_chan_index][viq_index].common_max_limit, 
                                            my_dsptchr_cfg->dsptchr_viq_list[dsptchr_chan_index][viq_index].guaranteed_max_limit);
    rc = rc ? rc: ag_drv_dsptchr_qdes_head_set(dsptchr_chan_index, viq_index, viq_index);
    rc = rc ? rc: ag_drv_dsptchr_qdes_tail_set(dsptchr_chan_index, viq_index, viq_index);
    rc = rc ? rc: ag_drv_dsptchr_qdes_reg_q_head_set(dsptchr_chan_index, viq_index, viq_index);

    rc = rc ? rc: ag_drv_dsptchr_congestion_ingrs_congstn_2nd_set(dsptchr_chan_index, viq_index, 1900, 10);
    rc = rc ? rc:  ag_drv_dsptchr_congestion_egrs_congstn_2nd_set(dsptchr_chan_index, viq_index, 2000, 10);


    return rc;
}

