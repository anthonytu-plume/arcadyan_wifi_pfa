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
 * Field: LDPC_LDPC_SOFT_RESET_RESERVED0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_SOFT_RESET_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    LDPC_LDPC_SOFT_RESET_RESERVED0_FIELD_MASK,
    0,
    LDPC_LDPC_SOFT_RESET_RESERVED0_FIELD_WIDTH,
    LDPC_LDPC_SOFT_RESET_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_SOFT_RESET_LDPC_STATS_RST_N
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_SOFT_RESET_LDPC_STATS_RST_N_FIELD =
{
    "LDPC_STATS_RST_N",
#if RU_INCLUDE_DESC
    "",
    "Soft reset for LDPC stats module",
#endif
    LDPC_LDPC_SOFT_RESET_LDPC_STATS_RST_N_FIELD_MASK,
    0,
    LDPC_LDPC_SOFT_RESET_LDPC_STATS_RST_N_FIELD_WIDTH,
    LDPC_LDPC_SOFT_RESET_LDPC_STATS_RST_N_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_SOFT_RESET_WANH_LDPC_ENC_RST_N
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_SOFT_RESET_WANH_LDPC_ENC_RST_N_FIELD =
{
    "WANH_LDPC_ENC_RST_N",
#if RU_INCLUDE_DESC
    "",
    "Soft reset for WAN HSP ONU Path",
#endif
    LDPC_LDPC_SOFT_RESET_WANH_LDPC_ENC_RST_N_FIELD_MASK,
    0,
    LDPC_LDPC_SOFT_RESET_WANH_LDPC_ENC_RST_N_FIELD_WIDTH,
    LDPC_LDPC_SOFT_RESET_WANH_LDPC_ENC_RST_N_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_SOFT_RESET_WANH_LDPC_DEC_RST_N
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_SOFT_RESET_WANH_LDPC_DEC_RST_N_FIELD =
{
    "WANH_LDPC_DEC_RST_N",
#if RU_INCLUDE_DESC
    "",
    "Soft reset for WAN HSP ONU Path",
#endif
    LDPC_LDPC_SOFT_RESET_WANH_LDPC_DEC_RST_N_FIELD_MASK,
    0,
    LDPC_LDPC_SOFT_RESET_WANH_LDPC_DEC_RST_N_FIELD_WIDTH,
    LDPC_LDPC_SOFT_RESET_WANH_LDPC_DEC_RST_N_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_SOFT_RESET_WANX_LDPC_ENC_RST_N
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_SOFT_RESET_WANX_LDPC_ENC_RST_N_FIELD =
{
    "WANX_LDPC_ENC_RST_N",
#if RU_INCLUDE_DESC
    "",
    "Soft reset for WAN XXV ONU Path",
#endif
    LDPC_LDPC_SOFT_RESET_WANX_LDPC_ENC_RST_N_FIELD_MASK,
    0,
    LDPC_LDPC_SOFT_RESET_WANX_LDPC_ENC_RST_N_FIELD_WIDTH,
    LDPC_LDPC_SOFT_RESET_WANX_LDPC_ENC_RST_N_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_SOFT_RESET_WANX_LDPC_DEC_RST_N
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_SOFT_RESET_WANX_LDPC_DEC_RST_N_FIELD =
{
    "WANX_LDPC_DEC_RST_N",
#if RU_INCLUDE_DESC
    "",
    "Soft reset for WAN XXV ONU Path",
#endif
    LDPC_LDPC_SOFT_RESET_WANX_LDPC_DEC_RST_N_FIELD_MASK,
    0,
    LDPC_LDPC_SOFT_RESET_WANX_LDPC_DEC_RST_N_FIELD_WIDTH,
    LDPC_LDPC_SOFT_RESET_WANX_LDPC_DEC_RST_N_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_SOFT_RESET_ITU_LDPC_ENC_RST_N
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_SOFT_RESET_ITU_LDPC_ENC_RST_N_FIELD =
{
    "ITU_LDPC_ENC_RST_N",
#if RU_INCLUDE_DESC
    "",
    "Soft reset for ITU OLT Path",
#endif
    LDPC_LDPC_SOFT_RESET_ITU_LDPC_ENC_RST_N_FIELD_MASK,
    0,
    LDPC_LDPC_SOFT_RESET_ITU_LDPC_ENC_RST_N_FIELD_WIDTH,
    LDPC_LDPC_SOFT_RESET_ITU_LDPC_ENC_RST_N_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_SOFT_RESET_ITU_LDPC_DEC_RST_N
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_SOFT_RESET_ITU_LDPC_DEC_RST_N_FIELD =
{
    "ITU_LDPC_DEC_RST_N",
#if RU_INCLUDE_DESC
    "",
    "Soft reset for ITU OLT Path",
#endif
    LDPC_LDPC_SOFT_RESET_ITU_LDPC_DEC_RST_N_FIELD_MASK,
    0,
    LDPC_LDPC_SOFT_RESET_ITU_LDPC_DEC_RST_N_FIELD_WIDTH,
    LDPC_LDPC_SOFT_RESET_ITU_LDPC_DEC_RST_N_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_SOFT_RESET_IEEE_LDPC_ENC_RST_N
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_SOFT_RESET_IEEE_LDPC_ENC_RST_N_FIELD =
{
    "IEEE_LDPC_ENC_RST_N",
#if RU_INCLUDE_DESC
    "",
    "Soft reset for IEEE OLT Path",
#endif
    LDPC_LDPC_SOFT_RESET_IEEE_LDPC_ENC_RST_N_FIELD_MASK,
    0,
    LDPC_LDPC_SOFT_RESET_IEEE_LDPC_ENC_RST_N_FIELD_WIDTH,
    LDPC_LDPC_SOFT_RESET_IEEE_LDPC_ENC_RST_N_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_SOFT_RESET_IEEE_LDPC_DEC_RST_N
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_SOFT_RESET_IEEE_LDPC_DEC_RST_N_FIELD =
{
    "IEEE_LDPC_DEC_RST_N",
#if RU_INCLUDE_DESC
    "",
    "Soft reset for IEEE OLT Path",
#endif
    LDPC_LDPC_SOFT_RESET_IEEE_LDPC_DEC_RST_N_FIELD_MASK,
    0,
    LDPC_LDPC_SOFT_RESET_IEEE_LDPC_DEC_RST_N_FIELD_WIDTH,
    LDPC_LDPC_SOFT_RESET_IEEE_LDPC_DEC_RST_N_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_SOFT_RESET_LDPC_CWB_RST_N
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_SOFT_RESET_LDPC_CWB_RST_N_FIELD =
{
    "LDPC_CWB_RST_N",
#if RU_INCLUDE_DESC
    "",
    "Soft reset for codeword buffer",
#endif
    LDPC_LDPC_SOFT_RESET_LDPC_CWB_RST_N_FIELD_MASK,
    0,
    LDPC_LDPC_SOFT_RESET_LDPC_CWB_RST_N_FIELD_WIDTH,
    LDPC_LDPC_SOFT_RESET_LDPC_CWB_RST_N_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_SOFT_RESET_LDPC_ENCODER_RST_N
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_SOFT_RESET_LDPC_ENCODER_RST_N_FIELD =
{
    "LDPC_ENCODER_RST_N",
#if RU_INCLUDE_DESC
    "",
    "Soft reset for LDPC encoder instance",
#endif
    LDPC_LDPC_SOFT_RESET_LDPC_ENCODER_RST_N_FIELD_MASK,
    0,
    LDPC_LDPC_SOFT_RESET_LDPC_ENCODER_RST_N_FIELD_WIDTH,
    LDPC_LDPC_SOFT_RESET_LDPC_ENCODER_RST_N_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_SOFT_RESET_LDPC_DECODER_RST_N
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_SOFT_RESET_LDPC_DECODER_RST_N_FIELD =
{
    "LDPC_DECODER_RST_N",
#if RU_INCLUDE_DESC
    "",
    "Soft reset for LDPC decoder instance",
#endif
    LDPC_LDPC_SOFT_RESET_LDPC_DECODER_RST_N_FIELD_MASK,
    0,
    LDPC_LDPC_SOFT_RESET_LDPC_DECODER_RST_N_FIELD_WIDTH,
    LDPC_LDPC_SOFT_RESET_LDPC_DECODER_RST_N_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_INT_RESERVED0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_INT_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    LDPC_LDPC_INT_RESERVED0_FIELD_MASK,
    0,
    LDPC_LDPC_INT_RESERVED0_FIELD_WIDTH,
    LDPC_LDPC_INT_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_INT_INT_LDPC_AETH_PRBS_MODE_SYNC_LOST_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_INT_INT_LDPC_AETH_PRBS_MODE_SYNC_LOST_0_FIELD =
{
    "INT_LDPC_AETH_PRBS_MODE_SYNC_LOST_0",
#if RU_INCLUDE_DESC
    "",
    "[INFO] Bypass Framer Sync Lost"
    "W1TC register: Writing 1 will clear the register",
#endif
    LDPC_LDPC_INT_INT_LDPC_AETH_PRBS_MODE_SYNC_LOST_0_FIELD_MASK,
    0,
    LDPC_LDPC_INT_INT_LDPC_AETH_PRBS_MODE_SYNC_LOST_0_FIELD_WIDTH,
    LDPC_LDPC_INT_INT_LDPC_AETH_PRBS_MODE_SYNC_LOST_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_INT_DEV_ERR_INTR
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_INT_DEV_ERR_INTR_FIELD =
{
    "DEV_ERR_INTR",
#if RU_INCLUDE_DESC
    "",
    "[ERROR] UBUS error condition."
    "W1TC register: Writing 1 will clear the register",
#endif
    LDPC_LDPC_INT_DEV_ERR_INTR_FIELD_MASK,
    0,
    LDPC_LDPC_INT_DEV_ERR_INTR_FIELD_WIDTH,
    LDPC_LDPC_INT_DEV_ERR_INTR_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_INT_INT_LDPC_DECODER_1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_INT_INT_LDPC_DECODER_1_FIELD =
{
    "INT_LDPC_DECODER_1",
#if RU_INCLUDE_DESC
    "",
    "[INFO] Top-level interrupt from the LDPC decoder."
    "W1TC register: Writing 1 will clear the register",
#endif
    LDPC_LDPC_INT_INT_LDPC_DECODER_1_FIELD_MASK,
    0,
    LDPC_LDPC_INT_INT_LDPC_DECODER_1_FIELD_WIDTH,
    LDPC_LDPC_INT_INT_LDPC_DECODER_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_INT_INT_LDPC_DECODER_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_INT_INT_LDPC_DECODER_0_FIELD =
{
    "INT_LDPC_DECODER_0",
#if RU_INCLUDE_DESC
    "",
    "[INFO] Top-level interrupt from the LDPC decoder."
    "W1TC register: Writing 1 will clear the register",
#endif
    LDPC_LDPC_INT_INT_LDPC_DECODER_0_FIELD_MASK,
    0,
    LDPC_LDPC_INT_INT_LDPC_DECODER_0_FIELD_WIDTH,
    LDPC_LDPC_INT_INT_LDPC_DECODER_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_INT_INT_CWB_BUFFER_OVRN_3
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_INT_INT_CWB_BUFFER_OVRN_3_FIELD =
{
    "INT_CWB_BUFFER_OVRN_3",
#if RU_INCLUDE_DESC
    "",
    "[FATAL] Codeword buffer input stage overrun, results in bad"
    "codewords."
    "W1TC register: Writing 1 will clear the register",
#endif
    LDPC_LDPC_INT_INT_CWB_BUFFER_OVRN_3_FIELD_MASK,
    0,
    LDPC_LDPC_INT_INT_CWB_BUFFER_OVRN_3_FIELD_WIDTH,
    LDPC_LDPC_INT_INT_CWB_BUFFER_OVRN_3_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_INT_INT_CWB_BUFFER_OVRN_2
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_INT_INT_CWB_BUFFER_OVRN_2_FIELD =
{
    "INT_CWB_BUFFER_OVRN_2",
#if RU_INCLUDE_DESC
    "",
    "[FATAL] Codeword buffer input stage overrun, results in bad"
    "codewords."
    "W1TC register: Writing 1 will clear the register",
#endif
    LDPC_LDPC_INT_INT_CWB_BUFFER_OVRN_2_FIELD_MASK,
    0,
    LDPC_LDPC_INT_INT_CWB_BUFFER_OVRN_2_FIELD_WIDTH,
    LDPC_LDPC_INT_INT_CWB_BUFFER_OVRN_2_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_INT_INT_CWB_BUFFER_OVRN_1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_INT_INT_CWB_BUFFER_OVRN_1_FIELD =
{
    "INT_CWB_BUFFER_OVRN_1",
#if RU_INCLUDE_DESC
    "",
    "[FATAL] Codeword buffer input stage overrun, results in bad"
    "codewords."
    "W1TC register: Writing 1 will clear the register",
#endif
    LDPC_LDPC_INT_INT_CWB_BUFFER_OVRN_1_FIELD_MASK,
    0,
    LDPC_LDPC_INT_INT_CWB_BUFFER_OVRN_1_FIELD_WIDTH,
    LDPC_LDPC_INT_INT_CWB_BUFFER_OVRN_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_INT_INT_CWB_BUFFER_OVRN_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_INT_INT_CWB_BUFFER_OVRN_0_FIELD =
{
    "INT_CWB_BUFFER_OVRN_0",
#if RU_INCLUDE_DESC
    "",
    "[FATAL] Codeword buffer input stage overrun, results in bad"
    "codewords."
    "W1TC register: Writing 1 will clear the register",
#endif
    LDPC_LDPC_INT_INT_CWB_BUFFER_OVRN_0_FIELD_MASK,
    0,
    LDPC_LDPC_INT_INT_CWB_BUFFER_OVRN_0_FIELD_WIDTH,
    LDPC_LDPC_INT_INT_CWB_BUFFER_OVRN_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_INT_MASK_RESERVED0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_INT_MASK_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    LDPC_LDPC_INT_MASK_RESERVED0_FIELD_MASK,
    0,
    LDPC_LDPC_INT_MASK_RESERVED0_FIELD_WIDTH,
    LDPC_LDPC_INT_MASK_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_INT_MASK_INT_LDPC_AETH_PRBS_MODE_SYNC_LOST_0_MASK
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_INT_MASK_INT_LDPC_AETH_PRBS_MODE_SYNC_LOST_0_MASK_FIELD =
{
    "INT_LDPC_AETH_PRBS_MODE_SYNC_LOST_0_MASK",
#if RU_INCLUDE_DESC
    "",
    "0: This bit will not affect the block interrupt"
    "1: This bit will enable the block interrupt",
#endif
    LDPC_LDPC_INT_MASK_INT_LDPC_AETH_PRBS_MODE_SYNC_LOST_0_MASK_FIELD_MASK,
    0,
    LDPC_LDPC_INT_MASK_INT_LDPC_AETH_PRBS_MODE_SYNC_LOST_0_MASK_FIELD_WIDTH,
    LDPC_LDPC_INT_MASK_INT_LDPC_AETH_PRBS_MODE_SYNC_LOST_0_MASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_INT_MASK_DEV_ERR_INTR_MASK
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_INT_MASK_DEV_ERR_INTR_MASK_FIELD =
{
    "DEV_ERR_INTR_MASK",
#if RU_INCLUDE_DESC
    "",
    "0: This bit will not affect the block interrupt"
    "1: This bit will enable the block interrupt",
#endif
    LDPC_LDPC_INT_MASK_DEV_ERR_INTR_MASK_FIELD_MASK,
    0,
    LDPC_LDPC_INT_MASK_DEV_ERR_INTR_MASK_FIELD_WIDTH,
    LDPC_LDPC_INT_MASK_DEV_ERR_INTR_MASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_INT_MASK_INT_LDPC_DECODER_1_MASK
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_INT_MASK_INT_LDPC_DECODER_1_MASK_FIELD =
{
    "INT_LDPC_DECODER_1_MASK",
#if RU_INCLUDE_DESC
    "",
    "0: This bit will not affect the block interrupt"
    "1: This bit will enable the block interrupt",
#endif
    LDPC_LDPC_INT_MASK_INT_LDPC_DECODER_1_MASK_FIELD_MASK,
    0,
    LDPC_LDPC_INT_MASK_INT_LDPC_DECODER_1_MASK_FIELD_WIDTH,
    LDPC_LDPC_INT_MASK_INT_LDPC_DECODER_1_MASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_INT_MASK_INT_LDPC_DECODER_0_MASK
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_INT_MASK_INT_LDPC_DECODER_0_MASK_FIELD =
{
    "INT_LDPC_DECODER_0_MASK",
#if RU_INCLUDE_DESC
    "",
    "0: This bit will not affect the block interrupt"
    "1: This bit will enable the block interrupt",
#endif
    LDPC_LDPC_INT_MASK_INT_LDPC_DECODER_0_MASK_FIELD_MASK,
    0,
    LDPC_LDPC_INT_MASK_INT_LDPC_DECODER_0_MASK_FIELD_WIDTH,
    LDPC_LDPC_INT_MASK_INT_LDPC_DECODER_0_MASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_INT_MASK_INT_CWB_BUFFER_OVRN_3_MASK
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_INT_MASK_INT_CWB_BUFFER_OVRN_3_MASK_FIELD =
{
    "INT_CWB_BUFFER_OVRN_3_MASK",
#if RU_INCLUDE_DESC
    "",
    "0: This bit will not affect the block interrupt"
    "1: This bit will enable the block interrupt",
#endif
    LDPC_LDPC_INT_MASK_INT_CWB_BUFFER_OVRN_3_MASK_FIELD_MASK,
    0,
    LDPC_LDPC_INT_MASK_INT_CWB_BUFFER_OVRN_3_MASK_FIELD_WIDTH,
    LDPC_LDPC_INT_MASK_INT_CWB_BUFFER_OVRN_3_MASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_INT_MASK_INT_CWB_BUFFER_OVRN_2_MASK
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_INT_MASK_INT_CWB_BUFFER_OVRN_2_MASK_FIELD =
{
    "INT_CWB_BUFFER_OVRN_2_MASK",
#if RU_INCLUDE_DESC
    "",
    "0: This bit will not affect the block interrupt"
    "1: This bit will enable the block interrupt",
#endif
    LDPC_LDPC_INT_MASK_INT_CWB_BUFFER_OVRN_2_MASK_FIELD_MASK,
    0,
    LDPC_LDPC_INT_MASK_INT_CWB_BUFFER_OVRN_2_MASK_FIELD_WIDTH,
    LDPC_LDPC_INT_MASK_INT_CWB_BUFFER_OVRN_2_MASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_INT_MASK_INT_CWB_BUFFER_OVRN_1_MASK
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_INT_MASK_INT_CWB_BUFFER_OVRN_1_MASK_FIELD =
{
    "INT_CWB_BUFFER_OVRN_1_MASK",
#if RU_INCLUDE_DESC
    "",
    "0: This bit will not affect the block interrupt"
    "1: This bit will enable the block interrupt",
#endif
    LDPC_LDPC_INT_MASK_INT_CWB_BUFFER_OVRN_1_MASK_FIELD_MASK,
    0,
    LDPC_LDPC_INT_MASK_INT_CWB_BUFFER_OVRN_1_MASK_FIELD_WIDTH,
    LDPC_LDPC_INT_MASK_INT_CWB_BUFFER_OVRN_1_MASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_INT_MASK_INT_CWB_BUFFER_OVRN_0_MASK
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_INT_MASK_INT_CWB_BUFFER_OVRN_0_MASK_FIELD =
{
    "INT_CWB_BUFFER_OVRN_0_MASK",
#if RU_INCLUDE_DESC
    "",
    "0: This bit will not affect the block interrupt"
    "1: This bit will enable the block interrupt",
#endif
    LDPC_LDPC_INT_MASK_INT_CWB_BUFFER_OVRN_0_MASK_FIELD_MASK,
    0,
    LDPC_LDPC_INT_MASK_INT_CWB_BUFFER_OVRN_0_MASK_FIELD_WIDTH,
    LDPC_LDPC_INT_MASK_INT_CWB_BUFFER_OVRN_0_MASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_CWB_CTRL_0_RESERVED0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_CWB_CTRL_0_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    LDPC_LDPC_CWB_CTRL_0_RESERVED0_FIELD_MASK,
    0,
    LDPC_LDPC_CWB_CTRL_0_RESERVED0_FIELD_WIDTH,
    LDPC_LDPC_CWB_CTRL_0_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_CWB_CTRL_0_CFG_SWAP_LDPC_WORD_OUT_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_CWB_CTRL_0_CFG_SWAP_LDPC_WORD_OUT_0_FIELD =
{
    "CFG_SWAP_LDPC_WORD_OUT_0",
#if RU_INCLUDE_DESC
    "",
    "Bit-swap the 256b data coming out of the ldpc decoder.",
#endif
    LDPC_LDPC_CWB_CTRL_0_CFG_SWAP_LDPC_WORD_OUT_0_FIELD_MASK,
    0,
    LDPC_LDPC_CWB_CTRL_0_CFG_SWAP_LDPC_WORD_OUT_0_FIELD_WIDTH,
    LDPC_LDPC_CWB_CTRL_0_CFG_SWAP_LDPC_WORD_OUT_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_CWB_CTRL_0_CFG_SWAP_LDPC_WORD_IN_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_CWB_CTRL_0_CFG_SWAP_LDPC_WORD_IN_0_FIELD =
{
    "CFG_SWAP_LDPC_WORD_IN_0",
#if RU_INCLUDE_DESC
    "",
    "Bit-swap the 256b data going into the ldpc decoder.",
#endif
    LDPC_LDPC_CWB_CTRL_0_CFG_SWAP_LDPC_WORD_IN_0_FIELD_MASK,
    0,
    LDPC_LDPC_CWB_CTRL_0_CFG_SWAP_LDPC_WORD_IN_0_FIELD_WIDTH,
    LDPC_LDPC_CWB_CTRL_0_CFG_SWAP_LDPC_WORD_IN_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_CWB_CTRL_0_CFG_FEC_BYPASS_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_CWB_CTRL_0_CFG_FEC_BYPASS_0_FIELD =
{
    "CFG_FEC_BYPASS_0",
#if RU_INCLUDE_DESC
    "",
    "Bypass the LDPC FEC decoder.  Codewords are passed directly from the"
    "framer to the transcoder in this mode.",
#endif
    LDPC_LDPC_CWB_CTRL_0_CFG_FEC_BYPASS_0_FIELD_MASK,
    0,
    LDPC_LDPC_CWB_CTRL_0_CFG_FEC_BYPASS_0_FIELD_WIDTH,
    LDPC_LDPC_CWB_CTRL_0_CFG_FEC_BYPASS_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_CWB_CTRL_0_CFG_NUM_FEC_FAILS_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_CWB_CTRL_0_CFG_NUM_FEC_FAILS_0_FIELD =
{
    "CFG_NUM_FEC_FAILS_0",
#if RU_INCLUDE_DESC
    "",
    "Number of consecutive decode fails in LDPC decoder before the"
    "persistent flag is set",
#endif
    LDPC_LDPC_CWB_CTRL_0_CFG_NUM_FEC_FAILS_0_FIELD_MASK,
    0,
    LDPC_LDPC_CWB_CTRL_0_CFG_NUM_FEC_FAILS_0_FIELD_WIDTH,
    LDPC_LDPC_CWB_CTRL_0_CFG_NUM_FEC_FAILS_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_CWB_CTRL_1_RESERVED0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_CWB_CTRL_1_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    LDPC_LDPC_CWB_CTRL_1_RESERVED0_FIELD_MASK,
    0,
    LDPC_LDPC_CWB_CTRL_1_RESERVED0_FIELD_WIDTH,
    LDPC_LDPC_CWB_CTRL_1_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_CWB_CTRL_1_CFG_SWAP_LDPC_WORD_OUT_1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_CWB_CTRL_1_CFG_SWAP_LDPC_WORD_OUT_1_FIELD =
{
    "CFG_SWAP_LDPC_WORD_OUT_1",
#if RU_INCLUDE_DESC
    "",
    "Bit-swap the 256b data coming out of the ldpc decoder.",
#endif
    LDPC_LDPC_CWB_CTRL_1_CFG_SWAP_LDPC_WORD_OUT_1_FIELD_MASK,
    0,
    LDPC_LDPC_CWB_CTRL_1_CFG_SWAP_LDPC_WORD_OUT_1_FIELD_WIDTH,
    LDPC_LDPC_CWB_CTRL_1_CFG_SWAP_LDPC_WORD_OUT_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_CWB_CTRL_1_CFG_SWAP_LDPC_WORD_IN_1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_CWB_CTRL_1_CFG_SWAP_LDPC_WORD_IN_1_FIELD =
{
    "CFG_SWAP_LDPC_WORD_IN_1",
#if RU_INCLUDE_DESC
    "",
    "Bit-swap the 256b data going into the ldpc decoder.",
#endif
    LDPC_LDPC_CWB_CTRL_1_CFG_SWAP_LDPC_WORD_IN_1_FIELD_MASK,
    0,
    LDPC_LDPC_CWB_CTRL_1_CFG_SWAP_LDPC_WORD_IN_1_FIELD_WIDTH,
    LDPC_LDPC_CWB_CTRL_1_CFG_SWAP_LDPC_WORD_IN_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_CWB_CTRL_1_CFG_FEC_BYPASS_1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_CWB_CTRL_1_CFG_FEC_BYPASS_1_FIELD =
{
    "CFG_FEC_BYPASS_1",
#if RU_INCLUDE_DESC
    "",
    "Bypass the LDPC FEC decoder.  Codewords are passed directly from the"
    "framer to the transcoder in this mode.",
#endif
    LDPC_LDPC_CWB_CTRL_1_CFG_FEC_BYPASS_1_FIELD_MASK,
    0,
    LDPC_LDPC_CWB_CTRL_1_CFG_FEC_BYPASS_1_FIELD_WIDTH,
    LDPC_LDPC_CWB_CTRL_1_CFG_FEC_BYPASS_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_CWB_CTRL_1_CFG_NUM_FEC_FAILS_1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_CWB_CTRL_1_CFG_NUM_FEC_FAILS_1_FIELD =
{
    "CFG_NUM_FEC_FAILS_1",
#if RU_INCLUDE_DESC
    "",
    "Number of consecutive decode fails in LDPC decoder before the"
    "persistent flag is set",
#endif
    LDPC_LDPC_CWB_CTRL_1_CFG_NUM_FEC_FAILS_1_FIELD_MASK,
    0,
    LDPC_LDPC_CWB_CTRL_1_CFG_NUM_FEC_FAILS_1_FIELD_WIDTH,
    LDPC_LDPC_CWB_CTRL_1_CFG_NUM_FEC_FAILS_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_CWB_CTRL_2_RESERVED0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_CWB_CTRL_2_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    LDPC_LDPC_CWB_CTRL_2_RESERVED0_FIELD_MASK,
    0,
    LDPC_LDPC_CWB_CTRL_2_RESERVED0_FIELD_WIDTH,
    LDPC_LDPC_CWB_CTRL_2_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_CWB_CTRL_2_CFG_SWAP_LDPC_WORD_OUT_2
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_CWB_CTRL_2_CFG_SWAP_LDPC_WORD_OUT_2_FIELD =
{
    "CFG_SWAP_LDPC_WORD_OUT_2",
#if RU_INCLUDE_DESC
    "",
    "Bit-swap the 256b data coming out of the ldpc decoder.",
#endif
    LDPC_LDPC_CWB_CTRL_2_CFG_SWAP_LDPC_WORD_OUT_2_FIELD_MASK,
    0,
    LDPC_LDPC_CWB_CTRL_2_CFG_SWAP_LDPC_WORD_OUT_2_FIELD_WIDTH,
    LDPC_LDPC_CWB_CTRL_2_CFG_SWAP_LDPC_WORD_OUT_2_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_CWB_CTRL_2_CFG_SWAP_LDPC_WORD_IN_2
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_CWB_CTRL_2_CFG_SWAP_LDPC_WORD_IN_2_FIELD =
{
    "CFG_SWAP_LDPC_WORD_IN_2",
#if RU_INCLUDE_DESC
    "",
    "Bit-swap the 256b data going into the ldpc decoder.",
#endif
    LDPC_LDPC_CWB_CTRL_2_CFG_SWAP_LDPC_WORD_IN_2_FIELD_MASK,
    0,
    LDPC_LDPC_CWB_CTRL_2_CFG_SWAP_LDPC_WORD_IN_2_FIELD_WIDTH,
    LDPC_LDPC_CWB_CTRL_2_CFG_SWAP_LDPC_WORD_IN_2_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_CWB_CTRL_2_CFG_FEC_BYPASS_2
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_CWB_CTRL_2_CFG_FEC_BYPASS_2_FIELD =
{
    "CFG_FEC_BYPASS_2",
#if RU_INCLUDE_DESC
    "",
    "Bypass the LDPC FEC decoder.  Codewords are passed directly from the"
    "framer to the transcoder in this mode.",
#endif
    LDPC_LDPC_CWB_CTRL_2_CFG_FEC_BYPASS_2_FIELD_MASK,
    0,
    LDPC_LDPC_CWB_CTRL_2_CFG_FEC_BYPASS_2_FIELD_WIDTH,
    LDPC_LDPC_CWB_CTRL_2_CFG_FEC_BYPASS_2_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_CWB_CTRL_2_CFG_NUM_FEC_FAILS_2
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_CWB_CTRL_2_CFG_NUM_FEC_FAILS_2_FIELD =
{
    "CFG_NUM_FEC_FAILS_2",
#if RU_INCLUDE_DESC
    "",
    "Number of consecutive decode fails in LDPC decoder before the"
    "persistent flag is set",
#endif
    LDPC_LDPC_CWB_CTRL_2_CFG_NUM_FEC_FAILS_2_FIELD_MASK,
    0,
    LDPC_LDPC_CWB_CTRL_2_CFG_NUM_FEC_FAILS_2_FIELD_WIDTH,
    LDPC_LDPC_CWB_CTRL_2_CFG_NUM_FEC_FAILS_2_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_CWB_CTRL_3_RESERVED0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_CWB_CTRL_3_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    LDPC_LDPC_CWB_CTRL_3_RESERVED0_FIELD_MASK,
    0,
    LDPC_LDPC_CWB_CTRL_3_RESERVED0_FIELD_WIDTH,
    LDPC_LDPC_CWB_CTRL_3_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_CWB_CTRL_3_CFG_SWAP_LDPC_WORD_OUT_3
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_CWB_CTRL_3_CFG_SWAP_LDPC_WORD_OUT_3_FIELD =
{
    "CFG_SWAP_LDPC_WORD_OUT_3",
#if RU_INCLUDE_DESC
    "",
    "Bit-swap the 256b data coming out of the ldpc decoder.",
#endif
    LDPC_LDPC_CWB_CTRL_3_CFG_SWAP_LDPC_WORD_OUT_3_FIELD_MASK,
    0,
    LDPC_LDPC_CWB_CTRL_3_CFG_SWAP_LDPC_WORD_OUT_3_FIELD_WIDTH,
    LDPC_LDPC_CWB_CTRL_3_CFG_SWAP_LDPC_WORD_OUT_3_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_CWB_CTRL_3_CFG_SWAP_LDPC_WORD_IN_3
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_CWB_CTRL_3_CFG_SWAP_LDPC_WORD_IN_3_FIELD =
{
    "CFG_SWAP_LDPC_WORD_IN_3",
#if RU_INCLUDE_DESC
    "",
    "Bit-swap the 256b data going into the ldpc decoder.",
#endif
    LDPC_LDPC_CWB_CTRL_3_CFG_SWAP_LDPC_WORD_IN_3_FIELD_MASK,
    0,
    LDPC_LDPC_CWB_CTRL_3_CFG_SWAP_LDPC_WORD_IN_3_FIELD_WIDTH,
    LDPC_LDPC_CWB_CTRL_3_CFG_SWAP_LDPC_WORD_IN_3_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_CWB_CTRL_3_CFG_FEC_BYPASS_3
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_CWB_CTRL_3_CFG_FEC_BYPASS_3_FIELD =
{
    "CFG_FEC_BYPASS_3",
#if RU_INCLUDE_DESC
    "",
    "Bypass the LDPC FEC decoder.  Codewords are passed directly from the"
    "framer to the transcoder in this mode.",
#endif
    LDPC_LDPC_CWB_CTRL_3_CFG_FEC_BYPASS_3_FIELD_MASK,
    0,
    LDPC_LDPC_CWB_CTRL_3_CFG_FEC_BYPASS_3_FIELD_WIDTH,
    LDPC_LDPC_CWB_CTRL_3_CFG_FEC_BYPASS_3_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_CWB_CTRL_3_CFG_NUM_FEC_FAILS_3
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_CWB_CTRL_3_CFG_NUM_FEC_FAILS_3_FIELD =
{
    "CFG_NUM_FEC_FAILS_3",
#if RU_INCLUDE_DESC
    "",
    "Number of consecutive decode fails in LDPC decoder before the"
    "persistent flag is set",
#endif
    LDPC_LDPC_CWB_CTRL_3_CFG_NUM_FEC_FAILS_3_FIELD_MASK,
    0,
    LDPC_LDPC_CWB_CTRL_3_CFG_NUM_FEC_FAILS_3_FIELD_WIDTH,
    LDPC_LDPC_CWB_CTRL_3_CFG_NUM_FEC_FAILS_3_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_CWB_FILL_THRESH_0_RESERVED0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_CWB_FILL_THRESH_0_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    LDPC_LDPC_CWB_FILL_THRESH_0_RESERVED0_FIELD_MASK,
    0,
    LDPC_LDPC_CWB_FILL_THRESH_0_RESERVED0_FIELD_WIDTH,
    LDPC_LDPC_CWB_FILL_THRESH_0_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_CWB_FILL_THRESH_0_CFG_CWB_FILL_THRESH_HI_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_CWB_FILL_THRESH_0_CFG_CWB_FILL_THRESH_HI_0_FIELD =
{
    "CFG_CWB_FILL_THRESH_HI_0",
#if RU_INCLUDE_DESC
    "",
    "Buffer fill level to set cfg_ldpc_iter_cnt_hi on, this is the buffer"
    "filling threshold.",
#endif
    LDPC_LDPC_CWB_FILL_THRESH_0_CFG_CWB_FILL_THRESH_HI_0_FIELD_MASK,
    0,
    LDPC_LDPC_CWB_FILL_THRESH_0_CFG_CWB_FILL_THRESH_HI_0_FIELD_WIDTH,
    LDPC_LDPC_CWB_FILL_THRESH_0_CFG_CWB_FILL_THRESH_HI_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_CWB_FILL_THRESH_0_CFG_CWB_FILL_THRESH_LO_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_CWB_FILL_THRESH_0_CFG_CWB_FILL_THRESH_LO_0_FIELD =
{
    "CFG_CWB_FILL_THRESH_LO_0",
#if RU_INCLUDE_DESC
    "",
    "Buffer fill level to set cfg_ldpc_iter_cnt_lo on, this is the buffer"
    "emtying threshold.",
#endif
    LDPC_LDPC_CWB_FILL_THRESH_0_CFG_CWB_FILL_THRESH_LO_0_FIELD_MASK,
    0,
    LDPC_LDPC_CWB_FILL_THRESH_0_CFG_CWB_FILL_THRESH_LO_0_FIELD_WIDTH,
    LDPC_LDPC_CWB_FILL_THRESH_0_CFG_CWB_FILL_THRESH_LO_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_CWB_FILL_THRESH_0_CFG_LDPC_ITER_CNT_HI_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_CWB_FILL_THRESH_0_CFG_LDPC_ITER_CNT_HI_0_FIELD =
{
    "CFG_LDPC_ITER_CNT_HI_0",
#if RU_INCLUDE_DESC
    "",
    "Number of iterations to set after buffer fill reaches the upper"
    "threshold (filling)",
#endif
    LDPC_LDPC_CWB_FILL_THRESH_0_CFG_LDPC_ITER_CNT_HI_0_FIELD_MASK,
    0,
    LDPC_LDPC_CWB_FILL_THRESH_0_CFG_LDPC_ITER_CNT_HI_0_FIELD_WIDTH,
    LDPC_LDPC_CWB_FILL_THRESH_0_CFG_LDPC_ITER_CNT_HI_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_CWB_FILL_THRESH_0_CFG_LDPC_ITER_CNT_LO_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_CWB_FILL_THRESH_0_CFG_LDPC_ITER_CNT_LO_0_FIELD =
{
    "CFG_LDPC_ITER_CNT_LO_0",
#if RU_INCLUDE_DESC
    "",
    "Number of iterations to set after buffer fill reaches the lower"
    "threshold (emptying)",
#endif
    LDPC_LDPC_CWB_FILL_THRESH_0_CFG_LDPC_ITER_CNT_LO_0_FIELD_MASK,
    0,
    LDPC_LDPC_CWB_FILL_THRESH_0_CFG_LDPC_ITER_CNT_LO_0_FIELD_WIDTH,
    LDPC_LDPC_CWB_FILL_THRESH_0_CFG_LDPC_ITER_CNT_LO_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_CWB_FILL_THRESH_0_RESERVED1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_CWB_FILL_THRESH_0_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    LDPC_LDPC_CWB_FILL_THRESH_0_RESERVED1_FIELD_MASK,
    0,
    LDPC_LDPC_CWB_FILL_THRESH_0_RESERVED1_FIELD_WIDTH,
    LDPC_LDPC_CWB_FILL_THRESH_0_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_CWB_FILL_THRESH_0_CFG_CWB_LDPC_ITER_EN_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_CWB_FILL_THRESH_0_CFG_CWB_LDPC_ITER_EN_0_FIELD =
{
    "CFG_CWB_LDPC_ITER_EN_0",
#if RU_INCLUDE_DESC
    "",
    "Enable CWB to control the number of LDPC iterations.",
#endif
    LDPC_LDPC_CWB_FILL_THRESH_0_CFG_CWB_LDPC_ITER_EN_0_FIELD_MASK,
    0,
    LDPC_LDPC_CWB_FILL_THRESH_0_CFG_CWB_LDPC_ITER_EN_0_FIELD_WIDTH,
    LDPC_LDPC_CWB_FILL_THRESH_0_CFG_CWB_LDPC_ITER_EN_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_CWB_FILL_THRESH_1_RESERVED0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_CWB_FILL_THRESH_1_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    LDPC_LDPC_CWB_FILL_THRESH_1_RESERVED0_FIELD_MASK,
    0,
    LDPC_LDPC_CWB_FILL_THRESH_1_RESERVED0_FIELD_WIDTH,
    LDPC_LDPC_CWB_FILL_THRESH_1_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_CWB_FILL_THRESH_1_CFG_CWB_FILL_THRESH_HI_1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_CWB_FILL_THRESH_1_CFG_CWB_FILL_THRESH_HI_1_FIELD =
{
    "CFG_CWB_FILL_THRESH_HI_1",
#if RU_INCLUDE_DESC
    "",
    "Buffer fill level to set cfg_ldpc_iter_cnt_hi on, this is the buffer"
    "filling threshold.",
#endif
    LDPC_LDPC_CWB_FILL_THRESH_1_CFG_CWB_FILL_THRESH_HI_1_FIELD_MASK,
    0,
    LDPC_LDPC_CWB_FILL_THRESH_1_CFG_CWB_FILL_THRESH_HI_1_FIELD_WIDTH,
    LDPC_LDPC_CWB_FILL_THRESH_1_CFG_CWB_FILL_THRESH_HI_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_CWB_FILL_THRESH_1_CFG_CWB_FILL_THRESH_LO_1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_CWB_FILL_THRESH_1_CFG_CWB_FILL_THRESH_LO_1_FIELD =
{
    "CFG_CWB_FILL_THRESH_LO_1",
#if RU_INCLUDE_DESC
    "",
    "Buffer fill level to set cfg_ldpc_iter_cnt_lo on, this is the buffer"
    "emtying threshold.",
#endif
    LDPC_LDPC_CWB_FILL_THRESH_1_CFG_CWB_FILL_THRESH_LO_1_FIELD_MASK,
    0,
    LDPC_LDPC_CWB_FILL_THRESH_1_CFG_CWB_FILL_THRESH_LO_1_FIELD_WIDTH,
    LDPC_LDPC_CWB_FILL_THRESH_1_CFG_CWB_FILL_THRESH_LO_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_CWB_FILL_THRESH_1_CFG_LDPC_ITER_CNT_HI_1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_CWB_FILL_THRESH_1_CFG_LDPC_ITER_CNT_HI_1_FIELD =
{
    "CFG_LDPC_ITER_CNT_HI_1",
#if RU_INCLUDE_DESC
    "",
    "Number of iterations to set after buffer fill reaches the upper"
    "threshold (filling)",
#endif
    LDPC_LDPC_CWB_FILL_THRESH_1_CFG_LDPC_ITER_CNT_HI_1_FIELD_MASK,
    0,
    LDPC_LDPC_CWB_FILL_THRESH_1_CFG_LDPC_ITER_CNT_HI_1_FIELD_WIDTH,
    LDPC_LDPC_CWB_FILL_THRESH_1_CFG_LDPC_ITER_CNT_HI_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_CWB_FILL_THRESH_1_CFG_LDPC_ITER_CNT_LO_1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_CWB_FILL_THRESH_1_CFG_LDPC_ITER_CNT_LO_1_FIELD =
{
    "CFG_LDPC_ITER_CNT_LO_1",
#if RU_INCLUDE_DESC
    "",
    "Number of iterations to set after buffer fill reaches the lower"
    "threshold (emptying)",
#endif
    LDPC_LDPC_CWB_FILL_THRESH_1_CFG_LDPC_ITER_CNT_LO_1_FIELD_MASK,
    0,
    LDPC_LDPC_CWB_FILL_THRESH_1_CFG_LDPC_ITER_CNT_LO_1_FIELD_WIDTH,
    LDPC_LDPC_CWB_FILL_THRESH_1_CFG_LDPC_ITER_CNT_LO_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_CWB_FILL_THRESH_1_RESERVED1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_CWB_FILL_THRESH_1_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    LDPC_LDPC_CWB_FILL_THRESH_1_RESERVED1_FIELD_MASK,
    0,
    LDPC_LDPC_CWB_FILL_THRESH_1_RESERVED1_FIELD_WIDTH,
    LDPC_LDPC_CWB_FILL_THRESH_1_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_CWB_FILL_THRESH_1_CFG_CWB_LDPC_ITER_EN_1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_CWB_FILL_THRESH_1_CFG_CWB_LDPC_ITER_EN_1_FIELD =
{
    "CFG_CWB_LDPC_ITER_EN_1",
#if RU_INCLUDE_DESC
    "",
    "Enable CWB to control the number of LDPC iterations.",
#endif
    LDPC_LDPC_CWB_FILL_THRESH_1_CFG_CWB_LDPC_ITER_EN_1_FIELD_MASK,
    0,
    LDPC_LDPC_CWB_FILL_THRESH_1_CFG_CWB_LDPC_ITER_EN_1_FIELD_WIDTH,
    LDPC_LDPC_CWB_FILL_THRESH_1_CFG_CWB_LDPC_ITER_EN_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_CWB_FILL_THRESH_2_RESERVED0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_CWB_FILL_THRESH_2_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    LDPC_LDPC_CWB_FILL_THRESH_2_RESERVED0_FIELD_MASK,
    0,
    LDPC_LDPC_CWB_FILL_THRESH_2_RESERVED0_FIELD_WIDTH,
    LDPC_LDPC_CWB_FILL_THRESH_2_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_CWB_FILL_THRESH_2_CFG_CWB_FILL_THRESH_HI_2
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_CWB_FILL_THRESH_2_CFG_CWB_FILL_THRESH_HI_2_FIELD =
{
    "CFG_CWB_FILL_THRESH_HI_2",
#if RU_INCLUDE_DESC
    "",
    "Buffer fill level to set cfg_ldpc_iter_cnt_hi on, this is the buffer"
    "filling threshold.",
#endif
    LDPC_LDPC_CWB_FILL_THRESH_2_CFG_CWB_FILL_THRESH_HI_2_FIELD_MASK,
    0,
    LDPC_LDPC_CWB_FILL_THRESH_2_CFG_CWB_FILL_THRESH_HI_2_FIELD_WIDTH,
    LDPC_LDPC_CWB_FILL_THRESH_2_CFG_CWB_FILL_THRESH_HI_2_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_CWB_FILL_THRESH_2_CFG_CWB_FILL_THRESH_LO_2
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_CWB_FILL_THRESH_2_CFG_CWB_FILL_THRESH_LO_2_FIELD =
{
    "CFG_CWB_FILL_THRESH_LO_2",
#if RU_INCLUDE_DESC
    "",
    "Buffer fill level to set cfg_ldpc_iter_cnt_lo on, this is the buffer"
    "emtying threshold.",
#endif
    LDPC_LDPC_CWB_FILL_THRESH_2_CFG_CWB_FILL_THRESH_LO_2_FIELD_MASK,
    0,
    LDPC_LDPC_CWB_FILL_THRESH_2_CFG_CWB_FILL_THRESH_LO_2_FIELD_WIDTH,
    LDPC_LDPC_CWB_FILL_THRESH_2_CFG_CWB_FILL_THRESH_LO_2_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_CWB_FILL_THRESH_2_CFG_LDPC_ITER_CNT_HI_2
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_CWB_FILL_THRESH_2_CFG_LDPC_ITER_CNT_HI_2_FIELD =
{
    "CFG_LDPC_ITER_CNT_HI_2",
#if RU_INCLUDE_DESC
    "",
    "Number of iterations to set after buffer fill reaches the upper"
    "threshold (filling)",
#endif
    LDPC_LDPC_CWB_FILL_THRESH_2_CFG_LDPC_ITER_CNT_HI_2_FIELD_MASK,
    0,
    LDPC_LDPC_CWB_FILL_THRESH_2_CFG_LDPC_ITER_CNT_HI_2_FIELD_WIDTH,
    LDPC_LDPC_CWB_FILL_THRESH_2_CFG_LDPC_ITER_CNT_HI_2_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_CWB_FILL_THRESH_2_CFG_LDPC_ITER_CNT_LO_2
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_CWB_FILL_THRESH_2_CFG_LDPC_ITER_CNT_LO_2_FIELD =
{
    "CFG_LDPC_ITER_CNT_LO_2",
#if RU_INCLUDE_DESC
    "",
    "Number of iterations to set after buffer fill reaches the lower"
    "threshold (emptying)",
#endif
    LDPC_LDPC_CWB_FILL_THRESH_2_CFG_LDPC_ITER_CNT_LO_2_FIELD_MASK,
    0,
    LDPC_LDPC_CWB_FILL_THRESH_2_CFG_LDPC_ITER_CNT_LO_2_FIELD_WIDTH,
    LDPC_LDPC_CWB_FILL_THRESH_2_CFG_LDPC_ITER_CNT_LO_2_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_CWB_FILL_THRESH_2_RESERVED1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_CWB_FILL_THRESH_2_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    LDPC_LDPC_CWB_FILL_THRESH_2_RESERVED1_FIELD_MASK,
    0,
    LDPC_LDPC_CWB_FILL_THRESH_2_RESERVED1_FIELD_WIDTH,
    LDPC_LDPC_CWB_FILL_THRESH_2_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_CWB_FILL_THRESH_2_CFG_CWB_LDPC_ITER_EN_2
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_CWB_FILL_THRESH_2_CFG_CWB_LDPC_ITER_EN_2_FIELD =
{
    "CFG_CWB_LDPC_ITER_EN_2",
#if RU_INCLUDE_DESC
    "",
    "Enable CWB to control the number of LDPC iterations.",
#endif
    LDPC_LDPC_CWB_FILL_THRESH_2_CFG_CWB_LDPC_ITER_EN_2_FIELD_MASK,
    0,
    LDPC_LDPC_CWB_FILL_THRESH_2_CFG_CWB_LDPC_ITER_EN_2_FIELD_WIDTH,
    LDPC_LDPC_CWB_FILL_THRESH_2_CFG_CWB_LDPC_ITER_EN_2_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_CWB_FILL_THRESH_3_RESERVED0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_CWB_FILL_THRESH_3_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    LDPC_LDPC_CWB_FILL_THRESH_3_RESERVED0_FIELD_MASK,
    0,
    LDPC_LDPC_CWB_FILL_THRESH_3_RESERVED0_FIELD_WIDTH,
    LDPC_LDPC_CWB_FILL_THRESH_3_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_CWB_FILL_THRESH_3_CFG_CWB_FILL_THRESH_HI_3
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_CWB_FILL_THRESH_3_CFG_CWB_FILL_THRESH_HI_3_FIELD =
{
    "CFG_CWB_FILL_THRESH_HI_3",
#if RU_INCLUDE_DESC
    "",
    "Buffer fill level to set cfg_ldpc_iter_cnt_hi on, this is the buffer"
    "filling threshold.",
#endif
    LDPC_LDPC_CWB_FILL_THRESH_3_CFG_CWB_FILL_THRESH_HI_3_FIELD_MASK,
    0,
    LDPC_LDPC_CWB_FILL_THRESH_3_CFG_CWB_FILL_THRESH_HI_3_FIELD_WIDTH,
    LDPC_LDPC_CWB_FILL_THRESH_3_CFG_CWB_FILL_THRESH_HI_3_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_CWB_FILL_THRESH_3_CFG_CWB_FILL_THRESH_LO_3
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_CWB_FILL_THRESH_3_CFG_CWB_FILL_THRESH_LO_3_FIELD =
{
    "CFG_CWB_FILL_THRESH_LO_3",
#if RU_INCLUDE_DESC
    "",
    "Buffer fill level to set cfg_ldpc_iter_cnt_lo on, this is the buffer"
    "emtying threshold.",
#endif
    LDPC_LDPC_CWB_FILL_THRESH_3_CFG_CWB_FILL_THRESH_LO_3_FIELD_MASK,
    0,
    LDPC_LDPC_CWB_FILL_THRESH_3_CFG_CWB_FILL_THRESH_LO_3_FIELD_WIDTH,
    LDPC_LDPC_CWB_FILL_THRESH_3_CFG_CWB_FILL_THRESH_LO_3_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_CWB_FILL_THRESH_3_CFG_LDPC_ITER_CNT_HI_3
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_CWB_FILL_THRESH_3_CFG_LDPC_ITER_CNT_HI_3_FIELD =
{
    "CFG_LDPC_ITER_CNT_HI_3",
#if RU_INCLUDE_DESC
    "",
    "Number of iterations to set after buffer fill reaches the upper"
    "threshold (filling)",
#endif
    LDPC_LDPC_CWB_FILL_THRESH_3_CFG_LDPC_ITER_CNT_HI_3_FIELD_MASK,
    0,
    LDPC_LDPC_CWB_FILL_THRESH_3_CFG_LDPC_ITER_CNT_HI_3_FIELD_WIDTH,
    LDPC_LDPC_CWB_FILL_THRESH_3_CFG_LDPC_ITER_CNT_HI_3_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_CWB_FILL_THRESH_3_CFG_LDPC_ITER_CNT_LO_3
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_CWB_FILL_THRESH_3_CFG_LDPC_ITER_CNT_LO_3_FIELD =
{
    "CFG_LDPC_ITER_CNT_LO_3",
#if RU_INCLUDE_DESC
    "",
    "Number of iterations to set after buffer fill reaches the lower"
    "threshold (emptying)",
#endif
    LDPC_LDPC_CWB_FILL_THRESH_3_CFG_LDPC_ITER_CNT_LO_3_FIELD_MASK,
    0,
    LDPC_LDPC_CWB_FILL_THRESH_3_CFG_LDPC_ITER_CNT_LO_3_FIELD_WIDTH,
    LDPC_LDPC_CWB_FILL_THRESH_3_CFG_LDPC_ITER_CNT_LO_3_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_CWB_FILL_THRESH_3_RESERVED1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_CWB_FILL_THRESH_3_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    LDPC_LDPC_CWB_FILL_THRESH_3_RESERVED1_FIELD_MASK,
    0,
    LDPC_LDPC_CWB_FILL_THRESH_3_RESERVED1_FIELD_WIDTH,
    LDPC_LDPC_CWB_FILL_THRESH_3_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_CWB_FILL_THRESH_3_CFG_CWB_LDPC_ITER_EN_3
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_CWB_FILL_THRESH_3_CFG_CWB_LDPC_ITER_EN_3_FIELD =
{
    "CFG_CWB_LDPC_ITER_EN_3",
#if RU_INCLUDE_DESC
    "",
    "Enable CWB to control the number of LDPC iterations.",
#endif
    LDPC_LDPC_CWB_FILL_THRESH_3_CFG_CWB_LDPC_ITER_EN_3_FIELD_MASK,
    0,
    LDPC_LDPC_CWB_FILL_THRESH_3_CFG_CWB_LDPC_ITER_EN_3_FIELD_WIDTH,
    LDPC_LDPC_CWB_FILL_THRESH_3_CFG_CWB_LDPC_ITER_EN_3_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_ARB_CONFIG_RESERVED0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_ARB_CONFIG_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    LDPC_LDPC_ARB_CONFIG_RESERVED0_FIELD_MASK,
    0,
    LDPC_LDPC_ARB_CONFIG_RESERVED0_FIELD_WIDTH,
    LDPC_LDPC_ARB_CONFIG_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_ARB_CONFIG_CFG_CWB_ARB_MODE_1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_ARB_CONFIG_CFG_CWB_ARB_MODE_1_FIELD =
{
    "CFG_CWB_ARB_MODE_1",
#if RU_INCLUDE_DESC
    "",
    "Channel 2/3 arbitration mode:"
    "0: simple round robin (default)"
    "1: buffer depth priority"
    "2: always select channel 0"
    "3: always select channel 1",
#endif
    LDPC_LDPC_ARB_CONFIG_CFG_CWB_ARB_MODE_1_FIELD_MASK,
    0,
    LDPC_LDPC_ARB_CONFIG_CFG_CWB_ARB_MODE_1_FIELD_WIDTH,
    LDPC_LDPC_ARB_CONFIG_CFG_CWB_ARB_MODE_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_ARB_CONFIG_RESERVED1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_ARB_CONFIG_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    LDPC_LDPC_ARB_CONFIG_RESERVED1_FIELD_MASK,
    0,
    LDPC_LDPC_ARB_CONFIG_RESERVED1_FIELD_WIDTH,
    LDPC_LDPC_ARB_CONFIG_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_ARB_CONFIG_CFG_CWB_ARB_MODE_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_ARB_CONFIG_CFG_CWB_ARB_MODE_0_FIELD =
{
    "CFG_CWB_ARB_MODE_0",
#if RU_INCLUDE_DESC
    "",
    "Channel 0/1 arbitration mode:"
    "0: simple round robin (default)"
    "1: buffer depth priority"
    "2: always select channel 0"
    "3: always select channel 1",
#endif
    LDPC_LDPC_ARB_CONFIG_CFG_CWB_ARB_MODE_0_FIELD_MASK,
    0,
    LDPC_LDPC_ARB_CONFIG_CFG_CWB_ARB_MODE_0_FIELD_WIDTH,
    LDPC_LDPC_ARB_CONFIG_CFG_CWB_ARB_MODE_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_CTRL_0_RESERVED0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_CTRL_0_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    LDPC_LDPC_DEC_CTRL_0_RESERVED0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_CTRL_0_RESERVED0_FIELD_WIDTH,
    LDPC_LDPC_DEC_CTRL_0_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_CTRL_0_CFG_LDPC_DEC_SOFTDATA_EN_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_CTRL_0_CFG_LDPC_DEC_SOFTDATA_EN_0_FIELD =
{
    "CFG_LDPC_DEC_SOFTDATA_EN_0",
#if RU_INCLUDE_DESC
    "",
    "Enable Soft Decoding",
#endif
    LDPC_LDPC_DEC_CTRL_0_CFG_LDPC_DEC_SOFTDATA_EN_0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_CTRL_0_CFG_LDPC_DEC_SOFTDATA_EN_0_FIELD_WIDTH,
    LDPC_LDPC_DEC_CTRL_0_CFG_LDPC_DEC_SOFTDATA_EN_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_CTRL_0_CFG_WAN_ONU_MODE_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_CTRL_0_CFG_WAN_ONU_MODE_0_FIELD =
{
    "CFG_WAN_ONU_MODE_0",
#if RU_INCLUDE_DESC
    "",
    "WAN ONU Path Active (Combine with HSP mode to enable WAN ONU HSP,"
    "otherwise WAN ONU IEEE)",
#endif
    LDPC_LDPC_DEC_CTRL_0_CFG_WAN_ONU_MODE_0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_CTRL_0_CFG_WAN_ONU_MODE_0_FIELD_WIDTH,
    LDPC_LDPC_DEC_CTRL_0_CFG_WAN_ONU_MODE_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_CTRL_0_CFG_HSP_HIGH_MARGIN_MODE_EN_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_CTRL_0_CFG_HSP_HIGH_MARGIN_MODE_EN_0_FIELD =
{
    "CFG_HSP_HIGH_MARGIN_MODE_EN_0",
#if RU_INCLUDE_DESC
    "",
    "HSP Mode",
#endif
    LDPC_LDPC_DEC_CTRL_0_CFG_HSP_HIGH_MARGIN_MODE_EN_0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_CTRL_0_CFG_HSP_HIGH_MARGIN_MODE_EN_0_FIELD_WIDTH,
    LDPC_LDPC_DEC_CTRL_0_CFG_HSP_HIGH_MARGIN_MODE_EN_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_CTRL_0_CFG_ITU_HSP_PUNCTURING_MODE_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_CTRL_0_CFG_ITU_HSP_PUNCTURING_MODE_0_FIELD =
{
    "CFG_ITU_HSP_PUNCTURING_MODE_0",
#if RU_INCLUDE_DESC
    "",
    "HSP Mode",
#endif
    LDPC_LDPC_DEC_CTRL_0_CFG_ITU_HSP_PUNCTURING_MODE_0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_CTRL_0_CFG_ITU_HSP_PUNCTURING_MODE_0_FIELD_WIDTH,
    LDPC_LDPC_DEC_CTRL_0_CFG_ITU_HSP_PUNCTURING_MODE_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_CTRL_0_CFG_ITU_HSP_MODE_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_CTRL_0_CFG_ITU_HSP_MODE_0_FIELD =
{
    "CFG_ITU_HSP_MODE_0",
#if RU_INCLUDE_DESC
    "",
    "ITU Mode Enable (MSA Default), set cfg_itu_hsp_puncturing_mode for"
    "HSP mode",
#endif
    LDPC_LDPC_DEC_CTRL_0_CFG_ITU_HSP_MODE_0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_CTRL_0_CFG_ITU_HSP_MODE_0_FIELD_WIDTH,
    LDPC_LDPC_DEC_CTRL_0_CFG_ITU_HSP_MODE_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_CTRL_0_CFG_LDPC_FWD_INIT_HD_IF_CW_MAX_ITER_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_CTRL_0_CFG_LDPC_FWD_INIT_HD_IF_CW_MAX_ITER_0_FIELD =
{
    "CFG_LDPC_FWD_INIT_HD_IF_CW_MAX_ITER_0",
#if RU_INCLUDE_DESC
    "",
    "Use transmitted codeword instead of current codeword if failure"
    "detected",
#endif
    LDPC_LDPC_DEC_CTRL_0_CFG_LDPC_FWD_INIT_HD_IF_CW_MAX_ITER_0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_CTRL_0_CFG_LDPC_FWD_INIT_HD_IF_CW_MAX_ITER_0_FIELD_WIDTH,
    LDPC_LDPC_DEC_CTRL_0_CFG_LDPC_FWD_INIT_HD_IF_CW_MAX_ITER_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_CTRL_0_CFG_XXV_LDPC_DEC_INTERNAL_ENDIAN_SWAP_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_CTRL_0_CFG_XXV_LDPC_DEC_INTERNAL_ENDIAN_SWAP_0_FIELD =
{
    "CFG_XXV_LDPC_DEC_INTERNAL_ENDIAN_SWAP_0",
#if RU_INCLUDE_DESC
    "",
    "Internal endian swap of circulant",
#endif
    LDPC_LDPC_DEC_CTRL_0_CFG_XXV_LDPC_DEC_INTERNAL_ENDIAN_SWAP_0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_CTRL_0_CFG_XXV_LDPC_DEC_INTERNAL_ENDIAN_SWAP_0_FIELD_WIDTH,
    LDPC_LDPC_DEC_CTRL_0_CFG_XXV_LDPC_DEC_INTERNAL_ENDIAN_SWAP_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_CTRL_0_RESERVED1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_CTRL_0_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    LDPC_LDPC_DEC_CTRL_0_RESERVED1_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_CTRL_0_RESERVED1_FIELD_WIDTH,
    LDPC_LDPC_DEC_CTRL_0_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_CTRL_0_CFG_XXV_LDPC_DEC_LAYER_7_START_SWAP_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_CTRL_0_CFG_XXV_LDPC_DEC_LAYER_7_START_SWAP_0_FIELD =
{
    "CFG_XXV_LDPC_DEC_LAYER_7_START_SWAP_0",
#if RU_INCLUDE_DESC
    "",
    "Start LPO from L7 instead of L1.  This reduces decoder latency by 72"
    "cycles.",
#endif
    LDPC_LDPC_DEC_CTRL_0_CFG_XXV_LDPC_DEC_LAYER_7_START_SWAP_0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_CTRL_0_CFG_XXV_LDPC_DEC_LAYER_7_START_SWAP_0_FIELD_WIDTH,
    LDPC_LDPC_DEC_CTRL_0_CFG_XXV_LDPC_DEC_LAYER_7_START_SWAP_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_CTRL_0_CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_CTRL_0_CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_0_FIELD =
{
    "CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_0",
#if RU_INCLUDE_DESC
    "",
    "Number of iterations to run before declaring non-convergence and"
    "codeword fail",
#endif
    LDPC_LDPC_DEC_CTRL_0_CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_CTRL_0_CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_0_FIELD_WIDTH,
    LDPC_LDPC_DEC_CTRL_0_CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_CTRL_0_RESERVED2
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_CTRL_0_RESERVED2_FIELD =
{
    "RESERVED2",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    LDPC_LDPC_DEC_CTRL_0_RESERVED2_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_CTRL_0_RESERVED2_FIELD_WIDTH,
    LDPC_LDPC_DEC_CTRL_0_RESERVED2_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_CTRL_0_CFG_XXV_LDPC_ENC_BYPASS_FULL_ITLVR_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_CTRL_0_CFG_XXV_LDPC_ENC_BYPASS_FULL_ITLVR_0_FIELD =
{
    "CFG_XXV_LDPC_ENC_BYPASS_FULL_ITLVR_0",
#if RU_INCLUDE_DESC
    "",
    "Bypass encoder side full interleaver",
#endif
    LDPC_LDPC_DEC_CTRL_0_CFG_XXV_LDPC_ENC_BYPASS_FULL_ITLVR_0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_CTRL_0_CFG_XXV_LDPC_ENC_BYPASS_FULL_ITLVR_0_FIELD_WIDTH,
    LDPC_LDPC_DEC_CTRL_0_CFG_XXV_LDPC_ENC_BYPASS_FULL_ITLVR_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_CTRL_0_CFG_XXV_LDPC_ENC_BYPASS_USER_DITLVR_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_CTRL_0_CFG_XXV_LDPC_ENC_BYPASS_USER_DITLVR_0_FIELD =
{
    "CFG_XXV_LDPC_ENC_BYPASS_USER_DITLVR_0",
#if RU_INCLUDE_DESC
    "",
    "Bypass encoder side user data deinterleaver",
#endif
    LDPC_LDPC_DEC_CTRL_0_CFG_XXV_LDPC_ENC_BYPASS_USER_DITLVR_0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_CTRL_0_CFG_XXV_LDPC_ENC_BYPASS_USER_DITLVR_0_FIELD_WIDTH,
    LDPC_LDPC_DEC_CTRL_0_CFG_XXV_LDPC_ENC_BYPASS_USER_DITLVR_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_CTRL_0_CFG_XXV_LDPC_DEC_BYPASS_ITLVR_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_CTRL_0_CFG_XXV_LDPC_DEC_BYPASS_ITLVR_0_FIELD =
{
    "CFG_XXV_LDPC_DEC_BYPASS_ITLVR_0",
#if RU_INCLUDE_DESC
    "",
    "Bypass decoder side interleaver",
#endif
    LDPC_LDPC_DEC_CTRL_0_CFG_XXV_LDPC_DEC_BYPASS_ITLVR_0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_CTRL_0_CFG_XXV_LDPC_DEC_BYPASS_ITLVR_0_FIELD_WIDTH,
    LDPC_LDPC_DEC_CTRL_0_CFG_XXV_LDPC_DEC_BYPASS_ITLVR_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_CTRL_0_CFG_XXV_LDPC_DEC_BYPASS_DITLVR_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_CTRL_0_CFG_XXV_LDPC_DEC_BYPASS_DITLVR_0_FIELD =
{
    "CFG_XXV_LDPC_DEC_BYPASS_DITLVR_0",
#if RU_INCLUDE_DESC
    "",
    "Bypass decoder side deinterleaver",
#endif
    LDPC_LDPC_DEC_CTRL_0_CFG_XXV_LDPC_DEC_BYPASS_DITLVR_0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_CTRL_0_CFG_XXV_LDPC_DEC_BYPASS_DITLVR_0_FIELD_WIDTH,
    LDPC_LDPC_DEC_CTRL_0_CFG_XXV_LDPC_DEC_BYPASS_DITLVR_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_SCALE_0_RESERVED0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_SCALE_0_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    LDPC_LDPC_DEC_SCALE_0_RESERVED0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_SCALE_0_RESERVED0_FIELD_WIDTH,
    LDPC_LDPC_DEC_SCALE_0_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_SCALE_0_CFG_XXV_LDPC_DEC_SCALE_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_SCALE_0_CFG_XXV_LDPC_DEC_SCALE_0_FIELD =
{
    "CFG_XXV_LDPC_DEC_SCALE_0",
#if RU_INCLUDE_DESC
    "",
    "c2v scaling fixed point"
    ""
    "Floating Pt  Fixed Pt"
    ""
    "0     0"
    ".125     1"
    ".25     2"
    ".375     3"
    ".5     4"
    ".625     5"
    ".75     6"
    ".875     7"
    "0     8"
    "-.125    9"
    "-.25     10"
    "-.375    11"
    "-.5     12"
    "-.625    13"
    "-.75     14"
    "-.875    15"
    ""
    "Set to .75/6",
#endif
    LDPC_LDPC_DEC_SCALE_0_CFG_XXV_LDPC_DEC_SCALE_0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_SCALE_0_CFG_XXV_LDPC_DEC_SCALE_0_FIELD_WIDTH,
    LDPC_LDPC_DEC_SCALE_0_CFG_XXV_LDPC_DEC_SCALE_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_LLR_MAX_0_RESERVED0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_LLR_MAX_0_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    LDPC_LDPC_DEC_LLR_MAX_0_RESERVED0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_LLR_MAX_0_RESERVED0_FIELD_WIDTH,
    LDPC_LDPC_DEC_LLR_MAX_0_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_LLR_MAX_0_CFG_XXV_LDPC_DEC_LLR_MAX_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_LLR_MAX_0_CFG_XXV_LDPC_DEC_LLR_MAX_0_FIELD =
{
    "CFG_XXV_LDPC_DEC_LLR_MAX_0",
#if RU_INCLUDE_DESC
    "",
    "max LLR fixed point"
    ""
    "0     0"
    ".125     1"
    ".25     2"
    ".375     3"
    ".5     4"
    ".625     5"
    ".75     6"
    ".875     7"
    "0     8"
    "-.125    9"
    "-.25     10"
    "-.375    11"
    "-.5     12"
    "-.625    13"
    "-.75     14"
    "-.875    15"
    ""
    "Set to .625/5",
#endif
    LDPC_LDPC_DEC_LLR_MAX_0_CFG_XXV_LDPC_DEC_LLR_MAX_0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_LLR_MAX_0_CFG_XXV_LDPC_DEC_LLR_MAX_0_FIELD_WIDTH,
    LDPC_LDPC_DEC_LLR_MAX_0_CFG_XXV_LDPC_DEC_LLR_MAX_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_LLR_SCALE_0_RESERVED0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_LLR_SCALE_0_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    LDPC_LDPC_DEC_LLR_SCALE_0_RESERVED0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_LLR_SCALE_0_RESERVED0_FIELD_WIDTH,
    LDPC_LDPC_DEC_LLR_SCALE_0_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_LLR_SCALE_0_CFG_XXV_LDPC_DEC_LLR_OFFSET_POS_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_LLR_SCALE_0_CFG_XXV_LDPC_DEC_LLR_OFFSET_POS_0_FIELD =
{
    "CFG_XXV_LDPC_DEC_LLR_OFFSET_POS_0",
#if RU_INCLUDE_DESC
    "",
    "Position into 256bit circulant to apply modified offset defined by"
    "cfg_xxv_ldpc_dec_llr_max_offset"
    ""
    "0: turns feature off"
    "1-66: applies modified LLR in the codeword up to this circulant"
    ""
    "Units are in decimal"
    ""
    "As an example, programming this register to 9 will cause the first"
    "10 circulants in a codeword"
    "to use the LLR max defined by cfg_xxv_ldpc_dec_llr_max_offset, while"
    "the remaining 57 circulants"
    "will use the default defined by cfg_xxv_ldpc_dec_llr_max",
#endif
    LDPC_LDPC_DEC_LLR_SCALE_0_CFG_XXV_LDPC_DEC_LLR_OFFSET_POS_0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_LLR_SCALE_0_CFG_XXV_LDPC_DEC_LLR_OFFSET_POS_0_FIELD_WIDTH,
    LDPC_LDPC_DEC_LLR_SCALE_0_CFG_XXV_LDPC_DEC_LLR_OFFSET_POS_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_LLR_SCALE_0_CFG_XXV_LDPC_DEC_LLR_MAX_OFFSET_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_LLR_SCALE_0_CFG_XXV_LDPC_DEC_LLR_MAX_OFFSET_0_FIELD =
{
    "CFG_XXV_LDPC_DEC_LLR_MAX_OFFSET_0",
#if RU_INCLUDE_DESC
    "",
    "max LLR fixed point for offset into codeword function"
    ""
    "0     0"
    ".125     1"
    ".25     2"
    ".375     3"
    ".5     4"
    ".625     5"
    ".75     6"
    ".875     7"
    "0     8"
    "-.125    9"
    "-.25     10"
    "-.375    11"
    "-.5     12"
    "-.625    13"
    "-.75     14"
    "-.875    15"
    ""
    "Set to .625/5",
#endif
    LDPC_LDPC_DEC_LLR_SCALE_0_CFG_XXV_LDPC_DEC_LLR_MAX_OFFSET_0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_LLR_SCALE_0_CFG_XXV_LDPC_DEC_LLR_MAX_OFFSET_0_FIELD_WIDTH,
    LDPC_LDPC_DEC_LLR_SCALE_0_CFG_XXV_LDPC_DEC_LLR_MAX_OFFSET_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_LLR_SCALE_0_CFG_XXV_LDPC_DEC_LLR_SCALE_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_LLR_SCALE_0_CFG_XXV_LDPC_DEC_LLR_SCALE_0_FIELD =
{
    "CFG_XXV_LDPC_DEC_LLR_SCALE_0",
#if RU_INCLUDE_DESC
    "",
    "LLR Scaling Factor"
    ""
    "Set to 0.",
#endif
    LDPC_LDPC_DEC_LLR_SCALE_0_CFG_XXV_LDPC_DEC_LLR_SCALE_0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_LLR_SCALE_0_CFG_XXV_LDPC_DEC_LLR_SCALE_0_FIELD_WIDTH,
    LDPC_LDPC_DEC_LLR_SCALE_0_CFG_XXV_LDPC_DEC_LLR_SCALE_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_0_RESERVED0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_0_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_0_RESERVED0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_0_RESERVED0_FIELD_WIDTH,
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_0_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_0_CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_3_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_0_CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_3_0_FIELD =
{
    "CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_3_0",
#if RU_INCLUDE_DESC
    "",
    "Max Iteration Count for Profile 3",
#endif
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_0_CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_3_0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_0_CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_3_0_FIELD_WIDTH,
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_0_CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_3_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_0_CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_2_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_0_CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_2_0_FIELD =
{
    "CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_2_0",
#if RU_INCLUDE_DESC
    "",
    "Max Iteration Count for Profile 2",
#endif
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_0_CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_2_0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_0_CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_2_0_FIELD_WIDTH,
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_0_CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_2_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_0_CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_1_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_0_CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_1_0_FIELD =
{
    "CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_1_0",
#if RU_INCLUDE_DESC
    "",
    "Max Iteration Count for Profile 1",
#endif
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_0_CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_1_0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_0_CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_1_0_FIELD_WIDTH,
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_0_CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_1_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_0_CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_0_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_0_CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_0_0_FIELD =
{
    "CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_0_0",
#if RU_INCLUDE_DESC
    "",
    "Max Iteration Count for Profile 0",
#endif
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_0_CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_0_0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_0_CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_0_0_FIELD_WIDTH,
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_0_CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_0_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_0_RESERVED1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_0_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_0_RESERVED1_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_0_RESERVED1_FIELD_WIDTH,
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_0_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_0_CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_EN_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_0_CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_EN_0_FIELD =
{
    "CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_EN_0",
#if RU_INCLUDE_DESC
    "",
    "Enable Profile Based Per ONU Max Iteration Function",
#endif
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_0_CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_EN_0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_0_CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_EN_0_FIELD_WIDTH,
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_0_CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_EN_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_EARLY_FAIL_DET_0_RESERVED0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_EARLY_FAIL_DET_0_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    LDPC_LDPC_DEC_EARLY_FAIL_DET_0_RESERVED0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_EARLY_FAIL_DET_0_RESERVED0_FIELD_WIDTH,
    LDPC_LDPC_DEC_EARLY_FAIL_DET_0_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_EARLY_FAIL_DET_0_CFG_LDPC_EARLY_CW_FAIL_PAR_CNT_THRESH_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_EARLY_FAIL_DET_0_CFG_LDPC_EARLY_CW_FAIL_PAR_CNT_THRESH_0_FIELD =
{
    "CFG_LDPC_EARLY_CW_FAIL_PAR_CNT_THRESH_0",
#if RU_INCLUDE_DESC
    "",
    "Failing Parity Check Value where Early Fail will occur",
#endif
    LDPC_LDPC_DEC_EARLY_FAIL_DET_0_CFG_LDPC_EARLY_CW_FAIL_PAR_CNT_THRESH_0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_EARLY_FAIL_DET_0_CFG_LDPC_EARLY_CW_FAIL_PAR_CNT_THRESH_0_FIELD_WIDTH,
    LDPC_LDPC_DEC_EARLY_FAIL_DET_0_CFG_LDPC_EARLY_CW_FAIL_PAR_CNT_THRESH_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_EARLY_FAIL_DET_0_CFG_LDPC_EARLY_CW_FAIL_DET_ITER_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_EARLY_FAIL_DET_0_CFG_LDPC_EARLY_CW_FAIL_DET_ITER_0_FIELD =
{
    "CFG_LDPC_EARLY_CW_FAIL_DET_ITER_0",
#if RU_INCLUDE_DESC
    "",
    "Iteration number where Early Fail Detection will be active",
#endif
    LDPC_LDPC_DEC_EARLY_FAIL_DET_0_CFG_LDPC_EARLY_CW_FAIL_DET_ITER_0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_EARLY_FAIL_DET_0_CFG_LDPC_EARLY_CW_FAIL_DET_ITER_0_FIELD_WIDTH,
    LDPC_LDPC_DEC_EARLY_FAIL_DET_0_CFG_LDPC_EARLY_CW_FAIL_DET_ITER_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_EARLY_FAIL_DET_0_RESERVED1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_EARLY_FAIL_DET_0_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    LDPC_LDPC_DEC_EARLY_FAIL_DET_0_RESERVED1_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_EARLY_FAIL_DET_0_RESERVED1_FIELD_WIDTH,
    LDPC_LDPC_DEC_EARLY_FAIL_DET_0_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_EARLY_FAIL_DET_0_CFG_LDPC_EARLY_CW_FAIL_DET_EN_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_EARLY_FAIL_DET_0_CFG_LDPC_EARLY_CW_FAIL_DET_EN_0_FIELD =
{
    "CFG_LDPC_EARLY_CW_FAIL_DET_EN_0",
#if RU_INCLUDE_DESC
    "",
    "Enable Early Failure Detection",
#endif
    LDPC_LDPC_DEC_EARLY_FAIL_DET_0_CFG_LDPC_EARLY_CW_FAIL_DET_EN_0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_EARLY_FAIL_DET_0_CFG_LDPC_EARLY_CW_FAIL_DET_EN_0_FIELD_WIDTH,
    LDPC_LDPC_DEC_EARLY_FAIL_DET_0_CFG_LDPC_EARLY_CW_FAIL_DET_EN_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_DYN_SCALING_0_RESERVED0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_DYN_SCALING_0_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    LDPC_LDPC_DEC_DYN_SCALING_0_RESERVED0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_DYN_SCALING_0_RESERVED0_FIELD_WIDTH,
    LDPC_LDPC_DEC_DYN_SCALING_0_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_DYN_SCALING_0_CFG_LDPC_DYNAMIC_C2V_SCALING_EN_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_DYN_SCALING_0_CFG_LDPC_DYNAMIC_C2V_SCALING_EN_0_FIELD =
{
    "CFG_LDPC_DYNAMIC_C2V_SCALING_EN_0",
#if RU_INCLUDE_DESC
    "",
    "Enable dynamic C2V scaling",
#endif
    LDPC_LDPC_DEC_DYN_SCALING_0_CFG_LDPC_DYNAMIC_C2V_SCALING_EN_0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_DYN_SCALING_0_CFG_LDPC_DYNAMIC_C2V_SCALING_EN_0_FIELD_WIDTH,
    LDPC_LDPC_DEC_DYN_SCALING_0_CFG_LDPC_DYNAMIC_C2V_SCALING_EN_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_7_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_7_0_FIELD =
{
    "CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_7_0",
#if RU_INCLUDE_DESC
    "",
    "Dynamic Scaling Threshold 7",
#endif
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_7_0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_7_0_FIELD_WIDTH,
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_7_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_6_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_6_0_FIELD =
{
    "CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_6_0",
#if RU_INCLUDE_DESC
    "",
    "Dynamic Scaling Threshold 6",
#endif
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_6_0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_6_0_FIELD_WIDTH,
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_6_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_5_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_5_0_FIELD =
{
    "CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_5_0",
#if RU_INCLUDE_DESC
    "",
    "Dynamic Scaling Threshold 5",
#endif
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_5_0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_5_0_FIELD_WIDTH,
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_5_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_4_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_4_0_FIELD =
{
    "CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_4_0",
#if RU_INCLUDE_DESC
    "",
    "Dynamic Scaling Threshold 4",
#endif
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_4_0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_4_0_FIELD_WIDTH,
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_4_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_3_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_3_0_FIELD =
{
    "CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_3_0",
#if RU_INCLUDE_DESC
    "",
    "Dynamic Scaling Threshold 3",
#endif
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_3_0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_3_0_FIELD_WIDTH,
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_3_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_2_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_2_0_FIELD =
{
    "CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_2_0",
#if RU_INCLUDE_DESC
    "",
    "Dynamic Scaling Threshold 2",
#endif
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_2_0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_2_0_FIELD_WIDTH,
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_2_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_1_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_1_0_FIELD =
{
    "CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_1_0",
#if RU_INCLUDE_DESC
    "",
    "Dynamic Scaling Threshold 1",
#endif
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_1_0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_1_0_FIELD_WIDTH,
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_1_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_0_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_0_0_FIELD =
{
    "CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_0_0",
#if RU_INCLUDE_DESC
    "",
    "Dynamic Scaling Threshold 0",
#endif
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_0_0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_0_0_FIELD_WIDTH,
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_0_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_15_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_15_0_FIELD =
{
    "CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_15_0",
#if RU_INCLUDE_DESC
    "",
    "Dynamic Scaling Threshold 15",
#endif
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_15_0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_15_0_FIELD_WIDTH,
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_15_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_14_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_14_0_FIELD =
{
    "CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_14_0",
#if RU_INCLUDE_DESC
    "",
    "Dynamic Scaling Threshold 14",
#endif
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_14_0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_14_0_FIELD_WIDTH,
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_14_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_13_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_13_0_FIELD =
{
    "CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_13_0",
#if RU_INCLUDE_DESC
    "",
    "Dynamic Scaling Threshold 13",
#endif
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_13_0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_13_0_FIELD_WIDTH,
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_13_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_12_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_12_0_FIELD =
{
    "CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_12_0",
#if RU_INCLUDE_DESC
    "",
    "Dynamic Scaling Threshold 12",
#endif
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_12_0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_12_0_FIELD_WIDTH,
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_12_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_11_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_11_0_FIELD =
{
    "CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_11_0",
#if RU_INCLUDE_DESC
    "",
    "Dynamic Scaling Threshold 11",
#endif
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_11_0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_11_0_FIELD_WIDTH,
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_11_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_10_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_10_0_FIELD =
{
    "CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_10_0",
#if RU_INCLUDE_DESC
    "",
    "Dynamic Scaling Threshold 10",
#endif
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_10_0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_10_0_FIELD_WIDTH,
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_10_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_9_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_9_0_FIELD =
{
    "CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_9_0",
#if RU_INCLUDE_DESC
    "",
    "Dynamic Scaling Threshold 9",
#endif
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_9_0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_9_0_FIELD_WIDTH,
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_9_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_8_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_8_0_FIELD =
{
    "CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_8_0",
#if RU_INCLUDE_DESC
    "",
    "Dynamic Scaling Threshold 8",
#endif
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_8_0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_8_0_FIELD_WIDTH,
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_8_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_LOAD_DET_0_RESERVED0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_LOAD_DET_0_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    LDPC_LDPC_DEC_LOAD_DET_0_RESERVED0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_LOAD_DET_0_RESERVED0_FIELD_WIDTH,
    LDPC_LDPC_DEC_LOAD_DET_0_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_LOAD_DET_0_CFG_LDPC_DEC_CLR_RT_STATUS_AVG_ITER_CNT_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_LOAD_DET_0_CFG_LDPC_DEC_CLR_RT_STATUS_AVG_ITER_CNT_0_FIELD =
{
    "CFG_LDPC_DEC_CLR_RT_STATUS_AVG_ITER_CNT_0",
#if RU_INCLUDE_DESC
    "",
    "Reset the average iteration count.  Set to 1 to activate clear"
    "routine.  This bit will self-clear to 0.",
#endif
    LDPC_LDPC_DEC_LOAD_DET_0_CFG_LDPC_DEC_CLR_RT_STATUS_AVG_ITER_CNT_0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_LOAD_DET_0_CFG_LDPC_DEC_CLR_RT_STATUS_AVG_ITER_CNT_0_FIELD_WIDTH,
    LDPC_LDPC_DEC_LOAD_DET_0_CFG_LDPC_DEC_CLR_RT_STATUS_AVG_ITER_CNT_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_LOAD_DET_0_RESERVED1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_LOAD_DET_0_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    LDPC_LDPC_DEC_LOAD_DET_0_RESERVED1_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_LOAD_DET_0_RESERVED1_FIELD_WIDTH,
    LDPC_LDPC_DEC_LOAD_DET_0_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_LOAD_DET_0_LDPC_DEC_RT_STATUS_AVG_ITER_CNT_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_LOAD_DET_0_LDPC_DEC_RT_STATUS_AVG_ITER_CNT_0_FIELD =
{
    "LDPC_DEC_RT_STATUS_AVG_ITER_CNT_0",
#if RU_INCLUDE_DESC
    "",
    "LDPC Decoder 0 Average Iteration Count over last 32 Codewords",
#endif
    LDPC_LDPC_DEC_LOAD_DET_0_LDPC_DEC_RT_STATUS_AVG_ITER_CNT_0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_LOAD_DET_0_LDPC_DEC_RT_STATUS_AVG_ITER_CNT_0_FIELD_WIDTH,
    LDPC_LDPC_DEC_LOAD_DET_0_LDPC_DEC_RT_STATUS_AVG_ITER_CNT_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_STAT_CW_CNT_0_XXV_LDPC_DEC_STAT_CW_CNT_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_STAT_CW_CNT_0_XXV_LDPC_DEC_STAT_CW_CNT_0_FIELD =
{
    "XXV_LDPC_DEC_STAT_CW_CNT_0",
#if RU_INCLUDE_DESC
    "",
    "CWs processed by LDPC Decoder",
#endif
    LDPC_LDPC_DEC_STAT_CW_CNT_0_XXV_LDPC_DEC_STAT_CW_CNT_0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_STAT_CW_CNT_0_XXV_LDPC_DEC_STAT_CW_CNT_0_FIELD_WIDTH,
    LDPC_LDPC_DEC_STAT_CW_CNT_0_XXV_LDPC_DEC_STAT_CW_CNT_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_STAT_CW_FAIL_CNT_0_XXV_LDPC_DEC_STAT_CW_FAIL_CNT_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_STAT_CW_FAIL_CNT_0_XXV_LDPC_DEC_STAT_CW_FAIL_CNT_0_FIELD =
{
    "XXV_LDPC_DEC_STAT_CW_FAIL_CNT_0",
#if RU_INCLUDE_DESC
    "",
    "CW which did not converge in max iterations",
#endif
    LDPC_LDPC_DEC_STAT_CW_FAIL_CNT_0_XXV_LDPC_DEC_STAT_CW_FAIL_CNT_0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_STAT_CW_FAIL_CNT_0_XXV_LDPC_DEC_STAT_CW_FAIL_CNT_0_FIELD_WIDTH,
    LDPC_LDPC_DEC_STAT_CW_FAIL_CNT_0_XXV_LDPC_DEC_STAT_CW_FAIL_CNT_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_STAT_BITERR_01_CNT_0_XXV_LDPC_DEC_STAT_BITERR_01_CNT_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_STAT_BITERR_01_CNT_0_XXV_LDPC_DEC_STAT_BITERR_01_CNT_0_FIELD =
{
    "XXV_LDPC_DEC_STAT_BITERR_01_CNT_0",
#if RU_INCLUDE_DESC
    "",
    "0 to 1 corrections",
#endif
    LDPC_LDPC_DEC_STAT_BITERR_01_CNT_0_XXV_LDPC_DEC_STAT_BITERR_01_CNT_0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_STAT_BITERR_01_CNT_0_XXV_LDPC_DEC_STAT_BITERR_01_CNT_0_FIELD_WIDTH,
    LDPC_LDPC_DEC_STAT_BITERR_01_CNT_0_XXV_LDPC_DEC_STAT_BITERR_01_CNT_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_STAT_BITERR_10_CNT_0_XXV_LDPC_DEC_STAT_BITERR_10_CNT_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_STAT_BITERR_10_CNT_0_XXV_LDPC_DEC_STAT_BITERR_10_CNT_0_FIELD =
{
    "XXV_LDPC_DEC_STAT_BITERR_10_CNT_0",
#if RU_INCLUDE_DESC
    "",
    "1 to 0 corrections",
#endif
    LDPC_LDPC_DEC_STAT_BITERR_10_CNT_0_XXV_LDPC_DEC_STAT_BITERR_10_CNT_0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_STAT_BITERR_10_CNT_0_XXV_LDPC_DEC_STAT_BITERR_10_CNT_0_FIELD_WIDTH,
    LDPC_LDPC_DEC_STAT_BITERR_10_CNT_0_XXV_LDPC_DEC_STAT_BITERR_10_CNT_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_ENC_ITU_ONU_TX_LATENCY_CFG_RESERVED0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_ENC_ITU_ONU_TX_LATENCY_CFG_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    LDPC_LDPC_ENC_ITU_ONU_TX_LATENCY_CFG_RESERVED0_FIELD_MASK,
    0,
    LDPC_LDPC_ENC_ITU_ONU_TX_LATENCY_CFG_RESERVED0_FIELD_WIDTH,
    LDPC_LDPC_ENC_ITU_ONU_TX_LATENCY_CFG_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_ENC_ITU_ONU_TX_LATENCY_CFG_CFG_LDPC_ENC_ITU_ONU_TX_LATENCY_THRESHOLD
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_ENC_ITU_ONU_TX_LATENCY_CFG_CFG_LDPC_ENC_ITU_ONU_TX_LATENCY_THRESHOLD_FIELD =
{
    "CFG_LDPC_ENC_ITU_ONU_TX_LATENCY_THRESHOLD",
#if RU_INCLUDE_DESC
    "",
    "Latency Matching FIFO to match latency through LDPC Encoder for ITU"
    "ONU TX."
    ""
    "Default(OLT TX): 0x60 for OLT TX."
    "ITU ONU TX: 0xc0",
#endif
    LDPC_LDPC_ENC_ITU_ONU_TX_LATENCY_CFG_CFG_LDPC_ENC_ITU_ONU_TX_LATENCY_THRESHOLD_FIELD_MASK,
    0,
    LDPC_LDPC_ENC_ITU_ONU_TX_LATENCY_CFG_CFG_LDPC_ENC_ITU_ONU_TX_LATENCY_THRESHOLD_FIELD_WIDTH,
    LDPC_LDPC_ENC_ITU_ONU_TX_LATENCY_CFG_CFG_LDPC_ENC_ITU_ONU_TX_LATENCY_THRESHOLD_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_CTRL_1_RESERVED0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_CTRL_1_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    LDPC_LDPC_DEC_CTRL_1_RESERVED0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_CTRL_1_RESERVED0_FIELD_WIDTH,
    LDPC_LDPC_DEC_CTRL_1_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_CTRL_1_CFG_ITU_HSP_PUNCTURING_MODE_1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_CTRL_1_CFG_ITU_HSP_PUNCTURING_MODE_1_FIELD =
{
    "CFG_ITU_HSP_PUNCTURING_MODE_1",
#if RU_INCLUDE_DESC
    "",
    "HSP Mode",
#endif
    LDPC_LDPC_DEC_CTRL_1_CFG_ITU_HSP_PUNCTURING_MODE_1_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_CTRL_1_CFG_ITU_HSP_PUNCTURING_MODE_1_FIELD_WIDTH,
    LDPC_LDPC_DEC_CTRL_1_CFG_ITU_HSP_PUNCTURING_MODE_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_CTRL_1_CFG_ITU_HSP_MODE_1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_CTRL_1_CFG_ITU_HSP_MODE_1_FIELD =
{
    "CFG_ITU_HSP_MODE_1",
#if RU_INCLUDE_DESC
    "",
    "ITU Mode Enable (MSA Default), set cfg_itu_hsp_puncturing_mode for"
    "HSP mode",
#endif
    LDPC_LDPC_DEC_CTRL_1_CFG_ITU_HSP_MODE_1_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_CTRL_1_CFG_ITU_HSP_MODE_1_FIELD_WIDTH,
    LDPC_LDPC_DEC_CTRL_1_CFG_ITU_HSP_MODE_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_CTRL_1_CFG_LDPC_FWD_INIT_HD_IF_CW_MAX_ITER_1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_CTRL_1_CFG_LDPC_FWD_INIT_HD_IF_CW_MAX_ITER_1_FIELD =
{
    "CFG_LDPC_FWD_INIT_HD_IF_CW_MAX_ITER_1",
#if RU_INCLUDE_DESC
    "",
    "Use transmitted codeword instead of current codeword if failure"
    "detected",
#endif
    LDPC_LDPC_DEC_CTRL_1_CFG_LDPC_FWD_INIT_HD_IF_CW_MAX_ITER_1_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_CTRL_1_CFG_LDPC_FWD_INIT_HD_IF_CW_MAX_ITER_1_FIELD_WIDTH,
    LDPC_LDPC_DEC_CTRL_1_CFG_LDPC_FWD_INIT_HD_IF_CW_MAX_ITER_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_CTRL_1_CFG_XXV_LDPC_DEC_INTERNAL_ENDIAN_SWAP_1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_CTRL_1_CFG_XXV_LDPC_DEC_INTERNAL_ENDIAN_SWAP_1_FIELD =
{
    "CFG_XXV_LDPC_DEC_INTERNAL_ENDIAN_SWAP_1",
#if RU_INCLUDE_DESC
    "",
    "Internal endian swap of circulant",
#endif
    LDPC_LDPC_DEC_CTRL_1_CFG_XXV_LDPC_DEC_INTERNAL_ENDIAN_SWAP_1_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_CTRL_1_CFG_XXV_LDPC_DEC_INTERNAL_ENDIAN_SWAP_1_FIELD_WIDTH,
    LDPC_LDPC_DEC_CTRL_1_CFG_XXV_LDPC_DEC_INTERNAL_ENDIAN_SWAP_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_CTRL_1_RESERVED1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_CTRL_1_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    LDPC_LDPC_DEC_CTRL_1_RESERVED1_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_CTRL_1_RESERVED1_FIELD_WIDTH,
    LDPC_LDPC_DEC_CTRL_1_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_CTRL_1_CFG_XXV_LDPC_DEC_LAYER_7_START_SWAP_1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_CTRL_1_CFG_XXV_LDPC_DEC_LAYER_7_START_SWAP_1_FIELD =
{
    "CFG_XXV_LDPC_DEC_LAYER_7_START_SWAP_1",
#if RU_INCLUDE_DESC
    "",
    "Start LPO from L7 instead of L1.  This reduces decoder latency by 72"
    "cycles.",
#endif
    LDPC_LDPC_DEC_CTRL_1_CFG_XXV_LDPC_DEC_LAYER_7_START_SWAP_1_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_CTRL_1_CFG_XXV_LDPC_DEC_LAYER_7_START_SWAP_1_FIELD_WIDTH,
    LDPC_LDPC_DEC_CTRL_1_CFG_XXV_LDPC_DEC_LAYER_7_START_SWAP_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_CTRL_1_CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_CTRL_1_CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_1_FIELD =
{
    "CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_1",
#if RU_INCLUDE_DESC
    "",
    "Number of iterations to run before declaring non-convergence and"
    "codeword fail",
#endif
    LDPC_LDPC_DEC_CTRL_1_CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_1_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_CTRL_1_CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_1_FIELD_WIDTH,
    LDPC_LDPC_DEC_CTRL_1_CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_CTRL_1_RESERVED2
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_CTRL_1_RESERVED2_FIELD =
{
    "RESERVED2",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    LDPC_LDPC_DEC_CTRL_1_RESERVED2_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_CTRL_1_RESERVED2_FIELD_WIDTH,
    LDPC_LDPC_DEC_CTRL_1_RESERVED2_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_CTRL_1_CFG_XXV_LDPC_ENC_BYPASS_FULL_ITLVR_1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_CTRL_1_CFG_XXV_LDPC_ENC_BYPASS_FULL_ITLVR_1_FIELD =
{
    "CFG_XXV_LDPC_ENC_BYPASS_FULL_ITLVR_1",
#if RU_INCLUDE_DESC
    "",
    "Bypass encoder side full interleaver",
#endif
    LDPC_LDPC_DEC_CTRL_1_CFG_XXV_LDPC_ENC_BYPASS_FULL_ITLVR_1_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_CTRL_1_CFG_XXV_LDPC_ENC_BYPASS_FULL_ITLVR_1_FIELD_WIDTH,
    LDPC_LDPC_DEC_CTRL_1_CFG_XXV_LDPC_ENC_BYPASS_FULL_ITLVR_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_CTRL_1_CFG_XXV_LDPC_ENC_BYPASS_USER_DITLVR_1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_CTRL_1_CFG_XXV_LDPC_ENC_BYPASS_USER_DITLVR_1_FIELD =
{
    "CFG_XXV_LDPC_ENC_BYPASS_USER_DITLVR_1",
#if RU_INCLUDE_DESC
    "",
    "Bypass encoder side user data deinterleaver",
#endif
    LDPC_LDPC_DEC_CTRL_1_CFG_XXV_LDPC_ENC_BYPASS_USER_DITLVR_1_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_CTRL_1_CFG_XXV_LDPC_ENC_BYPASS_USER_DITLVR_1_FIELD_WIDTH,
    LDPC_LDPC_DEC_CTRL_1_CFG_XXV_LDPC_ENC_BYPASS_USER_DITLVR_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_CTRL_1_CFG_XXV_LDPC_DEC_BYPASS_ITLVR_1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_CTRL_1_CFG_XXV_LDPC_DEC_BYPASS_ITLVR_1_FIELD =
{
    "CFG_XXV_LDPC_DEC_BYPASS_ITLVR_1",
#if RU_INCLUDE_DESC
    "",
    "Bypass decoder side interleaver",
#endif
    LDPC_LDPC_DEC_CTRL_1_CFG_XXV_LDPC_DEC_BYPASS_ITLVR_1_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_CTRL_1_CFG_XXV_LDPC_DEC_BYPASS_ITLVR_1_FIELD_WIDTH,
    LDPC_LDPC_DEC_CTRL_1_CFG_XXV_LDPC_DEC_BYPASS_ITLVR_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_CTRL_1_CFG_XXV_LDPC_DEC_BYPASS_DITLVR_1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_CTRL_1_CFG_XXV_LDPC_DEC_BYPASS_DITLVR_1_FIELD =
{
    "CFG_XXV_LDPC_DEC_BYPASS_DITLVR_1",
#if RU_INCLUDE_DESC
    "",
    "Bypass decoder side deinterleaver",
#endif
    LDPC_LDPC_DEC_CTRL_1_CFG_XXV_LDPC_DEC_BYPASS_DITLVR_1_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_CTRL_1_CFG_XXV_LDPC_DEC_BYPASS_DITLVR_1_FIELD_WIDTH,
    LDPC_LDPC_DEC_CTRL_1_CFG_XXV_LDPC_DEC_BYPASS_DITLVR_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_SCALE_1_RESERVED0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_SCALE_1_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    LDPC_LDPC_DEC_SCALE_1_RESERVED0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_SCALE_1_RESERVED0_FIELD_WIDTH,
    LDPC_LDPC_DEC_SCALE_1_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_SCALE_1_CFG_XXV_LDPC_DEC_SCALE_1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_SCALE_1_CFG_XXV_LDPC_DEC_SCALE_1_FIELD =
{
    "CFG_XXV_LDPC_DEC_SCALE_1",
#if RU_INCLUDE_DESC
    "",
    "c2v scaling fixed point"
    ""
    "Floating Pt  Fixed Pt"
    ""
    "0     0"
    ".125     1"
    ".25     2"
    ".375     3"
    ".5     4"
    ".625     5"
    ".75     6"
    ".875     7"
    "0     8"
    "-.125    9"
    "-.25     10"
    "-.375    11"
    "-.5     12"
    "-.625    13"
    "-.75     14"
    "-.875    15"
    ""
    "Set to .75/6",
#endif
    LDPC_LDPC_DEC_SCALE_1_CFG_XXV_LDPC_DEC_SCALE_1_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_SCALE_1_CFG_XXV_LDPC_DEC_SCALE_1_FIELD_WIDTH,
    LDPC_LDPC_DEC_SCALE_1_CFG_XXV_LDPC_DEC_SCALE_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_LLR_MAX_1_RESERVED0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_LLR_MAX_1_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    LDPC_LDPC_DEC_LLR_MAX_1_RESERVED0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_LLR_MAX_1_RESERVED0_FIELD_WIDTH,
    LDPC_LDPC_DEC_LLR_MAX_1_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_LLR_MAX_1_CFG_XXV_LDPC_DEC_LLR_MAX_1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_LLR_MAX_1_CFG_XXV_LDPC_DEC_LLR_MAX_1_FIELD =
{
    "CFG_XXV_LDPC_DEC_LLR_MAX_1",
#if RU_INCLUDE_DESC
    "",
    "max LLR fixed point"
    ""
    "0     0"
    ".125     1"
    ".25     2"
    ".375     3"
    ".5     4"
    ".625     5"
    ".75     6"
    ".875     7"
    "0     8"
    "-.125    9"
    "-.25     10"
    "-.375    11"
    "-.5     12"
    "-.625    13"
    "-.75     14"
    "-.875    15"
    ""
    "Set to .625/5",
#endif
    LDPC_LDPC_DEC_LLR_MAX_1_CFG_XXV_LDPC_DEC_LLR_MAX_1_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_LLR_MAX_1_CFG_XXV_LDPC_DEC_LLR_MAX_1_FIELD_WIDTH,
    LDPC_LDPC_DEC_LLR_MAX_1_CFG_XXV_LDPC_DEC_LLR_MAX_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_LLR_SCALE_1_RESERVED0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_LLR_SCALE_1_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    LDPC_LDPC_DEC_LLR_SCALE_1_RESERVED0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_LLR_SCALE_1_RESERVED0_FIELD_WIDTH,
    LDPC_LDPC_DEC_LLR_SCALE_1_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_LLR_SCALE_1_CFG_XXV_LDPC_DEC_LLR_OFFSET_POS_1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_LLR_SCALE_1_CFG_XXV_LDPC_DEC_LLR_OFFSET_POS_1_FIELD =
{
    "CFG_XXV_LDPC_DEC_LLR_OFFSET_POS_1",
#if RU_INCLUDE_DESC
    "",
    "Position into 256bit circulant to apply modified offset defined by"
    "cfg_xxv_ldpc_dec_llr_max_offset"
    ""
    "0: turns feature off"
    "1-66: applies modified LLR in the codeword up to this circulant"
    ""
    "Units are in decimal"
    ""
    "As an example, programming this register to 9 will cause the first"
    "10 circulants in a codeword"
    "to use the LLR max defined by cfg_xxv_ldpc_dec_llr_max_offset, while"
    "the remaining 57 circulants"
    "will use the default defined by cfg_xxv_ldpc_dec_llr_max",
#endif
    LDPC_LDPC_DEC_LLR_SCALE_1_CFG_XXV_LDPC_DEC_LLR_OFFSET_POS_1_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_LLR_SCALE_1_CFG_XXV_LDPC_DEC_LLR_OFFSET_POS_1_FIELD_WIDTH,
    LDPC_LDPC_DEC_LLR_SCALE_1_CFG_XXV_LDPC_DEC_LLR_OFFSET_POS_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_LLR_SCALE_1_CFG_XXV_LDPC_DEC_LLR_MAX_OFFSET_1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_LLR_SCALE_1_CFG_XXV_LDPC_DEC_LLR_MAX_OFFSET_1_FIELD =
{
    "CFG_XXV_LDPC_DEC_LLR_MAX_OFFSET_1",
#if RU_INCLUDE_DESC
    "",
    "max LLR fixed point for offset into codeword function"
    ""
    "0     0"
    ".125     1"
    ".25     2"
    ".375     3"
    ".5     4"
    ".625     5"
    ".75     6"
    ".875     7"
    "0     8"
    "-.125    9"
    "-.25     10"
    "-.375    11"
    "-.5     12"
    "-.625    13"
    "-.75     14"
    "-.875    15"
    ""
    "Set to .625/5",
#endif
    LDPC_LDPC_DEC_LLR_SCALE_1_CFG_XXV_LDPC_DEC_LLR_MAX_OFFSET_1_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_LLR_SCALE_1_CFG_XXV_LDPC_DEC_LLR_MAX_OFFSET_1_FIELD_WIDTH,
    LDPC_LDPC_DEC_LLR_SCALE_1_CFG_XXV_LDPC_DEC_LLR_MAX_OFFSET_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_LLR_SCALE_1_CFG_XXV_LDPC_DEC_LLR_SCALE_1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_LLR_SCALE_1_CFG_XXV_LDPC_DEC_LLR_SCALE_1_FIELD =
{
    "CFG_XXV_LDPC_DEC_LLR_SCALE_1",
#if RU_INCLUDE_DESC
    "",
    "LLR Scaling Factor"
    ""
    "Set to 0.",
#endif
    LDPC_LDPC_DEC_LLR_SCALE_1_CFG_XXV_LDPC_DEC_LLR_SCALE_1_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_LLR_SCALE_1_CFG_XXV_LDPC_DEC_LLR_SCALE_1_FIELD_WIDTH,
    LDPC_LDPC_DEC_LLR_SCALE_1_CFG_XXV_LDPC_DEC_LLR_SCALE_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_1_RESERVED0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_1_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_1_RESERVED0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_1_RESERVED0_FIELD_WIDTH,
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_1_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_1_CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_3_1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_1_CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_3_1_FIELD =
{
    "CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_3_1",
#if RU_INCLUDE_DESC
    "",
    "Max Iteration Count for Profile 3",
#endif
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_1_CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_3_1_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_1_CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_3_1_FIELD_WIDTH,
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_1_CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_3_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_1_CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_2_1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_1_CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_2_1_FIELD =
{
    "CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_2_1",
#if RU_INCLUDE_DESC
    "",
    "Max Iteration Count for Profile 2",
#endif
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_1_CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_2_1_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_1_CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_2_1_FIELD_WIDTH,
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_1_CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_2_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_1_CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_1_1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_1_CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_1_1_FIELD =
{
    "CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_1_1",
#if RU_INCLUDE_DESC
    "",
    "Max Iteration Count for Profile 1",
#endif
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_1_CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_1_1_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_1_CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_1_1_FIELD_WIDTH,
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_1_CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_1_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_1_CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_0_1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_1_CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_0_1_FIELD =
{
    "CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_0_1",
#if RU_INCLUDE_DESC
    "",
    "Max Iteration Count for Profile 0",
#endif
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_1_CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_0_1_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_1_CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_0_1_FIELD_WIDTH,
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_1_CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_0_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_1_RESERVED1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_1_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_1_RESERVED1_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_1_RESERVED1_FIELD_WIDTH,
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_1_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_1_CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_EN_1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_1_CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_EN_1_FIELD =
{
    "CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_EN_1",
#if RU_INCLUDE_DESC
    "",
    "Enable Profile Based Per ONU Max Iteration Function",
#endif
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_1_CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_EN_1_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_1_CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_EN_1_FIELD_WIDTH,
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_1_CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_EN_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_EARLY_FAIL_DET_1_RESERVED0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_EARLY_FAIL_DET_1_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    LDPC_LDPC_DEC_EARLY_FAIL_DET_1_RESERVED0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_EARLY_FAIL_DET_1_RESERVED0_FIELD_WIDTH,
    LDPC_LDPC_DEC_EARLY_FAIL_DET_1_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_EARLY_FAIL_DET_1_CFG_LDPC_EARLY_CW_FAIL_PAR_CNT_THRESH_1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_EARLY_FAIL_DET_1_CFG_LDPC_EARLY_CW_FAIL_PAR_CNT_THRESH_1_FIELD =
{
    "CFG_LDPC_EARLY_CW_FAIL_PAR_CNT_THRESH_1",
#if RU_INCLUDE_DESC
    "",
    "Failing Parity Check Value where Early Fail will occur",
#endif
    LDPC_LDPC_DEC_EARLY_FAIL_DET_1_CFG_LDPC_EARLY_CW_FAIL_PAR_CNT_THRESH_1_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_EARLY_FAIL_DET_1_CFG_LDPC_EARLY_CW_FAIL_PAR_CNT_THRESH_1_FIELD_WIDTH,
    LDPC_LDPC_DEC_EARLY_FAIL_DET_1_CFG_LDPC_EARLY_CW_FAIL_PAR_CNT_THRESH_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_EARLY_FAIL_DET_1_CFG_LDPC_EARLY_CW_FAIL_DET_ITER_1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_EARLY_FAIL_DET_1_CFG_LDPC_EARLY_CW_FAIL_DET_ITER_1_FIELD =
{
    "CFG_LDPC_EARLY_CW_FAIL_DET_ITER_1",
#if RU_INCLUDE_DESC
    "",
    "Iteration number where Early Fail Detection will be active",
#endif
    LDPC_LDPC_DEC_EARLY_FAIL_DET_1_CFG_LDPC_EARLY_CW_FAIL_DET_ITER_1_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_EARLY_FAIL_DET_1_CFG_LDPC_EARLY_CW_FAIL_DET_ITER_1_FIELD_WIDTH,
    LDPC_LDPC_DEC_EARLY_FAIL_DET_1_CFG_LDPC_EARLY_CW_FAIL_DET_ITER_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_EARLY_FAIL_DET_1_RESERVED1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_EARLY_FAIL_DET_1_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    LDPC_LDPC_DEC_EARLY_FAIL_DET_1_RESERVED1_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_EARLY_FAIL_DET_1_RESERVED1_FIELD_WIDTH,
    LDPC_LDPC_DEC_EARLY_FAIL_DET_1_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_EARLY_FAIL_DET_1_CFG_LDPC_EARLY_CW_FAIL_DET_EN_1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_EARLY_FAIL_DET_1_CFG_LDPC_EARLY_CW_FAIL_DET_EN_1_FIELD =
{
    "CFG_LDPC_EARLY_CW_FAIL_DET_EN_1",
#if RU_INCLUDE_DESC
    "",
    "Enable Early Failure Detection",
#endif
    LDPC_LDPC_DEC_EARLY_FAIL_DET_1_CFG_LDPC_EARLY_CW_FAIL_DET_EN_1_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_EARLY_FAIL_DET_1_CFG_LDPC_EARLY_CW_FAIL_DET_EN_1_FIELD_WIDTH,
    LDPC_LDPC_DEC_EARLY_FAIL_DET_1_CFG_LDPC_EARLY_CW_FAIL_DET_EN_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_DYN_SCALING_1_RESERVED0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_DYN_SCALING_1_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    LDPC_LDPC_DEC_DYN_SCALING_1_RESERVED0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_DYN_SCALING_1_RESERVED0_FIELD_WIDTH,
    LDPC_LDPC_DEC_DYN_SCALING_1_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_DYN_SCALING_1_CFG_LDPC_DYNAMIC_C2V_SCALING_EN_1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_DYN_SCALING_1_CFG_LDPC_DYNAMIC_C2V_SCALING_EN_1_FIELD =
{
    "CFG_LDPC_DYNAMIC_C2V_SCALING_EN_1",
#if RU_INCLUDE_DESC
    "",
    "Enable dynamic C2V scaling",
#endif
    LDPC_LDPC_DEC_DYN_SCALING_1_CFG_LDPC_DYNAMIC_C2V_SCALING_EN_1_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_DYN_SCALING_1_CFG_LDPC_DYNAMIC_C2V_SCALING_EN_1_FIELD_WIDTH,
    LDPC_LDPC_DEC_DYN_SCALING_1_CFG_LDPC_DYNAMIC_C2V_SCALING_EN_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_7_1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_7_1_FIELD =
{
    "CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_7_1",
#if RU_INCLUDE_DESC
    "",
    "Dynamic Scaling Threshold 7",
#endif
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_7_1_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_7_1_FIELD_WIDTH,
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_7_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_6_1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_6_1_FIELD =
{
    "CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_6_1",
#if RU_INCLUDE_DESC
    "",
    "Dynamic Scaling Threshold 6",
#endif
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_6_1_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_6_1_FIELD_WIDTH,
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_6_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_5_1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_5_1_FIELD =
{
    "CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_5_1",
#if RU_INCLUDE_DESC
    "",
    "Dynamic Scaling Threshold 5",
#endif
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_5_1_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_5_1_FIELD_WIDTH,
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_5_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_4_1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_4_1_FIELD =
{
    "CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_4_1",
#if RU_INCLUDE_DESC
    "",
    "Dynamic Scaling Threshold 4",
#endif
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_4_1_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_4_1_FIELD_WIDTH,
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_4_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_3_1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_3_1_FIELD =
{
    "CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_3_1",
#if RU_INCLUDE_DESC
    "",
    "Dynamic Scaling Threshold 3",
#endif
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_3_1_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_3_1_FIELD_WIDTH,
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_3_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_2_1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_2_1_FIELD =
{
    "CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_2_1",
#if RU_INCLUDE_DESC
    "",
    "Dynamic Scaling Threshold 2",
#endif
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_2_1_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_2_1_FIELD_WIDTH,
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_2_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_1_1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_1_1_FIELD =
{
    "CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_1_1",
#if RU_INCLUDE_DESC
    "",
    "Dynamic Scaling Threshold 1",
#endif
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_1_1_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_1_1_FIELD_WIDTH,
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_1_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_0_1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_0_1_FIELD =
{
    "CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_0_1",
#if RU_INCLUDE_DESC
    "",
    "Dynamic Scaling Threshold 0",
#endif
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_0_1_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_0_1_FIELD_WIDTH,
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_0_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_15_1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_15_1_FIELD =
{
    "CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_15_1",
#if RU_INCLUDE_DESC
    "",
    "Dynamic Scaling Threshold 15",
#endif
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_15_1_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_15_1_FIELD_WIDTH,
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_15_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_14_1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_14_1_FIELD =
{
    "CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_14_1",
#if RU_INCLUDE_DESC
    "",
    "Dynamic Scaling Threshold 14",
#endif
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_14_1_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_14_1_FIELD_WIDTH,
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_14_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_13_1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_13_1_FIELD =
{
    "CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_13_1",
#if RU_INCLUDE_DESC
    "",
    "Dynamic Scaling Threshold 13",
#endif
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_13_1_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_13_1_FIELD_WIDTH,
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_13_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_12_1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_12_1_FIELD =
{
    "CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_12_1",
#if RU_INCLUDE_DESC
    "",
    "Dynamic Scaling Threshold 12",
#endif
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_12_1_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_12_1_FIELD_WIDTH,
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_12_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_11_1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_11_1_FIELD =
{
    "CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_11_1",
#if RU_INCLUDE_DESC
    "",
    "Dynamic Scaling Threshold 11",
#endif
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_11_1_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_11_1_FIELD_WIDTH,
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_11_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_10_1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_10_1_FIELD =
{
    "CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_10_1",
#if RU_INCLUDE_DESC
    "",
    "Dynamic Scaling Threshold 10",
#endif
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_10_1_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_10_1_FIELD_WIDTH,
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_10_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_9_1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_9_1_FIELD =
{
    "CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_9_1",
#if RU_INCLUDE_DESC
    "",
    "Dynamic Scaling Threshold 9",
#endif
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_9_1_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_9_1_FIELD_WIDTH,
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_9_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_8_1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_8_1_FIELD =
{
    "CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_8_1",
#if RU_INCLUDE_DESC
    "",
    "Dynamic Scaling Threshold 8",
#endif
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_8_1_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_8_1_FIELD_WIDTH,
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_8_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_LOAD_DET_1_RESERVED0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_LOAD_DET_1_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    LDPC_LDPC_DEC_LOAD_DET_1_RESERVED0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_LOAD_DET_1_RESERVED0_FIELD_WIDTH,
    LDPC_LDPC_DEC_LOAD_DET_1_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_LOAD_DET_1_CFG_LDPC_DEC_CLR_RT_STATUS_AVG_ITER_CNT_1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_LOAD_DET_1_CFG_LDPC_DEC_CLR_RT_STATUS_AVG_ITER_CNT_1_FIELD =
{
    "CFG_LDPC_DEC_CLR_RT_STATUS_AVG_ITER_CNT_1",
#if RU_INCLUDE_DESC
    "",
    "Reset the average iteration count.  Set to 1 to activate clear"
    "routine.  This bit will self-clear to 0.",
#endif
    LDPC_LDPC_DEC_LOAD_DET_1_CFG_LDPC_DEC_CLR_RT_STATUS_AVG_ITER_CNT_1_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_LOAD_DET_1_CFG_LDPC_DEC_CLR_RT_STATUS_AVG_ITER_CNT_1_FIELD_WIDTH,
    LDPC_LDPC_DEC_LOAD_DET_1_CFG_LDPC_DEC_CLR_RT_STATUS_AVG_ITER_CNT_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_LOAD_DET_1_RESERVED1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_LOAD_DET_1_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    LDPC_LDPC_DEC_LOAD_DET_1_RESERVED1_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_LOAD_DET_1_RESERVED1_FIELD_WIDTH,
    LDPC_LDPC_DEC_LOAD_DET_1_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_LOAD_DET_1_LDPC_DEC_RT_STATUS_AVG_ITER_CNT_1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_LOAD_DET_1_LDPC_DEC_RT_STATUS_AVG_ITER_CNT_1_FIELD =
{
    "LDPC_DEC_RT_STATUS_AVG_ITER_CNT_1",
#if RU_INCLUDE_DESC
    "",
    "LDPC Decoder 0 Average Iteration Count over last 32 Codewords",
#endif
    LDPC_LDPC_DEC_LOAD_DET_1_LDPC_DEC_RT_STATUS_AVG_ITER_CNT_1_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_LOAD_DET_1_LDPC_DEC_RT_STATUS_AVG_ITER_CNT_1_FIELD_WIDTH,
    LDPC_LDPC_DEC_LOAD_DET_1_LDPC_DEC_RT_STATUS_AVG_ITER_CNT_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_STAT_CW_CNT_1_XXV_LDPC_DEC_STAT_CW_CNT_1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_STAT_CW_CNT_1_XXV_LDPC_DEC_STAT_CW_CNT_1_FIELD =
{
    "XXV_LDPC_DEC_STAT_CW_CNT_1",
#if RU_INCLUDE_DESC
    "",
    "CWs processed by LDPC Decoder",
#endif
    LDPC_LDPC_DEC_STAT_CW_CNT_1_XXV_LDPC_DEC_STAT_CW_CNT_1_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_STAT_CW_CNT_1_XXV_LDPC_DEC_STAT_CW_CNT_1_FIELD_WIDTH,
    LDPC_LDPC_DEC_STAT_CW_CNT_1_XXV_LDPC_DEC_STAT_CW_CNT_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_STAT_CW_FAIL_CNT_1_XXV_LDPC_DEC_STAT_CW_FAIL_CNT_1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_STAT_CW_FAIL_CNT_1_XXV_LDPC_DEC_STAT_CW_FAIL_CNT_1_FIELD =
{
    "XXV_LDPC_DEC_STAT_CW_FAIL_CNT_1",
#if RU_INCLUDE_DESC
    "",
    "CW which did not converge in max iterations",
#endif
    LDPC_LDPC_DEC_STAT_CW_FAIL_CNT_1_XXV_LDPC_DEC_STAT_CW_FAIL_CNT_1_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_STAT_CW_FAIL_CNT_1_XXV_LDPC_DEC_STAT_CW_FAIL_CNT_1_FIELD_WIDTH,
    LDPC_LDPC_DEC_STAT_CW_FAIL_CNT_1_XXV_LDPC_DEC_STAT_CW_FAIL_CNT_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_STAT_BITERR_01_CNT_1_XXV_LDPC_DEC_STAT_BITERR_01_CNT_1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_STAT_BITERR_01_CNT_1_XXV_LDPC_DEC_STAT_BITERR_01_CNT_1_FIELD =
{
    "XXV_LDPC_DEC_STAT_BITERR_01_CNT_1",
#if RU_INCLUDE_DESC
    "",
    "0 to 1 corrections",
#endif
    LDPC_LDPC_DEC_STAT_BITERR_01_CNT_1_XXV_LDPC_DEC_STAT_BITERR_01_CNT_1_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_STAT_BITERR_01_CNT_1_XXV_LDPC_DEC_STAT_BITERR_01_CNT_1_FIELD_WIDTH,
    LDPC_LDPC_DEC_STAT_BITERR_01_CNT_1_XXV_LDPC_DEC_STAT_BITERR_01_CNT_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_STAT_BITERR_10_CNT_1_XXV_LDPC_DEC_STAT_BITERR_10_CNT_1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_STAT_BITERR_10_CNT_1_XXV_LDPC_DEC_STAT_BITERR_10_CNT_1_FIELD =
{
    "XXV_LDPC_DEC_STAT_BITERR_10_CNT_1",
#if RU_INCLUDE_DESC
    "",
    "1 to 0 corrections",
#endif
    LDPC_LDPC_DEC_STAT_BITERR_10_CNT_1_XXV_LDPC_DEC_STAT_BITERR_10_CNT_1_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_STAT_BITERR_10_CNT_1_XXV_LDPC_DEC_STAT_BITERR_10_CNT_1_FIELD_WIDTH,
    LDPC_LDPC_DEC_STAT_BITERR_10_CNT_1_XXV_LDPC_DEC_STAT_BITERR_10_CNT_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_0_CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_0_CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_0_FIELD =
{
    "CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_0",
#if RU_INCLUDE_DESC
    "",
    "Defines Max 2-bit Iteration Profile Value for ONU IDs 15-0"
    ""
    "[31:30] = ONU15"
    ".."
    "[1:0] = ONU0",
#endif
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_0_CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_0_CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_0_FIELD_WIDTH,
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_0_CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_1_CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_1_CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_1_FIELD =
{
    "CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_1",
#if RU_INCLUDE_DESC
    "",
    "Defines Max 2-bit Iteration Profile Value for ONU IDs 31-16"
    ""
    "[31:30] = ONU31"
    ".."
    "[1:0] = ONU16",
#endif
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_1_CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_1_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_1_CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_1_FIELD_WIDTH,
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_1_CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_2_CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_2
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_2_CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_2_FIELD =
{
    "CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_2",
#if RU_INCLUDE_DESC
    "",
    "Defines Max 2-bit Iteration Profile Value for ONU IDs 47-32"
    ""
    "[31:30] = ONU47"
    ".."
    "[1:0] = ONU32",
#endif
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_2_CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_2_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_2_CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_2_FIELD_WIDTH,
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_2_CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_2_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_3_CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_3
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_3_CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_3_FIELD =
{
    "CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_3",
#if RU_INCLUDE_DESC
    "",
    "Defines Max 2-bit Iteration Profile Value for ONU IDs 63-48"
    ""
    "[31:30] = ONU63"
    ".."
    "[1:0] = ONU48",
#endif
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_3_CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_3_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_3_CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_3_FIELD_WIDTH,
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_3_CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_3_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_4_CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_4
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_4_CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_4_FIELD =
{
    "CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_4",
#if RU_INCLUDE_DESC
    "",
    "Defines Max 2-bit Iteration Profile Value for ONU IDs 79-64"
    ""
    "[31:30] = ONU79"
    ".."
    "[1:0] = ONU64",
#endif
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_4_CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_4_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_4_CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_4_FIELD_WIDTH,
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_4_CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_4_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_5_CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_5
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_5_CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_5_FIELD =
{
    "CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_5",
#if RU_INCLUDE_DESC
    "",
    "Defines Max 2-bit Iteration Profile Value for ONU IDs 95-80"
    ""
    "[31:30] = ONU95"
    ".."
    "[1:0] = ONU80",
#endif
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_5_CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_5_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_5_CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_5_FIELD_WIDTH,
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_5_CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_5_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_6_CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_6
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_6_CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_6_FIELD =
{
    "CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_6",
#if RU_INCLUDE_DESC
    "",
    "Defines Max 2-bit Iteration Profile Value for ONU IDs 111-96"
    ""
    "[31:30] = ONU111"
    ".."
    "[1:0] = ONU96",
#endif
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_6_CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_6_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_6_CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_6_FIELD_WIDTH,
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_6_CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_6_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_7_CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_7
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_7_CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_7_FIELD =
{
    "CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_7",
#if RU_INCLUDE_DESC
    "",
    "Defines Max 2-bit Iteration Profile Value for ONU IDs 127-112"
    ""
    "[31:30] = ONU127"
    ".."
    "[1:0] = ONU112",
#endif
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_7_CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_7_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_7_CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_7_FIELD_WIDTH,
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_7_CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_7_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DP_COMMAND_DP_BUSY
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DP_COMMAND_DP_BUSY_FIELD =
{
    "DP_BUSY",
#if RU_INCLUDE_DESC
    "",
    "Data port busy indication. Software must check that this bit is not"
    "set before initiating a data port command.",
#endif
    LDPC_LDPC_DP_COMMAND_DP_BUSY_FIELD_MASK,
    0,
    LDPC_LDPC_DP_COMMAND_DP_BUSY_FIELD_WIDTH,
    LDPC_LDPC_DP_COMMAND_DP_BUSY_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DP_COMMAND_DP_ERROR
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DP_COMMAND_DP_ERROR_FIELD =
{
    "DP_ERROR",
#if RU_INCLUDE_DESC
    "",
    "Table access returned an error.",
#endif
    LDPC_LDPC_DP_COMMAND_DP_ERROR_FIELD_MASK,
    0,
    LDPC_LDPC_DP_COMMAND_DP_ERROR_FIELD_WIDTH,
    LDPC_LDPC_DP_COMMAND_DP_ERROR_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DP_COMMAND_DP_RAMSEL
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DP_COMMAND_DP_RAMSEL_FIELD =
{
    "DP_RAMSEL",
#if RU_INCLUDE_DESC
    "",
    "0 through  7 - Channel 0 XXV PCS RX codeword buffer RAMs"
    "8 through 15 - Channel 1 XXV PCS RX codeword buffer RAMs"
    "16 through 23 - Channel 2 XXV PCS RX codeword buffer RAMs"
    "24 through 31 - Channel 3 XXV PCS RX codeword buffer RAMs"
    "32 - Per ONU LDPC Statistics RAM",
#endif
    LDPC_LDPC_DP_COMMAND_DP_RAMSEL_FIELD_MASK,
    0,
    LDPC_LDPC_DP_COMMAND_DP_RAMSEL_FIELD_WIDTH,
    LDPC_LDPC_DP_COMMAND_DP_RAMSEL_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DP_COMMAND_RESERVED0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DP_COMMAND_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    LDPC_LDPC_DP_COMMAND_RESERVED0_FIELD_MASK,
    0,
    LDPC_LDPC_DP_COMMAND_RESERVED0_FIELD_WIDTH,
    LDPC_LDPC_DP_COMMAND_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DP_COMMAND_DP_COMMAND
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DP_COMMAND_DP_COMMAND_FIELD =
{
    "DP_COMMAND",
#if RU_INCLUDE_DESC
    "",
    "CWB RAM:"
    "0 - READ"
    "1 - WRITE"
    "2 - FULL WRITE"
    "3 - START LDPC DECODE (see LDPC_DP_DATA0 description)"
    "4 - HALT ON FAIL"
    "5 - RESTART",
#endif
    LDPC_LDPC_DP_COMMAND_DP_COMMAND_FIELD_MASK,
    0,
    LDPC_LDPC_DP_COMMAND_DP_COMMAND_FIELD_WIDTH,
    LDPC_LDPC_DP_COMMAND_DP_COMMAND_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DP_COMMAND_RESERVED1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DP_COMMAND_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    LDPC_LDPC_DP_COMMAND_RESERVED1_FIELD_MASK,
    0,
    LDPC_LDPC_DP_COMMAND_RESERVED1_FIELD_WIDTH,
    LDPC_LDPC_DP_COMMAND_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DP_COMMAND_DP_ADDRESS
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DP_COMMAND_DP_ADDRESS_FIELD =
{
    "DP_ADDRESS",
#if RU_INCLUDE_DESC
    "",
    "Data port table address.",
#endif
    LDPC_LDPC_DP_COMMAND_DP_ADDRESS_FIELD_MASK,
    0,
    LDPC_LDPC_DP_COMMAND_DP_ADDRESS_FIELD_WIDTH,
    LDPC_LDPC_DP_COMMAND_DP_ADDRESS_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DP_DATA0_DP_DATA0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DP_DATA0_DP_DATA0_FIELD =
{
    "DP_DATA0",
#if RU_INCLUDE_DESC
    "",
    "Bits [31:0] of data bus.  Returned after read command.  Written"
    "before write command.  Write zeros to unused bits."
    "For START LDPC DECODE command, this register must hold the last"
    "offset position of the codeword's data payload."
    "This value is used to determine depth of the codeword in the"
    "case of testing shortened codewords, and the"
    "remaining payload words will be padded with 0 by the CWB."
    "Possible values are 1 (minimum CW of 1 256b payload"
    "plus 10 256b parity words) to 56 [decimal] (full codeword) ... 0"
    "will result in an error.",
#endif
    LDPC_LDPC_DP_DATA0_DP_DATA0_FIELD_MASK,
    0,
    LDPC_LDPC_DP_DATA0_DP_DATA0_FIELD_WIDTH,
    LDPC_LDPC_DP_DATA0_DP_DATA0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DP_DATA1_DP_DATA1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DP_DATA1_DP_DATA1_FIELD =
{
    "DP_DATA1",
#if RU_INCLUDE_DESC
    "",
    "Bits [63:32] of data bus.  Returned after read command.  Written"
    "before write command. Write zeros to unused bits.",
#endif
    LDPC_LDPC_DP_DATA1_DP_DATA1_FIELD_MASK,
    0,
    LDPC_LDPC_DP_DATA1_DP_DATA1_FIELD_WIDTH,
    LDPC_LDPC_DP_DATA1_DP_DATA1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DP_DATA2_DP_DATA2
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DP_DATA2_DP_DATA2_FIELD =
{
    "DP_DATA2",
#if RU_INCLUDE_DESC
    "",
    "Bits [95:64] of data bus.  Returned after read command.  Written"
    "before write command. Write zeros to unused bits.",
#endif
    LDPC_LDPC_DP_DATA2_DP_DATA2_FIELD_MASK,
    0,
    LDPC_LDPC_DP_DATA2_DP_DATA2_FIELD_WIDTH,
    LDPC_LDPC_DP_DATA2_DP_DATA2_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DP_DATA3_DP_DATA3
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DP_DATA3_DP_DATA3_FIELD =
{
    "DP_DATA3",
#if RU_INCLUDE_DESC
    "",
    "Bits [127:96] of data bus. Returned after read command.  Written"
    "before write command. Write zeros to unused bits.",
#endif
    LDPC_LDPC_DP_DATA3_DP_DATA3_FIELD_MASK,
    0,
    LDPC_LDPC_DP_DATA3_DP_DATA3_FIELD_WIDTH,
    LDPC_LDPC_DP_DATA3_DP_DATA3_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DP_DATA4_DP_DATA4
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DP_DATA4_DP_DATA4_FIELD =
{
    "DP_DATA4",
#if RU_INCLUDE_DESC
    "",
    "Bits [159:128] of data bus.  Returned after read command.  Written"
    "before write command. Write zeros to unused bits.",
#endif
    LDPC_LDPC_DP_DATA4_DP_DATA4_FIELD_MASK,
    0,
    LDPC_LDPC_DP_DATA4_DP_DATA4_FIELD_WIDTH,
    LDPC_LDPC_DP_DATA4_DP_DATA4_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DP_DATA5_DP_DATA5
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DP_DATA5_DP_DATA5_FIELD =
{
    "DP_DATA5",
#if RU_INCLUDE_DESC
    "",
    "Bits [191:160] of data bus.  Returned after read command.  Written"
    "before write command. Write zeros to unused bits.",
#endif
    LDPC_LDPC_DP_DATA5_DP_DATA5_FIELD_MASK,
    0,
    LDPC_LDPC_DP_DATA5_DP_DATA5_FIELD_WIDTH,
    LDPC_LDPC_DP_DATA5_DP_DATA5_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DP_DATA6_DP_DATA6
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DP_DATA6_DP_DATA6_FIELD =
{
    "DP_DATA6",
#if RU_INCLUDE_DESC
    "",
    "Bits [223:192] of data bus.  Returned after read command.  Written"
    "before write command. Write zeros to unused bits.",
#endif
    LDPC_LDPC_DP_DATA6_DP_DATA6_FIELD_MASK,
    0,
    LDPC_LDPC_DP_DATA6_DP_DATA6_FIELD_WIDTH,
    LDPC_LDPC_DP_DATA6_DP_DATA6_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DP_DATA7_DP_DATA7
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DP_DATA7_DP_DATA7_FIELD =
{
    "DP_DATA7",
#if RU_INCLUDE_DESC
    "",
    "Bits [255:224] of data bus.  Returned after read command.  Written"
    "before write command. Write zeros to unused bits.",
#endif
    LDPC_LDPC_DP_DATA7_DP_DATA7_FIELD_MASK,
    0,
    LDPC_LDPC_DP_DATA7_DP_DATA7_FIELD_WIDTH,
    LDPC_LDPC_DP_DATA7_DP_DATA7_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_SELF_TEST_CONFIG_0_CFG_LDPC_AETH_PRBS_MODE_HEADER_SYNC_TOL_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_SELF_TEST_CONFIG_0_CFG_LDPC_AETH_PRBS_MODE_HEADER_SYNC_TOL_0_FIELD =
{
    "CFG_LDPC_AETH_PRBS_MODE_HEADER_SYNC_TOL_0",
#if RU_INCLUDE_DESC
    "",
    "Bypass framer -- forced resync if header doesn't match consecutively",
#endif
    LDPC_LDPC_DEC_SELF_TEST_CONFIG_0_CFG_LDPC_AETH_PRBS_MODE_HEADER_SYNC_TOL_0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_SELF_TEST_CONFIG_0_CFG_LDPC_AETH_PRBS_MODE_HEADER_SYNC_TOL_0_FIELD_WIDTH,
    LDPC_LDPC_DEC_SELF_TEST_CONFIG_0_CFG_LDPC_AETH_PRBS_MODE_HEADER_SYNC_TOL_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_SELF_TEST_CONFIG_0_CFG_LDPC_AETH_PRBS_BD_HAM_DIST_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_SELF_TEST_CONFIG_0_CFG_LDPC_AETH_PRBS_BD_HAM_DIST_0_FIELD =
{
    "CFG_LDPC_AETH_PRBS_BD_HAM_DIST_0",
#if RU_INCLUDE_DESC
    "",
    "Hamming Distance for PRBS Aether Self Test Framing Pattern",
#endif
    LDPC_LDPC_DEC_SELF_TEST_CONFIG_0_CFG_LDPC_AETH_PRBS_BD_HAM_DIST_0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_SELF_TEST_CONFIG_0_CFG_LDPC_AETH_PRBS_BD_HAM_DIST_0_FIELD_WIDTH,
    LDPC_LDPC_DEC_SELF_TEST_CONFIG_0_CFG_LDPC_AETH_PRBS_BD_HAM_DIST_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_SELF_TEST_CONFIG_0_RESERVED0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_SELF_TEST_CONFIG_0_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    LDPC_LDPC_DEC_SELF_TEST_CONFIG_0_RESERVED0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_SELF_TEST_CONFIG_0_RESERVED0_FIELD_WIDTH,
    LDPC_LDPC_DEC_SELF_TEST_CONFIG_0_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_SELF_TEST_CONFIG_0_CFG_LDPC_DEC_PRBS_LOCK_CNT_TOL_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_SELF_TEST_CONFIG_0_CFG_LDPC_DEC_PRBS_LOCK_CNT_TOL_0_FIELD =
{
    "CFG_LDPC_DEC_PRBS_LOCK_CNT_TOL_0",
#if RU_INCLUDE_DESC
    "",
    "Consecutive PRBS matches to get lock",
#endif
    LDPC_LDPC_DEC_SELF_TEST_CONFIG_0_CFG_LDPC_DEC_PRBS_LOCK_CNT_TOL_0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_SELF_TEST_CONFIG_0_CFG_LDPC_DEC_PRBS_LOCK_CNT_TOL_0_FIELD_WIDTH,
    LDPC_LDPC_DEC_SELF_TEST_CONFIG_0_CFG_LDPC_DEC_PRBS_LOCK_CNT_TOL_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_SELF_TEST_CONFIG_0_CFG_LDPC_SELFTEST_PRBS_SEED_LD_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_SELF_TEST_CONFIG_0_CFG_LDPC_SELFTEST_PRBS_SEED_LD_0_FIELD =
{
    "CFG_LDPC_SELFTEST_PRBS_SEED_LD_0",
#if RU_INCLUDE_DESC
    "",
    "Load the seed in PRBS_SEED registers below",
#endif
    LDPC_LDPC_DEC_SELF_TEST_CONFIG_0_CFG_LDPC_SELFTEST_PRBS_SEED_LD_0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_SELF_TEST_CONFIG_0_CFG_LDPC_SELFTEST_PRBS_SEED_LD_0_FIELD_WIDTH,
    LDPC_LDPC_DEC_SELF_TEST_CONFIG_0_CFG_LDPC_SELFTEST_PRBS_SEED_LD_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_SELF_TEST_CONFIG_0_RESERVED1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_SELF_TEST_CONFIG_0_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    LDPC_LDPC_DEC_SELF_TEST_CONFIG_0_RESERVED1_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_SELF_TEST_CONFIG_0_RESERVED1_FIELD_WIDTH,
    LDPC_LDPC_DEC_SELF_TEST_CONFIG_0_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_SELF_TEST_CONFIG_0_CFG_LDPC_SELFTEST_PRBS_SEL_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_SELF_TEST_CONFIG_0_CFG_LDPC_SELFTEST_PRBS_SEL_0_FIELD =
{
    "CFG_LDPC_SELFTEST_PRBS_SEL_0",
#if RU_INCLUDE_DESC
    "",
    "Prbs Select: 0 - PRBS58 1 - PRBS32",
#endif
    LDPC_LDPC_DEC_SELF_TEST_CONFIG_0_CFG_LDPC_SELFTEST_PRBS_SEL_0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_SELF_TEST_CONFIG_0_CFG_LDPC_SELFTEST_PRBS_SEL_0_FIELD_WIDTH,
    LDPC_LDPC_DEC_SELF_TEST_CONFIG_0_CFG_LDPC_SELFTEST_PRBS_SEL_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_SELF_TEST_CONFIG_0_RESERVED2
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_SELF_TEST_CONFIG_0_RESERVED2_FIELD =
{
    "RESERVED2",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    LDPC_LDPC_DEC_SELF_TEST_CONFIG_0_RESERVED2_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_SELF_TEST_CONFIG_0_RESERVED2_FIELD_WIDTH,
    LDPC_LDPC_DEC_SELF_TEST_CONFIG_0_RESERVED2_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_SELF_TEST_CONFIG_0_CFG_LDPC_AETH_PRBS_MODE_EN_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_SELF_TEST_CONFIG_0_CFG_LDPC_AETH_PRBS_MODE_EN_0_FIELD =
{
    "CFG_LDPC_AETH_PRBS_MODE_EN_0",
#if RU_INCLUDE_DESC
    "",
    "Enable Aether LDPC Bypass Mode for Soft Decision Self Test",
#endif
    LDPC_LDPC_DEC_SELF_TEST_CONFIG_0_CFG_LDPC_AETH_PRBS_MODE_EN_0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_SELF_TEST_CONFIG_0_CFG_LDPC_AETH_PRBS_MODE_EN_0_FIELD_WIDTH,
    LDPC_LDPC_DEC_SELF_TEST_CONFIG_0_CFG_LDPC_AETH_PRBS_MODE_EN_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_SELF_TEST_CONFIG_0_CFG_LDPC_SELFTEST_EN_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_SELF_TEST_CONFIG_0_CFG_LDPC_SELFTEST_EN_0_FIELD =
{
    "CFG_LDPC_SELFTEST_EN_0",
#if RU_INCLUDE_DESC
    "",
    "Enable internal encoder -> decoder loopback path for LDPC PRBS"
    "self-test",
#endif
    LDPC_LDPC_DEC_SELF_TEST_CONFIG_0_CFG_LDPC_SELFTEST_EN_0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_SELF_TEST_CONFIG_0_CFG_LDPC_SELFTEST_EN_0_FIELD_WIDTH,
    LDPC_LDPC_DEC_SELF_TEST_CONFIG_0_CFG_LDPC_SELFTEST_EN_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_0_CFG_LDPC_SELFTEST_PRBS_SEED_0_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_0_CFG_LDPC_SELFTEST_PRBS_SEED_0_0_FIELD =
{
    "CFG_LDPC_SELFTEST_PRBS_SEED_0_0",
#if RU_INCLUDE_DESC
    "",
    "256 bit seed used for self-test CW generation",
#endif
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_0_CFG_LDPC_SELFTEST_PRBS_SEED_0_0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_0_CFG_LDPC_SELFTEST_PRBS_SEED_0_0_FIELD_WIDTH,
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_0_CFG_LDPC_SELFTEST_PRBS_SEED_0_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_1_CFG_LDPC_SELFTEST_PRBS_SEED_0_1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_1_CFG_LDPC_SELFTEST_PRBS_SEED_0_1_FIELD =
{
    "CFG_LDPC_SELFTEST_PRBS_SEED_0_1",
#if RU_INCLUDE_DESC
    "",
    "256 bit seed used for self-test CW generation",
#endif
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_1_CFG_LDPC_SELFTEST_PRBS_SEED_0_1_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_1_CFG_LDPC_SELFTEST_PRBS_SEED_0_1_FIELD_WIDTH,
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_1_CFG_LDPC_SELFTEST_PRBS_SEED_0_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_2_CFG_LDPC_SELFTEST_PRBS_SEED_0_2
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_2_CFG_LDPC_SELFTEST_PRBS_SEED_0_2_FIELD =
{
    "CFG_LDPC_SELFTEST_PRBS_SEED_0_2",
#if RU_INCLUDE_DESC
    "",
    "256 bit seed used for self-test CW generation",
#endif
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_2_CFG_LDPC_SELFTEST_PRBS_SEED_0_2_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_2_CFG_LDPC_SELFTEST_PRBS_SEED_0_2_FIELD_WIDTH,
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_2_CFG_LDPC_SELFTEST_PRBS_SEED_0_2_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_3_CFG_LDPC_SELFTEST_PRBS_SEED_0_3
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_3_CFG_LDPC_SELFTEST_PRBS_SEED_0_3_FIELD =
{
    "CFG_LDPC_SELFTEST_PRBS_SEED_0_3",
#if RU_INCLUDE_DESC
    "",
    "256 bit seed used for self-test CW generation",
#endif
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_3_CFG_LDPC_SELFTEST_PRBS_SEED_0_3_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_3_CFG_LDPC_SELFTEST_PRBS_SEED_0_3_FIELD_WIDTH,
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_3_CFG_LDPC_SELFTEST_PRBS_SEED_0_3_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_4_CFG_LDPC_SELFTEST_PRBS_SEED_0_4
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_4_CFG_LDPC_SELFTEST_PRBS_SEED_0_4_FIELD =
{
    "CFG_LDPC_SELFTEST_PRBS_SEED_0_4",
#if RU_INCLUDE_DESC
    "",
    "256 bit seed used for self-test CW generation",
#endif
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_4_CFG_LDPC_SELFTEST_PRBS_SEED_0_4_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_4_CFG_LDPC_SELFTEST_PRBS_SEED_0_4_FIELD_WIDTH,
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_4_CFG_LDPC_SELFTEST_PRBS_SEED_0_4_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_5_CFG_LDPC_SELFTEST_PRBS_SEED_0_5
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_5_CFG_LDPC_SELFTEST_PRBS_SEED_0_5_FIELD =
{
    "CFG_LDPC_SELFTEST_PRBS_SEED_0_5",
#if RU_INCLUDE_DESC
    "",
    "256 bit seed used for self-test CW generation",
#endif
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_5_CFG_LDPC_SELFTEST_PRBS_SEED_0_5_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_5_CFG_LDPC_SELFTEST_PRBS_SEED_0_5_FIELD_WIDTH,
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_5_CFG_LDPC_SELFTEST_PRBS_SEED_0_5_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_6_CFG_LDPC_SELFTEST_PRBS_SEED_0_6
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_6_CFG_LDPC_SELFTEST_PRBS_SEED_0_6_FIELD =
{
    "CFG_LDPC_SELFTEST_PRBS_SEED_0_6",
#if RU_INCLUDE_DESC
    "",
    "256 bit seed used for self-test CW generation",
#endif
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_6_CFG_LDPC_SELFTEST_PRBS_SEED_0_6_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_6_CFG_LDPC_SELFTEST_PRBS_SEED_0_6_FIELD_WIDTH,
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_6_CFG_LDPC_SELFTEST_PRBS_SEED_0_6_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_7_CFG_LDPC_SELFTEST_PRBS_SEED_0_7
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_7_CFG_LDPC_SELFTEST_PRBS_SEED_0_7_FIELD =
{
    "CFG_LDPC_SELFTEST_PRBS_SEED_0_7",
#if RU_INCLUDE_DESC
    "",
    "256 bit seed used for self-test CW generation",
#endif
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_7_CFG_LDPC_SELFTEST_PRBS_SEED_0_7_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_7_CFG_LDPC_SELFTEST_PRBS_SEED_0_7_FIELD_WIDTH,
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_7_CFG_LDPC_SELFTEST_PRBS_SEED_0_7_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_SELF_TEST_ERROR_RATE_0_CFG_LDPC_SELFTEST_ENC_ERROR_RATE_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_SELF_TEST_ERROR_RATE_0_CFG_LDPC_SELFTEST_ENC_ERROR_RATE_0_FIELD =
{
    "CFG_LDPC_SELFTEST_ENC_ERROR_RATE_0",
#if RU_INCLUDE_DESC
    "",
    "Error Rate for Self Test Mode"
    ""
    "'h028F_5C28 for 1E-2"
    "'h0028_F5C2 for 1E-3",
#endif
    LDPC_LDPC_DEC_SELF_TEST_ERROR_RATE_0_CFG_LDPC_SELFTEST_ENC_ERROR_RATE_0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_SELF_TEST_ERROR_RATE_0_CFG_LDPC_SELFTEST_ENC_ERROR_RATE_0_FIELD_WIDTH,
    LDPC_LDPC_DEC_SELF_TEST_ERROR_RATE_0_CFG_LDPC_SELFTEST_ENC_ERROR_RATE_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_0_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_0_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_0_FIELD =
{
    "CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_0",
#if RU_INCLUDE_DESC
    "",
    "Mask to enable bit errors on 256 bit CW",
#endif
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_0_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_0_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_0_FIELD_WIDTH,
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_0_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_1_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_1_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_1_FIELD =
{
    "CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_1",
#if RU_INCLUDE_DESC
    "",
    "Mask to enable bit errors on 256 bit CW",
#endif
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_1_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_1_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_1_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_1_FIELD_WIDTH,
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_1_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_2_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_2
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_2_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_2_FIELD =
{
    "CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_2",
#if RU_INCLUDE_DESC
    "",
    "Mask to enable bit errors on 256 bit CW",
#endif
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_2_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_2_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_2_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_2_FIELD_WIDTH,
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_2_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_2_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_3_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_3
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_3_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_3_FIELD =
{
    "CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_3",
#if RU_INCLUDE_DESC
    "",
    "Mask to enable bit errors on 256 bit CW",
#endif
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_3_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_3_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_3_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_3_FIELD_WIDTH,
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_3_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_3_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_4_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_4
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_4_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_4_FIELD =
{
    "CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_4",
#if RU_INCLUDE_DESC
    "",
    "Mask to enable bit errors on 256 bit CW",
#endif
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_4_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_4_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_4_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_4_FIELD_WIDTH,
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_4_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_4_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_5_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_5
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_5_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_5_FIELD =
{
    "CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_5",
#if RU_INCLUDE_DESC
    "",
    "Mask to enable bit errors on 256 bit CW",
#endif
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_5_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_5_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_5_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_5_FIELD_WIDTH,
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_5_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_5_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_6_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_6
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_6_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_6_FIELD =
{
    "CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_6",
#if RU_INCLUDE_DESC
    "",
    "Mask to enable bit errors on 256 bit CW",
#endif
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_6_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_6_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_6_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_6_FIELD_WIDTH,
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_6_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_6_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_7_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_7
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_7_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_7_FIELD =
{
    "CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_7",
#if RU_INCLUDE_DESC
    "",
    "Mask to enable bit errors on 256 bit CW",
#endif
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_7_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_7_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_7_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_7_FIELD_WIDTH,
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_7_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_7_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_SELF_TEST_PRBS_CHK_STATUS_0_RESERVED0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_SELF_TEST_PRBS_CHK_STATUS_0_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    LDPC_LDPC_DEC_SELF_TEST_PRBS_CHK_STATUS_0_RESERVED0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_SELF_TEST_PRBS_CHK_STATUS_0_RESERVED0_FIELD_WIDTH,
    LDPC_LDPC_DEC_SELF_TEST_PRBS_CHK_STATUS_0_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_SELF_TEST_PRBS_CHK_STATUS_0_LDPC_DEC_PRBS_CHK_LOCK_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_SELF_TEST_PRBS_CHK_STATUS_0_LDPC_DEC_PRBS_CHK_LOCK_0_FIELD =
{
    "LDPC_DEC_PRBS_CHK_LOCK_0",
#if RU_INCLUDE_DESC
    "",
    "Indiciates PRBS Lock for Self Test Prbs Checker",
#endif
    LDPC_LDPC_DEC_SELF_TEST_PRBS_CHK_STATUS_0_LDPC_DEC_PRBS_CHK_LOCK_0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_SELF_TEST_PRBS_CHK_STATUS_0_LDPC_DEC_PRBS_CHK_LOCK_0_FIELD_WIDTH,
    LDPC_LDPC_DEC_SELF_TEST_PRBS_CHK_STATUS_0_LDPC_DEC_PRBS_CHK_LOCK_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_SELF_TEST_PRBS_CHK_PRBS_ERRORS_0_LDPC_DEC_PRBS_CHK_ERROR_CNT_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_SELF_TEST_PRBS_CHK_PRBS_ERRORS_0_LDPC_DEC_PRBS_CHK_ERROR_CNT_0_FIELD =
{
    "LDPC_DEC_PRBS_CHK_ERROR_CNT_0",
#if RU_INCLUDE_DESC
    "",
    "Counts PRBS Errors while in lock",
#endif
    LDPC_LDPC_DEC_SELF_TEST_PRBS_CHK_PRBS_ERRORS_0_LDPC_DEC_PRBS_CHK_ERROR_CNT_0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_SELF_TEST_PRBS_CHK_PRBS_ERRORS_0_LDPC_DEC_PRBS_CHK_ERROR_CNT_0_FIELD_WIDTH,
    LDPC_LDPC_DEC_SELF_TEST_PRBS_CHK_PRBS_ERRORS_0_LDPC_DEC_PRBS_CHK_ERROR_CNT_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_SELF_TEST_CONFIG_1_CFG_LDPC_AETH_PRBS_MODE_HEADER_SYNC_TOL_1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_SELF_TEST_CONFIG_1_CFG_LDPC_AETH_PRBS_MODE_HEADER_SYNC_TOL_1_FIELD =
{
    "CFG_LDPC_AETH_PRBS_MODE_HEADER_SYNC_TOL_1",
#if RU_INCLUDE_DESC
    "",
    "Bypass framer -- forced resync if header doesn't match consecutively",
#endif
    LDPC_LDPC_DEC_SELF_TEST_CONFIG_1_CFG_LDPC_AETH_PRBS_MODE_HEADER_SYNC_TOL_1_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_SELF_TEST_CONFIG_1_CFG_LDPC_AETH_PRBS_MODE_HEADER_SYNC_TOL_1_FIELD_WIDTH,
    LDPC_LDPC_DEC_SELF_TEST_CONFIG_1_CFG_LDPC_AETH_PRBS_MODE_HEADER_SYNC_TOL_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_SELF_TEST_CONFIG_1_CFG_LDPC_AETH_PRBS_BD_HAM_DIST_1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_SELF_TEST_CONFIG_1_CFG_LDPC_AETH_PRBS_BD_HAM_DIST_1_FIELD =
{
    "CFG_LDPC_AETH_PRBS_BD_HAM_DIST_1",
#if RU_INCLUDE_DESC
    "",
    "Hamming Distance for PRBS Aether Self Test Framing Pattern",
#endif
    LDPC_LDPC_DEC_SELF_TEST_CONFIG_1_CFG_LDPC_AETH_PRBS_BD_HAM_DIST_1_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_SELF_TEST_CONFIG_1_CFG_LDPC_AETH_PRBS_BD_HAM_DIST_1_FIELD_WIDTH,
    LDPC_LDPC_DEC_SELF_TEST_CONFIG_1_CFG_LDPC_AETH_PRBS_BD_HAM_DIST_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_SELF_TEST_CONFIG_1_RESERVED0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_SELF_TEST_CONFIG_1_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    LDPC_LDPC_DEC_SELF_TEST_CONFIG_1_RESERVED0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_SELF_TEST_CONFIG_1_RESERVED0_FIELD_WIDTH,
    LDPC_LDPC_DEC_SELF_TEST_CONFIG_1_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_SELF_TEST_CONFIG_1_CFG_LDPC_DEC_PRBS_LOCK_CNT_TOL_1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_SELF_TEST_CONFIG_1_CFG_LDPC_DEC_PRBS_LOCK_CNT_TOL_1_FIELD =
{
    "CFG_LDPC_DEC_PRBS_LOCK_CNT_TOL_1",
#if RU_INCLUDE_DESC
    "",
    "Consecutive PRBS matches to get lock",
#endif
    LDPC_LDPC_DEC_SELF_TEST_CONFIG_1_CFG_LDPC_DEC_PRBS_LOCK_CNT_TOL_1_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_SELF_TEST_CONFIG_1_CFG_LDPC_DEC_PRBS_LOCK_CNT_TOL_1_FIELD_WIDTH,
    LDPC_LDPC_DEC_SELF_TEST_CONFIG_1_CFG_LDPC_DEC_PRBS_LOCK_CNT_TOL_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_SELF_TEST_CONFIG_1_CFG_LDPC_SELFTEST_PRBS_SEED_LD_1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_SELF_TEST_CONFIG_1_CFG_LDPC_SELFTEST_PRBS_SEED_LD_1_FIELD =
{
    "CFG_LDPC_SELFTEST_PRBS_SEED_LD_1",
#if RU_INCLUDE_DESC
    "",
    "Load the seed in PRBS_SEED registers below",
#endif
    LDPC_LDPC_DEC_SELF_TEST_CONFIG_1_CFG_LDPC_SELFTEST_PRBS_SEED_LD_1_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_SELF_TEST_CONFIG_1_CFG_LDPC_SELFTEST_PRBS_SEED_LD_1_FIELD_WIDTH,
    LDPC_LDPC_DEC_SELF_TEST_CONFIG_1_CFG_LDPC_SELFTEST_PRBS_SEED_LD_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_SELF_TEST_CONFIG_1_RESERVED1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_SELF_TEST_CONFIG_1_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    LDPC_LDPC_DEC_SELF_TEST_CONFIG_1_RESERVED1_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_SELF_TEST_CONFIG_1_RESERVED1_FIELD_WIDTH,
    LDPC_LDPC_DEC_SELF_TEST_CONFIG_1_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_SELF_TEST_CONFIG_1_CFG_LDPC_SELFTEST_PRBS_SEL_1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_SELF_TEST_CONFIG_1_CFG_LDPC_SELFTEST_PRBS_SEL_1_FIELD =
{
    "CFG_LDPC_SELFTEST_PRBS_SEL_1",
#if RU_INCLUDE_DESC
    "",
    "Prbs Select: 0 - PRBS58 1 - PRBS32",
#endif
    LDPC_LDPC_DEC_SELF_TEST_CONFIG_1_CFG_LDPC_SELFTEST_PRBS_SEL_1_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_SELF_TEST_CONFIG_1_CFG_LDPC_SELFTEST_PRBS_SEL_1_FIELD_WIDTH,
    LDPC_LDPC_DEC_SELF_TEST_CONFIG_1_CFG_LDPC_SELFTEST_PRBS_SEL_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_SELF_TEST_CONFIG_1_RESERVED2
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_SELF_TEST_CONFIG_1_RESERVED2_FIELD =
{
    "RESERVED2",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    LDPC_LDPC_DEC_SELF_TEST_CONFIG_1_RESERVED2_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_SELF_TEST_CONFIG_1_RESERVED2_FIELD_WIDTH,
    LDPC_LDPC_DEC_SELF_TEST_CONFIG_1_RESERVED2_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_SELF_TEST_CONFIG_1_CFG_LDPC_AETH_PRBS_MODE_EN_1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_SELF_TEST_CONFIG_1_CFG_LDPC_AETH_PRBS_MODE_EN_1_FIELD =
{
    "CFG_LDPC_AETH_PRBS_MODE_EN_1",
#if RU_INCLUDE_DESC
    "",
    "Enable Aether LDPC Bypass Mode for Soft Decision Self Test",
#endif
    LDPC_LDPC_DEC_SELF_TEST_CONFIG_1_CFG_LDPC_AETH_PRBS_MODE_EN_1_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_SELF_TEST_CONFIG_1_CFG_LDPC_AETH_PRBS_MODE_EN_1_FIELD_WIDTH,
    LDPC_LDPC_DEC_SELF_TEST_CONFIG_1_CFG_LDPC_AETH_PRBS_MODE_EN_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_SELF_TEST_CONFIG_1_CFG_LDPC_SELFTEST_EN_1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_SELF_TEST_CONFIG_1_CFG_LDPC_SELFTEST_EN_1_FIELD =
{
    "CFG_LDPC_SELFTEST_EN_1",
#if RU_INCLUDE_DESC
    "",
    "Enable internal encoder -> decoder loopback path for LDPC PRBS"
    "self-test",
#endif
    LDPC_LDPC_DEC_SELF_TEST_CONFIG_1_CFG_LDPC_SELFTEST_EN_1_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_SELF_TEST_CONFIG_1_CFG_LDPC_SELFTEST_EN_1_FIELD_WIDTH,
    LDPC_LDPC_DEC_SELF_TEST_CONFIG_1_CFG_LDPC_SELFTEST_EN_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_0_CFG_LDPC_SELFTEST_PRBS_SEED_1_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_0_CFG_LDPC_SELFTEST_PRBS_SEED_1_0_FIELD =
{
    "CFG_LDPC_SELFTEST_PRBS_SEED_1_0",
#if RU_INCLUDE_DESC
    "",
    "256 bit seed used for self-test CW generation",
#endif
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_0_CFG_LDPC_SELFTEST_PRBS_SEED_1_0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_0_CFG_LDPC_SELFTEST_PRBS_SEED_1_0_FIELD_WIDTH,
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_0_CFG_LDPC_SELFTEST_PRBS_SEED_1_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_1_CFG_LDPC_SELFTEST_PRBS_SEED_1_1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_1_CFG_LDPC_SELFTEST_PRBS_SEED_1_1_FIELD =
{
    "CFG_LDPC_SELFTEST_PRBS_SEED_1_1",
#if RU_INCLUDE_DESC
    "",
    "256 bit seed used for self-test CW generation",
#endif
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_1_CFG_LDPC_SELFTEST_PRBS_SEED_1_1_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_1_CFG_LDPC_SELFTEST_PRBS_SEED_1_1_FIELD_WIDTH,
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_1_CFG_LDPC_SELFTEST_PRBS_SEED_1_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_2_CFG_LDPC_SELFTEST_PRBS_SEED_1_2
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_2_CFG_LDPC_SELFTEST_PRBS_SEED_1_2_FIELD =
{
    "CFG_LDPC_SELFTEST_PRBS_SEED_1_2",
#if RU_INCLUDE_DESC
    "",
    "256 bit seed used for self-test CW generation",
#endif
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_2_CFG_LDPC_SELFTEST_PRBS_SEED_1_2_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_2_CFG_LDPC_SELFTEST_PRBS_SEED_1_2_FIELD_WIDTH,
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_2_CFG_LDPC_SELFTEST_PRBS_SEED_1_2_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_3_CFG_LDPC_SELFTEST_PRBS_SEED_1_3
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_3_CFG_LDPC_SELFTEST_PRBS_SEED_1_3_FIELD =
{
    "CFG_LDPC_SELFTEST_PRBS_SEED_1_3",
#if RU_INCLUDE_DESC
    "",
    "256 bit seed used for self-test CW generation",
#endif
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_3_CFG_LDPC_SELFTEST_PRBS_SEED_1_3_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_3_CFG_LDPC_SELFTEST_PRBS_SEED_1_3_FIELD_WIDTH,
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_3_CFG_LDPC_SELFTEST_PRBS_SEED_1_3_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_4_CFG_LDPC_SELFTEST_PRBS_SEED_1_4
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_4_CFG_LDPC_SELFTEST_PRBS_SEED_1_4_FIELD =
{
    "CFG_LDPC_SELFTEST_PRBS_SEED_1_4",
#if RU_INCLUDE_DESC
    "",
    "256 bit seed used for self-test CW generation",
#endif
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_4_CFG_LDPC_SELFTEST_PRBS_SEED_1_4_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_4_CFG_LDPC_SELFTEST_PRBS_SEED_1_4_FIELD_WIDTH,
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_4_CFG_LDPC_SELFTEST_PRBS_SEED_1_4_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_5_CFG_LDPC_SELFTEST_PRBS_SEED_1_5
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_5_CFG_LDPC_SELFTEST_PRBS_SEED_1_5_FIELD =
{
    "CFG_LDPC_SELFTEST_PRBS_SEED_1_5",
#if RU_INCLUDE_DESC
    "",
    "256 bit seed used for self-test CW generation",
#endif
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_5_CFG_LDPC_SELFTEST_PRBS_SEED_1_5_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_5_CFG_LDPC_SELFTEST_PRBS_SEED_1_5_FIELD_WIDTH,
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_5_CFG_LDPC_SELFTEST_PRBS_SEED_1_5_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_6_CFG_LDPC_SELFTEST_PRBS_SEED_1_6
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_6_CFG_LDPC_SELFTEST_PRBS_SEED_1_6_FIELD =
{
    "CFG_LDPC_SELFTEST_PRBS_SEED_1_6",
#if RU_INCLUDE_DESC
    "",
    "256 bit seed used for self-test CW generation",
#endif
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_6_CFG_LDPC_SELFTEST_PRBS_SEED_1_6_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_6_CFG_LDPC_SELFTEST_PRBS_SEED_1_6_FIELD_WIDTH,
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_6_CFG_LDPC_SELFTEST_PRBS_SEED_1_6_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_7_CFG_LDPC_SELFTEST_PRBS_SEED_1_7
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_7_CFG_LDPC_SELFTEST_PRBS_SEED_1_7_FIELD =
{
    "CFG_LDPC_SELFTEST_PRBS_SEED_1_7",
#if RU_INCLUDE_DESC
    "",
    "256 bit seed used for self-test CW generation",
#endif
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_7_CFG_LDPC_SELFTEST_PRBS_SEED_1_7_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_7_CFG_LDPC_SELFTEST_PRBS_SEED_1_7_FIELD_WIDTH,
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_7_CFG_LDPC_SELFTEST_PRBS_SEED_1_7_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_SELF_TEST_ERROR_RATE_1_CFG_LDPC_SELFTEST_ENC_ERROR_RATE_1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_SELF_TEST_ERROR_RATE_1_CFG_LDPC_SELFTEST_ENC_ERROR_RATE_1_FIELD =
{
    "CFG_LDPC_SELFTEST_ENC_ERROR_RATE_1",
#if RU_INCLUDE_DESC
    "",
    "Error Rate for Self Test Mode"
    ""
    "'h028F_5C28 for 1E-2"
    "'h0028_F5C2 for 1E-3",
#endif
    LDPC_LDPC_DEC_SELF_TEST_ERROR_RATE_1_CFG_LDPC_SELFTEST_ENC_ERROR_RATE_1_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_SELF_TEST_ERROR_RATE_1_CFG_LDPC_SELFTEST_ENC_ERROR_RATE_1_FIELD_WIDTH,
    LDPC_LDPC_DEC_SELF_TEST_ERROR_RATE_1_CFG_LDPC_SELFTEST_ENC_ERROR_RATE_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_0_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_0_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_0_FIELD =
{
    "CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_0",
#if RU_INCLUDE_DESC
    "",
    "Mask to enable bit errors on 256 bit CW",
#endif
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_0_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_0_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_0_FIELD_WIDTH,
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_0_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_1_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_1_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_1_FIELD =
{
    "CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_1",
#if RU_INCLUDE_DESC
    "",
    "Mask to enable bit errors on 256 bit CW",
#endif
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_1_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_1_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_1_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_1_FIELD_WIDTH,
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_1_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_2_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_2
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_2_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_2_FIELD =
{
    "CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_2",
#if RU_INCLUDE_DESC
    "",
    "Mask to enable bit errors on 256 bit CW",
#endif
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_2_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_2_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_2_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_2_FIELD_WIDTH,
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_2_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_2_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_3_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_3
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_3_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_3_FIELD =
{
    "CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_3",
#if RU_INCLUDE_DESC
    "",
    "Mask to enable bit errors on 256 bit CW",
#endif
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_3_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_3_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_3_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_3_FIELD_WIDTH,
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_3_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_3_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_4_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_4
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_4_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_4_FIELD =
{
    "CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_4",
#if RU_INCLUDE_DESC
    "",
    "Mask to enable bit errors on 256 bit CW",
#endif
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_4_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_4_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_4_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_4_FIELD_WIDTH,
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_4_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_4_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_5_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_5
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_5_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_5_FIELD =
{
    "CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_5",
#if RU_INCLUDE_DESC
    "",
    "Mask to enable bit errors on 256 bit CW",
#endif
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_5_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_5_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_5_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_5_FIELD_WIDTH,
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_5_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_5_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_6_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_6
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_6_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_6_FIELD =
{
    "CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_6",
#if RU_INCLUDE_DESC
    "",
    "Mask to enable bit errors on 256 bit CW",
#endif
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_6_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_6_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_6_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_6_FIELD_WIDTH,
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_6_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_6_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_7_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_7
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_7_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_7_FIELD =
{
    "CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_7",
#if RU_INCLUDE_DESC
    "",
    "Mask to enable bit errors on 256 bit CW",
#endif
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_7_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_7_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_7_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_7_FIELD_WIDTH,
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_7_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_7_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_SELF_TEST_PRBS_CHK_STATUS_1_RESERVED0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_SELF_TEST_PRBS_CHK_STATUS_1_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    LDPC_LDPC_DEC_SELF_TEST_PRBS_CHK_STATUS_1_RESERVED0_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_SELF_TEST_PRBS_CHK_STATUS_1_RESERVED0_FIELD_WIDTH,
    LDPC_LDPC_DEC_SELF_TEST_PRBS_CHK_STATUS_1_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_SELF_TEST_PRBS_CHK_STATUS_1_LDPC_DEC_PRBS_CHK_LOCK_1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_SELF_TEST_PRBS_CHK_STATUS_1_LDPC_DEC_PRBS_CHK_LOCK_1_FIELD =
{
    "LDPC_DEC_PRBS_CHK_LOCK_1",
#if RU_INCLUDE_DESC
    "",
    "Indiciates PRBS Lock for Self Test Prbs Checker",
#endif
    LDPC_LDPC_DEC_SELF_TEST_PRBS_CHK_STATUS_1_LDPC_DEC_PRBS_CHK_LOCK_1_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_SELF_TEST_PRBS_CHK_STATUS_1_LDPC_DEC_PRBS_CHK_LOCK_1_FIELD_WIDTH,
    LDPC_LDPC_DEC_SELF_TEST_PRBS_CHK_STATUS_1_LDPC_DEC_PRBS_CHK_LOCK_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_DEC_SELF_TEST_PRBS_CHK_PRBS_ERRORS_1_LDPC_DEC_PRBS_CHK_ERROR_CNT_1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_DEC_SELF_TEST_PRBS_CHK_PRBS_ERRORS_1_LDPC_DEC_PRBS_CHK_ERROR_CNT_1_FIELD =
{
    "LDPC_DEC_PRBS_CHK_ERROR_CNT_1",
#if RU_INCLUDE_DESC
    "",
    "Counts PRBS Errors while in lock",
#endif
    LDPC_LDPC_DEC_SELF_TEST_PRBS_CHK_PRBS_ERRORS_1_LDPC_DEC_PRBS_CHK_ERROR_CNT_1_FIELD_MASK,
    0,
    LDPC_LDPC_DEC_SELF_TEST_PRBS_CHK_PRBS_ERRORS_1_LDPC_DEC_PRBS_CHK_ERROR_CNT_1_FIELD_WIDTH,
    LDPC_LDPC_DEC_SELF_TEST_PRBS_CHK_PRBS_ERRORS_1_LDPC_DEC_PRBS_CHK_ERROR_CNT_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_BPCM_ZONE_ACTIVE_RESERVED0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_BPCM_ZONE_ACTIVE_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    LDPC_LDPC_BPCM_ZONE_ACTIVE_RESERVED0_FIELD_MASK,
    0,
    LDPC_LDPC_BPCM_ZONE_ACTIVE_RESERVED0_FIELD_WIDTH,
    LDPC_LDPC_BPCM_ZONE_ACTIVE_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_BPCM_ZONE_ACTIVE_LDPC_ZONE_RESET_STATE
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_BPCM_ZONE_ACTIVE_LDPC_ZONE_RESET_STATE_FIELD =
{
    "LDPC_ZONE_RESET_STATE",
#if RU_INCLUDE_DESC
    "",
    "Zone Reset State",
#endif
    LDPC_LDPC_BPCM_ZONE_ACTIVE_LDPC_ZONE_RESET_STATE_FIELD_MASK,
    0,
    LDPC_LDPC_BPCM_ZONE_ACTIVE_LDPC_ZONE_RESET_STATE_FIELD_WIDTH,
    LDPC_LDPC_BPCM_ZONE_ACTIVE_LDPC_ZONE_RESET_STATE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_BPCM_ZONE_ACTIVE_LDPC_ZONE_CLOCK_STATE
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_BPCM_ZONE_ACTIVE_LDPC_ZONE_CLOCK_STATE_FIELD =
{
    "LDPC_ZONE_CLOCK_STATE",
#if RU_INCLUDE_DESC
    "",
    "Zone Clock State (Zone 0 is on for register access)",
#endif
    LDPC_LDPC_BPCM_ZONE_ACTIVE_LDPC_ZONE_CLOCK_STATE_FIELD_MASK,
    0,
    LDPC_LDPC_BPCM_ZONE_ACTIVE_LDPC_ZONE_CLOCK_STATE_FIELD_WIDTH,
    LDPC_LDPC_BPCM_ZONE_ACTIVE_LDPC_ZONE_CLOCK_STATE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_0_CFG_LDPC_AETH_PRBS_BD_HAM_PAT_0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_0_CFG_LDPC_AETH_PRBS_BD_HAM_PAT_0_FIELD =
{
    "CFG_LDPC_AETH_PRBS_BD_HAM_PAT_0",
#if RU_INCLUDE_DESC
    "",
    "LDPC Aether PRBS Self Test Hamming Pattern 0",
#endif
    LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_0_CFG_LDPC_AETH_PRBS_BD_HAM_PAT_0_FIELD_MASK,
    0,
    LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_0_CFG_LDPC_AETH_PRBS_BD_HAM_PAT_0_FIELD_WIDTH,
    LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_0_CFG_LDPC_AETH_PRBS_BD_HAM_PAT_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_1_CFG_LDPC_AETH_PRBS_BD_HAM_PAT_1
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_1_CFG_LDPC_AETH_PRBS_BD_HAM_PAT_1_FIELD =
{
    "CFG_LDPC_AETH_PRBS_BD_HAM_PAT_1",
#if RU_INCLUDE_DESC
    "",
    "LDPC Aether PRBS Self Test Hamming Pattern 1",
#endif
    LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_1_CFG_LDPC_AETH_PRBS_BD_HAM_PAT_1_FIELD_MASK,
    0,
    LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_1_CFG_LDPC_AETH_PRBS_BD_HAM_PAT_1_FIELD_WIDTH,
    LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_1_CFG_LDPC_AETH_PRBS_BD_HAM_PAT_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_2_CFG_LDPC_AETH_PRBS_BD_HAM_PAT_2
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_2_CFG_LDPC_AETH_PRBS_BD_HAM_PAT_2_FIELD =
{
    "CFG_LDPC_AETH_PRBS_BD_HAM_PAT_2",
#if RU_INCLUDE_DESC
    "",
    "LDPC Aether PRBS Self Test Hamming Pattern 2",
#endif
    LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_2_CFG_LDPC_AETH_PRBS_BD_HAM_PAT_2_FIELD_MASK,
    0,
    LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_2_CFG_LDPC_AETH_PRBS_BD_HAM_PAT_2_FIELD_WIDTH,
    LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_2_CFG_LDPC_AETH_PRBS_BD_HAM_PAT_2_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_3_CFG_LDPC_AETH_PRBS_BD_HAM_PAT_3
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_3_CFG_LDPC_AETH_PRBS_BD_HAM_PAT_3_FIELD =
{
    "CFG_LDPC_AETH_PRBS_BD_HAM_PAT_3",
#if RU_INCLUDE_DESC
    "",
    "LDPC Aether PRBS Self Test Hamming Pattern 3",
#endif
    LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_3_CFG_LDPC_AETH_PRBS_BD_HAM_PAT_3_FIELD_MASK,
    0,
    LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_3_CFG_LDPC_AETH_PRBS_BD_HAM_PAT_3_FIELD_WIDTH,
    LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_3_CFG_LDPC_AETH_PRBS_BD_HAM_PAT_3_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_4_CFG_LDPC_AETH_PRBS_BD_HAM_PAT_4
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_4_CFG_LDPC_AETH_PRBS_BD_HAM_PAT_4_FIELD =
{
    "CFG_LDPC_AETH_PRBS_BD_HAM_PAT_4",
#if RU_INCLUDE_DESC
    "",
    "LDPC Aether PRBS Self Test Hamming Pattern 4",
#endif
    LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_4_CFG_LDPC_AETH_PRBS_BD_HAM_PAT_4_FIELD_MASK,
    0,
    LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_4_CFG_LDPC_AETH_PRBS_BD_HAM_PAT_4_FIELD_WIDTH,
    LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_4_CFG_LDPC_AETH_PRBS_BD_HAM_PAT_4_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_5_CFG_LDPC_AETH_PRBS_BD_HAM_PAT_5
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_5_CFG_LDPC_AETH_PRBS_BD_HAM_PAT_5_FIELD =
{
    "CFG_LDPC_AETH_PRBS_BD_HAM_PAT_5",
#if RU_INCLUDE_DESC
    "",
    "LDPC Aether PRBS Self Test Hamming Pattern 5",
#endif
    LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_5_CFG_LDPC_AETH_PRBS_BD_HAM_PAT_5_FIELD_MASK,
    0,
    LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_5_CFG_LDPC_AETH_PRBS_BD_HAM_PAT_5_FIELD_WIDTH,
    LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_5_CFG_LDPC_AETH_PRBS_BD_HAM_PAT_5_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_6_CFG_LDPC_AETH_PRBS_BD_HAM_PAT_6
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_6_CFG_LDPC_AETH_PRBS_BD_HAM_PAT_6_FIELD =
{
    "CFG_LDPC_AETH_PRBS_BD_HAM_PAT_6",
#if RU_INCLUDE_DESC
    "",
    "LDPC Aether PRBS Self Test Hamming Pattern 6",
#endif
    LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_6_CFG_LDPC_AETH_PRBS_BD_HAM_PAT_6_FIELD_MASK,
    0,
    LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_6_CFG_LDPC_AETH_PRBS_BD_HAM_PAT_6_FIELD_WIDTH,
    LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_6_CFG_LDPC_AETH_PRBS_BD_HAM_PAT_6_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_AETH_PRBS_SELF_TEST_GEN_RATE_RESERVED0
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_AETH_PRBS_SELF_TEST_GEN_RATE_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    LDPC_LDPC_AETH_PRBS_SELF_TEST_GEN_RATE_RESERVED0_FIELD_MASK,
    0,
    LDPC_LDPC_AETH_PRBS_SELF_TEST_GEN_RATE_RESERVED0_FIELD_WIDTH,
    LDPC_LDPC_AETH_PRBS_SELF_TEST_GEN_RATE_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: LDPC_LDPC_AETH_PRBS_SELF_TEST_GEN_RATE_CFG_LDPC_ENC_PRBS_GEN_RATE
 ******************************************************************************/
const ru_field_rec LDPC_LDPC_AETH_PRBS_SELF_TEST_GEN_RATE_CFG_LDPC_ENC_PRBS_GEN_RATE_FIELD =
{
    "CFG_LDPC_ENC_PRBS_GEN_RATE",
#if RU_INCLUDE_DESC
    "",
    "LDPC Aether PRBS Self Test Generation Rate",
#endif
    LDPC_LDPC_AETH_PRBS_SELF_TEST_GEN_RATE_CFG_LDPC_ENC_PRBS_GEN_RATE_FIELD_MASK,
    0,
    LDPC_LDPC_AETH_PRBS_SELF_TEST_GEN_RATE_CFG_LDPC_ENC_PRBS_GEN_RATE_FIELD_WIDTH,
    LDPC_LDPC_AETH_PRBS_SELF_TEST_GEN_RATE_CFG_LDPC_ENC_PRBS_GEN_RATE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

#endif /* RU_INCLUDE_FIELD_DB */

/******************************************************************************
 * Register: LDPC_LDPC_SOFT_RESET
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_SOFT_RESET_FIELDS[] =
{
    &LDPC_LDPC_SOFT_RESET_RESERVED0_FIELD,
    &LDPC_LDPC_SOFT_RESET_LDPC_STATS_RST_N_FIELD,
    &LDPC_LDPC_SOFT_RESET_WANH_LDPC_ENC_RST_N_FIELD,
    &LDPC_LDPC_SOFT_RESET_WANH_LDPC_DEC_RST_N_FIELD,
    &LDPC_LDPC_SOFT_RESET_WANX_LDPC_ENC_RST_N_FIELD,
    &LDPC_LDPC_SOFT_RESET_WANX_LDPC_DEC_RST_N_FIELD,
    &LDPC_LDPC_SOFT_RESET_ITU_LDPC_ENC_RST_N_FIELD,
    &LDPC_LDPC_SOFT_RESET_ITU_LDPC_DEC_RST_N_FIELD,
    &LDPC_LDPC_SOFT_RESET_IEEE_LDPC_ENC_RST_N_FIELD,
    &LDPC_LDPC_SOFT_RESET_IEEE_LDPC_DEC_RST_N_FIELD,
    &LDPC_LDPC_SOFT_RESET_LDPC_CWB_RST_N_FIELD,
    &LDPC_LDPC_SOFT_RESET_LDPC_ENCODER_RST_N_FIELD,
    &LDPC_LDPC_SOFT_RESET_LDPC_DECODER_RST_N_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_SOFT_RESET_REG = 
{
    "LDPC_SOFT_RESET",
#if RU_INCLUDE_DESC
    "LDPC_SOFT_RESET Register",
    "SW resets for the LDPC block",
#endif
    LDPC_LDPC_SOFT_RESET_REG_OFFSET,
    0,
    0,
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    13,
    LDPC_LDPC_SOFT_RESET_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_INT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_INT_FIELDS[] =
{
    &LDPC_LDPC_INT_RESERVED0_FIELD,
    &LDPC_LDPC_INT_INT_LDPC_AETH_PRBS_MODE_SYNC_LOST_0_FIELD,
    &LDPC_LDPC_INT_DEV_ERR_INTR_FIELD,
    &LDPC_LDPC_INT_INT_LDPC_DECODER_1_FIELD,
    &LDPC_LDPC_INT_INT_LDPC_DECODER_0_FIELD,
    &LDPC_LDPC_INT_INT_CWB_BUFFER_OVRN_3_FIELD,
    &LDPC_LDPC_INT_INT_CWB_BUFFER_OVRN_2_FIELD,
    &LDPC_LDPC_INT_INT_CWB_BUFFER_OVRN_1_FIELD,
    &LDPC_LDPC_INT_INT_CWB_BUFFER_OVRN_0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_INT_REG = 
{
    "LDPC_INT",
#if RU_INCLUDE_DESC
    "LDPC_INT Register",
    "PCS RX interrupts",
#endif
    LDPC_LDPC_INT_REG_OFFSET,
    0,
    0,
    1,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    9,
    LDPC_LDPC_INT_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_INT_MASK
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_INT_MASK_FIELDS[] =
{
    &LDPC_LDPC_INT_MASK_RESERVED0_FIELD,
    &LDPC_LDPC_INT_MASK_INT_LDPC_AETH_PRBS_MODE_SYNC_LOST_0_MASK_FIELD,
    &LDPC_LDPC_INT_MASK_DEV_ERR_INTR_MASK_FIELD,
    &LDPC_LDPC_INT_MASK_INT_LDPC_DECODER_1_MASK_FIELD,
    &LDPC_LDPC_INT_MASK_INT_LDPC_DECODER_0_MASK_FIELD,
    &LDPC_LDPC_INT_MASK_INT_CWB_BUFFER_OVRN_3_MASK_FIELD,
    &LDPC_LDPC_INT_MASK_INT_CWB_BUFFER_OVRN_2_MASK_FIELD,
    &LDPC_LDPC_INT_MASK_INT_CWB_BUFFER_OVRN_1_MASK_FIELD,
    &LDPC_LDPC_INT_MASK_INT_CWB_BUFFER_OVRN_0_MASK_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_INT_MASK_REG = 
{
    "LDPC_INT_MASK",
#if RU_INCLUDE_DESC
    "LDPC_INT_MASK Register",
    "Block level interrupt masks (enables). These bits mask the effect on"
    "the upper-level interrupt.",
#endif
    LDPC_LDPC_INT_MASK_REG_OFFSET,
    0,
    0,
    2,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    9,
    LDPC_LDPC_INT_MASK_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_CWB_CTRL_0
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_CWB_CTRL_0_FIELDS[] =
{
    &LDPC_LDPC_CWB_CTRL_0_RESERVED0_FIELD,
    &LDPC_LDPC_CWB_CTRL_0_CFG_SWAP_LDPC_WORD_OUT_0_FIELD,
    &LDPC_LDPC_CWB_CTRL_0_CFG_SWAP_LDPC_WORD_IN_0_FIELD,
    &LDPC_LDPC_CWB_CTRL_0_CFG_FEC_BYPASS_0_FIELD,
    &LDPC_LDPC_CWB_CTRL_0_CFG_NUM_FEC_FAILS_0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_CWB_CTRL_0_REG = 
{
    "LDPC_CWB_CTRL_0",
#if RU_INCLUDE_DESC
    "LDPC_CWB_CTRL_0 Register",
    "Control for codeword buffer (CWB) block",
#endif
    LDPC_LDPC_CWB_CTRL_0_REG_OFFSET,
    0,
    0,
    3,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    5,
    LDPC_LDPC_CWB_CTRL_0_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_CWB_CTRL_1
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_CWB_CTRL_1_FIELDS[] =
{
    &LDPC_LDPC_CWB_CTRL_1_RESERVED0_FIELD,
    &LDPC_LDPC_CWB_CTRL_1_CFG_SWAP_LDPC_WORD_OUT_1_FIELD,
    &LDPC_LDPC_CWB_CTRL_1_CFG_SWAP_LDPC_WORD_IN_1_FIELD,
    &LDPC_LDPC_CWB_CTRL_1_CFG_FEC_BYPASS_1_FIELD,
    &LDPC_LDPC_CWB_CTRL_1_CFG_NUM_FEC_FAILS_1_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_CWB_CTRL_1_REG = 
{
    "LDPC_CWB_CTRL_1",
#if RU_INCLUDE_DESC
    "LDPC_CWB_CTRL_1 Register",
    "Control for codeword buffer (CWB) block",
#endif
    LDPC_LDPC_CWB_CTRL_1_REG_OFFSET,
    0,
    0,
    4,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    5,
    LDPC_LDPC_CWB_CTRL_1_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_CWB_CTRL_2
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_CWB_CTRL_2_FIELDS[] =
{
    &LDPC_LDPC_CWB_CTRL_2_RESERVED0_FIELD,
    &LDPC_LDPC_CWB_CTRL_2_CFG_SWAP_LDPC_WORD_OUT_2_FIELD,
    &LDPC_LDPC_CWB_CTRL_2_CFG_SWAP_LDPC_WORD_IN_2_FIELD,
    &LDPC_LDPC_CWB_CTRL_2_CFG_FEC_BYPASS_2_FIELD,
    &LDPC_LDPC_CWB_CTRL_2_CFG_NUM_FEC_FAILS_2_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_CWB_CTRL_2_REG = 
{
    "LDPC_CWB_CTRL_2",
#if RU_INCLUDE_DESC
    "LDPC_CWB_CTRL_2 Register",
    "Control for codeword buffer (CWB) block",
#endif
    LDPC_LDPC_CWB_CTRL_2_REG_OFFSET,
    0,
    0,
    5,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    5,
    LDPC_LDPC_CWB_CTRL_2_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_CWB_CTRL_3
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_CWB_CTRL_3_FIELDS[] =
{
    &LDPC_LDPC_CWB_CTRL_3_RESERVED0_FIELD,
    &LDPC_LDPC_CWB_CTRL_3_CFG_SWAP_LDPC_WORD_OUT_3_FIELD,
    &LDPC_LDPC_CWB_CTRL_3_CFG_SWAP_LDPC_WORD_IN_3_FIELD,
    &LDPC_LDPC_CWB_CTRL_3_CFG_FEC_BYPASS_3_FIELD,
    &LDPC_LDPC_CWB_CTRL_3_CFG_NUM_FEC_FAILS_3_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_CWB_CTRL_3_REG = 
{
    "LDPC_CWB_CTRL_3",
#if RU_INCLUDE_DESC
    "LDPC_CWB_CTRL_3 Register",
    "Control for codeword buffer (CWB) block",
#endif
    LDPC_LDPC_CWB_CTRL_3_REG_OFFSET,
    0,
    0,
    6,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    5,
    LDPC_LDPC_CWB_CTRL_3_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_CWB_FILL_THRESH_0
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_CWB_FILL_THRESH_0_FIELDS[] =
{
    &LDPC_LDPC_CWB_FILL_THRESH_0_RESERVED0_FIELD,
    &LDPC_LDPC_CWB_FILL_THRESH_0_CFG_CWB_FILL_THRESH_HI_0_FIELD,
    &LDPC_LDPC_CWB_FILL_THRESH_0_CFG_CWB_FILL_THRESH_LO_0_FIELD,
    &LDPC_LDPC_CWB_FILL_THRESH_0_CFG_LDPC_ITER_CNT_HI_0_FIELD,
    &LDPC_LDPC_CWB_FILL_THRESH_0_CFG_LDPC_ITER_CNT_LO_0_FIELD,
    &LDPC_LDPC_CWB_FILL_THRESH_0_RESERVED1_FIELD,
    &LDPC_LDPC_CWB_FILL_THRESH_0_CFG_CWB_LDPC_ITER_EN_0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_CWB_FILL_THRESH_0_REG = 
{
    "LDPC_CWB_FILL_THRESH_0",
#if RU_INCLUDE_DESC
    "LDPC_CWB_FILL_THRESH_0 Register",
    "LDPC codeword buffer controls for CWB 0",
#endif
    LDPC_LDPC_CWB_FILL_THRESH_0_REG_OFFSET,
    0,
    0,
    7,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    7,
    LDPC_LDPC_CWB_FILL_THRESH_0_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_CWB_FILL_THRESH_1
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_CWB_FILL_THRESH_1_FIELDS[] =
{
    &LDPC_LDPC_CWB_FILL_THRESH_1_RESERVED0_FIELD,
    &LDPC_LDPC_CWB_FILL_THRESH_1_CFG_CWB_FILL_THRESH_HI_1_FIELD,
    &LDPC_LDPC_CWB_FILL_THRESH_1_CFG_CWB_FILL_THRESH_LO_1_FIELD,
    &LDPC_LDPC_CWB_FILL_THRESH_1_CFG_LDPC_ITER_CNT_HI_1_FIELD,
    &LDPC_LDPC_CWB_FILL_THRESH_1_CFG_LDPC_ITER_CNT_LO_1_FIELD,
    &LDPC_LDPC_CWB_FILL_THRESH_1_RESERVED1_FIELD,
    &LDPC_LDPC_CWB_FILL_THRESH_1_CFG_CWB_LDPC_ITER_EN_1_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_CWB_FILL_THRESH_1_REG = 
{
    "LDPC_CWB_FILL_THRESH_1",
#if RU_INCLUDE_DESC
    "LDPC_CWB_FILL_THRESH_1 Register",
    "LDPC codeword buffer controls for CWB 1",
#endif
    LDPC_LDPC_CWB_FILL_THRESH_1_REG_OFFSET,
    0,
    0,
    8,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    7,
    LDPC_LDPC_CWB_FILL_THRESH_1_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_CWB_FILL_THRESH_2
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_CWB_FILL_THRESH_2_FIELDS[] =
{
    &LDPC_LDPC_CWB_FILL_THRESH_2_RESERVED0_FIELD,
    &LDPC_LDPC_CWB_FILL_THRESH_2_CFG_CWB_FILL_THRESH_HI_2_FIELD,
    &LDPC_LDPC_CWB_FILL_THRESH_2_CFG_CWB_FILL_THRESH_LO_2_FIELD,
    &LDPC_LDPC_CWB_FILL_THRESH_2_CFG_LDPC_ITER_CNT_HI_2_FIELD,
    &LDPC_LDPC_CWB_FILL_THRESH_2_CFG_LDPC_ITER_CNT_LO_2_FIELD,
    &LDPC_LDPC_CWB_FILL_THRESH_2_RESERVED1_FIELD,
    &LDPC_LDPC_CWB_FILL_THRESH_2_CFG_CWB_LDPC_ITER_EN_2_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_CWB_FILL_THRESH_2_REG = 
{
    "LDPC_CWB_FILL_THRESH_2",
#if RU_INCLUDE_DESC
    "LDPC_CWB_FILL_THRESH_2 Register",
    "LDPC codeword buffer controls for CWB 2",
#endif
    LDPC_LDPC_CWB_FILL_THRESH_2_REG_OFFSET,
    0,
    0,
    9,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    7,
    LDPC_LDPC_CWB_FILL_THRESH_2_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_CWB_FILL_THRESH_3
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_CWB_FILL_THRESH_3_FIELDS[] =
{
    &LDPC_LDPC_CWB_FILL_THRESH_3_RESERVED0_FIELD,
    &LDPC_LDPC_CWB_FILL_THRESH_3_CFG_CWB_FILL_THRESH_HI_3_FIELD,
    &LDPC_LDPC_CWB_FILL_THRESH_3_CFG_CWB_FILL_THRESH_LO_3_FIELD,
    &LDPC_LDPC_CWB_FILL_THRESH_3_CFG_LDPC_ITER_CNT_HI_3_FIELD,
    &LDPC_LDPC_CWB_FILL_THRESH_3_CFG_LDPC_ITER_CNT_LO_3_FIELD,
    &LDPC_LDPC_CWB_FILL_THRESH_3_RESERVED1_FIELD,
    &LDPC_LDPC_CWB_FILL_THRESH_3_CFG_CWB_LDPC_ITER_EN_3_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_CWB_FILL_THRESH_3_REG = 
{
    "LDPC_CWB_FILL_THRESH_3",
#if RU_INCLUDE_DESC
    "LDPC_CWB_FILL_THRESH_3 Register",
    "LDPC codeword buffer controls for CWB 3",
#endif
    LDPC_LDPC_CWB_FILL_THRESH_3_REG_OFFSET,
    0,
    0,
    10,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    7,
    LDPC_LDPC_CWB_FILL_THRESH_3_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_ARB_CONFIG
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_ARB_CONFIG_FIELDS[] =
{
    &LDPC_LDPC_ARB_CONFIG_RESERVED0_FIELD,
    &LDPC_LDPC_ARB_CONFIG_CFG_CWB_ARB_MODE_1_FIELD,
    &LDPC_LDPC_ARB_CONFIG_RESERVED1_FIELD,
    &LDPC_LDPC_ARB_CONFIG_CFG_CWB_ARB_MODE_0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_ARB_CONFIG_REG = 
{
    "LDPC_ARB_CONFIG",
#if RU_INCLUDE_DESC
    "LDPC_ARB_CONFIG Register",
    "Configuration for the LDPC decoder arbiters."
    "There is an arbiter for PCS ch0/ch1 into decoder 0"
    "and one for PCS ch2/3 into decoder 1",
#endif
    LDPC_LDPC_ARB_CONFIG_REG_OFFSET,
    0,
    0,
    11,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    4,
    LDPC_LDPC_ARB_CONFIG_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_CTRL_0
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_CTRL_0_FIELDS[] =
{
    &LDPC_LDPC_DEC_CTRL_0_RESERVED0_FIELD,
    &LDPC_LDPC_DEC_CTRL_0_CFG_LDPC_DEC_SOFTDATA_EN_0_FIELD,
    &LDPC_LDPC_DEC_CTRL_0_CFG_WAN_ONU_MODE_0_FIELD,
    &LDPC_LDPC_DEC_CTRL_0_CFG_HSP_HIGH_MARGIN_MODE_EN_0_FIELD,
    &LDPC_LDPC_DEC_CTRL_0_CFG_ITU_HSP_PUNCTURING_MODE_0_FIELD,
    &LDPC_LDPC_DEC_CTRL_0_CFG_ITU_HSP_MODE_0_FIELD,
    &LDPC_LDPC_DEC_CTRL_0_CFG_LDPC_FWD_INIT_HD_IF_CW_MAX_ITER_0_FIELD,
    &LDPC_LDPC_DEC_CTRL_0_CFG_XXV_LDPC_DEC_INTERNAL_ENDIAN_SWAP_0_FIELD,
    &LDPC_LDPC_DEC_CTRL_0_RESERVED1_FIELD,
    &LDPC_LDPC_DEC_CTRL_0_CFG_XXV_LDPC_DEC_LAYER_7_START_SWAP_0_FIELD,
    &LDPC_LDPC_DEC_CTRL_0_CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_0_FIELD,
    &LDPC_LDPC_DEC_CTRL_0_RESERVED2_FIELD,
    &LDPC_LDPC_DEC_CTRL_0_CFG_XXV_LDPC_ENC_BYPASS_FULL_ITLVR_0_FIELD,
    &LDPC_LDPC_DEC_CTRL_0_CFG_XXV_LDPC_ENC_BYPASS_USER_DITLVR_0_FIELD,
    &LDPC_LDPC_DEC_CTRL_0_CFG_XXV_LDPC_DEC_BYPASS_ITLVR_0_FIELD,
    &LDPC_LDPC_DEC_CTRL_0_CFG_XXV_LDPC_DEC_BYPASS_DITLVR_0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_CTRL_0_REG = 
{
    "LDPC_DEC_CTRL_0",
#if RU_INCLUDE_DESC
    "LDPC_DEC_CTRL_0 Register",
    "LDPC Decoder 0 control",
#endif
    LDPC_LDPC_DEC_CTRL_0_REG_OFFSET,
    0,
    0,
    12,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    16,
    LDPC_LDPC_DEC_CTRL_0_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_SCALE_0
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_SCALE_0_FIELDS[] =
{
    &LDPC_LDPC_DEC_SCALE_0_RESERVED0_FIELD,
    &LDPC_LDPC_DEC_SCALE_0_CFG_XXV_LDPC_DEC_SCALE_0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_SCALE_0_REG = 
{
    "LDPC_DEC_SCALE_0",
#if RU_INCLUDE_DESC
    "LDPC_DEC_SCALE_0 Register",
    "",
#endif
    LDPC_LDPC_DEC_SCALE_0_REG_OFFSET,
    0,
    0,
    13,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    LDPC_LDPC_DEC_SCALE_0_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_LLR_MAX_0
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_LLR_MAX_0_FIELDS[] =
{
    &LDPC_LDPC_DEC_LLR_MAX_0_RESERVED0_FIELD,
    &LDPC_LDPC_DEC_LLR_MAX_0_CFG_XXV_LDPC_DEC_LLR_MAX_0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_LLR_MAX_0_REG = 
{
    "LDPC_DEC_LLR_MAX_0",
#if RU_INCLUDE_DESC
    "LDPC_DEC_LLR_MAX_0 Register",
    "",
#endif
    LDPC_LDPC_DEC_LLR_MAX_0_REG_OFFSET,
    0,
    0,
    14,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    LDPC_LDPC_DEC_LLR_MAX_0_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_LLR_SCALE_0
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_LLR_SCALE_0_FIELDS[] =
{
    &LDPC_LDPC_DEC_LLR_SCALE_0_RESERVED0_FIELD,
    &LDPC_LDPC_DEC_LLR_SCALE_0_CFG_XXV_LDPC_DEC_LLR_OFFSET_POS_0_FIELD,
    &LDPC_LDPC_DEC_LLR_SCALE_0_CFG_XXV_LDPC_DEC_LLR_MAX_OFFSET_0_FIELD,
    &LDPC_LDPC_DEC_LLR_SCALE_0_CFG_XXV_LDPC_DEC_LLR_SCALE_0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_LLR_SCALE_0_REG = 
{
    "LDPC_DEC_LLR_SCALE_0",
#if RU_INCLUDE_DESC
    "LDPC_DEC_LLR_SCALE_0 Register",
    "",
#endif
    LDPC_LDPC_DEC_LLR_SCALE_0_REG_OFFSET,
    0,
    0,
    15,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    4,
    LDPC_LDPC_DEC_LLR_SCALE_0_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_0
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_0_FIELDS[] =
{
    &LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_0_RESERVED0_FIELD,
    &LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_0_CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_3_0_FIELD,
    &LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_0_CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_2_0_FIELD,
    &LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_0_CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_1_0_FIELD,
    &LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_0_CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_0_0_FIELD,
    &LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_0_RESERVED1_FIELD,
    &LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_0_CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_EN_0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_0_REG = 
{
    "LDPC_DEC_PER_ONU_ITER_PROFILES_0",
#if RU_INCLUDE_DESC
    "LDPC_DEC_PER_ONU_ITER_PROFILES_0 Register",
    "Use in conjunction with LDPC_DEC_PER_ONU_ITER_PROFILE_MAP.",
#endif
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_0_REG_OFFSET,
    0,
    0,
    16,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    7,
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_0_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_EARLY_FAIL_DET_0
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_EARLY_FAIL_DET_0_FIELDS[] =
{
    &LDPC_LDPC_DEC_EARLY_FAIL_DET_0_RESERVED0_FIELD,
    &LDPC_LDPC_DEC_EARLY_FAIL_DET_0_CFG_LDPC_EARLY_CW_FAIL_PAR_CNT_THRESH_0_FIELD,
    &LDPC_LDPC_DEC_EARLY_FAIL_DET_0_CFG_LDPC_EARLY_CW_FAIL_DET_ITER_0_FIELD,
    &LDPC_LDPC_DEC_EARLY_FAIL_DET_0_RESERVED1_FIELD,
    &LDPC_LDPC_DEC_EARLY_FAIL_DET_0_CFG_LDPC_EARLY_CW_FAIL_DET_EN_0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_EARLY_FAIL_DET_0_REG = 
{
    "LDPC_DEC_EARLY_FAIL_DET_0",
#if RU_INCLUDE_DESC
    "LDPC_DEC_EARLY_FAIL_DET_0 Register",
    "LDPC Decoder 0 Early Fail Detection",
#endif
    LDPC_LDPC_DEC_EARLY_FAIL_DET_0_REG_OFFSET,
    0,
    0,
    17,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    5,
    LDPC_LDPC_DEC_EARLY_FAIL_DET_0_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_DYN_SCALING_0
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_DYN_SCALING_0_FIELDS[] =
{
    &LDPC_LDPC_DEC_DYN_SCALING_0_RESERVED0_FIELD,
    &LDPC_LDPC_DEC_DYN_SCALING_0_CFG_LDPC_DYNAMIC_C2V_SCALING_EN_0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_DYN_SCALING_0_REG = 
{
    "LDPC_DEC_DYN_SCALING_0",
#if RU_INCLUDE_DESC
    "LDPC_DEC_DYN_SCALING_0 Register",
    "Dynamic C2V Scaling Feature -- reduces iteration time by ~5%%",
#endif
    LDPC_LDPC_DEC_DYN_SCALING_0_REG_OFFSET,
    0,
    0,
    18,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    LDPC_LDPC_DEC_DYN_SCALING_0_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_0
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_0_FIELDS[] =
{
    &LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_7_0_FIELD,
    &LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_6_0_FIELD,
    &LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_5_0_FIELD,
    &LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_4_0_FIELD,
    &LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_3_0_FIELD,
    &LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_2_0_FIELD,
    &LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_1_0_FIELD,
    &LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_0_0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_0_REG = 
{
    "LDPC_DEC_DYN_SCALE_THRESH_0_0",
#if RU_INCLUDE_DESC
    "LDPC_DEC_DYN_SCALE_THRESH_0_0 Register",
    "Dynamic C2V Scaling Feature -- reduces iteration time by ~10%%",
#endif
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_0_REG_OFFSET,
    0,
    0,
    19,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    8,
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_0_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_0
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_0_FIELDS[] =
{
    &LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_15_0_FIELD,
    &LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_14_0_FIELD,
    &LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_13_0_FIELD,
    &LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_12_0_FIELD,
    &LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_11_0_FIELD,
    &LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_10_0_FIELD,
    &LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_9_0_FIELD,
    &LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_0_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_8_0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_0_REG = 
{
    "LDPC_DEC_DYN_SCALE_THRESH_1_0",
#if RU_INCLUDE_DESC
    "LDPC_DEC_DYN_SCALE_THRESH_1_0 Register",
    "Dynamic C2V Scaling Feature -- reduces iteration time by ~10%%",
#endif
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_0_REG_OFFSET,
    0,
    0,
    20,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    8,
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_0_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_LOAD_DET_0
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_LOAD_DET_0_FIELDS[] =
{
    &LDPC_LDPC_DEC_LOAD_DET_0_RESERVED0_FIELD,
    &LDPC_LDPC_DEC_LOAD_DET_0_CFG_LDPC_DEC_CLR_RT_STATUS_AVG_ITER_CNT_0_FIELD,
    &LDPC_LDPC_DEC_LOAD_DET_0_RESERVED1_FIELD,
    &LDPC_LDPC_DEC_LOAD_DET_0_LDPC_DEC_RT_STATUS_AVG_ITER_CNT_0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_LOAD_DET_0_REG = 
{
    "LDPC_DEC_LOAD_DET_0",
#if RU_INCLUDE_DESC
    "LDPC_DEC_LOAD_DET_0 Register",
    "LDPC Decoder 0 Average Iteration Count over last 32 Codewords",
#endif
    LDPC_LDPC_DEC_LOAD_DET_0_REG_OFFSET,
    0,
    0,
    21,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    4,
    LDPC_LDPC_DEC_LOAD_DET_0_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_STAT_CW_CNT_0
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_STAT_CW_CNT_0_FIELDS[] =
{
    &LDPC_LDPC_DEC_STAT_CW_CNT_0_XXV_LDPC_DEC_STAT_CW_CNT_0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_STAT_CW_CNT_0_REG = 
{
    "LDPC_DEC_STAT_CW_CNT_0",
#if RU_INCLUDE_DESC
    "LDPC_DEC_STAT_CW_CNT_0 Register",
    "",
#endif
    LDPC_LDPC_DEC_STAT_CW_CNT_0_REG_OFFSET,
    0,
    0,
    22,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    LDPC_LDPC_DEC_STAT_CW_CNT_0_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_STAT_CW_FAIL_CNT_0
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_STAT_CW_FAIL_CNT_0_FIELDS[] =
{
    &LDPC_LDPC_DEC_STAT_CW_FAIL_CNT_0_XXV_LDPC_DEC_STAT_CW_FAIL_CNT_0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_STAT_CW_FAIL_CNT_0_REG = 
{
    "LDPC_DEC_STAT_CW_FAIL_CNT_0",
#if RU_INCLUDE_DESC
    "LDPC_DEC_STAT_CW_FAIL_CNT_0 Register",
    "",
#endif
    LDPC_LDPC_DEC_STAT_CW_FAIL_CNT_0_REG_OFFSET,
    0,
    0,
    23,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    LDPC_LDPC_DEC_STAT_CW_FAIL_CNT_0_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_STAT_BITERR_01_CNT_0
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_STAT_BITERR_01_CNT_0_FIELDS[] =
{
    &LDPC_LDPC_DEC_STAT_BITERR_01_CNT_0_XXV_LDPC_DEC_STAT_BITERR_01_CNT_0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_STAT_BITERR_01_CNT_0_REG = 
{
    "LDPC_DEC_STAT_BITERR_01_CNT_0",
#if RU_INCLUDE_DESC
    "LDPC_DEC_STAT_BITERR_01_CNT_0 Register",
    "",
#endif
    LDPC_LDPC_DEC_STAT_BITERR_01_CNT_0_REG_OFFSET,
    0,
    0,
    24,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    LDPC_LDPC_DEC_STAT_BITERR_01_CNT_0_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_STAT_BITERR_10_CNT_0
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_STAT_BITERR_10_CNT_0_FIELDS[] =
{
    &LDPC_LDPC_DEC_STAT_BITERR_10_CNT_0_XXV_LDPC_DEC_STAT_BITERR_10_CNT_0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_STAT_BITERR_10_CNT_0_REG = 
{
    "LDPC_DEC_STAT_BITERR_10_CNT_0",
#if RU_INCLUDE_DESC
    "LDPC_DEC_STAT_BITERR_10_CNT_0 Register",
    "",
#endif
    LDPC_LDPC_DEC_STAT_BITERR_10_CNT_0_REG_OFFSET,
    0,
    0,
    25,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    LDPC_LDPC_DEC_STAT_BITERR_10_CNT_0_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_ENC_ITU_ONU_TX_LATENCY_CFG
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_ENC_ITU_ONU_TX_LATENCY_CFG_FIELDS[] =
{
    &LDPC_LDPC_ENC_ITU_ONU_TX_LATENCY_CFG_RESERVED0_FIELD,
    &LDPC_LDPC_ENC_ITU_ONU_TX_LATENCY_CFG_CFG_LDPC_ENC_ITU_ONU_TX_LATENCY_THRESHOLD_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_ENC_ITU_ONU_TX_LATENCY_CFG_REG = 
{
    "LDPC_ENC_ITU_ONU_TX_LATENCY_CFG",
#if RU_INCLUDE_DESC
    "LDPC_ENC_ITU_ONU_TX_LATENCY_CFG Register",
    "",
#endif
    LDPC_LDPC_ENC_ITU_ONU_TX_LATENCY_CFG_REG_OFFSET,
    0,
    0,
    26,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    LDPC_LDPC_ENC_ITU_ONU_TX_LATENCY_CFG_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_CTRL_1
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_CTRL_1_FIELDS[] =
{
    &LDPC_LDPC_DEC_CTRL_1_RESERVED0_FIELD,
    &LDPC_LDPC_DEC_CTRL_1_CFG_ITU_HSP_PUNCTURING_MODE_1_FIELD,
    &LDPC_LDPC_DEC_CTRL_1_CFG_ITU_HSP_MODE_1_FIELD,
    &LDPC_LDPC_DEC_CTRL_1_CFG_LDPC_FWD_INIT_HD_IF_CW_MAX_ITER_1_FIELD,
    &LDPC_LDPC_DEC_CTRL_1_CFG_XXV_LDPC_DEC_INTERNAL_ENDIAN_SWAP_1_FIELD,
    &LDPC_LDPC_DEC_CTRL_1_RESERVED1_FIELD,
    &LDPC_LDPC_DEC_CTRL_1_CFG_XXV_LDPC_DEC_LAYER_7_START_SWAP_1_FIELD,
    &LDPC_LDPC_DEC_CTRL_1_CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_1_FIELD,
    &LDPC_LDPC_DEC_CTRL_1_RESERVED2_FIELD,
    &LDPC_LDPC_DEC_CTRL_1_CFG_XXV_LDPC_ENC_BYPASS_FULL_ITLVR_1_FIELD,
    &LDPC_LDPC_DEC_CTRL_1_CFG_XXV_LDPC_ENC_BYPASS_USER_DITLVR_1_FIELD,
    &LDPC_LDPC_DEC_CTRL_1_CFG_XXV_LDPC_DEC_BYPASS_ITLVR_1_FIELD,
    &LDPC_LDPC_DEC_CTRL_1_CFG_XXV_LDPC_DEC_BYPASS_DITLVR_1_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_CTRL_1_REG = 
{
    "LDPC_DEC_CTRL_1",
#if RU_INCLUDE_DESC
    "LDPC_DEC_CTRL_1 Register",
    "LDPC Decoder 1 control",
#endif
    LDPC_LDPC_DEC_CTRL_1_REG_OFFSET,
    0,
    0,
    27,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    13,
    LDPC_LDPC_DEC_CTRL_1_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_SCALE_1
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_SCALE_1_FIELDS[] =
{
    &LDPC_LDPC_DEC_SCALE_1_RESERVED0_FIELD,
    &LDPC_LDPC_DEC_SCALE_1_CFG_XXV_LDPC_DEC_SCALE_1_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_SCALE_1_REG = 
{
    "LDPC_DEC_SCALE_1",
#if RU_INCLUDE_DESC
    "LDPC_DEC_SCALE_1 Register",
    "",
#endif
    LDPC_LDPC_DEC_SCALE_1_REG_OFFSET,
    0,
    0,
    28,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    LDPC_LDPC_DEC_SCALE_1_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_LLR_MAX_1
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_LLR_MAX_1_FIELDS[] =
{
    &LDPC_LDPC_DEC_LLR_MAX_1_RESERVED0_FIELD,
    &LDPC_LDPC_DEC_LLR_MAX_1_CFG_XXV_LDPC_DEC_LLR_MAX_1_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_LLR_MAX_1_REG = 
{
    "LDPC_DEC_LLR_MAX_1",
#if RU_INCLUDE_DESC
    "LDPC_DEC_LLR_MAX_1 Register",
    "",
#endif
    LDPC_LDPC_DEC_LLR_MAX_1_REG_OFFSET,
    0,
    0,
    29,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    LDPC_LDPC_DEC_LLR_MAX_1_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_LLR_SCALE_1
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_LLR_SCALE_1_FIELDS[] =
{
    &LDPC_LDPC_DEC_LLR_SCALE_1_RESERVED0_FIELD,
    &LDPC_LDPC_DEC_LLR_SCALE_1_CFG_XXV_LDPC_DEC_LLR_OFFSET_POS_1_FIELD,
    &LDPC_LDPC_DEC_LLR_SCALE_1_CFG_XXV_LDPC_DEC_LLR_MAX_OFFSET_1_FIELD,
    &LDPC_LDPC_DEC_LLR_SCALE_1_CFG_XXV_LDPC_DEC_LLR_SCALE_1_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_LLR_SCALE_1_REG = 
{
    "LDPC_DEC_LLR_SCALE_1",
#if RU_INCLUDE_DESC
    "LDPC_DEC_LLR_SCALE_1 Register",
    "",
#endif
    LDPC_LDPC_DEC_LLR_SCALE_1_REG_OFFSET,
    0,
    0,
    30,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    4,
    LDPC_LDPC_DEC_LLR_SCALE_1_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_1
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_1_FIELDS[] =
{
    &LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_1_RESERVED0_FIELD,
    &LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_1_CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_3_1_FIELD,
    &LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_1_CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_2_1_FIELD,
    &LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_1_CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_1_1_FIELD,
    &LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_1_CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_0_1_FIELD,
    &LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_1_RESERVED1_FIELD,
    &LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_1_CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_EN_1_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_1_REG = 
{
    "LDPC_DEC_PER_ONU_ITER_PROFILES_1",
#if RU_INCLUDE_DESC
    "LDPC_DEC_PER_ONU_ITER_PROFILES_1 Register",
    "Use in conjunction with LDPC_DEC_PER_ONU_ITER_PROFILE_MAP.",
#endif
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_1_REG_OFFSET,
    0,
    0,
    31,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    7,
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_1_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_EARLY_FAIL_DET_1
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_EARLY_FAIL_DET_1_FIELDS[] =
{
    &LDPC_LDPC_DEC_EARLY_FAIL_DET_1_RESERVED0_FIELD,
    &LDPC_LDPC_DEC_EARLY_FAIL_DET_1_CFG_LDPC_EARLY_CW_FAIL_PAR_CNT_THRESH_1_FIELD,
    &LDPC_LDPC_DEC_EARLY_FAIL_DET_1_CFG_LDPC_EARLY_CW_FAIL_DET_ITER_1_FIELD,
    &LDPC_LDPC_DEC_EARLY_FAIL_DET_1_RESERVED1_FIELD,
    &LDPC_LDPC_DEC_EARLY_FAIL_DET_1_CFG_LDPC_EARLY_CW_FAIL_DET_EN_1_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_EARLY_FAIL_DET_1_REG = 
{
    "LDPC_DEC_EARLY_FAIL_DET_1",
#if RU_INCLUDE_DESC
    "LDPC_DEC_EARLY_FAIL_DET_1 Register",
    "LDPC Decoder 0 Early Fail Detection",
#endif
    LDPC_LDPC_DEC_EARLY_FAIL_DET_1_REG_OFFSET,
    0,
    0,
    32,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    5,
    LDPC_LDPC_DEC_EARLY_FAIL_DET_1_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_DYN_SCALING_1
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_DYN_SCALING_1_FIELDS[] =
{
    &LDPC_LDPC_DEC_DYN_SCALING_1_RESERVED0_FIELD,
    &LDPC_LDPC_DEC_DYN_SCALING_1_CFG_LDPC_DYNAMIC_C2V_SCALING_EN_1_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_DYN_SCALING_1_REG = 
{
    "LDPC_DEC_DYN_SCALING_1",
#if RU_INCLUDE_DESC
    "LDPC_DEC_DYN_SCALING_1 Register",
    "Dynamic C2V Scaling Feature -- reduces iteration time by ~5%%",
#endif
    LDPC_LDPC_DEC_DYN_SCALING_1_REG_OFFSET,
    0,
    0,
    33,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    LDPC_LDPC_DEC_DYN_SCALING_1_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_1
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_1_FIELDS[] =
{
    &LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_7_1_FIELD,
    &LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_6_1_FIELD,
    &LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_5_1_FIELD,
    &LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_4_1_FIELD,
    &LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_3_1_FIELD,
    &LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_2_1_FIELD,
    &LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_1_1_FIELD,
    &LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_0_1_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_1_REG = 
{
    "LDPC_DEC_DYN_SCALE_THRESH_0_1",
#if RU_INCLUDE_DESC
    "LDPC_DEC_DYN_SCALE_THRESH_0_1 Register",
    "Dynamic C2V Scaling Feature -- reduces iteration time by ~10%%",
#endif
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_1_REG_OFFSET,
    0,
    0,
    34,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    8,
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_1_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_1
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_1_FIELDS[] =
{
    &LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_15_1_FIELD,
    &LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_14_1_FIELD,
    &LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_13_1_FIELD,
    &LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_12_1_FIELD,
    &LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_11_1_FIELD,
    &LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_10_1_FIELD,
    &LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_9_1_FIELD,
    &LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_1_CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_8_1_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_1_REG = 
{
    "LDPC_DEC_DYN_SCALE_THRESH_1_1",
#if RU_INCLUDE_DESC
    "LDPC_DEC_DYN_SCALE_THRESH_1_1 Register",
    "Dynamic C2V Scaling Feature -- reduces iteration time by ~10%%",
#endif
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_1_REG_OFFSET,
    0,
    0,
    35,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    8,
    LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_1_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_LOAD_DET_1
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_LOAD_DET_1_FIELDS[] =
{
    &LDPC_LDPC_DEC_LOAD_DET_1_RESERVED0_FIELD,
    &LDPC_LDPC_DEC_LOAD_DET_1_CFG_LDPC_DEC_CLR_RT_STATUS_AVG_ITER_CNT_1_FIELD,
    &LDPC_LDPC_DEC_LOAD_DET_1_RESERVED1_FIELD,
    &LDPC_LDPC_DEC_LOAD_DET_1_LDPC_DEC_RT_STATUS_AVG_ITER_CNT_1_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_LOAD_DET_1_REG = 
{
    "LDPC_DEC_LOAD_DET_1",
#if RU_INCLUDE_DESC
    "LDPC_DEC_LOAD_DET_1 Register",
    "LDPC Decoder 0 Average Iteration Count over last 32 Codewords",
#endif
    LDPC_LDPC_DEC_LOAD_DET_1_REG_OFFSET,
    0,
    0,
    36,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    4,
    LDPC_LDPC_DEC_LOAD_DET_1_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_STAT_CW_CNT_1
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_STAT_CW_CNT_1_FIELDS[] =
{
    &LDPC_LDPC_DEC_STAT_CW_CNT_1_XXV_LDPC_DEC_STAT_CW_CNT_1_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_STAT_CW_CNT_1_REG = 
{
    "LDPC_DEC_STAT_CW_CNT_1",
#if RU_INCLUDE_DESC
    "LDPC_DEC_STAT_CW_CNT_1 Register",
    "",
#endif
    LDPC_LDPC_DEC_STAT_CW_CNT_1_REG_OFFSET,
    0,
    0,
    37,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    LDPC_LDPC_DEC_STAT_CW_CNT_1_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_STAT_CW_FAIL_CNT_1
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_STAT_CW_FAIL_CNT_1_FIELDS[] =
{
    &LDPC_LDPC_DEC_STAT_CW_FAIL_CNT_1_XXV_LDPC_DEC_STAT_CW_FAIL_CNT_1_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_STAT_CW_FAIL_CNT_1_REG = 
{
    "LDPC_DEC_STAT_CW_FAIL_CNT_1",
#if RU_INCLUDE_DESC
    "LDPC_DEC_STAT_CW_FAIL_CNT_1 Register",
    "",
#endif
    LDPC_LDPC_DEC_STAT_CW_FAIL_CNT_1_REG_OFFSET,
    0,
    0,
    38,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    LDPC_LDPC_DEC_STAT_CW_FAIL_CNT_1_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_STAT_BITERR_01_CNT_1
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_STAT_BITERR_01_CNT_1_FIELDS[] =
{
    &LDPC_LDPC_DEC_STAT_BITERR_01_CNT_1_XXV_LDPC_DEC_STAT_BITERR_01_CNT_1_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_STAT_BITERR_01_CNT_1_REG = 
{
    "LDPC_DEC_STAT_BITERR_01_CNT_1",
#if RU_INCLUDE_DESC
    "LDPC_DEC_STAT_BITERR_01_CNT_1 Register",
    "",
#endif
    LDPC_LDPC_DEC_STAT_BITERR_01_CNT_1_REG_OFFSET,
    0,
    0,
    39,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    LDPC_LDPC_DEC_STAT_BITERR_01_CNT_1_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_STAT_BITERR_10_CNT_1
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_STAT_BITERR_10_CNT_1_FIELDS[] =
{
    &LDPC_LDPC_DEC_STAT_BITERR_10_CNT_1_XXV_LDPC_DEC_STAT_BITERR_10_CNT_1_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_STAT_BITERR_10_CNT_1_REG = 
{
    "LDPC_DEC_STAT_BITERR_10_CNT_1",
#if RU_INCLUDE_DESC
    "LDPC_DEC_STAT_BITERR_10_CNT_1 Register",
    "",
#endif
    LDPC_LDPC_DEC_STAT_BITERR_10_CNT_1_REG_OFFSET,
    0,
    0,
    40,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    LDPC_LDPC_DEC_STAT_BITERR_10_CNT_1_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_0
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_0_FIELDS[] =
{
    &LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_0_CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_0_REG = 
{
    "LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_0",
#if RU_INCLUDE_DESC
    "LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_0 Register",
    "This mapping register table specifies the max iteration profile (0-3)"
    "for a given ONU."
    ""
    "The mapping table is used across both LDPC Decoder 0 and 1 instances,"
    "so a shared pool of 128 ONUs across them is expected.",
#endif
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_0_REG_OFFSET,
    0,
    0,
    41,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_0_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_1
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_1_FIELDS[] =
{
    &LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_1_CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_1_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_1_REG = 
{
    "LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_1",
#if RU_INCLUDE_DESC
    "LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_1 Register",
    "This mapping register table specifies the max iteration profile (0-3)"
    "for a given ONU."
    ""
    "The mapping table is used across both LDPC Decoder 0 and 1 instances,"
    "so a shared pool of 128 ONUs across them is expected.",
#endif
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_1_REG_OFFSET,
    0,
    0,
    42,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_1_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_2
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_2_FIELDS[] =
{
    &LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_2_CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_2_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_2_REG = 
{
    "LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_2",
#if RU_INCLUDE_DESC
    "LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_2 Register",
    "This mapping register table specifies the max iteration profile (0-3)"
    "for a given ONU."
    ""
    "The mapping table is used across both LDPC Decoder 0 and 1 instances,"
    "so a shared pool of 128 ONUs across them is expected.",
#endif
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_2_REG_OFFSET,
    0,
    0,
    43,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_2_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_3
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_3_FIELDS[] =
{
    &LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_3_CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_3_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_3_REG = 
{
    "LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_3",
#if RU_INCLUDE_DESC
    "LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_3 Register",
    "This mapping register table specifies the max iteration profile (0-3)"
    "for a given ONU."
    ""
    "The mapping table is used across both LDPC Decoder 0 and 1 instances,"
    "so a shared pool of 128 ONUs across them is expected.",
#endif
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_3_REG_OFFSET,
    0,
    0,
    44,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_3_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_4
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_4_FIELDS[] =
{
    &LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_4_CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_4_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_4_REG = 
{
    "LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_4",
#if RU_INCLUDE_DESC
    "LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_4 Register",
    "This mapping register table specifies the max iteration profile (0-3)"
    "for a given ONU."
    ""
    "The mapping table is used across both LDPC Decoder 0 and 1 instances,"
    "so a shared pool of 128 ONUs across them is expected.",
#endif
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_4_REG_OFFSET,
    0,
    0,
    45,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_4_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_5
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_5_FIELDS[] =
{
    &LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_5_CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_5_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_5_REG = 
{
    "LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_5",
#if RU_INCLUDE_DESC
    "LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_5 Register",
    "This mapping register table specifies the max iteration profile (0-3)"
    "for a given ONU."
    ""
    "The mapping table is used across both LDPC Decoder 0 and 1 instances,"
    "so a shared pool of 128 ONUs across them is expected.",
#endif
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_5_REG_OFFSET,
    0,
    0,
    46,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_5_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_6
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_6_FIELDS[] =
{
    &LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_6_CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_6_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_6_REG = 
{
    "LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_6",
#if RU_INCLUDE_DESC
    "LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_6 Register",
    "This mapping register table specifies the max iteration profile (0-3)"
    "for a given ONU."
    ""
    "The mapping table is used across both LDPC Decoder 0 and 1 instances,"
    "so a shared pool of 128 ONUs across them is expected.",
#endif
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_6_REG_OFFSET,
    0,
    0,
    47,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_6_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_7
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_7_FIELDS[] =
{
    &LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_7_CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_7_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_7_REG = 
{
    "LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_7",
#if RU_INCLUDE_DESC
    "LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_7 Register",
    "This mapping register table specifies the max iteration profile (0-3)"
    "for a given ONU."
    ""
    "The mapping table is used across both LDPC Decoder 0 and 1 instances,"
    "so a shared pool of 128 ONUs across them is expected.",
#endif
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_7_REG_OFFSET,
    0,
    0,
    48,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_7_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DP_COMMAND
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DP_COMMAND_FIELDS[] =
{
    &LDPC_LDPC_DP_COMMAND_DP_BUSY_FIELD,
    &LDPC_LDPC_DP_COMMAND_DP_ERROR_FIELD,
    &LDPC_LDPC_DP_COMMAND_DP_RAMSEL_FIELD,
    &LDPC_LDPC_DP_COMMAND_RESERVED0_FIELD,
    &LDPC_LDPC_DP_COMMAND_DP_COMMAND_FIELD,
    &LDPC_LDPC_DP_COMMAND_RESERVED1_FIELD,
    &LDPC_LDPC_DP_COMMAND_DP_ADDRESS_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DP_COMMAND_REG = 
{
    "LDPC_DP_COMMAND",
#if RU_INCLUDE_DESC
    "LDPC_DP_COMMAND Register",
    "Data port command register.  This register provides table access to"
    "all databases in the XXV PCS.",
#endif
    LDPC_LDPC_DP_COMMAND_REG_OFFSET,
    0,
    0,
    49,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    7,
    LDPC_LDPC_DP_COMMAND_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DP_DATA0
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DP_DATA0_FIELDS[] =
{
    &LDPC_LDPC_DP_DATA0_DP_DATA0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DP_DATA0_REG = 
{
    "LDPC_DP_DATA0",
#if RU_INCLUDE_DESC
    "LDPC_DP_DATA0 Register",
    "32 bits of DP data word.",
#endif
    LDPC_LDPC_DP_DATA0_REG_OFFSET,
    0,
    0,
    50,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    LDPC_LDPC_DP_DATA0_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DP_DATA1
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DP_DATA1_FIELDS[] =
{
    &LDPC_LDPC_DP_DATA1_DP_DATA1_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DP_DATA1_REG = 
{
    "LDPC_DP_DATA1",
#if RU_INCLUDE_DESC
    "LDPC_DP_DATA1 Register",
    "32 bits of DP data word.",
#endif
    LDPC_LDPC_DP_DATA1_REG_OFFSET,
    0,
    0,
    51,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    LDPC_LDPC_DP_DATA1_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DP_DATA2
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DP_DATA2_FIELDS[] =
{
    &LDPC_LDPC_DP_DATA2_DP_DATA2_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DP_DATA2_REG = 
{
    "LDPC_DP_DATA2",
#if RU_INCLUDE_DESC
    "LDPC_DP_DATA2 Register",
    "32 bits of DP data word.",
#endif
    LDPC_LDPC_DP_DATA2_REG_OFFSET,
    0,
    0,
    52,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    LDPC_LDPC_DP_DATA2_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DP_DATA3
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DP_DATA3_FIELDS[] =
{
    &LDPC_LDPC_DP_DATA3_DP_DATA3_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DP_DATA3_REG = 
{
    "LDPC_DP_DATA3",
#if RU_INCLUDE_DESC
    "LDPC_DP_DATA3 Register",
    "32 bits of DP data word.",
#endif
    LDPC_LDPC_DP_DATA3_REG_OFFSET,
    0,
    0,
    53,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    LDPC_LDPC_DP_DATA3_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DP_DATA4
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DP_DATA4_FIELDS[] =
{
    &LDPC_LDPC_DP_DATA4_DP_DATA4_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DP_DATA4_REG = 
{
    "LDPC_DP_DATA4",
#if RU_INCLUDE_DESC
    "LDPC_DP_DATA4 Register",
    "32 bits of DP data word.",
#endif
    LDPC_LDPC_DP_DATA4_REG_OFFSET,
    0,
    0,
    54,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    LDPC_LDPC_DP_DATA4_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DP_DATA5
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DP_DATA5_FIELDS[] =
{
    &LDPC_LDPC_DP_DATA5_DP_DATA5_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DP_DATA5_REG = 
{
    "LDPC_DP_DATA5",
#if RU_INCLUDE_DESC
    "LDPC_DP_DATA5 Register",
    "32 bits of DP data word.",
#endif
    LDPC_LDPC_DP_DATA5_REG_OFFSET,
    0,
    0,
    55,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    LDPC_LDPC_DP_DATA5_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DP_DATA6
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DP_DATA6_FIELDS[] =
{
    &LDPC_LDPC_DP_DATA6_DP_DATA6_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DP_DATA6_REG = 
{
    "LDPC_DP_DATA6",
#if RU_INCLUDE_DESC
    "LDPC_DP_DATA6 Register",
    "32 bits of DP data word.",
#endif
    LDPC_LDPC_DP_DATA6_REG_OFFSET,
    0,
    0,
    56,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    LDPC_LDPC_DP_DATA6_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DP_DATA7
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DP_DATA7_FIELDS[] =
{
    &LDPC_LDPC_DP_DATA7_DP_DATA7_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DP_DATA7_REG = 
{
    "LDPC_DP_DATA7",
#if RU_INCLUDE_DESC
    "LDPC_DP_DATA7 Register",
    "32 bits of DP data word.",
#endif
    LDPC_LDPC_DP_DATA7_REG_OFFSET,
    0,
    0,
    57,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    LDPC_LDPC_DP_DATA7_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_SELF_TEST_CONFIG_0
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_SELF_TEST_CONFIG_0_FIELDS[] =
{
    &LDPC_LDPC_DEC_SELF_TEST_CONFIG_0_CFG_LDPC_AETH_PRBS_MODE_HEADER_SYNC_TOL_0_FIELD,
    &LDPC_LDPC_DEC_SELF_TEST_CONFIG_0_CFG_LDPC_AETH_PRBS_BD_HAM_DIST_0_FIELD,
    &LDPC_LDPC_DEC_SELF_TEST_CONFIG_0_RESERVED0_FIELD,
    &LDPC_LDPC_DEC_SELF_TEST_CONFIG_0_CFG_LDPC_DEC_PRBS_LOCK_CNT_TOL_0_FIELD,
    &LDPC_LDPC_DEC_SELF_TEST_CONFIG_0_CFG_LDPC_SELFTEST_PRBS_SEED_LD_0_FIELD,
    &LDPC_LDPC_DEC_SELF_TEST_CONFIG_0_RESERVED1_FIELD,
    &LDPC_LDPC_DEC_SELF_TEST_CONFIG_0_CFG_LDPC_SELFTEST_PRBS_SEL_0_FIELD,
    &LDPC_LDPC_DEC_SELF_TEST_CONFIG_0_RESERVED2_FIELD,
    &LDPC_LDPC_DEC_SELF_TEST_CONFIG_0_CFG_LDPC_AETH_PRBS_MODE_EN_0_FIELD,
    &LDPC_LDPC_DEC_SELF_TEST_CONFIG_0_CFG_LDPC_SELFTEST_EN_0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_SELF_TEST_CONFIG_0_REG = 
{
    "LDPC_DEC_SELF_TEST_CONFIG_0",
#if RU_INCLUDE_DESC
    "LDPC_DEC_SELF_TEST_CONFIG_0 Register",
    "LDPC Decoder 0 Self Test Configuration",
#endif
    LDPC_LDPC_DEC_SELF_TEST_CONFIG_0_REG_OFFSET,
    0,
    0,
    58,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    10,
    LDPC_LDPC_DEC_SELF_TEST_CONFIG_0_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_0
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_0_FIELDS[] =
{
    &LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_0_CFG_LDPC_SELFTEST_PRBS_SEED_0_0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_0_REG = 
{
    "LDPC_DEC_SELF_TEST_PRBS_SEED_0_0",
#if RU_INCLUDE_DESC
    "LDPC_DEC_SELF_TEST_PRBS_SEED_0_0 Register",
    "LDPC Decoder 0 Self Test Prbs Generator Configuration",
#endif
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_0_REG_OFFSET,
    0,
    0,
    59,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_0_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_1
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_1_FIELDS[] =
{
    &LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_1_CFG_LDPC_SELFTEST_PRBS_SEED_0_1_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_1_REG = 
{
    "LDPC_DEC_SELF_TEST_PRBS_SEED_0_1",
#if RU_INCLUDE_DESC
    "LDPC_DEC_SELF_TEST_PRBS_SEED_0_1 Register",
    "LDPC Decoder 0 Self Test Prbs Generator Configuration",
#endif
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_1_REG_OFFSET,
    0,
    0,
    60,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_1_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_2
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_2_FIELDS[] =
{
    &LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_2_CFG_LDPC_SELFTEST_PRBS_SEED_0_2_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_2_REG = 
{
    "LDPC_DEC_SELF_TEST_PRBS_SEED_0_2",
#if RU_INCLUDE_DESC
    "LDPC_DEC_SELF_TEST_PRBS_SEED_0_2 Register",
    "LDPC Decoder 0 Self Test Prbs Generator Configuration",
#endif
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_2_REG_OFFSET,
    0,
    0,
    61,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_2_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_3
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_3_FIELDS[] =
{
    &LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_3_CFG_LDPC_SELFTEST_PRBS_SEED_0_3_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_3_REG = 
{
    "LDPC_DEC_SELF_TEST_PRBS_SEED_0_3",
#if RU_INCLUDE_DESC
    "LDPC_DEC_SELF_TEST_PRBS_SEED_0_3 Register",
    "LDPC Decoder 0 Self Test Prbs Generator Configuration",
#endif
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_3_REG_OFFSET,
    0,
    0,
    62,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_3_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_4
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_4_FIELDS[] =
{
    &LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_4_CFG_LDPC_SELFTEST_PRBS_SEED_0_4_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_4_REG = 
{
    "LDPC_DEC_SELF_TEST_PRBS_SEED_0_4",
#if RU_INCLUDE_DESC
    "LDPC_DEC_SELF_TEST_PRBS_SEED_0_4 Register",
    "LDPC Decoder 0 Self Test Prbs Generator Configuration",
#endif
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_4_REG_OFFSET,
    0,
    0,
    63,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_4_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_5
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_5_FIELDS[] =
{
    &LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_5_CFG_LDPC_SELFTEST_PRBS_SEED_0_5_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_5_REG = 
{
    "LDPC_DEC_SELF_TEST_PRBS_SEED_0_5",
#if RU_INCLUDE_DESC
    "LDPC_DEC_SELF_TEST_PRBS_SEED_0_5 Register",
    "LDPC Decoder 0 Self Test Prbs Generator Configuration",
#endif
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_5_REG_OFFSET,
    0,
    0,
    64,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_5_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_6
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_6_FIELDS[] =
{
    &LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_6_CFG_LDPC_SELFTEST_PRBS_SEED_0_6_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_6_REG = 
{
    "LDPC_DEC_SELF_TEST_PRBS_SEED_0_6",
#if RU_INCLUDE_DESC
    "LDPC_DEC_SELF_TEST_PRBS_SEED_0_6 Register",
    "LDPC Decoder 0 Self Test Prbs Generator Configuration",
#endif
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_6_REG_OFFSET,
    0,
    0,
    65,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_6_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_7
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_7_FIELDS[] =
{
    &LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_7_CFG_LDPC_SELFTEST_PRBS_SEED_0_7_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_7_REG = 
{
    "LDPC_DEC_SELF_TEST_PRBS_SEED_0_7",
#if RU_INCLUDE_DESC
    "LDPC_DEC_SELF_TEST_PRBS_SEED_0_7 Register",
    "LDPC Decoder 0 Self Test Prbs Generator Configuration",
#endif
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_7_REG_OFFSET,
    0,
    0,
    66,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_7_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_SELF_TEST_ERROR_RATE_0
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_SELF_TEST_ERROR_RATE_0_FIELDS[] =
{
    &LDPC_LDPC_DEC_SELF_TEST_ERROR_RATE_0_CFG_LDPC_SELFTEST_ENC_ERROR_RATE_0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_SELF_TEST_ERROR_RATE_0_REG = 
{
    "LDPC_DEC_SELF_TEST_ERROR_RATE_0",
#if RU_INCLUDE_DESC
    "LDPC_DEC_SELF_TEST_ERROR_RATE_0 Register",
    "LDPC Decoder 0 Self Test Error Injection Rate",
#endif
    LDPC_LDPC_DEC_SELF_TEST_ERROR_RATE_0_REG_OFFSET,
    0,
    0,
    67,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    LDPC_LDPC_DEC_SELF_TEST_ERROR_RATE_0_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_0
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_0_FIELDS[] =
{
    &LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_0_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_0_REG = 
{
    "LDPC_DEC_SELF_TEST_ERROR_MASK_0_0",
#if RU_INCLUDE_DESC
    "LDPC_DEC_SELF_TEST_ERROR_MASK_0_0 Register",
    "LDPC Decoder 0 Self Test Error Injection Mask",
#endif
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_0_REG_OFFSET,
    0,
    0,
    68,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_0_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_1
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_1_FIELDS[] =
{
    &LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_1_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_1_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_1_REG = 
{
    "LDPC_DEC_SELF_TEST_ERROR_MASK_0_1",
#if RU_INCLUDE_DESC
    "LDPC_DEC_SELF_TEST_ERROR_MASK_0_1 Register",
    "LDPC Decoder 0 Self Test Error Injection Mask",
#endif
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_1_REG_OFFSET,
    0,
    0,
    69,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_1_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_2
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_2_FIELDS[] =
{
    &LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_2_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_2_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_2_REG = 
{
    "LDPC_DEC_SELF_TEST_ERROR_MASK_0_2",
#if RU_INCLUDE_DESC
    "LDPC_DEC_SELF_TEST_ERROR_MASK_0_2 Register",
    "LDPC Decoder 0 Self Test Error Injection Mask",
#endif
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_2_REG_OFFSET,
    0,
    0,
    70,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_2_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_3
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_3_FIELDS[] =
{
    &LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_3_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_3_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_3_REG = 
{
    "LDPC_DEC_SELF_TEST_ERROR_MASK_0_3",
#if RU_INCLUDE_DESC
    "LDPC_DEC_SELF_TEST_ERROR_MASK_0_3 Register",
    "LDPC Decoder 0 Self Test Error Injection Mask",
#endif
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_3_REG_OFFSET,
    0,
    0,
    71,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_3_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_4
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_4_FIELDS[] =
{
    &LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_4_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_4_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_4_REG = 
{
    "LDPC_DEC_SELF_TEST_ERROR_MASK_0_4",
#if RU_INCLUDE_DESC
    "LDPC_DEC_SELF_TEST_ERROR_MASK_0_4 Register",
    "LDPC Decoder 0 Self Test Error Injection Mask",
#endif
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_4_REG_OFFSET,
    0,
    0,
    72,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_4_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_5
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_5_FIELDS[] =
{
    &LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_5_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_5_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_5_REG = 
{
    "LDPC_DEC_SELF_TEST_ERROR_MASK_0_5",
#if RU_INCLUDE_DESC
    "LDPC_DEC_SELF_TEST_ERROR_MASK_0_5 Register",
    "LDPC Decoder 0 Self Test Error Injection Mask",
#endif
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_5_REG_OFFSET,
    0,
    0,
    73,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_5_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_6
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_6_FIELDS[] =
{
    &LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_6_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_6_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_6_REG = 
{
    "LDPC_DEC_SELF_TEST_ERROR_MASK_0_6",
#if RU_INCLUDE_DESC
    "LDPC_DEC_SELF_TEST_ERROR_MASK_0_6 Register",
    "LDPC Decoder 0 Self Test Error Injection Mask",
#endif
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_6_REG_OFFSET,
    0,
    0,
    74,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_6_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_7
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_7_FIELDS[] =
{
    &LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_7_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_7_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_7_REG = 
{
    "LDPC_DEC_SELF_TEST_ERROR_MASK_0_7",
#if RU_INCLUDE_DESC
    "LDPC_DEC_SELF_TEST_ERROR_MASK_0_7 Register",
    "LDPC Decoder 0 Self Test Error Injection Mask",
#endif
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_7_REG_OFFSET,
    0,
    0,
    75,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_7_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_SELF_TEST_PRBS_CHK_STATUS_0
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_SELF_TEST_PRBS_CHK_STATUS_0_FIELDS[] =
{
    &LDPC_LDPC_DEC_SELF_TEST_PRBS_CHK_STATUS_0_RESERVED0_FIELD,
    &LDPC_LDPC_DEC_SELF_TEST_PRBS_CHK_STATUS_0_LDPC_DEC_PRBS_CHK_LOCK_0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_SELF_TEST_PRBS_CHK_STATUS_0_REG = 
{
    "LDPC_DEC_SELF_TEST_PRBS_CHK_STATUS_0",
#if RU_INCLUDE_DESC
    "LDPC_DEC_SELF_TEST_PRBS_CHK_STATUS_0 Register",
    "LDPC Decoder 0 Self Test Prbs Checker Lock",
#endif
    LDPC_LDPC_DEC_SELF_TEST_PRBS_CHK_STATUS_0_REG_OFFSET,
    0,
    0,
    76,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    LDPC_LDPC_DEC_SELF_TEST_PRBS_CHK_STATUS_0_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_SELF_TEST_PRBS_CHK_PRBS_ERRORS_0
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_SELF_TEST_PRBS_CHK_PRBS_ERRORS_0_FIELDS[] =
{
    &LDPC_LDPC_DEC_SELF_TEST_PRBS_CHK_PRBS_ERRORS_0_LDPC_DEC_PRBS_CHK_ERROR_CNT_0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_SELF_TEST_PRBS_CHK_PRBS_ERRORS_0_REG = 
{
    "LDPC_DEC_SELF_TEST_PRBS_CHK_PRBS_ERRORS_0",
#if RU_INCLUDE_DESC
    "LDPC_DEC_SELF_TEST_PRBS_CHK_PRBS_ERRORS_0 Register",
    "LDPC Decoder 0 Self Test Prbs Checker Lock",
#endif
    LDPC_LDPC_DEC_SELF_TEST_PRBS_CHK_PRBS_ERRORS_0_REG_OFFSET,
    0,
    0,
    77,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    LDPC_LDPC_DEC_SELF_TEST_PRBS_CHK_PRBS_ERRORS_0_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_SELF_TEST_CONFIG_1
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_SELF_TEST_CONFIG_1_FIELDS[] =
{
    &LDPC_LDPC_DEC_SELF_TEST_CONFIG_1_CFG_LDPC_AETH_PRBS_MODE_HEADER_SYNC_TOL_1_FIELD,
    &LDPC_LDPC_DEC_SELF_TEST_CONFIG_1_CFG_LDPC_AETH_PRBS_BD_HAM_DIST_1_FIELD,
    &LDPC_LDPC_DEC_SELF_TEST_CONFIG_1_RESERVED0_FIELD,
    &LDPC_LDPC_DEC_SELF_TEST_CONFIG_1_CFG_LDPC_DEC_PRBS_LOCK_CNT_TOL_1_FIELD,
    &LDPC_LDPC_DEC_SELF_TEST_CONFIG_1_CFG_LDPC_SELFTEST_PRBS_SEED_LD_1_FIELD,
    &LDPC_LDPC_DEC_SELF_TEST_CONFIG_1_RESERVED1_FIELD,
    &LDPC_LDPC_DEC_SELF_TEST_CONFIG_1_CFG_LDPC_SELFTEST_PRBS_SEL_1_FIELD,
    &LDPC_LDPC_DEC_SELF_TEST_CONFIG_1_RESERVED2_FIELD,
    &LDPC_LDPC_DEC_SELF_TEST_CONFIG_1_CFG_LDPC_AETH_PRBS_MODE_EN_1_FIELD,
    &LDPC_LDPC_DEC_SELF_TEST_CONFIG_1_CFG_LDPC_SELFTEST_EN_1_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_SELF_TEST_CONFIG_1_REG = 
{
    "LDPC_DEC_SELF_TEST_CONFIG_1",
#if RU_INCLUDE_DESC
    "LDPC_DEC_SELF_TEST_CONFIG_1 Register",
    "LDPC Decoder 0 Self Test Configuration",
#endif
    LDPC_LDPC_DEC_SELF_TEST_CONFIG_1_REG_OFFSET,
    0,
    0,
    78,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    10,
    LDPC_LDPC_DEC_SELF_TEST_CONFIG_1_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_0
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_0_FIELDS[] =
{
    &LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_0_CFG_LDPC_SELFTEST_PRBS_SEED_1_0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_0_REG = 
{
    "LDPC_DEC_SELF_TEST_PRBS_SEED_1_0",
#if RU_INCLUDE_DESC
    "LDPC_DEC_SELF_TEST_PRBS_SEED_1_0 Register",
    "LDPC Decoder 0 Self Test Prbs Generator Configuration",
#endif
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_0_REG_OFFSET,
    0,
    0,
    79,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_0_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_1
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_1_FIELDS[] =
{
    &LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_1_CFG_LDPC_SELFTEST_PRBS_SEED_1_1_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_1_REG = 
{
    "LDPC_DEC_SELF_TEST_PRBS_SEED_1_1",
#if RU_INCLUDE_DESC
    "LDPC_DEC_SELF_TEST_PRBS_SEED_1_1 Register",
    "LDPC Decoder 0 Self Test Prbs Generator Configuration",
#endif
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_1_REG_OFFSET,
    0,
    0,
    80,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_1_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_2
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_2_FIELDS[] =
{
    &LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_2_CFG_LDPC_SELFTEST_PRBS_SEED_1_2_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_2_REG = 
{
    "LDPC_DEC_SELF_TEST_PRBS_SEED_1_2",
#if RU_INCLUDE_DESC
    "LDPC_DEC_SELF_TEST_PRBS_SEED_1_2 Register",
    "LDPC Decoder 0 Self Test Prbs Generator Configuration",
#endif
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_2_REG_OFFSET,
    0,
    0,
    81,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_2_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_3
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_3_FIELDS[] =
{
    &LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_3_CFG_LDPC_SELFTEST_PRBS_SEED_1_3_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_3_REG = 
{
    "LDPC_DEC_SELF_TEST_PRBS_SEED_1_3",
#if RU_INCLUDE_DESC
    "LDPC_DEC_SELF_TEST_PRBS_SEED_1_3 Register",
    "LDPC Decoder 0 Self Test Prbs Generator Configuration",
#endif
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_3_REG_OFFSET,
    0,
    0,
    82,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_3_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_4
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_4_FIELDS[] =
{
    &LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_4_CFG_LDPC_SELFTEST_PRBS_SEED_1_4_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_4_REG = 
{
    "LDPC_DEC_SELF_TEST_PRBS_SEED_1_4",
#if RU_INCLUDE_DESC
    "LDPC_DEC_SELF_TEST_PRBS_SEED_1_4 Register",
    "LDPC Decoder 0 Self Test Prbs Generator Configuration",
#endif
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_4_REG_OFFSET,
    0,
    0,
    83,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_4_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_5
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_5_FIELDS[] =
{
    &LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_5_CFG_LDPC_SELFTEST_PRBS_SEED_1_5_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_5_REG = 
{
    "LDPC_DEC_SELF_TEST_PRBS_SEED_1_5",
#if RU_INCLUDE_DESC
    "LDPC_DEC_SELF_TEST_PRBS_SEED_1_5 Register",
    "LDPC Decoder 0 Self Test Prbs Generator Configuration",
#endif
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_5_REG_OFFSET,
    0,
    0,
    84,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_5_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_6
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_6_FIELDS[] =
{
    &LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_6_CFG_LDPC_SELFTEST_PRBS_SEED_1_6_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_6_REG = 
{
    "LDPC_DEC_SELF_TEST_PRBS_SEED_1_6",
#if RU_INCLUDE_DESC
    "LDPC_DEC_SELF_TEST_PRBS_SEED_1_6 Register",
    "LDPC Decoder 0 Self Test Prbs Generator Configuration",
#endif
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_6_REG_OFFSET,
    0,
    0,
    85,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_6_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_7
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_7_FIELDS[] =
{
    &LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_7_CFG_LDPC_SELFTEST_PRBS_SEED_1_7_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_7_REG = 
{
    "LDPC_DEC_SELF_TEST_PRBS_SEED_1_7",
#if RU_INCLUDE_DESC
    "LDPC_DEC_SELF_TEST_PRBS_SEED_1_7 Register",
    "LDPC Decoder 0 Self Test Prbs Generator Configuration",
#endif
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_7_REG_OFFSET,
    0,
    0,
    86,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_7_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_SELF_TEST_ERROR_RATE_1
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_SELF_TEST_ERROR_RATE_1_FIELDS[] =
{
    &LDPC_LDPC_DEC_SELF_TEST_ERROR_RATE_1_CFG_LDPC_SELFTEST_ENC_ERROR_RATE_1_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_SELF_TEST_ERROR_RATE_1_REG = 
{
    "LDPC_DEC_SELF_TEST_ERROR_RATE_1",
#if RU_INCLUDE_DESC
    "LDPC_DEC_SELF_TEST_ERROR_RATE_1 Register",
    "LDPC Decoder 0 Self Test Error Injection Rate",
#endif
    LDPC_LDPC_DEC_SELF_TEST_ERROR_RATE_1_REG_OFFSET,
    0,
    0,
    87,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    LDPC_LDPC_DEC_SELF_TEST_ERROR_RATE_1_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_0
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_0_FIELDS[] =
{
    &LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_0_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_0_REG = 
{
    "LDPC_DEC_SELF_TEST_ERROR_MASK_1_0",
#if RU_INCLUDE_DESC
    "LDPC_DEC_SELF_TEST_ERROR_MASK_1_0 Register",
    "LDPC Decoder 0 Self Test Error Injection Mask",
#endif
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_0_REG_OFFSET,
    0,
    0,
    88,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_0_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_1
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_1_FIELDS[] =
{
    &LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_1_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_1_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_1_REG = 
{
    "LDPC_DEC_SELF_TEST_ERROR_MASK_1_1",
#if RU_INCLUDE_DESC
    "LDPC_DEC_SELF_TEST_ERROR_MASK_1_1 Register",
    "LDPC Decoder 0 Self Test Error Injection Mask",
#endif
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_1_REG_OFFSET,
    0,
    0,
    89,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_1_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_2
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_2_FIELDS[] =
{
    &LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_2_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_2_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_2_REG = 
{
    "LDPC_DEC_SELF_TEST_ERROR_MASK_1_2",
#if RU_INCLUDE_DESC
    "LDPC_DEC_SELF_TEST_ERROR_MASK_1_2 Register",
    "LDPC Decoder 0 Self Test Error Injection Mask",
#endif
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_2_REG_OFFSET,
    0,
    0,
    90,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_2_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_3
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_3_FIELDS[] =
{
    &LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_3_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_3_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_3_REG = 
{
    "LDPC_DEC_SELF_TEST_ERROR_MASK_1_3",
#if RU_INCLUDE_DESC
    "LDPC_DEC_SELF_TEST_ERROR_MASK_1_3 Register",
    "LDPC Decoder 0 Self Test Error Injection Mask",
#endif
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_3_REG_OFFSET,
    0,
    0,
    91,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_3_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_4
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_4_FIELDS[] =
{
    &LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_4_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_4_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_4_REG = 
{
    "LDPC_DEC_SELF_TEST_ERROR_MASK_1_4",
#if RU_INCLUDE_DESC
    "LDPC_DEC_SELF_TEST_ERROR_MASK_1_4 Register",
    "LDPC Decoder 0 Self Test Error Injection Mask",
#endif
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_4_REG_OFFSET,
    0,
    0,
    92,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_4_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_5
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_5_FIELDS[] =
{
    &LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_5_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_5_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_5_REG = 
{
    "LDPC_DEC_SELF_TEST_ERROR_MASK_1_5",
#if RU_INCLUDE_DESC
    "LDPC_DEC_SELF_TEST_ERROR_MASK_1_5 Register",
    "LDPC Decoder 0 Self Test Error Injection Mask",
#endif
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_5_REG_OFFSET,
    0,
    0,
    93,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_5_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_6
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_6_FIELDS[] =
{
    &LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_6_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_6_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_6_REG = 
{
    "LDPC_DEC_SELF_TEST_ERROR_MASK_1_6",
#if RU_INCLUDE_DESC
    "LDPC_DEC_SELF_TEST_ERROR_MASK_1_6 Register",
    "LDPC Decoder 0 Self Test Error Injection Mask",
#endif
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_6_REG_OFFSET,
    0,
    0,
    94,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_6_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_7
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_7_FIELDS[] =
{
    &LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_7_CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_7_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_7_REG = 
{
    "LDPC_DEC_SELF_TEST_ERROR_MASK_1_7",
#if RU_INCLUDE_DESC
    "LDPC_DEC_SELF_TEST_ERROR_MASK_1_7 Register",
    "LDPC Decoder 0 Self Test Error Injection Mask",
#endif
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_7_REG_OFFSET,
    0,
    0,
    95,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_7_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_SELF_TEST_PRBS_CHK_STATUS_1
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_SELF_TEST_PRBS_CHK_STATUS_1_FIELDS[] =
{
    &LDPC_LDPC_DEC_SELF_TEST_PRBS_CHK_STATUS_1_RESERVED0_FIELD,
    &LDPC_LDPC_DEC_SELF_TEST_PRBS_CHK_STATUS_1_LDPC_DEC_PRBS_CHK_LOCK_1_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_SELF_TEST_PRBS_CHK_STATUS_1_REG = 
{
    "LDPC_DEC_SELF_TEST_PRBS_CHK_STATUS_1",
#if RU_INCLUDE_DESC
    "LDPC_DEC_SELF_TEST_PRBS_CHK_STATUS_1 Register",
    "LDPC Decoder 0 Self Test Prbs Checker Lock",
#endif
    LDPC_LDPC_DEC_SELF_TEST_PRBS_CHK_STATUS_1_REG_OFFSET,
    0,
    0,
    96,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    LDPC_LDPC_DEC_SELF_TEST_PRBS_CHK_STATUS_1_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_DEC_SELF_TEST_PRBS_CHK_PRBS_ERRORS_1
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_DEC_SELF_TEST_PRBS_CHK_PRBS_ERRORS_1_FIELDS[] =
{
    &LDPC_LDPC_DEC_SELF_TEST_PRBS_CHK_PRBS_ERRORS_1_LDPC_DEC_PRBS_CHK_ERROR_CNT_1_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_DEC_SELF_TEST_PRBS_CHK_PRBS_ERRORS_1_REG = 
{
    "LDPC_DEC_SELF_TEST_PRBS_CHK_PRBS_ERRORS_1",
#if RU_INCLUDE_DESC
    "LDPC_DEC_SELF_TEST_PRBS_CHK_PRBS_ERRORS_1 Register",
    "LDPC Decoder 0 Self Test Prbs Checker Lock",
#endif
    LDPC_LDPC_DEC_SELF_TEST_PRBS_CHK_PRBS_ERRORS_1_REG_OFFSET,
    0,
    0,
    97,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    LDPC_LDPC_DEC_SELF_TEST_PRBS_CHK_PRBS_ERRORS_1_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_BPCM_ZONE_ACTIVE
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_BPCM_ZONE_ACTIVE_FIELDS[] =
{
    &LDPC_LDPC_BPCM_ZONE_ACTIVE_RESERVED0_FIELD,
    &LDPC_LDPC_BPCM_ZONE_ACTIVE_LDPC_ZONE_RESET_STATE_FIELD,
    &LDPC_LDPC_BPCM_ZONE_ACTIVE_LDPC_ZONE_CLOCK_STATE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_BPCM_ZONE_ACTIVE_REG = 
{
    "LDPC_BPCM_ZONE_ACTIVE",
#if RU_INCLUDE_DESC
    "LDPC_BPCM_ZONE_ACTIVE Register",
    "Status Registers for BPCM Zones",
#endif
    LDPC_LDPC_BPCM_ZONE_ACTIVE_REG_OFFSET,
    0,
    0,
    98,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    LDPC_LDPC_BPCM_ZONE_ACTIVE_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_0
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_0_FIELDS[] =
{
    &LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_0_CFG_LDPC_AETH_PRBS_BD_HAM_PAT_0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_0_REG = 
{
    "LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_0",
#if RU_INCLUDE_DESC
    "LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_0 Register",
    "LDPC Aether PRBS Self Test Hamming Pattern",
#endif
    LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_0_REG_OFFSET,
    0,
    0,
    99,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_0_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_1
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_1_FIELDS[] =
{
    &LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_1_CFG_LDPC_AETH_PRBS_BD_HAM_PAT_1_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_1_REG = 
{
    "LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_1",
#if RU_INCLUDE_DESC
    "LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_1 Register",
    "LDPC Aether PRBS Self Test Hamming Pattern",
#endif
    LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_1_REG_OFFSET,
    0,
    0,
    100,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_1_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_2
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_2_FIELDS[] =
{
    &LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_2_CFG_LDPC_AETH_PRBS_BD_HAM_PAT_2_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_2_REG = 
{
    "LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_2",
#if RU_INCLUDE_DESC
    "LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_2 Register",
    "LDPC Aether PRBS Self Test Hamming Pattern",
#endif
    LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_2_REG_OFFSET,
    0,
    0,
    101,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_2_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_3
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_3_FIELDS[] =
{
    &LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_3_CFG_LDPC_AETH_PRBS_BD_HAM_PAT_3_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_3_REG = 
{
    "LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_3",
#if RU_INCLUDE_DESC
    "LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_3 Register",
    "LDPC Aether PRBS Self Test Hamming Pattern",
#endif
    LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_3_REG_OFFSET,
    0,
    0,
    102,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_3_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_4
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_4_FIELDS[] =
{
    &LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_4_CFG_LDPC_AETH_PRBS_BD_HAM_PAT_4_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_4_REG = 
{
    "LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_4",
#if RU_INCLUDE_DESC
    "LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_4 Register",
    "LDPC Aether PRBS Self Test Hamming Pattern",
#endif
    LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_4_REG_OFFSET,
    0,
    0,
    103,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_4_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_5
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_5_FIELDS[] =
{
    &LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_5_CFG_LDPC_AETH_PRBS_BD_HAM_PAT_5_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_5_REG = 
{
    "LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_5",
#if RU_INCLUDE_DESC
    "LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_5 Register",
    "LDPC Aether PRBS Self Test Hamming Pattern",
#endif
    LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_5_REG_OFFSET,
    0,
    0,
    104,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_5_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_6
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_6_FIELDS[] =
{
    &LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_6_CFG_LDPC_AETH_PRBS_BD_HAM_PAT_6_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_6_REG = 
{
    "LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_6",
#if RU_INCLUDE_DESC
    "LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_6 Register",
    "LDPC Aether PRBS Self Test Hamming Pattern",
#endif
    LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_6_REG_OFFSET,
    0,
    0,
    105,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_6_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: LDPC_LDPC_AETH_PRBS_SELF_TEST_GEN_RATE
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *LDPC_LDPC_AETH_PRBS_SELF_TEST_GEN_RATE_FIELDS[] =
{
    &LDPC_LDPC_AETH_PRBS_SELF_TEST_GEN_RATE_RESERVED0_FIELD,
    &LDPC_LDPC_AETH_PRBS_SELF_TEST_GEN_RATE_CFG_LDPC_ENC_PRBS_GEN_RATE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec LDPC_LDPC_AETH_PRBS_SELF_TEST_GEN_RATE_REG = 
{
    "LDPC_AETH_PRBS_SELF_TEST_GEN_RATE",
#if RU_INCLUDE_DESC
    "LDPC_AETH_PRBS_SELF_TEST_GEN_RATE Register",
    "LDPC Aether PRBS Self Test Generation Rate",
#endif
    LDPC_LDPC_AETH_PRBS_SELF_TEST_GEN_RATE_REG_OFFSET,
    0,
    0,
    106,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    LDPC_LDPC_AETH_PRBS_SELF_TEST_GEN_RATE_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Block: LDPC
 ******************************************************************************/
static const ru_reg_rec *LDPC_REGS[] =
{
    &LDPC_LDPC_SOFT_RESET_REG,
    &LDPC_LDPC_INT_REG,
    &LDPC_LDPC_INT_MASK_REG,
    &LDPC_LDPC_CWB_CTRL_0_REG,
    &LDPC_LDPC_CWB_CTRL_1_REG,
    &LDPC_LDPC_CWB_CTRL_2_REG,
    &LDPC_LDPC_CWB_CTRL_3_REG,
    &LDPC_LDPC_CWB_FILL_THRESH_0_REG,
    &LDPC_LDPC_CWB_FILL_THRESH_1_REG,
    &LDPC_LDPC_CWB_FILL_THRESH_2_REG,
    &LDPC_LDPC_CWB_FILL_THRESH_3_REG,
    &LDPC_LDPC_ARB_CONFIG_REG,
    &LDPC_LDPC_DEC_CTRL_0_REG,
    &LDPC_LDPC_DEC_SCALE_0_REG,
    &LDPC_LDPC_DEC_LLR_MAX_0_REG,
    &LDPC_LDPC_DEC_LLR_SCALE_0_REG,
    &LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_0_REG,
    &LDPC_LDPC_DEC_EARLY_FAIL_DET_0_REG,
    &LDPC_LDPC_DEC_DYN_SCALING_0_REG,
    &LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_0_REG,
    &LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_0_REG,
    &LDPC_LDPC_DEC_LOAD_DET_0_REG,
    &LDPC_LDPC_DEC_STAT_CW_CNT_0_REG,
    &LDPC_LDPC_DEC_STAT_CW_FAIL_CNT_0_REG,
    &LDPC_LDPC_DEC_STAT_BITERR_01_CNT_0_REG,
    &LDPC_LDPC_DEC_STAT_BITERR_10_CNT_0_REG,
    &LDPC_LDPC_ENC_ITU_ONU_TX_LATENCY_CFG_REG,
    &LDPC_LDPC_DEC_CTRL_1_REG,
    &LDPC_LDPC_DEC_SCALE_1_REG,
    &LDPC_LDPC_DEC_LLR_MAX_1_REG,
    &LDPC_LDPC_DEC_LLR_SCALE_1_REG,
    &LDPC_LDPC_DEC_PER_ONU_ITER_PROFILES_1_REG,
    &LDPC_LDPC_DEC_EARLY_FAIL_DET_1_REG,
    &LDPC_LDPC_DEC_DYN_SCALING_1_REG,
    &LDPC_LDPC_DEC_DYN_SCALE_THRESH_0_1_REG,
    &LDPC_LDPC_DEC_DYN_SCALE_THRESH_1_1_REG,
    &LDPC_LDPC_DEC_LOAD_DET_1_REG,
    &LDPC_LDPC_DEC_STAT_CW_CNT_1_REG,
    &LDPC_LDPC_DEC_STAT_CW_FAIL_CNT_1_REG,
    &LDPC_LDPC_DEC_STAT_BITERR_01_CNT_1_REG,
    &LDPC_LDPC_DEC_STAT_BITERR_10_CNT_1_REG,
    &LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_0_REG,
    &LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_1_REG,
    &LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_2_REG,
    &LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_3_REG,
    &LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_4_REG,
    &LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_5_REG,
    &LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_6_REG,
    &LDPC_LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_7_REG,
    &LDPC_LDPC_DP_COMMAND_REG,
    &LDPC_LDPC_DP_DATA0_REG,
    &LDPC_LDPC_DP_DATA1_REG,
    &LDPC_LDPC_DP_DATA2_REG,
    &LDPC_LDPC_DP_DATA3_REG,
    &LDPC_LDPC_DP_DATA4_REG,
    &LDPC_LDPC_DP_DATA5_REG,
    &LDPC_LDPC_DP_DATA6_REG,
    &LDPC_LDPC_DP_DATA7_REG,
    &LDPC_LDPC_DEC_SELF_TEST_CONFIG_0_REG,
    &LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_0_REG,
    &LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_1_REG,
    &LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_2_REG,
    &LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_3_REG,
    &LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_4_REG,
    &LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_5_REG,
    &LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_6_REG,
    &LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_0_7_REG,
    &LDPC_LDPC_DEC_SELF_TEST_ERROR_RATE_0_REG,
    &LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_0_REG,
    &LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_1_REG,
    &LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_2_REG,
    &LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_3_REG,
    &LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_4_REG,
    &LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_5_REG,
    &LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_6_REG,
    &LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_0_7_REG,
    &LDPC_LDPC_DEC_SELF_TEST_PRBS_CHK_STATUS_0_REG,
    &LDPC_LDPC_DEC_SELF_TEST_PRBS_CHK_PRBS_ERRORS_0_REG,
    &LDPC_LDPC_DEC_SELF_TEST_CONFIG_1_REG,
    &LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_0_REG,
    &LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_1_REG,
    &LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_2_REG,
    &LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_3_REG,
    &LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_4_REG,
    &LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_5_REG,
    &LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_6_REG,
    &LDPC_LDPC_DEC_SELF_TEST_PRBS_SEED_1_7_REG,
    &LDPC_LDPC_DEC_SELF_TEST_ERROR_RATE_1_REG,
    &LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_0_REG,
    &LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_1_REG,
    &LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_2_REG,
    &LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_3_REG,
    &LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_4_REG,
    &LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_5_REG,
    &LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_6_REG,
    &LDPC_LDPC_DEC_SELF_TEST_ERROR_MASK_1_7_REG,
    &LDPC_LDPC_DEC_SELF_TEST_PRBS_CHK_STATUS_1_REG,
    &LDPC_LDPC_DEC_SELF_TEST_PRBS_CHK_PRBS_ERRORS_1_REG,
    &LDPC_LDPC_BPCM_ZONE_ACTIVE_REG,
    &LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_0_REG,
    &LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_1_REG,
    &LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_2_REG,
    &LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_3_REG,
    &LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_4_REG,
    &LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_5_REG,
    &LDPC_LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_6_REG,
    &LDPC_LDPC_AETH_PRBS_SELF_TEST_GEN_RATE_REG,
};

static unsigned long LDPC_ADDRS[] =
{
    0x80300000,
};

const ru_block_rec LDPC_BLOCK = 
{
    "LDPC",
    LDPC_ADDRS,
    1,
    107,
    LDPC_REGS
};

/* End of file LDPC.c */
