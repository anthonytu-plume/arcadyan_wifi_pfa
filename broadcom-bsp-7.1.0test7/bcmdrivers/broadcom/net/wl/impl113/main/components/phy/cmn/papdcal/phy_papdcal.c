/*
 * PAPD CAL module implementation.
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
 * $Id: phy_papdcal.c 879631 2026-09-25 22:24:23Z $
 */

#include <phy_cfg.h>
#include <typedefs.h>
#include <bcmdefs.h>
#include <bcmutils.h>
#include <bcmendian.h>
#include <phy_dbg.h>
#include <phy_mem.h>
#include "phy_type_papdcal.h"
#include <phy_rstr.h>
#include <phy_papdcal.h>
#include <phy_utils_var.h>
#include <phy_papdcal_api.h>

/* module private states */
struct phy_papdcal_priv_info {
	phy_info_t				*pi;		/* PHY info ptr */
	phy_type_papdcal_fns_t	*fns;		/* Function ptr */
};

/* module private states memory layout */
typedef struct phy_papdcal_mem {
	phy_papdcal_info_t		cmn_info;
	phy_type_papdcal_fns_t	fns;
	phy_papdcal_priv_info_t priv;
	phy_papdcal_data_t data;
} phy_papdcal_mem_t;

/* local function declaration */
static int phy_papdcal_init_cb(phy_init_ctx_t *ctx);
static bool phy_papdcal_wd_epsreadj(phy_wd_ctx_t *ctx);

#if defined(BCMDBG)
static int phy_papdcal_dump(void *ctx, struct bcmstrbuf *b);
#endif

static const char BCMATTACHDATA(rstr_txwbpapden)[] = "txwbpapden";

/* attach/detach */
phy_papdcal_info_t *
BCMATTACHFN(phy_papdcal_attach)(phy_info_t *pi)
{
	phy_papdcal_info_t *cmn_info = NULL;
	BCM_REFERENCE(rstr_txwbpapden);

	PHY_CAL(("%s\n", __FUNCTION__));

	/* allocate attach info storage */
	if ((cmn_info = phy_malloc(pi, sizeof(phy_papdcal_mem_t))) == NULL) {
		PHY_ERROR(("%s: phy_malloc failed\n", __FUNCTION__));
		goto fail;
	}

	/* Initialize params */
	cmn_info->priv = &((phy_papdcal_mem_t *)cmn_info)->priv;
	cmn_info->priv->pi = pi;
	cmn_info->priv->fns = &((phy_papdcal_mem_t *)cmn_info)->fns;
	cmn_info->data = &((phy_papdcal_mem_t *)cmn_info)->data;

	cmn_info->data->epacal2g = (uint8) (PHY_GETINTVAR_DEFAULT_SLICE(pi, rstr_epacal2g, 0));
	cmn_info->data->epacal5g = (uint8) (PHY_GETINTVAR_DEFAULT_SLICE(pi, rstr_epacal5g, 0));
	cmn_info->data->epacal2g_mask = (uint16) (PHY_GETINTVAR_DEFAULT_SLICE(pi,
		rstr_epacal2g_mask, 0x3fff));
	cmn_info->data->epacal2g |= (pi->epagain2g >> 2) & 1;
	cmn_info->data->epacal5g |= (pi->epagain5g >> 2) & 1;

	/* init the papdcal states */
#if defined(WL_WBPAPD) && !defined(WL_WBPAPD_DISABLED)
	pi->ff._wbpapd = (bool)PHY_GETINTVAR_DEFAULT(pi, rstr_txwbpapden, 0);
	/* the preferred mechanism for > 133 is to rely on nvram setting instead of hard coding */
	/* TODO 6711: no nvram so hard coding to enable wbpapd, for now */
	if (ACREV_IS(pi->pubpi->phy_rev, 132) ||
	    ACREV_IS(pi->pubpi->phy_rev, 133) || ACREV_IS(pi->pubpi->phy_rev, 137) ||
	    ACREV_IS(pi->pubpi->phy_rev, 139) || ACREV_IS(pi->pubpi->phy_rev, 140) ||
	    ACREV_IS(pi->pubpi->phy_rev, 141) || ACREV_IS(pi->pubpi->phy_rev, 142) ||
	    ACREV_IS(pi->pubpi->phy_rev, 143))
		pi->ff._wbpapd = TRUE;
#else
	pi->ff._wbpapd = FALSE;
#endif /* WL_WBPAPD */

	/* register init fn */
	if (phy_init_add_init_fn(pi->initi, phy_papdcal_init_cb, cmn_info,
		PHY_INIT_PAPDCAL) != BCME_OK) {
		PHY_ERROR(("%s: phy_init_add_init_fn failed\n", __FUNCTION__));
		goto fail;
	}

	/* register watchdog fn */
	if (phy_wd_add_fn(pi->wdi, phy_papdcal_wd_epsreadj, cmn_info,
	                PHY_WD_PRD_1TICK, PHY_WD_1TICK_PAPDCAL_EPSREADJ,
	                PHY_WD_FLAG_DEF_SKIP | PHY_WD_FLAG_MCHAN_AWARE) != BCME_OK) {
		PHY_ERROR(("%s: phy_wd_add_fn failed\n", __FUNCTION__));
		goto fail;
	}

#if defined(BCMDBG)
	/* register dump callback */
	phy_dbg_add_dump_fns(pi, "papdcal", phy_papdcal_dump, NULL, cmn_info);
#endif

	return cmn_info;

	/* error */
fail:
	phy_papdcal_detach(cmn_info);
	return NULL;
}

