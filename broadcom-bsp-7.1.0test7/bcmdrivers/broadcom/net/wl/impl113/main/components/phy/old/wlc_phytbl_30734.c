/*
 * Radio 30734 table definition
 *
 * Copyright 2026 Broadcom
 *
 * This program is the proprietary software of Broadcom and/or
 * its licensors, and may only be used, duplicated, modified or distributed
 * pursuant to the terms and conditions of a separate, written license
 * agreement executed between you and Broadcom (an "Authorized License").
 * Except as set forth in an Authorized License, Broadcom grants no license
 * (express or implied), right to use, or waiver of any kind with respect to
 * the Software, and Broadcom expressly reserves all rights in and to the
 * Software and all intellectual property rights therein.  IF YOU HAVE NO
 * AUTHORIZED LICENSE, THEN YOU HAVE NO RIGHT TO USE THIS SOFTWARE IN ANY
 * WAY, AND SHOULD IMMEDIATELY NOTIFY BROADCOM AND DISCONTINUE ALL USE OF
 * THE SOFTWARE.
 *
 * Except as expressly set forth in the Authorized License,
 *
 * 1. This program, including its structure, sequence and organization,
 * constitutes the valuable trade secrets of Broadcom, and you shall use
 * all reasonable efforts to protect the confidentiality thereof, and to
 * use this information only in connection with your use of Broadcom
 * integrated circuit products.
 *
 * 2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED
 * "AS IS" AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES,
 * REPRESENTATIONS OR WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR
 * OTHERWISE, WITH RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY
 * DISCLAIMS ANY AND ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY,
 * NONINFRINGEMENT, FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES,
 * ACCURACY OR COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR
 * CORRESPONDENCE TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING
 * OUT OF USE OR PERFORMANCE OF THE SOFTWARE.
 *
 * 3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL
 * BROADCOM OR ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL,
 * SPECIAL, INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR
 * IN ANY WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
 * IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES; OR (ii)
 * ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE SOFTWARE ITSELF
 * OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS SHALL APPLY
 * NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY LIMITED REMEDY.
 *
 *
 * <<Broadcom-WL-IPTag/Proprietary:>>
 *
 */

#include <wlc_cfg.h>
#include <typedefs.h>
#include "wlc_phy_int.h"
#include "wlc_phytbl_30734.h"
#include "wlc_radioreg_30734.h"
#include "phy_ac_rxgcrs.h"

/* ============================================================ */
/* dumpregs / prefregs - auto-generated from 30734_rev1_regs.txt */
/* ============================================================ */

