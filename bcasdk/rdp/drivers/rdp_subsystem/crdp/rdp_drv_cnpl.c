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

#include "rdp_subsystem_common.h"
#include "rdp_drv_cnpl.h"
#include "rdp_common.h"
#include "rdd_defs.h"
#include "XRDP_AG.h"
#include "rdp_drv_cntr.h"
#include "rdp_drv_xpm.h"
#include "xrdp_drv_cnpl_ag.h"
#include "bdmf_dev.h"


#define OVER_FLOW_FIFO_THR 64
#define MAX_CNPL_COUNTERS_PER_GROUP 513 /* bigger then CNTR_GROUP_TCAM_DEF */

static bdmf_error_t drv_cnpl_counter_cfg_set_all(cnpl_block_e block_id, uint8_t cnpl_id, uint32_t cnt_loc_profile, const cnpl_counter_cfg *counter_cfg);
static bdmf_error_t drv_cnpl_counters_configurations_cn_glb_ctrl_set_all(cnpl_block_e block_id, uint8_t cnpl_id, uint8_t mode);
static bdmf_error_t drv_cnpl_counter_cfg_get_all(cnpl_block_e block_id, uint8_t cnpl_id, uint32_t cnt_loc_profile, cnpl_counter_cfg *counter_cfg);
static bdmf_error_t drv_cnpl_sw_if_sw_ovflw_f_thr_set_all(cnpl_block_e block_id, uint8_t cnpl_id, uint8_t val);
static bdmfmon_handle_t __attribute__((unused)) drv_cnpl_cli_init_all(cnpl_block_e block_id, bdmfmon_handle_t root_dir);
static bdmf_error_t drv_cnpl_misc_arb_prm_get_all(cnpl_block_e block_id, uint8_t cnpl_id, uint8_t *sw_prio, uint8_t *mem_addr_bit_sel);
static bdmf_error_t drv_cnpl_misc_arb_prm_set_all(cnpl_block_e block_id, uint8_t cnpl_id, uint8_t sw_prio, uint8_t mem_addr_bit_sel);
static bdmf_error_t drv_cnpl_misc_col_awr_en_set_all(cnpl_block_e block_id, uint8_t cnpl_id, bdmf_boolean en);
static bdmf_error_t drv_cnpl_main_memory_main_data_set_all(cnpl_block_e block_id, uint8_t cnpl_id, uint32_t mem_idx, uint32_t data);
static __attribute__((unused)) bdmf_error_t  drv_cnpl_sw_if_sw_ovflw_f_pop_get_all(cnpl_block_e block_id, uint8_t cnpl_id, uint32_t *rd);
static __attribute__((unused)) bdmf_error_t  drv_cnpl_sw_if_sw_cnt_rd_get_all(cnpl_block_e block_id, uint8_t cnpl_id, uint32_t rd_idx, uint32_t *rd);
static bdmf_error_t drv_cnpl_sw_if_sw_cmd_h_set_all(cnpl_block_e block_id, uint8_t cnpl_id, uint32_t val);
static __attribute__((unused)) bdmf_error_t  drv_cnpl_sw_stat_get_all(cnpl_block_e block_id, uint8_t cnpl_id, cnpl_sw_stat *sw_stat);
static __attribute__((unused)) bdmf_error_t  drv_cnpl_misc_mem_init_set_all(cnpl_block_e block_id, uint8_t cnpl_id, bdmf_boolean main_init, bdmf_boolean plc_prof_sel_init, bdmf_boolean plc_profiles_init);
static __attribute__((unused)) bdmf_error_t  drv_cnpl_misc_mem_init_get_all(cnpl_block_e block_id, uint8_t cnpl_id, bdmf_boolean *main_init, bdmf_boolean *plc_prof_sel_init, bdmf_boolean *plc_profiles_init);

/* -----------------------------------*/
/* auto generated functions per block */
/* -----------------------------------*/

static bdmf_error_t drv_cnpl_counter_cfg_set_all(cnpl_block_e block_id, uint8_t cnpl_id, uint32_t cnt_loc_profile, const cnpl_counter_cfg *counter_cfg)
{
    switch(block_id)
    {
        case CNPL_ACC:
            return ag_drv_cnpl_counter_cfg_set(cnpl_id, cnt_loc_profile, (cnpl_counter_cfg *)counter_cfg);
#if CHIP_VER < RDP_GEN_101
        case CNPL_ING:
            return ag_drv_crdp_ing_cnpl_counter_cfg_set(cnpl_id, cnt_loc_profile, (crdp_ing_cnpl_counter_cfg *)counter_cfg);
#endif
        case CNPL_EGR:
            return ag_drv_crdp_egr_cnpl_counter_cfg_set(cnpl_id, cnt_loc_profile, (crdp_egr_cnpl_counter_cfg *)counter_cfg);
        case CNPL_DS_CMN:
            return ag_drv_crdp_ds_cmn_cnpl_counter_cfg_set(cnpl_id, cnt_loc_profile, (crdp_ds_cmn_cnpl_counter_cfg *)counter_cfg);
        default:
            return BDMF_ERR_PARM;
    }
}

static bdmf_error_t drv_cnpl_counters_configurations_cn_glb_ctrl_set_all(cnpl_block_e block_id, uint8_t cnpl_id, uint8_t mode)
{
    switch(block_id)
    {
        case CNPL_ACC:
            return ag_drv_cnpl_counters_configurations_cn_glb_ctrl_set(cnpl_id, mode);
#if CHIP_VER < RDP_GEN_101
        case CNPL_ING:
            return ag_drv_crdp_ing_cnpl_counters_configurations_cn_glb_ctrl_set(cnpl_id, mode);
#endif
        case CNPL_EGR:
            return ag_drv_crdp_egr_cnpl_counters_configurations_cn_glb_ctrl_set(cnpl_id, mode);
        case CNPL_DS_CMN:
            return ag_drv_crdp_ds_cmn_cnpl_counters_configurations_cn_glb_ctrl_set(cnpl_id, mode);
        default:
            return BDMF_ERR_PARM;
    }
}

