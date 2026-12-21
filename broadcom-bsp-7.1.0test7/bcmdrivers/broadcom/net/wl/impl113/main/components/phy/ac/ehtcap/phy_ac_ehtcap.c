/*
 * ACPHY Extremely High Throughput (EHT) module implementation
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
 * $Id: phy_ac_ehtcap.c 877308 2026-08-12 10:05:46Z $
 */

#ifdef WL11BE

#include <phy_cfg.h>
#include <typedefs.h>
#include <bcmdefs.h>
#include <bcmutils.h>
#include <qmath.h>
#include <phy_dbg.h>
#include <phy_mem.h>
#include <phy_type_ehtcap.h>
#include <phy_ac.h>
#include <phy_ac_info.h>
#include <phy_ac_ehtcap.h>
#include <phy_ehtcap_api.h>
#include <phy_utils_reg.h>
#include <wlc_phyreg_ac.h>
#include <802.11be.h>

#define N_EHT_CAPS_WORDS 2 /** number of uint32s */

/* module private states */
struct phy_ac_ehtcap_info {
	phy_info_t *pi;				/* back pointer */
	phy_ac_info_t *pi_ac;			/* back pointer */
	phy_ehtcap_info_t *ehtcap_info;		/* PHY type specific implementation */
	uint32 phy_eht_caps[N_EHT_CAPS_WORDS];	/* Generic EHT Capabilities */
};

/* local functions */
static void phy_ac_ehtcap_get_phycap_info(phy_type_ehtcap_ctx_t *ctx, eht_phy_cap_t *phycap);
static void phy_ac_ehtcap_get_rateset(phy_type_ehtcap_ctx_t *ctx, wlc_eht_rateset_t *eht_rateset);
static uint8 phy_ac_ehtcap_get_ppet(phy_type_ehtcap_ctx_t *ctx);
static bool phy_ac_ehtcap_get_bw320cap(phy_type_ehtcap_ctx_t *ctx);
static bool phy_ac_ehtcap_get_ru242BWLT20(phy_type_ehtcap_ctx_t *ctx);
static bool phy_ac_ehtcap_get_ndp4xltf3p2gi(phy_type_ehtcap_ctx_t *ctx);
static bool phy_ac_ehtcap_get_partialbw_ulmumimo(phy_type_ehtcap_ctx_t *ctx);
static bool phy_ac_ehtcap_get_subfr(phy_type_ehtcap_ctx_t *ctx);
static bool phy_ac_ehtcap_get_subfe(phy_type_ehtcap_ctx_t *ctx);
static uint8 phy_ac_ehtcap_get_bfess_80(phy_type_ehtcap_ctx_t *ctx);
static uint8 phy_ac_ehtcap_get_bfess_160(phy_type_ehtcap_ctx_t *ctx);
static uint8 phy_ac_ehtcap_get_bfess_320(phy_type_ehtcap_ctx_t *ctx);
static uint8 phy_ac_ehtcap_get_snd_dim_80(phy_type_ehtcap_ctx_t *ctx);
static uint8 phy_ac_ehtcap_get_snd_dim_160(phy_type_ehtcap_ctx_t *ctx);
static uint8 phy_ac_ehtcap_get_snd_dim_320(phy_type_ehtcap_ctx_t *ctx);
static bool phy_ac_ehtcap_get_ng16_sufb(phy_type_ehtcap_ctx_t *ctx);
static bool phy_ac_ehtcap_get_ng16_mufb(phy_type_ehtcap_ctx_t *ctx);
static bool phy_ac_ehtcap_get_codebook_sufb_4_2(phy_type_ehtcap_ctx_t *ctx);
static bool phy_ac_ehtcap_get_codebook_mufb_7_5(phy_type_ehtcap_ctx_t *ctx);
static bool phy_ac_ehtcap_get_trig_subf_fb(phy_type_ehtcap_ctx_t *ctx);
static bool phy_ac_ehtcap_get_trig_mubf_partialbw_fb(phy_type_ehtcap_ctx_t *ctx);
static bool phy_ac_ehtcap_get_trig_cqi_fb(phy_type_ehtcap_ctx_t *ctx);
static bool phy_ac_ehtcap_get_partialbw_dlmumimo(phy_type_ehtcap_ctx_t *ctx);
static bool phy_ac_ehtcap_get_psr_sr(phy_type_ehtcap_ctx_t *ctx);
static bool phy_ac_ehtcap_get_pwrboost_support(phy_type_ehtcap_ctx_t *ctx);
static bool phy_ac_ehtcap_get_muppdu_4xltf0p8gi(phy_type_ehtcap_ctx_t *ctx);
static uint8 phy_ac_ehtcap_get_maxnc(phy_type_ehtcap_ctx_t *ctx);
static bool phy_ac_ehtcap_get_nontrig_cqi_fb(phy_type_ehtcap_ctx_t *ctx);
static bool phy_ac_ehtcap_get_tx_1k4kqam_smallru(phy_type_ehtcap_ctx_t *ctx);
static bool phy_ac_ehtcap_get_rx_1k4kqam_smallru(phy_type_ehtcap_ctx_t *ctx);
static uint8 phy_ac_ehtcap_get_pktpadding(phy_type_ehtcap_ctx_t *ctx);
static uint8 phy_ac_ehtcap_get_num_ehtltf(phy_type_ehtcap_ctx_t *ctx);
static uint8 phy_ac_ehtcap_get_mcs15mru(phy_type_ehtcap_ctx_t *ctx);
static bool phy_ac_ehtcap_get_ehtdup_mcs14(phy_type_ehtcap_ctx_t *ctx);
static bool phy_ac_ehtcap_get_20msta_rxndp_widerbw(phy_type_ehtcap_ctx_t *ctx);
static bool phy_ac_ehtcap_get_nonofdma_ulmumimo_80(phy_type_ehtcap_ctx_t *ctx);
static bool phy_ac_ehtcap_get_nonofdma_ulmumimo_160(phy_type_ehtcap_ctx_t *ctx);
static bool phy_ac_ehtcap_get_nonofdma_ulmumimo_320(phy_type_ehtcap_ctx_t *ctx);
static bool phy_ac_ehtcap_get_mubfr_80(phy_type_ehtcap_ctx_t *ctx);
static bool phy_ac_ehtcap_get_mubfr_160(phy_type_ehtcap_ctx_t *ctx);
static bool phy_ac_ehtcap_get_mubfr_320(phy_type_ehtcap_ctx_t *ctx);

/**
 * Register phy type specific implementation. This function is called during the 'attach' phase.
 */
