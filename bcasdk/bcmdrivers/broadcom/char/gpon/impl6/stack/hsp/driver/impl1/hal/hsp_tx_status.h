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


#ifndef _HSP_TX_STATUS_AG_H_
#define _HSP_TX_STATUS_AG_H_

#include "access_macros.h"
#include "bdmf_interface.h"
#ifdef USE_BDMF_SHELL
#include "bdmf_shell.h"
#endif
#include "rdp_common.h"


/**************************************************************************************************/
/* q0_overrun: q0_overrun - Queue 0 FrontEnd buffer overrun                                       */
/* q1_overrun: q1_overrun - Queue 1 FrontEnd buffer overrun                                       */
/* q2_overrun: q2_overrun - Queue 2 FrontEnd buffer overrun                                       */
/* q3_overrun: q3_overrun - Queue 3 FrontEnd buffer overrun                                       */
/* q4_overrun: q4_overrun - Queue 4 FrontEnd buffer overrun                                       */
/* q5_overrun: q5_overrun - Queue 5 FrontEnd buffer overrun                                       */
/* q6_overrun: q6_overrun - Queue 6 FrontEnd buffer overrun                                       */
/* q7_overrun: q7_overrun - Queue 7 FrontEnd buffer overrun                                       */
/* q8_overrun: q8_overrun - Queue 8 FrontEnd buffer overrun                                       */
/* q9_overrun: q9_overrun - Queue 9 FrontEnd buffer overrun                                       */
/* q10_overrun: q10_overrun - Queue 10 FrontEnd buffer overrun                                    */
/* q11_overrun: q11_overrun - Queue 11 FrontEnd buffer overrun                                    */
/* q12_overrun: q12_overrun - Queue 12 FrontEnd buffer overrun                                    */
/* q13_overrun: q13_overrun - Queue 13 FrontEnd buffer overrun                                    */
/* q14_overrun: q14_overrun - Queue 14 FrontEnd buffer overrun                                    */
/* q15_overrun: q15_overrun - Queue 15 FrontEnd buffer overrun                                    */
/* q16_overrun: q16_overrun - Queue 16 FrontEnd buffer overrun                                    */
/* q17_overrun: q17_overrun - Queue 17 FrontEnd buffer overrun                                    */
/* q18_overrun: q18_overrun - Queue 18 FrontEnd buffer overrun                                    */
/* q19_overrun: q19_overrun - Queue 19 FrontEnd buffer overrun                                    */
/* q20_overrun: q20_overrun - Queue 20 FrontEnd buffer overrun                                    */
/* q21_overrun: q21_overrun - Queue 21 FrontEnd buffer overrun                                    */
/* q22_overrun: q22_overrun - Queue 22 FrontEnd buffer overrun                                    */
/* q23_overrun: q23_overrun - Queue 23 FrontEnd buffer overrun                                    */
/* q24_overrun: q24_overrun - Queue 24 FrontEnd buffer overrun                                    */
/* q25_overrun: q25_overrun - Queue 25 FrontEnd buffer overrun                                    */
/* q26_overrun: q26_overrun - Queue 26 FrontEnd buffer overrun                                    */
/* q27_overrun: q27_overrun - Queue 27 FrontEnd buffer overrun                                    */
/* q28_overrun: q28_overrun - Queue 28 FrontEnd buffer overrun                                    */
/* q29_overrun: q29_overrun - Queue 29 FrontEnd buffer overrun                                    */
/* q30_overrun: q30_overrun - Queue 30 FrontEnd buffer overrun                                    */
/* q31_overrun: q31_overrun - Queue 31 FrontEnd buffer overrun                                    */
/**************************************************************************************************/
typedef struct
{
    bdmf_boolean q0_overrun;
    bdmf_boolean q1_overrun;
    bdmf_boolean q2_overrun;
    bdmf_boolean q3_overrun;
    bdmf_boolean q4_overrun;
    bdmf_boolean q5_overrun;
    bdmf_boolean q6_overrun;
    bdmf_boolean q7_overrun;
    bdmf_boolean q8_overrun;
    bdmf_boolean q9_overrun;
    bdmf_boolean q10_overrun;
    bdmf_boolean q11_overrun;
    bdmf_boolean q12_overrun;
    bdmf_boolean q13_overrun;
    bdmf_boolean q14_overrun;
    bdmf_boolean q15_overrun;
    bdmf_boolean q16_overrun;
    bdmf_boolean q17_overrun;
    bdmf_boolean q18_overrun;
    bdmf_boolean q19_overrun;
    bdmf_boolean q20_overrun;
    bdmf_boolean q21_overrun;
    bdmf_boolean q22_overrun;
    bdmf_boolean q23_overrun;
    bdmf_boolean q24_overrun;
    bdmf_boolean q25_overrun;
    bdmf_boolean q26_overrun;
    bdmf_boolean q27_overrun;
    bdmf_boolean q28_overrun;
    bdmf_boolean q29_overrun;
    bdmf_boolean q30_overrun;
    bdmf_boolean q31_overrun;
} hsp_tx_status_dat_q_31_0_overrun;