static bdmf_error_t drv_cnpl_counter_cfg_get_all(cnpl_block_e block_id, uint8_t cnpl_id, uint32_t cnt_loc_profile, cnpl_counter_cfg *counter_cfg)
{
    switch(block_id)
    {
        case CNPL_ACC:
            return ag_drv_cnpl_counter_cfg_get(cnpl_id, cnt_loc_profile, (cnpl_counter_cfg *)counter_cfg);
#if CHIP_VER < RDP_GEN_101
        case CNPL_ING:
            return ag_drv_crdp_ing_cnpl_counter_cfg_get(cnpl_id, cnt_loc_profile, (crdp_ing_cnpl_counter_cfg *)counter_cfg);
#endif
        case CNPL_EGR:
            return ag_drv_crdp_egr_cnpl_counter_cfg_get(cnpl_id, cnt_loc_profile, (crdp_egr_cnpl_counter_cfg *)counter_cfg);
        case CNPL_DS_CMN:
            return ag_drv_crdp_ds_cmn_cnpl_counter_cfg_get(cnpl_id, cnt_loc_profile, (crdp_ds_cmn_cnpl_counter_cfg *)counter_cfg);
        default:
            return BDMF_ERR_PARM;
    }
}

static bdmf_error_t drv_cnpl_sw_if_sw_ovflw_f_thr_set_all(cnpl_block_e block_id, uint8_t cnpl_id, uint8_t val)
{
    switch(block_id)
    {
        case CNPL_ACC:
            return ag_drv_cnpl_sw_if_sw_ovflw_f_thr_set(cnpl_id, val);
#if CHIP_VER < RDP_GEN_101
        case CNPL_ING:
            return ag_drv_crdp_ing_cnpl_sw_if_sw_ovflw_f_thr_set(cnpl_id, val);
#endif
        case CNPL_EGR:
            return ag_drv_crdp_egr_cnpl_sw_if_sw_ovflw_f_thr_set(cnpl_id, val);
        case CNPL_DS_CMN:
            return ag_drv_crdp_ds_cmn_cnpl_sw_if_sw_ovflw_f_thr_set(cnpl_id, val);
        default:
            return BDMF_ERR_PARM;
    }    
}

static bdmfmon_handle_t __attribute__((unused)) drv_cnpl_cli_init_all(cnpl_block_e block_id, bdmfmon_handle_t root_dir)
{
    switch(block_id)
    {
        case CNPL_ACC:
            return ag_drv_cnpl_cli_init(root_dir);
#if CHIP_VER < RDP_GEN_101
        case CNPL_ING:
            return ag_drv_crdp_ing_cnpl_cli_init(root_dir);
#endif
        case CNPL_EGR:
            return ag_drv_crdp_egr_cnpl_cli_init(root_dir);
        case CNPL_DS_CMN:
            return ag_drv_crdp_ds_cmn_cnpl_cli_init(root_dir);
        default:
            return NULL;
    }        
}

static bdmf_error_t drv_cnpl_misc_arb_prm_get_all(cnpl_block_e block_id, uint8_t cnpl_id, uint8_t *sw_prio, uint8_t *mem_addr_bit_sel)
{
    switch(block_id)
    {
        case CNPL_ACC:
            return ag_drv_cnpl_misc_arb_prm_get(cnpl_id, sw_prio, mem_addr_bit_sel);
#if CHIP_VER < RDP_GEN_101
        case CNPL_ING:
            return ag_drv_crdp_ing_cnpl_misc_arb_prm_get(cnpl_id, sw_prio, mem_addr_bit_sel);
#endif
        case CNPL_EGR:
            return ag_drv_crdp_egr_cnpl_misc_arb_prm_get(cnpl_id, sw_prio, mem_addr_bit_sel);
        case CNPL_DS_CMN:
            return ag_drv_crdp_ds_cmn_cnpl_misc_arb_prm_get(cnpl_id, sw_prio, mem_addr_bit_sel);
        default:
            return BDMF_ERR_PARM;
    }       
}

static bdmf_error_t drv_cnpl_misc_arb_prm_set_all(cnpl_block_e block_id, uint8_t cnpl_id, uint8_t sw_prio, uint8_t mem_addr_bit_sel)
{
    switch(block_id)
    {
        case CNPL_ACC:
            return ag_drv_cnpl_misc_arb_prm_set(cnpl_id, sw_prio, mem_addr_bit_sel);
#if CHIP_VER < RDP_GEN_101
        case CNPL_ING:
            return ag_drv_crdp_ing_cnpl_misc_arb_prm_set(cnpl_id, sw_prio, mem_addr_bit_sel);
#endif
        case CNPL_EGR:
            return ag_drv_crdp_egr_cnpl_misc_arb_prm_set(cnpl_id, sw_prio, mem_addr_bit_sel);
        case CNPL_DS_CMN:
            return ag_drv_crdp_ds_cmn_cnpl_misc_arb_prm_set(cnpl_id, sw_prio, mem_addr_bit_sel);
        default:
            return BDMF_ERR_PARM;
    }       
}

static bdmf_error_t drv_cnpl_misc_col_awr_en_set_all(cnpl_block_e block_id, uint8_t cnpl_id, bdmf_boolean en)
{
    switch(block_id)
    {
        case CNPL_ACC:
            return ag_drv_cnpl_misc_col_awr_en_set(cnpl_id, en);
#if CHIP_VER < RDP_GEN_101
        case CNPL_ING:
            return ag_drv_crdp_ing_cnpl_misc_col_awr_en_set(cnpl_id, en);
#endif
        case CNPL_EGR:
            return ag_drv_crdp_egr_cnpl_misc_col_awr_en_set(cnpl_id, en);
        case CNPL_DS_CMN:
            return ag_drv_crdp_ds_cmn_cnpl_misc_col_awr_en_set(cnpl_id, en);
        default:
            return BDMF_ERR_PARM;
    }   
}

