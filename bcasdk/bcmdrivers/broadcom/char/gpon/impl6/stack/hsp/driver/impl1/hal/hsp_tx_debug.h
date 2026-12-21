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


#ifndef _HSP_TX_DEBUG_AG_H_
#define _HSP_TX_DEBUG_AG_H_

#include "access_macros.h"
#include "bdmf_interface.h"
#ifdef USE_BDMF_SHELL
#include "bdmf_shell.h"
#endif
#include "rdp_common.h"


/**************************************************************************************************/
/* qu: Queue - Queue num up stream                                                                */
/* ploamu: PLOAMu - Ploam up stream flag                                                          */
/* dbru: DBRu - DBRu flag                                                                         */
/* fwi: FWI - Force Wakeup Indication                                                             */
/* profile: Porofile - Profile number                                                             */
/**************************************************************************************************/
typedef struct
{
    uint8_t qu;
    bdmf_boolean ploamu;
    bdmf_boolean dbru;
    bdmf_boolean fwi;
    uint8_t profile;
} hsp_tx_debug_misc_alloc_cfg_1;


/**************************************************************************************************/
/* err_num: error_num - Number of XGEM headers in which the an error will be injected.This number */
/*           is relevant only if setting the error_valid bit.                                     */
/* ef: error_force - Error force.As long as this bit is set the configured will be injected into  */
/*     every XGEM header generated.                                                               */
/* ev: error_valid - Error valid. This bit is write clear.When set to 1, ENUM x XGEM headers will */
/*      include the error.When reading a value of one it means that not all errors were injected. */
/* etype: error_type - Configuration of the field that will be subjected to the error injection.0 */
/*         - HEC1 - LF2 - Port-ID3 - Key index4 - PLI                                             */
/* emask: error_mask - If error type = HEC, error_mask[13:0] bits are xored with the correct HEC  */
/*        result.If error type = LF, error_mask[0] bit is xored with the correct LF bit.If error  */
/*        type = Port-ID, error_mask[15:0] bits are used instead of the correct port-ID.If error_ */
/*        type = PLI, error_mask[13:0] bits are use instead of the correct PLI                    */
/**************************************************************************************************/
typedef struct
{
    uint16_t err_num;
    bdmf_boolean ef;
    bdmf_boolean ev;
    uint8_t etype;
    uint16_t emask;
} hsp_tx_debug_xgem_head_err_inj;


/**************************************************************************************************/
/* sm4_oflw_latch: sm4_oflw_latch - SM4 Over flow  latch                                          */
/* cam_oflw_latch: cam_oflw_latch - CAM Over flow latch                                           */
/* aes_oflw_latch: aes_oflw_latch - AES Over flow latch                                           */
/* sm4_oflw: sm4_oflw - SM4 Over flow                                                             */
/* cam_oflw: cam_oflw - CAM Over flow                                                             */
/* aes_oflw: aes_oflw - AES Over flow                                                             */
/* aes_machine_rdy: aes_machine_rdy - Each bit represents the readiness of an AES machine         */
/**************************************************************************************************/
typedef struct
{
    bdmf_boolean sm4_oflw_latch;
    bdmf_boolean cam_oflw_latch;
    bdmf_boolean aes_oflw_latch;
    bdmf_boolean sm4_oflw;
    bdmf_boolean cam_oflw;
    bdmf_boolean aes_oflw;
    uint8_t aes_machine_rdy;
} hsp_tx_debug_mic_crypto_diag;


/**************************************************************************************************/
/* sm4_oflw_latch: sm4_oflw_latch - SM4 Over flow  latch                                          */
/* cam_oflw_latch: cam_oflw_latch - CAM Over flow latch                                           */
/* aes_oflw_latch: aes_oflw_latch - AES Over flow latch                                           */
/* sm4_oflw: sm4_oflw - SM4 Over flow                                                             */
/* cam_oflw: cam_oflw - CAM Over flow                                                             */
/* aes_oflw: aes_oflw - AES Over flow                                                             */
/* aes_machine_rdy: aes_machine_rdy - Each bit represents the readiness of an AES machine         */
/**************************************************************************************************/
typedef struct
{
    bdmf_boolean sm4_oflw_latch;
    bdmf_boolean cam_oflw_latch;
    bdmf_boolean aes_oflw_latch;
    bdmf_boolean sm4_oflw;
    bdmf_boolean cam_oflw;
    bdmf_boolean aes_oflw;
    uint32_t aes_machine_rdy;
} hsp_tx_debug_crypto_diag;


