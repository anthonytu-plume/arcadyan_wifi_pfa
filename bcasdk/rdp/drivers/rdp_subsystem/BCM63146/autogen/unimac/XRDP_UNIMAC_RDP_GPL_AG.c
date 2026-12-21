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

/******************************************************************************
 * Register: UNIMAC_RDP_IPG_HD_BKP_CNTL
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_IPG_HD_BKP_CNTL_REG = 
{
    "IPG_HD_BKP_CNTL",
#if RU_INCLUDE_DESC
    "The control register for HD-BackPressure.",
    "",
#endif
    UNIMAC_RDP_IPG_HD_BKP_CNTL_REG_OFFSET,
    0,
    0,
    841,
};

/******************************************************************************
 * Register: UNIMAC_RDP_COMMAND_CONFIG
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_COMMAND_CONFIG_REG = 
{
    "COMMAND_CONFIG",
#if RU_INCLUDE_DESC
    "Command register. Used by the host processor to control and configure the core",
    "",
#endif
    UNIMAC_RDP_COMMAND_CONFIG_REG_OFFSET,
    0,
    0,
    842,
};

/******************************************************************************
 * Register: UNIMAC_RDP_MAC_0
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_MAC_0_REG = 
{
    "MAC_0",
#if RU_INCLUDE_DESC
    "Core MAC address bits 47 to 16.",
    "",
#endif
    UNIMAC_RDP_MAC_0_REG_OFFSET,
    0,
    0,
    843,
};

/******************************************************************************
 * Register: UNIMAC_RDP_MAC_1
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_MAC_1_REG = 
{
    "MAC_1",
#if RU_INCLUDE_DESC
    "Core MAC address bits 15 to 0.",
    "",
#endif
    UNIMAC_RDP_MAC_1_REG_OFFSET,
    0,
    0,
    844,
};

/******************************************************************************
 * Register: UNIMAC_RDP_FRM_LENGTH
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_FRM_LENGTH_REG = 
{
    "FRM_LENGTH",
#if RU_INCLUDE_DESC
    "Maximum Frame Length.",
    "",
#endif
    UNIMAC_RDP_FRM_LENGTH_REG_OFFSET,
    0,
    0,
    845,
};

/******************************************************************************
 * Register: UNIMAC_RDP_PAUSE_QUANT
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_PAUSE_QUANT_REG = 
{
    "PAUSE_QUANT",
#if RU_INCLUDE_DESC
    "Receive Pause Quanta.",
    "",
#endif
    UNIMAC_RDP_PAUSE_QUANT_REG_OFFSET,
    0,
    0,
    846,
};

/******************************************************************************
 * Register: UNIMAC_RDP_TX_TS_SEQ_ID
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_TX_TS_SEQ_ID_REG = 
{
    "TX_TS_SEQ_ID",
#if RU_INCLUDE_DESC
    "Transmit Two Step Timestamp Sequence ID",
    "",
#endif
    UNIMAC_RDP_TX_TS_SEQ_ID_REG_OFFSET,
    0,
    0,
    847,
};

/******************************************************************************
 * Register: UNIMAC_RDP_SFD_OFFSET
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_SFD_OFFSET_REG = 
{
    "SFD_OFFSET",
#if RU_INCLUDE_DESC
    "EFM Preamble Length.",
    "",
#endif
    UNIMAC_RDP_SFD_OFFSET_REG_OFFSET,
    0,
    0,
    848,
};

/******************************************************************************
 * Register: UNIMAC_RDP_MAC_MODE
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_MAC_MODE_REG = 
{
    "MAC_MODE",
#if RU_INCLUDE_DESC
    "MAC Mode Status. MAC Speed and Duplex Mode configuration from register COMMAND CONFIG, when ENA_EXT_CONFIG is set to '0' or from signals set_speed(1:0), set_duplex, tx_pause_en, rx_pause_en and link_stat.",
    "",
#endif
    UNIMAC_RDP_MAC_MODE_REG_OFFSET,
    0,
    0,
    849,
};

/******************************************************************************
 * Register: UNIMAC_RDP_TAG_0
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_TAG_0_REG = 
{
    "TAG_0",
#if RU_INCLUDE_DESC
    "Programmable VLAN outer tag",
    "",
#endif
    UNIMAC_RDP_TAG_0_REG_OFFSET,
    0,
    0,
    850,
};

/******************************************************************************
 * Register: UNIMAC_RDP_TAG_1
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_TAG_1_REG = 
{
    "TAG_1",
#if RU_INCLUDE_DESC
    "Programmable VLAN inner tag",
    "",
#endif
    UNIMAC_RDP_TAG_1_REG_OFFSET,
    0,
    0,
    851,
};

/******************************************************************************
 * Register: UNIMAC_RDP_RX_PAUSE_QUANTA_SCALE
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_RX_PAUSE_QUANTA_SCALE_REG = 
{
    "RX_PAUSE_QUANTA_SCALE",
#if RU_INCLUDE_DESC
    "programmable Rx pause quanta scaler. Static register. Affects Xoff values only",
    "",
#endif
    UNIMAC_RDP_RX_PAUSE_QUANTA_SCALE_REG_OFFSET,
    0,
    0,
    852,
};

/******************************************************************************
 * Register: UNIMAC_RDP_TX_PREAMBLE
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_TX_PREAMBLE_REG = 
{
    "TX_PREAMBLE",
#if RU_INCLUDE_DESC
    "Programmable Preamble at Tx.",
    "",
#endif
    UNIMAC_RDP_TX_PREAMBLE_REG_OFFSET,
    0,
    0,
    853,
};

/******************************************************************************
 * Register: UNIMAC_RDP_TX_IPG_LENGTH
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_TX_IPG_LENGTH_REG = 
{
    "TX_IPG_LENGTH",
#if RU_INCLUDE_DESC
    "Programmable Inter-Packet-Gap (IPG).",
    "",
#endif
    UNIMAC_RDP_TX_IPG_LENGTH_REG_OFFSET,
    0,
    0,
    854,
};

/******************************************************************************
 * Register: UNIMAC_RDP_PFC_XOFF_TIMER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_PFC_XOFF_TIMER_REG = 
{
    "PFC_XOFF_TIMER",
#if RU_INCLUDE_DESC
    "XOFF Timer value for PFC Tx packet",
    "",
#endif
    UNIMAC_RDP_PFC_XOFF_TIMER_REG_OFFSET,
    0,
    0,
    855,
};

/******************************************************************************
 * Register: UNIMAC_RDP_UMAC_EEE_CTRL
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_UMAC_EEE_CTRL_REG = 
{
    "UMAC_EEE_CTRL",
#if RU_INCLUDE_DESC
    "control configs for EEE feature",
    "",
#endif
    UNIMAC_RDP_UMAC_EEE_CTRL_REG_OFFSET,
    0,
    0,
    856,
};

/******************************************************************************
 * Register: UNIMAC_RDP_MII_EEE_DELAY_ENTRY_TIMER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_MII_EEE_DELAY_ENTRY_TIMER_REG = 
{
    "MII_EEE_DELAY_ENTRY_TIMER",
#if RU_INCLUDE_DESC
    "MII_EEE LPI timer",
    "",
#endif
    UNIMAC_RDP_MII_EEE_DELAY_ENTRY_TIMER_REG_OFFSET,
    0,
    0,
    857,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GMII_EEE_DELAY_ENTRY_TIMER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GMII_EEE_DELAY_ENTRY_TIMER_REG = 
{
    "GMII_EEE_DELAY_ENTRY_TIMER",
#if RU_INCLUDE_DESC
    "GMII_EEE LPI timer",
    "",
#endif
    UNIMAC_RDP_GMII_EEE_DELAY_ENTRY_TIMER_REG_OFFSET,
    0,
    0,
    858,
};

/******************************************************************************
 * Register: UNIMAC_RDP_UMAC_EEE_REF_COUNT
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_UMAC_EEE_REF_COUNT_REG = 
{
    "UMAC_EEE_REF_COUNT",
#if RU_INCLUDE_DESC
    "clock divider for 1 us quanta count in EEE",
    "",
#endif
    UNIMAC_RDP_UMAC_EEE_REF_COUNT_REG_OFFSET,
    0,
    0,
    859,
};

/******************************************************************************
 * Register: UNIMAC_RDP_UMAC_TIMESTAMP_ADJUST
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_UMAC_TIMESTAMP_ADJUST_REG = 
{
    "UMAC_TIMESTAMP_ADJUST",
#if RU_INCLUDE_DESC
    "1588_one_step_timestamp control",
    "",
#endif
    UNIMAC_RDP_UMAC_TIMESTAMP_ADJUST_REG_OFFSET,
    0,
    0,
    860,
};

/******************************************************************************
 * Register: UNIMAC_RDP_UMAC_RX_PKT_DROP_STATUS
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_UMAC_RX_PKT_DROP_STATUS_REG = 
{
    "UMAC_RX_PKT_DROP_STATUS",
#if RU_INCLUDE_DESC
    "sticky status for Rx packet drop due to invalid IPG",
    "",
#endif
    UNIMAC_RDP_UMAC_RX_PKT_DROP_STATUS_REG_OFFSET,
    0,
    0,
    861,
};

/******************************************************************************
 * Register: UNIMAC_RDP_UMAC_SYMMETRIC_IDLE_THRESHOLD
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_UMAC_SYMMETRIC_IDLE_THRESHOLD_REG = 
{
    "UMAC_SYMMETRIC_IDLE_THRESHOLD",
#if RU_INCLUDE_DESC
    "RX IDLE threshold for LPI prediction",
    "",
#endif
    UNIMAC_RDP_UMAC_SYMMETRIC_IDLE_THRESHOLD_REG_OFFSET,
    0,
    0,
    862,
};

/******************************************************************************
 * Register: UNIMAC_RDP_MII_EEE_WAKE_TIMER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_MII_EEE_WAKE_TIMER_REG = 
{
    "MII_EEE_WAKE_TIMER",
#if RU_INCLUDE_DESC
    "MII_EEE Wake timer",
    "",
#endif
    UNIMAC_RDP_MII_EEE_WAKE_TIMER_REG_OFFSET,
    0,
    0,
    863,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GMII_EEE_WAKE_TIMER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GMII_EEE_WAKE_TIMER_REG = 
{
    "GMII_EEE_WAKE_TIMER",
#if RU_INCLUDE_DESC
    "GMII_EEE Wake timer",
    "",
#endif
    UNIMAC_RDP_GMII_EEE_WAKE_TIMER_REG_OFFSET,
    0,
    0,
    864,
};

/******************************************************************************
 * Register: UNIMAC_RDP_UMAC_REV_ID
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_UMAC_REV_ID_REG = 
{
    "UMAC_REV_ID",
#if RU_INCLUDE_DESC
    "UNIMAC_REV_ID",
    "",
#endif
    UNIMAC_RDP_UMAC_REV_ID_REG_OFFSET,
    0,
    0,
    865,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GMII_2P5G_EEE_DELAY_ENTRY_TIMER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GMII_2P5G_EEE_DELAY_ENTRY_TIMER_REG = 
{
    "GMII_2P5G_EEE_DELAY_ENTRY_TIMER",
#if RU_INCLUDE_DESC
    "2P5G EEE LPI timer",
    "",
#endif
    UNIMAC_RDP_GMII_2P5G_EEE_DELAY_ENTRY_TIMER_REG_OFFSET,
    0,
    0,
    866,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GMII_5G_EEE_DELAY_ENTRY_TIMER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GMII_5G_EEE_DELAY_ENTRY_TIMER_REG = 
{
    "GMII_5G_EEE_DELAY_ENTRY_TIMER",
#if RU_INCLUDE_DESC
    "5G EEE LPI timer",
    "",
#endif
    UNIMAC_RDP_GMII_5G_EEE_DELAY_ENTRY_TIMER_REG_OFFSET,
    0,
    0,
    867,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GMII_10G_EEE_DELAY_ENTRY_TIMER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GMII_10G_EEE_DELAY_ENTRY_TIMER_REG = 
{
    "GMII_10G_EEE_DELAY_ENTRY_TIMER",
#if RU_INCLUDE_DESC
    "10G EEE LPI timer",
    "",
#endif
    UNIMAC_RDP_GMII_10G_EEE_DELAY_ENTRY_TIMER_REG_OFFSET,
    0,
    0,
    868,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GMII_2P5G_EEE_WAKE_TIMER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GMII_2P5G_EEE_WAKE_TIMER_REG = 
{
    "GMII_2P5G_EEE_WAKE_TIMER",
#if RU_INCLUDE_DESC
    "2P5G EEE Wake timer",
    "",
#endif
    UNIMAC_RDP_GMII_2P5G_EEE_WAKE_TIMER_REG_OFFSET,
    0,
    0,
    869,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GMII_5G_EEE_WAKE_TIMER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GMII_5G_EEE_WAKE_TIMER_REG = 
{
    "GMII_5G_EEE_WAKE_TIMER",
#if RU_INCLUDE_DESC
    "5G EEE Wake timer",
    "",
#endif
    UNIMAC_RDP_GMII_5G_EEE_WAKE_TIMER_REG_OFFSET,
    0,
    0,
    870,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GMII_10G_EEE_WAKE_TIMER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GMII_10G_EEE_WAKE_TIMER_REG = 
{
    "GMII_10G_EEE_WAKE_TIMER",
#if RU_INCLUDE_DESC
    "10G EEE Wake timer",
    "",
#endif
    UNIMAC_RDP_GMII_10G_EEE_WAKE_TIMER_REG_OFFSET,
    0,
    0,
    871,
};

/******************************************************************************
 * Register: UNIMAC_RDP_ACTIVE_EEE_DELAY_ENTRY_TIMER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_ACTIVE_EEE_DELAY_ENTRY_TIMER_REG = 
{
    "ACTIVE_EEE_DELAY_ENTRY_TIMER",
#if RU_INCLUDE_DESC
    "Active EEE LPI timer",
    "",
#endif
    UNIMAC_RDP_ACTIVE_EEE_DELAY_ENTRY_TIMER_REG_OFFSET,
    0,
    0,
    872,
};

/******************************************************************************
 * Register: UNIMAC_RDP_ACTIVE_EEE_WAKE_TIMER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_ACTIVE_EEE_WAKE_TIMER_REG = 
{
    "ACTIVE_EEE_WAKE_TIMER",
#if RU_INCLUDE_DESC
    "Active EEE Wake timer",
    "",
#endif
    UNIMAC_RDP_ACTIVE_EEE_WAKE_TIMER_REG_OFFSET,
    0,
    0,
    873,
};

/******************************************************************************
 * Register: UNIMAC_RDP_MAC_PFC_TYPE
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_MAC_PFC_TYPE_REG = 
{
    "MAC_PFC_TYPE",
#if RU_INCLUDE_DESC
    "PFC ethertype",
    "",
#endif
    UNIMAC_RDP_MAC_PFC_TYPE_REG_OFFSET,
    0,
    0,
    874,
};

/******************************************************************************
 * Register: UNIMAC_RDP_MAC_PFC_OPCODE
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_MAC_PFC_OPCODE_REG = 
{
    "MAC_PFC_OPCODE",
#if RU_INCLUDE_DESC
    "PFC opcode",
    "",
#endif
    UNIMAC_RDP_MAC_PFC_OPCODE_REG_OFFSET,
    0,
    0,
    875,
};

/******************************************************************************
 * Register: UNIMAC_RDP_MAC_PFC_DA_0
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_MAC_PFC_DA_0_REG = 
{
    "MAC_PFC_DA_0",
#if RU_INCLUDE_DESC
    "lower 32 bits of DA for PFC",
    "",
#endif
    UNIMAC_RDP_MAC_PFC_DA_0_REG_OFFSET,
    0,
    0,
    876,
};

/******************************************************************************
 * Register: UNIMAC_RDP_MAC_PFC_DA_1
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_MAC_PFC_DA_1_REG = 
{
    "MAC_PFC_DA_1",
#if RU_INCLUDE_DESC
    "upper 16 bits of DA for PFC",
    "",
#endif
    UNIMAC_RDP_MAC_PFC_DA_1_REG_OFFSET,
    0,
    0,
    877,
};

/******************************************************************************
 * Register: UNIMAC_RDP_MACSEC_PROG_TX_CRC
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_MACSEC_PROG_TX_CRC_REG = 
{
    "MACSEC_PROG_TX_CRC",
#if RU_INCLUDE_DESC
    "Programmable CRC value to corrupt the Tx CRC to be used in MACSEC",
    "",
#endif
    UNIMAC_RDP_MACSEC_PROG_TX_CRC_REG_OFFSET,
    0,
    0,
    878,
};

/******************************************************************************
 * Register: UNIMAC_RDP_MACSEC_CNTRL
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_MACSEC_CNTRL_REG = 
{
    "MACSEC_CNTRL",
#if RU_INCLUDE_DESC
    "Miscellaneous control for MACSEC",
    "",
#endif
    UNIMAC_RDP_MACSEC_CNTRL_REG_OFFSET,
    0,
    0,
    879,
};

/******************************************************************************
 * Register: UNIMAC_RDP_TS_STATUS
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_TS_STATUS_REG = 
{
    "TS_STATUS",
#if RU_INCLUDE_DESC
    "Timestamp status",
    "",
#endif
    UNIMAC_RDP_TS_STATUS_REG_OFFSET,
    0,
    0,
    880,
};

/******************************************************************************
 * Register: UNIMAC_RDP_TX_TS_DATA
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_TX_TS_DATA_REG = 
{
    "TX_TS_DATA",
#if RU_INCLUDE_DESC
    "Transmit Timestamp data",
    "",
#endif
    UNIMAC_RDP_TX_TS_DATA_REG_OFFSET,
    0,
    0,
    881,
};

/******************************************************************************
 * Register: UNIMAC_RDP_PAUSE_REFRESH_CTRL
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_PAUSE_REFRESH_CTRL_REG = 
{
    "PAUSE_REFRESH_CTRL",
#if RU_INCLUDE_DESC
    "PAUSE frame refresh timer control register",
    "",
#endif
    UNIMAC_RDP_PAUSE_REFRESH_CTRL_REG_OFFSET,
    0,
    0,
    882,
};

/******************************************************************************
 * Register: UNIMAC_RDP_FLUSH_CONTROL
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_FLUSH_CONTROL_REG = 
{
    "FLUSH_CONTROL",
#if RU_INCLUDE_DESC
    "Flush enable control register",
    "",
#endif
    UNIMAC_RDP_FLUSH_CONTROL_REG_OFFSET,
    0,
    0,
    883,
};

/******************************************************************************
 * Register: UNIMAC_RDP_RXFIFO_STAT
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_RXFIFO_STAT_REG = 
{
    "RXFIFO_STAT",
#if RU_INCLUDE_DESC
    "RXFIFO status register",
    "",
#endif
    UNIMAC_RDP_RXFIFO_STAT_REG_OFFSET,
    0,
    0,
    884,
};

/******************************************************************************
 * Register: UNIMAC_RDP_TXFIFO_STAT
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_TXFIFO_STAT_REG = 
{
    "TXFIFO_STAT",
#if RU_INCLUDE_DESC
    "TXFIFO status register",
    "",
#endif
    UNIMAC_RDP_TXFIFO_STAT_REG_OFFSET,
    0,
    0,
    885,
};

/******************************************************************************
 * Register: UNIMAC_RDP_MAC_PFC_CTRL
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_MAC_PFC_CTRL_REG = 
{
    "MAC_PFC_CTRL",
#if RU_INCLUDE_DESC
    "PFC control register",
    "",
#endif
    UNIMAC_RDP_MAC_PFC_CTRL_REG_OFFSET,
    0,
    0,
    886,
};

/******************************************************************************
 * Register: UNIMAC_RDP_MAC_PFC_REFRESH_CTRL
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_MAC_PFC_REFRESH_CTRL_REG = 
{
    "MAC_PFC_REFRESH_CTRL",
#if RU_INCLUDE_DESC
    "PFC refresh control register",
    "",
#endif
    UNIMAC_RDP_MAC_PFC_REFRESH_CTRL_REG_OFFSET,
    0,
    0,
    887,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GR64
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GR64_REG = 
{
    "GR64",
#if RU_INCLUDE_DESC
    "Receive 64B Frame Counter",
    "",
#endif
    UNIMAC_RDP_GR64_REG_OFFSET,
    0,
    0,
    888,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GR64_UPPER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GR64_UPPER_REG = 
{
    "GR64_UPPER",
#if RU_INCLUDE_DESC
    "RRFRG upper 8 bits",
    "",
#endif
    UNIMAC_RDP_GR64_UPPER_REG_OFFSET,
    0,
    0,
    889,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GR127
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GR127_REG = 
{
    "GR127",
#if RU_INCLUDE_DESC
    "Receive 65B to 127B Frame Counter",
    "",
#endif
    UNIMAC_RDP_GR127_REG_OFFSET,
    0,
    0,
    890,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GR127_UPPER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GR127_UPPER_REG = 
{
    "GR127_UPPER",
#if RU_INCLUDE_DESC
    "RRFRG upper 8 bits",
    "",
#endif
    UNIMAC_RDP_GR127_UPPER_REG_OFFSET,
    0,
    0,
    891,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GR255
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GR255_REG = 
{
    "GR255",
#if RU_INCLUDE_DESC
    "Receive 128B to 255B Frame Counter",
    "",
#endif
    UNIMAC_RDP_GR255_REG_OFFSET,
    0,
    0,
    892,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GR255_UPPER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GR255_UPPER_REG = 
{
    "GR255_UPPER",
#if RU_INCLUDE_DESC
    "RRFRG upper 8 bits",
    "",
#endif
    UNIMAC_RDP_GR255_UPPER_REG_OFFSET,
    0,
    0,
    893,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GR511
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GR511_REG = 
{
    "GR511",
#if RU_INCLUDE_DESC
    "Receive 256B to 511B Frame Counter",
    "",
#endif
    UNIMAC_RDP_GR511_REG_OFFSET,
    0,
    0,
    894,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GR511_UPPER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GR511_UPPER_REG = 
{
    "GR511_UPPER",
#if RU_INCLUDE_DESC
    "RRFRG upper 8 bits",
    "",
#endif
    UNIMAC_RDP_GR511_UPPER_REG_OFFSET,
    0,
    0,
    895,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GR1023
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GR1023_REG = 
{
    "GR1023",
#if RU_INCLUDE_DESC
    "Receive 512B to 1023B Frame Counter",
    "",
#endif
    UNIMAC_RDP_GR1023_REG_OFFSET,
    0,
    0,
    896,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GR1023_UPPER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GR1023_UPPER_REG = 
{
    "GR1023_UPPER",
#if RU_INCLUDE_DESC
    "RRFRG upper 8 bits",
    "",
#endif
    UNIMAC_RDP_GR1023_UPPER_REG_OFFSET,
    0,
    0,
    897,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GR1518
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GR1518_REG = 
{
    "GR1518",
#if RU_INCLUDE_DESC
    "Receive 1024B to 1518B Frame Counter",
    "",
#endif
    UNIMAC_RDP_GR1518_REG_OFFSET,
    0,
    0,
    898,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GR1518_UPPER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GR1518_UPPER_REG = 
{
    "GR1518_UPPER",
#if RU_INCLUDE_DESC
    "RRFRG upper 8 bits",
    "",
#endif
    UNIMAC_RDP_GR1518_UPPER_REG_OFFSET,
    0,
    0,
    899,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GRMGV
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GRMGV_REG = 
{
    "GRMGV",
#if RU_INCLUDE_DESC
    "Receive 1519B to 1522B Good VLAN Frame Counter",
    "",
#endif
    UNIMAC_RDP_GRMGV_REG_OFFSET,
    0,
    0,
    900,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GRMGV_UPPER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GRMGV_UPPER_REG = 
{
    "GRMGV_UPPER",
#if RU_INCLUDE_DESC
    "RRFRG upper 8 bits",
    "",
#endif
    UNIMAC_RDP_GRMGV_UPPER_REG_OFFSET,
    0,
    0,
    901,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GR2047
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GR2047_REG = 
{
    "GR2047",
#if RU_INCLUDE_DESC
    "Receive 1519B to 2047B Frame Counter",
    "",
#endif
    UNIMAC_RDP_GR2047_REG_OFFSET,
    0,
    0,
    902,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GR2047_UPPER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GR2047_UPPER_REG = 
{
    "GR2047_UPPER",
#if RU_INCLUDE_DESC
    "RRFRG upper 8 bits",
    "",
#endif
    UNIMAC_RDP_GR2047_UPPER_REG_OFFSET,
    0,
    0,
    903,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GR4095
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GR4095_REG = 
{
    "GR4095",
#if RU_INCLUDE_DESC
    "Receive 2048B to 4095B Frame Counter",
    "",
#endif
    UNIMAC_RDP_GR4095_REG_OFFSET,
    0,
    0,
    904,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GR4095_UPPER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GR4095_UPPER_REG = 
{
    "GR4095_UPPER",
#if RU_INCLUDE_DESC
    "RRFRG upper 8 bits",
    "",
#endif
    UNIMAC_RDP_GR4095_UPPER_REG_OFFSET,
    0,
    0,
    905,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GR9216
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GR9216_REG = 
{
    "GR9216",
#if RU_INCLUDE_DESC
    "Receive 4096B to 9216B Frame Counter",
    "",
#endif
    UNIMAC_RDP_GR9216_REG_OFFSET,
    0,
    0,
    906,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GR9216_UPPER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GR9216_UPPER_REG = 
{
    "GR9216_UPPER",
#if RU_INCLUDE_DESC
    "RRFRG upper 8 bits",
    "",
#endif
    UNIMAC_RDP_GR9216_UPPER_REG_OFFSET,
    0,
    0,
    907,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GRPKT
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GRPKT_REG = 
{
    "GRPKT",
#if RU_INCLUDE_DESC
    "Receive Packet Counter",
    "",
#endif
    UNIMAC_RDP_GRPKT_REG_OFFSET,
    0,
    0,
    908,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GRPKT_UPPER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GRPKT_UPPER_REG = 
{
    "GRPKT_UPPER",
#if RU_INCLUDE_DESC
    "RRFRG upper 8 bits",
    "",
#endif
    UNIMAC_RDP_GRPKT_UPPER_REG_OFFSET,
    0,
    0,
    909,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GRBYT
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GRBYT_REG = 
{
    "GRBYT",
#if RU_INCLUDE_DESC
    "Receive Byte Counter",
    "",
#endif
    UNIMAC_RDP_GRBYT_REG_OFFSET,
    0,
    0,
    910,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GRBYT_UPPER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GRBYT_UPPER_REG = 
{
    "GRBYT_UPPER",
#if RU_INCLUDE_DESC
    "RRBYT upper 16 bits",
    "",
#endif
    UNIMAC_RDP_GRBYT_UPPER_REG_OFFSET,
    0,
    0,
    911,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GRMCA
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GRMCA_REG = 
{
    "GRMCA",
#if RU_INCLUDE_DESC
    "Receive Multicast Frame Counter",
    "",
#endif
    UNIMAC_RDP_GRMCA_REG_OFFSET,
    0,
    0,
    912,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GRMCA_UPPER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GRMCA_UPPER_REG = 
{
    "GRMCA_UPPER",
#if RU_INCLUDE_DESC
    "RRFRG upper 8 bits",
    "",
#endif
    UNIMAC_RDP_GRMCA_UPPER_REG_OFFSET,
    0,
    0,
    913,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GRBCA
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GRBCA_REG = 
{
    "GRBCA",
#if RU_INCLUDE_DESC
    "Receive Broadcast Frame Counter",
    "",
#endif
    UNIMAC_RDP_GRBCA_REG_OFFSET,
    0,
    0,
    914,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GRBCA_UPPER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GRBCA_UPPER_REG = 
{
    "GRBCA_UPPER",
#if RU_INCLUDE_DESC
    "RRFRG upper 8 bits",
    "",
#endif
    UNIMAC_RDP_GRBCA_UPPER_REG_OFFSET,
    0,
    0,
    915,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GRFCS
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GRFCS_REG = 
{
    "GRFCS",
#if RU_INCLUDE_DESC
    "Receive FCS Error Counter",
    "",
#endif
    UNIMAC_RDP_GRFCS_REG_OFFSET,
    0,
    0,
    916,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GRFCS_UPPER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GRFCS_UPPER_REG = 
{
    "GRFCS_UPPER",
#if RU_INCLUDE_DESC
    "RRFRG upper 8 bits",
    "",
#endif
    UNIMAC_RDP_GRFCS_UPPER_REG_OFFSET,
    0,
    0,
    917,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GRXCF
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GRXCF_REG = 
{
    "GRXCF",
#if RU_INCLUDE_DESC
    "Receive Control Frame Packet Counter",
    "",
#endif
    UNIMAC_RDP_GRXCF_REG_OFFSET,
    0,
    0,
    918,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GRXCF_UPPER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GRXCF_UPPER_REG = 
{
    "GRXCF_UPPER",
#if RU_INCLUDE_DESC
    "RRFRG upper 8 bits",
    "",
#endif
    UNIMAC_RDP_GRXCF_UPPER_REG_OFFSET,
    0,
    0,
    919,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GRXPF
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GRXPF_REG = 
{
    "GRXPF",
#if RU_INCLUDE_DESC
    "Receive Pause Frame Packet Counter",
    "",
#endif
    UNIMAC_RDP_GRXPF_REG_OFFSET,
    0,
    0,
    920,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GRXPF_UPPER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GRXPF_UPPER_REG = 
{
    "GRXPF_UPPER",
#if RU_INCLUDE_DESC
    "RRFRG upper 8 bits",
    "",
#endif
    UNIMAC_RDP_GRXPF_UPPER_REG_OFFSET,
    0,
    0,
    921,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GRXUO
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GRXUO_REG = 
{
    "GRXUO",
#if RU_INCLUDE_DESC
    "Receive Unknown OP Code Packet Counter",
    "",
#endif
    UNIMAC_RDP_GRXUO_REG_OFFSET,
    0,
    0,
    922,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GRXUO_UPPER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GRXUO_UPPER_REG = 
{
    "GRXUO_UPPER",
#if RU_INCLUDE_DESC
    "RRFRG upper 8 bits",
    "",
#endif
    UNIMAC_RDP_GRXUO_UPPER_REG_OFFSET,
    0,
    0,
    923,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GRALN
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GRALN_REG = 
{
    "GRALN",
#if RU_INCLUDE_DESC
    "Receive Alignmenet Error Counter",
    "",
#endif
    UNIMAC_RDP_GRALN_REG_OFFSET,
    0,
    0,
    924,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GRALN_UPPER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GRALN_UPPER_REG = 
{
    "GRALN_UPPER",
#if RU_INCLUDE_DESC
    "RRFRG upper 8 bits",
    "",
#endif
    UNIMAC_RDP_GRALN_UPPER_REG_OFFSET,
    0,
    0,
    925,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GRFLR
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GRFLR_REG = 
{
    "GRFLR",
#if RU_INCLUDE_DESC
    "Receive Frame Length Out Of Range Counter",
    "",
#endif
    UNIMAC_RDP_GRFLR_REG_OFFSET,
    0,
    0,
    926,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GRFLR_UPPER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GRFLR_UPPER_REG = 
{
    "GRFLR_UPPER",
#if RU_INCLUDE_DESC
    "RRFRG upper 8 bits",
    "",
#endif
    UNIMAC_RDP_GRFLR_UPPER_REG_OFFSET,
    0,
    0,
    927,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GRCDE
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GRCDE_REG = 
{
    "GRCDE",
#if RU_INCLUDE_DESC
    "Receive Code Error Packet Counter",
    "",
#endif
    UNIMAC_RDP_GRCDE_REG_OFFSET,
    0,
    0,
    928,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GRCDE_UPPER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GRCDE_UPPER_REG = 
{
    "GRCDE_UPPER",
#if RU_INCLUDE_DESC
    "RRFRG upper 8 bits",
    "",
#endif
    UNIMAC_RDP_GRCDE_UPPER_REG_OFFSET,
    0,
    0,
    929,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GRFCR
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GRFCR_REG = 
{
    "GRFCR",
#if RU_INCLUDE_DESC
    "Receive Carrier Sense Error Packet Counter",
    "",
#endif
    UNIMAC_RDP_GRFCR_REG_OFFSET,
    0,
    0,
    930,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GRFCR_UPPER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GRFCR_UPPER_REG = 
{
    "GRFCR_UPPER",
#if RU_INCLUDE_DESC
    "RRFRG upper 8 bits",
    "",
#endif
    UNIMAC_RDP_GRFCR_UPPER_REG_OFFSET,
    0,
    0,
    931,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GROVR
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GROVR_REG = 
{
    "GROVR",
#if RU_INCLUDE_DESC
    "Receive Oversize Packet Counter",
    "",
#endif
    UNIMAC_RDP_GROVR_REG_OFFSET,
    0,
    0,
    932,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GROVR_UPPER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GROVR_UPPER_REG = 
{
    "GROVR_UPPER",
#if RU_INCLUDE_DESC
    "RRFRG upper 8 bits",
    "",
#endif
    UNIMAC_RDP_GROVR_UPPER_REG_OFFSET,
    0,
    0,
    933,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GRJBR
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GRJBR_REG = 
{
    "GRJBR",
#if RU_INCLUDE_DESC
    "Receive Jabber Counter",
    "",
#endif
    UNIMAC_RDP_GRJBR_REG_OFFSET,
    0,
    0,
    934,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GRJBR_UPPER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GRJBR_UPPER_REG = 
{
    "GRJBR_UPPER",
#if RU_INCLUDE_DESC
    "RRFRG upper 8 bits",
    "",
#endif
    UNIMAC_RDP_GRJBR_UPPER_REG_OFFSET,
    0,
    0,
    935,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GRMTUE
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GRMTUE_REG = 
{
    "GRMTUE",
#if RU_INCLUDE_DESC
    "Receive MTU Error Packet Counter",
    "",
#endif
    UNIMAC_RDP_GRMTUE_REG_OFFSET,
    0,
    0,
    936,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GRMTUE_UPPER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GRMTUE_UPPER_REG = 
{
    "GRMTUE_UPPER",
#if RU_INCLUDE_DESC
    "RRFRG upper 8 bits",
    "",
#endif
    UNIMAC_RDP_GRMTUE_UPPER_REG_OFFSET,
    0,
    0,
    937,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GRPOK
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GRPOK_REG = 
{
    "GRPOK",
#if RU_INCLUDE_DESC
    "Receive Good Packet Counter",
    "",
#endif
    UNIMAC_RDP_GRPOK_REG_OFFSET,
    0,
    0,
    938,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GRPOK_UPPER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GRPOK_UPPER_REG = 
{
    "GRPOK_UPPER",
#if RU_INCLUDE_DESC
    "RRFRG upper 8 bits",
    "",
#endif
    UNIMAC_RDP_GRPOK_UPPER_REG_OFFSET,
    0,
    0,
    939,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GRUC
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GRUC_REG = 
{
    "GRUC",
#if RU_INCLUDE_DESC
    "Receive Unicast Packet Counter",
    "",
#endif
    UNIMAC_RDP_GRUC_REG_OFFSET,
    0,
    0,
    940,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GRUC_UPPER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GRUC_UPPER_REG = 
{
    "GRUC_UPPER",
#if RU_INCLUDE_DESC
    "RRFRG upper 8 bits",
    "",
#endif
    UNIMAC_RDP_GRUC_UPPER_REG_OFFSET,
    0,
    0,
    941,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GRPPP
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GRPPP_REG = 
{
    "GRPPP",
#if RU_INCLUDE_DESC
    "Receive PPP Packet Counter",
    "",
#endif
    UNIMAC_RDP_GRPPP_REG_OFFSET,
    0,
    0,
    942,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GRPPP_UPPER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GRPPP_UPPER_REG = 
{
    "GRPPP_UPPER",
#if RU_INCLUDE_DESC
    "RRFRG upper 8 bits",
    "",
#endif
    UNIMAC_RDP_GRPPP_UPPER_REG_OFFSET,
    0,
    0,
    943,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GRCRC
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GRCRC_REG = 
{
    "GRCRC",
#if RU_INCLUDE_DESC
    "Receive CRC Match Packet Counter",
    "",
#endif
    UNIMAC_RDP_GRCRC_REG_OFFSET,
    0,
    0,
    944,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GRCRC_UPPER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GRCRC_UPPER_REG = 
{
    "GRCRC_UPPER",
#if RU_INCLUDE_DESC
    "RRFRG upper 8 bits",
    "",
#endif
    UNIMAC_RDP_GRCRC_UPPER_REG_OFFSET,
    0,
    0,
    945,
};

/******************************************************************************
 * Register: UNIMAC_RDP_TR64
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_TR64_REG = 
{
    "TR64",
#if RU_INCLUDE_DESC
    "Transmit 64B Frame Counter",
    "",
#endif
    UNIMAC_RDP_TR64_REG_OFFSET,
    0,
    0,
    946,
};

/******************************************************************************
 * Register: UNIMAC_RDP_TR64_UPPER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_TR64_UPPER_REG = 
{
    "TR64_UPPER",
#if RU_INCLUDE_DESC
    "RRFRG upper 8 bits",
    "",
#endif
    UNIMAC_RDP_TR64_UPPER_REG_OFFSET,
    0,
    0,
    947,
};

/******************************************************************************
 * Register: UNIMAC_RDP_TR127
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_TR127_REG = 
{
    "TR127",
#if RU_INCLUDE_DESC
    "Transmit 65B to 127B Frame Counter",
    "",
#endif
    UNIMAC_RDP_TR127_REG_OFFSET,
    0,
    0,
    948,
};

/******************************************************************************
 * Register: UNIMAC_RDP_TR127_UPPER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_TR127_UPPER_REG = 
{
    "TR127_UPPER",
#if RU_INCLUDE_DESC
    "RRFRG upper 8 bits",
    "",
#endif
    UNIMAC_RDP_TR127_UPPER_REG_OFFSET,
    0,
    0,
    949,
};

/******************************************************************************
 * Register: UNIMAC_RDP_TR255
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_TR255_REG = 
{
    "TR255",
#if RU_INCLUDE_DESC
    "Transmit 128B to 255B Frame Counter",
    "",
#endif
    UNIMAC_RDP_TR255_REG_OFFSET,
    0,
    0,
    950,
};

/******************************************************************************
 * Register: UNIMAC_RDP_TR255_UPPER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_TR255_UPPER_REG = 
{
    "TR255_UPPER",
#if RU_INCLUDE_DESC
    "RRFRG upper 8 bits",
    "",
#endif
    UNIMAC_RDP_TR255_UPPER_REG_OFFSET,
    0,
    0,
    951,
};

/******************************************************************************
 * Register: UNIMAC_RDP_TR511
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_TR511_REG = 
{
    "TR511",
#if RU_INCLUDE_DESC
    "Transmit 256B to 511B Frame Counter",
    "",
#endif
    UNIMAC_RDP_TR511_REG_OFFSET,
    0,
    0,
    952,
};

/******************************************************************************
 * Register: UNIMAC_RDP_TR511_UPPER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_TR511_UPPER_REG = 
{
    "TR511_UPPER",
#if RU_INCLUDE_DESC
    "RRFRG upper 8 bits",
    "",
#endif
    UNIMAC_RDP_TR511_UPPER_REG_OFFSET,
    0,
    0,
    953,
};

/******************************************************************************
 * Register: UNIMAC_RDP_TR1023
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_TR1023_REG = 
{
    "TR1023",
#if RU_INCLUDE_DESC
    "Transmit 512B to 1023B Frame Counter",
    "",
#endif
    UNIMAC_RDP_TR1023_REG_OFFSET,
    0,
    0,
    954,
};

/******************************************************************************
 * Register: UNIMAC_RDP_TR1023_UPPER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_TR1023_UPPER_REG = 
{
    "TR1023_UPPER",
#if RU_INCLUDE_DESC
    "RRFRG upper 8 bits",
    "",
#endif
    UNIMAC_RDP_TR1023_UPPER_REG_OFFSET,
    0,
    0,
    955,
};

/******************************************************************************
 * Register: UNIMAC_RDP_TR1518
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_TR1518_REG = 
{
    "TR1518",
#if RU_INCLUDE_DESC
    "Transmit 1024B to 1518B Frame Counter",
    "",
#endif
    UNIMAC_RDP_TR1518_REG_OFFSET,
    0,
    0,
    956,
};

/******************************************************************************
 * Register: UNIMAC_RDP_TR1518_UPPER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_TR1518_UPPER_REG = 
{
    "TR1518_UPPER",
#if RU_INCLUDE_DESC
    "RRFRG upper 8 bits",
    "",
#endif
    UNIMAC_RDP_TR1518_UPPER_REG_OFFSET,
    0,
    0,
    957,
};

/******************************************************************************
 * Register: UNIMAC_RDP_TRMGV
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_TRMGV_REG = 
{
    "TRMGV",
#if RU_INCLUDE_DESC
    "Transmit 1519B to 1522B Good VLAN Frame Counter",
    "",
#endif
    UNIMAC_RDP_TRMGV_REG_OFFSET,
    0,
    0,
    958,
};

/******************************************************************************
 * Register: UNIMAC_RDP_TRMGV_UPPER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_TRMGV_UPPER_REG = 
{
    "TRMGV_UPPER",
#if RU_INCLUDE_DESC
    "RRFRG upper 8 bits",
    "",
#endif
    UNIMAC_RDP_TRMGV_UPPER_REG_OFFSET,
    0,
    0,
    959,
};

/******************************************************************************
 * Register: UNIMAC_RDP_TR2047
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_TR2047_REG = 
{
    "TR2047",
#if RU_INCLUDE_DESC
    "Transmit 1519B to 2047B Frame Counter",
    "",
#endif
    UNIMAC_RDP_TR2047_REG_OFFSET,
    0,
    0,
    960,
};

/******************************************************************************
 * Register: UNIMAC_RDP_TR2047_UPPER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_TR2047_UPPER_REG = 
{
    "TR2047_UPPER",
#if RU_INCLUDE_DESC
    "RRFRG upper 8 bits",
    "",
#endif
    UNIMAC_RDP_TR2047_UPPER_REG_OFFSET,
    0,
    0,
    961,
};

/******************************************************************************
 * Register: UNIMAC_RDP_TR4095
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_TR4095_REG = 
{
    "TR4095",
#if RU_INCLUDE_DESC
    "Transmit 2048B to 4095B Frame Counter",
    "",
#endif
    UNIMAC_RDP_TR4095_REG_OFFSET,
    0,
    0,
    962,
};

/******************************************************************************
 * Register: UNIMAC_RDP_TR4095_UPPER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_TR4095_UPPER_REG = 
{
    "TR4095_UPPER",
#if RU_INCLUDE_DESC
    "RRFRG upper 8 bits",
    "",
#endif
    UNIMAC_RDP_TR4095_UPPER_REG_OFFSET,
    0,
    0,
    963,
};

/******************************************************************************
 * Register: UNIMAC_RDP_TR9216
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_TR9216_REG = 
{
    "TR9216",
#if RU_INCLUDE_DESC
    "Transmit 4096B to 9216B Frame Counter",
    "",
#endif
    UNIMAC_RDP_TR9216_REG_OFFSET,
    0,
    0,
    964,
};

/******************************************************************************
 * Register: UNIMAC_RDP_TR9216_UPPER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_TR9216_UPPER_REG = 
{
    "TR9216_UPPER",
#if RU_INCLUDE_DESC
    "RRFRG upper 8 bits",
    "",
#endif
    UNIMAC_RDP_TR9216_UPPER_REG_OFFSET,
    0,
    0,
    965,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GTPKT
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GTPKT_REG = 
{
    "GTPKT",
#if RU_INCLUDE_DESC
    "Transmit Packet Counter",
    "",
#endif
    UNIMAC_RDP_GTPKT_REG_OFFSET,
    0,
    0,
    966,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GTPKT_UPPER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GTPKT_UPPER_REG = 
{
    "GTPKT_UPPER",
#if RU_INCLUDE_DESC
    "RRFRG upper 8 bits",
    "",
#endif
    UNIMAC_RDP_GTPKT_UPPER_REG_OFFSET,
    0,
    0,
    967,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GTMCA
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GTMCA_REG = 
{
    "GTMCA",
#if RU_INCLUDE_DESC
    "Transmit Multicast Packet Counter",
    "",
#endif
    UNIMAC_RDP_GTMCA_REG_OFFSET,
    0,
    0,
    968,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GTMCA_UPPER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GTMCA_UPPER_REG = 
{
    "GTMCA_UPPER",
#if RU_INCLUDE_DESC
    "RRFRG upper 8 bits",
    "",
#endif
    UNIMAC_RDP_GTMCA_UPPER_REG_OFFSET,
    0,
    0,
    969,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GTBCA
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GTBCA_REG = 
{
    "GTBCA",
#if RU_INCLUDE_DESC
    "Transmit Broadcast Packet Counter",
    "",
#endif
    UNIMAC_RDP_GTBCA_REG_OFFSET,
    0,
    0,
    970,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GTBCA_UPPER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GTBCA_UPPER_REG = 
{
    "GTBCA_UPPER",
#if RU_INCLUDE_DESC
    "RRFRG upper 8 bits",
    "",
#endif
    UNIMAC_RDP_GTBCA_UPPER_REG_OFFSET,
    0,
    0,
    971,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GTXPF
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GTXPF_REG = 
{
    "GTXPF",
#if RU_INCLUDE_DESC
    "Transmit Pause Frame Packet Counter",
    "",
#endif
    UNIMAC_RDP_GTXPF_REG_OFFSET,
    0,
    0,
    972,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GTXPF_UPPER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GTXPF_UPPER_REG = 
{
    "GTXPF_UPPER",
#if RU_INCLUDE_DESC
    "RRFRG upper 8 bits",
    "",
#endif
    UNIMAC_RDP_GTXPF_UPPER_REG_OFFSET,
    0,
    0,
    973,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GTXCF
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GTXCF_REG = 
{
    "GTXCF",
#if RU_INCLUDE_DESC
    "Transmit Control Frame Packet Counter",
    "",
#endif
    UNIMAC_RDP_GTXCF_REG_OFFSET,
    0,
    0,
    974,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GTXCF_UPPER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GTXCF_UPPER_REG = 
{
    "GTXCF_UPPER",
#if RU_INCLUDE_DESC
    "RRFRG upper 8 bits",
    "",
#endif
    UNIMAC_RDP_GTXCF_UPPER_REG_OFFSET,
    0,
    0,
    975,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GTFCS
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GTFCS_REG = 
{
    "GTFCS",
#if RU_INCLUDE_DESC
    "Transmit FCS Error Counter",
    "",
#endif
    UNIMAC_RDP_GTFCS_REG_OFFSET,
    0,
    0,
    976,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GTFCS_UPPER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GTFCS_UPPER_REG = 
{
    "GTFCS_UPPER",
#if RU_INCLUDE_DESC
    "RRFRG upper 8 bits",
    "",
#endif
    UNIMAC_RDP_GTFCS_UPPER_REG_OFFSET,
    0,
    0,
    977,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GTOVR
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GTOVR_REG = 
{
    "GTOVR",
#if RU_INCLUDE_DESC
    "Transmit Oversize Packet Counter",
    "",
#endif
    UNIMAC_RDP_GTOVR_REG_OFFSET,
    0,
    0,
    978,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GTOVR_UPPER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GTOVR_UPPER_REG = 
{
    "GTOVR_UPPER",
#if RU_INCLUDE_DESC
    "RRFRG upper 8 bits",
    "",
#endif
    UNIMAC_RDP_GTOVR_UPPER_REG_OFFSET,
    0,
    0,
    979,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GTDRF
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GTDRF_REG = 
{
    "GTDRF",
#if RU_INCLUDE_DESC
    "Transmit Deferral Packet Counter",
    "",
#endif
    UNIMAC_RDP_GTDRF_REG_OFFSET,
    0,
    0,
    980,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GTDRF_UPPER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GTDRF_UPPER_REG = 
{
    "GTDRF_UPPER",
#if RU_INCLUDE_DESC
    "RRFRG upper 8 bits",
    "",
#endif
    UNIMAC_RDP_GTDRF_UPPER_REG_OFFSET,
    0,
    0,
    981,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GTEDF
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GTEDF_REG = 
{
    "GTEDF",
#if RU_INCLUDE_DESC
    "Transmit Excessive Deferral Packet Counter",
    "",
#endif
    UNIMAC_RDP_GTEDF_REG_OFFSET,
    0,
    0,
    982,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GTEDF_UPPER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GTEDF_UPPER_REG = 
{
    "GTEDF_UPPER",
#if RU_INCLUDE_DESC
    "RRFRG upper 8 bits",
    "",
#endif
    UNIMAC_RDP_GTEDF_UPPER_REG_OFFSET,
    0,
    0,
    983,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GTSCL
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GTSCL_REG = 
{
    "GTSCL",
#if RU_INCLUDE_DESC
    "Transmit Single Collision Packet Counter",
    "",
#endif
    UNIMAC_RDP_GTSCL_REG_OFFSET,
    0,
    0,
    984,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GTSCL_UPPER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GTSCL_UPPER_REG = 
{
    "GTSCL_UPPER",
#if RU_INCLUDE_DESC
    "RRFRG upper 8 bits",
    "",
#endif
    UNIMAC_RDP_GTSCL_UPPER_REG_OFFSET,
    0,
    0,
    985,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GTMCL
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GTMCL_REG = 
{
    "GTMCL",
#if RU_INCLUDE_DESC
    "Transmit Multiple Collision Packet Counter",
    "",
#endif
    UNIMAC_RDP_GTMCL_REG_OFFSET,
    0,
    0,
    986,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GTMCL_UPPER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GTMCL_UPPER_REG = 
{
    "GTMCL_UPPER",
#if RU_INCLUDE_DESC
    "RRFRG upper 8 bits",
    "",
#endif
    UNIMAC_RDP_GTMCL_UPPER_REG_OFFSET,
    0,
    0,
    987,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GTLCL
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GTLCL_REG = 
{
    "GTLCL",
#if RU_INCLUDE_DESC
    "Transmit Late Collision Packet Counter",
    "",
#endif
    UNIMAC_RDP_GTLCL_REG_OFFSET,
    0,
    0,
    988,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GTLCL_UPPER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GTLCL_UPPER_REG = 
{
    "GTLCL_UPPER",
#if RU_INCLUDE_DESC
    "RRFRG upper 8 bits",
    "",
#endif
    UNIMAC_RDP_GTLCL_UPPER_REG_OFFSET,
    0,
    0,
    989,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GTXCL
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GTXCL_REG = 
{
    "GTXCL",
#if RU_INCLUDE_DESC
    "Transmit Excessive Collision Packet Counter",
    "",
#endif
    UNIMAC_RDP_GTXCL_REG_OFFSET,
    0,
    0,
    990,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GTXCL_UPPER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GTXCL_UPPER_REG = 
{
    "GTXCL_UPPER",
#if RU_INCLUDE_DESC
    "RRFRG upper 8 bits",
    "",
#endif
    UNIMAC_RDP_GTXCL_UPPER_REG_OFFSET,
    0,
    0,
    991,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GTFRG
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GTFRG_REG = 
{
    "GTFRG",
#if RU_INCLUDE_DESC
    "Transmit Fragments Packet Counter",
    "",
#endif
    UNIMAC_RDP_GTFRG_REG_OFFSET,
    0,
    0,
    992,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GTFRG_UPPER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GTFRG_UPPER_REG = 
{
    "GTFRG_UPPER",
#if RU_INCLUDE_DESC
    "RRFRG upper 8 bits",
    "",
#endif
    UNIMAC_RDP_GTFRG_UPPER_REG_OFFSET,
    0,
    0,
    993,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GTNCL
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GTNCL_REG = 
{
    "GTNCL",
#if RU_INCLUDE_DESC
    "Transmit Total Collision Counter",
    "",
#endif
    UNIMAC_RDP_GTNCL_REG_OFFSET,
    0,
    0,
    994,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GTNCL_UPPER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GTNCL_UPPER_REG = 
{
    "GTNCL_UPPER",
#if RU_INCLUDE_DESC
    "RRFRG upper 8 bits",
    "",
#endif
    UNIMAC_RDP_GTNCL_UPPER_REG_OFFSET,
    0,
    0,
    995,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GTJBR
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GTJBR_REG = 
{
    "GTJBR",
#if RU_INCLUDE_DESC
    "Transmit Jabber Counter",
    "",
#endif
    UNIMAC_RDP_GTJBR_REG_OFFSET,
    0,
    0,
    996,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GTJBR_UPPER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GTJBR_UPPER_REG = 
{
    "GTJBR_UPPER",
#if RU_INCLUDE_DESC
    "RRFRG upper 8 bits",
    "",
#endif
    UNIMAC_RDP_GTJBR_UPPER_REG_OFFSET,
    0,
    0,
    997,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GTBYT
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GTBYT_REG = 
{
    "GTBYT",
#if RU_INCLUDE_DESC
    "Transmit Byte Counter",
    "",
#endif
    UNIMAC_RDP_GTBYT_REG_OFFSET,
    0,
    0,
    998,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GTBYT_UPPER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GTBYT_UPPER_REG = 
{
    "GTBYT_UPPER",
#if RU_INCLUDE_DESC
    "RRBYT upper 16 bits",
    "",
#endif
    UNIMAC_RDP_GTBYT_UPPER_REG_OFFSET,
    0,
    0,
    999,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GTPOK
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GTPOK_REG = 
{
    "GTPOK",
#if RU_INCLUDE_DESC
    "Transmit Good Packet Counter",
    "",
#endif
    UNIMAC_RDP_GTPOK_REG_OFFSET,
    0,
    0,
    1000,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GTPOK_UPPER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GTPOK_UPPER_REG = 
{
    "GTPOK_UPPER",
#if RU_INCLUDE_DESC
    "RRFRG upper 8 bits",
    "",
#endif
    UNIMAC_RDP_GTPOK_UPPER_REG_OFFSET,
    0,
    0,
    1001,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GTUC
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GTUC_REG = 
{
    "GTUC",
#if RU_INCLUDE_DESC
    "Transmit Unicast Packet Counter",
    "",
#endif
    UNIMAC_RDP_GTUC_REG_OFFSET,
    0,
    0,
    1002,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GTUC_UPPER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GTUC_UPPER_REG = 
{
    "GTUC_UPPER",
#if RU_INCLUDE_DESC
    "RRFRG upper 8 bits",
    "",
#endif
    UNIMAC_RDP_GTUC_UPPER_REG_OFFSET,
    0,
    0,
    1003,
};

/******************************************************************************
 * Register: UNIMAC_RDP_RRPKT
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_RRPKT_REG = 
{
    "RRPKT",
#if RU_INCLUDE_DESC
    "Receive RUNT Packet Counter",
    "",
#endif
    UNIMAC_RDP_RRPKT_REG_OFFSET,
    0,
    0,
    1004,
};

/******************************************************************************
 * Register: UNIMAC_RDP_RRPKT_UPPER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_RRPKT_UPPER_REG = 
{
    "RRPKT_UPPER",
#if RU_INCLUDE_DESC
    "RRFRG upper 8 bits",
    "",
#endif
    UNIMAC_RDP_RRPKT_UPPER_REG_OFFSET,
    0,
    0,
    1005,
};

/******************************************************************************
 * Register: UNIMAC_RDP_RRUND
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_RRUND_REG = 
{
    "RRUND",
#if RU_INCLUDE_DESC
    "Receive RUNT Packet and Contain a Valid FCS",
    "",
#endif
    UNIMAC_RDP_RRUND_REG_OFFSET,
    0,
    0,
    1006,
};

/******************************************************************************
 * Register: UNIMAC_RDP_RRUND_UPPER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_RRUND_UPPER_REG = 
{
    "RRUND_UPPER",
#if RU_INCLUDE_DESC
    "RRFRG upper 8 bits",
    "",
#endif
    UNIMAC_RDP_RRUND_UPPER_REG_OFFSET,
    0,
    0,
    1007,
};

/******************************************************************************
 * Register: UNIMAC_RDP_RRFRG
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_RRFRG_REG = 
{
    "RRFRG",
#if RU_INCLUDE_DESC
    "Receive RUNT Packet and Contain Invalid FCS or Alignment Error",
    "",
#endif
    UNIMAC_RDP_RRFRG_REG_OFFSET,
    0,
    0,
    1008,
};

/******************************************************************************
 * Register: UNIMAC_RDP_RRFRG_UPPER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_RRFRG_UPPER_REG = 
{
    "RRFRG_UPPER",
#if RU_INCLUDE_DESC
    "RRFRG upper 8 bits",
    "",
#endif
    UNIMAC_RDP_RRFRG_UPPER_REG_OFFSET,
    0,
    0,
    1009,
};

/******************************************************************************
 * Register: UNIMAC_RDP_RRBYT
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_RRBYT_REG = 
{
    "RRBYT",
#if RU_INCLUDE_DESC
    "Receive RUNT Packet Byte Counter",
    "",
#endif
    UNIMAC_RDP_RRBYT_REG_OFFSET,
    0,
    0,
    1010,
};

/******************************************************************************
 * Register: UNIMAC_RDP_RRBYT_UPPER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_RRBYT_UPPER_REG = 
{
    "RRBYT_UPPER",
#if RU_INCLUDE_DESC
    "RRBYT upper 16 bits",
    "",
#endif
    UNIMAC_RDP_RRBYT_UPPER_REG_OFFSET,
    0,
    0,
    1011,
};

/******************************************************************************
 * Register: UNIMAC_RDP_MIB_CNTRL
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_MIB_CNTRL_REG = 
{
    "MIB_CNTRL",
#if RU_INCLUDE_DESC
    "MIB Control Register",
    "",
#endif
    UNIMAC_RDP_MIB_CNTRL_REG_OFFSET,
    0,
    0,
    1012,
};

/******************************************************************************
 * Register: UNIMAC_RDP_MIB_READ_DATA
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_MIB_READ_DATA_REG = 
{
    "MIB_READ_DATA",
#if RU_INCLUDE_DESC
    "MIB write data",
    "",
#endif
    UNIMAC_RDP_MIB_READ_DATA_REG_OFFSET,
    0,
    0,
    1013,
};

/******************************************************************************
 * Register: UNIMAC_RDP_MIB_WRITE_DATA
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_MIB_WRITE_DATA_REG = 
{
    "MIB_WRITE_DATA",
#if RU_INCLUDE_DESC
    "MIB write data",
    "",
#endif
    UNIMAC_RDP_MIB_WRITE_DATA_REG_OFFSET,
    0,
    0,
    1014,
};

/******************************************************************************
 * Register: UNIMAC_RDP_PSW_MS
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_PSW_MS_REG = 
{
    "PSW_MS",
#if RU_INCLUDE_DESC
    "Magic Packet Optional Password bytes 0-1",
    "",
#endif
    UNIMAC_RDP_PSW_MS_REG_OFFSET,
    0,
    0,
    1015,
};

/******************************************************************************
 * Register: UNIMAC_RDP_PSW_LS
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_PSW_LS_REG = 
{
    "PSW_LS",
#if RU_INCLUDE_DESC
    "Magic Packet Optional Password bytes 2-5",
    "",
#endif
    UNIMAC_RDP_PSW_LS_REG_OFFSET,
    0,
    0,
    1016,
};

/******************************************************************************
 * Register: UNIMAC_RDP_CONTROL
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_CONTROL_REG = 
{
    "CONTROL",
#if RU_INCLUDE_DESC
    "XIB Control Register",
    "",
#endif
    UNIMAC_RDP_CONTROL_REG_OFFSET,
    0,
    0,
    1017,
};

/******************************************************************************
 * Register: UNIMAC_RDP_EXTENDED_CONTROL
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_EXTENDED_CONTROL_REG = 
{
    "EXTENDED_CONTROL",
#if RU_INCLUDE_DESC
    "XIB Extended Control Register",
    "",
#endif
    UNIMAC_RDP_EXTENDED_CONTROL_REG_OFFSET,
    0,
    0,
    1018,
};

/******************************************************************************
 * Register: UNIMAC_RDP_TX_IDLE_STUFFING_CONTROL
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_TX_IDLE_STUFFING_CONTROL_REG = 
{
    "TX_IDLE_STUFFING_CONTROL",
#if RU_INCLUDE_DESC
    "XIB Tx Idle Stuffing Control Register",
    "",
#endif
    UNIMAC_RDP_TX_IDLE_STUFFING_CONTROL_REG_OFFSET,
    0,
    0,
    1019,
};

/******************************************************************************
 * Register: UNIMAC_RDP_ACTUAL_DATA_RATE
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_ACTUAL_DATA_RATE_REG = 
{
    "ACTUAL_DATA_RATE",
#if RU_INCLUDE_DESC
    "XIB Actual Data Rate Register",
    "",
#endif
    UNIMAC_RDP_ACTUAL_DATA_RATE_REG_OFFSET,
    0,
    0,
    1020,
};

/******************************************************************************
 * Register: UNIMAC_RDP_GMII_CLOCK_SWALLOWER_CONTROL
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_GMII_CLOCK_SWALLOWER_CONTROL_REG = 
{
    "GMII_CLOCK_SWALLOWER_CONTROL",
#if RU_INCLUDE_DESC
    "XIB GMII Clock Swallower Control Register",
    "",
#endif
    UNIMAC_RDP_GMII_CLOCK_SWALLOWER_CONTROL_REG_OFFSET,
    0,
    0,
    1021,
};

/******************************************************************************
 * Register: UNIMAC_RDP_XGMII_DATA_RATE_STATUS
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_XGMII_DATA_RATE_STATUS_REG = 
{
    "XGMII_DATA_RATE_STATUS",
#if RU_INCLUDE_DESC
    "XIB XGMII Data Rate Status Register",
    "",
#endif
    UNIMAC_RDP_XGMII_DATA_RATE_STATUS_REG_OFFSET,
    0,
    0,
    1022,
};

/******************************************************************************
 * Register: UNIMAC_RDP_STATUS
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_STATUS_REG = 
{
    "STATUS",
#if RU_INCLUDE_DESC
    "XIB Status Register",
    "",
#endif
    UNIMAC_RDP_STATUS_REG_OFFSET,
    0,
    0,
    1023,
};

/******************************************************************************
 * Register: UNIMAC_RDP_RX_DISCARD_PACKET_COUNTER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_RX_DISCARD_PACKET_COUNTER_REG = 
{
    "RX_DISCARD_PACKET_COUNTER",
#if RU_INCLUDE_DESC
    "XIB Receive Discard Packet Counter Register",
    "",
#endif
    UNIMAC_RDP_RX_DISCARD_PACKET_COUNTER_REG_OFFSET,
    0,
    0,
    1024,
};

/******************************************************************************
 * Register: UNIMAC_RDP_TX_DISCARD_PACKET_COUNTER
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_TX_DISCARD_PACKET_COUNTER_REG = 
{
    "TX_DISCARD_PACKET_COUNTER",
#if RU_INCLUDE_DESC
    "XIB Transmit Discard Packet Counter Register",
    "",
#endif
    UNIMAC_RDP_TX_DISCARD_PACKET_COUNTER_REG_OFFSET,
    0,
    0,
    1025,
};

/******************************************************************************
 * Register: UNIMAC_RDP_REV
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_REV_REG = 
{
    "REV",
#if RU_INCLUDE_DESC
    "XUMAC Revision Register",
    "",
#endif
    UNIMAC_RDP_REV_REG_OFFSET,
    0,
    0,
    1026,
};

/******************************************************************************
 * Register: UNIMAC_RDP_UMAC_RXERR_MASK
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_UMAC_RXERR_MASK_REG = 
{
    "UMAC_RXERR_MASK",
#if RU_INCLUDE_DESC
    "UniMAC RXERR Mask Register",
    "",
#endif
    UNIMAC_RDP_UMAC_RXERR_MASK_REG_OFFSET,
    0,
    0,
    1027,
};

/******************************************************************************
 * Register: UNIMAC_RDP_MIB_MAX_PKT_SIZE
 ******************************************************************************/
