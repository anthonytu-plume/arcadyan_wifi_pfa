/*
 * ACPHY TXIQLO CAL module interface (to other PHY modules).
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
 * $Id: phy_ac_txiqlocal.h 877114 2026-08-07 22:35:19Z $
 */

#ifndef _phy_ac_txiqlocal_h_
#define _phy_ac_txiqlocal_h_

#include <phy_api.h>
#include <phy_ac.h>
#include <phy_txiqlocal.h>

/* forward declaration */
typedef struct phy_ac_txiqlocal_info phy_ac_txiqlocal_info_t;

/* TX IQ / LOFT calibration approach selector */
typedef enum {
	TXCAL_APPROACH_SKIP    = 0,
	TXCAL_APPROACH_ENV_DET = 1,
	TXCAL_APPROACH_DFS     = 2
} txcal_approach_t;

/* register/unregister ACPHY specific implementations to/from common */
phy_ac_txiqlocal_info_t *phy_ac_txiqlocal_register_impl(phy_info_t *pi,
	phy_ac_info_t *aci, phy_txiqlocal_info_t *mi);
void phy_ac_txiqlocal_unregister_impl(phy_ac_txiqlocal_info_t *info);

/* ************************************************************************* */
/* ************************************************************************* */
/* ************************************************************************* */
/* ************************************************************************* */

/* ************************************************************************* */
/* The following definitions shared between TSSI, Cache, RxIQCal and TxIQLOCal			*/
/* ************************************************************************* */
#define ACPHY_IQCAL_TONEFREQ_32MHz 32000
#define ACPHY_IQCAL_TONEFREQ_16MHz 16000
#define ACPHY_IQCAL_TONEFREQ_8MHz 8000
#define ACPHY_IQCAL_TONEFREQ_4MHz 4000
#define ACPHY_IQCAL_TONEFREQ_3MHz 3000
#define ACPHY_IQCAL_TONEFREQ_2MHz 2000
#define ACPHY_IQCAL_TONEFREQ_1MHz 1000
#ifdef WLC_TXFDIQ
#define ACPHY_TXCAL_MAX_NUM_FREQ 8

/* Tx FDIQ Filter defines */
#define TXFDIQ_NUM_TAPS		11
#define TXFDIQ_NUM_TAPS_LEGACY	7
#define TXFDIQ_TAPS_BITWIDTH	12
#define TXFDIQ_CENTER_TAP_IDX	5
#define TXFDIQ_MAX_CENTER_TAP	((1 << TXFDIQ_TAPS_BITWIDTH) - 1)

#define ACPHY_TXFDIQCOMP_STR(pi, core, tap)	((ACPHY_txfdiqcomp_str0_c0(pi) + \
	(0x200 * (core)) + (tap)))
#define ACPHY_TXFDIQCOMP_STR_EXT(pi, core, tap)	((ACPHY_txfdiqcomp_str0_c7(pi) + \
	(0x200 * (core)) + (tap - 7)))
#endif

typedef struct {
	uint8 lofttbl_start_idx;
	uint8 lofttbl_end_idx;
} txiqlocal_multilo_t;

/* Enable the pre-RX TxIQ cal for these revs */
#define ACPHY_TXCAL_PRERXCAL(pi)	(!(ACMAJORREV_GE140(pi->pubpi->phy_rev)))

int32 phy_ac_txiqlocal_get_fdiqi_slope(phy_ac_txiqlocal_info_t *txiqlocali, uint8 core);
void phy_ac_txiqlocal_set_fdiqi_slope(phy_ac_txiqlocal_info_t *txiqlocali, uint8 core, int32 slope);
bool phy_ac_txiqlocal_is_fdiqi_enabled(phy_ac_txiqlocal_info_t *txiqlocali);
void phy_ac_txiqlocal_config_fdiq_enable(phy_ac_txiqlocal_info_t *txiqlocali, bool fdiq_en);
extern void wlc_phy_poll_samps_WAR_acphy(phy_info_t *pi, int16 *samp, bool is_tssi,
                                         bool for_idle, txgain_setting_t *target_gains,
                                         bool for_iqcal, bool init_adc_inside, uint16 core,
                                         bool champ);
extern void wlc_phy_cal_txiqlo_coeffs_acphy(phy_info_t *pi, uint8 rd_wr, uint16 *coeff_vals,
	uint8 select, uint8 core);
extern void wlc_phy_ipa_set_bbmult_acphy(phy_info_t *pi, uint16 *m0, uint16 *m1,
	uint16 *m2, uint16 *m3, uint8 coremask);
void wlc_phy_precal_txgain_acphy(phy_info_t *pi, txgain_setting_t *target_gains,
	uint8 multilo_cal_cnt, bool Biq2byp);
extern void wlc_phy_txcal_phy_setup_acphy_core_sd_adc(phy_info_t *pi, uint8 core,
	uint16 sdadc_config);
