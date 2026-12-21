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
 * Field: WAN50_IF_RX_CONFIG_WAN_PFB_IF_RX_CFG_MAC_TYPE_MAC_TYPE
 ******************************************************************************/
const ru_field_rec WAN50_IF_RX_CONFIG_WAN_PFB_IF_RX_CFG_MAC_TYPE_MAC_TYPE_FIELD =
{
    "MAC_TYPE",
#if RU_INCLUDE_DESC
    "mac_type",
    "mac_type",
#endif
    WAN50_IF_RX_CONFIG_WAN_PFB_IF_RX_CFG_MAC_TYPE_MAC_TYPE_FIELD_MASK,
    0,
    WAN50_IF_RX_CONFIG_WAN_PFB_IF_RX_CFG_MAC_TYPE_MAC_TYPE_FIELD_WIDTH,
    WAN50_IF_RX_CONFIG_WAN_PFB_IF_RX_CFG_MAC_TYPE_MAC_TYPE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN50_IF_RX_CONFIG_WAN_PFB_IF_RX_CFG_MAC_TYPE_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN50_IF_RX_CONFIG_WAN_PFB_IF_RX_CFG_MAC_TYPE_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN50_IF_RX_CONFIG_WAN_PFB_IF_RX_CFG_MAC_TYPE_RESERVED0_FIELD_MASK,
    0,
    WAN50_IF_RX_CONFIG_WAN_PFB_IF_RX_CFG_MAC_TYPE_RESERVED0_FIELD_WIDTH,
    WAN50_IF_RX_CONFIG_WAN_PFB_IF_RX_CFG_MAC_TYPE_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN50_IF_RX_CONFIG_WAN_PFB_IF_RX_CFG_GPR_GPR
 ******************************************************************************/
const ru_field_rec WAN50_IF_RX_CONFIG_WAN_PFB_IF_RX_CFG_GPR_GPR_FIELD =
{
    "GPR",
#if RU_INCLUDE_DESC
    "gpr",
    "gpr",
#endif
    WAN50_IF_RX_CONFIG_WAN_PFB_IF_RX_CFG_GPR_GPR_FIELD_MASK,
    0,
    WAN50_IF_RX_CONFIG_WAN_PFB_IF_RX_CFG_GPR_GPR_FIELD_WIDTH,
    WAN50_IF_RX_CONFIG_WAN_PFB_IF_RX_CFG_GPR_GPR_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

#endif /* RU_INCLUDE_FIELD_DB */

/******************************************************************************
 * Register: WAN50_IF_RX_CONFIG_WAN_PFB_IF_RX_CFG_MAC_TYPE
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN50_IF_RX_CONFIG_WAN_PFB_IF_RX_CFG_MAC_TYPE_FIELDS[] =
{
    &WAN50_IF_RX_CONFIG_WAN_PFB_IF_RX_CFG_MAC_TYPE_MAC_TYPE_FIELD,
    &WAN50_IF_RX_CONFIG_WAN_PFB_IF_RX_CFG_MAC_TYPE_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN50_IF_RX_CONFIG_WAN_PFB_IF_RX_CFG_MAC_TYPE_REG = 
{
    "WAN_PFB_IF_RX_CFG_MAC_TYPE",
#if RU_INCLUDE_DESC
    "MAC_TYPE Register",
    "configuration to which mac (itu/ieee) and rate to wan_pfb_if is connected to.",
#endif
    WAN50_IF_RX_CONFIG_WAN_PFB_IF_RX_CFG_MAC_TYPE_REG_OFFSET,
    0,
    0,
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    WAN50_IF_RX_CONFIG_WAN_PFB_IF_RX_CFG_MAC_TYPE_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN50_IF_RX_CONFIG_WAN_PFB_IF_RX_CFG_GPR
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN50_IF_RX_CONFIG_WAN_PFB_IF_RX_CFG_GPR_FIELDS[] =
{
    &WAN50_IF_RX_CONFIG_WAN_PFB_IF_RX_CFG_GPR_GPR_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN50_IF_RX_CONFIG_WAN_PFB_IF_RX_CFG_GPR_REG = 
{
    "WAN_PFB_IF_RX_CFG_GPR",
#if RU_INCLUDE_DESC
    "GPR Register",
    "gpr",
#endif
    WAN50_IF_RX_CONFIG_WAN_PFB_IF_RX_CFG_GPR_REG_OFFSET,
    0,
    0,
    1,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN50_IF_RX_CONFIG_WAN_PFB_IF_RX_CFG_GPR_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Block: WAN50_IF_RX_CONFIG
 ******************************************************************************/
static const ru_reg_rec *WAN50_IF_RX_CONFIG_REGS[] =
{
    &WAN50_IF_RX_CONFIG_WAN_PFB_IF_RX_CFG_MAC_TYPE_REG,
    &WAN50_IF_RX_CONFIG_WAN_PFB_IF_RX_CFG_GPR_REG,
};

static unsigned long WAN50_IF_RX_CONFIG_ADDRS[] =
{
    0x802d0400,
};

const ru_block_rec WAN50_IF_RX_CONFIG_BLOCK = 
{
    "WAN50_IF_RX_CONFIG",
    WAN50_IF_RX_CONFIG_ADDRS,
    1,
    2,
    WAN50_IF_RX_CONFIG_REGS
};

/* End of file PFBWAN50_IF_RX_CONFIG.c */
