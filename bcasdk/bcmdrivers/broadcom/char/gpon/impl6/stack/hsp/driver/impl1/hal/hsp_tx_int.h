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


#ifndef _HSP_TX_INT_AG_H_
#define _HSP_TX_INT_AG_H_

#include "access_macros.h"
#include "bdmf_interface.h"
#ifdef USE_BDMF_SHELL
#include "bdmf_shell.h"
#endif
#include "rdp_common.h"


/**************************************************************************************************/
/* tx_tcont_0_dbr: transmit_TCONT_0_DBR - DBR for T-CONT 0 transmission  indication               */
/* tx_tcont_1_dbr: transmit_TCONT_1_DBR - DBR for T-CONT 1 transmission  indication               */
/* tx_tcont_2_dbr: transmit_TCONT_2_DBR - DBR for T-CONT 2 transmission  indication               */
/* tx_tcont_3_dbr: transmit_TCONT_3_DBR - DBR for T-CONT 3 transmission  indication               */
/* tx_tcont_4_dbr: transmit_TCONT_4_DBR - DBR for T-CONT 4 transmission  indication               */
/* tx_tcont_5_dbr: transmit_TCONT_5_DBR - DBR for T-CONT 5 transmission  indication               */
/* tx_tcont_6_dbr: transmit_TCONT_6_DBR - DBR for T-CONT 6 transmission  indication               */
/* tx_tcont_7_dbr: transmit_TCONT_7_DBR - DBR for T-CONT 7 transmission  indication               */
/* tx_tcont_8_dbr: transmit_TCONT_8_DBR - DBR for T-CONT 8 transmission  indication               */
/* tx_tcont_9_dbr: transmit_TCONT_9_DBR - DBR for T-CONT 9 transmission  indication               */
/* tx_tcont_10_dbr: transmit_TCONT_10_DBR - DBR for T-CONT 10 transmission  indication            */
/* tx_tcont_11_dbr: transmit_TCONT_11_DBR - DBR for T-CONT 11 transmission  indication            */
/* tx_tcont_12_dbr: transmit_TCONT_12_DBR - DBR for T-CONT 12 transmission  indication            */
/* tx_tcont_13_dbr: transmit_TCONT_13_DBR - DBR for T-CONT 13 transmission  indication            */
/* tx_tcont_14_dbr: transmit_TCONT_14_DBR - DBR for T-CONT 14 transmission  indication            */
/* tx_tcont_15_dbr: transmit_TCONT_15_DBR - DBR for T-CONT 15 transmission  indication            */
/* tx_tcont_16_dbr: transmit_TCONT_16_DBR - DBR for T-CONT 16 transmission  indication            */
/* tx_tcont_17_dbr: transmit_TCONT_17_DBR - DBR for T-CONT 17 transmission  indication            */
/* tx_tcont_18_dbr: transmit_TCONT_18_DBR - DBR for T-CONT 18 transmission  indication            */
/* tx_tcont_19_dbr: transmit_TCONT_19_DBR - DBR for T-CONT 19 transmission  indication            */
/* tx_tcont_20_dbr: transmit_TCONT_20_DBR - DBR for T-CONT 20 transmission  indication            */
/* tx_tcont_21_dbr: transmit_TCONT_21_DBR - DBR for T-CONT 21 transmission  indication            */
/* tx_tcont_22_dbr: transmit_TCONT_22_DBR - DBR for T-CONT 22 transmission  indication            */
/* tx_tcont_23_dbr: transmit_TCONT_23_DBR - DBR for T-CONT 23 transmission  indication            */
/* tx_tcont_24_dbr: transmit_TCONT_24_DBR - DBR for T-CONT 24 transmission  indication            */
/* tx_tcont_25_dbr: transmit_TCONT_25_DBR - DBR for T-CONT 25 transmission  indication            */
/* tx_tcont_26_dbr: transmit_TCONT_26_DBR - DBR for T-CONT 26 transmission  indication            */
/* tx_tcont_27_dbr: transmit_TCONT_27_DBR - DBR for T-CONT 27 transmission  indication            */
/* tx_tcont_28_dbr: transmit_TCONT_28_DBR - DBR for T-CONT 28 transmission  indication            */
/* tx_tcont_29_dbr: transmit_TCONT_29_DBR - DBR for T-CONT 29 transmission  indication            */
/* tx_tcont_30_dbr: transmit_TCONT_30_DBR - DBR for T-CONT 30 transmission  indication            */
/* tx_tcont_31_dbr: transmit_TCONT_31_DBR - DBR for T-CONT 31 transmission  indication            */
/**************************************************************************************************/
typedef struct
{
    bdmf_boolean tx_tcont_0_dbr;
    bdmf_boolean tx_tcont_1_dbr;
    bdmf_boolean tx_tcont_2_dbr;
    bdmf_boolean tx_tcont_3_dbr;
    bdmf_boolean tx_tcont_4_dbr;
    bdmf_boolean tx_tcont_5_dbr;
    bdmf_boolean tx_tcont_6_dbr;
    bdmf_boolean tx_tcont_7_dbr;
    bdmf_boolean tx_tcont_8_dbr;
    bdmf_boolean tx_tcont_9_dbr;
    bdmf_boolean tx_tcont_10_dbr;
    bdmf_boolean tx_tcont_11_dbr;
    bdmf_boolean tx_tcont_12_dbr;
    bdmf_boolean tx_tcont_13_dbr;
    bdmf_boolean tx_tcont_14_dbr;
    bdmf_boolean tx_tcont_15_dbr;
    bdmf_boolean tx_tcont_16_dbr;
    bdmf_boolean tx_tcont_17_dbr;
    bdmf_boolean tx_tcont_18_dbr;
    bdmf_boolean tx_tcont_19_dbr;
    bdmf_boolean tx_tcont_20_dbr;
    bdmf_boolean tx_tcont_21_dbr;
    bdmf_boolean tx_tcont_22_dbr;
    bdmf_boolean tx_tcont_23_dbr;
    bdmf_boolean tx_tcont_24_dbr;
    bdmf_boolean tx_tcont_25_dbr;
    bdmf_boolean tx_tcont_26_dbr;
    bdmf_boolean tx_tcont_27_dbr;
    bdmf_boolean tx_tcont_28_dbr;
    bdmf_boolean tx_tcont_29_dbr;
    bdmf_boolean tx_tcont_30_dbr;
    bdmf_boolean tx_tcont_31_dbr;
} hsp_tx_int_isr0;


/**************************************************************************************************/
/* tx_tcont_0_dbr: transmit_TCONT_0_DBR - DBR for T-CONT 0 transmission  indication               */
/* tx_tcont_1_dbr: transmit_TCONT_1_DBR - DBR for T-CONT 1 transmission  indication               */
/* tx_tcont_2_dbr: transmit_TCONT_2_DBR - DBR for T-CONT 2 transmission  indication               */
/* tx_tcont_3_dbr: transmit_TCONT_3_DBR - DBR for T-CONT 3 transmission  indication               */
/* tx_tcont_4_dbr: transmit_TCONT_4_DBR - DBR for T-CONT 4 transmission  indication               */
/* tx_tcont_5_dbr: transmit_TCONT_5_DBR - DBR for T-CONT 5 transmission  indication               */
/* tx_tcont_6_dbr: transmit_TCONT_6_DBR - DBR for T-CONT 6 transmission  indication               */
/* tx_tcont_7_dbr: transmit_TCONT_7_DBR - DBR for T-CONT 7 transmission  indication               */
/* tx_tcont_8_dbr: transmit_TCONT_8_DBR - DBR for T-CONT 8 transmission  indication               */
/* tx_tcont_9_dbr: transmit_TCONT_9_DBR - DBR for T-CONT 9 transmission  indication               */
/* tx_tcont_10_dbr: transmit_TCONT_10_DBR - DBR for T-CONT 10 transmission  indication            */
/* tx_tcont_11_dbr: transmit_TCONT_11_DBR - DBR for T-CONT 11 transmission  indication            */
/* tx_tcont_12_dbr: transmit_TCONT_12_DBR - DBR for T-CONT 12 transmission  indication            */
/* tx_tcont_13_dbr: transmit_TCONT_13_DBR - DBR for T-CONT 13 transmission  indication            */
/* tx_tcont_14_dbr: transmit_TCONT_14_DBR - DBR for T-CONT 14 transmission  indication            */
/* tx_tcont_15_dbr: transmit_TCONT_15_DBR - DBR for T-CONT 15 transmission  indication            */
/* tx_tcont_16_dbr: transmit_TCONT_16_DBR - DBR for T-CONT 16 transmission  indication            */
/* tx_tcont_17_dbr: transmit_TCONT_17_DBR - DBR for T-CONT 17 transmission  indication            */
/* tx_tcont_18_dbr: transmit_TCONT_18_DBR - DBR for T-CONT 18 transmission  indication            */
/* tx_tcont_19_dbr: transmit_TCONT_19_DBR - DBR for T-CONT 19 transmission  indication            */
/* tx_tcont_20_dbr: transmit_TCONT_20_DBR - DBR for T-CONT 20 transmission  indication            */
/* tx_tcont_21_dbr: transmit_TCONT_21_DBR - DBR for T-CONT 21 transmission  indication            */
/* tx_tcont_22_dbr: transmit_TCONT_22_DBR - DBR for T-CONT 22 transmission  indication            */
/* tx_tcont_23_dbr: transmit_TCONT_23_DBR - DBR for T-CONT 23 transmission  indication            */
/* tx_tcont_24_dbr: transmit_TCONT_24_DBR - DBR for T-CONT 24 transmission  indication            */
/* tx_tcont_25_dbr: transmit_TCONT_25_DBR - DBR for T-CONT 25 transmission  indication            */
/* tx_tcont_26_dbr: transmit_TCONT_26_DBR - DBR for T-CONT 26 transmission  indication            */
/* tx_tcont_27_dbr: transmit_TCONT_27_DBR - DBR for T-CONT 27 transmission  indication            */
/* tx_tcont_28_dbr: transmit_TCONT_28_DBR - DBR for T-CONT 28 transmission  indication            */
/* tx_tcont_29_dbr: transmit_TCONT_29_DBR - DBR for T-CONT 29 transmission  indication            */
/* tx_tcont_30_dbr: transmit_TCONT_30_DBR - DBR for T-CONT 30 transmission  indication            */
/* tx_tcont_31_dbr: transmit_TCONT_31_DBR - DBR for T-CONT 31 transmission  indication            */
/**************************************************************************************************/
typedef struct
{
    bdmf_boolean tx_tcont_0_dbr;
    bdmf_boolean tx_tcont_1_dbr;
    bdmf_boolean tx_tcont_2_dbr;
    bdmf_boolean tx_tcont_3_dbr;
    bdmf_boolean tx_tcont_4_dbr;
    bdmf_boolean tx_tcont_5_dbr;
    bdmf_boolean tx_tcont_6_dbr;
    bdmf_boolean tx_tcont_7_dbr;
    bdmf_boolean tx_tcont_8_dbr;
    bdmf_boolean tx_tcont_9_dbr;
    bdmf_boolean tx_tcont_10_dbr;
    bdmf_boolean tx_tcont_11_dbr;
    bdmf_boolean tx_tcont_12_dbr;
    bdmf_boolean tx_tcont_13_dbr;
    bdmf_boolean tx_tcont_14_dbr;
    bdmf_boolean tx_tcont_15_dbr;
    bdmf_boolean tx_tcont_16_dbr;
    bdmf_boolean tx_tcont_17_dbr;
    bdmf_boolean tx_tcont_18_dbr;
    bdmf_boolean tx_tcont_19_dbr;
    bdmf_boolean tx_tcont_20_dbr;
    bdmf_boolean tx_tcont_21_dbr;
    bdmf_boolean tx_tcont_22_dbr;
    bdmf_boolean tx_tcont_23_dbr;
    bdmf_boolean tx_tcont_24_dbr;
    bdmf_boolean tx_tcont_25_dbr;
    bdmf_boolean tx_tcont_26_dbr;
    bdmf_boolean tx_tcont_27_dbr;
    bdmf_boolean tx_tcont_28_dbr;
    bdmf_boolean tx_tcont_29_dbr;
    bdmf_boolean tx_tcont_30_dbr;
    bdmf_boolean tx_tcont_31_dbr;
} hsp_tx_int_ism0;