static bdmf_error_t drv_cnpl_main_memory_main_data_set_all(cnpl_block_e block_id, uint8_t cnpl_id, uint32_t mem_idx, uint32_t data)
{
    switch(block_id)
    {
        case CNPL_ACC:
            return ag_drv_cnpl_main_memory_main_data_set(cnpl_id, mem_idx, data);
#if CHIP_VER < RDP_GEN_101
        case CNPL_ING:
            return ag_drv_crdp_ing_cnpl_main_memory_main_data_set(cnpl_id, mem_idx, data);
#endif
        case CNPL_EGR:
            return ag_drv_crdp_egr_cnpl_main_memory_main_data_set(cnpl_id, mem_idx, data);
        case CNPL_DS_CMN:
            return ag_drv_crdp_ds_cmn_cnpl_main_memory_main_data_set(cnpl_id, mem_idx, data);
        default:
            return BDMF_ERR_PARM;
    }   
}

static __attribute__((unused)) bdmf_error_t  drv_cnpl_sw_if_sw_ovflw_f_pop_get_all(cnpl_block_e block_id, uint8_t cnpl_id, uint32_t *rd)
{
    switch(block_id)
    {
        case CNPL_ACC:
            return ag_drv_cnpl_sw_if_sw_ovflw_f_pop_get(cnpl_id, rd);
#if CHIP_VER < RDP_GEN_101
        case CNPL_ING:
            return ag_drv_crdp_ing_cnpl_sw_if_sw_ovflw_f_pop_get(cnpl_id, rd);
#endif
        case CNPL_EGR:
            return ag_drv_crdp_egr_cnpl_sw_if_sw_ovflw_f_pop_get(cnpl_id, rd);
        case CNPL_DS_CMN:
            return ag_drv_crdp_ds_cmn_cnpl_sw_if_sw_ovflw_f_pop_get(cnpl_id, rd);
        default:
            return BDMF_ERR_PARM;
    }   
}

static __attribute__((unused)) bdmf_error_t  drv_cnpl_sw_if_sw_cnt_rd_get_all(cnpl_block_e block_id, uint8_t cnpl_id, uint32_t rd_idx, uint32_t *rd)
{
    switch(block_id)
    {
        case CNPL_ACC:
            return ag_drv_cnpl_sw_if_sw_cnt_rd_get(cnpl_id, rd_idx, rd);
#if CHIP_VER < RDP_GEN_101
        case CNPL_ING:
            return ag_drv_crdp_ing_cnpl_sw_if_sw_cnt_rd_get(cnpl_id, rd_idx, rd);
#endif
        case CNPL_EGR:
            return ag_drv_crdp_egr_cnpl_sw_if_sw_cnt_rd_get(cnpl_id, rd_idx, rd);
        case CNPL_DS_CMN:
            return ag_drv_crdp_ds_cmn_cnpl_sw_if_sw_cnt_rd_get(cnpl_id, rd_idx, rd);
        default:
            return BDMF_ERR_PARM;
    }   
}

static bdmf_error_t drv_cnpl_sw_if_sw_cmd_h_set_all(cnpl_block_e block_id, uint8_t cnpl_id, uint32_t val)
{
    switch(block_id)
    {
        case CNPL_ACC:
            return ag_drv_cnpl_sw_if_sw_cmd_h_set(cnpl_id, val);
#if CHIP_VER < RDP_GEN_101
        case CNPL_ING:
            return ag_drv_crdp_ing_cnpl_sw_if_sw_cmd_h_set(cnpl_id, val);
#endif
        case CNPL_EGR:
            return ag_drv_crdp_egr_cnpl_sw_if_sw_cmd_h_set(cnpl_id, val);
        case CNPL_DS_CMN:
            return ag_drv_crdp_ds_cmn_cnpl_sw_if_sw_cmd_h_set(cnpl_id, val);
        default:
            return BDMF_ERR_PARM;
    }   
}

static __attribute__((unused)) bdmf_error_t  drv_cnpl_sw_stat_get_all(cnpl_block_e block_id, uint8_t cnpl_id, cnpl_sw_stat *sw_stat)
{
    switch(block_id)
    {
        case CNPL_ACC:
            return ag_drv_cnpl_sw_stat_get(cnpl_id, sw_stat);
#if CHIP_VER < RDP_GEN_101
        case CNPL_ING:
            return ag_drv_crdp_ing_cnpl_sw_stat_get(cnpl_id, (crdp_ing_cnpl_sw_stat *)sw_stat);
#endif
        case CNPL_EGR:
            return ag_drv_crdp_egr_cnpl_sw_stat_get(cnpl_id, (crdp_egr_cnpl_sw_stat *)sw_stat);
        case CNPL_DS_CMN:
            return ag_drv_crdp_ds_cmn_cnpl_sw_stat_get(cnpl_id, (crdp_ds_cmn_cnpl_sw_stat *)sw_stat);
        default:
            return BDMF_ERR_PARM;
    }     
}

static __attribute__((unused)) bdmf_error_t  drv_cnpl_misc_mem_init_set_all(cnpl_block_e block_id, uint8_t cnpl_id, bdmf_boolean main_init, bdmf_boolean plc_prof_sel_init, bdmf_boolean plc_profiles_init)
{
    switch(block_id)
    {
        case CNPL_ACC:
            return ag_drv_cnpl_misc_mem_init_set(cnpl_id, main_init, plc_prof_sel_init, plc_profiles_init);
#if CHIP_VER < RDP_GEN_101
        case CNPL_ING:
            return ag_drv_crdp_ing_cnpl_misc_mem_init_set(cnpl_id, main_init, plc_prof_sel_init, plc_profiles_init);
#endif
        case CNPL_EGR:
            return ag_drv_crdp_egr_cnpl_misc_mem_init_set(cnpl_id, main_init, plc_prof_sel_init, plc_profiles_init);
        case CNPL_DS_CMN:
            return ag_drv_crdp_ds_cmn_cnpl_misc_mem_init_set(cnpl_id, main_init, plc_prof_sel_init, plc_profiles_init);
        default:
            return BDMF_ERR_PARM;
    }        
}

