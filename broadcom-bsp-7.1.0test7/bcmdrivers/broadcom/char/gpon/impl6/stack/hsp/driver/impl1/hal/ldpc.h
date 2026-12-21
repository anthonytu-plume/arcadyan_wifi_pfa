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

#ifndef _LDPC_AG_H_
#define _LDPC_AG_H_

#include "access_macros.h"
#include "bdmf_interface.h"
#ifdef USE_BDMF_SHELL
#include "bdmf_shell.h"
#endif
#include "rdp_common.h"


/**************************************************************************************************/
/* ldpc_stats_rst_n:  - Soft reset for LDPC stats module                                          */
/* wanh_ldpc_enc_rst_n:  - Soft reset for WAN HSP ONU Path                                        */
/* wanh_ldpc_dec_rst_n:  - Soft reset for WAN HSP ONU Path                                        */
/* wanx_ldpc_enc_rst_n:  - Soft reset for WAN XXV ONU Path                                        */
/* wanx_ldpc_dec_rst_n:  - Soft reset for WAN XXV ONU Path                                        */
/* itu_ldpc_enc_rst_n:  - Soft reset for ITU OLT Path                                             */
/* itu_ldpc_dec_rst_n:  - Soft reset for ITU OLT Path                                             */
/* ieee_ldpc_enc_rst_n:  - Soft reset for IEEE OLT Path                                           */
/* ieee_ldpc_dec_rst_n:  - Soft reset for IEEE OLT Path                                           */
/* ldpc_cwb_rst_n:  - Soft reset for codeword buffer                                              */
/* ldpc_encoder_rst_n:  - Soft reset for LDPC encoder instance                                    */
/* ldpc_decoder_rst_n:  - Soft reset for LDPC decoder instance                                    */
/**************************************************************************************************/
typedef struct
{
    bdmf_boolean ldpc_stats_rst_n;
    bdmf_boolean wanh_ldpc_enc_rst_n;
    bdmf_boolean wanh_ldpc_dec_rst_n;
    bdmf_boolean wanx_ldpc_enc_rst_n;
    bdmf_boolean wanx_ldpc_dec_rst_n;
    bdmf_boolean itu_ldpc_enc_rst_n;
    bdmf_boolean itu_ldpc_dec_rst_n;
    bdmf_boolean ieee_ldpc_enc_rst_n;
    bdmf_boolean ieee_ldpc_dec_rst_n;
    bdmf_boolean ldpc_cwb_rst_n;
    bdmf_boolean ldpc_encoder_rst_n;
    bdmf_boolean ldpc_decoder_rst_n;
} ldpc_soft_reset;


/**************************************************************************************************/
/* int_ldpc_aeth_prbs_mode_sync_lost_0:  - [INFO] Bypass Framer Sync LostW1TC register: Writing 1 */
/*                                       will clear the register                                  */
/* dev_err_intr:  - [ERROR] UBUS error condition.W1TC register: Writing 1 will clear the register */
/* int_ldpc_decoder_1:  - [INFO] Top-level interrupt from the LDPC decoder.W1TC register: Writing */
/*                      1 will clear the register                                                 */
/* int_ldpc_decoder_0:  - [INFO] Top-level interrupt from the LDPC decoder.W1TC register: Writing */
/*                      1 will clear the register                                                 */
/* int_cwb_buffer_ovrn_3:  - [FATAL] Codeword buffer input stage overrun, results in badcodewords */
/*                        .W1TC register: Writing 1 will clear the register                       */
/* int_cwb_buffer_ovrn_2:  - [FATAL] Codeword buffer input stage overrun, results in badcodewords */
/*                        .W1TC register: Writing 1 will clear the register                       */
/* int_cwb_buffer_ovrn_1:  - [FATAL] Codeword buffer input stage overrun, results in badcodewords */
/*                        .W1TC register: Writing 1 will clear the register                       */
/* int_cwb_buffer_ovrn_0:  - [FATAL] Codeword buffer input stage overrun, results in badcodewords */
/*                        .W1TC register: Writing 1 will clear the register                       */
/**************************************************************************************************/
typedef struct
{
    bdmf_boolean int_ldpc_aeth_prbs_mode_sync_lost_0;
    bdmf_boolean dev_err_intr;
    bdmf_boolean int_ldpc_decoder_1;
    bdmf_boolean int_ldpc_decoder_0;
    bdmf_boolean int_cwb_buffer_ovrn_3;
    bdmf_boolean int_cwb_buffer_ovrn_2;
    bdmf_boolean int_cwb_buffer_ovrn_1;
    bdmf_boolean int_cwb_buffer_ovrn_0;
} ldpc_int;


/**************************************************************************************************/
/* int_ldpc_aeth_prbs_mode_sync_lost_0_mask:  - 0: This bit will not affect the block interrupt1: */
/*                                            This bit will enable the block interrupt            */
/* dev_err_intr_mask:  - 0: This bit will not affect the block interrupt1: This bit will enable t */
/*                    he block interrupt                                                          */
/* int_ldpc_decoder_1_mask:  - 0: This bit will not affect the block interrupt1: This bit will en */
/*                          able the block interrupt                                              */
/* int_ldpc_decoder_0_mask:  - 0: This bit will not affect the block interrupt1: This bit will en */
/*                          able the block interrupt                                              */
/* int_cwb_buffer_ovrn_3_mask:  - 0: This bit will not affect the block interrupt1: This bit will */
/*                              enable the block interrupt                                        */
/* int_cwb_buffer_ovrn_2_mask:  - 0: This bit will not affect the block interrupt1: This bit will */
/*                              enable the block interrupt                                        */
/* int_cwb_buffer_ovrn_1_mask:  - 0: This bit will not affect the block interrupt1: This bit will */
/*                              enable the block interrupt                                        */
/* int_cwb_buffer_ovrn_0_mask:  - 0: This bit will not affect the block interrupt1: This bit will */
/*                              enable the block interrupt                                        */
/**************************************************************************************************/
typedef struct
{
    bdmf_boolean int_ldpc_aeth_prbs_mode_sync_lost_0_mask;
    bdmf_boolean dev_err_intr_mask;
    bdmf_boolean int_ldpc_decoder_1_mask;
    bdmf_boolean int_ldpc_decoder_0_mask;
    bdmf_boolean int_cwb_buffer_ovrn_3_mask;
    bdmf_boolean int_cwb_buffer_ovrn_2_mask;
    bdmf_boolean int_cwb_buffer_ovrn_1_mask;
    bdmf_boolean int_cwb_buffer_ovrn_0_mask;
} ldpc_int_mask;


/**************************************************************************************************/
/* cfg_cwb_fill_thresh_hi_0:  - Buffer fill level to set cfg_ldpc_iter_cnt_hi on, this is the buf */
/*                           ferfilling threshold.                                                */
/* cfg_cwb_fill_thresh_lo_0:  - Buffer fill level to set cfg_ldpc_iter_cnt_lo on, this is the buf */
/*                           feremtying threshold.                                                */
/* cfg_ldpc_iter_cnt_hi_0:  - Number of iterations to set after buffer fill reaches the upperthre */
/*                         shold (filling)                                                        */
/* cfg_ldpc_iter_cnt_lo_0:  - Number of iterations to set after buffer fill reaches the lowerthre */
/*                         shold (emptying)                                                       */
/* cfg_cwb_ldpc_iter_en_0:  - Enable CWB to control the number of LDPC iterations.                */
/**************************************************************************************************/
typedef struct
{
    uint8_t cfg_cwb_fill_thresh_hi_0;
    uint8_t cfg_cwb_fill_thresh_lo_0;
    uint8_t cfg_ldpc_iter_cnt_hi_0;
    uint8_t cfg_ldpc_iter_cnt_lo_0;
    bdmf_boolean cfg_cwb_ldpc_iter_en_0;
} ldpc_cwb_fill_thresh_0;


