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
 * Field: WAN50_DBG_PFB_DBG_FIFO_STATUS_ING_FULL
 ******************************************************************************/
const ru_field_rec WAN50_DBG_PFB_DBG_FIFO_STATUS_ING_FULL_FIELD =
{
    "ING_FULL",
#if RU_INCLUDE_DESC
    "ING_FULL",
    "ingress FIFO full status",
#endif
    WAN50_DBG_PFB_DBG_FIFO_STATUS_ING_FULL_FIELD_MASK,
    0,
    WAN50_DBG_PFB_DBG_FIFO_STATUS_ING_FULL_FIELD_WIDTH,
    WAN50_DBG_PFB_DBG_FIFO_STATUS_ING_FULL_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: WAN50_DBG_PFB_DBG_FIFO_STATUS_ING_EMPTY
 ******************************************************************************/
const ru_field_rec WAN50_DBG_PFB_DBG_FIFO_STATUS_ING_EMPTY_FIELD =
{
    "ING_EMPTY",
#if RU_INCLUDE_DESC
    "ING_EMPTY",
    "ingress FIFO empty status",
#endif
    WAN50_DBG_PFB_DBG_FIFO_STATUS_ING_EMPTY_FIELD_MASK,
    0,
    WAN50_DBG_PFB_DBG_FIFO_STATUS_ING_EMPTY_FIELD_WIDTH,
    WAN50_DBG_PFB_DBG_FIFO_STATUS_ING_EMPTY_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: WAN50_DBG_PFB_DBG_FIFO_STATUS_EGR_FULL
 ******************************************************************************/
const ru_field_rec WAN50_DBG_PFB_DBG_FIFO_STATUS_EGR_FULL_FIELD =
{
    "EGR_FULL",
#if RU_INCLUDE_DESC
    "EGR_FULL",
    "egress FIFO full status",
#endif
    WAN50_DBG_PFB_DBG_FIFO_STATUS_EGR_FULL_FIELD_MASK,
    0,
    WAN50_DBG_PFB_DBG_FIFO_STATUS_EGR_FULL_FIELD_WIDTH,
    WAN50_DBG_PFB_DBG_FIFO_STATUS_EGR_FULL_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: WAN50_DBG_PFB_DBG_FIFO_STATUS_EGR_EMPTY
 ******************************************************************************/
const ru_field_rec WAN50_DBG_PFB_DBG_FIFO_STATUS_EGR_EMPTY_FIELD =
{
    "EGR_EMPTY",
#if RU_INCLUDE_DESC
    "EGR_EMPTY",
    "egress FIFO empty status",
#endif
    WAN50_DBG_PFB_DBG_FIFO_STATUS_EGR_EMPTY_FIELD_MASK,
    0,
    WAN50_DBG_PFB_DBG_FIFO_STATUS_EGR_EMPTY_FIELD_WIDTH,
    WAN50_DBG_PFB_DBG_FIFO_STATUS_EGR_EMPTY_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: WAN50_DBG_PFB_DBG_INGRESS_USED_WORDS_USED_WORDS
 ******************************************************************************/
const ru_field_rec WAN50_DBG_PFB_DBG_INGRESS_USED_WORDS_USED_WORDS_FIELD =
{
    "USED_WORDS",
#if RU_INCLUDE_DESC
    "USED_WORDS",
    "USED_WORDS",
#endif
    WAN50_DBG_PFB_DBG_INGRESS_USED_WORDS_USED_WORDS_FIELD_MASK,
    0,
    WAN50_DBG_PFB_DBG_INGRESS_USED_WORDS_USED_WORDS_FIELD_WIDTH,
    WAN50_DBG_PFB_DBG_INGRESS_USED_WORDS_USED_WORDS_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: WAN50_DBG_PFB_DBG_EGRESS_USED_WORDS_USED_WORDS
 ******************************************************************************/
const ru_field_rec WAN50_DBG_PFB_DBG_EGRESS_USED_WORDS_USED_WORDS_FIELD =
{
    "USED_WORDS",
#if RU_INCLUDE_DESC
    "USED_WORDS",
    "USED_WORDS",
#endif
    WAN50_DBG_PFB_DBG_EGRESS_USED_WORDS_USED_WORDS_FIELD_MASK,
    0,
    WAN50_DBG_PFB_DBG_EGRESS_USED_WORDS_USED_WORDS_FIELD_WIDTH,
    WAN50_DBG_PFB_DBG_EGRESS_USED_WORDS_USED_WORDS_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: WAN50_DBG_PFB_DBG_INGRESS_BB_MSG_TRANS_BB_MSG_TRANS
 ******************************************************************************/
const ru_field_rec WAN50_DBG_PFB_DBG_INGRESS_BB_MSG_TRANS_BB_MSG_TRANS_FIELD =
{
    "BB_MSG_TRANS",
#if RU_INCLUDE_DESC
    "BB_MSG_TRANS",
    "BB_MSG_TRANS",
#endif
    WAN50_DBG_PFB_DBG_INGRESS_BB_MSG_TRANS_BB_MSG_TRANS_FIELD_MASK,
    0,
    WAN50_DBG_PFB_DBG_INGRESS_BB_MSG_TRANS_BB_MSG_TRANS_FIELD_WIDTH,
    WAN50_DBG_PFB_DBG_INGRESS_BB_MSG_TRANS_BB_MSG_TRANS_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: WAN50_DBG_PFB_DBG_EGRESS_BB_MSG_TRANS_BB_MSG_TRANS
 ******************************************************************************/
const ru_field_rec WAN50_DBG_PFB_DBG_EGRESS_BB_MSG_TRANS_BB_MSG_TRANS_FIELD =
{
    "BB_MSG_TRANS",
#if RU_INCLUDE_DESC
    "BB_MSG_TRANS",
    "BB_MSG_TRANS",
#endif
    WAN50_DBG_PFB_DBG_EGRESS_BB_MSG_TRANS_BB_MSG_TRANS_FIELD_MASK,
    0,
    WAN50_DBG_PFB_DBG_EGRESS_BB_MSG_TRANS_BB_MSG_TRANS_FIELD_WIDTH,
    WAN50_DBG_PFB_DBG_EGRESS_BB_MSG_TRANS_BB_MSG_TRANS_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: WAN50_DBG_PFB_DBG_INGRESS_CREDIT_CNT_INGRESS_CREDIT_CNT
 ******************************************************************************/
const ru_field_rec WAN50_DBG_PFB_DBG_INGRESS_CREDIT_CNT_INGRESS_CREDIT_CNT_FIELD =
{
    "INGRESS_CREDIT_CNT",
#if RU_INCLUDE_DESC
    "INGRESS_CREDIT_CNT",
    "INGRESS_CREDIT_CNT",
#endif
    WAN50_DBG_PFB_DBG_INGRESS_CREDIT_CNT_INGRESS_CREDIT_CNT_FIELD_MASK,
    0,
    WAN50_DBG_PFB_DBG_INGRESS_CREDIT_CNT_INGRESS_CREDIT_CNT_FIELD_WIDTH,
    WAN50_DBG_PFB_DBG_INGRESS_CREDIT_CNT_INGRESS_CREDIT_CNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

#endif /* RU_INCLUDE_FIELD_DB */

/******************************************************************************
 * Register: WAN50_DBG_PFB_DBG_FIFO_STATUS
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN50_DBG_PFB_DBG_FIFO_STATUS_FIELDS[] =
{
    &WAN50_DBG_PFB_DBG_FIFO_STATUS_ING_FULL_FIELD,
    &WAN50_DBG_PFB_DBG_FIFO_STATUS_ING_EMPTY_FIELD,
    &WAN50_DBG_PFB_DBG_FIFO_STATUS_EGR_FULL_FIELD,
    &WAN50_DBG_PFB_DBG_FIFO_STATUS_EGR_EMPTY_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN50_DBG_PFB_DBG_FIFO_STATUS_REG = 
{
    "PFB_DBG_FIFO_STATUS",
#if RU_INCLUDE_DESC
    "FIFO_STATUS Register",
    "bit per full/empty ingress/egress",
#endif
    WAN50_DBG_PFB_DBG_FIFO_STATUS_REG_OFFSET,
    0,
    0,
    6,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    4,
    WAN50_DBG_PFB_DBG_FIFO_STATUS_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN50_DBG_PFB_DBG_INGRESS_USED_WORDS
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN50_DBG_PFB_DBG_INGRESS_USED_WORDS_FIELDS[] =
{
    &WAN50_DBG_PFB_DBG_INGRESS_USED_WORDS_USED_WORDS_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN50_DBG_PFB_DBG_INGRESS_USED_WORDS_REG = 
{
    "PFB_DBG_INGRESS_USED_WORDS",
#if RU_INCLUDE_DESC
    "INGRESS_USED_WORDS %i Register",
    "ingress used words. occupied entries in ingress FIFO",
#endif
    WAN50_DBG_PFB_DBG_INGRESS_USED_WORDS_REG_OFFSET,
    WAN50_DBG_PFB_DBG_INGRESS_USED_WORDS_REG_RAM_CNT,
    4,
    7,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN50_DBG_PFB_DBG_INGRESS_USED_WORDS_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN50_DBG_PFB_DBG_EGRESS_USED_WORDS
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN50_DBG_PFB_DBG_EGRESS_USED_WORDS_FIELDS[] =
{
    &WAN50_DBG_PFB_DBG_EGRESS_USED_WORDS_USED_WORDS_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN50_DBG_PFB_DBG_EGRESS_USED_WORDS_REG = 
{
    "PFB_DBG_EGRESS_USED_WORDS",
#if RU_INCLUDE_DESC
    "EGRESS_USED_WORDS %i Register",
    "egress used words. occupied entries in egress FIFO",
#endif
    WAN50_DBG_PFB_DBG_EGRESS_USED_WORDS_REG_OFFSET,
    WAN50_DBG_PFB_DBG_EGRESS_USED_WORDS_REG_RAM_CNT,
    4,
    8,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN50_DBG_PFB_DBG_EGRESS_USED_WORDS_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN50_DBG_PFB_DBG_INGRESS_BB_MSG_TRANS
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN50_DBG_PFB_DBG_INGRESS_BB_MSG_TRANS_FIELDS[] =
{
    &WAN50_DBG_PFB_DBG_INGRESS_BB_MSG_TRANS_BB_MSG_TRANS_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN50_DBG_PFB_DBG_INGRESS_BB_MSG_TRANS_REG = 
{
    "PFB_DBG_INGRESS_BB_MSG_TRANS",
#if RU_INCLUDE_DESC
    "INGRESS_BB_MSG_TRANS %i Register",
    "ingress bb msg transmitted."
    "saturates at 32hFFFF_FFFF_FFFF_FFFF."
    "cleared on read",
#endif
    WAN50_DBG_PFB_DBG_INGRESS_BB_MSG_TRANS_REG_OFFSET,
    WAN50_DBG_PFB_DBG_INGRESS_BB_MSG_TRANS_REG_RAM_CNT,
    4,
    9,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN50_DBG_PFB_DBG_INGRESS_BB_MSG_TRANS_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN50_DBG_PFB_DBG_EGRESS_BB_MSG_TRANS
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN50_DBG_PFB_DBG_EGRESS_BB_MSG_TRANS_FIELDS[] =
{
    &WAN50_DBG_PFB_DBG_EGRESS_BB_MSG_TRANS_BB_MSG_TRANS_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN50_DBG_PFB_DBG_EGRESS_BB_MSG_TRANS_REG = 
{
    "PFB_DBG_EGRESS_BB_MSG_TRANS",
#if RU_INCLUDE_DESC
    "EGRESS_BB_MSG_TRANS %i Register",
    "egress bb messages received."
    "saturates at 32hFFFF_FFFF_FFFF_FFFF."
    "cleared on read",
#endif
    WAN50_DBG_PFB_DBG_EGRESS_BB_MSG_TRANS_REG_OFFSET,
    WAN50_DBG_PFB_DBG_EGRESS_BB_MSG_TRANS_REG_RAM_CNT,
    4,
    10,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN50_DBG_PFB_DBG_EGRESS_BB_MSG_TRANS_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN50_DBG_PFB_DBG_INGRESS_CREDIT_CNT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN50_DBG_PFB_DBG_INGRESS_CREDIT_CNT_FIELDS[] =
{
    &WAN50_DBG_PFB_DBG_INGRESS_CREDIT_CNT_INGRESS_CREDIT_CNT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN50_DBG_PFB_DBG_INGRESS_CREDIT_CNT_REG = 
{
    "PFB_DBG_INGRESS_CREDIT_CNT",
#if RU_INCLUDE_DESC
    "INGRESS_CREDIT_CNT %i Register",
    "number of credits in ingress FIFO."
    "credit = bb_transaction = 8B+sideband",
#endif
    WAN50_DBG_PFB_DBG_INGRESS_CREDIT_CNT_REG_OFFSET,
    WAN50_DBG_PFB_DBG_INGRESS_CREDIT_CNT_REG_RAM_CNT,
    4,
    11,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN50_DBG_PFB_DBG_INGRESS_CREDIT_CNT_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Block: WAN50_DBG
 ******************************************************************************/
static const ru_reg_rec *WAN50_DBG_REGS[] =
{
    &WAN50_DBG_PFB_DBG_FIFO_STATUS_REG,
    &WAN50_DBG_PFB_DBG_INGRESS_USED_WORDS_REG,
    &WAN50_DBG_PFB_DBG_EGRESS_USED_WORDS_REG,
    &WAN50_DBG_PFB_DBG_INGRESS_BB_MSG_TRANS_REG,
    &WAN50_DBG_PFB_DBG_EGRESS_BB_MSG_TRANS_REG,
    &WAN50_DBG_PFB_DBG_INGRESS_CREDIT_CNT_REG,
};

static unsigned long WAN50_DBG_ADDRS[] =
{
    0x80210600,
};

const ru_block_rec WAN50_DBG_BLOCK = 
{
    "WAN50_DBG",
    WAN50_DBG_ADDRS,
    1,
    6,
    WAN50_DBG_REGS
};

/* End of file PFBWAN50_DBG.c */