static __attribute__((unused)) bdmf_error_t  drv_cnpl_misc_mem_init_get_all(cnpl_block_e block_id, uint8_t cnpl_id, bdmf_boolean *main_init, bdmf_boolean *plc_prof_sel_init, bdmf_boolean *plc_profiles_init)
{
    switch(block_id)
    {
        case CNPL_ACC:
            return ag_drv_cnpl_misc_mem_init_get(cnpl_id, main_init, plc_prof_sel_init, plc_profiles_init);
#if CHIP_VER < RDP_GEN_101
        case CNPL_ING:
            return ag_drv_crdp_ing_cnpl_misc_mem_init_get(cnpl_id, main_init, plc_prof_sel_init, plc_profiles_init);
#endif
        case CNPL_EGR:
            return ag_drv_crdp_egr_cnpl_misc_mem_init_get(cnpl_id, main_init, plc_prof_sel_init, plc_profiles_init);
        case CNPL_DS_CMN:
            return ag_drv_crdp_ds_cmn_cnpl_misc_mem_init_get(cnpl_id, main_init, plc_prof_sel_init, plc_profiles_init);
        default:
            return BDMF_ERR_PARM;
    }        
}

/* --------------------------------*/
/* end of auto generated functions */
/* --------------------------------*/

/* cnpl overflow purpose is to support overflow interrupt events
per block, per cnpl instance, per each group, save counters overflows */
uint32_t cnpl_overflow_array[CNPL_BLOCKS_NUM][CNPL_MAX_INSTANCES_PER_BLOCK][CNPL_GROUP_LAST + 1][MAX_CNPL_COUNTERS_PER_GROUP][2];

DEFINE_BDMF_FASTLOCK(counter_read_lock);
DEFINE_BDMF_FASTLOCK(counter_over_flow_handling_lock);

/*
    counter configuration example:
        call the function: ag_drv_cnpl_counter_cfg_set to set up a new counter group
            cnt_loc_profile: group number (0-15)
            cn_double: set each counter to be single or double (boolean)
            cn0_byts: number of bytes for each counter (1, 2, 4)
            ba: base address for the counter group (10bit in 8B resolution)
            wrap: freeze or wrap around (boolean)
            clr: clear on read (boolean)

    counter read example:
        1. send read command by calling the function: drv_cnpl_counter_read_command_set
            group: choose the counter group (4bit)
            cntr: choose start counter (14bit)
            size: number of counters to read (8bit)
        2. check status register: ag_drv_cnpl_sw_stat_get
            cn_rd_st: counter read status (0, 1, 2)
        3. read the result from: ag_drv_cnpl_block_sw_if_sw_cnt_rd_get
            rd_idx: read bytes rd_idx*4--rd_idx*4+3 (0-7)
*/

/*
    policer configuration example:
        1. memory reset
        2. call the function: ag_drv_cnpl_policer_cfg_set to set up a new policer
            conf_idx: profile number (0, 1)
            bk_ba: bucket base address (10bit in 8B resolution)
            pa_ba: parameters base address (10bit)
            pl_double: set each policer to be single or double (boolean)
            pl_st: first policer in the group (8bit)
            pl_end: last policer in the group (8bit)
        3. call the function: ag_drv_cnpl_block_policers_configurations_per_up_set to start periodic update
            en: periodic update enable (boolean)
            N: period in 8k cycles quanta (8bit)

    policer read example:
        1. send read command by calling the function: drv_cnpl_policer_read_command_set
            group: choose the policer group (2bit)
            policer_num: choose start policer (8bit)
            reset_after_read: set reset (boolean)
        2. check status register: ag_drv_cnpl_sw_stat_get
            pl_rd_st: policer read status (0, 1, 2)
        3. read the result from: ag_drv_cnpl_block_sw_if_sw_pl_rd_get
            bucket: read bytes bucket*4--bucket*4+3 (0-7)

    policer police example:
        1. send police command by calling the function: drv_cnpl_policer_police_command_set
            group: choose the policer group (2bit)
            policer_num: choose start policer (8bit)
            packet_len: packet length (16bit)
        2. check status register: ag_drv_cnpl_sw_stat_get
            pl_plc_st: policer police status (0, 1, 2)
        3. read the color from: ag_drv_cnpl_block_sw_if_sw_pl_rslt_get
*/

/* cpu_port enum values */
bdmf_attr_enum_table_t bufmng_enum_table = {
    .values = {
        {"CPU RX     ", BUF_MNG_CPU_RX_CNTR},
        {"CPU RX HIGH", BUF_MNG_CPU_RX_HIGH_CNTR},
        {"WLAN_0     ", BUF_MNG_WLAN_0_CNTR},
        {"WLAN_0 HIGH", BUF_MNG_WLAN_HIGH_0_CNTR},
        {"WLAN_0 RX  ", BUF_MNG_WLAN_RX_0_CNTR},
        {"WLAN_1     ", BUF_MNG_WLAN_1_CNTR},
        {"WLAN_1 HIGH", BUF_MNG_WLAN_HIGH_1_CNTR},
        {"WLAN_1 RX  ", BUF_MNG_WLAN_RX_1_CNTR},
        {"WLAN_2     ", BUF_MNG_WLAN_2_CNTR},
        {"WLAN_2 HIGH", BUF_MNG_WLAN_HIGH_2_CNTR},
        {"WLAN_2 RX  ", BUF_MNG_WLAN_RX_2_CNTR},
        {"WLAN_3     ", BUF_MNG_WLAN_3_CNTR},
        {"WLAN_3 HIGH", BUF_MNG_WLAN_HIGH_3_CNTR},
        {"WLAN_3 RX  ", BUF_MNG_WLAN_RX_3_CNTR},
        {"WLAN GROUP ", BUF_MNG_WLAN_TOTAL_CNTR},
        {"BE1 GROUP  ", BUF_MNG_BE1_GROUP_CNTR},
        {"BE2 GROUP  ", BUF_MNG_BE2_GROUP_CNTR},
        {"WIRED GROUP", BUF_MNG_WIRED_GROUP_CNTR},
        {"ALL PASS   ", BUF_MNG_ALL_PASS_CNTR},
        {"TOTAL      ", BUF_MNG_TOTAL_BUDGET_CNTR},
        {NULL,      0}
    }
};