#if (defined(BCMDBG) && defined(DBG_PHY_IOV)) || defined(BCMDBG_PHYDUMP)
const radio_20xx_dumpregs_t dumpregs_30734_rev1[] = {
	{ RF0_30734_REV_ID(1)},
	{ RF0_30734_DEV_ID(1)},
	{ RF0_30734_DTX_CLK_OP_OVR(1)},
	{ RF0_30734_TSSI_TIA_0(1)},
	{ RF0_30734_WLPMU_RDBK_0(1)},
	{ RF0_30734_DPA2G_RDBK_0(1)},
	{ RF0_30734_TSSI_0(1)},
	{ RF0_30734_DPA2G_0(1)},
	{ RF0_30734_SPARE_0(1)},
	{ RF0_30734_SPARE_1(1)},
	{ RF0_30734_DPA2G_1(1)},
	{ RF0_30734_DPA2G_2(1)},
	{ RF0_30734_READOVERRIDES(1)},
	{ RF0_30734_TABLEDATA(1)},
	{ RF0_30734_TABLEERROR(1)},
	{ RF0_30734_TABLEINDEX(1)},
	{ RF0_30734_TABLENUMBER(1)},
	{ RF0_30734_TABLERDATA(1)},
	{ RF0_30734_LUT_ACCESS5(1)},
	{ RF0_30734_ENABLE_TESTMUX_OUTPUTS_1(1)},
	{ RF0_30734_LPF_GMULT_RC(1)},
	{ RF0_30734_BG_CLK_EN(1)},
	{ RF0_30734_DPA2G_3(1)},
	{ RF0_30734_DPA2G_4(1)},
	{ RF0_30734_RX2G_0(1)},
	{ RF0_30734_WLPMU_0(1)},
	{ RF0_30734_WLPMU_1(1)},
	{ RF0_30734_TIA_0(1)},
	{ RF0_30734_TIA_1(1)},
	{ RF0_30734_TIA_2(1)},
	{ RF0_30734_DPA2G_5(1)},
	{ RF0_30734_DPA2G_6(1)},
	{ RF0_30734_DPA2G_7(1)},
	{ RF0_30734_DPA2G_8(1)},
	{ RF0_30734_TIA_6(1)},
	{ RF0_30734_TIA_8(1)},
	{ RF0_30734_DPA2G_9(1)},
	{ RF0_30734_TIA_10(1)},
	{ RF0_30734_TIA_11(1)},
	{ RF0_30734_VCRO_0(1)},
	{ RF0_30734_VCRO_RDBK_0(1)},
	{ RF0_30734_IPA2G_0(1)},
	{ RF0_30734_DPA2G_10(1)},
	{ RF0_30734_VCRO_1(1)},
	{ RF0_30734_LOOPBACK_0(1)},
	{ RF0_30734_DPA2G_11(1)},
	{ RF0_30734_TIA_14(1)},
	{ RF0_30734_VCRO_2(1)},
	{ RF0_30734_DPA2G_12(1)},
	{ RF0_30734_DPA2G_13(1)},
	{ RF0_30734_RX2G_1(1)},
	{ RF0_30734_TIA_15(1)},
	{ RF0_30734_DPA2G_14(1)},
	{ RF0_30734_RX2G_2(1)},
	{ RF0_30734_DPA2G_15(1)},
	{ RF0_30734_DPA2G_16(1)},
	{ RF0_30734_RX2G_3(1)},
	{ RF0_30734_RX2G_4(1)},
	{ RF0_30734_RX2G_5(1)},
	{ RF0_30734_RX2G_6(1)},
	{ RF0_30734_TIA_18(1)},
	{ RF0_30734_TIA_19(1)},
	{ RF0_30734_DPA2G_17(1)},
	{ RF0_30734_DPA2G_18(1)},
	{ RF0_30734_DPA2G_19(1)},
	{ RF0_30734_IPA2G_1(1)},
	{ RF0_30734_DPA2G_20(1)},
	{ RF0_30734_RX2G_7(1)},
	{ RF0_30734_WLPMU_5(1)},
	{ RF0_30734_TSSI_1(1)},
	{ RF0_30734_LOOPBACK_2(1)},
	{ RF0_30734_VCRO_4(1)},
	{ RF0_30734_DPA2G_21(1)},
	{ RF0_30734_RX2G_8(1)},
	{ RF0_30734_TIA_22(1)},
	{ RF0_30734_WRSSI_0(1)},
	{ RF0_30734_MISC_4(1)},
	{ RF0_30734_IPA2G_3(1)},
	{ RF0_30734_DPA2G_OVR_0(1)},
	{ RF0_30734_IPA2G_4(1)},
	{ RF0_30734_IPA2G_OVR_0(1)},
	{ RF0_30734_RX2G_OVR_0(1)},
	{ RF0_30734_VCRO_OVR_0(1)},
	{ RF0_30734_TIA_OVR_0(1)},
	{ RF0_30734_DPA2G_22(1)},
	{ RF0_30734_WRSSI_RDBK_0(1)},
	{ RF0_30734_VCRO_RDBK_1(1)},
	{ RF0_30734_TSSI_2(1)},
	{ RF0_30734_TEMPSENSE_0(1)},
	{ RF0_30734_IPA2G_2(1)},
	{ RF0_30734_TIA_24(1)},
	{ RF0_30734_VCRO_6(1)},
	{ RF0_30734_RX2G_9(1)},
	{ RF0_30734_WLPMU_8(1)},
	{ RF0_30734_LOOPBACK_5(1)},
	{ RF0_30734_RX2G_10(1)},
	{ RF0_30734_DPA2G_23(1)},
	{ RF0_30734_VCRO_7(1)},
	{ RF0_30734_RX2G_11(1)},
	{ RF0_30734_TIA_25(1)},
	{ RF0_30734_TIA_OVR_1(1)},
	{ RF0_30734_ISO_EN_0(1)},
	{ RF0_30734_DPA2G_OVR_1(1)},
	{ RF0_30734_ADC_TSSI_MODE(1)},
	{ RF0_30734_TIA_TSSI_MODE(1)},
	{ RF0_30734_DPA2G_24(1)},
	{ RF0_30734_BG_0(1)},
	{ RF0_30734_OVR_DONT_USE_EVALUATED(1)},
	{ RF0_30734_BW_SEL(1)},
	{ RF0_30734_TX_BW(1)},
	{ RF0_30734_V2I_4(1)},
	{ RF0_30734_DPA2G_OVR_2(1)},
	{ RF0_30734_ATT_GAIN_STEP(1)},
	{ RF0_30734_BIAS_GAIN_STEP(1)},
	{ RF0_30734_FINE_GAIN_STEP(1)},
	{ RF0_30734_VCRO_BW_INDEX(1)},
	{ RF0_30734_DPA2G_25(1)},
	{ RF0_30734_VERNIER_SAT(1)},
	{ RF0_30734_RX2G_OVR_1(1)},
	{ RF0_30734_TSSI_TIA_1(1)},
	{ RF0_30734_TSSI_TIA_2(1)},
	{ RF0_30734_TSSI_TIA_3(1)},
	{ RF0_30734_TSSI_OVR_0(1)},
	{ RF0_30734_BG_OVR_0(1)},
	{ RF0_30734_WLPMU_OVR_0(1)},
	{ RF1_30734_REV_ID(1)},
	{ RF1_30734_DEV_ID(1)},
	{ RF1_30734_DTX_CLK_OP_OVR(1)},
	{ RF1_30734_TSSI_TIA_0(1)},
	{ RF1_30734_WLPMU_RDBK_0(1)},
	{ RF1_30734_DPA2G_RDBK_0(1)},
	{ RF1_30734_TSSI_0(1)},
	{ RF1_30734_DPA2G_0(1)},
	{ RF1_30734_SPARE_0(1)},
	{ RF1_30734_SPARE_1(1)},
	{ RF1_30734_DPA2G_1(1)},
	{ RF1_30734_DPA2G_2(1)},
	{ RF1_30734_READOVERRIDES(1)},
	{ RF1_30734_TABLEDATA(1)},
	{ RF1_30734_TABLEERROR(1)},
	{ RF1_30734_TABLEINDEX(1)},
	{ RF1_30734_TABLENUMBER(1)},
	{ RF1_30734_TABLERDATA(1)},
	{ RF1_30734_LUT_ACCESS5(1)},
	{ RF1_30734_ENABLE_TESTMUX_OUTPUTS_1(1)},
	{ RF1_30734_LPF_GMULT_RC(1)},
	{ RF1_30734_DPA2G_3(1)},
	{ RF1_30734_DPA2G_4(1)},
	{ RF1_30734_RX2G_0(1)},
	{ RF1_30734_WLPMU_0(1)},
	{ RF1_30734_WLPMU_1(1)},
	{ RF1_30734_TIA_0(1)},
	{ RF1_30734_TIA_1(1)},
	{ RF1_30734_TIA_2(1)},
	{ RF1_30734_DPA2G_5(1)},
	{ RF1_30734_DPA2G_6(1)},
	{ RF1_30734_DPA2G_7(1)},
	{ RF1_30734_DPA2G_8(1)},
	{ RF1_30734_TIA_6(1)},
	{ RF1_30734_TIA_8(1)},
	{ RF1_30734_DPA2G_9(1)},
	{ RF1_30734_TIA_10(1)},
	{ RF1_30734_TIA_11(1)},
	{ RF1_30734_VCRO_0(1)},
	{ RF1_30734_VCRO_RDBK_0(1)},
	{ RF1_30734_IPA2G_0(1)},
	{ RF1_30734_DPA2G_10(1)},
	{ RF1_30734_VCRO_1(1)},
	{ RF1_30734_LOOPBACK_0(1)},
	{ RF1_30734_DPA2G_11(1)},
	{ RF1_30734_TIA_14(1)},
	{ RF1_30734_VCRO_2(1)},
	{ RF1_30734_DPA2G_12(1)},
	{ RF1_30734_DPA2G_13(1)},
	{ RF1_30734_RX2G_1(1)},
	{ RF1_30734_TIA_15(1)},
	{ RF1_30734_DPA2G_14(1)},
	{ RF1_30734_RX2G_2(1)},
	{ RF1_30734_DPA2G_15(1)},
	{ RF1_30734_DPA2G_16(1)},
	{ RF1_30734_RX2G_3(1)},
	{ RF1_30734_RX2G_4(1)},
	{ RF1_30734_RX2G_5(1)},
	{ RF1_30734_RX2G_6(1)},
	{ RF1_30734_TIA_18(1)},
	{ RF1_30734_TIA_19(1)},
	{ RF1_30734_DPA2G_17(1)},
	{ RF1_30734_DPA2G_18(1)},
	{ RF1_30734_DPA2G_19(1)},
	{ RF1_30734_IPA2G_1(1)},
	{ RF1_30734_DPA2G_20(1)},
	{ RF1_30734_RX2G_7(1)},
	{ RF1_30734_WLPMU_5(1)},
	{ RF1_30734_TSSI_1(1)},
	{ RF1_30734_LOOPBACK_2(1)},
	{ RF1_30734_VCRO_4(1)},
	{ RF1_30734_DPA2G_21(1)},
	{ RF1_30734_RX2G_8(1)},
	{ RF1_30734_TIA_22(1)},
	{ RF1_30734_WRSSI_0(1)},
	{ RF1_30734_MISC_4(1)},
	{ RF1_30734_IPA2G_3(1)},
	{ RF1_30734_DPA2G_OVR_0(1)},
	{ RF1_30734_IPA2G_4(1)},
	{ RF1_30734_IPA2G_OVR_0(1)},
	{ RF1_30734_RX2G_OVR_0(1)},
	{ RF1_30734_VCRO_OVR_0(1)},
	{ RF1_30734_TIA_OVR_0(1)},
	{ RF1_30734_DPA2G_22(1)},
	{ RF1_30734_WRSSI_RDBK_0(1)},
	{ RF1_30734_VCRO_RDBK_1(1)},
	{ RF1_30734_TSSI_2(1)},
	{ RF1_30734_TEMPSENSE_0(1)},
	{ RF1_30734_IPA2G_2(1)},
	{ RF1_30734_TIA_24(1)},
	{ RF1_30734_VCRO_6(1)},
	{ RF1_30734_RX2G_9(1)},
	{ RF1_30734_WLPMU_8(1)},
	{ RF1_30734_LOOPBACK_5(1)},
	{ RF1_30734_RX2G_10(1)},
	{ RF1_30734_DPA2G_23(1)},
	{ RF1_30734_VCRO_7(1)},
	{ RF1_30734_RX2G_11(1)},
	{ RF1_30734_TIA_25(1)},
	{ RF1_30734_TIA_OVR_1(1)},
	{ RF1_30734_ISO_EN_0(1)},
	{ RF1_30734_DPA2G_OVR_1(1)},
	{ RF1_30734_ADC_TSSI_MODE(1)},
	{ RF1_30734_TIA_TSSI_MODE(1)},
	{ RF1_30734_DPA2G_24(1)},
	{ RF1_30734_BG_0(1)},
	{ RF1_30734_OVR_DONT_USE_EVALUATED(1)},
	{ RF1_30734_BW_SEL(1)},
	{ RF1_30734_TX_BW(1)},
	{ RF1_30734_V2I_4(1)},
	{ RF1_30734_DPA2G_OVR_2(1)},
	{ RF1_30734_ATT_GAIN_STEP(1)},
	{ RF1_30734_BIAS_GAIN_STEP(1)},
	{ RF1_30734_FINE_GAIN_STEP(1)},
	{ RF1_30734_VCRO_BW_INDEX(1)},
	{ RF1_30734_DPA2G_25(1)},
	{ RF1_30734_VERNIER_SAT(1)},
	{ RF1_30734_RX2G_OVR_1(1)},
	{ RF1_30734_TSSI_TIA_1(1)},
	{ RF1_30734_TSSI_TIA_2(1)},
	{ RF1_30734_TSSI_TIA_3(1)},
	{ RF1_30734_TSSI_OVR_0(1)},
	{ RF1_30734_BG_OVR_0(1)},
	{ RF1_30734_WLPMU_OVR_0(1)},
	{ RFP0_30734_REV_ID(1)},
	{ RFP0_30734_DEV_ID(1)},
	{ RFP0_30734_BG_OVR_1(1)},
	{ RFP0_30734_WLPMU_4(1)},
	{ RFP0_30734_PLL2G_RDBK_0(1)},
	{ RFP0_30734_MISC_RDBK_0(1)},
	{ RFP0_30734_AFEDIV_TSSI_MODE(1)},
	{ RFP0_30734_PLL2G_0(1)},
	{ RFP0_30734_PLL2G_1(1)},
	{ RFP0_30734_PLL2G_2(1)},
	{ RFP0_30734_PLL2G_3(1)},
	{ RFP0_30734_PLL2G_4(1)},
	{ RFP0_30734_READOVERRIDES(1)},
	{ RFP0_30734_TABLEDATA(1)},
	{ RFP0_30734_TABLEERROR(1)},
	{ RFP0_30734_TABLEINDEX(1)},
	{ RFP0_30734_TABLENUMBER(1)},
	{ RFP0_30734_TABLERDATA(1)},
	{ RFP0_30734_LUT_ACCESS5(1)},
	{ RFP0_30734_ENABLE_TESTMUX_OUTPUTS_1(1)},
	{ RFP0_30734_OVR_OTP_RCAL_SEL(1)},
	{ RFP0_30734_PLL2G_5(1)},
	{ RFP0_30734_PLL2G_6(1)},
	{ RFP0_30734_PLL2G_7(1)},
	{ RFP0_30734_PLL2G_8(1)},
	{ RFP0_30734_PLL2G_9(1)},
	{ RFP0_30734_PLL2G_10(1)},
	{ RFP0_30734_PLL2G_11(1)},
	{ RFP0_30734_PLL2G_12(1)},
	{ RFP0_30734_PLL2G_13(1)},
	{ RFP0_30734_PLL2G_14(1)},
	{ RFP0_30734_PLL2G_15(1)},
	{ RFP0_30734_PLL2G_16(1)},
	{ RFP0_30734_PLL2G_17(1)},
	{ RFP0_30734_PLL2G_18(1)},
	{ RFP0_30734_PLL2G_19(1)},
	{ RFP0_30734_PLL2G_20(1)},
	{ RFP0_30734_PLL2G_21(1)},
	{ RFP0_30734_PLL2G_22(1)},
	{ RFP0_30734_PLL2G_23(1)},
	{ RFP0_30734_PLL2G_24(1)},
	{ RFP0_30734_MISC_0(1)},
	{ RFP0_30734_MISC_1(1)},
	{ RFP0_30734_MISC_2(1)},
	{ RFP0_30734_PLL2G_25(1)},
	{ RFP0_30734_PLL2G_26(1)},
	{ RFP0_30734_PLL2G_27(1)},
	{ RFP0_30734_PLL2G_28(1)},
	{ RFP0_30734_PLL2G_29(1)},
	{ RFP0_30734_PLL2G_30(1)},
	{ RFP0_30734_PLL2G_31(1)},
	{ RFP0_30734_PLL2G_32(1)},
	{ RFP0_30734_WLPMU_OVR_1(1)},
	{ RFP0_30734_PLL2G_33(1)},
	{ RFP0_30734_PLL2G_34(1)},
	{ RFP0_30734_PLL2G_35(1)},
	{ RFP0_30734_PLL2G_36(1)},
	{ RFP0_30734_PLL2G_37(1)},
	{ RFP0_30734_PLL2G_38(1)},
	{ RFP0_30734_PLL2G_39(1)},
	{ RFP0_30734_PLL2G_40(1)},
	{ RFP0_30734_AFEDIV_0(1)},
	{ RFP0_30734_PLL2G_OVR_0(1)},
	{ RFP0_30734_PLL2G_OVR_1(1)},
	{ RFP0_30734_V2I_0(1)},
	{ RFP0_30734_PLL2G_41(1)},
	{ RFP0_30734_ISO_EN_1(1)},
	{ RFP0_30734_PLL2G_42(1)},
	{ RFP0_30734_V2I_1(1)},
	{ RFP0_30734_V2I_2(1)},
	{ RFP0_30734_WLPMU_RDBK_1(1)},
	{ RFP0_30734_PLL2G_43(1)},
	{ RFP0_30734_PLL2G_44(1)},
	{ RFP0_30734_PLL2G_45(1)},
	{ RFP0_30734_V2I_OVR_0(1)},
	{ RFP0_30734_WLPMU_7(1)},
	{ RFP0_30734_AFEDIV_2(1)},
	{ RFP0_30734_BG_4(1)},
	{ RFP0_30734_PLL2G_RDBK_1(1)},
	{ RFP0_30734_LOGEN2G_1(1)},
	{ RFP0_30734_XTAL_0(1)},
	{ RFP0_30734_AFEDIV_OVR_0(1)},
	{ RFP0_30734_PLL2G_RDBK_2(1)},
	{ RFP0_30734_WLPMU_RDBK_2(1)},
	{ RFP0_30734_AFEDIV_4(1)},
	{ RFP0_30734_LOGEN2G_2(1)},
	{ RFP0_30734_BG_7(1)},
	{ RFP0_30734_LOGEN2G_3(1)},
	{ RFP0_30734_MISC_7(1)},
	{ RFP0_30734_V2I_3(1)},
	{ RFP0_30734_WLPMU_10(1)},
	{ RFP0_30734_MASTER_1(1)},
	{ RFP0_30734_ATT_GAIN_STEP(1)},
	{ RFP0_30734_BIAS_GAIN_STEP(1)},
	{ RFP0_30734_FINE_GAIN_STEP(1)},
	{ RFP0_30734_VCRO_BW_INDEX(1)},
	{ RFP0_30734_MASTER_OVR_0(1)},
	{ RFP0_30734_LOGEN2G_OVR_0(1)},
	{ RFP0_30734_XTAL_1(1)},
	{ 0xFFFF,               }
};
#endif

