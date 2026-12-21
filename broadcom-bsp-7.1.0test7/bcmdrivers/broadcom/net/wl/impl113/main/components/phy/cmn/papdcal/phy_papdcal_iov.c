/*
 * PAPD CAL module implementation - iovar handlers & registration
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
 * $Id: phy_papdcal_iov.c 879631 2026-09-25 22:24:23Z $
 */

#include <phy_papdcal_iov.h>
#include <phy_papdcal.h>
#include <phy_type_papdcal.h>
#include <wlc_phyreg_ac.h>
#include <phy_utils_reg.h>
#include <wlc_iocv_reg.h>
#include <wlc_phy_int.h>

static const bcm_iovar_t phy_papdcal_iovars[] = {
#if defined(WLTEST) || defined(BCMDBG)
	{"phy_enable_epa_dpd_2g", IOV_PHY_ENABLE_EPA_DPD_2G, IOVF_SET_UP, 0, IOVT_INT8, 0},
	{"phy_enable_epa_dpd_5g", IOV_PHY_ENABLE_EPA_DPD_5G, IOVF_SET_UP, 0, IOVT_INT8, 0},
	{"phy_epacal2gmask", IOV_PHY_EPACAL2GMASK, 0, 0, IOVT_INT16, 0},
#endif /* defined(WLTEST) || defined(BCMDBG) */

#if defined(WLTEST)
	{"phy_pacalidx0", IOV_PHY_PACALIDX0, (IOVF_GET_UP | IOVF_MFG), 0, IOVT_UINT32, 0},
	{"phy_pacalidx1", IOV_PHY_PACALIDX1, (IOVF_GET_UP | IOVF_MFG), 0, IOVT_UINT32, 0},
	{"phy_pacalidx", IOV_PHY_PACALIDX, (IOVF_GET_UP | IOVF_MFG), 0, IOVT_UINT32, 0},
	{"phy_papdbbmult", IOV_PHY_PAPDBBMULT, (IOVF_GET_UP | IOVF_MFG), 0, IOVT_UINT32, 0},
	{"phy_papdextraepsoffset", IOV_PHY_PAPDEXTRAEPSOFFSET, (IOVF_GET_UP | IOVF_MFG), 0,
	IOVT_UINT32, 0},
	{"phy_papdextraeps_core", IOV_PHY_PAPDEXTRAEPS_CORE, (IOVF_GET_UP | IOVF_MFG), 0,
	IOVT_UINT32, 0},
	{"phy_papdextraepspa1_core", IOV_PHY_PAPDEXTRAEPSPA1_CORE, (IOVF_GET_UP | IOVF_MFG), 0,
	IOVT_UINT32, 0},
	{"phy_papdtiagain", IOV_PHY_PAPDTIAGAIN, (IOVF_GET_UP | IOVF_MFG), 0, IOVT_UINT32, 0},
	{"papdcomp_disable", IOV_PAPDCOMP_DISABLE, (IOVF_GET_UP | IOVF_MFG), 0, IOVT_UINT32, 0},
	{"phy_papd_endeps", IOV_PHY_PAPD_ENDEPS, (IOVF_GET_UP | IOVF_MFG), 0, IOVT_UINT32, 0},
	{"phy_papd_epstbl", IOV_PHY_PAPD_EPSTBL, (IOVF_GET_UP | IOVF_MFG), 0, IOVT_UINT32, 0},
	{"phy_papd_abort", IOV_PHY_PAPD_ABORT, (IOVF_GET_UP | IOVF_MFG), 0, IOVT_UINT32, 0},
	{"phy_wbpapd_gctrl", IOV_PHY_WBPAPD_GCTRL, (IOVF_GET_UP | IOVF_MFG), 0, IOVT_UINT32, 0},
	{"phy_wbpapd_multitbl", IOV_PHY_WBPAPD_MULTITBL, (IOVF_GET_UP | IOVF_MFG), 0, IOVT_UINT32,
	0},
	{"phy_wbpapd_sampcapt", IOV_PHY_WBPAPD_SAMPCAPT, (IOVF_GET_UP | IOVF_MFG), 0, IOVT_UINT32,
	0},
	{"phy_peak_psd_limit", IOV_PHY_PEAK_PSD_LIMIT, (IOVF_GET_UP | IOVF_MFG), 0, IOVT_UINT32, 0},
	{"phy_wbpapd_training_bw", IOV_PHY_WBPAPD_TRAINING_BW, (IOVF_GET_UP | IOVF_MFG), 0,
	IOVT_UINT32, 0},
	{"phy_wbpapd_bm_protect", IOV_PHY_WBPAPD_BM_PROTECT, (IOVF_GET_UP | IOVF_MFG), 0,
	IOVT_UINT32, 0},
	{"phy_papd_bufoffset", IOV_PHY_PAPD_BUFOFFSET, (IOVF_GET_UP | IOVF_MFG), 0,
	IOVT_UINT32, 0},
	{"phy_papd_refdb", IOV_PHY_PAPD_REFDB, (IOVF_GET_UP | IOVF_MFG), 0,
	IOVT_UINT32, 0},
	{"phy_papd_targetstopidx", IOV_PHY_PAPD_TARGETSTOPIDX, (IOVF_GET_UP | IOVF_MFG), 0,
	IOVT_UINT32, 0},
	{"phy_papd_targetpeakrx", IOV_PHY_PAPD_TARGETPEAKRX, (IOVF_GET_UP | IOVF_MFG), 0,
	IOVT_UINT32, 0},
	{"phy_papd_epssmoothen", IOV_PHY_PAPD_EPSSMOOTHEN, (IOVF_GET_UP | IOVF_MFG), 0,
	IOVT_UINT32, 0},
	{"phy_papd_epssmooth_params", IOV_PHY_PAPD_EPSSMOOTH_PARAMS, (IOVF_GET_UP | IOVF_MFG),
	0, IOVT_UINT32, 0},
#ifdef PHY_MDPD
	{"phy_mdpd_en", IOV_PHY_MDPD_EN, (IOVF_GET_UP | IOVF_MFG), 0, IOVT_UINT32, 0},
	{"phy_mdpd_en_ovrd", IOV_PHY_MDPD_EN_OVRD, IOVF_SET_DOWN, 0, IOVT_UINT32, 0},
	{"phy_mdpd_num_pwrpt", IOV_PHY_MDPD_NUM_PWRPT, (IOVF_GET_UP | IOVF_MFG), 0, IOVT_UINT32, 0},
	{"phy_mdpd_mode", IOV_PHY_MDPD_MODE, (IOVF_GET_UP | IOVF_MFG), 0, IOVT_UINT32, 0},
	{"phy_mdpd_rxeqlen", IOV_PHY_MDPD_RXEQLEN, (IOVF_GET_UP | IOVF_MFG), 0, IOVT_UINT32, 0},
	{"phy_mdpd_blfltmode", IOV_PHY_MDPD_BLFLTMODE, (IOVF_GET_UP | IOVF_MFG), 0, IOVT_UINT32, 0},
	{"phy_mdpd_calidx", IOV_PHY_MDPD_CALIDX, 0, 0,
	IOVT_BUFFER, sizeof(phy_mdpd_int8_6val_t)},
	{"phy_mdpd_lp_attn", IOV_PHY_MDPD_LP_ATTN, 0, 0,
	IOVT_BUFFER, sizeof(phy_mdpd_int8_6val_t)},
	{"phy_mdpd_pwrbpidx", IOV_PHY_MDPD_PWRBPIDX, (IOVF_GET_UP | IOVF_MFG), 0,
	IOVT_BUFFER, sizeof(phy_mdpd_int8_6val_t)},
	{"phy_mdpd_pwrbp_mode", IOV_PHY_MDPD_PWRBP_MODE, (IOVF_GET_UP | IOVF_MFG), 0,
	IOVT_BUFFER, sizeof(phy_mdpd_int8_6val_t)},
	{"phy_mdpd_pwrbp_core", IOV_PHY_MDPD_PWRBP_CORE, (IOVF_GET_UP | IOVF_MFG), 0,
	IOVT_UINT32, 0},
	{"phy_mdpd_calcoremask", IOV_PHY_MDPD_CALCOREMASK, (IOVF_GET_UP | IOVF_MFG), 0,
	IOVT_UINT32, 0},
	{"phy_mdpd_pretrain_perpt", IOV_PHY_MDPD_PRETRAIN_PERPT, 0, 0,
	IOVT_UINT32, 0},
	{"phy_mdpd_pretrain_calidx", IOV_PHY_MDPD_PRETRAIN_CALIDX, 0, 0,
	IOVT_BUFFER, sizeof(phy_mdpd_int8_6val_t)},
	{"phy_mdpd_pretrain_tiagain", IOV_PHY_MDPD_PRETRAIN_TIAGAIN, 0, 0,
	IOVT_BUFFER, sizeof(phy_mdpd_int8_6val_t)},
	{"phy_mdpd_gctrlidx", IOV_PHY_MDPD_GCTRLIDX, (IOVF_GET_UP | IOVF_MFG), 0,
	IOVT_UINT32, 0},
	{"phy_mdpd_gctrlen_ovrd", IOV_PHY_MDPD_GCTRLEN_OVRD, (IOVF_GET_UP | IOVF_MFG), 0,
	IOVT_UINT32, 0},
	{"phy_mdpd_irq_en_ovrd", IOV_PHY_MDPD_IRQ_EN_OVRD, (IOVF_GET_UP | IOVF_MFG), 0,
	IOVT_UINT32, 0},
	{"phy_mdpd_skip_maincal_ovrd", IOV_PHY_MDPD_SKIP_MAINCAL_OVRD, (IOVF_GET_UP | IOVF_MFG), 0,
	IOVT_UINT32, 0},
	{"phy_mdpd_targetpeakamam", IOV_PHY_MDPD_TARGETPEAKAMAM, (IOVF_GET_UP | IOVF_MFG), 0,
	IOVT_UINT32, 0},
	{"phy_mdpd_pamode_thres", IOV_PHY_MDPD_PAMODE_THRES, (IOVF_GET_UP | IOVF_MFG), 0,
	IOVT_UINT32, 0},
	{"phy_mdpd_tiagain", IOV_PHY_MDPD_TIAGAIN, (IOVF_GET_UP | IOVF_MFG), 0, IOVT_UINT32, 0},
	{"phy_mdpd_deltagain", IOV_PHY_MDPD_DELTAGAIN, (IOVF_GET_UP | IOVF_MFG), 0, IOVT_UINT32, 0},
	{"phy_mdpd_rxeqlnoise", IOV_PHY_MDPD_RXEQLNOISE, (IOVF_GET_UP | IOVF_MFG), 0,
	IOVT_UINT32, 0},
	{"phy_mdpd_rxeqlpretrain", IOV_PHY_MDPD_RXEQLPRETRAIN, (IOVF_GET_UP | IOVF_MFG), 0,
	IOVT_UINT32, 0},
	{"phy_mdpd_postcal", IOV_PHY_MDPD_POSTCAL, (IOVF_GET_UP | IOVF_MFG), 0,
	IOVT_UINT32, 0},
	{"phy_mdpd_wfmode", IOV_PHY_MDPD_WFMODE, (IOVF_GET_UP | IOVF_MFG), 0,
	IOVT_UINT32, 0},
	{"phy_mdpd_debooststart", IOV_PHY_MDPD_DEBOOSTSTART, (IOVF_GET_UP | IOVF_MFG), 0,
	IOVT_UINT16, 0},
	{"phy_mdpd_z2thresh", IOV_PHY_MDPD_Z2THRESH,
		(IOVF_GET_UP | IOVF_MFG), 0, IOVT_BUFFER,
		sizeof(phy_mdpd_int8_6val_t)},
	{"phy_mdpd_z3thresh", IOV_PHY_MDPD_Z3THRESH,
		(IOVF_GET_UP | IOVF_MFG), 0, IOVT_BUFFER,
		sizeof(phy_mdpd_int8_6val_t)},
	{"phy_mdpd_gain_drift_ovrd", IOV_PHY_MDPD_GAIN_DRIFT_OVRD, (IOVF_GET_UP | IOVF_MFG), 0,
	IOVT_UINT32, 0},
	{"phy_mdpd_baseindex_factor", IOV_PHY_MDPD_BASEINDEX_FACTOR,
		(IOVF_GET_UP | IOVF_MFG), 0, IOVT_BUFFER,
		sizeof(phy_mdpd_int8_4val_t)},
	{"phy_mdpd_gaindroop_degree", IOV_PHY_MDPD_GAINDROOP_DEGREE,
		(IOVF_GET_UP | IOVF_MFG), 0, IOVT_BUFFER,
		sizeof(phy_mdpd_int8_4val_t)},
	{"phy_mdpd_align_rxeql_fsm", IOV_PHY_MDPD_ALIGN_RXEQL_FSM,
		(IOVF_GET_UP | IOVF_MFG), 0, IOVT_BUFFER,
		sizeof(phy_mdpd_int8_3val_t)},
	{"phy_postfarrow_spb_en", IOV_PHY_POSTFARROW_SPB, (IOVF_GET_UP | IOVF_MFG), 0,
	IOVT_UINT32, 0},
	{"phy_mdpd_pstx", IOV_PHY_MDPD_PSTX, (IOVF_GET_UP | IOVF_MFG), 0,
	IOVT_UINT32, 0},
#endif /* PHY_MDPD */
#endif
	{"phy_papd_temp_adjust", IOV_PHY_PAPD_TEMPADJUST, (IOVF_SET_UP | IOVF_GET_UP | IOVF_MFG),
	0, IOVT_UINT32, 0},
	{"phy_skippapd", IOV_PHY_SKIPPAPD, 0, 0, IOVT_UINT8, 0},
#if defined(WLTEST) || defined(DBG_PHY_IOV) || defined(ATE_BUILD)
	{"phy_papd_en_war", IOV_PAPD_EN_WAR, (IOVF_SET_UP | IOVF_MFG), 0, IOVT_UINT8, 0},
#ifndef ATE_BUILD
	{"phy_papd_epsreadj", IOV_PHY_PAPD_EPSREADJ, (IOVF_GET_UP | IOVF_MFG), 0, IOVT_UINT32, 0},
#ifdef PHY_MDPD
	{"phy_mdpd_gain_drift_readj", IOV_PHY_MDPD_GAIN_DRIFT_READJ,
		(IOVF_GET_UP | IOVF_MFG), 0, IOVT_UINT32, 0},
#endif /* PHY_MDPD */
#endif /* !ATE_BUILD */
#endif
	{"phy_papd_dump", IOV_PHY_PAPD_DUMP, (IOVF_GET_UP | IOVF_MFG), 0, IOVT_UINT32, 0},
	{NULL, 0, 0, 0, 0, 0}
};

