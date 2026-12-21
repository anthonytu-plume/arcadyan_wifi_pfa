/*
 * PAPD CAL module internal interface (to PHY specific implementations).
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
 * $Id: phy_type_papdcal.h 879631 2026-09-25 22:24:23Z $
 */

#ifndef _phy_type_papdcal_h_
#define _phy_type_papdcal_h_

#include <typedefs.h>
#include <bcmutils.h>
#include <phy_papdcal.h>
#include <phy_papdcal_iov.h>

#ifdef WLPHY_IPA_ONLY
	#define PHY_EPAPD(pi)   0
#elif defined(EPAPD_SUPPORT)
	#define PHY_EPAPD(pi)   1
#elif defined(EPAPD_SUPPORT_NVRAMCTL)
	#define PHY_EPAPD(pi)							\
			(((pi)->papdcali->data->epacal2g && CHSPEC_IS2G((pi)->radio_chanspec) && \
			(((pi)->papdcali->data->epacal2g_mask >> \
			(CHSPEC_CHANNEL(pi->radio_chanspec) - 1)) & 1)) || \
			((pi)->papdcali->data->epacal5g && CHSPEC_ISPHY5G6G((pi)->radio_chanspec)))
//#elif defined(DONGLEBUILD)
//	#define PHY_EPAPD(pi)   0
#else
	#define PHY_EPAPD(pi)							\
			(((pi)->papdcali->data->epacal2g && CHSPEC_IS2G((pi)->radio_chanspec) && \
			(((pi)->papdcali->data->epacal2g_mask >> \
			(CHSPEC_CHANNEL(pi->radio_chanspec) - 1)) & 1)) || \
			((pi)->papdcali->data->epacal5g && CHSPEC_ISPHY5G6G((pi)->radio_chanspec)))
#endif /* WLPHY_IPA_ONLY */

typedef struct phy_papdcal_priv_info phy_papdcal_priv_info_t;

typedef struct phy_papdcal_data {
	uint8	epacal2g;
	uint16	epacal2g_mask;
	uint8	epacal5g;
} phy_papdcal_data_t;

struct phy_papdcal_info {
    phy_papdcal_priv_info_t *priv;
    phy_papdcal_data_t *data;
};

/*
 * PHY type implementation interface.
 *
 * Each PHY type implements the following functionality and registers the functions
 * via a vtbl/ftbl defined below, along with a context 'ctx' pointer.
 */
typedef void phy_type_papdcal_ctx_t;

typedef bool (*phy_type_papdcal_bool_fn_t)(phy_type_papdcal_ctx_t *ctx);
typedef int (*phy_type_papdcal_init_fn_t)(phy_type_papdcal_ctx_t *ctx);
typedef void (*phy_type_papdcal_epa_dpd_set_fn_t)(phy_type_papdcal_ctx_t *ctx, uint8 enab_epa_dpd,
	bool in_2g_band);
typedef int (*phy_type_papdcal_dump_fn_t)(phy_type_papdcal_ctx_t *ctx, struct bcmstrbuf *b);
typedef bool (*phy_type_papdcal_isperratedpden_fn_t) (phy_type_papdcal_ctx_t *ctx);
typedef void (*phy_type_papdcal_perratedpdset_fn_t) (phy_type_papdcal_ctx_t *ctx, bool enable);
typedef int (*phy_type_papdcal_set_uint_fn_t) (phy_type_papdcal_ctx_t *ctx, uint8 var);
typedef int (*phy_type_papdcal_get_var_fn_t) (phy_type_papdcal_ctx_t *ctx, int32 *var);
typedef int (*phy_type_papdcal_set_int_fn_t) (phy_type_papdcal_ctx_t *ctx, int8 var);
typedef int (*phy_type_papdcal_set_int32_fn_t) (phy_type_papdcal_ctx_t *ctx, int32 var);
typedef void (*phy_type_papdcal_void_fn_t) (phy_type_papdcal_ctx_t *ctx);
#ifdef PHY_MDPD
typedef int (*phy_type_papdcal_get_int8_6val_fn_t)(
	phy_type_papdcal_ctx_t *ctx, phy_mdpd_int8_6val_t *var);