/* ============================================================ */
/* prefregs - auto-generated from 30734_rev1_regs.txt           */
/* ============================================================ */

const radio_20xx_prefregs_t prefregs_30734_rev1[] = {
	{ RF0_30734_DTX_CLK_OP_OVR(1),         0x0},
	{ RF0_30734_DPA2G_2(1),        0x81},
	{ RF0_30734_VCRO_2(1),         0x0},
	{ RF0_30734_RX2G_2(1),        0x3f},
	{ RF0_30734_RX2G_3(1),       0xfc0},
	{ RF0_30734_RX2G_6(1),      0xc012},
	{ RF0_30734_IPA2G_1(1),      0x7f5a},
	{ RF0_30734_RX2G_7(1),      0x8283},
	{ RF0_30734_TIA_24(1),       0x1e4},
	{ RF0_30734_RX2G_10(1),         0x1},
	{ RF0_30734_ISO_EN_0(1),         0x0},
	{ RF1_30734_DTX_CLK_OP_OVR(1),         0x0},
	{ RF1_30734_DPA2G_2(1),        0x81},
	{ RF1_30734_VCRO_2(1),         0x0},
	{ RF1_30734_RX2G_2(1),        0x3f},
	{ RF1_30734_RX2G_3(1),       0xfc0},
	{ RF1_30734_RX2G_6(1),      0xc012},
	{ RF1_30734_IPA2G_1(1),      0x7f5a},
	{ RF1_30734_RX2G_7(1),      0x8283},
	{ RF1_30734_TIA_24(1),       0x1e4},
	{ RF1_30734_RX2G_10(1),         0x1},
	{ RF1_30734_ISO_EN_0(1),         0x0},
	{ RFP0_30734_PLL2G_17(1),       0x800},
	{ RFP0_30734_AFEDIV_2(1),       0xfff},
	{ RFP0_30734_XTAL_0(1),         0x7},
	{ RFP0_30734_WLPMU_10(1),        0x1c},
	{ 0xFFFF,                         0x0}
};

