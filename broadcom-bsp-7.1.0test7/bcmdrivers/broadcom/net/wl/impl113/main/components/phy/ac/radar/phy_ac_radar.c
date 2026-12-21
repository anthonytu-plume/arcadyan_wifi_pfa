/*
 * ACPHY RadarDetect module implementation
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
 * $Id: phy_ac_radar.c 879755 2026-09-30 07:46:11Z $
 */

#include <typedefs.h>
#include <bcmdefs.h>
#include <phy_dbg.h>
#include <phy_mem.h>
#include "phy_type_radar.h"
#include "phy_radar_shared.h"
#include <phy_ac.h>
#include <phy_ac_radar.h>
#include <phy_utils_reg.h>
#include <phy_utils_var.h>
#include <phy_rstr.h>
#include <wlc_phyreg_ac.h>
#include <phy_ac_info.h>

/* module private states */
struct phy_ac_radar_info {
	phy_info_t *pi;
	phy_ac_info_t *aci;
	phy_radar_info_t *ri;
};

/* local functions */
static int phy_ac_radar_init(phy_type_radar_ctx_t *ctx, bool on);
static uint8 phy_ac_radar_run(phy_type_radar_ctx_t *ctx,
	radar_detected_info_t *radar_detected, bool sec_pll);
static void phy_radar_init_st(phy_info_t *pi, phy_radar_st_t *st);
static int phy_ac_radar_set_thresholds(phy_type_radar_ctx_t *ctx, wl_radar_thr_t *thresholds);
static void phy_ac_radar_tuning_reset(phy_type_radar_ctx_t *ctx);
static void phy_ac_radar_phyreg_init_11be(phy_info_t *pi, uint16 bw_idx);
static void phy_ac_radar_phyreg_init_11bn(phy_info_t *pi, uint16 bw_idx);
static int32 phy_ac_radar_setget_txblanking(phy_type_radar_ctx_t *ctx, bool setget, bool on);
static uint16 phy_ac_radar_txblanked(phy_type_radar_ctx_t *ctx);
static int32 phy_ac_radar_setget_txblanking_counter_en(phy_type_radar_ctx_t *ctx, bool setget,
	bool on);

/* Register/unregister ACPHY specific implementation to common layer. */
phy_ac_radar_info_t *
BCMATTACHFN(phy_ac_radar_register_impl)(phy_info_t *pi, phy_ac_info_t *aci, phy_radar_info_t *ri)
{
	phy_ac_radar_info_t *info;
	phy_type_radar_fns_t fns;
	phy_radar_st_t *st;

	PHY_TRACE(("%s\n", __FUNCTION__));

	STATIC_ASSERT(sizeof(aci->radarbuf) >= sizeof(phy_ac_radar_info_t));
	info = (phy_ac_radar_info_t *)aci->radarbuf;
	info->pi = pi;
	info->aci = aci;
	info->ri = ri;

	/* Register PHY type specific implementation */
	bzero(&fns, sizeof(fns));
	fns.init = phy_ac_radar_init;
	fns.run = phy_ac_radar_run;
	fns.set_thresholds = phy_ac_radar_set_thresholds;
	fns.reset = phy_ac_radar_tuning_reset;
	fns.txblanking_ena = phy_ac_radar_setget_txblanking;
	fns.txblanked = phy_ac_radar_txblanked;
	fns.txblanking_counter_en = phy_ac_radar_setget_txblanking_counter_en;
	fns.ctx = info;

	if (phy_radar_register_impl(ri, &fns) != BCME_OK) {
		PHY_ERROR(("%s: phy_radar_register_impl failed\n", __FUNCTION__));
		goto fail;
	}

	/* init radar states */
	st = phy_radar_get_st(ri);
	ASSERT(st != NULL);

	phy_radar_init_st(pi, st);
	if (PHY_SUPPORT_SCANCORE(pi)) {
		if (!(st->radar_work_lp_sc =
				(radar_lp_info_t *)phy_malloc(pi, sizeof(radar_lp_info_t)))) {
			PHY_ERROR(("%s: phy_malloc failed\n", __FUNCTION__));
			goto fail;
		}
		if (!(st->radar_status_sc =
				(wl_radar_status_t *)phy_malloc(pi, sizeof(wl_radar_status_t)))) {
			PHY_ERROR(("%s: phy_malloc failed\n", __FUNCTION__));
			goto fail;
		}
	}
	return info;

fail:
	phy_ac_radar_unregister_impl(info);

	return NULL;
}

void
BCMATTACHFN(phy_ac_radar_unregister_impl)(phy_ac_radar_info_t *info)
{
	phy_info_t *pi;
	phy_radar_info_t *ri;
	phy_radar_st_t *st;

	if (info == NULL) {
		return;
	}

	pi = info->pi;
	ri = info->ri;

	PHY_TRACE(("%s\n", __FUNCTION__));

	if (PHY_SUPPORT_SCANCORE(pi)) {
		st = phy_radar_get_st(ri);
		if (st->radar_work_lp_sc != NULL)
			phy_mfree(pi, st->radar_work_lp_sc, sizeof(radar_lp_info_t));
		if (st->radar_status_sc != NULL)
			phy_mfree(pi, st->radar_status_sc, sizeof(wl_radar_status_t));
	}
	phy_radar_unregister_impl(ri);
}

static const wl_radar_thr_t BCMATTACHDATA(wlc_phy_radar_thresh_acphy_2cores) = {
	WL_RADAR_THR_VERSION,
	0x6a8, 0x30, 0x6a8, 0x30, 0x6a8, 0x30, 0x6a8, 0x30, 0x6a8, 0x30, 0x6a8, 0x30,
	0x6c8, 0x30, 0x6d0, 0x30
};

static const wl_radar_thr_t BCMATTACHDATA(wlc_phy_radar_thresh_acphy_1core) = {
	WL_RADAR_THR_VERSION,
	0x6a8, 0x30, 0x6a8, 0x30, 0x6a8, 0x30, 0x6a8, 0x30, 0x6a8, 0x30, 0x6a8, 0x30,
	0x6b8, 0x30, 0x6b0, 0x30
};

static const wl_radar_thr_t BCMATTACHDATA(wlc_phy_radar_thresh_axphy_6716) = {
	WL_RADAR_THR_VERSION,
	0x6b4, 0x20, 0x6b8, 0x20, 0x6b0, 0x20, 0x6bc, 0x20, 0x6c0, 0x20, 0x6b0, 0x20,
	0x6b0, 0x20, 0x6b4, 0x20,
};

static const wl_radar_thr_t BCMATTACHDATA(wlc_phy_radar_thresh_axphy_6765_6764) = {
	WL_RADAR_THR_VERSION,
	0x6ac, 0x20, 0x6a8, 0x20, 0x6a4, 0x20, 0x6a8, 0x20, 0x6a8, 0x20, 0x6a4, 0x20,
	0x6ac, 0x20, 0x6b0, 0x20,
};

// FIXME6766: Need to revisit as it tentatively copied from 6716
static const wl_radar_thr_t BCMATTACHDATA(wlc_phy_radar_thresh_axphy_6766) = {
	WL_RADAR_THR_VERSION,
	0x6b4, 0x20, 0x6b8, 0x20, 0x6b0, 0x20, 0x6bc, 0x20, 0x6c0, 0x20, 0x6b0, 0x20,
	0x6ac, 0x20, 0x6b4, 0x20,
};

static const wl_radar_thr_t BCMATTACHDATA(wlc_phy_radar_thresh_axphy_6718) = {
	WL_RADAR_THR_VERSION,
	0x6bc, 0x20, 0x6bc, 0x20, 0x6ac, 0x20, 0x6bc, 0x20, 0x6b8, 0x20, 0x6ac, 0x20,
	0x6ac, 0x20, 0x6a8, 0x20,
};

static const wl_radar_thr_t BCMATTACHDATA(wlc_phy_radar_thresh_axphy_6719B0) = {
	WL_RADAR_THR_VERSION,
	0x6c4, 0x20, 0x6c0, 0x20, 0x6b4, 0x20, 0x6c4, 0x20, 0x6c4, 0x20, 0x6b8, 0x20,
	0x6b0, 0x20, 0x6b4, 0x20,
};

