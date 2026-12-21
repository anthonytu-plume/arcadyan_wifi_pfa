/*
 * Extremely High Throughput (802.11be) (EHT) phy module implementation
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
 * $Id: phy_ehtcap.c 832087 2023-11-01 19:27:57Z $
 */
#ifdef WL11BE

#include <phy_cfg.h>
#include <typedefs.h>
#include <bcmdefs.h>
#include <bcmutils.h>
#include <bcmendian.h>
#include <phy_dbg.h>
#include <phy_mem.h>
#include <phy_type_ehtcap.h>
#include <phy_ehtcap.h>
#include <phy_ehtcap_api.h>

/* module private states */
struct phy_ehtcap_info {
	phy_info_t *pi;			/* back pointer */
	phy_type_ehtcap_fns_t *fns;	/* PHY type specific implementation */
};

/* module private states memory layout */
typedef struct {
	phy_ehtcap_info_t eht_info;
	phy_type_ehtcap_fns_t fns;
/* add other variable size variables here at the end */
} phy_ehtcap_mem_t;

/* function prototypes */

/* attach/detach */
phy_ehtcap_info_t *
BCMATTACHFN(phy_ehtcap_attach)(phy_info_t *pi)
{
	phy_ehtcap_info_t *eht_info;
	PHY_TRACE(("%s\n", __FUNCTION__));

	/* allocate attach info storage */
	if ((eht_info = phy_malloc(pi, sizeof(phy_ehtcap_mem_t))) == NULL) {
		PHY_ERROR(("%s: phy_malloc failed\n", __FUNCTION__));
		goto fail;
	}

	eht_info->pi = pi;
	eht_info->fns = &((phy_ehtcap_mem_t *)eht_info)->fns;

	return eht_info;

	/* error */
fail:
	phy_ehtcap_detach(eht_info);
	return NULL;
}

void
BCMATTACHFN(phy_ehtcap_detach)(phy_ehtcap_info_t *eht_info)
{
	phy_info_t *pi;
	PHY_TRACE(("%s\n", __FUNCTION__));

	if (eht_info == NULL) {
		PHY_INFORM(("%s: null EHT module\n", __FUNCTION__));
		return;
	}

	pi = eht_info->pi;
	phy_mfree(pi, eht_info, sizeof(phy_ehtcap_mem_t));
}

/* register phy type specific implementations */
int
BCMATTACHFN(phy_ehtcap_register_impl)(phy_ehtcap_info_t *eht_info,
	phy_type_ehtcap_fns_t *fns)
{
	PHY_TRACE(("%s\n", __FUNCTION__));
	*eht_info->fns = *fns;

	return BCME_OK;
}

void
BCMATTACHFN(phy_ehtcap_unregister_impl)(phy_ehtcap_info_t *he_info)
{
	PHY_TRACE(("%s\n", __FUNCTION__));
}

/* Return PHY Cap as defined in 802.11be spec. */
int
phy_ehtcap_fill_phycap_info(phy_info_t *pi, eht_phy_cap_t *phycap)
{
	phy_ehtcap_info_t *ehtcap_info = pi->ehtcapi;
	phy_type_ehtcap_fns_t *fns = ehtcap_info->fns;

	bzero(phycap, sizeof(*phycap));

	if (fns->ehtcap_get_cap != NULL) {
		(fns->ehtcap_get_cap)(fns->ctx, phycap);
	}

	return BCME_OK;
}

void
phy_ehtcap_get_rateset(phy_info_t *pi, wlc_eht_rateset_t *eht_rateset)
{
	phy_ehtcap_info_t *ehtcap_info = pi->ehtcapi;
	phy_type_ehtcap_fns_t *fns = ehtcap_info->fns;

	if (fns->ehtcap_get_rateset != NULL) {
		(fns->ehtcap_get_rateset)(fns->ctx, eht_rateset);
	}
}