phy_ac_ehtcap_info_t *
BCMATTACHFN(phy_ac_ehtcap_register_impl)(phy_info_t *pi, phy_ac_info_t *pi_ac,
	phy_ehtcap_info_t *ehtcapi)
{
	phy_ac_ehtcap_info_t *ac_ehtcap_info;
	phy_type_ehtcap_fns_t fns;

	PHY_TRACE(("%s\n", __FUNCTION__));

	/* allocate all storage together */
	if ((ac_ehtcap_info = phy_malloc(pi, sizeof(*ac_ehtcap_info))) == NULL) {
		PHY_ERROR(("%s: phy_malloc failed\n", __FUNCTION__));
		goto fail;
	}

	ac_ehtcap_info->pi = pi;
	ac_ehtcap_info->pi_ac = pi_ac;
	ac_ehtcap_info->ehtcap_info = ehtcapi;

	bzero(ac_ehtcap_info->phy_eht_caps, sizeof(ac_ehtcap_info->phy_eht_caps));

	/* EHT Generic Capabilities */
	ac_ehtcap_info->phy_eht_caps[0] |= ((phy_ac_ehtcap_get_bw320cap(pi) <<
		PHY_CAP_EHT_BW320CAP_OFFSET) & PHY_CAP_EHT_BW320CAP_MASK);
	ac_ehtcap_info->phy_eht_caps[0] |= ((phy_ac_ehtcap_get_ru242BWLT20(pi) <<
		PHY_CAP_EHT_RU242BWLT20_OFFSET) & PHY_CAP_EHT_RU242BWLT20_MASK);
	ac_ehtcap_info->phy_eht_caps[0] |= ((phy_ac_ehtcap_get_ndp4xltf3p2gi(pi) <<
		PHY_CAP_EHT_NDP4XLTF3P2_OFFSET) & PHY_CAP_EHT_NDP4XLTF3P2_MASK);
	ac_ehtcap_info->phy_eht_caps[0] |= ((phy_ac_ehtcap_get_partialbw_ulmumimo(pi) <<
		PHY_CAP_EHT_PARTIALBW_ULMUMIMO_OFFSET) & PHY_CAP_EHT_PARTIALBW_ULMUMIMO_MASK);
	ac_ehtcap_info->phy_eht_caps[0] |= ((phy_ac_ehtcap_get_subfr(pi) <<
		PHY_CAP_EHT_SU_BFR_OFFSET) & PHY_CAP_EHT_SU_BFR_MASK);
	ac_ehtcap_info->phy_eht_caps[0] |= ((phy_ac_ehtcap_get_subfe(pi) <<
		PHY_CAP_EHT_SU_BFE_OFFSET) & PHY_CAP_EHT_SU_BFE_MASK);
	ac_ehtcap_info->phy_eht_caps[0] |= ((phy_ac_ehtcap_get_bfess_80(pi) <<
		PHY_CAP_EHT_BFESS_80_OFFSET) & PHY_CAP_EHT_BFESS_80_MASK);
	ac_ehtcap_info->phy_eht_caps[0] |= ((phy_ac_ehtcap_get_bfess_160(pi) <<
		PHY_CAP_EHT_BFESS_160_OFFSET) & PHY_CAP_EHT_BFESS_160_MASK);
	ac_ehtcap_info->phy_eht_caps[0] |= ((phy_ac_ehtcap_get_bfess_320(pi) <<
		PHY_CAP_EHT_BFESS_320_OFFSET) & PHY_CAP_EHT_BFESS_320_MASK);
	ac_ehtcap_info->phy_eht_caps[0] |= ((phy_ac_ehtcap_get_snd_dim_80(pi) <<
		PHY_CAP_EHT_SND_DIM_80_OFFSET) & PHY_CAP_EHT_SND_DIM_80_MASK);
	ac_ehtcap_info->phy_eht_caps[0] |= ((phy_ac_ehtcap_get_snd_dim_160(pi) <<
		PHY_CAP_EHT_SND_DIM_160_OFFSET) & PHY_CAP_EHT_SND_DIM_160_MASK);
	ac_ehtcap_info->phy_eht_caps[0] |= ((phy_ac_ehtcap_get_snd_dim_320(pi) <<
		PHY_CAP_EHT_SND_DIM_320_OFFSET) & PHY_CAP_EHT_SND_DIM_320_MASK);
	ac_ehtcap_info->phy_eht_caps[0] |= ((phy_ac_ehtcap_get_ng16_sufb(pi) <<
		PHY_CAP_EHT_NG16_SUFB_OFFSET) & PHY_CAP_EHT_NG16_SUFB_MASK);
	ac_ehtcap_info->phy_eht_caps[0] |= ((phy_ac_ehtcap_get_ng16_mufb(pi) <<
		PHY_CAP_EHT_NG16_MUFB_OFFSET) & PHY_CAP_EHT_NG16_MUFB_MASK);
	ac_ehtcap_info->phy_eht_caps[0] |= ((phy_ac_ehtcap_get_codebook_sufb_4_2(pi) <<
		PHY_CAP_EHT_CB_SUFB_4_2_OFFSET) & PHY_CAP_EHT_CB_SUFB_4_2_MASK);
	ac_ehtcap_info->phy_eht_caps[0] |= ((phy_ac_ehtcap_get_codebook_mufb_7_5(pi) <<
		PHY_CAP_EHT_CB_MUFB_7_5_OFFSET) & PHY_CAP_EHT_CB_MUFB_7_5_MASK);
	ac_ehtcap_info->phy_eht_caps[0] |= ((phy_ac_ehtcap_get_trig_subf_fb(pi) <<
		PHY_CAP_EHT_TRIG_SUBF_FB_OFFSET) & PHY_CAP_EHT_TRIG_SUBF_FB_MASK);
	ac_ehtcap_info->phy_eht_caps[0] |= ((phy_ac_ehtcap_get_trig_mubf_partialbw_fb(pi) <<
		PHY_CAP_EHT_TRIG_MUBF_PARTIALBW_FB_OFFSET) &
		PHY_CAP_EHT_TRIG_MUBF_PARTIALBW_FB_MASK);
	ac_ehtcap_info->phy_eht_caps[0] |= ((phy_ac_ehtcap_get_trig_cqi_fb(pi) <<
		PHY_CAP_EHT_TRIG_CQI_FB_OFFSET) & PHY_CAP_EHT_TRIG_CQI_FB_MASK);
	ac_ehtcap_info->phy_eht_caps[1] |= ((phy_ac_ehtcap_get_partialbw_dlmumimo(pi) <<
		PHY_CAP_EHT1_PARTIALBW_DLMUMIMO_OFFSET) & PHY_CAP_EHT1_PARTIALBW_DLMUMIMO_MASK);
	ac_ehtcap_info->phy_eht_caps[1] |= ((phy_ac_ehtcap_get_psr_sr(pi) <<
		PHY_CAP_EHT1_PSR_SR_OFFSET) & PHY_CAP_EHT1_PSR_SR_MASK);
	ac_ehtcap_info->phy_eht_caps[1] |= ((phy_ac_ehtcap_get_pwrboost_support(pi) <<
		PHY_CAP_EHT1_PWRBOOST_OFFSET) & PHY_CAP_EHT1_PWRBOOST_MASK);
	ac_ehtcap_info->phy_eht_caps[1] |= ((phy_ac_ehtcap_get_muppdu_4xltf0p8gi(pi) <<
		PHY_CAP_EHT1_MUPPDU_4XLTF0P8_OFFSET) & PHY_CAP_EHT1_MUPPDU_4XLTF0P8_MASK);
	ac_ehtcap_info->phy_eht_caps[1] |= ((phy_ac_ehtcap_get_maxnc(pi) <<
		PHY_CAP_EHT1_MAXNC_OFFSET) & PHY_CAP_EHT1_MAXNC_MASK);
	ac_ehtcap_info->phy_eht_caps[1] |= ((phy_ac_ehtcap_get_nontrig_cqi_fb(pi) <<
		PHY_CAP_EHT1_NONTRIG_CQI_FB_OFFSET) & PHY_CAP_EHT1_NONTRIG_CQI_FB_MASK);
	ac_ehtcap_info->phy_eht_caps[1] |= ((phy_ac_ehtcap_get_tx_1k4kqam_smallru(pi) <<
		PHY_CAP_EHT1_TX1K4KQAM_SMALLRU_OFFSET) & PHY_CAP_EHT1_TX1K4KQAM_SMALLRU_MASK);
	ac_ehtcap_info->phy_eht_caps[1] |= ((phy_ac_ehtcap_get_rx_1k4kqam_smallru(pi) <<
		PHY_CAP_EHT1_RX1K4KQAM_SMALLRU_OFFSET) & PHY_CAP_EHT1_RX1K4KQAM_SMALLRU_MASK);

	ac_ehtcap_info->phy_eht_caps[1] |= ((phy_ac_ehtcap_get_pktpadding(pi) <<
		PHY_CAP_EHT1_PKTPADDING_OFFSET) & PHY_CAP_EHT1_PKTPADDING_MASK);
	ac_ehtcap_info->phy_eht_caps[1] |= ((phy_ac_ehtcap_get_num_ehtltf(pi) <<
		PHY_CAP_EHT1_NUM_EHTLTF_OFFSET) & PHY_CAP_EHT1_NUM_EHTLTF_MASK);
	ac_ehtcap_info->phy_eht_caps[1] |= ((phy_ac_ehtcap_get_mcs15mru(pi) <<
		PHY_CAP_EHT1_MCS15_MRU_OFFSET) & PHY_CAP_EHT1_MCS15_MRU_MASK);
	ac_ehtcap_info->phy_eht_caps[1] |= ((phy_ac_ehtcap_get_ehtdup_mcs14(pi) <<
		PHY_CAP_EHT1_EHTDUP_MCS14_OFFSET) & PHY_CAP_EHT1_EHTDUP_MCS14_MASK);
	ac_ehtcap_info->phy_eht_caps[1] |= ((phy_ac_ehtcap_get_20msta_rxndp_widerbw(pi) <<
		PHY_CAP_EHT1_20MSTA_RXNDP_WBW_OFFSET) & PHY_CAP_EHT1_20MSTA_RXNDP_WBW_MASK);
	ac_ehtcap_info->phy_eht_caps[1] |= ((phy_ac_ehtcap_get_nonofdma_ulmumimo_80(pi) <<
		PHY_CAP_EHT1_NONOFDMA_ULMU_80_OFFSET) & PHY_CAP_EHT1_NONOFDMA_ULMU_80_MASK);
	ac_ehtcap_info->phy_eht_caps[1] |= ((phy_ac_ehtcap_get_nonofdma_ulmumimo_160(pi) <<
		PHY_CAP_EHT1_NONOFDMA_ULMU_160_OFFSET) & PHY_CAP_EHT1_NONOFDMA_ULMU_160_MASK);
	ac_ehtcap_info->phy_eht_caps[1] |= ((phy_ac_ehtcap_get_nonofdma_ulmumimo_320(pi) <<
		PHY_CAP_EHT1_NONOFDMA_ULMU_320_OFFSET) & PHY_CAP_EHT1_NONOFDMA_ULMU_320_MASK);
	ac_ehtcap_info->phy_eht_caps[1] |= ((phy_ac_ehtcap_get_mubfr_80(pi) <<
		PHY_CAP_EHT1_MU_BFR_80_OFFSET) & PHY_CAP_EHT1_MU_BFR_80_MASK);
	ac_ehtcap_info->phy_eht_caps[1] |= ((phy_ac_ehtcap_get_mubfr_160(pi) <<
		PHY_CAP_EHT1_MU_BFR_160_OFFSET) & PHY_CAP_EHT1_MU_BFR_160_MASK);
	ac_ehtcap_info->phy_eht_caps[1] |= ((phy_ac_ehtcap_get_mubfr_320(pi) <<
		PHY_CAP_EHT1_MU_BFR_320_OFFSET) & PHY_CAP_EHT1_MU_BFR_320_MASK);
	ac_ehtcap_info->phy_eht_caps[1] |= (1 << PHY_CAP_EHT1_SU_MU_BFE_OFFSET);

	/* register PHY type specific implementation */
	bzero(&fns, sizeof(fns));

	fns.ehtcap_get_cap = phy_ac_ehtcap_get_phycap_info;
	fns.ehtcap_get_rateset = phy_ac_ehtcap_get_rateset;
	fns.ehtcap_get_ppet = phy_ac_ehtcap_get_ppet;
	fns.ehtcap_get_bw320cap = phy_ac_ehtcap_get_bw320cap;
	fns.ehtcap_get_ru242BWLT20 = phy_ac_ehtcap_get_ru242BWLT20;
	fns.ehtcap_get_ndp4xltf3p2gi = phy_ac_ehtcap_get_ndp4xltf3p2gi;
	fns.ehtcap_get_partialbw_ulmumimo = phy_ac_ehtcap_get_partialbw_ulmumimo;
	fns.ehtcap_get_subfr = phy_ac_ehtcap_get_subfr;
	fns.ehtcap_get_subfe = phy_ac_ehtcap_get_subfe;
	fns.ehtcap_get_bfess_80 = phy_ac_ehtcap_get_bfess_80;
	fns.ehtcap_get_bfess_160 = phy_ac_ehtcap_get_bfess_160;
	fns.ehtcap_get_bfess_320 = phy_ac_ehtcap_get_bfess_320;
	fns.ehtcap_get_snd_dim_80 = phy_ac_ehtcap_get_snd_dim_80;
	fns.ehtcap_get_snd_dim_160 = phy_ac_ehtcap_get_snd_dim_160;
	fns.ehtcap_get_snd_dim_320 = phy_ac_ehtcap_get_snd_dim_320;
	fns.ehtcap_get_ng16_sufb = phy_ac_ehtcap_get_ng16_sufb;
	fns.ehtcap_get_ng16_mufb = phy_ac_ehtcap_get_ng16_mufb;
	fns.ehtcap_get_codebook_sufb_4_2 = phy_ac_ehtcap_get_codebook_sufb_4_2;
	fns.ehtcap_get_codebook_mufb_7_5 = phy_ac_ehtcap_get_codebook_mufb_7_5;
	fns.ehtcap_get_trig_subf_fb = phy_ac_ehtcap_get_trig_subf_fb;
	fns.ehtcap_get_trig_mubf_partialbw_fb = phy_ac_ehtcap_get_trig_mubf_partialbw_fb;
	fns.ehtcap_get_trig_cqi_fb = phy_ac_ehtcap_get_trig_cqi_fb;
	fns.ehtcap_get_partialbw_dlmumimo = phy_ac_ehtcap_get_partialbw_dlmumimo;
	fns.ehtcap_get_psr_sr = phy_ac_ehtcap_get_psr_sr;
	fns.ehtcap_get_pwrboost_support = phy_ac_ehtcap_get_pwrboost_support;
	fns.ehtcap_get_muppdu_4xltf0p8gi = phy_ac_ehtcap_get_muppdu_4xltf0p8gi;
	fns.ehtcap_get_maxnc = phy_ac_ehtcap_get_maxnc;
	fns.ehtcap_get_nontrig_cqi_fb = phy_ac_ehtcap_get_nontrig_cqi_fb;
	fns.ehtcap_get_tx_1k4kqam_smallru = phy_ac_ehtcap_get_tx_1k4kqam_smallru;
	fns.ehtcap_get_rx_1k4kqam_smallru = phy_ac_ehtcap_get_rx_1k4kqam_smallru;
	fns.ehtcap_get_pktpadding = phy_ac_ehtcap_get_pktpadding;
	fns.ehtcap_get_num_ehtltf = phy_ac_ehtcap_get_num_ehtltf;
	fns.ehtcap_get_mcs15mru = phy_ac_ehtcap_get_mcs15mru;
	fns.ehtcap_get_ehtdup_mcs14 = phy_ac_ehtcap_get_ehtdup_mcs14;
	fns.ehtcap_get_20msta_rxndp_widerbw = phy_ac_ehtcap_get_20msta_rxndp_widerbw;
	fns.ehtcap_get_nonofdma_ulmumimo_80 = phy_ac_ehtcap_get_nonofdma_ulmumimo_80;
	fns.ehtcap_get_nonofdma_ulmumimo_160 = phy_ac_ehtcap_get_nonofdma_ulmumimo_160;
	fns.ehtcap_get_nonofdma_ulmumimo_320 = phy_ac_ehtcap_get_nonofdma_ulmumimo_320;
	fns.ehtcap_get_mubfr_80 = phy_ac_ehtcap_get_mubfr_80;
	fns.ehtcap_get_mubfr_160 = phy_ac_ehtcap_get_mubfr_160;
	fns.ehtcap_get_mubfr_320 = phy_ac_ehtcap_get_mubfr_320;

	fns.ctx = pi;
	phy_ehtcap_register_impl(ehtcapi, &fns);

	return ac_ehtcap_info;

	/* error handling */
fail:
	if (ac_ehtcap_info != NULL) {
		phy_mfree(pi, ac_ehtcap_info, sizeof(*ac_ehtcap_info));
	}

	return NULL;
}

