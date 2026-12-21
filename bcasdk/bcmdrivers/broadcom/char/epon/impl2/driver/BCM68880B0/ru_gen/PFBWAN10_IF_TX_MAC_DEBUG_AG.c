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
 * Field: WAN10_IF_TX_MAC_DEBUG_WAN_PFB_IF_TX_MAC_DBG_DBGBUS_DBG
 ******************************************************************************/
const ru_field_rec WAN10_IF_TX_MAC_DEBUG_WAN_PFB_IF_TX_MAC_DBG_DBGBUS_DBG_FIELD =
{
    "DBG",
#if RU_INCLUDE_DESC
    "dbg",
    "dbg",
#endif
    WAN10_IF_TX_MAC_DEBUG_WAN_PFB_IF_TX_MAC_DBG_DBGBUS_DBG_FIELD_MASK,
    0,
    WAN10_IF_TX_MAC_DEBUG_WAN_PFB_IF_TX_MAC_DBG_DBGBUS_DBG_FIELD_WIDTH,
    WAN10_IF_TX_MAC_DEBUG_WAN_PFB_IF_TX_MAC_DBG_DBGBUS_DBG_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: WAN10_IF_TX_MAC_DEBUG_WAN_PFB_IF_TX_MAC_DBG_FECREDITS_PD
 ******************************************************************************/
const ru_field_rec WAN10_IF_TX_MAC_DEBUG_WAN_PFB_IF_TX_MAC_DBG_FECREDITS_PD_FIELD =
{
    "PD",
#if RU_INCLUDE_DESC
    "pd_credits",
    "pd credits",
#endif
    WAN10_IF_TX_MAC_DEBUG_WAN_PFB_IF_TX_MAC_DBG_FECREDITS_PD_FIELD_MASK,
    0,
    WAN10_IF_TX_MAC_DEBUG_WAN_PFB_IF_TX_MAC_DBG_FECREDITS_PD_FIELD_WIDTH,
    WAN10_IF_TX_MAC_DEBUG_WAN_PFB_IF_TX_MAC_DBG_FECREDITS_PD_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: WAN10_IF_TX_MAC_DEBUG_WAN_PFB_IF_TX_MAC_DBG_FECREDITS_DATA
 ******************************************************************************/
const ru_field_rec WAN10_IF_TX_MAC_DEBUG_WAN_PFB_IF_TX_MAC_DBG_FECREDITS_DATA_FIELD =
{
    "DATA",
#if RU_INCLUDE_DESC
    "data_credits",
    "data credits",
#endif
    WAN10_IF_TX_MAC_DEBUG_WAN_PFB_IF_TX_MAC_DBG_FECREDITS_DATA_FIELD_MASK,
    0,
    WAN10_IF_TX_MAC_DEBUG_WAN_PFB_IF_TX_MAC_DBG_FECREDITS_DATA_FIELD_WIDTH,
    WAN10_IF_TX_MAC_DEBUG_WAN_PFB_IF_TX_MAC_DBG_FECREDITS_DATA_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

#endif /* RU_INCLUDE_FIELD_DB */

/******************************************************************************
 * Register: WAN10_IF_TX_MAC_DEBUG_WAN_PFB_IF_TX_MAC_DBG_DBGBUS
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN10_IF_TX_MAC_DEBUG_WAN_PFB_IF_TX_MAC_DBG_DBGBUS_FIELDS[] =
{
    &WAN10_IF_TX_MAC_DEBUG_WAN_PFB_IF_TX_MAC_DBG_DBGBUS_DBG_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN10_IF_TX_MAC_DEBUG_WAN_PFB_IF_TX_MAC_DBG_DBGBUS_REG = 
{
    "WAN_PFB_IF_TX_MAC_DBG_DBGBUS",
#if RU_INCLUDE_DESC
    "DEBUG_BUS %i Register",
    "debug bus",
#endif
    WAN10_IF_TX_MAC_DEBUG_WAN_PFB_IF_TX_MAC_DBG_DBGBUS_REG_OFFSET,
    WAN10_IF_TX_MAC_DEBUG_WAN_PFB_IF_TX_MAC_DBG_DBGBUS_REG_RAM_CNT,
    4,
    5,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN10_IF_TX_MAC_DEBUG_WAN_PFB_IF_TX_MAC_DBG_DBGBUS_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN10_IF_TX_MAC_DEBUG_WAN_PFB_IF_TX_MAC_DBG_FECREDITS
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN10_IF_TX_MAC_DEBUG_WAN_PFB_IF_TX_MAC_DBG_FECREDITS_FIELDS[] =
{
    &WAN10_IF_TX_MAC_DEBUG_WAN_PFB_IF_TX_MAC_DBG_FECREDITS_PD_FIELD,
    &WAN10_IF_TX_MAC_DEBUG_WAN_PFB_IF_TX_MAC_DBG_FECREDITS_DATA_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN10_IF_TX_MAC_DEBUG_WAN_PFB_IF_TX_MAC_DBG_FECREDITS_REG = 
{
    "WAN_PFB_IF_TX_MAC_DBG_FECREDITS",
#if RU_INCLUDE_DESC
    "FE_CREDITS %i Register",
    "fe data and pd credits per tcont",
#endif
    WAN10_IF_TX_MAC_DEBUG_WAN_PFB_IF_TX_MAC_DBG_FECREDITS_REG_OFFSET,
    WAN10_IF_TX_MAC_DEBUG_WAN_PFB_IF_TX_MAC_DBG_FECREDITS_REG_RAM_CNT,
    4,
    6,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    WAN10_IF_TX_MAC_DEBUG_WAN_PFB_IF_TX_MAC_DBG_FECREDITS_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Block: WAN10_IF_TX_MAC_DEBUG
 ******************************************************************************/
static const ru_reg_rec *WAN10_IF_TX_MAC_DEBUG_REGS[] =
{
    &WAN10_IF_TX_MAC_DEBUG_WAN_PFB_IF_TX_MAC_DBG_DBGBUS_REG,
    &WAN10_IF_TX_MAC_DEBUG_WAN_PFB_IF_TX_MAC_DBG_FECREDITS_REG,
};

static unsigned long WAN10_IF_TX_MAC_DEBUG_ADDRS[] =
{
    0x801d0900,
};

const ru_block_rec WAN10_IF_TX_MAC_DEBUG_BLOCK = 
{
    "WAN10_IF_TX_MAC_DEBUG",
    WAN10_IF_TX_MAC_DEBUG_ADDRS,
    1,
    2,
    WAN10_IF_TX_MAC_DEBUG_REGS
};

/* End of file PFBWAN10_IF_TX_MAC_DEBUG.c */