static const wl_radar_thr_t BCMATTACHDATA(wlc_phy_radar_thresh_axphy_6776A0) = {
	WL_RADAR_THR_VERSION,
	0x6bc, 0x20, 0x6b8, 0x20, 0x6b8, 0x20, 0x6bc, 0x20, 0x6c0, 0x20, 0x6b8, 0x20,
	0x6b0, 0x20, 0x6b0, 0x20,
};

static const wl_radar_thr2_t BCMATTACHDATA(wlc_phy_radar_thresh2_acphy) = {
	WL_RADAR_THR_VERSION,
	0x6b4, 0x30, 0x6b4, 0x30, 0x6b4, 0x30, 0x6b4, 0x30, 0x6b4, 0x30, 0x6b8, 0x30,
	0x6b4, 0x30, 0x6b4, 0x30, //radar threshold for plus1 core
	0xa, 0xa, 0xa, 0x258, 0x258, 0x258, 0x258, 0x5120, 0x258,
	0x8, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0xb7f4
	// fc_varth_sb = 0xa, fc_varth_bin5_sb = 0xa
	// notradar_enb = 0xa, [3]: normal core lp, [2]: normal core non-lp
	// [1]: scan core lp, [0]: scan core non-lp
	// max_notradar_lp = 0x258, max_notradar = 0x258
	// max_notradar_lp_sc = 0x258, max_notradar_sc = 0x258
	// highpow_war_enb = 0x5120, [15]: upper bw20 chirp relax for the whole
	// 20MHz band instead of just upper band edge(chirp_relax_lv2 == TRUE)
	// [14]: fc variation check on/off, [13]: chirp check on/off
	// [12:10]: csect_single_lp_decr, [9:7]: bad chirp count skip limit
	// [6:4]: good_chirp_tollerance, [3:2]: null
	// [1]: chirp criterion on/off, [0]: highpow WAR
	// highpow_sp_ratio = 0x258, [15:0] max_pw_p1c, pw criterion for short pulse
	// fm_chk_opt = 0x8, [3]: ETSI4 absolute fm check, [2]: fm variation check
	// [1]: absolute fm check, [0]: fm check debug mode
	// fm_chk_pw = 0x0, [15:8]: fm_chk_pw_thrs1, [7:0]: fm_chk_pw_thrs2
	// fm_var_chk_pw = 0, fm_thresh_sp1 = 0, fm_thresh_sp2 = 0, fm_thresh_sp3 = 0
	// fm_thresh_etsi4 = 0, fm_thresh_p1c = 0, fm_tol_div = 0, lp_tune_p1c = 0
	// lp_tune_p1c = 0, [31:20]: min_pw_lp for p1c, [19:16]: fm_tol_lp for p1c,
	// [15:8]: pw_tol_lp for p1c, [7:0] min_fm_lp for p1c
	// tune_cmn = 0xb7f4, [31:16]: null, [15:8]: min_fm_cmn for p1c, [7:0]: min_fm_cmn
};

static const wl_radar_thr2_t BCMATTACHDATA(wlc_phy_radar_thresh2_axphy_6716) = {
	WL_RADAR_THR_VERSION,
	0x6bc, 0x20, 0x6bc, 0x20, 0x6b8, 0x20, 0x6b4, 0x20, 0x6b0, 0x20, 0x6b4, 0x20,
	0x6b0, 0x20, 0x6b4, 0x20, 0xa, 0xa, 0xa, 0x258, 0x258, 0x258, 0x258, 0x5120, 0x258,
	0xe, 0x2850, 0x19, 0x0, 0xa, 0x3c, 0xf0, 0xfffb, 0x5, 0x3c0119f4, 0x1e
};

static const wl_radar_thr2_t BCMATTACHDATA(wlc_phy_radar_thresh2_axphy_6765_6764) = {
	WL_RADAR_THR_VERSION,
	0x6b8, 0x20, 0x6b8, 0x20, 0x6bc, 0x20, 0x6bc, 0x20, 0x6c0, 0x20, 0x6bc, 0x20,
	0x6b8, 0x20, 0x6b4, 0x20, 0xa, 0xa, 0xa, 0x258, 0x258, 0x258, 0x258, 0x5120, 0x258,
	0xe, 0x2850, 0x19, 0x0, 0xa, 0x3c, 0xf0, 0xfffb, 0x5, 0x3c0119f4, 0x32
};

static const wl_radar_thr2_t BCMATTACHDATA(wlc_phy_radar_thresh2_axphy_6766) = {
	WL_RADAR_THR_VERSION,
	0x6bc, 0x20, 0x6b8, 0x20, 0x6b8, 0x20, 0x6b0, 0x20, 0x6b0, 0x20, 0x6b4, 0x20,
	0x6b8, 0x20, 0x6b4, 0x20, 0xa, 0xa, 0xa, 0x258, 0x258, 0x258, 0x258, 0x5120, 0x258,
	0xe, 0x2850, 0x19, 0x0, 0x5, 0x14, 0xf0, 0xfffb, 0x5, 0x258119f4, 0x2505
};

static const wl_radar_thr2_t BCMATTACHDATA(wlc_phy_radar_thresh2_axphy_6718) = {
	WL_RADAR_THR_VERSION,
	0x6b0, 0x20, 0x6b0, 0x20, 0x6a4, 0x20, 0x6b4, 0x20, 0x6b8, 0x20, 0x6ac, 0x20,
	0x6a0, 0x20, 0x6a4, 0x20, 0xa, 0xa, 0xa, 0x258, 0x258, 0x258, 0x258, 0x5120, 0x258,
	0xe, 0x2850, 0x19, 0x0, 0xa, 0x3c, 0xf0, 0xfffb, 0x5, 0x384119f4, 0x50a
};

static const wl_radar_thr2_t BCMATTACHDATA(wlc_phy_radar_thresh2_axphy_6719_skyworks) = {
	WL_RADAR_THR_VERSION,
	0x6b4, 0x20, 0x6c0, 0x20, 0x6b4, 0x20, 0x6c0, 0x20, 0x6c0, 0x20, 0x6b4, 0x20,
	0x6b4, 0x20, 0x6b4, 0x20, 0xa, 0xa, 0xa, 0x258, 0x258, 0x258, 0x258, 0x5120, 0x258,
	0xe, 0x2850, 0x19, 0x0, 0xa, 0x3c, 0xf0, 0xfffb, 0x5, 0x3c0119f4, 0xf4f4
};

static const wl_radar_thr2_t BCMATTACHDATA(wlc_phy_radar_thresh2_axphy_6719_wsd) = {
	WL_RADAR_THR_VERSION,
	0x6b4, 0x20, 0x6c0, 0x20, 0x6b4, 0x20, 0x6b8, 0x20, 0x6b8, 0x20, 0x6b4, 0x20,
	0x6b4, 0x20, 0x6b4, 0x20, 0xa, 0xa, 0xa, 0x258, 0x258, 0x258, 0x258, 0x5120, 0x258,
	0xe, 0x2850, 0x19, 0x0, 0xa, 0x3c, 0xf0, 0xfffb, 0x5, 0x3c0119f4, 0xf4f4
};

static const wl_radar_thr2_t BCMATTACHDATA(wlc_phy_radar_thresh2_axphy_6776A0) = {
	WL_RADAR_THR_VERSION,
	0x6ac, 0x20, 0x6b0, 0x20, 0x6a4, 0x20, 0x6ac, 0x20, 0x6ac, 0x20, 0x6a0, 0x20,
	0x6b0, 0x20, 0x6b0, 0x20, 0xa, 0xa, 0xa, 0x258, 0x258, 0x258, 0x258, 0x5120, 0x258,
	0xe, 0x2850, 0x19, 0x0, 0xa, 0x3c, 0xf0, 0xfffb, 0x5, 0x3c0119f4, 0xf4f4
};

