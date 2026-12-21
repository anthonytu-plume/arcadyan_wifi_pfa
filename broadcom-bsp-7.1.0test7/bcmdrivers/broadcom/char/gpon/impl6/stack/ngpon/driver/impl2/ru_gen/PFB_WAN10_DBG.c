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
 * Field: PFB_WAN10_DBG_FIFO_STATUS_ING_FULL
 ******************************************************************************/
const ru_field_rec PFB_WAN10_DBG_FIFO_STATUS_ING_FULL_FIELD =
{
    "ING_FULL",
#if RU_INCLUDE_DESC
    "ING_FULL",
    "ingress FIFO full status",
#endif
    PFB_WAN10_DBG_FIFO_STATUS_ING_FULL_FIELD_MASK,
    0,
    PFB_WAN10_DBG_FIFO_STATUS_ING_FULL_FIELD_WIDTH,
    PFB_WAN10_DBG_FIFO_STATUS_ING_FULL_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: PFB_WAN10_DBG_FIFO_STATUS_ING_EMPTY
 ******************************************************************************/
const ru_field_rec PFB_WAN10_DBG_FIFO_STATUS_ING_EMPTY_FIELD =
{
    "ING_EMPTY",
#if RU_INCLUDE_DESC
    "ING_EMPTY",
    "ingress FIFO empty status",
#endif
    PFB_WAN10_DBG_FIFO_STATUS_ING_EMPTY_FIELD_MASK,
    0,
    PFB_WAN10_DBG_FIFO_STATUS_ING_EMPTY_FIELD_WIDTH,
    PFB_WAN10_DBG_FIFO_STATUS_ING_EMPTY_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: PFB_WAN10_DBG_FIFO_STATUS_EGR_FULL
 ******************************************************************************/
const ru_field_rec PFB_WAN10_DBG_FIFO_STATUS_EGR_FULL_FIELD =
{
    "EGR_FULL",
#if RU_INCLUDE_DESC
    "EGR_FULL",
    "egress FIFO full status",
#endif
    PFB_WAN10_DBG_FIFO_STATUS_EGR_FULL_FIELD_MASK,
    0,
    PFB_WAN10_DBG_FIFO_STATUS_EGR_FULL_FIELD_WIDTH,
    PFB_WAN10_DBG_FIFO_STATUS_EGR_FULL_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: PFB_WAN10_DBG_FIFO_STATUS_EGR_EMPTY
 ******************************************************************************/
const ru_field_rec PFB_WAN10_DBG_FIFO_STATUS_EGR_EMPTY_FIELD =
{
    "EGR_EMPTY",
#if RU_INCLUDE_DESC
    "EGR_EMPTY",
    "egress FIFO empty status",
#endif
    PFB_WAN10_DBG_FIFO_STATUS_EGR_EMPTY_FIELD_MASK,
    0,
    PFB_WAN10_DBG_FIFO_STATUS_EGR_EMPTY_FIELD_WIDTH,
    PFB_WAN10_DBG_FIFO_STATUS_EGR_EMPTY_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: PFB_WAN10_DBG_INGRESS_USED_WORDS_USED_WORDS
 ******************************************************************************/
const ru_field_rec PFB_WAN10_DBG_INGRESS_USED_WORDS_USED_WORDS_FIELD =
{
    "USED_WORDS",
#if RU_INCLUDE_DESC
    "USED_WORDS",
    "USED_WORDS",
#endif
    PFB_WAN10_DBG_INGRESS_USED_WORDS_USED_WORDS_FIELD_MASK,
    0,
    PFB_WAN10_DBG_INGRESS_USED_WORDS_USED_WORDS_FIELD_WIDTH,
    PFB_WAN10_DBG_INGRESS_USED_WORDS_USED_WORDS_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: PFB_WAN10_DBG_EGRESS_USED_WORDS_USED_WORDS
 ******************************************************************************/
const ru_field_rec PFB_WAN10_DBG_EGRESS_USED_WORDS_USED_WORDS_FIELD =
{
    "USED_WORDS",
#if RU_INCLUDE_DESC
    "USED_WORDS",
    "USED_WORDS",
#endif
    PFB_WAN10_DBG_EGRESS_USED_WORDS_USED_WORDS_FIELD_MASK,
    0,
    PFB_WAN10_DBG_EGRESS_USED_WORDS_USED_WORDS_FIELD_WIDTH,
    PFB_WAN10_DBG_EGRESS_USED_WORDS_USED_WORDS_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: PFB_WAN10_DBG_INGRESS_BB_MSG_TRANS_BB_MSG_TRANS
 ******************************************************************************/
const ru_field_rec PFB_WAN10_DBG_INGRESS_BB_MSG_TRANS_BB_MSG_TRANS_FIELD =
{
    "BB_MSG_TRANS",
#if RU_INCLUDE_DESC
    "BB_MSG_TRANS",
    "BB_MSG_TRANS",
#endif
    PFB_WAN10_DBG_INGRESS_BB_MSG_TRANS_BB_MSG_TRANS_FIELD_MASK,
    0,
    PFB_WAN10_DBG_INGRESS_BB_MSG_TRANS_BB_MSG_TRANS_FIELD_WIDTH,
    PFB_WAN10_DBG_INGRESS_BB_MSG_TRANS_BB_MSG_TRANS_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: PFB_WAN10_DBG_EGRESS_BB_MSG_TRANS_BB_MSG_TRANS
 ******************************************************************************/
const ru_field_rec PFB_WAN10_DBG_EGRESS_BB_MSG_TRANS_BB_MSG_TRANS_FIELD =
{
    "BB_MSG_TRANS",
#if RU_INCLUDE_DESC
    "BB_MSG_TRANS",
    "BB_MSG_TRANS",
#endif
    PFB_WAN10_DBG_EGRESS_BB_MSG_TRANS_BB_MSG_TRANS_FIELD_MASK,
    0,
    PFB_WAN10_DBG_EGRESS_BB_MSG_TRANS_BB_MSG_TRANS_FIELD_WIDTH,
    PFB_WAN10_DBG_EGRESS_BB_MSG_TRANS_BB_MSG_TRANS_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: PFB_WAN10_DBG_INGRESS_CREDIT_CNT_INGRESS_CREDIT_CNT
 ******************************************************************************/
const ru_field_rec PFB_WAN10_DBG_INGRESS_CREDIT_CNT_INGRESS_CREDIT_CNT_FIELD =
{
    "INGRESS_CREDIT_CNT",
#if RU_INCLUDE_DESC
    "INGRESS_CREDIT_CNT",
    "INGRESS_CREDIT_CNT",
#endif
    PFB_WAN10_DBG_INGRESS_CREDIT_CNT_INGRESS_CREDIT_CNT_FIELD_MASK,
    0,
    PFB_WAN10_DBG_INGRESS_CREDIT_CNT_INGRESS_CREDIT_CNT_FIELD_WIDTH,
    PFB_WAN10_DBG_INGRESS_CREDIT_CNT_INGRESS_CREDIT_CNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

#endif /* RU_INCLUDE_FIELD_DB */

/******************************************************************************
 * Register: PFB_WAN10_DBG_FIFO_STATUS
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PFB_WAN10_DBG_FIFO_STATUS_FIELDS[] =
{
    &PFB_WAN10_DBG_FIFO_STATUS_ING_FULL_FIELD,
    &PFB_WAN10_DBG_FIFO_STATUS_ING_EMPTY_FIELD,
    &PFB_WAN10_DBG_FIFO_STATUS_EGR_FULL_FIELD,
    &PFB_WAN10_DBG_FIFO_STATUS_EGR_EMPTY_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec PFB_WAN10_DBG_FIFO_STATUS_REG = 
{
    "FIFO_STATUS",
#if RU_INCLUDE_DESC
    "FIFO_STATUS Register",
    "bit per full/empty ingress/egress",
#endif
    PFB_WAN10_DBG_FIFO_STATUS_REG_OFFSET,
    0,
    0,
    6,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    4,
    PFB_WAN10_DBG_FIFO_STATUS_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: PFB_WAN10_DBG_INGRESS_USED_WORDS
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PFB_WAN10_DBG_INGRESS_USED_WORDS_FIELDS[] =
{
    &PFB_WAN10_DBG_INGRESS_USED_WORDS_USED_WORDS_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec PFB_WAN10_DBG_INGRESS_USED_WORDS_REG = 
{
    "INGRESS_USED_WORDS",
#if RU_INCLUDE_DESC
    "INGRESS_USED_WORDS %i Register",
    "ingress used words. occupied entries in ingress FIFO",
#endif
    PFB_WAN10_DBG_INGRESS_USED_WORDS_REG_OFFSET,
    PFB_WAN10_DBG_INGRESS_USED_WORDS_REG_RAM_CNT,
    4,
    7,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    PFB_WAN10_DBG_INGRESS_USED_WORDS_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: PFB_WAN10_DBG_EGRESS_USED_WORDS
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PFB_WAN10_DBG_EGRESS_USED_WORDS_FIELDS[] =
{
    &PFB_WAN10_DBG_EGRESS_USED_WORDS_USED_WORDS_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec PFB_WAN10_DBG_EGRESS_USED_WORDS_REG = 
{
    "EGRESS_USED_WORDS",
#if RU_INCLUDE_DESC
    "EGRESS_USED_WORDS %i Register",
    "egress used words. occupied entries in egress FIFO",
#endif
    PFB_WAN10_DBG_EGRESS_USED_WORDS_REG_OFFSET,
    PFB_WAN10_DBG_EGRESS_USED_WORDS_REG_RAM_CNT,
    4,
    8,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    PFB_WAN10_DBG_EGRESS_USED_WORDS_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: PFB_WAN10_DBG_INGRESS_BB_MSG_TRANS
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PFB_WAN10_DBG_INGRESS_BB_MSG_TRANS_FIELDS[] =
{
    &PFB_WAN10_DBG_INGRESS_BB_MSG_TRANS_BB_MSG_TRANS_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec PFB_WAN10_DBG_INGRESS_BB_MSG_TRANS_REG = 
{
    "INGRESS_BB_MSG_TRANS",
#if RU_INCLUDE_DESC
    "INGRESS_BB_MSG_TRANS %i Register",
    "ingress bb msg transmitted."
    "saturates at 32hFFFF_FFFF_FFFF_FFFF."
    "cleared on read",
#endif
    PFB_WAN10_DBG_INGRESS_BB_MSG_TRANS_REG_OFFSET,
    PFB_WAN10_DBG_INGRESS_BB_MSG_TRANS_REG_RAM_CNT,
    4,
    9,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    PFB_WAN10_DBG_INGRESS_BB_MSG_TRANS_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: PFB_WAN10_DBG_EGRESS_BB_MSG_TRANS
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PFB_WAN10_DBG_EGRESS_BB_MSG_TRANS_FIELDS[] =
{
    &PFB_WAN10_DBG_EGRESS_BB_MSG_TRANS_BB_MSG_TRANS_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec PFB_WAN10_DBG_EGRESS_BB_MSG_TRANS_REG = 
{
    "EGRESS_BB_MSG_TRANS",
#if RU_INCLUDE_DESC
    "EGRESS_BB_MSG_TRANS %i Register",
    "egress bb messages received."
    "saturates at 32hFFFF_FFFF_FFFF_FFFF."
    "cleared on read",
#endif
    PFB_WAN10_DBG_EGRESS_BB_MSG_TRANS_REG_OFFSET,
    PFB_WAN10_DBG_EGRESS_BB_MSG_TRANS_REG_RAM_CNT,
    4,
    10,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    PFB_WAN10_DBG_EGRESS_BB_MSG_TRANS_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: PFB_WAN10_DBG_INGRESS_CREDIT_CNT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PFB_WAN10_DBG_INGRESS_CREDIT_CNT_FIELDS[] =
{
    &PFB_WAN10_DBG_INGRESS_CREDIT_CNT_INGRESS_CREDIT_CNT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec PFB_WAN10_DBG_INGRESS_CREDIT_CNT_REG = 
{
    "INGRESS_CREDIT_CNT",
#if RU_INCLUDE_DESC
    "INGRESS_CREDIT_CNT %i Register",
    "number of credits in ingress FIFO."
    "credit = bb_transaction = 8B+sideband",
#endif
    PFB_WAN10_DBG_INGRESS_CREDIT_CNT_REG_OFFSET,
    PFB_WAN10_DBG_INGRESS_CREDIT_CNT_REG_RAM_CNT,
    4,
    11,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    PFB_WAN10_DBG_INGRESS_CREDIT_CNT_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Block: PFB_WAN10_DBG
 ******************************************************************************/
static const ru_reg_rec *PFB_WAN10_DBG_REGS[] =
{
    &PFB_WAN10_DBG_FIFO_STATUS_REG,
    &PFB_WAN10_DBG_INGRESS_USED_WORDS_REG,
    &PFB_WAN10_DBG_EGRESS_USED_WORDS_REG,
    &PFB_WAN10_DBG_INGRESS_BB_MSG_TRANS_REG,
    &PFB_WAN10_DBG_EGRESS_BB_MSG_TRANS_REG,
    &PFB_WAN10_DBG_INGRESS_CREDIT_CNT_REG,
};

unsigned long PFB_WAN10_DBG_ADDRS[] =
{
    0x80120600,
};

const ru_block_rec PFB_WAN10_DBG_BLOCK = 
{
    "PFB_WAN10_DBG",
    PFB_WAN10_DBG_ADDRS,
    1,
    6,
    PFB_WAN10_DBG_REGS
};

/* End of file PFB_WAN10_DBG.c */