/**************************************************************************************************/
/* cfg_cwb_fill_thresh_hi_1:  - Buffer fill level to set cfg_ldpc_iter_cnt_hi on, this is the buf */
/*                           ferfilling threshold.                                                */
/* cfg_cwb_fill_thresh_lo_1:  - Buffer fill level to set cfg_ldpc_iter_cnt_lo on, this is the buf */
/*                           feremtying threshold.                                                */
/* cfg_ldpc_iter_cnt_hi_1:  - Number of iterations to set after buffer fill reaches the upperthre */
/*                         shold (filling)                                                        */
/* cfg_ldpc_iter_cnt_lo_1:  - Number of iterations to set after buffer fill reaches the lowerthre */
/*                         shold (emptying)                                                       */
/* cfg_cwb_ldpc_iter_en_1:  - Enable CWB to control the number of LDPC iterations.                */
/**************************************************************************************************/
typedef struct
{
    uint8_t cfg_cwb_fill_thresh_hi_1;
    uint8_t cfg_cwb_fill_thresh_lo_1;
    uint8_t cfg_ldpc_iter_cnt_hi_1;
    uint8_t cfg_ldpc_iter_cnt_lo_1;
    bdmf_boolean cfg_cwb_ldpc_iter_en_1;
} ldpc_cwb_fill_thresh_1;


/**************************************************************************************************/
/* cfg_cwb_fill_thresh_hi_2:  - Buffer fill level to set cfg_ldpc_iter_cnt_hi on, this is the buf */
/*                           ferfilling threshold.                                                */
/* cfg_cwb_fill_thresh_lo_2:  - Buffer fill level to set cfg_ldpc_iter_cnt_lo on, this is the buf */
/*                           feremtying threshold.                                                */
/* cfg_ldpc_iter_cnt_hi_2:  - Number of iterations to set after buffer fill reaches the upperthre */
/*                         shold (filling)                                                        */
/* cfg_ldpc_iter_cnt_lo_2:  - Number of iterations to set after buffer fill reaches the lowerthre */
/*                         shold (emptying)                                                       */
/* cfg_cwb_ldpc_iter_en_2:  - Enable CWB to control the number of LDPC iterations.                */
/**************************************************************************************************/
typedef struct
{
    uint8_t cfg_cwb_fill_thresh_hi_2;
    uint8_t cfg_cwb_fill_thresh_lo_2;
    uint8_t cfg_ldpc_iter_cnt_hi_2;
    uint8_t cfg_ldpc_iter_cnt_lo_2;
    bdmf_boolean cfg_cwb_ldpc_iter_en_2;
} ldpc_cwb_fill_thresh_2;


/**************************************************************************************************/
/* cfg_cwb_fill_thresh_hi_3:  - Buffer fill level to set cfg_ldpc_iter_cnt_hi on, this is the buf */
/*                           ferfilling threshold.                                                */
/* cfg_cwb_fill_thresh_lo_3:  - Buffer fill level to set cfg_ldpc_iter_cnt_lo on, this is the buf */
/*                           feremtying threshold.                                                */
/* cfg_ldpc_iter_cnt_hi_3:  - Number of iterations to set after buffer fill reaches the upperthre */
/*                         shold (filling)                                                        */
/* cfg_ldpc_iter_cnt_lo_3:  - Number of iterations to set after buffer fill reaches the lowerthre */
/*                         shold (emptying)                                                       */
/* cfg_cwb_ldpc_iter_en_3:  - Enable CWB to control the number of LDPC iterations.                */
/**************************************************************************************************/
typedef struct
{
    uint8_t cfg_cwb_fill_thresh_hi_3;
    uint8_t cfg_cwb_fill_thresh_lo_3;
    uint8_t cfg_ldpc_iter_cnt_hi_3;
    uint8_t cfg_ldpc_iter_cnt_lo_3;
    bdmf_boolean cfg_cwb_ldpc_iter_en_3;
} ldpc_cwb_fill_thresh_3;


/**************************************************************************************************/
/* cfg_ldpc_dec_softdata_en_0:  - Enable Soft Decoding                                            */
/* cfg_wan_onu_mode_0:  - WAN ONU Path Active (Combine with HSP mode to enable WAN ONU HSP,otherw */
/*                     ise WAN ONU IEEE)                                                          */
/* cfg_hsp_high_margin_mode_en_0:  - HSP Mode                                                     */
/* cfg_itu_hsp_puncturing_mode_0:  - HSP Mode                                                     */
/* cfg_itu_hsp_mode_0:  - ITU Mode Enable (MSA Default), set cfg_itu_hsp_puncturing_mode forHSP m */
/*                     ode                                                                        */
/* cfg_ldpc_fwd_init_hd_if_cw_max_iter_0:  - Use transmitted codeword instead of current codeword */
/*                                         if failuredetected                                     */
/* cfg_xxv_ldpc_dec_internal_endian_swap_0:  - Internal endian swap of circulant                  */
/* cfg_xxv_ldpc_dec_layer_7_start_swap_0:  - Start LPO from L7 instead of L1.  This reduces decod */
/*                                        er latency by 72cycles.                                 */
/* cfg_xxv_ldpc_dec_max_iter_fail_0:  - Number of iterations to run before declaring non-converge */
/*                                   nce andcodeword fail                                         */
/* cfg_xxv_ldpc_enc_bypass_full_itlvr_0:  - Bypass encoder side full interleaver                  */
/* cfg_xxv_ldpc_enc_bypass_user_ditlvr_0:  - Bypass encoder side user data deinterleaver          */
/* cfg_xxv_ldpc_dec_bypass_itlvr_0:  - Bypass decoder side interleaver                            */
/* cfg_xxv_ldpc_dec_bypass_ditlvr_0:  - Bypass decoder side deinterleaver                         */
/**************************************************************************************************/
typedef struct
{
    bdmf_boolean cfg_ldpc_dec_softdata_en_0;
    bdmf_boolean cfg_wan_onu_mode_0;
    uint8_t cfg_hsp_high_margin_mode_en_0;
    bdmf_boolean cfg_itu_hsp_puncturing_mode_0;
    bdmf_boolean cfg_itu_hsp_mode_0;
    bdmf_boolean cfg_ldpc_fwd_init_hd_if_cw_max_iter_0;
    bdmf_boolean cfg_xxv_ldpc_dec_internal_endian_swap_0;
    bdmf_boolean cfg_xxv_ldpc_dec_layer_7_start_swap_0;
    uint8_t cfg_xxv_ldpc_dec_max_iter_fail_0;
    bdmf_boolean cfg_xxv_ldpc_enc_bypass_full_itlvr_0;
    bdmf_boolean cfg_xxv_ldpc_enc_bypass_user_ditlvr_0;
    bdmf_boolean cfg_xxv_ldpc_dec_bypass_itlvr_0;
    bdmf_boolean cfg_xxv_ldpc_dec_bypass_ditlvr_0;
} ldpc_dec_ctrl_0;


/**************************************************************************************************/
/* cfg_xxv_ldpc_dec_max_iter_fail_prof_3_0:  - Max Iteration Count for Profile 3                  */
/* cfg_xxv_ldpc_dec_max_iter_fail_prof_2_0:  - Max Iteration Count for Profile 2                  */
/* cfg_xxv_ldpc_dec_max_iter_fail_prof_1_0:  - Max Iteration Count for Profile 1                  */
/* cfg_xxv_ldpc_dec_max_iter_fail_prof_0_0:  - Max Iteration Count for Profile 0                  */
/* cfg_xxv_ldpc_dec_max_iter_fail_prof_en_0:  - Enable Profile Based Per ONU Max Iteration Functi */
/*                                           on                                                   */
/**************************************************************************************************/
typedef struct
{
    uint8_t cfg_xxv_ldpc_dec_max_iter_fail_prof_3_0;
    uint8_t cfg_xxv_ldpc_dec_max_iter_fail_prof_2_0;
    uint8_t cfg_xxv_ldpc_dec_max_iter_fail_prof_1_0;
    uint8_t cfg_xxv_ldpc_dec_max_iter_fail_prof_0_0;
    bdmf_boolean cfg_xxv_ldpc_dec_max_iter_fail_prof_en_0;
} ldpc_dec_per_onu_iter_profiles_0;


