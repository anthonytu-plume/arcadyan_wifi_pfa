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
#include "NGPON_BLOCKS.h"

#if RU_INCLUDE_FIELD_DB
/******************************************************************************
 * Field: PFB_WAN10_CFG_ING_FIFO_EN
 ******************************************************************************/
const ru_field_rec PFB_WAN10_CFG_ING_FIFO_EN_FIELD =
{
    "FIFO_EN",
#if RU_INCLUDE_DESC
    "FIFO_EN",
    "channel enabled is used as qualifier for the configuration. should be set to 0 before writing any configurations."
    "set to 1 enables the channel."
    "ORed with INIT_ADDR_EN. see INIT_ADDR_EN for further description"
    "",
#endif
    PFB_WAN10_CFG_ING_FIFO_EN_FIELD_MASK,
    0,
    PFB_WAN10_CFG_ING_FIFO_EN_FIELD_WIDTH,
    PFB_WAN10_CFG_ING_FIFO_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: PFB_WAN10_CFG_ING_TO_VAL
 ******************************************************************************/
const ru_field_rec PFB_WAN10_CFG_ING_TO_VAL_FIELD =
{
    "TO_VAL",
#if RU_INCLUDE_DESC
    "TIMEOUT_VAL",
    "timeout value (power of 2)"
    "Note: value of 0x0 is used to disable timer feature"
    "",
#endif
    PFB_WAN10_CFG_ING_TO_VAL_FIELD_MASK,
    0,
    PFB_WAN10_CFG_ING_TO_VAL_FIELD_WIDTH,
    PFB_WAN10_CFG_ING_TO_VAL_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: PFB_WAN10_CFG_ING_RESERVED0
 ******************************************************************************/
const ru_field_rec PFB_WAN10_CFG_ING_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    PFB_WAN10_CFG_ING_RESERVED0_FIELD_MASK,
    0,
    PFB_WAN10_CFG_ING_RESERVED0_FIELD_WIDTH,
    PFB_WAN10_CFG_ING_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: PFB_WAN10_CFG_ING_MY_CH_ADDR
 ******************************************************************************/
const ru_field_rec PFB_WAN10_CFG_ING_MY_CH_ADDR_FIELD =
{
    "MY_CH_ADDR",
#if RU_INCLUDE_DESC
    "MY_CH_ADDR",
    "INGRESS FIFO ID",
#endif
    PFB_WAN10_CFG_ING_MY_CH_ADDR_FIELD_MASK,
    0,
    PFB_WAN10_CFG_ING_MY_CH_ADDR_FIELD_WIDTH,
    PFB_WAN10_CFG_ING_MY_CH_ADDR_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: PFB_WAN10_CFG_ING_RESERVED1
 ******************************************************************************/
const ru_field_rec PFB_WAN10_CFG_ING_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    PFB_WAN10_CFG_ING_RESERVED1_FIELD_MASK,
    0,
    PFB_WAN10_CFG_ING_RESERVED1_FIELD_WIDTH,
    PFB_WAN10_CFG_ING_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: PFB_WAN10_CFG_ING_EGR_CH_ADDR
 ******************************************************************************/
const ru_field_rec PFB_WAN10_CFG_ING_EGR_CH_ADDR_FIELD =
{
    "EGR_CH_ADDR",
#if RU_INCLUDE_DESC
    "EGR_CH_ADDR",
    "destination egress BB target address",
#endif
    PFB_WAN10_CFG_ING_EGR_CH_ADDR_FIELD_MASK,
    0,
    PFB_WAN10_CFG_ING_EGR_CH_ADDR_FIELD_WIDTH,
    PFB_WAN10_CFG_ING_EGR_CH_ADDR_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: PFB_WAN10_CFG_ING_RESERVED2
 ******************************************************************************/
const ru_field_rec PFB_WAN10_CFG_ING_RESERVED2_FIELD =
{
    "RESERVED2",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    PFB_WAN10_CFG_ING_RESERVED2_FIELD_MASK,
    0,
    PFB_WAN10_CFG_ING_RESERVED2_FIELD_WIDTH,
    PFB_WAN10_CFG_ING_RESERVED2_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: PFB_WAN10_CFG_ING_EGR_BB_ID
 ******************************************************************************/
const ru_field_rec PFB_WAN10_CFG_ING_EGR_BB_ID_FIELD =
{
    "EGR_BB_ID",
#if RU_INCLUDE_DESC
    "EGR_BB_ID",
    "destination PFB BB ID",
#endif
    PFB_WAN10_CFG_ING_EGR_BB_ID_FIELD_MASK,
    0,
    PFB_WAN10_CFG_ING_EGR_BB_ID_FIELD_WIDTH,
    PFB_WAN10_CFG_ING_EGR_BB_ID_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: PFB_WAN10_CFG_ING_WRR_VAL
 ******************************************************************************/
const ru_field_rec PFB_WAN10_CFG_ING_WRR_VAL_FIELD =
{
    "WRR_VAL",
#if RU_INCLUDE_DESC
    "WRR_VAL",
    "if arb_scheme == 0x0 then the arbitration is done according the value here.",
#endif
    PFB_WAN10_CFG_ING_WRR_VAL_FIELD_MASK,
    0,
    PFB_WAN10_CFG_ING_WRR_VAL_FIELD_WIDTH,
    PFB_WAN10_CFG_ING_WRR_VAL_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: PFB_WAN10_CFG_ING_INIT_ADDR_EN
 ******************************************************************************/
const ru_field_rec PFB_WAN10_CFG_ING_INIT_ADDR_EN_FIELD =
{
    "INIT_ADDR_EN",
#if RU_INCLUDE_DESC
    "INIT_ADDR_EN",
    "Enable initialization according to incoming credit messages from egress side."
    "if set to 0, then channel parameters are taken from MY_TARGET_ADDR, DEST_TARGET_ADDR, TRGT_BB_ID and WIDTH_IF (new in Lotus PFB)"
    "if set to 1, then the values of the above are dismissed. Configured by egress"
    "FIFO_EN is ORed with INIT_ADDR_EN. if set to 1 then FIFO_EN is set too."
    "if any configuration of ingress FIFO should be modified then set INIT_ADDR_EN and FIFO_EN to 0 before config."
    "When config is done set on consecutive write FIFO_EN =1 and INIT_ADDR_EN = 0/1"
    ""
    "if ING_INIT_ADDR_EN is set 1,  two following fields are hardwiried:"
    "1) cfg_egr_my_target_addr is set to channel index"
    "2) cfg_ing_my_target_addr is set to channel index"
    ""
    "and three other following fields are updated via CREDIT message from egress to ingress:"
    "3) cfg_ing_trgt_bb_id = target BB_ID programmmed by EGR"
    "4) cr_pfb_ing_cr_if_width = client width  programmed by EGR"
    "5)  cfg_ing_dest_target_addr = egress FIFO ID programmed by EGR",
#endif
    PFB_WAN10_CFG_ING_INIT_ADDR_EN_FIELD_MASK,
    0,
    PFB_WAN10_CFG_ING_INIT_ADDR_EN_FIELD_WIDTH,
    PFB_WAN10_CFG_ING_INIT_ADDR_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: PFB_WAN10_CFG_ING_IF_WIDTH
 ******************************************************************************/
const ru_field_rec PFB_WAN10_CFG_ING_IF_WIDTH_FIELD =
{
    "IF_WIDTH",
#if RU_INCLUDE_DESC
    "IF_WIDTH",
    "Enable different interface widths on ingress client side. Options:"
    "0x0: 32 bit"
    "0x1: 128 bit"
    "0x2: 256 bit"
    "",
#endif
    PFB_WAN10_CFG_ING_IF_WIDTH_FIELD_MASK,
    0,
    PFB_WAN10_CFG_ING_IF_WIDTH_FIELD_WIDTH,
    PFB_WAN10_CFG_ING_IF_WIDTH_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: PFB_WAN10_CFG_ING_EOP_EN
 ******************************************************************************/
const ru_field_rec PFB_WAN10_CFG_ING_EOP_EN_FIELD =
{
    "EOP_EN",
#if RU_INCLUDE_DESC
    "EOP_EN",
    "Enable EOP detection in ingress channel"
    "",
#endif
    PFB_WAN10_CFG_ING_EOP_EN_FIELD_MASK,
    0,
    PFB_WAN10_CFG_ING_EOP_EN_FIELD_WIDTH,
    PFB_WAN10_CFG_ING_EOP_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: PFB_WAN10_CFG_ING_ISO_INPUT
 ******************************************************************************/
const ru_field_rec PFB_WAN10_CFG_ING_ISO_INPUT_FIELD =
{
    "ISO_INPUT",
#if RU_INCLUDE_DESC
    "ISO_INPUT",
    "Isolate (=ignore) client input (in case of ingress channel: ignore push input signal)",
#endif
    PFB_WAN10_CFG_ING_ISO_INPUT_FIELD_MASK,
    0,
    PFB_WAN10_CFG_ING_ISO_INPUT_FIELD_WIDTH,
    PFB_WAN10_CFG_ING_ISO_INPUT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: PFB_WAN10_CFG_EGR_FIFO_EN
 ******************************************************************************/
const ru_field_rec PFB_WAN10_CFG_EGR_FIFO_EN_FIELD =
{
    "FIFO_EN",
#if RU_INCLUDE_DESC
    "FIFO_EN",
    "fifo enable",
#endif
    PFB_WAN10_CFG_EGR_FIFO_EN_FIELD_MASK,
    0,
    PFB_WAN10_CFG_EGR_FIFO_EN_FIELD_WIDTH,
    PFB_WAN10_CFG_EGR_FIFO_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: PFB_WAN10_CFG_EGR_CR_REP_GRAN
 ******************************************************************************/
const ru_field_rec PFB_WAN10_CFG_EGR_CR_REP_GRAN_FIELD =
{
    "CR_REP_GRAN",
#if RU_INCLUDE_DESC
    "CR_REP_GRANULARITY",
    "credits reply granularity 8B granulariy (power of 2)",
#endif
    PFB_WAN10_CFG_EGR_CR_REP_GRAN_FIELD_MASK,
    0,
    PFB_WAN10_CFG_EGR_CR_REP_GRAN_FIELD_WIDTH,
    PFB_WAN10_CFG_EGR_CR_REP_GRAN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: PFB_WAN10_CFG_EGR_RESERVED0
 ******************************************************************************/
const ru_field_rec PFB_WAN10_CFG_EGR_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    PFB_WAN10_CFG_EGR_RESERVED0_FIELD_MASK,
    0,
    PFB_WAN10_CFG_EGR_RESERVED0_FIELD_WIDTH,
    PFB_WAN10_CFG_EGR_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: PFB_WAN10_CFG_EGR_MY_CH_ADDR
 ******************************************************************************/
const ru_field_rec PFB_WAN10_CFG_EGR_MY_CH_ADDR_FIELD =
{
    "MY_CH_ADDR",
#if RU_INCLUDE_DESC
    "MY_CH_ADDR",
    "egress BB target address",
#endif
    PFB_WAN10_CFG_EGR_MY_CH_ADDR_FIELD_MASK,
    0,
    PFB_WAN10_CFG_EGR_MY_CH_ADDR_FIELD_WIDTH,
    PFB_WAN10_CFG_EGR_MY_CH_ADDR_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: PFB_WAN10_CFG_EGR_RESERVED1
 ******************************************************************************/
const ru_field_rec PFB_WAN10_CFG_EGR_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    PFB_WAN10_CFG_EGR_RESERVED1_FIELD_MASK,
    0,
    PFB_WAN10_CFG_EGR_RESERVED1_FIELD_WIDTH,
    PFB_WAN10_CFG_EGR_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: PFB_WAN10_CFG_EGR_ING_CH_ADDR
 ******************************************************************************/
const ru_field_rec PFB_WAN10_CFG_EGR_ING_CH_ADDR_FIELD =
{
    "ING_CH_ADDR",
#if RU_INCLUDE_DESC
    "ING_CH_ADDR",
    "source ingress BB target address",
#endif
    PFB_WAN10_CFG_EGR_ING_CH_ADDR_FIELD_MASK,
    0,
    PFB_WAN10_CFG_EGR_ING_CH_ADDR_FIELD_WIDTH,
    PFB_WAN10_CFG_EGR_ING_CH_ADDR_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: PFB_WAN10_CFG_EGR_RESERVED2
 ******************************************************************************/
const ru_field_rec PFB_WAN10_CFG_EGR_RESERVED2_FIELD =
{
    "RESERVED2",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    PFB_WAN10_CFG_EGR_RESERVED2_FIELD_MASK,
    0,
    PFB_WAN10_CFG_EGR_RESERVED2_FIELD_WIDTH,
    PFB_WAN10_CFG_EGR_RESERVED2_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: PFB_WAN10_CFG_EGR_INIT_CR
 ******************************************************************************/
const ru_field_rec PFB_WAN10_CFG_EGR_INIT_CR_FIELD =
{
    "INIT_CR",
#if RU_INCLUDE_DESC
    "INIT_CR",
    "init credits override 8B granulariy (power of 2). if 0 (default), then the initial credits are derived from FIFO depth:"
    "init_credits_to_ingress = FIFO_size_in_bytes/8B",
#endif
    PFB_WAN10_CFG_EGR_INIT_CR_FIELD_MASK,
    0,
    PFB_WAN10_CFG_EGR_INIT_CR_FIELD_WIDTH,
    PFB_WAN10_CFG_EGR_INIT_CR_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: PFB_WAN10_CFG_EGR_ING_BB_ID
 ******************************************************************************/
const ru_field_rec PFB_WAN10_CFG_EGR_ING_BB_ID_FIELD =
{
    "ING_BB_ID",
#if RU_INCLUDE_DESC
    "ING_BB_ID",
    "source PFB BB ID",
#endif
    PFB_WAN10_CFG_EGR_ING_BB_ID_FIELD_MASK,
    0,
    PFB_WAN10_CFG_EGR_ING_BB_ID_FIELD_WIDTH,
    PFB_WAN10_CFG_EGR_ING_BB_ID_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: PFB_WAN10_CFG_EGR_INIT_ADDR_EN
 ******************************************************************************/
const ru_field_rec PFB_WAN10_CFG_EGR_INIT_ADDR_EN_FIELD =
{
    "INIT_ADDR_EN",
#if RU_INCLUDE_DESC
    "INIT_ADDR_EN",
    "if set to 1, then my_target_addr is hardwired to egress fifo sequential value: [0..7]"
    ""
    "if set to 0, then my_target_addr is set according to my_target_addr reg value",
#endif
    PFB_WAN10_CFG_EGR_INIT_ADDR_EN_FIELD_MASK,
    0,
    PFB_WAN10_CFG_EGR_INIT_ADDR_EN_FIELD_WIDTH,
    PFB_WAN10_CFG_EGR_INIT_ADDR_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: PFB_WAN10_CFG_EGR_IF_WIDTH
 ******************************************************************************/
const ru_field_rec PFB_WAN10_CFG_EGR_IF_WIDTH_FIELD =
{
    "IF_WIDTH",
#if RU_INCLUDE_DESC
    "IF_WIDTH",
    "Enable different interface widths on egress client side. Options:"
    "0x0: 32 bit"
    "0x1: 128 bit"
    "0x2: 256 bit",
#endif
    PFB_WAN10_CFG_EGR_IF_WIDTH_FIELD_MASK,
    0,
    PFB_WAN10_CFG_EGR_IF_WIDTH_FIELD_WIDTH,
    PFB_WAN10_CFG_EGR_IF_WIDTH_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: PFB_WAN10_CFG_EGR_FLUSH_EN
 ******************************************************************************/
const ru_field_rec PFB_WAN10_CFG_EGR_FLUSH_EN_FIELD =
{
    "FLUSH_EN",
#if RU_INCLUDE_DESC
    "FLUSH_EN",
    "Flush egress FIFO (the assertion of this bit will cause Egress PFB channel to empty its FIFO, while the emptied data will be not pushed to egress client side)",
#endif
    PFB_WAN10_CFG_EGR_FLUSH_EN_FIELD_MASK,
    0,
    PFB_WAN10_CFG_EGR_FLUSH_EN_FIELD_WIDTH,
    PFB_WAN10_CFG_EGR_FLUSH_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: PFB_WAN10_CFG_EGR_ISO_INPUT
 ******************************************************************************/
const ru_field_rec PFB_WAN10_CFG_EGR_ISO_INPUT_FIELD =
{
    "ISO_INPUT",
#if RU_INCLUDE_DESC
    "ISO_INPUT",
    "Isolate (=ignore) client input (in case of egress channel: ignore pop input signal)",
#endif
    PFB_WAN10_CFG_EGR_ISO_INPUT_FIELD_MASK,
    0,
    PFB_WAN10_CFG_EGR_ISO_INPUT_FIELD_WIDTH,
    PFB_WAN10_CFG_EGR_ISO_INPUT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: PFB_WAN10_CFG_GBL_ARB_SCHEME
 ******************************************************************************/
const ru_field_rec PFB_WAN10_CFG_GBL_ARB_SCHEME_FIELD =
{
    "ARB_SCHEME",
#if RU_INCLUDE_DESC
    "ARB_SCHEME",
    "Configure the arbitration scheme:"
    "0. (Weighted) Round robin (default)"
    "1. Strict priority. FIFO with the lower interface number gets the highest priority"
    "",
#endif
    PFB_WAN10_CFG_GBL_ARB_SCHEME_FIELD_MASK,
    0,
    PFB_WAN10_CFG_GBL_ARB_SCHEME_FIELD_WIDTH,
    PFB_WAN10_CFG_GBL_ARB_SCHEME_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: PFB_WAN10_CFG_GBL_ROUTE_ADDR_OVERWR_EN
 ******************************************************************************/
const ru_field_rec PFB_WAN10_CFG_GBL_ROUTE_ADDR_OVERWR_EN_FIELD =
{
    "ROUTE_ADDR_OVERWR_EN",
#if RU_INCLUDE_DESC
    "ROUTE_ADDR_OVERWR_EN",
    "Enable of override of PFB BB256 route address for any outcoming transaction (data/credit/pwire) from PFB unit on broadbus. In case , the route addr will applied constantly from ROUTE_ADDR_OVERWR_VAL",
#endif
    PFB_WAN10_CFG_GBL_ROUTE_ADDR_OVERWR_EN_FIELD_MASK,
    0,
    PFB_WAN10_CFG_GBL_ROUTE_ADDR_OVERWR_EN_FIELD_WIDTH,
    PFB_WAN10_CFG_GBL_ROUTE_ADDR_OVERWR_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: PFB_WAN10_CFG_GBL_RESERVED0
 ******************************************************************************/
const ru_field_rec PFB_WAN10_CFG_GBL_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    PFB_WAN10_CFG_GBL_RESERVED0_FIELD_MASK,
    0,
    PFB_WAN10_CFG_GBL_RESERVED0_FIELD_WIDTH,
    PFB_WAN10_CFG_GBL_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: PFB_WAN10_CFG_GBL_SRC_BB_ID
 ******************************************************************************/
const ru_field_rec PFB_WAN10_CFG_GBL_SRC_BB_ID_FIELD =
{
    "SRC_BB_ID",
#if RU_INCLUDE_DESC
    "SRC_BB_ID",
    "Configure source BB_ID of pfb_top, which can be used alternately (upon overiide_en) to wired input of BB_ID"
    "",
#endif
    PFB_WAN10_CFG_GBL_SRC_BB_ID_FIELD_MASK,
    0,
    PFB_WAN10_CFG_GBL_SRC_BB_ID_FIELD_WIDTH,
    PFB_WAN10_CFG_GBL_SRC_BB_ID_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: PFB_WAN10_CFG_GBL_SRC_BB_ID_OVR_EN
 ******************************************************************************/
const ru_field_rec PFB_WAN10_CFG_GBL_SRC_BB_ID_OVR_EN_FIELD =
{
    "SRC_BB_ID_OVR_EN",
#if RU_INCLUDE_DESC
    "SRC_BB_ID_OVR_EN",
    "Enable of override of source BB_ID of pfb_top, which can be used alternately to wired input of BB_ID"
    "",
#endif
    PFB_WAN10_CFG_GBL_SRC_BB_ID_OVR_EN_FIELD_MASK,
    0,
    PFB_WAN10_CFG_GBL_SRC_BB_ID_OVR_EN_FIELD_WIDTH,
    PFB_WAN10_CFG_GBL_SRC_BB_ID_OVR_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: PFB_WAN10_CFG_GBL_FLUSH_PACE_TIMEOUT
 ******************************************************************************/
const ru_field_rec PFB_WAN10_CFG_GBL_FLUSH_PACE_TIMEOUT_FIELD =
{
    "FLUSH_PACE_TIMEOUT",
#if RU_INCLUDE_DESC
    "FLUSH_PACE_TIMEOUT",
    "timeout value in power of 2 (in clock cycles) that used for pace pop during egress flush"
    ""
    "Note: value of 0x0 is used to disable timer feature"
    "",
#endif
    PFB_WAN10_CFG_GBL_FLUSH_PACE_TIMEOUT_FIELD_MASK,
    0,
    PFB_WAN10_CFG_GBL_FLUSH_PACE_TIMEOUT_FIELD_WIDTH,
    PFB_WAN10_CFG_GBL_FLUSH_PACE_TIMEOUT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: PFB_WAN10_CFG_GBL_ROUTE_ADDR_OVERWR_VAL
 ******************************************************************************/
const ru_field_rec PFB_WAN10_CFG_GBL_ROUTE_ADDR_OVERWR_VAL_FIELD =
{
    "ROUTE_ADDR_OVERWR_VAL",
#if RU_INCLUDE_DESC
    "ROUTE_ADDR_OVERWR_VAL",
    "If Enabled of override of PFB BB256 route address for any outcoming transaction (data/credit/pwire) from PFB unit on broadbus. In case , the route addr will applied constantly from this ROUTE_ADDR_OVERWR_VAL[15:0]. Note that formal PFB BB addr is 17-bit, but practically only 15bit are in use , so 16bit config are enough",
#endif
    PFB_WAN10_CFG_GBL_ROUTE_ADDR_OVERWR_VAL_FIELD_MASK,
    0,
    PFB_WAN10_CFG_GBL_ROUTE_ADDR_OVERWR_VAL_FIELD_WIDTH,
    PFB_WAN10_CFG_GBL_ROUTE_ADDR_OVERWR_VAL_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: PFB_WAN10_CFG_ING_PWIRE_MASK
 ******************************************************************************/
const ru_field_rec PFB_WAN10_CFG_ING_PWIRE_MASK_FIELD =
{
    "MASK",
#if RU_INCLUDE_DESC
    "ING_MASK",
    "Config = Number of bits of mask that will be applied on Pseudo-Wire 16-bits input bus."
    "Note that Mask config bit applies on the nibble of value be masked , i.e.:"
    "if desirable pseudo-wire width is 12 bits (need mask only 4 MSBits), mask config field should be =0x7",
#endif
    PFB_WAN10_CFG_ING_PWIRE_MASK_FIELD_MASK,
    0,
    PFB_WAN10_CFG_ING_PWIRE_MASK_FIELD_WIDTH,
    PFB_WAN10_CFG_ING_PWIRE_MASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: PFB_WAN10_CFG_ING_PWIRE_TO_VAL
 ******************************************************************************/
const ru_field_rec PFB_WAN10_CFG_ING_PWIRE_TO_VAL_FIELD =
{
    "TO_VAL",
#if RU_INCLUDE_DESC
    "TIMEOUT_VAL",
    "timeout value (power of 2)",
#endif
    PFB_WAN10_CFG_ING_PWIRE_TO_VAL_FIELD_MASK,
    0,
    PFB_WAN10_CFG_ING_PWIRE_TO_VAL_FIELD_WIDTH,
    PFB_WAN10_CFG_ING_PWIRE_TO_VAL_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: PFB_WAN10_CFG_ING_PWIRE_ING_SPARE_CFG
 ******************************************************************************/
const ru_field_rec PFB_WAN10_CFG_ING_PWIRE_ING_SPARE_CFG_FIELD =
{
    "ING_SPARE_CFG",
#if RU_INCLUDE_DESC
    "ING_SPARE_CFG",
    "spare config",
#endif
    PFB_WAN10_CFG_ING_PWIRE_ING_SPARE_CFG_FIELD_MASK,
    0,
    PFB_WAN10_CFG_ING_PWIRE_ING_SPARE_CFG_FIELD_WIDTH,
    PFB_WAN10_CFG_ING_PWIRE_ING_SPARE_CFG_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: PFB_WAN10_CFG_ING_PWIRE_PWIRE_VAL
 ******************************************************************************/
const ru_field_rec PFB_WAN10_CFG_ING_PWIRE_PWIRE_VAL_FIELD =
{
    "PWIRE_VAL",
#if RU_INCLUDE_DESC
    "ING_PSWIRE_VAL",
    "The last captured pseudo-wire on ingress channel after pseudo-wire timer expired its counting (since the last change).",
#endif
    PFB_WAN10_CFG_ING_PWIRE_PWIRE_VAL_FIELD_MASK,
    0,
    PFB_WAN10_CFG_ING_PWIRE_PWIRE_VAL_FIELD_WIDTH,
    PFB_WAN10_CFG_ING_PWIRE_PWIRE_VAL_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: PFB_WAN10_CFG_EGR_PWIRE_MASK
 ******************************************************************************/
const ru_field_rec PFB_WAN10_CFG_EGR_PWIRE_MASK_FIELD =
{
    "MASK",
#if RU_INCLUDE_DESC
    "EGR_MASK",
    "Config = Number of bits of mask that will be applied on Pseudo-Wire 16-bits input bus."
    "Note that Mask config bit applies on the nibble of value be masked , i.e.:"
    "if desirable pseudo-wire width is 12 bits (need mask only 4 MSBits), mask config field should be =0x7",
#endif
    PFB_WAN10_CFG_EGR_PWIRE_MASK_FIELD_MASK,
    0,
    PFB_WAN10_CFG_EGR_PWIRE_MASK_FIELD_WIDTH,
    PFB_WAN10_CFG_EGR_PWIRE_MASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: PFB_WAN10_CFG_EGR_PWIRE_TO_VAL
 ******************************************************************************/
const ru_field_rec PFB_WAN10_CFG_EGR_PWIRE_TO_VAL_FIELD =
{
    "TO_VAL",
#if RU_INCLUDE_DESC
    "TIMEOUT_VAL",
    "timeout value (power of 2)",
#endif
    PFB_WAN10_CFG_EGR_PWIRE_TO_VAL_FIELD_MASK,
    0,
    PFB_WAN10_CFG_EGR_PWIRE_TO_VAL_FIELD_WIDTH,
    PFB_WAN10_CFG_EGR_PWIRE_TO_VAL_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: PFB_WAN10_CFG_EGR_PWIRE_EGR_SPARE_CFG
 ******************************************************************************/
const ru_field_rec PFB_WAN10_CFG_EGR_PWIRE_EGR_SPARE_CFG_FIELD =
{
    "EGR_SPARE_CFG",
#if RU_INCLUDE_DESC
    "EGR_SPARE_CFG",
    "EGR_SPARE_CFG",
#endif
    PFB_WAN10_CFG_EGR_PWIRE_EGR_SPARE_CFG_FIELD_MASK,
    0,
    PFB_WAN10_CFG_EGR_PWIRE_EGR_SPARE_CFG_FIELD_WIDTH,
    PFB_WAN10_CFG_EGR_PWIRE_EGR_SPARE_CFG_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: PFB_WAN10_CFG_EGR_PWIRE_PWIRE_VAL
 ******************************************************************************/
const ru_field_rec PFB_WAN10_CFG_EGR_PWIRE_PWIRE_VAL_FIELD =
{
    "PWIRE_VAL",
#if RU_INCLUDE_DESC
    "EGR_PWIRE_VAL",
    "The last captured pseudo-wire on egress channel after pseudo-wire timer expired its counting (since the last change).",
#endif
    PFB_WAN10_CFG_EGR_PWIRE_PWIRE_VAL_FIELD_MASK,
    0,
    PFB_WAN10_CFG_EGR_PWIRE_PWIRE_VAL_FIELD_WIDTH,
    PFB_WAN10_CFG_EGR_PWIRE_PWIRE_VAL_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: PFB_WAN10_CFG_ING_EOP_MASK_MASK
 ******************************************************************************/
const ru_field_rec PFB_WAN10_CFG_ING_EOP_MASK_MASK_FIELD =
{
    "MASK",
#if RU_INCLUDE_DESC
    "EOP_MASK",
    "EOP_mask 16-bit (all ones and all zeros) , example: 11'''h0, 5'''b11111"
    "",
#endif
    PFB_WAN10_CFG_ING_EOP_MASK_MASK_FIELD_MASK,
    0,
    PFB_WAN10_CFG_ING_EOP_MASK_MASK_FIELD_WIDTH,
    PFB_WAN10_CFG_ING_EOP_MASK_MASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: PFB_WAN10_CFG_ING_EOP_MASK_EOP_MSB_MASK
 ******************************************************************************/
const ru_field_rec PFB_WAN10_CFG_ING_EOP_MASK_EOP_MSB_MASK_FIELD =
{
    "EOP_MSB_MASK",
#if RU_INCLUDE_DESC
    "EOP_MSB_MASK",
    "EOP_MSB mask (16-bit) , example:  11'''h0, 1'''b1, 4'''b0"
    "",
#endif
    PFB_WAN10_CFG_ING_EOP_MASK_EOP_MSB_MASK_FIELD_MASK,
    0,
    PFB_WAN10_CFG_ING_EOP_MASK_EOP_MSB_MASK_FIELD_WIDTH,
    PFB_WAN10_CFG_ING_EOP_MASK_EOP_MSB_MASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

#endif /* RU_INCLUDE_FIELD_DB */

/******************************************************************************
 * Register: PFB_WAN10_CFG_ING
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PFB_WAN10_CFG_ING_FIELDS[] =
{
    &PFB_WAN10_CFG_ING_FIFO_EN_FIELD,
    &PFB_WAN10_CFG_ING_TO_VAL_FIELD,
    &PFB_WAN10_CFG_ING_RESERVED0_FIELD,
    &PFB_WAN10_CFG_ING_MY_CH_ADDR_FIELD,
    &PFB_WAN10_CFG_ING_RESERVED1_FIELD,
    &PFB_WAN10_CFG_ING_EGR_CH_ADDR_FIELD,
    &PFB_WAN10_CFG_ING_RESERVED2_FIELD,
    &PFB_WAN10_CFG_ING_EGR_BB_ID_FIELD,
    &PFB_WAN10_CFG_ING_WRR_VAL_FIELD,
    &PFB_WAN10_CFG_ING_INIT_ADDR_EN_FIELD,
    &PFB_WAN10_CFG_ING_IF_WIDTH_FIELD,
    &PFB_WAN10_CFG_ING_EOP_EN_FIELD,
    &PFB_WAN10_CFG_ING_ISO_INPUT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec PFB_WAN10_CFG_ING_REG = 
{
    "ING",
#if RU_INCLUDE_DESC
    "INGRESS %i Register",
    "ingress FIFO cfg/ctrl",
#endif
    PFB_WAN10_CFG_ING_REG_OFFSET,
    PFB_WAN10_CFG_ING_REG_RAM_CNT,
    4,
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    13,
    PFB_WAN10_CFG_ING_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: PFB_WAN10_CFG_EGR
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PFB_WAN10_CFG_EGR_FIELDS[] =
{
    &PFB_WAN10_CFG_EGR_FIFO_EN_FIELD,
    &PFB_WAN10_CFG_EGR_CR_REP_GRAN_FIELD,
    &PFB_WAN10_CFG_EGR_RESERVED0_FIELD,
    &PFB_WAN10_CFG_EGR_MY_CH_ADDR_FIELD,
    &PFB_WAN10_CFG_EGR_RESERVED1_FIELD,
    &PFB_WAN10_CFG_EGR_ING_CH_ADDR_FIELD,
    &PFB_WAN10_CFG_EGR_RESERVED2_FIELD,
    &PFB_WAN10_CFG_EGR_INIT_CR_FIELD,
    &PFB_WAN10_CFG_EGR_ING_BB_ID_FIELD,
    &PFB_WAN10_CFG_EGR_INIT_ADDR_EN_FIELD,
    &PFB_WAN10_CFG_EGR_IF_WIDTH_FIELD,
    &PFB_WAN10_CFG_EGR_FLUSH_EN_FIELD,
    &PFB_WAN10_CFG_EGR_ISO_INPUT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec PFB_WAN10_CFG_EGR_REG = 
{
    "EGR",
#if RU_INCLUDE_DESC
    "EGRESS %i Register",
    "egress FIFO cfg/ctrl",
#endif
    PFB_WAN10_CFG_EGR_REG_OFFSET,
    PFB_WAN10_CFG_EGR_REG_RAM_CNT,
    4,
    1,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    13,
    PFB_WAN10_CFG_EGR_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: PFB_WAN10_CFG_GBL
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PFB_WAN10_CFG_GBL_FIELDS[] =
{
    &PFB_WAN10_CFG_GBL_ARB_SCHEME_FIELD,
    &PFB_WAN10_CFG_GBL_ROUTE_ADDR_OVERWR_EN_FIELD,
    &PFB_WAN10_CFG_GBL_RESERVED0_FIELD,
    &PFB_WAN10_CFG_GBL_SRC_BB_ID_FIELD,
    &PFB_WAN10_CFG_GBL_SRC_BB_ID_OVR_EN_FIELD,
    &PFB_WAN10_CFG_GBL_FLUSH_PACE_TIMEOUT_FIELD,
    &PFB_WAN10_CFG_GBL_ROUTE_ADDR_OVERWR_VAL_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec PFB_WAN10_CFG_GBL_REG = 
{
    "GBL",
#if RU_INCLUDE_DESC
    "GLOBAL Register",
    "global config:"
    "1. arbitration",
#endif
    PFB_WAN10_CFG_GBL_REG_OFFSET,
    0,
    0,
    2,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    7,
    PFB_WAN10_CFG_GBL_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: PFB_WAN10_CFG_ING_PWIRE
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PFB_WAN10_CFG_ING_PWIRE_FIELDS[] =
{
    &PFB_WAN10_CFG_ING_PWIRE_MASK_FIELD,
    &PFB_WAN10_CFG_ING_PWIRE_TO_VAL_FIELD,
    &PFB_WAN10_CFG_ING_PWIRE_ING_SPARE_CFG_FIELD,
    &PFB_WAN10_CFG_ING_PWIRE_PWIRE_VAL_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec PFB_WAN10_CFG_ING_PWIRE_REG = 
{
    "ING_PWIRE",
#if RU_INCLUDE_DESC
    "ING_PWIRE %i Register",
    "ingress Pseudo Wire cfg/ctrl",
#endif
    PFB_WAN10_CFG_ING_PWIRE_REG_OFFSET,
    PFB_WAN10_CFG_ING_PWIRE_REG_RAM_CNT,
    4,
    3,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    4,
    PFB_WAN10_CFG_ING_PWIRE_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: PFB_WAN10_CFG_EGR_PWIRE
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PFB_WAN10_CFG_EGR_PWIRE_FIELDS[] =
{
    &PFB_WAN10_CFG_EGR_PWIRE_MASK_FIELD,
    &PFB_WAN10_CFG_EGR_PWIRE_TO_VAL_FIELD,
    &PFB_WAN10_CFG_EGR_PWIRE_EGR_SPARE_CFG_FIELD,
    &PFB_WAN10_CFG_EGR_PWIRE_PWIRE_VAL_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec PFB_WAN10_CFG_EGR_PWIRE_REG = 
{
    "EGR_PWIRE",
#if RU_INCLUDE_DESC
    "EGR_PWIRE %i Register",
    "egress Pseudo Wire cfg/ctrl",
#endif
    PFB_WAN10_CFG_EGR_PWIRE_REG_OFFSET,
    PFB_WAN10_CFG_EGR_PWIRE_REG_RAM_CNT,
    4,
    4,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    4,
    PFB_WAN10_CFG_EGR_PWIRE_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: PFB_WAN10_CFG_ING_EOP_MASK
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PFB_WAN10_CFG_ING_EOP_MASK_FIELDS[] =
{
    &PFB_WAN10_CFG_ING_EOP_MASK_MASK_FIELD,
    &PFB_WAN10_CFG_ING_EOP_MASK_EOP_MSB_MASK_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec PFB_WAN10_CFG_ING_EOP_MASK_REG = 
{
    "ING_EOP_MASK",
#if RU_INCLUDE_DESC
    "ING_EOP_MASK %i Register",
    "ingress EOP mask set",
#endif
    PFB_WAN10_CFG_ING_EOP_MASK_REG_OFFSET,
    PFB_WAN10_CFG_ING_EOP_MASK_REG_RAM_CNT,
    4,
    5,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    PFB_WAN10_CFG_ING_EOP_MASK_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Block: PFB_WAN10_CFG
 ******************************************************************************/
static const ru_reg_rec *PFB_WAN10_CFG_REGS[] =
{
    &PFB_WAN10_CFG_ING_REG,
    &PFB_WAN10_CFG_EGR_REG,
    &PFB_WAN10_CFG_GBL_REG,
    &PFB_WAN10_CFG_ING_PWIRE_REG,
    &PFB_WAN10_CFG_EGR_PWIRE_REG,
    &PFB_WAN10_CFG_ING_EOP_MASK_REG,
};

unsigned long PFB_WAN10_CFG_ADDRS[] =
{
    0x80120000,
};

const ru_block_rec PFB_WAN10_CFG_BLOCK = 
{
    "PFB_WAN10_CFG",
    PFB_WAN10_CFG_ADDRS,
    1,
    6,
    PFB_WAN10_CFG_REGS
};

/* End of file PFB_WAN10_CFG.c */
