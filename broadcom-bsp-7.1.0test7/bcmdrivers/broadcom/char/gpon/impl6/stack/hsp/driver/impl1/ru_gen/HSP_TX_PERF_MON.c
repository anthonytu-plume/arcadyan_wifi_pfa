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
 * Field: HSP_TX_PERF_MON_ILGL_ACCS_CNT_VALUE
 ******************************************************************************/
const ru_field_rec HSP_TX_PERF_MON_ILGL_ACCS_CNT_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "value",
    "Illegal access counter content. Freeze at max value",
#endif
    HSP_TX_PERF_MON_ILGL_ACCS_CNT_VALUE_FIELD_MASK,
    0,
    HSP_TX_PERF_MON_ILGL_ACCS_CNT_VALUE_FIELD_WIDTH,
    HSP_TX_PERF_MON_ILGL_ACCS_CNT_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_PERF_MON_ILGL_ACCS_CNT_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_TX_PERF_MON_ILGL_ACCS_CNT_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_TX_PERF_MON_ILGL_ACCS_CNT_RESERVED0_FIELD_MASK,
    0,
    HSP_TX_PERF_MON_ILGL_ACCS_CNT_RESERVED0_FIELD_WIDTH,
    HSP_TX_PERF_MON_ILGL_ACCS_CNT_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_PERF_MON_RX_ACCS_CNT_VALUE
 ******************************************************************************/
const ru_field_rec HSP_TX_PERF_MON_RX_ACCS_CNT_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "value",
    "contains the number of valid access records received by the transmitter relevant to the specific Tx queue. Freeze at max value",
#endif
    HSP_TX_PERF_MON_RX_ACCS_CNT_VALUE_FIELD_MASK,
    0,
    HSP_TX_PERF_MON_RX_ACCS_CNT_VALUE_FIELD_WIDTH,
    HSP_TX_PERF_MON_RX_ACCS_CNT_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_PERF_MON_RX_ACCS_CNT_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_TX_PERF_MON_RX_ACCS_CNT_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_TX_PERF_MON_RX_ACCS_CNT_RESERVED0_FIELD_MASK,
    0,
    HSP_TX_PERF_MON_RX_ACCS_CNT_RESERVED0_FIELD_WIDTH,
    HSP_TX_PERF_MON_RX_ACCS_CNT_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_PERF_MON_REQ_DBR_CNT_VALUE
 ******************************************************************************/
const ru_field_rec HSP_TX_PERF_MON_REQ_DBR_CNT_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "value",
    "Details the number of DBRu reports requested from the Tx queue. Freeze at max value",
#endif
    HSP_TX_PERF_MON_REQ_DBR_CNT_VALUE_FIELD_MASK,
    0,
    HSP_TX_PERF_MON_REQ_DBR_CNT_VALUE_FIELD_WIDTH,
    HSP_TX_PERF_MON_REQ_DBR_CNT_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_PERF_MON_REQ_DBR_CNT_RESERVED0
 ******************************************************************************/
const ru_field_rec HSP_TX_PERF_MON_REQ_DBR_CNT_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    HSP_TX_PERF_MON_REQ_DBR_CNT_RESERVED0_FIELD_MASK,
    0,
    HSP_TX_PERF_MON_REQ_DBR_CNT_RESERVED0_FIELD_WIDTH,
    HSP_TX_PERF_MON_REQ_DBR_CNT_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_PERF_MON_TX_PCKT_CNT_VALUE
 ******************************************************************************/
const ru_field_rec HSP_TX_PERF_MON_TX_PCKT_CNT_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "value",
    "Transmitted packet counter of the relevant Tx queue. Freeze at max value",
#endif
    HSP_TX_PERF_MON_TX_PCKT_CNT_VALUE_FIELD_MASK,
    0,
    HSP_TX_PERF_MON_TX_PCKT_CNT_VALUE_FIELD_WIDTH,
    HSP_TX_PERF_MON_TX_PCKT_CNT_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_PERF_MON_TX_XGEM_FRM_CNT_VALUE
 ******************************************************************************/
const ru_field_rec HSP_TX_PERF_MON_TX_XGEM_FRM_CNT_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "value",
    "Transmitted gem counter content per the relevant Tx queue. Freeze at max value",
