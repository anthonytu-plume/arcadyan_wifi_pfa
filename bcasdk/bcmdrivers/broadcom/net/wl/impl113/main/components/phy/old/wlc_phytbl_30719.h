/*
 * Radio 30719 table definition header file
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

#ifndef _WLC_PHYTBL_30719_H_
#define _WLC_PHYTBL_30719_H_

#include <wlc_cfg.h>
#include <typedefs.h>

#include "wlc_phy_int.h"
#include "phy_ac_rxgcrs.h"

/* PLL tuning structure for main PLL (30719_rev6_pll_tbl_5g) */
typedef struct _chan_info_radio30719_pll_tune {
	uint16 RFP0_lo5g_0_LOGEN5g_VCOCAL_XtalCount16;
	uint16 RFP0_logen5g_0_logen5g_vcocal_targetcount20_lsb;
	uint16 RFP0_logen5g_11_LOGEN5g_VCOCAL_InitCap;
	uint8 RFP0_logen5g_11_LOGEN5g_VCO_KVCO_ctrl;
	uint8 RFP0_logen5g_12_LOGEN5g_PLL_LPF1_Rctrl;
	uint16 RFP0_logen5g_13_LOGEN5g_VCOCAL_Slope;
	uint8 RFP0_logen5g_15_LOGEN5g_PLL_lo_mode;
	uint8 RFP0_logen5g_16_LOGEN5g_VCO_cap_tail_ctrl;
	uint8 RFP0_logen5g_19_logen5g_vcocal_targetcount20_msb;
	uint8 RFP0_logen5g_22_LOGEN5g_VCO_Nbias_ctrl;
	uint16 RFP0_logen5g_3_LOGEN5g_VCOCAL_DelayEndLong;
	uint16 RFP0_logen5g_4_LOGEN5g_VCOCAL_DelayEndShort;
	uint16 RFP0_logen5g_5_LOGEN5g_VCOCAL_DelayStartCold;
	uint16 RFP0_logen5g_6_LOGEN5g_VCOCAL_DelayStartWarm;
	uint16 RFP0_logen5g_7_LOGEN5g_VCOCAL_PauseCnt;
	uint16 RFP0_pll5g_18_pll_5g_dsm_wild_base_msb;
	uint16 RFP0_pll5g_19_PLL_5g_VCOCAL_InitCap;
	uint8 RFP0_pll5g_19_pll_5g_vcocal_targetcount_msb;
	uint16 RFP0_pll5g_2_pll_5g_dsm_wild_base_lsb;
	uint16 RFP0_pll5g_21_PLL_5g_VCOCAL_Slope;
	uint8 RFP0_pll5g_28_PLL_5g_VCOCAL_Overlap;
	uint16 RFP0_pll5g_3_pll_5g_vcocal_targetcount_lsb;
	uint8 RFP0_pll5g_30_PLL_5g_ctr_cap_tail;
	uint16 RFP0_pll5g_4_PLL_5g_VCOCAL_XtalCount;
} chan_info_radio30719_pll_tune_t;

/* DFS PLL tuning structure (30719_rev6_dfspll_tbl_5g) */
typedef struct _chan_info_radio30719_dfspll_tune {
	uint16 RFP1_dfspll_0_DFS_PLL_VCOCAL_DelayEndLong;
	uint16 RFP1_dfspll_1_DFS_PLL_VCOCAL_DelayEndShort;
	uint16 RFP1_dfspll_12_PLL_DSM_wild_base_lsb;
	uint16 RFP1_dfspll_16_PLL_DSM_wild_base_msb;
	uint16 RFP1_dfspll_17_DFS_PLL_VCOCAL_InitCap;
	uint16 RFP1_dfspll_19_DFS_PLL_VCOCAL_Slope;
	uint8 RFP1_dfspll_28_DFS_PLL_cap_tail_ctrl;
	uint8 RFP1_dfspll_30_DFS_PLL_KVCO_ctrl;
	uint8 RFP1_dfspll_32_DFS_PLL_VCOCAL_TargetCount20_msb;
	uint16 RFP1_dfspll_6_DFS_PLL_VCOCAL_TargetCount20_lsb;
	uint16 RFP1_dfspll_7_DFS_PLL_VCOCAL_XtalCount16;
} chan_info_radio30719_dfspll_tune_t;

/* Combined PLL tuning table entry
 * channel=0 indicates DFS-only PLL frequency
 */
typedef struct _chan_info_radio30719_pll {
	uint16 channel;
	uint16 freq;
	chan_info_radio30719_pll_tune_t pll_tune;
	chan_info_radio30719_dfspll_tune_t dfspll_tune;
} chan_info_radio30719_pll_t;

uint32 phy_get_chan_afediv_tbl_30719(phy_info_t *pi,
	const chan_afediv5G_t **chan_afediv_tbl);

uint32 phy_get_chan_pll_tune_tbl_30719(phy_info_t *pi,
	const chan_info_radio30719_pll_t **chan_pll_tbl);

#if (defined(BCMDBG) && defined(DBG_PHY_IOV)) || defined(BCMDBG_PHYDUMP)
extern const radio_20xx_dumpregs_t dumpregs_30719_rev0[];
extern const radio_20xx_dumpregs_t dumpregs_30719_rev8[];
#endif

/* Radio referred values tables */
extern const radio_20xx_prefregs_t prefregs_30719_rev0[];
extern const radio_20xx_prefregs_t prefregs_30719_rev7[];
extern const radio_20xx_prefregs_t prefregs_30719_rev8[];

extern int8 BCMATTACHDATA(lna12_gain_tbl_5g_30719r0)[2][N_LNA12_GAINS];
extern int8 BCMATTACHDATA(lna12_gain_tbl_6g_30719r0)[2][N_LNA12_GAINS];

extern int8 BCMATTACHDATA(gainlimit_tbl_30719r0)[RXGAIN_CONF_ELEMENTS][N_TIA_GAINS16];
extern int8 BCMATTACHDATA(tia_gain_tbl_30719r0)[N_TIA_GAINS16];
extern int8 BCMATTACHDATA(tia_gainbits_tbl_30719r0)[N_TIA_GAINS16];
extern int8 BCMATTACHDATA(pktgainlimit_tbl_30719r0)[8];

#define LUT_30719_CORE0_ONLY 0
#define LUT_30719_CORE1_ONLY 1
#define LUT_30719_CORE2_ONLY 2
#define LUT_30719_CORE3_ONLY 3
#define LUT_30719_ALL_CORES 4

typedef struct _lut_30719_generic {
	uint8 LUT_ADDR;
	uint8 LUT_LEN;
	CONST uint16 *LUT_VAL;
	uint8 LUT_TYPE;
} lut_30719_generic_t;

#define LUT_30719_LUT2RDIG_GENERIC_REV6_NUM_TBLS 41
extern CONST lut_30719_generic_t lut_30719_generic_rev6
	[LUT_30719_LUT2RDIG_GENERIC_REV6_NUM_TBLS];
#ifdef PHY_MDPD
extern CONST lut_30719_generic_t lut_30719_generic_rev6_mdpd
	[LUT_30719_LUT2RDIG_GENERIC_REV6_NUM_TBLS];
#endif /* PHY_MDPD */

#define LUT_30719_LUT2RDIG_GENERIC_REV8_NUM_TBLS 30
extern CONST lut_30719_generic_t lut_30719_generic_rev8
	[LUT_30719_LUT2RDIG_GENERIC_REV8_NUM_TBLS];
#endif	/* _WLC_PHYTBL_30719_H_ */
