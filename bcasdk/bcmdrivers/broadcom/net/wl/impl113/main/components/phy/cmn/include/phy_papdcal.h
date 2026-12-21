/*
 * PAPD CAL module interface (to other PHY modules).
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
 * $Id: phy_papdcal.h 879631 2026-09-25 22:24:23Z $
 */

#ifndef _phy_papdcal_h_
#define _phy_papdcal_h_

#include <phy_api.h>
#include <phy_papdcal_iov.h>

/* forward declaration */
typedef struct phy_papdcal_info phy_papdcal_info_t;

/* attach/detach */
phy_papdcal_info_t *phy_papdcal_attach(phy_info_t *pi);
void phy_papdcal_detach(phy_papdcal_info_t *cmn_info);

bool phy_papdcal_epacal(phy_papdcal_info_t *papdcali);

/* EPAPD */
bool phy_papdcal_epapd(phy_papdcal_info_t *papdcali);

#ifndef WLC_DISABLE_PAPD_SUPPORT
#define PHY_PAPDEN(pi)	(PHY_IPA(pi) || phy_papdcal_epapd(pi->papdcali))
#else
#define PHY_PAPDEN(pi)	0
#endif

#if defined(WLTEST) || defined(BCMDBG)
void phy_papdcal_epa_dpd_set(phy_info_t *pi, uint8 enab_epa_dpd, bool in_2g_band);
#endif /* defined(WLTEST) || defined(BCMDBG) */
#if defined(WLTEST)
int phy_papdcal_get_lut_idx0(phy_info_t *pi, int32* idx);
int phy_papdcal_get_lut_idx1(phy_info_t *pi, int32* idx);
int phy_papdcal_get_idx(phy_info_t *pi, int32* idx);
int phy_papdcal_set_idx(phy_info_t *pi, int32 idx);
int phy_papdcal_get_bbmult(phy_info_t *pi, int32* bbmult);
int phy_papdcal_set_bbmult(phy_info_t *pi, int32 bbmult);
int phy_papdcal_get_extraepsoffset(phy_info_t *pi, int32* extraepsoffset);
int phy_papdcal_set_extraepsoffset(phy_info_t *pi, int32 extraepsoffset);
int phy_papdcal_get_tiagain(phy_info_t *pi, int32* tiagain);
int phy_papdcal_set_tiagain(phy_info_t *pi, int32 tiagain);
int phy_papdcal_get_comp_disable(phy_info_t *pi, int32* comp_disable);
int phy_papdcal_set_comp_disable(phy_info_t *pi, int8 comp_disable);
int phy_papdcal_get_end_epstblidx(phy_info_t *pi, int32* end_epstblidx);
int phy_papdcal_set_end_epstblidx(phy_info_t *pi, int32 end_epstblidx);
int phy_papdcal_get_epstblsel(phy_info_t *pi, int32* epstblsel);
int phy_papdcal_set_epstblsel(phy_info_t *pi, int32 epstblsel);
int phy_papdcal_get_abort(phy_info_t *pi, int32* papd_abort);
int phy_papdcal_set_abort(phy_info_t *pi, int32 papd_abort);
int phy_papdcal_get_wbpapd_gctrl(phy_info_t *pi, int32* wbpapd_gctrl);
int phy_papdcal_set_wbpapd_gctrl(phy_info_t *pi, int32 wbpapd_gctrl);
int phy_papdcal_get_wbpapd_multitbl(phy_info_t *pi, int32* wbpapd_multitbl);
int phy_papdcal_set_wbpapd_multitbl(phy_info_t *pi, int32 wbpapd_multitbl);
int phy_papdcal_get_wbpapd_sampcapt(phy_info_t *pi, int32* wbpapd_sampcapt);
int phy_papdcal_set_wbpapd_sampcapt(phy_info_t *pi, int32 wbpapd_sampcapt);
int phy_papdcal_get_peak_psd_limit(phy_info_t *pi, int32* peak_psd_limit);
int phy_papdcal_set_peak_psd_limit(phy_info_t *pi, int32 peak_psd_limit);
int phy_papdcal_get_wbpapd_training_bw(phy_info_t *pi, int32* training_bw);
int phy_papdcal_set_wbpapd_training_bw(phy_info_t *pi, int32 training_bw);
int phy_papdcal_get_wbpapd_bm_protect(phy_info_t *pi, int32* bm_protect);
int phy_papdcal_set_wbpapd_bm_protect(phy_info_t *pi, int32 bm_protect);
int phy_papdcal_get_wbpapd_refdb(phy_info_t *pi, int32* refdb);
int phy_papdcal_set_wbpapd_refdb(phy_info_t *pi, int32 refdb);
int phy_papdcal_get_wbpapd_targetstopidx(phy_info_t *pi, int32* targetstopidx);
int phy_papdcal_set_wbpapd_targetstopidx(phy_info_t *pi, int32 targetstopidx);
int phy_papdcal_get_papd_bufoffset(phy_info_t *pi, int32* bufoffset);
int phy_papdcal_set_papd_bufoffset(phy_info_t *pi, int32 bufoffset);
int phy_papdcal_get_wbpapd_targetpeakrx(phy_info_t *pi, int32* targetpeakrx);
int phy_papdcal_set_wbpapd_targetpeakrx(phy_info_t *pi, int32 targetpeakrx);
int phy_papdcal_get_wbpapd_epssmoothen(phy_info_t *pi, int32* epssmoothen);
int phy_papdcal_set_wbpapd_epssmoothen(phy_info_t *pi, int32 epssmoothen);
int phy_papdcal_get_wbpapd_epssmooth_params(phy_info_t *pi, int32* epssmooth_params);
int phy_papdcal_set_wbpapd_epssmooth_params(phy_info_t *pi, int32 epssmooth_params);
int phy_papdcal_get_extraeps_core(phy_info_t *pi, int32* extraeps_core);
int phy_papdcal_set_extraeps_core(phy_info_t *pi, int32 extraeps_core);
int phy_papdcal_get_extraepspa1_core(phy_info_t *pi, int32* extraepspa1_core);
int phy_papdcal_set_extraepspa1_core(phy_info_t *pi, int32 extraepspa1_core);
#ifdef PHY_MDPD
int phy_papdcal_get_mdpd_en(phy_info_t *pi, int32* mdpd_en);
int phy_papdcal_get_mdpd_en_ovrd(phy_info_t *pi, int32* mdpd_en_ovrd);
int phy_papdcal_set_mdpd_en_ovrd(phy_info_t *pi, int32 mdpd_en_ovrd);
int phy_papdcal_get_mdpd_num_pwrpt(phy_info_t *pi, int32* num_pwrpt);
int phy_papdcal_set_mdpd_num_pwrpt(phy_info_t *pi, int32 num_pwrpt);
int phy_papdcal_get_mdpd_mode(phy_info_t *pi, int32* mdpd_mode);
int phy_papdcal_set_mdpd_mode(phy_info_t *pi, int32 mdpd_mode);
int phy_papdcal_get_mdpd_rxeqlen(phy_info_t *pi, int32* mdpd_rxEqlEn);
int phy_papdcal_set_mdpd_rxeqlen(phy_info_t *pi, int32 mdpd_rxEqlEn);
int phy_papdcal_get_mdpd_blfltmode(phy_info_t *pi, int32* mdpd_blFltMode);
int phy_papdcal_set_mdpd_blfltmode(phy_info_t *pi, int32 mdpd_blFltMode);
int phy_papdcal_get_mdpd_calidx(phy_info_t *pi, phy_mdpd_int8_6val_t *cal_idx);
int phy_papdcal_set_mdpd_calidx(phy_info_t *pi, phy_mdpd_int8_6val_t *cal_idx);
int phy_papdcal_get_mdpd_lp_attn(phy_info_t *pi, phy_mdpd_int8_6val_t *lp_attn);
int phy_papdcal_set_mdpd_lp_attn(phy_info_t *pi, phy_mdpd_int8_6val_t *lp_attn);
int phy_papdcal_get_mdpd_pwrbpidx(phy_info_t *pi, phy_mdpd_int8_6val_t *pwrbp_idx);
int phy_papdcal_set_mdpd_pwrbpidx(phy_info_t *pi, phy_mdpd_int8_6val_t *pwrbp_idx);
int phy_papdcal_get_mdpd_pwrbp_mode(phy_info_t *pi, phy_mdpd_int8_6val_t *pwrbp_mode);
int phy_papdcal_set_mdpd_pwrbp_mode(phy_info_t *pi, phy_mdpd_int8_6val_t *pwrbp_mode);
int phy_papdcal_get_mdpd_pwrbp_core(phy_info_t *pi, int32* pwrbp_core);
int phy_papdcal_set_mdpd_pwrbp_core(phy_info_t *pi, int32 pwrbp_core);
int phy_papdcal_get_mdpd_calcoremask(phy_info_t *pi, int32* calcoremask);
int phy_papdcal_set_mdpd_calcoremask(phy_info_t *pi, int32 calcoremask);
int phy_papdcal_get_mdpd_pretrain_perpt(phy_info_t *pi, int32* pretrain_perpt);
int phy_papdcal_set_mdpd_pretrain_perpt(phy_info_t *pi, int32 pretrain_perpt);
int phy_papdcal_get_mdpd_pretrain_calidx(phy_info_t *pi, phy_mdpd_int8_6val_t *cal_idx);
int phy_papdcal_set_mdpd_pretrain_calidx(phy_info_t *pi, phy_mdpd_int8_6val_t *cal_idx);
int phy_papdcal_get_mdpd_pretrain_tiagain(phy_info_t *pi, phy_mdpd_int8_6val_t *tiagain);
int phy_papdcal_set_mdpd_pretrain_tiagain(phy_info_t *pi, phy_mdpd_int8_6val_t *tiagain);
int phy_papdcal_get_mdpd_gctrlidx(phy_info_t *pi, int32* gctrlidx);
int phy_papdcal_set_mdpd_gctrlidx(phy_info_t *pi, int32 gctrlidx);
int phy_papdcal_get_mdpd_gctrlen_ovrd(phy_info_t *pi, int32* gctrlen_ovrd);
int phy_papdcal_set_mdpd_gctrlen_ovrd(phy_info_t *pi, int32 gctrlen_ovrd);
int phy_papdcal_get_mdpd_irq_en_ovrd(phy_info_t *pi, int32* irq_en_ovrd);
int phy_papdcal_set_mdpd_irq_en_ovrd(phy_info_t *pi, int32 irq_en_ovrd);
int phy_papdcal_get_mdpd_skip_maincal_ovrd(phy_info_t *pi, int32* skip_maincal_ovrd);
int phy_papdcal_set_mdpd_skip_maincal_ovrd(phy_info_t *pi, int32 skip_maincal_ovrd);
int phy_papdcal_get_mdpd_targetpeakamam(phy_info_t *pi, int32* targetpeakamam);
int phy_papdcal_set_mdpd_targetpeakamam(phy_info_t *pi, int32 targetpeakamam);
int phy_papdcal_get_mdpd_pamode_thres(phy_info_t *pi, int32* pamode_thres);
int phy_papdcal_set_mdpd_pamode_thres(phy_info_t *pi, int32 pamode_thres);
int phy_papdcal_get_mdpd_tiagain(phy_info_t *pi, int32* tiagain);
int phy_papdcal_set_mdpd_tiagain(phy_info_t *pi, int32 tiagain);
int phy_papdcal_get_mdpd_deltagain(phy_info_t *pi, int32* tiagain);
int phy_papdcal_set_mdpd_deltagain(phy_info_t *pi, int32 tiagain);
int phy_papdcal_get_mdpd_rxeqlnoise(phy_info_t *pi, int32* noisedbc);
int phy_papdcal_set_mdpd_rxeqlnoise(phy_info_t *pi, int32 noisedbc);
int phy_papdcal_get_mdpd_rxeql_pretrain_en(phy_info_t *pi, int32* mdpd_rxeql_pretrain_en);
int phy_papdcal_set_mdpd_rxeql_pretrain_en(phy_info_t *pi, int32 mdpd_rxeql_pretrain_en);
int phy_papdcal_get_mdpd_post_cal_en(phy_info_t *pi, int32* mdpd_post_cal_en);
int phy_papdcal_set_mdpd_post_cal_en(phy_info_t *pi, int32 mdpd_post_cal_en);
int phy_papdcal_get_postfarrow_spb_en(phy_info_t *pi, int32* postfarrow_spb_en);
int phy_papdcal_set_postfarrow_spb_en(phy_info_t *pi, int32 postfarrow_spb_en);
int phy_papdcal_get_mdpd_pstx(phy_info_t *pi, int32* mdpd_pstx);
int phy_papdcal_set_mdpd_pstx(phy_info_t *pi, int32 mdpd_pstx);
int phy_papdcal_get_mdpd_wf_mode(phy_info_t *pi, int32* mdpd_wf_mode);
int phy_papdcal_set_mdpd_wf_mode(phy_info_t *pi, int32 mdpd_wf_mode);
int phy_papdcal_get_mdpd_debooststart(phy_info_t *pi, int32* mdpd_debooststart);
int phy_papdcal_set_mdpd_debooststart(phy_info_t *pi, int32 mdpd_debooststart);
int phy_papdcal_get_mdpd_z2thresh(phy_info_t *pi,
	phy_mdpd_int8_6val_t *thresh);