/**************************************************************************************************/
/* cfg_ldpc_dynamic_c2v_scale_thresh_7_0:  - Dynamic Scaling Threshold 7                          */
/* cfg_ldpc_dynamic_c2v_scale_thresh_6_0:  - Dynamic Scaling Threshold 6                          */
/* cfg_ldpc_dynamic_c2v_scale_thresh_5_0:  - Dynamic Scaling Threshold 5                          */
/* cfg_ldpc_dynamic_c2v_scale_thresh_4_0:  - Dynamic Scaling Threshold 4                          */
/* cfg_ldpc_dynamic_c2v_scale_thresh_3_0:  - Dynamic Scaling Threshold 3                          */
/* cfg_ldpc_dynamic_c2v_scale_thresh_2_0:  - Dynamic Scaling Threshold 2                          */
/* cfg_ldpc_dynamic_c2v_scale_thresh_1_0:  - Dynamic Scaling Threshold 1                          */
/* cfg_ldpc_dynamic_c2v_scale_thresh_0_0:  - Dynamic Scaling Threshold 0                          */
/**************************************************************************************************/
typedef struct
{
    uint8_t cfg_ldpc_dynamic_c2v_scale_thresh_7_0;
    uint8_t cfg_ldpc_dynamic_c2v_scale_thresh_6_0;
    uint8_t cfg_ldpc_dynamic_c2v_scale_thresh_5_0;
    uint8_t cfg_ldpc_dynamic_c2v_scale_thresh_4_0;
    uint8_t cfg_ldpc_dynamic_c2v_scale_thresh_3_0;
    uint8_t cfg_ldpc_dynamic_c2v_scale_thresh_2_0;
    uint8_t cfg_ldpc_dynamic_c2v_scale_thresh_1_0;
    uint8_t cfg_ldpc_dynamic_c2v_scale_thresh_0_0;
} ldpc_dec_dyn_scale_thresh_0_0;


/**************************************************************************************************/
/* cfg_ldpc_dynamic_c2v_scale_thresh_15_0:  - Dynamic Scaling Threshold 15                        */
/* cfg_ldpc_dynamic_c2v_scale_thresh_14_0:  - Dynamic Scaling Threshold 14                        */
/* cfg_ldpc_dynamic_c2v_scale_thresh_13_0:  - Dynamic Scaling Threshold 13                        */
/* cfg_ldpc_dynamic_c2v_scale_thresh_12_0:  - Dynamic Scaling Threshold 12                        */
/* cfg_ldpc_dynamic_c2v_scale_thresh_11_0:  - Dynamic Scaling Threshold 11                        */
/* cfg_ldpc_dynamic_c2v_scale_thresh_10_0:  - Dynamic Scaling Threshold 10                        */
/* cfg_ldpc_dynamic_c2v_scale_thresh_9_0:  - Dynamic Scaling Threshold 9                          */
/* cfg_ldpc_dynamic_c2v_scale_thresh_8_0:  - Dynamic Scaling Threshold 8                          */
/**************************************************************************************************/
typedef struct
{
    uint8_t cfg_ldpc_dynamic_c2v_scale_thresh_15_0;
    uint8_t cfg_ldpc_dynamic_c2v_scale_thresh_14_0;
    uint8_t cfg_ldpc_dynamic_c2v_scale_thresh_13_0;
    uint8_t cfg_ldpc_dynamic_c2v_scale_thresh_12_0;
    uint8_t cfg_ldpc_dynamic_c2v_scale_thresh_11_0;
    uint8_t cfg_ldpc_dynamic_c2v_scale_thresh_10_0;
    uint8_t cfg_ldpc_dynamic_c2v_scale_thresh_9_0;
    uint8_t cfg_ldpc_dynamic_c2v_scale_thresh_8_0;
} ldpc_dec_dyn_scale_thresh_1_0;


/**************************************************************************************************/
/* cfg_itu_hsp_puncturing_mode_1:  - HSP Mode                                                     */
/* cfg_itu_hsp_mode_1:  - ITU Mode Enable (MSA Default), set cfg_itu_hsp_puncturing_mode forHSP m */
/*                     ode                                                                        */
/* cfg_ldpc_fwd_init_hd_if_cw_max_iter_1:  - Use transmitted codeword instead of current codeword */
/*                                         if failuredetected                                     */
/* cfg_xxv_ldpc_dec_internal_endian_swap_1:  - Internal endian swap of circulant                  */
/* cfg_xxv_ldpc_dec_layer_7_start_swap_1:  - Start LPO from L7 instead of L1.  This reduces decod */
/*                                        er latency by 72cycles.                                 */
/* cfg_xxv_ldpc_dec_max_iter_fail_1:  - Number of iterations to run before declaring non-converge */
/*                                   nce andcodeword fail                                         */
/* cfg_xxv_ldpc_enc_bypass_full_itlvr_1:  - Bypass encoder side full interleaver                  */
/* cfg_xxv_ldpc_enc_bypass_user_ditlvr_1:  - Bypass encoder side user data deinterleaver          */
/* cfg_xxv_ldpc_dec_bypass_itlvr_1:  - Bypass decoder side interleaver                            */
/* cfg_xxv_ldpc_dec_bypass_ditlvr_1:  - Bypass decoder side deinterleaver                         */
/**************************************************************************************************/
typedef struct
{
    bdmf_boolean cfg_itu_hsp_puncturing_mode_1;
    bdmf_boolean cfg_itu_hsp_mode_1;
    bdmf_boolean cfg_ldpc_fwd_init_hd_if_cw_max_iter_1;
    bdmf_boolean cfg_xxv_ldpc_dec_internal_endian_swap_1;
    bdmf_boolean cfg_xxv_ldpc_dec_layer_7_start_swap_1;
    uint8_t cfg_xxv_ldpc_dec_max_iter_fail_1;
    bdmf_boolean cfg_xxv_ldpc_enc_bypass_full_itlvr_1;
    bdmf_boolean cfg_xxv_ldpc_enc_bypass_user_ditlvr_1;
    bdmf_boolean cfg_xxv_ldpc_dec_bypass_itlvr_1;
    bdmf_boolean cfg_xxv_ldpc_dec_bypass_ditlvr_1;
} ldpc_dec_ctrl_1;


/**************************************************************************************************/
/* cfg_xxv_ldpc_dec_max_iter_fail_prof_3_1:  - Max Iteration Count for Profile 3                  */
/* cfg_xxv_ldpc_dec_max_iter_fail_prof_2_1:  - Max Iteration Count for Profile 2                  */
/* cfg_xxv_ldpc_dec_max_iter_fail_prof_1_1:  - Max Iteration Count for Profile 1                  */
/* cfg_xxv_ldpc_dec_max_iter_fail_prof_0_1:  - Max Iteration Count for Profile 0                  */
/* cfg_xxv_ldpc_dec_max_iter_fail_prof_en_1:  - Enable Profile Based Per ONU Max Iteration Functi */
/*                                           on                                                   */
/**************************************************************************************************/
typedef struct
{
    uint8_t cfg_xxv_ldpc_dec_max_iter_fail_prof_3_1;
    uint8_t cfg_xxv_ldpc_dec_max_iter_fail_prof_2_1;
    uint8_t cfg_xxv_ldpc_dec_max_iter_fail_prof_1_1;
    uint8_t cfg_xxv_ldpc_dec_max_iter_fail_prof_0_1;
    bdmf_boolean cfg_xxv_ldpc_dec_max_iter_fail_prof_en_1;
} ldpc_dec_per_onu_iter_profiles_1;


/**************************************************************************************************/
/* cfg_ldpc_dynamic_c2v_scale_thresh_7_1:  - Dynamic Scaling Threshold 7                          */
/* cfg_ldpc_dynamic_c2v_scale_thresh_6_1:  - Dynamic Scaling Threshold 6                          */
/* cfg_ldpc_dynamic_c2v_scale_thresh_5_1:  - Dynamic Scaling Threshold 5                          */
/* cfg_ldpc_dynamic_c2v_scale_thresh_4_1:  - Dynamic Scaling Threshold 4                          */
/* cfg_ldpc_dynamic_c2v_scale_thresh_3_1:  - Dynamic Scaling Threshold 3                          */
/* cfg_ldpc_dynamic_c2v_scale_thresh_2_1:  - Dynamic Scaling Threshold 2                          */
/* cfg_ldpc_dynamic_c2v_scale_thresh_1_1:  - Dynamic Scaling Threshold 1                          */
/* cfg_ldpc_dynamic_c2v_scale_thresh_0_1:  - Dynamic Scaling Threshold 0                          */
/**************************************************************************************************/
typedef struct
{
    uint8_t cfg_ldpc_dynamic_c2v_scale_thresh_7_1;
    uint8_t cfg_ldpc_dynamic_c2v_scale_thresh_6_1;
    uint8_t cfg_ldpc_dynamic_c2v_scale_thresh_5_1;
    uint8_t cfg_ldpc_dynamic_c2v_scale_thresh_4_1;
    uint8_t cfg_ldpc_dynamic_c2v_scale_thresh_3_1;
    uint8_t cfg_ldpc_dynamic_c2v_scale_thresh_2_1;
    uint8_t cfg_ldpc_dynamic_c2v_scale_thresh_1_1;
    uint8_t cfg_ldpc_dynamic_c2v_scale_thresh_0_1;
} ldpc_dec_dyn_scale_thresh_0_1;


