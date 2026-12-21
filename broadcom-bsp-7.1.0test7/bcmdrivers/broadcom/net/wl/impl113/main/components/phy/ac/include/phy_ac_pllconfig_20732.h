/*
 * ACPHY 20732 Radio PLL configuration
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

#ifndef _PHY_AC_20732_PLLCONFIG_H
#define _PHY_AC_20732_PLLCONFIG_H

/* Loop bandwidth for 20732 PLL (TCL 20732_pll_config_11be default, current HEAD) */
#define LOOP_BW_20732         1600  /* kHz */

/* TCL default doubler settings for 20732 */
#define USE_DOUBLER_20732           3  /* 20732_fc always calls with doubler=3 (TCL r1127003) */

/* Threshold between div3/div5. TCL uses $def(vco_freq_threshold), which defaults to this
 * value (20732_procs.tcl:2345, updated from 5700 to 5905 by TCL r1137768) and has no
 * rev-based branching for 20732 (unlike 20719's REV10 threshold).
 */
#define VCO_FREQ_THRESHOLD_20732       5905

/* structure to hold computed PLL config values for 20732 */
struct pll_config_20732_tbl_s {
	uint32 xtal_fx;                       /* <0.8.24> */
	uint32 loop_bw;
	uint8  use_doubler;
	uint8  ds_select;
	uint32 Divide_Ratio;                  /* <0.11.21> */
	uint32 rfpll_lf_extvcbin_dec;         /* <0.32.0> */
	uint32 vcocal_XtalCount_cap_cal;      /* <0.32.0> */
	uint32 vco_gain_accuracy;             /* <0.32.0> */
	uint32 vcocal_XtalCount_gain_cal;     /* <0.32.0> */
	uint32 estimated_Kvco;                /* <0.8.24> */
	uint32 vcocal_accuracy;               /* Band-dependent accuracy factor */
	uint32 vco_freq_num;                  /* VCO freq of tuned channel = num / den MHz */
	uint8  vco_freq_den;                  /* exact LO * 10/3, 3/2, 4/3 or 5/4, no rounding */
	bool   dac_clk_vco_en;                /* DAC AFE clock derived from VCO, not LO */
	bool   adc_clk_vco_en;                /* ADC AFE clock derived from VCO, not LO */
	uint16 *pll0_reg_addr;
	uint16 *reg_field_mask;
	uint8  *reg_field_shift;
	uint16 *reg_field_val;
};

typedef struct pll_config_20732_tbl_s pll_config_20732_tbl_t;

extern void wlc_phy_radio20732_pll_tune_11bn(phy_info_t *pi, struct pll_config_20732_tbl_s *pll,
                                        uint32 chan_freq, uint8 LO_div);
extern struct pll_config_20732_tbl_s* BCMATTACHFN(phy_ac_radio20732_populate_pll_config_11bn_tbl)
						 (phy_info_t *pi);
extern void BCMATTACHFN(phy_ac_radio20732_populate_pll_config_mfree)
		       (phy_info_t *pi, struct pll_config_20732_tbl_s *pll);

extern bool wlc_phy_radio20732_pll_div4(phy_info_t *pi, uint32 lo_freq);

extern bool wlc_phy_radio20732_is_vco_afe_channel(uint32 lo_freq, bool is_dac);

/* If the AFE DAC (is_dac) or ADC clock of the current channel is derived from the VCO,
 * return TRUE and the VCO frequency as the exact fraction *num / *den MHz.
 */
extern bool wlc_phy_radio20732_get_vco_afe_ref(phy_info_t *pi, bool is_dac,
                                        uint32 *num, uint32 *den);

/* Program the PLL loop filter from a VCO gain in MHz/V, <0.8.24>. Called by
 * wlc_phy_radio20732_pll_tune_11bn with the estimated Kvco and by
 * wlc_phy_20732_radio_vcocal_11bn with the calibrated Kvco.
 */
extern void wlc_phy_radio20732_pll_loop_filter(phy_info_t *pi,
                                        struct pll_config_20732_tbl_s *pll, uint32 kvco_fx);

#endif /* _PHY_AC_20732_PLLCONFIG_H */