/**************************************************************************************************/
/* tx_tcont_0_dbr: transmit_TCONT_0_DBR - DBR for T-CONT 0 transmission  indication               */
/* tx_tcont_1_dbr: transmit_TCONT_1_DBR - DBR for T-CONT 1 transmission  indication               */
/* tx_tcont_2_dbr: transmit_TCONT_2_DBR - DBR for T-CONT 2 transmission  indication               */
/* tx_tcont_3_dbr: transmit_TCONT_3_DBR - DBR for T-CONT 3 transmission  indication               */
/* tx_tcont_4_dbr: transmit_TCONT_4_DBR - DBR for T-CONT 4 transmission  indication               */
/* tx_tcont_5_dbr: transmit_TCONT_5_DBR - DBR for T-CONT 5 transmission  indication               */
/* tx_tcont_6_dbr: transmit_TCONT_6_DBR - DBR for T-CONT 6 transmission  indication               */
/* tx_tcont_7_dbr: transmit_TCONT_7_DBR - DBR for T-CONT 7 transmission  indication               */
/* tx_tcont_8_dbr: transmit_TCONT_8_DBR - DBR for T-CONT 8 transmission  indication               */
/* tx_tcont_9_dbr: transmit_TCONT_9_DBR - DBR for T-CONT 9 transmission  indication               */
/* tx_tcont_10_dbr: transmit_TCONT_10_DBR - DBR for T-CONT 10 transmission  indication            */
/* tx_tcont_11_dbr: transmit_TCONT_11_DBR - DBR for T-CONT 11 transmission  indication            */
/* tx_tcont_12_dbr: transmit_TCONT_12_DBR - DBR for T-CONT 12 transmission  indication            */
/* tx_tcont_13_dbr: transmit_TCONT_13_DBR - DBR for T-CONT 13 transmission  indication            */
/* tx_tcont_14_dbr: transmit_TCONT_14_DBR - DBR for T-CONT 14 transmission  indication            */
/* tx_tcont_15_dbr: transmit_TCONT_15_DBR - DBR for T-CONT 15 transmission  indication            */
/* tx_tcont_16_dbr: transmit_TCONT_16_DBR - DBR for T-CONT 16 transmission  indication            */
/* tx_tcont_17_dbr: transmit_TCONT_17_DBR - DBR for T-CONT 17 transmission  indication            */
/* tx_tcont_18_dbr: transmit_TCONT_18_DBR - DBR for T-CONT 18 transmission  indication            */
/* tx_tcont_19_dbr: transmit_TCONT_19_DBR - DBR for T-CONT 19 transmission  indication            */
/* tx_tcont_20_dbr: transmit_TCONT_20_DBR - DBR for T-CONT 20 transmission  indication            */
/* tx_tcont_21_dbr: transmit_TCONT_21_DBR - DBR for T-CONT 21 transmission  indication            */
/* tx_tcont_22_dbr: transmit_TCONT_22_DBR - DBR for T-CONT 22 transmission  indication            */
/* tx_tcont_23_dbr: transmit_TCONT_23_DBR - DBR for T-CONT 23 transmission  indication            */
/* tx_tcont_24_dbr: transmit_TCONT_24_DBR - DBR for T-CONT 24 transmission  indication            */
/* tx_tcont_25_dbr: transmit_TCONT_25_DBR - DBR for T-CONT 25 transmission  indication            */
/* tx_tcont_26_dbr: transmit_TCONT_26_DBR - DBR for T-CONT 26 transmission  indication            */
/* tx_tcont_27_dbr: transmit_TCONT_27_DBR - DBR for T-CONT 27 transmission  indication            */
/* tx_tcont_28_dbr: transmit_TCONT_28_DBR - DBR for T-CONT 28 transmission  indication            */
/* tx_tcont_29_dbr: transmit_TCONT_29_DBR - DBR for T-CONT 29 transmission  indication            */
/* tx_tcont_30_dbr: transmit_TCONT_30_DBR - DBR for T-CONT 30 transmission  indication            */
/* tx_tcont_31_dbr: transmit_TCONT_31_DBR - DBR for T-CONT 31 transmission  indication            */
/**************************************************************************************************/
typedef struct
{
    bdmf_boolean tx_tcont_0_dbr;
    bdmf_boolean tx_tcont_1_dbr;
    bdmf_boolean tx_tcont_2_dbr;
    bdmf_boolean tx_tcont_3_dbr;
    bdmf_boolean tx_tcont_4_dbr;
    bdmf_boolean tx_tcont_5_dbr;
    bdmf_boolean tx_tcont_6_dbr;
    bdmf_boolean tx_tcont_7_dbr;
    bdmf_boolean tx_tcont_8_dbr;
    bdmf_boolean tx_tcont_9_dbr;
    bdmf_boolean tx_tcont_10_dbr;
    bdmf_boolean tx_tcont_11_dbr;
    bdmf_boolean tx_tcont_12_dbr;
    bdmf_boolean tx_tcont_13_dbr;
    bdmf_boolean tx_tcont_14_dbr;
    bdmf_boolean tx_tcont_15_dbr;
    bdmf_boolean tx_tcont_16_dbr;
    bdmf_boolean tx_tcont_17_dbr;
    bdmf_boolean tx_tcont_18_dbr;
    bdmf_boolean tx_tcont_19_dbr;
    bdmf_boolean tx_tcont_20_dbr;
    bdmf_boolean tx_tcont_21_dbr;
    bdmf_boolean tx_tcont_22_dbr;
    bdmf_boolean tx_tcont_23_dbr;
    bdmf_boolean tx_tcont_24_dbr;
    bdmf_boolean tx_tcont_25_dbr;
    bdmf_boolean tx_tcont_26_dbr;
    bdmf_boolean tx_tcont_27_dbr;
    bdmf_boolean tx_tcont_28_dbr;
    bdmf_boolean tx_tcont_29_dbr;
    bdmf_boolean tx_tcont_30_dbr;
    bdmf_boolean tx_tcont_31_dbr;
} hsp_tx_int_ier0;


/**************************************************************************************************/
/* tx_tcont_0_dbr: transmit_TCONT_0_DBR - DBR for T-CONT 0 transmission  indication               */
/* tx_tcont_1_dbr: transmit_TCONT_1_DBR - DBR for T-CONT 1 transmission  indication               */
/* tx_tcont_2_dbr: transmit_TCONT_2_DBR - DBR for T-CONT 2 transmission  indication               */
/* tx_tcont_3_dbr: transmit_TCONT_3_DBR - DBR for T-CONT 3 transmission  indication               */
/* tx_tcont_4_dbr: transmit_TCONT_4_DBR - DBR for T-CONT 4 transmission  indication               */
/* tx_tcont_5_dbr: transmit_TCONT_5_DBR - DBR for T-CONT 5 transmission  indication               */
/* tx_tcont_6_dbr: transmit_TCONT_6_DBR - DBR for T-CONT 6 transmission  indication               */
/* tx_tcont_7_dbr: transmit_TCONT_7_DBR - DBR for T-CONT 7 transmission  indication               */
/* tx_tcont_8_dbr: transmit_TCONT_8_DBR - DBR for T-CONT 8 transmission  indication               */
/* tx_tcont_9_dbr: transmit_TCONT_9_DBR - DBR for T-CONT 9 transmission  indication               */
/* tx_tcont_10_dbr: transmit_TCONT_10_DBR - DBR for T-CONT 10 transmission  indication            */
/* tx_tcont_11_dbr: transmit_TCONT_11_DBR - DBR for T-CONT 11 transmission  indication            */
/* tx_tcont_12_dbr: transmit_TCONT_12_DBR - DBR for T-CONT 12 transmission  indication            */
/* tx_tcont_13_dbr: transmit_TCONT_13_DBR - DBR for T-CONT 13 transmission  indication            */
/* tx_tcont_14_dbr: transmit_TCONT_14_DBR - DBR for T-CONT 14 transmission  indication            */
/* tx_tcont_15_dbr: transmit_TCONT_15_DBR - DBR for T-CONT 15 transmission  indication            */
/* tx_tcont_16_dbr: transmit_TCONT_16_DBR - DBR for T-CONT 16 transmission  indication            */
/* tx_tcont_17_dbr: transmit_TCONT_17_DBR - DBR for T-CONT 17 transmission  indication            */
/* tx_tcont_18_dbr: transmit_TCONT_18_DBR - DBR for T-CONT 18 transmission  indication            */
/* tx_tcont_19_dbr: transmit_TCONT_19_DBR - DBR for T-CONT 19 transmission  indication            */
/* tx_tcont_20_dbr: transmit_TCONT_20_DBR - DBR for T-CONT 20 transmission  indication            */
/* tx_tcont_21_dbr: transmit_TCONT_21_DBR - DBR for T-CONT 21 transmission  indication            */
/* tx_tcont_22_dbr: transmit_TCONT_22_DBR - DBR for T-CONT 22 transmission  indication            */
/* tx_tcont_23_dbr: transmit_TCONT_23_DBR - DBR for T-CONT 23 transmission  indication            */
/* tx_tcont_24_dbr: transmit_TCONT_24_DBR - DBR for T-CONT 24 transmission  indication            */
/* tx_tcont_25_dbr: transmit_TCONT_25_DBR - DBR for T-CONT 25 transmission  indication            */
/* tx_tcont_26_dbr: transmit_TCONT_26_DBR - DBR for T-CONT 26 transmission  indication            */
/* tx_tcont_27_dbr: transmit_TCONT_27_DBR - DBR for T-CONT 27 transmission  indication            */
/* tx_tcont_28_dbr: transmit_TCONT_28_DBR - DBR for T-CONT 28 transmission  indication            */
/* tx_tcont_29_dbr: transmit_TCONT_29_DBR - DBR for T-CONT 29 transmission  indication            */
/* tx_tcont_30_dbr: transmit_TCONT_30_DBR - DBR for T-CONT 30 transmission  indication            */
/* tx_tcont_31_dbr: transmit_TCONT_31_DBR - DBR for T-CONT 31 transmission  indication            */
/**************************************************************************************************/
typedef struct
{
    bdmf_boolean tx_tcont_0_dbr;
    bdmf_boolean tx_tcont_1_dbr;
    bdmf_boolean tx_tcont_2_dbr;
    bdmf_boolean tx_tcont_3_dbr;
    bdmf_boolean tx_tcont_4_dbr;
    bdmf_boolean tx_tcont_5_dbr;
    bdmf_boolean tx_tcont_6_dbr;
    bdmf_boolean tx_tcont_7_dbr;
    bdmf_boolean tx_tcont_8_dbr;
    bdmf_boolean tx_tcont_9_dbr;
    bdmf_boolean tx_tcont_10_dbr;
    bdmf_boolean tx_tcont_11_dbr;
    bdmf_boolean tx_tcont_12_dbr;
    bdmf_boolean tx_tcont_13_dbr;
    bdmf_boolean tx_tcont_14_dbr;
    bdmf_boolean tx_tcont_15_dbr;
    bdmf_boolean tx_tcont_16_dbr;
    bdmf_boolean tx_tcont_17_dbr;
    bdmf_boolean tx_tcont_18_dbr;
    bdmf_boolean tx_tcont_19_dbr;
    bdmf_boolean tx_tcont_20_dbr;
    bdmf_boolean tx_tcont_21_dbr;
    bdmf_boolean tx_tcont_22_dbr;
    bdmf_boolean tx_tcont_23_dbr;
    bdmf_boolean tx_tcont_24_dbr;
    bdmf_boolean tx_tcont_25_dbr;
    bdmf_boolean tx_tcont_26_dbr;
    bdmf_boolean tx_tcont_27_dbr;
    bdmf_boolean tx_tcont_28_dbr;
    bdmf_boolean tx_tcont_29_dbr;
    bdmf_boolean tx_tcont_30_dbr;
    bdmf_boolean tx_tcont_31_dbr;
} hsp_tx_int_itr0;


/**************************************************************************************************/
/* tx_plm_0: PLOAM_buffer_0_transmitted - PLOAM was transmitted from buffer 0                     */
/* tx_plm_1: PLOAM_buffer_1_transmitted - PLOAM was transmitted from buffer 1                     */
/* tx_plm_2: PLOAM_buffer_2_transmitted - PLOAM was transmitted from buffer 2                     */
/* crypto_oflw: crypto_oflw - Overflow accrued in the cyrpto module of the SM4, CAM and AES       */
/* mic_crypto_oflw: crypto_oflw_4mic - Overflow accrued in the cyrpto module of the MIC           */
/* fe_data_overun: fe_data_overrun - An overrun occurred in the data forntend buffer (fatal error */
/*                  a tx disable is required)                                                     */
/* pd_underun: pd_underrun - A Packet Descriptor underrun occurred  (fatal error a tx disable is  */
/*             required)                                                                          */
/* pd_overun: pd_overrun - An overrun occurred in packet descriptor front end buffer (fatal error */
/*             a tx disable is required)                                                          */
/* af_err: Access_FIFO_error - Access FIFO error. No consequent action is needed                  */
/* rog_dif: rogue_ONU_diff - Rogue ONU detected - Difference between generated TXEN and examined  */
/*          TXEN for longer than expected.                                                        */
/* rog_len: rogue_ONU_length - Rogue ONU detected - transmission longer than predefined time wind */
/*          ow                                                                                    */
/* tx_tcont_32_dbr: transmit_TCONT_32_DBR - DBR for T-CONT 32 transmission  indication            */
/* tx_tcont_33_dbr: transmit_TCONT_33_DBR - DBR for T-CONT 33 transmission  indication            */
/* tx_tcont_34_dbr: transmit_TCONT_34_DBR - DBR for T-CONT 34 transmission  indication            */
/* tx_tcont_35_dbr: transmit_TCONT_35_DBR - DBR for T-CONT 35 transmission  indication            */
/* tx_tcont_36_dbr: transmit_TCONT_36_DBR - DBR for T-CONT 36 transmission  indication            */
/* tx_tcont_37_dbr: transmit_TCONT_37_DBR - DBR for T-CONT 37 transmission  indication            */
/* tx_tcont_38_dbr: transmit_TCONT_38_DBR - DBR for T-CONT 38 transmission  indication            */
/* tx_tcont_39_dbr: transmit_TCONT_39_DBR - DBR for T-CONT 39 transmission  indication            */
/**************************************************************************************************/
typedef struct
{
    bdmf_boolean tx_plm_0;
    bdmf_boolean tx_plm_1;
    bdmf_boolean tx_plm_2;
    bdmf_boolean crypto_oflw;
    bdmf_boolean mic_crypto_oflw;
    bdmf_boolean fe_data_overun;
    bdmf_boolean pd_underun;
    bdmf_boolean pd_overun;
    bdmf_boolean af_err;
    bdmf_boolean rog_dif;
    bdmf_boolean rog_len;
    bdmf_boolean tx_tcont_32_dbr;
    bdmf_boolean tx_tcont_33_dbr;
    bdmf_boolean tx_tcont_34_dbr;
    bdmf_boolean tx_tcont_35_dbr;
    bdmf_boolean tx_tcont_36_dbr;
    bdmf_boolean tx_tcont_37_dbr;
    bdmf_boolean tx_tcont_38_dbr;
    bdmf_boolean tx_tcont_39_dbr;
} hsp_tx_int_isr1;


