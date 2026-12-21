/*
 * ACPHY Calibration Manager module interface (to other PHY modules).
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
 * $Id: phy_ac_calmgr.h 880619 2026-10-14 23:01:06Z $
 */

#ifndef _phy_ac_calmgr_h_
#define _phy_ac_calmgr_h_

#define CALMGR_WD_FREQ_MAX 10
#define CALMGR_WD_FREQ_STOP -1

#include <phy_api.h>
#include <phy_ac.h>
#include <phy_calmgr.h>

#include <phy_utils_math.h>
#include <phy_txiqlocal.h>
#include <phy_txgaincal.h>
#include <phy_rxiqcal.h>

typedef struct calmgr_wdfreq {
	int8 freqs[CALMGR_WD_FREQ_MAX];
	uint8 freq_cnt;
	uint8 idx, cnt;  /* running counters */
} calmgr_wdfreq_t;

/* forward declaration */
typedef struct phy_ac_calmgr_info phy_ac_calmgr_info_t;
typedef struct multiphase_caltimes multiphase_caltimes_t;
/* register/unregister ACPHY specific implementations to/from common */
phy_ac_calmgr_info_t *phy_ac_calmgr_register_impl(phy_info_t *pi,
	phy_ac_info_t *aci, phy_calmgr_info_t *cmn_info);
void phy_ac_calmgr_unregister_impl(phy_ac_calmgr_info_t *info);

/* Inter-module data API */
void phy_ac_calmgr_clean(phy_info_t *pi);
void phy_ac_calmgr_singleshot(phy_info_t *pi, uint8 searchmode, acphy_cal_result_t *accal);
void phy_ac_calmgr_multiphase(phy_info_t *pi, uint8 phase_id, uint8 searchmode);
void wlc_phy_cals_acphy(void *ctx, uint8 legacy_caltype, uint8 searchmode);
extern void wlc_phy_low_rate_adc_enable_acphy(phy_info_t *pi, bool enable);
void wlc_phy_set_txfgc_acphy(phy_info_t *pi, uint8 set_val, uint8 exp_val);

int phy_ac_calmgr_get_disable_cals(phy_ac_calmgr_info_t *calmgri, int32 *ret_val);
int phy_ac_calmgr_set_disable_cals(phy_ac_calmgr_info_t *calmgri, int32 set_val);
int phy_ac_calmgr_get_phycal_disable_mask(phy_ac_calmgr_info_t *calmgri, int32 *ret_val);
int phy_ac_calmgr_set_phycal_disable_mask(phy_ac_calmgr_info_t *calmgri, int32 set_val);
#if defined(WLTEST)
int phy_ac_calmgr_get_tempdelta_for_cal(phy_ac_calmgr_info_t *calmgri, uint8 cal_idx,
                                        int32 *ret_val);
int phy_ac_calmgr_set_tempdelta_for_cal(phy_ac_calmgr_info_t *calmgri, uint8 cal_idx,
                                        uint8 set_val);
int phy_ac_calmgr_get_cal_name(uint8 cal_idx, char *buf, uint buflen);
int phy_ac_calmgr_get_cal_names(char *buf, uint buflen);
#endif
bool phy_ac_calmgr_is_modular_cals(phy_ac_calmgr_info_t *calmgri);

/* Common function to measure residual DC on I and Q for a given core */
bool phy_ac_calmgr_residual_dc(phy_info_t *pi, uint8 core, int16 *dc_i_mv, int16 *dc_q_mv,
                               bool iq_swap);
void phy_ac_calmgr_wdfreq_setup(calmgr_wdfreq_t *wdfreq, int8 freqs[], uint8 sz);
void phy_ac_calmgr_wdfreq_reset(calmgr_wdfreq_t *wdfreq);
bool phy_ac_calmgr_wdfreq_exec(calmgr_wdfreq_t *wdfreq);

/* If a multiphase cal was started on a different channel than the one now
 * in effect, restart it - a phase already scheduled/run under the old
 * channel's assumptions is no longer valid. phase_id == PHY_CAL_PHASE_INIT
 * is excluded: that phase is about to (re-)stamp accal.chanspec itself, so
 * there's nothing to catch yet.
 */
void phy_ac_calmgr_abort_mphase_on_chan_change(phy_info_t *pi, chanspec_t chanspec);

/* Repopulate estPwrLut (VCRO ADC frac scaling and/or slopecal correction)
 * right after an AFE/VCRO ADC cal. Called from both the legacy singleshot/
 * multiphase cal state machines and the modular cal engine's AFE wrapper,
 * so estPwrLut stays current regardless of which cal dispatcher is active.
 */
void phy_ac_calmgr_upd_estPwrLut(phy_info_t *pi);
#endif /* _phy_ac_calmgr_h_ */
