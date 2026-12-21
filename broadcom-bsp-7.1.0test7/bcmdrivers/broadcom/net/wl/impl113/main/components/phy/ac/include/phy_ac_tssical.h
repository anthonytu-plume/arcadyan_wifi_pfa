/*
 * ACPHY TSSI Cal module interface (to other PHY modules).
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
 * $Id: phy_ac_tssical.h 878654 2026-09-08 02:50:55Z $
 */

#ifndef _phy_ac_tssical_h_
#define _phy_ac_tssical_h_

#include <phy_api.h>
#include <phy_ac.h>
#include <phy_ac_tpc.h>
#include <phy_tssical.h>

#define LOOPBACK_FOR_TSSICAL 0
#define LOOPBACK_FOR_IQCAL 1
#define SLOPECAL_PATRIM_SUBBAND_5G 6
#define SLOPECAL_PATRIM_SUBBAND_6G 7

/* forward declaration */
typedef struct phy_ac_tssical_config_info phy_ac_tssical_config_info_t;

struct phy_ac_tssical_config_info {
	/* low range tssi */
	bool srom_lowpowerrange2g;
	bool srom_lowpowerrange5g;
	/* disable idletssi */
	bool srom_idletssi_disable_2g;
	bool srom_idletssi_disable_5g;

	/* tssi slopecal */
	bool srom_tssi_slopecal_disable_2g;
	bool srom_tssi_slopecal_disable_5g;
	bool srom_tssi_slopecal_disable_6g;
	uint8 srom_pa_trimpwr_2g;
	uint8 srom_pa_trimpwr_5g;
	uint8 srom_pa_trimpwr_6g;
	uint8 srom_tssi_slopecal_disable_bwchk;
	uint8 srom_tssi_slopecal_disable_stdchk;
	uint8 srom_tssi_slopecal_disable_copy;
	uint8 srom_pa_trimpwr_2g_bw20;
	uint8 srom_pa_trimpwr_2g_bw40;
	uint8 srom_pa_trimpwr_5g_bw20[SLOPECAL_PATRIM_SUBBAND_5G];
	uint8 srom_pa_trimpwr_5g_bw40[SLOPECAL_PATRIM_SUBBAND_5G];
	uint8 srom_pa_trimpwr_5g_bw80[SLOPECAL_PATRIM_SUBBAND_5G];
	uint8 srom_pa_trimpwr_5g_bw160[SLOPECAL_PATRIM_SUBBAND_5G>>1];
	uint8 srom_pa_trimpwr_6g_bw20[SLOPECAL_PATRIM_SUBBAND_6G];
	uint8 srom_pa_trimpwr_6g_bw40[SLOPECAL_PATRIM_SUBBAND_6G];
	uint8 srom_pa_trimpwr_6g_bw80[SLOPECAL_PATRIM_SUBBAND_6G];
	uint8 srom_pa_trimpwr_6g_bw160[SLOPECAL_PATRIM_SUBBAND_6G];
	uint8 srom_pa_trimpwr_6g_bw320[SLOPECAL_PATRIM_SUBBAND_6G-1];
	uint8 srom_tssi_slopecal_exc_LB_2G;
	uint8 srom_tssi_slopecal_exc_UB_2G;
	uint8 srom_tssi_slopecal_exc_LB_5G;
	uint8 srom_tssi_slopecal_exc_UB_5G;
	uint8 srom_tssi_slopecal_exc_LB_6G;
	uint8 srom_tssi_slopecal_exc_UB_6G;
	bool srom_disable_frac_adcscaling_2g;
	bool srom_disable_frac_adcscaling_5g;
	bool srom_disable_frac_adcscaling_6g;
};

typedef struct phy_ac_slopecal_frameinfo phy_ac_slopecal_frameinfo_t;

struct phy_ac_slopecal_frameinfo {
	uint8 standard;
	uint8 bandwidth;
};

typedef struct phy_ac_slopecal_info phy_ac_slopecal_info_t;

