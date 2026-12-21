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


#ifndef _HSP_TX_PLOAM_AG_H_
#define _HSP_TX_PLOAM_AG_H_

#include "access_macros.h"
#include "bdmf_interface.h"
#ifdef USE_BDMF_SHELL
#include "bdmf_shell.h"
#endif
#include "rdp_common.h"

bdmf_error_t ag_drv_hsp_tx_ploam_tx_plm_0_buf_plm_set(uint32_t tx_plm_0_buf_plm_table, uint32_t value);
bdmf_error_t ag_drv_hsp_tx_ploam_tx_plm_0_buf_plm_get(uint32_t tx_plm_0_buf_plm_table, uint32_t *value);
bdmf_error_t ag_drv_hsp_tx_ploam_tx_plm_1_2_buf_plm_0_set(uint32_t tx_plm_1_2_buf_plm_0_table, uint32_t value);
bdmf_error_t ag_drv_hsp_tx_ploam_tx_plm_1_2_buf_plm_0_get(uint32_t tx_plm_1_2_buf_plm_0_table, uint32_t *value);
bdmf_error_t ag_drv_hsp_tx_ploam_tx_plm_1_2_buf_plm_1_set(uint32_t tx_plm_1_2_buf_plm_1_table, uint32_t value);
bdmf_error_t ag_drv_hsp_tx_ploam_tx_plm_1_2_buf_plm_1_get(uint32_t tx_plm_1_2_buf_plm_1_table, uint32_t *value);
bdmf_error_t ag_drv_hsp_tx_ploam_tx_plm_1_2_buf_plm_2_set(uint32_t tx_plm_1_2_buf_plm_2_table, uint32_t value);
bdmf_error_t ag_drv_hsp_tx_ploam_tx_plm_1_2_buf_plm_2_get(uint32_t tx_plm_1_2_buf_plm_2_table, uint32_t *value);
bdmf_error_t ag_drv_hsp_tx_ploam_tx_plm_1_2_buf_plm_3_set(uint32_t tx_plm_1_2_buf_plm_3_table, uint32_t value);
bdmf_error_t ag_drv_hsp_tx_ploam_tx_plm_1_2_buf_plm_3_get(uint32_t tx_plm_1_2_buf_plm_3_table, uint32_t *value);
bdmf_error_t ag_drv_hsp_tx_ploam_tx_plm_1_2_buf_plm_4_set(uint32_t tx_plm_1_2_buf_plm_4_table, uint32_t value);
bdmf_error_t ag_drv_hsp_tx_ploam_tx_plm_1_2_buf_plm_4_get(uint32_t tx_plm_1_2_buf_plm_4_table, uint32_t *value);
bdmf_error_t ag_drv_hsp_tx_ploam_tx_plm_1_2_buf_plm_5_set(uint32_t tx_plm_1_2_buf_plm_5_table, uint32_t value);
bdmf_error_t ag_drv_hsp_tx_ploam_tx_plm_1_2_buf_plm_5_get(uint32_t tx_plm_1_2_buf_plm_5_table, uint32_t *value);
bdmf_error_t ag_drv_hsp_tx_ploam_tx_plm_1_2_buf_plm_6_set(uint32_t tx_plm_1_2_buf_plm_6_table, uint32_t value);
bdmf_error_t ag_drv_hsp_tx_ploam_tx_plm_1_2_buf_plm_6_get(uint32_t tx_plm_1_2_buf_plm_6_table, uint32_t *value);
bdmf_error_t ag_drv_hsp_tx_ploam_tx_plm_1_2_buf_plm_7_set(uint32_t tx_plm_1_2_buf_plm_7_table, uint32_t value);
bdmf_error_t ag_drv_hsp_tx_ploam_tx_plm_1_2_buf_plm_7_get(uint32_t tx_plm_1_2_buf_plm_7_table, uint32_t *value);
bdmf_error_t ag_drv_hsp_tx_ploam_tx_plm_1_2_buf_plm_8_set(uint32_t tx_plm_1_2_buf_plm_8_table, uint32_t value);
bdmf_error_t ag_drv_hsp_tx_ploam_tx_plm_1_2_buf_plm_8_get(uint32_t tx_plm_1_2_buf_plm_8_table, uint32_t *value);
bdmf_error_t ag_drv_hsp_tx_ploam_tx_plm_1_2_buf_plm_9_set(uint32_t tx_plm_1_2_buf_plm_9_table, uint32_t value);
bdmf_error_t ag_drv_hsp_tx_ploam_tx_plm_1_2_buf_plm_9_get(uint32_t tx_plm_1_2_buf_plm_9_table, uint32_t *value);



#endif