/* ============================================================ */
/* PLL tuning table - from 30734_rev1_tuning.tcl pll_tbl_2g     */
/* ============================================================ */

static CONST chan_info_radio30734_pll_t chan_pll_tune_30734_rev1_2g[] = {
	{1,  2412, {3859,  43691, 26214, 2412, 1286, 2148, 0, 256, 1, 16}},
	{2,  2417, {3867,  43691, 4369,  2417, 1289, 2084, 0, 256, 1, 16}},
	{3,  2422, {3875,  43691, 48059, 2422, 1291, 2012, 0, 256, 1, 16}},
	{4,  2427, {3883,  43691, 26214, 2427, 1294, 1952, 0, 256, 1, 16}},
	{5,  2432, {3891,  43691, 4369,  2432, 1297, 1864, 0, 256, 1, 16}},
	{6,  2437, {3899,  43691, 48059, 2437, 1299, 1780, 0, 256, 1, 16}},
	{7,  2442, {3907,  43691, 26214, 2442, 1302, 1720, 0, 256, 1, 16}},
	{8,  2447, {3907,  43691, 4369,  2447, 1305, 1632, 0, 256, 1, 16}},
	{9,  2452, {3923,  43691, 48059, 2452, 1307, 1572, 0, 256, 1, 16}},
	{10, 2457, {3931,  43691, 26214, 2457, 1310, 1484, 0, 256, 1, 16}},
	{11, 2462, {3939,  43691, 4369,  2462, 1313, 1400, 0, 256, 1, 16}},
	{12, 2467, {3947,  43691, 48059, 2467, 1315, 1336, 0, 256, 1, 16}},
	{13, 2472, {3955,  43691, 26214, 2472, 1318, 1260, 0, 256, 1, 16}},
	{14, 2484, {3974,  43691, 52428, 2484, 1324, 1088, 0, 256, 1, 16}},
};