struct phy_ac_slopecal_info {
	uint16 slopeadj[TPC_ESTPWRTBLS_MAX][PHY_CORE_MAX]; /* tssi slope adjust factor in Q10 */
	int16 tssi_delta[TPC_ESTPWRTBLS_MAX][PHY_CORE_MAX];
	bool slopecomp_en[TPC_ESTPWRTBLS_MAX][PHY_CORE_MAX];
	int16 calpwr[PHY_CORE_MAX][2];	/* tssi slope cal at two pwr levels */
	int16 calidx[PHY_CORE_MAX][2];
	int16 tssi_meas[PHY_CORE_MAX][2];
	int16 tssi_expt[TPC_ESTPWRTBLS_MAX][PHY_CORE_MAX][2];
	int16 tssi_expt_ini[TPC_ESTPWRTBLS_MAX][PHY_CORE_MAX][2];
	bool tssi_expt_rdy[TPC_ESTPWRTBLS_MAX][PHY_CORE_MAX][2];
	bool get_TPC_anchor;
	bool get_TPC_anchor_txpwr_idx;
	uint8 trimpwr;
	bool trimpwr_tssi_ini_rdy[TPC_ESTPWRTBLS_MAX][PHY_CORE_MAX];
	bool trimpwr_tssi_rdy[TPC_ESTPWRTBLS_MAX][PHY_CORE_MAX];
	int16 trimpwr_tssi_ini[TPC_ESTPWRTBLS_MAX][PHY_CORE_MAX];
	int16 trimpwr_tssi[TPC_ESTPWRTBLS_MAX][PHY_CORE_MAX];
	int32 trimpwr_delta[TPC_ESTPWRTBLS_MAX][PHY_CORE_MAX];
	bool slopecal_rdy;
	bool tssi_slopecal_disable;
	int8 slopecal_disable_ovr;
	int8 slopecomp_en_ovr[PHY_CORE_MAX];
	/* estPwrLut is re-populated due to
	 *  1) slopecal: one time only, indicated by estPwrLut_done_slopecal;
	 *  2) frac VCRO ADC scaling: populates in every phycal cycle;
	 */
	bool estPwrLut_done_slopecal[PHY_CORE_MAX];
	uint32 TPC_anchor_txpwr_idx;
	int8 pa_trimpwr_ovr;
	uint8 tpc_num_tables;
	uint8 pkt_bw_idx;
	bool tpc_table_valid[TPC_ESTPWRTBLS_MAX];
	phy_ac_slopecal_frameinfo_t frame_info[2];
	int16 tssi_raw[PHY_CORE_MAX][2];
	int16 tssi_idle[PHY_CORE_MAX];
	uint16 tssi_slopecal_exc_LB;
	uint16 tssi_slopecal_exc_UB;
	uint32 cts_phycal;
	uint32 txallfrm_cnt_ini;
	uint16 slopeadj_scale_final_q10[TPC_ESTPWRTBLS_MAX][PHY_CORE_MAX];
	/* disable frac VCRO ADC scaling in tssi slopecal */
	bool disable_frac_adcscaling;
	/* slopeadj frac VCRO ADC scaling */
	int16 slope_adj_fADC[PHY_CORE_MAX];
	int16 tssi_delta_fADC[PHY_CORE_MAX];
	/* slopeadj_final */
	int16 slope_adj_final[TPC_ESTPWRTBLS_MAX][PHY_CORE_MAX];
	int16 tssi_delta_final[TPC_ESTPWRTBLS_MAX][PHY_CORE_MAX];
	int32 trimpwr_delta_final[TPC_ESTPWRTBLS_MAX][PHY_CORE_MAX];
};

typedef struct phy_ac_tssical_info phy_ac_tssical_info_t;

struct phy_ac_tssical_info {
	phy_info_t *pi;
	phy_ac_info_t *aci;
	phy_tssical_info_t *cmn_info;
	phy_ac_tssical_config_info_t *cfg;
	phy_ac_slopecal_info_t *slopecali;
	int16 idle_tssi[PHY_CORE_MAX];
	int16 pa2_idle_tssi[PHY_CORE_MAX];
};

typedef struct {
	phy_ac_tssical_info_t info;
	phy_ac_tssical_config_info_t cfg;
	phy_ac_slopecal_info_t slopecali;
} phy_ac_tssical_mem_t;

/* register/unregister ACPHY specific implementations to/from common */
phy_ac_tssical_info_t *phy_ac_tssical_register_impl(phy_info_t *pi,
	phy_ac_info_t *aci, phy_tssical_info_t *cmn_info);
void phy_ac_tssical_unregister_impl(phy_ac_tssical_info_t *ac_info);
extern void wlc_phy_tssi_radio_setup_acphy_20712(phy_info_t *pi, uint8 for_iqcal);
extern void wlc_phy_tssi_radio_setup_acphy_20713(phy_info_t *pi, uint8 for_iqcal);
extern void wlc_phy_tssi_radio_setup_acphy_20714(phy_info_t *pi, uint8 for_iqcal);
extern void wlc_phy_tssi_radio_setup_acphy_20715(phy_info_t *pi, uint8 for_iqcal);
extern void wlc_phy_tssi_radio_setup_acphy_20718(phy_info_t *pi, uint8 for_iqcal);
extern void wlc_phy_tssi_radio_setup_acphy_20719(phy_info_t *pi, uint8 for_iqcal);
extern void wlc_phy_tssi_radio_setup_acphy_20730(phy_info_t *pi, uint8 for_iqcal);
extern void wlc_phy_tssi_radio_setup_acphy_20732(phy_info_t *pi, uint8 for_iqcal);
extern void wlc_phy_tssi_radio_setup_acphy_20733(phy_info_t *pi, uint8 for_iqcal);
extern void wlc_phy_tssi_radio_setup_acphy_20734(phy_info_t *pi, uint8 for_iqcal);
extern void wlc_phy_tssi_radio_setup_acphy_20735(phy_info_t *pi, uint8 for_iqcal);
extern void wlc_phy_tssi_radio_setup_acphy_30719(phy_info_t *pi, uint8 for_iqcal);
extern void wlc_phy_tssi_radio_setup_acphy_30730(phy_info_t *pi, uint8 for_iqcal);
extern void wlc_phy_tssi_radio_setup_acphy_30732(phy_info_t *pi, uint8 for_iqcal);
extern void wlc_phy_tssi_radio_setup_acphy_30734(phy_info_t *pi, uint8 for_iqcal);

