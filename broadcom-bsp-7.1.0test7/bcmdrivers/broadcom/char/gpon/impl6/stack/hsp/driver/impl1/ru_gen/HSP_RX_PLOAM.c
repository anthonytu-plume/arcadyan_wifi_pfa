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
 * Field: HSP_RX_PLOAM_TRFC_ONUID
 ******************************************************************************/
const ru_field_rec HSP_RX_PLOAM_TRFC_ONUID_FIELD =
{
    "ONUID",
#if RU_INCLUDE_DESC
    "Traffic_ONU_ID",
    "Sets the ONU_ID. This field can be changed only when the comparator is disabled.",
#endif
    HSP_RX_PLOAM_TRFC_ONUID_FIELD_MASK,
    0,
    HSP_RX_PLOAM_TRFC_ONUID_FIELD_WIDTH,
    HSP_RX_PLOAM_TRFC_ONUID_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PLOAM_TRFC_FILT_EN
 ******************************************************************************/
const ru_field_rec HSP_RX_PLOAM_TRFC_FILT_EN_FIELD =
{
    "FILT_EN",
#if RU_INCLUDE_DESC
    "Traffic_filter_enable",
    "Enable this ONU_ID. When the filter is disabled, PLOAM messages directed to this ONU_ID will not be passed on. This field can be changed on-the-fly during operation."
    "",
#endif
    HSP_RX_PLOAM_TRFC_FILT_EN_FIELD_MASK,
    0,
    HSP_RX_PLOAM_TRFC_FILT_EN_FIELD_WIDTH,
    HSP_RX_PLOAM_TRFC_FILT_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PLOAM_TRFC_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_PLOAM_TRFC_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_PLOAM_TRFC_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_PLOAM_TRFC_RESERVED0_FIELD_WIDTH,
    HSP_RX_PLOAM_TRFC_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PLOAM_BCST_ONUID
 ******************************************************************************/
const ru_field_rec HSP_RX_PLOAM_BCST_ONUID_FIELD =
{
    "ONUID",
#if RU_INCLUDE_DESC
    "Broadcast_ONU_ID",
    "Sets the ONU_ID. This field can be changed only when the comparator is disabled.",
#endif
    HSP_RX_PLOAM_BCST_ONUID_FIELD_MASK,
    0,
    HSP_RX_PLOAM_BCST_ONUID_FIELD_WIDTH,
    HSP_RX_PLOAM_BCST_ONUID_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PLOAM_BCST_FILT_EN
 ******************************************************************************/
const ru_field_rec HSP_RX_PLOAM_BCST_FILT_EN_FIELD =
{
    "FILT_EN",
#if RU_INCLUDE_DESC
    "Broadcast_filter_enable",
    "Enable this ONU_ID. When the filter is disabled, PLOAM messages directed to this ONU_ID will not be passed on. This field can be changed on-the-fly during operation."
    "",
#endif
    HSP_RX_PLOAM_BCST_FILT_EN_FIELD_MASK,
    0,
    HSP_RX_PLOAM_BCST_FILT_EN_FIELD_WIDTH,
    HSP_RX_PLOAM_BCST_FILT_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PLOAM_BCST_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_PLOAM_BCST_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_PLOAM_BCST_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_PLOAM_BCST_RESERVED0_FIELD_WIDTH,
    HSP_RX_PLOAM_BCST_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PLOAM_GENCFG_PLOAM_FILT_EN
 ******************************************************************************/
const ru_field_rec HSP_RX_PLOAM_GENCFG_PLOAM_FILT_EN_FIELD =
{
    "PLOAM_FILT_EN",
#if RU_INCLUDE_DESC
    "plp_filt_en",
    "Enable PLOAM filtering",
#endif
    HSP_RX_PLOAM_GENCFG_PLOAM_FILT_EN_FIELD_MASK,
    0,
    HSP_RX_PLOAM_GENCFG_PLOAM_FILT_EN_FIELD_WIDTH,
    HSP_RX_PLOAM_GENCFG_PLOAM_FILT_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PLOAM_GENCFG_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_PLOAM_GENCFG_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_PLOAM_GENCFG_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_PLOAM_GENCFG_RESERVED0_FIELD_WIDTH,
    HSP_RX_PLOAM_GENCFG_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

#endif /* RU_INCLUDE_FIELD_DB */

/******************************************************************************
 * Register: HSP_RX_PLOAM_TRFC
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PLOAM_TRFC_FIELDS[] =
{
    &HSP_RX_PLOAM_TRFC_ONUID_FIELD,
    &HSP_RX_PLOAM_TRFC_FILT_EN_FIELD,
    &HSP_RX_PLOAM_TRFC_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PLOAM_TRFC_REG = 
{
    "TRFC",
#if RU_INCLUDE_DESC
    "TRAFFIC_ONU_ID %i Register",
    "Sets the ONU_ID for the ONU. Two registers are provided, and each can be disabled independently. Changing the ID is allowed only when it is disabled.",
#endif
    HSP_RX_PLOAM_TRFC_REG_OFFSET,
    HSP_RX_PLOAM_TRFC_REG_RAM_CNT,
    4,
    225,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    HSP_RX_PLOAM_TRFC_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_PLOAM_BCST
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PLOAM_BCST_FIELDS[] =
{
    &HSP_RX_PLOAM_BCST_ONUID_FIELD,
    &HSP_RX_PLOAM_BCST_FILT_EN_FIELD,
    &HSP_RX_PLOAM_BCST_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PLOAM_BCST_REG = 
{
    "BCST",
#if RU_INCLUDE_DESC
    "BROADCAST_ONU_ID Register",
    "Sets the ONU_ID for broadcast messages. Changing the ID is allowed only when it is disabled.",
#endif
    HSP_RX_PLOAM_BCST_REG_OFFSET,
    0,
    0,
    226,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    HSP_RX_PLOAM_BCST_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_PLOAM_GENCFG
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PLOAM_GENCFG_FIELDS[] =
{
    &HSP_RX_PLOAM_GENCFG_PLOAM_FILT_EN_FIELD,
    &HSP_RX_PLOAM_GENCFG_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PLOAM_GENCFG_REG = 
{
    "GENCFG",
#if RU_INCLUDE_DESC
    "PLOAM_GENERAL_CONFIGURATION Register",
    "General configuration for the PLOAM filters",
#endif
    HSP_RX_PLOAM_GENCFG_REG_OFFSET,
    0,
    0,
    227,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    HSP_RX_PLOAM_GENCFG_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Block: HSP_RX_PLOAM
 ******************************************************************************/
static const ru_reg_rec *HSP_RX_PLOAM_REGS[] =
{
    &HSP_RX_PLOAM_TRFC_REG,
    &HSP_RX_PLOAM_BCST_REG,
    &HSP_RX_PLOAM_GENCFG_REG,
};

unsigned long HSP_RX_PLOAM_ADDRS[] =
{
    0x802c0090,
};

const ru_block_rec HSP_RX_PLOAM_BLOCK = 
{
    "HSP_RX_PLOAM",
    HSP_RX_PLOAM_ADDRS,
    1,
    3,
    HSP_RX_PLOAM_REGS
};

/* End of file HSP_RX_PLOAM.c */
