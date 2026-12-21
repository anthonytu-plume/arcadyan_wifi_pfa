/*
 * Radio 30730 table definition header file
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

#ifndef _WLC_PHYTBL_30730_H_
#define _WLC_PHYTBL_30730_H_

#include <wlc_cfg.h>
#include <typedefs.h>

#include "wlc_phy_int.h"
#include "phy_ac_rxgcrs.h"

/* 30730 PLL tuning structure for 2G band (single PLL, no DFS)
 * Updated from 30730_rev6_tuning.tcl - reduced from 14 to 10 fields
 */
typedef struct _chan_info_radio30730_pll_tune {
	uint16 AUX_PLL_VCO_VCOCAL_TargetCount20_lsb;
	uint16 AUX_PLL_VCO_VCOCAL_TargetCountAdjust_lsb;
	uint16 pll_2g_dsm_wild_base_lsb;
	uint16 AUX_PLL_VCO_VCOCAL_LoFreq;
	uint16 pll_2g_dsm_wild_base_msb;
	uint16 AUX_PLL_VCO_VCOCAL_InitCap;
	uint8 AUX_PLL_VCO_VCOCAL_TargetCount20_msb;
	uint16 AUX_PLL_VCO_VCOCAL_Slope6;
	uint8 AUX_PLL_VCO_VCOCAL_TargetCountAdjust_msb;
	uint16 AUX_PLL_VCO_VCOCAL_XtalCount16;
} chan_info_radio30730_pll_tune_t;

typedef struct _chan_info_radio30730_pll {
	uint16 channel;
	uint16 freq;
	chan_info_radio30730_pll_tune_t pll_tune;
} chan_info_radio30730_pll_t;

uint32 phy_get_chan_afediv_tbl_30730(phy_info_t *pi, const chan_afediv2G_t **chan_afediv_tbl);

extern uint32 phy_get_chan_pll_tune_tbl_30730(phy_info_t *pi,
	const chan_info_radio30730_pll_t **chan_pll_tbl);

#if (defined(BCMDBG) && defined(DBG_PHY_IOV)) || defined(BCMDBG_PHYDUMP)
extern const radio_20xx_dumpregs_t dumpregs_30730_rev0[];
extern const radio_20xx_dumpregs_t dumpregs_30730_rev8[];
#endif

/* Radio referred values tables */
extern const radio_20xx_prefregs_t prefregs_30730_rev0[];
extern const radio_20xx_prefregs_t prefregs_30730_rev7[];
extern const radio_20xx_prefregs_t prefregs_30730_rev8[];

extern int8 BCMATTACHDATA(lna12_gain_tbl_2g_30730r0)[2][N_LNA12_GAINS];

extern int8 BCMATTACHDATA(gainlimit_tbl_30730r0)[RXGAIN_CONF_ELEMENTS][N_TIA_GAINS16];
extern int8 BCMATTACHDATA(tia_gain_tbl_30730r0)[N_TIA_GAINS16];
extern int8 BCMATTACHDATA(tia_gainbits_tbl_30730r0)[N_TIA_GAINS16];
extern int8 BCMATTACHDATA(pktgainlimit_tbl_30730r0)[8];

extern int8 BCMATTACHDATA(tia_gain_tbl_30730r0_ilnatbl)[N_TIA_GAINS16];
extern int8 BCMATTACHDATA(tia_gainbits_tbl_30730r0_ilnatbl)[N_TIA_GAINS16];

#define LUT_30730_ALL_CORES 4

typedef struct _lut_30730_generic {
	uint8 LUT_ADDR;
	uint8 LUT_LEN;
	CONST uint16 *LUT_VAL;
	uint8 LUT_TYPE;
} lut_30730_generic_t;

#define LUT_30730_LUT2RDIG_GENERIC_REV6_NUM_TBLS 15
extern CONST lut_30730_generic_t lut_30730_generic_rev6
	[LUT_30730_LUT2RDIG_GENERIC_REV6_NUM_TBLS];

#define LUT_30730_LUT2RDIG_GENERIC_REV8_NUM_TBLS 23
extern CONST lut_30730_generic_t lut_30730_generic_rev8
	[LUT_30730_LUT2RDIG_GENERIC_REV8_NUM_TBLS];

#endif	/* _WLC_PHYTBL_30730_H_ */
