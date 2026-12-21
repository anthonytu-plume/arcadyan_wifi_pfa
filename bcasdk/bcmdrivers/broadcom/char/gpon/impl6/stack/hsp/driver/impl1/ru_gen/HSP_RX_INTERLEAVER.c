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
 * Field: HSP_RX_INTERLEAVER_INTER_CFG_INPUT_POLARITY
 ******************************************************************************/
const ru_field_rec HSP_RX_INTERLEAVER_INTER_CFG_INPUT_POLARITY_FIELD =
{
    "INPUT_POLARITY",
#if RU_INCLUDE_DESC
    "input_polarity",
    "Interleave serdes data input Polarity"
    "0 &ndash; No inverse"
    "1 - Inverse"
    "",
#endif
    HSP_RX_INTERLEAVER_INTER_CFG_INPUT_POLARITY_FIELD_MASK,
    0,
    HSP_RX_INTERLEAVER_INTER_CFG_INPUT_POLARITY_FIELD_WIDTH,
    HSP_RX_INTERLEAVER_INTER_CFG_INPUT_POLARITY_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_INTERLEAVER_INTER_CFG_PSYNC_MAX_ERRORS
 ******************************************************************************/
const ru_field_rec HSP_RX_INTERLEAVER_INTER_CFG_PSYNC_MAX_ERRORS_FIELD =
{
    "PSYNC_MAX_ERRORS",
#if RU_INCLUDE_DESC
    "psync_max_errors",
    "Max errors threshold in PSBD",
#endif
    HSP_RX_INTERLEAVER_INTER_CFG_PSYNC_MAX_ERRORS_FIELD_MASK,
    0,
    HSP_RX_INTERLEAVER_INTER_CFG_PSYNC_MAX_ERRORS_FIELD_WIDTH,
    HSP_RX_INTERLEAVER_INTER_CFG_PSYNC_MAX_ERRORS_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_INTERLEAVER_INTER_CFG_BLOBK_BYPASS
 ******************************************************************************/
const ru_field_rec HSP_RX_INTERLEAVER_INTER_CFG_BLOBK_BYPASS_FIELD =
{
    "BLOBK_BYPASS",
#if RU_INCLUDE_DESC
    "block_bypass",
    "Interleaved block bypass"
    "Mainly for debug purpose in case we want block to be enabled and bypass for debug",
#endif
    HSP_RX_INTERLEAVER_INTER_CFG_BLOBK_BYPASS_FIELD_MASK,
    0,
    HSP_RX_INTERLEAVER_INTER_CFG_BLOBK_BYPASS_FIELD_WIDTH,
    HSP_RX_INTERLEAVER_INTER_CFG_BLOBK_BYPASS_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_INTERLEAVER_INTER_CFG_BYPASS_CW_EN_SRC_FSM
 ******************************************************************************/
const ru_field_rec HSP_RX_INTERLEAVER_INTER_CFG_BYPASS_CW_EN_SRC_FSM_FIELD =
{
    "BYPASS_CW_EN_SRC_FSM",
#if RU_INCLUDE_DESC
    "bypass_cw_enable_search_fsm",
    "0 &ndash; Disable bypass search FSM"
    "1 &ndash; enable bypass search FSM",
#endif
    HSP_RX_INTERLEAVER_INTER_CFG_BYPASS_CW_EN_SRC_FSM_FIELD_MASK,
    0,
    HSP_RX_INTERLEAVER_INTER_CFG_BYPASS_CW_EN_SRC_FSM_FIELD_WIDTH,
    HSP_RX_INTERLEAVER_INTER_CFG_BYPASS_CW_EN_SRC_FSM_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_INTERLEAVER_INTER_CFG_FIFO_TH
 ******************************************************************************/
const ru_field_rec HSP_RX_INTERLEAVER_INTER_CFG_FIFO_TH_FIELD =
{
    "FIFO_TH",
#if RU_INCLUDE_DESC
    "fifo_threshold",
    "Number of 128bit data entries in FIFO, should be aligned with CW size",
#endif
    HSP_RX_INTERLEAVER_INTER_CFG_FIFO_TH_FIELD_MASK,
    0,
    HSP_RX_INTERLEAVER_INTER_CFG_FIFO_TH_FIELD_WIDTH,
    HSP_RX_INTERLEAVER_INTER_CFG_FIFO_TH_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_INTERLEAVER_INTER_CFG_CW_SIZE
 ******************************************************************************/
const ru_field_rec HSP_RX_INTERLEAVER_INTER_CFG_CW_SIZE_FIELD =
{
    "CW_SIZE",
#if RU_INCLUDE_DESC
    "cw_size",
    "Number of 128bit data in code word",
#endif
    HSP_RX_INTERLEAVER_INTER_CFG_CW_SIZE_FIELD_MASK,
    0,
    HSP_RX_INTERLEAVER_INTER_CFG_CW_SIZE_FIELD_WIDTH,
    HSP_RX_INTERLEAVER_INTER_CFG_CW_SIZE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_INTERLEAVER_INTER_CFG_TIMEOUT
 ******************************************************************************/
const ru_field_rec HSP_RX_INTERLEAVER_INTER_CFG_TIMEOUT_FIELD =
{
    "TIMEOUT",
#if RU_INCLUDE_DESC
    "timeout",
    "Number of cycles from CW match to HUNT de-assertion",
#endif
    HSP_RX_INTERLEAVER_INTER_CFG_TIMEOUT_FIELD_MASK,
    0,
    HSP_RX_INTERLEAVER_INTER_CFG_TIMEOUT_FIELD_WIDTH,
    HSP_RX_INTERLEAVER_INTER_CFG_TIMEOUT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_INTERLEAVER_INTER_CFG_BLOCK_EN
 ******************************************************************************/
const ru_field_rec HSP_RX_INTERLEAVER_INTER_CFG_BLOCK_EN_FIELD =
{
    "BLOCK_EN",
#if RU_INCLUDE_DESC
    "block_enable",
    "Interleaved block enable"
    "0&ndash; Block disables"
    "1- Block enable"
    "",
#endif
    HSP_RX_INTERLEAVER_INTER_CFG_BLOCK_EN_FIELD_MASK,
    0,
    HSP_RX_INTERLEAVER_INTER_CFG_BLOCK_EN_FIELD_WIDTH,
    HSP_RX_INTERLEAVER_INTER_CFG_BLOCK_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_INTERLEAVER_INTER_DBG_MATCH_LOCK
 ******************************************************************************/
const ru_field_rec HSP_RX_INTERLEAVER_INTER_DBG_MATCH_LOCK_FIELD =
{
    "MATCH_LOCK",
#if RU_INCLUDE_DESC
    "match_lock",
    "Interleaved block bypass"
    "Mainly for debug purpose in case we want block to be enabled and bypass for debug"
    "",
#endif
    HSP_RX_INTERLEAVER_INTER_DBG_MATCH_LOCK_FIELD_MASK,
    0,
    HSP_RX_INTERLEAVER_INTER_DBG_MATCH_LOCK_FIELD_WIDTH,
    HSP_RX_INTERLEAVER_INTER_DBG_MATCH_LOCK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_INTERLEAVER_INTER_DBG_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_INTERLEAVER_INTER_DBG_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_INTERLEAVER_INTER_DBG_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_INTERLEAVER_INTER_DBG_RESERVED0_FIELD_WIDTH,
    HSP_RX_INTERLEAVER_INTER_DBG_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_INTERLEAVER_INTER_DBG_ALIGN_PS
 ******************************************************************************/
const ru_field_rec HSP_RX_INTERLEAVER_INTER_DBG_ALIGN_PS_FIELD =
{
    "ALIGN_PS",
#if RU_INCLUDE_DESC
    "align_ps",
    "main FSM"
    ""
    ""
    "",
#endif
    HSP_RX_INTERLEAVER_INTER_DBG_ALIGN_PS_FIELD_MASK,
    0,
    HSP_RX_INTERLEAVER_INTER_DBG_ALIGN_PS_FIELD_WIDTH,
    HSP_RX_INTERLEAVER_INTER_DBG_ALIGN_PS_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_INTERLEAVER_INTER_DBG_ALIGN_PS_MATCH
 ******************************************************************************/
const ru_field_rec HSP_RX_INTERLEAVER_INTER_DBG_ALIGN_PS_MATCH_FIELD =
{
    "ALIGN_PS_MATCH",
#if RU_INCLUDE_DESC
    "align_match_ps",
    "Sub block Match FSM"
    ""
    ""
    "",
#endif
    HSP_RX_INTERLEAVER_INTER_DBG_ALIGN_PS_MATCH_FIELD_MASK,
    0,
    HSP_RX_INTERLEAVER_INTER_DBG_ALIGN_PS_MATCH_FIELD_WIDTH,
    HSP_RX_INTERLEAVER_INTER_DBG_ALIGN_PS_MATCH_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_INTERLEAVER_INTER_DBG_RESERVED1
 ******************************************************************************/
const ru_field_rec HSP_RX_INTERLEAVER_INTER_DBG_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_INTERLEAVER_INTER_DBG_RESERVED1_FIELD_MASK,
    0,
    HSP_RX_INTERLEAVER_INTER_DBG_RESERVED1_FIELD_WIDTH,
    HSP_RX_INTERLEAVER_INTER_DBG_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

#endif /* RU_INCLUDE_FIELD_DB */

/******************************************************************************
 * Register: HSP_RX_INTERLEAVER_INTER_CFG
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_INTERLEAVER_INTER_CFG_FIELDS[] =
{
    &HSP_RX_INTERLEAVER_INTER_CFG_INPUT_POLARITY_FIELD,
    &HSP_RX_INTERLEAVER_INTER_CFG_PSYNC_MAX_ERRORS_FIELD,
    &HSP_RX_INTERLEAVER_INTER_CFG_BLOBK_BYPASS_FIELD,
    &HSP_RX_INTERLEAVER_INTER_CFG_BYPASS_CW_EN_SRC_FSM_FIELD,
    &HSP_RX_INTERLEAVER_INTER_CFG_FIFO_TH_FIELD,
    &HSP_RX_INTERLEAVER_INTER_CFG_CW_SIZE_FIELD,
    &HSP_RX_INTERLEAVER_INTER_CFG_TIMEOUT_FIELD,
    &HSP_RX_INTERLEAVER_INTER_CFG_BLOCK_EN_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_INTERLEAVER_INTER_CFG_REG = 
{
    "INTER_CFG",
#if RU_INCLUDE_DESC
    "INTERLEAVER_CFG Register",
    "Interleaver Configuration Register",
#endif
    HSP_RX_INTERLEAVER_INTER_CFG_REG_OFFSET,
    0,
    0,
    367,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    8,
    HSP_RX_INTERLEAVER_INTER_CFG_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_INTERLEAVER_INTER_DBG
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_INTERLEAVER_INTER_DBG_FIELDS[] =
{
    &HSP_RX_INTERLEAVER_INTER_DBG_MATCH_LOCK_FIELD,
    &HSP_RX_INTERLEAVER_INTER_DBG_RESERVED0_FIELD,
    &HSP_RX_INTERLEAVER_INTER_DBG_ALIGN_PS_FIELD,
    &HSP_RX_INTERLEAVER_INTER_DBG_ALIGN_PS_MATCH_FIELD,
    &HSP_RX_INTERLEAVER_INTER_DBG_RESERVED1_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_INTERLEAVER_INTER_DBG_REG = 
{
    "INTER_DBG",
#if RU_INCLUDE_DESC
    "INTERLEAVER_DBG Register",
    "Interleaver Debug Reg",
#endif
    HSP_RX_INTERLEAVER_INTER_DBG_REG_OFFSET,
    0,
    0,
    368,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    5,
    HSP_RX_INTERLEAVER_INTER_DBG_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Block: HSP_RX_INTERLEAVER
 ******************************************************************************/
static const ru_reg_rec *HSP_RX_INTERLEAVER_REGS[] =
{
    &HSP_RX_INTERLEAVER_INTER_CFG_REG,
    &HSP_RX_INTERLEAVER_INTER_DBG_REG,
};

unsigned long HSP_RX_INTERLEAVER_ADDRS[] =
{
    0x802c3830,
};

const ru_block_rec HSP_RX_INTERLEAVER_BLOCK = 
{
    "HSP_RX_INTERLEAVER",
    HSP_RX_INTERLEAVER_ADDRS,
    1,
    2,
    HSP_RX_INTERLEAVER_REGS
};

/* End of file HSP_RX_INTERLEAVER.c */