/* ============================================================ */
/* AFE divider table - from 30734_rev1_tuning.tcl afediv_tbl_2g */
/* ============================================================ */

static CONST chan_afediv2G_t chan_afediv_30734_rev1_2g[] = {
	{1,  2412, 4, 2, 4, 4, 4, 4, 2, 4},
	{2,  2417, 4, 2, 4, 4, 4, 4, 2, 4},
	{3,  2422, 4, 2, 4, 4, 4, 4, 2, 4},
	{4,  2427, 4, 2, 4, 4, 4, 4, 2, 4},
	{5,  2432, 4, 2, 4, 4, 4, 4, 2, 4},
	{6,  2437, 4, 2, 4, 4, 4, 4, 2, 4},
	{7,  2442, 4, 2, 4, 4, 4, 4, 2, 4},
	{8,  2447, 4, 2, 4, 4, 4, 4, 2, 4},
	{9,  2452, 4, 2, 4, 4, 4, 4, 2, 4},
	{10, 2457, 4, 2, 4, 4, 4, 4, 2, 4},
	{11, 2462, 4, 2, 4, 4, 4, 4, 2, 4},
	{12, 2467, 4, 2, 4, 4, 4, 4, 2, 4},
	{13, 2472, 4, 2, 4, 4, 4, 4, 2, 4},
	{14, 2484, 4, 2, 4, 4, 4, 4, 2, 4},
};

