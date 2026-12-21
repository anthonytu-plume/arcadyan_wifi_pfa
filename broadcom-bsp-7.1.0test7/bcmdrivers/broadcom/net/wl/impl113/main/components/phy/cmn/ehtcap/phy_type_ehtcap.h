/*
 * EHT phy module internal interface (to PHY specific implementation).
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
 * $Id: phy_type_ehtcap.h 832087 2023-11-01 19:27:57Z $
 */

#ifndef _phy_type_ehtcap_h_
#define _phy_type_ehtcap_h_

#include <typedefs.h>
#include <phy_ehtcap.h>
#include <802.11be.h>
#include <phy_ehtcap_api.h>

/*
 * PHY type implementation interface.
 *
 * Each PHY type implements the following functionality and registers the functions
 * via a vtbl/ftbl defined below, along with a context 'ctx' pointer.
 */

typedef void phy_type_ehtcap_ctx_t;

typedef void (*phy_type_ehtcap_get_cap_fn_t)(phy_type_ehtcap_ctx_t *ctx, eht_phy_cap_t *phycap);
typedef void (*phy_type_ehtcap_get_rateset_fn_t)(phy_type_ehtcap_ctx_t *ctx,
	wlc_eht_rateset_t *eht_rateset);
typedef uint8 (*phy_type_ehtcap_get_ppet_fn_t)(phy_type_ehtcap_ctx_t *ctx);
typedef bool (*phy_type_ehtcap_get_bw320cap_fn_t)(phy_type_ehtcap_ctx_t *ctx);
typedef bool (*phy_type_ehtcap_get_ru242BWLT20_fn_t)(phy_type_ehtcap_ctx_t *ctx);
typedef bool (*phy_type_ehtcap_get_ndp4xltf3p2gi_fn_t)(phy_type_ehtcap_ctx_t *ctx);
typedef bool (*phy_type_ehtcap_get_partialbw_ulmumimo_fn_t)(phy_type_ehtcap_ctx_t *ctx);
typedef bool (*phy_type_ehtcap_get_subfr_fn_t)(phy_type_ehtcap_ctx_t *ctx);
typedef bool (*phy_type_ehtcap_get_subfe_fn_t)(phy_type_ehtcap_ctx_t *ctx);
typedef uint8 (*phy_type_ehtcap_get_bfess_80_fn_t)(phy_type_ehtcap_ctx_t *ctx);
typedef uint8 (*phy_type_ehtcap_get_bfess_160_fn_t)(phy_type_ehtcap_ctx_t *ctx);
typedef uint8 (*phy_type_ehtcap_get_bfess_320_fn_t)(phy_type_ehtcap_ctx_t *ctx);
typedef uint8 (*phy_type_ehtcap_get_snd_dim_80_fn_t)(phy_type_ehtcap_ctx_t *ctx);
typedef uint8 (*phy_type_ehtcap_get_snd_dim_160_fn_t)(phy_type_ehtcap_ctx_t *ctx);
typedef uint8 (*phy_type_ehtcap_get_snd_dim_320_fn_t)(phy_type_ehtcap_ctx_t *ctx);
typedef bool (*phy_type_ehtcap_get_ng16_sufb_fn_t)(phy_type_ehtcap_ctx_t *ctx);
typedef bool (*phy_type_ehtcap_get_ng16_mufb_fn_t)(phy_type_ehtcap_ctx_t *ctx);
typedef bool (*phy_type_ehtcap_get_codebook_sufb_4_2_fn_t)(phy_type_ehtcap_ctx_t *ctx);
typedef bool (*phy_type_ehtcap_get_codebook_mufb_7_5_fn_t)(phy_type_ehtcap_ctx_t *ctx);
typedef bool (*phy_type_ehtcap_get_trig_subf_fb_fn_t)(phy_type_ehtcap_ctx_t *ctx);
typedef bool (*phy_type_ehtcap_get_trig_mubf_partialbw_fb_fn_t)(phy_type_ehtcap_ctx_t *ctx);
typedef bool (*phy_type_ehtcap_get_trig_cqi_fb_fn_t)(phy_type_ehtcap_ctx_t *ctx);
typedef bool (*phy_type_ehtcap_get_partialbw_dlmumimo_fn_t)(phy_type_ehtcap_ctx_t *ctx);
typedef bool (*phy_type_ehtcap_get_psr_sr_fn_t)(phy_type_ehtcap_ctx_t *ctx);
typedef bool (*phy_type_ehtcap_get_pwrboost_support_fn_t)(phy_type_ehtcap_ctx_t *ctx);
typedef bool (*phy_type_ehtcap_get_muppdu_4xltf0p8gi_fn_t)(phy_type_ehtcap_ctx_t *ctx);
typedef uint8 (*phy_type_ehtcap_get_maxnc_fn_t)(phy_type_ehtcap_ctx_t *ctx);
typedef bool (*phy_type_ehtcap_get_nontrig_cqi_fb_fn_t)(phy_type_ehtcap_ctx_t *ctx);
typedef bool (*phy_type_ehtcap_get_tx_1k4kqam_smallru_fn_t)(phy_type_ehtcap_ctx_t *ctx);
typedef bool (*phy_type_ehtcap_get_rx_1k4kqam_smallru_fn_t)(phy_type_ehtcap_ctx_t *ctx);
typedef uint8 (*phy_type_ehtcap_get_pktpadding_fn_t)(phy_type_ehtcap_ctx_t *ctx);
typedef uint8 (*phy_type_ehtcap_get_num_ehtltf_fn_t)(phy_type_ehtcap_ctx_t *ctx);
typedef uint8 (*phy_type_ehtcap_get_mcs15mru_fn_t)(phy_type_ehtcap_ctx_t *ctx);
typedef bool (*phy_type_ehtcap_get_ehtdup_mcs14_fn_t)(phy_type_ehtcap_ctx_t *ctx);
typedef bool (*phy_type_ehtcap_get_20msta_rxndp_widerbw_fn_t)(phy_type_ehtcap_ctx_t *ctx);
typedef bool (*phy_type_ehtcap_get_nonofdma_ulmumimo_80_fn_t)(phy_type_ehtcap_ctx_t *ctx);
typedef bool (*phy_type_ehtcap_get_nonofdma_ulmumimo_160_fn_t)(phy_type_ehtcap_ctx_t *ctx);
typedef bool (*phy_type_ehtcap_get_nonofdma_ulmumimo_320_fn_t)(phy_type_ehtcap_ctx_t *ctx);
typedef bool (*phy_type_ehtcap_get_mubfr_80_fn_t)(phy_type_ehtcap_ctx_t *ctx);
typedef bool (*phy_type_ehtcap_get_mubfr_160_fn_t)(phy_type_ehtcap_ctx_t *ctx);
typedef bool (*phy_type_ehtcap_get_mubfr_320_fn_t)(phy_type_ehtcap_ctx_t *ctx);

