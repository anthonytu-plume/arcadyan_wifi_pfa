/*
 * TxPowerCtrl module internal interface (to PHY specific implementations).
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
 * $Id: phy_type_tpc.h 877989 2026-08-26 01:55:44Z $
 */

#ifndef _phy_type_tpc_h_
#define _phy_type_tpc_h_

#include <typedefs.h>
#include <bcmutils.h>
#include <phy_tpc_api.h>
#include <phy_tpc.h>
#include "phy_tpc_st.h"

typedef struct phy_tpc_priv_info phy_tpc_priv_info_t;

typedef struct phy_tpc_config_info {
	uint16	bphy_scale; /* force bphy_scale register */
	int8	cckpwroffset[PHY_CORE_MAX];	/* cck power offset */
	/* pdet_range_id */
	uint8	srom_2g_pdrange_id;
	uint8	srom_5g_pdrange_id;
	/* Init base index */
	uint8	initbaseidx2govrval;
	uint8	initbaseidx5govrval;
	/* 2 range tssi */
	bool	srom_tworangetssi2g;
	bool	srom_tworangetssi5g;
} phy_tpc_config_info_t;

typedef struct phy_tpc_data {
	phy_tpc_config_info_t *cfg;
	ppr_ru_t *ru_tx_power_offset; /* RU ppr offset */
	/* ptr to RL/BL power offsets as ucode ULTPC input */
	ppr_ru_offset_t* ru_pwroffset;
	uint32	base_index_init_invalid_frame_cnt;
	int16	radiopwr_override; /* phy PWR_CTL override, -1=default */
	int8	deltapwrdamp;
	int8	tx_pwr_ctrl_damping_en;
	int8	tx_user_target;
	int8	txpwr_max_boardlim_percore[PHY_CORE_MAX];
	int8    adjusted_pwr_cap[PHY_CORE_MAX];
	uint8	base_index_init[PHY_CORE_MAX];
	uint8	base_index_cck_init[PHY_CORE_MAX];
	uint8	txpwr_percent; /* power output percentage */
	uint8	txpwr_percent_allrate; /* power output percentage for all rate */
	uint8	curpower_display_core;
#if defined(WL_MU_TX) && defined(WLPHYDSP)
	uint32	tot_mu_frame_cnt;
	uint8	tpc_wd_cnt;
	uint8   txpwr_baseindex;
	uint16  tpc_TSSISensLmt;
	uint8   mutpc_mode;
	bool    tpc_freeze;
#endif
	bool	ovrinitbaseidx;
	bool	txpwroverride; /* override */
	bool	txpwroverrideset; /* override */
	bool	txpwrnegative;
	bool	phy_ultpc_ppr_dis; /* override */
	/* CLM HE RU TX power Limits */
	/* ptr to ppr opaque structure for holding RU CLM power limits */
	ppr_ru_t *clm_ru_txpwr_limit;
	/* ptr to ppr opaque structure for holding RU Board power limits */
	ppr_ru_t *board_ru_txpwr_limit;
	/* ptr to ppr opaque structure for holding  RU Tgt power limits */
	ppr_ru_t *tgt_ru_txpwr_limit;
	uint8	dual_pa_mcsth[5]; /* pktbw20, 40, 80, 160, 320 */
} phy_tpc_data_t;

struct phy_tpc_info {
	phy_tpc_priv_info_t *priv;
	phy_tpc_data_t *data;
	int bandtype;
};

/*
 * PHY type implementation interface.
 *
 * Each PHY type implements the following functionality and registers the functions
 * via a vtbl/ftbl defined below, along with a context 'ctx' pointer.
 */
typedef void phy_type_tpc_ctx_t;

typedef int (*phy_type_tpc_init_fn_t)(phy_type_tpc_ctx_t *ctx);
typedef void (*phy_type_tpc_update_olpc_cal_fn_t)(phy_type_tpc_ctx_t *ctx, bool set, bool dbg);
typedef void (*phy_type_tpc_recalc_fn_t)(phy_type_tpc_ctx_t *ctx);
typedef void (*phy_type_tpc_recalc_target_fn_t)(phy_type_tpc_ctx_t *ctx, ppr_t *tx_pwr_target,
    ppr_t *srom_max_txpwr, ppr_t *reg_txpwr_limit, ppr_t *txpwr_targets, ppr_t *npca_reg);
typedef void (*phy_type_tpc_sromlimit_get_fn_t)(phy_type_tpc_ctx_t *ctx, chanspec_t chanspec,
    ppr_t *max_pwr, uint8 core);
typedef void (*phy_type_tpc_fn_t)(phy_type_tpc_ctx_t *ctx);
typedef bool (*phy_type_tpc_bool_fn_t)(phy_type_tpc_ctx_t *ctx);
typedef void (*phy_type_tpc_set_fn_t)(phy_type_tpc_ctx_t *ctx, ppr_t *reg_pwr);
typedef void (*phy_type_tpc_set_flags_fn_t)(phy_type_tpc_ctx_t *ctx, phy_tx_power_t *power);
typedef void (*phy_type_tpc_set_max_fn_t)(phy_type_tpc_ctx_t *ctx, phy_tx_power_t *power);
typedef int (*phy_type_tpc_dump_fn_t)(phy_type_tpc_ctx_t *ctx, struct bcmstrbuf *b);
typedef int (*phy_type_tpc_txcorepwroffset_fn_t)(phy_type_tpc_ctx_t *ctx,
	struct phy_txcore_pwr_offsets*);
typedef void (*phy_type_tpc_set_avvmid_fn_t)(phy_type_tpc_ctx_t *ctx,
	wlc_phy_avvmid_txcal_t *avvmidinfo, bool set);