uint8
phy_ehtcap_get_ppet(phy_info_t *pi)
{
	phy_ehtcap_info_t *ehtcap_info = pi->ehtcapi;
	phy_type_ehtcap_fns_t *fns = ehtcap_info->fns;
	PHY_TRACE(("phy_ehtcap_get_ppet_api\n"));
	if (fns->ehtcap_get_ppet) {
		return (fns->ehtcap_get_ppet)(fns->ctx);
	}
	/* return worst case possible */
	return WL_EHT_PPET_20US;

}

bool
phy_ehtcap_get_bw320cap(phy_info_t *pi)
{
	phy_ehtcap_info_t *ehtcap_info = pi->ehtcapi;
	phy_type_ehtcap_fns_t *fns = ehtcap_info->fns;
	bool bw320cap = 0;
	PHY_TRACE(("ehtcap_get_bw320cap_api\n"));
	if (fns->ehtcap_get_bw320cap) {
		bw320cap = (fns->ehtcap_get_bw320cap)(fns->ctx);
	}
	return bw320cap;
}

bool
phy_ehtcap_get_ru242BWLT20(phy_info_t *pi)
{
	phy_ehtcap_info_t *ehtcap_info = pi->ehtcapi;
	phy_type_ehtcap_fns_t *fns = ehtcap_info->fns;
	bool ru242BWLT20 = 0;
	PHY_TRACE(("ehtcap_get_ru242BWLT20_api\n"));
	if (fns->ehtcap_get_ru242BWLT20) {
		ru242BWLT20 = (fns->ehtcap_get_ru242BWLT20)(fns->ctx);
	}
	return ru242BWLT20;
}

bool
phy_ehtcap_get_ndp4xltf3p2gi(phy_info_t *pi)
{
	phy_ehtcap_info_t *ehtcap_info = pi->ehtcapi;
	phy_type_ehtcap_fns_t *fns = ehtcap_info->fns;
	bool ndp4xltf3p2gi = 0;
	PHY_TRACE(("ehtcap_get_ndp4xltf3p2gi_api\n"));
	if (fns->ehtcap_get_ndp4xltf3p2gi) {
		ndp4xltf3p2gi = (fns->ehtcap_get_ndp4xltf3p2gi)(fns->ctx);
	}
	return ndp4xltf3p2gi;
}

bool
phy_ehtcap_get_partialbw_ulmumimo(phy_info_t *pi)
{
	phy_ehtcap_info_t *ehtcap_info = pi->ehtcapi;
	phy_type_ehtcap_fns_t *fns = ehtcap_info->fns;
	bool partialbw_ulmumimo = 0;
	PHY_TRACE(("ehtcap_get_partialbw_ulmumimo_api\n"));
	if (fns->ehtcap_get_partialbw_ulmumimo) {
		partialbw_ulmumimo = (fns->ehtcap_get_partialbw_ulmumimo)(fns->ctx);
	}
	return partialbw_ulmumimo;
}

bool
phy_ehtcap_get_subfr(phy_info_t *pi)
{
	phy_ehtcap_info_t *ehtcap_info = pi->ehtcapi;
	phy_type_ehtcap_fns_t *fns = ehtcap_info->fns;
	bool subfr = 0;
	PHY_TRACE(("ehtcap_get_subfr_api\n"));
	if (fns->ehtcap_get_subfr) {
		subfr = (fns->ehtcap_get_subfr)(fns->ctx);
	}
	return subfr;
}

bool
phy_ehtcap_get_subfe(phy_info_t *pi)
{
	phy_ehtcap_info_t *ehtcap_info = pi->ehtcapi;
	phy_type_ehtcap_fns_t *fns = ehtcap_info->fns;
	bool subfe = 0;
	PHY_TRACE(("ehtcap_get_subfe_api\n"));
	if (fns->ehtcap_get_subfe) {
		subfe = (fns->ehtcap_get_subfe)(fns->ctx);
	}
	return subfe;
}

