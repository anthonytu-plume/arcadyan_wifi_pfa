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


#include "XRDP_ALL_RNR_PRED_AG.h"

/******************************************************************************
 * Register: NAME: ALL_RNR_PRED_MEM_ENTRY, TYPE: Type_RCQ_PRED_PRED_MEM_ENTRY
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: PRED_MEM *****/
const ru_field_rec ALL_RNR_PRED_MEM_ENTRY_PRED_MEM_FIELD =
{
    "PRED_MEM",
#if RU_INCLUDE_DESC
    "",
    "MEM_PRED_MAIN\n",
#endif
    { ALL_RNR_PRED_MEM_ENTRY_PRED_MEM_FIELD_MASK },
    { ALL_RNR_PRED_MEM_ENTRY_PRED_MEM_FIELD_WIDTH },
    { ALL_RNR_PRED_MEM_ENTRY_PRED_MEM_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *ALL_RNR_PRED_MEM_ENTRY_FIELDS[] =
{
    &ALL_RNR_PRED_MEM_ENTRY_PRED_MEM_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: ALL_RNR_PRED_MEM_ENTRY *****/
const ru_reg_rec ALL_RNR_PRED_MEM_ENTRY_REG =
{
    "MEM_ENTRY",
#if RU_INCLUDE_DESC
    "PREDICTION_MEMORY_CORE 0..511 Register",
    "Prediction memory MAIN core\n",
#endif
    32,
    { ALL_RNR_PRED_MEM_ENTRY_REG_OFFSET },
    { ALL_RNR_PRED_MEM_ENTRY_REG_RAM_CNT, 4 },
    { 0, 0 },
    152,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    ALL_RNR_PRED_MEM_ENTRY_FIELDS,
#endif
};

unsigned long ALL_RNR_PRED_ADDRS[] =
{
    0xDBC14000,
    0xDBC34000,
    0xDBC54000,
    0xDBC74000,
    0xDBC94000,
    0xDBE14000,
    0xDBE34000,
    0xDBE54000,
    0xDBE74000,
    0xDBE94000,
    0xDA014000,
    0xDA034000,
};

static const ru_reg_rec *ALL_RNR_PRED_REGS[] =
{
    &ALL_RNR_PRED_MEM_ENTRY_REG,
};

const ru_block_rec ALL_RNR_PRED_BLOCK =
{
    "ALL_RNR_PRED",
#if RU_INCLUDE_SIZE
    { 0x00000800 },
#endif
    { ALL_RNR_PRED_ADDRS },
    { 12 },
    1,
    ALL_RNR_PRED_REGS,
};