typedef int (*phy_type_tpc_pavars_fn_t)(phy_type_tpc_ctx_t *ctx, void* a, void* p);
typedef int (*phy_type_tpc_txpower_get_instant_fn_t)(phy_type_tpc_ctx_t *ctx, void *pwr);
typedef int (*phy_type_tpc_txpower_get_instant_percore_fn_t)(phy_type_tpc_ctx_t *ctx, void *pwr);
typedef int8 (*phy_type_tpc_get_maxtxpwr_lowlimit_fn_t)(phy_type_tpc_ctx_t *ctx);
typedef phy_crash_reason_t (*phy_type_tpc_health_check_baseindex_fn_t)(phy_type_tpc_ctx_t *ctx);
typedef int (*phy_type_tpc_get_est_pout_fn_t)(phy_type_tpc_ctx_t *ctx,
	uint8* est_Pout, uint8* est_Pout_adj, uint8* est_Pout_cck, uint8* pamode);
#ifdef WL11AX
typedef int (*phy_type_tpc_get_txctrl_mu_fn_t)(phy_type_tpc_ctx_t *ctx,
	phy_txctrl_info_t* txctrl_info);
#endif /* WL11AX */
typedef int (*phy_type_tpc_txbackoff_set_fn_t)(phy_type_tpc_ctx_t *ctx, int16 txpwrbo);

#ifdef POWER_LIMITS_PRECALC
struct phy_hwppr_reg_cache; /* defined in wlc_phy_int.h */
/*
 * BUG-5/6/7 fix + TODO-1: replay HWPPR BL/RL/NPCA tables from cache or
 * recompute and capture.  cache points to snapshot->hwppr_reg_cache;
 * on valid hit the addr/val burst is replayed; on miss the full table
 * build runs once and the writes are captured into cache.
 */
typedef void (*phy_type_tpc_hwppr_update_cached_fn_t)(phy_type_tpc_ctx_t *ctx,
	ppr_t *reg_rl, ppr_t *npca_reg, chanspec_t chanspec,
	struct phy_hwppr_reg_cache *cache);
/*
 * Pattern 2 fix: capture the HWPPR snapshot from settled D11 obj-memory right
 * after a lazy-cache entry is added, before the shm_only MISS path runs builders
 * that can leave hardware fill entries in a transient state during capture_table.
 */
typedef void (*phy_type_tpc_hwppr_prime_lazy_fn_t)(phy_type_tpc_ctx_t *ctx,
	chanspec_t chanspec, struct phy_hwppr_reg_cache *cache);
#endif /* POWER_LIMITS_PRECALC */

typedef struct {
	/* get TX core power offset */
	phy_type_tpc_txcorepwroffset_fn_t txcorepwroffsetget;
	/* set TX core power offset */
	phy_type_tpc_txcorepwroffset_fn_t txcorepwroffsetset;
	/* init module including h/w */
	phy_type_tpc_init_fn_t init;
	/* update cal */
	phy_type_tpc_update_olpc_cal_fn_t update_cal;
	/* set avvmid */
	phy_type_tpc_set_avvmid_fn_t set_avvmid;
	/* recalc target txpwr & apply to h/w */
	phy_type_tpc_recalc_fn_t recalc;
	/* recalc target txpwr - bigger outer function */
	phy_type_tpc_recalc_target_fn_t recalc_target;
	/* get SROM limit */
	phy_type_tpc_sromlimit_get_fn_t get_sromlimit;
	/* tx power ipa upd */
	phy_type_tpc_fn_t ipa_upd;
	/* get hardware control */
	phy_type_tpc_bool_fn_t get_hwctrl;
	/* set txpwr */
	phy_type_tpc_set_fn_t set;
	/* set power flags */
	phy_type_tpc_set_flags_fn_t setflags;
	/* set max target power */
	phy_type_tpc_set_max_fn_t setmax;
	/* set  pavars */
	phy_type_tpc_pavars_fn_t set_pavars;
	/* get  pavars */
	phy_type_tpc_pavars_fn_t get_pavars;
	/* get current pwr */
	phy_type_tpc_txpower_get_instant_fn_t txpower_get_instant;
	/* get current per core pwr */
	phy_type_tpc_txpower_get_instant_percore_fn_t txpower_get_instant_percore;
	/* get maxpower low limit */
	phy_type_tpc_get_maxtxpwr_lowlimit_fn_t get_maxtxpwr_lowlimit;
	/* health check base index */
	phy_type_tpc_health_check_baseindex_fn_t baseindex;
	/* get_est_pout */
	phy_type_tpc_get_est_pout_fn_t get_est_pout;
#ifdef WL11AX
	/* get_txctrl_mu */
	phy_type_tpc_get_txctrl_mu_fn_t get_txctrl_mu;
#endif /* WL11AX */
#ifdef POWER_LIMITS_PRECALC
	/* BUG-5/6/7 fix: replay HWPPR tables from cached PPRs */
	phy_type_tpc_hwppr_update_cached_fn_t hwppr_update_cached;
	/* Pattern 2 fix: prime snapshot from settled D11 after lazy-cache add */
	phy_type_tpc_hwppr_prime_lazy_fn_t hwppr_prime_lazy;
#endif /* POWER_LIMITS_PRECALC */
	/* context */
	phy_type_tpc_ctx_t *ctx;
} phy_type_tpc_fns_t;

/*
 * Register/unregister PHY type implementation to the TxPowerCtrl module.
 * It returns BCME_XXXX.
 */
int phy_tpc_register_impl(phy_tpc_info_t *mi, phy_type_tpc_fns_t *fns);
void phy_tpc_unregister_impl(phy_tpc_info_t *mi);

#endif /* _phy_type_tpc_h_ */
