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

#ifndef _HSP_TX_PROFILE_25G_AG_H_
#define _HSP_TX_PROFILE_25G_AG_H_

#include "access_macros.h"
#include "bdmf_interface.h"
#ifdef USE_BDMF_SHELL
#include "bdmf_shell.h"
#endif
#include "rdp_common.h"


/**************************************************************************************************/
/* delimiter_len: delimiter_length - delimiter length in octets; size allowed are 4/8.            */
/* preamble_len: preamble_length - preamble length in octets; four-bit integer; range 1-8.        */
/* n_psbu: num_of_psbu - The number of PSBu (Preamble+Delimiter).For XGPON - 1 (default)For HSP - */
/*          1..4                                                                                  */
/* fec_ind: FEC_IND - Enable for fec insertion                                                    */
/* preamble_total_len: preamble_total_length - preamble total length = preamble_length * preambel */
/*                     _reapt                                                                     */
/* prof_en: profile_en - If this bit isnt set and the profile_filter_en  bit in the AF_ERR_FILT   */
/*          register is set, every access of this profile will be filtered                        */
/**************************************************************************************************/
typedef struct
{
    uint8_t delimiter_len;
    uint8_t preamble_len;
    uint8_t n_psbu;
    bdmf_boolean fec_ind;
    uint16_t preamble_total_len;
    bdmf_boolean prof_en;
} hsp_tx_profile_25g_profile_ctrl;


/**************************************************************************************************/
/* prmbl_type: preamble_type - Preamble pattern type:custom - by configuring the pattern length,r */
/*             epeat and dw length.PRBS                                                           */
/* prmbl_align: msb_aligned - Alignment of the preamble to the msb                                */
/* prmbl_pat_len: preamble_pattern_length - Preamble pattern length (Relevant for custom pattern) */
/* prmbl_pad_len: preamble_padding_length - The number of 4 zero padding bitsrange 0 - 15(number  */
/*                of padding bits 0 - 60)                                                         */
/* prmbl_prbs_type: prbs_type - PRBS Type:supported types are 7-15                                */
/* prmbl_dw_cnt: preamble_dword_count - The number of 64bits in the preabmble                     */
/**************************************************************************************************/
typedef struct
{
    bdmf_boolean prmbl_type;
    bdmf_boolean prmbl_align;
    uint8_t prmbl_pat_len;
    uint8_t prmbl_pad_len;
    uint8_t prmbl_prbs_type;
    uint16_t prmbl_dw_cnt;
} hsp_tx_profile_25g_prmbl_ctrl_0;


/**************************************************************************************************/
/* prmbl_type: preamble_type - Preamble pattern type:custom - by configuring the pattern length,r */
/*             epeat and dw length.PRBS                                                           */
/* prmbl_align: msb_aligned - Alignment of the preamble to the msb                                */
/* prmbl_pat_len: preamble_pattern_length - Preamble pattern length (Relevant for custom pattern) */
/* prmbl_pad_len: preamble_padding_length - The number of 4 zero padding bitsrange 0 - 15(number  */
/*                of padding bits 0 - 60)                                                         */
/* prmbl_prbs_type: prbs_type - PRBS Type:supported types are 7-15                                */
/* prmbl_dw_cnt: preamble_dword_count - The number of 64bits in the preabmble                     */
/**************************************************************************************************/
typedef struct
{
    bdmf_boolean prmbl_type;
    bdmf_boolean prmbl_align;
    uint8_t prmbl_pat_len;
    uint8_t prmbl_pad_len;
    uint8_t prmbl_prbs_type;
    uint16_t prmbl_dw_cnt;
} hsp_tx_profile_25g_prmbl_ctrl_1;


/**************************************************************************************************/
/* prmbl_type: preamble_type - Preamble pattern type:custom - by configuring the pattern length,r */
/*             epeat and dw length.PRBS                                                           */
/* prmbl_align: msb_aligned - Alignment of the preamble to the msb                                */
/* prmbl_pat_len: preamble_pattern_length - Preamble pattern length (Relevant for custom pattern) */
/* prmbl_pad_len: preamble_padding_length - The number of 4 zero padding bitsrange 0 - 15(number  */
/*                of padding bits 0 - 60)                                                         */
/* prmbl_prbs_type: prbs_type - PRBS Type:supported types are 7-15                                */
/* prmbl_dw_cnt: preamble_dword_count - The number of 64bits in the preabmble                     */
/**************************************************************************************************/
typedef struct
{
    bdmf_boolean prmbl_type;
    bdmf_boolean prmbl_align;
    uint8_t prmbl_pat_len;
    uint8_t prmbl_pad_len;
    uint8_t prmbl_prbs_type;
    uint16_t prmbl_dw_cnt;
} hsp_tx_profile_25g_prmbl_ctrl_2;


