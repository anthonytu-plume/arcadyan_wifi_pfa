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
 * Field: GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG_CFGPRGCLKSEL
 ******************************************************************************/
const ru_field_rec GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG_CFGPRGCLKSEL_FIELD =
{
    "CFGPRGCLKSEL",
#if RU_INCLUDE_DESC
    "",
    "Input select value for programmable clock output."
    "0: clk250      ( 250 MHz SyncE_PLL clock, default)"
    "1: PON SerDes Rx MAC clk"
    "2: DSL      ( 35.328 MHz from RDP)"
    "3: SGPHY      ( 25 MHz from UBUS)"
    "4. LAN_SERDES     ( 156.25 MHz from XTAL)"
    "5. clk50      ( 50 MHz XTAL clock)"
    "6. PON_SERDES_DIV11 Rx MAC clk  ( AE_10G - 46.875 MHz, EPON_AE_2p5G"
    "- 56.818 MHz)"
    "7: reserved",
#endif
    GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG_CFGPRGCLKSEL_FIELD_MASK,
    0,
    GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG_CFGPRGCLKSEL_FIELD_WIDTH,
    GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG_CFGPRGCLKSEL_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG_RESERVED0
 ******************************************************************************/
const ru_field_rec GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG_RESERVED0_FIELD_MASK,
    0,
    GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG_RESERVED0_FIELD_WIDTH,
    GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG_CFGPRGCLKDIVIDE
 ******************************************************************************/
const ru_field_rec GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG_CFGPRGCLKDIVIDE_FIELD =
{
    "CFGPRGCLKDIVIDE",
#if RU_INCLUDE_DESC
    "",
    "Divider value for programmable clock output. The input for the"
    "programmable clock is selected by cfgPrgClkSel, below. The output"
    "frequency of the programmable clock is as follows:"
    "0: Pass through selected clock"
    "n >= cfgPrgClkDenom : numerator of the fractional divider"
    "The divide ratio = cfgPrgClkDivide / cfgPrgClkDenom"
    ""
    "Value should be programmed after programming cfgPrgClkDenom since"
    "related counter only clear after the programming of cfgPrgClkDivide.",
#endif
    GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG_CFGPRGCLKDIVIDE_FIELD_MASK,
    0,
    GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG_CFGPRGCLKDIVIDE_FIELD_WIDTH,
    GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG_CFGPRGCLKDIVIDE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG2_RESERVED0
 ******************************************************************************/
const ru_field_rec GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG2_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG2_RESERVED0_FIELD_MASK,
    0,
    GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG2_RESERVED0_FIELD_WIDTH,
    GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG2_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG2_CFGPRGCLKDENOM
 ******************************************************************************/
const ru_field_rec GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG2_CFGPRGCLKDENOM_FIELD =
{
    "CFGPRGCLKDENOM",
#if RU_INCLUDE_DESC
    "",
    "This value serves as the denominator of the factional divide.  The"
    "default is 0x1000 which provides a 4096 value.",
#endif
    GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG2_CFGPRGCLKDENOM_FIELD_MASK,
    0,
    GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG2_CFGPRGCLKDENOM_FIELD_WIDTH,
    GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG2_CFGPRGCLKDENOM_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG_1_CFGPRGCLKSEL_1
 ******************************************************************************/
const ru_field_rec GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG_1_CFGPRGCLKSEL_1_FIELD =
{
    "CFGPRGCLKSEL_1",
#if RU_INCLUDE_DESC
    "",
    "Input select value for programmable clock output."
    "0: clk250      ( 250 MHz SyncE_PLL clock, default)"
    "1: PON SerDes Rx MAC clk"
    "2: DSL      ( 35.328 MHz from RDP)"
    "3: SGPHY      ( 25 MHz from UBUS)"
    "4. LAN_SERDES     ( 156.25 MHz from XTAL)"
    "5. clk50      ( 50 MHz XTAL clock)"
    "6. PON_SERDES_DIV11 Rx MAC clk  ( AE_10G - 46.875 MHz, EPON_AE_2p5G"
    "- 56.818 MHz)"
    "7: reserved",
#endif
    GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG_1_CFGPRGCLKSEL_1_FIELD_MASK,
    0,
    GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG_1_CFGPRGCLKSEL_1_FIELD_WIDTH,
    GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG_1_CFGPRGCLKSEL_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG_1_RESERVED0
 ******************************************************************************/
const ru_field_rec GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG_1_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG_1_RESERVED0_FIELD_MASK,
    0,
    GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG_1_RESERVED0_FIELD_WIDTH,
    GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG_1_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG_1_CFGPRGCLKDIVIDE_1
 ******************************************************************************/
const ru_field_rec GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG_1_CFGPRGCLKDIVIDE_1_FIELD =
{
    "CFGPRGCLKDIVIDE_1",
#if RU_INCLUDE_DESC
    "",
    "Divider value for programmable clock output. The input for the"
    "programmable clock is selected by cfgPrgClkSel, below. The output"
    "frequency of the programmable clock is as follows:"
    "0: Pass through selected clock"
    "n >= cfgPrgClkDenom_1 : numerator of the fractional divider"
    "The divide ratio = cfgPrgClkDivide_1 / cfgPrgClkDenom_1"
    ""
    "Value should be programmed after programming cfgPrgClkDenom_1 since"
    "related counter only clear after the programming of"
    "cfgPrgClkDivide_1.",
#endif
    GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG_1_CFGPRGCLKDIVIDE_1_FIELD_MASK,
    0,
    GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG_1_CFGPRGCLKDIVIDE_1_FIELD_WIDTH,
    GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG_1_CFGPRGCLKDIVIDE_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG2_1_RESERVED0
 ******************************************************************************/
const ru_field_rec GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG2_1_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG2_1_RESERVED0_FIELD_MASK,
    0,
    GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG2_1_RESERVED0_FIELD_WIDTH,
    GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG2_1_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG2_1_CFGPRGCLKDENOM_1
 ******************************************************************************/
const ru_field_rec GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG2_1_CFGPRGCLKDENOM_1_FIELD =
{
    "CFGPRGCLKDENOM_1",
#if RU_INCLUDE_DESC
    "",
    "This value serves as the denominator of the factional divide.  The"
    "default is 0x1000 which provides a 4096 value.",
#endif
    GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG2_1_CFGPRGCLKDENOM_1_FIELD_MASK,
    0,
    GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG2_1_CFGPRGCLKDENOM_1_FIELD_WIDTH,
    GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG2_1_CFGPRGCLKDENOM_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

#endif /* RU_INCLUDE_FIELD_DB */

/******************************************************************************
 * Register: GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG_FIELDS[] =
{
    &GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG_CFGPRGCLKSEL_FIELD,
    &GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG_RESERVED0_FIELD,
    &GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG_CFGPRGCLKDIVIDE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG_REG = 
{
    "ADDR_GPON_CLK_PRG_CONFIG",
#if RU_INCLUDE_DESC
    "ADDR_GPON_CLK_PRG_CONFIG Register",
    "The register controls the Programmable Divider (ProgDiv) function for"
    "I2S."
    "Note: Writing this register has the side-effect of clearing the"
    "programmable clock divider circuit."
    "This allows for near-instantaneous updates of the clock divider output"
    "frequency."
    ""
    "Table of Useful Divider Values"
    "Input Clock Freq. (MHz) Desired Output Frequency Divider"
    "cfgPrgClkDivide value (hex) cfgPrgClkDenom value (hex)"
    "125      10 MHz   12.5"
    "0xC800       0x1000"
    "125      8 KHz    15625"
    "0x3D09000       0x1000",
#endif
    GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG_REG_OFFSET,
    0,
    0,
    14,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG2
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG2_FIELDS[] =
{
    &GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG2_RESERVED0_FIELD,
    &GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG2_CFGPRGCLKDENOM_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG2_REG = 
{
    "ADDR_GPON_CLK_PRG_CONFIG2",
#if RU_INCLUDE_DESC
    "ADDR_GPON_CLK_PRG_CONFIG2 Register",
    "",
#endif
    GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG2_REG_OFFSET,
    0,
    0,
    15,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG2_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG_1
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG_1_FIELDS[] =
{
    &GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG_1_CFGPRGCLKSEL_1_FIELD,
    &GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG_1_RESERVED0_FIELD,
    &GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG_1_CFGPRGCLKDIVIDE_1_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG_1_REG = 
{
    "ADDR_GPON_CLK_PRG_CONFIG_1",
#if RU_INCLUDE_DESC
    "ADDR_GPON_CLK_PRG_CONFIG_1 Register",
    "The register controls the Programmable Divider (ProgDiv) function for"
    "PCM."
    "Note: Writing this register has the side-effect of clearing the"
    "programmable clock divider circuit."
    "This allows for near-instantaneous updates of the clock divider output"
    "frequency."
    ""
    "Table of Useful Divider Values"
    "Input Clock Freq. (MHz) Desired Output Frequency Divider"
    "cfgPrgClkDivide value (hex) cfgPrgClkDenom value (hex)"
    "125      10 MHz   12.5"
    "0xC800       0x1000"
    "125      8 KHz    15625"
    "0x3D09000       0x1000",
#endif
    GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG_1_REG_OFFSET,
    0,
    0,
    16,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG_1_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG2_1
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG2_1_FIELDS[] =
{
    &GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG2_1_RESERVED0_FIELD,
    &GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG2_1_CFGPRGCLKDENOM_1_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG2_1_REG = 
{
    "ADDR_GPON_CLK_PRG_CONFIG2_1",
#if RU_INCLUDE_DESC
    "ADDR_GPON_CLK_PRG_CONFIG2_1 Register",
    "",
#endif
    GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG2_1_REG_OFFSET,
    0,
    0,
    17,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG2_1_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Block: GPON_CLK_PRG_SWCH
 ******************************************************************************/
static const ru_reg_rec *GPON_CLK_PRG_SWCH_REGS[] =
{
    &GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG_REG,
    &GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG2_REG,
    &GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG_1_REG,
    &GPON_CLK_PRG_SWCH_ADDR_GPON_CLK_PRG_CONFIG2_1_REG,
};

static unsigned long GPON_CLK_PRG_SWCH_ADDRS[] =
{
    0x802e0340,
};

const ru_block_rec GPON_CLK_PRG_SWCH_BLOCK = 
{
    "GPON_CLK_PRG_SWCH",
    GPON_CLK_PRG_SWCH_ADDRS,
    1,
    4,
    GPON_CLK_PRG_SWCH_REGS
};

/* End of file GPON_CLK_PRG_SWCH.c */