/**************************************************************************************************/
/* tx_plm_0: PLOAM_buffer_0_transmitted - PLOAM was transmitted from buffer 0                     */
/* tx_plm_1: PLOAM_buffer_1_transmitted - PLOAM was transmitted from buffer 1                     */
/* tx_plm_2: PLOAM_buffer_2_transmitted - PLOAM was transmitted from buffer 2                     */
/* fe_data_overun: fe_data_overrun - An overrun occurred in the data forntend buffer (fatal error */
/*                  a tx disable is required)                                                     */
/* pd_underun: pd_underrun - A Packet Descriptor underrun occurred(fatal error a tx disable is re */
/*             quired)                                                                            */
/* pd_overun: pd_overrun - A Packet Descriptor overrun occurred. (fatal error a tx disable is req */
/*            uired)                                                                              */
/* af_err: Access_FIFO_error - Access FIFO error. No consequent action is needed                  */
/* rog_dif: rogue_ONU_diff - Rogue ONU detected - Difference between generated TXEN and examined  */
/*          TXEN for longer than expected.                                                        */
/* rog_len: rogue_ONU_length - Rogue ONU detected - transmission longer than predefined time wind */
/*          ow                                                                                    */
/* tx_tcont_32_dbr: transmit_TCONT_32_DBR - DBR for T-CONT 32 transmission  indication            */
/* tx_tcont_33_dbr: transmit_TCONT_33_DBR - DBR for T-CONT 33 transmission  indication            */
/* tx_tcont_34_dbr: transmit_TCONT_34_DBR - DBR for T-CONT 34 transmission  indication            */
/* tx_tcont_35_dbr: transmit_TCONT_35_DBR - DBR for T-CONT 35 transmission  indication            */
/* tx_tcont_36_dbr: transmit_TCONT_36_DBR - DBR for T-CONT 36 transmission  indication            */
/* tx_tcont_37_dbr: transmit_TCONT_36_DBR - DBR for T-CONT 37 transmission  indication            */
/* tx_tcont_38_dbr: transmit_TCONT_38_DBR - DBR for T-CONT 38 transmission  indication            */
/* tx_tcont_39_dbr: transmit_TCONT_39_DBR - DBR for T-CONT 39 transmission  indication            */
/**************************************************************************************************/
typedef struct
{
    bdmf_boolean tx_plm_0;
    bdmf_boolean tx_plm_1;
    bdmf_boolean tx_plm_2;
    bdmf_boolean crypto_oflw;
    bdmf_boolean mic_crypto_oflw;
    bdmf_boolean fe_data_overun;
    bdmf_boolean pd_underun;
    bdmf_boolean pd_overun;
    bdmf_boolean af_err;
    bdmf_boolean rog_dif;
    bdmf_boolean rog_len;
    bdmf_boolean tx_tcont_32_dbr;
    bdmf_boolean tx_tcont_33_dbr;
    bdmf_boolean tx_tcont_34_dbr;
    bdmf_boolean tx_tcont_35_dbr;
    bdmf_boolean tx_tcont_36_dbr;
    bdmf_boolean tx_tcont_37_dbr;
    bdmf_boolean tx_tcont_38_dbr;
    bdmf_boolean tx_tcont_39_dbr;
} hsp_tx_int_ism1;


/**************************************************************************************************/
/* tx_plm_0: PLOAM_buffer_0_transmitted - PLOAM was transmitted from buffer 0                     */
/* tx_plm_1: PLOAM_buffer_1_transmitted - PLOAM was transmitted from buffer 1                     */
/* tx_plm_2: PLOAM_buffer_2_transmitted - PLOAM was transmitted from buffer 2                     */
/* fe_data_overun: fe_data_overrun - A Data frontend buffer overrun occurred. (fatal error a tx d */
/*                 isable is required)                                                            */
/* pd_underun: pd_underrun - A Packet Descriptor underrun occurred. (fatal error a tx disable is  */
/*             required)                                                                          */
/* pd_overun: pd_overrun - A Packet Descriptor overrun occurred. (fatal error a tx disable is req */
/*            uired)                                                                              */
/* af_err: Access_FIFO_error - Access FIFO error. No consequent action is needed                  */
/* rog_dif: rogue_ONU_diff - Rogue ONU detected - Difference between generated TXEN and examined  */
/*          TXEN for longer than expected.                                                        */
/* rog_len: rogue_ONU_length - Rogue ONU detected - transmission longer than predefined time wind */
/*          ow                                                                                    */
/* tx_tcont_32_dbr: transmit_TCONT_32_DBR - DBR for T-CONT 32 transmission  indication            */
/* tx_tcont_33_dbr: transmit_TCONT_33_DBR - DBR for T-CONT 33 transmission  indication            */
/* tx_tcont_34_dbr: transmit_TCONT_34_DBR - DBR for T-CONT 34 transmission  indication            */
/* tx_tcont_35_dbr: transmit_TCONT_35_DBR - DBR for T-CONT 35 transmission  indication            */
/* tx_tcont_36_dbr: transmit_TCONT_36_DBR - DBR for T-CONT 36 transmission  indication            */
/* tx_tcont_37_dbr: transmit_TCONT_37_DBR - DBR for T-CONT 37 transmission  indication            */
/* tx_tcont_38_dbr: transmit_TCONT_38_DBR - DBR for T-CONT 38 transmission  indication            */
/* tx_tcont_39_dbr: transmit_TCONT_39_DBR - DBR for T-CONT 39 transmission  indication            */
/**************************************************************************************************/
typedef struct
{
    bdmf_boolean tx_plm_0;
    bdmf_boolean tx_plm_1;
    bdmf_boolean tx_plm_2;
    bdmf_boolean crypto_oflw;
    bdmf_boolean mic_crypto_oflw;
    bdmf_boolean fe_data_overun;
    bdmf_boolean pd_underun;
    bdmf_boolean pd_overun;
    bdmf_boolean af_err;
    bdmf_boolean rog_dif;
    bdmf_boolean rog_len;
    bdmf_boolean tx_tcont_32_dbr;
    bdmf_boolean tx_tcont_33_dbr;
    bdmf_boolean tx_tcont_34_dbr;
    bdmf_boolean tx_tcont_35_dbr;
    bdmf_boolean tx_tcont_36_dbr;
    bdmf_boolean tx_tcont_37_dbr;
    bdmf_boolean tx_tcont_38_dbr;
    bdmf_boolean tx_tcont_39_dbr;
} hsp_tx_int_ier1;


/**************************************************************************************************/
/* tx_plm_0: PLOAM_buffer_0_transmitted - PLOAM was transmitted from buffer 0                     */
/* tx_plm_1: PLOAM_buffer_1_transmitted - PLOAM was transmitted from buffer 1                     */
/* tx_plm_2: PLOAM_buffer_2_transmitted - PLOAM was transmitted from buffer 2                     */
/* fe_data_overun: fe_data_overrun - A Data Frontend buffer overrun occurred. (fatal error a tx d */
/*                 isable is required)                                                            */
/* pd_underun: pd_underrun - A Packet Descriptor underrun occurred. (fatal error a tx disable is  */
/*             required)                                                                          */
/* pd_overun: pd_overrun - A Packet Descriptor overrun occurred. (fatal error a tx disable is req */
/*            uired)                                                                              */
/* af_err: Access_FIFO_error - Access FIFO error. No consequent action is needed                  */
/* rog_dif: rogue_ONU_diff - Rogue ONU detected - Difference between generated TXEN and examined  */
/*          TXEN for longer than expected.                                                        */
/* rog_len: rogue_ONU_length - Rogue ONU detected - transmission longer than predefined time wind */
/*          ow                                                                                    */
/* tx_tcont_32_dbr: transmit_TCONT_32_DBR - DBR for T-CONT 32 transmission  indication            */
/* tx_tcont_33_dbr: transmit_TCONT_33_DBR - DBR for T-CONT 33 transmission  indication            */
/* tx_tcont_34_dbr: transmit_TCONT_34_DBR - DBR for T-CONT 34 transmission  indication            */
/* tx_tcont_35_dbr: transmit_TCONT_35_DBR - DBR for T-CONT 35 transmission  indication            */
/* tx_tcont_36_dbr: transmit_TCONT_36_DBR - DBR for T-CONT 36 transmission  indication            */
/* tx_tcont_37_dbr: transmit_TCONT_37_DBR - DBR for T-CONT 37 transmission  indication            */
/* tx_tcont_38_dbr: transmit_TCONT_38_DBR - DBR for T-CONT 38 transmission  indication            */
/* tx_tcont_39_dbr: transmit_TCONT_39_DBR - DBR for T-CONT 39 transmission  indication            */
/**************************************************************************************************/
typedef struct
{
    bdmf_boolean tx_plm_0;
    bdmf_boolean tx_plm_1;
    bdmf_boolean tx_plm_2;
    bdmf_boolean crypto_oflw;
    bdmf_boolean mic_crypto_oflw;
    bdmf_boolean fe_data_overun;
    bdmf_boolean pd_underun;
    bdmf_boolean pd_overun;
    bdmf_boolean af_err;
    bdmf_boolean rog_dif;
    bdmf_boolean rog_len;
    bdmf_boolean tx_tcont_32_dbr;
    bdmf_boolean tx_tcont_33_dbr;
    bdmf_boolean tx_tcont_34_dbr;
    bdmf_boolean tx_tcont_35_dbr;
    bdmf_boolean tx_tcont_36_dbr;
    bdmf_boolean tx_tcont_37_dbr;
    bdmf_boolean tx_tcont_38_dbr;
    bdmf_boolean tx_tcont_39_dbr;
} hsp_tx_int_itr1;


