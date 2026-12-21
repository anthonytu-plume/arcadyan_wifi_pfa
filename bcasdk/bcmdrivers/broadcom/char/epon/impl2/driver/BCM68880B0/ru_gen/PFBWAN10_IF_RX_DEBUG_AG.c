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
 * Field: WAN10_IF_RX_DEBUG_WAN_PFB_IF_RX_DEBUG_DBG_INFO
 ******************************************************************************/
const ru_field_rec WAN10_IF_RX_DEBUG_WAN_PFB_IF_RX_DEBUG_DBG_INFO_FIELD =
{
    "INFO",
#if RU_INCLUDE_DESC
    "info",
    "info",
#endif
    WAN10_IF_RX_DEBUG_WAN_PFB_IF_RX_DEBUG_DBG_INFO_FIELD_MASK,
    0,
    WAN10_IF_RX_DEBUG_WAN_PFB_IF_RX_DEBUG_DBG_INFO_FIELD_WIDTH,
    WAN10_IF_RX_DEBUG_WAN_PFB_IF_RX_DEBUG_DBG_INFO_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: WAN10_IF_RX_DEBUG_WAN_PFB_IF_RX_DEBUG_ERR_CNT_0_FALSE_HEC
 ******************************************************************************/
const ru_field_rec WAN10_IF_RX_DEBUG_WAN_PFB_IF_RX_DEBUG_ERR_CNT_0_FALSE_HEC_FIELD =
{
    "FALSE_HEC",
#if RU_INCLUDE_DESC
    "false_hec",
    "false hec error (pfd in the middle of fragment)",
#endif
    WAN10_IF_RX_DEBUG_WAN_PFB_IF_RX_DEBUG_ERR_CNT_0_FALSE_HEC_FIELD_MASK,
    0,
    WAN10_IF_RX_DEBUG_WAN_PFB_IF_RX_DEBUG_ERR_CNT_0_FALSE_HEC_FIELD_WIDTH,
    WAN10_IF_RX_DEBUG_WAN_PFB_IF_RX_DEBUG_ERR_CNT_0_FALSE_HEC_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: WAN10_IF_RX_DEBUG_WAN_PFB_IF_RX_DEBUG_ERR_CNT_0_SOP_AFTER_SOP
 ******************************************************************************/
const ru_field_rec WAN10_IF_RX_DEBUG_WAN_PFB_IF_RX_DEBUG_ERR_CNT_0_SOP_AFTER_SOP_FIELD =
{
    "SOP_AFTER_SOP",
#if RU_INCLUDE_DESC
    "sop_after_sop",
    "sop after sop - after the first frag a frag with sop arrives",
#endif
    WAN10_IF_RX_DEBUG_WAN_PFB_IF_RX_DEBUG_ERR_CNT_0_SOP_AFTER_SOP_FIELD_MASK,
    0,
    WAN10_IF_RX_DEBUG_WAN_PFB_IF_RX_DEBUG_ERR_CNT_0_SOP_AFTER_SOP_FIELD_WIDTH,
    WAN10_IF_RX_DEBUG_WAN_PFB_IF_RX_DEBUG_ERR_CNT_0_SOP_AFTER_SOP_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: WAN10_IF_RX_DEBUG_WAN_PFB_IF_RX_DEBUG_ERR_CNT_1_FRAG
 ******************************************************************************/
const ru_field_rec WAN10_IF_RX_DEBUG_WAN_PFB_IF_RX_DEBUG_ERR_CNT_1_FRAG_FIELD =
{
    "FRAG",
#if RU_INCLUDE_DESC
    "fragmenation_error",
    "after the first frag arrives a frag with no eop",
#endif
    WAN10_IF_RX_DEBUG_WAN_PFB_IF_RX_DEBUG_ERR_CNT_1_FRAG_FIELD_MASK,
    0,
    WAN10_IF_RX_DEBUG_WAN_PFB_IF_RX_DEBUG_ERR_CNT_1_FRAG_FIELD_WIDTH,
    WAN10_IF_RX_DEBUG_WAN_PFB_IF_RX_DEBUG_ERR_CNT_1_FRAG_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: WAN10_IF_RX_DEBUG_WAN_PFB_IF_RX_DEBUG_ERR_CNT_1_CRC
 ******************************************************************************/
const ru_field_rec WAN10_IF_RX_DEBUG_WAN_PFB_IF_RX_DEBUG_ERR_CNT_1_CRC_FIELD =
{
    "CRC",
#if RU_INCLUDE_DESC
    "crc",
    "at eop the mac signals crc error",
#endif
    WAN10_IF_RX_DEBUG_WAN_PFB_IF_RX_DEBUG_ERR_CNT_1_CRC_FIELD_MASK,
    0,
    WAN10_IF_RX_DEBUG_WAN_PFB_IF_RX_DEBUG_ERR_CNT_1_CRC_FIELD_WIDTH,
    WAN10_IF_RX_DEBUG_WAN_PFB_IF_RX_DEBUG_ERR_CNT_1_CRC_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

#endif /* RU_INCLUDE_FIELD_DB */

/******************************************************************************
 * Register: WAN10_IF_RX_DEBUG_WAN_PFB_IF_RX_DEBUG_DBG
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN10_IF_RX_DEBUG_WAN_PFB_IF_RX_DEBUG_DBG_FIELDS[] =
{
    &WAN10_IF_RX_DEBUG_WAN_PFB_IF_RX_DEBUG_DBG_INFO_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN10_IF_RX_DEBUG_WAN_PFB_IF_RX_DEBUG_DBG_REG = 
{
    "WAN_PFB_IF_RX_DEBUG_DBG",
#if RU_INCLUDE_DESC
    "DEBUG Register",
    "debug info",
#endif
    WAN10_IF_RX_DEBUG_WAN_PFB_IF_RX_DEBUG_DBG_REG_OFFSET,
    0,
    0,
    2,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN10_IF_RX_DEBUG_WAN_PFB_IF_RX_DEBUG_DBG_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN10_IF_RX_DEBUG_WAN_PFB_IF_RX_DEBUG_ERR_CNT_0
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN10_IF_RX_DEBUG_WAN_PFB_IF_RX_DEBUG_ERR_CNT_0_FIELDS[] =
{
    &WAN10_IF_RX_DEBUG_WAN_PFB_IF_RX_DEBUG_ERR_CNT_0_FALSE_HEC_FIELD,
    &WAN10_IF_RX_DEBUG_WAN_PFB_IF_RX_DEBUG_ERR_CNT_0_SOP_AFTER_SOP_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN10_IF_RX_DEBUG_WAN_PFB_IF_RX_DEBUG_ERR_CNT_0_REG = 
{
    "WAN_PFB_IF_RX_DEBUG_ERR_CNT_0",
#if RU_INCLUDE_DESC
    "ERROR_CNT_0 Register",
    "error counters",
#endif
    WAN10_IF_RX_DEBUG_WAN_PFB_IF_RX_DEBUG_ERR_CNT_0_REG_OFFSET,
    0,
    0,
    3,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    WAN10_IF_RX_DEBUG_WAN_PFB_IF_RX_DEBUG_ERR_CNT_0_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN10_IF_RX_DEBUG_WAN_PFB_IF_RX_DEBUG_ERR_CNT_1
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN10_IF_RX_DEBUG_WAN_PFB_IF_RX_DEBUG_ERR_CNT_1_FIELDS[] =
{
    &WAN10_IF_RX_DEBUG_WAN_PFB_IF_RX_DEBUG_ERR_CNT_1_FRAG_FIELD,
    &WAN10_IF_RX_DEBUG_WAN_PFB_IF_RX_DEBUG_ERR_CNT_1_CRC_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN10_IF_RX_DEBUG_WAN_PFB_IF_RX_DEBUG_ERR_CNT_1_REG = 
{
    "WAN_PFB_IF_RX_DEBUG_ERR_CNT_1",
#if RU_INCLUDE_DESC
    "ERROR_CNT_1 Register",
    "error counters",
#endif
    WAN10_IF_RX_DEBUG_WAN_PFB_IF_RX_DEBUG_ERR_CNT_1_REG_OFFSET,
    0,
    0,
    4,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    WAN10_IF_RX_DEBUG_WAN_PFB_IF_RX_DEBUG_ERR_CNT_1_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Block: WAN10_IF_RX_DEBUG
 ******************************************************************************/
static const ru_reg_rec *WAN10_IF_RX_DEBUG_REGS[] =
{
    &WAN10_IF_RX_DEBUG_WAN_PFB_IF_RX_DEBUG_DBG_REG,
    &WAN10_IF_RX_DEBUG_WAN_PFB_IF_RX_DEBUG_ERR_CNT_0_REG,
    &WAN10_IF_RX_DEBUG_WAN_PFB_IF_RX_DEBUG_ERR_CNT_1_REG,
};

static unsigned long WAN10_IF_RX_DEBUG_ADDRS[] =
{
    0x801d0410,
};

const ru_block_rec WAN10_IF_RX_DEBUG_BLOCK = 
{
    "WAN10_IF_RX_DEBUG",
    WAN10_IF_RX_DEBUG_ADDRS,
    1,
    3,
    WAN10_IF_RX_DEBUG_REGS
};

/* End of file PFBWAN10_IF_RX_DEBUG.c */