void
BCMATTACHFN(phy_ac_ehtcap_unregister_impl)(phy_ac_ehtcap_info_t *ac_ehtcap_info)
{
	phy_info_t *pi = ac_ehtcap_info->pi;
	phy_ehtcap_info_t *ehtcapi = ac_ehtcap_info->ehtcap_info;

	PHY_TRACE(("%s\n", __FUNCTION__));
	/* unregister from common */
	phy_ehtcap_unregister_impl(ehtcapi);
	phy_mfree(pi, ac_ehtcap_info, sizeof(*ac_ehtcap_info));
}

/**
 * Returns the EHT PHY Capabilities subfield as defined in the 802.11be D1.5 spec.
 *
 * PHYSW should assume that the PHY core is 'down' when this function is called, so no PHY
 * registers can be accessed within the context of this function.
 */
static void
phy_ac_ehtcap_get_phycap_info(phy_type_ehtcap_ctx_t *ctx, eht_phy_cap_t *phycap)
{
	phy_info_t *pi = (phy_info_t *)ctx;
	uint32 sflags;
	uint32 phyaccap = pi->u.pi_acphy->phy_caps;
	phy_ac_ehtcap_info_t *ehtcapi = pi->u.pi_acphy->ehtcapi;
	uint32 *caps;

	ASSERT(ehtcapi != NULL);
	caps = ehtcapi->phy_eht_caps;		/* for short hand reference of phy_eht_caps[] */

	sflags = si_core_sflags(pi->sh->sih, 0, 0);

	/* Fill default phy capabilities common for EHT AP/STA */

	if ((sflags & (SISF_5G_PHY | SISF_DB_PHY)) && (phyaccap & PHY_CAP_SUP_6G) &&
		(phyaccap & PHY_CAP_320MHZ)) {
		setbit((uint8 *)phycap, EHT_PHY_320MHZ_IN_6GHZ_IDX);
	}

	/* b2: RU242 support in BW>=20 */
	if (phy_ac_ehtcap_get_ru242BWLT20(ctx)) {
		setbit((uint8 *)phycap, EHT_PHY_RU242_IN_BW_GT_20MHZ_IDX);
	}
	/* b3: 4x 3.2us GI NDP */
	if (phy_ac_ehtcap_get_ndp4xltf3p2gi(ctx)) {
		setbit((uint8 *)phycap, EHT_PHY_NDP_4xLTF_IDX);
	}
	/* b4: partial BW UL MUMIMO */
	if (phy_ac_ehtcap_get_partialbw_ulmumimo(ctx)) {
		setbit((uint8 *)phycap, EHT_PHY_PART_BW_ULMUMIMO_IDX);
	}
	/* b5: SU BFR */
	if (caps[0] & PHY_CAP_EHT_SU_BFR_MASK) {
		setbit((uint8 *)phycap, EHT_PHY_SU_BEAMFORMER_IDX);
	}
	/* b6: SU BFE */
	if (caps[0] & PHY_CAP_EHT_SU_BFE_MASK) {
		setbit((uint8 *)phycap, EHT_PHY_SU_BEAMFORMEE_IDX);
	}
	/* b7-9: BFE SS for BW <= 80M */
	if ((phyaccap & PHY_CAP_40MHZ) || (phyaccap & PHY_CAP_80MHZ)) {
		uint nss = ((caps[0] & PHY_CAP_EHT_BFESS_80_MASK) >> PHY_CAP_EHT_BFESS_80_OFFSET);

		setbits((uint8 *)phycap, sizeof(*phycap), EHT_PHY_BEAMFORMEE_SS_LE_80MHZ_POS,
			EHT_PHY_BEAMFORMEE_SS_LE_80MHZ_SZ, nss);
	}
	/* b10-12: BFE SS for BW == 160M */
	if ((sflags & (SISF_5G_PHY | SISF_DB_PHY)) && ((phyaccap & PHY_CAP_160MHZ))) {
		uint nss = ((caps[0] & PHY_CAP_EHT_BFESS_160_MASK) >> PHY_CAP_EHT_BFESS_160_OFFSET);

		setbits((uint8 *)phycap, sizeof(*phycap), EHT_PHY_BEAMFORMEE_SS_160MHZ_POS,
			EHT_PHY_BEAMFORMEE_SS_160MHZ_SZ, nss);
	}
	/* b13-15: BFE SS for BW == 320M */
	if ((sflags & (SISF_5G_PHY | SISF_DB_PHY)) && (phyaccap & PHY_CAP_SUP_6G) &&
		(phyaccap & PHY_CAP_320MHZ)) {
		uint nss = ((caps[0] & PHY_CAP_EHT_BFESS_320_MASK) >> PHY_CAP_EHT_BFESS_320_OFFSET);

		setbits((uint8 *)phycap, sizeof(*phycap), EHT_PHY_BEAMFORMEE_SS_320MHZ_POS,
			EHT_PHY_BEAMFORMEE_SS_320MHZ_SZ, nss);
	}
	/* b16-18: Snd Dimension for BW <= 80M */
	if ((phyaccap & PHY_CAP_40MHZ) || (phyaccap & PHY_CAP_80MHZ)) {
		setbits((uint8 *)phycap, sizeof(*phycap), EHT_PHY_N_SND_DIM_LE_80MHZ_POS,
			EHT_PHY_N_SND_DIM_LE_80MHZ_SZ, phy_ac_ehtcap_get_snd_dim_80(ctx));
	}
	/* b19-21: Snd Dimension for BW == 160M */
	if ((sflags & (SISF_5G_PHY | SISF_DB_PHY)) && ((phyaccap & PHY_CAP_160MHZ))) {
		setbits((uint8 *)phycap, sizeof(*phycap), EHT_PHY_N_SND_DIM_160MHZ_POS,
			EHT_PHY_N_SND_DIM_160MHZ_SZ, phy_ac_ehtcap_get_snd_dim_160(ctx));
	}
	/* b22-24: Snd Dimension for BW == 320M */
	if ((sflags & (SISF_5G_PHY | SISF_DB_PHY)) && (phyaccap & PHY_CAP_SUP_6G) &&
		(phyaccap & PHY_CAP_320MHZ)) {
		setbits((uint8 *)phycap, sizeof(*phycap), EHT_PHY_N_SND_DIM_320MHZ_POS,
			EHT_PHY_N_SND_DIM_320MHZ_SZ, phy_ac_ehtcap_get_snd_dim_320(ctx));
	}
	/* b25: NG16 SU FB */
	if (phy_ac_ehtcap_get_ng16_sufb(ctx)) {
		setbit((uint8 *)phycap, EHT_PHY_NG_EQ_16SU_FEEDBACK_IDX);
	}
	/* b26: NG16 MU FB */
	if (phy_ac_ehtcap_get_ng16_mufb(ctx)) {
		setbit((uint8 *)phycap, EHT_PHY_NG_EQ_16MU_FEEDBACK_IDX);
	}
	/* b27: SU FB 4_2 */
	if (phy_ac_ehtcap_get_codebook_sufb_4_2(ctx)) {
		setbit((uint8 *)phycap, EHT_PHY_CBOOK_SIZE_SU_FBACK_IDX);
	}
	/* b28: MU FB 7_5 */
	if (phy_ac_ehtcap_get_codebook_mufb_7_5(ctx)) {
		setbit((uint8 *)phycap, EHT_PHY_CBOOK_SIZE_MU_FBACK_IDX);
	}
	/* b29: Trig SU BF FB */
	if (phy_ac_ehtcap_get_trig_subf_fb(ctx)) {
		setbit((uint8 *)phycap, EHT_PHY_TRIG_SU_BFORMING_FBACK_IDX);
	}
	/* b30: Trig MU BF Partial BW FB */
	if (phy_ac_ehtcap_get_trig_mubf_partialbw_fb(ctx)) {
		setbit((uint8 *)phycap, EHT_PHY_TRIG_MU_BF_PART_BW_FBACK_IDX);
	}
	/* b31: Trig CQI FB */
	if (phy_ac_ehtcap_get_trig_cqi_fb(ctx)) {
		setbit((uint8 *)phycap, EHT_PHY_TRIG_CQI_FEEDBACK_IDX);
	}
	/* b32: Partail BW DL MUMIMO */
	if (phy_ac_ehtcap_get_partialbw_dlmumimo(ctx)) {
		setbit((uint8 *)phycap, EHT_PHY_PART_BW_DL_MUMIMO_IDX);
	}
	/* b33: PSR based SR */
	if (phy_ac_ehtcap_get_psr_sr(ctx)) {
		setbit((uint8 *)phycap, EHT_PHY_PSR_BASED_SR_IDX);
	}
	/* b34: Power boost factor support */
	if (phy_ac_ehtcap_get_pwrboost_support(ctx)) {
		setbit((uint8 *)phycap, EHT_PHY_POW_BOOST_FACTOR_IDX);
	}
	/* b35: MU PPDU 4xLTF 0.8us GI */
	if (phy_ac_ehtcap_get_muppdu_4xltf0p8gi(ctx)) {
		setbit((uint8 *)phycap, EHT_PHY_MU_PPDU_4xLTF);
	}
	/* b36-39: Max NC */
	if (sflags) {
		setbits((uint8 *)phycap, sizeof(*phycap), EHT_PHY_MAX_NC_POS,
			EHT_PHY_MAX_NC_SZ, phy_ac_ehtcap_get_maxnc(ctx));
	}
	/* b40: Non-trigger CQI FB */
	if (phy_ac_ehtcap_get_nontrig_cqi_fb(ctx)) {
		setbit((uint8 *)phycap, EHT_PHY_NONTRIG_CQI_FEEDBACK_IDX);
	}
	/* b41: Tx 1k/4k QAM RU < 242 support */
	if (phy_ac_ehtcap_get_tx_1k4kqam_smallru(ctx)) {
		setbit((uint8 *)phycap, EHT_PHY_TX_QAM1024_4096_LT_RU242_IDX);
	}
	/* b42: Rx 1k/4k QAM RU < 242 support */
	if (phy_ac_ehtcap_get_rx_1k4kqam_smallru(ctx)) {
		setbit((uint8 *)phycap, EHT_PHY_RX_QAM1024_4096_LT_RU242_IDX);
	}
	/* b43: PPET Present */
	// leave it as zero per discussion
	/* b44-45: common nonmical pkt padding */
	if (sflags) {
		setbits((uint8 *)phycap, sizeof(*phycap), EHT_PHY_CMN_NOM_PKT_PADDING_POS,
			EHT_PHY_CMN_NOM_PKT_PADDING_SZ, phy_ac_ehtcap_get_pktpadding(ctx));
	}
	/* b46-50: # of supported EHT-LTF */
	if (sflags) {
		setbits((uint8 *)phycap, sizeof(*phycap), EHT_PHY_MAX_NUM_SUP_EHT_LTFS_IDX,
			(1 + EHT_PHY_MAX_NUM_SUP_EHT_LTFS_SU_SZ +
			EHT_PHY_MAX_NUM_SUP_EHT_LTFS_MU_SZ), phy_ac_ehtcap_get_num_ehtltf(ctx));
	}
	/* b51-54: mcs15 support */
	if (sflags) {
		setbits((uint8 *)phycap, sizeof(*phycap), EHT_PHY_MCS15MRU_52TONE_IDX,
			4, phy_ac_ehtcap_get_mcs15mru(ctx));
	}
	/* b55: mcs14 support */
	if (phy_ac_ehtcap_get_ehtdup_mcs14(ctx)) {
		setbit((uint8 *)phycap, EHT_PHY_EHT_DUP_6GHZ_IDX);
	}
	/* b56: 20m STA NDP GT20 */
	if (phy_ac_ehtcap_get_20msta_rxndp_widerbw(ctx)) {
		setbit((uint8 *)phycap, EHT_PHY_20MHZSTA_RX_NDP_GT20_IDX);
	}
	/* b57: non-OFDMA UL MUMIMO BW <= 80M */
	if (((phyaccap & PHY_CAP_40MHZ) || (phyaccap & PHY_CAP_80MHZ)) &&
		phy_ac_ehtcap_get_nonofdma_ulmumimo_80(ctx)) {
		setbit((uint8 *)phycap, EHT_PHY_NONOFDMA_ULMUMIMO_BW_LE_80MHZ_IDX);
	}
	/* b58: non-OFDMA UL MUMIMO BW == 160M */
	if ((sflags & (SISF_5G_PHY | SISF_DB_PHY)) && ((phyaccap & PHY_CAP_160MHZ)) &&
		phy_ac_ehtcap_get_nonofdma_ulmumimo_160(ctx)) {
		setbit((uint8 *)phycap, EHT_PHY_NONOFDMA_ULMUMIMO_BW_160MHZ_IDX);
	}
	/* b59: non-OFDMA UL MUMIMO BW == 320M */
	if ((sflags & (SISF_5G_PHY | SISF_DB_PHY)) && (phyaccap & PHY_CAP_SUP_6G) &&
		(phyaccap & PHY_CAP_320MHZ) && phy_ac_ehtcap_get_nonofdma_ulmumimo_320(ctx)) {
		setbit((uint8 *)phycap, EHT_PHY_NONOFDMA_ULMUMIMO_BW_320MHZ_IDX);
	}
	/* b60: MUBFR BW <= 80M */
	if (((phyaccap & PHY_CAP_40MHZ) || (phyaccap & PHY_CAP_80MHZ)) &&
		phy_ac_ehtcap_get_mubfr_80(ctx)) {
		setbit((uint8 *)phycap, EHT_PHY_MU_BEAMFORMER_BW_LE_80MHZ_IDX);
	}
	/* b61: MUBFR BW == 160M */
	if ((sflags & (SISF_5G_PHY | SISF_DB_PHY)) && ((phyaccap & PHY_CAP_160MHZ)) &&
		phy_ac_ehtcap_get_mubfr_160(ctx)) {
		setbit((uint8 *)phycap, EHT_PHY_MU_BEAMFORMER_BW_160MHZ_IDX);
	}
	/* b62: MUBFR BW == 320M */
	if ((sflags & (SISF_5G_PHY | SISF_DB_PHY)) && (phyaccap & PHY_CAP_SUP_6G) &&
		(phyaccap & PHY_CAP_320MHZ) && phy_ac_ehtcap_get_mubfr_320(ctx)) {
		setbit((uint8 *)phycap, EHT_PHY_MU_BEAMFORMER_BW_320MHZ_IDX);
	}
}