/**************************************************************************************************/
/* prmbl_type: preamble_type - Preamble pattern type:custom - by configuring the pattern length,r */
/*             epeat and dw length.PRBS                                                           */
/* prmbl_align: msb_aligned - Alignment of the preamble to the msb                                */
/* prmbl_pat_len: preamble_pattern_length - Preamble pattern length (Relevant for custom pattern) */
/* prmbl_pad_len: preamble_padding_length - The number of 4 zero padding bitsrange 0 - 15(number  */
/*                of padding bits 0 - 60)                                                         */
/* prmbl_prbs_type: prbs_type - PRBS Type:supported types are 7-15                                */
/* prmbl_dw_cnt: preamble_dword_count - The number of 64bits in the preabmble                     */
/**************************************************************************************************/
typedef struct
{
    bdmf_boolean prmbl_type;
    bdmf_boolean prmbl_align;
    uint8_t prmbl_pat_len;
    uint8_t prmbl_pad_len;
    uint8_t prmbl_prbs_type;
    uint16_t prmbl_dw_cnt;
} hsp_tx_profile_25g_prmbl_ctrl_3;

bdmf_error_t ag_drv_hsp_tx_profile_25g_profile_ctrl_set(uint32_t profile_ctrl_table, const hsp_tx_profile_25g_profile_ctrl *profile_ctrl);
bdmf_error_t ag_drv_hsp_tx_profile_25g_profile_ctrl_get(uint32_t profile_ctrl_table, hsp_tx_profile_25g_profile_ctrl *profile_ctrl);
bdmf_error_t ag_drv_hsp_tx_profile_25g_preamble_0_set(uint32_t preamble_0_table, uint32_t value);
bdmf_error_t ag_drv_hsp_tx_profile_25g_preamble_0_get(uint32_t preamble_0_table, uint32_t *value);
bdmf_error_t ag_drv_hsp_tx_profile_25g_preamble_1_set(uint32_t preamble_1_table, uint32_t value);
bdmf_error_t ag_drv_hsp_tx_profile_25g_preamble_1_get(uint32_t preamble_1_table, uint32_t *value);
bdmf_error_t ag_drv_hsp_tx_profile_25g_preamble_2_set(uint32_t preamble_2_table, uint32_t value);
bdmf_error_t ag_drv_hsp_tx_profile_25g_preamble_2_get(uint32_t preamble_2_table, uint32_t *value);
bdmf_error_t ag_drv_hsp_tx_profile_25g_preamble_3_set(uint32_t preamble_3_table, uint32_t value);
bdmf_error_t ag_drv_hsp_tx_profile_25g_preamble_3_get(uint32_t preamble_3_table, uint32_t *value);
bdmf_error_t ag_drv_hsp_tx_profile_25g_preamble_4_set(uint32_t preamble_4_table, uint32_t value);
bdmf_error_t ag_drv_hsp_tx_profile_25g_preamble_4_get(uint32_t preamble_4_table, uint32_t *value);
bdmf_error_t ag_drv_hsp_tx_profile_25g_preamble_5_set(uint32_t preamble_5_table, uint32_t value);
bdmf_error_t ag_drv_hsp_tx_profile_25g_preamble_5_get(uint32_t preamble_5_table, uint32_t *value);
bdmf_error_t ag_drv_hsp_tx_profile_25g_preamble_6_set(uint32_t preamble_6_table, uint32_t value);
bdmf_error_t ag_drv_hsp_tx_profile_25g_preamble_6_get(uint32_t preamble_6_table, uint32_t *value);
bdmf_error_t ag_drv_hsp_tx_profile_25g_preamble_7_set(uint32_t preamble_7_table, uint32_t value);
bdmf_error_t ag_drv_hsp_tx_profile_25g_preamble_7_get(uint32_t preamble_7_table, uint32_t *value);
bdmf_error_t ag_drv_hsp_tx_profile_25g_delimiter_0_set(uint32_t delimiter_0_table, uint32_t value);
bdmf_error_t ag_drv_hsp_tx_profile_25g_delimiter_0_get(uint32_t delimiter_0_table, uint32_t *value);
bdmf_error_t ag_drv_hsp_tx_profile_25g_delimiter_1_set(uint32_t delimiter_1_table, uint32_t value);
bdmf_error_t ag_drv_hsp_tx_profile_25g_delimiter_1_get(uint32_t delimiter_1_table, uint32_t *value);
bdmf_error_t ag_drv_hsp_tx_profile_25g_delimiter_2_set(uint32_t delimiter_2_table, uint32_t value);
bdmf_error_t ag_drv_hsp_tx_profile_25g_delimiter_2_get(uint32_t delimiter_2_table, uint32_t *value);
bdmf_error_t ag_drv_hsp_tx_profile_25g_delimiter_3_set(uint32_t delimiter_3_table, uint32_t value);
bdmf_error_t ag_drv_hsp_tx_profile_25g_delimiter_3_get(uint32_t delimiter_3_table, uint32_t *value);
bdmf_error_t ag_drv_hsp_tx_profile_25g_delimiter_4_set(uint32_t delimiter_4_table, uint32_t value);
bdmf_error_t ag_drv_hsp_tx_profile_25g_delimiter_4_get(uint32_t delimiter_4_table, uint32_t *value);
bdmf_error_t ag_drv_hsp_tx_profile_25g_delimiter_5_set(uint32_t delimiter_5_table, uint32_t value);
bdmf_error_t ag_drv_hsp_tx_profile_25g_delimiter_5_get(uint32_t delimiter_5_table, uint32_t *value);
bdmf_error_t ag_drv_hsp_tx_profile_25g_delimiter_6_set(uint32_t delimiter_6_table, uint32_t value);
bdmf_error_t ag_drv_hsp_tx_profile_25g_delimiter_6_get(uint32_t delimiter_6_table, uint32_t *value);
bdmf_error_t ag_drv_hsp_tx_profile_25g_delimiter_7_set(uint32_t delimiter_7_table, uint32_t value);
bdmf_error_t ag_drv_hsp_tx_profile_25g_delimiter_7_get(uint32_t delimiter_7_table, uint32_t *value);
bdmf_error_t ag_drv_hsp_tx_profile_25g_prmbl_ctrl_0_set(uint32_t prmbl_ctrl_0_table, const hsp_tx_profile_25g_prmbl_ctrl_0 *prmbl_ctrl_0);
bdmf_error_t ag_drv_hsp_tx_profile_25g_prmbl_ctrl_0_get(uint32_t prmbl_ctrl_0_table, hsp_tx_profile_25g_prmbl_ctrl_0 *prmbl_ctrl_0);
bdmf_error_t ag_drv_hsp_tx_profile_25g_prmbl_ctrl_1_set(uint32_t prmbl_ctrl_1_table, const hsp_tx_profile_25g_prmbl_ctrl_1 *prmbl_ctrl_1);
bdmf_error_t ag_drv_hsp_tx_profile_25g_prmbl_ctrl_1_get(uint32_t prmbl_ctrl_1_table, hsp_tx_profile_25g_prmbl_ctrl_1 *prmbl_ctrl_1);
bdmf_error_t ag_drv_hsp_tx_profile_25g_prmbl_ctrl_2_set(uint32_t prmbl_ctrl_2_table, const hsp_tx_profile_25g_prmbl_ctrl_2 *prmbl_ctrl_2);
bdmf_error_t ag_drv_hsp_tx_profile_25g_prmbl_ctrl_2_get(uint32_t prmbl_ctrl_2_table, hsp_tx_profile_25g_prmbl_ctrl_2 *prmbl_ctrl_2);
bdmf_error_t ag_drv_hsp_tx_profile_25g_prmbl_ctrl_3_set(uint32_t prmbl_ctrl_3_table, const hsp_tx_profile_25g_prmbl_ctrl_3 *prmbl_ctrl_3);
bdmf_error_t ag_drv_hsp_tx_profile_25g_prmbl_ctrl_3_get(uint32_t prmbl_ctrl_3_table, hsp_tx_profile_25g_prmbl_ctrl_3 *prmbl_ctrl_3);
bdmf_error_t ag_drv_hsp_tx_profile_25g_delimiter_ctrl_0_set(uint32_t delimiter_ctrl_0_table, uint8_t delimiter_len);
bdmf_error_t ag_drv_hsp_tx_profile_25g_delimiter_ctrl_0_get(uint32_t delimiter_ctrl_0_table, uint8_t *delimiter_len);
bdmf_error_t ag_drv_hsp_tx_profile_25g_delimiter_ctrl_1_set(uint32_t delimiter_ctrl_1_table, uint8_t delimiter_len);
bdmf_error_t ag_drv_hsp_tx_profile_25g_delimiter_ctrl_1_get(uint32_t delimiter_ctrl_1_table, uint8_t *delimiter_len);
bdmf_error_t ag_drv_hsp_tx_profile_25g_delimiter_ctrl_2_set(uint32_t delimiter_ctrl_2_table, uint8_t delimiter_len);
bdmf_error_t ag_drv_hsp_tx_profile_25g_delimiter_ctrl_2_get(uint32_t delimiter_ctrl_2_table, uint8_t *delimiter_len);
bdmf_error_t ag_drv_hsp_tx_profile_25g_delimiter_ctrl_3_set(uint32_t delimiter_ctrl_3_table, uint8_t delimiter_len);
bdmf_error_t ag_drv_hsp_tx_profile_25g_delimiter_ctrl_3_get(uint32_t delimiter_ctrl_3_table, uint8_t *delimiter_len);
bdmf_error_t ag_drv_hsp_tx_profile_25g_prmbl_prbs_seed_0_set(uint32_t prmbl_prbs_seed_0_table, uint16_t prmbl_prbs_seed, bdmf_boolean prmbl_prbs_gld_seed);
bdmf_error_t ag_drv_hsp_tx_profile_25g_prmbl_prbs_seed_0_get(uint32_t prmbl_prbs_seed_0_table, uint16_t *prmbl_prbs_seed, bdmf_boolean *prmbl_prbs_gld_seed);
bdmf_error_t ag_drv_hsp_tx_profile_25g_prmbl_prbs_seed_1_set(uint32_t prmbl_prbs_seed_1_table, uint16_t prmbl_prbs_seed, bdmf_boolean prmbl_prbs_gld_seed);
bdmf_error_t ag_drv_hsp_tx_profile_25g_prmbl_prbs_seed_1_get(uint32_t prmbl_prbs_seed_1_table, uint16_t *prmbl_prbs_seed, bdmf_boolean *prmbl_prbs_gld_seed);
bdmf_error_t ag_drv_hsp_tx_profile_25g_prmbl_prbs_seed_2_set(uint32_t prmbl_prbs_seed_2_table, uint16_t prmbl_prbs_seed, bdmf_boolean prmbl_prbs_gld_seed);
bdmf_error_t ag_drv_hsp_tx_profile_25g_prmbl_prbs_seed_2_get(uint32_t prmbl_prbs_seed_2_table, uint16_t *prmbl_prbs_seed, bdmf_boolean *prmbl_prbs_gld_seed);
bdmf_error_t ag_drv_hsp_tx_profile_25g_prmbl_prbs_seed_3_set(uint32_t prmbl_prbs_seed_3_table, uint16_t prmbl_prbs_seed, bdmf_boolean prmbl_prbs_gld_seed);
bdmf_error_t ag_drv_hsp_tx_profile_25g_prmbl_prbs_seed_3_get(uint32_t prmbl_prbs_seed_3_table, uint16_t *prmbl_prbs_seed, bdmf_boolean *prmbl_prbs_gld_seed);

