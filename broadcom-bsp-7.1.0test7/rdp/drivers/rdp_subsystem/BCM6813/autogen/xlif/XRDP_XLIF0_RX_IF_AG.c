/*
   Copyright (c) 2015 Broadcom
   All Rights Reserved

    <:label-BRCM:2015:DUAL/GPL:standard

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
 * Field: XLIF0_RX_IF_IF_DIS_DISABLE
 ******************************************************************************/
const ru_field_rec XLIF0_RX_IF_IF_DIS_DISABLE_FIELD =
{
    "DISABLE",
#if RU_INCLUDE_DESC
    "Disable",
    "Disable",
#endif
    XLIF0_RX_IF_IF_DIS_DISABLE_FIELD_MASK,
    0,
    XLIF0_RX_IF_IF_DIS_DISABLE_FIELD_WIDTH,
    XLIF0_RX_IF_IF_DIS_DISABLE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XLIF0_RX_IF_IF_DIS_RESERVED0
 ******************************************************************************/
const ru_field_rec XLIF0_RX_IF_IF_DIS_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XLIF0_RX_IF_IF_DIS_RESERVED0_FIELD_MASK,
    0,
    XLIF0_RX_IF_IF_DIS_RESERVED0_FIELD_WIDTH,
    XLIF0_RX_IF_IF_DIS_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XLIF0_RX_IF_OFLW_FLAG_OFLW
 ******************************************************************************/
const ru_field_rec XLIF0_RX_IF_OFLW_FLAG_OFLW_FIELD =
{
    "OFLW",
#if RU_INCLUDE_DESC
    "Overflow",
    "Overflow",
#endif
    XLIF0_RX_IF_OFLW_FLAG_OFLW_FIELD_MASK,
    0,
    XLIF0_RX_IF_OFLW_FLAG_OFLW_FIELD_WIDTH,
    XLIF0_RX_IF_OFLW_FLAG_OFLW_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: XLIF0_RX_IF_OFLW_FLAG_RESERVED0
 ******************************************************************************/
const ru_field_rec XLIF0_RX_IF_OFLW_FLAG_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XLIF0_RX_IF_OFLW_FLAG_RESERVED0_FIELD_MASK,
    0,
    XLIF0_RX_IF_OFLW_FLAG_RESERVED0_FIELD_WIDTH,
    XLIF0_RX_IF_OFLW_FLAG_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: XLIF0_RX_IF_ERR_FLAG_ERR
 ******************************************************************************/
const ru_field_rec XLIF0_RX_IF_ERR_FLAG_ERR_FIELD =
{
    "ERR",
#if RU_INCLUDE_DESC
    "Error",
    "Error",
#endif
    XLIF0_RX_IF_ERR_FLAG_ERR_FIELD_MASK,
    0,
    XLIF0_RX_IF_ERR_FLAG_ERR_FIELD_WIDTH,
    XLIF0_RX_IF_ERR_FLAG_ERR_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: XLIF0_RX_IF_ERR_FLAG_RESERVED0
 ******************************************************************************/
const ru_field_rec XLIF0_RX_IF_ERR_FLAG_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XLIF0_RX_IF_ERR_FLAG_RESERVED0_FIELD_MASK,
    0,
    XLIF0_RX_IF_ERR_FLAG_RESERVED0_FIELD_WIDTH,
    XLIF0_RX_IF_ERR_FLAG_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

#endif /* RU_INCLUDE_FIELD_DB */

/******************************************************************************
 * Register: XLIF0_RX_IF_IF_DIS
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XLIF0_RX_IF_IF_DIS_FIELDS[] =
{
    &XLIF0_RX_IF_IF_DIS_DISABLE_FIELD,
    &XLIF0_RX_IF_IF_DIS_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XLIF0_RX_IF_IF_DIS_REG = 
{
    "IF_DIS",
#if RU_INCLUDE_DESC
    "INTERFACE_DISABLE Register",
    "Interface_Disable",
#endif
    XLIF0_RX_IF_IF_DIS_REG_OFFSET,
    0,
    0,
    1058,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    XLIF0_RX_IF_IF_DIS_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: XLIF0_RX_IF_OFLW_FLAG
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XLIF0_RX_IF_OFLW_FLAG_FIELDS[] =
{
    &XLIF0_RX_IF_OFLW_FLAG_OFLW_FIELD,
    &XLIF0_RX_IF_OFLW_FLAG_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XLIF0_RX_IF_OFLW_FLAG_REG = 
{
    "OFLW_FLAG",
#if RU_INCLUDE_DESC
    "OVRFLOW_FLAG Register",
    "Indicate an overflow event (data valid while FIFO is full)."
    "read clear",
#endif
    XLIF0_RX_IF_OFLW_FLAG_REG_OFFSET,
    0,
    0,
    1059,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    XLIF0_RX_IF_OFLW_FLAG_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: XLIF0_RX_IF_ERR_FLAG
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XLIF0_RX_IF_ERR_FLAG_FIELDS[] =
{
    &XLIF0_RX_IF_ERR_FLAG_ERR_FIELD,
    &XLIF0_RX_IF_ERR_FLAG_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XLIF0_RX_IF_ERR_FLAG_REG = 
{
    "ERR_FLAG",
#if RU_INCLUDE_DESC
    "PROTOCOL_ERR Register",
    "Indicate RX protocol Error."
    "read clear",
#endif
    XLIF0_RX_IF_ERR_FLAG_REG_OFFSET,
    0,
    0,
    1060,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    XLIF0_RX_IF_ERR_FLAG_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Block: XLIF0_RX_IF
 ******************************************************************************/
static const ru_reg_rec *XLIF0_RX_IF_REGS[] =
{
    &XLIF0_RX_IF_IF_DIS_REG,
    &XLIF0_RX_IF_OFLW_FLAG_REG,
    &XLIF0_RX_IF_ERR_FLAG_REG,
};

unsigned long XLIF0_RX_IF_ADDRS[] =
{
    0x828b2000,
    0x828b2200,
    0x828b2400,
    0x828b2600,
};

const ru_block_rec XLIF0_RX_IF_BLOCK = 
{
    "XLIF0_RX_IF",
    XLIF0_RX_IF_ADDRS,
    4,
    3,
    XLIF0_RX_IF_REGS
};

/* End of file XRDP_XLIF0_RX_IF.c */