/**************************************************************************************************/
/* tx_en: tx_en - Enable PRBS Tx pattern generator.When TX_EN is set low please set low also TX_E */
/*        RR_INJ_EN.                                                                              */
/* tx_bit_swap_en: tx_bit_swap_en - Enable data output bit swapping                               */
/* tx_bit_inv_en: tx_bit_inv_en - Enable data output bit inversion                                */
/* tx_fixed_pat_en: tx_fixed_pat_en - Enable fixed pattern output                                 */
/* tx_err_inj_en: tx_err_inj_en - Enable error injection on PRBS pattern.Use Mask1 and MAsk2 for  */
/*                error pattern.                                                                  */
/* tx_err_inj_periodic_en: tx_err_inj_periodic_en - Enable periodic error injection               */
/* tx_err_mask1_mask2_interleaved_en: tx_err_mask1_mask2_interleaved_en - Enable interleaving bet */
/*                                    ween mask1 and mask2                                        */
/* tx_err_inj_fixed_combined_en: tx_err_inj_fixed_combined_en - Enable for combined fixed pattern */
/*                                and PRBS.PRBS_TX_ERR_MASK1 is used for choosing which bits are  */
/*                               driven by fixed pattern and which bits are driven by PRBS value. */
/* tx_poly: tx_poly - configure the PRBS polynomial:0 = PRBS71 = PRBS92 = PRBS113 = PRBS154 = PRB */
/*          S235 = PRBS316 = PRBS58                                                               */
/**************************************************************************************************/
typedef struct
{
    bdmf_boolean tx_en;
    bdmf_boolean tx_bit_swap_en;
    bdmf_boolean tx_bit_inv_en;
    bdmf_boolean tx_fixed_pat_en;
    bdmf_boolean tx_err_inj_en;
    bdmf_boolean tx_err_inj_periodic_en;
    bdmf_boolean tx_err_mask1_mask2_interleaved_en;
    bdmf_boolean tx_err_inj_fixed_combined_en;
    uint8_t tx_poly;
} hsp_tx_debug_prbs_tx_cfg;