uint8
phy_ehtcap_get_bfess_80(phy_info_t *pi)
{
	phy_ehtcap_info_t *ehtcap_info = pi->ehtcapi;
	phy_type_ehtcap_fns_t *fns = ehtcap_info->fns;
	uint8 bfess_80 = 0;
	PHY_TRACE(("ehtcap_get_bfess_80_api\n"));
	if (fns->ehtcap_get_bfess_80) {
		bfess_80 = (fns->ehtcap_get_bfess_80)(fns->ctx);
	}
	return bfess_80;
}

uint8
phy_ehtcap_get_bfess_160(phy_info_t *pi)
{
	phy_ehtcap_info_t *ehtcap_info = pi->ehtcapi;
	phy_type_ehtcap_fns_t *fns = ehtcap_info->fns;
	uint8 bfess_160 = 0;
	PHY_TRACE(("ehtcap_get_bfess_160_api\n"));
	if (fns->ehtcap_get_bfess_160) {
		bfess_160 = (fns->ehtcap_get_bfess_160)(fns->ctx);
	}
	return bfess_160;
}

uint8
phy_ehtcap_get_bfess_320(phy_info_t *pi)
{
	phy_ehtcap_info_t *ehtcap_info = pi->ehtcapi;
	phy_type_ehtcap_fns_t *fns = ehtcap_info->fns;
	uint8 bfess_320 = 0;
	PHY_TRACE(("ehtcap_get_bfess_320_api\n"));
	if (fns->ehtcap_get_bfess_320) {
		bfess_320 = (fns->ehtcap_get_bfess_320)(fns->ctx);
	}
	return bfess_320;
}

uint8
phy_ehtcap_get_snd_dim_80(phy_info_t *pi)
{
	phy_ehtcap_info_t *ehtcap_info = pi->ehtcapi;
	phy_type_ehtcap_fns_t *fns = ehtcap_info->fns;
	uint8 snd_dim_80 = 0;
	PHY_TRACE(("ehtcap_get_snd_dim_80_api\n"));
	if (fns->ehtcap_get_snd_dim_80) {
		snd_dim_80 = (fns->ehtcap_get_snd_dim_80)(fns->ctx);
	}
	return snd_dim_80;
}

uint8
phy_ehtcap_get_snd_dim_160(phy_info_t *pi)
{
	phy_ehtcap_info_t *ehtcap_info = pi->ehtcapi;
	phy_type_ehtcap_fns_t *fns = ehtcap_info->fns;
	uint8 snd_dim_160 = 0;
	PHY_TRACE(("ehtcap_get_snd_dim_160_api\n"));
	if (fns->ehtcap_get_snd_dim_160) {
		snd_dim_160 = (fns->ehtcap_get_snd_dim_160)(fns->ctx);
	}
	return snd_dim_160;
}

uint8
phy_ehtcap_get_snd_dim_320(phy_info_t *pi)
{
	phy_ehtcap_info_t *ehtcap_info = pi->ehtcapi;
	phy_type_ehtcap_fns_t *fns = ehtcap_info->fns;
	uint8 snd_dim_320 = 0;
	PHY_TRACE(("ehtcap_get_snd_dim_320_api\n"));
	if (fns->ehtcap_get_snd_dim_320) {
		snd_dim_320 = (fns->ehtcap_get_snd_dim_320)(fns->ctx);
	}
	return snd_dim_320;
}

bool
phy_ehtcap_get_ng16_sufb(phy_info_t *pi)
{
	phy_ehtcap_info_t *ehtcap_info = pi->ehtcapi;
	phy_type_ehtcap_fns_t *fns = ehtcap_info->fns;
	bool ng16_sufb = 0;
	PHY_TRACE(("ehtcap_get_ng16_sufb_api\n"));
	if (fns->ehtcap_get_ng16_sufb) {
		ng16_sufb = (fns->ehtcap_get_ng16_sufb)(fns->ctx);
	}
	return ng16_sufb;
}

