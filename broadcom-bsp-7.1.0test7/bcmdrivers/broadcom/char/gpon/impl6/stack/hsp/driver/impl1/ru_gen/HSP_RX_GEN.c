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
 * Field: HSP_RX_GEN_RCVRSTAT_FRAME_SYNC_STATE
 ******************************************************************************/
const ru_field_rec HSP_RX_GEN_RCVRSTAT_FRAME_SYNC_STATE_FIELD =
{
    "FRAME_SYNC_STATE",
#if RU_INCLUDE_DESC
    "frame_sync_state",
    "Indicates the state of the frame synchronizer",
#endif
    HSP_RX_GEN_RCVRSTAT_FRAME_SYNC_STATE_FIELD_MASK,
    0,
    HSP_RX_GEN_RCVRSTAT_FRAME_SYNC_STATE_FIELD_WIDTH,
    HSP_RX_GEN_RCVRSTAT_FRAME_SYNC_STATE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_GEN_RCVRSTAT_XGEM_SYNC_STATE
 ******************************************************************************/
const ru_field_rec HSP_RX_GEN_RCVRSTAT_XGEM_SYNC_STATE_FIELD =
{
    "XGEM_SYNC_STATE",
#if RU_INCLUDE_DESC
    "xgem_sync_state",
    "Indicates the state of the XGEM synchronizer",
#endif
    HSP_RX_GEN_RCVRSTAT_XGEM_SYNC_STATE_FIELD_MASK,
    0,
    HSP_RX_GEN_RCVRSTAT_XGEM_SYNC_STATE_FIELD_WIDTH,
    HSP_RX_GEN_RCVRSTAT_XGEM_SYNC_STATE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_GEN_RCVRSTAT_PONID_CONSIST_STATE
 ******************************************************************************/
const ru_field_rec HSP_RX_GEN_RCVRSTAT_PONID_CONSIST_STATE_FIELD =
{
    "PONID_CONSIST_STATE",
#if RU_INCLUDE_DESC
    "ponid_consist_state",
    "PON-ID tracker consistency state",
#endif
    HSP_RX_GEN_RCVRSTAT_PONID_CONSIST_STATE_FIELD_MASK,
    0,
    HSP_RX_GEN_RCVRSTAT_PONID_CONSIST_STATE_FIELD_WIDTH,
    HSP_RX_GEN_RCVRSTAT_PONID_CONSIST_STATE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_GEN_RCVRSTAT_FWI_STATE
 ******************************************************************************/
const ru_field_rec HSP_RX_GEN_RCVRSTAT_FWI_STATE_FIELD =
{
    "FWI_STATE",
#if RU_INCLUDE_DESC
    "fwi_state",
    "State of force wakeup field in BWMAPs",
#endif
    HSP_RX_GEN_RCVRSTAT_FWI_STATE_FIELD_MASK,
    0,
    HSP_RX_GEN_RCVRSTAT_FWI_STATE_FIELD_WIDTH,
    HSP_RX_GEN_RCVRSTAT_FWI_STATE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_GEN_RCVRSTAT_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_GEN_RCVRSTAT_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_GEN_RCVRSTAT_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_GEN_RCVRSTAT_RESERVED0_FIELD_WIDTH,
    HSP_RX_GEN_RCVRSTAT_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_GEN_RCVRCFG_RX_ENABLE
 ******************************************************************************/
const ru_field_rec HSP_RX_GEN_RCVRCFG_RX_ENABLE_FIELD =
{
    "RX_ENABLE",
#if RU_INCLUDE_DESC
    "rx_enable",
    "Enables/disables the entire receiver unit. This field can be changed on-the-fly during operation. Changes take effect on frame boundaries. Wait at least 1msec between changes."
    ""
    "Configuration, status and statistics are not lost on disable.",
#endif
    HSP_RX_GEN_RCVRCFG_RX_ENABLE_FIELD_MASK,
    0,
    HSP_RX_GEN_RCVRCFG_RX_ENABLE_FIELD_WIDTH,
    HSP_RX_GEN_RCVRCFG_RX_ENABLE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_GEN_RCVRCFG_DESC_DISABLE
 ******************************************************************************/
const ru_field_rec HSP_RX_GEN_RCVRCFG_DESC_DISABLE_FIELD =
{
    "DESC_DISABLE",
#if RU_INCLUDE_DESC
    "desc_disable",
    "Bypasses the descrambler so that the incoming data is passed as-is to the internal units without descrambling. This field can be changed on-the-fly during operation and takes effect on frame boundaries.",
#endif
    HSP_RX_GEN_RCVRCFG_DESC_DISABLE_FIELD_MASK,
    0,
    HSP_RX_GEN_RCVRCFG_DESC_DISABLE_FIELD_WIDTH,
    HSP_RX_GEN_RCVRCFG_DESC_DISABLE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_GEN_RCVRCFG_MAC_MODE
 ******************************************************************************/
const ru_field_rec HSP_RX_GEN_RCVRCFG_MAC_MODE_FIELD =
{
    "MAC_MODE",
#if RU_INCLUDE_DESC
    "mac_mode",
    "Selects MAC mode: XGPON1 (G.987) or NGPON2 (G.989) and rate."
    "It is only allowed to change this field when the MAC is disabled."
    "",
#endif
    HSP_RX_GEN_RCVRCFG_MAC_MODE_FIELD_MASK,
    0,
    HSP_RX_GEN_RCVRCFG_MAC_MODE_FIELD_WIDTH,
    HSP_RX_GEN_RCVRCFG_MAC_MODE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_GEN_RCVRCFG_LOOPBACK_ENABLE
 ******************************************************************************/
const ru_field_rec HSP_RX_GEN_RCVRCFG_LOOPBACK_ENABLE_FIELD =
{
    "LOOPBACK_ENABLE",
#if RU_INCLUDE_DESC
    "loopback_enable",
    "Reserved for loopback. This field can be changed on-the-fly during operation."
    ""
    "Loopback operation requires TM FIFO to be enabled.",
#endif
    HSP_RX_GEN_RCVRCFG_LOOPBACK_ENABLE_FIELD_MASK,
    0,
    HSP_RX_GEN_RCVRCFG_LOOPBACK_ENABLE_FIELD_WIDTH,
    HSP_RX_GEN_RCVRCFG_LOOPBACK_ENABLE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_GEN_RCVRCFG_TMF_ENABLE
 ******************************************************************************/
const ru_field_rec HSP_RX_GEN_RCVRCFG_TMF_ENABLE_FIELD =
{
    "TMF_ENABLE",
#if RU_INCLUDE_DESC
    "tmf_enable",
    "Enables/disables TM interface. This field can be changed on-the-fly during operation.",
#endif
    HSP_RX_GEN_RCVRCFG_TMF_ENABLE_FIELD_MASK,
    0,
    HSP_RX_GEN_RCVRCFG_TMF_ENABLE_FIELD_WIDTH,
    HSP_RX_GEN_RCVRCFG_TMF_ENABLE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_GEN_RCVRCFG_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_GEN_RCVRCFG_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_GEN_RCVRCFG_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_GEN_RCVRCFG_RESERVED0_FIELD_WIDTH,
    HSP_RX_GEN_RCVRCFG_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_GEN_RCVRCFG_RX_DATA_INVERT
 ******************************************************************************/
const ru_field_rec HSP_RX_GEN_RCVRCFG_RX_DATA_INVERT_FIELD =
{
    "RX_DATA_INVERT",
#if RU_INCLUDE_DESC
    "rx_data_invert",
    "This bit controls the polarity of the GPON RX data input.",
#endif
    HSP_RX_GEN_RCVRCFG_RX_DATA_INVERT_FIELD_MASK,
    0,
    HSP_RX_GEN_RCVRCFG_RX_DATA_INVERT_FIELD_WIDTH,
    HSP_RX_GEN_RCVRCFG_RX_DATA_INVERT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_GEN_RCVRCFG_K_8B10B
 ******************************************************************************/
const ru_field_rec HSP_RX_GEN_RCVRCFG_K_8B10B_FIELD =
{
    "K_8B10B",
#if RU_INCLUDE_DESC
    "k_8b10b",
    "Process K characters for 8b/10b mode."
    "It is only allowed to change this field when the MAC is disabled."
    "",
#endif
    HSP_RX_GEN_RCVRCFG_K_8B10B_FIELD_MASK,
    0,
    HSP_RX_GEN_RCVRCFG_K_8B10B_FIELD_WIDTH,
    HSP_RX_GEN_RCVRCFG_K_8B10B_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_GEN_RCVRCFG_MAC_MODE_HSP
 ******************************************************************************/
const ru_field_rec HSP_RX_GEN_RCVRCFG_MAC_MODE_HSP_FIELD =
{
    "MAC_MODE_HSP",
#if RU_INCLUDE_DESC
    "mac_mode_hsp",
    "Mac mode for MAIZE HSP. for AES only."
    "00 = 10G XGPON"
    "01 = 25G MSA"
    "10 = 50G HSP"
    "11 = Rsrv"
    "",
#endif
    HSP_RX_GEN_RCVRCFG_MAC_MODE_HSP_FIELD_MASK,
    0,
    HSP_RX_GEN_RCVRCFG_MAC_MODE_HSP_FIELD_WIDTH,
    HSP_RX_GEN_RCVRCFG_MAC_MODE_HSP_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_GEN_RCVRCFG_LDPC_FLEX_FEC_HSP
 ******************************************************************************/
const ru_field_rec HSP_RX_GEN_RCVRCFG_LDPC_FLEX_FEC_HSP_FIELD =
{
    "LDPC_FLEX_FEC_HSP",
#if RU_INCLUDE_DESC
    "ldpc_flex_fec_hsp",
    "LDPC flex fec value for HSP mode",
#endif
    HSP_RX_GEN_RCVRCFG_LDPC_FLEX_FEC_HSP_FIELD_MASK,
    0,
    HSP_RX_GEN_RCVRCFG_LDPC_FLEX_FEC_HSP_FIELD_WIDTH,
    HSP_RX_GEN_RCVRCFG_LDPC_FLEX_FEC_HSP_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_GEN_RCVRCFG_LDPC_FLEX_FEC_MSA
 ******************************************************************************/
const ru_field_rec HSP_RX_GEN_RCVRCFG_LDPC_FLEX_FEC_MSA_FIELD =
{
    "LDPC_FLEX_FEC_MSA",
#if RU_INCLUDE_DESC
    "ldpc_flex_fec_msa",
    "LDPC flex fec value for msa mode",
#endif
    HSP_RX_GEN_RCVRCFG_LDPC_FLEX_FEC_MSA_FIELD_MASK,
    0,
    HSP_RX_GEN_RCVRCFG_LDPC_FLEX_FEC_MSA_FIELD_WIDTH,
    HSP_RX_GEN_RCVRCFG_LDPC_FLEX_FEC_MSA_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_GEN_RCVRCFG_AES_IFC_LEN
 ******************************************************************************/
const ru_field_rec HSP_RX_GEN_RCVRCFG_AES_IFC_LEN_FIELD =
{
    "AES_IFC_LEN",
#if RU_INCLUDE_DESC
    "aes_ifc_len",
    "AES IFC len:"
    "0-14bit DS IFC (XGS)"
    "1-15bit DS IFC (MSA)"
    "2-16bit DS IFC (HSP)"
    ""
    "",
#endif
    HSP_RX_GEN_RCVRCFG_AES_IFC_LEN_FIELD_MASK,
    0,
    HSP_RX_GEN_RCVRCFG_AES_IFC_LEN_FIELD_WIDTH,
    HSP_RX_GEN_RCVRCFG_AES_IFC_LEN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_GEN_RCVRCFG_AES_IFC_LEN_SEL
 ******************************************************************************/
const ru_field_rec HSP_RX_GEN_RCVRCFG_AES_IFC_LEN_SEL_FIELD =
{
    "AES_IFC_LEN_SEL",
#if RU_INCLUDE_DESC
    "aes_ifc_len_sel",
    "a chicken bit, to select AES_IFC LEN for AES, instead of mac_mode_hsp:"
    "0=take mac_mode_hsp for AES IFC."
    "1=take aes_ifc_len for AES IFC",
#endif
    HSP_RX_GEN_RCVRCFG_AES_IFC_LEN_SEL_FIELD_MASK,
    0,
    HSP_RX_GEN_RCVRCFG_AES_IFC_LEN_SEL_FIELD_WIDTH,
    HSP_RX_GEN_RCVRCFG_AES_IFC_LEN_SEL_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_GEN_RCVRCFG_HSPRX_ALLOW_ENHANCEMENTS
 ******************************************************************************/
const ru_field_rec HSP_RX_GEN_RCVRCFG_HSPRX_ALLOW_ENHANCEMENTS_FIELD =
{
    "HSPRX_ALLOW_ENHANCEMENTS",
#if RU_INCLUDE_DESC
    "hsprx_allow_enhancements",
    "HSPRX allow enhancements features",
#endif
    HSP_RX_GEN_RCVRCFG_HSPRX_ALLOW_ENHANCEMENTS_FIELD_MASK,
    0,
    HSP_RX_GEN_RCVRCFG_HSPRX_ALLOW_ENHANCEMENTS_FIELD_WIDTH,
    HSP_RX_GEN_RCVRCFG_HSPRX_ALLOW_ENHANCEMENTS_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_GEN_RCVRCFG_HSPRX_DISABLE_NGPON2
 ******************************************************************************/
const ru_field_rec HSP_RX_GEN_RCVRCFG_HSPRX_DISABLE_NGPON2_FIELD =
{
    "HSPRX_DISABLE_NGPON2",
#if RU_INCLUDE_DESC
    "hsprx_disable_ngpon2",
    "HSPRX disable NGPON2",
#endif
    HSP_RX_GEN_RCVRCFG_HSPRX_DISABLE_NGPON2_FIELD_MASK,
    0,
    HSP_RX_GEN_RCVRCFG_HSPRX_DISABLE_NGPON2_FIELD_WIDTH,
    HSP_RX_GEN_RCVRCFG_HSPRX_DISABLE_NGPON2_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_GEN_RCVRCFG_RESERVED1
 ******************************************************************************/
const ru_field_rec HSP_RX_GEN_RCVRCFG_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_GEN_RCVRCFG_RESERVED1_FIELD_MASK,
    0,
    HSP_RX_GEN_RCVRCFG_RESERVED1_FIELD_WIDTH,
    HSP_RX_GEN_RCVRCFG_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_GEN_SYNC_CFG_SYNC_LOSS_THR
 ******************************************************************************/
const ru_field_rec HSP_RX_GEN_SYNC_CFG_SYNC_LOSS_THR_FIELD =
{
    "SYNC_LOSS_THR",
#if RU_INCLUDE_DESC
    "sync_loss_thr",
    "Number of consecutive incorrect PSync/SFC values required for assertion of the LOF alarm. This value should be changed only when the receiver is disabled."
    "The Nth frame is the last one to be processed.",
#endif
    HSP_RX_GEN_SYNC_CFG_SYNC_LOSS_THR_FIELD_MASK,
    0,
    HSP_RX_GEN_SYNC_CFG_SYNC_LOSS_THR_FIELD_WIDTH,
    HSP_RX_GEN_SYNC_CFG_SYNC_LOSS_THR_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_GEN_SYNC_CFG_SYNC_ACQ_THR
 ******************************************************************************/
const ru_field_rec HSP_RX_GEN_SYNC_CFG_SYNC_ACQ_THR_FIELD =
{
    "SYNC_ACQ_THR",
#if RU_INCLUDE_DESC
    "sync_acq_thr",
    "Number of consecutive correct PSync and SFC values required for de-assertion of the LOF alarm. This value should be changed only when the receiver is disabled.",
#endif
    HSP_RX_GEN_SYNC_CFG_SYNC_ACQ_THR_FIELD_MASK,
    0,
    HSP_RX_GEN_SYNC_CFG_SYNC_ACQ_THR_FIELD_WIDTH,
    HSP_RX_GEN_SYNC_CFG_SYNC_ACQ_THR_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_GEN_SYNC_CFG_PONID_ACQ_THR
 ******************************************************************************/
const ru_field_rec HSP_RX_GEN_SYNC_CFG_PONID_ACQ_THR_FIELD =
{
    "PONID_ACQ_THR",
#if RU_INCLUDE_DESC
    "ponid_acq_thr",
    "Number of consecutive consistent PON-ID values to adopt a new value, minus one. This value should be changed only when the receiver is disabled.",
#endif
    HSP_RX_GEN_SYNC_CFG_PONID_ACQ_THR_FIELD_MASK,
    0,
    HSP_RX_GEN_SYNC_CFG_PONID_ACQ_THR_FIELD_WIDTH,
    HSP_RX_GEN_SYNC_CFG_PONID_ACQ_THR_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_GEN_SYNC_CFG_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_GEN_SYNC_CFG_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_GEN_SYNC_CFG_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_GEN_SYNC_CFG_RESERVED0_FIELD_WIDTH,
    HSP_RX_GEN_SYNC_CFG_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_GEN_SYNC_CFG_EXT_SYNC_HOLDOVER
 ******************************************************************************/
const ru_field_rec HSP_RX_GEN_SYNC_CFG_EXT_SYNC_HOLDOVER_FIELD =
{
    "EXT_SYNC_HOLDOVER",
#if RU_INCLUDE_DESC
    "ext_sync_holdover_enable",
    "Enable holdover mode of the start of frame signal output (does not survive negation and re-assertion of rx_enable).",
#endif
    HSP_RX_GEN_SYNC_CFG_EXT_SYNC_HOLDOVER_FIELD_MASK,
    0,
    HSP_RX_GEN_SYNC_CFG_EXT_SYNC_HOLDOVER_FIELD_WIDTH,
    HSP_RX_GEN_SYNC_CFG_EXT_SYNC_HOLDOVER_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_GEN_SYNC_CFG_RESERVED1
 ******************************************************************************/
const ru_field_rec HSP_RX_GEN_SYNC_CFG_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_GEN_SYNC_CFG_RESERVED1_FIELD_MASK,
    0,
    HSP_RX_GEN_SYNC_CFG_RESERVED1_FIELD_WIDTH,
    HSP_RX_GEN_SYNC_CFG_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_GEN_SYNC_STAT_SYNC_CUR_ALIGN
 ******************************************************************************/
const ru_field_rec HSP_RX_GEN_SYNC_STAT_SYNC_CUR_ALIGN_FIELD =
{
    "SYNC_CUR_ALIGN",
#if RU_INCLUDE_DESC
    "sync_cur_align",
    "Current bit alignment",
#endif
    HSP_RX_GEN_SYNC_STAT_SYNC_CUR_ALIGN_FIELD_MASK,
    0,
    HSP_RX_GEN_SYNC_STAT_SYNC_CUR_ALIGN_FIELD_WIDTH,
    HSP_RX_GEN_SYNC_STAT_SYNC_CUR_ALIGN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_GEN_SYNC_STAT_R1
 ******************************************************************************/
const ru_field_rec HSP_RX_GEN_SYNC_STAT_R1_FIELD =
{
    "R1",
#if RU_INCLUDE_DESC
    "R1",
    "R1",
#endif
    HSP_RX_GEN_SYNC_STAT_R1_FIELD_MASK,
    0,
    HSP_RX_GEN_SYNC_STAT_R1_FIELD_WIDTH,
    HSP_RX_GEN_SYNC_STAT_R1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_GEN_SYNC_STAT_SYNC_MATCH_CTR
 ******************************************************************************/
const ru_field_rec HSP_RX_GEN_SYNC_STAT_SYNC_MATCH_CTR_FIELD =
{
    "SYNC_MATCH_CTR",
#if RU_INCLUDE_DESC
    "sync_match_ctr",
    "Sync machine match counter",
#endif
    HSP_RX_GEN_SYNC_STAT_SYNC_MATCH_CTR_FIELD_MASK,
    0,
    HSP_RX_GEN_SYNC_STAT_SYNC_MATCH_CTR_FIELD_WIDTH,
    HSP_RX_GEN_SYNC_STAT_SYNC_MATCH_CTR_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_GEN_SYNC_STAT_SYNC_MISMATCH_CTR
 ******************************************************************************/
const ru_field_rec HSP_RX_GEN_SYNC_STAT_SYNC_MISMATCH_CTR_FIELD =
{
    "SYNC_MISMATCH_CTR",
#if RU_INCLUDE_DESC
    "sync_mismatch_ctr",
    "Sync machine mismatch counter",
#endif
    HSP_RX_GEN_SYNC_STAT_SYNC_MISMATCH_CTR_FIELD_MASK,
    0,
    HSP_RX_GEN_SYNC_STAT_SYNC_MISMATCH_CTR_FIELD_WIDTH,
    HSP_RX_GEN_SYNC_STAT_SYNC_MISMATCH_CTR_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_GEN_SYNC_STAT_R2
 ******************************************************************************/
const ru_field_rec HSP_RX_GEN_SYNC_STAT_R2_FIELD =
{
    "R2",
#if RU_INCLUDE_DESC
    "R2",
    "R2",
#endif
    HSP_RX_GEN_SYNC_STAT_R2_FIELD_MASK,
    0,
    HSP_RX_GEN_SYNC_STAT_R2_FIELD_WIDTH,
    HSP_RX_GEN_SYNC_STAT_R2_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_GEN_SYNC_PSYNC_VALUE_MS_VALUE
 ******************************************************************************/
const ru_field_rec HSP_RX_GEN_SYNC_PSYNC_VALUE_MS_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "Value",
    "Sets the most significant half of the expected PSync word",
#endif
    HSP_RX_GEN_SYNC_PSYNC_VALUE_MS_VALUE_FIELD_MASK,
    0,
    HSP_RX_GEN_SYNC_PSYNC_VALUE_MS_VALUE_FIELD_WIDTH,
    HSP_RX_GEN_SYNC_PSYNC_VALUE_MS_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_GEN_SYNC_PSYNC_VALUE_LS_VALUE
 ******************************************************************************/
const ru_field_rec HSP_RX_GEN_SYNC_PSYNC_VALUE_LS_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "Value",
    "Sets the least significant half of the expected PSync word. This value should be changed only when the receiver is disabled.",
#endif
    HSP_RX_GEN_SYNC_PSYNC_VALUE_LS_VALUE_FIELD_MASK,
    0,
    HSP_RX_GEN_SYNC_PSYNC_VALUE_LS_VALUE_FIELD_WIDTH,
    HSP_RX_GEN_SYNC_PSYNC_VALUE_LS_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_GEN_SYNC_FRAME_LENGTH_VALUE
 ******************************************************************************/
const ru_field_rec HSP_RX_GEN_SYNC_FRAME_LENGTH_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "Value",
    "Sets the PON frame length (in Words)."
    "10G: 0x97e0"
    "25G: 0x17BB0"
    "50G: 0x2F760 (Default)",
#endif
    HSP_RX_GEN_SYNC_FRAME_LENGTH_VALUE_FIELD_MASK,
    0,
    HSP_RX_GEN_SYNC_FRAME_LENGTH_VALUE_FIELD_WIDTH,
    HSP_RX_GEN_SYNC_FRAME_LENGTH_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_GEN_SYNC_FRAME_LENGTH_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_GEN_SYNC_FRAME_LENGTH_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_GEN_SYNC_FRAME_LENGTH_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_GEN_SYNC_FRAME_LENGTH_RESERVED0_FIELD_WIDTH,
    HSP_RX_GEN_SYNC_FRAME_LENGTH_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_GEN_RANDOM_SEED_RANDOM_SEED
 ******************************************************************************/
const ru_field_rec HSP_RX_GEN_RANDOM_SEED_RANDOM_SEED_FIELD =
{
    "RANDOM_SEED",
#if RU_INCLUDE_DESC
    "Random_Seed",
    "Random seed",
#endif
    HSP_RX_GEN_RANDOM_SEED_RANDOM_SEED_FIELD_MASK,
    0,
    HSP_RX_GEN_RANDOM_SEED_RANDOM_SEED_FIELD_WIDTH,
    HSP_RX_GEN_RANDOM_SEED_RANDOM_SEED_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_GEN_SYNC_PONID_MS_ADMIN_LABEL_MSB
 ******************************************************************************/
const ru_field_rec HSP_RX_GEN_SYNC_PONID_MS_ADMIN_LABEL_MSB_FIELD =
{
    "ADMIN_LABEL_MSB",
#if RU_INCLUDE_DESC
    "ADMIN_LABEL_MSB",
    "Administrative label - most significant bits",
#endif
    HSP_RX_GEN_SYNC_PONID_MS_ADMIN_LABEL_MSB_FIELD_MASK,
    0,
    HSP_RX_GEN_SYNC_PONID_MS_ADMIN_LABEL_MSB_FIELD_WIDTH,
    HSP_RX_GEN_SYNC_PONID_MS_ADMIN_LABEL_MSB_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_GEN_SYNC_PONID_MS_PIT_LINK_TYPE
 ******************************************************************************/
const ru_field_rec HSP_RX_GEN_SYNC_PONID_MS_PIT_LINK_TYPE_FIELD =
{
    "PIT_LINK_TYPE",
#if RU_INCLUDE_DESC
    "PIT_LINK_TYPE",
    "PON-ID type - link type",
#endif
    HSP_RX_GEN_SYNC_PONID_MS_PIT_LINK_TYPE_FIELD_MASK,
    0,
    HSP_RX_GEN_SYNC_PONID_MS_PIT_LINK_TYPE_FIELD_WIDTH,
    HSP_RX_GEN_SYNC_PONID_MS_PIT_LINK_TYPE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_GEN_SYNC_PONID_MS_PIT_P_BIT
 ******************************************************************************/
const ru_field_rec HSP_RX_GEN_SYNC_PONID_MS_PIT_P_BIT_FIELD =
{
    "PIT_P_BIT",
#if RU_INCLUDE_DESC
    "PIT_P_BIT",
    "PON-ID type - P bit",
#endif
    HSP_RX_GEN_SYNC_PONID_MS_PIT_P_BIT_FIELD_MASK,
    0,
    HSP_RX_GEN_SYNC_PONID_MS_PIT_P_BIT_FIELD_WIDTH,
    HSP_RX_GEN_SYNC_PONID_MS_PIT_P_BIT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_GEN_SYNC_PONID_MS_PIT_DS_FEC
 ******************************************************************************/
const ru_field_rec HSP_RX_GEN_SYNC_PONID_MS_PIT_DS_FEC_FIELD =
{
    "PIT_DS_FEC",
#if RU_INCLUDE_DESC
    "PIT_DS_FEC",
    "PON-ID type - downstream FEC indication",
#endif
    HSP_RX_GEN_SYNC_PONID_MS_PIT_DS_FEC_FIELD_MASK,
    0,
    HSP_RX_GEN_SYNC_PONID_MS_PIT_DS_FEC_FIELD_WIDTH,
    HSP_RX_GEN_SYNC_PONID_MS_PIT_DS_FEC_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_GEN_SYNC_PONID_MS_PIT_ODN_CLASS
 ******************************************************************************/
const ru_field_rec HSP_RX_GEN_SYNC_PONID_MS_PIT_ODN_CLASS_FIELD =
{
    "PIT_ODN_CLASS",
#if RU_INCLUDE_DESC
    "PIT_ODN_CLASS",
    "PON-ID type - ODN class",
#endif
    HSP_RX_GEN_SYNC_PONID_MS_PIT_ODN_CLASS_FIELD_MASK,
    0,
    HSP_RX_GEN_SYNC_PONID_MS_PIT_ODN_CLASS_FIELD_WIDTH,
    HSP_RX_GEN_SYNC_PONID_MS_PIT_ODN_CLASS_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_GEN_SYNC_PONID_MS_PIT_RE
 ******************************************************************************/
const ru_field_rec HSP_RX_GEN_SYNC_PONID_MS_PIT_RE_FIELD =
{
    "PIT_RE",
#if RU_INCLUDE_DESC
    "PIT_RE",
    "PON-ID type - indicates whether the transmit optical level (TOL) field contains the launch power of the OLT or of a reach extender",
#endif
    HSP_RX_GEN_SYNC_PONID_MS_PIT_RE_FIELD_MASK,
    0,
    HSP_RX_GEN_SYNC_PONID_MS_PIT_RE_FIELD_WIDTH,
    HSP_RX_GEN_SYNC_PONID_MS_PIT_RE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_GEN_SYNC_PONID_MS_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_GEN_SYNC_PONID_MS_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_GEN_SYNC_PONID_MS_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_GEN_SYNC_PONID_MS_RESERVED0_FIELD_WIDTH,
    HSP_RX_GEN_SYNC_PONID_MS_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_GEN_SYNC_PONID_LS_TOL
 ******************************************************************************/
const ru_field_rec HSP_RX_GEN_SYNC_PONID_LS_TOL_FIELD =
{
    "TOL",
#if RU_INCLUDE_DESC
    "TOL",
    "Transmit optical level",
#endif
    HSP_RX_GEN_SYNC_PONID_LS_TOL_FIELD_MASK,
    0,
    HSP_RX_GEN_SYNC_PONID_LS_TOL_FIELD_WIDTH,
    HSP_RX_GEN_SYNC_PONID_LS_TOL_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_GEN_SYNC_PONID_LS_DWLCH_ID
 ******************************************************************************/
const ru_field_rec HSP_RX_GEN_SYNC_PONID_LS_DWLCH_ID_FIELD =
{
    "DWLCH_ID",
#if RU_INCLUDE_DESC
    "DWLCH_ID",
    "Downstream wavelength channel ID",
#endif
    HSP_RX_GEN_SYNC_PONID_LS_DWLCH_ID_FIELD_MASK,
    0,
    HSP_RX_GEN_SYNC_PONID_LS_DWLCH_ID_FIELD_WIDTH,
    HSP_RX_GEN_SYNC_PONID_LS_DWLCH_ID_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_GEN_SYNC_PONID_LS_ADMIN_LABEL_LSB
 ******************************************************************************/
const ru_field_rec HSP_RX_GEN_SYNC_PONID_LS_ADMIN_LABEL_LSB_FIELD =
{
    "ADMIN_LABEL_LSB",
#if RU_INCLUDE_DESC
    "ADMIN_LABEL_LSB",
    "Administrative label - least significant bits",
#endif
    HSP_RX_GEN_SYNC_PONID_LS_ADMIN_LABEL_LSB_FIELD_MASK,
    0,
    HSP_RX_GEN_SYNC_PONID_LS_ADMIN_LABEL_LSB_FIELD_WIDTH,
    HSP_RX_GEN_SYNC_PONID_LS_ADMIN_LABEL_LSB_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_GEN_SYNC_SFC_MS_VALUE
 ******************************************************************************/
const ru_field_rec HSP_RX_GEN_SYNC_SFC_MS_VALUE_FIELD =
{
    "MS_VALUE",
#if RU_INCLUDE_DESC
    "MS_Value",
    "The most significant half of the superframe counter",
#endif
    HSP_RX_GEN_SYNC_SFC_MS_VALUE_FIELD_MASK,
    0,
    HSP_RX_GEN_SYNC_SFC_MS_VALUE_FIELD_WIDTH,
    HSP_RX_GEN_SYNC_SFC_MS_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_GEN_SYNC_SFC_VALID
 ******************************************************************************/
const ru_field_rec HSP_RX_GEN_SYNC_SFC_VALID_FIELD =
{
    "VALID",
#if RU_INCLUDE_DESC
    "Valid",
    "Reports whether the last received frame had a correct or wrong PSync and SFC values.",
#endif
    HSP_RX_GEN_SYNC_SFC_VALID_FIELD_MASK,
    0,
    HSP_RX_GEN_SYNC_SFC_VALID_FIELD_WIDTH,
    HSP_RX_GEN_SYNC_SFC_VALID_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_GEN_SYNC_SFC_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_GEN_SYNC_SFC_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_GEN_SYNC_SFC_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_GEN_SYNC_SFC_RESERVED0_FIELD_WIDTH,
    HSP_RX_GEN_SYNC_SFC_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_GEN_SYNC_SFC_LS_VALUE
 ******************************************************************************/
const ru_field_rec HSP_RX_GEN_SYNC_SFC_LS_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "Value",
    "The least significant half of the superframe counter",
#endif
    HSP_RX_GEN_SYNC_SFC_LS_VALUE_FIELD_MASK,
    0,
    HSP_RX_GEN_SYNC_SFC_LS_VALUE_FIELD_WIDTH,
    HSP_RX_GEN_SYNC_SFC_LS_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_GEN_SYNC_SFC_IND_MS_VALUE
 ******************************************************************************/
const ru_field_rec HSP_RX_GEN_SYNC_SFC_IND_MS_VALUE_FIELD =
{
    "MS_VALUE",
#if RU_INCLUDE_DESC
    "MS_Value",
    "The most significant half of the superframe counter",
#endif
    HSP_RX_GEN_SYNC_SFC_IND_MS_VALUE_FIELD_MASK,
    0,
    HSP_RX_GEN_SYNC_SFC_IND_MS_VALUE_FIELD_WIDTH,
    HSP_RX_GEN_SYNC_SFC_IND_MS_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_GEN_SYNC_SFC_IND_ENABLE
 ******************************************************************************/
const ru_field_rec HSP_RX_GEN_SYNC_SFC_IND_ENABLE_FIELD =
{
    "ENABLE",
#if RU_INCLUDE_DESC
    "Enable",
    "Enable SFC indication processing."
    ""
    "Changing the set SFC is allowed only when this bit is disabled.",
#endif
    HSP_RX_GEN_SYNC_SFC_IND_ENABLE_FIELD_MASK,
    0,
    HSP_RX_GEN_SYNC_SFC_IND_ENABLE_FIELD_WIDTH,
    HSP_RX_GEN_SYNC_SFC_IND_ENABLE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_GEN_SYNC_SFC_IND_HOLDOVER
 ******************************************************************************/
const ru_field_rec HSP_RX_GEN_SYNC_SFC_IND_HOLDOVER_FIELD =
{
    "HOLDOVER",
#if RU_INCLUDE_DESC
    "Holdover",
    "Enable holdover mode",
#endif
    HSP_RX_GEN_SYNC_SFC_IND_HOLDOVER_FIELD_MASK,
    0,
    HSP_RX_GEN_SYNC_SFC_IND_HOLDOVER_FIELD_WIDTH,
    HSP_RX_GEN_SYNC_SFC_IND_HOLDOVER_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_GEN_SYNC_SFC_IND_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_GEN_SYNC_SFC_IND_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_GEN_SYNC_SFC_IND_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_GEN_SYNC_SFC_IND_RESERVED0_FIELD_WIDTH,
    HSP_RX_GEN_SYNC_SFC_IND_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_GEN_SYNC_SFC_IND_LS_VALUE
 ******************************************************************************/
const ru_field_rec HSP_RX_GEN_SYNC_SFC_IND_LS_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "Value",
    "The least significant half of the superframe counter",
#endif
    HSP_RX_GEN_SYNC_SFC_IND_LS_VALUE_FIELD_MASK,
    0,
    HSP_RX_GEN_SYNC_SFC_IND_LS_VALUE_FIELD_WIDTH,
    HSP_RX_GEN_SYNC_SFC_IND_LS_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_GEN_XGEM_DATA_LEN_VALUE
 ******************************************************************************/
const ru_field_rec HSP_RX_GEN_XGEM_DATA_LEN_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "Value",
    "XGEM data len",
#endif
    HSP_RX_GEN_XGEM_DATA_LEN_VALUE_FIELD_MASK,
    0,
    HSP_RX_GEN_XGEM_DATA_LEN_VALUE_FIELD_WIDTH,
    HSP_RX_GEN_XGEM_DATA_LEN_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_GEN_XGEM_DATA_LEN_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_GEN_XGEM_DATA_LEN_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_GEN_XGEM_DATA_LEN_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_GEN_XGEM_DATA_LEN_RESERVED0_FIELD_WIDTH,
    HSP_RX_GEN_XGEM_DATA_LEN_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_GEN_FEC_LDPC_CW_VALUE
 ******************************************************************************/
const ru_field_rec HSP_RX_GEN_FEC_LDPC_CW_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "ldpc_num_cw_per_frame",
    "Holds the num of LDPC CWs per frame:"
    "1) 50G HSP (Default) Mode:"
    "Frame_len=0x2F760=194400 Words"
    "fec_ldpc_num_cws_per_frame=(4X194400)/(17280/8)=360 CWs/frame"
    ""
    "2) MSA 25G Mode:"
    "Frame_len=0x17BB0=97200 Words"
    "fec_ldpc_num_cws_per_frame= [(4X97200-24-712)/2144+1]=182 CWs/Frame",
#endif
    HSP_RX_GEN_FEC_LDPC_CW_VALUE_FIELD_MASK,
    0,
    HSP_RX_GEN_FEC_LDPC_CW_VALUE_FIELD_WIDTH,
    HSP_RX_GEN_FEC_LDPC_CW_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_GEN_FEC_LDPC_CW_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_GEN_FEC_LDPC_CW_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_GEN_FEC_LDPC_CW_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_GEN_FEC_LDPC_CW_RESERVED0_FIELD_WIDTH,
    HSP_RX_GEN_FEC_LDPC_CW_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_GEN_VERSION_LLD_MINOR
 ******************************************************************************/
const ru_field_rec HSP_RX_GEN_VERSION_LLD_MINOR_FIELD =
{
    "LLD_MINOR",
#if RU_INCLUDE_DESC
    "LLD_MINOR",
    "LLD minor version",
#endif
    HSP_RX_GEN_VERSION_LLD_MINOR_FIELD_MASK,
    0,
    HSP_RX_GEN_VERSION_LLD_MINOR_FIELD_WIDTH,
    HSP_RX_GEN_VERSION_LLD_MINOR_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_GEN_VERSION_LLD_MAJOR
 ******************************************************************************/
const ru_field_rec HSP_RX_GEN_VERSION_LLD_MAJOR_FIELD =
{
    "LLD_MAJOR",
#if RU_INCLUDE_DESC
    "LLD_MAJOR",
    "LLD major version",
#endif
    HSP_RX_GEN_VERSION_LLD_MAJOR_FIELD_MASK,
    0,
    HSP_RX_GEN_VERSION_LLD_MAJOR_FIELD_WIDTH,
    HSP_RX_GEN_VERSION_LLD_MAJOR_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_GEN_VERSION_DATE
 ******************************************************************************/
const ru_field_rec HSP_RX_GEN_VERSION_DATE_FIELD =
{
    "DATE",
#if RU_INCLUDE_DESC
    "DATE",
    "Release date DDMMYY (BCD)",
#endif
    HSP_RX_GEN_VERSION_DATE_FIELD_MASK,
    0,
    HSP_RX_GEN_VERSION_DATE_FIELD_WIDTH,
    HSP_RX_GEN_VERSION_DATE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

#endif /* RU_INCLUDE_FIELD_DB */

/******************************************************************************
 * Register: HSP_RX_GEN_RCVRSTAT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_GEN_RCVRSTAT_FIELDS[] =
{
    &HSP_RX_GEN_RCVRSTAT_FRAME_SYNC_STATE_FIELD,
    &HSP_RX_GEN_RCVRSTAT_XGEM_SYNC_STATE_FIELD,
    &HSP_RX_GEN_RCVRSTAT_PONID_CONSIST_STATE_FIELD,
    &HSP_RX_GEN_RCVRSTAT_FWI_STATE_FIELD,
    &HSP_RX_GEN_RCVRSTAT_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_GEN_RCVRSTAT_REG = 
{
    "RCVRSTAT",
#if RU_INCLUDE_DESC
    "RECEIVER_STATUS Register",
    "This register shows the status of different receiver sub-units",
#endif
    HSP_RX_GEN_RCVRSTAT_REG_OFFSET,
    0,
    0,
    204,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    5,
    HSP_RX_GEN_RCVRSTAT_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_GEN_RCVRCFG
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_GEN_RCVRCFG_FIELDS[] =
{
    &HSP_RX_GEN_RCVRCFG_RX_ENABLE_FIELD,
    &HSP_RX_GEN_RCVRCFG_DESC_DISABLE_FIELD,
    &HSP_RX_GEN_RCVRCFG_MAC_MODE_FIELD,
    &HSP_RX_GEN_RCVRCFG_LOOPBACK_ENABLE_FIELD,
    &HSP_RX_GEN_RCVRCFG_TMF_ENABLE_FIELD,
    &HSP_RX_GEN_RCVRCFG_RESERVED0_FIELD,
    &HSP_RX_GEN_RCVRCFG_RX_DATA_INVERT_FIELD,
    &HSP_RX_GEN_RCVRCFG_K_8B10B_FIELD,
    &HSP_RX_GEN_RCVRCFG_MAC_MODE_HSP_FIELD,
    &HSP_RX_GEN_RCVRCFG_LDPC_FLEX_FEC_HSP_FIELD,
    &HSP_RX_GEN_RCVRCFG_LDPC_FLEX_FEC_MSA_FIELD,
    &HSP_RX_GEN_RCVRCFG_AES_IFC_LEN_FIELD,
    &HSP_RX_GEN_RCVRCFG_AES_IFC_LEN_SEL_FIELD,
    &HSP_RX_GEN_RCVRCFG_HSPRX_ALLOW_ENHANCEMENTS_FIELD,
    &HSP_RX_GEN_RCVRCFG_HSPRX_DISABLE_NGPON2_FIELD,
    &HSP_RX_GEN_RCVRCFG_RESERVED1_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_GEN_RCVRCFG_REG = 
{
    "RCVRCFG",
#if RU_INCLUDE_DESC
    "RECEIVER_CONFIG Register",
    "This register controls general parameters of the receiver",
#endif
    HSP_RX_GEN_RCVRCFG_REG_OFFSET,
    0,
    0,
    205,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    16,
    HSP_RX_GEN_RCVRCFG_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_GEN_SYNC_CFG
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_GEN_SYNC_CFG_FIELDS[] =
{
    &HSP_RX_GEN_SYNC_CFG_SYNC_LOSS_THR_FIELD,
    &HSP_RX_GEN_SYNC_CFG_SYNC_ACQ_THR_FIELD,
    &HSP_RX_GEN_SYNC_CFG_PONID_ACQ_THR_FIELD,
    &HSP_RX_GEN_SYNC_CFG_RESERVED0_FIELD,
    &HSP_RX_GEN_SYNC_CFG_EXT_SYNC_HOLDOVER_FIELD,
    &HSP_RX_GEN_SYNC_CFG_RESERVED1_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_GEN_SYNC_CFG_REG = 
{
    "SYNC_CFG",
#if RU_INCLUDE_DESC
    "SYNCHRONIZER_CONFIG Register",
    "This register controls parameters of the frame synchronizer",
#endif
    HSP_RX_GEN_SYNC_CFG_REG_OFFSET,
    0,
    0,
    206,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    6,
    HSP_RX_GEN_SYNC_CFG_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_GEN_SYNC_STAT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_GEN_SYNC_STAT_FIELDS[] =
{
    &HSP_RX_GEN_SYNC_STAT_SYNC_CUR_ALIGN_FIELD,
    &HSP_RX_GEN_SYNC_STAT_R1_FIELD,
    &HSP_RX_GEN_SYNC_STAT_SYNC_MATCH_CTR_FIELD,
    &HSP_RX_GEN_SYNC_STAT_SYNC_MISMATCH_CTR_FIELD,
    &HSP_RX_GEN_SYNC_STAT_R2_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_GEN_SYNC_STAT_REG = 
{
    "SYNC_STAT",
#if RU_INCLUDE_DESC
    "SYNCHRONIZER_STATUS Register",
    "This register shows the status of the frame synchronizer",
#endif
    HSP_RX_GEN_SYNC_STAT_REG_OFFSET,
    0,
    0,
    207,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    5,
    HSP_RX_GEN_SYNC_STAT_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_GEN_SYNC_PSYNC_VALUE_MS
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_GEN_SYNC_PSYNC_VALUE_MS_FIELDS[] =
{
    &HSP_RX_GEN_SYNC_PSYNC_VALUE_MS_VALUE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_GEN_SYNC_PSYNC_VALUE_MS_REG = 
{
    "SYNC_PSYNC_VALUE_MS",
#if RU_INCLUDE_DESC
    "PSYNC_VALUE_MS Register",
    "Sets the most significant half of the expected PSync word. This value should be changed only when the receiver is disabled.",
#endif
    HSP_RX_GEN_SYNC_PSYNC_VALUE_MS_REG_OFFSET,
    0,
    0,
    208,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_RX_GEN_SYNC_PSYNC_VALUE_MS_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_GEN_SYNC_PSYNC_VALUE_LS
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_GEN_SYNC_PSYNC_VALUE_LS_FIELDS[] =
{
    &HSP_RX_GEN_SYNC_PSYNC_VALUE_LS_VALUE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_GEN_SYNC_PSYNC_VALUE_LS_REG = 
{
    "SYNC_PSYNC_VALUE_LS",
#if RU_INCLUDE_DESC
    "PSYNC_VALUE_LS Register",
    "Sets the least significant half of the expected PSync word",
#endif
    HSP_RX_GEN_SYNC_PSYNC_VALUE_LS_REG_OFFSET,
    0,
    0,
    209,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_RX_GEN_SYNC_PSYNC_VALUE_LS_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_GEN_SYNC_FRAME_LENGTH
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_GEN_SYNC_FRAME_LENGTH_FIELDS[] =
{
    &HSP_RX_GEN_SYNC_FRAME_LENGTH_VALUE_FIELD,
    &HSP_RX_GEN_SYNC_FRAME_LENGTH_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_GEN_SYNC_FRAME_LENGTH_REG = 
{
    "SYNC_FRAME_LENGTH",
#if RU_INCLUDE_DESC
    "FRAME_LENGTH Register",
    "Sets the frame length (in Words)."
    "This value should be changed only when the receiver is disabled. Changing RCVRCFG.MAC_MODE modifies this register.",
#endif
    HSP_RX_GEN_SYNC_FRAME_LENGTH_REG_OFFSET,
    0,
    0,
    210,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    HSP_RX_GEN_SYNC_FRAME_LENGTH_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_GEN_RANDOM_SEED
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_GEN_RANDOM_SEED_FIELDS[] =
{
    &HSP_RX_GEN_RANDOM_SEED_RANDOM_SEED_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_GEN_RANDOM_SEED_REG = 
{
    "RANDOM_SEED",
#if RU_INCLUDE_DESC
    "RANDOM_SEED Register",
    "This register contains a random 32 bit number which changes constantly",
#endif
    HSP_RX_GEN_RANDOM_SEED_REG_OFFSET,
    0,
    0,
    211,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_RX_GEN_RANDOM_SEED_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_GEN_SYNC_PONID_MS
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_GEN_SYNC_PONID_MS_FIELDS[] =
{
    &HSP_RX_GEN_SYNC_PONID_MS_ADMIN_LABEL_MSB_FIELD,
    &HSP_RX_GEN_SYNC_PONID_MS_PIT_LINK_TYPE_FIELD,
    &HSP_RX_GEN_SYNC_PONID_MS_PIT_P_BIT_FIELD,
    &HSP_RX_GEN_SYNC_PONID_MS_PIT_DS_FEC_FIELD,
    &HSP_RX_GEN_SYNC_PONID_MS_PIT_ODN_CLASS_FIELD,
    &HSP_RX_GEN_SYNC_PONID_MS_PIT_RE_FIELD,
    &HSP_RX_GEN_SYNC_PONID_MS_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_GEN_SYNC_PONID_MS_REG = 
{
    "SYNC_PONID_MS",
#if RU_INCLUDE_DESC
    "PONID_MS Register",
    "Shows the most significant half of the OC field (operational control). Reading this register latches the whole OC field (operational control).",
#endif
    HSP_RX_GEN_SYNC_PONID_MS_REG_OFFSET,
    0,
    0,
    212,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    7,
    HSP_RX_GEN_SYNC_PONID_MS_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_GEN_SYNC_PONID_LS
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_GEN_SYNC_PONID_LS_FIELDS[] =
{
    &HSP_RX_GEN_SYNC_PONID_LS_TOL_FIELD,
    &HSP_RX_GEN_SYNC_PONID_LS_DWLCH_ID_FIELD,
    &HSP_RX_GEN_SYNC_PONID_LS_ADMIN_LABEL_LSB_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_GEN_SYNC_PONID_LS_REG = 
{
    "SYNC_PONID_LS",
#if RU_INCLUDE_DESC
    "PONID_LS Register",
    "Shows the least significant half of the PON-ID (operational control). Value is latched when MS part is read.",
#endif
    HSP_RX_GEN_SYNC_PONID_LS_REG_OFFSET,
    0,
    0,
    213,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    HSP_RX_GEN_SYNC_PONID_LS_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_GEN_SYNC_SFC
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_GEN_SYNC_SFC_FIELDS[] =
{
    &HSP_RX_GEN_SYNC_SFC_MS_VALUE_FIELD,
    &HSP_RX_GEN_SYNC_SFC_VALID_FIELD,
    &HSP_RX_GEN_SYNC_SFC_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_GEN_SYNC_SFC_REG = 
{
    "SYNC_SFC",
#if RU_INCLUDE_DESC
    "SFC Register",
    "Shows the most significant half of the superframe counter and valid information. Reading this register latches the whole SFC value.",
#endif
    HSP_RX_GEN_SYNC_SFC_REG_OFFSET,
    0,
    0,
    214,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    HSP_RX_GEN_SYNC_SFC_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_GEN_SYNC_SFC_LS
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_GEN_SYNC_SFC_LS_FIELDS[] =
{
    &HSP_RX_GEN_SYNC_SFC_LS_VALUE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_GEN_SYNC_SFC_LS_REG = 
{
    "SYNC_SFC_LS",
#if RU_INCLUDE_DESC
    "SFC_LS Register",
    "Shows the least significant half of the superframe counter. Value is latched when MS part is read.",
#endif
    HSP_RX_GEN_SYNC_SFC_LS_REG_OFFSET,
    0,
    0,
    215,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_RX_GEN_SYNC_SFC_LS_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_GEN_SYNC_SFC_IND
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_GEN_SYNC_SFC_IND_FIELDS[] =
{
    &HSP_RX_GEN_SYNC_SFC_IND_MS_VALUE_FIELD,
    &HSP_RX_GEN_SYNC_SFC_IND_ENABLE_FIELD,
    &HSP_RX_GEN_SYNC_SFC_IND_HOLDOVER_FIELD,
    &HSP_RX_GEN_SYNC_SFC_IND_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_GEN_SYNC_SFC_IND_REG = 
{
    "SYNC_SFC_IND",
#if RU_INCLUDE_DESC
    "SYNC_SFC_IND Register",
    "Sets the most significant half of the required superframe counter for SFC_IND interrupt. When a frame with the set SFC is reached, an interrupt is asserted."
    ""
    "Changing the set SFC is allowed only when the indication mechanism is disabled.",
#endif
    HSP_RX_GEN_SYNC_SFC_IND_REG_OFFSET,
    0,
    0,
    216,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    4,
    HSP_RX_GEN_SYNC_SFC_IND_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_GEN_SYNC_SFC_IND_LS
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_GEN_SYNC_SFC_IND_LS_FIELDS[] =
{
    &HSP_RX_GEN_SYNC_SFC_IND_LS_VALUE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_GEN_SYNC_SFC_IND_LS_REG = 
{
    "SYNC_SFC_IND_LS",
#if RU_INCLUDE_DESC
    "SYNC_SFC_IND_LS Register",
    "Sets the least significant half of the required superframe counter for SFC_IND interrupt. When a frame with the set SFC is reached, an interrupt is asserted."
    ""
    "Changing the set SFC is allowed only when the indication mechanism is disabled."
    "",
#endif
    HSP_RX_GEN_SYNC_SFC_IND_LS_REG_OFFSET,
    0,
    0,
    217,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_RX_GEN_SYNC_SFC_IND_LS_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_GEN_XGEM_DATA_LEN
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_GEN_XGEM_DATA_LEN_FIELDS[] =
{
    &HSP_RX_GEN_XGEM_DATA_LEN_VALUE_FIELD,
    &HSP_RX_GEN_XGEM_DATA_LEN_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_GEN_XGEM_DATA_LEN_REG = 
{
    "XGEM_DATA_LEN",
#if RU_INCLUDE_DESC
    "XGEM_DATA_LEN Register",
    "Holds the XGEM data_len in words (32-bits). this is needed in FEC mode"
    ""
    "0) No FEC: Val=Frame_len-1"
    ""
    "1) 50G HSP (Default) Mode:"
    "Frame_len=0x2F760=194400 Words"
    "fec_parity_per_farame_in_words=(4X194400/(17280/8))*21*4=30240 parity words/frame"
    "Val=Frame_len-30240-1=164159=0x2813F Wor"
    ""
    "2) MSA 25G Mode:"
    "Frame_len=0x17BB0=97200 Words"
    "fec_parity_per_farame_in_words= [(4X97200-24-712)/2144+1]*20*4=14560"
    "Val=Frame_len-14560-1=82639=0x142CF wrds"
    ""
    "3) 10G:"
    "for RS(216, 248) and Frame_len=38880 Words, default val is:"
    "fec_parity_per_farame_in_words=(4*38880-24PSBd)/248*2*4=5016 parity words/frame"
    "Val=Frame_len-5016-1=33863= 0x8447 words"
    "",
#endif
    HSP_RX_GEN_XGEM_DATA_LEN_REG_OFFSET,
    0,
    0,
    218,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    HSP_RX_GEN_XGEM_DATA_LEN_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_GEN_FEC_LDPC_CW
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_GEN_FEC_LDPC_CW_FIELDS[] =
{
    &HSP_RX_GEN_FEC_LDPC_CW_VALUE_FIELD,
    &HSP_RX_GEN_FEC_LDPC_CW_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_GEN_FEC_LDPC_CW_REG = 
{
    "FEC_LDPC_CW",
#if RU_INCLUDE_DESC
    "FEC_LDPC_CW Register",
    "FEC LDPC CWs"
    "",
#endif
    HSP_RX_GEN_FEC_LDPC_CW_REG_OFFSET,
    0,
    0,
    219,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    HSP_RX_GEN_FEC_LDPC_CW_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_GEN_VERSION
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_GEN_VERSION_FIELDS[] =
{
    &HSP_RX_GEN_VERSION_LLD_MINOR_FIELD,
    &HSP_RX_GEN_VERSION_LLD_MAJOR_FIELD,
    &HSP_RX_GEN_VERSION_DATE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_GEN_VERSION_REG = 
{
    "VERSION",
#if RU_INCLUDE_DESC
    "VESRION Register",
    "Version of module",
#endif
    HSP_RX_GEN_VERSION_REG_OFFSET,
    0,
    0,
    220,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    HSP_RX_GEN_VERSION_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Block: HSP_RX_GEN
 ******************************************************************************/
static const ru_reg_rec *HSP_RX_GEN_REGS[] =
{
    &HSP_RX_GEN_RCVRSTAT_REG,
    &HSP_RX_GEN_RCVRCFG_REG,
    &HSP_RX_GEN_SYNC_CFG_REG,
    &HSP_RX_GEN_SYNC_STAT_REG,
    &HSP_RX_GEN_SYNC_PSYNC_VALUE_MS_REG,
    &HSP_RX_GEN_SYNC_PSYNC_VALUE_LS_REG,
    &HSP_RX_GEN_SYNC_FRAME_LENGTH_REG,
    &HSP_RX_GEN_RANDOM_SEED_REG,
    &HSP_RX_GEN_SYNC_PONID_MS_REG,
    &HSP_RX_GEN_SYNC_PONID_LS_REG,
    &HSP_RX_GEN_SYNC_SFC_REG,
    &HSP_RX_GEN_SYNC_SFC_LS_REG,
    &HSP_RX_GEN_SYNC_SFC_IND_REG,
    &HSP_RX_GEN_SYNC_SFC_IND_LS_REG,
    &HSP_RX_GEN_XGEM_DATA_LEN_REG,
    &HSP_RX_GEN_FEC_LDPC_CW_REG,
    &HSP_RX_GEN_VERSION_REG,
};

unsigned long HSP_RX_GEN_ADDRS[] =
{
    0x802c0000,
};

const ru_block_rec HSP_RX_GEN_BLOCK = 
{
    "HSP_RX_GEN",
    HSP_RX_GEN_ADDRS,
    1,
    17,
    HSP_RX_GEN_REGS
};

/* End of file HSP_RX_GEN.c */