/**************************************************************************************************/
/* q32_overrun: q32_overrun - Queue 32 FrontEnd buffer overrun                                    */
/* q33_overrun: q33_overrun - Queue 33 FrontEnd buffer overrun                                    */
/* q34_overrun: q34_overrun - Queue 34 FrontEnd buffer overrun                                    */
/* q35_overrun: q35_overrun - Queue 35 FrontEnd buffer overrun                                    */
/* q36_overrun: q36_overrun - Queue 36 FrontEnd buffer overrun                                    */
/* q37_overrun: q37_overrun - Queue 37 FrontEnd buffer overrun                                    */
/* q38_overrun: q38_overrun - Queue 38 FrontEnd buffer overrun                                    */
/* q39_overrun: q39_overrun - Queue 39 FrontEnd buffer overrun                                    */
/**************************************************************************************************/
typedef struct
{
    bdmf_boolean q32_overrun;
    bdmf_boolean q33_overrun;
    bdmf_boolean q34_overrun;
    bdmf_boolean q35_overrun;
    bdmf_boolean q36_overrun;
    bdmf_boolean q37_overrun;
    bdmf_boolean q38_overrun;
    bdmf_boolean q39_overrun;
} hsp_tx_status_dat_q_39_32_overrun;


/**************************************************************************************************/
/* q0_overrun: q0_overrun - Queue 0 FrontEnd buffer overrun                                       */
/* q1_overrun: q1_overrun - Queue 1 FrontEnd buffer overrun                                       */
/* q2_overrun: q2_overrun - Queue 2 FrontEnd buffer overrun                                       */
/* q3_overrun: q3_overrun - Queue 3 FrontEnd buffer overrun                                       */
/* q4_overrun: q4_overrun - Queue 4 FrontEnd buffer overrun                                       */
/* q5_overrun: q5_overrun - Queue 5 FrontEnd buffer overrun                                       */
/* q6_overrun: q6_overrun - Queue 6 FrontEnd buffer overrun                                       */
/* q7_overrun: q7_overrun - Queue 7 FrontEnd buffer overrun                                       */
/* q8_overrun: q8_overrun - Queue 8 FrontEnd buffer overrun                                       */
/* q9_overrun: q9_overrun - Queue 9 FrontEnd buffer overrun                                       */
/* q10_overrun: q10_overrun - Queue 10 FrontEnd buffer overrun                                    */
/* q11_overrun: q11_overrun - Queue 11 FrontEnd buffer overrun                                    */
/* q12_overrun: q12_overrun - Queue 12 FrontEnd buffer overrun                                    */
/* q13_overrun: q13_overrun - Queue 13 FrontEnd buffer overrun                                    */
/* q14_overrun: q14_overrun - Queue 14 FrontEnd buffer overrun                                    */
/* q15_overrun: q15_overrun - Queue 15 FrontEnd buffer overrun                                    */
/* q16_overrun: q16_overrun - Queue 16 FrontEnd buffer overrun                                    */
/* q17_overrun: q17_overrun - Queue 17 FrontEnd buffer overrun                                    */
/* q18_overrun: q18_overrun - Queue 18 FrontEnd buffer overrun                                    */
/* q19_overrun: q19_overrun - Queue 19 FrontEnd buffer overrun                                    */
/* q20_overrun: q20_overrun - Queue 20 FrontEnd buffer overrun                                    */
/* q21_overrun: q21_overrun - Queue 21 FrontEnd buffer overrun                                    */
/* q22_overrun: q22_overrun - Queue 22 FrontEnd buffer overrun                                    */
/* q23_overrun: q23_overrun - Queue 23 FrontEnd buffer overrun                                    */
/* q24_overrun: q24_overrun - Queue 24 FrontEnd buffer overrun                                    */
/* q25_overrun: q25_overrun - Queue 25 FrontEnd buffer overrun                                    */
/* q26_overrun: q26_overrun - Queue 26 FrontEnd buffer overrun                                    */
/* q27_overrun: q27_overrun - Queue 27 FrontEnd buffer overrun                                    */
/* q28_overrun: q28_overrun - Queue 28 FrontEnd buffer overrun                                    */
/* q29_overrun: q29_overrun - Queue 29 FrontEnd buffer overrun                                    */
/* q30_overrun: q30_overrun - Queue 30 FrontEnd buffer overrun                                    */
/* q31_overrun: q31_overrun - Queue 31 FrontEnd buffer overrun                                    */
/**************************************************************************************************/
typedef struct
{
    bdmf_boolean q0_overrun;
    bdmf_boolean q1_overrun;
    bdmf_boolean q2_overrun;
    bdmf_boolean q3_overrun;
    bdmf_boolean q4_overrun;
    bdmf_boolean q5_overrun;
    bdmf_boolean q6_overrun;
    bdmf_boolean q7_overrun;
    bdmf_boolean q8_overrun;
    bdmf_boolean q9_overrun;
    bdmf_boolean q10_overrun;
    bdmf_boolean q11_overrun;
    bdmf_boolean q12_overrun;
    bdmf_boolean q13_overrun;
    bdmf_boolean q14_overrun;
    bdmf_boolean q15_overrun;
    bdmf_boolean q16_overrun;
    bdmf_boolean q17_overrun;
    bdmf_boolean q18_overrun;
    bdmf_boolean q19_overrun;
    bdmf_boolean q20_overrun;
    bdmf_boolean q21_overrun;
    bdmf_boolean q22_overrun;
    bdmf_boolean q23_overrun;
    bdmf_boolean q24_overrun;
    bdmf_boolean q25_overrun;
    bdmf_boolean q26_overrun;
    bdmf_boolean q27_overrun;
    bdmf_boolean q28_overrun;
    bdmf_boolean q29_overrun;
    bdmf_boolean q30_overrun;
    bdmf_boolean q31_overrun;
} hsp_tx_status_pd_q_31_0_overrun;