bool
phy_ehtcap_get_ng16_mufb(phy_info_t *pi)
{
	phy_ehtcap_info_t *ehtcap_info = pi->ehtcapi;
	phy_type_ehtcap_fns_t *fns = ehtcap_info->fns;
	bool ng16_mufb = 0;
	PHY_TRACE(("ehtcap_get_ng16_mufb_api\n"));
	if (fns->ehtcap_get_ng16_mufb) {
		ng16_mufb = (fns->ehtcap_get_ng16_mufb)(fns->ctx);
	}
	return ng16_mufb;
}

bool
phy_ehtcap_get_codebook_sufb_4_2(phy_info_t *pi)
{
	phy_ehtcap_info_t *ehtcap_info = pi->ehtcapi;
	phy_type_ehtcap_fns_t *fns = ehtcap_info->fns;
	bool codebook_sufb_4_2 = 0;
	PHY_TRACE(("ehtcap_get_sufb_4_2_api\n"));
	if (fns->ehtcap_get_codebook_sufb_4_2) {
		codebook_sufb_4_2 = (fns->ehtcap_get_codebook_sufb_4_2)(fns->ctx);
	}
	return codebook_sufb_4_2;
}

bool
phy_ehtcap_get_codebook_mufb_7_5(phy_info_t *pi)
{
	phy_ehtcap_info_t *ehtcap_info = pi->ehtcapi;
	phy_type_ehtcap_fns_t *fns = ehtcap_info->fns;
	bool codebook_mufb_7_5 = 0;
	PHY_TRACE(("ehtcap_get_codebook_mufb_7_5_api\n"));
	if (fns->ehtcap_get_codebook_mufb_7_5) {
		codebook_mufb_7_5 = (fns->ehtcap_get_codebook_mufb_7_5)(fns->ctx);
	}
	return codebook_mufb_7_5;
}

bool
phy_ehtcap_get_trig_subf_fb(phy_info_t *pi)
{
	phy_ehtcap_info_t *ehtcap_info = pi->ehtcapi;
	phy_type_ehtcap_fns_t *fns = ehtcap_info->fns;
	bool trig_subf_fb = 0;
	PHY_TRACE(("ehtcap_get_trig_subf_fb_api\n"));
	if (fns->ehtcap_get_trig_subf_fb) {
		trig_subf_fb = (fns->ehtcap_get_trig_subf_fb)(fns->ctx);
	}
	return trig_subf_fb;
}

bool
phy_ehtcap_get_trig_mubf_partialbw_fb(phy_info_t *pi)
{
	phy_ehtcap_info_t *ehtcap_info = pi->ehtcapi;
	phy_type_ehtcap_fns_t *fns = ehtcap_info->fns;
	bool trig_mubf_partialbw_fb = 0;
	PHY_TRACE(("ehtcap_get_trig_mubf_partialbw_fb_api\n"));
	if (fns->ehtcap_get_trig_mubf_partialbw_fb) {
		trig_mubf_partialbw_fb = (fns->ehtcap_get_trig_mubf_partialbw_fb)(fns->ctx);
	}
	return trig_mubf_partialbw_fb;
}

bool
phy_ehtcap_get_trig_cqi_fb(phy_info_t *pi)
{
	phy_ehtcap_info_t *ehtcap_info = pi->ehtcapi;
	phy_type_ehtcap_fns_t *fns = ehtcap_info->fns;
	bool trig_cqi_fb = 0;
	PHY_TRACE(("ehtcap_get_trig_cqi_fb_api\n"));
	if (fns->ehtcap_get_trig_cqi_fb) {
		trig_cqi_fb = (fns->ehtcap_get_trig_cqi_fb)(fns->ctx);
	}
	return trig_cqi_fb;
}

