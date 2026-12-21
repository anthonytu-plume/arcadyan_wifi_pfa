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
 * Field: XLIF1_RX_FLOW_CONTROL_COSMAP_EN_PFC_EN
 ******************************************************************************/
const ru_field_rec XLIF1_RX_FLOW_CONTROL_COSMAP_EN_PFC_EN_FIELD =
{
    "PFC_EN",
#if RU_INCLUDE_DESC
    "PFC_en",
    "PFC_EN",
#endif
    XLIF1_RX_FLOW_CONTROL_COSMAP_EN_PFC_EN_FIELD_MASK,
    0,
    XLIF1_RX_FLOW_CONTROL_COSMAP_EN_PFC_EN_FIELD_WIDTH,
    XLIF1_RX_FLOW_CONTROL_COSMAP_EN_PFC_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XLIF1_RX_FLOW_CONTROL_COSMAP_EN_RESERVED0
 ******************************************************************************/
const ru_field_rec XLIF1_RX_FLOW_CONTROL_COSMAP_EN_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XLIF1_RX_FLOW_CONTROL_COSMAP_EN_RESERVED0_FIELD_MASK,
    0,
    XLIF1_RX_FLOW_CONTROL_COSMAP_EN_RESERVED0_FIELD_WIDTH,
    XLIF1_RX_FLOW_CONTROL_COSMAP_EN_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XLIF1_RX_FLOW_CONTROL_COSMAP_EN_LLFC_EN
 ******************************************************************************/
const ru_field_rec XLIF1_RX_FLOW_CONTROL_COSMAP_EN_LLFC_EN_FIELD =
{
    "LLFC_EN",
#if RU_INCLUDE_DESC
    "LLFC_en",
    "LLFC_en",
#endif
    XLIF1_RX_FLOW_CONTROL_COSMAP_EN_LLFC_EN_FIELD_MASK,
    0,
    XLIF1_RX_FLOW_CONTROL_COSMAP_EN_LLFC_EN_FIELD_WIDTH,
    XLIF1_RX_FLOW_CONTROL_COSMAP_EN_LLFC_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XLIF1_RX_FLOW_CONTROL_COSMAP_EN_RESERVED1
 ******************************************************************************/
const ru_field_rec XLIF1_RX_FLOW_CONTROL_COSMAP_EN_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XLIF1_RX_FLOW_CONTROL_COSMAP_EN_RESERVED1_FIELD_MASK,
    0,
    XLIF1_RX_FLOW_CONTROL_COSMAP_EN_RESERVED1_FIELD_WIDTH,
    XLIF1_RX_FLOW_CONTROL_COSMAP_EN_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XLIF1_RX_FLOW_CONTROL_COSMAP_VALUE
 ******************************************************************************/
const ru_field_rec XLIF1_RX_FLOW_CONTROL_COSMAP_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "Value",
    "value",
#endif
    XLIF1_RX_FLOW_CONTROL_COSMAP_VALUE_FIELD_MASK,
    0,
    XLIF1_RX_FLOW_CONTROL_COSMAP_VALUE_FIELD_WIDTH,
    XLIF1_RX_FLOW_CONTROL_COSMAP_VALUE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: XLIF1_RX_FLOW_CONTROL_COSMAP_RESERVED0
 ******************************************************************************/
const ru_field_rec XLIF1_RX_FLOW_CONTROL_COSMAP_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    XLIF1_RX_FLOW_CONTROL_COSMAP_RESERVED0_FIELD_MASK,
    0,
    XLIF1_RX_FLOW_CONTROL_COSMAP_RESERVED0_FIELD_WIDTH,
    XLIF1_RX_FLOW_CONTROL_COSMAP_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

#endif /* RU_INCLUDE_FIELD_DB */

/******************************************************************************
 * Register: XLIF1_RX_FLOW_CONTROL_COSMAP_EN
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XLIF1_RX_FLOW_CONTROL_COSMAP_EN_FIELDS[] =
{
    &XLIF1_RX_FLOW_CONTROL_COSMAP_EN_PFC_EN_FIELD,
    &XLIF1_RX_FLOW_CONTROL_COSMAP_EN_RESERVED0_FIELD,
    &XLIF1_RX_FLOW_CONTROL_COSMAP_EN_LLFC_EN_FIELD,
    &XLIF1_RX_FLOW_CONTROL_COSMAP_EN_RESERVED1_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XLIF1_RX_FLOW_CONTROL_COSMAP_EN_REG = 
{
    "COSMAP_EN",
#if RU_INCLUDE_DESC
    "COSMAP_EN Register",
    ".",
#endif
    XLIF1_RX_FLOW_CONTROL_COSMAP_EN_REG_OFFSET,
    0,
    0,
    1078,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    4,
    XLIF1_RX_FLOW_CONTROL_COSMAP_EN_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Register: XLIF1_RX_FLOW_CONTROL_COSMAP
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *XLIF1_RX_FLOW_CONTROL_COSMAP_FIELDS[] =
{
    &XLIF1_RX_FLOW_CONTROL_COSMAP_VALUE_FIELD,
    &XLIF1_RX_FLOW_CONTROL_COSMAP_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec XLIF1_RX_FLOW_CONTROL_COSMAP_REG = 
{
    "COSMAP",
#if RU_INCLUDE_DESC
    "COSMAP Register",
    ".",
#endif
    XLIF1_RX_FLOW_CONTROL_COSMAP_REG_OFFSET,
    0,
    0,
    1079,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    XLIF1_RX_FLOW_CONTROL_COSMAP_FIELDS
#endif /* RU_INCLUDE_FIELD_DB */
};

/******************************************************************************
 * Block: XLIF1_RX_FLOW_CONTROL
 ******************************************************************************/
static const ru_reg_rec *XLIF1_RX_FLOW_CONTROL_REGS[] =
{
    &XLIF1_RX_FLOW_CONTROL_COSMAP_EN_REG,
    &XLIF1_RX_FLOW_CONTROL_COSMAP_REG,
};

unsigned long XLIF1_RX_FLOW_CONTROL_ADDRS[] =
{
    0x828b2820,
    0x828b2a20,
    0x828b2c20,
    0x828b2e20,
};

const ru_block_rec XLIF1_RX_FLOW_CONTROL_BLOCK = 
{
    "XLIF1_RX_FLOW_CONTROL",
    XLIF1_RX_FLOW_CONTROL_ADDRS,
    4,
    2,
    XLIF1_RX_FLOW_CONTROL_REGS
};

/* End of file XRDP_XLIF1_RX_FLOW_CONTROL.c */