#endif
    HSP_TX_PERF_MON_TX_XGEM_FRM_CNT_VALUE_FIELD_MASK,
    0,
    HSP_TX_PERF_MON_TX_XGEM_FRM_CNT_VALUE_FIELD_WIDTH,
    HSP_TX_PERF_MON_TX_XGEM_FRM_CNT_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_PERF_MON_TX_XGEM_IDLE_CNT_VALUE
 ******************************************************************************/
const ru_field_rec HSP_TX_PERF_MON_TX_XGEM_IDLE_CNT_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "value",
    "Transmitted idle counter of the relevant Tx queue. Freeze at max value",
#endif
    HSP_TX_PERF_MON_TX_XGEM_IDLE_CNT_VALUE_FIELD_MASK,
    0,
    HSP_TX_PERF_MON_TX_XGEM_IDLE_CNT_VALUE_FIELD_WIDTH,
    HSP_TX_PERF_MON_TX_XGEM_IDLE_CNT_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: HSP_TX_PERF_MON_REQ_PLM_VALUE
 ******************************************************************************/
const ru_field_rec HSP_TX_PERF_MON_REQ_PLM_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "value",
    "Counts the number of requested PLOAM per PLOAM buffer.",
#endif
    HSP_TX_PERF_MON_REQ_PLM_VALUE_FIELD_MASK,
    0,
    HSP_TX_PERF_MON_REQ_PLM_VALUE_FIELD_WIDTH,
    HSP_TX_PERF_MON_REQ_PLM_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

#endif /* RU_INCLUDE_FIELD_DB */