bdmf_error_t drv_cnpl_counter_cfg_set(cnpl_block_e block_id, uint8_t cnpl_id, uint8_t group, const cnpl_counter_cfg *cfg)
{
    return drv_cnpl_counter_cfg_set_all(block_id, cnpl_id, group, cfg);
}

bdmf_error_t drv_cnpl_counter_clr(cnpl_block_e block_id, uint8_t cnpl_id, uint8_t group, uint32_t cntr_id)
{
    /* This function clears CNPL counter by reading it.*/

    bdmf_error_t rc=0;
#ifndef RDP_SIM
    cnpl_counter_cfg counter_cfg = {};
    uint64_t temp_cntr_arr[MAX_NUM_OF_COUNTERS_PER_READ];
    int b_clear_on_read_counter;

    rc = drv_cnpl_counter_cfg_get_all(block_id, cnpl_id, group, &counter_cfg);
    if (rc)
    {
        return rc;
    }

    b_clear_on_read_counter = counter_cfg.clr;

    if (!b_clear_on_read_counter)
    {
        /* Temporary configure the counter as clear_on_read */
        counter_cfg.clr = 1;
        rc = rc ? rc : drv_cnpl_counter_cfg_set_all(block_id, cnpl_id, group, &counter_cfg);
    }

    rc = rc ? rc : drv_cnpl_counter_read(block_id, cnpl_id, temp_cntr_arr, group, cntr_id, 1);

    if (!b_clear_on_read_counter)
    {
        /* Restore counter configuration */
        counter_cfg.clr = 0;
        rc = rc ? rc : drv_cnpl_counter_cfg_set_all(block_id, cnpl_id, group, &counter_cfg);
    }
#else
    rdp_cpu_counter_clear(group, cntr_id);
#endif

    /* clear cnpl overflow shaddow*/
    bdmf_fastlock_lock(&counter_over_flow_handling_lock);
    cnpl_overflow_array[block_id][cnpl_id][group][cntr_id][0] = 0;
    cnpl_overflow_array[block_id][cnpl_id][group][cntr_id][1] = 0;
    bdmf_fastlock_unlock(&counter_over_flow_handling_lock);
    return rc;
}

bdmf_error_t drv_cnpl_counter_set(cnpl_block_e block_id, uint8_t cnpl_id, uint8_t group, uint32_t cntr_id, uint32_t value)
{
    uint8_t cntr_bytes_num;
    uint32_t cntr_mem_offset;
    bdmf_error_t rc;
    cnpl_counter_cfg counter_cfg = {};

    bdmf_fastlock_lock(&counter_read_lock);

    rc = drv_cnpl_counter_cfg_get_all(block_id, cnpl_id, group, &counter_cfg);
    if (rc)
    {
        bdmf_fastlock_unlock(&counter_read_lock);
        return rc;
    }

    /* check burst size */
    cntr_bytes_num = (counter_cfg.cn_double + 1) << counter_cfg.cn0_byts;

    cntr_mem_offset = (counter_cfg.ba << 3) + (cntr_id * cntr_bytes_num);

    if (counter_cfg.cn0_byts == 1)
    {
        drv_cnpl_main_memory_main_data_set_all(block_id, cnpl_id, (cntr_mem_offset / sizeof(uint32_t)), (uint32_t)(value << 16));
    }
    else
    {
        drv_cnpl_main_memory_main_data_set_all(block_id, cnpl_id, (cntr_mem_offset / sizeof(uint32_t)), (uint32_t)value);
    }

    bdmf_fastlock_unlock(&counter_read_lock);

    return BDMF_ERR_OK;
}

/* should be called by interrupt*/
void drv_cnpl_handle_overflow(cnpl_block_e block_id, uint8_t cnpl_id)
{
#if !defined(RDP_SIM) 
    CNPL_OVFLOW_FIFO_POP_STRUCT pop_data;
    bdmf_fastlock_lock(&counter_over_flow_handling_lock);

    drv_cnpl_sw_if_sw_ovflw_f_pop_get_all(block_id, cnpl_id, &pop_data.word_32[0]);
    while (pop_data.valid)
    {
        if (pop_data.counter_index < MAX_CNPL_COUNTERS_PER_GROUP)
        {
            if (pop_data.bytes_of)
                cnpl_overflow_array[block_id][cnpl_id][pop_data.counter_group][pop_data.counter_index][0] += 1;

            if (pop_data.packet_of)
                cnpl_overflow_array[block_id][cnpl_id][pop_data.counter_group][pop_data.counter_index][1] += 1;
        }
        else
        {
            bdmf_trace("WARNING:cnpl overflow wrong counter index: block=%d cnpl_id=%d index=%d\n", block_id, cnpl_id, pop_data.counter_index);
        }

        drv_cnpl_sw_if_sw_ovflw_f_pop_get_all(block_id, cnpl_id, &pop_data.word_32[0]);
    }
    bdmf_fastlock_unlock(&counter_over_flow_handling_lock);
#endif
}

