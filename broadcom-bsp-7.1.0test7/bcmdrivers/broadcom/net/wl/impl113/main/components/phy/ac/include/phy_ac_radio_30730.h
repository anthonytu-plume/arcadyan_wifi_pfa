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
 * $Id: phy_ac_radio_30730.h 858415 2025-07-15 04:09:34Z $
 */

#ifndef _phy_ac_radio_30730_h_
#define _phy_ac_radio_30730_h_

#include <phy_api.h>
#include <phy_ac.h>

#include <wlc_phytbl_30730.h>

#ifdef ATE_BUILD
#include <wl_ate.h>
#endif /* ATE_BUILD */

typedef enum {
	loopback_setup_radio30730_etssi = 0,
	loopback_setup_radio30730_itssi,
	loopback_setup_radio30730_iqcal,
	loopback_setup_radio30730_tempsense,
	loopback_setup_radio30730_pref
} loopback_setup_type_radio30730_t;

typedef enum {
	loopback_setup_radio30730_rx_wlan = 0,
	loopback_setup_radio30730_auxpga,
	loopback_setup_radio30730_wbpga
} rx_bb_switch_setup_type_radio30730_t;

void wlc_phy_radio30730_afe_cal_main(phy_info_t *pi);

void wlc_phy_radio30730_adc_offset_gain_cal(phy_info_t *pi, bool wbcal, int8 cal_core);

extern int wlc_phy_chan2freq_30730(phy_info_t *pi, chanspec_t chanspec,
	const chan_info_radio30730_pll_t **chan_info);

extern void wlc_phy_radio30730_tx2cal_normal_adc_rate(phy_info_t *pi, bool use_ovr,
	bool is_lowrate_mode);

extern void wlc_phy_radio30730_hs_loopback(phy_info_t *pi, bool swap_ab, uint16 DepthCount,
	bool wbcal);

extern void wlc_phy_radio30730_afe_div_ratio(phy_info_t *pi, uint8 use_ovr, chanspec_t chanspec_sc,
	uint8 sc_mode, bool wbcal_duallane_mode, uint8 dac_rate_mode, bool wbcal);

extern void wlc_phy_radio30730_set_tx_notch(phy_info_t *pi);

extern void wlc_phy_radio30730_txdac_bw_setup(phy_info_t *pi, uint8 bwIdx);

extern void wlc_phy_radio30730_rxadc_bw_setup(phy_info_t *pi, uint8 bwIdx);

extern void wlc_phy_chanspec_radio30730_setup(phy_info_t *pi, chanspec_t chanspec,
        uint8 toggle_logen_reset);

extern void wlc_phy_radio30730_logen_pwrup(phy_info_t *pi, uint8 mode);

extern void wlc_phy_radio30730_pu_rx_core(phy_info_t *pi, uint core, uint fc, bool restore);

extern void wlc_phy_radio30730_pmu_pll_pwrup(phy_info_t *pi, bool pwrup);

extern void wlc_phy_radio30730_pll_logen_pu_sel(phy_info_t *pi, uint8 mode_p1c, uint8 pll_core);

extern void wlc_phy_radio30730_logen_core_setup(phy_info_t *pi, chanspec_t chanspec_sc,
	bool zwdfs, bool restore);

extern void wlc_phy_logen_2g_sync_30730(phy_info_t *pi);

extern void wlc_phy_radio30730_afediv_control(phy_info_t *pi, uint8 mode);

extern void wlc_phy_radio30730_afediv_pu(phy_info_t *pi, uint8 pll_core, bool pwrup);

extern void wlc_phy_radio30730_afe_list(phy_info_t *pi, chanspec_t chanspec);

extern void wlc_phy_radio30730_get_afe_div(phy_info_t *pi, chanspec_t chanspec,
	const chan_afediv2G_t **chan_afediv);

extern int wlc_phy_radio30730_get_pll_tune(phy_info_t *pi,
	chanspec_t chanspec,
	const chan_info_radio30730_pll_tune_t **pll_tune);