bool
phy_ehtcap_get_partialbw_dlmumimo(phy_info_t *pi)
{
	phy_ehtcap_info_t *ehtcap_info = pi->ehtcapi;
	phy_type_ehtcap_fns_t *fns = ehtcap_info->fns;
	bool partialbw_dlmumimo = 0;
	PHY_TRACE(("ehtcap_get_partialbw_dlmumimo_api\n"));
	if (fns->ehtcap_get_partialbw_dlmumimo) {
		partialbw_dlmumimo = (fns->ehtcap_get_partialbw_dlmumimo)(fns->ctx);
	}
	return partialbw_dlmumimo;
}

bool
phy_ehtcap_get_psr_sr(phy_info_t *pi)
{
	phy_ehtcap_info_t *ehtcap_info = pi->ehtcapi;
	phy_type_ehtcap_fns_t *fns = ehtcap_info->fns;
	bool psr_sr = 0;
	PHY_TRACE(("ehtcap_get_psr_sr_api\n"));
	if (fns->ehtcap_get_psr_sr) {
		psr_sr = (fns->ehtcap_get_psr_sr)(fns->ctx);
	}
	return psr_sr;
}

bool
phy_ehtcap_get_pwrboost_support(phy_info_t *pi)
{
	phy_ehtcap_info_t *ehtcap_info = pi->ehtcapi;
	phy_type_ehtcap_fns_t *fns = ehtcap_info->fns;
	bool pwrboost_support = 0;
	PHY_TRACE(("ehtcap_get_pwrboost_support_api\n"));
	if (fns->ehtcap_get_pwrboost_support) {
		pwrboost_support = (fns->ehtcap_get_pwrboost_support)(fns->ctx);
	}
	return pwrboost_support;
}

bool
phy_ehtcap_get_muppdu_4xltf0p8gi(phy_info_t *pi)
{
	phy_ehtcap_info_t *ehtcap_info = pi->ehtcapi;
	phy_type_ehtcap_fns_t *fns = ehtcap_info->fns;
	bool muppdu_4xltf0p8gi = 0;
	PHY_TRACE(("ehtcap_get_muppdu_4xltf0p8gi_api\n"));
	if (fns->ehtcap_get_muppdu_4xltf0p8gi) {
		muppdu_4xltf0p8gi = (fns->ehtcap_get_muppdu_4xltf0p8gi)(fns->ctx);
	}
	return muppdu_4xltf0p8gi;
}

uint8
phy_ehtcap_get_maxnc(phy_info_t *pi)
{
	phy_ehtcap_info_t *ehtcap_info = pi->ehtcapi;
	phy_type_ehtcap_fns_t *fns = ehtcap_info->fns;
	uint8 maxnc = 0;
	PHY_TRACE(("ehtcap_get_maxnc_api\n"));
	if (fns->ehtcap_get_maxnc) {
		maxnc = (fns->ehtcap_get_maxnc)(fns->ctx);
	}
	return maxnc;
}

bool
phy_ehtcap_get_nontrig_cqi_fb(phy_info_t *pi)
{
	phy_ehtcap_info_t *ehtcap_info = pi->ehtcapi;
	phy_type_ehtcap_fns_t *fns = ehtcap_info->fns;
	bool nontrig_cqi_fb = 0;
	PHY_TRACE(("ehtcap_get_nontrig_cqi_fb_api\n"));
	if (fns->ehtcap_get_nontrig_cqi_fb) {
		nontrig_cqi_fb = (fns->ehtcap_get_nontrig_cqi_fb)(fns->ctx);
	}
	return nontrig_cqi_fb;
}

bool
phy_ehtcap_get_tx_1k4kqam_smallru(phy_info_t *pi)
{
	phy_ehtcap_info_t *ehtcap_info = pi->ehtcapi;
	phy_type_ehtcap_fns_t *fns = ehtcap_info->fns;
	bool tx_1k4kqam_smallru = 0;
	PHY_TRACE(("ehtcap_get_tx_1k4kqam_smallru_api\n"));
	if (fns->ehtcap_get_tx_1k4kqam_smallru) {
		tx_1k4kqam_smallru = (fns->ehtcap_get_tx_1k4kqam_smallru)(fns->ctx);
	}
	return tx_1k4kqam_smallru;
}

