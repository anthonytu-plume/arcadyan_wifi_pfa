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
 * Field: HSP_TX_ENC_KEY_CFG_ONU1_KEY_1_VALID
 ******************************************************************************/
const ru_field_rec HSP_TX_ENC_KEY_CFG_ONU1_KEY_1_VALID_FIELD =
{
    "KEY_1_VALID",
#if RU_INCLUDE_DESC
    "Key_1_valid",
    "Valid indication for the first key",
#endif
    HSP_TX_ENC_KEY_CFG_ONU1_KEY_1_VALID_FIELD_MASK,
    0,
    HSP_TX_ENC_KEY_CFG_ONU1_KEY_1_VALID_FIELD_WIDTH,
    HSP_TX_ENC_KEY_CFG_ONU1_KEY_1_VALID_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_ENC_KEY_CFG_ONU1_KEY_2_VALID
 ******************************************************************************/
const ru_field_rec HSP_TX_ENC_KEY_CFG_ONU1_KEY_2_VALID_FIELD =
{
    "KEY_2_VALID",
#if RU_INCLUDE_DESC
    "Key_2_valid",
    "Valid indication for the second key",
#endif
    HSP_TX_ENC_KEY_CFG_ONU1_KEY_2_VALID_FIELD_MASK,
    0,
    HSP_TX_ENC_KEY_CFG_ONU1_KEY_2_VALID_FIELD_WIDTH,
    HSP_TX_ENC_KEY_CFG_ONU1_KEY_2_VALID_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_ENC_KEY_CFG_ONU1_KEY_SEL
 ******************************************************************************/
const ru_field_rec HSP_TX_ENC_KEY_CFG_ONU1_KEY_SEL_FIELD =
{
    "KEY_SEL",
#if RU_INCLUDE_DESC
    "Key_select",
    "Configuration which key to be used 0 or 1",
#endif
    HSP_TX_ENC_KEY_CFG_ONU1_KEY_SEL_FIELD_MASK,
    0,
    HSP_TX_ENC_KEY_CFG_ONU1_KEY_SEL_FIELD_WIDTH,
    HSP_TX_ENC_KEY_CFG_ONU1_KEY_SEL_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_ENC_KEY_CFG_ONU1_KEY_1_TYPE
 ******************************************************************************/
const ru_field_rec HSP_TX_ENC_KEY_CFG_ONU1_KEY_1_TYPE_FIELD =
{
    "KEY_1_TYPE",
#if RU_INCLUDE_DESC
    "Key_1_type",
    "0-AES128"
    "1-AES256"
    "2-SM4"
    "3-CAMELLIA128"
    "4-CAMELLIA256",
#endif
    HSP_TX_ENC_KEY_CFG_ONU1_KEY_1_TYPE_FIELD_MASK,
    0,
    HSP_TX_ENC_KEY_CFG_ONU1_KEY_1_TYPE_FIELD_WIDTH,
    HSP_TX_ENC_KEY_CFG_ONU1_KEY_1_TYPE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_ENC_KEY_CFG_ONU1_KEY_2_TYPE
 ******************************************************************************/
const ru_field_rec HSP_TX_ENC_KEY_CFG_ONU1_KEY_2_TYPE_FIELD =
{
    "KEY_2_TYPE",
#if RU_INCLUDE_DESC
    "Key_2_type",
    "0-AES128"
    "1-AES256"
    "2-SM4"
    "3-CAMELLIA128"
    "4-CAMELLIA256",
#endif
    HSP_TX_ENC_KEY_CFG_ONU1_KEY_2_TYPE_FIELD_MASK,
    0,
    HSP_TX_ENC_KEY_CFG_ONU1_KEY_2_TYPE_FIELD_WIDTH,
    HSP_TX_ENC_KEY_CFG_ONU1_KEY_2_TYPE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_ENC_KEY_CFG_ONU1_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_TX_ENC_KEY_CFG_ONU1_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_TX_ENC_KEY_CFG_ONU1_RESERVED0_FIELD_MASK,
    0,
    HSP_TX_ENC_KEY_CFG_ONU1_RESERVED0_FIELD_WIDTH,
    HSP_TX_ENC_KEY_CFG_ONU1_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_ENC_KEY_CFG_ONU2_KEY_1_VALID
 ******************************************************************************/
const ru_field_rec HSP_TX_ENC_KEY_CFG_ONU2_KEY_1_VALID_FIELD =
{
    "KEY_1_VALID",
#if RU_INCLUDE_DESC
    "Key_1_valid",
    "Valid indication for the first key",
#endif
    HSP_TX_ENC_KEY_CFG_ONU2_KEY_1_VALID_FIELD_MASK,
    0,
    HSP_TX_ENC_KEY_CFG_ONU2_KEY_1_VALID_FIELD_WIDTH,
    HSP_TX_ENC_KEY_CFG_ONU2_KEY_1_VALID_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_ENC_KEY_CFG_ONU2_KEY_2_VALID
 ******************************************************************************/
const ru_field_rec HSP_TX_ENC_KEY_CFG_ONU2_KEY_2_VALID_FIELD =
{
    "KEY_2_VALID",
#if RU_INCLUDE_DESC
    "Key_2_valid",
    "Valid indication for the second key",
#endif
    HSP_TX_ENC_KEY_CFG_ONU2_KEY_2_VALID_FIELD_MASK,
    0,
    HSP_TX_ENC_KEY_CFG_ONU2_KEY_2_VALID_FIELD_WIDTH,
    HSP_TX_ENC_KEY_CFG_ONU2_KEY_2_VALID_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_ENC_KEY_CFG_ONU2_KEY_SEL
 ******************************************************************************/
const ru_field_rec HSP_TX_ENC_KEY_CFG_ONU2_KEY_SEL_FIELD =
{
    "KEY_SEL",
#if RU_INCLUDE_DESC
    "Key_select",
    "Configuration which key to be used 0 or 1",
#endif
    HSP_TX_ENC_KEY_CFG_ONU2_KEY_SEL_FIELD_MASK,
    0,
    HSP_TX_ENC_KEY_CFG_ONU2_KEY_SEL_FIELD_WIDTH,
    HSP_TX_ENC_KEY_CFG_ONU2_KEY_SEL_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_ENC_KEY_CFG_ONU2_KEY_1_TYPE
 ******************************************************************************/
const ru_field_rec HSP_TX_ENC_KEY_CFG_ONU2_KEY_1_TYPE_FIELD =
{
    "KEY_1_TYPE",
#if RU_INCLUDE_DESC
    "Key_1_type",
    "0-AES128"
    "1-AES256"
    "2-SM4"
    "3-CAMELLIA128"
    "4-CAMELLIA256",
#endif
    HSP_TX_ENC_KEY_CFG_ONU2_KEY_1_TYPE_FIELD_MASK,
    0,
    HSP_TX_ENC_KEY_CFG_ONU2_KEY_1_TYPE_FIELD_WIDTH,
    HSP_TX_ENC_KEY_CFG_ONU2_KEY_1_TYPE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_ENC_KEY_CFG_ONU2_KEY_2_TYPE
 ******************************************************************************/
const ru_field_rec HSP_TX_ENC_KEY_CFG_ONU2_KEY_2_TYPE_FIELD =
{
    "KEY_2_TYPE",
#if RU_INCLUDE_DESC
    "Key_2_type",
    "0-AES128"
    "1-AES256"
    "2-SM4"
    "3-CAMELLIA128"
    "4-CAMELLIA256",
#endif
    HSP_TX_ENC_KEY_CFG_ONU2_KEY_2_TYPE_FIELD_MASK,
    0,
    HSP_TX_ENC_KEY_CFG_ONU2_KEY_2_TYPE_FIELD_WIDTH,
    HSP_TX_ENC_KEY_CFG_ONU2_KEY_2_TYPE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_ENC_KEY_CFG_ONU2_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_TX_ENC_KEY_CFG_ONU2_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_TX_ENC_KEY_CFG_ONU2_RESERVED0_FIELD_MASK,
    0,
    HSP_TX_ENC_KEY_CFG_ONU2_RESERVED0_FIELD_WIDTH,
    HSP_TX_ENC_KEY_CFG_ONU2_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_ENC_PLOAM_LOAD_PLOAMIK_ONU1
 ******************************************************************************/
const ru_field_rec HSP_TX_ENC_PLOAM_LOAD_PLOAMIK_ONU1_FIELD =
{
    "PLOAMIK_ONU1",
#if RU_INCLUDE_DESC
    "ploamik1_load",
    "Load PLOAM-IK and CMAC K2 for ONU-ID #1",
#endif
    HSP_TX_ENC_PLOAM_LOAD_PLOAMIK_ONU1_FIELD_MASK,
    0,
    HSP_TX_ENC_PLOAM_LOAD_PLOAMIK_ONU1_FIELD_WIDTH,
    HSP_TX_ENC_PLOAM_LOAD_PLOAMIK_ONU1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_ENC_PLOAM_LOAD_PLOAMIK_ONU2
 ******************************************************************************/
const ru_field_rec HSP_TX_ENC_PLOAM_LOAD_PLOAMIK_ONU2_FIELD =
{
    "PLOAMIK_ONU2",
#if RU_INCLUDE_DESC
    "ploamik2_load",
    "Load PLOAM-IK and CMAC K2 for ONU-ID #2",
#endif
    HSP_TX_ENC_PLOAM_LOAD_PLOAMIK_ONU2_FIELD_MASK,
    0,
    HSP_TX_ENC_PLOAM_LOAD_PLOAMIK_ONU2_FIELD_WIDTH,
    HSP_TX_ENC_PLOAM_LOAD_PLOAMIK_ONU2_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_ENC_PLOAM_LOAD_PLOAMIK_BCST
 ******************************************************************************/
const ru_field_rec HSP_TX_ENC_PLOAM_LOAD_PLOAMIK_BCST_FIELD =
{
    "PLOAMIK_BCST",
#if RU_INCLUDE_DESC
    "ploamikb_load",
    "Load PLOAM-IK and CMAC K2 for broadcast ONU-ID",
#endif
    HSP_TX_ENC_PLOAM_LOAD_PLOAMIK_BCST_FIELD_MASK,
    0,
    HSP_TX_ENC_PLOAM_LOAD_PLOAMIK_BCST_FIELD_WIDTH,
    HSP_TX_ENC_PLOAM_LOAD_PLOAMIK_BCST_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_ENC_PLOAM_LOAD_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_TX_ENC_PLOAM_LOAD_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_TX_ENC_PLOAM_LOAD_RESERVED0_FIELD_MASK,
    0,
    HSP_TX_ENC_PLOAM_LOAD_RESERVED0_FIELD_WIDTH,
    HSP_TX_ENC_PLOAM_LOAD_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_ENC_CRYPTO_CNT_INC_CFG_OP
 ******************************************************************************/
const ru_field_rec HSP_TX_ENC_CRYPTO_CNT_INC_CFG_OP_FIELD =
{
    "OP",
#if RU_INCLUDE_DESC
    "option",
    "0 - selects the first  option"
    "1 - selects the second option",
#endif
    HSP_TX_ENC_CRYPTO_CNT_INC_CFG_OP_FIELD_MASK,
    0,
    HSP_TX_ENC_CRYPTO_CNT_INC_CFG_OP_FIELD_WIDTH,
    HSP_TX_ENC_CRYPTO_CNT_INC_CFG_OP_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_ENC_CRYPTO_CNT_INC_CFG_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_TX_ENC_CRYPTO_CNT_INC_CFG_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_TX_ENC_CRYPTO_CNT_INC_CFG_RESERVED0_FIELD_MASK,
    0,
    HSP_TX_ENC_CRYPTO_CNT_INC_CFG_RESERVED0_FIELD_WIDTH,
    HSP_TX_ENC_CRYPTO_CNT_INC_CFG_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_ENC_PYLD_ENC_KEY1_ONU1_VALUE
 ******************************************************************************/
const ru_field_rec HSP_TX_ENC_PYLD_ENC_KEY1_ONU1_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "Value",
    "Value",
#endif
    HSP_TX_ENC_PYLD_ENC_KEY1_ONU1_VALUE_FIELD_MASK,
    0,
    HSP_TX_ENC_PYLD_ENC_KEY1_ONU1_VALUE_FIELD_WIDTH,
    HSP_TX_ENC_PYLD_ENC_KEY1_ONU1_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_ENC_PYLD_ENC_KEY2_ONU1_VALUE
 ******************************************************************************/
const ru_field_rec HSP_TX_ENC_PYLD_ENC_KEY2_ONU1_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "Value",
    "Value",
#endif
    HSP_TX_ENC_PYLD_ENC_KEY2_ONU1_VALUE_FIELD_MASK,
    0,
    HSP_TX_ENC_PYLD_ENC_KEY2_ONU1_VALUE_FIELD_WIDTH,
    HSP_TX_ENC_PYLD_ENC_KEY2_ONU1_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_ENC_PYLD_ENC_KEY1_ONU2_VALUE
 ******************************************************************************/
const ru_field_rec HSP_TX_ENC_PYLD_ENC_KEY1_ONU2_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "Value",
    "Value",
#endif
    HSP_TX_ENC_PYLD_ENC_KEY1_ONU2_VALUE_FIELD_MASK,
    0,
    HSP_TX_ENC_PYLD_ENC_KEY1_ONU2_VALUE_FIELD_WIDTH,
    HSP_TX_ENC_PYLD_ENC_KEY1_ONU2_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_ENC_PYLD_ENC_KEY2_ONU2_VALUE
 ******************************************************************************/
const ru_field_rec HSP_TX_ENC_PYLD_ENC_KEY2_ONU2_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "Value",
    "Value",
#endif
    HSP_TX_ENC_PYLD_ENC_KEY2_ONU2_VALUE_FIELD_MASK,
    0,
    HSP_TX_ENC_PYLD_ENC_KEY2_ONU2_VALUE_FIELD_WIDTH,
    HSP_TX_ENC_PYLD_ENC_KEY2_ONU2_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_ENC_PLOAMIK_ONU1_VALUE
 ******************************************************************************/
const ru_field_rec HSP_TX_ENC_PLOAMIK_ONU1_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "Value",
    "Decryption key",
#endif
    HSP_TX_ENC_PLOAMIK_ONU1_VALUE_FIELD_MASK,
    0,
    HSP_TX_ENC_PLOAMIK_ONU1_VALUE_FIELD_WIDTH,
    HSP_TX_ENC_PLOAMIK_ONU1_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_ENC_PLOAMIK_ONU2_VALUE
 ******************************************************************************/
const ru_field_rec HSP_TX_ENC_PLOAMIK_ONU2_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "Value",
    "Decryption key",
#endif
    HSP_TX_ENC_PLOAMIK_ONU2_VALUE_FIELD_MASK,
    0,
    HSP_TX_ENC_PLOAMIK_ONU2_VALUE_FIELD_WIDTH,
    HSP_TX_ENC_PLOAMIK_ONU2_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_ENC_PLOAMIK_DFLT_VALUE
 ******************************************************************************/
const ru_field_rec HSP_TX_ENC_PLOAMIK_DFLT_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "Value",
    "Decryption key",
#endif
    HSP_TX_ENC_PLOAMIK_DFLT_VALUE_FIELD_MASK,
    0,
    HSP_TX_ENC_PLOAMIK_DFLT_VALUE_FIELD_WIDTH,
    HSP_TX_ENC_PLOAMIK_DFLT_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_ENC_CMAC_K2_ONU1_0_VALUE
 ******************************************************************************/
const ru_field_rec HSP_TX_ENC_CMAC_K2_ONU1_0_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "Value",
    "CMAC K2 value",
#endif
    HSP_TX_ENC_CMAC_K2_ONU1_0_VALUE_FIELD_MASK,
    0,
    HSP_TX_ENC_CMAC_K2_ONU1_0_VALUE_FIELD_WIDTH,
    HSP_TX_ENC_CMAC_K2_ONU1_0_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_ENC_CMAC_K2_ONU1_1_VALUE
 ******************************************************************************/
const ru_field_rec HSP_TX_ENC_CMAC_K2_ONU1_1_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "Value",
    "CMAC K2 value",
#endif
    HSP_TX_ENC_CMAC_K2_ONU1_1_VALUE_FIELD_MASK,
    0,
    HSP_TX_ENC_CMAC_K2_ONU1_1_VALUE_FIELD_WIDTH,
    HSP_TX_ENC_CMAC_K2_ONU1_1_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_ENC_CMAC_K2_ONU1_2_VALUE
 ******************************************************************************/
const ru_field_rec HSP_TX_ENC_CMAC_K2_ONU1_2_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "Value",
    "CMAC K2 value",
#endif
    HSP_TX_ENC_CMAC_K2_ONU1_2_VALUE_FIELD_MASK,
    0,
    HSP_TX_ENC_CMAC_K2_ONU1_2_VALUE_FIELD_WIDTH,
    HSP_TX_ENC_CMAC_K2_ONU1_2_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_ENC_CMAC_K2_ONU1_3_VALUE
 ******************************************************************************/
const ru_field_rec HSP_TX_ENC_CMAC_K2_ONU1_3_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "Value",
    "CMAC K2 value",
#endif
    HSP_TX_ENC_CMAC_K2_ONU1_3_VALUE_FIELD_MASK,
    0,
    HSP_TX_ENC_CMAC_K2_ONU1_3_VALUE_FIELD_WIDTH,
    HSP_TX_ENC_CMAC_K2_ONU1_3_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_ENC_CMAC_K2_ONU2_0_VALUE
 ******************************************************************************/
const ru_field_rec HSP_TX_ENC_CMAC_K2_ONU2_0_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "Value",
    "CMAC K2 value",
#endif
    HSP_TX_ENC_CMAC_K2_ONU2_0_VALUE_FIELD_MASK,
    0,
    HSP_TX_ENC_CMAC_K2_ONU2_0_VALUE_FIELD_WIDTH,
    HSP_TX_ENC_CMAC_K2_ONU2_0_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_ENC_CMAC_K2_ONU2_1_VALUE
 ******************************************************************************/
const ru_field_rec HSP_TX_ENC_CMAC_K2_ONU2_1_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "Value",
    "CMAC K2 value",
#endif
    HSP_TX_ENC_CMAC_K2_ONU2_1_VALUE_FIELD_MASK,
    0,
    HSP_TX_ENC_CMAC_K2_ONU2_1_VALUE_FIELD_WIDTH,
    HSP_TX_ENC_CMAC_K2_ONU2_1_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_ENC_CMAC_K2_ONU2_2_VALUE
 ******************************************************************************/
const ru_field_rec HSP_TX_ENC_CMAC_K2_ONU2_2_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "Value",
    "CMAC K2 value",
#endif
    HSP_TX_ENC_CMAC_K2_ONU2_2_VALUE_FIELD_MASK,
    0,
    HSP_TX_ENC_CMAC_K2_ONU2_2_VALUE_FIELD_WIDTH,
    HSP_TX_ENC_CMAC_K2_ONU2_2_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_ENC_CMAC_K2_ONU2_3_VALUE
 ******************************************************************************/
const ru_field_rec HSP_TX_ENC_CMAC_K2_ONU2_3_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "Value",
    "CMAC K2 value",
#endif
    HSP_TX_ENC_CMAC_K2_ONU2_3_VALUE_FIELD_MASK,
    0,
    HSP_TX_ENC_CMAC_K2_ONU2_3_VALUE_FIELD_WIDTH,
    HSP_TX_ENC_CMAC_K2_ONU2_3_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_ENC_CMAC_K2_DFLT_0_VALUE
 ******************************************************************************/
const ru_field_rec HSP_TX_ENC_CMAC_K2_DFLT_0_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "Value",
    "CMAC K2 value",
#endif
    HSP_TX_ENC_CMAC_K2_DFLT_0_VALUE_FIELD_MASK,
    0,
    HSP_TX_ENC_CMAC_K2_DFLT_0_VALUE_FIELD_WIDTH,
    HSP_TX_ENC_CMAC_K2_DFLT_0_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_ENC_CMAC_K2_DFLT_1_VALUE
 ******************************************************************************/
const ru_field_rec HSP_TX_ENC_CMAC_K2_DFLT_1_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "Value",
    "CMAC K2 value",
#endif
    HSP_TX_ENC_CMAC_K2_DFLT_1_VALUE_FIELD_MASK,
    0,
    HSP_TX_ENC_CMAC_K2_DFLT_1_VALUE_FIELD_WIDTH,
    HSP_TX_ENC_CMAC_K2_DFLT_1_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_ENC_CMAC_K2_DFLT_2_VALUE
 ******************************************************************************/
const ru_field_rec HSP_TX_ENC_CMAC_K2_DFLT_2_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "Value",
    "CMAC K2 value",
#endif
    HSP_TX_ENC_CMAC_K2_DFLT_2_VALUE_FIELD_MASK,
    0,
    HSP_TX_ENC_CMAC_K2_DFLT_2_VALUE_FIELD_WIDTH,
    HSP_TX_ENC_CMAC_K2_DFLT_2_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_ENC_CMAC_K2_DFLT_3_VALUE
 ******************************************************************************/
const ru_field_rec HSP_TX_ENC_CMAC_K2_DFLT_3_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "Value",
    "CMAC K2 value",
#endif
    HSP_TX_ENC_CMAC_K2_DFLT_3_VALUE_FIELD_MASK,
    0,
    HSP_TX_ENC_CMAC_K2_DFLT_3_VALUE_FIELD_WIDTH,
    HSP_TX_ENC_CMAC_K2_DFLT_3_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

#endif /* RU_INCLUDE_FIELD_DB */

/******************************************************************************
 * Register: HSP_TX_ENC_KEY_CFG_ONU1
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_ENC_KEY_CFG_ONU1_FIELDS[] =
{
    &HSP_TX_ENC_KEY_CFG_ONU1_KEY_1_VALID_FIELD,
    &HSP_TX_ENC_KEY_CFG_ONU1_KEY_2_VALID_FIELD,
    &HSP_TX_ENC_KEY_CFG_ONU1_KEY_SEL_FIELD,
    &HSP_TX_ENC_KEY_CFG_ONU1_KEY_1_TYPE_FIELD,
    &HSP_TX_ENC_KEY_CFG_ONU1_KEY_2_TYPE_FIELD,
    &HSP_TX_ENC_KEY_CFG_ONU1_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_ENC_KEY_CFG_ONU1_REG = 
{
    "KEY_CFG_ONU1",
#if RU_INCLUDE_DESC
    "ENCRYPTION_KEY_CONFIGURATION_ONU1 Register",
    "Encryption key configuration."
    "Configuration which key to be used and validity of the keys."
    "used for onu-id #1",
#endif
    HSP_TX_ENC_KEY_CFG_ONU1_REG_OFFSET,
    0,
    0,
    84,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    6,
    HSP_TX_ENC_KEY_CFG_ONU1_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_ENC_KEY_CFG_ONU2
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_ENC_KEY_CFG_ONU2_FIELDS[] =
{
    &HSP_TX_ENC_KEY_CFG_ONU2_KEY_1_VALID_FIELD,
    &HSP_TX_ENC_KEY_CFG_ONU2_KEY_2_VALID_FIELD,
    &HSP_TX_ENC_KEY_CFG_ONU2_KEY_SEL_FIELD,
    &HSP_TX_ENC_KEY_CFG_ONU2_KEY_1_TYPE_FIELD,
    &HSP_TX_ENC_KEY_CFG_ONU2_KEY_2_TYPE_FIELD,
    &HSP_TX_ENC_KEY_CFG_ONU2_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_ENC_KEY_CFG_ONU2_REG = 
{
    "KEY_CFG_ONU2",
#if RU_INCLUDE_DESC
    "ENCRYPTION_KEY_CONFIGURATION_ONU2 Register",
    "Encryption key configuration."
    "Configuration which key to be used and validity of the keys."
    "used for onu-id #2",
#endif
    HSP_TX_ENC_KEY_CFG_ONU2_REG_OFFSET,
    0,
    0,
    85,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    6,
    HSP_TX_ENC_KEY_CFG_ONU2_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_ENC_PLOAM_LOAD
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_ENC_PLOAM_LOAD_FIELDS[] =
{
    &HSP_TX_ENC_PLOAM_LOAD_PLOAMIK_ONU1_FIELD,
    &HSP_TX_ENC_PLOAM_LOAD_PLOAMIK_ONU2_FIELD,
    &HSP_TX_ENC_PLOAM_LOAD_PLOAMIK_BCST_FIELD,
    &HSP_TX_ENC_PLOAM_LOAD_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_ENC_PLOAM_LOAD_REG = 
{
    "PLOAM_LOAD",
#if RU_INCLUDE_DESC
    "PLOAM_KEY_LOAD Register",
    "Load commands for PLOAM keys."
    "Writing 1 to a bit triggers copying the information from a configuration register to a shadow register, which is used for the actual Encryption. Writing 0 is ignored. After the actual copying is done, hardware changes the bit back to 0.",
#endif
    HSP_TX_ENC_PLOAM_LOAD_REG_OFFSET,
    0,
    0,
    86,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    4,
    HSP_TX_ENC_PLOAM_LOAD_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_ENC_CRYPTO_CNT_INC_CFG
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_ENC_CRYPTO_CNT_INC_CFG_FIELDS[] =
{
    &HSP_TX_ENC_CRYPTO_CNT_INC_CFG_OP_FIELD,
    &HSP_TX_ENC_CRYPTO_CNT_INC_CFG_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_ENC_CRYPTO_CNT_INC_CFG_REG = 
{
    "CRYPTO_CNT_INC_CFG",
#if RU_INCLUDE_DESC
    "CRYPTO_COUNT_INC_CONFIG Register",
    "Select between two crypto count options."
    "First option:"
    "{sfc, ifc+1, ~sfc, ~(ifc+1)}"
    ""
    "Second option:"
    "{sfc, ifc, ~sfc, ~ifc}+1"
    ""
    "",
#endif
    HSP_TX_ENC_CRYPTO_CNT_INC_CFG_REG_OFFSET,
    0,
    0,
    87,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    HSP_TX_ENC_CRYPTO_CNT_INC_CFG_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_ENC_PYLD_ENC_KEY1_ONU1
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_ENC_PYLD_ENC_KEY1_ONU1_FIELDS[] =
{
    &HSP_TX_ENC_PYLD_ENC_KEY1_ONU1_VALUE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_ENC_PYLD_ENC_KEY1_ONU1_REG = 
{
    "PYLD_ENC_KEY1_ONU1",
#if RU_INCLUDE_DESC
    "PAYLOAD_ENCRYPTION_KEY1_ONU1 %i Register",
    "First key for XGEM payload encryption."
    "used for onu-id #1",
#endif
    HSP_TX_ENC_PYLD_ENC_KEY1_ONU1_REG_OFFSET,
    HSP_TX_ENC_PYLD_ENC_KEY1_ONU1_REG_RAM_CNT,
    4,
    88,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_TX_ENC_PYLD_ENC_KEY1_ONU1_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_ENC_PYLD_ENC_KEY2_ONU1
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_ENC_PYLD_ENC_KEY2_ONU1_FIELDS[] =
{
    &HSP_TX_ENC_PYLD_ENC_KEY2_ONU1_VALUE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_ENC_PYLD_ENC_KEY2_ONU1_REG = 
{
    "PYLD_ENC_KEY2_ONU1",
#if RU_INCLUDE_DESC
    "PAYLOAD_ENCRYPTION_KEY2_ONU1 %i Register",
    "Second key for XGEM payload encryption."
    "used for onu-id #1",
#endif
    HSP_TX_ENC_PYLD_ENC_KEY2_ONU1_REG_OFFSET,
    HSP_TX_ENC_PYLD_ENC_KEY2_ONU1_REG_RAM_CNT,
    4,
    89,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_TX_ENC_PYLD_ENC_KEY2_ONU1_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_ENC_PYLD_ENC_KEY1_ONU2
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_ENC_PYLD_ENC_KEY1_ONU2_FIELDS[] =
{
    &HSP_TX_ENC_PYLD_ENC_KEY1_ONU2_VALUE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_ENC_PYLD_ENC_KEY1_ONU2_REG = 
{
    "PYLD_ENC_KEY1_ONU2",
#if RU_INCLUDE_DESC
    "PAYLOAD_ENCRYPTION_KEY1_ONU2 %i Register",
    "First key for XGEM payload encryption."
    "used for onu-id #2",
#endif
    HSP_TX_ENC_PYLD_ENC_KEY1_ONU2_REG_OFFSET,
    HSP_TX_ENC_PYLD_ENC_KEY1_ONU2_REG_RAM_CNT,
    4,
    90,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_TX_ENC_PYLD_ENC_KEY1_ONU2_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_ENC_PYLD_ENC_KEY2_ONU2
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_ENC_PYLD_ENC_KEY2_ONU2_FIELDS[] =
{
    &HSP_TX_ENC_PYLD_ENC_KEY2_ONU2_VALUE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_ENC_PYLD_ENC_KEY2_ONU2_REG = 
{
    "PYLD_ENC_KEY2_ONU2",
#if RU_INCLUDE_DESC
    "PAYLOAD_ENCRYPTION_KEY2_ONU2 %i Register",
    "Second key for XGEM payload encryption."
    "used for onu-id #2",
#endif
    HSP_TX_ENC_PYLD_ENC_KEY2_ONU2_REG_OFFSET,
    HSP_TX_ENC_PYLD_ENC_KEY2_ONU2_REG_RAM_CNT,
    4,
    91,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_TX_ENC_PYLD_ENC_KEY2_ONU2_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_ENC_PLOAMIK_ONU1
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_ENC_PLOAMIK_ONU1_FIELDS[] =
{
    &HSP_TX_ENC_PLOAMIK_ONU1_VALUE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_ENC_PLOAMIK_ONU1_REG = 
{
    "PLOAMIK_ONU1",
#if RU_INCLUDE_DESC
    "PLOAM_IK_ONU1 %i Register",
    "Sets the value of the 128 bit encryption key. Array of 4 32 bit registers. Register 0 in the array sets the MSB, register 3 sets the LSB.",
#endif
    HSP_TX_ENC_PLOAMIK_ONU1_REG_OFFSET,
    HSP_TX_ENC_PLOAMIK_ONU1_REG_RAM_CNT,
    4,
    92,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_TX_ENC_PLOAMIK_ONU1_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_ENC_PLOAMIK_ONU2
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_ENC_PLOAMIK_ONU2_FIELDS[] =
{
    &HSP_TX_ENC_PLOAMIK_ONU2_VALUE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_ENC_PLOAMIK_ONU2_REG = 
{
    "PLOAMIK_ONU2",
#if RU_INCLUDE_DESC
    "PLOAM_IK_ONU2 %i Register",
    "Sets the value of the 128 bit encryption key. Array of 4 32 bit registers. Register 0 in the array sets the MSB, register 3 sets the LSB.",
#endif
    HSP_TX_ENC_PLOAMIK_ONU2_REG_OFFSET,
    HSP_TX_ENC_PLOAMIK_ONU2_REG_RAM_CNT,
    4,
    93,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_TX_ENC_PLOAMIK_ONU2_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_ENC_PLOAMIK_DFLT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_ENC_PLOAMIK_DFLT_FIELDS[] =
{
    &HSP_TX_ENC_PLOAMIK_DFLT_VALUE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_ENC_PLOAMIK_DFLT_REG = 
{
    "PLOAMIK_DFLT",
#if RU_INCLUDE_DESC
    "PLOAM_IK_DEFAULT %i Register",
    "Sets the value of the 128 bit encryption key. Array of 4 32 bit registers. Register 0 in the array sets the MSB, register 3 sets the LSB.",
#endif
    HSP_TX_ENC_PLOAMIK_DFLT_REG_OFFSET,
    HSP_TX_ENC_PLOAMIK_DFLT_REG_RAM_CNT,
    4,
    94,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_TX_ENC_PLOAMIK_DFLT_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_ENC_CMAC_K2_ONU1_0
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_ENC_CMAC_K2_ONU1_0_FIELDS[] =
{
    &HSP_TX_ENC_CMAC_K2_ONU1_0_VALUE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_ENC_CMAC_K2_ONU1_0_REG = 
{
    "CMAC_K2_ONU1_0",
#if RU_INCLUDE_DESC
    "CMAC_K2_ONU1_0 Register",
    "Sets the value of the 1st 32 bits out of the 256 bit encryption key."
    ""
    "Update takes place only when the appropriate bit in PLOAM_LOAD is written.",
#endif
    HSP_TX_ENC_CMAC_K2_ONU1_0_REG_OFFSET,
    0,
    0,
    95,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_TX_ENC_CMAC_K2_ONU1_0_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_ENC_CMAC_K2_ONU1_1
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_ENC_CMAC_K2_ONU1_1_FIELDS[] =
{
    &HSP_TX_ENC_CMAC_K2_ONU1_1_VALUE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_ENC_CMAC_K2_ONU1_1_REG = 
{
    "CMAC_K2_ONU1_1",
#if RU_INCLUDE_DESC
    "CMAC_K2_ONU1_1 Register",
    "Sets the value of the 2nd 32 bits out of the 256 bit encryption key."
    ""
    "Update takes place only when the appropriate bit in PLOAM_LOAD is written.",
#endif
    HSP_TX_ENC_CMAC_K2_ONU1_1_REG_OFFSET,
    0,
    0,
    96,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_TX_ENC_CMAC_K2_ONU1_1_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_ENC_CMAC_K2_ONU1_2
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_ENC_CMAC_K2_ONU1_2_FIELDS[] =
{
    &HSP_TX_ENC_CMAC_K2_ONU1_2_VALUE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_ENC_CMAC_K2_ONU1_2_REG = 
{
    "CMAC_K2_ONU1_2",
#if RU_INCLUDE_DESC
    "CMAC_K2_ONU1_2 Register",
    "Sets the value of the 3rd 32 bits out of the 256 bit encryption key."
    ""
    "Update takes place only when the appropriate bit in PLOAM_LOAD is written.",
#endif
    HSP_TX_ENC_CMAC_K2_ONU1_2_REG_OFFSET,
    0,
    0,
    97,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_TX_ENC_CMAC_K2_ONU1_2_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_ENC_CMAC_K2_ONU1_3
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_ENC_CMAC_K2_ONU1_3_FIELDS[] =
{
    &HSP_TX_ENC_CMAC_K2_ONU1_3_VALUE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_ENC_CMAC_K2_ONU1_3_REG = 
{
    "CMAC_K2_ONU1_3",
#if RU_INCLUDE_DESC
    "CMAC_K2_ONU1_3 Register",
    "Sets the value of the 4th 32 bits out of the 256 bit encryption key."
    ""
    "Update takes place only when the appropriate bit in PLOAM_LOAD is written.",
#endif
    HSP_TX_ENC_CMAC_K2_ONU1_3_REG_OFFSET,
    0,
    0,
    98,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_TX_ENC_CMAC_K2_ONU1_3_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_ENC_CMAC_K2_ONU2_0
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_ENC_CMAC_K2_ONU2_0_FIELDS[] =
{
    &HSP_TX_ENC_CMAC_K2_ONU2_0_VALUE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_ENC_CMAC_K2_ONU2_0_REG = 
{
    "CMAC_K2_ONU2_0",
#if RU_INCLUDE_DESC
    "CMAC_K2_ONU2_0 Register",
    "Sets the value of the 1st 32 bits ouf of the 128 bit encryption key."
    ""
    "Update takes place only when the appropriate bit in PLOAM_LOAD is written.",
#endif
    HSP_TX_ENC_CMAC_K2_ONU2_0_REG_OFFSET,
    0,
    0,
    99,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_TX_ENC_CMAC_K2_ONU2_0_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_ENC_CMAC_K2_ONU2_1
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_ENC_CMAC_K2_ONU2_1_FIELDS[] =
{
    &HSP_TX_ENC_CMAC_K2_ONU2_1_VALUE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_ENC_CMAC_K2_ONU2_1_REG = 
{
    "CMAC_K2_ONU2_1",
#if RU_INCLUDE_DESC
    "CMAC_K2_ONU2_1 Register",
    "Sets the value of the 2nd 32 bits ouf of the 128 bit encryption key."
    ""
    "Update takes place only when the appropriate bit in PLOAM_LOAD is written.",
#endif
    HSP_TX_ENC_CMAC_K2_ONU2_1_REG_OFFSET,
    0,
    0,
    100,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_TX_ENC_CMAC_K2_ONU2_1_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_ENC_CMAC_K2_ONU2_2
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_ENC_CMAC_K2_ONU2_2_FIELDS[] =
{
    &HSP_TX_ENC_CMAC_K2_ONU2_2_VALUE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_ENC_CMAC_K2_ONU2_2_REG = 
{
    "CMAC_K2_ONU2_2",
#if RU_INCLUDE_DESC
    "CMAC_K2_ONU2_2 Register",
    "Sets the value of the 3rd 32 bits ouf of the 128 bit encryption key."
    ""
    "Update takes place only when the appropriate bit in PLOAM_LOAD is written.",
#endif
    HSP_TX_ENC_CMAC_K2_ONU2_2_REG_OFFSET,
    0,
    0,
    101,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_TX_ENC_CMAC_K2_ONU2_2_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_ENC_CMAC_K2_ONU2_3
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_ENC_CMAC_K2_ONU2_3_FIELDS[] =
{
    &HSP_TX_ENC_CMAC_K2_ONU2_3_VALUE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_ENC_CMAC_K2_ONU2_3_REG = 
{
    "CMAC_K2_ONU2_3",
#if RU_INCLUDE_DESC
    "CMAC_K2_ONU2_3 Register",
    "Sets the value of the 4th 32 bits ouf of the 128 bit encryption key."
    ""
    "Update takes place only when the appropriate bit in PLOAM_LOAD is written.",
#endif
    HSP_TX_ENC_CMAC_K2_ONU2_3_REG_OFFSET,
    0,
    0,
    102,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_TX_ENC_CMAC_K2_ONU2_3_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_ENC_CMAC_K2_DFLT_0
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_ENC_CMAC_K2_DFLT_0_FIELDS[] =
{
    &HSP_TX_ENC_CMAC_K2_DFLT_0_VALUE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_ENC_CMAC_K2_DFLT_0_REG = 
{
    "CMAC_K2_DFLT_0",
#if RU_INCLUDE_DESC
    "CMAC_K2_DEFAULT_0 Register",
    "Sets the value of 1st 32 bits of the the 256 bit encryption key."
    ""
    "Update takes place only when the appropriate bit in PLOAM_LOAD is written.",
#endif
    HSP_TX_ENC_CMAC_K2_DFLT_0_REG_OFFSET,
    0,
    0,
    103,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_TX_ENC_CMAC_K2_DFLT_0_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_ENC_CMAC_K2_DFLT_1
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_ENC_CMAC_K2_DFLT_1_FIELDS[] =
{
    &HSP_TX_ENC_CMAC_K2_DFLT_1_VALUE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_ENC_CMAC_K2_DFLT_1_REG = 
{
    "CMAC_K2_DFLT_1",
#if RU_INCLUDE_DESC
    "CMAC_K2_DEFAULT_1 Register",
    "Sets the value of 2nd 32 bits of the the 256 bit encryption key."
    ""
    "Update takes place only when the appropriate bit in PLOAM_LOAD is written.",
#endif
    HSP_TX_ENC_CMAC_K2_DFLT_1_REG_OFFSET,
    0,
    0,
    104,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_TX_ENC_CMAC_K2_DFLT_1_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_ENC_CMAC_K2_DFLT_2
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_ENC_CMAC_K2_DFLT_2_FIELDS[] =
{
    &HSP_TX_ENC_CMAC_K2_DFLT_2_VALUE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_ENC_CMAC_K2_DFLT_2_REG = 
{
    "CMAC_K2_DFLT_2",
#if RU_INCLUDE_DESC
    "CMAC_K2_DEFAULT_2 Register",
    "Sets the value of 3rd 32 bits of the the 256 bit encryption key."
    ""
    "Update takes place only when the appropriate bit in PLOAM_LOAD is written.",
#endif
    HSP_TX_ENC_CMAC_K2_DFLT_2_REG_OFFSET,
    0,
    0,
    105,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_TX_ENC_CMAC_K2_DFLT_2_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_ENC_CMAC_K2_DFLT_3
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_ENC_CMAC_K2_DFLT_3_FIELDS[] =
{
    &HSP_TX_ENC_CMAC_K2_DFLT_3_VALUE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_ENC_CMAC_K2_DFLT_3_REG = 
{
    "CMAC_K2_DFLT_3",
#if RU_INCLUDE_DESC
    "CMAC_K2_DEFAULT_3 Register",
    "Sets the value of 4th 32 bits of the the 256 bit encryption key."
    ""
    "Update takes place only when the appropriate bit in PLOAM_LOAD is written.",
#endif
    HSP_TX_ENC_CMAC_K2_DFLT_3_REG_OFFSET,
    0,
    0,
    106,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_TX_ENC_CMAC_K2_DFLT_3_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Block: HSP_TX_ENC
 ******************************************************************************/
static const ru_reg_rec *HSP_TX_ENC_REGS[] =
{
    &HSP_TX_ENC_KEY_CFG_ONU1_REG,
    &HSP_TX_ENC_KEY_CFG_ONU2_REG,
    &HSP_TX_ENC_PLOAM_LOAD_REG,
    &HSP_TX_ENC_CRYPTO_CNT_INC_CFG_REG,
    &HSP_TX_ENC_PYLD_ENC_KEY1_ONU1_REG,
    &HSP_TX_ENC_PYLD_ENC_KEY2_ONU1_REG,
    &HSP_TX_ENC_PYLD_ENC_KEY1_ONU2_REG,
    &HSP_TX_ENC_PYLD_ENC_KEY2_ONU2_REG,
    &HSP_TX_ENC_PLOAMIK_ONU1_REG,
    &HSP_TX_ENC_PLOAMIK_ONU2_REG,
    &HSP_TX_ENC_PLOAMIK_DFLT_REG,
    &HSP_TX_ENC_CMAC_K2_ONU1_0_REG,
    &HSP_TX_ENC_CMAC_K2_ONU1_1_REG,
    &HSP_TX_ENC_CMAC_K2_ONU1_2_REG,
    &HSP_TX_ENC_CMAC_K2_ONU1_3_REG,
    &HSP_TX_ENC_CMAC_K2_ONU2_0_REG,
    &HSP_TX_ENC_CMAC_K2_ONU2_1_REG,
    &HSP_TX_ENC_CMAC_K2_ONU2_2_REG,
    &HSP_TX_ENC_CMAC_K2_ONU2_3_REG,
    &HSP_TX_ENC_CMAC_K2_DFLT_0_REG,
    &HSP_TX_ENC_CMAC_K2_DFLT_1_REG,
    &HSP_TX_ENC_CMAC_K2_DFLT_2_REG,
    &HSP_TX_ENC_CMAC_K2_DFLT_3_REG,
};

unsigned long HSP_TX_ENC_ADDRS[] =
{
    0x80281000,
};

const ru_block_rec HSP_TX_ENC_BLOCK = 
{
    "HSP_TX_ENC",
    HSP_TX_ENC_ADDRS,
    1,
    23,
    HSP_TX_ENC_REGS
};

/* End of file HSP_TX_ENC.c */