const ru_reg_rec UNIMAC_RDP_MIB_MAX_PKT_SIZE_REG = 
{
    "MIB_MAX_PKT_SIZE",
#if RU_INCLUDE_DESC
    "MIB Max Packet Size Register",
    "",
#endif
    UNIMAC_RDP_MIB_MAX_PKT_SIZE_REG_OFFSET,
    0,
    0,
    1028,
};

/******************************************************************************
 * Block: UNIMAC_RDP
 ******************************************************************************/
static const ru_reg_rec *UNIMAC_RDP_REGS[] =
{
    &UNIMAC_RDP_IPG_HD_BKP_CNTL_REG,
    &UNIMAC_RDP_COMMAND_CONFIG_REG,
    &UNIMAC_RDP_MAC_0_REG,
    &UNIMAC_RDP_MAC_1_REG,
    &UNIMAC_RDP_FRM_LENGTH_REG,
    &UNIMAC_RDP_PAUSE_QUANT_REG,
    &UNIMAC_RDP_TX_TS_SEQ_ID_REG,
    &UNIMAC_RDP_SFD_OFFSET_REG,
    &UNIMAC_RDP_MAC_MODE_REG,
    &UNIMAC_RDP_TAG_0_REG,
    &UNIMAC_RDP_TAG_1_REG,
    &UNIMAC_RDP_RX_PAUSE_QUANTA_SCALE_REG,
    &UNIMAC_RDP_TX_PREAMBLE_REG,
    &UNIMAC_RDP_TX_IPG_LENGTH_REG,
    &UNIMAC_RDP_PFC_XOFF_TIMER_REG,
    &UNIMAC_RDP_UMAC_EEE_CTRL_REG,
    &UNIMAC_RDP_MII_EEE_DELAY_ENTRY_TIMER_REG,
    &UNIMAC_RDP_GMII_EEE_DELAY_ENTRY_TIMER_REG,
    &UNIMAC_RDP_UMAC_EEE_REF_COUNT_REG,
    &UNIMAC_RDP_UMAC_TIMESTAMP_ADJUST_REG,
    &UNIMAC_RDP_UMAC_RX_PKT_DROP_STATUS_REG,
    &UNIMAC_RDP_UMAC_SYMMETRIC_IDLE_THRESHOLD_REG,
    &UNIMAC_RDP_MII_EEE_WAKE_TIMER_REG,
    &UNIMAC_RDP_GMII_EEE_WAKE_TIMER_REG,
    &UNIMAC_RDP_UMAC_REV_ID_REG,
    &UNIMAC_RDP_GMII_2P5G_EEE_DELAY_ENTRY_TIMER_REG,
    &UNIMAC_RDP_GMII_5G_EEE_DELAY_ENTRY_TIMER_REG,
    &UNIMAC_RDP_GMII_10G_EEE_DELAY_ENTRY_TIMER_REG,
    &UNIMAC_RDP_GMII_2P5G_EEE_WAKE_TIMER_REG,
    &UNIMAC_RDP_GMII_5G_EEE_WAKE_TIMER_REG,
    &UNIMAC_RDP_GMII_10G_EEE_WAKE_TIMER_REG,
    &UNIMAC_RDP_ACTIVE_EEE_DELAY_ENTRY_TIMER_REG,
    &UNIMAC_RDP_ACTIVE_EEE_WAKE_TIMER_REG,
    &UNIMAC_RDP_MAC_PFC_TYPE_REG,
    &UNIMAC_RDP_MAC_PFC_OPCODE_REG,
    &UNIMAC_RDP_MAC_PFC_DA_0_REG,
    &UNIMAC_RDP_MAC_PFC_DA_1_REG,
    &UNIMAC_RDP_MACSEC_PROG_TX_CRC_REG,
    &UNIMAC_RDP_MACSEC_CNTRL_REG,
    &UNIMAC_RDP_TS_STATUS_REG,
    &UNIMAC_RDP_TX_TS_DATA_REG,
    &UNIMAC_RDP_PAUSE_REFRESH_CTRL_REG,
    &UNIMAC_RDP_FLUSH_CONTROL_REG,
    &UNIMAC_RDP_RXFIFO_STAT_REG,
    &UNIMAC_RDP_TXFIFO_STAT_REG,
    &UNIMAC_RDP_MAC_PFC_CTRL_REG,
    &UNIMAC_RDP_MAC_PFC_REFRESH_CTRL_REG,
    &UNIMAC_RDP_GR64_REG,
    &UNIMAC_RDP_GR64_UPPER_REG,
    &UNIMAC_RDP_GR127_REG,
    &UNIMAC_RDP_GR127_UPPER_REG,
    &UNIMAC_RDP_GR255_REG,
    &UNIMAC_RDP_GR255_UPPER_REG,
    &UNIMAC_RDP_GR511_REG,
    &UNIMAC_RDP_GR511_UPPER_REG,
    &UNIMAC_RDP_GR1023_REG,
    &UNIMAC_RDP_GR1023_UPPER_REG,
    &UNIMAC_RDP_GR1518_REG,
    &UNIMAC_RDP_GR1518_UPPER_REG,
    &UNIMAC_RDP_GRMGV_REG,
    &UNIMAC_RDP_GRMGV_UPPER_REG,
    &UNIMAC_RDP_GR2047_REG,
    &UNIMAC_RDP_GR2047_UPPER_REG,
    &UNIMAC_RDP_GR4095_REG,
    &UNIMAC_RDP_GR4095_UPPER_REG,
    &UNIMAC_RDP_GR9216_REG,
    &UNIMAC_RDP_GR9216_UPPER_REG,
    &UNIMAC_RDP_GRPKT_REG,
    &UNIMAC_RDP_GRPKT_UPPER_REG,
    &UNIMAC_RDP_GRBYT_REG,
    &UNIMAC_RDP_GRBYT_UPPER_REG,
    &UNIMAC_RDP_GRMCA_REG,
    &UNIMAC_RDP_GRMCA_UPPER_REG,
    &UNIMAC_RDP_GRBCA_REG,
    &UNIMAC_RDP_GRBCA_UPPER_REG,
    &UNIMAC_RDP_GRFCS_REG,
    &UNIMAC_RDP_GRFCS_UPPER_REG,
    &UNIMAC_RDP_GRXCF_REG,
    &UNIMAC_RDP_GRXCF_UPPER_REG,
    &UNIMAC_RDP_GRXPF_REG,
    &UNIMAC_RDP_GRXPF_UPPER_REG,
    &UNIMAC_RDP_GRXUO_REG,
    &UNIMAC_RDP_GRXUO_UPPER_REG,
    &UNIMAC_RDP_GRALN_REG,
    &UNIMAC_RDP_GRALN_UPPER_REG,
    &UNIMAC_RDP_GRFLR_REG,
    &UNIMAC_RDP_GRFLR_UPPER_REG,
    &UNIMAC_RDP_GRCDE_REG,
    &UNIMAC_RDP_GRCDE_UPPER_REG,
    &UNIMAC_RDP_GRFCR_REG,
    &UNIMAC_RDP_GRFCR_UPPER_REG,
    &UNIMAC_RDP_GROVR_REG,
    &UNIMAC_RDP_GROVR_UPPER_REG,
    &UNIMAC_RDP_GRJBR_REG,
    &UNIMAC_RDP_GRJBR_UPPER_REG,
    &UNIMAC_RDP_GRMTUE_REG,
    &UNIMAC_RDP_GRMTUE_UPPER_REG,
    &UNIMAC_RDP_GRPOK_REG,
    &UNIMAC_RDP_GRPOK_UPPER_REG,
    &UNIMAC_RDP_GRUC_REG,
    &UNIMAC_RDP_GRUC_UPPER_REG,
    &UNIMAC_RDP_GRPPP_REG,
    &UNIMAC_RDP_GRPPP_UPPER_REG,
    &UNIMAC_RDP_GRCRC_REG,
    &UNIMAC_RDP_GRCRC_UPPER_REG,
    &UNIMAC_RDP_TR64_REG,
    &UNIMAC_RDP_TR64_UPPER_REG,
    &UNIMAC_RDP_TR127_REG,
    &UNIMAC_RDP_TR127_UPPER_REG,
    &UNIMAC_RDP_TR255_REG,
    &UNIMAC_RDP_TR255_UPPER_REG,
    &UNIMAC_RDP_TR511_REG,
    &UNIMAC_RDP_TR511_UPPER_REG,
    &UNIMAC_RDP_TR1023_REG,
    &UNIMAC_RDP_TR1023_UPPER_REG,
    &UNIMAC_RDP_TR1518_REG,
    &UNIMAC_RDP_TR1518_UPPER_REG,
    &UNIMAC_RDP_TRMGV_REG,
    &UNIMAC_RDP_TRMGV_UPPER_REG,
    &UNIMAC_RDP_TR2047_REG,
    &UNIMAC_RDP_TR2047_UPPER_REG,
    &UNIMAC_RDP_TR4095_REG,
    &UNIMAC_RDP_TR4095_UPPER_REG,
    &UNIMAC_RDP_TR9216_REG,
    &UNIMAC_RDP_TR9216_UPPER_REG,
    &UNIMAC_RDP_GTPKT_REG,
    &UNIMAC_RDP_GTPKT_UPPER_REG,
    &UNIMAC_RDP_GTMCA_REG,
    &UNIMAC_RDP_GTMCA_UPPER_REG,
    &UNIMAC_RDP_GTBCA_REG,
    &UNIMAC_RDP_GTBCA_UPPER_REG,
    &UNIMAC_RDP_GTXPF_REG,
    &UNIMAC_RDP_GTXPF_UPPER_REG,
    &UNIMAC_RDP_GTXCF_REG,
    &UNIMAC_RDP_GTXCF_UPPER_REG,
    &UNIMAC_RDP_GTFCS_REG,
    &UNIMAC_RDP_GTFCS_UPPER_REG,
    &UNIMAC_RDP_GTOVR_REG,
    &UNIMAC_RDP_GTOVR_UPPER_REG,
    &UNIMAC_RDP_GTDRF_REG,
    &UNIMAC_RDP_GTDRF_UPPER_REG,
    &UNIMAC_RDP_GTEDF_REG,
    &UNIMAC_RDP_GTEDF_UPPER_REG,
    &UNIMAC_RDP_GTSCL_REG,
    &UNIMAC_RDP_GTSCL_UPPER_REG,
    &UNIMAC_RDP_GTMCL_REG,
    &UNIMAC_RDP_GTMCL_UPPER_REG,
    &UNIMAC_RDP_GTLCL_REG,
    &UNIMAC_RDP_GTLCL_UPPER_REG,
    &UNIMAC_RDP_GTXCL_REG,
    &UNIMAC_RDP_GTXCL_UPPER_REG,
    &UNIMAC_RDP_GTFRG_REG,
    &UNIMAC_RDP_GTFRG_UPPER_REG,
    &UNIMAC_RDP_GTNCL_REG,
    &UNIMAC_RDP_GTNCL_UPPER_REG,
    &UNIMAC_RDP_GTJBR_REG,
    &UNIMAC_RDP_GTJBR_UPPER_REG,
    &UNIMAC_RDP_GTBYT_REG,
    &UNIMAC_RDP_GTBYT_UPPER_REG,
    &UNIMAC_RDP_GTPOK_REG,
    &UNIMAC_RDP_GTPOK_UPPER_REG,
    &UNIMAC_RDP_GTUC_REG,
    &UNIMAC_RDP_GTUC_UPPER_REG,
    &UNIMAC_RDP_RRPKT_REG,
    &UNIMAC_RDP_RRPKT_UPPER_REG,
    &UNIMAC_RDP_RRUND_REG,
    &UNIMAC_RDP_RRUND_UPPER_REG,
    &UNIMAC_RDP_RRFRG_REG,
    &UNIMAC_RDP_RRFRG_UPPER_REG,
    &UNIMAC_RDP_RRBYT_REG,
    &UNIMAC_RDP_RRBYT_UPPER_REG,
    &UNIMAC_RDP_MIB_CNTRL_REG,
    &UNIMAC_RDP_MIB_READ_DATA_REG,
    &UNIMAC_RDP_MIB_WRITE_DATA_REG,
    &UNIMAC_RDP_PSW_MS_REG,
    &UNIMAC_RDP_PSW_LS_REG,
    &UNIMAC_RDP_CONTROL_REG,
    &UNIMAC_RDP_EXTENDED_CONTROL_REG,
    &UNIMAC_RDP_TX_IDLE_STUFFING_CONTROL_REG,
    &UNIMAC_RDP_ACTUAL_DATA_RATE_REG,
    &UNIMAC_RDP_GMII_CLOCK_SWALLOWER_CONTROL_REG,
    &UNIMAC_RDP_XGMII_DATA_RATE_STATUS_REG,
    &UNIMAC_RDP_STATUS_REG,
    &UNIMAC_RDP_RX_DISCARD_PACKET_COUNTER_REG,
    &UNIMAC_RDP_TX_DISCARD_PACKET_COUNTER_REG,
    &UNIMAC_RDP_REV_REG,
    &UNIMAC_RDP_UMAC_RXERR_MASK_REG,
    &UNIMAC_RDP_MIB_MAX_PKT_SIZE_REG,
};

unsigned long UNIMAC_RDP_ADDRS[] =
{
    0x828a8004,
    0x828a9004,
    0x828aa004,
    0x828ab004,
    0x828ac004,
    0x828ad004,
    0x828ae004,
    0x828af004,
};

const ru_block_rec UNIMAC_RDP_BLOCK = 
{
    "UNIMAC_RDP",
    UNIMAC_RDP_ADDRS,
    8,
    188,
    UNIMAC_RDP_REGS
};

/* End of file XRDP_UNIMAC_RDP.c */
