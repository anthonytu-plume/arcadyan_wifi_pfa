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
 * Field: HSP_TX_DEBUG_MISC_ALLOC_CFG_0_GRANT_SIZE
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_MISC_ALLOC_CFG_0_GRANT_SIZE_FIELD =
{
    "GRANT_SIZE",
#if RU_INCLUDE_DESC
    "grant_size",
    "Grant Size",
#endif
    HSP_TX_DEBUG_MISC_ALLOC_CFG_0_GRANT_SIZE_FIELD_MASK,
    0,
    HSP_TX_DEBUG_MISC_ALLOC_CFG_0_GRANT_SIZE_FIELD_WIDTH,
    HSP_TX_DEBUG_MISC_ALLOC_CFG_0_GRANT_SIZE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_MISC_ALLOC_CFG_0_START
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_MISC_ALLOC_CFG_0_START_FIELD =
{
    "START",
#if RU_INCLUDE_DESC
    "start",
    "Allocation start",
#endif
    HSP_TX_DEBUG_MISC_ALLOC_CFG_0_START_FIELD_MASK,
    0,
    HSP_TX_DEBUG_MISC_ALLOC_CFG_0_START_FIELD_WIDTH,
    HSP_TX_DEBUG_MISC_ALLOC_CFG_0_START_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_MISC_ALLOC_CFG_1_QU
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_MISC_ALLOC_CFG_1_QU_FIELD =
{
    "QU",
#if RU_INCLUDE_DESC
    "Queue",
    "Queue num up stream",
#endif
    HSP_TX_DEBUG_MISC_ALLOC_CFG_1_QU_FIELD_MASK,
    0,
    HSP_TX_DEBUG_MISC_ALLOC_CFG_1_QU_FIELD_WIDTH,
    HSP_TX_DEBUG_MISC_ALLOC_CFG_1_QU_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_MISC_ALLOC_CFG_1_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_MISC_ALLOC_CFG_1_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_TX_DEBUG_MISC_ALLOC_CFG_1_RESERVED0_FIELD_MASK,
    0,
    HSP_TX_DEBUG_MISC_ALLOC_CFG_1_RESERVED0_FIELD_WIDTH,
    HSP_TX_DEBUG_MISC_ALLOC_CFG_1_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_MISC_ALLOC_CFG_1_PLOAMU
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_MISC_ALLOC_CFG_1_PLOAMU_FIELD =
{
    "PLOAMU",
#if RU_INCLUDE_DESC
    "PLOAMu",
    "Ploam up stream flag",
#endif
    HSP_TX_DEBUG_MISC_ALLOC_CFG_1_PLOAMU_FIELD_MASK,
    0,
    HSP_TX_DEBUG_MISC_ALLOC_CFG_1_PLOAMU_FIELD_WIDTH,
    HSP_TX_DEBUG_MISC_ALLOC_CFG_1_PLOAMU_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_MISC_ALLOC_CFG_1_DBRU
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_MISC_ALLOC_CFG_1_DBRU_FIELD =
{
    "DBRU",
#if RU_INCLUDE_DESC
    "DBRu",
    "DBRu flag",
#endif
    HSP_TX_DEBUG_MISC_ALLOC_CFG_1_DBRU_FIELD_MASK,
    0,
    HSP_TX_DEBUG_MISC_ALLOC_CFG_1_DBRU_FIELD_WIDTH,
    HSP_TX_DEBUG_MISC_ALLOC_CFG_1_DBRU_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_MISC_ALLOC_CFG_1_FWI
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_MISC_ALLOC_CFG_1_FWI_FIELD =
{
    "FWI",
#if RU_INCLUDE_DESC
    "FWI",
    "Force Wakeup Indication",
#endif
    HSP_TX_DEBUG_MISC_ALLOC_CFG_1_FWI_FIELD_MASK,
    0,
    HSP_TX_DEBUG_MISC_ALLOC_CFG_1_FWI_FIELD_WIDTH,
    HSP_TX_DEBUG_MISC_ALLOC_CFG_1_FWI_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_MISC_ALLOC_CFG_1_RESERVED1
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_MISC_ALLOC_CFG_1_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_TX_DEBUG_MISC_ALLOC_CFG_1_RESERVED1_FIELD_MASK,
    0,
    HSP_TX_DEBUG_MISC_ALLOC_CFG_1_RESERVED1_FIELD_WIDTH,
    HSP_TX_DEBUG_MISC_ALLOC_CFG_1_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_MISC_ALLOC_CFG_1_PROFILE
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_MISC_ALLOC_CFG_1_PROFILE_FIELD =
{
    "PROFILE",
#if RU_INCLUDE_DESC
    "Porofile",
    "Profile number",
#endif
    HSP_TX_DEBUG_MISC_ALLOC_CFG_1_PROFILE_FIELD_MASK,
    0,
    HSP_TX_DEBUG_MISC_ALLOC_CFG_1_PROFILE_FIELD_WIDTH,
    HSP_TX_DEBUG_MISC_ALLOC_CFG_1_PROFILE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_MISC_ALLOC_CFG_1_RESERVED2
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_MISC_ALLOC_CFG_1_RESERVED2_FIELD =
{
    "RESERVED2",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_TX_DEBUG_MISC_ALLOC_CFG_1_RESERVED2_FIELD_MASK,
    0,
    HSP_TX_DEBUG_MISC_ALLOC_CFG_1_RESERVED2_FIELD_WIDTH,
    HSP_TX_DEBUG_MISC_ALLOC_CFG_1_RESERVED2_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_MISC_DATA_CFG_VALUE
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_MISC_DATA_CFG_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "value",
    "data to be send",
#endif
    HSP_TX_DEBUG_MISC_DATA_CFG_VALUE_FIELD_MASK,
    0,
    HSP_TX_DEBUG_MISC_DATA_CFG_VALUE_FIELD_WIDTH,
    HSP_TX_DEBUG_MISC_DATA_CFG_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_MISC_PD_CFG_PACKET_LEN
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_MISC_PD_CFG_PACKET_LEN_FIELD =
{
    "PACKET_LEN",
#if RU_INCLUDE_DESC
    "Packet_len",
    "Packet length in byte resolution.",
#endif
    HSP_TX_DEBUG_MISC_PD_CFG_PACKET_LEN_FIELD_MASK,
    0,
    HSP_TX_DEBUG_MISC_PD_CFG_PACKET_LEN_FIELD_WIDTH,
    HSP_TX_DEBUG_MISC_PD_CFG_PACKET_LEN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_MISC_PD_CFG_CRC
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_MISC_PD_CFG_CRC_FIELD =
{
    "CRC",
#if RU_INCLUDE_DESC
    "CRC",
    "Set if packet should include CRC",
#endif
    HSP_TX_DEBUG_MISC_PD_CFG_CRC_FIELD_MASK,
    0,
    HSP_TX_DEBUG_MISC_PD_CFG_CRC_FIELD_WIDTH,
    HSP_TX_DEBUG_MISC_PD_CFG_CRC_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_MISC_PD_CFG_ENC
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_MISC_PD_CFG_ENC_FIELD =
{
    "ENC",
#if RU_INCLUDE_DESC
    "ENC",
    "If set the packet will be encrypt",
#endif
    HSP_TX_DEBUG_MISC_PD_CFG_ENC_FIELD_MASK,
    0,
    HSP_TX_DEBUG_MISC_PD_CFG_ENC_FIELD_WIDTH,
    HSP_TX_DEBUG_MISC_PD_CFG_ENC_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_MISC_PD_CFG_PID
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_MISC_PD_CFG_PID_FIELD =
{
    "PID",
#if RU_INCLUDE_DESC
    "Port_ID",
    "Port ID of the packet",
#endif
    HSP_TX_DEBUG_MISC_PD_CFG_PID_FIELD_MASK,
    0,
    HSP_TX_DEBUG_MISC_PD_CFG_PID_FIELD_WIDTH,
    HSP_TX_DEBUG_MISC_PD_CFG_PID_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_MISC_FRM_CNT_0_VALUE
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_MISC_FRM_CNT_0_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "value",
    "bits 51:19 of the frame counter during MISC allocation",
#endif
    HSP_TX_DEBUG_MISC_FRM_CNT_0_VALUE_FIELD_MASK,
    0,
    HSP_TX_DEBUG_MISC_FRM_CNT_0_VALUE_FIELD_WIDTH,
    HSP_TX_DEBUG_MISC_FRM_CNT_0_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_MISC_FRM_CNT_1_VALUE
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_MISC_FRM_CNT_1_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "value",
    "bits 18:0 of the frame counter during MISC allocation",
#endif
    HSP_TX_DEBUG_MISC_FRM_CNT_1_VALUE_FIELD_MASK,
    0,
    HSP_TX_DEBUG_MISC_FRM_CNT_1_VALUE_FIELD_WIDTH,
    HSP_TX_DEBUG_MISC_FRM_CNT_1_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_MISC_FRM_CNT_1_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_MISC_FRM_CNT_1_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_TX_DEBUG_MISC_FRM_CNT_1_RESERVED0_FIELD_MASK,
    0,
    HSP_TX_DEBUG_MISC_FRM_CNT_1_RESERVED0_FIELD_WIDTH,
    HSP_TX_DEBUG_MISC_FRM_CNT_1_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_BIP_ERR_INJ_CFG_BIPENUM
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_BIP_ERR_INJ_CFG_BIPENUM_FIELD =
{
    "BIPENUM",
#if RU_INCLUDE_DESC
    "Bip_error_num",
    "Number of bursts in which the HW bip value will be xored with the BIP mask after setting the Bip_error_valid bit.",
#endif
    HSP_TX_DEBUG_BIP_ERR_INJ_CFG_BIPENUM_FIELD_MASK,
    0,
    HSP_TX_DEBUG_BIP_ERR_INJ_CFG_BIPENUM_FIELD_WIDTH,
    HSP_TX_DEBUG_BIP_ERR_INJ_CFG_BIPENUM_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_BIP_ERR_INJ_CFG_BIPEV
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_BIP_ERR_INJ_CFG_BIPEV_FIELD =
{
    "BIPEV",
#if RU_INCLUDE_DESC
    "Bip_error_valid",
    "BIP error valid. This bit is write clear."
    "When 1b1 is a request of generation of Bip_error_num errors."
    "When read, will indicate if thre are more errors to generate of that Bip_error_num where generated.",
#endif
    HSP_TX_DEBUG_BIP_ERR_INJ_CFG_BIPEV_FIELD_MASK,
    0,
    HSP_TX_DEBUG_BIP_ERR_INJ_CFG_BIPEV_FIELD_WIDTH,
    HSP_TX_DEBUG_BIP_ERR_INJ_CFG_BIPEV_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_BIP_ERR_INJ_CFG_BIPEF
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_BIP_ERR_INJ_CFG_BIPEF_FIELD =
{
    "BIPEF",
#if RU_INCLUDE_DESC
    "BIP_error_force",
    "BIP error force."
    "As long as this bit is set BIP errors are generated regardless to Bip_error_num or Bip_error_valid",
#endif
    HSP_TX_DEBUG_BIP_ERR_INJ_CFG_BIPEF_FIELD_MASK,
    0,
    HSP_TX_DEBUG_BIP_ERR_INJ_CFG_BIPEF_FIELD_WIDTH,
    HSP_TX_DEBUG_BIP_ERR_INJ_CFG_BIPEF_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_BIP_ERR_INJ_CFG_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_BIP_ERR_INJ_CFG_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_TX_DEBUG_BIP_ERR_INJ_CFG_RESERVED0_FIELD_MASK,
    0,
    HSP_TX_DEBUG_BIP_ERR_INJ_CFG_RESERVED0_FIELD_WIDTH,
    HSP_TX_DEBUG_BIP_ERR_INJ_CFG_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_BIP_ERR_INJ_MSK_BIPM
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_BIP_ERR_INJ_MSK_BIPM_FIELD =
{
    "BIPM",
#if RU_INCLUDE_DESC
    "Bip_error_mask",
    "BIP error mask",
#endif
    HSP_TX_DEBUG_BIP_ERR_INJ_MSK_BIPM_FIELD_MASK,
    0,
    HSP_TX_DEBUG_BIP_ERR_INJ_MSK_BIPM_FIELD_WIDTH,
    HSP_TX_DEBUG_BIP_ERR_INJ_MSK_BIPM_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_PLM0_RD_DATA_VALUE
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_PLM0_RD_DATA_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "value",
    "value",
#endif
    HSP_TX_DEBUG_PLM0_RD_DATA_VALUE_FIELD_MASK,
    0,
    HSP_TX_DEBUG_PLM0_RD_DATA_VALUE_FIELD_WIDTH,
    HSP_TX_DEBUG_PLM0_RD_DATA_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_DBG_DV_CTRL_MAN_DV
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_DBG_DV_CTRL_MAN_DV_FIELD =
{
    "MAN_DV",
#if RU_INCLUDE_DESC
    "MANUAL_DV",
    "Manual DV output. By setting this bit the DV is control by the bit DV in this register.",
#endif
    HSP_TX_DEBUG_DBG_DV_CTRL_MAN_DV_FIELD_MASK,
    0,
    HSP_TX_DEBUG_DBG_DV_CTRL_MAN_DV_FIELD_WIDTH,
    HSP_TX_DEBUG_DBG_DV_CTRL_MAN_DV_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_DBG_DV_CTRL_DV
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_DBG_DV_CTRL_DV_FIELD =
{
    "DV",
#if RU_INCLUDE_DESC
    "DV",
    "If MAN_DV is set then this bit controls if the 32 bits DV ouptut are all ones or all zeros.",
#endif
    HSP_TX_DEBUG_DBG_DV_CTRL_DV_FIELD_MASK,
    0,
    HSP_TX_DEBUG_DBG_DV_CTRL_DV_FIELD_WIDTH,
    HSP_TX_DEBUG_DBG_DV_CTRL_DV_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_DBG_DV_CTRL_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_DBG_DV_CTRL_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_TX_DEBUG_DBG_DV_CTRL_RESERVED0_FIELD_MASK,
    0,
    HSP_TX_DEBUG_DBG_DV_CTRL_RESERVED0_FIELD_WIDTH,
    HSP_TX_DEBUG_DBG_DV_CTRL_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_LST_SPR_FRM_CNT_VALUE
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_LST_SPR_FRM_CNT_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "value",
    "The register stores the 32 LSB of the super frame counter used for the TX data",
#endif
    HSP_TX_DEBUG_LST_SPR_FRM_CNT_VALUE_FIELD_MASK,
    0,
    HSP_TX_DEBUG_LST_SPR_FRM_CNT_VALUE_FIELD_WIDTH,
    HSP_TX_DEBUG_LST_SPR_FRM_CNT_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_ONU_TX_REV_YEAR
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_ONU_TX_REV_YEAR_FIELD =
{
    "YEAR",
#if RU_INCLUDE_DESC
    "year",
    "Year field of the date (decimal the read value shouldnt be translated from HEX to DEC)",
#endif
    HSP_TX_DEBUG_ONU_TX_REV_YEAR_FIELD_MASK,
    0,
    HSP_TX_DEBUG_ONU_TX_REV_YEAR_FIELD_WIDTH,
    HSP_TX_DEBUG_ONU_TX_REV_YEAR_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_ONU_TX_REV_MONTH
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_ONU_TX_REV_MONTH_FIELD =
{
    "MONTH",
#if RU_INCLUDE_DESC
    "month",
    "Month field of the date (decimal the read value shouldnt be translated from HEX to DEC)",
#endif
    HSP_TX_DEBUG_ONU_TX_REV_MONTH_FIELD_MASK,
    0,
    HSP_TX_DEBUG_ONU_TX_REV_MONTH_FIELD_WIDTH,
    HSP_TX_DEBUG_ONU_TX_REV_MONTH_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_ONU_TX_REV_DAY
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_ONU_TX_REV_DAY_FIELD =
{
    "DAY",
#if RU_INCLUDE_DESC
    "day",
    "day field of the date (decimal the read value shouldnt be translated from HEX to DEC)",
#endif
    HSP_TX_DEBUG_ONU_TX_REV_DAY_FIELD_MASK,
    0,
    HSP_TX_DEBUG_ONU_TX_REV_DAY_FIELD_WIDTH,
    HSP_TX_DEBUG_ONU_TX_REV_DAY_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_XGEM_HEAD_ERR_INJ_ERR_NUM
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_XGEM_HEAD_ERR_INJ_ERR_NUM_FIELD =
{
    "ERR_NUM",
#if RU_INCLUDE_DESC
    "error_num",
    "Number of XGEM headers in which the an error will be injected."
    "This number is relevant only if setting the error_valid bit.",
#endif
    HSP_TX_DEBUG_XGEM_HEAD_ERR_INJ_ERR_NUM_FIELD_MASK,
    0,
    HSP_TX_DEBUG_XGEM_HEAD_ERR_INJ_ERR_NUM_FIELD_WIDTH,
    HSP_TX_DEBUG_XGEM_HEAD_ERR_INJ_ERR_NUM_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_XGEM_HEAD_ERR_INJ_EF
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_XGEM_HEAD_ERR_INJ_EF_FIELD =
{
    "EF",
#if RU_INCLUDE_DESC
    "error_force",
    "Error force."
    "As long as this bit is set the configured will be injected into every XGEM header generated.",
#endif
    HSP_TX_DEBUG_XGEM_HEAD_ERR_INJ_EF_FIELD_MASK,
    0,
    HSP_TX_DEBUG_XGEM_HEAD_ERR_INJ_EF_FIELD_WIDTH,
    HSP_TX_DEBUG_XGEM_HEAD_ERR_INJ_EF_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_XGEM_HEAD_ERR_INJ_EV
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_XGEM_HEAD_ERR_INJ_EV_FIELD =
{
    "EV",
#if RU_INCLUDE_DESC
    "error_valid",
    "Error valid. This bit is write clear."
    "When set to 1, ENUM x XGEM headers will include the error."
    "When reading a value of one it means that not all errors were injected.",
#endif
    HSP_TX_DEBUG_XGEM_HEAD_ERR_INJ_EV_FIELD_MASK,
    0,
    HSP_TX_DEBUG_XGEM_HEAD_ERR_INJ_EV_FIELD_WIDTH,
    HSP_TX_DEBUG_XGEM_HEAD_ERR_INJ_EV_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_XGEM_HEAD_ERR_INJ_ETYPE
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_XGEM_HEAD_ERR_INJ_ETYPE_FIELD =
{
    "ETYPE",
#if RU_INCLUDE_DESC
    "error_type",
    "Configuration of the field that will be subjected to the error injection."
    ""
    "0 - HEC"
    "1 - LF"
    "2 - Port-ID"
    "3 - Key index"
    "4 - PLI"
    "",
#endif
    HSP_TX_DEBUG_XGEM_HEAD_ERR_INJ_ETYPE_FIELD_MASK,
    0,
    HSP_TX_DEBUG_XGEM_HEAD_ERR_INJ_ETYPE_FIELD_WIDTH,
    HSP_TX_DEBUG_XGEM_HEAD_ERR_INJ_ETYPE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_XGEM_HEAD_ERR_INJ_EMASK
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_XGEM_HEAD_ERR_INJ_EMASK_FIELD =
{
    "EMASK",
#if RU_INCLUDE_DESC
    "error_mask",
    "If error type = HEC, error_mask[13:0] bits are xored with the correct HEC result."
    ""
    "If error type = LF, error_mask[0] bit is xored with the correct LF bit."
    ""
    "If error type = Port-ID, error_mask[15:0] bits are used instead of the correct port-ID."
    ""
    "If error_type = PLI, error_mask[13:0] bits are use instead of the correct PLI"
    "",
#endif
    HSP_TX_DEBUG_XGEM_HEAD_ERR_INJ_EMASK_FIELD_MASK,
    0,
    HSP_TX_DEBUG_XGEM_HEAD_ERR_INJ_EMASK_FIELD_WIDTH,
    HSP_TX_DEBUG_XGEM_HEAD_ERR_INJ_EMASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_DIN_MATCH_VALUE
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_DIN_MATCH_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "value",
    "value to match on TM-US data",
#endif
    HSP_TX_DEBUG_DIN_MATCH_VALUE_FIELD_MASK,
    0,
    HSP_TX_DEBUG_DIN_MATCH_VALUE_FIELD_WIDTH,
    HSP_TX_DEBUG_DIN_MATCH_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_DOUT_MATCH_VALUE
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_DOUT_MATCH_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "value",
    "value to match on XGEM payload data",
#endif
    HSP_TX_DEBUG_DOUT_MATCH_VALUE_FIELD_MASK,
    0,
    HSP_TX_DEBUG_DOUT_MATCH_VALUE_FIELD_WIDTH,
    HSP_TX_DEBUG_DOUT_MATCH_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_DMATCH_STAT_DINM
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_DMATCH_STAT_DINM_FIELD =
{
    "DINM",
#if RU_INCLUDE_DESC
    "din_match",
    "data configured in din_match was spotted on the TM-US data input bus."
    "The value of the din_match is compared against each word of the 256 bit input from the TM",
#endif
    HSP_TX_DEBUG_DMATCH_STAT_DINM_FIELD_MASK,
    0,
    HSP_TX_DEBUG_DMATCH_STAT_DINM_FIELD_WIDTH,
    HSP_TX_DEBUG_DMATCH_STAT_DINM_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_DMATCH_STAT_DOUTM
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_DMATCH_STAT_DOUTM_FIELD =
{
    "DOUTM",
#if RU_INCLUDE_DESC
    "dout_match",
    "data configured in dout_match was spotted on the data out (before Scrambling and Encryption)"
    "The data configured in dout_match is compared against each word of the 128bit output.",
#endif
    HSP_TX_DEBUG_DMATCH_STAT_DOUTM_FIELD_MASK,
    0,
    HSP_TX_DEBUG_DMATCH_STAT_DOUTM_FIELD_WIDTH,
    HSP_TX_DEBUG_DMATCH_STAT_DOUTM_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_DMATCH_STAT_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_DMATCH_STAT_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_TX_DEBUG_DMATCH_STAT_RESERVED0_FIELD_MASK,
    0,
    HSP_TX_DEBUG_DMATCH_STAT_RESERVED0_FIELD_WIDTH,
    HSP_TX_DEBUG_DMATCH_STAT_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_XGEM_H0_ERR_MASK_VAL
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_XGEM_H0_ERR_MASK_VAL_FIELD =
{
    "VAL",
#if RU_INCLUDE_DESC
    "value",
    "the value to XOR with the first XGEM Header 0."
    "Each bit that is set will invert the XGEM header bit if error insertion is enabled.",
#endif
    HSP_TX_DEBUG_XGEM_H0_ERR_MASK_VAL_FIELD_MASK,
    0,
    HSP_TX_DEBUG_XGEM_H0_ERR_MASK_VAL_FIELD_WIDTH,
    HSP_TX_DEBUG_XGEM_H0_ERR_MASK_VAL_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_XGEM_H1_ERR_MASK_VAL
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_XGEM_H1_ERR_MASK_VAL_FIELD =
{
    "VAL",
#if RU_INCLUDE_DESC
    "value",
    "the value to XOR with the first XGEM Header 0."
    "Each bit that is set will invert the XGEM header bit if error insertion is enabled.",
#endif
    HSP_TX_DEBUG_XGEM_H1_ERR_MASK_VAL_FIELD_MASK,
    0,
    HSP_TX_DEBUG_XGEM_H1_ERR_MASK_VAL_FIELD_WIDTH,
    HSP_TX_DEBUG_XGEM_H1_ERR_MASK_VAL_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_MIC_CRYPTO_DIAG_SM4_OFLW_LATCH
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_MIC_CRYPTO_DIAG_SM4_OFLW_LATCH_FIELD =
{
    "SM4_OFLW_LATCH",
#if RU_INCLUDE_DESC
    "sm4_oflw_latch",
    "SM4 Over flow  latch",
#endif
    HSP_TX_DEBUG_MIC_CRYPTO_DIAG_SM4_OFLW_LATCH_FIELD_MASK,
    0,
    HSP_TX_DEBUG_MIC_CRYPTO_DIAG_SM4_OFLW_LATCH_FIELD_WIDTH,
    HSP_TX_DEBUG_MIC_CRYPTO_DIAG_SM4_OFLW_LATCH_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_MIC_CRYPTO_DIAG_CAM_OFLW_LATCH
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_MIC_CRYPTO_DIAG_CAM_OFLW_LATCH_FIELD =
{
    "CAM_OFLW_LATCH",
#if RU_INCLUDE_DESC
    "cam_oflw_latch",
    "CAM Over flow latch",
#endif
    HSP_TX_DEBUG_MIC_CRYPTO_DIAG_CAM_OFLW_LATCH_FIELD_MASK,
    0,
    HSP_TX_DEBUG_MIC_CRYPTO_DIAG_CAM_OFLW_LATCH_FIELD_WIDTH,
    HSP_TX_DEBUG_MIC_CRYPTO_DIAG_CAM_OFLW_LATCH_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_MIC_CRYPTO_DIAG_AES_OFLW_LATCH
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_MIC_CRYPTO_DIAG_AES_OFLW_LATCH_FIELD =
{
    "AES_OFLW_LATCH",
#if RU_INCLUDE_DESC
    "aes_oflw_latch",
    "AES Over flow latch",
#endif
    HSP_TX_DEBUG_MIC_CRYPTO_DIAG_AES_OFLW_LATCH_FIELD_MASK,
    0,
    HSP_TX_DEBUG_MIC_CRYPTO_DIAG_AES_OFLW_LATCH_FIELD_WIDTH,
    HSP_TX_DEBUG_MIC_CRYPTO_DIAG_AES_OFLW_LATCH_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_MIC_CRYPTO_DIAG_SM4_OFLW
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_MIC_CRYPTO_DIAG_SM4_OFLW_FIELD =
{
    "SM4_OFLW",
#if RU_INCLUDE_DESC
    "sm4_oflw",
    "SM4 Over flow",
#endif
    HSP_TX_DEBUG_MIC_CRYPTO_DIAG_SM4_OFLW_FIELD_MASK,
    0,
    HSP_TX_DEBUG_MIC_CRYPTO_DIAG_SM4_OFLW_FIELD_WIDTH,
    HSP_TX_DEBUG_MIC_CRYPTO_DIAG_SM4_OFLW_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_MIC_CRYPTO_DIAG_CAM_OFLW
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_MIC_CRYPTO_DIAG_CAM_OFLW_FIELD =
{
    "CAM_OFLW",
#if RU_INCLUDE_DESC
    "cam_oflw",
    "CAM Over flow",
#endif
    HSP_TX_DEBUG_MIC_CRYPTO_DIAG_CAM_OFLW_FIELD_MASK,
    0,
    HSP_TX_DEBUG_MIC_CRYPTO_DIAG_CAM_OFLW_FIELD_WIDTH,
    HSP_TX_DEBUG_MIC_CRYPTO_DIAG_CAM_OFLW_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_MIC_CRYPTO_DIAG_AES_OFLW
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_MIC_CRYPTO_DIAG_AES_OFLW_FIELD =
{
    "AES_OFLW",
#if RU_INCLUDE_DESC
    "aes_oflw",
    "AES Over flow",
#endif
    HSP_TX_DEBUG_MIC_CRYPTO_DIAG_AES_OFLW_FIELD_MASK,
    0,
    HSP_TX_DEBUG_MIC_CRYPTO_DIAG_AES_OFLW_FIELD_WIDTH,
    HSP_TX_DEBUG_MIC_CRYPTO_DIAG_AES_OFLW_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_MIC_CRYPTO_DIAG_AES_MACHINE_RDY
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_MIC_CRYPTO_DIAG_AES_MACHINE_RDY_FIELD =
{
    "AES_MACHINE_RDY",
#if RU_INCLUDE_DESC
    "aes_machine_rdy",
    "Each bit represents the readiness of an AES machine",
#endif
    HSP_TX_DEBUG_MIC_CRYPTO_DIAG_AES_MACHINE_RDY_FIELD_MASK,
    0,
    HSP_TX_DEBUG_MIC_CRYPTO_DIAG_AES_MACHINE_RDY_FIELD_WIDTH,
    HSP_TX_DEBUG_MIC_CRYPTO_DIAG_AES_MACHINE_RDY_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_MIC_CRYPTO_DIAG_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_MIC_CRYPTO_DIAG_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_TX_DEBUG_MIC_CRYPTO_DIAG_RESERVED0_FIELD_MASK,
    0,
    HSP_TX_DEBUG_MIC_CRYPTO_DIAG_RESERVED0_FIELD_WIDTH,
    HSP_TX_DEBUG_MIC_CRYPTO_DIAG_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_CRYPTO_DIAG_SM4_OFLW_LATCH
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_CRYPTO_DIAG_SM4_OFLW_LATCH_FIELD =
{
    "SM4_OFLW_LATCH",
#if RU_INCLUDE_DESC
    "sm4_oflw_latch",
    "SM4 Over flow  latch",
#endif
    HSP_TX_DEBUG_CRYPTO_DIAG_SM4_OFLW_LATCH_FIELD_MASK,
    0,
    HSP_TX_DEBUG_CRYPTO_DIAG_SM4_OFLW_LATCH_FIELD_WIDTH,
    HSP_TX_DEBUG_CRYPTO_DIAG_SM4_OFLW_LATCH_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_CRYPTO_DIAG_CAM_OFLW_LATCH
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_CRYPTO_DIAG_CAM_OFLW_LATCH_FIELD =
{
    "CAM_OFLW_LATCH",
#if RU_INCLUDE_DESC
    "cam_oflw_latch",
    "CAM Over flow latch",
#endif
    HSP_TX_DEBUG_CRYPTO_DIAG_CAM_OFLW_LATCH_FIELD_MASK,
    0,
    HSP_TX_DEBUG_CRYPTO_DIAG_CAM_OFLW_LATCH_FIELD_WIDTH,
    HSP_TX_DEBUG_CRYPTO_DIAG_CAM_OFLW_LATCH_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_CRYPTO_DIAG_AES_OFLW_LATCH
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_CRYPTO_DIAG_AES_OFLW_LATCH_FIELD =
{
    "AES_OFLW_LATCH",
#if RU_INCLUDE_DESC
    "aes_oflw_latch",
    "AES Over flow latch",
#endif
    HSP_TX_DEBUG_CRYPTO_DIAG_AES_OFLW_LATCH_FIELD_MASK,
    0,
    HSP_TX_DEBUG_CRYPTO_DIAG_AES_OFLW_LATCH_FIELD_WIDTH,
    HSP_TX_DEBUG_CRYPTO_DIAG_AES_OFLW_LATCH_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_CRYPTO_DIAG_SM4_OFLW
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_CRYPTO_DIAG_SM4_OFLW_FIELD =
{
    "SM4_OFLW",
#if RU_INCLUDE_DESC
    "sm4_oflw",
    "SM4 Over flow",
#endif
    HSP_TX_DEBUG_CRYPTO_DIAG_SM4_OFLW_FIELD_MASK,
    0,
    HSP_TX_DEBUG_CRYPTO_DIAG_SM4_OFLW_FIELD_WIDTH,
    HSP_TX_DEBUG_CRYPTO_DIAG_SM4_OFLW_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_CRYPTO_DIAG_CAM_OFLW
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_CRYPTO_DIAG_CAM_OFLW_FIELD =
{
    "CAM_OFLW",
#if RU_INCLUDE_DESC
    "cam_oflw",
    "CAM Over flow",
#endif
    HSP_TX_DEBUG_CRYPTO_DIAG_CAM_OFLW_FIELD_MASK,
    0,
    HSP_TX_DEBUG_CRYPTO_DIAG_CAM_OFLW_FIELD_WIDTH,
    HSP_TX_DEBUG_CRYPTO_DIAG_CAM_OFLW_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_CRYPTO_DIAG_AES_OFLW
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_CRYPTO_DIAG_AES_OFLW_FIELD =
{
    "AES_OFLW",
#if RU_INCLUDE_DESC
    "aes_oflw",
    "AES Over flow",
#endif
    HSP_TX_DEBUG_CRYPTO_DIAG_AES_OFLW_FIELD_MASK,
    0,
    HSP_TX_DEBUG_CRYPTO_DIAG_AES_OFLW_FIELD_WIDTH,
    HSP_TX_DEBUG_CRYPTO_DIAG_AES_OFLW_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_CRYPTO_DIAG_AES_MACHINE_RDY
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_CRYPTO_DIAG_AES_MACHINE_RDY_FIELD =
{
    "AES_MACHINE_RDY",
#if RU_INCLUDE_DESC
    "aes_machine_rdy",
    "Each bit represents the readiness of an AES machine",
#endif
    HSP_TX_DEBUG_CRYPTO_DIAG_AES_MACHINE_RDY_FIELD_MASK,
    0,
    HSP_TX_DEBUG_CRYPTO_DIAG_AES_MACHINE_RDY_FIELD_WIDTH,
    HSP_TX_DEBUG_CRYPTO_DIAG_AES_MACHINE_RDY_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_CRYPTO_DIAG_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_CRYPTO_DIAG_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_TX_DEBUG_CRYPTO_DIAG_RESERVED0_FIELD_MASK,
    0,
    HSP_TX_DEBUG_CRYPTO_DIAG_RESERVED0_FIELD_WIDTH,
    HSP_TX_DEBUG_CRYPTO_DIAG_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_PRBS_TX_CFG_TX_EN
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_PRBS_TX_CFG_TX_EN_FIELD =
{
    "TX_EN",
#if RU_INCLUDE_DESC
    "tx_en",
    "Enable PRBS Tx pattern generator."
    "When TX_EN is set low please set low also TX_ERR_INJ_EN.",
#endif
    HSP_TX_DEBUG_PRBS_TX_CFG_TX_EN_FIELD_MASK,
    0,
    HSP_TX_DEBUG_PRBS_TX_CFG_TX_EN_FIELD_WIDTH,
    HSP_TX_DEBUG_PRBS_TX_CFG_TX_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_PRBS_TX_CFG_TX_BIT_SWAP_EN
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_PRBS_TX_CFG_TX_BIT_SWAP_EN_FIELD =
{
    "TX_BIT_SWAP_EN",
#if RU_INCLUDE_DESC
    "tx_bit_swap_en",
    "Enable data output bit swapping",
#endif
    HSP_TX_DEBUG_PRBS_TX_CFG_TX_BIT_SWAP_EN_FIELD_MASK,
    0,
    HSP_TX_DEBUG_PRBS_TX_CFG_TX_BIT_SWAP_EN_FIELD_WIDTH,
    HSP_TX_DEBUG_PRBS_TX_CFG_TX_BIT_SWAP_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_PRBS_TX_CFG_TX_BIT_INV_EN
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_PRBS_TX_CFG_TX_BIT_INV_EN_FIELD =
{
    "TX_BIT_INV_EN",
#if RU_INCLUDE_DESC
    "tx_bit_inv_en",
    "Enable data output bit inversion",
#endif
    HSP_TX_DEBUG_PRBS_TX_CFG_TX_BIT_INV_EN_FIELD_MASK,
    0,
    HSP_TX_DEBUG_PRBS_TX_CFG_TX_BIT_INV_EN_FIELD_WIDTH,
    HSP_TX_DEBUG_PRBS_TX_CFG_TX_BIT_INV_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_PRBS_TX_CFG_TX_FIXED_PAT_EN
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_PRBS_TX_CFG_TX_FIXED_PAT_EN_FIELD =
{
    "TX_FIXED_PAT_EN",
#if RU_INCLUDE_DESC
    "tx_fixed_pat_en",
    "Enable fixed pattern output",
#endif
    HSP_TX_DEBUG_PRBS_TX_CFG_TX_FIXED_PAT_EN_FIELD_MASK,
    0,
    HSP_TX_DEBUG_PRBS_TX_CFG_TX_FIXED_PAT_EN_FIELD_WIDTH,
    HSP_TX_DEBUG_PRBS_TX_CFG_TX_FIXED_PAT_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_PRBS_TX_CFG_TX_ERR_INJ_EN
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_PRBS_TX_CFG_TX_ERR_INJ_EN_FIELD =
{
    "TX_ERR_INJ_EN",
#if RU_INCLUDE_DESC
    "tx_err_inj_en",
    "Enable error injection on PRBS pattern."
    "Use Mask1 and MAsk2 for error pattern.",
#endif
    HSP_TX_DEBUG_PRBS_TX_CFG_TX_ERR_INJ_EN_FIELD_MASK,
    0,
    HSP_TX_DEBUG_PRBS_TX_CFG_TX_ERR_INJ_EN_FIELD_WIDTH,
    HSP_TX_DEBUG_PRBS_TX_CFG_TX_ERR_INJ_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_PRBS_TX_CFG_TX_ERR_INJ_PERIODIC_EN
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_PRBS_TX_CFG_TX_ERR_INJ_PERIODIC_EN_FIELD =
{
    "TX_ERR_INJ_PERIODIC_EN",
#if RU_INCLUDE_DESC
    "tx_err_inj_periodic_en",
    "Enable periodic error injection",
#endif
    HSP_TX_DEBUG_PRBS_TX_CFG_TX_ERR_INJ_PERIODIC_EN_FIELD_MASK,
    0,
    HSP_TX_DEBUG_PRBS_TX_CFG_TX_ERR_INJ_PERIODIC_EN_FIELD_WIDTH,
    HSP_TX_DEBUG_PRBS_TX_CFG_TX_ERR_INJ_PERIODIC_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_PRBS_TX_CFG_TX_ERR_MASK1_MASK2_INTERLEAVED_EN
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_PRBS_TX_CFG_TX_ERR_MASK1_MASK2_INTERLEAVED_EN_FIELD =
{
    "TX_ERR_MASK1_MASK2_INTERLEAVED_EN",
#if RU_INCLUDE_DESC
    "tx_err_mask1_mask2_interleaved_en",
    "Enable interleaving between mask1 and mask2",
#endif
    HSP_TX_DEBUG_PRBS_TX_CFG_TX_ERR_MASK1_MASK2_INTERLEAVED_EN_FIELD_MASK,
    0,
    HSP_TX_DEBUG_PRBS_TX_CFG_TX_ERR_MASK1_MASK2_INTERLEAVED_EN_FIELD_WIDTH,
    HSP_TX_DEBUG_PRBS_TX_CFG_TX_ERR_MASK1_MASK2_INTERLEAVED_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_PRBS_TX_CFG_TX_ERR_INJ_FIXED_COMBINED_EN
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_PRBS_TX_CFG_TX_ERR_INJ_FIXED_COMBINED_EN_FIELD =
{
    "TX_ERR_INJ_FIXED_COMBINED_EN",
#if RU_INCLUDE_DESC
    "tx_err_inj_fixed_combined_en",
    "Enable for combined fixed pattern and PRBS."
    "PRBS_TX_ERR_MASK1 is used for choosing which bits are driven by fixed pattern and which bits are driven by PRBS value.",
#endif
    HSP_TX_DEBUG_PRBS_TX_CFG_TX_ERR_INJ_FIXED_COMBINED_EN_FIELD_MASK,
    0,
    HSP_TX_DEBUG_PRBS_TX_CFG_TX_ERR_INJ_FIXED_COMBINED_EN_FIELD_WIDTH,
    HSP_TX_DEBUG_PRBS_TX_CFG_TX_ERR_INJ_FIXED_COMBINED_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_PRBS_TX_CFG_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_PRBS_TX_CFG_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_TX_DEBUG_PRBS_TX_CFG_RESERVED0_FIELD_MASK,
    0,
    HSP_TX_DEBUG_PRBS_TX_CFG_RESERVED0_FIELD_WIDTH,
    HSP_TX_DEBUG_PRBS_TX_CFG_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_PRBS_TX_CFG_TX_POLY
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_PRBS_TX_CFG_TX_POLY_FIELD =
{
    "TX_POLY",
#if RU_INCLUDE_DESC
    "tx_poly",
    "configure the PRBS polynomial:"
    ""
    "0 = PRBS7"
    "1 = PRBS9"
    "2 = PRBS11"
    "3 = PRBS15"
    "4 = PRBS23"
    "5 = PRBS31"
    "6 = PRBS58",
#endif
    HSP_TX_DEBUG_PRBS_TX_CFG_TX_POLY_FIELD_MASK,
    0,
    HSP_TX_DEBUG_PRBS_TX_CFG_TX_POLY_FIELD_WIDTH,
    HSP_TX_DEBUG_PRBS_TX_CFG_TX_POLY_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_PRBS_TX_CFG_RESERVED1
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_PRBS_TX_CFG_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_TX_DEBUG_PRBS_TX_CFG_RESERVED1_FIELD_MASK,
    0,
    HSP_TX_DEBUG_PRBS_TX_CFG_RESERVED1_FIELD_WIDTH,
    HSP_TX_DEBUG_PRBS_TX_CFG_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_PRBS_TX_SEED_SEED
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_PRBS_TX_SEED_SEED_FIELD =
{
    "SEED",
#if RU_INCLUDE_DESC
    "seed",
    "seed value",
#endif
    HSP_TX_DEBUG_PRBS_TX_SEED_SEED_FIELD_MASK,
    0,
    HSP_TX_DEBUG_PRBS_TX_SEED_SEED_FIELD_WIDTH,
    HSP_TX_DEBUG_PRBS_TX_SEED_SEED_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_PRBS_TX_FIXED_PAT_VAL
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_PRBS_TX_FIXED_PAT_VAL_FIELD =
{
    "VAL",
#if RU_INCLUDE_DESC
    "val",
    "fixed pattern",
#endif
    HSP_TX_DEBUG_PRBS_TX_FIXED_PAT_VAL_FIELD_MASK,
    0,
    HSP_TX_DEBUG_PRBS_TX_FIXED_PAT_VAL_FIELD_WIDTH,
    HSP_TX_DEBUG_PRBS_TX_FIXED_PAT_VAL_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_PRBS_TX_ERR_MASK1_VAL
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_PRBS_TX_ERR_MASK1_VAL_FIELD =
{
    "VAL",
#if RU_INCLUDE_DESC
    "val",
    "ERROR MASK",
#endif
    HSP_TX_DEBUG_PRBS_TX_ERR_MASK1_VAL_FIELD_MASK,
    0,
    HSP_TX_DEBUG_PRBS_TX_ERR_MASK1_VAL_FIELD_WIDTH,
    HSP_TX_DEBUG_PRBS_TX_ERR_MASK1_VAL_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_PRBS_TX_ERR_MASK2_VAL
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_PRBS_TX_ERR_MASK2_VAL_FIELD =
{
    "VAL",
#if RU_INCLUDE_DESC
    "val",
    "ERROR MASK",
#endif
    HSP_TX_DEBUG_PRBS_TX_ERR_MASK2_VAL_FIELD_MASK,
    0,
    HSP_TX_DEBUG_PRBS_TX_ERR_MASK2_VAL_FIELD_WIDTH,
    HSP_TX_DEBUG_PRBS_TX_ERR_MASK2_VAL_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_PRBS_TX_ERR_MASK1_NUM_WORDS_VAL
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_PRBS_TX_ERR_MASK1_NUM_WORDS_VAL_FIELD =
{
    "VAL",
#if RU_INCLUDE_DESC
    "val",
    "ERROR MASK",
#endif
    HSP_TX_DEBUG_PRBS_TX_ERR_MASK1_NUM_WORDS_VAL_FIELD_MASK,
    0,
    HSP_TX_DEBUG_PRBS_TX_ERR_MASK1_NUM_WORDS_VAL_FIELD_WIDTH,
    HSP_TX_DEBUG_PRBS_TX_ERR_MASK1_NUM_WORDS_VAL_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_PRBS_TX_ERR_MASK2_NUM_WORDS_VAL
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_PRBS_TX_ERR_MASK2_NUM_WORDS_VAL_FIELD =
{
    "VAL",
#if RU_INCLUDE_DESC
    "val",
    "ERROR MASK",
#endif
    HSP_TX_DEBUG_PRBS_TX_ERR_MASK2_NUM_WORDS_VAL_FIELD_MASK,
    0,
    HSP_TX_DEBUG_PRBS_TX_ERR_MASK2_NUM_WORDS_VAL_FIELD_WIDTH,
    HSP_TX_DEBUG_PRBS_TX_ERR_MASK2_NUM_WORDS_VAL_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_TX_DEBUG_PRBS_TX_ERR_ACC_VAL
 ******************************************************************************/
const ru_field_rec HSP_TX_DEBUG_PRBS_TX_ERR_ACC_VAL_FIELD =
{
    "VAL",
#if RU_INCLUDE_DESC
    "val",
    "ERROR MASK",
#endif
    HSP_TX_DEBUG_PRBS_TX_ERR_ACC_VAL_FIELD_MASK,
    0,
    HSP_TX_DEBUG_PRBS_TX_ERR_ACC_VAL_FIELD_WIDTH,
    HSP_TX_DEBUG_PRBS_TX_ERR_ACC_VAL_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

#endif /* RU_INCLUDE_FIELD_DB */

/******************************************************************************
 * Register: HSP_TX_DEBUG_MISC_ALLOC_CFG_0
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_DEBUG_MISC_ALLOC_CFG_0_FIELDS[] =
{
    &HSP_TX_DEBUG_MISC_ALLOC_CFG_0_GRANT_SIZE_FIELD,
    &HSP_TX_DEBUG_MISC_ALLOC_CFG_0_START_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_DEBUG_MISC_ALLOC_CFG_0_REG = 
{
    "MISC_ALLOC_CFG_0",
#if RU_INCLUDE_DESC
    "MISC_ALLOC_CONFIG_0 Register",
    "This register defines StartTime and GrantSize of misc allocation. This register can be updated only when TX is disabled.",
#endif
    HSP_TX_DEBUG_MISC_ALLOC_CFG_0_REG_OFFSET,
    0,
    0,
    116,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    HSP_TX_DEBUG_MISC_ALLOC_CFG_0_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_DEBUG_MISC_ALLOC_CFG_1
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_DEBUG_MISC_ALLOC_CFG_1_FIELDS[] =
{
    &HSP_TX_DEBUG_MISC_ALLOC_CFG_1_QU_FIELD,
    &HSP_TX_DEBUG_MISC_ALLOC_CFG_1_RESERVED0_FIELD,
    &HSP_TX_DEBUG_MISC_ALLOC_CFG_1_PLOAMU_FIELD,
    &HSP_TX_DEBUG_MISC_ALLOC_CFG_1_DBRU_FIELD,
    &HSP_TX_DEBUG_MISC_ALLOC_CFG_1_FWI_FIELD,
    &HSP_TX_DEBUG_MISC_ALLOC_CFG_1_RESERVED1_FIELD,
    &HSP_TX_DEBUG_MISC_ALLOC_CFG_1_PROFILE_FIELD,
    &HSP_TX_DEBUG_MISC_ALLOC_CFG_1_RESERVED2_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_DEBUG_MISC_ALLOC_CFG_1_REG = 
{
    "MISC_ALLOC_CFG_1",
#if RU_INCLUDE_DESC
    "MISC_ALLOC_CONFIG_1 Register",
    "This register defines misc access flags and queue. This register can be updated only when TX is disabled.",
#endif
    HSP_TX_DEBUG_MISC_ALLOC_CFG_1_REG_OFFSET,
    0,
    0,
    117,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    8,
    HSP_TX_DEBUG_MISC_ALLOC_CFG_1_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_DEBUG_MISC_DATA_CFG
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_DEBUG_MISC_DATA_CFG_FIELDS[] =
{
    &HSP_TX_DEBUG_MISC_DATA_CFG_VALUE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_DEBUG_MISC_DATA_CFG_REG = 
{
    "MISC_DATA_CFG",
#if RU_INCLUDE_DESC
    "MISC_DATA_CONFIG Register",
    "Misc data transmission configuration."
    "The misc data is sent instead of the TMs or Loopback data."
    "This register should be configured prior to enabling ONU-TX."
    "",
#endif
    HSP_TX_DEBUG_MISC_DATA_CFG_REG_OFFSET,
    0,
    0,
    118,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_TX_DEBUG_MISC_DATA_CFG_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_DEBUG_MISC_PD_CFG
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_DEBUG_MISC_PD_CFG_FIELDS[] =
{
    &HSP_TX_DEBUG_MISC_PD_CFG_PACKET_LEN_FIELD,
    &HSP_TX_DEBUG_MISC_PD_CFG_CRC_FIELD,
    &HSP_TX_DEBUG_MISC_PD_CFG_ENC_FIELD,
    &HSP_TX_DEBUG_MISC_PD_CFG_PID_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_DEBUG_MISC_PD_CFG_REG = 
{
    "MISC_PD_CFG",
#if RU_INCLUDE_DESC
    "MISC_PD_CONFIG Register",
    "This register defines misc Packet descriptor that is used in the case that MISC_DATA_EN is set",
#endif
    HSP_TX_DEBUG_MISC_PD_CFG_REG_OFFSET,
    0,
    0,
    119,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    4,
    HSP_TX_DEBUG_MISC_PD_CFG_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_DEBUG_MISC_FRM_CNT_0
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_DEBUG_MISC_FRM_CNT_0_FIELDS[] =
{
    &HSP_TX_DEBUG_MISC_FRM_CNT_0_VALUE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_DEBUG_MISC_FRM_CNT_0_REG = 
{
    "MISC_FRM_CNT_0",
#if RU_INCLUDE_DESC
    "MISC_FRAME_COUNT_0 Register",
    "MSB part of the MISC frame counter."
    "Replace the ONU-RXs frame counter when MISC allocation is enabled",
#endif
    HSP_TX_DEBUG_MISC_FRM_CNT_0_REG_OFFSET,
    0,
    0,
    120,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_TX_DEBUG_MISC_FRM_CNT_0_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_DEBUG_MISC_FRM_CNT_1
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_DEBUG_MISC_FRM_CNT_1_FIELDS[] =
{
    &HSP_TX_DEBUG_MISC_FRM_CNT_1_VALUE_FIELD,
    &HSP_TX_DEBUG_MISC_FRM_CNT_1_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_DEBUG_MISC_FRM_CNT_1_REG = 
{
    "MISC_FRM_CNT_1",
#if RU_INCLUDE_DESC
    "MISC_FRAME_COUNT_1 Register",
    "LSB part of the MISC frame counter."
    "Replace the ONU-RXs frame counter when MISC allocation is enabled",
#endif
    HSP_TX_DEBUG_MISC_FRM_CNT_1_REG_OFFSET,
    0,
    0,
    121,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    HSP_TX_DEBUG_MISC_FRM_CNT_1_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_DEBUG_BIP_ERR_INJ_CFG
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_DEBUG_BIP_ERR_INJ_CFG_FIELDS[] =
{
    &HSP_TX_DEBUG_BIP_ERR_INJ_CFG_BIPENUM_FIELD,
    &HSP_TX_DEBUG_BIP_ERR_INJ_CFG_BIPEV_FIELD,
    &HSP_TX_DEBUG_BIP_ERR_INJ_CFG_BIPEF_FIELD,
    &HSP_TX_DEBUG_BIP_ERR_INJ_CFG_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_DEBUG_BIP_ERR_INJ_CFG_REG = 
{
    "BIP_ERR_INJ_CFG",
#if RU_INCLUDE_DESC
    "BIP_ERROR_INJECTION_CONFIG Register",
    "Enables injection of bip errors using a BIP mask. The SW has two options of operation. One is to use BIPEF (Bip Error Force) field. The SW can set/clear this bit. When set to  one the BIP error will be set in each burst BIP. The second option is to use BIPEV field. The SW can only set this field to one and the HW can only clear this bit to zero after BIPENUN burst errors were injected. This register can be modified only when TX is disabled.",
#endif
    HSP_TX_DEBUG_BIP_ERR_INJ_CFG_REG_OFFSET,
    0,
    0,
    122,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    4,
    HSP_TX_DEBUG_BIP_ERR_INJ_CFG_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_DEBUG_BIP_ERR_INJ_MSK
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_DEBUG_BIP_ERR_INJ_MSK_FIELDS[] =
{
    &HSP_TX_DEBUG_BIP_ERR_INJ_MSK_BIPM_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_DEBUG_BIP_ERR_INJ_MSK_REG = 
{
    "BIP_ERR_INJ_MSK",
#if RU_INCLUDE_DESC
    "BIP_ERROR_INJECTION_MASK Register",
    "Error injection Mask",
#endif
    HSP_TX_DEBUG_BIP_ERR_INJ_MSK_REG_OFFSET,
    0,
    0,
    123,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_TX_DEBUG_BIP_ERR_INJ_MSK_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_DEBUG_PLM0_RD_DATA
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_DEBUG_PLM0_RD_DATA_FIELDS[] =
{
    &HSP_TX_DEBUG_PLM0_RD_DATA_VALUE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_DEBUG_PLM0_RD_DATA_REG = 
{
    "PLM0_RD_DATA",
#if RU_INCLUDE_DESC
    "PLOAM_0_READ_DATA %i Register",
    "An array of 48 registers (FIFO of 4 entries each 12 words) that enables reading the content of the PLOAM 0 FIFO.",
#endif
    HSP_TX_DEBUG_PLM0_RD_DATA_REG_OFFSET,
    HSP_TX_DEBUG_PLM0_RD_DATA_REG_RAM_CNT,
    4,
    124,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_TX_DEBUG_PLM0_RD_DATA_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_DEBUG_DBG_DV_CTRL
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_DEBUG_DBG_DV_CTRL_FIELDS[] =
{
    &HSP_TX_DEBUG_DBG_DV_CTRL_MAN_DV_FIELD,
    &HSP_TX_DEBUG_DBG_DV_CTRL_DV_FIELD,
    &HSP_TX_DEBUG_DBG_DV_CTRL_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_DEBUG_DBG_DV_CTRL_REG = 
{
    "DBG_DV_CTRL",
#if RU_INCLUDE_DESC
    "DEBUG_DATA_VALID_CONTROL Register",
    "Enable manual control over the 32 bits DV output for Debug.",
#endif
    HSP_TX_DEBUG_DBG_DV_CTRL_REG_OFFSET,
    0,
    0,
    125,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    HSP_TX_DEBUG_DBG_DV_CTRL_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_DEBUG_LST_SPR_FRM_CNT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_DEBUG_LST_SPR_FRM_CNT_FIELDS[] =
{
    &HSP_TX_DEBUG_LST_SPR_FRM_CNT_VALUE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_DEBUG_LST_SPR_FRM_CNT_REG = 
{
    "LST_SPR_FRM_CNT",
#if RU_INCLUDE_DESC
    "LAST_SUPER_FRAME_COUNT Register",
    "The register stores the 32 LSB of the super frame counter used for the TX data",
#endif
    HSP_TX_DEBUG_LST_SPR_FRM_CNT_REG_OFFSET,
    0,
    0,
    126,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_TX_DEBUG_LST_SPR_FRM_CNT_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_DEBUG_ONU_TX_REV
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_DEBUG_ONU_TX_REV_FIELDS[] =
{
    &HSP_TX_DEBUG_ONU_TX_REV_YEAR_FIELD,
    &HSP_TX_DEBUG_ONU_TX_REV_MONTH_FIELD,
    &HSP_TX_DEBUG_ONU_TX_REV_DAY_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_DEBUG_ONU_TX_REV_REG = 
{
    "ONU_TX_REV",
#if RU_INCLUDE_DESC
    "ONU_TX_REVISION Register",
    "The register stores the date of the verilog",
#endif
    HSP_TX_DEBUG_ONU_TX_REV_REG_OFFSET,
    0,
    0,
    127,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    HSP_TX_DEBUG_ONU_TX_REV_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_DEBUG_XGEM_HEAD_ERR_INJ
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_DEBUG_XGEM_HEAD_ERR_INJ_FIELDS[] =
{
    &HSP_TX_DEBUG_XGEM_HEAD_ERR_INJ_ERR_NUM_FIELD,
    &HSP_TX_DEBUG_XGEM_HEAD_ERR_INJ_EF_FIELD,
    &HSP_TX_DEBUG_XGEM_HEAD_ERR_INJ_EV_FIELD,
    &HSP_TX_DEBUG_XGEM_HEAD_ERR_INJ_ETYPE_FIELD,
    &HSP_TX_DEBUG_XGEM_HEAD_ERR_INJ_EMASK_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_DEBUG_XGEM_HEAD_ERR_INJ_REG = 
{
    "XGEM_HEAD_ERR_INJ",
#if RU_INCLUDE_DESC
    "XGEM_HEADER_ERROR_INJECTION_CONFIG Register",
    "Enables injection of the fallowing errors in XGEM headers:"
    "- Wrong PLI"
    "- HEC Errors"
    "- Last Fragment indication"
    ""
    "The SW has two options of operation. One is to use XGEMEF (XGEM Error Force) field. When forcing error, errors will be insterted into every XGEM according to the XGEM_FEILD."
    ""
    "The second option is to use XGEMEV field. The SW can only set this field to one and the HW can only clear this bit to zero after XGEMENUN XGEMs will e be modified to include the error.",
#endif
    HSP_TX_DEBUG_XGEM_HEAD_ERR_INJ_REG_OFFSET,
    0,
    0,
    128,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    5,
    HSP_TX_DEBUG_XGEM_HEAD_ERR_INJ_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_DEBUG_DIN_MATCH
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_DEBUG_DIN_MATCH_FIELDS[] =
{
    &HSP_TX_DEBUG_DIN_MATCH_VALUE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_DEBUG_DIN_MATCH_REG = 
{
    "DIN_MATCH",
#if RU_INCLUDE_DESC
    "DIN_MATCH Register",
    "If the configured data in this register input from the TM US (on any of the 8 X 32bits), a The status bit data_match_status is set.",
#endif
    HSP_TX_DEBUG_DIN_MATCH_REG_OFFSET,
    0,
    0,
    129,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_TX_DEBUG_DIN_MATCH_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_DEBUG_DOUT_MATCH
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_DEBUG_DOUT_MATCH_FIELDS[] =
{
    &HSP_TX_DEBUG_DOUT_MATCH_VALUE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_DEBUG_DOUT_MATCH_REG = 
{
    "DOUT_MATCH",
#if RU_INCLUDE_DESC
    "DOUT_MATCH Register",
    "If the configured data in this register outputs from the MAC (before encryption and scrambling)"
    "A status bit data_match_status is set."
    "The data_match_status register is updated when a match accures.",
#endif
    HSP_TX_DEBUG_DOUT_MATCH_REG_OFFSET,
    0,
    0,
    130,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_TX_DEBUG_DOUT_MATCH_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_DEBUG_DMATCH_STAT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_DEBUG_DMATCH_STAT_FIELDS[] =
{
    &HSP_TX_DEBUG_DMATCH_STAT_DINM_FIELD,
    &HSP_TX_DEBUG_DMATCH_STAT_DOUTM_FIELD,
    &HSP_TX_DEBUG_DMATCH_STAT_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_DEBUG_DMATCH_STAT_REG = 
{
    "DMATCH_STAT",
#if RU_INCLUDE_DESC
    "DATA_MATCH_STATUS Register",
    "Data match status bit are set if there is a match on din_match (data in from the TM) or dout_match (output form the XGEMSAR)."
    ""
    "This register is cleared if read or write."
    ""
    "because of reset values of zero in the din_match and dout_match it is likely that there will be a match already after reset. So after configureing the din_match and dout_match this register should be read in order to clear it.",
#endif
    HSP_TX_DEBUG_DMATCH_STAT_REG_OFFSET,
    0,
    0,
    131,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    HSP_TX_DEBUG_DMATCH_STAT_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_DEBUG_XGEM_H0_ERR_MASK
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_DEBUG_XGEM_H0_ERR_MASK_FIELDS[] =
{
    &HSP_TX_DEBUG_XGEM_H0_ERR_MASK_VAL_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_DEBUG_XGEM_H0_ERR_MASK_REG = 
{
    "XGEM_H0_ERR_MASK",
#if RU_INCLUDE_DESC
    "XGEM_HEADER0_ERR_MASK Register",
    "The register value is XORed with the First word of the XGEM header, enabling error insertion per bit.",
#endif
    HSP_TX_DEBUG_XGEM_H0_ERR_MASK_REG_OFFSET,
    0,
    0,
    132,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_TX_DEBUG_XGEM_H0_ERR_MASK_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_DEBUG_XGEM_H1_ERR_MASK
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_DEBUG_XGEM_H1_ERR_MASK_FIELDS[] =
{
    &HSP_TX_DEBUG_XGEM_H1_ERR_MASK_VAL_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_DEBUG_XGEM_H1_ERR_MASK_REG = 
{
    "XGEM_H1_ERR_MASK",
#if RU_INCLUDE_DESC
    "XGEM_HEADER1_ERR_MASK Register",
    "The register value is XORed with the Second word of the XGEM header, enabling error insertion per bit.",
#endif
    HSP_TX_DEBUG_XGEM_H1_ERR_MASK_REG_OFFSET,
    0,
    0,
    133,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_TX_DEBUG_XGEM_H1_ERR_MASK_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_DEBUG_MIC_CRYPTO_DIAG
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_DEBUG_MIC_CRYPTO_DIAG_FIELDS[] =
{
    &HSP_TX_DEBUG_MIC_CRYPTO_DIAG_SM4_OFLW_LATCH_FIELD,
    &HSP_TX_DEBUG_MIC_CRYPTO_DIAG_CAM_OFLW_LATCH_FIELD,
    &HSP_TX_DEBUG_MIC_CRYPTO_DIAG_AES_OFLW_LATCH_FIELD,
    &HSP_TX_DEBUG_MIC_CRYPTO_DIAG_SM4_OFLW_FIELD,
    &HSP_TX_DEBUG_MIC_CRYPTO_DIAG_CAM_OFLW_FIELD,
    &HSP_TX_DEBUG_MIC_CRYPTO_DIAG_AES_OFLW_FIELD,
    &HSP_TX_DEBUG_MIC_CRYPTO_DIAG_AES_MACHINE_RDY_FIELD,
    &HSP_TX_DEBUG_MIC_CRYPTO_DIAG_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_DEBUG_MIC_CRYPTO_DIAG_REG = 
{
    "MIC_CRYPTO_DIAG",
#if RU_INCLUDE_DESC
    "CRYPTO_DIAG_FOR_MIC Register",
    "Read value of the MICs Crypto diagnostic"
    "logic",
#endif
    HSP_TX_DEBUG_MIC_CRYPTO_DIAG_REG_OFFSET,
    0,
    0,
    134,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    8,
    HSP_TX_DEBUG_MIC_CRYPTO_DIAG_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_DEBUG_CRYPTO_DIAG
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_DEBUG_CRYPTO_DIAG_FIELDS[] =
{
    &HSP_TX_DEBUG_CRYPTO_DIAG_SM4_OFLW_LATCH_FIELD,
    &HSP_TX_DEBUG_CRYPTO_DIAG_CAM_OFLW_LATCH_FIELD,
    &HSP_TX_DEBUG_CRYPTO_DIAG_AES_OFLW_LATCH_FIELD,
    &HSP_TX_DEBUG_CRYPTO_DIAG_SM4_OFLW_FIELD,
    &HSP_TX_DEBUG_CRYPTO_DIAG_CAM_OFLW_FIELD,
    &HSP_TX_DEBUG_CRYPTO_DIAG_AES_OFLW_FIELD,
    &HSP_TX_DEBUG_CRYPTO_DIAG_AES_MACHINE_RDY_FIELD,
    &HSP_TX_DEBUG_CRYPTO_DIAG_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_DEBUG_CRYPTO_DIAG_REG = 
{
    "CRYPTO_DIAG",
#if RU_INCLUDE_DESC
    "CRYPTO_DIAG Register",
    "Read value of the Crypto diagnostic logic",
#endif
    HSP_TX_DEBUG_CRYPTO_DIAG_REG_OFFSET,
    0,
    0,
    135,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    8,
    HSP_TX_DEBUG_CRYPTO_DIAG_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_DEBUG_PRBS_TX_CFG
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_DEBUG_PRBS_TX_CFG_FIELDS[] =
{
    &HSP_TX_DEBUG_PRBS_TX_CFG_TX_EN_FIELD,
    &HSP_TX_DEBUG_PRBS_TX_CFG_TX_BIT_SWAP_EN_FIELD,
    &HSP_TX_DEBUG_PRBS_TX_CFG_TX_BIT_INV_EN_FIELD,
    &HSP_TX_DEBUG_PRBS_TX_CFG_TX_FIXED_PAT_EN_FIELD,
    &HSP_TX_DEBUG_PRBS_TX_CFG_TX_ERR_INJ_EN_FIELD,
    &HSP_TX_DEBUG_PRBS_TX_CFG_TX_ERR_INJ_PERIODIC_EN_FIELD,
    &HSP_TX_DEBUG_PRBS_TX_CFG_TX_ERR_MASK1_MASK2_INTERLEAVED_EN_FIELD,
    &HSP_TX_DEBUG_PRBS_TX_CFG_TX_ERR_INJ_FIXED_COMBINED_EN_FIELD,
    &HSP_TX_DEBUG_PRBS_TX_CFG_RESERVED0_FIELD,
    &HSP_TX_DEBUG_PRBS_TX_CFG_TX_POLY_FIELD,
    &HSP_TX_DEBUG_PRBS_TX_CFG_RESERVED1_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_DEBUG_PRBS_TX_CFG_REG = 
{
    "PRBS_TX_CFG",
#if RU_INCLUDE_DESC
    "PRBS_TX_CFG Register",
    "PRBS Tx pattern generator configuration",
#endif
    HSP_TX_DEBUG_PRBS_TX_CFG_REG_OFFSET,
    0,
    0,
    136,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    11,
    HSP_TX_DEBUG_PRBS_TX_CFG_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_DEBUG_PRBS_TX_SEED
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_DEBUG_PRBS_TX_SEED_FIELDS[] =
{
    &HSP_TX_DEBUG_PRBS_TX_SEED_SEED_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_DEBUG_PRBS_TX_SEED_REG = 
{
    "PRBS_TX_SEED",
#if RU_INCLUDE_DESC
    "PRBS_TX_SEED %i Register",
    "PRBS TX seed configuration",
#endif
    HSP_TX_DEBUG_PRBS_TX_SEED_REG_OFFSET,
    HSP_TX_DEBUG_PRBS_TX_SEED_REG_RAM_CNT,
    4,
    137,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_TX_DEBUG_PRBS_TX_SEED_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_DEBUG_PRBS_TX_FIXED_PAT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_DEBUG_PRBS_TX_FIXED_PAT_FIELDS[] =
{
    &HSP_TX_DEBUG_PRBS_TX_FIXED_PAT_VAL_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_DEBUG_PRBS_TX_FIXED_PAT_REG = 
{
    "PRBS_TX_FIXED_PAT",
#if RU_INCLUDE_DESC
    "PRBS_TX_FIXED_PAT %i Register",
    "Fixed pattern output",
#endif
    HSP_TX_DEBUG_PRBS_TX_FIXED_PAT_REG_OFFSET,
    HSP_TX_DEBUG_PRBS_TX_FIXED_PAT_REG_RAM_CNT,
    4,
    138,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_TX_DEBUG_PRBS_TX_FIXED_PAT_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_DEBUG_PRBS_TX_ERR_MASK1
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_DEBUG_PRBS_TX_ERR_MASK1_FIELDS[] =
{
    &HSP_TX_DEBUG_PRBS_TX_ERR_MASK1_VAL_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_DEBUG_PRBS_TX_ERR_MASK1_REG = 
{
    "PRBS_TX_ERR_MASK1",
#if RU_INCLUDE_DESC
    "PRBS_TX_ERR_MASK1 %i Register",
    "Error injection mask1",
#endif
    HSP_TX_DEBUG_PRBS_TX_ERR_MASK1_REG_OFFSET,
    HSP_TX_DEBUG_PRBS_TX_ERR_MASK1_REG_RAM_CNT,
    4,
    139,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_TX_DEBUG_PRBS_TX_ERR_MASK1_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_DEBUG_PRBS_TX_ERR_MASK2
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_DEBUG_PRBS_TX_ERR_MASK2_FIELDS[] =
{
    &HSP_TX_DEBUG_PRBS_TX_ERR_MASK2_VAL_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_DEBUG_PRBS_TX_ERR_MASK2_REG = 
{
    "PRBS_TX_ERR_MASK2",
#if RU_INCLUDE_DESC
    "PRBS_TX_ERR_MASK2 %i Register",
    "Error injection mask2",
#endif
    HSP_TX_DEBUG_PRBS_TX_ERR_MASK2_REG_OFFSET,
    HSP_TX_DEBUG_PRBS_TX_ERR_MASK2_REG_RAM_CNT,
    4,
    140,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_TX_DEBUG_PRBS_TX_ERR_MASK2_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_DEBUG_PRBS_TX_ERR_MASK1_NUM_WORDS
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_DEBUG_PRBS_TX_ERR_MASK1_NUM_WORDS_FIELDS[] =
{
    &HSP_TX_DEBUG_PRBS_TX_ERR_MASK1_NUM_WORDS_VAL_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_DEBUG_PRBS_TX_ERR_MASK1_NUM_WORDS_REG = 
{
    "PRBS_TX_ERR_MASK1_NUM_WORDS",
#if RU_INCLUDE_DESC
    "PRBS_TX_ERR_MASK1_NUM_WORDS Register",
    "number of words for error injection counter1 that correspond to mask1."
    ""
    "0 - counter1 is disabled"
    "1 - counts 1 word"
    "2 - counts 2 words"
    "...",
#endif
    HSP_TX_DEBUG_PRBS_TX_ERR_MASK1_NUM_WORDS_REG_OFFSET,
    0,
    0,
    141,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_TX_DEBUG_PRBS_TX_ERR_MASK1_NUM_WORDS_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_DEBUG_PRBS_TX_ERR_MASK2_NUM_WORDS
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_DEBUG_PRBS_TX_ERR_MASK2_NUM_WORDS_FIELDS[] =
{
    &HSP_TX_DEBUG_PRBS_TX_ERR_MASK2_NUM_WORDS_VAL_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_DEBUG_PRBS_TX_ERR_MASK2_NUM_WORDS_REG = 
{
    "PRBS_TX_ERR_MASK2_NUM_WORDS",
#if RU_INCLUDE_DESC
    "PRBS_TX_ERR_MASK2_NUM_WORDS Register",
    "number of words for error injection counter2 that correspond to mask2"
    ""
    "0 - counter2 is disabled"
    "1 - counts 1 word"
    "2 - counts 2 words"
    "...",
#endif
    HSP_TX_DEBUG_PRBS_TX_ERR_MASK2_NUM_WORDS_REG_OFFSET,
    0,
    0,
    142,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_TX_DEBUG_PRBS_TX_ERR_MASK2_NUM_WORDS_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_DEBUG_PRBS_TX_ERR_ACC
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_DEBUG_PRBS_TX_ERR_ACC_FIELDS[] =
{
    &HSP_TX_DEBUG_PRBS_TX_ERR_ACC_VAL_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_DEBUG_PRBS_TX_ERR_ACC_REG = 
{
    "PRBS_TX_ERR_ACC",
#if RU_INCLUDE_DESC
    "PRBS_TX_ERR_ACC Register",
    "Bit error accumulator."
    "The accumulator resets when error injection is disabled."
    "If the periodic error injection is set the the accumulator is reset periodically.",
#endif
    HSP_TX_DEBUG_PRBS_TX_ERR_ACC_REG_OFFSET,
    0,
    0,
    143,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_TX_DEBUG_PRBS_TX_ERR_ACC_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Block: HSP_TX_DEBUG
 ******************************************************************************/
static const ru_reg_rec *HSP_TX_DEBUG_REGS[] =
{
    &HSP_TX_DEBUG_MISC_ALLOC_CFG_0_REG,
    &HSP_TX_DEBUG_MISC_ALLOC_CFG_1_REG,
    &HSP_TX_DEBUG_MISC_DATA_CFG_REG,
    &HSP_TX_DEBUG_MISC_PD_CFG_REG,
    &HSP_TX_DEBUG_MISC_FRM_CNT_0_REG,
    &HSP_TX_DEBUG_MISC_FRM_CNT_1_REG,
    &HSP_TX_DEBUG_BIP_ERR_INJ_CFG_REG,
    &HSP_TX_DEBUG_BIP_ERR_INJ_MSK_REG,
    &HSP_TX_DEBUG_PLM0_RD_DATA_REG,
    &HSP_TX_DEBUG_DBG_DV_CTRL_REG,
    &HSP_TX_DEBUG_LST_SPR_FRM_CNT_REG,
    &HSP_TX_DEBUG_ONU_TX_REV_REG,
    &HSP_TX_DEBUG_XGEM_HEAD_ERR_INJ_REG,
    &HSP_TX_DEBUG_DIN_MATCH_REG,
    &HSP_TX_DEBUG_DOUT_MATCH_REG,
    &HSP_TX_DEBUG_DMATCH_STAT_REG,
    &HSP_TX_DEBUG_XGEM_H0_ERR_MASK_REG,
    &HSP_TX_DEBUG_XGEM_H1_ERR_MASK_REG,
    &HSP_TX_DEBUG_MIC_CRYPTO_DIAG_REG,
    &HSP_TX_DEBUG_CRYPTO_DIAG_REG,
    &HSP_TX_DEBUG_PRBS_TX_CFG_REG,
    &HSP_TX_DEBUG_PRBS_TX_SEED_REG,
    &HSP_TX_DEBUG_PRBS_TX_FIXED_PAT_REG,
    &HSP_TX_DEBUG_PRBS_TX_ERR_MASK1_REG,
    &HSP_TX_DEBUG_PRBS_TX_ERR_MASK2_REG,
    &HSP_TX_DEBUG_PRBS_TX_ERR_MASK1_NUM_WORDS_REG,
    &HSP_TX_DEBUG_PRBS_TX_ERR_MASK2_NUM_WORDS_REG,
    &HSP_TX_DEBUG_PRBS_TX_ERR_ACC_REG,
};

unsigned long HSP_TX_DEBUG_ADDRS[] =
{
    0x80283000,
};

const ru_block_rec HSP_TX_DEBUG_BLOCK = 
{
    "HSP_TX_DEBUG",
    HSP_TX_DEBUG_ADDRS,
    1,
    28,
    HSP_TX_DEBUG_REGS
};

/* End of file HSP_TX_DEBUG.c */
