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
 * Field: HSP_RX_PRBS_CFG_EN
 ******************************************************************************/
const ru_field_rec HSP_RX_PRBS_CFG_EN_FIELD =
{
    "EN",
#if RU_INCLUDE_DESC
    "en",
    "Enable/disable the PRBS checker."
    ""
    "0 - disable the PRBS checker."
    "1 - enables the PRBS checker.",
#endif
    HSP_RX_PRBS_CFG_EN_FIELD_MASK,
    0,
    HSP_RX_PRBS_CFG_EN_FIELD_WIDTH,
    HSP_RX_PRBS_CFG_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PRBS_CFG_BIT_SWAP_EN
 ******************************************************************************/
const ru_field_rec HSP_RX_PRBS_CFG_BIT_SWAP_EN_FIELD =
{
    "BIT_SWAP_EN",
#if RU_INCLUDE_DESC
    "bit_swap_en",
    "RX input data bit swapping"
    ""
    "0 - No bit swapping"
    "1 - Enables bit swapping",
#endif
    HSP_RX_PRBS_CFG_BIT_SWAP_EN_FIELD_MASK,
    0,
    HSP_RX_PRBS_CFG_BIT_SWAP_EN_FIELD_WIDTH,
    HSP_RX_PRBS_CFG_BIT_SWAP_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PRBS_CFG_BIT_INV_EN
 ******************************************************************************/
const ru_field_rec HSP_RX_PRBS_CFG_BIT_INV_EN_FIELD =
{
    "BIT_INV_EN",
#if RU_INCLUDE_DESC
    "bit_inv_en",
    "RX input data bit inverting."
    ""
    "0 - no bit wise inverting"
    "1 - bit wise inverting",
#endif
    HSP_RX_PRBS_CFG_BIT_INV_EN_FIELD_MASK,
    0,
    HSP_RX_PRBS_CFG_BIT_INV_EN_FIELD_WIDTH,
    HSP_RX_PRBS_CFG_BIT_INV_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PRBS_CFG_STUCK_AT_FAILED
 ******************************************************************************/
const ru_field_rec HSP_RX_PRBS_CFG_STUCK_AT_FAILED_FIELD =
{
    "STUCK_AT_FAILED",
#if RU_INCLUDE_DESC
    "stuck_at_failed",
    "If this bit is set and PRBS checker moves to FAILED state. It will stay at FAILED state until PRBS checker is disabled."
    ""
    "0 - No stuck failed state."
    "1 - stuck failed state.",
#endif
    HSP_RX_PRBS_CFG_STUCK_AT_FAILED_FIELD_MASK,
    0,
    HSP_RX_PRBS_CFG_STUCK_AT_FAILED_FIELD_WIDTH,
    HSP_RX_PRBS_CFG_STUCK_AT_FAILED_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PRBS_CFG_LOCK_INTERVAL_EN
 ******************************************************************************/
const ru_field_rec HSP_RX_PRBS_CFG_LOCK_INTERVAL_EN_FIELD =
{
    "LOCK_INTERVAL_EN",
#if RU_INCLUDE_DESC
    "lock_interval_en",
    "0 - disable interval checking at LOCKED state."
    ""
    "1 - enable interval checking at LOCKED state."
    "",
#endif
    HSP_RX_PRBS_CFG_LOCK_INTERVAL_EN_FIELD_MASK,
    0,
    HSP_RX_PRBS_CFG_LOCK_INTERVAL_EN_FIELD_WIDTH,
    HSP_RX_PRBS_CFG_LOCK_INTERVAL_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PRBS_CFG_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_PRBS_CFG_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_PRBS_CFG_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_PRBS_CFG_RESERVED0_FIELD_WIDTH,
    HSP_RX_PRBS_CFG_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PRBS_CFG_POLY
 ******************************************************************************/
const ru_field_rec HSP_RX_PRBS_CFG_POLY_FIELD =
{
    "POLY",
#if RU_INCLUDE_DESC
    "poly",
    "configure the PRBS polynomial."
    ""
    "0 - PRBS7"
    "1 - PRBS9"
    "2 - PRBS11"
    "3 - PRBS15"
    "4 - PRBS23"
    "5 - PRBS31"
    "6 - PRBS58",
#endif
    HSP_RX_PRBS_CFG_POLY_FIELD_MASK,
    0,
    HSP_RX_PRBS_CFG_POLY_FIELD_WIDTH,
    HSP_RX_PRBS_CFG_POLY_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PRBS_CFG_RESERVED1
 ******************************************************************************/
const ru_field_rec HSP_RX_PRBS_CFG_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_PRBS_CFG_RESERVED1_FIELD_MASK,
    0,
    HSP_RX_PRBS_CFG_RESERVED1_FIELD_WIDTH,
    HSP_RX_PRBS_CFG_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PRBS_CFG_SEARCH_NUM_WORDS_TO_CHK
 ******************************************************************************/
const ru_field_rec HSP_RX_PRBS_CFG_SEARCH_NUM_WORDS_TO_CHK_FIELD =
{
    "NUM_WORDS_TO_CHK",
#if RU_INCLUDE_DESC
    "num_words_to_chk",
    "Number of words to check/compare for achieving lock state."
    "0 means 1 word, 1 means 2 words, ...",
#endif
    HSP_RX_PRBS_CFG_SEARCH_NUM_WORDS_TO_CHK_FIELD_MASK,
    0,
    HSP_RX_PRBS_CFG_SEARCH_NUM_WORDS_TO_CHK_FIELD_WIDTH,
    HSP_RX_PRBS_CFG_SEARCH_NUM_WORDS_TO_CHK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PRBS_CFG_SEARCH_NUM_TRIES
 ******************************************************************************/
const ru_field_rec HSP_RX_PRBS_CFG_SEARCH_NUM_TRIES_FIELD =
{
    "NUM_TRIES",
#if RU_INCLUDE_DESC
    "num_tries",
    "Number of tries/attempts before giving up."
    "0 means 1 try, 1 means 2 tries, ...",
#endif
    HSP_RX_PRBS_CFG_SEARCH_NUM_TRIES_FIELD_MASK,
    0,
    HSP_RX_PRBS_CFG_SEARCH_NUM_TRIES_FIELD_WIDTH,
    HSP_RX_PRBS_CFG_SEARCH_NUM_TRIES_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PRBS_CFG_SEARCH_MAX_ERRORS
 ******************************************************************************/
const ru_field_rec HSP_RX_PRBS_CFG_SEARCH_MAX_ERRORS_FIELD =
{
    "MAX_ERRORS",
#if RU_INCLUDE_DESC
    "max_errors",
    "Maximum errors allowed for achieving lock state",
#endif
    HSP_RX_PRBS_CFG_SEARCH_MAX_ERRORS_FIELD_MASK,
    0,
    HSP_RX_PRBS_CFG_SEARCH_MAX_ERRORS_FIELD_WIDTH,
    HSP_RX_PRBS_CFG_SEARCH_MAX_ERRORS_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PRBS_CFG_LOCK_INTERVAL_0_INTERVAL
 ******************************************************************************/
const ru_field_rec HSP_RX_PRBS_CFG_LOCK_INTERVAL_0_INTERVAL_FIELD =
{
    "INTERVAL",
#if RU_INCLUDE_DESC
    "interval",
    "setting the interval window for checking the PRBS at LOCKED stage."
    ""
    "0 - interval window of 1 word."
    "1 - interval window of 2 words."
    "2 - interval window of 3 words."
    "...",
#endif
    HSP_RX_PRBS_CFG_LOCK_INTERVAL_0_INTERVAL_FIELD_MASK,
    0,
    HSP_RX_PRBS_CFG_LOCK_INTERVAL_0_INTERVAL_FIELD_WIDTH,
    HSP_RX_PRBS_CFG_LOCK_INTERVAL_0_INTERVAL_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PRBS_CFG_LOCK_INTERVAL_1_INTERVAL
 ******************************************************************************/
const ru_field_rec HSP_RX_PRBS_CFG_LOCK_INTERVAL_1_INTERVAL_FIELD =
{
    "INTERVAL",
#if RU_INCLUDE_DESC
    "interval",
    "setting the interval window for checking the PRBS at LOCKED stage."
    ""
    "0 - interval window of 1 word."
    "1 - interval window of 2 words."
    "2 - interval window of 3 words."
    "...",
#endif
    HSP_RX_PRBS_CFG_LOCK_INTERVAL_1_INTERVAL_FIELD_MASK,
    0,
    HSP_RX_PRBS_CFG_LOCK_INTERVAL_1_INTERVAL_FIELD_WIDTH,
    HSP_RX_PRBS_CFG_LOCK_INTERVAL_1_INTERVAL_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PRBS_CFG_LOCK_INTERVAL_1_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_PRBS_CFG_LOCK_INTERVAL_1_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_PRBS_CFG_LOCK_INTERVAL_1_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_PRBS_CFG_LOCK_INTERVAL_1_RESERVED0_FIELD_WIDTH,
    HSP_RX_PRBS_CFG_LOCK_INTERVAL_1_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PRBS_CFG_LOCK_EXIT_MAX_ERRORS_0_MAX_ERRORS
 ******************************************************************************/
const ru_field_rec HSP_RX_PRBS_CFG_LOCK_EXIT_MAX_ERRORS_0_MAX_ERRORS_FIELD =
{
    "MAX_ERRORS",
#if RU_INCLUDE_DESC
    "max_errors",
    "Maximum errors allowed at lock state",
#endif
    HSP_RX_PRBS_CFG_LOCK_EXIT_MAX_ERRORS_0_MAX_ERRORS_FIELD_MASK,
    0,
    HSP_RX_PRBS_CFG_LOCK_EXIT_MAX_ERRORS_0_MAX_ERRORS_FIELD_WIDTH,
    HSP_RX_PRBS_CFG_LOCK_EXIT_MAX_ERRORS_0_MAX_ERRORS_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PRBS_CFG_LOCK_EXIT_MAX_ERRORS_1_MAX_ERRORS
 ******************************************************************************/
const ru_field_rec HSP_RX_PRBS_CFG_LOCK_EXIT_MAX_ERRORS_1_MAX_ERRORS_FIELD =
{
    "MAX_ERRORS",
#if RU_INCLUDE_DESC
    "max_errors",
    "Maximum errors allowed at lock state",
#endif
    HSP_RX_PRBS_CFG_LOCK_EXIT_MAX_ERRORS_1_MAX_ERRORS_FIELD_MASK,
    0,
    HSP_RX_PRBS_CFG_LOCK_EXIT_MAX_ERRORS_1_MAX_ERRORS_FIELD_WIDTH,
    HSP_RX_PRBS_CFG_LOCK_EXIT_MAX_ERRORS_1_MAX_ERRORS_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PRBS_CFG_LOCK_EXIT_MAX_ERRORS_1_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_PRBS_CFG_LOCK_EXIT_MAX_ERRORS_1_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_PRBS_CFG_LOCK_EXIT_MAX_ERRORS_1_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_PRBS_CFG_LOCK_EXIT_MAX_ERRORS_1_RESERVED0_FIELD_WIDTH,
    HSP_RX_PRBS_CFG_LOCK_EXIT_MAX_ERRORS_1_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PRBS_ERROR_ACC_ACC
 ******************************************************************************/
const ru_field_rec HSP_RX_PRBS_ERROR_ACC_ACC_FIELD =
{
    "ACC",
#if RU_INCLUDE_DESC
    "acc",
    "Total accumulated number of errors",
#endif
    HSP_RX_PRBS_ERROR_ACC_ACC_FIELD_MASK,
    0,
    HSP_RX_PRBS_ERROR_ACC_ACC_FIELD_WIDTH,
    HSP_RX_PRBS_ERROR_ACC_ACC_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PRBS_ERROR_ACC_LOCK_EXIT_ACC
 ******************************************************************************/
const ru_field_rec HSP_RX_PRBS_ERROR_ACC_LOCK_EXIT_ACC_FIELD =
{
    "ACC",
#if RU_INCLUDE_DESC
    "acc",
    "number of errors when moving from LOCKED  state to FAILED state or for BER capturing.",
#endif
    HSP_RX_PRBS_ERROR_ACC_LOCK_EXIT_ACC_FIELD_MASK,
    0,
    HSP_RX_PRBS_ERROR_ACC_LOCK_EXIT_ACC_FIELD_WIDTH,
    HSP_RX_PRBS_ERROR_ACC_LOCK_EXIT_ACC_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PRBS_NUM_WORDS_LOCK_EXIT_VAL
 ******************************************************************************/
const ru_field_rec HSP_RX_PRBS_NUM_WORDS_LOCK_EXIT_VAL_FIELD =
{
    "VAL",
#if RU_INCLUDE_DESC
    "val",
    "number of words when moving from LOCKED  state to FAILED state or for BER capturing.",
#endif
    HSP_RX_PRBS_NUM_WORDS_LOCK_EXIT_VAL_FIELD_MASK,
    0,
    HSP_RX_PRBS_NUM_WORDS_LOCK_EXIT_VAL_FIELD_WIDTH,
    HSP_RX_PRBS_NUM_WORDS_LOCK_EXIT_VAL_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PRBS_STATUS_STATE
 ******************************************************************************/
const ru_field_rec HSP_RX_PRBS_STATUS_STATE_FIELD =
{
    "STATE",
#if RU_INCLUDE_DESC
    "state",
    "PRBS states:"
    ""
    "0 - PRBS_ST_IDLE"
    "1 - PRBS_ST_PRE_LOAD_SEED"
    "2 - PRBS_ST_LOAD_SEED"
    "3 - PRBS_ST_COMP_SEQ (SYNC)"
    "4 - PRBS_ST_LOCK"
    "5 - PRBS_ST_FAILED"
    "",
#endif
    HSP_RX_PRBS_STATUS_STATE_FIELD_MASK,
    0,
    HSP_RX_PRBS_STATUS_STATE_FIELD_WIDTH,
    HSP_RX_PRBS_STATUS_STATE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PRBS_STATUS_LOAD_SEED_FAILED
 ******************************************************************************/
const ru_field_rec HSP_RX_PRBS_STATUS_LOAD_SEED_FAILED_FIELD =
{
    "LOAD_SEED_FAILED",
#if RU_INCLUDE_DESC
    "load_seed_failed",
    "PRBS loading seeds failed. Could not find non-zero seeds for number of tries.",
#endif
    HSP_RX_PRBS_STATUS_LOAD_SEED_FAILED_FIELD_MASK,
    0,
    HSP_RX_PRBS_STATUS_LOAD_SEED_FAILED_FIELD_WIDTH,
    HSP_RX_PRBS_STATUS_LOAD_SEED_FAILED_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PRBS_STATUS_FAILED_TO_ACHIEVE_LOCK
 ******************************************************************************/
const ru_field_rec HSP_RX_PRBS_STATUS_FAILED_TO_ACHIEVE_LOCK_FIELD =
{
    "FAILED_TO_ACHIEVE_LOCK",
#if RU_INCLUDE_DESC
    "failed_to_achieve_lock",
    "failed to achieve lock on last try.",
#endif
    HSP_RX_PRBS_STATUS_FAILED_TO_ACHIEVE_LOCK_FIELD_MASK,
    0,
    HSP_RX_PRBS_STATUS_FAILED_TO_ACHIEVE_LOCK_FIELD_WIDTH,
    HSP_RX_PRBS_STATUS_FAILED_TO_ACHIEVE_LOCK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PRBS_STATUS_ENTERS_LOCK_STATE
 ******************************************************************************/
const ru_field_rec HSP_RX_PRBS_STATUS_ENTERS_LOCK_STATE_FIELD =
{
    "ENTERS_LOCK_STATE",
#if RU_INCLUDE_DESC
    "enters_lock_state",
    "PRBS checker enters lock state",
#endif
    HSP_RX_PRBS_STATUS_ENTERS_LOCK_STATE_FIELD_MASK,
    0,
    HSP_RX_PRBS_STATUS_ENTERS_LOCK_STATE_FIELD_WIDTH,
    HSP_RX_PRBS_STATUS_ENTERS_LOCK_STATE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PRBS_STATUS_EXIT_LOCK_STATE
 ******************************************************************************/
const ru_field_rec HSP_RX_PRBS_STATUS_EXIT_LOCK_STATE_FIELD =
{
    "EXIT_LOCK_STATE",
#if RU_INCLUDE_DESC
    "exit_lock_state",
    "PRBS checker exit lock state",
#endif
    HSP_RX_PRBS_STATUS_EXIT_LOCK_STATE_FIELD_MASK,
    0,
    HSP_RX_PRBS_STATUS_EXIT_LOCK_STATE_FIELD_WIDTH,
    HSP_RX_PRBS_STATUS_EXIT_LOCK_STATE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PRBS_STATUS_AT_LEAST_ONE_ERROR_COMP_SEQ
 ******************************************************************************/
const ru_field_rec HSP_RX_PRBS_STATUS_AT_LEAST_ONE_ERROR_COMP_SEQ_FIELD =
{
    "AT_LEAST_ONE_ERROR_COMP_SEQ",
#if RU_INCLUDE_DESC
    "at_least_one_error_comp_seq",
    "At least one error at COMP_SEQ state",
#endif
    HSP_RX_PRBS_STATUS_AT_LEAST_ONE_ERROR_COMP_SEQ_FIELD_MASK,
    0,
    HSP_RX_PRBS_STATUS_AT_LEAST_ONE_ERROR_COMP_SEQ_FIELD_WIDTH,
    HSP_RX_PRBS_STATUS_AT_LEAST_ONE_ERROR_COMP_SEQ_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PRBS_STATUS_AT_LEAST_ONE_ERROR_LOCKED
 ******************************************************************************/
const ru_field_rec HSP_RX_PRBS_STATUS_AT_LEAST_ONE_ERROR_LOCKED_FIELD =
{
    "AT_LEAST_ONE_ERROR_LOCKED",
#if RU_INCLUDE_DESC
    "at_least_one_error_locked",
    "At least one error at LOCKED state",
#endif
    HSP_RX_PRBS_STATUS_AT_LEAST_ONE_ERROR_LOCKED_FIELD_MASK,
    0,
    HSP_RX_PRBS_STATUS_AT_LEAST_ONE_ERROR_LOCKED_FIELD_WIDTH,
    HSP_RX_PRBS_STATUS_AT_LEAST_ONE_ERROR_LOCKED_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PRBS_STATUS_ERROR_ACC_SAT_COMP_SEQ
 ******************************************************************************/
const ru_field_rec HSP_RX_PRBS_STATUS_ERROR_ACC_SAT_COMP_SEQ_FIELD =
{
    "ERROR_ACC_SAT_COMP_SEQ",
#if RU_INCLUDE_DESC
    "error_acc_sat_comp_seq",
    "Error accumulation saturate at COMP_SEQ state",
#endif
    HSP_RX_PRBS_STATUS_ERROR_ACC_SAT_COMP_SEQ_FIELD_MASK,
    0,
    HSP_RX_PRBS_STATUS_ERROR_ACC_SAT_COMP_SEQ_FIELD_WIDTH,
    HSP_RX_PRBS_STATUS_ERROR_ACC_SAT_COMP_SEQ_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PRBS_STATUS_ERROR_ACC_SAT_LOCKED
 ******************************************************************************/
const ru_field_rec HSP_RX_PRBS_STATUS_ERROR_ACC_SAT_LOCKED_FIELD =
{
    "ERROR_ACC_SAT_LOCKED",
#if RU_INCLUDE_DESC
    "error_acc_sat_locked",
    "Error accumulation saturate at LOCKED state",
#endif
    HSP_RX_PRBS_STATUS_ERROR_ACC_SAT_LOCKED_FIELD_MASK,
    0,
    HSP_RX_PRBS_STATUS_ERROR_ACC_SAT_LOCKED_FIELD_WIDTH,
    HSP_RX_PRBS_STATUS_ERROR_ACC_SAT_LOCKED_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PRBS_STATUS_ERROR_ACC_SAT_FAILED
 ******************************************************************************/
const ru_field_rec HSP_RX_PRBS_STATUS_ERROR_ACC_SAT_FAILED_FIELD =
{
    "ERROR_ACC_SAT_FAILED",
#if RU_INCLUDE_DESC
    "error_acc_sat_failed",
    "Error accumulation saturate at FAILED state",
#endif
    HSP_RX_PRBS_STATUS_ERROR_ACC_SAT_FAILED_FIELD_MASK,
    0,
    HSP_RX_PRBS_STATUS_ERROR_ACC_SAT_FAILED_FIELD_WIDTH,
    HSP_RX_PRBS_STATUS_ERROR_ACC_SAT_FAILED_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PRBS_STATUS_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_PRBS_STATUS_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_PRBS_STATUS_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_PRBS_STATUS_RESERVED0_FIELD_WIDTH,
    HSP_RX_PRBS_STATUS_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PRBS_CMD_CLR
 ******************************************************************************/
const ru_field_rec HSP_RX_PRBS_CMD_CLR_FIELD =
{
    "CLR",
#if RU_INCLUDE_DESC
    "clr",
    "clear error accumulator and BER words counter.",
#endif
    HSP_RX_PRBS_CMD_CLR_FIELD_MASK,
    0,
    HSP_RX_PRBS_CMD_CLR_FIELD_WIDTH,
    HSP_RX_PRBS_CMD_CLR_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PRBS_CMD_MAN_BER_CAP
 ******************************************************************************/
const ru_field_rec HSP_RX_PRBS_CMD_MAN_BER_CAP_FIELD =
{
    "MAN_BER_CAP",
#if RU_INCLUDE_DESC
    "man_ber_cap",
    "Manually capture BER."
    ""
    "Number of words is captured in NUM_WORDS_LOCK_EXIT register (64 bits)."
    ""
    "Number of error bits is captured in ERROR_ACC_LOCK_EXIT register (32 bits)."
    ""
    "BER equation:"
    ""
    "BER = ERROR_ACC_LOCK_EXIT / (128*(NUM_WORDS_LOCK_EXIT + 1))",
#endif
    HSP_RX_PRBS_CMD_MAN_BER_CAP_FIELD_MASK,
    0,
    HSP_RX_PRBS_CMD_MAN_BER_CAP_FIELD_WIDTH,
    HSP_RX_PRBS_CMD_MAN_BER_CAP_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_PRBS_CMD_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_PRBS_CMD_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_PRBS_CMD_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_PRBS_CMD_RESERVED0_FIELD_WIDTH,
    HSP_RX_PRBS_CMD_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

#endif /* RU_INCLUDE_FIELD_DB */

/******************************************************************************
 * Register: HSP_RX_PRBS_CFG
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PRBS_CFG_FIELDS[] =
{
    &HSP_RX_PRBS_CFG_EN_FIELD,
    &HSP_RX_PRBS_CFG_BIT_SWAP_EN_FIELD,
    &HSP_RX_PRBS_CFG_BIT_INV_EN_FIELD,
    &HSP_RX_PRBS_CFG_STUCK_AT_FAILED_FIELD,
    &HSP_RX_PRBS_CFG_LOCK_INTERVAL_EN_FIELD,
    &HSP_RX_PRBS_CFG_RESERVED0_FIELD,
    &HSP_RX_PRBS_CFG_POLY_FIELD,
    &HSP_RX_PRBS_CFG_RESERVED1_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PRBS_CFG_REG = 
{
    "CFG",
#if RU_INCLUDE_DESC
    "CFG Register",
    "configure the PRBS polynomial and activate the PRBS.",
#endif
    HSP_RX_PRBS_CFG_REG_OFFSET,
    0,
    0,
    313,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    8,
    HSP_RX_PRBS_CFG_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_PRBS_CFG_SEARCH
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PRBS_CFG_SEARCH_FIELDS[] =
{
    &HSP_RX_PRBS_CFG_SEARCH_NUM_WORDS_TO_CHK_FIELD,
    &HSP_RX_PRBS_CFG_SEARCH_NUM_TRIES_FIELD,
    &HSP_RX_PRBS_CFG_SEARCH_MAX_ERRORS_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PRBS_CFG_SEARCH_REG = 
{
    "CFG_SEARCH",
#if RU_INCLUDE_DESC
    "CFG_SEARCH Register",
    "configure the thresholds for SEQ_COMP (sync) stage",
#endif
    HSP_RX_PRBS_CFG_SEARCH_REG_OFFSET,
    0,
    0,
    314,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    HSP_RX_PRBS_CFG_SEARCH_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_PRBS_CFG_LOCK_INTERVAL_0
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PRBS_CFG_LOCK_INTERVAL_0_FIELDS[] =
{
    &HSP_RX_PRBS_CFG_LOCK_INTERVAL_0_INTERVAL_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PRBS_CFG_LOCK_INTERVAL_0_REG = 
{
    "CFG_LOCK_INTERVAL_0",
#if RU_INCLUDE_DESC
    "CFG_LOCK_INTERVAL_0 Register",
    "LOCKED stage interval window."
    "0 means 1 word, 1 means 2 words, ...",
#endif
    HSP_RX_PRBS_CFG_LOCK_INTERVAL_0_REG_OFFSET,
    0,
    0,
    315,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_RX_PRBS_CFG_LOCK_INTERVAL_0_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_PRBS_CFG_LOCK_INTERVAL_1
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PRBS_CFG_LOCK_INTERVAL_1_FIELDS[] =
{
    &HSP_RX_PRBS_CFG_LOCK_INTERVAL_1_INTERVAL_FIELD,
    &HSP_RX_PRBS_CFG_LOCK_INTERVAL_1_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PRBS_CFG_LOCK_INTERVAL_1_REG = 
{
    "CFG_LOCK_INTERVAL_1",
#if RU_INCLUDE_DESC
    "CFG_LOCK_INTERVAL_1 Register",
    "LOCKED stage interval window.",
#endif
    HSP_RX_PRBS_CFG_LOCK_INTERVAL_1_REG_OFFSET,
    0,
    0,
    316,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    HSP_RX_PRBS_CFG_LOCK_INTERVAL_1_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_PRBS_CFG_LOCK_EXIT_MAX_ERRORS_0
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PRBS_CFG_LOCK_EXIT_MAX_ERRORS_0_FIELDS[] =
{
    &HSP_RX_PRBS_CFG_LOCK_EXIT_MAX_ERRORS_0_MAX_ERRORS_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PRBS_CFG_LOCK_EXIT_MAX_ERRORS_0_REG = 
{
    "CFG_LOCK_EXIT_MAX_ERRORS_0",
#if RU_INCLUDE_DESC
    "CFG_LOCK_EXIT_MAX_ERRORS_0 Register",
    "Maximum errors allowed at lock state",
#endif
    HSP_RX_PRBS_CFG_LOCK_EXIT_MAX_ERRORS_0_REG_OFFSET,
    0,
    0,
    317,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_RX_PRBS_CFG_LOCK_EXIT_MAX_ERRORS_0_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_PRBS_CFG_LOCK_EXIT_MAX_ERRORS_1
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PRBS_CFG_LOCK_EXIT_MAX_ERRORS_1_FIELDS[] =
{
    &HSP_RX_PRBS_CFG_LOCK_EXIT_MAX_ERRORS_1_MAX_ERRORS_FIELD,
    &HSP_RX_PRBS_CFG_LOCK_EXIT_MAX_ERRORS_1_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PRBS_CFG_LOCK_EXIT_MAX_ERRORS_1_REG = 
{
    "CFG_LOCK_EXIT_MAX_ERRORS_1",
#if RU_INCLUDE_DESC
    "CFG_LOCK_EXIT_MAX_ERRORS_1 Register",
    "Maximum errors allowed at lock state",
#endif
    HSP_RX_PRBS_CFG_LOCK_EXIT_MAX_ERRORS_1_REG_OFFSET,
    0,
    0,
    318,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    HSP_RX_PRBS_CFG_LOCK_EXIT_MAX_ERRORS_1_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_PRBS_ERROR_ACC
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PRBS_ERROR_ACC_FIELDS[] =
{
    &HSP_RX_PRBS_ERROR_ACC_ACC_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PRBS_ERROR_ACC_REG = 
{
    "ERROR_ACC",
#if RU_INCLUDE_DESC
    "ERROR_ACC %i Register",
    "PRBS error accumulator",
#endif
    HSP_RX_PRBS_ERROR_ACC_REG_OFFSET,
    HSP_RX_PRBS_ERROR_ACC_REG_RAM_CNT,
    4,
    319,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_RX_PRBS_ERROR_ACC_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_PRBS_ERROR_ACC_LOCK_EXIT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PRBS_ERROR_ACC_LOCK_EXIT_FIELDS[] =
{
    &HSP_RX_PRBS_ERROR_ACC_LOCK_EXIT_ACC_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PRBS_ERROR_ACC_LOCK_EXIT_REG = 
{
    "ERROR_ACC_LOCK_EXIT",
#if RU_INCLUDE_DESC
    "ERROR_ACC_LOCK_EXIT %i Register",
    "Accumulated number of errors when exiting lock state or for manual BER capturing or at end of each interval (if enabled).",
#endif
    HSP_RX_PRBS_ERROR_ACC_LOCK_EXIT_REG_OFFSET,
    HSP_RX_PRBS_ERROR_ACC_LOCK_EXIT_REG_RAM_CNT,
    4,
    320,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_RX_PRBS_ERROR_ACC_LOCK_EXIT_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_PRBS_NUM_WORDS_LOCK_EXIT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PRBS_NUM_WORDS_LOCK_EXIT_FIELDS[] =
{
    &HSP_RX_PRBS_NUM_WORDS_LOCK_EXIT_VAL_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PRBS_NUM_WORDS_LOCK_EXIT_REG = 
{
    "NUM_WORDS_LOCK_EXIT",
#if RU_INCLUDE_DESC
    "NUM_WORDS_LOCK_EXIT %i Register",
    "number of words when exiting lock state or for manual BER capturing or at end of each interval (if enabled)."
    "0 means 1 word, 1 means 2 words ...",
#endif
    HSP_RX_PRBS_NUM_WORDS_LOCK_EXIT_REG_OFFSET,
    HSP_RX_PRBS_NUM_WORDS_LOCK_EXIT_REG_RAM_CNT,
    4,
    321,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_RX_PRBS_NUM_WORDS_LOCK_EXIT_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_PRBS_STATUS
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PRBS_STATUS_FIELDS[] =
{
    &HSP_RX_PRBS_STATUS_STATE_FIELD,
    &HSP_RX_PRBS_STATUS_LOAD_SEED_FAILED_FIELD,
    &HSP_RX_PRBS_STATUS_FAILED_TO_ACHIEVE_LOCK_FIELD,
    &HSP_RX_PRBS_STATUS_ENTERS_LOCK_STATE_FIELD,
    &HSP_RX_PRBS_STATUS_EXIT_LOCK_STATE_FIELD,
    &HSP_RX_PRBS_STATUS_AT_LEAST_ONE_ERROR_COMP_SEQ_FIELD,
    &HSP_RX_PRBS_STATUS_AT_LEAST_ONE_ERROR_LOCKED_FIELD,
    &HSP_RX_PRBS_STATUS_ERROR_ACC_SAT_COMP_SEQ_FIELD,
    &HSP_RX_PRBS_STATUS_ERROR_ACC_SAT_LOCKED_FIELD,
    &HSP_RX_PRBS_STATUS_ERROR_ACC_SAT_FAILED_FIELD,
    &HSP_RX_PRBS_STATUS_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PRBS_STATUS_REG = 
{
    "STATUS",
#if RU_INCLUDE_DESC
    "STATUS Register",
    "PRBS status",
#endif
    HSP_RX_PRBS_STATUS_REG_OFFSET,
    0,
    0,
    322,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    11,
    HSP_RX_PRBS_STATUS_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_PRBS_CMD
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PRBS_CMD_FIELDS[] =
{
    &HSP_RX_PRBS_CMD_CLR_FIELD,
    &HSP_RX_PRBS_CMD_MAN_BER_CAP_FIELD,
    &HSP_RX_PRBS_CMD_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PRBS_CMD_REG = 
{
    "CMD",
#if RU_INCLUDE_DESC
    "CMD Register",
    "PRBS command",
#endif
    HSP_RX_PRBS_CMD_REG_OFFSET,
    0,
    0,
    323,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    HSP_RX_PRBS_CMD_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Block: HSP_RX_PRBS
 ******************************************************************************/
static const ru_reg_rec *HSP_RX_PRBS_REGS[] =
{
    &HSP_RX_PRBS_CFG_REG,
    &HSP_RX_PRBS_CFG_SEARCH_REG,
    &HSP_RX_PRBS_CFG_LOCK_INTERVAL_0_REG,
    &HSP_RX_PRBS_CFG_LOCK_INTERVAL_1_REG,
    &HSP_RX_PRBS_CFG_LOCK_EXIT_MAX_ERRORS_0_REG,
    &HSP_RX_PRBS_CFG_LOCK_EXIT_MAX_ERRORS_1_REG,
    &HSP_RX_PRBS_ERROR_ACC_REG,
    &HSP_RX_PRBS_ERROR_ACC_LOCK_EXIT_REG,
    &HSP_RX_PRBS_NUM_WORDS_LOCK_EXIT_REG,
    &HSP_RX_PRBS_STATUS_REG,
    &HSP_RX_PRBS_CMD_REG,
};

unsigned long HSP_RX_PRBS_ADDRS[] =
{
    0x802c0fc0,
};

const ru_block_rec HSP_RX_PRBS_BLOCK = 
{
    "HSP_RX_PRBS",
    HSP_RX_PRBS_ADDRS,
    1,
    11,
    HSP_RX_PRBS_REGS
};

/* End of file HSP_RX_PRBS.c */
