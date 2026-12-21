/*
    <:copyright-BRCM:2025:DUAL/GPL:standard
    
       Copyright (c) 2025 Broadcom 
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
#ifndef RDP_DRV_HASH_OLT_CPE_COMPAT__H
#define RDP_DRV_HASH_OLT_CPE_COMPAT__H

#ifdef BCM_SUBSYSTEM_SWITCH

#include <bcm68660_hash.h>
#include <ru_bcm68660_hash.h>

#else /* of #ifdef BCM_SUBSYSTEM_SWITCH */

#include "xrdp_drv_hash_ag.h"

#define BCMOLT_DRV_RAM_WRITE_16(i, a, b, r, val) RU_REG_RAM_WRITE16(i, a, b, r, val)
#define BCMOLT_DRV_RAM_WRITE_32(i, a, b, r, val) RU_REG_RAM_WRITE32(i, a, b, r, val)
#define BCMOLT_DRV_RAM_WRITE_64(i, a, b, r, val) RU_REG_RAM_WRITE64(i, a, b, r, val)
#define BCMOLT_DRV_RAM_WRITE_128(i, a, b, r, val) RU_REG_RAM_WRITE128(i, a, b, r, val)

#define  bcmolt_drv_hash_mask_set ag_drv_hash_mask_set
#define  bcmolt_drv_hash_mask_get ag_drv_hash_mask_get
#define  bcmolt_drv_hash_general_configuration_gen_cfg_set ag_drv_hash_general_configuration_gen_cfg_set
#define  bcmolt_drv_hash_general_configuration_gen_cfg_get ag_drv_hash_general_configuration_gen_cfg_get
#define  bcmolt_drv_hash_general_configuration_fifo_threshold_set ag_drv_hash_general_configuration_fifo_threshold_set
#define  bcmolt_drv_hash_general_configuration_fifo_threshold_get ag_drv_hash_general_configuration_fifo_threshold_get
#define  bcmolt_drv_hash_general_configuration_mult_hit_err_get ag_drv_hash_general_configuration_mult_hit_err_get
#define  bcmolt_drv_hash_general_configuration_auto_init_en_set ag_drv_hash_general_configuration_auto_init_en_set
#define  bcmolt_drv_hash_general_configuration_auto_init_en_get ag_drv_hash_general_configuration_auto_init_en_get
#define  bcmolt_drv_hash_general_configuration_storm_auto_init_en_set ag_drv_hash_general_configuration_storm_auto_init_en_set
#define  bcmolt_drv_hash_general_configuration_storm_auto_init_en_get ag_drv_hash_general_configuration_storm_auto_init_en_get
#define  bcmolt_drv_hash_pm_counters_hits_get ag_drv_hash_pm_counters_hits_get
#define  bcmolt_drv_hash_pm_counters_srchs_get ag_drv_hash_pm_counters_srchs_get
#define  bcmolt_drv_hash_pm_counters_miss_get ag_drv_hash_pm_counters_miss_get
#define  bcmolt_drv_hash_pm_counters_storm_window_size_set ag_drv_hash_pm_counters_storm_window_size_set
#define  bcmolt_drv_hash_pm_counters_storm_window_size_get ag_drv_hash_pm_counters_storm_window_size_get
#define  bcmolt_drv_hash_pm_counters_storm_cfg_set ag_drv_hash_pm_counters_storm_cfg_set
#define  bcmolt_drv_hash_pm_counters_storm_cfg_get ag_drv_hash_pm_counters_storm_cfg_get
#define  bcmolt_drv_hash_pm_counters_frz_cnt_set ag_drv_hash_pm_counters_frz_cnt_set
#define  bcmolt_drv_hash_pm_counters_frz_cnt_get ag_drv_hash_pm_counters_frz_cnt_get
#define  bcmolt_drv_hash_lkup_tbl_cfg_cntxt_cfg_set ag_drv_hash_lkup_tbl_cfg_cntxt_cfg_set
#define  bcmolt_drv_hash_lkup_tbl_cfg_cntxt_cfg_get ag_drv_hash_lkup_tbl_cfg_cntxt_cfg_get
#define  bcmolt_drv_hash_lkup_tbl_cfg_key_mask_mid_set ag_drv_hash_lkup_tbl_cfg_key_mask_mid_set
#define  bcmolt_drv_hash_lkup_tbl_cfg_key_mask_mid_get ag_drv_hash_lkup_tbl_cfg_key_mask_mid_get
#define  bcmolt_drv_hash_cam_configuration_tm_cfg_set ag_drv_hash_cam_configuration_tm_cfg_set
#define  bcmolt_drv_hash_cam_configuration_tm_cfg_get ag_drv_hash_cam_configuration_tm_cfg_get
#define  bcmolt_drv_hash_cam_indirect_op_set ag_drv_hash_cam_indirect_op_set
#define  bcmolt_drv_hash_cam_indirect_op_get ag_drv_hash_cam_indirect_op_get
#define  bcmolt_drv_hash_cam_indirect_op_done_get ag_drv_hash_cam_indirect_op_done_get
#define  bcmolt_drv_hash_cam_indirect_addr_set ag_drv_hash_cam_indirect_addr_set
#define  bcmolt_drv_hash_cam_indirect_addr_get ag_drv_hash_cam_indirect_addr_get
#define  bcmolt_drv_hash_cam_indirect_vlid_in_set ag_drv_hash_cam_indirect_vlid_in_set
#define  bcmolt_drv_hash_cam_indirect_vlid_in_get ag_drv_hash_cam_indirect_vlid_in_get
#define  bcmolt_drv_hash_cam_indirect_vlid_out_set ag_drv_hash_cam_indirect_vlid_out_set
#define  bcmolt_drv_hash_cam_indirect_vlid_out_get ag_drv_hash_cam_indirect_vlid_out_get
#define  bcmolt_drv_hash_cam_indirect_rslt_get ag_drv_hash_cam_indirect_rslt_get
#define  bcmolt_drv_hash_cam_indirect_key_in_set ag_drv_hash_cam_indirect_key_in_set
#define  bcmolt_drv_hash_cam_indirect_key_in_get ag_drv_hash_cam_indirect_key_in_get
#define  bcmolt_drv_hash_cam_indirect_key_out_get ag_drv_hash_cam_indirect_key_out_get
#define  bcmolt_drv_hash_cam_bist_bist_status_get ag_drv_hash_cam_bist_bist_status_get
#define  bcmolt_drv_hash_cam_bist_bist_control_set ag_drv_hash_cam_bist_bist_control_set
#define  bcmolt_drv_hash_cam_bist_bist_control_get ag_drv_hash_cam_bist_bist_control_get
#define  bcmolt_drv_hash_cam_bist_bist_cache_repair_set ag_drv_hash_cam_bist_bist_cache_repair_set
#define  bcmolt_drv_hash_cam_bist_bist_cache_repair_get ag_drv_hash_cam_bist_bist_cache_repair_get
#define  bcmolt_drv_hash_cam_bist_bist_dbg_control_set ag_drv_hash_cam_bist_bist_dbg_control_set
#define  bcmolt_drv_hash_cam_bist_bist_dbg_control_get ag_drv_hash_cam_bist_bist_dbg_control_get
#define  bcmolt_drv_hash_cam_bist_bist_dbg_data_set ag_drv_hash_cam_bist_bist_dbg_data_set
#define  bcmolt_drv_hash_cam_bist_bist_dbg_data_get ag_drv_hash_cam_bist_bist_dbg_data_get
#define  bcmolt_drv_hash_intr_ctrl_isr_set ag_drv_hash_intr_ctrl_isr_set
#define  bcmolt_drv_hash_intr_ctrl_isr_get ag_drv_hash_intr_ctrl_isr_get
#define  bcmolt_drv_hash_intr_ctrl_ism_get ag_drv_hash_intr_ctrl_ism_get
#define  bcmolt_drv_hash_intr_ctrl_ier_set ag_drv_hash_intr_ctrl_ier_set
#define  bcmolt_drv_hash_intr_ctrl_ier_get ag_drv_hash_intr_ctrl_ier_get
#define  bcmolt_drv_hash_intr_ctrl_itr_set ag_drv_hash_intr_ctrl_itr_set
#define  bcmolt_drv_hash_intr_ctrl_itr_get ag_drv_hash_intr_ctrl_itr_get
#define  bcmolt_drv_hash_debug_dbg0_get ag_drv_hash_debug_dbg0_get
#define  bcmolt_drv_hash_debug_dbg1_get ag_drv_hash_debug_dbg1_get
#define  bcmolt_drv_hash_debug_dbg2_get ag_drv_hash_debug_dbg2_get
#define  bcmolt_drv_hash_debug_dbg3_get ag_drv_hash_debug_dbg3_get
#define  bcmolt_drv_hash_debug_dbg4_get ag_drv_hash_debug_dbg4_get
#define  bcmolt_drv_hash_debug_dbg5_get ag_drv_hash_debug_dbg5_get
#define  bcmolt_drv_hash_debug_dbg6_get ag_drv_hash_debug_dbg6_get
#define  bcmolt_drv_hash_debug_dbg7_get ag_drv_hash_debug_dbg7_get
#define  bcmolt_drv_hash_debug_dbg8_get ag_drv_hash_debug_dbg8_get
#define  bcmolt_drv_hash_debug_dbg9_get ag_drv_hash_debug_dbg9_get
#define  bcmolt_drv_hash_debug_dbg10_get ag_drv_hash_debug_dbg10_get
#define  bcmolt_drv_hash_debug_dbg11_get ag_drv_hash_debug_dbg11_get
#define  bcmolt_drv_hash_debug_dbg12_get ag_drv_hash_debug_dbg12_get
#define  bcmolt_drv_hash_debug_dbg13_get ag_drv_hash_debug_dbg13_get
#define  bcmolt_drv_hash_debug_dbg14_get ag_drv_hash_debug_dbg14_get
#define  bcmolt_drv_hash_debug_dbg15_get ag_drv_hash_debug_dbg15_get
#define  bcmolt_drv_hash_debug_dbg16_get ag_drv_hash_debug_dbg16_get
#define  bcmolt_drv_hash_debug_dbg17_get ag_drv_hash_debug_dbg17_get
#define  bcmolt_drv_hash_debug_dbg18_get ag_drv_hash_debug_dbg18_get
#define  bcmolt_drv_hash_debug_dbg19_get ag_drv_hash_debug_dbg19_get
#define  bcmolt_drv_hash_debug_dbg20_get ag_drv_hash_debug_dbg20_get
#define  bcmolt_drv_hash_debug_dbg_sel_set ag_drv_hash_debug_dbg_sel_set
#define  bcmolt_drv_hash_debug_dbg_sel_get ag_drv_hash_debug_dbg_sel_get
#define  bcmolt_drv_hash_aging_ram_aging_set ag_drv_hash_aging_ram_aging_set
#define  bcmolt_drv_hash_aging_ram_aging_get ag_drv_hash_aging_ram_aging_get
#define  bcmolt_drv_hash_storm_ram_storm_set ag_drv_hash_storm_ram_storm_set
#define  bcmolt_drv_hash_storm_ram_storm_get ag_drv_hash_storm_ram_storm_get
#define  bcmolt_drv_hash_cam_context_ram_context_cam_set ag_drv_hash_cam_context_ram_context_cam_set
#define  bcmolt_drv_hash_cam_context_ram_context_cam_get ag_drv_hash_cam_context_ram_context_cam_get
#define  bcmolt_drv_hash_context_ram_context_set ag_drv_hash_context_ram_context_set
#define  bcmolt_drv_hash_context_ram_context_get ag_drv_hash_context_ram_context_get
#define  bcmolt_drv_hash_ram_hash_ram_set ag_drv_hash_ram_hash_ram_set
#define  bcmolt_drv_hash_ram_hash_ram_get ag_drv_hash_ram_hash_ram_get
#define  bcmolt_drv_hash_cli_init ag_drv_hash_cli_init

#endif /* #ifdef BCM_SUBSYSTEM_SWITCH */

#endif