#include <wlc_patch.h>

static int
phy_papdcal_doiovar(void *ctx, uint32 aid,
	void *p, uint plen, void *a, uint alen, uint vsize, struct wlc_if *wlcif)
{
	phy_info_t *pi = (phy_info_t *)ctx;
	int int_val = 0;
	int err = BCME_OK;
	int32 *ret_int_ptr = (int32 *)a;

	BCM_REFERENCE(*pi);
	BCM_REFERENCE(*ret_int_ptr);

	if (plen >= (uint)sizeof(int_val))
		bcopy(p, &int_val, sizeof(int_val));

	switch (aid) {
#if defined(WLTEST) || defined(BCMDBG)
		case IOV_SVAL(IOV_PHY_ENABLE_EPA_DPD_2G):
		case IOV_SVAL(IOV_PHY_ENABLE_EPA_DPD_5G):
		{
			if ((int_val < 0) || (int_val > 1)) {
				err = BCME_RANGE;
				PHY_ERROR(("Value out of range\n"));
				break;
			}
			phy_papdcal_epa_dpd_set(pi, (uint8)int_val,
				(aid == IOV_SVAL(IOV_PHY_ENABLE_EPA_DPD_2G)));
			break;
		}
		case IOV_GVAL(IOV_PHY_EPACAL2GMASK): {
			*ret_int_ptr = (uint32)pi->papdcali->data->epacal2g_mask;
			break;
		}

		case IOV_SVAL(IOV_PHY_EPACAL2GMASK): {
			pi->papdcali->data->epacal2g_mask = (uint16)int_val;
			break;
		}
#endif /* defined(WLTEST) || defined(BCMDBG) */

#if defined(WLTEST)
		case IOV_GVAL(IOV_PHY_PACALIDX0):
			err = phy_papdcal_get_lut_idx0(pi, ret_int_ptr);
			break;

		case IOV_GVAL(IOV_PHY_PACALIDX1):
			err = phy_papdcal_get_lut_idx1(pi, ret_int_ptr);
			break;

		case IOV_GVAL(IOV_PHY_PACALIDX):
			err = phy_papdcal_get_idx(pi, ret_int_ptr);
			break;

		case IOV_SVAL(IOV_PHY_PACALIDX):
			err = phy_papdcal_set_idx(pi, (int32)int_val);
			break;

		case IOV_GVAL(IOV_PHY_PAPDBBMULT):
			err = phy_papdcal_get_bbmult(pi, ret_int_ptr);
			break;

		case IOV_SVAL(IOV_PHY_PAPDBBMULT):
			err = phy_papdcal_set_bbmult(pi, (int32)int_val);
			break;

		case IOV_GVAL(IOV_PHY_PAPDEXTRAEPSOFFSET):
			err = phy_papdcal_get_extraepsoffset(pi, ret_int_ptr);
			break;

		case IOV_SVAL(IOV_PHY_PAPDEXTRAEPSOFFSET):
			err = phy_papdcal_set_extraepsoffset(pi, (int32)int_val);
			break;

		case IOV_GVAL(IOV_PHY_PAPDEXTRAEPS_CORE):
			err = phy_papdcal_get_extraeps_core(pi, ret_int_ptr);
			break;

		case IOV_SVAL(IOV_PHY_PAPDEXTRAEPS_CORE):
			err = phy_papdcal_set_extraeps_core(pi, (int32)int_val);
			break;

		case IOV_GVAL(IOV_PHY_PAPDEXTRAEPSPA1_CORE):
			err = phy_papdcal_get_extraepspa1_core(pi, ret_int_ptr);
			break;

		case IOV_SVAL(IOV_PHY_PAPDEXTRAEPSPA1_CORE):
			err = phy_papdcal_set_extraepspa1_core(pi, (int32)int_val);
			break;

		case IOV_GVAL(IOV_PHY_PAPDTIAGAIN):
			err = phy_papdcal_get_tiagain(pi, ret_int_ptr);
			break;

		case IOV_SVAL(IOV_PHY_PAPDTIAGAIN):
			err = phy_papdcal_set_tiagain(pi, (int32)int_val);
			break;

		case IOV_GVAL(IOV_PAPDCOMP_DISABLE):
			err = phy_papdcal_get_comp_disable(pi, ret_int_ptr);
			break;

		case IOV_SVAL(IOV_PAPDCOMP_DISABLE):
			err = phy_papdcal_set_comp_disable(pi, (int32)int_val);
			break;

		case IOV_GVAL(IOV_PHY_PAPD_ENDEPS):
			err = phy_papdcal_get_end_epstblidx(pi, ret_int_ptr);
			break;

		case IOV_SVAL(IOV_PHY_PAPD_ENDEPS):
			err = phy_papdcal_set_end_epstblidx(pi, (int32)int_val);
			break;

		case IOV_GVAL(IOV_PHY_PAPD_EPSTBL):
			err = phy_papdcal_get_epstblsel(pi, ret_int_ptr);
			break;

		case IOV_SVAL(IOV_PHY_PAPD_EPSTBL):
			err = phy_papdcal_set_epstblsel(pi, (int32)int_val);
			break;

		case IOV_GVAL(IOV_PHY_PAPD_ABORT):
			err = phy_papdcal_get_abort(pi, ret_int_ptr);
			break;

		case IOV_SVAL(IOV_PHY_PAPD_ABORT):
			err = phy_papdcal_set_abort(pi, (int32)int_val);
			break;

		case IOV_GVAL(IOV_PHY_WBPAPD_GCTRL):
			err = phy_papdcal_get_wbpapd_gctrl(pi, ret_int_ptr);
			break;

		case IOV_SVAL(IOV_PHY_WBPAPD_GCTRL):
			err = phy_papdcal_set_wbpapd_gctrl(pi, (int32)int_val);
			break;

		case IOV_GVAL(IOV_PHY_WBPAPD_MULTITBL):
			err = phy_papdcal_get_wbpapd_multitbl(pi, ret_int_ptr);
			break;

		case IOV_SVAL(IOV_PHY_WBPAPD_MULTITBL):
			err = phy_papdcal_set_wbpapd_multitbl(pi, (int32)int_val);
			break;

		case IOV_GVAL(IOV_PHY_WBPAPD_SAMPCAPT):
			err = phy_papdcal_get_wbpapd_sampcapt(pi, ret_int_ptr);
			break;

		case IOV_SVAL(IOV_PHY_WBPAPD_SAMPCAPT):
			err = phy_papdcal_set_wbpapd_sampcapt(pi, (int32)int_val);
			break;

		case IOV_GVAL(IOV_PHY_PEAK_PSD_LIMIT):
			err = phy_papdcal_get_peak_psd_limit(pi, ret_int_ptr);
			break;

		case IOV_SVAL(IOV_PHY_PEAK_PSD_LIMIT):
			err = phy_papdcal_set_peak_psd_limit(pi, (int32)int_val);
			break;

		case IOV_GVAL(IOV_PHY_WBPAPD_TRAINING_BW):
			err = phy_papdcal_get_wbpapd_training_bw(pi, ret_int_ptr);
			break;

		case IOV_SVAL(IOV_PHY_WBPAPD_TRAINING_BW):
			err = phy_papdcal_set_wbpapd_training_bw(pi, (int32)int_val);
			break;

		case IOV_GVAL(IOV_PHY_WBPAPD_BM_PROTECT):
			err = phy_papdcal_get_wbpapd_bm_protect(pi, ret_int_ptr);
			break;

		case IOV_SVAL(IOV_PHY_WBPAPD_BM_PROTECT):
			err = phy_papdcal_set_wbpapd_bm_protect(pi, (int32)int_val);
			break;

		case IOV_GVAL(IOV_PHY_PAPD_REFDB):
			err = phy_papdcal_get_wbpapd_refdb(pi, ret_int_ptr);
			break;

		case IOV_SVAL(IOV_PHY_PAPD_REFDB):
			err = phy_papdcal_set_wbpapd_refdb(pi, (int32)int_val);
			break;

		case IOV_GVAL(IOV_PHY_PAPD_TARGETSTOPIDX):
			err = phy_papdcal_get_wbpapd_targetstopidx(pi, ret_int_ptr);
			break;

		case IOV_SVAL(IOV_PHY_PAPD_TARGETSTOPIDX):
			err = phy_papdcal_set_wbpapd_targetstopidx(pi, (int32)int_val);
			break;

		case IOV_GVAL(IOV_PHY_PAPD_BUFOFFSET):
			err = phy_papdcal_get_papd_bufoffset(pi, ret_int_ptr);
			break;

		case IOV_SVAL(IOV_PHY_PAPD_BUFOFFSET):
			err = phy_papdcal_set_papd_bufoffset(pi, (int32)int_val);
			break;

		case IOV_GVAL(IOV_PHY_PAPD_TARGETPEAKRX):
			err = phy_papdcal_get_wbpapd_targetpeakrx(pi, ret_int_ptr);
			break;

		case IOV_SVAL(IOV_PHY_PAPD_TARGETPEAKRX):
			err = phy_papdcal_set_wbpapd_targetpeakrx(pi, (int32)int_val);
			break;

		case IOV_GVAL(IOV_PHY_PAPD_EPSSMOOTHEN):
			err = phy_papdcal_get_wbpapd_epssmoothen(pi, ret_int_ptr);
			break;

		case IOV_SVAL(IOV_PHY_PAPD_EPSSMOOTHEN):
			err = phy_papdcal_set_wbpapd_epssmoothen(pi, (int32)int_val);
			break;

		case IOV_GVAL(IOV_PHY_PAPD_EPSSMOOTH_PARAMS):
			err = phy_papdcal_get_wbpapd_epssmooth_params(pi, ret_int_ptr);
			break;

		case IOV_SVAL(IOV_PHY_PAPD_EPSSMOOTH_PARAMS):
			err = phy_papdcal_set_wbpapd_epssmooth_params(pi, (int32)int_val);
			break;
#ifdef PHY_MDPD
		case IOV_GVAL(IOV_PHY_MDPD_EN):
			err = phy_papdcal_get_mdpd_en(pi, ret_int_ptr);
			break;

		case IOV_GVAL(IOV_PHY_MDPD_EN_OVRD):
			err = phy_papdcal_get_mdpd_en_ovrd(pi, ret_int_ptr);
			break;

		case IOV_SVAL(IOV_PHY_MDPD_EN_OVRD):
			err = phy_papdcal_set_mdpd_en_ovrd(pi, (int32)int_val);
			break;

		case IOV_GVAL(IOV_PHY_MDPD_NUM_PWRPT):
			err = phy_papdcal_get_mdpd_num_pwrpt(pi, ret_int_ptr);
			break;

		case IOV_SVAL(IOV_PHY_MDPD_NUM_PWRPT):
			err = phy_papdcal_set_mdpd_num_pwrpt(pi, (int32)int_val);
			break;

		case IOV_GVAL(IOV_PHY_MDPD_MODE):
			err = phy_papdcal_get_mdpd_mode(pi, ret_int_ptr);
			break;

		case IOV_SVAL(IOV_PHY_MDPD_MODE):
			err = phy_papdcal_set_mdpd_mode(pi, (int32)int_val);
			break;

		case IOV_GVAL(IOV_PHY_MDPD_RXEQLEN):
			err = phy_papdcal_get_mdpd_rxeqlen(pi, ret_int_ptr);
			break;

		case IOV_SVAL(IOV_PHY_MDPD_RXEQLEN):
			err = phy_papdcal_set_mdpd_rxeqlen(pi, (int32)int_val);
			break;

		case IOV_GVAL(IOV_PHY_MDPD_BLFLTMODE):
			err = phy_papdcal_get_mdpd_blfltmode(pi, ret_int_ptr);
			break;

		case IOV_SVAL(IOV_PHY_MDPD_BLFLTMODE):
			err = phy_papdcal_set_mdpd_blfltmode(pi, (int32)int_val);
			break;

		case IOV_GVAL(IOV_PHY_MDPD_CALIDX):
			if (alen < sizeof(phy_mdpd_int8_6val_t)) {
				err = BCME_BUFTOOSHORT;
				break;
			}
			err = phy_papdcal_get_mdpd_calidx(pi, (phy_mdpd_int8_6val_t *)a);
			break;

		case IOV_SVAL(IOV_PHY_MDPD_CALIDX):
			if (plen < sizeof(phy_mdpd_int8_6val_t)) {
				err = BCME_BUFTOOSHORT;
				break;
			}
			err = phy_papdcal_set_mdpd_calidx(pi, (phy_mdpd_int8_6val_t *)p);
			break;

		case IOV_GVAL(IOV_PHY_MDPD_LP_ATTN):
			if (alen < sizeof(phy_mdpd_int8_6val_t)) {
				err = BCME_BUFTOOSHORT;
				break;
			}
			err = phy_papdcal_get_mdpd_lp_attn(pi, (phy_mdpd_int8_6val_t *)a);
			break;

		case IOV_SVAL(IOV_PHY_MDPD_LP_ATTN):
			if (plen < sizeof(phy_mdpd_int8_6val_t)) {
				err = BCME_BUFTOOSHORT;
				break;
			}
			err = phy_papdcal_set_mdpd_lp_attn(pi, (phy_mdpd_int8_6val_t *)p);
			break;

		case IOV_GVAL(IOV_PHY_MDPD_PWRBPIDX):
			if (alen < sizeof(phy_mdpd_int8_6val_t)) {
				err = BCME_BUFTOOSHORT;
				break;
			}
			err = phy_papdcal_get_mdpd_pwrbpidx(pi,
				(phy_mdpd_int8_6val_t *)a);
			break;

		case IOV_SVAL(IOV_PHY_MDPD_PWRBPIDX):
			if (plen < sizeof(phy_mdpd_int8_6val_t)) {
				err = BCME_BUFTOOSHORT;
				break;
			}
			err = phy_papdcal_set_mdpd_pwrbpidx(pi,
				(phy_mdpd_int8_6val_t *)p);
			break;

		case IOV_GVAL(IOV_PHY_MDPD_PWRBP_MODE):
			if (alen < sizeof(phy_mdpd_int8_6val_t)) {
				err = BCME_BUFTOOSHORT;
				break;
			}
			err = phy_papdcal_get_mdpd_pwrbp_mode(pi, (phy_mdpd_int8_6val_t *)a);
			break;

		case IOV_SVAL(IOV_PHY_MDPD_PWRBP_MODE):
			if (plen < sizeof(phy_mdpd_int8_6val_t)) {
				err = BCME_BUFTOOSHORT;
				break;
			}
			err = phy_papdcal_set_mdpd_pwrbp_mode(pi, (phy_mdpd_int8_6val_t *)p);
			break;

		case IOV_GVAL(IOV_PHY_MDPD_PWRBP_CORE):
			err = phy_papdcal_get_mdpd_pwrbp_core(pi, ret_int_ptr);
			break;

		case IOV_SVAL(IOV_PHY_MDPD_PWRBP_CORE):
			err = phy_papdcal_set_mdpd_pwrbp_core(pi, (int32)int_val);
			break;

		case IOV_GVAL(IOV_PHY_MDPD_CALCOREMASK):
			err = phy_papdcal_get_mdpd_calcoremask(pi, ret_int_ptr);
			break;

		case IOV_SVAL(IOV_PHY_MDPD_CALCOREMASK):
			err = phy_papdcal_set_mdpd_calcoremask(pi, (int32)int_val);
			break;

		case IOV_GVAL(IOV_PHY_MDPD_PRETRAIN_PERPT):
			err = phy_papdcal_get_mdpd_pretrain_perpt(pi, ret_int_ptr);
			break;

		case IOV_SVAL(IOV_PHY_MDPD_PRETRAIN_PERPT):
			err = phy_papdcal_set_mdpd_pretrain_perpt(pi, (int32)int_val);
			break;

		case IOV_GVAL(IOV_PHY_MDPD_PRETRAIN_CALIDX):
			if (alen < sizeof(phy_mdpd_int8_6val_t)) {
				err = BCME_BUFTOOSHORT;
				break;
			}
			err = phy_papdcal_get_mdpd_pretrain_calidx(pi, (phy_mdpd_int8_6val_t *)a);
			break;

		case IOV_SVAL(IOV_PHY_MDPD_PRETRAIN_CALIDX):
			if (plen < sizeof(phy_mdpd_int8_6val_t)) {
				err = BCME_BUFTOOSHORT;
				break;
			}
			err = phy_papdcal_set_mdpd_pretrain_calidx(pi, (phy_mdpd_int8_6val_t *)p);
			break;

		case IOV_GVAL(IOV_PHY_MDPD_PRETRAIN_TIAGAIN):
			if (alen < sizeof(phy_mdpd_int8_6val_t)) {
				err = BCME_BUFTOOSHORT;
				break;
			}
			err = phy_papdcal_get_mdpd_pretrain_tiagain(pi, (phy_mdpd_int8_6val_t *)a);
			break;

		case IOV_SVAL(IOV_PHY_MDPD_PRETRAIN_TIAGAIN):
			if (plen < sizeof(phy_mdpd_int8_6val_t)) {
				err = BCME_BUFTOOSHORT;
				break;
			}
			err = phy_papdcal_set_mdpd_pretrain_tiagain(pi, (phy_mdpd_int8_6val_t *)p);
			break;

		case IOV_GVAL(IOV_PHY_MDPD_GCTRLIDX):
			err = phy_papdcal_get_mdpd_gctrlidx(pi, ret_int_ptr);
			break;

		case IOV_SVAL(IOV_PHY_MDPD_GCTRLIDX):
			err = phy_papdcal_set_mdpd_gctrlidx(pi, (int32)int_val);
			break;

		case IOV_GVAL(IOV_PHY_MDPD_GCTRLEN_OVRD):
			err = phy_papdcal_get_mdpd_gctrlen_ovrd(pi, ret_int_ptr);
			break;

		case IOV_SVAL(IOV_PHY_MDPD_GCTRLEN_OVRD):
			err = phy_papdcal_set_mdpd_gctrlen_ovrd(pi, (int32)int_val);
			break;

		case IOV_GVAL(IOV_PHY_MDPD_IRQ_EN_OVRD):
			err = phy_papdcal_get_mdpd_irq_en_ovrd(pi, ret_int_ptr);
			break;

		case IOV_SVAL(IOV_PHY_MDPD_IRQ_EN_OVRD):
			err = phy_papdcal_set_mdpd_irq_en_ovrd(pi, (int32)int_val);
			break;

		case IOV_GVAL(IOV_PHY_MDPD_SKIP_MAINCAL_OVRD):
			err = phy_papdcal_get_mdpd_skip_maincal_ovrd(pi, ret_int_ptr);
			break;

		case IOV_SVAL(IOV_PHY_MDPD_SKIP_MAINCAL_OVRD):
			err = phy_papdcal_set_mdpd_skip_maincal_ovrd(pi, (int32)int_val);
			break;

		case IOV_GVAL(IOV_PHY_MDPD_TARGETPEAKAMAM):
			err = phy_papdcal_get_mdpd_targetpeakamam(pi, ret_int_ptr);
			break;

		case IOV_SVAL(IOV_PHY_MDPD_TARGETPEAKAMAM):
			err = phy_papdcal_set_mdpd_targetpeakamam(pi, (int32)int_val);
			break;

		case IOV_GVAL(IOV_PHY_MDPD_PAMODE_THRES):
			err = phy_papdcal_get_mdpd_pamode_thres(pi, ret_int_ptr);
			break;

		case IOV_SVAL(IOV_PHY_MDPD_PAMODE_THRES):
			err = phy_papdcal_set_mdpd_pamode_thres(pi, (int32)int_val);
			break;

		case IOV_GVAL(IOV_PHY_MDPD_TIAGAIN):
			err = phy_papdcal_get_mdpd_tiagain(pi, ret_int_ptr);
			break;

		case IOV_SVAL(IOV_PHY_MDPD_TIAGAIN):
			err = phy_papdcal_set_mdpd_tiagain(pi, (int32)int_val);
			break;

		case IOV_GVAL(IOV_PHY_MDPD_DELTAGAIN):
			err = phy_papdcal_get_mdpd_deltagain(pi, ret_int_ptr);
			break;

		case IOV_SVAL(IOV_PHY_MDPD_DELTAGAIN):
			err = phy_papdcal_set_mdpd_deltagain(pi, (int32)int_val);
			break;

		case IOV_GVAL(IOV_PHY_MDPD_RXEQLNOISE):
			err = phy_papdcal_get_mdpd_rxeqlnoise(pi, ret_int_ptr);
			break;

		case IOV_SVAL(IOV_PHY_MDPD_RXEQLNOISE):
			err = phy_papdcal_set_mdpd_rxeqlnoise(pi, (int32)int_val);
			break;

		case IOV_GVAL(IOV_PHY_MDPD_RXEQLPRETRAIN):
			err = phy_papdcal_get_mdpd_rxeql_pretrain_en(pi, ret_int_ptr);
			break;

		case IOV_SVAL(IOV_PHY_MDPD_RXEQLPRETRAIN):
			err = phy_papdcal_set_mdpd_rxeql_pretrain_en(pi, (int32)int_val);
			break;

		case IOV_GVAL(IOV_PHY_MDPD_POSTCAL):
			err = phy_papdcal_get_mdpd_post_cal_en(pi, ret_int_ptr);
			break;

		case IOV_SVAL(IOV_PHY_MDPD_POSTCAL):
			err = phy_papdcal_set_mdpd_post_cal_en(pi, (int32)int_val);
			break;

		case IOV_GVAL(IOV_PHY_POSTFARROW_SPB):
			err = phy_papdcal_get_postfarrow_spb_en(pi, ret_int_ptr);
			break;

		case IOV_SVAL(IOV_PHY_POSTFARROW_SPB):
			err = phy_papdcal_set_postfarrow_spb_en(pi, (int32)int_val);
			break;

		case IOV_GVAL(IOV_PHY_MDPD_PSTX):
			err = phy_papdcal_get_mdpd_pstx(pi, ret_int_ptr);
			break;

		case IOV_SVAL(IOV_PHY_MDPD_PSTX):
			err = phy_papdcal_set_mdpd_pstx(pi, (int32)int_val);
			break;

		case IOV_GVAL(IOV_PHY_MDPD_WFMODE):
			err = phy_papdcal_get_mdpd_wf_mode(pi, ret_int_ptr);
			break;

		case IOV_SVAL(IOV_PHY_MDPD_WFMODE):
			err = phy_papdcal_set_mdpd_wf_mode(pi, (int32)int_val);
			break;

		case IOV_GVAL(IOV_PHY_MDPD_DEBOOSTSTART):
			err = phy_papdcal_get_mdpd_debooststart(pi, ret_int_ptr);
			break;

		case IOV_SVAL(IOV_PHY_MDPD_DEBOOSTSTART):
			err = phy_papdcal_set_mdpd_debooststart(pi, (int32)int_val);
			break;

		case IOV_GVAL(IOV_PHY_MDPD_Z2THRESH):
			if (alen < sizeof(phy_mdpd_int8_6val_t)) {
				err = BCME_BUFTOOSHORT;
				break;
			}
			err = phy_papdcal_get_mdpd_z2thresh(pi,
				(phy_mdpd_int8_6val_t *)a);
			break;

		case IOV_SVAL(IOV_PHY_MDPD_Z2THRESH):
			if (plen < sizeof(phy_mdpd_int8_6val_t)) {
				err = BCME_BUFTOOSHORT;
				break;
			}
			err = phy_papdcal_set_mdpd_z2thresh(pi,
				(phy_mdpd_int8_6val_t *)p);
			break;

		case IOV_GVAL(IOV_PHY_MDPD_Z3THRESH):
			if (alen < sizeof(phy_mdpd_int8_6val_t)) {
				err = BCME_BUFTOOSHORT;
				break;
			}
			err = phy_papdcal_get_mdpd_z3thresh(pi,
				(phy_mdpd_int8_6val_t *)a);
			break;

		case IOV_SVAL(IOV_PHY_MDPD_Z3THRESH):
			if (plen < sizeof(phy_mdpd_int8_6val_t)) {
				err = BCME_BUFTOOSHORT;
				break;
			}
			err = phy_papdcal_set_mdpd_z3thresh(pi,
				(phy_mdpd_int8_6val_t *)p);
			break;

		case IOV_GVAL(IOV_PHY_MDPD_GAIN_DRIFT_OVRD):
			err = phy_papdcal_get_mdpd_gain_drift_ovrd(pi, ret_int_ptr);
			break;

		case IOV_SVAL(IOV_PHY_MDPD_GAIN_DRIFT_OVRD):
			err = phy_papdcal_set_mdpd_gain_drift_ovrd(pi, (int32)int_val);
			break;

		case IOV_GVAL(IOV_PHY_MDPD_BASEINDEX_FACTOR):
			if (alen < sizeof(phy_mdpd_int8_4val_t)) {
				err = BCME_BUFTOOSHORT;
				break;
			}
			err = phy_papdcal_get_mdpd_baseindex_factor(pi,
				(phy_mdpd_int8_4val_t *)a);
			break;

		case IOV_SVAL(IOV_PHY_MDPD_BASEINDEX_FACTOR):
			if (plen < sizeof(int8)) {
				err = BCME_BUFTOOSHORT;
				break;
			}
			if (plen < sizeof(phy_mdpd_int8_4val_t)) {
				phy_mdpd_int8_4val_t factor;
				int8 val = *(int8 *)p;
				int i;
				for (i = 0; i < WLC_TXCORE_MAX; i++) {
					factor.val[i] = val;
				}
				err = phy_papdcal_set_mdpd_baseindex_factor(pi, &factor);
			} else {
				err = phy_papdcal_set_mdpd_baseindex_factor(pi,
					(phy_mdpd_int8_4val_t *)p);
			}
			break;

		case IOV_GVAL(IOV_PHY_MDPD_GAINDROOP_DEGREE):
			if (alen < sizeof(phy_mdpd_int8_4val_t)) {
				err = BCME_BUFTOOSHORT;
				break;
			}
			err = phy_papdcal_get_mdpd_gaindroop_degree(pi,
				(phy_mdpd_int8_4val_t *)a);
			break;

		case IOV_SVAL(IOV_PHY_MDPD_GAINDROOP_DEGREE):
			if (plen < sizeof(int8)) {
				err = BCME_BUFTOOSHORT;
				break;
			}
			if (plen < sizeof(phy_mdpd_int8_4val_t)) {
				phy_mdpd_int8_4val_t degree;
				int8 val = *(int8 *)p;
				int i;
				for (i = 0; i < WLC_TXCORE_MAX; i++) {
					degree.val[i] = val;
				}
				err = phy_papdcal_set_mdpd_gaindroop_degree(pi, &degree);
			} else {
				err = phy_papdcal_set_mdpd_gaindroop_degree(pi,
					(phy_mdpd_int8_4val_t *)p);
			}
			break;

		case IOV_GVAL(IOV_PHY_MDPD_ALIGN_RXEQL_FSM):
			if (alen < sizeof(phy_mdpd_int8_3val_t)) {
				err = BCME_BUFTOOSHORT;
				break;
			}
			err = phy_papdcal_get_mdpd_align_rxeql_fsm(pi,
				(phy_mdpd_int8_3val_t *)a);
			break;

		case IOV_SVAL(IOV_PHY_MDPD_ALIGN_RXEQL_FSM):
			if (plen < sizeof(int8)) {
				err = BCME_BUFTOOSHORT;
				break;
			} else {
				phy_mdpd_int8_3val_t fsm;

				if (plen >= sizeof(int32)) {
					int32 *params32 = (int32 *)p;
					fsm.val[0] = (int8)params32[0];
					fsm.val[1] = (plen < 2 * sizeof(int32)) ?
						-128 : (int8)params32[1];
					fsm.val[2] = (plen < 3 * sizeof(int32)) ?
						-128 : (int8)params32[2];
				} else {
					int8 *params8 = (int8 *)p;
					fsm.val[0] = params8[0];
					fsm.val[1] = (plen < 2 * sizeof(int8)) ? -128 : params8[1];
					fsm.val[2] = (plen < 3 * sizeof(int8)) ? -128 : params8[2];
				}

				err = phy_papdcal_set_mdpd_align_rxeql_fsm(pi, &fsm);
			}
			break;
#endif /* PHY_MDPD */
#endif
		case IOV_GVAL(IOV_PHY_PAPD_TEMPADJUST):
			err = phy_papdcal_get_temp_adjust(pi, ret_int_ptr);
			break;

		case IOV_SVAL(IOV_PHY_PAPD_TEMPADJUST):
			err = phy_papdcal_set_temp_adjust(pi, (int32)int_val);
			break;

		case IOV_SVAL(IOV_PHY_SKIPPAPD):
			if ((int_val != 0) && (int_val != 1)) {
				err = BCME_RANGE;
				break;
			}
			err = phy_papdcal_set_skip(pi, (uint8)int_val);
			break;

		case IOV_GVAL(IOV_PHY_SKIPPAPD):
			err = phy_papdcal_get_skip(pi, ret_int_ptr);
			break;

#if defined(WLTEST) || defined(DBG_PHY_IOV) || defined(ATE_BUILD)
		case IOV_SVAL(IOV_PAPD_EN_WAR):
			wlapi_bmac_write_shm(pi->sh->physhim, M_PAPDOFF_MCS(pi), (uint16)int_val);
			break;

		case IOV_GVAL(IOV_PAPD_EN_WAR):
			*ret_int_ptr = wlapi_bmac_read_shm(pi->sh->physhim, M_PAPDOFF_MCS(pi));
			break;
#ifndef ATE_BUILD
		case IOV_GVAL(IOV_PHY_PAPD_EPSREADJ):
			err = phy_papdcal_get_epsreadj(pi, ret_int_ptr);
			break;

#ifdef PHY_MDPD
		case IOV_GVAL(IOV_PHY_MDPD_GAIN_DRIFT_READJ):
			err = phy_papdcal_get_mdpd_gain_drift_readj(pi, ret_int_ptr);
			break;
#endif /* PHY_MDPD */
#endif /* !ATE_BUILD */
#endif
		case IOV_GVAL(IOV_PHY_PAPD_DUMP):
			err = phy_papdcal_get_dump(pi, ret_int_ptr);
			break;

		case IOV_SVAL(IOV_PHY_PAPD_DUMP):
			err = phy_papdcal_set_dump(pi, (int32)int_val);
			break;

		default:
			err = BCME_UNSUPPORTED;
			break;
	}

	return err;
}

/* register iovar table to the system */
int
BCMATTACHFN(phy_papdcal_register_iovt)(phy_info_t *pi, wlc_iocv_info_t *ii)
{
	wlc_iovt_desc_t iovd;
#if defined(WLC_PATCH_IOCTL)
	wlc_iov_disp_fn_t disp_fn = IOV_PATCH_FN;
	const bcm_iovar_t *patch_table = IOV_PATCH_TBL;
#else
	wlc_iov_disp_fn_t disp_fn = NULL;
	const bcm_iovar_t* patch_table = NULL;
#endif /* WLC_PATCH_IOCTL */

	ASSERT(ii != NULL);

	wlc_iocv_init_iovd(phy_papdcal_iovars,
	                   NULL, NULL,
	                   phy_papdcal_doiovar, disp_fn, patch_table, pi,
	                   &iovd);

	return wlc_iocv_register_iovt(ii, &iovd);
}