bdmf_error_t drv_cnpl_counter_read(cnpl_block_e block_id, uint8_t cnpl_id, uint64_t *counters, uint8_t group, uint16_t start_counter, uint8_t num_of_counters)
{
    bdmf_error_t rc = BDMF_ERR_OK;
    cnpl_counter_cfg counter_cfg = {};

#if !defined(RDP_SIM)
    cnpl_sw_stat read_status;
    uint16_t time_out = 0;
#endif

    /* before check counters read over flow*/
    drv_cnpl_handle_overflow(block_id, cnpl_id);
    bdmf_fastlock_lock(&counter_read_lock);

#if !defined(RDP_SIM)
    rc = drv_cnpl_counter_cfg_get_all(block_id, cnpl_id, group, &counter_cfg);
    if (rc)
    {
        bdmf_fastlock_unlock(&counter_read_lock);
        return rc;
    }


    /* set read request */
    rc = rc ? rc : drv_cnpl_counter_read_command_set(block_id, cnpl_id, group, start_counter, num_of_counters);

    /* wait for read done */
    time_out = 0;
    while (!rc && time_out < CNPL_READ_TIMEOUT)
    {
        read_status.cn_rd_st = CNPL_READ_PROCESS;
        rc = drv_cnpl_sw_stat_get_all(block_id, cnpl_id, &read_status);
        if (rc || read_status.cn_rd_st == CNPL_READ_DONE)
            break;

        time_out++;
    }
    if (time_out >= CNPL_READ_TIMEOUT)
        rc = BDMF_ERR_INTERNAL;
#else
    rc = rdp_cpu_counter_read(group, start_counter, counters, num_of_counters, &counter_cfg.cn_double, &counter_cfg.cn0_byts);
#endif
    /* read the HW registers data */
    rc = rc ? rc : drv_cnpl_counter_read_command_get(block_id, cnpl_id, counters, num_of_counters, counter_cfg.cn_double, counter_cfg.cn0_byts, start_counter);
    
    bdmf_fastlock_unlock(&counter_read_lock);

    if ((counter_cfg.cn_double) && (!counter_cfg.dbl_4byte_mod))
    {
        /* double counters are 36+28 */
        uint64_t word0, word1;
        word0 = counters[0];
        word1 = counters[1];
        counters[0] = word1 & 0x0FFFFFFF;
        counters[1] =(word1 >> 28) + (word0 << 4);
    }

    /* overflow handling, support 36+28 double, 2 * 32 double, or single 32 or single 16 */
    bdmf_fastlock_lock(&counter_over_flow_handling_lock);
    if (counter_cfg.cn_double)
    {
        if (!counter_cfg.dbl_4byte_mod)
        {
            counters[0] += (1ULL << 28) * (uint64_t)cnpl_overflow_array[block_id][cnpl_id][group][start_counter][1];
            counters[1] += (1ULL << 36) * (uint64_t)cnpl_overflow_array[block_id][cnpl_id][group][start_counter][0];
        }
        else
        {
            counters[0] += (1ULL << 32) * (uint64_t)cnpl_overflow_array[block_id][cnpl_id][group][start_counter][1];
            counters[1] += (1ULL << 32) * (uint64_t)cnpl_overflow_array[block_id][cnpl_id][group][start_counter][0];
        }
    }
    else if (counter_cfg.cn0_byts == 2)
    {
        counters[0] += (1ULL << 32) * (uint64_t)(cnpl_overflow_array[block_id][cnpl_id][group][start_counter][0] +
            cnpl_overflow_array[block_id][cnpl_id][group][start_counter][1]);
    }
    else
    {
        counters[0] += (1ULL << 16) * (uint64_t)(cnpl_overflow_array[block_id][cnpl_id][group][start_counter][0] +
            cnpl_overflow_array[block_id][cnpl_id][group][start_counter][1]);
    }

    if (counter_cfg.clr)
    {
        cnpl_overflow_array[block_id][cnpl_id][group][start_counter][0] = 0;
        cnpl_overflow_array[block_id][cnpl_id][group][start_counter][1] = 0;
    }
    bdmf_fastlock_unlock(&counter_over_flow_handling_lock);

    return rc;
}

bdmf_error_t drv_cnpl_counter_read_command_set(cnpl_block_e block_id, uint8_t cnpl_id, uint8_t group, uint16_t start_counter, uint8_t num_of_counters)
{
    uint32_t cmd;

    if (group >= CNPL_MAX_COUNTER_GROUPS ||
        start_counter >= CNPL_MAX_COUNTER_INDEX)
    {
        return BDMF_ERR_PARM;
    }

    cmd = (CNPL_COUNTER_READ_COMMAND << CNPL_COMMAND_OFFSET) |
          (group << CNPL_COUNTER_READ_COMMAND_GROUP_OFFSET) |
          (start_counter << CNPL_COUNTER_READ_COMMAND_START_OFFSET) |
          (num_of_counters << CNPL_COUNTER_READ_COMMAND_SIZE_OFFSET);

    return drv_cnpl_sw_if_sw_cmd_h_set_all(block_id, cnpl_id, cmd);
}

bdmf_error_t drv_cnpl_counter_read_command_get(cnpl_block_e block_id, uint8_t cnpl_id, 
    uint64_t *counters, uint8_t num_of_counters, bdmf_boolean cn_double, uint8_t cn0_byts, uint32_t start_counter)
{
    bdmf_error_t rc = BDMF_ERR_OK;
    uint8_t i, j = 0;
    uint32_t counter_buff[CNPL_READ_COUNTER_BUFFER] = {};
    uint32_t buff_size_word = 0, buff_size_bytes;

    num_of_counters *= (cn_double + 1);
    buff_size_bytes = num_of_counters << cn0_byts;

    buff_size_word = (buff_size_bytes + 3/*roundup*/) / 4; 

#if !defined(RDP_SIM)

    /* read always 64 bit*/
    rc = drv_cnpl_sw_if_sw_cnt_rd_get_all(block_id, cnpl_id, 0, &counter_buff[0]);
    rc = drv_cnpl_sw_if_sw_cnt_rd_get_all(block_id, cnpl_id, 1, &counter_buff[1]);

    if (rc)
        return rc;
#else
    for (i = 0; i < buff_size_word && i < CNPL_READ_COUNTER_BUFFER; i++)
    {
        counter_buff[i] = __swap4bytes(counters[i]);
    }
#endif

    switch (cn0_byts)
    {
    case 0: 
        for (i=0; i < buff_size_word; i++)
        {
            counters[j++] = (counter_buff[i] >> 24) & 0xFF;
            counters[j++] = (counter_buff[i] >> 16) & 0xFF;
            counters[j++] = (counter_buff[i] >> 8) & 0xFF;
            counters[j++] = counter_buff[i] & 0xFF;
        }
        break;

    case 1: /*2B*/
        switch (start_counter % 4)
        {
        case 0:
            counters[j++] = counter_buff[1] >> 16;
            break;

        case 1:
            counters[j++] = counter_buff[1] & 0xFFFF;
            break;

        case 2:
            counters[j++] = counter_buff[0] >> 16;
            break;

        case 3:
            counters[j++] = counter_buff[0] & 0xFFFF;
            break;
        
        default:
            break;
        } 
            

        break;

    case 2:/*4B*/
    case 3:
        if (buff_size_word == 1)
        {
            if (start_counter % 2 == 0)
                counters[0] = counter_buff[1];
            else
                counters[0] = counter_buff[0];
        }
        else
        {
            
            counters[0] = counter_buff[1];
			counters[1] = counter_buff[0];
        }
        break;

    default:
        return BDMF_ERR_INTERNAL;
    }
    return rc;
}

