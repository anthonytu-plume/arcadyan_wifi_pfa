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


#ifndef _HSP_TX_ENC_AG_H_
#define _HSP_TX_ENC_AG_H_

#include "access_macros.h"
#include "bdmf_interface.h"
#ifdef USE_BDMF_SHELL
#include "bdmf_shell.h"
#endif
#include "rdp_common.h"


/**************************************************************************************************/
/* key_1_valid: Key_1_valid - Valid indication for the first key                                  */
/* key_2_valid: Key_2_valid - Valid indication for the second key                                 */
/* key_sel: Key_select - Configuration which key to be used 0 or 1                                */
/* key_1_type: Key_1_type - 0-AES1281-AES2562-SM43-CAMELLIA1284-CAMELLIA256                       */
/* key_2_type: Key_2_type - 0-AES1281-AES2562-SM43-CAMELLIA1284-CAMELLIA256                       */
/**************************************************************************************************/
typedef struct
{
    bdmf_boolean key_1_valid;
    bdmf_boolean key_2_valid;
    bdmf_boolean key_sel;
    uint8_t key_1_type;
    uint8_t key_2_type;
} hsp_tx_enc_key_cfg_onu1;


/**************************************************************************************************/
/* key_1_valid: Key_1_valid - Valid indication for the first key                                  */
/* key_2_valid: Key_2_valid - Valid indication for the second key                                 */
/* key_sel: Key_select - Configuration which key to be used 0 or 1                                */
/* key_1_type: Key_1_type - 0-AES1281-AES2562-SM43-CAMELLIA1284-CAMELLIA256                       */
/* key_2_type: Key_2_type - 0-AES1281-AES2562-SM43-CAMELLIA1284-CAMELLIA256                       */
/**************************************************************************************************/
typedef struct
{
    bdmf_boolean key_1_valid;
    bdmf_boolean key_2_valid;
    bdmf_boolean key_sel;
    uint8_t key_1_type;
    uint8_t key_2_type;
} hsp_tx_enc_key_cfg_onu2;

