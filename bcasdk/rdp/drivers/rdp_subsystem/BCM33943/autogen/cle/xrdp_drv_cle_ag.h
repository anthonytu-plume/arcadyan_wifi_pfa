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


#ifndef _XRDP_DRV_CLE_AG_H_
#define _XRDP_DRV_CLE_AG_H_

#include <ru.h>
#include <bdmf_interface.h>
#include <rdp_common.h>

#ifdef USE_BDMF_SHELL
#include <bdmf_shell.h>
#endif


/**********************************************************************************************************************
 * enable: 
 *     Enable for this block
 **********************************************************************************************************************/
bdmf_error_t ag_drv_cle_cl_block_set(uint8_t cle_id, uint16_t block_idx, bdmf_boolean enable);
bdmf_error_t ag_drv_cle_cl_block_get(uint8_t cle_id, uint16_t block_idx, bdmf_boolean *enable);

/**********************************************************************************************************************
 * init: 
 *     HW Initialize CLE Block Memories to 0
 * max_cycles: 
 *     Maximum Cycles allowed for compare before erroring.  Disabled with 0
 * spare: 
 *     Spare
 **********************************************************************************************************************/
bdmf_error_t ag_drv_cle_ctrl_set(uint8_t cle_id, bdmf_boolean init, uint16_t max_cycles, uint16_t spare);
bdmf_error_t ag_drv_cle_ctrl_get(uint8_t cle_id, bdmf_boolean *init, uint16_t *max_cycles, uint16_t *spare);

/**********************************************************************************************************************
 * update: 
 *     Update Index and Enable Values
 **********************************************************************************************************************/
bdmf_error_t ag_drv_cle_update_set(uint8_t cle_id, bdmf_boolean update);
bdmf_error_t ag_drv_cle_update_get(uint8_t cle_id, bdmf_boolean *update);

/**********************************************************************************************************************
 * init_done: 
 *     HW Initialiation Done
 * busy_check: 
 *     indicating that all written values have taken affect and it's safe to make further changes to entries.  Note that SW is required to clear this bit by writing a 0 to it after each use (ie. before using again).  This is due to an artifact of the way rdb registers are generated."
 **********************************************************************************************************************/
bdmf_error_t ag_drv_cle_status_set(uint8_t cle_id, bdmf_boolean init_done, bdmf_boolean busy_check);
bdmf_error_t ag_drv_cle_status_get(uint8_t cle_id, bdmf_boolean *init_done, bdmf_boolean *busy_check);

/**********************************************************************************************************************
 * entry_hi: 
 *     register is unused.
 * entry_lo: 
 *     "The lowest index classifier in this group.
 **********************************************************************************************************************/
bdmf_error_t ag_drv_cle_grp_config_set(uint8_t cle_id, uint8_t grp_idx, uint16_t entry_hi, uint16_t entry_lo);
bdmf_error_t ag_drv_cle_grp_config_get(uint8_t cle_id, uint8_t grp_idx, uint16_t *entry_hi, uint16_t *entry_lo);

/**********************************************************************************************************************
 * cmd_err: 
 *     Indicates an illegal command has been detected
 * timeout_err: 
 *     Indicates compare took longer than expected maximum
 **********************************************************************************************************************/
bdmf_error_t ag_drv_cle_int_status_set(uint8_t cle_id, bdmf_boolean cmd_err, bdmf_boolean timeout_err);
bdmf_error_t ag_drv_cle_int_status_get(uint8_t cle_id, bdmf_boolean *cmd_err, bdmf_boolean *timeout_err);

/**********************************************************************************************************************
 * cmd_err: 
 *     Indicates an illegal command has been detected
 * timeout_err: 
 *     Indicates compare took longer than expected maximum
 **********************************************************************************************************************/
bdmf_error_t ag_drv_cle_int_mask_set(uint8_t cle_id, bdmf_boolean cmd_err, bdmf_boolean timeout_err);
bdmf_error_t ag_drv_cle_int_mask_get(uint8_t cle_id, bdmf_boolean *cmd_err, bdmf_boolean *timeout_err);

/**********************************************************************************************************************
 * cmd_stop: 
 *     Force immediate stop of all classifer compares
 * cmd_disable: 
 *     Disable Command Processing.  Can be used if there are issues with
 *     memory programming while compares are on-going.  In order to use
 *     program this bit then use normal busy_check to ensure the
 *     engine is disabled.
 **********************************************************************************************************************/
bdmf_error_t ag_drv_cle_ctrl_1_set(uint8_t cle_id, bdmf_boolean cmd_stop, bdmf_boolean cmd_disable);
bdmf_error_t ag_drv_cle_ctrl_1_get(uint8_t cle_id, bdmf_boolean *cmd_stop, bdmf_boolean *cmd_disable);

/**********************************************************************************************************************
 * debug: 
 *     DEBUG
 **********************************************************************************************************************/
bdmf_error_t ag_drv_cle_sts_set(uint8_t cle_id, uint32_t debug);
bdmf_error_t ag_drv_cle_sts_get(uint8_t cle_id, uint32_t *debug);

/**********************************************************************************************************************
 * key: 
 *     KEY Bytes
 **********************************************************************************************************************/
bdmf_error_t ag_drv_cle_key_set(uint8_t cle_id, uint8_t word_idx, uint32_t key);
bdmf_error_t ag_drv_cle_key_get(uint8_t cle_id, uint8_t word_idx, uint32_t *key);

/**********************************************************************************************************************
 * debug: 
 *     DEBUG
 **********************************************************************************************************************/
bdmf_error_t ag_drv_cle_sts_block_set(uint8_t cle_id, uint16_t block_idx, uint32_t debug);
bdmf_error_t ag_drv_cle_sts_block_get(uint8_t cle_id, uint16_t block_idx, uint32_t *debug);

/**********************************************************************************************************************
 * data: 
 *     Classifier header or field data structure
 **********************************************************************************************************************/
bdmf_error_t ag_drv_cle_data_set(uint8_t cle_id, uint32_t mem_idx, uint32_t data);
bdmf_error_t ag_drv_cle_data_get(uint8_t cle_id, uint32_t mem_idx, uint32_t *data);

#ifdef USE_BDMF_SHELL
enum
{
    cli_cle_cl_block,
    cli_cle_ctrl,
    cli_cle_update,
    cli_cle_status,
    cli_cle_grp_config,
    cli_cle_int_status,
    cli_cle_int_mask,
    cli_cle_ctrl_1,
    cli_cle_sts,
    cli_cle_key,
    cli_cle_sts_block,
    cli_cle_data,
};

int bcm_cle_cli_get(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms);
bdmfmon_handle_t ag_drv_cle_cli_init(bdmfmon_handle_t root_dir);

#endif
#endif