bool
phy_ac_ehtcap_hw_cap(phy_info_t *pi)
{
	return TRUE;
}

static void
phy_ac_ehtcap_get_rateset(phy_type_ehtcap_ctx_t *ctx, wlc_eht_rateset_t *eht_rateset)
{
	phy_info_t *pi = (phy_info_t *)ctx;
	BCM_REFERENCE(pi);

	bzero(eht_rateset, sizeof(*eht_rateset));
	eht_rateset->flags = 0; /* no support for WLC_EHT_RS_FLAGS_MCS14 / WLC_EHT_RS_FLAGS_MCS15 */
	if (ACMAJORREV_133(pi->pubpi->phy_rev) /* 6726 */) {
		eht_rateset->mcs_map_bwle80 = WLC_EHT_MCS_MAP_MCS_0_13_NSS4;
		eht_rateset->mcs_map_bw160 = WLC_EHT_MCS_MAP_MCS_0_13_NSS4;
		eht_rateset->mcs_map_bw320 = WLC_EHT_MCS_MAP_MCS_0_13_NSS4;
	} else if (ACMAJORREV_134(pi->pubpi->phy_rev)) {
		eht_rateset->mcs_map_bwle80 = WLC_EHT_MCS_MAP_MCS_0_13_NSS2;
		eht_rateset->mcs_map_bw160 = WLC_EHT_MCS_MAP_MCS_0_13_NSS2;
		eht_rateset->mcs_map_bw320 = WLC_EHT_MCS_MAP_MCS_0_13_NSS2;
	} else if (ACMAJORREV_135(pi->pubpi->phy_rev)) {
		eht_rateset->mcs_map_bwle80 = WLC_EHT_MCS_MAP_MCS_0_13_NSS4;
		eht_rateset->mcs_map_bw160 = WLC_EHT_MCS_MAP_MCS_0_13_NSS4;
		eht_rateset->mcs_map_bw320 = WLC_EHT_MCS_MAP_MCS_NONE;
	} else if (ACMAJORREV_136(pi->pubpi->phy_rev)) {
		eht_rateset->mcs_map_bwle80 = WLC_EHT_MCS_MAP_MCS_0_13_NSS2;
		eht_rateset->mcs_map_bw160 = WLC_EHT_MCS_MAP_MCS_NONE;
		eht_rateset->mcs_map_bw320 = WLC_EHT_MCS_MAP_MCS_NONE;
	} else if (ACMAJORREV_137(pi->pubpi->phy_rev)) {
		eht_rateset->mcs_map_bwle80 = WLC_EHT_MCS_MAP_MCS_0_13_NSS3;
		eht_rateset->mcs_map_bw160 = WLC_EHT_MCS_MAP_MCS_NONE;
		eht_rateset->mcs_map_bw320 = WLC_EHT_MCS_MAP_MCS_NONE;
	} else if (ACMAJORREV_138(pi->pubpi->phy_rev)) {
		eht_rateset->mcs_map_bwle80 = WLC_EHT_MCS_MAP_MCS_0_13_NSS2;
		eht_rateset->mcs_map_bw160 = WLC_EHT_MCS_MAP_MCS_0_13_NSS2;
		eht_rateset->mcs_map_bw320 = WLC_EHT_MCS_MAP_MCS_NONE;
	} else if (ACMAJORREV_139(pi->pubpi->phy_rev) /* 6718A0 */) {
		eht_rateset->mcs_map_bwle80 = WLC_EHT_MCS_MAP_MCS_0_13_NSS4;
		eht_rateset->mcs_map_bw160 = WLC_EHT_MCS_MAP_MCS_0_13_NSS4;
		eht_rateset->mcs_map_bw320 = WLC_EHT_MCS_MAP_MCS_0_13_NSS4;
	} else if (IS_67192G(pi) /* 6719 2G */) {
		eht_rateset->mcs_map_bwle80 = WLC_EHT_MCS_MAP_MCS_0_13_NSS4;
		eht_rateset->mcs_map_bw160 = WLC_EHT_MCS_MAP_MCS_NONE;
		eht_rateset->mcs_map_bw320 = WLC_EHT_MCS_MAP_MCS_NONE;
	} else if (IS_67195G(pi) || ACMAJORREV_140(pi->pubpi->phy_rev) /* 6719A0/6776 5G */) {
		eht_rateset->mcs_map_bwle80 = WLC_EHT_MCS_MAP_MCS_0_13_NSS4;
		eht_rateset->mcs_map_bw160 = WLC_EHT_MCS_MAP_MCS_0_13_NSS4;
		eht_rateset->mcs_map_bw320 = WLC_EHT_MCS_MAP_MCS_NONE;
	} else if (ACMAJORREV_144(pi->pubpi->phy_rev) /* 6776 2G */) {
		eht_rateset->mcs_map_bwle80 = WLC_EHT_MCS_MAP_MCS_0_13_NSS2;
		eht_rateset->mcs_map_bw160 = WLC_EHT_MCS_MAP_MCS_NONE;
		eht_rateset->mcs_map_bw320 = WLC_EHT_MCS_MAP_MCS_NONE;
	} else if (ACMAJORREV_145(pi->pubpi->phy_rev) /* 6775 BW320 */) {
		eht_rateset->mcs_map_bwle80 = WLC_EHT_MCS_MAP_MCS_0_13_NSS2;
		eht_rateset->mcs_map_bw160 = WLC_EHT_MCS_MAP_MCS_0_13_NSS2;
		eht_rateset->mcs_map_bw320 = WLC_EHT_MCS_MAP_MCS_0_13_NSS2;
	} else if (ACMAJORREV_146(pi->pubpi->phy_rev) /* 6775 BW160 */) {
		eht_rateset->mcs_map_bwle80 = WLC_EHT_MCS_MAP_MCS_0_13_NSS2;
		eht_rateset->mcs_map_bw160 = WLC_EHT_MCS_MAP_MCS_0_13_NSS2;
		eht_rateset->mcs_map_bw320 = WLC_EHT_MCS_MAP_MCS_NONE;
	} else if (ACMAJORREV_147(pi->pubpi->phy_rev) /* 6712 5G */) {
		eht_rateset->mcs_map_bwle80 = WLC_EHT_MCS_MAP_MCS_0_13_NSS2;
		eht_rateset->mcs_map_bw160 = WLC_EHT_MCS_MAP_MCS_0_13_NSS2;
		eht_rateset->mcs_map_bw320 = WLC_EHT_MCS_MAP_MCS_NONE;
	} else if (ACMAJORREV_148(pi->pubpi->phy_rev) /* 6712 2G */) {
		eht_rateset->mcs_map_bwle80 = WLC_EHT_MCS_MAP_MCS_0_13_NSS2;
		eht_rateset->mcs_map_bw160 = WLC_EHT_MCS_MAP_MCS_NONE;
		eht_rateset->mcs_map_bw320 = WLC_EHT_MCS_MAP_MCS_NONE;
	} else if (ACMAJORREV_149(pi->pubpi->phy_rev) /* 6718B0 */) {
		eht_rateset->mcs_map_bwle80 = WLC_EHT_MCS_MAP_MCS_0_13_NSS4;
		eht_rateset->mcs_map_bw160 = WLC_EHT_MCS_MAP_MCS_0_13_NSS4;
		eht_rateset->mcs_map_bw320 = WLC_EHT_MCS_MAP_MCS_0_13_NSS4;
	} else {
		ASSERT(0);
	}
}

