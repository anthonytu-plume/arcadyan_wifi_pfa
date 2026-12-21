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

#include "ru.h"
#include "HSP_BLOCKS.h"

#if RU_INCLUDE_FIELD_DB
/******************************************************************************
 * Field: HSP_TX_STATUS_TCONT_FLSH_DONE_VALUE
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_TCONT_FLSH_DONE_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "value",
    "flush done indication",
#endif
    HSP_TX_STATUS_TCONT_FLSH_DONE_VALUE_FIELD_MASK,
    0,
    HSP_TX_STATUS_TCONT_FLSH_DONE_VALUE_FIELD_WIDTH,
    HSP_TX_STATUS_TCONT_FLSH_DONE_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_TCONT_FLSH_DONE_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_TCONT_FLSH_DONE_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_TX_STATUS_TCONT_FLSH_DONE_RESERVED0_FIELD_MASK,
    0,
    HSP_TX_STATUS_TCONT_FLSH_DONE_RESERVED0_FIELD_WIDTH,
    HSP_TX_STATUS_TCONT_FLSH_DONE_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_TX_Q_AVAIL_VALUE
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_TX_Q_AVAIL_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "value",
    "Number of valid entries (words) in the Tx queue. The last entry of a packet may be partial (not all bytes are valid)",
#endif
    HSP_TX_STATUS_TX_Q_AVAIL_VALUE_FIELD_MASK,
    0,
    HSP_TX_STATUS_TX_Q_AVAIL_VALUE_FIELD_WIDTH,
    HSP_TX_STATUS_TX_Q_AVAIL_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_TX_Q_AVAIL_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_TX_Q_AVAIL_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_TX_STATUS_TX_Q_AVAIL_RESERVED0_FIELD_MASK,
    0,
    HSP_TX_STATUS_TX_Q_AVAIL_RESERVED0_FIELD_WIDTH,
    HSP_TX_STATUS_TX_Q_AVAIL_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_TX_PD_AVAIL_TQPDCNTC
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_TX_PD_AVAIL_TQPDCNTC_FIELD =
{
    "TQPDCNTC",
#if RU_INCLUDE_DESC
    "TX_PD_queue_counter_content",
    "Number of valid entries in the packet descrioptor queue queue",
#endif
    HSP_TX_STATUS_TX_PD_AVAIL_TQPDCNTC_FIELD_MASK,
    0,
    HSP_TX_STATUS_TX_PD_AVAIL_TQPDCNTC_FIELD_WIDTH,
    HSP_TX_STATUS_TX_PD_AVAIL_TQPDCNTC_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_TX_PD_AVAIL_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_TX_PD_AVAIL_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_TX_STATUS_TX_PD_AVAIL_RESERVED0_FIELD_MASK,
    0,
    HSP_TX_STATUS_TX_PD_AVAIL_RESERVED0_FIELD_WIDTH,
    HSP_TX_STATUS_TX_PD_AVAIL_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_DBR_CNT_VALUE
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_DBR_CNT_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "Value",
    "The value of the counter",
#endif
    HSP_TX_STATUS_DBR_CNT_VALUE_FIELD_MASK,
    0,
    HSP_TX_STATUS_DBR_CNT_VALUE_FIELD_WIDTH,
    HSP_TX_STATUS_DBR_CNT_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_DBR_CNT_39_32_VALUE
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_DBR_CNT_39_32_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "dbr_cnt_38_32",
    "Bits 38:32 of the DBR counter of the TCONT read before it.",
#endif
    HSP_TX_STATUS_DBR_CNT_39_32_VALUE_FIELD_MASK,
    0,
    HSP_TX_STATUS_DBR_CNT_39_32_VALUE_FIELD_WIDTH,
    HSP_TX_STATUS_DBR_CNT_39_32_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_DBR_CNT_39_32_SIGN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_DBR_CNT_39_32_SIGN_FIELD =
{
    "SIGN",
#if RU_INCLUDE_DESC
    "sign",
    "The sign of the DBR counter of the TCONT read before it.",
#endif
    HSP_TX_STATUS_DBR_CNT_39_32_SIGN_FIELD_MASK,
    0,
    HSP_TX_STATUS_DBR_CNT_39_32_SIGN_FIELD_WIDTH,
    HSP_TX_STATUS_DBR_CNT_39_32_SIGN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_DBR_CNT_39_32_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_DBR_CNT_39_32_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_TX_STATUS_DBR_CNT_39_32_RESERVED0_FIELD_MASK,
    0,
    HSP_TX_STATUS_DBR_CNT_39_32_RESERVED0_FIELD_WIDTH,
    HSP_TX_STATUS_DBR_CNT_39_32_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q0_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q0_OVERRUN_FIELD =
{
    "Q0_OVERRUN",
#if RU_INCLUDE_DESC
    "q0_overrun",
    "Queue 0 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q0_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q0_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q0_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q1_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q1_OVERRUN_FIELD =
{
    "Q1_OVERRUN",
#if RU_INCLUDE_DESC
    "q1_overrun",
    "Queue 1 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q1_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q1_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q1_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q2_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q2_OVERRUN_FIELD =
{
    "Q2_OVERRUN",
#if RU_INCLUDE_DESC
    "q2_overrun",
    "Queue 2 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q2_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q2_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q2_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q3_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q3_OVERRUN_FIELD =
{
    "Q3_OVERRUN",
#if RU_INCLUDE_DESC
    "q3_overrun",
    "Queue 3 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q3_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q3_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q3_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q4_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q4_OVERRUN_FIELD =
{
    "Q4_OVERRUN",
#if RU_INCLUDE_DESC
    "q4_overrun",
    "Queue 4 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q4_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q4_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q4_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q5_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q5_OVERRUN_FIELD =
{
    "Q5_OVERRUN",
#if RU_INCLUDE_DESC
    "q5_overrun",
    "Queue 5 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q5_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q5_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q5_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q6_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q6_OVERRUN_FIELD =
{
    "Q6_OVERRUN",
#if RU_INCLUDE_DESC
    "q6_overrun",
    "Queue 6 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q6_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q6_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q6_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q7_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q7_OVERRUN_FIELD =
{
    "Q7_OVERRUN",
#if RU_INCLUDE_DESC
    "q7_overrun",
    "Queue 7 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q7_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q7_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q7_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q8_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q8_OVERRUN_FIELD =
{
    "Q8_OVERRUN",
#if RU_INCLUDE_DESC
    "q8_overrun",
    "Queue 8 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q8_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q8_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q8_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q9_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q9_OVERRUN_FIELD =
{
    "Q9_OVERRUN",
#if RU_INCLUDE_DESC
    "q9_overrun",
    "Queue 9 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q9_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q9_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q9_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q10_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q10_OVERRUN_FIELD =
{
    "Q10_OVERRUN",
#if RU_INCLUDE_DESC
    "q10_overrun",
    "Queue 10 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q10_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q10_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q10_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q11_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q11_OVERRUN_FIELD =
{
    "Q11_OVERRUN",
#if RU_INCLUDE_DESC
    "q11_overrun",
    "Queue 11 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q11_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q11_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q11_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q12_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q12_OVERRUN_FIELD =
{
    "Q12_OVERRUN",
#if RU_INCLUDE_DESC
    "q12_overrun",
    "Queue 12 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q12_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q12_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q12_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q13_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q13_OVERRUN_FIELD =
{
    "Q13_OVERRUN",
#if RU_INCLUDE_DESC
    "q13_overrun",
    "Queue 13 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q13_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q13_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q13_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q14_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q14_OVERRUN_FIELD =
{
    "Q14_OVERRUN",
#if RU_INCLUDE_DESC
    "q14_overrun",
    "Queue 14 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q14_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q14_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q14_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q15_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q15_OVERRUN_FIELD =
{
    "Q15_OVERRUN",
#if RU_INCLUDE_DESC
    "q15_overrun",
    "Queue 15 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q15_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q15_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q15_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q16_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q16_OVERRUN_FIELD =
{
    "Q16_OVERRUN",
#if RU_INCLUDE_DESC
    "q16_overrun",
    "Queue 16 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q16_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q16_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q16_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q17_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q17_OVERRUN_FIELD =
{
    "Q17_OVERRUN",
#if RU_INCLUDE_DESC
    "q17_overrun",
    "Queue 17 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q17_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q17_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q17_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q18_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q18_OVERRUN_FIELD =
{
    "Q18_OVERRUN",
#if RU_INCLUDE_DESC
    "q18_overrun",
    "Queue 18 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q18_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q18_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q18_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q19_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q19_OVERRUN_FIELD =
{
    "Q19_OVERRUN",
#if RU_INCLUDE_DESC
    "q19_overrun",
    "Queue 19 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q19_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q19_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q19_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q20_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q20_OVERRUN_FIELD =
{
    "Q20_OVERRUN",
#if RU_INCLUDE_DESC
    "q20_overrun",
    "Queue 20 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q20_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q20_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q20_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q21_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q21_OVERRUN_FIELD =
{
    "Q21_OVERRUN",
#if RU_INCLUDE_DESC
    "q21_overrun",
    "Queue 21 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q21_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q21_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q21_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q22_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q22_OVERRUN_FIELD =
{
    "Q22_OVERRUN",
#if RU_INCLUDE_DESC
    "q22_overrun",
    "Queue 22 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q22_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q22_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q22_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q23_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q23_OVERRUN_FIELD =
{
    "Q23_OVERRUN",
#if RU_INCLUDE_DESC
    "q23_overrun",
    "Queue 23 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q23_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q23_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q23_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q24_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q24_OVERRUN_FIELD =
{
    "Q24_OVERRUN",
#if RU_INCLUDE_DESC
    "q24_overrun",
    "Queue 24 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q24_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q24_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q24_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q25_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q25_OVERRUN_FIELD =
{
    "Q25_OVERRUN",
#if RU_INCLUDE_DESC
    "q25_overrun",
    "Queue 25 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q25_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q25_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q25_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q26_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q26_OVERRUN_FIELD =
{
    "Q26_OVERRUN",
#if RU_INCLUDE_DESC
    "q26_overrun",
    "Queue 26 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q26_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q26_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q26_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q27_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q27_OVERRUN_FIELD =
{
    "Q27_OVERRUN",
#if RU_INCLUDE_DESC
    "q27_overrun",
    "Queue 27 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q27_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q27_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q27_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q28_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q28_OVERRUN_FIELD =
{
    "Q28_OVERRUN",
#if RU_INCLUDE_DESC
    "q28_overrun",
    "Queue 28 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q28_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q28_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q28_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q29_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q29_OVERRUN_FIELD =
{
    "Q29_OVERRUN",
#if RU_INCLUDE_DESC
    "q29_overrun",
    "Queue 29 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q29_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q29_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q29_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q30_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q30_OVERRUN_FIELD =
{
    "Q30_OVERRUN",
#if RU_INCLUDE_DESC
    "q30_overrun",
    "Queue 30 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q30_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q30_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q30_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q31_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q31_OVERRUN_FIELD =
{
    "Q31_OVERRUN",
#if RU_INCLUDE_DESC
    "q31_overrun",
    "Queue 31 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q31_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q31_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q31_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_DAT_Q_39_32_OVERRUN_Q32_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_DAT_Q_39_32_OVERRUN_Q32_OVERRUN_FIELD =
{
    "Q32_OVERRUN",
#if RU_INCLUDE_DESC
    "q32_overrun",
    "Queue 32 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_DAT_Q_39_32_OVERRUN_Q32_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_DAT_Q_39_32_OVERRUN_Q32_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_DAT_Q_39_32_OVERRUN_Q32_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_DAT_Q_39_32_OVERRUN_Q33_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_DAT_Q_39_32_OVERRUN_Q33_OVERRUN_FIELD =
{
    "Q33_OVERRUN",
#if RU_INCLUDE_DESC
    "q33_overrun",
    "Queue 33 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_DAT_Q_39_32_OVERRUN_Q33_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_DAT_Q_39_32_OVERRUN_Q33_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_DAT_Q_39_32_OVERRUN_Q33_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_DAT_Q_39_32_OVERRUN_Q34_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_DAT_Q_39_32_OVERRUN_Q34_OVERRUN_FIELD =
{
    "Q34_OVERRUN",
#if RU_INCLUDE_DESC
    "q34_overrun",
    "Queue 34 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_DAT_Q_39_32_OVERRUN_Q34_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_DAT_Q_39_32_OVERRUN_Q34_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_DAT_Q_39_32_OVERRUN_Q34_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_DAT_Q_39_32_OVERRUN_Q35_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_DAT_Q_39_32_OVERRUN_Q35_OVERRUN_FIELD =
{
    "Q35_OVERRUN",
#if RU_INCLUDE_DESC
    "q35_overrun",
    "Queue 35 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_DAT_Q_39_32_OVERRUN_Q35_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_DAT_Q_39_32_OVERRUN_Q35_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_DAT_Q_39_32_OVERRUN_Q35_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_DAT_Q_39_32_OVERRUN_Q36_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_DAT_Q_39_32_OVERRUN_Q36_OVERRUN_FIELD =
{
    "Q36_OVERRUN",
#if RU_INCLUDE_DESC
    "q36_overrun",
    "Queue 36 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_DAT_Q_39_32_OVERRUN_Q36_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_DAT_Q_39_32_OVERRUN_Q36_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_DAT_Q_39_32_OVERRUN_Q36_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_DAT_Q_39_32_OVERRUN_Q37_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_DAT_Q_39_32_OVERRUN_Q37_OVERRUN_FIELD =
{
    "Q37_OVERRUN",
#if RU_INCLUDE_DESC
    "q37_overrun",
    "Queue 37 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_DAT_Q_39_32_OVERRUN_Q37_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_DAT_Q_39_32_OVERRUN_Q37_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_DAT_Q_39_32_OVERRUN_Q37_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_DAT_Q_39_32_OVERRUN_Q38_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_DAT_Q_39_32_OVERRUN_Q38_OVERRUN_FIELD =
{
    "Q38_OVERRUN",
#if RU_INCLUDE_DESC
    "q38_overrun",
    "Queue 38 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_DAT_Q_39_32_OVERRUN_Q38_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_DAT_Q_39_32_OVERRUN_Q38_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_DAT_Q_39_32_OVERRUN_Q38_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_DAT_Q_39_32_OVERRUN_Q39_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_DAT_Q_39_32_OVERRUN_Q39_OVERRUN_FIELD =
{
    "Q39_OVERRUN",
#if RU_INCLUDE_DESC
    "q39_overrun",
    "Queue 39 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_DAT_Q_39_32_OVERRUN_Q39_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_DAT_Q_39_32_OVERRUN_Q39_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_DAT_Q_39_32_OVERRUN_Q39_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_DAT_Q_39_32_OVERRUN_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_DAT_Q_39_32_OVERRUN_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_TX_STATUS_DAT_Q_39_32_OVERRUN_RESERVED0_FIELD_MASK,
    0,
    HSP_TX_STATUS_DAT_Q_39_32_OVERRUN_RESERVED0_FIELD_WIDTH,
    HSP_TX_STATUS_DAT_Q_39_32_OVERRUN_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q0_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q0_OVERRUN_FIELD =
{
    "Q0_OVERRUN",
#if RU_INCLUDE_DESC
    "q0_overrun",
    "Queue 0 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q0_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q0_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q0_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q1_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q1_OVERRUN_FIELD =
{
    "Q1_OVERRUN",
#if RU_INCLUDE_DESC
    "q1_overrun",
    "Queue 1 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q1_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q1_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q1_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q2_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q2_OVERRUN_FIELD =
{
    "Q2_OVERRUN",
#if RU_INCLUDE_DESC
    "q2_overrun",
    "Queue 2 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q2_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q2_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q2_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q3_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q3_OVERRUN_FIELD =
{
    "Q3_OVERRUN",
#if RU_INCLUDE_DESC
    "q3_overrun",
    "Queue 3 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q3_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q3_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q3_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q4_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q4_OVERRUN_FIELD =
{
    "Q4_OVERRUN",
#if RU_INCLUDE_DESC
    "q4_overrun",
    "Queue 4 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q4_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q4_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q4_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q5_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q5_OVERRUN_FIELD =
{
    "Q5_OVERRUN",
#if RU_INCLUDE_DESC
    "q5_overrun",
    "Queue 5 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q5_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q5_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q5_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q6_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q6_OVERRUN_FIELD =
{
    "Q6_OVERRUN",
#if RU_INCLUDE_DESC
    "q6_overrun",
    "Queue 6 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q6_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q6_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q6_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q7_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q7_OVERRUN_FIELD =
{
    "Q7_OVERRUN",
#if RU_INCLUDE_DESC
    "q7_overrun",
    "Queue 7 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q7_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q7_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q7_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q8_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q8_OVERRUN_FIELD =
{
    "Q8_OVERRUN",
#if RU_INCLUDE_DESC
    "q8_overrun",
    "Queue 8 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q8_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q8_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q8_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q9_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q9_OVERRUN_FIELD =
{
    "Q9_OVERRUN",
#if RU_INCLUDE_DESC
    "q9_overrun",
    "Queue 9 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q9_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q9_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q9_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q10_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q10_OVERRUN_FIELD =
{
    "Q10_OVERRUN",
#if RU_INCLUDE_DESC
    "q10_overrun",
    "Queue 10 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q10_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q10_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q10_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q11_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q11_OVERRUN_FIELD =
{
    "Q11_OVERRUN",
#if RU_INCLUDE_DESC
    "q11_overrun",
    "Queue 11 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q11_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q11_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q11_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q12_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q12_OVERRUN_FIELD =
{
    "Q12_OVERRUN",
#if RU_INCLUDE_DESC
    "q12_overrun",
    "Queue 12 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q12_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q12_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q12_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q13_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q13_OVERRUN_FIELD =
{
    "Q13_OVERRUN",
#if RU_INCLUDE_DESC
    "q13_overrun",
    "Queue 13 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q13_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q13_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q13_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q14_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q14_OVERRUN_FIELD =
{
    "Q14_OVERRUN",
#if RU_INCLUDE_DESC
    "q14_overrun",
    "Queue 14 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q14_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q14_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q14_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q15_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q15_OVERRUN_FIELD =
{
    "Q15_OVERRUN",
#if RU_INCLUDE_DESC
    "q15_overrun",
    "Queue 15 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q15_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q15_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q15_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q16_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q16_OVERRUN_FIELD =
{
    "Q16_OVERRUN",
#if RU_INCLUDE_DESC
    "q16_overrun",
    "Queue 16 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q16_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q16_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q16_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q17_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q17_OVERRUN_FIELD =
{
    "Q17_OVERRUN",
#if RU_INCLUDE_DESC
    "q17_overrun",
    "Queue 17 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q17_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q17_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q17_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q18_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q18_OVERRUN_FIELD =
{
    "Q18_OVERRUN",
#if RU_INCLUDE_DESC
    "q18_overrun",
    "Queue 18 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q18_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q18_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q18_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q19_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q19_OVERRUN_FIELD =
{
    "Q19_OVERRUN",
#if RU_INCLUDE_DESC
    "q19_overrun",
    "Queue 19 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q19_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q19_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q19_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q20_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q20_OVERRUN_FIELD =
{
    "Q20_OVERRUN",
#if RU_INCLUDE_DESC
    "q20_overrun",
    "Queue 20 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q20_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q20_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q20_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q21_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q21_OVERRUN_FIELD =
{
    "Q21_OVERRUN",
#if RU_INCLUDE_DESC
    "q21_overrun",
    "Queue 21 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q21_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q21_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q21_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q22_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q22_OVERRUN_FIELD =
{
    "Q22_OVERRUN",
#if RU_INCLUDE_DESC
    "q22_overrun",
    "Queue 22 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q22_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q22_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q22_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q23_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q23_OVERRUN_FIELD =
{
    "Q23_OVERRUN",
#if RU_INCLUDE_DESC
    "q23_overrun",
    "Queue 23 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q23_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q23_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q23_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q24_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q24_OVERRUN_FIELD =
{
    "Q24_OVERRUN",
#if RU_INCLUDE_DESC
    "q24_overrun",
    "Queue 24 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q24_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q24_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q24_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q25_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q25_OVERRUN_FIELD =
{
    "Q25_OVERRUN",
#if RU_INCLUDE_DESC
    "q25_overrun",
    "Queue 25 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q25_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q25_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q25_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q26_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q26_OVERRUN_FIELD =
{
    "Q26_OVERRUN",
#if RU_INCLUDE_DESC
    "q26_overrun",
    "Queue 26 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q26_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q26_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q26_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q27_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q27_OVERRUN_FIELD =
{
    "Q27_OVERRUN",
#if RU_INCLUDE_DESC
    "q27_overrun",
    "Queue 27 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q27_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q27_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q27_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q28_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q28_OVERRUN_FIELD =
{
    "Q28_OVERRUN",
#if RU_INCLUDE_DESC
    "q28_overrun",
    "Queue 28 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q28_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q28_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q28_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q29_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q29_OVERRUN_FIELD =
{
    "Q29_OVERRUN",
#if RU_INCLUDE_DESC
    "q29_overrun",
    "Queue 29 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q29_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q29_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q29_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q30_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q30_OVERRUN_FIELD =
{
    "Q30_OVERRUN",
#if RU_INCLUDE_DESC
    "q30_overrun",
    "Queue 30 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q30_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q30_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q30_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q31_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q31_OVERRUN_FIELD =
{
    "Q31_OVERRUN",
#if RU_INCLUDE_DESC
    "q31_overrun",
    "Queue 31 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q31_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q31_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q31_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_PD_Q_39_32_OVERRUN_Q32_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_PD_Q_39_32_OVERRUN_Q32_OVERRUN_FIELD =
{
    "Q32_OVERRUN",
#if RU_INCLUDE_DESC
    "q32_overrun",
    "Queue 32 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_PD_Q_39_32_OVERRUN_Q32_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_PD_Q_39_32_OVERRUN_Q32_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_PD_Q_39_32_OVERRUN_Q32_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_PD_Q_39_32_OVERRUN_Q33_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_PD_Q_39_32_OVERRUN_Q33_OVERRUN_FIELD =
{
    "Q33_OVERRUN",
#if RU_INCLUDE_DESC
    "q33_overrun",
    "Queue 33 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_PD_Q_39_32_OVERRUN_Q33_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_PD_Q_39_32_OVERRUN_Q33_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_PD_Q_39_32_OVERRUN_Q33_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_PD_Q_39_32_OVERRUN_Q34_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_PD_Q_39_32_OVERRUN_Q34_OVERRUN_FIELD =
{
    "Q34_OVERRUN",
#if RU_INCLUDE_DESC
    "q34_overrun",
    "Queue 34 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_PD_Q_39_32_OVERRUN_Q34_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_PD_Q_39_32_OVERRUN_Q34_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_PD_Q_39_32_OVERRUN_Q34_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_PD_Q_39_32_OVERRUN_Q35_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_PD_Q_39_32_OVERRUN_Q35_OVERRUN_FIELD =
{
    "Q35_OVERRUN",
#if RU_INCLUDE_DESC
    "q35_overrun",
    "Queue 35 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_PD_Q_39_32_OVERRUN_Q35_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_PD_Q_39_32_OVERRUN_Q35_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_PD_Q_39_32_OVERRUN_Q35_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_PD_Q_39_32_OVERRUN_Q36_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_PD_Q_39_32_OVERRUN_Q36_OVERRUN_FIELD =
{
    "Q36_OVERRUN",
#if RU_INCLUDE_DESC
    "q36_overrun",
    "Queue 36 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_PD_Q_39_32_OVERRUN_Q36_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_PD_Q_39_32_OVERRUN_Q36_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_PD_Q_39_32_OVERRUN_Q36_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_PD_Q_39_32_OVERRUN_Q37_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_PD_Q_39_32_OVERRUN_Q37_OVERRUN_FIELD =
{
    "Q37_OVERRUN",
#if RU_INCLUDE_DESC
    "q37_overrun",
    "Queue 37 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_PD_Q_39_32_OVERRUN_Q37_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_PD_Q_39_32_OVERRUN_Q37_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_PD_Q_39_32_OVERRUN_Q37_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_PD_Q_39_32_OVERRUN_Q38_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_PD_Q_39_32_OVERRUN_Q38_OVERRUN_FIELD =
{
    "Q38_OVERRUN",
#if RU_INCLUDE_DESC
    "q38_overrun",
    "Queue 38 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_PD_Q_39_32_OVERRUN_Q38_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_PD_Q_39_32_OVERRUN_Q38_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_PD_Q_39_32_OVERRUN_Q38_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_PD_Q_39_32_OVERRUN_Q39_OVERRUN
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_PD_Q_39_32_OVERRUN_Q39_OVERRUN_FIELD =
{
    "Q39_OVERRUN",
#if RU_INCLUDE_DESC
    "q39_overrun",
    "Queue 39 FrontEnd buffer overrun",
#endif
    HSP_TX_STATUS_PD_Q_39_32_OVERRUN_Q39_OVERRUN_FIELD_MASK,
    0,
    HSP_TX_STATUS_PD_Q_39_32_OVERRUN_Q39_OVERRUN_FIELD_WIDTH,
    HSP_TX_STATUS_PD_Q_39_32_OVERRUN_Q39_OVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_STATUS_PD_Q_39_32_OVERRUN_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_TX_STATUS_PD_Q_39_32_OVERRUN_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_TX_STATUS_PD_Q_39_32_OVERRUN_RESERVED0_FIELD_MASK,
    0,
    HSP_TX_STATUS_PD_Q_39_32_OVERRUN_RESERVED0_FIELD_WIDTH,
    HSP_TX_STATUS_PD_Q_39_32_OVERRUN_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

#endif /* RU_INCLUDE_FIELD_DB */

