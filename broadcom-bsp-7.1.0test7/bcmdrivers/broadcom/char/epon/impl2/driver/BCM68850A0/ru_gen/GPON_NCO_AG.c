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
 * Field: GPON_NCO_ADDR_GPON_NCO_CFG_RESERVED0
 ******************************************************************************/
const ru_field_rec GPON_NCO_ADDR_GPON_NCO_CFG_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    GPON_NCO_ADDR_GPON_NCO_CFG_RESERVED0_FIELD_MASK,
    0,
    GPON_NCO_ADDR_GPON_NCO_CFG_RESERVED0_FIELD_WIDTH,
    GPON_NCO_ADDR_GPON_NCO_CFG_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: GPON_NCO_ADDR_GPON_NCO_CFG_CFGENGPIODEBNC
 ******************************************************************************/
const ru_field_rec GPON_NCO_ADDR_GPON_NCO_CFG_CFGENGPIODEBNC_FIELD =
{
    "CFGENGPIODEBNC",
#if RU_INCLUDE_DESC
    "",
    "Enable 524 us of debouncer for GPIO input."
    "Default : 1",
#endif
    GPON_NCO_ADDR_GPON_NCO_CFG_CFGENGPIODEBNC_FIELD_MASK,
    0,
    GPON_NCO_ADDR_GPON_NCO_CFG_CFGENGPIODEBNC_FIELD_WIDTH,
    GPON_NCO_ADDR_GPON_NCO_CFG_CFGENGPIODEBNC_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: GPON_NCO_ADDR_GPON_NCO_CFG_CFGBYPASS
 ******************************************************************************/
const ru_field_rec GPON_NCO_ADDR_GPON_NCO_CFG_CFGBYPASS_FIELD =
{
    "CFGBYPASS",
#if RU_INCLUDE_DESC
    "",
    "Bypass the programmable divider.  Drives the 1pps source, selected"
    "by cfgSrcOut, to output."
    "Default : 1",
#endif
    GPON_NCO_ADDR_GPON_NCO_CFG_CFGBYPASS_FIELD_MASK,
    0,
    GPON_NCO_ADDR_GPON_NCO_CFG_CFGBYPASS_FIELD_WIDTH,
    GPON_NCO_ADDR_GPON_NCO_CFG_CFGBYPASS_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: GPON_NCO_ADDR_GPON_NCO_CFG_CFGSRCOUT
 ******************************************************************************/
const ru_field_rec GPON_NCO_ADDR_GPON_NCO_CFG_CFGSRCOUT_FIELD =
{
    "CFGSRCOUT",
#if RU_INCLUDE_DESC
    "",
    "Selects the one PPS output source."
    "0: DSL 1pps drives one PPS output"
    "1: GPON 1pps drives one PPS output"
    "2: GPIO 1pps drives one PPS output"
    "3: AE 1pps drives one PPS output"
    "4: SWITCH drives one PPS output"
    "5: XGPON drives one PPS output"
    "6: EPON drives one PPS output"
    "default : Drives one PPS output to 0.",
#endif
    GPON_NCO_ADDR_GPON_NCO_CFG_CFGSRCOUT_FIELD_MASK,
    0,
    GPON_NCO_ADDR_GPON_NCO_CFG_CFGSRCOUT_FIELD_WIDTH,
    GPON_NCO_ADDR_GPON_NCO_CFG_CFGSRCOUT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: GPON_NCO_ADDR_GPON_NCO_CFG_CFGSRCIN
 ******************************************************************************/
const ru_field_rec GPON_NCO_ADDR_GPON_NCO_CFG_CFGSRCIN_FIELD =
{
    "CFGSRCIN",
#if RU_INCLUDE_DESC
    "",
    "Selects the input reference source."
    "0: NCO tracks DSL 1pps"
    "1: NCO tracks GPON 1pps"
    "2: NCO tracks GPIO 1pps"
    "3: NCO tracks AE 1pps"
    "4: NCO tracks SWITCH 1pps"
    "5: NCO tracks XGPON 1pps"
    "6: NCO tracks EPON 1pps"
    "default : NCO \"free runs\" at 250 MHz core clock.",
#endif
    GPON_NCO_ADDR_GPON_NCO_CFG_CFGSRCIN_FIELD_MASK,
    0,
    GPON_NCO_ADDR_GPON_NCO_CFG_CFGSRCIN_FIELD_WIDTH,
    GPON_NCO_ADDR_GPON_NCO_CFG_CFGSRCIN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: GPON_NCO_ADDR_GPON_NCO_CFG_CFGNCOCLR
 ******************************************************************************/
const ru_field_rec GPON_NCO_ADDR_GPON_NCO_CFG_CFGNCOCLR_FIELD =
{
    "CFGNCOCLR",
#if RU_INCLUDE_DESC
    "",
    "Set this bit to reset the NCO logic."
    "Note: This does not reset the NCO configuration registers."
    "0: Normal NCO operation"
    "1: Hold the NCO logic in reset"
    "Default: 1",
#endif
    GPON_NCO_ADDR_GPON_NCO_CFG_CFGNCOCLR_FIELD_MASK,
    0,
    GPON_NCO_ADDR_GPON_NCO_CFG_CFGNCOCLR_FIELD_WIDTH,
    GPON_NCO_ADDR_GPON_NCO_CFG_CFGNCOCLR_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: GPON_NCO_ADDR_GPON_NCO_INT_RESERVED0
 ******************************************************************************/
const ru_field_rec GPON_NCO_ADDR_GPON_NCO_INT_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    GPON_NCO_ADDR_GPON_NCO_INT_RESERVED0_FIELD_MASK,
    0,
    GPON_NCO_ADDR_GPON_NCO_INT_RESERVED0_FIELD_WIDTH,
    GPON_NCO_ADDR_GPON_NCO_INT_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: GPON_NCO_ADDR_GPON_NCO_INT_INTNOSWITCHSYNC
 ******************************************************************************/
const ru_field_rec GPON_NCO_ADDR_GPON_NCO_INT_INTNOSWITCHSYNC_FIELD =
{
    "INTNOSWITCHSYNC",
#if RU_INCLUDE_DESC
    "",
    "No edges of the switch 1PPS signal have been detected over 2 NCO"
    "periods."
    "W1TC register: Writing 1 will clear the register",
#endif
    GPON_NCO_ADDR_GPON_NCO_INT_INTNOSWITCHSYNC_FIELD_MASK,
    0,
    GPON_NCO_ADDR_GPON_NCO_INT_INTNOSWITCHSYNC_FIELD_WIDTH,
    GPON_NCO_ADDR_GPON_NCO_INT_INTNOSWITCHSYNC_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: GPON_NCO_ADDR_GPON_NCO_INT_INTNOAESYNC
 ******************************************************************************/
const ru_field_rec GPON_NCO_ADDR_GPON_NCO_INT_INTNOAESYNC_FIELD =
{
    "INTNOAESYNC",
#if RU_INCLUDE_DESC
    "",
    "No edges of the Active Ethernet 1PPS signal have been detected over"
    "2 NCO periods."
    "W1TC register: Writing 1 will clear the register",
#endif
    GPON_NCO_ADDR_GPON_NCO_INT_INTNOAESYNC_FIELD_MASK,
    0,
    GPON_NCO_ADDR_GPON_NCO_INT_INTNOAESYNC_FIELD_WIDTH,
    GPON_NCO_ADDR_GPON_NCO_INT_INTNOAESYNC_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: GPON_NCO_ADDR_GPON_NCO_INT_INTNOGPIOPPS
 ******************************************************************************/
const ru_field_rec GPON_NCO_ADDR_GPON_NCO_INT_INTNOGPIOPPS_FIELD =
{
    "INTNOGPIOPPS",
#if RU_INCLUDE_DESC
    "",
    "No edges of the GPIO 1PPS signal have been detected over 2 NCO"
    "periods."
    "W1TC register: Writing 1 will clear the register",
#endif
    GPON_NCO_ADDR_GPON_NCO_INT_INTNOGPIOPPS_FIELD_MASK,
    0,
    GPON_NCO_ADDR_GPON_NCO_INT_INTNOGPIOPPS_FIELD_WIDTH,
    GPON_NCO_ADDR_GPON_NCO_INT_INTNOGPIOPPS_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: GPON_NCO_ADDR_GPON_NCO_INT_INTNONCOSYNC
 ******************************************************************************/
const ru_field_rec GPON_NCO_ADDR_GPON_NCO_INT_INTNONCOSYNC_FIELD =
{
    "INTNONCOSYNC",
#if RU_INCLUDE_DESC
    "",
    "The NCO has not detected a 1pps input edge within +/-1us of the NCO"
    "generated edge."
    "W1TC register: Writing 1 will clear the register",
#endif
    GPON_NCO_ADDR_GPON_NCO_INT_INTNONCOSYNC_FIELD_MASK,
    0,
    GPON_NCO_ADDR_GPON_NCO_INT_INTNONCOSYNC_FIELD_WIDTH,
    GPON_NCO_ADDR_GPON_NCO_INT_INTNONCOSYNC_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: GPON_NCO_ADDR_GPON_NCO_INT_INTNODSLPPS
 ******************************************************************************/
const ru_field_rec GPON_NCO_ADDR_GPON_NCO_INT_INTNODSLPPS_FIELD =
{
    "INTNODSLPPS",
#if RU_INCLUDE_DESC
    "",
    "No edges of the Dsl 1PPS signal have been detected over 2 NCO"
    "periods."
    "W1TC register: Writing 1 will clear the register",
#endif
    GPON_NCO_ADDR_GPON_NCO_INT_INTNODSLPPS_FIELD_MASK,
    0,
    GPON_NCO_ADDR_GPON_NCO_INT_INTNODSLPPS_FIELD_WIDTH,
    GPON_NCO_ADDR_GPON_NCO_INT_INTNODSLPPS_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: GPON_NCO_ADDR_GPON_NCO_INT_INTNOGPONPPS
 ******************************************************************************/
const ru_field_rec GPON_NCO_ADDR_GPON_NCO_INT_INTNOGPONPPS_FIELD =
{
    "INTNOGPONPPS",
#if RU_INCLUDE_DESC
    "",
    "No edges of the GPON 1PPS signal have been detected over 2 NCO"
    "periods."
    "W1TC register: Writing 1 will clear the register",
#endif
    GPON_NCO_ADDR_GPON_NCO_INT_INTNOGPONPPS_FIELD_MASK,
    0,
    GPON_NCO_ADDR_GPON_NCO_INT_INTNOGPONPPS_FIELD_WIDTH,
    GPON_NCO_ADDR_GPON_NCO_INT_INTNOGPONPPS_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: GPON_NCO_ADDR_GPON_NCO_MSK_RESERVED0
 ******************************************************************************/
const ru_field_rec GPON_NCO_ADDR_GPON_NCO_MSK_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    GPON_NCO_ADDR_GPON_NCO_MSK_RESERVED0_FIELD_MASK,
    0,
    GPON_NCO_ADDR_GPON_NCO_MSK_RESERVED0_FIELD_WIDTH,
    GPON_NCO_ADDR_GPON_NCO_MSK_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: GPON_NCO_ADDR_GPON_NCO_MSK_INTNOSWITCHPPSMASK
 ******************************************************************************/
const ru_field_rec GPON_NCO_ADDR_GPON_NCO_MSK_INTNOSWITCHPPSMASK_FIELD =
{
    "INTNOSWITCHPPSMASK",
#if RU_INCLUDE_DESC
    "",
    "Mask for intNoSwitchPps",
#endif
    GPON_NCO_ADDR_GPON_NCO_MSK_INTNOSWITCHPPSMASK_FIELD_MASK,
    0,
    GPON_NCO_ADDR_GPON_NCO_MSK_INTNOSWITCHPPSMASK_FIELD_WIDTH,
    GPON_NCO_ADDR_GPON_NCO_MSK_INTNOSWITCHPPSMASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: GPON_NCO_ADDR_GPON_NCO_MSK_INTNOAEPPSMASK
 ******************************************************************************/
const ru_field_rec GPON_NCO_ADDR_GPON_NCO_MSK_INTNOAEPPSMASK_FIELD =
{
    "INTNOAEPPSMASK",
#if RU_INCLUDE_DESC
    "",
    "Mask for intNoAePps",
#endif
    GPON_NCO_ADDR_GPON_NCO_MSK_INTNOAEPPSMASK_FIELD_MASK,
    0,
    GPON_NCO_ADDR_GPON_NCO_MSK_INTNOAEPPSMASK_FIELD_WIDTH,
    GPON_NCO_ADDR_GPON_NCO_MSK_INTNOAEPPSMASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: GPON_NCO_ADDR_GPON_NCO_MSK_INTNOGPIOPPSMASK
 ******************************************************************************/
const ru_field_rec GPON_NCO_ADDR_GPON_NCO_MSK_INTNOGPIOPPSMASK_FIELD =
{
    "INTNOGPIOPPSMASK",
#if RU_INCLUDE_DESC
    "",
    "Mask for intNoGpioPps",
#endif
    GPON_NCO_ADDR_GPON_NCO_MSK_INTNOGPIOPPSMASK_FIELD_MASK,
    0,
    GPON_NCO_ADDR_GPON_NCO_MSK_INTNOGPIOPPSMASK_FIELD_WIDTH,
    GPON_NCO_ADDR_GPON_NCO_MSK_INTNOGPIOPPSMASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: GPON_NCO_ADDR_GPON_NCO_MSK_INTNONCOSYNCMASK
 ******************************************************************************/
const ru_field_rec GPON_NCO_ADDR_GPON_NCO_MSK_INTNONCOSYNCMASK_FIELD =
{
    "INTNONCOSYNCMASK",
#if RU_INCLUDE_DESC
    "",
    "Mask for intNoNcoSync",
#endif
    GPON_NCO_ADDR_GPON_NCO_MSK_INTNONCOSYNCMASK_FIELD_MASK,
    0,
    GPON_NCO_ADDR_GPON_NCO_MSK_INTNONCOSYNCMASK_FIELD_WIDTH,
    GPON_NCO_ADDR_GPON_NCO_MSK_INTNONCOSYNCMASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: GPON_NCO_ADDR_GPON_NCO_MSK_INTNODSLPPSMASK
 ******************************************************************************/
const ru_field_rec GPON_NCO_ADDR_GPON_NCO_MSK_INTNODSLPPSMASK_FIELD =
{
    "INTNODSLPPSMASK",
#if RU_INCLUDE_DESC
    "",
    "Mask for intNoDslPps",
#endif
    GPON_NCO_ADDR_GPON_NCO_MSK_INTNODSLPPSMASK_FIELD_MASK,
    0,
    GPON_NCO_ADDR_GPON_NCO_MSK_INTNODSLPPSMASK_FIELD_WIDTH,
    GPON_NCO_ADDR_GPON_NCO_MSK_INTNODSLPPSMASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: GPON_NCO_ADDR_GPON_NCO_MSK_INTNOGPONPPSMASK
 ******************************************************************************/
const ru_field_rec GPON_NCO_ADDR_GPON_NCO_MSK_INTNOGPONPPSMASK_FIELD =
{
    "INTNOGPONPPSMASK",
#if RU_INCLUDE_DESC
    "",
    "Mask for intNoGponPps",
#endif
    GPON_NCO_ADDR_GPON_NCO_MSK_INTNOGPONPPSMASK_FIELD_MASK,
    0,
    GPON_NCO_ADDR_GPON_NCO_MSK_INTNOGPONPPSMASK_FIELD_WIDTH,
    GPON_NCO_ADDR_GPON_NCO_MSK_INTNOGPONPPSMASK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: GPON_NCO_ADDR_GPON_NCO_1PPS_PERIOD_RESERVED0
 ******************************************************************************/
const ru_field_rec GPON_NCO_ADDR_GPON_NCO_1PPS_PERIOD_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    GPON_NCO_ADDR_GPON_NCO_1PPS_PERIOD_RESERVED0_FIELD_MASK,
    0,
    GPON_NCO_ADDR_GPON_NCO_1PPS_PERIOD_RESERVED0_FIELD_WIDTH,
    GPON_NCO_ADDR_GPON_NCO_1PPS_PERIOD_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: GPON_NCO_ADDR_GPON_NCO_1PPS_PERIOD_CFG1PPSPERIOD
 ******************************************************************************/
const ru_field_rec GPON_NCO_ADDR_GPON_NCO_1PPS_PERIOD_CFG1PPSPERIOD_FIELD =
{
    "CFG1PPSPERIOD",
#if RU_INCLUDE_DESC
    "",
    "This register sets the period of the 1PPS signal, in units of 100"
    "ns."
    "Default: 10,000,000",
#endif
    GPON_NCO_ADDR_GPON_NCO_1PPS_PERIOD_CFG1PPSPERIOD_FIELD_MASK,
    0,
    GPON_NCO_ADDR_GPON_NCO_1PPS_PERIOD_CFG1PPSPERIOD_FIELD_WIDTH,
    GPON_NCO_ADDR_GPON_NCO_1PPS_PERIOD_CFG1PPSPERIOD_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: GPON_NCO_ADDR_GPON_NCO_8KHZ_PERIOD_RESERVED0
 ******************************************************************************/
const ru_field_rec GPON_NCO_ADDR_GPON_NCO_8KHZ_PERIOD_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    GPON_NCO_ADDR_GPON_NCO_8KHZ_PERIOD_RESERVED0_FIELD_MASK,
    0,
    GPON_NCO_ADDR_GPON_NCO_8KHZ_PERIOD_RESERVED0_FIELD_WIDTH,
    GPON_NCO_ADDR_GPON_NCO_8KHZ_PERIOD_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: GPON_NCO_ADDR_GPON_NCO_8KHZ_PERIOD_CFG8KHZPERIOD
 ******************************************************************************/
const ru_field_rec GPON_NCO_ADDR_GPON_NCO_8KHZ_PERIOD_CFG8KHZPERIOD_FIELD =
{
    "CFG8KHZPERIOD",
#if RU_INCLUDE_DESC
    "",
    "This register sets the period of the 8 KHz signal, in units of 100"
    "ns."
    "Default: 1,250",
#endif
    GPON_NCO_ADDR_GPON_NCO_8KHZ_PERIOD_CFG8KHZPERIOD_FIELD_MASK,
    0,
    GPON_NCO_ADDR_GPON_NCO_8KHZ_PERIOD_CFG8KHZPERIOD_FIELD_WIDTH,
    GPON_NCO_ADDR_GPON_NCO_8KHZ_PERIOD_CFG8KHZPERIOD_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: GPON_NCO_ADDR_GPON_NCO_CENTER_FREQUENCY_CFGNCODEFAULT
 ******************************************************************************/
const ru_field_rec GPON_NCO_ADDR_GPON_NCO_CENTER_FREQUENCY_CFGNCODEFAULT_FIELD =
{
    "CFGNCODEFAULT",
#if RU_INCLUDE_DESC
    "",
    "Initial NCO period integral"
    "Default is 343,597,394.  The NCO Period Count register may be read"
    "to align the input frequency with the default to speed up locking"
    "time.",
#endif
    GPON_NCO_ADDR_GPON_NCO_CENTER_FREQUENCY_CFGNCODEFAULT_FIELD_MASK,
    0,
    GPON_NCO_ADDR_GPON_NCO_CENTER_FREQUENCY_CFGNCODEFAULT_FIELD_WIDTH,
    GPON_NCO_ADDR_GPON_NCO_CENTER_FREQUENCY_CFGNCODEFAULT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: GPON_NCO_ADDR_GPON_NCO_INT_GAIN_RESERVED0
 ******************************************************************************/
const ru_field_rec GPON_NCO_ADDR_GPON_NCO_INT_GAIN_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    GPON_NCO_ADDR_GPON_NCO_INT_GAIN_RESERVED0_FIELD_MASK,
    0,
    GPON_NCO_ADDR_GPON_NCO_INT_GAIN_RESERVED0_FIELD_WIDTH,
    GPON_NCO_ADDR_GPON_NCO_INT_GAIN_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: GPON_NCO_ADDR_GPON_NCO_INT_GAIN_CFGNCOGAIN
 ******************************************************************************/
const ru_field_rec GPON_NCO_ADDR_GPON_NCO_INT_GAIN_CFGNCOGAIN_FIELD =
{
    "CFGNCOGAIN",
#if RU_INCLUDE_DESC
    "",
    "NCO integral gain in number of 0.001 ppb quanta."
    "The gain may be increased for faster convergence, and then decreased"
    "for increased accuracy and holdover."
    "Default is 0x400.",
#endif
    GPON_NCO_ADDR_GPON_NCO_INT_GAIN_CFGNCOGAIN_FIELD_MASK,
    0,
    GPON_NCO_ADDR_GPON_NCO_INT_GAIN_CFGNCOGAIN_FIELD_WIDTH,
    GPON_NCO_ADDR_GPON_NCO_INT_GAIN_CFGNCOGAIN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: GPON_NCO_ADDR_GPON_NCO_PRO_GAIN_RESERVED0
 ******************************************************************************/
const ru_field_rec GPON_NCO_ADDR_GPON_NCO_PRO_GAIN_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    GPON_NCO_ADDR_GPON_NCO_PRO_GAIN_RESERVED0_FIELD_MASK,
    0,
    GPON_NCO_ADDR_GPON_NCO_PRO_GAIN_RESERVED0_FIELD_WIDTH,
    GPON_NCO_ADDR_GPON_NCO_PRO_GAIN_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: GPON_NCO_ADDR_GPON_NCO_PRO_GAIN_CFGNCOPROPGAIN
 ******************************************************************************/
const ru_field_rec GPON_NCO_ADDR_GPON_NCO_PRO_GAIN_CFGNCOPROPGAIN_FIELD =
{
    "CFGNCOPROPGAIN",
#if RU_INCLUDE_DESC
    "",
    "NCO proportional gain in number of 0.2 ppb quanta."
    "The gain may be increased for faster convergence, and then decreased"
    "for increased accuracy and holdover."
    "Default is 0x400",
#endif
    GPON_NCO_ADDR_GPON_NCO_PRO_GAIN_CFGNCOPROPGAIN_FIELD_MASK,
    0,
    GPON_NCO_ADDR_GPON_NCO_PRO_GAIN_CFGNCOPROPGAIN_FIELD_WIDTH,
    GPON_NCO_ADDR_GPON_NCO_PRO_GAIN_CFGNCOPROPGAIN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: GPON_NCO_ADDR_GPON_NCO_CNT_NCOCNT
 ******************************************************************************/
const ru_field_rec GPON_NCO_ADDR_GPON_NCO_CNT_NCOCNT_FIELD =
{
    "NCOCNT",
#if RU_INCLUDE_DESC
    "",
    "Current NCO period integral value.",
#endif
    GPON_NCO_ADDR_GPON_NCO_CNT_NCOCNT_FIELD_MASK,
    0,
    GPON_NCO_ADDR_GPON_NCO_CNT_NCOCNT_FIELD_WIDTH,
    GPON_NCO_ADDR_GPON_NCO_CNT_NCOCNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: GPON_NCO_ADDR_GPON_NCO_1PPS_HALF_RESERVED0
 ******************************************************************************/
const ru_field_rec GPON_NCO_ADDR_GPON_NCO_1PPS_HALF_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    GPON_NCO_ADDR_GPON_NCO_1PPS_HALF_RESERVED0_FIELD_MASK,
    0,
    GPON_NCO_ADDR_GPON_NCO_1PPS_HALF_RESERVED0_FIELD_WIDTH,
    GPON_NCO_ADDR_GPON_NCO_1PPS_HALF_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: GPON_NCO_ADDR_GPON_NCO_1PPS_HALF_CFG1PPSHALFPERIOD
 ******************************************************************************/
const ru_field_rec GPON_NCO_ADDR_GPON_NCO_1PPS_HALF_CFG1PPSHALFPERIOD_FIELD =
{
    "CFG1PPSHALFPERIOD",
#if RU_INCLUDE_DESC
    "",
    "This register sets the portion of the 1PPS period that the signal is"
    "high."
    "This value should be set to the duty cycle high %% times the"
    "cfg1ppsPeriod  (e.g. 10%% * 10,000,000 = 1,000,000)."
    "Default is 5,000,000 (50%% duty cycle).",
#endif
    GPON_NCO_ADDR_GPON_NCO_1PPS_HALF_CFG1PPSHALFPERIOD_FIELD_MASK,
    0,
    GPON_NCO_ADDR_GPON_NCO_1PPS_HALF_CFG1PPSHALFPERIOD_FIELD_WIDTH,
    GPON_NCO_ADDR_GPON_NCO_1PPS_HALF_CFG1PPSHALFPERIOD_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: GPON_NCO_ADDR_GPON_NCO_8KHZ_HALF_RESERVED0
 ******************************************************************************/
const ru_field_rec GPON_NCO_ADDR_GPON_NCO_8KHZ_HALF_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    GPON_NCO_ADDR_GPON_NCO_8KHZ_HALF_RESERVED0_FIELD_MASK,
    0,
    GPON_NCO_ADDR_GPON_NCO_8KHZ_HALF_RESERVED0_FIELD_WIDTH,
    GPON_NCO_ADDR_GPON_NCO_8KHZ_HALF_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: GPON_NCO_ADDR_GPON_NCO_8KHZ_HALF_CFG8KHZHALFPERIOD
 ******************************************************************************/
const ru_field_rec GPON_NCO_ADDR_GPON_NCO_8KHZ_HALF_CFG8KHZHALFPERIOD_FIELD =
{
    "CFG8KHZHALFPERIOD",
#if RU_INCLUDE_DESC
    "",
    "This register sets the portion of the 8 KHz period that the signal"
    "is high."
    "Reset default is 625 (50/50 duty cycle).",
#endif
    GPON_NCO_ADDR_GPON_NCO_8KHZ_HALF_CFG8KHZHALFPERIOD_FIELD_MASK,
    0,
    GPON_NCO_ADDR_GPON_NCO_8KHZ_HALF_CFG8KHZHALFPERIOD_FIELD_WIDTH,
    GPON_NCO_ADDR_GPON_NCO_8KHZ_HALF_CFG8KHZHALFPERIOD_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: GPON_NCO_ADDR_GPON_NCO_PERIOD_CNT_PERIODCNT
 ******************************************************************************/
const ru_field_rec GPON_NCO_ADDR_GPON_NCO_PERIOD_CNT_PERIODCNT_FIELD =
{
    "PERIODCNT",
#if RU_INCLUDE_DESC
    "",
    "The number of 8ns clocks in one input period.  This register will"
    "read zero until the first period is complete."
    "It will be updated on each subsequent period.  This value may be"
    "used to program the NCO default period for faster lock time."
    "For a 1PPS, the cfgNcoDefault should equal 343,597,394 *"
    "125M/periodCnt.",
#endif
    GPON_NCO_ADDR_GPON_NCO_PERIOD_CNT_PERIODCNT_FIELD_MASK,
    0,
    GPON_NCO_ADDR_GPON_NCO_PERIOD_CNT_PERIODCNT_FIELD_WIDTH,
    GPON_NCO_ADDR_GPON_NCO_PERIOD_CNT_PERIODCNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: GPON_NCO_ADDR_GPON_NCO_PHS_ERR_CNT_RESERVED0
 ******************************************************************************/
const ru_field_rec GPON_NCO_ADDR_GPON_NCO_PHS_ERR_CNT_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    GPON_NCO_ADDR_GPON_NCO_PHS_ERR_CNT_RESERVED0_FIELD_MASK,
    0,
    GPON_NCO_ADDR_GPON_NCO_PHS_ERR_CNT_RESERVED0_FIELD_WIDTH,
    GPON_NCO_ADDR_GPON_NCO_PHS_ERR_CNT_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: GPON_NCO_ADDR_GPON_NCO_PHS_ERR_CNT_NCOPHSERR
 ******************************************************************************/
const ru_field_rec GPON_NCO_ADDR_GPON_NCO_PHS_ERR_CNT_NCOPHSERR_FIELD =
{
    "NCOPHSERR",
#if RU_INCLUDE_DESC
    "",
    "The number of 8 ns clocks between the ppsNco rising edge and the LIF"
    "PPS input signal rising edge."
    "This is an up/down counter: LIF PPS leading represents a positive"
    "error, and ppsNco input leading represents a negative error."
    "The error will saturate at 0x7ff on a positive error and 0x800 on a"
    "negative error."
    "This register is updated for each rising edge sample following the"
    "first negative edge of ppsNco at start up.",
#endif
    GPON_NCO_ADDR_GPON_NCO_PHS_ERR_CNT_NCOPHSERR_FIELD_MASK,
    0,
    GPON_NCO_ADDR_GPON_NCO_PHS_ERR_CNT_NCOPHSERR_FIELD_WIDTH,
    GPON_NCO_ADDR_GPON_NCO_PHS_ERR_CNT_NCOPHSERR_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

#endif /* RU_INCLUDE_FIELD_DB */

/******************************************************************************
 * Register: GPON_NCO_ADDR_GPON_NCO_CFG
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *GPON_NCO_ADDR_GPON_NCO_CFG_FIELDS[] =
{
    &GPON_NCO_ADDR_GPON_NCO_CFG_RESERVED0_FIELD,
    &GPON_NCO_ADDR_GPON_NCO_CFG_CFGENGPIODEBNC_FIELD,
    &GPON_NCO_ADDR_GPON_NCO_CFG_CFGBYPASS_FIELD,
    &GPON_NCO_ADDR_GPON_NCO_CFG_CFGSRCOUT_FIELD,
    &GPON_NCO_ADDR_GPON_NCO_CFG_CFGSRCIN_FIELD,
    &GPON_NCO_ADDR_GPON_NCO_CFG_CFGNCOCLR_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec GPON_NCO_ADDR_GPON_NCO_CFG_REG = 
{
    "ADDR_GPON_NCO_CFG",
#if RU_INCLUDE_DESC
    "ADDR_GPON_NCO_CFG Register",
    "This register is used to provision the Numerically Controlled"
    "Oscillator (NCO) function.",
#endif
    GPON_NCO_ADDR_GPON_NCO_CFG_REG_OFFSET,
    0,
    0,
    1,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    6,
    GPON_NCO_ADDR_GPON_NCO_CFG_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: GPON_NCO_ADDR_GPON_NCO_INT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *GPON_NCO_ADDR_GPON_NCO_INT_FIELDS[] =
{
    &GPON_NCO_ADDR_GPON_NCO_INT_RESERVED0_FIELD,
    &GPON_NCO_ADDR_GPON_NCO_INT_INTNOSWITCHSYNC_FIELD,
    &GPON_NCO_ADDR_GPON_NCO_INT_INTNOAESYNC_FIELD,
    &GPON_NCO_ADDR_GPON_NCO_INT_INTNOGPIOPPS_FIELD,
    &GPON_NCO_ADDR_GPON_NCO_INT_INTNONCOSYNC_FIELD,
    &GPON_NCO_ADDR_GPON_NCO_INT_INTNODSLPPS_FIELD,
    &GPON_NCO_ADDR_GPON_NCO_INT_INTNOGPONPPS_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec GPON_NCO_ADDR_GPON_NCO_INT_REG = 
{
    "ADDR_GPON_NCO_INT",
#if RU_INCLUDE_DESC
    "ADDR_GPON_NCO_INT Register",
    "This register is used to detect the presence and synchronization lock"
    "of the 1PPS signals."
    "These bits are sticky; to clear a bit, write 1 to it.",
#endif
    GPON_NCO_ADDR_GPON_NCO_INT_REG_OFFSET,
    0,
    0,
    2,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    7,
    GPON_NCO_ADDR_GPON_NCO_INT_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: GPON_NCO_ADDR_GPON_NCO_MSK
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *GPON_NCO_ADDR_GPON_NCO_MSK_FIELDS[] =
{
    &GPON_NCO_ADDR_GPON_NCO_MSK_RESERVED0_FIELD,
    &GPON_NCO_ADDR_GPON_NCO_MSK_INTNOSWITCHPPSMASK_FIELD,
    &GPON_NCO_ADDR_GPON_NCO_MSK_INTNOAEPPSMASK_FIELD,
    &GPON_NCO_ADDR_GPON_NCO_MSK_INTNOGPIOPPSMASK_FIELD,
    &GPON_NCO_ADDR_GPON_NCO_MSK_INTNONCOSYNCMASK_FIELD,
    &GPON_NCO_ADDR_GPON_NCO_MSK_INTNODSLPPSMASK_FIELD,
    &GPON_NCO_ADDR_GPON_NCO_MSK_INTNOGPONPPSMASK_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec GPON_NCO_ADDR_GPON_NCO_MSK_REG = 
{
    "ADDR_GPON_NCO_MSK",
#if RU_INCLUDE_DESC
    "ADDR_GPON_NCO_MSK Register",
    "This register is used to mask NCO interrupts.",
#endif
    GPON_NCO_ADDR_GPON_NCO_MSK_REG_OFFSET,
    0,
    0,
    3,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    7,
    GPON_NCO_ADDR_GPON_NCO_MSK_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: GPON_NCO_ADDR_GPON_NCO_1PPS_PERIOD
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *GPON_NCO_ADDR_GPON_NCO_1PPS_PERIOD_FIELDS[] =
{
    &GPON_NCO_ADDR_GPON_NCO_1PPS_PERIOD_RESERVED0_FIELD,
    &GPON_NCO_ADDR_GPON_NCO_1PPS_PERIOD_CFG1PPSPERIOD_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec GPON_NCO_ADDR_GPON_NCO_1PPS_PERIOD_REG = 
{
    "ADDR_GPON_NCO_1PPS_PERIOD",
#if RU_INCLUDE_DESC
    "ADDR_GPON_NCO_1PPS_PERIOD Register",
    "This register is used to provision the NCO's one pulse per second"
    "(1PPS) period.",
#endif
    GPON_NCO_ADDR_GPON_NCO_1PPS_PERIOD_REG_OFFSET,
    0,
    0,
    4,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    GPON_NCO_ADDR_GPON_NCO_1PPS_PERIOD_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: GPON_NCO_ADDR_GPON_NCO_8KHZ_PERIOD
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *GPON_NCO_ADDR_GPON_NCO_8KHZ_PERIOD_FIELDS[] =
{
    &GPON_NCO_ADDR_GPON_NCO_8KHZ_PERIOD_RESERVED0_FIELD,
    &GPON_NCO_ADDR_GPON_NCO_8KHZ_PERIOD_CFG8KHZPERIOD_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec GPON_NCO_ADDR_GPON_NCO_8KHZ_PERIOD_REG = 
{
    "ADDR_GPON_NCO_8KHZ_PERIOD",
#if RU_INCLUDE_DESC
    "ADDR_GPON_NCO_8KHZ_PERIOD Register",
    "This register is used to provision the NCO's 8 KHz period.",
#endif
    GPON_NCO_ADDR_GPON_NCO_8KHZ_PERIOD_REG_OFFSET,
    0,
    0,
    5,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    GPON_NCO_ADDR_GPON_NCO_8KHZ_PERIOD_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: GPON_NCO_ADDR_GPON_NCO_CENTER_FREQUENCY
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *GPON_NCO_ADDR_GPON_NCO_CENTER_FREQUENCY_FIELDS[] =
{
    &GPON_NCO_ADDR_GPON_NCO_CENTER_FREQUENCY_CFGNCODEFAULT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec GPON_NCO_ADDR_GPON_NCO_CENTER_FREQUENCY_REG = 
{
    "ADDR_GPON_NCO_CENTER_FREQUENCY",
#if RU_INCLUDE_DESC
    "ADDR_GPON_NCO_CENTER_FREQUENCY Register",
    "This register is used to provision the NCO's initial period integral"
    "value."
    "The reset default is calculated as (8nS/100nS)*(2^32) => 343,597,394",
#endif
    GPON_NCO_ADDR_GPON_NCO_CENTER_FREQUENCY_REG_OFFSET,
    0,
    0,
    6,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    GPON_NCO_ADDR_GPON_NCO_CENTER_FREQUENCY_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: GPON_NCO_ADDR_GPON_NCO_INT_GAIN
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *GPON_NCO_ADDR_GPON_NCO_INT_GAIN_FIELDS[] =
{
    &GPON_NCO_ADDR_GPON_NCO_INT_GAIN_RESERVED0_FIELD,
    &GPON_NCO_ADDR_GPON_NCO_INT_GAIN_CFGNCOGAIN_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec GPON_NCO_ADDR_GPON_NCO_INT_GAIN_REG = 
{
    "ADDR_GPON_NCO_INT_GAIN",
#if RU_INCLUDE_DESC
    "ADDR_GPON_NCO_INT_GAIN Register",
    "This register is used to provision the NCO's integral gain value."
    "The provisioned value must be within the range of 15ppm."
    "The value is in 0.001 ppb units",
#endif
    GPON_NCO_ADDR_GPON_NCO_INT_GAIN_REG_OFFSET,
    0,
    0,
    7,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    GPON_NCO_ADDR_GPON_NCO_INT_GAIN_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: GPON_NCO_ADDR_GPON_NCO_PRO_GAIN
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *GPON_NCO_ADDR_GPON_NCO_PRO_GAIN_FIELDS[] =
{
    &GPON_NCO_ADDR_GPON_NCO_PRO_GAIN_RESERVED0_FIELD,
    &GPON_NCO_ADDR_GPON_NCO_PRO_GAIN_CFGNCOPROPGAIN_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec GPON_NCO_ADDR_GPON_NCO_PRO_GAIN_REG = 
{
    "ADDR_GPON_NCO_PRO_GAIN",
#if RU_INCLUDE_DESC
    "ADDR_GPON_NCO_PRO_GAIN Register",
    "This register is used to provision the NCO's initial period integral"
    "value."
    "The reset default is calculated as (8nS/100nS)*(2^32) => 343,597,394",
#endif
    GPON_NCO_ADDR_GPON_NCO_PRO_GAIN_REG_OFFSET,
    0,
    0,
    8,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    GPON_NCO_ADDR_GPON_NCO_PRO_GAIN_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: GPON_NCO_ADDR_GPON_NCO_CNT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *GPON_NCO_ADDR_GPON_NCO_CNT_FIELDS[] =
{
    &GPON_NCO_ADDR_GPON_NCO_CNT_NCOCNT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec GPON_NCO_ADDR_GPON_NCO_CNT_REG = 
{
    "ADDR_GPON_NCO_CNT",
#if RU_INCLUDE_DESC
    "ADDR_GPON_NCO_CNT Register",
    "The value in this register is the NCO's current period integral."
    "The value is in xxx units."
    "(This value reflects the relationship between the accuracy of the"
    "reference clock frequency and the accuracy of the 125 MHz core clock"
    "frequency."
    "The closer this value is to the ideal value calculated for the NCO"
    "Initial Period Integral Value in register 0x0c5,"
    "the closer the core 125 MHz frequency error matches the reference"
    "clock's frequency error.)"
    ""
    "Note: Once the system has locked to a valid downstream reference and"
    "reached steady state,"
    "the value in this register can be transferred to the \"NCO Initial"
    "Period Integral Value\" in register 0x0c5."
    "This will ensure that the NCO's \"hold-over\" frequency will closely"
    "match the reference frequency.",
#endif
    GPON_NCO_ADDR_GPON_NCO_CNT_REG_OFFSET,
    0,
    0,
    9,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    GPON_NCO_ADDR_GPON_NCO_CNT_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: GPON_NCO_ADDR_GPON_NCO_1PPS_HALF
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *GPON_NCO_ADDR_GPON_NCO_1PPS_HALF_FIELDS[] =
{
    &GPON_NCO_ADDR_GPON_NCO_1PPS_HALF_RESERVED0_FIELD,
    &GPON_NCO_ADDR_GPON_NCO_1PPS_HALF_CFG1PPSHALFPERIOD_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec GPON_NCO_ADDR_GPON_NCO_1PPS_HALF_REG = 
{
    "ADDR_GPON_NCO_1PPS_HALF",
#if RU_INCLUDE_DESC
    "ADDR_GPON_NCO_1PPS_HALF Register",
    "This register is used to set the NCO's 1PPS duty cycle."
    "The provisioned value represents the \"high time\" of the 1PPS signal and"
    "is in 100 nS units.",
#endif
    GPON_NCO_ADDR_GPON_NCO_1PPS_HALF_REG_OFFSET,
    0,
    0,
    10,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    GPON_NCO_ADDR_GPON_NCO_1PPS_HALF_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: GPON_NCO_ADDR_GPON_NCO_8KHZ_HALF
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *GPON_NCO_ADDR_GPON_NCO_8KHZ_HALF_FIELDS[] =
{
    &GPON_NCO_ADDR_GPON_NCO_8KHZ_HALF_RESERVED0_FIELD,
    &GPON_NCO_ADDR_GPON_NCO_8KHZ_HALF_CFG8KHZHALFPERIOD_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec GPON_NCO_ADDR_GPON_NCO_8KHZ_HALF_REG = 
{
    "ADDR_GPON_NCO_8KHZ_HALF",
#if RU_INCLUDE_DESC
    "ADDR_GPON_NCO_8KHZ_HALF Register",
    "This register is used to provision the NCO's 8 KHz duty cycle."
    "The provisioned value represents the \"high time\" of the 8 KHz signal"
    "and is in 100 nS units.",
#endif
    GPON_NCO_ADDR_GPON_NCO_8KHZ_HALF_REG_OFFSET,
    0,
    0,
    11,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    GPON_NCO_ADDR_GPON_NCO_8KHZ_HALF_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: GPON_NCO_ADDR_GPON_NCO_PERIOD_CNT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *GPON_NCO_ADDR_GPON_NCO_PERIOD_CNT_FIELDS[] =
{
    &GPON_NCO_ADDR_GPON_NCO_PERIOD_CNT_PERIODCNT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec GPON_NCO_ADDR_GPON_NCO_PERIOD_CNT_REG = 
{
    "ADDR_GPON_NCO_PERIOD_CNT",
#if RU_INCLUDE_DESC
    "ADDR_GPON_NCO_PERIOD_CNT Register",
    "This register is used to measure the incoming clock period in terms of"
    "the local oscillator.",
#endif
    GPON_NCO_ADDR_GPON_NCO_PERIOD_CNT_REG_OFFSET,
    0,
    0,
    12,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    GPON_NCO_ADDR_GPON_NCO_PERIOD_CNT_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: GPON_NCO_ADDR_GPON_NCO_PHS_ERR_CNT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *GPON_NCO_ADDR_GPON_NCO_PHS_ERR_CNT_FIELDS[] =
{
    &GPON_NCO_ADDR_GPON_NCO_PHS_ERR_CNT_RESERVED0_FIELD,
    &GPON_NCO_ADDR_GPON_NCO_PHS_ERR_CNT_NCOPHSERR_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec GPON_NCO_ADDR_GPON_NCO_PHS_ERR_CNT_REG = 
{
    "ADDR_GPON_NCO_PHS_ERR_CNT",
#if RU_INCLUDE_DESC
    "ADDR_GPON_NCO_PHS_ERR_CNT Register",
    "This register is used to measure the incoming clock phase error in 8 ns"
    "units.",
#endif
    GPON_NCO_ADDR_GPON_NCO_PHS_ERR_CNT_REG_OFFSET,
    0,
    0,
    13,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    GPON_NCO_ADDR_GPON_NCO_PHS_ERR_CNT_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Block: GPON_NCO
 ******************************************************************************/
static const ru_reg_rec *GPON_NCO_REGS[] =
{
    &GPON_NCO_ADDR_GPON_NCO_CFG_REG,
    &GPON_NCO_ADDR_GPON_NCO_INT_REG,
    &GPON_NCO_ADDR_GPON_NCO_MSK_REG,
    &GPON_NCO_ADDR_GPON_NCO_1PPS_PERIOD_REG,
    &GPON_NCO_ADDR_GPON_NCO_8KHZ_PERIOD_REG,
    &GPON_NCO_ADDR_GPON_NCO_CENTER_FREQUENCY_REG,
    &GPON_NCO_ADDR_GPON_NCO_INT_GAIN_REG,
    &GPON_NCO_ADDR_GPON_NCO_PRO_GAIN_REG,
    &GPON_NCO_ADDR_GPON_NCO_CNT_REG,
    &GPON_NCO_ADDR_GPON_NCO_1PPS_HALF_REG,
    &GPON_NCO_ADDR_GPON_NCO_8KHZ_HALF_REG,
    &GPON_NCO_ADDR_GPON_NCO_PERIOD_CNT_REG,
    &GPON_NCO_ADDR_GPON_NCO_PHS_ERR_CNT_REG,
};

static unsigned long GPON_NCO_ADDRS[] =
{
    0x802e0300,
};

const ru_block_rec GPON_NCO_BLOCK = 
{
    "GPON_NCO",
    GPON_NCO_ADDRS,
    1,
    13,
    GPON_NCO_REGS
};

/* End of file GPON_NCO.c */
