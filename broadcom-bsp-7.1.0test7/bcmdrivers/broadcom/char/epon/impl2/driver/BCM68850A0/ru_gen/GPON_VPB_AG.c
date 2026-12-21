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
 * Field: GPON_VPB_ADDR_VPB_RESET_RESERVED0
 ******************************************************************************/
const ru_field_rec GPON_VPB_ADDR_VPB_RESET_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    GPON_VPB_ADDR_VPB_RESET_RESERVED0_FIELD_MASK,
    0,
    GPON_VPB_ADDR_VPB_RESET_RESERVED0_FIELD_WIDTH,
    GPON_VPB_ADDR_VPB_RESET_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: GPON_VPB_ADDR_VPB_RESET_NOTCLKPRGRST
 ******************************************************************************/
const ru_field_rec GPON_VPB_ADDR_VPB_RESET_NOTCLKPRGRST_FIELD =
{
    "NOTCLKPRGRST",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    GPON_VPB_ADDR_VPB_RESET_NOTCLKPRGRST_FIELD_MASK,
    0,
    GPON_VPB_ADDR_VPB_RESET_NOTCLKPRGRST_FIELD_WIDTH,
    GPON_VPB_ADDR_VPB_RESET_NOTCLKPRGRST_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: GPON_VPB_ADDR_VPB_RESET_NOTNCORST
 ******************************************************************************/
const ru_field_rec GPON_VPB_ADDR_VPB_RESET_NOTNCORST_FIELD =
{
    "NOTNCORST",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    GPON_VPB_ADDR_VPB_RESET_NOTNCORST_FIELD_MASK,
    0,
    GPON_VPB_ADDR_VPB_RESET_NOTNCORST_FIELD_WIDTH,
    GPON_VPB_ADDR_VPB_RESET_NOTNCORST_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

#endif /* RU_INCLUDE_FIELD_DB */

/******************************************************************************
 * Register: GPON_VPB_ADDR_VPB_RESET
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *GPON_VPB_ADDR_VPB_RESET_FIELDS[] =
{
    &GPON_VPB_ADDR_VPB_RESET_RESERVED0_FIELD,
    &GPON_VPB_ADDR_VPB_RESET_NOTCLKPRGRST_FIELD,
    &GPON_VPB_ADDR_VPB_RESET_NOTNCORST_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec GPON_VPB_ADDR_VPB_RESET_REG = 
{
    "ADDR_VPB_RESET",
#if RU_INCLUDE_DESC
    "ADDR_VPB_RESET Register",
    "",
#endif
    GPON_VPB_ADDR_VPB_RESET_REG_OFFSET,
    0,
    0,
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    GPON_VPB_ADDR_VPB_RESET_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Block: GPON_VPB
 ******************************************************************************/
static const ru_reg_rec *GPON_VPB_REGS[] =
{
    &GPON_VPB_ADDR_VPB_RESET_REG,
};

static unsigned long GPON_VPB_ADDRS[] =
{
    0x802e0000,
};

const ru_block_rec GPON_VPB_BLOCK = 
{
    "GPON_VPB",
    GPON_VPB_ADDRS,
    1,
    1,
    GPON_VPB_REGS
};

/* End of file GPON_VPB.c */