/* Set individual fm threshold in below three pw regions:
 * Region 1: pw < fm_chk_pw_thrs1; Region 2: fm_chk_pw_thrs1 < pw < fm_chk_pw_thrs2;
 * Region 3: fm_chk_pw_thrs2 < pw; Field Description: fmthrs_20_rgn1, fmthrs_20_rgn2,
 * fmthrs_20_rgn3, fmthrs_40_rgn1, fmthrs_40_rgn2, fmthrs_40_rgn3, fmthrs_80_rgn1,
 * fmthrs_80_rgn2, fmthrs_80_rgn3, fmthrs_160_rgn1, fmthrs_160_rgn2, fmthrs_160_rgn3
 */
static const uint16 fm_thrs_sp[] = {0, 15, 60, 0, 170, 255, 30, 250, 255, 10, 250, 255};
static const uint16 fm_thrs_sp_rev133[] = {0, 10, 60, 0, 10, 80, 0, 0, 100, 0, 10, 130};
static const uint16 fm_thrs_sp_rev134_138[] = {0, 10, 60, 0, 10, 80, 0, 0, 100, 0, 10, 130};
static const uint16 fm_thrs_sp_rev135[] = {0, 5, 20, 0, 10, 30, 0, 0, 100, 0, 10, 130};
static const uint16 fm_thrs_sp_rev139[] = {0, 10, 30, 0, 10, 50, 0, 10, 50, 0, 10, 130};
static const uint16 fm_thrs_sp_6719_5G[] = {0, 10, 60, 0, 10, 80, 0, 0, 100, 0, 10, 130};
static const uint16 fm_thrs_sp_6776_5G[] = {0, 10, 60, 0, 10, 80, 0, 10, 100, 0, 10, 130};

static void
BCMATTACHFN(phy_radar_init_st)(phy_info_t *pi, phy_radar_st_t *st)
{
	PHY_TRACE(("%s\n", __FUNCTION__));

	/* fem_id = 0(SKY Linear), 1(WSD), 2(SKY HP), 5(SKY MP) */
	st->rparams.fem_id_5g = (int8)getintvararray(PHY_VARS(pi), rstr_fem_id, 1);

	/* set radar thresholds for normal core detection */
	if (ACMAJORREV_133(pi->pubpi->phy_rev)) {
		st->rparams.radar_thrs = wlc_phy_radar_thresh_axphy_6716;
	} else if (ACMAJORREV_134_138(pi->pubpi->phy_rev)) {
		st->rparams.radar_thrs = wlc_phy_radar_thresh_axphy_6765_6764;
	} else if (ACMAJORREV_135(pi->pubpi->phy_rev)) {
		st->rparams.radar_thrs = wlc_phy_radar_thresh_axphy_6766;
	} else if (ACMAJORREV_139_149(pi->pubpi->phy_rev)) {
		st->rparams.radar_thrs = wlc_phy_radar_thresh_axphy_6718;
	} else if (IS_6719B0(pi) || IS_6719C0(pi)) {
		st->rparams.radar_thrs = wlc_phy_radar_thresh_axphy_6719B0;
	} else if (IS_67765GA0(pi)) {
		st->rparams.radar_thrs = wlc_phy_radar_thresh_axphy_6776A0;
	} else {
		st->rparams.radar_thrs = (GET_RDR_NANTENNAS(pi) == 1) ?
			wlc_phy_radar_thresh_acphy_1core: wlc_phy_radar_thresh_acphy_2cores;
	}

	/* set radar thresholds for plus1 core detection */
	if (ACMAJORREV_133(pi->pubpi->phy_rev)) {
		st->rparams.radar_thrs2 = wlc_phy_radar_thresh2_axphy_6716;
	} else if (ACMAJORREV_134_138(pi->pubpi->phy_rev)) {
		st->rparams.radar_thrs2 = wlc_phy_radar_thresh2_axphy_6765_6764;
	} else if (ACMAJORREV_135(pi->pubpi->phy_rev)) {
		st->rparams.radar_thrs2 = wlc_phy_radar_thresh2_axphy_6766;
	} else if (ACMAJORREV_139_149(pi->pubpi->phy_rev)) {
		st->rparams.radar_thrs2 = wlc_phy_radar_thresh2_axphy_6718;
	} else if (IS_6719B0(pi) || IS_6719C0(pi)) {
		if (st->rparams.fem_id_5g == 1)
			st->rparams.radar_thrs2 = wlc_phy_radar_thresh2_axphy_6719_wsd;
		else
			st->rparams.radar_thrs2 = wlc_phy_radar_thresh2_axphy_6719_skyworks;
	} else if (IS_67765GA0(pi)) {
		st->rparams.radar_thrs2 = wlc_phy_radar_thresh2_axphy_6776A0;
	} else {
		st->rparams.radar_thrs2 = wlc_phy_radar_thresh2_acphy;
	}

	/* 20Mhz channel radar params */
	st->rparams.min_deltat_lp = 19000;	/* 1e-3*20e6 - small error	*/
	st->rparams.max_deltat_lp = 84000;	/* 2*2e-3*20e6 + small error	*/
	st->rparams.radar_args.nskip_rst_lp = 2;
	st->rparams.radar_args.min_burst_intv_lp = 12000000;
	st->rparams.radar_args.max_burst_intv_lp = 90000000;
	st->rparams.radar_args.quant = 16;
	st->rparams.radar_args.ncontig = 64496; /* 0xfbf0; */
	/* ncontig[15:13] = JP2_1, JP4 npulses
	 * ncontig[12:10] = JP1_2_JP2_3 npulses
	 * ncontig[9:6] = EU-t4 fm tol
	 * ncontig[5:0] = max detection index
	 */
	st->rparams.radar_args.max_pw = 690;  /* 30us + 15% */
	st->rparams.radar_args.thresh0 = st->rparams.radar_thrs.thresh0_20_lo;
	st->rparams.radar_args.thresh1 = st->rparams.radar_thrs.thresh1_20_lo;
	st->rparams.radar_args.thresh0_sc = st->rparams.radar_thrs2.thresh0_sc_20_lo;
	st->rparams.radar_args.thresh1_sc = st->rparams.radar_thrs2.thresh1_sc_20_lo;
	st->rparams.radar_args.fmdemodcfg = 0x7f09;
	st->rparams.radar_args.autocorr = 0x1900;
	/* autocorr[15:5] = PRI var check for stagger radar */
	/* autocorr[4:0] = null */
	st->rparams.radar_args.st_level_time = 0x8258; /* used to check if pw > 30us */
	/* st_level_time[15:12] = 2^x-1 as FMOFFSET for normal cores */
	/* st_level_time[11:0] = max_pw, pw criterion for short pluse noise filter */
	st->rparams.radar_args.min_pw = 0;
	st->rparams.radar_args.max_pw_tol = 12;
	st->rparams.radar_args.npulses = PHY_LESI_ON(pi) ? 6 : 7;
	st->rparams.radar_args.npulses_lp = PHY_LESI_ON(pi) ? 9 : 10;

	if (ACMAJORREV_134_138(pi->pubpi->phy_rev)) {
		st->rparams.radar_args.t2_min = 26432;	/* 0x6740 */
	} else if (ACMAJORREV_135(pi->pubpi->phy_rev)) {
		st->rparams.radar_args.t2_min = 27464;	/* 0x6b48 */
	} else if (ACMAJORREV_139_149(pi->pubpi->phy_rev)) {
		st->rparams.radar_args.t2_min = 27464;	/* 0x6b48 */
	} else {
		st->rparams.radar_args.t2_min = 26436;	/* 0x6744 */
	}
	/* t2_min[15:12] = x; if n_non_single >= x && lp_length >
	 * npulses_lp => bin5 detected
	 * t2_min[11:10] = # times combining adjacent pulses on normal cores < min_pw_lp
	 * t2_min[9] = fm_tol enable
	 * t2_min[8] = skip_type 5 enable
	 * t2_min[7:4] = y; bin5 remove pw <= 10*y
	 * t2_min[3:2] = # times combining adjacet pulses on 5G plus1 core < min_pw_lp
	 * t2_min[1:0] = null
	 */
	st->rparams.radar_args.min_pw_lp = 960;
	st->rparams.radar_args.max_pw_lp = 2020;
	st->rparams.radar_args.min_fm_lp = 500 - 256;

	if (ACMAJORREV_133_134_135_138(pi->pubpi->phy_rev) || IS_WIFI8(pi->pubpi->phy_rev)) {
		st->rparams.radar_args.max_span_lp = 45337;  /* 0xb119; 1, 3, 1, 25 */
	} else {
		st->rparams.radar_args.max_span_lp = 45324;  /* 0xb10c; 1, 3, 1, 12 */
	}
	/* max_span_lp[15] = tot_lp_cnt check on/off */
	/* max_span_lp[14:12] = tot_lp_cnt min_thrs */
	/* max_span_lp[11:8] = x, x/16 = % allowed fm tolerance bin5 */
	/* max_span_lp[7:0] = allowed pw tolerance bin5 */
	st->rparams.radar_args.min_deltat = 2000;
	st->rparams.radar_args.max_deltat = 3800; /* 0x0ed8 */
	/* max_deltat[15:1] = interval for newJPN extended pulse combination  */
	/* max_deltat[0] = enable min_pulses adjustment for short pulses */
	st->rparams.radar_args.version = WL_RADAR_ARGS_VERSION;
	st->rparams.radar_args.fra_pulse_err = 65283; /* 0xff03, */
	/* fra_pulse_err[15:8] = EU-t4 min_fm = 255 */
	/* fra_pulse_err[7:0] = time from last det = 3 minute */
	st->rparams.radar_args.npulses_fra = 30583;  /* 0x7777 */
	/* npulses_fra[15:12] = thresh for New JP detected pulses
	 * npulses_fra[11:8] = thresh for EU type 4 detected pulses
	 * npulses_fra[7:4] = thresh for EU type 2 detected pulses
	 * npulses_fra[3:0] = thresh for EU type 1 detected pulses
	 */
	st->rparams.radar_args.percal_mask = 0x31;
	st->rparams.radar_args.npulses_stg2 = 7;
	st->rparams.radar_args.npulses_stg3 = 5;
	st->rparams.radar_args.feature_mask = 0xa800;
	st->rparams.radar_args.blank = 0x6419;

#ifdef BIN5_RADAR_DETECT_WAR
	st->rparams.radar_args.npulses_lp = 6;
	st->rparams.radar_args.t2_min = 31488;
	st->rparams.radar_args.min_pw_lp = 50;
#endif
#ifdef BIN5_RADAR_DETECT_WAR_J28
	st->rparams.radar_args.npulses_lp = 8;
	st->rparams.radar_args.st_level_time &= 0x0fff;
	st->rparams.radar_args.min_fm_lp  = 20;
#endif
}

