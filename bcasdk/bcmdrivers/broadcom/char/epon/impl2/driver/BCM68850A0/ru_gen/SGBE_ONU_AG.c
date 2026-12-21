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
 * Field: SGBE_ONU_SGBE_ONU_SPARE_CFG_SGBE_TOP_SPARE_REGS
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_SPARE_CFG_SGBE_TOP_SPARE_REGS_FIELD =
{
    "CFG_SGBE_TOP_SPARE_REGS",
#if RU_INCLUDE_DESC
    "",
    "Spare read write register.",
#endif
    SGBE_ONU_SGBE_ONU_SPARE_CFG_SGBE_TOP_SPARE_REGS_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_SPARE_CFG_SGBE_TOP_SPARE_REGS_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_SPARE_CFG_SGBE_TOP_SPARE_REGS_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_SUB_RSTN_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_SUB_RSTN_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_SUB_RSTN_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_SUB_RSTN_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_SUB_RSTN_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_SUB_RSTN_CFG_SGBE_SWITCH_REGS_RSTN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_SUB_RSTN_CFG_SGBE_SWITCH_REGS_RSTN_FIELD =
{
    "CFG_SGBE_SWITCH_REGS_RSTN",
#if RU_INCLUDE_DESC
    "",
    "Reset for regs in sgbe_switch."
    "Active Low.",
#endif
    SGBE_ONU_SGBE_ONU_SUB_RSTN_CFG_SGBE_SWITCH_REGS_RSTN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_SUB_RSTN_CFG_SGBE_SWITCH_REGS_RSTN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_SUB_RSTN_CFG_SGBE_SWITCH_REGS_RSTN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_SW_INT_EN_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_SW_INT_EN_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_SW_INT_EN_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_SW_INT_EN_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_SW_INT_EN_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_SW_INT_EN_CFG_SGBE_TOP_SW_INT
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_SW_INT_EN_CFG_SGBE_TOP_SW_INT_FIELD =
{
    "CFG_SGBE_TOP_SW_INT",
#if RU_INCLUDE_DESC
    "",
    "1 = SW assert level sensitive interrupt to SGBE TOP interrupt"
    "register",
#endif
    SGBE_ONU_SGBE_ONU_SW_INT_EN_CFG_SGBE_TOP_SW_INT_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_SW_INT_EN_CFG_SGBE_TOP_SW_INT_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_SW_INT_EN_CFG_SGBE_TOP_SW_INT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_INT_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_INT_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_INT_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_INT_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_INT_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_INT_SGBE_SWITCH_INT
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_INT_SGBE_SWITCH_INT_FIELD =
{
    "SGBE_SWITCH_INT",
#if RU_INCLUDE_DESC
    "",
    "SGB switch module level interrupt"
    "W1TC register: Writing 1 will clear the register",
#endif
    SGBE_ONU_SGBE_ONU_INT_SGBE_SWITCH_INT_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_INT_SGBE_SWITCH_INT_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_INT_SGBE_SWITCH_INT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_INT_SGBE_TOP_ACK_TIMEOUT_INT
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_INT_SGBE_TOP_ACK_TIMEOUT_INT_FIELD =
{
    "SGBE_TOP_ACK_TIMEOUT_INT",
#if RU_INCLUDE_DESC
    "",
    "SGBE top regs timeout error Interrupt"
    "W1TC register: Writing 1 will clear the register",
#endif
    SGBE_ONU_SGBE_ONU_INT_SGBE_TOP_ACK_TIMEOUT_INT_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_INT_SGBE_TOP_ACK_TIMEOUT_INT_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_INT_SGBE_TOP_ACK_TIMEOUT_INT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_INT_SGBE_TOP_REGS_ERR_INT
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_INT_SGBE_TOP_REGS_ERR_INT_FIELD =
{
    "SGBE_TOP_REGS_ERR_INT",
#if RU_INCLUDE_DESC
    "",
    "SGBE top regs error Interrupt"
    "W1TC register: Writing 1 will clear the register",
#endif
    SGBE_ONU_SGBE_ONU_INT_SGBE_TOP_REGS_ERR_INT_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_INT_SGBE_TOP_REGS_ERR_INT_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_INT_SGBE_TOP_REGS_ERR_INT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_INT_SGBE_TOP_SW_INT
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_INT_SGBE_TOP_SW_INT_FIELD =
{
    "SGBE_TOP_SW_INT",
#if RU_INCLUDE_DESC
    "",
    "SGBE SW generated interrupt"
    "W1TC register: Writing 1 will clear the register",
#endif
    SGBE_ONU_SGBE_ONU_INT_SGBE_TOP_SW_INT_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_INT_SGBE_TOP_SW_INT_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_INT_SGBE_TOP_SW_INT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_INT_EN_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_INT_EN_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_INT_EN_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_INT_EN_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_INT_EN_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_INT_EN_SGBE_SWITCH_INT_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_INT_EN_SGBE_SWITCH_INT_EN_FIELD =
{
    "SGBE_SWITCH_INT_EN",
#if RU_INCLUDE_DESC
    "",
    "1 = Enable the interrupt",
#endif
    SGBE_ONU_SGBE_ONU_INT_EN_SGBE_SWITCH_INT_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_INT_EN_SGBE_SWITCH_INT_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_INT_EN_SGBE_SWITCH_INT_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_INT_EN_SGBE_TOP_ACK_TIMEOUT_INT_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_INT_EN_SGBE_TOP_ACK_TIMEOUT_INT_EN_FIELD =
{
    "SGBE_TOP_ACK_TIMEOUT_INT_EN",
#if RU_INCLUDE_DESC
    "",
    "1 = Enable the interrupt",
#endif
    SGBE_ONU_SGBE_ONU_INT_EN_SGBE_TOP_ACK_TIMEOUT_INT_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_INT_EN_SGBE_TOP_ACK_TIMEOUT_INT_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_INT_EN_SGBE_TOP_ACK_TIMEOUT_INT_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_INT_EN_SGBE_TOP_REGS_ERR_INT_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_INT_EN_SGBE_TOP_REGS_ERR_INT_EN_FIELD =
{
    "SGBE_TOP_REGS_ERR_INT_EN",
#if RU_INCLUDE_DESC
    "",
    "1 = Enable the interrupt",
#endif
    SGBE_ONU_SGBE_ONU_INT_EN_SGBE_TOP_REGS_ERR_INT_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_INT_EN_SGBE_TOP_REGS_ERR_INT_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_INT_EN_SGBE_TOP_REGS_ERR_INT_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_INT_EN_SGBE_TOP_SW_INT_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_INT_EN_SGBE_TOP_SW_INT_EN_FIELD =
{
    "SGBE_TOP_SW_INT_EN",
#if RU_INCLUDE_DESC
    "",
    "1 = Enable the interrupt",
#endif
    SGBE_ONU_SGBE_ONU_INT_EN_SGBE_TOP_SW_INT_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_INT_EN_SGBE_TOP_SW_INT_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_INT_EN_SGBE_TOP_SW_INT_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_SGBE_GBOX_EPON_CA_TX_FIFO_PTR_COL_INT
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_SGBE_GBOX_EPON_CA_TX_FIFO_PTR_COL_INT_FIELD =
{
    "SGBE_GBOX_EPON_CA_TX_FIFO_PTR_COL_INT",
#if RU_INCLUDE_DESC
    "",
    "802.3ca gearbox TX FIFO pointer collision occured."
    "W1TC register: Writing 1 will clear the register",
#endif
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_SGBE_GBOX_EPON_CA_TX_FIFO_PTR_COL_INT_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_SGBE_GBOX_EPON_CA_TX_FIFO_PTR_COL_INT_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_SGBE_GBOX_EPON_CA_TX_FIFO_PTR_COL_INT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_SGBE_GBOX_EPON_CA_RX1_FIFO_OVERFLOW_INT
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_SGBE_GBOX_EPON_CA_RX1_FIFO_OVERFLOW_INT_FIELD =
{
    "SGBE_GBOX_EPON_CA_RX1_FIFO_OVERFLOW_INT",
#if RU_INCLUDE_DESC
    "",
    "802.3ca gearbox RX1 FIFO overflow occured."
    "W1TC register: Writing 1 will clear the register",
#endif
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_SGBE_GBOX_EPON_CA_RX1_FIFO_OVERFLOW_INT_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_SGBE_GBOX_EPON_CA_RX1_FIFO_OVERFLOW_INT_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_SGBE_GBOX_EPON_CA_RX1_FIFO_OVERFLOW_INT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_SGBE_GBOX_EPON_CA_RX0_FIFO_OVERFLOW_INT
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_SGBE_GBOX_EPON_CA_RX0_FIFO_OVERFLOW_INT_FIELD =
{
    "SGBE_GBOX_EPON_CA_RX0_FIFO_OVERFLOW_INT",
#if RU_INCLUDE_DESC
    "",
    "802.3ca gearbox RX0 FIFO overflow occured."
    "W1TC register: Writing 1 will clear the register",
#endif
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_SGBE_GBOX_EPON_CA_RX0_FIFO_OVERFLOW_INT_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_SGBE_GBOX_EPON_CA_RX0_FIFO_OVERFLOW_INT_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_SGBE_GBOX_EPON_CA_RX0_FIFO_OVERFLOW_INT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_SGBE_GBOX_EPON_AV1_TX_FIFO_PTR_COL_INT
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_SGBE_GBOX_EPON_AV1_TX_FIFO_PTR_COL_INT_FIELD =
{
    "SGBE_GBOX_EPON_AV1_TX_FIFO_PTR_COL_INT",
#if RU_INCLUDE_DESC
    "",
    "802.3av gearbox 1 TX FIFO pointer collision occured."
    "W1TC register: Writing 1 will clear the register",
#endif
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_SGBE_GBOX_EPON_AV1_TX_FIFO_PTR_COL_INT_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_SGBE_GBOX_EPON_AV1_TX_FIFO_PTR_COL_INT_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_SGBE_GBOX_EPON_AV1_TX_FIFO_PTR_COL_INT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_SGBE_GBOX_EPON_AV1_RX_FIFO_OVERFLOW_INT
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_SGBE_GBOX_EPON_AV1_RX_FIFO_OVERFLOW_INT_FIELD =
{
    "SGBE_GBOX_EPON_AV1_RX_FIFO_OVERFLOW_INT",
#if RU_INCLUDE_DESC
    "",
    "802.3av gearbox 1 RX FIFO overflow occured."
    "W1TC register: Writing 1 will clear the register",
#endif
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_SGBE_GBOX_EPON_AV1_RX_FIFO_OVERFLOW_INT_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_SGBE_GBOX_EPON_AV1_RX_FIFO_OVERFLOW_INT_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_SGBE_GBOX_EPON_AV1_RX_FIFO_OVERFLOW_INT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_SGBE_GBOX_EPON_AV0_TX_FIFO_PTR_COL_INT
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_SGBE_GBOX_EPON_AV0_TX_FIFO_PTR_COL_INT_FIELD =
{
    "SGBE_GBOX_EPON_AV0_TX_FIFO_PTR_COL_INT",
#if RU_INCLUDE_DESC
    "",
    "802.3av gearbox 0 TX FIFO pointer collision occured."
    "W1TC register: Writing 1 will clear the register",
#endif
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_SGBE_GBOX_EPON_AV0_TX_FIFO_PTR_COL_INT_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_SGBE_GBOX_EPON_AV0_TX_FIFO_PTR_COL_INT_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_SGBE_GBOX_EPON_AV0_TX_FIFO_PTR_COL_INT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_SGBE_GBOX_EPON_AV0_RX_FIFO_OVERFLOW_INT
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_SGBE_GBOX_EPON_AV0_RX_FIFO_OVERFLOW_INT_FIELD =
{
    "SGBE_GBOX_EPON_AV0_RX_FIFO_OVERFLOW_INT",
#if RU_INCLUDE_DESC
    "",
    "802.3av gearbox 0 RX FIFO overflow occured."
    "W1TC register: Writing 1 will clear the register",
#endif
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_SGBE_GBOX_EPON_AV0_RX_FIFO_OVERFLOW_INT_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_SGBE_GBOX_EPON_AV0_RX_FIFO_OVERFLOW_INT_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_SGBE_GBOX_EPON_AV0_RX_FIFO_OVERFLOW_INT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_SGBE_GBOX_EPON_AH1_TX_FIFO_PTR_COL_INT
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_SGBE_GBOX_EPON_AH1_TX_FIFO_PTR_COL_INT_FIELD =
{
    "SGBE_GBOX_EPON_AH1_TX_FIFO_PTR_COL_INT",
#if RU_INCLUDE_DESC
    "",
    "802.3ah gearbox 1 TX FIFO pointer collision occured."
    "W1TC register: Writing 1 will clear the register",
#endif
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_SGBE_GBOX_EPON_AH1_TX_FIFO_PTR_COL_INT_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_SGBE_GBOX_EPON_AH1_TX_FIFO_PTR_COL_INT_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_SGBE_GBOX_EPON_AH1_TX_FIFO_PTR_COL_INT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_SGBE_GBOX_EPON_AH1_RX_FIFO_PTR_COL_INT
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_SGBE_GBOX_EPON_AH1_RX_FIFO_PTR_COL_INT_FIELD =
{
    "SGBE_GBOX_EPON_AH1_RX_FIFO_PTR_COL_INT",
#if RU_INCLUDE_DESC
    "",
    "802.3ah gearbox 1 RX FIFO pointer collision occured."
    "W1TC register: Writing 1 will clear the register",
#endif
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_SGBE_GBOX_EPON_AH1_RX_FIFO_PTR_COL_INT_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_SGBE_GBOX_EPON_AH1_RX_FIFO_PTR_COL_INT_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_SGBE_GBOX_EPON_AH1_RX_FIFO_PTR_COL_INT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_SGBE_GBOX_EPON_AH0_TX_FIFO_PTR_COL_INT
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_SGBE_GBOX_EPON_AH0_TX_FIFO_PTR_COL_INT_FIELD =
{
    "SGBE_GBOX_EPON_AH0_TX_FIFO_PTR_COL_INT",
#if RU_INCLUDE_DESC
    "",
    "802.3ah gearbox 0 TX FIFO pointer collision occured."
    "W1TC register: Writing 1 will clear the register",
#endif
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_SGBE_GBOX_EPON_AH0_TX_FIFO_PTR_COL_INT_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_SGBE_GBOX_EPON_AH0_TX_FIFO_PTR_COL_INT_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_SGBE_GBOX_EPON_AH0_TX_FIFO_PTR_COL_INT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_SGBE_GBOX_EPON_AH0_RX_FIFO_PTR_COL_INT
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_SGBE_GBOX_EPON_AH0_RX_FIFO_PTR_COL_INT_FIELD =
{
    "SGBE_GBOX_EPON_AH0_RX_FIFO_PTR_COL_INT",
#if RU_INCLUDE_DESC
    "",
    "802.3ah gearbox 0 RX FIFO pointer collision occured."
    "W1TC register: Writing 1 will clear the register",
#endif
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_SGBE_GBOX_EPON_AH0_RX_FIFO_PTR_COL_INT_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_SGBE_GBOX_EPON_AH0_RX_FIFO_PTR_COL_INT_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_SGBE_GBOX_EPON_AH0_RX_FIFO_PTR_COL_INT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_SGBE_GBOX_EPON_CA_TX_FIFO_PTR_COL_INT_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_SGBE_GBOX_EPON_CA_TX_FIFO_PTR_COL_INT_EN_FIELD =
{
    "SGBE_GBOX_EPON_CA_TX_FIFO_PTR_COL_INT_EN",
#if RU_INCLUDE_DESC
    "",
    "Enable 802.3ca gearbox TX FIFO pointer collision interrupt.",
#endif
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_SGBE_GBOX_EPON_CA_TX_FIFO_PTR_COL_INT_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_SGBE_GBOX_EPON_CA_TX_FIFO_PTR_COL_INT_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_SGBE_GBOX_EPON_CA_TX_FIFO_PTR_COL_INT_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_SGBE_GBOX_EPON_CA_RX1_FIFO_OVERFLOW_INT_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_SGBE_GBOX_EPON_CA_RX1_FIFO_OVERFLOW_INT_EN_FIELD =
{
    "SGBE_GBOX_EPON_CA_RX1_FIFO_OVERFLOW_INT_EN",
#if RU_INCLUDE_DESC
    "",
    "Enable 802.3ca gearbox RX1 FIFO overflow interrupt.",
#endif
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_SGBE_GBOX_EPON_CA_RX1_FIFO_OVERFLOW_INT_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_SGBE_GBOX_EPON_CA_RX1_FIFO_OVERFLOW_INT_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_SGBE_GBOX_EPON_CA_RX1_FIFO_OVERFLOW_INT_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_SGBE_GBOX_EPON_CA_RX0_FIFO_OVERFLOW_INT_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_SGBE_GBOX_EPON_CA_RX0_FIFO_OVERFLOW_INT_EN_FIELD =
{
    "SGBE_GBOX_EPON_CA_RX0_FIFO_OVERFLOW_INT_EN",
#if RU_INCLUDE_DESC
    "",
    "Enable 802.3ca gearbox RX0 FIFO overflow interrupt.",
#endif
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_SGBE_GBOX_EPON_CA_RX0_FIFO_OVERFLOW_INT_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_SGBE_GBOX_EPON_CA_RX0_FIFO_OVERFLOW_INT_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_SGBE_GBOX_EPON_CA_RX0_FIFO_OVERFLOW_INT_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_SGBE_GBOX_EPON_AV1_TX_FIFO_PTR_COL_INT_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_SGBE_GBOX_EPON_AV1_TX_FIFO_PTR_COL_INT_EN_FIELD =
{
    "SGBE_GBOX_EPON_AV1_TX_FIFO_PTR_COL_INT_EN",
#if RU_INCLUDE_DESC
    "",
    "Enable 802.3av gearbox 1 TX FIFO pointer collision interrupt.",
#endif
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_SGBE_GBOX_EPON_AV1_TX_FIFO_PTR_COL_INT_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_SGBE_GBOX_EPON_AV1_TX_FIFO_PTR_COL_INT_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_SGBE_GBOX_EPON_AV1_TX_FIFO_PTR_COL_INT_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_SGBE_GBOX_EPON_AV1_RX_FIFO_OVERFLOW_INT_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_SGBE_GBOX_EPON_AV1_RX_FIFO_OVERFLOW_INT_EN_FIELD =
{
    "SGBE_GBOX_EPON_AV1_RX_FIFO_OVERFLOW_INT_EN",
#if RU_INCLUDE_DESC
    "",
    "Enable 802.3av gearbox 1 RX FIFO overflow interrupt.",
#endif
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_SGBE_GBOX_EPON_AV1_RX_FIFO_OVERFLOW_INT_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_SGBE_GBOX_EPON_AV1_RX_FIFO_OVERFLOW_INT_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_SGBE_GBOX_EPON_AV1_RX_FIFO_OVERFLOW_INT_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_SGBE_GBOX_EPON_AV0_TX_FIFO_PTR_COL_INT_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_SGBE_GBOX_EPON_AV0_TX_FIFO_PTR_COL_INT_EN_FIELD =
{
    "SGBE_GBOX_EPON_AV0_TX_FIFO_PTR_COL_INT_EN",
#if RU_INCLUDE_DESC
    "",
    "Enable 802.3av gearbox 0 TX FIFO pointer collision interrupt.",
#endif
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_SGBE_GBOX_EPON_AV0_TX_FIFO_PTR_COL_INT_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_SGBE_GBOX_EPON_AV0_TX_FIFO_PTR_COL_INT_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_SGBE_GBOX_EPON_AV0_TX_FIFO_PTR_COL_INT_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_SGBE_GBOX_EPON_AV0_RX_FIFO_OVERFLOW_INT_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_SGBE_GBOX_EPON_AV0_RX_FIFO_OVERFLOW_INT_EN_FIELD =
{
    "SGBE_GBOX_EPON_AV0_RX_FIFO_OVERFLOW_INT_EN",
#if RU_INCLUDE_DESC
    "",
    "Enable 802.3av gearbox 0 RX FIFO overflow interrupt.",
#endif
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_SGBE_GBOX_EPON_AV0_RX_FIFO_OVERFLOW_INT_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_SGBE_GBOX_EPON_AV0_RX_FIFO_OVERFLOW_INT_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_SGBE_GBOX_EPON_AV0_RX_FIFO_OVERFLOW_INT_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_SGBE_GBOX_EPON_AH1_TX_FIFO_PTR_COL_INT_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_SGBE_GBOX_EPON_AH1_TX_FIFO_PTR_COL_INT_EN_FIELD =
{
    "SGBE_GBOX_EPON_AH1_TX_FIFO_PTR_COL_INT_EN",
#if RU_INCLUDE_DESC
    "",
    "Enable 802.3ah gearbox 1 TX FIFO pointer collision interrupt.",
#endif
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_SGBE_GBOX_EPON_AH1_TX_FIFO_PTR_COL_INT_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_SGBE_GBOX_EPON_AH1_TX_FIFO_PTR_COL_INT_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_SGBE_GBOX_EPON_AH1_TX_FIFO_PTR_COL_INT_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_SGBE_GBOX_EPON_AH1_RX_FIFO_PTR_COL_INT_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_SGBE_GBOX_EPON_AH1_RX_FIFO_PTR_COL_INT_EN_FIELD =
{
    "SGBE_GBOX_EPON_AH1_RX_FIFO_PTR_COL_INT_EN",
#if RU_INCLUDE_DESC
    "",
    "Enable 802.3ah gearbox 1 RX FIFO pointer collision interrupt.",
#endif
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_SGBE_GBOX_EPON_AH1_RX_FIFO_PTR_COL_INT_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_SGBE_GBOX_EPON_AH1_RX_FIFO_PTR_COL_INT_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_SGBE_GBOX_EPON_AH1_RX_FIFO_PTR_COL_INT_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_SGBE_GBOX_EPON_AH0_TX_FIFO_PTR_COL_INT_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_SGBE_GBOX_EPON_AH0_TX_FIFO_PTR_COL_INT_EN_FIELD =
{
    "SGBE_GBOX_EPON_AH0_TX_FIFO_PTR_COL_INT_EN",
#if RU_INCLUDE_DESC
    "",
    "Enable 802.3ah gearbox 0 TX FIFO pointer collision interrupt.",
#endif
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_SGBE_GBOX_EPON_AH0_TX_FIFO_PTR_COL_INT_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_SGBE_GBOX_EPON_AH0_TX_FIFO_PTR_COL_INT_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_SGBE_GBOX_EPON_AH0_TX_FIFO_PTR_COL_INT_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_SGBE_GBOX_EPON_AH0_RX_FIFO_PTR_COL_INT_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_SGBE_GBOX_EPON_AH0_RX_FIFO_PTR_COL_INT_EN_FIELD =
{
    "SGBE_GBOX_EPON_AH0_RX_FIFO_PTR_COL_INT_EN",
#if RU_INCLUDE_DESC
    "",
    "Enable 802.3ah gearbox 0 RX FIFO pointer collision interrupt.",
#endif
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_SGBE_GBOX_EPON_AH0_RX_FIFO_PTR_COL_INT_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_SGBE_GBOX_EPON_AH0_RX_FIFO_PTR_COL_INT_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_SGBE_GBOX_EPON_AH0_RX_FIFO_PTR_COL_INT_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_SGBE_GBOX_IEEE_AE3_TX_FIFO_PTR_COL_INT
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_SGBE_GBOX_IEEE_AE3_TX_FIFO_PTR_COL_INT_FIELD =
{
    "SGBE_GBOX_IEEE_AE3_TX_FIFO_PTR_COL_INT",
#if RU_INCLUDE_DESC
    "",
    "802.3ah gearbox 3 TX FIFO pointer collision occured."
    "W1TC register: Writing 1 will clear the register",
#endif
    SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_SGBE_GBOX_IEEE_AE3_TX_FIFO_PTR_COL_INT_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_SGBE_GBOX_IEEE_AE3_TX_FIFO_PTR_COL_INT_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_SGBE_GBOX_IEEE_AE3_TX_FIFO_PTR_COL_INT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_SGBE_GBOX_IEEE_AE3_RX_FIFO_PTR_COL_INT
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_SGBE_GBOX_IEEE_AE3_RX_FIFO_PTR_COL_INT_FIELD =
{
    "SGBE_GBOX_IEEE_AE3_RX_FIFO_PTR_COL_INT",
#if RU_INCLUDE_DESC
    "",
    "802.3ah gearbox 3 RX FIFO pointer collision occured."
    "W1TC register: Writing 1 will clear the register",
#endif
    SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_SGBE_GBOX_IEEE_AE3_RX_FIFO_PTR_COL_INT_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_SGBE_GBOX_IEEE_AE3_RX_FIFO_PTR_COL_INT_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_SGBE_GBOX_IEEE_AE3_RX_FIFO_PTR_COL_INT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_SGBE_GBOX_IEEE_AE2_TX_FIFO_PTR_COL_INT
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_SGBE_GBOX_IEEE_AE2_TX_FIFO_PTR_COL_INT_FIELD =
{
    "SGBE_GBOX_IEEE_AE2_TX_FIFO_PTR_COL_INT",
#if RU_INCLUDE_DESC
    "",
    "802.3ah gearbox 2 TX FIFO pointer collision occured."
    "W1TC register: Writing 1 will clear the register",
#endif
    SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_SGBE_GBOX_IEEE_AE2_TX_FIFO_PTR_COL_INT_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_SGBE_GBOX_IEEE_AE2_TX_FIFO_PTR_COL_INT_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_SGBE_GBOX_IEEE_AE2_TX_FIFO_PTR_COL_INT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_SGBE_GBOX_IEEE_AE2_RX_FIFO_PTR_COL_INT
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_SGBE_GBOX_IEEE_AE2_RX_FIFO_PTR_COL_INT_FIELD =
{
    "SGBE_GBOX_IEEE_AE2_RX_FIFO_PTR_COL_INT",
#if RU_INCLUDE_DESC
    "",
    "802.3ah gearbox 2 RX FIFO pointer collision occured."
    "W1TC register: Writing 1 will clear the register",
#endif
    SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_SGBE_GBOX_IEEE_AE2_RX_FIFO_PTR_COL_INT_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_SGBE_GBOX_IEEE_AE2_RX_FIFO_PTR_COL_INT_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_SGBE_GBOX_IEEE_AE2_RX_FIFO_PTR_COL_INT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_SGBE_GBOX_IEEE_AE1_TX_FIFO_PTR_COL_INT
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_SGBE_GBOX_IEEE_AE1_TX_FIFO_PTR_COL_INT_FIELD =
{
    "SGBE_GBOX_IEEE_AE1_TX_FIFO_PTR_COL_INT",
#if RU_INCLUDE_DESC
    "",
    "802.3ah gearbox 1 TX FIFO pointer collision occured."
    "W1TC register: Writing 1 will clear the register",
#endif
    SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_SGBE_GBOX_IEEE_AE1_TX_FIFO_PTR_COL_INT_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_SGBE_GBOX_IEEE_AE1_TX_FIFO_PTR_COL_INT_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_SGBE_GBOX_IEEE_AE1_TX_FIFO_PTR_COL_INT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_SGBE_GBOX_IEEE_AE1_RX_FIFO_PTR_COL_INT
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_SGBE_GBOX_IEEE_AE1_RX_FIFO_PTR_COL_INT_FIELD =
{
    "SGBE_GBOX_IEEE_AE1_RX_FIFO_PTR_COL_INT",
#if RU_INCLUDE_DESC
    "",
    "802.3ah gearbox 1 RX FIFO pointer collision occured."
    "W1TC register: Writing 1 will clear the register",
#endif
    SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_SGBE_GBOX_IEEE_AE1_RX_FIFO_PTR_COL_INT_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_SGBE_GBOX_IEEE_AE1_RX_FIFO_PTR_COL_INT_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_SGBE_GBOX_IEEE_AE1_RX_FIFO_PTR_COL_INT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_SGBE_GBOX_IEEE_AE0_TX_FIFO_PTR_COL_INT
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_SGBE_GBOX_IEEE_AE0_TX_FIFO_PTR_COL_INT_FIELD =
{
    "SGBE_GBOX_IEEE_AE0_TX_FIFO_PTR_COL_INT",
#if RU_INCLUDE_DESC
    "",
    "802.3ah gearbox 0 TX FIFO pointer collision occured."
    "W1TC register: Writing 1 will clear the register",
#endif
    SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_SGBE_GBOX_IEEE_AE0_TX_FIFO_PTR_COL_INT_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_SGBE_GBOX_IEEE_AE0_TX_FIFO_PTR_COL_INT_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_SGBE_GBOX_IEEE_AE0_TX_FIFO_PTR_COL_INT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_SGBE_GBOX_IEEE_AE0_RX_FIFO_PTR_COL_INT
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_SGBE_GBOX_IEEE_AE0_RX_FIFO_PTR_COL_INT_FIELD =
{
    "SGBE_GBOX_IEEE_AE0_RX_FIFO_PTR_COL_INT",
#if RU_INCLUDE_DESC
    "",
    "802.3ah gearbox 0 RX FIFO pointer collision occured."
    "W1TC register: Writing 1 will clear the register",
#endif
    SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_SGBE_GBOX_IEEE_AE0_RX_FIFO_PTR_COL_INT_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_SGBE_GBOX_IEEE_AE0_RX_FIFO_PTR_COL_INT_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_SGBE_GBOX_IEEE_AE0_RX_FIFO_PTR_COL_INT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_EN_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_EN_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_EN_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_EN_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_EN_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_EN_SGBE_GBOX_IEEE_AE3_TX_FIFO_PTR_COL_INT_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_EN_SGBE_GBOX_IEEE_AE3_TX_FIFO_PTR_COL_INT_EN_FIELD =
{
    "SGBE_GBOX_IEEE_AE3_TX_FIFO_PTR_COL_INT_EN",
#if RU_INCLUDE_DESC
    "",
    "Enable 802.3ah gearbox 3 TX FIFO pointer collision interrupt.",
#endif
    SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_EN_SGBE_GBOX_IEEE_AE3_TX_FIFO_PTR_COL_INT_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_EN_SGBE_GBOX_IEEE_AE3_TX_FIFO_PTR_COL_INT_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_EN_SGBE_GBOX_IEEE_AE3_TX_FIFO_PTR_COL_INT_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_EN_SGBE_GBOX_IEEE_AE3_RX_FIFO_PTR_COL_INT_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_EN_SGBE_GBOX_IEEE_AE3_RX_FIFO_PTR_COL_INT_EN_FIELD =
{
    "SGBE_GBOX_IEEE_AE3_RX_FIFO_PTR_COL_INT_EN",
#if RU_INCLUDE_DESC
    "",
    "Enable 802.3ah gearbox 3 RX FIFO pointer collision interrupt.",
#endif
    SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_EN_SGBE_GBOX_IEEE_AE3_RX_FIFO_PTR_COL_INT_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_EN_SGBE_GBOX_IEEE_AE3_RX_FIFO_PTR_COL_INT_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_EN_SGBE_GBOX_IEEE_AE3_RX_FIFO_PTR_COL_INT_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_EN_SGBE_GBOX_IEEE_AE2_TX_FIFO_PTR_COL_INT_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_EN_SGBE_GBOX_IEEE_AE2_TX_FIFO_PTR_COL_INT_EN_FIELD =
{
    "SGBE_GBOX_IEEE_AE2_TX_FIFO_PTR_COL_INT_EN",
#if RU_INCLUDE_DESC
    "",
    "Enable 802.3ah gearbox 2 TX FIFO pointer collision interrupt.",
#endif
    SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_EN_SGBE_GBOX_IEEE_AE2_TX_FIFO_PTR_COL_INT_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_EN_SGBE_GBOX_IEEE_AE2_TX_FIFO_PTR_COL_INT_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_EN_SGBE_GBOX_IEEE_AE2_TX_FIFO_PTR_COL_INT_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_EN_SGBE_GBOX_IEEE_AE2_RX_FIFO_PTR_COL_INT_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_EN_SGBE_GBOX_IEEE_AE2_RX_FIFO_PTR_COL_INT_EN_FIELD =
{
    "SGBE_GBOX_IEEE_AE2_RX_FIFO_PTR_COL_INT_EN",
#if RU_INCLUDE_DESC
    "",
    "Enable 802.3ah gearbox 2 RX FIFO pointer collision interrupt.",
#endif
    SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_EN_SGBE_GBOX_IEEE_AE2_RX_FIFO_PTR_COL_INT_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_EN_SGBE_GBOX_IEEE_AE2_RX_FIFO_PTR_COL_INT_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_EN_SGBE_GBOX_IEEE_AE2_RX_FIFO_PTR_COL_INT_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_EN_SGBE_GBOX_IEEE_AE1_TX_FIFO_PTR_COL_INT_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_EN_SGBE_GBOX_IEEE_AE1_TX_FIFO_PTR_COL_INT_EN_FIELD =
{
    "SGBE_GBOX_IEEE_AE1_TX_FIFO_PTR_COL_INT_EN",
#if RU_INCLUDE_DESC
    "",
    "Enable 802.3ah gearbox 1 TX FIFO pointer collision interrupt.",
#endif
    SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_EN_SGBE_GBOX_IEEE_AE1_TX_FIFO_PTR_COL_INT_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_EN_SGBE_GBOX_IEEE_AE1_TX_FIFO_PTR_COL_INT_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_EN_SGBE_GBOX_IEEE_AE1_TX_FIFO_PTR_COL_INT_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_EN_SGBE_GBOX_IEEE_AE1_RX_FIFO_PTR_COL_INT_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_EN_SGBE_GBOX_IEEE_AE1_RX_FIFO_PTR_COL_INT_EN_FIELD =
{
    "SGBE_GBOX_IEEE_AE1_RX_FIFO_PTR_COL_INT_EN",
#if RU_INCLUDE_DESC
    "",
    "Enable 802.3ah gearbox 1 RX FIFO pointer collision interrupt.",
#endif
    SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_EN_SGBE_GBOX_IEEE_AE1_RX_FIFO_PTR_COL_INT_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_EN_SGBE_GBOX_IEEE_AE1_RX_FIFO_PTR_COL_INT_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_EN_SGBE_GBOX_IEEE_AE1_RX_FIFO_PTR_COL_INT_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_EN_SGBE_GBOX_IEEE_AE0_TX_FIFO_PTR_COL_INT_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_EN_SGBE_GBOX_IEEE_AE0_TX_FIFO_PTR_COL_INT_EN_FIELD =
{
    "SGBE_GBOX_IEEE_AE0_TX_FIFO_PTR_COL_INT_EN",
#if RU_INCLUDE_DESC
    "",
    "Enable 802.3ah gearbox 0 TX FIFO pointer collision interrupt.",
#endif
    SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_EN_SGBE_GBOX_IEEE_AE0_TX_FIFO_PTR_COL_INT_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_EN_SGBE_GBOX_IEEE_AE0_TX_FIFO_PTR_COL_INT_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_EN_SGBE_GBOX_IEEE_AE0_TX_FIFO_PTR_COL_INT_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_EN_SGBE_GBOX_IEEE_AE0_RX_FIFO_PTR_COL_INT_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_EN_SGBE_GBOX_IEEE_AE0_RX_FIFO_PTR_COL_INT_EN_FIELD =
{
    "SGBE_GBOX_IEEE_AE0_RX_FIFO_PTR_COL_INT_EN",
#if RU_INCLUDE_DESC
    "",
    "Enable 802.3ah gearbox 0 RX FIFO pointer collision interrupt.",
#endif
    SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_EN_SGBE_GBOX_IEEE_AE0_RX_FIFO_PTR_COL_INT_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_EN_SGBE_GBOX_IEEE_AE0_RX_FIFO_PTR_COL_INT_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_EN_SGBE_GBOX_IEEE_AE0_RX_FIFO_PTR_COL_INT_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH0_RST_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH0_RST_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH0_RST_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH0_RST_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH0_RST_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH0_RST_CFG_SGBE_GBOX_EPON_AH0_RSTN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH0_RST_CFG_SGBE_GBOX_EPON_AH0_RSTN_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AH0_RSTN",
#if RU_INCLUDE_DESC
    "",
    "Active low async reset for entire 802.3ah gearbox."
    "This reset stops clocks from being passed to MAC.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH0_RST_CFG_SGBE_GBOX_EPON_AH0_RSTN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH0_RST_CFG_SGBE_GBOX_EPON_AH0_RSTN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH0_RST_CFG_SGBE_GBOX_EPON_AH0_RSTN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH0_EN_CFG_SGBE_GBOX_EPON_AH0_CA_ONU_MODE
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH0_EN_CFG_SGBE_GBOX_EPON_AH0_CA_ONU_MODE_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AH0_CA_ONU_MODE",
#if RU_INCLUDE_DESC
    "",
    "JIRA HWBCM68650-433"
    "missing laser enable from XXV for ONU mode"
    "Using bit[0] of 802.3ah TX data for laser enable coming from XXV",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH0_EN_CFG_SGBE_GBOX_EPON_AH0_CA_ONU_MODE_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH0_EN_CFG_SGBE_GBOX_EPON_AH0_CA_ONU_MODE_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH0_EN_CFG_SGBE_GBOX_EPON_AH0_CA_ONU_MODE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH0_EN_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH0_EN_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH0_EN_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH0_EN_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH0_EN_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH0_EN_CFG_SGBE_GBOX_EPON_AH0_RX_TDMR_RESTART_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH0_EN_CFG_SGBE_GBOX_EPON_AH0_RX_TDMR_RESTART_EN_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AH0_RX_TDMR_RESTART_EN",
#if RU_INCLUDE_DESC
    "",
    "JIRA HWBCM68650-384"
    "bit0 enable fifo flush"
    "bit1 reloads read offset"
    "TDMR support.  Use rising edge of BE to reset/restart gearbox"
    "This is for 802.3ah/802.3av TDMR to support gapped clock",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH0_EN_CFG_SGBE_GBOX_EPON_AH0_RX_TDMR_RESTART_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH0_EN_CFG_SGBE_GBOX_EPON_AH0_RX_TDMR_RESTART_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH0_EN_CFG_SGBE_GBOX_EPON_AH0_RX_TDMR_RESTART_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH0_EN_RESERVED1
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH0_EN_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH0_EN_RESERVED1_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH0_EN_RESERVED1_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH0_EN_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH0_EN_CFG_SGBE_GBOX_EPON_AH0_RX_MUX_SELECTED
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH0_EN_CFG_SGBE_GBOX_EPON_AH0_RX_MUX_SELECTED_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AH0_RX_MUX_SELECTED",
#if RU_INCLUDE_DESC
    "",
    "TDMR/squelch support accept only if mux selected matches this"
    "config."
    "If strobe mux0 is used for this gearbox set this to 1'd0"
    "If strobe mux1 is used for this gearbox set this to 1'd1",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH0_EN_CFG_SGBE_GBOX_EPON_AH0_RX_MUX_SELECTED_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH0_EN_CFG_SGBE_GBOX_EPON_AH0_RX_MUX_SELECTED_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH0_EN_CFG_SGBE_GBOX_EPON_AH0_RX_MUX_SELECTED_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH0_EN_CFG_SGBE_GBOX_EPON_AH0_RX_USE_MUX_SELECTED
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH0_EN_CFG_SGBE_GBOX_EPON_AH0_RX_USE_MUX_SELECTED_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AH0_RX_USE_MUX_SELECTED",
#if RU_INCLUDE_DESC
    "",
    "TDMR/squelch support accept only if mux selected matches this"
    "config."
    "Strobe mux that this gearbox is connected to (mux0, mux1 or mux2) is"
    "selected.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH0_EN_CFG_SGBE_GBOX_EPON_AH0_RX_USE_MUX_SELECTED_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH0_EN_CFG_SGBE_GBOX_EPON_AH0_RX_USE_MUX_SELECTED_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH0_EN_CFG_SGBE_GBOX_EPON_AH0_RX_USE_MUX_SELECTED_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH0_EN_CFG_SGBE_GBOX_EPON_AH0_RX_USE_BURST_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH0_EN_CFG_SGBE_GBOX_EPON_AH0_RX_USE_BURST_EN_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AH0_RX_USE_BURST_EN",
#if RU_INCLUDE_DESC
    "",
    "TDMR/squelch support accept only if burst enable.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH0_EN_CFG_SGBE_GBOX_EPON_AH0_RX_USE_BURST_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH0_EN_CFG_SGBE_GBOX_EPON_AH0_RX_USE_BURST_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH0_EN_CFG_SGBE_GBOX_EPON_AH0_RX_USE_BURST_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH0_EN_CFG_SGBE_GBOX_EPON_AH0_RX_2P5G_AE_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH0_EN_CFG_SGBE_GBOX_EPON_AH0_RX_2P5G_AE_EN_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AH0_RX_2P5G_AE_EN",
#if RU_INCLUDE_DESC
    "",
    "Enable RX 2.5G (3.125G 8b10b) AE circuit.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH0_EN_CFG_SGBE_GBOX_EPON_AH0_RX_2P5G_AE_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH0_EN_CFG_SGBE_GBOX_EPON_AH0_RX_2P5G_AE_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH0_EN_CFG_SGBE_GBOX_EPON_AH0_RX_2P5G_AE_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH0_EN_CFG_SGBE_GBOX_EPON_AH0_TX_2P5G_AE_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH0_EN_CFG_SGBE_GBOX_EPON_AH0_TX_2P5G_AE_EN_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AH0_TX_2P5G_AE_EN",
#if RU_INCLUDE_DESC
    "",
    "Enable TX 2.5G (3.125G 8b0b) AE circuit.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH0_EN_CFG_SGBE_GBOX_EPON_AH0_TX_2P5G_AE_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH0_EN_CFG_SGBE_GBOX_EPON_AH0_TX_2P5G_AE_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH0_EN_CFG_SGBE_GBOX_EPON_AH0_TX_2P5G_AE_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH0_EN_CFG_SGBE_GBOX_EPON_AH0_TX_2G_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH0_EN_CFG_SGBE_GBOX_EPON_AH0_TX_2G_EN_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AH0_TX_2G_EN",
#if RU_INCLUDE_DESC
    "",
    "Enable TURBO TX (2G) for 802.3ah circuit.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH0_EN_CFG_SGBE_GBOX_EPON_AH0_TX_2G_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH0_EN_CFG_SGBE_GBOX_EPON_AH0_TX_2G_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH0_EN_CFG_SGBE_GBOX_EPON_AH0_TX_2G_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH0_EN_CFG_SGBE_GBOX_EPON_AH0_STROBE_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH0_EN_CFG_SGBE_GBOX_EPON_AH0_STROBE_EN_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AH0_STROBE_EN",
#if RU_INCLUDE_DESC
    "",
    "Enable for 802.3ah strobe circuit.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH0_EN_CFG_SGBE_GBOX_EPON_AH0_STROBE_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH0_EN_CFG_SGBE_GBOX_EPON_AH0_STROBE_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH0_EN_CFG_SGBE_GBOX_EPON_AH0_STROBE_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH0_EN_CFG_SGBE_GBOX_EPON_AH0_TX_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH0_EN_CFG_SGBE_GBOX_EPON_AH0_TX_EN_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AH0_TX_EN",
#if RU_INCLUDE_DESC
    "",
    "Enable for 802.3ah TX circuit.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH0_EN_CFG_SGBE_GBOX_EPON_AH0_TX_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH0_EN_CFG_SGBE_GBOX_EPON_AH0_TX_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH0_EN_CFG_SGBE_GBOX_EPON_AH0_TX_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH0_EN_CFG_SGBE_GBOX_EPON_AH0_RX_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH0_EN_CFG_SGBE_GBOX_EPON_AH0_RX_EN_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AH0_RX_EN",
#if RU_INCLUDE_DESC
    "",
    "Enable for 802.3ah RX circuit.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH0_EN_CFG_SGBE_GBOX_EPON_AH0_RX_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH0_EN_CFG_SGBE_GBOX_EPON_AH0_RX_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH0_EN_CFG_SGBE_GBOX_EPON_AH0_RX_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH0_CLK_CTL_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH0_CLK_CTL_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH0_CLK_CTL_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH0_CLK_CTL_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH0_CLK_CTL_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH0_CLK_CTL_CFG_SGBE_GBOX_EPON_AH0_CKEN_MAC_CLK
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH0_CLK_CTL_CFG_SGBE_GBOX_EPON_AH0_CKEN_MAC_CLK_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AH0_CKEN_MAC_CLK",
#if RU_INCLUDE_DESC
    "",
    "Enable RX 125 MHz clock to MAC.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH0_CLK_CTL_CFG_SGBE_GBOX_EPON_AH0_CKEN_MAC_CLK_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH0_CLK_CTL_CFG_SGBE_GBOX_EPON_AH0_CKEN_MAC_CLK_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH0_CLK_CTL_CFG_SGBE_GBOX_EPON_AH0_CKEN_MAC_CLK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH0_RX_FIFO_CTL_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH0_RX_FIFO_CTL_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH0_RX_FIFO_CTL_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH0_RX_FIFO_CTL_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH0_RX_FIFO_CTL_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH0_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AH0_RX_FIFO_OFF_LD
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH0_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AH0_RX_FIFO_OFF_LD_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AH0_RX_FIFO_OFF_LD",
#if RU_INCLUDE_DESC
    "",
    "Write 1 to load 802.3ah geabox RX FIFO pointer offset."
    "This is to load read pointer = wr pointer - offset.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH0_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AH0_RX_FIFO_OFF_LD_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH0_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AH0_RX_FIFO_OFF_LD_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH0_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AH0_RX_FIFO_OFF_LD_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH0_RX_FIFO_CTL_RESERVED1
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH0_RX_FIFO_CTL_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH0_RX_FIFO_CTL_RESERVED1_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH0_RX_FIFO_CTL_RESERVED1_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH0_RX_FIFO_CTL_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH0_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AH0_RX_FIFO_OFF
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH0_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AH0_RX_FIFO_OFF_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AH0_RX_FIFO_OFF",
#if RU_INCLUDE_DESC
    "",
    "Value to offset read pointer from write pointer.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH0_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AH0_RX_FIFO_OFF_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH0_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AH0_RX_FIFO_OFF_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH0_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AH0_RX_FIFO_OFF_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH0_RX_FIFO_DELTA_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH0_RX_FIFO_DELTA_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH0_RX_FIFO_DELTA_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH0_RX_FIFO_DELTA_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH0_RX_FIFO_DELTA_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH0_RX_FIFO_DELTA_SGBE_GBOX_EPON_AH0_RX_FIFO_PTR_DELTA
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH0_RX_FIFO_DELTA_SGBE_GBOX_EPON_AH0_RX_FIFO_PTR_DELTA_FIELD =
{
    "SGBE_GBOX_EPON_AH0_RX_FIFO_PTR_DELTA",
#if RU_INCLUDE_DESC
    "",
    "RX FIFO pointer delta."
    "This is to wr pointer value that is caputured when the read pointe"
    "is zero.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH0_RX_FIFO_DELTA_SGBE_GBOX_EPON_AH0_RX_FIFO_PTR_DELTA_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH0_RX_FIFO_DELTA_SGBE_GBOX_EPON_AH0_RX_FIFO_PTR_DELTA_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH0_RX_FIFO_DELTA_SGBE_GBOX_EPON_AH0_RX_FIFO_PTR_DELTA_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH0_TX_FIFO_CTL_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH0_TX_FIFO_CTL_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH0_TX_FIFO_CTL_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH0_TX_FIFO_CTL_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH0_TX_FIFO_CTL_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH0_TX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AH0_TX_FIFO_OFF_LD
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH0_TX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AH0_TX_FIFO_OFF_LD_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AH0_TX_FIFO_OFF_LD",
#if RU_INCLUDE_DESC
    "",
    "Write 1 to load 802.3ah geabox TX FIFO pointer offset."
    "This is to load read pointer = wr pointer - offset.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH0_TX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AH0_TX_FIFO_OFF_LD_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH0_TX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AH0_TX_FIFO_OFF_LD_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH0_TX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AH0_TX_FIFO_OFF_LD_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH0_TX_FIFO_CTL_RESERVED1
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH0_TX_FIFO_CTL_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH0_TX_FIFO_CTL_RESERVED1_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH0_TX_FIFO_CTL_RESERVED1_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH0_TX_FIFO_CTL_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH0_TX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AH0_TX_FIFO_OFF
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH0_TX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AH0_TX_FIFO_OFF_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AH0_TX_FIFO_OFF",
#if RU_INCLUDE_DESC
    "",
    "Value to offset read pointer from write pointer.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH0_TX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AH0_TX_FIFO_OFF_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH0_TX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AH0_TX_FIFO_OFF_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH0_TX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AH0_TX_FIFO_OFF_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH0_TX_FIFO_DELTA_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH0_TX_FIFO_DELTA_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH0_TX_FIFO_DELTA_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH0_TX_FIFO_DELTA_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH0_TX_FIFO_DELTA_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH0_TX_FIFO_DELTA_SGBE_GBOX_EPON_AH0_TX_FIFO_PTR_DELTA
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH0_TX_FIFO_DELTA_SGBE_GBOX_EPON_AH0_TX_FIFO_PTR_DELTA_FIELD =
{
    "SGBE_GBOX_EPON_AH0_TX_FIFO_PTR_DELTA",
#if RU_INCLUDE_DESC
    "",
    "TX FIFO pointer delta."
    "This is to wr pointer value that is caputured when the read pointe"
    "is zero.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH0_TX_FIFO_DELTA_SGBE_GBOX_EPON_AH0_TX_FIFO_PTR_DELTA_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH0_TX_FIFO_DELTA_SGBE_GBOX_EPON_AH0_TX_FIFO_PTR_DELTA_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH0_TX_FIFO_DELTA_SGBE_GBOX_EPON_AH0_TX_FIFO_PTR_DELTA_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH0_GBID_FORCE_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH0_GBID_FORCE_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH0_GBID_FORCE_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH0_GBID_FORCE_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH0_GBID_FORCE_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH0_GBID_FORCE_CFG_SGBE_GBOX_EPON_AH0_GBID
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH0_GBID_FORCE_CFG_SGBE_GBOX_EPON_AH0_GBID_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AH0_GBID",
#if RU_INCLUDE_DESC
    "",
    "Force GBID value for EPON AH0 gearbox",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH0_GBID_FORCE_CFG_SGBE_GBOX_EPON_AH0_GBID_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH0_GBID_FORCE_CFG_SGBE_GBOX_EPON_AH0_GBID_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH0_GBID_FORCE_CFG_SGBE_GBOX_EPON_AH0_GBID_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH0_GBID_FORCE_CFG_SGBE_GBOX_EPON_AH0_GBID_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH0_GBID_FORCE_CFG_SGBE_GBOX_EPON_AH0_GBID_EN_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AH0_GBID_EN",
#if RU_INCLUDE_DESC
    "",
    "Use GBID value for EPON AH0 gearbox, default is on",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH0_GBID_FORCE_CFG_SGBE_GBOX_EPON_AH0_GBID_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH0_GBID_FORCE_CFG_SGBE_GBOX_EPON_AH0_GBID_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH0_GBID_FORCE_CFG_SGBE_GBOX_EPON_AH0_GBID_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH0_WORDMODE_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH0_WORDMODE_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH0_WORDMODE_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH0_WORDMODE_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH0_WORDMODE_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH0_WORDMODE_CFG_SGBE_GBOX_EPON_AH0_RX_WORDMODE
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH0_WORDMODE_CFG_SGBE_GBOX_EPON_AH0_RX_WORDMODE_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AH0_RX_WORDMODE",
#if RU_INCLUDE_DESC
    "",
    "Wordmode value for EPON AH gearbox."
    "Default is 2b (1G EPON), DO NOT CHANGE."
    "3'h5 = 2b"
    "3'h6 = 4b"
    "3'h1 = 16b"
    "3'h4 = 40b",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH0_WORDMODE_CFG_SGBE_GBOX_EPON_AH0_RX_WORDMODE_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH0_WORDMODE_CFG_SGBE_GBOX_EPON_AH0_RX_WORDMODE_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH0_WORDMODE_CFG_SGBE_GBOX_EPON_AH0_RX_WORDMODE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH0_RX_BE_WIN_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH0_RX_BE_WIN_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH0_RX_BE_WIN_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH0_RX_BE_WIN_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH0_RX_BE_WIN_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH0_RX_BE_WIN_CFG_SGBE_GBOX_EPON_AH0_RX_BE_WIN_SIZ
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH0_RX_BE_WIN_CFG_SGBE_GBOX_EPON_AH0_RX_BE_WIN_SIZ_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AH0_RX_BE_WIN_SIZ",
#if RU_INCLUDE_DESC
    "",
    "Size of window to pass BE to MAC.  Gates off the tail of BE."
    "Ticks of 625, defalut is 0",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH0_RX_BE_WIN_CFG_SGBE_GBOX_EPON_AH0_RX_BE_WIN_SIZ_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH0_RX_BE_WIN_CFG_SGBE_GBOX_EPON_AH0_RX_BE_WIN_SIZ_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH0_RX_BE_WIN_CFG_SGBE_GBOX_EPON_AH0_RX_BE_WIN_SIZ_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH0_RX_BE_WIN_RESERVED1
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH0_RX_BE_WIN_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH0_RX_BE_WIN_RESERVED1_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH0_RX_BE_WIN_RESERVED1_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH0_RX_BE_WIN_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH0_RX_BE_WIN_CFG_SGBE_GBOX_EPON_AH0_RX_BE_WIN_DEL
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH0_RX_BE_WIN_CFG_SGBE_GBOX_EPON_AH0_RX_BE_WIN_DEL_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AH0_RX_BE_WIN_DEL",
#if RU_INCLUDE_DESC
    "",
    "Delay before windows open to allow BE to pass to MAC.  Gates off the"
    "head of BE."
    "Ticks of 625, defalut is 0",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH0_RX_BE_WIN_CFG_SGBE_GBOX_EPON_AH0_RX_BE_WIN_DEL_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH0_RX_BE_WIN_CFG_SGBE_GBOX_EPON_AH0_RX_BE_WIN_DEL_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH0_RX_BE_WIN_CFG_SGBE_GBOX_EPON_AH0_RX_BE_WIN_DEL_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH1_RST_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH1_RST_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH1_RST_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH1_RST_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH1_RST_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH1_RST_CFG_SGBE_GBOX_EPON_AH1_RSTN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH1_RST_CFG_SGBE_GBOX_EPON_AH1_RSTN_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AH1_RSTN",
#if RU_INCLUDE_DESC
    "",
    "Active low async reset for entire 802.3ah gearbox."
    "This reset stops clocks from being passed to MAC.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH1_RST_CFG_SGBE_GBOX_EPON_AH1_RSTN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH1_RST_CFG_SGBE_GBOX_EPON_AH1_RSTN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH1_RST_CFG_SGBE_GBOX_EPON_AH1_RSTN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH1_EN_CFG_SGBE_GBOX_EPON_AH1_CA_ONU_MODE
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH1_EN_CFG_SGBE_GBOX_EPON_AH1_CA_ONU_MODE_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AH1_CA_ONU_MODE",
#if RU_INCLUDE_DESC
    "",
    "JIRA HWBCM68650-433"
    "missing laser enable from XXV for ONU mode"
    "Using bit[0] of 802.3ah TX data for laser enable coming from XXV",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH1_EN_CFG_SGBE_GBOX_EPON_AH1_CA_ONU_MODE_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH1_EN_CFG_SGBE_GBOX_EPON_AH1_CA_ONU_MODE_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH1_EN_CFG_SGBE_GBOX_EPON_AH1_CA_ONU_MODE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH1_EN_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH1_EN_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH1_EN_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH1_EN_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH1_EN_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH1_EN_CFG_SGBE_GBOX_EPON_AH1_RX_TDMR_RESTART_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH1_EN_CFG_SGBE_GBOX_EPON_AH1_RX_TDMR_RESTART_EN_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AH1_RX_TDMR_RESTART_EN",
#if RU_INCLUDE_DESC
    "",
    "JIRA HWBCM68650-384"
    "bit0 enable fifo flush"
    "bit1 reloads read offset"
    "TDMR support.  Use rising edge of BE to reset/restart gearbox"
    "This is for 802.3ah/802.3av TDMR to support gapped clock",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH1_EN_CFG_SGBE_GBOX_EPON_AH1_RX_TDMR_RESTART_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH1_EN_CFG_SGBE_GBOX_EPON_AH1_RX_TDMR_RESTART_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH1_EN_CFG_SGBE_GBOX_EPON_AH1_RX_TDMR_RESTART_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH1_EN_RESERVED1
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH1_EN_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH1_EN_RESERVED1_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH1_EN_RESERVED1_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH1_EN_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH1_EN_CFG_SGBE_GBOX_EPON_AH1_RX_MUX_SELECTED
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH1_EN_CFG_SGBE_GBOX_EPON_AH1_RX_MUX_SELECTED_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AH1_RX_MUX_SELECTED",
#if RU_INCLUDE_DESC
    "",
    "TDMR/squelch support accept only if mux selected matches this"
    "config."
    "If strobe mux0 is used for this gearbox set this to 1'd0"
    "If strobe mux1 is used for this gearbox set this to 1'd1",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH1_EN_CFG_SGBE_GBOX_EPON_AH1_RX_MUX_SELECTED_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH1_EN_CFG_SGBE_GBOX_EPON_AH1_RX_MUX_SELECTED_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH1_EN_CFG_SGBE_GBOX_EPON_AH1_RX_MUX_SELECTED_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH1_EN_CFG_SGBE_GBOX_EPON_AH1_RX_USE_MUX_SELECTED
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH1_EN_CFG_SGBE_GBOX_EPON_AH1_RX_USE_MUX_SELECTED_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AH1_RX_USE_MUX_SELECTED",
#if RU_INCLUDE_DESC
    "",
    "TDMR/squelch support accept only if mux selected matches this"
    "config."
    "Strobe mux that this gearbox is connected to (mux0, mux1 or mux2) is"
    "selected.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH1_EN_CFG_SGBE_GBOX_EPON_AH1_RX_USE_MUX_SELECTED_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH1_EN_CFG_SGBE_GBOX_EPON_AH1_RX_USE_MUX_SELECTED_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH1_EN_CFG_SGBE_GBOX_EPON_AH1_RX_USE_MUX_SELECTED_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH1_EN_CFG_SGBE_GBOX_EPON_AH1_RX_USE_BURST_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH1_EN_CFG_SGBE_GBOX_EPON_AH1_RX_USE_BURST_EN_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AH1_RX_USE_BURST_EN",
#if RU_INCLUDE_DESC
    "",
    "TDMR/squelch support accept only if burst enable.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH1_EN_CFG_SGBE_GBOX_EPON_AH1_RX_USE_BURST_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH1_EN_CFG_SGBE_GBOX_EPON_AH1_RX_USE_BURST_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH1_EN_CFG_SGBE_GBOX_EPON_AH1_RX_USE_BURST_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH1_EN_CFG_SGBE_GBOX_EPON_AH1_RX_2P5G_AE_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH1_EN_CFG_SGBE_GBOX_EPON_AH1_RX_2P5G_AE_EN_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AH1_RX_2P5G_AE_EN",
#if RU_INCLUDE_DESC
    "",
    "Enable RX 2.5G (3.125G 8b10b) AE circuit.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH1_EN_CFG_SGBE_GBOX_EPON_AH1_RX_2P5G_AE_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH1_EN_CFG_SGBE_GBOX_EPON_AH1_RX_2P5G_AE_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH1_EN_CFG_SGBE_GBOX_EPON_AH1_RX_2P5G_AE_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH1_EN_CFG_SGBE_GBOX_EPON_AH1_TX_2P5G_AE_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH1_EN_CFG_SGBE_GBOX_EPON_AH1_TX_2P5G_AE_EN_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AH1_TX_2P5G_AE_EN",
#if RU_INCLUDE_DESC
    "",
    "Enable TX 2.5G (3.125G 8b0b) AE circuit.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH1_EN_CFG_SGBE_GBOX_EPON_AH1_TX_2P5G_AE_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH1_EN_CFG_SGBE_GBOX_EPON_AH1_TX_2P5G_AE_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH1_EN_CFG_SGBE_GBOX_EPON_AH1_TX_2P5G_AE_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH1_EN_CFG_SGBE_GBOX_EPON_AH1_TX_2G_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH1_EN_CFG_SGBE_GBOX_EPON_AH1_TX_2G_EN_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AH1_TX_2G_EN",
#if RU_INCLUDE_DESC
    "",
    "Enable TURBO TX (2G) for 802.3ah circuit.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH1_EN_CFG_SGBE_GBOX_EPON_AH1_TX_2G_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH1_EN_CFG_SGBE_GBOX_EPON_AH1_TX_2G_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH1_EN_CFG_SGBE_GBOX_EPON_AH1_TX_2G_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH1_EN_CFG_SGBE_GBOX_EPON_AH1_STROBE_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH1_EN_CFG_SGBE_GBOX_EPON_AH1_STROBE_EN_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AH1_STROBE_EN",
#if RU_INCLUDE_DESC
    "",
    "Enable for 802.3ah strobe circuit.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH1_EN_CFG_SGBE_GBOX_EPON_AH1_STROBE_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH1_EN_CFG_SGBE_GBOX_EPON_AH1_STROBE_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH1_EN_CFG_SGBE_GBOX_EPON_AH1_STROBE_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH1_EN_CFG_SGBE_GBOX_EPON_AH1_TX_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH1_EN_CFG_SGBE_GBOX_EPON_AH1_TX_EN_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AH1_TX_EN",
#if RU_INCLUDE_DESC
    "",
    "Enable for 802.3ah TX circuit.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH1_EN_CFG_SGBE_GBOX_EPON_AH1_TX_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH1_EN_CFG_SGBE_GBOX_EPON_AH1_TX_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH1_EN_CFG_SGBE_GBOX_EPON_AH1_TX_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH1_EN_CFG_SGBE_GBOX_EPON_AH1_RX_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH1_EN_CFG_SGBE_GBOX_EPON_AH1_RX_EN_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AH1_RX_EN",
#if RU_INCLUDE_DESC
    "",
    "Enable for 802.3ah RX circuit.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH1_EN_CFG_SGBE_GBOX_EPON_AH1_RX_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH1_EN_CFG_SGBE_GBOX_EPON_AH1_RX_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH1_EN_CFG_SGBE_GBOX_EPON_AH1_RX_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH1_CLK_CTL_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH1_CLK_CTL_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH1_CLK_CTL_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH1_CLK_CTL_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH1_CLK_CTL_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH1_CLK_CTL_CFG_SGBE_GBOX_EPON_AH1_CKEN_MAC_CLK
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH1_CLK_CTL_CFG_SGBE_GBOX_EPON_AH1_CKEN_MAC_CLK_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AH1_CKEN_MAC_CLK",
#if RU_INCLUDE_DESC
    "",
    "Enable RX 125 MHz clock to MAC.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH1_CLK_CTL_CFG_SGBE_GBOX_EPON_AH1_CKEN_MAC_CLK_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH1_CLK_CTL_CFG_SGBE_GBOX_EPON_AH1_CKEN_MAC_CLK_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH1_CLK_CTL_CFG_SGBE_GBOX_EPON_AH1_CKEN_MAC_CLK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH1_RX_FIFO_CTL_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH1_RX_FIFO_CTL_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH1_RX_FIFO_CTL_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH1_RX_FIFO_CTL_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH1_RX_FIFO_CTL_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH1_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AH1_RX_FIFO_OFF_LD
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH1_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AH1_RX_FIFO_OFF_LD_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AH1_RX_FIFO_OFF_LD",
#if RU_INCLUDE_DESC
    "",
    "Write 1 to load 802.3ah geabox RX FIFO pointer offset."
    "This is to load read pointer = wr pointer - offset.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH1_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AH1_RX_FIFO_OFF_LD_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH1_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AH1_RX_FIFO_OFF_LD_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH1_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AH1_RX_FIFO_OFF_LD_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH1_RX_FIFO_CTL_RESERVED1
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH1_RX_FIFO_CTL_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH1_RX_FIFO_CTL_RESERVED1_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH1_RX_FIFO_CTL_RESERVED1_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH1_RX_FIFO_CTL_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH1_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AH1_RX_FIFO_OFF
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH1_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AH1_RX_FIFO_OFF_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AH1_RX_FIFO_OFF",
#if RU_INCLUDE_DESC
    "",
    "Value to offset read pointer from write pointer.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH1_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AH1_RX_FIFO_OFF_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH1_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AH1_RX_FIFO_OFF_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH1_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AH1_RX_FIFO_OFF_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH1_RX_FIFO_DELTA_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH1_RX_FIFO_DELTA_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH1_RX_FIFO_DELTA_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH1_RX_FIFO_DELTA_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH1_RX_FIFO_DELTA_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH1_RX_FIFO_DELTA_SGBE_GBOX_EPON_AH1_RX_FIFO_PTR_DELTA
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH1_RX_FIFO_DELTA_SGBE_GBOX_EPON_AH1_RX_FIFO_PTR_DELTA_FIELD =
{
    "SGBE_GBOX_EPON_AH1_RX_FIFO_PTR_DELTA",
#if RU_INCLUDE_DESC
    "",
    "RX FIFO pointer delta."
    "This is to wr pointer value that is caputured when the read pointe"
    "is zero.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH1_RX_FIFO_DELTA_SGBE_GBOX_EPON_AH1_RX_FIFO_PTR_DELTA_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH1_RX_FIFO_DELTA_SGBE_GBOX_EPON_AH1_RX_FIFO_PTR_DELTA_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH1_RX_FIFO_DELTA_SGBE_GBOX_EPON_AH1_RX_FIFO_PTR_DELTA_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH1_TX_FIFO_CTL_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH1_TX_FIFO_CTL_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH1_TX_FIFO_CTL_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH1_TX_FIFO_CTL_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH1_TX_FIFO_CTL_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH1_TX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AH1_TX_FIFO_OFF_LD
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH1_TX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AH1_TX_FIFO_OFF_LD_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AH1_TX_FIFO_OFF_LD",
#if RU_INCLUDE_DESC
    "",
    "Write 1 to load 802.3ah geabox TX FIFO pointer offset."
    "This is to load read pointer = wr pointer - offset.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH1_TX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AH1_TX_FIFO_OFF_LD_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH1_TX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AH1_TX_FIFO_OFF_LD_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH1_TX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AH1_TX_FIFO_OFF_LD_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH1_TX_FIFO_CTL_RESERVED1
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH1_TX_FIFO_CTL_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH1_TX_FIFO_CTL_RESERVED1_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH1_TX_FIFO_CTL_RESERVED1_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH1_TX_FIFO_CTL_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH1_TX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AH1_TX_FIFO_OFF
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH1_TX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AH1_TX_FIFO_OFF_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AH1_TX_FIFO_OFF",
#if RU_INCLUDE_DESC
    "",
    "Value to offset read pointer from write pointer.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH1_TX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AH1_TX_FIFO_OFF_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH1_TX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AH1_TX_FIFO_OFF_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH1_TX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AH1_TX_FIFO_OFF_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH1_TX_FIFO_DELTA_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH1_TX_FIFO_DELTA_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH1_TX_FIFO_DELTA_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH1_TX_FIFO_DELTA_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH1_TX_FIFO_DELTA_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH1_TX_FIFO_DELTA_SGBE_GBOX_EPON_AH1_TX_FIFO_PTR_DELTA
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH1_TX_FIFO_DELTA_SGBE_GBOX_EPON_AH1_TX_FIFO_PTR_DELTA_FIELD =
{
    "SGBE_GBOX_EPON_AH1_TX_FIFO_PTR_DELTA",
#if RU_INCLUDE_DESC
    "",
    "TX FIFO pointer delta."
    "This is to wr pointer value that is caputured when the read pointe"
    "is zero.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH1_TX_FIFO_DELTA_SGBE_GBOX_EPON_AH1_TX_FIFO_PTR_DELTA_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH1_TX_FIFO_DELTA_SGBE_GBOX_EPON_AH1_TX_FIFO_PTR_DELTA_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH1_TX_FIFO_DELTA_SGBE_GBOX_EPON_AH1_TX_FIFO_PTR_DELTA_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH1_GBID_FORCE_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH1_GBID_FORCE_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH1_GBID_FORCE_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH1_GBID_FORCE_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH1_GBID_FORCE_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH1_GBID_FORCE_CFG_SGBE_GBOX_EPON_AH1_GBID
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH1_GBID_FORCE_CFG_SGBE_GBOX_EPON_AH1_GBID_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AH1_GBID",
#if RU_INCLUDE_DESC
    "",
    "Force GBID value for EPON AH1 gearbox",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH1_GBID_FORCE_CFG_SGBE_GBOX_EPON_AH1_GBID_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH1_GBID_FORCE_CFG_SGBE_GBOX_EPON_AH1_GBID_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH1_GBID_FORCE_CFG_SGBE_GBOX_EPON_AH1_GBID_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH1_GBID_FORCE_CFG_SGBE_GBOX_EPON_AH1_GBID_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH1_GBID_FORCE_CFG_SGBE_GBOX_EPON_AH1_GBID_EN_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AH1_GBID_EN",
#if RU_INCLUDE_DESC
    "",
    "Use GBID value for EPON AH1 gearbox, default is on",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH1_GBID_FORCE_CFG_SGBE_GBOX_EPON_AH1_GBID_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH1_GBID_FORCE_CFG_SGBE_GBOX_EPON_AH1_GBID_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH1_GBID_FORCE_CFG_SGBE_GBOX_EPON_AH1_GBID_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH1_WORDMODE_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH1_WORDMODE_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH1_WORDMODE_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH1_WORDMODE_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH1_WORDMODE_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH1_WORDMODE_CFG_SGBE_GBOX_EPON_AH1_RX_WORDMODE
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH1_WORDMODE_CFG_SGBE_GBOX_EPON_AH1_RX_WORDMODE_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AH1_RX_WORDMODE",
#if RU_INCLUDE_DESC
    "",
    "Wordmode value for EPON AH gearbox."
    "Default is 2b (1G EPON), DO NOT CHANGE."
    "3'h5 = 2b"
    "3'h6 = 4b"
    "3'h1 = 16b"
    "3'h4 = 40b",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH1_WORDMODE_CFG_SGBE_GBOX_EPON_AH1_RX_WORDMODE_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH1_WORDMODE_CFG_SGBE_GBOX_EPON_AH1_RX_WORDMODE_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH1_WORDMODE_CFG_SGBE_GBOX_EPON_AH1_RX_WORDMODE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH1_RX_BE_WIN_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH1_RX_BE_WIN_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH1_RX_BE_WIN_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH1_RX_BE_WIN_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH1_RX_BE_WIN_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH1_RX_BE_WIN_CFG_SGBE_GBOX_EPON_AH1_RX_BE_WIN_SIZ
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH1_RX_BE_WIN_CFG_SGBE_GBOX_EPON_AH1_RX_BE_WIN_SIZ_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AH1_RX_BE_WIN_SIZ",
#if RU_INCLUDE_DESC
    "",
    "Size of window to pass BE to MAC.  Gates off the tail of BE."
    "Ticks of 625, defalut is 0",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH1_RX_BE_WIN_CFG_SGBE_GBOX_EPON_AH1_RX_BE_WIN_SIZ_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH1_RX_BE_WIN_CFG_SGBE_GBOX_EPON_AH1_RX_BE_WIN_SIZ_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH1_RX_BE_WIN_CFG_SGBE_GBOX_EPON_AH1_RX_BE_WIN_SIZ_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH1_RX_BE_WIN_RESERVED1
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH1_RX_BE_WIN_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH1_RX_BE_WIN_RESERVED1_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH1_RX_BE_WIN_RESERVED1_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH1_RX_BE_WIN_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AH1_RX_BE_WIN_CFG_SGBE_GBOX_EPON_AH1_RX_BE_WIN_DEL
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AH1_RX_BE_WIN_CFG_SGBE_GBOX_EPON_AH1_RX_BE_WIN_DEL_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AH1_RX_BE_WIN_DEL",
#if RU_INCLUDE_DESC
    "",
    "Delay before windows open to allow BE to pass to MAC.  Gates off the"
    "head of BE."
    "Ticks of 625, defalut is 0",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH1_RX_BE_WIN_CFG_SGBE_GBOX_EPON_AH1_RX_BE_WIN_DEL_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AH1_RX_BE_WIN_CFG_SGBE_GBOX_EPON_AH1_RX_BE_WIN_DEL_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AH1_RX_BE_WIN_CFG_SGBE_GBOX_EPON_AH1_RX_BE_WIN_DEL_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AV0_RST_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AV0_RST_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV0_RST_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AV0_RST_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AV0_RST_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AV0_RST_CFG_SGBE_GBOX_EPON_AV0_RSTN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AV0_RST_CFG_SGBE_GBOX_EPON_AV0_RSTN_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AV0_RSTN",
#if RU_INCLUDE_DESC
    "",
    "Active low async reset for entire 802.3av gearbox."
    "This reset stops clocks from being passed to MAC.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV0_RST_CFG_SGBE_GBOX_EPON_AV0_RSTN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AV0_RST_CFG_SGBE_GBOX_EPON_AV0_RSTN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AV0_RST_CFG_SGBE_GBOX_EPON_AV0_RSTN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AV0_EN_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AV0_EN_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV0_EN_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AV0_EN_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AV0_EN_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AV0_EN_CFG_SGBE_GBOX_EPON_AV0_RX_TDMR_RESTART_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AV0_EN_CFG_SGBE_GBOX_EPON_AV0_RX_TDMR_RESTART_EN_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AV0_RX_TDMR_RESTART_EN",
#if RU_INCLUDE_DESC
    "",
    "JIRA HWBCM68650-384"
    "TDMR support.  Use rising edge of BE to reset/restart gearbox"
    "This is for 802.3ah/802.3av TDMR to support gapped clock",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV0_EN_CFG_SGBE_GBOX_EPON_AV0_RX_TDMR_RESTART_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AV0_EN_CFG_SGBE_GBOX_EPON_AV0_RX_TDMR_RESTART_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AV0_EN_CFG_SGBE_GBOX_EPON_AV0_RX_TDMR_RESTART_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AV0_EN_RESERVED1
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AV0_EN_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV0_EN_RESERVED1_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AV0_EN_RESERVED1_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AV0_EN_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AV0_EN_CFG_SGBE_GBOX_EPON_AV0_RX_MUX_SELECTED
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AV0_EN_CFG_SGBE_GBOX_EPON_AV0_RX_MUX_SELECTED_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AV0_RX_MUX_SELECTED",
#if RU_INCLUDE_DESC
    "",
    "TDMR/squelch support accept only if mux selected matches this"
    "config."
    "If strobe mux0 is used for this gearbox set this to 1'd0"
    "If strobe mux1 is used for this gearbox set this to 1'd1",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV0_EN_CFG_SGBE_GBOX_EPON_AV0_RX_MUX_SELECTED_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AV0_EN_CFG_SGBE_GBOX_EPON_AV0_RX_MUX_SELECTED_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AV0_EN_CFG_SGBE_GBOX_EPON_AV0_RX_MUX_SELECTED_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AV0_EN_CFG_SGBE_GBOX_EPON_AV0_RX_USE_MUX_SELECTED
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AV0_EN_CFG_SGBE_GBOX_EPON_AV0_RX_USE_MUX_SELECTED_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AV0_RX_USE_MUX_SELECTED",
#if RU_INCLUDE_DESC
    "",
    "TDMR/squelch support accept only if mux selected matches this"
    "config."
    "Strobe mux that this gearbox is connected to (mux0, mux1 or mux2) is"
    "selected.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV0_EN_CFG_SGBE_GBOX_EPON_AV0_RX_USE_MUX_SELECTED_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AV0_EN_CFG_SGBE_GBOX_EPON_AV0_RX_USE_MUX_SELECTED_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AV0_EN_CFG_SGBE_GBOX_EPON_AV0_RX_USE_MUX_SELECTED_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AV0_EN_CFG_SGBE_GBOX_EPON_AV0_RX_USE_BURST_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AV0_EN_CFG_SGBE_GBOX_EPON_AV0_RX_USE_BURST_EN_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AV0_RX_USE_BURST_EN",
#if RU_INCLUDE_DESC
    "",
    "TDMR/squelch support accept only if burst enable.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV0_EN_CFG_SGBE_GBOX_EPON_AV0_RX_USE_BURST_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AV0_EN_CFG_SGBE_GBOX_EPON_AV0_RX_USE_BURST_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AV0_EN_CFG_SGBE_GBOX_EPON_AV0_RX_USE_BURST_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AV0_EN_CFG_SGBE_GBOX_EPON_AV0_STROBE_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AV0_EN_CFG_SGBE_GBOX_EPON_AV0_STROBE_EN_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AV0_STROBE_EN",
#if RU_INCLUDE_DESC
    "",
    "Enable for 802.3av strobe circuit.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV0_EN_CFG_SGBE_GBOX_EPON_AV0_STROBE_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AV0_EN_CFG_SGBE_GBOX_EPON_AV0_STROBE_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AV0_EN_CFG_SGBE_GBOX_EPON_AV0_STROBE_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AV0_EN_CFG_SGBE_GBOX_EPON_AV0_TX_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AV0_EN_CFG_SGBE_GBOX_EPON_AV0_TX_EN_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AV0_TX_EN",
#if RU_INCLUDE_DESC
    "",
    "Enable for 802.3av TX circuit.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV0_EN_CFG_SGBE_GBOX_EPON_AV0_TX_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AV0_EN_CFG_SGBE_GBOX_EPON_AV0_TX_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AV0_EN_CFG_SGBE_GBOX_EPON_AV0_TX_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AV0_EN_CFG_SGBE_GBOX_EPON_AV0_RX_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AV0_EN_CFG_SGBE_GBOX_EPON_AV0_RX_EN_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AV0_RX_EN",
#if RU_INCLUDE_DESC
    "",
    "Enable for 802.3av RX circuit.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV0_EN_CFG_SGBE_GBOX_EPON_AV0_RX_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AV0_EN_CFG_SGBE_GBOX_EPON_AV0_RX_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AV0_EN_CFG_SGBE_GBOX_EPON_AV0_RX_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AV0_CLK_CTL_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AV0_CLK_CTL_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV0_CLK_CTL_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AV0_CLK_CTL_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AV0_CLK_CTL_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AV0_CLK_CTL_CFG_SGBE_GBOX_EPON_AV0_CKEN_MAC_CLK
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AV0_CLK_CTL_CFG_SGBE_GBOX_EPON_AV0_CKEN_MAC_CLK_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AV0_CKEN_MAC_CLK",
#if RU_INCLUDE_DESC
    "",
    "Enable 161 MHz clock for RX path to MAC."
    "This 161 MHz clock is derived from div4 from 644 MHz.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV0_CLK_CTL_CFG_SGBE_GBOX_EPON_AV0_CKEN_MAC_CLK_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AV0_CLK_CTL_CFG_SGBE_GBOX_EPON_AV0_CKEN_MAC_CLK_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AV0_CLK_CTL_CFG_SGBE_GBOX_EPON_AV0_CKEN_MAC_CLK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AV0_CLK_CTL_CFG_SGBE_GBOX_EPON_AV0_CKEN_RX_CLK1
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AV0_CLK_CTL_CFG_SGBE_GBOX_EPON_AV0_CKEN_RX_CLK1_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AV0_CKEN_RX_CLK1",
#if RU_INCLUDE_DESC
    "",
    "Enable clock to divider to generate 161 MHz for RX/TX.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV0_CLK_CTL_CFG_SGBE_GBOX_EPON_AV0_CKEN_RX_CLK1_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AV0_CLK_CTL_CFG_SGBE_GBOX_EPON_AV0_CKEN_RX_CLK1_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AV0_CLK_CTL_CFG_SGBE_GBOX_EPON_AV0_CKEN_RX_CLK1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AV0_CLK_CTL_CFG_SGBE_GBOX_EPON_AV0_CKEN_TX_CLK1
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AV0_CLK_CTL_CFG_SGBE_GBOX_EPON_AV0_CKEN_TX_CLK1_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AV0_CKEN_TX_CLK1",
#if RU_INCLUDE_DESC
    "",
    "Enable clock to divider to generate 161 MHz for RX/TX.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV0_CLK_CTL_CFG_SGBE_GBOX_EPON_AV0_CKEN_TX_CLK1_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AV0_CLK_CTL_CFG_SGBE_GBOX_EPON_AV0_CKEN_TX_CLK1_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AV0_CLK_CTL_CFG_SGBE_GBOX_EPON_AV0_CKEN_TX_CLK1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AV0_CLK_CTL_CFG_SGBE_GBOX_EPON_AV0_CLK644_SEL
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AV0_CLK_CTL_CFG_SGBE_GBOX_EPON_AV0_CLK644_SEL_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AV0_CLK644_SEL",
#if RU_INCLUDE_DESC
    "",
    "Select clock to use for div4."
    "Both clock should be disabled when changing this select"
    "0 = tx_clk1 = 644. Default"
    "1 = rx_clk1 = 644. Used for ca/av TDMR only",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV0_CLK_CTL_CFG_SGBE_GBOX_EPON_AV0_CLK644_SEL_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AV0_CLK_CTL_CFG_SGBE_GBOX_EPON_AV0_CLK644_SEL_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AV0_CLK_CTL_CFG_SGBE_GBOX_EPON_AV0_CLK644_SEL_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AV0_CLK_CTL_CFG_SGBE_GBOX_EPON_AV0_DIV4_RSTN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AV0_CLK_CTL_CFG_SGBE_GBOX_EPON_AV0_DIV4_RSTN_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AV0_DIV4_RSTN",
#if RU_INCLUDE_DESC
    "",
    "Reset for clock divider to generate 161 MHz for RX/TX.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV0_CLK_CTL_CFG_SGBE_GBOX_EPON_AV0_DIV4_RSTN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AV0_CLK_CTL_CFG_SGBE_GBOX_EPON_AV0_DIV4_RSTN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AV0_CLK_CTL_CFG_SGBE_GBOX_EPON_AV0_DIV4_RSTN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AV0_RX_FIFO_CTL_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AV0_RX_FIFO_CTL_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV0_RX_FIFO_CTL_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AV0_RX_FIFO_CTL_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AV0_RX_FIFO_CTL_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AV0_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AV0_TX2RX_LOOP_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AV0_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AV0_TX2RX_LOOP_EN_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AV0_TX2RX_LOOP_EN",
#if RU_INCLUDE_DESC
    "",
    "TX to RX loopback enable.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV0_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AV0_TX2RX_LOOP_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AV0_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AV0_TX2RX_LOOP_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AV0_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AV0_TX2RX_LOOP_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AV0_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AV0_VALID_WAIT
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AV0_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AV0_VALID_WAIT_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AV0_VALID_WAIT",
#if RU_INCLUDE_DESC
    "",
    "RX FIFO wait before invalid time can be inserted."
    "This is minimum high time on data valid to MAC."
    "This is to make sure there are no toggel in valid (helps PCS)."
    "Default is 6'd36.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV0_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AV0_VALID_WAIT_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AV0_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AV0_VALID_WAIT_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AV0_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AV0_VALID_WAIT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AV0_RX_FIFO_DELTA_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AV0_RX_FIFO_DELTA_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV0_RX_FIFO_DELTA_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AV0_RX_FIFO_DELTA_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AV0_RX_FIFO_DELTA_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AV0_RX_FIFO_DELTA_SGBE_GBOX_EPON_AV0_RX_FIFO_PTR_DELTA
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AV0_RX_FIFO_DELTA_SGBE_GBOX_EPON_AV0_RX_FIFO_PTR_DELTA_FIELD =
{
    "SGBE_GBOX_EPON_AV0_RX_FIFO_PTR_DELTA",
#if RU_INCLUDE_DESC
    "",
    "RX FIFO pointer delta."
    "This is to wr pointer value that is caputured when the read pointe"
    "is zero.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV0_RX_FIFO_DELTA_SGBE_GBOX_EPON_AV0_RX_FIFO_PTR_DELTA_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AV0_RX_FIFO_DELTA_SGBE_GBOX_EPON_AV0_RX_FIFO_PTR_DELTA_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AV0_RX_FIFO_DELTA_SGBE_GBOX_EPON_AV0_RX_FIFO_PTR_DELTA_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AV0_TX_FIFO_CTL_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AV0_TX_FIFO_CTL_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV0_TX_FIFO_CTL_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AV0_TX_FIFO_CTL_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AV0_TX_FIFO_CTL_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AV0_TX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AV0_TX_FIFO_OFF_LD
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AV0_TX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AV0_TX_FIFO_OFF_LD_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AV0_TX_FIFO_OFF_LD",
#if RU_INCLUDE_DESC
    "",
    "Write 1 to load 802.3av geabox TX FIFO pointer offset."
    "This is to load read pointer = wr pointer - offset.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV0_TX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AV0_TX_FIFO_OFF_LD_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AV0_TX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AV0_TX_FIFO_OFF_LD_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AV0_TX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AV0_TX_FIFO_OFF_LD_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AV0_TX_FIFO_CTL_RESERVED1
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AV0_TX_FIFO_CTL_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV0_TX_FIFO_CTL_RESERVED1_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AV0_TX_FIFO_CTL_RESERVED1_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AV0_TX_FIFO_CTL_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AV0_TX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AV0_TX_FIFO_OFF
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AV0_TX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AV0_TX_FIFO_OFF_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AV0_TX_FIFO_OFF",
#if RU_INCLUDE_DESC
    "",
    "Value to offset read pointer from write pointer.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV0_TX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AV0_TX_FIFO_OFF_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AV0_TX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AV0_TX_FIFO_OFF_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AV0_TX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AV0_TX_FIFO_OFF_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AV0_TX_FIFO_DELTA_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AV0_TX_FIFO_DELTA_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV0_TX_FIFO_DELTA_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AV0_TX_FIFO_DELTA_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AV0_TX_FIFO_DELTA_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AV0_TX_FIFO_DELTA_SGBE_GBOX_EPON_AV0_TX_FIFO_PTR_DELTA
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AV0_TX_FIFO_DELTA_SGBE_GBOX_EPON_AV0_TX_FIFO_PTR_DELTA_FIELD =
{
    "SGBE_GBOX_EPON_AV0_TX_FIFO_PTR_DELTA",
#if RU_INCLUDE_DESC
    "",
    "TX FIFO pointer delta."
    "This is to wr pointer value that is caputured when the read pointe"
    "is zero.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV0_TX_FIFO_DELTA_SGBE_GBOX_EPON_AV0_TX_FIFO_PTR_DELTA_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AV0_TX_FIFO_DELTA_SGBE_GBOX_EPON_AV0_TX_FIFO_PTR_DELTA_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AV0_TX_FIFO_DELTA_SGBE_GBOX_EPON_AV0_TX_FIFO_PTR_DELTA_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AV0_GBID_FORCE_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AV0_GBID_FORCE_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV0_GBID_FORCE_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AV0_GBID_FORCE_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AV0_GBID_FORCE_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AV0_GBID_FORCE_CFG_SGBE_GBOX_EPON_AV0_GBID
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AV0_GBID_FORCE_CFG_SGBE_GBOX_EPON_AV0_GBID_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AV0_GBID",
#if RU_INCLUDE_DESC
    "",
    "Force GBID value for EPON AV0 gearbox",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV0_GBID_FORCE_CFG_SGBE_GBOX_EPON_AV0_GBID_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AV0_GBID_FORCE_CFG_SGBE_GBOX_EPON_AV0_GBID_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AV0_GBID_FORCE_CFG_SGBE_GBOX_EPON_AV0_GBID_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AV0_GBID_FORCE_CFG_SGBE_GBOX_EPON_AV0_GBID_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AV0_GBID_FORCE_CFG_SGBE_GBOX_EPON_AV0_GBID_EN_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AV0_GBID_EN",
#if RU_INCLUDE_DESC
    "",
    "Use GBID value for EPON AV0 gearbox, default is on",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV0_GBID_FORCE_CFG_SGBE_GBOX_EPON_AV0_GBID_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AV0_GBID_FORCE_CFG_SGBE_GBOX_EPON_AV0_GBID_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AV0_GBID_FORCE_CFG_SGBE_GBOX_EPON_AV0_GBID_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AV0_RX_WORDMODE_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AV0_RX_WORDMODE_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV0_RX_WORDMODE_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AV0_RX_WORDMODE_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AV0_RX_WORDMODE_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AV0_RX_WORDMODE_CFG_SGBE_GBOX_EPON_AV0_RX_WORDMODE
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AV0_RX_WORDMODE_CFG_SGBE_GBOX_EPON_AV0_RX_WORDMODE_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AV0_RX_WORDMODE",
#if RU_INCLUDE_DESC
    "",
    "Wordmode value for EPON AV gearbox."
    "Default is 16b (10G EPON)_, DO NOT CHANGE."
    "3'h5 = 2b"
    "3'h6 = 4b"
    "3'h1 = 16b"
    "3'h4 = 40b",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV0_RX_WORDMODE_CFG_SGBE_GBOX_EPON_AV0_RX_WORDMODE_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AV0_RX_WORDMODE_CFG_SGBE_GBOX_EPON_AV0_RX_WORDMODE_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AV0_RX_WORDMODE_CFG_SGBE_GBOX_EPON_AV0_RX_WORDMODE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AV0_RX_BE_WIN_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AV0_RX_BE_WIN_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV0_RX_BE_WIN_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AV0_RX_BE_WIN_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AV0_RX_BE_WIN_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AV0_RX_BE_WIN_CFG_SGBE_GBOX_EPON_AV0_RX_BE_WIN_SIZ
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AV0_RX_BE_WIN_CFG_SGBE_GBOX_EPON_AV0_RX_BE_WIN_SIZ_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AV0_RX_BE_WIN_SIZ",
#if RU_INCLUDE_DESC
    "",
    "Size of window to pass BE to MAC.  Gates off the tail of BE."
    "Ticks of 625, defalut is 0",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV0_RX_BE_WIN_CFG_SGBE_GBOX_EPON_AV0_RX_BE_WIN_SIZ_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AV0_RX_BE_WIN_CFG_SGBE_GBOX_EPON_AV0_RX_BE_WIN_SIZ_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AV0_RX_BE_WIN_CFG_SGBE_GBOX_EPON_AV0_RX_BE_WIN_SIZ_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AV0_RX_BE_WIN_RESERVED1
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AV0_RX_BE_WIN_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV0_RX_BE_WIN_RESERVED1_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AV0_RX_BE_WIN_RESERVED1_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AV0_RX_BE_WIN_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AV0_RX_BE_WIN_CFG_SGBE_GBOX_EPON_AV0_RX_BE_WIN_DEL
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AV0_RX_BE_WIN_CFG_SGBE_GBOX_EPON_AV0_RX_BE_WIN_DEL_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AV0_RX_BE_WIN_DEL",
#if RU_INCLUDE_DESC
    "",
    "Delay before windows open to allow BE to pass to MAC.  Gates off the"
    "head of BE."
    "Ticks of 625, defalut is 0",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV0_RX_BE_WIN_CFG_SGBE_GBOX_EPON_AV0_RX_BE_WIN_DEL_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AV0_RX_BE_WIN_CFG_SGBE_GBOX_EPON_AV0_RX_BE_WIN_DEL_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AV0_RX_BE_WIN_CFG_SGBE_GBOX_EPON_AV0_RX_BE_WIN_DEL_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AV1_RST_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AV1_RST_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV1_RST_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AV1_RST_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AV1_RST_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AV1_RST_CFG_SGBE_GBOX_EPON_AV1_RSTN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AV1_RST_CFG_SGBE_GBOX_EPON_AV1_RSTN_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AV1_RSTN",
#if RU_INCLUDE_DESC
    "",
    "Active low async reset for entire 802.3av gearbox."
    "This reset stops clocks from being passed to MAC.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV1_RST_CFG_SGBE_GBOX_EPON_AV1_RSTN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AV1_RST_CFG_SGBE_GBOX_EPON_AV1_RSTN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AV1_RST_CFG_SGBE_GBOX_EPON_AV1_RSTN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AV1_EN_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AV1_EN_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV1_EN_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AV1_EN_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AV1_EN_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AV1_EN_CFG_SGBE_GBOX_EPON_AV1_RX_TDMR_RESTART_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AV1_EN_CFG_SGBE_GBOX_EPON_AV1_RX_TDMR_RESTART_EN_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AV1_RX_TDMR_RESTART_EN",
#if RU_INCLUDE_DESC
    "",
    "JIRA HWBCM68650-384"
    "TDMR support.  Use rising edge of BE to reset/restart gearbox"
    "This is for 802.3ah/802.3av TDMR to support gapped clock",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV1_EN_CFG_SGBE_GBOX_EPON_AV1_RX_TDMR_RESTART_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AV1_EN_CFG_SGBE_GBOX_EPON_AV1_RX_TDMR_RESTART_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AV1_EN_CFG_SGBE_GBOX_EPON_AV1_RX_TDMR_RESTART_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AV1_EN_RESERVED1
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AV1_EN_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV1_EN_RESERVED1_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AV1_EN_RESERVED1_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AV1_EN_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AV1_EN_CFG_SGBE_GBOX_EPON_AV1_RX_MUX_SELECTED
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AV1_EN_CFG_SGBE_GBOX_EPON_AV1_RX_MUX_SELECTED_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AV1_RX_MUX_SELECTED",
#if RU_INCLUDE_DESC
    "",
    "TDMR/squelch support accept only if mux selected matches this"
    "config."
    "If strobe mux0 is used for this gearbox set this to 1'd0"
    "If strobe mux1 is used for this gearbox set this to 1'd1",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV1_EN_CFG_SGBE_GBOX_EPON_AV1_RX_MUX_SELECTED_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AV1_EN_CFG_SGBE_GBOX_EPON_AV1_RX_MUX_SELECTED_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AV1_EN_CFG_SGBE_GBOX_EPON_AV1_RX_MUX_SELECTED_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AV1_EN_CFG_SGBE_GBOX_EPON_AV1_RX_USE_MUX_SELECTED
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AV1_EN_CFG_SGBE_GBOX_EPON_AV1_RX_USE_MUX_SELECTED_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AV1_RX_USE_MUX_SELECTED",
#if RU_INCLUDE_DESC
    "",
    "TDMR/squelch support accept only if mux selected matches this"
    "config."
    "Strobe mux that this gearbox is connected to (mux0, mux1 or mux2) is"
    "selected.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV1_EN_CFG_SGBE_GBOX_EPON_AV1_RX_USE_MUX_SELECTED_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AV1_EN_CFG_SGBE_GBOX_EPON_AV1_RX_USE_MUX_SELECTED_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AV1_EN_CFG_SGBE_GBOX_EPON_AV1_RX_USE_MUX_SELECTED_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AV1_EN_CFG_SGBE_GBOX_EPON_AV1_RX_USE_BURST_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AV1_EN_CFG_SGBE_GBOX_EPON_AV1_RX_USE_BURST_EN_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AV1_RX_USE_BURST_EN",
#if RU_INCLUDE_DESC
    "",
    "TDMR/squelch support accept only if burst enable.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV1_EN_CFG_SGBE_GBOX_EPON_AV1_RX_USE_BURST_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AV1_EN_CFG_SGBE_GBOX_EPON_AV1_RX_USE_BURST_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AV1_EN_CFG_SGBE_GBOX_EPON_AV1_RX_USE_BURST_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AV1_EN_CFG_SGBE_GBOX_EPON_AV1_STROBE_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AV1_EN_CFG_SGBE_GBOX_EPON_AV1_STROBE_EN_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AV1_STROBE_EN",
#if RU_INCLUDE_DESC
    "",
    "Enable for 802.3av strobe circuit.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV1_EN_CFG_SGBE_GBOX_EPON_AV1_STROBE_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AV1_EN_CFG_SGBE_GBOX_EPON_AV1_STROBE_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AV1_EN_CFG_SGBE_GBOX_EPON_AV1_STROBE_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AV1_EN_CFG_SGBE_GBOX_EPON_AV1_TX_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AV1_EN_CFG_SGBE_GBOX_EPON_AV1_TX_EN_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AV1_TX_EN",
#if RU_INCLUDE_DESC
    "",
    "Enable for 802.3av TX circuit.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV1_EN_CFG_SGBE_GBOX_EPON_AV1_TX_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AV1_EN_CFG_SGBE_GBOX_EPON_AV1_TX_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AV1_EN_CFG_SGBE_GBOX_EPON_AV1_TX_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AV1_EN_CFG_SGBE_GBOX_EPON_AV1_RX_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AV1_EN_CFG_SGBE_GBOX_EPON_AV1_RX_EN_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AV1_RX_EN",
#if RU_INCLUDE_DESC
    "",
    "Enable for 802.3av RX circuit.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV1_EN_CFG_SGBE_GBOX_EPON_AV1_RX_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AV1_EN_CFG_SGBE_GBOX_EPON_AV1_RX_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AV1_EN_CFG_SGBE_GBOX_EPON_AV1_RX_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AV1_CLK_CTL_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AV1_CLK_CTL_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV1_CLK_CTL_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AV1_CLK_CTL_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AV1_CLK_CTL_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AV1_CLK_CTL_CFG_SGBE_GBOX_EPON_AV1_CKEN_MAC_CLK
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AV1_CLK_CTL_CFG_SGBE_GBOX_EPON_AV1_CKEN_MAC_CLK_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AV1_CKEN_MAC_CLK",
#if RU_INCLUDE_DESC
    "",
    "Enable 161 MHz clock for RX path to MAC."
    "This 161 MHz clock is derived from div4 from 644 MHz.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV1_CLK_CTL_CFG_SGBE_GBOX_EPON_AV1_CKEN_MAC_CLK_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AV1_CLK_CTL_CFG_SGBE_GBOX_EPON_AV1_CKEN_MAC_CLK_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AV1_CLK_CTL_CFG_SGBE_GBOX_EPON_AV1_CKEN_MAC_CLK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AV1_CLK_CTL_CFG_SGBE_GBOX_EPON_AV1_CKEN_RX_CLK1
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AV1_CLK_CTL_CFG_SGBE_GBOX_EPON_AV1_CKEN_RX_CLK1_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AV1_CKEN_RX_CLK1",
#if RU_INCLUDE_DESC
    "",
    "Enable clock to divider to generate 161 MHz for RX/TX.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV1_CLK_CTL_CFG_SGBE_GBOX_EPON_AV1_CKEN_RX_CLK1_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AV1_CLK_CTL_CFG_SGBE_GBOX_EPON_AV1_CKEN_RX_CLK1_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AV1_CLK_CTL_CFG_SGBE_GBOX_EPON_AV1_CKEN_RX_CLK1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AV1_CLK_CTL_CFG_SGBE_GBOX_EPON_AV1_CKEN_TX_CLK1
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AV1_CLK_CTL_CFG_SGBE_GBOX_EPON_AV1_CKEN_TX_CLK1_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AV1_CKEN_TX_CLK1",
#if RU_INCLUDE_DESC
    "",
    "Enable clock to divider to generate 161 MHz for RX/TX.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV1_CLK_CTL_CFG_SGBE_GBOX_EPON_AV1_CKEN_TX_CLK1_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AV1_CLK_CTL_CFG_SGBE_GBOX_EPON_AV1_CKEN_TX_CLK1_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AV1_CLK_CTL_CFG_SGBE_GBOX_EPON_AV1_CKEN_TX_CLK1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AV1_CLK_CTL_CFG_SGBE_GBOX_EPON_AV1_CLK644_SEL
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AV1_CLK_CTL_CFG_SGBE_GBOX_EPON_AV1_CLK644_SEL_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AV1_CLK644_SEL",
#if RU_INCLUDE_DESC
    "",
    "Select clock to use for div4."
    "Both clock should be disabled when changing this select"
    "0 = tx_clk1 = 644. Default"
    "1 = rx_clk1 = 644. Used for ca/av TDMR only",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV1_CLK_CTL_CFG_SGBE_GBOX_EPON_AV1_CLK644_SEL_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AV1_CLK_CTL_CFG_SGBE_GBOX_EPON_AV1_CLK644_SEL_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AV1_CLK_CTL_CFG_SGBE_GBOX_EPON_AV1_CLK644_SEL_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AV1_CLK_CTL_CFG_SGBE_GBOX_EPON_AV1_DIV4_RSTN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AV1_CLK_CTL_CFG_SGBE_GBOX_EPON_AV1_DIV4_RSTN_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AV1_DIV4_RSTN",
#if RU_INCLUDE_DESC
    "",
    "Reset for clock divider to generate 161 MHz for RX/TX.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV1_CLK_CTL_CFG_SGBE_GBOX_EPON_AV1_DIV4_RSTN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AV1_CLK_CTL_CFG_SGBE_GBOX_EPON_AV1_DIV4_RSTN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AV1_CLK_CTL_CFG_SGBE_GBOX_EPON_AV1_DIV4_RSTN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AV1_RX_FIFO_CTL_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AV1_RX_FIFO_CTL_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV1_RX_FIFO_CTL_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AV1_RX_FIFO_CTL_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AV1_RX_FIFO_CTL_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AV1_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AV1_TX2RX_LOOP_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AV1_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AV1_TX2RX_LOOP_EN_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AV1_TX2RX_LOOP_EN",
#if RU_INCLUDE_DESC
    "",
    "TX to RX loopback enable.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV1_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AV1_TX2RX_LOOP_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AV1_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AV1_TX2RX_LOOP_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AV1_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AV1_TX2RX_LOOP_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AV1_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AV1_VALID_WAIT
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AV1_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AV1_VALID_WAIT_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AV1_VALID_WAIT",
#if RU_INCLUDE_DESC
    "",
    "RX FIFO wait before invalid time can be inserted."
    "This is minimum high time on data valid to MAC."
    "This is to make sure there are no toggel in valid (helps PCS)."
    "Default is 6'd36.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV1_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AV1_VALID_WAIT_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AV1_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AV1_VALID_WAIT_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AV1_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AV1_VALID_WAIT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AV1_RX_FIFO_DELTA_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AV1_RX_FIFO_DELTA_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV1_RX_FIFO_DELTA_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AV1_RX_FIFO_DELTA_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AV1_RX_FIFO_DELTA_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AV1_RX_FIFO_DELTA_SGBE_GBOX_EPON_AV1_RX_FIFO_PTR_DELTA
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AV1_RX_FIFO_DELTA_SGBE_GBOX_EPON_AV1_RX_FIFO_PTR_DELTA_FIELD =
{
    "SGBE_GBOX_EPON_AV1_RX_FIFO_PTR_DELTA",
#if RU_INCLUDE_DESC
    "",
    "RX FIFO pointer delta."
    "This is to wr pointer value that is caputured when the read pointe"
    "is zero.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV1_RX_FIFO_DELTA_SGBE_GBOX_EPON_AV1_RX_FIFO_PTR_DELTA_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AV1_RX_FIFO_DELTA_SGBE_GBOX_EPON_AV1_RX_FIFO_PTR_DELTA_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AV1_RX_FIFO_DELTA_SGBE_GBOX_EPON_AV1_RX_FIFO_PTR_DELTA_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AV1_TX_FIFO_CTL_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AV1_TX_FIFO_CTL_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV1_TX_FIFO_CTL_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AV1_TX_FIFO_CTL_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AV1_TX_FIFO_CTL_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AV1_TX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AV1_TX_FIFO_OFF_LD
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AV1_TX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AV1_TX_FIFO_OFF_LD_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AV1_TX_FIFO_OFF_LD",
#if RU_INCLUDE_DESC
    "",
    "Write 1 to load 802.3av geabox TX FIFO pointer offset."
    "This is to load read pointer = wr pointer - offset.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV1_TX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AV1_TX_FIFO_OFF_LD_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AV1_TX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AV1_TX_FIFO_OFF_LD_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AV1_TX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AV1_TX_FIFO_OFF_LD_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AV1_TX_FIFO_CTL_RESERVED1
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AV1_TX_FIFO_CTL_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV1_TX_FIFO_CTL_RESERVED1_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AV1_TX_FIFO_CTL_RESERVED1_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AV1_TX_FIFO_CTL_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AV1_TX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AV1_TX_FIFO_OFF
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AV1_TX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AV1_TX_FIFO_OFF_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AV1_TX_FIFO_OFF",
#if RU_INCLUDE_DESC
    "",
    "Value to offset read pointer from write pointer.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV1_TX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AV1_TX_FIFO_OFF_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AV1_TX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AV1_TX_FIFO_OFF_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AV1_TX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AV1_TX_FIFO_OFF_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AV1_TX_FIFO_DELTA_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AV1_TX_FIFO_DELTA_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV1_TX_FIFO_DELTA_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AV1_TX_FIFO_DELTA_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AV1_TX_FIFO_DELTA_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AV1_TX_FIFO_DELTA_SGBE_GBOX_EPON_AV1_TX_FIFO_PTR_DELTA
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AV1_TX_FIFO_DELTA_SGBE_GBOX_EPON_AV1_TX_FIFO_PTR_DELTA_FIELD =
{
    "SGBE_GBOX_EPON_AV1_TX_FIFO_PTR_DELTA",
#if RU_INCLUDE_DESC
    "",
    "TX FIFO pointer delta."
    "This is to wr pointer value that is caputured when the read pointe"
    "is zero.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV1_TX_FIFO_DELTA_SGBE_GBOX_EPON_AV1_TX_FIFO_PTR_DELTA_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AV1_TX_FIFO_DELTA_SGBE_GBOX_EPON_AV1_TX_FIFO_PTR_DELTA_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AV1_TX_FIFO_DELTA_SGBE_GBOX_EPON_AV1_TX_FIFO_PTR_DELTA_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AV1_GBID_FORCE_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AV1_GBID_FORCE_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV1_GBID_FORCE_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AV1_GBID_FORCE_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AV1_GBID_FORCE_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AV1_GBID_FORCE_CFG_SGBE_GBOX_EPON_AV1_GBID
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AV1_GBID_FORCE_CFG_SGBE_GBOX_EPON_AV1_GBID_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AV1_GBID",
#if RU_INCLUDE_DESC
    "",
    "Force GBID value for EPON AV1 gearbox",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV1_GBID_FORCE_CFG_SGBE_GBOX_EPON_AV1_GBID_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AV1_GBID_FORCE_CFG_SGBE_GBOX_EPON_AV1_GBID_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AV1_GBID_FORCE_CFG_SGBE_GBOX_EPON_AV1_GBID_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AV1_GBID_FORCE_CFG_SGBE_GBOX_EPON_AV1_GBID_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AV1_GBID_FORCE_CFG_SGBE_GBOX_EPON_AV1_GBID_EN_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AV1_GBID_EN",
#if RU_INCLUDE_DESC
    "",
    "Use GBID value for EPON AV1 gearbox, default is on",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV1_GBID_FORCE_CFG_SGBE_GBOX_EPON_AV1_GBID_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AV1_GBID_FORCE_CFG_SGBE_GBOX_EPON_AV1_GBID_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AV1_GBID_FORCE_CFG_SGBE_GBOX_EPON_AV1_GBID_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AV1_RX_WORDMODE_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AV1_RX_WORDMODE_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV1_RX_WORDMODE_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AV1_RX_WORDMODE_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AV1_RX_WORDMODE_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AV1_RX_WORDMODE_CFG_SGBE_GBOX_EPON_AV1_RX_WORDMODE
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AV1_RX_WORDMODE_CFG_SGBE_GBOX_EPON_AV1_RX_WORDMODE_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AV1_RX_WORDMODE",
#if RU_INCLUDE_DESC
    "",
    "Wordmode value for EPON AV gearbox."
    "Default is 16b (10G EPON)_, DO NOT CHANGE."
    "3'h5 = 2b"
    "3'h6 = 4b"
    "3'h1 = 16b"
    "3'h4 = 40b",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV1_RX_WORDMODE_CFG_SGBE_GBOX_EPON_AV1_RX_WORDMODE_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AV1_RX_WORDMODE_CFG_SGBE_GBOX_EPON_AV1_RX_WORDMODE_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AV1_RX_WORDMODE_CFG_SGBE_GBOX_EPON_AV1_RX_WORDMODE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AV1_RX_BE_WIN_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AV1_RX_BE_WIN_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV1_RX_BE_WIN_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AV1_RX_BE_WIN_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AV1_RX_BE_WIN_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AV1_RX_BE_WIN_CFG_SGBE_GBOX_EPON_AV1_RX_BE_WIN_SIZ
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AV1_RX_BE_WIN_CFG_SGBE_GBOX_EPON_AV1_RX_BE_WIN_SIZ_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AV1_RX_BE_WIN_SIZ",
#if RU_INCLUDE_DESC
    "",
    "Size of window to pass BE to MAC.  Gates off the tail of BE."
    "Ticks of 644, defalut is 0",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV1_RX_BE_WIN_CFG_SGBE_GBOX_EPON_AV1_RX_BE_WIN_SIZ_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AV1_RX_BE_WIN_CFG_SGBE_GBOX_EPON_AV1_RX_BE_WIN_SIZ_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AV1_RX_BE_WIN_CFG_SGBE_GBOX_EPON_AV1_RX_BE_WIN_SIZ_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AV1_RX_BE_WIN_RESERVED1
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AV1_RX_BE_WIN_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV1_RX_BE_WIN_RESERVED1_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AV1_RX_BE_WIN_RESERVED1_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AV1_RX_BE_WIN_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_AV1_RX_BE_WIN_CFG_SGBE_GBOX_EPON_AV1_RX_BE_WIN_DEL
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_AV1_RX_BE_WIN_CFG_SGBE_GBOX_EPON_AV1_RX_BE_WIN_DEL_FIELD =
{
    "CFG_SGBE_GBOX_EPON_AV1_RX_BE_WIN_DEL",
#if RU_INCLUDE_DESC
    "",
    "Delay before windows open to allow BE to pass to MAC.  Gates off the"
    "head of BE."
    "Ticks of 644, defalut is 0",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV1_RX_BE_WIN_CFG_SGBE_GBOX_EPON_AV1_RX_BE_WIN_DEL_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_AV1_RX_BE_WIN_CFG_SGBE_GBOX_EPON_AV1_RX_BE_WIN_DEL_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_AV1_RX_BE_WIN_CFG_SGBE_GBOX_EPON_AV1_RX_BE_WIN_DEL_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_CA_RST_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_CA_RST_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_RST_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_CA_RST_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_CA_RST_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_CA_RST_CFG_SGBE_GBOX_EPON_CA_RSTN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_CA_RST_CFG_SGBE_GBOX_EPON_CA_RSTN_FIELD =
{
    "CFG_SGBE_GBOX_EPON_CA_RSTN",
#if RU_INCLUDE_DESC
    "",
    "Active low async reset for entire 802.3ca gearbox."
    "This reset stops clocks from being passed to MAC.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_RST_CFG_SGBE_GBOX_EPON_CA_RSTN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_CA_RST_CFG_SGBE_GBOX_EPON_CA_RSTN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_CA_RST_CFG_SGBE_GBOX_EPON_CA_RSTN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_CA_EN_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_CA_EN_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_EN_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_CA_EN_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_CA_EN_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_CA_EN_CFG_SGBE_GBOX_EPON_CA_STROBE_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_CA_EN_CFG_SGBE_GBOX_EPON_CA_STROBE_EN_FIELD =
{
    "CFG_SGBE_GBOX_EPON_CA_STROBE_EN",
#if RU_INCLUDE_DESC
    "",
    "Enable for 802.3ca strobe circuit.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_EN_CFG_SGBE_GBOX_EPON_CA_STROBE_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_CA_EN_CFG_SGBE_GBOX_EPON_CA_STROBE_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_CA_EN_CFG_SGBE_GBOX_EPON_CA_STROBE_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_CA_EN_CFG_SGBE_GBOX_EPON_CA_TX_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_CA_EN_CFG_SGBE_GBOX_EPON_CA_TX_EN_FIELD =
{
    "CFG_SGBE_GBOX_EPON_CA_TX_EN",
#if RU_INCLUDE_DESC
    "",
    "Enable for 802.3ca TX circuit.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_EN_CFG_SGBE_GBOX_EPON_CA_TX_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_CA_EN_CFG_SGBE_GBOX_EPON_CA_TX_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_CA_EN_CFG_SGBE_GBOX_EPON_CA_TX_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_CA_EN_CFG_SGBE_GBOX_EPON_CA_RX_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_CA_EN_CFG_SGBE_GBOX_EPON_CA_RX_EN_FIELD =
{
    "CFG_SGBE_GBOX_EPON_CA_RX_EN",
#if RU_INCLUDE_DESC
    "",
    "Enable for 802.3ca RX0 and RX1 circuit.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_EN_CFG_SGBE_GBOX_EPON_CA_RX_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_CA_EN_CFG_SGBE_GBOX_EPON_CA_RX_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_CA_EN_CFG_SGBE_GBOX_EPON_CA_RX_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_CA_CLK_CTL_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_CA_CLK_CTL_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_CLK_CTL_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_CA_CLK_CTL_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_CA_CLK_CTL_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_CA_CLK_CTL_CFG_SGBE_GBOX_EPON_CA_CKEN_MAC_CLK
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_CA_CLK_CTL_CFG_SGBE_GBOX_EPON_CA_CKEN_MAC_CLK_FIELD =
{
    "CFG_SGBE_GBOX_EPON_CA_CKEN_MAC_CLK",
#if RU_INCLUDE_DESC
    "",
    "Enable 402 MHz clock for RX path to MAC.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_CLK_CTL_CFG_SGBE_GBOX_EPON_CA_CKEN_MAC_CLK_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_CA_CLK_CTL_CFG_SGBE_GBOX_EPON_CA_CKEN_MAC_CLK_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_CA_CLK_CTL_CFG_SGBE_GBOX_EPON_CA_CKEN_MAC_CLK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX1_MASK_FIFO_OVERFLOW_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX1_MASK_FIFO_OVERFLOW_EN_FIELD =
{
    "CFG_SGBE_GBOX_EPON_CA_RX1_MASK_FIFO_OVERFLOW_EN",
#if RU_INCLUDE_DESC
    "",
    "Added for B0"
    "For some case during a flush a pointer collision can occur."
    "Mask FIFO overflow interrupt."
    "This feature is on by defalut",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX1_MASK_FIFO_OVERFLOW_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX1_MASK_FIFO_OVERFLOW_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX1_MASK_FIFO_OVERFLOW_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX0_MASK_FIFO_OVERFLOW_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX0_MASK_FIFO_OVERFLOW_EN_FIELD =
{
    "CFG_SGBE_GBOX_EPON_CA_RX0_MASK_FIFO_OVERFLOW_EN",
#if RU_INCLUDE_DESC
    "",
    "Added for B0"
    "For some case during a flush a pointer collision can occur."
    "Mask FIFO overflow interrupt."
    "This feature is on by defalut",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX0_MASK_FIFO_OVERFLOW_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX0_MASK_FIFO_OVERFLOW_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX0_MASK_FIFO_OVERFLOW_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX1_MASK_FIFO_WE_FOR_FLUSH
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX1_MASK_FIFO_WE_FOR_FLUSH_FIELD =
{
    "CFG_SGBE_GBOX_EPON_CA_RX1_MASK_FIFO_WE_FOR_FLUSH",
#if RU_INCLUDE_DESC
    "",
    "Added for B0"
    "For some case during a flush a pointer collision can occur."
    "This is a don't care but it can pose issues for gate sims."
    "This feature is on by defalut",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX1_MASK_FIFO_WE_FOR_FLUSH_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX1_MASK_FIFO_WE_FOR_FLUSH_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX1_MASK_FIFO_WE_FOR_FLUSH_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX0_MASK_FIFO_WE_FOR_FLUSH
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX0_MASK_FIFO_WE_FOR_FLUSH_FIELD =
{
    "CFG_SGBE_GBOX_EPON_CA_RX0_MASK_FIFO_WE_FOR_FLUSH",
#if RU_INCLUDE_DESC
    "",
    "Added for B0"
    "For some case during a flush a pointer collision can occur."
    "This is a don't care but it can pose issues for gate sims."
    "This feature is on by defalut",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX0_MASK_FIFO_WE_FOR_FLUSH_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX0_MASK_FIFO_WE_FOR_FLUSH_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX0_MASK_FIFO_WE_FOR_FLUSH_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX1_RATE_FORCE_VAL
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX1_RATE_FORCE_VAL_FIELD =
{
    "CFG_SGBE_GBOX_EPON_CA_RX1_RATE_FORCE_VAL",
#if RU_INCLUDE_DESC
    "",
    "Force the rate value. 0 = 10G, 1 = 25GUse this for P2P if using RX1",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX1_RATE_FORCE_VAL_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX1_RATE_FORCE_VAL_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX1_RATE_FORCE_VAL_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX1_RATE_FORCE_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX1_RATE_FORCE_EN_FIELD =
{
    "CFG_SGBE_GBOX_EPON_CA_RX1_RATE_FORCE_EN",
#if RU_INCLUDE_DESC
    "",
    "Force the rate enable.Use this for P2P if using RX1",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX1_RATE_FORCE_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX1_RATE_FORCE_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX1_RATE_FORCE_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX0_RATE_FORCE_VAL
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX0_RATE_FORCE_VAL_FIELD =
{
    "CFG_SGBE_GBOX_EPON_CA_RX0_RATE_FORCE_VAL",
#if RU_INCLUDE_DESC
    "",
    "Force the rate value. 0 = 10G, 1 = 25GUse this for P2P if using RX0",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX0_RATE_FORCE_VAL_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX0_RATE_FORCE_VAL_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX0_RATE_FORCE_VAL_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX0_RATE_FORCE_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX0_RATE_FORCE_EN_FIELD =
{
    "CFG_SGBE_GBOX_EPON_CA_RX0_RATE_FORCE_EN",
#if RU_INCLUDE_DESC
    "",
    "Force the rate enable.Use this for P2P if using RX0",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX0_RATE_FORCE_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX0_RATE_FORCE_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX0_RATE_FORCE_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_RESERVED1
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_RESERVED1_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_RESERVED1_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX1_MUX_SELECTED
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX1_MUX_SELECTED_FIELD =
{
    "CFG_SGBE_GBOX_EPON_CA_RX1_MUX_SELECTED",
#if RU_INCLUDE_DESC
    "",
    "TDMR/squelch support accept only if mux selected matches this"
    "config."
    "If strobe mux0 is used for this gearbox set this to 1'd0"
    "If strobe mux1 is used for this gearbox set this to 1'd1",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX1_MUX_SELECTED_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX1_MUX_SELECTED_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX1_MUX_SELECTED_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX1_USE_MUX_SELECTED
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX1_USE_MUX_SELECTED_FIELD =
{
    "CFG_SGBE_GBOX_EPON_CA_RX1_USE_MUX_SELECTED",
#if RU_INCLUDE_DESC
    "",
    "TDMR/squelch support accept only if mux selected matches this"
    "config."
    "Strobe mux that this gearbox is connected to (mux0, mux1 or mux2) is"
    "selected.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX1_USE_MUX_SELECTED_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX1_USE_MUX_SELECTED_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX1_USE_MUX_SELECTED_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX1_USE_BURST_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX1_USE_BURST_EN_FIELD =
{
    "CFG_SGBE_GBOX_EPON_CA_RX1_USE_BURST_EN",
#if RU_INCLUDE_DESC
    "",
    "TDMR/squelch support accept only if burst enable.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX1_USE_BURST_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX1_USE_BURST_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX1_USE_BURST_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_RESERVED2
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_RESERVED2_FIELD =
{
    "RESERVED2",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_RESERVED2_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_RESERVED2_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_RESERVED2_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX0_MUX_SELECTED
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX0_MUX_SELECTED_FIELD =
{
    "CFG_SGBE_GBOX_EPON_CA_RX0_MUX_SELECTED",
#if RU_INCLUDE_DESC
    "",
    "TDMR/squelch support accept only if mux selected matches this"
    "config."
    "If strobe mux0 is used for this gearbox set this to 1'd0"
    "If strobe mux1 is used for this gearbox set this to 1'd1",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX0_MUX_SELECTED_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX0_MUX_SELECTED_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX0_MUX_SELECTED_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX0_USE_MUX_SELECTED
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX0_USE_MUX_SELECTED_FIELD =
{
    "CFG_SGBE_GBOX_EPON_CA_RX0_USE_MUX_SELECTED",
#if RU_INCLUDE_DESC
    "",
    "TDMR/squelch support accept only if mux selected matches this"
    "config."
    "Strobe mux that this gearbox is connected to (mux0, mux1 or mux2) is"
    "selected.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX0_USE_MUX_SELECTED_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX0_USE_MUX_SELECTED_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX0_USE_MUX_SELECTED_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX0_USE_BURST_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX0_USE_BURST_EN_FIELD =
{
    "CFG_SGBE_GBOX_EPON_CA_RX0_USE_BURST_EN",
#if RU_INCLUDE_DESC
    "",
    "TDMR/squelch support accept only if burst enable.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX0_USE_BURST_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX0_USE_BURST_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX0_USE_BURST_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX_FORCE_SELECT_VAL
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX_FORCE_SELECT_VAL_FIELD =
{
    "CFG_SGBE_GBOX_EPON_CA_RX_FORCE_SELECT_VAL",
#if RU_INCLUDE_DESC
    "",
    "Force the selection of RX0 or RX1. 0 = RX0, 1 = RX1Use this for P2P",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX_FORCE_SELECT_VAL_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX_FORCE_SELECT_VAL_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX_FORCE_SELECT_VAL_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX_FORCE_SELECT_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX_FORCE_SELECT_EN_FIELD =
{
    "CFG_SGBE_GBOX_EPON_CA_RX_FORCE_SELECT_EN",
#if RU_INCLUDE_DESC
    "",
    "Force the selection of RX0 or RX1.Use this for P2P",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX_FORCE_SELECT_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX_FORCE_SELECT_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX_FORCE_SELECT_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_TX2RX_LOOP_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_TX2RX_LOOP_EN_FIELD =
{
    "CFG_SGBE_GBOX_EPON_CA_TX2RX_LOOP_EN",
#if RU_INCLUDE_DESC
    "",
    "TX to RX loopback enable.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_TX2RX_LOOP_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_TX2RX_LOOP_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_TX2RX_LOOP_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_VALID_WAIT
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_VALID_WAIT_FIELD =
{
    "CFG_SGBE_GBOX_EPON_CA_VALID_WAIT",
#if RU_INCLUDE_DESC
    "",
    "RX FIFO wait before invalid time can be inserted."
    "This is minimum high time on data valid to MAC."
    "This is to make sure there are no toggel in valid (helps PCS)."
    "Default is 6'd24.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_VALID_WAIT_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_VALID_WAIT_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_VALID_WAIT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_CA_RX0_FIFO_DELTA_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_CA_RX0_FIFO_DELTA_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_RX0_FIFO_DELTA_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX0_FIFO_DELTA_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX0_FIFO_DELTA_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_CA_RX0_FIFO_DELTA_SGBE_GBOX_EPON_CA_RX0_FIFO_PTR_DELTA
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_CA_RX0_FIFO_DELTA_SGBE_GBOX_EPON_CA_RX0_FIFO_PTR_DELTA_FIELD =
{
    "SGBE_GBOX_EPON_CA_RX0_FIFO_PTR_DELTA",
#if RU_INCLUDE_DESC
    "",
    "RX0 FIFO pointer delta."
    "This is to wr pointer value that is caputured when the read pointe"
    "is zero.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_RX0_FIFO_DELTA_SGBE_GBOX_EPON_CA_RX0_FIFO_PTR_DELTA_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX0_FIFO_DELTA_SGBE_GBOX_EPON_CA_RX0_FIFO_PTR_DELTA_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX0_FIFO_DELTA_SGBE_GBOX_EPON_CA_RX0_FIFO_PTR_DELTA_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_CA_RX1_FIFO_DELTA_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_CA_RX1_FIFO_DELTA_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_RX1_FIFO_DELTA_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX1_FIFO_DELTA_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX1_FIFO_DELTA_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_CA_RX1_FIFO_DELTA_SGBE_GBOX_EPON_CA_RX1_FIFO_PTR_DELTA
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_CA_RX1_FIFO_DELTA_SGBE_GBOX_EPON_CA_RX1_FIFO_PTR_DELTA_FIELD =
{
    "SGBE_GBOX_EPON_CA_RX1_FIFO_PTR_DELTA",
#if RU_INCLUDE_DESC
    "",
    "RX1 FIFO pointer delta."
    "This is to wr pointer value that is caputured when the read pointe"
    "is zero.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_RX1_FIFO_DELTA_SGBE_GBOX_EPON_CA_RX1_FIFO_PTR_DELTA_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX1_FIFO_DELTA_SGBE_GBOX_EPON_CA_RX1_FIFO_PTR_DELTA_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX1_FIFO_DELTA_SGBE_GBOX_EPON_CA_RX1_FIFO_PTR_DELTA_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_CA_TX_FIFO_CTL_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_CA_TX_FIFO_CTL_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_TX_FIFO_CTL_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_CA_TX_FIFO_CTL_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_CA_TX_FIFO_CTL_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_CA_TX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_TX_FIFO_FORCE_VLD_ON
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_CA_TX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_TX_FIFO_FORCE_VLD_ON_FIELD =
{
    "CFG_SGBE_GBOX_EPON_CA_TX_FIFO_FORCE_VLD_ON",
#if RU_INCLUDE_DESC
    "",
    "Added for B0"
    "Forces the TX gearbox to ignore valid from MAC."
    "This implies that it will act as if valid is continuously active."
    "Which implies 25G TX.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_TX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_TX_FIFO_FORCE_VLD_ON_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_CA_TX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_TX_FIFO_FORCE_VLD_ON_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_CA_TX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_TX_FIFO_FORCE_VLD_ON_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_CA_TX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_TX_FIFO_OFF_LD
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_CA_TX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_TX_FIFO_OFF_LD_FIELD =
{
    "CFG_SGBE_GBOX_EPON_CA_TX_FIFO_OFF_LD",
#if RU_INCLUDE_DESC
    "",
    "Write 1 to load 802.3ca geabox TX FIFO pointer offset."
    "This is to load read pointer = wr pointer - offset.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_TX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_TX_FIFO_OFF_LD_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_CA_TX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_TX_FIFO_OFF_LD_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_CA_TX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_TX_FIFO_OFF_LD_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_CA_TX_FIFO_CTL_RESERVED1
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_CA_TX_FIFO_CTL_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_TX_FIFO_CTL_RESERVED1_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_CA_TX_FIFO_CTL_RESERVED1_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_CA_TX_FIFO_CTL_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_CA_TX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_TX_FIFO_OFF
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_CA_TX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_TX_FIFO_OFF_FIELD =
{
    "CFG_SGBE_GBOX_EPON_CA_TX_FIFO_OFF",
#if RU_INCLUDE_DESC
    "",
    "Value to offset read pointer from write pointer.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_TX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_TX_FIFO_OFF_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_CA_TX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_TX_FIFO_OFF_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_CA_TX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_TX_FIFO_OFF_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_CA_TX_FIFO_DELTA_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_CA_TX_FIFO_DELTA_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_TX_FIFO_DELTA_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_CA_TX_FIFO_DELTA_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_CA_TX_FIFO_DELTA_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_CA_TX_FIFO_DELTA_SGBE_GBOX_EPON_CA_TX_FIFO_PTR_DELTA
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_CA_TX_FIFO_DELTA_SGBE_GBOX_EPON_CA_TX_FIFO_PTR_DELTA_FIELD =
{
    "SGBE_GBOX_EPON_CA_TX_FIFO_PTR_DELTA",
#if RU_INCLUDE_DESC
    "",
    "TX FIFO pointer delta."
    "This is to wr pointer value that is caputured when the read pointe"
    "is zero.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_TX_FIFO_DELTA_SGBE_GBOX_EPON_CA_TX_FIFO_PTR_DELTA_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_CA_TX_FIFO_DELTA_SGBE_GBOX_EPON_CA_TX_FIFO_PTR_DELTA_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_CA_TX_FIFO_DELTA_SGBE_GBOX_EPON_CA_TX_FIFO_PTR_DELTA_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_CA_GBID_FORCE_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_CA_GBID_FORCE_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_GBID_FORCE_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_CA_GBID_FORCE_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_CA_GBID_FORCE_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_CA_GBID_FORCE_CFG_SGBE_GBOX_EPON_CA_25G_GBID
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_CA_GBID_FORCE_CFG_SGBE_GBOX_EPON_CA_25G_GBID_FIELD =
{
    "CFG_SGBE_GBOX_EPON_CA_25G_GBID",
#if RU_INCLUDE_DESC
    "",
    "Force GBID value for EPON CA gearbox",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_GBID_FORCE_CFG_SGBE_GBOX_EPON_CA_25G_GBID_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_CA_GBID_FORCE_CFG_SGBE_GBOX_EPON_CA_25G_GBID_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_CA_GBID_FORCE_CFG_SGBE_GBOX_EPON_CA_25G_GBID_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_CA_GBID_FORCE_CFG_SGBE_GBOX_EPON_CA_10G_GBID
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_CA_GBID_FORCE_CFG_SGBE_GBOX_EPON_CA_10G_GBID_FIELD =
{
    "CFG_SGBE_GBOX_EPON_CA_10G_GBID",
#if RU_INCLUDE_DESC
    "",
    "Force GBID value for EPON CA gearbox",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_GBID_FORCE_CFG_SGBE_GBOX_EPON_CA_10G_GBID_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_CA_GBID_FORCE_CFG_SGBE_GBOX_EPON_CA_10G_GBID_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_CA_GBID_FORCE_CFG_SGBE_GBOX_EPON_CA_10G_GBID_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_CA_GBID_FORCE_RESERVED1
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_CA_GBID_FORCE_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_GBID_FORCE_RESERVED1_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_CA_GBID_FORCE_RESERVED1_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_CA_GBID_FORCE_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_CA_GBID_FORCE_CFG_SGBE_GBOX_EPON_CA_GBID_FORCE_SEL
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_CA_GBID_FORCE_CFG_SGBE_GBOX_EPON_CA_GBID_FORCE_SEL_FIELD =
{
    "CFG_SGBE_GBOX_EPON_CA_GBID_FORCE_SEL",
#if RU_INCLUDE_DESC
    "",
    "Select forced vlaue for GBID for EPON CA gearbox",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_GBID_FORCE_CFG_SGBE_GBOX_EPON_CA_GBID_FORCE_SEL_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_CA_GBID_FORCE_CFG_SGBE_GBOX_EPON_CA_GBID_FORCE_SEL_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_CA_GBID_FORCE_CFG_SGBE_GBOX_EPON_CA_GBID_FORCE_SEL_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_CA_GBID_FORCE_CFG_SGBE_GBOX_EPON_CA_GBID_FORCE
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_CA_GBID_FORCE_CFG_SGBE_GBOX_EPON_CA_GBID_FORCE_FIELD =
{
    "CFG_SGBE_GBOX_EPON_CA_GBID_FORCE",
#if RU_INCLUDE_DESC
    "",
    "Force GBID to fix value for EPON CA gearbox, static on select",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_GBID_FORCE_CFG_SGBE_GBOX_EPON_CA_GBID_FORCE_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_CA_GBID_FORCE_CFG_SGBE_GBOX_EPON_CA_GBID_FORCE_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_CA_GBID_FORCE_CFG_SGBE_GBOX_EPON_CA_GBID_FORCE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_CA_GBID_FORCE_CFG_SGBE_GBOX_EPON_CA_GBID_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_CA_GBID_FORCE_CFG_SGBE_GBOX_EPON_CA_GBID_EN_FIELD =
{
    "CFG_SGBE_GBOX_EPON_CA_GBID_EN",
#if RU_INCLUDE_DESC
    "",
    "Use GBID value for EPON CA gearbox, dynmaic on rate, default is on",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_GBID_FORCE_CFG_SGBE_GBOX_EPON_CA_GBID_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_CA_GBID_FORCE_CFG_SGBE_GBOX_EPON_CA_GBID_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_CA_GBID_FORCE_CFG_SGBE_GBOX_EPON_CA_GBID_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_CA_RX_WORDMODE_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_CA_RX_WORDMODE_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_WORDMODE_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_WORDMODE_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_WORDMODE_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_CA_RX_WORDMODE_CFG_SGBE_GBOX_EPON_CA_RX_WORDMODE_FORCE_SEL
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_CA_RX_WORDMODE_CFG_SGBE_GBOX_EPON_CA_RX_WORDMODE_FORCE_SEL_FIELD =
{
    "CFG_SGBE_GBOX_EPON_CA_RX_WORDMODE_FORCE_SEL",
#if RU_INCLUDE_DESC
    "",
    "Force which value is selected for wordmode."
    "0 = cfg_sgbe_gbox_epon_ca_10g_rx_wordmode"
    "1 = cfg_sgbe_gbox_epon_ca_25g_rx_wordmode",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_WORDMODE_CFG_SGBE_GBOX_EPON_CA_RX_WORDMODE_FORCE_SEL_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_WORDMODE_CFG_SGBE_GBOX_EPON_CA_RX_WORDMODE_FORCE_SEL_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_WORDMODE_CFG_SGBE_GBOX_EPON_CA_RX_WORDMODE_FORCE_SEL_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_CA_RX_WORDMODE_CFG_SGBE_GBOX_EPON_CA_RX_WORDMODE_FORCE
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_CA_RX_WORDMODE_CFG_SGBE_GBOX_EPON_CA_RX_WORDMODE_FORCE_FIELD =
{
    "CFG_SGBE_GBOX_EPON_CA_RX_WORDMODE_FORCE",
#if RU_INCLUDE_DESC
    "",
    "Force enable for wordmode.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_WORDMODE_CFG_SGBE_GBOX_EPON_CA_RX_WORDMODE_FORCE_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_WORDMODE_CFG_SGBE_GBOX_EPON_CA_RX_WORDMODE_FORCE_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_WORDMODE_CFG_SGBE_GBOX_EPON_CA_RX_WORDMODE_FORCE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_CA_RX_WORDMODE_RESERVED1
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_CA_RX_WORDMODE_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_WORDMODE_RESERVED1_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_WORDMODE_RESERVED1_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_WORDMODE_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_CA_RX_WORDMODE_CFG_SGBE_GBOX_EPON_CA_25G_RX_WORDMODE
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_CA_RX_WORDMODE_CFG_SGBE_GBOX_EPON_CA_25G_RX_WORDMODE_FIELD =
{
    "CFG_SGBE_GBOX_EPON_CA_25G_RX_WORDMODE",
#if RU_INCLUDE_DESC
    "",
    "Wordmode value for EPON CA gearbox."
    "Default is 40b (25G EPON)_, DO NOT CHANGE."
    "3'h5 = 2b"
    "3'h6 = 4b"
    "3'h1 = 16b"
    "3'h4 = 40b",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_WORDMODE_CFG_SGBE_GBOX_EPON_CA_25G_RX_WORDMODE_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_WORDMODE_CFG_SGBE_GBOX_EPON_CA_25G_RX_WORDMODE_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_WORDMODE_CFG_SGBE_GBOX_EPON_CA_25G_RX_WORDMODE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_CA_RX_WORDMODE_RESERVED2
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_CA_RX_WORDMODE_RESERVED2_FIELD =
{
    "RESERVED2",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_WORDMODE_RESERVED2_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_WORDMODE_RESERVED2_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_WORDMODE_RESERVED2_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_CA_RX_WORDMODE_CFG_SGBE_GBOX_EPON_CA_10G_RX_WORDMODE
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_CA_RX_WORDMODE_CFG_SGBE_GBOX_EPON_CA_10G_RX_WORDMODE_FIELD =
{
    "CFG_SGBE_GBOX_EPON_CA_10G_RX_WORDMODE",
#if RU_INCLUDE_DESC
    "",
    "Wordmode value for EPON CA gearbox."
    "Default is 16b (10G EPON)_, DO NOT CHANGE."
    "3'h5 = 2b"
    "3'h6 = 4b"
    "3'h1 = 16b"
    "3'h4 = 40b",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_WORDMODE_CFG_SGBE_GBOX_EPON_CA_10G_RX_WORDMODE_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_WORDMODE_CFG_SGBE_GBOX_EPON_CA_10G_RX_WORDMODE_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_WORDMODE_CFG_SGBE_GBOX_EPON_CA_10G_RX_WORDMODE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_CA_RX0_BE_WIN_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_CA_RX0_BE_WIN_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_RX0_BE_WIN_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX0_BE_WIN_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX0_BE_WIN_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_CA_RX0_BE_WIN_CFG_SGBE_GBOX_EPON_CA_RX0_BE_WIN_SIZ
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_CA_RX0_BE_WIN_CFG_SGBE_GBOX_EPON_CA_RX0_BE_WIN_SIZ_FIELD =
{
    "CFG_SGBE_GBOX_EPON_CA_RX0_BE_WIN_SIZ",
#if RU_INCLUDE_DESC
    "",
    "Size of window to pass BE to MAC.  Gates off the tail of BE."
    "Ticks of 625, defalut is 0",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_RX0_BE_WIN_CFG_SGBE_GBOX_EPON_CA_RX0_BE_WIN_SIZ_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX0_BE_WIN_CFG_SGBE_GBOX_EPON_CA_RX0_BE_WIN_SIZ_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX0_BE_WIN_CFG_SGBE_GBOX_EPON_CA_RX0_BE_WIN_SIZ_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_CA_RX0_BE_WIN_RESERVED1
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_CA_RX0_BE_WIN_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_RX0_BE_WIN_RESERVED1_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX0_BE_WIN_RESERVED1_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX0_BE_WIN_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_CA_RX0_BE_WIN_CFG_SGBE_GBOX_EPON_CA_RX0_BE_WIN_DEL
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_CA_RX0_BE_WIN_CFG_SGBE_GBOX_EPON_CA_RX0_BE_WIN_DEL_FIELD =
{
    "CFG_SGBE_GBOX_EPON_CA_RX0_BE_WIN_DEL",
#if RU_INCLUDE_DESC
    "",
    "Delay before windows open to allow BE to pass to MAC.  Gates off the"
    "head of BE."
    "Ticks of 625, defalut is 0",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_RX0_BE_WIN_CFG_SGBE_GBOX_EPON_CA_RX0_BE_WIN_DEL_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX0_BE_WIN_CFG_SGBE_GBOX_EPON_CA_RX0_BE_WIN_DEL_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX0_BE_WIN_CFG_SGBE_GBOX_EPON_CA_RX0_BE_WIN_DEL_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_CA_RX1_BE_WIN_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_CA_RX1_BE_WIN_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_RX1_BE_WIN_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX1_BE_WIN_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX1_BE_WIN_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_CA_RX1_BE_WIN_CFG_SGBE_GBOX_EPON_CA_RX1_BE_WIN_SIZ
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_CA_RX1_BE_WIN_CFG_SGBE_GBOX_EPON_CA_RX1_BE_WIN_SIZ_FIELD =
{
    "CFG_SGBE_GBOX_EPON_CA_RX1_BE_WIN_SIZ",
#if RU_INCLUDE_DESC
    "",
    "Size of window to pass BE to MAC.  Gates off the tail of BE."
    "Ticks of 644, defalut is 0",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_RX1_BE_WIN_CFG_SGBE_GBOX_EPON_CA_RX1_BE_WIN_SIZ_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX1_BE_WIN_CFG_SGBE_GBOX_EPON_CA_RX1_BE_WIN_SIZ_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX1_BE_WIN_CFG_SGBE_GBOX_EPON_CA_RX1_BE_WIN_SIZ_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_CA_RX1_BE_WIN_RESERVED1
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_CA_RX1_BE_WIN_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_RX1_BE_WIN_RESERVED1_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX1_BE_WIN_RESERVED1_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX1_BE_WIN_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_CA_RX1_BE_WIN_CFG_SGBE_GBOX_EPON_CA_RX1_BE_WIN_DEL
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_CA_RX1_BE_WIN_CFG_SGBE_GBOX_EPON_CA_RX1_BE_WIN_DEL_FIELD =
{
    "CFG_SGBE_GBOX_EPON_CA_RX1_BE_WIN_DEL",
#if RU_INCLUDE_DESC
    "",
    "Delay before windows open to allow BE to pass to MAC.  Gates off the"
    "head of BE."
    "Ticks of 644, defalut is 0",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_RX1_BE_WIN_CFG_SGBE_GBOX_EPON_CA_RX1_BE_WIN_DEL_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX1_BE_WIN_CFG_SGBE_GBOX_EPON_CA_RX1_BE_WIN_DEL_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX1_BE_WIN_CFG_SGBE_GBOX_EPON_CA_RX1_BE_WIN_DEL_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_CA_RX_RD_PTR_START_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_CA_RX_RD_PTR_START_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_RD_PTR_START_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_RD_PTR_START_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_RD_PTR_START_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_CA_RX_RD_PTR_START_CFG_SGBE_GBOX_EPON_CA_RD_PTR_START_25G
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_CA_RX_RD_PTR_START_CFG_SGBE_GBOX_EPON_CA_RD_PTR_START_25G_FIELD =
{
    "CFG_SGBE_GBOX_EPON_CA_RD_PTR_START_25G",
#if RU_INCLUDE_DESC
    "",
    "Added for B0"
    "Set read pointer starting point for rate changes to 25G."
    "defalut = 7",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_RD_PTR_START_CFG_SGBE_GBOX_EPON_CA_RD_PTR_START_25G_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_RD_PTR_START_CFG_SGBE_GBOX_EPON_CA_RD_PTR_START_25G_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_RD_PTR_START_CFG_SGBE_GBOX_EPON_CA_RD_PTR_START_25G_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_EPON_CA_RX_RD_PTR_START_CFG_SGBE_GBOX_EPON_CA_RD_PTR_START_10G
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_EPON_CA_RX_RD_PTR_START_CFG_SGBE_GBOX_EPON_CA_RD_PTR_START_10G_FIELD =
{
    "CFG_SGBE_GBOX_EPON_CA_RD_PTR_START_10G",
#if RU_INCLUDE_DESC
    "",
    "Added for B0"
    "Set read pointer starting point for rate changes to 10G."
    "defalut = 11",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_RD_PTR_START_CFG_SGBE_GBOX_EPON_CA_RD_PTR_START_10G_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_RD_PTR_START_CFG_SGBE_GBOX_EPON_CA_RD_PTR_START_10G_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_RD_PTR_START_CFG_SGBE_GBOX_EPON_CA_RD_PTR_START_10G_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE0_RST_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE0_RST_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE0_RST_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_RST_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_RST_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE0_RST_CFG_SGBE_GBOX_IEEE_AE0_RSTN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE0_RST_CFG_SGBE_GBOX_IEEE_AE0_RSTN_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE0_RSTN",
#if RU_INCLUDE_DESC
    "",
    "Active low async reset for entire IEEE AE gearbox."
    "This reset stops clocks from being passed to MAC.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE0_RST_CFG_SGBE_GBOX_IEEE_AE0_RSTN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_RST_CFG_SGBE_GBOX_IEEE_AE0_RSTN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_RST_CFG_SGBE_GBOX_IEEE_AE0_RSTN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE0_EN_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE0_EN_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE0_EN_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_EN_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_EN_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE0_EN_CFG_SGBE_GBOX_IEEE_AE0_TX_OS_MODE
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE0_EN_CFG_SGBE_GBOX_IEEE_AE0_TX_OS_MODE_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE0_TX_OS_MODE",
#if RU_INCLUDE_DESC
    "",
    "select TX OS for words to SERDES."
    "0 = OS1"
    "1 = OS2"
    "2 = OS4"
    "3 = OS8"
    ""
    "rate  D7S TX-W  TX-OS"
    "25 G    40      1"
    "10 G    40      1"
    "5 G    40      1"
    "5 G    40      2"
    "5 G    16      1"
    "5 G    16      2"
    "2.5 G   16      2"
    "2.5 G   40      4"
    "2.5 G   40      8"
    "2.5 G   16      1"
    "1 G    40      8",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE0_EN_CFG_SGBE_GBOX_IEEE_AE0_TX_OS_MODE_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_EN_CFG_SGBE_GBOX_IEEE_AE0_TX_OS_MODE_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_EN_CFG_SGBE_GBOX_IEEE_AE0_TX_OS_MODE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE0_EN_CFG_SGBE_GBOX_IEEE_AE0_TX_16B40B
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE0_EN_CFG_SGBE_GBOX_IEEE_AE0_TX_16B40B_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE0_TX_16B40B",
#if RU_INCLUDE_DESC
    "",
    "select TX word size to SERDES."
    "0 = 16b"
    "1 = 40b"
    ""
    "rate  D7S TX-W  TX-OS"
    "25 G    40      1"
    "10 G    40      1"
    "5 G    40      1"
    "5 G    40      2"
    "5 G    16      1"
    "5 G    16      2"
    "2.5 G   16      2"
    "2.5 G   40      4"
    "2.5 G   40      8"
    "2.5 G   16      1"
    "1 G    40      8",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE0_EN_CFG_SGBE_GBOX_IEEE_AE0_TX_16B40B_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_EN_CFG_SGBE_GBOX_IEEE_AE0_TX_16B40B_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_EN_CFG_SGBE_GBOX_IEEE_AE0_TX_16B40B_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE0_EN_CFG_SGBE_GBOX_IEEE_AE0_RX_MODE
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE0_EN_CFG_SGBE_GBOX_IEEE_AE0_RX_MODE_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE0_RX_MODE",
#if RU_INCLUDE_DESC
    "",
    "select RX word conversion mode."
    "0 = 2b to 40b."
    "1 = 4b to 40b."
    "2 = 16b to 40b."
    "3 = 40b to 40b.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE0_EN_CFG_SGBE_GBOX_IEEE_AE0_RX_MODE_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_EN_CFG_SGBE_GBOX_IEEE_AE0_RX_MODE_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_EN_CFG_SGBE_GBOX_IEEE_AE0_RX_MODE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE0_EN_CFG_SGBE_GBOX_IEEE_AE0_TX2RX_LOOP
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE0_EN_CFG_SGBE_GBOX_IEEE_AE0_TX2RX_LOOP_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE0_TX2RX_LOOP",
#if RU_INCLUDE_DESC
    "",
    "1 = select TX for RX, loopback",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE0_EN_CFG_SGBE_GBOX_IEEE_AE0_TX2RX_LOOP_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_EN_CFG_SGBE_GBOX_IEEE_AE0_TX2RX_LOOP_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_EN_CFG_SGBE_GBOX_IEEE_AE0_TX2RX_LOOP_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE0_EN_CFG_SGBE_GBOX_IEEE_AE0_STROBE_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE0_EN_CFG_SGBE_GBOX_IEEE_AE0_STROBE_EN_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE0_STROBE_EN",
#if RU_INCLUDE_DESC
    "",
    "Enable for IEEE AE strobe circuit.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE0_EN_CFG_SGBE_GBOX_IEEE_AE0_STROBE_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_EN_CFG_SGBE_GBOX_IEEE_AE0_STROBE_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_EN_CFG_SGBE_GBOX_IEEE_AE0_STROBE_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE0_EN_CFG_SGBE_GBOX_IEEE_AE0_TX_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE0_EN_CFG_SGBE_GBOX_IEEE_AE0_TX_EN_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE0_TX_EN",
#if RU_INCLUDE_DESC
    "",
    "Enable for IEEE AE TX circuit.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE0_EN_CFG_SGBE_GBOX_IEEE_AE0_TX_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_EN_CFG_SGBE_GBOX_IEEE_AE0_TX_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_EN_CFG_SGBE_GBOX_IEEE_AE0_TX_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE0_EN_CFG_SGBE_GBOX_IEEE_AE0_RX_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE0_EN_CFG_SGBE_GBOX_IEEE_AE0_RX_EN_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE0_RX_EN",
#if RU_INCLUDE_DESC
    "",
    "Enable for IEEE AE RX circuit.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE0_EN_CFG_SGBE_GBOX_IEEE_AE0_RX_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_EN_CFG_SGBE_GBOX_IEEE_AE0_RX_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_EN_CFG_SGBE_GBOX_IEEE_AE0_RX_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE0_CLK_CTL_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE0_CLK_CTL_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE0_CLK_CTL_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_CLK_CTL_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_CLK_CTL_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE0_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE0_TX_CLK_DIV_SEL
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE0_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE0_TX_CLK_DIV_SEL_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE0_TX_CLK_DIV_SEL",
#if RU_INCLUDE_DESC
    "",
    "rate  D7S RX-W  RX-WC  RX-OS  RX-40b-MAC  clk_gen div rx_clk_div_sel"
    "25 G    40    644.53   1    644.53   1    2'd0"
    "10 G    16    644.53   1    257.81   2.5    2'd1"
    "5 G    16    322.26   2    128.90   2.5    2'd1"
    "5 G    16    322.26   1    128.90   2.5    2'd1"
    "5 G    16    322.21   1    128.90   2.5    2'd1"
    "5 G    16    322.26   1    128.90   2.5    2'd1"
    "2.5 G    4    781.25   8    78.125   10    2'd2  // row"
    "NOT supported for A0"
    "2.5 G    4    781.25   8    78.125   10    2'd2  // row"
    "NOT supported for A0"
    "2.5 G   16    195.31   8    78.125   2.5    2'd1"
    "2.5 G   16    195.31   1    78.125   2.5    2'd1"
    "1 G     2    625.00   16    31.250   20    2'd3",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE0_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE0_TX_CLK_DIV_SEL_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE0_TX_CLK_DIV_SEL_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE0_TX_CLK_DIV_SEL_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE0_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE0_RX_CLK_DIV_SEL
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE0_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE0_RX_CLK_DIV_SEL_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE0_RX_CLK_DIV_SEL",
#if RU_INCLUDE_DESC
    "",
    "rate  D7S TX-W  TX-WC  TX-OS  TX-40b-MAC  clk_gen div tx_clk_div_sel"
    "25 G    40    644.53   1    644.53   1    3'd0"
    "10 G    40    257.81   1    257.81   1    3'd0"
    "5 G    40    128.90   1    128.90   1    3'd0"
    "5 G    40    257.81   2    128.90   2    3'd1"
    "5 G    16    322.21   1    644.53   2.5    3'd2"
    "5 G    16    644.53   2    644.53   5    3'd4"
    "2.5 G   16    390.62   2    78.125   5    3'd4  // row"
    "NOT supported for A0"
    "2.5 G   40    312.50   4    78.125   4    3'd3  // row"
    "NOT supported for A0"
    "2.5 G   40    625.00   8    78.125   8    3'd5"
    "2.5 G   16    195.31   1    78.125   2.5    3'd2"
    "1 G    40    250.00   8    31.250   8    3'd5",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE0_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE0_RX_CLK_DIV_SEL_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE0_RX_CLK_DIV_SEL_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE0_RX_CLK_DIV_SEL_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE0_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE0_MAC_RX_CLK_SEL
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE0_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE0_MAC_RX_CLK_SEL_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE0_MAC_RX_CLK_SEL",
#if RU_INCLUDE_DESC
    "",
    "1 = selext TX for RX, loopback",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE0_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE0_MAC_RX_CLK_SEL_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE0_MAC_RX_CLK_SEL_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE0_MAC_RX_CLK_SEL_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE0_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE0_CKEN_MAC_CLK
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE0_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE0_CKEN_MAC_CLK_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE0_CKEN_MAC_CLK",
#if RU_INCLUDE_DESC
    "",
    "enable MAC clock",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE0_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE0_CKEN_MAC_CLK_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE0_CKEN_MAC_CLK_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE0_CKEN_MAC_CLK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_CTL_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_CTL_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_CTL_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_CTL_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_CTL_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_RX_FIFO_RD_PTR_ADV
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_RX_FIFO_RD_PTR_ADV_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE0_RX_FIFO_RD_PTR_ADV",
#if RU_INCLUDE_DESC
    "",
    "Write 1 to advance read pointer.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_RX_FIFO_RD_PTR_ADV_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_RX_FIFO_RD_PTR_ADV_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_RX_FIFO_RD_PTR_ADV_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_RX_FIFO_RD_PTR_RTD
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_RX_FIFO_RD_PTR_RTD_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE0_RX_FIFO_RD_PTR_RTD",
#if RU_INCLUDE_DESC
    "",
    "Write 1 to retard read pointer.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_RX_FIFO_RD_PTR_RTD_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_RX_FIFO_RD_PTR_RTD_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_RX_FIFO_RD_PTR_RTD_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_RX_FIFO_WR_PTR_ADV
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_RX_FIFO_WR_PTR_ADV_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE0_RX_FIFO_WR_PTR_ADV",
#if RU_INCLUDE_DESC
    "",
    "Write 1 to advance write pointer.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_RX_FIFO_WR_PTR_ADV_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_RX_FIFO_WR_PTR_ADV_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_RX_FIFO_WR_PTR_ADV_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_RX_FIFO_WR_PTR_RTD
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_RX_FIFO_WR_PTR_RTD_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE0_RX_FIFO_WR_PTR_RTD",
#if RU_INCLUDE_DESC
    "",
    "Write 1 to retard write pointer.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_RX_FIFO_WR_PTR_RTD_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_RX_FIFO_WR_PTR_RTD_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_RX_FIFO_WR_PTR_RTD_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_RX_FIFO_WR_GEAR_ADV
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_RX_FIFO_WR_GEAR_ADV_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE0_RX_FIFO_WR_GEAR_ADV",
#if RU_INCLUDE_DESC
    "",
    "Write 1 to advance gear count for write pointer.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_RX_FIFO_WR_GEAR_ADV_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_RX_FIFO_WR_GEAR_ADV_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_RX_FIFO_WR_GEAR_ADV_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_RX_FIFO_WR_GEAR_RTD
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_RX_FIFO_WR_GEAR_RTD_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE0_RX_FIFO_WR_GEAR_RTD",
#if RU_INCLUDE_DESC
    "",
    "Write 1 to retard gear count for write pointer.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_RX_FIFO_WR_GEAR_RTD_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_RX_FIFO_WR_GEAR_RTD_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_RX_FIFO_WR_GEAR_RTD_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_RX_FIFO_OFF_LD
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_RX_FIFO_OFF_LD_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE0_RX_FIFO_OFF_LD",
#if RU_INCLUDE_DESC
    "",
    "Write 1 to load IEEE AE geabox RX FIFO pointer offset."
    "This is to load read pointer = wr pointer - offset.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_RX_FIFO_OFF_LD_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_RX_FIFO_OFF_LD_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_RX_FIFO_OFF_LD_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_RX_FIFO_OFF
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_RX_FIFO_OFF_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE0_RX_FIFO_OFF",
#if RU_INCLUDE_DESC
    "",
    "Value to offset read pointer from write pointer.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_RX_FIFO_OFF_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_RX_FIFO_OFF_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_RX_FIFO_OFF_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_DELTA_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_DELTA_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_DELTA_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_DELTA_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_DELTA_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_DELTA_SGBE_GBOX_IEEE_AE0_RX_FIFO_PTR_DELTA
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_DELTA_SGBE_GBOX_IEEE_AE0_RX_FIFO_PTR_DELTA_FIELD =
{
    "SGBE_GBOX_IEEE_AE0_RX_FIFO_PTR_DELTA",
#if RU_INCLUDE_DESC
    "",
    "RX FIFO pointer delta."
    "This is to wr pointer value that is caputured when the read pointe"
    "is zero.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_DELTA_SGBE_GBOX_IEEE_AE0_RX_FIFO_PTR_DELTA_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_DELTA_SGBE_GBOX_IEEE_AE0_RX_FIFO_PTR_DELTA_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_DELTA_SGBE_GBOX_IEEE_AE0_RX_FIFO_PTR_DELTA_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_CTL_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_CTL_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_CTL_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_CTL_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_CTL_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_TX_FIFO_RD_PTR_ADV
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_TX_FIFO_RD_PTR_ADV_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE0_TX_FIFO_RD_PTR_ADV",
#if RU_INCLUDE_DESC
    "",
    "Write 1 to advance read pointer.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_TX_FIFO_RD_PTR_ADV_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_TX_FIFO_RD_PTR_ADV_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_TX_FIFO_RD_PTR_ADV_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_TX_FIFO_RD_PTR_RTD
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_TX_FIFO_RD_PTR_RTD_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE0_TX_FIFO_RD_PTR_RTD",
#if RU_INCLUDE_DESC
    "",
    "Write 1 to retard read pointer.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_TX_FIFO_RD_PTR_RTD_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_TX_FIFO_RD_PTR_RTD_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_TX_FIFO_RD_PTR_RTD_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_TX_FIFO_RD_GEAR_ADV
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_TX_FIFO_RD_GEAR_ADV_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE0_TX_FIFO_RD_GEAR_ADV",
#if RU_INCLUDE_DESC
    "",
    "Write 1 to advance gear count for gear pointer.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_TX_FIFO_RD_GEAR_ADV_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_TX_FIFO_RD_GEAR_ADV_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_TX_FIFO_RD_GEAR_ADV_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_TX_FIFO_RD_GEAR_RTD
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_TX_FIFO_RD_GEAR_RTD_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE0_TX_FIFO_RD_GEAR_RTD",
#if RU_INCLUDE_DESC
    "",
    "Write 1 to retard gear count for gear pointer.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_TX_FIFO_RD_GEAR_RTD_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_TX_FIFO_RD_GEAR_RTD_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_TX_FIFO_RD_GEAR_RTD_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_TX_FIFO_WR_PTR_ADV
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_TX_FIFO_WR_PTR_ADV_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE0_TX_FIFO_WR_PTR_ADV",
#if RU_INCLUDE_DESC
    "",
    "Write 1 to advance write pointer.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_TX_FIFO_WR_PTR_ADV_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_TX_FIFO_WR_PTR_ADV_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_TX_FIFO_WR_PTR_ADV_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_TX_FIFO_WR_PTR_RTD
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_TX_FIFO_WR_PTR_RTD_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE0_TX_FIFO_WR_PTR_RTD",
#if RU_INCLUDE_DESC
    "",
    "Write 1 to retard write pointer.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_TX_FIFO_WR_PTR_RTD_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_TX_FIFO_WR_PTR_RTD_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_TX_FIFO_WR_PTR_RTD_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_TX_FIFO_OFF_LD
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_TX_FIFO_OFF_LD_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE0_TX_FIFO_OFF_LD",
#if RU_INCLUDE_DESC
    "",
    "Write 1 to load IEEE AE geabox TX FIFO pointer offset."
    "This is to load read pointer = wr pointer - offset.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_TX_FIFO_OFF_LD_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_TX_FIFO_OFF_LD_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_TX_FIFO_OFF_LD_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_TX_FIFO_OFF
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_TX_FIFO_OFF_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE0_TX_FIFO_OFF",
#if RU_INCLUDE_DESC
    "",
    "Value to offset read pointer from write pointer.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_TX_FIFO_OFF_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_TX_FIFO_OFF_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_TX_FIFO_OFF_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_DELTA_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_DELTA_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_DELTA_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_DELTA_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_DELTA_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_DELTA_SGBE_GBOX_IEEE_AE0_TX_FIFO_PTR_DELTA
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_DELTA_SGBE_GBOX_IEEE_AE0_TX_FIFO_PTR_DELTA_FIELD =
{
    "SGBE_GBOX_IEEE_AE0_TX_FIFO_PTR_DELTA",
#if RU_INCLUDE_DESC
    "",
    "TX FIFO pointer delta."
    "This is to wr pointer value that is caputured when the read pointe"
    "is zero.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_DELTA_SGBE_GBOX_IEEE_AE0_TX_FIFO_PTR_DELTA_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_DELTA_SGBE_GBOX_IEEE_AE0_TX_FIFO_PTR_DELTA_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_DELTA_SGBE_GBOX_IEEE_AE0_TX_FIFO_PTR_DELTA_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE0_STROBE_REGS_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE0_STROBE_REGS_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE0_STROBE_REGS_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_STROBE_REGS_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_STROBE_REGS_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE0_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE0_ONU_ID
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE0_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE0_ONU_ID_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE0_ONU_ID",
#if RU_INCLUDE_DESC
    "",
    "ONU ID for stats",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE0_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE0_ONU_ID_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE0_ONU_ID_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE0_ONU_ID_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE0_STROBE_REGS_RESERVED1
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE0_STROBE_REGS_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE0_STROBE_REGS_RESERVED1_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_STROBE_REGS_RESERVED1_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_STROBE_REGS_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE0_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE0_GBID
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE0_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE0_GBID_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE0_GBID",
#if RU_INCLUDE_DESC
    "",
    "GBID strobe",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE0_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE0_GBID_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE0_GBID_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE0_GBID_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE0_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE0_RATE
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE0_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE0_RATE_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE0_RATE",
#if RU_INCLUDE_DESC
    "",
    "rate strobe",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE0_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE0_RATE_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE0_RATE_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE0_RATE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE0_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE0_UNASSIGN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE0_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE0_UNASSIGN_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE0_UNASSIGN",
#if RU_INCLUDE_DESC
    "",
    "unassigned strobe",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE0_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE0_UNASSIGN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE0_UNASSIGN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE0_UNASSIGN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE0_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE0_CDR
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE0_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE0_CDR_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE0_CDR",
#if RU_INCLUDE_DESC
    "",
    "external CDR strobe",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE0_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE0_CDR_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE0_CDR_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE0_CDR_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE0_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE0_RSSI
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE0_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE0_RSSI_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE0_RSSI",
#if RU_INCLUDE_DESC
    "",
    "rssi strobe",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE0_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE0_RSSI_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE0_RSSI_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE0_RSSI_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE0_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE0_STAT
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE0_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE0_STAT_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE0_STAT",
#if RU_INCLUDE_DESC
    "",
    "statistics strobe",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE0_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE0_STAT_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE0_STAT_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE0_STAT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE0_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE0_RANGING
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE0_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE0_RANGING_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE0_RANGING",
#if RU_INCLUDE_DESC
    "",
    "ranging strobe",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE0_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE0_RANGING_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE0_RANGING_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE0_RANGING_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE0_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE0_BURST_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE0_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE0_BURST_EN_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE0_BURST_EN",
#if RU_INCLUDE_DESC
    "",
    "burst enable strobe",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE0_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE0_BURST_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE0_BURST_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE0_BURST_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE0_WORDMODE_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE0_WORDMODE_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE0_WORDMODE_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_WORDMODE_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_WORDMODE_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE0_WORDMODE_CFG_SGBE_GBOX_IEEE_AE0_RX_WORDMODE
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE0_WORDMODE_CFG_SGBE_GBOX_IEEE_AE0_RX_WORDMODE_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE0_RX_WORDMODE",
#if RU_INCLUDE_DESC
    "",
    "Wordmode value for IEEE AE gearbox."
    "Default is 2b (2G IEEE AE), DO NOT CHANGE."
    "3'h5 = 2b"
    "3'h6 = 4b"
    "3'h1 = 16b"
    "3'h4 = 40b",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE0_WORDMODE_CFG_SGBE_GBOX_IEEE_AE0_RX_WORDMODE_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_WORDMODE_CFG_SGBE_GBOX_IEEE_AE0_RX_WORDMODE_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_WORDMODE_CFG_SGBE_GBOX_IEEE_AE0_RX_WORDMODE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE1_RST_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE1_RST_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE1_RST_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_RST_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_RST_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE1_RST_CFG_SGBE_GBOX_IEEE_AE1_RSTN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE1_RST_CFG_SGBE_GBOX_IEEE_AE1_RSTN_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE1_RSTN",
#if RU_INCLUDE_DESC
    "",
    "Active low async reset for entire IEEE AE gearbox."
    "This reset stops clocks from being passed to MAC.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE1_RST_CFG_SGBE_GBOX_IEEE_AE1_RSTN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_RST_CFG_SGBE_GBOX_IEEE_AE1_RSTN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_RST_CFG_SGBE_GBOX_IEEE_AE1_RSTN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE1_EN_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE1_EN_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE1_EN_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_EN_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_EN_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE1_EN_CFG_SGBE_GBOX_IEEE_AE1_TX_OS_MODE
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE1_EN_CFG_SGBE_GBOX_IEEE_AE1_TX_OS_MODE_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE1_TX_OS_MODE",
#if RU_INCLUDE_DESC
    "",
    "select TX OS for words to SERDES."
    "0 = OS1"
    "1 = OS2"
    "2 = OS4"
    "3 = OS8"
    ""
    "rate  D7S TX-W  TX-OS"
    "25 G    40      1"
    "10 G    40      1"
    "5 G    40      1"
    "5 G    40      2"
    "5 G    16      1"
    "5 G    16      2"
    "2.5 G   16      2"
    "2.5 G   40      4"
    "2.5 G   40      8"
    "2.5 G   16      1"
    "1 G    40      8",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE1_EN_CFG_SGBE_GBOX_IEEE_AE1_TX_OS_MODE_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_EN_CFG_SGBE_GBOX_IEEE_AE1_TX_OS_MODE_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_EN_CFG_SGBE_GBOX_IEEE_AE1_TX_OS_MODE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE1_EN_CFG_SGBE_GBOX_IEEE_AE1_TX_16B40B
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE1_EN_CFG_SGBE_GBOX_IEEE_AE1_TX_16B40B_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE1_TX_16B40B",
#if RU_INCLUDE_DESC
    "",
    "select TX word size to SERDES."
    "0 = 16b"
    "1 = 40b"
    ""
    "rate  D7S TX-W  TX-OS"
    "25 G    40      1"
    "10 G    40      1"
    "5 G    40      1"
    "5 G    40      2"
    "5 G    16      1"
    "5 G    16      2"
    "2.5 G   16      2"
    "2.5 G   40      4"
    "2.5 G   40      8"
    "2.5 G   16      1"
    "1 G    40      8",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE1_EN_CFG_SGBE_GBOX_IEEE_AE1_TX_16B40B_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_EN_CFG_SGBE_GBOX_IEEE_AE1_TX_16B40B_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_EN_CFG_SGBE_GBOX_IEEE_AE1_TX_16B40B_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE1_EN_CFG_SGBE_GBOX_IEEE_AE1_RX_MODE
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE1_EN_CFG_SGBE_GBOX_IEEE_AE1_RX_MODE_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE1_RX_MODE",
#if RU_INCLUDE_DESC
    "",
    "select RX word conversion mode."
    "0 = 2b to 40b."
    "1 = 4b to 40b."
    "2 = 16b to 40b."
    "3 = 40b to 40b.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE1_EN_CFG_SGBE_GBOX_IEEE_AE1_RX_MODE_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_EN_CFG_SGBE_GBOX_IEEE_AE1_RX_MODE_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_EN_CFG_SGBE_GBOX_IEEE_AE1_RX_MODE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE1_EN_CFG_SGBE_GBOX_IEEE_AE1_TX2RX_LOOP
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE1_EN_CFG_SGBE_GBOX_IEEE_AE1_TX2RX_LOOP_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE1_TX2RX_LOOP",
#if RU_INCLUDE_DESC
    "",
    "1 = select TX for RX, loopback",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE1_EN_CFG_SGBE_GBOX_IEEE_AE1_TX2RX_LOOP_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_EN_CFG_SGBE_GBOX_IEEE_AE1_TX2RX_LOOP_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_EN_CFG_SGBE_GBOX_IEEE_AE1_TX2RX_LOOP_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE1_EN_CFG_SGBE_GBOX_IEEE_AE1_STROBE_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE1_EN_CFG_SGBE_GBOX_IEEE_AE1_STROBE_EN_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE1_STROBE_EN",
#if RU_INCLUDE_DESC
    "",
    "Enable for IEEE AE strobe circuit.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE1_EN_CFG_SGBE_GBOX_IEEE_AE1_STROBE_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_EN_CFG_SGBE_GBOX_IEEE_AE1_STROBE_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_EN_CFG_SGBE_GBOX_IEEE_AE1_STROBE_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE1_EN_CFG_SGBE_GBOX_IEEE_AE1_TX_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE1_EN_CFG_SGBE_GBOX_IEEE_AE1_TX_EN_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE1_TX_EN",
#if RU_INCLUDE_DESC
    "",
    "Enable for IEEE AE TX circuit.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE1_EN_CFG_SGBE_GBOX_IEEE_AE1_TX_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_EN_CFG_SGBE_GBOX_IEEE_AE1_TX_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_EN_CFG_SGBE_GBOX_IEEE_AE1_TX_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE1_EN_CFG_SGBE_GBOX_IEEE_AE1_RX_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE1_EN_CFG_SGBE_GBOX_IEEE_AE1_RX_EN_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE1_RX_EN",
#if RU_INCLUDE_DESC
    "",
    "Enable for IEEE AE RX circuit.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE1_EN_CFG_SGBE_GBOX_IEEE_AE1_RX_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_EN_CFG_SGBE_GBOX_IEEE_AE1_RX_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_EN_CFG_SGBE_GBOX_IEEE_AE1_RX_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE1_CLK_CTL_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE1_CLK_CTL_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE1_CLK_CTL_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_CLK_CTL_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_CLK_CTL_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE1_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE1_TX_CLK_DIV_SEL
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE1_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE1_TX_CLK_DIV_SEL_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE1_TX_CLK_DIV_SEL",
#if RU_INCLUDE_DESC
    "",
    "rate  D7S RX-W  RX-WC  RX-OS  RX-40b-MAC  clk_gen div rx_clk_div_sel"
    "25 G    40    644.53   1    644.53   1    2'd0"
    "10 G    16    644.53   1    257.81   2.5    2'd1"
    "5 G    16    322.26   2    128.90   2.5    2'd1"
    "5 G    16    322.26   1    128.90   2.5    2'd1"
    "5 G    16    322.21   1    128.90   2.5    2'd1"
    "5 G    16    322.26   1    128.90   2.5    2'd1"
    "2.5 G    4    781.25   8    78.125   10    2'd2  // row"
    "NOT supported for A0"
    "2.5 G    4    781.25   8    78.125   10    2'd2  // row"
    "NOT supported for A0"
    "2.5 G   16    195.31   8    78.125   2.5    2'd1"
    "2.5 G   16    195.31   1    78.125   2.5    2'd1"
    "1 G     2    625.00   16    31.250   20    2'd3",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE1_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE1_TX_CLK_DIV_SEL_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE1_TX_CLK_DIV_SEL_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE1_TX_CLK_DIV_SEL_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE1_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE1_RX_CLK_DIV_SEL
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE1_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE1_RX_CLK_DIV_SEL_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE1_RX_CLK_DIV_SEL",
#if RU_INCLUDE_DESC
    "",
    "rate  D7S TX-W  TX-WC  TX-OS  TX-40b-MAC  clk_gen div tx_clk_div_sel"
    "25 G    40    644.53   1    644.53   1    3'd0"
    "10 G    40    257.81   1    257.81   1    3'd0"
    "5 G    40    128.90   1    128.90   1    3'd0"
    "5 G    40    257.81   2    128.90   2    3'd1"
    "5 G    16    322.21   1    644.53   2.5    3'd2"
    "5 G    16    644.53   2    644.53   5    3'd4"
    "2.5 G   16    390.62   2    78.125   5    3'd4  // row"
    "NOT supported for A0"
    "2.5 G   40    312.50   4    78.125   4    3'd3  // row"
    "NOT supported for A0"
    "2.5 G   40    625.00   8    78.125   8    3'd5"
    "2.5 G   16    195.31   1    78.125   2.5    3'd2"
    "1 G    40    250.00   8    31.250   8    3'd5",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE1_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE1_RX_CLK_DIV_SEL_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE1_RX_CLK_DIV_SEL_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE1_RX_CLK_DIV_SEL_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE1_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE1_MAC_RX_CLK_SEL
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE1_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE1_MAC_RX_CLK_SEL_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE1_MAC_RX_CLK_SEL",
#if RU_INCLUDE_DESC
    "",
    "1 = selext TX for RX, loopback",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE1_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE1_MAC_RX_CLK_SEL_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE1_MAC_RX_CLK_SEL_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE1_MAC_RX_CLK_SEL_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE1_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE1_CKEN_MAC_CLK
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE1_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE1_CKEN_MAC_CLK_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE1_CKEN_MAC_CLK",
#if RU_INCLUDE_DESC
    "",
    "enable MAC clock",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE1_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE1_CKEN_MAC_CLK_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE1_CKEN_MAC_CLK_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE1_CKEN_MAC_CLK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_CTL_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_CTL_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_CTL_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_CTL_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_CTL_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_RX_FIFO_RD_PTR_ADV
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_RX_FIFO_RD_PTR_ADV_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE1_RX_FIFO_RD_PTR_ADV",
#if RU_INCLUDE_DESC
    "",
    "Write 1 to advance read pointer.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_RX_FIFO_RD_PTR_ADV_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_RX_FIFO_RD_PTR_ADV_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_RX_FIFO_RD_PTR_ADV_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_RX_FIFO_RD_PTR_RTD
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_RX_FIFO_RD_PTR_RTD_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE1_RX_FIFO_RD_PTR_RTD",
#if RU_INCLUDE_DESC
    "",
    "Write 1 to retard read pointer.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_RX_FIFO_RD_PTR_RTD_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_RX_FIFO_RD_PTR_RTD_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_RX_FIFO_RD_PTR_RTD_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_RX_FIFO_WR_PTR_ADV
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_RX_FIFO_WR_PTR_ADV_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE1_RX_FIFO_WR_PTR_ADV",
#if RU_INCLUDE_DESC
    "",
    "Write 1 to advance write pointer.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_RX_FIFO_WR_PTR_ADV_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_RX_FIFO_WR_PTR_ADV_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_RX_FIFO_WR_PTR_ADV_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_RX_FIFO_WR_PTR_RTD
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_RX_FIFO_WR_PTR_RTD_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE1_RX_FIFO_WR_PTR_RTD",
#if RU_INCLUDE_DESC
    "",
    "Write 1 to retard write pointer.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_RX_FIFO_WR_PTR_RTD_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_RX_FIFO_WR_PTR_RTD_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_RX_FIFO_WR_PTR_RTD_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_RX_FIFO_WR_GEAR_ADV
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_RX_FIFO_WR_GEAR_ADV_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE1_RX_FIFO_WR_GEAR_ADV",
#if RU_INCLUDE_DESC
    "",
    "Write 1 to advance gear count for write pointer.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_RX_FIFO_WR_GEAR_ADV_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_RX_FIFO_WR_GEAR_ADV_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_RX_FIFO_WR_GEAR_ADV_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_RX_FIFO_WR_GEAR_RTD
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_RX_FIFO_WR_GEAR_RTD_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE1_RX_FIFO_WR_GEAR_RTD",
#if RU_INCLUDE_DESC
    "",
    "Write 1 to retard gear count for write pointer.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_RX_FIFO_WR_GEAR_RTD_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_RX_FIFO_WR_GEAR_RTD_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_RX_FIFO_WR_GEAR_RTD_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_RX_FIFO_OFF_LD
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_RX_FIFO_OFF_LD_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE1_RX_FIFO_OFF_LD",
#if RU_INCLUDE_DESC
    "",
    "Write 1 to load IEEE AE geabox RX FIFO pointer offset."
    "This is to load read pointer = wr pointer - offset.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_RX_FIFO_OFF_LD_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_RX_FIFO_OFF_LD_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_RX_FIFO_OFF_LD_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_RX_FIFO_OFF
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_RX_FIFO_OFF_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE1_RX_FIFO_OFF",
#if RU_INCLUDE_DESC
    "",
    "Value to offset read pointer from write pointer.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_RX_FIFO_OFF_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_RX_FIFO_OFF_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_RX_FIFO_OFF_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_DELTA_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_DELTA_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_DELTA_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_DELTA_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_DELTA_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_DELTA_SGBE_GBOX_IEEE_AE1_RX_FIFO_PTR_DELTA
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_DELTA_SGBE_GBOX_IEEE_AE1_RX_FIFO_PTR_DELTA_FIELD =
{
    "SGBE_GBOX_IEEE_AE1_RX_FIFO_PTR_DELTA",
#if RU_INCLUDE_DESC
    "",
    "RX FIFO pointer delta."
    "This is to wr pointer value that is caputured when the read pointe"
    "is zero.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_DELTA_SGBE_GBOX_IEEE_AE1_RX_FIFO_PTR_DELTA_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_DELTA_SGBE_GBOX_IEEE_AE1_RX_FIFO_PTR_DELTA_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_DELTA_SGBE_GBOX_IEEE_AE1_RX_FIFO_PTR_DELTA_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_CTL_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_CTL_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_CTL_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_CTL_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_CTL_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_TX_FIFO_RD_PTR_ADV
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_TX_FIFO_RD_PTR_ADV_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE1_TX_FIFO_RD_PTR_ADV",
#if RU_INCLUDE_DESC
    "",
    "Write 1 to advance read pointer.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_TX_FIFO_RD_PTR_ADV_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_TX_FIFO_RD_PTR_ADV_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_TX_FIFO_RD_PTR_ADV_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_TX_FIFO_RD_PTR_RTD
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_TX_FIFO_RD_PTR_RTD_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE1_TX_FIFO_RD_PTR_RTD",
#if RU_INCLUDE_DESC
    "",
    "Write 1 to retard read pointer.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_TX_FIFO_RD_PTR_RTD_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_TX_FIFO_RD_PTR_RTD_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_TX_FIFO_RD_PTR_RTD_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_TX_FIFO_RD_GEAR_ADV
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_TX_FIFO_RD_GEAR_ADV_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE1_TX_FIFO_RD_GEAR_ADV",
#if RU_INCLUDE_DESC
    "",
    "Write 1 to advance gear count for read pointer.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_TX_FIFO_RD_GEAR_ADV_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_TX_FIFO_RD_GEAR_ADV_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_TX_FIFO_RD_GEAR_ADV_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_TX_FIFO_RD_GEAR_RTD
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_TX_FIFO_RD_GEAR_RTD_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE1_TX_FIFO_RD_GEAR_RTD",
#if RU_INCLUDE_DESC
    "",
    "Write 1 to retard gear count for read pointer.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_TX_FIFO_RD_GEAR_RTD_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_TX_FIFO_RD_GEAR_RTD_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_TX_FIFO_RD_GEAR_RTD_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_TX_FIFO_WR_PTR_ADV
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_TX_FIFO_WR_PTR_ADV_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE1_TX_FIFO_WR_PTR_ADV",
#if RU_INCLUDE_DESC
    "",
    "Write 1 to advance write pointer.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_TX_FIFO_WR_PTR_ADV_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_TX_FIFO_WR_PTR_ADV_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_TX_FIFO_WR_PTR_ADV_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_TX_FIFO_WR_PTR_RTD
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_TX_FIFO_WR_PTR_RTD_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE1_TX_FIFO_WR_PTR_RTD",
#if RU_INCLUDE_DESC
    "",
    "Write 1 to retard write pointer.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_TX_FIFO_WR_PTR_RTD_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_TX_FIFO_WR_PTR_RTD_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_TX_FIFO_WR_PTR_RTD_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_TX_FIFO_OFF_LD
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_TX_FIFO_OFF_LD_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE1_TX_FIFO_OFF_LD",
#if RU_INCLUDE_DESC
    "",
    "Write 1 to load IEEE AE geabox TX FIFO pointer offset."
    "This is to load read pointer = wr pointer - offset.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_TX_FIFO_OFF_LD_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_TX_FIFO_OFF_LD_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_TX_FIFO_OFF_LD_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_TX_FIFO_OFF
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_TX_FIFO_OFF_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE1_TX_FIFO_OFF",
#if RU_INCLUDE_DESC
    "",
    "Value to offset read pointer from write pointer.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_TX_FIFO_OFF_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_TX_FIFO_OFF_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_TX_FIFO_OFF_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_DELTA_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_DELTA_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_DELTA_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_DELTA_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_DELTA_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_DELTA_SGBE_GBOX_IEEE_AE1_TX_FIFO_PTR_DELTA
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_DELTA_SGBE_GBOX_IEEE_AE1_TX_FIFO_PTR_DELTA_FIELD =
{
    "SGBE_GBOX_IEEE_AE1_TX_FIFO_PTR_DELTA",
#if RU_INCLUDE_DESC
    "",
    "TX FIFO pointer delta."
    "This is to wr pointer value that is caputured when the read pointe"
    "is zero.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_DELTA_SGBE_GBOX_IEEE_AE1_TX_FIFO_PTR_DELTA_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_DELTA_SGBE_GBOX_IEEE_AE1_TX_FIFO_PTR_DELTA_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_DELTA_SGBE_GBOX_IEEE_AE1_TX_FIFO_PTR_DELTA_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE1_STROBE_REGS_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE1_STROBE_REGS_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE1_STROBE_REGS_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_STROBE_REGS_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_STROBE_REGS_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE1_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE1_ONU_ID
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE1_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE1_ONU_ID_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE1_ONU_ID",
#if RU_INCLUDE_DESC
    "",
    "ONU ID for stats",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE1_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE1_ONU_ID_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE1_ONU_ID_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE1_ONU_ID_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE1_STROBE_REGS_RESERVED1
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE1_STROBE_REGS_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE1_STROBE_REGS_RESERVED1_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_STROBE_REGS_RESERVED1_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_STROBE_REGS_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE1_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE1_GBID
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE1_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE1_GBID_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE1_GBID",
#if RU_INCLUDE_DESC
    "",
    "GBID strobe",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE1_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE1_GBID_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE1_GBID_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE1_GBID_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE1_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE1_RATE
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE1_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE1_RATE_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE1_RATE",
#if RU_INCLUDE_DESC
    "",
    "rate strobe",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE1_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE1_RATE_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE1_RATE_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE1_RATE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE1_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE1_UNASSIGN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE1_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE1_UNASSIGN_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE1_UNASSIGN",
#if RU_INCLUDE_DESC
    "",
    "unassigned strobe",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE1_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE1_UNASSIGN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE1_UNASSIGN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE1_UNASSIGN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE1_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE1_CDR
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE1_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE1_CDR_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE1_CDR",
#if RU_INCLUDE_DESC
    "",
    "external CDR strobe",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE1_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE1_CDR_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE1_CDR_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE1_CDR_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE1_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE1_RSSI
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE1_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE1_RSSI_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE1_RSSI",
#if RU_INCLUDE_DESC
    "",
    "rssi strobe",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE1_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE1_RSSI_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE1_RSSI_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE1_RSSI_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE1_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE1_STAT
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE1_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE1_STAT_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE1_STAT",
#if RU_INCLUDE_DESC
    "",
    "statistics strobe",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE1_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE1_STAT_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE1_STAT_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE1_STAT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE1_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE1_RANGING
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE1_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE1_RANGING_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE1_RANGING",
#if RU_INCLUDE_DESC
    "",
    "ranging strobe",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE1_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE1_RANGING_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE1_RANGING_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE1_RANGING_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE1_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE1_BURST_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE1_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE1_BURST_EN_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE1_BURST_EN",
#if RU_INCLUDE_DESC
    "",
    "burst enable strobe",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE1_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE1_BURST_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE1_BURST_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE1_BURST_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE1_WORDMODE_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE1_WORDMODE_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE1_WORDMODE_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_WORDMODE_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_WORDMODE_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE1_WORDMODE_CFG_SGBE_GBOX_IEEE_AE1_RX_WORDMODE
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE1_WORDMODE_CFG_SGBE_GBOX_IEEE_AE1_RX_WORDMODE_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE1_RX_WORDMODE",
#if RU_INCLUDE_DESC
    "",
    "Wordmode value for IEEE AE gearbox."
    "Default is 2b (2G IEEE AE), DO NOT CHANGE."
    "3'h5 = 2b"
    "3'h6 = 4b"
    "3'h1 = 16b"
    "3'h4 = 40b",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE1_WORDMODE_CFG_SGBE_GBOX_IEEE_AE1_RX_WORDMODE_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_WORDMODE_CFG_SGBE_GBOX_IEEE_AE1_RX_WORDMODE_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_WORDMODE_CFG_SGBE_GBOX_IEEE_AE1_RX_WORDMODE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE2_RST_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE2_RST_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE2_RST_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_RST_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_RST_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE2_RST_CFG_SGBE_GBOX_IEEE_AE2_RSTN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE2_RST_CFG_SGBE_GBOX_IEEE_AE2_RSTN_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE2_RSTN",
#if RU_INCLUDE_DESC
    "",
    "Active low async reset for entire IEEE AE gearbox."
    "This reset stops clocks from being passed to MAC.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE2_RST_CFG_SGBE_GBOX_IEEE_AE2_RSTN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_RST_CFG_SGBE_GBOX_IEEE_AE2_RSTN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_RST_CFG_SGBE_GBOX_IEEE_AE2_RSTN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE2_EN_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE2_EN_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE2_EN_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_EN_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_EN_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE2_EN_CFG_SGBE_GBOX_IEEE_AE2_TX_OS_MODE
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE2_EN_CFG_SGBE_GBOX_IEEE_AE2_TX_OS_MODE_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE2_TX_OS_MODE",
#if RU_INCLUDE_DESC
    "",
    "select TX OS for words to SERDES."
    "0 = OS1"
    "1 = OS2"
    "2 = OS4"
    "3 = OS8"
    ""
    "rate  D7S TX-W  TX-OS"
    "25 G    40      1"
    "10 G    40      1"
    "5 G    40      1"
    "5 G    40      2"
    "5 G    16      1"
    "5 G    16      2"
    "2.5 G   16      2"
    "2.5 G   40      4"
    "2.5 G   40      8"
    "2.5 G   16      1"
    "1 G    40      8",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE2_EN_CFG_SGBE_GBOX_IEEE_AE2_TX_OS_MODE_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_EN_CFG_SGBE_GBOX_IEEE_AE2_TX_OS_MODE_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_EN_CFG_SGBE_GBOX_IEEE_AE2_TX_OS_MODE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE2_EN_CFG_SGBE_GBOX_IEEE_AE2_TX_16B40B
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE2_EN_CFG_SGBE_GBOX_IEEE_AE2_TX_16B40B_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE2_TX_16B40B",
#if RU_INCLUDE_DESC
    "",
    "select TX word size to SERDES."
    "0 = 16b"
    "1 = 40b"
    ""
    "rate  D7S TX-W  TX-OS"
    "25 G    40      1"
    "10 G    40      1"
    "5 G    40      1"
    "5 G    40      2"
    "5 G    16      1"
    "5 G    16      2"
    "2.5 G   16      2"
    "2.5 G   40      4"
    "2.5 G   40      8"
    "2.5 G   16      1"
    "1 G    40      8",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE2_EN_CFG_SGBE_GBOX_IEEE_AE2_TX_16B40B_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_EN_CFG_SGBE_GBOX_IEEE_AE2_TX_16B40B_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_EN_CFG_SGBE_GBOX_IEEE_AE2_TX_16B40B_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE2_EN_CFG_SGBE_GBOX_IEEE_AE2_RX_MODE
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE2_EN_CFG_SGBE_GBOX_IEEE_AE2_RX_MODE_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE2_RX_MODE",
#if RU_INCLUDE_DESC
    "",
    "select RX word conversion mode."
    "0 = 2b to 40b."
    "1 = 4b to 40b."
    "2 = 16b to 40b."
    "3 = 40b to 40b.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE2_EN_CFG_SGBE_GBOX_IEEE_AE2_RX_MODE_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_EN_CFG_SGBE_GBOX_IEEE_AE2_RX_MODE_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_EN_CFG_SGBE_GBOX_IEEE_AE2_RX_MODE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE2_EN_CFG_SGBE_GBOX_IEEE_AE2_TX2RX_LOOP
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE2_EN_CFG_SGBE_GBOX_IEEE_AE2_TX2RX_LOOP_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE2_TX2RX_LOOP",
#if RU_INCLUDE_DESC
    "",
    "1 = select TX for RX, loopback",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE2_EN_CFG_SGBE_GBOX_IEEE_AE2_TX2RX_LOOP_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_EN_CFG_SGBE_GBOX_IEEE_AE2_TX2RX_LOOP_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_EN_CFG_SGBE_GBOX_IEEE_AE2_TX2RX_LOOP_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE2_EN_CFG_SGBE_GBOX_IEEE_AE2_STROBE_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE2_EN_CFG_SGBE_GBOX_IEEE_AE2_STROBE_EN_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE2_STROBE_EN",
#if RU_INCLUDE_DESC
    "",
    "Enable for IEEE AE strobe circuit.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE2_EN_CFG_SGBE_GBOX_IEEE_AE2_STROBE_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_EN_CFG_SGBE_GBOX_IEEE_AE2_STROBE_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_EN_CFG_SGBE_GBOX_IEEE_AE2_STROBE_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE2_EN_CFG_SGBE_GBOX_IEEE_AE2_TX_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE2_EN_CFG_SGBE_GBOX_IEEE_AE2_TX_EN_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE2_TX_EN",
#if RU_INCLUDE_DESC
    "",
    "Enable for IEEE AE TX circuit.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE2_EN_CFG_SGBE_GBOX_IEEE_AE2_TX_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_EN_CFG_SGBE_GBOX_IEEE_AE2_TX_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_EN_CFG_SGBE_GBOX_IEEE_AE2_TX_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE2_EN_CFG_SGBE_GBOX_IEEE_AE2_RX_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE2_EN_CFG_SGBE_GBOX_IEEE_AE2_RX_EN_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE2_RX_EN",
#if RU_INCLUDE_DESC
    "",
    "Enable for IEEE AE RX circuit.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE2_EN_CFG_SGBE_GBOX_IEEE_AE2_RX_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_EN_CFG_SGBE_GBOX_IEEE_AE2_RX_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_EN_CFG_SGBE_GBOX_IEEE_AE2_RX_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE2_CLK_CTL_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE2_CLK_CTL_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE2_CLK_CTL_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_CLK_CTL_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_CLK_CTL_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE2_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE2_TX_CLK_DIV_SEL
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE2_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE2_TX_CLK_DIV_SEL_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE2_TX_CLK_DIV_SEL",
#if RU_INCLUDE_DESC
    "",
    "rate  D7S RX-W  RX-WC  RX-OS  RX-40b-MAC  clk_gen div rx_clk_div_sel"
    "25 G    40    644.53   1    644.53   1    2'd0"
    "10 G    16    644.53   1    257.81   2.5    2'd1"
    "5 G    16    322.26   2    128.90   2.5    2'd1"
    "5 G    16    322.26   1    128.90   2.5    2'd1"
    "5 G    16    322.21   1    128.90   2.5    2'd1"
    "5 G    16    322.26   1    128.90   2.5    2'd1"
    "2.5 G    4    781.25   8    78.125   10    2'd2  // row"
    "NOT supported for A0"
    "2.5 G    4    781.25   8    78.125   10    2'd2  // row"
    "NOT supported for A0"
    "2.5 G   16    195.31   8    78.125   2.5    2'd1"
    "2.5 G   16    195.31   1    78.125   2.5    2'd1"
    "1 G     2    625.00   16    31.250   20    2'd3",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE2_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE2_TX_CLK_DIV_SEL_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE2_TX_CLK_DIV_SEL_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE2_TX_CLK_DIV_SEL_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE2_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE2_RX_CLK_DIV_SEL
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE2_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE2_RX_CLK_DIV_SEL_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE2_RX_CLK_DIV_SEL",
#if RU_INCLUDE_DESC
    "",
    "rate  D7S TX-W  TX-WC  TX-OS  TX-40b-MAC  clk_gen div tx_clk_div_sel"
    "25 G    40    644.53   1    644.53   1    3'd0"
    "10 G    40    257.81   1    257.81   1    3'd0"
    "5 G    40    128.90   1    128.90   1    3'd0"
    "5 G    40    257.81   2    128.90   2    3'd1"
    "5 G    16    322.21   1    644.53   2.5    3'd2"
    "5 G    16    644.53   2    644.53   5    3'd4"
    "2.5 G   16    390.62   2    78.125   5    3'd4  // row"
    "NOT supported for A0"
    "2.5 G   40    312.50   4    78.125   4    3'd3  // row"
    "NOT supported for A0"
    "2.5 G   40    625.00   8    78.125   8    3'd5"
    "2.5 G   16    195.31   1    78.125   2.5    3'd2"
    "1 G    40    250.00   8    31.250   8    3'd5",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE2_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE2_RX_CLK_DIV_SEL_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE2_RX_CLK_DIV_SEL_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE2_RX_CLK_DIV_SEL_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE2_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE2_MAC_RX_CLK_SEL
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE2_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE2_MAC_RX_CLK_SEL_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE2_MAC_RX_CLK_SEL",
#if RU_INCLUDE_DESC
    "",
    "1 = selext TX for RX, loopback",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE2_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE2_MAC_RX_CLK_SEL_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE2_MAC_RX_CLK_SEL_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE2_MAC_RX_CLK_SEL_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE2_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE2_CKEN_MAC_CLK
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE2_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE2_CKEN_MAC_CLK_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE2_CKEN_MAC_CLK",
#if RU_INCLUDE_DESC
    "",
    "enable MAC clock",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE2_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE2_CKEN_MAC_CLK_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE2_CKEN_MAC_CLK_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE2_CKEN_MAC_CLK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_CTL_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_CTL_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_CTL_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_CTL_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_CTL_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_RX_FIFO_RD_PTR_ADV
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_RX_FIFO_RD_PTR_ADV_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE2_RX_FIFO_RD_PTR_ADV",
#if RU_INCLUDE_DESC
    "",
    "Write 1 to advance read pointer.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_RX_FIFO_RD_PTR_ADV_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_RX_FIFO_RD_PTR_ADV_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_RX_FIFO_RD_PTR_ADV_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_RX_FIFO_RD_PTR_RTD
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_RX_FIFO_RD_PTR_RTD_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE2_RX_FIFO_RD_PTR_RTD",
#if RU_INCLUDE_DESC
    "",
    "Write 1 to retard read pointer.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_RX_FIFO_RD_PTR_RTD_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_RX_FIFO_RD_PTR_RTD_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_RX_FIFO_RD_PTR_RTD_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_RX_FIFO_WR_PTR_ADV
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_RX_FIFO_WR_PTR_ADV_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE2_RX_FIFO_WR_PTR_ADV",
#if RU_INCLUDE_DESC
    "",
    "Write 1 to advance write pointer.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_RX_FIFO_WR_PTR_ADV_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_RX_FIFO_WR_PTR_ADV_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_RX_FIFO_WR_PTR_ADV_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_RX_FIFO_WR_PTR_RTD
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_RX_FIFO_WR_PTR_RTD_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE2_RX_FIFO_WR_PTR_RTD",
#if RU_INCLUDE_DESC
    "",
    "Write 1 to retard write pointer.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_RX_FIFO_WR_PTR_RTD_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_RX_FIFO_WR_PTR_RTD_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_RX_FIFO_WR_PTR_RTD_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_RX_FIFO_WR_GEAR_ADV
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_RX_FIFO_WR_GEAR_ADV_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE2_RX_FIFO_WR_GEAR_ADV",
#if RU_INCLUDE_DESC
    "",
    "Write 1 to advance gear count for write pointer.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_RX_FIFO_WR_GEAR_ADV_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_RX_FIFO_WR_GEAR_ADV_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_RX_FIFO_WR_GEAR_ADV_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_RX_FIFO_WR_GEAR_RTD
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_RX_FIFO_WR_GEAR_RTD_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE2_RX_FIFO_WR_GEAR_RTD",
#if RU_INCLUDE_DESC
    "",
    "Write 1 to retard gear count for write pointer.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_RX_FIFO_WR_GEAR_RTD_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_RX_FIFO_WR_GEAR_RTD_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_RX_FIFO_WR_GEAR_RTD_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_RX_FIFO_OFF_LD
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_RX_FIFO_OFF_LD_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE2_RX_FIFO_OFF_LD",
#if RU_INCLUDE_DESC
    "",
    "Write 1 to load IEEE AE geabox RX FIFO pointer offset."
    "This is to load read pointer = wr pointer - offset.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_RX_FIFO_OFF_LD_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_RX_FIFO_OFF_LD_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_RX_FIFO_OFF_LD_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_RX_FIFO_OFF
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_RX_FIFO_OFF_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE2_RX_FIFO_OFF",
#if RU_INCLUDE_DESC
    "",
    "Value to offset read pointer from write pointer.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_RX_FIFO_OFF_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_RX_FIFO_OFF_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_RX_FIFO_OFF_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_DELTA_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_DELTA_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_DELTA_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_DELTA_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_DELTA_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_DELTA_SGBE_GBOX_IEEE_AE2_RX_FIFO_PTR_DELTA
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_DELTA_SGBE_GBOX_IEEE_AE2_RX_FIFO_PTR_DELTA_FIELD =
{
    "SGBE_GBOX_IEEE_AE2_RX_FIFO_PTR_DELTA",
#if RU_INCLUDE_DESC
    "",
    "RX FIFO pointer delta."
    "This is to wr pointer value that is caputured when the read pointe"
    "is zero.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_DELTA_SGBE_GBOX_IEEE_AE2_RX_FIFO_PTR_DELTA_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_DELTA_SGBE_GBOX_IEEE_AE2_RX_FIFO_PTR_DELTA_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_DELTA_SGBE_GBOX_IEEE_AE2_RX_FIFO_PTR_DELTA_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_CTL_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_CTL_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_CTL_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_CTL_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_CTL_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_TX_FIFO_RD_PTR_ADV
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_TX_FIFO_RD_PTR_ADV_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE2_TX_FIFO_RD_PTR_ADV",
#if RU_INCLUDE_DESC
    "",
    "Write 1 to advance read pointer.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_TX_FIFO_RD_PTR_ADV_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_TX_FIFO_RD_PTR_ADV_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_TX_FIFO_RD_PTR_ADV_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_TX_FIFO_RD_PTR_RTD
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_TX_FIFO_RD_PTR_RTD_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE2_TX_FIFO_RD_PTR_RTD",
#if RU_INCLUDE_DESC
    "",
    "Write 1 to retard read pointer.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_TX_FIFO_RD_PTR_RTD_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_TX_FIFO_RD_PTR_RTD_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_TX_FIFO_RD_PTR_RTD_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_TX_FIFO_RD_GEAR_ADV
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_TX_FIFO_RD_GEAR_ADV_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE2_TX_FIFO_RD_GEAR_ADV",
#if RU_INCLUDE_DESC
    "",
    "Write 1 to advance gear count for read pointer.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_TX_FIFO_RD_GEAR_ADV_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_TX_FIFO_RD_GEAR_ADV_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_TX_FIFO_RD_GEAR_ADV_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_TX_FIFO_RD_GEAR_RTD
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_TX_FIFO_RD_GEAR_RTD_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE2_TX_FIFO_RD_GEAR_RTD",
#if RU_INCLUDE_DESC
    "",
    "Write 1 to retard gear count for read pointer.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_TX_FIFO_RD_GEAR_RTD_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_TX_FIFO_RD_GEAR_RTD_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_TX_FIFO_RD_GEAR_RTD_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_TX_FIFO_WR_PTR_ADV
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_TX_FIFO_WR_PTR_ADV_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE2_TX_FIFO_WR_PTR_ADV",
#if RU_INCLUDE_DESC
    "",
    "Write 1 to advance write pointer.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_TX_FIFO_WR_PTR_ADV_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_TX_FIFO_WR_PTR_ADV_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_TX_FIFO_WR_PTR_ADV_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_TX_FIFO_WR_PTR_RTD
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_TX_FIFO_WR_PTR_RTD_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE2_TX_FIFO_WR_PTR_RTD",
#if RU_INCLUDE_DESC
    "",
    "Write 1 to retard write pointer.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_TX_FIFO_WR_PTR_RTD_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_TX_FIFO_WR_PTR_RTD_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_TX_FIFO_WR_PTR_RTD_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_TX_FIFO_OFF_LD
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_TX_FIFO_OFF_LD_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE2_TX_FIFO_OFF_LD",
#if RU_INCLUDE_DESC
    "",
    "Write 1 to load IEEE AE geabox TX FIFO pointer offset."
    "This is to load read pointer = wr pointer - offset.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_TX_FIFO_OFF_LD_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_TX_FIFO_OFF_LD_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_TX_FIFO_OFF_LD_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_TX_FIFO_OFF
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_TX_FIFO_OFF_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE2_TX_FIFO_OFF",
#if RU_INCLUDE_DESC
    "",
    "Value to offset read pointer from write pointer.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_TX_FIFO_OFF_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_TX_FIFO_OFF_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_TX_FIFO_OFF_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_DELTA_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_DELTA_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_DELTA_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_DELTA_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_DELTA_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_DELTA_SGBE_GBOX_IEEE_AE2_TX_FIFO_PTR_DELTA
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_DELTA_SGBE_GBOX_IEEE_AE2_TX_FIFO_PTR_DELTA_FIELD =
{
    "SGBE_GBOX_IEEE_AE2_TX_FIFO_PTR_DELTA",
#if RU_INCLUDE_DESC
    "",
    "TX FIFO pointer delta."
    "This is to wr pointer value that is caputured when the read pointe"
    "is zero.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_DELTA_SGBE_GBOX_IEEE_AE2_TX_FIFO_PTR_DELTA_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_DELTA_SGBE_GBOX_IEEE_AE2_TX_FIFO_PTR_DELTA_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_DELTA_SGBE_GBOX_IEEE_AE2_TX_FIFO_PTR_DELTA_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE2_STROBE_REGS_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE2_STROBE_REGS_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE2_STROBE_REGS_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_STROBE_REGS_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_STROBE_REGS_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE2_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE2_ONU_ID
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE2_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE2_ONU_ID_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE2_ONU_ID",
#if RU_INCLUDE_DESC
    "",
    "ONU ID for stats",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE2_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE2_ONU_ID_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE2_ONU_ID_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE2_ONU_ID_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE2_STROBE_REGS_RESERVED1
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE2_STROBE_REGS_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE2_STROBE_REGS_RESERVED1_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_STROBE_REGS_RESERVED1_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_STROBE_REGS_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE2_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE2_GBID
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE2_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE2_GBID_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE2_GBID",
#if RU_INCLUDE_DESC
    "",
    "GBID strobe",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE2_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE2_GBID_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE2_GBID_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE2_GBID_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE2_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE2_RATE
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE2_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE2_RATE_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE2_RATE",
#if RU_INCLUDE_DESC
    "",
    "rate strobe",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE2_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE2_RATE_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE2_RATE_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE2_RATE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE2_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE2_UNASSIGN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE2_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE2_UNASSIGN_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE2_UNASSIGN",
#if RU_INCLUDE_DESC
    "",
    "unassigned strobe",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE2_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE2_UNASSIGN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE2_UNASSIGN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE2_UNASSIGN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE2_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE2_CDR
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE2_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE2_CDR_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE2_CDR",
#if RU_INCLUDE_DESC
    "",
    "external CDR strobe",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE2_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE2_CDR_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE2_CDR_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE2_CDR_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE2_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE2_RSSI
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE2_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE2_RSSI_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE2_RSSI",
#if RU_INCLUDE_DESC
    "",
    "rssi strobe",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE2_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE2_RSSI_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE2_RSSI_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE2_RSSI_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE2_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE2_STAT
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE2_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE2_STAT_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE2_STAT",
#if RU_INCLUDE_DESC
    "",
    "statistics strobe",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE2_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE2_STAT_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE2_STAT_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE2_STAT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE2_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE2_RANGING
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE2_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE2_RANGING_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE2_RANGING",
#if RU_INCLUDE_DESC
    "",
    "ranging strobe",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE2_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE2_RANGING_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE2_RANGING_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE2_RANGING_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE2_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE2_BURST_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE2_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE2_BURST_EN_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE2_BURST_EN",
#if RU_INCLUDE_DESC
    "",
    "burst enable strobe",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE2_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE2_BURST_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE2_BURST_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE2_BURST_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE2_WORDMODE_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE2_WORDMODE_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE2_WORDMODE_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_WORDMODE_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_WORDMODE_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE2_WORDMODE_CFG_SGBE_GBOX_IEEE_AE2_RX_WORDMODE
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE2_WORDMODE_CFG_SGBE_GBOX_IEEE_AE2_RX_WORDMODE_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE2_RX_WORDMODE",
#if RU_INCLUDE_DESC
    "",
    "Wordmode value for IEEE AE gearbox."
    "Default is 2b (2G IEEE AE), DO NOT CHANGE."
    "3'h5 = 2b"
    "3'h6 = 4b"
    "3'h1 = 16b"
    "3'h4 = 40b",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE2_WORDMODE_CFG_SGBE_GBOX_IEEE_AE2_RX_WORDMODE_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_WORDMODE_CFG_SGBE_GBOX_IEEE_AE2_RX_WORDMODE_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_WORDMODE_CFG_SGBE_GBOX_IEEE_AE2_RX_WORDMODE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE3_RST_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE3_RST_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE3_RST_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_RST_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_RST_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE3_RST_CFG_SGBE_GBOX_IEEE_AE3_RSTN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE3_RST_CFG_SGBE_GBOX_IEEE_AE3_RSTN_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE3_RSTN",
#if RU_INCLUDE_DESC
    "",
    "Active low async reset for entire IEEE AE gearbox."
    "This reset stops clocks from being passed to MAC.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE3_RST_CFG_SGBE_GBOX_IEEE_AE3_RSTN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_RST_CFG_SGBE_GBOX_IEEE_AE3_RSTN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_RST_CFG_SGBE_GBOX_IEEE_AE3_RSTN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE3_EN_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE3_EN_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE3_EN_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_EN_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_EN_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE3_EN_CFG_SGBE_GBOX_IEEE_AE3_TX_OS_MODE
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE3_EN_CFG_SGBE_GBOX_IEEE_AE3_TX_OS_MODE_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE3_TX_OS_MODE",
#if RU_INCLUDE_DESC
    "",
    "select TX OS for words to SERDES."
    "0 = OS1"
    "1 = OS2"
    "2 = OS4"
    "3 = OS8"
    ""
    "rate  D7S TX-W  TX-OS"
    "25 G    40      1"
    "10 G    40      1"
    "5 G    40      1"
    "5 G    40      2"
    "5 G    16      1"
    "5 G    16      2"
    "2.5 G   16      2"
    "2.5 G   40      4"
    "2.5 G   40      8"
    "2.5 G   16      1"
    "1 G    40      8",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE3_EN_CFG_SGBE_GBOX_IEEE_AE3_TX_OS_MODE_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_EN_CFG_SGBE_GBOX_IEEE_AE3_TX_OS_MODE_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_EN_CFG_SGBE_GBOX_IEEE_AE3_TX_OS_MODE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE3_EN_CFG_SGBE_GBOX_IEEE_AE3_TX_16B40B
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE3_EN_CFG_SGBE_GBOX_IEEE_AE3_TX_16B40B_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE3_TX_16B40B",
#if RU_INCLUDE_DESC
    "",
    "select TX word size to SERDES."
    "0 = 16b"
    "1 = 40b"
    ""
    "rate  D7S TX-W  TX-OS"
    "25 G    40      1"
    "10 G    40      1"
    "5 G    40      1"
    "5 G    40      2"
    "5 G    16      1"
    "5 G    16      2"
    "2.5 G   16      2"
    "2.5 G   40      4"
    "2.5 G   40      8"
    "2.5 G   16      1"
    "1 G    40      8",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE3_EN_CFG_SGBE_GBOX_IEEE_AE3_TX_16B40B_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_EN_CFG_SGBE_GBOX_IEEE_AE3_TX_16B40B_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_EN_CFG_SGBE_GBOX_IEEE_AE3_TX_16B40B_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE3_EN_CFG_SGBE_GBOX_IEEE_AE3_RX_MODE
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE3_EN_CFG_SGBE_GBOX_IEEE_AE3_RX_MODE_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE3_RX_MODE",
#if RU_INCLUDE_DESC
    "",
    "select RX word conversion mode."
    "0 = 2b to 40b."
    "1 = 4b to 40b."
    "2 = 16b to 40b."
    "3 = 40b to 40b.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE3_EN_CFG_SGBE_GBOX_IEEE_AE3_RX_MODE_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_EN_CFG_SGBE_GBOX_IEEE_AE3_RX_MODE_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_EN_CFG_SGBE_GBOX_IEEE_AE3_RX_MODE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE3_EN_CFG_SGBE_GBOX_IEEE_AE3_TX2RX_LOOP
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE3_EN_CFG_SGBE_GBOX_IEEE_AE3_TX2RX_LOOP_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE3_TX2RX_LOOP",
#if RU_INCLUDE_DESC
    "",
    "1 = select TX for RX, loopback",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE3_EN_CFG_SGBE_GBOX_IEEE_AE3_TX2RX_LOOP_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_EN_CFG_SGBE_GBOX_IEEE_AE3_TX2RX_LOOP_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_EN_CFG_SGBE_GBOX_IEEE_AE3_TX2RX_LOOP_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE3_EN_CFG_SGBE_GBOX_IEEE_AE3_STROBE_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE3_EN_CFG_SGBE_GBOX_IEEE_AE3_STROBE_EN_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE3_STROBE_EN",
#if RU_INCLUDE_DESC
    "",
    "Enable for IEEE AE strobe circuit.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE3_EN_CFG_SGBE_GBOX_IEEE_AE3_STROBE_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_EN_CFG_SGBE_GBOX_IEEE_AE3_STROBE_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_EN_CFG_SGBE_GBOX_IEEE_AE3_STROBE_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE3_EN_CFG_SGBE_GBOX_IEEE_AE3_TX_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE3_EN_CFG_SGBE_GBOX_IEEE_AE3_TX_EN_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE3_TX_EN",
#if RU_INCLUDE_DESC
    "",
    "Enable for IEEE AE TX circuit.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE3_EN_CFG_SGBE_GBOX_IEEE_AE3_TX_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_EN_CFG_SGBE_GBOX_IEEE_AE3_TX_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_EN_CFG_SGBE_GBOX_IEEE_AE3_TX_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE3_EN_CFG_SGBE_GBOX_IEEE_AE3_RX_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE3_EN_CFG_SGBE_GBOX_IEEE_AE3_RX_EN_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE3_RX_EN",
#if RU_INCLUDE_DESC
    "",
    "Enable for IEEE AE RX circuit.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE3_EN_CFG_SGBE_GBOX_IEEE_AE3_RX_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_EN_CFG_SGBE_GBOX_IEEE_AE3_RX_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_EN_CFG_SGBE_GBOX_IEEE_AE3_RX_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE3_CLK_CTL_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE3_CLK_CTL_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE3_CLK_CTL_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_CLK_CTL_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_CLK_CTL_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE3_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE3_TX_CLK_DIV_SEL
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE3_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE3_TX_CLK_DIV_SEL_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE3_TX_CLK_DIV_SEL",
#if RU_INCLUDE_DESC
    "",
    "rate  D7S RX-W  RX-WC  RX-OS  RX-40b-MAC  clk_gen div rx_clk_div_sel"
    "25 G    40    644.53   1    644.53   1    2'd0"
    "10 G    16    644.53   1    257.81   2.5    2'd1"
    "5 G    16    322.26   2    128.90   2.5    2'd1"
    "5 G    16    322.26   1    128.90   2.5    2'd1"
    "5 G    16    322.21   1    128.90   2.5    2'd1"
    "5 G    16    322.26   1    128.90   2.5    2'd1"
    "2.5 G    4    781.25   8    78.125   10    2'd2  // row"
    "NOT supported for A0"
    "2.5 G    4    781.25   8    78.125   10    2'd2  // row"
    "NOT supported for A0"
    "2.5 G   16    195.31   8    78.125   2.5    2'd1"
    "2.5 G   16    195.31   1    78.125   2.5    2'd1"
    "1 G     2    625.00   16    31.250   20    2'd3",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE3_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE3_TX_CLK_DIV_SEL_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE3_TX_CLK_DIV_SEL_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE3_TX_CLK_DIV_SEL_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE3_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE3_RX_CLK_DIV_SEL
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE3_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE3_RX_CLK_DIV_SEL_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE3_RX_CLK_DIV_SEL",
#if RU_INCLUDE_DESC
    "",
    "rate  D7S TX-W  TX-WC  TX-OS  TX-40b-MAC  clk_gen div tx_clk_div_sel"
    "25 G    40    644.53   1    644.53   1    3'd0"
    "10 G    40    257.81   1    257.81   1    3'd0"
    "5 G    40    128.90   1    128.90   1    3'd0"
    "5 G    40    257.81   2    128.90   2    3'd1"
    "5 G    16    322.21   1    644.53   2.5    3'd2"
    "5 G    16    644.53   2    644.53   5    3'd4"
    "2.5 G   16    390.62   2    78.125   5    3'd4  // row"
    "NOT supported for A0"
    "2.5 G   40    312.50   4    78.125   4    3'd3  // row"
    "NOT supported for A0"
    "2.5 G   40    625.00   8    78.125   8    3'd5"
    "2.5 G   16    195.31   1    78.125   2.5    3'd2"
    "1 G    40    250.00   8    31.250   8    3'd5",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE3_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE3_RX_CLK_DIV_SEL_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE3_RX_CLK_DIV_SEL_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE3_RX_CLK_DIV_SEL_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE3_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE3_MAC_RX_CLK_SEL
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE3_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE3_MAC_RX_CLK_SEL_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE3_MAC_RX_CLK_SEL",
#if RU_INCLUDE_DESC
    "",
    "1 = selext TX for RX, loopback",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE3_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE3_MAC_RX_CLK_SEL_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE3_MAC_RX_CLK_SEL_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE3_MAC_RX_CLK_SEL_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE3_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE3_CKEN_MAC_CLK
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE3_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE3_CKEN_MAC_CLK_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE3_CKEN_MAC_CLK",
#if RU_INCLUDE_DESC
    "",
    "enable MAC clock",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE3_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE3_CKEN_MAC_CLK_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE3_CKEN_MAC_CLK_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE3_CKEN_MAC_CLK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_CTL_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_CTL_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_CTL_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_CTL_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_CTL_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_RX_FIFO_RD_PTR_ADV
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_RX_FIFO_RD_PTR_ADV_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE3_RX_FIFO_RD_PTR_ADV",
#if RU_INCLUDE_DESC
    "",
    "Write 1 to advance read pointer.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_RX_FIFO_RD_PTR_ADV_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_RX_FIFO_RD_PTR_ADV_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_RX_FIFO_RD_PTR_ADV_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_RX_FIFO_RD_PTR_RTD
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_RX_FIFO_RD_PTR_RTD_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE3_RX_FIFO_RD_PTR_RTD",
#if RU_INCLUDE_DESC
    "",
    "Write 1 to retard read pointer.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_RX_FIFO_RD_PTR_RTD_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_RX_FIFO_RD_PTR_RTD_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_RX_FIFO_RD_PTR_RTD_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_RX_FIFO_WR_PTR_ADV
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_RX_FIFO_WR_PTR_ADV_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE3_RX_FIFO_WR_PTR_ADV",
#if RU_INCLUDE_DESC
    "",
    "Write 1 to advance write pointer.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_RX_FIFO_WR_PTR_ADV_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_RX_FIFO_WR_PTR_ADV_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_RX_FIFO_WR_PTR_ADV_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_RX_FIFO_WR_PTR_RTD
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_RX_FIFO_WR_PTR_RTD_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE3_RX_FIFO_WR_PTR_RTD",
#if RU_INCLUDE_DESC
    "",
    "Write 1 to retard write pointer.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_RX_FIFO_WR_PTR_RTD_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_RX_FIFO_WR_PTR_RTD_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_RX_FIFO_WR_PTR_RTD_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_RX_FIFO_WR_GEAR_ADV
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_RX_FIFO_WR_GEAR_ADV_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE3_RX_FIFO_WR_GEAR_ADV",
#if RU_INCLUDE_DESC
    "",
    "Write 1 to advance gear count for write pointer.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_RX_FIFO_WR_GEAR_ADV_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_RX_FIFO_WR_GEAR_ADV_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_RX_FIFO_WR_GEAR_ADV_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_RX_FIFO_WR_GEAR_RTD
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_RX_FIFO_WR_GEAR_RTD_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE3_RX_FIFO_WR_GEAR_RTD",
#if RU_INCLUDE_DESC
    "",
    "Write 1 to retard gear count for write pointer.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_RX_FIFO_WR_GEAR_RTD_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_RX_FIFO_WR_GEAR_RTD_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_RX_FIFO_WR_GEAR_RTD_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_RX_FIFO_OFF_LD
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_RX_FIFO_OFF_LD_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE3_RX_FIFO_OFF_LD",
#if RU_INCLUDE_DESC
    "",
    "Write 1 to load IEEE AE geabox RX FIFO pointer offset."
    "This is to load read pointer = wr pointer - offset.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_RX_FIFO_OFF_LD_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_RX_FIFO_OFF_LD_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_RX_FIFO_OFF_LD_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_RX_FIFO_OFF
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_RX_FIFO_OFF_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE3_RX_FIFO_OFF",
#if RU_INCLUDE_DESC
    "",
    "Value to offset read pointer from write pointer.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_RX_FIFO_OFF_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_RX_FIFO_OFF_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_RX_FIFO_OFF_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_DELTA_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_DELTA_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_DELTA_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_DELTA_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_DELTA_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_DELTA_SGBE_GBOX_IEEE_AE3_RX_FIFO_PTR_DELTA
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_DELTA_SGBE_GBOX_IEEE_AE3_RX_FIFO_PTR_DELTA_FIELD =
{
    "SGBE_GBOX_IEEE_AE3_RX_FIFO_PTR_DELTA",
#if RU_INCLUDE_DESC
    "",
    "RX FIFO pointer delta."
    "This is to wr pointer value that is caputured when the read pointe"
    "is zero.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_DELTA_SGBE_GBOX_IEEE_AE3_RX_FIFO_PTR_DELTA_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_DELTA_SGBE_GBOX_IEEE_AE3_RX_FIFO_PTR_DELTA_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_DELTA_SGBE_GBOX_IEEE_AE3_RX_FIFO_PTR_DELTA_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_CTL_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_CTL_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_CTL_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_CTL_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_CTL_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_TX_FIFO_RD_PTR_ADV
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_TX_FIFO_RD_PTR_ADV_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE3_TX_FIFO_RD_PTR_ADV",
#if RU_INCLUDE_DESC
    "",
    "Write 1 to advance read pointer.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_TX_FIFO_RD_PTR_ADV_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_TX_FIFO_RD_PTR_ADV_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_TX_FIFO_RD_PTR_ADV_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_TX_FIFO_RD_PTR_RTD
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_TX_FIFO_RD_PTR_RTD_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE3_TX_FIFO_RD_PTR_RTD",
#if RU_INCLUDE_DESC
    "",
    "Write 1 to retard read pointer.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_TX_FIFO_RD_PTR_RTD_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_TX_FIFO_RD_PTR_RTD_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_TX_FIFO_RD_PTR_RTD_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_TX_FIFO_RD_GEAR_ADV
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_TX_FIFO_RD_GEAR_ADV_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE3_TX_FIFO_RD_GEAR_ADV",
#if RU_INCLUDE_DESC
    "",
    "Write 1 to advance gear count for read pointer.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_TX_FIFO_RD_GEAR_ADV_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_TX_FIFO_RD_GEAR_ADV_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_TX_FIFO_RD_GEAR_ADV_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_TX_FIFO_RD_GEAR_RTD
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_TX_FIFO_RD_GEAR_RTD_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE3_TX_FIFO_RD_GEAR_RTD",
#if RU_INCLUDE_DESC
    "",
    "Write 1 to retard gear count for read pointer.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_TX_FIFO_RD_GEAR_RTD_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_TX_FIFO_RD_GEAR_RTD_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_TX_FIFO_RD_GEAR_RTD_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_TX_FIFO_WR_PTR_ADV
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_TX_FIFO_WR_PTR_ADV_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE3_TX_FIFO_WR_PTR_ADV",
#if RU_INCLUDE_DESC
    "",
    "Write 1 to advance write pointer.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_TX_FIFO_WR_PTR_ADV_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_TX_FIFO_WR_PTR_ADV_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_TX_FIFO_WR_PTR_ADV_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_TX_FIFO_WR_PTR_RTD
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_TX_FIFO_WR_PTR_RTD_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE3_TX_FIFO_WR_PTR_RTD",
#if RU_INCLUDE_DESC
    "",
    "Write 1 to retard write pointer.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_TX_FIFO_WR_PTR_RTD_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_TX_FIFO_WR_PTR_RTD_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_TX_FIFO_WR_PTR_RTD_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_TX_FIFO_OFF_LD
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_TX_FIFO_OFF_LD_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE3_TX_FIFO_OFF_LD",
#if RU_INCLUDE_DESC
    "",
    "Write 1 to load IEEE AE geabox TX FIFO pointer offset."
    "This is to load read pointer = wr pointer - offset.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_TX_FIFO_OFF_LD_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_TX_FIFO_OFF_LD_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_TX_FIFO_OFF_LD_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_TX_FIFO_OFF
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_TX_FIFO_OFF_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE3_TX_FIFO_OFF",
#if RU_INCLUDE_DESC
    "",
    "Value to offset read pointer from write pointer.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_TX_FIFO_OFF_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_TX_FIFO_OFF_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_TX_FIFO_OFF_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_DELTA_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_DELTA_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_DELTA_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_DELTA_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_DELTA_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_DELTA_SGBE_GBOX_IEEE_AE3_TX_FIFO_PTR_DELTA
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_DELTA_SGBE_GBOX_IEEE_AE3_TX_FIFO_PTR_DELTA_FIELD =
{
    "SGBE_GBOX_IEEE_AE3_TX_FIFO_PTR_DELTA",
#if RU_INCLUDE_DESC
    "",
    "TX FIFO pointer delta."
    "This is to wr pointer value that is caputured when the read pointe"
    "is zero.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_DELTA_SGBE_GBOX_IEEE_AE3_TX_FIFO_PTR_DELTA_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_DELTA_SGBE_GBOX_IEEE_AE3_TX_FIFO_PTR_DELTA_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_DELTA_SGBE_GBOX_IEEE_AE3_TX_FIFO_PTR_DELTA_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE3_STROBE_REGS_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE3_STROBE_REGS_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE3_STROBE_REGS_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_STROBE_REGS_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_STROBE_REGS_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE3_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE3_ONU_ID
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE3_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE3_ONU_ID_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE3_ONU_ID",
#if RU_INCLUDE_DESC
    "",
    "ONU ID for stats",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE3_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE3_ONU_ID_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE3_ONU_ID_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE3_ONU_ID_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE3_STROBE_REGS_RESERVED1
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE3_STROBE_REGS_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE3_STROBE_REGS_RESERVED1_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_STROBE_REGS_RESERVED1_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_STROBE_REGS_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE3_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE3_GBID
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE3_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE3_GBID_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE3_GBID",
#if RU_INCLUDE_DESC
    "",
    "GBID strobe",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE3_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE3_GBID_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE3_GBID_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE3_GBID_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE3_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE3_RATE
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE3_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE3_RATE_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE3_RATE",
#if RU_INCLUDE_DESC
    "",
    "rate strobe",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE3_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE3_RATE_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE3_RATE_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE3_RATE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE3_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE3_UNASSIGN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE3_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE3_UNASSIGN_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE3_UNASSIGN",
#if RU_INCLUDE_DESC
    "",
    "unassigned strobe",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE3_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE3_UNASSIGN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE3_UNASSIGN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE3_UNASSIGN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE3_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE3_CDR
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE3_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE3_CDR_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE3_CDR",
#if RU_INCLUDE_DESC
    "",
    "external CDR strobe",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE3_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE3_CDR_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE3_CDR_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE3_CDR_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE3_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE3_RSSI
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE3_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE3_RSSI_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE3_RSSI",
#if RU_INCLUDE_DESC
    "",
    "rssi strobe",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE3_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE3_RSSI_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE3_RSSI_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE3_RSSI_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE3_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE3_STAT
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE3_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE3_STAT_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE3_STAT",
#if RU_INCLUDE_DESC
    "",
    "statistics strobe",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE3_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE3_STAT_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE3_STAT_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE3_STAT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE3_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE3_RANGING
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE3_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE3_RANGING_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE3_RANGING",
#if RU_INCLUDE_DESC
    "",
    "ranging strobe",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE3_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE3_RANGING_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE3_RANGING_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE3_RANGING_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE3_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE3_BURST_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE3_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE3_BURST_EN_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE3_BURST_EN",
#if RU_INCLUDE_DESC
    "",
    "burst enable strobe",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE3_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE3_BURST_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE3_BURST_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE3_BURST_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE3_WORDMODE_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE3_WORDMODE_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE3_WORDMODE_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_WORDMODE_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_WORDMODE_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE3_WORDMODE_CFG_SGBE_GBOX_IEEE_AE3_RX_WORDMODE
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE3_WORDMODE_CFG_SGBE_GBOX_IEEE_AE3_RX_WORDMODE_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE3_RX_WORDMODE",
#if RU_INCLUDE_DESC
    "",
    "Wordmode value for IEEE AE gearbox."
    "Default is 2b (2G IEEE AE), DO NOT CHANGE."
    "3'h5 = 2b"
    "3'h6 = 4b"
    "3'h1 = 16b"
    "3'h4 = 40b",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE3_WORDMODE_CFG_SGBE_GBOX_IEEE_AE3_RX_WORDMODE_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_WORDMODE_CFG_SGBE_GBOX_IEEE_AE3_RX_WORDMODE_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_WORDMODE_CFG_SGBE_GBOX_IEEE_AE3_RX_WORDMODE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE_TX_TSC_CLK_CTL_RESERVED0
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE_TX_TSC_CLK_CTL_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE_TX_TSC_CLK_CTL_RESERVED0_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE_TX_TSC_CLK_CTL_RESERVED0_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE_TX_TSC_CLK_CTL_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE_TX_TSC_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE_TX_TSC_CLK_SEL
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE_TX_TSC_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE_TX_TSC_CLK_SEL_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE_TX_TSC_CLK_SEL",
#if RU_INCLUDE_DESC
    "",
    "not dynamic, should set before reset and enable."
    "0 = AE0 TX clock for TSC clock"
    ".1 = AE1 TX clock for TSC clock"
    ".2 = AE2 TX clock for TSC clock"
    ".3 = AE3 TX clock for TSC clock"
    ".",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE_TX_TSC_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE_TX_TSC_CLK_SEL_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE_TX_TSC_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE_TX_TSC_CLK_SEL_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE_TX_TSC_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE_TX_TSC_CLK_SEL_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE_TX_TSC_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE_TX_TSC_CLK_EN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE_TX_TSC_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE_TX_TSC_CLK_EN_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE_TX_TSC_CLK_EN",
#if RU_INCLUDE_DESC
    "",
    "Enable for CKEN.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE_TX_TSC_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE_TX_TSC_CLK_EN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE_TX_TSC_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE_TX_TSC_CLK_EN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE_TX_TSC_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE_TX_TSC_CLK_EN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: SGBE_ONU_SGBE_ONU_IEEE_AE_TX_TSC_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE_TX_TSC_CLK_RSTN
 ******************************************************************************/
const ru_field_rec SGBE_ONU_SGBE_ONU_IEEE_AE_TX_TSC_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE_TX_TSC_CLK_RSTN_FIELD =
{
    "CFG_SGBE_GBOX_IEEE_AE_TX_TSC_CLK_RSTN",
#if RU_INCLUDE_DESC
    "",
    "Reset for DRS for enable.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE_TX_TSC_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE_TX_TSC_CLK_RSTN_FIELD_MASK,
    0,
    SGBE_ONU_SGBE_ONU_IEEE_AE_TX_TSC_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE_TX_TSC_CLK_RSTN_FIELD_WIDTH,
    SGBE_ONU_SGBE_ONU_IEEE_AE_TX_TSC_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE_TX_TSC_CLK_RSTN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

#endif /* RU_INCLUDE_FIELD_DB */

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_SPARE
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_SPARE_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_SPARE_CFG_SGBE_TOP_SPARE_REGS_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_SPARE_REG = 
{
    "SGBE_ONU_SPARE",
#if RU_INCLUDE_DESC
    "SGBE_ONU_SPARE Register",
    "Spare read write register in SWITCH section.",
#endif
    SGBE_ONU_SGBE_ONU_SPARE_REG_OFFSET,
    0,
    0,
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    SGBE_ONU_SGBE_ONU_SPARE_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_SUB_RSTN
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_SUB_RSTN_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_SUB_RSTN_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_SUB_RSTN_CFG_SGBE_SWITCH_REGS_RSTN_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_SUB_RSTN_REG = 
{
    "SGBE_ONU_SUB_RSTN",
#if RU_INCLUDE_DESC
    "SGBE_ONU_SUB_RSTN Register",
    "Software reset control for registers module.",
#endif
    SGBE_ONU_SGBE_ONU_SUB_RSTN_REG_OFFSET,
    0,
    0,
    1,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    SGBE_ONU_SGBE_ONU_SUB_RSTN_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_SW_INT_EN
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_SW_INT_EN_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_SW_INT_EN_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_SW_INT_EN_CFG_SGBE_TOP_SW_INT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_SW_INT_EN_REG = 
{
    "SGBE_ONU_SW_INT_EN",
#if RU_INCLUDE_DESC
    "SGBE_ONU_SW_INT_EN Register",
    "Allows SW to assert interrupt from SGB to itself, used for testing",
#endif
    SGBE_ONU_SGBE_ONU_SW_INT_EN_REG_OFFSET,
    0,
    0,
    2,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    SGBE_ONU_SGBE_ONU_SW_INT_EN_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_INT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_INT_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_INT_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_INT_SGBE_SWITCH_INT_FIELD,
    &SGBE_ONU_SGBE_ONU_INT_SGBE_TOP_ACK_TIMEOUT_INT_FIELD,
    &SGBE_ONU_SGBE_ONU_INT_SGBE_TOP_REGS_ERR_INT_FIELD,
    &SGBE_ONU_SGBE_ONU_INT_SGBE_TOP_SW_INT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_INT_REG = 
{
    "SGBE_ONU_INT",
#if RU_INCLUDE_DESC
    "SGBE_ONU_INT Register",
    "SGBE top register interrupts",
#endif
    SGBE_ONU_SGBE_ONU_INT_REG_OFFSET,
    0,
    0,
    3,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    5,
    SGBE_ONU_SGBE_ONU_INT_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_INT_EN
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_INT_EN_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_INT_EN_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_INT_EN_SGBE_SWITCH_INT_EN_FIELD,
    &SGBE_ONU_SGBE_ONU_INT_EN_SGBE_TOP_ACK_TIMEOUT_INT_EN_FIELD,
    &SGBE_ONU_SGBE_ONU_INT_EN_SGBE_TOP_REGS_ERR_INT_EN_FIELD,
    &SGBE_ONU_SGBE_ONU_INT_EN_SGBE_TOP_SW_INT_EN_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_INT_EN_REG = 
{
    "SGBE_ONU_INT_EN",
#if RU_INCLUDE_DESC
    "SGBE_ONU_INT_EN Register",
    "Block level interrupt enables. These bits enable the effect on the"
    "upper-level interrupt out of the SGB",
#endif
    SGBE_ONU_SGBE_ONU_INT_EN_REG_OFFSET,
    0,
    0,
    4,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    5,
    SGBE_ONU_SGBE_ONU_INT_EN_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_GBOX_EPON_INT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_SGBE_GBOX_EPON_CA_TX_FIFO_PTR_COL_INT_FIELD,
    &SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_SGBE_GBOX_EPON_CA_RX1_FIFO_OVERFLOW_INT_FIELD,
    &SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_SGBE_GBOX_EPON_CA_RX0_FIFO_OVERFLOW_INT_FIELD,
    &SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_SGBE_GBOX_EPON_AV1_TX_FIFO_PTR_COL_INT_FIELD,
    &SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_SGBE_GBOX_EPON_AV1_RX_FIFO_OVERFLOW_INT_FIELD,
    &SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_SGBE_GBOX_EPON_AV0_TX_FIFO_PTR_COL_INT_FIELD,
    &SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_SGBE_GBOX_EPON_AV0_RX_FIFO_OVERFLOW_INT_FIELD,
    &SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_SGBE_GBOX_EPON_AH1_TX_FIFO_PTR_COL_INT_FIELD,
    &SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_SGBE_GBOX_EPON_AH1_RX_FIFO_PTR_COL_INT_FIELD,
    &SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_SGBE_GBOX_EPON_AH0_TX_FIFO_PTR_COL_INT_FIELD,
    &SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_SGBE_GBOX_EPON_AH0_RX_FIFO_PTR_COL_INT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_REG = 
{
    "SGBE_ONU_GBOX_EPON_INT",
#if RU_INCLUDE_DESC
    "SGBE_ONU_GBOX_EPON_INT Register",
    "SGBE EPON 802.3ah, 802.3av and 802.3ca gearbox interrupts.",
#endif
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_REG_OFFSET,
    0,
    0,
    5,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    12,
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_SGBE_GBOX_EPON_CA_TX_FIFO_PTR_COL_INT_EN_FIELD,
    &SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_SGBE_GBOX_EPON_CA_RX1_FIFO_OVERFLOW_INT_EN_FIELD,
    &SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_SGBE_GBOX_EPON_CA_RX0_FIFO_OVERFLOW_INT_EN_FIELD,
    &SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_SGBE_GBOX_EPON_AV1_TX_FIFO_PTR_COL_INT_EN_FIELD,
    &SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_SGBE_GBOX_EPON_AV1_RX_FIFO_OVERFLOW_INT_EN_FIELD,
    &SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_SGBE_GBOX_EPON_AV0_TX_FIFO_PTR_COL_INT_EN_FIELD,
    &SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_SGBE_GBOX_EPON_AV0_RX_FIFO_OVERFLOW_INT_EN_FIELD,
    &SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_SGBE_GBOX_EPON_AH1_TX_FIFO_PTR_COL_INT_EN_FIELD,
    &SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_SGBE_GBOX_EPON_AH1_RX_FIFO_PTR_COL_INT_EN_FIELD,
    &SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_SGBE_GBOX_EPON_AH0_TX_FIFO_PTR_COL_INT_EN_FIELD,
    &SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_SGBE_GBOX_EPON_AH0_RX_FIFO_PTR_COL_INT_EN_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_REG = 
{
    "SGBE_ONU_GBOX_EPON_INT_EN",
#if RU_INCLUDE_DESC
    "SGBE_ONU_GBOX_EPON_INT_EN Register",
    "Interrupt enable for SGBE EPON 802.3ah, 802.3av and 802.3ca gearbox"
    "interrupts"
    "1'b1 = enable",
#endif
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_REG_OFFSET,
    0,
    0,
    6,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    12,
    SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_SGBE_GBOX_IEEE_AE3_TX_FIFO_PTR_COL_INT_FIELD,
    &SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_SGBE_GBOX_IEEE_AE3_RX_FIFO_PTR_COL_INT_FIELD,
    &SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_SGBE_GBOX_IEEE_AE2_TX_FIFO_PTR_COL_INT_FIELD,
    &SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_SGBE_GBOX_IEEE_AE2_RX_FIFO_PTR_COL_INT_FIELD,
    &SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_SGBE_GBOX_IEEE_AE1_TX_FIFO_PTR_COL_INT_FIELD,
    &SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_SGBE_GBOX_IEEE_AE1_RX_FIFO_PTR_COL_INT_FIELD,
    &SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_SGBE_GBOX_IEEE_AE0_TX_FIFO_PTR_COL_INT_FIELD,
    &SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_SGBE_GBOX_IEEE_AE0_RX_FIFO_PTR_COL_INT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_REG = 
{
    "SGBE_ONU_GBOX_IEEE_INT",
#if RU_INCLUDE_DESC
    "SGBE_ONU_GBOX_IEEE_INT Register",
    "SGBE EPON 802.3ah, 802.3av and 802.3ca gearbox interrupts.",
#endif
    SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_REG_OFFSET,
    0,
    0,
    7,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    9,
    SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_EN
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_EN_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_EN_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_EN_SGBE_GBOX_IEEE_AE3_TX_FIFO_PTR_COL_INT_EN_FIELD,
    &SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_EN_SGBE_GBOX_IEEE_AE3_RX_FIFO_PTR_COL_INT_EN_FIELD,
    &SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_EN_SGBE_GBOX_IEEE_AE2_TX_FIFO_PTR_COL_INT_EN_FIELD,
    &SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_EN_SGBE_GBOX_IEEE_AE2_RX_FIFO_PTR_COL_INT_EN_FIELD,
    &SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_EN_SGBE_GBOX_IEEE_AE1_TX_FIFO_PTR_COL_INT_EN_FIELD,
    &SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_EN_SGBE_GBOX_IEEE_AE1_RX_FIFO_PTR_COL_INT_EN_FIELD,
    &SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_EN_SGBE_GBOX_IEEE_AE0_TX_FIFO_PTR_COL_INT_EN_FIELD,
    &SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_EN_SGBE_GBOX_IEEE_AE0_RX_FIFO_PTR_COL_INT_EN_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_EN_REG = 
{
    "SGBE_ONU_GBOX_IEEE_INT_EN",
#if RU_INCLUDE_DESC
    "SGBE_ONU_GBOX_IEEE_INT_EN Register",
    "Interrupt enable for SGBE EPON 802.3ah, 802.3av and 802.3ca gearbox"
    "interrupts"
    "1'b1 = enable",
#endif
    SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_EN_REG_OFFSET,
    0,
    0,
    8,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    9,
    SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_EN_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_EPON_AH0_RST
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_EPON_AH0_RST_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_EPON_AH0_RST_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AH0_RST_CFG_SGBE_GBOX_EPON_AH0_RSTN_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_EPON_AH0_RST_REG = 
{
    "SGBE_ONU_EPON_AH0_RST",
#if RU_INCLUDE_DESC
    "SGBE_ONU_EPON_AH0_RST Register",
    "Async reset for 802.3ah gearbox",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH0_RST_REG_OFFSET,
    0,
    0,
    9,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    SGBE_ONU_SGBE_ONU_EPON_AH0_RST_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_EPON_AH0_EN
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_EPON_AH0_EN_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_EPON_AH0_EN_CFG_SGBE_GBOX_EPON_AH0_CA_ONU_MODE_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AH0_EN_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AH0_EN_CFG_SGBE_GBOX_EPON_AH0_RX_TDMR_RESTART_EN_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AH0_EN_RESERVED1_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AH0_EN_CFG_SGBE_GBOX_EPON_AH0_RX_MUX_SELECTED_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AH0_EN_CFG_SGBE_GBOX_EPON_AH0_RX_USE_MUX_SELECTED_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AH0_EN_CFG_SGBE_GBOX_EPON_AH0_RX_USE_BURST_EN_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AH0_EN_CFG_SGBE_GBOX_EPON_AH0_RX_2P5G_AE_EN_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AH0_EN_CFG_SGBE_GBOX_EPON_AH0_TX_2P5G_AE_EN_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AH0_EN_CFG_SGBE_GBOX_EPON_AH0_TX_2G_EN_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AH0_EN_CFG_SGBE_GBOX_EPON_AH0_STROBE_EN_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AH0_EN_CFG_SGBE_GBOX_EPON_AH0_TX_EN_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AH0_EN_CFG_SGBE_GBOX_EPON_AH0_RX_EN_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_EPON_AH0_EN_REG = 
{
    "SGBE_ONU_EPON_AH0_EN",
#if RU_INCLUDE_DESC
    "SGBE_ONU_EPON_AH0_EN Register",
    "Enable for 802.3ah gearbox",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH0_EN_REG_OFFSET,
    0,
    0,
    10,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    13,
    SGBE_ONU_SGBE_ONU_EPON_AH0_EN_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_EPON_AH0_CLK_CTL
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_EPON_AH0_CLK_CTL_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_EPON_AH0_CLK_CTL_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AH0_CLK_CTL_CFG_SGBE_GBOX_EPON_AH0_CKEN_MAC_CLK_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_EPON_AH0_CLK_CTL_REG = 
{
    "SGBE_ONU_EPON_AH0_CLK_CTL",
#if RU_INCLUDE_DESC
    "SGBE_ONU_EPON_AH0_CLK_CTL Register",
    "Clock generation circuit control register for 802.3ah gearbox",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH0_CLK_CTL_REG_OFFSET,
    0,
    0,
    11,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    SGBE_ONU_SGBE_ONU_EPON_AH0_CLK_CTL_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_EPON_AH0_RX_FIFO_CTL
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_EPON_AH0_RX_FIFO_CTL_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_EPON_AH0_RX_FIFO_CTL_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AH0_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AH0_RX_FIFO_OFF_LD_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AH0_RX_FIFO_CTL_RESERVED1_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AH0_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AH0_RX_FIFO_OFF_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_EPON_AH0_RX_FIFO_CTL_REG = 
{
    "SGBE_ONU_EPON_AH0_RX_FIFO_CTL",
#if RU_INCLUDE_DESC
    "SGBE_ONU_EPON_AH0_RX_FIFO_CTL Register",
    "RX FIFO pointer offset control for 802.3ah gearbox",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH0_RX_FIFO_CTL_REG_OFFSET,
    0,
    0,
    12,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    4,
    SGBE_ONU_SGBE_ONU_EPON_AH0_RX_FIFO_CTL_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_EPON_AH0_RX_FIFO_DELTA
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_EPON_AH0_RX_FIFO_DELTA_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_EPON_AH0_RX_FIFO_DELTA_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AH0_RX_FIFO_DELTA_SGBE_GBOX_EPON_AH0_RX_FIFO_PTR_DELTA_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_EPON_AH0_RX_FIFO_DELTA_REG = 
{
    "SGBE_ONU_EPON_AH0_RX_FIFO_DELTA",
#if RU_INCLUDE_DESC
    "SGBE_ONU_EPON_AH0_RX_FIFO_DELTA Register",
    "RX FIFO pointer delta from 802.3ah gearbox",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH0_RX_FIFO_DELTA_REG_OFFSET,
    0,
    0,
    13,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    SGBE_ONU_SGBE_ONU_EPON_AH0_RX_FIFO_DELTA_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_EPON_AH0_TX_FIFO_CTL
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_EPON_AH0_TX_FIFO_CTL_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_EPON_AH0_TX_FIFO_CTL_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AH0_TX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AH0_TX_FIFO_OFF_LD_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AH0_TX_FIFO_CTL_RESERVED1_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AH0_TX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AH0_TX_FIFO_OFF_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_EPON_AH0_TX_FIFO_CTL_REG = 
{
    "SGBE_ONU_EPON_AH0_TX_FIFO_CTL",
#if RU_INCLUDE_DESC
    "SGBE_ONU_EPON_AH0_TX_FIFO_CTL Register",
    "TX FIFO pointer offset control for 802.3ah gearbox",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH0_TX_FIFO_CTL_REG_OFFSET,
    0,
    0,
    14,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    4,
    SGBE_ONU_SGBE_ONU_EPON_AH0_TX_FIFO_CTL_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_EPON_AH0_TX_FIFO_DELTA
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_EPON_AH0_TX_FIFO_DELTA_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_EPON_AH0_TX_FIFO_DELTA_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AH0_TX_FIFO_DELTA_SGBE_GBOX_EPON_AH0_TX_FIFO_PTR_DELTA_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_EPON_AH0_TX_FIFO_DELTA_REG = 
{
    "SGBE_ONU_EPON_AH0_TX_FIFO_DELTA",
#if RU_INCLUDE_DESC
    "SGBE_ONU_EPON_AH0_TX_FIFO_DELTA Register",
    "TX FIFO pointer delta from 802.3ah gearbox",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH0_TX_FIFO_DELTA_REG_OFFSET,
    0,
    0,
    15,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    SGBE_ONU_SGBE_ONU_EPON_AH0_TX_FIFO_DELTA_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_EPON_AH0_GBID_FORCE
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_EPON_AH0_GBID_FORCE_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_EPON_AH0_GBID_FORCE_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AH0_GBID_FORCE_CFG_SGBE_GBOX_EPON_AH0_GBID_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AH0_GBID_FORCE_CFG_SGBE_GBOX_EPON_AH0_GBID_EN_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_EPON_AH0_GBID_FORCE_REG = 
{
    "SGBE_ONU_EPON_AH0_GBID_FORCE",
#if RU_INCLUDE_DESC
    "SGBE_ONU_EPON_AH0_GBID_FORCE Register",
    "Overide SOA from MAC with GBID.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH0_GBID_FORCE_REG_OFFSET,
    0,
    0,
    16,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    SGBE_ONU_SGBE_ONU_EPON_AH0_GBID_FORCE_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_EPON_AH0_WORDMODE
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_EPON_AH0_WORDMODE_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_EPON_AH0_WORDMODE_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AH0_WORDMODE_CFG_SGBE_GBOX_EPON_AH0_RX_WORDMODE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_EPON_AH0_WORDMODE_REG = 
{
    "SGBE_ONU_EPON_AH0_WORDMODE",
#if RU_INCLUDE_DESC
    "SGBE_ONU_EPON_AH0_WORDMODE Register",
    "Setting for wordmode. This sets the RX word width for SERDES",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH0_WORDMODE_REG_OFFSET,
    0,
    0,
    17,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    SGBE_ONU_SGBE_ONU_EPON_AH0_WORDMODE_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_EPON_AH0_RX_BE_WIN
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_EPON_AH0_RX_BE_WIN_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_EPON_AH0_RX_BE_WIN_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AH0_RX_BE_WIN_CFG_SGBE_GBOX_EPON_AH0_RX_BE_WIN_SIZ_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AH0_RX_BE_WIN_RESERVED1_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AH0_RX_BE_WIN_CFG_SGBE_GBOX_EPON_AH0_RX_BE_WIN_DEL_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_EPON_AH0_RX_BE_WIN_REG = 
{
    "SGBE_ONU_EPON_AH0_RX_BE_WIN",
#if RU_INCLUDE_DESC
    "SGBE_ONU_EPON_AH0_RX_BE_WIN Register",
    "Window function for gating BE to MAC.  This allows the BE to MAC to be"
    "gated."
    "No gating for BE associated with ranging.  The entire BE for ranging is"
    "passed"
    "If both values are 0's then window function is off.  The entire BE is"
    "passed"
    "If delay is non 0 and window size is 0 then window opens after dealy"
    "and on for rest of BE."
    "If is 0 and window size is non 0 then window opens immediately and on"
    "for size.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH0_RX_BE_WIN_REG_OFFSET,
    0,
    0,
    18,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    4,
    SGBE_ONU_SGBE_ONU_EPON_AH0_RX_BE_WIN_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_EPON_AH1_RST
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_EPON_AH1_RST_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_EPON_AH1_RST_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AH1_RST_CFG_SGBE_GBOX_EPON_AH1_RSTN_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_EPON_AH1_RST_REG = 
{
    "SGBE_ONU_EPON_AH1_RST",
#if RU_INCLUDE_DESC
    "SGBE_ONU_EPON_AH1_RST Register",
    "Async reset for 802.3ah gearbox",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH1_RST_REG_OFFSET,
    0,
    0,
    19,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    SGBE_ONU_SGBE_ONU_EPON_AH1_RST_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_EPON_AH1_EN
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_EPON_AH1_EN_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_EPON_AH1_EN_CFG_SGBE_GBOX_EPON_AH1_CA_ONU_MODE_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AH1_EN_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AH1_EN_CFG_SGBE_GBOX_EPON_AH1_RX_TDMR_RESTART_EN_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AH1_EN_RESERVED1_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AH1_EN_CFG_SGBE_GBOX_EPON_AH1_RX_MUX_SELECTED_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AH1_EN_CFG_SGBE_GBOX_EPON_AH1_RX_USE_MUX_SELECTED_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AH1_EN_CFG_SGBE_GBOX_EPON_AH1_RX_USE_BURST_EN_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AH1_EN_CFG_SGBE_GBOX_EPON_AH1_RX_2P5G_AE_EN_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AH1_EN_CFG_SGBE_GBOX_EPON_AH1_TX_2P5G_AE_EN_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AH1_EN_CFG_SGBE_GBOX_EPON_AH1_TX_2G_EN_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AH1_EN_CFG_SGBE_GBOX_EPON_AH1_STROBE_EN_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AH1_EN_CFG_SGBE_GBOX_EPON_AH1_TX_EN_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AH1_EN_CFG_SGBE_GBOX_EPON_AH1_RX_EN_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_EPON_AH1_EN_REG = 
{
    "SGBE_ONU_EPON_AH1_EN",
#if RU_INCLUDE_DESC
    "SGBE_ONU_EPON_AH1_EN Register",
    "Enable for 802.3ah gearbox",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH1_EN_REG_OFFSET,
    0,
    0,
    20,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    13,
    SGBE_ONU_SGBE_ONU_EPON_AH1_EN_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_EPON_AH1_CLK_CTL
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_EPON_AH1_CLK_CTL_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_EPON_AH1_CLK_CTL_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AH1_CLK_CTL_CFG_SGBE_GBOX_EPON_AH1_CKEN_MAC_CLK_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_EPON_AH1_CLK_CTL_REG = 
{
    "SGBE_ONU_EPON_AH1_CLK_CTL",
#if RU_INCLUDE_DESC
    "SGBE_ONU_EPON_AH1_CLK_CTL Register",
    "Clock generation circuit control register for 802.3ah gearbox",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH1_CLK_CTL_REG_OFFSET,
    0,
    0,
    21,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    SGBE_ONU_SGBE_ONU_EPON_AH1_CLK_CTL_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_EPON_AH1_RX_FIFO_CTL
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_EPON_AH1_RX_FIFO_CTL_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_EPON_AH1_RX_FIFO_CTL_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AH1_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AH1_RX_FIFO_OFF_LD_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AH1_RX_FIFO_CTL_RESERVED1_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AH1_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AH1_RX_FIFO_OFF_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_EPON_AH1_RX_FIFO_CTL_REG = 
{
    "SGBE_ONU_EPON_AH1_RX_FIFO_CTL",
#if RU_INCLUDE_DESC
    "SGBE_ONU_EPON_AH1_RX_FIFO_CTL Register",
    "RX FIFO pointer offset control for 802.3ah gearbox",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH1_RX_FIFO_CTL_REG_OFFSET,
    0,
    0,
    22,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    4,
    SGBE_ONU_SGBE_ONU_EPON_AH1_RX_FIFO_CTL_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_EPON_AH1_RX_FIFO_DELTA
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_EPON_AH1_RX_FIFO_DELTA_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_EPON_AH1_RX_FIFO_DELTA_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AH1_RX_FIFO_DELTA_SGBE_GBOX_EPON_AH1_RX_FIFO_PTR_DELTA_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_EPON_AH1_RX_FIFO_DELTA_REG = 
{
    "SGBE_ONU_EPON_AH1_RX_FIFO_DELTA",
#if RU_INCLUDE_DESC
    "SGBE_ONU_EPON_AH1_RX_FIFO_DELTA Register",
    "RX FIFO pointer delta from 802.3ah gearbox",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH1_RX_FIFO_DELTA_REG_OFFSET,
    0,
    0,
    23,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    SGBE_ONU_SGBE_ONU_EPON_AH1_RX_FIFO_DELTA_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_EPON_AH1_TX_FIFO_CTL
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_EPON_AH1_TX_FIFO_CTL_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_EPON_AH1_TX_FIFO_CTL_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AH1_TX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AH1_TX_FIFO_OFF_LD_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AH1_TX_FIFO_CTL_RESERVED1_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AH1_TX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AH1_TX_FIFO_OFF_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_EPON_AH1_TX_FIFO_CTL_REG = 
{
    "SGBE_ONU_EPON_AH1_TX_FIFO_CTL",
#if RU_INCLUDE_DESC
    "SGBE_ONU_EPON_AH1_TX_FIFO_CTL Register",
    "TX FIFO pointer offset control for 802.3ah gearbox",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH1_TX_FIFO_CTL_REG_OFFSET,
    0,
    0,
    24,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    4,
    SGBE_ONU_SGBE_ONU_EPON_AH1_TX_FIFO_CTL_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_EPON_AH1_TX_FIFO_DELTA
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_EPON_AH1_TX_FIFO_DELTA_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_EPON_AH1_TX_FIFO_DELTA_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AH1_TX_FIFO_DELTA_SGBE_GBOX_EPON_AH1_TX_FIFO_PTR_DELTA_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_EPON_AH1_TX_FIFO_DELTA_REG = 
{
    "SGBE_ONU_EPON_AH1_TX_FIFO_DELTA",
#if RU_INCLUDE_DESC
    "SGBE_ONU_EPON_AH1_TX_FIFO_DELTA Register",
    "TX FIFO pointer delta from 802.3ah gearbox",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH1_TX_FIFO_DELTA_REG_OFFSET,
    0,
    0,
    25,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    SGBE_ONU_SGBE_ONU_EPON_AH1_TX_FIFO_DELTA_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_EPON_AH1_GBID_FORCE
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_EPON_AH1_GBID_FORCE_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_EPON_AH1_GBID_FORCE_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AH1_GBID_FORCE_CFG_SGBE_GBOX_EPON_AH1_GBID_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AH1_GBID_FORCE_CFG_SGBE_GBOX_EPON_AH1_GBID_EN_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_EPON_AH1_GBID_FORCE_REG = 
{
    "SGBE_ONU_EPON_AH1_GBID_FORCE",
#if RU_INCLUDE_DESC
    "SGBE_ONU_EPON_AH1_GBID_FORCE Register",
    "Overide SOA from MAC with GBID.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH1_GBID_FORCE_REG_OFFSET,
    0,
    0,
    26,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    SGBE_ONU_SGBE_ONU_EPON_AH1_GBID_FORCE_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_EPON_AH1_WORDMODE
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_EPON_AH1_WORDMODE_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_EPON_AH1_WORDMODE_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AH1_WORDMODE_CFG_SGBE_GBOX_EPON_AH1_RX_WORDMODE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_EPON_AH1_WORDMODE_REG = 
{
    "SGBE_ONU_EPON_AH1_WORDMODE",
#if RU_INCLUDE_DESC
    "SGBE_ONU_EPON_AH1_WORDMODE Register",
    "Setting for wordmode. This sets the RX word width for SERDES",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH1_WORDMODE_REG_OFFSET,
    0,
    0,
    27,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    SGBE_ONU_SGBE_ONU_EPON_AH1_WORDMODE_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_EPON_AH1_RX_BE_WIN
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_EPON_AH1_RX_BE_WIN_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_EPON_AH1_RX_BE_WIN_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AH1_RX_BE_WIN_CFG_SGBE_GBOX_EPON_AH1_RX_BE_WIN_SIZ_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AH1_RX_BE_WIN_RESERVED1_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AH1_RX_BE_WIN_CFG_SGBE_GBOX_EPON_AH1_RX_BE_WIN_DEL_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_EPON_AH1_RX_BE_WIN_REG = 
{
    "SGBE_ONU_EPON_AH1_RX_BE_WIN",
#if RU_INCLUDE_DESC
    "SGBE_ONU_EPON_AH1_RX_BE_WIN Register",
    "Window function for gating BE to MAC.  This allows the BE to MAC to be"
    "gated."
    "No gating for BE associated with ranging.  The entire BE for ranging is"
    "passed"
    "If both values are 0's then window function is off.  The entire BE is"
    "passed"
    "If delay is non 0 and window size is 0 then window opens after dealy"
    "and on for rest of BE."
    "If is 0 and window size is non 0 then window opens immediately and on"
    "for size.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AH1_RX_BE_WIN_REG_OFFSET,
    0,
    0,
    28,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    4,
    SGBE_ONU_SGBE_ONU_EPON_AH1_RX_BE_WIN_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_EPON_AV0_RST
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_EPON_AV0_RST_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_EPON_AV0_RST_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AV0_RST_CFG_SGBE_GBOX_EPON_AV0_RSTN_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_EPON_AV0_RST_REG = 
{
    "SGBE_ONU_EPON_AV0_RST",
#if RU_INCLUDE_DESC
    "SGBE_ONU_EPON_AV0_RST Register",
    "Async reset for 802.3av gearbox",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV0_RST_REG_OFFSET,
    0,
    0,
    29,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    SGBE_ONU_SGBE_ONU_EPON_AV0_RST_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_EPON_AV0_EN
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_EPON_AV0_EN_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_EPON_AV0_EN_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AV0_EN_CFG_SGBE_GBOX_EPON_AV0_RX_TDMR_RESTART_EN_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AV0_EN_RESERVED1_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AV0_EN_CFG_SGBE_GBOX_EPON_AV0_RX_MUX_SELECTED_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AV0_EN_CFG_SGBE_GBOX_EPON_AV0_RX_USE_MUX_SELECTED_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AV0_EN_CFG_SGBE_GBOX_EPON_AV0_RX_USE_BURST_EN_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AV0_EN_CFG_SGBE_GBOX_EPON_AV0_STROBE_EN_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AV0_EN_CFG_SGBE_GBOX_EPON_AV0_TX_EN_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AV0_EN_CFG_SGBE_GBOX_EPON_AV0_RX_EN_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_EPON_AV0_EN_REG = 
{
    "SGBE_ONU_EPON_AV0_EN",
#if RU_INCLUDE_DESC
    "SGBE_ONU_EPON_AV0_EN Register",
    "Enable for 802.3av gearbox",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV0_EN_REG_OFFSET,
    0,
    0,
    30,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    9,
    SGBE_ONU_SGBE_ONU_EPON_AV0_EN_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_EPON_AV0_CLK_CTL
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_EPON_AV0_CLK_CTL_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_EPON_AV0_CLK_CTL_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AV0_CLK_CTL_CFG_SGBE_GBOX_EPON_AV0_CKEN_MAC_CLK_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AV0_CLK_CTL_CFG_SGBE_GBOX_EPON_AV0_CKEN_RX_CLK1_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AV0_CLK_CTL_CFG_SGBE_GBOX_EPON_AV0_CKEN_TX_CLK1_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AV0_CLK_CTL_CFG_SGBE_GBOX_EPON_AV0_CLK644_SEL_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AV0_CLK_CTL_CFG_SGBE_GBOX_EPON_AV0_DIV4_RSTN_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_EPON_AV0_CLK_CTL_REG = 
{
    "SGBE_ONU_EPON_AV0_CLK_CTL",
#if RU_INCLUDE_DESC
    "SGBE_ONU_EPON_AV0_CLK_CTL Register",
    "Clock generation circuit control register for 802.3av gearbox",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV0_CLK_CTL_REG_OFFSET,
    0,
    0,
    31,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    6,
    SGBE_ONU_SGBE_ONU_EPON_AV0_CLK_CTL_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_EPON_AV0_RX_FIFO_CTL
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_EPON_AV0_RX_FIFO_CTL_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_EPON_AV0_RX_FIFO_CTL_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AV0_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AV0_TX2RX_LOOP_EN_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AV0_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AV0_VALID_WAIT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_EPON_AV0_RX_FIFO_CTL_REG = 
{
    "SGBE_ONU_EPON_AV0_RX_FIFO_CTL",
#if RU_INCLUDE_DESC
    "SGBE_ONU_EPON_AV0_RX_FIFO_CTL Register",
    "RX FIFO pointer offset control for 802.3av gearbox",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV0_RX_FIFO_CTL_REG_OFFSET,
    0,
    0,
    32,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    SGBE_ONU_SGBE_ONU_EPON_AV0_RX_FIFO_CTL_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_EPON_AV0_RX_FIFO_DELTA
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_EPON_AV0_RX_FIFO_DELTA_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_EPON_AV0_RX_FIFO_DELTA_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AV0_RX_FIFO_DELTA_SGBE_GBOX_EPON_AV0_RX_FIFO_PTR_DELTA_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_EPON_AV0_RX_FIFO_DELTA_REG = 
{
    "SGBE_ONU_EPON_AV0_RX_FIFO_DELTA",
#if RU_INCLUDE_DESC
    "SGBE_ONU_EPON_AV0_RX_FIFO_DELTA Register",
    "RX FIFO pointer delta from 802.3av gearbox",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV0_RX_FIFO_DELTA_REG_OFFSET,
    0,
    0,
    33,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    SGBE_ONU_SGBE_ONU_EPON_AV0_RX_FIFO_DELTA_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_EPON_AV0_TX_FIFO_CTL
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_EPON_AV0_TX_FIFO_CTL_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_EPON_AV0_TX_FIFO_CTL_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AV0_TX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AV0_TX_FIFO_OFF_LD_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AV0_TX_FIFO_CTL_RESERVED1_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AV0_TX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AV0_TX_FIFO_OFF_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_EPON_AV0_TX_FIFO_CTL_REG = 
{
    "SGBE_ONU_EPON_AV0_TX_FIFO_CTL",
#if RU_INCLUDE_DESC
    "SGBE_ONU_EPON_AV0_TX_FIFO_CTL Register",
    "TX FIFO pointer offset control for 802.3av gearbox",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV0_TX_FIFO_CTL_REG_OFFSET,
    0,
    0,
    34,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    4,
    SGBE_ONU_SGBE_ONU_EPON_AV0_TX_FIFO_CTL_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_EPON_AV0_TX_FIFO_DELTA
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_EPON_AV0_TX_FIFO_DELTA_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_EPON_AV0_TX_FIFO_DELTA_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AV0_TX_FIFO_DELTA_SGBE_GBOX_EPON_AV0_TX_FIFO_PTR_DELTA_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_EPON_AV0_TX_FIFO_DELTA_REG = 
{
    "SGBE_ONU_EPON_AV0_TX_FIFO_DELTA",
#if RU_INCLUDE_DESC
    "SGBE_ONU_EPON_AV0_TX_FIFO_DELTA Register",
    "TX FIFO pointer delta from 802.3av gearbox",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV0_TX_FIFO_DELTA_REG_OFFSET,
    0,
    0,
    35,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    SGBE_ONU_SGBE_ONU_EPON_AV0_TX_FIFO_DELTA_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_EPON_AV0_GBID_FORCE
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_EPON_AV0_GBID_FORCE_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_EPON_AV0_GBID_FORCE_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AV0_GBID_FORCE_CFG_SGBE_GBOX_EPON_AV0_GBID_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AV0_GBID_FORCE_CFG_SGBE_GBOX_EPON_AV0_GBID_EN_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_EPON_AV0_GBID_FORCE_REG = 
{
    "SGBE_ONU_EPON_AV0_GBID_FORCE",
#if RU_INCLUDE_DESC
    "SGBE_ONU_EPON_AV0_GBID_FORCE Register",
    "Overide SOA from MAC with GBID.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV0_GBID_FORCE_REG_OFFSET,
    0,
    0,
    36,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    SGBE_ONU_SGBE_ONU_EPON_AV0_GBID_FORCE_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_EPON_AV0_RX_WORDMODE
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_EPON_AV0_RX_WORDMODE_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_EPON_AV0_RX_WORDMODE_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AV0_RX_WORDMODE_CFG_SGBE_GBOX_EPON_AV0_RX_WORDMODE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_EPON_AV0_RX_WORDMODE_REG = 
{
    "SGBE_ONU_EPON_AV0_RX_WORDMODE",
#if RU_INCLUDE_DESC
    "SGBE_ONU_EPON_AV0_RX_WORDMODE Register",
    "Setting for wordmode. This sets the RX word width for SERDES",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV0_RX_WORDMODE_REG_OFFSET,
    0,
    0,
    37,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    SGBE_ONU_SGBE_ONU_EPON_AV0_RX_WORDMODE_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_EPON_AV0_RX_BE_WIN
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_EPON_AV0_RX_BE_WIN_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_EPON_AV0_RX_BE_WIN_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AV0_RX_BE_WIN_CFG_SGBE_GBOX_EPON_AV0_RX_BE_WIN_SIZ_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AV0_RX_BE_WIN_RESERVED1_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AV0_RX_BE_WIN_CFG_SGBE_GBOX_EPON_AV0_RX_BE_WIN_DEL_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_EPON_AV0_RX_BE_WIN_REG = 
{
    "SGBE_ONU_EPON_AV0_RX_BE_WIN",
#if RU_INCLUDE_DESC
    "SGBE_ONU_EPON_AV0_RX_BE_WIN Register",
    "Window function for gating BE to MAC.  This allows the BE to MAC to be"
    "gated."
    "No gating for BE associated with ranging.  The entire BE for ranging is"
    "passed"
    "If both values are 0's then window function is off.  The entire BE is"
    "passed"
    "If delay is non 0 and window size is 0 then window opens after dealy"
    "and on for rest of BE."
    "If is 0 and window size is non 0 then window opens immediately and on"
    "for size.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV0_RX_BE_WIN_REG_OFFSET,
    0,
    0,
    38,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    4,
    SGBE_ONU_SGBE_ONU_EPON_AV0_RX_BE_WIN_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_EPON_AV1_RST
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_EPON_AV1_RST_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_EPON_AV1_RST_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AV1_RST_CFG_SGBE_GBOX_EPON_AV1_RSTN_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_EPON_AV1_RST_REG = 
{
    "SGBE_ONU_EPON_AV1_RST",
#if RU_INCLUDE_DESC
    "SGBE_ONU_EPON_AV1_RST Register",
    "Async reset for 802.3av gearbox",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV1_RST_REG_OFFSET,
    0,
    0,
    39,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    SGBE_ONU_SGBE_ONU_EPON_AV1_RST_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_EPON_AV1_EN
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_EPON_AV1_EN_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_EPON_AV1_EN_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AV1_EN_CFG_SGBE_GBOX_EPON_AV1_RX_TDMR_RESTART_EN_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AV1_EN_RESERVED1_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AV1_EN_CFG_SGBE_GBOX_EPON_AV1_RX_MUX_SELECTED_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AV1_EN_CFG_SGBE_GBOX_EPON_AV1_RX_USE_MUX_SELECTED_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AV1_EN_CFG_SGBE_GBOX_EPON_AV1_RX_USE_BURST_EN_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AV1_EN_CFG_SGBE_GBOX_EPON_AV1_STROBE_EN_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AV1_EN_CFG_SGBE_GBOX_EPON_AV1_TX_EN_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AV1_EN_CFG_SGBE_GBOX_EPON_AV1_RX_EN_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_EPON_AV1_EN_REG = 
{
    "SGBE_ONU_EPON_AV1_EN",
#if RU_INCLUDE_DESC
    "SGBE_ONU_EPON_AV1_EN Register",
    "Enable for 802.3av gearbox",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV1_EN_REG_OFFSET,
    0,
    0,
    40,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    9,
    SGBE_ONU_SGBE_ONU_EPON_AV1_EN_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_EPON_AV1_CLK_CTL
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_EPON_AV1_CLK_CTL_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_EPON_AV1_CLK_CTL_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AV1_CLK_CTL_CFG_SGBE_GBOX_EPON_AV1_CKEN_MAC_CLK_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AV1_CLK_CTL_CFG_SGBE_GBOX_EPON_AV1_CKEN_RX_CLK1_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AV1_CLK_CTL_CFG_SGBE_GBOX_EPON_AV1_CKEN_TX_CLK1_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AV1_CLK_CTL_CFG_SGBE_GBOX_EPON_AV1_CLK644_SEL_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AV1_CLK_CTL_CFG_SGBE_GBOX_EPON_AV1_DIV4_RSTN_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_EPON_AV1_CLK_CTL_REG = 
{
    "SGBE_ONU_EPON_AV1_CLK_CTL",
#if RU_INCLUDE_DESC
    "SGBE_ONU_EPON_AV1_CLK_CTL Register",
    "Clock generation circuit control register for 802.3av gearbox",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV1_CLK_CTL_REG_OFFSET,
    0,
    0,
    41,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    6,
    SGBE_ONU_SGBE_ONU_EPON_AV1_CLK_CTL_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_EPON_AV1_RX_FIFO_CTL
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_EPON_AV1_RX_FIFO_CTL_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_EPON_AV1_RX_FIFO_CTL_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AV1_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AV1_TX2RX_LOOP_EN_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AV1_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AV1_VALID_WAIT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_EPON_AV1_RX_FIFO_CTL_REG = 
{
    "SGBE_ONU_EPON_AV1_RX_FIFO_CTL",
#if RU_INCLUDE_DESC
    "SGBE_ONU_EPON_AV1_RX_FIFO_CTL Register",
    "RX FIFO pointer offset control for 802.3av gearbox",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV1_RX_FIFO_CTL_REG_OFFSET,
    0,
    0,
    42,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    SGBE_ONU_SGBE_ONU_EPON_AV1_RX_FIFO_CTL_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_EPON_AV1_RX_FIFO_DELTA
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_EPON_AV1_RX_FIFO_DELTA_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_EPON_AV1_RX_FIFO_DELTA_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AV1_RX_FIFO_DELTA_SGBE_GBOX_EPON_AV1_RX_FIFO_PTR_DELTA_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_EPON_AV1_RX_FIFO_DELTA_REG = 
{
    "SGBE_ONU_EPON_AV1_RX_FIFO_DELTA",
#if RU_INCLUDE_DESC
    "SGBE_ONU_EPON_AV1_RX_FIFO_DELTA Register",
    "RX FIFO pointer delta from 802.3av gearbox",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV1_RX_FIFO_DELTA_REG_OFFSET,
    0,
    0,
    43,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    SGBE_ONU_SGBE_ONU_EPON_AV1_RX_FIFO_DELTA_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_EPON_AV1_TX_FIFO_CTL
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_EPON_AV1_TX_FIFO_CTL_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_EPON_AV1_TX_FIFO_CTL_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AV1_TX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AV1_TX_FIFO_OFF_LD_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AV1_TX_FIFO_CTL_RESERVED1_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AV1_TX_FIFO_CTL_CFG_SGBE_GBOX_EPON_AV1_TX_FIFO_OFF_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_EPON_AV1_TX_FIFO_CTL_REG = 
{
    "SGBE_ONU_EPON_AV1_TX_FIFO_CTL",
#if RU_INCLUDE_DESC
    "SGBE_ONU_EPON_AV1_TX_FIFO_CTL Register",
    "TX FIFO pointer offset control for 802.3av gearbox",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV1_TX_FIFO_CTL_REG_OFFSET,
    0,
    0,
    44,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    4,
    SGBE_ONU_SGBE_ONU_EPON_AV1_TX_FIFO_CTL_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_EPON_AV1_TX_FIFO_DELTA
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_EPON_AV1_TX_FIFO_DELTA_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_EPON_AV1_TX_FIFO_DELTA_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AV1_TX_FIFO_DELTA_SGBE_GBOX_EPON_AV1_TX_FIFO_PTR_DELTA_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_EPON_AV1_TX_FIFO_DELTA_REG = 
{
    "SGBE_ONU_EPON_AV1_TX_FIFO_DELTA",
#if RU_INCLUDE_DESC
    "SGBE_ONU_EPON_AV1_TX_FIFO_DELTA Register",
    "TX FIFO pointer delta from 802.3av gearbox",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV1_TX_FIFO_DELTA_REG_OFFSET,
    0,
    0,
    45,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    SGBE_ONU_SGBE_ONU_EPON_AV1_TX_FIFO_DELTA_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_EPON_AV1_GBID_FORCE
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_EPON_AV1_GBID_FORCE_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_EPON_AV1_GBID_FORCE_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AV1_GBID_FORCE_CFG_SGBE_GBOX_EPON_AV1_GBID_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AV1_GBID_FORCE_CFG_SGBE_GBOX_EPON_AV1_GBID_EN_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_EPON_AV1_GBID_FORCE_REG = 
{
    "SGBE_ONU_EPON_AV1_GBID_FORCE",
#if RU_INCLUDE_DESC
    "SGBE_ONU_EPON_AV1_GBID_FORCE Register",
    "Overide SOA from MAC with GBID.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV1_GBID_FORCE_REG_OFFSET,
    0,
    0,
    46,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    SGBE_ONU_SGBE_ONU_EPON_AV1_GBID_FORCE_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_EPON_AV1_RX_WORDMODE
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_EPON_AV1_RX_WORDMODE_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_EPON_AV1_RX_WORDMODE_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AV1_RX_WORDMODE_CFG_SGBE_GBOX_EPON_AV1_RX_WORDMODE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_EPON_AV1_RX_WORDMODE_REG = 
{
    "SGBE_ONU_EPON_AV1_RX_WORDMODE",
#if RU_INCLUDE_DESC
    "SGBE_ONU_EPON_AV1_RX_WORDMODE Register",
    "Setting for wordmode. This sets the RX word width for SERDES",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV1_RX_WORDMODE_REG_OFFSET,
    0,
    0,
    47,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    SGBE_ONU_SGBE_ONU_EPON_AV1_RX_WORDMODE_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_EPON_AV1_RX_BE_WIN
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_EPON_AV1_RX_BE_WIN_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_EPON_AV1_RX_BE_WIN_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AV1_RX_BE_WIN_CFG_SGBE_GBOX_EPON_AV1_RX_BE_WIN_SIZ_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AV1_RX_BE_WIN_RESERVED1_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_AV1_RX_BE_WIN_CFG_SGBE_GBOX_EPON_AV1_RX_BE_WIN_DEL_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_EPON_AV1_RX_BE_WIN_REG = 
{
    "SGBE_ONU_EPON_AV1_RX_BE_WIN",
#if RU_INCLUDE_DESC
    "SGBE_ONU_EPON_AV1_RX_BE_WIN Register",
    "Window function for gating BE to MAC.  This allows the BE to MAC to be"
    "gated."
    "No gating for BE associated with ranging.  The entire BE for ranging is"
    "passed"
    "If both values are 0's then window function is off.  The entire BE is"
    "passed"
    "If delay is non 0 and window size is 0 then window opens after dealy"
    "and on for rest of BE."
    "If is 0 and window size is non 0 then window opens immediately and on"
    "for size.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_AV1_RX_BE_WIN_REG_OFFSET,
    0,
    0,
    48,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    4,
    SGBE_ONU_SGBE_ONU_EPON_AV1_RX_BE_WIN_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_EPON_CA_RST
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_EPON_CA_RST_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_EPON_CA_RST_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_CA_RST_CFG_SGBE_GBOX_EPON_CA_RSTN_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_EPON_CA_RST_REG = 
{
    "SGBE_ONU_EPON_CA_RST",
#if RU_INCLUDE_DESC
    "SGBE_ONU_EPON_CA_RST Register",
    "Async reset for 802.3ca gearbox",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_RST_REG_OFFSET,
    0,
    0,
    49,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    SGBE_ONU_SGBE_ONU_EPON_CA_RST_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_EPON_CA_EN
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_EPON_CA_EN_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_EPON_CA_EN_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_CA_EN_CFG_SGBE_GBOX_EPON_CA_STROBE_EN_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_CA_EN_CFG_SGBE_GBOX_EPON_CA_TX_EN_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_CA_EN_CFG_SGBE_GBOX_EPON_CA_RX_EN_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_EPON_CA_EN_REG = 
{
    "SGBE_ONU_EPON_CA_EN",
#if RU_INCLUDE_DESC
    "SGBE_ONU_EPON_CA_EN Register",
    "Enable for 802.3ca gearbox",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_EN_REG_OFFSET,
    0,
    0,
    50,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    4,
    SGBE_ONU_SGBE_ONU_EPON_CA_EN_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_EPON_CA_CLK_CTL
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_EPON_CA_CLK_CTL_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_EPON_CA_CLK_CTL_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_CA_CLK_CTL_CFG_SGBE_GBOX_EPON_CA_CKEN_MAC_CLK_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_EPON_CA_CLK_CTL_REG = 
{
    "SGBE_ONU_EPON_CA_CLK_CTL",
#if RU_INCLUDE_DESC
    "SGBE_ONU_EPON_CA_CLK_CTL Register",
    "Clock generation circuit control register for 802.3ca gearbox",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_CLK_CTL_REG_OFFSET,
    0,
    0,
    51,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    SGBE_ONU_SGBE_ONU_EPON_CA_CLK_CTL_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX1_MASK_FIFO_OVERFLOW_EN_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX0_MASK_FIFO_OVERFLOW_EN_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX1_MASK_FIFO_WE_FOR_FLUSH_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX0_MASK_FIFO_WE_FOR_FLUSH_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX1_RATE_FORCE_VAL_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX1_RATE_FORCE_EN_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX0_RATE_FORCE_VAL_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX0_RATE_FORCE_EN_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_RESERVED1_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX1_MUX_SELECTED_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX1_USE_MUX_SELECTED_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX1_USE_BURST_EN_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_RESERVED2_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX0_MUX_SELECTED_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX0_USE_MUX_SELECTED_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX0_USE_BURST_EN_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX_FORCE_SELECT_VAL_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_RX_FORCE_SELECT_EN_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_TX2RX_LOOP_EN_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_VALID_WAIT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_REG = 
{
    "SGBE_ONU_EPON_CA_RX_FIFO_CTL",
#if RU_INCLUDE_DESC
    "SGBE_ONU_EPON_CA_RX_FIFO_CTL Register",
    "RX FIFO pointer offset control for 802.3ca gearbox",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_REG_OFFSET,
    0,
    0,
    52,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    21,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_EPON_CA_RX0_FIFO_DELTA
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_EPON_CA_RX0_FIFO_DELTA_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_EPON_CA_RX0_FIFO_DELTA_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_CA_RX0_FIFO_DELTA_SGBE_GBOX_EPON_CA_RX0_FIFO_PTR_DELTA_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_EPON_CA_RX0_FIFO_DELTA_REG = 
{
    "SGBE_ONU_EPON_CA_RX0_FIFO_DELTA",
#if RU_INCLUDE_DESC
    "SGBE_ONU_EPON_CA_RX0_FIFO_DELTA Register",
    "RX0 FIFO pointer delta from 802.3ca gearbox",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_RX0_FIFO_DELTA_REG_OFFSET,
    0,
    0,
    53,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX0_FIFO_DELTA_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_EPON_CA_RX1_FIFO_DELTA
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_EPON_CA_RX1_FIFO_DELTA_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_EPON_CA_RX1_FIFO_DELTA_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_CA_RX1_FIFO_DELTA_SGBE_GBOX_EPON_CA_RX1_FIFO_PTR_DELTA_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_EPON_CA_RX1_FIFO_DELTA_REG = 
{
    "SGBE_ONU_EPON_CA_RX1_FIFO_DELTA",
#if RU_INCLUDE_DESC
    "SGBE_ONU_EPON_CA_RX1_FIFO_DELTA Register",
    "RX1 FIFO pointer delta from 802.3ca gearbox",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_RX1_FIFO_DELTA_REG_OFFSET,
    0,
    0,
    54,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX1_FIFO_DELTA_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_EPON_CA_TX_FIFO_CTL
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_EPON_CA_TX_FIFO_CTL_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_EPON_CA_TX_FIFO_CTL_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_CA_TX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_TX_FIFO_FORCE_VLD_ON_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_CA_TX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_TX_FIFO_OFF_LD_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_CA_TX_FIFO_CTL_RESERVED1_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_CA_TX_FIFO_CTL_CFG_SGBE_GBOX_EPON_CA_TX_FIFO_OFF_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_EPON_CA_TX_FIFO_CTL_REG = 
{
    "SGBE_ONU_EPON_CA_TX_FIFO_CTL",
#if RU_INCLUDE_DESC
    "SGBE_ONU_EPON_CA_TX_FIFO_CTL Register",
    "TX FIFO pointer offset control for 802.3ca gearbox",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_TX_FIFO_CTL_REG_OFFSET,
    0,
    0,
    55,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    5,
    SGBE_ONU_SGBE_ONU_EPON_CA_TX_FIFO_CTL_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_EPON_CA_TX_FIFO_DELTA
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_EPON_CA_TX_FIFO_DELTA_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_EPON_CA_TX_FIFO_DELTA_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_CA_TX_FIFO_DELTA_SGBE_GBOX_EPON_CA_TX_FIFO_PTR_DELTA_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_EPON_CA_TX_FIFO_DELTA_REG = 
{
    "SGBE_ONU_EPON_CA_TX_FIFO_DELTA",
#if RU_INCLUDE_DESC
    "SGBE_ONU_EPON_CA_TX_FIFO_DELTA Register",
    "TX FIFO pointer delta from 802.3ca gearbox",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_TX_FIFO_DELTA_REG_OFFSET,
    0,
    0,
    56,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    SGBE_ONU_SGBE_ONU_EPON_CA_TX_FIFO_DELTA_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_EPON_CA_GBID_FORCE
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_EPON_CA_GBID_FORCE_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_EPON_CA_GBID_FORCE_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_CA_GBID_FORCE_CFG_SGBE_GBOX_EPON_CA_25G_GBID_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_CA_GBID_FORCE_CFG_SGBE_GBOX_EPON_CA_10G_GBID_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_CA_GBID_FORCE_RESERVED1_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_CA_GBID_FORCE_CFG_SGBE_GBOX_EPON_CA_GBID_FORCE_SEL_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_CA_GBID_FORCE_CFG_SGBE_GBOX_EPON_CA_GBID_FORCE_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_CA_GBID_FORCE_CFG_SGBE_GBOX_EPON_CA_GBID_EN_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_EPON_CA_GBID_FORCE_REG = 
{
    "SGBE_ONU_EPON_CA_GBID_FORCE",
#if RU_INCLUDE_DESC
    "SGBE_ONU_EPON_CA_GBID_FORCE Register",
    "Overide SOA from MAC with GBID.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_GBID_FORCE_REG_OFFSET,
    0,
    0,
    57,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    7,
    SGBE_ONU_SGBE_ONU_EPON_CA_GBID_FORCE_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_EPON_CA_RX_WORDMODE
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_EPON_CA_RX_WORDMODE_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_EPON_CA_RX_WORDMODE_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_CA_RX_WORDMODE_CFG_SGBE_GBOX_EPON_CA_RX_WORDMODE_FORCE_SEL_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_CA_RX_WORDMODE_CFG_SGBE_GBOX_EPON_CA_RX_WORDMODE_FORCE_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_CA_RX_WORDMODE_RESERVED1_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_CA_RX_WORDMODE_CFG_SGBE_GBOX_EPON_CA_25G_RX_WORDMODE_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_CA_RX_WORDMODE_RESERVED2_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_CA_RX_WORDMODE_CFG_SGBE_GBOX_EPON_CA_10G_RX_WORDMODE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_EPON_CA_RX_WORDMODE_REG = 
{
    "SGBE_ONU_EPON_CA_RX_WORDMODE",
#if RU_INCLUDE_DESC
    "SGBE_ONU_EPON_CA_RX_WORDMODE Register",
    "Setting for wordmode. This sets the RX word width for SERDES",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_WORDMODE_REG_OFFSET,
    0,
    0,
    58,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    7,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_WORDMODE_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_EPON_CA_RX0_BE_WIN
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_EPON_CA_RX0_BE_WIN_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_EPON_CA_RX0_BE_WIN_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_CA_RX0_BE_WIN_CFG_SGBE_GBOX_EPON_CA_RX0_BE_WIN_SIZ_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_CA_RX0_BE_WIN_RESERVED1_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_CA_RX0_BE_WIN_CFG_SGBE_GBOX_EPON_CA_RX0_BE_WIN_DEL_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_EPON_CA_RX0_BE_WIN_REG = 
{
    "SGBE_ONU_EPON_CA_RX0_BE_WIN",
#if RU_INCLUDE_DESC
    "SGBE_ONU_EPON_CA_RX0_BE_WIN Register",
    "Window function for gating BE to MAC.  This allows the BE to MAC to be"
    "gated."
    "No gating for BE associated with ranging.  The entire BE for ranging is"
    "passed"
    "If both values are 0's then window function is off.  The entire BE is"
    "passed"
    "If delay is non 0 and window size is 0 then window opens after dealy"
    "and on for rest of BE."
    "If is 0 and window size is non 0 then window opens immediately and on"
    "for size.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_RX0_BE_WIN_REG_OFFSET,
    0,
    0,
    59,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    4,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX0_BE_WIN_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_EPON_CA_RX1_BE_WIN
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_EPON_CA_RX1_BE_WIN_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_EPON_CA_RX1_BE_WIN_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_CA_RX1_BE_WIN_CFG_SGBE_GBOX_EPON_CA_RX1_BE_WIN_SIZ_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_CA_RX1_BE_WIN_RESERVED1_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_CA_RX1_BE_WIN_CFG_SGBE_GBOX_EPON_CA_RX1_BE_WIN_DEL_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_EPON_CA_RX1_BE_WIN_REG = 
{
    "SGBE_ONU_EPON_CA_RX1_BE_WIN",
#if RU_INCLUDE_DESC
    "SGBE_ONU_EPON_CA_RX1_BE_WIN Register",
    "Window function for gating BE to MAC.  This allows the BE to MAC to be"
    "gated."
    "No gating for BE associated with ranging.  The entire BE for ranging is"
    "passed"
    "If both values are 0's then window function is off.  The entire BE is"
    "passed"
    "If delay is non 0 and window size is 0 then window opens after dealy"
    "and on for rest of BE."
    "If is 0 and window size is non 0 then window opens immediately and on"
    "for size.",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_RX1_BE_WIN_REG_OFFSET,
    0,
    0,
    60,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    4,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX1_BE_WIN_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_EPON_CA_RX_RD_PTR_START
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_EPON_CA_RX_RD_PTR_START_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_EPON_CA_RX_RD_PTR_START_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_CA_RX_RD_PTR_START_CFG_SGBE_GBOX_EPON_CA_RD_PTR_START_25G_FIELD,
    &SGBE_ONU_SGBE_ONU_EPON_CA_RX_RD_PTR_START_CFG_SGBE_GBOX_EPON_CA_RD_PTR_START_10G_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_EPON_CA_RX_RD_PTR_START_REG = 
{
    "SGBE_ONU_EPON_CA_RX_RD_PTR_START",
#if RU_INCLUDE_DESC
    "SGBE_ONU_EPON_CA_RX_RD_PTR_START Register",
    "Added for B0"
    "Configuration for read pointer starts for when rate changes",
#endif
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_RD_PTR_START_REG_OFFSET,
    0,
    0,
    61,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    SGBE_ONU_SGBE_ONU_EPON_CA_RX_RD_PTR_START_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_IEEE_AE0_RST
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_IEEE_AE0_RST_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_IEEE_AE0_RST_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE0_RST_CFG_SGBE_GBOX_IEEE_AE0_RSTN_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_IEEE_AE0_RST_REG = 
{
    "SGBE_ONU_IEEE_AE0_RST",
#if RU_INCLUDE_DESC
    "SGBE_ONU_IEEE_AE0_RST Register",
    "Async reset for IEEE AE gearbox",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE0_RST_REG_OFFSET,
    0,
    0,
    62,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_RST_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_IEEE_AE0_EN
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_IEEE_AE0_EN_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_IEEE_AE0_EN_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE0_EN_CFG_SGBE_GBOX_IEEE_AE0_TX_OS_MODE_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE0_EN_CFG_SGBE_GBOX_IEEE_AE0_TX_16B40B_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE0_EN_CFG_SGBE_GBOX_IEEE_AE0_RX_MODE_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE0_EN_CFG_SGBE_GBOX_IEEE_AE0_TX2RX_LOOP_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE0_EN_CFG_SGBE_GBOX_IEEE_AE0_STROBE_EN_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE0_EN_CFG_SGBE_GBOX_IEEE_AE0_TX_EN_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE0_EN_CFG_SGBE_GBOX_IEEE_AE0_RX_EN_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_IEEE_AE0_EN_REG = 
{
    "SGBE_ONU_IEEE_AE0_EN",
#if RU_INCLUDE_DESC
    "SGBE_ONU_IEEE_AE0_EN Register",
    "Enable for IEEE AE gearbox",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE0_EN_REG_OFFSET,
    0,
    0,
    63,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    8,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_EN_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_IEEE_AE0_CLK_CTL
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_IEEE_AE0_CLK_CTL_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_IEEE_AE0_CLK_CTL_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE0_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE0_TX_CLK_DIV_SEL_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE0_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE0_RX_CLK_DIV_SEL_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE0_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE0_MAC_RX_CLK_SEL_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE0_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE0_CKEN_MAC_CLK_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_IEEE_AE0_CLK_CTL_REG = 
{
    "SGBE_ONU_IEEE_AE0_CLK_CTL",
#if RU_INCLUDE_DESC
    "SGBE_ONU_IEEE_AE0_CLK_CTL Register",
    "Clock generation circuit control register for IEEE AE gearbox",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE0_CLK_CTL_REG_OFFSET,
    0,
    0,
    64,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    5,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_CLK_CTL_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_CTL
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_CTL_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_CTL_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_RX_FIFO_RD_PTR_ADV_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_RX_FIFO_RD_PTR_RTD_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_RX_FIFO_WR_PTR_ADV_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_RX_FIFO_WR_PTR_RTD_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_RX_FIFO_WR_GEAR_ADV_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_RX_FIFO_WR_GEAR_RTD_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_RX_FIFO_OFF_LD_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_RX_FIFO_OFF_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_CTL_REG = 
{
    "SGBE_ONU_IEEE_AE0_RX_FIFO_CTL",
#if RU_INCLUDE_DESC
    "SGBE_ONU_IEEE_AE0_RX_FIFO_CTL Register",
    "RX FIFO pointer offset control for IEEE AE gearbox",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_CTL_REG_OFFSET,
    0,
    0,
    65,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    9,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_CTL_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_DELTA
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_DELTA_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_DELTA_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_DELTA_SGBE_GBOX_IEEE_AE0_RX_FIFO_PTR_DELTA_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_DELTA_REG = 
{
    "SGBE_ONU_IEEE_AE0_RX_FIFO_DELTA",
#if RU_INCLUDE_DESC
    "SGBE_ONU_IEEE_AE0_RX_FIFO_DELTA Register",
    "RX FIFO pointer delta from IEEE AE gearbox",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_DELTA_REG_OFFSET,
    0,
    0,
    66,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_DELTA_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_CTL
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_CTL_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_CTL_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_TX_FIFO_RD_PTR_ADV_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_TX_FIFO_RD_PTR_RTD_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_TX_FIFO_RD_GEAR_ADV_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_TX_FIFO_RD_GEAR_RTD_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_TX_FIFO_WR_PTR_ADV_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_TX_FIFO_WR_PTR_RTD_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_TX_FIFO_OFF_LD_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE0_TX_FIFO_OFF_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_CTL_REG = 
{
    "SGBE_ONU_IEEE_AE0_TX_FIFO_CTL",
#if RU_INCLUDE_DESC
    "SGBE_ONU_IEEE_AE0_TX_FIFO_CTL Register",
    "TX FIFO pointer offset control for IEEE AE gearbox",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_CTL_REG_OFFSET,
    0,
    0,
    67,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    9,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_CTL_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_DELTA
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_DELTA_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_DELTA_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_DELTA_SGBE_GBOX_IEEE_AE0_TX_FIFO_PTR_DELTA_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_DELTA_REG = 
{
    "SGBE_ONU_IEEE_AE0_TX_FIFO_DELTA",
#if RU_INCLUDE_DESC
    "SGBE_ONU_IEEE_AE0_TX_FIFO_DELTA Register",
    "TX FIFO pointer delta from IEEE AE gearbox",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_DELTA_REG_OFFSET,
    0,
    0,
    68,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_DELTA_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_IEEE_AE0_STROBE_REGS
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_IEEE_AE0_STROBE_REGS_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_IEEE_AE0_STROBE_REGS_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE0_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE0_ONU_ID_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE0_STROBE_REGS_RESERVED1_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE0_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE0_GBID_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE0_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE0_RATE_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE0_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE0_UNASSIGN_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE0_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE0_CDR_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE0_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE0_RSSI_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE0_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE0_STAT_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE0_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE0_RANGING_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE0_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE0_BURST_EN_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_IEEE_AE0_STROBE_REGS_REG = 
{
    "SGBE_ONU_IEEE_AE0_STROBE_REGS",
#if RU_INCLUDE_DESC
    "SGBE_ONU_IEEE_AE0_STROBE_REGS Register",
    "Overide values for MAC.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE0_STROBE_REGS_REG_OFFSET,
    0,
    0,
    69,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    11,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_STROBE_REGS_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_IEEE_AE0_WORDMODE
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_IEEE_AE0_WORDMODE_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_IEEE_AE0_WORDMODE_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE0_WORDMODE_CFG_SGBE_GBOX_IEEE_AE0_RX_WORDMODE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_IEEE_AE0_WORDMODE_REG = 
{
    "SGBE_ONU_IEEE_AE0_WORDMODE",
#if RU_INCLUDE_DESC
    "SGBE_ONU_IEEE_AE0_WORDMODE Register",
    "Setting for wordmode. This sets the RX word width for SERDES",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE0_WORDMODE_REG_OFFSET,
    0,
    0,
    70,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    SGBE_ONU_SGBE_ONU_IEEE_AE0_WORDMODE_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_IEEE_AE1_RST
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_IEEE_AE1_RST_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_IEEE_AE1_RST_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE1_RST_CFG_SGBE_GBOX_IEEE_AE1_RSTN_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_IEEE_AE1_RST_REG = 
{
    "SGBE_ONU_IEEE_AE1_RST",
#if RU_INCLUDE_DESC
    "SGBE_ONU_IEEE_AE1_RST Register",
    "Async reset for IEEE AE gearbox",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE1_RST_REG_OFFSET,
    0,
    0,
    71,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_RST_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_IEEE_AE1_EN
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_IEEE_AE1_EN_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_IEEE_AE1_EN_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE1_EN_CFG_SGBE_GBOX_IEEE_AE1_TX_OS_MODE_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE1_EN_CFG_SGBE_GBOX_IEEE_AE1_TX_16B40B_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE1_EN_CFG_SGBE_GBOX_IEEE_AE1_RX_MODE_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE1_EN_CFG_SGBE_GBOX_IEEE_AE1_TX2RX_LOOP_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE1_EN_CFG_SGBE_GBOX_IEEE_AE1_STROBE_EN_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE1_EN_CFG_SGBE_GBOX_IEEE_AE1_TX_EN_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE1_EN_CFG_SGBE_GBOX_IEEE_AE1_RX_EN_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_IEEE_AE1_EN_REG = 
{
    "SGBE_ONU_IEEE_AE1_EN",
#if RU_INCLUDE_DESC
    "SGBE_ONU_IEEE_AE1_EN Register",
    "Enable for IEEE AE gearbox",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE1_EN_REG_OFFSET,
    0,
    0,
    72,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    8,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_EN_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_IEEE_AE1_CLK_CTL
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_IEEE_AE1_CLK_CTL_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_IEEE_AE1_CLK_CTL_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE1_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE1_TX_CLK_DIV_SEL_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE1_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE1_RX_CLK_DIV_SEL_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE1_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE1_MAC_RX_CLK_SEL_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE1_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE1_CKEN_MAC_CLK_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_IEEE_AE1_CLK_CTL_REG = 
{
    "SGBE_ONU_IEEE_AE1_CLK_CTL",
#if RU_INCLUDE_DESC
    "SGBE_ONU_IEEE_AE1_CLK_CTL Register",
    "Clock generation circuit control register for IEEE AE gearbox",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE1_CLK_CTL_REG_OFFSET,
    0,
    0,
    73,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    5,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_CLK_CTL_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_CTL
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_CTL_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_CTL_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_RX_FIFO_RD_PTR_ADV_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_RX_FIFO_RD_PTR_RTD_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_RX_FIFO_WR_PTR_ADV_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_RX_FIFO_WR_PTR_RTD_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_RX_FIFO_WR_GEAR_ADV_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_RX_FIFO_WR_GEAR_RTD_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_RX_FIFO_OFF_LD_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_RX_FIFO_OFF_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_CTL_REG = 
{
    "SGBE_ONU_IEEE_AE1_RX_FIFO_CTL",
#if RU_INCLUDE_DESC
    "SGBE_ONU_IEEE_AE1_RX_FIFO_CTL Register",
    "RX FIFO pointer offset control for IEEE AE gearbox",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_CTL_REG_OFFSET,
    0,
    0,
    74,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    9,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_CTL_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_DELTA
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_DELTA_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_DELTA_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_DELTA_SGBE_GBOX_IEEE_AE1_RX_FIFO_PTR_DELTA_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_DELTA_REG = 
{
    "SGBE_ONU_IEEE_AE1_RX_FIFO_DELTA",
#if RU_INCLUDE_DESC
    "SGBE_ONU_IEEE_AE1_RX_FIFO_DELTA Register",
    "RX FIFO pointer delta from IEEE AE gearbox",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_DELTA_REG_OFFSET,
    0,
    0,
    75,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_DELTA_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_CTL
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_CTL_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_CTL_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_TX_FIFO_RD_PTR_ADV_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_TX_FIFO_RD_PTR_RTD_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_TX_FIFO_RD_GEAR_ADV_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_TX_FIFO_RD_GEAR_RTD_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_TX_FIFO_WR_PTR_ADV_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_TX_FIFO_WR_PTR_RTD_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_TX_FIFO_OFF_LD_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE1_TX_FIFO_OFF_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_CTL_REG = 
{
    "SGBE_ONU_IEEE_AE1_TX_FIFO_CTL",
#if RU_INCLUDE_DESC
    "SGBE_ONU_IEEE_AE1_TX_FIFO_CTL Register",
    "TX FIFO pointer offset control for IEEE AE gearbox",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_CTL_REG_OFFSET,
    0,
    0,
    76,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    9,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_CTL_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_DELTA
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_DELTA_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_DELTA_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_DELTA_SGBE_GBOX_IEEE_AE1_TX_FIFO_PTR_DELTA_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_DELTA_REG = 
{
    "SGBE_ONU_IEEE_AE1_TX_FIFO_DELTA",
#if RU_INCLUDE_DESC
    "SGBE_ONU_IEEE_AE1_TX_FIFO_DELTA Register",
    "TX FIFO pointer delta from IEEE AE gearbox",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_DELTA_REG_OFFSET,
    0,
    0,
    77,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_DELTA_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_IEEE_AE1_STROBE_REGS
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_IEEE_AE1_STROBE_REGS_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_IEEE_AE1_STROBE_REGS_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE1_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE1_ONU_ID_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE1_STROBE_REGS_RESERVED1_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE1_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE1_GBID_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE1_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE1_RATE_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE1_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE1_UNASSIGN_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE1_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE1_CDR_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE1_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE1_RSSI_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE1_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE1_STAT_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE1_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE1_RANGING_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE1_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE1_BURST_EN_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_IEEE_AE1_STROBE_REGS_REG = 
{
    "SGBE_ONU_IEEE_AE1_STROBE_REGS",
#if RU_INCLUDE_DESC
    "SGBE_ONU_IEEE_AE1_STROBE_REGS Register",
    "Overide values for MAC.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE1_STROBE_REGS_REG_OFFSET,
    0,
    0,
    78,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    11,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_STROBE_REGS_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_IEEE_AE1_WORDMODE
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_IEEE_AE1_WORDMODE_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_IEEE_AE1_WORDMODE_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE1_WORDMODE_CFG_SGBE_GBOX_IEEE_AE1_RX_WORDMODE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_IEEE_AE1_WORDMODE_REG = 
{
    "SGBE_ONU_IEEE_AE1_WORDMODE",
#if RU_INCLUDE_DESC
    "SGBE_ONU_IEEE_AE1_WORDMODE Register",
    "Setting for wordmode. This sets the RX word width for SERDES",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE1_WORDMODE_REG_OFFSET,
    0,
    0,
    79,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    SGBE_ONU_SGBE_ONU_IEEE_AE1_WORDMODE_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_IEEE_AE2_RST
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_IEEE_AE2_RST_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_IEEE_AE2_RST_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE2_RST_CFG_SGBE_GBOX_IEEE_AE2_RSTN_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_IEEE_AE2_RST_REG = 
{
    "SGBE_ONU_IEEE_AE2_RST",
#if RU_INCLUDE_DESC
    "SGBE_ONU_IEEE_AE2_RST Register",
    "Async reset for IEEE AE gearbox",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE2_RST_REG_OFFSET,
    0,
    0,
    80,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_RST_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_IEEE_AE2_EN
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_IEEE_AE2_EN_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_IEEE_AE2_EN_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE2_EN_CFG_SGBE_GBOX_IEEE_AE2_TX_OS_MODE_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE2_EN_CFG_SGBE_GBOX_IEEE_AE2_TX_16B40B_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE2_EN_CFG_SGBE_GBOX_IEEE_AE2_RX_MODE_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE2_EN_CFG_SGBE_GBOX_IEEE_AE2_TX2RX_LOOP_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE2_EN_CFG_SGBE_GBOX_IEEE_AE2_STROBE_EN_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE2_EN_CFG_SGBE_GBOX_IEEE_AE2_TX_EN_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE2_EN_CFG_SGBE_GBOX_IEEE_AE2_RX_EN_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_IEEE_AE2_EN_REG = 
{
    "SGBE_ONU_IEEE_AE2_EN",
#if RU_INCLUDE_DESC
    "SGBE_ONU_IEEE_AE2_EN Register",
    "Enable for IEEE AE gearbox",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE2_EN_REG_OFFSET,
    0,
    0,
    81,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    8,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_EN_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_IEEE_AE2_CLK_CTL
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_IEEE_AE2_CLK_CTL_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_IEEE_AE2_CLK_CTL_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE2_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE2_TX_CLK_DIV_SEL_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE2_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE2_RX_CLK_DIV_SEL_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE2_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE2_MAC_RX_CLK_SEL_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE2_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE2_CKEN_MAC_CLK_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_IEEE_AE2_CLK_CTL_REG = 
{
    "SGBE_ONU_IEEE_AE2_CLK_CTL",
#if RU_INCLUDE_DESC
    "SGBE_ONU_IEEE_AE2_CLK_CTL Register",
    "Clock generation circuit control register for IEEE AE gearbox",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE2_CLK_CTL_REG_OFFSET,
    0,
    0,
    82,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    5,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_CLK_CTL_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_CTL
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_CTL_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_CTL_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_RX_FIFO_RD_PTR_ADV_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_RX_FIFO_RD_PTR_RTD_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_RX_FIFO_WR_PTR_ADV_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_RX_FIFO_WR_PTR_RTD_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_RX_FIFO_WR_GEAR_ADV_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_RX_FIFO_WR_GEAR_RTD_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_RX_FIFO_OFF_LD_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_RX_FIFO_OFF_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_CTL_REG = 
{
    "SGBE_ONU_IEEE_AE2_RX_FIFO_CTL",
#if RU_INCLUDE_DESC
    "SGBE_ONU_IEEE_AE2_RX_FIFO_CTL Register",
    "RX FIFO pointer offset control for IEEE AE gearbox",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_CTL_REG_OFFSET,
    0,
    0,
    83,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    9,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_CTL_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_DELTA
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_DELTA_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_DELTA_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_DELTA_SGBE_GBOX_IEEE_AE2_RX_FIFO_PTR_DELTA_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_DELTA_REG = 
{
    "SGBE_ONU_IEEE_AE2_RX_FIFO_DELTA",
#if RU_INCLUDE_DESC
    "SGBE_ONU_IEEE_AE2_RX_FIFO_DELTA Register",
    "RX FIFO pointer delta from IEEE AE gearbox",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_DELTA_REG_OFFSET,
    0,
    0,
    84,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_DELTA_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_CTL
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_CTL_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_CTL_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_TX_FIFO_RD_PTR_ADV_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_TX_FIFO_RD_PTR_RTD_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_TX_FIFO_RD_GEAR_ADV_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_TX_FIFO_RD_GEAR_RTD_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_TX_FIFO_WR_PTR_ADV_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_TX_FIFO_WR_PTR_RTD_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_TX_FIFO_OFF_LD_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE2_TX_FIFO_OFF_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_CTL_REG = 
{
    "SGBE_ONU_IEEE_AE2_TX_FIFO_CTL",
#if RU_INCLUDE_DESC
    "SGBE_ONU_IEEE_AE2_TX_FIFO_CTL Register",
    "TX FIFO pointer offset control for IEEE AE gearbox",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_CTL_REG_OFFSET,
    0,
    0,
    85,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    9,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_CTL_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_DELTA
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_DELTA_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_DELTA_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_DELTA_SGBE_GBOX_IEEE_AE2_TX_FIFO_PTR_DELTA_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_DELTA_REG = 
{
    "SGBE_ONU_IEEE_AE2_TX_FIFO_DELTA",
#if RU_INCLUDE_DESC
    "SGBE_ONU_IEEE_AE2_TX_FIFO_DELTA Register",
    "TX FIFO pointer delta from IEEE AE gearbox",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_DELTA_REG_OFFSET,
    0,
    0,
    86,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_DELTA_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_IEEE_AE2_STROBE_REGS
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_IEEE_AE2_STROBE_REGS_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_IEEE_AE2_STROBE_REGS_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE2_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE2_ONU_ID_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE2_STROBE_REGS_RESERVED1_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE2_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE2_GBID_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE2_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE2_RATE_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE2_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE2_UNASSIGN_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE2_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE2_CDR_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE2_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE2_RSSI_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE2_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE2_STAT_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE2_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE2_RANGING_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE2_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE2_BURST_EN_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_IEEE_AE2_STROBE_REGS_REG = 
{
    "SGBE_ONU_IEEE_AE2_STROBE_REGS",
#if RU_INCLUDE_DESC
    "SGBE_ONU_IEEE_AE2_STROBE_REGS Register",
    "Overide values for MAC.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE2_STROBE_REGS_REG_OFFSET,
    0,
    0,
    87,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    11,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_STROBE_REGS_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_IEEE_AE2_WORDMODE
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_IEEE_AE2_WORDMODE_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_IEEE_AE2_WORDMODE_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE2_WORDMODE_CFG_SGBE_GBOX_IEEE_AE2_RX_WORDMODE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_IEEE_AE2_WORDMODE_REG = 
{
    "SGBE_ONU_IEEE_AE2_WORDMODE",
#if RU_INCLUDE_DESC
    "SGBE_ONU_IEEE_AE2_WORDMODE Register",
    "Setting for wordmode. This sets the RX word width for SERDES",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE2_WORDMODE_REG_OFFSET,
    0,
    0,
    88,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    SGBE_ONU_SGBE_ONU_IEEE_AE2_WORDMODE_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_IEEE_AE3_RST
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_IEEE_AE3_RST_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_IEEE_AE3_RST_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE3_RST_CFG_SGBE_GBOX_IEEE_AE3_RSTN_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_IEEE_AE3_RST_REG = 
{
    "SGBE_ONU_IEEE_AE3_RST",
#if RU_INCLUDE_DESC
    "SGBE_ONU_IEEE_AE3_RST Register",
    "Async reset for IEEE AE gearbox",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE3_RST_REG_OFFSET,
    0,
    0,
    89,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_RST_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_IEEE_AE3_EN
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_IEEE_AE3_EN_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_IEEE_AE3_EN_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE3_EN_CFG_SGBE_GBOX_IEEE_AE3_TX_OS_MODE_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE3_EN_CFG_SGBE_GBOX_IEEE_AE3_TX_16B40B_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE3_EN_CFG_SGBE_GBOX_IEEE_AE3_RX_MODE_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE3_EN_CFG_SGBE_GBOX_IEEE_AE3_TX2RX_LOOP_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE3_EN_CFG_SGBE_GBOX_IEEE_AE3_STROBE_EN_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE3_EN_CFG_SGBE_GBOX_IEEE_AE3_TX_EN_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE3_EN_CFG_SGBE_GBOX_IEEE_AE3_RX_EN_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_IEEE_AE3_EN_REG = 
{
    "SGBE_ONU_IEEE_AE3_EN",
#if RU_INCLUDE_DESC
    "SGBE_ONU_IEEE_AE3_EN Register",
    "Enable for IEEE AE gearbox",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE3_EN_REG_OFFSET,
    0,
    0,
    90,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    8,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_EN_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_IEEE_AE3_CLK_CTL
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_IEEE_AE3_CLK_CTL_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_IEEE_AE3_CLK_CTL_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE3_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE3_TX_CLK_DIV_SEL_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE3_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE3_RX_CLK_DIV_SEL_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE3_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE3_MAC_RX_CLK_SEL_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE3_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE3_CKEN_MAC_CLK_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_IEEE_AE3_CLK_CTL_REG = 
{
    "SGBE_ONU_IEEE_AE3_CLK_CTL",
#if RU_INCLUDE_DESC
    "SGBE_ONU_IEEE_AE3_CLK_CTL Register",
    "Clock generation circuit control register for IEEE AE gearbox",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE3_CLK_CTL_REG_OFFSET,
    0,
    0,
    91,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    5,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_CLK_CTL_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_CTL
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_CTL_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_CTL_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_RX_FIFO_RD_PTR_ADV_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_RX_FIFO_RD_PTR_RTD_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_RX_FIFO_WR_PTR_ADV_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_RX_FIFO_WR_PTR_RTD_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_RX_FIFO_WR_GEAR_ADV_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_RX_FIFO_WR_GEAR_RTD_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_RX_FIFO_OFF_LD_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_RX_FIFO_OFF_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_CTL_REG = 
{
    "SGBE_ONU_IEEE_AE3_RX_FIFO_CTL",
#if RU_INCLUDE_DESC
    "SGBE_ONU_IEEE_AE3_RX_FIFO_CTL Register",
    "RX FIFO pointer offset control for IEEE AE gearbox",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_CTL_REG_OFFSET,
    0,
    0,
    92,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    9,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_CTL_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_DELTA
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_DELTA_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_DELTA_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_DELTA_SGBE_GBOX_IEEE_AE3_RX_FIFO_PTR_DELTA_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_DELTA_REG = 
{
    "SGBE_ONU_IEEE_AE3_RX_FIFO_DELTA",
#if RU_INCLUDE_DESC
    "SGBE_ONU_IEEE_AE3_RX_FIFO_DELTA Register",
    "RX FIFO pointer delta from IEEE AE gearbox",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_DELTA_REG_OFFSET,
    0,
    0,
    93,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_DELTA_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_CTL
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_CTL_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_CTL_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_TX_FIFO_RD_PTR_ADV_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_TX_FIFO_RD_PTR_RTD_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_TX_FIFO_RD_GEAR_ADV_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_TX_FIFO_RD_GEAR_RTD_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_TX_FIFO_WR_PTR_ADV_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_TX_FIFO_WR_PTR_RTD_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_TX_FIFO_OFF_LD_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_CTL_CFG_SGBE_GBOX_IEEE_AE3_TX_FIFO_OFF_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_CTL_REG = 
{
    "SGBE_ONU_IEEE_AE3_TX_FIFO_CTL",
#if RU_INCLUDE_DESC
    "SGBE_ONU_IEEE_AE3_TX_FIFO_CTL Register",
    "TX FIFO pointer offset control for IEEE AE gearbox",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_CTL_REG_OFFSET,
    0,
    0,
    94,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    9,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_CTL_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_DELTA
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_DELTA_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_DELTA_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_DELTA_SGBE_GBOX_IEEE_AE3_TX_FIFO_PTR_DELTA_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_DELTA_REG = 
{
    "SGBE_ONU_IEEE_AE3_TX_FIFO_DELTA",
#if RU_INCLUDE_DESC
    "SGBE_ONU_IEEE_AE3_TX_FIFO_DELTA Register",
    "TX FIFO pointer delta from IEEE AE gearbox",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_DELTA_REG_OFFSET,
    0,
    0,
    95,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_DELTA_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_IEEE_AE3_STROBE_REGS
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_IEEE_AE3_STROBE_REGS_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_IEEE_AE3_STROBE_REGS_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE3_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE3_ONU_ID_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE3_STROBE_REGS_RESERVED1_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE3_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE3_GBID_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE3_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE3_RATE_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE3_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE3_UNASSIGN_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE3_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE3_CDR_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE3_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE3_RSSI_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE3_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE3_STAT_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE3_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE3_RANGING_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE3_STROBE_REGS_CFG_SGBE_GBOX_IEEE_AE3_BURST_EN_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_IEEE_AE3_STROBE_REGS_REG = 
{
    "SGBE_ONU_IEEE_AE3_STROBE_REGS",
#if RU_INCLUDE_DESC
    "SGBE_ONU_IEEE_AE3_STROBE_REGS Register",
    "Overide values for MAC.",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE3_STROBE_REGS_REG_OFFSET,
    0,
    0,
    96,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    11,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_STROBE_REGS_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_IEEE_AE3_WORDMODE
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_IEEE_AE3_WORDMODE_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_IEEE_AE3_WORDMODE_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE3_WORDMODE_CFG_SGBE_GBOX_IEEE_AE3_RX_WORDMODE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_IEEE_AE3_WORDMODE_REG = 
{
    "SGBE_ONU_IEEE_AE3_WORDMODE",
#if RU_INCLUDE_DESC
    "SGBE_ONU_IEEE_AE3_WORDMODE Register",
    "Setting for wordmode. This sets the RX word width for SERDES",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE3_WORDMODE_REG_OFFSET,
    0,
    0,
    97,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    SGBE_ONU_SGBE_ONU_IEEE_AE3_WORDMODE_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: SGBE_ONU_SGBE_ONU_IEEE_AE_TX_TSC_CLK_CTL
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *SGBE_ONU_SGBE_ONU_IEEE_AE_TX_TSC_CLK_CTL_FIELDS[] =
{
    &SGBE_ONU_SGBE_ONU_IEEE_AE_TX_TSC_CLK_CTL_RESERVED0_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE_TX_TSC_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE_TX_TSC_CLK_SEL_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE_TX_TSC_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE_TX_TSC_CLK_EN_FIELD,
    &SGBE_ONU_SGBE_ONU_IEEE_AE_TX_TSC_CLK_CTL_CFG_SGBE_GBOX_IEEE_AE_TX_TSC_CLK_RSTN_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec SGBE_ONU_SGBE_ONU_IEEE_AE_TX_TSC_CLK_CTL_REG = 
{
    "SGBE_ONU_IEEE_AE_TX_TSC_CLK_CTL",
#if RU_INCLUDE_DESC
    "SGBE_ONU_IEEE_AE_TX_TSC_CLK_CTL Register",
    "Control for TSC clock for AE",
#endif
    SGBE_ONU_SGBE_ONU_IEEE_AE_TX_TSC_CLK_CTL_REG_OFFSET,
    0,
    0,
    98,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    4,
    SGBE_ONU_SGBE_ONU_IEEE_AE_TX_TSC_CLK_CTL_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Block: SGBE_ONU
 ******************************************************************************/
static const ru_reg_rec *SGBE_ONU_REGS[] =
{
    &SGBE_ONU_SGBE_ONU_SPARE_REG,
    &SGBE_ONU_SGBE_ONU_SUB_RSTN_REG,
    &SGBE_ONU_SGBE_ONU_SW_INT_EN_REG,
    &SGBE_ONU_SGBE_ONU_INT_REG,
    &SGBE_ONU_SGBE_ONU_INT_EN_REG,
    &SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_REG,
    &SGBE_ONU_SGBE_ONU_GBOX_EPON_INT_EN_REG,
    &SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_REG,
    &SGBE_ONU_SGBE_ONU_GBOX_IEEE_INT_EN_REG,
    &SGBE_ONU_SGBE_ONU_EPON_AH0_RST_REG,
    &SGBE_ONU_SGBE_ONU_EPON_AH0_EN_REG,
    &SGBE_ONU_SGBE_ONU_EPON_AH0_CLK_CTL_REG,
    &SGBE_ONU_SGBE_ONU_EPON_AH0_RX_FIFO_CTL_REG,
    &SGBE_ONU_SGBE_ONU_EPON_AH0_RX_FIFO_DELTA_REG,
    &SGBE_ONU_SGBE_ONU_EPON_AH0_TX_FIFO_CTL_REG,
    &SGBE_ONU_SGBE_ONU_EPON_AH0_TX_FIFO_DELTA_REG,
    &SGBE_ONU_SGBE_ONU_EPON_AH0_GBID_FORCE_REG,
    &SGBE_ONU_SGBE_ONU_EPON_AH0_WORDMODE_REG,
    &SGBE_ONU_SGBE_ONU_EPON_AH0_RX_BE_WIN_REG,
    &SGBE_ONU_SGBE_ONU_EPON_AH1_RST_REG,
    &SGBE_ONU_SGBE_ONU_EPON_AH1_EN_REG,
    &SGBE_ONU_SGBE_ONU_EPON_AH1_CLK_CTL_REG,
    &SGBE_ONU_SGBE_ONU_EPON_AH1_RX_FIFO_CTL_REG,
    &SGBE_ONU_SGBE_ONU_EPON_AH1_RX_FIFO_DELTA_REG,
    &SGBE_ONU_SGBE_ONU_EPON_AH1_TX_FIFO_CTL_REG,
    &SGBE_ONU_SGBE_ONU_EPON_AH1_TX_FIFO_DELTA_REG,
    &SGBE_ONU_SGBE_ONU_EPON_AH1_GBID_FORCE_REG,
    &SGBE_ONU_SGBE_ONU_EPON_AH1_WORDMODE_REG,
    &SGBE_ONU_SGBE_ONU_EPON_AH1_RX_BE_WIN_REG,
    &SGBE_ONU_SGBE_ONU_EPON_AV0_RST_REG,
    &SGBE_ONU_SGBE_ONU_EPON_AV0_EN_REG,
    &SGBE_ONU_SGBE_ONU_EPON_AV0_CLK_CTL_REG,
    &SGBE_ONU_SGBE_ONU_EPON_AV0_RX_FIFO_CTL_REG,
    &SGBE_ONU_SGBE_ONU_EPON_AV0_RX_FIFO_DELTA_REG,
    &SGBE_ONU_SGBE_ONU_EPON_AV0_TX_FIFO_CTL_REG,
    &SGBE_ONU_SGBE_ONU_EPON_AV0_TX_FIFO_DELTA_REG,
    &SGBE_ONU_SGBE_ONU_EPON_AV0_GBID_FORCE_REG,
    &SGBE_ONU_SGBE_ONU_EPON_AV0_RX_WORDMODE_REG,
    &SGBE_ONU_SGBE_ONU_EPON_AV0_RX_BE_WIN_REG,
    &SGBE_ONU_SGBE_ONU_EPON_AV1_RST_REG,
    &SGBE_ONU_SGBE_ONU_EPON_AV1_EN_REG,
    &SGBE_ONU_SGBE_ONU_EPON_AV1_CLK_CTL_REG,
    &SGBE_ONU_SGBE_ONU_EPON_AV1_RX_FIFO_CTL_REG,
    &SGBE_ONU_SGBE_ONU_EPON_AV1_RX_FIFO_DELTA_REG,
    &SGBE_ONU_SGBE_ONU_EPON_AV1_TX_FIFO_CTL_REG,
    &SGBE_ONU_SGBE_ONU_EPON_AV1_TX_FIFO_DELTA_REG,
    &SGBE_ONU_SGBE_ONU_EPON_AV1_GBID_FORCE_REG,
    &SGBE_ONU_SGBE_ONU_EPON_AV1_RX_WORDMODE_REG,
    &SGBE_ONU_SGBE_ONU_EPON_AV1_RX_BE_WIN_REG,
    &SGBE_ONU_SGBE_ONU_EPON_CA_RST_REG,
    &SGBE_ONU_SGBE_ONU_EPON_CA_EN_REG,
    &SGBE_ONU_SGBE_ONU_EPON_CA_CLK_CTL_REG,
    &SGBE_ONU_SGBE_ONU_EPON_CA_RX_FIFO_CTL_REG,
    &SGBE_ONU_SGBE_ONU_EPON_CA_RX0_FIFO_DELTA_REG,
    &SGBE_ONU_SGBE_ONU_EPON_CA_RX1_FIFO_DELTA_REG,
    &SGBE_ONU_SGBE_ONU_EPON_CA_TX_FIFO_CTL_REG,
    &SGBE_ONU_SGBE_ONU_EPON_CA_TX_FIFO_DELTA_REG,
    &SGBE_ONU_SGBE_ONU_EPON_CA_GBID_FORCE_REG,
    &SGBE_ONU_SGBE_ONU_EPON_CA_RX_WORDMODE_REG,
    &SGBE_ONU_SGBE_ONU_EPON_CA_RX0_BE_WIN_REG,
    &SGBE_ONU_SGBE_ONU_EPON_CA_RX1_BE_WIN_REG,
    &SGBE_ONU_SGBE_ONU_EPON_CA_RX_RD_PTR_START_REG,
    &SGBE_ONU_SGBE_ONU_IEEE_AE0_RST_REG,
    &SGBE_ONU_SGBE_ONU_IEEE_AE0_EN_REG,
    &SGBE_ONU_SGBE_ONU_IEEE_AE0_CLK_CTL_REG,
    &SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_CTL_REG,
    &SGBE_ONU_SGBE_ONU_IEEE_AE0_RX_FIFO_DELTA_REG,
    &SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_CTL_REG,
    &SGBE_ONU_SGBE_ONU_IEEE_AE0_TX_FIFO_DELTA_REG,
    &SGBE_ONU_SGBE_ONU_IEEE_AE0_STROBE_REGS_REG,
    &SGBE_ONU_SGBE_ONU_IEEE_AE0_WORDMODE_REG,
    &SGBE_ONU_SGBE_ONU_IEEE_AE1_RST_REG,
    &SGBE_ONU_SGBE_ONU_IEEE_AE1_EN_REG,
    &SGBE_ONU_SGBE_ONU_IEEE_AE1_CLK_CTL_REG,
    &SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_CTL_REG,
    &SGBE_ONU_SGBE_ONU_IEEE_AE1_RX_FIFO_DELTA_REG,
    &SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_CTL_REG,
    &SGBE_ONU_SGBE_ONU_IEEE_AE1_TX_FIFO_DELTA_REG,
    &SGBE_ONU_SGBE_ONU_IEEE_AE1_STROBE_REGS_REG,
    &SGBE_ONU_SGBE_ONU_IEEE_AE1_WORDMODE_REG,
    &SGBE_ONU_SGBE_ONU_IEEE_AE2_RST_REG,
    &SGBE_ONU_SGBE_ONU_IEEE_AE2_EN_REG,
    &SGBE_ONU_SGBE_ONU_IEEE_AE2_CLK_CTL_REG,
    &SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_CTL_REG,
    &SGBE_ONU_SGBE_ONU_IEEE_AE2_RX_FIFO_DELTA_REG,
    &SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_CTL_REG,
    &SGBE_ONU_SGBE_ONU_IEEE_AE2_TX_FIFO_DELTA_REG,
    &SGBE_ONU_SGBE_ONU_IEEE_AE2_STROBE_REGS_REG,
    &SGBE_ONU_SGBE_ONU_IEEE_AE2_WORDMODE_REG,
    &SGBE_ONU_SGBE_ONU_IEEE_AE3_RST_REG,
    &SGBE_ONU_SGBE_ONU_IEEE_AE3_EN_REG,
    &SGBE_ONU_SGBE_ONU_IEEE_AE3_CLK_CTL_REG,
    &SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_CTL_REG,
    &SGBE_ONU_SGBE_ONU_IEEE_AE3_RX_FIFO_DELTA_REG,
    &SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_CTL_REG,
    &SGBE_ONU_SGBE_ONU_IEEE_AE3_TX_FIFO_DELTA_REG,
    &SGBE_ONU_SGBE_ONU_IEEE_AE3_STROBE_REGS_REG,
    &SGBE_ONU_SGBE_ONU_IEEE_AE3_WORDMODE_REG,
    &SGBE_ONU_SGBE_ONU_IEEE_AE_TX_TSC_CLK_CTL_REG,
};

static unsigned long SGBE_ONU_ADDRS[] =
{
    0x80250000,
};

const ru_block_rec SGBE_ONU_BLOCK = 
{
    "SGBE_ONU",
    SGBE_ONU_ADDRS,
    1,
    99,
    SGBE_ONU_REGS
};

/* End of file SGBE_ONU.c */