/**************************************************************************************************/
/* tcont_0_dbr_cnt_ovflw: TCONT_0_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 0   indi */
/*                        cation                                                                  */
/* tcont_1_dbr_cnt_ovflw: TCONT_1_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 1   indi */
/*                        cation                                                                  */
/* tcont_2_dbr_cnt_ovflw: TCONT_2_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 2   indi */
/*                        cation                                                                  */
/* tcont_3_dbr_cnt_ovflw: TCONT_3_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 3   indi */
/*                        cation                                                                  */
/* tcont_4_dbr_cnt_ovflw: TCONT_4_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 4   indi */
/*                        cation                                                                  */
/* tcont_5_dbr_cnt_ovflw: TCONT_5_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 5   indi */
/*                        cation                                                                  */
/* tcont_6_dbr_cnt_ovflw: TCONT_6_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 6   indi */
/*                        cation                                                                  */
/* tcont_7_dbr_cnt_ovflw: TCONT_7_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 7   indi */
/*                        cation                                                                  */
/* tcont_8_dbr_cnt_ovflw: TCONT_8_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 8   indi */
/*                        cation                                                                  */
/* tcont_9_dbr_cnt_ovflw: TCONT_9_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 9   indi */
/*                        cation                                                                  */
/* tcont_10_dbr_cnt_ovflw: TCONT_10_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 10   i */
/*                         ndication                                                              */
/* tcont_11_dbr_cnt_ovflw: TCONT_11_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 11   i */
/*                         ndication                                                              */
/* tcont_12_dbr_cnt_ovflw: TCONT_12_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 12   i */
/*                         ndication                                                              */
/* tcont_13_dbr_cnt_ovflw: TCONT_13_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 13   i */
/*                         ndication                                                              */
/* tcont_14_dbr_cnt_ovflw: TCONT_14_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 14   i */
/*                         ndication                                                              */
/* tcont_15_dbr_cnt_ovflw: TCONT_15_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 15   i */
/*                         ndication                                                              */
/* tcont_16_dbr_cnt_ovflw: TCONT_16_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 16   i */
/*                         ndication                                                              */
/* tcont_17_dbr_cnt_ovflw: TCONT_17_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 17   i */
/*                         ndication                                                              */
/* tcont_18_dbr_cnt_ovflw: TCONT_18_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 18   i */
/*                         ndication                                                              */
/* tcont_19_dbr_cnt_ovflw: TCONT_19_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 19   i */
/*                         ndication                                                              */
/* tcont_20_dbr_cnt_ovflw: TCONT_20_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 20   i */
/*                         ndication                                                              */
/* tcont_21_dbr_cnt_ovflw: TCONT_21_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 21   i */
/*                         ndication                                                              */
/* tcont_22_dbr_cnt_ovflw: TCONT_22_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 22   i */
/*                         ndication                                                              */
/* tcont_23_dbr_cnt_ovflw: TCONT_23_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 23   i */
/*                         ndication                                                              */
/* tcont_24_dbr_cnt_ovflw: TCONT_24_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 24   i */
/*                         ndication                                                              */
/* tcont_25_dbr_cnt_ovflw: TCONT_25_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 25   i */
/*                         ndication                                                              */
/* tcont_26_dbr_cnt_ovflw: TCONT_26_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 26   i */
/*                         ndication                                                              */
/* tcont_27_dbr_cnt_ovflw: TCONT_27_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 27   i */
/*                         ndication                                                              */
/* tcont_28_dbr_cnt_ovflw: TCONT_28_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 28   i */
/*                         ndication                                                              */
/* tcont_29_dbr_cnt_ovflw: TCONT_29_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 29   i */
/*                         ndication                                                              */
/* tcont_30_dbr_cnt_ovflw: TCONT_30_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 30   i */
/*                         ndication                                                              */
/* tcont_31_dbr_cnt_ovflw: TCONT_31_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 31   i */
/*                         ndication                                                              */
/**************************************************************************************************/
typedef struct
{
    bdmf_boolean tcont_0_dbr_cnt_ovflw;
    bdmf_boolean tcont_1_dbr_cnt_ovflw;
    bdmf_boolean tcont_2_dbr_cnt_ovflw;
    bdmf_boolean tcont_3_dbr_cnt_ovflw;
    bdmf_boolean tcont_4_dbr_cnt_ovflw;
    bdmf_boolean tcont_5_dbr_cnt_ovflw;
    bdmf_boolean tcont_6_dbr_cnt_ovflw;
    bdmf_boolean tcont_7_dbr_cnt_ovflw;
    bdmf_boolean tcont_8_dbr_cnt_ovflw;
    bdmf_boolean tcont_9_dbr_cnt_ovflw;
    bdmf_boolean tcont_10_dbr_cnt_ovflw;
    bdmf_boolean tcont_11_dbr_cnt_ovflw;
    bdmf_boolean tcont_12_dbr_cnt_ovflw;
    bdmf_boolean tcont_13_dbr_cnt_ovflw;
    bdmf_boolean tcont_14_dbr_cnt_ovflw;
    bdmf_boolean tcont_15_dbr_cnt_ovflw;
    bdmf_boolean tcont_16_dbr_cnt_ovflw;
    bdmf_boolean tcont_17_dbr_cnt_ovflw;
    bdmf_boolean tcont_18_dbr_cnt_ovflw;
    bdmf_boolean tcont_19_dbr_cnt_ovflw;
    bdmf_boolean tcont_20_dbr_cnt_ovflw;
    bdmf_boolean tcont_21_dbr_cnt_ovflw;
    bdmf_boolean tcont_22_dbr_cnt_ovflw;
    bdmf_boolean tcont_23_dbr_cnt_ovflw;
    bdmf_boolean tcont_24_dbr_cnt_ovflw;
    bdmf_boolean tcont_25_dbr_cnt_ovflw;
    bdmf_boolean tcont_26_dbr_cnt_ovflw;
    bdmf_boolean tcont_27_dbr_cnt_ovflw;
    bdmf_boolean tcont_28_dbr_cnt_ovflw;
    bdmf_boolean tcont_29_dbr_cnt_ovflw;
    bdmf_boolean tcont_30_dbr_cnt_ovflw;
    bdmf_boolean tcont_31_dbr_cnt_ovflw;
} hsp_tx_int_isr2;


/**************************************************************************************************/
/* tcont_0_dbr_cnt_ovflw: TCONT_0_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 0 indication    */
/* tcont_1_dbr_cnt_ovflw: TCONT_1_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 1 indication    */
/* tcont_2_dbr_cnt_ovflw: TCONT_2_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 2 indication    */
/* tcont_3_dbr_cnt_ovflw: TCONT_3_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 3 indication    */
/* tcont_4_dbr_cnt_ovflw: TCONT_4_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 4 indication    */
/* tcont_5_dbr_cnt_ovflw: TCONT_5_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 5 indication    */
/* tcont_6_dbr_cnt_ovflw: TCONT_6_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 6 indication    */
/* tcont_7_dbr_cnt_ovflw: TCONT_7_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 7 indication    */
/* tcont_8_dbr_cnt_ovflw: TCONT_8_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 8 indication    */
/* tcont_9_dbr_cnt_ovflw: TCONT_9_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 9 indication    */
/* tcont_10_dbr_cnt_ovflw: TCONT_10_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 10 indication */
/* tcont_11_dbr_cnt_ovflw: TCONT_11_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 11 indication */
/* tcont_12_dbr_cnt_ovflw: TCONT_12_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 12 indication */
/* tcont_13_dbr_cnt_ovflw: TCONT_13_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 13 indication */
/* tcont_14_dbr_cnt_ovflw: TCONT_14_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 14 indication */
/* tcont_15_dbr_cnt_ovflw: TCONT_15_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 15 indication */
/* tcont_16_dbr_cnt_ovflw: TCONT_16_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 16 indication */
/* tcont_17_dbr_cnt_ovflw: TCONT_17_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 17 indication */
/* tcont_18_dbr_cnt_ovflw: TCONT_18_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 18 indication */
/* tcont_19_dbr_cnt_ovflw: TCONT_19_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 19 indication */
/* tcont_20_dbr_cnt_ovflw: TCONT_20_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 20 indication */
/* tcont_21_dbr_cnt_ovflw: TCONT_21_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 21 indication */
/* tcont_22_dbr_cnt_ovflw: TCONT_22_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 22 indication */
/* tcont_23_dbr_cnt_ovflw: TCONT_23_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 23 indication */
/* tcont_24_dbr_cnt_ovflw: TCONT_24_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 24 indication */
/* tcont_25_dbr_cnt_ovflw: TCONT_25_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 25 indication */
/* tcont_26_dbr_cnt_ovflw: TCONT_26_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 26 indication */
/* tcont_27_dbr_cnt_ovflw: TCONT_27_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 27 indication */
/* tcont_28_dbr_cnt_ovflw: TCONT_28_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 28 indication */
/* tcont_29_dbr_cnt_ovflw: TCONT_29_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 29 indication */
/* tcont_30_dbr_cnt_ovflw: TCONT_30_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 30 indication */
/* tcont_31_dbr_cnt_ovflw: TCONT_31_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 31 indication */
/**************************************************************************************************/
typedef struct
{
    bdmf_boolean tcont_0_dbr_cnt_ovflw;
    bdmf_boolean tcont_1_dbr_cnt_ovflw;
    bdmf_boolean tcont_2_dbr_cnt_ovflw;
    bdmf_boolean tcont_3_dbr_cnt_ovflw;
    bdmf_boolean tcont_4_dbr_cnt_ovflw;
    bdmf_boolean tcont_5_dbr_cnt_ovflw;
    bdmf_boolean tcont_6_dbr_cnt_ovflw;
    bdmf_boolean tcont_7_dbr_cnt_ovflw;
    bdmf_boolean tcont_8_dbr_cnt_ovflw;
    bdmf_boolean tcont_9_dbr_cnt_ovflw;
    bdmf_boolean tcont_10_dbr_cnt_ovflw;
    bdmf_boolean tcont_11_dbr_cnt_ovflw;
    bdmf_boolean tcont_12_dbr_cnt_ovflw;
    bdmf_boolean tcont_13_dbr_cnt_ovflw;
    bdmf_boolean tcont_14_dbr_cnt_ovflw;
    bdmf_boolean tcont_15_dbr_cnt_ovflw;
    bdmf_boolean tcont_16_dbr_cnt_ovflw;
    bdmf_boolean tcont_17_dbr_cnt_ovflw;
    bdmf_boolean tcont_18_dbr_cnt_ovflw;
    bdmf_boolean tcont_19_dbr_cnt_ovflw;
    bdmf_boolean tcont_20_dbr_cnt_ovflw;
    bdmf_boolean tcont_21_dbr_cnt_ovflw;
    bdmf_boolean tcont_22_dbr_cnt_ovflw;
    bdmf_boolean tcont_23_dbr_cnt_ovflw;
    bdmf_boolean tcont_24_dbr_cnt_ovflw;
    bdmf_boolean tcont_25_dbr_cnt_ovflw;
    bdmf_boolean tcont_26_dbr_cnt_ovflw;
    bdmf_boolean tcont_27_dbr_cnt_ovflw;
    bdmf_boolean tcont_28_dbr_cnt_ovflw;
    bdmf_boolean tcont_29_dbr_cnt_ovflw;
    bdmf_boolean tcont_30_dbr_cnt_ovflw;
    bdmf_boolean tcont_31_dbr_cnt_ovflw;
} hsp_tx_int_ism2;


/**************************************************************************************************/
/* tcont_0_dbr_cnt_ovflw: TCONT_0_DBR_CNT_OVFLW - T-CONT 0 DBR counter overflow  indication       */
/* tcont_1_dbr_cnt_ovflw: TCONT_1_DBR_CNT_OVFLW - T-CONT 1 DBR counter overflow  indication       */
/* tcont_2_dbr_cnt_ovflw: TCONT_2_DBR_CNT_OVFLW - T-CONT 2 DBR counter overflow  indication       */
/* tcont_3_dbr_cnt_ovflw: TCONT_3_DBR_CNT_OVFLW - T-CONT 3 DBR counter overflow  indication       */
/* tcont_4_dbr_cnt_ovflw: TCONT_4_DBR_CNT_OVFLW - T-CONT 4 DBR counter overflow  indication       */
/* tcont_5_dbr_cnt_ovflw: TCONT_5_DBR_CNT_OVFLW - T-CONT 5 DBR counter overflow  indication       */
/* tcont_6_dbr_cnt_ovflw: TCONT_6_DBR_CNT_OVFLW - T-CONT 6 DBR counter overflow  indication       */
/* tcont_7_dbr_cnt_ovflw: TCONT_7_DBR_CNT_OVFLW - T-CONT 7 DBR counter overflow  indication       */
/* tcont_8_dbr_cnt_ovflw: TCONT_8_DBR_CNT_OVFLW - T-CONT 8 DBR counter overflow  indication       */
/* tcont_9_dbr_cnt_ovflw: TCONT_9_DBR_CNT_OVFLW - T-CONT 9 DBR counter overflow  indication       */
/* tcont_10_dbr_cnt_ovflw: TCONT_10_DBR_CNT_OVFLW - T-CONT 10 DBR counter overflow  indication    */
/* tcont_11_dbr_cnt_ovflw: TCONT_11_DBR_CNT_OVFLW - T-CONT 11 DBR counter overflow  indication    */
/* tcont_12_dbr_cnt_ovflw: TCONT_12_DBR_CNT_OVFLW - T-CONT 12 DBR counter overflow  indication    */
/* tcont_13_dbr_cnt_ovflw: TCONT_13_DBR_CNT_OVFLW - T-CONT 13 DBR counter overflow  indication    */
/* tcont_14_dbr_cnt_ovflw: TCONT_14_DBR_CNT_OVFLW - T-CONT 14 DBR counter overflow  indication    */
/* tcont_15_dbr_cnt_ovflw: TCONT_15_DBR_CNT_OVFLW - T-CONT 15 DBR counter overflow  indication    */
/* tcont_16_dbr_cnt_ovflw: TCONT_16_DBR_CNT_OVFLW - T-CONT 16 DBR counter overflow  indication    */
/* tcont_17_dbr_cnt_ovflw: TCONT_17_DBR_CNT_OVFLW - T-CONT 17 DBR counter overflow  indication    */
/* tcont_18_dbr_cnt_ovflw: TCONT_18_DBR_CNT_OVFLW - T-CONT 18 DBR counter overflow  indication    */
/* tcont_19_dbr_cnt_ovflw: TCONT_19_DBR_CNT_OVFLW - T-CONT 19 DBR counter overflow  indication    */
/* tcont_20_dbr_cnt_ovflw: TCONT_20_DBR_CNT_OVFLW - T-CONT 20 DBR counter overflow  indication    */
/* tcont_21_dbr_cnt_ovflw: TCONT_21_DBR_CNT_OVFLW - T-CONT 21 DBR counter overflow  indication    */
/* tcont_22_dbr_cnt_ovflw: TCONT_22_DBR_CNT_OVFLW - T-CONT 22 DBR counter overflow  indication    */
/* tcont_23_dbr_cnt_ovflw: TCONT_23_DBR_CNT_OVFLW - T-CONT 23 DBR counter overflow  indication    */
/* tcont_24_dbr_cnt_ovflw: TCONT_24_DBR_CNT_OVFLW - T-CONT 24 DBR counter overflow  indication    */
/* tcont_25_dbr_cnt_ovflw: TCONT_25_DBR_CNT_OVFLW - T-CONT 25 DBR counter overflow  indication    */
/* tcont_26_dbr_cnt_ovflw: TCONT_26_DBR_CNT_OVFLW - T-CONT 26 DBR counter overflow  indication    */
/* tcont_27_dbr_cnt_ovflw: TCONT_27_DBR_CNT_OVFLW - T-CONT 27 DBR counter overflow  indication    */
/* tcont_28_dbr_cnt_ovflw: TCONT_28_DBR_CNT_OVFLW - T-CONT 28 DBR counter overflow  indication    */
/* tcont_29_dbr_cnt_ovflw: TCONT_29_DBR_CNT_OVFLW - T-CONT 29 DBR counter overflow  indication    */
/* tcont_30_dbr_cnt_ovflw: TCONT_30_DBR_CNT_OVFLW - T-CONT 30 DBR counter overflow  indication    */
/* tcont_31_dbr_cnt_ovflw: TCONT_31_DBR_CNT_OVFLW - T-CONT 31 DBR counter overflow  indication    */
/**************************************************************************************************/
typedef struct
{
    bdmf_boolean tcont_0_dbr_cnt_ovflw;
    bdmf_boolean tcont_1_dbr_cnt_ovflw;
    bdmf_boolean tcont_2_dbr_cnt_ovflw;
    bdmf_boolean tcont_3_dbr_cnt_ovflw;
    bdmf_boolean tcont_4_dbr_cnt_ovflw;
    bdmf_boolean tcont_5_dbr_cnt_ovflw;
    bdmf_boolean tcont_6_dbr_cnt_ovflw;
    bdmf_boolean tcont_7_dbr_cnt_ovflw;
    bdmf_boolean tcont_8_dbr_cnt_ovflw;
    bdmf_boolean tcont_9_dbr_cnt_ovflw;
    bdmf_boolean tcont_10_dbr_cnt_ovflw;
    bdmf_boolean tcont_11_dbr_cnt_ovflw;
    bdmf_boolean tcont_12_dbr_cnt_ovflw;
    bdmf_boolean tcont_13_dbr_cnt_ovflw;
    bdmf_boolean tcont_14_dbr_cnt_ovflw;
    bdmf_boolean tcont_15_dbr_cnt_ovflw;
    bdmf_boolean tcont_16_dbr_cnt_ovflw;
    bdmf_boolean tcont_17_dbr_cnt_ovflw;
    bdmf_boolean tcont_18_dbr_cnt_ovflw;
    bdmf_boolean tcont_19_dbr_cnt_ovflw;
    bdmf_boolean tcont_20_dbr_cnt_ovflw;
    bdmf_boolean tcont_21_dbr_cnt_ovflw;
    bdmf_boolean tcont_22_dbr_cnt_ovflw;
    bdmf_boolean tcont_23_dbr_cnt_ovflw;
    bdmf_boolean tcont_24_dbr_cnt_ovflw;
    bdmf_boolean tcont_25_dbr_cnt_ovflw;
    bdmf_boolean tcont_26_dbr_cnt_ovflw;
    bdmf_boolean tcont_27_dbr_cnt_ovflw;
    bdmf_boolean tcont_28_dbr_cnt_ovflw;
    bdmf_boolean tcont_29_dbr_cnt_ovflw;
    bdmf_boolean tcont_30_dbr_cnt_ovflw;
    bdmf_boolean tcont_31_dbr_cnt_ovflw;
} hsp_tx_int_ier2;


