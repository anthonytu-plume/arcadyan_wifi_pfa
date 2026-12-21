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


#ifndef _HSP_RX_GEN_AG_H_
#define _HSP_RX_GEN_AG_H_

#include "access_macros.h"
#include "bdmf_interface.h"
#ifdef USE_BDMF_SHELL
#include "bdmf_shell.h"
#endif
#include "rdp_common.h"


/**************************************************************************************************/
/* rx_enable: rx_enable - Enables/disables the entire receiver unit. This field can be changed on */
/*            -the-fly during operation. Changes take effect on frame boundaries. Wait at least 1 */
/*            msec between changes.Configuration, status and statistics are not lost on disable.  */
/* desc_disable: desc_disable - Bypasses the descrambler so that the incoming data is passed as-i */
/*               s to the internal units without descrambling. This field can be changed on-the-f */
/*               ly during operation and takes effect on frame boundaries.                        */
/* mac_mode: mac_mode - Selects MAC mode: XGPON1 (G.987) or NGPON2 (G.989) and rate.It is only al */
/*           lowed to change this field when the MAC is disabled.                                 */
/* loopback_enable: loopback_enable - Reserved for loopback. This field can be changed on-the-fly */
/*                   during operation.Loopback operation requires TM FIFO to be enabled.          */
/* tmf_enable: tmf_enable - Enables/disables TM interface. This field can be changed on-the-fly d */
/*             uring operation.                                                                   */
/* rx_data_invert: rx_data_invert - This bit controls the polarity of the GPON RX data input.     */
/* k_8b10b: k_8b10b - Process K characters for 8b/10b mode.It is only allowed to change this fiel */
/*          d when the MAC is disabled.                                                           */
/* mac_mode_hsp: mac_mode_hsp - Mac mode for MAIZE HSP. for AES only.00 = 10G XGPON01 = 25G MSA10 */
/*                = 50G HSP11 = Rsrv                                                              */
/* ldpc_flex_fec_hsp: ldpc_flex_fec_hsp - LDPC flex fec value for HSP mode                        */
/* ldpc_flex_fec_msa: ldpc_flex_fec_msa - LDPC flex fec value for msa mode                        */
/* aes_ifc_len: aes_ifc_len - AES IFC len:0-14bit DS IFC (XGS)1-15bit DS IFC (MSA)2-16bit DS IFC  */
/*              (HSP)                                                                             */
/* aes_ifc_len_sel: aes_ifc_len_sel - a chicken bit, to select AES_IFC LEN for AES, instead of ma */
/*                  c_mode_hsp:0=take mac_mode_hsp for AES IFC.1=take aes_ifc_len for AES IFC     */
/* hsprx_allow_enhancements: hsprx_allow_enhancements - HSPRX allow enhancements features         */
/* hsprx_disable_ngpon2: hsprx_disable_ngpon2 - HSPRX disable NGPON2                              */
/**************************************************************************************************/
typedef struct
{
    bdmf_boolean rx_enable;
    bdmf_boolean desc_disable;
    uint8_t mac_mode;
    bdmf_boolean loopback_enable;
    bdmf_boolean tmf_enable;
    bdmf_boolean rx_data_invert;
    bdmf_boolean k_8b10b;
    uint8_t mac_mode_hsp;
    uint8_t ldpc_flex_fec_hsp;
    uint8_t ldpc_flex_fec_msa;
    uint8_t aes_ifc_len;
    bdmf_boolean aes_ifc_len_sel;
    bdmf_boolean hsprx_allow_enhancements;
    bdmf_boolean hsprx_disable_ngpon2;
} hsp_rx_gen_rcvrcfg;


/**************************************************************************************************/
/* admin_label_msb: ADMIN_LABEL_MSB - Administrative label - most significant bits                */
/* pit_link_type: PIT_LINK_TYPE - PON-ID type - link type                                         */
/* pit_p_bit: PIT_P_BIT - PON-ID type - P bit                                                     */
/* pit_ds_fec: PIT_DS_FEC - PON-ID type - downstream FEC indication                               */
/* pit_odn_class: PIT_ODN_CLASS - PON-ID type - ODN class                                         */
/* pit_re: PIT_RE - PON-ID type - indicates whether the transmit optical level (TOL) field contai */
/*         ns the launch power of the OLT or of a reach extender                                  */
/**************************************************************************************************/
typedef struct
{
    uint16_t admin_label_msb;
    uint8_t pit_link_type;
    bdmf_boolean pit_p_bit;
    bdmf_boolean pit_ds_fec;
    uint8_t pit_odn_class;
    bdmf_boolean pit_re;
} hsp_rx_gen_sync_ponid_ms ;