bdmf_error_t ag_drv_hsp_tx_debug_misc_alloc_cfg_0_set(uint16_t grant_size, uint16_t start);
bdmf_error_t ag_drv_hsp_tx_debug_misc_alloc_cfg_0_get(uint16_t *grant_size, uint16_t *start);
bdmf_error_t ag_drv_hsp_tx_debug_misc_alloc_cfg_1_set(const hsp_tx_debug_misc_alloc_cfg_1 *misc_alloc_cfg_1);
bdmf_error_t ag_drv_hsp_tx_debug_misc_alloc_cfg_1_get(hsp_tx_debug_misc_alloc_cfg_1 *misc_alloc_cfg_1);
bdmf_error_t ag_drv_hsp_tx_debug_misc_data_cfg_set(uint32_t value);
bdmf_error_t ag_drv_hsp_tx_debug_misc_data_cfg_get(uint32_t *value);
bdmf_error_t ag_drv_hsp_tx_debug_misc_pd_cfg_set(uint16_t packet_len, bdmf_boolean crc, bdmf_boolean enc, uint16_t pid);
bdmf_error_t ag_drv_hsp_tx_debug_misc_pd_cfg_get(uint16_t *packet_len, bdmf_boolean *crc, bdmf_boolean *enc, uint16_t *pid);
bdmf_error_t ag_drv_hsp_tx_debug_misc_frm_cnt_0_set(uint32_t value);
bdmf_error_t ag_drv_hsp_tx_debug_misc_frm_cnt_0_get(uint32_t *value);
bdmf_error_t ag_drv_hsp_tx_debug_misc_frm_cnt_1_set(uint32_t value);
bdmf_error_t ag_drv_hsp_tx_debug_misc_frm_cnt_1_get(uint32_t *value);
bdmf_error_t ag_drv_hsp_tx_debug_bip_err_inj_cfg_set(uint16_t bipenum, bdmf_boolean bipev, bdmf_boolean bipef);
bdmf_error_t ag_drv_hsp_tx_debug_bip_err_inj_cfg_get(uint16_t *bipenum, bdmf_boolean *bipev, bdmf_boolean *bipef);
bdmf_error_t ag_drv_hsp_tx_debug_bip_err_inj_msk_set(uint32_t bipm);
bdmf_error_t ag_drv_hsp_tx_debug_bip_err_inj_msk_get(uint32_t *bipm);
bdmf_error_t ag_drv_hsp_tx_debug_plm0_rd_data_get(uint32_t plm0_rd_data_table, uint32_t *value);
bdmf_error_t ag_drv_hsp_tx_debug_dbg_dv_ctrl_set(bdmf_boolean man_dv, bdmf_boolean dv);
bdmf_error_t ag_drv_hsp_tx_debug_dbg_dv_ctrl_get(bdmf_boolean *man_dv, bdmf_boolean *dv);
bdmf_error_t ag_drv_hsp_tx_debug_lst_spr_frm_cnt_get(uint32_t *value);
bdmf_error_t ag_drv_hsp_tx_debug_onu_tx_rev_get(uint16_t *year, uint8_t *month, uint8_t *day);
bdmf_error_t ag_drv_hsp_tx_debug_xgem_head_err_inj_set(const hsp_tx_debug_xgem_head_err_inj *xgem_head_err_inj);
bdmf_error_t ag_drv_hsp_tx_debug_xgem_head_err_inj_get(hsp_tx_debug_xgem_head_err_inj *xgem_head_err_inj);
bdmf_error_t ag_drv_hsp_tx_debug_din_match_set(uint32_t value);
bdmf_error_t ag_drv_hsp_tx_debug_din_match_get(uint32_t *value);
bdmf_error_t ag_drv_hsp_tx_debug_dout_match_set(uint32_t value);
bdmf_error_t ag_drv_hsp_tx_debug_dout_match_get(uint32_t *value);
bdmf_error_t ag_drv_hsp_tx_debug_dmatch_stat_set(bdmf_boolean dinm, bdmf_boolean doutm);
bdmf_error_t ag_drv_hsp_tx_debug_dmatch_stat_get(bdmf_boolean *dinm, bdmf_boolean *doutm);
bdmf_error_t ag_drv_hsp_tx_debug_xgem_h0_err_mask_set(uint32_t val);
bdmf_error_t ag_drv_hsp_tx_debug_xgem_h0_err_mask_get(uint32_t *val);
bdmf_error_t ag_drv_hsp_tx_debug_xgem_h1_err_mask_set(uint32_t val);
bdmf_error_t ag_drv_hsp_tx_debug_xgem_h1_err_mask_get(uint32_t *val);
bdmf_error_t ag_drv_hsp_tx_debug_mic_crypto_diag_get(hsp_tx_debug_mic_crypto_diag *mic_crypto_diag);
bdmf_error_t ag_drv_hsp_tx_debug_crypto_diag_get(hsp_tx_debug_crypto_diag *crypto_diag);
bdmf_error_t ag_drv_hsp_tx_debug_prbs_tx_cfg_set(const hsp_tx_debug_prbs_tx_cfg *prbs_tx_cfg);
bdmf_error_t ag_drv_hsp_tx_debug_prbs_tx_cfg_get(hsp_tx_debug_prbs_tx_cfg *prbs_tx_cfg);
bdmf_error_t ag_drv_hsp_tx_debug_prbs_tx_seed_set(uint32_t prbs_tx_seed_table, uint32_t seed);
bdmf_error_t ag_drv_hsp_tx_debug_prbs_tx_seed_get(uint32_t prbs_tx_seed_table, uint32_t *seed);
bdmf_error_t ag_drv_hsp_tx_debug_prbs_tx_fixed_pat_set(uint32_t prbs_tx_fixed_pat_table, uint32_t val);
bdmf_error_t ag_drv_hsp_tx_debug_prbs_tx_fixed_pat_get(uint32_t prbs_tx_fixed_pat_table, uint32_t *val);
bdmf_error_t ag_drv_hsp_tx_debug_prbs_err_mask1_set(uint32_t prbs_tx_err_mask1_table, uint32_t val);
bdmf_error_t ag_drv_hsp_tx_debug_prbs_err_mask1_get(uint32_t prbs_tx_err_mask1_table, uint32_t *val);
bdmf_error_t ag_drv_hsp_tx_debug_prbs_tx_err_mask2_set(uint32_t prbs_tx_err_mask2_table, uint32_t val);
bdmf_error_t ag_drv_hsp_tx_debug_prbs_tx_err_mask2_get(uint32_t prbs_tx_err_mask2_table, uint32_t *val);
bdmf_error_t ag_drv_hsp_tx_debug_prbs_tx_err_mask1_num_words_set(uint32_t val);
bdmf_error_t ag_drv_hsp_tx_debug_prbs_tx_err_mask1_num_words_get(uint32_t *val);
bdmf_error_t ag_drv_hsp_tx_debug_prbs_tx_err_mask2_num_words_set(uint32_t val);
bdmf_error_t ag_drv_hsp_tx_debug_prbs_tx_err_mask2_num_words_get(uint32_t *val);
bdmf_error_t ag_drv_hsp_tx_debug_prbs_tx_err_acc_get(uint32_t *val);


#endif

