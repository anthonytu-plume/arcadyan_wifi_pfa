/*
   Copyright (c) 2026 Broadcom
   All Rights Reserved

    <:label-BRCM:2026:DUAL/GPL:standard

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


#ifndef _XRDP_DRV_TCAM_AG_H_
#define _XRDP_DRV_TCAM_AG_H_

#include <ru.h>
#include <bdmf_interface.h>
#include <rdp_common.h>

#ifdef USE_BDMF_SHELL
#include <bdmf_shell.h>
#endif


/**********************************************************************************************************************
 * ram_line: 
 *     .
 **********************************************************************************************************************/
bdmf_error_t ag_drv_tcam_cfg_dinm_set(uint8_t tcam_id, uint32_t cfg_dinm, uint32_t ram_line);
bdmf_error_t ag_drv_tcam_cfg_dinm_get(uint8_t tcam_id, uint32_t cfg_dinm, uint32_t *ram_line);

/**********************************************************************************************************************
 * ram_line: 
 *     .
 **********************************************************************************************************************/
bdmf_error_t ag_drv_tcam_cfg_blksel_set(uint8_t tcam_id, uint32_t cfg_blksel, uint32_t ram_line);
bdmf_error_t ag_drv_tcam_cfg_blksel_get(uint8_t tcam_id, uint32_t cfg_blksel, uint32_t *ram_line);

/**********************************************************************************************************************
 * ram_line: 
 *     .
 **********************************************************************************************************************/
bdmf_error_t ag_drv_tcam_cfg_tm_set(uint8_t tcam_id, uint32_t cfg_tm, uint32_t ram_line);
bdmf_error_t ag_drv_tcam_cfg_tm_get(uint8_t tcam_id, uint32_t cfg_tm, uint32_t *ram_line);

/**********************************************************************************************************************
 * cnt: 
 *     .
 **********************************************************************************************************************/
bdmf_error_t ag_drv_tcam_counters_searches_get(uint8_t tcam_id, uint32_t counters_searches, uint32_t *cnt);

/**********************************************************************************************************************
 * cnt: 
 *     .
 **********************************************************************************************************************/
bdmf_error_t ag_drv_tcam_counters_hits_get(uint8_t tcam_id, uint8_t tcam_idx, uint32_t *cnt);

/**********************************************************************************************************************
 * cmd: 
 *     .
 *     TRIGGERS_HW
 *     
 **********************************************************************************************************************/
bdmf_error_t ag_drv_tcam_tcam_mem_indirect_op_set(uint8_t tcam_id, uint8_t cmd);
bdmf_error_t ag_drv_tcam_tcam_mem_indirect_op_get(uint8_t tcam_id, uint8_t *cmd);

/**********************************************************************************************************************
 * done: 
 *     .
 *     CHANGED_BY_HW
 *     
 **********************************************************************************************************************/
bdmf_error_t ag_drv_tcam_tcam_mem_indirect_op_done_get(uint8_t tcam_id, bdmf_boolean *done);

/**********************************************************************************************************************
 * entry_addr: 
 *     Address of the entry
 *     TRIGGERS_HW
 *     
 * mem_id: 
 *     MEM_ID
 **********************************************************************************************************************/
bdmf_error_t ag_drv_tcam_tcam_mem_indirect_addr_set(uint8_t tcam_id, uint16_t entry_addr, uint8_t mem_id);
bdmf_error_t ag_drv_tcam_tcam_mem_indirect_addr_get(uint8_t tcam_id, uint16_t *entry_addr, uint8_t *mem_id);

/**********************************************************************************************************************
 * valid: 
 *     .
 *     
 *     
 **********************************************************************************************************************/
bdmf_error_t ag_drv_tcam_tcam_mem_indirect_valid_in_set(uint8_t tcam_id, uint8_t valid);
bdmf_error_t ag_drv_tcam_tcam_mem_indirect_valid_in_get(uint8_t tcam_id, uint8_t *valid);

/**********************************************************************************************************************
 * valid: 
 *     .
 *     TRIGGERS_HW
 *     
 **********************************************************************************************************************/
bdmf_error_t ag_drv_tcam_tcam_mem_indirect_valid_out_get(uint8_t tcam_id, uint8_t *valid);

/**********************************************************************************************************************
 * value: 
 *     .
 *     TRIGGERS_HW
 *     
 **********************************************************************************************************************/
bdmf_error_t ag_drv_tcam_tcam_mem_indirect_data_out_get(uint8_t tcam_id, uint8_t indirect_data, uint32_t *value);

/**********************************************************************************************************************
 * value: 
 *     .
 *     CHANGED_BY_HW
 *     
 **********************************************************************************************************************/