/**************************************************************************************************/
/* cfg_ldpc_dynamic_c2v_scale_thresh_15_1:  - Dynamic Scaling Threshold 15                        */
/* cfg_ldpc_dynamic_c2v_scale_thresh_14_1:  - Dynamic Scaling Threshold 14                        */
/* cfg_ldpc_dynamic_c2v_scale_thresh_13_1:  - Dynamic Scaling Threshold 13                        */
/* cfg_ldpc_dynamic_c2v_scale_thresh_12_1:  - Dynamic Scaling Threshold 12                        */
/* cfg_ldpc_dynamic_c2v_scale_thresh_11_1:  - Dynamic Scaling Threshold 11                        */
/* cfg_ldpc_dynamic_c2v_scale_thresh_10_1:  - Dynamic Scaling Threshold 10                        */
/* cfg_ldpc_dynamic_c2v_scale_thresh_9_1:  - Dynamic Scaling Threshold 9                          */
/* cfg_ldpc_dynamic_c2v_scale_thresh_8_1:  - Dynamic Scaling Threshold 8                          */
/**************************************************************************************************/
typedef struct
{
    uint8_t cfg_ldpc_dynamic_c2v_scale_thresh_15_1;
    uint8_t cfg_ldpc_dynamic_c2v_scale_thresh_14_1;
    uint8_t cfg_ldpc_dynamic_c2v_scale_thresh_13_1;
    uint8_t cfg_ldpc_dynamic_c2v_scale_thresh_12_1;
    uint8_t cfg_ldpc_dynamic_c2v_scale_thresh_11_1;
    uint8_t cfg_ldpc_dynamic_c2v_scale_thresh_10_1;
    uint8_t cfg_ldpc_dynamic_c2v_scale_thresh_9_1;
    uint8_t cfg_ldpc_dynamic_c2v_scale_thresh_8_1;
} ldpc_dec_dyn_scale_thresh_1_1;


/**************************************************************************************************/
/* dp_busy:  - Data port busy indication. Software must check that this bit is notset before init */
/*          iating a data port command.                                                           */
/* dp_error:  - Table access returned an error.                                                   */
/* dp_ramsel:  - 0 through  7 - Channel 0 XXV PCS RX codeword buffer RAMs8 through 15 - Channel 1 */
/*             XXV PCS RX codeword buffer RAMs16 through 23 - Channel 2 XXV PCS RX codeword buffe */
/*            r RAMs24 through 31 - Channel 3 XXV PCS RX codeword buffer RAMs32 - Per ONU LDPC St */
/*            atistics RAM                                                                        */
/* dp_command:  - CWB RAM:0 - READ1 - WRITE2 - FULL WRITE3 - START LDPC DECODE (see LDPC_DP_DATA0 */
/*              description)4 - HALT ON FAIL5 - RESTART                                           */
/* dp_address:  - Data port table address.                                                        */
/**************************************************************************************************/
typedef struct
{
    bdmf_boolean dp_busy;
    bdmf_boolean dp_error;
    uint8_t dp_ramsel;
    uint8_t dp_command;
    uint16_t dp_address;
} ldpc_dp_command;


/**************************************************************************************************/
/* cfg_ldpc_aeth_prbs_mode_header_sync_tol_0:  - Bypass framer -- forced resync if header doesn't */
/*                                             match consecutively                                */
/* cfg_ldpc_aeth_prbs_bd_ham_dist_0:  - Hamming Distance for PRBS Aether Self Test Framing Patter */
/*                                   n                                                            */
/* cfg_ldpc_dec_prbs_lock_cnt_tol_0:  - Consecutive PRBS matches to get lock                      */
/* cfg_ldpc_selftest_prbs_seed_ld_0:  - Load the seed in PRBS_SEED registers below                */
/* cfg_ldpc_selftest_prbs_sel_0:  - Prbs Select: 0 - PRBS58 1 - PRBS32                            */
/* cfg_ldpc_aeth_prbs_mode_en_0:  - Enable Aether LDPC Bypass Mode for Soft Decision Self Test    */
/* cfg_ldpc_selftest_en_0:  - Enable internal encoder -> decoder loopback path for LDPC PRBSself- */
/*                         test                                                                   */
/**************************************************************************************************/
typedef struct
{
    uint8_t cfg_ldpc_aeth_prbs_mode_header_sync_tol_0;
    uint8_t cfg_ldpc_aeth_prbs_bd_ham_dist_0;
    uint8_t cfg_ldpc_dec_prbs_lock_cnt_tol_0;
    bdmf_boolean cfg_ldpc_selftest_prbs_seed_ld_0;
    bdmf_boolean cfg_ldpc_selftest_prbs_sel_0;
    bdmf_boolean cfg_ldpc_aeth_prbs_mode_en_0;
    bdmf_boolean cfg_ldpc_selftest_en_0;
} ldpc_dec_self_test_config_0;


/**************************************************************************************************/
/* cfg_ldpc_aeth_prbs_mode_header_sync_tol_1:  - Bypass framer -- forced resync if header doesn't */
/*                                             match consecutively                                */
/* cfg_ldpc_aeth_prbs_bd_ham_dist_1:  - Hamming Distance for PRBS Aether Self Test Framing Patter */
/*                                   n                                                            */
/* cfg_ldpc_dec_prbs_lock_cnt_tol_1:  - Consecutive PRBS matches to get lock                      */
/* cfg_ldpc_selftest_prbs_seed_ld_1:  - Load the seed in PRBS_SEED registers below                */
/* cfg_ldpc_selftest_prbs_sel_1:  - Prbs Select: 0 - PRBS58 1 - PRBS32                            */
/* cfg_ldpc_aeth_prbs_mode_en_1:  - Enable Aether LDPC Bypass Mode for Soft Decision Self Test    */
/* cfg_ldpc_selftest_en_1:  - Enable internal encoder -> decoder loopback path for LDPC PRBSself- */
/*                         test                                                                   */
/**************************************************************************************************/
typedef struct
{
    uint8_t cfg_ldpc_aeth_prbs_mode_header_sync_tol_1;
    uint8_t cfg_ldpc_aeth_prbs_bd_ham_dist_1;
    uint8_t cfg_ldpc_dec_prbs_lock_cnt_tol_1;
    bdmf_boolean cfg_ldpc_selftest_prbs_seed_ld_1;
    bdmf_boolean cfg_ldpc_selftest_prbs_sel_1;
    bdmf_boolean cfg_ldpc_aeth_prbs_mode_en_1;
    bdmf_boolean cfg_ldpc_selftest_en_1;
} ldpc_dec_self_test_config_1;

