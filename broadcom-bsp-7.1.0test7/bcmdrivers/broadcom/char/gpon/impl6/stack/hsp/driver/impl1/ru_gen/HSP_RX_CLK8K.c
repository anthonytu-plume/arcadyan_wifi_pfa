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
 * Field: HSP_RX_CLK8K_CFG_REQ_PHASE
 ******************************************************************************/
const ru_field_rec HSP_RX_CLK8K_CFG_REQ_PHASE_FIELD =
{
    "REQ_PHASE",
#if RU_INCLUDE_DESC
    "Phase_difference",
    "The desired phase difference between the free-running 8kHz output clock, and the incoming frame stream. When the phase difference is 0, the rising edge of the clock will coincide with the frame start."
    "When it is 1, the rising edge of the clock will be delayed by one internal clock cycle after the frame start."
    "",
#endif
    HSP_RX_CLK8K_CFG_REQ_PHASE_FIELD_MASK,
    0,
    HSP_RX_CLK8K_CFG_REQ_PHASE_FIELD_WIDTH,
    HSP_RX_CLK8K_CFG_REQ_PHASE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_CLK8K_CFG_INCR
 ******************************************************************************/
const ru_field_rec HSP_RX_CLK8K_CFG_INCR_FIELD =
{
    "INCR",
#if RU_INCLUDE_DESC
    "Incremental_phase_change",
    "When negated, the phase lock mechanism is disabled, and the 8kHz clock changes immediately. When asserted, the clock changes incrementally.",
#endif
    HSP_RX_CLK8K_CFG_INCR_FIELD_MASK,
    0,
    HSP_RX_CLK8K_CFG_INCR_FIELD_WIDTH,
    HSP_RX_CLK8K_CFG_INCR_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_CLK8K_CFG_LOF_BEH
 ******************************************************************************/
const ru_field_rec HSP_RX_CLK8K_CFG_LOF_BEH_FIELD =
{
    "LOF_BEH",
#if RU_INCLUDE_DESC
    "LOF_behaviour",
    "When negated, clock output is active regardless of LOF state. When asserted, output clock is active only when RX is synchronized to the incoming data stream.",
#endif
    HSP_RX_CLK8K_CFG_LOF_BEH_FIELD_MASK,
    0,
    HSP_RX_CLK8K_CFG_LOF_BEH_FIELD_WIDTH,
    HSP_RX_CLK8K_CFG_LOF_BEH_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: HSP_RX_CLK8K_CFG_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_CLK8K_CFG_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_CLK8K_CFG_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_CLK8K_CFG_RESERVED0_FIELD_WIDTH,
    HSP_RX_CLK8K_CFG_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

#endif /* RU_INCLUDE_FIELD_DB */

/******************************************************************************
 * Register: HSP_RX_CLK8K_CFG
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_CLK8K_CFG_FIELDS[] =
{
    &HSP_RX_CLK8K_CFG_REQ_PHASE_FIELD,
    &HSP_RX_CLK8K_CFG_INCR_FIELD,
    &HSP_RX_CLK8K_CFG_LOF_BEH_FIELD,
    &HSP_RX_CLK8K_CFG_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_CLK8K_CFG_REG = 
{
    "CFG",
#if RU_INCLUDE_DESC
    "CONFIGURATION Register",
    "This register provides control over the 8kHz clock phase lock mechanism."
    "It enables/disables the phase lock mechanism and controls the desired phase difference between the output free-running 8kHz clock and the input frames stream."
    "",
#endif
    HSP_RX_CLK8K_CFG_REG_OFFSET,
    0,
    0,
    228,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    4,
    HSP_RX_CLK8K_CFG_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Block: HSP_RX_CLK8K
 ******************************************************************************/
static const ru_reg_rec *HSP_RX_CLK8K_REGS[] =
{
    &HSP_RX_CLK8K_CFG_REG,
};

unsigned long HSP_RX_CLK8K_ADDRS[] =
{
    0x802c00a0,
};

const ru_block_rec HSP_RX_CLK8K_BLOCK = 
{
    "HSP_RX_CLK8K",
    HSP_RX_CLK8K_ADDRS,
    1,
    1,
    HSP_RX_CLK8K_REGS
};

/* End of file HSP_RX_CLK8K.c */