bdmf_error_t ag_drv_hsp_rx_gen_rcvrstat_get(bdmf_boolean *frame_sync_state, bdmf_boolean *xgem_sync_state, bdmf_boolean *ponid_consist_state, bdmf_boolean *fwi_state);
bdmf_error_t ag_drv_hsp_rx_gen_rcvrcfg_set(const hsp_rx_gen_rcvrcfg *rcvrcfg);
bdmf_error_t ag_drv_hsp_rx_gen_rcvrcfg_get(hsp_rx_gen_rcvrcfg *rcvrcfg);
bdmf_error_t ag_drv_hsp_rx_gen_sync_cfg_set(uint8_t sync_loss_thr, uint8_t sync_acq_thr, uint8_t ponid_acq_thr, bdmf_boolean ext_sync_holdover);
bdmf_error_t ag_drv_hsp_rx_gen_sync_cfg_get(uint8_t *sync_loss_thr, uint8_t *sync_acq_thr, uint8_t *ponid_acq_thr, bdmf_boolean *ext_sync_holdover);
bdmf_error_t ag_drv_hsp_rx_gen_sync_stat_get(uint8_t *sync_cur_align, uint8_t *sync_match_ctr, uint8_t *sync_mismatch_ctr);
bdmf_error_t ag_drv_hsp_rx_gen_sync_psync_value_ms_set(uint32_t value);
bdmf_error_t ag_drv_hsp_rx_gen_sync_psync_value_ms_get(uint32_t *value);
bdmf_error_t ag_drv_hsp_rx_gen_sync_psync_value_ls_set(uint32_t value);
bdmf_error_t ag_drv_hsp_rx_gen_sync_psync_value_ls_get(uint32_t *value);
bdmf_error_t ag_drv_hsp_rx_gen_sync_frame_length_set(uint32_t value);
bdmf_error_t ag_drv_hsp_rx_gen_sync_frame_length_get(uint32_t *value);
bdmf_error_t ag_drv_hsp_rx_gen_random_seed_get(uint32_t *random_seed);
bdmf_error_t ag_drv_hsp_rx_gen_sync_ponid_ms_get(hsp_rx_gen_sync_ponid_ms  *sync_ponid_ms);
bdmf_error_t ag_drv_hsp_rx_gen_sync_ponid_ls_get(uint16_t *tol, uint8_t *dwlch_id, uint32_t *admin_label_lsb);
bdmf_error_t ag_drv_hsp_rx_gen_sync_sfc_get(uint32_t *ms_value, bdmf_boolean *valid);
bdmf_error_t ag_drv_hsp_rx_gen_sync_sfc_ls_get(uint32_t *value);
bdmf_error_t ag_drv_hsp_rx_gen_sync_sfc_ind_set(uint32_t ms_value, bdmf_boolean enable, bdmf_boolean holdover);
bdmf_error_t ag_drv_hsp_rx_gen_sync_sfc_ind_get(uint32_t *ms_value, bdmf_boolean *enable, bdmf_boolean *holdover);
bdmf_error_t ag_drv_hsp_rx_gen_sync_sfc_ind_ls_set(uint32_t value);
bdmf_error_t ag_drv_hsp_rx_gen_sync_sfc_ind_ls_get(uint32_t *value);
bdmf_error_t ag_drv_hsp_rx_gen_xgem_data_len_set(uint32_t value);
bdmf_error_t ag_drv_hsp_rx_gen_xgem_data_len_get(uint32_t *value);
bdmf_error_t ag_drv_hsp_rx_gen_fec_ldpc_cw_set(uint16_t value);
bdmf_error_t ag_drv_hsp_rx_gen_fec_ldpc_cw_get(uint16_t *value);
bdmf_error_t ag_drv_hsp_rx_gen_version_get(uint8_t *lld_minor, uint8_t *lld_major, uint32_t *date);



#endif

