/*
* <:copyright-BRCM:2026:proprietary:gpon
* 
*    Copyright (c) 2026 Broadcom 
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
 * Field: NGPON_RX_PLP3_PLP_XGS_DOUT_0_DATA
 ******************************************************************************/
const ru_field_rec NGPON_RX_PLP3_PLP_XGS_DOUT_0_DATA_FIELD =
{
    "DATA",
#if RU_INCLUDE_DESC
    "data",
    "Data",
#endif
    NGPON_RX_PLP3_PLP_XGS_DOUT_0_DATA_FIELD_MASK,
    0,
    NGPON_RX_PLP3_PLP_XGS_DOUT_0_DATA_FIELD_WIDTH,
    NGPON_RX_PLP3_PLP_XGS_DOUT_0_DATA_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: NGPON_RX_PLP3_PLP_XGS_DOUT_1_DATA
 ******************************************************************************/
const ru_field_rec NGPON_RX_PLP3_PLP_XGS_DOUT_1_DATA_FIELD =
{
    "DATA",
#if RU_INCLUDE_DESC
    "data",
    "Data",
#endif
    NGPON_RX_PLP3_PLP_XGS_DOUT_1_DATA_FIELD_MASK,
    0,
    NGPON_RX_PLP3_PLP_XGS_DOUT_1_DATA_FIELD_WIDTH,
    NGPON_RX_PLP3_PLP_XGS_DOUT_1_DATA_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: NGPON_RX_PLP3_PLP_XGRX_SFIFO_USED_WORDS_PLP_XGRX_FIFO_USD_WORDS_VAL
 ******************************************************************************/
const ru_field_rec NGPON_RX_PLP3_PLP_XGRX_SFIFO_USED_WORDS_PLP_XGRX_FIFO_USD_WORDS_VAL_FIELD =
{
    "PLP_XGRX_FIFO_USD_WORDS_VAL",
#if RU_INCLUDE_DESC
    "plp_xgrx_sfifo_used_words_val",
    "plp SFIFO used words value",
#endif
    NGPON_RX_PLP3_PLP_XGRX_SFIFO_USED_WORDS_PLP_XGRX_FIFO_USD_WORDS_VAL_FIELD_MASK,
    0,
    NGPON_RX_PLP3_PLP_XGRX_SFIFO_USED_WORDS_PLP_XGRX_FIFO_USD_WORDS_VAL_FIELD_WIDTH,
    NGPON_RX_PLP3_PLP_XGRX_SFIFO_USED_WORDS_PLP_XGRX_FIFO_USD_WORDS_VAL_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: NGPON_RX_PLP3_PLP_XGRX_SFIFO_USED_WORDS_RESERVED0
 ******************************************************************************/
const ru_field_rec NGPON_RX_PLP3_PLP_XGRX_SFIFO_USED_WORDS_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    NGPON_RX_PLP3_PLP_XGRX_SFIFO_USED_WORDS_RESERVED0_FIELD_MASK,
    0,
    NGPON_RX_PLP3_PLP_XGRX_SFIFO_USED_WORDS_RESERVED0_FIELD_WIDTH,
    NGPON_RX_PLP3_PLP_XGRX_SFIFO_USED_WORDS_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

#endif /* RU_INCLUDE_FIELD_DB */

/******************************************************************************
 * Register: NGPON_RX_PLP3_PLP_XGS_DOUT_0
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *NGPON_RX_PLP3_PLP_XGS_DOUT_0_FIELDS[] =
{
    &NGPON_RX_PLP3_PLP_XGS_DOUT_0_DATA_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec NGPON_RX_PLP3_PLP_XGS_DOUT_0_REG =
{
    "PLP_XGS_DOUT_0",
#if RU_INCLUDE_DESC
    "PLP_XGRX_SFIFO_DATA_W0 Register",
    "Read Ploam 32-MSB part (bits [63:32]) of 64-bits transaction to CPU via VPB. To be read first.",
#endif
    NGPON_RX_PLP3_PLP_XGS_DOUT_0_REG_OFFSET,
    0,
    0,
    248,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    NGPON_RX_PLP3_PLP_XGS_DOUT_0_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: NGPON_RX_PLP3_PLP_XGS_DOUT_1
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *NGPON_RX_PLP3_PLP_XGS_DOUT_1_FIELDS[] =
{
    &NGPON_RX_PLP3_PLP_XGS_DOUT_1_DATA_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec NGPON_RX_PLP3_PLP_XGS_DOUT_1_REG =
{
    "PLP_XGS_DOUT_1",
#if RU_INCLUDE_DESC
    "PLP_XGRX_SFIFO_DATA_W1 Register",
    "Read Ploam 32-LSB part (bits [31:0]) of 64-bits transaction to CPU via VPB. To be read second.",
#endif
    NGPON_RX_PLP3_PLP_XGS_DOUT_1_REG_OFFSET,
    0,
    0,
    249,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    NGPON_RX_PLP3_PLP_XGS_DOUT_1_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: NGPON_RX_PLP3_PLP_XGRX_SFIFO_USED_WORDS
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *NGPON_RX_PLP3_PLP_XGRX_SFIFO_USED_WORDS_FIELDS[] =
{
    &NGPON_RX_PLP3_PLP_XGRX_SFIFO_USED_WORDS_PLP_XGRX_FIFO_USD_WORDS_VAL_FIELD,
    &NGPON_RX_PLP3_PLP_XGRX_SFIFO_USED_WORDS_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec NGPON_RX_PLP3_PLP_XGRX_SFIFO_USED_WORDS_REG =
{
    "PLP_XGRX_SFIFO_USED_WORDS",
#if RU_INCLUDE_DESC
    "PLP_XGRX_SFIFO_USED_WORDS Register",
    "Ploam XGRX Sync FIFO used words (amount of left words (32-bits) in FIFO."
    " One ploam is 4*128-bits requires 4*4=16 words)",
#endif
    NGPON_RX_PLP3_PLP_XGRX_SFIFO_USED_WORDS_REG_OFFSET,
    0,
    0,
    250,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    NGPON_RX_PLP3_PLP_XGRX_SFIFO_USED_WORDS_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Block: NGPON_RX_PLP3
 ******************************************************************************/
static const ru_reg_rec *NGPON_RX_PLP3_REGS[] =
{
    &NGPON_RX_PLP3_PLP_XGS_DOUT_0_REG,
    &NGPON_RX_PLP3_PLP_XGS_DOUT_1_REG,
    &NGPON_RX_PLP3_PLP_XGRX_SFIFO_USED_WORDS_REG,
};

static unsigned long NGPON_RX_PLP3_ADDRS[] =
{
    (NGPON_DRV_BASE_RX+0x1D00),
};

const ru_block_rec NGPON_RX_PLP3_BLOCK =
{
    "NGPON_RX_PLP3",
    NGPON_RX_PLP3_ADDRS,
    1,
    3,
    NGPON_RX_PLP3_REGS
};

/* End of file NGPON_RX_PLP3.c */