bool
phy_ehtcap_get_rx_1k4kqam_smallru(phy_info_t *pi)
{
	phy_ehtcap_info_t *ehtcap_info = pi->ehtcapi;
	phy_type_ehtcap_fns_t *fns = ehtcap_info->fns;
	bool rx_1k4kqam_smallru = 0;
	PHY_TRACE(("ehtcap_get_rx_1k4kqam_smallru_api\n"));
	if (fns->ehtcap_get_rx_1k4kqam_smallru) {
		rx_1k4kqam_smallru = (fns->ehtcap_get_rx_1k4kqam_smallru)(fns->ctx);
	}
	return rx_1k4kqam_smallru;
}

uint8
phy_ehtcap_get_pktpadding(phy_info_t *pi)
{
	phy_ehtcap_info_t *ehtcap_info = pi->ehtcapi;
	phy_type_ehtcap_fns_t *fns = ehtcap_info->fns;
	uint8 pktpadding = 0;
	PHY_TRACE(("ehtcap_get_pktpadding_api\n"));
	if (fns->ehtcap_get_pktpadding) {
		pktpadding = (fns->ehtcap_get_pktpadding)(fns->ctx);
	}
	return pktpadding;
}

uint8
phy_ehtcap_get_num_ehtltf(phy_info_t *pi)
{
	phy_ehtcap_info_t *ehtcap_info = pi->ehtcapi;
	phy_type_ehtcap_fns_t *fns = ehtcap_info->fns;
	uint8 num_ehtltf = 0;
	PHY_TRACE(("ehtcap_get_num_ehtltf_api\n"));
	if (fns->ehtcap_get_num_ehtltf) {
		num_ehtltf = (fns->ehtcap_get_num_ehtltf)(fns->ctx);
	}
	return num_ehtltf;
}

uint8
phy_ehtcap_get_mcs15mru(phy_info_t *pi)
{
	phy_ehtcap_info_t *ehtcap_info = pi->ehtcapi;
	phy_type_ehtcap_fns_t *fns = ehtcap_info->fns;
	uint8 mcs15mru = 0;
	PHY_TRACE(("ehtcap_get_mcs15mru_api\n"));
	if (fns->ehtcap_get_mcs15mru) {
		mcs15mru = (fns->ehtcap_get_mcs15mru)(fns->ctx);
	}
	return mcs15mru;
}

bool
phy_ehtcap_get_ehtdup_mcs14(phy_info_t *pi)
{
	phy_ehtcap_info_t *ehtcap_info = pi->ehtcapi;
	phy_type_ehtcap_fns_t *fns = ehtcap_info->fns;
	bool ehtdup_mcs14 = 0;
	PHY_TRACE(("ehtcap_get_ehtdup_mcs14_api\n"));
	if (fns->ehtcap_get_ehtdup_mcs14) {
		ehtdup_mcs14 = (fns->ehtcap_get_ehtdup_mcs14)(fns->ctx);
	}
	return ehtdup_mcs14;
}

bool
phy_ehtcap_get_20msta_rxndp_widerbw(phy_info_t *pi)
{
	phy_ehtcap_info_t *ehtcap_info = pi->ehtcapi;
	phy_type_ehtcap_fns_t *fns = ehtcap_info->fns;
	bool msta_rxndp_widerbw = 0;
	PHY_TRACE(("ehtcap_get_20msta_rxndp_widerbw_api\n"));
	if (fns->ehtcap_get_20msta_rxndp_widerbw) {
		msta_rxndp_widerbw = (fns->ehtcap_get_20msta_rxndp_widerbw)(fns->ctx);
	}
	return msta_rxndp_widerbw;
}