static uint8
phy_ac_ehtcap_get_ppet(phy_type_ehtcap_ctx_t *ctx)
{
	/* All revs require ppet16 for all nss/ru/mcs combinations */
	return WL_EHT_PPET_16US;
}

static bool
phy_ac_ehtcap_get_bw320cap(phy_type_ehtcap_ctx_t *ctx)
{
	phy_info_t *pi = (phy_info_t *)ctx;

	return (pi->u.pi_acphy->phy_caps & PHY_CAP_320MHZ) ? TRUE: FALSE;
}

/* returns the HW capability of the PHY */
static bool
phy_ac_ehtcap_get_ru242BWLT20(phy_type_ehtcap_ctx_t *ctx)
{
	/* TODO:WL11BE:BW20 if our device is force to be a BW20 STA for testing purpose, should it
	 * return false?
	 */

	return TRUE;
}

static bool
phy_ac_ehtcap_get_ndp4xltf3p2gi(phy_type_ehtcap_ctx_t *ctx)
{
	phy_info_t *pi = (phy_info_t *)ctx;
	bool ndp4xltf3p2gi = FALSE;
	BCM_REFERENCE(pi);

	ndp4xltf3p2gi = TRUE;
	if (ACMAJORREV_133(pi->pubpi->phy_rev)) {
		ndp4xltf3p2gi = TRUE;
	}

	return ndp4xltf3p2gi;
}