bdmf_error_t drv_cnpl_policer_police_command_set(uint8_t group, uint8_t policer_num, uint16_t packet_len)
{
    return 0;
}

bdmf_error_t drv_cnpl_policer_read_command_set(uint8_t group, uint8_t policer_num, bdmf_boolean reset_after_read)
{
    return 0;
}

uint8_t drv_cnpl_periodic_update_us_to_n_get(uint32_t microseconds)
{
    /* Return the policer-group period exponent N so the HW bucket-update
     * period (CNPL_PERIOD_CYCLES << N cycles) matches the period the token*/
	 
    uint32_t target_cycles = microseconds * UBUS_SLV_FREQ_IN_MHZ; /* us * MHz = cycles */
    uint8_t n;

    for (n = 0; n < 16; n++)
    {
        if ((uint32_t)(CNPL_PERIOD_CYCLES << n) >= target_cycles)
            break;
    }
    return n;
}

static bdmf_error_t drv_cnpl_memory_data_init_hw_block(cnpl_block_e block_id, uint8_t cnpl_id)
{
    bdmf_error_t rc = 0;

#if (!defined(RDP_SIM))
    {
        bdmf_boolean init_main = 1, init_plc = 1, init_plc_sel = 1;
        init_plc = 0;
        init_plc_sel = 0;
        
        rc = drv_cnpl_misc_mem_init_set_all(block_id, cnpl_id, init_main, init_plc_sel, init_plc);
        while (!rc && (init_main || init_plc || init_plc_sel))
        {
            rc = drv_cnpl_misc_mem_init_get_all(block_id, cnpl_id, &init_main, &init_plc_sel, &init_plc);
        }
    }
#else
    MEMSET((uint32_t *)DEVICE_ADDRESS(RU_BLK_ADDR(CNPL, cnpl_id) + RU_REG_OFFSET(CNPL, MAIN_MEMORY_MAIN_DATA)), 0, (RU_REG_RAM_CNT(CNPL, MAIN_MEMORY_MAIN_DATA) + 1) * sizeof(uint32_t));
#endif
    return rc;
}

bdmf_error_t drv_cnpl_memory_data_init(cnpl_block_e block_id, uint8_t cnpl_id)
{
    bdmf_error_t rc = BDMF_ERR_OK;

    rc = drv_cnpl_memory_data_init_hw_block(block_id, cnpl_id);
    if (rc)
        return rc;
    
    bdmf_fastlock_lock(&counter_over_flow_handling_lock);
    memset(cnpl_overflow_array[block_id][cnpl_id], 0, sizeof(cnpl_overflow_array[block_id][cnpl_id]));
    bdmf_fastlock_unlock(&counter_over_flow_handling_lock);

    return rc;
}

int drv_cnpl_cli_bufmng_sanity_get(bdmf_session_handle session, bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    return 0;
}

bdmf_error_t drv_cnpl_data_path_init(cnpl_block_e block_id, uint8_t cnpl_id, bdmf_boolean en_color_aware, bdmf_boolean reset_arb_prm, bdmf_boolean config_default_group, uint8_t glb_ctrl_mode)
{
    int rc = 0;

    /* reset counters-policers memory */
    rc = drv_cnpl_memory_data_init(block_id, cnpl_id);

    /*  overflow fifo threshold. When crossed, an interrupt is triggered.
        since the fifo size is 128 entries, the max val for thr is also 128.
        we use half of it.
    */
    drv_cnpl_sw_if_sw_ovflw_f_thr_set_all(block_id, cnpl_id, OVER_FLOW_FIFO_THR);
    
    if (reset_arb_prm)
    {
        uint8_t sw_prio, mem_addr_bit_sel;

        rc = rc ? rc : drv_cnpl_misc_arb_prm_get_all(block_id, cnpl_id, &sw_prio, &mem_addr_bit_sel);
        rc = rc ? rc : drv_cnpl_misc_arb_prm_set_all(block_id, cnpl_id, sw_prio, 0);
    }
    rc = rc ? rc : drv_cnpl_misc_col_awr_en_set_all(block_id, cnpl_id, en_color_aware);

    if (config_default_group)
        drv_cnpl_default_group_init(block_id, cnpl_id, glb_ctrl_mode);
    return rc;
}

/* glb_ctrl_mode: CNPL_GLB_CTRL_MODE_NORMAL / _QM_COUNTERS / _QM_WATERMARK */
void drv_cnpl_default_group_init(cnpl_block_e block_id, uint8_t cnpl_id, uint8_t glb_ctrl_mode)
{
    cnpl_counter_cfg counter_cfg={};
    counter_cfg.cn_double = 1;
    counter_cfg.cn0_byts = 2;
    counter_cfg.wrap = 1;
    counter_cfg.clr = 1;
    drv_cnpl_counters_configurations_cn_glb_ctrl_set_all(block_id, cnpl_id, glb_ctrl_mode);
    drv_cnpl_counter_cfg_set_all(block_id, cnpl_id, 0, &counter_cfg);
}

void drv_cnpl_policer_color_group_init(void)
{
    cnpl_counter_cfg counter_cfg={};
    drv_cnpl_counters_configurations_cn_glb_ctrl_set_all(CNPL_ACC, CNPL_ACC_HW_BLOCK_ID_POLICER_COLORS, 0);
    counter_cfg.ba = POLICERS_COLORS_RED_OFFSET;
    counter_cfg.clr = 1;
    counter_cfg.cn0_byts = 2;
    counter_cfg.cn_double = 1;
    counter_cfg.wrap = 1;
    drv_cnpl_counter_cfg_set(CNPL_ACC, CNPL_ACC_HW_BLOCK_ID_POLICER_COLORS, 0, &counter_cfg);
    counter_cfg.ba = POLICERS_COLORS_YELLOW_OFFSET;
    drv_cnpl_counter_cfg_set(CNPL_ACC, CNPL_ACC_HW_BLOCK_ID_POLICER_COLORS, 1, &counter_cfg);
    counter_cfg.ba = POLICERS_COLORS_GREEN_OFFSET;
    drv_cnpl_counter_cfg_set(CNPL_ACC, CNPL_ACC_HW_BLOCK_ID_POLICER_COLORS, 2, &counter_cfg);

    /* flow control colors group*/
    counter_cfg.ba = POLICERS_COLORS_FC_OFFSET;
    drv_cnpl_counter_cfg_set(CNPL_ACC, CNPL_ACC_HW_BLOCK_ID_POLICER_COLORS, 3, &counter_cfg);
}