typedef struct {
	phy_type_ehtcap_ctx_t			*ctx;
	phy_type_ehtcap_get_cap_fn_t		ehtcap_get_cap;
	phy_type_ehtcap_get_rateset_fn_t	ehtcap_get_rateset;
	phy_type_ehtcap_get_ppet_fn_t		ehtcap_get_ppet;
	phy_type_ehtcap_get_bw320cap_fn_t	ehtcap_get_bw320cap;
	phy_type_ehtcap_get_ru242BWLT20_fn_t	ehtcap_get_ru242BWLT20;
	phy_type_ehtcap_get_ndp4xltf3p2gi_fn_t	ehtcap_get_ndp4xltf3p2gi;
	phy_type_ehtcap_get_partialbw_ulmumimo_fn_t	ehtcap_get_partialbw_ulmumimo;
	phy_type_ehtcap_get_subfr_fn_t		ehtcap_get_subfr;
	phy_type_ehtcap_get_subfe_fn_t		ehtcap_get_subfe;
	phy_type_ehtcap_get_bfess_80_fn_t	ehtcap_get_bfess_80;
	phy_type_ehtcap_get_bfess_160_fn_t	ehtcap_get_bfess_160;
	phy_type_ehtcap_get_bfess_320_fn_t	ehtcap_get_bfess_320;
	phy_type_ehtcap_get_snd_dim_80_fn_t	ehtcap_get_snd_dim_80;
	phy_type_ehtcap_get_snd_dim_160_fn_t	ehtcap_get_snd_dim_160;
	phy_type_ehtcap_get_snd_dim_320_fn_t	ehtcap_get_snd_dim_320;
	phy_type_ehtcap_get_ng16_sufb_fn_t	ehtcap_get_ng16_sufb;
	phy_type_ehtcap_get_ng16_mufb_fn_t	ehtcap_get_ng16_mufb;
	phy_type_ehtcap_get_codebook_sufb_4_2_fn_t	ehtcap_get_codebook_sufb_4_2;
	phy_type_ehtcap_get_codebook_mufb_7_5_fn_t	ehtcap_get_codebook_mufb_7_5;
	phy_type_ehtcap_get_trig_subf_fb_fn_t		ehtcap_get_trig_subf_fb;
	phy_type_ehtcap_get_trig_mubf_partialbw_fb_fn_t	ehtcap_get_trig_mubf_partialbw_fb;
	phy_type_ehtcap_get_trig_cqi_fb_fn_t		ehtcap_get_trig_cqi_fb;
	phy_type_ehtcap_get_partialbw_dlmumimo_fn_t	ehtcap_get_partialbw_dlmumimo;
	phy_type_ehtcap_get_psr_sr_fn_t			ehtcap_get_psr_sr;
	phy_type_ehtcap_get_pwrboost_support_fn_t	ehtcap_get_pwrboost_support;
	phy_type_ehtcap_get_muppdu_4xltf0p8gi_fn_t	ehtcap_get_muppdu_4xltf0p8gi;
	phy_type_ehtcap_get_maxnc_fn_t			ehtcap_get_maxnc;
	phy_type_ehtcap_get_nontrig_cqi_fb_fn_t		ehtcap_get_nontrig_cqi_fb;
	phy_type_ehtcap_get_tx_1k4kqam_smallru_fn_t	ehtcap_get_tx_1k4kqam_smallru;
	phy_type_ehtcap_get_rx_1k4kqam_smallru_fn_t	ehtcap_get_rx_1k4kqam_smallru;
	phy_type_ehtcap_get_pktpadding_fn_t		ehtcap_get_pktpadding;
	phy_type_ehtcap_get_num_ehtltf_fn_t		ehtcap_get_num_ehtltf;
	phy_type_ehtcap_get_mcs15mru_fn_t		ehtcap_get_mcs15mru;
	phy_type_ehtcap_get_ehtdup_mcs14_fn_t		ehtcap_get_ehtdup_mcs14;
	phy_type_ehtcap_get_20msta_rxndp_widerbw_fn_t	ehtcap_get_20msta_rxndp_widerbw;
	phy_type_ehtcap_get_nonofdma_ulmumimo_80_fn_t	ehtcap_get_nonofdma_ulmumimo_80;
	phy_type_ehtcap_get_nonofdma_ulmumimo_160_fn_t	ehtcap_get_nonofdma_ulmumimo_160;
	phy_type_ehtcap_get_nonofdma_ulmumimo_320_fn_t	ehtcap_get_nonofdma_ulmumimo_320;
	phy_type_ehtcap_get_mubfr_80_fn_t		ehtcap_get_mubfr_80;
	phy_type_ehtcap_get_mubfr_160_fn_t		ehtcap_get_mubfr_160;
	phy_type_ehtcap_get_mubfr_320_fn_t		ehtcap_get_mubfr_320;
} phy_type_ehtcap_fns_t;

/*
 * Register/unregister PHY type implementation.
 * Register returns BCME_XXXX.
 */
int phy_ehtcap_register_impl(phy_ehtcap_info_t *ri, phy_type_ehtcap_fns_t *fns);
void phy_ehtcap_unregister_impl(phy_ehtcap_info_t *ri);

#endif /* _phy_type_ehtcap_h_ */