void
BCMATTACHFN(phy_papdcal_detach)(phy_papdcal_info_t *cmn_info)
{
	PHY_CAL(("%s\n", __FUNCTION__));

	/* Malloc has failed. No cleanup is necessary here. */
	if (!cmn_info) {
		PHY_INFORM(("%s: null papdcal module\n", __FUNCTION__));
		return;
	}

	phy_mfree(cmn_info->priv->pi, cmn_info, sizeof(phy_papdcal_mem_t));
}

/* register phy type specific implementations */
int
BCMATTACHFN(phy_papdcal_register_impl)(phy_papdcal_info_t *cmn_info, phy_type_papdcal_fns_t *fns)
{
	PHY_CAL(("%s\n", __FUNCTION__));

	ASSERT(cmn_info);

	*cmn_info->priv->fns = *fns;

	return BCME_OK;
}

void
BCMATTACHFN(phy_papdcal_unregister_impl)(phy_papdcal_info_t *cmn_info)
{
	PHY_CAL(("%s\n", __FUNCTION__));

	ASSERT(cmn_info);

	cmn_info->priv->fns = NULL;
}

/* papdcal init processing */
static int
WLBANDINITFN(phy_papdcal_init_cb)(phy_init_ctx_t *ctx)
{
	PHY_CAL(("%s\n", __FUNCTION__));

		return BCME_OK;
}

/* watchdog callback */
static bool
phy_papdcal_wd_epsreadj(phy_wd_ctx_t *ctx)
{
	phy_papdcal_info_t *papdcali = (phy_papdcal_info_t *)ctx;
	phy_type_papdcal_fns_t *fns = papdcali->priv->fns;
	if (fns->wd_epsreadj != NULL) {
		(fns->wd_epsreadj)(fns->ctx);
	}
	return TRUE;
}

bool
phy_papdcal_epacal(phy_papdcal_info_t *papdcali)
{
	return papdcali->data->epacal2g || papdcali->data->epacal5g;
}

bool
phy_papdcal_epapd(phy_papdcal_info_t *papdcali)
{
	return PHY_EPAPD(papdcali->priv->pi);
}

#if defined(WLTEST) || defined(BCMDBG)
void
phy_papdcal_epa_dpd_set(phy_info_t *pi, uint8 enab_epa_dpd, bool in_2g_band)
{
	phy_papdcal_info_t *papdi = pi->papdcali;
	phy_type_papdcal_fns_t *fns = papdi->priv->fns;

	PHY_TRACE(("%s\n", __FUNCTION__));

	if (fns->epa_dpd_set != NULL) {
		(fns->epa_dpd_set)(fns->ctx, enab_epa_dpd, in_2g_band);
	} else {
		PHY_INFORM(("%s: No phy specific function\n", __FUNCTION__));
	}
}
#endif /* defined(WLTEST) || defined(BCMDBG) */

#if defined(BCMDBG)
static int
phy_papdcal_dump(void *ctx, struct bcmstrbuf *b)
{
	return BCME_OK;
}
#endif

#if (defined(WLTEST) || defined(WLPKTENG))
bool
wlc_phy_isperratedpden(phy_info_t *pi)
{
	phy_papdcal_info_t *info;
	phy_type_papdcal_fns_t *fns;

	ASSERT(pi != NULL);
	info = pi->papdcali;
	fns = info->priv->fns;

	if (fns->isperratedpden != NULL) {
		return (fns->isperratedpden)(fns->ctx);
	}
	else {
		return FALSE;
	}
}

void
wlc_phy_perratedpdset(phy_info_t *pi, bool enable)
{
	phy_papdcal_info_t *info;
	phy_type_papdcal_fns_t *fns;

	ASSERT(pi != NULL);
	info = pi->papdcali;
	fns = info->priv->fns;

	if (fns->perratedpdset != NULL)
		(fns->perratedpdset)(fns->ctx, enable);
}
#endif