bdmf_error_t ag_drv_ldpc_soft_reset_set(const ldpc_soft_reset *soft_reset);
bdmf_error_t ag_drv_ldpc_soft_reset_get(ldpc_soft_reset *soft_reset);
bdmf_error_t ag_drv_ldpc_int_set(const ldpc_int *intr);
bdmf_error_t ag_drv_ldpc_int_get(ldpc_int *intr);
bdmf_error_t ag_drv_ldpc_int_mask_set(const ldpc_int_mask *int_mask);
bdmf_error_t ag_drv_ldpc_int_mask_get(ldpc_int_mask *int_mask);
bdmf_error_t ag_drv_ldpc_cwb_ctrl_0_set(bdmf_boolean cfg_swap_ldpc_word_out_0, bdmf_boolean cfg_swap_ldpc_word_in_0, bdmf_boolean cfg_fec_bypass_0, uint8_t cfg_num_fec_fails_0);
bdmf_error_t ag_drv_ldpc_cwb_ctrl_0_get(bdmf_boolean *cfg_swap_ldpc_word_out_0, bdmf_boolean *cfg_swap_ldpc_word_in_0, bdmf_boolean *cfg_fec_bypass_0, uint8_t *cfg_num_fec_fails_0);
bdmf_error_t ag_drv_ldpc_cwb_ctrl_1_set(bdmf_boolean cfg_swap_ldpc_word_out_1, bdmf_boolean cfg_swap_ldpc_word_in_1, bdmf_boolean cfg_fec_bypass_1, uint8_t cfg_num_fec_fails_1);
bdmf_error_t ag_drv_ldpc_cwb_ctrl_1_get(bdmf_boolean *cfg_swap_ldpc_word_out_1, bdmf_boolean *cfg_swap_ldpc_word_in_1, bdmf_boolean *cfg_fec_bypass_1, uint8_t *cfg_num_fec_fails_1);
bdmf_error_t ag_drv_ldpc_cwb_ctrl_2_set(bdmf_boolean cfg_swap_ldpc_word_out_2, bdmf_boolean cfg_swap_ldpc_word_in_2, bdmf_boolean cfg_fec_bypass_2, uint8_t cfg_num_fec_fails_2);
bdmf_error_t ag_drv_ldpc_cwb_ctrl_2_get(bdmf_boolean *cfg_swap_ldpc_word_out_2, bdmf_boolean *cfg_swap_ldpc_word_in_2, bdmf_boolean *cfg_fec_bypass_2, uint8_t *cfg_num_fec_fails_2);
bdmf_error_t ag_drv_ldpc_cwb_ctrl_3_set(bdmf_boolean cfg_swap_ldpc_word_out_3, bdmf_boolean cfg_swap_ldpc_word_in_3, bdmf_boolean cfg_fec_bypass_3, uint8_t cfg_num_fec_fails_3);
bdmf_error_t ag_drv_ldpc_cwb_ctrl_3_get(bdmf_boolean *cfg_swap_ldpc_word_out_3, bdmf_boolean *cfg_swap_ldpc_word_in_3, bdmf_boolean *cfg_fec_bypass_3, uint8_t *cfg_num_fec_fails_3);
bdmf_error_t ag_drv_ldpc_cwb_fill_thresh_0_set(const ldpc_cwb_fill_thresh_0 *cwb_fill_thresh_0);
bdmf_error_t ag_drv_ldpc_cwb_fill_thresh_0_get(ldpc_cwb_fill_thresh_0 *cwb_fill_thresh_0);
bdmf_error_t ag_drv_ldpc_cwb_fill_thresh_1_set(const ldpc_cwb_fill_thresh_1 *cwb_fill_thresh_1);
bdmf_error_t ag_drv_ldpc_cwb_fill_thresh_1_get(ldpc_cwb_fill_thresh_1 *cwb_fill_thresh_1);
bdmf_error_t ag_drv_ldpc_cwb_fill_thresh_2_set(const ldpc_cwb_fill_thresh_2 *cwb_fill_thresh_2);
bdmf_error_t ag_drv_ldpc_cwb_fill_thresh_2_get(ldpc_cwb_fill_thresh_2 *cwb_fill_thresh_2);
bdmf_error_t ag_drv_ldpc_cwb_fill_thresh_3_set(const ldpc_cwb_fill_thresh_3 *cwb_fill_thresh_3);
bdmf_error_t ag_drv_ldpc_cwb_fill_thresh_3_get(ldpc_cwb_fill_thresh_3 *cwb_fill_thresh_3);
bdmf_error_t ag_drv_ldpc_arb_config_set(uint8_t cfg_cwb_arb_mode_1, uint8_t cfg_cwb_arb_mode_0);
bdmf_error_t ag_drv_ldpc_arb_config_get(uint8_t *cfg_cwb_arb_mode_1, uint8_t *cfg_cwb_arb_mode_0);
bdmf_error_t ag_drv_ldpc_dec_ctrl_0_set(const ldpc_dec_ctrl_0 *dec_ctrl_0);
bdmf_error_t ag_drv_ldpc_dec_ctrl_0_get(ldpc_dec_ctrl_0 *dec_ctrl_0);
bdmf_error_t ag_drv_ldpc_dec_scale_0_set(uint8_t cfg_xxv_ldpc_dec_scale_0);
bdmf_error_t ag_drv_ldpc_dec_scale_0_get(uint8_t *cfg_xxv_ldpc_dec_scale_0);
bdmf_error_t ag_drv_ldpc_dec_llr_max_0_set(uint8_t cfg_xxv_ldpc_dec_llr_max_0);
bdmf_error_t ag_drv_ldpc_dec_llr_max_0_get(uint8_t *cfg_xxv_ldpc_dec_llr_max_0);
bdmf_error_t ag_drv_ldpc_dec_llr_scale_0_set(uint8_t cfg_xxv_ldpc_dec_llr_offset_pos_0, uint8_t cfg_xxv_ldpc_dec_llr_max_offset_0, uint8_t cfg_xxv_ldpc_dec_llr_scale_0);
bdmf_error_t ag_drv_ldpc_dec_llr_scale_0_get(uint8_t *cfg_xxv_ldpc_dec_llr_offset_pos_0, uint8_t *cfg_xxv_ldpc_dec_llr_max_offset_0, uint8_t *cfg_xxv_ldpc_dec_llr_scale_0);
bdmf_error_t ag_drv_ldpc_dec_per_onu_iter_profiles_0_set(const ldpc_dec_per_onu_iter_profiles_0 *dec_per_onu_iter_profiles_0);
bdmf_error_t ag_drv_ldpc_dec_per_onu_iter_profiles_0_get(ldpc_dec_per_onu_iter_profiles_0 *dec_per_onu_iter_profiles_0);
bdmf_error_t ag_drv_ldpc_dec_early_fail_det_0_set(uint16_t cfg_ldpc_early_cw_fail_par_cnt_thresh_0, uint8_t cfg_ldpc_early_cw_fail_det_iter_0, bdmf_boolean cfg_ldpc_early_cw_fail_det_en_0);
bdmf_error_t ag_drv_ldpc_dec_early_fail_det_0_get(uint16_t *cfg_ldpc_early_cw_fail_par_cnt_thresh_0, uint8_t *cfg_ldpc_early_cw_fail_det_iter_0, bdmf_boolean *cfg_ldpc_early_cw_fail_det_en_0);
bdmf_error_t ag_drv_ldpc_dec_dyn_scaling_0_set(bdmf_boolean cfg_ldpc_dynamic_c2v_scaling_en_0);
bdmf_error_t ag_drv_ldpc_dec_dyn_scaling_0_get(bdmf_boolean *cfg_ldpc_dynamic_c2v_scaling_en_0);
bdmf_error_t ag_drv_ldpc_dec_dyn_scale_thresh_0_0_set(const ldpc_dec_dyn_scale_thresh_0_0 *dec_dyn_scale_thresh_0_0);
bdmf_error_t ag_drv_ldpc_dec_dyn_scale_thresh_0_0_get(ldpc_dec_dyn_scale_thresh_0_0 *dec_dyn_scale_thresh_0_0);
bdmf_error_t ag_drv_ldpc_dec_dyn_scale_thresh_1_0_set(const ldpc_dec_dyn_scale_thresh_1_0 *dec_dyn_scale_thresh_1_0);
bdmf_error_t ag_drv_ldpc_dec_dyn_scale_thresh_1_0_get(ldpc_dec_dyn_scale_thresh_1_0 *dec_dyn_scale_thresh_1_0);
bdmf_error_t ag_drv_ldpc_dec_load_det_0_set(bdmf_boolean cfg_ldpc_dec_clr_rt_status_avg_iter_cnt_0, uint8_t ldpc_dec_rt_status_avg_iter_cnt_0);
bdmf_error_t ag_drv_ldpc_dec_load_det_0_get(bdmf_boolean *cfg_ldpc_dec_clr_rt_status_avg_iter_cnt_0, uint8_t *ldpc_dec_rt_status_avg_iter_cnt_0);
bdmf_error_t ag_drv_ldpc_dec_stat_cw_cnt_0_set(uint32_t xxv_ldpc_dec_stat_cw_cnt_0);
bdmf_error_t ag_drv_ldpc_dec_stat_cw_cnt_0_get(uint32_t *xxv_ldpc_dec_stat_cw_cnt_0);
bdmf_error_t ag_drv_ldpc_dec_stat_cw_fail_cnt_0_set(uint32_t xxv_ldpc_dec_stat_cw_fail_cnt_0);
bdmf_error_t ag_drv_ldpc_dec_stat_cw_fail_cnt_0_get(uint32_t *xxv_ldpc_dec_stat_cw_fail_cnt_0);
bdmf_error_t ag_drv_ldpc_dec_stat_biterr_01_cnt_0_set(uint32_t xxv_ldpc_dec_stat_biterr_01_cnt_0);
bdmf_error_t ag_drv_ldpc_dec_stat_biterr_01_cnt_0_get(uint32_t *xxv_ldpc_dec_stat_biterr_01_cnt_0);
bdmf_error_t ag_drv_ldpc_dec_stat_biterr_10_cnt_0_set(uint32_t xxv_ldpc_dec_stat_biterr_10_cnt_0);
bdmf_error_t ag_drv_ldpc_dec_stat_biterr_10_cnt_0_get(uint32_t *xxv_ldpc_dec_stat_biterr_10_cnt_0);
bdmf_error_t ag_drv_ldpc_enc_itu_onu_tx_latency_cfg_set(uint16_t cfg_ldpc_enc_itu_onu_tx_latency_threshold);
bdmf_error_t ag_drv_ldpc_enc_itu_onu_tx_latency_cfg_get(uint16_t *cfg_ldpc_enc_itu_onu_tx_latency_threshold);
bdmf_error_t ag_drv_ldpc_dec_ctrl_1_set(const ldpc_dec_ctrl_1 *dec_ctrl_1);
bdmf_error_t ag_drv_ldpc_dec_ctrl_1_get(ldpc_dec_ctrl_1 *dec_ctrl_1);
bdmf_error_t ag_drv_ldpc_dec_scale_1_set(uint8_t cfg_xxv_ldpc_dec_scale_1);
bdmf_error_t ag_drv_ldpc_dec_scale_1_get(uint8_t *cfg_xxv_ldpc_dec_scale_1);
bdmf_error_t ag_drv_ldpc_dec_llr_max_1_set(uint8_t cfg_xxv_ldpc_dec_llr_max_1);
bdmf_error_t ag_drv_ldpc_dec_llr_max_1_get(uint8_t *cfg_xxv_ldpc_dec_llr_max_1);
bdmf_error_t ag_drv_ldpc_dec_llr_scale_1_set(uint8_t cfg_xxv_ldpc_dec_llr_offset_pos_1, uint8_t cfg_xxv_ldpc_dec_llr_max_offset_1, uint8_t cfg_xxv_ldpc_dec_llr_scale_1);
bdmf_error_t ag_drv_ldpc_dec_llr_scale_1_get(uint8_t *cfg_xxv_ldpc_dec_llr_offset_pos_1, uint8_t *cfg_xxv_ldpc_dec_llr_max_offset_1, uint8_t *cfg_xxv_ldpc_dec_llr_scale_1);
bdmf_error_t ag_drv_ldpc_dec_per_onu_iter_profiles_1_set(const ldpc_dec_per_onu_iter_profiles_1 *dec_per_onu_iter_profiles_1);
bdmf_error_t ag_drv_ldpc_dec_per_onu_iter_profiles_1_get(ldpc_dec_per_onu_iter_profiles_1 *dec_per_onu_iter_profiles_1);
bdmf_error_t ag_drv_ldpc_dec_early_fail_det_1_set(uint16_t cfg_ldpc_early_cw_fail_par_cnt_thresh_1, uint8_t cfg_ldpc_early_cw_fail_det_iter_1, bdmf_boolean cfg_ldpc_early_cw_fail_det_en_1);
bdmf_error_t ag_drv_ldpc_dec_early_fail_det_1_get(uint16_t *cfg_ldpc_early_cw_fail_par_cnt_thresh_1, uint8_t *cfg_ldpc_early_cw_fail_det_iter_1, bdmf_boolean *cfg_ldpc_early_cw_fail_det_en_1);
bdmf_error_t ag_drv_ldpc_dec_dyn_scaling_1_set(bdmf_boolean cfg_ldpc_dynamic_c2v_scaling_en_1);
bdmf_error_t ag_drv_ldpc_dec_dyn_scaling_1_get(bdmf_boolean *cfg_ldpc_dynamic_c2v_scaling_en_1);
bdmf_error_t ag_drv_ldpc_dec_dyn_scale_thresh_0_1_set(const ldpc_dec_dyn_scale_thresh_0_1 *dec_dyn_scale_thresh_0_1);
bdmf_error_t ag_drv_ldpc_dec_dyn_scale_thresh_0_1_get(ldpc_dec_dyn_scale_thresh_0_1 *dec_dyn_scale_thresh_0_1);
bdmf_error_t ag_drv_ldpc_dec_dyn_scale_thresh_1_1_set(const ldpc_dec_dyn_scale_thresh_1_1 *dec_dyn_scale_thresh_1_1);
bdmf_error_t ag_drv_ldpc_dec_dyn_scale_thresh_1_1_get(ldpc_dec_dyn_scale_thresh_1_1 *dec_dyn_scale_thresh_1_1);
bdmf_error_t ag_drv_ldpc_dec_load_det_1_set(bdmf_boolean cfg_ldpc_dec_clr_rt_status_avg_iter_cnt_1, uint8_t ldpc_dec_rt_status_avg_iter_cnt_1);
bdmf_error_t ag_drv_ldpc_dec_load_det_1_get(bdmf_boolean *cfg_ldpc_dec_clr_rt_status_avg_iter_cnt_1, uint8_t *ldpc_dec_rt_status_avg_iter_cnt_1);
bdmf_error_t ag_drv_ldpc_dec_stat_cw_cnt_1_set(uint32_t xxv_ldpc_dec_stat_cw_cnt_1);
bdmf_error_t ag_drv_ldpc_dec_stat_cw_cnt_1_get(uint32_t *xxv_ldpc_dec_stat_cw_cnt_1);
bdmf_error_t ag_drv_ldpc_dec_stat_cw_fail_cnt_1_set(uint32_t xxv_ldpc_dec_stat_cw_fail_cnt_1);
bdmf_error_t ag_drv_ldpc_dec_stat_cw_fail_cnt_1_get(uint32_t *xxv_ldpc_dec_stat_cw_fail_cnt_1);
bdmf_error_t ag_drv_ldpc_dec_stat_biterr_01_cnt_1_set(uint32_t xxv_ldpc_dec_stat_biterr_01_cnt_1);
bdmf_error_t ag_drv_ldpc_dec_stat_biterr_01_cnt_1_get(uint32_t *xxv_ldpc_dec_stat_biterr_01_cnt_1);
bdmf_error_t ag_drv_ldpc_dec_stat_biterr_10_cnt_1_set(uint32_t xxv_ldpc_dec_stat_biterr_10_cnt_1);
bdmf_error_t ag_drv_ldpc_dec_stat_biterr_10_cnt_1_get(uint32_t *xxv_ldpc_dec_stat_biterr_10_cnt_1);
bdmf_error_t ag_drv_ldpc_dec_per_onu_iter_profile_map_0_set(uint32_t cfg_ldpc_dec_per_onu_profile_map_0);
bdmf_error_t ag_drv_ldpc_dec_per_onu_iter_profile_map_0_get(uint32_t *cfg_ldpc_dec_per_onu_profile_map_0);
bdmf_error_t ag_drv_ldpc_dec_per_onu_iter_profile_map_1_set(uint32_t cfg_ldpc_dec_per_onu_profile_map_1);
bdmf_error_t ag_drv_ldpc_dec_per_onu_iter_profile_map_1_get(uint32_t *cfg_ldpc_dec_per_onu_profile_map_1);
bdmf_error_t ag_drv_ldpc_dec_per_onu_iter_profile_map_2_set(uint32_t cfg_ldpc_dec_per_onu_profile_map_2);
bdmf_error_t ag_drv_ldpc_dec_per_onu_iter_profile_map_2_get(uint32_t *cfg_ldpc_dec_per_onu_profile_map_2);
bdmf_error_t ag_drv_ldpc_dec_per_onu_iter_profile_map_3_set(uint32_t cfg_ldpc_dec_per_onu_profile_map_3);
bdmf_error_t ag_drv_ldpc_dec_per_onu_iter_profile_map_3_get(uint32_t *cfg_ldpc_dec_per_onu_profile_map_3);
bdmf_error_t ag_drv_ldpc_dec_per_onu_iter_profile_map_4_set(uint32_t cfg_ldpc_dec_per_onu_profile_map_4);
bdmf_error_t ag_drv_ldpc_dec_per_onu_iter_profile_map_4_get(uint32_t *cfg_ldpc_dec_per_onu_profile_map_4);
bdmf_error_t ag_drv_ldpc_dec_per_onu_iter_profile_map_5_set(uint32_t cfg_ldpc_dec_per_onu_profile_map_5);
bdmf_error_t ag_drv_ldpc_dec_per_onu_iter_profile_map_5_get(uint32_t *cfg_ldpc_dec_per_onu_profile_map_5);
bdmf_error_t ag_drv_ldpc_dec_per_onu_iter_profile_map_6_set(uint32_t cfg_ldpc_dec_per_onu_profile_map_6);
bdmf_error_t ag_drv_ldpc_dec_per_onu_iter_profile_map_6_get(uint32_t *cfg_ldpc_dec_per_onu_profile_map_6);
bdmf_error_t ag_drv_ldpc_dec_per_onu_iter_profile_map_7_set(uint32_t cfg_ldpc_dec_per_onu_profile_map_7);
bdmf_error_t ag_drv_ldpc_dec_per_onu_iter_profile_map_7_get(uint32_t *cfg_ldpc_dec_per_onu_profile_map_7);
bdmf_error_t ag_drv_ldpc_dp_command_set(const ldpc_dp_command *dp_command);
bdmf_error_t ag_drv_ldpc_dp_command_get(ldpc_dp_command *dp_command);
bdmf_error_t ag_drv_ldpc_dp_data0_set(uint32_t dp_data0);
bdmf_error_t ag_drv_ldpc_dp_data0_get(uint32_t *dp_data0);
bdmf_error_t ag_drv_ldpc_dp_data1_set(uint32_t dp_data1);
bdmf_error_t ag_drv_ldpc_dp_data1_get(uint32_t *dp_data1);
bdmf_error_t ag_drv_ldpc_dp_data2_set(uint32_t dp_data2);
bdmf_error_t ag_drv_ldpc_dp_data2_get(uint32_t *dp_data2);
bdmf_error_t ag_drv_ldpc_dp_data3_set(uint32_t dp_data3);
bdmf_error_t ag_drv_ldpc_dp_data3_get(uint32_t *dp_data3);
bdmf_error_t ag_drv_ldpc_dp_data4_set(uint32_t dp_data4);
bdmf_error_t ag_drv_ldpc_dp_data4_get(uint32_t *dp_data4);
bdmf_error_t ag_drv_ldpc_dp_data5_set(uint32_t dp_data5);
bdmf_error_t ag_drv_ldpc_dp_data5_get(uint32_t *dp_data5);
bdmf_error_t ag_drv_ldpc_dp_data6_set(uint32_t dp_data6);
bdmf_error_t ag_drv_ldpc_dp_data6_get(uint32_t *dp_data6);
bdmf_error_t ag_drv_ldpc_dp_data7_set(uint32_t dp_data7);
bdmf_error_t ag_drv_ldpc_dp_data7_get(uint32_t *dp_data7);
bdmf_error_t ag_drv_ldpc_dec_self_test_config_0_set(const ldpc_dec_self_test_config_0 *dec_self_test_config_0);
bdmf_error_t ag_drv_ldpc_dec_self_test_config_0_get(ldpc_dec_self_test_config_0 *dec_self_test_config_0);
bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_seed_0_0_set(uint32_t cfg_ldpc_selftest_prbs_seed_0_0);
bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_seed_0_0_get(uint32_t *cfg_ldpc_selftest_prbs_seed_0_0);
bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_seed_0_1_set(uint32_t cfg_ldpc_selftest_prbs_seed_0_1);
bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_seed_0_1_get(uint32_t *cfg_ldpc_selftest_prbs_seed_0_1);
bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_seed_0_2_set(uint32_t cfg_ldpc_selftest_prbs_seed_0_2);
bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_seed_0_2_get(uint32_t *cfg_ldpc_selftest_prbs_seed_0_2);
bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_seed_0_3_set(uint32_t cfg_ldpc_selftest_prbs_seed_0_3);
bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_seed_0_3_get(uint32_t *cfg_ldpc_selftest_prbs_seed_0_3);
bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_seed_0_4_set(uint32_t cfg_ldpc_selftest_prbs_seed_0_4);
bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_seed_0_4_get(uint32_t *cfg_ldpc_selftest_prbs_seed_0_4);
bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_seed_0_5_set(uint32_t cfg_ldpc_selftest_prbs_seed_0_5);
bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_seed_0_5_get(uint32_t *cfg_ldpc_selftest_prbs_seed_0_5);
bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_seed_0_6_set(uint32_t cfg_ldpc_selftest_prbs_seed_0_6);
bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_seed_0_6_get(uint32_t *cfg_ldpc_selftest_prbs_seed_0_6);
bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_seed_0_7_set(uint32_t cfg_ldpc_selftest_prbs_seed_0_7);
bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_seed_0_7_get(uint32_t *cfg_ldpc_selftest_prbs_seed_0_7);
bdmf_error_t ag_drv_ldpc_dec_self_test_error_rate_0_set(uint32_t cfg_ldpc_selftest_enc_error_rate_0);
bdmf_error_t ag_drv_ldpc_dec_self_test_error_rate_0_get(uint32_t *cfg_ldpc_selftest_enc_error_rate_0);
bdmf_error_t ag_drv_ldpc_dec_self_test_error_mask_0_0_set(uint32_t cfg_ldpc_selftest_enc_error_mask_0_0);
bdmf_error_t ag_drv_ldpc_dec_self_test_error_mask_0_0_get(uint32_t *cfg_ldpc_selftest_enc_error_mask_0_0);
bdmf_error_t ag_drv_ldpc_dec_self_test_error_mask_0_1_set(uint32_t cfg_ldpc_selftest_enc_error_mask_0_1);
bdmf_error_t ag_drv_ldpc_dec_self_test_error_mask_0_1_get(uint32_t *cfg_ldpc_selftest_enc_error_mask_0_1);
bdmf_error_t ag_drv_ldpc_dec_self_test_error_mask_0_2_set(uint32_t cfg_ldpc_selftest_enc_error_mask_0_2);
bdmf_error_t ag_drv_ldpc_dec_self_test_error_mask_0_2_get(uint32_t *cfg_ldpc_selftest_enc_error_mask_0_2);
bdmf_error_t ag_drv_ldpc_dec_self_test_error_mask_0_3_set(uint32_t cfg_ldpc_selftest_enc_error_mask_0_3);
bdmf_error_t ag_drv_ldpc_dec_self_test_error_mask_0_3_get(uint32_t *cfg_ldpc_selftest_enc_error_mask_0_3);
bdmf_error_t ag_drv_ldpc_dec_self_test_error_mask_0_4_set(uint32_t cfg_ldpc_selftest_enc_error_mask_0_4);
bdmf_error_t ag_drv_ldpc_dec_self_test_error_mask_0_4_get(uint32_t *cfg_ldpc_selftest_enc_error_mask_0_4);
bdmf_error_t ag_drv_ldpc_dec_self_test_error_mask_0_5_set(uint32_t cfg_ldpc_selftest_enc_error_mask_0_5);
bdmf_error_t ag_drv_ldpc_dec_self_test_error_mask_0_5_get(uint32_t *cfg_ldpc_selftest_enc_error_mask_0_5);
bdmf_error_t ag_drv_ldpc_dec_self_test_error_mask_0_6_set(uint32_t cfg_ldpc_selftest_enc_error_mask_0_6);
bdmf_error_t ag_drv_ldpc_dec_self_test_error_mask_0_6_get(uint32_t *cfg_ldpc_selftest_enc_error_mask_0_6);
bdmf_error_t ag_drv_ldpc_dec_self_test_error_mask_0_7_set(uint32_t cfg_ldpc_selftest_enc_error_mask_0_7);
bdmf_error_t ag_drv_ldpc_dec_self_test_error_mask_0_7_get(uint32_t *cfg_ldpc_selftest_enc_error_mask_0_7);
bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_chk_status_0_get(bdmf_boolean *ldpc_dec_prbs_chk_lock_0);
bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_chk_prbs_errors_0_set(uint32_t ldpc_dec_prbs_chk_error_cnt_0);
bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_chk_prbs_errors_0_get(uint32_t *ldpc_dec_prbs_chk_error_cnt_0);
bdmf_error_t ag_drv_ldpc_dec_self_test_config_1_set(const ldpc_dec_self_test_config_1 *dec_self_test_config_1);
bdmf_error_t ag_drv_ldpc_dec_self_test_config_1_get(ldpc_dec_self_test_config_1 *dec_self_test_config_1);
bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_seed_1_0_set(uint32_t cfg_ldpc_selftest_prbs_seed_1_0);
bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_seed_1_0_get(uint32_t *cfg_ldpc_selftest_prbs_seed_1_0);
bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_seed_1_1_set(uint32_t cfg_ldpc_selftest_prbs_seed_1_1);
bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_seed_1_1_get(uint32_t *cfg_ldpc_selftest_prbs_seed_1_1);
bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_seed_1_2_set(uint32_t cfg_ldpc_selftest_prbs_seed_1_2);
bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_seed_1_2_get(uint32_t *cfg_ldpc_selftest_prbs_seed_1_2);
bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_seed_1_3_set(uint32_t cfg_ldpc_selftest_prbs_seed_1_3);
bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_seed_1_3_get(uint32_t *cfg_ldpc_selftest_prbs_seed_1_3);
bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_seed_1_4_set(uint32_t cfg_ldpc_selftest_prbs_seed_1_4);
bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_seed_1_4_get(uint32_t *cfg_ldpc_selftest_prbs_seed_1_4);
bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_seed_1_5_set(uint32_t cfg_ldpc_selftest_prbs_seed_1_5);
bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_seed_1_5_get(uint32_t *cfg_ldpc_selftest_prbs_seed_1_5);
bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_seed_1_6_set(uint32_t cfg_ldpc_selftest_prbs_seed_1_6);
bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_seed_1_6_get(uint32_t *cfg_ldpc_selftest_prbs_seed_1_6);
bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_seed_1_7_set(uint32_t cfg_ldpc_selftest_prbs_seed_1_7);
bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_seed_1_7_get(uint32_t *cfg_ldpc_selftest_prbs_seed_1_7);
bdmf_error_t ag_drv_ldpc_dec_self_test_error_rate_1_set(uint32_t cfg_ldpc_selftest_enc_error_rate_1);
bdmf_error_t ag_drv_ldpc_dec_self_test_error_rate_1_get(uint32_t *cfg_ldpc_selftest_enc_error_rate_1);
bdmf_error_t ag_drv_ldpc_dec_self_test_error_mask_1_0_set(uint32_t cfg_ldpc_selftest_enc_error_mask_1_0);
bdmf_error_t ag_drv_ldpc_dec_self_test_error_mask_1_0_get(uint32_t *cfg_ldpc_selftest_enc_error_mask_1_0);
bdmf_error_t ag_drv_ldpc_dec_self_test_error_mask_1_1_set(uint32_t cfg_ldpc_selftest_enc_error_mask_1_1);
bdmf_error_t ag_drv_ldpc_dec_self_test_error_mask_1_1_get(uint32_t *cfg_ldpc_selftest_enc_error_mask_1_1);
bdmf_error_t ag_drv_ldpc_dec_self_test_error_mask_1_2_set(uint32_t cfg_ldpc_selftest_enc_error_mask_1_2);
bdmf_error_t ag_drv_ldpc_dec_self_test_error_mask_1_2_get(uint32_t *cfg_ldpc_selftest_enc_error_mask_1_2);
bdmf_error_t ag_drv_ldpc_dec_self_test_error_mask_1_3_set(uint32_t cfg_ldpc_selftest_enc_error_mask_1_3);
bdmf_error_t ag_drv_ldpc_dec_self_test_error_mask_1_3_get(uint32_t *cfg_ldpc_selftest_enc_error_mask_1_3);
bdmf_error_t ag_drv_ldpc_dec_self_test_error_mask_1_4_set(uint32_t cfg_ldpc_selftest_enc_error_mask_1_4);
bdmf_error_t ag_drv_ldpc_dec_self_test_error_mask_1_4_get(uint32_t *cfg_ldpc_selftest_enc_error_mask_1_4);
bdmf_error_t ag_drv_ldpc_dec_self_test_error_mask_1_5_set(uint32_t cfg_ldpc_selftest_enc_error_mask_1_5);
bdmf_error_t ag_drv_ldpc_dec_self_test_error_mask_1_5_get(uint32_t *cfg_ldpc_selftest_enc_error_mask_1_5);
bdmf_error_t ag_drv_ldpc_dec_self_test_error_mask_1_6_set(uint32_t cfg_ldpc_selftest_enc_error_mask_1_6);
bdmf_error_t ag_drv_ldpc_dec_self_test_error_mask_1_6_get(uint32_t *cfg_ldpc_selftest_enc_error_mask_1_6);
bdmf_error_t ag_drv_ldpc_dec_self_test_error_mask_1_7_set(uint32_t cfg_ldpc_selftest_enc_error_mask_1_7);
bdmf_error_t ag_drv_ldpc_dec_self_test_error_mask_1_7_get(uint32_t *cfg_ldpc_selftest_enc_error_mask_1_7);
bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_chk_status_1_get(bdmf_boolean *ldpc_dec_prbs_chk_lock_1);
bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_chk_prbs_errors_1_set(uint32_t ldpc_dec_prbs_chk_error_cnt_1);
bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_chk_prbs_errors_1_get(uint32_t *ldpc_dec_prbs_chk_error_cnt_1);
bdmf_error_t ag_drv_ldpc_bpcm_zone_active_get(uint8_t *ldpc_zone_reset_state, uint8_t *ldpc_zone_clock_state);
bdmf_error_t ag_drv_ldpc_aeth_prbs_self_test_ham_pat_0_set(uint32_t cfg_ldpc_aeth_prbs_bd_ham_pat_0);
bdmf_error_t ag_drv_ldpc_aeth_prbs_self_test_ham_pat_0_get(uint32_t *cfg_ldpc_aeth_prbs_bd_ham_pat_0);
bdmf_error_t ag_drv_ldpc_aeth_prbs_self_test_ham_pat_1_set(uint32_t cfg_ldpc_aeth_prbs_bd_ham_pat_1);
bdmf_error_t ag_drv_ldpc_aeth_prbs_self_test_ham_pat_1_get(uint32_t *cfg_ldpc_aeth_prbs_bd_ham_pat_1);
bdmf_error_t ag_drv_ldpc_aeth_prbs_self_test_ham_pat_2_set(uint32_t cfg_ldpc_aeth_prbs_bd_ham_pat_2);
bdmf_error_t ag_drv_ldpc_aeth_prbs_self_test_ham_pat_2_get(uint32_t *cfg_ldpc_aeth_prbs_bd_ham_pat_2);
bdmf_error_t ag_drv_ldpc_aeth_prbs_self_test_ham_pat_3_set(uint32_t cfg_ldpc_aeth_prbs_bd_ham_pat_3);
bdmf_error_t ag_drv_ldpc_aeth_prbs_self_test_ham_pat_3_get(uint32_t *cfg_ldpc_aeth_prbs_bd_ham_pat_3);
bdmf_error_t ag_drv_ldpc_aeth_prbs_self_test_ham_pat_4_set(uint32_t cfg_ldpc_aeth_prbs_bd_ham_pat_4);
bdmf_error_t ag_drv_ldpc_aeth_prbs_self_test_ham_pat_4_get(uint32_t *cfg_ldpc_aeth_prbs_bd_ham_pat_4);
bdmf_error_t ag_drv_ldpc_aeth_prbs_self_test_ham_pat_5_set(uint32_t cfg_ldpc_aeth_prbs_bd_ham_pat_5);
bdmf_error_t ag_drv_ldpc_aeth_prbs_self_test_ham_pat_5_get(uint32_t *cfg_ldpc_aeth_prbs_bd_ham_pat_5);
bdmf_error_t ag_drv_ldpc_aeth_prbs_self_test_ham_pat_6_set(uint32_t cfg_ldpc_aeth_prbs_bd_ham_pat_6);
bdmf_error_t ag_drv_ldpc_aeth_prbs_self_test_ham_pat_6_get(uint32_t *cfg_ldpc_aeth_prbs_bd_ham_pat_6);
bdmf_error_t ag_drv_ldpc_aeth_prbs_self_test_gen_rate_set(uint16_t cfg_ldpc_enc_prbs_gen_rate);
bdmf_error_t ag_drv_ldpc_aeth_prbs_self_test_gen_rate_get(uint16_t *cfg_ldpc_enc_prbs_gen_rate);

#endif