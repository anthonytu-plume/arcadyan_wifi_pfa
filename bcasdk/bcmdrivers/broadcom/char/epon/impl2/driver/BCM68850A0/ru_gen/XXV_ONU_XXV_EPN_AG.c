/*
   Copyright (c) 2026 Broadcom Corporation
   All Rights Reserved

    <:label-BRCM:2026:DUAL/GPL:standard

    Unless you and Broadcom execute a separate written software license
    agreement governing use of this software, this software is licensed
    to you under the terms of the GNU General Public License version 2
    (the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
    with the following added to such license:

       As a special exception, the copyright holders of this software give
       you permission to link this software with independent modules, and
       to copy and distribute the resulting executable under terms of your
       choice, provided that you also meet, for each linked independent
       module, the terms and conditions of the license of that module.
       An independent module is a module which is not derived from this
       software.  The special exception does not apply to any modifications
       of the software.

    Not withstanding the above, under no circumstances may you combine
    this software in any way with any other Broadcom software provided
    under a license other than the GPL, without Broadcom's express prior
    written consent.

:>
*/

#include "ru.h"

#if RU_INCLUDE_FIELD_DB
/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_SPARE_CFG_XXV_EPN_SPARE_REGS
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_SPARE_CFG_XXV_EPN_SPARE_REGS_FIELD =
{
    "CFG_XXV_EPN_SPARE_REGS",
#if RU_INCLUDE_DESC
    "",
    "XXV Epn spare read write register.",
#endif
    XXV_EPN_XXV_EPN_SPARE_CFG_XXV_EPN_SPARE_REGS_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_SPARE_CFG_XXV_EPN_SPARE_REGS_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_SPARE_CFG_XXV_EPN_SPARE_REGS_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_BLOCK_INT_RESERVED0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_BLOCK_INT_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XXV_EPN_XXV_EPN_BLOCK_INT_RESERVED0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_BLOCK_INT_RESERVED0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_BLOCK_INT_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_BLOCK_INT_INT_BBH_REQ_READY_ERR
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_BLOCK_INT_INT_BBH_REQ_READY_ERR_FIELD =
{
    "INT_BBH_REQ_READY_ERR",
#if RU_INCLUDE_DESC
    "",
    "BBH TX request ready error. Request is discarded, resulting in"
    "packet not being fetched."
    "W1TC register: Writing 1 will clear the register",
#endif
    XXV_EPN_XXV_EPN_BLOCK_INT_INT_BBH_REQ_READY_ERR_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_BLOCK_INT_INT_BBH_REQ_READY_ERR_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_BLOCK_INT_INT_BBH_REQ_READY_ERR_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_BLOCK_INT_INT_BAD_BBH_TX_LLID
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_BLOCK_INT_INT_BAD_BBH_TX_LLID_FIELD =
{
    "INT_BAD_BBH_TX_LLID",
#if RU_INCLUDE_DESC
    "",
    "Bad BBH TX LLID detected, which will result in packet being dropped."
    "W1TC register: Writing 1 will clear the register",
#endif
    XXV_EPN_XXV_EPN_BLOCK_INT_INT_BAD_BBH_TX_LLID_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_BLOCK_INT_INT_BAD_BBH_TX_LLID_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_BLOCK_INT_INT_BAD_BBH_TX_LLID_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_BLOCK_INT_INT_BBH_TX_RAM_FULL
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_BLOCK_INT_INT_BBH_TX_RAM_FULL_FIELD =
{
    "INT_BBH_TX_RAM_FULL",
#if RU_INCLUDE_DESC
    "",
    "BBH TX data RAM full."
    "W1TC register: Writing 1 will clear the register",
#endif
    XXV_EPN_XXV_EPN_BLOCK_INT_INT_BBH_TX_RAM_FULL_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_BLOCK_INT_INT_BBH_TX_RAM_FULL_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_BLOCK_INT_INT_BBH_TX_RAM_FULL_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_BLOCK_INT_INT_BAD_BBH_TX_DATA_SEQ
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_BLOCK_INT_INT_BAD_BBH_TX_DATA_SEQ_FIELD =
{
    "INT_BAD_BBH_TX_DATA_SEQ",
#if RU_INCLUDE_DESC
    "",
    "Bad BBH TX data transfer sequence detected, which will result in"
    "packet being dropped."
    "W1TC register: Writing 1 will clear the register",
#endif
    XXV_EPN_XXV_EPN_BLOCK_INT_INT_BAD_BBH_TX_DATA_SEQ_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_BLOCK_INT_INT_BAD_BBH_TX_DATA_SEQ_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_BLOCK_INT_INT_BAD_BBH_TX_DATA_SEQ_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_BLOCK_INT_DNS_IWF_OVER_FLOW
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_BLOCK_INT_DNS_IWF_OVER_FLOW_FIELD =
{
    "DNS_IWF_OVER_FLOW",
#if RU_INCLUDE_DESC
    "",
    "The downstream Epn->PFB->ICF->IWF data path failed to sustain 25Gbps"
    "line rate"
    "and a packet was dropped."
    "0: No downstream packet was dropped."
    "1: Dropped a downstream packet."
    "W1TC register: Writing 1 will clear the register",
#endif
    XXV_EPN_XXV_EPN_BLOCK_INT_DNS_IWF_OVER_FLOW_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_BLOCK_INT_DNS_IWF_OVER_FLOW_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_BLOCK_INT_DNS_IWF_OVER_FLOW_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_BLOCK_INT_INTDPORTRDY
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_BLOCK_INT_INTDPORTRDY_FIELD =
{
    "INTDPORTRDY",
#if RU_INCLUDE_DESC
    "",
    "EPON Data Port is ready"
    "0: Data Port is busy"
    "1: Data Port is ready"
    "W1TC register: Writing 1 will clear the register",
#endif
    XXV_EPN_XXV_EPN_BLOCK_INT_INTDPORTRDY_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_BLOCK_INT_INTDPORTRDY_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_BLOCK_INT_INTDPORTRDY_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_BLOCK_INT_INTL2SFIFOOVERRUN
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_BLOCK_INT_INTL2SFIFOOVERRUN_FIELD =
{
    "INTL2SFIFOOVERRUN",
#if RU_INCLUDE_DESC
    "",
    "The Level 2 structure FIFO has overflowed. A frame length has been"
    "lost.  The Runner/BBH and EPN must be reset to recover from this."
    "W1TC register: Writing 1 will clear the register",
#endif
    XXV_EPN_XXV_EPN_BLOCK_INT_INTL2SFIFOOVERRUN_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_BLOCK_INT_INTL2SFIFOOVERRUN_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_BLOCK_INT_INTL2SFIFOOVERRUN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_BLOCK_INT_INT_NEW_SYNC_PATTERN_HASH
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_BLOCK_INT_INT_NEW_SYNC_PATTERN_HASH_FIELD =
{
    "INT_NEW_SYNC_PATTERN_HASH",
#if RU_INCLUDE_DESC
    "",
    "Indicates a new SYNC_PATTERN packet sequence hash was captured."
    "This bit must be cleared to allow the HW to capture a new pattern"
    "hash value."
    "0: The ONU is receiving the same old sync pattern hash."
    "1: The ONU calculated a new sync pattern hash value."
    "W1TC register: Writing 1 will clear the register",
#endif
    XXV_EPN_XXV_EPN_BLOCK_INT_INT_NEW_SYNC_PATTERN_HASH_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_BLOCK_INT_INT_NEW_SYNC_PATTERN_HASH_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_BLOCK_INT_INT_NEW_SYNC_PATTERN_HASH_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_BLOCK_INT_INT_UPSTREAM_PAUSED
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_BLOCK_INT_INT_UPSTREAM_PAUSED_FIELD =
{
    "INT_UPSTREAM_PAUSED",
#if RU_INCLUDE_DESC
    "",
    "Indicates when the ONU upstream user data has been paused by a pause"
    "frame."
    "0: The ONU upstream user data is not paused."
    "1: The ONU upstream upser data is paused."
    "W1TC register: Writing 1 will clear the register",
#endif
    XXV_EPN_XXV_EPN_BLOCK_INT_INT_UPSTREAM_PAUSED_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_BLOCK_INT_INT_UPSTREAM_PAUSED_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_BLOCK_INT_INT_UPSTREAM_PAUSED_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_BLOCK_INT_INT_PLID_GATE_PROCESSED
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_BLOCK_INT_INT_PLID_GATE_PROCESSED_FIELD =
{
    "INT_PLID_GATE_PROCESSED",
#if RU_INCLUDE_DESC
    "",
    "Indicates when the ONU processed a PLID gate and if the"
    "XXV_EPN_PLID_GATE capture registers are valid."
    "0: The Epn has not received a PLID gate message."
    "1: The Epn received a PLID gate message.  The XXV_EPN_PLID_GATE"
    "capture registers are valid."
    "W1TC register: Writing 1 will clear the register",
#endif
    XXV_EPN_XXV_EPN_BLOCK_INT_INT_PLID_GATE_PROCESSED_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_BLOCK_INT_INT_PLID_GATE_PROCESSED_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_BLOCK_INT_INT_PLID_GATE_PROCESSED_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_BLOCK_INT_INT_MPCP_TIME_OFFSET_ALARM
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_BLOCK_INT_INT_MPCP_TIME_OFFSET_ALARM_FIELD =
{
    "INT_MPCP_TIME_OFFSET_ALARM",
#if RU_INCLUDE_DESC
    "",
    "Indicates the ONU's local MPCP time is offset from the OLT's"
    "indicated MPCP time"
    "by more than the value provisioned in"
    "cfg_time_stamp_offset_alarm_threshold.."
    "0: The local MPCP time offset error is within the provisioned"
    "threshold."
    "1: The local MPCP time offset error exceded the provisioned"
    "threshold."
    "W1TC register: Writing 1 will clear the register",
#endif
    XXV_EPN_XXV_EPN_BLOCK_INT_INT_MPCP_TIME_OFFSET_ALARM_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_BLOCK_INT_INT_MPCP_TIME_OFFSET_ALARM_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_BLOCK_INT_INT_MPCP_TIME_OFFSET_ALARM_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_BLOCK_INT_INT_XIF_DNS_UNDEFINED_TRANSFER
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_BLOCK_INT_INT_XIF_DNS_UNDEFINED_TRANSFER_FIELD =
{
    "INT_XIF_DNS_UNDEFINED_TRANSFER",
#if RU_INCLUDE_DESC
    "",
    "Indicates XIF performed a downstream trasfer with an undefined"
    "transfer type."
    "0: No XIF downstream undefined transfer occured."
    "1: A XIF downstream undefined transfer occured."
    "W1TC register: Writing 1 will clear the register",
#endif
    XXV_EPN_XXV_EPN_BLOCK_INT_INT_XIF_DNS_UNDEFINED_TRANSFER_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_BLOCK_INT_INT_XIF_DNS_UNDEFINED_TRANSFER_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_BLOCK_INT_INT_XIF_DNS_UNDEFINED_TRANSFER_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_BLOCK_INT_INT_XIF_DNS_ABORT_TRANSFER
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_BLOCK_INT_INT_XIF_DNS_ABORT_TRANSFER_FIELD =
{
    "INT_XIF_DNS_ABORT_TRANSFER",
#if RU_INCLUDE_DESC
    "",
    "Indicates XIF aborted a downstream packet."
    "0: No XIF downstream packet abort occured."
    "1: A XIF downstream packet abort occured."
    "W1TC register: Writing 1 will clear the register",
#endif
    XXV_EPN_XXV_EPN_BLOCK_INT_INT_XIF_DNS_ABORT_TRANSFER_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_BLOCK_INT_INT_XIF_DNS_ABORT_TRANSFER_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_BLOCK_INT_INT_XIF_DNS_ABORT_TRANSFER_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_BLOCK_INT_INT_CGF_RAM_SEC_FLAG
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_BLOCK_INT_INT_CGF_RAM_SEC_FLAG_FIELD =
{
    "INT_CGF_RAM_SEC_FLAG",
#if RU_INCLUDE_DESC
    "",
    "ONU's Chronological Grant FIFO RAM ECC interrupt"
    "0: No ECC error."
    "1: ECC error occured."
    "W1TC register: Writing 1 will clear the register",
#endif
    XXV_EPN_XXV_EPN_BLOCK_INT_INT_CGF_RAM_SEC_FLAG_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_BLOCK_INT_INT_CGF_RAM_SEC_FLAG_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_BLOCK_INT_INT_CGF_RAM_SEC_FLAG_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_BLOCK_INT_RESERVED1
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_BLOCK_INT_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XXV_EPN_XXV_EPN_BLOCK_INT_RESERVED1_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_BLOCK_INT_RESERVED1_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_BLOCK_INT_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_BLOCK_INT_DRX_TIME_STAMP_IN_SYNC
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_BLOCK_INT_DRX_TIME_STAMP_IN_SYNC_FIELD =
{
    "DRX_TIME_STAMP_IN_SYNC",
#if RU_INCLUDE_DESC
    "",
    "ONU's local MPCP time in synchronization status"
    "0: Local MPCP time offset error correction was not sent to XXVIF."
    "1: Local MPCP time offset error correction was sent to XXVIF."
    "W1TC register: Writing 1 will clear the register",
#endif
    XXV_EPN_XXV_EPN_BLOCK_INT_DRX_TIME_STAMP_IN_SYNC_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_BLOCK_INT_DRX_TIME_STAMP_IN_SYNC_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_BLOCK_INT_DRX_TIME_STAMP_IN_SYNC_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_BLOCK_INT_DRX_TIME_STAMP_OUT_OF_SYNC
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_BLOCK_INT_DRX_TIME_STAMP_OUT_OF_SYNC_FIELD =
{
    "DRX_TIME_STAMP_OUT_OF_SYNC",
#if RU_INCLUDE_DESC
    "",
    "ONU's local MPCP time out of synchronization status"
    "0: Local MPCP time offset error is less than provisioned OLT->ONT"
    "time stamp divergence."
    "1: ONU's local MPCP time is out of sync with OLT's MPCP time."
    "W1TC register: Writing 1 will clear the register",
#endif
    XXV_EPN_XXV_EPN_BLOCK_INT_DRX_TIME_STAMP_OUT_OF_SYNC_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_BLOCK_INT_DRX_TIME_STAMP_OUT_OF_SYNC_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_BLOCK_INT_DRX_TIME_STAMP_OUT_OF_SYNC_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_BLOCK_INT_MASK_RESERVED0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_BLOCK_INT_MASK_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XXV_EPN_XXV_EPN_BLOCK_INT_MASK_RESERVED0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_BLOCK_INT_MASK_RESERVED0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_BLOCK_INT_MASK_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INT_BBH_REQ_READY_ERR_MASK
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INT_BBH_REQ_READY_ERR_MASK_FIELD =
{
    "INT_BBH_REQ_READY_ERR_MASK",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INT_BBH_REQ_READY_ERR_MASK_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INT_BBH_REQ_READY_ERR_MASK_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INT_BBH_REQ_READY_ERR_MASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INT_BAD_BBH_TX_LLID_MASK
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INT_BAD_BBH_TX_LLID_MASK_FIELD =
{
    "INT_BAD_BBH_TX_LLID_MASK",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INT_BAD_BBH_TX_LLID_MASK_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INT_BAD_BBH_TX_LLID_MASK_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INT_BAD_BBH_TX_LLID_MASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INT_BBH_TX_RAM_FULL_MASK
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INT_BBH_TX_RAM_FULL_MASK_FIELD =
{
    "INT_BBH_TX_RAM_FULL_MASK",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INT_BBH_TX_RAM_FULL_MASK_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INT_BBH_TX_RAM_FULL_MASK_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INT_BBH_TX_RAM_FULL_MASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INT_BAD_BBH_TX_DATA_SEQ_MASK
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INT_BAD_BBH_TX_DATA_SEQ_MASK_FIELD =
{
    "INT_BAD_BBH_TX_DATA_SEQ_MASK",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INT_BAD_BBH_TX_DATA_SEQ_MASK_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INT_BAD_BBH_TX_DATA_SEQ_MASK_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INT_BAD_BBH_TX_DATA_SEQ_MASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_BLOCK_INT_MASK_DNS_IWF_OVER_FLOW_MASK
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_BLOCK_INT_MASK_DNS_IWF_OVER_FLOW_MASK_FIELD =
{
    "DNS_IWF_OVER_FLOW_MASK",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XXV_EPN_XXV_EPN_BLOCK_INT_MASK_DNS_IWF_OVER_FLOW_MASK_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_BLOCK_INT_MASK_DNS_IWF_OVER_FLOW_MASK_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_BLOCK_INT_MASK_DNS_IWF_OVER_FLOW_MASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INTDPORTRDYMASK
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INTDPORTRDYMASK_FIELD =
{
    "INTDPORTRDYMASK",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INTDPORTRDYMASK_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INTDPORTRDYMASK_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INTDPORTRDYMASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INTL2SFIFOOVERRUNMASK
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INTL2SFIFOOVERRUNMASK_FIELD =
{
    "INTL2SFIFOOVERRUNMASK",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INTL2SFIFOOVERRUNMASK_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INTL2SFIFOOVERRUNMASK_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INTL2SFIFOOVERRUNMASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INT_NEW_SYNC_PATTERN_HASH_INT_MASK
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INT_NEW_SYNC_PATTERN_HASH_INT_MASK_FIELD =
{
    "INT_NEW_SYNC_PATTERN_HASH_INT_MASK",
#if RU_INCLUDE_DESC
    "",
    "0: The block interrupt state is not affected by the associated"
    "interrupt bit."
    "1: The block interrupt will be asserted when associated interrupt"
    "bit is set.",
#endif
    XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INT_NEW_SYNC_PATTERN_HASH_INT_MASK_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INT_NEW_SYNC_PATTERN_HASH_INT_MASK_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INT_NEW_SYNC_PATTERN_HASH_INT_MASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INT_UPSTREAM_PAUSED_INT_MASK
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INT_UPSTREAM_PAUSED_INT_MASK_FIELD =
{
    "INT_UPSTREAM_PAUSED_INT_MASK",
#if RU_INCLUDE_DESC
    "",
    "0: The block interrupt state is not affected by the associated"
    "interrupt bit."
    "1: The block interrupt will be asserted when associated interrupt"
    "bit is set.",
#endif
    XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INT_UPSTREAM_PAUSED_INT_MASK_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INT_UPSTREAM_PAUSED_INT_MASK_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INT_UPSTREAM_PAUSED_INT_MASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INT_PLID_GATE_PROCESSED_INT_MASK
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INT_PLID_GATE_PROCESSED_INT_MASK_FIELD =
{
    "INT_PLID_GATE_PROCESSED_INT_MASK",
#if RU_INCLUDE_DESC
    "",
    "0: The block interrupt state is not affected by the associated"
    "interrupt bit."
    "1: The block interrupt will be asserted when associated interrupt"
    "bit is set.",
#endif
    XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INT_PLID_GATE_PROCESSED_INT_MASK_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INT_PLID_GATE_PROCESSED_INT_MASK_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INT_PLID_GATE_PROCESSED_INT_MASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INT_MPCP_TIME_OFFSET_ALARM_INT_MASK
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INT_MPCP_TIME_OFFSET_ALARM_INT_MASK_FIELD =
{
    "INT_MPCP_TIME_OFFSET_ALARM_INT_MASK",
#if RU_INCLUDE_DESC
    "",
    "0: The block interrupt state is not affected by the associated"
    "interrupt bit."
    "1: The block interrupt will be asserted when associated interrupt"
    "bit is set.",
#endif
    XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INT_MPCP_TIME_OFFSET_ALARM_INT_MASK_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INT_MPCP_TIME_OFFSET_ALARM_INT_MASK_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INT_MPCP_TIME_OFFSET_ALARM_INT_MASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INT_XIF_DNS_UNDEFINED_TRANSFER_INT_MASK
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INT_XIF_DNS_UNDEFINED_TRANSFER_INT_MASK_FIELD =
{
    "INT_XIF_DNS_UNDEFINED_TRANSFER_INT_MASK",
#if RU_INCLUDE_DESC
    "",
    "0: The block interrupt state is not affected by the associated"
    "interrupt bit."
    "1: The block interrupt will be asserted when associated interrupt"
    "bit is set.",
#endif
    XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INT_XIF_DNS_UNDEFINED_TRANSFER_INT_MASK_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INT_XIF_DNS_UNDEFINED_TRANSFER_INT_MASK_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INT_XIF_DNS_UNDEFINED_TRANSFER_INT_MASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INT_XIF_DNS_ABORT_TRANSFER_INT_MASK
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INT_XIF_DNS_ABORT_TRANSFER_INT_MASK_FIELD =
{
    "INT_XIF_DNS_ABORT_TRANSFER_INT_MASK",
#if RU_INCLUDE_DESC
    "",
    "0: The block interrupt state is not affected by the associated"
    "interrupt bit."
    "1: The block interrupt will be asserted when associated interrupt"
    "bit is set.",
#endif
    XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INT_XIF_DNS_ABORT_TRANSFER_INT_MASK_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INT_XIF_DNS_ABORT_TRANSFER_INT_MASK_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INT_XIF_DNS_ABORT_TRANSFER_INT_MASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INT_CGF_RAM_SEC_FLAG_INT_MASK
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INT_CGF_RAM_SEC_FLAG_INT_MASK_FIELD =
{
    "INT_CGF_RAM_SEC_FLAG_INT_MASK",
#if RU_INCLUDE_DESC
    "",
    "0: The block interrupt state is not affected by the associated"
    "interrupt bit."
    "1: The block interrupt will be asserted when associated interrupt"
    "bit is set.",
#endif
    XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INT_CGF_RAM_SEC_FLAG_INT_MASK_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INT_CGF_RAM_SEC_FLAG_INT_MASK_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INT_CGF_RAM_SEC_FLAG_INT_MASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_BLOCK_INT_MASK_RESERVED1
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_BLOCK_INT_MASK_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XXV_EPN_XXV_EPN_BLOCK_INT_MASK_RESERVED1_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_BLOCK_INT_MASK_RESERVED1_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_BLOCK_INT_MASK_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_BLOCK_INT_MASK_DRX_TIME_STAMP_IN_SYNC_MASK
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_BLOCK_INT_MASK_DRX_TIME_STAMP_IN_SYNC_MASK_FIELD =
{
    "DRX_TIME_STAMP_IN_SYNC_MASK",
#if RU_INCLUDE_DESC
    "",
    "0: The block interrupt state is not affected by the associated"
    "interrupt bit."
    "1: The block interrupt will be asserted when associated interrupt"
    "bit is set.",
#endif
    XXV_EPN_XXV_EPN_BLOCK_INT_MASK_DRX_TIME_STAMP_IN_SYNC_MASK_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_BLOCK_INT_MASK_DRX_TIME_STAMP_IN_SYNC_MASK_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_BLOCK_INT_MASK_DRX_TIME_STAMP_IN_SYNC_MASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_BLOCK_INT_MASK_DRX_TIME_STAMP_OUT_OF_SYNC_MASK
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_BLOCK_INT_MASK_DRX_TIME_STAMP_OUT_OF_SYNC_MASK_FIELD =
{
    "DRX_TIME_STAMP_OUT_OF_SYNC_MASK",
#if RU_INCLUDE_DESC
    "",
    "0: The block interrupt state is not affected by the associated"
    "interrupt bit."
    "1: The block interrupt will be asserted when associated interrupt"
    "bit is set.",
#endif
    XXV_EPN_XXV_EPN_BLOCK_INT_MASK_DRX_TIME_STAMP_OUT_OF_SYNC_MASK_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_BLOCK_INT_MASK_DRX_TIME_STAMP_OUT_OF_SYNC_MASK_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_BLOCK_INT_MASK_DRX_TIME_STAMP_OUT_OF_SYNC_MASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_RAM_ECC_INT_EPN_RAM_ECC_INT
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_RAM_ECC_INT_EPN_RAM_ECC_INT_FIELD =
{
    "EPN_RAM_ECC_INT",
#if RU_INCLUDE_DESC
    "",
    "ONU's upstream store and forward buffer RAM ECC interrupts"
    "0: No ECC error."
    "1: ECC error occured."
    "W1TC register: Writing 1 will clear the register",
#endif
    XXV_EPN_XXV_EPN_RAM_ECC_INT_EPN_RAM_ECC_INT_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_RAM_ECC_INT_EPN_RAM_ECC_INT_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_RAM_ECC_INT_EPN_RAM_ECC_INT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_RAM_ECC_INT_MASK_RESERVED0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_RAM_ECC_INT_MASK_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XXV_EPN_XXV_EPN_RAM_ECC_INT_MASK_RESERVED0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_RAM_ECC_INT_MASK_RESERVED0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_RAM_ECC_INT_MASK_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_RAM_ECC_INT_MASK_EPN_RAM_ECC_INT_MASK
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_RAM_ECC_INT_MASK_EPN_RAM_ECC_INT_MASK_FIELD =
{
    "EPN_RAM_ECC_INT_MASK",
#if RU_INCLUDE_DESC
    "",
    "0: The block interrupt state is not affected by the associated"
    "interrupt bit."
    "1: The block interrupt will be asserted when associated interrupt"
    "bit is set.",
#endif
    XXV_EPN_XXV_EPN_RAM_ECC_INT_MASK_EPN_RAM_ECC_INT_MASK_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_RAM_ECC_INT_MASK_EPN_RAM_ECC_INT_MASK_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_RAM_ECC_INT_MASK_EPN_RAM_ECC_INT_MASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CONFIG_RESERVED0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CONFIG_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XXV_EPN_XXV_EPN_CONFIG_RESERVED0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CONFIG_RESERVED0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CONFIG_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CONFIG_CFGENGNTSCALE
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CONFIG_CFGENGNTSCALE_FIELD =
{
    "CFGENGNTSCALE",
#if RU_INCLUDE_DESC
    "",
    "Enable grant scaling."
    "0: No grant scaling."
    "1: Enable grant scaling, division by 2.51x . Prevents overuse of"
    "grant, but will reduce transmission rate.",
#endif
    XXV_EPN_XXV_EPN_CONFIG_CFGENGNTSCALE_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CONFIG_CFGENGNTSCALE_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CONFIG_CFGENGNTSCALE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CONFIG_CFGGNTREDUCTION
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CONFIG_CFGGNTREDUCTION_FIELD =
{
    "CFGGNTREDUCTION",
#if RU_INCLUDE_DESC
    "",
    "Reduction of grant slot, to prevent over transmission."
    "Default to 1 for ESH.",
#endif
    XXV_EPN_XXV_EPN_CONFIG_CFGGNTREDUCTION_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CONFIG_CFGGNTREDUCTION_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CONFIG_CFGGNTREDUCTION_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CONFIG_CFGENGT7QUERPT
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CONFIG_CFGENGT7QUERPT_FIELD =
{
    "CFGENGT7QUERPT",
#if RU_INCLUDE_DESC
    "",
    "Enable greater then 7 queue reporting."
    "0: Limit to 7 queue reporting, LLID 6 - 0, for legacy mode testing."
    "1: Enable greater than 7 queue reporting, up to 31 (LLID 30 - 0).",
#endif
    XXV_EPN_XXV_EPN_CONFIG_CFGENGT7QUERPT_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CONFIG_CFGENGT7QUERPT_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CONFIG_CFGENGT7QUERPT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CONFIG_CFGENAQMSUP
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CONFIG_CFGENAQMSUP_FIELD =
{
    "CFGENAQMSUP",
#if RU_INCLUDE_DESC
    "",
    "Enable Active Queue Management (AQM) support, allowing Ghost length"
    "to be added/subtracted from UVA/SVA, respectively."
    "0: Disable AQM support."
    "1: Enable AQM support.",
#endif
    XXV_EPN_XXV_EPN_CONFIG_CFGENAQMSUP_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CONFIG_CFGENAQMSUP_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CONFIG_CFGENAQMSUP_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CONFIG_MODIPGPREAMBLEBYTES
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CONFIG_MODIPGPREAMBLEBYTES_FIELD =
{
    "MODIPGPREAMBLEBYTES",
#if RU_INCLUDE_DESC
    "",
    "The number of the bytes in the sum of IPG + PREAMBLE.  This value"
    "must be programmed before the upstream is enabled.  It must not be"
    "modified while the upstream is active."
    "Default is 20. Units are bytes.",
#endif
    XXV_EPN_XXV_EPN_CONFIG_MODIPGPREAMBLEBYTES_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CONFIG_MODIPGPREAMBLEBYTES_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CONFIG_MODIPGPREAMBLEBYTES_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CONFIG_CFGUTXEN
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CONFIG_CFGUTXEN_FIELD =
{
    "CFGUTXEN",
#if RU_INCLUDE_DESC
    "",
    "UTX Enable bit."
    "0: Disable the UTX block"
    "1: Enable UTX operation",
#endif
    XXV_EPN_XXV_EPN_CONFIG_CFGUTXEN_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CONFIG_CFGUTXEN_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CONFIG_CFGUTXEN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CONFIG_CFG_DNS_IWF_EN
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CONFIG_CFG_DNS_IWF_EN_FIELD =
{
    "CFG_DNS_IWF_EN",
#if RU_INCLUDE_DESC
    "",
    "Enables the downstream data path PFB->ICF->IWF."
    "0: Do not forward downstream LLIDindex  packets to PFB->ICF->IWF"
    "channel ."
    "1: Forward downstream LLIDindex  packets to PFB->ICF->IWF channel .",
#endif
    XXV_EPN_XXV_EPN_CONFIG_CFG_DNS_IWF_EN_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CONFIG_CFG_DNS_IWF_EN_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CONFIG_CFG_DNS_IWF_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CONFIG_CFG_DNS_IWF_PROMISCUOUS_EN
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CONFIG_CFG_DNS_IWF_PROMISCUOUS_EN_FIELD =
{
    "CFG_DNS_IWF_PROMISCUOUS_EN",
#if RU_INCLUDE_DESC
    "",
    "Enables the downstream data path PFB->ICF->IWF to transmit all"
    "mapped LLIDindexes."
    "0: Do not forward all mapped LLIDindex packets to PFB->ICF->IWF."
    "1: Forward all mapped LLIDindex packets to PFB->ICF->IWF.",
#endif
    XXV_EPN_XXV_EPN_CONFIG_CFG_DNS_IWF_PROMISCUOUS_EN_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CONFIG_CFG_DNS_IWF_PROMISCUOUS_EN_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CONFIG_CFG_DNS_IWF_PROMISCUOUS_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CONFIG_CFG_EN_TX_FCS_APPEND
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CONFIG_CFG_EN_TX_FCS_APPEND_FIELD =
{
    "CFG_EN_TX_FCS_APPEND",
#if RU_INCLUDE_DESC
    "",
    "Enable TX FCS append mode."
    "0: Disable FCS append."
    "1: Enable FCS append.",
#endif
    XXV_EPN_XXV_EPN_CONFIG_CFG_EN_TX_FCS_APPEND_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CONFIG_CFG_EN_TX_FCS_APPEND_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CONFIG_CFG_EN_TX_FCS_APPEND_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CONFIG_RESERVED1
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CONFIG_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XXV_EPN_XXV_EPN_CONFIG_RESERVED1_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CONFIG_RESERVED1_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CONFIG_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CONFIG_CFG_COEX_CLASS_GEN
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CONFIG_CFG_COEX_CLASS_GEN_FIELD =
{
    "CFG_COEX_CLASS_GEN",
#if RU_INCLUDE_DESC
    "",
    "Enables class G discovery gate processing."
    "0: The ONU will not process class G discovery gates."
    "1: The ONU will only process class G discovery gates.",
#endif
    XXV_EPN_XXV_EPN_CONFIG_CFG_COEX_CLASS_GEN_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CONFIG_CFG_COEX_CLASS_GEN_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CONFIG_CFG_COEX_CLASS_GEN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CONFIG_CFG_COEX_CLASS_XEN
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CONFIG_CFG_COEX_CLASS_XEN_FIELD =
{
    "CFG_COEX_CLASS_XEN",
#if RU_INCLUDE_DESC
    "",
    "Enables class X discovery gate processing."
    "0: The ONU will not process class X discovery gates."
    "1: The ONU will only process class X discovery gates.",
#endif
    XXV_EPN_XXV_EPN_CONFIG_CFG_COEX_CLASS_XEN_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CONFIG_CFG_COEX_CLASS_XEN_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CONFIG_CFG_COEX_CLASS_XEN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CONFIG_CFG_MATCH_SYNC_PATTERN_EN
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CONFIG_CFG_MATCH_SYNC_PATTERN_EN_FIELD =
{
    "CFG_MATCH_SYNC_PATTERN_EN",
#if RU_INCLUDE_DESC
    "",
    "Enables SYNC_PATTERN hash value matching for discovery gates."
    "0: The ONU processes all qualified discovery gates."
    "1: The ONU will will only process qualified discovery gates with"
    "matching SYNC_PATTERN hash value.",
#endif
    XXV_EPN_XXV_EPN_CONFIG_CFG_MATCH_SYNC_PATTERN_EN_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CONFIG_CFG_MATCH_SYNC_PATTERN_EN_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CONFIG_CFG_MATCH_SYNC_PATTERN_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CONFIG_CFG_UPSTREAM_MIN_PACKET_FRAGMENTATION_EN
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CONFIG_CFG_UPSTREAM_MIN_PACKET_FRAGMENTATION_EN_FIELD =
{
    "CFG_UPSTREAM_MIN_PACKET_FRAGMENTATION_EN",
#if RU_INCLUDE_DESC
    "",
    "Enables minimum packet upstream fragmentation."
    "0: The ONU will not fragment min length packets."
    "1: The ONU will fragment any length packets.",
#endif
    XXV_EPN_XXV_EPN_CONFIG_CFG_UPSTREAM_MIN_PACKET_FRAGMENTATION_EN_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CONFIG_CFG_UPSTREAM_MIN_PACKET_FRAGMENTATION_EN_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CONFIG_CFG_UPSTREAM_MIN_PACKET_FRAGMENTATION_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CONFIG_CFG_UPSTREAM_FRAGMENTATION_OFF
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CONFIG_CFG_UPSTREAM_FRAGMENTATION_OFF_FIELD =
{
    "CFG_UPSTREAM_FRAGMENTATION_OFF",
#if RU_INCLUDE_DESC
    "",
    "Disables upstream fragmentation."
    "0: The ONU transmits packet fragments upstream when IEEE envelope"
    "allocation allows."
    "1: The ONU never transmit packet fragments upstream.",
#endif
    XXV_EPN_XXV_EPN_CONFIG_CFG_UPSTREAM_FRAGMENTATION_OFF_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CONFIG_CFG_UPSTREAM_FRAGMENTATION_OFF_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CONFIG_CFG_UPSTREAM_FRAGMENTATION_OFF_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CONFIG_CFG_DV_DISCOVERY_MODE_EN
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CONFIG_CFG_DV_DISCOVERY_MODE_EN_FIELD =
{
    "CFG_DV_DISCOVERY_MODE_EN",
#if RU_INCLUDE_DESC
    "",
    "Enables a fake HW generated REGISTER_REQ packet to be sent upstream"
    "in the discovery"
    "envelope allocation."
    "This is a DV only feature.  Do not enable this bit in mission mode."
    "0: The ONU transmits packets from the provisioned discovery queue."
    "1: The ONU transmits a fake REGISTER_REQ packet in a discovery"
    "grant.",
#endif
    XXV_EPN_XXV_EPN_CONFIG_CFG_DV_DISCOVERY_MODE_EN_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CONFIG_CFG_DV_DISCOVERY_MODE_EN_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CONFIG_CFG_DV_DISCOVERY_MODE_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CONFIG_CFG_DISABLE_LOCAL_MPCP_TIME_CHECK
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CONFIG_CFG_DISABLE_LOCAL_MPCP_TIME_CHECK_FIELD =
{
    "CFG_DISABLE_LOCAL_MPCP_TIME_CHECK",
#if RU_INCLUDE_DESC
    "",
    "Disables the ONU's local MPCP time verification check."
    "0: The ONU verifies its local MPCP time matches a receieved MPCPDU"
    "MPCP time before synchronization."
    "1: The ONU assumes its local MPCP time is syncronized when ever"
    "local MPCP time is corrected.",
#endif
    XXV_EPN_XXV_EPN_CONFIG_CFG_DISABLE_LOCAL_MPCP_TIME_CHECK_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CONFIG_CFG_DISABLE_LOCAL_MPCP_TIME_CHECK_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CONFIG_CFG_DISABLE_LOCAL_MPCP_TIME_CHECK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CONFIG_CFG_DISCOVERY_25G_UPS_EN
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CONFIG_CFG_DISCOVERY_25G_UPS_EN_FIELD =
{
    "CFG_DISCOVERY_25G_UPS_EN",
#if RU_INCLUDE_DESC
    "",
    "Enables the ONU to process 25G upstream discovery gates."
    "0: 25G upstream discovery gate processing is disabled."
    "1: 25G upstream discovery gate processing is enabled.",
#endif
    XXV_EPN_XXV_EPN_CONFIG_CFG_DISCOVERY_25G_UPS_EN_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CONFIG_CFG_DISCOVERY_25G_UPS_EN_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CONFIG_CFG_DISCOVERY_25G_UPS_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CONFIG_CFG_DISCOVERY_10G_UPS_EN
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CONFIG_CFG_DISCOVERY_10G_UPS_EN_FIELD =
{
    "CFG_DISCOVERY_10G_UPS_EN",
#if RU_INCLUDE_DESC
    "",
    "Enables the ONU to process 10G upstream discovery gates."
    "0: 10G upstream discovery gate processing is disabled."
    "1: 10G upstream discovery gate processing is enabled.",
#endif
    XXV_EPN_XXV_EPN_CONFIG_CFG_DISCOVERY_10G_UPS_EN_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CONFIG_CFG_DISCOVERY_10G_UPS_EN_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CONFIG_CFG_DISCOVERY_10G_UPS_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CONFIG_CFG_EN_1588_TS
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CONFIG_CFG_EN_1588_TS_FIELD =
{
    "CFG_EN_1588_TS",
#if RU_INCLUDE_DESC
    "",
    "Enable IEEE 1588 packet timestamping, applicable only in"
    "point-to-point mode."
    "0: IEEE 1588 packet timestamping is disabled."
    "1: IEEE 1588 packet timestamping is enabled.",
#endif
    XXV_EPN_XXV_EPN_CONFIG_CFG_EN_1588_TS_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CONFIG_CFG_EN_1588_TS_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CONFIG_CFG_EN_1588_TS_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CONFIG_CFG_EPN_POINT_TO_POINT_ENABLE
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CONFIG_CFG_EPN_POINT_TO_POINT_ENABLE_FIELD =
{
    "CFG_EPN_POINT_TO_POINT_ENABLE",
#if RU_INCLUDE_DESC
    "",
    "Enables point-to-point operating mode.  Set this bit for Active"
    "Ethernet operating mode."
    "0: EPON MPCP processing is enabled."
    "1: EPON MPCP processing is disabled.",
#endif
    XXV_EPN_XXV_EPN_CONFIG_CFG_EPN_POINT_TO_POINT_ENABLE_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CONFIG_CFG_EPN_POINT_TO_POINT_ENABLE_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CONFIG_CFG_EPN_POINT_TO_POINT_ENABLE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_DNS_CONFIG_RESERVED0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_DNS_CONFIG_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XXV_EPN_XXV_EPN_DNS_CONFIG_RESERVED0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_DNS_CONFIG_RESERVED0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_DNS_CONFIG_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_DNS_CONFIG_CFG_DNS_CHRONO_GRANT_FIFO_EN
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_DNS_CONFIG_CFG_DNS_CHRONO_GRANT_FIFO_EN_FIELD =
{
    "CFG_DNS_CHRONO_GRANT_FIFO_EN",
#if RU_INCLUDE_DESC
    "",
    "Do not clear this bit.  This feature has been deprecated."
    "Chronological EQ allocation queue service discipline is the only"
    "supported EA queue service discipline."
    "0: Reserved configuration.  Do not clear this bit."
    "1: EQ allocations are serviced in the order they were received.",
#endif
    XXV_EPN_XXV_EPN_DNS_CONFIG_CFG_DNS_CHRONO_GRANT_FIFO_EN_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_DNS_CONFIG_CFG_DNS_CHRONO_GRANT_FIFO_EN_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_DNS_CONFIG_CFG_DNS_CHRONO_GRANT_FIFO_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_DNS_CONFIG_CFG_DNS_DROP_UNMAPPED_LLID
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_DNS_CONFIG_CFG_DNS_DROP_UNMAPPED_LLID_FIELD =
{
    "CFG_DNS_DROP_UNMAPPED_LLID",
#if RU_INCLUDE_DESC
    "",
    "Silently drop unmapped LLID packets."
    "0: Do not silently drop unmapped LLID packets."
    "1: Silently drop unmapped LLID packets.",
#endif
    XXV_EPN_XXV_EPN_DNS_CONFIG_CFG_DNS_DROP_UNMAPPED_LLID_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_DNS_CONFIG_CFG_DNS_DROP_UNMAPPED_LLID_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_DNS_CONFIG_CFG_DNS_DROP_UNMAPPED_LLID_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_DNS_CONFIG_CFG_DNS_DROP_SCB
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_DNS_CONFIG_CFG_DNS_DROP_SCB_FIELD =
{
    "CFG_DNS_DROP_SCB",
#if RU_INCLUDE_DESC
    "",
    "Silently drop unmapped broadcast LLID packets."
    "0: Do not silently drop unmapped broadcast LLID packets."
    "1: Silently drop unmapped broadcast LLID packets.",
#endif
    XXV_EPN_XXV_EPN_DNS_CONFIG_CFG_DNS_DROP_SCB_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_DNS_CONFIG_CFG_DNS_DROP_SCB_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_DNS_CONFIG_CFG_DNS_DROP_SCB_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_DNS_CONFIG_CFG_DNS_DISABLE
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_DNS_CONFIG_CFG_DNS_DISABLE_FIELD =
{
    "CFG_DNS_DISABLE",
#if RU_INCLUDE_DESC
    "",
    "Disables the downstream data path."
    "0: Downstream data path is operational."
    "1: Downstream data path is disabled.",
#endif
    XXV_EPN_XXV_EPN_DNS_CONFIG_CFG_DNS_DISABLE_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_DNS_CONFIG_CFG_DNS_DISABLE_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_DNS_CONFIG_CFG_DNS_DISABLE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_DNS_MPCP_TIME_OUT_CFG_DNS_MPCP_TIME_OUT
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_DNS_MPCP_TIME_OUT_CFG_DNS_MPCP_TIME_OUT_FIELD =
{
    "CFG_DNS_MPCP_TIME_OUT",
#if RU_INCLUDE_DESC
    "",
    "This register specifies the maximum allowed time between PLID"
    "MPCPDU's received. If the time elapsed is greater than the specified"
    "value, the Gate Interval interrupt asserts. The units of this"
    "register are EQ(2.56[nS]). The maximum interval is ~11 seconds.",
#endif
    XXV_EPN_XXV_EPN_DNS_MPCP_TIME_OUT_CFG_DNS_MPCP_TIME_OUT_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_DNS_MPCP_TIME_OUT_CFG_DNS_MPCP_TIME_OUT_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_DNS_MPCP_TIME_OUT_CFG_DNS_MPCP_TIME_OUT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_UPS_PLID_VALUE_CFG_UPS_PLID_MPCP_UPDATE_EN
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_UPS_PLID_VALUE_CFG_UPS_PLID_MPCP_UPDATE_EN_FIELD =
{
    "CFG_UPS_PLID_MPCP_UPDATE_EN",
#if RU_INCLUDE_DESC
    "",
    "Enables local MPCP time updates when MPCPDUs with this LLID value is"
    "received."
    "0: Do not update local MPCP time using MPCPDUs with this LLID value."
    "1: Update local MPCP time using MPCPDUs with this LLID value.",
#endif
    XXV_EPN_XXV_EPN_UPS_PLID_VALUE_CFG_UPS_PLID_MPCP_UPDATE_EN_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_UPS_PLID_VALUE_CFG_UPS_PLID_MPCP_UPDATE_EN_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_UPS_PLID_VALUE_CFG_UPS_PLID_MPCP_UPDATE_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_UPS_PLID_VALUE_RESERVED0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_UPS_PLID_VALUE_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XXV_EPN_XXV_EPN_UPS_PLID_VALUE_RESERVED0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_UPS_PLID_VALUE_RESERVED0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_UPS_PLID_VALUE_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_UPS_PLID_VALUE_CFG_UPS_PLID_VALUE
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_UPS_PLID_VALUE_CFG_UPS_PLID_VALUE_FIELD =
{
    "CFG_UPS_PLID_VALUE",
#if RU_INCLUDE_DESC
    "",
    "This register specifies the ONU's PLID value.  If this value is zero"
    "the ONU will not generate upstream reports.",
#endif
    XXV_EPN_XXV_EPN_UPS_PLID_VALUE_CFG_UPS_PLID_VALUE_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_UPS_PLID_VALUE_CFG_UPS_PLID_VALUE_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_UPS_PLID_VALUE_CFG_UPS_PLID_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_UPS_MLID_VALUE_CFG_UPS_MLID_MPCP_UPDATE_EN
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_UPS_MLID_VALUE_CFG_UPS_MLID_MPCP_UPDATE_EN_FIELD =
{
    "CFG_UPS_MLID_MPCP_UPDATE_EN",
#if RU_INCLUDE_DESC
    "",
    "Enables local MPCP time updates when MPCPDUs with this LLID value is"
    "received."
    "0: Do not update local MPCP time using MPCPDUs with this LLID value."
    "1: Update local MPCP time using MPCPDUs with this LLID value.",
#endif
    XXV_EPN_XXV_EPN_UPS_MLID_VALUE_CFG_UPS_MLID_MPCP_UPDATE_EN_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_UPS_MLID_VALUE_CFG_UPS_MLID_MPCP_UPDATE_EN_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_UPS_MLID_VALUE_CFG_UPS_MLID_MPCP_UPDATE_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_UPS_MLID_VALUE_RESERVED0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_UPS_MLID_VALUE_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XXV_EPN_XXV_EPN_UPS_MLID_VALUE_RESERVED0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_UPS_MLID_VALUE_RESERVED0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_UPS_MLID_VALUE_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_UPS_MLID_VALUE_CFG_UPS_MLID_VALUE
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_UPS_MLID_VALUE_CFG_UPS_MLID_VALUE_FIELD =
{
    "CFG_UPS_MLID_VALUE",
#if RU_INCLUDE_DESC
    "",
    "This register specifies the ONU's MLID value.  If this value is zero"
    "the ONU will not generate upstream management traffic.",
#endif
    XXV_EPN_XXV_EPN_UPS_MLID_VALUE_CFG_UPS_MLID_VALUE_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_UPS_MLID_VALUE_CFG_UPS_MLID_VALUE_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_UPS_MLID_VALUE_CFG_UPS_MLID_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_BROADCAST_LLID_VALUE_CFG_BROADCAST_LLID_MPCP_UPDATE_EN
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_BROADCAST_LLID_VALUE_CFG_BROADCAST_LLID_MPCP_UPDATE_EN_FIELD =
{
    "CFG_BROADCAST_LLID_MPCP_UPDATE_EN",
#if RU_INCLUDE_DESC
    "",
    "Enables local MPCP time updates when MPCPDUs with this LLID value is"
    "received."
    "0: Do not update local MPCP time using MPCPDUs with this LLID value."
    "1: Update local MPCP time using MPCPDUs with this LLID value.",
#endif
    XXV_EPN_XXV_EPN_BROADCAST_LLID_VALUE_CFG_BROADCAST_LLID_MPCP_UPDATE_EN_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_BROADCAST_LLID_VALUE_CFG_BROADCAST_LLID_MPCP_UPDATE_EN_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_BROADCAST_LLID_VALUE_CFG_BROADCAST_LLID_MPCP_UPDATE_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_BROADCAST_LLID_VALUE_RESERVED0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_BROADCAST_LLID_VALUE_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XXV_EPN_XXV_EPN_BROADCAST_LLID_VALUE_RESERVED0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_BROADCAST_LLID_VALUE_RESERVED0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_BROADCAST_LLID_VALUE_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_BROADCAST_LLID_VALUE_CFG_BROADCAST_LLID_VALUE
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_BROADCAST_LLID_VALUE_CFG_BROADCAST_LLID_VALUE_FIELD =
{
    "CFG_BROADCAST_LLID_VALUE",
#if RU_INCLUDE_DESC
    "",
    "This register specifies the ONU's broadcast LLID value.",
#endif
    XXV_EPN_XXV_EPN_BROADCAST_LLID_VALUE_CFG_BROADCAST_LLID_VALUE_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_BROADCAST_LLID_VALUE_CFG_BROADCAST_LLID_VALUE_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_BROADCAST_LLID_VALUE_CFG_BROADCAST_LLID_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_BROADCAST_MLID_VALUE_CFG_BROADCAST_MLID_MPCP_UPDATE_EN
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_BROADCAST_MLID_VALUE_CFG_BROADCAST_MLID_MPCP_UPDATE_EN_FIELD =
{
    "CFG_BROADCAST_MLID_MPCP_UPDATE_EN",
#if RU_INCLUDE_DESC
    "",
    "Enables local MPCP time updates when MPCPDUs with this LLID value is"
    "received."
    "0: Do not update local MPCP time using MPCPDUs with this LLID value."
    "1: Update local MPCP time using MPCPDUs with this LLID value.",
#endif
    XXV_EPN_XXV_EPN_BROADCAST_MLID_VALUE_CFG_BROADCAST_MLID_MPCP_UPDATE_EN_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_BROADCAST_MLID_VALUE_CFG_BROADCAST_MLID_MPCP_UPDATE_EN_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_BROADCAST_MLID_VALUE_CFG_BROADCAST_MLID_MPCP_UPDATE_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_BROADCAST_MLID_VALUE_RESERVED0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_BROADCAST_MLID_VALUE_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XXV_EPN_XXV_EPN_BROADCAST_MLID_VALUE_RESERVED0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_BROADCAST_MLID_VALUE_RESERVED0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_BROADCAST_MLID_VALUE_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_BROADCAST_MLID_VALUE_CFG_BROADCAST_MLID_VALUE
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_BROADCAST_MLID_VALUE_CFG_BROADCAST_MLID_VALUE_FIELD =
{
    "CFG_BROADCAST_MLID_VALUE",
#if RU_INCLUDE_DESC
    "",
    "This register specifies the ONU's broadcast MLID value.",
#endif
    XXV_EPN_XXV_EPN_BROADCAST_MLID_VALUE_CFG_BROADCAST_MLID_VALUE_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_BROADCAST_MLID_VALUE_CFG_BROADCAST_MLID_VALUE_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_BROADCAST_MLID_VALUE_CFG_BROADCAST_MLID_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_BROADCAST_PLID_VALUE_CFG_BROADCAST_PLID_MPCP_UPDATE_EN
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_BROADCAST_PLID_VALUE_CFG_BROADCAST_PLID_MPCP_UPDATE_EN_FIELD =
{
    "CFG_BROADCAST_PLID_MPCP_UPDATE_EN",
#if RU_INCLUDE_DESC
    "",
    "Enables local MPCP time updates when MPCPDUs with this LLID value is"
    "received."
    "0: Do not update local MPCP time using MPCPDUs with this LLID value."
    "1: Update local MPCP time using MPCPDUs with this LLID value.",
#endif
    XXV_EPN_XXV_EPN_BROADCAST_PLID_VALUE_CFG_BROADCAST_PLID_MPCP_UPDATE_EN_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_BROADCAST_PLID_VALUE_CFG_BROADCAST_PLID_MPCP_UPDATE_EN_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_BROADCAST_PLID_VALUE_CFG_BROADCAST_PLID_MPCP_UPDATE_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_BROADCAST_PLID_VALUE_RESERVED0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_BROADCAST_PLID_VALUE_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XXV_EPN_XXV_EPN_BROADCAST_PLID_VALUE_RESERVED0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_BROADCAST_PLID_VALUE_RESERVED0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_BROADCAST_PLID_VALUE_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_BROADCAST_PLID_VALUE_CFG_BROADCAST_PLID_VALUE
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_BROADCAST_PLID_VALUE_CFG_BROADCAST_PLID_VALUE_FIELD =
{
    "CFG_BROADCAST_PLID_VALUE",
#if RU_INCLUDE_DESC
    "",
    "This register specifies the ONU's broadcast PLID value.",
#endif
    XXV_EPN_XXV_EPN_BROADCAST_PLID_VALUE_CFG_BROADCAST_PLID_VALUE_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_BROADCAST_PLID_VALUE_CFG_BROADCAST_PLID_VALUE_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_BROADCAST_PLID_VALUE_CFG_BROADCAST_PLID_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_UPS_REPORT_TIME_OUT_CFG_UPS_REPORT_TIME_OUT
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_UPS_REPORT_TIME_OUT_CFG_UPS_REPORT_TIME_OUT_FIELD =
{
    "CFG_UPS_REPORT_TIME_OUT",
#if RU_INCLUDE_DESC
    "",
    "This register specifies the maximum allowed time between sucessive"
    "upstream report messages. If the time elapsed is greater than the"
    "specified value, the Report Interval interrupt asserts. The units of"
    "this register are EQ(2.56[nS]). The maximum interval is ~11 seconds.",
#endif
    XXV_EPN_XXV_EPN_UPS_REPORT_TIME_OUT_CFG_UPS_REPORT_TIME_OUT_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_UPS_REPORT_TIME_OUT_CFG_UPS_REPORT_TIME_OUT_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_UPS_REPORT_TIME_OUT_CFG_UPS_REPORT_TIME_OUT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_GNT_START_MARGIN_CFG_GNT_GNT_START_MARGIN_2
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_GNT_START_MARGIN_CFG_GNT_GNT_START_MARGIN_2_FIELD =
{
    "CFG_GNT_GNT_START_MARGIN_2",
#if RU_INCLUDE_DESC
    "",
    "This register determines how far in advance of the Grant Start Time"
    "data is read from store-and-foward"
    "FIFO, to be transfered to XXVIF.  The units of this register are EQ."
    "One EQ represents 2.56 [nS]."
    "The reset default value is 100 decimal.  This value must be set to a"
    "value that is 10 or more EQ greater"
    "than the value of the cfg_gnt_min_gnt_start_margin register.",
#endif
    XXV_EPN_XXV_EPN_GNT_START_MARGIN_CFG_GNT_GNT_START_MARGIN_2_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_GNT_START_MARGIN_CFG_GNT_GNT_START_MARGIN_2_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_GNT_START_MARGIN_CFG_GNT_GNT_START_MARGIN_2_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_GNT_START_MARGIN_CFG_GNT_GNT_START_MARGIN
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_GNT_START_MARGIN_CFG_GNT_GNT_START_MARGIN_FIELD =
{
    "CFG_GNT_GNT_START_MARGIN",
#if RU_INCLUDE_DESC
    "",
    "This register determines how far in advance of the Grant Start Time"
    "that grants are processed. It accounts"
    "for the delay in fetching data from CRDP.  The units of this"
    "register are EQ. One EQ represents 2.56 [nS].",
#endif
    XXV_EPN_XXV_EPN_GNT_START_MARGIN_CFG_GNT_GNT_START_MARGIN_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_GNT_START_MARGIN_CFG_GNT_GNT_START_MARGIN_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_GNT_START_MARGIN_CFG_GNT_GNT_START_MARGIN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_MIN_GNT_START_MARGIN_RESERVED0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_MIN_GNT_START_MARGIN_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XXV_EPN_XXV_EPN_MIN_GNT_START_MARGIN_RESERVED0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_MIN_GNT_START_MARGIN_RESERVED0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_MIN_GNT_START_MARGIN_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_MIN_GNT_START_MARGIN_CFG_GNT_MIN_GNT_START_MARGIN
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_MIN_GNT_START_MARGIN_CFG_GNT_MIN_GNT_START_MARGIN_FIELD =
{
    "CFG_GNT_MIN_GNT_START_MARGIN",
#if RU_INCLUDE_DESC
    "",
    "This register determines how far in advance of the Grant Start Time"
    "that grants must be processed"
    "before they are discarded and the grant missed slot interrupt is"
    "asserted."
    "This value must be set to the number of EQ required to satisfy the"
    "minimum grant set up time specified in"
    "the XXVIF specification.."
    "The units of this register are EQ. One EQ represents 2.56 [nS].  The"
    "reset default value is 60 decimal.",
#endif
    XXV_EPN_XXV_EPN_MIN_GNT_START_MARGIN_CFG_GNT_MIN_GNT_START_MARGIN_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_MIN_GNT_START_MARGIN_CFG_GNT_MIN_GNT_START_MARGIN_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_MIN_GNT_START_MARGIN_CFG_GNT_MIN_GNT_START_MARGIN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_DISCOVERY_OFFSET_CFG_DISCOVERY_GRANT_OFFSET
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_DISCOVERY_OFFSET_CFG_DISCOVERY_GRANT_OFFSET_FIELD =
{
    "CFG_DISCOVERY_GRANT_OFFSET",
#if RU_INCLUDE_DESC
    "",
    "This register determines long after the discover grant to start"
    "transmitting the discovery response."
    "Note that discovery grants will be dropped if the discovery queue is"
    "empty."
    "The units of this register are EQ. One EQ represents 2.56 [nS].  The"
    "reset default value is 0 decimal.",
#endif
    XXV_EPN_XXV_EPN_DISCOVERY_OFFSET_CFG_DISCOVERY_GRANT_OFFSET_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_DISCOVERY_OFFSET_CFG_DISCOVERY_GRANT_OFFSET_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_DISCOVERY_OFFSET_CFG_DISCOVERY_GRANT_OFFSET_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_DISCOVERY_QUEUE_RESERVED0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_DISCOVERY_QUEUE_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XXV_EPN_XXV_EPN_DISCOVERY_QUEUE_RESERVED0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_DISCOVERY_QUEUE_RESERVED0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_DISCOVERY_QUEUE_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_DISCOVERY_QUEUE_CFG_DISCOVERY_QUEUE
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_DISCOVERY_QUEUE_CFG_DISCOVERY_QUEUE_FIELD =
{
    "CFG_DISCOVERY_QUEUE",
#if RU_INCLUDE_DESC
    "",
    "This register determines which upstream LLIDindex queue the"
    "discovery packets will be read from."
    "Note that discovery grants will be dropped if the discovery queue is"
    "empty."
    "The reset default value is 0 decimal.",
#endif
    XXV_EPN_XXV_EPN_DISCOVERY_QUEUE_CFG_DISCOVERY_QUEUE_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_DISCOVERY_QUEUE_CFG_DISCOVERY_QUEUE_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_DISCOVERY_QUEUE_CFG_DISCOVERY_QUEUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_DISCOVERY_SIZE_RESERVED0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_DISCOVERY_SIZE_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XXV_EPN_XXV_EPN_DISCOVERY_SIZE_RESERVED0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_DISCOVERY_SIZE_RESERVED0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_DISCOVERY_SIZE_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_DISCOVERY_SIZE_CFG_DISCOVERY_GRANT_SIZE
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_DISCOVERY_SIZE_CFG_DISCOVERY_GRANT_SIZE_FIELD =
{
    "CFG_DISCOVERY_GRANT_SIZE",
#if RU_INCLUDE_DESC
    "",
    "This register determines how many EQs will be consumed by the ONU"
    "during the discovery window."
    "Note that discovery grants will be dropped if the discovery queue is"
    "empty."
    "The units of this register are EQ. One EQ represents 2.56 [nS].  The"
    "reset default value is 11 decimal.",
#endif
    XXV_EPN_XXV_EPN_DISCOVERY_SIZE_CFG_DISCOVERY_GRANT_SIZE_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_DISCOVERY_SIZE_CFG_DISCOVERY_GRANT_SIZE_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_DISCOVERY_SIZE_CFG_DISCOVERY_GRANT_SIZE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_DISCOVERY_RSSI_VALUE_RESERVED0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_DISCOVERY_RSSI_VALUE_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XXV_EPN_XXV_EPN_DISCOVERY_RSSI_VALUE_RESERVED0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_DISCOVERY_RSSI_VALUE_RESERVED0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_DISCOVERY_RSSI_VALUE_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_DISCOVERY_RSSI_VALUE_CFG_DISCOVERY_RSSI_VALUE
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_DISCOVERY_RSSI_VALUE_CFG_DISCOVERY_RSSI_VALUE_FIELD =
{
    "CFG_DISCOVERY_RSSI_VALUE",
#if RU_INCLUDE_DESC
    "",
    "The units of this register are unsigned 0.1[uW]. The power on reset"
    "default value of 0 will allow all discovery gates to be processed.",
#endif
    XXV_EPN_XXV_EPN_DISCOVERY_RSSI_VALUE_CFG_DISCOVERY_RSSI_VALUE_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_DISCOVERY_RSSI_VALUE_CFG_DISCOVERY_RSSI_VALUE_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_DISCOVERY_RSSI_VALUE_CFG_DISCOVERY_RSSI_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_PLID_GATE_MPCP_RX_TIME_DRX_PLID_GATE_MPCP_RX_TIME
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_PLID_GATE_MPCP_RX_TIME_DRX_PLID_GATE_MPCP_RX_TIME_FIELD =
{
    "DRX_PLID_GATE_MPCP_RX_TIME",
#if RU_INCLUDE_DESC
    "",
    "The downstream ONU local MPCP time the PLID gate message arrived at"
    "the ONU.",
#endif
    XXV_EPN_XXV_EPN_PLID_GATE_MPCP_RX_TIME_DRX_PLID_GATE_MPCP_RX_TIME_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_PLID_GATE_MPCP_RX_TIME_DRX_PLID_GATE_MPCP_RX_TIME_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_PLID_GATE_MPCP_RX_TIME_DRX_PLID_GATE_MPCP_RX_TIME_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_PLID_GATE_MPCP_CORRECTION_DRX_PLID_GATE_MPCP_CORRECTION
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_PLID_GATE_MPCP_CORRECTION_DRX_PLID_GATE_MPCP_CORRECTION_FIELD =
{
    "DRX_PLID_GATE_MPCP_CORRECTION",
#if RU_INCLUDE_DESC
    "",
    "The downstream MPCP time correction value sent to XXVIF.",
#endif
    XXV_EPN_XXV_EPN_PLID_GATE_MPCP_CORRECTION_DRX_PLID_GATE_MPCP_CORRECTION_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_PLID_GATE_MPCP_CORRECTION_DRX_PLID_GATE_MPCP_CORRECTION_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_PLID_GATE_MPCP_CORRECTION_DRX_PLID_GATE_MPCP_CORRECTION_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_PLID_GATE_MPCP_TIME_DRX_PLID_GATE_MPCP_TIME
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_PLID_GATE_MPCP_TIME_DRX_PLID_GATE_MPCP_TIME_FIELD =
{
    "DRX_PLID_GATE_MPCP_TIME",
#if RU_INCLUDE_DESC
    "",
    "The downstream MPCP time stamp value recovered from the last valid"
    "PLID gate message.",
#endif
    XXV_EPN_XXV_EPN_PLID_GATE_MPCP_TIME_DRX_PLID_GATE_MPCP_TIME_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_PLID_GATE_MPCP_TIME_DRX_PLID_GATE_MPCP_TIME_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_PLID_GATE_MPCP_TIME_DRX_PLID_GATE_MPCP_TIME_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_DN_TS_OFFSET_LO_CFG_DOWN_TS_OFFSET_LO
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_DN_TS_OFFSET_LO_CFG_DOWN_TS_OFFSET_LO_FIELD =
{
    "CFG_DOWN_TS_OFFSET_LO",
#if RU_INCLUDE_DESC
    "",
    "IEEE 1588 Downstream timestamp offset, lower 32 bits..",
#endif
    XXV_EPN_XXV_EPN_DN_TS_OFFSET_LO_CFG_DOWN_TS_OFFSET_LO_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_DN_TS_OFFSET_LO_CFG_DOWN_TS_OFFSET_LO_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_DN_TS_OFFSET_LO_CFG_DOWN_TS_OFFSET_LO_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_DN_TS_OFFSET_HI_RESERVED0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_DN_TS_OFFSET_HI_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XXV_EPN_XXV_EPN_DN_TS_OFFSET_HI_RESERVED0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_DN_TS_OFFSET_HI_RESERVED0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_DN_TS_OFFSET_HI_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_DN_TS_OFFSET_HI_CFG_DOWN_TS_OFFSET_HI
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_DN_TS_OFFSET_HI_CFG_DOWN_TS_OFFSET_HI_FIELD =
{
    "CFG_DOWN_TS_OFFSET_HI",
#if RU_INCLUDE_DESC
    "",
    "IEEE 1588 Downstream timestamp offset, upper 16-bits..",
#endif
    XXV_EPN_XXV_EPN_DN_TS_OFFSET_HI_CFG_DOWN_TS_OFFSET_HI_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_DN_TS_OFFSET_HI_CFG_DOWN_TS_OFFSET_HI_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_DN_TS_OFFSET_HI_CFG_DOWN_TS_OFFSET_HI_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_DN_1588_TIMESTAMP_LO_DN_1588_TS_LO
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_DN_1588_TIMESTAMP_LO_DN_1588_TS_LO_FIELD =
{
    "DN_1588_TS_LO",
#if RU_INCLUDE_DESC
    "",
    "IEEE 1588 lower 32-bits timestamp value in downstream packet"
    "prepend.",
#endif
    XXV_EPN_XXV_EPN_DN_1588_TIMESTAMP_LO_DN_1588_TS_LO_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_DN_1588_TIMESTAMP_LO_DN_1588_TS_LO_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_DN_1588_TIMESTAMP_LO_DN_1588_TS_LO_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_DN_1588_TIMESTAMP_HI_RESERVED0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_DN_1588_TIMESTAMP_HI_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XXV_EPN_XXV_EPN_DN_1588_TIMESTAMP_HI_RESERVED0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_DN_1588_TIMESTAMP_HI_RESERVED0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_DN_1588_TIMESTAMP_HI_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_DN_1588_TIMESTAMP_HI_DN_1588_TS_HI
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_DN_1588_TIMESTAMP_HI_DN_1588_TS_HI_FIELD =
{
    "DN_1588_TS_HI",
#if RU_INCLUDE_DESC
    "",
    "IEEE 1588 upper 16-bits timestamp value in downstream packet"
    "prepend.",
#endif
    XXV_EPN_XXV_EPN_DN_1588_TIMESTAMP_HI_DN_1588_TS_HI_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_DN_1588_TIMESTAMP_HI_DN_1588_TS_HI_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_DN_1588_TIMESTAMP_HI_DN_1588_TS_HI_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_RPT_DA_LO_CFG_EPN_RPT_DA_LO
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_RPT_DA_LO_CFG_EPN_RPT_DA_LO_FIELD =
{
    "CFG_EPN_RPT_DA_LO",
#if RU_INCLUDE_DESC
    "",
    "Lower 32-bits of 48-bit DA inserted into the report MPCPDU",
#endif
    XXV_EPN_XXV_EPN_RPT_DA_LO_CFG_EPN_RPT_DA_LO_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_RPT_DA_LO_CFG_EPN_RPT_DA_LO_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_RPT_DA_LO_CFG_EPN_RPT_DA_LO_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_RPT_DA_HI_RESERVED0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_RPT_DA_HI_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XXV_EPN_XXV_EPN_RPT_DA_HI_RESERVED0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_RPT_DA_HI_RESERVED0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_RPT_DA_HI_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_RPT_DA_HI_CFG_EPN_RPT_DA_HI
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_RPT_DA_HI_CFG_EPN_RPT_DA_HI_FIELD =
{
    "CFG_EPN_RPT_DA_HI",
#if RU_INCLUDE_DESC
    "",
    "Upper 16-bits of 48-bit DA inserted into the report MPCPDU",
#endif
    XXV_EPN_XXV_EPN_RPT_DA_HI_CFG_EPN_RPT_DA_HI_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_RPT_DA_HI_CFG_EPN_RPT_DA_HI_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_RPT_DA_HI_CFG_EPN_RPT_DA_HI_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_RPT_SA_LO_CFG_EPN_RPT_SA_LO
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_RPT_SA_LO_CFG_EPN_RPT_SA_LO_FIELD =
{
    "CFG_EPN_RPT_SA_LO",
#if RU_INCLUDE_DESC
    "",
    "Lower 32-bits of 48-bit DA inserted into the report MPCPDU",
#endif
    XXV_EPN_XXV_EPN_RPT_SA_LO_CFG_EPN_RPT_SA_LO_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_RPT_SA_LO_CFG_EPN_RPT_SA_LO_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_RPT_SA_LO_CFG_EPN_RPT_SA_LO_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_RPT_SA_HI_RESERVED0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_RPT_SA_HI_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XXV_EPN_XXV_EPN_RPT_SA_HI_RESERVED0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_RPT_SA_HI_RESERVED0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_RPT_SA_HI_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_RPT_SA_HI_CFG_EPN_RPT_SA_HI
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_RPT_SA_HI_CFG_EPN_RPT_SA_HI_FIELD =
{
    "CFG_EPN_RPT_SA_HI",
#if RU_INCLUDE_DESC
    "",
    "Upper 16-bits of 48-bit SA inserted into the report MPCPDU"
    "This value is also used as the SA for PAUSE frames transmitted.",
#endif
    XXV_EPN_XXV_EPN_RPT_SA_HI_CFG_EPN_RPT_SA_HI_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_RPT_SA_HI_CFG_EPN_RPT_SA_HI_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_RPT_SA_HI_CFG_EPN_RPT_SA_HI_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CNT_DISCOVERY_GATES_PROCESSED_CNT_EPN_DISCOVERY_GATES_PROCESSED
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CNT_DISCOVERY_GATES_PROCESSED_CNT_EPN_DISCOVERY_GATES_PROCESSED_FIELD =
{
    "CNT_EPN_DISCOVERY_GATES_PROCESSED",
#if RU_INCLUDE_DESC
    "",
    "Number of discovery gates processed."
    "This counter will clear when read and saturates at the max value.",
#endif
    XXV_EPN_XXV_EPN_CNT_DISCOVERY_GATES_PROCESSED_CNT_EPN_DISCOVERY_GATES_PROCESSED_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CNT_DISCOVERY_GATES_PROCESSED_CNT_EPN_DISCOVERY_GATES_PROCESSED_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CNT_DISCOVERY_GATES_PROCESSED_CNT_EPN_DISCOVERY_GATES_PROCESSED_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_BYTES_LOWER_CNT_EPN_DNS_UNMAPPED_BYTES_LO
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_BYTES_LOWER_CNT_EPN_DNS_UNMAPPED_BYTES_LO_FIELD =
{
    "CNT_EPN_DNS_UNMAPPED_BYTES_LO",
#if RU_INCLUDE_DESC
    "",
    "Lower 32 bits of counter value.",
#endif
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_BYTES_LOWER_CNT_EPN_DNS_UNMAPPED_BYTES_LO_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_BYTES_LOWER_CNT_EPN_DNS_UNMAPPED_BYTES_LO_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_BYTES_LOWER_CNT_EPN_DNS_UNMAPPED_BYTES_LO_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_BYTES_SHADOW_RESERVED0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_BYTES_SHADOW_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_BYTES_SHADOW_RESERVED0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_BYTES_SHADOW_RESERVED0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_BYTES_SHADOW_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_BYTES_SHADOW_CNT_EPN_DNS_UNMAPPED_BYTES_SHADOW
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_BYTES_SHADOW_CNT_EPN_DNS_UNMAPPED_BYTES_SHADOW_FIELD =
{
    "CNT_EPN_DNS_UNMAPPED_BYTES_SHADOW",
#if RU_INCLUDE_DESC
    "",
    "Upper 10 bits of counter value.Do not use this register -- it is for"
    "shadow purposes only.",
#endif
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_BYTES_SHADOW_CNT_EPN_DNS_UNMAPPED_BYTES_SHADOW_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_BYTES_SHADOW_CNT_EPN_DNS_UNMAPPED_BYTES_SHADOW_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_BYTES_SHADOW_CNT_EPN_DNS_UNMAPPED_BYTES_SHADOW_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_BYTES_UPPER_RESERVED0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_BYTES_UPPER_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_BYTES_UPPER_RESERVED0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_BYTES_UPPER_RESERVED0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_BYTES_UPPER_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_BYTES_UPPER_CNT_EPN_DNS_UNMAPPED_BYTES_HI
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_BYTES_UPPER_CNT_EPN_DNS_UNMAPPED_BYTES_HI_FIELD =
{
    "CNT_EPN_DNS_UNMAPPED_BYTES_HI",
#if RU_INCLUDE_DESC
    "",
    "Upper 10 bits of counter value.Bit[41] indicates"
    "overflow.Bits[40:32] will saturate.",
#endif
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_BYTES_UPPER_CNT_EPN_DNS_UNMAPPED_BYTES_HI_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_BYTES_UPPER_CNT_EPN_DNS_UNMAPPED_BYTES_HI_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_BYTES_UPPER_CNT_EPN_DNS_UNMAPPED_BYTES_HI_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_PACKETS_CNT_EPN_DNS_UNMAPPED_PACKETS
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_PACKETS_CNT_EPN_DNS_UNMAPPED_PACKETS_FIELD =
{
    "CNT_EPN_DNS_UNMAPPED_PACKETS",
#if RU_INCLUDE_DESC
    "",
    "Number of downstream unmapped packets received."
    "This counter will clear when read and saturates at the max value.",
#endif
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_PACKETS_CNT_EPN_DNS_UNMAPPED_PACKETS_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_PACKETS_CNT_EPN_DNS_UNMAPPED_PACKETS_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_PACKETS_CNT_EPN_DNS_UNMAPPED_PACKETS_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_FCS_ERRORS_CNT_EPN_DNS_UNMAPPED_FCS_ERRORS
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_FCS_ERRORS_CNT_EPN_DNS_UNMAPPED_FCS_ERRORS_FIELD =
{
    "CNT_EPN_DNS_UNMAPPED_FCS_ERRORS",
#if RU_INCLUDE_DESC
    "",
    "Number of downstream unmapped packets received with an FCS error."
    "This counter will clear when read and saturates at the max value.",
#endif
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_FCS_ERRORS_CNT_EPN_DNS_UNMAPPED_FCS_ERRORS_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_FCS_ERRORS_CNT_EPN_DNS_UNMAPPED_FCS_ERRORS_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_FCS_ERRORS_CNT_EPN_DNS_UNMAPPED_FCS_ERRORS_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_GATES_CNT_EPN_DNS_UNMAPPED_GATES
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_GATES_CNT_EPN_DNS_UNMAPPED_GATES_FIELD =
{
    "CNT_EPN_DNS_UNMAPPED_GATES",
#if RU_INCLUDE_DESC
    "",
    "Number of downstream unmapped gates received."
    "This counter will clear when read and saturates at the max value.",
#endif
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_GATES_CNT_EPN_DNS_UNMAPPED_GATES_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_GATES_CNT_EPN_DNS_UNMAPPED_GATES_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_GATES_CNT_EPN_DNS_UNMAPPED_GATES_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_OVERSIZE_CNT_EPN_DNS_UNMAPPED_OVERSIZE
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_OVERSIZE_CNT_EPN_DNS_UNMAPPED_OVERSIZE_FIELD =
{
    "CNT_EPN_DNS_UNMAPPED_OVERSIZE",
#if RU_INCLUDE_DESC
    "",
    "Number of downstream unmapped oversized packets received."
    "This counter will clear when read and saturates at the max value.",
#endif
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_OVERSIZE_CNT_EPN_DNS_UNMAPPED_OVERSIZE_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_OVERSIZE_CNT_EPN_DNS_UNMAPPED_OVERSIZE_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_OVERSIZE_CNT_EPN_DNS_UNMAPPED_OVERSIZE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_RUNTS_CNT_EPN_DNS_UNMAPPED_RUNTS
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_RUNTS_CNT_EPN_DNS_UNMAPPED_RUNTS_FIELD =
{
    "CNT_EPN_DNS_UNMAPPED_RUNTS",
#if RU_INCLUDE_DESC
    "",
    "Number of downstream unmapped runt packets received."
    "This counter will clear when read and saturates at the max value.",
#endif
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_RUNTS_CNT_EPN_DNS_UNMAPPED_RUNTS_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_RUNTS_CNT_EPN_DNS_UNMAPPED_RUNTS_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_RUNTS_CNT_EPN_DNS_UNMAPPED_RUNTS_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_OAM_CNT_EPN_DNS_UNMAPPED_OAM
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_OAM_CNT_EPN_DNS_UNMAPPED_OAM_FIELD =
{
    "CNT_EPN_DNS_UNMAPPED_OAM",
#if RU_INCLUDE_DESC
    "",
    "Number of downstream unmapped OAM packets received."
    "This counter will clear when read and saturates at the max value.",
#endif
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_OAM_CNT_EPN_DNS_UNMAPPED_OAM_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_OAM_CNT_EPN_DNS_UNMAPPED_OAM_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_OAM_CNT_EPN_DNS_UNMAPPED_OAM_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_64_CNT_EPN_DNS_UNMAPPED_64
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_64_CNT_EPN_DNS_UNMAPPED_64_FIELD =
{
    "CNT_EPN_DNS_UNMAPPED_64",
#if RU_INCLUDE_DESC
    "",
    "Number of downstream unmapped 64-byte packets received."
    "This counter will clear when read and saturates at the max value.",
#endif
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_64_CNT_EPN_DNS_UNMAPPED_64_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_64_CNT_EPN_DNS_UNMAPPED_64_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_64_CNT_EPN_DNS_UNMAPPED_64_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_65_127_CNT_EPN_DNS_UNMAPPED_65_127
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_65_127_CNT_EPN_DNS_UNMAPPED_65_127_FIELD =
{
    "CNT_EPN_DNS_UNMAPPED_65_127",
#if RU_INCLUDE_DESC
    "",
    "Number of downstream unmapped 65 to 127-byte packets received."
    "This counter will clear when read and saturates at the max value.",
#endif
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_65_127_CNT_EPN_DNS_UNMAPPED_65_127_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_65_127_CNT_EPN_DNS_UNMAPPED_65_127_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_65_127_CNT_EPN_DNS_UNMAPPED_65_127_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_128_255_CNT_EPN_DNS_UNMAPPED_128_255
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_128_255_CNT_EPN_DNS_UNMAPPED_128_255_FIELD =
{
    "CNT_EPN_DNS_UNMAPPED_128_255",
#if RU_INCLUDE_DESC
    "",
    "Number of downstream unmapped 128 to 255-byte packets received."
    "This counter will clear when read and saturates at the max value.",
#endif
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_128_255_CNT_EPN_DNS_UNMAPPED_128_255_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_128_255_CNT_EPN_DNS_UNMAPPED_128_255_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_128_255_CNT_EPN_DNS_UNMAPPED_128_255_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_256_511_CNT_EPN_DNS_UNMAPPED_256_511
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_256_511_CNT_EPN_DNS_UNMAPPED_256_511_FIELD =
{
    "CNT_EPN_DNS_UNMAPPED_256_511",
#if RU_INCLUDE_DESC
    "",
    "Number of downstream unmapped 256 to 511-byte packets received."
    "This counter will clear when read and saturates at the max value.",
#endif
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_256_511_CNT_EPN_DNS_UNMAPPED_256_511_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_256_511_CNT_EPN_DNS_UNMAPPED_256_511_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_256_511_CNT_EPN_DNS_UNMAPPED_256_511_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_512_1023_CNT_EPN_DNS_UNMAPPED_512_1023
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_512_1023_CNT_EPN_DNS_UNMAPPED_512_1023_FIELD =
{
    "CNT_EPN_DNS_UNMAPPED_512_1023",
#if RU_INCLUDE_DESC
    "",
    "Number of downstream unmapped 512 to 1023-byte packets received."
    "This counter will clear when read and saturates at the max value.",
#endif
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_512_1023_CNT_EPN_DNS_UNMAPPED_512_1023_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_512_1023_CNT_EPN_DNS_UNMAPPED_512_1023_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_512_1023_CNT_EPN_DNS_UNMAPPED_512_1023_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_1024_2047_CNT_EPN_DNS_UNMAPPED_1024_2047
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_1024_2047_CNT_EPN_DNS_UNMAPPED_1024_2047_FIELD =
{
    "CNT_EPN_DNS_UNMAPPED_1024_2047",
#if RU_INCLUDE_DESC
    "",
    "Number of downstream unmapped 1024 to 2074-byte packets received."
    "This counter will clear when read and saturates at the max value.",
#endif
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_1024_2047_CNT_EPN_DNS_UNMAPPED_1024_2047_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_1024_2047_CNT_EPN_DNS_UNMAPPED_1024_2047_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_1024_2047_CNT_EPN_DNS_UNMAPPED_1024_2047_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_2048_4095_CNT_EPN_DNS_UNMAPPED_2048_4095
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_2048_4095_CNT_EPN_DNS_UNMAPPED_2048_4095_FIELD =
{
    "CNT_EPN_DNS_UNMAPPED_2048_4095",
#if RU_INCLUDE_DESC
    "",
    "Number of downstream unmapped 2048 to 4095-byte packets received."
    "This counter will clear when read and saturates at the max value.",
#endif
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_2048_4095_CNT_EPN_DNS_UNMAPPED_2048_4095_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_2048_4095_CNT_EPN_DNS_UNMAPPED_2048_4095_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_2048_4095_CNT_EPN_DNS_UNMAPPED_2048_4095_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_4096_8191_CNT_EPN_DNS_UNMAPPED_4096_8191
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_4096_8191_CNT_EPN_DNS_UNMAPPED_4096_8191_FIELD =
{
    "CNT_EPN_DNS_UNMAPPED_4096_8191",
#if RU_INCLUDE_DESC
    "",
    "Number of downstream unmapped 4096 to 8191-byte packets received."
    "This counter will clear when read and saturates at the max value.",
#endif
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_4096_8191_CNT_EPN_DNS_UNMAPPED_4096_8191_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_4096_8191_CNT_EPN_DNS_UNMAPPED_4096_8191_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_4096_8191_CNT_EPN_DNS_UNMAPPED_4096_8191_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_ABOVE_8191_CNT_EPN_DNS_UNMAPPED_ABOVE_8191
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_ABOVE_8191_CNT_EPN_DNS_UNMAPPED_ABOVE_8191_FIELD =
{
    "CNT_EPN_DNS_UNMAPPED_ABOVE_8191",
#if RU_INCLUDE_DESC
    "",
    "Number of downstream unmapped greater than 8191-byte packets"
    "received."
    "This counter will clear when read and saturates at the max value.",
#endif
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_ABOVE_8191_CNT_EPN_DNS_UNMAPPED_ABOVE_8191_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_ABOVE_8191_CNT_EPN_DNS_UNMAPPED_ABOVE_8191_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_ABOVE_8191_CNT_EPN_DNS_UNMAPPED_ABOVE_8191_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CNT_UPS_BURSTS_CNT_EPN_UPS_BURSTS
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CNT_UPS_BURSTS_CNT_EPN_UPS_BURSTS_FIELD =
{
    "CNT_EPN_UPS_BURSTS",
#if RU_INCLUDE_DESC
    "",
    "Number of upstream bursts transmitted."
    "This counter will clear when read and saturates at the max value.",
#endif
    XXV_EPN_XXV_EPN_CNT_UPS_BURSTS_CNT_EPN_UPS_BURSTS_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CNT_UPS_BURSTS_CNT_EPN_UPS_BURSTS_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CNT_UPS_BURSTS_CNT_EPN_UPS_BURSTS_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CNT_UPS_REPORTS_CNT_EPN_UPS_REPORTS
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CNT_UPS_REPORTS_CNT_EPN_UPS_REPORTS_FIELD =
{
    "CNT_EPN_UPS_REPORTS",
#if RU_INCLUDE_DESC
    "",
    "Number of upstream reports transmitted."
    "This counter will clear when read and saturates at the max value.",
#endif
    XXV_EPN_XXV_EPN_CNT_UPS_REPORTS_CNT_EPN_UPS_REPORTS_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CNT_UPS_REPORTS_CNT_EPN_UPS_REPORTS_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CNT_UPS_REPORTS_CNT_EPN_UPS_REPORTS_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CNT_UPS_OAM_CNT_EPN_UPS_OAM
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CNT_UPS_OAM_CNT_EPN_UPS_OAM_FIELD =
{
    "CNT_EPN_UPS_OAM",
#if RU_INCLUDE_DESC
    "",
    "Number of upstream OAM packets transmitted."
    "This counter will clear when read and saturates at the max value.",
#endif
    XXV_EPN_XXV_EPN_CNT_UPS_OAM_CNT_EPN_UPS_OAM_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CNT_UPS_OAM_CNT_EPN_UPS_OAM_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CNT_UPS_OAM_CNT_EPN_UPS_OAM_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_XXVIF_EVENTS_INT_EPN_XXVIF_EVENTS
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_XXVIF_EVENTS_INT_EPN_XXVIF_EVENTS_FIELD =
{
    "EPN_XXVIF_EVENTS",
#if RU_INCLUDE_DESC
    "",
    "Bit vector indicating which of the 32 possible VRI transaction types"
    "were transferred."
    "If bit-0 is set then transaction type-0 occured."
    "0: This transaction type did not occur."
    "1: This transaction type occurred."
    "W1TC register: Writing 1 will clear the register",
#endif
    XXV_EPN_XXV_EPN_XXVIF_EVENTS_INT_EPN_XXVIF_EVENTS_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_XXVIF_EVENTS_INT_EPN_XXVIF_EVENTS_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_XXVIF_EVENTS_INT_EPN_XXVIF_EVENTS_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_XXVIF_EVENTS_INT_MASK_EPN_XXVIF_EVENTS_INT_MASK
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_XXVIF_EVENTS_INT_MASK_EPN_XXVIF_EVENTS_INT_MASK_FIELD =
{
    "EPN_XXVIF_EVENTS_INT_MASK",
#if RU_INCLUDE_DESC
    "",
    "0: The block interrupt state is not affected by the associated"
    "interrupt bit."
    "1: The block interrupt will be asserted when associated interrupt"
    "bit is set.",
#endif
    XXV_EPN_XXV_EPN_XXVIF_EVENTS_INT_MASK_EPN_XXVIF_EVENTS_INT_MASK_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_XXVIF_EVENTS_INT_MASK_EPN_XXVIF_EVENTS_INT_MASK_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_XXVIF_EVENTS_INT_MASK_EPN_XXVIF_EVENTS_INT_MASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_XXVIF_EPN_EVENTS_INT_XXVIF_EPN_EVENTS
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_XXVIF_EPN_EVENTS_INT_XXVIF_EPN_EVENTS_FIELD =
{
    "XXVIF_EPN_EVENTS",
#if RU_INCLUDE_DESC
    "",
    "Bit vector indicating which of the 32 possible VRI transaction types"
    "were transferred."
    "If bit-0 is set then transaction type-0 occured."
    "0: This transaction type did not occur."
    "1: This transaction type occurred."
    "W1TC register: Writing 1 will clear the register",
#endif
    XXV_EPN_XXV_XXVIF_EPN_EVENTS_INT_XXVIF_EPN_EVENTS_FIELD_MASK,
    0,
    XXV_EPN_XXV_XXVIF_EPN_EVENTS_INT_XXVIF_EPN_EVENTS_FIELD_WIDTH,
    XXV_EPN_XXV_XXVIF_EPN_EVENTS_INT_XXVIF_EPN_EVENTS_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_XXVIF_EPN_EVENTS_INT_MASK_XXVIF_EPN_EVENTS_INT_MASK
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_XXVIF_EPN_EVENTS_INT_MASK_XXVIF_EPN_EVENTS_INT_MASK_FIELD =
{
    "XXVIF_EPN_EVENTS_INT_MASK",
#if RU_INCLUDE_DESC
    "",
    "0: The block interrupt state is not affected by the associated"
    "interrupt bit."
    "1: The block interrupt will be asserted when associated interrupt"
    "bit is set.",
#endif
    XXV_EPN_XXV_XXVIF_EPN_EVENTS_INT_MASK_XXVIF_EPN_EVENTS_INT_MASK_FIELD_MASK,
    0,
    XXV_EPN_XXV_XXVIF_EPN_EVENTS_INT_MASK_XXVIF_EPN_EVENTS_INT_MASK_FIELD_WIDTH,
    XXV_EPN_XXV_XXVIF_EPN_EVENTS_INT_MASK_XXVIF_EPN_EVENTS_INT_MASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_DRX_GNT_STATES_INT_RESERVED0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_DRX_GNT_STATES_INT_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XXV_EPN_XXV_DRX_GNT_STATES_INT_RESERVED0_FIELD_MASK,
    0,
    XXV_EPN_XXV_DRX_GNT_STATES_INT_RESERVED0_FIELD_WIDTH,
    XXV_EPN_XXV_DRX_GNT_STATES_INT_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_DRX_GNT_STATES_INT_DRX_GNT_STATES
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_DRX_GNT_STATES_INT_DRX_GNT_STATES_FIELD =
{
    "DRX_GNT_STATES",
#if RU_INCLUDE_DESC
    "",
    "Bit vector indicating which of the 8 possible downstream grant state"
    "machine states occured."
    "If bit-0 is set then state-0 occured."
    "0: This state did not occur."
    "1: This state occurred."
    "W1TC register: Writing 1 will clear the register",
#endif
    XXV_EPN_XXV_DRX_GNT_STATES_INT_DRX_GNT_STATES_FIELD_MASK,
    0,
    XXV_EPN_XXV_DRX_GNT_STATES_INT_DRX_GNT_STATES_FIELD_WIDTH,
    XXV_EPN_XXV_DRX_GNT_STATES_INT_DRX_GNT_STATES_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_DRX_GNT_STATES_INT_MASK_RESERVED0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_DRX_GNT_STATES_INT_MASK_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XXV_EPN_XXV_DRX_GNT_STATES_INT_MASK_RESERVED0_FIELD_MASK,
    0,
    XXV_EPN_XXV_DRX_GNT_STATES_INT_MASK_RESERVED0_FIELD_WIDTH,
    XXV_EPN_XXV_DRX_GNT_STATES_INT_MASK_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_DRX_GNT_STATES_INT_MASK_DRX_GNT_STATES_INT_MASK
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_DRX_GNT_STATES_INT_MASK_DRX_GNT_STATES_INT_MASK_FIELD =
{
    "DRX_GNT_STATES_INT_MASK",
#if RU_INCLUDE_DESC
    "",
    "0: The block interrupt state is not affected by the associated"
    "interrupt bit."
    "1: The block interrupt will be asserted when associated interrupt"
    "bit is set.",
#endif
    XXV_EPN_XXV_DRX_GNT_STATES_INT_MASK_DRX_GNT_STATES_INT_MASK_FIELD_MASK,
    0,
    XXV_EPN_XXV_DRX_GNT_STATES_INT_MASK_DRX_GNT_STATES_INT_MASK_FIELD_WIDTH,
    XXV_EPN_XXV_DRX_GNT_STATES_INT_MASK_DRX_GNT_STATES_INT_MASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_DRX_STATES_INT_RESERVED0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_DRX_STATES_INT_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XXV_EPN_XXV_DRX_STATES_INT_RESERVED0_FIELD_MASK,
    0,
    XXV_EPN_XXV_DRX_STATES_INT_RESERVED0_FIELD_WIDTH,
    XXV_EPN_XXV_DRX_STATES_INT_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_DRX_STATES_INT_DRX_STATES
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_DRX_STATES_INT_DRX_STATES_FIELD =
{
    "DRX_STATES",
#if RU_INCLUDE_DESC
    "",
    "Bit vector indicating which of the 16 possible downstream state"
    "machine states occured."
    "If bit-0 is set then state-0 occured."
    "0: This state did not occur."
    "1: This state occurred."
    "W1TC register: Writing 1 will clear the register",
#endif
    XXV_EPN_XXV_DRX_STATES_INT_DRX_STATES_FIELD_MASK,
    0,
    XXV_EPN_XXV_DRX_STATES_INT_DRX_STATES_FIELD_WIDTH,
    XXV_EPN_XXV_DRX_STATES_INT_DRX_STATES_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_DRX_STATES_INT_MASK_RESERVED0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_DRX_STATES_INT_MASK_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XXV_EPN_XXV_DRX_STATES_INT_MASK_RESERVED0_FIELD_MASK,
    0,
    XXV_EPN_XXV_DRX_STATES_INT_MASK_RESERVED0_FIELD_WIDTH,
    XXV_EPN_XXV_DRX_STATES_INT_MASK_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_DRX_STATES_INT_MASK_DRX_STATES_INT_MASK
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_DRX_STATES_INT_MASK_DRX_STATES_INT_MASK_FIELD =
{
    "DRX_STATES_INT_MASK",
#if RU_INCLUDE_DESC
    "",
    "0: The block interrupt state is not affected by the associated"
    "interrupt bit."
    "1: The block interrupt will be asserted when associated interrupt"
    "bit is set.",
#endif
    XXV_EPN_XXV_DRX_STATES_INT_MASK_DRX_STATES_INT_MASK_FIELD_MASK,
    0,
    XXV_EPN_XXV_DRX_STATES_INT_MASK_DRX_STATES_INT_MASK_FIELD_WIDTH,
    XXV_EPN_XXV_DRX_STATES_INT_MASK_DRX_STATES_INT_MASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_UTX_STATES_INT_UTX_STATES
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_UTX_STATES_INT_UTX_STATES_FIELD =
{
    "UTX_STATES",
#if RU_INCLUDE_DESC
    "",
    "Bit vector indicating which of the 32 possible upstream state"
    "machine states occured."
    "If bit-0 is set then state-0 occured."
    "0: This state did not occur."
    "1: This state occurred."
    "W1TC register: Writing 1 will clear the register",
#endif
    XXV_EPN_XXV_UTX_STATES_INT_UTX_STATES_FIELD_MASK,
    0,
    XXV_EPN_XXV_UTX_STATES_INT_UTX_STATES_FIELD_WIDTH,
    XXV_EPN_XXV_UTX_STATES_INT_UTX_STATES_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_UTX_STATES_INT_MASK_UTX_STATES_INT_MASK
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_UTX_STATES_INT_MASK_UTX_STATES_INT_MASK_FIELD =
{
    "UTX_STATES_INT_MASK",
#if RU_INCLUDE_DESC
    "",
    "0: The block interrupt state is not affected by the associated"
    "interrupt bit."
    "1: The block interrupt will be asserted when associated interrupt"
    "bit is set.",
#endif
    XXV_EPN_XXV_UTX_STATES_INT_MASK_UTX_STATES_INT_MASK_FIELD_MASK,
    0,
    XXV_EPN_XXV_UTX_STATES_INT_MASK_UTX_STATES_INT_MASK_FIELD_WIDTH,
    XXV_EPN_XXV_UTX_STATES_INT_MASK_UTX_STATES_INT_MASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CFG_MPCP_TIME_STAMP_CORRECTIONS_RESERVED0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CFG_MPCP_TIME_STAMP_CORRECTIONS_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XXV_EPN_XXV_EPN_CFG_MPCP_TIME_STAMP_CORRECTIONS_RESERVED0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CFG_MPCP_TIME_STAMP_CORRECTIONS_RESERVED0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CFG_MPCP_TIME_STAMP_CORRECTIONS_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CFG_MPCP_TIME_STAMP_CORRECTIONS_CFG_TS_CORR_DISABLE
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CFG_MPCP_TIME_STAMP_CORRECTIONS_CFG_TS_CORR_DISABLE_FIELD =
{
    "CFG_TS_CORR_DISABLE",
#if RU_INCLUDE_DESC
    "",
    "Set this bit to disable  MPCP time stamp corrections.  When this bit"
    "is set;"
    "no corrections will be sent to the XXVIF.",
#endif
    XXV_EPN_XXV_EPN_CFG_MPCP_TIME_STAMP_CORRECTIONS_CFG_TS_CORR_DISABLE_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CFG_MPCP_TIME_STAMP_CORRECTIONS_CFG_TS_CORR_DISABLE_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CFG_MPCP_TIME_STAMP_CORRECTIONS_CFG_TS_CORR_DISABLE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CFG_MPCP_TIME_STAMP_CORRECTIONS_CFG_INC_TS_CORR_DISABLE
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CFG_MPCP_TIME_STAMP_CORRECTIONS_CFG_INC_TS_CORR_DISABLE_FIELD =
{
    "CFG_INC_TS_CORR_DISABLE",
#if RU_INCLUDE_DESC
    "",
    "Set this bit to disable incremental MPCP time stamp corrections."
    "When this bit is set;"
    "all corrections sent to the XXVIF will be full corrections.",
#endif
    XXV_EPN_XXV_EPN_CFG_MPCP_TIME_STAMP_CORRECTIONS_CFG_INC_TS_CORR_DISABLE_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CFG_MPCP_TIME_STAMP_CORRECTIONS_CFG_INC_TS_CORR_DISABLE_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CFG_MPCP_TIME_STAMP_CORRECTIONS_CFG_INC_TS_CORR_DISABLE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CFG_MPCP_TIME_STAMP_CORRECTIONS_CFG_MAX_TIME_STAMP_DELTA
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CFG_MPCP_TIME_STAMP_CORRECTIONS_CFG_MAX_TIME_STAMP_DELTA_FIELD =
{
    "CFG_MAX_TIME_STAMP_DELTA",
#if RU_INCLUDE_DESC
    "",
    "The maximum allowable local MPCP time stamp offset from the MPCP"
    "value received from the OLT."
    "Any value greater than this value will trigger a full correction to"
    "be sent to the XXVIF.  All other local MPCP time stamp offsets"
    "from the MPCP value received from the OLT will send an incremental"
    "correction to the XXVIF.",
#endif
    XXV_EPN_XXV_EPN_CFG_MPCP_TIME_STAMP_CORRECTIONS_CFG_MAX_TIME_STAMP_DELTA_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CFG_MPCP_TIME_STAMP_CORRECTIONS_CFG_MAX_TIME_STAMP_DELTA_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CFG_MPCP_TIME_STAMP_CORRECTIONS_CFG_MAX_TIME_STAMP_DELTA_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CFG_MPCP_TIME_OFFSET_ALARM_THRESHOLD_RESERVED0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CFG_MPCP_TIME_OFFSET_ALARM_THRESHOLD_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XXV_EPN_XXV_EPN_CFG_MPCP_TIME_OFFSET_ALARM_THRESHOLD_RESERVED0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CFG_MPCP_TIME_OFFSET_ALARM_THRESHOLD_RESERVED0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CFG_MPCP_TIME_OFFSET_ALARM_THRESHOLD_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CFG_MPCP_TIME_OFFSET_ALARM_THRESHOLD_CFG_TIME_STAMP_OFFSET_ALARM_THRESHOLD
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CFG_MPCP_TIME_OFFSET_ALARM_THRESHOLD_CFG_TIME_STAMP_OFFSET_ALARM_THRESHOLD_FIELD =
{
    "CFG_TIME_STAMP_OFFSET_ALARM_THRESHOLD",
#if RU_INCLUDE_DESC
    "",
    "The maximum allowable local MPCP time stamp offset from the MPCP"
    "value received from the OLT."
    "Any value greater than this value will trigger an alarm.  A value of"
    "zero will disable the alarm generation.",
#endif
    XXV_EPN_XXV_EPN_CFG_MPCP_TIME_OFFSET_ALARM_THRESHOLD_CFG_TIME_STAMP_OFFSET_ALARM_THRESHOLD_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CFG_MPCP_TIME_OFFSET_ALARM_THRESHOLD_CFG_TIME_STAMP_OFFSET_ALARM_THRESHOLD_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CFG_MPCP_TIME_OFFSET_ALARM_THRESHOLD_CFG_TIME_STAMP_OFFSET_ALARM_THRESHOLD_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CFG_UPSTREAM_PER_PACKET_OVERHEAD_RESERVED0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CFG_UPSTREAM_PER_PACKET_OVERHEAD_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XXV_EPN_XXV_EPN_CFG_UPSTREAM_PER_PACKET_OVERHEAD_RESERVED0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CFG_UPSTREAM_PER_PACKET_OVERHEAD_RESERVED0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CFG_UPSTREAM_PER_PACKET_OVERHEAD_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CFG_UPSTREAM_PER_PACKET_OVERHEAD_CFG_UPSTREAM_PER_PACKET_OVERHEAD
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CFG_UPSTREAM_PER_PACKET_OVERHEAD_CFG_UPSTREAM_PER_PACKET_OVERHEAD_FIELD =
{
    "CFG_UPSTREAM_PER_PACKET_OVERHEAD",
#if RU_INCLUDE_DESC
    "",
    "How many bytes the ONU will allocate for upstream packet overhead."
    "This register must be set to a value of 16-bytes.  That will provide"
    "2-EQ per packet."
    "This value must match the number of bytes the SW adds to each packet"
    "length when it writes"
    "the report value accumulator increment register.",
#endif
    XXV_EPN_XXV_EPN_CFG_UPSTREAM_PER_PACKET_OVERHEAD_CFG_UPSTREAM_PER_PACKET_OVERHEAD_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CFG_UPSTREAM_PER_PACKET_OVERHEAD_CFG_UPSTREAM_PER_PACKET_OVERHEAD_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CFG_UPSTREAM_PER_PACKET_OVERHEAD_CFG_UPSTREAM_PER_PACKET_OVERHEAD_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CFG_PAUSE_FRAME_PROCESSING_RESERVED0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CFG_PAUSE_FRAME_PROCESSING_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XXV_EPN_XXV_EPN_CFG_PAUSE_FRAME_PROCESSING_RESERVED0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CFG_PAUSE_FRAME_PROCESSING_RESERVED0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CFG_PAUSE_FRAME_PROCESSING_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CFG_PAUSE_FRAME_PROCESSING_CFG_TX_PAUSE_FORCE_ON
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CFG_PAUSE_FRAME_PROCESSING_CFG_TX_PAUSE_FORCE_ON_FIELD =
{
    "CFG_TX_PAUSE_FORCE_ON",
#if RU_INCLUDE_DESC
    "",
    "When set, pause frames are periodically transmitted upstream"
    "at the interval specified in TX_PAUSE_REFRESH_TIMER register.",
#endif
    XXV_EPN_XXV_EPN_CFG_PAUSE_FRAME_PROCESSING_CFG_TX_PAUSE_FORCE_ON_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CFG_PAUSE_FRAME_PROCESSING_CFG_TX_PAUSE_FORCE_ON_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CFG_PAUSE_FRAME_PROCESSING_CFG_TX_PAUSE_FORCE_ON_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CFG_PAUSE_FRAME_PROCESSING_CFG_TX_PAUSE_REFRESH_EN
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CFG_PAUSE_FRAME_PROCESSING_CFG_TX_PAUSE_REFRESH_EN_FIELD =
{
    "CFG_TX_PAUSE_REFRESH_EN",
#if RU_INCLUDE_DESC
    "",
    "When set and the external \"txbkp\" asynchronous input is asserted,"
    "pause frames are periodically"
    "re-generated at the interval specified in TX_PAUSE_REFRESH_TIMER"
    "register.",
#endif
    XXV_EPN_XXV_EPN_CFG_PAUSE_FRAME_PROCESSING_CFG_TX_PAUSE_REFRESH_EN_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CFG_PAUSE_FRAME_PROCESSING_CFG_TX_PAUSE_REFRESH_EN_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CFG_PAUSE_FRAME_PROCESSING_CFG_TX_PAUSE_REFRESH_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CFG_PAUSE_FRAME_PROCESSING_CFG_RX_PASS_PAUSE_EN
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CFG_PAUSE_FRAME_PROCESSING_CFG_RX_PASS_PAUSE_EN_FIELD =
{
    "CFG_RX_PASS_PAUSE_EN",
#if RU_INCLUDE_DESC
    "",
    "When set, pause frames are passed downstream."
    "Otherwise, pause frames are dropped.",
#endif
    XXV_EPN_XXV_EPN_CFG_PAUSE_FRAME_PROCESSING_CFG_RX_PASS_PAUSE_EN_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CFG_PAUSE_FRAME_PROCESSING_CFG_RX_PASS_PAUSE_EN_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CFG_PAUSE_FRAME_PROCESSING_CFG_RX_PASS_PAUSE_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CFG_PAUSE_FRAME_PROCESSING_CFG_RX_PAUSE_EN
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CFG_PAUSE_FRAME_PROCESSING_CFG_RX_PAUSE_EN_FIELD =
{
    "CFG_RX_PAUSE_EN",
#if RU_INCLUDE_DESC
    "",
    "When set, enables the detection of received PAUSE frames"
    "and control of upstream transmission based on current PAUSE state.",
#endif
    XXV_EPN_XXV_EPN_CFG_PAUSE_FRAME_PROCESSING_CFG_RX_PAUSE_EN_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CFG_PAUSE_FRAME_PROCESSING_CFG_RX_PAUSE_EN_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CFG_PAUSE_FRAME_PROCESSING_CFG_RX_PAUSE_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CFG_PAUSE_FRAME_PROCESSING_CFG_TX_PAUSE_EN_EXT
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CFG_PAUSE_FRAME_PROCESSING_CFG_TX_PAUSE_EN_EXT_FIELD =
{
    "CFG_TX_PAUSE_EN_EXT",
#if RU_INCLUDE_DESC
    "",
    "When set, enables the external \"txbkp\" asynchronous input to control"
    "transmission of PAUSE frames.",
#endif
    XXV_EPN_XXV_EPN_CFG_PAUSE_FRAME_PROCESSING_CFG_TX_PAUSE_EN_EXT_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CFG_PAUSE_FRAME_PROCESSING_CFG_TX_PAUSE_EN_EXT_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CFG_PAUSE_FRAME_PROCESSING_CFG_TX_PAUSE_EN_EXT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CFG_TX_PAUSE_TIME_RESERVED0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CFG_TX_PAUSE_TIME_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XXV_EPN_XXV_EPN_CFG_TX_PAUSE_TIME_RESERVED0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CFG_TX_PAUSE_TIME_RESERVED0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CFG_TX_PAUSE_TIME_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CFG_TX_PAUSE_TIME_CFG_TX_PAUSE_TIME
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CFG_TX_PAUSE_TIME_CFG_TX_PAUSE_TIME_FIELD =
{
    "CFG_TX_PAUSE_TIME",
#if RU_INCLUDE_DESC
    "",
    "Pause time value sent in the PAUSE TIME field."
    "(unit is 512 bit times)"
    "Power On Reset default value is 1.342 mS.",
#endif
    XXV_EPN_XXV_EPN_CFG_TX_PAUSE_TIME_CFG_TX_PAUSE_TIME_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CFG_TX_PAUSE_TIME_CFG_TX_PAUSE_TIME_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CFG_TX_PAUSE_TIME_CFG_TX_PAUSE_TIME_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CFG_TX_PAUSE_REFRESH_TIME_RESERVED0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CFG_TX_PAUSE_REFRESH_TIME_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XXV_EPN_XXV_EPN_CFG_TX_PAUSE_REFRESH_TIME_RESERVED0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CFG_TX_PAUSE_REFRESH_TIME_RESERVED0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CFG_TX_PAUSE_REFRESH_TIME_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CFG_TX_PAUSE_REFRESH_TIME_CFG_TX_PAUSE_REFRESH_TIME
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CFG_TX_PAUSE_REFRESH_TIME_CFG_TX_PAUSE_REFRESH_TIME_FIELD =
{
    "CFG_TX_PAUSE_REFRESH_TIME",
#if RU_INCLUDE_DESC
    "",
    "The interval at which PAUSE frames are re-generated,"
    "provided TX_PAUSE_REFRESH_EN is set."
    "(unit is 412 MHz period or 2.4272 nS)"
    "Power On Reset default value is 1.006 mS.",
#endif
    XXV_EPN_XXV_EPN_CFG_TX_PAUSE_REFRESH_TIME_CFG_TX_PAUSE_REFRESH_TIME_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CFG_TX_PAUSE_REFRESH_TIME_CFG_TX_PAUSE_REFRESH_TIME_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CFG_TX_PAUSE_REFRESH_TIME_CFG_TX_PAUSE_REFRESH_TIME_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CFG_PFC_FRAME_PROCESSING_RESERVED0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CFG_PFC_FRAME_PROCESSING_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XXV_EPN_XXV_EPN_CFG_PFC_FRAME_PROCESSING_RESERVED0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CFG_PFC_FRAME_PROCESSING_RESERVED0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CFG_PFC_FRAME_PROCESSING_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CFG_PFC_FRAME_PROCESSING_CFG_RX_PFC_FORCE_XON
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CFG_PFC_FRAME_PROCESSING_CFG_RX_PFC_FORCE_XON_FIELD =
{
    "CFG_RX_PFC_FORCE_XON",
#if RU_INCLUDE_DESC
    "",
    "When set, enables the periodic re-generation of pause frames"
    "based on the interval specified in TX_PAUSE_REFRESH_TIMER.",
#endif
    XXV_EPN_XXV_EPN_CFG_PFC_FRAME_PROCESSING_CFG_RX_PFC_FORCE_XON_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CFG_PFC_FRAME_PROCESSING_CFG_RX_PFC_FORCE_XON_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CFG_PFC_FRAME_PROCESSING_CFG_RX_PFC_FORCE_XON_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CFG_PFC_FRAME_PROCESSING_CFG_TX_PFC_REFRESH_EN
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CFG_PFC_FRAME_PROCESSING_CFG_TX_PFC_REFRESH_EN_FIELD =
{
    "CFG_TX_PFC_REFRESH_EN",
#if RU_INCLUDE_DESC
    "",
    "When set, enables the periodic re-generation of pause frames"
    "based on the interval specified in TX_PAUSE_REFRESH_TIMER.",
#endif
    XXV_EPN_XXV_EPN_CFG_PFC_FRAME_PROCESSING_CFG_TX_PFC_REFRESH_EN_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CFG_PFC_FRAME_PROCESSING_CFG_TX_PFC_REFRESH_EN_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CFG_PFC_FRAME_PROCESSING_CFG_TX_PFC_REFRESH_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CFG_PFC_FRAME_PROCESSING_CFG_RX_PASS_PFC_EN
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CFG_PFC_FRAME_PROCESSING_CFG_RX_PASS_PFC_EN_FIELD =
{
    "CFG_RX_PASS_PFC_EN",
#if RU_INCLUDE_DESC
    "",
    "When set, PFC frames are passed downstream."
    "Otherwise, PFC frames are dropped.",
#endif
    XXV_EPN_XXV_EPN_CFG_PFC_FRAME_PROCESSING_CFG_RX_PASS_PFC_EN_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CFG_PFC_FRAME_PROCESSING_CFG_RX_PASS_PFC_EN_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CFG_PFC_FRAME_PROCESSING_CFG_RX_PASS_PFC_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CFG_PFC_FRAME_PROCESSING_CFG_RX_PFC_EN
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CFG_PFC_FRAME_PROCESSING_CFG_RX_PFC_EN_FIELD =
{
    "CFG_RX_PFC_EN",
#if RU_INCLUDE_DESC
    "",
    "When set, enables the detection of received PPC frames"
    "and generation of COSMAP output.",
#endif
    XXV_EPN_XXV_EPN_CFG_PFC_FRAME_PROCESSING_CFG_RX_PFC_EN_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CFG_PFC_FRAME_PROCESSING_CFG_RX_PFC_EN_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CFG_PFC_FRAME_PROCESSING_CFG_RX_PFC_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CFG_PFC_FRAME_PROCESSING_CFG_TX_PFC_EN
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CFG_PFC_FRAME_PROCESSING_CFG_TX_PFC_EN_FIELD =
{
    "CFG_TX_PFC_EN",
#if RU_INCLUDE_DESC
    "",
    "When set, enables the transmission of PFC frames;"
    "based on the current COSMAP input.",
#endif
    XXV_EPN_XXV_EPN_CFG_PFC_FRAME_PROCESSING_CFG_TX_PFC_EN_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CFG_PFC_FRAME_PROCESSING_CFG_TX_PFC_EN_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CFG_PFC_FRAME_PROCESSING_CFG_TX_PFC_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CFG_TX_PFC_XOFF_TIME_RESERVED0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CFG_TX_PFC_XOFF_TIME_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XXV_EPN_XXV_EPN_CFG_TX_PFC_XOFF_TIME_RESERVED0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CFG_TX_PFC_XOFF_TIME_RESERVED0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CFG_TX_PFC_XOFF_TIME_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CFG_TX_PFC_XOFF_TIME_CFG_TX_PFC_XOFF_TIME
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CFG_TX_PFC_XOFF_TIME_CFG_TX_PFC_XOFF_TIME_FIELD =
{
    "CFG_TX_PFC_XOFF_TIME",
#if RU_INCLUDE_DESC
    "",
    "XOFF time value sent in the PFC frame timer field for input COSMAP"
    "classes in XOFF state."
    "(unit is 512 bit times)"
    "Power On Reset default value is 1.342 mS.",
#endif
    XXV_EPN_XXV_EPN_CFG_TX_PFC_XOFF_TIME_CFG_TX_PFC_XOFF_TIME_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CFG_TX_PFC_XOFF_TIME_CFG_TX_PFC_XOFF_TIME_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CFG_TX_PFC_XOFF_TIME_CFG_TX_PFC_XOFF_TIME_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CFG_TX_PFC_REFRESH_TIME_RESERVED0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CFG_TX_PFC_REFRESH_TIME_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XXV_EPN_XXV_EPN_CFG_TX_PFC_REFRESH_TIME_RESERVED0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CFG_TX_PFC_REFRESH_TIME_RESERVED0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CFG_TX_PFC_REFRESH_TIME_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CFG_TX_PFC_REFRESH_TIME_CFG_TX_PFC_REFRESH_TIME
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CFG_TX_PFC_REFRESH_TIME_CFG_TX_PFC_REFRESH_TIME_FIELD =
{
    "CFG_TX_PFC_REFRESH_TIME",
#if RU_INCLUDE_DESC
    "",
    "The interval at which PAUSE frames are re-generated,"
    "provided TX_PAUSE_REFRESH_EN is set."
    "(unit is 412 MHz period or 2.4272 nS)"
    "Power On Reset default value is 1.006 mS.",
#endif
    XXV_EPN_XXV_EPN_CFG_TX_PFC_REFRESH_TIME_CFG_TX_PFC_REFRESH_TIME_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CFG_TX_PFC_REFRESH_TIME_CFG_TX_PFC_REFRESH_TIME_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CFG_TX_PFC_REFRESH_TIME_CFG_TX_PFC_REFRESH_TIME_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_RX_MAC_CTL_SA_LO_CFG_RX_MAC_CTL_SA_LO
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_RX_MAC_CTL_SA_LO_CFG_RX_MAC_CTL_SA_LO_FIELD =
{
    "CFG_RX_MAC_CTL_SA_LO",
#if RU_INCLUDE_DESC
    "",
    "Unicast Station Address recognized for MAC control packets."
    "Setting this value to the standard broadcast DA of"
    "0x01_80_C2_00_00_01"
    "effectively disables this feature, lower 32 bits..",
#endif
    XXV_EPN_XXV_EPN_RX_MAC_CTL_SA_LO_CFG_RX_MAC_CTL_SA_LO_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_RX_MAC_CTL_SA_LO_CFG_RX_MAC_CTL_SA_LO_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_RX_MAC_CTL_SA_LO_CFG_RX_MAC_CTL_SA_LO_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_RX_MAC_CTL_SA_HI_RESERVED0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_RX_MAC_CTL_SA_HI_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XXV_EPN_XXV_EPN_RX_MAC_CTL_SA_HI_RESERVED0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_RX_MAC_CTL_SA_HI_RESERVED0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_RX_MAC_CTL_SA_HI_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_RX_MAC_CTL_SA_HI_CFG_RX_MAC_CTL_SA_HI
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_RX_MAC_CTL_SA_HI_CFG_RX_MAC_CTL_SA_HI_FIELD =
{
    "CFG_RX_MAC_CTL_SA_HI",
#if RU_INCLUDE_DESC
    "",
    "Unicast Station Address recognized for MAC control packets."
    "Setting this value to the standard broadcast DA of"
    "0x01_80_C2_00_00_01"
    "effectively disables this feature, upper 16-bits..",
#endif
    XXV_EPN_XXV_EPN_RX_MAC_CTL_SA_HI_CFG_RX_MAC_CTL_SA_HI_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_RX_MAC_CTL_SA_HI_CFG_RX_MAC_CTL_SA_HI_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_RX_MAC_CTL_SA_HI_CFG_RX_MAC_CTL_SA_HI_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_PFC_XOFF_INT_RESERVED0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_PFC_XOFF_INT_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XXV_EPN_XXV_EPN_PFC_XOFF_INT_RESERVED0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_PFC_XOFF_INT_RESERVED0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_PFC_XOFF_INT_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_PFC_XOFF_INT_EPN_PFC_XOFF_INT
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_PFC_XOFF_INT_EPN_PFC_XOFF_INT_FIELD =
{
    "EPN_PFC_XOFF_INT",
#if RU_INCLUDE_DESC
    "",
    "ONU's PFC per class XOFF state interrupts"
    "These are active only when PFC mode is enabled."
    "0: This PFC class did not enter the PFC XOFF state. This means the"
    "class stayed in XON state"
    "1: This PFC class entered the PFC state."
    "W1TC register: Writing 1 will clear the register",
#endif
    XXV_EPN_XXV_EPN_PFC_XOFF_INT_EPN_PFC_XOFF_INT_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_PFC_XOFF_INT_EPN_PFC_XOFF_INT_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_PFC_XOFF_INT_EPN_PFC_XOFF_INT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_PFC_XOFF__MASK_RESERVED0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_PFC_XOFF__MASK_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XXV_EPN_XXV_EPN_PFC_XOFF__MASK_RESERVED0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_PFC_XOFF__MASK_RESERVED0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_PFC_XOFF__MASK_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_PFC_XOFF__MASK_EPN_PFC_XOFF_INT_MASK
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_PFC_XOFF__MASK_EPN_PFC_XOFF_INT_MASK_FIELD =
{
    "EPN_PFC_XOFF_INT_MASK",
#if RU_INCLUDE_DESC
    "",
    "0: The block interrupt state is not affected by the associated"
    "interrupt bit."
    "1: The block interrupt will be asserted when associated interrupt"
    "bit is set.",
#endif
    XXV_EPN_XXV_EPN_PFC_XOFF__MASK_EPN_PFC_XOFF_INT_MASK_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_PFC_XOFF__MASK_EPN_PFC_XOFF_INT_MASK_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_PFC_XOFF__MASK_EPN_PFC_XOFF_INT_MASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_FRAG_MIN_PKT_LEN_RESERVED0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_FRAG_MIN_PKT_LEN_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XXV_EPN_XXV_EPN_FRAG_MIN_PKT_LEN_RESERVED0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_FRAG_MIN_PKT_LEN_RESERVED0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_FRAG_MIN_PKT_LEN_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_FRAG_MIN_PKT_LEN_CFG_FRAG_MIN_PKT_LEN
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_FRAG_MIN_PKT_LEN_CFG_FRAG_MIN_PKT_LEN_FIELD =
{
    "CFG_FRAG_MIN_PKT_LEN",
#if RU_INCLUDE_DESC
    "",
    "The minimum packet size that will be fragmented."
    "Units are bytes.",
#endif
    XXV_EPN_XXV_EPN_FRAG_MIN_PKT_LEN_CFG_FRAG_MIN_PKT_LEN_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_FRAG_MIN_PKT_LEN_CFG_FRAG_MIN_PKT_LEN_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_FRAG_MIN_PKT_LEN_CFG_FRAG_MIN_PKT_LEN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_GLID_QUE_EN_0_CFG_GLID_QUE_EN_0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_GLID_QUE_EN_0_CFG_GLID_QUE_EN_0_FIELD =
{
    "CFG_GLID_QUE_EN_0",
#if RU_INCLUDE_DESC
    "",
    "Per ICF queue enable bits."
    "0: The ICF queue associated with the bit is not serviced by"
    "GLIDindex 0 envelope allocations."
    "1: The ICF queue associated with the bit is serviced by GLIDindex 0"
    "envelope allocations.",
#endif
    XXV_EPN_XXV_EPN_GLID_QUE_EN_0_CFG_GLID_QUE_EN_0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_GLID_QUE_EN_0_CFG_GLID_QUE_EN_0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_GLID_QUE_EN_0_CFG_GLID_QUE_EN_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_GLID_QUE_EN_1_CFG_GLID_QUE_EN_1
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_GLID_QUE_EN_1_CFG_GLID_QUE_EN_1_FIELD =
{
    "CFG_GLID_QUE_EN_1",
#if RU_INCLUDE_DESC
    "",
    "Per ICF queue enable bits."
    "0: The ICF queue associated with the bit is not serviced by"
    "GLIDindex 1 envelope allocations."
    "1: The ICF queue associated with the bit is serviced by GLIDindex 1"
    "envelope allocations.",
#endif
    XXV_EPN_XXV_EPN_GLID_QUE_EN_1_CFG_GLID_QUE_EN_1_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_GLID_QUE_EN_1_CFG_GLID_QUE_EN_1_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_GLID_QUE_EN_1_CFG_GLID_QUE_EN_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_GLID_LINK_ID_0_RESERVED0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_GLID_LINK_ID_0_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XXV_EPN_XXV_EPN_GLID_LINK_ID_0_RESERVED0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_GLID_LINK_ID_0_RESERVED0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_GLID_LINK_ID_0_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_GLID_LINK_ID_0_CFG_GLID_LINK_ID_0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_GLID_LINK_ID_0_CFG_GLID_LINK_ID_0_FIELD =
{
    "CFG_GLID_LINK_ID_0",
#if RU_INCLUDE_DESC
    "",
    "GLID 0 LINK ID value.",
#endif
    XXV_EPN_XXV_EPN_GLID_LINK_ID_0_CFG_GLID_LINK_ID_0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_GLID_LINK_ID_0_CFG_GLID_LINK_ID_0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_GLID_LINK_ID_0_CFG_GLID_LINK_ID_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_GLID_LINK_ID_1_RESERVED0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_GLID_LINK_ID_1_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XXV_EPN_XXV_EPN_GLID_LINK_ID_1_RESERVED0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_GLID_LINK_ID_1_RESERVED0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_GLID_LINK_ID_1_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_GLID_LINK_ID_1_CFG_GLID_LINK_ID_1
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_GLID_LINK_ID_1_CFG_GLID_LINK_ID_1_FIELD =
{
    "CFG_GLID_LINK_ID_1",
#if RU_INCLUDE_DESC
    "",
    "GLID 1 LINK ID value.",
#endif
    XXV_EPN_XXV_EPN_GLID_LINK_ID_1_CFG_GLID_LINK_ID_1_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_GLID_LINK_ID_1_CFG_GLID_LINK_ID_1_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_GLID_LINK_ID_1_CFG_GLID_LINK_ID_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_UTX_STATES_HI_INT_UTX_STATES_HI
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_UTX_STATES_HI_INT_UTX_STATES_HI_FIELD =
{
    "UTX_STATES_HI",
#if RU_INCLUDE_DESC
    "",
    "Bit vector indicating which of the 32 possible upstream state"
    "machine states occured."
    "If bit-0 is set then state-0 occured."
    "0: This state did not occur."
    "1: This state occurred."
    "W1TC register: Writing 1 will clear the register",
#endif
    XXV_EPN_XXV_UTX_STATES_HI_INT_UTX_STATES_HI_FIELD_MASK,
    0,
    XXV_EPN_XXV_UTX_STATES_HI_INT_UTX_STATES_HI_FIELD_WIDTH,
    XXV_EPN_XXV_UTX_STATES_HI_INT_UTX_STATES_HI_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_UTX_STATES_INT_HI_MASK_UTX_STATES_HI_INT_MASK
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_UTX_STATES_INT_HI_MASK_UTX_STATES_HI_INT_MASK_FIELD =
{
    "UTX_STATES_HI_INT_MASK",
#if RU_INCLUDE_DESC
    "",
    "0: The block interrupt state is not affected by the associated"
    "interrupt bit."
    "1: The block interrupt will be asserted when associated interrupt"
    "bit is set.",
#endif
    XXV_EPN_XXV_UTX_STATES_INT_HI_MASK_UTX_STATES_HI_INT_MASK_FIELD_MASK,
    0,
    XXV_EPN_XXV_UTX_STATES_INT_HI_MASK_UTX_STATES_HI_INT_MASK_FIELD_WIDTH,
    XXV_EPN_XXV_UTX_STATES_INT_HI_MASK_UTX_STATES_HI_INT_MASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_CALCULATED_SYNC_PATTERN_HASH_DRX_CALC_SYNC_PATTERN_HASH
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_CALCULATED_SYNC_PATTERN_HASH_DRX_CALC_SYNC_PATTERN_HASH_FIELD =
{
    "DRX_CALC_SYNC_PATTERN_HASH",
#if RU_INCLUDE_DESC
    "",
    "The calculated downstream sync pattern hash value.",
#endif
    XXV_EPN_XXV_EPN_CALCULATED_SYNC_PATTERN_HASH_DRX_CALC_SYNC_PATTERN_HASH_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_CALCULATED_SYNC_PATTERN_HASH_DRX_CALC_SYNC_PATTERN_HASH_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_CALCULATED_SYNC_PATTERN_HASH_DRX_CALC_SYNC_PATTERN_HASH_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_SYNC_PATTERN_HASH_CFG_SYNC_PATTERN_HASH
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_SYNC_PATTERN_HASH_CFG_SYNC_PATTERN_HASH_FIELD =
{
    "CFG_SYNC_PATTERN_HASH",
#if RU_INCLUDE_DESC
    "",
    "The SYNC_PATTERN value used to qualify downstream discovery packets.",
#endif
    XXV_EPN_XXV_EPN_SYNC_PATTERN_HASH_CFG_SYNC_PATTERN_HASH_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_SYNC_PATTERN_HASH_CFG_SYNC_PATTERN_HASH_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_SYNC_PATTERN_HASH_CFG_SYNC_PATTERN_HASH_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_DRX_CHANNEL_MAP_RESERVED0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_DRX_CHANNEL_MAP_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XXV_EPN_XXV_EPN_DRX_CHANNEL_MAP_RESERVED0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_DRX_CHANNEL_MAP_RESERVED0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_DRX_CHANNEL_MAP_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_DRX_CHANNEL_MAP_CFG_CHANNEL_MAP
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_DRX_CHANNEL_MAP_CFG_CHANNEL_MAP_FIELD =
{
    "CFG_CHANNEL_MAP",
#if RU_INCLUDE_DESC
    "",
    "The ChannelMap value used to qualify downstream discovery and gate"
    "packets."
    "An all zeros value will always match.  The IEEE802.3ca standard only"
    "defines"
    "bit-0 and bit-1.  So, set one of those bits to match only one of"
    "them."
    "0: Match any ChannelMap value"
    "1: Match Channel-0"
    "2: Match Channel-1"
    "Any other values produce undefined results.",
#endif
    XXV_EPN_XXV_EPN_DRX_CHANNEL_MAP_CFG_CHANNEL_MAP_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_DRX_CHANNEL_MAP_CFG_CHANNEL_MAP_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_DRX_CHANNEL_MAP_CFG_CHANNEL_MAP_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_TX_L2S_QUE_EMPTY_L2SQUEEMPTY
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_TX_L2S_QUE_EMPTY_L2SQUEEMPTY_FIELD =
{
    "L2SQUEEMPTY",
#if RU_INCLUDE_DESC
    "",
    "Each bit in this register contains the status of the respective"
    "queue"
    "0: L2 queue is not empty"
    "1: L2 queue is empty",
#endif
    XXV_EPN_XXV_EPN_TX_L2S_QUE_EMPTY_L2SQUEEMPTY_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_TX_L2S_QUE_EMPTY_L2SQUEEMPTY_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_TX_L2S_QUE_EMPTY_L2SQUEEMPTY_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_TX_L2S_QUE_FULL_L2SQUEFULL
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_TX_L2S_QUE_FULL_L2SQUEFULL_FIELD =
{
    "L2SQUEFULL",
#if RU_INCLUDE_DESC
    "",
    "Each bit in this register contains the status of the respective"
    "queue"
    "0: L2 queue is not full"
    "1: L2 queue is full",
#endif
    XXV_EPN_XXV_EPN_TX_L2S_QUE_FULL_L2SQUEFULL_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_TX_L2S_QUE_FULL_L2SQUEFULL_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_TX_L2S_QUE_FULL_L2SQUEFULL_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_L1_SVA_OVERFLOW_L1SSVAOVERFLOW
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_L1_SVA_OVERFLOW_L1SSVAOVERFLOW_FIELD =
{
    "L1SSVAOVERFLOW",
#if RU_INCLUDE_DESC
    "",
    "Indicates which SVAs have overflowed.  The overflow can only be"
    "corrected by reset.",
#endif
    XXV_EPN_XXV_EPN_L1_SVA_OVERFLOW_L1SSVAOVERFLOW_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_L1_SVA_OVERFLOW_L1SSVAOVERFLOW_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_L1_SVA_OVERFLOW_L1SSVAOVERFLOW_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_L1_UVA_OVERFLOW_L1SUVAOVERFLOW
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_L1_UVA_OVERFLOW_L1SUVAOVERFLOW_FIELD =
{
    "L1SUVAOVERFLOW",
#if RU_INCLUDE_DESC
    "",
    "Indicates which UVAs have overflowed.  The overflow can only be"
    "corrected by reset.",
#endif
    XXV_EPN_XXV_EPN_L1_UVA_OVERFLOW_L1SUVAOVERFLOW_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_L1_UVA_OVERFLOW_L1SUVAOVERFLOW_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_L1_UVA_OVERFLOW_L1SUVAOVERFLOW_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_L1_SVA_BYTES_RESERVED0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_L1_SVA_BYTES_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XXV_EPN_XXV_EPN_L1_SVA_BYTES_RESERVED0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_L1_SVA_BYTES_RESERVED0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_L1_SVA_BYTES_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_L1_SVA_BYTES_L1SSVASIZE
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_L1_SVA_BYTES_L1SSVASIZE_FIELD =
{
    "L1SSVASIZE",
#if RU_INCLUDE_DESC
    "",
    "Signed number of bytes in the selected L1S Shaped Virtual"
    "Accumulator."
    "Bit-29 is the sign bit.  A negative number indicates the Runner/BBH"
    "created a rounding error"
    "Bit-28 can be considered an overflow indication."
    "Bits 27-0 are the actual number of bytes.",
#endif
    XXV_EPN_XXV_EPN_L1_SVA_BYTES_L1SSVASIZE_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_L1_SVA_BYTES_L1SSVASIZE_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_L1_SVA_BYTES_L1SSVASIZE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_L1_UVA_BYTES_RESERVED0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_L1_UVA_BYTES_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XXV_EPN_XXV_EPN_L1_UVA_BYTES_RESERVED0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_L1_UVA_BYTES_RESERVED0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_L1_UVA_BYTES_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_L1_UVA_BYTES_L1SUVASIZE
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_L1_UVA_BYTES_L1SUVASIZE_FIELD =
{
    "L1SUVASIZE",
#if RU_INCLUDE_DESC
    "",
    "Signed number of bytes in the selected L1S Un-shaped Virtual"
    "Accumulator."
    "Bit-29 is the sign bit.  A negative number indicates the Runner/BBH"
    "created a rounding error"
    "Bit-28 can be considered an overflow indication."
    "Bits 27-0 are the actual number of bytes.",
#endif
    XXV_EPN_XXV_EPN_L1_UVA_BYTES_L1SUVASIZE_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_L1_UVA_BYTES_L1SUVASIZE_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_L1_UVA_BYTES_L1SUVASIZE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_TX_L1S_SHP_DQU_EMPTY_L1SDQUQUEEMPTY
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_TX_L1S_SHP_DQU_EMPTY_L1SDQUQUEEMPTY_FIELD =
{
    "L1SDQUQUEEMPTY",
#if RU_INCLUDE_DESC
    "",
    "Each bit in this register contains the status of the respective"
    "queue"
    "0: L1 accumulator is not empty"
    "1: L1 accumulator is empty",
#endif
    XXV_EPN_XXV_EPN_TX_L1S_SHP_DQU_EMPTY_L1SDQUQUEEMPTY_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_TX_L1S_SHP_DQU_EMPTY_L1SDQUQUEEMPTY_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_TX_L1S_SHP_DQU_EMPTY_L1SDQUQUEEMPTY_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_TX_L1S_UNSHAPED_EMPTY_L1SUNSHAPEDQUEEMPTY
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_TX_L1S_UNSHAPED_EMPTY_L1SUNSHAPEDQUEEMPTY_FIELD =
{
    "L1SUNSHAPEDQUEEMPTY",
#if RU_INCLUDE_DESC
    "",
    "Each bit in this register contains the status of the respective"
    "accumulators"
    "0: L1 unshaped accumulator is not empty"
    "1: L1 unshaped accumulator is empty",
#endif
    XXV_EPN_XXV_EPN_TX_L1S_UNSHAPED_EMPTY_L1SUNSHAPEDQUEEMPTY_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_TX_L1S_UNSHAPED_EMPTY_L1SUNSHAPEDQUEEMPTY_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_TX_L1S_UNSHAPED_EMPTY_L1SUNSHAPEDQUEEMPTY_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_TX_L2S_QUE_STOPPED_L2SSTOPPEDQUEUES
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_TX_L2S_QUE_STOPPED_L2SSTOPPEDQUEUES_FIELD =
{
    "L2SSTOPPEDQUEUES",
#if RU_INCLUDE_DESC
    "",
    "Each bit in this register contains the status of the respective"
    "queue"
    "0: L2 queue is not stopped"
    "1: L2 queue is stopped",
#endif
    XXV_EPN_XXV_EPN_TX_L2S_QUE_STOPPED_L2SSTOPPEDQUEUES_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_TX_L2S_QUE_STOPPED_L2SSTOPPEDQUEUES_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_TX_L2S_QUE_STOPPED_L2SSTOPPEDQUEUES_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_DEBUG_L2S_PTR_SEL_RESERVED0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_DEBUG_L2S_PTR_SEL_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XXV_EPN_XXV_EPN_DEBUG_L2S_PTR_SEL_RESERVED0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_DEBUG_L2S_PTR_SEL_RESERVED0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_DEBUG_L2S_PTR_SEL_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_DEBUG_L2S_PTR_SEL_CFGL2SDEBUGPTRSEL
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_DEBUG_L2S_PTR_SEL_CFGL2SDEBUGPTRSEL_FIELD =
{
    "CFGL2SDEBUGPTRSEL",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XXV_EPN_XXV_EPN_DEBUG_L2S_PTR_SEL_CFGL2SDEBUGPTRSEL_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_DEBUG_L2S_PTR_SEL_CFGL2SDEBUGPTRSEL_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_DEBUG_L2S_PTR_SEL_CFGL2SDEBUGPTRSEL_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_DEBUG_L2S_PTR_SEL_RESERVED1
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_DEBUG_L2S_PTR_SEL_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XXV_EPN_XXV_EPN_DEBUG_L2S_PTR_SEL_RESERVED1_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_DEBUG_L2S_PTR_SEL_RESERVED1_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_DEBUG_L2S_PTR_SEL_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_DEBUG_L2S_PTR_SEL_L2SDEBUGPTRSTATE
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_DEBUG_L2S_PTR_SEL_L2SDEBUGPTRSTATE_FIELD =
{
    "L2SDEBUGPTRSTATE",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XXV_EPN_XXV_EPN_DEBUG_L2S_PTR_SEL_L2SDEBUGPTRSTATE_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_DEBUG_L2S_PTR_SEL_L2SDEBUGPTRSTATE_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_DEBUG_L2S_PTR_SEL_L2SDEBUGPTRSTATE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_BBH_STATUS_FIFO_OVERFLOW_UTXBBHSTATUSFIFOOVERFLOW
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_BBH_STATUS_FIFO_OVERFLOW_UTXBBHSTATUSFIFOOVERFLOW_FIELD =
{
    "UTXBBHSTATUSFIFOOVERFLOW",
#if RU_INCLUDE_DESC
    "",
    "Indicates which BBH queue status interface event FIFOs have"
    "overflowed. The overflow can only be corrected by reset.",
#endif
    XXV_EPN_XXV_EPN_BBH_STATUS_FIFO_OVERFLOW_UTXBBHSTATUSFIFOOVERFLOW_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_BBH_STATUS_FIFO_OVERFLOW_UTXBBHSTATUSFIFOOVERFLOW_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_BBH_STATUS_FIFO_OVERFLOW_UTXBBHSTATUSFIFOOVERFLOW_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_RESET_L1_ACCUMULATOR_CFGL1SCLRACUM
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_RESET_L1_ACCUMULATOR_CFGL1SCLRACUM_FIELD =
{
    "CFGL1SCLRACUM",
#if RU_INCLUDE_DESC
    "",
    "Set the respective bit(s) to reset L1 accumulator(s).",
#endif
    XXV_EPN_XXV_EPN_RESET_L1_ACCUMULATOR_CFGL1SCLRACUM_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_RESET_L1_ACCUMULATOR_CFGL1SCLRACUM_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_RESET_L1_ACCUMULATOR_CFGL1SCLRACUM_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_L1_ACCUMULATOR_SEL_RESERVED0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_L1_ACCUMULATOR_SEL_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XXV_EPN_XXV_EPN_L1_ACCUMULATOR_SEL_RESERVED0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_L1_ACCUMULATOR_SEL_RESERVED0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_L1_ACCUMULATOR_SEL_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_L1_ACCUMULATOR_SEL_CFGL1SUVASIZESEL
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_L1_ACCUMULATOR_SEL_CFGL1SUVASIZESEL_FIELD =
{
    "CFGL1SUVASIZESEL",
#if RU_INCLUDE_DESC
    "",
    "Selects which L1S Un-shaped Virtual Accumulator size will be"
    "reported.",
#endif
    XXV_EPN_XXV_EPN_L1_ACCUMULATOR_SEL_CFGL1SUVASIZESEL_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_L1_ACCUMULATOR_SEL_CFGL1SUVASIZESEL_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_L1_ACCUMULATOR_SEL_CFGL1SUVASIZESEL_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_L1_ACCUMULATOR_SEL_CFGL1SSVASIZESEL
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_L1_ACCUMULATOR_SEL_CFGL1SSVASIZESEL_FIELD =
{
    "CFGL1SSVASIZESEL",
#if RU_INCLUDE_DESC
    "",
    "Selects which L1S Shaped Virtual Accumulator size will be reported.",
#endif
    XXV_EPN_XXV_EPN_L1_ACCUMULATOR_SEL_CFGL1SSVASIZESEL_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_L1_ACCUMULATOR_SEL_CFGL1SSVASIZESEL_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_L1_ACCUMULATOR_SEL_CFGL1SSVASIZESEL_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_L2S_FLUSH_CONFIG_CFGFLUSHL2SEN
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_L2S_FLUSH_CONFIG_CFGFLUSHL2SEN_FIELD =
{
    "CFGFLUSHL2SEN",
#if RU_INCLUDE_DESC
    "",
    "Enables the selected L2 queue to be flushed.  This configuration bit"
    "must be forced low and \"flushL2sDone\" must be read back as low;"
    "before, \"cfgFlushL2sSel\" is written."
    "0: L2 queue flush is disabled"
    "1: L2 queue flush is enabled",
#endif
    XXV_EPN_XXV_EPN_L2S_FLUSH_CONFIG_CFGFLUSHL2SEN_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_L2S_FLUSH_CONFIG_CFGFLUSHL2SEN_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_L2S_FLUSH_CONFIG_CFGFLUSHL2SEN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_L2S_FLUSH_CONFIG_FLUSHL2SDONE
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_L2S_FLUSH_CONFIG_FLUSHL2SDONE_FIELD =
{
    "FLUSHL2SDONE",
#if RU_INCLUDE_DESC
    "",
    "This bit is set when the selected L2 queue has no more packets to"
    "flush. This bit will always be zero when the enable bit is zero.",
#endif
    XXV_EPN_XXV_EPN_L2S_FLUSH_CONFIG_FLUSHL2SDONE_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_L2S_FLUSH_CONFIG_FLUSHL2SDONE_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_L2S_FLUSH_CONFIG_FLUSHL2SDONE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_L2S_FLUSH_CONFIG_RESERVED0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_L2S_FLUSH_CONFIG_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XXV_EPN_XXV_EPN_L2S_FLUSH_CONFIG_RESERVED0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_L2S_FLUSH_CONFIG_RESERVED0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_L2S_FLUSH_CONFIG_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_L2S_FLUSH_CONFIG_CFGFLUSHL2SSEL
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_L2S_FLUSH_CONFIG_CFGFLUSHL2SSEL_FIELD =
{
    "CFGFLUSHL2SSEL",
#if RU_INCLUDE_DESC
    "",
    "Selects the L2 queue that will be flushed when the enable is set."
    "Do not write this register unless both \"flushL2sDone\" and"
    "cfgFlushL2sEn\" are low.",
#endif
    XXV_EPN_XXV_EPN_L2S_FLUSH_CONFIG_CFGFLUSHL2SSEL_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_L2S_FLUSH_CONFIG_CFGFLUSHL2SSEL_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_L2S_FLUSH_CONFIG_CFGFLUSHL2SSEL_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_RESET_L2_RPT_FIFO_CFGL2SCLRQUE
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_RESET_L2_RPT_FIFO_CFGL2SCLRQUE_FIELD =
{
    "CFGL2SCLRQUE",
#if RU_INCLUDE_DESC
    "",
    "Set the respective bit(s) to reset L2 FIFO(s).",
#endif
    XXV_EPN_XXV_EPN_RESET_L2_RPT_FIFO_CFGL2SCLRQUE_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_RESET_L2_RPT_FIFO_CFGL2SCLRQUE_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_RESET_L2_RPT_FIFO_CFGL2SCLRQUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_DATA_PORT_COMMAND_DPORTBUSY
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_DATA_PORT_COMMAND_DPORTBUSY_FIELD =
{
    "DPORTBUSY",
#if RU_INCLUDE_DESC
    "",
    "Indicates access to RAM is in progress."
    "0: Data port is ready to accept a command"
    "1: Data port is busy",
#endif
    XXV_EPN_XXV_EPN_DATA_PORT_COMMAND_DPORTBUSY_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_DATA_PORT_COMMAND_DPORTBUSY_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_DATA_PORT_COMMAND_DPORTBUSY_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_DATA_PORT_COMMAND_RESERVED0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_DATA_PORT_COMMAND_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XXV_EPN_XXV_EPN_DATA_PORT_COMMAND_RESERVED0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_DATA_PORT_COMMAND_RESERVED0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_DATA_PORT_COMMAND_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_DATA_PORT_COMMAND_DPORTSELECT
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_DATA_PORT_COMMAND_DPORTSELECT_FIELD =
{
    "DPORTSELECT",
#if RU_INCLUDE_DESC
    "",
    "Selects RAM to be access"
    "0:   L2 Queue RAM"
    "1-31: Reserved",
#endif
    XXV_EPN_XXV_EPN_DATA_PORT_COMMAND_DPORTSELECT_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_DATA_PORT_COMMAND_DPORTSELECT_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_DATA_PORT_COMMAND_DPORTSELECT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_DATA_PORT_COMMAND_RESERVED1
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_DATA_PORT_COMMAND_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XXV_EPN_XXV_EPN_DATA_PORT_COMMAND_RESERVED1_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_DATA_PORT_COMMAND_RESERVED1_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_DATA_PORT_COMMAND_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_DATA_PORT_COMMAND_DPORTCONTROL
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_DATA_PORT_COMMAND_DPORTCONTROL_FIELD =
{
    "DPORTCONTROL",
#if RU_INCLUDE_DESC
    "",
    "Indicates data port operation"
    "0: Do a RAM read operation"
    "1: Do a RAM write operation",
#endif
    XXV_EPN_XXV_EPN_DATA_PORT_COMMAND_DPORTCONTROL_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_DATA_PORT_COMMAND_DPORTCONTROL_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_DATA_PORT_COMMAND_DPORTCONTROL_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_DATA_PORT_ADDRESS_RESERVED0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_DATA_PORT_ADDRESS_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XXV_EPN_XXV_EPN_DATA_PORT_ADDRESS_RESERVED0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_DATA_PORT_ADDRESS_RESERVED0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_DATA_PORT_ADDRESS_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_DATA_PORT_ADDRESS_DPORTADDR
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_DATA_PORT_ADDRESS_DPORTADDR_FIELD =
{
    "DPORTADDR",
#if RU_INCLUDE_DESC
    "",
    "Address for RAM accesses.",
#endif
    XXV_EPN_XXV_EPN_DATA_PORT_ADDRESS_DPORTADDR_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_DATA_PORT_ADDRESS_DPORTADDR_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_DATA_PORT_ADDRESS_DPORTADDR_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_DATA_PORT_DATA_0_DPORTDATA0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_DATA_PORT_DATA_0_DPORTDATA0_FIELD =
{
    "DPORTDATA0",
#if RU_INCLUDE_DESC
    "",
    "Low-order data dword for data port accesses",
#endif
    XXV_EPN_XXV_EPN_DATA_PORT_DATA_0_DPORTDATA0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_DATA_PORT_DATA_0_DPORTDATA0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_DATA_PORT_DATA_0_DPORTDATA0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_PASS_GATES_CFGPASSMPCP
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_PASS_GATES_CFGPASSMPCP_FIELD =
{
    "CFGPASSMPCP",
#if RU_INCLUDE_DESC
    "",
    "Per LLID, to allow the passing of MPCP to BBH."
    "0 - discard MPCP."
    "1 - pass MPCP.",
#endif
    XXV_EPN_XXV_EPN_PASS_GATES_CFGPASSMPCP_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_PASS_GATES_CFGPASSMPCP_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_PASS_GATES_CFGPASSMPCP_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_FRAG_RESISUAL_SYNC_CFGENFRAGRESIDUALSYNC
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_FRAG_RESISUAL_SYNC_CFGENFRAGRESIDUALSYNC_FIELD =
{
    "CFGENFRAGRESIDUALSYNC",
#if RU_INCLUDE_DESC
    "",
    "Enable the syncing of fragment residue on the BBH prefetch side to"
    "that of the XXVIF side."
    "0 - disable fragment syncing."
    "1 - enable fragment syncing.",
#endif
    XXV_EPN_XXV_EPN_FRAG_RESISUAL_SYNC_CFGENFRAGRESIDUALSYNC_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_FRAG_RESISUAL_SYNC_CFGENFRAGRESIDUALSYNC_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_FRAG_RESISUAL_SYNC_CFGENFRAGRESIDUALSYNC_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_FRAG_RESISUAL_SYNC_RESERVED0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_FRAG_RESISUAL_SYNC_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XXV_EPN_XXV_EPN_FRAG_RESISUAL_SYNC_RESERVED0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_FRAG_RESISUAL_SYNC_RESERVED0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_FRAG_RESISUAL_SYNC_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_FRAG_RESISUAL_SYNC_CFGFRAGRESIDUALSYNCTIME
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_FRAG_RESISUAL_SYNC_CFGFRAGRESIDUALSYNCTIME_FIELD =
{
    "CFGFRAGRESIDUALSYNCTIME",
#if RU_INCLUDE_DESC
    "",
    "Utilized to allow syncing of fragment residue on the BBH prefetch"
    "side to that of the XXVIF side."
    "This value represents the minimum NULL grant for a particular LLID"
    "before syncing is allowed."
    "It is to prevent any race condition if packet is scheduled or in the"
    "middle of transmission."
    "Value has to be greater than the prefetch time, plus time to"
    "transmit 10KBytes jumbo packet.",
#endif
    XXV_EPN_XXV_EPN_FRAG_RESISUAL_SYNC_CFGFRAGRESIDUALSYNCTIME_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_FRAG_RESISUAL_SYNC_CFGFRAGRESIDUALSYNCTIME_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_FRAG_RESISUAL_SYNC_CFGFRAGRESIDUALSYNCTIME_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_SNF_MAX_SIZE_RESERVED0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_SNF_MAX_SIZE_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XXV_EPN_XXV_EPN_SNF_MAX_SIZE_RESERVED0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_SNF_MAX_SIZE_RESERVED0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_SNF_MAX_SIZE_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_SNF_MAX_SIZE_CFGSNFMAXSIZE
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_SNF_MAX_SIZE_CFGSNFMAXSIZE_FIELD =
{
    "CFGSNFMAXSIZE",
#if RU_INCLUDE_DESC
    "",
    "Defined the maximum size of store-and-forward FIFOs, in unit of"
    "bytes.",
#endif
    XXV_EPN_XXV_EPN_SNF_MAX_SIZE_CFGSNFMAXSIZE_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_SNF_MAX_SIZE_CFGSNFMAXSIZE_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_SNF_MAX_SIZE_CFGSNFMAXSIZE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_DNS_CONFIG_LLID_RESERVED0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_DNS_CONFIG_LLID_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XXV_EPN_XXV_EPN_DNS_CONFIG_LLID_RESERVED0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_DNS_CONFIG_LLID_RESERVED0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_DNS_CONFIG_LLID_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_DNS_CONFIG_LLID_CFG_DNS_GRANT_EN_0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_DNS_CONFIG_LLID_CFG_DNS_GRANT_EN_0_FIELD =
{
    "CFG_DNS_GRANT_EN_0",
#if RU_INCLUDE_DESC
    "",
    "Enables processing of grants for downstream LLIDindex 0."
    "Remember; the XXVIF downstream LLID look-up RAM maps downstream LLID"
    "values to downstream LLIDindex values."
    "When this bit is set the downstream GATE messages are sent to the"
    "downstream GATE message processor."
    "0: Drop downstream LLIDindex 0 GATE messages."
    "1: Process LLIDindex 0 GATE messages by sending them to the"
    "downstream GATE message processor.",
#endif
    XXV_EPN_XXV_EPN_DNS_CONFIG_LLID_CFG_DNS_GRANT_EN_0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_DNS_CONFIG_LLID_CFG_DNS_GRANT_EN_0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_DNS_CONFIG_LLID_CFG_DNS_GRANT_EN_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_DNS_CONFIG_LLID_CFG_DNS_FCS_CHECK_DISABLE_0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_DNS_CONFIG_LLID_CFG_DNS_FCS_CHECK_DISABLE_0_FIELD =
{
    "CFG_DNS_FCS_CHECK_DISABLE_0",
#if RU_INCLUDE_DESC
    "",
    "Disables the downstream FCS checking for LLIDindex 0."
    "0: Drop downstream LLIDindex 0 packets that fail their FCS check."
    "1: Forward downstream LLIDindex 0 packets that fail their FCS check.",
#endif
    XXV_EPN_XXV_EPN_DNS_CONFIG_LLID_CFG_DNS_FCS_CHECK_DISABLE_0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_DNS_CONFIG_LLID_CFG_DNS_FCS_CHECK_DISABLE_0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_DNS_CONFIG_LLID_CFG_DNS_FCS_CHECK_DISABLE_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_DNS_LLID_VALUE_RESERVED0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_DNS_LLID_VALUE_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XXV_EPN_XXV_EPN_DNS_LLID_VALUE_RESERVED0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_DNS_LLID_VALUE_RESERVED0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_DNS_LLID_VALUE_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_DNS_LLID_VALUE_CFG_DNS_LLID_VALUE_0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_DNS_LLID_VALUE_CFG_DNS_LLID_VALUE_0_FIELD =
{
    "CFG_DNS_LLID_VALUE_0",
#if RU_INCLUDE_DESC
    "",
    "Upstream ICF0 LLID match value.  Each GATE message mapped by the"
    "XXVIF downstream look-up"
    "is passed to the GATE message processor.  The GATE message processor"
    "uses this LLID value"
    "to identify which of the 7 Envelope Allocations to assign to"
    "upstream ICF0."
    "A value of 0 is not allowed(default). \",",
#endif
    XXV_EPN_XXV_EPN_DNS_LLID_VALUE_CFG_DNS_LLID_VALUE_0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_DNS_LLID_VALUE_CFG_DNS_LLID_VALUE_0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_DNS_LLID_VALUE_CFG_DNS_LLID_VALUE_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_UPS_CONFIG_LLID_RESERVED0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_UPS_CONFIG_LLID_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XXV_EPN_XXV_EPN_UPS_CONFIG_LLID_RESERVED0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_UPS_CONFIG_LLID_RESERVED0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_UPS_CONFIG_LLID_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_UPS_CONFIG_LLID_CFG_UPS_AES_MODE_0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_UPS_CONFIG_LLID_CFG_UPS_AES_MODE_0_FIELD =
{
    "CFG_UPS_AES_MODE_0",
#if RU_INCLUDE_DESC
    "",
    "Selects upstream 802.1AE encryption mode for ICF0."
    "0: Implicit SCI upstream 802.1AE encryption increases per-packet"
    "overhead by 24-bytes."
    "1: Explicit SCI upstream 802.1AE encryption increases per-packet"
    "overhead by 32-bytes.",
#endif
    XXV_EPN_XXV_EPN_UPS_CONFIG_LLID_CFG_UPS_AES_MODE_0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_UPS_CONFIG_LLID_CFG_UPS_AES_MODE_0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_UPS_CONFIG_LLID_CFG_UPS_AES_MODE_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_UPS_CONFIG_LLID_CFG_UPS_AES_EN_0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_UPS_CONFIG_LLID_CFG_UPS_AES_EN_0_FIELD =
{
    "CFG_UPS_AES_EN_0",
#if RU_INCLUDE_DESC
    "",
    "Enables upstream 802.1AE encryption for ICF0."
    "0: Disable upstream 802.1AE encryption for ICF0."
    "1: Enable upstream 802.1AE encryption for ICF0.",
#endif
    XXV_EPN_XXV_EPN_UPS_CONFIG_LLID_CFG_UPS_AES_EN_0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_UPS_CONFIG_LLID_CFG_UPS_AES_EN_0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_UPS_CONFIG_LLID_CFG_UPS_AES_EN_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_UPS_CONFIG_LLID_CFG_UPS_ICF_EN_0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_UPS_CONFIG_LLID_CFG_UPS_ICF_EN_0_FIELD =
{
    "CFG_UPS_ICF_EN_0",
#if RU_INCLUDE_DESC
    "",
    "Enables upstream ICF->IWF->PFB data path for ICF0."
    "0: Disable upstream ICF->IWF->PFB data path for ICF0."
    "1: Enable upstream ICF->IWF->PFB data path for ICF0.",
#endif
    XXV_EPN_XXV_EPN_UPS_CONFIG_LLID_CFG_UPS_ICF_EN_0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_UPS_CONFIG_LLID_CFG_UPS_ICF_EN_0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_UPS_CONFIG_LLID_CFG_UPS_ICF_EN_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_UPS_INTERRUPT_RESERVED0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_UPS_INTERRUPT_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XXV_EPN_XXV_EPN_UPS_INTERRUPT_RESERVED0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_UPS_INTERRUPT_RESERVED0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_UPS_INTERRUPT_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_UPS_INTERRUPT_UPS_SNF_QUEUE_NOT_EMPTY_0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_UPS_INTERRUPT_UPS_SNF_QUEUE_NOT_EMPTY_0_FIELD =
{
    "UPS_SNF_QUEUE_NOT_EMPTY_0",
#if RU_INCLUDE_DESC
    "",
    "The upstream Store aNd Forward queue was non-empty."
    "0: SNF queue0 is empty."
    "1: SNF queue0 was not-empty."
    "W1TC register: Writing 1 will clear the register",
#endif
    XXV_EPN_XXV_EPN_UPS_INTERRUPT_UPS_SNF_QUEUE_NOT_EMPTY_0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_UPS_INTERRUPT_UPS_SNF_QUEUE_NOT_EMPTY_0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_UPS_INTERRUPT_UPS_SNF_QUEUE_NOT_EMPTY_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_UPS_INTERRUPT_UPS_SNF_QUEUE_EMPTY_0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_UPS_INTERRUPT_UPS_SNF_QUEUE_EMPTY_0_FIELD =
{
    "UPS_SNF_QUEUE_EMPTY_0",
#if RU_INCLUDE_DESC
    "",
    "The upstream Store aNd Forward queue was empty."
    "0: SNF queue0 is not-empty."
    "1: SNF queue0 was empty."
    "W1TC register: Writing 1 will clear the register",
#endif
    XXV_EPN_XXV_EPN_UPS_INTERRUPT_UPS_SNF_QUEUE_EMPTY_0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_UPS_INTERRUPT_UPS_SNF_QUEUE_EMPTY_0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_UPS_INTERRUPT_UPS_SNF_QUEUE_EMPTY_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_UPS_INTERRUPT_CHRONO_GNT_OUT_OF_ORDER_0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_UPS_INTERRUPT_CHRONO_GNT_OUT_OF_ORDER_0_FIELD =
{
    "CHRONO_GNT_OUT_OF_ORDER_0",
#if RU_INCLUDE_DESC
    "",
    "The upstream grant was dropped because it's grant start time is"
    "earlier that the previous grant."
    "0: No drop."
    "1: Upstream grant dropped."
    "W1TC register: Writing 1 will clear the register",
#endif
    XXV_EPN_XXV_EPN_UPS_INTERRUPT_CHRONO_GNT_OUT_OF_ORDER_0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_UPS_INTERRUPT_CHRONO_GNT_OUT_OF_ORDER_0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_UPS_INTERRUPT_CHRONO_GNT_OUT_OF_ORDER_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_UPS_INTERRUPT_CHRONO_GNT_TOO_FAR_ABORT_0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_UPS_INTERRUPT_CHRONO_GNT_TOO_FAR_ABORT_0_FIELD =
{
    "CHRONO_GNT_TOO_FAR_ABORT_0",
#if RU_INCLUDE_DESC
    "",
    "The upstream grant was dropped because it's grant start time was too"
    "far into the future."
    "0: No drop."
    "1: Upstream grant dropped."
    "W1TC register: Writing 1 will clear the register",
#endif
    XXV_EPN_XXV_EPN_UPS_INTERRUPT_CHRONO_GNT_TOO_FAR_ABORT_0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_UPS_INTERRUPT_CHRONO_GNT_TOO_FAR_ABORT_0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_UPS_INTERRUPT_CHRONO_GNT_TOO_FAR_ABORT_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_UPS_INTERRUPT_CHRONO_GNT_TIME_OUT_0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_UPS_INTERRUPT_CHRONO_GNT_TIME_OUT_0_FIELD =
{
    "CHRONO_GNT_TIME_OUT_0",
#if RU_INCLUDE_DESC
    "",
    "The upstream grant was dropped because there was not enough time to"
    "process it."
    "0: No drop."
    "1: Upstream grant dropped."
    "W1TC register: Writing 1 will clear the register",
#endif
    XXV_EPN_XXV_EPN_UPS_INTERRUPT_CHRONO_GNT_TIME_OUT_0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_UPS_INTERRUPT_CHRONO_GNT_TIME_OUT_0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_UPS_INTERRUPT_CHRONO_GNT_TIME_OUT_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_UPS_INTERRUPT_CHRONO_GNT_FULL_ABORT_0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_UPS_INTERRUPT_CHRONO_GNT_FULL_ABORT_0_FIELD =
{
    "CHRONO_GNT_FULL_ABORT_0",
#if RU_INCLUDE_DESC
    "",
    "The upstream grant was dropped because the chronolgical grant FIFO"
    "was full."
    "0: No drop."
    "1: Upstream grant was dropped."
    "W1TC register: Writing 1 will clear the register",
#endif
    XXV_EPN_XXV_EPN_UPS_INTERRUPT_CHRONO_GNT_FULL_ABORT_0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_UPS_INTERRUPT_CHRONO_GNT_FULL_ABORT_0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_UPS_INTERRUPT_CHRONO_GNT_FULL_ABORT_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_UPS_INTERRUPT_GNT_MISSED_SLOT_0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_UPS_INTERRUPT_GNT_MISSED_SLOT_0_FIELD =
{
    "GNT_MISSED_SLOT_0",
#if RU_INCLUDE_DESC
    "",
    "The upstream grant was dropped because it missed it's slot. This"
    "indicates the OLT is not operating"
    "properly.  Either the ONU and OLT burst provisioning doesn't match"
    "or the OLT is generating overlapping"
    "bursts.  Reference \"cfg_gnt_min_gnt_start_margin\" and"
    "cfg_gnt_gnt_start_margin\" register descriptions."
    "0: No drop."
    "1: Upstream grant missed it's slot."
    "W1TC register: Writing 1 will clear the register",
#endif
    XXV_EPN_XXV_EPN_UPS_INTERRUPT_GNT_MISSED_SLOT_0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_UPS_INTERRUPT_GNT_MISSED_SLOT_0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_UPS_INTERRUPT_GNT_MISSED_SLOT_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_UPS_INTERRUPT_MASK_RESERVED0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_UPS_INTERRUPT_MASK_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XXV_EPN_XXV_EPN_UPS_INTERRUPT_MASK_RESERVED0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_UPS_INTERRUPT_MASK_RESERVED0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_UPS_INTERRUPT_MASK_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_UPS_INTERRUPT_MASK_UPS_SNF_QUEUE_NOT_EMPTY_MASK_0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_UPS_INTERRUPT_MASK_UPS_SNF_QUEUE_NOT_EMPTY_MASK_0_FIELD =
{
    "UPS_SNF_QUEUE_NOT_EMPTY_MASK_0",
#if RU_INCLUDE_DESC
    "",
    "0: The block interrupt state is not affected by the associated"
    "interrupt bit."
    "1: The block interrupt will be asserted when associated interrupt"
    "bit is set.",
#endif
    XXV_EPN_XXV_EPN_UPS_INTERRUPT_MASK_UPS_SNF_QUEUE_NOT_EMPTY_MASK_0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_UPS_INTERRUPT_MASK_UPS_SNF_QUEUE_NOT_EMPTY_MASK_0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_UPS_INTERRUPT_MASK_UPS_SNF_QUEUE_NOT_EMPTY_MASK_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_UPS_INTERRUPT_MASK_UPS_SNF_QUEUE_EMPTY_MASK_0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_UPS_INTERRUPT_MASK_UPS_SNF_QUEUE_EMPTY_MASK_0_FIELD =
{
    "UPS_SNF_QUEUE_EMPTY_MASK_0",
#if RU_INCLUDE_DESC
    "",
    "0: The block interrupt state is not affected by the associated"
    "interrupt bit."
    "1: The block interrupt will be asserted when associated interrupt"
    "bit is set.",
#endif
    XXV_EPN_XXV_EPN_UPS_INTERRUPT_MASK_UPS_SNF_QUEUE_EMPTY_MASK_0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_UPS_INTERRUPT_MASK_UPS_SNF_QUEUE_EMPTY_MASK_0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_UPS_INTERRUPT_MASK_UPS_SNF_QUEUE_EMPTY_MASK_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_UPS_INTERRUPT_MASK_CHRONO_GNT_OUT_OF_ORDER_INT_MASK_0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_UPS_INTERRUPT_MASK_CHRONO_GNT_OUT_OF_ORDER_INT_MASK_0_FIELD =
{
    "CHRONO_GNT_OUT_OF_ORDER_INT_MASK_0",
#if RU_INCLUDE_DESC
    "",
    "0: The block interrupt state is not affected by the associated"
    "interrupt bit."
    "1: The block interrupt will be asserted when associated interrupt"
    "bit is set.",
#endif
    XXV_EPN_XXV_EPN_UPS_INTERRUPT_MASK_CHRONO_GNT_OUT_OF_ORDER_INT_MASK_0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_UPS_INTERRUPT_MASK_CHRONO_GNT_OUT_OF_ORDER_INT_MASK_0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_UPS_INTERRUPT_MASK_CHRONO_GNT_OUT_OF_ORDER_INT_MASK_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_UPS_INTERRUPT_MASK_CHRONO_GNT_TOO_FAR_ABORT_INT_MASK_0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_UPS_INTERRUPT_MASK_CHRONO_GNT_TOO_FAR_ABORT_INT_MASK_0_FIELD =
{
    "CHRONO_GNT_TOO_FAR_ABORT_INT_MASK_0",
#if RU_INCLUDE_DESC
    "",
    "0: The block interrupt state is not affected by the associated"
    "interrupt bit."
    "1: The block interrupt will be asserted when associated interrupt"
    "bit is set.",
#endif
    XXV_EPN_XXV_EPN_UPS_INTERRUPT_MASK_CHRONO_GNT_TOO_FAR_ABORT_INT_MASK_0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_UPS_INTERRUPT_MASK_CHRONO_GNT_TOO_FAR_ABORT_INT_MASK_0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_UPS_INTERRUPT_MASK_CHRONO_GNT_TOO_FAR_ABORT_INT_MASK_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_UPS_INTERRUPT_MASK_CHRONO_GNT_TIME_OUT_INT_MASK_0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_UPS_INTERRUPT_MASK_CHRONO_GNT_TIME_OUT_INT_MASK_0_FIELD =
{
    "CHRONO_GNT_TIME_OUT_INT_MASK_0",
#if RU_INCLUDE_DESC
    "",
    "0: The block interrupt state is not affected by the associated"
    "interrupt bit."
    "1: The block interrupt will be asserted when associated interrupt"
    "bit is set.",
#endif
    XXV_EPN_XXV_EPN_UPS_INTERRUPT_MASK_CHRONO_GNT_TIME_OUT_INT_MASK_0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_UPS_INTERRUPT_MASK_CHRONO_GNT_TIME_OUT_INT_MASK_0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_UPS_INTERRUPT_MASK_CHRONO_GNT_TIME_OUT_INT_MASK_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_UPS_INTERRUPT_MASK_CHRONO_GNT_FULL_ABORT_INT_MASK_0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_UPS_INTERRUPT_MASK_CHRONO_GNT_FULL_ABORT_INT_MASK_0_FIELD =
{
    "CHRONO_GNT_FULL_ABORT_INT_MASK_0",
#if RU_INCLUDE_DESC
    "",
    "0: The block interrupt state is not affected by the associated"
    "interrupt bit."
    "1: The block interrupt will be asserted when associated interrupt"
    "bit is set.",
#endif
    XXV_EPN_XXV_EPN_UPS_INTERRUPT_MASK_CHRONO_GNT_FULL_ABORT_INT_MASK_0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_UPS_INTERRUPT_MASK_CHRONO_GNT_FULL_ABORT_INT_MASK_0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_UPS_INTERRUPT_MASK_CHRONO_GNT_FULL_ABORT_INT_MASK_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_UPS_INTERRUPT_MASK_GNT_MISSED_SLOT_INT_MASK_0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_UPS_INTERRUPT_MASK_GNT_MISSED_SLOT_INT_MASK_0_FIELD =
{
    "GNT_MISSED_SLOT_INT_MASK_0",
#if RU_INCLUDE_DESC
    "",
    "0: The block interrupt state is not affected by the associated"
    "interrupt bit."
    "1: The block interrupt will be asserted when associated interrupt"
    "bit is set.",
#endif
    XXV_EPN_XXV_EPN_UPS_INTERRUPT_MASK_GNT_MISSED_SLOT_INT_MASK_0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_UPS_INTERRUPT_MASK_GNT_MISSED_SLOT_INT_MASK_0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_UPS_INTERRUPT_MASK_GNT_MISSED_SLOT_INT_MASK_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_DNS_FRAME_RX_INDEX_CNT_EPN_DNS_FRAME_RX_INDEX_0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_DNS_FRAME_RX_INDEX_CNT_EPN_DNS_FRAME_RX_INDEX_0_FIELD =
{
    "CNT_EPN_DNS_FRAME_RX_INDEX_0",
#if RU_INCLUDE_DESC
    "",
    "Downstream LLIDindex 0 frames received.",
#endif
    XXV_EPN_XXV_EPN_DNS_FRAME_RX_INDEX_CNT_EPN_DNS_FRAME_RX_INDEX_0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_DNS_FRAME_RX_INDEX_CNT_EPN_DNS_FRAME_RX_INDEX_0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_DNS_FRAME_RX_INDEX_CNT_EPN_DNS_FRAME_RX_INDEX_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_DNS_FCS_ERROR_INDEX_CNT_EPN_DNS_FCS_ERRORS_INDEX_0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_DNS_FCS_ERROR_INDEX_CNT_EPN_DNS_FCS_ERRORS_INDEX_0_FIELD =
{
    "CNT_EPN_DNS_FCS_ERRORS_INDEX_0",
#if RU_INCLUDE_DESC
    "",
    "Downstream LLIDindex 0 FCS errors received.",
#endif
    XXV_EPN_XXV_EPN_DNS_FCS_ERROR_INDEX_CNT_EPN_DNS_FCS_ERRORS_INDEX_0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_DNS_FCS_ERROR_INDEX_CNT_EPN_DNS_FCS_ERRORS_INDEX_0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_DNS_FCS_ERROR_INDEX_CNT_EPN_DNS_FCS_ERRORS_INDEX_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_DNS_GATES_INDEX_CNT_EPN_DNS_GATES_INDEX_0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_DNS_GATES_INDEX_CNT_EPN_DNS_GATES_INDEX_0_FIELD =
{
    "CNT_EPN_DNS_GATES_INDEX_0",
#if RU_INCLUDE_DESC
    "",
    "Downstream LLIDindex 0 gates received.",
#endif
    XXV_EPN_XXV_EPN_DNS_GATES_INDEX_CNT_EPN_DNS_GATES_INDEX_0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_DNS_GATES_INDEX_CNT_EPN_DNS_GATES_INDEX_0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_DNS_GATES_INDEX_CNT_EPN_DNS_GATES_INDEX_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_DNS_OVERSIZE_INDEX_CNT_EPN_DNS_OVERSIZE_INDEX_0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_DNS_OVERSIZE_INDEX_CNT_EPN_DNS_OVERSIZE_INDEX_0_FIELD =
{
    "CNT_EPN_DNS_OVERSIZE_INDEX_0",
#if RU_INCLUDE_DESC
    "",
    "Downstream LLIDindex 0 oversize packets received.",
#endif
    XXV_EPN_XXV_EPN_DNS_OVERSIZE_INDEX_CNT_EPN_DNS_OVERSIZE_INDEX_0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_DNS_OVERSIZE_INDEX_CNT_EPN_DNS_OVERSIZE_INDEX_0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_DNS_OVERSIZE_INDEX_CNT_EPN_DNS_OVERSIZE_INDEX_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_DNS_OAM_INDEX_CNT_EPN_DNS_OAM_INDEX_0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_DNS_OAM_INDEX_CNT_EPN_DNS_OAM_INDEX_0_FIELD =
{
    "CNT_EPN_DNS_OAM_INDEX_0",
#if RU_INCLUDE_DESC
    "",
    "Downstream LLIDindex 0 OAM packets received.",
#endif
    XXV_EPN_XXV_EPN_DNS_OAM_INDEX_CNT_EPN_DNS_OAM_INDEX_0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_DNS_OAM_INDEX_CNT_EPN_DNS_OAM_INDEX_0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_DNS_OAM_INDEX_CNT_EPN_DNS_OAM_INDEX_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_DNS_RUNTS_INDEX_CNT_EPN_DNS_RUNTS_INDEX_0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_DNS_RUNTS_INDEX_CNT_EPN_DNS_RUNTS_INDEX_0_FIELD =
{
    "CNT_EPN_DNS_RUNTS_INDEX_0",
#if RU_INCLUDE_DESC
    "",
    "Downstream LLIDindex 0 runt packets received.",
#endif
    XXV_EPN_XXV_EPN_DNS_RUNTS_INDEX_CNT_EPN_DNS_RUNTS_INDEX_0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_DNS_RUNTS_INDEX_CNT_EPN_DNS_RUNTS_INDEX_0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_DNS_RUNTS_INDEX_CNT_EPN_DNS_RUNTS_INDEX_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_DNS_PKT_64_INDEX_CNT_EPN_DNS_PKT_64_INDEX_0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_DNS_PKT_64_INDEX_CNT_EPN_DNS_PKT_64_INDEX_0_FIELD =
{
    "CNT_EPN_DNS_PKT_64_INDEX_0",
#if RU_INCLUDE_DESC
    "",
    "Downstream LLIDindex 0 64-byte packets received.",
#endif
    XXV_EPN_XXV_EPN_DNS_PKT_64_INDEX_CNT_EPN_DNS_PKT_64_INDEX_0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_DNS_PKT_64_INDEX_CNT_EPN_DNS_PKT_64_INDEX_0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_DNS_PKT_64_INDEX_CNT_EPN_DNS_PKT_64_INDEX_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_DNS_PKT_65_127_INDEX_CNT_EPN_DNS_PKT_65_127_INDEX_0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_DNS_PKT_65_127_INDEX_CNT_EPN_DNS_PKT_65_127_INDEX_0_FIELD =
{
    "CNT_EPN_DNS_PKT_65_127_INDEX_0",
#if RU_INCLUDE_DESC
    "",
    "Downstream LLIDindex 0 65 to 127-byte packets received.",
#endif
    XXV_EPN_XXV_EPN_DNS_PKT_65_127_INDEX_CNT_EPN_DNS_PKT_65_127_INDEX_0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_DNS_PKT_65_127_INDEX_CNT_EPN_DNS_PKT_65_127_INDEX_0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_DNS_PKT_65_127_INDEX_CNT_EPN_DNS_PKT_65_127_INDEX_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_DNS_PKT_256_511_INDEX_CNT_EPN_DNS_PKT_256_511_INDEX_0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_DNS_PKT_256_511_INDEX_CNT_EPN_DNS_PKT_256_511_INDEX_0_FIELD =
{
    "CNT_EPN_DNS_PKT_256_511_INDEX_0",
#if RU_INCLUDE_DESC
    "",
    "Downstream LLIDindex 0 256 to 511-byte packets received.",
#endif
    XXV_EPN_XXV_EPN_DNS_PKT_256_511_INDEX_CNT_EPN_DNS_PKT_256_511_INDEX_0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_DNS_PKT_256_511_INDEX_CNT_EPN_DNS_PKT_256_511_INDEX_0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_DNS_PKT_256_511_INDEX_CNT_EPN_DNS_PKT_256_511_INDEX_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_DNS_PKT_512_1023_INDEX_CNT_EPN_DNS_PKT_512_1023_INDEX_0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_DNS_PKT_512_1023_INDEX_CNT_EPN_DNS_PKT_512_1023_INDEX_0_FIELD =
{
    "CNT_EPN_DNS_PKT_512_1023_INDEX_0",
#if RU_INCLUDE_DESC
    "",
    "Downstream LLIDindex 0 512 to 1023-byte packets received.",
#endif
    XXV_EPN_XXV_EPN_DNS_PKT_512_1023_INDEX_CNT_EPN_DNS_PKT_512_1023_INDEX_0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_DNS_PKT_512_1023_INDEX_CNT_EPN_DNS_PKT_512_1023_INDEX_0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_DNS_PKT_512_1023_INDEX_CNT_EPN_DNS_PKT_512_1023_INDEX_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_DNS_PKT_1024_2047_INDEX_CNT_EPN_DNS_PKT_1024_2047_INDEX_0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_DNS_PKT_1024_2047_INDEX_CNT_EPN_DNS_PKT_1024_2047_INDEX_0_FIELD =
{
    "CNT_EPN_DNS_PKT_1024_2047_INDEX_0",
#if RU_INCLUDE_DESC
    "",
    "Downstream LLIDindex 0 1024 to 2047-byte packets received.",
#endif
    XXV_EPN_XXV_EPN_DNS_PKT_1024_2047_INDEX_CNT_EPN_DNS_PKT_1024_2047_INDEX_0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_DNS_PKT_1024_2047_INDEX_CNT_EPN_DNS_PKT_1024_2047_INDEX_0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_DNS_PKT_1024_2047_INDEX_CNT_EPN_DNS_PKT_1024_2047_INDEX_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_DNS_PKT_2048_4095_INDEX_CNT_EPN_DNS_PKT_2048_4095_INDEX_0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_DNS_PKT_2048_4095_INDEX_CNT_EPN_DNS_PKT_2048_4095_INDEX_0_FIELD =
{
    "CNT_EPN_DNS_PKT_2048_4095_INDEX_0",
#if RU_INCLUDE_DESC
    "",
    "Downstream LLIDindex 0 2048 to 4095-byte packets received.",
#endif
    XXV_EPN_XXV_EPN_DNS_PKT_2048_4095_INDEX_CNT_EPN_DNS_PKT_2048_4095_INDEX_0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_DNS_PKT_2048_4095_INDEX_CNT_EPN_DNS_PKT_2048_4095_INDEX_0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_DNS_PKT_2048_4095_INDEX_CNT_EPN_DNS_PKT_2048_4095_INDEX_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_DNS_PKT_4096_8191_INDEX_CNT_EPN_DNS_PKT_4096_8191_INDEX_0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_DNS_PKT_4096_8191_INDEX_CNT_EPN_DNS_PKT_4096_8191_INDEX_0_FIELD =
{
    "CNT_EPN_DNS_PKT_4096_8191_INDEX_0",
#if RU_INCLUDE_DESC
    "",
    "Downstream LLIDindex 0 4096 to 8191-byte packets received.",
#endif
    XXV_EPN_XXV_EPN_DNS_PKT_4096_8191_INDEX_CNT_EPN_DNS_PKT_4096_8191_INDEX_0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_DNS_PKT_4096_8191_INDEX_CNT_EPN_DNS_PKT_4096_8191_INDEX_0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_DNS_PKT_4096_8191_INDEX_CNT_EPN_DNS_PKT_4096_8191_INDEX_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_DNS_PKT_ABOVE_8191_INDEX_CNT_EPN_DNS_PKT_ABOVE_8191_INDEX_0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_DNS_PKT_ABOVE_8191_INDEX_CNT_EPN_DNS_PKT_ABOVE_8191_INDEX_0_FIELD =
{
    "CNT_EPN_DNS_PKT_ABOVE_8191_INDEX_0",
#if RU_INCLUDE_DESC
    "",
    "Downstream LLIDindex 0 above 8191-byte packets received.",
#endif
    XXV_EPN_XXV_EPN_DNS_PKT_ABOVE_8191_INDEX_CNT_EPN_DNS_PKT_ABOVE_8191_INDEX_0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_DNS_PKT_ABOVE_8191_INDEX_CNT_EPN_DNS_PKT_ABOVE_8191_INDEX_0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_DNS_PKT_ABOVE_8191_INDEX_CNT_EPN_DNS_PKT_ABOVE_8191_INDEX_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_UPS_BROADCAST_INDEX_CNT_EPN_UPS_BROADCAST_INDEX_0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_UPS_BROADCAST_INDEX_CNT_EPN_UPS_BROADCAST_INDEX_0_FIELD =
{
    "CNT_EPN_UPS_BROADCAST_INDEX_0",
#if RU_INCLUDE_DESC
    "",
    "Upstream LLIDindex 0 broadcast packets transmitted.",
#endif
    XXV_EPN_XXV_EPN_UPS_BROADCAST_INDEX_CNT_EPN_UPS_BROADCAST_INDEX_0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_UPS_BROADCAST_INDEX_CNT_EPN_UPS_BROADCAST_INDEX_0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_UPS_BROADCAST_INDEX_CNT_EPN_UPS_BROADCAST_INDEX_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_UPS_MULTICAST_INDEX_CNT_EPN_UPS_MULTICAST_INDEX_0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_UPS_MULTICAST_INDEX_CNT_EPN_UPS_MULTICAST_INDEX_0_FIELD =
{
    "CNT_EPN_UPS_MULTICAST_INDEX_0",
#if RU_INCLUDE_DESC
    "",
    "Upstream LLIDindex 0 multicast packets transmitted.",
#endif
    XXV_EPN_XXV_EPN_UPS_MULTICAST_INDEX_CNT_EPN_UPS_MULTICAST_INDEX_0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_UPS_MULTICAST_INDEX_CNT_EPN_UPS_MULTICAST_INDEX_0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_UPS_MULTICAST_INDEX_CNT_EPN_UPS_MULTICAST_INDEX_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_UPS_ENVELOPE_INDEX_CNT_EPN_UPS_ENVELOPES_INDEX_0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_UPS_ENVELOPE_INDEX_CNT_EPN_UPS_ENVELOPES_INDEX_0_FIELD =
{
    "CNT_EPN_UPS_ENVELOPES_INDEX_0",
#if RU_INCLUDE_DESC
    "",
    "Upstream LLIDindex 0 envelopes transmitted.",
#endif
    XXV_EPN_XXV_EPN_UPS_ENVELOPE_INDEX_CNT_EPN_UPS_ENVELOPES_INDEX_0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_UPS_ENVELOPE_INDEX_CNT_EPN_UPS_ENVELOPES_INDEX_0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_UPS_ENVELOPE_INDEX_CNT_EPN_UPS_ENVELOPES_INDEX_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_UPS_PACKETS_INDEX_CNT_EPN_UPS_PACKETS_INDEX_0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_UPS_PACKETS_INDEX_CNT_EPN_UPS_PACKETS_INDEX_0_FIELD =
{
    "CNT_EPN_UPS_PACKETS_INDEX_0",
#if RU_INCLUDE_DESC
    "",
    "Upstream LLIDindex 0 packets transmitted.",
#endif
    XXV_EPN_XXV_EPN_UPS_PACKETS_INDEX_CNT_EPN_UPS_PACKETS_INDEX_0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_UPS_PACKETS_INDEX_CNT_EPN_UPS_PACKETS_INDEX_0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_UPS_PACKETS_INDEX_CNT_EPN_UPS_PACKETS_INDEX_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_UPS_PKT_64_INDEX_CNT_EPN_UPS_PKT_64_INDEX_0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_UPS_PKT_64_INDEX_CNT_EPN_UPS_PKT_64_INDEX_0_FIELD =
{
    "CNT_EPN_UPS_PKT_64_INDEX_0",
#if RU_INCLUDE_DESC
    "",
    "Upstream LLIDindex 0 64-byte packets transmitted.",
#endif
    XXV_EPN_XXV_EPN_UPS_PKT_64_INDEX_CNT_EPN_UPS_PKT_64_INDEX_0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_UPS_PKT_64_INDEX_CNT_EPN_UPS_PKT_64_INDEX_0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_UPS_PKT_64_INDEX_CNT_EPN_UPS_PKT_64_INDEX_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_UPS_PKT_65_127_INDEX_CNT_EPN_UPS_PKT_65_127_INDEX_0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_UPS_PKT_65_127_INDEX_CNT_EPN_UPS_PKT_65_127_INDEX_0_FIELD =
{
    "CNT_EPN_UPS_PKT_65_127_INDEX_0",
#if RU_INCLUDE_DESC
    "",
    "Upstream LLIDindex 0 65 to 127-byte packets transmitted.",
#endif
    XXV_EPN_XXV_EPN_UPS_PKT_65_127_INDEX_CNT_EPN_UPS_PKT_65_127_INDEX_0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_UPS_PKT_65_127_INDEX_CNT_EPN_UPS_PKT_65_127_INDEX_0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_UPS_PKT_65_127_INDEX_CNT_EPN_UPS_PKT_65_127_INDEX_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_UPS_PKT_128_255_INDEX_CNT_EPN_UPS_PKT_128_255_INDEX_0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_UPS_PKT_128_255_INDEX_CNT_EPN_UPS_PKT_128_255_INDEX_0_FIELD =
{
    "CNT_EPN_UPS_PKT_128_255_INDEX_0",
#if RU_INCLUDE_DESC
    "",
    "Upstream LLIDindex 0 128 to 255-byte packets transmitted.",
#endif
    XXV_EPN_XXV_EPN_UPS_PKT_128_255_INDEX_CNT_EPN_UPS_PKT_128_255_INDEX_0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_UPS_PKT_128_255_INDEX_CNT_EPN_UPS_PKT_128_255_INDEX_0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_UPS_PKT_128_255_INDEX_CNT_EPN_UPS_PKT_128_255_INDEX_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_UPS_PKT_256_511_INDEX_CNT_EPN_UPS_PKT_256_511_INDEX_0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_UPS_PKT_256_511_INDEX_CNT_EPN_UPS_PKT_256_511_INDEX_0_FIELD =
{
    "CNT_EPN_UPS_PKT_256_511_INDEX_0",
#if RU_INCLUDE_DESC
    "",
    "Upstream LLIDindex 0 256 to 511-byte packets transmitted.",
#endif
    XXV_EPN_XXV_EPN_UPS_PKT_256_511_INDEX_CNT_EPN_UPS_PKT_256_511_INDEX_0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_UPS_PKT_256_511_INDEX_CNT_EPN_UPS_PKT_256_511_INDEX_0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_UPS_PKT_256_511_INDEX_CNT_EPN_UPS_PKT_256_511_INDEX_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_UPS_PKT_512_1023_INDEX_CNT_EPN_UPS_PKT_512_1023_INDEX_0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_UPS_PKT_512_1023_INDEX_CNT_EPN_UPS_PKT_512_1023_INDEX_0_FIELD =
{
    "CNT_EPN_UPS_PKT_512_1023_INDEX_0",
#if RU_INCLUDE_DESC
    "",
    "Upstream LLIDindex 0 512 to 1023-byte packets transmitted.",
#endif
    XXV_EPN_XXV_EPN_UPS_PKT_512_1023_INDEX_CNT_EPN_UPS_PKT_512_1023_INDEX_0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_UPS_PKT_512_1023_INDEX_CNT_EPN_UPS_PKT_512_1023_INDEX_0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_UPS_PKT_512_1023_INDEX_CNT_EPN_UPS_PKT_512_1023_INDEX_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_UPS_PKT_1024_2047_INDEX_CNT_EPN_UPS_PKT_1024_2047_INDEX_0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_UPS_PKT_1024_2047_INDEX_CNT_EPN_UPS_PKT_1024_2047_INDEX_0_FIELD =
{
    "CNT_EPN_UPS_PKT_1024_2047_INDEX_0",
#if RU_INCLUDE_DESC
    "",
    "Upstream LLIDindex 0 1024 to 2047-byte packets transmitted.",
#endif
    XXV_EPN_XXV_EPN_UPS_PKT_1024_2047_INDEX_CNT_EPN_UPS_PKT_1024_2047_INDEX_0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_UPS_PKT_1024_2047_INDEX_CNT_EPN_UPS_PKT_1024_2047_INDEX_0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_UPS_PKT_1024_2047_INDEX_CNT_EPN_UPS_PKT_1024_2047_INDEX_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_UPS_PKT_2048_4095_INDEX_CNT_EPN_UPS_PKT_2048_4095_INDEX_0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_UPS_PKT_2048_4095_INDEX_CNT_EPN_UPS_PKT_2048_4095_INDEX_0_FIELD =
{
    "CNT_EPN_UPS_PKT_2048_4095_INDEX_0",
#if RU_INCLUDE_DESC
    "",
    "Upstream LLIDindex 0 2048 to 4095-byte packets transmitted.",
#endif
    XXV_EPN_XXV_EPN_UPS_PKT_2048_4095_INDEX_CNT_EPN_UPS_PKT_2048_4095_INDEX_0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_UPS_PKT_2048_4095_INDEX_CNT_EPN_UPS_PKT_2048_4095_INDEX_0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_UPS_PKT_2048_4095_INDEX_CNT_EPN_UPS_PKT_2048_4095_INDEX_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_UPS_PKT_4096_8191_INDEX_CNT_EPN_UPS_PKT_4096_8191_INDEX_0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_UPS_PKT_4096_8191_INDEX_CNT_EPN_UPS_PKT_4096_8191_INDEX_0_FIELD =
{
    "CNT_EPN_UPS_PKT_4096_8191_INDEX_0",
#if RU_INCLUDE_DESC
    "",
    "Upstream LLIDindex 0 4096 to 8191-byte packets transmitted.",
#endif
    XXV_EPN_XXV_EPN_UPS_PKT_4096_8191_INDEX_CNT_EPN_UPS_PKT_4096_8191_INDEX_0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_UPS_PKT_4096_8191_INDEX_CNT_EPN_UPS_PKT_4096_8191_INDEX_0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_UPS_PKT_4096_8191_INDEX_CNT_EPN_UPS_PKT_4096_8191_INDEX_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_UPS_PKT_ABOVE_8191_INDEX_CNT_EPN_UPS_PKT_ABOVE_8191_INDEX_0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_UPS_PKT_ABOVE_8191_INDEX_CNT_EPN_UPS_PKT_ABOVE_8191_INDEX_0_FIELD =
{
    "CNT_EPN_UPS_PKT_ABOVE_8191_INDEX_0",
#if RU_INCLUDE_DESC
    "",
    "Upstream LLIDindex 0 above 8191-byte packets transmitted.",
#endif
    XXV_EPN_XXV_EPN_UPS_PKT_ABOVE_8191_INDEX_CNT_EPN_UPS_PKT_ABOVE_8191_INDEX_0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_UPS_PKT_ABOVE_8191_INDEX_CNT_EPN_UPS_PKT_ABOVE_8191_INDEX_0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_UPS_PKT_ABOVE_8191_INDEX_CNT_EPN_UPS_PKT_ABOVE_8191_INDEX_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_UPS_GLID_BURST_LIMIT_RESERVED0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_UPS_GLID_BURST_LIMIT_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XXV_EPN_XXV_EPN_UPS_GLID_BURST_LIMIT_RESERVED0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_UPS_GLID_BURST_LIMIT_RESERVED0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_UPS_GLID_BURST_LIMIT_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_UPS_GLID_BURST_LIMIT_CFG_GLID_BURST_LIMIT_0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_UPS_GLID_BURST_LIMIT_CFG_GLID_BURST_LIMIT_0_FIELD =
{
    "CFG_GLID_BURST_LIMIT_0",
#if RU_INCLUDE_DESC
    "",
    "Upstream ICF 0 GLID burst limit weight."
    "0:  ICF is processed in strict priority.  Lowest ICF value has"
    "highest priority."
    "1:  ICF is process in round-robin manner."
    "2+: ICF uses weight to arbitrate available bandwidth.  The weight is"
    "decremented by number of bytes"
    "the ICF is allowed to transmit before going in to deficit.  The"
    "ICF with the highest weight transmits."
    "The weights are increased by the burst limit when all ICFs'"
    "weights are negative or queues are empty.",
#endif
    XXV_EPN_XXV_EPN_UPS_GLID_BURST_LIMIT_CFG_GLID_BURST_LIMIT_0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_UPS_GLID_BURST_LIMIT_CFG_GLID_BURST_LIMIT_0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_UPS_GLID_BURST_LIMIT_CFG_GLID_BURST_LIMIT_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_UPS_L1S_SHP_CONFIG_RESERVED0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_UPS_L1S_SHP_CONFIG_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XXV_EPN_XXV_EPN_UPS_L1S_SHP_CONFIG_RESERVED0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_UPS_L1S_SHP_CONFIG_RESERVED0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_UPS_L1S_SHP_CONFIG_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_UPS_L1S_SHP_CONFIG_CFGSHPRATE0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_UPS_L1S_SHP_CONFIG_CFGSHPRATE0_FIELD =
{
    "CFGSHPRATE0",
#if RU_INCLUDE_DESC
    "",
    "Shaper rate.",
#endif
    XXV_EPN_XXV_EPN_UPS_L1S_SHP_CONFIG_CFGSHPRATE0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_UPS_L1S_SHP_CONFIG_CFGSHPRATE0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_UPS_L1S_SHP_CONFIG_CFGSHPRATE0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_UPS_L1S_SHP_CONFIG_CFGSHPBSTSIZE0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_UPS_L1S_SHP_CONFIG_CFGSHPBSTSIZE0_FIELD =
{
    "CFGSHPBSTSIZE0",
#if RU_INCLUDE_DESC
    "",
    "Shaper maximum burst rate.",
#endif
    XXV_EPN_XXV_EPN_UPS_L1S_SHP_CONFIG_CFGSHPBSTSIZE0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_UPS_L1S_SHP_CONFIG_CFGSHPBSTSIZE0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_UPS_L1S_SHP_CONFIG_CFGSHPBSTSIZE0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_UPS_L1S_SHP_QUE_EN_CFGSHPEN0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_UPS_L1S_SHP_QUE_EN_CFGSHPEN0_FIELD =
{
    "CFGSHPEN0",
#if RU_INCLUDE_DESC
    "",
    "Set the bit(s) corresponding to the queue(s) this shaper should"
    "police.",
#endif
    XXV_EPN_XXV_EPN_UPS_L1S_SHP_QUE_EN_CFGSHPEN0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_UPS_L1S_SHP_QUE_EN_CFGSHPEN0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_UPS_L1S_SHP_QUE_EN_CFGSHPEN0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_UPS_L1S_SHP_QUE_MASK_CFGSHPMASK0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_UPS_L1S_SHP_QUE_MASK_CFGSHPMASK0_FIELD =
{
    "CFGSHPMASK0",
#if RU_INCLUDE_DESC
    "",
    "Each mask bit in this register controls the effect of shaper 8 on"
    "the respective queue"
    "0: Shaper 0 can affect this queue"
    "1: Shaper 0 does not affect this queue",
#endif
    XXV_EPN_XXV_EPN_UPS_L1S_SHP_QUE_MASK_CFGSHPMASK0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_UPS_L1S_SHP_QUE_MASK_CFGSHPMASK0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_UPS_L1S_SHP_QUE_MASK_CFGSHPMASK0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_UPS_L2S_QUE_CONFIG_RESERVED0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_UPS_L2S_QUE_CONFIG_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XXV_EPN_XXV_EPN_UPS_L2S_QUE_CONFIG_RESERVED0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_UPS_L2S_QUE_CONFIG_RESERVED0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_UPS_L2S_QUE_CONFIG_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_UPS_L2S_QUE_CONFIG_CFGL2SQUEEND0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_UPS_L2S_QUE_CONFIG_CFGL2SQUEEND0_FIELD =
{
    "CFGL2SQUEEND0",
#if RU_INCLUDE_DESC
    "",
    "Queue 0 end address.",
#endif
    XXV_EPN_XXV_EPN_UPS_L2S_QUE_CONFIG_CFGL2SQUEEND0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_UPS_L2S_QUE_CONFIG_CFGL2SQUEEND0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_UPS_L2S_QUE_CONFIG_CFGL2SQUEEND0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_UPS_L2S_QUE_CONFIG_RESERVED1
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_UPS_L2S_QUE_CONFIG_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XXV_EPN_XXV_EPN_UPS_L2S_QUE_CONFIG_RESERVED1_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_UPS_L2S_QUE_CONFIG_RESERVED1_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_UPS_L2S_QUE_CONFIG_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_UPS_L2S_QUE_CONFIG_CFGL2SQUESTART0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_UPS_L2S_QUE_CONFIG_CFGL2SQUESTART0_FIELD =
{
    "CFGL2SQUESTART0",
#if RU_INCLUDE_DESC
    "",
    "Queue 0 start address.",
#endif
    XXV_EPN_XXV_EPN_UPS_L2S_QUE_CONFIG_CFGL2SQUESTART0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_UPS_L2S_QUE_CONFIG_CFGL2SQUESTART0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_UPS_L2S_QUE_CONFIG_CFGL2SQUESTART0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_QUEUE_LLID_MAP_RESERVED0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_QUEUE_LLID_MAP_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XXV_EPN_XXV_EPN_QUEUE_LLID_MAP_RESERVED0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_QUEUE_LLID_MAP_RESERVED0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_QUEUE_LLID_MAP_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XXV_EPN_XXV_EPN_QUEUE_LLID_MAP_CFGQUELLIDMAP0
 ******************************************************************************/
const ru_field_rec XXV_EPN_XXV_EPN_QUEUE_LLID_MAP_CFGQUELLIDMAP0_FIELD =
{
    "CFGQUELLIDMAP0",
#if RU_INCLUDE_DESC
    "",
    "Selects the L2 FIFO to which Queue 0 is mapped.",
#endif
    XXV_EPN_XXV_EPN_QUEUE_LLID_MAP_CFGQUELLIDMAP0_FIELD_MASK,
    0,
    XXV_EPN_XXV_EPN_QUEUE_LLID_MAP_CFGQUELLIDMAP0_FIELD_WIDTH,
    XXV_EPN_XXV_EPN_QUEUE_LLID_MAP_CFGQUELLIDMAP0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

#endif /* RU_INCLUDE_FIELD_DB */

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_SPARE
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_SPARE_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_SPARE_CFG_XXV_EPN_SPARE_REGS_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_SPARE_REG = 
{
    "XXV_EPN_SPARE",
#if RU_INCLUDE_DESC
    "XXV_EPN_SPARE Register",
    "XXV Epn Spare read write register.",
#endif
    XXV_EPN_XXV_EPN_SPARE_REG_OFFSET,
    0,
    0,
    302,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_SPARE_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_BLOCK_INT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_BLOCK_INT_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_BLOCK_INT_RESERVED0_FIELD,
    &XXV_EPN_XXV_EPN_BLOCK_INT_INT_BBH_REQ_READY_ERR_FIELD,
    &XXV_EPN_XXV_EPN_BLOCK_INT_INT_BAD_BBH_TX_LLID_FIELD,
    &XXV_EPN_XXV_EPN_BLOCK_INT_INT_BBH_TX_RAM_FULL_FIELD,
    &XXV_EPN_XXV_EPN_BLOCK_INT_INT_BAD_BBH_TX_DATA_SEQ_FIELD,
    &XXV_EPN_XXV_EPN_BLOCK_INT_DNS_IWF_OVER_FLOW_FIELD,
    &XXV_EPN_XXV_EPN_BLOCK_INT_INTDPORTRDY_FIELD,
    &XXV_EPN_XXV_EPN_BLOCK_INT_INTL2SFIFOOVERRUN_FIELD,
    &XXV_EPN_XXV_EPN_BLOCK_INT_INT_NEW_SYNC_PATTERN_HASH_FIELD,
    &XXV_EPN_XXV_EPN_BLOCK_INT_INT_UPSTREAM_PAUSED_FIELD,
    &XXV_EPN_XXV_EPN_BLOCK_INT_INT_PLID_GATE_PROCESSED_FIELD,
    &XXV_EPN_XXV_EPN_BLOCK_INT_INT_MPCP_TIME_OFFSET_ALARM_FIELD,
    &XXV_EPN_XXV_EPN_BLOCK_INT_INT_XIF_DNS_UNDEFINED_TRANSFER_FIELD,
    &XXV_EPN_XXV_EPN_BLOCK_INT_INT_XIF_DNS_ABORT_TRANSFER_FIELD,
    &XXV_EPN_XXV_EPN_BLOCK_INT_INT_CGF_RAM_SEC_FLAG_FIELD,
    &XXV_EPN_XXV_EPN_BLOCK_INT_RESERVED1_FIELD,
    &XXV_EPN_XXV_EPN_BLOCK_INT_DRX_TIME_STAMP_IN_SYNC_FIELD,
    &XXV_EPN_XXV_EPN_BLOCK_INT_DRX_TIME_STAMP_OUT_OF_SYNC_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_BLOCK_INT_REG = 
{
    "XXV_EPN_BLOCK_INT",
#if RU_INCLUDE_DESC
    "XXV_EPN_BLOCK_INT Register",
    "XXV Epn block interrupts.",
#endif
    XXV_EPN_XXV_EPN_BLOCK_INT_REG_OFFSET,
    0,
    0,
    303,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    18,
    XXV_EPN_XXV_EPN_BLOCK_INT_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_BLOCK_INT_MASK
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_BLOCK_INT_MASK_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_BLOCK_INT_MASK_RESERVED0_FIELD,
    &XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INT_BBH_REQ_READY_ERR_MASK_FIELD,
    &XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INT_BAD_BBH_TX_LLID_MASK_FIELD,
    &XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INT_BBH_TX_RAM_FULL_MASK_FIELD,
    &XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INT_BAD_BBH_TX_DATA_SEQ_MASK_FIELD,
    &XXV_EPN_XXV_EPN_BLOCK_INT_MASK_DNS_IWF_OVER_FLOW_MASK_FIELD,
    &XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INTDPORTRDYMASK_FIELD,
    &XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INTL2SFIFOOVERRUNMASK_FIELD,
    &XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INT_NEW_SYNC_PATTERN_HASH_INT_MASK_FIELD,
    &XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INT_UPSTREAM_PAUSED_INT_MASK_FIELD,
    &XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INT_PLID_GATE_PROCESSED_INT_MASK_FIELD,
    &XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INT_MPCP_TIME_OFFSET_ALARM_INT_MASK_FIELD,
    &XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INT_XIF_DNS_UNDEFINED_TRANSFER_INT_MASK_FIELD,
    &XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INT_XIF_DNS_ABORT_TRANSFER_INT_MASK_FIELD,
    &XXV_EPN_XXV_EPN_BLOCK_INT_MASK_INT_CGF_RAM_SEC_FLAG_INT_MASK_FIELD,
    &XXV_EPN_XXV_EPN_BLOCK_INT_MASK_RESERVED1_FIELD,
    &XXV_EPN_XXV_EPN_BLOCK_INT_MASK_DRX_TIME_STAMP_IN_SYNC_MASK_FIELD,
    &XXV_EPN_XXV_EPN_BLOCK_INT_MASK_DRX_TIME_STAMP_OUT_OF_SYNC_MASK_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_BLOCK_INT_MASK_REG = 
{
    "XXV_EPN_BLOCK_INT_MASK",
#if RU_INCLUDE_DESC
    "XXV_EPN_BLOCK_INT_MASK Register",
    "XXV Epn block interrupt mask.",
#endif
    XXV_EPN_XXV_EPN_BLOCK_INT_MASK_REG_OFFSET,
    0,
    0,
    304,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    18,
    XXV_EPN_XXV_EPN_BLOCK_INT_MASK_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_RAM_ECC_INT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_RAM_ECC_INT_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_RAM_ECC_INT_EPN_RAM_ECC_INT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_RAM_ECC_INT_REG = 
{
    "XXV_EPN_RAM_ECC_INT",
#if RU_INCLUDE_DESC
    "XXV_EPN_RAM_ECC_INT Register",
    "XXV Epn RAM ECC interrupts.",
#endif
    XXV_EPN_XXV_EPN_RAM_ECC_INT_REG_OFFSET,
    0,
    0,
    305,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_RAM_ECC_INT_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_RAM_ECC_INT_MASK
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_RAM_ECC_INT_MASK_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_RAM_ECC_INT_MASK_RESERVED0_FIELD,
    &XXV_EPN_XXV_EPN_RAM_ECC_INT_MASK_EPN_RAM_ECC_INT_MASK_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_RAM_ECC_INT_MASK_REG = 
{
    "XXV_EPN_RAM_ECC_INT_MASK",
#if RU_INCLUDE_DESC
    "XXV_EPN_RAM_ECC_INT_MASK Register",
    "XXV Epn RAM ECC interrupt mask.",
#endif
    XXV_EPN_XXV_EPN_RAM_ECC_INT_MASK_REG_OFFSET,
    0,
    0,
    306,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    XXV_EPN_XXV_EPN_RAM_ECC_INT_MASK_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_CONFIG
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_CONFIG_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_CONFIG_RESERVED0_FIELD,
    &XXV_EPN_XXV_EPN_CONFIG_CFGENGNTSCALE_FIELD,
    &XXV_EPN_XXV_EPN_CONFIG_CFGGNTREDUCTION_FIELD,
    &XXV_EPN_XXV_EPN_CONFIG_CFGENGT7QUERPT_FIELD,
    &XXV_EPN_XXV_EPN_CONFIG_CFGENAQMSUP_FIELD,
    &XXV_EPN_XXV_EPN_CONFIG_MODIPGPREAMBLEBYTES_FIELD,
    &XXV_EPN_XXV_EPN_CONFIG_CFGUTXEN_FIELD,
    &XXV_EPN_XXV_EPN_CONFIG_CFG_DNS_IWF_EN_FIELD,
    &XXV_EPN_XXV_EPN_CONFIG_CFG_DNS_IWF_PROMISCUOUS_EN_FIELD,
    &XXV_EPN_XXV_EPN_CONFIG_CFG_EN_TX_FCS_APPEND_FIELD,
    &XXV_EPN_XXV_EPN_CONFIG_RESERVED1_FIELD,
    &XXV_EPN_XXV_EPN_CONFIG_CFG_COEX_CLASS_GEN_FIELD,
    &XXV_EPN_XXV_EPN_CONFIG_CFG_COEX_CLASS_XEN_FIELD,
    &XXV_EPN_XXV_EPN_CONFIG_CFG_MATCH_SYNC_PATTERN_EN_FIELD,
    &XXV_EPN_XXV_EPN_CONFIG_CFG_UPSTREAM_MIN_PACKET_FRAGMENTATION_EN_FIELD,
    &XXV_EPN_XXV_EPN_CONFIG_CFG_UPSTREAM_FRAGMENTATION_OFF_FIELD,
    &XXV_EPN_XXV_EPN_CONFIG_CFG_DV_DISCOVERY_MODE_EN_FIELD,
    &XXV_EPN_XXV_EPN_CONFIG_CFG_DISABLE_LOCAL_MPCP_TIME_CHECK_FIELD,
    &XXV_EPN_XXV_EPN_CONFIG_CFG_DISCOVERY_25G_UPS_EN_FIELD,
    &XXV_EPN_XXV_EPN_CONFIG_CFG_DISCOVERY_10G_UPS_EN_FIELD,
    &XXV_EPN_XXV_EPN_CONFIG_CFG_EN_1588_TS_FIELD,
    &XXV_EPN_XXV_EPN_CONFIG_CFG_EPN_POINT_TO_POINT_ENABLE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_CONFIG_REG = 
{
    "XXV_EPN_CONFIG",
#if RU_INCLUDE_DESC
    "XXV_EPN_CONFIG Register",
    "This register contains the XXV Epn operating mode configuration.",
#endif
    XXV_EPN_XXV_EPN_CONFIG_REG_OFFSET,
    0,
    0,
    307,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    22,
    XXV_EPN_XXV_EPN_CONFIG_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_DNS_CONFIG
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_DNS_CONFIG_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_DNS_CONFIG_RESERVED0_FIELD,
    &XXV_EPN_XXV_EPN_DNS_CONFIG_CFG_DNS_CHRONO_GRANT_FIFO_EN_FIELD,
    &XXV_EPN_XXV_EPN_DNS_CONFIG_CFG_DNS_DROP_UNMAPPED_LLID_FIELD,
    &XXV_EPN_XXV_EPN_DNS_CONFIG_CFG_DNS_DROP_SCB_FIELD,
    &XXV_EPN_XXV_EPN_DNS_CONFIG_CFG_DNS_DISABLE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_DNS_CONFIG_REG = 
{
    "XXV_EPN_DNS_CONFIG",
#if RU_INCLUDE_DESC
    "XXV_EPN_DNS_CONFIG Register",
    "This register contains the XXV Epn downstream configuration.",
#endif
    XXV_EPN_XXV_EPN_DNS_CONFIG_REG_OFFSET,
    0,
    0,
    308,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    5,
    XXV_EPN_XXV_EPN_DNS_CONFIG_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_DNS_MPCP_TIME_OUT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_DNS_MPCP_TIME_OUT_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_DNS_MPCP_TIME_OUT_CFG_DNS_MPCP_TIME_OUT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_DNS_MPCP_TIME_OUT_REG = 
{
    "XXV_EPN_DNS_MPCP_TIME_OUT",
#if RU_INCLUDE_DESC
    "XXV_EPN_DNS_MPCP_TIME_OUT Register",
    "Maximum expected time interval between grants.",
#endif
    XXV_EPN_XXV_EPN_DNS_MPCP_TIME_OUT_REG_OFFSET,
    0,
    0,
    309,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_DNS_MPCP_TIME_OUT_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_UPS_PLID_VALUE
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_UPS_PLID_VALUE_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_UPS_PLID_VALUE_CFG_UPS_PLID_MPCP_UPDATE_EN_FIELD,
    &XXV_EPN_XXV_EPN_UPS_PLID_VALUE_RESERVED0_FIELD,
    &XXV_EPN_XXV_EPN_UPS_PLID_VALUE_CFG_UPS_PLID_VALUE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_UPS_PLID_VALUE_REG = 
{
    "XXV_EPN_UPS_PLID_VALUE",
#if RU_INCLUDE_DESC
    "XXV_EPN_UPS_PLID_VALUE Register",
    "The ONU's PLID value.",
#endif
    XXV_EPN_XXV_EPN_UPS_PLID_VALUE_REG_OFFSET,
    0,
    0,
    310,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    XXV_EPN_XXV_EPN_UPS_PLID_VALUE_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_UPS_MLID_VALUE
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_UPS_MLID_VALUE_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_UPS_MLID_VALUE_CFG_UPS_MLID_MPCP_UPDATE_EN_FIELD,
    &XXV_EPN_XXV_EPN_UPS_MLID_VALUE_RESERVED0_FIELD,
    &XXV_EPN_XXV_EPN_UPS_MLID_VALUE_CFG_UPS_MLID_VALUE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_UPS_MLID_VALUE_REG = 
{
    "XXV_EPN_UPS_MLID_VALUE",
#if RU_INCLUDE_DESC
    "XXV_EPN_UPS_MLID_VALUE Register",
    "The ONU's MLID value.",
#endif
    XXV_EPN_XXV_EPN_UPS_MLID_VALUE_REG_OFFSET,
    0,
    0,
    311,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    XXV_EPN_XXV_EPN_UPS_MLID_VALUE_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_BROADCAST_LLID_VALUE
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_BROADCAST_LLID_VALUE_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_BROADCAST_LLID_VALUE_CFG_BROADCAST_LLID_MPCP_UPDATE_EN_FIELD,
    &XXV_EPN_XXV_EPN_BROADCAST_LLID_VALUE_RESERVED0_FIELD,
    &XXV_EPN_XXV_EPN_BROADCAST_LLID_VALUE_CFG_BROADCAST_LLID_VALUE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_BROADCAST_LLID_VALUE_REG = 
{
    "XXV_EPN_BROADCAST_LLID_VALUE",
#if RU_INCLUDE_DESC
    "XXV_EPN_BROADCAST_LLID_VALUE Register",
    "The ONU's broadcast LLID value.",
#endif
    XXV_EPN_XXV_EPN_BROADCAST_LLID_VALUE_REG_OFFSET,
    0,
    0,
    312,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    XXV_EPN_XXV_EPN_BROADCAST_LLID_VALUE_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_BROADCAST_MLID_VALUE
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_BROADCAST_MLID_VALUE_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_BROADCAST_MLID_VALUE_CFG_BROADCAST_MLID_MPCP_UPDATE_EN_FIELD,
    &XXV_EPN_XXV_EPN_BROADCAST_MLID_VALUE_RESERVED0_FIELD,
    &XXV_EPN_XXV_EPN_BROADCAST_MLID_VALUE_CFG_BROADCAST_MLID_VALUE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_BROADCAST_MLID_VALUE_REG = 
{
    "XXV_EPN_BROADCAST_MLID_VALUE",
#if RU_INCLUDE_DESC
    "XXV_EPN_BROADCAST_MLID_VALUE Register",
    "The ONU's broadcast MLID value.",
#endif
    XXV_EPN_XXV_EPN_BROADCAST_MLID_VALUE_REG_OFFSET,
    0,
    0,
    313,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    XXV_EPN_XXV_EPN_BROADCAST_MLID_VALUE_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_BROADCAST_PLID_VALUE
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_BROADCAST_PLID_VALUE_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_BROADCAST_PLID_VALUE_CFG_BROADCAST_PLID_MPCP_UPDATE_EN_FIELD,
    &XXV_EPN_XXV_EPN_BROADCAST_PLID_VALUE_RESERVED0_FIELD,
    &XXV_EPN_XXV_EPN_BROADCAST_PLID_VALUE_CFG_BROADCAST_PLID_VALUE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_BROADCAST_PLID_VALUE_REG = 
{
    "XXV_EPN_BROADCAST_PLID_VALUE",
#if RU_INCLUDE_DESC
    "XXV_EPN_BROADCAST_PLID_VALUE Register",
    "The ONU's broadcast PLID value.",
#endif
    XXV_EPN_XXV_EPN_BROADCAST_PLID_VALUE_REG_OFFSET,
    0,
    0,
    314,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    XXV_EPN_XXV_EPN_BROADCAST_PLID_VALUE_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_UPS_REPORT_TIME_OUT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_UPS_REPORT_TIME_OUT_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_UPS_REPORT_TIME_OUT_CFG_UPS_REPORT_TIME_OUT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_UPS_REPORT_TIME_OUT_REG = 
{
    "XXV_EPN_UPS_REPORT_TIME_OUT",
#if RU_INCLUDE_DESC
    "XXV_EPN_UPS_REPORT_TIME_OUT Register",
    "Maximum expected time interval between upstream reports.  The OLT is"
    "required to solicit reports and must"
    "grant upstream bandwidth to the ONU's PLID.",
#endif
    XXV_EPN_XXV_EPN_UPS_REPORT_TIME_OUT_REG_OFFSET,
    0,
    0,
    315,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_UPS_REPORT_TIME_OUT_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_GNT_START_MARGIN
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_GNT_START_MARGIN_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_GNT_START_MARGIN_CFG_GNT_GNT_START_MARGIN_2_FIELD,
    &XXV_EPN_XXV_EPN_GNT_START_MARGIN_CFG_GNT_GNT_START_MARGIN_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_GNT_START_MARGIN_REG = 
{
    "XXV_EPN_GNT_START_MARGIN",
#if RU_INCLUDE_DESC
    "XXV_EPN_GNT_START_MARGIN Register",
    "How soon before burst start to begin processing a grant.",
#endif
    XXV_EPN_XXV_EPN_GNT_START_MARGIN_REG_OFFSET,
    0,
    0,
    316,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    XXV_EPN_XXV_EPN_GNT_START_MARGIN_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_MIN_GNT_START_MARGIN
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_MIN_GNT_START_MARGIN_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_MIN_GNT_START_MARGIN_RESERVED0_FIELD,
    &XXV_EPN_XXV_EPN_MIN_GNT_START_MARGIN_CFG_GNT_MIN_GNT_START_MARGIN_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_MIN_GNT_START_MARGIN_REG = 
{
    "XXV_EPN_MIN_GNT_START_MARGIN",
#if RU_INCLUDE_DESC
    "XXV_EPN_MIN_GNT_START_MARGIN Register",
    "How soon before burst start to begin processing a grant.",
#endif
    XXV_EPN_XXV_EPN_MIN_GNT_START_MARGIN_REG_OFFSET,
    0,
    0,
    317,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    XXV_EPN_XXV_EPN_MIN_GNT_START_MARGIN_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_DISCOVERY_OFFSET
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_DISCOVERY_OFFSET_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_DISCOVERY_OFFSET_CFG_DISCOVERY_GRANT_OFFSET_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_DISCOVERY_OFFSET_REG = 
{
    "XXV_EPN_DISCOVERY_OFFSET",
#if RU_INCLUDE_DESC
    "XXV_EPN_DISCOVERY_OFFSET Register",
    "How soon after the discovery grant start transmitting."
    "It is expected the SW will write this value with a generated pseudo"
    "random value.",
#endif
    XXV_EPN_XXV_EPN_DISCOVERY_OFFSET_REG_OFFSET,
    0,
    0,
    318,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_DISCOVERY_OFFSET_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_DISCOVERY_QUEUE
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_DISCOVERY_QUEUE_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_DISCOVERY_QUEUE_RESERVED0_FIELD,
    &XXV_EPN_XXV_EPN_DISCOVERY_QUEUE_CFG_DISCOVERY_QUEUE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_DISCOVERY_QUEUE_REG = 
{
    "XXV_EPN_DISCOVERY_QUEUE",
#if RU_INCLUDE_DESC
    "XXV_EPN_DISCOVERY_QUEUE Register",
    "Which upstream LLIDindex queue the discovery packets will be read from.",
#endif
    XXV_EPN_XXV_EPN_DISCOVERY_QUEUE_REG_OFFSET,
    0,
    0,
    319,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    XXV_EPN_XXV_EPN_DISCOVERY_QUEUE_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_DISCOVERY_SIZE
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_DISCOVERY_SIZE_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_DISCOVERY_SIZE_RESERVED0_FIELD,
    &XXV_EPN_XXV_EPN_DISCOVERY_SIZE_CFG_DISCOVERY_GRANT_SIZE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_DISCOVERY_SIZE_REG = 
{
    "XXV_EPN_DISCOVERY_SIZE",
#if RU_INCLUDE_DESC
    "XXV_EPN_DISCOVERY_SIZE Register",
    "How many EQ the ONU will transmit during the discovery window.",
#endif
    XXV_EPN_XXV_EPN_DISCOVERY_SIZE_REG_OFFSET,
    0,
    0,
    320,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    XXV_EPN_XXV_EPN_DISCOVERY_SIZE_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_DISCOVERY_RSSI_VALUE
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_DISCOVERY_RSSI_VALUE_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_DISCOVERY_RSSI_VALUE_RESERVED0_FIELD,
    &XXV_EPN_XXV_EPN_DISCOVERY_RSSI_VALUE_CFG_DISCOVERY_RSSI_VALUE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_DISCOVERY_RSSI_VALUE_REG = 
{
    "XXV_EPN_DISCOVERY_RSSI_VALUE",
#if RU_INCLUDE_DESC
    "XXV_EPN_DISCOVERY_RSSI_VALUE Register",
    "The RSSI value used to qualify discovery gates."
    "The discovery gate will not be processed if the provisioned RSSI value"
    "is less than the ONU RSSI Min"
    "The discovery gate will not be processed if the provisioned RSSI value"
    "is more than the ONU RSSI Max",
#endif
    XXV_EPN_XXV_EPN_DISCOVERY_RSSI_VALUE_REG_OFFSET,
    0,
    0,
    321,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    XXV_EPN_XXV_EPN_DISCOVERY_RSSI_VALUE_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_PLID_GATE_MPCP_RX_TIME
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_PLID_GATE_MPCP_RX_TIME_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_PLID_GATE_MPCP_RX_TIME_DRX_PLID_GATE_MPCP_RX_TIME_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_PLID_GATE_MPCP_RX_TIME_REG = 
{
    "XXV_EPN_PLID_GATE_MPCP_RX_TIME",
#if RU_INCLUDE_DESC
    "XXV_EPN_PLID_GATE_MPCP_RX_TIME Register",
    "The downstream ONU local MPCP time the PLID gate message arrived at the"
    "ONU.",
#endif
    XXV_EPN_XXV_EPN_PLID_GATE_MPCP_RX_TIME_REG_OFFSET,
    0,
    0,
    322,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_PLID_GATE_MPCP_RX_TIME_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_PLID_GATE_MPCP_CORRECTION
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_PLID_GATE_MPCP_CORRECTION_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_PLID_GATE_MPCP_CORRECTION_DRX_PLID_GATE_MPCP_CORRECTION_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_PLID_GATE_MPCP_CORRECTION_REG = 
{
    "XXV_EPN_PLID_GATE_MPCP_CORRECTION",
#if RU_INCLUDE_DESC
    "XXV_EPN_PLID_GATE_MPCP_CORRECTION Register",
    "The downstream MPCP time correction value sent to XXVIF.",
#endif
    XXV_EPN_XXV_EPN_PLID_GATE_MPCP_CORRECTION_REG_OFFSET,
    0,
    0,
    323,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_PLID_GATE_MPCP_CORRECTION_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_PLID_GATE_MPCP_TIME
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_PLID_GATE_MPCP_TIME_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_PLID_GATE_MPCP_TIME_DRX_PLID_GATE_MPCP_TIME_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_PLID_GATE_MPCP_TIME_REG = 
{
    "XXV_EPN_PLID_GATE_MPCP_TIME",
#if RU_INCLUDE_DESC
    "XXV_EPN_PLID_GATE_MPCP_TIME Register",
    "The downstream MPCP time stamp value recovered from the last valid PLID"
    "gate message.",
#endif
    XXV_EPN_XXV_EPN_PLID_GATE_MPCP_TIME_REG_OFFSET,
    0,
    0,
    324,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_PLID_GATE_MPCP_TIME_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_DN_TS_OFFSET_LO
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_DN_TS_OFFSET_LO_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_DN_TS_OFFSET_LO_CFG_DOWN_TS_OFFSET_LO_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_DN_TS_OFFSET_LO_REG = 
{
    "XXV_EPN_DN_TS_OFFSET_LO",
#if RU_INCLUDE_DESC
    "XXV_EPN_DN_TS_OFFSET_LO Register",
    "IEEE 1588 Downstream timestamp offset, lower 32 bits..",
#endif
    XXV_EPN_XXV_EPN_DN_TS_OFFSET_LO_REG_OFFSET,
    0,
    0,
    325,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_DN_TS_OFFSET_LO_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_DN_TS_OFFSET_HI
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_DN_TS_OFFSET_HI_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_DN_TS_OFFSET_HI_RESERVED0_FIELD,
    &XXV_EPN_XXV_EPN_DN_TS_OFFSET_HI_CFG_DOWN_TS_OFFSET_HI_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_DN_TS_OFFSET_HI_REG = 
{
    "XXV_EPN_DN_TS_OFFSET_HI",
#if RU_INCLUDE_DESC
    "XXV_EPN_DN_TS_OFFSET_HI Register",
    "IEEE 1588 Downstream timestamp offset, upper 16-bits..",
#endif
    XXV_EPN_XXV_EPN_DN_TS_OFFSET_HI_REG_OFFSET,
    0,
    0,
    326,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    XXV_EPN_XXV_EPN_DN_TS_OFFSET_HI_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_DN_1588_TIMESTAMP_LO
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_DN_1588_TIMESTAMP_LO_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_DN_1588_TIMESTAMP_LO_DN_1588_TS_LO_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_DN_1588_TIMESTAMP_LO_REG = 
{
    "XXV_EPN_DN_1588_TIMESTAMP_LO",
#if RU_INCLUDE_DESC
    "XXV_EPN_DN_1588_TIMESTAMP_LO Register",
    "Provides real time indication of IEEE 1588 downstream timestamp.  A"
    "change in value indicates downstream IEEE 1588 traffic.",
#endif
    XXV_EPN_XXV_EPN_DN_1588_TIMESTAMP_LO_REG_OFFSET,
    0,
    0,
    327,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_DN_1588_TIMESTAMP_LO_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_DN_1588_TIMESTAMP_HI
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_DN_1588_TIMESTAMP_HI_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_DN_1588_TIMESTAMP_HI_RESERVED0_FIELD,
    &XXV_EPN_XXV_EPN_DN_1588_TIMESTAMP_HI_DN_1588_TS_HI_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_DN_1588_TIMESTAMP_HI_REG = 
{
    "XXV_EPN_DN_1588_TIMESTAMP_HI",
#if RU_INCLUDE_DESC
    "XXV_EPN_DN_1588_TIMESTAMP_HI Register",
    "Provides real time indication of IEEE 1588 downstream timestamp.  A"
    "change in value indicates downstream IEEE 1588 traffic.",
#endif
    XXV_EPN_XXV_EPN_DN_1588_TIMESTAMP_HI_REG_OFFSET,
    0,
    0,
    328,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    XXV_EPN_XXV_EPN_DN_1588_TIMESTAMP_HI_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_RPT_DA_LO
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_RPT_DA_LO_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_RPT_DA_LO_CFG_EPN_RPT_DA_LO_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_RPT_DA_LO_REG = 
{
    "XXV_EPN_RPT_DA_LO",
#if RU_INCLUDE_DESC
    "XXV_EPN_RPT_DA_LO Register",
    "Lower 32-bits of 48-bit DA inserted into the report MPCPDU.",
#endif
    XXV_EPN_XXV_EPN_RPT_DA_LO_REG_OFFSET,
    0,
    0,
    329,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_RPT_DA_LO_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_RPT_DA_HI
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_RPT_DA_HI_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_RPT_DA_HI_RESERVED0_FIELD,
    &XXV_EPN_XXV_EPN_RPT_DA_HI_CFG_EPN_RPT_DA_HI_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_RPT_DA_HI_REG = 
{
    "XXV_EPN_RPT_DA_HI",
#if RU_INCLUDE_DESC
    "XXV_EPN_RPT_DA_HI Register",
    "Upper 16-bits of 48-bit DA inserted into the report MPCPDU.",
#endif
    XXV_EPN_XXV_EPN_RPT_DA_HI_REG_OFFSET,
    0,
    0,
    330,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    XXV_EPN_XXV_EPN_RPT_DA_HI_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_RPT_SA_LO
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_RPT_SA_LO_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_RPT_SA_LO_CFG_EPN_RPT_SA_LO_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_RPT_SA_LO_REG = 
{
    "XXV_EPN_RPT_SA_LO",
#if RU_INCLUDE_DESC
    "XXV_EPN_RPT_SA_LO Register",
    "Lower 32-bits of 48-bit DA inserted into the report MPCPDU.",
#endif
    XXV_EPN_XXV_EPN_RPT_SA_LO_REG_OFFSET,
    0,
    0,
    331,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_RPT_SA_LO_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_RPT_SA_HI
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_RPT_SA_HI_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_RPT_SA_HI_RESERVED0_FIELD,
    &XXV_EPN_XXV_EPN_RPT_SA_HI_CFG_EPN_RPT_SA_HI_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_RPT_SA_HI_REG = 
{
    "XXV_EPN_RPT_SA_HI",
#if RU_INCLUDE_DESC
    "XXV_EPN_RPT_SA_HI Register",
    "Upper 16-bits of 48-bit SA inserted into the report MPCPDU."
    "This value is also used as the SA for PAUSE frames transmitted.",
#endif
    XXV_EPN_XXV_EPN_RPT_SA_HI_REG_OFFSET,
    0,
    0,
    332,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    XXV_EPN_XXV_EPN_RPT_SA_HI_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_CNT_DISCOVERY_GATES_PROCESSED
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_CNT_DISCOVERY_GATES_PROCESSED_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_CNT_DISCOVERY_GATES_PROCESSED_CNT_EPN_DISCOVERY_GATES_PROCESSED_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_CNT_DISCOVERY_GATES_PROCESSED_REG = 
{
    "XXV_EPN_CNT_DISCOVERY_GATES_PROCESSED",
#if RU_INCLUDE_DESC
    "XXV_EPN_CNT_DISCOVERY_GATES_PROCESSED Register",
    "Number of discovery gates processed.",
#endif
    XXV_EPN_XXV_EPN_CNT_DISCOVERY_GATES_PROCESSED_REG_OFFSET,
    0,
    0,
    333,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_CNT_DISCOVERY_GATES_PROCESSED_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_BYTES_LOWER
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_BYTES_LOWER_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_BYTES_LOWER_CNT_EPN_DNS_UNMAPPED_BYTES_LO_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_BYTES_LOWER_REG = 
{
    "XXV_EPN_CNT_DNS_UNMAPPED_BYTES_LOWER",
#if RU_INCLUDE_DESC
    "XXV_EPN_CNT_DNS_UNMAPPED_BYTES_LOWER Register",
    "Lower 32-bits of 42-bit downstream unmapped bytes received counter.",
#endif
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_BYTES_LOWER_REG_OFFSET,
    0,
    0,
    334,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_BYTES_LOWER_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_BYTES_SHADOW
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_BYTES_SHADOW_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_BYTES_SHADOW_RESERVED0_FIELD,
    &XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_BYTES_SHADOW_CNT_EPN_DNS_UNMAPPED_BYTES_SHADOW_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_BYTES_SHADOW_REG = 
{
    "XXV_EPN_CNT_DNS_UNMAPPED_BYTES_SHADOW",
#if RU_INCLUDE_DESC
    "XXV_EPN_CNT_DNS_UNMAPPED_BYTES_SHADOW Register",
    "Upper 10-bits of 42-bit downstream unmapped bytes received counter.",
#endif
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_BYTES_SHADOW_REG_OFFSET,
    0,
    0,
    335,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_BYTES_SHADOW_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_BYTES_UPPER
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_BYTES_UPPER_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_BYTES_UPPER_RESERVED0_FIELD,
    &XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_BYTES_UPPER_CNT_EPN_DNS_UNMAPPED_BYTES_HI_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_BYTES_UPPER_REG = 
{
    "XXV_EPN_CNT_DNS_UNMAPPED_BYTES_UPPER",
#if RU_INCLUDE_DESC
    "XXV_EPN_CNT_DNS_UNMAPPED_BYTES_UPPER Register",
    "Upper 10-bits of downstream unmapped bytes received counter.",
#endif
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_BYTES_UPPER_REG_OFFSET,
    0,
    0,
    336,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_BYTES_UPPER_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_PACKETS
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_PACKETS_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_PACKETS_CNT_EPN_DNS_UNMAPPED_PACKETS_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_PACKETS_REG = 
{
    "XXV_EPN_CNT_DNS_UNMAPPED_PACKETS",
#if RU_INCLUDE_DESC
    "XXV_EPN_CNT_DNS_UNMAPPED_PACKETS Register",
    "Number of downstream unmapped packets received.",
#endif
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_PACKETS_REG_OFFSET,
    0,
    0,
    337,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_PACKETS_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_FCS_ERRORS
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_FCS_ERRORS_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_FCS_ERRORS_CNT_EPN_DNS_UNMAPPED_FCS_ERRORS_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_FCS_ERRORS_REG = 
{
    "XXV_EPN_CNT_DNS_UNMAPPED_FCS_ERRORS",
#if RU_INCLUDE_DESC
    "XXV_EPN_CNT_DNS_UNMAPPED_FCS_ERRORS Register",
    "Number of downstream unmapped packets received with an FCS error.",
#endif
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_FCS_ERRORS_REG_OFFSET,
    0,
    0,
    338,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_FCS_ERRORS_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_GATES
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_GATES_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_GATES_CNT_EPN_DNS_UNMAPPED_GATES_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_GATES_REG = 
{
    "XXV_EPN_CNT_DNS_UNMAPPED_GATES",
#if RU_INCLUDE_DESC
    "XXV_EPN_CNT_DNS_UNMAPPED_GATES Register",
    "Number of downstream unmapped gates received.",
#endif
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_GATES_REG_OFFSET,
    0,
    0,
    339,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_GATES_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_OVERSIZE
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_OVERSIZE_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_OVERSIZE_CNT_EPN_DNS_UNMAPPED_OVERSIZE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_OVERSIZE_REG = 
{
    "XXV_EPN_CNT_DNS_UNMAPPED_OVERSIZE",
#if RU_INCLUDE_DESC
    "XXV_EPN_CNT_DNS_UNMAPPED_OVERSIZE Register",
    "Number of downstream unmapped oversized packets received.",
#endif
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_OVERSIZE_REG_OFFSET,
    0,
    0,
    340,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_OVERSIZE_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_RUNTS
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_RUNTS_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_RUNTS_CNT_EPN_DNS_UNMAPPED_RUNTS_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_RUNTS_REG = 
{
    "XXV_EPN_CNT_DNS_UNMAPPED_RUNTS",
#if RU_INCLUDE_DESC
    "XXV_EPN_CNT_DNS_UNMAPPED_RUNTS Register",
    "Number of downstream unmapped runt packets received.",
#endif
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_RUNTS_REG_OFFSET,
    0,
    0,
    341,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_RUNTS_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_OAM
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_OAM_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_OAM_CNT_EPN_DNS_UNMAPPED_OAM_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_OAM_REG = 
{
    "XXV_EPN_CNT_DNS_UNMAPPED_OAM",
#if RU_INCLUDE_DESC
    "XXV_EPN_CNT_DNS_UNMAPPED_OAM Register",
    "Number of downstream unmapped OAM packets received.",
#endif
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_OAM_REG_OFFSET,
    0,
    0,
    342,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_OAM_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_64
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_64_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_64_CNT_EPN_DNS_UNMAPPED_64_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_64_REG = 
{
    "XXV_EPN_CNT_DNS_UNMAPPED_64",
#if RU_INCLUDE_DESC
    "XXV_EPN_CNT_DNS_UNMAPPED_64 Register",
    "Number of downstream unmapped 64-byte packets received.",
#endif
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_64_REG_OFFSET,
    0,
    0,
    343,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_64_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_65_127
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_65_127_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_65_127_CNT_EPN_DNS_UNMAPPED_65_127_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_65_127_REG = 
{
    "XXV_EPN_CNT_DNS_UNMAPPED_65_127",
#if RU_INCLUDE_DESC
    "XXV_EPN_CNT_DNS_UNMAPPED_65_127 Register",
    "Number of downstream unmapped 65 to 127-byte packets received.",
#endif
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_65_127_REG_OFFSET,
    0,
    0,
    344,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_65_127_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_128_255
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_128_255_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_128_255_CNT_EPN_DNS_UNMAPPED_128_255_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_128_255_REG = 
{
    "XXV_EPN_CNT_DNS_UNMAPPED_128_255",
#if RU_INCLUDE_DESC
    "XXV_EPN_CNT_DNS_UNMAPPED_128_255 Register",
    "Number of downstream unmapped 128 to 255-byte packets received.",
#endif
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_128_255_REG_OFFSET,
    0,
    0,
    345,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_128_255_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_256_511
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_256_511_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_256_511_CNT_EPN_DNS_UNMAPPED_256_511_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_256_511_REG = 
{
    "XXV_EPN_CNT_DNS_UNMAPPED_256_511",
#if RU_INCLUDE_DESC
    "XXV_EPN_CNT_DNS_UNMAPPED_256_511 Register",
    "Number of downstream unmapped 256 to 511-byte packets received.",
#endif
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_256_511_REG_OFFSET,
    0,
    0,
    346,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_256_511_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_512_1023
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_512_1023_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_512_1023_CNT_EPN_DNS_UNMAPPED_512_1023_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_512_1023_REG = 
{
    "XXV_EPN_CNT_DNS_UNMAPPED_512_1023",
#if RU_INCLUDE_DESC
    "XXV_EPN_CNT_DNS_UNMAPPED_512_1023 Register",
    "Number of downstream unmapped 512 to 1023-byte packets received.",
#endif
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_512_1023_REG_OFFSET,
    0,
    0,
    347,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_512_1023_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_1024_2047
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_1024_2047_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_1024_2047_CNT_EPN_DNS_UNMAPPED_1024_2047_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_1024_2047_REG = 
{
    "XXV_EPN_CNT_DNS_UNMAPPED_1024_2047",
#if RU_INCLUDE_DESC
    "XXV_EPN_CNT_DNS_UNMAPPED_1024_2047 Register",
    "Number of downstream unmapped 1024 to 2047-byte packets received.",
#endif
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_1024_2047_REG_OFFSET,
    0,
    0,
    348,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_1024_2047_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_2048_4095
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_2048_4095_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_2048_4095_CNT_EPN_DNS_UNMAPPED_2048_4095_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_2048_4095_REG = 
{
    "XXV_EPN_CNT_DNS_UNMAPPED_2048_4095",
#if RU_INCLUDE_DESC
    "XXV_EPN_CNT_DNS_UNMAPPED_2048_4095 Register",
    "Number of downstream unmapped 2048 to 4095-byte packets received.",
#endif
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_2048_4095_REG_OFFSET,
    0,
    0,
    349,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_2048_4095_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_4096_8191
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_4096_8191_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_4096_8191_CNT_EPN_DNS_UNMAPPED_4096_8191_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_4096_8191_REG = 
{
    "XXV_EPN_CNT_DNS_UNMAPPED_4096_8191",
#if RU_INCLUDE_DESC
    "XXV_EPN_CNT_DNS_UNMAPPED_4096_8191 Register",
    "Number of downstream unmapped 4096 to 8191-byte packets received.",
#endif
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_4096_8191_REG_OFFSET,
    0,
    0,
    350,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_4096_8191_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_ABOVE_8191
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_ABOVE_8191_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_ABOVE_8191_CNT_EPN_DNS_UNMAPPED_ABOVE_8191_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_ABOVE_8191_REG = 
{
    "XXV_EPN_CNT_DNS_UNMAPPED_ABOVE_8191",
#if RU_INCLUDE_DESC
    "XXV_EPN_CNT_DNS_UNMAPPED_ABOVE_8191 Register",
    "Number of downstream unmapped greater than 8191-byte packets received.",
#endif
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_ABOVE_8191_REG_OFFSET,
    0,
    0,
    351,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_ABOVE_8191_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_CNT_UPS_BURSTS
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_CNT_UPS_BURSTS_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_CNT_UPS_BURSTS_CNT_EPN_UPS_BURSTS_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_CNT_UPS_BURSTS_REG = 
{
    "XXV_EPN_CNT_UPS_BURSTS",
#if RU_INCLUDE_DESC
    "XXV_EPN_CNT_UPS_BURSTS Register",
    "Number of upstream bursts transmitted.",
#endif
    XXV_EPN_XXV_EPN_CNT_UPS_BURSTS_REG_OFFSET,
    0,
    0,
    352,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_CNT_UPS_BURSTS_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_CNT_UPS_REPORTS
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_CNT_UPS_REPORTS_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_CNT_UPS_REPORTS_CNT_EPN_UPS_REPORTS_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_CNT_UPS_REPORTS_REG = 
{
    "XXV_EPN_CNT_UPS_REPORTS",
#if RU_INCLUDE_DESC
    "XXV_EPN_CNT_UPS_REPORTS Register",
    "Number of upstream reports transmitted.",
#endif
    XXV_EPN_XXV_EPN_CNT_UPS_REPORTS_REG_OFFSET,
    0,
    0,
    353,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_CNT_UPS_REPORTS_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_CNT_UPS_OAM
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_CNT_UPS_OAM_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_CNT_UPS_OAM_CNT_EPN_UPS_OAM_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_CNT_UPS_OAM_REG = 
{
    "XXV_EPN_CNT_UPS_OAM",
#if RU_INCLUDE_DESC
    "XXV_EPN_CNT_UPS_OAM Register",
    "Number of upstream OAM packets transmitted.",
#endif
    XXV_EPN_XXV_EPN_CNT_UPS_OAM_REG_OFFSET,
    0,
    0,
    354,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_CNT_UPS_OAM_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_XXVIF_EVENTS_INT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_XXVIF_EVENTS_INT_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_XXVIF_EVENTS_INT_EPN_XXVIF_EVENTS_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_XXVIF_EVENTS_INT_REG = 
{
    "XXV_EPN_XXVIF_EVENTS_INT",
#if RU_INCLUDE_DESC
    "XXV_EPN_XXVIF_EVENTS_INT Register",
    "Epn -> XXVIF upstream interface events.",
#endif
    XXV_EPN_XXV_EPN_XXVIF_EVENTS_INT_REG_OFFSET,
    0,
    0,
    355,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_XXVIF_EVENTS_INT_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_XXVIF_EVENTS_INT_MASK
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_XXVIF_EVENTS_INT_MASK_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_XXVIF_EVENTS_INT_MASK_EPN_XXVIF_EVENTS_INT_MASK_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_XXVIF_EVENTS_INT_MASK_REG = 
{
    "XXV_EPN_XXVIF_EVENTS_INT_MASK",
#if RU_INCLUDE_DESC
    "XXV_EPN_XXVIF_EVENTS_INT_MASK Register",
    "Epn -> XXVIF upstream interface events interrupt mask.",
#endif
    XXV_EPN_XXV_EPN_XXVIF_EVENTS_INT_MASK_REG_OFFSET,
    0,
    0,
    356,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_XXVIF_EVENTS_INT_MASK_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_XXVIF_EPN_EVENTS_INT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_XXVIF_EPN_EVENTS_INT_FIELDS[] =
{
    &XXV_EPN_XXV_XXVIF_EPN_EVENTS_INT_XXVIF_EPN_EVENTS_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_XXVIF_EPN_EVENTS_INT_REG = 
{
    "XXV_XXVIF_EPN_EVENTS_INT",
#if RU_INCLUDE_DESC
    "XXV_XXVIF_EPN_EVENTS_INT Register",
    "XXVIF -> Epn downstream interface events.",
#endif
    XXV_EPN_XXV_XXVIF_EPN_EVENTS_INT_REG_OFFSET,
    0,
    0,
    357,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_XXVIF_EPN_EVENTS_INT_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_XXVIF_EPN_EVENTS_INT_MASK
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_XXVIF_EPN_EVENTS_INT_MASK_FIELDS[] =
{
    &XXV_EPN_XXV_XXVIF_EPN_EVENTS_INT_MASK_XXVIF_EPN_EVENTS_INT_MASK_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_XXVIF_EPN_EVENTS_INT_MASK_REG = 
{
    "XXV_XXVIF_EPN_EVENTS_INT_MASK",
#if RU_INCLUDE_DESC
    "XXV_XXVIF_EPN_EVENTS_INT_MASK Register",
    "XXVIF -> Epn downstream interface events interrupt mask.",
#endif
    XXV_EPN_XXV_XXVIF_EPN_EVENTS_INT_MASK_REG_OFFSET,
    0,
    0,
    358,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_XXVIF_EPN_EVENTS_INT_MASK_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_DRX_GNT_STATES_INT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_DRX_GNT_STATES_INT_FIELDS[] =
{
    &XXV_EPN_XXV_DRX_GNT_STATES_INT_RESERVED0_FIELD,
    &XXV_EPN_XXV_DRX_GNT_STATES_INT_DRX_GNT_STATES_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_DRX_GNT_STATES_INT_REG = 
{
    "XXV_DRX_GNT_STATES_INT",
#if RU_INCLUDE_DESC
    "XXV_DRX_GNT_STATES_INT Register",
    "Epn downstream grant state machine states.",
#endif
    XXV_EPN_XXV_DRX_GNT_STATES_INT_REG_OFFSET,
    0,
    0,
    359,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    XXV_EPN_XXV_DRX_GNT_STATES_INT_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_DRX_GNT_STATES_INT_MASK
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_DRX_GNT_STATES_INT_MASK_FIELDS[] =
{
    &XXV_EPN_XXV_DRX_GNT_STATES_INT_MASK_RESERVED0_FIELD,
    &XXV_EPN_XXV_DRX_GNT_STATES_INT_MASK_DRX_GNT_STATES_INT_MASK_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_DRX_GNT_STATES_INT_MASK_REG = 
{
    "XXV_DRX_GNT_STATES_INT_MASK",
#if RU_INCLUDE_DESC
    "XXV_DRX_GNT_STATES_INT_MASK Register",
    "Epn downstream grant state machine states interrupt mask.",
#endif
    XXV_EPN_XXV_DRX_GNT_STATES_INT_MASK_REG_OFFSET,
    0,
    0,
    360,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    XXV_EPN_XXV_DRX_GNT_STATES_INT_MASK_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_DRX_STATES_INT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_DRX_STATES_INT_FIELDS[] =
{
    &XXV_EPN_XXV_DRX_STATES_INT_RESERVED0_FIELD,
    &XXV_EPN_XXV_DRX_STATES_INT_DRX_STATES_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_DRX_STATES_INT_REG = 
{
    "XXV_DRX_STATES_INT",
#if RU_INCLUDE_DESC
    "XXV_DRX_STATES_INT Register",
    "Epn downstream state machine states.",
#endif
    XXV_EPN_XXV_DRX_STATES_INT_REG_OFFSET,
    0,
    0,
    361,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    XXV_EPN_XXV_DRX_STATES_INT_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_DRX_STATES_INT_MASK
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_DRX_STATES_INT_MASK_FIELDS[] =
{
    &XXV_EPN_XXV_DRX_STATES_INT_MASK_RESERVED0_FIELD,
    &XXV_EPN_XXV_DRX_STATES_INT_MASK_DRX_STATES_INT_MASK_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_DRX_STATES_INT_MASK_REG = 
{
    "XXV_DRX_STATES_INT_MASK",
#if RU_INCLUDE_DESC
    "XXV_DRX_STATES_INT_MASK Register",
    "Epn downstream state machine states interrupt mask.",
#endif
    XXV_EPN_XXV_DRX_STATES_INT_MASK_REG_OFFSET,
    0,
    0,
    362,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    XXV_EPN_XXV_DRX_STATES_INT_MASK_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_UTX_STATES_INT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_UTX_STATES_INT_FIELDS[] =
{
    &XXV_EPN_XXV_UTX_STATES_INT_UTX_STATES_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_UTX_STATES_INT_REG = 
{
    "XXV_UTX_STATES_INT",
#if RU_INCLUDE_DESC
    "XXV_UTX_STATES_INT Register",
    "Epn upstream state machine states.",
#endif
    XXV_EPN_XXV_UTX_STATES_INT_REG_OFFSET,
    0,
    0,
    363,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_UTX_STATES_INT_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_UTX_STATES_INT_MASK
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_UTX_STATES_INT_MASK_FIELDS[] =
{
    &XXV_EPN_XXV_UTX_STATES_INT_MASK_UTX_STATES_INT_MASK_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_UTX_STATES_INT_MASK_REG = 
{
    "XXV_UTX_STATES_INT_MASK",
#if RU_INCLUDE_DESC
    "XXV_UTX_STATES_INT_MASK Register",
    "Epn upstream state machine states interrupt mask.",
#endif
    XXV_EPN_XXV_UTX_STATES_INT_MASK_REG_OFFSET,
    0,
    0,
    364,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_UTX_STATES_INT_MASK_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_CFG_MPCP_TIME_STAMP_CORRECTIONS
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_CFG_MPCP_TIME_STAMP_CORRECTIONS_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_CFG_MPCP_TIME_STAMP_CORRECTIONS_RESERVED0_FIELD,
    &XXV_EPN_XXV_EPN_CFG_MPCP_TIME_STAMP_CORRECTIONS_CFG_TS_CORR_DISABLE_FIELD,
    &XXV_EPN_XXV_EPN_CFG_MPCP_TIME_STAMP_CORRECTIONS_CFG_INC_TS_CORR_DISABLE_FIELD,
    &XXV_EPN_XXV_EPN_CFG_MPCP_TIME_STAMP_CORRECTIONS_CFG_MAX_TIME_STAMP_DELTA_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_CFG_MPCP_TIME_STAMP_CORRECTIONS_REG = 
{
    "XXV_EPN_CFG_MPCP_TIME_STAMP_CORRECTIONS",
#if RU_INCLUDE_DESC
    "XXV_EPN_CFG_MPCP_TIME_STAMP_CORRECTIONS Register",
    "Configures the ONU's local MPCP time stamp correction processing.",
#endif
    XXV_EPN_XXV_EPN_CFG_MPCP_TIME_STAMP_CORRECTIONS_REG_OFFSET,
    0,
    0,
    365,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    4,
    XXV_EPN_XXV_EPN_CFG_MPCP_TIME_STAMP_CORRECTIONS_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_CFG_MPCP_TIME_OFFSET_ALARM_THRESHOLD
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_CFG_MPCP_TIME_OFFSET_ALARM_THRESHOLD_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_CFG_MPCP_TIME_OFFSET_ALARM_THRESHOLD_RESERVED0_FIELD,
    &XXV_EPN_XXV_EPN_CFG_MPCP_TIME_OFFSET_ALARM_THRESHOLD_CFG_TIME_STAMP_OFFSET_ALARM_THRESHOLD_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_CFG_MPCP_TIME_OFFSET_ALARM_THRESHOLD_REG = 
{
    "XXV_EPN_CFG_MPCP_TIME_OFFSET_ALARM_THRESHOLD",
#if RU_INCLUDE_DESC
    "XXV_EPN_CFG_MPCP_TIME_OFFSET_ALARM_THRESHOLD Register",
    "Configures the ONU's local MPCP time offset error alarm threshold.",
#endif
    XXV_EPN_XXV_EPN_CFG_MPCP_TIME_OFFSET_ALARM_THRESHOLD_REG_OFFSET,
    0,
    0,
    366,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    XXV_EPN_XXV_EPN_CFG_MPCP_TIME_OFFSET_ALARM_THRESHOLD_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_CFG_UPSTREAM_PER_PACKET_OVERHEAD
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_CFG_UPSTREAM_PER_PACKET_OVERHEAD_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_CFG_UPSTREAM_PER_PACKET_OVERHEAD_RESERVED0_FIELD,
    &XXV_EPN_XXV_EPN_CFG_UPSTREAM_PER_PACKET_OVERHEAD_CFG_UPSTREAM_PER_PACKET_OVERHEAD_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_CFG_UPSTREAM_PER_PACKET_OVERHEAD_REG = 
{
    "XXV_EPN_CFG_UPSTREAM_PER_PACKET_OVERHEAD",
#if RU_INCLUDE_DESC
    "XXV_EPN_CFG_UPSTREAM_PER_PACKET_OVERHEAD Register",
    "Configures how many bytes the ONU will allocate for upstream packet"
    "overhead.",
#endif
    XXV_EPN_XXV_EPN_CFG_UPSTREAM_PER_PACKET_OVERHEAD_REG_OFFSET,
    0,
    0,
    367,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    XXV_EPN_XXV_EPN_CFG_UPSTREAM_PER_PACKET_OVERHEAD_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_CFG_PAUSE_FRAME_PROCESSING
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_CFG_PAUSE_FRAME_PROCESSING_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_CFG_PAUSE_FRAME_PROCESSING_RESERVED0_FIELD,
    &XXV_EPN_XXV_EPN_CFG_PAUSE_FRAME_PROCESSING_CFG_TX_PAUSE_FORCE_ON_FIELD,
    &XXV_EPN_XXV_EPN_CFG_PAUSE_FRAME_PROCESSING_CFG_TX_PAUSE_REFRESH_EN_FIELD,
    &XXV_EPN_XXV_EPN_CFG_PAUSE_FRAME_PROCESSING_CFG_RX_PASS_PAUSE_EN_FIELD,
    &XXV_EPN_XXV_EPN_CFG_PAUSE_FRAME_PROCESSING_CFG_RX_PAUSE_EN_FIELD,
    &XXV_EPN_XXV_EPN_CFG_PAUSE_FRAME_PROCESSING_CFG_TX_PAUSE_EN_EXT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_CFG_PAUSE_FRAME_PROCESSING_REG = 
{
    "XXV_EPN_CFG_PAUSE_FRAME_PROCESSING",
#if RU_INCLUDE_DESC
    "XXV_EPN_CFG_PAUSE_FRAME_PROCESSING Register",
    "Configures P2P mode PAUSE FRAME PROCESSING.",
#endif
    XXV_EPN_XXV_EPN_CFG_PAUSE_FRAME_PROCESSING_REG_OFFSET,
    0,
    0,
    368,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    6,
    XXV_EPN_XXV_EPN_CFG_PAUSE_FRAME_PROCESSING_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_CFG_TX_PAUSE_TIME
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_CFG_TX_PAUSE_TIME_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_CFG_TX_PAUSE_TIME_RESERVED0_FIELD,
    &XXV_EPN_XXV_EPN_CFG_TX_PAUSE_TIME_CFG_TX_PAUSE_TIME_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_CFG_TX_PAUSE_TIME_REG = 
{
    "XXV_EPN_CFG_TX_PAUSE_TIME",
#if RU_INCLUDE_DESC
    "XXV_EPN_CFG_TX_PAUSE_TIME Register",
    "Pause time value sent in the PAUSE TIME field."
    "(unit is 512 bit times)",
#endif
    XXV_EPN_XXV_EPN_CFG_TX_PAUSE_TIME_REG_OFFSET,
    0,
    0,
    369,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    XXV_EPN_XXV_EPN_CFG_TX_PAUSE_TIME_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_CFG_TX_PAUSE_REFRESH_TIME
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_CFG_TX_PAUSE_REFRESH_TIME_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_CFG_TX_PAUSE_REFRESH_TIME_RESERVED0_FIELD,
    &XXV_EPN_XXV_EPN_CFG_TX_PAUSE_REFRESH_TIME_CFG_TX_PAUSE_REFRESH_TIME_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_CFG_TX_PAUSE_REFRESH_TIME_REG = 
{
    "XXV_EPN_CFG_TX_PAUSE_REFRESH_TIME",
#if RU_INCLUDE_DESC
    "XXV_EPN_CFG_TX_PAUSE_REFRESH_TIME Register",
    "Pause frame regeneration interval."
    "(unit is 512 bit times)",
#endif
    XXV_EPN_XXV_EPN_CFG_TX_PAUSE_REFRESH_TIME_REG_OFFSET,
    0,
    0,
    370,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    XXV_EPN_XXV_EPN_CFG_TX_PAUSE_REFRESH_TIME_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_CFG_PFC_FRAME_PROCESSING
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_CFG_PFC_FRAME_PROCESSING_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_CFG_PFC_FRAME_PROCESSING_RESERVED0_FIELD,
    &XXV_EPN_XXV_EPN_CFG_PFC_FRAME_PROCESSING_CFG_RX_PFC_FORCE_XON_FIELD,
    &XXV_EPN_XXV_EPN_CFG_PFC_FRAME_PROCESSING_CFG_TX_PFC_REFRESH_EN_FIELD,
    &XXV_EPN_XXV_EPN_CFG_PFC_FRAME_PROCESSING_CFG_RX_PASS_PFC_EN_FIELD,
    &XXV_EPN_XXV_EPN_CFG_PFC_FRAME_PROCESSING_CFG_RX_PFC_EN_FIELD,
    &XXV_EPN_XXV_EPN_CFG_PFC_FRAME_PROCESSING_CFG_TX_PFC_EN_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_CFG_PFC_FRAME_PROCESSING_REG = 
{
    "XXV_EPN_CFG_PFC_FRAME_PROCESSING",
#if RU_INCLUDE_DESC
    "XXV_EPN_CFG_PFC_FRAME_PROCESSING Register",
    "Configures P2P mode PFC FRAME PROCESSING.",
#endif
    XXV_EPN_XXV_EPN_CFG_PFC_FRAME_PROCESSING_REG_OFFSET,
    0,
    0,
    371,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    6,
    XXV_EPN_XXV_EPN_CFG_PFC_FRAME_PROCESSING_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_CFG_TX_PFC_XOFF_TIME
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_CFG_TX_PFC_XOFF_TIME_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_CFG_TX_PFC_XOFF_TIME_RESERVED0_FIELD,
    &XXV_EPN_XXV_EPN_CFG_TX_PFC_XOFF_TIME_CFG_TX_PFC_XOFF_TIME_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_CFG_TX_PFC_XOFF_TIME_REG = 
{
    "XXV_EPN_CFG_TX_PFC_XOFF_TIME",
#if RU_INCLUDE_DESC
    "XXV_EPN_CFG_TX_PFC_XOFF_TIME Register",
    "XOFF time value sent in the timer field."
    "(unit is 512 bit times)",
#endif
    XXV_EPN_XXV_EPN_CFG_TX_PFC_XOFF_TIME_REG_OFFSET,
    0,
    0,
    372,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    XXV_EPN_XXV_EPN_CFG_TX_PFC_XOFF_TIME_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_CFG_TX_PFC_REFRESH_TIME
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_CFG_TX_PFC_REFRESH_TIME_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_CFG_TX_PFC_REFRESH_TIME_RESERVED0_FIELD,
    &XXV_EPN_XXV_EPN_CFG_TX_PFC_REFRESH_TIME_CFG_TX_PFC_REFRESH_TIME_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_CFG_TX_PFC_REFRESH_TIME_REG = 
{
    "XXV_EPN_CFG_TX_PFC_REFRESH_TIME",
#if RU_INCLUDE_DESC
    "XXV_EPN_CFG_TX_PFC_REFRESH_TIME Register",
    "PFC frame regeneration interval."
    "(unit is 512 bit times)",
#endif
    XXV_EPN_XXV_EPN_CFG_TX_PFC_REFRESH_TIME_REG_OFFSET,
    0,
    0,
    373,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    XXV_EPN_XXV_EPN_CFG_TX_PFC_REFRESH_TIME_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_RX_MAC_CTL_SA_LO
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_RX_MAC_CTL_SA_LO_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_RX_MAC_CTL_SA_LO_CFG_RX_MAC_CTL_SA_LO_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_RX_MAC_CTL_SA_LO_REG = 
{
    "XXV_EPN_RX_MAC_CTL_SA_LO",
#if RU_INCLUDE_DESC
    "XXV_EPN_RX_MAC_CTL_SA_LO Register",
    "Unicast Station Address recognized for MAC control packets."
    "Setting this value to the standard broadcast DA of 0x01_80_C2_00_00_01"
    "effectively disables this feature, lower 32 bits..",
#endif
    XXV_EPN_XXV_EPN_RX_MAC_CTL_SA_LO_REG_OFFSET,
    0,
    0,
    374,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_RX_MAC_CTL_SA_LO_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_RX_MAC_CTL_SA_HI
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_RX_MAC_CTL_SA_HI_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_RX_MAC_CTL_SA_HI_RESERVED0_FIELD,
    &XXV_EPN_XXV_EPN_RX_MAC_CTL_SA_HI_CFG_RX_MAC_CTL_SA_HI_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_RX_MAC_CTL_SA_HI_REG = 
{
    "XXV_EPN_RX_MAC_CTL_SA_HI",
#if RU_INCLUDE_DESC
    "XXV_EPN_RX_MAC_CTL_SA_HI Register",
    "Unicast Station Address recognized for MAC control packets."
    "Setting this value to the standard broadcast DA of 0x01_80_C2_00_00_01"
    "effectively disables this feature, upper 16-bits..",
#endif
    XXV_EPN_XXV_EPN_RX_MAC_CTL_SA_HI_REG_OFFSET,
    0,
    0,
    375,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    XXV_EPN_XXV_EPN_RX_MAC_CTL_SA_HI_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_PFC_XOFF_INT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_PFC_XOFF_INT_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_PFC_XOFF_INT_RESERVED0_FIELD,
    &XXV_EPN_XXV_EPN_PFC_XOFF_INT_EPN_PFC_XOFF_INT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_PFC_XOFF_INT_REG = 
{
    "XXV_EPN_PFC_XOFF_INT",
#if RU_INCLUDE_DESC
    "XXV_EPN_PFC_XOFF_INT Register",
    "XXV Epn PFC XOFF interrupts.",
#endif
    XXV_EPN_XXV_EPN_PFC_XOFF_INT_REG_OFFSET,
    0,
    0,
    376,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    XXV_EPN_XXV_EPN_PFC_XOFF_INT_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_PFC_XOFF__MASK
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_PFC_XOFF__MASK_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_PFC_XOFF__MASK_RESERVED0_FIELD,
    &XXV_EPN_XXV_EPN_PFC_XOFF__MASK_EPN_PFC_XOFF_INT_MASK_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_PFC_XOFF__MASK_REG = 
{
    "XXV_EPN_PFC_XOFF__MASK",
#if RU_INCLUDE_DESC
    "XXV_EPN_PFC_XOFF__MASK Register",
    "XXV PFC XOFF interrupt mask.",
#endif
    XXV_EPN_XXV_EPN_PFC_XOFF__MASK_REG_OFFSET,
    0,
    0,
    377,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    XXV_EPN_XXV_EPN_PFC_XOFF__MASK_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_FRAG_MIN_PKT_LEN
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_FRAG_MIN_PKT_LEN_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_FRAG_MIN_PKT_LEN_RESERVED0_FIELD,
    &XXV_EPN_XXV_EPN_FRAG_MIN_PKT_LEN_CFG_FRAG_MIN_PKT_LEN_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_FRAG_MIN_PKT_LEN_REG = 
{
    "XXV_EPN_FRAG_MIN_PKT_LEN",
#if RU_INCLUDE_DESC
    "XXV_EPN_FRAG_MIN_PKT_LEN Register",
    "The minimum packet size that will be fragmented.",
#endif
    XXV_EPN_XXV_EPN_FRAG_MIN_PKT_LEN_REG_OFFSET,
    0,
    0,
    378,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    XXV_EPN_XXV_EPN_FRAG_MIN_PKT_LEN_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_GLID_QUE_EN_0
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_GLID_QUE_EN_0_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_GLID_QUE_EN_0_CFG_GLID_QUE_EN_0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_GLID_QUE_EN_0_REG = 
{
    "XXV_EPN_GLID_QUE_EN_0",
#if RU_INCLUDE_DESC
    "XXV_EPN_GLID_QUE_EN_0 Register",
    "Enables queues for GLID 0.",
#endif
    XXV_EPN_XXV_EPN_GLID_QUE_EN_0_REG_OFFSET,
    0,
    0,
    379,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_GLID_QUE_EN_0_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_GLID_QUE_EN_1
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_GLID_QUE_EN_1_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_GLID_QUE_EN_1_CFG_GLID_QUE_EN_1_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_GLID_QUE_EN_1_REG = 
{
    "XXV_EPN_GLID_QUE_EN_1",
#if RU_INCLUDE_DESC
    "XXV_EPN_GLID_QUE_EN_1 Register",
    "Enables queues for GLID 1.",
#endif
    XXV_EPN_XXV_EPN_GLID_QUE_EN_1_REG_OFFSET,
    0,
    0,
    380,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_GLID_QUE_EN_1_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_GLID_LINK_ID_0
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_GLID_LINK_ID_0_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_GLID_LINK_ID_0_RESERVED0_FIELD,
    &XXV_EPN_XXV_EPN_GLID_LINK_ID_0_CFG_GLID_LINK_ID_0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_GLID_LINK_ID_0_REG = 
{
    "XXV_EPN_GLID_LINK_ID_0",
#if RU_INCLUDE_DESC
    "XXV_EPN_GLID_LINK_ID_0 Register",
    "GLID 0 LINK ID value.",
#endif
    XXV_EPN_XXV_EPN_GLID_LINK_ID_0_REG_OFFSET,
    0,
    0,
    381,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    XXV_EPN_XXV_EPN_GLID_LINK_ID_0_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_GLID_LINK_ID_1
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_GLID_LINK_ID_1_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_GLID_LINK_ID_1_RESERVED0_FIELD,
    &XXV_EPN_XXV_EPN_GLID_LINK_ID_1_CFG_GLID_LINK_ID_1_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_GLID_LINK_ID_1_REG = 
{
    "XXV_EPN_GLID_LINK_ID_1",
#if RU_INCLUDE_DESC
    "XXV_EPN_GLID_LINK_ID_1 Register",
    "GLID 1 LINK ID value.",
#endif
    XXV_EPN_XXV_EPN_GLID_LINK_ID_1_REG_OFFSET,
    0,
    0,
    382,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    XXV_EPN_XXV_EPN_GLID_LINK_ID_1_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_UTX_STATES_HI_INT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_UTX_STATES_HI_INT_FIELDS[] =
{
    &XXV_EPN_XXV_UTX_STATES_HI_INT_UTX_STATES_HI_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_UTX_STATES_HI_INT_REG = 
{
    "XXV_UTX_STATES_HI_INT",
#if RU_INCLUDE_DESC
    "XXV_UTX_STATES_HI_INT Register",
    "High 32-bits of Epn upstream state machine states.",
#endif
    XXV_EPN_XXV_UTX_STATES_HI_INT_REG_OFFSET,
    0,
    0,
    383,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_UTX_STATES_HI_INT_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_UTX_STATES_INT_HI_MASK
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_UTX_STATES_INT_HI_MASK_FIELDS[] =
{
    &XXV_EPN_XXV_UTX_STATES_INT_HI_MASK_UTX_STATES_HI_INT_MASK_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_UTX_STATES_INT_HI_MASK_REG = 
{
    "XXV_UTX_STATES_INT_HI_MASK",
#if RU_INCLUDE_DESC
    "XXV_UTX_STATES_INT_HI_MASK Register",
    "High 32-bits of Epn upstream state machine states interrupt mask.",
#endif
    XXV_EPN_XXV_UTX_STATES_INT_HI_MASK_REG_OFFSET,
    0,
    0,
    384,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_UTX_STATES_INT_HI_MASK_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_CALCULATED_SYNC_PATTERN_HASH
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_CALCULATED_SYNC_PATTERN_HASH_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_CALCULATED_SYNC_PATTERN_HASH_DRX_CALC_SYNC_PATTERN_HASH_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_CALCULATED_SYNC_PATTERN_HASH_REG = 
{
    "XXV_EPN_CALCULATED_SYNC_PATTERN_HASH",
#if RU_INCLUDE_DESC
    "XXV_EPN_CALCULATED_SYNC_PATTERN_HASH Register",
    "The calculated downstream sync pattern hash value.  This value is only"
    "valid when the"
    "int_new_sync_pattern_hash bit is set.  This is a single shot capture"
    "trap."
    "The int_new_sync_pattern_hash interrupt bit must be cleared to allow"
    "the HW to capture"
    "a new pattern hash value.",
#endif
    XXV_EPN_XXV_EPN_CALCULATED_SYNC_PATTERN_HASH_REG_OFFSET,
    0,
    0,
    385,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_CALCULATED_SYNC_PATTERN_HASH_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_SYNC_PATTERN_HASH
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_SYNC_PATTERN_HASH_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_SYNC_PATTERN_HASH_CFG_SYNC_PATTERN_HASH_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_SYNC_PATTERN_HASH_REG = 
{
    "XXV_EPN_SYNC_PATTERN_HASH",
#if RU_INCLUDE_DESC
    "XXV_EPN_SYNC_PATTERN_HASH Register",
    "The SYNC_PATTERN hash value used to qualify downstream discovery"
    "packets.",
#endif
    XXV_EPN_XXV_EPN_SYNC_PATTERN_HASH_REG_OFFSET,
    0,
    0,
    386,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_SYNC_PATTERN_HASH_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_DRX_CHANNEL_MAP
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_DRX_CHANNEL_MAP_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_DRX_CHANNEL_MAP_RESERVED0_FIELD,
    &XXV_EPN_XXV_EPN_DRX_CHANNEL_MAP_CFG_CHANNEL_MAP_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_DRX_CHANNEL_MAP_REG = 
{
    "XXV_EPN_DRX_CHANNEL_MAP",
#if RU_INCLUDE_DESC
    "XXV_EPN_DRX_CHANNEL_MAP Register",
    "The ChannelMap match value",
#endif
    XXV_EPN_XXV_EPN_DRX_CHANNEL_MAP_REG_OFFSET,
    0,
    0,
    387,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    XXV_EPN_XXV_EPN_DRX_CHANNEL_MAP_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_TX_L2S_QUE_EMPTY
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_TX_L2S_QUE_EMPTY_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_TX_L2S_QUE_EMPTY_L2SQUEEMPTY_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_TX_L2S_QUE_EMPTY_REG = 
{
    "XXV_EPN_TX_L2S_QUE_EMPTY",
#if RU_INCLUDE_DESC
    "XXV_EPN_TX_L2S_QUE_EMPTY Register",
    "L2 queue empty status",
#endif
    XXV_EPN_XXV_EPN_TX_L2S_QUE_EMPTY_REG_OFFSET,
    0,
    0,
    388,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_TX_L2S_QUE_EMPTY_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_TX_L2S_QUE_FULL
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_TX_L2S_QUE_FULL_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_TX_L2S_QUE_FULL_L2SQUEFULL_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_TX_L2S_QUE_FULL_REG = 
{
    "XXV_EPN_TX_L2S_QUE_FULL",
#if RU_INCLUDE_DESC
    "XXV_EPN_TX_L2S_QUE_FULL Register",
    "L2 queue full status",
#endif
    XXV_EPN_XXV_EPN_TX_L2S_QUE_FULL_REG_OFFSET,
    0,
    0,
    389,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_TX_L2S_QUE_FULL_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_L1_SVA_OVERFLOW
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_L1_SVA_OVERFLOW_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_L1_SVA_OVERFLOW_L1SSVAOVERFLOW_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_L1_SVA_OVERFLOW_REG = 
{
    "XXV_EPN_L1_SVA_OVERFLOW",
#if RU_INCLUDE_DESC
    "XXV_EPN_L1_SVA_OVERFLOW Register",
    "Indicates which SVAs have overflowed",
#endif
    XXV_EPN_XXV_EPN_L1_SVA_OVERFLOW_REG_OFFSET,
    0,
    0,
    390,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_L1_SVA_OVERFLOW_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_L1_UVA_OVERFLOW
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_L1_UVA_OVERFLOW_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_L1_UVA_OVERFLOW_L1SUVAOVERFLOW_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_L1_UVA_OVERFLOW_REG = 
{
    "XXV_EPN_L1_UVA_OVERFLOW",
#if RU_INCLUDE_DESC
    "XXV_EPN_L1_UVA_OVERFLOW Register",
    "Indicates which UVAs have overflowed",
#endif
    XXV_EPN_XXV_EPN_L1_UVA_OVERFLOW_REG_OFFSET,
    0,
    0,
    391,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_L1_UVA_OVERFLOW_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_L1_SVA_BYTES
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_L1_SVA_BYTES_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_L1_SVA_BYTES_RESERVED0_FIELD,
    &XXV_EPN_XXV_EPN_L1_SVA_BYTES_L1SSVASIZE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_L1_SVA_BYTES_REG = 
{
    "XXV_EPN_L1_SVA_BYTES",
#if RU_INCLUDE_DESC
    "XXV_EPN_L1_SVA_BYTES Register",
    "Signed number of bytes in the selected L1S Shaped Virtual Accumulator",
#endif
    XXV_EPN_XXV_EPN_L1_SVA_BYTES_REG_OFFSET,
    0,
    0,
    392,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    XXV_EPN_XXV_EPN_L1_SVA_BYTES_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_L1_UVA_BYTES
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_L1_UVA_BYTES_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_L1_UVA_BYTES_RESERVED0_FIELD,
    &XXV_EPN_XXV_EPN_L1_UVA_BYTES_L1SUVASIZE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_L1_UVA_BYTES_REG = 
{
    "XXV_EPN_L1_UVA_BYTES",
#if RU_INCLUDE_DESC
    "XXV_EPN_L1_UVA_BYTES Register",
    "Signed number of bytes in the selected L1S Un-shaped Virtual"
    "Accumulator",
#endif
    XXV_EPN_XXV_EPN_L1_UVA_BYTES_REG_OFFSET,
    0,
    0,
    393,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    XXV_EPN_XXV_EPN_L1_UVA_BYTES_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_TX_L1S_SHP_DQU_EMPTY
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_TX_L1S_SHP_DQU_EMPTY_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_TX_L1S_SHP_DQU_EMPTY_L1SDQUQUEEMPTY_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_TX_L1S_SHP_DQU_EMPTY_REG = 
{
    "XXV_EPN_TX_L1S_SHP_DQU_EMPTY",
#if RU_INCLUDE_DESC
    "XXV_EPN_TX_L1S_SHP_DQU_EMPTY Register",
    "Indicates empty status of L1 shaped queues",
#endif
    XXV_EPN_XXV_EPN_TX_L1S_SHP_DQU_EMPTY_REG_OFFSET,
    0,
    0,
    394,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_TX_L1S_SHP_DQU_EMPTY_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_TX_L1S_UNSHAPED_EMPTY
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_TX_L1S_UNSHAPED_EMPTY_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_TX_L1S_UNSHAPED_EMPTY_L1SUNSHAPEDQUEEMPTY_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_TX_L1S_UNSHAPED_EMPTY_REG = 
{
    "XXV_EPN_TX_L1S_UNSHAPED_EMPTY",
#if RU_INCLUDE_DESC
    "XXV_EPN_TX_L1S_UNSHAPED_EMPTY Register",
    "Indicates status of L1 unshaped-empty accumulators",
#endif
    XXV_EPN_XXV_EPN_TX_L1S_UNSHAPED_EMPTY_REG_OFFSET,
    0,
    0,
    395,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_TX_L1S_UNSHAPED_EMPTY_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_TX_L2S_QUE_STOPPED
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_TX_L2S_QUE_STOPPED_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_TX_L2S_QUE_STOPPED_L2SSTOPPEDQUEUES_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_TX_L2S_QUE_STOPPED_REG = 
{
    "XXV_EPN_TX_L2S_QUE_STOPPED",
#if RU_INCLUDE_DESC
    "XXV_EPN_TX_L2S_QUE_STOPPED Register",
    "L2 queue stopped status",
#endif
    XXV_EPN_XXV_EPN_TX_L2S_QUE_STOPPED_REG_OFFSET,
    0,
    0,
    396,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_TX_L2S_QUE_STOPPED_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_DEBUG_L2S_PTR_SEL
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_DEBUG_L2S_PTR_SEL_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_DEBUG_L2S_PTR_SEL_RESERVED0_FIELD,
    &XXV_EPN_XXV_EPN_DEBUG_L2S_PTR_SEL_CFGL2SDEBUGPTRSEL_FIELD,
    &XXV_EPN_XXV_EPN_DEBUG_L2S_PTR_SEL_RESERVED1_FIELD,
    &XXV_EPN_XXV_EPN_DEBUG_L2S_PTR_SEL_L2SDEBUGPTRSTATE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_DEBUG_L2S_PTR_SEL_REG = 
{
    "XXV_EPN_DEBUG_L2S_PTR_SEL",
#if RU_INCLUDE_DESC
    "XXV_EPN_DEBUG_L2S_PTR_SEL Register",
    "",
#endif
    XXV_EPN_XXV_EPN_DEBUG_L2S_PTR_SEL_REG_OFFSET,
    0,
    0,
    397,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    4,
    XXV_EPN_XXV_EPN_DEBUG_L2S_PTR_SEL_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_BBH_STATUS_FIFO_OVERFLOW
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_BBH_STATUS_FIFO_OVERFLOW_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_BBH_STATUS_FIFO_OVERFLOW_UTXBBHSTATUSFIFOOVERFLOW_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_BBH_STATUS_FIFO_OVERFLOW_REG = 
{
    "XXV_EPN_BBH_STATUS_FIFO_OVERFLOW",
#if RU_INCLUDE_DESC
    "XXV_EPN_BBH_STATUS_FIFO_OVERFLOW Register",
    "Indicates which BBH queue status interface event FIFOs have overflowed."
    "Note: These bits are used for debug only.",
#endif
    XXV_EPN_XXV_EPN_BBH_STATUS_FIFO_OVERFLOW_REG_OFFSET,
    0,
    0,
    398,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_BBH_STATUS_FIFO_OVERFLOW_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_RESET_L1_ACCUMULATOR
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_RESET_L1_ACCUMULATOR_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_RESET_L1_ACCUMULATOR_CFGL1SCLRACUM_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_RESET_L1_ACCUMULATOR_REG = 
{
    "XXV_EPN_RESET_L1_ACCUMULATOR",
#if RU_INCLUDE_DESC
    "XXV_EPN_RESET_L1_ACCUMULATOR Register",
    "This register allows resetting of the L1 accumulators.",
#endif
    XXV_EPN_XXV_EPN_RESET_L1_ACCUMULATOR_REG_OFFSET,
    0,
    0,
    399,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_RESET_L1_ACCUMULATOR_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_L1_ACCUMULATOR_SEL
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_L1_ACCUMULATOR_SEL_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_L1_ACCUMULATOR_SEL_RESERVED0_FIELD,
    &XXV_EPN_XXV_EPN_L1_ACCUMULATOR_SEL_CFGL1SUVASIZESEL_FIELD,
    &XXV_EPN_XXV_EPN_L1_ACCUMULATOR_SEL_CFGL1SSVASIZESEL_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_L1_ACCUMULATOR_SEL_REG = 
{
    "XXV_EPN_L1_ACCUMULATOR_SEL",
#if RU_INCLUDE_DESC
    "XXV_EPN_L1_ACCUMULATOR_SEL Register",
    "This register selects which virtual accumulator sizes are reported.",
#endif
    XXV_EPN_XXV_EPN_L1_ACCUMULATOR_SEL_REG_OFFSET,
    0,
    0,
    400,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    XXV_EPN_XXV_EPN_L1_ACCUMULATOR_SEL_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_L2S_FLUSH_CONFIG
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_L2S_FLUSH_CONFIG_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_L2S_FLUSH_CONFIG_CFGFLUSHL2SEN_FIELD,
    &XXV_EPN_XXV_EPN_L2S_FLUSH_CONFIG_FLUSHL2SDONE_FIELD,
    &XXV_EPN_XXV_EPN_L2S_FLUSH_CONFIG_RESERVED0_FIELD,
    &XXV_EPN_XXV_EPN_L2S_FLUSH_CONFIG_CFGFLUSHL2SSEL_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_L2S_FLUSH_CONFIG_REG = 
{
    "XXV_EPN_L2S_FLUSH_CONFIG",
#if RU_INCLUDE_DESC
    "XXV_EPN_L2S_FLUSH_CONFIG Register",
    "Provides a mechanism to flush an L2 queue. The associated LLID index"
    "must be upstream disabled (including waiting for the upstream LLID"
    "index enable feedback confirmation) before starting the flush"
    "mechanism. Once an LLID index has been disabled, the L2 queues that"
    "comprise it may be flushed one at a time via this register. A flush is"
    "started by writing the cfgFlushL2sSel field and setting the"
    "cfgFlushL2sEn bit. The flushL2sDone bit will be set by the hardware"
    "when the selected L2 queue has been flushed.  Note: Do not change the"
    "cfgFlushL2sSel value unless both \"flushL2sDone\" and \"cfgFlushL2sEn\" are"
    "low.",
#endif
    XXV_EPN_XXV_EPN_L2S_FLUSH_CONFIG_REG_OFFSET,
    0,
    0,
    401,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    4,
    XXV_EPN_XXV_EPN_L2S_FLUSH_CONFIG_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_RESET_L2_RPT_FIFO
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_RESET_L2_RPT_FIFO_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_RESET_L2_RPT_FIFO_CFGL2SCLRQUE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_RESET_L2_RPT_FIFO_REG = 
{
    "XXV_EPN_RESET_L2_RPT_FIFO",
#if RU_INCLUDE_DESC
    "XXV_EPN_RESET_L2_RPT_FIFO Register",
    "This register allows resetting of the L2 Report FIFO pointers. The"
    "corresponding L2 accumulators are also cleared.",
#endif
    XXV_EPN_XXV_EPN_RESET_L2_RPT_FIFO_REG_OFFSET,
    0,
    0,
    402,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_RESET_L2_RPT_FIFO_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_DATA_PORT_COMMAND
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_DATA_PORT_COMMAND_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_DATA_PORT_COMMAND_DPORTBUSY_FIELD,
    &XXV_EPN_XXV_EPN_DATA_PORT_COMMAND_RESERVED0_FIELD,
    &XXV_EPN_XXV_EPN_DATA_PORT_COMMAND_DPORTSELECT_FIELD,
    &XXV_EPN_XXV_EPN_DATA_PORT_COMMAND_RESERVED1_FIELD,
    &XXV_EPN_XXV_EPN_DATA_PORT_COMMAND_DPORTCONTROL_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_DATA_PORT_COMMAND_REG = 
{
    "XXV_EPN_DATA_PORT_COMMAND",
#if RU_INCLUDE_DESC
    "XXV_EPN_DATA_PORT_COMMAND Register",
    "This set of registers allows processor access to RAMs controlled by the"
    "modules in the EPON block. Data Port Control indicates whether a read"
    "or write access is occurring. Data Port Select indicates which RAM is"
    "being accessed. Writing to the Data Port Command register (offset 0)"
    "initiates the memory access."
    "The processor may only access the Downstream Statistics RAM and"
    "Upstream Statistics RAM during run time. Accessing the L2 queue RAM may"
    "cause the EPON to fail in an unknown and random way."
    "The flow for a write operation is as follows."
    "1. Check if the Data Port Interrupt is ready."
    "2. Update the Data Port Address register."
    "3. Update the Data Port Data register"
    "4. Update the Data Port Command register. Write a \"1\" to the Data"
    "Port Control and the RAM's index into the Data Port Select."
    "5. The operation is completed when the Data Port Interrupt is"
    "ready again."
    "The flow for a read operation is as follows."
    "1. Check if the Data Port Interrupt is ready."
    "2. Update the Data Port Address register."
    "3. Update the Data Port Command register. Write a \"0\" to the Data"
    "Port Control and the RAM's index into the Data Port Select."
    "4. Check to see if the Data Port Interrupt is read."
    "5. Read the Data Port Data register to get the operation's"
    "results."
    ""
    "RAM Name  RAM Size AutoInit?"
    "L2 Queue RAM  2048 x 25 No",
#endif
    XXV_EPN_XXV_EPN_DATA_PORT_COMMAND_REG_OFFSET,
    0,
    0,
    403,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    5,
    XXV_EPN_XXV_EPN_DATA_PORT_COMMAND_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_DATA_PORT_ADDRESS
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_DATA_PORT_ADDRESS_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_DATA_PORT_ADDRESS_RESERVED0_FIELD,
    &XXV_EPN_XXV_EPN_DATA_PORT_ADDRESS_DPORTADDR_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_DATA_PORT_ADDRESS_REG = 
{
    "XXV_EPN_DATA_PORT_ADDRESS",
#if RU_INCLUDE_DESC
    "XXV_EPN_DATA_PORT_ADDRESS Register",
    "",
#endif
    XXV_EPN_XXV_EPN_DATA_PORT_ADDRESS_REG_OFFSET,
    0,
    0,
    404,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    XXV_EPN_XXV_EPN_DATA_PORT_ADDRESS_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_DATA_PORT_DATA_0
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_DATA_PORT_DATA_0_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_DATA_PORT_DATA_0_DPORTDATA0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_DATA_PORT_DATA_0_REG = 
{
    "XXV_EPN_DATA_PORT_DATA_0",
#if RU_INCLUDE_DESC
    "XXV_EPN_DATA_PORT_DATA_0 Register",
    "",
#endif
    XXV_EPN_XXV_EPN_DATA_PORT_DATA_0_REG_OFFSET,
    0,
    0,
    405,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_DATA_PORT_DATA_0_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_PASS_GATES
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_PASS_GATES_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_PASS_GATES_CFGPASSMPCP_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_PASS_GATES_REG = 
{
    "XXV_EPN_PASS_GATES",
#if RU_INCLUDE_DESC
    "XXV_EPN_PASS_GATES Register",
    "",
#endif
    XXV_EPN_XXV_EPN_PASS_GATES_REG_OFFSET,
    0,
    0,
    406,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_PASS_GATES_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_FRAG_RESISUAL_SYNC
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_FRAG_RESISUAL_SYNC_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_FRAG_RESISUAL_SYNC_CFGENFRAGRESIDUALSYNC_FIELD,
    &XXV_EPN_XXV_EPN_FRAG_RESISUAL_SYNC_RESERVED0_FIELD,
    &XXV_EPN_XXV_EPN_FRAG_RESISUAL_SYNC_CFGFRAGRESIDUALSYNCTIME_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_FRAG_RESISUAL_SYNC_REG = 
{
    "XXV_EPN_FRAG_RESISUAL_SYNC",
#if RU_INCLUDE_DESC
    "XXV_EPN_FRAG_RESISUAL_SYNC Register",
    "",
#endif
    XXV_EPN_XXV_EPN_FRAG_RESISUAL_SYNC_REG_OFFSET,
    0,
    0,
    407,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    XXV_EPN_XXV_EPN_FRAG_RESISUAL_SYNC_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_SNF_MAX_SIZE
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_SNF_MAX_SIZE_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_SNF_MAX_SIZE_RESERVED0_FIELD,
    &XXV_EPN_XXV_EPN_SNF_MAX_SIZE_CFGSNFMAXSIZE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_SNF_MAX_SIZE_REG = 
{
    "XXV_EPN_SNF_MAX_SIZE",
#if RU_INCLUDE_DESC
    "XXV_EPN_SNF_MAX_SIZE Register",
    "",
#endif
    XXV_EPN_XXV_EPN_SNF_MAX_SIZE_REG_OFFSET,
    0,
    0,
    408,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    XXV_EPN_XXV_EPN_SNF_MAX_SIZE_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_DNS_CONFIG_LLID
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_DNS_CONFIG_LLID_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_DNS_CONFIG_LLID_RESERVED0_FIELD,
    &XXV_EPN_XXV_EPN_DNS_CONFIG_LLID_CFG_DNS_GRANT_EN_0_FIELD,
    &XXV_EPN_XXV_EPN_DNS_CONFIG_LLID_CFG_DNS_FCS_CHECK_DISABLE_0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_DNS_CONFIG_LLID_REG = 
{
    "XXV_EPN_DNS_CONFIG_LLID",
#if RU_INCLUDE_DESC
    "XXV_EPN_DNS_CONFIG_LLID %i Register",
    "Downstream LLIDindex 0 configuration.",
#endif
    XXV_EPN_XXV_EPN_DNS_CONFIG_LLID_REG_OFFSET,
    XXV_EPN_XXV_EPN_DNS_CONFIG_LLID_REG_RAM_CNT,
    4,
    409,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    XXV_EPN_XXV_EPN_DNS_CONFIG_LLID_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_DNS_LLID_VALUE
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_DNS_LLID_VALUE_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_DNS_LLID_VALUE_RESERVED0_FIELD,
    &XXV_EPN_XXV_EPN_DNS_LLID_VALUE_CFG_DNS_LLID_VALUE_0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_DNS_LLID_VALUE_REG = 
{
    "XXV_EPN_DNS_LLID_VALUE",
#if RU_INCLUDE_DESC
    "XXV_EPN_DNS_LLID_VALUE %i Register",
    "Downstream GATE Envelope Allocation LLID value for upstream ICF0.",
#endif
    XXV_EPN_XXV_EPN_DNS_LLID_VALUE_REG_OFFSET,
    XXV_EPN_XXV_EPN_DNS_LLID_VALUE_REG_RAM_CNT,
    4,
    410,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    XXV_EPN_XXV_EPN_DNS_LLID_VALUE_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_UPS_CONFIG_LLID
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_UPS_CONFIG_LLID_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_UPS_CONFIG_LLID_RESERVED0_FIELD,
    &XXV_EPN_XXV_EPN_UPS_CONFIG_LLID_CFG_UPS_AES_MODE_0_FIELD,
    &XXV_EPN_XXV_EPN_UPS_CONFIG_LLID_CFG_UPS_AES_EN_0_FIELD,
    &XXV_EPN_XXV_EPN_UPS_CONFIG_LLID_CFG_UPS_ICF_EN_0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_UPS_CONFIG_LLID_REG = 
{
    "XXV_EPN_UPS_CONFIG_LLID",
#if RU_INCLUDE_DESC
    "XXV_EPN_UPS_CONFIG_LLID %i Register",
    "Upstream LLIDindex 0 configuration.",
#endif
    XXV_EPN_XXV_EPN_UPS_CONFIG_LLID_REG_OFFSET,
    XXV_EPN_XXV_EPN_UPS_CONFIG_LLID_REG_RAM_CNT,
    4,
    411,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    4,
    XXV_EPN_XXV_EPN_UPS_CONFIG_LLID_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_UPS_INTERRUPT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_UPS_INTERRUPT_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_UPS_INTERRUPT_RESERVED0_FIELD,
    &XXV_EPN_XXV_EPN_UPS_INTERRUPT_UPS_SNF_QUEUE_NOT_EMPTY_0_FIELD,
    &XXV_EPN_XXV_EPN_UPS_INTERRUPT_UPS_SNF_QUEUE_EMPTY_0_FIELD,
    &XXV_EPN_XXV_EPN_UPS_INTERRUPT_CHRONO_GNT_OUT_OF_ORDER_0_FIELD,
    &XXV_EPN_XXV_EPN_UPS_INTERRUPT_CHRONO_GNT_TOO_FAR_ABORT_0_FIELD,
    &XXV_EPN_XXV_EPN_UPS_INTERRUPT_CHRONO_GNT_TIME_OUT_0_FIELD,
    &XXV_EPN_XXV_EPN_UPS_INTERRUPT_CHRONO_GNT_FULL_ABORT_0_FIELD,
    &XXV_EPN_XXV_EPN_UPS_INTERRUPT_GNT_MISSED_SLOT_0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_UPS_INTERRUPT_REG = 
{
    "XXV_EPN_UPS_INTERRUPT",
#if RU_INCLUDE_DESC
    "XXV_EPN_UPS_INTERRUPT %i Register",
    "XXV Epn LLIDindex 0 interrupts.",
#endif
    XXV_EPN_XXV_EPN_UPS_INTERRUPT_REG_OFFSET,
    XXV_EPN_XXV_EPN_UPS_INTERRUPT_REG_RAM_CNT,
    4,
    412,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    8,
    XXV_EPN_XXV_EPN_UPS_INTERRUPT_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_UPS_INTERRUPT_MASK
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_UPS_INTERRUPT_MASK_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_UPS_INTERRUPT_MASK_RESERVED0_FIELD,
    &XXV_EPN_XXV_EPN_UPS_INTERRUPT_MASK_UPS_SNF_QUEUE_NOT_EMPTY_MASK_0_FIELD,
    &XXV_EPN_XXV_EPN_UPS_INTERRUPT_MASK_UPS_SNF_QUEUE_EMPTY_MASK_0_FIELD,
    &XXV_EPN_XXV_EPN_UPS_INTERRUPT_MASK_CHRONO_GNT_OUT_OF_ORDER_INT_MASK_0_FIELD,
    &XXV_EPN_XXV_EPN_UPS_INTERRUPT_MASK_CHRONO_GNT_TOO_FAR_ABORT_INT_MASK_0_FIELD,
    &XXV_EPN_XXV_EPN_UPS_INTERRUPT_MASK_CHRONO_GNT_TIME_OUT_INT_MASK_0_FIELD,
    &XXV_EPN_XXV_EPN_UPS_INTERRUPT_MASK_CHRONO_GNT_FULL_ABORT_INT_MASK_0_FIELD,
    &XXV_EPN_XXV_EPN_UPS_INTERRUPT_MASK_GNT_MISSED_SLOT_INT_MASK_0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_UPS_INTERRUPT_MASK_REG = 
{
    "XXV_EPN_UPS_INTERRUPT_MASK",
#if RU_INCLUDE_DESC
    "XXV_EPN_UPS_INTERRUPT_MASK %i Register",
    "XXV Epn upstream interrupt mask.",
#endif
    XXV_EPN_XXV_EPN_UPS_INTERRUPT_MASK_REG_OFFSET,
    XXV_EPN_XXV_EPN_UPS_INTERRUPT_MASK_REG_RAM_CNT,
    4,
    413,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    8,
    XXV_EPN_XXV_EPN_UPS_INTERRUPT_MASK_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_DNS_FRAME_RX_INDEX
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_DNS_FRAME_RX_INDEX_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_DNS_FRAME_RX_INDEX_CNT_EPN_DNS_FRAME_RX_INDEX_0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_DNS_FRAME_RX_INDEX_REG = 
{
    "XXV_EPN_DNS_FRAME_RX_INDEX",
#if RU_INCLUDE_DESC
    "XXV_EPN_DNS_FRAME_RX_INDEX %i Register",
    "Downstream LLIDindex 0 frames received.",
#endif
    XXV_EPN_XXV_EPN_DNS_FRAME_RX_INDEX_REG_OFFSET,
    XXV_EPN_XXV_EPN_DNS_FRAME_RX_INDEX_REG_RAM_CNT,
    4,
    414,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_DNS_FRAME_RX_INDEX_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_DNS_FCS_ERROR_INDEX
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_DNS_FCS_ERROR_INDEX_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_DNS_FCS_ERROR_INDEX_CNT_EPN_DNS_FCS_ERRORS_INDEX_0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_DNS_FCS_ERROR_INDEX_REG = 
{
    "XXV_EPN_DNS_FCS_ERROR_INDEX",
#if RU_INCLUDE_DESC
    "XXV_EPN_DNS_FCS_ERROR_INDEX %i Register",
    "Downstream LLIDindex 0 FCS errors received.",
#endif
    XXV_EPN_XXV_EPN_DNS_FCS_ERROR_INDEX_REG_OFFSET,
    XXV_EPN_XXV_EPN_DNS_FCS_ERROR_INDEX_REG_RAM_CNT,
    4,
    415,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_DNS_FCS_ERROR_INDEX_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_DNS_GATES_INDEX
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_DNS_GATES_INDEX_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_DNS_GATES_INDEX_CNT_EPN_DNS_GATES_INDEX_0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_DNS_GATES_INDEX_REG = 
{
    "XXV_EPN_DNS_GATES_INDEX",
#if RU_INCLUDE_DESC
    "XXV_EPN_DNS_GATES_INDEX %i Register",
    "Downstream LLIDindex 0 gates received.",
#endif
    XXV_EPN_XXV_EPN_DNS_GATES_INDEX_REG_OFFSET,
    XXV_EPN_XXV_EPN_DNS_GATES_INDEX_REG_RAM_CNT,
    4,
    416,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_DNS_GATES_INDEX_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_DNS_OVERSIZE_INDEX
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_DNS_OVERSIZE_INDEX_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_DNS_OVERSIZE_INDEX_CNT_EPN_DNS_OVERSIZE_INDEX_0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_DNS_OVERSIZE_INDEX_REG = 
{
    "XXV_EPN_DNS_OVERSIZE_INDEX",
#if RU_INCLUDE_DESC
    "XXV_EPN_DNS_OVERSIZE_INDEX %i Register",
    "Downstream LLIDindex 0 oversize packets received.",
#endif
    XXV_EPN_XXV_EPN_DNS_OVERSIZE_INDEX_REG_OFFSET,
    XXV_EPN_XXV_EPN_DNS_OVERSIZE_INDEX_REG_RAM_CNT,
    4,
    417,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_DNS_OVERSIZE_INDEX_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_DNS_OAM_INDEX
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_DNS_OAM_INDEX_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_DNS_OAM_INDEX_CNT_EPN_DNS_OAM_INDEX_0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_DNS_OAM_INDEX_REG = 
{
    "XXV_EPN_DNS_OAM_INDEX",
#if RU_INCLUDE_DESC
    "XXV_EPN_DNS_OAM_INDEX %i Register",
    "Downstream LLIDindex 0 OAM packets received.",
#endif
    XXV_EPN_XXV_EPN_DNS_OAM_INDEX_REG_OFFSET,
    XXV_EPN_XXV_EPN_DNS_OAM_INDEX_REG_RAM_CNT,
    4,
    418,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_DNS_OAM_INDEX_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_DNS_RUNTS_INDEX
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_DNS_RUNTS_INDEX_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_DNS_RUNTS_INDEX_CNT_EPN_DNS_RUNTS_INDEX_0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_DNS_RUNTS_INDEX_REG = 
{
    "XXV_EPN_DNS_RUNTS_INDEX",
#if RU_INCLUDE_DESC
    "XXV_EPN_DNS_RUNTS_INDEX %i Register",
    "Downstream LLIDindex 0 runt packets received.",
#endif
    XXV_EPN_XXV_EPN_DNS_RUNTS_INDEX_REG_OFFSET,
    XXV_EPN_XXV_EPN_DNS_RUNTS_INDEX_REG_RAM_CNT,
    4,
    419,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_DNS_RUNTS_INDEX_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_DNS_PKT_64_INDEX
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_DNS_PKT_64_INDEX_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_DNS_PKT_64_INDEX_CNT_EPN_DNS_PKT_64_INDEX_0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_DNS_PKT_64_INDEX_REG = 
{
    "XXV_EPN_DNS_PKT_64_INDEX",
#if RU_INCLUDE_DESC
    "XXV_EPN_DNS_PKT_64_INDEX %i Register",
    "Downstream LLIDindex 0 64-byte packets received.",
#endif
    XXV_EPN_XXV_EPN_DNS_PKT_64_INDEX_REG_OFFSET,
    XXV_EPN_XXV_EPN_DNS_PKT_64_INDEX_REG_RAM_CNT,
    4,
    420,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_DNS_PKT_64_INDEX_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_DNS_PKT_65_127_INDEX
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_DNS_PKT_65_127_INDEX_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_DNS_PKT_65_127_INDEX_CNT_EPN_DNS_PKT_65_127_INDEX_0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_DNS_PKT_65_127_INDEX_REG = 
{
    "XXV_EPN_DNS_PKT_65_127_INDEX",
#if RU_INCLUDE_DESC
    "XXV_EPN_DNS_PKT_65_127_INDEX %i Register",
    "Downstream LLIDindex 0 65 to 127-byte packets received.",
#endif
    XXV_EPN_XXV_EPN_DNS_PKT_65_127_INDEX_REG_OFFSET,
    XXV_EPN_XXV_EPN_DNS_PKT_65_127_INDEX_REG_RAM_CNT,
    4,
    421,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_DNS_PKT_65_127_INDEX_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_DNS_PKT_256_511_INDEX
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_DNS_PKT_256_511_INDEX_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_DNS_PKT_256_511_INDEX_CNT_EPN_DNS_PKT_256_511_INDEX_0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_DNS_PKT_256_511_INDEX_REG = 
{
    "XXV_EPN_DNS_PKT_256_511_INDEX",
#if RU_INCLUDE_DESC
    "XXV_EPN_DNS_PKT_256_511_INDEX %i Register",
    "Downstream LLIDindex 0 256 to 511-byte packets received.",
#endif
    XXV_EPN_XXV_EPN_DNS_PKT_256_511_INDEX_REG_OFFSET,
    XXV_EPN_XXV_EPN_DNS_PKT_256_511_INDEX_REG_RAM_CNT,
    4,
    422,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_DNS_PKT_256_511_INDEX_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_DNS_PKT_512_1023_INDEX
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_DNS_PKT_512_1023_INDEX_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_DNS_PKT_512_1023_INDEX_CNT_EPN_DNS_PKT_512_1023_INDEX_0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_DNS_PKT_512_1023_INDEX_REG = 
{
    "XXV_EPN_DNS_PKT_512_1023_INDEX",
#if RU_INCLUDE_DESC
    "XXV_EPN_DNS_PKT_512_1023_INDEX %i Register",
    "Downstream LLIDindex 0 512 to 1023-byte packets received.",
#endif
    XXV_EPN_XXV_EPN_DNS_PKT_512_1023_INDEX_REG_OFFSET,
    XXV_EPN_XXV_EPN_DNS_PKT_512_1023_INDEX_REG_RAM_CNT,
    4,
    423,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_DNS_PKT_512_1023_INDEX_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_DNS_PKT_1024_2047_INDEX
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_DNS_PKT_1024_2047_INDEX_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_DNS_PKT_1024_2047_INDEX_CNT_EPN_DNS_PKT_1024_2047_INDEX_0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_DNS_PKT_1024_2047_INDEX_REG = 
{
    "XXV_EPN_DNS_PKT_1024_2047_INDEX",
#if RU_INCLUDE_DESC
    "XXV_EPN_DNS_PKT_1024_2047_INDEX %i Register",
    "Downstream LLIDindex 0 1024 to 2047-byte packets received.",
#endif
    XXV_EPN_XXV_EPN_DNS_PKT_1024_2047_INDEX_REG_OFFSET,
    XXV_EPN_XXV_EPN_DNS_PKT_1024_2047_INDEX_REG_RAM_CNT,
    4,
    424,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_DNS_PKT_1024_2047_INDEX_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_DNS_PKT_2048_4095_INDEX
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_DNS_PKT_2048_4095_INDEX_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_DNS_PKT_2048_4095_INDEX_CNT_EPN_DNS_PKT_2048_4095_INDEX_0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_DNS_PKT_2048_4095_INDEX_REG = 
{
    "XXV_EPN_DNS_PKT_2048_4095_INDEX",
#if RU_INCLUDE_DESC
    "XXV_EPN_DNS_PKT_2048_4095_INDEX %i Register",
    "Downstream LLIDindex 0 2048 to 4095-byte packets received.",
#endif
    XXV_EPN_XXV_EPN_DNS_PKT_2048_4095_INDEX_REG_OFFSET,
    XXV_EPN_XXV_EPN_DNS_PKT_2048_4095_INDEX_REG_RAM_CNT,
    4,
    425,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_DNS_PKT_2048_4095_INDEX_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_DNS_PKT_4096_8191_INDEX
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_DNS_PKT_4096_8191_INDEX_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_DNS_PKT_4096_8191_INDEX_CNT_EPN_DNS_PKT_4096_8191_INDEX_0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_DNS_PKT_4096_8191_INDEX_REG = 
{
    "XXV_EPN_DNS_PKT_4096_8191_INDEX",
#if RU_INCLUDE_DESC
    "XXV_EPN_DNS_PKT_4096_8191_INDEX %i Register",
    "Downstream LLIDindex 0 4096 to 8191-byte packets received.",
#endif
    XXV_EPN_XXV_EPN_DNS_PKT_4096_8191_INDEX_REG_OFFSET,
    XXV_EPN_XXV_EPN_DNS_PKT_4096_8191_INDEX_REG_RAM_CNT,
    4,
    426,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_DNS_PKT_4096_8191_INDEX_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_DNS_PKT_ABOVE_8191_INDEX
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_DNS_PKT_ABOVE_8191_INDEX_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_DNS_PKT_ABOVE_8191_INDEX_CNT_EPN_DNS_PKT_ABOVE_8191_INDEX_0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_DNS_PKT_ABOVE_8191_INDEX_REG = 
{
    "XXV_EPN_DNS_PKT_ABOVE_8191_INDEX",
#if RU_INCLUDE_DESC
    "XXV_EPN_DNS_PKT_ABOVE_8191_INDEX %i Register",
    "Downstream LLIDindex 0 above 8191-byte packets received.",
#endif
    XXV_EPN_XXV_EPN_DNS_PKT_ABOVE_8191_INDEX_REG_OFFSET,
    XXV_EPN_XXV_EPN_DNS_PKT_ABOVE_8191_INDEX_REG_RAM_CNT,
    4,
    427,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_DNS_PKT_ABOVE_8191_INDEX_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_UPS_BROADCAST_INDEX
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_UPS_BROADCAST_INDEX_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_UPS_BROADCAST_INDEX_CNT_EPN_UPS_BROADCAST_INDEX_0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_UPS_BROADCAST_INDEX_REG = 
{
    "XXV_EPN_UPS_BROADCAST_INDEX",
#if RU_INCLUDE_DESC
    "XXV_EPN_UPS_BROADCAST_INDEX %i Register",
    "Upstream LLIDindex 0 broadcast packets transmitted.",
#endif
    XXV_EPN_XXV_EPN_UPS_BROADCAST_INDEX_REG_OFFSET,
    XXV_EPN_XXV_EPN_UPS_BROADCAST_INDEX_REG_RAM_CNT,
    4,
    428,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_UPS_BROADCAST_INDEX_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_UPS_MULTICAST_INDEX
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_UPS_MULTICAST_INDEX_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_UPS_MULTICAST_INDEX_CNT_EPN_UPS_MULTICAST_INDEX_0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_UPS_MULTICAST_INDEX_REG = 
{
    "XXV_EPN_UPS_MULTICAST_INDEX",
#if RU_INCLUDE_DESC
    "XXV_EPN_UPS_MULTICAST_INDEX %i Register",
    "Upstream LLIDindex 0 multicast packets transmitted.",
#endif
    XXV_EPN_XXV_EPN_UPS_MULTICAST_INDEX_REG_OFFSET,
    XXV_EPN_XXV_EPN_UPS_MULTICAST_INDEX_REG_RAM_CNT,
    4,
    429,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_UPS_MULTICAST_INDEX_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_UPS_ENVELOPE_INDEX
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_UPS_ENVELOPE_INDEX_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_UPS_ENVELOPE_INDEX_CNT_EPN_UPS_ENVELOPES_INDEX_0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_UPS_ENVELOPE_INDEX_REG = 
{
    "XXV_EPN_UPS_ENVELOPE_INDEX",
#if RU_INCLUDE_DESC
    "XXV_EPN_UPS_ENVELOPE_INDEX %i Register",
    "Upstream LLIDindex 0 envelopes transmitted.",
#endif
    XXV_EPN_XXV_EPN_UPS_ENVELOPE_INDEX_REG_OFFSET,
    XXV_EPN_XXV_EPN_UPS_ENVELOPE_INDEX_REG_RAM_CNT,
    4,
    430,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_UPS_ENVELOPE_INDEX_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_UPS_PACKETS_INDEX
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_UPS_PACKETS_INDEX_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_UPS_PACKETS_INDEX_CNT_EPN_UPS_PACKETS_INDEX_0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_UPS_PACKETS_INDEX_REG = 
{
    "XXV_EPN_UPS_PACKETS_INDEX",
#if RU_INCLUDE_DESC
    "XXV_EPN_UPS_PACKETS_INDEX %i Register",
    "Upstream LLIDindex 0 packets transmitted.",
#endif
    XXV_EPN_XXV_EPN_UPS_PACKETS_INDEX_REG_OFFSET,
    XXV_EPN_XXV_EPN_UPS_PACKETS_INDEX_REG_RAM_CNT,
    4,
    431,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_UPS_PACKETS_INDEX_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_UPS_PKT_64_INDEX
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_UPS_PKT_64_INDEX_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_UPS_PKT_64_INDEX_CNT_EPN_UPS_PKT_64_INDEX_0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_UPS_PKT_64_INDEX_REG = 
{
    "XXV_EPN_UPS_PKT_64_INDEX",
#if RU_INCLUDE_DESC
    "XXV_EPN_UPS_PKT_64_INDEX %i Register",
    "Upstream LLIDindex 0 64-byte packets transmitted.",
#endif
    XXV_EPN_XXV_EPN_UPS_PKT_64_INDEX_REG_OFFSET,
    XXV_EPN_XXV_EPN_UPS_PKT_64_INDEX_REG_RAM_CNT,
    4,
    432,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_UPS_PKT_64_INDEX_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_UPS_PKT_65_127_INDEX
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_UPS_PKT_65_127_INDEX_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_UPS_PKT_65_127_INDEX_CNT_EPN_UPS_PKT_65_127_INDEX_0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_UPS_PKT_65_127_INDEX_REG = 
{
    "XXV_EPN_UPS_PKT_65_127_INDEX",
#if RU_INCLUDE_DESC
    "XXV_EPN_UPS_PKT_65_127_INDEX %i Register",
    "Upstream LLIDindex 0 65 to 127-byte packets transmitted.",
#endif
    XXV_EPN_XXV_EPN_UPS_PKT_65_127_INDEX_REG_OFFSET,
    XXV_EPN_XXV_EPN_UPS_PKT_65_127_INDEX_REG_RAM_CNT,
    4,
    433,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_UPS_PKT_65_127_INDEX_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_UPS_PKT_128_255_INDEX
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_UPS_PKT_128_255_INDEX_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_UPS_PKT_128_255_INDEX_CNT_EPN_UPS_PKT_128_255_INDEX_0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_UPS_PKT_128_255_INDEX_REG = 
{
    "XXV_EPN_UPS_PKT_128_255_INDEX",
#if RU_INCLUDE_DESC
    "XXV_EPN_UPS_PKT_128_255_INDEX %i Register",
    "Upstream LLIDindex 0 128 to 255-byte packets transmitted.",
#endif
    XXV_EPN_XXV_EPN_UPS_PKT_128_255_INDEX_REG_OFFSET,
    XXV_EPN_XXV_EPN_UPS_PKT_128_255_INDEX_REG_RAM_CNT,
    4,
    434,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_UPS_PKT_128_255_INDEX_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_UPS_PKT_256_511_INDEX
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_UPS_PKT_256_511_INDEX_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_UPS_PKT_256_511_INDEX_CNT_EPN_UPS_PKT_256_511_INDEX_0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_UPS_PKT_256_511_INDEX_REG = 
{
    "XXV_EPN_UPS_PKT_256_511_INDEX",
#if RU_INCLUDE_DESC
    "XXV_EPN_UPS_PKT_256_511_INDEX %i Register",
    "Upstream LLIDindex 0 256 to 511-byte packets transmitted.",
#endif
    XXV_EPN_XXV_EPN_UPS_PKT_256_511_INDEX_REG_OFFSET,
    XXV_EPN_XXV_EPN_UPS_PKT_256_511_INDEX_REG_RAM_CNT,
    4,
    435,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_UPS_PKT_256_511_INDEX_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_UPS_PKT_512_1023_INDEX
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_UPS_PKT_512_1023_INDEX_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_UPS_PKT_512_1023_INDEX_CNT_EPN_UPS_PKT_512_1023_INDEX_0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_UPS_PKT_512_1023_INDEX_REG = 
{
    "XXV_EPN_UPS_PKT_512_1023_INDEX",
#if RU_INCLUDE_DESC
    "XXV_EPN_UPS_PKT_512_1023_INDEX %i Register",
    "Upstream LLIDindex 0 512 to 1023-byte packets transmitted.",
#endif
    XXV_EPN_XXV_EPN_UPS_PKT_512_1023_INDEX_REG_OFFSET,
    XXV_EPN_XXV_EPN_UPS_PKT_512_1023_INDEX_REG_RAM_CNT,
    4,
    436,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_UPS_PKT_512_1023_INDEX_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_UPS_PKT_1024_2047_INDEX
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_UPS_PKT_1024_2047_INDEX_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_UPS_PKT_1024_2047_INDEX_CNT_EPN_UPS_PKT_1024_2047_INDEX_0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_UPS_PKT_1024_2047_INDEX_REG = 
{
    "XXV_EPN_UPS_PKT_1024_2047_INDEX",
#if RU_INCLUDE_DESC
    "XXV_EPN_UPS_PKT_1024_2047_INDEX %i Register",
    "Upstream LLIDindex 0 1024 to 2047-byte packets transmitted.",
#endif
    XXV_EPN_XXV_EPN_UPS_PKT_1024_2047_INDEX_REG_OFFSET,
    XXV_EPN_XXV_EPN_UPS_PKT_1024_2047_INDEX_REG_RAM_CNT,
    4,
    437,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_UPS_PKT_1024_2047_INDEX_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_UPS_PKT_2048_4095_INDEX
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_UPS_PKT_2048_4095_INDEX_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_UPS_PKT_2048_4095_INDEX_CNT_EPN_UPS_PKT_2048_4095_INDEX_0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_UPS_PKT_2048_4095_INDEX_REG = 
{
    "XXV_EPN_UPS_PKT_2048_4095_INDEX",
#if RU_INCLUDE_DESC
    "XXV_EPN_UPS_PKT_2048_4095_INDEX %i Register",
    "Upstream LLIDindex 0 2048 to 4095-byte packets transmitted.",
#endif
    XXV_EPN_XXV_EPN_UPS_PKT_2048_4095_INDEX_REG_OFFSET,
    XXV_EPN_XXV_EPN_UPS_PKT_2048_4095_INDEX_REG_RAM_CNT,
    4,
    438,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_UPS_PKT_2048_4095_INDEX_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_UPS_PKT_4096_8191_INDEX
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_UPS_PKT_4096_8191_INDEX_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_UPS_PKT_4096_8191_INDEX_CNT_EPN_UPS_PKT_4096_8191_INDEX_0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_UPS_PKT_4096_8191_INDEX_REG = 
{
    "XXV_EPN_UPS_PKT_4096_8191_INDEX",
#if RU_INCLUDE_DESC
    "XXV_EPN_UPS_PKT_4096_8191_INDEX %i Register",
    "Upstream LLIDindex 0 4096 to 8191-byte packets transmitted.",
#endif
    XXV_EPN_XXV_EPN_UPS_PKT_4096_8191_INDEX_REG_OFFSET,
    XXV_EPN_XXV_EPN_UPS_PKT_4096_8191_INDEX_REG_RAM_CNT,
    4,
    439,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_UPS_PKT_4096_8191_INDEX_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_UPS_PKT_ABOVE_8191_INDEX
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_UPS_PKT_ABOVE_8191_INDEX_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_UPS_PKT_ABOVE_8191_INDEX_CNT_EPN_UPS_PKT_ABOVE_8191_INDEX_0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_UPS_PKT_ABOVE_8191_INDEX_REG = 
{
    "XXV_EPN_UPS_PKT_ABOVE_8191_INDEX",
#if RU_INCLUDE_DESC
    "XXV_EPN_UPS_PKT_ABOVE_8191_INDEX %i Register",
    "Upstream LLIDindex 0 above 8191-byte packets transmitted.",
#endif
    XXV_EPN_XXV_EPN_UPS_PKT_ABOVE_8191_INDEX_REG_OFFSET,
    XXV_EPN_XXV_EPN_UPS_PKT_ABOVE_8191_INDEX_REG_RAM_CNT,
    4,
    440,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_UPS_PKT_ABOVE_8191_INDEX_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_UPS_GLID_BURST_LIMIT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_UPS_GLID_BURST_LIMIT_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_UPS_GLID_BURST_LIMIT_RESERVED0_FIELD,
    &XXV_EPN_XXV_EPN_UPS_GLID_BURST_LIMIT_CFG_GLID_BURST_LIMIT_0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_UPS_GLID_BURST_LIMIT_REG = 
{
    "XXV_EPN_UPS_GLID_BURST_LIMIT",
#if RU_INCLUDE_DESC
    "XXV_EPN_UPS_GLID_BURST_LIMIT %i Register",
    "Upstream GLID burst limit weight for ICF 0.",
#endif
    XXV_EPN_XXV_EPN_UPS_GLID_BURST_LIMIT_REG_OFFSET,
    XXV_EPN_XXV_EPN_UPS_GLID_BURST_LIMIT_REG_RAM_CNT,
    4,
    441,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    XXV_EPN_XXV_EPN_UPS_GLID_BURST_LIMIT_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_UPS_L1S_SHP_CONFIG
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_UPS_L1S_SHP_CONFIG_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_UPS_L1S_SHP_CONFIG_RESERVED0_FIELD,
    &XXV_EPN_XXV_EPN_UPS_L1S_SHP_CONFIG_CFGSHPRATE0_FIELD,
    &XXV_EPN_XXV_EPN_UPS_L1S_SHP_CONFIG_CFGSHPBSTSIZE0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_UPS_L1S_SHP_CONFIG_REG = 
{
    "XXV_EPN_UPS_L1S_SHP_CONFIG",
#if RU_INCLUDE_DESC
    "XXV_EPN_UPS_L1S_SHP_CONFIG %i Register",
    "This register configures upstream shaper 8. There are 32 shapers"
    "available for shaping upstream traffic. The cfgShpEn bits are bit wise"
    "selects for enabling shaping of the associated queues. Each shaper can"
    "have shaping enabled on select queues or on all of the queues. If the"
    "bit is set, the corresponding shaper will be used for shaping credits"
    "and control of its associated queue. The cfgShpRate and cfgMaxBstSize"
    "define the shaping. The cfgShpRate value represents the number of bytes"
    "that are added to the shaper's byte credit accumulator each clock"
    "cycle. The maximum burst size is in units of 256 bytes.",
#endif
    XXV_EPN_XXV_EPN_UPS_L1S_SHP_CONFIG_REG_OFFSET,
    XXV_EPN_XXV_EPN_UPS_L1S_SHP_CONFIG_REG_RAM_CNT,
    4,
    442,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    XXV_EPN_XXV_EPN_UPS_L1S_SHP_CONFIG_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_UPS_L1S_SHP_QUE_EN
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_UPS_L1S_SHP_QUE_EN_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_UPS_L1S_SHP_QUE_EN_CFGSHPEN0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_UPS_L1S_SHP_QUE_EN_REG = 
{
    "XXV_EPN_UPS_L1S_SHP_QUE_EN",
#if RU_INCLUDE_DESC
    "XXV_EPN_UPS_L1S_SHP_QUE_EN %i Register",
    "The bit wise selects for enabling shaping of the associated queues."
    "Each shaper can have shaping enabled on select queues or on all of the"
    "queues. If the bit is set, the corresponding shaper will be used for"
    "shaping credits and control of its associated queue.",
#endif
    XXV_EPN_XXV_EPN_UPS_L1S_SHP_QUE_EN_REG_OFFSET,
    XXV_EPN_XXV_EPN_UPS_L1S_SHP_QUE_EN_REG_RAM_CNT,
    4,
    443,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_UPS_L1S_SHP_QUE_EN_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_UPS_L1S_SHP_QUE_MASK
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_UPS_L1S_SHP_QUE_MASK_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_UPS_L1S_SHP_QUE_MASK_CFGSHPMASK0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_UPS_L1S_SHP_QUE_MASK_REG = 
{
    "XXV_EPN_UPS_L1S_SHP_QUE_MASK",
#if RU_INCLUDE_DESC
    "XXV_EPN_UPS_L1S_SHP_QUE_MASK %i Register",
    "This register allows the effects of the upstream shaper 8 to be masked."
    "When multiple priority queues point to a common shaping bucket, the"
    "low priority traffic can use all the credits prior to a high priority"
    "frame arriving. The high priority would then incur additional latency"
    "waiting for credits to accrue. This adds undesirable delay to the data"
    "path. This feature separates the queues that apply credit to a shaper"
    "and those that are masked by the shaper. The Shaping function has an"
    "input that credits the shaping bucket when a frame is sent. It also has"
    "an output that masks a queue from being eligible to transmit when the"
    "shaping rate is violated. In this case the low priority queue will both"
    "credit and be masked by the shaper as typically done. The high priority"
    "on the other hand will credit the shaper, but not be limited by it. The"
    "shaper will then be allowed to go into a deficit. In most cases the"
    "high priority is a small portion of the total bandwidth. In some cases"
    "however it may be desired to limit the high priority traffic with a"
    "different shaper.",
#endif
    XXV_EPN_XXV_EPN_UPS_L1S_SHP_QUE_MASK_REG_OFFSET,
    XXV_EPN_XXV_EPN_UPS_L1S_SHP_QUE_MASK_REG_RAM_CNT,
    4,
    444,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    XXV_EPN_XXV_EPN_UPS_L1S_SHP_QUE_MASK_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_UPS_L2S_QUE_CONFIG
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_UPS_L2S_QUE_CONFIG_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_UPS_L2S_QUE_CONFIG_RESERVED0_FIELD,
    &XXV_EPN_XXV_EPN_UPS_L2S_QUE_CONFIG_CFGL2SQUEEND0_FIELD,
    &XXV_EPN_XXV_EPN_UPS_L2S_QUE_CONFIG_RESERVED1_FIELD,
    &XXV_EPN_XXV_EPN_UPS_L2S_QUE_CONFIG_CFGL2SQUESTART0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_UPS_L2S_QUE_CONFIG_REG = 
{
    "XXV_EPN_UPS_L2S_QUE_CONFIG",
#if RU_INCLUDE_DESC
    "XXV_EPN_UPS_L2S_QUE_CONFIG %i Register",
    "This registers configures the base addresses of the L2 structure."
    "Internally the least significant two bits are treated as constants: The"
    "two least significant start address bits are 0 and the two least"
    "significant end address bits are 1. Therefore the queue base addresses"
    "cannot be read directly from the register contents without performing"
    "some mental gymnastics. Try to picture a 2-bit left shift and stuff"
    "operation. The base address granularity is 4 entries. The maximum size"
    "of all LLID allocation is 2048 entries."
    "Note: This register cannot be programmed \"on-the-fly\". The queue"
    "start/end address values should be changed only when its associated"
    "clear L2 report FIFO\" bit is set.",
#endif
    XXV_EPN_XXV_EPN_UPS_L2S_QUE_CONFIG_REG_OFFSET,
    XXV_EPN_XXV_EPN_UPS_L2S_QUE_CONFIG_REG_RAM_CNT,
    4,
    445,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    4,
    XXV_EPN_XXV_EPN_UPS_L2S_QUE_CONFIG_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: XXV_EPN_XXV_EPN_QUEUE_LLID_MAP
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XXV_EPN_XXV_EPN_QUEUE_LLID_MAP_FIELDS[] =
{
    &XXV_EPN_XXV_EPN_QUEUE_LLID_MAP_RESERVED0_FIELD,
    &XXV_EPN_XXV_EPN_QUEUE_LLID_MAP_CFGQUELLIDMAP0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XXV_EPN_XXV_EPN_QUEUE_LLID_MAP_REG = 
{
    "XXV_EPN_QUEUE_LLID_MAP",
#if RU_INCLUDE_DESC
    "XXV_EPN_QUEUE_LLID_MAP %i Register",
    "Mapping of L2 FIFO.",
#endif
    XXV_EPN_XXV_EPN_QUEUE_LLID_MAP_REG_OFFSET,
    XXV_EPN_XXV_EPN_QUEUE_LLID_MAP_REG_RAM_CNT,
    4,
    446,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    XXV_EPN_XXV_EPN_QUEUE_LLID_MAP_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Block: XXV_EPN
 ******************************************************************************/
static const ru_reg_rec *XXV_EPN_REGS[] =
{
    &XXV_EPN_XXV_EPN_SPARE_REG,
    &XXV_EPN_XXV_EPN_BLOCK_INT_REG,
    &XXV_EPN_XXV_EPN_BLOCK_INT_MASK_REG,
    &XXV_EPN_XXV_EPN_RAM_ECC_INT_REG,
    &XXV_EPN_XXV_EPN_RAM_ECC_INT_MASK_REG,
    &XXV_EPN_XXV_EPN_CONFIG_REG,
    &XXV_EPN_XXV_EPN_DNS_CONFIG_REG,
    &XXV_EPN_XXV_EPN_DNS_MPCP_TIME_OUT_REG,
    &XXV_EPN_XXV_EPN_UPS_PLID_VALUE_REG,
    &XXV_EPN_XXV_EPN_UPS_MLID_VALUE_REG,
    &XXV_EPN_XXV_EPN_BROADCAST_LLID_VALUE_REG,
    &XXV_EPN_XXV_EPN_BROADCAST_MLID_VALUE_REG,
    &XXV_EPN_XXV_EPN_BROADCAST_PLID_VALUE_REG,
    &XXV_EPN_XXV_EPN_UPS_REPORT_TIME_OUT_REG,
    &XXV_EPN_XXV_EPN_GNT_START_MARGIN_REG,
    &XXV_EPN_XXV_EPN_MIN_GNT_START_MARGIN_REG,
    &XXV_EPN_XXV_EPN_DISCOVERY_OFFSET_REG,
    &XXV_EPN_XXV_EPN_DISCOVERY_QUEUE_REG,
    &XXV_EPN_XXV_EPN_DISCOVERY_SIZE_REG,
    &XXV_EPN_XXV_EPN_DISCOVERY_RSSI_VALUE_REG,
    &XXV_EPN_XXV_EPN_PLID_GATE_MPCP_RX_TIME_REG,
    &XXV_EPN_XXV_EPN_PLID_GATE_MPCP_CORRECTION_REG,
    &XXV_EPN_XXV_EPN_PLID_GATE_MPCP_TIME_REG,
    &XXV_EPN_XXV_EPN_DN_TS_OFFSET_LO_REG,
    &XXV_EPN_XXV_EPN_DN_TS_OFFSET_HI_REG,
    &XXV_EPN_XXV_EPN_DN_1588_TIMESTAMP_LO_REG,
    &XXV_EPN_XXV_EPN_DN_1588_TIMESTAMP_HI_REG,
    &XXV_EPN_XXV_EPN_RPT_DA_LO_REG,
    &XXV_EPN_XXV_EPN_RPT_DA_HI_REG,
    &XXV_EPN_XXV_EPN_RPT_SA_LO_REG,
    &XXV_EPN_XXV_EPN_RPT_SA_HI_REG,
    &XXV_EPN_XXV_EPN_CNT_DISCOVERY_GATES_PROCESSED_REG,
    &XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_BYTES_LOWER_REG,
    &XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_BYTES_SHADOW_REG,
    &XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_BYTES_UPPER_REG,
    &XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_PACKETS_REG,
    &XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_FCS_ERRORS_REG,
    &XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_GATES_REG,
    &XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_OVERSIZE_REG,
    &XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_RUNTS_REG,
    &XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_OAM_REG,
    &XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_64_REG,
    &XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_65_127_REG,
    &XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_128_255_REG,
    &XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_256_511_REG,
    &XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_512_1023_REG,
    &XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_1024_2047_REG,
    &XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_2048_4095_REG,
    &XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_4096_8191_REG,
    &XXV_EPN_XXV_EPN_CNT_DNS_UNMAPPED_ABOVE_8191_REG,
    &XXV_EPN_XXV_EPN_CNT_UPS_BURSTS_REG,
    &XXV_EPN_XXV_EPN_CNT_UPS_REPORTS_REG,
    &XXV_EPN_XXV_EPN_CNT_UPS_OAM_REG,
    &XXV_EPN_XXV_EPN_XXVIF_EVENTS_INT_REG,
    &XXV_EPN_XXV_EPN_XXVIF_EVENTS_INT_MASK_REG,
    &XXV_EPN_XXV_XXVIF_EPN_EVENTS_INT_REG,
    &XXV_EPN_XXV_XXVIF_EPN_EVENTS_INT_MASK_REG,
    &XXV_EPN_XXV_DRX_GNT_STATES_INT_REG,
    &XXV_EPN_XXV_DRX_GNT_STATES_INT_MASK_REG,
    &XXV_EPN_XXV_DRX_STATES_INT_REG,
    &XXV_EPN_XXV_DRX_STATES_INT_MASK_REG,
    &XXV_EPN_XXV_UTX_STATES_INT_REG,
    &XXV_EPN_XXV_UTX_STATES_INT_MASK_REG,
    &XXV_EPN_XXV_EPN_CFG_MPCP_TIME_STAMP_CORRECTIONS_REG,
    &XXV_EPN_XXV_EPN_CFG_MPCP_TIME_OFFSET_ALARM_THRESHOLD_REG,
    &XXV_EPN_XXV_EPN_CFG_UPSTREAM_PER_PACKET_OVERHEAD_REG,
    &XXV_EPN_XXV_EPN_CFG_PAUSE_FRAME_PROCESSING_REG,
    &XXV_EPN_XXV_EPN_CFG_TX_PAUSE_TIME_REG,
    &XXV_EPN_XXV_EPN_CFG_TX_PAUSE_REFRESH_TIME_REG,
    &XXV_EPN_XXV_EPN_CFG_PFC_FRAME_PROCESSING_REG,
    &XXV_EPN_XXV_EPN_CFG_TX_PFC_XOFF_TIME_REG,
    &XXV_EPN_XXV_EPN_CFG_TX_PFC_REFRESH_TIME_REG,
    &XXV_EPN_XXV_EPN_RX_MAC_CTL_SA_LO_REG,
    &XXV_EPN_XXV_EPN_RX_MAC_CTL_SA_HI_REG,
    &XXV_EPN_XXV_EPN_PFC_XOFF_INT_REG,
    &XXV_EPN_XXV_EPN_PFC_XOFF__MASK_REG,
    &XXV_EPN_XXV_EPN_FRAG_MIN_PKT_LEN_REG,
    &XXV_EPN_XXV_EPN_GLID_QUE_EN_0_REG,
    &XXV_EPN_XXV_EPN_GLID_QUE_EN_1_REG,
    &XXV_EPN_XXV_EPN_GLID_LINK_ID_0_REG,
    &XXV_EPN_XXV_EPN_GLID_LINK_ID_1_REG,
    &XXV_EPN_XXV_UTX_STATES_HI_INT_REG,
    &XXV_EPN_XXV_UTX_STATES_INT_HI_MASK_REG,
    &XXV_EPN_XXV_EPN_CALCULATED_SYNC_PATTERN_HASH_REG,
    &XXV_EPN_XXV_EPN_SYNC_PATTERN_HASH_REG,
    &XXV_EPN_XXV_EPN_DRX_CHANNEL_MAP_REG,
    &XXV_EPN_XXV_EPN_TX_L2S_QUE_EMPTY_REG,
    &XXV_EPN_XXV_EPN_TX_L2S_QUE_FULL_REG,
    &XXV_EPN_XXV_EPN_L1_SVA_OVERFLOW_REG,
    &XXV_EPN_XXV_EPN_L1_UVA_OVERFLOW_REG,
    &XXV_EPN_XXV_EPN_L1_SVA_BYTES_REG,
    &XXV_EPN_XXV_EPN_L1_UVA_BYTES_REG,
    &XXV_EPN_XXV_EPN_TX_L1S_SHP_DQU_EMPTY_REG,
    &XXV_EPN_XXV_EPN_TX_L1S_UNSHAPED_EMPTY_REG,
    &XXV_EPN_XXV_EPN_TX_L2S_QUE_STOPPED_REG,
    &XXV_EPN_XXV_EPN_DEBUG_L2S_PTR_SEL_REG,
    &XXV_EPN_XXV_EPN_BBH_STATUS_FIFO_OVERFLOW_REG,
    &XXV_EPN_XXV_EPN_RESET_L1_ACCUMULATOR_REG,
    &XXV_EPN_XXV_EPN_L1_ACCUMULATOR_SEL_REG,
    &XXV_EPN_XXV_EPN_L2S_FLUSH_CONFIG_REG,
    &XXV_EPN_XXV_EPN_RESET_L2_RPT_FIFO_REG,
    &XXV_EPN_XXV_EPN_DATA_PORT_COMMAND_REG,
    &XXV_EPN_XXV_EPN_DATA_PORT_ADDRESS_REG,
    &XXV_EPN_XXV_EPN_DATA_PORT_DATA_0_REG,
    &XXV_EPN_XXV_EPN_PASS_GATES_REG,
    &XXV_EPN_XXV_EPN_FRAG_RESISUAL_SYNC_REG,
    &XXV_EPN_XXV_EPN_SNF_MAX_SIZE_REG,
    &XXV_EPN_XXV_EPN_DNS_CONFIG_LLID_REG,
    &XXV_EPN_XXV_EPN_DNS_LLID_VALUE_REG,
    &XXV_EPN_XXV_EPN_UPS_CONFIG_LLID_REG,
    &XXV_EPN_XXV_EPN_UPS_INTERRUPT_REG,
    &XXV_EPN_XXV_EPN_UPS_INTERRUPT_MASK_REG,
    &XXV_EPN_XXV_EPN_DNS_FRAME_RX_INDEX_REG,
    &XXV_EPN_XXV_EPN_DNS_FCS_ERROR_INDEX_REG,
    &XXV_EPN_XXV_EPN_DNS_GATES_INDEX_REG,
    &XXV_EPN_XXV_EPN_DNS_OVERSIZE_INDEX_REG,
    &XXV_EPN_XXV_EPN_DNS_OAM_INDEX_REG,
    &XXV_EPN_XXV_EPN_DNS_RUNTS_INDEX_REG,
    &XXV_EPN_XXV_EPN_DNS_PKT_64_INDEX_REG,
    &XXV_EPN_XXV_EPN_DNS_PKT_65_127_INDEX_REG,
    &XXV_EPN_XXV_EPN_DNS_PKT_256_511_INDEX_REG,
    &XXV_EPN_XXV_EPN_DNS_PKT_512_1023_INDEX_REG,
    &XXV_EPN_XXV_EPN_DNS_PKT_1024_2047_INDEX_REG,
    &XXV_EPN_XXV_EPN_DNS_PKT_2048_4095_INDEX_REG,
    &XXV_EPN_XXV_EPN_DNS_PKT_4096_8191_INDEX_REG,
    &XXV_EPN_XXV_EPN_DNS_PKT_ABOVE_8191_INDEX_REG,
    &XXV_EPN_XXV_EPN_UPS_BROADCAST_INDEX_REG,
    &XXV_EPN_XXV_EPN_UPS_MULTICAST_INDEX_REG,
    &XXV_EPN_XXV_EPN_UPS_ENVELOPE_INDEX_REG,
    &XXV_EPN_XXV_EPN_UPS_PACKETS_INDEX_REG,
    &XXV_EPN_XXV_EPN_UPS_PKT_64_INDEX_REG,
    &XXV_EPN_XXV_EPN_UPS_PKT_65_127_INDEX_REG,
    &XXV_EPN_XXV_EPN_UPS_PKT_128_255_INDEX_REG,
    &XXV_EPN_XXV_EPN_UPS_PKT_256_511_INDEX_REG,
    &XXV_EPN_XXV_EPN_UPS_PKT_512_1023_INDEX_REG,
    &XXV_EPN_XXV_EPN_UPS_PKT_1024_2047_INDEX_REG,
    &XXV_EPN_XXV_EPN_UPS_PKT_2048_4095_INDEX_REG,
    &XXV_EPN_XXV_EPN_UPS_PKT_4096_8191_INDEX_REG,
    &XXV_EPN_XXV_EPN_UPS_PKT_ABOVE_8191_INDEX_REG,
    &XXV_EPN_XXV_EPN_UPS_GLID_BURST_LIMIT_REG,
    &XXV_EPN_XXV_EPN_UPS_L1S_SHP_CONFIG_REG,
    &XXV_EPN_XXV_EPN_UPS_L1S_SHP_QUE_EN_REG,
    &XXV_EPN_XXV_EPN_UPS_L1S_SHP_QUE_MASK_REG,
    &XXV_EPN_XXV_EPN_UPS_L2S_QUE_CONFIG_REG,
    &XXV_EPN_XXV_EPN_QUEUE_LLID_MAP_REG,
};

static unsigned long XXV_EPN_ADDRS[] =
{
    0x8022a000,
};

const ru_block_rec XXV_EPN_BLOCK = 
{
    "XXV_EPN",
    XXV_EPN_ADDRS,
    1,
    145,
    XXV_EPN_REGS
};

/* End of file XXV_ONU_XXV_EPN.c */
