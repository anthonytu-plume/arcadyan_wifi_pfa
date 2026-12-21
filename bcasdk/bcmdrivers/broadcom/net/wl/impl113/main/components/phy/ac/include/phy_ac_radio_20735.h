/*
 * ACPHY RADIO control module interface (to other PHY modules).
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
 * $Id: phy_ac_radio_20735.h 858415 2025-07-15 04:09:34Z $
 */

#ifndef _phy_ac_radio_20735_h_
#define _phy_ac_radio_20735_h_

#include <phy_api.h>
#include <phy_ac.h>

#include <wlc_phytbl_20735.h>

#ifdef ATE_BUILD
#include <wl_ate.h>
#endif /* ATE_BUILD */

void wlc_phy_radio20735_afe_cal_main(phy_info_t *pi, int8 mdpd_bw_ovr);

void wlc_phy_radio20735_adc_offset_gain_cal(phy_info_t *pi, bool wbcal, int8 cal_core,
	uint8 mdpd_bw_ovr);

extern int wlc_phy_chan2freq_20735(phy_info_t *pi, chanspec_t chanspec,
	const chan_info_radio20735_rffe_t **chan_info);

extern void wlc_phy_radio20735_tx2cal_normal_adc_rate(phy_info_t *pi, bool use_ovr,
	bool is_lowrate_mode);

extern void wlc_phy_radio20735_hssmpl_buffer_setup(phy_info_t *pi, uint16 p,
	uint16 q, uint16 max_val, int8 core, uint8 mdpd_bw_ovr);

extern void wlc_phy_radio20735_hs_loopback(phy_info_t *pi, bool swap_ab, uint16 DepthCount,
	bool wbcal);

extern void wlc_phy_radio20735_afe_div_ratio(phy_info_t *pi, uint8 use_ovr, chanspec_t chanspec_sc,
	uint8 sc_mode, bool wbcal_duallane_mode, uint8 dac_rate_mode, bool wbcal);

extern void wlc_phy_radio20735_txdac_bw_setup(phy_info_t *pi, uint8 bwIdx);

extern void wlc_phy_radio20735_rxadc_bw_setup(phy_info_t *pi, uint8 bwIdx, bool mdpd);

/* P1C (core3/PLL1) manual VCRO ADC BW setup/restore */
extern void wlc_phy_radio20735_rxadc_bw_setup_p1c(phy_info_t *pi, chanspec_t chanspec_sc,
	bool restore);

extern void wlc_phy_chanspec_radio20735_setup(phy_info_t *pi, chanspec_t chanspec,
        uint8 toggle_logen_reset, uint8 pllcore, int8 rfcore, uint8 logen_mode);

extern void wlc_phy_radio20735_sel_logen_mode(phy_info_t *pi, uint8 mode);

extern void wlc_phy_radio20735_pu_rx_core(phy_info_t *pi, uint core, uint fc, bool restore);

extern void wlc_phy_radio20735_afediv_reset(phy_info_t *pi, uint8 pll_core, bool reset_vcro_in);

extern void wlc_phy_radio20735_powerup_RFPll(phy_info_t *pi, uint core, bool pwrup);

extern void wlc_phy_radio20735_pll_pwrup(phy_info_t *pi, uint8 pll_core);

extern void wlc_phy_radio20735_pll_logen_pu_sel(phy_info_t *pi, uint8 mode_p1c, uint8 pll_core);

extern void wlc_phy_radio20735_logen_core_setup(phy_info_t *pi, chanspec_t chanspec_sc,
	bool zwdfs, bool restore);

extern void wlc_phy_logen_2g_sync_20735(phy_info_t *pi, bool p1c_mode);

extern void wlc_phy_radio20735_afediv_control(phy_info_t *pi, uint8 mode);

extern void wlc_phy_radio20735_afediv_pu(phy_info_t *pi, uint8 pll_core, bool pwrup);

extern void wlc_phy_radio20735_refdoubler_delay_cal(phy_info_t *pi);
extern void wlc_phy_radio20735_adc_div1_set_ovr(phy_info_t *pi);
extern void wlc_phy_radio20735_adc_div1_unset_ovr(phy_info_t *pi);

extern void wlc_phy_radio20735_duallane_dacclk_resync(phy_info_t *pi, int pll_idx);

extern void wlc_phy_radio20735_vco2afeclk_remove(phy_info_t *pi);
extern void wlc_phy_radio20735_vco2afeclk(phy_info_t *pi, uint8 vco_dac_div, uint8 vco_adc_div1);

extern void chanspec_setup_radio_20735(phy_info_t *pi);

extern void chanspec_tune_radio_20735(phy_info_t *pi);

extern void wlc_phy_radio20735_afecal(phy_info_t *pi);

extern void wlc_phy_radio20735_pwron_seq_phyregs(phy_info_t *pi);

extern void wlc_phy_radio20735_minipmu_cal(phy_info_t *pi);

extern bool wlc_phy_radio20735_r_cal(phy_info_t *pi, uint8 mode);

extern void wlc_phy_radio20735_rc_cal(phy_info_t *pi);

extern void wlc_phy_radio20735_wars(phy_info_t *pi);

extern int wlc_phy_radio20735_get_afe_div(phy_info_t *pi, chanspec_t chanspec,
	const chan_afediv5G_t **chan_afediv);

extern int wlc_phy_radio20735_get_afe_div2g(phy_info_t *pi, chanspec_t chanspec,
	const chan_afediv2G_t **chan_afediv);
extern void wlc_phy_radio20735_afe_cal_pllreg_save(phy_info_t *pi, bool save);
extern void wlc_phy_radio20735_afediv_reset_pulse(phy_info_t *pi);
extern void wlc_phy_radio20735_afe_pllreg_rxiqcal_save(phy_info_t *pi, bool save);
extern void wlc_phy_radio20735_rxiqcal_adc_setup(phy_info_t *pi);
extern void wlc_phy_radio20735_xtal_pwrup(phy_info_t *pi);
extern void wlc_phy_radio20735_bg_pwron(phy_info_t *pi);
extern void wlc_phy_radio20735_prog_adc_lut(phy_info_t *pi);
extern void wlc_phy_radio20735_prog_rxrf_lut(phy_info_t *pi);
extern void wlc_phy_radio20735_vcro_adc_cal_setup(phy_info_t *pi, uint8 core, uint8 bw_idx);
extern void wlc_phy_radio20735_adc_div1_unset_ovr(phy_info_t *pi);

/* Scan PLL radio setup functions for RX IQ calibration */
extern void wlc_phy_radio20735_scanpll_setup(phy_info_t *pi, uint16 freq_scan);
extern void wlc_phy_radio20735_scanpll_cleanup(phy_info_t *pi);
extern void wlc_phy_radio20735_scanpll_loopback_setup(phy_info_t *pi, uint16 freq);
extern void wlc_phy_radio20735_scanpll_loopback_cleanup(phy_info_t *pi);
extern void wlc_phy_radio20735_scanpll_retune(phy_info_t *pi, uint16 freq_scan);

/* Scan PLL gain control functions for RX IQ calibration */
extern void wlc_phy_radio20735_find_scanpll_loopback_gain(phy_info_t *pi, int8 target_power,
	uint8 core);

#endif /* _phy_ac_radio_20735_h_ */