/**************************************************************************************************/
/* tx_tcont_0_dbr: transmit_TCONT_0_DBR - DBR for T-CONT 0 transmission  indication               */
/* tx_tcont_1_dbr: transmit_TCONT_1_DBR - DBR for T-CONT 1 transmission  indication               */
/* tx_tcont_2_dbr: transmit_TCONT_2_DBR - DBR for T-CONT 2 transmission  indication               */
/* tx_tcont_3_dbr: transmit_TCONT_3_DBR - DBR for T-CONT 3 transmission  indication               */
/* tx_tcont_4_dbr: transmit_TCONT_4_DBR - DBR for T-CONT 4 transmission  indication               */
/* tx_tcont_5_dbr: transmit_TCONT_5_DBR - DBR for T-CONT 5 transmission  indication               */
/* tx_tcont_6_dbr: transmit_TCONT_6_DBR - DBR for T-CONT 6 transmission  indication               */
/* tx_tcont_7_dbr: transmit_TCONT_7_DBR - DBR for T-CONT 7 transmission  indication               */
/* tx_tcont_8_dbr: transmit_TCONT_8_DBR - DBR for T-CONT 8 transmission  indication               */
/* tx_tcont_9_dbr: transmit_TCONT_9_DBR - DBR for T-CONT 9 transmission  indication               */
/* tx_tcont_10_dbr: transmit_TCONT_10_DBR - DBR for T-CONT 10 transmission  indication            */
/* tx_tcont_11_dbr: transmit_TCONT_11_DBR - DBR for T-CONT 11 transmission  indication            */
/* tx_tcont_12_dbr: transmit_TCONT_12_DBR - DBR for T-CONT 12 transmission  indication            */
/* tx_tcont_13_dbr: transmit_TCONT_13_DBR - DBR for T-CONT 13 transmission  indication            */
/* tx_tcont_14_dbr: transmit_TCONT_14_DBR - DBR for T-CONT 14 transmission  indication            */
/* tx_tcont_15_dbr: transmit_TCONT_15_DBR - DBR for T-CONT 15 transmission  indication            */
/* tx_tcont_16_dbr: transmit_TCONT_16_DBR - DBR for T-CONT 16 transmission  indication            */
/* tx_tcont_17_dbr: transmit_TCONT_17_DBR - DBR for T-CONT 17 transmission  indication            */
/* tx_tcont_18_dbr: transmit_TCONT_18_DBR - DBR for T-CONT 18 transmission  indication            */
/* tx_tcont_19_dbr: transmit_TCONT_19_DBR - DBR for T-CONT 19 transmission  indication            */
/* tx_tcont_20_dbr: transmit_TCONT_20_DBR - DBR for T-CONT 20 transmission  indication            */
/* tx_tcont_21_dbr: transmit_TCONT_21_DBR - DBR for T-CONT 21 transmission  indication            */
/* tx_tcont_22_dbr: transmit_TCONT_22_DBR - DBR for T-CONT 22 transmission  indication            */
/* tx_tcont_23_dbr: transmit_TCONT_23_DBR - DBR for T-CONT 23 transmission  indication            */
/* tx_tcont_24_dbr: transmit_TCONT_24_DBR - DBR for T-CONT 24 transmission  indication            */
/* tx_tcont_25_dbr: transmit_TCONT_25_DBR - DBR for T-CONT 25 transmission  indication            */
/* tx_tcont_26_dbr: transmit_TCONT_26_DBR - DBR for T-CONT 26 transmission  indication            */
/* tx_tcont_27_dbr: transmit_TCONT_27_DBR - DBR for T-CONT 27 transmission  indication            */
/* tx_tcont_28_dbr: transmit_TCONT_28_DBR - DBR for T-CONT 28 transmission  indication            */
/* tx_tcont_29_dbr: transmit_TCONT_29_DBR - DBR for T-CONT 29 transmission  indication            */
/* tx_tcont_30_dbr: transmit_TCONT_30_DBR - DBR for T-CONT 30 transmission  indication            */
/* tx_tcont_31_dbr: transmit_TCONT_31_DBR - DBR for T-CONT 31 transmission  indication            */
/**************************************************************************************************/
typedef struct
{
    bdmf_boolean tx_tcont_0_dbr;
    bdmf_boolean tx_tcont_1_dbr;
    bdmf_boolean tx_tcont_2_dbr;
    bdmf_boolean tx_tcont_3_dbr;
    bdmf_boolean tx_tcont_4_dbr;
    bdmf_boolean tx_tcont_5_dbr;
    bdmf_boolean tx_tcont_6_dbr;
    bdmf_boolean tx_tcont_7_dbr;
    bdmf_boolean tx_tcont_8_dbr;
    bdmf_boolean tx_tcont_9_dbr;
    bdmf_boolean tx_tcont_10_dbr;
    bdmf_boolean tx_tcont_11_dbr;
    bdmf_boolean tx_tcont_12_dbr;
    bdmf_boolean tx_tcont_13_dbr;
    bdmf_boolean tx_tcont_14_dbr;
    bdmf_boolean tx_tcont_15_dbr;
    bdmf_boolean tx_tcont_16_dbr;
    bdmf_boolean tx_tcont_17_dbr;
    bdmf_boolean tx_tcont_18_dbr;
    bdmf_boolean tx_tcont_19_dbr;
    bdmf_boolean tx_tcont_20_dbr;
    bdmf_boolean tx_tcont_21_dbr;
    bdmf_boolean tx_tcont_22_dbr;
    bdmf_boolean tx_tcont_23_dbr;
    bdmf_boolean tx_tcont_24_dbr;
    bdmf_boolean tx_tcont_25_dbr;
    bdmf_boolean tx_tcont_26_dbr;
    bdmf_boolean tx_tcont_27_dbr;
    bdmf_boolean tx_tcont_28_dbr;
    bdmf_boolean tx_tcont_29_dbr;
    bdmf_boolean tx_tcont_30_dbr;
    bdmf_boolean tx_tcont_31_dbr;
} hsp_tx_int_itr2;


/**************************************************************************************************/
/* tcont_32_dbr_cnt_ovflw: TCONT_32_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 22   i */
/*                         ndication                                                              */
/* tcont_33_dbr_cnt_ovflw: TCONT_33_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 23   i */
/*                         ndication                                                              */
/* tcont_34_dbr_cnt_ovflw: TCONT_34_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 24   i */
/*                         ndication                                                              */
/* tcont_35_dbr_cnt_ovflw: TCONT_35_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 25   i */
/*                         ndication                                                              */
/* tcont_36_dbr_cnt_ovflw: TCONT_36_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 26   i */
/*                         ndication                                                              */
/* tcont_37_dbr_cnt_ovflw: TCONT_37_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 27   i */
/*                         ndication                                                              */
/* tcont_38_dbr_cnt_ovflw: TCONT_38_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 28   i */
/*                         ndication                                                              */
/* tcont_39_dbr_cnt_ovflw: TCONT_39_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 29   i */
/*                         ndication                                                              */
/**************************************************************************************************/
typedef struct
{
    bdmf_boolean tcont_32_dbr_cnt_ovflw;
    bdmf_boolean tcont_33_dbr_cnt_ovflw;
    bdmf_boolean tcont_34_dbr_cnt_ovflw;
    bdmf_boolean tcont_35_dbr_cnt_ovflw;
    bdmf_boolean tcont_36_dbr_cnt_ovflw;
    bdmf_boolean tcont_37_dbr_cnt_ovflw;
    bdmf_boolean tcont_38_dbr_cnt_ovflw;
    bdmf_boolean tcont_39_dbr_cnt_ovflw;
} hsp_tx_int_isr3;


/**************************************************************************************************/
/* tcont_32_dbr_cnt_ovflw: TCONT_32_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 22 indication */
/* tcont_33_dbr_cnt_ovflw: TCONT_33_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 23 indication */
/* tcont_34_dbr_cnt_ovflw: TCONT_34_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 24 indication */
/* tcont_35_dbr_cnt_ovflw: TCONT_35_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 25 indication */
/* tcont_36_dbr_cnt_ovflw: TCONT_36_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 26 indication */
/* tcont_37_dbr_cnt_ovflw: TCONT_37_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 27 indication */
/* tcont_38_dbr_cnt_ovflw: TCONT_38_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 28 indication */
/* tcont_39_dbr_cnt_ovflw: TCONT_39_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 29 indication */
/**************************************************************************************************/
typedef struct
{
    bdmf_boolean tcont_32_dbr_cnt_ovflw;
    bdmf_boolean tcont_33_dbr_cnt_ovflw;
    bdmf_boolean tcont_34_dbr_cnt_ovflw;
    bdmf_boolean tcont_35_dbr_cnt_ovflw;
    bdmf_boolean tcont_36_dbr_cnt_ovflw;
    bdmf_boolean tcont_37_dbr_cnt_ovflw;
    bdmf_boolean tcont_38_dbr_cnt_ovflw;
    bdmf_boolean tcont_39_dbr_cnt_ovflw;
} hsp_tx_int_ism3;


/**************************************************************************************************/
/* tcont_32_dbr_cnt_ovflw: TCONT_32_DBR_CNT_OVFLW - T-CONT 22 DBR counter overflow  indication    */
/* tcont_33_dbr_cnt_ovflw: TCONT_33_DBR_CNT_OVFLW - T-CONT 23 DBR counter overflow  indication    */
/* tcont_34_dbr_cnt_ovflw: TCONT_34_DBR_CNT_OVFLW - T-CONT 24 DBR counter overflow  indication    */
/* tcont_35_dbr_cnt_ovflw: TCONT_35_DBR_CNT_OVFLW - T-CONT 25 DBR counter overflow  indication    */
/* tcont_36_dbr_cnt_ovflw: TCONT_36_DBR_CNT_OVFLW - T-CONT 26 DBR counter overflow  indication    */
/* tcont_37_dbr_cnt_ovflw: TCONT_37_DBR_CNT_OVFLW - T-CONT 27 DBR counter overflow  indication    */
/* tcont_38_dbr_cnt_ovflw: TCONT_38_DBR_CNT_OVFLW - T-CONT 28 DBR counter overflow  indication    */
/* tcont_39_dbr_cnt_ovflw: TCONT_39_DBR_CNT_OVFLW - T-CONT 29 DBR counter overflow  indication    */
/**************************************************************************************************/
typedef struct
{
    bdmf_boolean tcont_32_dbr_cnt_ovflw;
    bdmf_boolean tcont_33_dbr_cnt_ovflw;
    bdmf_boolean tcont_34_dbr_cnt_ovflw;
    bdmf_boolean tcont_35_dbr_cnt_ovflw;
    bdmf_boolean tcont_36_dbr_cnt_ovflw;
    bdmf_boolean tcont_37_dbr_cnt_ovflw;
    bdmf_boolean tcont_38_dbr_cnt_ovflw;
    bdmf_boolean tcont_39_dbr_cnt_ovflw;
} hsp_tx_int_ier3;


