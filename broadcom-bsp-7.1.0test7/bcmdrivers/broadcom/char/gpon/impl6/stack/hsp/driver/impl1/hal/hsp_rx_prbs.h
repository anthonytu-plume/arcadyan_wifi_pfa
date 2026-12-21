/*
* <:copyright-BRCM:2025:proprietary:gpon
* 
*    Copyright (c) 2025 Broadcom 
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

#ifndef _HSP_RX_PRBS_AG_H_
#define _HSP_RX_PRBS_AG_H_

#include "access_macros.h"
#include "bdmf_interface.h"
#ifdef USE_BDMF_SHELL
#include "bdmf_shell.h"
#endif
#include "rdp_common.h"

typedef struct
{
    bdmf_boolean en;
    bdmf_boolean bit_swap_en;
    bdmf_boolean bit_inv_en;
    bdmf_boolean stuck_at_failed;
    bdmf_boolean lock_interval_en;
    uint8_t poly;
} hsp_rx_prbs_cfg;

typedef struct
{
    uint16_t num_words_to_chk;
    uint16_t num_tries;
    uint16_t max_errors;
} hsp_rx_prbs_cfg_search;

typedef struct
{
    uint8_t state;
    bdmf_boolean load_seed_failed;
    bdmf_boolean failed_to_achieve_lock;
    bdmf_boolean enters_lock_state;
    bdmf_boolean exit_lock_state;
    bdmf_boolean at_least_one_error_comp_seq;
    bdmf_boolean at_least_one_error_locked;
    bdmf_boolean error_acc_sat_comp_seq;
    bdmf_boolean error_acc_sat_locked;
    bdmf_boolean error_acc_sat_failed;
} hsp_rx_prbs_status;

typedef struct
{
    bdmf_boolean clr;
    bdmf_boolean man_ber_cap;
} hsp_rx_prbs_cmd;

bdmf_error_t ag_drv_hsp_rx_prbs_cfg_set(const hsp_rx_prbs_cfg *cfg);
bdmf_error_t ag_drv_hsp_rx_prbs_cfg_get(hsp_rx_prbs_cfg *cfg);

bdmf_error_t ag_drv_hsp_rx_prbs_cfg_search_set(const hsp_rx_prbs_cfg_search *search);
bdmf_error_t ag_drv_hsp_rx_prbs_cfg_search_get(hsp_rx_prbs_cfg_search *search);

bdmf_error_t ag_drv_hsp_rx_prbs_cfg_lock_interval_0_set(uint32_t interval);
bdmf_error_t ag_drv_hsp_rx_prbs_cfg_lock_interval_0_get(uint32_t *interval);

bdmf_error_t ag_drv_hsp_rx_prbs_cfg_lock_interval_1_set(uint8_t interval);
bdmf_error_t ag_drv_hsp_rx_prbs_cfg_lock_interval_1_get(uint8_t *interval);

bdmf_error_t ag_drv_hsp_rx_prbs_cfg_lock_exit_max_errors_0_set(uint32_t max_errors);
bdmf_error_t ag_drv_hsp_rx_prbs_cfg_lock_exit_max_errors_0_get(uint32_t *max_errors);

bdmf_error_t ag_drv_hsp_rx_prbs_cfg_lock_exit_max_errors_1_set(uint16_t max_errors);
bdmf_error_t ag_drv_hsp_rx_prbs_cfg_lock_exit_max_errors_1_get(uint16_t *max_errors);

bdmf_error_t ag_drv_hsp_rx_prbs_error_acc_get(uint32_t *acc);

bdmf_error_t ag_drv_hsp_rx_prbs_error_acc_lock_exit_get(uint32_t *acc);

bdmf_error_t ag_drv_hsp_rx_prbs_num_words_lock_exit_get(uint32_t *val);

bdmf_error_t ag_drv_hsp_rx_prbs_status_get(hsp_rx_prbs_status *status);

bdmf_error_t ag_drv_hsp_rx_prbs_cmd_set(const hsp_rx_prbs_cmd *cmd);
bdmf_error_t ag_drv_hsp_rx_prbs_cmd_get(hsp_rx_prbs_cmd *cmd);

#endif /* _HSP_RX_PRBS_AG_H_ */