typedef int (*phy_type_papdcal_set_int8_6val_fn_t)(
	phy_type_papdcal_ctx_t *ctx, phy_mdpd_int8_6val_t *var);
typedef int (*phy_type_papdcal_get_int8_4val_fn_t)(
	phy_type_papdcal_ctx_t *ctx, phy_mdpd_int8_4val_t *var);
typedef int (*phy_type_papdcal_set_int8_4val_fn_t)(
	phy_type_papdcal_ctx_t *ctx, phy_mdpd_int8_4val_t *var);
typedef int (*phy_type_papdcal_get_int8_3val_fn_t)(
	phy_type_papdcal_ctx_t *ctx, phy_mdpd_int8_3val_t *var);
typedef int (*phy_type_papdcal_set_int8_3val_fn_t)(
	phy_type_papdcal_ctx_t *ctx, phy_mdpd_int8_3val_t *var);
#endif /* PHY_MDPD */
typedef struct {
	phy_type_papdcal_epa_dpd_set_fn_t epa_dpd_set;
	phy_type_papdcal_isperratedpden_fn_t	isperratedpden;
	phy_type_papdcal_perratedpdset_fn_t	perratedpdset;
	phy_type_papdcal_get_var_fn_t get_idx0;
	phy_type_papdcal_get_var_fn_t get_idx1;
	phy_type_papdcal_get_var_fn_t get_idx;
	phy_type_papdcal_set_int32_fn_t set_idx;
	phy_type_papdcal_get_var_fn_t get_bbmult;
	phy_type_papdcal_set_int32_fn_t set_bbmult;
	phy_type_papdcal_get_var_fn_t get_extraepsoffset;
	phy_type_papdcal_set_int32_fn_t set_extraepsoffset;
	phy_type_papdcal_get_var_fn_t get_extraeps_core;
	phy_type_papdcal_set_int32_fn_t set_extraeps_core;
	phy_type_papdcal_get_var_fn_t get_extraepspa1_core;
	phy_type_papdcal_set_int32_fn_t set_extraepspa1_core;
	phy_type_papdcal_get_var_fn_t get_tiagain;
	phy_type_papdcal_set_int32_fn_t set_tiagain;
	phy_type_papdcal_get_var_fn_t get_comp_disable;
	phy_type_papdcal_set_int_fn_t set_comp_disable;
	phy_type_papdcal_get_var_fn_t get_end_epstblidx;
	phy_type_papdcal_set_int32_fn_t set_end_epstblidx;
	phy_type_papdcal_get_var_fn_t get_epstblsel;
	phy_type_papdcal_set_int32_fn_t set_epstblsel;
	phy_type_papdcal_get_var_fn_t get_dump;
	phy_type_papdcal_set_int_fn_t set_dump;
	phy_type_papdcal_set_uint_fn_t set_skip;
	phy_type_papdcal_get_var_fn_t get_skip;
	phy_type_papdcal_get_var_fn_t get_epsreadj;
	phy_type_papdcal_get_var_fn_t get_abort;
	phy_type_papdcal_set_int32_fn_t set_abort;
	phy_type_papdcal_get_var_fn_t get_wbpapd_gctrl;
	phy_type_papdcal_set_int32_fn_t set_wbpapd_gctrl;
	phy_type_papdcal_get_var_fn_t get_wbpapd_multitbl;
	phy_type_papdcal_set_int32_fn_t set_wbpapd_multitbl;
	phy_type_papdcal_get_var_fn_t get_wbpapd_sampcapt;
	phy_type_papdcal_set_int32_fn_t set_wbpapd_sampcapt;
	phy_type_papdcal_get_var_fn_t get_peak_psd_limit;
	phy_type_papdcal_set_int32_fn_t set_peak_psd_limit;
	phy_type_papdcal_get_var_fn_t get_wbpapd_training_bw;
	phy_type_papdcal_set_int32_fn_t set_wbpapd_training_bw;
	phy_type_papdcal_get_var_fn_t get_wbpapd_bm_protect;
	phy_type_papdcal_set_int32_fn_t set_wbpapd_bm_protect;
	phy_type_papdcal_get_var_fn_t get_320mwar;
	phy_type_papdcal_set_int32_fn_t set_320mwar;
	phy_type_papdcal_get_var_fn_t get_papd_bufoffset;
	phy_type_papdcal_set_int32_fn_t set_papd_bufoffset;
	phy_type_papdcal_get_var_fn_t get_wbpapd_refdb;
	phy_type_papdcal_set_int32_fn_t set_wbpapd_refdb;
	phy_type_papdcal_get_var_fn_t get_wbpapd_targetstopidx;
	phy_type_papdcal_set_int32_fn_t set_wbpapd_targetstopidx;
	phy_type_papdcal_get_var_fn_t get_wbpapd_targetpeakrx;
	phy_type_papdcal_set_int32_fn_t set_wbpapd_targetpeakrx;
	phy_type_papdcal_get_var_fn_t get_wbpapd_epssmoothen;
	phy_type_papdcal_set_int32_fn_t set_wbpapd_epssmoothen;
	phy_type_papdcal_get_var_fn_t get_wbpapd_epssmooth_params;
	phy_type_papdcal_set_int32_fn_t set_wbpapd_epssmooth_params;
	phy_type_papdcal_get_var_fn_t get_temp_adjust;
	phy_type_papdcal_set_int32_fn_t set_temp_adjust;
	phy_type_papdcal_bool_fn_t wd_epsreadj;
	phy_type_papdcal_ctx_t *ctx;
#ifdef PHY_MDPD
	phy_type_papdcal_get_var_fn_t get_mdpd_en;
	phy_type_papdcal_get_var_fn_t get_mdpd_en_ovrd;
	phy_type_papdcal_set_int32_fn_t set_mdpd_en_ovrd;
	phy_type_papdcal_get_var_fn_t get_mdpd_num_pwrpt;
	phy_type_papdcal_set_int32_fn_t set_mdpd_num_pwrpt;
	phy_type_papdcal_get_var_fn_t get_mdpd_mode;
	phy_type_papdcal_set_int32_fn_t set_mdpd_mode;
	phy_type_papdcal_get_var_fn_t get_mdpd_rxeqlen;
	phy_type_papdcal_set_int32_fn_t set_mdpd_rxeqlen;
	phy_type_papdcal_get_var_fn_t get_mdpd_blfltmode;
	phy_type_papdcal_set_int32_fn_t set_mdpd_blfltmode;
	phy_type_papdcal_get_var_fn_t get_mdpd_pwrbp_core;
	phy_type_papdcal_set_int32_fn_t set_mdpd_pwrbp_core;
	phy_type_papdcal_get_var_fn_t get_mdpd_calcoremask;
	phy_type_papdcal_set_int32_fn_t set_mdpd_calcoremask;
	phy_type_papdcal_get_var_fn_t get_mdpd_pretrain_perpt;
	phy_type_papdcal_set_int32_fn_t set_mdpd_pretrain_perpt;
	phy_type_papdcal_get_var_fn_t get_mdpd_gctrlidx;
	phy_type_papdcal_set_int32_fn_t set_mdpd_gctrlidx;
	phy_type_papdcal_get_var_fn_t get_mdpd_gctrlen_ovrd;
	phy_type_papdcal_set_int32_fn_t set_mdpd_gctrlen_ovrd;
	phy_type_papdcal_get_var_fn_t get_mdpd_irq_en_ovrd;
	phy_type_papdcal_set_int32_fn_t set_mdpd_irq_en_ovrd;
	phy_type_papdcal_get_var_fn_t get_mdpd_skip_maincal_ovrd;
	phy_type_papdcal_set_int32_fn_t set_mdpd_skip_maincal_ovrd;
	phy_type_papdcal_get_var_fn_t get_mdpd_targetpeakamam;
	phy_type_papdcal_set_int32_fn_t set_mdpd_targetpeakamam;
	phy_type_papdcal_get_var_fn_t get_mdpd_pamode_thres;
	phy_type_papdcal_set_int32_fn_t set_mdpd_pamode_thres;
	phy_type_papdcal_get_var_fn_t get_mdpd_tiagain;
	phy_type_papdcal_set_int32_fn_t set_mdpd_tiagain;
	phy_type_papdcal_get_var_fn_t get_mdpd_deltagain;
	phy_type_papdcal_set_int32_fn_t set_mdpd_deltagain;
	phy_type_papdcal_get_var_fn_t get_mdpd_rxeqlnoise;
	phy_type_papdcal_set_int32_fn_t set_mdpd_rxeqlnoise;
	phy_type_papdcal_get_var_fn_t get_mdpd_rxeql_pretrain_en;
	phy_type_papdcal_set_int32_fn_t set_mdpd_rxeql_pretrain_en;
	phy_type_papdcal_get_var_fn_t get_mdpd_post_cal_en;
	phy_type_papdcal_set_int32_fn_t set_mdpd_post_cal_en;
	phy_type_papdcal_get_var_fn_t get_postfarrow_spb_en;
	phy_type_papdcal_set_int32_fn_t set_postfarrow_spb_en;
	phy_type_papdcal_get_var_fn_t get_mdpd_pstx;
	phy_type_papdcal_set_int32_fn_t set_mdpd_pstx;
	phy_type_papdcal_get_var_fn_t get_mdpd_wf_mode;
	phy_type_papdcal_set_int32_fn_t set_mdpd_wf_mode;
	phy_type_papdcal_get_var_fn_t get_mdpd_debooststart;
	phy_type_papdcal_set_int32_fn_t set_mdpd_debooststart;
	phy_type_papdcal_get_int8_6val_fn_t get_mdpd_calidx;
	phy_type_papdcal_set_int8_6val_fn_t set_mdpd_calidx;
	phy_type_papdcal_get_int8_6val_fn_t get_mdpd_lp_attn;
	phy_type_papdcal_set_int8_6val_fn_t set_mdpd_lp_attn;
	phy_type_papdcal_get_int8_6val_fn_t get_mdpd_pretrain_calidx;
	phy_type_papdcal_set_int8_6val_fn_t set_mdpd_pretrain_calidx;
	phy_type_papdcal_get_int8_6val_fn_t get_mdpd_pretrain_tiagain;
	phy_type_papdcal_set_int8_6val_fn_t set_mdpd_pretrain_tiagain;
	phy_type_papdcal_get_int8_6val_fn_t get_mdpd_z2thresh;
	phy_type_papdcal_set_int8_6val_fn_t set_mdpd_z2thresh;
	phy_type_papdcal_get_int8_6val_fn_t get_mdpd_z3thresh;
	phy_type_papdcal_set_int8_6val_fn_t set_mdpd_z3thresh;
	phy_type_papdcal_get_int8_6val_fn_t get_mdpd_pwrbpidx;
	phy_type_papdcal_set_int8_6val_fn_t set_mdpd_pwrbpidx;
	phy_type_papdcal_get_int8_6val_fn_t get_mdpd_pwrbp_mode;
	phy_type_papdcal_set_int8_6val_fn_t set_mdpd_pwrbp_mode;
	phy_type_papdcal_get_var_fn_t get_mdpd_gain_drift_ovrd;
	phy_type_papdcal_set_int32_fn_t set_mdpd_gain_drift_ovrd;
	phy_type_papdcal_get_int8_4val_fn_t get_mdpd_baseindex_factor;
	phy_type_papdcal_set_int8_4val_fn_t set_mdpd_baseindex_factor;
	phy_type_papdcal_get_int8_4val_fn_t get_mdpd_gaindroop_degree;
	phy_type_papdcal_set_int8_4val_fn_t set_mdpd_gaindroop_degree;
	phy_type_papdcal_get_int8_3val_fn_t get_mdpd_align_rxeql_fsm;
	phy_type_papdcal_set_int8_3val_fn_t set_mdpd_align_rxeql_fsm;
	phy_type_papdcal_get_var_fn_t get_mdpd_gain_drift_readj;
#endif /* PHY_MDPD */
} phy_type_papdcal_fns_t;

/*
 * Register/unregister PHY type implementation to the papdcal module.
 * It returns BCME_XXXX.
 */
int phy_papdcal_register_impl(phy_papdcal_info_t *cmn_info, phy_type_papdcal_fns_t *fns);
void phy_papdcal_unregister_impl(phy_papdcal_info_t *cmn_info);

#endif /* _phy_type_papdcal_h_ */