/**************************************************************************************************/
/* tcont_32_dbr_cnt_ovflw: TCONT_32_DBR_CNT_OVFLW - T-CONT 22 DBR counter overflow  indication    */
/* tcont_33_dbr_cnt_ovflw: TCONT_33_DBR_CNT_OVFLW - T-CONT 23 DBR counter overflow  indication    */
/* tcont_34_dbr_cnt_ovflw: TCONT_34_DBR_CNT_OVFLW - T-CONT 24 DBR counter overflow  indication    */
/* tcont_35_dbr_cnt_ovflw: TCONT_35_DBR_CNT_OVFLW - T-CONT 25 DBR counter overflow  indication    */
/* tcont_36_dbr_cnt_ovflw: TCONT_36_DBR_CNT_OVFLW - T-CONT 26 DBR counter overflow  indication    */
/* tcont_37_dbr_cnt_ovflw: TCONT_37_DBR_CNT_OVFLW - T-CONT 27 DBR counter overflow  indication    */
/* tcont_38_dbr_cnt_ovflw: TCONT_38_DBR_CNT_OVFLW - T-CONT 28 DBR counter overflow  indication    */
/* tcont_39_dbr_cnt_ovflw: TCONT_39_DBR_CNT_OVFLW - T-CONT 29 DBR counter overflow  indication    */
/**************************************************************************************************/
typedef struct
{
    bdmf_boolean tcont_32_dbr_cnt_ovflw;
    bdmf_boolean tcont_33_dbr_cnt_ovflw;
    bdmf_boolean tcont_34_dbr_cnt_ovflw;
    bdmf_boolean tcont_35_dbr_cnt_ovflw;
    bdmf_boolean tcont_36_dbr_cnt_ovflw;
    bdmf_boolean tcont_37_dbr_cnt_ovflw;
    bdmf_boolean tcont_38_dbr_cnt_ovflw;
    bdmf_boolean tcont_39_dbr_cnt_ovflw;
} hsp_tx_int_itr3;


/**************************************************************************************************/
/* tcont_0_dbr_cnt_ovflw: TCONT_0_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 0   indi */
/*                        cation                                                                  */
/* tcont_1_dbr_cnt_ovflw: TCONT_1_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 1   indi */
/*                        cation                                                                  */
/* tcont_2_dbr_cnt_ovflw: TCONT_2_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 2   indi */
/*                        cation                                                                  */
/* tcont_3_dbr_cnt_ovflw: TCONT_3_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 3   indi */
/*                        cation                                                                  */
/* tcont_4_dbr_cnt_ovflw: TCONT_4_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 4   indi */
/*                        cation                                                                  */
/* tcont_5_dbr_cnt_ovflw: TCONT_5_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 5   indi */
/*                        cation                                                                  */
/* tcont_6_dbr_cnt_ovflw: TCONT_6_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 6   indi */
/*                        cation                                                                  */
/* tcont_7_dbr_cnt_ovflw: TCONT_7_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 7   indi */
/*                        cation                                                                  */
/* tcont_8_dbr_cnt_ovflw: TCONT_8_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 8   indi */
/*                        cation                                                                  */
/* tcont_9_dbr_cnt_ovflw: TCONT_9_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 9   indi */
/*                        cation                                                                  */
/* tcont_10_dbr_cnt_ovflw: TCONT_10_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 10   i */
/*                         ndication                                                              */
/* tcont_11_dbr_cnt_ovflw: TCONT_11_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 11   i */
/*                         ndication                                                              */
/* tcont_12_dbr_cnt_ovflw: TCONT_12_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 12   i */
/*                         ndication                                                              */
/* tcont_13_dbr_cnt_ovflw: TCONT_13_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 13   i */
/*                         ndication                                                              */
/* tcont_14_dbr_cnt_ovflw: TCONT_14_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 14   i */
/*                         ndication                                                              */
/* tcont_15_dbr_cnt_ovflw: TCONT_15_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 15   i */
/*                         ndication                                                              */
/* tcont_16_dbr_cnt_ovflw: TCONT_16_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 16   i */
/*                         ndication                                                              */
/* tcont_17_dbr_cnt_ovflw: TCONT_17_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 17   i */
/*                         ndication                                                              */
/* tcont_18_dbr_cnt_ovflw: TCONT_18_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 18   i */
/*                         ndication                                                              */
/* tcont_19_dbr_cnt_ovflw: TCONT_19_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 19   i */
/*                         ndication                                                              */
/* tcont_20_dbr_cnt_ovflw: TCONT_20_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 20   i */
/*                         ndication                                                              */
/* tcont_21_dbr_cnt_ovflw: TCONT_21_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 21   i */
/*                         ndication                                                              */
/* tcont_22_dbr_cnt_ovflw: TCONT_22_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 22   i */
/*                         ndication                                                              */
/* tcont_23_dbr_cnt_ovflw: TCONT_23_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 23   i */
/*                         ndication                                                              */
/* tcont_24_dbr_cnt_ovflw: TCONT_24_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 24   i */
/*                         ndication                                                              */
/* tcont_25_dbr_cnt_ovflw: TCONT_25_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 25   i */
/*                         ndication                                                              */
/* tcont_26_dbr_cnt_ovflw: TCONT_26_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 26   i */
/*                         ndication                                                              */
/* tcont_27_dbr_cnt_ovflw: TCONT_27_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 27   i */
/*                         ndication                                                              */
/* tcont_28_dbr_cnt_ovflw: TCONT_28_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 28   i */
/*                         ndication                                                              */
/* tcont_29_dbr_cnt_ovflw: TCONT_29_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 29   i */
/*                         ndication                                                              */
/* tcont_30_dbr_cnt_ovflw: TCONT_30_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 30   i */
/*                         ndication                                                              */
/* tcont_31_dbr_cnt_ovflw: TCONT_31_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 31   i */
/*                         ndication                                                              */
/**************************************************************************************************/
typedef struct
{
    bdmf_boolean tcont_0_dbr_cnt_ovflw;
    bdmf_boolean tcont_1_dbr_cnt_ovflw;
    bdmf_boolean tcont_2_dbr_cnt_ovflw;
    bdmf_boolean tcont_3_dbr_cnt_ovflw;
    bdmf_boolean tcont_4_dbr_cnt_ovflw;
    bdmf_boolean tcont_5_dbr_cnt_ovflw;
    bdmf_boolean tcont_6_dbr_cnt_ovflw;
    bdmf_boolean tcont_7_dbr_cnt_ovflw;
    bdmf_boolean tcont_8_dbr_cnt_ovflw;
    bdmf_boolean tcont_9_dbr_cnt_ovflw;
    bdmf_boolean tcont_10_dbr_cnt_ovflw;
    bdmf_boolean tcont_11_dbr_cnt_ovflw;
    bdmf_boolean tcont_12_dbr_cnt_ovflw;
    bdmf_boolean tcont_13_dbr_cnt_ovflw;
    bdmf_boolean tcont_14_dbr_cnt_ovflw;
    bdmf_boolean tcont_15_dbr_cnt_ovflw;
    bdmf_boolean tcont_16_dbr_cnt_ovflw;
    bdmf_boolean tcont_17_dbr_cnt_ovflw;
    bdmf_boolean tcont_18_dbr_cnt_ovflw;
    bdmf_boolean tcont_19_dbr_cnt_ovflw;
    bdmf_boolean tcont_20_dbr_cnt_ovflw;
    bdmf_boolean tcont_21_dbr_cnt_ovflw;
    bdmf_boolean tcont_22_dbr_cnt_ovflw;
    bdmf_boolean tcont_23_dbr_cnt_ovflw;
    bdmf_boolean tcont_24_dbr_cnt_ovflw;
    bdmf_boolean tcont_25_dbr_cnt_ovflw;
    bdmf_boolean tcont_26_dbr_cnt_ovflw;
    bdmf_boolean tcont_27_dbr_cnt_ovflw;
    bdmf_boolean tcont_28_dbr_cnt_ovflw;
    bdmf_boolean tcont_29_dbr_cnt_ovflw;
    bdmf_boolean tcont_30_dbr_cnt_ovflw;
    bdmf_boolean tcont_31_dbr_cnt_ovflw;
} hsp_tx_int_isr4;


/**************************************************************************************************/
/* tcont_0_dbr_cnt_ovflw: TCONT_0_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 0 indication    */
/* tcont_1_dbr_cnt_ovflw: TCONT_1_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 1 indication    */
/* tcont_2_dbr_cnt_ovflw: TCONT_2_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 2 indication    */
/* tcont_3_dbr_cnt_ovflw: TCONT_3_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 3 indication    */
/* tcont_4_dbr_cnt_ovflw: TCONT_4_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 4 indication    */
/* tcont_5_dbr_cnt_ovflw: TCONT_5_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 5 indication    */
/* tcont_6_dbr_cnt_ovflw: TCONT_6_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 6 indication    */
/* tcont_7_dbr_cnt_ovflw: TCONT_7_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 7 indication    */
/* tcont_8_dbr_cnt_ovflw: TCONT_8_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 8 indication    */
/* tcont_9_dbr_cnt_ovflw: TCONT_9_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 9 indication    */
/* tcont_10_dbr_cnt_ovflw: TCONT_10_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 10 indication */
/* tcont_11_dbr_cnt_ovflw: TCONT_11_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 11 indication */
/* tcont_12_dbr_cnt_ovflw: TCONT_12_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 12 indication */
/* tcont_13_dbr_cnt_ovflw: TCONT_13_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 13 indication */
/* tcont_14_dbr_cnt_ovflw: TCONT_14_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 14 indication */
/* tcont_15_dbr_cnt_ovflw: TCONT_15_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 15 indication */
/* tcont_16_dbr_cnt_ovflw: TCONT_16_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 16 indication */
/* tcont_17_dbr_cnt_ovflw: TCONT_17_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 17 indication */
/* tcont_18_dbr_cnt_ovflw: TCONT_18_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 18 indication */
/* tcont_19_dbr_cnt_ovflw: TCONT_19_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 19 indication */
/* tcont_20_dbr_cnt_ovflw: TCONT_20_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 20 indication */
/* tcont_21_dbr_cnt_ovflw: TCONT_21_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 21 indication */
/* tcont_22_dbr_cnt_ovflw: TCONT_22_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 22 indication */
/* tcont_23_dbr_cnt_ovflw: TCONT_23_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 23 indication */
/* tcont_24_dbr_cnt_ovflw: TCONT_24_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 24 indication */
/* tcont_25_dbr_cnt_ovflw: TCONT_25_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 25 indication */
/* tcont_26_dbr_cnt_ovflw: TCONT_26_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 26 indication */
/* tcont_27_dbr_cnt_ovflw: TCONT_27_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 27 indication */
/* tcont_28_dbr_cnt_ovflw: TCONT_28_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 28 indication */
/* tcont_29_dbr_cnt_ovflw: TCONT_29_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 29 indication */
/* tcont_30_dbr_cnt_ovflw: TCONT_30_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 30 indication */
/* tcont_31_dbr_cnt_ovflw: TCONT_31_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 31 indication */
/**************************************************************************************************/
typedef struct
{
    bdmf_boolean tcont_0_dbr_cnt_ovflw;
    bdmf_boolean tcont_1_dbr_cnt_ovflw;
    bdmf_boolean tcont_2_dbr_cnt_ovflw;
    bdmf_boolean tcont_3_dbr_cnt_ovflw;
    bdmf_boolean tcont_4_dbr_cnt_ovflw;
    bdmf_boolean tcont_5_dbr_cnt_ovflw;
    bdmf_boolean tcont_6_dbr_cnt_ovflw;
    bdmf_boolean tcont_7_dbr_cnt_ovflw;
    bdmf_boolean tcont_8_dbr_cnt_ovflw;
    bdmf_boolean tcont_9_dbr_cnt_ovflw;
    bdmf_boolean tcont_10_dbr_cnt_ovflw;
    bdmf_boolean tcont_11_dbr_cnt_ovflw;
    bdmf_boolean tcont_12_dbr_cnt_ovflw;
    bdmf_boolean tcont_13_dbr_cnt_ovflw;
    bdmf_boolean tcont_14_dbr_cnt_ovflw;
    bdmf_boolean tcont_15_dbr_cnt_ovflw;
    bdmf_boolean tcont_16_dbr_cnt_ovflw;
    bdmf_boolean tcont_17_dbr_cnt_ovflw;
    bdmf_boolean tcont_18_dbr_cnt_ovflw;
    bdmf_boolean tcont_19_dbr_cnt_ovflw;
    bdmf_boolean tcont_20_dbr_cnt_ovflw;
    bdmf_boolean tcont_21_dbr_cnt_ovflw;
    bdmf_boolean tcont_22_dbr_cnt_ovflw;
    bdmf_boolean tcont_23_dbr_cnt_ovflw;
    bdmf_boolean tcont_24_dbr_cnt_ovflw;
    bdmf_boolean tcont_25_dbr_cnt_ovflw;
    bdmf_boolean tcont_26_dbr_cnt_ovflw;
    bdmf_boolean tcont_27_dbr_cnt_ovflw;
    bdmf_boolean tcont_28_dbr_cnt_ovflw;
    bdmf_boolean tcont_29_dbr_cnt_ovflw;
    bdmf_boolean tcont_30_dbr_cnt_ovflw;
    bdmf_boolean tcont_31_dbr_cnt_ovflw;
} hsp_tx_int_ism4;