extern int8 wlc_phy_tssivisible_thresh_acphy(phy_info_t *pi);
extern void wlc_phy_txpwrctrl_idle_tssi_meas_acphy(phy_info_t *pi, uint8 force_poll);
extern void wlc_phy_tssi_phy_setup_acphy(phy_info_t *pi, uint8 for_iqcal);
extern void wlc_phy_txpwrctrl_set_idle_tssi_acphy(phy_info_t *pi, int16 idle_tssi,
	int16 idle_tssi_pa2, uint8 core);
extern void phy_ac_tssi_loopback_path_setup(phy_info_t *pi, uint8 for_iqcal);
extern uint8 wlc_phy_ac_set_tssi_params_maj36(phy_info_t *pi);
extern void wlc_phy_vcro_normal_rate_tssi_radio_save_state(phy_info_t *pi);
extern void wlc_phy_vcro_normal_rate_tssi_radio_setup(phy_info_t *pi);
extern void wlc_phy_vcro_normal_rate_tssi_radio_restore_state(phy_info_t *pi);

extern int16 wlc_phy_test_tssi_acphy(phy_info_t *pi, int8 ctrl_type, int8 pwr_offs);
extern int16 wlc_phy_test_rawtssi_acphy(phy_info_t *pi, int8 ctrl_type, int8 pwr_offs);
extern int16 wlc_phy_test_idletssi_acphy(phy_info_t *pi, int8 ctrl_type);
extern int16 wlc_phy_test_rawidletssi_acphy(phy_info_t *pi, int8 ctrl_type);
extern int16 wlc_phy_test_idletssi_pa1_acphy(phy_info_t *pi, int8 ctrl_type);
extern int16 wlc_phy_test_rawidletssi_pa1_acphy(phy_info_t *pi, int8 ctrl_type);
#if defined(WLTEST)
extern int16 wlc_phy_vcro_adj_acphy(phy_info_t *pi, int8 ctrl_type);
#endif

#ifdef WLC_TXCAL
uint16 wlc_phy_adjusted_tssi_acphy(phy_info_t *pi, uint8 core_num);
uint8 wlc_phy_set_olpc_anchor_acphy(phy_info_t *pi);
uint8 wlc_phy_apply_pwr_tssi_tble_chan_acphy(phy_info_t *pi);
uint8 wlc_phy_estpwrlut_intpol_acphy(phy_info_t *pi, uint8 channel,
	wl_txcal_power_tssi_t *pwr_tssi_lut_ch1, wl_txcal_power_tssi_t *pwr_tssi_lut_ch2,
	uint8 bphy_tbl);
uint8 wlc_phy_olpc_idx_tempsense_comp_acphy(phy_info_t *pi, uint8 *iidx, uint8 core);
void phy_ac_tssical_set_olpc_threshold(phy_info_t *pi);
void wlc_phy_populate_pwr_tssi_tble_chan_acphy(phy_info_t *pi,
	txcal_pwr_tssi_lut_t *LUT_pt, uint8 bphy_tbl);
#endif /* WLC_TXCAL */

extern void
wlc_phy_set_tssisens_lim_acphy(phy_info_t *pi, uint8 override);
#ifdef PHYCAL_CACHING
void phy_ac_tssical_idle_save_cache(phy_ac_tssical_info_t *ti, ch_calcache_t *ctx);
#endif /* PHYCAL_CACHING */

extern void phy_ac_slopecal_reset(phy_info_t *pi);
extern void phy_ac_slopecal_reset_for_recal(phy_info_t *pi);
extern void phy_ac_slopecal_explicit(phy_info_t *pi);
extern void phy_ac_slopecal_in_background(phy_info_t *pi);
extern void phy_ac_slopecal_update_slopecal_en(phy_info_t *pi);
extern void phy_ac_slopecal_update_slopecomp_en(phy_info_t *pi);
extern void phy_ac_slopecal_update_pa_trimpwr(phy_info_t *pi);
extern void phy_ac_slopecal_update_disable_frac_adcscaling(phy_info_t *pi);
extern void phy_ac_slopecal_update_slopecal_exc_bound(phy_info_t *pi);
#ifdef PHYCAL_CACHING
extern void phy_ac_slopecal_save_cache(phy_ac_tssical_info_t *ti, ch_calcache_t *ctx, uint8 core);
extern void phy_ac_slopecal_restore_cache(phy_ac_tssical_info_t *ti, ch_calcache_t *ctx);
#endif /* PHYCAL_CACHING */
extern int16 wlc_phy_slopecal_get_slopeadj_acphy(phy_info_t *pi, int8 ctrl_type);
extern int16 wlc_phy_slopecal_get_tssidelta_acphy(phy_info_t *pi, int8 ctrl_type);
extern bool phy_ac_tssi_wrapper(phy_info_t *pi, bool mphase, uint8 searchmode);
#endif /* _phy_ac_tssical_h_ */