static int
WLBANDINITFN(phy_ac_radar_init)(phy_type_radar_ctx_t *ctx, bool on)
{
	phy_ac_radar_info_t *info = (phy_ac_radar_info_t *)ctx;
	phy_radar_info_t *ri = info->ri;
	phy_info_t *pi = info->pi;
	phy_radar_st_t *st;
	uint16 bw_idx;
	uint16 fm_bw_idx = 0;

	PHY_TRACE(("%s: init %d\n", __FUNCTION__, on));

	st = phy_radar_get_st(ri);
	ASSERT(st != NULL);

	bw_idx = CHSPEC_IS20(pi->radio_chanspec) ? 1 : CHSPEC_IS40(pi->radio_chanspec) ? 2 :
	         CHSPEC_IS80(pi->radio_chanspec) ? 3 : 4;

	/* Update radar_args according to the chanspec */
	if (CHSPEC_CHANNEL(pi->radio_chanspec) <= WL_THRESHOLD_LO_BAND) {
		if (CHSPEC_BW_LE20(pi->radio_chanspec)) {
			st->rparams.radar_args.thresh0 = st->rparams.radar_thrs.thresh0_20_lo;
			st->rparams.radar_args.thresh1 = st->rparams.radar_thrs.thresh1_20_lo;
		} else if (CHSPEC_IS40(pi->radio_chanspec)) {
			st->rparams.radar_args.thresh0 = st->rparams.radar_thrs.thresh0_40_lo;
			st->rparams.radar_args.thresh1 = st->rparams.radar_thrs.thresh1_40_lo;
		} else if (CHSPEC_IS80(pi->radio_chanspec)) {
			st->rparams.radar_args.thresh0 = st->rparams.radar_thrs.thresh0_80_lo;
			st->rparams.radar_args.thresh1 = st->rparams.radar_thrs.thresh1_80_lo;
		} else {
			st->rparams.radar_args.thresh0 = st->rparams.radar_thrs.thresh0_160_lo;
			st->rparams.radar_args.thresh1 = st->rparams.radar_thrs.thresh1_160_lo;
		}
	} else {
		if (CHSPEC_BW_LE20(pi->radio_chanspec)) {
			st->rparams.radar_args.thresh0 = st->rparams.radar_thrs.thresh0_20_hi;
			st->rparams.radar_args.thresh1 = st->rparams.radar_thrs.thresh1_20_hi;
		} else if (CHSPEC_IS40(pi->radio_chanspec)) {
			st->rparams.radar_args.thresh0 = st->rparams.radar_thrs.thresh0_40_hi;
			st->rparams.radar_args.thresh1 = st->rparams.radar_thrs.thresh1_40_hi;
		} else if (CHSPEC_IS80(pi->radio_chanspec)) {
			st->rparams.radar_args.thresh0 = st->rparams.radar_thrs.thresh0_80_hi;
			st->rparams.radar_args.thresh1 = st->rparams.radar_thrs.thresh1_80_hi;
		} else {
			st->rparams.radar_args.thresh0 = st->rparams.radar_thrs.thresh0_160_hi;
			st->rparams.radar_args.thresh1 = st->rparams.radar_thrs.thresh1_160_hi;
		}
	}
	if (on) {
		phy_utils_write_phyreg(pi, ACPHY_RadarThresh0(pi),
			(uint16)((int16)st->rparams.radar_args.thresh0));
		phy_utils_write_phyreg(pi, ACPHY_RadarThresh1(pi),
			(uint16)((int16)st->rparams.radar_args.thresh1));
		phy_utils_write_phyreg(pi, ACPHY_RadarThresh0_core1(pi),
			(uint16)((int16)st->rparams.radar_args.thresh0));
		phy_utils_write_phyreg(pi, ACPHY_RadarThresh1_core1(pi),
			(uint16)((int16)st->rparams.radar_args.thresh1));
		if (!IS_WIFI8(pi->pubpi->phy_rev)) /* unsupported for phyrev >= 139 */
			phy_utils_write_phyreg(pi, ACPHY_FMDemodConfig(pi),
				st->rparams.radar_args.fmdemodcfg);

		wlapi_bmac_write_shm(pi->sh->physhim,
			M_RADAR_REG(pi), st->rparams.radar_args.thresh1);

		/* percal_mask to disable radar detection during selected period cals */
		pi->radar_percal_mask = st->rparams.radar_args.percal_mask;

		phy_utils_write_phyreg(pi, ACPHY_RadarSearchCtrl(pi), 0x1);
	} else { /* handling radar disable request */
		phy_utils_write_phyreg(pi, ACPHY_RadarSearchCtrl(pi), 0x0);
	}

	/* update radarargs related params only when IOVAR radarargs is not configured */
	if (!st->rparams.args_iov_update) {
		if ((st->rdm == RADAR_DETECT_MODE_FCC) || (st->rdm == RADAR_DETECT_MODE_JP &&
			CHSPEC_CHANNEL(pi->radio_chanspec) > WL_THRESHOLD_LO_BAND)) {
			st->rparams.radar_args.min_pw = 6;
		} else {
			st->rparams.radar_args.min_pw = 2;
		}

		if (ACMAJORREV_133(pi->pubpi->phy_rev)) {
			if (si_chipid(pi->sh->sih) == BCM43720_CHIP_ID) {
				st->rparams.radar_args.min_pw_lp =
					CHSPEC_IS160(pi->radio_chanspec) ? 650 : 960;
			}
		} else if (ACMAJORREV_134_138(pi->pubpi->phy_rev)) {
			if (CHSPEC_IS160(pi->radio_chanspec)) {
				st->rparams.radar_args.t2_min = 27456; /* 0x6b40 */
			} else {
				st->rparams.radar_args.t2_min = 26432; /* 0x6740 */
			}
		} else if (ACMAJORREV_135(pi->pubpi->phy_rev)) {
			st->rparams.radar_args.min_pw_lp = (CHSPEC_IS40(pi->radio_chanspec) &&
				(CHSPEC_CHANNEL(pi->radio_chanspec) < WL_THRESHOLD_LO_BAND)) ?
				600 : 960;
			if (CHSPEC_IS80(pi->radio_chanspec) || CHSPEC_IS160(pi->radio_chanspec)) {
				st->rparams.radar_args.t2_min = 27464; /* 0x6b48 */
			} else {
				st->rparams.radar_args.t2_min = 26436; /* 0x6744 */
			}
		} else if (IS_6719B0(pi) || IS_6719C0(pi)) {
			if (CHSPEC_IS160(pi->radio_chanspec)) {
				st->rparams.radar_args.npulses_stg2 = 5;
			} else {
				st->rparams.radar_args.npulses_stg2 = 7;
			}
		}
	}

	/* update radar fm related params only when dbg mode bit[0] is disabled */
	if ((st->rparams.radar_thrs2.fm_chk_opt & 0x1) == FALSE)  {
		fm_bw_idx = (bw_idx - 1) * 3;
		if (ACMAJORREV_133(pi->pubpi->phy_rev)) {
			st->rparams.radar_thrs2.fm_chk_pw = 0x2850;
			st->rparams.radar_thrs2.fm_var_chk_pw = 0x19;
			st->rparams.radar_thrs2.fm_thresh_sp1 = fm_thrs_sp_rev133[fm_bw_idx];
			st->rparams.radar_thrs2.fm_thresh_sp2 = fm_thrs_sp_rev133[fm_bw_idx + 1];
			st->rparams.radar_thrs2.fm_thresh_sp3 = fm_thrs_sp_rev133[fm_bw_idx + 2];
			st->rparams.radar_thrs2.fm_thresh_etsi4 = 240;
			st->rparams.radar_thrs2.fm_thresh_p1c = 0xfffb;
			st->rparams.radar_thrs2.fm_tol_div = (CHSPEC_IS160(pi->radio_chanspec) &&
				(CHSPEC_CHANNEL(pi->radio_chanspec) <= WL_THRESHOLD_LO_BAND)) ?
				3 : 5;
			st->rparams.radar_thrs2.lp_tune_p1c = 0x3c0119f4;
			if (si_chipid(pi->sh->sih) == BCM43720_CHIP_ID) {
				if (CHSPEC_IS80(pi->radio_chanspec)) {
					if (CHSPEC_CHANNEL(pi->radio_chanspec) >
						WL_THRESHOLD_LO_BAND) {
						st->rparams.radar_thrs2.tune_cmn = 0x1e;
					} else {
						st->rparams.radar_thrs2.tune_cmn = 0x64;
					}
				} else {
					st->rparams.radar_thrs2.tune_cmn = 0xf4;
				}
			} else {
				st->rparams.radar_thrs2.tune_cmn =
					CHSPEC_IS2G(pi->radio_chanspec) ? 0x3f4 : 0x70f4;
			}
		} else if (ACMAJORREV_134_138(pi->pubpi->phy_rev)) {
			st->rparams.radar_thrs2.fm_chk_pw = 0x2850;
			st->rparams.radar_thrs2.fm_var_chk_pw = 0x19;
			st->rparams.radar_thrs2.fm_thresh_sp1 = fm_thrs_sp_rev134_138[fm_bw_idx];
			st->rparams.radar_thrs2.fm_thresh_sp2 =
				fm_thrs_sp_rev134_138[fm_bw_idx + 1];
			st->rparams.radar_thrs2.fm_thresh_sp3 =
				fm_thrs_sp_rev134_138[fm_bw_idx + 2];
			st->rparams.radar_thrs2.fm_thresh_etsi4 =
				(CHSPEC_IS80(pi->radio_chanspec) &&
				(CHSPEC_CHANNEL(pi->radio_chanspec) > WL_THRESHOLD_LO_BAND)) ?
				100 : 240;
			st->rparams.radar_thrs2.fm_thresh_p1c = 0xfffb;
			st->rparams.radar_thrs2.fm_tol_div = (CHSPEC_IS160(pi->radio_chanspec) &&
				(CHSPEC_CHANNEL(pi->radio_chanspec) <= WL_THRESHOLD_LO_BAND)) ?
				3 : 5;
			st->rparams.radar_thrs2.lp_tune_p1c = 0x3c0119f4;
			if (CHSPEC_IS20(pi->radio_chanspec) &&
				(CHSPEC_CHANNEL(pi->radio_chanspec) > WL_THRESHOLD_LO_BAND)) {
				st->rparams.radar_thrs2.tune_cmn = 0x50;
			} else if (CHSPEC_IS40(pi->radio_chanspec) &&
				(CHSPEC_CHANNEL(pi->radio_chanspec) < WL_THRESHOLD_LO_BAND)) {
				st->rparams.radar_thrs2.tune_cmn = 0x32;
			} else {
				st->rparams.radar_thrs2.tune_cmn = 0xf4;
			}
		} else if (ACMAJORREV_135(pi->pubpi->phy_rev)) {
			st->rparams.radar_thrs2.fm_chk_pw = 0x2850;
			st->rparams.radar_thrs2.fm_var_chk_pw = 0x19;
			st->rparams.radar_thrs2.fm_thresh_sp1 = fm_thrs_sp_rev135[fm_bw_idx];
			st->rparams.radar_thrs2.fm_thresh_sp2 = fm_thrs_sp_rev135[fm_bw_idx + 1];
			st->rparams.radar_thrs2.fm_thresh_sp3 = fm_thrs_sp_rev135[fm_bw_idx + 2];
			st->rparams.radar_thrs2.fm_thresh_etsi4 = 240;
			st->rparams.radar_thrs2.fm_thresh_p1c = 0xfffb;
			st->rparams.radar_thrs2.fm_tol_div = (CHSPEC_IS160(pi->radio_chanspec) &&
				(CHSPEC_CHANNEL(pi->radio_chanspec) <= WL_THRESHOLD_LO_BAND)) ?
				3 : 5;
			st->rparams.radar_thrs2.lp_tune_p1c = 0x258119f4;
			if (CHSPEC_IS20(pi->radio_chanspec)) {
				if (CHSPEC_CHANNEL(pi->radio_chanspec) > WL_THRESHOLD_LO_BAND) {
					st->rparams.radar_thrs2.tune_cmn = 0x2505;
				} else {
					st->rparams.radar_thrs2.tune_cmn = 0x2596;
				}
			} else if (CHSPEC_IS40(pi->radio_chanspec) &&
				(CHSPEC_CHANNEL(pi->radio_chanspec) < WL_THRESHOLD_LO_BAND)) {
				st->rparams.radar_thrs2.tune_cmn = 0x2532;
			} else {
				st->rparams.radar_thrs2.tune_cmn = 0x25f4;
			}
		} else if (ACMAJORREV_139_149(pi->pubpi->phy_rev)) {
			st->rparams.radar_thrs2.fm_chk_pw = 0x2896;
			st->rparams.radar_thrs2.fm_var_chk_pw = 0x19;
			st->rparams.radar_thrs2.fm_thresh_sp1 = fm_thrs_sp_rev139[fm_bw_idx];
			st->rparams.radar_thrs2.fm_thresh_sp2 = fm_thrs_sp_rev139[fm_bw_idx + 1];
			st->rparams.radar_thrs2.fm_thresh_sp3 = fm_thrs_sp_rev139[fm_bw_idx + 2];
			st->rparams.radar_thrs2.fm_thresh_etsi4 = 240;
			st->rparams.radar_thrs2.fm_thresh_p1c = 0xfffb;
			st->rparams.radar_thrs2.fm_tol_div = ((CHSPEC_IS20(pi->radio_chanspec) &&
				(CHSPEC_CHANNEL(pi->radio_chanspec) > WL_THRESHOLD_LO_BAND)) ||
				(CHSPEC_IS160(pi->radio_chanspec) &&
				(CHSPEC_CHANNEL(pi->radio_chanspec) <= WL_THRESHOLD_LO_BAND))) ?
				2 : 5;
			st->rparams.radar_thrs2.lp_tune_p1c = 0x384119f4;
			if (CHSPEC_IS2G(pi->radio_chanspec)) {
				st->rparams.radar_thrs2.tune_cmn = 0xf4f4;
			} else {
				if (CHSPEC_IS20(pi->radio_chanspec)) {
					if (CHSPEC_CHANNEL(pi->radio_chanspec) <
						WL_THRESHOLD_LO_BAND) {
						st->rparams.radar_thrs2.tune_cmn = 0x564;
					} else {
						st->rparams.radar_thrs2.tune_cmn = 0x532;
					}
				} else if (CHSPEC_IS40(pi->radio_chanspec)) {
					if (CHSPEC_CHANNEL(pi->radio_chanspec) <
						WL_THRESHOLD_LO_BAND) {
						st->rparams.radar_thrs2.tune_cmn = 0x5f4;
					} else {
						st->rparams.radar_thrs2.tune_cmn = 0x532;
					}
				} else if (CHSPEC_IS80(pi->radio_chanspec)) {
					if (CHSPEC_CHANNEL(pi->radio_chanspec) <
						WL_THRESHOLD_LO_BAND) {
						st->rparams.radar_thrs2.tune_cmn = 0x532;
					} else {
						st->rparams.radar_thrs2.tune_cmn = 0x50a;
					}
				} else { /* BW160 */
					st->rparams.radar_thrs2.tune_cmn = 0x5f4;
				}
			}
		} else if (IS_67195G(pi)) {
			st->rparams.radar_thrs2.fm_chk_pw = 0x2850;
			st->rparams.radar_thrs2.fm_var_chk_pw = 0x19;
			st->rparams.radar_thrs2.fm_thresh_sp1 = fm_thrs_sp_6719_5G[fm_bw_idx];
			st->rparams.radar_thrs2.fm_thresh_sp2 = fm_thrs_sp_6719_5G[fm_bw_idx + 1];
			st->rparams.radar_thrs2.fm_thresh_sp3 = fm_thrs_sp_6719_5G[fm_bw_idx + 2];
			st->rparams.radar_thrs2.fm_thresh_etsi4 = 240;
			st->rparams.radar_thrs2.fm_thresh_p1c = 0xfffb;
			st->rparams.radar_thrs2.fm_tol_div = (CHSPEC_IS160(pi->radio_chanspec) &&
				(CHSPEC_CHANNEL(pi->radio_chanspec) <= WL_THRESHOLD_LO_BAND)) ?
				3 : 5;
			st->rparams.radar_thrs2.lp_tune_p1c = 0x3c0119f4;
			st->rparams.radar_thrs2.tune_cmn = (st->rparams.fem_id_5g == 1) ?
				0x32f4 : 0x64f4;
		} else if (IS_67765GA0(pi)) {
			st->rparams.radar_thrs2.fm_chk_pw = 0x2896;
			st->rparams.radar_thrs2.fm_var_chk_pw = 0x19;
			st->rparams.radar_thrs2.fm_thresh_sp1 = fm_thrs_sp_6776_5G[fm_bw_idx];
			st->rparams.radar_thrs2.fm_thresh_sp2 = fm_thrs_sp_6776_5G[fm_bw_idx + 1];
			st->rparams.radar_thrs2.fm_thresh_sp3 = fm_thrs_sp_6776_5G[fm_bw_idx + 2];
			st->rparams.radar_thrs2.fm_thresh_etsi4 = 240;
			st->rparams.radar_thrs2.fm_thresh_p1c = 0xfffb;
			st->rparams.radar_thrs2.fm_tol_div = (CHSPEC_IS160(pi->radio_chanspec) &&
				(CHSPEC_CHANNEL(pi->radio_chanspec) <= WL_THRESHOLD_LO_BAND)) ?
				3 : 5;
			st->rparams.radar_thrs2.lp_tune_p1c = 0x3c0119f4;
			st->rparams.radar_thrs2.tune_cmn = 0x1ef4;
		} else {
			st->rparams.radar_thrs2.fm_chk_pw = 0x1941;
			st->rparams.radar_thrs2.fm_var_chk_pw = 0x19;
			st->rparams.radar_thrs2.fm_thresh_sp1 = fm_thrs_sp[fm_bw_idx];
			st->rparams.radar_thrs2.fm_thresh_sp2 = fm_thrs_sp[fm_bw_idx + 1];
			st->rparams.radar_thrs2.fm_thresh_sp3 = fm_thrs_sp[fm_bw_idx + 2];
			st->rparams.radar_thrs2.fm_thresh_etsi4 = 240;
			st->rparams.radar_thrs2.fm_thresh_p1c = 0xfffb;
			st->rparams.radar_thrs2.fm_tol_div = 5;
			st->rparams.radar_thrs2.lp_tune_p1c = 0x3c0119f4;
			st->rparams.radar_thrs2.tune_cmn = 0xf4f4;
		}
	}
	if (IS_WIFI8(pi->pubpi->phy_rev)) {
		phy_ac_radar_phyreg_init_11bn(pi, bw_idx);
	} else {
		phy_ac_radar_phyreg_init_11be(pi, bw_idx);
	}

	wlapi_bmac_mhf(pi->sh->physhim, MHF1, MHF1_RADARWAR, (on ? MHF1_RADARWAR : 0), FALSE);

	return BCME_OK;
}

