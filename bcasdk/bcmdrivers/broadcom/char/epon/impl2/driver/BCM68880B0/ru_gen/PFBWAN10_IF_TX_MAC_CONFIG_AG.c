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
 * Field: WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_MACTYPE_PROTOCOL
 ******************************************************************************/
const ru_field_rec WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_MACTYPE_PROTOCOL_FIELD =
{
    "PROTOCOL",
#if RU_INCLUDE_DESC
    "protocol",
    "itu_or_ieee",
#endif
    WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_MACTYPE_PROTOCOL_FIELD_MASK,
    0,
    WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_MACTYPE_PROTOCOL_FIELD_WIDTH,
    WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_MACTYPE_PROTOCOL_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_MACTYPE_RATE
 ******************************************************************************/
const ru_field_rec WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_MACTYPE_RATE_FIELD =
{
    "RATE",
#if RU_INCLUDE_DESC
    "rate",
    "1/10 or 25/50G",
#endif
    WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_MACTYPE_RATE_FIELD_MASK,
    0,
    WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_MACTYPE_RATE_FIELD_WIDTH,
    WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_MACTYPE_RATE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_MACTYPE_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_MACTYPE_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_MACTYPE_RESERVED0_FIELD_MASK,
    0,
    WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_MACTYPE_RESERVED0_FIELD_WIDTH,
    WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_MACTYPE_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_FECRDTTHR_DATA_THR
 ******************************************************************************/
const ru_field_rec WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_FECRDTTHR_DATA_THR_FIELD =
{
    "DATA_THR",
#if RU_INCLUDE_DESC
    "data_credit_thr",
    "fe data credits threshold. If the credit counter per TCONT arrives or crosses this value, a credit message will be sent to the BBH TX",
#endif
    WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_FECRDTTHR_DATA_THR_FIELD_MASK,
    0,
    WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_FECRDTTHR_DATA_THR_FIELD_WIDTH,
    WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_FECRDTTHR_DATA_THR_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_FECRDTTHR_PD_THR
 ******************************************************************************/
const ru_field_rec WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_FECRDTTHR_PD_THR_FIELD =
{
    "PD_THR",
#if RU_INCLUDE_DESC
    "pd_credit_thr",
    "fe pd credits threshold. If the credit counter per TCONT arrives or crosses this value, a credit message will be sent to the BBH TX",
#endif
    WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_FECRDTTHR_PD_THR_FIELD_MASK,
    0,
    WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_FECRDTTHR_PD_THR_FIELD_WIDTH,
    WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_FECRDTTHR_PD_THR_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_FECRDTTIMER_TIMER
 ******************************************************************************/
const ru_field_rec WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_FECRDTTIMER_TIMER_FIELD =
{
    "TIMER",
#if RU_INCLUDE_DESC
    "timer",
    "credit timer in 64 clock cycles resolution",
#endif
    WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_FECRDTTIMER_TIMER_FIELD_MASK,
    0,
    WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_FECRDTTIMER_TIMER_FIELD_WIDTH,
    WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_FECRDTTIMER_TIMER_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_FECRDTTIMER_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_FECRDTTIMER_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_FECRDTTIMER_RESERVED0_FIELD_MASK,
    0,
    WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_FECRDTTIMER_RESERVED0_FIELD_WIDTH,
    WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_FECRDTTIMER_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_ALLOCFILTER_MINTSLOT
 ******************************************************************************/
const ru_field_rec WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_ALLOCFILTER_MINTSLOT_FIELD =
{
    "MINTSLOT",
#if RU_INCLUDE_DESC
    "min_tslot",
    "the minimum alloc size in tslots",
#endif
    WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_ALLOCFILTER_MINTSLOT_FIELD_MASK,
    0,
    WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_ALLOCFILTER_MINTSLOT_FIELD_WIDTH,
    WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_ALLOCFILTER_MINTSLOT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_ALLOCFILTER_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_ALLOCFILTER_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_ALLOCFILTER_RESERVED0_FIELD_MASK,
    0,
    WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_ALLOCFILTER_RESERVED0_FIELD_WIDTH,
    WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_ALLOCFILTER_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_FLUSH_TCONT
 ******************************************************************************/
const ru_field_rec WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_FLUSH_TCONT_FIELD =
{
    "TCONT",
#if RU_INCLUDE_DESC
    "tcont",
    "the tcont to be flushed",
#endif
    WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_FLUSH_TCONT_FIELD_MASK,
    0,
    WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_FLUSH_TCONT_FIELD_WIDTH,
    WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_FLUSH_TCONT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_FLUSH_EN
 ******************************************************************************/
const ru_field_rec WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_FLUSH_EN_FIELD =
{
    "EN",
#if RU_INCLUDE_DESC
    "enable",
    "enable bit."
    "The HW identifies assertion of this bit and will send any pending credit counter of the flushed tcont if there are credits to return",
#endif
    WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_FLUSH_EN_FIELD_MASK,
    0,
    WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_FLUSH_EN_FIELD_WIDTH,
    WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_FLUSH_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_FLUSH_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_FLUSH_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_FLUSH_RESERVED0_FIELD_MASK,
    0,
    WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_FLUSH_RESERVED0_FIELD_WIDTH,
    WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_FLUSH_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

#endif /* RU_INCLUDE_FIELD_DB */

/******************************************************************************
 * Register: WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_MACTYPE
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_MACTYPE_FIELDS[] =
{
    &WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_MACTYPE_PROTOCOL_FIELD,
    &WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_MACTYPE_RATE_FIELD,
    &WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_MACTYPE_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_MACTYPE_REG = 
{
    "WAN_PFB_IF_TX_MAC_CFG_MACTYPE",
#if RU_INCLUDE_DESC
    "MAC_TYPE Register",
    "determines which mac is currently active -"
    "distinction between itu and ieee and their different rates",
#endif
    WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_MACTYPE_REG_OFFSET,
    0,
    0,
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_MACTYPE_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_FECRDTTHR
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_FECRDTTHR_FIELDS[] =
{
    &WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_FECRDTTHR_DATA_THR_FIELD,
    &WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_FECRDTTHR_PD_THR_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_FECRDTTHR_REG = 
{
    "WAN_PFB_IF_TX_MAC_CFG_FECRDTTHR",
#if RU_INCLUDE_DESC
    "FE_CREDIT_MSG_THRESHOLDS Register",
    "thresholds upon how many credits to send an fe credit message from the wan_pfb_if to the bbh tx."
    ""
    "There are two types of fe credits - pd and data, both are per TCONT",
#endif
    WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_FECRDTTHR_REG_OFFSET,
    0,
    0,
    1,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_FECRDTTHR_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_FECRDTTIMER
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_FECRDTTIMER_FIELDS[] =
{
    &WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_FECRDTTIMER_TIMER_FIELD,
    &WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_FECRDTTIMER_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_FECRDTTIMER_REG = 
{
    "WAN_PFB_IF_TX_MAC_CFG_FECRDTTIMER",
#if RU_INCLUDE_DESC
    "FE_CREDIT_TIMER Register",
    "timer in 64 clock cycles resoultion."
    "If there are credits to return and due to the credits threshold not crossed a message was not sent for timer time, a credit message will be sent.",
#endif
    WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_FECRDTTIMER_REG_OFFSET,
    0,
    0,
    2,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_FECRDTTIMER_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_ALLOCFILTER
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_ALLOCFILTER_FIELDS[] =
{
    &WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_ALLOCFILTER_MINTSLOT_FIELD,
    &WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_ALLOCFILTER_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_ALLOCFILTER_REG = 
{
    "WAN_PFB_IF_TX_MAC_CFG_ALLOCFILTER",
#if RU_INCLUDE_DESC
    "ALLOC_MIN_TSLOT_FILTER Register",
    "The mac informs the crdp about its allocs (instead of q_in_burst)."
    "allocation with length below this thresholds will not be forwarded the the crdp",
#endif
    WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_ALLOCFILTER_REG_OFFSET,
    0,
    0,
    3,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_ALLOCFILTER_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_FLUSH
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_FLUSH_FIELDS[] =
{
    &WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_FLUSH_TCONT_FIELD,
    &WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_FLUSH_EN_FIELD,
    &WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_FLUSH_RESERVED0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_FLUSH_REG = 
{
    "WAN_PFB_IF_TX_MAC_CFG_FLUSH",
#if RU_INCLUDE_DESC
    "FLUSH_CFG Register",
    "configurations related to flush of a tcont",
#endif
    WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_FLUSH_REG_OFFSET,
    0,
    0,
    4,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_FLUSH_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Block: WAN10_IF_TX_MAC_CONFIG
 ******************************************************************************/
static const ru_reg_rec *WAN10_IF_TX_MAC_CONFIG_REGS[] =
{
    &WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_MACTYPE_REG,
    &WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_FECRDTTHR_REG,
    &WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_FECRDTTIMER_REG,
    &WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_ALLOCFILTER_REG,
    &WAN10_IF_TX_MAC_CONFIG_WAN_PFB_IF_TX_MAC_CFG_FLUSH_REG,
};

static unsigned long WAN10_IF_TX_MAC_CONFIG_ADDRS[] =
{
    0x801d0800,
};

const ru_block_rec WAN10_IF_TX_MAC_CONFIG_BLOCK = 
{
    "WAN10_IF_TX_MAC_CONFIG",
    WAN10_IF_TX_MAC_CONFIG_ADDRS,
    1,
    5,
    WAN10_IF_TX_MAC_CONFIG_REGS
};

/* End of file PFBWAN10_IF_TX_MAC_CONFIG.c */