/**************************************************************************************************/
/* tcont_0_dbr_cnt_ovflw: TCONT_0_DBR_CNT_OVFLW - T-CONT 0 DBR counter overflow  indication       */
/* tcont_1_dbr_cnt_ovflw: TCONT_1_DBR_CNT_OVFLW - T-CONT 1 DBR counter overflow  indication       */
/* tcont_2_dbr_cnt_ovflw: TCONT_2_DBR_CNT_OVFLW - T-CONT 2 DBR counter overflow  indication       */
/* tcont_3_dbr_cnt_ovflw: TCONT_3_DBR_CNT_OVFLW - T-CONT 3 DBR counter overflow  indication       */
/* tcont_4_dbr_cnt_ovflw: TCONT_4_DBR_CNT_OVFLW - T-CONT 4 DBR counter overflow  indication       */
/* tcont_5_dbr_cnt_ovflw: TCONT_5_DBR_CNT_OVFLW - T-CONT 5 DBR counter overflow  indication       */
/* tcont_6_dbr_cnt_ovflw: TCONT_6_DBR_CNT_OVFLW - T-CONT 6 DBR counter overflow  indication       */
/* tcont_7_dbr_cnt_ovflw: TCONT_7_DBR_CNT_OVFLW - T-CONT 7 DBR counter overflow  indication       */
/* tcont_8_dbr_cnt_ovflw: TCONT_8_DBR_CNT_OVFLW - T-CONT 8 DBR counter overflow  indication       */
/* tcont_9_dbr_cnt_ovflw: TCONT_9_DBR_CNT_OVFLW - T-CONT 9 DBR counter overflow  indication       */
/* tcont_10_dbr_cnt_ovflw: TCONT_10_DBR_CNT_OVFLW - T-CONT 10 DBR counter overflow  indication    */
/* tcont_11_dbr_cnt_ovflw: TCONT_11_DBR_CNT_OVFLW - T-CONT 11 DBR counter overflow  indication    */
/* tcont_12_dbr_cnt_ovflw: TCONT_12_DBR_CNT_OVFLW - T-CONT 12 DBR counter overflow  indication    */
/* tcont_13_dbr_cnt_ovflw: TCONT_13_DBR_CNT_OVFLW - T-CONT 13 DBR counter overflow  indication    */
/* tcont_14_dbr_cnt_ovflw: TCONT_14_DBR_CNT_OVFLW - T-CONT 14 DBR counter overflow  indication    */
/* tcont_15_dbr_cnt_ovflw: TCONT_15_DBR_CNT_OVFLW - T-CONT 15 DBR counter overflow  indication    */
/* tcont_16_dbr_cnt_ovflw: TCONT_16_DBR_CNT_OVFLW - T-CONT 16 DBR counter overflow  indication    */
/* tcont_17_dbr_cnt_ovflw: TCONT_17_DBR_CNT_OVFLW - T-CONT 17 DBR counter overflow  indication    */
/* tcont_18_dbr_cnt_ovflw: TCONT_18_DBR_CNT_OVFLW - T-CONT 18 DBR counter overflow  indication    */
/* tcont_19_dbr_cnt_ovflw: TCONT_19_DBR_CNT_OVFLW - T-CONT 19 DBR counter overflow  indication    */
/* tcont_20_dbr_cnt_ovflw: TCONT_20_DBR_CNT_OVFLW - T-CONT 20 DBR counter overflow  indication    */
/* tcont_21_dbr_cnt_ovflw: TCONT_21_DBR_CNT_OVFLW - T-CONT 21 DBR counter overflow  indication    */
/* tcont_22_dbr_cnt_ovflw: TCONT_22_DBR_CNT_OVFLW - T-CONT 22 DBR counter overflow  indication    */
/* tcont_23_dbr_cnt_ovflw: TCONT_23_DBR_CNT_OVFLW - T-CONT 23 DBR counter overflow  indication    */
/* tcont_24_dbr_cnt_ovflw: TCONT_24_DBR_CNT_OVFLW - T-CONT 24 DBR counter overflow  indication    */
/* tcont_25_dbr_cnt_ovflw: TCONT_25_DBR_CNT_OVFLW - T-CONT 25 DBR counter overflow  indication    */
/* tcont_26_dbr_cnt_ovflw: TCONT_26_DBR_CNT_OVFLW - T-CONT 26 DBR counter overflow  indication    */
/* tcont_27_dbr_cnt_ovflw: TCONT_27_DBR_CNT_OVFLW - T-CONT 27 DBR counter overflow  indication    */
/* tcont_28_dbr_cnt_ovflw: TCONT_28_DBR_CNT_OVFLW - T-CONT 28 DBR counter overflow  indication    */
/* tcont_29_dbr_cnt_ovflw: TCONT_29_DBR_CNT_OVFLW - T-CONT 29 DBR counter overflow  indication    */
/* tcont_30_dbr_cnt_ovflw: TCONT_30_DBR_CNT_OVFLW - T-CONT 30 DBR counter overflow  indication    */
/* tcont_31_dbr_cnt_ovflw: TCONT_31_DBR_CNT_OVFLW - T-CONT 31 DBR counter overflow  indication    */
/**************************************************************************************************/
typedef struct
{
    bdmf_boolean tcont_0_dbr_cnt_ovflw;
    bdmf_boolean tcont_1_dbr_cnt_ovflw;
    bdmf_boolean tcont_2_dbr_cnt_ovflw;
    bdmf_boolean tcont_3_dbr_cnt_ovflw;
    bdmf_boolean tcont_4_dbr_cnt_ovflw;
    bdmf_boolean tcont_5_dbr_cnt_ovflw;
    bdmf_boolean tcont_6_dbr_cnt_ovflw;
    bdmf_boolean tcont_7_dbr_cnt_ovflw;
    bdmf_boolean tcont_8_dbr_cnt_ovflw;
    bdmf_boolean tcont_9_dbr_cnt_ovflw;
    bdmf_boolean tcont_10_dbr_cnt_ovflw;
    bdmf_boolean tcont_11_dbr_cnt_ovflw;
    bdmf_boolean tcont_12_dbr_cnt_ovflw;
    bdmf_boolean tcont_13_dbr_cnt_ovflw;
    bdmf_boolean tcont_14_dbr_cnt_ovflw;
    bdmf_boolean tcont_15_dbr_cnt_ovflw;
    bdmf_boolean tcont_16_dbr_cnt_ovflw;
    bdmf_boolean tcont_17_dbr_cnt_ovflw;
    bdmf_boolean tcont_18_dbr_cnt_ovflw;
    bdmf_boolean tcont_19_dbr_cnt_ovflw;
    bdmf_boolean tcont_20_dbr_cnt_ovflw;
    bdmf_boolean tcont_21_dbr_cnt_ovflw;
    bdmf_boolean tcont_22_dbr_cnt_ovflw;
    bdmf_boolean tcont_23_dbr_cnt_ovflw;
    bdmf_boolean tcont_24_dbr_cnt_ovflw;
    bdmf_boolean tcont_25_dbr_cnt_ovflw;
    bdmf_boolean tcont_26_dbr_cnt_ovflw;
    bdmf_boolean tcont_27_dbr_cnt_ovflw;
    bdmf_boolean tcont_28_dbr_cnt_ovflw;
    bdmf_boolean tcont_29_dbr_cnt_ovflw;
    bdmf_boolean tcont_30_dbr_cnt_ovflw;
    bdmf_boolean tcont_31_dbr_cnt_ovflw;
} hsp_tx_int_ier4;


/**************************************************************************************************/
/* tx_tcont_0_dbr: transmit_TCONT_0_DBR - DBR for T-CONT 0 transmission  indication               */
/* tx_tcont_1_dbr: transmit_TCONT_1_DBR - DBR for T-CONT 1 transmission  indication               */
/* tx_tcont_2_dbr: transmit_TCONT_2_DBR - DBR for T-CONT 2 transmission  indication               */
/* tx_tcont_3_dbr: transmit_TCONT_3_DBR - DBR for T-CONT 3 transmission  indication               */
/* tx_tcont_4_dbr: transmit_TCONT_4_DBR - DBR for T-CONT 4 transmission  indication               */
/* tx_tcont_5_dbr: transmit_TCONT_5_DBR - DBR for T-CONT 5 transmission  indication               */
/* tx_tcont_6_dbr: transmit_TCONT_6_DBR - DBR for T-CONT 6 transmission  indication               */
/* tx_tcont_7_dbr: transmit_TCONT_7_DBR - DBR for T-CONT 7 transmission  indication               */
/* tx_tcont_8_dbr: transmit_TCONT_8_DBR - DBR for T-CONT 8 transmission  indication               */
/* tx_tcont_9_dbr: transmit_TCONT_9_DBR - DBR for T-CONT 9 transmission  indication               */
/* tx_tcont_10_dbr: transmit_TCONT_10_DBR - DBR for T-CONT 10 transmission  indication            */
/* tx_tcont_11_dbr: transmit_TCONT_11_DBR - DBR for T-CONT 11 transmission  indication            */
/* tx_tcont_12_dbr: transmit_TCONT_12_DBR - DBR for T-CONT 12 transmission  indication            */
/* tx_tcont_13_dbr: transmit_TCONT_13_DBR - DBR for T-CONT 13 transmission  indication            */
/* tx_tcont_14_dbr: transmit_TCONT_14_DBR - DBR for T-CONT 14 transmission  indication            */
/* tx_tcont_15_dbr: transmit_TCONT_15_DBR - DBR for T-CONT 15 transmission  indication            */
/* tx_tcont_16_dbr: transmit_TCONT_16_DBR - DBR for T-CONT 16 transmission  indication            */
/* tx_tcont_17_dbr: transmit_TCONT_17_DBR - DBR for T-CONT 17 transmission  indication            */
/* tx_tcont_18_dbr: transmit_TCONT_18_DBR - DBR for T-CONT 18 transmission  indication            */
/* tx_tcont_19_dbr: transmit_TCONT_19_DBR - DBR for T-CONT 19 transmission  indication            */
/* tx_tcont_20_dbr: transmit_TCONT_20_DBR - DBR for T-CONT 20 transmission  indication            */
/* tx_tcont_21_dbr: transmit_TCONT_21_DBR - DBR for T-CONT 21 transmission  indication            */
/* tx_tcont_22_dbr: transmit_TCONT_22_DBR - DBR for T-CONT 22 transmission  indication            */
/* tx_tcont_23_dbr: transmit_TCONT_23_DBR - DBR for T-CONT 23 transmission  indication            */
/* tx_tcont_24_dbr: transmit_TCONT_24_DBR - DBR for T-CONT 24 transmission  indication            */
/* tx_tcont_25_dbr: transmit_TCONT_25_DBR - DBR for T-CONT 25 transmission  indication            */
/* tx_tcont_26_dbr: transmit_TCONT_26_DBR - DBR for T-CONT 26 transmission  indication            */
/* tx_tcont_27_dbr: transmit_TCONT_27_DBR - DBR for T-CONT 27 transmission  indication            */
/* tx_tcont_28_dbr: transmit_TCONT_28_DBR - DBR for T-CONT 28 transmission  indication            */
/* tx_tcont_29_dbr: transmit_TCONT_29_DBR - DBR for T-CONT 29 transmission  indication            */
/* tx_tcont_30_dbr: transmit_TCONT_30_DBR - DBR for T-CONT 30 transmission  indication            */
/* tx_tcont_31_dbr: transmit_TCONT_31_DBR - DBR for T-CONT 31 transmission  indication            */
/**************************************************************************************************/
typedef struct
{
    bdmf_boolean tx_tcont_0_dbr;
    bdmf_boolean tx_tcont_1_dbr;
    bdmf_boolean tx_tcont_2_dbr;
    bdmf_boolean tx_tcont_3_dbr;
    bdmf_boolean tx_tcont_4_dbr;
    bdmf_boolean tx_tcont_5_dbr;
    bdmf_boolean tx_tcont_6_dbr;
    bdmf_boolean tx_tcont_7_dbr;
    bdmf_boolean tx_tcont_8_dbr;
    bdmf_boolean tx_tcont_9_dbr;
    bdmf_boolean tx_tcont_10_dbr;
    bdmf_boolean tx_tcont_11_dbr;
    bdmf_boolean tx_tcont_12_dbr;
    bdmf_boolean tx_tcont_13_dbr;
    bdmf_boolean tx_tcont_14_dbr;
    bdmf_boolean tx_tcont_15_dbr;
    bdmf_boolean tx_tcont_16_dbr;
    bdmf_boolean tx_tcont_17_dbr;
    bdmf_boolean tx_tcont_18_dbr;
    bdmf_boolean tx_tcont_19_dbr;
    bdmf_boolean tx_tcont_20_dbr;
    bdmf_boolean tx_tcont_21_dbr;
    bdmf_boolean tx_tcont_22_dbr;
    bdmf_boolean tx_tcont_23_dbr;
    bdmf_boolean tx_tcont_24_dbr;
    bdmf_boolean tx_tcont_25_dbr;
    bdmf_boolean tx_tcont_26_dbr;
    bdmf_boolean tx_tcont_27_dbr;
    bdmf_boolean tx_tcont_28_dbr;
    bdmf_boolean tx_tcont_29_dbr;
    bdmf_boolean tx_tcont_30_dbr;
    bdmf_boolean tx_tcont_31_dbr;
} hsp_tx_int_itr4;