int phy_papdcal_set_mdpd_z2thresh(phy_info_t *pi,
	phy_mdpd_int8_6val_t *thresh);
int phy_papdcal_get_mdpd_z3thresh(phy_info_t *pi,
	phy_mdpd_int8_6val_t *thresh);
int phy_papdcal_set_mdpd_z3thresh(phy_info_t *pi,
	phy_mdpd_int8_6val_t *thresh);
int phy_papdcal_get_mdpd_gain_drift_ovrd(phy_info_t *pi, int32* gain_drift_ovrd);
int phy_papdcal_set_mdpd_gain_drift_ovrd(phy_info_t *pi, int32 gain_drift_ovrd);
int phy_papdcal_get_mdpd_baseindex_factor(phy_info_t *pi,
	phy_mdpd_int8_4val_t *factor);
int phy_papdcal_set_mdpd_baseindex_factor(phy_info_t *pi,
	phy_mdpd_int8_4val_t *factor);
int phy_papdcal_get_mdpd_gaindroop_degree(phy_info_t *pi,
	phy_mdpd_int8_4val_t *degree);
int phy_papdcal_set_mdpd_gaindroop_degree(phy_info_t *pi,
	phy_mdpd_int8_4val_t *degree);
int phy_papdcal_get_mdpd_align_rxeql_fsm(phy_info_t *pi,
	phy_mdpd_int8_3val_t *fsm);