/******************************************************************************
 * Register: HSP_TX_STATUS_TCONT_FLSH_DONE
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_STATUS_TCONT_FLSH_DONE_FIELDS[] =
{
    &HSP_TX_STATUS_TCONT_FLSH_DONE_VALUE_FIELD,
    &HSP_TX_STATUS_TCONT_FLSH_DONE_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_STATUS_TCONT_FLSH_DONE_REG = 
{
    "TCONT_FLSH_DONE",
#if RU_INCLUDE_DESC
    "TCONT_FLUSH_DONE Register",
    "HW indication that the flush was done. In order to initiate the flush. When the flush is done (immediately or gracefully) the HW asserts the flush done bit. This bit will stay asserted until the SW de-assert flush valid. In this time, between the assertion of flush done and de-assertion of flush valid, the flush continues, meaning new data for the flushed queue will be disregarded, and IDLE GEMs will be transmitted if the flushed queue will receive accesses.",
#endif
    HSP_TX_STATUS_TCONT_FLSH_DONE_REG_OFFSET,
    0,
    0,
    107,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    HSP_TX_STATUS_TCONT_FLSH_DONE_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_STATUS_TX_Q_AVAIL
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_STATUS_TX_Q_AVAIL_FIELDS[] =
{
    &HSP_TX_STATUS_TX_Q_AVAIL_VALUE_FIELD,
    &HSP_TX_STATUS_TX_Q_AVAIL_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_STATUS_TX_Q_AVAIL_REG = 
{
    "TX_Q_AVAIL",
#if RU_INCLUDE_DESC
    "TX_QUEUE_AVAILABLE %i Register",
    "This register array details the number of available valid entries in each of the forty TX queues",
#endif
    HSP_TX_STATUS_TX_Q_AVAIL_REG_OFFSET,
    HSP_TX_STATUS_TX_Q_AVAIL_REG_RAM_CNT,
    4,
    108,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    HSP_TX_STATUS_TX_Q_AVAIL_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_STATUS_TX_PD_AVAIL
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_STATUS_TX_PD_AVAIL_FIELDS[] =
{
    &HSP_TX_STATUS_TX_PD_AVAIL_TQPDCNTC_FIELD,
    &HSP_TX_STATUS_TX_PD_AVAIL_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_STATUS_TX_PD_AVAIL_REG = 
{
    "TX_PD_AVAIL",
#if RU_INCLUDE_DESC
    "TX_PD_QUEUE_AVAILABLE %i Register",
    "This register array details the number of valid PDs in each of the forty Tx queues",
#endif
    HSP_TX_STATUS_TX_PD_AVAIL_REG_OFFSET,
    HSP_TX_STATUS_TX_PD_AVAIL_REG_RAM_CNT,
    4,
    109,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    HSP_TX_STATUS_TX_PD_AVAIL_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_STATUS_DBR_CNT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_STATUS_DBR_CNT_FIELDS[] =
{
    &HSP_TX_STATUS_DBR_CNT_VALUE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_STATUS_DBR_CNT_REG = 
{
    "DBR_CNT",
#if RU_INCLUDE_DESC
    "DBR_COUNTER %i Register",
    "This register holds the lower 32 bits of the DBR counter per one TCONT."
    "The sign of the counter and bits 38:32 are stored in the DBR_CNT_39_32 register."
    "This counter is incremented when the Runner reports and decremented when the packet is sent. (byte resolution)",
#endif
    HSP_TX_STATUS_DBR_CNT_REG_OFFSET,
    HSP_TX_STATUS_DBR_CNT_REG_RAM_CNT,
    4,
    110,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_TX_STATUS_DBR_CNT_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_STATUS_DBR_CNT_39_32
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_STATUS_DBR_CNT_39_32_FIELDS[] =
{
    &HSP_TX_STATUS_DBR_CNT_39_32_VALUE_FIELD,
    &HSP_TX_STATUS_DBR_CNT_39_32_SIGN_FIELD,
    &HSP_TX_STATUS_DBR_CNT_39_32_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_STATUS_DBR_CNT_39_32_REG = 
{
    "DBR_CNT_39_32",
#if RU_INCLUDE_DESC
    "DBR_COUNTER_39_32 Register",
    "This register stores bits 39:32 of the DBR counter of the TCONT that was read before it is read."
    "Bit 39 is the sign of the counter."
    "I counts bytes.",
#endif
    HSP_TX_STATUS_DBR_CNT_39_32_REG_OFFSET,
    0,
    0,
    111,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    HSP_TX_STATUS_DBR_CNT_39_32_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_STATUS_DAT_Q_31_0_OVERRUN
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_FIELDS[] =
{
    &HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q0_OVERRUN_FIELD,
    &HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q1_OVERRUN_FIELD,
    &HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q2_OVERRUN_FIELD,
    &HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q3_OVERRUN_FIELD,
    &HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q4_OVERRUN_FIELD,
    &HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q5_OVERRUN_FIELD,
    &HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q6_OVERRUN_FIELD,
    &HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q7_OVERRUN_FIELD,
    &HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q8_OVERRUN_FIELD,
    &HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q9_OVERRUN_FIELD,
    &HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q10_OVERRUN_FIELD,
    &HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q11_OVERRUN_FIELD,
    &HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q12_OVERRUN_FIELD,
    &HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q13_OVERRUN_FIELD,
    &HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q14_OVERRUN_FIELD,
    &HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q15_OVERRUN_FIELD,
    &HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q16_OVERRUN_FIELD,
    &HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q17_OVERRUN_FIELD,
    &HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q18_OVERRUN_FIELD,
    &HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q19_OVERRUN_FIELD,
    &HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q20_OVERRUN_FIELD,
    &HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q21_OVERRUN_FIELD,
    &HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q22_OVERRUN_FIELD,
    &HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q23_OVERRUN_FIELD,
    &HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q24_OVERRUN_FIELD,
    &HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q25_OVERRUN_FIELD,
    &HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q26_OVERRUN_FIELD,
    &HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q27_OVERRUN_FIELD,
    &HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q28_OVERRUN_FIELD,
    &HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q29_OVERRUN_FIELD,
    &HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q30_OVERRUN_FIELD,
    &HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_Q31_OVERRUN_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_REG = 
{
    "DAT_Q_31_0_OVERRUN",
#if RU_INCLUDE_DESC
    "DATA_Q_31_0_OVERRUN Register",
    "This register stores TCONTs 31:0 TX DATA memory overrun."
    ""
    "The register is Read Clear.",
#endif
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_REG_OFFSET,
    0,
    0,
    112,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    32,
    HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_STATUS_DAT_Q_39_32_OVERRUN
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_STATUS_DAT_Q_39_32_OVERRUN_FIELDS[] =
{
    &HSP_TX_STATUS_DAT_Q_39_32_OVERRUN_Q32_OVERRUN_FIELD,
    &HSP_TX_STATUS_DAT_Q_39_32_OVERRUN_Q33_OVERRUN_FIELD,
    &HSP_TX_STATUS_DAT_Q_39_32_OVERRUN_Q34_OVERRUN_FIELD,
    &HSP_TX_STATUS_DAT_Q_39_32_OVERRUN_Q35_OVERRUN_FIELD,
    &HSP_TX_STATUS_DAT_Q_39_32_OVERRUN_Q36_OVERRUN_FIELD,
    &HSP_TX_STATUS_DAT_Q_39_32_OVERRUN_Q37_OVERRUN_FIELD,
    &HSP_TX_STATUS_DAT_Q_39_32_OVERRUN_Q38_OVERRUN_FIELD,
    &HSP_TX_STATUS_DAT_Q_39_32_OVERRUN_Q39_OVERRUN_FIELD,
    &HSP_TX_STATUS_DAT_Q_39_32_OVERRUN_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_STATUS_DAT_Q_39_32_OVERRUN_REG = 
{
    "DAT_Q_39_32_OVERRUN",
#if RU_INCLUDE_DESC
    "DATA_Q_39_32_OVERRUN Register",
    "This register stores TCONTs 39:32 TX DATA memory overrun."
    ""
    "The register is Read Clear.",
#endif
    HSP_TX_STATUS_DAT_Q_39_32_OVERRUN_REG_OFFSET,
    0,
    0,
    113,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    9,
    HSP_TX_STATUS_DAT_Q_39_32_OVERRUN_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_STATUS_PD_Q_31_0_OVERRUN
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_STATUS_PD_Q_31_0_OVERRUN_FIELDS[] =
{
    &HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q0_OVERRUN_FIELD,
    &HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q1_OVERRUN_FIELD,
    &HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q2_OVERRUN_FIELD,
    &HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q3_OVERRUN_FIELD,
    &HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q4_OVERRUN_FIELD,
    &HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q5_OVERRUN_FIELD,
    &HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q6_OVERRUN_FIELD,
    &HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q7_OVERRUN_FIELD,
    &HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q8_OVERRUN_FIELD,
    &HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q9_OVERRUN_FIELD,
    &HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q10_OVERRUN_FIELD,
    &HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q11_OVERRUN_FIELD,
    &HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q12_OVERRUN_FIELD,
    &HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q13_OVERRUN_FIELD,
    &HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q14_OVERRUN_FIELD,
    &HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q15_OVERRUN_FIELD,
    &HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q16_OVERRUN_FIELD,
    &HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q17_OVERRUN_FIELD,
    &HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q18_OVERRUN_FIELD,
    &HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q19_OVERRUN_FIELD,
    &HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q20_OVERRUN_FIELD,
    &HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q21_OVERRUN_FIELD,
    &HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q22_OVERRUN_FIELD,
    &HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q23_OVERRUN_FIELD,
    &HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q24_OVERRUN_FIELD,
    &HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q25_OVERRUN_FIELD,
    &HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q26_OVERRUN_FIELD,
    &HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q27_OVERRUN_FIELD,
    &HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q28_OVERRUN_FIELD,
    &HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q29_OVERRUN_FIELD,
    &HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q30_OVERRUN_FIELD,
    &HSP_TX_STATUS_PD_Q_31_0_OVERRUN_Q31_OVERRUN_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_STATUS_PD_Q_31_0_OVERRUN_REG = 
{
    "PD_Q_31_0_OVERRUN",
#if RU_INCLUDE_DESC
    "PD_Q_31_0_OVERRUN Register",
    "This register stores TCONTs 31:0 PD memory overrun."
    ""
    "The register is Read Clear.",
#endif
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_REG_OFFSET,
    0,
    0,
    114,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    32,
    HSP_TX_STATUS_PD_Q_31_0_OVERRUN_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_STATUS_PD_Q_39_32_OVERRUN
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_STATUS_PD_Q_39_32_OVERRUN_FIELDS[] =
{
    &HSP_TX_STATUS_PD_Q_39_32_OVERRUN_Q32_OVERRUN_FIELD,
    &HSP_TX_STATUS_PD_Q_39_32_OVERRUN_Q33_OVERRUN_FIELD,
    &HSP_TX_STATUS_PD_Q_39_32_OVERRUN_Q34_OVERRUN_FIELD,
    &HSP_TX_STATUS_PD_Q_39_32_OVERRUN_Q35_OVERRUN_FIELD,
    &HSP_TX_STATUS_PD_Q_39_32_OVERRUN_Q36_OVERRUN_FIELD,
    &HSP_TX_STATUS_PD_Q_39_32_OVERRUN_Q37_OVERRUN_FIELD,
    &HSP_TX_STATUS_PD_Q_39_32_OVERRUN_Q38_OVERRUN_FIELD,
    &HSP_TX_STATUS_PD_Q_39_32_OVERRUN_Q39_OVERRUN_FIELD,
    &HSP_TX_STATUS_PD_Q_39_32_OVERRUN_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_STATUS_PD_Q_39_32_OVERRUN_REG = 
{
    "PD_Q_39_32_OVERRUN",
#if RU_INCLUDE_DESC
    "PD_Q_39_32_OVERRUN Register",
    "This register stores TCONTs 39:32 PD memory overrun."
    ""
    "The register is Read Clear.",
#endif
    HSP_TX_STATUS_PD_Q_39_32_OVERRUN_REG_OFFSET,
    0,
    0,
    115,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    9,
    HSP_TX_STATUS_PD_Q_39_32_OVERRUN_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Block: HSP_TX_STATUS
 ******************************************************************************/
static const ru_reg_rec *HSP_TX_STATUS_REGS[] =
{
    &HSP_TX_STATUS_TCONT_FLSH_DONE_REG,
    &HSP_TX_STATUS_TX_Q_AVAIL_REG,
    &HSP_TX_STATUS_TX_PD_AVAIL_REG,
    &HSP_TX_STATUS_DBR_CNT_REG,
    &HSP_TX_STATUS_DBR_CNT_39_32_REG,
    &HSP_TX_STATUS_DAT_Q_31_0_OVERRUN_REG,
    &HSP_TX_STATUS_DAT_Q_39_32_OVERRUN_REG,
    &HSP_TX_STATUS_PD_Q_31_0_OVERRUN_REG,
    &HSP_TX_STATUS_PD_Q_39_32_OVERRUN_REG,
};

unsigned long HSP_TX_STATUS_ADDRS[] =
{
    0x8028200c,
};

const ru_block_rec HSP_TX_STATUS_BLOCK = 
{
    "HSP_TX_STATUS",
    HSP_TX_STATUS_ADDRS,
    1,
    9,
    HSP_TX_STATUS_REGS
};

/* End of file HSP_TX_STATUS.c */