static bool
phy_ac_ehtcap_get_partialbw_ulmumimo(phy_type_ehtcap_ctx_t *ctx)
{
	return FALSE;
}

static bool
phy_ac_ehtcap_get_subfr(phy_type_ehtcap_ctx_t *ctx)
{
	phy_info_t *pi = (phy_info_t *)ctx;
	bool subfr = FALSE;
	BCM_REFERENCE(pi);

	subfr = (READ_PHYREGFLD(pi, PhyCapability1, SupportTxBeamformer) == 1);

	return subfr;
}

static bool
phy_ac_ehtcap_get_subfe(phy_type_ehtcap_ctx_t *ctx)
{
	phy_info_t *pi = (phy_info_t *)ctx;
	bool subfe = FALSE;
	BCM_REFERENCE(pi);

	subfe = (READ_PHYREGFLD(pi, PhyCapability1, SupportTxBeamformee) == 1);

	return subfe;
}

static uint8
phy_ac_ehtcap_get_bfess_80(phy_type_ehtcap_ctx_t *ctx)
{
	phy_info_t *pi = (phy_info_t *)ctx;
	uint8 subfe_80 = 0;
	BCM_REFERENCE(pi);

	subfe_80 = READ_PHYREGFLD(pi, HTSigTones, support_txbf_chanest_max_nsts);
	subfe_80 = subfe_80 - 1;

	return subfe_80;
}