/* ============================================================ */
/* Gain tables - TODO: obtain from RFDVT team for BCM6712       */
/* ============================================================ */

/* 2G LNA1 and Gm Gain dB table */
int8 BCMATTACHDATA(lna12_gain_tbl_2g_30734r0)[2][N_LNA12_GAINS] = {
	{ -9, -3, 3, 9, 9, 9, 9}, /* LNA1 Table */
	{ 0, 0, 0, 0}             /* Gm Table */
};

int8 BCMATTACHDATA(tia_gain_tbl_30734r0)[N_TIA_GAINS16] =
	{9, 12, 15, 18, 21, 24, 27, 30, 33, 36, 36, 36, 36, 36, 36, 36};

int8 BCMATTACHDATA(tia_gainbits_tbl_30734r0)[N_TIA_GAINS16] =
	{0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 9, 9, 9, 9, 9, 9};

int8 BCMATTACHDATA(tia_gain_tbl_30734r0_ilnatbl)[N_TIA_GAINS16] =
	{9, 12, 15, 18, 21, 24, 27, 30, 33, 36, 39, 42, 45, 48, 48, 48};

int8 BCMATTACHDATA(tia_gainbits_tbl_30734r0_ilnatbl)[N_TIA_GAINS16] =
	{0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 13, 13};

