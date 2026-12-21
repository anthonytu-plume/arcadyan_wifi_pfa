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
 * Field: WAN_MPRS0_XXV_MPRS_CONTROL_CFGENCRC8BITFLIP
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_MPRS_CONTROL_CFGENCRC8BITFLIP_FIELD =
{
    "CFGENCRC8BITFLIP",
#if RU_INCLUDE_DESC
    "",
    "Enable CRC8 bit flip.",
#endif
    WAN_MPRS0_XXV_MPRS_CONTROL_CFGENCRC8BITFLIP_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_MPRS_CONTROL_CFGENCRC8BITFLIP_FIELD_WIDTH,
    WAN_MPRS0_XXV_MPRS_CONTROL_CFGENCRC8BITFLIP_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_MPRS_CONTROL_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_MPRS_CONTROL_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_MPRS0_XXV_MPRS_CONTROL_RESERVED0_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_MPRS_CONTROL_RESERVED0_FIELD_WIDTH,
    WAN_MPRS0_XXV_MPRS_CONTROL_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_MPRS_CONTROL_CFG_EN_MPRS_LPBK_ONU
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_MPRS_CONTROL_CFG_EN_MPRS_LPBK_ONU_FIELD =
{
    "CFG_EN_MPRS_LPBK_ONU",
#if RU_INCLUDE_DESC
    "",
    "Enable MPRS loopback for MPRS ONU.",
#endif
    WAN_MPRS0_XXV_MPRS_CONTROL_CFG_EN_MPRS_LPBK_ONU_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_MPRS_CONTROL_CFG_EN_MPRS_LPBK_ONU_FIELD_WIDTH,
    WAN_MPRS0_XXV_MPRS_CONTROL_CFG_EN_MPRS_LPBK_ONU_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_MPRS_CONTROL_CFG_EN_FEC_ONU
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_MPRS_CONTROL_CFG_EN_FEC_ONU_FIELD =
{
    "CFG_EN_FEC_ONU",
#if RU_INCLUDE_DESC
    "",
    "Enable FEC for MPRS ONU.",
#endif
    WAN_MPRS0_XXV_MPRS_CONTROL_CFG_EN_FEC_ONU_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_MPRS_CONTROL_CFG_EN_FEC_ONU_FIELD_WIDTH,
    WAN_MPRS0_XXV_MPRS_CONTROL_CFG_EN_FEC_ONU_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_MPRS_CONTROL_RESERVED1
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_MPRS_CONTROL_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_MPRS0_XXV_MPRS_CONTROL_RESERVED1_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_MPRS_CONTROL_RESERVED1_FIELD_WIDTH,
    WAN_MPRS0_XXV_MPRS_CONTROL_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_MPRS_CONTROL_CFG_EN_P2P
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_MPRS_CONTROL_CFG_EN_P2P_FIELD =
{
    "CFG_EN_P2P",
#if RU_INCLUDE_DESC
    "",
    "Enable P2P for MPRS OLT/ONU.",
#endif
    WAN_MPRS0_XXV_MPRS_CONTROL_CFG_EN_P2P_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_MPRS_CONTROL_CFG_EN_P2P_FIELD_WIDTH,
    WAN_MPRS0_XXV_MPRS_CONTROL_CFG_EN_P2P_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_MPRS_CONTROL_RESERVED2
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_MPRS_CONTROL_RESERVED2_FIELD =
{
    "RESERVED2",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_MPRS0_XXV_MPRS_CONTROL_RESERVED2_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_MPRS_CONTROL_RESERVED2_FIELD_WIDTH,
    WAN_MPRS0_XXV_MPRS_CONTROL_RESERVED2_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_MPRS_CONTROL_CFG_EN_MPRS_LPBK_0
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_MPRS_CONTROL_CFG_EN_MPRS_LPBK_0_FIELD =
{
    "CFG_EN_MPRS_LPBK_0",
#if RU_INCLUDE_DESC
    "",
    "Enable MPRS loopback for MPRS OLT.",
#endif
    WAN_MPRS0_XXV_MPRS_CONTROL_CFG_EN_MPRS_LPBK_0_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_MPRS_CONTROL_CFG_EN_MPRS_LPBK_0_FIELD_WIDTH,
    WAN_MPRS0_XXV_MPRS_CONTROL_CFG_EN_MPRS_LPBK_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_MPRS_CONTROL_CFG_EN_FEC_0
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_MPRS_CONTROL_CFG_EN_FEC_0_FIELD =
{
    "CFG_EN_FEC_0",
#if RU_INCLUDE_DESC
    "",
    "Enable FEC for MPRS OLT.",
#endif
    WAN_MPRS0_XXV_MPRS_CONTROL_CFG_EN_FEC_0_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_MPRS_CONTROL_CFG_EN_FEC_0_FIELD_WIDTH,
    WAN_MPRS0_XXV_MPRS_CONTROL_CFG_EN_FEC_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_MPRS_CONTROL_XXV_NOT_READY
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_MPRS_CONTROL_XXV_NOT_READY_FIELD =
{
    "XXV_NOT_READY",
#if RU_INCLUDE_DESC
    "",
    "MPRS is not ready due to RAM init : 1 - Not ready; 0 - Ready for"
    "operation.  All RAMs are initialized to 0's.",
#endif
    WAN_MPRS0_XXV_MPRS_CONTROL_XXV_NOT_READY_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_MPRS_CONTROL_XXV_NOT_READY_FIELD_WIDTH,
    WAN_MPRS0_XXV_MPRS_CONTROL_XXV_NOT_READY_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_MPRS_CONTROL_XXV_MPRS_RAM_RST_N
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_MPRS_CONTROL_XXV_MPRS_RAM_RST_N_FIELD =
{
    "XXV_MPRS_RAM_RST_N",
#if RU_INCLUDE_DESC
    "",
    "RAM reset.  Initialization starts upon deassertion. Bit"
    "xxv_not_ready is to be polled for completion.",
#endif
    WAN_MPRS0_XXV_MPRS_CONTROL_XXV_MPRS_RAM_RST_N_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_MPRS_CONTROL_XXV_MPRS_RAM_RST_N_FIELD_WIDTH,
    WAN_MPRS0_XXV_MPRS_CONTROL_XXV_MPRS_RAM_RST_N_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_MPRS_CONTROL_XXV_MPRS_RX_RST_N_ONU
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_MPRS_CONTROL_XXV_MPRS_RX_RST_N_ONU_FIELD =
{
    "XXV_MPRS_RX_RST_N_ONU",
#if RU_INCLUDE_DESC
    "",
    "Reset control for ONU MPRS-RX : 0 - Reset; 1 - Normal.",
#endif
    WAN_MPRS0_XXV_MPRS_CONTROL_XXV_MPRS_RX_RST_N_ONU_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_MPRS_CONTROL_XXV_MPRS_RX_RST_N_ONU_FIELD_WIDTH,
    WAN_MPRS0_XXV_MPRS_CONTROL_XXV_MPRS_RX_RST_N_ONU_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_MPRS_CONTROL_XXV_MPRS_TX_RST_N_ONU
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_MPRS_CONTROL_XXV_MPRS_TX_RST_N_ONU_FIELD =
{
    "XXV_MPRS_TX_RST_N_ONU",
#if RU_INCLUDE_DESC
    "",
    "Reset control for ONU MPRS-TX : 0 - Reset; 1 - Normal.",
#endif
    WAN_MPRS0_XXV_MPRS_CONTROL_XXV_MPRS_TX_RST_N_ONU_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_MPRS_CONTROL_XXV_MPRS_TX_RST_N_ONU_FIELD_WIDTH,
    WAN_MPRS0_XXV_MPRS_CONTROL_XXV_MPRS_TX_RST_N_ONU_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_MPRS_CONTROL_RESERVED3
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_MPRS_CONTROL_RESERVED3_FIELD =
{
    "RESERVED3",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_MPRS0_XXV_MPRS_CONTROL_RESERVED3_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_MPRS_CONTROL_RESERVED3_FIELD_WIDTH,
    WAN_MPRS0_XXV_MPRS_CONTROL_RESERVED3_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_MPRS_CONTROL_XXV_MPRS_RX_RST_N_0
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_MPRS_CONTROL_XXV_MPRS_RX_RST_N_0_FIELD =
{
    "XXV_MPRS_RX_RST_N_0",
#if RU_INCLUDE_DESC
    "",
    "Reset control for MPRS-RX 0 : 0 - Reset; 1 - Normal.",
#endif
    WAN_MPRS0_XXV_MPRS_CONTROL_XXV_MPRS_RX_RST_N_0_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_MPRS_CONTROL_XXV_MPRS_RX_RST_N_0_FIELD_WIDTH,
    WAN_MPRS0_XXV_MPRS_CONTROL_XXV_MPRS_RX_RST_N_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_MPRS_CONTROL_XXV_MPRS_TX_RST_N_0
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_MPRS_CONTROL_XXV_MPRS_TX_RST_N_0_FIELD =
{
    "XXV_MPRS_TX_RST_N_0",
#if RU_INCLUDE_DESC
    "",
    "Reset control for MPRS-TX 0 : 0 - Reset; 1 - Normal.",
#endif
    WAN_MPRS0_XXV_MPRS_CONTROL_XXV_MPRS_TX_RST_N_0_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_MPRS_CONTROL_XXV_MPRS_TX_RST_N_0_FIELD_WIDTH,
    WAN_MPRS0_XXV_MPRS_CONTROL_XXV_MPRS_TX_RST_N_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_RESERVED0_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_RESERVED0_FIELD_WIDTH,
    WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_MPRS_OLT_RX_NON_DISC_ANOMALY_INT
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_MPRS_OLT_RX_NON_DISC_ANOMALY_INT_FIELD =
{
    "MPRS_OLT_RX_NON_DISC_ANOMALY_INT",
#if RU_INCLUDE_DESC
    "",
    "non-Discovery anomaly. PLID was received during non-discovery"
    "window."
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_MPRS_OLT_RX_NON_DISC_ANOMALY_INT_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_MPRS_OLT_RX_NON_DISC_ANOMALY_INT_FIELD_WIDTH,
    WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_MPRS_OLT_RX_NON_DISC_ANOMALY_INT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_MPRS_OLT_RX_DISC_ANOMALY_INT
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_MPRS_OLT_RX_DISC_ANOMALY_INT_FIELD =
{
    "MPRS_OLT_RX_DISC_ANOMALY_INT",
#if RU_INCLUDE_DESC
    "",
    "Discovery anomaly. ULID was received during discovery window."
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_MPRS_OLT_RX_DISC_ANOMALY_INT_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_MPRS_OLT_RX_DISC_ANOMALY_INT_FIELD_WIDTH,
    WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_MPRS_OLT_RX_DISC_ANOMALY_INT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_MPRS_OLT_TX_FIFO_OVERRUN_INT
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_MPRS_OLT_TX_FIFO_OVERRUN_INT_FIELD =
{
    "MPRS_OLT_TX_FIFO_OVERRUN_INT",
#if RU_INCLUDE_DESC
    "",
    "FIFO overrun detected, OLT MPRS-TX."
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_MPRS_OLT_TX_FIFO_OVERRUN_INT_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_MPRS_OLT_TX_FIFO_OVERRUN_INT_FIELD_WIDTH,
    WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_MPRS_OLT_TX_FIFO_OVERRUN_INT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_MPRS_ONU_TX_FIFO_OVERRUN_INT
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_MPRS_ONU_TX_FIFO_OVERRUN_INT_FIELD =
{
    "MPRS_ONU_TX_FIFO_OVERRUN_INT",
#if RU_INCLUDE_DESC
    "",
    "FIFO overrun detected, ONU MPRS-TX."
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_MPRS_ONU_TX_FIFO_OVERRUN_INT_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_MPRS_ONU_TX_FIFO_OVERRUN_INT_FIELD_WIDTH,
    WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_MPRS_ONU_TX_FIFO_OVERRUN_INT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_MPRS_OLT_TX_PARITY_MISALIGN_INT
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_MPRS_OLT_TX_PARITY_MISALIGN_INT_FIELD =
{
    "MPRS_OLT_TX_PARITY_MISALIGN_INT",
#if RU_INCLUDE_DESC
    "",
    "Error detected in the parity alignment, OLT MPRS-TX."
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_MPRS_OLT_TX_PARITY_MISALIGN_INT_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_MPRS_OLT_TX_PARITY_MISALIGN_INT_FIELD_WIDTH,
    WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_MPRS_OLT_TX_PARITY_MISALIGN_INT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_MPRS_ONU_TX_PARITY_MISALIGN_INT
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_MPRS_ONU_TX_PARITY_MISALIGN_INT_FIELD =
{
    "MPRS_ONU_TX_PARITY_MISALIGN_INT",
#if RU_INCLUDE_DESC
    "",
    "Error detected in the parity alignment, ONU MPRS-TX."
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_MPRS_ONU_TX_PARITY_MISALIGN_INT_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_MPRS_ONU_TX_PARITY_MISALIGN_INT_FIELD_WIDTH,
    WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_MPRS_ONU_TX_PARITY_MISALIGN_INT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_MPRS_OLT_TX_PARITY_INSERT_INT
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_MPRS_OLT_TX_PARITY_INSERT_INT_FIELD =
{
    "MPRS_OLT_TX_PARITY_INSERT_INT",
#if RU_INCLUDE_DESC
    "",
    "Error detected in the parity insertion, OLT MPRS-TX."
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_MPRS_OLT_TX_PARITY_INSERT_INT_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_MPRS_OLT_TX_PARITY_INSERT_INT_FIELD_WIDTH,
    WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_MPRS_OLT_TX_PARITY_INSERT_INT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_MPRS_ONU_TX_PARITY_INSERT_INT
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_MPRS_ONU_TX_PARITY_INSERT_INT_FIELD =
{
    "MPRS_ONU_TX_PARITY_INSERT_INT",
#if RU_INCLUDE_DESC
    "",
    "Error detected in the parity insertion, ONU MPRS-TX."
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_MPRS_ONU_TX_PARITY_INSERT_INT_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_MPRS_ONU_TX_PARITY_INSERT_INT_FIELD_WIDTH,
    WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_MPRS_ONU_TX_PARITY_INSERT_INT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_MPRS_OLT_RX_FIFO_ERROR_INT
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_MPRS_OLT_RX_FIFO_ERROR_INT_FIELD =
{
    "MPRS_OLT_RX_FIFO_ERROR_INT",
#if RU_INCLUDE_DESC
    "",
    "Overflow detected of input FIFO for overrun protection."
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_MPRS_OLT_RX_FIFO_ERROR_INT_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_MPRS_OLT_RX_FIFO_ERROR_INT_FIELD_WIDTH,
    WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_MPRS_OLT_RX_FIFO_ERROR_INT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_MPRS_ONU_RX_FIFO_ERROR_INT
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_MPRS_ONU_RX_FIFO_ERROR_INT_FIELD =
{
    "MPRS_ONU_RX_FIFO_ERROR_INT",
#if RU_INCLUDE_DESC
    "",
    "Overflow detected of input FIFO for overrun protection."
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_MPRS_ONU_RX_FIFO_ERROR_INT_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_MPRS_ONU_RX_FIFO_ERROR_INT_FIELD_WIDTH,
    WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_MPRS_ONU_RX_FIFO_ERROR_INT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_RESERVED1
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_RESERVED1_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_RESERVED1_FIELD_WIDTH,
    WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_MPRS_TX_ONU_ERROR_EV_INT
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_MPRS_TX_ONU_ERROR_EV_INT_FIELD =
{
    "MPRS_TX_ONU_ERROR_EV_INT",
#if RU_INCLUDE_DESC
    "",
    "ECC error detected in MPRS-TX RAM 0."
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_MPRS_TX_ONU_ERROR_EV_INT_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_MPRS_TX_ONU_ERROR_EV_INT_FIELD_WIDTH,
    WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_MPRS_TX_ONU_ERROR_EV_INT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_RESERVED2
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_RESERVED2_FIELD =
{
    "RESERVED2",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_RESERVED2_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_RESERVED2_FIELD_WIDTH,
    WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_RESERVED2_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_MPRS_TX_0_ERROR_EV_INT
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_MPRS_TX_0_ERROR_EV_INT_FIELD =
{
    "MPRS_TX_0_ERROR_EV_INT",
#if RU_INCLUDE_DESC
    "",
    "ECC error detected in MPRS-TX RAM 0."
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_MPRS_TX_0_ERROR_EV_INT_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_MPRS_TX_0_ERROR_EV_INT_FIELD_WIDTH,
    WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_MPRS_TX_0_ERROR_EV_INT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_RESERVED0_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_RESERVED0_FIELD_WIDTH,
    WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_MPRS_OLT_RX_NON_DISC_ANOMALY_INT_MASK
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_MPRS_OLT_RX_NON_DISC_ANOMALY_INT_MASK_FIELD =
{
    "MPRS_OLT_RX_NON_DISC_ANOMALY_INT_MASK",
#if RU_INCLUDE_DESC
    "",
    "Interrupt mask.",
#endif
    WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_MPRS_OLT_RX_NON_DISC_ANOMALY_INT_MASK_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_MPRS_OLT_RX_NON_DISC_ANOMALY_INT_MASK_FIELD_WIDTH,
    WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_MPRS_OLT_RX_NON_DISC_ANOMALY_INT_MASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_MPRS_OLT_RX_DISC_ANOMALY_INT_MASK
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_MPRS_OLT_RX_DISC_ANOMALY_INT_MASK_FIELD =
{
    "MPRS_OLT_RX_DISC_ANOMALY_INT_MASK",
#if RU_INCLUDE_DESC
    "",
    "Interrupt mask.",
#endif
    WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_MPRS_OLT_RX_DISC_ANOMALY_INT_MASK_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_MPRS_OLT_RX_DISC_ANOMALY_INT_MASK_FIELD_WIDTH,
    WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_MPRS_OLT_RX_DISC_ANOMALY_INT_MASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_MPRS_OLT_TX_FIFO_OVERRUN_INT_MASK
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_MPRS_OLT_TX_FIFO_OVERRUN_INT_MASK_FIELD =
{
    "MPRS_OLT_TX_FIFO_OVERRUN_INT_MASK",
#if RU_INCLUDE_DESC
    "",
    "Interrupt mask.",
#endif
    WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_MPRS_OLT_TX_FIFO_OVERRUN_INT_MASK_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_MPRS_OLT_TX_FIFO_OVERRUN_INT_MASK_FIELD_WIDTH,
    WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_MPRS_OLT_TX_FIFO_OVERRUN_INT_MASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_MPRS_ONU_TX_FIFO_OVERRUN_INT_MASK
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_MPRS_ONU_TX_FIFO_OVERRUN_INT_MASK_FIELD =
{
    "MPRS_ONU_TX_FIFO_OVERRUN_INT_MASK",
#if RU_INCLUDE_DESC
    "",
    "Interrupt mask.",
#endif
    WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_MPRS_ONU_TX_FIFO_OVERRUN_INT_MASK_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_MPRS_ONU_TX_FIFO_OVERRUN_INT_MASK_FIELD_WIDTH,
    WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_MPRS_ONU_TX_FIFO_OVERRUN_INT_MASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_MPRS_OLT_TX_PARITY_MISALIGN_MASK
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_MPRS_OLT_TX_PARITY_MISALIGN_MASK_FIELD =
{
    "MPRS_OLT_TX_PARITY_MISALIGN_MASK",
#if RU_INCLUDE_DESC
    "",
    "Interrupt mask.",
#endif
    WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_MPRS_OLT_TX_PARITY_MISALIGN_MASK_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_MPRS_OLT_TX_PARITY_MISALIGN_MASK_FIELD_WIDTH,
    WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_MPRS_OLT_TX_PARITY_MISALIGN_MASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_MPRS_ONU_TX_PARITY_MISALIGN_MASK
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_MPRS_ONU_TX_PARITY_MISALIGN_MASK_FIELD =
{
    "MPRS_ONU_TX_PARITY_MISALIGN_MASK",
#if RU_INCLUDE_DESC
    "",
    "Interrupt mask.",
#endif
    WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_MPRS_ONU_TX_PARITY_MISALIGN_MASK_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_MPRS_ONU_TX_PARITY_MISALIGN_MASK_FIELD_WIDTH,
    WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_MPRS_ONU_TX_PARITY_MISALIGN_MASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_MPRS_OLT_TX_PARITY_INSERT_MASK
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_MPRS_OLT_TX_PARITY_INSERT_MASK_FIELD =
{
    "MPRS_OLT_TX_PARITY_INSERT_MASK",
#if RU_INCLUDE_DESC
    "",
    "Interrupt mask.",
#endif
    WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_MPRS_OLT_TX_PARITY_INSERT_MASK_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_MPRS_OLT_TX_PARITY_INSERT_MASK_FIELD_WIDTH,
    WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_MPRS_OLT_TX_PARITY_INSERT_MASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_MPRS_ONU_TX_PARITY_INSERT_MASK
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_MPRS_ONU_TX_PARITY_INSERT_MASK_FIELD =
{
    "MPRS_ONU_TX_PARITY_INSERT_MASK",
#if RU_INCLUDE_DESC
    "",
    "Interrupt mask.",
#endif
    WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_MPRS_ONU_TX_PARITY_INSERT_MASK_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_MPRS_ONU_TX_PARITY_INSERT_MASK_FIELD_WIDTH,
    WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_MPRS_ONU_TX_PARITY_INSERT_MASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_MPRS_OLT_RX_FIFO_ERROR_MASK
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_MPRS_OLT_RX_FIFO_ERROR_MASK_FIELD =
{
    "MPRS_OLT_RX_FIFO_ERROR_MASK",
#if RU_INCLUDE_DESC
    "",
    "Interrupt mask.",
#endif
    WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_MPRS_OLT_RX_FIFO_ERROR_MASK_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_MPRS_OLT_RX_FIFO_ERROR_MASK_FIELD_WIDTH,
    WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_MPRS_OLT_RX_FIFO_ERROR_MASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_MPRS_ONU_RX_FIFO_ERROR_MASK
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_MPRS_ONU_RX_FIFO_ERROR_MASK_FIELD =
{
    "MPRS_ONU_RX_FIFO_ERROR_MASK",
#if RU_INCLUDE_DESC
    "",
    "Interrupt mask.",
#endif
    WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_MPRS_ONU_RX_FIFO_ERROR_MASK_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_MPRS_ONU_RX_FIFO_ERROR_MASK_FIELD_WIDTH,
    WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_MPRS_ONU_RX_FIFO_ERROR_MASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_RESERVED1
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_RESERVED1_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_RESERVED1_FIELD_WIDTH,
    WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_MPRS_TX_ONU_ERROR_EV_MASK
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_MPRS_TX_ONU_ERROR_EV_MASK_FIELD =
{
    "MPRS_TX_ONU_ERROR_EV_MASK",
#if RU_INCLUDE_DESC
    "",
    "Interrupt mask for ONU MPRS-TX RAM.",
#endif
    WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_MPRS_TX_ONU_ERROR_EV_MASK_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_MPRS_TX_ONU_ERROR_EV_MASK_FIELD_WIDTH,
    WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_MPRS_TX_ONU_ERROR_EV_MASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_RESERVED2
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_RESERVED2_FIELD =
{
    "RESERVED2",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_RESERVED2_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_RESERVED2_FIELD_WIDTH,
    WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_RESERVED2_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_MPRS_TX_0_ERROR_EV_MASK
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_MPRS_TX_0_ERROR_EV_MASK_FIELD =
{
    "MPRS_TX_0_ERROR_EV_MASK",
#if RU_INCLUDE_DESC
    "",
    "Interrupt mask for MPRS-TX RAM 0.",
#endif
    WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_MPRS_TX_0_ERROR_EV_MASK_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_MPRS_TX_0_ERROR_EV_MASK_FIELD_WIDTH,
    WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_MPRS_TX_0_ERROR_EV_MASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_DATA_PORT_COMMAND_DATAPORTBUSY
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_DATA_PORT_COMMAND_DATAPORTBUSY_FIELD =
{
    "DATAPORTBUSY",
#if RU_INCLUDE_DESC
    "",
    "Indicates dataPort is in progress.  Bit must be cleared before the"
    "next dataPort access can be issued.",
#endif
    WAN_MPRS0_XXV_DATA_PORT_COMMAND_DATAPORTBUSY_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_DATA_PORT_COMMAND_DATAPORTBUSY_FIELD_WIDTH,
    WAN_MPRS0_XXV_DATA_PORT_COMMAND_DATAPORTBUSY_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_DATA_PORT_COMMAND_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_DATA_PORT_COMMAND_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_MPRS0_XXV_DATA_PORT_COMMAND_RESERVED0_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_DATA_PORT_COMMAND_RESERVED0_FIELD_WIDTH,
    WAN_MPRS0_XXV_DATA_PORT_COMMAND_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_DATA_PORT_COMMAND_PORTSELECT
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_DATA_PORT_COMMAND_PORTSELECT_FIELD =
{
    "PORTSELECT",
#if RU_INCLUDE_DESC
    "",
    "DESC",
#endif
    WAN_MPRS0_XXV_DATA_PORT_COMMAND_PORTSELECT_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_DATA_PORT_COMMAND_PORTSELECT_FIELD_WIDTH,
    WAN_MPRS0_XXV_DATA_PORT_COMMAND_PORTSELECT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_DATA_PORT_COMMAND_PORTOPCODE
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_DATA_PORT_COMMAND_PORTOPCODE_FIELD =
{
    "PORTOPCODE",
#if RU_INCLUDE_DESC
    "",
    "Indicates write access : 0 - read; 1 - write.",
#endif
    WAN_MPRS0_XXV_DATA_PORT_COMMAND_PORTOPCODE_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_DATA_PORT_COMMAND_PORTOPCODE_FIELD_WIDTH,
    WAN_MPRS0_XXV_DATA_PORT_COMMAND_PORTOPCODE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_DATA_PORT_COMMAND_PORTADDRESS
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_DATA_PORT_COMMAND_PORTADDRESS_FIELD =
{
    "PORTADDRESS",
#if RU_INCLUDE_DESC
    "",
    "Specifies the RAM address for access.",
#endif
    WAN_MPRS0_XXV_DATA_PORT_COMMAND_PORTADDRESS_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_DATA_PORT_COMMAND_PORTADDRESS_FIELD_WIDTH,
    WAN_MPRS0_XXV_DATA_PORT_COMMAND_PORTADDRESS_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_DATA_PORT_0_PORTDATA0
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_DATA_PORT_0_PORTDATA0_FIELD =
{
    "PORTDATA0",
#if RU_INCLUDE_DESC
    "",
    "Stores the pre-write data for writing; and the post-read data for"
    "reading.",
#endif
    WAN_MPRS0_XXV_DATA_PORT_0_PORTDATA0_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_DATA_PORT_0_PORTDATA0_FIELD_WIDTH,
    WAN_MPRS0_XXV_DATA_PORT_0_PORTDATA0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_DATA_PORT_1_PORTDATA1
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_DATA_PORT_1_PORTDATA1_FIELD =
{
    "PORTDATA1",
#if RU_INCLUDE_DESC
    "",
    "Stores the pre-write data for writing; and the post-read data for"
    "reading.",
#endif
    WAN_MPRS0_XXV_DATA_PORT_1_PORTDATA1_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_DATA_PORT_1_PORTDATA1_FIELD_WIDTH,
    WAN_MPRS0_XXV_DATA_PORT_1_PORTDATA1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_DATA_PORT_2_PORTDATA2
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_DATA_PORT_2_PORTDATA2_FIELD =
{
    "PORTDATA2",
#if RU_INCLUDE_DESC
    "",
    "Stores the pre-write data for writing; and the post-read data for"
    "reading.",
#endif
    WAN_MPRS0_XXV_DATA_PORT_2_PORTDATA2_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_DATA_PORT_2_PORTDATA2_FIELD_WIDTH,
    WAN_MPRS0_XXV_DATA_PORT_2_PORTDATA2_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_MPRS_TX_FIFO_CTL_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_MPRS_TX_FIFO_CTL_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_MPRS0_XXV_MPRS_TX_FIFO_CTL_RESERVED0_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_MPRS_TX_FIFO_CTL_RESERVED0_FIELD_WIDTH,
    WAN_MPRS0_XXV_MPRS_TX_FIFO_CTL_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_MPRS_TX_FIFO_CTL_CFG_TX_RD_OFFSET_ONU
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_MPRS_TX_FIFO_CTL_CFG_TX_RD_OFFSET_ONU_FIELD =
{
    "CFG_TX_RD_OFFSET_ONU",
#if RU_INCLUDE_DESC
    "",
    "Specifies the delay between read/write pointers of ONU, in unit of"
    "FIFO entries.  Value for 10G upstream should be 0x8c.",
#endif
    WAN_MPRS0_XXV_MPRS_TX_FIFO_CTL_CFG_TX_RD_OFFSET_ONU_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_MPRS_TX_FIFO_CTL_CFG_TX_RD_OFFSET_ONU_FIELD_WIDTH,
    WAN_MPRS0_XXV_MPRS_TX_FIFO_CTL_CFG_TX_RD_OFFSET_ONU_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_MPRS_TX_FIFO_CTL_RESERVED1
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_MPRS_TX_FIFO_CTL_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_MPRS0_XXV_MPRS_TX_FIFO_CTL_RESERVED1_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_MPRS_TX_FIFO_CTL_RESERVED1_FIELD_WIDTH,
    WAN_MPRS0_XXV_MPRS_TX_FIFO_CTL_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_MPRS_TX_FIFO_CTL_CFG_TX_RD_OFFSET_0
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_MPRS_TX_FIFO_CTL_CFG_TX_RD_OFFSET_0_FIELD =
{
    "CFG_TX_RD_OFFSET_0",
#if RU_INCLUDE_DESC
    "",
    "Specifies the delay between read/write pointers of OLT, in unit of"
    "FIFO entries.",
#endif
    WAN_MPRS0_XXV_MPRS_TX_FIFO_CTL_CFG_TX_RD_OFFSET_0_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_MPRS_TX_FIFO_CTL_CFG_TX_RD_OFFSET_0_FIELD_WIDTH,
    WAN_MPRS0_XXV_MPRS_TX_FIFO_CTL_CFG_TX_RD_OFFSET_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_CFG_DIS_ESH_SYNC_ONU
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_CFG_DIS_ESH_SYNC_ONU_FIELD =
{
    "CFG_DIS_ESH_SYNC_ONU",
#if RU_INCLUDE_DESC
    "",
    "Disable syncing of write pointer with ESH during non-discovery, ONU"
    "MPRS-RX.",
#endif
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_CFG_DIS_ESH_SYNC_ONU_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_CFG_DIS_ESH_SYNC_ONU_FIELD_WIDTH,
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_CFG_DIS_ESH_SYNC_ONU_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_CFG_DIS_ESH_SYNC_0
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_CFG_DIS_ESH_SYNC_0_FIELD =
{
    "CFG_DIS_ESH_SYNC_0",
#if RU_INCLUDE_DESC
    "",
    "Disable syncing of write pointer with ESH during non-discovery, OLT"
    "MPRS-RX.",
#endif
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_CFG_DIS_ESH_SYNC_0_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_CFG_DIS_ESH_SYNC_0_FIELD_WIDTH,
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_CFG_DIS_ESH_SYNC_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_CFG_DIS_ECH_SYNC_ONU
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_CFG_DIS_ECH_SYNC_ONU_FIELD =
{
    "CFG_DIS_ECH_SYNC_ONU",
#if RU_INCLUDE_DESC
    "",
    "Disable syncing of write pointer with ECH during non-discovery, ONU"
    "MPRS-RX.",
#endif
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_CFG_DIS_ECH_SYNC_ONU_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_CFG_DIS_ECH_SYNC_ONU_FIELD_WIDTH,
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_CFG_DIS_ECH_SYNC_ONU_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_CFG_DIS_ECH_SYNC_0
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_CFG_DIS_ECH_SYNC_0_FIELD =
{
    "CFG_DIS_ECH_SYNC_0",
#if RU_INCLUDE_DESC
    "",
    "Disable syncing of write pointer with ECH during non-discovery, OLT"
    "MPRS-RX.",
#endif
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_CFG_DIS_ECH_SYNC_0_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_CFG_DIS_ECH_SYNC_0_FIELD_WIDTH,
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_CFG_DIS_ECH_SYNC_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_RESERVED0_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_RESERVED0_FIELD_WIDTH,
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_CFG_MPRS_RX_BYPASS_ONU
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_CFG_MPRS_RX_BYPASS_ONU_FIELD =
{
    "CFG_MPRS_RX_BYPASS_ONU",
#if RU_INCLUDE_DESC
    "",
    "Bypass ONU MPRS-RX.",
#endif
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_CFG_MPRS_RX_BYPASS_ONU_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_CFG_MPRS_RX_BYPASS_ONU_FIELD_WIDTH,
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_CFG_MPRS_RX_BYPASS_ONU_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_CFG_MPRS_RX_BYPASS_0
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_CFG_MPRS_RX_BYPASS_0_FIELD =
{
    "CFG_MPRS_RX_BYPASS_0",
#if RU_INCLUDE_DESC
    "",
    "Bypass OLT MPRS-RX.",
#endif
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_CFG_MPRS_RX_BYPASS_0_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_CFG_MPRS_RX_BYPASS_0_FIELD_WIDTH,
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_CFG_MPRS_RX_BYPASS_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_CFG_MPRS_RX_FRC_RESYNC_ONU
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_CFG_MPRS_RX_FRC_RESYNC_ONU_FIELD =
{
    "CFG_MPRS_RX_FRC_RESYNC_ONU",
#if RU_INCLUDE_DESC
    "",
    "Force the resyncing of read pointer to PCS-RX's ESH/ECH.",
#endif
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_CFG_MPRS_RX_FRC_RESYNC_ONU_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_CFG_MPRS_RX_FRC_RESYNC_ONU_FIELD_WIDTH,
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_CFG_MPRS_RX_FRC_RESYNC_ONU_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_CFG_EPAM_WR_ADJ_0
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_CFG_EPAM_WR_ADJ_0_FIELD =
{
    "CFG_EPAM_WR_ADJ_0",
#if RU_INCLUDE_DESC
    "",
    "Adjust EPAM to write pointer for OLT MPRS-RX, burst mode.",
#endif
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_CFG_EPAM_WR_ADJ_0_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_CFG_EPAM_WR_ADJ_0_FIELD_WIDTH,
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_CFG_EPAM_WR_ADJ_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_RESERVED1
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_RESERVED1_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_RESERVED1_FIELD_WIDTH,
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_CFG_MPCP_RX_ADJ_0
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_CFG_MPCP_RX_ADJ_0_FIELD =
{
    "CFG_MPCP_RX_ADJ_0",
#if RU_INCLUDE_DESC
    "",
    "Adjust XXV's MPCP.",
#endif
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_CFG_MPCP_RX_ADJ_0_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_CFG_MPCP_RX_ADJ_0_FIELD_WIDTH,
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_CFG_MPCP_RX_ADJ_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_MPRS_SPARE_CFG_XXV_MPRS_SPARE_REGS
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_MPRS_SPARE_CFG_XXV_MPRS_SPARE_REGS_FIELD =
{
    "CFG_XXV_MPRS_SPARE_REGS",
#if RU_INCLUDE_DESC
    "",
    "XXV MPRS spare read write register.",
#endif
    WAN_MPRS0_XXV_MPRS_SPARE_CFG_XXV_MPRS_SPARE_REGS_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_MPRS_SPARE_CFG_XXV_MPRS_SPARE_REGS_FIELD_WIDTH,
    WAN_MPRS0_XXV_MPRS_SPARE_CFG_XXV_MPRS_SPARE_REGS_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_DISC_PLID_CFGDISCPLID_1
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_DISC_PLID_CFGDISCPLID_1_FIELD =
{
    "CFGDISCPLID_1",
#if RU_INCLUDE_DESC
    "",
    "Discovery PLID.",
#endif
    WAN_MPRS0_XXV_DISC_PLID_CFGDISCPLID_1_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_DISC_PLID_CFGDISCPLID_1_FIELD_WIDTH,
    WAN_MPRS0_XXV_DISC_PLID_CFGDISCPLID_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_DISC_PLID_CFGDISCPLID_0
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_DISC_PLID_CFGDISCPLID_0_FIELD =
{
    "CFGDISCPLID_0",
#if RU_INCLUDE_DESC
    "",
    "Discovery PLID.",
#endif
    WAN_MPRS0_XXV_DISC_PLID_CFGDISCPLID_0_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_DISC_PLID_CFGDISCPLID_0_FIELD_WIDTH,
    WAN_MPRS0_XXV_DISC_PLID_CFGDISCPLID_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_MPRS_GLOBAL_MPCP_EQ_GLB_MPCP_EQ
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_MPRS_GLOBAL_MPCP_EQ_GLB_MPCP_EQ_FIELD =
{
    "GLB_MPCP_EQ",
#if RU_INCLUDE_DESC
    "",
    "Free running global MPCP EQ.",
#endif
    WAN_MPRS0_XXV_MPRS_GLOBAL_MPCP_EQ_GLB_MPCP_EQ_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_MPRS_GLOBAL_MPCP_EQ_GLB_MPCP_EQ_FIELD_WIDTH,
    WAN_MPRS0_XXV_MPRS_GLOBAL_MPCP_EQ_GLB_MPCP_EQ_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_OLT_MPRS_TX_ESH_CNT_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_OLT_MPRS_TX_ESH_CNT_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_MPRS0_XXV_OLT_MPRS_TX_ESH_CNT_RESERVED0_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_OLT_MPRS_TX_ESH_CNT_RESERVED0_FIELD_WIDTH,
    WAN_MPRS0_XXV_OLT_MPRS_TX_ESH_CNT_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_OLT_MPRS_TX_ESH_CNT_ESH_OLT_TX_CNT_STAT
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_OLT_MPRS_TX_ESH_CNT_ESH_OLT_TX_CNT_STAT_FIELD =
{
    "ESH_OLT_TX_CNT_STAT",
#if RU_INCLUDE_DESC
    "",
    "ESH count stat, peg at max value.",
#endif
    WAN_MPRS0_XXV_OLT_MPRS_TX_ESH_CNT_ESH_OLT_TX_CNT_STAT_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_OLT_MPRS_TX_ESH_CNT_ESH_OLT_TX_CNT_STAT_FIELD_WIDTH,
    WAN_MPRS0_XXV_OLT_MPRS_TX_ESH_CNT_ESH_OLT_TX_CNT_STAT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_OLT_MPRS_TX_ECH_CNT_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_OLT_MPRS_TX_ECH_CNT_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_MPRS0_XXV_OLT_MPRS_TX_ECH_CNT_RESERVED0_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_OLT_MPRS_TX_ECH_CNT_RESERVED0_FIELD_WIDTH,
    WAN_MPRS0_XXV_OLT_MPRS_TX_ECH_CNT_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_OLT_MPRS_TX_ECH_CNT_ECH_OLT_TX_CNT_STAT
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_OLT_MPRS_TX_ECH_CNT_ECH_OLT_TX_CNT_STAT_FIELD =
{
    "ECH_OLT_TX_CNT_STAT",
#if RU_INCLUDE_DESC
    "",
    "ECH count stat, peg at max value.",
#endif
    WAN_MPRS0_XXV_OLT_MPRS_TX_ECH_CNT_ECH_OLT_TX_CNT_STAT_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_OLT_MPRS_TX_ECH_CNT_ECH_OLT_TX_CNT_STAT_FIELD_WIDTH,
    WAN_MPRS0_XXV_OLT_MPRS_TX_ECH_CNT_ECH_OLT_TX_CNT_STAT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_OLT_MPRS_RX_ESH_CNT_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_OLT_MPRS_RX_ESH_CNT_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_MPRS0_XXV_OLT_MPRS_RX_ESH_CNT_RESERVED0_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_OLT_MPRS_RX_ESH_CNT_RESERVED0_FIELD_WIDTH,
    WAN_MPRS0_XXV_OLT_MPRS_RX_ESH_CNT_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_OLT_MPRS_RX_ESH_CNT_ESH_OLT_RX_CNT_STAT
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_OLT_MPRS_RX_ESH_CNT_ESH_OLT_RX_CNT_STAT_FIELD =
{
    "ESH_OLT_RX_CNT_STAT",
#if RU_INCLUDE_DESC
    "",
    "ESH count stat, peg at max value.",
#endif
    WAN_MPRS0_XXV_OLT_MPRS_RX_ESH_CNT_ESH_OLT_RX_CNT_STAT_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_OLT_MPRS_RX_ESH_CNT_ESH_OLT_RX_CNT_STAT_FIELD_WIDTH,
    WAN_MPRS0_XXV_OLT_MPRS_RX_ESH_CNT_ESH_OLT_RX_CNT_STAT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_OLT_MPRS_RX_ECH_CNT_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_OLT_MPRS_RX_ECH_CNT_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_MPRS0_XXV_OLT_MPRS_RX_ECH_CNT_RESERVED0_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_OLT_MPRS_RX_ECH_CNT_RESERVED0_FIELD_WIDTH,
    WAN_MPRS0_XXV_OLT_MPRS_RX_ECH_CNT_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_OLT_MPRS_RX_ECH_CNT_ECH_OLT_RX_CNT_STAT
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_OLT_MPRS_RX_ECH_CNT_ECH_OLT_RX_CNT_STAT_FIELD =
{
    "ECH_OLT_RX_CNT_STAT",
#if RU_INCLUDE_DESC
    "",
    "ECH count stat, peg at max value.",
#endif
    WAN_MPRS0_XXV_OLT_MPRS_RX_ECH_CNT_ECH_OLT_RX_CNT_STAT_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_OLT_MPRS_RX_ECH_CNT_ECH_OLT_RX_CNT_STAT_FIELD_WIDTH,
    WAN_MPRS0_XXV_OLT_MPRS_RX_ECH_CNT_ECH_OLT_RX_CNT_STAT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_ONU_MPRS_TX_ESH_CNT_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_ONU_MPRS_TX_ESH_CNT_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_MPRS0_XXV_ONU_MPRS_TX_ESH_CNT_RESERVED0_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_ONU_MPRS_TX_ESH_CNT_RESERVED0_FIELD_WIDTH,
    WAN_MPRS0_XXV_ONU_MPRS_TX_ESH_CNT_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_ONU_MPRS_TX_ESH_CNT_ESH_ONU_TX_CNT_STAT
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_ONU_MPRS_TX_ESH_CNT_ESH_ONU_TX_CNT_STAT_FIELD =
{
    "ESH_ONU_TX_CNT_STAT",
#if RU_INCLUDE_DESC
    "",
    "ESH count stat, peg at max value.",
#endif
    WAN_MPRS0_XXV_ONU_MPRS_TX_ESH_CNT_ESH_ONU_TX_CNT_STAT_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_ONU_MPRS_TX_ESH_CNT_ESH_ONU_TX_CNT_STAT_FIELD_WIDTH,
    WAN_MPRS0_XXV_ONU_MPRS_TX_ESH_CNT_ESH_ONU_TX_CNT_STAT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_ONU_MPRS_TX_ECH_CNT_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_ONU_MPRS_TX_ECH_CNT_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_MPRS0_XXV_ONU_MPRS_TX_ECH_CNT_RESERVED0_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_ONU_MPRS_TX_ECH_CNT_RESERVED0_FIELD_WIDTH,
    WAN_MPRS0_XXV_ONU_MPRS_TX_ECH_CNT_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_ONU_MPRS_TX_ECH_CNT_ECH_ONU_TX_CNT_STAT
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_ONU_MPRS_TX_ECH_CNT_ECH_ONU_TX_CNT_STAT_FIELD =
{
    "ECH_ONU_TX_CNT_STAT",
#if RU_INCLUDE_DESC
    "",
    "ECH count stat, peg at max value.",
#endif
    WAN_MPRS0_XXV_ONU_MPRS_TX_ECH_CNT_ECH_ONU_TX_CNT_STAT_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_ONU_MPRS_TX_ECH_CNT_ECH_ONU_TX_CNT_STAT_FIELD_WIDTH,
    WAN_MPRS0_XXV_ONU_MPRS_TX_ECH_CNT_ECH_ONU_TX_CNT_STAT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_ONU_MPRS_RX_ESH_CNT_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_ONU_MPRS_RX_ESH_CNT_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_MPRS0_XXV_ONU_MPRS_RX_ESH_CNT_RESERVED0_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_ONU_MPRS_RX_ESH_CNT_RESERVED0_FIELD_WIDTH,
    WAN_MPRS0_XXV_ONU_MPRS_RX_ESH_CNT_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_ONU_MPRS_RX_ESH_CNT_ESH_ONU_RX_CNT_STAT
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_ONU_MPRS_RX_ESH_CNT_ESH_ONU_RX_CNT_STAT_FIELD =
{
    "ESH_ONU_RX_CNT_STAT",
#if RU_INCLUDE_DESC
    "",
    "ESH count stat, peg at max value.",
#endif
    WAN_MPRS0_XXV_ONU_MPRS_RX_ESH_CNT_ESH_ONU_RX_CNT_STAT_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_ONU_MPRS_RX_ESH_CNT_ESH_ONU_RX_CNT_STAT_FIELD_WIDTH,
    WAN_MPRS0_XXV_ONU_MPRS_RX_ESH_CNT_ESH_ONU_RX_CNT_STAT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_ONU_MPRS_RX_ECH_CNT_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_ONU_MPRS_RX_ECH_CNT_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_MPRS0_XXV_ONU_MPRS_RX_ECH_CNT_RESERVED0_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_ONU_MPRS_RX_ECH_CNT_RESERVED0_FIELD_WIDTH,
    WAN_MPRS0_XXV_ONU_MPRS_RX_ECH_CNT_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_ONU_MPRS_RX_ECH_CNT_ECH_ONU_RX_CNT_STAT
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_ONU_MPRS_RX_ECH_CNT_ECH_ONU_RX_CNT_STAT_FIELD =
{
    "ECH_ONU_RX_CNT_STAT",
#if RU_INCLUDE_DESC
    "",
    "ECH count stat, peg at max value.",
#endif
    WAN_MPRS0_XXV_ONU_MPRS_RX_ECH_CNT_ECH_ONU_RX_CNT_STAT_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_ONU_MPRS_RX_ECH_CNT_ECH_ONU_RX_CNT_STAT_FIELD_WIDTH,
    WAN_MPRS0_XXV_ONU_MPRS_RX_ECH_CNT_ECH_ONU_RX_CNT_STAT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_2_CFGRAIDISCARDCNT_OLT
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_2_CFGRAIDISCARDCNT_OLT_FIELD =
{
    "CFGRAIDISCARDCNT_OLT",
#if RU_INCLUDE_DESC
    "",
    "Defines the number of RAI to discard.",
#endif
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_2_CFGRAIDISCARDCNT_OLT_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_2_CFGRAIDISCARDCNT_OLT_FIELD_WIDTH,
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_2_CFGRAIDISCARDCNT_OLT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_2_CFGHALFTHRESH4ROVRDET_OLT
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_2_CFGHALFTHRESH4ROVRDET_OLT_FIELD =
{
    "CFGHALFTHRESH4ROVRDET_OLT",
#if RU_INCLUDE_DESC
    "",
    "Defines the half-filled threshold to detect rollover.  This works in"
    "conjuction with cfgRovrPrtctThresh_olt.",
#endif
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_2_CFGHALFTHRESH4ROVRDET_OLT_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_2_CFGHALFTHRESH4ROVRDET_OLT_FIELD_WIDTH,
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_2_CFGHALFTHRESH4ROVRDET_OLT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_2_CFGROVRPRTCTTHRESH_OLT
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_2_CFGROVRPRTCTTHRESH_OLT_FIELD =
{
    "CFGROVRPRTCTTHRESH_OLT",
#if RU_INCLUDE_DESC
    "",
    "Defines the threshold to detect rollover.  When FIFO rollover is"
    "less than threshold, then it is considered rollover.",
#endif
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_2_CFGROVRPRTCTTHRESH_OLT_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_2_CFGROVRPRTCTTHRESH_OLT_FIELD_WIDTH,
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_2_CFGROVRPRTCTTHRESH_OLT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_2_CFGDISCSYNCPTROFFSET_ONU
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_2_CFGDISCSYNCPTROFFSET_ONU_FIELD =
{
    "CFGDISCSYNCPTROFFSET_ONU",
#if RU_INCLUDE_DESC
    "",
    "Specifies the offset of the read/write pointers during discovery"
    "sync.  This value affects the read pointer setting.",
#endif
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_2_CFGDISCSYNCPTROFFSET_ONU_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_2_CFGDISCSYNCPTROFFSET_ONU_FIELD_WIDTH,
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_2_CFGDISCSYNCPTROFFSET_ONU_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_2_CFGDISCSYNCPTROFFSET_OLT
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_2_CFGDISCSYNCPTROFFSET_OLT_FIELD =
{
    "CFGDISCSYNCPTROFFSET_OLT",
#if RU_INCLUDE_DESC
    "",
    "Specifies the offset of the read/write pointers during discovery"
    "sync.  This value affects the write pointer setting.",
#endif
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_2_CFGDISCSYNCPTROFFSET_OLT_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_2_CFGDISCSYNCPTROFFSET_OLT_FIELD_WIDTH,
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_2_CFGDISCSYNCPTROFFSET_OLT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_2_CFGENRAIDISCARD_OLT
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_2_CFGENRAIDISCARD_OLT_FIELD =
{
    "CFGENRAIDISCARD_OLT",
#if RU_INCLUDE_DESC
    "",
    "Enable OLT PCS-RX's RAI discard.",
#endif
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_2_CFGENRAIDISCARD_OLT_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_2_CFGENRAIDISCARD_OLT_FIELD_WIDTH,
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_2_CFGENRAIDISCARD_OLT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_2_CFGENROVRPRTCT_OLT
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_2_CFGENROVRPRTCT_OLT_FIELD =
{
    "CFGENROVRPRTCT_OLT",
#if RU_INCLUDE_DESC
    "",
    "Enable OLT PCS-RX's FIFO rollover protection.",
#endif
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_2_CFGENROVRPRTCT_OLT_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_2_CFGENROVRPRTCT_OLT_FIELD_WIDTH,
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_2_CFGENROVRPRTCT_OLT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_2_CFGENDISCPLID_OLT
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_2_CFGENDISCPLID_OLT_FIELD =
{
    "CFGENDISCPLID_OLT",
#if RU_INCLUDE_DESC
    "",
    "Enable discovery PLID qualifier to update pointers.",
#endif
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_2_CFGENDISCPLID_OLT_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_2_CFGENDISCPLID_OLT_FIELD_WIDTH,
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_2_CFGENDISCPLID_OLT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_2_CFGENDISCWINDOW_OLT
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_2_CFGENDISCWINDOW_OLT_FIELD =
{
    "CFGENDISCWINDOW_OLT",
#if RU_INCLUDE_DESC
    "",
    "Enable discovery window qualifier to update pointers.",
#endif
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_2_CFGENDISCWINDOW_OLT_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_2_CFGENDISCWINDOW_OLT_FIELD_WIDTH,
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_2_CFGENDISCWINDOW_OLT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_3_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_3_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_3_RESERVED0_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_3_RESERVED0_FIELD_WIDTH,
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_3_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_3_CFGRAIFIFOCENTER_ONU
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_3_CFGRAIFIFOCENTER_ONU_FIELD =
{
    "CFGRAIFIFOCENTER_ONU",
#if RU_INCLUDE_DESC
    "",
    "Defines the threshold to begin RAI discard, based on read/write"
    "pointer difference.",
#endif
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_3_CFGRAIFIFOCENTER_ONU_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_3_CFGRAIFIFOCENTER_ONU_FIELD_WIDTH,
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_3_CFGRAIFIFOCENTER_ONU_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_3_RESERVED1
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_3_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_3_RESERVED1_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_3_RESERVED1_FIELD_WIDTH,
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_3_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_3_CFGIEIFIFOCENTER_ONU
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_3_CFGIEIFIFOCENTER_ONU_FIELD =
{
    "CFGIEIFIFOCENTER_ONU",
#if RU_INCLUDE_DESC
    "",
    "Defines the threshold to begin IEI discard, based on read/write"
    "pointer difference.",
#endif
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_3_CFGIEIFIFOCENTER_ONU_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_3_CFGIEIFIFOCENTER_ONU_FIELD_WIDTH,
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_3_CFGIEIFIFOCENTER_ONU_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_3_CFGHALFTHRESH4ROVRDET_ONU
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_3_CFGHALFTHRESH4ROVRDET_ONU_FIELD =
{
    "CFGHALFTHRESH4ROVRDET_ONU",
#if RU_INCLUDE_DESC
    "",
    "Defines the half-filled threshold to detect rollover.  This works in"
    "conjuction with cfgRovrPrtctThresh_onu.",
#endif
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_3_CFGHALFTHRESH4ROVRDET_ONU_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_3_CFGHALFTHRESH4ROVRDET_ONU_FIELD_WIDTH,
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_3_CFGHALFTHRESH4ROVRDET_ONU_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_3_CFGROVRPRTCTTHRESH_ONU
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_3_CFGROVRPRTCTTHRESH_ONU_FIELD =
{
    "CFGROVRPRTCTTHRESH_ONU",
#if RU_INCLUDE_DESC
    "",
    "Defines the threshold to detect rollover.  When FIFO rollover is"
    "less than threshold, then it is considered rollover.",
#endif
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_3_CFGROVRPRTCTTHRESH_ONU_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_3_CFGROVRPRTCTTHRESH_ONU_FIELD_WIDTH,
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_3_CFGROVRPRTCTTHRESH_ONU_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_3_RESERVED2
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_3_RESERVED2_FIELD =
{
    "RESERVED2",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_3_RESERVED2_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_3_RESERVED2_FIELD_WIDTH,
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_3_RESERVED2_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_3_CFGENPCSRAIDISCARD_ONU
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_3_CFGENPCSRAIDISCARD_ONU_FIELD =
{
    "CFGENPCSRAIDISCARD_ONU",
#if RU_INCLUDE_DESC
    "",
    "Enable ONU PCS-RX's RAI discard.",
#endif
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_3_CFGENPCSRAIDISCARD_ONU_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_3_CFGENPCSRAIDISCARD_ONU_FIELD_WIDTH,
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_3_CFGENPCSRAIDISCARD_ONU_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_3_CFGENPCSIEIDISCARD_ONU
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_3_CFGENPCSIEIDISCARD_ONU_FIELD =
{
    "CFGENPCSIEIDISCARD_ONU",
#if RU_INCLUDE_DESC
    "",
    "Enable ONU PCS-RX's IEI discard.",
#endif
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_3_CFGENPCSIEIDISCARD_ONU_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_3_CFGENPCSIEIDISCARD_ONU_FIELD_WIDTH,
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_3_CFGENPCSIEIDISCARD_ONU_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_3_CFGENROVRPRTCT_ONU
 ******************************************************************************/
const ru_field_rec WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_3_CFGENROVRPRTCT_ONU_FIELD =
{
    "CFGENROVRPRTCT_ONU",
#if RU_INCLUDE_DESC
    "",
    "Enable ONU PCS-RX's FIFO rollover protection.",
#endif
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_3_CFGENROVRPRTCT_ONU_FIELD_MASK,
    0,
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_3_CFGENROVRPRTCT_ONU_FIELD_WIDTH,
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_3_CFGENROVRPRTCT_ONU_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

#endif /* RU_INCLUDE_FIELD_DB */

/******************************************************************************
 * Register: WAN_MPRS0_XXV_MPRS_CONTROL
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_MPRS0_XXV_MPRS_CONTROL_FIELDS[] =
{
    &WAN_MPRS0_XXV_MPRS_CONTROL_CFGENCRC8BITFLIP_FIELD,
    &WAN_MPRS0_XXV_MPRS_CONTROL_RESERVED0_FIELD,
    &WAN_MPRS0_XXV_MPRS_CONTROL_CFG_EN_MPRS_LPBK_ONU_FIELD,
    &WAN_MPRS0_XXV_MPRS_CONTROL_CFG_EN_FEC_ONU_FIELD,
    &WAN_MPRS0_XXV_MPRS_CONTROL_RESERVED1_FIELD,
    &WAN_MPRS0_XXV_MPRS_CONTROL_CFG_EN_P2P_FIELD,
    &WAN_MPRS0_XXV_MPRS_CONTROL_RESERVED2_FIELD,
    &WAN_MPRS0_XXV_MPRS_CONTROL_CFG_EN_MPRS_LPBK_0_FIELD,
    &WAN_MPRS0_XXV_MPRS_CONTROL_CFG_EN_FEC_0_FIELD,
    &WAN_MPRS0_XXV_MPRS_CONTROL_XXV_NOT_READY_FIELD,
    &WAN_MPRS0_XXV_MPRS_CONTROL_XXV_MPRS_RAM_RST_N_FIELD,
    &WAN_MPRS0_XXV_MPRS_CONTROL_XXV_MPRS_RX_RST_N_ONU_FIELD,
    &WAN_MPRS0_XXV_MPRS_CONTROL_XXV_MPRS_TX_RST_N_ONU_FIELD,
    &WAN_MPRS0_XXV_MPRS_CONTROL_RESERVED3_FIELD,
    &WAN_MPRS0_XXV_MPRS_CONTROL_XXV_MPRS_RX_RST_N_0_FIELD,
    &WAN_MPRS0_XXV_MPRS_CONTROL_XXV_MPRS_TX_RST_N_0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_MPRS0_XXV_MPRS_CONTROL_REG = 
{
    "XXV_MPRS_CONTROL",
#if RU_INCLUDE_DESC
    "XXV_MPRS_CONTROL Register",
    "XXV MPRS control register.",
#endif
    WAN_MPRS0_XXV_MPRS_CONTROL_REG_OFFSET,
    0,
    0,
    149,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    16,
    WAN_MPRS0_XXV_MPRS_CONTROL_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_FIELDS[] =
{
    &WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_RESERVED0_FIELD,
    &WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_MPRS_OLT_RX_NON_DISC_ANOMALY_INT_FIELD,
    &WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_MPRS_OLT_RX_DISC_ANOMALY_INT_FIELD,
    &WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_MPRS_OLT_TX_FIFO_OVERRUN_INT_FIELD,
    &WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_MPRS_ONU_TX_FIFO_OVERRUN_INT_FIELD,
    &WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_MPRS_OLT_TX_PARITY_MISALIGN_INT_FIELD,
    &WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_MPRS_ONU_TX_PARITY_MISALIGN_INT_FIELD,
    &WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_MPRS_OLT_TX_PARITY_INSERT_INT_FIELD,
    &WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_MPRS_ONU_TX_PARITY_INSERT_INT_FIELD,
    &WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_MPRS_OLT_RX_FIFO_ERROR_INT_FIELD,
    &WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_MPRS_ONU_RX_FIFO_ERROR_INT_FIELD,
    &WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_RESERVED1_FIELD,
    &WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_MPRS_TX_ONU_ERROR_EV_INT_FIELD,
    &WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_RESERVED2_FIELD,
    &WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_MPRS_TX_0_ERROR_EV_INT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_REG = 
{
    "XXV_ECC_INTERRUPT_STATUS",
#if RU_INCLUDE_DESC
    "XXV_ECC_INTERRUPT_STATUS Register",
    "MPRS RAM ECC interrupts.",
#endif
    WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_REG_OFFSET,
    0,
    0,
    150,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    15,
    WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_MPRS0_XXV_ECC_INTERRUPT_MASK
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_FIELDS[] =
{
    &WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_RESERVED0_FIELD,
    &WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_MPRS_OLT_RX_NON_DISC_ANOMALY_INT_MASK_FIELD,
    &WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_MPRS_OLT_RX_DISC_ANOMALY_INT_MASK_FIELD,
    &WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_MPRS_OLT_TX_FIFO_OVERRUN_INT_MASK_FIELD,
    &WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_MPRS_ONU_TX_FIFO_OVERRUN_INT_MASK_FIELD,
    &WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_MPRS_OLT_TX_PARITY_MISALIGN_MASK_FIELD,
    &WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_MPRS_ONU_TX_PARITY_MISALIGN_MASK_FIELD,
    &WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_MPRS_OLT_TX_PARITY_INSERT_MASK_FIELD,
    &WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_MPRS_ONU_TX_PARITY_INSERT_MASK_FIELD,
    &WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_MPRS_OLT_RX_FIFO_ERROR_MASK_FIELD,
    &WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_MPRS_ONU_RX_FIFO_ERROR_MASK_FIELD,
    &WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_RESERVED1_FIELD,
    &WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_MPRS_TX_ONU_ERROR_EV_MASK_FIELD,
    &WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_RESERVED2_FIELD,
    &WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_MPRS_TX_0_ERROR_EV_MASK_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_REG = 
{
    "XXV_ECC_INTERRUPT_MASK",
#if RU_INCLUDE_DESC
    "XXV_ECC_INTERRUPT_MASK Register",
    "MPRS RAM ECC interrupt masks.",
#endif
    WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_REG_OFFSET,
    0,
    0,
    151,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    15,
    WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_MPRS0_XXV_DATA_PORT_COMMAND
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_MPRS0_XXV_DATA_PORT_COMMAND_FIELDS[] =
{
    &WAN_MPRS0_XXV_DATA_PORT_COMMAND_DATAPORTBUSY_FIELD,
    &WAN_MPRS0_XXV_DATA_PORT_COMMAND_RESERVED0_FIELD,
    &WAN_MPRS0_XXV_DATA_PORT_COMMAND_PORTSELECT_FIELD,
    &WAN_MPRS0_XXV_DATA_PORT_COMMAND_PORTOPCODE_FIELD,
    &WAN_MPRS0_XXV_DATA_PORT_COMMAND_PORTADDRESS_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_MPRS0_XXV_DATA_PORT_COMMAND_REG = 
{
    "XXV_DATA_PORT_COMMAND",
#if RU_INCLUDE_DESC
    "XXV_DATA_PORT_COMMAND Register",
    "Provides dataPort read/write access to various RAMs.",
#endif
    WAN_MPRS0_XXV_DATA_PORT_COMMAND_REG_OFFSET,
    0,
    0,
    152,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    5,
    WAN_MPRS0_XXV_DATA_PORT_COMMAND_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_MPRS0_XXV_DATA_PORT_0
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_MPRS0_XXV_DATA_PORT_0_FIELDS[] =
{
    &WAN_MPRS0_XXV_DATA_PORT_0_PORTDATA0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_MPRS0_XXV_DATA_PORT_0_REG = 
{
    "XXV_DATA_PORT_0",
#if RU_INCLUDE_DESC
    "XXV_DATA_PORT_0 Register",
    "Stores the pre-write data for writing; and the post-read data for"
    "reading.",
#endif
    WAN_MPRS0_XXV_DATA_PORT_0_REG_OFFSET,
    0,
    0,
    153,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_MPRS0_XXV_DATA_PORT_0_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_MPRS0_XXV_DATA_PORT_1
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_MPRS0_XXV_DATA_PORT_1_FIELDS[] =
{
    &WAN_MPRS0_XXV_DATA_PORT_1_PORTDATA1_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_MPRS0_XXV_DATA_PORT_1_REG = 
{
    "XXV_DATA_PORT_1",
#if RU_INCLUDE_DESC
    "XXV_DATA_PORT_1 Register",
    "Stores the pre-write data for writing; and the post-read data for"
    "reading.",
#endif
    WAN_MPRS0_XXV_DATA_PORT_1_REG_OFFSET,
    0,
    0,
    154,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_MPRS0_XXV_DATA_PORT_1_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_MPRS0_XXV_DATA_PORT_2
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_MPRS0_XXV_DATA_PORT_2_FIELDS[] =
{
    &WAN_MPRS0_XXV_DATA_PORT_2_PORTDATA2_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_MPRS0_XXV_DATA_PORT_2_REG = 
{
    "XXV_DATA_PORT_2",
#if RU_INCLUDE_DESC
    "XXV_DATA_PORT_2 Register",
    "Stores the pre-write data for writing; and the post-read data for"
    "reading.",
#endif
    WAN_MPRS0_XXV_DATA_PORT_2_REG_OFFSET,
    0,
    0,
    155,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_MPRS0_XXV_DATA_PORT_2_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_MPRS0_XXV_MPRS_TX_FIFO_CTL
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_MPRS0_XXV_MPRS_TX_FIFO_CTL_FIELDS[] =
{
    &WAN_MPRS0_XXV_MPRS_TX_FIFO_CTL_RESERVED0_FIELD,
    &WAN_MPRS0_XXV_MPRS_TX_FIFO_CTL_CFG_TX_RD_OFFSET_ONU_FIELD,
    &WAN_MPRS0_XXV_MPRS_TX_FIFO_CTL_RESERVED1_FIELD,
    &WAN_MPRS0_XXV_MPRS_TX_FIFO_CTL_CFG_TX_RD_OFFSET_0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_MPRS0_XXV_MPRS_TX_FIFO_CTL_REG = 
{
    "XXV_MPRS_TX_FIFO_CTL",
#if RU_INCLUDE_DESC
    "XXV_MPRS_TX_FIFO_CTL Register",
    "Controls the MPRS transmit FIFO.",
#endif
    WAN_MPRS0_XXV_MPRS_TX_FIFO_CTL_REG_OFFSET,
    0,
    0,
    156,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    4,
    WAN_MPRS0_XXV_MPRS_TX_FIFO_CTL_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_FIELDS[] =
{
    &WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_CFG_DIS_ESH_SYNC_ONU_FIELD,
    &WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_CFG_DIS_ESH_SYNC_0_FIELD,
    &WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_CFG_DIS_ECH_SYNC_ONU_FIELD,
    &WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_CFG_DIS_ECH_SYNC_0_FIELD,
    &WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_RESERVED0_FIELD,
    &WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_CFG_MPRS_RX_BYPASS_ONU_FIELD,
    &WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_CFG_MPRS_RX_BYPASS_0_FIELD,
    &WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_CFG_MPRS_RX_FRC_RESYNC_ONU_FIELD,
    &WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_CFG_EPAM_WR_ADJ_0_FIELD,
    &WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_RESERVED1_FIELD,
    &WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_CFG_MPCP_RX_ADJ_0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_REG = 
{
    "XXV_MPRS_RX_FIFO_CTL",
#if RU_INCLUDE_DESC
    "XXV_MPRS_RX_FIFO_CTL Register",
    "Controls the MPRS receive FIFO.",
#endif
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_REG_OFFSET,
    0,
    0,
    157,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    11,
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_MPRS0_XXV_MPRS_SPARE
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_MPRS0_XXV_MPRS_SPARE_FIELDS[] =
{
    &WAN_MPRS0_XXV_MPRS_SPARE_CFG_XXV_MPRS_SPARE_REGS_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_MPRS0_XXV_MPRS_SPARE_REG = 
{
    "XXV_MPRS_SPARE",
#if RU_INCLUDE_DESC
    "XXV_MPRS_SPARE Register",
    "XXV MPRS Spare read write register.",
#endif
    WAN_MPRS0_XXV_MPRS_SPARE_REG_OFFSET,
    0,
    0,
    158,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_MPRS0_XXV_MPRS_SPARE_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_MPRS0_XXV_DISC_PLID
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_MPRS0_XXV_DISC_PLID_FIELDS[] =
{
    &WAN_MPRS0_XXV_DISC_PLID_CFGDISCPLID_1_FIELD,
    &WAN_MPRS0_XXV_DISC_PLID_CFGDISCPLID_0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_MPRS0_XXV_DISC_PLID_REG = 
{
    "XXV_DISC_PLID",
#if RU_INCLUDE_DESC
    "XXV_DISC_PLID Register",
    "Defines discovery PLID value.",
#endif
    WAN_MPRS0_XXV_DISC_PLID_REG_OFFSET,
    0,
    0,
    159,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    WAN_MPRS0_XXV_DISC_PLID_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_MPRS0_XXV_MPRS_GLOBAL_MPCP_EQ
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_MPRS0_XXV_MPRS_GLOBAL_MPCP_EQ_FIELDS[] =
{
    &WAN_MPRS0_XXV_MPRS_GLOBAL_MPCP_EQ_GLB_MPCP_EQ_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_MPRS0_XXV_MPRS_GLOBAL_MPCP_EQ_REG = 
{
    "XXV_MPRS_GLOBAL_MPCP_EQ",
#if RU_INCLUDE_DESC
    "XXV_MPRS_GLOBAL_MPCP_EQ Register",
    "Provides global MPCP EQ value.",
#endif
    WAN_MPRS0_XXV_MPRS_GLOBAL_MPCP_EQ_REG_OFFSET,
    0,
    0,
    160,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_MPRS0_XXV_MPRS_GLOBAL_MPCP_EQ_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_MPRS0_XXV_OLT_MPRS_TX_ESH_CNT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_MPRS0_XXV_OLT_MPRS_TX_ESH_CNT_FIELDS[] =
{
    &WAN_MPRS0_XXV_OLT_MPRS_TX_ESH_CNT_RESERVED0_FIELD,
    &WAN_MPRS0_XXV_OLT_MPRS_TX_ESH_CNT_ESH_OLT_TX_CNT_STAT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_MPRS0_XXV_OLT_MPRS_TX_ESH_CNT_REG = 
{
    "XXV_OLT_MPRS_TX_ESH_CNT",
#if RU_INCLUDE_DESC
    "XXV_OLT_MPRS_TX_ESH_CNT Register",
    "Provides TX ESH count stat.",
#endif
    WAN_MPRS0_XXV_OLT_MPRS_TX_ESH_CNT_REG_OFFSET,
    0,
    0,
    161,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    WAN_MPRS0_XXV_OLT_MPRS_TX_ESH_CNT_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_MPRS0_XXV_OLT_MPRS_TX_ECH_CNT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_MPRS0_XXV_OLT_MPRS_TX_ECH_CNT_FIELDS[] =
{
    &WAN_MPRS0_XXV_OLT_MPRS_TX_ECH_CNT_RESERVED0_FIELD,
    &WAN_MPRS0_XXV_OLT_MPRS_TX_ECH_CNT_ECH_OLT_TX_CNT_STAT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_MPRS0_XXV_OLT_MPRS_TX_ECH_CNT_REG = 
{
    "XXV_OLT_MPRS_TX_ECH_CNT",
#if RU_INCLUDE_DESC
    "XXV_OLT_MPRS_TX_ECH_CNT Register",
    "Provides TX ECH count stat.",
#endif
    WAN_MPRS0_XXV_OLT_MPRS_TX_ECH_CNT_REG_OFFSET,
    0,
    0,
    162,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    WAN_MPRS0_XXV_OLT_MPRS_TX_ECH_CNT_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_MPRS0_XXV_OLT_MPRS_RX_ESH_CNT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_MPRS0_XXV_OLT_MPRS_RX_ESH_CNT_FIELDS[] =
{
    &WAN_MPRS0_XXV_OLT_MPRS_RX_ESH_CNT_RESERVED0_FIELD,
    &WAN_MPRS0_XXV_OLT_MPRS_RX_ESH_CNT_ESH_OLT_RX_CNT_STAT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_MPRS0_XXV_OLT_MPRS_RX_ESH_CNT_REG = 
{
    "XXV_OLT_MPRS_RX_ESH_CNT",
#if RU_INCLUDE_DESC
    "XXV_OLT_MPRS_RX_ESH_CNT Register",
    "Provides RX ESH count stat.",
#endif
    WAN_MPRS0_XXV_OLT_MPRS_RX_ESH_CNT_REG_OFFSET,
    0,
    0,
    163,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    WAN_MPRS0_XXV_OLT_MPRS_RX_ESH_CNT_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_MPRS0_XXV_OLT_MPRS_RX_ECH_CNT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_MPRS0_XXV_OLT_MPRS_RX_ECH_CNT_FIELDS[] =
{
    &WAN_MPRS0_XXV_OLT_MPRS_RX_ECH_CNT_RESERVED0_FIELD,
    &WAN_MPRS0_XXV_OLT_MPRS_RX_ECH_CNT_ECH_OLT_RX_CNT_STAT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_MPRS0_XXV_OLT_MPRS_RX_ECH_CNT_REG = 
{
    "XXV_OLT_MPRS_RX_ECH_CNT",
#if RU_INCLUDE_DESC
    "XXV_OLT_MPRS_RX_ECH_CNT Register",
    "Provides RX ECH count stat.",
#endif
    WAN_MPRS0_XXV_OLT_MPRS_RX_ECH_CNT_REG_OFFSET,
    0,
    0,
    164,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    WAN_MPRS0_XXV_OLT_MPRS_RX_ECH_CNT_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_MPRS0_XXV_ONU_MPRS_TX_ESH_CNT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_MPRS0_XXV_ONU_MPRS_TX_ESH_CNT_FIELDS[] =
{
    &WAN_MPRS0_XXV_ONU_MPRS_TX_ESH_CNT_RESERVED0_FIELD,
    &WAN_MPRS0_XXV_ONU_MPRS_TX_ESH_CNT_ESH_ONU_TX_CNT_STAT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_MPRS0_XXV_ONU_MPRS_TX_ESH_CNT_REG = 
{
    "XXV_ONU_MPRS_TX_ESH_CNT",
#if RU_INCLUDE_DESC
    "XXV_ONU_MPRS_TX_ESH_CNT Register",
    "Provides TX ESH count stat.",
#endif
    WAN_MPRS0_XXV_ONU_MPRS_TX_ESH_CNT_REG_OFFSET,
    0,
    0,
    165,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    WAN_MPRS0_XXV_ONU_MPRS_TX_ESH_CNT_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_MPRS0_XXV_ONU_MPRS_TX_ECH_CNT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_MPRS0_XXV_ONU_MPRS_TX_ECH_CNT_FIELDS[] =
{
    &WAN_MPRS0_XXV_ONU_MPRS_TX_ECH_CNT_RESERVED0_FIELD,
    &WAN_MPRS0_XXV_ONU_MPRS_TX_ECH_CNT_ECH_ONU_TX_CNT_STAT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_MPRS0_XXV_ONU_MPRS_TX_ECH_CNT_REG = 
{
    "XXV_ONU_MPRS_TX_ECH_CNT",
#if RU_INCLUDE_DESC
    "XXV_ONU_MPRS_TX_ECH_CNT Register",
    "Provides TX ECH count stat.",
#endif
    WAN_MPRS0_XXV_ONU_MPRS_TX_ECH_CNT_REG_OFFSET,
    0,
    0,
    166,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    WAN_MPRS0_XXV_ONU_MPRS_TX_ECH_CNT_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_MPRS0_XXV_ONU_MPRS_RX_ESH_CNT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_MPRS0_XXV_ONU_MPRS_RX_ESH_CNT_FIELDS[] =
{
    &WAN_MPRS0_XXV_ONU_MPRS_RX_ESH_CNT_RESERVED0_FIELD,
    &WAN_MPRS0_XXV_ONU_MPRS_RX_ESH_CNT_ESH_ONU_RX_CNT_STAT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_MPRS0_XXV_ONU_MPRS_RX_ESH_CNT_REG = 
{
    "XXV_ONU_MPRS_RX_ESH_CNT",
#if RU_INCLUDE_DESC
    "XXV_ONU_MPRS_RX_ESH_CNT Register",
    "Provides RX ESH count stat.",
#endif
    WAN_MPRS0_XXV_ONU_MPRS_RX_ESH_CNT_REG_OFFSET,
    0,
    0,
    167,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    WAN_MPRS0_XXV_ONU_MPRS_RX_ESH_CNT_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_MPRS0_XXV_ONU_MPRS_RX_ECH_CNT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_MPRS0_XXV_ONU_MPRS_RX_ECH_CNT_FIELDS[] =
{
    &WAN_MPRS0_XXV_ONU_MPRS_RX_ECH_CNT_RESERVED0_FIELD,
    &WAN_MPRS0_XXV_ONU_MPRS_RX_ECH_CNT_ECH_ONU_RX_CNT_STAT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_MPRS0_XXV_ONU_MPRS_RX_ECH_CNT_REG = 
{
    "XXV_ONU_MPRS_RX_ECH_CNT",
#if RU_INCLUDE_DESC
    "XXV_ONU_MPRS_RX_ECH_CNT Register",
    "Provides RX ECH count stat.",
#endif
    WAN_MPRS0_XXV_ONU_MPRS_RX_ECH_CNT_REG_OFFSET,
    0,
    0,
    168,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    WAN_MPRS0_XXV_ONU_MPRS_RX_ECH_CNT_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_2
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_2_FIELDS[] =
{
    &WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_2_CFGRAIDISCARDCNT_OLT_FIELD,
    &WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_2_CFGHALFTHRESH4ROVRDET_OLT_FIELD,
    &WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_2_CFGROVRPRTCTTHRESH_OLT_FIELD,
    &WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_2_CFGDISCSYNCPTROFFSET_ONU_FIELD,
    &WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_2_CFGDISCSYNCPTROFFSET_OLT_FIELD,
    &WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_2_CFGENRAIDISCARD_OLT_FIELD,
    &WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_2_CFGENROVRPRTCT_OLT_FIELD,
    &WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_2_CFGENDISCPLID_OLT_FIELD,
    &WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_2_CFGENDISCWINDOW_OLT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_2_REG = 
{
    "XXV_MPRS_RX_FIFO_CTL_2",
#if RU_INCLUDE_DESC
    "XXV_MPRS_RX_FIFO_CTL_2 Register",
    "Controls the MPRS receive FIFO.",
#endif
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_2_REG_OFFSET,
    0,
    0,
    169,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    9,
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_2_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_3
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_3_FIELDS[] =
{
    &WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_3_RESERVED0_FIELD,
    &WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_3_CFGRAIFIFOCENTER_ONU_FIELD,
    &WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_3_RESERVED1_FIELD,
    &WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_3_CFGIEIFIFOCENTER_ONU_FIELD,
    &WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_3_CFGHALFTHRESH4ROVRDET_ONU_FIELD,
    &WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_3_CFGROVRPRTCTTHRESH_ONU_FIELD,
    &WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_3_RESERVED2_FIELD,
    &WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_3_CFGENPCSRAIDISCARD_ONU_FIELD,
    &WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_3_CFGENPCSIEIDISCARD_ONU_FIELD,
    &WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_3_CFGENROVRPRTCT_ONU_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_3_REG = 
{
    "XXV_MPRS_RX_FIFO_CTL_3",
#if RU_INCLUDE_DESC
    "XXV_MPRS_RX_FIFO_CTL_3 Register",
    "Controls the MPRS receive FIFO.",
#endif
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_3_REG_OFFSET,
    0,
    0,
    170,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    10,
    WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_3_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Block: WAN_MPRS0
 ******************************************************************************/
static const ru_reg_rec *WAN_MPRS0_REGS[] =
{
    &WAN_MPRS0_XXV_MPRS_CONTROL_REG,
    &WAN_MPRS0_XXV_ECC_INTERRUPT_STATUS_REG,
    &WAN_MPRS0_XXV_ECC_INTERRUPT_MASK_REG,
    &WAN_MPRS0_XXV_DATA_PORT_COMMAND_REG,
    &WAN_MPRS0_XXV_DATA_PORT_0_REG,
    &WAN_MPRS0_XXV_DATA_PORT_1_REG,
    &WAN_MPRS0_XXV_DATA_PORT_2_REG,
    &WAN_MPRS0_XXV_MPRS_TX_FIFO_CTL_REG,
    &WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_REG,
    &WAN_MPRS0_XXV_MPRS_SPARE_REG,
    &WAN_MPRS0_XXV_DISC_PLID_REG,
    &WAN_MPRS0_XXV_MPRS_GLOBAL_MPCP_EQ_REG,
    &WAN_MPRS0_XXV_OLT_MPRS_TX_ESH_CNT_REG,
    &WAN_MPRS0_XXV_OLT_MPRS_TX_ECH_CNT_REG,
    &WAN_MPRS0_XXV_OLT_MPRS_RX_ESH_CNT_REG,
    &WAN_MPRS0_XXV_OLT_MPRS_RX_ECH_CNT_REG,
    &WAN_MPRS0_XXV_ONU_MPRS_TX_ESH_CNT_REG,
    &WAN_MPRS0_XXV_ONU_MPRS_TX_ECH_CNT_REG,
    &WAN_MPRS0_XXV_ONU_MPRS_RX_ESH_CNT_REG,
    &WAN_MPRS0_XXV_ONU_MPRS_RX_ECH_CNT_REG,
    &WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_2_REG,
    &WAN_MPRS0_XXV_MPRS_RX_FIFO_CTL_3_REG,
};

static unsigned long WAN_MPRS0_ADDRS[] =
{
    0x80223000,
};

const ru_block_rec WAN_MPRS0_BLOCK = 
{
    "WAN_MPRS0",
    WAN_MPRS0_ADDRS,
    1,
    22,
    WAN_MPRS0_REGS
};

/* End of file XXV_ONU_WAN_MPRS0.c */