static uint8
phy_ac_radar_run(phy_type_radar_ctx_t *ctx, radar_detected_info_t *radar_detected,
bool sec_pll)
{
	phy_ac_radar_info_t *info = (phy_ac_radar_info_t *)ctx;
	phy_info_t *pi = info->pi;

	PHY_TRACE(("%s\n", __FUNCTION__));

	return phy_radar_run_nphy(pi, radar_detected, sec_pll);
}

static int
phy_ac_radar_set_thresholds(phy_type_radar_ctx_t *ctx, wl_radar_thr_t *thresholds)
{
	phy_ac_radar_info_t *radari = (phy_ac_radar_info_t *)ctx;
	phy_radar_st_t *st = phy_radar_get_st(radari->ri);
	st->rparams.radar_thrs.thresh0_20_lo = thresholds->thresh0_20_lo;
	st->rparams.radar_thrs.thresh1_20_lo = thresholds->thresh1_20_lo;
	st->rparams.radar_thrs.thresh0_20_hi = thresholds->thresh0_20_hi;
	st->rparams.radar_thrs.thresh1_20_hi = thresholds->thresh1_20_hi;
	st->rparams.radar_thrs.thresh0_40_lo = thresholds->thresh0_40_lo;
	st->rparams.radar_thrs.thresh1_40_lo = thresholds->thresh1_40_lo;
	st->rparams.radar_thrs.thresh0_40_hi = thresholds->thresh0_40_hi;
	st->rparams.radar_thrs.thresh1_40_hi = thresholds->thresh1_40_hi;
	st->rparams.radar_thrs.thresh0_80_lo = thresholds->thresh0_80_lo;
	st->rparams.radar_thrs.thresh1_80_lo = thresholds->thresh1_80_lo;
	st->rparams.radar_thrs.thresh0_80_hi = thresholds->thresh0_80_hi;
	st->rparams.radar_thrs.thresh1_80_hi = thresholds->thresh1_80_hi;
	st->rparams.radar_thrs.thresh0_160_lo = thresholds->thresh0_160_lo;
	st->rparams.radar_thrs.thresh1_160_lo = thresholds->thresh1_160_lo;
	st->rparams.radar_thrs.thresh0_160_hi = thresholds->thresh0_160_hi;
	st->rparams.radar_thrs.thresh1_160_hi = thresholds->thresh1_160_hi;
	return BCME_OK;
}

