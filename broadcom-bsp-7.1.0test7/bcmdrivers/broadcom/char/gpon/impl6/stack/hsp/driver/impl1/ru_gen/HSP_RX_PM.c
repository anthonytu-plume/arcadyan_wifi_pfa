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
 * Field: HSP_RX_PM_SYNC_LOF_CNT
 ******************************************************************************/
const ru_field_rec HSP_RX_PM_SYNC_LOF_CNT_FIELD =
{
    "CNT",
#if RU_INCLUDE_DESC
    "cnt",
    "Count",
#endif
    HSP_RX_PM_SYNC_LOF_CNT_FIELD_MASK,
    0,
    HSP_RX_PM_SYNC_LOF_CNT_FIELD_WIDTH,
    HSP_RX_PM_SYNC_LOF_CNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PM_SYNC_LOF_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_PM_SYNC_LOF_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_PM_SYNC_LOF_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_PM_SYNC_LOF_RESERVED0_FIELD_WIDTH,
    HSP_RX_PM_SYNC_LOF_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PM_BWMAP_HEC_ERR_CNT
 ******************************************************************************/
const ru_field_rec HSP_RX_PM_BWMAP_HEC_ERR_CNT_FIELD =
{
    "CNT",
#if RU_INCLUDE_DESC
    "cnt",
    "Count",
#endif
    HSP_RX_PM_BWMAP_HEC_ERR_CNT_FIELD_MASK,
    0,
    HSP_RX_PM_BWMAP_HEC_ERR_CNT_FIELD_WIDTH,
    HSP_RX_PM_BWMAP_HEC_ERR_CNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PM_BWMAP_HEC_ERR_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_PM_BWMAP_HEC_ERR_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_PM_BWMAP_HEC_ERR_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_PM_BWMAP_HEC_ERR_RESERVED0_FIELD_WIDTH,
    HSP_RX_PM_BWMAP_HEC_ERR_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PM_BWMAP_INVALID_BURST_SERIES_CNT
 ******************************************************************************/
const ru_field_rec HSP_RX_PM_BWMAP_INVALID_BURST_SERIES_CNT_FIELD =
{
    "CNT",
#if RU_INCLUDE_DESC
    "cnt",
    "Count",
#endif
    HSP_RX_PM_BWMAP_INVALID_BURST_SERIES_CNT_FIELD_MASK,
    0,
    HSP_RX_PM_BWMAP_INVALID_BURST_SERIES_CNT_FIELD_WIDTH,
    HSP_RX_PM_BWMAP_INVALID_BURST_SERIES_CNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PM_BWMAP_INVALID_BURST_SERIES_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_PM_BWMAP_INVALID_BURST_SERIES_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_PM_BWMAP_INVALID_BURST_SERIES_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_PM_BWMAP_INVALID_BURST_SERIES_RESERVED0_FIELD_WIDTH,
    HSP_RX_PM_BWMAP_INVALID_BURST_SERIES_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PM_HLEND_HEC_ERR_CNT
 ******************************************************************************/
const ru_field_rec HSP_RX_PM_HLEND_HEC_ERR_CNT_FIELD =
{
    "CNT",
#if RU_INCLUDE_DESC
    "cnt",
    "Count",
#endif
    HSP_RX_PM_HLEND_HEC_ERR_CNT_FIELD_MASK,
    0,
    HSP_RX_PM_HLEND_HEC_ERR_CNT_FIELD_WIDTH,
    HSP_RX_PM_HLEND_HEC_ERR_CNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PM_HLEND_HEC_ERR_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_PM_HLEND_HEC_ERR_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_PM_HLEND_HEC_ERR_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_PM_HLEND_HEC_ERR_RESERVED0_FIELD_WIDTH,
    HSP_RX_PM_HLEND_HEC_ERR_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PM_DEL_LCDG_CNT
 ******************************************************************************/
const ru_field_rec HSP_RX_PM_DEL_LCDG_CNT_FIELD =
{
    "CNT",
#if RU_INCLUDE_DESC
    "cnt",
    "Count",
#endif
    HSP_RX_PM_DEL_LCDG_CNT_FIELD_MASK,
    0,
    HSP_RX_PM_DEL_LCDG_CNT_FIELD_WIDTH,
    HSP_RX_PM_DEL_LCDG_CNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PM_SYNC_PONID_HEC_ERR_CNT
 ******************************************************************************/
const ru_field_rec HSP_RX_PM_SYNC_PONID_HEC_ERR_CNT_FIELD =
{
    "CNT",
#if RU_INCLUDE_DESC
    "cnt",
    "Count",
#endif
    HSP_RX_PM_SYNC_PONID_HEC_ERR_CNT_FIELD_MASK,
    0,
    HSP_RX_PM_SYNC_PONID_HEC_ERR_CNT_FIELD_WIDTH,
    HSP_RX_PM_SYNC_PONID_HEC_ERR_CNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PM_SYNC_PONID_HEC_ERR_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_PM_SYNC_PONID_HEC_ERR_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_PM_SYNC_PONID_HEC_ERR_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_PM_SYNC_PONID_HEC_ERR_RESERVED0_FIELD_WIDTH,
    HSP_RX_PM_SYNC_PONID_HEC_ERR_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PM_DEL_PASS_PKT_CNT
 ******************************************************************************/
const ru_field_rec HSP_RX_PM_DEL_PASS_PKT_CNT_FIELD =
{
    "CNT",
#if RU_INCLUDE_DESC
    "cnt",
    "Count",
#endif
    HSP_RX_PM_DEL_PASS_PKT_CNT_FIELD_MASK,
    0,
    HSP_RX_PM_DEL_PASS_PKT_CNT_FIELD_WIDTH,
    HSP_RX_PM_DEL_PASS_PKT_CNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PM_BWMAP_CORRECT_CNT
 ******************************************************************************/
const ru_field_rec HSP_RX_PM_BWMAP_CORRECT_CNT_FIELD =
{
    "CNT",
#if RU_INCLUDE_DESC
    "cnt",
    "Count",
#endif
    HSP_RX_PM_BWMAP_CORRECT_CNT_FIELD_MASK,
    0,
    HSP_RX_PM_BWMAP_CORRECT_CNT_FIELD_WIDTH,
    HSP_RX_PM_BWMAP_CORRECT_CNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PM_BWMAP_BURSTS_CNT
 ******************************************************************************/
const ru_field_rec HSP_RX_PM_BWMAP_BURSTS_CNT_FIELD =
{
    "CNT",
#if RU_INCLUDE_DESC
    "cnt",
    "Count",
#endif
    HSP_RX_PM_BWMAP_BURSTS_CNT_FIELD_MASK,
    0,
    HSP_RX_PM_BWMAP_BURSTS_CNT_FIELD_WIDTH,
    HSP_RX_PM_BWMAP_BURSTS_CNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PM_BWMAP_BURSTS_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_PM_BWMAP_BURSTS_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_PM_BWMAP_BURSTS_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_PM_BWMAP_BURSTS_RESERVED0_FIELD_WIDTH,
    HSP_RX_PM_BWMAP_BURSTS_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PM_XHP_PASS_PKT_CNT
 ******************************************************************************/
const ru_field_rec HSP_RX_PM_XHP_PASS_PKT_CNT_FIELD =
{
    "CNT",
#if RU_INCLUDE_DESC
    "cnt",
    "Count",
#endif
    HSP_RX_PM_XHP_PASS_PKT_CNT_FIELD_MASK,
    0,
    HSP_RX_PM_XHP_PASS_PKT_CNT_FIELD_WIDTH,
    HSP_RX_PM_XHP_PASS_PKT_CNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PM_DEC_CANT_ALLOCATE_CNT
 ******************************************************************************/
const ru_field_rec HSP_RX_PM_DEC_CANT_ALLOCATE_CNT_FIELD =
{
    "CNT",
#if RU_INCLUDE_DESC
    "cnt",
    "Count",
#endif
    HSP_RX_PM_DEC_CANT_ALLOCATE_CNT_FIELD_MASK,
    0,
    HSP_RX_PM_DEC_CANT_ALLOCATE_CNT_FIELD_WIDTH,
    HSP_RX_PM_DEC_CANT_ALLOCATE_CNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PM_DEC_CANT_ALLOCATE_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_PM_DEC_CANT_ALLOCATE_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_PM_DEC_CANT_ALLOCATE_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_PM_DEC_CANT_ALLOCATE_RESERVED0_FIELD_WIDTH,
    HSP_RX_PM_DEC_CANT_ALLOCATE_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PM_DEC_INVALID_KEY_IDX_CNT
 ******************************************************************************/
const ru_field_rec HSP_RX_PM_DEC_INVALID_KEY_IDX_CNT_FIELD =
{
    "CNT",
#if RU_INCLUDE_DESC
    "cnt",
    "Count",
#endif
    HSP_RX_PM_DEC_INVALID_KEY_IDX_CNT_FIELD_MASK,
    0,
    HSP_RX_PM_DEC_INVALID_KEY_IDX_CNT_FIELD_WIDTH,
    HSP_RX_PM_DEC_INVALID_KEY_IDX_CNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PM_DEC_INVALID_KEY_IDX_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_PM_DEC_INVALID_KEY_IDX_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_PM_DEC_INVALID_KEY_IDX_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_PM_DEC_INVALID_KEY_IDX_RESERVED0_FIELD_WIDTH,
    HSP_RX_PM_DEC_INVALID_KEY_IDX_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PM_PLP_VALID_ONUID_CNT
 ******************************************************************************/
const ru_field_rec HSP_RX_PM_PLP_VALID_ONUID_CNT_FIELD =
{
    "CNT",
#if RU_INCLUDE_DESC
    "cnt",
    "Count",
#endif
    HSP_RX_PM_PLP_VALID_ONUID_CNT_FIELD_MASK,
    0,
    HSP_RX_PM_PLP_VALID_ONUID_CNT_FIELD_WIDTH,
    HSP_RX_PM_PLP_VALID_ONUID_CNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PM_PLP_VALID_ONUID_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_PM_PLP_VALID_ONUID_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_PM_PLP_VALID_ONUID_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_PM_PLP_VALID_ONUID_RESERVED0_FIELD_WIDTH,
    HSP_RX_PM_PLP_VALID_ONUID_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PM_PLP_VALID_BCST_CNT
 ******************************************************************************/
const ru_field_rec HSP_RX_PM_PLP_VALID_BCST_CNT_FIELD =
{
    "CNT",
#if RU_INCLUDE_DESC
    "cnt",
    "Count",
#endif
    HSP_RX_PM_PLP_VALID_BCST_CNT_FIELD_MASK,
    0,
    HSP_RX_PM_PLP_VALID_BCST_CNT_FIELD_WIDTH,
    HSP_RX_PM_PLP_VALID_BCST_CNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PM_PLP_VALID_BCST_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_PM_PLP_VALID_BCST_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_PM_PLP_VALID_BCST_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_PM_PLP_VALID_BCST_RESERVED0_FIELD_WIDTH,
    HSP_RX_PM_PLP_VALID_BCST_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PM_PLP_MIC_ERR_CNT
 ******************************************************************************/
const ru_field_rec HSP_RX_PM_PLP_MIC_ERR_CNT_FIELD =
{
    "CNT",
#if RU_INCLUDE_DESC
    "cnt",
    "Count",
#endif
    HSP_RX_PM_PLP_MIC_ERR_CNT_FIELD_MASK,
    0,
    HSP_RX_PM_PLP_MIC_ERR_CNT_FIELD_WIDTH,
    HSP_RX_PM_PLP_MIC_ERR_CNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PM_PLP_MIC_ERR_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_PM_PLP_MIC_ERR_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_PM_PLP_MIC_ERR_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_PM_PLP_MIC_ERR_RESERVED0_FIELD_WIDTH,
    HSP_RX_PM_PLP_MIC_ERR_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PM_BWMAP_HEC_FIX_CNT
 ******************************************************************************/
const ru_field_rec HSP_RX_PM_BWMAP_HEC_FIX_CNT_FIELD =
{
    "CNT",
#if RU_INCLUDE_DESC
    "cnt",
    "Count",
#endif
    HSP_RX_PM_BWMAP_HEC_FIX_CNT_FIELD_MASK,
    0,
    HSP_RX_PM_BWMAP_HEC_FIX_CNT_FIELD_WIDTH,
    HSP_RX_PM_BWMAP_HEC_FIX_CNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PM_BWMAP_HEC_FIX_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_PM_BWMAP_HEC_FIX_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_PM_BWMAP_HEC_FIX_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_PM_BWMAP_HEC_FIX_RESERVED0_FIELD_WIDTH,
    HSP_RX_PM_BWMAP_HEC_FIX_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PM_HLEND_HEC_FIX_CNT
 ******************************************************************************/
const ru_field_rec HSP_RX_PM_HLEND_HEC_FIX_CNT_FIELD =
{
    "CNT",
#if RU_INCLUDE_DESC
    "cnt",
    "Count",
#endif
    HSP_RX_PM_HLEND_HEC_FIX_CNT_FIELD_MASK,
    0,
    HSP_RX_PM_HLEND_HEC_FIX_CNT_FIELD_WIDTH,
    HSP_RX_PM_HLEND_HEC_FIX_CNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PM_HLEND_HEC_FIX_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_PM_HLEND_HEC_FIX_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_PM_HLEND_HEC_FIX_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_PM_HLEND_HEC_FIX_RESERVED0_FIELD_WIDTH,
    HSP_RX_PM_HLEND_HEC_FIX_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PM_XHP_HEC_FIX_CNT
 ******************************************************************************/
const ru_field_rec HSP_RX_PM_XHP_HEC_FIX_CNT_FIELD =
{
    "CNT",
#if RU_INCLUDE_DESC
    "cnt",
    "Count",
#endif
    HSP_RX_PM_XHP_HEC_FIX_CNT_FIELD_MASK,
    0,
    HSP_RX_PM_XHP_HEC_FIX_CNT_FIELD_WIDTH,
    HSP_RX_PM_XHP_HEC_FIX_CNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PM_XHP_HEC_FIX_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_PM_XHP_HEC_FIX_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_PM_XHP_HEC_FIX_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_PM_XHP_HEC_FIX_RESERVED0_FIELD_WIDTH,
    HSP_RX_PM_XHP_HEC_FIX_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PM_SYNC_SFC_HEC_FIX_CNT
 ******************************************************************************/
const ru_field_rec HSP_RX_PM_SYNC_SFC_HEC_FIX_CNT_FIELD =
{
    "CNT",
#if RU_INCLUDE_DESC
    "cnt",
    "Count",
#endif
    HSP_RX_PM_SYNC_SFC_HEC_FIX_CNT_FIELD_MASK,
    0,
    HSP_RX_PM_SYNC_SFC_HEC_FIX_CNT_FIELD_WIDTH,
    HSP_RX_PM_SYNC_SFC_HEC_FIX_CNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PM_SYNC_SFC_HEC_FIX_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_PM_SYNC_SFC_HEC_FIX_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_PM_SYNC_SFC_HEC_FIX_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_PM_SYNC_SFC_HEC_FIX_RESERVED0_FIELD_WIDTH,
    HSP_RX_PM_SYNC_SFC_HEC_FIX_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PM_SYNC_PONID_HEC_FIX_CNT
 ******************************************************************************/
const ru_field_rec HSP_RX_PM_SYNC_PONID_HEC_FIX_CNT_FIELD =
{
    "CNT",
#if RU_INCLUDE_DESC
    "cnt",
    "Count",
#endif
    HSP_RX_PM_SYNC_PONID_HEC_FIX_CNT_FIELD_MASK,
    0,
    HSP_RX_PM_SYNC_PONID_HEC_FIX_CNT_FIELD_WIDTH,
    HSP_RX_PM_SYNC_PONID_HEC_FIX_CNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PM_SYNC_PONID_HEC_FIX_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_PM_SYNC_PONID_HEC_FIX_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_PM_SYNC_PONID_HEC_FIX_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_PM_SYNC_PONID_HEC_FIX_RESERVED0_FIELD_WIDTH,
    HSP_RX_PM_SYNC_PONID_HEC_FIX_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PM_XGEM_OVERRUN_CNT
 ******************************************************************************/
const ru_field_rec HSP_RX_PM_XGEM_OVERRUN_CNT_FIELD =
{
    "CNT",
#if RU_INCLUDE_DESC
    "cnt",
    "Count",
#endif
    HSP_RX_PM_XGEM_OVERRUN_CNT_FIELD_MASK,
    0,
    HSP_RX_PM_XGEM_OVERRUN_CNT_FIELD_WIDTH,
    HSP_RX_PM_XGEM_OVERRUN_CNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PM_XGEM_OVERRUN_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_PM_XGEM_OVERRUN_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_PM_XGEM_OVERRUN_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_PM_XGEM_OVERRUN_RESERVED0_FIELD_WIDTH,
    HSP_RX_PM_XGEM_OVERRUN_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PM_BWMAP_DISCARD_DIS_TX_CNT
 ******************************************************************************/
const ru_field_rec HSP_RX_PM_BWMAP_DISCARD_DIS_TX_CNT_FIELD =
{
    "CNT",
#if RU_INCLUDE_DESC
    "cnt",
    "Count",
#endif
    HSP_RX_PM_BWMAP_DISCARD_DIS_TX_CNT_FIELD_MASK,
    0,
    HSP_RX_PM_BWMAP_DISCARD_DIS_TX_CNT_FIELD_WIDTH,
    HSP_RX_PM_BWMAP_DISCARD_DIS_TX_CNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PM_BWMAP_DISCARD_DIS_TX_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_PM_BWMAP_DISCARD_DIS_TX_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_PM_BWMAP_DISCARD_DIS_TX_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_PM_BWMAP_DISCARD_DIS_TX_RESERVED0_FIELD_WIDTH,
    HSP_RX_PM_BWMAP_DISCARD_DIS_TX_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PM_FEC_BIT_ERR_CNT
 ******************************************************************************/
const ru_field_rec HSP_RX_PM_FEC_BIT_ERR_CNT_FIELD =
{
    "CNT",
#if RU_INCLUDE_DESC
    "cnt",
    "Count",
#endif
    HSP_RX_PM_FEC_BIT_ERR_CNT_FIELD_MASK,
    0,
    HSP_RX_PM_FEC_BIT_ERR_CNT_FIELD_WIDTH,
    HSP_RX_PM_FEC_BIT_ERR_CNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PM_FEC_SYM_ERR_CNT
 ******************************************************************************/
const ru_field_rec HSP_RX_PM_FEC_SYM_ERR_CNT_FIELD =
{
    "CNT",
#if RU_INCLUDE_DESC
    "cnt",
    "Count",
#endif
    HSP_RX_PM_FEC_SYM_ERR_CNT_FIELD_MASK,
    0,
    HSP_RX_PM_FEC_SYM_ERR_CNT_FIELD_WIDTH,
    HSP_RX_PM_FEC_SYM_ERR_CNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PM_FEC_CW_ERR_CNT
 ******************************************************************************/
const ru_field_rec HSP_RX_PM_FEC_CW_ERR_CNT_FIELD =
{
    "CNT",
#if RU_INCLUDE_DESC
    "cnt",
    "Count",
#endif
    HSP_RX_PM_FEC_CW_ERR_CNT_FIELD_MASK,
    0,
    HSP_RX_PM_FEC_CW_ERR_CNT_FIELD_WIDTH,
    HSP_RX_PM_FEC_CW_ERR_CNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PM_FEC_UC_CW_CNT
 ******************************************************************************/
const ru_field_rec HSP_RX_PM_FEC_UC_CW_CNT_FIELD =
{
    "CNT",
#if RU_INCLUDE_DESC
    "cnt",
    "Count",
#endif
    HSP_RX_PM_FEC_UC_CW_CNT_FIELD_MASK,
    0,
    HSP_RX_PM_FEC_UC_CW_CNT_FIELD_WIDTH,
    HSP_RX_PM_FEC_UC_CW_CNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PM_BWMAP_NUM_ALLOC_TCONT_CNT
 ******************************************************************************/
const ru_field_rec HSP_RX_PM_BWMAP_NUM_ALLOC_TCONT_CNT_FIELD =
{
    "CNT",
#if RU_INCLUDE_DESC
    "cnt",
    "Count",
#endif
    HSP_RX_PM_BWMAP_NUM_ALLOC_TCONT_CNT_FIELD_MASK,
    0,
    HSP_RX_PM_BWMAP_NUM_ALLOC_TCONT_CNT_FIELD_WIDTH,
    HSP_RX_PM_BWMAP_NUM_ALLOC_TCONT_CNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PM_BWMAP_NUM_ALLOC_TCONT_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_PM_BWMAP_NUM_ALLOC_TCONT_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_PM_BWMAP_NUM_ALLOC_TCONT_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_PM_BWMAP_NUM_ALLOC_TCONT_RESERVED0_FIELD_WIDTH,
    HSP_RX_PM_BWMAP_NUM_ALLOC_TCONT_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PM_BWMAP_TOT_BW_TCONT_CNT
 ******************************************************************************/
const ru_field_rec HSP_RX_PM_BWMAP_TOT_BW_TCONT_CNT_FIELD =
{
    "CNT",
#if RU_INCLUDE_DESC
    "cnt",
    "Count",
#endif
    HSP_RX_PM_BWMAP_TOT_BW_TCONT_CNT_FIELD_MASK,
    0,
    HSP_RX_PM_BWMAP_TOT_BW_TCONT_CNT_FIELD_WIDTH,
    HSP_RX_PM_BWMAP_TOT_BW_TCONT_CNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PM_FS_BIP_ERR_CNT
 ******************************************************************************/
const ru_field_rec HSP_RX_PM_FS_BIP_ERR_CNT_FIELD =
{
    "CNT",
#if RU_INCLUDE_DESC
    "cnt",
    "Count",
#endif
    HSP_RX_PM_FS_BIP_ERR_CNT_FIELD_MASK,
    0,
    HSP_RX_PM_FS_BIP_ERR_CNT_FIELD_WIDTH,
    HSP_RX_PM_FS_BIP_ERR_CNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PM_FS_BIP_ERR_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_PM_FS_BIP_ERR_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_PM_FS_BIP_ERR_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_PM_FS_BIP_ERR_RESERVED0_FIELD_WIDTH,
    HSP_RX_PM_FS_BIP_ERR_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PM_XGEM_VALID_INC_CNT
 ******************************************************************************/
const ru_field_rec HSP_RX_PM_XGEM_VALID_INC_CNT_FIELD =
{
    "CNT",
#if RU_INCLUDE_DESC
    "cnt",
    "Count",
#endif
    HSP_RX_PM_XGEM_VALID_INC_CNT_FIELD_MASK,
    0,
    HSP_RX_PM_XGEM_VALID_INC_CNT_FIELD_WIDTH,
    HSP_RX_PM_XGEM_VALID_INC_CNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PM_XGEM_VALID_INC_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_PM_XGEM_VALID_INC_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_PM_XGEM_VALID_INC_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_PM_XGEM_VALID_INC_RESERVED0_FIELD_WIDTH,
    HSP_RX_PM_XGEM_VALID_INC_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PM_XGEM_COR_HEC_INC_CNT
 ******************************************************************************/
const ru_field_rec HSP_RX_PM_XGEM_COR_HEC_INC_CNT_FIELD =
{
    "CNT",
#if RU_INCLUDE_DESC
    "cnt",
    "Count",
#endif
    HSP_RX_PM_XGEM_COR_HEC_INC_CNT_FIELD_MASK,
    0,
    HSP_RX_PM_XGEM_COR_HEC_INC_CNT_FIELD_WIDTH,
    HSP_RX_PM_XGEM_COR_HEC_INC_CNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PM_XGEM_COR_HEC_INC_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_PM_XGEM_COR_HEC_INC_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_PM_XGEM_COR_HEC_INC_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_PM_XGEM_COR_HEC_INC_RESERVED0_FIELD_WIDTH,
    HSP_RX_PM_XGEM_COR_HEC_INC_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PM_XGEM_LOSS_DEL_INC_CNT
 ******************************************************************************/
const ru_field_rec HSP_RX_PM_XGEM_LOSS_DEL_INC_CNT_FIELD =
{
    "CNT",
#if RU_INCLUDE_DESC
    "cnt",
    "Count",
#endif
    HSP_RX_PM_XGEM_LOSS_DEL_INC_CNT_FIELD_MASK,
    0,
    HSP_RX_PM_XGEM_LOSS_DEL_INC_CNT_FIELD_WIDTH,
    HSP_RX_PM_XGEM_LOSS_DEL_INC_CNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PM_XGEM_LOSS_DEL_INC_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_PM_XGEM_LOSS_DEL_INC_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_PM_XGEM_LOSS_DEL_INC_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_PM_XGEM_LOSS_DEL_INC_RESERVED0_FIELD_WIDTH,
    HSP_RX_PM_XGEM_LOSS_DEL_INC_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PM_XGEM_ERR_PLI_INC_CNT
 ******************************************************************************/
const ru_field_rec HSP_RX_PM_XGEM_ERR_PLI_INC_CNT_FIELD =
{
    "CNT",
#if RU_INCLUDE_DESC
    "cnt",
    "Count",
#endif
    HSP_RX_PM_XGEM_ERR_PLI_INC_CNT_FIELD_MASK,
    0,
    HSP_RX_PM_XGEM_ERR_PLI_INC_CNT_FIELD_WIDTH,
    HSP_RX_PM_XGEM_ERR_PLI_INC_CNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PM_XGEM_ERR_PLI_INC_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_PM_XGEM_ERR_PLI_INC_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_PM_XGEM_ERR_PLI_INC_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_PM_XGEM_ERR_PLI_INC_RESERVED0_FIELD_WIDTH,
    HSP_RX_PM_XGEM_ERR_PLI_INC_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PM_XGEM_KEY_ERR_T_INC_CNT
 ******************************************************************************/
const ru_field_rec HSP_RX_PM_XGEM_KEY_ERR_T_INC_CNT_FIELD =
{
    "CNT",
#if RU_INCLUDE_DESC
    "cnt",
    "Count",
#endif
    HSP_RX_PM_XGEM_KEY_ERR_T_INC_CNT_FIELD_MASK,
    0,
    HSP_RX_PM_XGEM_KEY_ERR_T_INC_CNT_FIELD_WIDTH,
    HSP_RX_PM_XGEM_KEY_ERR_T_INC_CNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PM_XGEM_KEY_ERR_T_INC_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_PM_XGEM_KEY_ERR_T_INC_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_PM_XGEM_KEY_ERR_T_INC_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_PM_XGEM_KEY_ERR_T_INC_RESERVED0_FIELD_WIDTH,
    HSP_RX_PM_XGEM_KEY_ERR_T_INC_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PM_XGEM_LOSS_T_INC_CNT
 ******************************************************************************/
const ru_field_rec HSP_RX_PM_XGEM_LOSS_T_INC_CNT_FIELD =
{
    "CNT",
#if RU_INCLUDE_DESC
    "cnt",
    "Count",
#endif
    HSP_RX_PM_XGEM_LOSS_T_INC_CNT_FIELD_MASK,
    0,
    HSP_RX_PM_XGEM_LOSS_T_INC_CNT_FIELD_WIDTH,
    HSP_RX_PM_XGEM_LOSS_T_INC_CNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PM_XGEM_LOSS_T_INC_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_PM_XGEM_LOSS_T_INC_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_PM_XGEM_LOSS_T_INC_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_PM_XGEM_LOSS_T_INC_RESERVED0_FIELD_WIDTH,
    HSP_RX_PM_XGEM_LOSS_T_INC_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PM_XGEM_IDLE_SUM_CNT
 ******************************************************************************/
const ru_field_rec HSP_RX_PM_XGEM_IDLE_SUM_CNT_FIELD =
{
    "CNT",
#if RU_INCLUDE_DESC
    "cnt",
    "Count",
#endif
    HSP_RX_PM_XGEM_IDLE_SUM_CNT_FIELD_MASK,
    0,
    HSP_RX_PM_XGEM_IDLE_SUM_CNT_FIELD_WIDTH,
    HSP_RX_PM_XGEM_IDLE_SUM_CNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PM_XHP_XGEM_PER_FLOW_CNT
 ******************************************************************************/
const ru_field_rec HSP_RX_PM_XHP_XGEM_PER_FLOW_CNT_FIELD =
{
    "CNT",
#if RU_INCLUDE_DESC
    "cnt",
    "Count",
#endif
    HSP_RX_PM_XHP_XGEM_PER_FLOW_CNT_FIELD_MASK,
    0,
    HSP_RX_PM_XHP_XGEM_PER_FLOW_CNT_FIELD_WIDTH,
    HSP_RX_PM_XHP_XGEM_PER_FLOW_CNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PM_XHP_BYTES_PER_FLOW_CNT
 ******************************************************************************/
const ru_field_rec HSP_RX_PM_XHP_BYTES_PER_FLOW_CNT_FIELD =
{
    "CNT",
#if RU_INCLUDE_DESC
    "cnt",
    "Count",
#endif
    HSP_RX_PM_XHP_BYTES_PER_FLOW_CNT_FIELD_MASK,
    0,
    HSP_RX_PM_XHP_BYTES_PER_FLOW_CNT_FIELD_WIDTH,
    HSP_RX_PM_XHP_BYTES_PER_FLOW_CNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

#endif /* RU_INCLUDE_FIELD_DB */

/******************************************************************************
 * Register: HSP_RX_PM_SYNC_LOF
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PM_SYNC_LOF_FIELDS[] =
{
    &HSP_RX_PM_SYNC_LOF_CNT_FIELD,
    &HSP_RX_PM_SYNC_LOF_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PM_SYNC_LOF_REG = 
{
    "SYNC_LOF",
#if RU_INCLUDE_DESC
    "SYNC_LOF Register",
    "Number of LOFs",
#endif
    HSP_RX_PM_SYNC_LOF_REG_OFFSET,
    0,
    0,
    324,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    HSP_RX_PM_SYNC_LOF_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_PM_BWMAP_HEC_ERR
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PM_BWMAP_HEC_ERR_FIELDS[] =
{
    &HSP_RX_PM_BWMAP_HEC_ERR_CNT_FIELD,
    &HSP_RX_PM_BWMAP_HEC_ERR_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PM_BWMAP_HEC_ERR_REG = 
{
    "BWMAP_HEC_ERR",
#if RU_INCLUDE_DESC
    "BWMAP_HEC_ERR Register",
    "Number of US BWMAP allocations discarded due to HEC errors",
#endif
    HSP_RX_PM_BWMAP_HEC_ERR_REG_OFFSET,
    0,
    0,
    325,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    HSP_RX_PM_BWMAP_HEC_ERR_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_PM_BWMAP_INVALID_BURST_SERIES
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PM_BWMAP_INVALID_BURST_SERIES_FIELDS[] =
{
    &HSP_RX_PM_BWMAP_INVALID_BURST_SERIES_CNT_FIELD,
    &HSP_RX_PM_BWMAP_INVALID_BURST_SERIES_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PM_BWMAP_INVALID_BURST_SERIES_REG = 
{
    "BWMAP_INVALID_BURST_SERIES",
#if RU_INCLUDE_DESC
    "BWMAP_INVALID_BURST_SERIES Register",
    "Discarded US BWMAP allocations due to invalid burst construction (after T-CONT filtering) - caused by burst continue (StartTime=FFFF) when the previous BWMAP did not pass filtering (was not directed to us)",
#endif
    HSP_RX_PM_BWMAP_INVALID_BURST_SERIES_REG_OFFSET,
    0,
    0,
    326,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    HSP_RX_PM_BWMAP_INVALID_BURST_SERIES_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_PM_HLEND_HEC_ERR
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PM_HLEND_HEC_ERR_FIELDS[] =
{
    &HSP_RX_PM_HLEND_HEC_ERR_CNT_FIELD,
    &HSP_RX_PM_HLEND_HEC_ERR_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PM_HLEND_HEC_ERR_REG = 
{
    "HLEND_HEC_ERR",
#if RU_INCLUDE_DESC
    "HLEND_HEC_ERR Register",
    "Number of dropped frames due to HEC errors in HLend field",
#endif
    HSP_RX_PM_HLEND_HEC_ERR_REG_OFFSET,
    0,
    0,
    327,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    HSP_RX_PM_HLEND_HEC_ERR_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_PM_DEL_LCDG
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PM_DEL_LCDG_FIELDS[] =
{
    &HSP_RX_PM_DEL_LCDG_CNT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PM_DEL_LCDG_REG = 
{
    "DEL_LCDG",
#if RU_INCLUDE_DESC
    "DEL_LCDG Register",
    "Number of LCDGs",
#endif
    HSP_RX_PM_DEL_LCDG_REG_OFFSET,
    0,
    0,
    328,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_RX_PM_DEL_LCDG_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_PM_SYNC_PONID_HEC_ERR
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PM_SYNC_PONID_HEC_ERR_FIELDS[] =
{
    &HSP_RX_PM_SYNC_PONID_HEC_ERR_CNT_FIELD,
    &HSP_RX_PM_SYNC_PONID_HEC_ERR_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PM_SYNC_PONID_HEC_ERR_REG = 
{
    "SYNC_PONID_HEC_ERR",
#if RU_INCLUDE_DESC
    "SYNC_PONID_HEC_ERR Register",
    "Number of ignored PON-ID fields due to HEC errors (sync mode only)",
#endif
    HSP_RX_PM_SYNC_PONID_HEC_ERR_REG_OFFSET,
    0,
    0,
    329,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    HSP_RX_PM_SYNC_PONID_HEC_ERR_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_PM_DEL_PASS_PKT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PM_DEL_PASS_PKT_FIELDS[] =
{
    &HSP_RX_PM_DEL_PASS_PKT_CNT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PM_DEL_PASS_PKT_REG = 
{
    "DEL_PASS_PKT",
#if RU_INCLUDE_DESC
    "DEL_PASS_PKT Register",
    "Number of XGEM frames with non zero PLI before Port-ID filtering",
#endif
    HSP_RX_PM_DEL_PASS_PKT_REG_OFFSET,
    0,
    0,
    330,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_RX_PM_DEL_PASS_PKT_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_PM_BWMAP_CORRECT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PM_BWMAP_CORRECT_FIELDS[] =
{
    &HSP_RX_PM_BWMAP_CORRECT_CNT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PM_BWMAP_CORRECT_REG = 
{
    "BWMAP_CORRECT",
#if RU_INCLUDE_DESC
    "BWMAP_CORRECT Register",
    "Number of correct US BWMAP allocations (before filtering)",
#endif
    HSP_RX_PM_BWMAP_CORRECT_REG_OFFSET,
    0,
    0,
    331,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_RX_PM_BWMAP_CORRECT_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_PM_BWMAP_BURSTS
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PM_BWMAP_BURSTS_FIELDS[] =
{
    &HSP_RX_PM_BWMAP_BURSTS_CNT_FIELD,
    &HSP_RX_PM_BWMAP_BURSTS_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PM_BWMAP_BURSTS_REG = 
{
    "BWMAP_BURSTS",
#if RU_INCLUDE_DESC
    "BWMAP_BURSTS Register",
    "Number of US BWMAP burst series (after filtering; StartTime != 0xFFFF). These bursts will be passed to ONU-TX if it is enabled.",
#endif
    HSP_RX_PM_BWMAP_BURSTS_REG_OFFSET,
    0,
    0,
    332,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    HSP_RX_PM_BWMAP_BURSTS_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_PM_XHP_PASS_PKT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PM_XHP_PASS_PKT_FIELDS[] =
{
    &HSP_RX_PM_XHP_PASS_PKT_CNT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PM_XHP_PASS_PKT_REG = 
{
    "XHP_PASS_PKT",
#if RU_INCLUDE_DESC
    "XHP_PASS_PKT Register",
    "Number of XGEM frames which passed the Port-ID filtering",
#endif
    HSP_RX_PM_XHP_PASS_PKT_REG_OFFSET,
    0,
    0,
    333,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_RX_PM_XHP_PASS_PKT_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_PM_DEC_CANT_ALLOCATE
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PM_DEC_CANT_ALLOCATE_FIELDS[] =
{
    &HSP_RX_PM_DEC_CANT_ALLOCATE_CNT_FIELD,
    &HSP_RX_PM_DEC_CANT_ALLOCATE_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PM_DEC_CANT_ALLOCATE_REG = 
{
    "DEC_CANT_ALLOCATE",
#if RU_INCLUDE_DESC
    "DEC_CANT_ALLOCATE Register",
    "Number of times the cipher mechanism couldnt allocate a decryption machine",
#endif
    HSP_RX_PM_DEC_CANT_ALLOCATE_REG_OFFSET,
    0,
    0,
    334,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    HSP_RX_PM_DEC_CANT_ALLOCATE_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_PM_DEC_INVALID_KEY_IDX
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PM_DEC_INVALID_KEY_IDX_FIELDS[] =
{
    &HSP_RX_PM_DEC_INVALID_KEY_IDX_CNT_FIELD,
    &HSP_RX_PM_DEC_INVALID_KEY_IDX_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PM_DEC_INVALID_KEY_IDX_REG = 
{
    "DEC_INVALID_KEY_IDX",
#if RU_INCLUDE_DESC
    "DEC_INVALID_KEY_IDX Register",
    "Number of XGEM frames with a non-valid decryption key index",
#endif
    HSP_RX_PM_DEC_INVALID_KEY_IDX_REG_OFFSET,
    0,
    0,
    335,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    HSP_RX_PM_DEC_INVALID_KEY_IDX_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_PM_PLP_VALID_ONUID
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PM_PLP_VALID_ONUID_FIELDS[] =
{
    &HSP_RX_PM_PLP_VALID_ONUID_CNT_FIELD,
    &HSP_RX_PM_PLP_VALID_ONUID_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PM_PLP_VALID_ONUID_REG = 
{
    "PLP_VALID_ONUID",
#if RU_INCLUDE_DESC
    "PLP_VALID_ONUID %i Register",
    "Number of valid received PLOAM messages that passed the ONU ID filter (per filter)",
#endif
    HSP_RX_PM_PLP_VALID_ONUID_REG_OFFSET,
    HSP_RX_PM_PLP_VALID_ONUID_REG_RAM_CNT,
    4,
    336,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    HSP_RX_PM_PLP_VALID_ONUID_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_PM_PLP_VALID_BCST
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PM_PLP_VALID_BCST_FIELDS[] =
{
    &HSP_RX_PM_PLP_VALID_BCST_CNT_FIELD,
    &HSP_RX_PM_PLP_VALID_BCST_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PM_PLP_VALID_BCST_REG = 
{
    "PLP_VALID_BCST",
#if RU_INCLUDE_DESC
    "PLP_VALID_BCST Register",
    "Number of valid received PLOAM messages that passed the BROADCAST ONU ID filter",
#endif
    HSP_RX_PM_PLP_VALID_BCST_REG_OFFSET,
    0,
    0,
    337,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    HSP_RX_PM_PLP_VALID_BCST_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_PM_PLP_MIC_ERR
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PM_PLP_MIC_ERR_FIELDS[] =
{
    &HSP_RX_PM_PLP_MIC_ERR_CNT_FIELD,
    &HSP_RX_PM_PLP_MIC_ERR_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PM_PLP_MIC_ERR_REG = 
{
    "PLP_MIC_ERR",
#if RU_INCLUDE_DESC
    "PLP_MIC_ERR Register",
    "Number of PLOAM messages with MIC errors (after filter)",
#endif
    HSP_RX_PM_PLP_MIC_ERR_REG_OFFSET,
    0,
    0,
    338,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    HSP_RX_PM_PLP_MIC_ERR_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_PM_BWMAP_HEC_FIX
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PM_BWMAP_HEC_FIX_FIELDS[] =
{
    &HSP_RX_PM_BWMAP_HEC_FIX_CNT_FIELD,
    &HSP_RX_PM_BWMAP_HEC_FIX_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PM_BWMAP_HEC_FIX_REG = 
{
    "BWMAP_HEC_FIX",
#if RU_INCLUDE_DESC
    "BWMAP_HEC_FIX Register",
    "Number of corrected HEC errors in the US BWMAP field",
#endif
    HSP_RX_PM_BWMAP_HEC_FIX_REG_OFFSET,
    0,
    0,
    339,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    HSP_RX_PM_BWMAP_HEC_FIX_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_PM_HLEND_HEC_FIX
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PM_HLEND_HEC_FIX_FIELDS[] =
{
    &HSP_RX_PM_HLEND_HEC_FIX_CNT_FIELD,
    &HSP_RX_PM_HLEND_HEC_FIX_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PM_HLEND_HEC_FIX_REG = 
{
    "HLEND_HEC_FIX",
#if RU_INCLUDE_DESC
    "HLEND_HEC_FIX Register",
    "Number of corrected HEC errors in the HLend field",
#endif
    HSP_RX_PM_HLEND_HEC_FIX_REG_OFFSET,
    0,
    0,
    340,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    HSP_RX_PM_HLEND_HEC_FIX_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_PM_XHP_HEC_FIX
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PM_XHP_HEC_FIX_FIELDS[] =
{
    &HSP_RX_PM_XHP_HEC_FIX_CNT_FIELD,
    &HSP_RX_PM_XHP_HEC_FIX_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PM_XHP_HEC_FIX_REG = 
{
    "XHP_HEC_FIX",
#if RU_INCLUDE_DESC
    "XHP_HEC_FIX Register",
    "Number of corrected HEC errors in the XGEM header",
#endif
    HSP_RX_PM_XHP_HEC_FIX_REG_OFFSET,
    0,
    0,
    341,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    HSP_RX_PM_XHP_HEC_FIX_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_PM_SYNC_SFC_HEC_FIX
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PM_SYNC_SFC_HEC_FIX_FIELDS[] =
{
    &HSP_RX_PM_SYNC_SFC_HEC_FIX_CNT_FIELD,
    &HSP_RX_PM_SYNC_SFC_HEC_FIX_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PM_SYNC_SFC_HEC_FIX_REG = 
{
    "SYNC_SFC_HEC_FIX",
#if RU_INCLUDE_DESC
    "SYNC_SFC_HEC_FIX Register",
    "Number of corrected HEC errors in the superframe field",
#endif
    HSP_RX_PM_SYNC_SFC_HEC_FIX_REG_OFFSET,
    0,
    0,
    342,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    HSP_RX_PM_SYNC_SFC_HEC_FIX_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_PM_SYNC_PONID_HEC_FIX
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PM_SYNC_PONID_HEC_FIX_FIELDS[] =
{
    &HSP_RX_PM_SYNC_PONID_HEC_FIX_CNT_FIELD,
    &HSP_RX_PM_SYNC_PONID_HEC_FIX_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PM_SYNC_PONID_HEC_FIX_REG = 
{
    "SYNC_PONID_HEC_FIX",
#if RU_INCLUDE_DESC
    "SYNC_PONID_HEC_FIX Register",
    "Number of corrected HEC errors in the PON-ID field",
#endif
    HSP_RX_PM_SYNC_PONID_HEC_FIX_REG_OFFSET,
    0,
    0,
    343,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    HSP_RX_PM_SYNC_PONID_HEC_FIX_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_PM_XGEM_OVERRUN
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PM_XGEM_OVERRUN_FIELDS[] =
{
    &HSP_RX_PM_XGEM_OVERRUN_CNT_FIELD,
    &HSP_RX_PM_XGEM_OVERRUN_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PM_XGEM_OVERRUN_REG = 
{
    "XGEM_OVERRUN",
#if RU_INCLUDE_DESC
    "XGEM_OVERRUN Register",
    "Number of XGEM overruns between XGPON frames (decoded PLI exceeds XGTC partition)",
#endif
    HSP_RX_PM_XGEM_OVERRUN_REG_OFFSET,
    0,
    0,
    344,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    HSP_RX_PM_XGEM_OVERRUN_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_PM_BWMAP_DISCARD_DIS_TX
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PM_BWMAP_DISCARD_DIS_TX_FIELDS[] =
{
    &HSP_RX_PM_BWMAP_DISCARD_DIS_TX_CNT_FIELD,
    &HSP_RX_PM_BWMAP_DISCARD_DIS_TX_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PM_BWMAP_DISCARD_DIS_TX_REG = 
{
    "BWMAP_DISCARD_DIS_TX",
#if RU_INCLUDE_DESC
    "BWMAP_DISCARD_DIS_TX Register",
    "Number of US BWMAP bursts discarded because the transmitter is disabled (after filtering)",
#endif
    HSP_RX_PM_BWMAP_DISCARD_DIS_TX_REG_OFFSET,
    0,
    0,
    345,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    HSP_RX_PM_BWMAP_DISCARD_DIS_TX_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_PM_FEC_BIT_ERR
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PM_FEC_BIT_ERR_FIELDS[] =
{
    &HSP_RX_PM_FEC_BIT_ERR_CNT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PM_FEC_BIT_ERR_REG = 
{
    "FEC_BIT_ERR",
#if RU_INCLUDE_DESC
    "FEC_BIT_ERR Register",
    "Number of corrected FEC bits",
#endif
    HSP_RX_PM_FEC_BIT_ERR_REG_OFFSET,
    0,
    0,
    346,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_RX_PM_FEC_BIT_ERR_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_PM_FEC_SYM_ERR
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PM_FEC_SYM_ERR_FIELDS[] =
{
    &HSP_RX_PM_FEC_SYM_ERR_CNT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PM_FEC_SYM_ERR_REG = 
{
    "FEC_SYM_ERR",
#if RU_INCLUDE_DESC
    "FEC_SYM_ERR Register",
    "Number of corrected FEC symbols (bytes)",
#endif
    HSP_RX_PM_FEC_SYM_ERR_REG_OFFSET,
    0,
    0,
    347,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_RX_PM_FEC_SYM_ERR_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_PM_FEC_CW_ERR
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PM_FEC_CW_ERR_FIELDS[] =
{
    &HSP_RX_PM_FEC_CW_ERR_CNT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PM_FEC_CW_ERR_REG = 
{
    "FEC_CW_ERR",
#if RU_INCLUDE_DESC
    "FEC_CW_ERR Register",
    "Number of corrected FEC code words",
#endif
    HSP_RX_PM_FEC_CW_ERR_REG_OFFSET,
    0,
    0,
    348,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_RX_PM_FEC_CW_ERR_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_PM_FEC_UC_CW
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PM_FEC_UC_CW_FIELDS[] =
{
    &HSP_RX_PM_FEC_UC_CW_CNT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PM_FEC_UC_CW_REG = 
{
    "FEC_UC_CW",
#if RU_INCLUDE_DESC
    "FEC_UC_CW Register",
    "Number of uncorrectable FEC code words",
#endif
    HSP_RX_PM_FEC_UC_CW_REG_OFFSET,
    0,
    0,
    349,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_RX_PM_FEC_UC_CW_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_PM_BWMAP_NUM_ALLOC_TCONT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PM_BWMAP_NUM_ALLOC_TCONT_FIELDS[] =
{
    &HSP_RX_PM_BWMAP_NUM_ALLOC_TCONT_CNT_FIELD,
    &HSP_RX_PM_BWMAP_NUM_ALLOC_TCONT_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PM_BWMAP_NUM_ALLOC_TCONT_REG = 
{
    "BWMAP_NUM_ALLOC_TCONT",
#if RU_INCLUDE_DESC
    "BWMAP_NUM_ALLOC_TCONT %i Register",
    "Number of valid allocations received per T-CONT. The first eight counters are for TCONTs 0-7 and the last four are configurable in bwmap filters sections. Burst series are counted as the number of discrete allocations.",
#endif
    HSP_RX_PM_BWMAP_NUM_ALLOC_TCONT_REG_OFFSET,
    HSP_RX_PM_BWMAP_NUM_ALLOC_TCONT_REG_RAM_CNT,
    4,
    350,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    HSP_RX_PM_BWMAP_NUM_ALLOC_TCONT_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_PM_BWMAP_TOT_BW_TCONT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PM_BWMAP_TOT_BW_TCONT_FIELDS[] =
{
    &HSP_RX_PM_BWMAP_TOT_BW_TCONT_CNT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PM_BWMAP_TOT_BW_TCONT_REG = 
{
    "BWMAP_TOT_BW_TCONT",
#if RU_INCLUDE_DESC
    "BWMAP_TOT_BW_TCONT %i Register",
    "Total bandwidth allocated per T-CONT (in units of 4 bytes); calculated by summing grant sizes of valid allocations. The first eight counters are for TCONTs 0-7 and the last four are configurable in bwmap filters sections.",
#endif
    HSP_RX_PM_BWMAP_TOT_BW_TCONT_REG_OFFSET,
    HSP_RX_PM_BWMAP_TOT_BW_TCONT_REG_RAM_CNT,
    4,
    351,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_RX_PM_BWMAP_TOT_BW_TCONT_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_PM_FS_BIP_ERR
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PM_FS_BIP_ERR_FIELDS[] =
{
    &HSP_RX_PM_FS_BIP_ERR_CNT_FIELD,
    &HSP_RX_PM_FS_BIP_ERR_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PM_FS_BIP_ERR_REG = 
{
    "FS_BIP_ERR",
#if RU_INCLUDE_DESC
    "FS_BIP_ERR Register",
    "Number of BIP errors in downstream FS frames (valid in NGPON2 mode only)",
#endif
    HSP_RX_PM_FS_BIP_ERR_REG_OFFSET,
    0,
    0,
    352,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    HSP_RX_PM_FS_BIP_ERR_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_PM_XGEM_VALID_INC
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PM_XGEM_VALID_INC_FIELDS[] =
{
    &HSP_RX_PM_XGEM_VALID_INC_CNT_FIELD,
    &HSP_RX_PM_XGEM_VALID_INC_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PM_XGEM_VALID_INC_REG = 
{
    "XGEM_VALID_INC",
#if RU_INCLUDE_DESC
    "XGEM_VALID_INC Register",
    "This counter counts valid XGEM frames excluding dropped XGEM frames (Hec OK xgems, removing Idle Xgems, and before PortID filtering)",
#endif
    HSP_RX_PM_XGEM_VALID_INC_REG_OFFSET,
    0,
    0,
    353,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    HSP_RX_PM_XGEM_VALID_INC_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_PM_XGEM_COR_HEC_INC
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PM_XGEM_COR_HEC_INC_FIELDS[] =
{
    &HSP_RX_PM_XGEM_COR_HEC_INC_CNT_FIELD,
    &HSP_RX_PM_XGEM_COR_HEC_INC_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PM_XGEM_COR_HEC_INC_REG = 
{
    "XGEM_COR_HEC_INC",
#if RU_INCLUDE_DESC
    "XGEM_COR_HEC_INC Register",
    "This counter counts XGEM headers which were HEC corrected due to a single error.",
#endif
    HSP_RX_PM_XGEM_COR_HEC_INC_REG_OFFSET,
    0,
    0,
    354,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    HSP_RX_PM_XGEM_COR_HEC_INC_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_PM_XGEM_LOSS_DEL_INC
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PM_XGEM_LOSS_DEL_INC_FIELDS[] =
{
    &HSP_RX_PM_XGEM_LOSS_DEL_INC_CNT_FIELD,
    &HSP_RX_PM_XGEM_LOSS_DEL_INC_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PM_XGEM_LOSS_DEL_INC_REG = 
{
    "XGEM_LOSS_DEL_INC",
#if RU_INCLUDE_DESC
    "XGEM_LOSS_DEL_INC Register",
    "This counter counts XGEM loss of delineation events due to HEC error. all Xgems of that frame which follows that Xgem are dropped.",
#endif
    HSP_RX_PM_XGEM_LOSS_DEL_INC_REG_OFFSET,
    0,
    0,
    355,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    HSP_RX_PM_XGEM_LOSS_DEL_INC_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_PM_XGEM_ERR_PLI_INC
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PM_XGEM_ERR_PLI_INC_FIELDS[] =
{
    &HSP_RX_PM_XGEM_ERR_PLI_INC_CNT_FIELD,
    &HSP_RX_PM_XGEM_ERR_PLI_INC_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PM_XGEM_ERR_PLI_INC_REG = 
{
    "XGEM_ERR_PLI_INC",
#if RU_INCLUDE_DESC
    "XGEM_ERR_PLI_INC Register",
    "This counter counts the number of Illegal PLI events. Illegal PLI events occur when HEC check succeeds (during normal operation or loss of delineation recovery process) but PLI is larger then the number of bytes left in the current allocation."
    "This can occur in case HEC was found correct due to large number of errors.",
#endif
    HSP_RX_PM_XGEM_ERR_PLI_INC_REG_OFFSET,
    0,
    0,
    356,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    HSP_RX_PM_XGEM_ERR_PLI_INC_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_PM_XGEM_KEY_ERR_T_INC
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PM_XGEM_KEY_ERR_T_INC_FIELDS[] =
{
    &HSP_RX_PM_XGEM_KEY_ERR_T_INC_CNT_FIELD,
    &HSP_RX_PM_XGEM_KEY_ERR_T_INC_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PM_XGEM_KEY_ERR_T_INC_REG = 
{
    "XGEM_KEY_ERR_T_INC",
#if RU_INCLUDE_DESC
    "XGEM_KEY_ERR_T_INC Register",
    "Not relevant for ONU",
#endif
    HSP_RX_PM_XGEM_KEY_ERR_T_INC_REG_OFFSET,
    0,
    0,
    357,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    HSP_RX_PM_XGEM_KEY_ERR_T_INC_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_PM_XGEM_LOSS_T_INC
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PM_XGEM_LOSS_T_INC_FIELDS[] =
{
    &HSP_RX_PM_XGEM_LOSS_T_INC_CNT_FIELD,
    &HSP_RX_PM_XGEM_LOSS_T_INC_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PM_XGEM_LOSS_T_INC_REG = 
{
    "XGEM_LOSS_T_INC",
#if RU_INCLUDE_DESC
    "XGEM_LOSS_T_INC Register",
    "Not relevant for ONU",
#endif
    HSP_RX_PM_XGEM_LOSS_T_INC_REG_OFFSET,
    0,
    0,
    358,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    HSP_RX_PM_XGEM_LOSS_T_INC_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_PM_XGEM_IDLE_SUM
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PM_XGEM_IDLE_SUM_FIELDS[] =
{
    &HSP_RX_PM_XGEM_IDLE_SUM_CNT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PM_XGEM_IDLE_SUM_REG = 
{
    "XGEM_IDLE_SUM",
#if RU_INCLUDE_DESC
    "XGEM_IDLE_SUM Register",
    "Number of xgem_idle_sum",
#endif
    HSP_RX_PM_XGEM_IDLE_SUM_REG_OFFSET,
    0,
    0,
    359,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_RX_PM_XGEM_IDLE_SUM_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_PM_XHP_XGEM_PER_FLOW
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PM_XHP_XGEM_PER_FLOW_FIELDS[] =
{
    &HSP_RX_PM_XHP_XGEM_PER_FLOW_CNT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PM_XHP_XGEM_PER_FLOW_REG = 
{
    "XHP_XGEM_PER_FLOW",
#if RU_INCLUDE_DESC
    "XHP_XGEM_PER_FLOW %i Register",
    "Number of XGEM frames per flow",
#endif
    HSP_RX_PM_XHP_XGEM_PER_FLOW_REG_OFFSET,
    HSP_RX_PM_XHP_XGEM_PER_FLOW_REG_RAM_CNT,
    4,
    360,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_RX_PM_XHP_XGEM_PER_FLOW_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_PM_XHP_BYTES_PER_FLOW
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PM_XHP_BYTES_PER_FLOW_FIELDS[] =
{
    &HSP_RX_PM_XHP_BYTES_PER_FLOW_CNT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PM_XHP_BYTES_PER_FLOW_REG = 
{
    "XHP_BYTES_PER_FLOW",
#if RU_INCLUDE_DESC
    "XHP_BYTES_PER_FLOW %i Register",
    "Number of bytes received per flow",
#endif
    HSP_RX_PM_XHP_BYTES_PER_FLOW_REG_OFFSET,
    HSP_RX_PM_XHP_BYTES_PER_FLOW_REG_RAM_CNT,
    4,
    361,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_RX_PM_XHP_BYTES_PER_FLOW_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Block: HSP_RX_PM
 ******************************************************************************/
static const ru_reg_rec *HSP_RX_PM_REGS[] =
{
    &HSP_RX_PM_SYNC_LOF_REG,
    &HSP_RX_PM_BWMAP_HEC_ERR_REG,
    &HSP_RX_PM_BWMAP_INVALID_BURST_SERIES_REG,
    &HSP_RX_PM_HLEND_HEC_ERR_REG,
    &HSP_RX_PM_DEL_LCDG_REG,
    &HSP_RX_PM_SYNC_PONID_HEC_ERR_REG,
    &HSP_RX_PM_DEL_PASS_PKT_REG,
    &HSP_RX_PM_BWMAP_CORRECT_REG,
    &HSP_RX_PM_BWMAP_BURSTS_REG,
    &HSP_RX_PM_XHP_PASS_PKT_REG,
    &HSP_RX_PM_DEC_CANT_ALLOCATE_REG,
    &HSP_RX_PM_DEC_INVALID_KEY_IDX_REG,
    &HSP_RX_PM_PLP_VALID_ONUID_REG,
    &HSP_RX_PM_PLP_VALID_BCST_REG,
    &HSP_RX_PM_PLP_MIC_ERR_REG,
    &HSP_RX_PM_BWMAP_HEC_FIX_REG,
    &HSP_RX_PM_HLEND_HEC_FIX_REG,
    &HSP_RX_PM_XHP_HEC_FIX_REG,
    &HSP_RX_PM_SYNC_SFC_HEC_FIX_REG,
    &HSP_RX_PM_SYNC_PONID_HEC_FIX_REG,
    &HSP_RX_PM_XGEM_OVERRUN_REG,
    &HSP_RX_PM_BWMAP_DISCARD_DIS_TX_REG,
    &HSP_RX_PM_FEC_BIT_ERR_REG,
    &HSP_RX_PM_FEC_SYM_ERR_REG,
    &HSP_RX_PM_FEC_CW_ERR_REG,
    &HSP_RX_PM_FEC_UC_CW_REG,
    &HSP_RX_PM_BWMAP_NUM_ALLOC_TCONT_REG,
    &HSP_RX_PM_BWMAP_TOT_BW_TCONT_REG,
    &HSP_RX_PM_FS_BIP_ERR_REG,
    &HSP_RX_PM_XGEM_VALID_INC_REG,
    &HSP_RX_PM_XGEM_COR_HEC_INC_REG,
    &HSP_RX_PM_XGEM_LOSS_DEL_INC_REG,
    &HSP_RX_PM_XGEM_ERR_PLI_INC_REG,
    &HSP_RX_PM_XGEM_KEY_ERR_T_INC_REG,
    &HSP_RX_PM_XGEM_LOSS_T_INC_REG,
    &HSP_RX_PM_XGEM_IDLE_SUM_REG,
    &HSP_RX_PM_XHP_XGEM_PER_FLOW_REG,
    &HSP_RX_PM_XHP_BYTES_PER_FLOW_REG,
};

unsigned long HSP_RX_PM_ADDRS[] =
{
    0x802c1000,
};

const ru_block_rec HSP_RX_PM_BLOCK = 
{
    "HSP_RX_PM",
    HSP_RX_PM_ADDRS,
    1,
    38,
    HSP_RX_PM_REGS
};

/* End of file HSP_RX_PM.c */