#ifdef USE_BDMF_SHELL
enum
{
    cli_hsp_tx_profile_25g_profile_ctrl,
    cli_hsp_tx_profile_25g_preamble_0,
    cli_hsp_tx_profile_25g_preamble_1,
    cli_hsp_tx_profile_25g_preamble_2,
    cli_hsp_tx_profile_25g_preamble_3,
    cli_hsp_tx_profile_25g_preamble_4,
    cli_hsp_tx_profile_25g_preamble_5,
    cli_hsp_tx_profile_25g_preamble_6,
    cli_hsp_tx_profile_25g_preamble_7,
    cli_hsp_tx_profile_25g_delimiter_0,
    cli_hsp_tx_profile_25g_delimiter_1,
    cli_hsp_tx_profile_25g_delimiter_2,
    cli_hsp_tx_profile_25g_delimiter_3,
    cli_hsp_tx_profile_25g_delimiter_4,
    cli_hsp_tx_profile_25g_delimiter_5,
    cli_hsp_tx_profile_25g_delimiter_6,
    cli_hsp_tx_profile_25g_delimiter_7,
    cli_hsp_tx_profile_25g_prmbl_ctrl_0,
    cli_hsp_tx_profile_25g_prmbl_ctrl_1,
    cli_hsp_tx_profile_25g_prmbl_ctrl_2,
    cli_hsp_tx_profile_25g_prmbl_ctrl_3,
    cli_hsp_tx_profile_25g_delimiter_ctrl_0,
    cli_hsp_tx_profile_25g_delimiter_ctrl_1,
    cli_hsp_tx_profile_25g_delimiter_ctrl_2,
    cli_hsp_tx_profile_25g_delimiter_ctrl_3,
    cli_hsp_tx_profile_25g_prmbl_prbs_seed_0,
    cli_hsp_tx_profile_25g_prmbl_prbs_seed_1,
    cli_hsp_tx_profile_25g_prmbl_prbs_seed_2,
    cli_hsp_tx_profile_25g_prmbl_prbs_seed_3,
};

int bcm_hsp_tx_profile_25g_cli_get(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms);
bdmfmon_handle_t ag_drv_hsp_tx_profile_25g_cli_init(bdmfmon_handle_t driver_dir);
#endif


#endif