static void
phy_ac_radar_tuning_reset(phy_type_radar_ctx_t *ctx)
{
	phy_ac_radar_info_t *info = (phy_ac_radar_info_t *)ctx;
	phy_info_t *pi = info->pi;

	PHY_TRACE(("%s\n", __FUNCTION__));

	if (!(ACMAJORREV_134_135_136_138_139(pi->pubpi->phy_rev) &&
	CHSPEC_IS2G(pi->radio_chanspec)) && pi->u.pi_acphy->sromi->srom_wifi_wifi_coex_mode == 2) {
		phy_utils_write_phyreg(pi, ACPHY_RadarSearchCtrl(pi), 0);
	}
}

/* 11be chips includes rev133, rev134, rev135 and rev138 */
static void
phy_ac_radar_phyreg_init_11be(phy_info_t *pi, uint16 bw_idx)
{
	uint16 k;
	uint16 radar_phyreg_rev133_135[20][5] =
		/* {regname, bw20_val, bw40_val, bw80_val, bw160_val} */
		{{ACPHY_RadarBlankCtrl(pi), 0xa419, 0xa432, 0xa464, 0xa4c8},
		{ACPHY_RadarMisc(pi), 0x1, 0x1, 0x1, 0x1},
		{ACPHY_RadarMaLength(pi), 0x08, 0x10, 0x1f, 0x0},
		{ACPHY_Radar_t2_min(pi), 0x0, 0x0, 0x0, 0x0},
		{ACPHY_Radar_adc_to_dbm(pi), 0xb4a3, 0xb4a3, 0xb4a3, 0x34a3},
		{ACPHY_RadarBlankCtrl2(pi), 0x5c88, 0x5c88, 0x5c88, 0x5c88},
		{ACPHY_RadarDetectConfig1(pi), 0x3237, 0x3237, 0x3237, 0x3237},
		{ACPHY_RadarT3BelowMin(pi), 0x14, 0x14, 0x14, 0x14},
		{ACPHY_RadarT3Timeout(pi), 0x258, 0x4b0, 0x960, 0x12c0},
		{ACPHY_RadarResetBlankingDelay(pi), 0x19, 0x32, 0x64, 0xc8},
		{ACPHY_RadarDetectConfig2(pi), 0x141, 0x341, 0x521, 0x741},
		{ACPHY_RadarBlankCtrl_SC(pi), 0x8019, 0x8032, 0x8064, 0x80c8},
		{ACPHY_RadarMaLength_SC(pi), 0x08, 0x10, 0x1f, 0x0},
		{ACPHY_Radar_adc_to_dbm_SC(pi), 0x34a0, 0x34a0, 0x34a0, 0x34a0},
		{ACPHY_RadarBlankCtrl2_SC(pi), 0xa000, 0xa000, 0xa000, 0xa000},
		{ACPHY_RadarDetectConfig1_SC(pi), 0x3207, 0x3207, 0x3207, 0x3207},
		{ACPHY_RadarT3BelowMin_SC(pi), 0x14, 0x14, 0x14, 0x14},
		{ACPHY_RadarT3Timeout_SC(pi), 0x258, 0x4b0, 0x960, 0x12c0},
		{ACPHY_RadarResetBlankingDelay_SC(pi), 0x19, 0x32, 0x64, 0xc8},
		{ACPHY_RadarGainOverride_SC(pi), 0x43d, 0x43d, 0x43d, 0x43d}};

	uint16 radar_phyreg_rev134_138[20][5] =
		/* {regname, bw20_val, bw40_val, bw80_val, bw160_val} */
		{{ACPHY_RadarBlankCtrl(pi), 0xa419, 0xa432, 0xa464, 0xa4c8},
		{ACPHY_RadarMisc(pi), 0x1, 0x1, 0x1, 0x1},
		{ACPHY_RadarMaLength(pi), 0x08, 0x10, 0x1f, 0x0},
		{ACPHY_Radar_t2_min(pi), 0x0, 0x0, 0x0, 0x0},
		{ACPHY_Radar_adc_to_dbm(pi), 0xb4a3, 0xb4a3, 0xb4a3, 0x34a3},
		{ACPHY_RadarBlankCtrl2(pi), 0x5c88, 0x5c88, 0x5c88, 0x5c88},
		{ACPHY_RadarDetectConfig1(pi), 0x3237, 0x3237, 0x3237, 0x3237},
		{ACPHY_RadarT3BelowMin(pi), 0x14, 0x14, 0x14, 0x14},
		{ACPHY_RadarT3Timeout(pi), 0x258, 0x4b0, 0x960, 0x12c0},
		{ACPHY_RadarResetBlankingDelay(pi), 0x19, 0x32, 0x64, 0xc8},
		{ACPHY_RadarDetectConfig2(pi), 0x141, 0x341, 0x521, 0x741},
		{ACPHY_RadarBlankCtrl_SC(pi), 0x8019, 0x8032, 0x8064, 0x80c8},
		{ACPHY_RadarMaLength_SC(pi), 0x08, 0x10, 0x1f, 0x0},
		{ACPHY_Radar_adc_to_dbm_SC(pi), 0x34a0, 0x34a0, 0x34a0, 0x34a0},
		{ACPHY_RadarBlankCtrl2_SC(pi), 0xa000, 0xa000, 0xa000, 0xa000},
		{ACPHY_RadarDetectConfig1_SC(pi), 0x3207, 0x3207, 0x3207, 0x3207},
		{ACPHY_RadarT3BelowMin_SC(pi), 0x14, 0x14, 0x14, 0x14},
		{ACPHY_RadarT3Timeout_SC(pi), 0x258, 0x4b0, 0x960, 0x12c0},
		{ACPHY_RadarResetBlankingDelay_SC(pi), 0x19, 0x32, 0x64, 0xc8},
		{ACPHY_RadarGainOverride_SC(pi), 0x43d, 0x43d, 0x43d, 0x43d}};

	PHY_TRACE(("%s\n", __FUNCTION__));

	if (ACMAJORREV_133_135(pi->pubpi->phy_rev)) {
		for (k = 0; k < ARRAYSIZE(radar_phyreg_rev133_135); k++) {
			phy_utils_write_phyreg(pi, radar_phyreg_rev133_135[k][0],
				radar_phyreg_rev133_135[k][bw_idx]);
		}
	} else if (ACMAJORREV_134_138(pi->pubpi->phy_rev)) {
		for (k = 0; k < ARRAYSIZE(radar_phyreg_rev134_138); k++) {
			phy_utils_write_phyreg(pi, radar_phyreg_rev134_138[k][0],
				radar_phyreg_rev134_138[k][bw_idx]);
		}
	} else {
		ASSERT(0); /* the chip does not support DFS */
	}
}