extern void wlc_phy_radio30730_pll_tune(phy_info_t *pi,
	const chan_info_radio30730_pll_tune_t *pll_tune);

extern void wlc_phy_radio30730_refdoubler_delay_cal(phy_info_t *pi);

extern void wlc_phy_radio30730_opamp_bias_setup(phy_info_t *pi);

extern void wlc_phy_radio30730_vco2afeclk_remove(phy_info_t *pi);
extern void wlc_phy_radio30730_vco2afeclk(phy_info_t *pi, uint8 vco_dac_div, uint8 vco_adc_div1);

extern void wlc_phy_radio30730_upd_prfd_values(phy_info_t *pi);

extern void chanspec_setup_radio_30730(phy_info_t *pi);

extern void chanspec_tune_radio_30730(phy_info_t *pi);

extern void wlc_phy_radio30730_afecal(phy_info_t *pi);

extern void wlc_phy_radio30730_vcro_adc_setup(phy_info_t *pi, uint8 cores_bitmap);
extern void wlc_phy_radio30730_vcro_adc_setup_save(phy_info_t *pi,
	uint8 cores_bitmap);
extern void wlc_phy_radio30730_vcro_adc_setup_restore(phy_info_t *pi,
	uint8 cores_bitmap);

extern void wlc_phy_radio30730_pwron_seq_phyregs(phy_info_t *pi);

extern void wlc_phy_radio30730_minipmu_pwron_seq(phy_info_t *pi);

extern void wlc_phy_radio30730_minipmu_cal(phy_info_t *pi);

extern bool wlc_phy_radio30730_r_cal(phy_info_t *pi, uint8 mode);

extern void wlc_phy_radio30730_rc_cal(phy_info_t *pi, uint8 mode);

extern void wlc_phy_radio30730_load_tbl(phy_info_t *pi);

extern void wlc_phy_radio30730_readovr_state(phy_info_t *pi, uint8 mode);
extern void wlc_phy_radio30730_readovr_restore(phy_info_t *pi);

extern void wlc_phy_radio30730_abuck_code_cal(phy_info_t *pi);

extern void wlc_phy_radio30730_dtx_reset(phy_info_t *pi);

extern void wlc_phy_radio30730_afe_reset(phy_info_t *pi);

extern void wlc_phy_radio30730_rx_iq_cal_pllreg_save(phy_info_t *pi, bool save);

extern void wlc_phy_radio30730_afe_cal_pllreg_save(phy_info_t *pi, bool save);

extern void wlc_phy_radio30730_papd_pllreg_save(phy_info_t *pi, bool save);

extern void wlc_phy_radio30730_set_AvVmid(phy_info_t *pi,
		uint8 Av, uint8 Vref, uint8 Attn, uint8 core);
extern void wlc_phy_radio30730_tssi_rail(phy_info_t *pi, uint8 core, bool is_i_rail);
extern void wlc_phy_radio30730_loopback_setup(phy_info_t *pi,
	loopback_setup_type_radio30730_t mode, uint8 core);
extern void wlc_phy_radio30730_rx_bb_switch_setup(phy_info_t *pi,
	rx_bb_switch_setup_type_radio30730_t mode, uint8 core, uint8 ovrd);
extern void wlc_phy_radio30730_txiqcal_pllreg_save(phy_info_t *pi, bool save);

extern void
wlc_phy_radio30730_lut_write_array(phy_info_t *pi, uint16 address,
	uint16 array_size, const uint16 *values, uint8 lut_core_num,
	bool use_broadcast, bool reverse_order, bool sw_war);

#ifdef ATE_BUILD
extern void wlc_phy_radio30730_gpaio_acphy(phy_info_t *pi, wl_gpaio_option_t option, int core);
extern void wlc_phy_radio30730_dcdac_offset_cal(phy_info_t *pi, uint8 core, uint8 mode);
#endif /* ATE_BUILD */

extern void wlc_phy_radio30730_iddq_en(phy_info_t *pi);

#endif /* _phy_ac_radio_30730_h_ */