static uint8
phy_ac_ehtcap_get_bfess_160(phy_type_ehtcap_ctx_t *ctx)
{
	phy_info_t *pi = (phy_info_t *)ctx;
	uint8 subfe_160 = 0;
	BCM_REFERENCE(pi);

	if (pi->u.pi_acphy->phy_caps & PHY_CAP_160MHZ) {
		subfe_160 = READ_PHYREGFLD(pi, HTSigTones, support_txbf_chanest_max_nsts);
		subfe_160 = subfe_160 - 1;
	}

	return subfe_160;
}

static uint8
phy_ac_ehtcap_get_bfess_320(phy_type_ehtcap_ctx_t *ctx)
{
	phy_info_t *pi = (phy_info_t *)ctx;
	uint8 subfe_320 = 0;
	BCM_REFERENCE(pi);

	if (pi->u.pi_acphy->phy_caps & PHY_CAP_320MHZ) {
		subfe_320 = READ_PHYREGFLD(pi, HTSigTones, support_txbf_chanest_max_nsts);
		subfe_320 = subfe_320 - 1;
	}

	return subfe_320;
}

static uint8
phy_ac_ehtcap_get_snd_dim_80(phy_type_ehtcap_ctx_t *ctx)
{
	phy_info_t *pi = (phy_info_t *)ctx;
	phy_stf_data_t *stf_shdata = phy_stf_get_data(pi->stfi);
	uint8 txcap = PHY_BITSCNT(stf_shdata->phytxchain);

	return txcap;
}

