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
 * Field: HSP_TX_PROFILE_25G_PROFILE_CTRL_DELIMITER_LEN
 ******************************************************************************/
const ru_field_rec HSP_TX_PROFILE_25G_PROFILE_CTRL_DELIMITER_LEN_FIELD =
{
    "DELIMITER_LEN",
#if RU_INCLUDE_DESC
    "delimiter_length",
    "delimiter length in octets; size allowed are 4/8.",
#endif
    HSP_TX_PROFILE_25G_PROFILE_CTRL_DELIMITER_LEN_FIELD_MASK,
    0,
    HSP_TX_PROFILE_25G_PROFILE_CTRL_DELIMITER_LEN_FIELD_WIDTH,
    HSP_TX_PROFILE_25G_PROFILE_CTRL_DELIMITER_LEN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_PROFILE_25G_PROFILE_CTRL_PREAMBLE_LEN
 ******************************************************************************/
const ru_field_rec HSP_TX_PROFILE_25G_PROFILE_CTRL_PREAMBLE_LEN_FIELD =
{
    "PREAMBLE_LEN",
#if RU_INCLUDE_DESC
    "preamble_length",
    "preamble length in octets; four-bit integer; range 1-8.",
#endif
    HSP_TX_PROFILE_25G_PROFILE_CTRL_PREAMBLE_LEN_FIELD_MASK,
    0,
    HSP_TX_PROFILE_25G_PROFILE_CTRL_PREAMBLE_LEN_FIELD_WIDTH,
    HSP_TX_PROFILE_25G_PROFILE_CTRL_PREAMBLE_LEN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_PROFILE_25G_PROFILE_CTRL_N_PSBU
 ******************************************************************************/
const ru_field_rec HSP_TX_PROFILE_25G_PROFILE_CTRL_N_PSBU_FIELD =
{
    "N_PSBU",
#if RU_INCLUDE_DESC
    "num_of_psbu",
    "The number of PSBu (Preamble+Delimiter)."
    "For XGPON - 1 (default)"
    "For HSP - 1..4",
#endif
    HSP_TX_PROFILE_25G_PROFILE_CTRL_N_PSBU_FIELD_MASK,
    0,
    HSP_TX_PROFILE_25G_PROFILE_CTRL_N_PSBU_FIELD_WIDTH,
    HSP_TX_PROFILE_25G_PROFILE_CTRL_N_PSBU_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_PROFILE_25G_PROFILE_CTRL_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_TX_PROFILE_25G_PROFILE_CTRL_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_TX_PROFILE_25G_PROFILE_CTRL_RESERVED0_FIELD_MASK,
    0,
    HSP_TX_PROFILE_25G_PROFILE_CTRL_RESERVED0_FIELD_WIDTH,
    HSP_TX_PROFILE_25G_PROFILE_CTRL_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_PROFILE_25G_PROFILE_CTRL_FEC_IND
 ******************************************************************************/
const ru_field_rec HSP_TX_PROFILE_25G_PROFILE_CTRL_FEC_IND_FIELD =
{
    "FEC_IND",
#if RU_INCLUDE_DESC
    "FEC_IND",
    "Enable for fec insertion",
#endif
    HSP_TX_PROFILE_25G_PROFILE_CTRL_FEC_IND_FIELD_MASK,
    0,
    HSP_TX_PROFILE_25G_PROFILE_CTRL_FEC_IND_FIELD_WIDTH,
    HSP_TX_PROFILE_25G_PROFILE_CTRL_FEC_IND_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_PROFILE_25G_PROFILE_CTRL_PREAMBLE_TOTAL_LEN
 ******************************************************************************/
const ru_field_rec HSP_TX_PROFILE_25G_PROFILE_CTRL_PREAMBLE_TOTAL_LEN_FIELD =
{
    "PREAMBLE_TOTAL_LEN",
#if RU_INCLUDE_DESC
    "preamble_total_length",
    "preamble total length = preamble_length * preambel_reapt",
#endif
    HSP_TX_PROFILE_25G_PROFILE_CTRL_PREAMBLE_TOTAL_LEN_FIELD_MASK,
    0,
    HSP_TX_PROFILE_25G_PROFILE_CTRL_PREAMBLE_TOTAL_LEN_FIELD_WIDTH,
    HSP_TX_PROFILE_25G_PROFILE_CTRL_PREAMBLE_TOTAL_LEN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_PROFILE_25G_PROFILE_CTRL_RESERVED1
 ******************************************************************************/
const ru_field_rec HSP_TX_PROFILE_25G_PROFILE_CTRL_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_TX_PROFILE_25G_PROFILE_CTRL_RESERVED1_FIELD_MASK,
    0,
    HSP_TX_PROFILE_25G_PROFILE_CTRL_RESERVED1_FIELD_WIDTH,
    HSP_TX_PROFILE_25G_PROFILE_CTRL_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_PROFILE_25G_PROFILE_CTRL_PROF_EN
 ******************************************************************************/
const ru_field_rec HSP_TX_PROFILE_25G_PROFILE_CTRL_PROF_EN_FIELD =
{
    "PROF_EN",
#if RU_INCLUDE_DESC
    "profile_en",
    "If this bit isnt set and the profile_filter_en  bit in the AF_ERR_FILT  register is set, every access of this profile will be filtered",
#endif
    HSP_TX_PROFILE_25G_PROFILE_CTRL_PROF_EN_FIELD_MASK,
    0,
    HSP_TX_PROFILE_25G_PROFILE_CTRL_PROF_EN_FIELD_WIDTH,
    HSP_TX_PROFILE_25G_PROFILE_CTRL_PROF_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_PROFILE_25G_PREAMBLE_0_VALUE
 ******************************************************************************/
const ru_field_rec HSP_TX_PROFILE_25G_PREAMBLE_0_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "value",
    "The two registers of the array together holds the preamble value",
#endif
    HSP_TX_PROFILE_25G_PREAMBLE_0_VALUE_FIELD_MASK,
    0,
    HSP_TX_PROFILE_25G_PREAMBLE_0_VALUE_FIELD_WIDTH,
    HSP_TX_PROFILE_25G_PREAMBLE_0_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_PROFILE_25G_PREAMBLE_1_VALUE
 ******************************************************************************/
const ru_field_rec HSP_TX_PROFILE_25G_PREAMBLE_1_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "value",
    "The two registers of the array together holds the preamble value",
#endif
    HSP_TX_PROFILE_25G_PREAMBLE_1_VALUE_FIELD_MASK,
    0,
    HSP_TX_PROFILE_25G_PREAMBLE_1_VALUE_FIELD_WIDTH,
    HSP_TX_PROFILE_25G_PREAMBLE_1_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_PROFILE_25G_PREAMBLE_2_VALUE
 ******************************************************************************/
const ru_field_rec HSP_TX_PROFILE_25G_PREAMBLE_2_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "value",
    "The two registers of the array together holds the preamble value",
#endif
    HSP_TX_PROFILE_25G_PREAMBLE_2_VALUE_FIELD_MASK,
    0,
    HSP_TX_PROFILE_25G_PREAMBLE_2_VALUE_FIELD_WIDTH,
    HSP_TX_PROFILE_25G_PREAMBLE_2_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_PROFILE_25G_PREAMBLE_3_VALUE
 ******************************************************************************/
const ru_field_rec HSP_TX_PROFILE_25G_PREAMBLE_3_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "value",
    "The two registers of the array together holds the preamble value",
#endif
    HSP_TX_PROFILE_25G_PREAMBLE_3_VALUE_FIELD_MASK,
    0,
    HSP_TX_PROFILE_25G_PREAMBLE_3_VALUE_FIELD_WIDTH,
    HSP_TX_PROFILE_25G_PREAMBLE_3_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_PROFILE_25G_PREAMBLE_4_VALUE
 ******************************************************************************/
const ru_field_rec HSP_TX_PROFILE_25G_PREAMBLE_4_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "value",
    "The two registers of the array together holds the preamble value",
#endif
    HSP_TX_PROFILE_25G_PREAMBLE_4_VALUE_FIELD_MASK,
    0,
    HSP_TX_PROFILE_25G_PREAMBLE_4_VALUE_FIELD_WIDTH,
    HSP_TX_PROFILE_25G_PREAMBLE_4_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_PROFILE_25G_PREAMBLE_5_VALUE
 ******************************************************************************/
const ru_field_rec HSP_TX_PROFILE_25G_PREAMBLE_5_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "value",
    "The two registers of the array together holds the preamble value",
#endif
    HSP_TX_PROFILE_25G_PREAMBLE_5_VALUE_FIELD_MASK,
    0,
    HSP_TX_PROFILE_25G_PREAMBLE_5_VALUE_FIELD_WIDTH,
    HSP_TX_PROFILE_25G_PREAMBLE_5_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_PROFILE_25G_PREAMBLE_6_VALUE
 ******************************************************************************/
const ru_field_rec HSP_TX_PROFILE_25G_PREAMBLE_6_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "value",
    "The two registers of the array together holds the preamble value",
#endif
    HSP_TX_PROFILE_25G_PREAMBLE_6_VALUE_FIELD_MASK,
    0,
    HSP_TX_PROFILE_25G_PREAMBLE_6_VALUE_FIELD_WIDTH,
    HSP_TX_PROFILE_25G_PREAMBLE_6_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_PROFILE_25G_PREAMBLE_7_VALUE
 ******************************************************************************/
const ru_field_rec HSP_TX_PROFILE_25G_PREAMBLE_7_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "value",
    "The two registers of the array together holds the preamble value",
#endif
    HSP_TX_PROFILE_25G_PREAMBLE_7_VALUE_FIELD_MASK,
    0,
    HSP_TX_PROFILE_25G_PREAMBLE_7_VALUE_FIELD_WIDTH,
    HSP_TX_PROFILE_25G_PREAMBLE_7_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_PROFILE_25G_DELIMITER_0_VALUE
 ******************************************************************************/
const ru_field_rec HSP_TX_PROFILE_25G_DELIMITER_0_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "value",
    "the two arrays register together holds the Deliminter value",
#endif
    HSP_TX_PROFILE_25G_DELIMITER_0_VALUE_FIELD_MASK,
    0,
    HSP_TX_PROFILE_25G_DELIMITER_0_VALUE_FIELD_WIDTH,
    HSP_TX_PROFILE_25G_DELIMITER_0_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_PROFILE_25G_DELIMITER_1_VALUE
 ******************************************************************************/
const ru_field_rec HSP_TX_PROFILE_25G_DELIMITER_1_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "value",
    "the two arrays register together holds the Deliminter value",
#endif
    HSP_TX_PROFILE_25G_DELIMITER_1_VALUE_FIELD_MASK,
    0,
    HSP_TX_PROFILE_25G_DELIMITER_1_VALUE_FIELD_WIDTH,
    HSP_TX_PROFILE_25G_DELIMITER_1_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_PROFILE_25G_DELIMITER_2_VALUE
 ******************************************************************************/
const ru_field_rec HSP_TX_PROFILE_25G_DELIMITER_2_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "value",
    "the two arrays register together holds the Deliminter value",
#endif
    HSP_TX_PROFILE_25G_DELIMITER_2_VALUE_FIELD_MASK,
    0,
    HSP_TX_PROFILE_25G_DELIMITER_2_VALUE_FIELD_WIDTH,
    HSP_TX_PROFILE_25G_DELIMITER_2_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_PROFILE_25G_DELIMITER_3_VALUE
 ******************************************************************************/
const ru_field_rec HSP_TX_PROFILE_25G_DELIMITER_3_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "value",
    "the two arrays register together holds the Deliminter value",
#endif
    HSP_TX_PROFILE_25G_DELIMITER_3_VALUE_FIELD_MASK,
    0,
    HSP_TX_PROFILE_25G_DELIMITER_3_VALUE_FIELD_WIDTH,
    HSP_TX_PROFILE_25G_DELIMITER_3_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_PROFILE_25G_DELIMITER_4_VALUE
 ******************************************************************************/
const ru_field_rec HSP_TX_PROFILE_25G_DELIMITER_4_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "value",
    "the two arrays register together holds the Deliminter value",
#endif
    HSP_TX_PROFILE_25G_DELIMITER_4_VALUE_FIELD_MASK,
    0,
    HSP_TX_PROFILE_25G_DELIMITER_4_VALUE_FIELD_WIDTH,
    HSP_TX_PROFILE_25G_DELIMITER_4_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_PROFILE_25G_DELIMITER_5_VALUE
 ******************************************************************************/
const ru_field_rec HSP_TX_PROFILE_25G_DELIMITER_5_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "value",
    "the two arrays register together holds the Deliminter value",
#endif
    HSP_TX_PROFILE_25G_DELIMITER_5_VALUE_FIELD_MASK,
    0,
    HSP_TX_PROFILE_25G_DELIMITER_5_VALUE_FIELD_WIDTH,
    HSP_TX_PROFILE_25G_DELIMITER_5_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_PROFILE_25G_DELIMITER_6_VALUE
 ******************************************************************************/
const ru_field_rec HSP_TX_PROFILE_25G_DELIMITER_6_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "value",
    "the two arrays register together holds the Deliminter value",
#endif
    HSP_TX_PROFILE_25G_DELIMITER_6_VALUE_FIELD_MASK,
    0,
    HSP_TX_PROFILE_25G_DELIMITER_6_VALUE_FIELD_WIDTH,
    HSP_TX_PROFILE_25G_DELIMITER_6_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_PROFILE_25G_DELIMITER_7_VALUE
 ******************************************************************************/
const ru_field_rec HSP_TX_PROFILE_25G_DELIMITER_7_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "value",
    "the two arrays register together holds the Deliminter value",
#endif
    HSP_TX_PROFILE_25G_DELIMITER_7_VALUE_FIELD_MASK,
    0,
    HSP_TX_PROFILE_25G_DELIMITER_7_VALUE_FIELD_WIDTH,
    HSP_TX_PROFILE_25G_DELIMITER_7_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_PROFILE_25G_PRMBL_CTRL_0_PRMBL_TYPE
 ******************************************************************************/
const ru_field_rec HSP_TX_PROFILE_25G_PRMBL_CTRL_0_PRMBL_TYPE_FIELD =
{
    "PRMBL_TYPE",
#if RU_INCLUDE_DESC
    "preamble_type",
    "Preamble pattern type:"
    "custom - by configuring the pattern length,repeat and dw length."
    ""
    "PRBS",
#endif
    HSP_TX_PROFILE_25G_PRMBL_CTRL_0_PRMBL_TYPE_FIELD_MASK,
    0,
    HSP_TX_PROFILE_25G_PRMBL_CTRL_0_PRMBL_TYPE_FIELD_WIDTH,
    HSP_TX_PROFILE_25G_PRMBL_CTRL_0_PRMBL_TYPE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_PROFILE_25G_PRMBL_CTRL_0_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_TX_PROFILE_25G_PRMBL_CTRL_0_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_TX_PROFILE_25G_PRMBL_CTRL_0_RESERVED0_FIELD_MASK,
    0,
    HSP_TX_PROFILE_25G_PRMBL_CTRL_0_RESERVED0_FIELD_WIDTH,
    HSP_TX_PROFILE_25G_PRMBL_CTRL_0_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_PROFILE_25G_PRMBL_CTRL_0_PRMBL_ALIGN
 ******************************************************************************/
const ru_field_rec HSP_TX_PROFILE_25G_PRMBL_CTRL_0_PRMBL_ALIGN_FIELD =
{
    "PRMBL_ALIGN",
#if RU_INCLUDE_DESC
    "msb_aligned",
    "Alignment of the preamble to the msb",
#endif
    HSP_TX_PROFILE_25G_PRMBL_CTRL_0_PRMBL_ALIGN_FIELD_MASK,
    0,
    HSP_TX_PROFILE_25G_PRMBL_CTRL_0_PRMBL_ALIGN_FIELD_WIDTH,
    HSP_TX_PROFILE_25G_PRMBL_CTRL_0_PRMBL_ALIGN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_PROFILE_25G_PRMBL_CTRL_0_PRMBL_PAT_LEN
 ******************************************************************************/
const ru_field_rec HSP_TX_PROFILE_25G_PRMBL_CTRL_0_PRMBL_PAT_LEN_FIELD =
{
    "PRMBL_PAT_LEN",
#if RU_INCLUDE_DESC
    "preamble_pattern_length",
    "Preamble pattern length (Relevant for custom pattern)",
#endif
    HSP_TX_PROFILE_25G_PRMBL_CTRL_0_PRMBL_PAT_LEN_FIELD_MASK,
    0,
    HSP_TX_PROFILE_25G_PRMBL_CTRL_0_PRMBL_PAT_LEN_FIELD_WIDTH,
    HSP_TX_PROFILE_25G_PRMBL_CTRL_0_PRMBL_PAT_LEN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_PROFILE_25G_PRMBL_CTRL_0_PRMBL_PAD_LEN
 ******************************************************************************/
const ru_field_rec HSP_TX_PROFILE_25G_PRMBL_CTRL_0_PRMBL_PAD_LEN_FIELD =
{
    "PRMBL_PAD_LEN",
#if RU_INCLUDE_DESC
    "preamble_padding_length",
    "The number of 4 zero padding bits"
    "range 0 - 15"
    "(number of padding bits 0 - 60)"
    "",
#endif
    HSP_TX_PROFILE_25G_PRMBL_CTRL_0_PRMBL_PAD_LEN_FIELD_MASK,
    0,
    HSP_TX_PROFILE_25G_PRMBL_CTRL_0_PRMBL_PAD_LEN_FIELD_WIDTH,
    HSP_TX_PROFILE_25G_PRMBL_CTRL_0_PRMBL_PAD_LEN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_PROFILE_25G_PRMBL_CTRL_0_PRMBL_PRBS_TYPE
 ******************************************************************************/
const ru_field_rec HSP_TX_PROFILE_25G_PRMBL_CTRL_0_PRMBL_PRBS_TYPE_FIELD =
{
    "PRMBL_PRBS_TYPE",
#if RU_INCLUDE_DESC
    "prbs_type",
    "PRBS Type:"
    "supported types are 7-15",
#endif
    HSP_TX_PROFILE_25G_PRMBL_CTRL_0_PRMBL_PRBS_TYPE_FIELD_MASK,
    0,
    HSP_TX_PROFILE_25G_PRMBL_CTRL_0_PRMBL_PRBS_TYPE_FIELD_WIDTH,
    HSP_TX_PROFILE_25G_PRMBL_CTRL_0_PRMBL_PRBS_TYPE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_PROFILE_25G_PRMBL_CTRL_0_PRMBL_DW_CNT
 ******************************************************************************/
const ru_field_rec HSP_TX_PROFILE_25G_PRMBL_CTRL_0_PRMBL_DW_CNT_FIELD =
{
    "PRMBL_DW_CNT",
#if RU_INCLUDE_DESC
    "preamble_dword_count",
    "The number of 64bits in the preabmble",
#endif
    HSP_TX_PROFILE_25G_PRMBL_CTRL_0_PRMBL_DW_CNT_FIELD_MASK,
    0,
    HSP_TX_PROFILE_25G_PRMBL_CTRL_0_PRMBL_DW_CNT_FIELD_WIDTH,
    HSP_TX_PROFILE_25G_PRMBL_CTRL_0_PRMBL_DW_CNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_PROFILE_25G_PRMBL_CTRL_1_PRMBL_TYPE
 ******************************************************************************/
const ru_field_rec HSP_TX_PROFILE_25G_PRMBL_CTRL_1_PRMBL_TYPE_FIELD =
{
    "PRMBL_TYPE",
#if RU_INCLUDE_DESC
    "preamble_type",
    "Preamble pattern type:"
    "custom - by configuring the pattern length,repeat and dw length."
    ""
    "PRBS",
#endif
    HSP_TX_PROFILE_25G_PRMBL_CTRL_1_PRMBL_TYPE_FIELD_MASK,
    0,
    HSP_TX_PROFILE_25G_PRMBL_CTRL_1_PRMBL_TYPE_FIELD_WIDTH,
    HSP_TX_PROFILE_25G_PRMBL_CTRL_1_PRMBL_TYPE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_PROFILE_25G_PRMBL_CTRL_1_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_TX_PROFILE_25G_PRMBL_CTRL_1_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_TX_PROFILE_25G_PRMBL_CTRL_1_RESERVED0_FIELD_MASK,
    0,
    HSP_TX_PROFILE_25G_PRMBL_CTRL_1_RESERVED0_FIELD_WIDTH,
    HSP_TX_PROFILE_25G_PRMBL_CTRL_1_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_PROFILE_25G_PRMBL_CTRL_1_PRMBL_ALIGN
 ******************************************************************************/
const ru_field_rec HSP_TX_PROFILE_25G_PRMBL_CTRL_1_PRMBL_ALIGN_FIELD =
{
    "PRMBL_ALIGN",
#if RU_INCLUDE_DESC
    "msb_aligned",
    "Alignment of the preamble to the msb",
#endif
    HSP_TX_PROFILE_25G_PRMBL_CTRL_1_PRMBL_ALIGN_FIELD_MASK,
    0,
    HSP_TX_PROFILE_25G_PRMBL_CTRL_1_PRMBL_ALIGN_FIELD_WIDTH,
    HSP_TX_PROFILE_25G_PRMBL_CTRL_1_PRMBL_ALIGN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_PROFILE_25G_PRMBL_CTRL_1_PRMBL_PAT_LEN
 ******************************************************************************/
const ru_field_rec HSP_TX_PROFILE_25G_PRMBL_CTRL_1_PRMBL_PAT_LEN_FIELD =
{
    "PRMBL_PAT_LEN",
#if RU_INCLUDE_DESC
    "preamble_pattern_length",
    "Preamble pattern length (Relevant for custom pattern)",
#endif
    HSP_TX_PROFILE_25G_PRMBL_CTRL_1_PRMBL_PAT_LEN_FIELD_MASK,
    0,
    HSP_TX_PROFILE_25G_PRMBL_CTRL_1_PRMBL_PAT_LEN_FIELD_WIDTH,
    HSP_TX_PROFILE_25G_PRMBL_CTRL_1_PRMBL_PAT_LEN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_PROFILE_25G_PRMBL_CTRL_1_PRMBL_PAD_LEN
 ******************************************************************************/
const ru_field_rec HSP_TX_PROFILE_25G_PRMBL_CTRL_1_PRMBL_PAD_LEN_FIELD =
{
    "PRMBL_PAD_LEN",
#if RU_INCLUDE_DESC
    "preamble_padding_length",
    "The number of 4 zero padding bits"
    "range 0 - 15"
    "(number of padding bits 0 - 60)"
    "",
#endif
    HSP_TX_PROFILE_25G_PRMBL_CTRL_1_PRMBL_PAD_LEN_FIELD_MASK,
    0,
    HSP_TX_PROFILE_25G_PRMBL_CTRL_1_PRMBL_PAD_LEN_FIELD_WIDTH,
    HSP_TX_PROFILE_25G_PRMBL_CTRL_1_PRMBL_PAD_LEN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_PROFILE_25G_PRMBL_CTRL_1_PRMBL_PRBS_TYPE
 ******************************************************************************/
const ru_field_rec HSP_TX_PROFILE_25G_PRMBL_CTRL_1_PRMBL_PRBS_TYPE_FIELD =
{
    "PRMBL_PRBS_TYPE",
#if RU_INCLUDE_DESC
    "prbs_type",
    "PRBS Type:"
    "supported types are 7-15",
#endif
    HSP_TX_PROFILE_25G_PRMBL_CTRL_1_PRMBL_PRBS_TYPE_FIELD_MASK,
    0,
    HSP_TX_PROFILE_25G_PRMBL_CTRL_1_PRMBL_PRBS_TYPE_FIELD_WIDTH,
    HSP_TX_PROFILE_25G_PRMBL_CTRL_1_PRMBL_PRBS_TYPE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_PROFILE_25G_PRMBL_CTRL_1_PRMBL_DW_CNT
 ******************************************************************************/
const ru_field_rec HSP_TX_PROFILE_25G_PRMBL_CTRL_1_PRMBL_DW_CNT_FIELD =
{
    "PRMBL_DW_CNT",
#if RU_INCLUDE_DESC
    "preamble_dword_count",
    "The number of 64bits in the preabmble",
#endif
    HSP_TX_PROFILE_25G_PRMBL_CTRL_1_PRMBL_DW_CNT_FIELD_MASK,
    0,
    HSP_TX_PROFILE_25G_PRMBL_CTRL_1_PRMBL_DW_CNT_FIELD_WIDTH,
    HSP_TX_PROFILE_25G_PRMBL_CTRL_1_PRMBL_DW_CNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_PROFILE_25G_PRMBL_CTRL_2_PRMBL_TYPE
 ******************************************************************************/
const ru_field_rec HSP_TX_PROFILE_25G_PRMBL_CTRL_2_PRMBL_TYPE_FIELD =
{
    "PRMBL_TYPE",
#if RU_INCLUDE_DESC
    "preamble_type",
    "Preamble pattern type:"
    "custom - by configuring the pattern length,repeat and dw length."
    ""
    "PRBS",
#endif
    HSP_TX_PROFILE_25G_PRMBL_CTRL_2_PRMBL_TYPE_FIELD_MASK,
    0,
    HSP_TX_PROFILE_25G_PRMBL_CTRL_2_PRMBL_TYPE_FIELD_WIDTH,
    HSP_TX_PROFILE_25G_PRMBL_CTRL_2_PRMBL_TYPE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_PROFILE_25G_PRMBL_CTRL_2_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_TX_PROFILE_25G_PRMBL_CTRL_2_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_TX_PROFILE_25G_PRMBL_CTRL_2_RESERVED0_FIELD_MASK,
    0,
    HSP_TX_PROFILE_25G_PRMBL_CTRL_2_RESERVED0_FIELD_WIDTH,
    HSP_TX_PROFILE_25G_PRMBL_CTRL_2_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_PROFILE_25G_PRMBL_CTRL_2_PRMBL_ALIGN
 ******************************************************************************/
const ru_field_rec HSP_TX_PROFILE_25G_PRMBL_CTRL_2_PRMBL_ALIGN_FIELD =
{
    "PRMBL_ALIGN",
#if RU_INCLUDE_DESC
    "msb_aligned",
    "Alignment of the preamble to the msb",
#endif
    HSP_TX_PROFILE_25G_PRMBL_CTRL_2_PRMBL_ALIGN_FIELD_MASK,
    0,
    HSP_TX_PROFILE_25G_PRMBL_CTRL_2_PRMBL_ALIGN_FIELD_WIDTH,
    HSP_TX_PROFILE_25G_PRMBL_CTRL_2_PRMBL_ALIGN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_PROFILE_25G_PRMBL_CTRL_2_PRMBL_PAT_LEN
 ******************************************************************************/
const ru_field_rec HSP_TX_PROFILE_25G_PRMBL_CTRL_2_PRMBL_PAT_LEN_FIELD =
{
    "PRMBL_PAT_LEN",
#if RU_INCLUDE_DESC
    "preamble_pattern_length",
    "Preamble pattern length (Relevant for custom pattern)",
#endif
    HSP_TX_PROFILE_25G_PRMBL_CTRL_2_PRMBL_PAT_LEN_FIELD_MASK,
    0,
    HSP_TX_PROFILE_25G_PRMBL_CTRL_2_PRMBL_PAT_LEN_FIELD_WIDTH,
    HSP_TX_PROFILE_25G_PRMBL_CTRL_2_PRMBL_PAT_LEN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_PROFILE_25G_PRMBL_CTRL_2_PRMBL_PAD_LEN
 ******************************************************************************/
const ru_field_rec HSP_TX_PROFILE_25G_PRMBL_CTRL_2_PRMBL_PAD_LEN_FIELD =
{
    "PRMBL_PAD_LEN",
#if RU_INCLUDE_DESC
    "preamble_padding_length",
    "The number of 4 zero padding bits"
    "range 0 - 15"
    "(number of padding bits 0 - 60)"
    "",
#endif
    HSP_TX_PROFILE_25G_PRMBL_CTRL_2_PRMBL_PAD_LEN_FIELD_MASK,
    0,
    HSP_TX_PROFILE_25G_PRMBL_CTRL_2_PRMBL_PAD_LEN_FIELD_WIDTH,
    HSP_TX_PROFILE_25G_PRMBL_CTRL_2_PRMBL_PAD_LEN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_PROFILE_25G_PRMBL_CTRL_2_PRMBL_PRBS_TYPE
 ******************************************************************************/
const ru_field_rec HSP_TX_PROFILE_25G_PRMBL_CTRL_2_PRMBL_PRBS_TYPE_FIELD =
{
    "PRMBL_PRBS_TYPE",
#if RU_INCLUDE_DESC
    "prbs_type",
    "PRBS Type:"
    "supported types are 7-15",
#endif
    HSP_TX_PROFILE_25G_PRMBL_CTRL_2_PRMBL_PRBS_TYPE_FIELD_MASK,
    0,
    HSP_TX_PROFILE_25G_PRMBL_CTRL_2_PRMBL_PRBS_TYPE_FIELD_WIDTH,
    HSP_TX_PROFILE_25G_PRMBL_CTRL_2_PRMBL_PRBS_TYPE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_PROFILE_25G_PRMBL_CTRL_2_PRMBL_DW_CNT
 ******************************************************************************/
const ru_field_rec HSP_TX_PROFILE_25G_PRMBL_CTRL_2_PRMBL_DW_CNT_FIELD =
{
    "PRMBL_DW_CNT",
#if RU_INCLUDE_DESC
    "preamble_dword_count",
    "The number of 64bits in the preabmble",
#endif
    HSP_TX_PROFILE_25G_PRMBL_CTRL_2_PRMBL_DW_CNT_FIELD_MASK,
    0,
    HSP_TX_PROFILE_25G_PRMBL_CTRL_2_PRMBL_DW_CNT_FIELD_WIDTH,
    HSP_TX_PROFILE_25G_PRMBL_CTRL_2_PRMBL_DW_CNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_PROFILE_25G_PRMBL_CTRL_3_PRMBL_TYPE
 ******************************************************************************/
const ru_field_rec HSP_TX_PROFILE_25G_PRMBL_CTRL_3_PRMBL_TYPE_FIELD =
{
    "PRMBL_TYPE",
#if RU_INCLUDE_DESC
    "preamble_type",
    "Preamble pattern type:"
    "custom - by configuring the pattern length,repeat and dw length."
    ""
    "PRBS",
#endif
    HSP_TX_PROFILE_25G_PRMBL_CTRL_3_PRMBL_TYPE_FIELD_MASK,
    0,
    HSP_TX_PROFILE_25G_PRMBL_CTRL_3_PRMBL_TYPE_FIELD_WIDTH,
    HSP_TX_PROFILE_25G_PRMBL_CTRL_3_PRMBL_TYPE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_PROFILE_25G_PRMBL_CTRL_3_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_TX_PROFILE_25G_PRMBL_CTRL_3_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_TX_PROFILE_25G_PRMBL_CTRL_3_RESERVED0_FIELD_MASK,
    0,
    HSP_TX_PROFILE_25G_PRMBL_CTRL_3_RESERVED0_FIELD_WIDTH,
    HSP_TX_PROFILE_25G_PRMBL_CTRL_3_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_PROFILE_25G_PRMBL_CTRL_3_PRMBL_ALIGN
 ******************************************************************************/
const ru_field_rec HSP_TX_PROFILE_25G_PRMBL_CTRL_3_PRMBL_ALIGN_FIELD =
{
    "PRMBL_ALIGN",
#if RU_INCLUDE_DESC
    "msb_aligned",
    "Alignment of the preamble to the msb",
#endif
    HSP_TX_PROFILE_25G_PRMBL_CTRL_3_PRMBL_ALIGN_FIELD_MASK,
    0,
    HSP_TX_PROFILE_25G_PRMBL_CTRL_3_PRMBL_ALIGN_FIELD_WIDTH,
    HSP_TX_PROFILE_25G_PRMBL_CTRL_3_PRMBL_ALIGN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_PROFILE_25G_PRMBL_CTRL_3_PRMBL_PAT_LEN
 ******************************************************************************/
const ru_field_rec HSP_TX_PROFILE_25G_PRMBL_CTRL_3_PRMBL_PAT_LEN_FIELD =
{
    "PRMBL_PAT_LEN",
#if RU_INCLUDE_DESC
    "preamble_pattern_length",
    "Preamble pattern length (Relevant for custom pattern)",
#endif
    HSP_TX_PROFILE_25G_PRMBL_CTRL_3_PRMBL_PAT_LEN_FIELD_MASK,
    0,
    HSP_TX_PROFILE_25G_PRMBL_CTRL_3_PRMBL_PAT_LEN_FIELD_WIDTH,
    HSP_TX_PROFILE_25G_PRMBL_CTRL_3_PRMBL_PAT_LEN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_PROFILE_25G_PRMBL_CTRL_3_PRMBL_PAD_LEN
 ******************************************************************************/
const ru_field_rec HSP_TX_PROFILE_25G_PRMBL_CTRL_3_PRMBL_PAD_LEN_FIELD =
{
    "PRMBL_PAD_LEN",
#if RU_INCLUDE_DESC
    "preamble_padding_length",
    "The number of 4 zero padding bits"
    "range 0 - 15"
    "(number of padding bits 0 - 60)"
    "",
#endif
    HSP_TX_PROFILE_25G_PRMBL_CTRL_3_PRMBL_PAD_LEN_FIELD_MASK,
    0,
    HSP_TX_PROFILE_25G_PRMBL_CTRL_3_PRMBL_PAD_LEN_FIELD_WIDTH,
    HSP_TX_PROFILE_25G_PRMBL_CTRL_3_PRMBL_PAD_LEN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_PROFILE_25G_PRMBL_CTRL_3_PRMBL_PRBS_TYPE
 ******************************************************************************/
const ru_field_rec HSP_TX_PROFILE_25G_PRMBL_CTRL_3_PRMBL_PRBS_TYPE_FIELD =
{
    "PRMBL_PRBS_TYPE",
#if RU_INCLUDE_DESC
    "prbs_type",
    "PRBS Type:"
    "supported types are 7-15",
#endif
    HSP_TX_PROFILE_25G_PRMBL_CTRL_3_PRMBL_PRBS_TYPE_FIELD_MASK,
    0,
    HSP_TX_PROFILE_25G_PRMBL_CTRL_3_PRMBL_PRBS_TYPE_FIELD_WIDTH,
    HSP_TX_PROFILE_25G_PRMBL_CTRL_3_PRMBL_PRBS_TYPE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_PROFILE_25G_PRMBL_CTRL_3_PRMBL_DW_CNT
 ******************************************************************************/
const ru_field_rec HSP_TX_PROFILE_25G_PRMBL_CTRL_3_PRMBL_DW_CNT_FIELD =
{
    "PRMBL_DW_CNT",
#if RU_INCLUDE_DESC
    "preamble_dword_count",
    "The number of 64bits in the preabmble",
#endif
    HSP_TX_PROFILE_25G_PRMBL_CTRL_3_PRMBL_DW_CNT_FIELD_MASK,
    0,
    HSP_TX_PROFILE_25G_PRMBL_CTRL_3_PRMBL_DW_CNT_FIELD_WIDTH,
    HSP_TX_PROFILE_25G_PRMBL_CTRL_3_PRMBL_DW_CNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_PROFILE_25G_DELIMITER_CTRL_0_DELIMITER_LEN
 ******************************************************************************/
const ru_field_rec HSP_TX_PROFILE_25G_DELIMITER_CTRL_0_DELIMITER_LEN_FIELD =
{
    "DELIMITER_LEN",
#if RU_INCLUDE_DESC
    "delimiter_length",
    "Delimiter length in 32-bit words; two-bit integer, range 0..2.",
#endif
    HSP_TX_PROFILE_25G_DELIMITER_CTRL_0_DELIMITER_LEN_FIELD_MASK,
    0,
    HSP_TX_PROFILE_25G_DELIMITER_CTRL_0_DELIMITER_LEN_FIELD_WIDTH,
    HSP_TX_PROFILE_25G_DELIMITER_CTRL_0_DELIMITER_LEN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_PROFILE_25G_DELIMITER_CTRL_0_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_TX_PROFILE_25G_DELIMITER_CTRL_0_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_TX_PROFILE_25G_DELIMITER_CTRL_0_RESERVED0_FIELD_MASK,
    0,
    HSP_TX_PROFILE_25G_DELIMITER_CTRL_0_RESERVED0_FIELD_WIDTH,
    HSP_TX_PROFILE_25G_DELIMITER_CTRL_0_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_PROFILE_25G_DELIMITER_CTRL_1_DELIMITER_LEN
 ******************************************************************************/
const ru_field_rec HSP_TX_PROFILE_25G_DELIMITER_CTRL_1_DELIMITER_LEN_FIELD =
{
    "DELIMITER_LEN",
#if RU_INCLUDE_DESC
    "delimiter_length",
    "Delimiter length in 32-bit words; two-bit integer, range 0..2.",
#endif
    HSP_TX_PROFILE_25G_DELIMITER_CTRL_1_DELIMITER_LEN_FIELD_MASK,
    0,
    HSP_TX_PROFILE_25G_DELIMITER_CTRL_1_DELIMITER_LEN_FIELD_WIDTH,
    HSP_TX_PROFILE_25G_DELIMITER_CTRL_1_DELIMITER_LEN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_PROFILE_25G_DELIMITER_CTRL_1_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_TX_PROFILE_25G_DELIMITER_CTRL_1_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_TX_PROFILE_25G_DELIMITER_CTRL_1_RESERVED0_FIELD_MASK,
    0,
    HSP_TX_PROFILE_25G_DELIMITER_CTRL_1_RESERVED0_FIELD_WIDTH,
    HSP_TX_PROFILE_25G_DELIMITER_CTRL_1_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_PROFILE_25G_DELIMITER_CTRL_2_DELIMITER_LEN
 ******************************************************************************/
const ru_field_rec HSP_TX_PROFILE_25G_DELIMITER_CTRL_2_DELIMITER_LEN_FIELD =
{
    "DELIMITER_LEN",
#if RU_INCLUDE_DESC
    "delimiter_length",
    "Delimiter length in 32-bit words; two-bit integer, range 0..2.",
#endif
    HSP_TX_PROFILE_25G_DELIMITER_CTRL_2_DELIMITER_LEN_FIELD_MASK,
    0,
    HSP_TX_PROFILE_25G_DELIMITER_CTRL_2_DELIMITER_LEN_FIELD_WIDTH,
    HSP_TX_PROFILE_25G_DELIMITER_CTRL_2_DELIMITER_LEN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_PROFILE_25G_DELIMITER_CTRL_2_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_TX_PROFILE_25G_DELIMITER_CTRL_2_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_TX_PROFILE_25G_DELIMITER_CTRL_2_RESERVED0_FIELD_MASK,
    0,
    HSP_TX_PROFILE_25G_DELIMITER_CTRL_2_RESERVED0_FIELD_WIDTH,
    HSP_TX_PROFILE_25G_DELIMITER_CTRL_2_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_PROFILE_25G_DELIMITER_CTRL_3_DELIMITER_LEN
 ******************************************************************************/
const ru_field_rec HSP_TX_PROFILE_25G_DELIMITER_CTRL_3_DELIMITER_LEN_FIELD =
{
    "DELIMITER_LEN",
#if RU_INCLUDE_DESC
    "delimiter_length",
    "Delimiter length in 32-bit words; two-bit integer, range 0..2.",
#endif
    HSP_TX_PROFILE_25G_DELIMITER_CTRL_3_DELIMITER_LEN_FIELD_MASK,
    0,
    HSP_TX_PROFILE_25G_DELIMITER_CTRL_3_DELIMITER_LEN_FIELD_WIDTH,
    HSP_TX_PROFILE_25G_DELIMITER_CTRL_3_DELIMITER_LEN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_PROFILE_25G_DELIMITER_CTRL_3_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_TX_PROFILE_25G_DELIMITER_CTRL_3_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_TX_PROFILE_25G_DELIMITER_CTRL_3_RESERVED0_FIELD_MASK,
    0,
    HSP_TX_PROFILE_25G_DELIMITER_CTRL_3_RESERVED0_FIELD_WIDTH,
    HSP_TX_PROFILE_25G_DELIMITER_CTRL_3_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_0_PRMBL_PRBS_SEED
 ******************************************************************************/
const ru_field_rec HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_0_PRMBL_PRBS_SEED_FIELD =
{
    "PRMBL_PRBS_SEED",
#if RU_INCLUDE_DESC
    "preamble_prbs_seed",
    "seed for generation of HSP Preambles PRBS",
#endif
    HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_0_PRMBL_PRBS_SEED_FIELD_MASK,
    0,
    HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_0_PRMBL_PRBS_SEED_FIELD_WIDTH,
    HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_0_PRMBL_PRBS_SEED_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_0_PRMBL_PRBS_GLD_SEED
 ******************************************************************************/
const ru_field_rec HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_0_PRMBL_PRBS_GLD_SEED_FIELD =
{
    "PRMBL_PRBS_GLD_SEED",
#if RU_INCLUDE_DESC
    "use_golden_prbs_seed",
    "When setting this bit, Golden seed will be used.",
#endif
    HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_0_PRMBL_PRBS_GLD_SEED_FIELD_MASK,
    0,
    HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_0_PRMBL_PRBS_GLD_SEED_FIELD_WIDTH,
    HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_0_PRMBL_PRBS_GLD_SEED_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_0_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_0_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_0_RESERVED0_FIELD_MASK,
    0,
    HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_0_RESERVED0_FIELD_WIDTH,
    HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_0_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_1_PRMBL_PRBS_SEED
 ******************************************************************************/
const ru_field_rec HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_1_PRMBL_PRBS_SEED_FIELD =
{
    "PRMBL_PRBS_SEED",
#if RU_INCLUDE_DESC
    "preamble_prbs_seed",
    "seed for generation of HSP Preambles PRBS",
#endif
    HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_1_PRMBL_PRBS_SEED_FIELD_MASK,
    0,
    HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_1_PRMBL_PRBS_SEED_FIELD_WIDTH,
    HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_1_PRMBL_PRBS_SEED_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_1_PRMBL_PRBS_GLD_SEED
 ******************************************************************************/
const ru_field_rec HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_1_PRMBL_PRBS_GLD_SEED_FIELD =
{
    "PRMBL_PRBS_GLD_SEED",
#if RU_INCLUDE_DESC
    "use_golden_prbs_seed",
    "When setting this bit, Golden seed will be used.",
#endif
    HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_1_PRMBL_PRBS_GLD_SEED_FIELD_MASK,
    0,
    HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_1_PRMBL_PRBS_GLD_SEED_FIELD_WIDTH,
    HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_1_PRMBL_PRBS_GLD_SEED_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_1_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_1_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_1_RESERVED0_FIELD_MASK,
    0,
    HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_1_RESERVED0_FIELD_WIDTH,
    HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_1_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_2_PRMBL_PRBS_SEED
 ******************************************************************************/
const ru_field_rec HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_2_PRMBL_PRBS_SEED_FIELD =
{
    "PRMBL_PRBS_SEED",
#if RU_INCLUDE_DESC
    "preamble_prbs_seed",
    "seed for generation of HSP Preambles PRBS",
#endif
    HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_2_PRMBL_PRBS_SEED_FIELD_MASK,
    0,
    HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_2_PRMBL_PRBS_SEED_FIELD_WIDTH,
    HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_2_PRMBL_PRBS_SEED_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_2_PRMBL_PRBS_GLD_SEED
 ******************************************************************************/
const ru_field_rec HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_2_PRMBL_PRBS_GLD_SEED_FIELD =
{
    "PRMBL_PRBS_GLD_SEED",
#if RU_INCLUDE_DESC
    "use_golden_prbs_seed",
    "When setting this bit, Golden seed will be used.",
#endif
    HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_2_PRMBL_PRBS_GLD_SEED_FIELD_MASK,
    0,
    HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_2_PRMBL_PRBS_GLD_SEED_FIELD_WIDTH,
    HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_2_PRMBL_PRBS_GLD_SEED_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_2_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_2_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_2_RESERVED0_FIELD_MASK,
    0,
    HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_2_RESERVED0_FIELD_WIDTH,
    HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_2_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_3_PRMBL_PRBS_SEED
 ******************************************************************************/
const ru_field_rec HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_3_PRMBL_PRBS_SEED_FIELD =
{
    "PRMBL_PRBS_SEED",
#if RU_INCLUDE_DESC
    "preamble_prbs_seed",
    "seed for generation of HSP Preambles PRBS",
#endif
    HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_3_PRMBL_PRBS_SEED_FIELD_MASK,
    0,
    HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_3_PRMBL_PRBS_SEED_FIELD_WIDTH,
    HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_3_PRMBL_PRBS_SEED_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_3_PRMBL_PRBS_GLD_SEED
 ******************************************************************************/
const ru_field_rec HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_3_PRMBL_PRBS_GLD_SEED_FIELD =
{
    "PRMBL_PRBS_GLD_SEED",
#if RU_INCLUDE_DESC
    "use_golden_prbs_seed",
    "When setting this bit, Golden seed will be used.",
#endif
    HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_3_PRMBL_PRBS_GLD_SEED_FIELD_MASK,
    0,
    HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_3_PRMBL_PRBS_GLD_SEED_FIELD_WIDTH,
    HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_3_PRMBL_PRBS_GLD_SEED_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_3_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_3_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_3_RESERVED0_FIELD_MASK,
    0,
    HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_3_RESERVED0_FIELD_WIDTH,
    HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_3_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

#endif /* RU_INCLUDE_FIELD_DB */

/******************************************************************************
 * Register: HSP_TX_PROFILE_25G_PROFILE_CTRL
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_PROFILE_25G_PROFILE_CTRL_FIELDS[] =
{
    &HSP_TX_PROFILE_25G_PROFILE_CTRL_DELIMITER_LEN_FIELD,
    &HSP_TX_PROFILE_25G_PROFILE_CTRL_PREAMBLE_LEN_FIELD,
    &HSP_TX_PROFILE_25G_PROFILE_CTRL_N_PSBU_FIELD,
    &HSP_TX_PROFILE_25G_PROFILE_CTRL_RESERVED0_FIELD,
    &HSP_TX_PROFILE_25G_PROFILE_CTRL_FEC_IND_FIELD,
    &HSP_TX_PROFILE_25G_PROFILE_CTRL_PREAMBLE_TOTAL_LEN_FIELD,
    &HSP_TX_PROFILE_25G_PROFILE_CTRL_RESERVED1_FIELD,
    &HSP_TX_PROFILE_25G_PROFILE_CTRL_PROF_EN_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_PROFILE_25G_PROFILE_CTRL_REG = 
{
    "PROFILE_CTRL",
#if RU_INCLUDE_DESC
    "CONTROLS Register",
    "control fields of the profile"
    "fec_en, delimiter_lenght, preamble_length and preamble_repeat_count.",
#endif
    HSP_TX_PROFILE_25G_PROFILE_CTRL_REG_OFFSET,
    HSP_TX_PROFILE_25G_PROFILE_CTRL_REG_RAM_CNT,
    128,
    175,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    8,
    HSP_TX_PROFILE_25G_PROFILE_CTRL_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_PROFILE_25G_PREAMBLE_0
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_PROFILE_25G_PREAMBLE_0_FIELDS[] =
{
    &HSP_TX_PROFILE_25G_PREAMBLE_0_VALUE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_PROFILE_25G_PREAMBLE_0_REG = 
{
    "PREAMBLE_0",
#if RU_INCLUDE_DESC
    "PREAMBLE %i Register",
    "A register array of 8 registers."
    "Each two registers together holds 8 bytes of the preamble per PSBU."
    "The first register of the two (smaller address) holds the most significant bytes of the preamble."
    "",
#endif
    HSP_TX_PROFILE_25G_PREAMBLE_0_REG_OFFSET,
    HSP_TX_PROFILE_25G_PREAMBLE_0_REG_RAM_CNT,
    128,
    176,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_TX_PROFILE_25G_PREAMBLE_0_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_PROFILE_25G_PREAMBLE_1
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_PROFILE_25G_PREAMBLE_1_FIELDS[] =
{
    &HSP_TX_PROFILE_25G_PREAMBLE_1_VALUE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_PROFILE_25G_PREAMBLE_1_REG = 
{
    "PREAMBLE_1",
#if RU_INCLUDE_DESC
    "PREAMBLE %i Register",
    "A register array of 8 registers."
    "Each two registers together holds 8 bytes of the preamble per PSBU."
    "The first register of the two (smaller address) holds the most significant bytes of the preamble."
    "",
#endif
    HSP_TX_PROFILE_25G_PREAMBLE_1_REG_OFFSET,
    HSP_TX_PROFILE_25G_PREAMBLE_1_REG_RAM_CNT,
    128,
    177,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_TX_PROFILE_25G_PREAMBLE_1_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_PROFILE_25G_PREAMBLE_2
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_PROFILE_25G_PREAMBLE_2_FIELDS[] =
{
    &HSP_TX_PROFILE_25G_PREAMBLE_2_VALUE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_PROFILE_25G_PREAMBLE_2_REG = 
{
    "PREAMBLE_2",
#if RU_INCLUDE_DESC
    "PREAMBLE %i Register",
    "A register array of 8 registers."
    "Each two registers together holds 8 bytes of the preamble per PSBU."
    "The first register of the two (smaller address) holds the most significant bytes of the preamble."
    "",
#endif
    HSP_TX_PROFILE_25G_PREAMBLE_2_REG_OFFSET,
    HSP_TX_PROFILE_25G_PREAMBLE_2_REG_RAM_CNT,
    128,
    178,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_TX_PROFILE_25G_PREAMBLE_2_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_PROFILE_25G_PREAMBLE_3
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_PROFILE_25G_PREAMBLE_3_FIELDS[] =
{
    &HSP_TX_PROFILE_25G_PREAMBLE_3_VALUE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_PROFILE_25G_PREAMBLE_3_REG = 
{
    "PREAMBLE_3",
#if RU_INCLUDE_DESC
    "PREAMBLE %i Register",
    "A register array of 8 registers."
    "Each two registers together holds 8 bytes of the preamble per PSBU."
    "The first register of the two (smaller address) holds the most significant bytes of the preamble."
    "",
#endif
    HSP_TX_PROFILE_25G_PREAMBLE_3_REG_OFFSET,
    HSP_TX_PROFILE_25G_PREAMBLE_3_REG_RAM_CNT,
    128,
    179,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_TX_PROFILE_25G_PREAMBLE_3_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_PROFILE_25G_PREAMBLE_4
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_PROFILE_25G_PREAMBLE_4_FIELDS[] =
{
    &HSP_TX_PROFILE_25G_PREAMBLE_4_VALUE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_PROFILE_25G_PREAMBLE_4_REG = 
{
    "PREAMBLE_4",
#if RU_INCLUDE_DESC
    "PREAMBLE %i Register",
    "A register array of 8 registers."
    "Each two registers together holds 8 bytes of the preamble per PSBU."
    "The first register of the two (smaller address) holds the most significant bytes of the preamble."
    "",
#endif
    HSP_TX_PROFILE_25G_PREAMBLE_4_REG_OFFSET,
    HSP_TX_PROFILE_25G_PREAMBLE_4_REG_RAM_CNT,
    128,
    180,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_TX_PROFILE_25G_PREAMBLE_4_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_PROFILE_25G_PREAMBLE_5
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_PROFILE_25G_PREAMBLE_5_FIELDS[] =
{
    &HSP_TX_PROFILE_25G_PREAMBLE_5_VALUE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_PROFILE_25G_PREAMBLE_5_REG = 
{
    "PREAMBLE_5",
#if RU_INCLUDE_DESC
    "PREAMBLE %i Register",
    "A register array of 8 registers."
    "Each two registers together holds 8 bytes of the preamble per PSBU."
    "The first register of the two (smaller address) holds the most significant bytes of the preamble."
    "",
#endif
    HSP_TX_PROFILE_25G_PREAMBLE_5_REG_OFFSET,
    HSP_TX_PROFILE_25G_PREAMBLE_5_REG_RAM_CNT,
    128,
    181,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_TX_PROFILE_25G_PREAMBLE_5_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_PROFILE_25G_PREAMBLE_6
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_PROFILE_25G_PREAMBLE_6_FIELDS[] =
{
    &HSP_TX_PROFILE_25G_PREAMBLE_6_VALUE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_PROFILE_25G_PREAMBLE_6_REG = 
{
    "PREAMBLE_6",
#if RU_INCLUDE_DESC
    "PREAMBLE %i Register",
    "A register array of 8 registers."
    "Each two registers together holds 8 bytes of the preamble per PSBU."
    "The first register of the two (smaller address) holds the most significant bytes of the preamble."
    "",
#endif
    HSP_TX_PROFILE_25G_PREAMBLE_6_REG_OFFSET,
    HSP_TX_PROFILE_25G_PREAMBLE_6_REG_RAM_CNT,
    128,
    182,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_TX_PROFILE_25G_PREAMBLE_6_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_PROFILE_25G_PREAMBLE_7
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_PROFILE_25G_PREAMBLE_7_FIELDS[] =
{
    &HSP_TX_PROFILE_25G_PREAMBLE_7_VALUE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_PROFILE_25G_PREAMBLE_7_REG = 
{
    "PREAMBLE_7",
#if RU_INCLUDE_DESC
    "PREAMBLE %i Register",
    "A register array of 8 registers."
    "Each two registers together holds 8 bytes of the preamble per PSBU."
    "The first register of the two (smaller address) holds the most significant bytes of the preamble."
    "",
#endif
    HSP_TX_PROFILE_25G_PREAMBLE_7_REG_OFFSET,
    HSP_TX_PROFILE_25G_PREAMBLE_7_REG_RAM_CNT,
    128,
    183,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_TX_PROFILE_25G_PREAMBLE_7_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_PROFILE_25G_DELIMITER_0
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_PROFILE_25G_DELIMITER_0_FIELDS[] =
{
    &HSP_TX_PROFILE_25G_DELIMITER_0_VALUE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_PROFILE_25G_DELIMITER_0_REG = 
{
    "DELIMITER_0",
#if RU_INCLUDE_DESC
    "DELIMITER %i Register",
    "A register array of 8 registers, 2 registers for each PSBU."
    "Each two registers together holds 8 bytes of the delimiter."
    "The first register (smaller address) holds the delimiters most significant bytes."
    "Address offset  | delimiterReg"
    "----------------|---------------"
    "0         | D7_D6_D5_D4"
    "----------------|---------------"
    "1         | D3_D2_D1_D0"
    "----------------|---------------"
    ""
    "Output to the PON"
    "First byte --------------> Last byte"
    "D7,D6,D5,D4,D3,D2,D1,D0   (if dlmg_delimiter_length=8)"
    "D3,D2,D1,D0               (if dlmg_delimiter_length=4)"
    ""
    "If the requested delimiter length is 0,1,2,3,5,6,7 then SW will write the end of the Preamble bytes into the delimiter registers in order to complete it to 4/8 bytes."
    "",
#endif
    HSP_TX_PROFILE_25G_DELIMITER_0_REG_OFFSET,
    HSP_TX_PROFILE_25G_DELIMITER_0_REG_RAM_CNT,
    128,
    184,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_TX_PROFILE_25G_DELIMITER_0_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_PROFILE_25G_DELIMITER_1
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_PROFILE_25G_DELIMITER_1_FIELDS[] =
{
    &HSP_TX_PROFILE_25G_DELIMITER_1_VALUE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_PROFILE_25G_DELIMITER_1_REG = 
{
    "DELIMITER_1",
#if RU_INCLUDE_DESC
    "DELIMITER %i Register",
    "A register array of 8 registers, 2 registers for each PSBU."
    "Each two registers together holds 8 bytes of the delimiter."
    "The first register (smaller address) holds the delimiters most significant bytes."
    "Address offset  | delimiterReg"
    "----------------|---------------"
    "0         | D7_D6_D5_D4"
    "----------------|---------------"
    "1         | D3_D2_D1_D0"
    "----------------|---------------"
    ""
    "Output to the PON"
    "First byte --------------> Last byte"
    "D7,D6,D5,D4,D3,D2,D1,D0   (if dlmg_delimiter_length=8)"
    "D3,D2,D1,D0               (if dlmg_delimiter_length=4)"
    ""
    "If the requested delimiter length is 0,1,2,3,5,6,7 then SW will write the end of the Preamble bytes into the delimiter registers in order to complete it to 4/8 bytes."
    "",
#endif
    HSP_TX_PROFILE_25G_DELIMITER_1_REG_OFFSET,
    HSP_TX_PROFILE_25G_DELIMITER_1_REG_RAM_CNT,
    128,
    185,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_TX_PROFILE_25G_DELIMITER_1_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_PROFILE_25G_DELIMITER_2
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_PROFILE_25G_DELIMITER_2_FIELDS[] =
{
    &HSP_TX_PROFILE_25G_DELIMITER_2_VALUE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_PROFILE_25G_DELIMITER_2_REG = 
{
    "DELIMITER_2",
#if RU_INCLUDE_DESC
    "DELIMITER %i Register",
    "A register array of 8 registers, 2 registers for each PSBU."
    "Each two registers together holds 8 bytes of the delimiter."
    "The first register (smaller address) holds the delimiters most significant bytes."
    "Address offset  | delimiterReg"
    "----------------|---------------"
    "0         | D7_D6_D5_D4"
    "----------------|---------------"
    "1         | D3_D2_D1_D0"
    "----------------|---------------"
    ""
    "Output to the PON"
    "First byte --------------> Last byte"
    "D7,D6,D5,D4,D3,D2,D1,D0   (if dlmg_delimiter_length=8)"
    "D3,D2,D1,D0               (if dlmg_delimiter_length=4)"
    ""
    "If the requested delimiter length is 0,1,2,3,5,6,7 then SW will write the end of the Preamble bytes into the delimiter registers in order to complete it to 4/8 bytes."
    "",
#endif
    HSP_TX_PROFILE_25G_DELIMITER_2_REG_OFFSET,
    HSP_TX_PROFILE_25G_DELIMITER_2_REG_RAM_CNT,
    128,
    186,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_TX_PROFILE_25G_DELIMITER_2_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_PROFILE_25G_DELIMITER_3
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_PROFILE_25G_DELIMITER_3_FIELDS[] =
{
    &HSP_TX_PROFILE_25G_DELIMITER_3_VALUE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_PROFILE_25G_DELIMITER_3_REG = 
{
    "DELIMITER_3",
#if RU_INCLUDE_DESC
    "DELIMITER %i Register",
    "A register array of 8 registers, 2 registers for each PSBU."
    "Each two registers together holds 8 bytes of the delimiter."
    "The first register (smaller address) holds the delimiters most significant bytes."
    "Address offset  | delimiterReg"
    "----------------|---------------"
    "0         | D7_D6_D5_D4"
    "----------------|---------------"
    "1         | D3_D2_D1_D0"
    "----------------|---------------"
    ""
    "Output to the PON"
    "First byte --------------> Last byte"
    "D7,D6,D5,D4,D3,D2,D1,D0   (if dlmg_delimiter_length=8)"
    "D3,D2,D1,D0               (if dlmg_delimiter_length=4)"
    ""
    "If the requested delimiter length is 0,1,2,3,5,6,7 then SW will write the end of the Preamble bytes into the delimiter registers in order to complete it to 4/8 bytes."
    "",
#endif
    HSP_TX_PROFILE_25G_DELIMITER_3_REG_OFFSET,
    HSP_TX_PROFILE_25G_DELIMITER_3_REG_RAM_CNT,
    128,
    187,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_TX_PROFILE_25G_DELIMITER_3_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_PROFILE_25G_DELIMITER_4
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_PROFILE_25G_DELIMITER_4_FIELDS[] =
{
    &HSP_TX_PROFILE_25G_DELIMITER_4_VALUE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_PROFILE_25G_DELIMITER_4_REG = 
{
    "DELIMITER_4",
#if RU_INCLUDE_DESC
    "DELIMITER %i Register",
    "A register array of 8 registers, 2 registers for each PSBU."
    "Each two registers together holds 8 bytes of the delimiter."
    "The first register (smaller address) holds the delimiters most significant bytes."
    "Address offset  | delimiterReg"
    "----------------|---------------"
    "0         | D7_D6_D5_D4"
    "----------------|---------------"
    "1         | D3_D2_D1_D0"
    "----------------|---------------"
    ""
    "Output to the PON"
    "First byte --------------> Last byte"
    "D7,D6,D5,D4,D3,D2,D1,D0   (if dlmg_delimiter_length=8)"
    "D3,D2,D1,D0               (if dlmg_delimiter_length=4)"
    ""
    "If the requested delimiter length is 0,1,2,3,5,6,7 then SW will write the end of the Preamble bytes into the delimiter registers in order to complete it to 4/8 bytes."
    "",
#endif
    HSP_TX_PROFILE_25G_DELIMITER_4_REG_OFFSET,
    HSP_TX_PROFILE_25G_DELIMITER_4_REG_RAM_CNT,
    128,
    188,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_TX_PROFILE_25G_DELIMITER_4_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_PROFILE_25G_DELIMITER_5
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_PROFILE_25G_DELIMITER_5_FIELDS[] =
{
    &HSP_TX_PROFILE_25G_DELIMITER_5_VALUE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_PROFILE_25G_DELIMITER_5_REG = 
{
    "DELIMITER_5",
#if RU_INCLUDE_DESC
    "DELIMITER %i Register",
    "A register array of 8 registers, 2 registers for each PSBU."
    "Each two registers together holds 8 bytes of the delimiter."
    "The first register (smaller address) holds the delimiters most significant bytes."
    "Address offset  | delimiterReg"
    "----------------|---------------"
    "0         | D7_D6_D5_D4"
    "----------------|---------------"
    "1         | D3_D2_D1_D0"
    "----------------|---------------"
    ""
    "Output to the PON"
    "First byte --------------> Last byte"
    "D7,D6,D5,D4,D3,D2,D1,D0   (if dlmg_delimiter_length=8)"
    "D3,D2,D1,D0               (if dlmg_delimiter_length=4)"
    ""
    "If the requested delimiter length is 0,1,2,3,5,6,7 then SW will write the end of the Preamble bytes into the delimiter registers in order to complete it to 4/8 bytes."
    "",
#endif
    HSP_TX_PROFILE_25G_DELIMITER_5_REG_OFFSET,
    HSP_TX_PROFILE_25G_DELIMITER_5_REG_RAM_CNT,
    128,
    189,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_TX_PROFILE_25G_DELIMITER_5_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_PROFILE_25G_DELIMITER_6
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_PROFILE_25G_DELIMITER_6_FIELDS[] =
{
    &HSP_TX_PROFILE_25G_DELIMITER_6_VALUE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_PROFILE_25G_DELIMITER_6_REG = 
{
    "DELIMITER_6",
#if RU_INCLUDE_DESC
    "DELIMITER %i Register",
    "A register array of 8 registers, 2 registers for each PSBU."
    "Each two registers together holds 8 bytes of the delimiter."
    "The first register (smaller address) holds the delimiters most significant bytes."
    "Address offset  | delimiterReg"
    "----------------|---------------"
    "0         | D7_D6_D5_D4"
    "----------------|---------------"
    "1         | D3_D2_D1_D0"
    "----------------|---------------"
    ""
    "Output to the PON"
    "First byte --------------> Last byte"
    "D7,D6,D5,D4,D3,D2,D1,D0   (if dlmg_delimiter_length=8)"
    "D3,D2,D1,D0               (if dlmg_delimiter_length=4)"
    ""
    "If the requested delimiter length is 0,1,2,3,5,6,7 then SW will write the end of the Preamble bytes into the delimiter registers in order to complete it to 4/8 bytes."
    "",
#endif
    HSP_TX_PROFILE_25G_DELIMITER_6_REG_OFFSET,
    HSP_TX_PROFILE_25G_DELIMITER_6_REG_RAM_CNT,
    128,
    190,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_TX_PROFILE_25G_DELIMITER_6_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_PROFILE_25G_DELIMITER_7
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_PROFILE_25G_DELIMITER_7_FIELDS[] =
{
    &HSP_TX_PROFILE_25G_DELIMITER_7_VALUE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_PROFILE_25G_DELIMITER_7_REG = 
{
    "DELIMITER_7",
#if RU_INCLUDE_DESC
    "DELIMITER %i Register",
    "A register array of 8 registers, 2 registers for each PSBU."
    "Each two registers together holds 8 bytes of the delimiter."
    "The first register (smaller address) holds the delimiters most significant bytes."
    "Address offset  | delimiterReg"
    "----------------|---------------"
    "0         | D7_D6_D5_D4"
    "----------------|---------------"
    "1         | D3_D2_D1_D0"
    "----------------|---------------"
    ""
    "Output to the PON"
    "First byte --------------> Last byte"
    "D7,D6,D5,D4,D3,D2,D1,D0   (if dlmg_delimiter_length=8)"
    "D3,D2,D1,D0               (if dlmg_delimiter_length=4)"
    ""
    "If the requested delimiter length is 0,1,2,3,5,6,7 then SW will write the end of the Preamble bytes into the delimiter registers in order to complete it to 4/8 bytes."
    "",
#endif
    HSP_TX_PROFILE_25G_DELIMITER_7_REG_OFFSET,
    HSP_TX_PROFILE_25G_DELIMITER_7_REG_RAM_CNT,
    128,
    191,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_TX_PROFILE_25G_DELIMITER_7_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_PROFILE_25G_PRMBL_CTRL_0
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_PROFILE_25G_PRMBL_CTRL_0_FIELDS[] =
{
    &HSP_TX_PROFILE_25G_PRMBL_CTRL_0_PRMBL_TYPE_FIELD,
    &HSP_TX_PROFILE_25G_PRMBL_CTRL_0_RESERVED0_FIELD,
    &HSP_TX_PROFILE_25G_PRMBL_CTRL_0_PRMBL_ALIGN_FIELD,
    &HSP_TX_PROFILE_25G_PRMBL_CTRL_0_PRMBL_PAT_LEN_FIELD,
    &HSP_TX_PROFILE_25G_PRMBL_CTRL_0_PRMBL_PAD_LEN_FIELD,
    &HSP_TX_PROFILE_25G_PRMBL_CTRL_0_PRMBL_PRBS_TYPE_FIELD,
    &HSP_TX_PROFILE_25G_PRMBL_CTRL_0_PRMBL_DW_CNT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_PROFILE_25G_PRMBL_CTRL_0_REG = 
{
    "PRMBL_CTRL_0",
#if RU_INCLUDE_DESC
    "HSP_PREAMBLE_CONTROLS %i Register",
    "Control fields of the HSP Preamble for this profile"
    "There is one such register per PSBu segment (up to 4 PSBu segments)"
    "First register controls the PSBu before the XGTC burst starts."
    "Examples:"
    "4 PSBUs -"
    "first TX {PSBU according to register offset+0xc}, {PSBU according to register offset+0x8}, {PSBU according to register offset+0x4}, {PSBU according to register offset+0}, {XGTC header}."
    "2 PSBUs -"
    "first TX  {PSBU according to register offset+0x4}, {PSBU according to register Offset+0}, {XGTC header}.",
#endif
    HSP_TX_PROFILE_25G_PRMBL_CTRL_0_REG_OFFSET,
    HSP_TX_PROFILE_25G_PRMBL_CTRL_0_REG_RAM_CNT,
    128,
    192,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    7,
    HSP_TX_PROFILE_25G_PRMBL_CTRL_0_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_PROFILE_25G_PRMBL_CTRL_1
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_PROFILE_25G_PRMBL_CTRL_1_FIELDS[] =
{
    &HSP_TX_PROFILE_25G_PRMBL_CTRL_1_PRMBL_TYPE_FIELD,
    &HSP_TX_PROFILE_25G_PRMBL_CTRL_1_RESERVED0_FIELD,
    &HSP_TX_PROFILE_25G_PRMBL_CTRL_1_PRMBL_ALIGN_FIELD,
    &HSP_TX_PROFILE_25G_PRMBL_CTRL_1_PRMBL_PAT_LEN_FIELD,
    &HSP_TX_PROFILE_25G_PRMBL_CTRL_1_PRMBL_PAD_LEN_FIELD,
    &HSP_TX_PROFILE_25G_PRMBL_CTRL_1_PRMBL_PRBS_TYPE_FIELD,
    &HSP_TX_PROFILE_25G_PRMBL_CTRL_1_PRMBL_DW_CNT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_PROFILE_25G_PRMBL_CTRL_1_REG = 
{
    "PRMBL_CTRL_1",
#if RU_INCLUDE_DESC
    "HSP_PREAMBLE_CONTROLS %i Register",
    "Control fields of the HSP Preamble for this profile"
    "There is one such register per PSBu segment (up to 4 PSBu segments)"
    "First register controls the PSBu before the XGTC burst starts."
    "Examples:"
    "4 PSBUs -"
    "first TX {PSBU according to register offset+0xc}, {PSBU according to register offset+0x8}, {PSBU according to register offset+0x4}, {PSBU according to register offset+0}, {XGTC header}."
    "2 PSBUs -"
    "first TX  {PSBU according to register offset+0x4}, {PSBU according to register Offset+0}, {XGTC header}.",
#endif
    HSP_TX_PROFILE_25G_PRMBL_CTRL_1_REG_OFFSET,
    HSP_TX_PROFILE_25G_PRMBL_CTRL_1_REG_RAM_CNT,
    128,
    193,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    7,
    HSP_TX_PROFILE_25G_PRMBL_CTRL_1_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_PROFILE_25G_PRMBL_CTRL_2
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_PROFILE_25G_PRMBL_CTRL_2_FIELDS[] =
{
    &HSP_TX_PROFILE_25G_PRMBL_CTRL_2_PRMBL_TYPE_FIELD,
    &HSP_TX_PROFILE_25G_PRMBL_CTRL_2_RESERVED0_FIELD,
    &HSP_TX_PROFILE_25G_PRMBL_CTRL_2_PRMBL_ALIGN_FIELD,
    &HSP_TX_PROFILE_25G_PRMBL_CTRL_2_PRMBL_PAT_LEN_FIELD,
    &HSP_TX_PROFILE_25G_PRMBL_CTRL_2_PRMBL_PAD_LEN_FIELD,
    &HSP_TX_PROFILE_25G_PRMBL_CTRL_2_PRMBL_PRBS_TYPE_FIELD,
    &HSP_TX_PROFILE_25G_PRMBL_CTRL_2_PRMBL_DW_CNT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_PROFILE_25G_PRMBL_CTRL_2_REG = 
{
    "PRMBL_CTRL_2",
#if RU_INCLUDE_DESC
    "HSP_PREAMBLE_CONTROLS %i Register",
    "Control fields of the HSP Preamble for this profile"
    "There is one such register per PSBu segment (up to 4 PSBu segments)"
    "First register controls the PSBu before the XGTC burst starts."
    "Examples:"
    "4 PSBUs -"
    "first TX {PSBU according to register offset+0xc}, {PSBU according to register offset+0x8}, {PSBU according to register offset+0x4}, {PSBU according to register offset+0}, {XGTC header}."
    "2 PSBUs -"
    "first TX  {PSBU according to register offset+0x4}, {PSBU according to register Offset+0}, {XGTC header}.",
#endif
    HSP_TX_PROFILE_25G_PRMBL_CTRL_2_REG_OFFSET,
    HSP_TX_PROFILE_25G_PRMBL_CTRL_2_REG_RAM_CNT,
    128,
    194,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    7,
    HSP_TX_PROFILE_25G_PRMBL_CTRL_2_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_PROFILE_25G_PRMBL_CTRL_3
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_PROFILE_25G_PRMBL_CTRL_3_FIELDS[] =
{
    &HSP_TX_PROFILE_25G_PRMBL_CTRL_3_PRMBL_TYPE_FIELD,
    &HSP_TX_PROFILE_25G_PRMBL_CTRL_3_RESERVED0_FIELD,
    &HSP_TX_PROFILE_25G_PRMBL_CTRL_3_PRMBL_ALIGN_FIELD,
    &HSP_TX_PROFILE_25G_PRMBL_CTRL_3_PRMBL_PAT_LEN_FIELD,
    &HSP_TX_PROFILE_25G_PRMBL_CTRL_3_PRMBL_PAD_LEN_FIELD,
    &HSP_TX_PROFILE_25G_PRMBL_CTRL_3_PRMBL_PRBS_TYPE_FIELD,
    &HSP_TX_PROFILE_25G_PRMBL_CTRL_3_PRMBL_DW_CNT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_PROFILE_25G_PRMBL_CTRL_3_REG = 
{
    "PRMBL_CTRL_3",
#if RU_INCLUDE_DESC
    "HSP_PREAMBLE_CONTROLS %i Register",
    "Control fields of the HSP Preamble for this profile"
    "There is one such register per PSBu segment (up to 4 PSBu segments)"
    "First register controls the PSBu before the XGTC burst starts."
    "Examples:"
    "4 PSBUs -"
    "first TX {PSBU according to register offset+0xc}, {PSBU according to register offset+0x8}, {PSBU according to register offset+0x4}, {PSBU according to register offset+0}, {XGTC header}."
    "2 PSBUs -"
    "first TX  {PSBU according to register offset+0x4}, {PSBU according to register Offset+0}, {XGTC header}.",
#endif
    HSP_TX_PROFILE_25G_PRMBL_CTRL_3_REG_OFFSET,
    HSP_TX_PROFILE_25G_PRMBL_CTRL_3_REG_RAM_CNT,
    128,
    195,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    7,
    HSP_TX_PROFILE_25G_PRMBL_CTRL_3_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_PROFILE_25G_DELIMITER_CTRL_0
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_PROFILE_25G_DELIMITER_CTRL_0_FIELDS[] =
{
    &HSP_TX_PROFILE_25G_DELIMITER_CTRL_0_DELIMITER_LEN_FIELD,
    &HSP_TX_PROFILE_25G_DELIMITER_CTRL_0_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_PROFILE_25G_DELIMITER_CTRL_0_REG = 
{
    "DELIMITER_CTRL_0",
#if RU_INCLUDE_DESC
    "HSP_DELIMITER_CONTROLS %i Register",
    "Control fields of the HSP Delimiter for this profile"
    "There is one such register per PSBu segment (up to 4 PSBu segments)"
    "First register controls the PSBu before the XGTC burst starts."
    "Examples:"
    "4 PSBUs -"
    "first TX {PSBU according to register offset+0xc}, {PSBU according to register offset+0x8}, {PSBU according to register offset+0x4}, {PSBU according to register offset+0}, {XGTC header}."
    "2 PSBUs -"
    "first TX {PSBU according to register offset+0x4}, {PSBU according to register Offset+0}, {XGTC header}.",
#endif
    HSP_TX_PROFILE_25G_DELIMITER_CTRL_0_REG_OFFSET,
    HSP_TX_PROFILE_25G_DELIMITER_CTRL_0_REG_RAM_CNT,
    128,
    196,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    HSP_TX_PROFILE_25G_DELIMITER_CTRL_0_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_PROFILE_25G_DELIMITER_CTRL_1
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_PROFILE_25G_DELIMITER_CTRL_1_FIELDS[] =
{
    &HSP_TX_PROFILE_25G_DELIMITER_CTRL_1_DELIMITER_LEN_FIELD,
    &HSP_TX_PROFILE_25G_DELIMITER_CTRL_1_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_PROFILE_25G_DELIMITER_CTRL_1_REG = 
{
    "DELIMITER_CTRL_1",
#if RU_INCLUDE_DESC
    "HSP_DELIMITER_CONTROLS %i Register",
    "Control fields of the HSP Delimiter for this profile"
    "There is one such register per PSBu segment (up to 4 PSBu segments)"
    "First register controls the PSBu before the XGTC burst starts."
    "Examples:"
    "4 PSBUs -"
    "first TX {PSBU according to register offset+0xc}, {PSBU according to register offset+0x8}, {PSBU according to register offset+0x4}, {PSBU according to register offset+0}, {XGTC header}."
    "2 PSBUs -"
    "first TX {PSBU according to register offset+0x4}, {PSBU according to register Offset+0}, {XGTC header}.",
#endif
    HSP_TX_PROFILE_25G_DELIMITER_CTRL_1_REG_OFFSET,
    HSP_TX_PROFILE_25G_DELIMITER_CTRL_1_REG_RAM_CNT,
    128,
    197,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    HSP_TX_PROFILE_25G_DELIMITER_CTRL_1_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_PROFILE_25G_DELIMITER_CTRL_2
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_PROFILE_25G_DELIMITER_CTRL_2_FIELDS[] =
{
    &HSP_TX_PROFILE_25G_DELIMITER_CTRL_2_DELIMITER_LEN_FIELD,
    &HSP_TX_PROFILE_25G_DELIMITER_CTRL_2_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_PROFILE_25G_DELIMITER_CTRL_2_REG = 
{
    "DELIMITER_CTRL_2",
#if RU_INCLUDE_DESC
    "HSP_DELIMITER_CONTROLS %i Register",
    "Control fields of the HSP Delimiter for this profile"
    "There is one such register per PSBu segment (up to 4 PSBu segments)"
    "First register controls the PSBu before the XGTC burst starts."
    "Examples:"
    "4 PSBUs -"
    "first TX {PSBU according to register offset+0xc}, {PSBU according to register offset+0x8}, {PSBU according to register offset+0x4}, {PSBU according to register offset+0}, {XGTC header}."
    "2 PSBUs -"
    "first TX {PSBU according to register offset+0x4}, {PSBU according to register Offset+0}, {XGTC header}.",
#endif
    HSP_TX_PROFILE_25G_DELIMITER_CTRL_2_REG_OFFSET,
    HSP_TX_PROFILE_25G_DELIMITER_CTRL_2_REG_RAM_CNT,
    128,
    198,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    HSP_TX_PROFILE_25G_DELIMITER_CTRL_2_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_PROFILE_25G_DELIMITER_CTRL_3
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_PROFILE_25G_DELIMITER_CTRL_3_FIELDS[] =
{
    &HSP_TX_PROFILE_25G_DELIMITER_CTRL_3_DELIMITER_LEN_FIELD,
    &HSP_TX_PROFILE_25G_DELIMITER_CTRL_3_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_PROFILE_25G_DELIMITER_CTRL_3_REG = 
{
    "DELIMITER_CTRL_3",
#if RU_INCLUDE_DESC
    "HSP_DELIMITER_CONTROLS %i Register",
    "Control fields of the HSP Delimiter for this profile"
    "There is one such register per PSBu segment (up to 4 PSBu segments)"
    "First register controls the PSBu before the XGTC burst starts."
    "Examples:"
    "4 PSBUs -"
    "first TX {PSBU according to register offset+0xc}, {PSBU according to register offset+0x8}, {PSBU according to register offset+0x4}, {PSBU according to register offset+0}, {XGTC header}."
    "2 PSBUs -"
    "first TX {PSBU according to register offset+0x4}, {PSBU according to register Offset+0}, {XGTC header}.",
#endif
    HSP_TX_PROFILE_25G_DELIMITER_CTRL_3_REG_OFFSET,
    HSP_TX_PROFILE_25G_DELIMITER_CTRL_3_REG_RAM_CNT,
    128,
    199,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    HSP_TX_PROFILE_25G_DELIMITER_CTRL_3_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_0
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_0_FIELDS[] =
{
    &HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_0_PRMBL_PRBS_SEED_FIELD,
    &HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_0_PRMBL_PRBS_GLD_SEED_FIELD,
    &HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_0_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_0_REG = 
{
    "PRMBL_PRBS_SEED_0",
#if RU_INCLUDE_DESC
    "HSP_PREAMBLE_PRBS_SEED %i Register",
    "used for generation of"
    "preambles PRBS",
#endif
    HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_0_REG_OFFSET,
    HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_0_REG_RAM_CNT,
    128,
    200,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_0_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_1
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_1_FIELDS[] =
{
    &HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_1_PRMBL_PRBS_SEED_FIELD,
    &HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_1_PRMBL_PRBS_GLD_SEED_FIELD,
    &HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_1_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_1_REG = 
{
    "PRMBL_PRBS_SEED_1",
#if RU_INCLUDE_DESC
    "HSP_PREAMBLE_PRBS_SEED %i Register",
    "used for generation of"
    "preambles PRBS",
#endif
    HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_1_REG_OFFSET,
    HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_1_REG_RAM_CNT,
    128,
    201,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_1_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_2
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_2_FIELDS[] =
{
    &HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_2_PRMBL_PRBS_SEED_FIELD,
    &HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_2_PRMBL_PRBS_GLD_SEED_FIELD,
    &HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_2_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_2_REG = 
{
    "PRMBL_PRBS_SEED_2",
#if RU_INCLUDE_DESC
    "HSP_PREAMBLE_PRBS_SEED %i Register",
    "used for generation of"
    "preambles PRBS",
#endif
    HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_2_REG_OFFSET,
    HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_2_REG_RAM_CNT,
    128,
    202,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_2_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_3
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_3_FIELDS[] =
{
    &HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_3_PRMBL_PRBS_SEED_FIELD,
    &HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_3_PRMBL_PRBS_GLD_SEED_FIELD,
    &HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_3_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_3_REG = 
{
    "PRMBL_PRBS_SEED_3",
#if RU_INCLUDE_DESC
    "HSP_PREAMBLE_PRBS_SEED %i Register",
    "used for generation of"
    "preambles PRBS",
#endif
    HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_3_REG_OFFSET,
    HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_3_REG_RAM_CNT,
    128,
    203,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_3_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Block: HSP_TX_PROFILE_25G
 ******************************************************************************/
static const ru_reg_rec *HSP_TX_PROFILE_25G_REGS[] =
{
    &HSP_TX_PROFILE_25G_PROFILE_CTRL_REG,
    &HSP_TX_PROFILE_25G_PREAMBLE_0_REG,
    &HSP_TX_PROFILE_25G_PREAMBLE_1_REG,
    &HSP_TX_PROFILE_25G_PREAMBLE_2_REG,
    &HSP_TX_PROFILE_25G_PREAMBLE_3_REG,
    &HSP_TX_PROFILE_25G_PREAMBLE_4_REG,
    &HSP_TX_PROFILE_25G_PREAMBLE_5_REG,
    &HSP_TX_PROFILE_25G_PREAMBLE_6_REG,
    &HSP_TX_PROFILE_25G_PREAMBLE_7_REG,
    &HSP_TX_PROFILE_25G_DELIMITER_0_REG,
    &HSP_TX_PROFILE_25G_DELIMITER_1_REG,
    &HSP_TX_PROFILE_25G_DELIMITER_2_REG,
    &HSP_TX_PROFILE_25G_DELIMITER_3_REG,
    &HSP_TX_PROFILE_25G_DELIMITER_4_REG,
    &HSP_TX_PROFILE_25G_DELIMITER_5_REG,
    &HSP_TX_PROFILE_25G_DELIMITER_6_REG,
    &HSP_TX_PROFILE_25G_DELIMITER_7_REG,
    &HSP_TX_PROFILE_25G_PRMBL_CTRL_0_REG,
    &HSP_TX_PROFILE_25G_PRMBL_CTRL_1_REG,
    &HSP_TX_PROFILE_25G_PRMBL_CTRL_2_REG,
    &HSP_TX_PROFILE_25G_PRMBL_CTRL_3_REG,
    &HSP_TX_PROFILE_25G_DELIMITER_CTRL_0_REG,
    &HSP_TX_PROFILE_25G_DELIMITER_CTRL_1_REG,
    &HSP_TX_PROFILE_25G_DELIMITER_CTRL_2_REG,
    &HSP_TX_PROFILE_25G_DELIMITER_CTRL_3_REG,
    &HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_0_REG,
    &HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_1_REG,
    &HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_2_REG,
    &HSP_TX_PROFILE_25G_PRMBL_PRBS_SEED_3_REG,
};

unsigned long HSP_TX_PROFILE_25G_ADDRS[] =
{
    0x80285200,
};

const ru_block_rec HSP_TX_PROFILE_25G_BLOCK = 
{
    "HSP_TX_PROFILE_25G",
    HSP_TX_PROFILE_25G_ADDRS,
    1,
    29,
    HSP_TX_PROFILE_25G_REGS
};

/* End of file HSP_TX_PROFILE_25G_.c */