bool
phy_ehtcap_get_nonofdma_ulmumimo_80(phy_info_t *pi)
{
	phy_ehtcap_info_t *ehtcap_info = pi->ehtcapi;
	phy_type_ehtcap_fns_t *fns = ehtcap_info->fns;
	bool nonofdma_ulmumimo_80 = 0;
	PHY_TRACE(("ehtcap_get_nonofdma_ulmumimo_80_api\n"));
	if (fns->ehtcap_get_nonofdma_ulmumimo_80) {
		nonofdma_ulmumimo_80 = (fns->ehtcap_get_nonofdma_ulmumimo_80)(fns->ctx);
	}
	return nonofdma_ulmumimo_80;
}

bool
phy_ehtcap_get_nonofdma_ulmumimo_160(phy_info_t *pi)
{
	phy_ehtcap_info_t *ehtcap_info = pi->ehtcapi;
	phy_type_ehtcap_fns_t *fns = ehtcap_info->fns;
	bool nonofdma_ulmumimo_160 = 0;
	PHY_TRACE(("ehtcap_get_nonofdma_ulmumimo_160_api\n"));
	if (fns->ehtcap_get_nonofdma_ulmumimo_160) {
		nonofdma_ulmumimo_160 = (fns->ehtcap_get_nonofdma_ulmumimo_160)(fns->ctx);
	}
	return nonofdma_ulmumimo_160;
}

bool
phy_ehtcap_get_nonofdma_ulmumimo_320(phy_info_t *pi)
{
	phy_ehtcap_info_t *ehtcap_info = pi->ehtcapi;
	phy_type_ehtcap_fns_t *fns = ehtcap_info->fns;
	bool nonofdma_ulmumimo_320 = 0;
	PHY_TRACE(("ehtcap_get_nonofdma_ulmumimo_320_api\n"));
	if (fns->ehtcap_get_nonofdma_ulmumimo_320) {
		nonofdma_ulmumimo_320 = (fns->ehtcap_get_nonofdma_ulmumimo_320)(fns->ctx);
	}
	return nonofdma_ulmumimo_320;
}

bool
phy_ehtcap_get_mubfr_80(phy_info_t *pi)
{
	phy_ehtcap_info_t *ehtcap_info = pi->ehtcapi;
	phy_type_ehtcap_fns_t *fns = ehtcap_info->fns;
	bool mubfr_80 = 0;
	PHY_TRACE(("ehtcap_get_mubfr_80_api\n"));
	if (fns->ehtcap_get_mubfr_80) {
		mubfr_80 = (fns->ehtcap_get_mubfr_80)(fns->ctx);
	}
	return mubfr_80;
}

bool
phy_ehtcap_get_mubfr_160(phy_info_t *pi)
{
	phy_ehtcap_info_t *ehtcap_info = pi->ehtcapi;
	phy_type_ehtcap_fns_t *fns = ehtcap_info->fns;
	bool mubfr_160 = 0;
	PHY_TRACE(("ehtcap_get_mubfr_160_api\n"));
	if (fns->ehtcap_get_mubfr_160) {
		mubfr_160 = (fns->ehtcap_get_mubfr_160)(fns->ctx);
	}
	return mubfr_160;
}

bool
phy_ehtcap_get_mubfr_320(phy_info_t *pi)
{
	phy_ehtcap_info_t *ehtcap_info = pi->ehtcapi;
	phy_type_ehtcap_fns_t *fns = ehtcap_info->fns;
	bool mubfr_320 = 0;
	PHY_TRACE(("ehtcap_get_mubfr_320_api\n"));
	if (fns->ehtcap_get_mubfr_320) {
		mubfr_320 = (fns->ehtcap_get_mubfr_320)(fns->ctx);
	}
	return mubfr_320;
}

#endif /* WL11BE */