static uint8
phy_ac_ehtcap_get_snd_dim_160(phy_type_ehtcap_ctx_t *ctx)
{
	phy_info_t *pi = (phy_info_t *)ctx;
	phy_stf_data_t *stf_shdata = phy_stf_get_data(pi->stfi);
	uint8 txcap = PHY_BITSCNT(stf_shdata->phytxchain);

	return txcap;
}

static uint8
phy_ac_ehtcap_get_snd_dim_320(phy_type_ehtcap_ctx_t *ctx)
{
	phy_info_t *pi = (phy_info_t *)ctx;
	phy_stf_data_t *stf_shdata = phy_stf_get_data(pi->stfi);
	uint8 txcap = PHY_BITSCNT(stf_shdata->phytxchain);

	return txcap;
}

static bool
phy_ac_ehtcap_get_ng16_sufb(phy_type_ehtcap_ctx_t *ctx)
{
	return FALSE;
}

static bool
phy_ac_ehtcap_get_ng16_mufb(phy_type_ehtcap_ctx_t *ctx)
{
	return FALSE;
}

static bool
phy_ac_ehtcap_get_codebook_sufb_4_2(phy_type_ehtcap_ctx_t *ctx)
{
	return FALSE;
}

static bool
phy_ac_ehtcap_get_codebook_mufb_7_5(phy_type_ehtcap_ctx_t *ctx)
{
	return FALSE;
}

static bool
phy_ac_ehtcap_get_trig_subf_fb(phy_type_ehtcap_ctx_t *ctx)
{
	return TRUE;
}

static bool
phy_ac_ehtcap_get_trig_mubf_partialbw_fb(phy_type_ehtcap_ctx_t *ctx)
{
	return TRUE;
}

static bool
phy_ac_ehtcap_get_trig_cqi_fb(phy_type_ehtcap_ctx_t *ctx)
{
	return TRUE;
}

static bool
phy_ac_ehtcap_get_partialbw_dlmumimo(phy_type_ehtcap_ctx_t *ctx)
{
	return FALSE;
}

static bool
phy_ac_ehtcap_get_psr_sr(phy_type_ehtcap_ctx_t *ctx)
{
	return FALSE;
}

static bool
phy_ac_ehtcap_get_pwrboost_support(phy_type_ehtcap_ctx_t *ctx)
{
	return FALSE;
}

static bool
phy_ac_ehtcap_get_muppdu_4xltf0p8gi(phy_type_ehtcap_ctx_t *ctx)
{
	return FALSE;
}

static uint8
phy_ac_ehtcap_get_maxnc(phy_type_ehtcap_ctx_t *ctx)
{
	phy_info_t *pi = (phy_info_t *)ctx;
	phy_stf_data_t *stf_shdata = phy_stf_get_data(pi->stfi);
	uint8 rxcap = PHY_BITSCNT(stf_shdata->phyrxchain);

	return rxcap;
}

static bool
phy_ac_ehtcap_get_nontrig_cqi_fb(phy_type_ehtcap_ctx_t *ctx)
{
	return TRUE;
}

static bool
phy_ac_ehtcap_get_tx_1k4kqam_smallru(phy_type_ehtcap_ctx_t *ctx)
{
	return TRUE;
}

static bool
phy_ac_ehtcap_get_rx_1k4kqam_smallru(phy_type_ehtcap_ctx_t *ctx)
{
	return TRUE;
}

static uint8
phy_ac_ehtcap_get_pktpadding(phy_type_ehtcap_ctx_t *ctx)
{
	phy_info_t *pi = (phy_info_t *)ctx;
	uint8 tmp = 0;
	BCM_REFERENCE(pi);

	tmp = 2;
	//FIXME6726
	//FIXME6765

	return tmp;
}

static uint8
phy_ac_ehtcap_get_num_ehtltf(phy_type_ehtcap_ctx_t *ctx)
{
	phy_info_t *pi = (phy_info_t *)ctx;
	uint8 tmp = 0;
	BCM_REFERENCE(pi);

	tmp = 1 + (1 << 1); //B0 = 1, B1~2 = 1, B3~4 = 0

	return tmp;
}

static uint8
phy_ac_ehtcap_get_mcs15mru(phy_type_ehtcap_ctx_t *ctx)
{
	return 0; /* no support */
}

static bool
phy_ac_ehtcap_get_ehtdup_mcs14(phy_type_ehtcap_ctx_t *ctx)
{
	return FALSE; /* not supported */
}

static bool
phy_ac_ehtcap_get_20msta_rxndp_widerbw(phy_type_ehtcap_ctx_t *ctx)
{
	return FALSE;
}

static bool
phy_ac_ehtcap_get_nonofdma_ulmumimo_80(phy_type_ehtcap_ctx_t *ctx)
{
	return TRUE;
}

static bool
phy_ac_ehtcap_get_nonofdma_ulmumimo_160(phy_type_ehtcap_ctx_t *ctx)
{
	phy_info_t *pi = (phy_info_t *)ctx;
	bool tmp = FALSE;
	BCM_REFERENCE(pi);

	if (pi->u.pi_acphy->phy_caps & PHY_CAP_160MHZ) {
		tmp = TRUE;
	}

	return tmp;
}

static bool
phy_ac_ehtcap_get_nonofdma_ulmumimo_320(phy_type_ehtcap_ctx_t *ctx)
{
	phy_info_t *pi = (phy_info_t *)ctx;
	bool tmp = FALSE;

	if (pi->u.pi_acphy->phy_caps & PHY_CAP_320MHZ) {
		tmp = TRUE;
	}

	return tmp;
}

static bool
phy_ac_ehtcap_get_mubfr_80(phy_type_ehtcap_ctx_t *ctx)
{
	return TRUE;
}

static bool
phy_ac_ehtcap_get_mubfr_160(phy_type_ehtcap_ctx_t *ctx)
{
	phy_info_t *pi = (phy_info_t *)ctx;
	bool tmp = FALSE;

	if (pi->u.pi_acphy->phy_caps & PHY_CAP_160MHZ) {
		tmp = TRUE;
	}

	return tmp;
}

static bool
phy_ac_ehtcap_get_mubfr_320(phy_type_ehtcap_ctx_t *ctx)
{
	phy_info_t *pi = (phy_info_t *)ctx;
	bool tmp = FALSE;

	BCM_REFERENCE(pi);
	if (ACMAJORREV_133_134_139_149(pi->pubpi->phy_rev)) {
		tmp = TRUE;
	}

	return tmp;
}

/* Returns Generic EHT capabilities */
uint32
wlc_phy_ac_ehtcaps_x(phy_info_t *pi, uint idx)
{
	ASSERT(idx < ARRAYSIZE(pi->u.pi_acphy->ehtcapi->phy_eht_caps));
	if (pi->u.pi_acphy && pi->u.pi_acphy->ehtcapi) {
		return (pi->u.pi_acphy->ehtcapi->phy_eht_caps[idx]);
	} else {
		return 0;
	}
}

#endif /* WL11BE */