#if defined(WLTEST)
int phy_papdcal_get_lut_idx0(phy_info_t *pi, int32* idx)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;
	if (fns->get_idx0 != NULL) {
		return (fns->get_idx0)(fns->ctx, idx);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int phy_papdcal_get_lut_idx1(phy_info_t *pi, int32* idx)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;
	if (fns->get_idx1 != NULL) {
		return (fns->get_idx1)(fns->ctx, idx);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_get_idx(phy_info_t *pi, int32* idx)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->get_idx != NULL) {
		return (fns->get_idx)(fns->ctx, idx);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_set_idx(phy_info_t *pi, int32 idx)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->set_idx != NULL) {
		return (fns->set_idx)(fns->ctx, idx);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_get_bbmult(phy_info_t *pi, int32* bbmult)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->get_bbmult != NULL) {
		return (fns->get_bbmult)(fns->ctx, bbmult);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_set_bbmult(phy_info_t *pi, int32 bbmult)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->set_bbmult != NULL) {
		return (fns->set_bbmult)(fns->ctx, bbmult);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_get_extraepsoffset(phy_info_t *pi, int32* extraepsoffset)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->get_extraepsoffset != NULL) {
		return (fns->get_extraepsoffset)(fns->ctx, extraepsoffset);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_set_extraepsoffset(phy_info_t *pi, int32 extraepsoffset)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->set_extraepsoffset != NULL) {
		return (fns->set_extraepsoffset)(fns->ctx, extraepsoffset);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_get_extraeps_core(phy_info_t *pi, int32* extraeps_core)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->get_extraeps_core != NULL) {
		return (fns->get_extraeps_core)(fns->ctx, extraeps_core);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_set_extraeps_core(phy_info_t *pi, int32 extraeps_core)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->set_extraeps_core != NULL) {
		return (fns->set_extraeps_core)(fns->ctx, extraeps_core);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_get_extraepspa1_core(phy_info_t *pi, int32* extraepspa1_core)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->get_extraepspa1_core != NULL) {
		return (fns->get_extraepspa1_core)(fns->ctx, extraepspa1_core);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_set_extraepspa1_core(phy_info_t *pi, int32 extraepspa1_core)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->set_extraepspa1_core != NULL) {
		return (fns->set_extraepspa1_core)(fns->ctx, extraepspa1_core);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_get_tiagain(phy_info_t *pi, int32* tiagain)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->get_tiagain != NULL) {
		return (fns->get_tiagain)(fns->ctx, tiagain);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_set_tiagain(phy_info_t *pi, int32 tiagain)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->set_tiagain != NULL) {
		return (fns->set_tiagain)(fns->ctx, tiagain);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_get_comp_disable(phy_info_t *pi, int32* comp_disable)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->get_comp_disable != NULL) {
		return (fns->get_comp_disable)(fns->ctx, comp_disable);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_set_comp_disable(phy_info_t *pi, int8 comp_disable)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->set_comp_disable != NULL) {
		return (fns->set_comp_disable)(fns->ctx, comp_disable);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_get_end_epstblidx(phy_info_t *pi, int32* end_epstblidx)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->get_end_epstblidx != NULL) {
		return (fns->get_end_epstblidx)(fns->ctx, end_epstblidx);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_set_end_epstblidx(phy_info_t *pi, int32 end_epstblidx)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->set_end_epstblidx != NULL) {
		return (fns->set_end_epstblidx)(fns->ctx, end_epstblidx);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_get_epstblsel(phy_info_t *pi, int32* epstblsel)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->get_epstblsel != NULL) {
		return (fns->get_epstblsel)(fns->ctx, epstblsel);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_set_epstblsel(phy_info_t *pi, int32 epstblsel)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->set_epstblsel != NULL) {
		return (fns->set_epstblsel)(fns->ctx, epstblsel);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_get_abort(phy_info_t *pi, int32* papd_abort)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->get_abort != NULL) {
		return (fns->get_abort)(fns->ctx, papd_abort);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_set_abort(phy_info_t *pi, int32 papd_abort)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->set_abort != NULL) {
		return (fns->set_abort)(fns->ctx, papd_abort);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_get_wbpapd_gctrl(phy_info_t *pi, int32* wbpapd_gctrl)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->get_wbpapd_gctrl != NULL) {
		return (fns->get_wbpapd_gctrl)(fns->ctx, wbpapd_gctrl);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_set_wbpapd_gctrl(phy_info_t *pi, int32 wbpapd_gctrl)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->set_wbpapd_gctrl != NULL) {
		return (fns->set_wbpapd_gctrl)(fns->ctx, wbpapd_gctrl);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_get_wbpapd_multitbl(phy_info_t *pi, int32* wbpapd_multitbl)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->get_wbpapd_multitbl != NULL) {
		return (fns->get_wbpapd_multitbl)(fns->ctx, wbpapd_multitbl);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_set_wbpapd_multitbl(phy_info_t *pi, int32 wbpapd_multitbl)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->set_wbpapd_multitbl != NULL) {
		return (fns->set_wbpapd_multitbl)(fns->ctx, wbpapd_multitbl);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_get_wbpapd_sampcapt(phy_info_t *pi, int32* wbpapd_sampcapt)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->get_wbpapd_sampcapt != NULL) {
		return (fns->get_wbpapd_sampcapt)(fns->ctx, wbpapd_sampcapt);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_set_wbpapd_sampcapt(phy_info_t *pi, int32 wbpapd_sampcapt)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;
	if (wbpapd_sampcapt < -1 || wbpapd_sampcapt >= PHYCORENUM(pi->pubpi->phy_corenum)) {
		return BCME_ERROR;
	}

	if (fns->set_wbpapd_sampcapt != NULL) {
		return (fns->set_wbpapd_sampcapt)(fns->ctx, wbpapd_sampcapt);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_get_peak_psd_limit(phy_info_t *pi, int32* peak_psd_limit)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->get_peak_psd_limit != NULL) {
		return (fns->get_peak_psd_limit)(fns->ctx, peak_psd_limit);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_set_peak_psd_limit(phy_info_t *pi, int32 peak_psd_limit)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->set_peak_psd_limit != NULL) {
		return (fns->set_peak_psd_limit)(fns->ctx, peak_psd_limit);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_get_wbpapd_training_bw(phy_info_t *pi, int32* training_bw)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->get_wbpapd_training_bw != NULL) {
		return (fns->get_wbpapd_training_bw)(fns->ctx, training_bw);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_set_wbpapd_training_bw(phy_info_t *pi, int32 training_bw)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->set_wbpapd_training_bw != NULL) {
		return (fns->set_wbpapd_training_bw)(fns->ctx, training_bw);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_get_wbpapd_bm_protect(phy_info_t *pi, int32* bm_protect)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->get_wbpapd_bm_protect != NULL) {
		return (fns->get_wbpapd_bm_protect)(fns->ctx, bm_protect);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_set_wbpapd_bm_protect(phy_info_t *pi, int32 bm_protect)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->set_wbpapd_bm_protect != NULL) {
		return (fns->set_wbpapd_bm_protect)(fns->ctx, bm_protect);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_get_wbpapd_refdb(phy_info_t *pi, int32* refdb)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->get_wbpapd_refdb != NULL) {
		return (fns->get_wbpapd_refdb)(fns->ctx, refdb);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_set_wbpapd_refdb(phy_info_t *pi, int32 refdb)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->set_wbpapd_refdb != NULL) {
		return (fns->set_wbpapd_refdb)(fns->ctx, refdb);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_get_wbpapd_targetstopidx(phy_info_t *pi, int32* targetstopidx)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->get_wbpapd_targetstopidx != NULL) {
		return (fns->get_wbpapd_targetstopidx)(fns->ctx, targetstopidx);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_set_wbpapd_targetstopidx(phy_info_t *pi, int32 targetstopidx)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->set_wbpapd_targetstopidx != NULL) {
		return (fns->set_wbpapd_targetstopidx)(fns->ctx, targetstopidx);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_get_papd_bufoffset(phy_info_t *pi, int32* bufoffset)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;
	if (fns->get_papd_bufoffset != NULL) {
		return (fns->get_papd_bufoffset)(fns->ctx, bufoffset);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_set_papd_bufoffset(phy_info_t *pi, int32 bufoffset)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;
	if (fns->set_papd_bufoffset != NULL) {
		return (fns->set_papd_bufoffset)(fns->ctx, bufoffset);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_get_wbpapd_targetpeakrx(phy_info_t *pi, int32* targetpeakrx)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->get_wbpapd_targetpeakrx != NULL) {
		return (fns->get_wbpapd_targetpeakrx)(fns->ctx, targetpeakrx);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_set_wbpapd_targetpeakrx(phy_info_t *pi, int32 targetpeakrx)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->set_wbpapd_targetpeakrx != NULL) {
		return (fns->set_wbpapd_targetpeakrx)(fns->ctx, targetpeakrx);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_get_wbpapd_epssmoothen(phy_info_t *pi, int32* epssmoothen)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->get_wbpapd_epssmoothen != NULL) {
		return (fns->get_wbpapd_epssmoothen)(fns->ctx, epssmoothen);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_set_wbpapd_epssmoothen(phy_info_t *pi, int32 epssmoothen)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->set_wbpapd_epssmoothen != NULL) {
		return (fns->set_wbpapd_epssmoothen)(fns->ctx, epssmoothen);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_get_wbpapd_epssmooth_params(phy_info_t *pi, int32* epssmooth_params)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->get_wbpapd_epssmooth_params != NULL) {
		return (fns->get_wbpapd_epssmooth_params)(fns->ctx, epssmooth_params);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_set_wbpapd_epssmooth_params(phy_info_t *pi, int32 epssmooth_params)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->set_wbpapd_epssmooth_params != NULL) {
		return (fns->set_wbpapd_epssmooth_params)(fns->ctx, epssmooth_params);
	} else {
		return BCME_UNSUPPORTED;
	}
}

#ifdef PHY_MDPD
int
phy_papdcal_get_mdpd_en(phy_info_t *pi, int32* mdpd_en)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->get_mdpd_en != NULL) {
		return (fns->get_mdpd_en)(fns->ctx, mdpd_en);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_get_mdpd_en_ovrd(phy_info_t *pi, int32* mdpd_en_ovrd)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->get_mdpd_en_ovrd != NULL) {
		return (fns->get_mdpd_en_ovrd)(fns->ctx, mdpd_en_ovrd);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_set_mdpd_en_ovrd(phy_info_t *pi, int32 mdpd_en_ovrd)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->set_mdpd_en_ovrd != NULL) {
		return (fns->set_mdpd_en_ovrd)(fns->ctx, mdpd_en_ovrd);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_get_mdpd_num_pwrpt(phy_info_t *pi, int32* num_pwrpt)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->get_mdpd_num_pwrpt != NULL) {
		return (fns->get_mdpd_num_pwrpt)(fns->ctx, num_pwrpt);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_set_mdpd_num_pwrpt(phy_info_t *pi, int32 num_pwrpt)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->set_mdpd_num_pwrpt != NULL) {
		return (fns->set_mdpd_num_pwrpt)(fns->ctx, num_pwrpt);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_get_mdpd_mode(phy_info_t *pi, int32* mdpd_mode)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->get_mdpd_mode != NULL) {
		return (fns->get_mdpd_mode)(fns->ctx, mdpd_mode);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_set_mdpd_mode(phy_info_t *pi, int32 mdpd_mode)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->set_mdpd_mode != NULL) {
		return (fns->set_mdpd_mode)(fns->ctx, mdpd_mode);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_get_mdpd_rxeqlen(phy_info_t *pi, int32* mdpd_rxEqlEn)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->get_mdpd_rxeqlen != NULL) {
		return (fns->get_mdpd_rxeqlen)(fns->ctx, mdpd_rxEqlEn);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_set_mdpd_rxeqlen(phy_info_t *pi, int32 mdpd_rxEqlEn)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->set_mdpd_rxeqlen != NULL) {
		return (fns->set_mdpd_rxeqlen)(fns->ctx, mdpd_rxEqlEn);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_get_mdpd_blfltmode(phy_info_t *pi, int32* mdpd_blFltMode)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->get_mdpd_blfltmode != NULL) {
		return (fns->get_mdpd_blfltmode)(fns->ctx, mdpd_blFltMode);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_set_mdpd_blfltmode(phy_info_t *pi, int32 mdpd_blFltMode)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->set_mdpd_blfltmode != NULL) {
		return (fns->set_mdpd_blfltmode)(fns->ctx, mdpd_blFltMode);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_get_mdpd_calidx(phy_info_t *pi, phy_mdpd_int8_6val_t *cal_idx)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->get_mdpd_calidx != NULL) {
		return (fns->get_mdpd_calidx)(fns->ctx, cal_idx);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_set_mdpd_calidx(phy_info_t *pi, phy_mdpd_int8_6val_t *cal_idx)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->set_mdpd_calidx != NULL) {
		return (fns->set_mdpd_calidx)(fns->ctx, cal_idx);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_get_mdpd_lp_attn(phy_info_t *pi, phy_mdpd_int8_6val_t *lp_attn)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->get_mdpd_lp_attn != NULL) {
		return (fns->get_mdpd_lp_attn)(fns->ctx, lp_attn);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_set_mdpd_lp_attn(phy_info_t *pi, phy_mdpd_int8_6val_t *lp_attn)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->set_mdpd_lp_attn != NULL) {
		return (fns->set_mdpd_lp_attn)(fns->ctx, lp_attn);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_get_mdpd_pwrbpidx(phy_info_t *pi,
	phy_mdpd_int8_6val_t *pwrbp_idx)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->get_mdpd_pwrbpidx != NULL) {
		return (fns->get_mdpd_pwrbpidx)(fns->ctx, pwrbp_idx);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_set_mdpd_pwrbpidx(phy_info_t *pi,
	phy_mdpd_int8_6val_t *pwrbp_idx)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->set_mdpd_pwrbpidx != NULL) {
		return (fns->set_mdpd_pwrbpidx)(fns->ctx, pwrbp_idx);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_get_mdpd_pwrbp_mode(phy_info_t *pi, phy_mdpd_int8_6val_t *pwrbp_mode)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->get_mdpd_pwrbp_mode != NULL) {
		return (fns->get_mdpd_pwrbp_mode)(fns->ctx, pwrbp_mode);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_set_mdpd_pwrbp_mode(phy_info_t *pi, phy_mdpd_int8_6val_t *pwrbp_mode)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->set_mdpd_pwrbp_mode != NULL) {
		return (fns->set_mdpd_pwrbp_mode)(fns->ctx, pwrbp_mode);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_get_mdpd_pwrbp_core(phy_info_t *pi, int32* pwrbp_core)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->get_mdpd_pwrbp_core != NULL) {
		return (fns->get_mdpd_pwrbp_core)(fns->ctx, pwrbp_core);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_set_mdpd_pwrbp_core(phy_info_t *pi, int32 pwrbp_core)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->set_mdpd_pwrbp_core != NULL) {
		return (fns->set_mdpd_pwrbp_core)(fns->ctx, pwrbp_core);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_get_mdpd_calcoremask(phy_info_t *pi, int32* calcoremask)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->get_mdpd_calcoremask != NULL) {
		return (fns->get_mdpd_calcoremask)(fns->ctx, calcoremask);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_set_mdpd_calcoremask(phy_info_t *pi, int32 calcoremask)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->set_mdpd_calcoremask != NULL) {
		return (fns->set_mdpd_calcoremask)(fns->ctx, calcoremask);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_get_mdpd_pretrain_perpt(phy_info_t *pi, int32* pretrain_perpt)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->get_mdpd_pretrain_perpt != NULL) {
		return (fns->get_mdpd_pretrain_perpt)(fns->ctx, pretrain_perpt);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_set_mdpd_pretrain_perpt(phy_info_t *pi, int32 pretrain_perpt)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->set_mdpd_pretrain_perpt != NULL) {
		return (fns->set_mdpd_pretrain_perpt)(fns->ctx, pretrain_perpt);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_get_mdpd_pretrain_calidx(phy_info_t *pi, phy_mdpd_int8_6val_t *cal_idx)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->get_mdpd_pretrain_calidx != NULL) {
		return (fns->get_mdpd_pretrain_calidx)(fns->ctx, cal_idx);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_set_mdpd_pretrain_calidx(phy_info_t *pi, phy_mdpd_int8_6val_t *cal_idx)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->set_mdpd_pretrain_calidx != NULL) {
		return (fns->set_mdpd_pretrain_calidx)(fns->ctx, cal_idx);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_get_mdpd_pretrain_tiagain(phy_info_t *pi, phy_mdpd_int8_6val_t *tiagain)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->get_mdpd_pretrain_tiagain != NULL) {
		return (fns->get_mdpd_pretrain_tiagain)(fns->ctx, tiagain);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_set_mdpd_pretrain_tiagain(phy_info_t *pi, phy_mdpd_int8_6val_t *tiagain)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->set_mdpd_pretrain_tiagain != NULL) {
		return (fns->set_mdpd_pretrain_tiagain)(fns->ctx, tiagain);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_get_mdpd_gctrlidx(phy_info_t *pi, int32* gctrlidx)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->get_mdpd_gctrlidx != NULL) {
		return (fns->get_mdpd_gctrlidx)(fns->ctx, gctrlidx);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_set_mdpd_gctrlidx(phy_info_t *pi, int32 gctrlidx)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->set_mdpd_gctrlidx != NULL) {
		return (fns->set_mdpd_gctrlidx)(fns->ctx, gctrlidx);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_get_mdpd_gctrlen_ovrd(phy_info_t *pi, int32* gctrlen_ovrd)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->get_mdpd_gctrlen_ovrd != NULL) {
		return (fns->get_mdpd_gctrlen_ovrd)(fns->ctx, gctrlen_ovrd);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_set_mdpd_gctrlen_ovrd(phy_info_t *pi, int32 gctrlen_ovrd)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->set_mdpd_gctrlen_ovrd != NULL) {
		return (fns->set_mdpd_gctrlen_ovrd)(fns->ctx, gctrlen_ovrd);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_get_mdpd_irq_en_ovrd(phy_info_t *pi, int32* irq_en_ovrd)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->get_mdpd_irq_en_ovrd != NULL) {
		return (fns->get_mdpd_irq_en_ovrd)(fns->ctx, irq_en_ovrd);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_set_mdpd_irq_en_ovrd(phy_info_t *pi, int32 irq_en_ovrd)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->set_mdpd_irq_en_ovrd != NULL) {
		return (fns->set_mdpd_irq_en_ovrd)(fns->ctx, irq_en_ovrd);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_get_mdpd_skip_maincal_ovrd(phy_info_t *pi, int32* skip_maincal_ovrd)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->get_mdpd_skip_maincal_ovrd != NULL) {
		return (fns->get_mdpd_skip_maincal_ovrd)(fns->ctx, skip_maincal_ovrd);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_set_mdpd_skip_maincal_ovrd(phy_info_t *pi, int32 skip_maincal_ovrd)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->set_mdpd_skip_maincal_ovrd != NULL) {
		return (fns->set_mdpd_skip_maincal_ovrd)(fns->ctx, skip_maincal_ovrd);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_get_mdpd_targetpeakamam(phy_info_t *pi, int32* targetpeakamam)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->get_mdpd_targetpeakamam != NULL) {
		return (fns->get_mdpd_targetpeakamam)(fns->ctx, targetpeakamam);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_set_mdpd_targetpeakamam(phy_info_t *pi, int32 targetpeakamam)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->set_mdpd_targetpeakamam != NULL) {
		return (fns->set_mdpd_targetpeakamam)(fns->ctx, targetpeakamam);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_get_mdpd_pamode_thres(phy_info_t *pi, int32* pamode_thres)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->get_mdpd_pamode_thres != NULL) {
		return (fns->get_mdpd_pamode_thres)(fns->ctx, pamode_thres);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_set_mdpd_pamode_thres(phy_info_t *pi, int32 pamode_thres)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->set_mdpd_pamode_thres != NULL) {
		return (fns->set_mdpd_pamode_thres)(fns->ctx, pamode_thres);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_get_mdpd_tiagain(phy_info_t *pi, int32* tiagain)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->get_mdpd_tiagain != NULL) {
		return (fns->get_mdpd_tiagain)(fns->ctx, tiagain);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_set_mdpd_tiagain(phy_info_t *pi, int32 tiagain)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->set_mdpd_tiagain != NULL) {
		return (fns->set_mdpd_tiagain)(fns->ctx, tiagain);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_get_mdpd_deltagain(phy_info_t *pi, int32* deltagain)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->get_mdpd_deltagain != NULL) {
		return (fns->get_mdpd_deltagain)(fns->ctx, deltagain);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_set_mdpd_deltagain(phy_info_t *pi, int32 deltagain)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->set_mdpd_deltagain != NULL) {
		return (fns->set_mdpd_deltagain)(fns->ctx, deltagain);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_get_mdpd_rxeqlnoise(phy_info_t *pi, int32* noisedbc)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->get_mdpd_rxeqlnoise != NULL) {
		return (fns->get_mdpd_rxeqlnoise)(fns->ctx, noisedbc);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_set_mdpd_rxeqlnoise(phy_info_t *pi, int32 noisedbc)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->set_mdpd_rxeqlnoise != NULL) {
		return (fns->set_mdpd_rxeqlnoise)(fns->ctx, noisedbc);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_get_mdpd_rxeql_pretrain_en(phy_info_t *pi, int32* mdpd_rxeql_pretrain_en)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->get_mdpd_rxeql_pretrain_en != NULL) {
		return (fns->get_mdpd_rxeql_pretrain_en)(fns->ctx, mdpd_rxeql_pretrain_en);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_set_mdpd_rxeql_pretrain_en(phy_info_t *pi, int32 mdpd_rxeql_pretrain_en)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->set_mdpd_rxeql_pretrain_en != NULL) {
		return (fns->set_mdpd_rxeql_pretrain_en)(fns->ctx, mdpd_rxeql_pretrain_en);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_get_mdpd_post_cal_en(phy_info_t *pi, int32* mdpd_post_cal_en)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->get_mdpd_post_cal_en != NULL) {
		return (fns->get_mdpd_post_cal_en)(fns->ctx, mdpd_post_cal_en);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_set_mdpd_post_cal_en(phy_info_t *pi, int32 mdpd_post_cal_en)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->set_mdpd_post_cal_en != NULL) {
		return (fns->set_mdpd_post_cal_en)(fns->ctx, mdpd_post_cal_en);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_get_postfarrow_spb_en(phy_info_t *pi, int32* postfarrow_spb_en)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->get_postfarrow_spb_en != NULL) {
		return (fns->get_postfarrow_spb_en)(fns->ctx, postfarrow_spb_en);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_set_postfarrow_spb_en(phy_info_t *pi, int32 postfarrow_spb_en)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->set_postfarrow_spb_en != NULL) {
		return (fns->set_postfarrow_spb_en)(fns->ctx, postfarrow_spb_en);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_get_mdpd_pstx(phy_info_t *pi, int32* mdpd_pstx)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->get_mdpd_pstx != NULL) {
		return (fns->get_mdpd_pstx)(fns->ctx, mdpd_pstx);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_set_mdpd_pstx(phy_info_t *pi, int32 mdpd_pstx)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->set_mdpd_pstx != NULL) {
		return (fns->set_mdpd_pstx)(fns->ctx, mdpd_pstx);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_get_mdpd_wf_mode(phy_info_t *pi, int32* mdpd_wf_mode)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->get_mdpd_wf_mode != NULL) {
		return (fns->get_mdpd_wf_mode)(fns->ctx, mdpd_wf_mode);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_set_mdpd_wf_mode(phy_info_t *pi, int32 mdpd_wf_mode)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->set_mdpd_wf_mode != NULL) {
		return (fns->set_mdpd_wf_mode)(fns->ctx, mdpd_wf_mode);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_get_mdpd_debooststart(phy_info_t *pi, int32* mdpd_debooststart)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->get_mdpd_debooststart != NULL) {
		return (fns->get_mdpd_debooststart)(fns->ctx, mdpd_debooststart);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_set_mdpd_debooststart(phy_info_t *pi, int32 mdpd_debooststart)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->set_mdpd_debooststart != NULL) {
		return (fns->set_mdpd_debooststart)(fns->ctx, mdpd_debooststart);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_get_mdpd_z2thresh(phy_info_t *pi,
	phy_mdpd_int8_6val_t *thresh)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->get_mdpd_z2thresh != NULL) {
		return (fns->get_mdpd_z2thresh)(fns->ctx, thresh);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_set_mdpd_z2thresh(phy_info_t *pi,
	phy_mdpd_int8_6val_t *thresh)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->set_mdpd_z2thresh != NULL) {
		return (fns->set_mdpd_z2thresh)(fns->ctx, thresh);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_get_mdpd_z3thresh(phy_info_t *pi,
	phy_mdpd_int8_6val_t *thresh)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->get_mdpd_z3thresh != NULL) {
		return (fns->get_mdpd_z3thresh)(fns->ctx, thresh);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_set_mdpd_z3thresh(phy_info_t *pi,
	phy_mdpd_int8_6val_t *thresh)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->set_mdpd_z3thresh != NULL) {
		return (fns->set_mdpd_z3thresh)(fns->ctx, thresh);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_get_mdpd_gain_drift_ovrd(phy_info_t *pi, int32* gain_drift_ovrd)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->get_mdpd_gain_drift_ovrd != NULL) {
		return (fns->get_mdpd_gain_drift_ovrd)(fns->ctx, gain_drift_ovrd);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_set_mdpd_gain_drift_ovrd(phy_info_t *pi, int32 gain_drift_ovrd)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->set_mdpd_gain_drift_ovrd != NULL) {
		return (fns->set_mdpd_gain_drift_ovrd)(fns->ctx, gain_drift_ovrd);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_get_mdpd_baseindex_factor(phy_info_t *pi,
	phy_mdpd_int8_4val_t *factor)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->get_mdpd_baseindex_factor != NULL) {
		return (fns->get_mdpd_baseindex_factor)(fns->ctx, factor);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_set_mdpd_baseindex_factor(phy_info_t *pi,
	phy_mdpd_int8_4val_t *factor)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->set_mdpd_baseindex_factor != NULL) {
		return (fns->set_mdpd_baseindex_factor)(fns->ctx, factor);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_get_mdpd_gaindroop_degree(phy_info_t *pi,
	phy_mdpd_int8_4val_t *degree)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->get_mdpd_gaindroop_degree != NULL) {
		return (fns->get_mdpd_gaindroop_degree)(fns->ctx, degree);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_set_mdpd_gaindroop_degree(phy_info_t *pi,
	phy_mdpd_int8_4val_t *degree)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->set_mdpd_gaindroop_degree != NULL) {
		return (fns->set_mdpd_gaindroop_degree)(fns->ctx, degree);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_get_mdpd_align_rxeql_fsm(phy_info_t *pi,
	phy_mdpd_int8_3val_t *fsm)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->get_mdpd_align_rxeql_fsm != NULL) {
		return (fns->get_mdpd_align_rxeql_fsm)(fns->ctx, fsm);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_set_mdpd_align_rxeql_fsm(phy_info_t *pi,
	phy_mdpd_int8_3val_t *fsm)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->set_mdpd_align_rxeql_fsm != NULL) {
		return (fns->set_mdpd_align_rxeql_fsm)(fns->ctx, fsm);
	} else {
		return BCME_UNSUPPORTED;
	}
}
#endif /* PHY_MDPD */
#endif

int
phy_papdcal_get_temp_adjust(phy_info_t *pi, int32* recal_temp_adjust)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;
	if (fns->get_temp_adjust != NULL) {
		return (fns->get_temp_adjust)(fns->ctx, recal_temp_adjust);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_set_temp_adjust(phy_info_t *pi, int32 recal_temp_adjust)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;
	if (fns->set_temp_adjust != NULL) {
		return (fns->set_temp_adjust)(fns->ctx, recal_temp_adjust);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_set_skip(phy_info_t *pi, uint8 skip)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;
	if (fns->set_skip != NULL) {
		return (fns->set_skip)(fns->ctx, skip);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_get_skip(phy_info_t *pi, int32* skip)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;
	if (fns->get_skip != NULL) {
		return (fns->get_skip)(fns->ctx, skip);
	} else {
		return BCME_UNSUPPORTED;
	}
}

#if defined(WLTEST) || defined(DBG_PHY_IOV)
#ifndef ATE_BUILD
int
phy_papdcal_get_epsreadj(phy_info_t *pi, int32* epsreadj)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;
	if (fns->get_epsreadj != NULL) {
		return (fns->get_epsreadj)(fns->ctx, epsreadj);
	} else {
		return BCME_UNSUPPORTED;
	}
}
#ifdef PHY_MDPD
int
phy_papdcal_get_mdpd_gain_drift_readj(phy_info_t *pi, int32* mdpd_gain_drift_readj)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->get_mdpd_gain_drift_readj != NULL) {
		return (fns->get_mdpd_gain_drift_readj)(fns->ctx, mdpd_gain_drift_readj);
	} else {
		return BCME_UNSUPPORTED;
	}
}
#endif /* PHY_MDPD */
#endif /* !ATE_BUILD */
#endif

int
phy_papdcal_get_dump(phy_info_t *pi, int32* papdcal_dump)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->get_dump != NULL) {
		return (fns->get_dump)(fns->ctx, papdcal_dump);
	} else {
		return BCME_UNSUPPORTED;
	}
}

int
phy_papdcal_set_dump(phy_info_t *pi, int8 papdcal_dump)
{
	phy_type_papdcal_fns_t *fns = pi->papdcali->priv->fns;

	if (fns->set_dump != NULL) {
		return (fns->set_dump)(fns->ctx, papdcal_dump);
	} else {
		return BCME_UNSUPPORTED;
	}
}

/* Convert epsilon table value to complex number */
int
phy_papdcal_decode_epsilon(uint32 epsilon, int32 *eps_real, int32 *eps_imag)
{
	if ((*eps_imag = (epsilon>>13)) > 0xfff)
		*eps_imag -= 0x2000; /* Sign extend */
	if ((*eps_real = (epsilon & 0x1fff)) > 0xfff)
		*eps_real -= 0x2000; /* Sign extend */
	return BCME_OK;
}
