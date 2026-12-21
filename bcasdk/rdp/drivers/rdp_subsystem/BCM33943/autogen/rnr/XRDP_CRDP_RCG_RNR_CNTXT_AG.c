/*
   Copyright (c) 2026 Broadcom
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


#include "XRDP_CRDP_RCG_RNR_CNTXT_AG.h"

/******************************************************************************
 * Register: NAME: CRDP_RCG_RNR_CNTXT_MEM_ENTRY, TYPE: Type_RCQ_CNTXT_CNTXT_MEM_ENTRY
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: CONTEXT_ENTRY *****/
const ru_field_rec CRDP_RCG_RNR_CNTXT_MEM_ENTRY_CONTEXT_ENTRY_FIELD =
{
    "CONTEXT_ENTRY",
#if RU_INCLUDE_DESC
    "",
    "Context mem entry\n",
#endif
    { CRDP_RCG_RNR_CNTXT_MEM_ENTRY_CONTEXT_ENTRY_FIELD_MASK },
    { CRDP_RCG_RNR_CNTXT_MEM_ENTRY_CONTEXT_ENTRY_FIELD_WIDTH },
    { CRDP_RCG_RNR_CNTXT_MEM_ENTRY_CONTEXT_ENTRY_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *CRDP_RCG_RNR_CNTXT_MEM_ENTRY_FIELDS[] =
{
    &CRDP_RCG_RNR_CNTXT_MEM_ENTRY_CONTEXT_ENTRY_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: CRDP_RCG_RNR_CNTXT_MEM_ENTRY *****/
const ru_reg_rec CRDP_RCG_RNR_CNTXT_MEM_ENTRY_REG =
{
    "MEM_ENTRY",
#if RU_INCLUDE_DESC
    "CONTEXT_MEM_ENTRY 0..511 Register",
    "Context mem entry\n",
#endif
    32,
    { CRDP_RCG_RNR_CNTXT_MEM_ENTRY_REG_OFFSET },
    { CRDP_RCG_RNR_CNTXT_MEM_ENTRY_REG_RAM_CNT, 4 },
    { 0, 0 },
    1384,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    CRDP_RCG_RNR_CNTXT_MEM_ENTRY_FIELDS,
#endif
};

unsigned long CRDP_RCG_RNR_CNTXT_ADDRS[] =
{
    0xDBC10000,
    0xDBC30000,
    0xDBC50000,
    0xDBC70000,
    0xDBC90000,
    0xDBE10000,
    0xDBE30000,
    0xDBE50000,
    0xDBE70000,
    0xDBE90000,
};

static const ru_reg_rec *CRDP_RCG_RNR_CNTXT_REGS[] =
{
    &CRDP_RCG_RNR_CNTXT_MEM_ENTRY_REG,
};

const ru_block_rec CRDP_RCG_RNR_CNTXT_BLOCK =
{
    "CRDP_RCG_RNR_CNTXT",
#if RU_INCLUDE_SIZE
    { 0x00000800 },
#endif
    { CRDP_RCG_RNR_CNTXT_ADDRS },
    { 10 },
    1,
    CRDP_RCG_RNR_CNTXT_REGS,
};