int8 BCMATTACHDATA(gainlimit_tbl_30734r0)[RXGAIN_CONF_ELEMENTS][N_TIA_GAINS16] = {
{0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},   /* LNA1 Table */
{0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},   /* Gm Table */
{0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},   /* TIA Table */
{0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},   /* LPF Table */
{0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
};

int8 BCMATTACHDATA(pktgainlimit_tbl_30734r0)[8] = {0, 0, 0, 0, 0, 0, 0, 0};

/* ============================================================ */
/* LUT data - auto-generated from 30734_rev1_lut.tcl            */
/* ============================================================ */

#define LUT_30734_LUT2RDIG_DTX2G_DUTY_CTRL_NMOS_INCLK_REV1_ADDR 0x1e
#define LUT_30734_LUT2RDIG_DTX2G_DUTY_CTRL_NMOS_INCLK_REV1_LEN 4
CONST uint16 lut_30734_lut2rdig_dtx2g_duty_ctrl_nmos_inclk_rev1[] = {
	0x0, 0x1f, 0x1f, 0x1f
};

#define LUT_30734_LUT2RDIG_DTX2G_DUTY_CTRL_NMOS_IPCLK_REV1_ADDR 0x1f
#define LUT_30734_LUT2RDIG_DTX2G_DUTY_CTRL_NMOS_IPCLK_REV1_LEN 4
CONST uint16 lut_30734_lut2rdig_dtx2g_duty_ctrl_nmos_ipclk_rev1[] = {
	0x0, 0x1f, 0x1f, 0x1f
};

#define LUT_30734_LUT2RDIG_DTX2G_DUTY_CTRL_NMOS_QNCLK_REV1_ADDR 0x20
#define LUT_30734_LUT2RDIG_DTX2G_DUTY_CTRL_NMOS_QNCLK_REV1_LEN 4
CONST uint16 lut_30734_lut2rdig_dtx2g_duty_ctrl_nmos_qnclk_rev1[] = {
	0x0, 0x1f, 0x1f, 0x1f
};

#define LUT_30734_LUT2RDIG_DTX2G_DUTY_CTRL_NMOS_QPCLK_REV1_ADDR 0x21
#define LUT_30734_LUT2RDIG_DTX2G_DUTY_CTRL_NMOS_QPCLK_REV1_LEN 4
CONST uint16 lut_30734_lut2rdig_dtx2g_duty_ctrl_nmos_qpclk_rev1[] = {
	0x0, 0x1f, 0x1f, 0x1f
};

#define LUT_30734_LUT2RDIG_DTX2G_DUTY_CTRL_PMOS_INCLK_REV1_ADDR 0x22
#define LUT_30734_LUT2RDIG_DTX2G_DUTY_CTRL_PMOS_INCLK_REV1_LEN 4
CONST uint16 lut_30734_lut2rdig_dtx2g_duty_ctrl_pmos_inclk_rev1[] = {
	0x1f, 0x0, 0x0, 0x0
};

#define LUT_30734_LUT2RDIG_DTX2G_DUTY_CTRL_PMOS_IPCLK_REV1_ADDR 0x23
#define LUT_30734_LUT2RDIG_DTX2G_DUTY_CTRL_PMOS_IPCLK_REV1_LEN 4
CONST uint16 lut_30734_lut2rdig_dtx2g_duty_ctrl_pmos_ipclk_rev1[] = {
	0x1f, 0x0, 0x0, 0x0
};

#define LUT_30734_LUT2RDIG_DTX2G_DUTY_CTRL_PMOS_QNCLK_REV1_ADDR 0x24
#define LUT_30734_LUT2RDIG_DTX2G_DUTY_CTRL_PMOS_QNCLK_REV1_LEN 4
CONST uint16 lut_30734_lut2rdig_dtx2g_duty_ctrl_pmos_qnclk_rev1[] = {
	0x1f, 0x0, 0x0, 0x0
};

#define LUT_30734_LUT2RDIG_DTX2G_DUTY_CTRL_PMOS_QPCLK_REV1_ADDR 0x25
#define LUT_30734_LUT2RDIG_DTX2G_DUTY_CTRL_PMOS_QPCLK_REV1_LEN 4
CONST uint16 lut_30734_lut2rdig_dtx2g_duty_ctrl_pmos_qpclk_rev1[] = {
	0x1f, 0x0, 0x0, 0x0
};

#define LUT_30734_LUT2RDIG_RX2G_ADC_DIG_ADC_SCALE_REV1_ADDR 0x2b
#define LUT_30734_LUT2RDIG_RX2G_ADC_DIG_ADC_SCALE_REV1_LEN 32
CONST uint16 lut_30734_lut2rdig_rx2g_adc_dig_adc_scale_rev1[] = {
	0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
	0x24, 0x24, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
	0x0, 0x0, 0x2b, 0x23
};

#define LUT_30734_LUT2RDIG_RX2G_GM_IDAC_N_REV1_ADDR 0x31
#define LUT_30734_LUT2RDIG_RX2G_GM_IDAC_N_REV1_LEN 40
CONST uint16 lut_30734_lut2rdig_rx2g_gm_idac_n_rev1[] = {
	0x0, 0x0, 0x0, 0x0, 0x3f, 0x3f, 0x3f, 0x3f, 0x0, 0x0, 0x0, 0x0, 0x3f,
	0x3f, 0x3f, 0x3f, 0x0, 0x0, 0x0, 0x0, 0x3f, 0x3f, 0x3f, 0x3f, 0x0, 0x0,
	0x0, 0x0, 0x3f, 0x3f, 0x3f, 0x3f, 0x0, 0x0, 0x0, 0x0, 0x3f, 0x3f, 0x3f,
	0x3f
};

CONST lut_30734_generic_t lut_30734_generic_rev1
	[LUT_30734_LUT2RDIG_GENERIC_REV1_NUM_TBLS] = {
	{LUT_30734_LUT2RDIG_DTX2G_DUTY_CTRL_NMOS_INCLK_REV1_ADDR,
		LUT_30734_LUT2RDIG_DTX2G_DUTY_CTRL_NMOS_INCLK_REV1_LEN,
		lut_30734_lut2rdig_dtx2g_duty_ctrl_nmos_inclk_rev1,
		LUT_30734_ALL_CORES},
	{LUT_30734_LUT2RDIG_DTX2G_DUTY_CTRL_NMOS_IPCLK_REV1_ADDR,
		LUT_30734_LUT2RDIG_DTX2G_DUTY_CTRL_NMOS_IPCLK_REV1_LEN,
		lut_30734_lut2rdig_dtx2g_duty_ctrl_nmos_ipclk_rev1,
		LUT_30734_ALL_CORES},
	{LUT_30734_LUT2RDIG_DTX2G_DUTY_CTRL_NMOS_QNCLK_REV1_ADDR,
		LUT_30734_LUT2RDIG_DTX2G_DUTY_CTRL_NMOS_QNCLK_REV1_LEN,
		lut_30734_lut2rdig_dtx2g_duty_ctrl_nmos_qnclk_rev1,
		LUT_30734_ALL_CORES},
	{LUT_30734_LUT2RDIG_DTX2G_DUTY_CTRL_NMOS_QPCLK_REV1_ADDR,
		LUT_30734_LUT2RDIG_DTX2G_DUTY_CTRL_NMOS_QPCLK_REV1_LEN,
		lut_30734_lut2rdig_dtx2g_duty_ctrl_nmos_qpclk_rev1,
		LUT_30734_ALL_CORES},
	{LUT_30734_LUT2RDIG_DTX2G_DUTY_CTRL_PMOS_INCLK_REV1_ADDR,
		LUT_30734_LUT2RDIG_DTX2G_DUTY_CTRL_PMOS_INCLK_REV1_LEN,
		lut_30734_lut2rdig_dtx2g_duty_ctrl_pmos_inclk_rev1,
		LUT_30734_ALL_CORES},
	{LUT_30734_LUT2RDIG_DTX2G_DUTY_CTRL_PMOS_IPCLK_REV1_ADDR,
		LUT_30734_LUT2RDIG_DTX2G_DUTY_CTRL_PMOS_IPCLK_REV1_LEN,
		lut_30734_lut2rdig_dtx2g_duty_ctrl_pmos_ipclk_rev1,
		LUT_30734_ALL_CORES},
	{LUT_30734_LUT2RDIG_DTX2G_DUTY_CTRL_PMOS_QNCLK_REV1_ADDR,
		LUT_30734_LUT2RDIG_DTX2G_DUTY_CTRL_PMOS_QNCLK_REV1_LEN,
		lut_30734_lut2rdig_dtx2g_duty_ctrl_pmos_qnclk_rev1,
		LUT_30734_ALL_CORES},
	{LUT_30734_LUT2RDIG_DTX2G_DUTY_CTRL_PMOS_QPCLK_REV1_ADDR,
		LUT_30734_LUT2RDIG_DTX2G_DUTY_CTRL_PMOS_QPCLK_REV1_LEN,
		lut_30734_lut2rdig_dtx2g_duty_ctrl_pmos_qpclk_rev1,
		LUT_30734_ALL_CORES},
	{LUT_30734_LUT2RDIG_RX2G_ADC_DIG_ADC_SCALE_REV1_ADDR,
		LUT_30734_LUT2RDIG_RX2G_ADC_DIG_ADC_SCALE_REV1_LEN,
		lut_30734_lut2rdig_rx2g_adc_dig_adc_scale_rev1,
		LUT_30734_ALL_CORES},
	{LUT_30734_LUT2RDIG_RX2G_GM_IDAC_N_REV1_ADDR,
		LUT_30734_LUT2RDIG_RX2G_GM_IDAC_N_REV1_LEN,
		lut_30734_lut2rdig_rx2g_gm_idac_n_rev1,
		LUT_30734_ALL_CORES}
};

/* ============================================================ */
/* Accessor functions                                           */
/* ============================================================ */

uint32
phy_get_chan_afediv_tbl_30734(phy_info_t *pi, const chan_afediv2G_t **chan_afediv_tbl)
{
	*chan_afediv_tbl = chan_afediv_30734_rev1_2g;
	return ARRAYSIZE(chan_afediv_30734_rev1_2g);
}

uint32
phy_get_chan_pll_tune_tbl_30734(phy_info_t *pi,
	const chan_info_radio30734_pll_t **chan_pll_tbl)
{
	*chan_pll_tbl = chan_pll_tune_30734_rev1_2g;
	return ARRAYSIZE(chan_pll_tune_30734_rev1_2g);
}