#ifdef USE_BDMF_SHELL

static bdmfmon_handle_t cnpl_dir;

int drv_cnpl_cli_config_get(bdmf_session_handle session, bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    static uint32_t cntr_cfg[] = {cli_cnpl_counter_cfg};

    /* get counters configurations */
    bdmf_session_print(session, "\nCounters configurations:\n");
    HAL_CLI_PRINT_NUM_OF_LIST2(session, cnpl, cntr_cfg, CNPL_ACC_HW_BLOCK_ID_COUNTER, CNPL_MAX_COUNTER_GROUPS);

    bdmf_session_print(session, "\nPolicers configurations:\n");
    HAL_CLI_PRINT_NUM_OF_LIST2(session, cnpl, cntr_cfg, CNPL_ACC_HW_BLOCK_ID_POLICER, CNPL_MAX_COUNTER_GROUPS);
    HAL_CLI_PRINT_NUM_OF_LIST2(session, cnpl, cntr_cfg, CNPL_ACC_HW_BLOCK_ID_POLICER_COLORS, CNPL_MAX_COUNTER_GROUPS);

    return 0;
}

int drv_cnpl_cli_bufmng_config_get(bdmf_session_handle session, bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    uint8_t lvl, nxtlvl, ctr, ctr_idx;
    uint32_t max_thr, rsrv_thr, hipri_thr, ctr_val;

    /* print order configurations */
    bdmf_session_print(session, "\nBufmng order:\n");
    for (ctr_idx = 0; ctr_idx < CNPL_MAX_BUFMNG_INDEX; ctr_idx++)
    {
        bdmf_session_print(session, "[%2d] %-11s->", ctr_idx, bdmf_attr_get_enum_text_hlp(&bufmng_enum_table, ctr_idx));
        ctr = ctr_idx;

        for (lvl = 0; lvl < 3; lvl++)
        {
            ag_drv_cnpl_cnpl_stat_order_get(ctr, &nxtlvl);
            if (nxtlvl == BUFMNG_NULL_BUFF)
            {
                bdmf_session_print(session, " NULL\n");
                break;
            }
            else
            {
                bdmf_session_print(session, " (%2d) %-11s ->", nxtlvl, bdmf_attr_get_enum_text_hlp(&bufmng_enum_table, nxtlvl));
                ctr = nxtlvl;
            }
        }

        if (nxtlvl != BUFMNG_NULL_BUFF)
        {
            bdmf_session_print(session, "Wrong configuration - up to 3 levels available\n");
        }
    }

    /* print order configurations */
    bdmf_session_print(session, "\nCounter  Name         Max_thr   Reserved_thr  High_prio_thr  Value\n");
    for (ctr_idx = 0; ctr_idx < CNPL_MAX_BUFMNG_INDEX; ctr_idx++)
    {
        ag_drv_cnpl_cnpl_stat_max_thr_get(ctr_idx, &max_thr);
        ag_drv_cnpl_cnpl_stat_rsrv_thr_get(ctr_idx, &rsrv_thr);
        ag_drv_cnpl_cnpl_stat_hipri_thr_get(ctr_idx, &hipri_thr);
        ag_drv_cnpl_cnpl_stat_ctrs_val_get(ctr_idx, &ctr_val);

        bdmf_session_print(session, "[%2d]     %-11s  %6d    %6d        %6d       %6d\n", ctr_idx, bdmf_attr_get_enum_text_hlp(&bufmng_enum_table, ctr_idx), max_thr, rsrv_thr, hipri_thr, ctr_val);
    }
    {
        bufmng_counters_cfg_stat_hi_wmrk_cfg counters_cfg_stat_hi_wmrk_cfg;
        uint16_t hi_wmrk_idx;
        uint32_t val[3];

        ag_drv_bufmng_counters_cfg_stat_hi_wmrk_cfg_get(&counters_cfg_stat_hi_wmrk_cfg);
        for (hi_wmrk_idx = 0; hi_wmrk_idx < 3; hi_wmrk_idx++)
        {
            ag_drv_bufmng_counters_cfg_stat_hi_wmrk_val_get(hi_wmrk_idx, &val[hi_wmrk_idx]);
        }
        bdmf_session_print(session, "Watermark values: ctr[%d] = %d, ctr[%d] = %d, ctr[%d] = %d\n",
            counters_cfg_stat_hi_wmrk_cfg.ctr0, val[0], counters_cfg_stat_hi_wmrk_cfg.ctr1, val[1], counters_cfg_stat_hi_wmrk_cfg.ctr2, val[2]);
    }
    return 0;
}

void drv_cnpl_cli_init(bdmfmon_handle_t driver_dir)
{
    cnpl_dir = ag_drv_cnpl_cli_init(driver_dir);

    BDMFMON_MAKE_CMD_NOPARM(cnpl_dir, "cfg_get", "cnpl configuration", (bdmfmon_cmd_cb_t)drv_cnpl_cli_config_get);
    BDMFMON_MAKE_CMD_NOPARM(cnpl_dir, "bufmng_cfg_get", "BUFMNG configuration", (bdmfmon_cmd_cb_t)drv_cnpl_cli_bufmng_config_get);
}

void drv_cnpl_cli_exit(bdmfmon_handle_t driver_dir)
{
    if (cnpl_dir)
    {
        bdmfmon_token_destroy(cnpl_dir);
        cnpl_dir = NULL;
    }
}

#endif /* USE_BDMF_SHELL */