/**************************************************************************************************/
/* tcont_32_dbr_cnt_ovflw: TCONT_32_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 22   i */
/*                         ndication                                                              */
/* tcont_33_dbr_cnt_ovflw: TCONT_33_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 23   i */
/*                         ndication                                                              */
/* tcont_34_dbr_cnt_ovflw: TCONT_34_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 24   i */
/*                         ndication                                                              */
/* tcont_35_dbr_cnt_ovflw: TCONT_35_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 25   i */
/*                         ndication                                                              */
/* tcont_36_dbr_cnt_ovflw: TCONT_36_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 26   i */
/*                         ndication                                                              */
/* tcont_37_dbr_cnt_ovflw: TCONT_37_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 27   i */
/*                         ndication                                                              */
/* tcont_38_dbr_cnt_ovflw: TCONT_38_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 28   i */
/*                         ndication                                                              */
/* tcont_39_dbr_cnt_ovflw: TCONT_39_DBR_COUNTER_OVERFLOW - DBR counter overflow for T-CONT 29   i */
/*                         ndication                                                              */
/**************************************************************************************************/
typedef struct
{
    bdmf_boolean tcont_32_dbr_cnt_ovflw;
    bdmf_boolean tcont_33_dbr_cnt_ovflw;
    bdmf_boolean tcont_34_dbr_cnt_ovflw;
    bdmf_boolean tcont_35_dbr_cnt_ovflw;
    bdmf_boolean tcont_36_dbr_cnt_ovflw;
    bdmf_boolean tcont_37_dbr_cnt_ovflw;
    bdmf_boolean tcont_38_dbr_cnt_ovflw;
    bdmf_boolean tcont_39_dbr_cnt_ovflw;
} hsp_tx_int_isr5;


/**************************************************************************************************/
/* tcont_32_dbr_cnt_ovflw: TCONT_32_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 22 indication */
/* tcont_33_dbr_cnt_ovflw: TCONT_33_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 23 indication */
/* tcont_34_dbr_cnt_ovflw: TCONT_34_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 24 indication */
/* tcont_35_dbr_cnt_ovflw: TCONT_35_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 25 indication */
/* tcont_36_dbr_cnt_ovflw: TCONT_36_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 26 indication */
/* tcont_37_dbr_cnt_ovflw: TCONT_37_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 27 indication */
/* tcont_38_dbr_cnt_ovflw: TCONT_38_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 28 indication */
/* tcont_39_dbr_cnt_ovflw: TCONT_39_DBR_CNT_OVFLW - DBR counter overflow for T-CONT 29 indication */
/**************************************************************************************************/
typedef struct
{
    bdmf_boolean tcont_32_dbr_cnt_ovflw;
    bdmf_boolean tcont_33_dbr_cnt_ovflw;
    bdmf_boolean tcont_34_dbr_cnt_ovflw;
    bdmf_boolean tcont_35_dbr_cnt_ovflw;
    bdmf_boolean tcont_36_dbr_cnt_ovflw;
    bdmf_boolean tcont_37_dbr_cnt_ovflw;
    bdmf_boolean tcont_38_dbr_cnt_ovflw;
    bdmf_boolean tcont_39_dbr_cnt_ovflw;
} hsp_tx_int_ism5;


/**************************************************************************************************/
/* tcont_32_dbr_cnt_ovflw: TCONT_32_DBR_CNT_OVFLW - T-CONT 22 DBR counter overflow  indication    */
/* tcont_33_dbr_cnt_ovflw: TCONT_33_DBR_CNT_OVFLW - T-CONT 23 DBR counter overflow  indication    */
/* tcont_34_dbr_cnt_ovflw: TCONT_34_DBR_CNT_OVFLW - T-CONT 24 DBR counter overflow  indication    */
/* tcont_35_dbr_cnt_ovflw: TCONT_35_DBR_CNT_OVFLW - T-CONT 25 DBR counter overflow  indication    */
/* tcont_36_dbr_cnt_ovflw: TCONT_36_DBR_CNT_OVFLW - T-CONT 26 DBR counter overflow  indication    */
/* tcont_37_dbr_cnt_ovflw: TCONT_37_DBR_CNT_OVFLW - T-CONT 27 DBR counter overflow  indication    */
/* tcont_38_dbr_cnt_ovflw: TCONT_38_DBR_CNT_OVFLW - T-CONT 28 DBR counter overflow  indication    */
/* tcont_39_dbr_cnt_ovflw: TCONT_39_DBR_CNT_OVFLW - T-CONT 29 DBR counter overflow  indication    */
/**************************************************************************************************/
typedef struct
{
    bdmf_boolean tcont_32_dbr_cnt_ovflw;
    bdmf_boolean tcont_33_dbr_cnt_ovflw;
    bdmf_boolean tcont_34_dbr_cnt_ovflw;
    bdmf_boolean tcont_35_dbr_cnt_ovflw;
    bdmf_boolean tcont_36_dbr_cnt_ovflw;
    bdmf_boolean tcont_37_dbr_cnt_ovflw;
    bdmf_boolean tcont_38_dbr_cnt_ovflw;
    bdmf_boolean tcont_39_dbr_cnt_ovflw;
} hsp_tx_int_ier5;


/**************************************************************************************************/
/* tcont_32_dbr_cnt_ovflw: TCONT_32_DBR_CNT_OVFLW - T-CONT 22 DBR counter overflow  indication    */
/* tcont_33_dbr_cnt_ovflw: TCONT_33_DBR_CNT_OVFLW - T-CONT 23 DBR counter overflow  indication    */
/* tcont_34_dbr_cnt_ovflw: TCONT_34_DBR_CNT_OVFLW - T-CONT 24 DBR counter overflow  indication    */
/* tcont_35_dbr_cnt_ovflw: TCONT_35_DBR_CNT_OVFLW - T-CONT 25 DBR counter overflow  indication    */
/* tcont_36_dbr_cnt_ovflw: TCONT_36_DBR_CNT_OVFLW - T-CONT 26 DBR counter overflow  indication    */
/* tcont_37_dbr_cnt_ovflw: TCONT_37_DBR_CNT_OVFLW - T-CONT 27 DBR counter overflow  indication    */
/* tcont_38_dbr_cnt_ovflw: TCONT_38_DBR_CNT_OVFLW - T-CONT 28 DBR counter overflow  indication    */
/* tcont_39_dbr_cnt_ovflw: TCONT_39_DBR_CNT_OVFLW - T-CONT 29 DBR counter overflow  indication    */
/**************************************************************************************************/
typedef struct
{
    bdmf_boolean tcont_32_dbr_cnt_ovflw;
    bdmf_boolean tcont_33_dbr_cnt_ovflw;
    bdmf_boolean tcont_34_dbr_cnt_ovflw;
    bdmf_boolean tcont_35_dbr_cnt_ovflw;
    bdmf_boolean tcont_36_dbr_cnt_ovflw;
    bdmf_boolean tcont_37_dbr_cnt_ovflw;
    bdmf_boolean tcont_38_dbr_cnt_ovflw;
    bdmf_boolean tcont_39_dbr_cnt_ovflw;
} hsp_tx_int_itr5;

bdmf_error_t ag_drv_hsp_tx_int_isr0_set(const hsp_tx_int_isr0 *isr0);
bdmf_error_t ag_drv_hsp_tx_int_isr0_get(hsp_tx_int_isr0 *isr0);
bdmf_error_t ag_drv_hsp_tx_int_ism0_get(hsp_tx_int_ism0 *ism0);
bdmf_error_t ag_drv_hsp_tx_int_ier0_set(const hsp_tx_int_ier0 *ier0);
bdmf_error_t ag_drv_hsp_tx_int_ier0_get(hsp_tx_int_ier0 *ier0);
bdmf_error_t ag_drv_hsp_tx_int_itr0_set(const hsp_tx_int_itr0 *itr0);
bdmf_error_t ag_drv_hsp_tx_int_itr0_get(hsp_tx_int_itr0 *itr0);
bdmf_error_t ag_drv_hsp_tx_int_isr1_set(const hsp_tx_int_isr1 *isr1);
bdmf_error_t ag_drv_hsp_tx_int_isr1_get(hsp_tx_int_isr1 *isr1);
bdmf_error_t ag_drv_hsp_tx_int_ism1_get(hsp_tx_int_ism1 *ism1);
bdmf_error_t ag_drv_hsp_tx_int_ier1_set(const hsp_tx_int_ier1 *ier1);
bdmf_error_t ag_drv_hsp_tx_int_ier1_get(hsp_tx_int_ier1 *ier1);
bdmf_error_t ag_drv_hsp_tx_int_itr1_set(const hsp_tx_int_itr1 *itr1);
bdmf_error_t ag_drv_hsp_tx_int_itr1_get(hsp_tx_int_itr1 *itr1);
bdmf_error_t ag_drv_hsp_tx_int_isr2_set(const hsp_tx_int_isr2 *isr2);
bdmf_error_t ag_drv_hsp_tx_int_isr2_get(hsp_tx_int_isr2 *isr2);
bdmf_error_t ag_drv_hsp_tx_int_ism2_set(const hsp_tx_int_ism2 *ism2);
bdmf_error_t ag_drv_hsp_tx_int_ism2_get(hsp_tx_int_ism2 *ism2);
bdmf_error_t ag_drv_hsp_tx_int_ier2_set(const hsp_tx_int_ier2 *ier2);
bdmf_error_t ag_drv_hsp_tx_int_ier2_get(hsp_tx_int_ier2 *ier2);
bdmf_error_t ag_drv_hsp_tx_int_itr2_set(const hsp_tx_int_itr2 *itr2);
bdmf_error_t ag_drv_hsp_tx_int_itr2_get(hsp_tx_int_itr2 *itr2);
bdmf_error_t ag_drv_hsp_tx_int_isr3_set(const hsp_tx_int_isr3 *isr3);
bdmf_error_t ag_drv_hsp_tx_int_isr3_get(hsp_tx_int_isr3 *isr3);
bdmf_error_t ag_drv_hsp_tx_int_ism3_set(const hsp_tx_int_ism3 *ism3);
bdmf_error_t ag_drv_hsp_tx_int_ism3_get(hsp_tx_int_ism3 *ism3);
bdmf_error_t ag_drv_hsp_tx_int_ier3_set(const hsp_tx_int_ier3 *ier3);
bdmf_error_t ag_drv_hsp_tx_int_ier3_get(hsp_tx_int_ier3 *ier3);
bdmf_error_t ag_drv_hsp_tx_int_itr3_set(const hsp_tx_int_itr3 *itr3);
bdmf_error_t ag_drv_hsp_tx_int_itr3_get(hsp_tx_int_itr3 *itr3);
bdmf_error_t ag_drv_hsp_tx_int_isr4_set(const hsp_tx_int_isr4 *isr4);
bdmf_error_t ag_drv_hsp_tx_int_isr4_get(hsp_tx_int_isr4 *isr4);
bdmf_error_t ag_drv_hsp_tx_int_ism4_set(const hsp_tx_int_ism4 *ism4);
bdmf_error_t ag_drv_hsp_tx_int_ism4_get(hsp_tx_int_ism4 *ism4);
bdmf_error_t ag_drv_hsp_tx_int_ier4_set(const hsp_tx_int_ier4 *ier4);
bdmf_error_t ag_drv_hsp_tx_int_ier4_get(hsp_tx_int_ier4 *ier4);
bdmf_error_t ag_drv_hsp_tx_int_itr4_set(const hsp_tx_int_itr4 *itr4);
bdmf_error_t ag_drv_hsp_tx_int_itr4_get(hsp_tx_int_itr4 *itr4);
bdmf_error_t ag_drv_hsp_tx_int_isr5_set(const hsp_tx_int_isr5 *isr5);
bdmf_error_t ag_drv_hsp_tx_int_isr5_get(hsp_tx_int_isr5 *isr5);
bdmf_error_t ag_drv_hsp_tx_int_ism5_set(const hsp_tx_int_ism5 *ism5);
bdmf_error_t ag_drv_hsp_tx_int_ism5_get(hsp_tx_int_ism5 *ism5);
bdmf_error_t ag_drv_hsp_tx_int_ier5_set(const hsp_tx_int_ier5 *ier5);
bdmf_error_t ag_drv_hsp_tx_int_ier5_get(hsp_tx_int_ier5 *ier5);
bdmf_error_t ag_drv_hsp_tx_int_itr5_set(const hsp_tx_int_itr5 *itr5);
bdmf_error_t ag_drv_hsp_tx_int_itr5_get(hsp_tx_int_itr5 *itr5);



#endif

