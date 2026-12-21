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
 * Field: WAN_XXVIF_CTL_RXENCRYPTEN
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_CTL_RXENCRYPTEN_FIELD =
{
    "RXENCRYPTEN",
#if RU_INCLUDE_DESC
    "",
    "Global downstream receive encryption enable : 0 - Normal operation;"
    "1 - Enable encryption.",
#endif
    WAN_XXVIF_CTL_RXENCRYPTEN_FIELD_MASK,
    0,
    WAN_XXVIF_CTL_RXENCRYPTEN_FIELD_WIDTH,
    WAN_XXVIF_CTL_RXENCRYPTEN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_CTL_CFGDISRXDASAENCRPT
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_CTL_CFGDISRXDASAENCRPT_FIELD =
{
    "CFGDISRXDASAENCRPT",
#if RU_INCLUDE_DESC
    "",
    "Disable DA/SA downstream decryption : 0 - Normal operation; 1 -"
    "Disable DA/SA decryption.",
#endif
    WAN_XXVIF_CTL_CFGDISRXDASAENCRPT_FIELD_MASK,
    0,
    WAN_XXVIF_CTL_CFGDISRXDASAENCRPT_FIELD_WIDTH,
    WAN_XXVIF_CTL_CFGDISRXDASAENCRPT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_CTL_RXENCRYPTMODE
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_CTL_RXENCRYPTMODE_FIELD =
{
    "RXENCRYPTMODE",
#if RU_INCLUDE_DESC
    "",
    "Downstream receive security mode : 0 - Zero overhead; 2 - 802.1ae; 3"
    "- 3Churn.",
#endif
    WAN_XXVIF_CTL_RXENCRYPTMODE_FIELD_MASK,
    0,
    WAN_XXVIF_CTL_RXENCRYPTMODE_FIELD_WIDTH,
    WAN_XXVIF_CTL_RXENCRYPTMODE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_CTL_TXENCRYPTEN
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_CTL_TXENCRYPTEN_FIELD =
{
    "TXENCRYPTEN",
#if RU_INCLUDE_DESC
    "",
    "Global upstream transmit encryption enable : 0 - Normal operation;"
    "1 - Enable encryption.",
#endif
    WAN_XXVIF_CTL_TXENCRYPTEN_FIELD_MASK,
    0,
    WAN_XXVIF_CTL_TXENCRYPTEN_FIELD_WIDTH,
    WAN_XXVIF_CTL_TXENCRYPTEN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_CTL_CFGDISTXDASAENCRPT
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_CTL_CFGDISTXDASAENCRPT_FIELD =
{
    "CFGDISTXDASAENCRPT",
#if RU_INCLUDE_DESC
    "",
    "Disable DA/SA upstream encryption : 0 - Normal operation; 1 -"
    "Disable DA/SA encryption.",
#endif
    WAN_XXVIF_CTL_CFGDISTXDASAENCRPT_FIELD_MASK,
    0,
    WAN_XXVIF_CTL_CFGDISTXDASAENCRPT_FIELD_WIDTH,
    WAN_XXVIF_CTL_CFGDISTXDASAENCRPT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_CTL_TXENCRYPTMODE
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_CTL_TXENCRYPTMODE_FIELD =
{
    "TXENCRYPTMODE",
#if RU_INCLUDE_DESC
    "",
    "Upstream transmit security mode : 0 - Zero overhead; 2 - 802.1ae.",
#endif
    WAN_XXVIF_CTL_TXENCRYPTMODE_FIELD_MASK,
    0,
    WAN_XXVIF_CTL_TXENCRYPTMODE_FIELD_WIDTH,
    WAN_XXVIF_CTL_TXENCRYPTMODE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_CTL_CFGENCRC8BITFLIP
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_CTL_CFGENCRC8BITFLIP_FIELD =
{
    "CFGENCRC8BITFLIP",
#if RU_INCLUDE_DESC
    "",
    "Enable CRC8 bit flip.",
#endif
    WAN_XXVIF_CTL_CFGENCRC8BITFLIP_FIELD_MASK,
    0,
    WAN_XXVIF_CTL_CFGENCRC8BITFLIP_FIELD_WIDTH,
    WAN_XXVIF_CTL_CFGENCRC8BITFLIP_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_CTL_CFGLLIDMODEMSK
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_CTL_CFGLLIDMODEMSK_FIELD =
{
    "CFGLLIDMODEMSK",
#if RU_INCLUDE_DESC
    "",
    "Masks MSB of 16 bit raw LLID for Index translation."
    "0: Don't mask, look at full 16 bits."
    "1: Mask bit[15], map based on [14:0].",
#endif
    WAN_XXVIF_CTL_CFGLLIDMODEMSK_FIELD_MASK,
    0,
    WAN_XXVIF_CTL_CFGLLIDMODEMSK_FIELD_WIDTH,
    WAN_XXVIF_CTL_CFGLLIDMODEMSK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_CTL_CFGXPNBADCRC32
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_CTL_CFGXPNBADCRC32_FIELD =
{
    "CFGXPNBADCRC32",
#if RU_INCLUDE_DESC
    "",
    "Enable bad upstream FCS generation :  0 - Normal operation; 1 -"
    "Enable bad FCS generation of 0's.",
#endif
    WAN_XXVIF_CTL_CFGXPNBADCRC32_FIELD_MASK,
    0,
    WAN_XXVIF_CTL_CFGXPNBADCRC32_FIELD_WIDTH,
    WAN_XXVIF_CTL_CFGXPNBADCRC32_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_CTL_CFGDISDISCINFO
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_CTL_CFGDISDISCINFO_FIELD =
{
    "CFGDISDISCINFO",
#if RU_INCLUDE_DESC
    "",
    "Disable Discovery Info field : 0 - Normal operation; 1 - Disable"
    "DISCOVERY info.",
#endif
    WAN_XXVIF_CTL_CFGDISDISCINFO_FIELD_MASK,
    0,
    WAN_XXVIF_CTL_CFGDISDISCINFO_FIELD_WIDTH,
    WAN_XXVIF_CTL_CFGDISDISCINFO_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_CTL_CFGTXFCS2BMODE
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_CTL_CFGTXFCS2BMODE_FIELD =
{
    "CFGTXFCS2BMODE",
#if RU_INCLUDE_DESC
    "",
    "Configure TX FCS mode : 0 - 1 bit; 1 - 2 bits.",
#endif
    WAN_XXVIF_CTL_CFGTXFCS2BMODE_FIELD_MASK,
    0,
    WAN_XXVIF_CTL_CFGTXFCS2BMODE_FIELD_WIDTH,
    WAN_XXVIF_CTL_CFGTXFCS2BMODE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_CTL_CFGPMCTXENCRC8BAD
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_CTL_CFGPMCTXENCRC8BAD_FIELD =
{
    "CFGPMCTXENCRC8BAD",
#if RU_INCLUDE_DESC
    "",
    "Enable upstream bad CRC8 transmission : 0 - Normal operation; 1 -"
    "Enable bad CRC8 generation.",
#endif
    WAN_XXVIF_CTL_CFGPMCTXENCRC8BAD_FIELD_MASK,
    0,
    WAN_XXVIF_CTL_CFGPMCTXENCRC8BAD_FIELD_WIDTH,
    WAN_XXVIF_CTL_CFGPMCTXENCRC8BAD_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_CTL_CFGENP2P
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_CTL_CFGENP2P_FIELD =
{
    "CFGENP2P",
#if RU_INCLUDE_DESC
    "",
    "Enable point-2-point mode for downstream and upstream :"
    "0 - PON mode. Upstream's preamble will be of type 0x55_55_d5_55."
    "Downstream expects the same preamble type else packet will be"
    "aborted. CRC8 checking is configurable by bit \"cfgPmcRxEnCrc8Chk\"."
    "1 - P2P mode.  Upstream's preamble will be of type 0x55_55_55_55."
    "Downstream expects the same preamble type else packet will be"
    "aborted.  CRC8 checking will be disabled.",
#endif
    WAN_XXVIF_CTL_CFGENP2P_FIELD_MASK,
    0,
    WAN_XXVIF_CTL_CFGENP2P_FIELD_WIDTH,
    WAN_XXVIF_CTL_CFGENP2P_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_CTL_CFGLLIDPROMISCUOUSMODE
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_CTL_CFGLLIDPROMISCUOUSMODE_FIELD =
{
    "CFGLLIDPROMISCUOUSMODE",
#if RU_INCLUDE_DESC
    "",
    "All unmapped LLIDs will be redirected and mapped to Index 0"
    "0: Unmapped LLIDs will appear to be unmapped to EPN;"
    "1: Unmapped LLIs will appear on Index 0 to EPN.\",",
#endif
    WAN_XXVIF_CTL_CFGLLIDPROMISCUOUSMODE_FIELD_MASK,
    0,
    WAN_XXVIF_CTL_CFGLLIDPROMISCUOUSMODE_FIELD_WIDTH,
    WAN_XXVIF_CTL_CFGLLIDPROMISCUOUSMODE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_CTL_CFGENPONPREAMBLE
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_CTL_CFGENPONPREAMBLE_FIELD =
{
    "CFGENPONPREAMBLE",
#if RU_INCLUDE_DESC
    "",
    "Enable PON preamble : 0 - Active Ethernet; 1 - PON.",
#endif
    WAN_XXVIF_CTL_CFGENPONPREAMBLE_FIELD_MASK,
    0,
    WAN_XXVIF_CTL_CFGENPONPREAMBLE_FIELD_WIDTH,
    WAN_XXVIF_CTL_CFGENPONPREAMBLE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_CTL_CFGPMCRXENCRC8CHK
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_CTL_CFGPMCRXENCRC8CHK_FIELD =
{
    "CFGPMCRXENCRC8CHK",
#if RU_INCLUDE_DESC
    "",
    "Enable PMC-RX checking of CRC8 : 0 - Disable; 1 - Enable.",
#endif
    WAN_XXVIF_CTL_CFGPMCRXENCRC8CHK_FIELD_MASK,
    0,
    WAN_XXVIF_CTL_CFGPMCRXENCRC8CHK_FIELD_WIDTH,
    WAN_XXVIF_CTL_CFGPMCRXENCRC8CHK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_CTL_CFGENTX1588
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_CTL_CFGENTX1588_FIELD =
{
    "CFGENTX1588",
#if RU_INCLUDE_DESC
    "",
    "Enable downstream 1588 timestamping.",
#endif
    WAN_XXVIF_CTL_CFGENTX1588_FIELD_MASK,
    0,
    WAN_XXVIF_CTL_CFGENTX1588_FIELD_WIDTH,
    WAN_XXVIF_CTL_CFGENTX1588_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_CTL_CFGFECEN
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_CTL_CFGFECEN_FIELD =
{
    "CFGFECEN",
#if RU_INCLUDE_DESC
    "",
    "Enable upstream FEC : 0 - no FEC.  1 - FEC.",
#endif
    WAN_XXVIF_CTL_CFGFECEN_FIELD_MASK,
    0,
    WAN_XXVIF_CTL_CFGFECEN_FIELD_WIDTH,
    WAN_XXVIF_CTL_CFGFECEN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_CTL_CFGDISTXMANAGEENCRPT
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_CTL_CFGDISTXMANAGEENCRPT_FIELD =
{
    "CFGDISTXMANAGEENCRPT",
#if RU_INCLUDE_DESC
    "",
    "Disable management packet encryption, as define by"
    "XXVIF_MANAGE_PKT_TYPE. 0 - Normal Operation.  1 - Disable management"
    "encryption. Not applicable for 3Churn.",
#endif
    WAN_XXVIF_CTL_CFGDISTXMANAGEENCRPT_FIELD_MASK,
    0,
    WAN_XXVIF_CTL_CFGDISTXMANAGEENCRPT_FIELD_WIDTH,
    WAN_XXVIF_CTL_CFGDISTXMANAGEENCRPT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_CTL_CFGENTXFCSAPPEND
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_CTL_CFGENTXFCSAPPEND_FIELD =
{
    "CFGENTXFCSAPPEND",
#if RU_INCLUDE_DESC
    "",
    "Enable TX FCS append mode.",
#endif
    WAN_XXVIF_CTL_CFGENTXFCSAPPEND_FIELD_MASK,
    0,
    WAN_XXVIF_CTL_CFGENTXFCSAPPEND_FIELD_WIDTH,
    WAN_XXVIF_CTL_CFGENTXFCSAPPEND_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_CTL_CFGENUP10GSHORTIPG
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_CTL_CFGENUP10GSHORTIPG_FIELD =
{
    "CFGENUP10GSHORTIPG",
#if RU_INCLUDE_DESC
    "",
    "Enable 10G P2P short IPG, ranging 5 - 12 bytes.",
#endif
    WAN_XXVIF_CTL_CFGENUP10GSHORTIPG_FIELD_MASK,
    0,
    WAN_XXVIF_CTL_CFGENUP10GSHORTIPG_FIELD_WIDTH,
    WAN_XXVIF_CTL_CFGENUP10GSHORTIPG_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_CTL_XXVIFNOTRDY
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_CTL_XXVIFNOTRDY_FIELD =
{
    "XXVIFNOTRDY",
#if RU_INCLUDE_DESC
    "",
    "XXVIF not ready indication due to RAM init :  1 - Not ready. 0 -"
    "Ready for operation.  All RAMs are initialized to 0's.",
#endif
    WAN_XXVIF_CTL_XXVIFNOTRDY_FIELD_MASK,
    0,
    WAN_XXVIF_CTL_XXVIFNOTRDY_FIELD_WIDTH,
    WAN_XXVIF_CTL_XXVIFNOTRDY_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_CTL_XXVIFDTPORTRSTN
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_CTL_XXVIFDTPORTRSTN_FIELD =
{
    "XXVIFDTPORTRSTN",
#if RU_INCLUDE_DESC
    "",
    "Active low reset for RAM data port. RAM init starts upon"
    "deassertion.  Bit xxvifNotRdy is to be polled for completion",
#endif
    WAN_XXVIF_CTL_XXVIFDTPORTRSTN_FIELD_MASK,
    0,
    WAN_XXVIF_CTL_XXVIFDTPORTRSTN_FIELD_WIDTH,
    WAN_XXVIF_CTL_XXVIFDTPORTRSTN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_CTL_XPNTXRSTN
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_CTL_XPNTXRSTN_FIELD =
{
    "XPNTXRSTN",
#if RU_INCLUDE_DESC
    "",
    "Reset control for transmit XPN module.0 - Reset. 1 - Normal"
    "Operation.",
#endif
    WAN_XXVIF_CTL_XPNTXRSTN_FIELD_MASK,
    0,
    WAN_XXVIF_CTL_XPNTXRSTN_FIELD_WIDTH,
    WAN_XXVIF_CTL_XPNTXRSTN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_CTL_PMCTXRSTN
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_CTL_PMCTXRSTN_FIELD =
{
    "PMCTXRSTN",
#if RU_INCLUDE_DESC
    "",
    "Reset control for transmit PMC module.0 - Reset. 1 - Normal"
    "Operation.",
#endif
    WAN_XXVIF_CTL_PMCTXRSTN_FIELD_MASK,
    0,
    WAN_XXVIF_CTL_PMCTXRSTN_FIELD_WIDTH,
    WAN_XXVIF_CTL_PMCTXRSTN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_CTL_SECTXRSTN
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_CTL_SECTXRSTN_FIELD =
{
    "SECTXRSTN",
#if RU_INCLUDE_DESC
    "",
    "Reset control for transmit security module. 0 - Reset. 1 - Normal"
    "Operation.",
#endif
    WAN_XXVIF_CTL_SECTXRSTN_FIELD_MASK,
    0,
    WAN_XXVIF_CTL_SECTXRSTN_FIELD_WIDTH,
    WAN_XXVIF_CTL_SECTXRSTN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_CTL_CFGDISTXOAMENCRPT
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_CTL_CFGDISTXOAMENCRPT_FIELD =
{
    "CFGDISTXOAMENCRPT",
#if RU_INCLUDE_DESC
    "",
    "Disable OAM encryption. 0 - Normal Operation.  1 - Disable MPCP"
    "encryption.",
#endif
    WAN_XXVIF_CTL_CFGDISTXOAMENCRPT_FIELD_MASK,
    0,
    WAN_XXVIF_CTL_CFGDISTXOAMENCRPT_FIELD_WIDTH,
    WAN_XXVIF_CTL_CFGDISTXOAMENCRPT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_CTL_CFGDISTXMPCPENCRPT
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_CTL_CFGDISTXMPCPENCRPT_FIELD =
{
    "CFGDISTXMPCPENCRPT",
#if RU_INCLUDE_DESC
    "",
    "Disable MPCP encryption. 0 - Normal Operation.  1 - Disable MPCP"
    "encryption.",
#endif
    WAN_XXVIF_CTL_CFGDISTXMPCPENCRPT_FIELD_MASK,
    0,
    WAN_XXVIF_CTL_CFGDISTXMPCPENCRPT_FIELD_WIDTH,
    WAN_XXVIF_CTL_CFGDISTXMPCPENCRPT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_CTL_PMCRXRSTN
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_CTL_PMCRXRSTN_FIELD =
{
    "PMCRXRSTN",
#if RU_INCLUDE_DESC
    "",
    "Reset control for receive PMC module.0 - Reset. 1 - Normal"
    "Operation.",
#endif
    WAN_XXVIF_CTL_PMCRXRSTN_FIELD_MASK,
    0,
    WAN_XXVIF_CTL_PMCRXRSTN_FIELD_WIDTH,
    WAN_XXVIF_CTL_PMCRXRSTN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_CTL_SECRXRSTN
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_CTL_SECRXRSTN_FIELD =
{
    "SECRXRSTN",
#if RU_INCLUDE_DESC
    "",
    "Reset control for receive security module. 0 - Reset. 1 - Normal"
    "Operation.",
#endif
    WAN_XXVIF_CTL_SECRXRSTN_FIELD_MASK,
    0,
    WAN_XXVIF_CTL_SECRXRSTN_FIELD_WIDTH,
    WAN_XXVIF_CTL_SECRXRSTN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_INT_STATUS_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_INT_STATUS_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_XXVIF_INT_STATUS_RESERVED0_FIELD_MASK,
    0,
    WAN_XXVIF_INT_STATUS_RESERVED0_FIELD_WIDTH,
    WAN_XXVIF_INT_STATUS_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_INT_STATUS_TXKEY_ERR_EV_INT
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_INT_STATUS_TXKEY_ERR_EV_INT_FIELD =
{
    "TXKEY_ERR_EV_INT",
#if RU_INCLUDE_DESC
    "",
    "[NON-FATAL] Indicates ECC error detected in TX key RAM."
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_XXVIF_INT_STATUS_TXKEY_ERR_EV_INT_FIELD_MASK,
    0,
    WAN_XXVIF_INT_STATUS_TXKEY_ERR_EV_INT_FIELD_WIDTH,
    WAN_XXVIF_INT_STATUS_TXKEY_ERR_EV_INT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_INT_STATUS_RXKEY_ERR_EV_3_INT
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_INT_STATUS_RXKEY_ERR_EV_3_INT_FIELD =
{
    "RXKEY_ERR_EV_3_INT",
#if RU_INCLUDE_DESC
    "",
    "[NON-FATAL] Indicates ECC error detected in RX key RAM."
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_XXVIF_INT_STATUS_RXKEY_ERR_EV_3_INT_FIELD_MASK,
    0,
    WAN_XXVIF_INT_STATUS_RXKEY_ERR_EV_3_INT_FIELD_WIDTH,
    WAN_XXVIF_INT_STATUS_RXKEY_ERR_EV_3_INT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_INT_STATUS_RXKEY_ERR_EV_2_INT
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_INT_STATUS_RXKEY_ERR_EV_2_INT_FIELD =
{
    "RXKEY_ERR_EV_2_INT",
#if RU_INCLUDE_DESC
    "",
    "[NON-FATAL] Indicates ECC error detected in RX key RAM."
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_XXVIF_INT_STATUS_RXKEY_ERR_EV_2_INT_FIELD_MASK,
    0,
    WAN_XXVIF_INT_STATUS_RXKEY_ERR_EV_2_INT_FIELD_WIDTH,
    WAN_XXVIF_INT_STATUS_RXKEY_ERR_EV_2_INT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_INT_STATUS_RXKEY_ERR_EV_1_INT
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_INT_STATUS_RXKEY_ERR_EV_1_INT_FIELD =
{
    "RXKEY_ERR_EV_1_INT",
#if RU_INCLUDE_DESC
    "",
    "[NON-FATAL] Indicates ECC error detected in RX key RAM."
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_XXVIF_INT_STATUS_RXKEY_ERR_EV_1_INT_FIELD_MASK,
    0,
    WAN_XXVIF_INT_STATUS_RXKEY_ERR_EV_1_INT_FIELD_WIDTH,
    WAN_XXVIF_INT_STATUS_RXKEY_ERR_EV_1_INT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_INT_STATUS_RXKEY_ERR_EV_0_INT
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_INT_STATUS_RXKEY_ERR_EV_0_INT_FIELD =
{
    "RXKEY_ERR_EV_0_INT",
#if RU_INCLUDE_DESC
    "",
    "[NON-FATAL] Indicates ECC error detected in RX key RAM."
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_XXVIF_INT_STATUS_RXKEY_ERR_EV_0_INT_FIELD_MASK,
    0,
    WAN_XXVIF_INT_STATUS_RXKEY_ERR_EV_0_INT_FIELD_WIDTH,
    WAN_XXVIF_INT_STATUS_RXKEY_ERR_EV_0_INT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_INT_STATUS_RESERVED1
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_INT_STATUS_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_XXVIF_INT_STATUS_RESERVED1_FIELD_MASK,
    0,
    WAN_XXVIF_INT_STATUS_RESERVED1_FIELD_WIDTH,
    WAN_XXVIF_INT_STATUS_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_INT_STATUS_ONESTEPDETCTWTFRAG
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_INT_STATUS_ONESTEPDETCTWTFRAG_FIELD =
{
    "ONESTEPDETCTWTFRAG",
#if RU_INCLUDE_DESC
    "",
    "Indicated one-step 1588 was detected on a fragmented link.  This is"
    "unsupported."
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_XXVIF_INT_STATUS_ONESTEPDETCTWTFRAG_FIELD_MASK,
    0,
    WAN_XXVIF_INT_STATUS_ONESTEPDETCTWTFRAG_FIELD_WIDTH,
    WAN_XXVIF_INT_STATUS_ONESTEPDETCTWTFRAG_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_INT_STATUS_TS1588PKTABORT
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_INT_STATUS_TS1588PKTABORT_FIELD =
{
    "TS1588PKTABORT",
#if RU_INCLUDE_DESC
    "",
    "Indicated 1588 timestamp packet was aborted due to illegal checksum"
    "or timestamp offsets."
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_XXVIF_INT_STATUS_TS1588PKTABORT_FIELD_MASK,
    0,
    WAN_XXVIF_INT_STATUS_TS1588PKTABORT_FIELD_WIDTH,
    WAN_XXVIF_INT_STATUS_TS1588PKTABORT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_INT_STATUS_TS1588TWOSTEPFF
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_INT_STATUS_TS1588TWOSTEPFF_FIELD =
{
    "TS1588TWOSTEPFF",
#if RU_INCLUDE_DESC
    "",
    "Indicates timestamp in two step FIFO is available for reading. The"
    "48-bits value is provided by registers"
    "XXVIF_UP_1588_TWO_STEP_TS_VALUE_HI/XXVIF_UP_1588_TWO_STEP_TS_VALUE_L"
    "O."
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_XXVIF_INT_STATUS_TS1588TWOSTEPFF_FIELD_MASK,
    0,
    WAN_XXVIF_INT_STATUS_TS1588TWOSTEPFF_FIELD_WIDTH,
    WAN_XXVIF_INT_STATUS_TS1588TWOSTEPFF_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_INT_STATUS_RESERVED2
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_INT_STATUS_RESERVED2_FIELD =
{
    "RESERVED2",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_XXVIF_INT_STATUS_RESERVED2_FIELD_MASK,
    0,
    WAN_XXVIF_INT_STATUS_RESERVED2_FIELD_WIDTH,
    WAN_XXVIF_INT_STATUS_RESERVED2_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_INT_STATUS_DATAEXCEEDENVSIZE
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_INT_STATUS_DATAEXCEEDENVSIZE_FIELD =
{
    "DATAEXCEEDENVSIZE",
#if RU_INCLUDE_DESC
    "",
    "[NON-FATAL] Indicates data transfer exceed envelop size."
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_XXVIF_INT_STATUS_DATAEXCEEDENVSIZE_FIELD_MASK,
    0,
    WAN_XXVIF_INT_STATUS_DATAEXCEEDENVSIZE_FIELD_WIDTH,
    WAN_XXVIF_INT_STATUS_DATAEXCEEDENVSIZE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_INT_STATUS_SECRXRPLYPRTCTABRTINT
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_INT_STATUS_SECRXRPLYPRTCTABRTINT_FIELD =
{
    "SECRXRPLYPRTCTABRTINT",
#if RU_INCLUDE_DESC
    "",
    "[NON-FATAL] Applicable only in 802.1ae security.  Indicates the"
    "received packet was aborted due to replay protection."
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_XXVIF_INT_STATUS_SECRXRPLYPRTCTABRTINT_FIELD_MASK,
    0,
    WAN_XXVIF_INT_STATUS_SECRXRPLYPRTCTABRTINT_FIELD_WIDTH,
    WAN_XXVIF_INT_STATUS_SECRXRPLYPRTCTABRTINT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_INT_STATUS_SECTXPKTNUMMAXINT
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_INT_STATUS_SECTXPKTNUMMAXINT_FIELD =
{
    "SECTXPKTNUMMAXINT",
#if RU_INCLUDE_DESC
    "",
    "[NON-FATAL] Applicable only in 802.1ae security.  Indicates the"
    "transmit packet number exceeded the maximum threshold and about to"
    "overflow.  Threshold is programmed in register"
    "XXVIF_AE_PKTNUM_THRESH."
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_XXVIF_INT_STATUS_SECTXPKTNUMMAXINT_FIELD_MASK,
    0,
    WAN_XXVIF_INT_STATUS_SECTXPKTNUMMAXINT_FIELD_WIDTH,
    WAN_XXVIF_INT_STATUS_SECTXPKTNUMMAXINT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_INT_STATUS_RESERVED3
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_INT_STATUS_RESERVED3_FIELD =
{
    "RESERVED3",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_XXVIF_INT_STATUS_RESERVED3_FIELD_MASK,
    0,
    WAN_XXVIF_INT_STATUS_RESERVED3_FIELD_WIDTH,
    WAN_XXVIF_INT_STATUS_RESERVED3_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_INT_STATUS_TSFULLUPDINT
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_INT_STATUS_TSFULLUPDINT_FIELD =
{
    "TSFULLUPDINT",
#if RU_INCLUDE_DESC
    "",
    "Indicates full MPCP timestamp update due to value greater than"
    "threshold programmed into cfgTsFullUpdThr in register"
    "XXVIF_TS_UPDATE."
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_XXVIF_INT_STATUS_TSFULLUPDINT_FIELD_MASK,
    0,
    WAN_XXVIF_INT_STATUS_TSFULLUPDINT_FIELD_WIDTH,
    WAN_XXVIF_INT_STATUS_TSFULLUPDINT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_INT_STATUS_RESERVED4
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_INT_STATUS_RESERVED4_FIELD =
{
    "RESERVED4",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_XXVIF_INT_STATUS_RESERVED4_FIELD_MASK,
    0,
    WAN_XXVIF_INT_STATUS_RESERVED4_FIELD_WIDTH,
    WAN_XXVIF_INT_STATUS_RESERVED4_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_INT_STATUS_NEGTIMEINT
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_INT_STATUS_NEGTIMEINT_FIELD =
{
    "NEGTIMEINT",
#if RU_INCLUDE_DESC
    "",
    "[FATAL] Indicates scheduled transmit time is negative, relative to"
    "the current MPCP time."
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_XXVIF_INT_STATUS_NEGTIMEINT_FIELD_MASK,
    0,
    WAN_XXVIF_INT_STATUS_NEGTIMEINT_FIELD_WIDTH,
    WAN_XXVIF_INT_STATUS_NEGTIMEINT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_INT_STATUS_PMCTSJTTRINT
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_INT_STATUS_PMCTSJTTRINT_FIELD =
{
    "PMCTSJTTRINT",
#if RU_INCLUDE_DESC
    "",
    "[NON-FATAL] Indicates the magnitude of the MPCP timestamp updated"
    "exceeded the value programmed into XXVIF_TS_JITTER_THRESH register."
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_XXVIF_INT_STATUS_PMCTSJTTRINT_FIELD_MASK,
    0,
    WAN_XXVIF_INT_STATUS_PMCTSJTTRINT_FIELD_WIDTH,
    WAN_XXVIF_INT_STATUS_PMCTSJTTRINT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_INT_STATUS_SECRXOUTFFOVRFLWINT
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_INT_STATUS_SECRXOUTFFOVRFLWINT_FIELD =
{
    "SECRXOUTFFOVRFLWINT",
#if RU_INCLUDE_DESC
    "",
    "[FATAL] Indicates SEC-RX output FIFO overflowed."
    "W1TC register: Writing 1 will clear the register",
#endif
    WAN_XXVIF_INT_STATUS_SECRXOUTFFOVRFLWINT_FIELD_MASK,
    0,
    WAN_XXVIF_INT_STATUS_SECRXOUTFFOVRFLWINT_FIELD_WIDTH,
    WAN_XXVIF_INT_STATUS_SECRXOUTFFOVRFLWINT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_INT_MASK_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_INT_MASK_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_XXVIF_INT_MASK_RESERVED0_FIELD_MASK,
    0,
    WAN_XXVIF_INT_MASK_RESERVED0_FIELD_WIDTH,
    WAN_XXVIF_INT_MASK_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_INT_MASK_MSK_TXKEY_ERR_EV_3_INT
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_INT_MASK_MSK_TXKEY_ERR_EV_3_INT_FIELD =
{
    "MSK_TXKEY_ERR_EV_3_INT",
#if RU_INCLUDE_DESC
    "",
    "Interrupt mask.",
#endif
    WAN_XXVIF_INT_MASK_MSK_TXKEY_ERR_EV_3_INT_FIELD_MASK,
    0,
    WAN_XXVIF_INT_MASK_MSK_TXKEY_ERR_EV_3_INT_FIELD_WIDTH,
    WAN_XXVIF_INT_MASK_MSK_TXKEY_ERR_EV_3_INT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_INT_MASK_MSK_RXKEY_ERR_EV_3_INT
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_INT_MASK_MSK_RXKEY_ERR_EV_3_INT_FIELD =
{
    "MSK_RXKEY_ERR_EV_3_INT",
#if RU_INCLUDE_DESC
    "",
    "Interrupt mask.",
#endif
    WAN_XXVIF_INT_MASK_MSK_RXKEY_ERR_EV_3_INT_FIELD_MASK,
    0,
    WAN_XXVIF_INT_MASK_MSK_RXKEY_ERR_EV_3_INT_FIELD_WIDTH,
    WAN_XXVIF_INT_MASK_MSK_RXKEY_ERR_EV_3_INT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_INT_MASK_MSK_RXKEY_ERR_EV_2_INT
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_INT_MASK_MSK_RXKEY_ERR_EV_2_INT_FIELD =
{
    "MSK_RXKEY_ERR_EV_2_INT",
#if RU_INCLUDE_DESC
    "",
    "Interrupt mask.",
#endif
    WAN_XXVIF_INT_MASK_MSK_RXKEY_ERR_EV_2_INT_FIELD_MASK,
    0,
    WAN_XXVIF_INT_MASK_MSK_RXKEY_ERR_EV_2_INT_FIELD_WIDTH,
    WAN_XXVIF_INT_MASK_MSK_RXKEY_ERR_EV_2_INT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_INT_MASK_MSK_RXKEY_ERR_EV_1_INT
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_INT_MASK_MSK_RXKEY_ERR_EV_1_INT_FIELD =
{
    "MSK_RXKEY_ERR_EV_1_INT",
#if RU_INCLUDE_DESC
    "",
    "Interrupt mask.",
#endif
    WAN_XXVIF_INT_MASK_MSK_RXKEY_ERR_EV_1_INT_FIELD_MASK,
    0,
    WAN_XXVIF_INT_MASK_MSK_RXKEY_ERR_EV_1_INT_FIELD_WIDTH,
    WAN_XXVIF_INT_MASK_MSK_RXKEY_ERR_EV_1_INT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_INT_MASK_MSK_RXKEY_ERR_EV_0_INT
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_INT_MASK_MSK_RXKEY_ERR_EV_0_INT_FIELD =
{
    "MSK_RXKEY_ERR_EV_0_INT",
#if RU_INCLUDE_DESC
    "",
    "Interrupt mask.",
#endif
    WAN_XXVIF_INT_MASK_MSK_RXKEY_ERR_EV_0_INT_FIELD_MASK,
    0,
    WAN_XXVIF_INT_MASK_MSK_RXKEY_ERR_EV_0_INT_FIELD_WIDTH,
    WAN_XXVIF_INT_MASK_MSK_RXKEY_ERR_EV_0_INT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_INT_MASK_RESERVED1
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_INT_MASK_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_XXVIF_INT_MASK_RESERVED1_FIELD_MASK,
    0,
    WAN_XXVIF_INT_MASK_RESERVED1_FIELD_WIDTH,
    WAN_XXVIF_INT_MASK_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_INT_MASK_ONESTEPDETCTWTFRAGMSK
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_INT_MASK_ONESTEPDETCTWTFRAGMSK_FIELD =
{
    "ONESTEPDETCTWTFRAGMSK",
#if RU_INCLUDE_DESC
    "",
    "Mask",
#endif
    WAN_XXVIF_INT_MASK_ONESTEPDETCTWTFRAGMSK_FIELD_MASK,
    0,
    WAN_XXVIF_INT_MASK_ONESTEPDETCTWTFRAGMSK_FIELD_WIDTH,
    WAN_XXVIF_INT_MASK_ONESTEPDETCTWTFRAGMSK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_INT_MASK_TS1588PKTABORTMSK
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_INT_MASK_TS1588PKTABORTMSK_FIELD =
{
    "TS1588PKTABORTMSK",
#if RU_INCLUDE_DESC
    "",
    "Mask",
#endif
    WAN_XXVIF_INT_MASK_TS1588PKTABORTMSK_FIELD_MASK,
    0,
    WAN_XXVIF_INT_MASK_TS1588PKTABORTMSK_FIELD_WIDTH,
    WAN_XXVIF_INT_MASK_TS1588PKTABORTMSK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_INT_MASK_TS1588TWOSTEPFFMSK
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_INT_MASK_TS1588TWOSTEPFFMSK_FIELD =
{
    "TS1588TWOSTEPFFMSK",
#if RU_INCLUDE_DESC
    "",
    "Mask",
#endif
    WAN_XXVIF_INT_MASK_TS1588TWOSTEPFFMSK_FIELD_MASK,
    0,
    WAN_XXVIF_INT_MASK_TS1588TWOSTEPFFMSK_FIELD_WIDTH,
    WAN_XXVIF_INT_MASK_TS1588TWOSTEPFFMSK_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_INT_MASK_RESERVED2
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_INT_MASK_RESERVED2_FIELD =
{
    "RESERVED2",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_XXVIF_INT_MASK_RESERVED2_FIELD_MASK,
    0,
    WAN_XXVIF_INT_MASK_RESERVED2_FIELD_WIDTH,
    WAN_XXVIF_INT_MASK_RESERVED2_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_INT_MASK_MSKDATAEXCEEDENVSIZE
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_INT_MASK_MSKDATAEXCEEDENVSIZE_FIELD =
{
    "MSKDATAEXCEEDENVSIZE",
#if RU_INCLUDE_DESC
    "",
    "Interrupt mask.",
#endif
    WAN_XXVIF_INT_MASK_MSKDATAEXCEEDENVSIZE_FIELD_MASK,
    0,
    WAN_XXVIF_INT_MASK_MSKDATAEXCEEDENVSIZE_FIELD_WIDTH,
    WAN_XXVIF_INT_MASK_MSKDATAEXCEEDENVSIZE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_INT_MASK_MSKSECRXREPLAYPROTCTABORT
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_INT_MASK_MSKSECRXREPLAYPROTCTABORT_FIELD =
{
    "MSKSECRXREPLAYPROTCTABORT",
#if RU_INCLUDE_DESC
    "",
    "Interrupt mask.",
#endif
    WAN_XXVIF_INT_MASK_MSKSECRXREPLAYPROTCTABORT_FIELD_MASK,
    0,
    WAN_XXVIF_INT_MASK_MSKSECRXREPLAYPROTCTABORT_FIELD_WIDTH,
    WAN_XXVIF_INT_MASK_MSKSECRXREPLAYPROTCTABORT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_INT_MASK_MSKPKTNUMTHRESHINT
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_INT_MASK_MSKPKTNUMTHRESHINT_FIELD =
{
    "MSKPKTNUMTHRESHINT",
#if RU_INCLUDE_DESC
    "",
    "Interrupt mask.",
#endif
    WAN_XXVIF_INT_MASK_MSKPKTNUMTHRESHINT_FIELD_MASK,
    0,
    WAN_XXVIF_INT_MASK_MSKPKTNUMTHRESHINT_FIELD_WIDTH,
    WAN_XXVIF_INT_MASK_MSKPKTNUMTHRESHINT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_INT_MASK_RESERVED3
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_INT_MASK_RESERVED3_FIELD =
{
    "RESERVED3",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_XXVIF_INT_MASK_RESERVED3_FIELD_MASK,
    0,
    WAN_XXVIF_INT_MASK_RESERVED3_FIELD_WIDTH,
    WAN_XXVIF_INT_MASK_RESERVED3_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_INT_MASK_MSKTSFULLUPDINT
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_INT_MASK_MSKTSFULLUPDINT_FIELD =
{
    "MSKTSFULLUPDINT",
#if RU_INCLUDE_DESC
    "",
    "Interrupt mask.",
#endif
    WAN_XXVIF_INT_MASK_MSKTSFULLUPDINT_FIELD_MASK,
    0,
    WAN_XXVIF_INT_MASK_MSKTSFULLUPDINT_FIELD_WIDTH,
    WAN_XXVIF_INT_MASK_MSKTSFULLUPDINT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_INT_MASK_RESERVED4
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_INT_MASK_RESERVED4_FIELD =
{
    "RESERVED4",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_XXVIF_INT_MASK_RESERVED4_FIELD_MASK,
    0,
    WAN_XXVIF_INT_MASK_RESERVED4_FIELD_WIDTH,
    WAN_XXVIF_INT_MASK_RESERVED4_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_INT_MASK_MSKNEGTIMEINT
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_INT_MASK_MSKNEGTIMEINT_FIELD =
{
    "MSKNEGTIMEINT",
#if RU_INCLUDE_DESC
    "",
    "Interrupt mask.",
#endif
    WAN_XXVIF_INT_MASK_MSKNEGTIMEINT_FIELD_MASK,
    0,
    WAN_XXVIF_INT_MASK_MSKNEGTIMEINT_FIELD_WIDTH,
    WAN_XXVIF_INT_MASK_MSKNEGTIMEINT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_INT_MASK_MSKPMCTSJTTRINT
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_INT_MASK_MSKPMCTSJTTRINT_FIELD =
{
    "MSKPMCTSJTTRINT",
#if RU_INCLUDE_DESC
    "",
    "Interrupt mask.",
#endif
    WAN_XXVIF_INT_MASK_MSKPMCTSJTTRINT_FIELD_MASK,
    0,
    WAN_XXVIF_INT_MASK_MSKPMCTSJTTRINT_FIELD_WIDTH,
    WAN_XXVIF_INT_MASK_MSKPMCTSJTTRINT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_INT_MASK_MSKSECRXOUTFFINT
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_INT_MASK_MSKSECRXOUTFFINT_FIELD =
{
    "MSKSECRXOUTFFINT",
#if RU_INCLUDE_DESC
    "",
    "Interrupt mask.",
#endif
    WAN_XXVIF_INT_MASK_MSKSECRXOUTFFINT_FIELD_MASK,
    0,
    WAN_XXVIF_INT_MASK_MSKSECRXOUTFFINT_FIELD_WIDTH,
    WAN_XXVIF_INT_MASK_MSKSECRXOUTFFINT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_PORT_COMMAND_DATAPORTBUSY
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_PORT_COMMAND_DATAPORTBUSY_FIELD =
{
    "DATAPORTBUSY",
#if RU_INCLUDE_DESC
    "",
    "Indicates dataPort access is in progress.  Bit must be cleared"
    "before the next dataPort access can be issued.",
#endif
    WAN_XXVIF_PORT_COMMAND_DATAPORTBUSY_FIELD_MASK,
    0,
    WAN_XXVIF_PORT_COMMAND_DATAPORTBUSY_FIELD_WIDTH,
    WAN_XXVIF_PORT_COMMAND_DATAPORTBUSY_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_PORT_COMMAND_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_PORT_COMMAND_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_XXVIF_PORT_COMMAND_RESERVED0_FIELD_MASK,
    0,
    WAN_XXVIF_PORT_COMMAND_RESERVED0_FIELD_WIDTH,
    WAN_XXVIF_PORT_COMMAND_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_PORT_COMMAND_PORTSELECT
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_PORT_COMMAND_PORTSELECT_FIELD =
{
    "PORTSELECT",
#if RU_INCLUDE_DESC
    "",
    "Selects the RAM for access :"
    "0 - RX 128-bits key (64x193 write-only)"
    "portData0[31:0]"
    "portData1[31:0]"
    "portData2[31:0]"
    "portData3[31:0]"
    "portData4[31:0]"
    "portData5[31:0]"
    "portData7[0]"
    ""
    "1 - RX 256-bits key (64x193 write-only)"
    "portData0[31:0]"
    "portData1[31:0]"
    "portData2[31:0]"
    "portData3[31:0]"
    "portData4[31:0]"
    "portData5[31:0]"
    "portData6[31:0]"
    "portData7[0]"
    "portData8[31:0]"
    "portData9[31:0]"
    "portData10[31:0]"
    ""
    "2 - TX 128-bits key (32x140 write-only)"
    "portData0[31:0]"
    "portData1[31:0]"
    "portData2[31:0]"
    "portData3[31:0]"
    "portData7[9:0]"
    ""
    "3 - TX 256-bits key (32x140 write-only)"
    "portData0[31:0]"
    "portData1[31:0]"
    "portData2[31:0]"
    "portData3[31:0]"
    "portData4[31:0]"
    "portData5[31:0]"
    "portData6[31:0]"
    "portData7[9:0]"
    "portData8[31:0]"
    "portData9[31:0]"
    "portData10[31:0]"
    ""
    "4 - RX IV (32x32 register based)"
    "portData0[31:0]"
    ""
    "5 - TX IV (32x32 register based)"
    "portData0[31:0]",
#endif
    WAN_XXVIF_PORT_COMMAND_PORTSELECT_FIELD_MASK,
    0,
    WAN_XXVIF_PORT_COMMAND_PORTSELECT_FIELD_WIDTH,
    WAN_XXVIF_PORT_COMMAND_PORTSELECT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_PORT_COMMAND_PORTOPCODE
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_PORT_COMMAND_PORTOPCODE_FIELD =
{
    "PORTOPCODE",
#if RU_INCLUDE_DESC
    "",
    "Indicates write access : 0 - read; 1 - write.",
#endif
    WAN_XXVIF_PORT_COMMAND_PORTOPCODE_FIELD_MASK,
    0,
    WAN_XXVIF_PORT_COMMAND_PORTOPCODE_FIELD_WIDTH,
    WAN_XXVIF_PORT_COMMAND_PORTOPCODE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_PORT_COMMAND_PORTADDRESS
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_PORT_COMMAND_PORTADDRESS_FIELD =
{
    "PORTADDRESS",
#if RU_INCLUDE_DESC
    "",
    "Specifies the RAM address for access.",
#endif
    WAN_XXVIF_PORT_COMMAND_PORTADDRESS_FIELD_MASK,
    0,
    WAN_XXVIF_PORT_COMMAND_PORTADDRESS_FIELD_WIDTH,
    WAN_XXVIF_PORT_COMMAND_PORTADDRESS_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_PORT_DATA_0_PORTDATA0
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_PORT_DATA_0_PORTDATA0_FIELD =
{
    "PORTDATA0",
#if RU_INCLUDE_DESC
    "",
    "TX/RX SEC key RAM, key[31:0].",
#endif
    WAN_XXVIF_PORT_DATA_0_PORTDATA0_FIELD_MASK,
    0,
    WAN_XXVIF_PORT_DATA_0_PORTDATA0_FIELD_WIDTH,
    WAN_XXVIF_PORT_DATA_0_PORTDATA0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_PORT_DATA_1_PORTDATA1
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_PORT_DATA_1_PORTDATA1_FIELD =
{
    "PORTDATA1",
#if RU_INCLUDE_DESC
    "",
    "TX/RX SEC key RAM, key[63:32]",
#endif
    WAN_XXVIF_PORT_DATA_1_PORTDATA1_FIELD_MASK,
    0,
    WAN_XXVIF_PORT_DATA_1_PORTDATA1_FIELD_WIDTH,
    WAN_XXVIF_PORT_DATA_1_PORTDATA1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_PORT_DATA_2_PORTDATA2
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_PORT_DATA_2_PORTDATA2_FIELD =
{
    "PORTDATA2",
#if RU_INCLUDE_DESC
    "",
    "TX/RX SEC key RAM, key[95:64]",
#endif
    WAN_XXVIF_PORT_DATA_2_PORTDATA2_FIELD_MASK,
    0,
    WAN_XXVIF_PORT_DATA_2_PORTDATA2_FIELD_WIDTH,
    WAN_XXVIF_PORT_DATA_2_PORTDATA2_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_PORT_DATA_3_PORTDATA3
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_PORT_DATA_3_PORTDATA3_FIELD =
{
    "PORTDATA3",
#if RU_INCLUDE_DESC
    "",
    "TX/RX SEC key RAM, key[127:96]",
#endif
    WAN_XXVIF_PORT_DATA_3_PORTDATA3_FIELD_MASK,
    0,
    WAN_XXVIF_PORT_DATA_3_PORTDATA3_FIELD_WIDTH,
    WAN_XXVIF_PORT_DATA_3_PORTDATA3_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_PORT_DATA_4_PORTDATA4
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_PORT_DATA_4_PORTDATA4_FIELD =
{
    "PORTDATA4",
#if RU_INCLUDE_DESC
    "",
    "RX security"
    "portData4 - implicit SCI[31:0].",
#endif
    WAN_XXVIF_PORT_DATA_4_PORTDATA4_FIELD_MASK,
    0,
    WAN_XXVIF_PORT_DATA_4_PORTDATA4_FIELD_WIDTH,
    WAN_XXVIF_PORT_DATA_4_PORTDATA4_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_PORT_DATA_5_PORTDATA5
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_PORT_DATA_5_PORTDATA5_FIELD =
{
    "PORTDATA5",
#if RU_INCLUDE_DESC
    "",
    "RX security"
    "portData5 - implicit SCI[63:32].",
#endif
    WAN_XXVIF_PORT_DATA_5_PORTDATA5_FIELD_MASK,
    0,
    WAN_XXVIF_PORT_DATA_5_PORTDATA5_FIELD_WIDTH,
    WAN_XXVIF_PORT_DATA_5_PORTDATA5_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_PORT_DATA_6_PORTDATA6
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_PORT_DATA_6_PORTDATA6_FIELD =
{
    "PORTDATA6",
#if RU_INCLUDE_DESC
    "",
    "TX/RX security"
    "portData6 - key[159:128]",
#endif
    WAN_XXVIF_PORT_DATA_6_PORTDATA6_FIELD_MASK,
    0,
    WAN_XXVIF_PORT_DATA_6_PORTDATA6_FIELD_WIDTH,
    WAN_XXVIF_PORT_DATA_6_PORTDATA6_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_PORT_DATA_7_PORTDATA7
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_PORT_DATA_7_PORTDATA7_FIELD =
{
    "PORTDATA7",
#if RU_INCLUDE_DESC
    "",
    "RX security"
    "portData7[0] - encryption enable."
    ""
    "TX security"
    "portData7[7:0] - TCI[7:0] for 802.1ae security."
    "TCI[1:0] - key number.  In PON mode, only TCI[0] is utilized for"
    "even/odd key."
    "Must match key number specified in portData7[8].  In"
    "P2P mode, TCI[1:0]"
    "specifies 1 of 4 keys."
    "TCI[3:2] - encryption mode bits : TCI[3] - E encryption bit;"
    "TCI[2] - C change bit."
    "- E=0; C=0 : Authentication only.  Data is not"
    "encryption."
    "Only ICV is inserted at the end of packet."
    "- E=0; C=1 : Reserved."
    "- E=1; C=0 : Reserved."
    "- E=1; C=1 : Encryption/authentication.  Data is"
    "encrypted and ICV inserted."
    "TCI[4]   - single copy broadcast. Set to 0."
    "TCI[5]   - SC specifies whether SecTag's SCI is"
    "implicit(0)/explicit(1)."
    "TCI[6]   - ES end station byte.  Set to 0."
    "TCI[7]   - V version number.  Set to 0."
    ""
    "portData7[8] - key number"
    "portData7[9] - encryption enable.",
#endif
    WAN_XXVIF_PORT_DATA_7_PORTDATA7_FIELD_MASK,
    0,
    WAN_XXVIF_PORT_DATA_7_PORTDATA7_FIELD_WIDTH,
    WAN_XXVIF_PORT_DATA_7_PORTDATA7_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_MACSEC_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_MACSEC_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_XXVIF_MACSEC_RESERVED0_FIELD_MASK,
    0,
    WAN_XXVIF_MACSEC_RESERVED0_FIELD_WIDTH,
    WAN_XXVIF_MACSEC_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_MACSEC_CFGMACSECETHERTYPE
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_MACSEC_CFGMACSECETHERTYPE_FIELD =
{
    "CFGMACSECETHERTYPE",
#if RU_INCLUDE_DESC
    "",
    "Defines the MacSec Ethertype.",
#endif
    WAN_XXVIF_MACSEC_CFGMACSECETHERTYPE_FIELD_MASK,
    0,
    WAN_XXVIF_MACSEC_CFGMACSECETHERTYPE_FIELD_WIDTH,
    WAN_XXVIF_MACSEC_CFGMACSECETHERTYPE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_XPN_XMT_OFFSET_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_XPN_XMT_OFFSET_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_XXVIF_XPN_XMT_OFFSET_RESERVED0_FIELD_MASK,
    0,
    WAN_XXVIF_XPN_XMT_OFFSET_RESERVED0_FIELD_WIDTH,
    WAN_XXVIF_XPN_XMT_OFFSET_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_XPN_XMT_OFFSET_CFGENDEFCNT
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_XPN_XMT_OFFSET_CFGENDEFCNT_FIELD =
{
    "CFGENDEFCNT",
#if RU_INCLUDE_DESC
    "",
    "Enables deficit counter for 10G upstream.",
#endif
    WAN_XXVIF_XPN_XMT_OFFSET_CFGENDEFCNT_FIELD_MASK,
    0,
    WAN_XXVIF_XPN_XMT_OFFSET_CFGENDEFCNT_FIELD_WIDTH,
    WAN_XXVIF_XPN_XMT_OFFSET_CFGENDEFCNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_XPN_XMT_OFFSET_CFGXPNXMTOFFSET
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_XPN_XMT_OFFSET_CFGXPNXMTOFFSET_FIELD =
{
    "CFGXPNXMTOFFSET",
#if RU_INCLUDE_DESC
    "",
    "Specifies the transmit offset, to account for the delay through"
    "SEC-TX and PMC-TX.",
#endif
    WAN_XXVIF_XPN_XMT_OFFSET_CFGXPNXMTOFFSET_FIELD_MASK,
    0,
    WAN_XXVIF_XPN_XMT_OFFSET_CFGXPNXMTOFFSET_FIELD_WIDTH,
    WAN_XXVIF_XPN_XMT_OFFSET_CFGXPNXMTOFFSET_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_XPN_TIMESTAMP_OFFSET_CFGXPNMPCPTSOFFSET
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_XPN_TIMESTAMP_OFFSET_CFGXPNMPCPTSOFFSET_FIELD =
{
    "CFGXPNMPCPTSOFFSET",
#if RU_INCLUDE_DESC
    "",
    "Debug funtion to add the offset to the regenerated MPCP's timestamp.",
#endif
    WAN_XXVIF_XPN_TIMESTAMP_OFFSET_CFGXPNMPCPTSOFFSET_FIELD_MASK,
    0,
    WAN_XXVIF_XPN_TIMESTAMP_OFFSET_CFGXPNMPCPTSOFFSET_FIELD_WIDTH,
    WAN_XXVIF_XPN_TIMESTAMP_OFFSET_CFGXPNMPCPTSOFFSET_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_TS_JITTER_THRESH_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_TS_JITTER_THRESH_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_XXVIF_TS_JITTER_THRESH_RESERVED0_FIELD_MASK,
    0,
    WAN_XXVIF_TS_JITTER_THRESH_RESERVED0_FIELD_WIDTH,
    WAN_XXVIF_TS_JITTER_THRESH_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_TS_JITTER_THRESH_CFGTSJTTRTHRESH
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_TS_JITTER_THRESH_CFGTSJTTRTHRESH_FIELD =
{
    "CFGTSJTTRTHRESH",
#if RU_INCLUDE_DESC
    "",
    "Defines the value to generate jitter interrupt when timestamp update"
    "exceeds this threshold.",
#endif
    WAN_XXVIF_TS_JITTER_THRESH_CFGTSJTTRTHRESH_FIELD_MASK,
    0,
    WAN_XXVIF_TS_JITTER_THRESH_CFGTSJTTRTHRESH_FIELD_WIDTH,
    WAN_XXVIF_TS_JITTER_THRESH_CFGTSJTTRTHRESH_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_TS_UPDATE_CFGTSFULLUPDTHR
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_TS_UPDATE_CFGTSFULLUPDTHR_FIELD =
{
    "CFGTSFULLUPDTHR",
#if RU_INCLUDE_DESC
    "",
    "Defines the full update threshold.  Timestamp update is done in 1 EQ"
    "increment if it is less than threshold.  Othewise, full update will"
    "result."
    ""
    "For normal operation, function should be deprecated by setting"
    "threshold to 0, to always do full update.",
#endif
    WAN_XXVIF_TS_UPDATE_CFGTSFULLUPDTHR_FIELD_MASK,
    0,
    WAN_XXVIF_TS_UPDATE_CFGTSFULLUPDTHR_FIELD_WIDTH,
    WAN_XXVIF_TS_UPDATE_CFGTSFULLUPDTHR_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_TS_UPDATE_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_TS_UPDATE_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_XXVIF_TS_UPDATE_RESERVED0_FIELD_MASK,
    0,
    WAN_XXVIF_TS_UPDATE_RESERVED0_FIELD_WIDTH,
    WAN_XXVIF_TS_UPDATE_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_TS_UPDATE_CFGTSUPDPER
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_TS_UPDATE_CFGTSUPDPER_FIELD =
{
    "CFGTSUPDPER",
#if RU_INCLUDE_DESC
    "",
    "Defines the period between MPCP timestamp update. A max value 0xFF"
    "disables MPCP update.",
#endif
    WAN_XXVIF_TS_UPDATE_CFGTSUPDPER_FIELD_MASK,
    0,
    WAN_XXVIF_TS_UPDATE_CFGTSUPDPER_FIELD_WIDTH,
    WAN_XXVIF_TS_UPDATE_CFGTSUPDPER_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_DISCOVER_INFO_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_DISCOVER_INFO_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_XXVIF_DISCOVER_INFO_RESERVED0_FIELD_MASK,
    0,
    WAN_XXVIF_DISCOVER_INFO_RESERVED0_FIELD_WIDTH,
    WAN_XXVIF_DISCOVER_INFO_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_DISCOVER_INFO_CFGDISCINFOFLD
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_DISCOVER_INFO_CFGDISCINFOFLD_FIELD =
{
    "CFGDISCINFOFLD",
#if RU_INCLUDE_DESC
    "",
    "Defines the discovery info field : 0 - upstream 1G; 1 - upstream"
    "10G; 4 - open 1G window; 5 - open 10G window.",
#endif
    WAN_XXVIF_DISCOVER_INFO_CFGDISCINFOFLD_FIELD_MASK,
    0,
    WAN_XXVIF_DISCOVER_INFO_CFGDISCINFOFLD_FIELD_WIDTH,
    WAN_XXVIF_DISCOVER_INFO_CFGDISCINFOFLD_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_SECRX_KEYNUM_KEYSTATRX
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_SECRX_KEYNUM_KEYSTATRX_FIELD =
{
    "KEYSTATRX",
#if RU_INCLUDE_DESC
    "",
    "This register is a read-only status of the last downstream key"
    "selected on the 32 downstream LLIDs. This register allows for"
    "software to detect a key switchover or to determine the current"
    "downstream key."
    ""
    "In 802.1ae, it provides the lower bif of TCI's AN[1:0].  The mapping"
    "to even/odd key, based on AN[1:0], is provided by cfgKeyNum_4_AN_0 -"
    "cfgKeyNum_4_AN_3.",
#endif
    WAN_XXVIF_SECRX_KEYNUM_KEYSTATRX_FIELD_MASK,
    0,
    WAN_XXVIF_SECRX_KEYNUM_KEYSTATRX_FIELD_WIDTH,
    WAN_XXVIF_SECRX_KEYNUM_KEYSTATRX_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_SECRX_ENCRYPT_ENCRSTATRX
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_SECRX_ENCRYPT_ENCRSTATRX_FIELD =
{
    "ENCRSTATRX",
#if RU_INCLUDE_DESC
    "",
    "Encryption stat.",
#endif
    WAN_XXVIF_SECRX_ENCRYPT_ENCRSTATRX_FIELD_MASK,
    0,
    WAN_XXVIF_SECRX_ENCRYPT_ENCRSTATRX_FIELD_WIDTH,
    WAN_XXVIF_SECRX_ENCRYPT_ENCRSTATRX_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_PMC_FRAME_RX_CNT_PMCRXFRAMECNT
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_PMC_FRAME_RX_CNT_PMCRXFRAMECNT_FIELD =
{
    "PMCRXFRAMECNT",
#if RU_INCLUDE_DESC
    "",
    "Frame count stat.  Peg at max value.",
#endif
    WAN_XXVIF_PMC_FRAME_RX_CNT_PMCRXFRAMECNT_FIELD_MASK,
    0,
    WAN_XXVIF_PMC_FRAME_RX_CNT_PMCRXFRAMECNT_FIELD_WIDTH,
    WAN_XXVIF_PMC_FRAME_RX_CNT_PMCRXFRAMECNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_PMC_BYTE_RX_CNT_PMCRXBYTECNT
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_PMC_BYTE_RX_CNT_PMCRXBYTECNT_FIELD =
{
    "PMCRXBYTECNT",
#if RU_INCLUDE_DESC
    "",
    "Byte count stat.  Peg at max value.",
#endif
    WAN_XXVIF_PMC_BYTE_RX_CNT_PMCRXBYTECNT_FIELD_MASK,
    0,
    WAN_XXVIF_PMC_BYTE_RX_CNT_PMCRXBYTECNT_FIELD_WIDTH,
    WAN_XXVIF_PMC_BYTE_RX_CNT_PMCRXBYTECNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_PMC_CRC8_ERR_RX_CNT_PMCRXCRC8ERRCNT
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_PMC_CRC8_ERR_RX_CNT_PMCRXCRC8ERRCNT_FIELD =
{
    "PMCRXCRC8ERRCNT",
#if RU_INCLUDE_DESC
    "",
    "CRC-8 error stat.  Peg at max value.",
#endif
    WAN_XXVIF_PMC_CRC8_ERR_RX_CNT_PMCRXCRC8ERRCNT_FIELD_MASK,
    0,
    WAN_XXVIF_PMC_CRC8_ERR_RX_CNT_PMCRXCRC8ERRCNT_FIELD_WIDTH,
    WAN_XXVIF_PMC_CRC8_ERR_RX_CNT_PMCRXCRC8ERRCNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_XPN_DATA_FRM_CNT_XPNDTFRAMECNT
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_XPN_DATA_FRM_CNT_XPNDTFRAMECNT_FIELD =
{
    "XPNDTFRAMECNT",
#if RU_INCLUDE_DESC
    "",
    "Data frame count stat, excluding MPCP/OAM.  Peg at max.",
#endif
    WAN_XXVIF_XPN_DATA_FRM_CNT_XPNDTFRAMECNT_FIELD_MASK,
    0,
    WAN_XXVIF_XPN_DATA_FRM_CNT_XPNDTFRAMECNT_FIELD_WIDTH,
    WAN_XXVIF_XPN_DATA_FRM_CNT_XPNDTFRAMECNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_XPN_DATA_BYTE_CNT_XPNDTBYTECNT
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_XPN_DATA_BYTE_CNT_XPNDTBYTECNT_FIELD =
{
    "XPNDTBYTECNT",
#if RU_INCLUDE_DESC
    "",
    "Data byte count stat, excluding MPCP/OAM.  Peg at max.",
#endif
    WAN_XXVIF_XPN_DATA_BYTE_CNT_XPNDTBYTECNT_FIELD_MASK,
    0,
    WAN_XXVIF_XPN_DATA_BYTE_CNT_XPNDTBYTECNT_FIELD_WIDTH,
    WAN_XXVIF_XPN_DATA_BYTE_CNT_XPNDTBYTECNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_XPN_MPCP_FRM_CNT_XPNMPCPFRAMECNT
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_XPN_MPCP_FRM_CNT_XPNMPCPFRAMECNT_FIELD =
{
    "XPNMPCPFRAMECNT",
#if RU_INCLUDE_DESC
    "",
    "MPCP frame count stat.  Peg at max.",
#endif
    WAN_XXVIF_XPN_MPCP_FRM_CNT_XPNMPCPFRAMECNT_FIELD_MASK,
    0,
    WAN_XXVIF_XPN_MPCP_FRM_CNT_XPNMPCPFRAMECNT_FIELD_WIDTH,
    WAN_XXVIF_XPN_MPCP_FRM_CNT_XPNMPCPFRAMECNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_XPN_OAM_FRM_CNT_XPNOAMFRAMECNT
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_XPN_OAM_FRM_CNT_XPNOAMFRAMECNT_FIELD =
{
    "XPNOAMFRAMECNT",
#if RU_INCLUDE_DESC
    "",
    "MPCP frame count stat.  Peg at max.",
#endif
    WAN_XXVIF_XPN_OAM_FRM_CNT_XPNOAMFRAMECNT_FIELD_MASK,
    0,
    WAN_XXVIF_XPN_OAM_FRM_CNT_XPNOAMFRAMECNT_FIELD_WIDTH,
    WAN_XXVIF_XPN_OAM_FRM_CNT_XPNOAMFRAMECNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_XPN_OAM_BYTE_CNT_XPNOAMBYTECNT
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_XPN_OAM_BYTE_CNT_XPNOAMBYTECNT_FIELD =
{
    "XPNOAMBYTECNT",
#if RU_INCLUDE_DESC
    "",
    "OAM byte count stat.  Peg at max.",
#endif
    WAN_XXVIF_XPN_OAM_BYTE_CNT_XPNOAMBYTECNT_FIELD_MASK,
    0,
    WAN_XXVIF_XPN_OAM_BYTE_CNT_XPNOAMBYTECNT_FIELD_WIDTH,
    WAN_XXVIF_XPN_OAM_BYTE_CNT_XPNOAMBYTECNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_SEC_ABORT_FRM_CNT_SECRXABORTFRMCNT
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_SEC_ABORT_FRM_CNT_SECRXABORTFRMCNT_FIELD =
{
    "SECRXABORTFRMCNT",
#if RU_INCLUDE_DESC
    "",
    "Abort frame stat.  Peg at max.",
#endif
    WAN_XXVIF_SEC_ABORT_FRM_CNT_SECRXABORTFRMCNT_FIELD_MASK,
    0,
    WAN_XXVIF_SEC_ABORT_FRM_CNT_SECRXABORTFRMCNT_FIELD_WIDTH,
    WAN_XXVIF_SEC_ABORT_FRM_CNT_SECRXABORTFRMCNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_LLID_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_LLID_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_XXVIF_LLID_RESERVED0_FIELD_MASK,
    0,
    WAN_XXVIF_LLID_RESERVED0_FIELD_WIDTH,
    WAN_XXVIF_LLID_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_LLID_CFGONULLID0
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_LLID_CFGONULLID0_FIELD =
{
    "CFGONULLID0",
#if RU_INCLUDE_DESC
    "",
    "Defines the 16-bits LLID for index 0 :"
    ""
    "[15:0] - LLID;"
    "[16]   - enable LLID;"
    "[17]   - enable upstream zero-overhead PON security."
    "[18]   - enable fragment.  If enabled, one-step 1588 will not be"
    "supported."
    ""
    "In upstream P2P, 802.1ae mode, bit[11:0] provides lookup with VLAN's"
    "VID to index 0."
    "In downstream P2P, 802.1ae mode, registers"
    "XXVIF_P2P_AE_SCI_LO_0_31/XXVIF_P2P_AE_SCI_HI_0_31 provide lookup"
    "with packet's"
    "explicit SCI to an index.",
#endif
    WAN_XXVIF_LLID_CFGONULLID0_FIELD_MASK,
    0,
    WAN_XXVIF_LLID_CFGONULLID0_FIELD_WIDTH,
    WAN_XXVIF_LLID_CFGONULLID0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_TRANSPORT_TIME_CFTRANSPORTTIME
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_TRANSPORT_TIME_CFTRANSPORTTIME_FIELD =
{
    "CFTRANSPORTTIME",
#if RU_INCLUDE_DESC
    "",
    "PPS is generated when the current MPCP is equal to the programmed"
    "value.",
#endif
    WAN_XXVIF_TRANSPORT_TIME_CFTRANSPORTTIME_FIELD_MASK,
    0,
    WAN_XXVIF_TRANSPORT_TIME_CFTRANSPORTTIME_FIELD_WIDTH,
    WAN_XXVIF_TRANSPORT_TIME_CFTRANSPORTTIME_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_MPCP_TIME_CURMPCPTS
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_MPCP_TIME_CURMPCPTS_FIELD =
{
    "CURMPCPTS",
#if RU_INCLUDE_DESC
    "",
    "Current MPCP time.",
#endif
    WAN_XXVIF_MPCP_TIME_CURMPCPTS_FIELD_MASK,
    0,
    WAN_XXVIF_MPCP_TIME_CURMPCPTS_FIELD_WIDTH,
    WAN_XXVIF_MPCP_TIME_CURMPCPTS_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_PMCTX_CTL_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_PMCTX_CTL_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_XXVIF_PMCTX_CTL_RESERVED0_FIELD_MASK,
    0,
    WAN_XXVIF_PMCTX_CTL_RESERVED0_FIELD_WIDTH,
    WAN_XXVIF_PMCTX_CTL_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_PMCTX_CTL_CFGENNOWAITMPCPUPD
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_PMCTX_CTL_CFGENNOWAITMPCPUPD_FIELD =
{
    "CFGENNOWAITMPCPUPD",
#if RU_INCLUDE_DESC
    "",
    "In EPON mode, enable MPCP update without waiting for burst"
    "completion. This could have an undesirable effect of negative"
    "transmit time interrupt.  Not an issue if EPON MAC disables MPCP"
    "update after discovery.",
#endif
    WAN_XXVIF_PMCTX_CTL_CFGENNOWAITMPCPUPD_FIELD_MASK,
    0,
    WAN_XXVIF_PMCTX_CTL_CFGENNOWAITMPCPUPD_FIELD_WIDTH,
    WAN_XXVIF_PMCTX_CTL_CFGENNOWAITMPCPUPD_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_PMCTX_CTL_CFGENIDLEDSCRD
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_PMCTX_CTL_CFGENIDLEDSCRD_FIELD =
{
    "CFGENIDLEDSCRD",
#if RU_INCLUDE_DESC
    "",
    "Enable upstream IDLE discard",
#endif
    WAN_XXVIF_PMCTX_CTL_CFGENIDLEDSCRD_FIELD_MASK,
    0,
    WAN_XXVIF_PMCTX_CTL_CFGENIDLEDSCRD_FIELD_WIDTH,
    WAN_XXVIF_PMCTX_CTL_CFGENIDLEDSCRD_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_PMCTX_CTL_RESERVED1
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_PMCTX_CTL_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_XXVIF_PMCTX_CTL_RESERVED1_FIELD_MASK,
    0,
    WAN_XXVIF_PMCTX_CTL_RESERVED1_FIELD_WIDTH,
    WAN_XXVIF_PMCTX_CTL_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_PMCTX_CTL_CFGENGTXMTTIME
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_PMCTX_CTL_CFGENGTXMTTIME_FIELD =
{
    "CFGENGTXMTTIME",
#if RU_INCLUDE_DESC
    "",
    "Enable the comparison of greater than transmit time for packet"
    "transmission.",
#endif
    WAN_XXVIF_PMCTX_CTL_CFGENGTXMTTIME_FIELD_MASK,
    0,
    WAN_XXVIF_PMCTX_CTL_CFGENGTXMTTIME_FIELD_WIDTH,
    WAN_XXVIF_PMCTX_CTL_CFGENGTXMTTIME_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_SEC_CTL_CFG_MACSEC_XPN_TX
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_SEC_CTL_CFG_MACSEC_XPN_TX_FIELD =
{
    "CFG_MACSEC_XPN_TX",
#if RU_INCLUDE_DESC
    "",
    "Enable upstream 802.1ae extended packet numbering.",
#endif
    WAN_XXVIF_SEC_CTL_CFG_MACSEC_XPN_TX_FIELD_MASK,
    0,
    WAN_XXVIF_SEC_CTL_CFG_MACSEC_XPN_TX_FIELD_WIDTH,
    WAN_XXVIF_SEC_CTL_CFG_MACSEC_XPN_TX_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_SEC_CTL_CFG_MACSEC_XPN_RX
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_SEC_CTL_CFG_MACSEC_XPN_RX_FIELD =
{
    "CFG_MACSEC_XPN_RX",
#if RU_INCLUDE_DESC
    "",
    "Enable downstream 802.1ae extended packet numbering.",
#endif
    WAN_XXVIF_SEC_CTL_CFG_MACSEC_XPN_RX_FIELD_MASK,
    0,
    WAN_XXVIF_SEC_CTL_CFG_MACSEC_XPN_RX_FIELD_WIDTH,
    WAN_XXVIF_SEC_CTL_CFG_MACSEC_XPN_RX_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_SEC_CTL_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_SEC_CTL_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_XXVIF_SEC_CTL_RESERVED0_FIELD_MASK,
    0,
    WAN_XXVIF_SEC_CTL_RESERVED0_FIELD_WIDTH,
    WAN_XXVIF_SEC_CTL_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_SEC_CTL_CFGENAES_256_TX
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_SEC_CTL_CFGENAES_256_TX_FIELD =
{
    "CFGENAES_256_TX",
#if RU_INCLUDE_DESC
    "",
    "Enables upstream 256 AES encryption : 0 - 128; 1 - 256.",
#endif
    WAN_XXVIF_SEC_CTL_CFGENAES_256_TX_FIELD_MASK,
    0,
    WAN_XXVIF_SEC_CTL_CFGENAES_256_TX_FIELD_WIDTH,
    WAN_XXVIF_SEC_CTL_CFGENAES_256_TX_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_SEC_CTL_CFGENAES_256_RX
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_SEC_CTL_CFGENAES_256_RX_FIELD =
{
    "CFGENAES_256_RX",
#if RU_INCLUDE_DESC
    "",
    "Enables downstream 256 AES encryption : 0 - 128; 1 - 256.",
#endif
    WAN_XXVIF_SEC_CTL_CFGENAES_256_RX_FIELD_MASK,
    0,
    WAN_XXVIF_SEC_CTL_CFGENAES_256_RX_FIELD_WIDTH,
    WAN_XXVIF_SEC_CTL_CFGENAES_256_RX_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_SEC_CTL_CFGDISP2PDNINDEXMAP
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_SEC_CTL_CFGDISP2PDNINDEXMAP_FIELD =
{
    "CFGDISP2PDNINDEXMAP",
#if RU_INCLUDE_DESC
    "",
    "Disable P2P downstream index mapping, default to index 0.",
#endif
    WAN_XXVIF_SEC_CTL_CFGDISP2PDNINDEXMAP_FIELD_MASK,
    0,
    WAN_XXVIF_SEC_CTL_CFGDISP2PDNINDEXMAP_FIELD_WIDTH,
    WAN_XXVIF_SEC_CTL_CFGDISP2PDNINDEXMAP_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_SEC_CTL_CFGDISP2PUPINDEXMAP
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_SEC_CTL_CFGDISP2PUPINDEXMAP_FIELD =
{
    "CFGDISP2PUPINDEXMAP",
#if RU_INCLUDE_DESC
    "",
    "Disable P2P upstream index mapping, default to index 0.",
#endif
    WAN_XXVIF_SEC_CTL_CFGDISP2PUPINDEXMAP_FIELD_MASK,
    0,
    WAN_XXVIF_SEC_CTL_CFGDISP2PUPINDEXMAP_FIELD_WIDTH,
    WAN_XXVIF_SEC_CTL_CFGDISP2PUPINDEXMAP_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_SEC_CTL_CFGDISMPCPMUX4ENCRPTMPCP
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_SEC_CTL_CFGDISMPCPMUX4ENCRPTMPCP_FIELD =
{
    "CFGDISMPCPMUX4ENCRPTMPCP",
#if RU_INCLUDE_DESC
    "",
    "Disable the MPCP muxing for encrypted MPCP.",
#endif
    WAN_XXVIF_SEC_CTL_CFGDISMPCPMUX4ENCRPTMPCP_FIELD_MASK,
    0,
    WAN_XXVIF_SEC_CTL_CFGDISMPCPMUX4ENCRPTMPCP_FIELD_WIDTH,
    WAN_XXVIF_SEC_CTL_CFGDISMPCPMUX4ENCRPTMPCP_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_SEC_CTL_CFGKEYNUM_4_AN_3
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_SEC_CTL_CFGKEYNUM_4_AN_3_FIELD =
{
    "CFGKEYNUM_4_AN_3",
#if RU_INCLUDE_DESC
    "",
    "Applicable only for 802.1ae RX.  Defines the key number mapping for"
    "TCI's association number 3, AN[1:0].",
#endif
    WAN_XXVIF_SEC_CTL_CFGKEYNUM_4_AN_3_FIELD_MASK,
    0,
    WAN_XXVIF_SEC_CTL_CFGKEYNUM_4_AN_3_FIELD_WIDTH,
    WAN_XXVIF_SEC_CTL_CFGKEYNUM_4_AN_3_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_SEC_CTL_CFGKEYNUM_4_AN_2
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_SEC_CTL_CFGKEYNUM_4_AN_2_FIELD =
{
    "CFGKEYNUM_4_AN_2",
#if RU_INCLUDE_DESC
    "",
    "Applicable only for 802.1ae RX.  Defines the key number mapping for"
    "TCI's association number 2, AN[1:0].",
#endif
    WAN_XXVIF_SEC_CTL_CFGKEYNUM_4_AN_2_FIELD_MASK,
    0,
    WAN_XXVIF_SEC_CTL_CFGKEYNUM_4_AN_2_FIELD_WIDTH,
    WAN_XXVIF_SEC_CTL_CFGKEYNUM_4_AN_2_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_SEC_CTL_CFGKEYNUM_4_AN_1
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_SEC_CTL_CFGKEYNUM_4_AN_1_FIELD =
{
    "CFGKEYNUM_4_AN_1",
#if RU_INCLUDE_DESC
    "",
    "Applicable only for 802.1ae RX.  Defines the key number mapping for"
    "TCI's association number 1, AN[1:0].",
#endif
    WAN_XXVIF_SEC_CTL_CFGKEYNUM_4_AN_1_FIELD_MASK,
    0,
    WAN_XXVIF_SEC_CTL_CFGKEYNUM_4_AN_1_FIELD_WIDTH,
    WAN_XXVIF_SEC_CTL_CFGKEYNUM_4_AN_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_SEC_CTL_CFGKEYNUM_4_AN_0
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_SEC_CTL_CFGKEYNUM_4_AN_0_FIELD =
{
    "CFGKEYNUM_4_AN_0",
#if RU_INCLUDE_DESC
    "",
    "Applicable only for 802.1ae RX.  Defines the key number mapping for"
    "TCI's association number 0, AN[1:0].",
#endif
    WAN_XXVIF_SEC_CTL_CFGKEYNUM_4_AN_0_FIELD_MASK,
    0,
    WAN_XXVIF_SEC_CTL_CFGKEYNUM_4_AN_0_FIELD_WIDTH,
    WAN_XXVIF_SEC_CTL_CFGKEYNUM_4_AN_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_SEC_CTL_CFGENZEROOHMPCPCORRECT
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_SEC_CTL_CFGENZEROOHMPCPCORRECT_FIELD =
{
    "CFGENZEROOHMPCPCORRECT",
#if RU_INCLUDE_DESC
    "",
    "Enable zero-overhead MPCP correction.",
#endif
    WAN_XXVIF_SEC_CTL_CFGENZEROOHMPCPCORRECT_FIELD_MASK,
    0,
    WAN_XXVIF_SEC_CTL_CFGENZEROOHMPCPCORRECT_FIELD_WIDTH,
    WAN_XXVIF_SEC_CTL_CFGENZEROOHMPCPCORRECT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_SEC_CTL_CFGSECRXENSHORTLEN
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_SEC_CTL_CFGSECRXENSHORTLEN_FIELD =
{
    "CFGSECRXENSHORTLEN",
#if RU_INCLUDE_DESC
    "",
    "[A0 BUG] - HWBCM6858-457"
    ""
    "Enables downstream short length support. This feature cannot be"
    "supported in"
    "A0. The workaround would be to disable this feature by clearing the"
    "bit.",
#endif
    WAN_XXVIF_SEC_CTL_CFGSECRXENSHORTLEN_FIELD_MASK,
    0,
    WAN_XXVIF_SEC_CTL_CFGSECRXENSHORTLEN_FIELD_WIDTH,
    WAN_XXVIF_SEC_CTL_CFGSECRXENSHORTLEN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_SEC_CTL_CFGENSECTXFAKEAES
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_SEC_CTL_CFGENSECTXFAKEAES_FIELD =
{
    "CFGENSECTXFAKEAES",
#if RU_INCLUDE_DESC
    "",
    "Enable fake AES on TX security.",
#endif
    WAN_XXVIF_SEC_CTL_CFGENSECTXFAKEAES_FIELD_MASK,
    0,
    WAN_XXVIF_SEC_CTL_CFGENSECTXFAKEAES_FIELD_WIDTH,
    WAN_XXVIF_SEC_CTL_CFGENSECTXFAKEAES_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_SEC_CTL_CFGENSECRXFAKEAES
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_SEC_CTL_CFGENSECRXFAKEAES_FIELD =
{
    "CFGENSECRXFAKEAES",
#if RU_INCLUDE_DESC
    "",
    "Enable fake AES on RX security.",
#endif
    WAN_XXVIF_SEC_CTL_CFGENSECRXFAKEAES_FIELD_MASK,
    0,
    WAN_XXVIF_SEC_CTL_CFGENSECRXFAKEAES_FIELD_WIDTH,
    WAN_XXVIF_SEC_CTL_CFGENSECRXFAKEAES_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_SEC_CTL_CFGSECRXENPKTNUMRLOVR
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_SEC_CTL_CFGSECRXENPKTNUMRLOVR_FIELD =
{
    "CFGSECRXENPKTNUMRLOVR",
#if RU_INCLUDE_DESC
    "",
    "Enables the received packet number to rollover.",
#endif
    WAN_XXVIF_SEC_CTL_CFGSECRXENPKTNUMRLOVR_FIELD_MASK,
    0,
    WAN_XXVIF_SEC_CTL_CFGSECRXENPKTNUMRLOVR_FIELD_WIDTH,
    WAN_XXVIF_SEC_CTL_CFGSECRXENPKTNUMRLOVR_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_SEC_CTL_RESERVED1
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_SEC_CTL_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_XXVIF_SEC_CTL_RESERVED1_FIELD_MASK,
    0,
    WAN_XXVIF_SEC_CTL_RESERVED1_FIELD_WIDTH,
    WAN_XXVIF_SEC_CTL_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_SEC_CTL_CFGSECTXENPKTNUMRLOVR
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_SEC_CTL_CFGSECTXENPKTNUMRLOVR_FIELD =
{
    "CFGSECTXENPKTNUMRLOVR",
#if RU_INCLUDE_DESC
    "",
    "Enables packet number rollover.",
#endif
    WAN_XXVIF_SEC_CTL_CFGSECTXENPKTNUMRLOVR_FIELD_MASK,
    0,
    WAN_XXVIF_SEC_CTL_CFGSECTXENPKTNUMRLOVR_FIELD_WIDTH,
    WAN_XXVIF_SEC_CTL_CFGSECTXENPKTNUMRLOVR_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_SEC_CTL_CFGENAEREPLAYPRCT
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_SEC_CTL_CFGENAEREPLAYPRCT_FIELD =
{
    "CFGENAEREPLAYPRCT",
#if RU_INCLUDE_DESC
    "",
    "Enables replay protection on RX security.",
#endif
    WAN_XXVIF_SEC_CTL_CFGENAEREPLAYPRCT_FIELD_MASK,
    0,
    WAN_XXVIF_SEC_CTL_CFGENAEREPLAYPRCT_FIELD_WIDTH,
    WAN_XXVIF_SEC_CTL_CFGENAEREPLAYPRCT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_AE_PKTNUM_WINDOW_CFGAEPKTNUMWND
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_AE_PKTNUM_WINDOW_CFGAEPKTNUMWND_FIELD =
{
    "CFGAEPKTNUMWND",
#if RU_INCLUDE_DESC
    "",
    "In replay protection, the packet number is checked against the"
    "expected packet number.  If it is greater than or equal to, packet"
    "will be accepted.  Otherwise, it will be discarded. This register"
    "provides the tolerance by subtracting the current expected packet"
    "number by this amount.",
#endif
    WAN_XXVIF_AE_PKTNUM_WINDOW_CFGAEPKTNUMWND_FIELD_MASK,
    0,
    WAN_XXVIF_AE_PKTNUM_WINDOW_CFGAEPKTNUMWND_FIELD_WIDTH,
    WAN_XXVIF_AE_PKTNUM_WINDOW_CFGAEPKTNUMWND_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_AE_PKTNUM_THRESH_CFGPKTNUMMAXTHRESH
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_AE_PKTNUM_THRESH_CFGPKTNUMMAXTHRESH_FIELD =
{
    "CFGPKTNUMMAXTHRESH",
#if RU_INCLUDE_DESC
    "",
    "Defines the threshold of impending packet number rollover.",
#endif
    WAN_XXVIF_AE_PKTNUM_THRESH_CFGPKTNUMMAXTHRESH_FIELD_MASK,
    0,
    WAN_XXVIF_AE_PKTNUM_THRESH_CFGPKTNUMMAXTHRESH_FIELD_WIDTH,
    WAN_XXVIF_AE_PKTNUM_THRESH_CFGPKTNUMMAXTHRESH_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_SECTX_KEYNUM_KEYSTATTX
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_SECTX_KEYNUM_KEYSTATTX_FIELD =
{
    "KEYSTATTX",
#if RU_INCLUDE_DESC
    "",
    "KeyNumber stat",
#endif
    WAN_XXVIF_SECTX_KEYNUM_KEYSTATTX_FIELD_MASK,
    0,
    WAN_XXVIF_SECTX_KEYNUM_KEYSTATTX_FIELD_WIDTH,
    WAN_XXVIF_SECTX_KEYNUM_KEYSTATTX_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_SECTX_ENCRYPT_ENCRSTATTX
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_SECTX_ENCRYPT_ENCRSTATTX_FIELD =
{
    "ENCRSTATTX",
#if RU_INCLUDE_DESC
    "",
    "Encryption stat.",
#endif
    WAN_XXVIF_SECTX_ENCRYPT_ENCRSTATTX_FIELD_MASK,
    0,
    WAN_XXVIF_SECTX_ENCRYPT_ENCRSTATTX_FIELD_WIDTH,
    WAN_XXVIF_SECTX_ENCRYPT_ENCRSTATTX_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_AE_PKTNUM_STAT_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_AE_PKTNUM_STAT_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_XXVIF_AE_PKTNUM_STAT_RESERVED0_FIELD_MASK,
    0,
    WAN_XXVIF_AE_PKTNUM_STAT_RESERVED0_FIELD_WIDTH,
    WAN_XXVIF_AE_PKTNUM_STAT_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_AE_PKTNUM_STAT_SECTXINDXWTPKTNUMMAX
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_AE_PKTNUM_STAT_SECTXINDXWTPKTNUMMAX_FIELD =
{
    "SECTXINDXWTPKTNUMMAX",
#if RU_INCLUDE_DESC
    "",
    "Provides the LLID index whose packet number exceeded the maximum"
    "packet number threhsold.",
#endif
    WAN_XXVIF_AE_PKTNUM_STAT_SECTXINDXWTPKTNUMMAX_FIELD_MASK,
    0,
    WAN_XXVIF_AE_PKTNUM_STAT_SECTXINDXWTPKTNUMMAX_FIELD_WIDTH,
    WAN_XXVIF_AE_PKTNUM_STAT_SECTXINDXWTPKTNUMMAX_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_AE_PKTNUM_STAT_RESERVED1
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_AE_PKTNUM_STAT_RESERVED1_FIELD =
{
    "RESERVED1",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_XXVIF_AE_PKTNUM_STAT_RESERVED1_FIELD_MASK,
    0,
    WAN_XXVIF_AE_PKTNUM_STAT_RESERVED1_FIELD_WIDTH,
    WAN_XXVIF_AE_PKTNUM_STAT_RESERVED1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_AE_PKTNUM_STAT_SECRXINDXWTPKTNUMABORT
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_AE_PKTNUM_STAT_SECRXINDXWTPKTNUMABORT_FIELD =
{
    "SECRXINDXWTPKTNUMABORT",
#if RU_INCLUDE_DESC
    "",
    "Provides the LLID index that was aborted due to replay protection.",
#endif
    WAN_XXVIF_AE_PKTNUM_STAT_SECRXINDXWTPKTNUMABORT_FIELD_MASK,
    0,
    WAN_XXVIF_AE_PKTNUM_STAT_SECRXINDXWTPKTNUMABORT_FIELD_WIDTH,
    WAN_XXVIF_AE_PKTNUM_STAT_SECRXINDXWTPKTNUMABORT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_BURST_PRELAUNCH_OFFSET_CFGBURSTPRELAUNCHOFFSET
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_BURST_PRELAUNCH_OFFSET_CFGBURSTPRELAUNCHOFFSET_FIELD =
{
    "CFGBURSTPRELAUNCHOFFSET",
#if RU_INCLUDE_DESC
    "",
    "Defines the prelaunch time of burst data, in unit of EQ.",
#endif
    WAN_XXVIF_BURST_PRELAUNCH_OFFSET_CFGBURSTPRELAUNCHOFFSET_FIELD_MASK,
    0,
    WAN_XXVIF_BURST_PRELAUNCH_OFFSET_CFGBURSTPRELAUNCHOFFSET_FIELD_WIDTH,
    WAN_XXVIF_BURST_PRELAUNCH_OFFSET_CFGBURSTPRELAUNCHOFFSET_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_VLAN_TYPE_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_VLAN_TYPE_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_XXVIF_VLAN_TYPE_RESERVED0_FIELD_MASK,
    0,
    WAN_XXVIF_VLAN_TYPE_RESERVED0_FIELD_WIDTH,
    WAN_XXVIF_VLAN_TYPE_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_VLAN_TYPE_CFGVLANTYPE
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_VLAN_TYPE_CFGVLANTYPE_FIELD =
{
    "CFGVLANTYPE",
#if RU_INCLUDE_DESC
    "",
    "Defines a VLAN type, in addition to 0x8100.",
#endif
    WAN_XXVIF_VLAN_TYPE_CFGVLANTYPE_FIELD_MASK,
    0,
    WAN_XXVIF_VLAN_TYPE_CFGVLANTYPE_FIELD_WIDTH,
    WAN_XXVIF_VLAN_TYPE_CFGVLANTYPE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_P2P_AE_SCI_EN_CFGP2PSCIEN
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_P2P_AE_SCI_EN_CFGP2PSCIEN_FIELD =
{
    "CFGP2PSCIEN",
#if RU_INCLUDE_DESC
    "",
    "Enables SCI lookup, via"
    "XXVIF_P2P_AE_SCI_LO_0_31/XXVIF_P2P_AE_SCI_HI_0_31 registers. Each"
    "bit corresponds to index 0 - 31.",
#endif
    WAN_XXVIF_P2P_AE_SCI_EN_CFGP2PSCIEN_FIELD_MASK,
    0,
    WAN_XXVIF_P2P_AE_SCI_EN_CFGP2PSCIEN_FIELD_WIDTH,
    WAN_XXVIF_P2P_AE_SCI_EN_CFGP2PSCIEN_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_P2P_AE_SCI_LO_0_CFGP2PSCI_LO_0
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_P2P_AE_SCI_LO_0_CFGP2PSCI_LO_0_FIELD =
{
    "CFGP2PSCI_LO_0",
#if RU_INCLUDE_DESC
    "",
    "Defines the lower 32-bits lookup value of SCI to index 0.",
#endif
    WAN_XXVIF_P2P_AE_SCI_LO_0_CFGP2PSCI_LO_0_FIELD_MASK,
    0,
    WAN_XXVIF_P2P_AE_SCI_LO_0_CFGP2PSCI_LO_0_FIELD_WIDTH,
    WAN_XXVIF_P2P_AE_SCI_LO_0_CFGP2PSCI_LO_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_P2P_AE_SCI_HI_0_CFGP2PSCI_HI_0
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_P2P_AE_SCI_HI_0_CFGP2PSCI_HI_0_FIELD =
{
    "CFGP2PSCI_HI_0",
#if RU_INCLUDE_DESC
    "",
    "Defines the upper 32-bits lookup value of SCI to index 0.",
#endif
    WAN_XXVIF_P2P_AE_SCI_HI_0_CFGP2PSCI_HI_0_FIELD_MASK,
    0,
    WAN_XXVIF_P2P_AE_SCI_HI_0_CFGP2PSCI_HI_0_FIELD_WIDTH,
    WAN_XXVIF_P2P_AE_SCI_HI_0_CFGP2PSCI_HI_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_P2P_AE_SCI_LO_1_CFGP2PSCI_LO_1
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_P2P_AE_SCI_LO_1_CFGP2PSCI_LO_1_FIELD =
{
    "CFGP2PSCI_LO_1",
#if RU_INCLUDE_DESC
    "",
    "Defines the lower 32-bits lookup value of SCI to index 1.",
#endif
    WAN_XXVIF_P2P_AE_SCI_LO_1_CFGP2PSCI_LO_1_FIELD_MASK,
    0,
    WAN_XXVIF_P2P_AE_SCI_LO_1_CFGP2PSCI_LO_1_FIELD_WIDTH,
    WAN_XXVIF_P2P_AE_SCI_LO_1_CFGP2PSCI_LO_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_P2P_AE_SCI_HI_1_CFGP2PSCI_HI_1
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_P2P_AE_SCI_HI_1_CFGP2PSCI_HI_1_FIELD =
{
    "CFGP2PSCI_HI_1",
#if RU_INCLUDE_DESC
    "",
    "Defines the upper 32-bits lookup value of SCI to index 1.",
#endif
    WAN_XXVIF_P2P_AE_SCI_HI_1_CFGP2PSCI_HI_1_FIELD_MASK,
    0,
    WAN_XXVIF_P2P_AE_SCI_HI_1_CFGP2PSCI_HI_1_FIELD_WIDTH,
    WAN_XXVIF_P2P_AE_SCI_HI_1_CFGP2PSCI_HI_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_P2P_AE_SCI_LO_2_CFGP2PSCI_LO_2
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_P2P_AE_SCI_LO_2_CFGP2PSCI_LO_2_FIELD =
{
    "CFGP2PSCI_LO_2",
#if RU_INCLUDE_DESC
    "",
    "Defines the lower 32-bits lookup value of SCI to index 2.",
#endif
    WAN_XXVIF_P2P_AE_SCI_LO_2_CFGP2PSCI_LO_2_FIELD_MASK,
    0,
    WAN_XXVIF_P2P_AE_SCI_LO_2_CFGP2PSCI_LO_2_FIELD_WIDTH,
    WAN_XXVIF_P2P_AE_SCI_LO_2_CFGP2PSCI_LO_2_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_P2P_AE_SCI_HI_2_CFGP2PSCI_HI_2
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_P2P_AE_SCI_HI_2_CFGP2PSCI_HI_2_FIELD =
{
    "CFGP2PSCI_HI_2",
#if RU_INCLUDE_DESC
    "",
    "Defines the upper 32-bits lookup value of SCI to index 2.",
#endif
    WAN_XXVIF_P2P_AE_SCI_HI_2_CFGP2PSCI_HI_2_FIELD_MASK,
    0,
    WAN_XXVIF_P2P_AE_SCI_HI_2_CFGP2PSCI_HI_2_FIELD_WIDTH,
    WAN_XXVIF_P2P_AE_SCI_HI_2_CFGP2PSCI_HI_2_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_P2P_AE_SCI_LO_3_CFGP2PSCI_LO_3
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_P2P_AE_SCI_LO_3_CFGP2PSCI_LO_3_FIELD =
{
    "CFGP2PSCI_LO_3",
#if RU_INCLUDE_DESC
    "",
    "Defines the lower 32-bits lookup value of SCI to index 3.",
#endif
    WAN_XXVIF_P2P_AE_SCI_LO_3_CFGP2PSCI_LO_3_FIELD_MASK,
    0,
    WAN_XXVIF_P2P_AE_SCI_LO_3_CFGP2PSCI_LO_3_FIELD_WIDTH,
    WAN_XXVIF_P2P_AE_SCI_LO_3_CFGP2PSCI_LO_3_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_P2P_AE_SCI_HI_3_CFGP2PSCI_HI_3
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_P2P_AE_SCI_HI_3_CFGP2PSCI_HI_3_FIELD =
{
    "CFGP2PSCI_HI_3",
#if RU_INCLUDE_DESC
    "",
    "Defines the upper 32-bits lookup value of SCI to index 3.",
#endif
    WAN_XXVIF_P2P_AE_SCI_HI_3_CFGP2PSCI_HI_3_FIELD_MASK,
    0,
    WAN_XXVIF_P2P_AE_SCI_HI_3_CFGP2PSCI_HI_3_FIELD_WIDTH,
    WAN_XXVIF_P2P_AE_SCI_HI_3_CFGP2PSCI_HI_3_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_P2P_AE_SCI_LO_4_CFGP2PSCI_LO_4
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_P2P_AE_SCI_LO_4_CFGP2PSCI_LO_4_FIELD =
{
    "CFGP2PSCI_LO_4",
#if RU_INCLUDE_DESC
    "",
    "Defines the lower 32-bits lookup value of SCI to index 4.",
#endif
    WAN_XXVIF_P2P_AE_SCI_LO_4_CFGP2PSCI_LO_4_FIELD_MASK,
    0,
    WAN_XXVIF_P2P_AE_SCI_LO_4_CFGP2PSCI_LO_4_FIELD_WIDTH,
    WAN_XXVIF_P2P_AE_SCI_LO_4_CFGP2PSCI_LO_4_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_P2P_AE_SCI_HI_4_CFGP2PSCI_HI_4
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_P2P_AE_SCI_HI_4_CFGP2PSCI_HI_4_FIELD =
{
    "CFGP2PSCI_HI_4",
#if RU_INCLUDE_DESC
    "",
    "Defines the upper 32-bits lookup value of SCI to index 4.",
#endif
    WAN_XXVIF_P2P_AE_SCI_HI_4_CFGP2PSCI_HI_4_FIELD_MASK,
    0,
    WAN_XXVIF_P2P_AE_SCI_HI_4_CFGP2PSCI_HI_4_FIELD_WIDTH,
    WAN_XXVIF_P2P_AE_SCI_HI_4_CFGP2PSCI_HI_4_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_P2P_AE_SCI_LO_5_CFGP2PSCI_LO_5
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_P2P_AE_SCI_LO_5_CFGP2PSCI_LO_5_FIELD =
{
    "CFGP2PSCI_LO_5",
#if RU_INCLUDE_DESC
    "",
    "Defines the lower 32-bits lookup value of SCI to index 5.",
#endif
    WAN_XXVIF_P2P_AE_SCI_LO_5_CFGP2PSCI_LO_5_FIELD_MASK,
    0,
    WAN_XXVIF_P2P_AE_SCI_LO_5_CFGP2PSCI_LO_5_FIELD_WIDTH,
    WAN_XXVIF_P2P_AE_SCI_LO_5_CFGP2PSCI_LO_5_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_P2P_AE_SCI_HI_5_CFGP2PSCI_HI_5
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_P2P_AE_SCI_HI_5_CFGP2PSCI_HI_5_FIELD =
{
    "CFGP2PSCI_HI_5",
#if RU_INCLUDE_DESC
    "",
    "Defines the upper 32-bits lookup value of SCI to index 5.",
#endif
    WAN_XXVIF_P2P_AE_SCI_HI_5_CFGP2PSCI_HI_5_FIELD_MASK,
    0,
    WAN_XXVIF_P2P_AE_SCI_HI_5_CFGP2PSCI_HI_5_FIELD_WIDTH,
    WAN_XXVIF_P2P_AE_SCI_HI_5_CFGP2PSCI_HI_5_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_P2P_AE_SCI_LO_6_CFGP2PSCI_LO_6
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_P2P_AE_SCI_LO_6_CFGP2PSCI_LO_6_FIELD =
{
    "CFGP2PSCI_LO_6",
#if RU_INCLUDE_DESC
    "",
    "Defines the lower 32-bits lookup value of SCI to index 6.",
#endif
    WAN_XXVIF_P2P_AE_SCI_LO_6_CFGP2PSCI_LO_6_FIELD_MASK,
    0,
    WAN_XXVIF_P2P_AE_SCI_LO_6_CFGP2PSCI_LO_6_FIELD_WIDTH,
    WAN_XXVIF_P2P_AE_SCI_LO_6_CFGP2PSCI_LO_6_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_P2P_AE_SCI_HI_6_CFGP2PSCI_HI_6
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_P2P_AE_SCI_HI_6_CFGP2PSCI_HI_6_FIELD =
{
    "CFGP2PSCI_HI_6",
#if RU_INCLUDE_DESC
    "",
    "Defines the upper 32-bits lookup value of SCI to index 6.",
#endif
    WAN_XXVIF_P2P_AE_SCI_HI_6_CFGP2PSCI_HI_6_FIELD_MASK,
    0,
    WAN_XXVIF_P2P_AE_SCI_HI_6_CFGP2PSCI_HI_6_FIELD_WIDTH,
    WAN_XXVIF_P2P_AE_SCI_HI_6_CFGP2PSCI_HI_6_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_P2P_AE_SCI_LO_7_CFGP2PSCI_LO_7
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_P2P_AE_SCI_LO_7_CFGP2PSCI_LO_7_FIELD =
{
    "CFGP2PSCI_LO_7",
#if RU_INCLUDE_DESC
    "",
    "Defines the lower 32-bits lookup value of SCI to index 7.",
#endif
    WAN_XXVIF_P2P_AE_SCI_LO_7_CFGP2PSCI_LO_7_FIELD_MASK,
    0,
    WAN_XXVIF_P2P_AE_SCI_LO_7_CFGP2PSCI_LO_7_FIELD_WIDTH,
    WAN_XXVIF_P2P_AE_SCI_LO_7_CFGP2PSCI_LO_7_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_P2P_AE_SCI_HI_7_CFGP2PSCI_HI_7
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_P2P_AE_SCI_HI_7_CFGP2PSCI_HI_7_FIELD =
{
    "CFGP2PSCI_HI_7",
#if RU_INCLUDE_DESC
    "",
    "Defines the upper 32-bits lookup value of SCI to index 7.",
#endif
    WAN_XXVIF_P2P_AE_SCI_HI_7_CFGP2PSCI_HI_7_FIELD_MASK,
    0,
    WAN_XXVIF_P2P_AE_SCI_HI_7_CFGP2PSCI_HI_7_FIELD_WIDTH,
    WAN_XXVIF_P2P_AE_SCI_HI_7_CFGP2PSCI_HI_7_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_P2P_AE_SCI_LO_8_CFGP2PSCI_LO_8
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_P2P_AE_SCI_LO_8_CFGP2PSCI_LO_8_FIELD =
{
    "CFGP2PSCI_LO_8",
#if RU_INCLUDE_DESC
    "",
    "Defines the lower 32-bits lookup value of SCI to index 8.",
#endif
    WAN_XXVIF_P2P_AE_SCI_LO_8_CFGP2PSCI_LO_8_FIELD_MASK,
    0,
    WAN_XXVIF_P2P_AE_SCI_LO_8_CFGP2PSCI_LO_8_FIELD_WIDTH,
    WAN_XXVIF_P2P_AE_SCI_LO_8_CFGP2PSCI_LO_8_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_P2P_AE_SCI_HI_8_CFGP2PSCI_HI_8
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_P2P_AE_SCI_HI_8_CFGP2PSCI_HI_8_FIELD =
{
    "CFGP2PSCI_HI_8",
#if RU_INCLUDE_DESC
    "",
    "Defines the upper 32-bits lookup value of SCI to index 8.",
#endif
    WAN_XXVIF_P2P_AE_SCI_HI_8_CFGP2PSCI_HI_8_FIELD_MASK,
    0,
    WAN_XXVIF_P2P_AE_SCI_HI_8_CFGP2PSCI_HI_8_FIELD_WIDTH,
    WAN_XXVIF_P2P_AE_SCI_HI_8_CFGP2PSCI_HI_8_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_P2P_AE_SCI_LO_9_CFGP2PSCI_LO_9
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_P2P_AE_SCI_LO_9_CFGP2PSCI_LO_9_FIELD =
{
    "CFGP2PSCI_LO_9",
#if RU_INCLUDE_DESC
    "",
    "Defines the lower 32-bits lookup value of SCI to index 9.",
#endif
    WAN_XXVIF_P2P_AE_SCI_LO_9_CFGP2PSCI_LO_9_FIELD_MASK,
    0,
    WAN_XXVIF_P2P_AE_SCI_LO_9_CFGP2PSCI_LO_9_FIELD_WIDTH,
    WAN_XXVIF_P2P_AE_SCI_LO_9_CFGP2PSCI_LO_9_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_P2P_AE_SCI_HI_9_CFGP2PSCI_HI_9
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_P2P_AE_SCI_HI_9_CFGP2PSCI_HI_9_FIELD =
{
    "CFGP2PSCI_HI_9",
#if RU_INCLUDE_DESC
    "",
    "Defines the upper 32-bits lookup value of SCI to index 9.",
#endif
    WAN_XXVIF_P2P_AE_SCI_HI_9_CFGP2PSCI_HI_9_FIELD_MASK,
    0,
    WAN_XXVIF_P2P_AE_SCI_HI_9_CFGP2PSCI_HI_9_FIELD_WIDTH,
    WAN_XXVIF_P2P_AE_SCI_HI_9_CFGP2PSCI_HI_9_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_P2P_AE_SCI_LO_10_CFGP2PSCI_LO_10
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_P2P_AE_SCI_LO_10_CFGP2PSCI_LO_10_FIELD =
{
    "CFGP2PSCI_LO_10",
#if RU_INCLUDE_DESC
    "",
    "Defines the lower 32-bits lookup value of SCI to index 10.",
#endif
    WAN_XXVIF_P2P_AE_SCI_LO_10_CFGP2PSCI_LO_10_FIELD_MASK,
    0,
    WAN_XXVIF_P2P_AE_SCI_LO_10_CFGP2PSCI_LO_10_FIELD_WIDTH,
    WAN_XXVIF_P2P_AE_SCI_LO_10_CFGP2PSCI_LO_10_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_P2P_AE_SCI_HI_10_CFGP2PSCI_HI_10
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_P2P_AE_SCI_HI_10_CFGP2PSCI_HI_10_FIELD =
{
    "CFGP2PSCI_HI_10",
#if RU_INCLUDE_DESC
    "",
    "Defines the upper 32-bits lookup value of SCI to index 10.",
#endif
    WAN_XXVIF_P2P_AE_SCI_HI_10_CFGP2PSCI_HI_10_FIELD_MASK,
    0,
    WAN_XXVIF_P2P_AE_SCI_HI_10_CFGP2PSCI_HI_10_FIELD_WIDTH,
    WAN_XXVIF_P2P_AE_SCI_HI_10_CFGP2PSCI_HI_10_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_P2P_AE_SCI_LO_11_CFGP2PSCI_LO_11
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_P2P_AE_SCI_LO_11_CFGP2PSCI_LO_11_FIELD =
{
    "CFGP2PSCI_LO_11",
#if RU_INCLUDE_DESC
    "",
    "Defines the lower 32-bits lookup value of SCI to index 11.",
#endif
    WAN_XXVIF_P2P_AE_SCI_LO_11_CFGP2PSCI_LO_11_FIELD_MASK,
    0,
    WAN_XXVIF_P2P_AE_SCI_LO_11_CFGP2PSCI_LO_11_FIELD_WIDTH,
    WAN_XXVIF_P2P_AE_SCI_LO_11_CFGP2PSCI_LO_11_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_P2P_AE_SCI_HI_11_CFGP2PSCI_HI_11
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_P2P_AE_SCI_HI_11_CFGP2PSCI_HI_11_FIELD =
{
    "CFGP2PSCI_HI_11",
#if RU_INCLUDE_DESC
    "",
    "Defines the upper 32-bits lookup value of SCI to index 11.",
#endif
    WAN_XXVIF_P2P_AE_SCI_HI_11_CFGP2PSCI_HI_11_FIELD_MASK,
    0,
    WAN_XXVIF_P2P_AE_SCI_HI_11_CFGP2PSCI_HI_11_FIELD_WIDTH,
    WAN_XXVIF_P2P_AE_SCI_HI_11_CFGP2PSCI_HI_11_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_P2P_AE_SCI_LO_12_CFGP2PSCI_LO_12
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_P2P_AE_SCI_LO_12_CFGP2PSCI_LO_12_FIELD =
{
    "CFGP2PSCI_LO_12",
#if RU_INCLUDE_DESC
    "",
    "Defines the lower 32-bits lookup value of SCI to index 12.",
#endif
    WAN_XXVIF_P2P_AE_SCI_LO_12_CFGP2PSCI_LO_12_FIELD_MASK,
    0,
    WAN_XXVIF_P2P_AE_SCI_LO_12_CFGP2PSCI_LO_12_FIELD_WIDTH,
    WAN_XXVIF_P2P_AE_SCI_LO_12_CFGP2PSCI_LO_12_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_P2P_AE_SCI_HI_12_CFGP2PSCI_HI_12
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_P2P_AE_SCI_HI_12_CFGP2PSCI_HI_12_FIELD =
{
    "CFGP2PSCI_HI_12",
#if RU_INCLUDE_DESC
    "",
    "Defines the upper 32-bits lookup value of SCI to index 12.",
#endif
    WAN_XXVIF_P2P_AE_SCI_HI_12_CFGP2PSCI_HI_12_FIELD_MASK,
    0,
    WAN_XXVIF_P2P_AE_SCI_HI_12_CFGP2PSCI_HI_12_FIELD_WIDTH,
    WAN_XXVIF_P2P_AE_SCI_HI_12_CFGP2PSCI_HI_12_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_P2P_AE_SCI_LO_13_CFGP2PSCI_LO_13
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_P2P_AE_SCI_LO_13_CFGP2PSCI_LO_13_FIELD =
{
    "CFGP2PSCI_LO_13",
#if RU_INCLUDE_DESC
    "",
    "Defines the lower 32-bits lookup value of SCI to index 13.",
#endif
    WAN_XXVIF_P2P_AE_SCI_LO_13_CFGP2PSCI_LO_13_FIELD_MASK,
    0,
    WAN_XXVIF_P2P_AE_SCI_LO_13_CFGP2PSCI_LO_13_FIELD_WIDTH,
    WAN_XXVIF_P2P_AE_SCI_LO_13_CFGP2PSCI_LO_13_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_P2P_AE_SCI_HI_13_CFGP2PSCI_HI_13
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_P2P_AE_SCI_HI_13_CFGP2PSCI_HI_13_FIELD =
{
    "CFGP2PSCI_HI_13",
#if RU_INCLUDE_DESC
    "",
    "Defines the upper 32-bits lookup value of SCI to index 13.",
#endif
    WAN_XXVIF_P2P_AE_SCI_HI_13_CFGP2PSCI_HI_13_FIELD_MASK,
    0,
    WAN_XXVIF_P2P_AE_SCI_HI_13_CFGP2PSCI_HI_13_FIELD_WIDTH,
    WAN_XXVIF_P2P_AE_SCI_HI_13_CFGP2PSCI_HI_13_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_P2P_AE_SCI_LO_14_CFGP2PSCI_LO_14
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_P2P_AE_SCI_LO_14_CFGP2PSCI_LO_14_FIELD =
{
    "CFGP2PSCI_LO_14",
#if RU_INCLUDE_DESC
    "",
    "Defines the lower 32-bits lookup value of SCI to index 14.",
#endif
    WAN_XXVIF_P2P_AE_SCI_LO_14_CFGP2PSCI_LO_14_FIELD_MASK,
    0,
    WAN_XXVIF_P2P_AE_SCI_LO_14_CFGP2PSCI_LO_14_FIELD_WIDTH,
    WAN_XXVIF_P2P_AE_SCI_LO_14_CFGP2PSCI_LO_14_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_P2P_AE_SCI_HI_14_CFGP2PSCI_HI_14
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_P2P_AE_SCI_HI_14_CFGP2PSCI_HI_14_FIELD =
{
    "CFGP2PSCI_HI_14",
#if RU_INCLUDE_DESC
    "",
    "Defines the upper 32-bits lookup value of SCI to index 14.",
#endif
    WAN_XXVIF_P2P_AE_SCI_HI_14_CFGP2PSCI_HI_14_FIELD_MASK,
    0,
    WAN_XXVIF_P2P_AE_SCI_HI_14_CFGP2PSCI_HI_14_FIELD_WIDTH,
    WAN_XXVIF_P2P_AE_SCI_HI_14_CFGP2PSCI_HI_14_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_P2P_AE_SCI_LO_15_CFGP2PSCI_LO_15
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_P2P_AE_SCI_LO_15_CFGP2PSCI_LO_15_FIELD =
{
    "CFGP2PSCI_LO_15",
#if RU_INCLUDE_DESC
    "",
    "Defines the lower 32-bits lookup value of SCI to index 15.",
#endif
    WAN_XXVIF_P2P_AE_SCI_LO_15_CFGP2PSCI_LO_15_FIELD_MASK,
    0,
    WAN_XXVIF_P2P_AE_SCI_LO_15_CFGP2PSCI_LO_15_FIELD_WIDTH,
    WAN_XXVIF_P2P_AE_SCI_LO_15_CFGP2PSCI_LO_15_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_P2P_AE_SCI_HI_15_CFGP2PSCI_HI_15
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_P2P_AE_SCI_HI_15_CFGP2PSCI_HI_15_FIELD =
{
    "CFGP2PSCI_HI_15",
#if RU_INCLUDE_DESC
    "",
    "Defines the upper 32-bits lookup value of SCI to index 15.",
#endif
    WAN_XXVIF_P2P_AE_SCI_HI_15_CFGP2PSCI_HI_15_FIELD_MASK,
    0,
    WAN_XXVIF_P2P_AE_SCI_HI_15_CFGP2PSCI_HI_15_FIELD_WIDTH,
    WAN_XXVIF_P2P_AE_SCI_HI_15_CFGP2PSCI_HI_15_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_SECRX_KEYNUM_1_KEYSTATRX_HI
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_SECRX_KEYNUM_1_KEYSTATRX_HI_FIELD =
{
    "KEYSTATRX_HI",
#if RU_INCLUDE_DESC
    "",
    "In 802.1ae mode, this register provides the upper bit of TCI's"
    "AN[1:0].  The mapping to even/odd key, based on AN[1:0], is provided"
    "by cfgKeyNum_4_AN_0 - cfgKeyNum_4_AN_3.",
#endif
    WAN_XXVIF_SECRX_KEYNUM_1_KEYSTATRX_HI_FIELD_MASK,
    0,
    WAN_XXVIF_SECRX_KEYNUM_1_KEYSTATRX_HI_FIELD_WIDTH,
    WAN_XXVIF_SECRX_KEYNUM_1_KEYSTATRX_HI_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_UP_1588_TS_OFFSET_LO_CFGUP1588TSOFFSET_LO
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_UP_1588_TS_OFFSET_LO_CFGUP1588TSOFFSET_LO_FIELD =
{
    "CFGUP1588TSOFFSET_LO",
#if RU_INCLUDE_DESC
    "",
    "Provides signed offset for upstream packet timestamping.",
#endif
    WAN_XXVIF_UP_1588_TS_OFFSET_LO_CFGUP1588TSOFFSET_LO_FIELD_MASK,
    0,
    WAN_XXVIF_UP_1588_TS_OFFSET_LO_CFGUP1588TSOFFSET_LO_FIELD_WIDTH,
    WAN_XXVIF_UP_1588_TS_OFFSET_LO_CFGUP1588TSOFFSET_LO_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_UP_1588_TS_OFFSET_HI_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_UP_1588_TS_OFFSET_HI_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_XXVIF_UP_1588_TS_OFFSET_HI_RESERVED0_FIELD_MASK,
    0,
    WAN_XXVIF_UP_1588_TS_OFFSET_HI_RESERVED0_FIELD_WIDTH,
    WAN_XXVIF_UP_1588_TS_OFFSET_HI_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_UP_1588_TS_OFFSET_HI_CFGCMHOFFSET
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_UP_1588_TS_OFFSET_HI_CFGCMHOFFSET_FIELD =
{
    "CFGCMHOFFSET",
#if RU_INCLUDE_DESC
    "",
    "Provides CMH offset where 48-bits nanosecond correction field"
    "resides.",
#endif
    WAN_XXVIF_UP_1588_TS_OFFSET_HI_CFGCMHOFFSET_FIELD_MASK,
    0,
    WAN_XXVIF_UP_1588_TS_OFFSET_HI_CFGCMHOFFSET_FIELD_WIDTH,
    WAN_XXVIF_UP_1588_TS_OFFSET_HI_CFGCMHOFFSET_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_UP_1588_TS_OFFSET_HI_CFGUP1588TSOFFSET_HI
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_UP_1588_TS_OFFSET_HI_CFGUP1588TSOFFSET_HI_FIELD =
{
    "CFGUP1588TSOFFSET_HI",
#if RU_INCLUDE_DESC
    "",
    "Provides signed offset for upstream packet timestamping.",
#endif
    WAN_XXVIF_UP_1588_TS_OFFSET_HI_CFGUP1588TSOFFSET_HI_FIELD_MASK,
    0,
    WAN_XXVIF_UP_1588_TS_OFFSET_HI_CFGUP1588TSOFFSET_HI_FIELD_WIDTH,
    WAN_XXVIF_UP_1588_TS_OFFSET_HI_CFGUP1588TSOFFSET_HI_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_UP_1588_TWO_STEP_TS_CTL_TWOSTEPFFRD
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_UP_1588_TWO_STEP_TS_CTL_TWOSTEPFFRD_FIELD =
{
    "TWOSTEPFFRD",
#if RU_INCLUDE_DESC
    "",
    "Provides the reading of the two step timestamp FIFO.  A write value"
    "of 1 will advance the FIFO to the next entry.  The 48-bits value is"
    "provided by registers"
    "XXVIF_UP_1588_TWO_STEP_TS_VALUE_HI/XXVIF_UP_1588_TWO_STEP_TS_VALUE_L"
    "O.",
#endif
    WAN_XXVIF_UP_1588_TWO_STEP_TS_CTL_TWOSTEPFFRD_FIELD_MASK,
    0,
    WAN_XXVIF_UP_1588_TWO_STEP_TS_CTL_TWOSTEPFFRD_FIELD_WIDTH,
    WAN_XXVIF_UP_1588_TWO_STEP_TS_CTL_TWOSTEPFFRD_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_UP_1588_TWO_STEP_TS_CTL_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_UP_1588_TWO_STEP_TS_CTL_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_XXVIF_UP_1588_TWO_STEP_TS_CTL_RESERVED0_FIELD_MASK,
    0,
    WAN_XXVIF_UP_1588_TWO_STEP_TS_CTL_RESERVED0_FIELD_WIDTH,
    WAN_XXVIF_UP_1588_TWO_STEP_TS_CTL_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_UP_1588_TWO_STEP_TS_CTL_TWOSTEPFFENTRIES
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_UP_1588_TWO_STEP_TS_CTL_TWOSTEPFFENTRIES_FIELD =
{
    "TWOSTEPFFENTRIES",
#if RU_INCLUDE_DESC
    "",
    "Indicates the number of entries in the two step timestamp FIFO.",
#endif
    WAN_XXVIF_UP_1588_TWO_STEP_TS_CTL_TWOSTEPFFENTRIES_FIELD_MASK,
    0,
    WAN_XXVIF_UP_1588_TWO_STEP_TS_CTL_TWOSTEPFFENTRIES_FIELD_WIDTH,
    WAN_XXVIF_UP_1588_TWO_STEP_TS_CTL_TWOSTEPFFENTRIES_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_UP_1588_TWO_STEP_TS_VALUE_LO_TWOSTEPTIMESTAMP_LO
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_UP_1588_TWO_STEP_TS_VALUE_LO_TWOSTEPTIMESTAMP_LO_FIELD =
{
    "TWOSTEPTIMESTAMP_LO",
#if RU_INCLUDE_DESC
    "",
    "Lower 32-bits of two-step timestamp value for IEEE 1588"
    "timestamping.",
#endif
    WAN_XXVIF_UP_1588_TWO_STEP_TS_VALUE_LO_TWOSTEPTIMESTAMP_LO_FIELD_MASK,
    0,
    WAN_XXVIF_UP_1588_TWO_STEP_TS_VALUE_LO_TWOSTEPTIMESTAMP_LO_FIELD_WIDTH,
    WAN_XXVIF_UP_1588_TWO_STEP_TS_VALUE_LO_TWOSTEPTIMESTAMP_LO_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_UP_1588_TWO_STEP_TS_VALUE_HI_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_UP_1588_TWO_STEP_TS_VALUE_HI_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_XXVIF_UP_1588_TWO_STEP_TS_VALUE_HI_RESERVED0_FIELD_MASK,
    0,
    WAN_XXVIF_UP_1588_TWO_STEP_TS_VALUE_HI_RESERVED0_FIELD_WIDTH,
    WAN_XXVIF_UP_1588_TWO_STEP_TS_VALUE_HI_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_UP_1588_TWO_STEP_TS_VALUE_HI_TWOSTEPTIMESTAMP_HI
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_UP_1588_TWO_STEP_TS_VALUE_HI_TWOSTEPTIMESTAMP_HI_FIELD =
{
    "TWOSTEPTIMESTAMP_HI",
#if RU_INCLUDE_DESC
    "",
    "Upper 16-bits of two-step timestamp value for IEEE 1588"
    "timestamping.",
#endif
    WAN_XXVIF_UP_1588_TWO_STEP_TS_VALUE_HI_TWOSTEPTIMESTAMP_HI_FIELD_MASK,
    0,
    WAN_XXVIF_UP_1588_TWO_STEP_TS_VALUE_HI_TWOSTEPTIMESTAMP_HI_FIELD_WIDTH,
    WAN_XXVIF_UP_1588_TWO_STEP_TS_VALUE_HI_TWOSTEPTIMESTAMP_HI_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_TX_SP_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_TX_SP_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_XXVIF_TX_SP_RESERVED0_FIELD_MASK,
    0,
    WAN_XXVIF_TX_SP_RESERVED0_FIELD_WIDTH,
    WAN_XXVIF_TX_SP_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_TX_SP_CFGSPCNT
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_TX_SP_CFGSPCNT_FIELD =
{
    "CFGSPCNT",
#if RU_INCLUDE_DESC
    "",
    "Value should be 4x of PCS-TX transmission, in unit of EQ.",
#endif
    WAN_XXVIF_TX_SP_CFGSPCNT_FIELD_MASK,
    0,
    WAN_XXVIF_TX_SP_CFGSPCNT_FIELD_WIDTH,
    WAN_XXVIF_TX_SP_CFGSPCNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_EXTRA_IPG_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_EXTRA_IPG_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_XXVIF_EXTRA_IPG_RESERVED0_FIELD_MASK,
    0,
    WAN_XXVIF_EXTRA_IPG_RESERVED0_FIELD_WIDTH,
    WAN_XXVIF_EXTRA_IPG_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_EXTRA_IPG_CFGEXTRAIPG
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_EXTRA_IPG_CFGEXTRAIPG_FIELD =
{
    "CFGEXTRAIPG",
#if RU_INCLUDE_DESC
    "",
    "Extra IPG, from 0 - 3 EQs.",
#endif
    WAN_XXVIF_EXTRA_IPG_CFGEXTRAIPG_FIELD_MASK,
    0,
    WAN_XXVIF_EXTRA_IPG_CFGEXTRAIPG_FIELD_WIDTH,
    WAN_XXVIF_EXTRA_IPG_CFGEXTRAIPG_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_MPCP_SYNC_THRESHOLD_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_MPCP_SYNC_THRESHOLD_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_XXVIF_MPCP_SYNC_THRESHOLD_RESERVED0_FIELD_MASK,
    0,
    WAN_XXVIF_MPCP_SYNC_THRESHOLD_RESERVED0_FIELD_WIDTH,
    WAN_XXVIF_MPCP_SYNC_THRESHOLD_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_MPCP_SYNC_THRESHOLD_CFGMPCPSYNCTHRESH
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_MPCP_SYNC_THRESHOLD_CFGMPCPSYNCTHRESH_FIELD =
{
    "CFGMPCPSYNCTHRESH",
#if RU_INCLUDE_DESC
    "",
    "MPCP is out-of-sync if update is greater than threshold.",
#endif
    WAN_XXVIF_MPCP_SYNC_THRESHOLD_CFGMPCPSYNCTHRESH_FIELD_MASK,
    0,
    WAN_XXVIF_MPCP_SYNC_THRESHOLD_CFGMPCPSYNCTHRESH_FIELD_WIDTH,
    WAN_XXVIF_MPCP_SYNC_THRESHOLD_CFGMPCPSYNCTHRESH_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_SEC_SCI_LO_CFG_SCI_LO
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_SEC_SCI_LO_CFG_SCI_LO_FIELD =
{
    "CFG_SCI_LO",
#if RU_INCLUDE_DESC
    "",
    "Lower 32 SCI bits.",
#endif
    WAN_XXVIF_SEC_SCI_LO_CFG_SCI_LO_FIELD_MASK,
    0,
    WAN_XXVIF_SEC_SCI_LO_CFG_SCI_LO_FIELD_WIDTH,
    WAN_XXVIF_SEC_SCI_LO_CFG_SCI_LO_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_SEC_SCI_HI_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_SEC_SCI_HI_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_XXVIF_SEC_SCI_HI_RESERVED0_FIELD_MASK,
    0,
    WAN_XXVIF_SEC_SCI_HI_RESERVED0_FIELD_WIDTH,
    WAN_XXVIF_SEC_SCI_HI_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_SEC_SCI_HI_CFG_SCI_HI
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_SEC_SCI_HI_CFG_SCI_HI_FIELD =
{
    "CFG_SCI_HI",
#if RU_INCLUDE_DESC
    "",
    "Upper 16 SCI bits.",
#endif
    WAN_XXVIF_SEC_SCI_HI_CFG_SCI_HI_FIELD_MASK,
    0,
    WAN_XXVIF_SEC_SCI_HI_CFG_SCI_HI_FIELD_WIDTH,
    WAN_XXVIF_SEC_SCI_HI_CFG_SCI_HI_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_ZERO_OVERHEAD_RANGE_OVERRIDE_CFG_EN_ZOH_RNG_OVERRIDE
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_ZERO_OVERHEAD_RANGE_OVERRIDE_CFG_EN_ZOH_RNG_OVERRIDE_FIELD =
{
    "CFG_EN_ZOH_RNG_OVERRIDE",
#if RU_INCLUDE_DESC
    "",
    "Enable range override.",
#endif
    WAN_XXVIF_ZERO_OVERHEAD_RANGE_OVERRIDE_CFG_EN_ZOH_RNG_OVERRIDE_FIELD_MASK,
    0,
    WAN_XXVIF_ZERO_OVERHEAD_RANGE_OVERRIDE_CFG_EN_ZOH_RNG_OVERRIDE_FIELD_WIDTH,
    WAN_XXVIF_ZERO_OVERHEAD_RANGE_OVERRIDE_CFG_EN_ZOH_RNG_OVERRIDE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_ZERO_OVERHEAD_RANGE_OVERRIDE_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_ZERO_OVERHEAD_RANGE_OVERRIDE_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_XXVIF_ZERO_OVERHEAD_RANGE_OVERRIDE_RESERVED0_FIELD_MASK,
    0,
    WAN_XXVIF_ZERO_OVERHEAD_RANGE_OVERRIDE_RESERVED0_FIELD_WIDTH,
    WAN_XXVIF_ZERO_OVERHEAD_RANGE_OVERRIDE_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_ZERO_OVERHEAD_RANGE_OVERRIDE_CFG_ZOH_RNG_OVERRIDE
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_ZERO_OVERHEAD_RANGE_OVERRIDE_CFG_ZOH_RNG_OVERRIDE_FIELD =
{
    "CFG_ZOH_RNG_OVERRIDE",
#if RU_INCLUDE_DESC
    "",
    "Defines the override range value for zero-overhead MPCP adjustment.",
#endif
    WAN_XXVIF_ZERO_OVERHEAD_RANGE_OVERRIDE_CFG_ZOH_RNG_OVERRIDE_FIELD_MASK,
    0,
    WAN_XXVIF_ZERO_OVERHEAD_RANGE_OVERRIDE_CFG_ZOH_RNG_OVERRIDE_FIELD_WIDTH,
    WAN_XXVIF_ZERO_OVERHEAD_RANGE_OVERRIDE_CFG_ZOH_RNG_OVERRIDE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_DISCOVERY_RANGE_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_DISCOVERY_RANGE_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_XXVIF_DISCOVERY_RANGE_RESERVED0_FIELD_MASK,
    0,
    WAN_XXVIF_DISCOVERY_RANGE_RESERVED0_FIELD_WIDTH,
    WAN_XXVIF_DISCOVERY_RANGE_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_DISCOVERY_RANGE_ONU_RANGE
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_DISCOVERY_RANGE_ONU_RANGE_FIELD =
{
    "ONU_RANGE",
#if RU_INCLUDE_DESC
    "",
    "Indicates captured range.",
#endif
    WAN_XXVIF_DISCOVERY_RANGE_ONU_RANGE_FIELD_MASK,
    0,
    WAN_XXVIF_DISCOVERY_RANGE_ONU_RANGE_FIELD_WIDTH,
    WAN_XXVIF_DISCOVERY_RANGE_ONU_RANGE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_VLAN_TYPE_1_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_VLAN_TYPE_1_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_XXVIF_VLAN_TYPE_1_RESERVED0_FIELD_MASK,
    0,
    WAN_XXVIF_VLAN_TYPE_1_RESERVED0_FIELD_WIDTH,
    WAN_XXVIF_VLAN_TYPE_1_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_VLAN_TYPE_1_CFGVLANTYPE_1
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_VLAN_TYPE_1_CFGVLANTYPE_1_FIELD =
{
    "CFGVLANTYPE_1",
#if RU_INCLUDE_DESC
    "",
    "Defines a VLAN type.",
#endif
    WAN_XXVIF_VLAN_TYPE_1_CFGVLANTYPE_1_FIELD_MASK,
    0,
    WAN_XXVIF_VLAN_TYPE_1_CFGVLANTYPE_1_FIELD_WIDTH,
    WAN_XXVIF_VLAN_TYPE_1_CFGVLANTYPE_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_MANAGE_PKT_TYPE_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_MANAGE_PKT_TYPE_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_XXVIF_MANAGE_PKT_TYPE_RESERVED0_FIELD_MASK,
    0,
    WAN_XXVIF_MANAGE_PKT_TYPE_RESERVED0_FIELD_WIDTH,
    WAN_XXVIF_MANAGE_PKT_TYPE_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_MANAGE_PKT_TYPE_CFGTXMANAGETYPE
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_MANAGE_PKT_TYPE_CFGTXMANAGETYPE_FIELD =
{
    "CFGTXMANAGETYPE",
#if RU_INCLUDE_DESC
    "",
    "Management packet type.",
#endif
    WAN_XXVIF_MANAGE_PKT_TYPE_CFGTXMANAGETYPE_FIELD_MASK,
    0,
    WAN_XXVIF_MANAGE_PKT_TYPE_CFGTXMANAGETYPE_FIELD_WIDTH,
    WAN_XXVIF_MANAGE_PKT_TYPE_CFGTXMANAGETYPE_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_PLID_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_PLID_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_XXVIF_PLID_RESERVED0_FIELD_MASK,
    0,
    WAN_XXVIF_PLID_RESERVED0_FIELD_WIDTH,
    WAN_XXVIF_PLID_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_PLID_CFG_PLID
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_PLID_CFG_PLID_FIELD =
{
    "CFG_PLID",
#if RU_INCLUDE_DESC
    "",
    "PLID used to construct SCI for ZOH encryption.",
#endif
    WAN_XXVIF_PLID_CFG_PLID_FIELD_MASK,
    0,
    WAN_XXVIF_PLID_CFG_PLID_FIELD_WIDTH,
    WAN_XXVIF_PLID_CFG_PLID_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_XPN_MOF_CNT_RESERVED0
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_XPN_MOF_CNT_RESERVED0_FIELD =
{
    "RESERVED0",
#if RU_INCLUDE_DESC
    "",
    "",
#endif
    WAN_XXVIF_XPN_MOF_CNT_RESERVED0_FIELD_MASK,
    0,
    WAN_XXVIF_XPN_MOF_CNT_RESERVED0_FIELD_WIDTH,
    WAN_XXVIF_XPN_MOF_CNT_RESERVED0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_XPN_MOF_CNT_XPNMOFFRAMECNT
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_XPN_MOF_CNT_XPNMOFFRAMECNT_FIELD =
{
    "XPNMOFFRAMECNT",
#if RU_INCLUDE_DESC
    "",
    "Middle of fragment stat.  Peg at max value.",
#endif
    WAN_XXVIF_XPN_MOF_CNT_XPNMOFFRAMECNT_FIELD_MASK,
    0,
    WAN_XXVIF_XPN_MOF_CNT_XPNMOFFRAMECNT_FIELD_WIDTH,
    WAN_XXVIF_XPN_MOF_CNT_XPNMOFFRAMECNT_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_read
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_PORT_DATA_8_PORTDATA8
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_PORT_DATA_8_PORTDATA8_FIELD =
{
    "PORTDATA8",
#if RU_INCLUDE_DESC
    "",
    "TX/RX security"
    "portData8 - key[191:160]",
#endif
    WAN_XXVIF_PORT_DATA_8_PORTDATA8_FIELD_MASK,
    0,
    WAN_XXVIF_PORT_DATA_8_PORTDATA8_FIELD_WIDTH,
    WAN_XXVIF_PORT_DATA_8_PORTDATA8_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_PORT_DATA_9_PORTDATA9
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_PORT_DATA_9_PORTDATA9_FIELD =
{
    "PORTDATA9",
#if RU_INCLUDE_DESC
    "",
    "TX/RX security"
    "portData9 - key[223:192]",
#endif
    WAN_XXVIF_PORT_DATA_9_PORTDATA9_FIELD_MASK,
    0,
    WAN_XXVIF_PORT_DATA_9_PORTDATA9_FIELD_WIDTH,
    WAN_XXVIF_PORT_DATA_9_PORTDATA9_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_PORT_DATA_10_PORTDATA10
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_PORT_DATA_10_PORTDATA10_FIELD =
{
    "PORTDATA10",
#if RU_INCLUDE_DESC
    "",
    "TX/RX security"
    "portData10 - key[255:224]",
#endif
    WAN_XXVIF_PORT_DATA_10_PORTDATA10_FIELD_MASK,
    0,
    WAN_XXVIF_PORT_DATA_10_PORTDATA10_FIELD_WIDTH,
    WAN_XXVIF_PORT_DATA_10_PORTDATA10_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_SEC_TX_SSCI_CFG_MACSEC_XPN_TX_SSCI
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_SEC_TX_SSCI_CFG_MACSEC_XPN_TX_SSCI_FIELD =
{
    "CFG_MACSEC_XPN_TX_SSCI",
#if RU_INCLUDE_DESC
    "",
    "SSCI[31:0].",
#endif
    WAN_XXVIF_SEC_TX_SSCI_CFG_MACSEC_XPN_TX_SSCI_FIELD_MASK,
    0,
    WAN_XXVIF_SEC_TX_SSCI_CFG_MACSEC_XPN_TX_SSCI_FIELD_WIDTH,
    WAN_XXVIF_SEC_TX_SSCI_CFG_MACSEC_XPN_TX_SSCI_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_SEC_TX_SALT_0_CFG_MACSEC_XPN_TX_SALT_0
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_SEC_TX_SALT_0_CFG_MACSEC_XPN_TX_SALT_0_FIELD =
{
    "CFG_MACSEC_XPN_TX_SALT_0",
#if RU_INCLUDE_DESC
    "",
    "SALT[31:0].",
#endif
    WAN_XXVIF_SEC_TX_SALT_0_CFG_MACSEC_XPN_TX_SALT_0_FIELD_MASK,
    0,
    WAN_XXVIF_SEC_TX_SALT_0_CFG_MACSEC_XPN_TX_SALT_0_FIELD_WIDTH,
    WAN_XXVIF_SEC_TX_SALT_0_CFG_MACSEC_XPN_TX_SALT_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_SEC_TX_SALT_1_CFG_MACSEC_XPN_TX_SALT_1
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_SEC_TX_SALT_1_CFG_MACSEC_XPN_TX_SALT_1_FIELD =
{
    "CFG_MACSEC_XPN_TX_SALT_1",
#if RU_INCLUDE_DESC
    "",
    "SALT[63:32].",
#endif
    WAN_XXVIF_SEC_TX_SALT_1_CFG_MACSEC_XPN_TX_SALT_1_FIELD_MASK,
    0,
    WAN_XXVIF_SEC_TX_SALT_1_CFG_MACSEC_XPN_TX_SALT_1_FIELD_WIDTH,
    WAN_XXVIF_SEC_TX_SALT_1_CFG_MACSEC_XPN_TX_SALT_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_SEC_TX_SALT_2_CFG_MACSEC_XPN_TX_SALT_2
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_SEC_TX_SALT_2_CFG_MACSEC_XPN_TX_SALT_2_FIELD =
{
    "CFG_MACSEC_XPN_TX_SALT_2",
#if RU_INCLUDE_DESC
    "",
    "SALT[95:64].",
#endif
    WAN_XXVIF_SEC_TX_SALT_2_CFG_MACSEC_XPN_TX_SALT_2_FIELD_MASK,
    0,
    WAN_XXVIF_SEC_TX_SALT_2_CFG_MACSEC_XPN_TX_SALT_2_FIELD_WIDTH,
    WAN_XXVIF_SEC_TX_SALT_2_CFG_MACSEC_XPN_TX_SALT_2_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_SEC_RX_SSCI_CFG_MACSEC_XPN_RX_SSCI
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_SEC_RX_SSCI_CFG_MACSEC_XPN_RX_SSCI_FIELD =
{
    "CFG_MACSEC_XPN_RX_SSCI",
#if RU_INCLUDE_DESC
    "",
    "SSCI[31:0].",
#endif
    WAN_XXVIF_SEC_RX_SSCI_CFG_MACSEC_XPN_RX_SSCI_FIELD_MASK,
    0,
    WAN_XXVIF_SEC_RX_SSCI_CFG_MACSEC_XPN_RX_SSCI_FIELD_WIDTH,
    WAN_XXVIF_SEC_RX_SSCI_CFG_MACSEC_XPN_RX_SSCI_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_SEC_RX_SALT_0_CFG_MACSEC_XPN_RX_SALT_0
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_SEC_RX_SALT_0_CFG_MACSEC_XPN_RX_SALT_0_FIELD =
{
    "CFG_MACSEC_XPN_RX_SALT_0",
#if RU_INCLUDE_DESC
    "",
    "SALT[31:0].",
#endif
    WAN_XXVIF_SEC_RX_SALT_0_CFG_MACSEC_XPN_RX_SALT_0_FIELD_MASK,
    0,
    WAN_XXVIF_SEC_RX_SALT_0_CFG_MACSEC_XPN_RX_SALT_0_FIELD_WIDTH,
    WAN_XXVIF_SEC_RX_SALT_0_CFG_MACSEC_XPN_RX_SALT_0_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_SEC_RX_SALT_1_CFG_MACSEC_XPN_RX_SALT_1
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_SEC_RX_SALT_1_CFG_MACSEC_XPN_RX_SALT_1_FIELD =
{
    "CFG_MACSEC_XPN_RX_SALT_1",
#if RU_INCLUDE_DESC
    "",
    "SALT[63:32].",
#endif
    WAN_XXVIF_SEC_RX_SALT_1_CFG_MACSEC_XPN_RX_SALT_1_FIELD_MASK,
    0,
    WAN_XXVIF_SEC_RX_SALT_1_CFG_MACSEC_XPN_RX_SALT_1_FIELD_WIDTH,
    WAN_XXVIF_SEC_RX_SALT_1_CFG_MACSEC_XPN_RX_SALT_1_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_SEC_RX_SALT_2_CFG_MACSEC_XPN_RX_SALT_2
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_SEC_RX_SALT_2_CFG_MACSEC_XPN_RX_SALT_2_FIELD =
{
    "CFG_MACSEC_XPN_RX_SALT_2",
#if RU_INCLUDE_DESC
    "",
    "SALT[95:64].",
#endif
    WAN_XXVIF_SEC_RX_SALT_2_CFG_MACSEC_XPN_RX_SALT_2_FIELD_MASK,
    0,
    WAN_XXVIF_SEC_RX_SALT_2_CFG_MACSEC_XPN_RX_SALT_2_FIELD_WIDTH,
    WAN_XXVIF_SEC_RX_SALT_2_CFG_MACSEC_XPN_RX_SALT_2_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_P2P_AE_SCI_LO_16_CFGP2PSCI_LO_16
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_P2P_AE_SCI_LO_16_CFGP2PSCI_LO_16_FIELD =
{
    "CFGP2PSCI_LO_16",
#if RU_INCLUDE_DESC
    "",
    "Defines the lower 32-bits lookup value of SCI to index 16.",
#endif
    WAN_XXVIF_P2P_AE_SCI_LO_16_CFGP2PSCI_LO_16_FIELD_MASK,
    0,
    WAN_XXVIF_P2P_AE_SCI_LO_16_CFGP2PSCI_LO_16_FIELD_WIDTH,
    WAN_XXVIF_P2P_AE_SCI_LO_16_CFGP2PSCI_LO_16_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_P2P_AE_SCI_HI_16_CFGP2PSCI_HI_16
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_P2P_AE_SCI_HI_16_CFGP2PSCI_HI_16_FIELD =
{
    "CFGP2PSCI_HI_16",
#if RU_INCLUDE_DESC
    "",
    "Defines the upper 32-bits lookup value of SCI to index 16.",
#endif
    WAN_XXVIF_P2P_AE_SCI_HI_16_CFGP2PSCI_HI_16_FIELD_MASK,
    0,
    WAN_XXVIF_P2P_AE_SCI_HI_16_CFGP2PSCI_HI_16_FIELD_WIDTH,
    WAN_XXVIF_P2P_AE_SCI_HI_16_CFGP2PSCI_HI_16_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_P2P_AE_SCI_LO_17_CFGP2PSCI_LO_17
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_P2P_AE_SCI_LO_17_CFGP2PSCI_LO_17_FIELD =
{
    "CFGP2PSCI_LO_17",
#if RU_INCLUDE_DESC
    "",
    "Defines the lower 32-bits lookup value of SCI to index 17.",
#endif
    WAN_XXVIF_P2P_AE_SCI_LO_17_CFGP2PSCI_LO_17_FIELD_MASK,
    0,
    WAN_XXVIF_P2P_AE_SCI_LO_17_CFGP2PSCI_LO_17_FIELD_WIDTH,
    WAN_XXVIF_P2P_AE_SCI_LO_17_CFGP2PSCI_LO_17_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_P2P_AE_SCI_HI_17_CFGP2PSCI_HI_17
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_P2P_AE_SCI_HI_17_CFGP2PSCI_HI_17_FIELD =
{
    "CFGP2PSCI_HI_17",
#if RU_INCLUDE_DESC
    "",
    "Defines the upper 32-bits lookup value of SCI to index 17.",
#endif
    WAN_XXVIF_P2P_AE_SCI_HI_17_CFGP2PSCI_HI_17_FIELD_MASK,
    0,
    WAN_XXVIF_P2P_AE_SCI_HI_17_CFGP2PSCI_HI_17_FIELD_WIDTH,
    WAN_XXVIF_P2P_AE_SCI_HI_17_CFGP2PSCI_HI_17_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_P2P_AE_SCI_LO_18_CFGP2PSCI_LO_18
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_P2P_AE_SCI_LO_18_CFGP2PSCI_LO_18_FIELD =
{
    "CFGP2PSCI_LO_18",
#if RU_INCLUDE_DESC
    "",
    "Defines the lower 32-bits lookup value of SCI to index 18.",
#endif
    WAN_XXVIF_P2P_AE_SCI_LO_18_CFGP2PSCI_LO_18_FIELD_MASK,
    0,
    WAN_XXVIF_P2P_AE_SCI_LO_18_CFGP2PSCI_LO_18_FIELD_WIDTH,
    WAN_XXVIF_P2P_AE_SCI_LO_18_CFGP2PSCI_LO_18_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_P2P_AE_SCI_HI_18_CFGP2PSCI_HI_18
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_P2P_AE_SCI_HI_18_CFGP2PSCI_HI_18_FIELD =
{
    "CFGP2PSCI_HI_18",
#if RU_INCLUDE_DESC
    "",
    "Defines the upper 32-bits lookup value of SCI to index 18.",
#endif
    WAN_XXVIF_P2P_AE_SCI_HI_18_CFGP2PSCI_HI_18_FIELD_MASK,
    0,
    WAN_XXVIF_P2P_AE_SCI_HI_18_CFGP2PSCI_HI_18_FIELD_WIDTH,
    WAN_XXVIF_P2P_AE_SCI_HI_18_CFGP2PSCI_HI_18_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_P2P_AE_SCI_LO_19_CFGP2PSCI_LO_19
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_P2P_AE_SCI_LO_19_CFGP2PSCI_LO_19_FIELD =
{
    "CFGP2PSCI_LO_19",
#if RU_INCLUDE_DESC
    "",
    "Defines the lower 32-bits lookup value of SCI to index 19.",
#endif
    WAN_XXVIF_P2P_AE_SCI_LO_19_CFGP2PSCI_LO_19_FIELD_MASK,
    0,
    WAN_XXVIF_P2P_AE_SCI_LO_19_CFGP2PSCI_LO_19_FIELD_WIDTH,
    WAN_XXVIF_P2P_AE_SCI_LO_19_CFGP2PSCI_LO_19_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_P2P_AE_SCI_HI_19_CFGP2PSCI_HI_19
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_P2P_AE_SCI_HI_19_CFGP2PSCI_HI_19_FIELD =
{
    "CFGP2PSCI_HI_19",
#if RU_INCLUDE_DESC
    "",
    "Defines the upper 32-bits lookup value of SCI to index 19.",
#endif
    WAN_XXVIF_P2P_AE_SCI_HI_19_CFGP2PSCI_HI_19_FIELD_MASK,
    0,
    WAN_XXVIF_P2P_AE_SCI_HI_19_CFGP2PSCI_HI_19_FIELD_WIDTH,
    WAN_XXVIF_P2P_AE_SCI_HI_19_CFGP2PSCI_HI_19_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_P2P_AE_SCI_LO_20_CFGP2PSCI_LO_20
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_P2P_AE_SCI_LO_20_CFGP2PSCI_LO_20_FIELD =
{
    "CFGP2PSCI_LO_20",
#if RU_INCLUDE_DESC
    "",
    "Defines the lower 32-bits lookup value of SCI to index 20.",
#endif
    WAN_XXVIF_P2P_AE_SCI_LO_20_CFGP2PSCI_LO_20_FIELD_MASK,
    0,
    WAN_XXVIF_P2P_AE_SCI_LO_20_CFGP2PSCI_LO_20_FIELD_WIDTH,
    WAN_XXVIF_P2P_AE_SCI_LO_20_CFGP2PSCI_LO_20_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_P2P_AE_SCI_HI_20_CFGP2PSCI_HI_20
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_P2P_AE_SCI_HI_20_CFGP2PSCI_HI_20_FIELD =
{
    "CFGP2PSCI_HI_20",
#if RU_INCLUDE_DESC
    "",
    "Defines the upper 32-bits lookup value of SCI to index 20.",
#endif
    WAN_XXVIF_P2P_AE_SCI_HI_20_CFGP2PSCI_HI_20_FIELD_MASK,
    0,
    WAN_XXVIF_P2P_AE_SCI_HI_20_CFGP2PSCI_HI_20_FIELD_WIDTH,
    WAN_XXVIF_P2P_AE_SCI_HI_20_CFGP2PSCI_HI_20_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_P2P_AE_SCI_LO_21_CFGP2PSCI_LO_21
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_P2P_AE_SCI_LO_21_CFGP2PSCI_LO_21_FIELD =
{
    "CFGP2PSCI_LO_21",
#if RU_INCLUDE_DESC
    "",
    "Defines the lower 32-bits lookup value of SCI to index 21.",
#endif
    WAN_XXVIF_P2P_AE_SCI_LO_21_CFGP2PSCI_LO_21_FIELD_MASK,
    0,
    WAN_XXVIF_P2P_AE_SCI_LO_21_CFGP2PSCI_LO_21_FIELD_WIDTH,
    WAN_XXVIF_P2P_AE_SCI_LO_21_CFGP2PSCI_LO_21_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_P2P_AE_SCI_HI_21_CFGP2PSCI_HI_21
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_P2P_AE_SCI_HI_21_CFGP2PSCI_HI_21_FIELD =
{
    "CFGP2PSCI_HI_21",
#if RU_INCLUDE_DESC
    "",
    "Defines the upper 32-bits lookup value of SCI to index 21.",
#endif
    WAN_XXVIF_P2P_AE_SCI_HI_21_CFGP2PSCI_HI_21_FIELD_MASK,
    0,
    WAN_XXVIF_P2P_AE_SCI_HI_21_CFGP2PSCI_HI_21_FIELD_WIDTH,
    WAN_XXVIF_P2P_AE_SCI_HI_21_CFGP2PSCI_HI_21_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_P2P_AE_SCI_LO_22_CFGP2PSCI_LO_22
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_P2P_AE_SCI_LO_22_CFGP2PSCI_LO_22_FIELD =
{
    "CFGP2PSCI_LO_22",
#if RU_INCLUDE_DESC
    "",
    "Defines the lower 32-bits lookup value of SCI to index 22.",
#endif
    WAN_XXVIF_P2P_AE_SCI_LO_22_CFGP2PSCI_LO_22_FIELD_MASK,
    0,
    WAN_XXVIF_P2P_AE_SCI_LO_22_CFGP2PSCI_LO_22_FIELD_WIDTH,
    WAN_XXVIF_P2P_AE_SCI_LO_22_CFGP2PSCI_LO_22_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_P2P_AE_SCI_HI_22_CFGP2PSCI_HI_22
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_P2P_AE_SCI_HI_22_CFGP2PSCI_HI_22_FIELD =
{
    "CFGP2PSCI_HI_22",
#if RU_INCLUDE_DESC
    "",
    "Defines the upper 32-bits lookup value of SCI to index 22.",
#endif
    WAN_XXVIF_P2P_AE_SCI_HI_22_CFGP2PSCI_HI_22_FIELD_MASK,
    0,
    WAN_XXVIF_P2P_AE_SCI_HI_22_CFGP2PSCI_HI_22_FIELD_WIDTH,
    WAN_XXVIF_P2P_AE_SCI_HI_22_CFGP2PSCI_HI_22_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_P2P_AE_SCI_LO_23_CFGP2PSCI_LO_23
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_P2P_AE_SCI_LO_23_CFGP2PSCI_LO_23_FIELD =
{
    "CFGP2PSCI_LO_23",
#if RU_INCLUDE_DESC
    "",
    "Defines the lower 32-bits lookup value of SCI to index 23.",
#endif
    WAN_XXVIF_P2P_AE_SCI_LO_23_CFGP2PSCI_LO_23_FIELD_MASK,
    0,
    WAN_XXVIF_P2P_AE_SCI_LO_23_CFGP2PSCI_LO_23_FIELD_WIDTH,
    WAN_XXVIF_P2P_AE_SCI_LO_23_CFGP2PSCI_LO_23_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_P2P_AE_SCI_HI_23_CFGP2PSCI_HI_23
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_P2P_AE_SCI_HI_23_CFGP2PSCI_HI_23_FIELD =
{
    "CFGP2PSCI_HI_23",
#if RU_INCLUDE_DESC
    "",
    "Defines the upper 32-bits lookup value of SCI to index 23.",
#endif
    WAN_XXVIF_P2P_AE_SCI_HI_23_CFGP2PSCI_HI_23_FIELD_MASK,
    0,
    WAN_XXVIF_P2P_AE_SCI_HI_23_CFGP2PSCI_HI_23_FIELD_WIDTH,
    WAN_XXVIF_P2P_AE_SCI_HI_23_CFGP2PSCI_HI_23_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_P2P_AE_SCI_LO_24_CFGP2PSCI_LO_24
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_P2P_AE_SCI_LO_24_CFGP2PSCI_LO_24_FIELD =
{
    "CFGP2PSCI_LO_24",
#if RU_INCLUDE_DESC
    "",
    "Defines the lower 32-bits lookup value of SCI to index 24.",
#endif
    WAN_XXVIF_P2P_AE_SCI_LO_24_CFGP2PSCI_LO_24_FIELD_MASK,
    0,
    WAN_XXVIF_P2P_AE_SCI_LO_24_CFGP2PSCI_LO_24_FIELD_WIDTH,
    WAN_XXVIF_P2P_AE_SCI_LO_24_CFGP2PSCI_LO_24_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_P2P_AE_SCI_HI_24_CFGP2PSCI_HI_24
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_P2P_AE_SCI_HI_24_CFGP2PSCI_HI_24_FIELD =
{
    "CFGP2PSCI_HI_24",
#if RU_INCLUDE_DESC
    "",
    "Defines the upper 32-bits lookup value of SCI to index 24.",
#endif
    WAN_XXVIF_P2P_AE_SCI_HI_24_CFGP2PSCI_HI_24_FIELD_MASK,
    0,
    WAN_XXVIF_P2P_AE_SCI_HI_24_CFGP2PSCI_HI_24_FIELD_WIDTH,
    WAN_XXVIF_P2P_AE_SCI_HI_24_CFGP2PSCI_HI_24_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_P2P_AE_SCI_LO_25_CFGP2PSCI_LO_25
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_P2P_AE_SCI_LO_25_CFGP2PSCI_LO_25_FIELD =
{
    "CFGP2PSCI_LO_25",
#if RU_INCLUDE_DESC
    "",
    "Defines the lower 32-bits lookup value of SCI to index 25.",
#endif
    WAN_XXVIF_P2P_AE_SCI_LO_25_CFGP2PSCI_LO_25_FIELD_MASK,
    0,
    WAN_XXVIF_P2P_AE_SCI_LO_25_CFGP2PSCI_LO_25_FIELD_WIDTH,
    WAN_XXVIF_P2P_AE_SCI_LO_25_CFGP2PSCI_LO_25_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_P2P_AE_SCI_HI_25_CFGP2PSCI_HI_25
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_P2P_AE_SCI_HI_25_CFGP2PSCI_HI_25_FIELD =
{
    "CFGP2PSCI_HI_25",
#if RU_INCLUDE_DESC
    "",
    "Defines the upper 32-bits lookup value of SCI to index 25.",
#endif
    WAN_XXVIF_P2P_AE_SCI_HI_25_CFGP2PSCI_HI_25_FIELD_MASK,
    0,
    WAN_XXVIF_P2P_AE_SCI_HI_25_CFGP2PSCI_HI_25_FIELD_WIDTH,
    WAN_XXVIF_P2P_AE_SCI_HI_25_CFGP2PSCI_HI_25_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_P2P_AE_SCI_LO_26_CFGP2PSCI_LO_26
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_P2P_AE_SCI_LO_26_CFGP2PSCI_LO_26_FIELD =
{
    "CFGP2PSCI_LO_26",
#if RU_INCLUDE_DESC
    "",
    "Defines the lower 32-bits lookup value of SCI to index 26.",
#endif
    WAN_XXVIF_P2P_AE_SCI_LO_26_CFGP2PSCI_LO_26_FIELD_MASK,
    0,
    WAN_XXVIF_P2P_AE_SCI_LO_26_CFGP2PSCI_LO_26_FIELD_WIDTH,
    WAN_XXVIF_P2P_AE_SCI_LO_26_CFGP2PSCI_LO_26_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_P2P_AE_SCI_HI_26_CFGP2PSCI_HI_26
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_P2P_AE_SCI_HI_26_CFGP2PSCI_HI_26_FIELD =
{
    "CFGP2PSCI_HI_26",
#if RU_INCLUDE_DESC
    "",
    "Defines the upper 32-bits lookup value of SCI to index 26.",
#endif
    WAN_XXVIF_P2P_AE_SCI_HI_26_CFGP2PSCI_HI_26_FIELD_MASK,
    0,
    WAN_XXVIF_P2P_AE_SCI_HI_26_CFGP2PSCI_HI_26_FIELD_WIDTH,
    WAN_XXVIF_P2P_AE_SCI_HI_26_CFGP2PSCI_HI_26_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_P2P_AE_SCI_LO_27_CFGP2PSCI_LO_27
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_P2P_AE_SCI_LO_27_CFGP2PSCI_LO_27_FIELD =
{
    "CFGP2PSCI_LO_27",
#if RU_INCLUDE_DESC
    "",
    "Defines the lower 32-bits lookup value of SCI to index 27.",
#endif
    WAN_XXVIF_P2P_AE_SCI_LO_27_CFGP2PSCI_LO_27_FIELD_MASK,
    0,
    WAN_XXVIF_P2P_AE_SCI_LO_27_CFGP2PSCI_LO_27_FIELD_WIDTH,
    WAN_XXVIF_P2P_AE_SCI_LO_27_CFGP2PSCI_LO_27_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_P2P_AE_SCI_HI_27_CFGP2PSCI_HI_27
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_P2P_AE_SCI_HI_27_CFGP2PSCI_HI_27_FIELD =
{
    "CFGP2PSCI_HI_27",
#if RU_INCLUDE_DESC
    "",
    "Defines the upper 32-bits lookup value of SCI to index 27.",
#endif
    WAN_XXVIF_P2P_AE_SCI_HI_27_CFGP2PSCI_HI_27_FIELD_MASK,
    0,
    WAN_XXVIF_P2P_AE_SCI_HI_27_CFGP2PSCI_HI_27_FIELD_WIDTH,
    WAN_XXVIF_P2P_AE_SCI_HI_27_CFGP2PSCI_HI_27_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_P2P_AE_SCI_LO_28_CFGP2PSCI_LO_28
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_P2P_AE_SCI_LO_28_CFGP2PSCI_LO_28_FIELD =
{
    "CFGP2PSCI_LO_28",
#if RU_INCLUDE_DESC
    "",
    "Defines the lower 32-bits lookup value of SCI to index 28.",
#endif
    WAN_XXVIF_P2P_AE_SCI_LO_28_CFGP2PSCI_LO_28_FIELD_MASK,
    0,
    WAN_XXVIF_P2P_AE_SCI_LO_28_CFGP2PSCI_LO_28_FIELD_WIDTH,
    WAN_XXVIF_P2P_AE_SCI_LO_28_CFGP2PSCI_LO_28_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_P2P_AE_SCI_HI_28_CFGP2PSCI_HI_28
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_P2P_AE_SCI_HI_28_CFGP2PSCI_HI_28_FIELD =
{
    "CFGP2PSCI_HI_28",
#if RU_INCLUDE_DESC
    "",
    "Defines the upper 32-bits lookup value of SCI to index 28.",
#endif
    WAN_XXVIF_P2P_AE_SCI_HI_28_CFGP2PSCI_HI_28_FIELD_MASK,
    0,
    WAN_XXVIF_P2P_AE_SCI_HI_28_CFGP2PSCI_HI_28_FIELD_WIDTH,
    WAN_XXVIF_P2P_AE_SCI_HI_28_CFGP2PSCI_HI_28_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_P2P_AE_SCI_LO_29_CFGP2PSCI_LO_29
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_P2P_AE_SCI_LO_29_CFGP2PSCI_LO_29_FIELD =
{
    "CFGP2PSCI_LO_29",
#if RU_INCLUDE_DESC
    "",
    "Defines the lower 32-bits lookup value of SCI to index 29.",
#endif
    WAN_XXVIF_P2P_AE_SCI_LO_29_CFGP2PSCI_LO_29_FIELD_MASK,
    0,
    WAN_XXVIF_P2P_AE_SCI_LO_29_CFGP2PSCI_LO_29_FIELD_WIDTH,
    WAN_XXVIF_P2P_AE_SCI_LO_29_CFGP2PSCI_LO_29_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_P2P_AE_SCI_HI_29_CFGP2PSCI_HI_29
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_P2P_AE_SCI_HI_29_CFGP2PSCI_HI_29_FIELD =
{
    "CFGP2PSCI_HI_29",
#if RU_INCLUDE_DESC
    "",
    "Defines the upper 32-bits lookup value of SCI to index 29.",
#endif
    WAN_XXVIF_P2P_AE_SCI_HI_29_CFGP2PSCI_HI_29_FIELD_MASK,
    0,
    WAN_XXVIF_P2P_AE_SCI_HI_29_CFGP2PSCI_HI_29_FIELD_WIDTH,
    WAN_XXVIF_P2P_AE_SCI_HI_29_CFGP2PSCI_HI_29_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_P2P_AE_SCI_LO_30_CFGP2PSCI_LO_30
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_P2P_AE_SCI_LO_30_CFGP2PSCI_LO_30_FIELD =
{
    "CFGP2PSCI_LO_30",
#if RU_INCLUDE_DESC
    "",
    "Defines the lower 32-bits lookup value of SCI to index 30.",
#endif
    WAN_XXVIF_P2P_AE_SCI_LO_30_CFGP2PSCI_LO_30_FIELD_MASK,
    0,
    WAN_XXVIF_P2P_AE_SCI_LO_30_CFGP2PSCI_LO_30_FIELD_WIDTH,
    WAN_XXVIF_P2P_AE_SCI_LO_30_CFGP2PSCI_LO_30_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_P2P_AE_SCI_HI_30_CFGP2PSCI_HI_30
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_P2P_AE_SCI_HI_30_CFGP2PSCI_HI_30_FIELD =
{
    "CFGP2PSCI_HI_30",
#if RU_INCLUDE_DESC
    "",
    "Defines the upper 32-bits lookup value of SCI to index 30.",
#endif
    WAN_XXVIF_P2P_AE_SCI_HI_30_CFGP2PSCI_HI_30_FIELD_MASK,
    0,
    WAN_XXVIF_P2P_AE_SCI_HI_30_CFGP2PSCI_HI_30_FIELD_WIDTH,
    WAN_XXVIF_P2P_AE_SCI_HI_30_CFGP2PSCI_HI_30_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_P2P_AE_SCI_LO_31_CFGP2PSCI_LO_31
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_P2P_AE_SCI_LO_31_CFGP2PSCI_LO_31_FIELD =
{
    "CFGP2PSCI_LO_31",
#if RU_INCLUDE_DESC
    "",
    "Defines the lower 32-bits lookup value of SCI to index 31.",
#endif
    WAN_XXVIF_P2P_AE_SCI_LO_31_CFGP2PSCI_LO_31_FIELD_MASK,
    0,
    WAN_XXVIF_P2P_AE_SCI_LO_31_CFGP2PSCI_LO_31_FIELD_WIDTH,
    WAN_XXVIF_P2P_AE_SCI_LO_31_CFGP2PSCI_LO_31_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

/******************************************************************************
 * Field: WAN_XXVIF_P2P_AE_SCI_HI_31_CFGP2PSCI_HI_31
 ******************************************************************************/
const ru_field_rec WAN_XXVIF_P2P_AE_SCI_HI_31_CFGP2PSCI_HI_31_FIELD =
{
    "CFGP2PSCI_HI_31",
#if RU_INCLUDE_DESC
    "",
    "Defines the upper 32-bits lookup value of SCI to index 31.",
#endif
    WAN_XXVIF_P2P_AE_SCI_HI_31_CFGP2PSCI_HI_31_FIELD_MASK,
    0,
    WAN_XXVIF_P2P_AE_SCI_HI_31_CFGP2PSCI_HI_31_FIELD_WIDTH,
    WAN_XXVIF_P2P_AE_SCI_HI_31_CFGP2PSCI_HI_31_FIELD_SHIFT,
#if RU_INCLUDE_ACCESS
    ru_access_rw
#endif
};

#endif /* RU_INCLUDE_FIELD_DB */

/******************************************************************************
 * Register: WAN_XXVIF_CTL
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_CTL_FIELDS[] =
{
    &WAN_XXVIF_CTL_RXENCRYPTEN_FIELD,
    &WAN_XXVIF_CTL_CFGDISRXDASAENCRPT_FIELD,
    &WAN_XXVIF_CTL_RXENCRYPTMODE_FIELD,
    &WAN_XXVIF_CTL_TXENCRYPTEN_FIELD,
    &WAN_XXVIF_CTL_CFGDISTXDASAENCRPT_FIELD,
    &WAN_XXVIF_CTL_TXENCRYPTMODE_FIELD,
    &WAN_XXVIF_CTL_CFGENCRC8BITFLIP_FIELD,
    &WAN_XXVIF_CTL_CFGLLIDMODEMSK_FIELD,
    &WAN_XXVIF_CTL_CFGXPNBADCRC32_FIELD,
    &WAN_XXVIF_CTL_CFGDISDISCINFO_FIELD,
    &WAN_XXVIF_CTL_CFGTXFCS2BMODE_FIELD,
    &WAN_XXVIF_CTL_CFGPMCTXENCRC8BAD_FIELD,
    &WAN_XXVIF_CTL_CFGENP2P_FIELD,
    &WAN_XXVIF_CTL_CFGLLIDPROMISCUOUSMODE_FIELD,
    &WAN_XXVIF_CTL_CFGENPONPREAMBLE_FIELD,
    &WAN_XXVIF_CTL_CFGPMCRXENCRC8CHK_FIELD,
    &WAN_XXVIF_CTL_CFGENTX1588_FIELD,
    &WAN_XXVIF_CTL_CFGFECEN_FIELD,
    &WAN_XXVIF_CTL_CFGDISTXMANAGEENCRPT_FIELD,
    &WAN_XXVIF_CTL_CFGENTXFCSAPPEND_FIELD,
    &WAN_XXVIF_CTL_CFGENUP10GSHORTIPG_FIELD,
    &WAN_XXVIF_CTL_XXVIFNOTRDY_FIELD,
    &WAN_XXVIF_CTL_XXVIFDTPORTRSTN_FIELD,
    &WAN_XXVIF_CTL_XPNTXRSTN_FIELD,
    &WAN_XXVIF_CTL_PMCTXRSTN_FIELD,
    &WAN_XXVIF_CTL_SECTXRSTN_FIELD,
    &WAN_XXVIF_CTL_CFGDISTXOAMENCRPT_FIELD,
    &WAN_XXVIF_CTL_CFGDISTXMPCPENCRPT_FIELD,
    &WAN_XXVIF_CTL_PMCRXRSTN_FIELD,
    &WAN_XXVIF_CTL_SECRXRSTN_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_CTL_REG = 
{
    "CTL",
#if RU_INCLUDE_DESC
    "XXVIF_CTL Register",
    "XXVIF control register.",
#endif
    WAN_XXVIF_CTL_REG_OFFSET,
    0,
    0,
    15,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    30,
    WAN_XXVIF_CTL_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_INT_STATUS
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_INT_STATUS_FIELDS[] =
{
    &WAN_XXVIF_INT_STATUS_RESERVED0_FIELD,
    &WAN_XXVIF_INT_STATUS_TXKEY_ERR_EV_INT_FIELD,
    &WAN_XXVIF_INT_STATUS_RXKEY_ERR_EV_3_INT_FIELD,
    &WAN_XXVIF_INT_STATUS_RXKEY_ERR_EV_2_INT_FIELD,
    &WAN_XXVIF_INT_STATUS_RXKEY_ERR_EV_1_INT_FIELD,
    &WAN_XXVIF_INT_STATUS_RXKEY_ERR_EV_0_INT_FIELD,
    &WAN_XXVIF_INT_STATUS_RESERVED1_FIELD,
    &WAN_XXVIF_INT_STATUS_ONESTEPDETCTWTFRAG_FIELD,
    &WAN_XXVIF_INT_STATUS_TS1588PKTABORT_FIELD,
    &WAN_XXVIF_INT_STATUS_TS1588TWOSTEPFF_FIELD,
    &WAN_XXVIF_INT_STATUS_RESERVED2_FIELD,
    &WAN_XXVIF_INT_STATUS_DATAEXCEEDENVSIZE_FIELD,
    &WAN_XXVIF_INT_STATUS_SECRXRPLYPRTCTABRTINT_FIELD,
    &WAN_XXVIF_INT_STATUS_SECTXPKTNUMMAXINT_FIELD,
    &WAN_XXVIF_INT_STATUS_RESERVED3_FIELD,
    &WAN_XXVIF_INT_STATUS_TSFULLUPDINT_FIELD,
    &WAN_XXVIF_INT_STATUS_RESERVED4_FIELD,
    &WAN_XXVIF_INT_STATUS_NEGTIMEINT_FIELD,
    &WAN_XXVIF_INT_STATUS_PMCTSJTTRINT_FIELD,
    &WAN_XXVIF_INT_STATUS_SECRXOUTFFOVRFLWINT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_INT_STATUS_REG = 
{
    "INT_STATUS",
#if RU_INCLUDE_DESC
    "XXVIF_INT_STATUS Register",
    "Interrupts.",
#endif
    WAN_XXVIF_INT_STATUS_REG_OFFSET,
    0,
    0,
    16,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    20,
    WAN_XXVIF_INT_STATUS_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_INT_MASK
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_INT_MASK_FIELDS[] =
{
    &WAN_XXVIF_INT_MASK_RESERVED0_FIELD,
    &WAN_XXVIF_INT_MASK_MSK_TXKEY_ERR_EV_3_INT_FIELD,
    &WAN_XXVIF_INT_MASK_MSK_RXKEY_ERR_EV_3_INT_FIELD,
    &WAN_XXVIF_INT_MASK_MSK_RXKEY_ERR_EV_2_INT_FIELD,
    &WAN_XXVIF_INT_MASK_MSK_RXKEY_ERR_EV_1_INT_FIELD,
    &WAN_XXVIF_INT_MASK_MSK_RXKEY_ERR_EV_0_INT_FIELD,
    &WAN_XXVIF_INT_MASK_RESERVED1_FIELD,
    &WAN_XXVIF_INT_MASK_ONESTEPDETCTWTFRAGMSK_FIELD,
    &WAN_XXVIF_INT_MASK_TS1588PKTABORTMSK_FIELD,
    &WAN_XXVIF_INT_MASK_TS1588TWOSTEPFFMSK_FIELD,
    &WAN_XXVIF_INT_MASK_RESERVED2_FIELD,
    &WAN_XXVIF_INT_MASK_MSKDATAEXCEEDENVSIZE_FIELD,
    &WAN_XXVIF_INT_MASK_MSKSECRXREPLAYPROTCTABORT_FIELD,
    &WAN_XXVIF_INT_MASK_MSKPKTNUMTHRESHINT_FIELD,
    &WAN_XXVIF_INT_MASK_RESERVED3_FIELD,
    &WAN_XXVIF_INT_MASK_MSKTSFULLUPDINT_FIELD,
    &WAN_XXVIF_INT_MASK_RESERVED4_FIELD,
    &WAN_XXVIF_INT_MASK_MSKNEGTIMEINT_FIELD,
    &WAN_XXVIF_INT_MASK_MSKPMCTSJTTRINT_FIELD,
    &WAN_XXVIF_INT_MASK_MSKSECRXOUTFFINT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_INT_MASK_REG = 
{
    "INT_MASK",
#if RU_INCLUDE_DESC
    "XXVIF_INT_MASK Register",
    "Interrupt masks, active low : 0 - mask interrupt; 1 - enable interrupt.",
#endif
    WAN_XXVIF_INT_MASK_REG_OFFSET,
    0,
    0,
    17,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    20,
    WAN_XXVIF_INT_MASK_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_PORT_COMMAND
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_PORT_COMMAND_FIELDS[] =
{
    &WAN_XXVIF_PORT_COMMAND_DATAPORTBUSY_FIELD,
    &WAN_XXVIF_PORT_COMMAND_RESERVED0_FIELD,
    &WAN_XXVIF_PORT_COMMAND_PORTSELECT_FIELD,
    &WAN_XXVIF_PORT_COMMAND_PORTOPCODE_FIELD,
    &WAN_XXVIF_PORT_COMMAND_PORTADDRESS_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_PORT_COMMAND_REG = 
{
    "PORT_COMMAND",
#if RU_INCLUDE_DESC
    "XXVIF_PORT_COMMAND Register",
    "Provides dataPort read/write access to various RAMs.",
#endif
    WAN_XXVIF_PORT_COMMAND_REG_OFFSET,
    0,
    0,
    18,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    5,
    WAN_XXVIF_PORT_COMMAND_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_PORT_DATA_0
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_PORT_DATA_0_FIELDS[] =
{
    &WAN_XXVIF_PORT_DATA_0_PORTDATA0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_PORT_DATA_0_REG = 
{
    "PORT_DATA_0",
#if RU_INCLUDE_DESC
    "XXVIF_PORT_DATA_0 Register",
    "Stores the pre-write data for writing; and the post-read data for"
    "reading.",
#endif
    WAN_XXVIF_PORT_DATA_0_REG_OFFSET,
    0,
    0,
    19,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_PORT_DATA_0_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_PORT_DATA_1
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_PORT_DATA_1_FIELDS[] =
{
    &WAN_XXVIF_PORT_DATA_1_PORTDATA1_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_PORT_DATA_1_REG = 
{
    "PORT_DATA_1",
#if RU_INCLUDE_DESC
    "XXVIF_PORT_DATA_1 Register",
    "Stores the pre-write data for writing; and the post-read data for"
    "reading.",
#endif
    WAN_XXVIF_PORT_DATA_1_REG_OFFSET,
    0,
    0,
    20,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_PORT_DATA_1_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_PORT_DATA_2
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_PORT_DATA_2_FIELDS[] =
{
    &WAN_XXVIF_PORT_DATA_2_PORTDATA2_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_PORT_DATA_2_REG = 
{
    "PORT_DATA_2",
#if RU_INCLUDE_DESC
    "XXVIF_PORT_DATA_2 Register",
    "Stores the pre-write data for writing; and the post-read data for"
    "reading.",
#endif
    WAN_XXVIF_PORT_DATA_2_REG_OFFSET,
    0,
    0,
    21,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_PORT_DATA_2_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_PORT_DATA_3
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_PORT_DATA_3_FIELDS[] =
{
    &WAN_XXVIF_PORT_DATA_3_PORTDATA3_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_PORT_DATA_3_REG = 
{
    "PORT_DATA_3",
#if RU_INCLUDE_DESC
    "XXVIF_PORT_DATA_3 Register",
    "Stores the pre-write data for writing; and the post-read data for"
    "reading.",
#endif
    WAN_XXVIF_PORT_DATA_3_REG_OFFSET,
    0,
    0,
    22,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_PORT_DATA_3_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_PORT_DATA_4
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_PORT_DATA_4_FIELDS[] =
{
    &WAN_XXVIF_PORT_DATA_4_PORTDATA4_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_PORT_DATA_4_REG = 
{
    "PORT_DATA_4",
#if RU_INCLUDE_DESC
    "XXVIF_PORT_DATA_4 Register",
    "Stores the pre-write data for writing; and the post-read data for"
    "reading.",
#endif
    WAN_XXVIF_PORT_DATA_4_REG_OFFSET,
    0,
    0,
    23,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_PORT_DATA_4_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_PORT_DATA_5
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_PORT_DATA_5_FIELDS[] =
{
    &WAN_XXVIF_PORT_DATA_5_PORTDATA5_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_PORT_DATA_5_REG = 
{
    "PORT_DATA_5",
#if RU_INCLUDE_DESC
    "XXVIF_PORT_DATA_5 Register",
    "Stores the pre-write data for writing; and the post-read data for"
    "reading.",
#endif
    WAN_XXVIF_PORT_DATA_5_REG_OFFSET,
    0,
    0,
    24,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_PORT_DATA_5_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_PORT_DATA_6
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_PORT_DATA_6_FIELDS[] =
{
    &WAN_XXVIF_PORT_DATA_6_PORTDATA6_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_PORT_DATA_6_REG = 
{
    "PORT_DATA_6",
#if RU_INCLUDE_DESC
    "XXVIF_PORT_DATA_6 Register",
    "Stores the pre-write data for writing; and the post-read data for"
    "reading.",
#endif
    WAN_XXVIF_PORT_DATA_6_REG_OFFSET,
    0,
    0,
    25,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_PORT_DATA_6_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_PORT_DATA_7
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_PORT_DATA_7_FIELDS[] =
{
    &WAN_XXVIF_PORT_DATA_7_PORTDATA7_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_PORT_DATA_7_REG = 
{
    "PORT_DATA_7",
#if RU_INCLUDE_DESC
    "XXVIF_PORT_DATA_7 Register",
    "Stores the pre-write data for writing; and the post-read data for"
    "reading.",
#endif
    WAN_XXVIF_PORT_DATA_7_REG_OFFSET,
    0,
    0,
    26,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_PORT_DATA_7_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_MACSEC
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_MACSEC_FIELDS[] =
{
    &WAN_XXVIF_MACSEC_RESERVED0_FIELD,
    &WAN_XXVIF_MACSEC_CFGMACSECETHERTYPE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_MACSEC_REG = 
{
    "MACSEC",
#if RU_INCLUDE_DESC
    "XXVIF_MACSEC Register",
    "This register specifies the 802.1ae MacSec Ethertype to be inserted"
    "into the packet.",
#endif
    WAN_XXVIF_MACSEC_REG_OFFSET,
    0,
    0,
    27,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    WAN_XXVIF_MACSEC_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_XPN_XMT_OFFSET
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_XPN_XMT_OFFSET_FIELDS[] =
{
    &WAN_XXVIF_XPN_XMT_OFFSET_RESERVED0_FIELD,
    &WAN_XXVIF_XPN_XMT_OFFSET_CFGENDEFCNT_FIELD,
    &WAN_XXVIF_XPN_XMT_OFFSET_CFGXPNXMTOFFSET_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_XPN_XMT_OFFSET_REG = 
{
    "XPN_XMT_OFFSET",
#if RU_INCLUDE_DESC
    "XXVIF_XPN_XMT_OFFSET Register",
    "Specifies the transmit offset, relative to the current MPCP.",
#endif
    WAN_XXVIF_XPN_XMT_OFFSET_REG_OFFSET,
    0,
    0,
    28,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    WAN_XXVIF_XPN_XMT_OFFSET_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_XPN_TIMESTAMP_OFFSET
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_XPN_TIMESTAMP_OFFSET_FIELDS[] =
{
    &WAN_XXVIF_XPN_TIMESTAMP_OFFSET_CFGXPNMPCPTSOFFSET_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_XPN_TIMESTAMP_OFFSET_REG = 
{
    "XPN_TIMESTAMP_OFFSET",
#if RU_INCLUDE_DESC
    "XXVIF_XPN_TIMESTAMP_OFFSET Register",
    "Specifies the offset to add to MPCP's timestamp.",
#endif
    WAN_XXVIF_XPN_TIMESTAMP_OFFSET_REG_OFFSET,
    0,
    0,
    29,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_XPN_TIMESTAMP_OFFSET_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_TS_JITTER_THRESH
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_TS_JITTER_THRESH_FIELDS[] =
{
    &WAN_XXVIF_TS_JITTER_THRESH_RESERVED0_FIELD,
    &WAN_XXVIF_TS_JITTER_THRESH_CFGTSJTTRTHRESH_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_TS_JITTER_THRESH_REG = 
{
    "TS_JITTER_THRESH",
#if RU_INCLUDE_DESC
    "XXVIF_TS_JITTER_THRESH Register",
    "Specifies the threshold to generate pmcRxTsJitter interrupt.",
#endif
    WAN_XXVIF_TS_JITTER_THRESH_REG_OFFSET,
    0,
    0,
    30,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    WAN_XXVIF_TS_JITTER_THRESH_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_TS_UPDATE
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_TS_UPDATE_FIELDS[] =
{
    &WAN_XXVIF_TS_UPDATE_CFGTSFULLUPDTHR_FIELD,
    &WAN_XXVIF_TS_UPDATE_RESERVED0_FIELD,
    &WAN_XXVIF_TS_UPDATE_CFGTSUPDPER_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_TS_UPDATE_REG = 
{
    "TS_UPDATE",
#if RU_INCLUDE_DESC
    "XXVIF_TS_UPDATE Register",
    "Provides timestamp update control.",
#endif
    WAN_XXVIF_TS_UPDATE_REG_OFFSET,
    0,
    0,
    31,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    WAN_XXVIF_TS_UPDATE_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_DISCOVER_INFO
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_DISCOVER_INFO_FIELDS[] =
{
    &WAN_XXVIF_DISCOVER_INFO_RESERVED0_FIELD,
    &WAN_XXVIF_DISCOVER_INFO_CFGDISCINFOFLD_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_DISCOVER_INFO_REG = 
{
    "DISCOVER_INFO",
#if RU_INCLUDE_DESC
    "XXVIF_DISCOVER_INFO Register",
    "Specifies the discovery information field.",
#endif
    WAN_XXVIF_DISCOVER_INFO_REG_OFFSET,
    0,
    0,
    32,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    WAN_XXVIF_DISCOVER_INFO_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_SECRX_KEYNUM
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_SECRX_KEYNUM_FIELDS[] =
{
    &WAN_XXVIF_SECRX_KEYNUM_KEYSTATRX_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_SECRX_KEYNUM_REG = 
{
    "SECRX_KEYNUM",
#if RU_INCLUDE_DESC
    "XXVIF_SECRX_KEYNUM Register",
    "Provides downstream encryption key number stat, per LLID.",
#endif
    WAN_XXVIF_SECRX_KEYNUM_REG_OFFSET,
    0,
    0,
    33,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_SECRX_KEYNUM_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_SECRX_ENCRYPT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_SECRX_ENCRYPT_FIELDS[] =
{
    &WAN_XXVIF_SECRX_ENCRYPT_ENCRSTATRX_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_SECRX_ENCRYPT_REG = 
{
    "SECRX_ENCRYPT",
#if RU_INCLUDE_DESC
    "XXVIF_SECRX_ENCRYPT Register",
    "Provides downstream encryption stat, per LLID.",
#endif
    WAN_XXVIF_SECRX_ENCRYPT_REG_OFFSET,
    0,
    0,
    34,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_SECRX_ENCRYPT_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_PMC_FRAME_RX_CNT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_PMC_FRAME_RX_CNT_FIELDS[] =
{
    &WAN_XXVIF_PMC_FRAME_RX_CNT_PMCRXFRAMECNT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_PMC_FRAME_RX_CNT_REG = 
{
    "PMC_FRAME_RX_CNT",
#if RU_INCLUDE_DESC
    "XXVIF_PMC_FRAME_RX_CNT Register",
    "PMC-RX receive frame count stat.",
#endif
    WAN_XXVIF_PMC_FRAME_RX_CNT_REG_OFFSET,
    0,
    0,
    35,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_PMC_FRAME_RX_CNT_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_PMC_BYTE_RX_CNT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_PMC_BYTE_RX_CNT_FIELDS[] =
{
    &WAN_XXVIF_PMC_BYTE_RX_CNT_PMCRXBYTECNT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_PMC_BYTE_RX_CNT_REG = 
{
    "PMC_BYTE_RX_CNT",
#if RU_INCLUDE_DESC
    "XXVIF_PMC_BYTE_RX_CNT Register",
    "PMC-RX byte count stat.",
#endif
    WAN_XXVIF_PMC_BYTE_RX_CNT_REG_OFFSET,
    0,
    0,
    36,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_PMC_BYTE_RX_CNT_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_PMC_CRC8_ERR_RX_CNT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_PMC_CRC8_ERR_RX_CNT_FIELDS[] =
{
    &WAN_XXVIF_PMC_CRC8_ERR_RX_CNT_PMCRXCRC8ERRCNT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_PMC_CRC8_ERR_RX_CNT_REG = 
{
    "PMC_CRC8_ERR_RX_CNT",
#if RU_INCLUDE_DESC
    "XXVIF_PMC_CRC8_ERR_RX_CNT Register",
    "PMC-RX crc8 error stat.",
#endif
    WAN_XXVIF_PMC_CRC8_ERR_RX_CNT_REG_OFFSET,
    0,
    0,
    37,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_PMC_CRC8_ERR_RX_CNT_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_XPN_DATA_FRM_CNT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_XPN_DATA_FRM_CNT_FIELDS[] =
{
    &WAN_XXVIF_XPN_DATA_FRM_CNT_XPNDTFRAMECNT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_XPN_DATA_FRM_CNT_REG = 
{
    "XPN_DATA_FRM_CNT",
#if RU_INCLUDE_DESC
    "XXVIF_XPN_DATA_FRM_CNT Register",
    "XPN transmit data frame count.",
#endif
    WAN_XXVIF_XPN_DATA_FRM_CNT_REG_OFFSET,
    0,
    0,
    38,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_XPN_DATA_FRM_CNT_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_XPN_DATA_BYTE_CNT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_XPN_DATA_BYTE_CNT_FIELDS[] =
{
    &WAN_XXVIF_XPN_DATA_BYTE_CNT_XPNDTBYTECNT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_XPN_DATA_BYTE_CNT_REG = 
{
    "XPN_DATA_BYTE_CNT",
#if RU_INCLUDE_DESC
    "XXVIF_XPN_DATA_BYTE_CNT Register",
    "XPN transmit data byte count.",
#endif
    WAN_XXVIF_XPN_DATA_BYTE_CNT_REG_OFFSET,
    0,
    0,
    39,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_XPN_DATA_BYTE_CNT_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_XPN_MPCP_FRM_CNT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_XPN_MPCP_FRM_CNT_FIELDS[] =
{
    &WAN_XXVIF_XPN_MPCP_FRM_CNT_XPNMPCPFRAMECNT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_XPN_MPCP_FRM_CNT_REG = 
{
    "XPN_MPCP_FRM_CNT",
#if RU_INCLUDE_DESC
    "XXVIF_XPN_MPCP_FRM_CNT Register",
    "XPN transmit MPCP frame count.",
#endif
    WAN_XXVIF_XPN_MPCP_FRM_CNT_REG_OFFSET,
    0,
    0,
    40,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_XPN_MPCP_FRM_CNT_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_XPN_OAM_FRM_CNT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_XPN_OAM_FRM_CNT_FIELDS[] =
{
    &WAN_XXVIF_XPN_OAM_FRM_CNT_XPNOAMFRAMECNT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_XPN_OAM_FRM_CNT_REG = 
{
    "XPN_OAM_FRM_CNT",
#if RU_INCLUDE_DESC
    "XXVIF_XPN_OAM_FRM_CNT Register",
    "XPN transmit OAM frame count.",
#endif
    WAN_XXVIF_XPN_OAM_FRM_CNT_REG_OFFSET,
    0,
    0,
    41,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_XPN_OAM_FRM_CNT_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_XPN_OAM_BYTE_CNT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_XPN_OAM_BYTE_CNT_FIELDS[] =
{
    &WAN_XXVIF_XPN_OAM_BYTE_CNT_XPNOAMBYTECNT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_XPN_OAM_BYTE_CNT_REG = 
{
    "XPN_OAM_BYTE_CNT",
#if RU_INCLUDE_DESC
    "XXVIF_XPN_OAM_BYTE_CNT Register",
    "XPN transmit OAM byte count.",
#endif
    WAN_XXVIF_XPN_OAM_BYTE_CNT_REG_OFFSET,
    0,
    0,
    42,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_XPN_OAM_BYTE_CNT_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_SEC_ABORT_FRM_CNT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_SEC_ABORT_FRM_CNT_FIELDS[] =
{
    &WAN_XXVIF_SEC_ABORT_FRM_CNT_SECRXABORTFRMCNT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_SEC_ABORT_FRM_CNT_REG = 
{
    "SEC_ABORT_FRM_CNT",
#if RU_INCLUDE_DESC
    "XXVIF_SEC_ABORT_FRM_CNT Register",
    "SEC-RX abort frame stat.",
#endif
    WAN_XXVIF_SEC_ABORT_FRM_CNT_REG_OFFSET,
    0,
    0,
    43,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_SEC_ABORT_FRM_CNT_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_LLID
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_LLID_FIELDS[] =
{
    &WAN_XXVIF_LLID_RESERVED0_FIELD,
    &WAN_XXVIF_LLID_CFGONULLID0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_LLID_REG = 
{
    "LLID",
#if RU_INCLUDE_DESC
    "XXVIF_LLID %i Register",
    "Configures LLID index 0 translation.",
#endif
    WAN_XXVIF_LLID_REG_OFFSET,
    WAN_XXVIF_LLID_REG_RAM_CNT,
    4,
    44,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    WAN_XXVIF_LLID_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_TRANSPORT_TIME
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_TRANSPORT_TIME_FIELDS[] =
{
    &WAN_XXVIF_TRANSPORT_TIME_CFTRANSPORTTIME_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_TRANSPORT_TIME_REG = 
{
    "TRANSPORT_TIME",
#if RU_INCLUDE_DESC
    "XXVIF_TRANSPORT_TIME Register",
    "Specifies the MPCP time to generate a one pulse per second (PPS)"
    "signal.",
#endif
    WAN_XXVIF_TRANSPORT_TIME_REG_OFFSET,
    0,
    0,
    45,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_TRANSPORT_TIME_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_MPCP_TIME
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_MPCP_TIME_FIELDS[] =
{
    &WAN_XXVIF_MPCP_TIME_CURMPCPTS_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_MPCP_TIME_REG = 
{
    "MPCP_TIME",
#if RU_INCLUDE_DESC
    "XXVIF_MPCP_TIME Register",
    "Provides the current MPCP time.",
#endif
    WAN_XXVIF_MPCP_TIME_REG_OFFSET,
    0,
    0,
    46,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_MPCP_TIME_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_PMCTX_CTL
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_PMCTX_CTL_FIELDS[] =
{
    &WAN_XXVIF_PMCTX_CTL_RESERVED0_FIELD,
    &WAN_XXVIF_PMCTX_CTL_CFGENNOWAITMPCPUPD_FIELD,
    &WAN_XXVIF_PMCTX_CTL_CFGENIDLEDSCRD_FIELD,
    &WAN_XXVIF_PMCTX_CTL_RESERVED1_FIELD,
    &WAN_XXVIF_PMCTX_CTL_CFGENGTXMTTIME_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_PMCTX_CTL_REG = 
{
    "PMCTX_CTL",
#if RU_INCLUDE_DESC
    "XXVIF_PMCTX_CTL Register",
    "Provides the control for PMC.",
#endif
    WAN_XXVIF_PMCTX_CTL_REG_OFFSET,
    0,
    0,
    47,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    5,
    WAN_XXVIF_PMCTX_CTL_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_SEC_CTL
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_SEC_CTL_FIELDS[] =
{
    &WAN_XXVIF_SEC_CTL_CFG_MACSEC_XPN_TX_FIELD,
    &WAN_XXVIF_SEC_CTL_CFG_MACSEC_XPN_RX_FIELD,
    &WAN_XXVIF_SEC_CTL_RESERVED0_FIELD,
    &WAN_XXVIF_SEC_CTL_CFGENAES_256_TX_FIELD,
    &WAN_XXVIF_SEC_CTL_CFGENAES_256_RX_FIELD,
    &WAN_XXVIF_SEC_CTL_CFGDISP2PDNINDEXMAP_FIELD,
    &WAN_XXVIF_SEC_CTL_CFGDISP2PUPINDEXMAP_FIELD,
    &WAN_XXVIF_SEC_CTL_CFGDISMPCPMUX4ENCRPTMPCP_FIELD,
    &WAN_XXVIF_SEC_CTL_CFGKEYNUM_4_AN_3_FIELD,
    &WAN_XXVIF_SEC_CTL_CFGKEYNUM_4_AN_2_FIELD,
    &WAN_XXVIF_SEC_CTL_CFGKEYNUM_4_AN_1_FIELD,
    &WAN_XXVIF_SEC_CTL_CFGKEYNUM_4_AN_0_FIELD,
    &WAN_XXVIF_SEC_CTL_CFGENZEROOHMPCPCORRECT_FIELD,
    &WAN_XXVIF_SEC_CTL_CFGSECRXENSHORTLEN_FIELD,
    &WAN_XXVIF_SEC_CTL_CFGENSECTXFAKEAES_FIELD,
    &WAN_XXVIF_SEC_CTL_CFGENSECRXFAKEAES_FIELD,
    &WAN_XXVIF_SEC_CTL_CFGSECRXENPKTNUMRLOVR_FIELD,
    &WAN_XXVIF_SEC_CTL_RESERVED1_FIELD,
    &WAN_XXVIF_SEC_CTL_CFGSECTXENPKTNUMRLOVR_FIELD,
    &WAN_XXVIF_SEC_CTL_CFGENAEREPLAYPRCT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_SEC_CTL_REG = 
{
    "SEC_CTL",
#if RU_INCLUDE_DESC
    "XXVIF_SEC_CTL Register",
    "Provides control for security.",
#endif
    WAN_XXVIF_SEC_CTL_REG_OFFSET,
    0,
    0,
    48,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    20,
    WAN_XXVIF_SEC_CTL_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_AE_PKTNUM_WINDOW
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_AE_PKTNUM_WINDOW_FIELDS[] =
{
    &WAN_XXVIF_AE_PKTNUM_WINDOW_CFGAEPKTNUMWND_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_AE_PKTNUM_WINDOW_REG = 
{
    "AE_PKTNUM_WINDOW",
#if RU_INCLUDE_DESC
    "XXVIF_AE_PKTNUM_WINDOW Register",
    "Provides the tolerance for packet number reception in replay protection"
    "mode.  Only applicable in 802.1ae security mode.",
#endif
    WAN_XXVIF_AE_PKTNUM_WINDOW_REG_OFFSET,
    0,
    0,
    49,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_AE_PKTNUM_WINDOW_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_AE_PKTNUM_THRESH
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_AE_PKTNUM_THRESH_FIELDS[] =
{
    &WAN_XXVIF_AE_PKTNUM_THRESH_CFGPKTNUMMAXTHRESH_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_AE_PKTNUM_THRESH_REG = 
{
    "AE_PKTNUM_THRESH",
#if RU_INCLUDE_DESC
    "XXVIF_AE_PKTNUM_THRESH Register",
    "Provides the threshold to warn of impending packet number rollover on"
    "transmit.",
#endif
    WAN_XXVIF_AE_PKTNUM_THRESH_REG_OFFSET,
    0,
    0,
    50,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_AE_PKTNUM_THRESH_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_SECTX_KEYNUM
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_SECTX_KEYNUM_FIELDS[] =
{
    &WAN_XXVIF_SECTX_KEYNUM_KEYSTATTX_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_SECTX_KEYNUM_REG = 
{
    "SECTX_KEYNUM",
#if RU_INCLUDE_DESC
    "XXVIF_SECTX_KEYNUM Register",
    "Provides upstream encryption key number stat, per LLID.",
#endif
    WAN_XXVIF_SECTX_KEYNUM_REG_OFFSET,
    0,
    0,
    51,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_SECTX_KEYNUM_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_SECTX_ENCRYPT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_SECTX_ENCRYPT_FIELDS[] =
{
    &WAN_XXVIF_SECTX_ENCRYPT_ENCRSTATTX_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_SECTX_ENCRYPT_REG = 
{
    "SECTX_ENCRYPT",
#if RU_INCLUDE_DESC
    "XXVIF_SECTX_ENCRYPT Register",
    "Provides upstream encryption  stat, per LLID.",
#endif
    WAN_XXVIF_SECTX_ENCRYPT_REG_OFFSET,
    0,
    0,
    52,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_SECTX_ENCRYPT_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_AE_PKTNUM_STAT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_AE_PKTNUM_STAT_FIELDS[] =
{
    &WAN_XXVIF_AE_PKTNUM_STAT_RESERVED0_FIELD,
    &WAN_XXVIF_AE_PKTNUM_STAT_SECTXINDXWTPKTNUMMAX_FIELD,
    &WAN_XXVIF_AE_PKTNUM_STAT_RESERVED1_FIELD,
    &WAN_XXVIF_AE_PKTNUM_STAT_SECRXINDXWTPKTNUMABORT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_AE_PKTNUM_STAT_REG = 
{
    "AE_PKTNUM_STAT",
#if RU_INCLUDE_DESC
    "XXVIF_AE_PKTNUM_STAT Register",
    "Provides packet number status.",
#endif
    WAN_XXVIF_AE_PKTNUM_STAT_REG_OFFSET,
    0,
    0,
    53,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    4,
    WAN_XXVIF_AE_PKTNUM_STAT_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_BURST_PRELAUNCH_OFFSET
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_BURST_PRELAUNCH_OFFSET_FIELDS[] =
{
    &WAN_XXVIF_BURST_PRELAUNCH_OFFSET_CFGBURSTPRELAUNCHOFFSET_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_BURST_PRELAUNCH_OFFSET_REG = 
{
    "BURST_PRELAUNCH_OFFSET",
#if RU_INCLUDE_DESC
    "XXVIF_BURST_PRELAUNCH_OFFSET Register",
    "Provides prelaunch time of burst data from ONU, relative to the"
    "grant-start-time.",
#endif
    WAN_XXVIF_BURST_PRELAUNCH_OFFSET_REG_OFFSET,
    0,
    0,
    54,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_BURST_PRELAUNCH_OFFSET_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_VLAN_TYPE
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_VLAN_TYPE_FIELDS[] =
{
    &WAN_XXVIF_VLAN_TYPE_RESERVED0_FIELD,
    &WAN_XXVIF_VLAN_TYPE_CFGVLANTYPE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_VLAN_TYPE_REG = 
{
    "VLAN_TYPE",
#if RU_INCLUDE_DESC
    "XXVIF_VLAN_TYPE Register",
    "Provides a programmable VLAN type identifier for upstream P2P traffic.",
#endif
    WAN_XXVIF_VLAN_TYPE_REG_OFFSET,
    0,
    0,
    55,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    WAN_XXVIF_VLAN_TYPE_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_P2P_AE_SCI_EN
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_P2P_AE_SCI_EN_FIELDS[] =
{
    &WAN_XXVIF_P2P_AE_SCI_EN_CFGP2PSCIEN_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_P2P_AE_SCI_EN_REG = 
{
    "P2P_AE_SCI_EN",
#if RU_INCLUDE_DESC
    "XXVIF_P2P_AE_SCI_EN Register",
    "Enables SCI lookup for 802.1ae, P2P downstream traffic.",
#endif
    WAN_XXVIF_P2P_AE_SCI_EN_REG_OFFSET,
    0,
    0,
    56,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_P2P_AE_SCI_EN_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_P2P_AE_SCI_LO_0
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_P2P_AE_SCI_LO_0_FIELDS[] =
{
    &WAN_XXVIF_P2P_AE_SCI_LO_0_CFGP2PSCI_LO_0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_P2P_AE_SCI_LO_0_REG = 
{
    "P2P_AE_SCI_LO_0",
#if RU_INCLUDE_DESC
    "XXVIF_P2P_AE_SCI_LO_0 Register",
    "Provides SCI lookup for 802.1ae, P2P downstream traffic.",
#endif
    WAN_XXVIF_P2P_AE_SCI_LO_0_REG_OFFSET,
    0,
    0,
    57,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_P2P_AE_SCI_LO_0_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_P2P_AE_SCI_HI_0
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_P2P_AE_SCI_HI_0_FIELDS[] =
{
    &WAN_XXVIF_P2P_AE_SCI_HI_0_CFGP2PSCI_HI_0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_P2P_AE_SCI_HI_0_REG = 
{
    "P2P_AE_SCI_HI_0",
#if RU_INCLUDE_DESC
    "XXVIF_P2P_AE_SCI_HI_0 Register",
    "Provides SCI lookup for 802.1ae, P2P downstream traffic.",
#endif
    WAN_XXVIF_P2P_AE_SCI_HI_0_REG_OFFSET,
    0,
    0,
    58,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_P2P_AE_SCI_HI_0_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_P2P_AE_SCI_LO_1
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_P2P_AE_SCI_LO_1_FIELDS[] =
{
    &WAN_XXVIF_P2P_AE_SCI_LO_1_CFGP2PSCI_LO_1_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_P2P_AE_SCI_LO_1_REG = 
{
    "P2P_AE_SCI_LO_1",
#if RU_INCLUDE_DESC
    "XXVIF_P2P_AE_SCI_LO_1 Register",
    "Provides SCI lookup for 802.1ae, P2P downstream traffic.",
#endif
    WAN_XXVIF_P2P_AE_SCI_LO_1_REG_OFFSET,
    0,
    0,
    59,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_P2P_AE_SCI_LO_1_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_P2P_AE_SCI_HI_1
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_P2P_AE_SCI_HI_1_FIELDS[] =
{
    &WAN_XXVIF_P2P_AE_SCI_HI_1_CFGP2PSCI_HI_1_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_P2P_AE_SCI_HI_1_REG = 
{
    "P2P_AE_SCI_HI_1",
#if RU_INCLUDE_DESC
    "XXVIF_P2P_AE_SCI_HI_1 Register",
    "Provides SCI lookup for 802.1ae, P2P downstream traffic.",
#endif
    WAN_XXVIF_P2P_AE_SCI_HI_1_REG_OFFSET,
    0,
    0,
    60,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_P2P_AE_SCI_HI_1_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_P2P_AE_SCI_LO_2
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_P2P_AE_SCI_LO_2_FIELDS[] =
{
    &WAN_XXVIF_P2P_AE_SCI_LO_2_CFGP2PSCI_LO_2_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_P2P_AE_SCI_LO_2_REG = 
{
    "P2P_AE_SCI_LO_2",
#if RU_INCLUDE_DESC
    "XXVIF_P2P_AE_SCI_LO_2 Register",
    "Provides SCI lookup for 802.1ae, P2P downstream traffic.",
#endif
    WAN_XXVIF_P2P_AE_SCI_LO_2_REG_OFFSET,
    0,
    0,
    61,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_P2P_AE_SCI_LO_2_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_P2P_AE_SCI_HI_2
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_P2P_AE_SCI_HI_2_FIELDS[] =
{
    &WAN_XXVIF_P2P_AE_SCI_HI_2_CFGP2PSCI_HI_2_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_P2P_AE_SCI_HI_2_REG = 
{
    "P2P_AE_SCI_HI_2",
#if RU_INCLUDE_DESC
    "XXVIF_P2P_AE_SCI_HI_2 Register",
    "Provides SCI lookup for 802.1ae, P2P downstream traffic.",
#endif
    WAN_XXVIF_P2P_AE_SCI_HI_2_REG_OFFSET,
    0,
    0,
    62,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_P2P_AE_SCI_HI_2_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_P2P_AE_SCI_LO_3
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_P2P_AE_SCI_LO_3_FIELDS[] =
{
    &WAN_XXVIF_P2P_AE_SCI_LO_3_CFGP2PSCI_LO_3_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_P2P_AE_SCI_LO_3_REG = 
{
    "P2P_AE_SCI_LO_3",
#if RU_INCLUDE_DESC
    "XXVIF_P2P_AE_SCI_LO_3 Register",
    "Provides SCI lookup for 802.1ae, P2P downstream traffic.",
#endif
    WAN_XXVIF_P2P_AE_SCI_LO_3_REG_OFFSET,
    0,
    0,
    63,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_P2P_AE_SCI_LO_3_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_P2P_AE_SCI_HI_3
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_P2P_AE_SCI_HI_3_FIELDS[] =
{
    &WAN_XXVIF_P2P_AE_SCI_HI_3_CFGP2PSCI_HI_3_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_P2P_AE_SCI_HI_3_REG = 
{
    "P2P_AE_SCI_HI_3",
#if RU_INCLUDE_DESC
    "XXVIF_P2P_AE_SCI_HI_3 Register",
    "Provides SCI lookup for 802.1ae, P2P downstream traffic.",
#endif
    WAN_XXVIF_P2P_AE_SCI_HI_3_REG_OFFSET,
    0,
    0,
    64,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_P2P_AE_SCI_HI_3_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_P2P_AE_SCI_LO_4
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_P2P_AE_SCI_LO_4_FIELDS[] =
{
    &WAN_XXVIF_P2P_AE_SCI_LO_4_CFGP2PSCI_LO_4_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_P2P_AE_SCI_LO_4_REG = 
{
    "P2P_AE_SCI_LO_4",
#if RU_INCLUDE_DESC
    "XXVIF_P2P_AE_SCI_LO_4 Register",
    "Provides SCI lookup for 802.1ae, P2P downstream traffic.",
#endif
    WAN_XXVIF_P2P_AE_SCI_LO_4_REG_OFFSET,
    0,
    0,
    65,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_P2P_AE_SCI_LO_4_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_P2P_AE_SCI_HI_4
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_P2P_AE_SCI_HI_4_FIELDS[] =
{
    &WAN_XXVIF_P2P_AE_SCI_HI_4_CFGP2PSCI_HI_4_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_P2P_AE_SCI_HI_4_REG = 
{
    "P2P_AE_SCI_HI_4",
#if RU_INCLUDE_DESC
    "XXVIF_P2P_AE_SCI_HI_4 Register",
    "Provides SCI lookup for 802.1ae, P2P downstream traffic.",
#endif
    WAN_XXVIF_P2P_AE_SCI_HI_4_REG_OFFSET,
    0,
    0,
    66,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_P2P_AE_SCI_HI_4_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_P2P_AE_SCI_LO_5
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_P2P_AE_SCI_LO_5_FIELDS[] =
{
    &WAN_XXVIF_P2P_AE_SCI_LO_5_CFGP2PSCI_LO_5_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_P2P_AE_SCI_LO_5_REG = 
{
    "P2P_AE_SCI_LO_5",
#if RU_INCLUDE_DESC
    "XXVIF_P2P_AE_SCI_LO_5 Register",
    "Provides SCI lookup for 802.1ae, P2P downstream traffic.",
#endif
    WAN_XXVIF_P2P_AE_SCI_LO_5_REG_OFFSET,
    0,
    0,
    67,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_P2P_AE_SCI_LO_5_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_P2P_AE_SCI_HI_5
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_P2P_AE_SCI_HI_5_FIELDS[] =
{
    &WAN_XXVIF_P2P_AE_SCI_HI_5_CFGP2PSCI_HI_5_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_P2P_AE_SCI_HI_5_REG = 
{
    "P2P_AE_SCI_HI_5",
#if RU_INCLUDE_DESC
    "XXVIF_P2P_AE_SCI_HI_5 Register",
    "Provides SCI lookup for 802.1ae, P2P downstream traffic.",
#endif
    WAN_XXVIF_P2P_AE_SCI_HI_5_REG_OFFSET,
    0,
    0,
    68,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_P2P_AE_SCI_HI_5_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_P2P_AE_SCI_LO_6
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_P2P_AE_SCI_LO_6_FIELDS[] =
{
    &WAN_XXVIF_P2P_AE_SCI_LO_6_CFGP2PSCI_LO_6_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_P2P_AE_SCI_LO_6_REG = 
{
    "P2P_AE_SCI_LO_6",
#if RU_INCLUDE_DESC
    "XXVIF_P2P_AE_SCI_LO_6 Register",
    "Provides SCI lookup for 802.1ae, P2P downstream traffic.",
#endif
    WAN_XXVIF_P2P_AE_SCI_LO_6_REG_OFFSET,
    0,
    0,
    69,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_P2P_AE_SCI_LO_6_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_P2P_AE_SCI_HI_6
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_P2P_AE_SCI_HI_6_FIELDS[] =
{
    &WAN_XXVIF_P2P_AE_SCI_HI_6_CFGP2PSCI_HI_6_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_P2P_AE_SCI_HI_6_REG = 
{
    "P2P_AE_SCI_HI_6",
#if RU_INCLUDE_DESC
    "XXVIF_P2P_AE_SCI_HI_6 Register",
    "Provides SCI lookup for 802.1ae, P2P downstream traffic.",
#endif
    WAN_XXVIF_P2P_AE_SCI_HI_6_REG_OFFSET,
    0,
    0,
    70,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_P2P_AE_SCI_HI_6_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_P2P_AE_SCI_LO_7
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_P2P_AE_SCI_LO_7_FIELDS[] =
{
    &WAN_XXVIF_P2P_AE_SCI_LO_7_CFGP2PSCI_LO_7_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_P2P_AE_SCI_LO_7_REG = 
{
    "P2P_AE_SCI_LO_7",
#if RU_INCLUDE_DESC
    "XXVIF_P2P_AE_SCI_LO_7 Register",
    "Provides SCI lookup for 802.1ae, P2P downstream traffic.",
#endif
    WAN_XXVIF_P2P_AE_SCI_LO_7_REG_OFFSET,
    0,
    0,
    71,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_P2P_AE_SCI_LO_7_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_P2P_AE_SCI_HI_7
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_P2P_AE_SCI_HI_7_FIELDS[] =
{
    &WAN_XXVIF_P2P_AE_SCI_HI_7_CFGP2PSCI_HI_7_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_P2P_AE_SCI_HI_7_REG = 
{
    "P2P_AE_SCI_HI_7",
#if RU_INCLUDE_DESC
    "XXVIF_P2P_AE_SCI_HI_7 Register",
    "Provides SCI lookup for 802.1ae, P2P downstream traffic.",
#endif
    WAN_XXVIF_P2P_AE_SCI_HI_7_REG_OFFSET,
    0,
    0,
    72,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_P2P_AE_SCI_HI_7_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_P2P_AE_SCI_LO_8
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_P2P_AE_SCI_LO_8_FIELDS[] =
{
    &WAN_XXVIF_P2P_AE_SCI_LO_8_CFGP2PSCI_LO_8_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_P2P_AE_SCI_LO_8_REG = 
{
    "P2P_AE_SCI_LO_8",
#if RU_INCLUDE_DESC
    "XXVIF_P2P_AE_SCI_LO_8 Register",
    "Provides SCI lookup for 802.1ae, P2P downstream traffic.",
#endif
    WAN_XXVIF_P2P_AE_SCI_LO_8_REG_OFFSET,
    0,
    0,
    73,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_P2P_AE_SCI_LO_8_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_P2P_AE_SCI_HI_8
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_P2P_AE_SCI_HI_8_FIELDS[] =
{
    &WAN_XXVIF_P2P_AE_SCI_HI_8_CFGP2PSCI_HI_8_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_P2P_AE_SCI_HI_8_REG = 
{
    "P2P_AE_SCI_HI_8",
#if RU_INCLUDE_DESC
    "XXVIF_P2P_AE_SCI_HI_8 Register",
    "Provides SCI lookup for 802.1ae, P2P downstream traffic.",
#endif
    WAN_XXVIF_P2P_AE_SCI_HI_8_REG_OFFSET,
    0,
    0,
    74,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_P2P_AE_SCI_HI_8_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_P2P_AE_SCI_LO_9
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_P2P_AE_SCI_LO_9_FIELDS[] =
{
    &WAN_XXVIF_P2P_AE_SCI_LO_9_CFGP2PSCI_LO_9_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_P2P_AE_SCI_LO_9_REG = 
{
    "P2P_AE_SCI_LO_9",
#if RU_INCLUDE_DESC
    "XXVIF_P2P_AE_SCI_LO_9 Register",
    "Provides SCI lookup for 802.1ae, P2P downstream traffic.",
#endif
    WAN_XXVIF_P2P_AE_SCI_LO_9_REG_OFFSET,
    0,
    0,
    75,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_P2P_AE_SCI_LO_9_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_P2P_AE_SCI_HI_9
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_P2P_AE_SCI_HI_9_FIELDS[] =
{
    &WAN_XXVIF_P2P_AE_SCI_HI_9_CFGP2PSCI_HI_9_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_P2P_AE_SCI_HI_9_REG = 
{
    "P2P_AE_SCI_HI_9",
#if RU_INCLUDE_DESC
    "XXVIF_P2P_AE_SCI_HI_9 Register",
    "Provides SCI lookup for 802.1ae, P2P downstream traffic.",
#endif
    WAN_XXVIF_P2P_AE_SCI_HI_9_REG_OFFSET,
    0,
    0,
    76,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_P2P_AE_SCI_HI_9_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_P2P_AE_SCI_LO_10
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_P2P_AE_SCI_LO_10_FIELDS[] =
{
    &WAN_XXVIF_P2P_AE_SCI_LO_10_CFGP2PSCI_LO_10_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_P2P_AE_SCI_LO_10_REG = 
{
    "P2P_AE_SCI_LO_10",
#if RU_INCLUDE_DESC
    "XXVIF_P2P_AE_SCI_LO_10 Register",
    "Provides SCI lookup for 802.1ae, P2P downstream traffic.",
#endif
    WAN_XXVIF_P2P_AE_SCI_LO_10_REG_OFFSET,
    0,
    0,
    77,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_P2P_AE_SCI_LO_10_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_P2P_AE_SCI_HI_10
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_P2P_AE_SCI_HI_10_FIELDS[] =
{
    &WAN_XXVIF_P2P_AE_SCI_HI_10_CFGP2PSCI_HI_10_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_P2P_AE_SCI_HI_10_REG = 
{
    "P2P_AE_SCI_HI_10",
#if RU_INCLUDE_DESC
    "XXVIF_P2P_AE_SCI_HI_10 Register",
    "Provides SCI lookup for 802.1ae, P2P downstream traffic.",
#endif
    WAN_XXVIF_P2P_AE_SCI_HI_10_REG_OFFSET,
    0,
    0,
    78,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_P2P_AE_SCI_HI_10_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_P2P_AE_SCI_LO_11
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_P2P_AE_SCI_LO_11_FIELDS[] =
{
    &WAN_XXVIF_P2P_AE_SCI_LO_11_CFGP2PSCI_LO_11_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_P2P_AE_SCI_LO_11_REG = 
{
    "P2P_AE_SCI_LO_11",
#if RU_INCLUDE_DESC
    "XXVIF_P2P_AE_SCI_LO_11 Register",
    "Provides SCI lookup for 802.1ae, P2P downstream traffic.",
#endif
    WAN_XXVIF_P2P_AE_SCI_LO_11_REG_OFFSET,
    0,
    0,
    79,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_P2P_AE_SCI_LO_11_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_P2P_AE_SCI_HI_11
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_P2P_AE_SCI_HI_11_FIELDS[] =
{
    &WAN_XXVIF_P2P_AE_SCI_HI_11_CFGP2PSCI_HI_11_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_P2P_AE_SCI_HI_11_REG = 
{
    "P2P_AE_SCI_HI_11",
#if RU_INCLUDE_DESC
    "XXVIF_P2P_AE_SCI_HI_11 Register",
    "Provides SCI lookup for 802.1ae, P2P downstream traffic.",
#endif
    WAN_XXVIF_P2P_AE_SCI_HI_11_REG_OFFSET,
    0,
    0,
    80,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_P2P_AE_SCI_HI_11_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_P2P_AE_SCI_LO_12
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_P2P_AE_SCI_LO_12_FIELDS[] =
{
    &WAN_XXVIF_P2P_AE_SCI_LO_12_CFGP2PSCI_LO_12_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_P2P_AE_SCI_LO_12_REG = 
{
    "P2P_AE_SCI_LO_12",
#if RU_INCLUDE_DESC
    "XXVIF_P2P_AE_SCI_LO_12 Register",
    "Provides SCI lookup for 802.1ae, P2P downstream traffic.",
#endif
    WAN_XXVIF_P2P_AE_SCI_LO_12_REG_OFFSET,
    0,
    0,
    81,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_P2P_AE_SCI_LO_12_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_P2P_AE_SCI_HI_12
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_P2P_AE_SCI_HI_12_FIELDS[] =
{
    &WAN_XXVIF_P2P_AE_SCI_HI_12_CFGP2PSCI_HI_12_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_P2P_AE_SCI_HI_12_REG = 
{
    "P2P_AE_SCI_HI_12",
#if RU_INCLUDE_DESC
    "XXVIF_P2P_AE_SCI_HI_12 Register",
    "Provides SCI lookup for 802.1ae, P2P downstream traffic.",
#endif
    WAN_XXVIF_P2P_AE_SCI_HI_12_REG_OFFSET,
    0,
    0,
    82,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_P2P_AE_SCI_HI_12_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_P2P_AE_SCI_LO_13
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_P2P_AE_SCI_LO_13_FIELDS[] =
{
    &WAN_XXVIF_P2P_AE_SCI_LO_13_CFGP2PSCI_LO_13_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_P2P_AE_SCI_LO_13_REG = 
{
    "P2P_AE_SCI_LO_13",
#if RU_INCLUDE_DESC
    "XXVIF_P2P_AE_SCI_LO_13 Register",
    "Provides SCI lookup for 802.1ae, P2P downstream traffic.",
#endif
    WAN_XXVIF_P2P_AE_SCI_LO_13_REG_OFFSET,
    0,
    0,
    83,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_P2P_AE_SCI_LO_13_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_P2P_AE_SCI_HI_13
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_P2P_AE_SCI_HI_13_FIELDS[] =
{
    &WAN_XXVIF_P2P_AE_SCI_HI_13_CFGP2PSCI_HI_13_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_P2P_AE_SCI_HI_13_REG = 
{
    "P2P_AE_SCI_HI_13",
#if RU_INCLUDE_DESC
    "XXVIF_P2P_AE_SCI_HI_13 Register",
    "Provides SCI lookup for 802.1ae, P2P downstream traffic.",
#endif
    WAN_XXVIF_P2P_AE_SCI_HI_13_REG_OFFSET,
    0,
    0,
    84,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_P2P_AE_SCI_HI_13_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_P2P_AE_SCI_LO_14
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_P2P_AE_SCI_LO_14_FIELDS[] =
{
    &WAN_XXVIF_P2P_AE_SCI_LO_14_CFGP2PSCI_LO_14_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_P2P_AE_SCI_LO_14_REG = 
{
    "P2P_AE_SCI_LO_14",
#if RU_INCLUDE_DESC
    "XXVIF_P2P_AE_SCI_LO_14 Register",
    "Provides SCI lookup for 802.1ae, P2P downstream traffic.",
#endif
    WAN_XXVIF_P2P_AE_SCI_LO_14_REG_OFFSET,
    0,
    0,
    85,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_P2P_AE_SCI_LO_14_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_P2P_AE_SCI_HI_14
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_P2P_AE_SCI_HI_14_FIELDS[] =
{
    &WAN_XXVIF_P2P_AE_SCI_HI_14_CFGP2PSCI_HI_14_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_P2P_AE_SCI_HI_14_REG = 
{
    "P2P_AE_SCI_HI_14",
#if RU_INCLUDE_DESC
    "XXVIF_P2P_AE_SCI_HI_14 Register",
    "Provides SCI lookup for 802.1ae, P2P downstream traffic.",
#endif
    WAN_XXVIF_P2P_AE_SCI_HI_14_REG_OFFSET,
    0,
    0,
    86,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_P2P_AE_SCI_HI_14_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_P2P_AE_SCI_LO_15
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_P2P_AE_SCI_LO_15_FIELDS[] =
{
    &WAN_XXVIF_P2P_AE_SCI_LO_15_CFGP2PSCI_LO_15_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_P2P_AE_SCI_LO_15_REG = 
{
    "P2P_AE_SCI_LO_15",
#if RU_INCLUDE_DESC
    "XXVIF_P2P_AE_SCI_LO_15 Register",
    "Provides SCI lookup for 802.1ae, P2P downstream traffic.",
#endif
    WAN_XXVIF_P2P_AE_SCI_LO_15_REG_OFFSET,
    0,
    0,
    87,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_P2P_AE_SCI_LO_15_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_P2P_AE_SCI_HI_15
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_P2P_AE_SCI_HI_15_FIELDS[] =
{
    &WAN_XXVIF_P2P_AE_SCI_HI_15_CFGP2PSCI_HI_15_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_P2P_AE_SCI_HI_15_REG = 
{
    "P2P_AE_SCI_HI_15",
#if RU_INCLUDE_DESC
    "XXVIF_P2P_AE_SCI_HI_15 Register",
    "Provides SCI lookup for 802.1ae, P2P downstream traffic.",
#endif
    WAN_XXVIF_P2P_AE_SCI_HI_15_REG_OFFSET,
    0,
    0,
    88,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_P2P_AE_SCI_HI_15_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_SECRX_KEYNUM_1
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_SECRX_KEYNUM_1_FIELDS[] =
{
    &WAN_XXVIF_SECRX_KEYNUM_1_KEYSTATRX_HI_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_SECRX_KEYNUM_1_REG = 
{
    "SECRX_KEYNUM_1",
#if RU_INCLUDE_DESC
    "XXVIF_SECRX_KEYNUM_1 Register",
    "Provides addition per-LLID status of downstream security key for"
    "802.1ae P2P.",
#endif
    WAN_XXVIF_SECRX_KEYNUM_1_REG_OFFSET,
    0,
    0,
    89,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_SECRX_KEYNUM_1_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_UP_1588_TS_OFFSET_LO
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_UP_1588_TS_OFFSET_LO_FIELDS[] =
{
    &WAN_XXVIF_UP_1588_TS_OFFSET_LO_CFGUP1588TSOFFSET_LO_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_UP_1588_TS_OFFSET_LO_REG = 
{
    "UP_1588_TS_OFFSET_LO",
#if RU_INCLUDE_DESC
    "XXVIF_UP_1588_TS_OFFSET_LO Register",
    "Upstream 1588 timestamp offset, lowerr 32 bits.",
#endif
    WAN_XXVIF_UP_1588_TS_OFFSET_LO_REG_OFFSET,
    0,
    0,
    90,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_UP_1588_TS_OFFSET_LO_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_UP_1588_TS_OFFSET_HI
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_UP_1588_TS_OFFSET_HI_FIELDS[] =
{
    &WAN_XXVIF_UP_1588_TS_OFFSET_HI_RESERVED0_FIELD,
    &WAN_XXVIF_UP_1588_TS_OFFSET_HI_CFGCMHOFFSET_FIELD,
    &WAN_XXVIF_UP_1588_TS_OFFSET_HI_CFGUP1588TSOFFSET_HI_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_UP_1588_TS_OFFSET_HI_REG = 
{
    "UP_1588_TS_OFFSET_HI",
#if RU_INCLUDE_DESC
    "XXVIF_UP_1588_TS_OFFSET_HI Register",
    "Upstream 1588 timestamp offset, upper 16 bits.",
#endif
    WAN_XXVIF_UP_1588_TS_OFFSET_HI_REG_OFFSET,
    0,
    0,
    91,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    WAN_XXVIF_UP_1588_TS_OFFSET_HI_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_UP_1588_TWO_STEP_TS_CTL
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_UP_1588_TWO_STEP_TS_CTL_FIELDS[] =
{
    &WAN_XXVIF_UP_1588_TWO_STEP_TS_CTL_TWOSTEPFFRD_FIELD,
    &WAN_XXVIF_UP_1588_TWO_STEP_TS_CTL_RESERVED0_FIELD,
    &WAN_XXVIF_UP_1588_TWO_STEP_TS_CTL_TWOSTEPFFENTRIES_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_UP_1588_TWO_STEP_TS_CTL_REG = 
{
    "UP_1588_TWO_STEP_TS_CTL",
#if RU_INCLUDE_DESC
    "XXVIF_UP_1588_TWO_STEP_TS_CTL Register",
    "Provides control for the reading of 1588 upstream two step timestamp"
    "FIFO, 4 entries deep.",
#endif
    WAN_XXVIF_UP_1588_TWO_STEP_TS_CTL_REG_OFFSET,
    0,
    0,
    92,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    WAN_XXVIF_UP_1588_TWO_STEP_TS_CTL_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_UP_1588_TWO_STEP_TS_VALUE_LO
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_UP_1588_TWO_STEP_TS_VALUE_LO_FIELDS[] =
{
    &WAN_XXVIF_UP_1588_TWO_STEP_TS_VALUE_LO_TWOSTEPTIMESTAMP_LO_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_UP_1588_TWO_STEP_TS_VALUE_LO_REG = 
{
    "UP_1588_TWO_STEP_TS_VALUE_LO",
#if RU_INCLUDE_DESC
    "XXVIF_UP_1588_TWO_STEP_TS_VALUE_LO Register",
    "Lower 32-bits of 48-bits timestamp value, applicable for upstream two"
    "step timestamping.",
#endif
    WAN_XXVIF_UP_1588_TWO_STEP_TS_VALUE_LO_REG_OFFSET,
    0,
    0,
    93,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_UP_1588_TWO_STEP_TS_VALUE_LO_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_UP_1588_TWO_STEP_TS_VALUE_HI
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_UP_1588_TWO_STEP_TS_VALUE_HI_FIELDS[] =
{
    &WAN_XXVIF_UP_1588_TWO_STEP_TS_VALUE_HI_RESERVED0_FIELD,
    &WAN_XXVIF_UP_1588_TWO_STEP_TS_VALUE_HI_TWOSTEPTIMESTAMP_HI_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_UP_1588_TWO_STEP_TS_VALUE_HI_REG = 
{
    "UP_1588_TWO_STEP_TS_VALUE_HI",
#if RU_INCLUDE_DESC
    "XXVIF_UP_1588_TWO_STEP_TS_VALUE_HI Register",
    "Upper 16-bits of 48-bits timestamp value, applicable for downstream two"
    "step timestamping.",
#endif
    WAN_XXVIF_UP_1588_TWO_STEP_TS_VALUE_HI_REG_OFFSET,
    0,
    0,
    94,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    WAN_XXVIF_UP_1588_TWO_STEP_TS_VALUE_HI_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_TX_SP
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_TX_SP_FIELDS[] =
{
    &WAN_XXVIF_TX_SP_RESERVED0_FIELD,
    &WAN_XXVIF_TX_SP_CFGSPCNT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_TX_SP_REG = 
{
    "TX_SP",
#if RU_INCLUDE_DESC
    "XXVIF_TX_SP Register",
    "Specifies the amount of sync pattern in between SOB and 1st data.",
#endif
    WAN_XXVIF_TX_SP_REG_OFFSET,
    0,
    0,
    95,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    WAN_XXVIF_TX_SP_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_EXTRA_IPG
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_EXTRA_IPG_FIELDS[] =
{
    &WAN_XXVIF_EXTRA_IPG_RESERVED0_FIELD,
    &WAN_XXVIF_EXTRA_IPG_CFGEXTRAIPG_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_EXTRA_IPG_REG = 
{
    "EXTRA_IPG",
#if RU_INCLUDE_DESC
    "XXVIF_EXTRA_IPG Register",
    "Configures the insertion of extra IPG.",
#endif
    WAN_XXVIF_EXTRA_IPG_REG_OFFSET,
    0,
    0,
    96,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    WAN_XXVIF_EXTRA_IPG_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_MPCP_SYNC_THRESHOLD
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_MPCP_SYNC_THRESHOLD_FIELDS[] =
{
    &WAN_XXVIF_MPCP_SYNC_THRESHOLD_RESERVED0_FIELD,
    &WAN_XXVIF_MPCP_SYNC_THRESHOLD_CFGMPCPSYNCTHRESH_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_MPCP_SYNC_THRESHOLD_REG = 
{
    "MPCP_SYNC_THRESHOLD",
#if RU_INCLUDE_DESC
    "XXVIF_MPCP_SYNC_THRESHOLD Register",
    "Defines the maximum threshold that MPCP update still considered to be"
    "in sync.  Mainly utilized for zero-overhead encryption.",
#endif
    WAN_XXVIF_MPCP_SYNC_THRESHOLD_REG_OFFSET,
    0,
    0,
    97,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    WAN_XXVIF_MPCP_SYNC_THRESHOLD_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_SEC_SCI_LO
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_SEC_SCI_LO_FIELDS[] =
{
    &WAN_XXVIF_SEC_SCI_LO_CFG_SCI_LO_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_SEC_SCI_LO_REG = 
{
    "SEC_SCI_LO",
#if RU_INCLUDE_DESC
    "XXVIF_SEC_SCI_LO Register",
    "Defines global SCI value for security.",
#endif
    WAN_XXVIF_SEC_SCI_LO_REG_OFFSET,
    0,
    0,
    98,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_SEC_SCI_LO_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_SEC_SCI_HI
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_SEC_SCI_HI_FIELDS[] =
{
    &WAN_XXVIF_SEC_SCI_HI_RESERVED0_FIELD,
    &WAN_XXVIF_SEC_SCI_HI_CFG_SCI_HI_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_SEC_SCI_HI_REG = 
{
    "SEC_SCI_HI",
#if RU_INCLUDE_DESC
    "XXVIF_SEC_SCI_HI Register",
    "Defines global SCI value for security.",
#endif
    WAN_XXVIF_SEC_SCI_HI_REG_OFFSET,
    0,
    0,
    99,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    WAN_XXVIF_SEC_SCI_HI_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_ZERO_OVERHEAD_RANGE_OVERRIDE
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_ZERO_OVERHEAD_RANGE_OVERRIDE_FIELDS[] =
{
    &WAN_XXVIF_ZERO_OVERHEAD_RANGE_OVERRIDE_CFG_EN_ZOH_RNG_OVERRIDE_FIELD,
    &WAN_XXVIF_ZERO_OVERHEAD_RANGE_OVERRIDE_RESERVED0_FIELD,
    &WAN_XXVIF_ZERO_OVERHEAD_RANGE_OVERRIDE_CFG_ZOH_RNG_OVERRIDE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_ZERO_OVERHEAD_RANGE_OVERRIDE_REG = 
{
    "ZERO_OVERHEAD_RANGE_OVERRIDE",
#if RU_INCLUDE_DESC
    "XXVIF_ZERO_OVERHEAD_RANGE_OVERRIDE Register",
    "Defines the override range value for zero-overhead MPCP adjustment.",
#endif
    WAN_XXVIF_ZERO_OVERHEAD_RANGE_OVERRIDE_REG_OFFSET,
    0,
    0,
    100,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    WAN_XXVIF_ZERO_OVERHEAD_RANGE_OVERRIDE_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_DISCOVERY_RANGE
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_DISCOVERY_RANGE_FIELDS[] =
{
    &WAN_XXVIF_DISCOVERY_RANGE_RESERVED0_FIELD,
    &WAN_XXVIF_DISCOVERY_RANGE_ONU_RANGE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_DISCOVERY_RANGE_REG = 
{
    "DISCOVERY_RANGE",
#if RU_INCLUDE_DESC
    "XXVIF_DISCOVERY_RANGE Register",
    "Provides captured range info from downstream UNICAST GATE.  Value"
    "utilized for zero-overhead MPCP adjustment.",
#endif
    WAN_XXVIF_DISCOVERY_RANGE_REG_OFFSET,
    0,
    0,
    101,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    WAN_XXVIF_DISCOVERY_RANGE_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_VLAN_TYPE_1
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_VLAN_TYPE_1_FIELDS[] =
{
    &WAN_XXVIF_VLAN_TYPE_1_RESERVED0_FIELD,
    &WAN_XXVIF_VLAN_TYPE_1_CFGVLANTYPE_1_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_VLAN_TYPE_1_REG = 
{
    "VLAN_TYPE_1",
#if RU_INCLUDE_DESC
    "XXVIF_VLAN_TYPE_1 Register",
    "Provides a programmable VLAN type identifier for downstream P2P"
    "traffic.",
#endif
    WAN_XXVIF_VLAN_TYPE_1_REG_OFFSET,
    0,
    0,
    102,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    WAN_XXVIF_VLAN_TYPE_1_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_MANAGE_PKT_TYPE
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_MANAGE_PKT_TYPE_FIELDS[] =
{
    &WAN_XXVIF_MANAGE_PKT_TYPE_RESERVED0_FIELD,
    &WAN_XXVIF_MANAGE_PKT_TYPE_CFGTXMANAGETYPE_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_MANAGE_PKT_TYPE_REG = 
{
    "MANAGE_PKT_TYPE",
#if RU_INCLUDE_DESC
    "XXVIF_MANAGE_PKT_TYPE Register",
    "Define the management packet type.",
#endif
    WAN_XXVIF_MANAGE_PKT_TYPE_REG_OFFSET,
    0,
    0,
    103,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    WAN_XXVIF_MANAGE_PKT_TYPE_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_PLID
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_PLID_FIELDS[] =
{
    &WAN_XXVIF_PLID_RESERVED0_FIELD,
    &WAN_XXVIF_PLID_CFG_PLID_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_PLID_REG = 
{
    "PLID",
#if RU_INCLUDE_DESC
    "XXVIF_PLID Register",
    "Defines ONU's PLID.",
#endif
    WAN_XXVIF_PLID_REG_OFFSET,
    0,
    0,
    104,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    WAN_XXVIF_PLID_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_XPN_MOF_CNT
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_XPN_MOF_CNT_FIELDS[] =
{
    &WAN_XXVIF_XPN_MOF_CNT_RESERVED0_FIELD,
    &WAN_XXVIF_XPN_MOF_CNT_XPNMOFFRAMECNT_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_XPN_MOF_CNT_REG = 
{
    "XPN_MOF_CNT",
#if RU_INCLUDE_DESC
    "XXVIF_XPN_MOF_CNT Register",
    "Indicates middle of fragment (MOF) count.",
#endif
    WAN_XXVIF_XPN_MOF_CNT_REG_OFFSET,
    0,
    0,
    105,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    WAN_XXVIF_XPN_MOF_CNT_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_PORT_DATA_8
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_PORT_DATA_8_FIELDS[] =
{
    &WAN_XXVIF_PORT_DATA_8_PORTDATA8_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_PORT_DATA_8_REG = 
{
    "PORT_DATA_8",
#if RU_INCLUDE_DESC
    "XXVIF_PORT_DATA_8 Register",
    "Stores the pre-write data for writing; and the post-read data for"
    "reading.",
#endif
    WAN_XXVIF_PORT_DATA_8_REG_OFFSET,
    0,
    0,
    106,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_PORT_DATA_8_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_PORT_DATA_9
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_PORT_DATA_9_FIELDS[] =
{
    &WAN_XXVIF_PORT_DATA_9_PORTDATA9_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_PORT_DATA_9_REG = 
{
    "PORT_DATA_9",
#if RU_INCLUDE_DESC
    "XXVIF_PORT_DATA_9 Register",
    "Stores the pre-write data for writing; and the post-read data for"
    "reading.",
#endif
    WAN_XXVIF_PORT_DATA_9_REG_OFFSET,
    0,
    0,
    107,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_PORT_DATA_9_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_PORT_DATA_10
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_PORT_DATA_10_FIELDS[] =
{
    &WAN_XXVIF_PORT_DATA_10_PORTDATA10_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_PORT_DATA_10_REG = 
{
    "PORT_DATA_10",
#if RU_INCLUDE_DESC
    "XXVIF_PORT_DATA_10 Register",
    "Stores the pre-write data for writing; and the post-read data for"
    "reading.",
#endif
    WAN_XXVIF_PORT_DATA_10_REG_OFFSET,
    0,
    0,
    108,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_PORT_DATA_10_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_SEC_TX_SSCI
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_SEC_TX_SSCI_FIELDS[] =
{
    &WAN_XXVIF_SEC_TX_SSCI_CFG_MACSEC_XPN_TX_SSCI_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_SEC_TX_SSCI_REG = 
{
    "SEC_TX_SSCI",
#if RU_INCLUDE_DESC
    "XXVIF_SEC_TX_SSCI Register",
    "Upstream SSCI for 802.1ae extended packet numbering.",
#endif
    WAN_XXVIF_SEC_TX_SSCI_REG_OFFSET,
    0,
    0,
    109,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_SEC_TX_SSCI_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_SEC_TX_SALT_0
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_SEC_TX_SALT_0_FIELDS[] =
{
    &WAN_XXVIF_SEC_TX_SALT_0_CFG_MACSEC_XPN_TX_SALT_0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_SEC_TX_SALT_0_REG = 
{
    "SEC_TX_SALT_0",
#if RU_INCLUDE_DESC
    "XXVIF_SEC_TX_SALT_0 Register",
    "Upstream 96-bits SALT for 802.1ae extended packet numbering.",
#endif
    WAN_XXVIF_SEC_TX_SALT_0_REG_OFFSET,
    0,
    0,
    110,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_SEC_TX_SALT_0_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_SEC_TX_SALT_1
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_SEC_TX_SALT_1_FIELDS[] =
{
    &WAN_XXVIF_SEC_TX_SALT_1_CFG_MACSEC_XPN_TX_SALT_1_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_SEC_TX_SALT_1_REG = 
{
    "SEC_TX_SALT_1",
#if RU_INCLUDE_DESC
    "XXVIF_SEC_TX_SALT_1 Register",
    "Upstream 96-bits SALT for 802.1ae extended packet numbering.",
#endif
    WAN_XXVIF_SEC_TX_SALT_1_REG_OFFSET,
    0,
    0,
    111,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_SEC_TX_SALT_1_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_SEC_TX_SALT_2
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_SEC_TX_SALT_2_FIELDS[] =
{
    &WAN_XXVIF_SEC_TX_SALT_2_CFG_MACSEC_XPN_TX_SALT_2_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_SEC_TX_SALT_2_REG = 
{
    "SEC_TX_SALT_2",
#if RU_INCLUDE_DESC
    "XXVIF_SEC_TX_SALT_2 Register",
    "Upstream 96-bits SALT for 802.1ae extended packet numbering.",
#endif
    WAN_XXVIF_SEC_TX_SALT_2_REG_OFFSET,
    0,
    0,
    112,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_SEC_TX_SALT_2_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_SEC_RX_SSCI
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_SEC_RX_SSCI_FIELDS[] =
{
    &WAN_XXVIF_SEC_RX_SSCI_CFG_MACSEC_XPN_RX_SSCI_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_SEC_RX_SSCI_REG = 
{
    "SEC_RX_SSCI",
#if RU_INCLUDE_DESC
    "XXVIF_SEC_RX_SSCI Register",
    "Downstream SSCI for 802.1ae extended packet numbering.",
#endif
    WAN_XXVIF_SEC_RX_SSCI_REG_OFFSET,
    0,
    0,
    113,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_SEC_RX_SSCI_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_SEC_RX_SALT_0
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_SEC_RX_SALT_0_FIELDS[] =
{
    &WAN_XXVIF_SEC_RX_SALT_0_CFG_MACSEC_XPN_RX_SALT_0_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_SEC_RX_SALT_0_REG = 
{
    "SEC_RX_SALT_0",
#if RU_INCLUDE_DESC
    "XXVIF_SEC_RX_SALT_0 Register",
    "Downstream 96-bits SALT for 802.1ae extended packet numbering.",
#endif
    WAN_XXVIF_SEC_RX_SALT_0_REG_OFFSET,
    0,
    0,
    114,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_SEC_RX_SALT_0_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_SEC_RX_SALT_1
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_SEC_RX_SALT_1_FIELDS[] =
{
    &WAN_XXVIF_SEC_RX_SALT_1_CFG_MACSEC_XPN_RX_SALT_1_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_SEC_RX_SALT_1_REG = 
{
    "SEC_RX_SALT_1",
#if RU_INCLUDE_DESC
    "XXVIF_SEC_RX_SALT_1 Register",
    "Downstream 96-bits SALT for 802.1ae extended packet numbering.",
#endif
    WAN_XXVIF_SEC_RX_SALT_1_REG_OFFSET,
    0,
    0,
    115,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_SEC_RX_SALT_1_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_SEC_RX_SALT_2
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_SEC_RX_SALT_2_FIELDS[] =
{
    &WAN_XXVIF_SEC_RX_SALT_2_CFG_MACSEC_XPN_RX_SALT_2_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_SEC_RX_SALT_2_REG = 
{
    "SEC_RX_SALT_2",
#if RU_INCLUDE_DESC
    "XXVIF_SEC_RX_SALT_2 Register",
    "Downstream 96-bits SALT for 802.1ae extended packet numbering.",
#endif
    WAN_XXVIF_SEC_RX_SALT_2_REG_OFFSET,
    0,
    0,
    116,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_SEC_RX_SALT_2_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_P2P_AE_SCI_LO_16
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_P2P_AE_SCI_LO_16_FIELDS[] =
{
    &WAN_XXVIF_P2P_AE_SCI_LO_16_CFGP2PSCI_LO_16_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_P2P_AE_SCI_LO_16_REG = 
{
    "P2P_AE_SCI_LO_16",
#if RU_INCLUDE_DESC
    "XXVIF_P2P_AE_SCI_LO_16 Register",
    "Provides SCI lookup for 802.1ae, P2P downstream traffic.",
#endif
    WAN_XXVIF_P2P_AE_SCI_LO_16_REG_OFFSET,
    0,
    0,
    117,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_P2P_AE_SCI_LO_16_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_P2P_AE_SCI_HI_16
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_P2P_AE_SCI_HI_16_FIELDS[] =
{
    &WAN_XXVIF_P2P_AE_SCI_HI_16_CFGP2PSCI_HI_16_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_P2P_AE_SCI_HI_16_REG = 
{
    "P2P_AE_SCI_HI_16",
#if RU_INCLUDE_DESC
    "XXVIF_P2P_AE_SCI_HI_16 Register",
    "Provides SCI lookup for 802.1ae, P2P downstream traffic.",
#endif
    WAN_XXVIF_P2P_AE_SCI_HI_16_REG_OFFSET,
    0,
    0,
    118,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_P2P_AE_SCI_HI_16_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_P2P_AE_SCI_LO_17
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_P2P_AE_SCI_LO_17_FIELDS[] =
{
    &WAN_XXVIF_P2P_AE_SCI_LO_17_CFGP2PSCI_LO_17_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_P2P_AE_SCI_LO_17_REG = 
{
    "P2P_AE_SCI_LO_17",
#if RU_INCLUDE_DESC
    "XXVIF_P2P_AE_SCI_LO_17 Register",
    "Provides SCI lookup for 802.1ae, P2P downstream traffic.",
#endif
    WAN_XXVIF_P2P_AE_SCI_LO_17_REG_OFFSET,
    0,
    0,
    119,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_P2P_AE_SCI_LO_17_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_P2P_AE_SCI_HI_17
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_P2P_AE_SCI_HI_17_FIELDS[] =
{
    &WAN_XXVIF_P2P_AE_SCI_HI_17_CFGP2PSCI_HI_17_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_P2P_AE_SCI_HI_17_REG = 
{
    "P2P_AE_SCI_HI_17",
#if RU_INCLUDE_DESC
    "XXVIF_P2P_AE_SCI_HI_17 Register",
    "Provides SCI lookup for 802.1ae, P2P downstream traffic.",
#endif
    WAN_XXVIF_P2P_AE_SCI_HI_17_REG_OFFSET,
    0,
    0,
    120,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_P2P_AE_SCI_HI_17_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_P2P_AE_SCI_LO_18
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_P2P_AE_SCI_LO_18_FIELDS[] =
{
    &WAN_XXVIF_P2P_AE_SCI_LO_18_CFGP2PSCI_LO_18_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_P2P_AE_SCI_LO_18_REG = 
{
    "P2P_AE_SCI_LO_18",
#if RU_INCLUDE_DESC
    "XXVIF_P2P_AE_SCI_LO_18 Register",
    "Provides SCI lookup for 802.1ae, P2P downstream traffic.",
#endif
    WAN_XXVIF_P2P_AE_SCI_LO_18_REG_OFFSET,
    0,
    0,
    121,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_P2P_AE_SCI_LO_18_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_P2P_AE_SCI_HI_18
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_P2P_AE_SCI_HI_18_FIELDS[] =
{
    &WAN_XXVIF_P2P_AE_SCI_HI_18_CFGP2PSCI_HI_18_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_P2P_AE_SCI_HI_18_REG = 
{
    "P2P_AE_SCI_HI_18",
#if RU_INCLUDE_DESC
    "XXVIF_P2P_AE_SCI_HI_18 Register",
    "Provides SCI lookup for 802.1ae, P2P downstream traffic.",
#endif
    WAN_XXVIF_P2P_AE_SCI_HI_18_REG_OFFSET,
    0,
    0,
    122,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_P2P_AE_SCI_HI_18_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_P2P_AE_SCI_LO_19
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_P2P_AE_SCI_LO_19_FIELDS[] =
{
    &WAN_XXVIF_P2P_AE_SCI_LO_19_CFGP2PSCI_LO_19_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_P2P_AE_SCI_LO_19_REG = 
{
    "P2P_AE_SCI_LO_19",
#if RU_INCLUDE_DESC
    "XXVIF_P2P_AE_SCI_LO_19 Register",
    "Provides SCI lookup for 802.1ae, P2P downstream traffic.",
#endif
    WAN_XXVIF_P2P_AE_SCI_LO_19_REG_OFFSET,
    0,
    0,
    123,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_P2P_AE_SCI_LO_19_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_P2P_AE_SCI_HI_19
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_P2P_AE_SCI_HI_19_FIELDS[] =
{
    &WAN_XXVIF_P2P_AE_SCI_HI_19_CFGP2PSCI_HI_19_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_P2P_AE_SCI_HI_19_REG = 
{
    "P2P_AE_SCI_HI_19",
#if RU_INCLUDE_DESC
    "XXVIF_P2P_AE_SCI_HI_19 Register",
    "Provides SCI lookup for 802.1ae, P2P downstream traffic.",
#endif
    WAN_XXVIF_P2P_AE_SCI_HI_19_REG_OFFSET,
    0,
    0,
    124,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_P2P_AE_SCI_HI_19_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_P2P_AE_SCI_LO_20
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_P2P_AE_SCI_LO_20_FIELDS[] =
{
    &WAN_XXVIF_P2P_AE_SCI_LO_20_CFGP2PSCI_LO_20_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_P2P_AE_SCI_LO_20_REG = 
{
    "P2P_AE_SCI_LO_20",
#if RU_INCLUDE_DESC
    "XXVIF_P2P_AE_SCI_LO_20 Register",
    "Provides SCI lookup for 802.1ae, P2P downstream traffic.",
#endif
    WAN_XXVIF_P2P_AE_SCI_LO_20_REG_OFFSET,
    0,
    0,
    125,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_P2P_AE_SCI_LO_20_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_P2P_AE_SCI_HI_20
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_P2P_AE_SCI_HI_20_FIELDS[] =
{
    &WAN_XXVIF_P2P_AE_SCI_HI_20_CFGP2PSCI_HI_20_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_P2P_AE_SCI_HI_20_REG = 
{
    "P2P_AE_SCI_HI_20",
#if RU_INCLUDE_DESC
    "XXVIF_P2P_AE_SCI_HI_20 Register",
    "Provides SCI lookup for 802.1ae, P2P downstream traffic.",
#endif
    WAN_XXVIF_P2P_AE_SCI_HI_20_REG_OFFSET,
    0,
    0,
    126,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_P2P_AE_SCI_HI_20_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_P2P_AE_SCI_LO_21
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_P2P_AE_SCI_LO_21_FIELDS[] =
{
    &WAN_XXVIF_P2P_AE_SCI_LO_21_CFGP2PSCI_LO_21_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_P2P_AE_SCI_LO_21_REG = 
{
    "P2P_AE_SCI_LO_21",
#if RU_INCLUDE_DESC
    "XXVIF_P2P_AE_SCI_LO_21 Register",
    "Provides SCI lookup for 802.1ae, P2P downstream traffic.",
#endif
    WAN_XXVIF_P2P_AE_SCI_LO_21_REG_OFFSET,
    0,
    0,
    127,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_P2P_AE_SCI_LO_21_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_P2P_AE_SCI_HI_21
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_P2P_AE_SCI_HI_21_FIELDS[] =
{
    &WAN_XXVIF_P2P_AE_SCI_HI_21_CFGP2PSCI_HI_21_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_P2P_AE_SCI_HI_21_REG = 
{
    "P2P_AE_SCI_HI_21",
#if RU_INCLUDE_DESC
    "XXVIF_P2P_AE_SCI_HI_21 Register",
    "Provides SCI lookup for 802.1ae, P2P downstream traffic.",
#endif
    WAN_XXVIF_P2P_AE_SCI_HI_21_REG_OFFSET,
    0,
    0,
    128,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_P2P_AE_SCI_HI_21_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_P2P_AE_SCI_LO_22
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_P2P_AE_SCI_LO_22_FIELDS[] =
{
    &WAN_XXVIF_P2P_AE_SCI_LO_22_CFGP2PSCI_LO_22_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_P2P_AE_SCI_LO_22_REG = 
{
    "P2P_AE_SCI_LO_22",
#if RU_INCLUDE_DESC
    "XXVIF_P2P_AE_SCI_LO_22 Register",
    "Provides SCI lookup for 802.1ae, P2P downstream traffic.",
#endif
    WAN_XXVIF_P2P_AE_SCI_LO_22_REG_OFFSET,
    0,
    0,
    129,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_P2P_AE_SCI_LO_22_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_P2P_AE_SCI_HI_22
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_P2P_AE_SCI_HI_22_FIELDS[] =
{
    &WAN_XXVIF_P2P_AE_SCI_HI_22_CFGP2PSCI_HI_22_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_P2P_AE_SCI_HI_22_REG = 
{
    "P2P_AE_SCI_HI_22",
#if RU_INCLUDE_DESC
    "XXVIF_P2P_AE_SCI_HI_22 Register",
    "Provides SCI lookup for 802.1ae, P2P downstream traffic.",
#endif
    WAN_XXVIF_P2P_AE_SCI_HI_22_REG_OFFSET,
    0,
    0,
    130,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_P2P_AE_SCI_HI_22_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_P2P_AE_SCI_LO_23
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_P2P_AE_SCI_LO_23_FIELDS[] =
{
    &WAN_XXVIF_P2P_AE_SCI_LO_23_CFGP2PSCI_LO_23_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_P2P_AE_SCI_LO_23_REG = 
{
    "P2P_AE_SCI_LO_23",
#if RU_INCLUDE_DESC
    "XXVIF_P2P_AE_SCI_LO_23 Register",
    "Provides SCI lookup for 802.1ae, P2P downstream traffic.",
#endif
    WAN_XXVIF_P2P_AE_SCI_LO_23_REG_OFFSET,
    0,
    0,
    131,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_P2P_AE_SCI_LO_23_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_P2P_AE_SCI_HI_23
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_P2P_AE_SCI_HI_23_FIELDS[] =
{
    &WAN_XXVIF_P2P_AE_SCI_HI_23_CFGP2PSCI_HI_23_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_P2P_AE_SCI_HI_23_REG = 
{
    "P2P_AE_SCI_HI_23",
#if RU_INCLUDE_DESC
    "XXVIF_P2P_AE_SCI_HI_23 Register",
    "Provides SCI lookup for 802.1ae, P2P downstream traffic.",
#endif
    WAN_XXVIF_P2P_AE_SCI_HI_23_REG_OFFSET,
    0,
    0,
    132,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_P2P_AE_SCI_HI_23_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_P2P_AE_SCI_LO_24
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_P2P_AE_SCI_LO_24_FIELDS[] =
{
    &WAN_XXVIF_P2P_AE_SCI_LO_24_CFGP2PSCI_LO_24_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_P2P_AE_SCI_LO_24_REG = 
{
    "P2P_AE_SCI_LO_24",
#if RU_INCLUDE_DESC
    "XXVIF_P2P_AE_SCI_LO_24 Register",
    "Provides SCI lookup for 802.1ae, P2P downstream traffic.",
#endif
    WAN_XXVIF_P2P_AE_SCI_LO_24_REG_OFFSET,
    0,
    0,
    133,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_P2P_AE_SCI_LO_24_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_P2P_AE_SCI_HI_24
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_P2P_AE_SCI_HI_24_FIELDS[] =
{
    &WAN_XXVIF_P2P_AE_SCI_HI_24_CFGP2PSCI_HI_24_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_P2P_AE_SCI_HI_24_REG = 
{
    "P2P_AE_SCI_HI_24",
#if RU_INCLUDE_DESC
    "XXVIF_P2P_AE_SCI_HI_24 Register",
    "Provides SCI lookup for 802.1ae, P2P downstream traffic.",
#endif
    WAN_XXVIF_P2P_AE_SCI_HI_24_REG_OFFSET,
    0,
    0,
    134,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_P2P_AE_SCI_HI_24_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_P2P_AE_SCI_LO_25
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_P2P_AE_SCI_LO_25_FIELDS[] =
{
    &WAN_XXVIF_P2P_AE_SCI_LO_25_CFGP2PSCI_LO_25_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_P2P_AE_SCI_LO_25_REG = 
{
    "P2P_AE_SCI_LO_25",
#if RU_INCLUDE_DESC
    "XXVIF_P2P_AE_SCI_LO_25 Register",
    "Provides SCI lookup for 802.1ae, P2P downstream traffic.",
#endif
    WAN_XXVIF_P2P_AE_SCI_LO_25_REG_OFFSET,
    0,
    0,
    135,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_P2P_AE_SCI_LO_25_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_P2P_AE_SCI_HI_25
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_P2P_AE_SCI_HI_25_FIELDS[] =
{
    &WAN_XXVIF_P2P_AE_SCI_HI_25_CFGP2PSCI_HI_25_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_P2P_AE_SCI_HI_25_REG = 
{
    "P2P_AE_SCI_HI_25",
#if RU_INCLUDE_DESC
    "XXVIF_P2P_AE_SCI_HI_25 Register",
    "Provides SCI lookup for 802.1ae, P2P downstream traffic.",
#endif
    WAN_XXVIF_P2P_AE_SCI_HI_25_REG_OFFSET,
    0,
    0,
    136,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_P2P_AE_SCI_HI_25_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_P2P_AE_SCI_LO_26
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_P2P_AE_SCI_LO_26_FIELDS[] =
{
    &WAN_XXVIF_P2P_AE_SCI_LO_26_CFGP2PSCI_LO_26_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_P2P_AE_SCI_LO_26_REG = 
{
    "P2P_AE_SCI_LO_26",
#if RU_INCLUDE_DESC
    "XXVIF_P2P_AE_SCI_LO_26 Register",
    "Provides SCI lookup for 802.1ae, P2P downstream traffic.",
#endif
    WAN_XXVIF_P2P_AE_SCI_LO_26_REG_OFFSET,
    0,
    0,
    137,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_P2P_AE_SCI_LO_26_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_P2P_AE_SCI_HI_26
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_P2P_AE_SCI_HI_26_FIELDS[] =
{
    &WAN_XXVIF_P2P_AE_SCI_HI_26_CFGP2PSCI_HI_26_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_P2P_AE_SCI_HI_26_REG = 
{
    "P2P_AE_SCI_HI_26",
#if RU_INCLUDE_DESC
    "XXVIF_P2P_AE_SCI_HI_26 Register",
    "Provides SCI lookup for 802.1ae, P2P downstream traffic.",
#endif
    WAN_XXVIF_P2P_AE_SCI_HI_26_REG_OFFSET,
    0,
    0,
    138,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_P2P_AE_SCI_HI_26_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_P2P_AE_SCI_LO_27
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_P2P_AE_SCI_LO_27_FIELDS[] =
{
    &WAN_XXVIF_P2P_AE_SCI_LO_27_CFGP2PSCI_LO_27_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_P2P_AE_SCI_LO_27_REG = 
{
    "P2P_AE_SCI_LO_27",
#if RU_INCLUDE_DESC
    "XXVIF_P2P_AE_SCI_LO_27 Register",
    "Provides SCI lookup for 802.1ae, P2P downstream traffic.",
#endif
    WAN_XXVIF_P2P_AE_SCI_LO_27_REG_OFFSET,
    0,
    0,
    139,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_P2P_AE_SCI_LO_27_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_P2P_AE_SCI_HI_27
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_P2P_AE_SCI_HI_27_FIELDS[] =
{
    &WAN_XXVIF_P2P_AE_SCI_HI_27_CFGP2PSCI_HI_27_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_P2P_AE_SCI_HI_27_REG = 
{
    "P2P_AE_SCI_HI_27",
#if RU_INCLUDE_DESC
    "XXVIF_P2P_AE_SCI_HI_27 Register",
    "Provides SCI lookup for 802.1ae, P2P downstream traffic.",
#endif
    WAN_XXVIF_P2P_AE_SCI_HI_27_REG_OFFSET,
    0,
    0,
    140,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_P2P_AE_SCI_HI_27_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_P2P_AE_SCI_LO_28
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_P2P_AE_SCI_LO_28_FIELDS[] =
{
    &WAN_XXVIF_P2P_AE_SCI_LO_28_CFGP2PSCI_LO_28_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_P2P_AE_SCI_LO_28_REG = 
{
    "P2P_AE_SCI_LO_28",
#if RU_INCLUDE_DESC
    "XXVIF_P2P_AE_SCI_LO_28 Register",
    "Provides SCI lookup for 802.1ae, P2P downstream traffic.",
#endif
    WAN_XXVIF_P2P_AE_SCI_LO_28_REG_OFFSET,
    0,
    0,
    141,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_P2P_AE_SCI_LO_28_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_P2P_AE_SCI_HI_28
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_P2P_AE_SCI_HI_28_FIELDS[] =
{
    &WAN_XXVIF_P2P_AE_SCI_HI_28_CFGP2PSCI_HI_28_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_P2P_AE_SCI_HI_28_REG = 
{
    "P2P_AE_SCI_HI_28",
#if RU_INCLUDE_DESC
    "XXVIF_P2P_AE_SCI_HI_28 Register",
    "Provides SCI lookup for 802.1ae, P2P downstream traffic.",
#endif
    WAN_XXVIF_P2P_AE_SCI_HI_28_REG_OFFSET,
    0,
    0,
    142,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_P2P_AE_SCI_HI_28_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_P2P_AE_SCI_LO_29
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_P2P_AE_SCI_LO_29_FIELDS[] =
{
    &WAN_XXVIF_P2P_AE_SCI_LO_29_CFGP2PSCI_LO_29_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_P2P_AE_SCI_LO_29_REG = 
{
    "P2P_AE_SCI_LO_29",
#if RU_INCLUDE_DESC
    "XXVIF_P2P_AE_SCI_LO_29 Register",
    "Provides SCI lookup for 802.1ae, P2P downstream traffic.",
#endif
    WAN_XXVIF_P2P_AE_SCI_LO_29_REG_OFFSET,
    0,
    0,
    143,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_P2P_AE_SCI_LO_29_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_P2P_AE_SCI_HI_29
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_P2P_AE_SCI_HI_29_FIELDS[] =
{
    &WAN_XXVIF_P2P_AE_SCI_HI_29_CFGP2PSCI_HI_29_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_P2P_AE_SCI_HI_29_REG = 
{
    "P2P_AE_SCI_HI_29",
#if RU_INCLUDE_DESC
    "XXVIF_P2P_AE_SCI_HI_29 Register",
    "Provides SCI lookup for 802.1ae, P2P downstream traffic.",
#endif
    WAN_XXVIF_P2P_AE_SCI_HI_29_REG_OFFSET,
    0,
    0,
    144,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_P2P_AE_SCI_HI_29_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_P2P_AE_SCI_LO_30
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_P2P_AE_SCI_LO_30_FIELDS[] =
{
    &WAN_XXVIF_P2P_AE_SCI_LO_30_CFGP2PSCI_LO_30_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_P2P_AE_SCI_LO_30_REG = 
{
    "P2P_AE_SCI_LO_30",
#if RU_INCLUDE_DESC
    "XXVIF_P2P_AE_SCI_LO_30 Register",
    "Provides SCI lookup for 802.1ae, P2P downstream traffic.",
#endif
    WAN_XXVIF_P2P_AE_SCI_LO_30_REG_OFFSET,
    0,
    0,
    145,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_P2P_AE_SCI_LO_30_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_P2P_AE_SCI_HI_30
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_P2P_AE_SCI_HI_30_FIELDS[] =
{
    &WAN_XXVIF_P2P_AE_SCI_HI_30_CFGP2PSCI_HI_30_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_P2P_AE_SCI_HI_30_REG = 
{
    "P2P_AE_SCI_HI_30",
#if RU_INCLUDE_DESC
    "XXVIF_P2P_AE_SCI_HI_30 Register",
    "Provides SCI lookup for 802.1ae, P2P downstream traffic.",
#endif
    WAN_XXVIF_P2P_AE_SCI_HI_30_REG_OFFSET,
    0,
    0,
    146,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_P2P_AE_SCI_HI_30_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_P2P_AE_SCI_LO_31
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_P2P_AE_SCI_LO_31_FIELDS[] =
{
    &WAN_XXVIF_P2P_AE_SCI_LO_31_CFGP2PSCI_LO_31_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_P2P_AE_SCI_LO_31_REG = 
{
    "P2P_AE_SCI_LO_31",
#if RU_INCLUDE_DESC
    "XXVIF_P2P_AE_SCI_LO_31 Register",
    "Provides SCI lookup for 802.1ae, P2P downstream traffic.",
#endif
    WAN_XXVIF_P2P_AE_SCI_LO_31_REG_OFFSET,
    0,
    0,
    147,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_P2P_AE_SCI_LO_31_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Register: WAN_XXVIF_P2P_AE_SCI_HI_31
 ******************************************************************************/
#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *WAN_XXVIF_P2P_AE_SCI_HI_31_FIELDS[] =
{
    &WAN_XXVIF_P2P_AE_SCI_HI_31_CFGP2PSCI_HI_31_FIELD,
};

#endif /* RU_INCLUDE_FIELD_DB */

const ru_reg_rec WAN_XXVIF_P2P_AE_SCI_HI_31_REG = 
{
    "P2P_AE_SCI_HI_31",
#if RU_INCLUDE_DESC
    "XXVIF_P2P_AE_SCI_HI_31 Register",
    "Provides SCI lookup for 802.1ae, P2P downstream traffic.",
#endif
    WAN_XXVIF_P2P_AE_SCI_HI_31_REG_OFFSET,
    0,
    0,
    148,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    WAN_XXVIF_P2P_AE_SCI_HI_31_FIELDS,
#endif /* RU_INCLUDE_FIELD_DB */
    ru_reg_size_32
};

/******************************************************************************
 * Block: WAN_XXVIF
 ******************************************************************************/
static const ru_reg_rec *WAN_XXVIF_REGS[] =
{
    &WAN_XXVIF_CTL_REG,
    &WAN_XXVIF_INT_STATUS_REG,
    &WAN_XXVIF_INT_MASK_REG,
    &WAN_XXVIF_PORT_COMMAND_REG,
    &WAN_XXVIF_PORT_DATA_0_REG,
    &WAN_XXVIF_PORT_DATA_1_REG,
    &WAN_XXVIF_PORT_DATA_2_REG,
    &WAN_XXVIF_PORT_DATA_3_REG,
    &WAN_XXVIF_PORT_DATA_4_REG,
    &WAN_XXVIF_PORT_DATA_5_REG,
    &WAN_XXVIF_PORT_DATA_6_REG,
    &WAN_XXVIF_PORT_DATA_7_REG,
    &WAN_XXVIF_MACSEC_REG,
    &WAN_XXVIF_XPN_XMT_OFFSET_REG,
    &WAN_XXVIF_XPN_TIMESTAMP_OFFSET_REG,
    &WAN_XXVIF_TS_JITTER_THRESH_REG,
    &WAN_XXVIF_TS_UPDATE_REG,
    &WAN_XXVIF_DISCOVER_INFO_REG,
    &WAN_XXVIF_SECRX_KEYNUM_REG,
    &WAN_XXVIF_SECRX_ENCRYPT_REG,
    &WAN_XXVIF_PMC_FRAME_RX_CNT_REG,
    &WAN_XXVIF_PMC_BYTE_RX_CNT_REG,
    &WAN_XXVIF_PMC_CRC8_ERR_RX_CNT_REG,
    &WAN_XXVIF_XPN_DATA_FRM_CNT_REG,
    &WAN_XXVIF_XPN_DATA_BYTE_CNT_REG,
    &WAN_XXVIF_XPN_MPCP_FRM_CNT_REG,
    &WAN_XXVIF_XPN_OAM_FRM_CNT_REG,
    &WAN_XXVIF_XPN_OAM_BYTE_CNT_REG,
    &WAN_XXVIF_SEC_ABORT_FRM_CNT_REG,
    &WAN_XXVIF_LLID_REG,
    &WAN_XXVIF_TRANSPORT_TIME_REG,
    &WAN_XXVIF_MPCP_TIME_REG,
    &WAN_XXVIF_PMCTX_CTL_REG,
    &WAN_XXVIF_SEC_CTL_REG,
    &WAN_XXVIF_AE_PKTNUM_WINDOW_REG,
    &WAN_XXVIF_AE_PKTNUM_THRESH_REG,
    &WAN_XXVIF_SECTX_KEYNUM_REG,
    &WAN_XXVIF_SECTX_ENCRYPT_REG,
    &WAN_XXVIF_AE_PKTNUM_STAT_REG,
    &WAN_XXVIF_BURST_PRELAUNCH_OFFSET_REG,
    &WAN_XXVIF_VLAN_TYPE_REG,
    &WAN_XXVIF_P2P_AE_SCI_EN_REG,
    &WAN_XXVIF_P2P_AE_SCI_LO_0_REG,
    &WAN_XXVIF_P2P_AE_SCI_HI_0_REG,
    &WAN_XXVIF_P2P_AE_SCI_LO_1_REG,
    &WAN_XXVIF_P2P_AE_SCI_HI_1_REG,
    &WAN_XXVIF_P2P_AE_SCI_LO_2_REG,
    &WAN_XXVIF_P2P_AE_SCI_HI_2_REG,
    &WAN_XXVIF_P2P_AE_SCI_LO_3_REG,
    &WAN_XXVIF_P2P_AE_SCI_HI_3_REG,
    &WAN_XXVIF_P2P_AE_SCI_LO_4_REG,
    &WAN_XXVIF_P2P_AE_SCI_HI_4_REG,
    &WAN_XXVIF_P2P_AE_SCI_LO_5_REG,
    &WAN_XXVIF_P2P_AE_SCI_HI_5_REG,
    &WAN_XXVIF_P2P_AE_SCI_LO_6_REG,
    &WAN_XXVIF_P2P_AE_SCI_HI_6_REG,
    &WAN_XXVIF_P2P_AE_SCI_LO_7_REG,
    &WAN_XXVIF_P2P_AE_SCI_HI_7_REG,
    &WAN_XXVIF_P2P_AE_SCI_LO_8_REG,
    &WAN_XXVIF_P2P_AE_SCI_HI_8_REG,
    &WAN_XXVIF_P2P_AE_SCI_LO_9_REG,
    &WAN_XXVIF_P2P_AE_SCI_HI_9_REG,
    &WAN_XXVIF_P2P_AE_SCI_LO_10_REG,
    &WAN_XXVIF_P2P_AE_SCI_HI_10_REG,
    &WAN_XXVIF_P2P_AE_SCI_LO_11_REG,
    &WAN_XXVIF_P2P_AE_SCI_HI_11_REG,
    &WAN_XXVIF_P2P_AE_SCI_LO_12_REG,
    &WAN_XXVIF_P2P_AE_SCI_HI_12_REG,
    &WAN_XXVIF_P2P_AE_SCI_LO_13_REG,
    &WAN_XXVIF_P2P_AE_SCI_HI_13_REG,
    &WAN_XXVIF_P2P_AE_SCI_LO_14_REG,
    &WAN_XXVIF_P2P_AE_SCI_HI_14_REG,
    &WAN_XXVIF_P2P_AE_SCI_LO_15_REG,
    &WAN_XXVIF_P2P_AE_SCI_HI_15_REG,
    &WAN_XXVIF_SECRX_KEYNUM_1_REG,
    &WAN_XXVIF_UP_1588_TS_OFFSET_LO_REG,
    &WAN_XXVIF_UP_1588_TS_OFFSET_HI_REG,
    &WAN_XXVIF_UP_1588_TWO_STEP_TS_CTL_REG,
    &WAN_XXVIF_UP_1588_TWO_STEP_TS_VALUE_LO_REG,
    &WAN_XXVIF_UP_1588_TWO_STEP_TS_VALUE_HI_REG,
    &WAN_XXVIF_TX_SP_REG,
    &WAN_XXVIF_EXTRA_IPG_REG,
    &WAN_XXVIF_MPCP_SYNC_THRESHOLD_REG,
    &WAN_XXVIF_SEC_SCI_LO_REG,
    &WAN_XXVIF_SEC_SCI_HI_REG,
    &WAN_XXVIF_ZERO_OVERHEAD_RANGE_OVERRIDE_REG,
    &WAN_XXVIF_DISCOVERY_RANGE_REG,
    &WAN_XXVIF_VLAN_TYPE_1_REG,
    &WAN_XXVIF_MANAGE_PKT_TYPE_REG,
    &WAN_XXVIF_PLID_REG,
    &WAN_XXVIF_XPN_MOF_CNT_REG,
    &WAN_XXVIF_PORT_DATA_8_REG,
    &WAN_XXVIF_PORT_DATA_9_REG,
    &WAN_XXVIF_PORT_DATA_10_REG,
    &WAN_XXVIF_SEC_TX_SSCI_REG,
    &WAN_XXVIF_SEC_TX_SALT_0_REG,
    &WAN_XXVIF_SEC_TX_SALT_1_REG,
    &WAN_XXVIF_SEC_TX_SALT_2_REG,
    &WAN_XXVIF_SEC_RX_SSCI_REG,
    &WAN_XXVIF_SEC_RX_SALT_0_REG,
    &WAN_XXVIF_SEC_RX_SALT_1_REG,
    &WAN_XXVIF_SEC_RX_SALT_2_REG,
    &WAN_XXVIF_P2P_AE_SCI_LO_16_REG,
    &WAN_XXVIF_P2P_AE_SCI_HI_16_REG,
    &WAN_XXVIF_P2P_AE_SCI_LO_17_REG,
    &WAN_XXVIF_P2P_AE_SCI_HI_17_REG,
    &WAN_XXVIF_P2P_AE_SCI_LO_18_REG,
    &WAN_XXVIF_P2P_AE_SCI_HI_18_REG,
    &WAN_XXVIF_P2P_AE_SCI_LO_19_REG,
    &WAN_XXVIF_P2P_AE_SCI_HI_19_REG,
    &WAN_XXVIF_P2P_AE_SCI_LO_20_REG,
    &WAN_XXVIF_P2P_AE_SCI_HI_20_REG,
    &WAN_XXVIF_P2P_AE_SCI_LO_21_REG,
    &WAN_XXVIF_P2P_AE_SCI_HI_21_REG,
    &WAN_XXVIF_P2P_AE_SCI_LO_22_REG,
    &WAN_XXVIF_P2P_AE_SCI_HI_22_REG,
    &WAN_XXVIF_P2P_AE_SCI_LO_23_REG,
    &WAN_XXVIF_P2P_AE_SCI_HI_23_REG,
    &WAN_XXVIF_P2P_AE_SCI_LO_24_REG,
    &WAN_XXVIF_P2P_AE_SCI_HI_24_REG,
    &WAN_XXVIF_P2P_AE_SCI_LO_25_REG,
    &WAN_XXVIF_P2P_AE_SCI_HI_25_REG,
    &WAN_XXVIF_P2P_AE_SCI_LO_26_REG,
    &WAN_XXVIF_P2P_AE_SCI_HI_26_REG,
    &WAN_XXVIF_P2P_AE_SCI_LO_27_REG,
    &WAN_XXVIF_P2P_AE_SCI_HI_27_REG,
    &WAN_XXVIF_P2P_AE_SCI_LO_28_REG,
    &WAN_XXVIF_P2P_AE_SCI_HI_28_REG,
    &WAN_XXVIF_P2P_AE_SCI_LO_29_REG,
    &WAN_XXVIF_P2P_AE_SCI_HI_29_REG,
    &WAN_XXVIF_P2P_AE_SCI_LO_30_REG,
    &WAN_XXVIF_P2P_AE_SCI_HI_30_REG,
    &WAN_XXVIF_P2P_AE_SCI_LO_31_REG,
    &WAN_XXVIF_P2P_AE_SCI_HI_31_REG,
};

static unsigned long WAN_XXVIF_ADDRS[] =
{
    0x80222000,
};

const ru_block_rec WAN_XXVIF_BLOCK = 
{
    "WAN_XXVIF",
    WAN_XXVIF_ADDRS,
    1,
    134,
    WAN_XXVIF_REGS
};

/* End of file XXV_ONU_WAN_XXVIF.c */