/* 11bn chips includes rev139, rev140, rev141, rev142 and rev143 */
static void
phy_ac_radar_phyreg_init_11bn(phy_info_t *pi, uint16 bw_idx)
{
	uint16 k;
	uint16 radar_phyreg_rev139[20][5] =
		/* {regname, bw20_val, bw40_val, bw80_val, bw160_val} */
		{{ACPHY_RadarBlankCtrl(pi), 0xac19, 0xac32, 0xac64, 0xacc8},
		{ACPHY_RadarMisc(pi), 0x1, 0x1, 0x1, 0x1},
		{ACPHY_RadarMaLength(pi), 0x08, 0x10, 0x1f, 0x0},
		{ACPHY_Radar_t2_min(pi), 0x0, 0x0, 0x0, 0x0},
		{ACPHY_Radar_adc_to_dbm(pi), 0xb4a3, 0xb4a3, 0xb4a3, 0x34a3},
		{ACPHY_RadarBlankCtrl2(pi), 0x5c88, 0x5c88, 0x5c88, 0x5c88},
		{ACPHY_RadarDetectConfig1(pi), 0x3232, 0x3232, 0x3232, 0x3232},
		{ACPHY_RadarT3BelowMin(pi), 0x14, 0x14, 0x14, 0x14},
		{ACPHY_RadarT3Timeout(pi), 0x258, 0x4b0, 0x960, 0x12c0},
		{ACPHY_RadarResetBlankingDelay(pi), 0x19, 0x32, 0x64, 0xc8},
		{ACPHY_RadarDetectConfig2(pi), 0x141, 0x341, 0x521, 0x741},
		{ACPHY_RadarBlankCtrl_SC(pi), 0x8019, 0x8032, 0x8064, 0x80c8},
		{ACPHY_RadarMaLength_SC(pi), 0x08, 0x10, 0x1f, 0x0},
		{ACPHY_Radar_adc_to_dbm_SC(pi), 0x34a0, 0x34a0, 0x34a0, 0x34a0},
		{ACPHY_RadarBlankCtrl2_SC(pi), 0xa000, 0xa000, 0xa000, 0xa000},
		{ACPHY_RadarDetectConfig1_SC(pi), 0x3202, 0x3202, 0x3202, 0x3202},
		{ACPHY_RadarT3BelowMin_SC(pi), 0x14, 0x14, 0x14, 0x14},
		{ACPHY_RadarT3Timeout_SC(pi), 0x258, 0x4b0, 0x960, 0x12c0},
		{ACPHY_RadarResetBlankingDelay_SC(pi), 0x19, 0x32, 0x64, 0xc8},
		{ACPHY_RadarGainOverride_SC(pi), 0x43d, 0x43d, 0x43d, 0x43d}};

	uint16 radar_phyreg_6719_5G[20][5] =
		/* {regname, bw20_val, bw40_val, bw80_val, bw160_val} */
		{{ACPHY_RadarBlankCtrl(pi), 0xac19, 0xac32, 0xac64, 0xacc8},
		{ACPHY_RadarMisc(pi), 0x1, 0x1, 0x1, 0x1},
		{ACPHY_RadarMaLength(pi), 0x08, 0x10, 0x1f, 0x0},
		{ACPHY_Radar_t2_min(pi), 0x0, 0x0, 0x0, 0x0},
		{ACPHY_Radar_adc_to_dbm(pi), 0xb4a3, 0xb4a3, 0xb4a3, 0x34a3},
		{ACPHY_RadarBlankCtrl2(pi), 0x5c88, 0x5c88, 0x5c88, 0x5c88},
		{ACPHY_RadarDetectConfig1(pi), 0x3232, 0x3232, 0x3232, 0x3232},
		{ACPHY_RadarT3BelowMin(pi), 0x14, 0x14, 0x14, 0x14},
		{ACPHY_RadarT3Timeout(pi), 0x258, 0x4b0, 0x960, 0x12c0},
		{ACPHY_RadarResetBlankingDelay(pi), 0x19, 0x32, 0x64, 0xc8},
		{ACPHY_RadarDetectConfig2(pi), 0x141, 0x341, 0x521, 0x741},
		{ACPHY_RadarBlankCtrl_SC(pi), 0x8019, 0x8032, 0x8064, 0x80c8},
		{ACPHY_RadarMaLength_SC(pi), 0x08, 0x10, 0x1f, 0x0},
		{ACPHY_Radar_adc_to_dbm_SC(pi), 0x34a0, 0x34a0, 0x34a0, 0x34a0},
		{ACPHY_RadarBlankCtrl2_SC(pi), 0xa000, 0xa000, 0xa000, 0xa000},
		{ACPHY_RadarDetectConfig1_SC(pi), 0x3202, 0x3202, 0x3202, 0x3202},
		{ACPHY_RadarT3BelowMin_SC(pi), 0x14, 0x14, 0x14, 0x14},
		{ACPHY_RadarT3Timeout_SC(pi), 0x258, 0x4b0, 0x960, 0x12c0},
		{ACPHY_RadarResetBlankingDelay_SC(pi), 0x19, 0x32, 0x64, 0xc8},
		{ACPHY_RadarGainOverride_SC(pi), 0x43d, 0x43d, 0x43d, 0x43d}};

	PHY_TRACE(("%s\n", __FUNCTION__));

	if (ACMAJORREV_139_149(pi->pubpi->phy_rev)) {
		for (k = 0; k < ARRAYSIZE(radar_phyreg_rev139); k++) {
			phy_utils_write_phyreg(pi, radar_phyreg_rev139[k][0],
				radar_phyreg_rev139[k][bw_idx]);
		}
	} else if (IS_67195G(pi) || ACMAJORREV_140(pi->pubpi->phy_rev) || IS_67125G(pi) ||
	           ACMAJORREV_145_146(pi->pubpi->phy_rev)) {
		for (k = 0; k < ARRAYSIZE(radar_phyreg_6719_5G); k++) {
			phy_utils_write_phyreg(pi, radar_phyreg_6719_5G[k][0],
				radar_phyreg_6719_5G[k][bw_idx]);
		}
	} else {
		ASSERT(0); /* need to add related codes to support DFS */
	}
}