bdmf_error_t ag_drv_hsp_tx_enc_key_cfg_onu1_set(const hsp_tx_enc_key_cfg_onu1 *key_cfg_onu1);
bdmf_error_t ag_drv_hsp_tx_enc_key_cfg_onu1_get(hsp_tx_enc_key_cfg_onu1 *key_cfg_onu1);
bdmf_error_t ag_drv_hsp_tx_enc_key_cfg_onu2_set(const hsp_tx_enc_key_cfg_onu2 *key_cfg_onu2);
bdmf_error_t ag_drv_hsp_tx_enc_key_cfg_onu2_get(hsp_tx_enc_key_cfg_onu2 *key_cfg_onu2);
bdmf_error_t ag_drv_hsp_tx_enc_ploam_load_set(bdmf_boolean ploamik_onu1, bdmf_boolean ploamik_onu2, bdmf_boolean ploamik_bcst);
bdmf_error_t ag_drv_hsp_tx_enc_ploam_load_get(bdmf_boolean *ploamik_onu1, bdmf_boolean *ploamik_onu2, bdmf_boolean *ploamik_bcst);
bdmf_error_t ag_drv_hsp_tx_enc_crypto_cnt_inc_cfg_set(bdmf_boolean op);
bdmf_error_t ag_drv_hsp_tx_enc_crypto_cnt_inc_cfg_get(bdmf_boolean *op);
bdmf_error_t ag_drv_hsp_tx_enc_pyld_enc_key1_onu1_set(uint32_t pyld_enc_key1_onu1_table, uint32_t value);
bdmf_error_t ag_drv_hsp_tx_enc_pyld_enc_key1_onu1_get(uint32_t pyld_enc_key1_onu1_table, uint32_t *value);
bdmf_error_t ag_drv_hsp_tx_enc_pyld_enc_key2_onu1_set(uint32_t pyld_enc_key2_onu1_table, uint32_t value);
bdmf_error_t ag_drv_hsp_tx_enc_pyld_enc_key2_onu1_get(uint32_t pyld_enc_key2_onu1_table, uint32_t *value);
bdmf_error_t ag_drv_hsp_tx_enc_pyld_enc_key1_onu2_set(uint32_t pyld_enc_key1_onu2_table, uint32_t value);
bdmf_error_t ag_drv_hsp_tx_enc_pyld_enc_key1_onu2_get(uint32_t pyld_enc_key1_onu2_table, uint32_t *value);
bdmf_error_t ag_drv_hsp_tx_enc_pyld_enc_key2_onu2_set(uint32_t pyld_enc_key2_onu2_table, uint32_t value);
bdmf_error_t ag_drv_hsp_tx_enc_pyld_enc_key2_onu2_get(uint32_t pyld_enc_key2_onu2_table, uint32_t *value);
bdmf_error_t ag_drv_hsp_tx_enc_ploamik_onu1_set(uint32_t ploamik_onu1_table, uint32_t value);
bdmf_error_t ag_drv_hsp_tx_enc_ploamik_onu1_get(uint32_t ploamik_onu1_table, uint32_t *value);
bdmf_error_t ag_drv_hsp_tx_enc_ploamik_onu2_set(uint32_t ploamik_onu2_table, uint32_t value);
bdmf_error_t ag_drv_hsp_tx_enc_ploamik_onu2_get(uint32_t ploamik_onu2_table, uint32_t *value);
bdmf_error_t ag_drv_hsp_tx_enc_ploamik_dflt_set(uint32_t ploamik_dflt_table, uint32_t value);
bdmf_error_t ag_drv_hsp_tx_enc_ploamik_dflt_get(uint32_t ploamik_dflt_table, uint32_t *value);
bdmf_error_t ag_drv_hsp_tx_enc_cmac_k2_onu1_0_set(uint32_t value);
bdmf_error_t ag_drv_hsp_tx_enc_cmac_k2_onu1_0_get(uint32_t *value);
bdmf_error_t ag_drv_hsp_tx_enc_cmac_k2_onu1_1_set(uint32_t value);
bdmf_error_t ag_drv_hsp_tx_enc_cmac_k2_onu1_1_get(uint32_t *value);
bdmf_error_t ag_drv_hsp_tx_enc_cmac_k2_onu1_2_set(uint32_t value);
bdmf_error_t ag_drv_hsp_tx_enc_cmac_k2_onu1_2_get(uint32_t *value);
bdmf_error_t ag_drv_hsp_tx_enc_cmac_k2_onu1_3_set(uint32_t value);
bdmf_error_t ag_drv_hsp_tx_enc_cmac_k2_onu1_3_get(uint32_t *value);
bdmf_error_t ag_drv_hsp_tx_enc_cmac_k2_onu2_0_set(uint32_t value);
bdmf_error_t ag_drv_hsp_tx_enc_cmac_k2_onu2_0_get(uint32_t *value);
bdmf_error_t ag_drv_hsp_tx_enc_cmac_k2_onu2_1_set(uint32_t value);
bdmf_error_t ag_drv_hsp_tx_enc_cmac_k2_onu2_1_get(uint32_t *value);
bdmf_error_t ag_drv_hsp_tx_enc_cmac_k2_onu2_2_set(uint32_t value);
bdmf_error_t ag_drv_hsp_tx_enc_cmac_k2_onu2_2_get(uint32_t *value);
bdmf_error_t ag_drv_hsp_tx_enc_cmac_k2_onu2_3_set(uint32_t value);
bdmf_error_t ag_drv_hsp_tx_enc_cmac_k2_onu2_3_get(uint32_t *value);
bdmf_error_t ag_drv_hsp_tx_enc_cmac_k2_dflt_0_set(uint32_t value);
bdmf_error_t ag_drv_hsp_tx_enc_cmac_k2_dflt_0_get(uint32_t *value);
bdmf_error_t ag_drv_hsp_tx_enc_cmac_k2_dflt_1_set(uint32_t value);
bdmf_error_t ag_drv_hsp_tx_enc_cmac_k2_dflt_1_get(uint32_t *value);
bdmf_error_t ag_drv_hsp_tx_enc_cmac_k2_dflt_2_set(uint32_t value);
bdmf_error_t ag_drv_hsp_tx_enc_cmac_k2_dflt_2_get(uint32_t *value);
bdmf_error_t ag_drv_hsp_tx_enc_cmac_k2_dflt_3_set(uint32_t value);
bdmf_error_t ag_drv_hsp_tx_enc_cmac_k2_dflt_3_get(uint32_t *value);


#endif