/******************************************************************************
 * Register: HSP_TX_PERF_MON_ILGL_ACCS_CNT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_PERF_MON_ILGL_ACCS_CNT_FIELDS[] =
{
    &HSP_TX_PERF_MON_ILGL_ACCS_CNT_VALUE_FIELD,
    &HSP_TX_PERF_MON_ILGL_ACCS_CNT_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_PERF_MON_ILGL_ACCS_CNT_REG = 
{
    "ILGL_ACCS_CNT",
#if RU_INCLUDE_DESC
    "ILLEGAL_ACCESS_COUNTER Register",
    "Number of illegal access received and discarded by the transmitter."
    "The counter doesn't wrap and it is RC.",
#endif
    HSP_TX_PERF_MON_ILGL_ACCS_CNT_REG_OFFSET,
    0,
    0,
    144,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    HSP_TX_PERF_MON_ILGL_ACCS_CNT_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_PERF_MON_RX_ACCS_CNT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_PERF_MON_RX_ACCS_CNT_FIELDS[] =
{
    &HSP_TX_PERF_MON_RX_ACCS_CNT_VALUE_FIELD,
    &HSP_TX_PERF_MON_RX_ACCS_CNT_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_PERF_MON_RX_ACCS_CNT_REG = 
{
    "RX_ACCS_CNT",
#if RU_INCLUDE_DESC
    "RECEIVED_ACCESS_COUNTER %i Register",
    "This register array contains the number of received access per Tx queue",
#endif
    HSP_TX_PERF_MON_RX_ACCS_CNT_REG_OFFSET,
    HSP_TX_PERF_MON_RX_ACCS_CNT_REG_RAM_CNT,
    4,
    145,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    HSP_TX_PERF_MON_RX_ACCS_CNT_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_PERF_MON_REQ_DBR_CNT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_PERF_MON_REQ_DBR_CNT_FIELDS[] =
{
    &HSP_TX_PERF_MON_REQ_DBR_CNT_VALUE_FIELD,
    &HSP_TX_PERF_MON_REQ_DBR_CNT_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_PERF_MON_REQ_DBR_CNT_REG = 
{
    "REQ_DBR_CNT",
#if RU_INCLUDE_DESC
    "REQUESTED_DBR_COUNTER %i Register",
    "This register array contains the number of requested DBA reports per TX queue",
#endif
    HSP_TX_PERF_MON_REQ_DBR_CNT_REG_OFFSET,
    HSP_TX_PERF_MON_REQ_DBR_CNT_REG_RAM_CNT,
    4,
    146,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    HSP_TX_PERF_MON_REQ_DBR_CNT_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_PERF_MON_TX_PCKT_CNT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_PERF_MON_TX_PCKT_CNT_FIELDS[] =
{
    &HSP_TX_PERF_MON_TX_PCKT_CNT_VALUE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_PERF_MON_TX_PCKT_CNT_REG = 
{
    "TX_PCKT_CNT",
#if RU_INCLUDE_DESC
    "TRANSMITTED_PACKET_COUNTER %i Register",
    "This register array contains the number of transmitted packet per Tx queue",
#endif
    HSP_TX_PERF_MON_TX_PCKT_CNT_REG_OFFSET,
    HSP_TX_PERF_MON_TX_PCKT_CNT_REG_RAM_CNT,
    4,
    147,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_TX_PERF_MON_TX_PCKT_CNT_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_PERF_MON_TX_XGEM_FRM_CNT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_PERF_MON_TX_XGEM_FRM_CNT_FIELDS[] =
{
    &HSP_TX_PERF_MON_TX_XGEM_FRM_CNT_VALUE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_PERF_MON_TX_XGEM_FRM_CNT_REG = 
{
    "TX_XGEM_FRM_CNT",
#if RU_INCLUDE_DESC
    "TRANSMITTED_XGEM_FRAMES_COUNTER %i Register",
    "This register array contains the number of transmitted XGEM frames per TX queue (not including XGEM IDLE frames)",
#endif
    HSP_TX_PERF_MON_TX_XGEM_FRM_CNT_REG_OFFSET,
    HSP_TX_PERF_MON_TX_XGEM_FRM_CNT_REG_RAM_CNT,
    4,
    148,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_TX_PERF_MON_TX_XGEM_FRM_CNT_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_PERF_MON_TX_XGEM_IDLE_CNT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_PERF_MON_TX_XGEM_IDLE_CNT_FIELDS[] =
{
    &HSP_TX_PERF_MON_TX_XGEM_IDLE_CNT_VALUE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_PERF_MON_TX_XGEM_IDLE_CNT_REG = 
{
    "TX_XGEM_IDLE_CNT",
#if RU_INCLUDE_DESC
    "TRANSMITTED_XGEM_IDLE_FRAMES_COUNTER %i Register",
    "Overall transmitted XGEM idle frame per Tx queue",
#endif
    HSP_TX_PERF_MON_TX_XGEM_IDLE_CNT_REG_OFFSET,
    HSP_TX_PERF_MON_TX_XGEM_IDLE_CNT_REG_RAM_CNT,
    4,
    149,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_TX_PERF_MON_TX_XGEM_IDLE_CNT_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: HSP_TX_PERF_MON_REQ_PLM
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *HSP_TX_PERF_MON_REQ_PLM_FIELDS[] =
{
    &HSP_TX_PERF_MON_REQ_PLM_VALUE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec HSP_TX_PERF_MON_REQ_PLM_REG = 
{
    "REQ_PLM",
#if RU_INCLUDE_DESC
    "REQUESTED_PLOAM_COUNTER %i Register",
    "Requested PLOAM counters array. Each counter corresponds to a PLOAM buffer.",
#endif
    HSP_TX_PERF_MON_REQ_PLM_REG_OFFSET,
    HSP_TX_PERF_MON_REQ_PLM_REG_RAM_CNT,
    4,
    150,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    HSP_TX_PERF_MON_REQ_PLM_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Block: HSP_TX_PERF_MON
 ******************************************************************************/
static const ru_reg_rec *HSP_TX_PERF_MON_REGS[] =
{
    &HSP_TX_PERF_MON_ILGL_ACCS_CNT_REG,
    &HSP_TX_PERF_MON_RX_ACCS_CNT_REG,
    &HSP_TX_PERF_MON_REQ_DBR_CNT_REG,
    &HSP_TX_PERF_MON_TX_PCKT_CNT_REG,
    &HSP_TX_PERF_MON_TX_XGEM_FRM_CNT_REG,
    &HSP_TX_PERF_MON_TX_XGEM_IDLE_CNT_REG,
    &HSP_TX_PERF_MON_REQ_PLM_REG,
};

unsigned long HSP_TX_PERF_MON_ADDRS[] =
{
    0x80284000,
};

const ru_block_rec HSP_TX_PERF_MON_BLOCK = 
{
    "HSP_TX_PERF_MON",
    HSP_TX_PERF_MON_ADDRS,
    1,
    7,
    HSP_TX_PERF_MON_REGS
};

/* End of file HSP_TX_PERF_MON.c */