/* Enable/disable radar wifi blanking */
static
int32 phy_ac_radar_setget_txblanking(phy_type_radar_ctx_t *ctx, bool setget, bool on)
{
	phy_ac_radar_info_t *info = (phy_ac_radar_info_t *)ctx;
	phy_info_t *pi = info->pi;
	int rc = BCME_UNSUPPORTED;
	if (ACMAJORREV_134(pi->pubpi->phy_rev) ||
		ACMAJORREV_133_139(pi->pubpi->phy_rev)) {
		if (setget) {
			/* Enable radar blanking (radar detection suspended during transmissions)
			*   for both internal and external tx blanking
			*/
			if (on) {
				MOD_PHYREG(pi, RadarSearchCtrl, ExternalBlankEn, 1);
				MOD_PHYREG(pi, RadarBlankCtrl2, radarTxBlankEn, 1);
				rc = BCME_OK;
			} else { // off
				/* Leave ExternalBlankEn set for others */
				MOD_PHYREG(pi, RadarBlankCtrl2, radarTxBlankEn, 0);
				rc = BCME_OK;
			}
		} else {
			rc =  (READ_PHYREGFLD(pi, RadarBlankCtrl2, radarTxBlankEn) ? 1 : 0) &&
				(READ_PHYREGFLD(pi, RadarSearchCtrl, ExternalBlankEn) ? 1 : 0);
		}
	}
	return rc;
}

/* Check if external txblanking input is asserted to this PHY.
* Note: This counter is used beyond the scope of radar, e.g. WLC's CCA blanking.
*/
static
uint16 phy_ac_radar_txblanked(phy_type_radar_ctx_t *ctx)
{
	phy_ac_radar_info_t *info = (phy_ac_radar_info_t *)ctx;
	phy_info_t *pi = info->pi;
	uint16 blank_cnt = 0;
	/* Returns accumulate external blank signal period over 100ms repeatedly
	   * in 2us units regardless of BW. when ExternalBlankEn=1.
	   */
	if (ACMAJORREV_134(pi->pubpi->phy_rev) ||
		ACMAJORREV_133_139(pi->pubpi->phy_rev)) {
		/* Both ExternalBlankEn and radarEnable must be set for counter to function.
		*   see IOV_RADAR_TXBLANK_COUNTER_EN and
		*   phy_ac_radar_setget_txblanking_counter_en()
		*/
		blank_cnt = READ_PHYREG(pi, ExternalBlankCnt);
	}
	return blank_cnt;
}

/* Enable/disable radar's wifi blanking counter (ExternalBlankCnt) */
static
int32 phy_ac_radar_setget_txblanking_counter_en(phy_type_radar_ctx_t *ctx, bool setget, bool on)
{
	phy_ac_radar_info_t *info = (phy_ac_radar_info_t *)ctx;
	phy_info_t *pi = info->pi;
	int rc = BCME_UNSUPPORTED;
	if (ACMAJORREV_134(pi->pubpi->phy_rev) ||
		ACMAJORREV_133_139(pi->pubpi->phy_rev)) {
		if (setget) {
			if (on) {
				/* ExternalBlankEn & radarEnable required for counter */
				MOD_PHYREG(pi, RadarSearchCtrl, ExternalBlankEn, 1);
				MOD_PHYREG(pi, RadarSearchCtrl, radarEnable, 1);
			} else {  // set off
				/* Don't change radarEnable in case it  was set elsewhere */
				MOD_PHYREG(pi, RadarSearchCtrl, ExternalBlankEn, 0);
			}
			rc = BCME_OK;
		} else {
			rc =  (READ_PHYREGFLD(pi, RadarSearchCtrl, ExternalBlankEn) ? 1 : 0) &&
				(READ_PHYREGFLD(pi, RadarSearchCtrl, radarEnable) ? 1 : 0);
		}
	}
	return rc;
}