bdmf_error_t ag_drv_tcam_tcam_mem_indirect_data_in_set(uint8_t tcam_id, uint8_t indirect_data_in, uint32_t value);
bdmf_error_t ag_drv_tcam_tcam_mem_indirect_data_in_get(uint8_t tcam_id, uint8_t indirect_data_in, uint32_t *value);

/**********************************************************************************************************************
 * select_module: 
 *     selection
 *     
 **********************************************************************************************************************/
bdmf_error_t ag_drv_tcam_tcam_debug_bus_select_set(uint8_t tcam_id, uint8_t select_module);
bdmf_error_t ag_drv_tcam_tcam_debug_bus_select_get(uint8_t tcam_id, uint8_t *select_module);

/**********************************************************************************************************************
 * ram_line: 
 *     RAM_LINE
 **********************************************************************************************************************/
bdmf_error_t ag_drv_tcam_profiles_key_builder_offsets_set(uint8_t tcam_id, uint8_t instance, uint8_t profile_key_builder_offset, uint32_t ram_line);
bdmf_error_t ag_drv_tcam_profiles_key_builder_offsets_get(uint8_t tcam_id, uint8_t instance, uint8_t profile_key_builder_offset, uint32_t *ram_line);

/**********************************************************************************************************************
 * ram_line: 
 *     RAM_LINE
 **********************************************************************************************************************/
bdmf_error_t ag_drv_tcam_profiles_inner_shift_set(uint8_t tcam_id, uint8_t instance, uint8_t profile_inner_shift, uint32_t ram_line);
bdmf_error_t ag_drv_tcam_profiles_inner_shift_get(uint8_t tcam_id, uint8_t instance, uint8_t profile_inner_shift, uint32_t *ram_line);

/**********************************************************************************************************************
 * ram_line: 
 *     RAM_LINE
 **********************************************************************************************************************/
bdmf_error_t ag_drv_tcam_profiles_cntxin_sp_id_0_set(uint8_t tcam_id, uint8_t profile_sp_id, uint32_t ram_line);
bdmf_error_t ag_drv_tcam_profiles_cntxin_sp_id_0_get(uint8_t tcam_id, uint8_t profile_sp_id, uint32_t *ram_line);

/**********************************************************************************************************************
 * ram_line: 
 *     RAM_LINE
 **********************************************************************************************************************/
bdmf_error_t ag_drv_tcam_profiles_cntxin_sp_id_1_set(uint8_t tcam_id, uint8_t profile_sp_id, uint32_t ram_line);
bdmf_error_t ag_drv_tcam_profiles_cntxin_sp_id_1_get(uint8_t tcam_id, uint8_t profile_sp_id, uint32_t *ram_line);

/**********************************************************************************************************************
 * ram_line: 
 *     RAM_LINE
 **********************************************************************************************************************/
bdmf_error_t ag_drv_tcam_profiles_cntxin_mask_set(uint8_t tcam_id, uint8_t instance, uint8_t profile_cntxin_mask, uint32_t ram_line);
bdmf_error_t ag_drv_tcam_profiles_cntxin_mask_get(uint8_t tcam_id, uint8_t instance, uint8_t profile_cntxin_mask, uint32_t *ram_line);

/**********************************************************************************************************************
 * ram_line: 
 *     RAM_LINE
 **********************************************************************************************************************/
bdmf_error_t ag_drv_tcam_profiles_sp_mask_0_set(uint8_t tcam_id, uint8_t profile_sp_mask, uint32_t ram_line);
bdmf_error_t ag_drv_tcam_profiles_sp_mask_0_get(uint8_t tcam_id, uint8_t profile_sp_mask, uint32_t *ram_line);

/**********************************************************************************************************************
 * ram_line: 
 *     RAM_LINE
 **********************************************************************************************************************/
bdmf_error_t ag_drv_tcam_profiles_sp_mask_1_set(uint8_t tcam_id, uint8_t profile_sp_mask, uint32_t ram_line);
bdmf_error_t ag_drv_tcam_profiles_sp_mask_1_get(uint8_t tcam_id, uint8_t profile_sp_mask, uint32_t *ram_line);

/**********************************************************************************************************************
 * ram_line: 
 *     RAM_LINE
 **********************************************************************************************************************/
bdmf_error_t ag_drv_tcam_profiles_sp_mask_2_set(uint8_t tcam_id, uint8_t profile_sp_mask, uint32_t ram_line);
bdmf_error_t ag_drv_tcam_profiles_sp_mask_2_get(uint8_t tcam_id, uint8_t profile_sp_mask, uint32_t *ram_line);

/**********************************************************************************************************************
 * ram_line: 
 *     RAM_LINE
 **********************************************************************************************************************/
