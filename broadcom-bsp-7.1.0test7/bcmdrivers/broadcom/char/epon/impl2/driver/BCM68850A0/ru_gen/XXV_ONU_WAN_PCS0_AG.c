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
 * Field: WAN_PCS0_XXV_PCS_SOFT_RESET_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_SOFT_RESET_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_PCS0_XXV_PCS_SOFT_RESET_RESERVED0_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_SOFT_RESET_RESERVED0_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_SOFT_RESET_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_SOFT_RESET_XXV_PCS_RX_COMMON_RST_N
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_SOFT_RESET_XXV_PCS_RX_COMMON_RST_N_FIELD =
{
    "XXV_PCS_RX_COMMON_RST_N",
#if RU_INCLUDE_DESC
    "",
    "Soft reset for the common logic between PCS RX PON and RX AE, lane"
    "should be configured before this reset is released",
#endif
    WAN_PCS0_XXV_PCS_SOFT_RESET_XXV_PCS_RX_COMMON_RST_N_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_SOFT_RESET_XXV_PCS_RX_COMMON_RST_N_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_SOFT_RESET_XXV_PCS_RX_COMMON_RST_N_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_SOFT_RESET_RESERVED1
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_SOFT_RESET_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_PCS0_XXV_PCS_SOFT_RESET_RESERVED1_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_SOFT_RESET_RESERVED1_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_SOFT_RESET_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_SOFT_RESET_XXV_PCS_TX_RST_N
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_SOFT_RESET_XXV_PCS_TX_RST_N_FIELD =
{
    "XXV_PCS_TX_RST_N",
#if RU_INCLUDE_DESC
    "",
    "Soft reset for the PCS TX, lane should be configured before this"
    "reset is released",
#endif
    WAN_PCS0_XXV_PCS_SOFT_RESET_XXV_PCS_TX_RST_N_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_SOFT_RESET_XXV_PCS_TX_RST_N_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_SOFT_RESET_XXV_PCS_TX_RST_N_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_SOFT_RESET_RESERVED2
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_SOFT_RESET_RESERVED2_FIELD =
{
    "RESERVED2",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_PCS0_XXV_PCS_SOFT_RESET_RESERVED2_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_SOFT_RESET_RESERVED2_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_SOFT_RESET_RESERVED2_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_SOFT_RESET_XXV_PCS_RX_AE_RST_N
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_SOFT_RESET_XXV_PCS_RX_AE_RST_N_FIELD =
{
    "XXV_PCS_RX_AE_RST_N",
#if RU_INCLUDE_DESC
    "",
    "Soft reset for the PCS AE RX, lane should be configured before this"
    "reset is released",
#endif
    WAN_PCS0_XXV_PCS_SOFT_RESET_XXV_PCS_RX_AE_RST_N_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_SOFT_RESET_XXV_PCS_RX_AE_RST_N_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_SOFT_RESET_XXV_PCS_RX_AE_RST_N_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_SOFT_RESET_RESERVED3
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_SOFT_RESET_RESERVED3_FIELD =
{
    "RESERVED3",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_PCS0_XXV_PCS_SOFT_RESET_RESERVED3_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_SOFT_RESET_RESERVED3_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_SOFT_RESET_RESERVED3_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_SOFT_RESET_XXV_PCS_RX_RST_N
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_SOFT_RESET_XXV_PCS_RX_RST_N_FIELD =
{
    "XXV_PCS_RX_RST_N",
#if RU_INCLUDE_DESC
    "",
    "Soft reset for the PCS RX, lane should be configured before this"
    "reset is released",
#endif
    WAN_PCS0_XXV_PCS_SOFT_RESET_XXV_PCS_RX_RST_N_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_SOFT_RESET_XXV_PCS_RX_RST_N_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_SOFT_RESET_XXV_PCS_RX_RST_N_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_INT_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_INT_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_PCS0_XXV_PCS_RX_INT_RESERVED0_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_INT_RESERVED0_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_INT_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_INT_INT_NO_SBD_IN_GNT_WINDOW
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_INT_INT_NO_SBD_IN_GNT_WINDOW_FIELD =
{
    "INT_NO_SBD_IN_GNT_WINDOW",
#if RU_INCLUDE_DESC
    "",
    "No SBD found within the burst window provided by the MAC."
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_PCS0_XXV_PCS_RX_INT_INT_NO_SBD_IN_GNT_WINDOW_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_INT_INT_NO_SBD_IN_GNT_WINDOW_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_INT_INT_NO_SBD_IN_GNT_WINDOW_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_INT_INT_NO_EBD_AFTER_SBD_IN_WINDOW
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_INT_INT_NO_EBD_AFTER_SBD_IN_WINDOW_FIELD =
{
    "INT_NO_EBD_AFTER_SBD_IN_WINDOW",
#if RU_INCLUDE_DESC
    "",
    "No EBD after valid SBD found within the burst window provided by the"
    "MAC."
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_PCS0_XXV_PCS_RX_INT_INT_NO_EBD_AFTER_SBD_IN_WINDOW_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_INT_INT_NO_EBD_AFTER_SBD_IN_WINDOW_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_INT_INT_NO_EBD_AFTER_SBD_IN_WINDOW_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_INT_INTXXVPCSRXTESTPSUDOERR
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_INT_INTXXVPCSRXTESTPSUDOERR_FIELD =
{
    "INTXXVPCSRXTESTPSUDOERR",
#if RU_INCLUDE_DESC
    "",
    "Test pattern psudo error found."
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_PCS0_XXV_PCS_RX_INT_INTXXVPCSRXTESTPSUDOERR_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_INT_INTXXVPCSRXTESTPSUDOERR_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_INT_INTXXVPCSRXTESTPSUDOERR_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_INT_INTXXVPCSRXTESTPSUDOLOCK
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_INT_INTXXVPCSRXTESTPSUDOLOCK_FIELD =
{
    "INTXXVPCSRXTESTPSUDOLOCK",
#if RU_INCLUDE_DESC
    "",
    "Test pattern psudo lock."
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_PCS0_XXV_PCS_RX_INT_INTXXVPCSRXTESTPSUDOLOCK_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_INT_INTXXVPCSRXTESTPSUDOLOCK_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_INT_INTXXVPCSRXTESTPSUDOLOCK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_INT_INT_ONU_INDEX_DETECT
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_INT_INT_ONU_INDEX_DETECT_FIELD =
{
    "INT_ONU_INDEX_DETECT",
#if RU_INCLUDE_DESC
    "",
    "[INFO] Rogue ONU detected during configured ONU slot."
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_PCS0_XXV_PCS_RX_INT_INT_ONU_INDEX_DETECT_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_INT_INT_ONU_INDEX_DETECT_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_INT_INT_ONU_INDEX_DETECT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_INT_INT_UNASSIGN_DETECT
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_INT_INT_UNASSIGN_DETECT_FIELD =
{
    "INT_UNASSIGN_DETECT",
#if RU_INCLUDE_DESC
    "",
    "[INFO] Rogue ONU detected during unassigned slot."
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_PCS0_XXV_PCS_RX_INT_INT_UNASSIGN_DETECT_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_INT_INT_UNASSIGN_DETECT_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_INT_INT_UNASSIGN_DETECT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_INT_RESERVED1
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_INT_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_PCS0_XXV_PCS_RX_INT_RESERVED1_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_INT_RESERVED1_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_INT_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_INT_INT_MAX_TIME_EXPIRED
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_INT_INT_MAX_TIME_EXPIRED_FIELD =
{
    "INT_MAX_TIME_EXPIRED",
#if RU_INCLUDE_DESC
    "",
    "[INFO] Burst delimiter detection window expired before BD found."
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_PCS0_XXV_PCS_RX_INT_INT_MAX_TIME_EXPIRED_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_INT_INT_MAX_TIME_EXPIRED_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_INT_INT_MAX_TIME_EXPIRED_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_INT_RESERVED2
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_INT_RESERVED2_FIELD =
{
    "RESERVED2",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_PCS0_XXV_PCS_RX_INT_RESERVED2_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_INT_RESERVED2_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_INT_RESERVED2_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_INT_INT_CWB_INPUT_OVRN
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_INT_INT_CWB_INPUT_OVRN_FIELD =
{
    "INT_CWB_INPUT_OVRN",
#if RU_INCLUDE_DESC
    "",
    "[FATAL] Codeword buffer input stage overrun, results in bad"
    "codewords."
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_PCS0_XXV_PCS_RX_INT_INT_CWB_INPUT_OVRN_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_INT_INT_CWB_INPUT_OVRN_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_INT_INT_CWB_INPUT_OVRN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_INT_INT_CWB_TS_FIFO_OVRN
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_INT_INT_CWB_TS_FIFO_OVRN_FIELD =
{
    "INT_CWB_TS_FIFO_OVRN",
#if RU_INCLUDE_DESC
    "",
    "[FATAL] Codeword buffer stage timestamp fifo overrun, results in"
    "mis-aligned codeword start time."
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_PCS0_XXV_PCS_RX_INT_INT_CWB_TS_FIFO_OVRN_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_INT_INT_CWB_TS_FIFO_OVRN_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_INT_INT_CWB_TS_FIFO_OVRN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_INT_INT_FRMR_TS_FIFO_OVRN
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_INT_INT_FRMR_TS_FIFO_OVRN_FIELD =
{
    "INT_FRMR_TS_FIFO_OVRN",
#if RU_INCLUDE_DESC
    "",
    "[FATAL] Framer stage timestamp fifo overrun, results in mis-aligned"
    "codeword start time."
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_PCS0_XXV_PCS_RX_INT_INT_FRMR_TS_FIFO_OVRN_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_INT_INT_FRMR_TS_FIFO_OVRN_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_INT_INT_FRMR_TS_FIFO_OVRN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_INT_INT_FRMR_INBUF_OVRN
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_INT_INT_FRMR_INBUF_OVRN_FIELD =
{
    "INT_FRMR_INBUF_OVRN",
#if RU_INCLUDE_DESC
    "",
    "[FATAL] Framer input overrun, results in lost 66b codewords from"
    "the SGB."
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_PCS0_XXV_PCS_RX_INT_INT_FRMR_INBUF_OVRN_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_INT_INT_FRMR_INBUF_OVRN_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_INT_INT_FRMR_INBUF_OVRN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_INT_INT_FRMR_LOCK_CM
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_INT_INT_FRMR_LOCK_CM_FIELD =
{
    "INT_FRMR_LOCK_CM",
#if RU_INCLUDE_DESC
    "",
    "[INFO] Continuous framer in codeword lock."
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_PCS0_XXV_PCS_RX_INT_INT_FRMR_LOCK_CM_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_INT_INT_FRMR_LOCK_CM_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_INT_INT_FRMR_LOCK_CM_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_INT_INT_FRMR_LOCK_BM
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_INT_INT_FRMR_LOCK_BM_FIELD =
{
    "INT_FRMR_LOCK_BM",
#if RU_INCLUDE_DESC
    "",
    "[INFO] Burst framer in codeword lock."
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_PCS0_XXV_PCS_RX_INT_INT_FRMR_LOCK_BM_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_INT_INT_FRMR_LOCK_BM_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_INT_INT_FRMR_LOCK_BM_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_INT_MASK_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_INT_MASK_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_PCS0_XXV_PCS_RX_INT_MASK_RESERVED0_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_INT_MASK_RESERVED0_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_INT_MASK_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_INT_MASK_INT_NO_SBD_IN_GNT_WINDOW_MASK
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_INT_MASK_INT_NO_SBD_IN_GNT_WINDOW_MASK_FIELD =
{
    "INT_NO_SBD_IN_GNT_WINDOW_MASK",
#if RU_INCLUDE_DESC
    "",
    "0: This bit will not affect the block interrupt"
    "1: This bit will enable the block interrupt",
#endif
    WAN_PCS0_XXV_PCS_RX_INT_MASK_INT_NO_SBD_IN_GNT_WINDOW_MASK_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_INT_MASK_INT_NO_SBD_IN_GNT_WINDOW_MASK_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_INT_MASK_INT_NO_SBD_IN_GNT_WINDOW_MASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_INT_MASK_INT_NO_EBD_AFTER_SBD_IN_WINDOW_MASK
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_INT_MASK_INT_NO_EBD_AFTER_SBD_IN_WINDOW_MASK_FIELD =
{
    "INT_NO_EBD_AFTER_SBD_IN_WINDOW_MASK",
#if RU_INCLUDE_DESC
    "",
    "0: This bit will not affect the block interrupt"
    "1: This bit will enable the block interrupt",
#endif
    WAN_PCS0_XXV_PCS_RX_INT_MASK_INT_NO_EBD_AFTER_SBD_IN_WINDOW_MASK_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_INT_MASK_INT_NO_EBD_AFTER_SBD_IN_WINDOW_MASK_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_INT_MASK_INT_NO_EBD_AFTER_SBD_IN_WINDOW_MASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_INT_MASK_INTXXVPCSRXTESTPSUDOERRMASK
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_INT_MASK_INTXXVPCSRXTESTPSUDOERRMASK_FIELD =
{
    "INTXXVPCSRXTESTPSUDOERRMASK",
#if RU_INCLUDE_DESC
    "",
    "0: This bit will not affect the block interrupt"
    "1: This bit will enable the block interrupt",
#endif
    WAN_PCS0_XXV_PCS_RX_INT_MASK_INTXXVPCSRXTESTPSUDOERRMASK_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_INT_MASK_INTXXVPCSRXTESTPSUDOERRMASK_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_INT_MASK_INTXXVPCSRXTESTPSUDOERRMASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_INT_MASK_INTXXVPCSRXTESTPSUDOLOCKMASK
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_INT_MASK_INTXXVPCSRXTESTPSUDOLOCKMASK_FIELD =
{
    "INTXXVPCSRXTESTPSUDOLOCKMASK",
#if RU_INCLUDE_DESC
    "",
    "0: This bit will not affect the block interrupt"
    "1: This bit will enable the block interrupt",
#endif
    WAN_PCS0_XXV_PCS_RX_INT_MASK_INTXXVPCSRXTESTPSUDOLOCKMASK_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_INT_MASK_INTXXVPCSRXTESTPSUDOLOCKMASK_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_INT_MASK_INTXXVPCSRXTESTPSUDOLOCKMASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_INT_MASK_INT_ONU_INDEX_DETECT_MASK
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_INT_MASK_INT_ONU_INDEX_DETECT_MASK_FIELD =
{
    "INT_ONU_INDEX_DETECT_MASK",
#if RU_INCLUDE_DESC
    "",
    "0: This bit will not affect the block interrupt"
    "1: This bit will enable the block interrupt",
#endif
    WAN_PCS0_XXV_PCS_RX_INT_MASK_INT_ONU_INDEX_DETECT_MASK_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_INT_MASK_INT_ONU_INDEX_DETECT_MASK_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_INT_MASK_INT_ONU_INDEX_DETECT_MASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_INT_MASK_INT_UNASSIGN_DETECT_MASK
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_INT_MASK_INT_UNASSIGN_DETECT_MASK_FIELD =
{
    "INT_UNASSIGN_DETECT_MASK",
#if RU_INCLUDE_DESC
    "",
    "0: This bit will not affect the block interrupt"
    "1: This bit will enable the block interrupt",
#endif
    WAN_PCS0_XXV_PCS_RX_INT_MASK_INT_UNASSIGN_DETECT_MASK_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_INT_MASK_INT_UNASSIGN_DETECT_MASK_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_INT_MASK_INT_UNASSIGN_DETECT_MASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_INT_MASK_RESERVED1
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_INT_MASK_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_PCS0_XXV_PCS_RX_INT_MASK_RESERVED1_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_INT_MASK_RESERVED1_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_INT_MASK_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_INT_MASK_INT_MAX_TIME_EXPIRED_MASK
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_INT_MASK_INT_MAX_TIME_EXPIRED_MASK_FIELD =
{
    "INT_MAX_TIME_EXPIRED_MASK",
#if RU_INCLUDE_DESC
    "",
    "0: This bit will not affect the block interrupt"
    "1: This bit will enable the block interrupt",
#endif
    WAN_PCS0_XXV_PCS_RX_INT_MASK_INT_MAX_TIME_EXPIRED_MASK_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_INT_MASK_INT_MAX_TIME_EXPIRED_MASK_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_INT_MASK_INT_MAX_TIME_EXPIRED_MASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_INT_MASK_RESERVED2
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_INT_MASK_RESERVED2_FIELD =
{
    "RESERVED2",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_PCS0_XXV_PCS_RX_INT_MASK_RESERVED2_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_INT_MASK_RESERVED2_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_INT_MASK_RESERVED2_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_INT_MASK_INT_CWB_INPUT_OVRN_MASK
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_INT_MASK_INT_CWB_INPUT_OVRN_MASK_FIELD =
{
    "INT_CWB_INPUT_OVRN_MASK",
#if RU_INCLUDE_DESC
    "",
    "0: This bit will not affect the block interrupt"
    "1: This bit will enable the block interrupt",
#endif
    WAN_PCS0_XXV_PCS_RX_INT_MASK_INT_CWB_INPUT_OVRN_MASK_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_INT_MASK_INT_CWB_INPUT_OVRN_MASK_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_INT_MASK_INT_CWB_INPUT_OVRN_MASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_INT_MASK_INT_CWB_TS_FIFO_OVRN_MASK
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_INT_MASK_INT_CWB_TS_FIFO_OVRN_MASK_FIELD =
{
    "INT_CWB_TS_FIFO_OVRN_MASK",
#if RU_INCLUDE_DESC
    "",
    "0: This bit will not affect the block interrupt"
    "1: This bit will enable the block interrupt",
#endif
    WAN_PCS0_XXV_PCS_RX_INT_MASK_INT_CWB_TS_FIFO_OVRN_MASK_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_INT_MASK_INT_CWB_TS_FIFO_OVRN_MASK_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_INT_MASK_INT_CWB_TS_FIFO_OVRN_MASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_INT_MASK_INT_FRMR_TS_FIFO_OVRN_MASK
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_INT_MASK_INT_FRMR_TS_FIFO_OVRN_MASK_FIELD =
{
    "INT_FRMR_TS_FIFO_OVRN_MASK",
#if RU_INCLUDE_DESC
    "",
    "0: This bit will not affect the block interrupt"
    "1: This bit will enable the block interrupt",
#endif
    WAN_PCS0_XXV_PCS_RX_INT_MASK_INT_FRMR_TS_FIFO_OVRN_MASK_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_INT_MASK_INT_FRMR_TS_FIFO_OVRN_MASK_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_INT_MASK_INT_FRMR_TS_FIFO_OVRN_MASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_INT_MASK_INT_FRMR_INBUF_OVRN_MASK
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_INT_MASK_INT_FRMR_INBUF_OVRN_MASK_FIELD =
{
    "INT_FRMR_INBUF_OVRN_MASK",
#if RU_INCLUDE_DESC
    "",
    "0: This bit will not affect the block interrupt"
    "1: This bit will enable the block interrupt",
#endif
    WAN_PCS0_XXV_PCS_RX_INT_MASK_INT_FRMR_INBUF_OVRN_MASK_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_INT_MASK_INT_FRMR_INBUF_OVRN_MASK_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_INT_MASK_INT_FRMR_INBUF_OVRN_MASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_INT_MASK_INT_FRMR_LOCK_CM_MASK
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_INT_MASK_INT_FRMR_LOCK_CM_MASK_FIELD =
{
    "INT_FRMR_LOCK_CM_MASK",
#if RU_INCLUDE_DESC
    "",
    "0: This bit will not affect the block interrupt"
    "1: This bit will enable the block interrupt",
#endif
    WAN_PCS0_XXV_PCS_RX_INT_MASK_INT_FRMR_LOCK_CM_MASK_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_INT_MASK_INT_FRMR_LOCK_CM_MASK_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_INT_MASK_INT_FRMR_LOCK_CM_MASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_INT_MASK_INT_FRMR_LOCK_BM_MASK
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_INT_MASK_INT_FRMR_LOCK_BM_MASK_FIELD =
{
    "INT_FRMR_LOCK_BM_MASK",
#if RU_INCLUDE_DESC
    "",
    "0: This bit will not affect the block interrupt"
    "1: This bit will enable the block interrupt",
#endif
    WAN_PCS0_XXV_PCS_RX_INT_MASK_INT_FRMR_LOCK_BM_MASK_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_INT_MASK_INT_FRMR_LOCK_BM_MASK_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_INT_MASK_INT_FRMR_LOCK_BM_MASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_COMMON_FRMR_CTRL_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_COMMON_FRMR_CTRL_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_PCS0_XXV_PCS_RX_COMMON_FRMR_CTRL_RESERVED0_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_COMMON_FRMR_CTRL_RESERVED0_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_COMMON_FRMR_CTRL_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_COMMON_FRMR_CTRL_CFG_CM_PERSIST_FAIL_DIS
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_COMMON_FRMR_CTRL_CFG_CM_PERSIST_FAIL_DIS_FIELD =
{
    "CFG_CM_PERSIST_FAIL_DIS",
#if RU_INCLUDE_DESC
    "",
    "Set the CM framer to ignore persistent decode failures from the LDPC"
    "decoder.  Debug feature only.",
#endif
    WAN_PCS0_XXV_PCS_RX_COMMON_FRMR_CTRL_CFG_CM_PERSIST_FAIL_DIS_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_COMMON_FRMR_CTRL_CFG_CM_PERSIST_FAIL_DIS_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_COMMON_FRMR_CTRL_CFG_CM_PERSIST_FAIL_DIS_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_COMMON_FRMR_CTRL_CFG_RX_10G_LOOPBACK_MODE
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_COMMON_FRMR_CTRL_CFG_RX_10G_LOOPBACK_MODE_FIELD =
{
    "CFG_RX_10G_LOOPBACK_MODE",
#if RU_INCLUDE_DESC
    "",
    "Sets the TX to RX loopback path into 10g mode.  In the SGB path the"
    "framer uses the rate/phase signals.",
#endif
    WAN_PCS0_XXV_PCS_RX_COMMON_FRMR_CTRL_CFG_RX_10G_LOOPBACK_MODE_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_COMMON_FRMR_CTRL_CFG_RX_10G_LOOPBACK_MODE_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_COMMON_FRMR_CTRL_CFG_RX_10G_LOOPBACK_MODE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_COMMON_FRMR_CTRL_CFG_RX_USE_CM_FRAMER
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_COMMON_FRMR_CTRL_CFG_RX_USE_CM_FRAMER_FIELD =
{
    "CFG_RX_USE_CM_FRAMER",
#if RU_INCLUDE_DESC
    "",
    "Enable the Continuous-mode (ONU) framer, and disable the Burst"
    "Framer.",
#endif
    WAN_PCS0_XXV_PCS_RX_COMMON_FRMR_CTRL_CFG_RX_USE_CM_FRAMER_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_COMMON_FRMR_CTRL_CFG_RX_USE_CM_FRAMER_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_COMMON_FRMR_CTRL_CFG_RX_USE_CM_FRAMER_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_COMMON_FRMR_CTRL_CFG_RX_DIFF_DEC
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_COMMON_FRMR_CTRL_CFG_RX_DIFF_DEC_FIELD =
{
    "CFG_RX_DIFF_DEC",
#if RU_INCLUDE_DESC
    "",
    "Enable differential decoding per section 142.2.3 of 3ca.",
#endif
    WAN_PCS0_XXV_PCS_RX_COMMON_FRMR_CTRL_CFG_RX_DIFF_DEC_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_COMMON_FRMR_CTRL_CFG_RX_DIFF_DEC_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_COMMON_FRMR_CTRL_CFG_RX_DIFF_DEC_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_BM_FRMR_CTRL_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_BM_FRMR_CTRL_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_PCS0_XXV_PCS_RX_BM_FRMR_CTRL_RESERVED0_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_BM_FRMR_CTRL_RESERVED0_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_BM_FRMR_CTRL_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_BM_FRMR_CTRL_CFG_BM_SBD_CODEWORD_WINDOW
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_BM_FRMR_CTRL_CFG_BM_SBD_CODEWORD_WINDOW_FIELD =
{
    "CFG_BM_SBD_CODEWORD_WINDOW",
#if RU_INCLUDE_DESC
    "",
    "Set window for SBD hunt (TODO: needs better description)",
#endif
    WAN_PCS0_XXV_PCS_RX_BM_FRMR_CTRL_CFG_BM_SBD_CODEWORD_WINDOW_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_BM_FRMR_CTRL_CFG_BM_SBD_CODEWORD_WINDOW_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_BM_FRMR_CTRL_CFG_BM_SBD_CODEWORD_WINDOW_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_BM_FRMR_CTRL_CFG_BM_SBD_CODEWORD_WINDOW_EN
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_BM_FRMR_CTRL_CFG_BM_SBD_CODEWORD_WINDOW_EN_FIELD =
{
    "CFG_BM_SBD_CODEWORD_WINDOW_EN",
#if RU_INCLUDE_DESC
    "",
    "Enable the SBD window hunt (TODO: needs better description)",
#endif
    WAN_PCS0_XXV_PCS_RX_BM_FRMR_CTRL_CFG_BM_SBD_CODEWORD_WINDOW_EN_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_BM_FRMR_CTRL_CFG_BM_SBD_CODEWORD_WINDOW_EN_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_BM_FRMR_CTRL_CFG_BM_SBD_CODEWORD_WINDOW_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_BM_FRMR_CTRL_CFG_BM_FORCE_LOCK
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_BM_FRMR_CTRL_CFG_BM_FORCE_LOCK_FIELD =
{
    "CFG_BM_FORCE_LOCK",
#if RU_INCLUDE_DESC
    "",
    "Force false frame lock by asserting lock from framer regardless of"
    "alignment.",
#endif
    WAN_PCS0_XXV_PCS_RX_BM_FRMR_CTRL_CFG_BM_FORCE_LOCK_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_BM_FRMR_CTRL_CFG_BM_FORCE_LOCK_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_BM_FRMR_CTRL_CFG_BM_FORCE_LOCK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_BM_FRMR_CTRL_CFG_BM_FORCE_UNLOCK
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_BM_FRMR_CTRL_CFG_BM_FORCE_UNLOCK_FIELD =
{
    "CFG_BM_FORCE_UNLOCK",
#if RU_INCLUDE_DESC
    "",
    "Force frame lock to de-assert from the burst framer.",
#endif
    WAN_PCS0_XXV_PCS_RX_BM_FRMR_CTRL_CFG_BM_FORCE_UNLOCK_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_BM_FRMR_CTRL_CFG_BM_FORCE_UNLOCK_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_BM_FRMR_CTRL_CFG_BM_FORCE_UNLOCK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_BM_FRMR_CTRL_CFG_BM_EBD_HAMMING_DIST
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_BM_FRMR_CTRL_CFG_BM_EBD_HAMMING_DIST_FIELD =
{
    "CFG_BM_EBD_HAMMING_DIST",
#if RU_INCLUDE_DESC
    "",
    "Hamming distance per match (up to 32 for EBD)",
#endif
    WAN_PCS0_XXV_PCS_RX_BM_FRMR_CTRL_CFG_BM_EBD_HAMMING_DIST_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_BM_FRMR_CTRL_CFG_BM_EBD_HAMMING_DIST_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_BM_FRMR_CTRL_CFG_BM_EBD_HAMMING_DIST_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_BM_FRMR_CTRL_CFG_BM_SBD_HAMMING_DIST
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_BM_FRMR_CTRL_CFG_BM_SBD_HAMMING_DIST_FIELD =
{
    "CFG_BM_SBD_HAMMING_DIST",
#if RU_INCLUDE_DESC
    "",
    "Hamming distance per match (up to 127 for SBD)",
#endif
    WAN_PCS0_XXV_PCS_RX_BM_FRMR_CTRL_CFG_BM_SBD_HAMMING_DIST_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_BM_FRMR_CTRL_CFG_BM_SBD_HAMMING_DIST_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_BM_FRMR_CTRL_CFG_BM_SBD_HAMMING_DIST_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_BM_FRMR_BURST_TIMERS_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_BM_FRMR_BURST_TIMERS_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_PCS0_XXV_PCS_RX_BM_FRMR_BURST_TIMERS_RESERVED0_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_BM_FRMR_BURST_TIMERS_RESERVED0_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_BM_FRMR_BURST_TIMERS_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_BM_FRMR_BURST_TIMERS_CFG_BM_EBD_HUNT_CNT
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_BM_FRMR_BURST_TIMERS_CFG_BM_EBD_HUNT_CNT_FIELD =
{
    "CFG_BM_EBD_HUNT_CNT",
#if RU_INCLUDE_DESC
    "",
    "Time window to hunt for EBD afer the burst enable has deasserted",
#endif
    WAN_PCS0_XXV_PCS_RX_BM_FRMR_BURST_TIMERS_CFG_BM_EBD_HUNT_CNT_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_BM_FRMR_BURST_TIMERS_CFG_BM_EBD_HUNT_CNT_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_BM_FRMR_BURST_TIMERS_CFG_BM_EBD_HUNT_CNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_BM_FRMR_BURST_TIMERS_CFG_BM_LOCK_ONCE_PER_BURST
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_BM_FRMR_BURST_TIMERS_CFG_BM_LOCK_ONCE_PER_BURST_FIELD =
{
    "CFG_BM_LOCK_ONCE_PER_BURST",
#if RU_INCLUDE_DESC
    "",
    "Only allow SBD hunt to start at the beginning of a burst.  Does not"
    "trigger during ranging.",
#endif
    WAN_PCS0_XXV_PCS_RX_BM_FRMR_BURST_TIMERS_CFG_BM_LOCK_ONCE_PER_BURST_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_BM_FRMR_BURST_TIMERS_CFG_BM_LOCK_ONCE_PER_BURST_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_BM_FRMR_BURST_TIMERS_CFG_BM_LOCK_ONCE_PER_BURST_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_BM_FRMR_BURST_TIMERS_CFG_BM_SOB_HUNT_BE_DIS
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_BM_FRMR_BURST_TIMERS_CFG_BM_SOB_HUNT_BE_DIS_FIELD =
{
    "CFG_BM_SOB_HUNT_BE_DIS",
#if RU_INCLUDE_DESC
    "",
    "Disable waiting for burst enable from the SGB in order to hunt for"
    "SBD, i.e. always hunt",
#endif
    WAN_PCS0_XXV_PCS_RX_BM_FRMR_BURST_TIMERS_CFG_BM_SOB_HUNT_BE_DIS_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_BM_FRMR_BURST_TIMERS_CFG_BM_SOB_HUNT_BE_DIS_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_BM_FRMR_BURST_TIMERS_CFG_BM_SOB_HUNT_BE_DIS_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_BM_FRMR_BURST_TIMERS_CFG_BM_SOB_HUNT_WIN_EN
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_BM_FRMR_BURST_TIMERS_CFG_BM_SOB_HUNT_WIN_EN_FIELD =
{
    "CFG_BM_SOB_HUNT_WIN_EN",
#if RU_INCLUDE_DESC
    "",
    "Enable the window mode ofr SBD hunting.  Must also set"
    "sob_hunt_min/sob_hunt_max.",
#endif
    WAN_PCS0_XXV_PCS_RX_BM_FRMR_BURST_TIMERS_CFG_BM_SOB_HUNT_WIN_EN_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_BM_FRMR_BURST_TIMERS_CFG_BM_SOB_HUNT_WIN_EN_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_BM_FRMR_BURST_TIMERS_CFG_BM_SOB_HUNT_WIN_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_BM_FRMR_BURST_TIMERS_CFG_BM_SOB_HUNT_MAX
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_BM_FRMR_BURST_TIMERS_CFG_BM_SOB_HUNT_MAX_FIELD =
{
    "CFG_BM_SOB_HUNT_MAX",
#if RU_INCLUDE_DESC
    "",
    "Maximum time to hunt from start of hunt end (i.e. end of"
    "sob_hunt_min time) until ending codeword hunt.",
#endif
    WAN_PCS0_XXV_PCS_RX_BM_FRMR_BURST_TIMERS_CFG_BM_SOB_HUNT_MAX_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_BM_FRMR_BURST_TIMERS_CFG_BM_SOB_HUNT_MAX_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_BM_FRMR_BURST_TIMERS_CFG_BM_SOB_HUNT_MAX_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_BM_FRMR_BURST_TIMERS_CFG_BM_SOB_HUNT_MIN
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_BM_FRMR_BURST_TIMERS_CFG_BM_SOB_HUNT_MIN_FIELD =
{
    "CFG_BM_SOB_HUNT_MIN",
#if RU_INCLUDE_DESC
    "",
    "Minimum time to wait from start of burst until starting codeword"
    "hunt.",
#endif
    WAN_PCS0_XXV_PCS_RX_BM_FRMR_BURST_TIMERS_CFG_BM_SOB_HUNT_MIN_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_BM_FRMR_BURST_TIMERS_CFG_BM_SOB_HUNT_MIN_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_BM_FRMR_BURST_TIMERS_CFG_BM_SOB_HUNT_MIN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_CM_FRMR_CTRL_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_CM_FRMR_CTRL_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_PCS0_XXV_PCS_RX_CM_FRMR_CTRL_RESERVED0_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_CM_FRMR_CTRL_RESERVED0_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_CM_FRMR_CTRL_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_CM_FRMR_CTRL_CFG_CM_FORCE_UNLOCK
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_CM_FRMR_CTRL_CFG_CM_FORCE_UNLOCK_FIELD =
{
    "CFG_CM_FORCE_UNLOCK",
#if RU_INCLUDE_DESC
    "",
    "Force frame lock to de-assert from the continuous framer.",
#endif
    WAN_PCS0_XXV_PCS_RX_CM_FRMR_CTRL_CFG_CM_FORCE_UNLOCK_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_CM_FRMR_CTRL_CFG_CM_FORCE_UNLOCK_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_CM_FRMR_CTRL_CFG_CM_FORCE_UNLOCK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_CM_FRMR_CTRL_RESERVED1
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_CM_FRMR_CTRL_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_PCS0_XXV_PCS_RX_CM_FRMR_CTRL_RESERVED1_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_CM_FRMR_CTRL_RESERVED1_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_CM_FRMR_CTRL_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_CM_FRMR_CTRL_CFG_CM_SYNC_PATTERN
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_CM_FRMR_CTRL_CFG_CM_SYNC_PATTERN_FIELD =
{
    "CFG_CM_SYNC_PATTERN",
#if RU_INCLUDE_DESC
    "",
    "10-bit sync pattern to match",
#endif
    WAN_PCS0_XXV_PCS_RX_CM_FRMR_CTRL_CFG_CM_SYNC_PATTERN_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_CM_FRMR_CTRL_CFG_CM_SYNC_PATTERN_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_CM_FRMR_CTRL_CFG_CM_SYNC_PATTERN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_CM_FRMR_CTRL_RESERVED2
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_CM_FRMR_CTRL_RESERVED2_FIELD =
{
    "RESERVED2",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_PCS0_XXV_PCS_RX_CM_FRMR_CTRL_RESERVED2_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_CM_FRMR_CTRL_RESERVED2_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_CM_FRMR_CTRL_RESERVED2_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_CM_FRMR_CTRL_CFG_CM_HAMMING_DIST
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_CM_FRMR_CTRL_CFG_CM_HAMMING_DIST_FIELD =
{
    "CFG_CM_HAMMING_DIST",
#if RU_INCLUDE_DESC
    "",
    "Hamming distance per match (up to 3 for continuous mode)",
#endif
    WAN_PCS0_XXV_PCS_RX_CM_FRMR_CTRL_CFG_CM_HAMMING_DIST_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_CM_FRMR_CTRL_CFG_CM_HAMMING_DIST_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_CM_FRMR_CTRL_CFG_CM_HAMMING_DIST_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_CM_FRMR_CTRL_CFG_CM_MATCH_TARGET
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_CM_FRMR_CTRL_CFG_CM_MATCH_TARGET_FIELD =
{
    "CFG_CM_MATCH_TARGET",
#if RU_INCLUDE_DESC
    "",
    "Target number of consecutive matched codewords before lock flag.",
#endif
    WAN_PCS0_XXV_PCS_RX_CM_FRMR_CTRL_CFG_CM_MATCH_TARGET_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_CM_FRMR_CTRL_CFG_CM_MATCH_TARGET_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_CM_FRMR_CTRL_CFG_CM_MATCH_TARGET_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_CWB_CTRL_CFG_MAX_LDPC_LATENCY
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_CWB_CTRL_CFG_MAX_LDPC_LATENCY_FIELD =
{
    "CFG_MAX_LDPC_LATENCY",
#if RU_INCLUDE_DESC
    "",
    "Max time through the ldpc decoder.  Units of 2.482424ns per bit,"
    "defaults to error decode patency ~= 4us",
#endif
    WAN_PCS0_XXV_PCS_RX_CWB_CTRL_CFG_MAX_LDPC_LATENCY_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_CWB_CTRL_CFG_MAX_LDPC_LATENCY_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_CWB_CTRL_CFG_MAX_LDPC_LATENCY_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_DSCRAM_CTL_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_DSCRAM_CTL_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_PCS0_XXV_PCS_RX_DSCRAM_CTL_RESERVED0_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_DSCRAM_CTL_RESERVED0_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_DSCRAM_CTL_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_DSCRAM_CTL_CFGCL49ORDERSETDIS
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_DSCRAM_CTL_CFGCL49ORDERSETDIS_FIELD =
{
    "CFGCL49ORDERSETDIS",
#if RU_INCLUDE_DESC
    "",
    "Disables the generation and reception of Oredered Sets in 66b"
    "control codes",
#endif
    WAN_PCS0_XXV_PCS_RX_DSCRAM_CTL_CFGCL49ORDERSETDIS_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_DSCRAM_CTL_CFGCL49ORDERSETDIS_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_DSCRAM_CTL_CFGCL49ORDERSETDIS_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_DSCRAM_CTL_CFGCL49PONCODEDIS
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_DSCRAM_CTL_CFGCL49PONCODEDIS_FIELD =
{
    "CFGCL49PONCODEDIS",
#if RU_INCLUDE_DESC
    "",
    "Disables the generation and reception of 25G EPON 66b control codes",
#endif
    WAN_PCS0_XXV_PCS_RX_DSCRAM_CTL_CFGCL49PONCODEDIS_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_DSCRAM_CTL_CFGCL49PONCODEDIS_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_DSCRAM_CTL_CFGCL49PONCODEDIS_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_DSCRAM_SEED_0_CFGSCRBURSTSEED_0
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_DSCRAM_SEED_0_CFGSCRBURSTSEED_0_FIELD =
{
    "CFGSCRBURSTSEED_0",
#if RU_INCLUDE_DESC
    "",
    "initializes the scrambler/descrambler feedback with this value at"
    "the start of a burst.  This value defaults to IBI[31:0]",
#endif
    WAN_PCS0_XXV_PCS_RX_DSCRAM_SEED_0_CFGSCRBURSTSEED_0_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_DSCRAM_SEED_0_CFGSCRBURSTSEED_0_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_DSCRAM_SEED_0_CFGSCRBURSTSEED_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_DSCRAM_SEED_1_CFGSCRBURSTSEED_1
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_DSCRAM_SEED_1_CFGSCRBURSTSEED_1_FIELD =
{
    "CFGSCRBURSTSEED_1",
#if RU_INCLUDE_DESC
    "",
    "initializes the scrambler/descrambler feedback with this value at"
    "the start of a burst. This value defaults to IBI[63:32]",
#endif
    WAN_PCS0_XXV_PCS_RX_DSCRAM_SEED_1_CFGSCRBURSTSEED_1_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_DSCRAM_SEED_1_CFGSCRBURSTSEED_1_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_DSCRAM_SEED_1_CFGSCRBURSTSEED_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_XCODE_CTRL_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_XCODE_CTRL_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_PCS0_XXV_PCS_RX_XCODE_CTRL_RESERVED0_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_XCODE_CTRL_RESERVED0_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_XCODE_CTRL_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_XCODE_CTRL_CFG_RX_XCODE_DIS_SCR_SH_BTF
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_XCODE_CTRL_CFG_RX_XCODE_DIS_SCR_SH_BTF_FIELD =
{
    "CFG_RX_XCODE_DIS_SCR_SH_BTF",
#if RU_INCLUDE_DESC
    "",
    "Bypass the transcoder.",
#endif
    WAN_PCS0_XXV_PCS_RX_XCODE_CTRL_CFG_RX_XCODE_DIS_SCR_SH_BTF_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_XCODE_CTRL_CFG_RX_XCODE_DIS_SCR_SH_BTF_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_XCODE_CTRL_CFG_RX_XCODE_DIS_SCR_SH_BTF_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_64B66B_START_CNT_XXVPCSRX64B66BDECSTARTCNT
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_64B66B_START_CNT_XXVPCSRX64B66BDECSTARTCNT_FIELD =
{
    "XXVPCSRX64B66BDECSTARTCNT",
#if RU_INCLUDE_DESC
    "",
    "The number of SOP that the 64b/66b decoder found.",
#endif
    WAN_PCS0_XXV_PCS_RX_64B66B_START_CNT_XXVPCSRX64B66BDECSTARTCNT_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_64B66B_START_CNT_XXVPCSRX64B66BDECSTARTCNT_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_64B66B_START_CNT_XXVPCSRX64B66BDECSTARTCNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_64B66B_DEC_ERR_CNT_XXVPCSRX64B66BDECERRCNT
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_64B66B_DEC_ERR_CNT_XXVPCSRX64B66BDECERRCNT_FIELD =
{
    "XXVPCSRX64B66BDECERRCNT",
#if RU_INCLUDE_DESC
    "",
    "The number of 64B66B decoder errors in the 64b/66b decoder.",
#endif
    WAN_PCS0_XXV_PCS_RX_64B66B_DEC_ERR_CNT_XXVPCSRX64B66BDECERRCNT_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_64B66B_DEC_ERR_CNT_XXVPCSRX64B66BDECERRCNT_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_64B66B_DEC_ERR_CNT_XXVPCSRX64B66BDECERRCNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_64B66B_STOP_CNT_XXVPCSRX64B66BDECSTOPCNT
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_64B66B_STOP_CNT_XXVPCSRX64B66BDECSTOPCNT_FIELD =
{
    "XXVPCSRX64B66BDECSTOPCNT",
#if RU_INCLUDE_DESC
    "",
    "The number of EOP that the 64b/66b decoder found.",
#endif
    WAN_PCS0_XXV_PCS_RX_64B66B_STOP_CNT_XXVPCSRX64B66BDECSTOPCNT_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_64B66B_STOP_CNT_XXVPCSRX64B66BDECSTOPCNT_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_64B66B_STOP_CNT_XXVPCSRX64B66BDECSTOPCNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_PCS_CTL_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_PCS_CTL_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_PCS_CTL_RESERVED0_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_PCS_CTL_RESERVED0_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_PCS_CTL_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_PCS_CTL_CFGMINIPG4
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_PCS_CTL_CFGMINIPG4_FIELD =
{
    "CFGMINIPG4",
#if RU_INCLUDE_DESC
    "",
    "set minimum IPG for marker rate adaption to 5B, else 9B",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_PCS_CTL_CFGMINIPG4_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_PCS_CTL_CFGMINIPG4_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_PCS_CTL_CFGMINIPG4_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_PCS_CTL_CFG3BADCWDISABLE
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_PCS_CTL_CFG3BADCWDISABLE_FIELD =
{
    "CFG3BADCWDISABLE",
#if RU_INCLUDE_DESC
    "",
    "Disables forced invalid syn headers after 3 consecutive"
    "uncorrectable RS FEC blocks",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_PCS_CTL_CFG3BADCWDISABLE_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_PCS_CTL_CFG3BADCWDISABLE_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_PCS_CTL_CFG3BADCWDISABLE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_PCS_CTL_CFGDIFFDECODE
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_PCS_CTL_CFGDIFFDECODE_FIELD =
{
    "CFGDIFFDECODE",
#if RU_INCLUDE_DESC
    "",
    "Enables differential decoding per IEEE figure 142.3.1.  This is an"
    "optional feature.",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_PCS_CTL_CFGDIFFDECODE_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_PCS_CTL_CFGDIFFDECODE_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_PCS_CTL_CFGDIFFDECODE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_PCS_CTL_CFGRXPCSMODE
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_PCS_CTL_CFGRXPCSMODE_FIELD =
{
    "CFGRXPCSMODE",
#if RU_INCLUDE_DESC
    "",
    "configures the operating mode 0-ldpc, 1-RS-FEC, 2-66b, 3-disable."
    "It is recommended to go to disable between configuring modes.",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_PCS_CTL_CFGRXPCSMODE_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_PCS_CTL_CFGRXPCSMODE_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_PCS_CTL_CFGRXPCSMODE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_PCS_CTL_CFGPCSRX64B66BDECBYPAS
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_PCS_CTL_CFGPCSRX64B66BDECBYPAS_FIELD =
{
    "CFGPCSRX64B66BDECBYPAS",
#if RU_INCLUDE_DESC
    "",
    "bypass 64b66b decoding",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_PCS_CTL_CFGPCSRX64B66BDECBYPAS_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_PCS_CTL_CFGPCSRX64B66BDECBYPAS_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_PCS_CTL_CFGPCSRX64B66BDECBYPAS_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_PCS_CTL_CFGPCSRXDSCRAMBYPAS
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_PCS_CTL_CFGPCSRXDSCRAMBYPAS_FIELD =
{
    "CFGPCSRXDSCRAMBYPAS",
#if RU_INCLUDE_DESC
    "",
    "bypass descrambler",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_PCS_CTL_CFGPCSRXDSCRAMBYPAS_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_PCS_CTL_CFGPCSRXDSCRAMBYPAS_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_PCS_CTL_CFGPCSRXDSCRAMBYPAS_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_PCS_CTL_CFGRS528DECODEDISABLE
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_PCS_CTL_CFGRS528DECODEDISABLE_FIELD =
{
    "CFGRS528DECODEDISABLE",
#if RU_INCLUDE_DESC
    "",
    "Disables RS(528,514) FEC decoding. Parity will be ignored",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_PCS_CTL_CFGRS528DECODEDISABLE_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_PCS_CTL_CFGRS528DECODEDISABLE_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_PCS_CTL_CFGRS528DECODEDISABLE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_PCS_CTL_CFGTXRXLOOPBACK
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_PCS_CTL_CFGTXRXLOOPBACK_FIELD =
{
    "CFGTXRXLOOPBACK",
#if RU_INCLUDE_DESC
    "",
    "Transmit to receive loopback at the 66b SGB interface",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_PCS_CTL_CFGTXRXLOOPBACK_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_PCS_CTL_CFGTXRXLOOPBACK_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_PCS_CTL_CFGTXRXLOOPBACK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_PCS_CTL_CFGLINEBITSWAP
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_PCS_CTL_CFGLINEBITSWAP_FIELD =
{
    "CFGLINEBITSWAP",
#if RU_INCLUDE_DESC
    "",
    "This bit sets the output 10b endianness after the FEC - should"
    "always be 0",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_PCS_CTL_CFGLINEBITSWAP_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_PCS_CTL_CFGLINEBITSWAP_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_PCS_CTL_CFGLINEBITSWAP_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_PCS_CTL_CFGBITSWAP
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_PCS_CTL_CFGBITSWAP_FIELD =
{
    "CFGBITSWAP",
#if RU_INCLUDE_DESC
    "",
    "This bit sets the output 10b endianness prior to FEC - should always"
    "be 1",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_PCS_CTL_CFGBITSWAP_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_PCS_CTL_CFGBITSWAP_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_PCS_CTL_CFGBITSWAP_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_SYNC_CTL_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_SYNC_CTL_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_SYNC_CTL_RESERVED0_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_SYNC_CTL_RESERVED0_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_SYNC_CTL_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_SYNC_CTL_CFGSYNCOUTCNT
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_SYNC_CTL_CFGSYNCOUTCNT_FIELD =
{
    "CFGSYNCOUTCNT",
#if RU_INCLUDE_DESC
    "",
    "The number of 66b sync header matches required to go out of sync."
    "This should be set to 15 (16-1) per the IEEE standard.",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_SYNC_CTL_CFGSYNCOUTCNT_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_SYNC_CTL_CFGSYNCOUTCNT_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_SYNC_CTL_CFGSYNCOUTCNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_SYNC_CTL_CFGSYNCINCNT
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_SYNC_CTL_CFGSYNCINCNT_FIELD =
{
    "CFGSYNCINCNT",
#if RU_INCLUDE_DESC
    "",
    "The number of 66b sync header matches matches required to go into"
    "sync.  This should be set to 63 (64-1) per the IEEE standard.",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_SYNC_CTL_CFGSYNCINCNT_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_SYNC_CTL_CFGSYNCINCNT_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_SYNC_CTL_CFGSYNCINCNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_SYNC_CTL_CFGFORCESYNCPOS
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_SYNC_CTL_CFGFORCESYNCPOS_FIELD =
{
    "CFGFORCESYNCPOS",
#if RU_INCLUDE_DESC
    "",
    "The alignment position when forced into lock. Debug only",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_SYNC_CTL_CFGFORCESYNCPOS_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_SYNC_CTL_CFGFORCESYNCPOS_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_SYNC_CTL_CFGFORCESYNCPOS_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_SYNC_CTL_CFGFASTLOCK
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_SYNC_CTL_CFGFASTLOCK_FIELD =
{
    "CFGFASTLOCK",
#if RU_INCLUDE_DESC
    "",
    "Fast lock for marker matching in 25GBASE-RS_FEC.  This mode sends"
    "markers every 2 codewords instead of 1024.  This is for simulatilon"
    "speedup.  The TX must also set the cfgShortLaserOn.",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_SYNC_CTL_CFGFASTLOCK_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_SYNC_CTL_CFGFASTLOCK_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_SYNC_CTL_CFGFASTLOCK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_SYNC_CTL_CFGRAPIDLOCK
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_SYNC_CTL_CFGRAPIDLOCK_FIELD =
{
    "CFGRAPIDLOCK",
#if RU_INCLUDE_DESC
    "",
    "This test mode funciton allows cl91 to lock to a single MARKER.",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_SYNC_CTL_CFGRAPIDLOCK_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_SYNC_CTL_CFGRAPIDLOCK_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_SYNC_CTL_CFGRAPIDLOCK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_SYNC_CTL_CFGFORCERESYNC
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_SYNC_CTL_CFGFORCERESYNC_FIELD =
{
    "CFGFORCERESYNC",
#if RU_INCLUDE_DESC
    "",
    "force out of lock",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_SYNC_CTL_CFGFORCERESYNC_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_SYNC_CTL_CFGFORCERESYNC_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_SYNC_CTL_CFGFORCERESYNC_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_SYNC_CTL_CFGFORCESYNC
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_SYNC_CTL_CFGFORCESYNC_FIELD =
{
    "CFGFORCESYNC",
#if RU_INCLUDE_DESC
    "",
    "force the sync to lock",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_SYNC_CTL_CFGFORCESYNC_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_SYNC_CTL_CFGFORCESYNC_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_SYNC_CTL_CFGFORCESYNC_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_SYNC_STATUS_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_SYNC_STATUS_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_SYNC_STATUS_RESERVED0_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_SYNC_STATUS_RESERVED0_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_SYNC_STATUS_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_SYNC_STATUS_FRMR66ALIGMENT
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_SYNC_STATUS_FRMR66ALIGMENT_FIELD =
{
    "FRMR66ALIGMENT",
#if RU_INCLUDE_DESC
    "",
    "The lock position of the 66b framer.",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_SYNC_STATUS_FRMR66ALIGMENT_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_SYNC_STATUS_FRMR66ALIGMENT_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_SYNC_STATUS_FRMR66ALIGMENT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_SYNC_STATUS_FRMRRSALIGMENT
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_SYNC_STATUS_FRMRRSALIGMENT_FIELD =
{
    "FRMRRSALIGMENT",
#if RU_INCLUDE_DESC
    "",
    "The lock position of the RS framer.",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_SYNC_STATUS_FRMRRSALIGMENT_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_SYNC_STATUS_FRMRRSALIGMENT_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_SYNC_STATUS_FRMRRSALIGMENT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_FEC_SYM_ALARM_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_FEC_SYM_ALARM_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_FEC_SYM_ALARM_RESERVED0_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_FEC_SYM_ALARM_RESERVED0_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_FEC_SYM_ALARM_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_FEC_SYM_ALARM_CFGSERMASK
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_FEC_SYM_ALARM_CFGSERMASK_FIELD =
{
    "CFGSERMASK",
#if RU_INCLUDE_DESC
    "",
    "When 0 the high BER alarm will force 66b decoder to sync state"
    "blocking RX data.  When 1 the high BER alarm is only used as an"
    "interrupt",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_FEC_SYM_ALARM_CFGSERMASK_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_FEC_SYM_ALARM_CFGSERMASK_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_FEC_SYM_ALARM_CFGSERMASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_FEC_SYM_ALARM_CFGSERTHRESH
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_FEC_SYM_ALARM_CFGSERTHRESH_FIELD =
{
    "CFGSERTHRESH",
#if RU_INCLUDE_DESC
    "",
    "The number of symbol errors 'K' in a 8192 codewords required to"
    "trigger an interrupt",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_FEC_SYM_ALARM_CFGSERTHRESH_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_FEC_SYM_ALARM_CFGSERTHRESH_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_FEC_SYM_ALARM_CFGSERTHRESH_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_FEC_SYM_ERR_FEC_DEC_SYM_ERR_CNT
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_FEC_SYM_ERR_FEC_DEC_SYM_ERR_CNT_FIELD =
{
    "FEC_DEC_SYM_ERR_CNT",
#if RU_INCLUDE_DESC
    "",
    "The number of 25GBASE-r RS(528,514) symbol errors",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_FEC_SYM_ERR_FEC_DEC_SYM_ERR_CNT_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_FEC_SYM_ERR_FEC_DEC_SYM_ERR_CNT_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_FEC_SYM_ERR_FEC_DEC_SYM_ERR_CNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_FEC_BIT_ERR_FEC_DEC_BIT_ERR_CNT
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_FEC_BIT_ERR_FEC_DEC_BIT_ERR_CNT_FIELD =
{
    "FEC_DEC_BIT_ERR_CNT",
#if RU_INCLUDE_DESC
    "",
    "The number of 25GBASE-RSFEC RS(528,514) bit errors",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_FEC_BIT_ERR_FEC_DEC_BIT_ERR_CNT_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_FEC_BIT_ERR_FEC_DEC_BIT_ERR_CNT_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_FEC_BIT_ERR_FEC_DEC_BIT_ERR_CNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_FEC_UNC_ERR_FEC_DEC_UNC_CW
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_FEC_UNC_ERR_FEC_DEC_UNC_CW_FIELD =
{
    "FEC_DEC_UNC_CW",
#if RU_INCLUDE_DESC
    "",
    "The number of 25GBASE-RSFEC RS(528,514) uncorrectable block errors",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_FEC_UNC_ERR_FEC_DEC_UNC_CW_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_FEC_UNC_ERR_FEC_DEC_UNC_CW_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_FEC_UNC_ERR_FEC_DEC_UNC_CW_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_FEC_COR_ERR_FEC_DEC_COR_CW
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_FEC_COR_ERR_FEC_DEC_COR_CW_FIELD =
{
    "FEC_DEC_COR_CW",
#if RU_INCLUDE_DESC
    "",
    "The number of 25GBASE-RSFEC RS(528,514) corrected blocks",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_FEC_COR_ERR_FEC_DEC_COR_CW_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_FEC_COR_ERR_FEC_DEC_COR_CW_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_FEC_COR_ERR_FEC_DEC_COR_CW_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_DECODE_CHK_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_DECODE_CHK_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_DECODE_CHK_RESERVED0_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_DECODE_CHK_RESERVED0_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_DECODE_CHK_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_DECODE_CHK_CFGPCSRX64B66BTDLAY
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_DECODE_CHK_CFGPCSRX64B66BTDLAY_FIELD =
{
    "CFGPCSRX64B66BTDLAY",
#if RU_INCLUDE_DESC
    "",
    "select the delay on T vs. S",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_DECODE_CHK_CFGPCSRX64B66BTDLAY_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_DECODE_CHK_CFGPCSRX64B66BTDLAY_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_DECODE_CHK_CFGPCSRX64B66BTDLAY_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_DECODE_CHK_CFGPCSRX64B66BTMASK1
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_DECODE_CHK_CFGPCSRX64B66BTMASK1_FIELD =
{
    "CFGPCSRX64B66BTMASK1",
#if RU_INCLUDE_DESC
    "",
    "select which T type to use",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_DECODE_CHK_CFGPCSRX64B66BTMASK1_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_DECODE_CHK_CFGPCSRX64B66BTMASK1_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_DECODE_CHK_CFGPCSRX64B66BTMASK1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_DECODE_CHK_CFGPCSRX64B66BTMASK0
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_DECODE_CHK_CFGPCSRX64B66BTMASK0_FIELD =
{
    "CFGPCSRX64B66BTMASK0",
#if RU_INCLUDE_DESC
    "",
    "select which T type to use",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_DECODE_CHK_CFGPCSRX64B66BTMASK0_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_DECODE_CHK_CFGPCSRX64B66BTMASK0_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_DECODE_CHK_CFGPCSRX64B66BTMASK0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_DECODE_CHK_CFGPCSRX64B66BSMASK1
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_DECODE_CHK_CFGPCSRX64B66BSMASK1_FIELD =
{
    "CFGPCSRX64B66BSMASK1",
#if RU_INCLUDE_DESC
    "",
    "select which S type to use",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_DECODE_CHK_CFGPCSRX64B66BSMASK1_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_DECODE_CHK_CFGPCSRX64B66BSMASK1_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_DECODE_CHK_CFGPCSRX64B66BSMASK1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_DECODE_CHK_CFGPCSRX64B66BSMASK0
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_DECODE_CHK_CFGPCSRX64B66BSMASK0_FIELD =
{
    "CFGPCSRX64B66BSMASK0",
#if RU_INCLUDE_DESC
    "",
    "select which S type to use",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_DECODE_CHK_CFGPCSRX64B66BSMASK0_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_DECODE_CHK_CFGPCSRX64B66BSMASK0_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_DECODE_CHK_CFGPCSRX64B66BSMASK0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_RESERVED0_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_RESERVED0_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_LLSSRAMSECFLAG
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_LLSSRAMSECFLAG_FIELD =
{
    "LLSSRAMSECFLAG",
#if RU_INCLUDE_DESC
    "",
    "The LLS RX SRAM corrected a bit error"
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_LLSSRAMSECFLAG_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_LLSSRAMSECFLAG_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_LLSSRAMSECFLAG_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_LLSRXMSGOVERFLOW
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_LLSRXMSGOVERFLOW_FIELD =
{
    "LLSRXMSGOVERFLOW",
#if RU_INCLUDE_DESC
    "",
    "The LLS RX FIFO overflowed."
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_LLSRXMSGOVERFLOW_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_LLSRXMSGOVERFLOW_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_LLSRXMSGOVERFLOW_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_LLSRXMSGNOTEMPTY
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_LLSRXMSGNOTEMPTY_FIELD =
{
    "LLSRXMSGNOTEMPTY",
#if RU_INCLUDE_DESC
    "",
    "The LLS RX FIFO is not empty."
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_LLSRXMSGNOTEMPTY_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_LLSRXMSGNOTEMPTY_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_LLSRXMSGNOTEMPTY_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_LOWBER
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_LOWBER_FIELD =
{
    "LOWBER",
#if RU_INCLUDE_DESC
    "",
    "The RS FEC error rate is lower than the SER threshold"
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_LOWBER_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_LOWBER_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_LOWBER_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_HIGHBER
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_HIGHBER_FIELD =
{
    "HIGHBER",
#if RU_INCLUDE_DESC
    "",
    "The RS FEC error rate is higher than the SER threshold"
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_HIGHBER_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_HIGHBER_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_HIGHBER_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_INTRSOUTUNDERFLOW
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_INTRSOUTUNDERFLOW_FIELD =
{
    "INTRSOUTUNDERFLOW",
#if RU_INCLUDE_DESC
    "",
    "The RS FEC output underflowed - Fatal"
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_INTRSOUTUNDERFLOW_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_INTRSOUTUNDERFLOW_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_INTRSOUTUNDERFLOW_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_INTRSOUTOVERFLOW
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_INTRSOUTOVERFLOW_FIELD =
{
    "INTRSOUTOVERFLOW",
#if RU_INCLUDE_DESC
    "",
    "The RS FEC output overflowed - Fatal"
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_INTRSOUTOVERFLOW_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_INTRSOUTOVERFLOW_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_INTRSOUTOVERFLOW_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_INTRSFRMRUNDERFLOW
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_INTRSFRMRUNDERFLOW_FIELD =
{
    "INTRSFRMRUNDERFLOW",
#if RU_INCLUDE_DESC
    "",
    "The RS FEC Framer underflowed - Fatal"
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_INTRSFRMRUNDERFLOW_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_INTRSFRMRUNDERFLOW_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_INTRSFRMRUNDERFLOW_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_INTRSFRMROVERFLOW
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_INTRSFRMROVERFLOW_FIELD =
{
    "INTRSFRMROVERFLOW",
#if RU_INCLUDE_DESC
    "",
    "The RS FEC Framer overflowed - Fatal"
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_INTRSFRMROVERFLOW_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_INTRSFRMROVERFLOW_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_INTRSFRMROVERFLOW_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_XXVPCSRX64B66BDECCWLK
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_XXVPCSRX64B66BDECCWLK_FIELD =
{
    "XXVPCSRX64B66BDECCWLK",
#if RU_INCLUDE_DESC
    "",
    "66b codeword lock"
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_XXVPCSRX64B66BDECCWLK_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_XXVPCSRX64B66BDECCWLK_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_XXVPCSRX64B66BDECCWLK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_XXVPCSRXTWOSTOP
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_XXVPCSRXTWOSTOP_FIELD =
{
    "XXVPCSRXTWOSTOP",
#if RU_INCLUDE_DESC
    "",
    "two stops in a row detected"
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_XXVPCSRXTWOSTOP_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_XXVPCSRXTWOSTOP_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_XXVPCSRXTWOSTOP_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_XXVPCSRXTWOSTART
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_XXVPCSRXTWOSTART_FIELD =
{
    "XXVPCSRXTWOSTART",
#if RU_INCLUDE_DESC
    "",
    "two starts in a row detected"
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_XXVPCSRXTWOSTART_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_XXVPCSRXTWOSTART_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_XXVPCSRXTWOSTART_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_XXVPCSRX64B66BIPGDET
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_XXVPCSRX64B66BIPGDET_FIELD =
{
    "XXVPCSRX64B66BIPGDET",
#if RU_INCLUDE_DESC
    "",
    "Invalid inter packet gap detected at 64b66b decoder"
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_XXVPCSRX64B66BIPGDET_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_XXVPCSRX64B66BIPGDET_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_XXVPCSRX64B66BIPGDET_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_XXVPCSRX64B66BDECERR
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_XXVPCSRX64B66BDECERR_FIELD =
{
    "XXVPCSRX64B66BDECERR",
#if RU_INCLUDE_DESC
    "",
    "64b/66b Decode error occured"
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_XXVPCSRX64B66BDECERR_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_XXVPCSRX64B66BDECERR_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_XXVPCSRX64B66BDECERR_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_ECC_ERR_RAM
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_ECC_ERR_RAM_FIELD =
{
    "ECC_ERR_RAM",
#if RU_INCLUDE_DESC
    "",
    "FEC SRAM error."
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_ECC_ERR_RAM_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_ECC_ERR_RAM_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_ECC_ERR_RAM_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FEC_ERROR
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FEC_ERROR_FIELD =
{
    "FEC_ERROR",
#if RU_INCLUDE_DESC
    "",
    "RS(528,514) decoder error. - Fatal"
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FEC_ERROR_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FEC_ERROR_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FEC_ERROR_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FRMR66UNLOCKED
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FRMR66UNLOCKED_FIELD =
{
    "FRMR66UNLOCKED",
#if RU_INCLUDE_DESC
    "",
    "25GBASE-X Sync- The framer has unlocked to sync header. -level"
    "trigger"
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FRMR66UNLOCKED_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FRMR66UNLOCKED_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FRMR66UNLOCKED_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FRMR66UNLOCKEDEDGE
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FRMR66UNLOCKEDEDGE_FIELD =
{
    "FRMR66UNLOCKEDEDGE",
#if RU_INCLUDE_DESC
    "",
    "25GBASE-X Sync- The framer has unlocked to sync header. -edge"
    "trigger"
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FRMR66UNLOCKEDEDGE_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FRMR66UNLOCKEDEDGE_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FRMR66UNLOCKEDEDGE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FRMR66LOCKED
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FRMR66LOCKED_FIELD =
{
    "FRMR66LOCKED",
#if RU_INCLUDE_DESC
    "",
    "25GBASE-X Sync- The framer has locked to sync header. -level trigger"
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FRMR66LOCKED_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FRMR66LOCKED_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FRMR66LOCKED_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FRMR66LOCKEDEDGE
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FRMR66LOCKEDEDGE_FIELD =
{
    "FRMR66LOCKEDEDGE",
#if RU_INCLUDE_DESC
    "",
    "25GBASE-X Sync- The framer has locked to sync header. -edge trigger"
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FRMR66LOCKEDEDGE_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FRMR66LOCKEDEDGE_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FRMR66LOCKEDEDGE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FRMRRSOUTUNLOCK
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FRMRRSOUTUNLOCK_FIELD =
{
    "FRMRRSOUTUNLOCK",
#if RU_INCLUDE_DESC
    "",
    "25GBASE-R Sync- The framer has gone out of lock to the marker after"
    "FEC. -level trigger"
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FRMRRSOUTUNLOCK_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FRMRRSOUTUNLOCK_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FRMRRSOUTUNLOCK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FRMRRSOUTUNLOCKEDGE
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FRMRRSOUTUNLOCKEDGE_FIELD =
{
    "FRMRRSOUTUNLOCKEDGE",
#if RU_INCLUDE_DESC
    "",
    "25GBASE-R Sync- The framer has gone out of lock to the marker after"
    "FEC. -edge trigger"
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FRMRRSOUTUNLOCKEDGE_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FRMRRSOUTUNLOCKEDGE_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FRMRRSOUTUNLOCKEDGE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FRMRRSOUTLOCK
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FRMRRSOUTLOCK_FIELD =
{
    "FRMRRSOUTLOCK",
#if RU_INCLUDE_DESC
    "",
    "25GBASE-R Sync- The framer has locked to the marker after FEC."
    "-level trigger"
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FRMRRSOUTLOCK_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FRMRRSOUTLOCK_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FRMRRSOUTLOCK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FRMRRSOUTLOCKEDGE
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FRMRRSOUTLOCKEDGE_FIELD =
{
    "FRMRRSOUTLOCKEDGE",
#if RU_INCLUDE_DESC
    "",
    "25GBASE-R Sync- The framer has locked to the marker after FEC. -edge"
    "trigger"
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FRMRRSOUTLOCKEDGE_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FRMRRSOUTLOCKEDGE_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FRMRRSOUTLOCKEDGE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FRMRRSINUNLOCK
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FRMRRSINUNLOCK_FIELD =
{
    "FRMRRSINUNLOCK",
#if RU_INCLUDE_DESC
    "",
    "25GBASE-R Sync- The framer has gone out of lock to the marker before"
    "FEC. -level trigger"
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FRMRRSINUNLOCK_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FRMRRSINUNLOCK_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FRMRRSINUNLOCK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FRMRRSINUNLOCKEDGE
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FRMRRSINUNLOCKEDGE_FIELD =
{
    "FRMRRSINUNLOCKEDGE",
#if RU_INCLUDE_DESC
    "",
    "25GBASE-R Sync- The framer has gone out of lock to the marker before"
    "FEC. -edge trigger"
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FRMRRSINUNLOCKEDGE_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FRMRRSINUNLOCKEDGE_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FRMRRSINUNLOCKEDGE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FRMRRSINLOCK
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FRMRRSINLOCK_FIELD =
{
    "FRMRRSINLOCK",
#if RU_INCLUDE_DESC
    "",
    "25GBASE-R Sync- The framer has locked to the marker before FEC."
    "-level trigger"
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FRMRRSINLOCK_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FRMRRSINLOCK_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FRMRRSINLOCK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FRMRRSINLOCKEDGE
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FRMRRSINLOCKEDGE_FIELD =
{
    "FRMRRSINLOCKEDGE",
#if RU_INCLUDE_DESC
    "",
    "25GBASE-R Sync- The framer has locked to the marker before FEC."
    "-edge trigger"
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FRMRRSINLOCKEDGE_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FRMRRSINLOCKEDGE_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FRMRRSINLOCKEDGE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_RESERVED0_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_RESERVED0_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_LLSSRAMSECFLAGMASK
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_LLSSRAMSECFLAGMASK_FIELD =
{
    "LLSSRAMSECFLAGMASK",
#if RU_INCLUDE_DESC
    "",
    "The interrupt mask for lls RX SRAM correction",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_LLSSRAMSECFLAGMASK_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_LLSSRAMSECFLAGMASK_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_LLSSRAMSECFLAGMASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_LLSRXMSGOVERFLOWMASK
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_LLSRXMSGOVERFLOWMASK_FIELD =
{
    "LLSRXMSGOVERFLOWMASK",
#if RU_INCLUDE_DESC
    "",
    "The interrupt mask for lls RX FIFO overflow",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_LLSRXMSGOVERFLOWMASK_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_LLSRXMSGOVERFLOWMASK_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_LLSRXMSGOVERFLOWMASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_LLSRXMSGNOTEMPTYMASK
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_LLSRXMSGNOTEMPTYMASK_FIELD =
{
    "LLSRXMSGNOTEMPTYMASK",
#if RU_INCLUDE_DESC
    "",
    "The interrupt mask for lls RX FIFO not-empty",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_LLSRXMSGNOTEMPTYMASK_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_LLSRXMSGNOTEMPTYMASK_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_LLSRXMSGNOTEMPTYMASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_LOWBERMASK
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_LOWBERMASK_FIELD =
{
    "LOWBERMASK",
#if RU_INCLUDE_DESC
    "",
    "The interrupt mask for low BER",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_LOWBERMASK_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_LOWBERMASK_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_LOWBERMASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_HIGHBERMASK
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_HIGHBERMASK_FIELD =
{
    "HIGHBERMASK",
#if RU_INCLUDE_DESC
    "",
    "The interrupt mask for high BER",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_HIGHBERMASK_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_HIGHBERMASK_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_HIGHBERMASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_INTRSOUTUNDERFLOWMASK
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_INTRSOUTUNDERFLOWMASK_FIELD =
{
    "INTRSOUTUNDERFLOWMASK",
#if RU_INCLUDE_DESC
    "",
    "The RS FEC output underflowed - Fatal",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_INTRSOUTUNDERFLOWMASK_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_INTRSOUTUNDERFLOWMASK_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_INTRSOUTUNDERFLOWMASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_INTRSOUTOVERFLOWMASK
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_INTRSOUTOVERFLOWMASK_FIELD =
{
    "INTRSOUTOVERFLOWMASK",
#if RU_INCLUDE_DESC
    "",
    "The RS FEC output overflowed - Fatal",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_INTRSOUTOVERFLOWMASK_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_INTRSOUTOVERFLOWMASK_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_INTRSOUTOVERFLOWMASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_INTRSFRMRUNDERFLOWMASK
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_INTRSFRMRUNDERFLOWMASK_FIELD =
{
    "INTRSFRMRUNDERFLOWMASK",
#if RU_INCLUDE_DESC
    "",
    "The RS FEC Framer underflowed - Fatal",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_INTRSFRMRUNDERFLOWMASK_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_INTRSFRMRUNDERFLOWMASK_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_INTRSFRMRUNDERFLOWMASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_INTRSFRMROVERFLOWMASK
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_INTRSFRMROVERFLOWMASK_FIELD =
{
    "INTRSFRMROVERFLOWMASK",
#if RU_INCLUDE_DESC
    "",
    "The RS FEC Framer overflowed - Fatal",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_INTRSFRMROVERFLOWMASK_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_INTRSFRMROVERFLOWMASK_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_INTRSFRMROVERFLOWMASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_XXVPCSRX64B66BDECCWLKMASK
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_XXVPCSRX64B66BDECCWLKMASK_FIELD =
{
    "XXVPCSRX64B66BDECCWLKMASK",
#if RU_INCLUDE_DESC
    "",
    "66b codeword lock",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_XXVPCSRX64B66BDECCWLKMASK_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_XXVPCSRX64B66BDECCWLKMASK_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_XXVPCSRX64B66BDECCWLKMASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_XXVPCSRXTWOSTOPMASK
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_XXVPCSRXTWOSTOPMASK_FIELD =
{
    "XXVPCSRXTWOSTOPMASK",
#if RU_INCLUDE_DESC
    "",
    "two stops in a row detected",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_XXVPCSRXTWOSTOPMASK_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_XXVPCSRXTWOSTOPMASK_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_XXVPCSRXTWOSTOPMASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_XXVPCSRXTWOSTARTMASK
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_XXVPCSRXTWOSTARTMASK_FIELD =
{
    "XXVPCSRXTWOSTARTMASK",
#if RU_INCLUDE_DESC
    "",
    "two starts in a row detected",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_XXVPCSRXTWOSTARTMASK_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_XXVPCSRXTWOSTARTMASK_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_XXVPCSRXTWOSTARTMASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_XXVPCSRX64B66BIPGDETMASK
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_XXVPCSRX64B66BIPGDETMASK_FIELD =
{
    "XXVPCSRX64B66BIPGDETMASK",
#if RU_INCLUDE_DESC
    "",
    "Invalid inter packet gap detected at 64b66b decoder",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_XXVPCSRX64B66BIPGDETMASK_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_XXVPCSRX64B66BIPGDETMASK_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_XXVPCSRX64B66BIPGDETMASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_XXVPCSRX64B66BDECERRMASK
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_XXVPCSRX64B66BDECERRMASK_FIELD =
{
    "XXVPCSRX64B66BDECERRMASK",
#if RU_INCLUDE_DESC
    "",
    "64b/66b Decode error occured",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_XXVPCSRX64B66BDECERRMASK_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_XXVPCSRX64B66BDECERRMASK_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_XXVPCSRX64B66BDECERRMASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_ECC_ERR_RAMMASK
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_ECC_ERR_RAMMASK_FIELD =
{
    "ECC_ERR_RAMMASK",
#if RU_INCLUDE_DESC
    "",
    "FEC SRAM error.",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_ECC_ERR_RAMMASK_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_ECC_ERR_RAMMASK_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_ECC_ERR_RAMMASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FEC_ERRORMASK
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FEC_ERRORMASK_FIELD =
{
    "FEC_ERRORMASK",
#if RU_INCLUDE_DESC
    "",
    "Fatal RS(528,514) decoder error.",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FEC_ERRORMASK_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FEC_ERRORMASK_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FEC_ERRORMASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FRMR66UNLOCKEDMASK
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FRMR66UNLOCKEDMASK_FIELD =
{
    "FRMR66UNLOCKEDMASK",
#if RU_INCLUDE_DESC
    "",
    "25GBASE-R Sync- The framer has unlocked to sync header. -level"
    "trigger",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FRMR66UNLOCKEDMASK_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FRMR66UNLOCKEDMASK_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FRMR66UNLOCKEDMASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FRMR66UNLOCKEDEDGEMASK
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FRMR66UNLOCKEDEDGEMASK_FIELD =
{
    "FRMR66UNLOCKEDEDGEMASK",
#if RU_INCLUDE_DESC
    "",
    "25GBASE-R Sync- The framer has unlocked to sync header. -edge"
    "trigger",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FRMR66UNLOCKEDEDGEMASK_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FRMR66UNLOCKEDEDGEMASK_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FRMR66UNLOCKEDEDGEMASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FRMR66LOCKEDMASK
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FRMR66LOCKEDMASK_FIELD =
{
    "FRMR66LOCKEDMASK",
#if RU_INCLUDE_DESC
    "",
    "25GBASE-R Sync- The framer has locked to sync header. -level trigger",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FRMR66LOCKEDMASK_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FRMR66LOCKEDMASK_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FRMR66LOCKEDMASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FRMR66LOCKEDEDGEMASK
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FRMR66LOCKEDEDGEMASK_FIELD =
{
    "FRMR66LOCKEDEDGEMASK",
#if RU_INCLUDE_DESC
    "",
    "25GBASE-R Sync- The framer has locked to sync header. -edge trigger",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FRMR66LOCKEDEDGEMASK_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FRMR66LOCKEDEDGEMASK_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FRMR66LOCKEDEDGEMASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FRMRRSOUTUNLOCKMASK
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FRMRRSOUTUNLOCKMASK_FIELD =
{
    "FRMRRSOUTUNLOCKMASK",
#if RU_INCLUDE_DESC
    "",
    "25GBASE-RSFEC Sync- The framer has gone out of lock to the marker"
    "after FEC. -level trigger",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FRMRRSOUTUNLOCKMASK_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FRMRRSOUTUNLOCKMASK_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FRMRRSOUTUNLOCKMASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FRMRRSOUTUNLOCKEDGEMASK
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FRMRRSOUTUNLOCKEDGEMASK_FIELD =
{
    "FRMRRSOUTUNLOCKEDGEMASK",
#if RU_INCLUDE_DESC
    "",
    "25GBASE-RSFEC Sync- The framer has gone out of lock to the marker"
    "after FEC. -edge trigger",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FRMRRSOUTUNLOCKEDGEMASK_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FRMRRSOUTUNLOCKEDGEMASK_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FRMRRSOUTUNLOCKEDGEMASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FRMRRSOUTLOCKMASK
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FRMRRSOUTLOCKMASK_FIELD =
{
    "FRMRRSOUTLOCKMASK",
#if RU_INCLUDE_DESC
    "",
    "25GBASE-RSFEC Sync- The framer has locked to the marker after FEC."
    "-level trigger",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FRMRRSOUTLOCKMASK_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FRMRRSOUTLOCKMASK_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FRMRRSOUTLOCKMASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FRMRRSOUTLOCKEDGEMASK
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FRMRRSOUTLOCKEDGEMASK_FIELD =
{
    "FRMRRSOUTLOCKEDGEMASK",
#if RU_INCLUDE_DESC
    "",
    "25GBASE-RSFEC Sync- The framer has locked to the marker after FEC."
    "-edge trigger",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FRMRRSOUTLOCKEDGEMASK_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FRMRRSOUTLOCKEDGEMASK_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FRMRRSOUTLOCKEDGEMASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FRMRRSINUNLOCKMASK
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FRMRRSINUNLOCKMASK_FIELD =
{
    "FRMRRSINUNLOCKMASK",
#if RU_INCLUDE_DESC
    "",
    "25GBASE-RSFEC Sync- The framer has gone out of lock to the marker"
    "before FEC. -level trigger",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FRMRRSINUNLOCKMASK_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FRMRRSINUNLOCKMASK_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FRMRRSINUNLOCKMASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FRMRRSINUNLOCKEDGEMASK
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FRMRRSINUNLOCKEDGEMASK_FIELD =
{
    "FRMRRSINUNLOCKEDGEMASK",
#if RU_INCLUDE_DESC
    "",
    "25GBASE-RSFEC Sync- The framer has gone out of lock to the marker"
    "before FEC. -edge trigger",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FRMRRSINUNLOCKEDGEMASK_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FRMRRSINUNLOCKEDGEMASK_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FRMRRSINUNLOCKEDGEMASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FRMRRSINLOCKMASK
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FRMRRSINLOCKMASK_FIELD =
{
    "FRMRRSINLOCKMASK",
#if RU_INCLUDE_DESC
    "",
    "25GBASE-RSFEC Sync- The framer has locked to the marker before FEC."
    "-level trigger",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FRMRRSINLOCKMASK_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FRMRRSINLOCKMASK_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FRMRRSINLOCKMASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FRMRRSINLOCKEDGEMASK
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FRMRRSINLOCKEDGEMASK_FIELD =
{
    "FRMRRSINLOCKEDGEMASK",
#if RU_INCLUDE_DESC
    "",
    "25GBASE-RSFEC Sync- The framer has locked to the marker before FEC."
    "-edge trigger",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FRMRRSINLOCKEDGEMASK_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FRMRRSINLOCKEDGEMASK_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FRMRRSINLOCKEDGEMASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_INTERUPT_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_INTERUPT_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_PCS0_XXV_PCS_TX_INTERUPT_RESERVED0_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_INTERUPT_RESERVED0_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_INTERUPT_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_INTERUPT_INT_LDPC_ENCODER
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_INTERUPT_INT_LDPC_ENCODER_FIELD =
{
    "INT_LDPC_ENCODER",
#if RU_INCLUDE_DESC
    "",
    "Top-level interrupt from the LDPC encoder."
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_PCS0_XXV_PCS_TX_INTERUPT_INT_LDPC_ENCODER_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_INTERUPT_INT_LDPC_ENCODER_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_INTERUPT_INT_LDPC_ENCODER_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_INTERUPT_INTPARITYMISSALIGN
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_INTERUPT_INTPARITYMISSALIGN_FIELD =
{
    "INTPARITYMISSALIGN",
#if RU_INCLUDE_DESC
    "",
    "Tx Data is not aligned with parity - Non-Fatal, but service"
    "affecting.  The SM will realign on the next parity block."
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_PCS0_XXV_PCS_TX_INTERUPT_INTPARITYMISSALIGN_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_INTERUPT_INTPARITYMISSALIGN_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_INTERUPT_INTPARITYMISSALIGN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_INTERUPT_INTDAPAGBUNDERFLOW
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_INTERUPT_INTDAPAGBUNDERFLOW_FIELD =
{
    "INTDAPAGBUNDERFLOW",
#if RU_INCLUDE_DESC
    "",
    "Tx Data FEC output gearbox underflow -Fatal"
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_PCS0_XXV_PCS_TX_INTERUPT_INTDAPAGBUNDERFLOW_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_INTERUPT_INTDAPAGBUNDERFLOW_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_INTERUPT_INTDAPAGBUNDERFLOW_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_INTERUPT_INTDAPAGBOVERFLOW
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_INTERUPT_INTDAPAGBOVERFLOW_FIELD =
{
    "INTDAPAGBOVERFLOW",
#if RU_INCLUDE_DESC
    "",
    "Tx Data FEC output gearbox overflow -Fatal"
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_PCS0_XXV_PCS_TX_INTERUPT_INTDAPAGBOVERFLOW_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_INTERUPT_INTDAPAGBOVERFLOW_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_INTERUPT_INTDAPAGBOVERFLOW_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_INTERUPT_INTFECGBUNDERFLOW
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_INTERUPT_INTFECGBUNDERFLOW_FIELD =
{
    "INTFECGBUNDERFLOW",
#if RU_INCLUDE_DESC
    "",
    "Tx Data FEC input gearbox underflow -Fatal"
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_PCS0_XXV_PCS_TX_INTERUPT_INTFECGBUNDERFLOW_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_INTERUPT_INTFECGBUNDERFLOW_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_INTERUPT_INTFECGBUNDERFLOW_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_INTERUPT_INTFECGBOVERFLOW
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_INTERUPT_INTFECGBOVERFLOW_FIELD =
{
    "INTFECGBOVERFLOW",
#if RU_INCLUDE_DESC
    "",
    "Tx Data FEC input gearbox overflow -Fatal"
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_PCS0_XXV_PCS_TX_INTERUPT_INTFECGBOVERFLOW_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_INTERUPT_INTFECGBOVERFLOW_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_INTERUPT_INTFECGBOVERFLOW_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_INTERUPT_INTOUTLBGBUNDERFLOW
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_INTERUPT_INTOUTLBGBUNDERFLOW_FIELD =
{
    "INTOUTLBGBUNDERFLOW",
#if RU_INCLUDE_DESC
    "",
    "Tx Data output loopback gearbox underflow -Fatal"
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_PCS0_XXV_PCS_TX_INTERUPT_INTOUTLBGBUNDERFLOW_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_INTERUPT_INTOUTLBGBUNDERFLOW_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_INTERUPT_INTOUTLBGBUNDERFLOW_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_INTERUPT_INTOUTLBGBOVERFLOW
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_INTERUPT_INTOUTLBGBOVERFLOW_FIELD =
{
    "INTOUTLBGBOVERFLOW",
#if RU_INCLUDE_DESC
    "",
    "Tx Data output loopback gearbox overflow -Fatal"
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_PCS0_XXV_PCS_TX_INTERUPT_INTOUTLBGBOVERFLOW_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_INTERUPT_INTOUTLBGBOVERFLOW_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_INTERUPT_INTOUTLBGBOVERFLOW_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_INTERUPT_INTOUTGBUNDERFLOW
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_INTERUPT_INTOUTGBUNDERFLOW_FIELD =
{
    "INTOUTGBUNDERFLOW",
#if RU_INCLUDE_DESC
    "",
    "Tx Data output gearbox underflow -Fatal"
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_PCS0_XXV_PCS_TX_INTERUPT_INTOUTGBUNDERFLOW_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_INTERUPT_INTOUTGBUNDERFLOW_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_INTERUPT_INTOUTGBUNDERFLOW_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_INTERUPT_INTOUTGBOVERFLOW
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_INTERUPT_INTOUTGBOVERFLOW_FIELD =
{
    "INTOUTGBOVERFLOW",
#if RU_INCLUDE_DESC
    "",
    "Tx Data output gearbox overflow -Fatal"
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_PCS0_XXV_PCS_TX_INTERUPT_INTOUTGBOVERFLOW_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_INTERUPT_INTOUTGBOVERFLOW_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_INTERUPT_INTOUTGBOVERFLOW_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_INTERUPT_LINK_FAULT
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_INTERUPT_LINK_FAULT_FIELD =
{
    "LINK_FAULT",
#if RU_INCLUDE_DESC
    "",
    "Remote TX Fault indication - Functional"
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_PCS0_XXV_PCS_TX_INTERUPT_LINK_FAULT_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_INTERUPT_LINK_FAULT_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_INTERUPT_LINK_FAULT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_INTERUPT_INT_XCODE_4X66_1X257_INVLD_SH
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_INTERUPT_INT_XCODE_4X66_1X257_INVLD_SH_FIELD =
{
    "INT_XCODE_4X66_1X257_INVLD_SH",
#if RU_INCLUDE_DESC
    "",
    "invalid TX 257b encode value - non-fatal"
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_PCS0_XXV_PCS_TX_INTERUPT_INT_XCODE_4X66_1X257_INVLD_SH_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_INTERUPT_INT_XCODE_4X66_1X257_INVLD_SH_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_INTERUPT_INT_XCODE_4X66_1X257_INVLD_SH_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_INTERUPT_LASEROUTDIS
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_INTERUPT_LASEROUTDIS_FIELD =
{
    "LASEROUTDIS",
#if RU_INCLUDE_DESC
    "",
    "laser is disabled - level triggered - Informational"
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_PCS0_XXV_PCS_TX_INTERUPT_LASEROUTDIS_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_INTERUPT_LASEROUTDIS_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_INTERUPT_LASEROUTDIS_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_INTERUPT_LASEROUTDISEDGE
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_INTERUPT_LASEROUTDISEDGE_FIELD =
{
    "LASEROUTDISEDGE",
#if RU_INCLUDE_DESC
    "",
    "laser is disabled - edge triggered - Informational"
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_PCS0_XXV_PCS_TX_INTERUPT_LASEROUTDISEDGE_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_INTERUPT_LASEROUTDISEDGE_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_INTERUPT_LASEROUTDISEDGE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_INTERUPT_LASEROUTEN
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_INTERUPT_LASEROUTEN_FIELD =
{
    "LASEROUTEN",
#if RU_INCLUDE_DESC
    "",
    "laser is enabled - level triggered - Informational"
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_PCS0_XXV_PCS_TX_INTERUPT_LASEROUTEN_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_INTERUPT_LASEROUTEN_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_INTERUPT_LASEROUTEN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_INTERUPT_LASEROUTENEDGE
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_INTERUPT_LASEROUTENEDGE_FIELD =
{
    "LASEROUTENEDGE",
#if RU_INCLUDE_DESC
    "",
    "laser is enabled - edge triggered - Informational"
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_PCS0_XXV_PCS_TX_INTERUPT_LASEROUTENEDGE_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_INTERUPT_LASEROUTENEDGE_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_INTERUPT_LASEROUTENEDGE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_INT_MASK_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_INT_MASK_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_PCS0_XXV_PCS_TX_INT_MASK_RESERVED0_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_INT_MASK_RESERVED0_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_INT_MASK_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_INT_MASK_INT_LDPC_ENCODER_MASK
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_INT_MASK_INT_LDPC_ENCODER_MASK_FIELD =
{
    "INT_LDPC_ENCODER_MASK",
#if RU_INCLUDE_DESC
    "",
    "Top-level interrupt from the LDPC encoder.",
#endif
    WAN_PCS0_XXV_PCS_TX_INT_MASK_INT_LDPC_ENCODER_MASK_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_INT_MASK_INT_LDPC_ENCODER_MASK_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_INT_MASK_INT_LDPC_ENCODER_MASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_INT_MASK_INTPARITYMISSALIGNMASK
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_INT_MASK_INTPARITYMISSALIGNMASK_FIELD =
{
    "INTPARITYMISSALIGNMASK",
#if RU_INCLUDE_DESC
    "",
    "Tx Data is not aligned with parity - Non-Fatal, but service"
    "affecting.  The SM will realign on the next parity block.",
#endif
    WAN_PCS0_XXV_PCS_TX_INT_MASK_INTPARITYMISSALIGNMASK_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_INT_MASK_INTPARITYMISSALIGNMASK_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_INT_MASK_INTPARITYMISSALIGNMASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_INT_MASK_INTDAPAGBUNDERFLOWMASK
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_INT_MASK_INTDAPAGBUNDERFLOWMASK_FIELD =
{
    "INTDAPAGBUNDERFLOWMASK",
#if RU_INCLUDE_DESC
    "",
    "Tx Data FEC output gearbox underflow -Fatal",
#endif
    WAN_PCS0_XXV_PCS_TX_INT_MASK_INTDAPAGBUNDERFLOWMASK_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_INT_MASK_INTDAPAGBUNDERFLOWMASK_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_INT_MASK_INTDAPAGBUNDERFLOWMASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_INT_MASK_INTDAPAGBOVERFLOWMASK
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_INT_MASK_INTDAPAGBOVERFLOWMASK_FIELD =
{
    "INTDAPAGBOVERFLOWMASK",
#if RU_INCLUDE_DESC
    "",
    "Tx Data FEC output gearbox overflow -Fatal",
#endif
    WAN_PCS0_XXV_PCS_TX_INT_MASK_INTDAPAGBOVERFLOWMASK_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_INT_MASK_INTDAPAGBOVERFLOWMASK_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_INT_MASK_INTDAPAGBOVERFLOWMASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_INT_MASK_INTFECGBUNDERFLOWMASK
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_INT_MASK_INTFECGBUNDERFLOWMASK_FIELD =
{
    "INTFECGBUNDERFLOWMASK",
#if RU_INCLUDE_DESC
    "",
    "Tx Data FEC input gearbox underflow -Fatal",
#endif
    WAN_PCS0_XXV_PCS_TX_INT_MASK_INTFECGBUNDERFLOWMASK_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_INT_MASK_INTFECGBUNDERFLOWMASK_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_INT_MASK_INTFECGBUNDERFLOWMASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_INT_MASK_INTFECGBOVERFLOWMASK
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_INT_MASK_INTFECGBOVERFLOWMASK_FIELD =
{
    "INTFECGBOVERFLOWMASK",
#if RU_INCLUDE_DESC
    "",
    "Tx Data FEC input gearbox overflow -Fatal",
#endif
    WAN_PCS0_XXV_PCS_TX_INT_MASK_INTFECGBOVERFLOWMASK_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_INT_MASK_INTFECGBOVERFLOWMASK_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_INT_MASK_INTFECGBOVERFLOWMASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_INT_MASK_INTOUTLBGBUNDERFLOWMASK
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_INT_MASK_INTOUTLBGBUNDERFLOWMASK_FIELD =
{
    "INTOUTLBGBUNDERFLOWMASK",
#if RU_INCLUDE_DESC
    "",
    "Tx Data output loopback gearbox underflow -Fatal",
#endif
    WAN_PCS0_XXV_PCS_TX_INT_MASK_INTOUTLBGBUNDERFLOWMASK_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_INT_MASK_INTOUTLBGBUNDERFLOWMASK_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_INT_MASK_INTOUTLBGBUNDERFLOWMASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_INT_MASK_INTOUTLBGBOVERFLOWMASK
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_INT_MASK_INTOUTLBGBOVERFLOWMASK_FIELD =
{
    "INTOUTLBGBOVERFLOWMASK",
#if RU_INCLUDE_DESC
    "",
    "Tx Data output loopback gearbox overflow -Fatal",
#endif
    WAN_PCS0_XXV_PCS_TX_INT_MASK_INTOUTLBGBOVERFLOWMASK_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_INT_MASK_INTOUTLBGBOVERFLOWMASK_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_INT_MASK_INTOUTLBGBOVERFLOWMASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_INT_MASK_INTOUTGBUNDERFLOWMASK
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_INT_MASK_INTOUTGBUNDERFLOWMASK_FIELD =
{
    "INTOUTGBUNDERFLOWMASK",
#if RU_INCLUDE_DESC
    "",
    "Tx Data output gearbox underflow -Fatal",
#endif
    WAN_PCS0_XXV_PCS_TX_INT_MASK_INTOUTGBUNDERFLOWMASK_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_INT_MASK_INTOUTGBUNDERFLOWMASK_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_INT_MASK_INTOUTGBUNDERFLOWMASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_INT_MASK_INTOUTGBOVERFLOWMASK
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_INT_MASK_INTOUTGBOVERFLOWMASK_FIELD =
{
    "INTOUTGBOVERFLOWMASK",
#if RU_INCLUDE_DESC
    "",
    "Tx Data output gearbox overflow -Fatal",
#endif
    WAN_PCS0_XXV_PCS_TX_INT_MASK_INTOUTGBOVERFLOWMASK_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_INT_MASK_INTOUTGBOVERFLOWMASK_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_INT_MASK_INTOUTGBOVERFLOWMASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_INT_MASK_LINK_FAULTMASK
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_INT_MASK_LINK_FAULTMASK_FIELD =
{
    "LINK_FAULTMASK",
#if RU_INCLUDE_DESC
    "",
    "Remote TX Fault indication",
#endif
    WAN_PCS0_XXV_PCS_TX_INT_MASK_LINK_FAULTMASK_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_INT_MASK_LINK_FAULTMASK_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_INT_MASK_LINK_FAULTMASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_INT_MASK_INT_XCODE_4X66_1X257_INVLD_SHMASK
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_INT_MASK_INT_XCODE_4X66_1X257_INVLD_SHMASK_FIELD =
{
    "INT_XCODE_4X66_1X257_INVLD_SHMASK",
#if RU_INCLUDE_DESC
    "",
    "invalid TX 257b encode value.",
#endif
    WAN_PCS0_XXV_PCS_TX_INT_MASK_INT_XCODE_4X66_1X257_INVLD_SHMASK_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_INT_MASK_INT_XCODE_4X66_1X257_INVLD_SHMASK_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_INT_MASK_INT_XCODE_4X66_1X257_INVLD_SHMASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_INT_MASK_LASEROUTDISMASK
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_INT_MASK_LASEROUTDISMASK_FIELD =
{
    "LASEROUTDISMASK",
#if RU_INCLUDE_DESC
    "",
    "laser is disabled - level triggered",
#endif
    WAN_PCS0_XXV_PCS_TX_INT_MASK_LASEROUTDISMASK_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_INT_MASK_LASEROUTDISMASK_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_INT_MASK_LASEROUTDISMASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_INT_MASK_LASEROUTDISEDGEMASK
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_INT_MASK_LASEROUTDISEDGEMASK_FIELD =
{
    "LASEROUTDISEDGEMASK",
#if RU_INCLUDE_DESC
    "",
    "laser is disabled - edge triggered",
#endif
    WAN_PCS0_XXV_PCS_TX_INT_MASK_LASEROUTDISEDGEMASK_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_INT_MASK_LASEROUTDISEDGEMASK_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_INT_MASK_LASEROUTDISEDGEMASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_INT_MASK_LASEROUTENMASK
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_INT_MASK_LASEROUTENMASK_FIELD =
{
    "LASEROUTENMASK",
#if RU_INCLUDE_DESC
    "",
    "laser is enabled - level triggered",
#endif
    WAN_PCS0_XXV_PCS_TX_INT_MASK_LASEROUTENMASK_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_INT_MASK_LASEROUTENMASK_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_INT_MASK_LASEROUTENMASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_INT_MASK_LASEROUTENEDGEMASK
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_INT_MASK_LASEROUTENEDGEMASK_FIELD =
{
    "LASEROUTENEDGEMASK",
#if RU_INCLUDE_DESC
    "",
    "laser is enabled - edge triggered",
#endif
    WAN_PCS0_XXV_PCS_TX_INT_MASK_LASEROUTENEDGEMASK_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_INT_MASK_LASEROUTENEDGEMASK_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_INT_MASK_LASEROUTENEDGEMASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_CTL_CFGBITALIGNOUT
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_CTL_CFGBITALIGNOUT_FIELD =
{
    "CFGBITALIGNOUT",
#if RU_INCLUDE_DESC
    "",
    "sets the transmit bit phase alignment for testing - debug only",
#endif
    WAN_PCS0_XXV_PCS_TX_CTL_CFGBITALIGNOUT_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_CTL_CFGBITALIGNOUT_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_CTL_CFGBITALIGNOUT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_CTL_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_CTL_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_PCS0_XXV_PCS_TX_CTL_RESERVED0_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_CTL_RESERVED0_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_CTL_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_CTL_CFGCL49ORDERDIS
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_CTL_CFGCL49ORDERDIS_FIELD =
{
    "CFGCL49ORDERDIS",
#if RU_INCLUDE_DESC
    "",
    "Setting this bit disables CL49 control sequence order enforcement."
    "This should be set in EPON mode, and cleared in AE modes.  EPON mode"
    "uses sequences such as /S(start)-> /S(start) which would result in a"
    "/E(error) in normal AE mode.",
#endif
    WAN_PCS0_XXV_PCS_TX_CTL_CFGCL49ORDERDIS_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_CTL_CFGCL49ORDERDIS_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_CTL_CFGCL49ORDERDIS_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_CTL_CFGLDPCOUTENDIANFLIP
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_CTL_CFGLDPCOUTENDIANFLIP_FIELD =
{
    "CFGLDPCOUTENDIANFLIP",
#if RU_INCLUDE_DESC
    "",
    "Flips 256b endianess going out of LDPC encoder",
#endif
    WAN_PCS0_XXV_PCS_TX_CTL_CFGLDPCOUTENDIANFLIP_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_CTL_CFGLDPCOUTENDIANFLIP_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_CTL_CFGLDPCOUTENDIANFLIP_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_CTL_CFGLDPCINENDIANFLIP
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_CTL_CFGLDPCINENDIANFLIP_FIELD =
{
    "CFGLDPCINENDIANFLIP",
#if RU_INCLUDE_DESC
    "",
    "Flips 256b endianess going into LDPC encoder",
#endif
    WAN_PCS0_XXV_PCS_TX_CTL_CFGLDPCINENDIANFLIP_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_CTL_CFGLDPCINENDIANFLIP_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_CTL_CFGLDPCINENDIANFLIP_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_CTL_CFGDIFFENCODE
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_CTL_CFGDIFFENCODE_FIELD =
{
    "CFGDIFFENCODE",
#if RU_INCLUDE_DESC
    "",
    "Enables differential encoding per IEEE figure 142.3.1.  This is an"
    "optional feature.",
#endif
    WAN_PCS0_XXV_PCS_TX_CTL_CFGDIFFENCODE_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_CTL_CFGDIFFENCODE_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_CTL_CFGDIFFENCODE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_CTL_PCSSM
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_CTL_PCSSM_FIELD =
{
    "PCSSM",
#if RU_INCLUDE_DESC
    "",
    "PCS State Machine - Debug only",
#endif
    WAN_PCS0_XXV_PCS_TX_CTL_PCSSM_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_CTL_PCSSM_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_CTL_PCSSM_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_CTL_CFGFULLLDPCCW
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_CTL_CFGFULLLDPCCW_FIELD =
{
    "CFGFULLLDPCCW",
#if RU_INCLUDE_DESC
    "",
    "allows only full LDPC CW to be sent. Debug only",
#endif
    WAN_PCS0_XXV_PCS_TX_CTL_CFGFULLLDPCCW_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_CTL_CFGFULLLDPCCW_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_CTL_CFGFULLLDPCCW_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_CTL_CFGSHORTLASERON
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_CTL_CFGSHORTLASERON_FIELD =
{
    "CFGSHORTLASERON",
#if RU_INCLUDE_DESC
    "",
    "Allows LDPC encoding to occur in parallel to laser turn on in ONU"
    "mode.  This mode results in timing jitter on the XGMII and should"
    "not be used.  In RSFEC mode this bit is used to enable simulation"
    "speedup.",
#endif
    WAN_PCS0_XXV_PCS_TX_CTL_CFGSHORTLASERON_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_CTL_CFGSHORTLASERON_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_CTL_CFGSHORTLASERON_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_CTL_CFGTXPCSMODE
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_CTL_CFGTXPCSMODE_FIELD =
{
    "CFGTXPCSMODE",
#if RU_INCLUDE_DESC
    "",
    "configures the operating mode 0-ldpc, 1-RSFEC, 2-66b, 3-disable.  It"
    "is recommended to go to disable between configuring modes.",
#endif
    WAN_PCS0_XXV_PCS_TX_CTL_CFGTXPCSMODE_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_CTL_CFGTXPCSMODE_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_CTL_CFGTXPCSMODE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_CTL_CFGENRMTFAULTDET
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_CTL_CFGENRMTFAULTDET_FIELD =
{
    "CFGENRMTFAULTDET",
#if RU_INCLUDE_DESC
    "",
    "Enables remote fault detect.",
#endif
    WAN_PCS0_XXV_PCS_TX_CTL_CFGENRMTFAULTDET_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_CTL_CFGENRMTFAULTDET_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_CTL_CFGENRMTFAULTDET_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_CTL_CFGLASEROFF
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_CTL_CFGLASEROFF_FIELD =
{
    "CFGLASEROFF",
#if RU_INCLUDE_DESC
    "",
    "This bit forces the laser off in AE and OLT modes",
#endif
    WAN_PCS0_XXV_PCS_TX_CTL_CFGLASEROFF_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_CTL_CFGLASEROFF_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_CTL_CFGLASEROFF_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_CTL_CFGLASERON
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_CTL_CFGLASERON_FIELD =
{
    "CFGLASERON",
#if RU_INCLUDE_DESC
    "",
    "This bit forces the laser on in ONU mode",
#endif
    WAN_PCS0_XXV_PCS_TX_CTL_CFGLASERON_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_CTL_CFGLASERON_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_CTL_CFGLASERON_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_CTL_CFGRXTX64BLOOPBACK
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_CTL_CFGRXTX64BLOOPBACK_FIELD =
{
    "CFGRXTX64BLOOPBACK",
#if RU_INCLUDE_DESC
    "",
    "This loopbacks data from the RX to the TX at the 64b interface.  The"
    "RX and TX clocks must be also set the same bit rate.",
#endif
    WAN_PCS0_XXV_PCS_TX_CTL_CFGRXTX64BLOOPBACK_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_CTL_CFGRXTX64BLOOPBACK_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_CTL_CFGRXTX64BLOOPBACK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_CTL_CFGSCRDISABLE
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_CTL_CFGSCRDISABLE_FIELD =
{
    "CFGSCRDISABLE",
#if RU_INCLUDE_DESC
    "",
    "This bit disables the scrambler",
#endif
    WAN_PCS0_XXV_PCS_TX_CTL_CFGSCRDISABLE_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_CTL_CFGSCRDISABLE_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_CTL_CFGSCRDISABLE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_CTL_CFG10GUP
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_CTL_CFG10GUP_FIELD =
{
    "CFG10GUP",
#if RU_INCLUDE_DESC
    "",
    "This bit sets upstream to 10Gbps rate",
#endif
    WAN_PCS0_XXV_PCS_TX_CTL_CFG10GUP_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_CTL_CFG10GUP_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_CTL_CFG10GUP_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_CTL_CFGOLT
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_CTL_CFGOLT_FIELD =
{
    "CFGOLT",
#if RU_INCLUDE_DESC
    "",
    "This sets the pcs into OLT mode",
#endif
    WAN_PCS0_XXV_PCS_TX_CTL_CFGOLT_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_CTL_CFGOLT_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_CTL_CFGOLT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_CTL_2_CFGLEGACYSOB
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_CTL_2_CFGLEGACYSOB_FIELD =
{
    "CFGLEGACYSOB",
#if RU_INCLUDE_DESC
    "",
    "Enable legacy SOB.",
#endif
    WAN_PCS0_XXV_PCS_TX_CTL_2_CFGLEGACYSOB_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_CTL_2_CFGLEGACYSOB_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_CTL_2_CFGLEGACYSOB_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_CTL_2_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_CTL_2_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_PCS0_XXV_PCS_TX_CTL_2_RESERVED0_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_CTL_2_RESERVED0_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_CTL_2_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_CTL_2_CFGOUTLATENCY
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_CTL_2_CFGOUTLATENCY_FIELD =
{
    "CFGOUTLATENCY",
#if RU_INCLUDE_DESC
    "",
    "sets the latency through the LDPC pipeline. This value needs to be"
    "set to the maximum  LDPC encoder latency. This register should be"
    "set to 0 in RS and 10 in RSFEC modes. The units are 257b blocks.",
#endif
    WAN_PCS0_XXV_PCS_TX_CTL_2_CFGOUTLATENCY_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_CTL_2_CFGOUTLATENCY_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_CTL_2_CFGOUTLATENCY_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_CTL_2_CFGINLATENCY
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_CTL_2_CFGINLATENCY_FIELD =
{
    "CFGINLATENCY",
#if RU_INCLUDE_DESC
    "",
    "sets the latency through the LDPC pipeline. This value needs to be"
    "set to the minimum latency of the LDPC encoder.  The default should"
    "be to set this value to 0.  Increasing this value will allow the"
    "laser turn-on time to overlap with the encoder latency.  This"
    "register should be set to 0 in RS and 10 in RSFEC modes. The units"
    "are 257b blocks.",
#endif
    WAN_PCS0_XXV_PCS_TX_CTL_2_CFGINLATENCY_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_CTL_2_CFGINLATENCY_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_CTL_2_CFGINLATENCY_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_FRAME_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_FRAME_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_PCS0_XXV_PCS_TX_FRAME_RESERVED0_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_FRAME_RESERVED0_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_FRAME_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_FRAME_CFGLDPCFRMHDRINV
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_FRAME_CFGLDPCFRMHDRINV_FIELD =
{
    "CFGLDPCFRMHDRINV",
#if RU_INCLUDE_DESC
    "",
    "This register alternates the polarity of the cfgLdpcFrmHdr every"
    "other frame.  This bit should be used when scrambling is disabled to"
    "prevent false locking",
#endif
    WAN_PCS0_XXV_PCS_TX_FRAME_CFGLDPCFRMHDRINV_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_FRAME_CFGLDPCFRMHDRINV_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_FRAME_CFGLDPCFRMHDRINV_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_FRAME_CFGLDPCFRMHDR
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_FRAME_CFGLDPCFRMHDR_FIELD =
{
    "CFGLDPCFRMHDR",
#if RU_INCLUDE_DESC
    "",
    "This register sets the framing bits for 25G EPON.  These its are"
    "sent between parity and data",
#endif
    WAN_PCS0_XXV_PCS_TX_FRAME_CFGLDPCFRMHDR_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_FRAME_CFGLDPCFRMHDR_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_FRAME_CFGLDPCFRMHDR_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_LASER_DELAY_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_LASER_DELAY_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_PCS0_XXV_PCS_TX_LASER_DELAY_RESERVED0_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_LASER_DELAY_RESERVED0_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_LASER_DELAY_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_LASER_DELAY_CFGLASEROFFDLY
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_LASER_DELAY_CFGLASEROFFDLY_FIELD =
{
    "CFGLASEROFFDLY",
#if RU_INCLUDE_DESC
    "",
    "The time prior/post start of data to disable the laser.  The units"
    "are 2.5ns.  The msb is a sign bit.  A calibration offset due to the"
    "latency of the SERDES will need to apply.  This will need to be"
    "characterized in e2e simulations.  The output of the gearbox has a"
    "+17.5ns inherent offset in addition to the SERDES delay.",
#endif
    WAN_PCS0_XXV_PCS_TX_LASER_DELAY_CFGLASEROFFDLY_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_LASER_DELAY_CFGLASEROFFDLY_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_LASER_DELAY_CFGLASEROFFDLY_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_LASER_DELAY_RESERVED1
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_LASER_DELAY_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_PCS0_XXV_PCS_TX_LASER_DELAY_RESERVED1_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_LASER_DELAY_RESERVED1_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_LASER_DELAY_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_LASER_DELAY_CFGLASERONDLY
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_LASER_DELAY_CFGLASERONDLY_FIELD =
{
    "CFGLASERONDLY",
#if RU_INCLUDE_DESC
    "",
    "The time prior/post start of data to enable the laser.  The units"
    "are 2.5ns.  The msb is a sign bit. A calibration offset due to the"
    "latency of the SERDES will need to apply.  This will need to be"
    "characterized in e2e simulations.  The output of the gearbox has a"
    "+5ns inherent offset in addition to the SERDES delay.",
#endif
    WAN_PCS0_XXV_PCS_TX_LASER_DELAY_CFGLASERONDLY_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_LASER_DELAY_CFGLASERONDLY_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_LASER_DELAY_CFGLASERONDLY_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_BER_INJECT_1_CFGTXBITERRORMASK_1
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_BER_INJECT_1_CFGTXBITERRORMASK_1_FIELD =
{
    "CFGTXBITERRORMASK_1",
#if RU_INCLUDE_DESC
    "",
    "The bit field to xor into 64b or 66b data.  Set to 1 to error a bit",
#endif
    WAN_PCS0_XXV_PCS_TX_BER_INJECT_1_CFGTXBITERRORMASK_1_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_BER_INJECT_1_CFGTXBITERRORMASK_1_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_BER_INJECT_1_CFGTXBITERRORMASK_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_BER_INJECT_2_CFGTXBITERRORMASK_2
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_BER_INJECT_2_CFGTXBITERRORMASK_2_FIELD =
{
    "CFGTXBITERRORMASK_2",
#if RU_INCLUDE_DESC
    "",
    "The bit field to xor into 64b or 66b data.  Set to 1 to error a bit",
#endif
    WAN_PCS0_XXV_PCS_TX_BER_INJECT_2_CFGTXBITERRORMASK_2_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_BER_INJECT_2_CFGTXBITERRORMASK_2_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_BER_INJECT_2_CFGTXBITERRORMASK_2_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_BER_INJECT_3_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_BER_INJECT_3_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_PCS0_XXV_PCS_TX_BER_INJECT_3_RESERVED0_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_BER_INJECT_3_RESERVED0_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_BER_INJECT_3_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_BER_INJECT_3_CFGTXBITERROROFFSET
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_BER_INJECT_3_CFGTXBITERROROFFSET_FIELD =
{
    "CFGTXBITERROROFFSET",
#if RU_INCLUDE_DESC
    "",
    "This sets the initial error position in ONU mode relative to the"
    "start of the burst.",
#endif
    WAN_PCS0_XXV_PCS_TX_BER_INJECT_3_CFGTXBITERROROFFSET_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_BER_INJECT_3_CFGTXBITERROROFFSET_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_BER_INJECT_3_CFGTXBITERROROFFSET_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_BER_INJECT_3_RESERVED1
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_BER_INJECT_3_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_PCS0_XXV_PCS_TX_BER_INJECT_3_RESERVED1_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_BER_INJECT_3_RESERVED1_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_BER_INJECT_3_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_BER_INJECT_3_CFGTXBITERRORMASK_3
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_BER_INJECT_3_CFGTXBITERRORMASK_3_FIELD =
{
    "CFGTXBITERRORMASK_3",
#if RU_INCLUDE_DESC
    "",
    "The bit field to xor into 64b or 66b data.  Set to 1 to error a bit."
    "Bits [1:0] are only valid in internal loopback mode.  Internal"
    "loopback is on a 66-bit value, while SERDES output is 64-bits.",
#endif
    WAN_PCS0_XXV_PCS_TX_BER_INJECT_3_CFGTXBITERRORMASK_3_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_BER_INJECT_3_CFGTXBITERRORMASK_3_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_BER_INJECT_3_CFGTXBITERRORMASK_3_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_BER_INJECT_4_CFGTXBITERRORRATE
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_BER_INJECT_4_CFGTXBITERRORRATE_FIELD =
{
    "CFGTXBITERRORRATE",
#if RU_INCLUDE_DESC
    "",
    "This set the 64b bit periods between errors.  The BER rate = number"
    "of bits set in the mask/(Error Rate *64). (*66 if in loopback mode)"
    ""
    "BER    value(dec)    (hex)"
    "1.00E-06    274877.9069    431BD"
    "1.00E-05    2748779.069    29F16B"
    "1.00E-04    27487790.69    1A36E2E"
    "1.00E-03    274877906.9    10624DD2"
    "1.00E-02    2748779069    A3D70A3D",
#endif
    WAN_PCS0_XXV_PCS_TX_BER_INJECT_4_CFGTXBITERRORRATE_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_BER_INJECT_4_CFGTXBITERRORRATE_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_BER_INJECT_4_CFGTXBITERRORRATE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_SYNC_CNT_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_SYNC_CNT_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_PCS0_XXV_PCS_TX_SYNC_CNT_RESERVED0_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_SYNC_CNT_RESERVED0_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_SYNC_CNT_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_SYNC_CNT_CFGSP2CNT
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_SYNC_CNT_CFGSP2CNT_FIELD =
{
    "CFGSP2CNT",
#if RU_INCLUDE_DESC
    "",
    "The number of 257b sync1 patterns sent prior to a burst",
#endif
    WAN_PCS0_XXV_PCS_TX_SYNC_CNT_CFGSP2CNT_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_SYNC_CNT_CFGSP2CNT_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_SYNC_CNT_CFGSP2CNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_SYNC_CNT_RESERVED1
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_SYNC_CNT_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_PCS0_XXV_PCS_TX_SYNC_CNT_RESERVED1_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_SYNC_CNT_RESERVED1_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_SYNC_CNT_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_SYNC_CNT_CFGSP1CNT
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_SYNC_CNT_CFGSP1CNT_FIELD =
{
    "CFGSP1CNT",
#if RU_INCLUDE_DESC
    "",
    "The number of 257b sync1 patterns sent prior to a burst",
#endif
    WAN_PCS0_XXV_PCS_TX_SYNC_CNT_CFGSP1CNT_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_SYNC_CNT_CFGSP1CNT_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_SYNC_CNT_CFGSP1CNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_BD_CNT_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_BD_CNT_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_PCS0_XXV_PCS_TX_BD_CNT_RESERVED0_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_BD_CNT_RESERVED0_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_BD_CNT_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_BD_CNT_CFGEBDCNT
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_BD_CNT_CFGEBDCNT_FIELD =
{
    "CFGEBDCNT",
#if RU_INCLUDE_DESC
    "",
    "The number of 257b end of burst delitter patterns after prior to a"
    "burst",
#endif
    WAN_PCS0_XXV_PCS_TX_BD_CNT_CFGEBDCNT_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_BD_CNT_CFGEBDCNT_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_BD_CNT_CFGEBDCNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_BD_CNT_RESERVED1
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_BD_CNT_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_PCS0_XXV_PCS_TX_BD_CNT_RESERVED1_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_BD_CNT_RESERVED1_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_BD_CNT_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_BD_CNT_CFGSP3CNT
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_BD_CNT_CFGSP3CNT_FIELD =
{
    "CFGSP3CNT",
#if RU_INCLUDE_DESC
    "",
    "The number of 257b burst delimitter patterns sent prior to a burst",
#endif
    WAN_PCS0_XXV_PCS_TX_BD_CNT_CFGSP3CNT_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_BD_CNT_CFGSP3CNT_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_BD_CNT_CFGSP3CNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_SP1_1_CFGSP1_1
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_SP1_1_CFGSP1_1_FIELD =
{
    "CFGSP1_1",
#if RU_INCLUDE_DESC
    "",
    "The bit pattern of the sync pattern",
#endif
    WAN_PCS0_XXV_PCS_TX_SP1_1_CFGSP1_1_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_SP1_1_CFGSP1_1_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_SP1_1_CFGSP1_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_SP1_2_CFGSP1_2
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_SP1_2_CFGSP1_2_FIELD =
{
    "CFGSP1_2",
#if RU_INCLUDE_DESC
    "",
    "The bit pattern of the sync pattern",
#endif
    WAN_PCS0_XXV_PCS_TX_SP1_2_CFGSP1_2_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_SP1_2_CFGSP1_2_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_SP1_2_CFGSP1_2_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_SP1_3_CFGSP1_3
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_SP1_3_CFGSP1_3_FIELD =
{
    "CFGSP1_3",
#if RU_INCLUDE_DESC
    "",
    "The bit pattern of the sync pattern",
#endif
    WAN_PCS0_XXV_PCS_TX_SP1_3_CFGSP1_3_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_SP1_3_CFGSP1_3_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_SP1_3_CFGSP1_3_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_SP1_4_CFGSP1_4
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_SP1_4_CFGSP1_4_FIELD =
{
    "CFGSP1_4",
#if RU_INCLUDE_DESC
    "",
    "The bit pattern of the sync pattern",
#endif
    WAN_PCS0_XXV_PCS_TX_SP1_4_CFGSP1_4_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_SP1_4_CFGSP1_4_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_SP1_4_CFGSP1_4_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_SP1_5_CFGSP1_5
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_SP1_5_CFGSP1_5_FIELD =
{
    "CFGSP1_5",
#if RU_INCLUDE_DESC
    "",
    "The bit pattern of the sync pattern",
#endif
    WAN_PCS0_XXV_PCS_TX_SP1_5_CFGSP1_5_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_SP1_5_CFGSP1_5_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_SP1_5_CFGSP1_5_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_SP1_6_CFGSP1_6
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_SP1_6_CFGSP1_6_FIELD =
{
    "CFGSP1_6",
#if RU_INCLUDE_DESC
    "",
    "The bit pattern of the sync pattern",
#endif
    WAN_PCS0_XXV_PCS_TX_SP1_6_CFGSP1_6_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_SP1_6_CFGSP1_6_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_SP1_6_CFGSP1_6_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_SP1_7_CFGSP1_7
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_SP1_7_CFGSP1_7_FIELD =
{
    "CFGSP1_7",
#if RU_INCLUDE_DESC
    "",
    "The bit pattern of the sync pattern",
#endif
    WAN_PCS0_XXV_PCS_TX_SP1_7_CFGSP1_7_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_SP1_7_CFGSP1_7_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_SP1_7_CFGSP1_7_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_SP1_8_CFGSP1_8
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_SP1_8_CFGSP1_8_FIELD =
{
    "CFGSP1_8",
#if RU_INCLUDE_DESC
    "",
    "The bit pattern of the sync pattern",
#endif
    WAN_PCS0_XXV_PCS_TX_SP1_8_CFGSP1_8_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_SP1_8_CFGSP1_8_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_SP1_8_CFGSP1_8_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_SP1_9_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_SP1_9_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_PCS0_XXV_PCS_TX_SP1_9_RESERVED0_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_SP1_9_RESERVED0_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_SP1_9_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_SP1_9_CFGSP1_INV
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_SP1_9_CFGSP1_INV_FIELD =
{
    "CFGSP1_INV",
#if RU_INCLUDE_DESC
    "",
    "The bit pattern of the sync pattern is balanced.  SP inverts"
    "every-other cycle",
#endif
    WAN_PCS0_XXV_PCS_TX_SP1_9_CFGSP1_INV_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_SP1_9_CFGSP1_INV_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_SP1_9_CFGSP1_INV_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_SP1_9_CFGSP1_9
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_SP1_9_CFGSP1_9_FIELD =
{
    "CFGSP1_9",
#if RU_INCLUDE_DESC
    "",
    "The bit pattern of the sync pattern",
#endif
    WAN_PCS0_XXV_PCS_TX_SP1_9_CFGSP1_9_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_SP1_9_CFGSP1_9_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_SP1_9_CFGSP1_9_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_SP2_1_CFGSP2_1
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_SP2_1_CFGSP2_1_FIELD =
{
    "CFGSP2_1",
#if RU_INCLUDE_DESC
    "",
    "The bit pattern of the sync pattern",
#endif
    WAN_PCS0_XXV_PCS_TX_SP2_1_CFGSP2_1_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_SP2_1_CFGSP2_1_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_SP2_1_CFGSP2_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_SP2_2_CFGSP2_2
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_SP2_2_CFGSP2_2_FIELD =
{
    "CFGSP2_2",
#if RU_INCLUDE_DESC
    "",
    "The bit pattern of the sync pattern",
#endif
    WAN_PCS0_XXV_PCS_TX_SP2_2_CFGSP2_2_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_SP2_2_CFGSP2_2_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_SP2_2_CFGSP2_2_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_SP2_3_CFGSP2_3
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_SP2_3_CFGSP2_3_FIELD =
{
    "CFGSP2_3",
#if RU_INCLUDE_DESC
    "",
    "The bit pattern of the sync pattern",
#endif
    WAN_PCS0_XXV_PCS_TX_SP2_3_CFGSP2_3_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_SP2_3_CFGSP2_3_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_SP2_3_CFGSP2_3_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_SP2_4_CFGSP2_4
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_SP2_4_CFGSP2_4_FIELD =
{
    "CFGSP2_4",
#if RU_INCLUDE_DESC
    "",
    "The bit pattern of the sync pattern",
#endif
    WAN_PCS0_XXV_PCS_TX_SP2_4_CFGSP2_4_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_SP2_4_CFGSP2_4_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_SP2_4_CFGSP2_4_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_SP2_5_CFGSP2_5
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_SP2_5_CFGSP2_5_FIELD =
{
    "CFGSP2_5",
#if RU_INCLUDE_DESC
    "",
    "The bit pattern of the sync pattern",
#endif
    WAN_PCS0_XXV_PCS_TX_SP2_5_CFGSP2_5_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_SP2_5_CFGSP2_5_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_SP2_5_CFGSP2_5_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_SP2_6_CFGSP2_6
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_SP2_6_CFGSP2_6_FIELD =
{
    "CFGSP2_6",
#if RU_INCLUDE_DESC
    "",
    "The bit pattern of the sync pattern",
#endif
    WAN_PCS0_XXV_PCS_TX_SP2_6_CFGSP2_6_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_SP2_6_CFGSP2_6_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_SP2_6_CFGSP2_6_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_SP2_7_CFGSP2_7
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_SP2_7_CFGSP2_7_FIELD =
{
    "CFGSP2_7",
#if RU_INCLUDE_DESC
    "",
    "The bit pattern of the sync pattern",
#endif
    WAN_PCS0_XXV_PCS_TX_SP2_7_CFGSP2_7_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_SP2_7_CFGSP2_7_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_SP2_7_CFGSP2_7_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_SP2_8_CFGSP2_8
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_SP2_8_CFGSP2_8_FIELD =
{
    "CFGSP2_8",
#if RU_INCLUDE_DESC
    "",
    "The bit pattern of the sync pattern",
#endif
    WAN_PCS0_XXV_PCS_TX_SP2_8_CFGSP2_8_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_SP2_8_CFGSP2_8_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_SP2_8_CFGSP2_8_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_SP2_9_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_SP2_9_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_PCS0_XXV_PCS_TX_SP2_9_RESERVED0_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_SP2_9_RESERVED0_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_SP2_9_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_SP2_9_CFGSP2_INV
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_SP2_9_CFGSP2_INV_FIELD =
{
    "CFGSP2_INV",
#if RU_INCLUDE_DESC
    "",
    "The bit pattern of the sync pattern is balanced.  SP inverts every"
    "other cycle",
#endif
    WAN_PCS0_XXV_PCS_TX_SP2_9_CFGSP2_INV_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_SP2_9_CFGSP2_INV_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_SP2_9_CFGSP2_INV_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_SP2_9_CFGSP2_9
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_SP2_9_CFGSP2_9_FIELD =
{
    "CFGSP2_9",
#if RU_INCLUDE_DESC
    "",
    "The bit pattern of the sync pattern",
#endif
    WAN_PCS0_XXV_PCS_TX_SP2_9_CFGSP2_9_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_SP2_9_CFGSP2_9_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_SP2_9_CFGSP2_9_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_BD_1_CFGBD_1
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_BD_1_CFGBD_1_FIELD =
{
    "CFGBD_1",
#if RU_INCLUDE_DESC
    "",
    "The bit pattern of the burst delimitter",
#endif
    WAN_PCS0_XXV_PCS_TX_BD_1_CFGBD_1_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_BD_1_CFGBD_1_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_BD_1_CFGBD_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_BD_2_CFGBD_2
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_BD_2_CFGBD_2_FIELD =
{
    "CFGBD_2",
#if RU_INCLUDE_DESC
    "",
    "The bit pattern of the burst delimitter",
#endif
    WAN_PCS0_XXV_PCS_TX_BD_2_CFGBD_2_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_BD_2_CFGBD_2_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_BD_2_CFGBD_2_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_BD_3_CFGBD_3
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_BD_3_CFGBD_3_FIELD =
{
    "CFGBD_3",
#if RU_INCLUDE_DESC
    "",
    "The bit pattern of the burst delimitter",
#endif
    WAN_PCS0_XXV_PCS_TX_BD_3_CFGBD_3_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_BD_3_CFGBD_3_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_BD_3_CFGBD_3_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_BD_4_CFGBD_4
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_BD_4_CFGBD_4_FIELD =
{
    "CFGBD_4",
#if RU_INCLUDE_DESC
    "",
    "The bit pattern of the burst delimitter",
#endif
    WAN_PCS0_XXV_PCS_TX_BD_4_CFGBD_4_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_BD_4_CFGBD_4_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_BD_4_CFGBD_4_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_BD_5_CFGBD_5
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_BD_5_CFGBD_5_FIELD =
{
    "CFGBD_5",
#if RU_INCLUDE_DESC
    "",
    "The bit pattern of the burst delimitter",
#endif
    WAN_PCS0_XXV_PCS_TX_BD_5_CFGBD_5_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_BD_5_CFGBD_5_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_BD_5_CFGBD_5_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_BD_6_CFGBD_6
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_BD_6_CFGBD_6_FIELD =
{
    "CFGBD_6",
#if RU_INCLUDE_DESC
    "",
    "The bit pattern of the burst delimitter",
#endif
    WAN_PCS0_XXV_PCS_TX_BD_6_CFGBD_6_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_BD_6_CFGBD_6_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_BD_6_CFGBD_6_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_BD_7_CFGBD_7
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_BD_7_CFGBD_7_FIELD =
{
    "CFGBD_7",
#if RU_INCLUDE_DESC
    "",
    "The bit pattern of the burst delimitter",
#endif
    WAN_PCS0_XXV_PCS_TX_BD_7_CFGBD_7_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_BD_7_CFGBD_7_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_BD_7_CFGBD_7_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_BD_8_CFGBD_8
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_BD_8_CFGBD_8_FIELD =
{
    "CFGBD_8",
#if RU_INCLUDE_DESC
    "",
    "The bit pattern of the burst delimitter",
#endif
    WAN_PCS0_XXV_PCS_TX_BD_8_CFGBD_8_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_BD_8_CFGBD_8_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_BD_8_CFGBD_8_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_BD_9_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_BD_9_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_PCS0_XXV_PCS_TX_BD_9_RESERVED0_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_BD_9_RESERVED0_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_BD_9_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_BD_9_CFGBD_INV
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_BD_9_CFGBD_INV_FIELD =
{
    "CFGBD_INV",
#if RU_INCLUDE_DESC
    "",
    "The bit pattern of the burst delimitter is balanced.  BD inverts"
    "every other cycle",
#endif
    WAN_PCS0_XXV_PCS_TX_BD_9_CFGBD_INV_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_BD_9_CFGBD_INV_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_BD_9_CFGBD_INV_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_BD_9_CFGBD_9
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_BD_9_CFGBD_9_FIELD =
{
    "CFGBD_9",
#if RU_INCLUDE_DESC
    "",
    "The bit pattern of the burst delimitter",
#endif
    WAN_PCS0_XXV_PCS_TX_BD_9_CFGBD_9_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_BD_9_CFGBD_9_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_BD_9_CFGBD_9_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_EBD_1_CFGEBD_1
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_EBD_1_CFGEBD_1_FIELD =
{
    "CFGEBD_1",
#if RU_INCLUDE_DESC
    "",
    "The bit pattern of the end-of-burst delimitter",
#endif
    WAN_PCS0_XXV_PCS_TX_EBD_1_CFGEBD_1_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_EBD_1_CFGEBD_1_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_EBD_1_CFGEBD_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_EBD_2_CFGEBD_2
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_EBD_2_CFGEBD_2_FIELD =
{
    "CFGEBD_2",
#if RU_INCLUDE_DESC
    "",
    "The bit pattern of the end-of-burst delimitter",
#endif
    WAN_PCS0_XXV_PCS_TX_EBD_2_CFGEBD_2_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_EBD_2_CFGEBD_2_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_EBD_2_CFGEBD_2_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_EBD_3_CFGEBD_3
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_EBD_3_CFGEBD_3_FIELD =
{
    "CFGEBD_3",
#if RU_INCLUDE_DESC
    "",
    "The bit pattern of the end-of-burst delimitter",
#endif
    WAN_PCS0_XXV_PCS_TX_EBD_3_CFGEBD_3_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_EBD_3_CFGEBD_3_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_EBD_3_CFGEBD_3_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_EBD_4_CFGEBD_4
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_EBD_4_CFGEBD_4_FIELD =
{
    "CFGEBD_4",
#if RU_INCLUDE_DESC
    "",
    "The bit pattern of the end-of-burst delimitter",
#endif
    WAN_PCS0_XXV_PCS_TX_EBD_4_CFGEBD_4_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_EBD_4_CFGEBD_4_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_EBD_4_CFGEBD_4_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_EBD_5_CFGEBD_5
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_EBD_5_CFGEBD_5_FIELD =
{
    "CFGEBD_5",
#if RU_INCLUDE_DESC
    "",
    "The bit pattern of the end-of-burst delimitter",
#endif
    WAN_PCS0_XXV_PCS_TX_EBD_5_CFGEBD_5_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_EBD_5_CFGEBD_5_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_EBD_5_CFGEBD_5_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_EBD_6_CFGEBD_6
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_EBD_6_CFGEBD_6_FIELD =
{
    "CFGEBD_6",
#if RU_INCLUDE_DESC
    "",
    "The bit pattern of the end-of-burst delimitter",
#endif
    WAN_PCS0_XXV_PCS_TX_EBD_6_CFGEBD_6_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_EBD_6_CFGEBD_6_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_EBD_6_CFGEBD_6_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_EBD_7_CFGEBD_7
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_EBD_7_CFGEBD_7_FIELD =
{
    "CFGEBD_7",
#if RU_INCLUDE_DESC
    "",
    "The bit pattern of the end-of-burst delimitter",
#endif
    WAN_PCS0_XXV_PCS_TX_EBD_7_CFGEBD_7_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_EBD_7_CFGEBD_7_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_EBD_7_CFGEBD_7_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_EBD_8_CFGEBD_8
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_EBD_8_CFGEBD_8_FIELD =
{
    "CFGEBD_8",
#if RU_INCLUDE_DESC
    "",
    "The bit pattern of the end-of-burst delimitter",
#endif
    WAN_PCS0_XXV_PCS_TX_EBD_8_CFGEBD_8_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_EBD_8_CFGEBD_8_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_EBD_8_CFGEBD_8_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_EBD_9_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_EBD_9_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_PCS0_XXV_PCS_TX_EBD_9_RESERVED0_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_EBD_9_RESERVED0_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_EBD_9_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_EBD_9_CFGEBD_INV
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_EBD_9_CFGEBD_INV_FIELD =
{
    "CFGEBD_INV",
#if RU_INCLUDE_DESC
    "",
    "The bit pattern of the end-of-burst delimitter is balanced. EBD"
    "inverts every-other cycle",
#endif
    WAN_PCS0_XXV_PCS_TX_EBD_9_CFGEBD_INV_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_EBD_9_CFGEBD_INV_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_EBD_9_CFGEBD_INV_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_EBD_9_CFGEBD_9
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_EBD_9_CFGEBD_9_FIELD =
{
    "CFGEBD_9",
#if RU_INCLUDE_DESC
    "",
    "The bit pattern of the end-of-burst delimitter",
#endif
    WAN_PCS0_XXV_PCS_TX_EBD_9_CFGEBD_9_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_EBD_9_CFGEBD_9_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_EBD_9_CFGEBD_9_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_IBI_1_CFGIBI_1
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_IBI_1_CFGIBI_1_FIELD =
{
    "CFGIBI_1",
#if RU_INCLUDE_DESC
    "",
    "The bit pattern of the inter-burst IDLE",
#endif
    WAN_PCS0_XXV_PCS_TX_IBI_1_CFGIBI_1_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_IBI_1_CFGIBI_1_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_IBI_1_CFGIBI_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_IBI_2_CFGIBI_2
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_IBI_2_CFGIBI_2_FIELD =
{
    "CFGIBI_2",
#if RU_INCLUDE_DESC
    "",
    "The bit pattern of the inter-burst IDLE",
#endif
    WAN_PCS0_XXV_PCS_TX_IBI_2_CFGIBI_2_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_IBI_2_CFGIBI_2_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_IBI_2_CFGIBI_2_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_IBI_3_CFGIBI_3
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_IBI_3_CFGIBI_3_FIELD =
{
    "CFGIBI_3",
#if RU_INCLUDE_DESC
    "",
    "The bit pattern of the inter-burst IDLE",
#endif
    WAN_PCS0_XXV_PCS_TX_IBI_3_CFGIBI_3_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_IBI_3_CFGIBI_3_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_IBI_3_CFGIBI_3_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_IBI_4_CFGIBI_4
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_IBI_4_CFGIBI_4_FIELD =
{
    "CFGIBI_4",
#if RU_INCLUDE_DESC
    "",
    "The bit pattern of the inter-burst IDLE",
#endif
    WAN_PCS0_XXV_PCS_TX_IBI_4_CFGIBI_4_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_IBI_4_CFGIBI_4_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_IBI_4_CFGIBI_4_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_IBI_5_CFGIBI_5
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_IBI_5_CFGIBI_5_FIELD =
{
    "CFGIBI_5",
#if RU_INCLUDE_DESC
    "",
    "The bit pattern of the inter-burst IDLE",
#endif
    WAN_PCS0_XXV_PCS_TX_IBI_5_CFGIBI_5_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_IBI_5_CFGIBI_5_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_IBI_5_CFGIBI_5_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_IBI_6_CFGIBI_6
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_IBI_6_CFGIBI_6_FIELD =
{
    "CFGIBI_6",
#if RU_INCLUDE_DESC
    "",
    "The bit pattern of the inter-burst IDLE",
#endif
    WAN_PCS0_XXV_PCS_TX_IBI_6_CFGIBI_6_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_IBI_6_CFGIBI_6_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_IBI_6_CFGIBI_6_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_IBI_7_CFGIBI_7
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_IBI_7_CFGIBI_7_FIELD =
{
    "CFGIBI_7",
#if RU_INCLUDE_DESC
    "",
    "The bit pattern of the inter-burst IDLE",
#endif
    WAN_PCS0_XXV_PCS_TX_IBI_7_CFGIBI_7_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_IBI_7_CFGIBI_7_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_IBI_7_CFGIBI_7_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_IBI_8_CFGIBI_8
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_IBI_8_CFGIBI_8_FIELD =
{
    "CFGIBI_8",
#if RU_INCLUDE_DESC
    "",
    "The bit pattern of the inter-burst IDLE",
#endif
    WAN_PCS0_XXV_PCS_TX_IBI_8_CFGIBI_8_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_IBI_8_CFGIBI_8_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_IBI_8_CFGIBI_8_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_IBI_9_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_IBI_9_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_PCS0_XXV_PCS_TX_IBI_9_RESERVED0_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_IBI_9_RESERVED0_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_IBI_9_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_IBI_9_CFGIBI_INV
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_IBI_9_CFGIBI_INV_FIELD =
{
    "CFGIBI_INV",
#if RU_INCLUDE_DESC
    "",
    "The bit pattern of the inter-burst IDLE is balanced IBI inverts"
    "every-other cycle",
#endif
    WAN_PCS0_XXV_PCS_TX_IBI_9_CFGIBI_INV_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_IBI_9_CFGIBI_INV_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_IBI_9_CFGIBI_INV_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_IBI_9_CFGIBI_9
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_IBI_9_CFGIBI_9_FIELD =
{
    "CFGIBI_9",
#if RU_INCLUDE_DESC
    "",
    "The bit pattern of the inter-burst IDLE",
#endif
    WAN_PCS0_XXV_PCS_TX_IBI_9_CFGIBI_9_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_IBI_9_CFGIBI_9_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_IBI_9_CFGIBI_9_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_MARKER_1_CFGMARKER_1
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_MARKER_1_CFGMARKER_1_FIELD =
{
    "CFGMARKER_1",
#if RU_INCLUDE_DESC
    "",
    "The bit pattern of the Cl.91 Marker pattern",
#endif
    WAN_PCS0_XXV_PCS_TX_MARKER_1_CFGMARKER_1_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_MARKER_1_CFGMARKER_1_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_MARKER_1_CFGMARKER_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_MARKER_2_CFGMARKER_2
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_MARKER_2_CFGMARKER_2_FIELD =
{
    "CFGMARKER_2",
#if RU_INCLUDE_DESC
    "",
    "The bit pattern of the Cl.91 Marker pattern",
#endif
    WAN_PCS0_XXV_PCS_TX_MARKER_2_CFGMARKER_2_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_MARKER_2_CFGMARKER_2_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_MARKER_2_CFGMARKER_2_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_MARKER_3_CFGMARKER_3
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_MARKER_3_CFGMARKER_3_FIELD =
{
    "CFGMARKER_3",
#if RU_INCLUDE_DESC
    "",
    "The bit pattern of the Cl.91 Marker pattern",
#endif
    WAN_PCS0_XXV_PCS_TX_MARKER_3_CFGMARKER_3_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_MARKER_3_CFGMARKER_3_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_MARKER_3_CFGMARKER_3_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_MARKER_4_CFGMARKER_4
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_MARKER_4_CFGMARKER_4_FIELD =
{
    "CFGMARKER_4",
#if RU_INCLUDE_DESC
    "",
    "The bit pattern of the Cl.91 Marker pattern",
#endif
    WAN_PCS0_XXV_PCS_TX_MARKER_4_CFGMARKER_4_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_MARKER_4_CFGMARKER_4_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_MARKER_4_CFGMARKER_4_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_MARKER_5_CFGMARKER_5
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_MARKER_5_CFGMARKER_5_FIELD =
{
    "CFGMARKER_5",
#if RU_INCLUDE_DESC
    "",
    "The bit pattern of the Cl.91 Marker pattern",
#endif
    WAN_PCS0_XXV_PCS_TX_MARKER_5_CFGMARKER_5_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_MARKER_5_CFGMARKER_5_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_MARKER_5_CFGMARKER_5_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_MARKER_6_CFGMARKER_6
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_MARKER_6_CFGMARKER_6_FIELD =
{
    "CFGMARKER_6",
#if RU_INCLUDE_DESC
    "",
    "The bit pattern of the Cl.91 Marker pattern",
#endif
    WAN_PCS0_XXV_PCS_TX_MARKER_6_CFGMARKER_6_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_MARKER_6_CFGMARKER_6_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_MARKER_6_CFGMARKER_6_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_MARKER_7_CFGMARKER_7
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_MARKER_7_CFGMARKER_7_FIELD =
{
    "CFGMARKER_7",
#if RU_INCLUDE_DESC
    "",
    "The bit pattern of the Cl.91 Marker pattern",
#endif
    WAN_PCS0_XXV_PCS_TX_MARKER_7_CFGMARKER_7_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_MARKER_7_CFGMARKER_7_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_MARKER_7_CFGMARKER_7_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_MARKER_8_CFGMARKER_8
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_MARKER_8_CFGMARKER_8_FIELD =
{
    "CFGMARKER_8",
#if RU_INCLUDE_DESC
    "",
    "The bit pattern of the Cl.91 Marker pattern",
#endif
    WAN_PCS0_XXV_PCS_TX_MARKER_8_CFGMARKER_8_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_MARKER_8_CFGMARKER_8_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_MARKER_8_CFGMARKER_8_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_MARKER_9_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_MARKER_9_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_PCS0_XXV_PCS_TX_MARKER_9_RESERVED0_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_MARKER_9_RESERVED0_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_MARKER_9_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_MARKER_9_CFGMARKER_9
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_MARKER_9_CFGMARKER_9_FIELD =
{
    "CFGMARKER_9",
#if RU_INCLUDE_DESC
    "",
    "The bit pattern of the Cl.91 Marker pattern",
#endif
    WAN_PCS0_XXV_PCS_TX_MARKER_9_CFGMARKER_9_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_MARKER_9_CFGMARKER_9_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_MARKER_9_CFGMARKER_9_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_LDPC_CTL_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_LDPC_CTL_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_PCS0_XXV_LDPC_CTL_RESERVED0_FIELD_MASK,
    0,
    WAN_PCS0_XXV_LDPC_CTL_RESERVED0_FIELD_WIDTH,
    WAN_PCS0_XXV_LDPC_CTL_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_LDPC_CTL_CFG_XXV_LDPC_ENC_BYPASS_FULL_ITLVR
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_LDPC_CTL_CFG_XXV_LDPC_ENC_BYPASS_FULL_ITLVR_FIELD =
{
    "CFG_XXV_LDPC_ENC_BYPASS_FULL_ITLVR",
#if RU_INCLUDE_DESC
    "",
    "Bypass encoder side full interleaver",
#endif
    WAN_PCS0_XXV_LDPC_CTL_CFG_XXV_LDPC_ENC_BYPASS_FULL_ITLVR_FIELD_MASK,
    0,
    WAN_PCS0_XXV_LDPC_CTL_CFG_XXV_LDPC_ENC_BYPASS_FULL_ITLVR_FIELD_WIDTH,
    WAN_PCS0_XXV_LDPC_CTL_CFG_XXV_LDPC_ENC_BYPASS_FULL_ITLVR_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_LDPC_CTL_CFG_XXV_LDPC_ENC_BYPASS_USER_DITLVR
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_LDPC_CTL_CFG_XXV_LDPC_ENC_BYPASS_USER_DITLVR_FIELD =
{
    "CFG_XXV_LDPC_ENC_BYPASS_USER_DITLVR",
#if RU_INCLUDE_DESC
    "",
    "Bypass encoder side user data deinterleaver",
#endif
    WAN_PCS0_XXV_LDPC_CTL_CFG_XXV_LDPC_ENC_BYPASS_USER_DITLVR_FIELD_MASK,
    0,
    WAN_PCS0_XXV_LDPC_CTL_CFG_XXV_LDPC_ENC_BYPASS_USER_DITLVR_FIELD_WIDTH,
    WAN_PCS0_XXV_LDPC_CTL_CFG_XXV_LDPC_ENC_BYPASS_USER_DITLVR_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_SPARE_0_CFG_XXV_PCS_SPARE_REGS_0
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_SPARE_0_CFG_XXV_PCS_SPARE_REGS_0_FIELD =
{
    "CFG_XXV_PCS_SPARE_REGS_0",
#if RU_INCLUDE_DESC
    "",
    "XXV PCS spare read write register.",
#endif
    WAN_PCS0_XXV_PCS_SPARE_0_CFG_XXV_PCS_SPARE_REGS_0_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_SPARE_0_CFG_XXV_PCS_SPARE_REGS_0_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_SPARE_0_CFG_XXV_PCS_SPARE_REGS_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_SPARE_1_CFG_XXV_PCS_SPARE_REGS_1
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_SPARE_1_CFG_XXV_PCS_SPARE_REGS_1_FIELD =
{
    "CFG_XXV_PCS_SPARE_REGS_1",
#if RU_INCLUDE_DESC
    "",
    "XXV PCS spare read write register.",
#endif
    WAN_PCS0_XXV_PCS_SPARE_1_CFG_XXV_PCS_SPARE_REGS_1_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_SPARE_1_CFG_XXV_PCS_SPARE_REGS_1_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_SPARE_1_CFG_XXV_PCS_SPARE_REGS_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_FRMR_STATUS_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_FRMR_STATUS_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_PCS0_XXV_PCS_RX_FRMR_STATUS_RESERVED0_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_FRMR_STATUS_RESERVED0_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_FRMR_STATUS_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_FRMR_STATUS_RX_FRMR_ALIGNMENT
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_FRMR_STATUS_RX_FRMR_ALIGNMENT_FIELD =
{
    "RX_FRMR_ALIGNMENT",
#if RU_INCLUDE_DESC
    "",
    "Number of bit positions the framer had to shift to reach alignment."
    "This is a real-time status.",
#endif
    WAN_PCS0_XXV_PCS_RX_FRMR_STATUS_RX_FRMR_ALIGNMENT_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_FRMR_STATUS_RX_FRMR_ALIGNMENT_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_FRMR_STATUS_RX_FRMR_ALIGNMENT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_SDB_CNT_SBD_FOUND_CNT
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_SDB_CNT_SBD_FOUND_CNT_FIELD =
{
    "SBD_FOUND_CNT",
#if RU_INCLUDE_DESC
    "",
    "Number of start of burst delimiters detected in the burst framer",
#endif
    WAN_PCS0_XXV_PCS_RX_SDB_CNT_SBD_FOUND_CNT_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_SDB_CNT_SBD_FOUND_CNT_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_SDB_CNT_SBD_FOUND_CNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_EDB_CNT_EBD_FOUND_CNT
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_EDB_CNT_EBD_FOUND_CNT_FIELD =
{
    "EBD_FOUND_CNT",
#if RU_INCLUDE_DESC
    "",
    "Number of end of burst delimiters detected in the burst framer",
#endif
    WAN_PCS0_XXV_PCS_RX_EDB_CNT_EBD_FOUND_CNT_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_EDB_CNT_EBD_FOUND_CNT_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_EDB_CNT_EBD_FOUND_CNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_FRMR_CNT_LDPC_PERSIST_DECODE_FAIL_CNT
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_FRMR_CNT_LDPC_PERSIST_DECODE_FAIL_CNT_FIELD =
{
    "LDPC_PERSIST_DECODE_FAIL_CNT",
#if RU_INCLUDE_DESC
    "",
    "Number of times the persistent decode failure flag has been set.",
#endif
    WAN_PCS0_XXV_PCS_RX_FRMR_CNT_LDPC_PERSIST_DECODE_FAIL_CNT_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_FRMR_CNT_LDPC_PERSIST_DECODE_FAIL_CNT_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_FRMR_CNT_LDPC_PERSIST_DECODE_FAIL_CNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_FRMR_CNT_BE_TERM_CNT
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_FRMR_CNT_BE_TERM_CNT_FIELD =
{
    "BE_TERM_CNT",
#if RU_INCLUDE_DESC
    "",
    "Number of BE terminated bursts.  Indication of missed EBDs.",
#endif
    WAN_PCS0_XXV_PCS_RX_FRMR_CNT_BE_TERM_CNT_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_FRMR_CNT_BE_TERM_CNT_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_FRMR_CNT_BE_TERM_CNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_FEC_CNT_LDPC_FAIL_CNT
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_FEC_CNT_LDPC_FAIL_CNT_FIELD =
{
    "LDPC_FAIL_CNT",
#if RU_INCLUDE_DESC
    "",
    "Number of ldpc decode failures.",
#endif
    WAN_PCS0_XXV_PCS_RX_FEC_CNT_LDPC_FAIL_CNT_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_FEC_CNT_LDPC_FAIL_CNT_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_FEC_CNT_LDPC_FAIL_CNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_FEC_CNT_LDPC_PASS_CNT
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_FEC_CNT_LDPC_PASS_CNT_FIELD =
{
    "LDPC_PASS_CNT",
#if RU_INCLUDE_DESC
    "",
    "Number of ldpc decode successes.",
#endif
    WAN_PCS0_XXV_PCS_RX_FEC_CNT_LDPC_PASS_CNT_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_FEC_CNT_LDPC_PASS_CNT_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_FEC_CNT_LDPC_PASS_CNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_LLS_CTRL_LLSTXDONE
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_LLS_CTRL_LLSTXDONE_FIELD =
{
    "LLSTXDONE",
#if RU_INCLUDE_DESC
    "",
    "Message sent",
#endif
    WAN_PCS0_XXV_PCS_TX_LLS_CTRL_LLSTXDONE_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_LLS_CTRL_LLSTXDONE_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_LLS_CTRL_LLSTXDONE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSTXRPT
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSTXRPT_FIELD =
{
    "CFGLLSTXRPT",
#if RU_INCLUDE_DESC
    "",
    "Send repeatedly, else send once.  When send once: set command, wait"
    "for llsTxDone, clear command, llsTxDone will clear., repeat...",
#endif
    WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSTXRPT_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSTXRPT_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSTXRPT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_LLS_CTRL_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_LLS_CTRL_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_PCS0_XXV_PCS_TX_LLS_CTRL_RESERVED0_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_LLS_CTRL_RESERVED0_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_LLS_CTRL_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSSUBTRACTOFFSET
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSSUBTRACTOFFSET_FIELD =
{
    "CFGLLSSUBTRACTOFFSET",
#if RU_INCLUDE_DESC
    "",
    "cfgLlsOffset_low/high will be subracted from TS64 when set. if"
    "cleared the cfgLlsOffset it is added to the TS64.",
#endif
    WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSSUBTRACTOFFSET_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSSUBTRACTOFFSET_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSSUBTRACTOFFSET_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSUSETS64
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSUSETS64_FIELD =
{
    "CFGLLSUSETS64",
#if RU_INCLUDE_DESC
    "",
    "use TS64[15:0] for CTC WDM timestamp.  This value is alligned to"
    "IEEE 1588 and rolls over at 1 second. If neither TS64 or TS48 are"
    "selected a count of 66b transfers is used.  If both TS64 and TS48"
    "are selected the count will be free running 1ns increment",
#endif
    WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSUSETS64_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSUSETS64_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSUSETS64_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSUSETS48
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSUSETS48_FIELD =
{
    "CFGLLSUSETS48",
#if RU_INCLUDE_DESC
    "",
    "use TS48[15:0] for CTC WDM timestamp.  This value is alligned to"
    "IEEE 1588.  If neither TS64 or TS48 are selected a count of 66b"
    "transfers is used.  If both TS64 and TS48 are selected the count"
    "will be free running 1ns increment.",
#endif
    WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSUSETS48_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSUSETS48_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSUSETS48_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSPPSEN
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSPPSEN_FIELD =
{
    "CFGLLSPPSEN",
#if RU_INCLUDE_DESC
    "",
    "mux out 1PPS with WDM timestamp offset",
#endif
    WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSPPSEN_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSPPSEN_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSPPSEN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSTSUPDATE
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSTSUPDATE_FIELD =
{
    "CFGLLSTSUPDATE",
#if RU_INCLUDE_DESC
    "",
    "mux out TS48 and TS64 IEEE 1588 timestamps with WDM timestamp offset"
    "adjustments",
#endif
    WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSTSUPDATE_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSTSUPDATE_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSTSUPDATE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSCTCIDLEHDR
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSCTCIDLEHDR_FIELD =
{
    "CFGLLSCTCIDLEHDR",
#if RU_INCLUDE_DESC
    "",
    "Send Ordered set command",
#endif
    WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSCTCIDLEHDR_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSCTCIDLEHDR_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSCTCIDLEHDR_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSCTCIDLETSHDR
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSCTCIDLETSHDR_FIELD =
{
    "CFGLLSCTCIDLETSHDR",
#if RU_INCLUDE_DESC
    "",
    "Send AMCC-TC word command",
#endif
    WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSCTCIDLETSHDR_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSCTCIDLETSHDR_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSCTCIDLETSHDR_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSCTCPREHDR
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSCTCPREHDR_FIELD =
{
    "CFGLLSCTCPREHDR",
#if RU_INCLUDE_DESC
    "",
    "Send Nx25G timestamp command",
#endif
    WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSCTCPREHDR_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSCTCPREHDR_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSCTCPREHDR_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSCTCPRETSHDR
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSCTCPRETSHDR_FIELD =
{
    "CFGLLSCTCPRETSHDR",
#if RU_INCLUDE_DESC
    "",
    "CTC preamble timestamp header",
#endif
    WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSCTCPRETSHDR_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSCTCPRETSHDR_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSCTCPRETSHDR_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSORDEREDSETTX
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSORDEREDSETTX_FIELD =
{
    "CFGLLSORDEREDSETTX",
#if RU_INCLUDE_DESC
    "",
    "Send Ordered set command.  Bitwise enable for lower and/or upper"
    "encoding.",
#endif
    WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSORDEREDSETTX_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSORDEREDSETTX_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSORDEREDSETTX_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSAMCCTX
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSAMCCTX_FIELD =
{
    "CFGLLSAMCCTX",
#if RU_INCLUDE_DESC
    "",
    "Send AMCC-TC word command",
#endif
    WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSAMCCTX_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSAMCCTX_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSAMCCTX_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSTIMESTAMPTX
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSTIMESTAMPTX_FIELD =
{
    "CFGLLSTIMESTAMPTX",
#if RU_INCLUDE_DESC
    "",
    "Send Nx25G timestamp command",
#endif
    WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSTIMESTAMPTX_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSTIMESTAMPTX_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSTIMESTAMPTX_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSTXPRE
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSTXPRE_FIELD =
{
    "CFGLLSTXPRE",
#if RU_INCLUDE_DESC
    "",
    "Send word in place of preamble. (test only)",
#endif
    WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSTXPRE_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSTXPRE_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSTXPRE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSTXPREODD
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSTXPREODD_FIELD =
{
    "CFGLLSTXPREODD",
#if RU_INCLUDE_DESC
    "",
    "Send word in place of preamble on odd alignment. (test only)",
#endif
    WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSTXPREODD_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSTXPREODD_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSTXPREODD_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSTXIDLE
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSTXIDLE_FIELD =
{
    "CFGLLSTXIDLE",
#if RU_INCLUDE_DESC
    "",
    "Send word in place of IDLE",
#endif
    WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSTXIDLE_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSTXIDLE_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSTXIDLE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSTXALWAYS
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSTXALWAYS_FIELD =
{
    "CFGLLSTXALWAYS",
#if RU_INCLUDE_DESC
    "",
    "Send word in place of any data or IDLE.  This will overwrite packet"
    "data.  Use for TX fault.",
#endif
    WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSTXALWAYS_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSTXALWAYS_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSTXALWAYS_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_LLS_DATA0_CFGLLSMSGDATA0
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_LLS_DATA0_CFGLLSMSGDATA0_FIELD =
{
    "CFGLLSMSGDATA0",
#if RU_INCLUDE_DESC
    "",
    "Message Data [31:0]."
    ""
    "formats"
    ""
    ""
    ""
    "Ordered Set OS0"
    ""
    "cfgLlsOrderedSetTx[1:0] = 2'b01, cfgLlsTxIdle"
    ""
    "{cfgLlsMsgData1, cfgLlsMsgData0} = {32'h07070707, D3[7:0], D2[7:0],"
    "D1[7:0],8'h9c}"
    ""
    ""
    ""
    "Ordered Set OS1"
    ""
    "cfgLlsOrderedSetTx[1:0] = 2'b10, cfgLlsTxIdle"
    ""
    "{cfgLlsMsgData1, cfgLlsMsgData0} = {D3[7:0], D2[7:0], D1[7:0],8'h9c,"
    "32'h07070707}"
    ""
    ""
    ""
    "Ordered Set OS0, OS1"
    ""
    "cfgLlsOrderedSetTx[1:0] = 2'b11, cfgLlsTxIdle"
    ""
    "{cfgLlsMsgData1, cfgLlsMsgData0} = {D6[7:0], D5[7:0], D4[7:0],8'h9c,"
    "D3[7:0], D2[7:0], D1[7:0],8'h9c}"
    ""
    ""
    ""
    "Ordered Set - remote faults example"
    ""
    "cfgLlsOrderedSetTx[1:0], cfgLlsTxAlways, cfgLlsTxRpt"
    ""
    "{cfgLlsMsgData1, cfgLlsMsgData0} = {32'h07070707, 8'h2, 8'h0, 8'h0,"
    "8'h9c}"
    ""
    ""
    ""
    ""
    ""
    "Nx25G - AMCC-TC - IDLE"
    ""
    "cfgLlsAMCCTx, cfgLlsTxIdle"
    ""
    "{cfgLlsMsgData1, cfgLlsMsgData0} = {D6, D5, D4, D3, D2, D1,"
    "CW=8'h04, 8'hfb}"
    ""
    ""
    ""
    "Nx25G - timestamp - IDLE"
    ""
    "cfgLlsTimestampTx, cfgLlsTxIdle"
    ""
    "{cfgLlsMsgData1, cfgLlsMsgData0} = {32'h0, TS[15:0], CW=8'h06,"
    "8'hfb}"
    ""
    ""
    ""
    "Nx25G - AMCC-TC - Preamble '0x78'"
    ""
    "cfgLlsAMCCTx, cfgLlsTxPre"
    ""
    "{cfgLlsMsgData1, cfgLlsMsgData0} = {D6, D5, D4, D3, D2, D1,"
    "CW=8'h00, 8'hfb}"
    ""
    ""
    ""
    "Nx25G - timestamp- Preamble '0x78'"
    ""
    "cfgLlsTimestampTx, cfgLlsTxPre"
    ""
    "{cfgLlsMsgData1, cfgLlsMsgData0} = {32'h0, TS[15:0], CW=8'h02,"
    "8'hfb}"
    ""
    ""
    ""
    "Nx25G - AMCC-TC- Preamble '0x33'"
    ""
    "cfgLlsAMCCTx, cfgLlsTxPreOdd"
    ""
    "{cfgLlsMsgData1, cfgLlsMsgData0} = {D6, D5, D4, D3, D2, D1,"
    "CW=8'h00, 8'hfb}"
    ""
    ""
    ""
    "Nx25G - timestamp- Preamble '0x33'"
    ""
    "cfgLlsTimestampTx, cfgLlsTxPreOdd"
    ""
    "{cfgLlsMsgData1, cfgLlsMsgData0} = {32'h0, TS[15:0], CW=8'h02,"
    "8'hfb}"
    ""
    ""
    ""
    "Nx25G - AMCC-TC -  Preamble '0x66'"
    ""
    "unsupported - test only - OS data is invalid"
    ""
    "cfgLlsOrderedSetTx[1:0] = 2'b01, cfgLlsAMCCTx, cfgLlsTxPreOdd"
    ""
    "{cfgLlsMsgData1, cfgLlsMsgData0} = {D6, D5, D4, D3, D2, D1,"
    "CW=8'h00, 8'hfb}"
    ""
    ""
    ""
    "Nx25G - timestamp - Preamble '0x66'"
    ""
    "unsupported - test only - OS data is ivalid"
    ""
    "cfgLlsOrderedSetTx[1:0] = 2'b01, cfgLlsTimestampTx, cfgLlsTxPreOdd"
    ""
    "{cfgLlsMsgData1, cfgLlsMsgData0} = {32'h0, TS[15:0], CW=8'h02,"
    "8'hfb}",
#endif
    WAN_PCS0_XXV_PCS_TX_LLS_DATA0_CFGLLSMSGDATA0_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_LLS_DATA0_CFGLLSMSGDATA0_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_LLS_DATA0_CFGLLSMSGDATA0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_LLS_DATA1_CFGLLSMSGDATA1
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_LLS_DATA1_CFGLLSMSGDATA1_FIELD =
{
    "CFGLLSMSGDATA1",
#if RU_INCLUDE_DESC
    "",
    "Message Data [63:32]",
#endif
    WAN_PCS0_XXV_PCS_TX_LLS_DATA1_CFGLLSMSGDATA1_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_LLS_DATA1_CFGLLSMSGDATA1_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_LLS_DATA1_CFGLLSMSGDATA1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_LLS_RATE_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_LLS_RATE_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_PCS0_XXV_PCS_TX_LLS_RATE_RESERVED0_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_LLS_RATE_RESERVED0_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_LLS_RATE_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_LLS_RATE_CFGLLSMSGRATE
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_LLS_RATE_CFGLLSMSGRATE_FIELD =
{
    "CFGLLSMSGRATE",
#if RU_INCLUDE_DESC
    "",
    "Sets the minimum number of clocks between messages. The units are"
    "1/403MHz (~2.5ns).",
#endif
    WAN_PCS0_XXV_PCS_TX_LLS_RATE_CFGLLSMSGRATE_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_LLS_RATE_CFGLLSMSGRATE_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_LLS_RATE_CFGLLSMSGRATE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_LLS_OFFSET_LOW_CFGLLSOFFSET_LOW
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_LLS_OFFSET_LOW_CFGLLSOFFSET_LOW_FIELD =
{
    "CFGLLSOFFSET_LOW",
#if RU_INCLUDE_DESC
    "",
    "WDM PON timestamp offset in TS64 format {s[63:30], ns[29:0]}.",
#endif
    WAN_PCS0_XXV_PCS_TX_LLS_OFFSET_LOW_CFGLLSOFFSET_LOW_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_LLS_OFFSET_LOW_CFGLLSOFFSET_LOW_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_LLS_OFFSET_LOW_CFGLLSOFFSET_LOW_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_LLS_OFFSET_HIGH_CFGLLSOFFSET_HIGH
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_LLS_OFFSET_HIGH_CFGLLSOFFSET_HIGH_FIELD =
{
    "CFGLLSOFFSET_HIGH",
#if RU_INCLUDE_DESC
    "",
    "WDM PON timestamp offsetin TS64 format {s[63:30], ns[29:0]}.",
#endif
    WAN_PCS0_XXV_PCS_TX_LLS_OFFSET_HIGH_CFGLLSOFFSET_HIGH_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_LLS_OFFSET_HIGH_CFGLLSOFFSET_HIGH_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_LLS_OFFSET_HIGH_CFGLLSOFFSET_HIGH_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_LLS_TIMESTAMP_TIMESTAMPTX
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_LLS_TIMESTAMP_TIMESTAMPTX_FIELD =
{
    "TIMESTAMPTX",
#if RU_INCLUDE_DESC
    "",
    "Captured 16-bit transmit time (T1 or T3)",
#endif
    WAN_PCS0_XXV_PCS_TX_LLS_TIMESTAMP_TIMESTAMPTX_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_LLS_TIMESTAMP_TIMESTAMPTX_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_LLS_TIMESTAMP_TIMESTAMPTX_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_LLS_TIMESTAMP_TIMESTAMPRX
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_LLS_TIMESTAMP_TIMESTAMPRX_FIELD =
{
    "TIMESTAMPRX",
#if RU_INCLUDE_DESC
    "",
    "Captured 16-bit receive time(T2 or T4)",
#endif
    WAN_PCS0_XXV_PCS_TX_LLS_TIMESTAMP_TIMESTAMPRX_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_LLS_TIMESTAMP_TIMESTAMPRX_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_LLS_TIMESTAMP_TIMESTAMPRX_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_LLS_TX_TS64_LOW_TIMESTAMPTXTS_L
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_LLS_TX_TS64_LOW_TIMESTAMPTXTS_L_FIELD =
{
    "TIMESTAMPTXTS_L",
#if RU_INCLUDE_DESC
    "",
    "Captured 64-bit IEEE 1588 format transmit time(T2 or T4)",
#endif
    WAN_PCS0_XXV_PCS_TX_LLS_TX_TS64_LOW_TIMESTAMPTXTS_L_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_LLS_TX_TS64_LOW_TIMESTAMPTXTS_L_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_LLS_TX_TS64_LOW_TIMESTAMPTXTS_L_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_LLS_TX_TS64_HIGH_TIMESTAMPTXTS_H
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_LLS_TX_TS64_HIGH_TIMESTAMPTXTS_H_FIELD =
{
    "TIMESTAMPTXTS_H",
#if RU_INCLUDE_DESC
    "",
    "Captured 64-bit IEEE 1588 format transmit time(T2 or T4)",
#endif
    WAN_PCS0_XXV_PCS_TX_LLS_TX_TS64_HIGH_TIMESTAMPTXTS_H_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_LLS_TX_TS64_HIGH_TIMESTAMPTXTS_H_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_LLS_TX_TS64_HIGH_TIMESTAMPTXTS_H_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_LLS_RX_TS64_LOW_TIMESTAMPRXTS_L
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_LLS_RX_TS64_LOW_TIMESTAMPRXTS_L_FIELD =
{
    "TIMESTAMPRXTS_L",
#if RU_INCLUDE_DESC
    "",
    "Captured 64-bit IEEE 1588 format receive time(T2 or T4)",
#endif
    WAN_PCS0_XXV_PCS_TX_LLS_RX_TS64_LOW_TIMESTAMPRXTS_L_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_LLS_RX_TS64_LOW_TIMESTAMPRXTS_L_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_LLS_RX_TS64_LOW_TIMESTAMPRXTS_L_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_LLS_RX_TS64_HIGH_TIMESTAMPRXTS_H
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_LLS_RX_TS64_HIGH_TIMESTAMPRXTS_H_FIELD =
{
    "TIMESTAMPRXTS_H",
#if RU_INCLUDE_DESC
    "",
    "Captured 64-bit IEEE 1588 format receive time(T2 or T4)",
#endif
    WAN_PCS0_XXV_PCS_TX_LLS_RX_TS64_HIGH_TIMESTAMPRXTS_H_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_LLS_RX_TS64_HIGH_TIMESTAMPRXTS_H_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_LLS_RX_TS64_HIGH_TIMESTAMPRXTS_H_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_LLS_CTRL_LLSMSGRXDATAVLD
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_LLS_CTRL_LLSMSGRXDATAVLD_FIELD =
{
    "LLSMSGRXDATAVLD",
#if RU_INCLUDE_DESC
    "",
    "Message received",
#endif
    WAN_PCS0_XXV_PCS_RX_LLS_CTRL_LLSMSGRXDATAVLD_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_LLS_CTRL_LLSMSGRXDATAVLD_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_LLS_CTRL_LLSMSGRXDATAVLD_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_LLS_CTRL_LLSMSGRXTSVLD
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_LLS_CTRL_LLSMSGRXTSVLD_FIELD =
{
    "LLSMSGRXTSVLD",
#if RU_INCLUDE_DESC
    "",
    "Message received",
#endif
    WAN_PCS0_XXV_PCS_RX_LLS_CTRL_LLSMSGRXTSVLD_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_LLS_CTRL_LLSMSGRXTSVLD_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_LLS_CTRL_LLSMSGRXTSVLD_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_LLS_CTRL_LLSRXMSGEMPTY
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_LLS_CTRL_LLSRXMSGEMPTY_FIELD =
{
    "LLSRXMSGEMPTY",
#if RU_INCLUDE_DESC
    "",
    "The LLS RX message FIFO is empty.",
#endif
    WAN_PCS0_XXV_PCS_RX_LLS_CTRL_LLSRXMSGEMPTY_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_LLS_CTRL_LLSRXMSGEMPTY_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_LLS_CTRL_LLSRXMSGEMPTY_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_LLS_CTRL_LLSRXMSGFULL
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_LLS_CTRL_LLSRXMSGFULL_FIELD =
{
    "LLSRXMSGFULL",
#if RU_INCLUDE_DESC
    "",
    "The LLS RX message FIFO is full.",
#endif
    WAN_PCS0_XXV_PCS_RX_LLS_CTRL_LLSRXMSGFULL_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_LLS_CTRL_LLSRXMSGFULL_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_LLS_CTRL_LLSRXMSGFULL_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_LLS_CTRL_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_LLS_CTRL_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_PCS0_XXV_PCS_RX_LLS_CTRL_RESERVED0_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_LLS_CTRL_RESERVED0_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_LLS_CTRL_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_LLS_CTRL_CFGLLSORDEREDSETRX
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_LLS_CTRL_CFGLLSORDEREDSETRX_FIELD =
{
    "CFGLLSORDEREDSETRX",
#if RU_INCLUDE_DESC
    "",
    "Enable Ordered Set receive",
#endif
    WAN_PCS0_XXV_PCS_RX_LLS_CTRL_CFGLLSORDEREDSETRX_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_LLS_CTRL_CFGLLSORDEREDSETRX_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_LLS_CTRL_CFGLLSORDEREDSETRX_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_LLS_CTRL_CFGLLSAMCCRX
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_LLS_CTRL_CFGLLSAMCCRX_FIELD =
{
    "CFGLLSAMCCRX",
#if RU_INCLUDE_DESC
    "",
    "Enable Nx25G WDM AMCC-TC receive.",
#endif
    WAN_PCS0_XXV_PCS_RX_LLS_CTRL_CFGLLSAMCCRX_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_LLS_CTRL_CFGLLSAMCCRX_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_LLS_CTRL_CFGLLSAMCCRX_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_LLS_CTRL_CFGLLSTIMESTAMPENRX
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_LLS_CTRL_CFGLLSTIMESTAMPENRX_FIELD =
{
    "CFGLLSTIMESTAMPENRX",
#if RU_INCLUDE_DESC
    "",
    "Enable Nx25G WDM timestamp receive",
#endif
    WAN_PCS0_XXV_PCS_RX_LLS_CTRL_CFGLLSTIMESTAMPENRX_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_LLS_CTRL_CFGLLSTIMESTAMPENRX_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_LLS_CTRL_CFGLLSTIMESTAMPENRX_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_LLS_CTRL_CFGLLSMSGACK
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_LLS_CTRL_CFGLLSMSGACK_FIELD =
{
    "CFGLLSMSGACK",
#if RU_INCLUDE_DESC
    "",
    "Acknowledge Message read",
#endif
    WAN_PCS0_XXV_PCS_RX_LLS_CTRL_CFGLLSMSGACK_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_LLS_CTRL_CFGLLSMSGACK_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_LLS_CTRL_CFGLLSMSGACK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_LLS_DATA0_LLSMSGRXDATA0
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_LLS_DATA0_LLSMSGRXDATA0_FIELD =
{
    "LLSMSGRXDATA0",
#if RU_INCLUDE_DESC
    "",
    "Message data [31:0]",
#endif
    WAN_PCS0_XXV_PCS_RX_LLS_DATA0_LLSMSGRXDATA0_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_LLS_DATA0_LLSMSGRXDATA0_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_LLS_DATA0_LLSMSGRXDATA0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_LLS_DATA1_LLSMSGRXDATA1
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_LLS_DATA1_LLSMSGRXDATA1_FIELD =
{
    "LLSMSGRXDATA1",
#if RU_INCLUDE_DESC
    "",
    "Message data [63:32]",
#endif
    WAN_PCS0_XXV_PCS_RX_LLS_DATA1_LLSMSGRXDATA1_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_LLS_DATA1_LLSMSGRXDATA1_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_LLS_DATA1_LLSMSGRXDATA1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_TEST_GEN_CTL_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_TEST_GEN_CTL_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_PCS0_XXV_PCS_TX_TEST_GEN_CTL_RESERVED0_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_TEST_GEN_CTL_RESERVED0_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_TEST_GEN_CTL_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_TEST_GEN_CTL_CFGXXVPCSTXTESTGENVLDDIS
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_TEST_GEN_CTL_CFGXXVPCSTXTESTGENVLDDIS_FIELD =
{
    "CFGXXVPCSTXTESTGENVLDDIS",
#if RU_INCLUDE_DESC
    "",
    "Disable test generation from asserting valid."
    "This will allow the scrambler to put out a constant pattern.",
#endif
    WAN_PCS0_XXV_PCS_TX_TEST_GEN_CTL_CFGXXVPCSTXTESTGENVLDDIS_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_TEST_GEN_CTL_CFGXXVPCSTXTESTGENVLDDIS_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_TEST_GEN_CTL_CFGXXVPCSTXTESTGENVLDDIS_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_TEST_GEN_CTL_CFGXXVPCSTXTESTGENEN
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_TEST_GEN_CTL_CFGXXVPCSTXTESTGENEN_FIELD =
{
    "CFGXXVPCSTXTESTGENEN",
#if RU_INCLUDE_DESC
    "",
    "Enable generation of test pattern."
    "Requires configuration of seed and data."
    "NOTE: non-FEC only.",
#endif
    WAN_PCS0_XXV_PCS_TX_TEST_GEN_CTL_CFGXXVPCSTXTESTGENEN_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_TEST_GEN_CTL_CFGXXVPCSTXTESTGENEN_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_TEST_GEN_CTL_CFGXXVPCSTXTESTGENEN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_TEST_GEN_SH_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_TEST_GEN_SH_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_PCS0_XXV_PCS_TX_TEST_GEN_SH_RESERVED0_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_TEST_GEN_SH_RESERVED0_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_TEST_GEN_SH_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_TEST_GEN_SH_CFGXXVPCSTXTESTGENSH
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_TEST_GEN_SH_CFGXXVPCSTXTESTGENSH_FIELD =
{
    "CFGXXVPCSTXTESTGENSH",
#if RU_INCLUDE_DESC
    "",
    "Sync header for transmit of test pattern data and seed.",
#endif
    WAN_PCS0_XXV_PCS_TX_TEST_GEN_SH_CFGXXVPCSTXTESTGENSH_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_TEST_GEN_SH_CFGXXVPCSTXTESTGENSH_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_TEST_GEN_SH_CFGXXVPCSTXTESTGENSH_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_TEST_GEN_SEED_LOW_CFGXXVPCSTXTESTGENSEEDLOW
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_TEST_GEN_SEED_LOW_CFGXXVPCSTXTESTGENSEEDLOW_FIELD =
{
    "CFGXXVPCSTXTESTGENSEEDLOW",
#if RU_INCLUDE_DESC
    "",
    "Lower 32 bit of seed to transmit for test pattern type 1 and type 2."
    "type 1 = Bn = 64'h0349_06BB_85A3_8884"
    "type 2 = An = 64'h03C8_B44D_CAB6_804F",
#endif
    WAN_PCS0_XXV_PCS_TX_TEST_GEN_SEED_LOW_CFGXXVPCSTXTESTGENSEEDLOW_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_TEST_GEN_SEED_LOW_CFGXXVPCSTXTESTGENSEEDLOW_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_TEST_GEN_SEED_LOW_CFGXXVPCSTXTESTGENSEEDLOW_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_TEST_GEN_SEED_HIGH_CFGXXVPCSTXTESTGENSEEDHIGH
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_TEST_GEN_SEED_HIGH_CFGXXVPCSTXTESTGENSEEDHIGH_FIELD =
{
    "CFGXXVPCSTXTESTGENSEEDHIGH",
#if RU_INCLUDE_DESC
    "",
    "Upper 32 bit of seed to transmit for test pattern type 1 and type 2."
    "type 1 = Bn = 64'h0349_06BB_85A3_8884"
    "type 2 = An = 64'h03C8_B44D_CAB6_804F",
#endif
    WAN_PCS0_XXV_PCS_TX_TEST_GEN_SEED_HIGH_CFGXXVPCSTXTESTGENSEEDHIGH_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_TEST_GEN_SEED_HIGH_CFGXXVPCSTXTESTGENSEEDHIGH_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_TEST_GEN_SEED_HIGH_CFGXXVPCSTXTESTGENSEEDHIGH_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_TEST_GEN_DATA_LOW_CFGXXVPCSTXTESTGENDATALOW
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_TEST_GEN_DATA_LOW_CFGXXVPCSTXTESTGENDATALOW_FIELD =
{
    "CFGXXVPCSTXTESTGENDATALOW",
#if RU_INCLUDE_DESC
    "",
    "Lower 32 bit of data to transmit for test pattern type 1 and type 2."
    "type 1 = LF       = 0x9c000001"
    "type 2 = all zeros = 0x00000000",
#endif
    WAN_PCS0_XXV_PCS_TX_TEST_GEN_DATA_LOW_CFGXXVPCSTXTESTGENDATALOW_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_TEST_GEN_DATA_LOW_CFGXXVPCSTXTESTGENDATALOW_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_TEST_GEN_DATA_LOW_CFGXXVPCSTXTESTGENDATALOW_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_TX_TEST_GEN_DATA_HIGH_CFGXXVPCSTXTESTGENDATAHIGH
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_TX_TEST_GEN_DATA_HIGH_CFGXXVPCSTXTESTGENDATAHIGH_FIELD =
{
    "CFGXXVPCSTXTESTGENDATAHIGH",
#if RU_INCLUDE_DESC
    "",
    "Upper 32 bit of data to transmit for test pattern type 1 and type 2."
    "type 1 = LF       = 0x9c000001"
    "type 2 = all zeros = 0x00000000",
#endif
    WAN_PCS0_XXV_PCS_TX_TEST_GEN_DATA_HIGH_CFGXXVPCSTXTESTGENDATAHIGH_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_TX_TEST_GEN_DATA_HIGH_CFGXXVPCSTXTESTGENDATAHIGH_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_TX_TEST_GEN_DATA_HIGH_CFGXXVPCSTXTESTGENDATAHIGH_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_TEST_CTL_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_TEST_CTL_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_PCS0_XXV_PCS_RX_TEST_CTL_RESERVED0_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_TEST_CTL_RESERVED0_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_TEST_CTL_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_TEST_CTL_CFGXXVPCSRXTESTPSUDODETEN
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_TEST_CTL_CFGXXVPCSRXTESTPSUDODETEN_FIELD =
{
    "CFGXXVPCSRXTESTPSUDODETEN",
#if RU_INCLUDE_DESC
    "",
    "Enable psudo test pattern detector.",
#endif
    WAN_PCS0_XXV_PCS_RX_TEST_CTL_CFGXXVPCSRXTESTPSUDODETEN_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_TEST_CTL_CFGXXVPCSRXTESTPSUDODETEN_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_TEST_CTL_CFGXXVPCSRXTESTPSUDODETEN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_PSUDO_STAT_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_PSUDO_STAT_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_PCS0_XXV_PCS_RX_PSUDO_STAT_RESERVED0_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_PSUDO_STAT_RESERVED0_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_PSUDO_STAT_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_PSUDO_STAT_XXVRXXTESTPSUDOTYPE
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_PSUDO_STAT_XXVRXXTESTPSUDOTYPE_FIELD =
{
    "XXVRXXTESTPSUDOTYPE",
#if RU_INCLUDE_DESC
    "",
    "The type of test pattern found. 0 = BnBiBnBi, 1 = AnAiAnAi",
#endif
    WAN_PCS0_XXV_PCS_RX_PSUDO_STAT_XXVRXXTESTPSUDOTYPE_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_PSUDO_STAT_XXVRXXTESTPSUDOTYPE_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_PSUDO_STAT_XXVRXXTESTPSUDOTYPE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_PSUDO_STAT_XXVRXXTESTPSUDOLOCK
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_PSUDO_STAT_XXVRXXTESTPSUDOLOCK_FIELD =
{
    "XXVRXXTESTPSUDOLOCK",
#if RU_INCLUDE_DESC
    "",
    "Test pattern lock.",
#endif
    WAN_PCS0_XXV_PCS_RX_PSUDO_STAT_XXVRXXTESTPSUDOLOCK_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_PSUDO_STAT_XXVRXXTESTPSUDOLOCK_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_PSUDO_STAT_XXVRXXTESTPSUDOLOCK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_PSUDO_ERR_CNT_XXVRXXTESTPSUDOERRCNT
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_PSUDO_ERR_CNT_XXVRXXTESTPSUDOERRCNT_FIELD =
{
    "XXVRXXTESTPSUDOERRCNT",
#if RU_INCLUDE_DESC
    "",
    "The number of errors in test pattern 2 while in pattern lock.",
#endif
    WAN_PCS0_XXV_PCS_RX_PSUDO_ERR_CNT_XXVRXXTESTPSUDOERRCNT_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_PSUDO_ERR_CNT_XXVRXXTESTPSUDOERRCNT_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_PSUDO_ERR_CNT_XXVRXXTESTPSUDOERRCNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_TEST_PSUDO_PAT_SH_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_TEST_PSUDO_PAT_SH_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_PCS0_XXV_PCS_RX_TEST_PSUDO_PAT_SH_RESERVED0_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_TEST_PSUDO_PAT_SH_RESERVED0_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_TEST_PSUDO_PAT_SH_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_TEST_PSUDO_PAT_SH_CFGXXVPCSRXTESTPSUDODETPATSH
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_TEST_PSUDO_PAT_SH_CFGXXVPCSRXTESTPSUDODETPATSH_FIELD =
{
    "CFGXXVPCSRXTESTPSUDODETPATSH",
#if RU_INCLUDE_DESC
    "",
    "SH pattern for psudo pattern 1 and pattern 2."
    "For psudo test SH = control type = 2'b01.",
#endif
    WAN_PCS0_XXV_PCS_RX_TEST_PSUDO_PAT_SH_CFGXXVPCSRXTESTPSUDODETPATSH_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_TEST_PSUDO_PAT_SH_CFGXXVPCSRXTESTPSUDODETPATSH_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_TEST_PSUDO_PAT_SH_CFGXXVPCSRXTESTPSUDODETPATSH_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_TEST_PSUDO_PAT1_LOW_CFGXXVPCSRXTESTPSUDODETPAT1LOW
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_TEST_PSUDO_PAT1_LOW_CFGXXVPCSRXTESTPSUDODETPAT1LOW_FIELD =
{
    "CFGXXVPCSRXTESTPSUDODETPAT1LOW",
#if RU_INCLUDE_DESC
    "",
    "Lower 31 bit of Type 1 pattern."
    "For psudo type 1, data = sequence type LF.",
#endif
    WAN_PCS0_XXV_PCS_RX_TEST_PSUDO_PAT1_LOW_CFGXXVPCSRXTESTPSUDODETPAT1LOW_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_TEST_PSUDO_PAT1_LOW_CFGXXVPCSRXTESTPSUDODETPAT1LOW_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_TEST_PSUDO_PAT1_LOW_CFGXXVPCSRXTESTPSUDODETPAT1LOW_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_TEST_PSUDO_PAT1_HIGH_CFGXXVPCSRXTESTPSUDODETPAT1HIGH
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_TEST_PSUDO_PAT1_HIGH_CFGXXVPCSRXTESTPSUDODETPAT1HIGH_FIELD =
{
    "CFGXXVPCSRXTESTPSUDODETPAT1HIGH",
#if RU_INCLUDE_DESC
    "",
    "Upper 31 bit of Type 1 pattern."
    "For psudo type 1, data = sequence type LF.",
#endif
    WAN_PCS0_XXV_PCS_RX_TEST_PSUDO_PAT1_HIGH_CFGXXVPCSRXTESTPSUDODETPAT1HIGH_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_TEST_PSUDO_PAT1_HIGH_CFGXXVPCSRXTESTPSUDODETPAT1HIGH_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_TEST_PSUDO_PAT1_HIGH_CFGXXVPCSRXTESTPSUDODETPAT1HIGH_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_TEST_PSUDO_PAT2_LOW_CFGXXVPCSRXTESTPSUDODETPAT2LOW
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_TEST_PSUDO_PAT2_LOW_CFGXXVPCSRXTESTPSUDODETPAT2LOW_FIELD =
{
    "CFGXXVPCSRXTESTPSUDODETPAT2LOW",
#if RU_INCLUDE_DESC
    "",
    "Lower 31 bit of Type 2 pattern."
    "For psudo type 1, data = sequence type LF.",
#endif
    WAN_PCS0_XXV_PCS_RX_TEST_PSUDO_PAT2_LOW_CFGXXVPCSRXTESTPSUDODETPAT2LOW_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_TEST_PSUDO_PAT2_LOW_CFGXXVPCSRXTESTPSUDODETPAT2LOW_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_TEST_PSUDO_PAT2_LOW_CFGXXVPCSRXTESTPSUDODETPAT2LOW_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_TEST_PSUDO_PAT2_HIGH_CFGXXVPCSRXTESTPSUDODETPAT2HIGH
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_TEST_PSUDO_PAT2_HIGH_CFGXXVPCSRXTESTPSUDODETPAT2HIGH_FIELD =
{
    "CFGXXVPCSRXTESTPSUDODETPAT2HIGH",
#if RU_INCLUDE_DESC
    "",
    "Upper 31 bit of Type 2 pattern."
    "For psudo type 1, data = all zeros.",
#endif
    WAN_PCS0_XXV_PCS_RX_TEST_PSUDO_PAT2_HIGH_CFGXXVPCSRXTESTPSUDODETPAT2HIGH_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_TEST_PSUDO_PAT2_HIGH_CFGXXVPCSRXTESTPSUDODETPAT2HIGH_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_TEST_PSUDO_PAT2_HIGH_CFGXXVPCSRXTESTPSUDODETPAT2HIGH_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_ERR0_INJECT_CNT_XXVPCSERR0INJECTCNT
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_ERR0_INJECT_CNT_XXVPCSERR0INJECTCNT_FIELD =
{
    "XXVPCSERR0INJECTCNT",
#if RU_INCLUDE_DESC
    "",
    "Count of bit errors injected that flip from 0 to a 1.  Only single"
    "bit should be set in error mask.",
#endif
    WAN_PCS0_XXV_PCS_ERR0_INJECT_CNT_XXVPCSERR0INJECTCNT_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_ERR0_INJECT_CNT_XXVPCSERR0INJECTCNT_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_ERR0_INJECT_CNT_XXVPCSERR0INJECTCNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_ERR1_INJECT_CNT_XXVPCSERR1INJECTCNT
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_ERR1_INJECT_CNT_XXVPCSERR1INJECTCNT_FIELD =
{
    "XXVPCSERR1INJECTCNT",
#if RU_INCLUDE_DESC
    "",
    "Count of bit errors injected that flip from 1 to a 0.Only single bit"
    "should be set in error mask.",
#endif
    WAN_PCS0_XXV_PCS_ERR1_INJECT_CNT_XXVPCSERR1INJECTCNT_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_ERR1_INJECT_CNT_XXVPCSERR1INJECTCNT_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_ERR1_INJECT_CNT_XXVPCSERR1INJECTCNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_BM_FRMR_ROGUE_ONU_DETECT_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_BM_FRMR_ROGUE_ONU_DETECT_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_PCS0_XXV_PCS_RX_BM_FRMR_ROGUE_ONU_DETECT_RESERVED0_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_BM_FRMR_ROGUE_ONU_DETECT_RESERVED0_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_BM_FRMR_ROGUE_ONU_DETECT_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_BM_FRMR_ROGUE_ONU_DETECT_CFG_ROGUE_ONU_INDEX
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_BM_FRMR_ROGUE_ONU_DETECT_CFG_ROGUE_ONU_INDEX_FIELD =
{
    "CFG_ROGUE_ONU_INDEX",
#if RU_INCLUDE_DESC
    "",
    "Adds detection of an ONU ID to the interrupts.  The rogue ONU detect"
    "will always trigger (when enabled) on pattern found during"
    "unassigned slots.",
#endif
    WAN_PCS0_XXV_PCS_RX_BM_FRMR_ROGUE_ONU_DETECT_CFG_ROGUE_ONU_INDEX_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_BM_FRMR_ROGUE_ONU_DETECT_CFG_ROGUE_ONU_INDEX_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_BM_FRMR_ROGUE_ONU_DETECT_CFG_ROGUE_ONU_INDEX_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_BM_FRMR_ROGUE_ONU_DETECT_CFG_ROGUE_ONU_HAMMING
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_BM_FRMR_ROGUE_ONU_DETECT_CFG_ROGUE_ONU_HAMMING_FIELD =
{
    "CFG_ROGUE_ONU_HAMMING",
#if RU_INCLUDE_DESC
    "",
    "Hamming distance for the rogue ONU detection.",
#endif
    WAN_PCS0_XXV_PCS_RX_BM_FRMR_ROGUE_ONU_DETECT_CFG_ROGUE_ONU_HAMMING_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_BM_FRMR_ROGUE_ONU_DETECT_CFG_ROGUE_ONU_HAMMING_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_BM_FRMR_ROGUE_ONU_DETECT_CFG_ROGUE_ONU_HAMMING_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_BM_FRMR_ROGUE_ONU_DETECT_CFG_ROGUE_ONU_PATTERN
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_BM_FRMR_ROGUE_ONU_DETECT_CFG_ROGUE_ONU_PATTERN_FIELD =
{
    "CFG_ROGUE_ONU_PATTERN",
#if RU_INCLUDE_DESC
    "",
    "Select the rogue ONU detection pattern."
    "0: IBI pattern"
    "1: SP1 pattern"
    "2: SP2 pattern"
    "3: Start of burst delimiter (SBD)",
#endif
    WAN_PCS0_XXV_PCS_RX_BM_FRMR_ROGUE_ONU_DETECT_CFG_ROGUE_ONU_PATTERN_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_BM_FRMR_ROGUE_ONU_DETECT_CFG_ROGUE_ONU_PATTERN_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_BM_FRMR_ROGUE_ONU_DETECT_CFG_ROGUE_ONU_PATTERN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_BM_FRMR_ROGUE_ONU_DETECT_CFG_ROGUE_ONU_INDEX_SLOT_EN
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_BM_FRMR_ROGUE_ONU_DETECT_CFG_ROGUE_ONU_INDEX_SLOT_EN_FIELD =
{
    "CFG_ROGUE_ONU_INDEX_SLOT_EN",
#if RU_INCLUDE_DESC
    "",
    "Enable rogue ONU detect during the grant slots for the ONU number"
    "configured in cfg_rogue_onu_index.",
#endif
    WAN_PCS0_XXV_PCS_RX_BM_FRMR_ROGUE_ONU_DETECT_CFG_ROGUE_ONU_INDEX_SLOT_EN_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_BM_FRMR_ROGUE_ONU_DETECT_CFG_ROGUE_ONU_INDEX_SLOT_EN_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_BM_FRMR_ROGUE_ONU_DETECT_CFG_ROGUE_ONU_INDEX_SLOT_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_PCS0_XXV_PCS_RX_BM_FRMR_ROGUE_ONU_DETECT_CFG_ROGUE_ONU_UNASSIGNED_EN
 ******************************************************************************/
const ru_field_rec WAN_PCS0_XXV_PCS_RX_BM_FRMR_ROGUE_ONU_DETECT_CFG_ROGUE_ONU_UNASSIGNED_EN_FIELD =
{
    "CFG_ROGUE_ONU_UNASSIGNED_EN",
#if RU_INCLUDE_DESC
    "",
    "Enable rogue ONU detect during unassigned grant slot.",
#endif
    WAN_PCS0_XXV_PCS_RX_BM_FRMR_ROGUE_ONU_DETECT_CFG_ROGUE_ONU_UNASSIGNED_EN_FIELD_MASK,
    0,
    WAN_PCS0_XXV_PCS_RX_BM_FRMR_ROGUE_ONU_DETECT_CFG_ROGUE_ONU_UNASSIGNED_EN_FIELD_WIDTH,
    WAN_PCS0_XXV_PCS_RX_BM_FRMR_ROGUE_ONU_DETECT_CFG_ROGUE_ONU_UNASSIGNED_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

#endif /* RU_INCLUDE_FIELD_DB */

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_SOFT_RESET
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_SOFT_RESET_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_SOFT_RESET_RESERVED0_FIELD,
    &WAN_PCS0_XXV_PCS_SOFT_RESET_XXV_PCS_RX_COMMON_RST_N_FIELD,
    &WAN_PCS0_XXV_PCS_SOFT_RESET_RESERVED1_FIELD,
    &WAN_PCS0_XXV_PCS_SOFT_RESET_XXV_PCS_TX_RST_N_FIELD,
    &WAN_PCS0_XXV_PCS_SOFT_RESET_RESERVED2_FIELD,
    &WAN_PCS0_XXV_PCS_SOFT_RESET_XXV_PCS_RX_AE_RST_N_FIELD,
    &WAN_PCS0_XXV_PCS_SOFT_RESET_RESERVED3_FIELD,
    &WAN_PCS0_XXV_PCS_SOFT_RESET_XXV_PCS_RX_RST_N_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_SOFT_RESET_REG = 
{
    "XXV_PCS_SOFT_RESET",
#if RU_INCLUDE_DESC
    "XXV_PCS_SOFT_RESET Register",
    "SW resets for the XXV PCS",
#endif
    WAN_PCS0_XXV_PCS_SOFT_RESET_REG_OFFSET,
    0,
    0,
    171,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    8,
    WAN_PCS0_XXV_PCS_SOFT_RESET_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_RX_INT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_RX_INT_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_RX_INT_RESERVED0_FIELD,
    &WAN_PCS0_XXV_PCS_RX_INT_INT_NO_SBD_IN_GNT_WINDOW_FIELD,
    &WAN_PCS0_XXV_PCS_RX_INT_INT_NO_EBD_AFTER_SBD_IN_WINDOW_FIELD,
    &WAN_PCS0_XXV_PCS_RX_INT_INTXXVPCSRXTESTPSUDOERR_FIELD,
    &WAN_PCS0_XXV_PCS_RX_INT_INTXXVPCSRXTESTPSUDOLOCK_FIELD,
    &WAN_PCS0_XXV_PCS_RX_INT_INT_ONU_INDEX_DETECT_FIELD,
    &WAN_PCS0_XXV_PCS_RX_INT_INT_UNASSIGN_DETECT_FIELD,
    &WAN_PCS0_XXV_PCS_RX_INT_RESERVED1_FIELD,
    &WAN_PCS0_XXV_PCS_RX_INT_INT_MAX_TIME_EXPIRED_FIELD,
    &WAN_PCS0_XXV_PCS_RX_INT_RESERVED2_FIELD,
    &WAN_PCS0_XXV_PCS_RX_INT_INT_CWB_INPUT_OVRN_FIELD,
    &WAN_PCS0_XXV_PCS_RX_INT_INT_CWB_TS_FIFO_OVRN_FIELD,
    &WAN_PCS0_XXV_PCS_RX_INT_INT_FRMR_TS_FIFO_OVRN_FIELD,
    &WAN_PCS0_XXV_PCS_RX_INT_INT_FRMR_INBUF_OVRN_FIELD,
    &WAN_PCS0_XXV_PCS_RX_INT_INT_FRMR_LOCK_CM_FIELD,
    &WAN_PCS0_XXV_PCS_RX_INT_INT_FRMR_LOCK_BM_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_RX_INT_REG = 
{
    "XXV_PCS_RX_INT",
#if RU_INCLUDE_DESC
    "XXV_PCS_RX_INT Register",
    "PCS RX interrupts",
#endif
    WAN_PCS0_XXV_PCS_RX_INT_REG_OFFSET,
    0,
    0,
    172,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    16,
    WAN_PCS0_XXV_PCS_RX_INT_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_RX_INT_MASK
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_RX_INT_MASK_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_RX_INT_MASK_RESERVED0_FIELD,
    &WAN_PCS0_XXV_PCS_RX_INT_MASK_INT_NO_SBD_IN_GNT_WINDOW_MASK_FIELD,
    &WAN_PCS0_XXV_PCS_RX_INT_MASK_INT_NO_EBD_AFTER_SBD_IN_WINDOW_MASK_FIELD,
    &WAN_PCS0_XXV_PCS_RX_INT_MASK_INTXXVPCSRXTESTPSUDOERRMASK_FIELD,
    &WAN_PCS0_XXV_PCS_RX_INT_MASK_INTXXVPCSRXTESTPSUDOLOCKMASK_FIELD,
    &WAN_PCS0_XXV_PCS_RX_INT_MASK_INT_ONU_INDEX_DETECT_MASK_FIELD,
    &WAN_PCS0_XXV_PCS_RX_INT_MASK_INT_UNASSIGN_DETECT_MASK_FIELD,
    &WAN_PCS0_XXV_PCS_RX_INT_MASK_RESERVED1_FIELD,
    &WAN_PCS0_XXV_PCS_RX_INT_MASK_INT_MAX_TIME_EXPIRED_MASK_FIELD,
    &WAN_PCS0_XXV_PCS_RX_INT_MASK_RESERVED2_FIELD,
    &WAN_PCS0_XXV_PCS_RX_INT_MASK_INT_CWB_INPUT_OVRN_MASK_FIELD,
    &WAN_PCS0_XXV_PCS_RX_INT_MASK_INT_CWB_TS_FIFO_OVRN_MASK_FIELD,
    &WAN_PCS0_XXV_PCS_RX_INT_MASK_INT_FRMR_TS_FIFO_OVRN_MASK_FIELD,
    &WAN_PCS0_XXV_PCS_RX_INT_MASK_INT_FRMR_INBUF_OVRN_MASK_FIELD,
    &WAN_PCS0_XXV_PCS_RX_INT_MASK_INT_FRMR_LOCK_CM_MASK_FIELD,
    &WAN_PCS0_XXV_PCS_RX_INT_MASK_INT_FRMR_LOCK_BM_MASK_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_RX_INT_MASK_REG = 
{
    "XXV_PCS_RX_INT_MASK",
#if RU_INCLUDE_DESC
    "XXV_PCS_RX_INT_MASK Register",
    "Block level interrupt masks (enables). These bits mask the effect on"
    "the upper-level interrupt.",
#endif
    WAN_PCS0_XXV_PCS_RX_INT_MASK_REG_OFFSET,
    0,
    0,
    173,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    16,
    WAN_PCS0_XXV_PCS_RX_INT_MASK_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_RX_COMMON_FRMR_CTRL
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_RX_COMMON_FRMR_CTRL_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_RX_COMMON_FRMR_CTRL_RESERVED0_FIELD,
    &WAN_PCS0_XXV_PCS_RX_COMMON_FRMR_CTRL_CFG_CM_PERSIST_FAIL_DIS_FIELD,
    &WAN_PCS0_XXV_PCS_RX_COMMON_FRMR_CTRL_CFG_RX_10G_LOOPBACK_MODE_FIELD,
    &WAN_PCS0_XXV_PCS_RX_COMMON_FRMR_CTRL_CFG_RX_USE_CM_FRAMER_FIELD,
    &WAN_PCS0_XXV_PCS_RX_COMMON_FRMR_CTRL_CFG_RX_DIFF_DEC_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_RX_COMMON_FRMR_CTRL_REG = 
{
    "XXV_PCS_RX_COMMON_FRMR_CTRL",
#if RU_INCLUDE_DESC
    "XXV_PCS_RX_COMMON_FRMR_CTRL Register",
    "Common (OLT) RX framer controls.",
#endif
    WAN_PCS0_XXV_PCS_RX_COMMON_FRMR_CTRL_REG_OFFSET,
    0,
    0,
    174,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    5,
    WAN_PCS0_XXV_PCS_RX_COMMON_FRMR_CTRL_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_RX_BM_FRMR_CTRL
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_RX_BM_FRMR_CTRL_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_RX_BM_FRMR_CTRL_RESERVED0_FIELD,
    &WAN_PCS0_XXV_PCS_RX_BM_FRMR_CTRL_CFG_BM_SBD_CODEWORD_WINDOW_FIELD,
    &WAN_PCS0_XXV_PCS_RX_BM_FRMR_CTRL_CFG_BM_SBD_CODEWORD_WINDOW_EN_FIELD,
    &WAN_PCS0_XXV_PCS_RX_BM_FRMR_CTRL_CFG_BM_FORCE_LOCK_FIELD,
    &WAN_PCS0_XXV_PCS_RX_BM_FRMR_CTRL_CFG_BM_FORCE_UNLOCK_FIELD,
    &WAN_PCS0_XXV_PCS_RX_BM_FRMR_CTRL_CFG_BM_EBD_HAMMING_DIST_FIELD,
    &WAN_PCS0_XXV_PCS_RX_BM_FRMR_CTRL_CFG_BM_SBD_HAMMING_DIST_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_RX_BM_FRMR_CTRL_REG = 
{
    "XXV_PCS_RX_BM_FRMR_CTRL",
#if RU_INCLUDE_DESC
    "XXV_PCS_RX_BM_FRMR_CTRL Register",
    "Burst mode (OLT) RX framer controls.",
#endif
    WAN_PCS0_XXV_PCS_RX_BM_FRMR_CTRL_REG_OFFSET,
    0,
    0,
    175,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    7,
    WAN_PCS0_XXV_PCS_RX_BM_FRMR_CTRL_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_RX_BM_FRMR_BURST_TIMERS
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_RX_BM_FRMR_BURST_TIMERS_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_RX_BM_FRMR_BURST_TIMERS_RESERVED0_FIELD,
    &WAN_PCS0_XXV_PCS_RX_BM_FRMR_BURST_TIMERS_CFG_BM_EBD_HUNT_CNT_FIELD,
    &WAN_PCS0_XXV_PCS_RX_BM_FRMR_BURST_TIMERS_CFG_BM_LOCK_ONCE_PER_BURST_FIELD,
    &WAN_PCS0_XXV_PCS_RX_BM_FRMR_BURST_TIMERS_CFG_BM_SOB_HUNT_BE_DIS_FIELD,
    &WAN_PCS0_XXV_PCS_RX_BM_FRMR_BURST_TIMERS_CFG_BM_SOB_HUNT_WIN_EN_FIELD,
    &WAN_PCS0_XXV_PCS_RX_BM_FRMR_BURST_TIMERS_CFG_BM_SOB_HUNT_MAX_FIELD,
    &WAN_PCS0_XXV_PCS_RX_BM_FRMR_BURST_TIMERS_CFG_BM_SOB_HUNT_MIN_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_RX_BM_FRMR_BURST_TIMERS_REG = 
{
    "XXV_PCS_RX_BM_FRMR_BURST_TIMERS",
#if RU_INCLUDE_DESC
    "XXV_PCS_RX_BM_FRMR_BURST_TIMERS Register",
    "Burst mode (OLT) RX framer SBD and EBD hunt timers.",
#endif
    WAN_PCS0_XXV_PCS_RX_BM_FRMR_BURST_TIMERS_REG_OFFSET,
    0,
    0,
    176,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    7,
    WAN_PCS0_XXV_PCS_RX_BM_FRMR_BURST_TIMERS_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_RX_CM_FRMR_CTRL
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_RX_CM_FRMR_CTRL_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_RX_CM_FRMR_CTRL_RESERVED0_FIELD,
    &WAN_PCS0_XXV_PCS_RX_CM_FRMR_CTRL_CFG_CM_FORCE_UNLOCK_FIELD,
    &WAN_PCS0_XXV_PCS_RX_CM_FRMR_CTRL_RESERVED1_FIELD,
    &WAN_PCS0_XXV_PCS_RX_CM_FRMR_CTRL_CFG_CM_SYNC_PATTERN_FIELD,
    &WAN_PCS0_XXV_PCS_RX_CM_FRMR_CTRL_RESERVED2_FIELD,
    &WAN_PCS0_XXV_PCS_RX_CM_FRMR_CTRL_CFG_CM_HAMMING_DIST_FIELD,
    &WAN_PCS0_XXV_PCS_RX_CM_FRMR_CTRL_CFG_CM_MATCH_TARGET_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_RX_CM_FRMR_CTRL_REG = 
{
    "XXV_PCS_RX_CM_FRMR_CTRL",
#if RU_INCLUDE_DESC
    "XXV_PCS_RX_CM_FRMR_CTRL Register",
    "Continuous mode (ONU) RX framer controls.",
#endif
    WAN_PCS0_XXV_PCS_RX_CM_FRMR_CTRL_REG_OFFSET,
    0,
    0,
    177,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    7,
    WAN_PCS0_XXV_PCS_RX_CM_FRMR_CTRL_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_RX_CWB_CTRL
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_RX_CWB_CTRL_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_RX_CWB_CTRL_CFG_MAX_LDPC_LATENCY_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_RX_CWB_CTRL_REG = 
{
    "XXV_PCS_RX_CWB_CTRL",
#if RU_INCLUDE_DESC
    "XXV_PCS_RX_CWB_CTRL Register",
    "Control for codeword buffer (CWB) block",
#endif
    WAN_PCS0_XXV_PCS_RX_CWB_CTRL_REG_OFFSET,
    0,
    0,
    178,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_RX_CWB_CTRL_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_RX_DSCRAM_CTL
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_RX_DSCRAM_CTL_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_RX_DSCRAM_CTL_RESERVED0_FIELD,
    &WAN_PCS0_XXV_PCS_RX_DSCRAM_CTL_CFGCL49ORDERSETDIS_FIELD,
    &WAN_PCS0_XXV_PCS_RX_DSCRAM_CTL_CFGCL49PONCODEDIS_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_RX_DSCRAM_CTL_REG = 
{
    "XXV_PCS_RX_DSCRAM_CTL",
#if RU_INCLUDE_DESC
    "XXV_PCS_RX_DSCRAM_CTL Register",
    "Provides control over descrambler in XXV PCS RX.",
#endif
    WAN_PCS0_XXV_PCS_RX_DSCRAM_CTL_REG_OFFSET,
    0,
    0,
    179,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    WAN_PCS0_XXV_PCS_RX_DSCRAM_CTL_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_RX_DSCRAM_SEED_0
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_RX_DSCRAM_SEED_0_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_RX_DSCRAM_SEED_0_CFGSCRBURSTSEED_0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_RX_DSCRAM_SEED_0_REG = 
{
    "XXV_PCS_RX_DSCRAM_SEED_0",
#if RU_INCLUDE_DESC
    "XXV_PCS_RX_DSCRAM_SEED_0 Register",
    "Provides burst mode descrambler seed in XXV PCS RX.",
#endif
    WAN_PCS0_XXV_PCS_RX_DSCRAM_SEED_0_REG_OFFSET,
    0,
    0,
    180,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_RX_DSCRAM_SEED_0_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_RX_DSCRAM_SEED_1
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_RX_DSCRAM_SEED_1_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_RX_DSCRAM_SEED_1_CFGSCRBURSTSEED_1_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_RX_DSCRAM_SEED_1_REG = 
{
    "XXV_PCS_RX_DSCRAM_SEED_1",
#if RU_INCLUDE_DESC
    "XXV_PCS_RX_DSCRAM_SEED_1 Register",
    "Provides burst mode descrambler seed in XXV PCS RX.",
#endif
    WAN_PCS0_XXV_PCS_RX_DSCRAM_SEED_1_REG_OFFSET,
    0,
    0,
    181,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_RX_DSCRAM_SEED_1_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_RX_XCODE_CTRL
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_RX_XCODE_CTRL_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_RX_XCODE_CTRL_RESERVED0_FIELD,
    &WAN_PCS0_XXV_PCS_RX_XCODE_CTRL_CFG_RX_XCODE_DIS_SCR_SH_BTF_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_RX_XCODE_CTRL_REG = 
{
    "XXV_PCS_RX_XCODE_CTRL",
#if RU_INCLUDE_DESC
    "XXV_PCS_RX_XCODE_CTRL Register",
    "XXV PCS RX 257b->4x66b transcoder control.",
#endif
    WAN_PCS0_XXV_PCS_RX_XCODE_CTRL_REG_OFFSET,
    0,
    0,
    182,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    WAN_PCS0_XXV_PCS_RX_XCODE_CTRL_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_RX_64B66B_START_CNT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_RX_64B66B_START_CNT_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_RX_64B66B_START_CNT_XXVPCSRX64B66BDECSTARTCNT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_RX_64B66B_START_CNT_REG = 
{
    "XXV_PCS_RX_64B66B_START_CNT",
#if RU_INCLUDE_DESC
    "XXV_PCS_RX_64B66B_START_CNT Register",
    "Count the number of SOP detected in the 64b/66b decoder.",
#endif
    WAN_PCS0_XXV_PCS_RX_64B66B_START_CNT_REG_OFFSET,
    0,
    0,
    183,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_RX_64B66B_START_CNT_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_RX_64B66B_DEC_ERR_CNT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_RX_64B66B_DEC_ERR_CNT_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_RX_64B66B_DEC_ERR_CNT_XXVPCSRX64B66BDECERRCNT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_RX_64B66B_DEC_ERR_CNT_REG = 
{
    "XXV_PCS_RX_64B66B_DEC_ERR_CNT",
#if RU_INCLUDE_DESC
    "XXV_PCS_RX_64B66B_DEC_ERR_CNT Register",
    "Count the number of 64B66B decoder errors in the 64b/66b decoder.",
#endif
    WAN_PCS0_XXV_PCS_RX_64B66B_DEC_ERR_CNT_REG_OFFSET,
    0,
    0,
    184,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_RX_64B66B_DEC_ERR_CNT_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_RX_64B66B_STOP_CNT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_RX_64B66B_STOP_CNT_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_RX_64B66B_STOP_CNT_XXVPCSRX64B66BDECSTOPCNT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_RX_64B66B_STOP_CNT_REG = 
{
    "XXV_PCS_RX_64B66B_STOP_CNT",
#if RU_INCLUDE_DESC
    "XXV_PCS_RX_64B66B_STOP_CNT Register",
    "Count the number of EOP detected in the 64b/66b decoder.",
#endif
    WAN_PCS0_XXV_PCS_RX_64B66B_STOP_CNT_REG_OFFSET,
    0,
    0,
    185,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_RX_64B66B_STOP_CNT_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_RX_AE_PCS_CTL
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_RX_AE_PCS_CTL_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_RX_AE_PCS_CTL_RESERVED0_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_PCS_CTL_CFGMINIPG4_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_PCS_CTL_CFG3BADCWDISABLE_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_PCS_CTL_CFGDIFFDECODE_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_PCS_CTL_CFGRXPCSMODE_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_PCS_CTL_CFGPCSRX64B66BDECBYPAS_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_PCS_CTL_CFGPCSRXDSCRAMBYPAS_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_PCS_CTL_CFGRS528DECODEDISABLE_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_PCS_CTL_CFGTXRXLOOPBACK_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_PCS_CTL_CFGLINEBITSWAP_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_PCS_CTL_CFGBITSWAP_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_RX_AE_PCS_CTL_REG = 
{
    "XXV_PCS_RX_AE_PCS_CTL",
#if RU_INCLUDE_DESC
    "XXV_PCS_RX_AE_PCS_CTL Register",
    "This register control pcs mode functions",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_PCS_CTL_REG_OFFSET,
    0,
    0,
    186,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    11,
    WAN_PCS0_XXV_PCS_RX_AE_PCS_CTL_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_RX_AE_SYNC_CTL
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_RX_AE_SYNC_CTL_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_RX_AE_SYNC_CTL_RESERVED0_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_SYNC_CTL_CFGSYNCOUTCNT_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_SYNC_CTL_CFGSYNCINCNT_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_SYNC_CTL_CFGFORCESYNCPOS_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_SYNC_CTL_CFGFASTLOCK_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_SYNC_CTL_CFGRAPIDLOCK_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_SYNC_CTL_CFGFORCERESYNC_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_SYNC_CTL_CFGFORCESYNC_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_RX_AE_SYNC_CTL_REG = 
{
    "XXV_PCS_RX_AE_SYNC_CTL",
#if RU_INCLUDE_DESC
    "XXV_PCS_RX_AE_SYNC_CTL Register",
    "This register control point-to-point pcs mode functions",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_SYNC_CTL_REG_OFFSET,
    0,
    0,
    187,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    8,
    WAN_PCS0_XXV_PCS_RX_AE_SYNC_CTL_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_RX_AE_SYNC_STATUS
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_RX_AE_SYNC_STATUS_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_RX_AE_SYNC_STATUS_RESERVED0_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_SYNC_STATUS_FRMR66ALIGMENT_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_SYNC_STATUS_FRMRRSALIGMENT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_RX_AE_SYNC_STATUS_REG = 
{
    "XXV_PCS_RX_AE_SYNC_STATUS",
#if RU_INCLUDE_DESC
    "XXV_PCS_RX_AE_SYNC_STATUS Register",
    "This register control point-to-point pcs mode functions",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_SYNC_STATUS_REG_OFFSET,
    0,
    0,
    188,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    WAN_PCS0_XXV_PCS_RX_AE_SYNC_STATUS_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_RX_AE_FEC_SYM_ALARM
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_RX_AE_FEC_SYM_ALARM_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_RX_AE_FEC_SYM_ALARM_RESERVED0_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_FEC_SYM_ALARM_CFGSERMASK_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_FEC_SYM_ALARM_CFGSERTHRESH_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_RX_AE_FEC_SYM_ALARM_REG = 
{
    "XXV_PCS_RX_AE_FEC_SYM_ALARM",
#if RU_INCLUDE_DESC
    "XXV_PCS_RX_AE_FEC_SYM_ALARM Register",
    "FEC Error rate alarm",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_FEC_SYM_ALARM_REG_OFFSET,
    0,
    0,
    189,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    WAN_PCS0_XXV_PCS_RX_AE_FEC_SYM_ALARM_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_RX_AE_FEC_SYM_ERR
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_RX_AE_FEC_SYM_ERR_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_RX_AE_FEC_SYM_ERR_FEC_DEC_SYM_ERR_CNT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_RX_AE_FEC_SYM_ERR_REG = 
{
    "XXV_PCS_RX_AE_FEC_SYM_ERR",
#if RU_INCLUDE_DESC
    "XXV_PCS_RX_AE_FEC_SYM_ERR Register",
    "FEC Error statistics",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_FEC_SYM_ERR_REG_OFFSET,
    0,
    0,
    190,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_RX_AE_FEC_SYM_ERR_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_RX_AE_FEC_BIT_ERR
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_RX_AE_FEC_BIT_ERR_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_RX_AE_FEC_BIT_ERR_FEC_DEC_BIT_ERR_CNT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_RX_AE_FEC_BIT_ERR_REG = 
{
    "XXV_PCS_RX_AE_FEC_BIT_ERR",
#if RU_INCLUDE_DESC
    "XXV_PCS_RX_AE_FEC_BIT_ERR Register",
    "FEC Error statistics",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_FEC_BIT_ERR_REG_OFFSET,
    0,
    0,
    191,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_RX_AE_FEC_BIT_ERR_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_RX_AE_FEC_UNC_ERR
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_RX_AE_FEC_UNC_ERR_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_RX_AE_FEC_UNC_ERR_FEC_DEC_UNC_CW_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_RX_AE_FEC_UNC_ERR_REG = 
{
    "XXV_PCS_RX_AE_FEC_UNC_ERR",
#if RU_INCLUDE_DESC
    "XXV_PCS_RX_AE_FEC_UNC_ERR Register",
    "FEC Error statistics",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_FEC_UNC_ERR_REG_OFFSET,
    0,
    0,
    192,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_RX_AE_FEC_UNC_ERR_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_RX_AE_FEC_COR_ERR
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_RX_AE_FEC_COR_ERR_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_RX_AE_FEC_COR_ERR_FEC_DEC_COR_CW_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_RX_AE_FEC_COR_ERR_REG = 
{
    "XXV_PCS_RX_AE_FEC_COR_ERR",
#if RU_INCLUDE_DESC
    "XXV_PCS_RX_AE_FEC_COR_ERR Register",
    "FEC Error statistics",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_FEC_COR_ERR_REG_OFFSET,
    0,
    0,
    193,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_RX_AE_FEC_COR_ERR_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_RX_AE_DECODE_CHK
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_RX_AE_DECODE_CHK_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_RX_AE_DECODE_CHK_RESERVED0_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_DECODE_CHK_CFGPCSRX64B66BTDLAY_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_DECODE_CHK_CFGPCSRX64B66BTMASK1_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_DECODE_CHK_CFGPCSRX64B66BTMASK0_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_DECODE_CHK_CFGPCSRX64B66BSMASK1_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_DECODE_CHK_CFGPCSRX64B66BSMASK0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_RX_AE_DECODE_CHK_REG = 
{
    "XXV_PCS_RX_AE_DECODE_CHK",
#if RU_INCLUDE_DESC
    "XXV_PCS_RX_AE_DECODE_CHK Register",
    "This register controls the 64b66b decode error checker",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_DECODE_CHK_REG_OFFSET,
    0,
    0,
    194,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    6,
    WAN_PCS0_XXV_PCS_RX_AE_DECODE_CHK_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_RX_AE_INTERUPT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_RESERVED0_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_LLSSRAMSECFLAG_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_LLSRXMSGOVERFLOW_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_LLSRXMSGNOTEMPTY_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_LOWBER_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_HIGHBER_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_INTRSOUTUNDERFLOW_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_INTRSOUTOVERFLOW_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_INTRSFRMRUNDERFLOW_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_INTRSFRMROVERFLOW_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_XXVPCSRX64B66BDECCWLK_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_XXVPCSRXTWOSTOP_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_XXVPCSRXTWOSTART_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_XXVPCSRX64B66BIPGDET_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_XXVPCSRX64B66BDECERR_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_ECC_ERR_RAM_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FEC_ERROR_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FRMR66UNLOCKED_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FRMR66UNLOCKEDEDGE_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FRMR66LOCKED_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FRMR66LOCKEDEDGE_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FRMRRSOUTUNLOCK_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FRMRRSOUTUNLOCKEDGE_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FRMRRSOUTLOCK_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FRMRRSOUTLOCKEDGE_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FRMRRSINUNLOCK_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FRMRRSINUNLOCKEDGE_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FRMRRSINLOCK_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FRMRRSINLOCKEDGE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_REG = 
{
    "XXV_PCS_RX_AE_INTERUPT",
#if RU_INCLUDE_DESC
    "XXV_PCS_RX_AE_INTERUPT Register",
    "This contains interrupts for XXV RX-AE PCS",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_REG_OFFSET,
    0,
    0,
    195,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    29,
    WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_RX_AE_INT_MASK
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_RESERVED0_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_LLSSRAMSECFLAGMASK_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_LLSRXMSGOVERFLOWMASK_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_LLSRXMSGNOTEMPTYMASK_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_LOWBERMASK_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_HIGHBERMASK_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_INTRSOUTUNDERFLOWMASK_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_INTRSOUTOVERFLOWMASK_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_INTRSFRMRUNDERFLOWMASK_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_INTRSFRMROVERFLOWMASK_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_XXVPCSRX64B66BDECCWLKMASK_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_XXVPCSRXTWOSTOPMASK_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_XXVPCSRXTWOSTARTMASK_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_XXVPCSRX64B66BIPGDETMASK_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_XXVPCSRX64B66BDECERRMASK_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_ECC_ERR_RAMMASK_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FEC_ERRORMASK_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FRMR66UNLOCKEDMASK_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FRMR66UNLOCKEDEDGEMASK_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FRMR66LOCKEDMASK_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FRMR66LOCKEDEDGEMASK_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FRMRRSOUTUNLOCKMASK_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FRMRRSOUTUNLOCKEDGEMASK_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FRMRRSOUTLOCKMASK_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FRMRRSOUTLOCKEDGEMASK_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FRMRRSINUNLOCKMASK_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FRMRRSINUNLOCKEDGEMASK_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FRMRRSINLOCKMASK_FIELD,
    &WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FRMRRSINLOCKEDGEMASK_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_REG = 
{
    "XXV_PCS_RX_AE_INT_MASK",
#if RU_INCLUDE_DESC
    "XXV_PCS_RX_AE_INT_MASK Register",
    "This contains interrupts masks for RX-AE PCS",
#endif
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_REG_OFFSET,
    0,
    0,
    196,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    29,
    WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_INTERUPT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_INTERUPT_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_INTERUPT_RESERVED0_FIELD,
    &WAN_PCS0_XXV_PCS_TX_INTERUPT_INT_LDPC_ENCODER_FIELD,
    &WAN_PCS0_XXV_PCS_TX_INTERUPT_INTPARITYMISSALIGN_FIELD,
    &WAN_PCS0_XXV_PCS_TX_INTERUPT_INTDAPAGBUNDERFLOW_FIELD,
    &WAN_PCS0_XXV_PCS_TX_INTERUPT_INTDAPAGBOVERFLOW_FIELD,
    &WAN_PCS0_XXV_PCS_TX_INTERUPT_INTFECGBUNDERFLOW_FIELD,
    &WAN_PCS0_XXV_PCS_TX_INTERUPT_INTFECGBOVERFLOW_FIELD,
    &WAN_PCS0_XXV_PCS_TX_INTERUPT_INTOUTLBGBUNDERFLOW_FIELD,
    &WAN_PCS0_XXV_PCS_TX_INTERUPT_INTOUTLBGBOVERFLOW_FIELD,
    &WAN_PCS0_XXV_PCS_TX_INTERUPT_INTOUTGBUNDERFLOW_FIELD,
    &WAN_PCS0_XXV_PCS_TX_INTERUPT_INTOUTGBOVERFLOW_FIELD,
    &WAN_PCS0_XXV_PCS_TX_INTERUPT_LINK_FAULT_FIELD,
    &WAN_PCS0_XXV_PCS_TX_INTERUPT_INT_XCODE_4X66_1X257_INVLD_SH_FIELD,
    &WAN_PCS0_XXV_PCS_TX_INTERUPT_LASEROUTDIS_FIELD,
    &WAN_PCS0_XXV_PCS_TX_INTERUPT_LASEROUTDISEDGE_FIELD,
    &WAN_PCS0_XXV_PCS_TX_INTERUPT_LASEROUTEN_FIELD,
    &WAN_PCS0_XXV_PCS_TX_INTERUPT_LASEROUTENEDGE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_INTERUPT_REG = 
{
    "XXV_PCS_TX_INTERUPT",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_INTERUPT Register",
    "This contains interrupts for XXV TX PCS",
#endif
    WAN_PCS0_XXV_PCS_TX_INTERUPT_REG_OFFSET,
    0,
    0,
    197,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    17,
    WAN_PCS0_XXV_PCS_TX_INTERUPT_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_INT_MASK
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_INT_MASK_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_INT_MASK_RESERVED0_FIELD,
    &WAN_PCS0_XXV_PCS_TX_INT_MASK_INT_LDPC_ENCODER_MASK_FIELD,
    &WAN_PCS0_XXV_PCS_TX_INT_MASK_INTPARITYMISSALIGNMASK_FIELD,
    &WAN_PCS0_XXV_PCS_TX_INT_MASK_INTDAPAGBUNDERFLOWMASK_FIELD,
    &WAN_PCS0_XXV_PCS_TX_INT_MASK_INTDAPAGBOVERFLOWMASK_FIELD,
    &WAN_PCS0_XXV_PCS_TX_INT_MASK_INTFECGBUNDERFLOWMASK_FIELD,
    &WAN_PCS0_XXV_PCS_TX_INT_MASK_INTFECGBOVERFLOWMASK_FIELD,
    &WAN_PCS0_XXV_PCS_TX_INT_MASK_INTOUTLBGBUNDERFLOWMASK_FIELD,
    &WAN_PCS0_XXV_PCS_TX_INT_MASK_INTOUTLBGBOVERFLOWMASK_FIELD,
    &WAN_PCS0_XXV_PCS_TX_INT_MASK_INTOUTGBUNDERFLOWMASK_FIELD,
    &WAN_PCS0_XXV_PCS_TX_INT_MASK_INTOUTGBOVERFLOWMASK_FIELD,
    &WAN_PCS0_XXV_PCS_TX_INT_MASK_LINK_FAULTMASK_FIELD,
    &WAN_PCS0_XXV_PCS_TX_INT_MASK_INT_XCODE_4X66_1X257_INVLD_SHMASK_FIELD,
    &WAN_PCS0_XXV_PCS_TX_INT_MASK_LASEROUTDISMASK_FIELD,
    &WAN_PCS0_XXV_PCS_TX_INT_MASK_LASEROUTDISEDGEMASK_FIELD,
    &WAN_PCS0_XXV_PCS_TX_INT_MASK_LASEROUTENMASK_FIELD,
    &WAN_PCS0_XXV_PCS_TX_INT_MASK_LASEROUTENEDGEMASK_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_INT_MASK_REG = 
{
    "XXV_PCS_TX_INT_MASK",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_INT_MASK Register",
    "This contains interrupts masks for XXV TX PCS",
#endif
    WAN_PCS0_XXV_PCS_TX_INT_MASK_REG_OFFSET,
    0,
    0,
    198,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    17,
    WAN_PCS0_XXV_PCS_TX_INT_MASK_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_CTL
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_CTL_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_CTL_CFGBITALIGNOUT_FIELD,
    &WAN_PCS0_XXV_PCS_TX_CTL_RESERVED0_FIELD,
    &WAN_PCS0_XXV_PCS_TX_CTL_CFGCL49ORDERDIS_FIELD,
    &WAN_PCS0_XXV_PCS_TX_CTL_CFGLDPCOUTENDIANFLIP_FIELD,
    &WAN_PCS0_XXV_PCS_TX_CTL_CFGLDPCINENDIANFLIP_FIELD,
    &WAN_PCS0_XXV_PCS_TX_CTL_CFGDIFFENCODE_FIELD,
    &WAN_PCS0_XXV_PCS_TX_CTL_PCSSM_FIELD,
    &WAN_PCS0_XXV_PCS_TX_CTL_CFGFULLLDPCCW_FIELD,
    &WAN_PCS0_XXV_PCS_TX_CTL_CFGSHORTLASERON_FIELD,
    &WAN_PCS0_XXV_PCS_TX_CTL_CFGTXPCSMODE_FIELD,
    &WAN_PCS0_XXV_PCS_TX_CTL_CFGENRMTFAULTDET_FIELD,
    &WAN_PCS0_XXV_PCS_TX_CTL_CFGLASEROFF_FIELD,
    &WAN_PCS0_XXV_PCS_TX_CTL_CFGLASERON_FIELD,
    &WAN_PCS0_XXV_PCS_TX_CTL_CFGRXTX64BLOOPBACK_FIELD,
    &WAN_PCS0_XXV_PCS_TX_CTL_CFGSCRDISABLE_FIELD,
    &WAN_PCS0_XXV_PCS_TX_CTL_CFG10GUP_FIELD,
    &WAN_PCS0_XXV_PCS_TX_CTL_CFGOLT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_CTL_REG = 
{
    "XXV_PCS_TX_CTL",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_CTL Register",
    "This register control xxv pcs mode transmit functions",
#endif
    WAN_PCS0_XXV_PCS_TX_CTL_REG_OFFSET,
    0,
    0,
    199,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    17,
    WAN_PCS0_XXV_PCS_TX_CTL_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_CTL_2
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_CTL_2_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_CTL_2_CFGLEGACYSOB_FIELD,
    &WAN_PCS0_XXV_PCS_TX_CTL_2_RESERVED0_FIELD,
    &WAN_PCS0_XXV_PCS_TX_CTL_2_CFGOUTLATENCY_FIELD,
    &WAN_PCS0_XXV_PCS_TX_CTL_2_CFGINLATENCY_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_CTL_2_REG = 
{
    "XXV_PCS_TX_CTL_2",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_CTL_2 Register",
    "This register control xxv pcs mode transmit functions",
#endif
    WAN_PCS0_XXV_PCS_TX_CTL_2_REG_OFFSET,
    0,
    0,
    200,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    4,
    WAN_PCS0_XXV_PCS_TX_CTL_2_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_FRAME
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_FRAME_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_FRAME_RESERVED0_FIELD,
    &WAN_PCS0_XXV_PCS_TX_FRAME_CFGLDPCFRMHDRINV_FIELD,
    &WAN_PCS0_XXV_PCS_TX_FRAME_CFGLDPCFRMHDR_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_FRAME_REG = 
{
    "XXV_PCS_TX_FRAME",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_FRAME Register",
    "This register controls RX data framing pattern",
#endif
    WAN_PCS0_XXV_PCS_TX_FRAME_REG_OFFSET,
    0,
    0,
    201,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    WAN_PCS0_XXV_PCS_TX_FRAME_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_LASER_DELAY
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_LASER_DELAY_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_LASER_DELAY_RESERVED0_FIELD,
    &WAN_PCS0_XXV_PCS_TX_LASER_DELAY_CFGLASEROFFDLY_FIELD,
    &WAN_PCS0_XXV_PCS_TX_LASER_DELAY_RESERVED1_FIELD,
    &WAN_PCS0_XXV_PCS_TX_LASER_DELAY_CFGLASERONDLY_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_LASER_DELAY_REG = 
{
    "XXV_PCS_TX_LASER_DELAY",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_LASER_DELAY Register",
    "This register controls the laser on and off time offsets",
#endif
    WAN_PCS0_XXV_PCS_TX_LASER_DELAY_REG_OFFSET,
    0,
    0,
    202,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    4,
    WAN_PCS0_XXV_PCS_TX_LASER_DELAY_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_BER_INJECT_1
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_BER_INJECT_1_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_BER_INJECT_1_CFGTXBITERRORMASK_1_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_BER_INJECT_1_REG = 
{
    "XXV_PCS_TX_BER_INJECT_1",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_BER_INJECT_1 Register",
    "This register controls injects bit error into transmit data for testing",
#endif
    WAN_PCS0_XXV_PCS_TX_BER_INJECT_1_REG_OFFSET,
    0,
    0,
    203,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_TX_BER_INJECT_1_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_BER_INJECT_2
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_BER_INJECT_2_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_BER_INJECT_2_CFGTXBITERRORMASK_2_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_BER_INJECT_2_REG = 
{
    "XXV_PCS_TX_BER_INJECT_2",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_BER_INJECT_2 Register",
    "This register controls injects bit error into transmit data for testing",
#endif
    WAN_PCS0_XXV_PCS_TX_BER_INJECT_2_REG_OFFSET,
    0,
    0,
    204,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_TX_BER_INJECT_2_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_BER_INJECT_3
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_BER_INJECT_3_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_BER_INJECT_3_RESERVED0_FIELD,
    &WAN_PCS0_XXV_PCS_TX_BER_INJECT_3_CFGTXBITERROROFFSET_FIELD,
    &WAN_PCS0_XXV_PCS_TX_BER_INJECT_3_RESERVED1_FIELD,
    &WAN_PCS0_XXV_PCS_TX_BER_INJECT_3_CFGTXBITERRORMASK_3_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_BER_INJECT_3_REG = 
{
    "XXV_PCS_TX_BER_INJECT_3",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_BER_INJECT_3 Register",
    "This register controls injects bit error into transmit data for testing",
#endif
    WAN_PCS0_XXV_PCS_TX_BER_INJECT_3_REG_OFFSET,
    0,
    0,
    205,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    4,
    WAN_PCS0_XXV_PCS_TX_BER_INJECT_3_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_BER_INJECT_4
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_BER_INJECT_4_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_BER_INJECT_4_CFGTXBITERRORRATE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_BER_INJECT_4_REG = 
{
    "XXV_PCS_TX_BER_INJECT_4",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_BER_INJECT_4 Register",
    "This register controls injects bit error into transmit data for testing",
#endif
    WAN_PCS0_XXV_PCS_TX_BER_INJECT_4_REG_OFFSET,
    0,
    0,
    206,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_TX_BER_INJECT_4_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_SYNC_CNT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_SYNC_CNT_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_SYNC_CNT_RESERVED0_FIELD,
    &WAN_PCS0_XXV_PCS_TX_SYNC_CNT_CFGSP2CNT_FIELD,
    &WAN_PCS0_XXV_PCS_TX_SYNC_CNT_RESERVED1_FIELD,
    &WAN_PCS0_XXV_PCS_TX_SYNC_CNT_CFGSP1CNT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_SYNC_CNT_REG = 
{
    "XXV_PCS_TX_SYNC_CNT",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_SYNC_CNT Register",
    "This register control sync pattern counts",
#endif
    WAN_PCS0_XXV_PCS_TX_SYNC_CNT_REG_OFFSET,
    0,
    0,
    207,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    4,
    WAN_PCS0_XXV_PCS_TX_SYNC_CNT_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_BD_CNT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_BD_CNT_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_BD_CNT_RESERVED0_FIELD,
    &WAN_PCS0_XXV_PCS_TX_BD_CNT_CFGEBDCNT_FIELD,
    &WAN_PCS0_XXV_PCS_TX_BD_CNT_RESERVED1_FIELD,
    &WAN_PCS0_XXV_PCS_TX_BD_CNT_CFGSP3CNT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_BD_CNT_REG = 
{
    "XXV_PCS_TX_BD_CNT",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_BD_CNT Register",
    "This register control burst delimeter counts",
#endif
    WAN_PCS0_XXV_PCS_TX_BD_CNT_REG_OFFSET,
    0,
    0,
    208,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    4,
    WAN_PCS0_XXV_PCS_TX_BD_CNT_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_SP1_1
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_SP1_1_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_SP1_1_CFGSP1_1_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_SP1_1_REG = 
{
    "XXV_PCS_TX_SP1_1",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_SP1_1 Register",
    "This register sets the sync patterns",
#endif
    WAN_PCS0_XXV_PCS_TX_SP1_1_REG_OFFSET,
    0,
    0,
    209,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_TX_SP1_1_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_SP1_2
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_SP1_2_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_SP1_2_CFGSP1_2_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_SP1_2_REG = 
{
    "XXV_PCS_TX_SP1_2",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_SP1_2 Register",
    "This register sets the sync patterns",
#endif
    WAN_PCS0_XXV_PCS_TX_SP1_2_REG_OFFSET,
    0,
    0,
    210,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_TX_SP1_2_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_SP1_3
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_SP1_3_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_SP1_3_CFGSP1_3_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_SP1_3_REG = 
{
    "XXV_PCS_TX_SP1_3",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_SP1_3 Register",
    "This register sets the sync patterns",
#endif
    WAN_PCS0_XXV_PCS_TX_SP1_3_REG_OFFSET,
    0,
    0,
    211,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_TX_SP1_3_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_SP1_4
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_SP1_4_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_SP1_4_CFGSP1_4_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_SP1_4_REG = 
{
    "XXV_PCS_TX_SP1_4",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_SP1_4 Register",
    "This register sets the sync patterns",
#endif
    WAN_PCS0_XXV_PCS_TX_SP1_4_REG_OFFSET,
    0,
    0,
    212,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_TX_SP1_4_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_SP1_5
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_SP1_5_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_SP1_5_CFGSP1_5_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_SP1_5_REG = 
{
    "XXV_PCS_TX_SP1_5",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_SP1_5 Register",
    "This register sets the sync patterns",
#endif
    WAN_PCS0_XXV_PCS_TX_SP1_5_REG_OFFSET,
    0,
    0,
    213,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_TX_SP1_5_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_SP1_6
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_SP1_6_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_SP1_6_CFGSP1_6_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_SP1_6_REG = 
{
    "XXV_PCS_TX_SP1_6",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_SP1_6 Register",
    "This register sets the sync patterns",
#endif
    WAN_PCS0_XXV_PCS_TX_SP1_6_REG_OFFSET,
    0,
    0,
    214,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_TX_SP1_6_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_SP1_7
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_SP1_7_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_SP1_7_CFGSP1_7_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_SP1_7_REG = 
{
    "XXV_PCS_TX_SP1_7",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_SP1_7 Register",
    "This register sets the sync patterns",
#endif
    WAN_PCS0_XXV_PCS_TX_SP1_7_REG_OFFSET,
    0,
    0,
    215,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_TX_SP1_7_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_SP1_8
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_SP1_8_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_SP1_8_CFGSP1_8_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_SP1_8_REG = 
{
    "XXV_PCS_TX_SP1_8",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_SP1_8 Register",
    "This register sets the sync patterns",
#endif
    WAN_PCS0_XXV_PCS_TX_SP1_8_REG_OFFSET,
    0,
    0,
    216,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_TX_SP1_8_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_SP1_9
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_SP1_9_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_SP1_9_RESERVED0_FIELD,
    &WAN_PCS0_XXV_PCS_TX_SP1_9_CFGSP1_INV_FIELD,
    &WAN_PCS0_XXV_PCS_TX_SP1_9_CFGSP1_9_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_SP1_9_REG = 
{
    "XXV_PCS_TX_SP1_9",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_SP1_9 Register",
    "This register sets the sync patterns",
#endif
    WAN_PCS0_XXV_PCS_TX_SP1_9_REG_OFFSET,
    0,
    0,
    217,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    WAN_PCS0_XXV_PCS_TX_SP1_9_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_SP2_1
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_SP2_1_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_SP2_1_CFGSP2_1_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_SP2_1_REG = 
{
    "XXV_PCS_TX_SP2_1",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_SP2_1 Register",
    "This register sets the sync patterns",
#endif
    WAN_PCS0_XXV_PCS_TX_SP2_1_REG_OFFSET,
    0,
    0,
    218,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_TX_SP2_1_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_SP2_2
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_SP2_2_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_SP2_2_CFGSP2_2_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_SP2_2_REG = 
{
    "XXV_PCS_TX_SP2_2",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_SP2_2 Register",
    "This register sets the sync patterns",
#endif
    WAN_PCS0_XXV_PCS_TX_SP2_2_REG_OFFSET,
    0,
    0,
    219,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_TX_SP2_2_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_SP2_3
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_SP2_3_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_SP2_3_CFGSP2_3_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_SP2_3_REG = 
{
    "XXV_PCS_TX_SP2_3",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_SP2_3 Register",
    "This register sets the sync patterns",
#endif
    WAN_PCS0_XXV_PCS_TX_SP2_3_REG_OFFSET,
    0,
    0,
    220,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_TX_SP2_3_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_SP2_4
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_SP2_4_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_SP2_4_CFGSP2_4_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_SP2_4_REG = 
{
    "XXV_PCS_TX_SP2_4",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_SP2_4 Register",
    "This register sets the sync patterns",
#endif
    WAN_PCS0_XXV_PCS_TX_SP2_4_REG_OFFSET,
    0,
    0,
    221,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_TX_SP2_4_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_SP2_5
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_SP2_5_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_SP2_5_CFGSP2_5_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_SP2_5_REG = 
{
    "XXV_PCS_TX_SP2_5",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_SP2_5 Register",
    "This register sets the sync patterns",
#endif
    WAN_PCS0_XXV_PCS_TX_SP2_5_REG_OFFSET,
    0,
    0,
    222,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_TX_SP2_5_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_SP2_6
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_SP2_6_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_SP2_6_CFGSP2_6_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_SP2_6_REG = 
{
    "XXV_PCS_TX_SP2_6",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_SP2_6 Register",
    "This register sets the sync patterns",
#endif
    WAN_PCS0_XXV_PCS_TX_SP2_6_REG_OFFSET,
    0,
    0,
    223,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_TX_SP2_6_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_SP2_7
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_SP2_7_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_SP2_7_CFGSP2_7_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_SP2_7_REG = 
{
    "XXV_PCS_TX_SP2_7",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_SP2_7 Register",
    "This register sets the sync patterns",
#endif
    WAN_PCS0_XXV_PCS_TX_SP2_7_REG_OFFSET,
    0,
    0,
    224,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_TX_SP2_7_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_SP2_8
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_SP2_8_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_SP2_8_CFGSP2_8_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_SP2_8_REG = 
{
    "XXV_PCS_TX_SP2_8",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_SP2_8 Register",
    "This register sets the sync patterns",
#endif
    WAN_PCS0_XXV_PCS_TX_SP2_8_REG_OFFSET,
    0,
    0,
    225,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_TX_SP2_8_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_SP2_9
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_SP2_9_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_SP2_9_RESERVED0_FIELD,
    &WAN_PCS0_XXV_PCS_TX_SP2_9_CFGSP2_INV_FIELD,
    &WAN_PCS0_XXV_PCS_TX_SP2_9_CFGSP2_9_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_SP2_9_REG = 
{
    "XXV_PCS_TX_SP2_9",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_SP2_9 Register",
    "This register sets the sync patterns",
#endif
    WAN_PCS0_XXV_PCS_TX_SP2_9_REG_OFFSET,
    0,
    0,
    226,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    WAN_PCS0_XXV_PCS_TX_SP2_9_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_BD_1
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_BD_1_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_BD_1_CFGBD_1_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_BD_1_REG = 
{
    "XXV_PCS_TX_BD_1",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_BD_1 Register",
    "This register sets the burst delimitter patterns",
#endif
    WAN_PCS0_XXV_PCS_TX_BD_1_REG_OFFSET,
    0,
    0,
    227,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_TX_BD_1_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_BD_2
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_BD_2_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_BD_2_CFGBD_2_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_BD_2_REG = 
{
    "XXV_PCS_TX_BD_2",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_BD_2 Register",
    "This register sets the burst delimitter patterns",
#endif
    WAN_PCS0_XXV_PCS_TX_BD_2_REG_OFFSET,
    0,
    0,
    228,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_TX_BD_2_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_BD_3
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_BD_3_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_BD_3_CFGBD_3_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_BD_3_REG = 
{
    "XXV_PCS_TX_BD_3",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_BD_3 Register",
    "This register sets the burst delimitter patterns",
#endif
    WAN_PCS0_XXV_PCS_TX_BD_3_REG_OFFSET,
    0,
    0,
    229,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_TX_BD_3_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_BD_4
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_BD_4_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_BD_4_CFGBD_4_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_BD_4_REG = 
{
    "XXV_PCS_TX_BD_4",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_BD_4 Register",
    "This register sets the burst delimitter patterns",
#endif
    WAN_PCS0_XXV_PCS_TX_BD_4_REG_OFFSET,
    0,
    0,
    230,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_TX_BD_4_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_BD_5
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_BD_5_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_BD_5_CFGBD_5_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_BD_5_REG = 
{
    "XXV_PCS_TX_BD_5",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_BD_5 Register",
    "This register sets the burst delimitter patterns",
#endif
    WAN_PCS0_XXV_PCS_TX_BD_5_REG_OFFSET,
    0,
    0,
    231,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_TX_BD_5_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_BD_6
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_BD_6_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_BD_6_CFGBD_6_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_BD_6_REG = 
{
    "XXV_PCS_TX_BD_6",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_BD_6 Register",
    "This register sets the burst delimitter patterns",
#endif
    WAN_PCS0_XXV_PCS_TX_BD_6_REG_OFFSET,
    0,
    0,
    232,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_TX_BD_6_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_BD_7
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_BD_7_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_BD_7_CFGBD_7_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_BD_7_REG = 
{
    "XXV_PCS_TX_BD_7",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_BD_7 Register",
    "This register sets the burst delimitter patterns",
#endif
    WAN_PCS0_XXV_PCS_TX_BD_7_REG_OFFSET,
    0,
    0,
    233,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_TX_BD_7_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_BD_8
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_BD_8_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_BD_8_CFGBD_8_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_BD_8_REG = 
{
    "XXV_PCS_TX_BD_8",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_BD_8 Register",
    "This register sets the burst delimitter patterns",
#endif
    WAN_PCS0_XXV_PCS_TX_BD_8_REG_OFFSET,
    0,
    0,
    234,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_TX_BD_8_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_BD_9
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_BD_9_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_BD_9_RESERVED0_FIELD,
    &WAN_PCS0_XXV_PCS_TX_BD_9_CFGBD_INV_FIELD,
    &WAN_PCS0_XXV_PCS_TX_BD_9_CFGBD_9_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_BD_9_REG = 
{
    "XXV_PCS_TX_BD_9",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_BD_9 Register",
    "This register sets the burst delimitter patterns",
#endif
    WAN_PCS0_XXV_PCS_TX_BD_9_REG_OFFSET,
    0,
    0,
    235,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    WAN_PCS0_XXV_PCS_TX_BD_9_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_EBD_1
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_EBD_1_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_EBD_1_CFGEBD_1_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_EBD_1_REG = 
{
    "XXV_PCS_TX_EBD_1",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_EBD_1 Register",
    "This register sets the end-of-burst delimitter patterns",
#endif
    WAN_PCS0_XXV_PCS_TX_EBD_1_REG_OFFSET,
    0,
    0,
    236,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_TX_EBD_1_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_EBD_2
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_EBD_2_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_EBD_2_CFGEBD_2_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_EBD_2_REG = 
{
    "XXV_PCS_TX_EBD_2",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_EBD_2 Register",
    "This register sets the end-of-burst delimitter patterns",
#endif
    WAN_PCS0_XXV_PCS_TX_EBD_2_REG_OFFSET,
    0,
    0,
    237,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_TX_EBD_2_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_EBD_3
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_EBD_3_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_EBD_3_CFGEBD_3_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_EBD_3_REG = 
{
    "XXV_PCS_TX_EBD_3",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_EBD_3 Register",
    "This register sets the end-of-burst delimitter patterns",
#endif
    WAN_PCS0_XXV_PCS_TX_EBD_3_REG_OFFSET,
    0,
    0,
    238,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_TX_EBD_3_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_EBD_4
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_EBD_4_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_EBD_4_CFGEBD_4_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_EBD_4_REG = 
{
    "XXV_PCS_TX_EBD_4",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_EBD_4 Register",
    "This register sets the end-of-burst delimitter patterns",
#endif
    WAN_PCS0_XXV_PCS_TX_EBD_4_REG_OFFSET,
    0,
    0,
    239,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_TX_EBD_4_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_EBD_5
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_EBD_5_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_EBD_5_CFGEBD_5_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_EBD_5_REG = 
{
    "XXV_PCS_TX_EBD_5",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_EBD_5 Register",
    "This register sets the end-of-burst delimitter patterns",
#endif
    WAN_PCS0_XXV_PCS_TX_EBD_5_REG_OFFSET,
    0,
    0,
    240,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_TX_EBD_5_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_EBD_6
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_EBD_6_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_EBD_6_CFGEBD_6_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_EBD_6_REG = 
{
    "XXV_PCS_TX_EBD_6",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_EBD_6 Register",
    "This register sets the end-of-burst delimitter patterns",
#endif
    WAN_PCS0_XXV_PCS_TX_EBD_6_REG_OFFSET,
    0,
    0,
    241,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_TX_EBD_6_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_EBD_7
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_EBD_7_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_EBD_7_CFGEBD_7_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_EBD_7_REG = 
{
    "XXV_PCS_TX_EBD_7",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_EBD_7 Register",
    "This register sets the end-of-burst delimitter patterns",
#endif
    WAN_PCS0_XXV_PCS_TX_EBD_7_REG_OFFSET,
    0,
    0,
    242,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_TX_EBD_7_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_EBD_8
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_EBD_8_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_EBD_8_CFGEBD_8_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_EBD_8_REG = 
{
    "XXV_PCS_TX_EBD_8",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_EBD_8 Register",
    "This register sets the end-of-burst delimitter patterns",
#endif
    WAN_PCS0_XXV_PCS_TX_EBD_8_REG_OFFSET,
    0,
    0,
    243,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_TX_EBD_8_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_EBD_9
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_EBD_9_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_EBD_9_RESERVED0_FIELD,
    &WAN_PCS0_XXV_PCS_TX_EBD_9_CFGEBD_INV_FIELD,
    &WAN_PCS0_XXV_PCS_TX_EBD_9_CFGEBD_9_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_EBD_9_REG = 
{
    "XXV_PCS_TX_EBD_9",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_EBD_9 Register",
    "This register sets the end-of-burst delimitter patterns",
#endif
    WAN_PCS0_XXV_PCS_TX_EBD_9_REG_OFFSET,
    0,
    0,
    244,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    WAN_PCS0_XXV_PCS_TX_EBD_9_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_IBI_1
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_IBI_1_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_IBI_1_CFGIBI_1_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_IBI_1_REG = 
{
    "XXV_PCS_TX_IBI_1",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_IBI_1 Register",
    "This register sets the inter-burst IDLE patterns",
#endif
    WAN_PCS0_XXV_PCS_TX_IBI_1_REG_OFFSET,
    0,
    0,
    245,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_TX_IBI_1_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_IBI_2
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_IBI_2_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_IBI_2_CFGIBI_2_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_IBI_2_REG = 
{
    "XXV_PCS_TX_IBI_2",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_IBI_2 Register",
    "This register sets the inter-burst IDLE patterns",
#endif
    WAN_PCS0_XXV_PCS_TX_IBI_2_REG_OFFSET,
    0,
    0,
    246,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_TX_IBI_2_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_IBI_3
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_IBI_3_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_IBI_3_CFGIBI_3_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_IBI_3_REG = 
{
    "XXV_PCS_TX_IBI_3",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_IBI_3 Register",
    "This register sets the inter-burst IDLE patterns",
#endif
    WAN_PCS0_XXV_PCS_TX_IBI_3_REG_OFFSET,
    0,
    0,
    247,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_TX_IBI_3_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_IBI_4
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_IBI_4_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_IBI_4_CFGIBI_4_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_IBI_4_REG = 
{
    "XXV_PCS_TX_IBI_4",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_IBI_4 Register",
    "This register sets the inter-burst IDLE patterns",
#endif
    WAN_PCS0_XXV_PCS_TX_IBI_4_REG_OFFSET,
    0,
    0,
    248,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_TX_IBI_4_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_IBI_5
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_IBI_5_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_IBI_5_CFGIBI_5_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_IBI_5_REG = 
{
    "XXV_PCS_TX_IBI_5",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_IBI_5 Register",
    "This register sets the inter-burst IDLE patterns",
#endif
    WAN_PCS0_XXV_PCS_TX_IBI_5_REG_OFFSET,
    0,
    0,
    249,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_TX_IBI_5_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_IBI_6
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_IBI_6_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_IBI_6_CFGIBI_6_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_IBI_6_REG = 
{
    "XXV_PCS_TX_IBI_6",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_IBI_6 Register",
    "This register sets the inter-burst IDLE patterns",
#endif
    WAN_PCS0_XXV_PCS_TX_IBI_6_REG_OFFSET,
    0,
    0,
    250,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_TX_IBI_6_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_IBI_7
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_IBI_7_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_IBI_7_CFGIBI_7_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_IBI_7_REG = 
{
    "XXV_PCS_TX_IBI_7",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_IBI_7 Register",
    "This register sets the inter-burst IDLE patterns",
#endif
    WAN_PCS0_XXV_PCS_TX_IBI_7_REG_OFFSET,
    0,
    0,
    251,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_TX_IBI_7_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_IBI_8
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_IBI_8_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_IBI_8_CFGIBI_8_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_IBI_8_REG = 
{
    "XXV_PCS_TX_IBI_8",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_IBI_8 Register",
    "This register sets the inter-burst IDLE patterns",
#endif
    WAN_PCS0_XXV_PCS_TX_IBI_8_REG_OFFSET,
    0,
    0,
    252,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_TX_IBI_8_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_IBI_9
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_IBI_9_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_IBI_9_RESERVED0_FIELD,
    &WAN_PCS0_XXV_PCS_TX_IBI_9_CFGIBI_INV_FIELD,
    &WAN_PCS0_XXV_PCS_TX_IBI_9_CFGIBI_9_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_IBI_9_REG = 
{
    "XXV_PCS_TX_IBI_9",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_IBI_9 Register",
    "This register sets the inter-burst IDLE patterns",
#endif
    WAN_PCS0_XXV_PCS_TX_IBI_9_REG_OFFSET,
    0,
    0,
    253,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    WAN_PCS0_XXV_PCS_TX_IBI_9_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_MARKER_1
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_MARKER_1_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_MARKER_1_CFGMARKER_1_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_MARKER_1_REG = 
{
    "XXV_PCS_TX_MARKER_1",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_MARKER_1 Register",
    "This register sets the Cl.91 Marker patterns",
#endif
    WAN_PCS0_XXV_PCS_TX_MARKER_1_REG_OFFSET,
    0,
    0,
    254,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_TX_MARKER_1_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_MARKER_2
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_MARKER_2_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_MARKER_2_CFGMARKER_2_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_MARKER_2_REG = 
{
    "XXV_PCS_TX_MARKER_2",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_MARKER_2 Register",
    "This register sets the Cl.91 Marker patterns",
#endif
    WAN_PCS0_XXV_PCS_TX_MARKER_2_REG_OFFSET,
    0,
    0,
    255,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_TX_MARKER_2_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_MARKER_3
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_MARKER_3_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_MARKER_3_CFGMARKER_3_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_MARKER_3_REG = 
{
    "XXV_PCS_TX_MARKER_3",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_MARKER_3 Register",
    "This register sets the Cl.91 Marker patterns",
#endif
    WAN_PCS0_XXV_PCS_TX_MARKER_3_REG_OFFSET,
    0,
    0,
    256,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_TX_MARKER_3_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_MARKER_4
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_MARKER_4_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_MARKER_4_CFGMARKER_4_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_MARKER_4_REG = 
{
    "XXV_PCS_TX_MARKER_4",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_MARKER_4 Register",
    "This register sets the Cl.91 Marker patterns",
#endif
    WAN_PCS0_XXV_PCS_TX_MARKER_4_REG_OFFSET,
    0,
    0,
    257,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_TX_MARKER_4_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_MARKER_5
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_MARKER_5_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_MARKER_5_CFGMARKER_5_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_MARKER_5_REG = 
{
    "XXV_PCS_TX_MARKER_5",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_MARKER_5 Register",
    "This register sets the Cl.91 Marker patterns",
#endif
    WAN_PCS0_XXV_PCS_TX_MARKER_5_REG_OFFSET,
    0,
    0,
    258,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_TX_MARKER_5_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_MARKER_6
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_MARKER_6_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_MARKER_6_CFGMARKER_6_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_MARKER_6_REG = 
{
    "XXV_PCS_TX_MARKER_6",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_MARKER_6 Register",
    "This register sets the Cl.91 Marker patterns",
#endif
    WAN_PCS0_XXV_PCS_TX_MARKER_6_REG_OFFSET,
    0,
    0,
    259,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_TX_MARKER_6_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_MARKER_7
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_MARKER_7_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_MARKER_7_CFGMARKER_7_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_MARKER_7_REG = 
{
    "XXV_PCS_TX_MARKER_7",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_MARKER_7 Register",
    "This register sets the Cl.91 Marker patterns",
#endif
    WAN_PCS0_XXV_PCS_TX_MARKER_7_REG_OFFSET,
    0,
    0,
    260,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_TX_MARKER_7_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_MARKER_8
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_MARKER_8_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_MARKER_8_CFGMARKER_8_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_MARKER_8_REG = 
{
    "XXV_PCS_TX_MARKER_8",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_MARKER_8 Register",
    "This register sets the Cl.91 Marker patterns",
#endif
    WAN_PCS0_XXV_PCS_TX_MARKER_8_REG_OFFSET,
    0,
    0,
    261,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_TX_MARKER_8_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_MARKER_9
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_MARKER_9_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_MARKER_9_RESERVED0_FIELD,
    &WAN_PCS0_XXV_PCS_TX_MARKER_9_CFGMARKER_9_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_MARKER_9_REG = 
{
    "XXV_PCS_TX_MARKER_9",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_MARKER_9 Register",
    "This register sets the Cl.91 Marker patterns",
#endif
    WAN_PCS0_XXV_PCS_TX_MARKER_9_REG_OFFSET,
    0,
    0,
    262,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    WAN_PCS0_XXV_PCS_TX_MARKER_9_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_LDPC_CTL
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_LDPC_CTL_FIELDS[] =
{
    &WAN_PCS0_XXV_LDPC_CTL_RESERVED0_FIELD,
    &WAN_PCS0_XXV_LDPC_CTL_CFG_XXV_LDPC_ENC_BYPASS_FULL_ITLVR_FIELD,
    &WAN_PCS0_XXV_LDPC_CTL_CFG_XXV_LDPC_ENC_BYPASS_USER_DITLVR_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_LDPC_CTL_REG = 
{
    "XXV_LDPC_CTL",
#if RU_INCLUDE_DESC
    "XXV_LDPC_CTL Register",
    "",
#endif
    WAN_PCS0_XXV_LDPC_CTL_REG_OFFSET,
    0,
    0,
    263,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    WAN_PCS0_XXV_LDPC_CTL_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_SPARE_0
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_SPARE_0_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_SPARE_0_CFG_XXV_PCS_SPARE_REGS_0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_SPARE_0_REG = 
{
    "XXV_PCS_SPARE_0",
#if RU_INCLUDE_DESC
    "XXV_PCS_SPARE_0 Register",
    "XXV PCS Spare read write register 0.",
#endif
    WAN_PCS0_XXV_PCS_SPARE_0_REG_OFFSET,
    0,
    0,
    264,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_SPARE_0_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_SPARE_1
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_SPARE_1_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_SPARE_1_CFG_XXV_PCS_SPARE_REGS_1_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_SPARE_1_REG = 
{
    "XXV_PCS_SPARE_1",
#if RU_INCLUDE_DESC
    "XXV_PCS_SPARE_1 Register",
    "XXV PCS Spare read write register 1.",
#endif
    WAN_PCS0_XXV_PCS_SPARE_1_REG_OFFSET,
    0,
    0,
    265,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_SPARE_1_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_RX_FRMR_STATUS
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_RX_FRMR_STATUS_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_RX_FRMR_STATUS_RESERVED0_FIELD,
    &WAN_PCS0_XXV_PCS_RX_FRMR_STATUS_RX_FRMR_ALIGNMENT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_RX_FRMR_STATUS_REG = 
{
    "XXV_PCS_RX_FRMR_STATUS",
#if RU_INCLUDE_DESC
    "XXV_PCS_RX_FRMR_STATUS Register",
    "RX PON framer status",
#endif
    WAN_PCS0_XXV_PCS_RX_FRMR_STATUS_REG_OFFSET,
    0,
    0,
    266,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    WAN_PCS0_XXV_PCS_RX_FRMR_STATUS_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_RX_SDB_CNT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_RX_SDB_CNT_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_RX_SDB_CNT_SBD_FOUND_CNT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_RX_SDB_CNT_REG = 
{
    "XXV_PCS_RX_SDB_CNT",
#if RU_INCLUDE_DESC
    "XXV_PCS_RX_SDB_CNT Register",
    "Count the number of start of burst delimiters detected.",
#endif
    WAN_PCS0_XXV_PCS_RX_SDB_CNT_REG_OFFSET,
    0,
    0,
    267,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_RX_SDB_CNT_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_RX_EDB_CNT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_RX_EDB_CNT_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_RX_EDB_CNT_EBD_FOUND_CNT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_RX_EDB_CNT_REG = 
{
    "XXV_PCS_RX_EDB_CNT",
#if RU_INCLUDE_DESC
    "XXV_PCS_RX_EDB_CNT Register",
    "Count the number of end of burst delimiters detected.",
#endif
    WAN_PCS0_XXV_PCS_RX_EDB_CNT_REG_OFFSET,
    0,
    0,
    268,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_RX_EDB_CNT_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_RX_FRMR_CNT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_RX_FRMR_CNT_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_RX_FRMR_CNT_LDPC_PERSIST_DECODE_FAIL_CNT_FIELD,
    &WAN_PCS0_XXV_PCS_RX_FRMR_CNT_BE_TERM_CNT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_RX_FRMR_CNT_REG = 
{
    "XXV_PCS_RX_FRMR_CNT",
#if RU_INCLUDE_DESC
    "XXV_PCS_RX_FRMR_CNT Register",
    "Count the number of times the burst enable terminated a burst",
#endif
    WAN_PCS0_XXV_PCS_RX_FRMR_CNT_REG_OFFSET,
    0,
    0,
    269,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    WAN_PCS0_XXV_PCS_RX_FRMR_CNT_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_RX_FEC_CNT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_RX_FEC_CNT_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_RX_FEC_CNT_LDPC_FAIL_CNT_FIELD,
    &WAN_PCS0_XXV_PCS_RX_FEC_CNT_LDPC_PASS_CNT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_RX_FEC_CNT_REG = 
{
    "XXV_PCS_RX_FEC_CNT",
#if RU_INCLUDE_DESC
    "XXV_PCS_RX_FEC_CNT Register",
    "Count the number of times the burst enable terminated a burst",
#endif
    WAN_PCS0_XXV_PCS_RX_FEC_CNT_REG_OFFSET,
    0,
    0,
    270,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    WAN_PCS0_XXV_PCS_RX_FEC_CNT_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_LLS_CTRL
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_LLS_CTRL_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_LLS_CTRL_LLSTXDONE_FIELD,
    &WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSTXRPT_FIELD,
    &WAN_PCS0_XXV_PCS_TX_LLS_CTRL_RESERVED0_FIELD,
    &WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSSUBTRACTOFFSET_FIELD,
    &WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSUSETS64_FIELD,
    &WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSUSETS48_FIELD,
    &WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSPPSEN_FIELD,
    &WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSTSUPDATE_FIELD,
    &WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSCTCIDLEHDR_FIELD,
    &WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSCTCIDLETSHDR_FIELD,
    &WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSCTCPREHDR_FIELD,
    &WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSCTCPRETSHDR_FIELD,
    &WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSORDEREDSETTX_FIELD,
    &WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSAMCCTX_FIELD,
    &WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSTIMESTAMPTX_FIELD,
    &WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSTXPRE_FIELD,
    &WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSTXPREODD_FIELD,
    &WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSTXIDLE_FIELD,
    &WAN_PCS0_XXV_PCS_TX_LLS_CTRL_CFGLLSTXALWAYS_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_LLS_CTRL_REG = 
{
    "XXV_PCS_TX_LLS_CTRL",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_LLS_CTRL Register",
    "XXV PCS TX Link Level Signalling",
#endif
    WAN_PCS0_XXV_PCS_TX_LLS_CTRL_REG_OFFSET,
    0,
    0,
    271,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    19,
    WAN_PCS0_XXV_PCS_TX_LLS_CTRL_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_LLS_DATA0
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_LLS_DATA0_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_LLS_DATA0_CFGLLSMSGDATA0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_LLS_DATA0_REG = 
{
    "XXV_PCS_TX_LLS_DATA0",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_LLS_DATA0 Register",
    "XXV PCS TX Link Level Signalling data",
#endif
    WAN_PCS0_XXV_PCS_TX_LLS_DATA0_REG_OFFSET,
    0,
    0,
    272,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_TX_LLS_DATA0_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_LLS_DATA1
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_LLS_DATA1_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_LLS_DATA1_CFGLLSMSGDATA1_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_LLS_DATA1_REG = 
{
    "XXV_PCS_TX_LLS_DATA1",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_LLS_DATA1 Register",
    "XXV PCS TX Link Level Signalling data",
#endif
    WAN_PCS0_XXV_PCS_TX_LLS_DATA1_REG_OFFSET,
    0,
    0,
    273,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_TX_LLS_DATA1_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_LLS_RATE
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_LLS_RATE_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_LLS_RATE_RESERVED0_FIELD,
    &WAN_PCS0_XXV_PCS_TX_LLS_RATE_CFGLLSMSGRATE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_LLS_RATE_REG = 
{
    "XXV_PCS_TX_LLS_RATE",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_LLS_RATE Register",
    "XXV PCS TX Link Level Signalling output rate",
#endif
    WAN_PCS0_XXV_PCS_TX_LLS_RATE_REG_OFFSET,
    0,
    0,
    274,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    WAN_PCS0_XXV_PCS_TX_LLS_RATE_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_LLS_OFFSET_LOW
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_LLS_OFFSET_LOW_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_LLS_OFFSET_LOW_CFGLLSOFFSET_LOW_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_LLS_OFFSET_LOW_REG = 
{
    "XXV_PCS_TX_LLS_OFFSET_LOW",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_LLS_OFFSET_LOW Register",
    "XXV PCS timestamp adjustment",
#endif
    WAN_PCS0_XXV_PCS_TX_LLS_OFFSET_LOW_REG_OFFSET,
    0,
    0,
    275,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_TX_LLS_OFFSET_LOW_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_LLS_OFFSET_HIGH
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_LLS_OFFSET_HIGH_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_LLS_OFFSET_HIGH_CFGLLSOFFSET_HIGH_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_LLS_OFFSET_HIGH_REG = 
{
    "XXV_PCS_TX_LLS_OFFSET_HIGH",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_LLS_OFFSET_HIGH Register",
    "XXV PCS timestamp adjustment",
#endif
    WAN_PCS0_XXV_PCS_TX_LLS_OFFSET_HIGH_REG_OFFSET,
    0,
    0,
    276,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_TX_LLS_OFFSET_HIGH_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_LLS_TIMESTAMP
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_LLS_TIMESTAMP_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_LLS_TIMESTAMP_TIMESTAMPTX_FIELD,
    &WAN_PCS0_XXV_PCS_TX_LLS_TIMESTAMP_TIMESTAMPRX_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_LLS_TIMESTAMP_REG = 
{
    "XXV_PCS_TX_LLS_TIMESTAMP",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_LLS_TIMESTAMP Register",
    "XXV PCS timestamp",
#endif
    WAN_PCS0_XXV_PCS_TX_LLS_TIMESTAMP_REG_OFFSET,
    0,
    0,
    277,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    WAN_PCS0_XXV_PCS_TX_LLS_TIMESTAMP_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_LLS_TX_TS64_LOW
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_LLS_TX_TS64_LOW_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_LLS_TX_TS64_LOW_TIMESTAMPTXTS_L_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_LLS_TX_TS64_LOW_REG = 
{
    "XXV_PCS_TX_LLS_TX_TS64_LOW",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_LLS_TX_TS64_LOW Register",
    "XXV PCS TX Link Level Signalling",
#endif
    WAN_PCS0_XXV_PCS_TX_LLS_TX_TS64_LOW_REG_OFFSET,
    0,
    0,
    278,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_TX_LLS_TX_TS64_LOW_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_LLS_TX_TS64_HIGH
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_LLS_TX_TS64_HIGH_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_LLS_TX_TS64_HIGH_TIMESTAMPTXTS_H_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_LLS_TX_TS64_HIGH_REG = 
{
    "XXV_PCS_TX_LLS_TX_TS64_HIGH",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_LLS_TX_TS64_HIGH Register",
    "XXV PCS TX Link Level Signalling",
#endif
    WAN_PCS0_XXV_PCS_TX_LLS_TX_TS64_HIGH_REG_OFFSET,
    0,
    0,
    279,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_TX_LLS_TX_TS64_HIGH_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_LLS_RX_TS64_LOW
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_LLS_RX_TS64_LOW_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_LLS_RX_TS64_LOW_TIMESTAMPRXTS_L_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_LLS_RX_TS64_LOW_REG = 
{
    "XXV_PCS_TX_LLS_RX_TS64_LOW",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_LLS_RX_TS64_LOW Register",
    "XXV PCS RX Link Level Signalling",
#endif
    WAN_PCS0_XXV_PCS_TX_LLS_RX_TS64_LOW_REG_OFFSET,
    0,
    0,
    280,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_TX_LLS_RX_TS64_LOW_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_LLS_RX_TS64_HIGH
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_LLS_RX_TS64_HIGH_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_LLS_RX_TS64_HIGH_TIMESTAMPRXTS_H_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_LLS_RX_TS64_HIGH_REG = 
{
    "XXV_PCS_TX_LLS_RX_TS64_HIGH",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_LLS_RX_TS64_HIGH Register",
    "XXV PCS RX Link Level Signalling",
#endif
    WAN_PCS0_XXV_PCS_TX_LLS_RX_TS64_HIGH_REG_OFFSET,
    0,
    0,
    281,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_TX_LLS_RX_TS64_HIGH_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_RX_LLS_CTRL
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_RX_LLS_CTRL_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_RX_LLS_CTRL_LLSMSGRXDATAVLD_FIELD,
    &WAN_PCS0_XXV_PCS_RX_LLS_CTRL_LLSMSGRXTSVLD_FIELD,
    &WAN_PCS0_XXV_PCS_RX_LLS_CTRL_LLSRXMSGEMPTY_FIELD,
    &WAN_PCS0_XXV_PCS_RX_LLS_CTRL_LLSRXMSGFULL_FIELD,
    &WAN_PCS0_XXV_PCS_RX_LLS_CTRL_RESERVED0_FIELD,
    &WAN_PCS0_XXV_PCS_RX_LLS_CTRL_CFGLLSORDEREDSETRX_FIELD,
    &WAN_PCS0_XXV_PCS_RX_LLS_CTRL_CFGLLSAMCCRX_FIELD,
    &WAN_PCS0_XXV_PCS_RX_LLS_CTRL_CFGLLSTIMESTAMPENRX_FIELD,
    &WAN_PCS0_XXV_PCS_RX_LLS_CTRL_CFGLLSMSGACK_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_RX_LLS_CTRL_REG = 
{
    "XXV_PCS_RX_LLS_CTRL",
#if RU_INCLUDE_DESC
    "XXV_PCS_RX_LLS_CTRL Register",
    "XXV PCS RX Link Level Signalling",
#endif
    WAN_PCS0_XXV_PCS_RX_LLS_CTRL_REG_OFFSET,
    0,
    0,
    282,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    9,
    WAN_PCS0_XXV_PCS_RX_LLS_CTRL_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_RX_LLS_DATA0
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_RX_LLS_DATA0_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_RX_LLS_DATA0_LLSMSGRXDATA0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_RX_LLS_DATA0_REG = 
{
    "XXV_PCS_RX_LLS_DATA0",
#if RU_INCLUDE_DESC
    "XXV_PCS_RX_LLS_DATA0 Register",
    "XXV PCS RX Link Level Signalling",
#endif
    WAN_PCS0_XXV_PCS_RX_LLS_DATA0_REG_OFFSET,
    0,
    0,
    283,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_RX_LLS_DATA0_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_RX_LLS_DATA1
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_RX_LLS_DATA1_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_RX_LLS_DATA1_LLSMSGRXDATA1_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_RX_LLS_DATA1_REG = 
{
    "XXV_PCS_RX_LLS_DATA1",
#if RU_INCLUDE_DESC
    "XXV_PCS_RX_LLS_DATA1 Register",
    "XXV PCS RX Link Level Signalling",
#endif
    WAN_PCS0_XXV_PCS_RX_LLS_DATA1_REG_OFFSET,
    0,
    0,
    284,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_RX_LLS_DATA1_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_TEST_GEN_CTL
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_TEST_GEN_CTL_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_TEST_GEN_CTL_RESERVED0_FIELD,
    &WAN_PCS0_XXV_PCS_TX_TEST_GEN_CTL_CFGXXVPCSTXTESTGENVLDDIS_FIELD,
    &WAN_PCS0_XXV_PCS_TX_TEST_GEN_CTL_CFGXXVPCSTXTESTGENEN_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_TEST_GEN_CTL_REG = 
{
    "XXV_PCS_TX_TEST_GEN_CTL",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_TEST_GEN_CTL Register",
    "Control for test pattern generation for type 1 and type 2 test pattern.",
#endif
    WAN_PCS0_XXV_PCS_TX_TEST_GEN_CTL_REG_OFFSET,
    0,
    0,
    285,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    WAN_PCS0_XXV_PCS_TX_TEST_GEN_CTL_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_TEST_GEN_SH
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_TEST_GEN_SH_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_TEST_GEN_SH_RESERVED0_FIELD,
    &WAN_PCS0_XXV_PCS_TX_TEST_GEN_SH_CFGXXVPCSTXTESTGENSH_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_TEST_GEN_SH_REG = 
{
    "XXV_PCS_TX_TEST_GEN_SH",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_TEST_GEN_SH Register",
    "SH for generation for type 1 and type 2 test pattern.",
#endif
    WAN_PCS0_XXV_PCS_TX_TEST_GEN_SH_REG_OFFSET,
    0,
    0,
    286,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    WAN_PCS0_XXV_PCS_TX_TEST_GEN_SH_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_TEST_GEN_SEED_LOW
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_TEST_GEN_SEED_LOW_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_TEST_GEN_SEED_LOW_CFGXXVPCSTXTESTGENSEEDLOW_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_TEST_GEN_SEED_LOW_REG = 
{
    "XXV_PCS_TX_TEST_GEN_SEED_LOW",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_TEST_GEN_SEED_LOW Register",
    "Seed for scrambler for generation for type 1 and type 2 test pattern.",
#endif
    WAN_PCS0_XXV_PCS_TX_TEST_GEN_SEED_LOW_REG_OFFSET,
    0,
    0,
    287,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_TX_TEST_GEN_SEED_LOW_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_TEST_GEN_SEED_HIGH
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_TEST_GEN_SEED_HIGH_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_TEST_GEN_SEED_HIGH_CFGXXVPCSTXTESTGENSEEDHIGH_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_TEST_GEN_SEED_HIGH_REG = 
{
    "XXV_PCS_TX_TEST_GEN_SEED_HIGH",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_TEST_GEN_SEED_HIGH Register",
    "Seed for scrambler for generation for type 1 and type 2 test pattern.",
#endif
    WAN_PCS0_XXV_PCS_TX_TEST_GEN_SEED_HIGH_REG_OFFSET,
    0,
    0,
    288,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_TX_TEST_GEN_SEED_HIGH_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_TEST_GEN_DATA_LOW
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_TEST_GEN_DATA_LOW_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_TEST_GEN_DATA_LOW_CFGXXVPCSTXTESTGENDATALOW_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_TEST_GEN_DATA_LOW_REG = 
{
    "XXV_PCS_TX_TEST_GEN_DATA_LOW",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_TEST_GEN_DATA_LOW Register",
    "Data for generation for type 1 and type 2 test pattern.",
#endif
    WAN_PCS0_XXV_PCS_TX_TEST_GEN_DATA_LOW_REG_OFFSET,
    0,
    0,
    289,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_TX_TEST_GEN_DATA_LOW_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_TX_TEST_GEN_DATA_HIGH
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_TX_TEST_GEN_DATA_HIGH_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_TX_TEST_GEN_DATA_HIGH_CFGXXVPCSTXTESTGENDATAHIGH_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_TX_TEST_GEN_DATA_HIGH_REG = 
{
    "XXV_PCS_TX_TEST_GEN_DATA_HIGH",
#if RU_INCLUDE_DESC
    "XXV_PCS_TX_TEST_GEN_DATA_HIGH Register",
    "Data for generation for type 1 and type 2 test pattern.",
#endif
    WAN_PCS0_XXV_PCS_TX_TEST_GEN_DATA_HIGH_REG_OFFSET,
    0,
    0,
    290,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_TX_TEST_GEN_DATA_HIGH_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_RX_TEST_CTL
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_RX_TEST_CTL_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_RX_TEST_CTL_RESERVED0_FIELD,
    &WAN_PCS0_XXV_PCS_RX_TEST_CTL_CFGXXVPCSRXTESTPSUDODETEN_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_RX_TEST_CTL_REG = 
{
    "XXV_PCS_RX_TEST_CTL",
#if RU_INCLUDE_DESC
    "XXV_PCS_RX_TEST_CTL Register",
    "Provides control over test circuits in XPCS RX.",
#endif
    WAN_PCS0_XXV_PCS_RX_TEST_CTL_REG_OFFSET,
    0,
    0,
    291,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    WAN_PCS0_XXV_PCS_RX_TEST_CTL_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_RX_PSUDO_STAT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_RX_PSUDO_STAT_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_RX_PSUDO_STAT_RESERVED0_FIELD,
    &WAN_PCS0_XXV_PCS_RX_PSUDO_STAT_XXVRXXTESTPSUDOTYPE_FIELD,
    &WAN_PCS0_XXV_PCS_RX_PSUDO_STAT_XXVRXXTESTPSUDOLOCK_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_RX_PSUDO_STAT_REG = 
{
    "XXV_PCS_RX_PSUDO_STAT",
#if RU_INCLUDE_DESC
    "XXV_PCS_RX_PSUDO_STAT Register",
    "Status for lock and type of lock in pattern detector.",
#endif
    WAN_PCS0_XXV_PCS_RX_PSUDO_STAT_REG_OFFSET,
    0,
    0,
    292,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    WAN_PCS0_XXV_PCS_RX_PSUDO_STAT_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_RX_PSUDO_ERR_CNT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_RX_PSUDO_ERR_CNT_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_RX_PSUDO_ERR_CNT_XXVRXXTESTPSUDOERRCNT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_RX_PSUDO_ERR_CNT_REG = 
{
    "XXV_PCS_RX_PSUDO_ERR_CNT",
#if RU_INCLUDE_DESC
    "XXV_PCS_RX_PSUDO_ERR_CNT Register",
    "Count the number of errors in test pattern 2 while in patter lock.",
#endif
    WAN_PCS0_XXV_PCS_RX_PSUDO_ERR_CNT_REG_OFFSET,
    0,
    0,
    293,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_RX_PSUDO_ERR_CNT_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_RX_TEST_PSUDO_PAT_SH
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_RX_TEST_PSUDO_PAT_SH_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_RX_TEST_PSUDO_PAT_SH_RESERVED0_FIELD,
    &WAN_PCS0_XXV_PCS_RX_TEST_PSUDO_PAT_SH_CFGXXVPCSRXTESTPSUDODETPATSH_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_RX_TEST_PSUDO_PAT_SH_REG = 
{
    "XXV_PCS_RX_TEST_PSUDO_PAT_SH",
#if RU_INCLUDE_DESC
    "XXV_PCS_RX_TEST_PSUDO_PAT_SH Register",
    "Provides control over test circuits in XPCS RX.",
#endif
    WAN_PCS0_XXV_PCS_RX_TEST_PSUDO_PAT_SH_REG_OFFSET,
    0,
    0,
    294,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    WAN_PCS0_XXV_PCS_RX_TEST_PSUDO_PAT_SH_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_RX_TEST_PSUDO_PAT1_LOW
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_RX_TEST_PSUDO_PAT1_LOW_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_RX_TEST_PSUDO_PAT1_LOW_CFGXXVPCSRXTESTPSUDODETPAT1LOW_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_RX_TEST_PSUDO_PAT1_LOW_REG = 
{
    "XXV_PCS_RX_TEST_PSUDO_PAT1_LOW",
#if RU_INCLUDE_DESC
    "XXV_PCS_RX_TEST_PSUDO_PAT1_LOW Register",
    "Provides control over test circuits in XPCS RX.",
#endif
    WAN_PCS0_XXV_PCS_RX_TEST_PSUDO_PAT1_LOW_REG_OFFSET,
    0,
    0,
    295,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_RX_TEST_PSUDO_PAT1_LOW_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_RX_TEST_PSUDO_PAT1_HIGH
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_RX_TEST_PSUDO_PAT1_HIGH_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_RX_TEST_PSUDO_PAT1_HIGH_CFGXXVPCSRXTESTPSUDODETPAT1HIGH_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_RX_TEST_PSUDO_PAT1_HIGH_REG = 
{
    "XXV_PCS_RX_TEST_PSUDO_PAT1_HIGH",
#if RU_INCLUDE_DESC
    "XXV_PCS_RX_TEST_PSUDO_PAT1_HIGH Register",
    "Provides control over test circuits in XPCS RX.",
#endif
    WAN_PCS0_XXV_PCS_RX_TEST_PSUDO_PAT1_HIGH_REG_OFFSET,
    0,
    0,
    296,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_RX_TEST_PSUDO_PAT1_HIGH_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_RX_TEST_PSUDO_PAT2_LOW
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_RX_TEST_PSUDO_PAT2_LOW_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_RX_TEST_PSUDO_PAT2_LOW_CFGXXVPCSRXTESTPSUDODETPAT2LOW_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_RX_TEST_PSUDO_PAT2_LOW_REG = 
{
    "XXV_PCS_RX_TEST_PSUDO_PAT2_LOW",
#if RU_INCLUDE_DESC
    "XXV_PCS_RX_TEST_PSUDO_PAT2_LOW Register",
    "Provides control over test circuits in XPCS RX.",
#endif
    WAN_PCS0_XXV_PCS_RX_TEST_PSUDO_PAT2_LOW_REG_OFFSET,
    0,
    0,
    297,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_RX_TEST_PSUDO_PAT2_LOW_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_RX_TEST_PSUDO_PAT2_HIGH
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_RX_TEST_PSUDO_PAT2_HIGH_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_RX_TEST_PSUDO_PAT2_HIGH_CFGXXVPCSRXTESTPSUDODETPAT2HIGH_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_RX_TEST_PSUDO_PAT2_HIGH_REG = 
{
    "XXV_PCS_RX_TEST_PSUDO_PAT2_HIGH",
#if RU_INCLUDE_DESC
    "XXV_PCS_RX_TEST_PSUDO_PAT2_HIGH Register",
    "Provides control over test circuits in XPCS RX.",
#endif
    WAN_PCS0_XXV_PCS_RX_TEST_PSUDO_PAT2_HIGH_REG_OFFSET,
    0,
    0,
    298,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_RX_TEST_PSUDO_PAT2_HIGH_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_ERR0_INJECT_CNT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_ERR0_INJECT_CNT_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_ERR0_INJECT_CNT_XXVPCSERR0INJECTCNT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_ERR0_INJECT_CNT_REG = 
{
    "XXV_PCS_ERR0_INJECT_CNT",
#if RU_INCLUDE_DESC
    "XXV_PCS_ERR0_INJECT_CNT Register",
    "Count of errored 0's inserted by test logic.",
#endif
    WAN_PCS0_XXV_PCS_ERR0_INJECT_CNT_REG_OFFSET,
    0,
    0,
    299,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_ERR0_INJECT_CNT_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_ERR1_INJECT_CNT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_ERR1_INJECT_CNT_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_ERR1_INJECT_CNT_XXVPCSERR1INJECTCNT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_ERR1_INJECT_CNT_REG = 
{
    "XXV_PCS_ERR1_INJECT_CNT",
#if RU_INCLUDE_DESC
    "XXV_PCS_ERR1_INJECT_CNT Register",
    "Count of errored 1's inserted by test logic.",
#endif
    WAN_PCS0_XXV_PCS_ERR1_INJECT_CNT_REG_OFFSET,
    0,
    0,
    300,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_PCS0_XXV_PCS_ERR1_INJECT_CNT_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_PCS0_XXV_PCS_RX_BM_FRMR_ROGUE_ONU_DETECT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_PCS0_XXV_PCS_RX_BM_FRMR_ROGUE_ONU_DETECT_FIELDS[] =
{
    &WAN_PCS0_XXV_PCS_RX_BM_FRMR_ROGUE_ONU_DETECT_RESERVED0_FIELD,
    &WAN_PCS0_XXV_PCS_RX_BM_FRMR_ROGUE_ONU_DETECT_CFG_ROGUE_ONU_INDEX_FIELD,
    &WAN_PCS0_XXV_PCS_RX_BM_FRMR_ROGUE_ONU_DETECT_CFG_ROGUE_ONU_HAMMING_FIELD,
    &WAN_PCS0_XXV_PCS_RX_BM_FRMR_ROGUE_ONU_DETECT_CFG_ROGUE_ONU_PATTERN_FIELD,
    &WAN_PCS0_XXV_PCS_RX_BM_FRMR_ROGUE_ONU_DETECT_CFG_ROGUE_ONU_INDEX_SLOT_EN_FIELD,
    &WAN_PCS0_XXV_PCS_RX_BM_FRMR_ROGUE_ONU_DETECT_CFG_ROGUE_ONU_UNASSIGNED_EN_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_PCS0_XXV_PCS_RX_BM_FRMR_ROGUE_ONU_DETECT_REG = 
{
    "XXV_PCS_RX_BM_FRMR_ROGUE_ONU_DETECT",
#if RU_INCLUDE_DESC
    "XXV_PCS_RX_BM_FRMR_ROGUE_ONU_DETECT Register",
    "Burst mode (OLT) RX rogue ONU detection.",
#endif
    WAN_PCS0_XXV_PCS_RX_BM_FRMR_ROGUE_ONU_DETECT_REG_OFFSET,
    0,
    0,
    301,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    6,
    WAN_PCS0_XXV_PCS_RX_BM_FRMR_ROGUE_ONU_DETECT_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Block: WAN_PCS0
 ******************************************************************************/
static const ru_reg_rec *WAN_PCS0_REGS[] =
{
    &WAN_PCS0_XXV_PCS_SOFT_RESET_REG,
    &WAN_PCS0_XXV_PCS_RX_INT_REG,
    &WAN_PCS0_XXV_PCS_RX_INT_MASK_REG,
    &WAN_PCS0_XXV_PCS_RX_COMMON_FRMR_CTRL_REG,
    &WAN_PCS0_XXV_PCS_RX_BM_FRMR_CTRL_REG,
    &WAN_PCS0_XXV_PCS_RX_BM_FRMR_BURST_TIMERS_REG,
    &WAN_PCS0_XXV_PCS_RX_CM_FRMR_CTRL_REG,
    &WAN_PCS0_XXV_PCS_RX_CWB_CTRL_REG,
    &WAN_PCS0_XXV_PCS_RX_DSCRAM_CTL_REG,
    &WAN_PCS0_XXV_PCS_RX_DSCRAM_SEED_0_REG,
    &WAN_PCS0_XXV_PCS_RX_DSCRAM_SEED_1_REG,
    &WAN_PCS0_XXV_PCS_RX_XCODE_CTRL_REG,
    &WAN_PCS0_XXV_PCS_RX_64B66B_START_CNT_REG,
    &WAN_PCS0_XXV_PCS_RX_64B66B_DEC_ERR_CNT_REG,
    &WAN_PCS0_XXV_PCS_RX_64B66B_STOP_CNT_REG,
    &WAN_PCS0_XXV_PCS_RX_AE_PCS_CTL_REG,
    &WAN_PCS0_XXV_PCS_RX_AE_SYNC_CTL_REG,
    &WAN_PCS0_XXV_PCS_RX_AE_SYNC_STATUS_REG,
    &WAN_PCS0_XXV_PCS_RX_AE_FEC_SYM_ALARM_REG,
    &WAN_PCS0_XXV_PCS_RX_AE_FEC_SYM_ERR_REG,
    &WAN_PCS0_XXV_PCS_RX_AE_FEC_BIT_ERR_REG,
    &WAN_PCS0_XXV_PCS_RX_AE_FEC_UNC_ERR_REG,
    &WAN_PCS0_XXV_PCS_RX_AE_FEC_COR_ERR_REG,
    &WAN_PCS0_XXV_PCS_RX_AE_DECODE_CHK_REG,
    &WAN_PCS0_XXV_PCS_RX_AE_INTERUPT_REG,
    &WAN_PCS0_XXV_PCS_RX_AE_INT_MASK_REG,
    &WAN_PCS0_XXV_PCS_TX_INTERUPT_REG,
    &WAN_PCS0_XXV_PCS_TX_INT_MASK_REG,
    &WAN_PCS0_XXV_PCS_TX_CTL_REG,
    &WAN_PCS0_XXV_PCS_TX_CTL_2_REG,
    &WAN_PCS0_XXV_PCS_TX_FRAME_REG,
    &WAN_PCS0_XXV_PCS_TX_LASER_DELAY_REG,
    &WAN_PCS0_XXV_PCS_TX_BER_INJECT_1_REG,
    &WAN_PCS0_XXV_PCS_TX_BER_INJECT_2_REG,
    &WAN_PCS0_XXV_PCS_TX_BER_INJECT_3_REG,
    &WAN_PCS0_XXV_PCS_TX_BER_INJECT_4_REG,
    &WAN_PCS0_XXV_PCS_TX_SYNC_CNT_REG,
    &WAN_PCS0_XXV_PCS_TX_BD_CNT_REG,
    &WAN_PCS0_XXV_PCS_TX_SP1_1_REG,
    &WAN_PCS0_XXV_PCS_TX_SP1_2_REG,
    &WAN_PCS0_XXV_PCS_TX_SP1_3_REG,
    &WAN_PCS0_XXV_PCS_TX_SP1_4_REG,
    &WAN_PCS0_XXV_PCS_TX_SP1_5_REG,
    &WAN_PCS0_XXV_PCS_TX_SP1_6_REG,
    &WAN_PCS0_XXV_PCS_TX_SP1_7_REG,
    &WAN_PCS0_XXV_PCS_TX_SP1_8_REG,
    &WAN_PCS0_XXV_PCS_TX_SP1_9_REG,
    &WAN_PCS0_XXV_PCS_TX_SP2_1_REG,
    &WAN_PCS0_XXV_PCS_TX_SP2_2_REG,
    &WAN_PCS0_XXV_PCS_TX_SP2_3_REG,
    &WAN_PCS0_XXV_PCS_TX_SP2_4_REG,
    &WAN_PCS0_XXV_PCS_TX_SP2_5_REG,
    &WAN_PCS0_XXV_PCS_TX_SP2_6_REG,
    &WAN_PCS0_XXV_PCS_TX_SP2_7_REG,
    &WAN_PCS0_XXV_PCS_TX_SP2_8_REG,
    &WAN_PCS0_XXV_PCS_TX_SP2_9_REG,
    &WAN_PCS0_XXV_PCS_TX_BD_1_REG,
    &WAN_PCS0_XXV_PCS_TX_BD_2_REG,
    &WAN_PCS0_XXV_PCS_TX_BD_3_REG,
    &WAN_PCS0_XXV_PCS_TX_BD_4_REG,
    &WAN_PCS0_XXV_PCS_TX_BD_5_REG,
    &WAN_PCS0_XXV_PCS_TX_BD_6_REG,
    &WAN_PCS0_XXV_PCS_TX_BD_7_REG,
    &WAN_PCS0_XXV_PCS_TX_BD_8_REG,
    &WAN_PCS0_XXV_PCS_TX_BD_9_REG,
    &WAN_PCS0_XXV_PCS_TX_EBD_1_REG,
    &WAN_PCS0_XXV_PCS_TX_EBD_2_REG,
    &WAN_PCS0_XXV_PCS_TX_EBD_3_REG,
    &WAN_PCS0_XXV_PCS_TX_EBD_4_REG,
    &WAN_PCS0_XXV_PCS_TX_EBD_5_REG,
    &WAN_PCS0_XXV_PCS_TX_EBD_6_REG,
    &WAN_PCS0_XXV_PCS_TX_EBD_7_REG,
    &WAN_PCS0_XXV_PCS_TX_EBD_8_REG,
    &WAN_PCS0_XXV_PCS_TX_EBD_9_REG,
    &WAN_PCS0_XXV_PCS_TX_IBI_1_REG,
    &WAN_PCS0_XXV_PCS_TX_IBI_2_REG,
    &WAN_PCS0_XXV_PCS_TX_IBI_3_REG,
    &WAN_PCS0_XXV_PCS_TX_IBI_4_REG,
    &WAN_PCS0_XXV_PCS_TX_IBI_5_REG,
    &WAN_PCS0_XXV_PCS_TX_IBI_6_REG,
    &WAN_PCS0_XXV_PCS_TX_IBI_7_REG,
    &WAN_PCS0_XXV_PCS_TX_IBI_8_REG,
    &WAN_PCS0_XXV_PCS_TX_IBI_9_REG,
    &WAN_PCS0_XXV_PCS_TX_MARKER_1_REG,
    &WAN_PCS0_XXV_PCS_TX_MARKER_2_REG,
    &WAN_PCS0_XXV_PCS_TX_MARKER_3_REG,
    &WAN_PCS0_XXV_PCS_TX_MARKER_4_REG,
    &WAN_PCS0_XXV_PCS_TX_MARKER_5_REG,
    &WAN_PCS0_XXV_PCS_TX_MARKER_6_REG,
    &WAN_PCS0_XXV_PCS_TX_MARKER_7_REG,
    &WAN_PCS0_XXV_PCS_TX_MARKER_8_REG,
    &WAN_PCS0_XXV_PCS_TX_MARKER_9_REG,
    &WAN_PCS0_XXV_LDPC_CTL_REG,
    &WAN_PCS0_XXV_PCS_SPARE_0_REG,
    &WAN_PCS0_XXV_PCS_SPARE_1_REG,
    &WAN_PCS0_XXV_PCS_RX_FRMR_STATUS_REG,
    &WAN_PCS0_XXV_PCS_RX_SDB_CNT_REG,
    &WAN_PCS0_XXV_PCS_RX_EDB_CNT_REG,
    &WAN_PCS0_XXV_PCS_RX_FRMR_CNT_REG,
    &WAN_PCS0_XXV_PCS_RX_FEC_CNT_REG,
    &WAN_PCS0_XXV_PCS_TX_LLS_CTRL_REG,
    &WAN_PCS0_XXV_PCS_TX_LLS_DATA0_REG,
    &WAN_PCS0_XXV_PCS_TX_LLS_DATA1_REG,
    &WAN_PCS0_XXV_PCS_TX_LLS_RATE_REG,
    &WAN_PCS0_XXV_PCS_TX_LLS_OFFSET_LOW_REG,
    &WAN_PCS0_XXV_PCS_TX_LLS_OFFSET_HIGH_REG,
    &WAN_PCS0_XXV_PCS_TX_LLS_TIMESTAMP_REG,
    &WAN_PCS0_XXV_PCS_TX_LLS_TX_TS64_LOW_REG,
    &WAN_PCS0_XXV_PCS_TX_LLS_TX_TS64_HIGH_REG,
    &WAN_PCS0_XXV_PCS_TX_LLS_RX_TS64_LOW_REG,
    &WAN_PCS0_XXV_PCS_TX_LLS_RX_TS64_HIGH_REG,
    &WAN_PCS0_XXV_PCS_RX_LLS_CTRL_REG,
    &WAN_PCS0_XXV_PCS_RX_LLS_DATA0_REG,
    &WAN_PCS0_XXV_PCS_RX_LLS_DATA1_REG,
    &WAN_PCS0_XXV_PCS_TX_TEST_GEN_CTL_REG,
    &WAN_PCS0_XXV_PCS_TX_TEST_GEN_SH_REG,
    &WAN_PCS0_XXV_PCS_TX_TEST_GEN_SEED_LOW_REG,
    &WAN_PCS0_XXV_PCS_TX_TEST_GEN_SEED_HIGH_REG,
    &WAN_PCS0_XXV_PCS_TX_TEST_GEN_DATA_LOW_REG,
    &WAN_PCS0_XXV_PCS_TX_TEST_GEN_DATA_HIGH_REG,
    &WAN_PCS0_XXV_PCS_RX_TEST_CTL_REG,
    &WAN_PCS0_XXV_PCS_RX_PSUDO_STAT_REG,
    &WAN_PCS0_XXV_PCS_RX_PSUDO_ERR_CNT_REG,
    &WAN_PCS0_XXV_PCS_RX_TEST_PSUDO_PAT_SH_REG,
    &WAN_PCS0_XXV_PCS_RX_TEST_PSUDO_PAT1_LOW_REG,
    &WAN_PCS0_XXV_PCS_RX_TEST_PSUDO_PAT1_HIGH_REG,
    &WAN_PCS0_XXV_PCS_RX_TEST_PSUDO_PAT2_LOW_REG,
    &WAN_PCS0_XXV_PCS_RX_TEST_PSUDO_PAT2_HIGH_REG,
    &WAN_PCS0_XXV_PCS_ERR0_INJECT_CNT_REG,
    &WAN_PCS0_XXV_PCS_ERR1_INJECT_CNT_REG,
    &WAN_PCS0_XXV_PCS_RX_BM_FRMR_ROGUE_ONU_DETECT_REG,
};

static unsigned long WAN_PCS0_ADDRS[] =
{
    0x80229000,
};

const ru_block_rec WAN_PCS0_BLOCK = 
{
    "WAN_PCS0",
    WAN_PCS0_ADDRS,
    1,
    131,
    WAN_PCS0_REGS
};

/* End of file XXV_ONU_WAN_PCS0.c */
