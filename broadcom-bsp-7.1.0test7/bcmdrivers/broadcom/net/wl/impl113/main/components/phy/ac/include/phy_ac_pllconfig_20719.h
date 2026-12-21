/*
 * ACPHY 20719 Radio PLL configuration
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

#ifndef _PHY_AC_20719_PLLCONFIG_H
#define _PHY_AC_20719_PLLCONFIG_H

/* Loop bandwidth for 20719 PLL (TCL default) */
#define LOOP_BW_20719         1100  /* kHz */
#define LOOP_BW_20719R10      1600  /* kHz */

/* TCL default doubler settings */
#define USE_DOUBLER_20719           3  /* Done for better EVM floor (at expense of ACPR) */
#define USE_DOUBLER_SCAN_20719      2

/* Charge pump current for 11BN path (3.064 mA * 1000 for fixed-point) */
#define I_CP_11BE                3064

/* Threshold between div3 and div5 */
#define VCO_FREQ_THRESHOLD 5905
#define VCO_FREQ_THRESHOLD_REV10 6515
#define VCO_FREQ_THRESHOLD_SCAN 5905

/* structure to hold computed PLL config values */
struct pll_config_20719_tbl_s {
	uint32 xtal_fx;                       /* <0.8.24> */
	uint32 loop_bw;
	uint32 loop_bw_scan;
	uint8  use_doubler;
	uint8  use_doubler_scan;
	uint8  ds_select;
	uint32 Divide_Ratio;                  /* <0.11.21> */
	uint32 Divide_Ratio_scan;             /* <0.11.21> */
	uint32 rfpll_lf_extvcbin_dec;         /* <0.32.0> */
	uint32 vcocal_XtalCount_cap_cal;      /* <0.32.0> */
	uint32 vcocal_XtalCount_cap_cal_scan; /* <0.32.0> */
	uint32 vco_gain_accuracy;             /* <0.32.0> */
	uint32 vcocal_XtalCount_gain_cal;     /* <0.32.0> */
	uint32 estimated_Kvco;                /* <0.8.24> */
	uint32 estimated_Kvco_scan;           /* <0.8.24> */
	uint16 *pll0_reg_addr;
	uint16 *pll1_reg_addr;
	uint16 *reg_field_mask;
	uint8  *reg_field_shift;
	uint16 *reg_field_val;
};

typedef struct pll_config_20719_tbl_s pll_config_20719_tbl_t;

//struct pll_config_20719_tbl_s; /* forward declaration */

extern void wlc_phy_radio20719_pll_tune_11bn(phy_info_t *pi, struct pll_config_20719_tbl_s *pll,
                                        uint32 chan_freq, uint8 pll_num, uint8 LO_div);
extern void wlc_phy_radio20719_pll_tune_11bn_scan(phy_info_t *pi,
                                        struct pll_config_20719_tbl_s *pll,
                                        uint32 chan_freq, uint8 pll_num);
extern struct pll_config_20719_tbl_s* BCMATTACHFN(phy_ac_radio20719_populate_pll_config_11bn_tbl)
						 (phy_info_t *pi);
extern void BCMATTACHFN(phy_ac_radio20719_populate_pll_config_mfree)
		       (phy_info_t *pi, struct pll_config_20719_tbl_s *pll);

extern bool wlc_phy_radio20719_pll_div4(phy_info_t *pi, uint32 lo_freq);

#endif /* _PHY_AC_20719_PLLCONFIG_H */