bdmf_error_t ag_drv_tcam_profiles_sp_mask_3_set(uint8_t tcam_id, uint8_t profile_sp_mask, uint32_t ram_line);
bdmf_error_t ag_drv_tcam_profiles_sp_mask_3_get(uint8_t tcam_id, uint8_t profile_sp_mask, uint32_t *ram_line);

/**********************************************************************************************************************
 * ram_line: 
 *     RAM_LINE
 **********************************************************************************************************************/
bdmf_error_t ag_drv_tcam_profiles_rslt_mux_0_set(uint8_t tcam_id, uint8_t profile_rslt_mux, uint32_t ram_line);
bdmf_error_t ag_drv_tcam_profiles_rslt_mux_0_get(uint8_t tcam_id, uint8_t profile_rslt_mux, uint32_t *ram_line);

/**********************************************************************************************************************
 * ram_line: 
 *     RAM_LINE
 **********************************************************************************************************************/
bdmf_error_t ag_drv_tcam_profiles_rslt_mux_1_set(uint8_t tcam_id, uint8_t profile_rslt_mux, uint32_t ram_line);
bdmf_error_t ag_drv_tcam_profiles_rslt_mux_1_get(uint8_t tcam_id, uint8_t profile_rslt_mux, uint32_t *ram_line);

/**********************************************************************************************************************
 * ram_line: 
 *     RAM_LINE
 **********************************************************************************************************************/
bdmf_error_t ag_drv_tcam_profiles_rslt_mux_2_set(uint8_t tcam_id, uint8_t profile_rslt_mux, uint32_t ram_line);
bdmf_error_t ag_drv_tcam_profiles_rslt_mux_2_get(uint8_t tcam_id, uint8_t profile_rslt_mux, uint32_t *ram_line);

/**********************************************************************************************************************
 * ram_line: 
 *     RAM_LINE
 **********************************************************************************************************************/
bdmf_error_t ag_drv_tcam_profiles_rslt_mux_3_set(uint8_t tcam_id, uint8_t profile_rslt_mux, uint32_t ram_line);
bdmf_error_t ag_drv_tcam_profiles_rslt_mux_3_get(uint8_t tcam_id, uint8_t profile_rslt_mux, uint32_t *ram_line);

/**********************************************************************************************************************
 * ram_line: 
 *     RAM_LINE
 **********************************************************************************************************************/
bdmf_error_t ag_drv_tcam_profiles_rslt_builder_set(uint8_t tcam_id, uint8_t instance, uint8_t profile_rslt_builder, uint32_t ram_line);
bdmf_error_t ag_drv_tcam_profiles_rslt_builder_get(uint8_t tcam_id, uint8_t instance, uint8_t profile_rslt_builder, uint32_t *ram_line);

/**********************************************************************************************************************
 * en: 
 *     EN
 **********************************************************************************************************************/
bdmf_error_t ag_drv_tcam_profiles_tcam_concat_set(uint8_t tcam_id, uint8_t profile_tcam_concat, uint16_t en);
bdmf_error_t ag_drv_tcam_profiles_tcam_concat_get(uint8_t tcam_id, uint8_t profile_tcam_concat, uint16_t *en);

#ifdef USE_BDMF_SHELL
enum
{
    cli_tcam_cfg_dinm,
    cli_tcam_cfg_blksel,
    cli_tcam_cfg_tm,
    cli_tcam_counters_searches,
    cli_tcam_counters_hits,
    cli_tcam_tcam_mem_indirect_op,
    cli_tcam_tcam_mem_indirect_op_done,
    cli_tcam_tcam_mem_indirect_addr,
    cli_tcam_tcam_mem_indirect_valid_in,
    cli_tcam_tcam_mem_indirect_valid_out,
    cli_tcam_tcam_mem_indirect_data_out,
    cli_tcam_tcam_mem_indirect_data_in,
    cli_tcam_tcam_debug_bus_select,
    cli_tcam_profiles_key_builder_offsets,
    cli_tcam_profiles_inner_shift,
    cli_tcam_profiles_cntxin_sp_id_0,
    cli_tcam_profiles_cntxin_sp_id_1,
    cli_tcam_profiles_cntxin_mask,
    cli_tcam_profiles_sp_mask_0,
    cli_tcam_profiles_sp_mask_1,
    cli_tcam_profiles_sp_mask_2,
    cli_tcam_profiles_sp_mask_3,
    cli_tcam_profiles_rslt_mux_0,
    cli_tcam_profiles_rslt_mux_1,
    cli_tcam_profiles_rslt_mux_2,
    cli_tcam_profiles_rslt_mux_3,
    cli_tcam_profiles_rslt_builder,
    cli_tcam_profiles_tcam_concat,
};

int bcm_tcam_cli_get(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms);
bdmfmon_handle_t ag_drv_tcam_cli_init(bdmfmon_handle_t root_dir);

#endif
#endif
