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
 * Field: HSP_RX_PLP3_PLP_DOUT_0_DATA
 ******************************************************************************/
const ru_field_rec HSP_RX_PLP3_PLP_DOUT_0_DATA_FIELD =
{
    "DATA",
#if RU_INCLUDE_DESC
    "data",
    "Data",
#endif
    HSP_RX_PLP3_PLP_DOUT_0_DATA_FIELD_MASK,
    0,
    HSP_RX_PLP3_PLP_DOUT_0_DATA_FIELD_WIDTH,
    HSP_RX_PLP3_PLP_DOUT_0_DATA_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PLP3_PLP_DOUT_1_DATA
 ******************************************************************************/
const ru_field_rec HSP_RX_PLP3_PLP_DOUT_1_DATA_FIELD =
{
    "DATA",
#if RU_INCLUDE_DESC
    "data",
    "Data",
#endif
    HSP_RX_PLP3_PLP_DOUT_1_DATA_FIELD_MASK,
    0,
    HSP_RX_PLP3_PLP_DOUT_1_DATA_FIELD_WIDTH,
    HSP_RX_PLP3_PLP_DOUT_1_DATA_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PLP3_PLP_DOUT_2_DATA
 ******************************************************************************/
const ru_field_rec HSP_RX_PLP3_PLP_DOUT_2_DATA_FIELD =
{
    "DATA",
#if RU_INCLUDE_DESC
    "data",
    "Data",
#endif
    HSP_RX_PLP3_PLP_DOUT_2_DATA_FIELD_MASK,
    0,
    HSP_RX_PLP3_PLP_DOUT_2_DATA_FIELD_WIDTH,
    HSP_RX_PLP3_PLP_DOUT_2_DATA_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PLP3_PLP_DOUT_3_DATA
 ******************************************************************************/
const ru_field_rec HSP_RX_PLP3_PLP_DOUT_3_DATA_FIELD =
{
    "DATA",
#if RU_INCLUDE_DESC
    "data",
    "Data",
#endif
    HSP_RX_PLP3_PLP_DOUT_3_DATA_FIELD_MASK,
    0,
    HSP_RX_PLP3_PLP_DOUT_3_DATA_FIELD_WIDTH,
    HSP_RX_PLP3_PLP_DOUT_3_DATA_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PLP3_PLP_SFIFO_USED_WORDS_PLP_FIFO_USD_WORDS_VAL
 ******************************************************************************/
const ru_field_rec HSP_RX_PLP3_PLP_SFIFO_USED_WORDS_PLP_FIFO_USD_WORDS_VAL_FIELD =
{
    "PLP_FIFO_USD_WORDS_VAL",
#if RU_INCLUDE_DESC
    "plp_fifo_used_words_val",
    "plp SFIFO used words value",
#endif
    HSP_RX_PLP3_PLP_SFIFO_USED_WORDS_PLP_FIFO_USD_WORDS_VAL_FIELD_MASK,
    0,
    HSP_RX_PLP3_PLP_SFIFO_USED_WORDS_PLP_FIFO_USD_WORDS_VAL_FIELD_WIDTH,
    HSP_RX_PLP3_PLP_SFIFO_USED_WORDS_PLP_FIFO_USD_WORDS_VAL_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_RX_PLP3_PLP_SFIFO_USED_WORDS_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_RX_PLP3_PLP_SFIFO_USED_WORDS_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_RX_PLP3_PLP_SFIFO_USED_WORDS_RESERVED0_FIELD_MASK,
    0,
    HSP_RX_PLP3_PLP_SFIFO_USED_WORDS_RESERVED0_FIELD_WIDTH,
    HSP_RX_PLP3_PLP_SFIFO_USED_WORDS_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

#endif /* RU_INCLUDE_FIELD_DB */

/******************************************************************************
 * Register: HSP_RX_PLP3_PLP_DOUT_0
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PLP3_PLP_DOUT_0_FIELDS[] =
{
    &HSP_RX_PLP3_PLP_DOUT_0_DATA_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PLP3_PLP_DOUT_0_REG = 
{
    "PLP_DOUT_0",
#if RU_INCLUDE_DESC
    "PLP_SFIFO_DATA_W0 Register",
    "Read Ploam 32-MSB part (bits [127:96]) of 128-bits transaction to CPU via VPB. To be tread first",
#endif
    HSP_RX_PLP3_PLP_DOUT_0_REG_OFFSET,
    0,
    0,
    362,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_RX_PLP3_PLP_DOUT_0_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_PLP3_PLP_DOUT_1
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PLP3_PLP_DOUT_1_FIELDS[] =
{
    &HSP_RX_PLP3_PLP_DOUT_1_DATA_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PLP3_PLP_DOUT_1_REG = 
{
    "PLP_DOUT_1",
#if RU_INCLUDE_DESC
    "PLP_SFIFO_DATA_W1 Register",
    "Read Ploam bits [95:64] part of 128-bits transaction to CPU via VPB."
    "To Be read second, after reading W0",
#endif
    HSP_RX_PLP3_PLP_DOUT_1_REG_OFFSET,
    0,
    0,
    363,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_RX_PLP3_PLP_DOUT_1_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_PLP3_PLP_DOUT_2
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PLP3_PLP_DOUT_2_FIELDS[] =
{
    &HSP_RX_PLP3_PLP_DOUT_2_DATA_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PLP3_PLP_DOUT_2_REG = 
{
    "PLP_DOUT_2",
#if RU_INCLUDE_DESC
    "PLP_SFIFO_DATA_W2 Register",
    "Read Ploam bits [63:32] part of 128-bits transaction to CPU via VPB."
    "To be read 3rd, after reading W0 and W1",
#endif
    HSP_RX_PLP3_PLP_DOUT_2_REG_OFFSET,
    0,
    0,
    364,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_RX_PLP3_PLP_DOUT_2_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_PLP3_PLP_DOUT_3
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PLP3_PLP_DOUT_3_FIELDS[] =
{
    &HSP_RX_PLP3_PLP_DOUT_3_DATA_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PLP3_PLP_DOUT_3_REG = 
{
    "PLP_DOUT_3",
#if RU_INCLUDE_DESC
    "PLP_SFIFO_DATA_W3 Register",
    "Read Ploam bits [31:0] part of 128-bits transaction to CPU via VPB."
    "To Be read Last, after reading W0, W1, W2",
#endif
    HSP_RX_PLP3_PLP_DOUT_3_REG_OFFSET,
    0,
    0,
    365,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_RX_PLP3_PLP_DOUT_3_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_RX_PLP3_PLP_SFIFO_USED_WORDS
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_RX_PLP3_PLP_SFIFO_USED_WORDS_FIELDS[] =
{
    &HSP_RX_PLP3_PLP_SFIFO_USED_WORDS_PLP_FIFO_USD_WORDS_VAL_FIELD,
    &HSP_RX_PLP3_PLP_SFIFO_USED_WORDS_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_RX_PLP3_PLP_SFIFO_USED_WORDS_REG = 
{
    "PLP_SFIFO_USED_WORDS",
#if RU_INCLUDE_DESC
    "PLP_SFIFO_USED_WORDS Register",
    "Ploam Sync FIFO used words (amount of left words (32-bits) in FIFO. One ploam is 4*128-bits requires 4*4=16 words)",
#endif
    HSP_RX_PLP3_PLP_SFIFO_USED_WORDS_REG_OFFSET,
    0,
    0,
    366,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    HSP_RX_PLP3_PLP_SFIFO_USED_WORDS_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Block: HSP_RX_PLP3
 ******************************************************************************/
static const ru_reg_rec *HSP_RX_PLP3_REGS[] =
{
    &HSP_RX_PLP3_PLP_DOUT_0_REG,
    &HSP_RX_PLP3_PLP_DOUT_1_REG,
    &HSP_RX_PLP3_PLP_DOUT_2_REG,
    &HSP_RX_PLP3_PLP_DOUT_3_REG,
    &HSP_RX_PLP3_PLP_SFIFO_USED_WORDS_REG,
};

unsigned long HSP_RX_PLP3_ADDRS[] =
{
    0x802c3800,
};

const ru_block_rec HSP_RX_PLP3_BLOCK = 
{
    "HSP_RX_PLP3",
    HSP_RX_PLP3_ADDRS,
    1,
    5,
    HSP_RX_PLP3_REGS
};

/* End of file HSP_RX_PLP3.c */