/**************************************************************************************************/
/* q32_overrun: q32_overrun - Queue 32 FrontEnd buffer overrun                                    */
/* q33_overrun: q33_overrun - Queue 33 FrontEnd buffer overrun                                    */
/* q34_overrun: q34_overrun - Queue 34 FrontEnd buffer overrun                                    */
/* q35_overrun: q35_overrun - Queue 35 FrontEnd buffer overrun                                    */
/* q36_overrun: q36_overrun - Queue 36 FrontEnd buffer overrun                                    */
/* q37_overrun: q37_overrun - Queue 37 FrontEnd buffer overrun                                    */
/* q38_overrun: q38_overrun - Queue 38 FrontEnd buffer overrun                                    */
/* q39_overrun: q39_overrun - Queue 39 FrontEnd buffer overrun                                    */
/**************************************************************************************************/
typedef struct
{
    bdmf_boolean q32_overrun;
    bdmf_boolean q33_overrun;
    bdmf_boolean q34_overrun;
    bdmf_boolean q35_overrun;
    bdmf_boolean q36_overrun;
    bdmf_boolean q37_overrun;
    bdmf_boolean q38_overrun;
    bdmf_boolean q39_overrun;
} hsp_tx_status_pd_q_39_32_overrun;

bdmf_error_t ag_drv_hsp_tx_status_tcont_flsh_done_get(bdmf_boolean *value);
bdmf_error_t ag_drv_hsp_tx_status_tx_q_avail_get(uint32_t tx_q_avail_table, uint16_t *value);
bdmf_error_t ag_drv_hsp_tx_status_tx_pd_avail_get(uint32_t tx_pd_avail_table, uint16_t *tqpdcntc);
bdmf_error_t ag_drv_hsp_tx_status_dbr_cnt_get(uint32_t dbr_cnt_table, uint32_t *value);
bdmf_error_t ag_drv_hsp_tx_status_dbr_cnt_39_32_get(uint8_t *value, bdmf_boolean *sign);
bdmf_error_t ag_drv_hsp_tx_status_dat_q_31_0_overrun_get(hsp_tx_status_dat_q_31_0_overrun *dat_q_31_0_overrun);
bdmf_error_t ag_drv_hsp_tx_status_dat_q_39_32_overrun_get(hsp_tx_status_dat_q_39_32_overrun *dat_q_39_32_overrun);
bdmf_error_t ag_drv_hsp_tx_status_pd_q_31_0_overrun_get(hsp_tx_status_pd_q_31_0_overrun *pd_q_31_0_overrun);
bdmf_error_t ag_drv_hsp_tx_status_pd_q_39_32_overrun_get(hsp_tx_status_pd_q_39_32_overrun *pd_q_39_32_overrun);


#endif