int phy_papdcal_set_mdpd_align_rxeql_fsm(phy_info_t *pi,
	phy_mdpd_int8_3val_t *fsm);
#endif /* PHY_MDPD */
#endif
int phy_papdcal_get_temp_adjust(phy_info_t *pi, int32* recal_temp_adjust);
int phy_papdcal_set_temp_adjust(phy_info_t *pi, int32 recal_temp_adjust);
int phy_papdcal_set_skip(phy_info_t *pi, uint8 skip);
int phy_papdcal_get_skip(phy_info_t *pi, int32* skip);
#if defined(WLTEST) || defined(DBG_PHY_IOV)
#ifndef ATE_BUILD
int phy_papdcal_get_epsreadj(phy_info_t *pi, int32* epsreadj);
#ifdef PHY_MDPD
int phy_papdcal_get_mdpd_gain_drift_readj(phy_info_t *pi, int32* mdpd_gain_drift_readj);
#endif /* PHY_MDPD */
#endif /* !ATE_BUILD */
#endif
int phy_papdcal_get_dump(phy_info_t *pi, int32* papdcal_dump);
int phy_papdcal_set_dump(phy_info_t *pi, int8 papdcal_dump);
int phy_papdcal_decode_epsilon(uint32 epsilon, int32 *eps_real, int32 *eps_imag);
#endif /* _phy_papdcal_h_ */