extern void wlc_phy_poll_samps_acphy(phy_info_t *pi, int16 *samp, bool is_tssi,
	uint8 log2_nsamps, bool init_adc_inside,
	uint16 core);
extern void wlc_phy_populate_tx_loftcoefluts_acphy_forDTX(phy_info_t *pi, uint8 core, uint16 coeffs,
	uint16 cal_rad_gain, uint16 cal_rad_gain_mi);
#ifdef WLC_TXFDIQ
extern void wlc_phy_tx_fdiqi_comp_acphy(phy_info_t *pi, bool enable, int fdiq_data_valid);
int16 phy_ac_txiqlocal_get_fdiqi_coeff(phy_ac_txiqlocal_info_t *txiqlocali, uint8 core, uint8 tap);
#endif
void wlc_phy_cal_txiqlo_init_acphy(phy_info_t *pi);
bool phy_ac_txiqlocal_multiphase(phy_info_t *pi, uint8 searchmode, bool Biq2byp,
	uint8 multilo_cal_cnt);
void wlc_phy_cal_txiqlo_acphy(phy_info_t *pi, uint8 searchmode, uint8 mphase, bool Biq2byp,
	uint8 multilo_cal_cnt);
void wlc_phy_txcal_set_cal_params(phy_info_t *pi, uint8 searchmode, uint8 mphase, bool Biq2byp);
void wlc_phy_txcal_coeffs_upd(phy_info_t *pi, txcal_coeffs_t *txcal_cache);
void wlc_phy_txiqlocal_lopwr_gettblidx(phy_info_t *pi,
	txiqlocal_multilo_t *multilo_cal, uint8 multilo_cal_cnt);
void wlc_phy_txcal_txgain_setup_acphy(phy_info_t *pi, txgain_setting_t *txcal_txgain,
	txgain_setting_t *orig_txgain);
void wlc_phy_txcal_txgain_cleanup_acphy(phy_info_t *pi, txgain_setting_t *orig_txgain);
#ifdef PHYCAL_CACHING
void phy_ac_txiqlocal_save_cache(phy_ac_txiqlocal_info_t *txiqlocali,
                                 ch_calcache_t *ctx, uint8 multilo_cal_cnt);
#else
void wlc_phy_scanroam_cache_txcal_acphy(void *ctx, bool set);
#endif
extern uint16 wlc_acphy_get_tx_locc(phy_info_t *pi, uint8 core);
extern void wlc_acphy_set_tx_locc(phy_info_t *pi, uint16 didq, uint8 core);
extern bool phy_ac_txiqlo_wrapper(phy_info_t *pi, bool mphase, uint8 searchmode);
extern bool phy_ac_txiqlo_prerx_wrapper(phy_info_t *pi, bool mphase, uint8 searchmode);
bool phy_ac_txiqlocal_return_dfs_path(phy_info_t *pi);
txcal_approach_t phy_ac_txiqlocal_get_txiq_cal_approach(phy_info_t *pi);
bool phy_ac_txiqlocal_return_rxfdcorr_for_txiq(phy_info_t *pi);
void phy_ac_txiqlocal_reset(phy_info_t *pi);
/*
 * Populate iqCoefLuts and loftCoefLuts HW tables with the dual-calpt coefficients
 * stored in txiq_dfsi->coef_per_calpt after a dual-txidx DFS-path calibration.
 * The table is split at txiq_dfsi->txidx_thresh: indices [0..thresh] receive the
 * high-power cal result and [thresh+1..IQLUT_DEPTH-1] receive the low-power result.
 */
void phy_ac_txiqlocal_apply_coef_by_txidx(phy_info_t *pi);
/* Maximum number of TX gain index calibration points for dual-txidx IQ cal */
#define N_TXIDX_CALPT_MAX 2

uint8 phy_ac_txiqlocal_get_n_calpt(phy_info_t *pi);
uint8 phy_ac_txiqlocal_get_txidx_calpt(phy_info_t *pi, uint8 calpt);
uint8 phy_ac_txiqlocal_get_txidx_thresh(phy_info_t *pi);
void phy_ac_txiqlocal_get_coef_per_calpt(phy_info_t *pi, uint8 core, uint8 calpt,
	int16 *a_out, int16 *b_out, int16 *di_out, int16 *dq_out);
uint8 phy_ac_txiqlocal_return_core_rx(phy_info_t *pi);
uint8 phy_ac_txiqlocal_return_dfspll_freq_offset(phy_info_t *pi);
void phy_ac_txiqlocal_write_pwr(phy_info_t *pi, uint64 PWR);
void phy_ac_txiqlocal_write_pwr_calTone(phy_info_t *pi, uint64 PWR);
void phy_ac_txiqlocal_write_num_samps_sp(phy_info_t *pi, uint16 num_samps_sp);
void phy_ac_txiqlocal_read_nb_clip_cnt(phy_info_t *pi, uint8 core_rx, uint32 *nb_cnt);
#endif /* _phy_ac_txiqlocal_h_ */
