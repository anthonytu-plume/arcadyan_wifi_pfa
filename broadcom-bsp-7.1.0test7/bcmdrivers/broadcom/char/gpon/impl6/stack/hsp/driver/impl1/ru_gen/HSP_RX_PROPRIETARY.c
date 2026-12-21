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
 * Field: HSP_RX_PROPRIETARY_SYNC_CFG_PSYNC_TOL_SYNC
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_SYNC_CFG_PSYNC_TOL_SYNC_FIELD =
{
    "PSYNC_TOL_SYNC",
#if RU_INCLUDE_DESC
    "sync_psync_tol_sync",
    "PSync tolerance in sync state",
#endif
    HSP_RX_PROPRIETARY_SYNC_CFG_PSYNC_TOL_SYNC_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_SYNC_CFG_PSYNC_TOL_SYNC_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_SYNC_CFG_PSYNC_TOL_SYNC_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_SYNC_CFG_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_SYNC_CFG_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_PROPRIETARY_SYNC_CFG_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_SYNC_CFG_RESERVED0_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_SYNC_CFG_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_SYNC_CFG_PSYNC_TOL_OTHER
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_SYNC_CFG_PSYNC_TOL_OTHER_FIELD =
{
    "PSYNC_TOL_OTHER",
#if RU_INCLUDE_DESC
    "sync_psync_tol_other",
    "PSync tolerance in states other than sync",
#endif
    HSP_RX_PROPRIETARY_SYNC_CFG_PSYNC_TOL_OTHER_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_SYNC_CFG_PSYNC_TOL_OTHER_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_SYNC_CFG_PSYNC_TOL_OTHER_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_SYNC_CFG_RESERVED1
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_SYNC_CFG_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_PROPRIETARY_SYNC_CFG_RESERVED1_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_SYNC_CFG_RESERVED1_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_SYNC_CFG_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_SYNC_CFG_SFC_MSB_MASK
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_SYNC_CFG_SFC_MSB_MASK_FIELD =
{
    "SFC_MSB_MASK",
#if RU_INCLUDE_DESC
    "sync_sfc_msb_mask",
    "Mask MSB of superframe counter",
#endif
    HSP_RX_PROPRIETARY_SYNC_CFG_SFC_MSB_MASK_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_SYNC_CFG_SFC_MSB_MASK_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_SYNC_CFG_SFC_MSB_MASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_SYNC_CFG_XGD_DISABLE_HUNT
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_SYNC_CFG_XGD_DISABLE_HUNT_FIELD =
{
    "XGD_DISABLE_HUNT",
#if RU_INCLUDE_DESC
    "xgd_disable_hunt",
    "Disable hunt mode in XGEM delineator - if cell delineation is lost, whole XGTC frame is discarded",
#endif
    HSP_RX_PROPRIETARY_SYNC_CFG_XGD_DISABLE_HUNT_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_SYNC_CFG_XGD_DISABLE_HUNT_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_SYNC_CFG_XGD_DISABLE_HUNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_SYNC_CFG_XGD_STRICT_IDLE_PLI
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_SYNC_CFG_XGD_STRICT_IDLE_PLI_FIELD =
{
    "XGD_STRICT_IDLE_PLI",
#if RU_INCLUDE_DESC
    "xgd_strict_idle_pli",
    "Strict handling of idles: if PLI %% 4 != 0, XGEM frame is considered invalid",
#endif
    HSP_RX_PROPRIETARY_SYNC_CFG_XGD_STRICT_IDLE_PLI_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_SYNC_CFG_XGD_STRICT_IDLE_PLI_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_SYNC_CFG_XGD_STRICT_IDLE_PLI_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_SYNC_CFG_SYNC_PSYNC_SRC
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_SYNC_CFG_SYNC_PSYNC_SRC_FIELD =
{
    "SYNC_PSYNC_SRC",
#if RU_INCLUDE_DESC
    "sync_psync_src",
    "Source of PSYNC indication",
#endif
    HSP_RX_PROPRIETARY_SYNC_CFG_SYNC_PSYNC_SRC_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_SYNC_CFG_SYNC_PSYNC_SRC_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_SYNC_CFG_SYNC_PSYNC_SRC_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_SYNC_CFG_RESERVED2
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_SYNC_CFG_RESERVED2_FIELD =
{
    "RESERVED2",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_PROPRIETARY_SYNC_CFG_RESERVED2_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_SYNC_CFG_RESERVED2_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_SYNC_CFG_RESERVED2_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_FEC_FORCE_STATE
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_FEC_FORCE_STATE_FIELD =
{
    "STATE",
#if RU_INCLUDE_DESC
    "fec_force_state",
    "FEC force. Effective on pre-sync state and when the receiver is disabled.",
#endif
    HSP_RX_PROPRIETARY_FEC_FORCE_STATE_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_FEC_FORCE_STATE_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_FEC_FORCE_STATE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_FEC_FORCE_TYPE
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_FEC_FORCE_TYPE_FIELD =
{
    "TYPE",
#if RU_INCLUDE_DESC
    "fec_force_type",
    "Force a specific FEC type (applies only if fec_force_state is FORCE_ON)",
#endif
    HSP_RX_PROPRIETARY_FEC_FORCE_TYPE_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_FEC_FORCE_TYPE_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_FEC_FORCE_TYPE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_FEC_FORCE_IGNORE
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_FEC_FORCE_IGNORE_FIELD =
{
    "IGNORE",
#if RU_INCLUDE_DESC
    "fec_ignore",
    "Ignore parity bytes",
#endif
    HSP_RX_PROPRIETARY_FEC_FORCE_IGNORE_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_FEC_FORCE_IGNORE_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_FEC_FORCE_IGNORE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_FEC_FORCE_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_FEC_FORCE_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_PROPRIETARY_FEC_FORCE_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_FEC_FORCE_RESERVED0_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_FEC_FORCE_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_ACCESS_ENABLE
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_ACCESS_ENABLE_FIELD =
{
    "ENABLE",
#if RU_INCLUDE_DESC
    "prop_access_enable",
    "Enable processing of the proprietary access",
#endif
    HSP_RX_PROPRIETARY_ACCESS_ENABLE_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_ACCESS_ENABLE_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_ACCESS_ENABLE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_ACCESS_RECORD
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_ACCESS_RECORD_FIELD =
{
    "RECORD",
#if RU_INCLUDE_DESC
    "prop_access_record",
    "Enable recording (and counting) of the proprietary access",
#endif
    HSP_RX_PROPRIETARY_ACCESS_RECORD_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_ACCESS_RECORD_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_ACCESS_RECORD_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_ACCESS_FORCE_BIP
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_ACCESS_FORCE_BIP_FIELD =
{
    "FORCE_BIP",
#if RU_INCLUDE_DESC
    "prop_access_force_bip",
    "Force BIP processing (normally its processed only when FEC is off)",
#endif
    HSP_RX_PROPRIETARY_ACCESS_FORCE_BIP_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_ACCESS_FORCE_BIP_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_ACCESS_FORCE_BIP_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_ACCESS_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_ACCESS_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_PROPRIETARY_ACCESS_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_ACCESS_RESERVED0_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_ACCESS_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_ACCESS_ALLOCID
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_ACCESS_ALLOCID_FIELD =
{
    "ALLOCID",
#if RU_INCLUDE_DESC
    "prop_access_allocid",
    "Alloc-ID of the proprietary access",
#endif
    HSP_RX_PROPRIETARY_ACCESS_ALLOCID_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_ACCESS_ALLOCID_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_ACCESS_ALLOCID_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_ACCESS_RESERVED1
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_ACCESS_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_PROPRIETARY_ACCESS_RESERVED1_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_ACCESS_RESERVED1_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_ACCESS_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_DBG_VECT_SELECT
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_DBG_VECT_SELECT_FIELD =
{
    "SELECT",
#if RU_INCLUDE_DESC
    "debug_vector_sel",
    "Debug vector select",
#endif
    HSP_RX_PROPRIETARY_DBG_VECT_SELECT_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_DBG_VECT_SELECT_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_DBG_VECT_SELECT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_DBG_VECT_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_DBG_VECT_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_PROPRIETARY_DBG_VECT_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_DBG_VECT_RESERVED0_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_DBG_VECT_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_DBG_GENSTAT_FEC_TYPE
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_DBG_GENSTAT_FEC_TYPE_FIELD =
{
    "FEC_TYPE",
#if RU_INCLUDE_DESC
    "dbg_fec_type",
    "FEC type detected",
#endif
    HSP_RX_PROPRIETARY_DBG_GENSTAT_FEC_TYPE_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_DBG_GENSTAT_FEC_TYPE_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_DBG_GENSTAT_FEC_TYPE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_DBG_GENSTAT_SYNC_STATE
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_DBG_GENSTAT_SYNC_STATE_FIELD =
{
    "SYNC_STATE",
#if RU_INCLUDE_DESC
    "dbg_sync_state",
    "Frame synchronizer state",
#endif
    HSP_RX_PROPRIETARY_DBG_GENSTAT_SYNC_STATE_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_DBG_GENSTAT_SYNC_STATE_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_DBG_GENSTAT_SYNC_STATE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_DBG_GENSTAT_PIPE_EMPTY
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_DBG_GENSTAT_PIPE_EMPTY_FIELD =
{
    "PIPE_EMPTY",
#if RU_INCLUDE_DESC
    "dbg_pipe_empty",
    "Data pipeline empty indication",
#endif
    HSP_RX_PROPRIETARY_DBG_GENSTAT_PIPE_EMPTY_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_DBG_GENSTAT_PIPE_EMPTY_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_DBG_GENSTAT_PIPE_EMPTY_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_DBG_GENSTAT_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_DBG_GENSTAT_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_PROPRIETARY_DBG_GENSTAT_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_DBG_GENSTAT_RESERVED0_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_DBG_GENSTAT_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_DBG_GENSTAT_FEC_IND_ON_CNT
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_DBG_GENSTAT_FEC_IND_ON_CNT_FIELD =
{
    "FEC_IND_ON_CNT",
#if RU_INCLUDE_DESC
    "fec_ind_on_cnt",
    "FEC indication on count",
#endif
    HSP_RX_PROPRIETARY_DBG_GENSTAT_FEC_IND_ON_CNT_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_DBG_GENSTAT_FEC_IND_ON_CNT_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_DBG_GENSTAT_FEC_IND_ON_CNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_DBG_GENSTAT_FEC_IND_OFF_CNT
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_DBG_GENSTAT_FEC_IND_OFF_CNT_FIELD =
{
    "FEC_IND_OFF_CNT",
#if RU_INCLUDE_DESC
    "fec_ind_off_cnt",
    "FEC indication off count",
#endif
    HSP_RX_PROPRIETARY_DBG_GENSTAT_FEC_IND_OFF_CNT_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_DBG_GENSTAT_FEC_IND_OFF_CNT_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_DBG_GENSTAT_FEC_IND_OFF_CNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_DBG_GENSTAT_RESERVED1
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_DBG_GENSTAT_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_PROPRIETARY_DBG_GENSTAT_RESERVED1_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_DBG_GENSTAT_RESERVED1_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_DBG_GENSTAT_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_PLP_CFG_RELAXED_PLOAMS_PER_FRAME
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_PLP_CFG_RELAXED_PLOAMS_PER_FRAME_FIELD =
{
    "RELAXED_PLOAMS_PER_FRAME",
#if RU_INCLUDE_DESC
    "relaxed_ploams_per_frame",
    "Disable forcing of a single PLOAM per ONU/broadcast per frame.",
#endif
    HSP_RX_PROPRIETARY_PLP_CFG_RELAXED_PLOAMS_PER_FRAME_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_PLP_CFG_RELAXED_PLOAMS_PER_FRAME_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_PLP_CFG_RELAXED_PLOAMS_PER_FRAME_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_PLP_CFG_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_PLP_CFG_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_PROPRIETARY_PLP_CFG_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_PLP_CFG_RESERVED0_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_PLP_CFG_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_PM_BIP_ERR_CNT
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_PM_BIP_ERR_CNT_FIELD =
{
    "CNT",
#if RU_INCLUDE_DESC
    "cnt",
    "Count",
#endif
    HSP_RX_PROPRIETARY_PM_BIP_ERR_CNT_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_PM_BIP_ERR_CNT_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_PM_BIP_ERR_CNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_CHICKEN_XGEM_ENC_STYLE
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_CHICKEN_XGEM_ENC_STYLE_FIELD =
{
    "XGEM_ENC_STYLE",
#if RU_INCLUDE_DESC
    "xgem_enc_style",
    "XGEM AES counter style",
#endif
    HSP_RX_PROPRIETARY_CHICKEN_XGEM_ENC_STYLE_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_CHICKEN_XGEM_ENC_STYLE_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_CHICKEN_XGEM_ENC_STYLE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_CHICKEN_DISABLE_HECFIX_SYNC
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_CHICKEN_DISABLE_HECFIX_SYNC_FIELD =
{
    "DISABLE_HECFIX_SYNC",
#if RU_INCLUDE_DESC
    "disable_hecfix_sync",
    "Disable HEC correction for SFC, PON-ID and prop access",
#endif
    HSP_RX_PROPRIETARY_CHICKEN_DISABLE_HECFIX_SYNC_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_CHICKEN_DISABLE_HECFIX_SYNC_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_CHICKEN_DISABLE_HECFIX_SYNC_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_CHICKEN_DISABLE_HECFIX_XGTCH
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_CHICKEN_DISABLE_HECFIX_XGTCH_FIELD =
{
    "DISABLE_HECFIX_XGTCH",
#if RU_INCLUDE_DESC
    "disable_hecfix_xgtch",
    "Disable HEC correction for XGTC header fields - HLend and BWMAPs",
#endif
    HSP_RX_PROPRIETARY_CHICKEN_DISABLE_HECFIX_XGTCH_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_CHICKEN_DISABLE_HECFIX_XGTCH_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_CHICKEN_DISABLE_HECFIX_XGTCH_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_CHICKEN_DISABLE_HECFIX_XGEMH
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_CHICKEN_DISABLE_HECFIX_XGEMH_FIELD =
{
    "DISABLE_HECFIX_XGEMH",
#if RU_INCLUDE_DESC
    "disable_hecfix_xgemh",
    "Disable HEC correction for XGEM headers",
#endif
    HSP_RX_PROPRIETARY_CHICKEN_DISABLE_HECFIX_XGEMH_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_CHICKEN_DISABLE_HECFIX_XGEMH_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_CHICKEN_DISABLE_HECFIX_XGEMH_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_CHICKEN_DISABLE_HECDET_SYNC
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_CHICKEN_DISABLE_HECDET_SYNC_FIELD =
{
    "DISABLE_HECDET_SYNC",
#if RU_INCLUDE_DESC
    "disable_hecdet_sync",
    "Disable HEC detection for SFC, PON-ID and prop access (all structures are considered valid)",
#endif
    HSP_RX_PROPRIETARY_CHICKEN_DISABLE_HECDET_SYNC_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_CHICKEN_DISABLE_HECDET_SYNC_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_CHICKEN_DISABLE_HECDET_SYNC_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_CHICKEN_DISABLE_HECDET_XGTCH
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_CHICKEN_DISABLE_HECDET_XGTCH_FIELD =
{
    "DISABLE_HECDET_XGTCH",
#if RU_INCLUDE_DESC
    "disable_hecdet_xgtch",
    "Disable HEC detection for XGTC header fields - HLend and BWMAPs (all structures are considered valid)",
#endif
    HSP_RX_PROPRIETARY_CHICKEN_DISABLE_HECDET_XGTCH_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_CHICKEN_DISABLE_HECDET_XGTCH_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_CHICKEN_DISABLE_HECDET_XGTCH_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_CHICKEN_DISABLE_HECDET_XGEMH
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_CHICKEN_DISABLE_HECDET_XGEMH_FIELD =
{
    "DISABLE_HECDET_XGEMH",
#if RU_INCLUDE_DESC
    "disable_hecdet_xgemh",
    "Disable HEC detection for XGEM headers (all structures are considered valid)",
#endif
    HSP_RX_PROPRIETARY_CHICKEN_DISABLE_HECDET_XGEMH_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_CHICKEN_DISABLE_HECDET_XGEMH_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_CHICKEN_DISABLE_HECDET_XGEMH_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_CHICKEN_XGEM_DEL_RESYNC_PROC
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_CHICKEN_XGEM_DEL_RESYNC_PROC_FIELD =
{
    "XGEM_DEL_RESYNC_PROC",
#if RU_INCLUDE_DESC
    "xgem_del_resync_proc",
    "First XGEM to process after sync re-acquire",
#endif
    HSP_RX_PROPRIETARY_CHICKEN_XGEM_DEL_RESYNC_PROC_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_CHICKEN_XGEM_DEL_RESYNC_PROC_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_CHICKEN_XGEM_DEL_RESYNC_PROC_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_CHICKEN_BWMAP_DATA_MASK
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_CHICKEN_BWMAP_DATA_MASK_FIELD =
{
    "BWMAP_DATA_MASK",
#if RU_INCLUDE_DESC
    "bwmap_data_mask",
    "Force reserved bits in BWMAP record to zero at TX interface (only applies in 14 bit mode)",
#endif
    HSP_RX_PROPRIETARY_CHICKEN_BWMAP_DATA_MASK_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_CHICKEN_BWMAP_DATA_MASK_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_CHICKEN_BWMAP_DATA_MASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_CHICKEN_BWMAP_14BIT_MODE
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_CHICKEN_BWMAP_14BIT_MODE_FIELD =
{
    "BWMAP_14BIT_MODE",
#if RU_INCLUDE_DESC
    "bwmap_14bit_mode",
    "Use 14 bit mode for StartTime and GrantSize",
#endif
    HSP_RX_PROPRIETARY_CHICKEN_BWMAP_14BIT_MODE_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_CHICKEN_BWMAP_14BIT_MODE_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_CHICKEN_BWMAP_14BIT_MODE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_CHICKEN_HLEND_BIP_FORCE
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_CHICKEN_HLEND_BIP_FORCE_FIELD =
{
    "HLEND_BIP_FORCE",
#if RU_INCLUDE_DESC
    "hlend_bip_force",
    "Force BIP mode",
#endif
    HSP_RX_PROPRIETARY_CHICKEN_HLEND_BIP_FORCE_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_CHICKEN_HLEND_BIP_FORCE_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_CHICKEN_HLEND_BIP_FORCE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_CHICKEN_HLEND_BIP_STATE
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_CHICKEN_HLEND_BIP_STATE_FIELD =
{
    "HLEND_BIP_STATE",
#if RU_INCLUDE_DESC
    "hlend_bip_state",
    "BIP state (applicable when hlend_bip_force is set)",
#endif
    HSP_RX_PROPRIETARY_CHICKEN_HLEND_BIP_STATE_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_CHICKEN_HLEND_BIP_STATE_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_CHICKEN_HLEND_BIP_STATE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_CHICKEN_BWMAP_SERIES_FWI_IGNORE
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_CHICKEN_BWMAP_SERIES_FWI_IGNORE_FIELD =
{
    "BWMAP_SERIES_FWI_IGNORE",
#if RU_INCLUDE_DESC
    "bwmap_series_fwi_ignore",
    "Ignore FWI bit on burst series",
#endif
    HSP_RX_PROPRIETARY_CHICKEN_BWMAP_SERIES_FWI_IGNORE_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_CHICKEN_BWMAP_SERIES_FWI_IGNORE_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_CHICKEN_BWMAP_SERIES_FWI_IGNORE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_CHICKEN_HECMODE_SYNC
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_CHICKEN_HECMODE_SYNC_FIELD =
{
    "HECMODE_SYNC",
#if RU_INCLUDE_DESC
    "hec_mode_sync",
    "HEC correction type for SFC, PON-ID and prop access",
#endif
    HSP_RX_PROPRIETARY_CHICKEN_HECMODE_SYNC_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_CHICKEN_HECMODE_SYNC_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_CHICKEN_HECMODE_SYNC_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_CHICKEN_HECMODE_XGTCH
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_CHICKEN_HECMODE_XGTCH_FIELD =
{
    "HECMODE_XGTCH",
#if RU_INCLUDE_DESC
    "hec_mode_xgtch",
    "HEC correction type for XGTC header fields - HLend and BWMAPs"
    "",
#endif
    HSP_RX_PROPRIETARY_CHICKEN_HECMODE_XGTCH_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_CHICKEN_HECMODE_XGTCH_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_CHICKEN_HECMODE_XGTCH_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_CHICKEN_HECMODE_XGEMH
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_CHICKEN_HECMODE_XGEMH_FIELD =
{
    "HECMODE_XGEMH",
#if RU_INCLUDE_DESC
    "hec_mode_xgemh",
    "HEC correction type for XGEM headers"
    "",
#endif
    HSP_RX_PROPRIETARY_CHICKEN_HECMODE_XGEMH_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_CHICKEN_HECMODE_XGEMH_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_CHICKEN_HECMODE_XGEMH_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_CHICKEN_HLEND_HSP_TRAILER_FORCE
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_CHICKEN_HLEND_HSP_TRAILER_FORCE_FIELD =
{
    "HLEND_HSP_TRAILER_FORCE",
#if RU_INCLUDE_DESC
    "hlend_hsp_trailer_force",
    "Force Trailer/BIP in HSP"
    "0=No Trailer in HSP mode (default)"
    "1=Last word of XGTC is reserved for Trailer (not for XGEM Data)",
#endif
    HSP_RX_PROPRIETARY_CHICKEN_HLEND_HSP_TRAILER_FORCE_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_CHICKEN_HLEND_HSP_TRAILER_FORCE_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_CHICKEN_HLEND_HSP_TRAILER_FORCE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_CHICKEN_DISABLE_HSP_SYNC_MSMT_CNT_CLR
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_CHICKEN_DISABLE_HSP_SYNC_MSMT_CNT_CLR_FIELD =
{
    "DISABLE_HSP_SYNC_MSMT_CNT_CLR",
#if RU_INCLUDE_DESC
    "disable_hsp_sync_msmt_cnt_clr",
    "=0 to Enable clearing the Sync mismatch cntr on good first CW of LDPC"
    "=1 to disable clearing the Sync cntr on good first CW of LDPC."
    "This feature is relevant only for HSO 50G mode, keeping at Frame Sync mode when LDPC corrects PSBd errors.",
#endif
    HSP_RX_PROPRIETARY_CHICKEN_DISABLE_HSP_SYNC_MSMT_CNT_CLR_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_CHICKEN_DISABLE_HSP_SYNC_MSMT_CNT_CLR_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_CHICKEN_DISABLE_HSP_SYNC_MSMT_CNT_CLR_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_CHICKEN_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_CHICKEN_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_PROPRIETARY_CHICKEN_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_CHICKEN_RESERVED0_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_CHICKEN_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_PONID_MASK_MSB_MASK
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_PONID_MASK_MSB_MASK_FIELD =
{
    "MASK",
#if RU_INCLUDE_DESC
    "mask",
    "Mask register",
#endif
    HSP_RX_PROPRIETARY_PONID_MASK_MSB_MASK_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_PONID_MASK_MSB_MASK_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_PONID_MASK_MSB_MASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_PONID_MASK_MSB_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_PONID_MASK_MSB_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_PROPRIETARY_PONID_MASK_MSB_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_PONID_MASK_MSB_RESERVED0_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_PONID_MASK_MSB_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_PONID_MASK_LSB_MASK
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_PONID_MASK_LSB_MASK_FIELD =
{
    "MASK",
#if RU_INCLUDE_DESC
    "mask",
    "Mask register",
#endif
    HSP_RX_PROPRIETARY_PONID_MASK_LSB_MASK_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_PONID_MASK_LSB_MASK_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_PONID_MASK_LSB_MASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_IDLE_PORTID_IDLE_PORTID
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_IDLE_PORTID_IDLE_PORTID_FIELD =
{
    "IDLE_PORTID",
#if RU_INCLUDE_DESC
    "idle_portid",
    "Idle Port-ID value",
#endif
    HSP_RX_PROPRIETARY_IDLE_PORTID_IDLE_PORTID_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_IDLE_PORTID_IDLE_PORTID_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_IDLE_PORTID_IDLE_PORTID_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_IDLE_PORTID_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_IDLE_PORTID_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_PROPRIETARY_IDLE_PORTID_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_IDLE_PORTID_RESERVED0_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_IDLE_PORTID_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_FEC_BIT_POS1
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_FEC_BIT_POS1_FIELD =
{
    "FEC_BIT_POS1",
#if RU_INCLUDE_DESC
    "FEC_BIT_POS1",
    "Bit position in OC structure (without HEC) which indicates FEC on/off status"
    ""
    "Valid values: 0-50",
#endif
    HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_FEC_BIT_POS1_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_FEC_BIT_POS1_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_FEC_BIT_POS1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_FEC_ON_VAL1
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_FEC_ON_VAL1_FIELD =
{
    "FEC_ON_VAL1",
#if RU_INCLUDE_DESC
    "FEC_ON_VAL1",
    "Bit value which indicates FEC on",
#endif
    HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_FEC_ON_VAL1_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_FEC_ON_VAL1_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_FEC_ON_VAL1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_FEC_COMP_EN1
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_FEC_COMP_EN1_FIELD =
{
    "FEC_COMP_EN1",
#if RU_INCLUDE_DESC
    "FEC_COMP_EN1",
    "Enable comparator (AND relationship)",
#endif
    HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_FEC_COMP_EN1_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_FEC_COMP_EN1_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_FEC_COMP_EN1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_FEC_BIT_POS2
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_FEC_BIT_POS2_FIELD =
{
    "FEC_BIT_POS2",
#if RU_INCLUDE_DESC
    "FEC_BIT_POS2",
    "Bit position in OC structure (without HEC) which indicates FEC on/off status"
    ""
    "Valid values: 0-50",
#endif
    HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_FEC_BIT_POS2_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_FEC_BIT_POS2_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_FEC_BIT_POS2_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_FEC_ON_VAL2
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_FEC_ON_VAL2_FIELD =
{
    "FEC_ON_VAL2",
#if RU_INCLUDE_DESC
    "FEC_ON_VAL2",
    "Bit value which indicates FEC on",
#endif
    HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_FEC_ON_VAL2_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_FEC_ON_VAL2_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_FEC_ON_VAL2_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_FEC_COMP_EN2
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_FEC_COMP_EN2_FIELD =
{
    "FEC_COMP_EN2",
#if RU_INCLUDE_DESC
    "FEC_COMP_EN2",
    "Enable comparator (AND relationship)",
#endif
    HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_FEC_COMP_EN2_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_FEC_COMP_EN2_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_FEC_COMP_EN2_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_FECTYPE_STABILITY_THR
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_FECTYPE_STABILITY_THR_FIELD =
{
    "FECTYPE_STABILITY_THR",
#if RU_INCLUDE_DESC
    "FECTYPE_STABILITY_THR",
    "FEC type stability threshold"
    "(0 = feature disabled, acquisition is only done before sync)",
#endif
    HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_FECTYPE_STABILITY_THR_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_FECTYPE_STABILITY_THR_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_FECTYPE_STABILITY_THR_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_OC_SOURCE
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_OC_SOURCE_FIELD =
{
    "OC_SOURCE",
#if RU_INCLUDE_DESC
    "OC_SOURCE",
    "OC structure source for comparison",
#endif
    HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_OC_SOURCE_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_OC_SOURCE_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_OC_SOURCE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_ALLOW_OTF_CHANGE
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_ALLOW_OTF_CHANGE_FIELD =
{
    "ALLOW_OTF_CHANGE",
#if RU_INCLUDE_DESC
    "ALLOW_OTF_CHANGE",
    "Allow FEC type changes while data is processed (for FEC stability mode only; normally not enabled)",
#endif
    HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_ALLOW_OTF_CHANGE_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_ALLOW_OTF_CHANGE_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_ALLOW_OTF_CHANGE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_FEC_OFF_VAL1
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_FEC_OFF_VAL1_FIELD =
{
    "FEC_OFF_VAL1",
#if RU_INCLUDE_DESC
    "FEC_OFF_VAL1",
    "Bit value which indicates FEC off",
#endif
    HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_FEC_OFF_VAL1_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_FEC_OFF_VAL1_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_FEC_OFF_VAL1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_FEC_OFF_VAL2
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_FEC_OFF_VAL2_FIELD =
{
    "FEC_OFF_VAL2",
#if RU_INCLUDE_DESC
    "FEC_OFF_VAL2",
    "Bit value which indicates FEC off",
#endif
    HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_FEC_OFF_VAL2_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_FEC_OFF_VAL2_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_FEC_OFF_VAL2_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_RESERVED0_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS_STARTTIME
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS_STARTTIME_FIELD =
{
    "STARTTIME",
#if RU_INCLUDE_DESC
    "StartTime",
    "StartTime",
#endif
    HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS_STARTTIME_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS_STARTTIME_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS_STARTTIME_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS_GRANTSIZE
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS_GRANTSIZE_FIELD =
{
    "GRANTSIZE",
#if RU_INCLUDE_DESC
    "GrantSize",
    "GrantSize",
#endif
    HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS_GRANTSIZE_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS_GRANTSIZE_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS_GRANTSIZE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS2_PROC_ENABLE
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS2_PROC_ENABLE_FIELD =
{
    "PROC_ENABLE",
#if RU_INCLUDE_DESC
    "proc_enable",
    "Enable processing of AMCC grant",
#endif
    HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS2_PROC_ENABLE_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS2_PROC_ENABLE_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS2_PROC_ENABLE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS2_AMCC_SERIES_COND
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS2_AMCC_SERIES_COND_FIELD =
{
    "AMCC_SERIES_COND",
#if RU_INCLUDE_DESC
    "amcc_series_cond",
    "Add AMCC grant as a negative condition for burst series",
#endif
    HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS2_AMCC_SERIES_COND_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS2_AMCC_SERIES_COND_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS2_AMCC_SERIES_COND_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS2_FIRST_ONLY
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS2_FIRST_ONLY_FIELD =
{
    "FIRST_ONLY",
#if RU_INCLUDE_DESC
    "first_only",
    "AMCC grant is only handled when it is the first allocation in a bandwidth map",
#endif
    HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS2_FIRST_ONLY_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS2_FIRST_ONLY_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS2_FIRST_ONLY_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS2_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS2_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS2_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS2_RESERVED0_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS2_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS2_FLAGS
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS2_FLAGS_FIELD =
{
    "FLAGS",
#if RU_INCLUDE_DESC
    "flags",
    "AMCC flags (DBRu, PLOAMu) value",
#endif
    HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS2_FLAGS_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS2_FLAGS_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS2_FLAGS_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS2_COMP_FLAGS
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS2_COMP_FLAGS_FIELD =
{
    "COMP_FLAGS",
#if RU_INCLUDE_DESC
    "comp_flags",
    "Compare flags (DBRu, PLOAMu) for AMCC access (otherwise, these bits are ignored)",
#endif
    HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS2_COMP_FLAGS_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS2_COMP_FLAGS_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS2_COMP_FLAGS_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS2_RESERVED1
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS2_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS2_RESERVED1_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS2_RESERVED1_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS2_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS2_ALLOCID
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS2_ALLOCID_FIELD =
{
    "ALLOCID",
#if RU_INCLUDE_DESC
    "AllocID",
    "AllocID",
#endif
    HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS2_ALLOCID_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS2_ALLOCID_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS2_ALLOCID_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS2_RESERVED2
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS2_RESERVED2_FIELD =
{
    "RESERVED2",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS2_RESERVED2_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS2_RESERVED2_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS2_RESERVED2_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_K_TABLE1_D1
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_K_TABLE1_D1_FIELD =
{
    "D1",
#if RU_INCLUDE_DESC
    "D1",
    "Data value",
#endif
    HSP_RX_PROPRIETARY_K_TABLE1_D1_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_K_TABLE1_D1_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_K_TABLE1_D1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_K_TABLE1_K1
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_K_TABLE1_K1_FIELD =
{
    "K1",
#if RU_INCLUDE_DESC
    "K1",
    "K value",
#endif
    HSP_RX_PROPRIETARY_K_TABLE1_K1_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_K_TABLE1_K1_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_K_TABLE1_K1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_K_TABLE1_D2
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_K_TABLE1_D2_FIELD =
{
    "D2",
#if RU_INCLUDE_DESC
    "D2",
    "Data value",
#endif
    HSP_RX_PROPRIETARY_K_TABLE1_D2_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_K_TABLE1_D2_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_K_TABLE1_D2_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_K_TABLE1_K2
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_K_TABLE1_K2_FIELD =
{
    "K2",
#if RU_INCLUDE_DESC
    "K2",
    "K value",
#endif
    HSP_RX_PROPRIETARY_K_TABLE1_K2_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_K_TABLE1_K2_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_K_TABLE1_K2_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_K_TABLE2_D1
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_K_TABLE2_D1_FIELD =
{
    "D1",
#if RU_INCLUDE_DESC
    "D1",
    "Data value",
#endif
    HSP_RX_PROPRIETARY_K_TABLE2_D1_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_K_TABLE2_D1_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_K_TABLE2_D1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_K_TABLE2_K1
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_K_TABLE2_K1_FIELD =
{
    "K1",
#if RU_INCLUDE_DESC
    "K1",
    "K value",
#endif
    HSP_RX_PROPRIETARY_K_TABLE2_K1_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_K_TABLE2_K1_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_K_TABLE2_K1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_K_TABLE2_D2
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_K_TABLE2_D2_FIELD =
{
    "D2",
#if RU_INCLUDE_DESC
    "D2",
    "Data value",
#endif
    HSP_RX_PROPRIETARY_K_TABLE2_D2_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_K_TABLE2_D2_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_K_TABLE2_D2_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_K_TABLE2_K2
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_K_TABLE2_K2_FIELD =
{
    "K2",
#if RU_INCLUDE_DESC
    "K2",
    "K value",
#endif
    HSP_RX_PROPRIETARY_K_TABLE2_K2_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_K_TABLE2_K2_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_K_TABLE2_K2_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_UNEXPECTED_K_CNT
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_UNEXPECTED_K_CNT_FIELD =
{
    "CNT",
#if RU_INCLUDE_DESC
    "cnt",
    "Count",
#endif
    HSP_RX_PROPRIETARY_UNEXPECTED_K_CNT_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_UNEXPECTED_K_CNT_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_UNEXPECTED_K_CNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_UNEXPECTED_K_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_UNEXPECTED_K_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_PROPRIETARY_UNEXPECTED_K_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_UNEXPECTED_K_RESERVED0_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_UNEXPECTED_K_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_PLOAM_USE_DEFAULT_KEY_KEY_SELECT
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_PLOAM_USE_DEFAULT_KEY_KEY_SELECT_FIELD =
{
    "KEY_SELECT",
#if RU_INCLUDE_DESC
    "key_select",
    "0 = use ONU specific key for directed messages and broadcast key for broadcast messages"
    "1 = always use broadcast key",
#endif
    HSP_RX_PROPRIETARY_PLOAM_USE_DEFAULT_KEY_KEY_SELECT_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_PLOAM_USE_DEFAULT_KEY_KEY_SELECT_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_PLOAM_USE_DEFAULT_KEY_KEY_SELECT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_TOD_MAX_DIFF_SECS_VALUE
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_TOD_MAX_DIFF_SECS_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "Value",
    "Value",
#endif
    HSP_RX_PROPRIETARY_TOD_MAX_DIFF_SECS_VALUE_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_TOD_MAX_DIFF_SECS_VALUE_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_TOD_MAX_DIFF_SECS_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_TOD_MAX_DIFF_SECS_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_TOD_MAX_DIFF_SECS_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_PROPRIETARY_TOD_MAX_DIFF_SECS_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_TOD_MAX_DIFF_SECS_RESERVED0_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_TOD_MAX_DIFF_SECS_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_DEBUG_BUS_VALUE
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_DEBUG_BUS_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "debug_bus_val",
    "read debug bus value",
#endif
    HSP_RX_PROPRIETARY_DEBUG_BUS_VALUE_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_DEBUG_BUS_VALUE_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_DEBUG_BUS_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_CAP_WIDTH_VALUE
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_CAP_WIDTH_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "width",
    "Value",
#endif
    HSP_RX_PROPRIETARY_CAP_WIDTH_VALUE_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_CAP_WIDTH_VALUE_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_CAP_WIDTH_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PROPRIETARY_CAP_WIDTH_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_PROPRIETARY_CAP_WIDTH_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_PROPRIETARY_CAP_WIDTH_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_PROPRIETARY_CAP_WIDTH_RESERVED0_FIELD_WIDTH,
    HSP_RX_PROPRIETARY_CAP_WIDTH_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

#endif /* RU_INCLUDE_FIELD_DB */

/******************************************************************************
 * Register: HSP_RX_PROPRIETARY_SYNC_CFG
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PROPRIETARY_SYNC_CFG_FIELDS[] =
{
    &HSP_RX_PROPRIETARY_SYNC_CFG_PSYNC_TOL_SYNC_FIELD,
    &HSP_RX_PROPRIETARY_SYNC_CFG_RESERVED0_FIELD,
    &HSP_RX_PROPRIETARY_SYNC_CFG_PSYNC_TOL_OTHER_FIELD,
    &HSP_RX_PROPRIETARY_SYNC_CFG_RESERVED1_FIELD,
    &HSP_RX_PROPRIETARY_SYNC_CFG_SFC_MSB_MASK_FIELD,
    &HSP_RX_PROPRIETARY_SYNC_CFG_XGD_DISABLE_HUNT_FIELD,
    &HSP_RX_PROPRIETARY_SYNC_CFG_XGD_STRICT_IDLE_PLI_FIELD,
    &HSP_RX_PROPRIETARY_SYNC_CFG_SYNC_PSYNC_SRC_FIELD,
    &HSP_RX_PROPRIETARY_SYNC_CFG_RESERVED2_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PROPRIETARY_SYNC_CFG_REG = 
{
    "SYNC_CFG",
#if RU_INCLUDE_DESC
    "SYNC_ADDITIONAL_PARAMS Register",
    "Additional parameters for the frame synchronizer and XGEM delineator",
#endif
    HSP_RX_PROPRIETARY_SYNC_CFG_REG_OFFSET,
    0,
    0,
    292,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    9,
    HSP_RX_PROPRIETARY_SYNC_CFG_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_PROPRIETARY_FEC_FORCE
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PROPRIETARY_FEC_FORCE_FIELDS[] =
{
    &HSP_RX_PROPRIETARY_FEC_FORCE_STATE_FIELD,
    &HSP_RX_PROPRIETARY_FEC_FORCE_TYPE_FIELD,
    &HSP_RX_PROPRIETARY_FEC_FORCE_IGNORE_FIELD,
    &HSP_RX_PROPRIETARY_FEC_FORCE_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PROPRIETARY_FEC_FORCE_REG = 
{
    "FEC_FORCE",
#if RU_INCLUDE_DESC
    "FEC_FORCE Register",
    "Force FEC parameters. Can only be changed when the module is disabled.",
#endif
    HSP_RX_PROPRIETARY_FEC_FORCE_REG_OFFSET,
    0,
    0,
    293,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    4,
    HSP_RX_PROPRIETARY_FEC_FORCE_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_PROPRIETARY_ACCESS
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PROPRIETARY_ACCESS_FIELDS[] =
{
    &HSP_RX_PROPRIETARY_ACCESS_ENABLE_FIELD,
    &HSP_RX_PROPRIETARY_ACCESS_RECORD_FIELD,
    &HSP_RX_PROPRIETARY_ACCESS_FORCE_BIP_FIELD,
    &HSP_RX_PROPRIETARY_ACCESS_RESERVED0_FIELD,
    &HSP_RX_PROPRIETARY_ACCESS_ALLOCID_FIELD,
    &HSP_RX_PROPRIETARY_ACCESS_RESERVED1_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PROPRIETARY_ACCESS_REG = 
{
    "ACCESS",
#if RU_INCLUDE_DESC
    "PROPRIETARY_ACCESS_PARAMS Register",
    "Parameters of the proprietary access",
#endif
    HSP_RX_PROPRIETARY_ACCESS_REG_OFFSET,
    0,
    0,
    294,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    6,
    HSP_RX_PROPRIETARY_ACCESS_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_PROPRIETARY_DBG_VECT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PROPRIETARY_DBG_VECT_FIELDS[] =
{
    &HSP_RX_PROPRIETARY_DBG_VECT_SELECT_FIELD,
    &HSP_RX_PROPRIETARY_DBG_VECT_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PROPRIETARY_DBG_VECT_REG = 
{
    "DBG_VECT",
#if RU_INCLUDE_DESC
    "DEBUG Register",
    "Debug vector select",
#endif
    HSP_RX_PROPRIETARY_DBG_VECT_REG_OFFSET,
    0,
    0,
    295,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    HSP_RX_PROPRIETARY_DBG_VECT_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_PROPRIETARY_DBG_GENSTAT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PROPRIETARY_DBG_GENSTAT_FIELDS[] =
{
    &HSP_RX_PROPRIETARY_DBG_GENSTAT_FEC_TYPE_FIELD,
    &HSP_RX_PROPRIETARY_DBG_GENSTAT_SYNC_STATE_FIELD,
    &HSP_RX_PROPRIETARY_DBG_GENSTAT_PIPE_EMPTY_FIELD,
    &HSP_RX_PROPRIETARY_DBG_GENSTAT_RESERVED0_FIELD,
    &HSP_RX_PROPRIETARY_DBG_GENSTAT_FEC_IND_ON_CNT_FIELD,
    &HSP_RX_PROPRIETARY_DBG_GENSTAT_FEC_IND_OFF_CNT_FIELD,
    &HSP_RX_PROPRIETARY_DBG_GENSTAT_RESERVED1_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PROPRIETARY_DBG_GENSTAT_REG = 
{
    "DBG_GENSTAT",
#if RU_INCLUDE_DESC
    "GENERAL_STATUS Register",
    "General status for debug",
#endif
    HSP_RX_PROPRIETARY_DBG_GENSTAT_REG_OFFSET,
    0,
    0,
    296,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    7,
    HSP_RX_PROPRIETARY_DBG_GENSTAT_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_PROPRIETARY_PLP_CFG
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PROPRIETARY_PLP_CFG_FIELDS[] =
{
    &HSP_RX_PROPRIETARY_PLP_CFG_RELAXED_PLOAMS_PER_FRAME_FIELD,
    &HSP_RX_PROPRIETARY_PLP_CFG_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PROPRIETARY_PLP_CFG_REG = 
{
    "PLP_CFG",
#if RU_INCLUDE_DESC
    "PLP_CFG Register",
    "Additional configuration for PLOAM processor",
#endif
    HSP_RX_PROPRIETARY_PLP_CFG_REG_OFFSET,
    0,
    0,
    297,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    HSP_RX_PROPRIETARY_PLP_CFG_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_PROPRIETARY_PM_BIP_ERR
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PROPRIETARY_PM_BIP_ERR_FIELDS[] =
{
    &HSP_RX_PROPRIETARY_PM_BIP_ERR_CNT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PROPRIETARY_PM_BIP_ERR_REG = 
{
    "PM_BIP_ERR",
#if RU_INCLUDE_DESC
    "PM_BIP_ERR Register",
    "Number of BIP Errors (counted only when the module is synchronized on the incoming data stream)",
#endif
    HSP_RX_PROPRIETARY_PM_BIP_ERR_REG_OFFSET,
    0,
    0,
    298,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_RX_PROPRIETARY_PM_BIP_ERR_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_PROPRIETARY_CHICKEN
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PROPRIETARY_CHICKEN_FIELDS[] =
{
    &HSP_RX_PROPRIETARY_CHICKEN_XGEM_ENC_STYLE_FIELD,
    &HSP_RX_PROPRIETARY_CHICKEN_DISABLE_HECFIX_SYNC_FIELD,
    &HSP_RX_PROPRIETARY_CHICKEN_DISABLE_HECFIX_XGTCH_FIELD,
    &HSP_RX_PROPRIETARY_CHICKEN_DISABLE_HECFIX_XGEMH_FIELD,
    &HSP_RX_PROPRIETARY_CHICKEN_DISABLE_HECDET_SYNC_FIELD,
    &HSP_RX_PROPRIETARY_CHICKEN_DISABLE_HECDET_XGTCH_FIELD,
    &HSP_RX_PROPRIETARY_CHICKEN_DISABLE_HECDET_XGEMH_FIELD,
    &HSP_RX_PROPRIETARY_CHICKEN_XGEM_DEL_RESYNC_PROC_FIELD,
    &HSP_RX_PROPRIETARY_CHICKEN_BWMAP_DATA_MASK_FIELD,
    &HSP_RX_PROPRIETARY_CHICKEN_BWMAP_14BIT_MODE_FIELD,
    &HSP_RX_PROPRIETARY_CHICKEN_HLEND_BIP_FORCE_FIELD,
    &HSP_RX_PROPRIETARY_CHICKEN_HLEND_BIP_STATE_FIELD,
    &HSP_RX_PROPRIETARY_CHICKEN_BWMAP_SERIES_FWI_IGNORE_FIELD,
    &HSP_RX_PROPRIETARY_CHICKEN_HECMODE_SYNC_FIELD,
    &HSP_RX_PROPRIETARY_CHICKEN_HECMODE_XGTCH_FIELD,
    &HSP_RX_PROPRIETARY_CHICKEN_HECMODE_XGEMH_FIELD,
    &HSP_RX_PROPRIETARY_CHICKEN_HLEND_HSP_TRAILER_FORCE_FIELD,
    &HSP_RX_PROPRIETARY_CHICKEN_DISABLE_HSP_SYNC_MSMT_CNT_CLR_FIELD,
    &HSP_RX_PROPRIETARY_CHICKEN_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PROPRIETARY_CHICKEN_REG = 
{
    "CHICKEN",
#if RU_INCLUDE_DESC
    "CHICKEN Register",
    "Debug options to toggle optional behaviours",
#endif
    HSP_RX_PROPRIETARY_CHICKEN_REG_OFFSET,
    0,
    0,
    299,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    19,
    HSP_RX_PROPRIETARY_CHICKEN_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_PROPRIETARY_PONID_MASK_MSB
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PROPRIETARY_PONID_MASK_MSB_FIELDS[] =
{
    &HSP_RX_PROPRIETARY_PONID_MASK_MSB_MASK_FIELD,
    &HSP_RX_PROPRIETARY_PONID_MASK_MSB_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PROPRIETARY_PONID_MASK_MSB_REG = 
{
    "PONID_MASK_MSB",
#if RU_INCLUDE_DESC
    "PONID_MASK_MSB Register",
    "Mask for PON-ID consistency detection mechanism (MSB)",
#endif
    HSP_RX_PROPRIETARY_PONID_MASK_MSB_REG_OFFSET,
    0,
    0,
    300,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    HSP_RX_PROPRIETARY_PONID_MASK_MSB_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_PROPRIETARY_PONID_MASK_LSB
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PROPRIETARY_PONID_MASK_LSB_FIELDS[] =
{
    &HSP_RX_PROPRIETARY_PONID_MASK_LSB_MASK_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PROPRIETARY_PONID_MASK_LSB_REG = 
{
    "PONID_MASK_LSB",
#if RU_INCLUDE_DESC
    "PONID_MASK_LSB Register",
    "Mask for PON-ID consistency detection mechanism (LSB)",
#endif
    HSP_RX_PROPRIETARY_PONID_MASK_LSB_REG_OFFSET,
    0,
    0,
    301,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_RX_PROPRIETARY_PONID_MASK_LSB_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_PROPRIETARY_IDLE_PORTID
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PROPRIETARY_IDLE_PORTID_FIELDS[] =
{
    &HSP_RX_PROPRIETARY_IDLE_PORTID_IDLE_PORTID_FIELD,
    &HSP_RX_PROPRIETARY_IDLE_PORTID_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PROPRIETARY_IDLE_PORTID_REG = 
{
    "IDLE_PORTID",
#if RU_INCLUDE_DESC
    "IDLE_PORTID Register",
    "Idle Port-ID value for XGEM delineation",
#endif
    HSP_RX_PROPRIETARY_IDLE_PORTID_REG_OFFSET,
    0,
    0,
    302,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    HSP_RX_PROPRIETARY_IDLE_PORTID_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_FIELDS[] =
{
    &HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_FEC_BIT_POS1_FIELD,
    &HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_FEC_ON_VAL1_FIELD,
    &HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_FEC_COMP_EN1_FIELD,
    &HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_FEC_BIT_POS2_FIELD,
    &HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_FEC_ON_VAL2_FIELD,
    &HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_FEC_COMP_EN2_FIELD,
    &HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_FECTYPE_STABILITY_THR_FIELD,
    &HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_OC_SOURCE_FIELD,
    &HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_ALLOW_OTF_CHANGE_FIELD,
    &HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_FEC_OFF_VAL1_FIELD,
    &HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_FEC_OFF_VAL2_FIELD,
    &HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_REG = 
{
    "NGPON2_FEC_PARAMS",
#if RU_INCLUDE_DESC
    "NGPON2_FEC_PARAMS Register",
    "FEC on/off autodetect parameters for NGPON2 (based on OC structure)",
#endif
    HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_REG_OFFSET,
    0,
    0,
    303,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    12,
    HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS_FIELDS[] =
{
    &HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS_STARTTIME_FIELD,
    &HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS_GRANTSIZE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS_REG = 
{
    "AMCC_GRANT_PARAMS",
#if RU_INCLUDE_DESC
    "AMCC_GRANT_PARAMS Register",
    "Parameters of the AMCC grant",
#endif
    HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS_REG_OFFSET,
    0,
    0,
    304,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS2
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS2_FIELDS[] =
{
    &HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS2_PROC_ENABLE_FIELD,
    &HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS2_AMCC_SERIES_COND_FIELD,
    &HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS2_FIRST_ONLY_FIELD,
    &HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS2_RESERVED0_FIELD,
    &HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS2_FLAGS_FIELD,
    &HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS2_COMP_FLAGS_FIELD,
    &HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS2_RESERVED1_FIELD,
    &HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS2_ALLOCID_FIELD,
    &HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS2_RESERVED2_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS2_REG = 
{
    "AMCC_GRANT_PARAMS2",
#if RU_INCLUDE_DESC
    "AMCC_GRANT_PARAMS2 Register",
    "AMCC grant processing",
#endif
    HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS2_REG_OFFSET,
    0,
    0,
    305,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    9,
    HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS2_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_PROPRIETARY_K_TABLE1
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PROPRIETARY_K_TABLE1_FIELDS[] =
{
    &HSP_RX_PROPRIETARY_K_TABLE1_D1_FIELD,
    &HSP_RX_PROPRIETARY_K_TABLE1_K1_FIELD,
    &HSP_RX_PROPRIETARY_K_TABLE1_D2_FIELD,
    &HSP_RX_PROPRIETARY_K_TABLE1_K2_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PROPRIETARY_K_TABLE1_REG = 
{
    "K_TABLE1",
#if RU_INCLUDE_DESC
    "K_TABLE1 Register",
    "Translation table for K values",
#endif
    HSP_RX_PROPRIETARY_K_TABLE1_REG_OFFSET,
    0,
    0,
    306,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    4,
    HSP_RX_PROPRIETARY_K_TABLE1_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_PROPRIETARY_K_TABLE2
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PROPRIETARY_K_TABLE2_FIELDS[] =
{
    &HSP_RX_PROPRIETARY_K_TABLE2_D1_FIELD,
    &HSP_RX_PROPRIETARY_K_TABLE2_K1_FIELD,
    &HSP_RX_PROPRIETARY_K_TABLE2_D2_FIELD,
    &HSP_RX_PROPRIETARY_K_TABLE2_K2_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PROPRIETARY_K_TABLE2_REG = 
{
    "K_TABLE2",
#if RU_INCLUDE_DESC
    "K_TABLE2 Register",
    "Translation table for K values",
#endif
    HSP_RX_PROPRIETARY_K_TABLE2_REG_OFFSET,
    0,
    0,
    307,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    4,
    HSP_RX_PROPRIETARY_K_TABLE2_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_PROPRIETARY_UNEXPECTED_K
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PROPRIETARY_UNEXPECTED_K_FIELDS[] =
{
    &HSP_RX_PROPRIETARY_UNEXPECTED_K_CNT_FIELD,
    &HSP_RX_PROPRIETARY_UNEXPECTED_K_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PROPRIETARY_UNEXPECTED_K_REG = 
{
    "UNEXPECTED_K",
#if RU_INCLUDE_DESC
    "UNEXPECTED_K Register",
    "Number of unexpected/missing K characters while not in hunt state",
#endif
    HSP_RX_PROPRIETARY_UNEXPECTED_K_REG_OFFSET,
    0,
    0,
    308,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    HSP_RX_PROPRIETARY_UNEXPECTED_K_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_PROPRIETARY_PLOAM_USE_DEFAULT_KEY
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PROPRIETARY_PLOAM_USE_DEFAULT_KEY_FIELDS[] =
{
    &HSP_RX_PROPRIETARY_PLOAM_USE_DEFAULT_KEY_KEY_SELECT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PROPRIETARY_PLOAM_USE_DEFAULT_KEY_REG = 
{
    "PLOAM_USE_DEFAULT_KEY",
#if RU_INCLUDE_DESC
    "PLOAM_USE_DEFAULT_KEY Register",
    "Use default key for PLOAM MIC verification according to message type ID"
    ""
    "LSB corresponds to message type ID 0x1, MSB corresponds to message type ID 0x20",
#endif
    HSP_RX_PROPRIETARY_PLOAM_USE_DEFAULT_KEY_REG_OFFSET,
    0,
    0,
    309,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_RX_PROPRIETARY_PLOAM_USE_DEFAULT_KEY_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_PROPRIETARY_TOD_MAX_DIFF_SECS
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PROPRIETARY_TOD_MAX_DIFF_SECS_FIELDS[] =
{
    &HSP_RX_PROPRIETARY_TOD_MAX_DIFF_SECS_VALUE_FIELD,
    &HSP_RX_PROPRIETARY_TOD_MAX_DIFF_SECS_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PROPRIETARY_TOD_MAX_DIFF_SECS_REG = 
{
    "TOD_MAX_DIFF_SECS",
#if RU_INCLUDE_DESC
    "TOD_MAX_DIFF_SECS Register",
    "Reserved",
#endif
    HSP_RX_PROPRIETARY_TOD_MAX_DIFF_SECS_REG_OFFSET,
    0,
    0,
    310,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    HSP_RX_PROPRIETARY_TOD_MAX_DIFF_SECS_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_PROPRIETARY_DEBUG_BUS
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PROPRIETARY_DEBUG_BUS_FIELDS[] =
{
    &HSP_RX_PROPRIETARY_DEBUG_BUS_VALUE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PROPRIETARY_DEBUG_BUS_REG = 
{
    "DEBUG_BUS",
#if RU_INCLUDE_DESC
    "DEBUG_BUS Register",
    "Reading 32-bits debug bus",
#endif
    HSP_RX_PROPRIETARY_DEBUG_BUS_REG_OFFSET,
    0,
    0,
    311,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_RX_PROPRIETARY_DEBUG_BUS_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_PROPRIETARY_CAP_WIDTH
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PROPRIETARY_CAP_WIDTH_FIELDS[] =
{
    &HSP_RX_PROPRIETARY_CAP_WIDTH_VALUE_FIELD,
    &HSP_RX_PROPRIETARY_CAP_WIDTH_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PROPRIETARY_CAP_WIDTH_REG = 
{
    "CAP_WIDTH",
#if RU_INCLUDE_DESC
    "TOD_CAPTURE_WIDTH Register",
    "This register determine the width of the capture signal in clock cycles, so it will be wide enough to be synced to any other clock.",
#endif
    HSP_RX_PROPRIETARY_CAP_WIDTH_REG_OFFSET,
    0,
    0,
    312,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    HSP_RX_PROPRIETARY_CAP_WIDTH_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Block: HSP_RX_PROPRIETARY
 ******************************************************************************/
static const ru_reg_rec *HSP_RX_PROPRIETARY_REGS[] =
{
    &HSP_RX_PROPRIETARY_SYNC_CFG_REG,
    &HSP_RX_PROPRIETARY_FEC_FORCE_REG,
    &HSP_RX_PROPRIETARY_ACCESS_REG,
    &HSP_RX_PROPRIETARY_DBG_VECT_REG,
    &HSP_RX_PROPRIETARY_DBG_GENSTAT_REG,
    &HSP_RX_PROPRIETARY_PLP_CFG_REG,
    &HSP_RX_PROPRIETARY_PM_BIP_ERR_REG,
    &HSP_RX_PROPRIETARY_CHICKEN_REG,
    &HSP_RX_PROPRIETARY_PONID_MASK_MSB_REG,
    &HSP_RX_PROPRIETARY_PONID_MASK_LSB_REG,
    &HSP_RX_PROPRIETARY_IDLE_PORTID_REG,
    &HSP_RX_PROPRIETARY_NGPON2_FEC_PARAMS_REG,
    &HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS_REG,
    &HSP_RX_PROPRIETARY_AMCC_GRANT_PARAMS2_REG,
    &HSP_RX_PROPRIETARY_K_TABLE1_REG,
    &HSP_RX_PROPRIETARY_K_TABLE2_REG,
    &HSP_RX_PROPRIETARY_UNEXPECTED_K_REG,
    &HSP_RX_PROPRIETARY_PLOAM_USE_DEFAULT_KEY_REG,
    &HSP_RX_PROPRIETARY_TOD_MAX_DIFF_SECS_REG,
    &HSP_RX_PROPRIETARY_DEBUG_BUS_REG,
    &HSP_RX_PROPRIETARY_CAP_WIDTH_REG,
};

unsigned long HSP_RX_PROPRIETARY_ADDRS[] =
{
    0x802c0f00,
};

const ru_block_rec HSP_RX_PROPRIETARY_BLOCK = 
{
    "HSP_RX_PROPRIETARY",
    HSP_RX_PROPRIETARY_ADDRS,
    1,
    21,
    HSP_RX_PROPRIETARY_REGS
};

/* End of file HSP_RX_PROPRIETARY.c */
