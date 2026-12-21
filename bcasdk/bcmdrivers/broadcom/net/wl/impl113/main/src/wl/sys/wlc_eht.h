/*
 * 802.11be EHT MAC signaling and d11 h/w manipulation.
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
 * $Id: wlc_eht.h 880876 2026-10-20 17:49:36Z $
 */

#ifndef _wlc_eht_h_
#define _wlc_eht_h_

#include <wlc_types.h>
#ifdef WL11BE
#include <802.11be.h>
#include <phy_ac_ehtcap.h>
#endif

/* scb EHT flags (note relation to wlioctl_defs.h scb eht flags) */
#define SCB_EHT_SU_BFR			0x00001
#define SCB_EHT_MU_BFR			0x00002
#define SCB_EHT_SU_MU_BFE		0x00004
#define SCB_EHT_BFE_CQI_FDB		0x00008 /**< STA supports CQI fback during TB sounding */
#define SCB_EHT_OMI			0x00100

/* puncturing constraints */
#define PUNC_40MHZ		0x3
#define PUNC_80MHZ		0xf
#define PUNC_160MHZ		0xff
#define PUNC_320MHZ		0xffff
#define NUM_20IN80MHZ		4
#define SHIFT_20MHZ		1
#define SHIFT_40MHZ		2
#define SHIFT_80MHZ		4
#define SHIFT_160MHZ		8

#ifdef WL11BN
/* NPCA's per-bandwidth entries in MX_EHT_PPCTL_BLK start right after the 5 EHT (BW20IDX..BW320IDX)
 * entries - offset must match ucode's C_PPCTL_NPCA_OFFSET.
 * There is no MX_EHT_PPCTL_NPCA_BW so the address is computed from MX_EHT_PPCTL_BLK(wlc)
 */
#define WLC_EHT_PPCTL_NPCA_OFFSET	5
#define MX_EHT_PPCTL_NPCA_BW(wlc, bw_idx) \
	(MX_EHT_PPCTL_BLK(wlc) + ((WLC_EHT_PPCTL_NPCA_OFFSET + (bw_idx)) * 2))

/* sentinel written to MX_EHT_PPCTL_NPCA_BW* entries wider than the current NPCA chanspec bandwidth,
 * so ucode/LMAC can deduce the active NPCA bandwidth.
 */
#define MX_EHT_PPCTL_NPCA_UNUSED	0xFFFFu
#endif /* WL11BN */

#define LOW_20IN80MHZ		0x1
#define HIGH_20IN80MHZ		0x8

#define LOW_20IN160MHZ		0x01
#define HIGH_20IN160MHZ		0x80
#define LOW_40IN160MHZ		0x03
#define HIGH_40IN160MHZ		0xc0

#define LOW_20IN320MHZ		0x0001
#define LOW_40IN320MHZ		0x0003
#define HIGH_40IN320MHZ		0xc000
#define LOW_80IN320MHZ		0x000f
#define HIGH_80IN320MHZ		0xf000
#define HIGHLOW_40IN320MHZ	0x0030
#define LOWHIGH_40IN320MHZ	0x0c00

/* 80MHz puncture patterns */
#define LL_20IN80MHZ		0x1
#define LU_20IN80MHZ		0x2
#define UL_20IN80MHZ		0x4
#define UU_20IN80MHZ		0x8

/* 160MHz puncture patterns */
#define LLL_20IN160MHZ		0x01
#define LLU_20IN160MHZ		0x02
#define LUL_20IN160MHZ		0x04
#define LUU_20IN160MHZ		0x08
#define ULL_20IN160MHZ		0x10
#define ULU_20IN160MHZ		0x20
#define UUL_20IN160MHZ		0x40
#define UUU_20IN160MHZ		0x80

#define LL_40IN160MHZ		0x03
#define LU_40IN160MHZ		0x0c
#define UL_40IN160MHZ		0x30
#define UU_40IN160MHZ		0xc0

/* 320MHz puncture patterns */
#define LLL_40IN320MHZ		0x0003
#define LLU_40IN320MHZ		0x000c
#define LUL_40IN320MHZ		0x0030
#define LUU_40IN320MHZ		0x00c0
#define ULL_40IN320MHZ		0x0300
#define ULU_40IN320MHZ		0x0c00
#define UUL_40IN320MHZ		0x3000
#define UUU_40IN320MHZ		0xc000

#define LL_80IN320MHZ		0x000f
#define LU_80IN320MHZ		0x00f0
#define UL_80IN320MHZ		0x0f00
#define UU_80IN320MHZ		0xf000

#define L_80_LUL_40IN320MHZ	0x003f
#define L_80_LUU_40IN320MHZ	0x00cf
#define L_80_ULL_40IN320MHZ	0x030f
#define L_80_ULU_40IN320MHZ	0x0c0f
#define L_80_UUL_40IN320MHZ	0x300f
#define L_80_UUU_40IN320MHZ	0xc00f

#define U_80_ULU_40IN320MHZ	0xfc00
#define U_80_ULL_40IN320MHZ	0xf300
#define U_80_LUU_40IN320MHZ	0xf0c0
#define U_80_LUL_40IN320MHZ	0xf030
#define U_80_LLU_40IN320MHZ	0xf00c
#define U_80_LLL_40IN320MHZ	0xf003

/* primary and secondary subband puncturing */
#define LOWER_160IN320MHZ_PUNC	0x00ff
#define MID_160IN320MHZ_PUNC	0x0ff0
#define HIGHER_160IN320MHZ_PUNC	0xff00
#define LOWER_80IN160MHZ_PUNC	0x000f
#define HIGHER_80IN160MHZ_PUNC	0x00f0
#define LOWER_40IN80MHZ_PUNC	0x0003
#define HIGHER_40IN80MHZ_PUNC	0x000c

#ifdef WL11BE
#define WLC_EHT_SU_BFR_CAP_PHY(w) \
		((wlc_phy_ac_ehtcaps(WLC_PI((w))) & PHY_CAP_EHT_SU_BFR_MASK) != 0)
/* our PHYHW is either capable of MU_BFR for all bandwidths, or for none */
#define WLC_EHT_SU_MU_BFR_CAP_PHY(w) \
		((wlc_phy_ac_ehtcaps1(WLC_PI((w))) & \
		  (PHY_CAP_EHT1_MU_BFR_80_MASK | PHY_CAP_EHT1_MU_BFR_160_MASK | \
		   PHY_CAP_EHT1_MU_BFR_320_MASK)) != 0)
#define WLC_EHT_SU_BFE_CAP_PHY(w) \
		((wlc_phy_ac_ehtcaps(WLC_PI((w))) & PHY_CAP_EHT_SU_BFE_MASK) != 0)
#define WLC_EHT_SU_MU_BFE_CAP_PHY(w) \
		((wlc_phy_ac_ehtcaps1(WLC_PI((w))) & PHY_CAP_EHT1_SU_MU_BFE_MASK) != 0)

#define WLC_EHT_PUNCT_DEFAULT(w)	(EHT_ENAB(w->pub) && \
					((w->pub->_eht_punct_feat) & WLC_EHT_PUNCT_ENAB_DEF))
#define WLC_DFS_PUNCT_ENAB_ISM(w)	(EHT_ENAB(w->pub) && \
					((w->pub->_eht_punct_feat) & WLC_EHT_PUNCT_ENAB_DFSISM))
#define WLC_DFS_PUNCT_ENAB_CAC(w)	(EHT_ENAB(w->pub) && \
					((w->pub->_eht_punct_feat) & WLC_EHT_PUNCT_ENAB_DFSCAC))
#define WLC_DFS_PUNCT_ENAB_ZDFS(w)	(EHT_ENAB(w->pub) && \
					((w->pub->_eht_punct_feat) & WLC_EHT_PUNCT_ENAB_ZDFS))
#define WLC_DFS_PUNCT_ENAB_ZDFS2G(w)	(EHT_ENAB(w->pub) && \
					((w->pub->_eht_punct_feat) & WLC_EHT_PUNCT_ENAB_ZDFS2G))
#define WLC_EHT_PUNCT_RSSI(w)		(EHT_ENAB(w->pub) && \
					((w->pub->_eht_punct_feat) & WLC_EHT_PUNCT_ENAB_RSSI))
#define WLC_EHT_PUNCT_AFC(w)		(EHT_ENAB(w->pub) && \
					((w->pub->_eht_punct_feat) & WLC_EHT_PUNCT_ENAB_AFC))
#define WLC_EHT_PUNCT_CLM(w)		(EHT_ENAB(w->pub) && \
					((w->pub->_eht_punct_feat) & WLC_EHT_PUNCT_ENAB_CLM))
#define WLC_DFS_PUNCT_CHNG_PRIM(w)	(EHT_ENAB(w->pub) && (w->pub->_punct_chng_prim))

#else /* !WL11BE */
#define WLC_EHT_SU_BFR_CAP_PHY(w)		FALSE
#define WLC_EHT_SU_MU_BFR_CAP_PHY(w)		FALSE
#define WLC_EHT_SU_BFE_CAP_PHY(w)		FALSE
#define WLC_EHT_SU_MU_BFE_CAP_PHY(w)		FALSE
#define WLC_DFS_PUNCT_ENAB_ISM(w)		FALSE
#define WLC_DFS_PUNCT_CHNG_PRIM(w)		FALSE
#endif /* WL11BE */

/* center channel of CLM SP straddle channels that can be punctured */
#define WLC_CLM_6G_SP_STRADDLE_CC_119		119
#define WLC_CLM_6G_SP_STRADDLE_CC_175		175
#define WLC_CLM_6G_SP_STRADDLE_CC_159		159
#define WLC_CLM_6G_SP_STRADDLE_CC_127		127

/* UNII6&7 straddle channel */
#define WLC_CLM_6G_SP_STRADDLE_CC_115		115
#define WLC_CLM_6G_SP_STRADDLE_CC_111		111
#define WLC_CLM_6G_SP_STRADDLE_CC_095		95
/* valid SP straddle ctl channels 117, 121 and 125 for CC 119 */
#define WLC_CLM_6G_SP_STRADDLE_CTL_117		117	/* PSC */

/* valid SP straddle ctl channels 129, 133, 137, 141, 145, 149, 153, 157 for CC 127 */
#define WLC_CLM_6G_SP_STRADDLE_CTL_129		129
#define WLC_CLM_6G_SP_STRADDLE_CTL_133		133	/* PSC */
#define WLC_CLM_6G_SP_STRADDLE_CTL_149		149	/* PSC */

/*
 * valid SP straddle ctl channels 129, 133, 137, 141, 145, 149, 153,
 * 157, 161, 165, 169 and 173 for CC 159
 * valid SP straddle ctl channels 161, 165, 169, and 173 for CC 175
 */
#define WLC_CLM_6G_SP_STRADDLE_CTL_165		165	/* PSC */
#define WLC_CLM_6G_SP_STRADDLE_CTL_173		173

/* Indicates the SCS TDS (Traffic Description Support) bit */
#define WLC_BSSCFG_SCS_TDS			BCM_BIT(0u)

/* events for CSA triggered static puncturing */
typedef enum {
	WLC_EHT_REASON_CSA_CMD = 0,
	WLC_EHT_REASON_CSA_POST_BEACON = 1,
	WLC_EHT_REASON_CSA_CNTDOWN_ZERO = 2
} wlc_eht_event_reason_t;

/* module attach/detach */
wlc_eht_info_t *wlc_eht_attach(wlc_info_t *wlc);
void wlc_eht_detach(wlc_eht_info_t *ehti);

int wlc_eht_init_defaults(wlc_eht_info_t *ehti);

int wlc_eht_ap_set_maccap(wlc_eht_info_t *ehti, wlc_bsscfg_t *cfg, uint8 bitmap, bool val);

void wlc_eht_update_scb_state(wlc_eht_info_t *ehti, int bandtype, scb_t *scb,
				bool remote_node_is_a_sta, eht_cap_ie_t *capie);
void wlc_eht_bcn_scb_upd(wlc_eht_info_t *ehti, int bandtype, struct scb *scb,
	eht_cap_ie_t *capie);
uint32 wlc_eht_get_peer_caps(wlc_eht_info_t *ehti, struct scb *scb);

void BCMWATCHDOG(wlc_eht_fill_link_entry)(wlc_eht_info_t *ehti, wlc_bsscfg_t *cfg, scb_t *scb,
	d11linkmem_entry_t* link_entry);

void wlc_eht_apply_pad_exp_override(wlc_eht_info_t *ehti, scb_t *scb,
	d11linkmem_entry_t *link_entry);

void wlc_eht_update_mcs_cap(wlc_eht_info_t *ehti);

wlc_eht_rateset_t * wlc_eht_get_rateset_filter(wlc_eht_info_t *ehti, uint bsscfg_idx);
void wlc_eht_set_rateset_filter(wlc_eht_info_t *ehti, wlc_eht_rateset_t *eht_rateset);
void wlc_eht_default_rateset(wlc_eht_info_t *ehti, wlc_rateset_t *rateset);
wlc_eht_rateset_t * wlc_eht_hw_rateset_get(wlc_eht_info_t *ehti);
wlc_eht_rateset_t * wlc_eht_get_scb_remote_rs(wlc_eht_info_t *ehti, scb_t *scb);

#ifdef WL_PER_VAP_CONFIG_RATESET
void wlc_eht_bss_update_cap(wlc_info_t *wlc, wlc_bsscfg_t *cfg);
void wlc_eht_set_bss_rateset_filter(wlc_eht_info_t *ehti, wlc_bsscfg_t * cfg,
	wlc_eht_rateset_t *eht_rateset);
#endif /* WL_PER_VAP_CONFIG_RATESET */
extern uint8 wlc_eht_get_bfe_ndp_recvstreams(wlc_eht_info_t *ehti);
extern uint8 wlc_eht_get_bfr_ndp_sts(wlc_eht_info_t *ehti, enum wl_bw_e bw);
extern uint8 wlc_eht_scb_get_bfr_nr(wlc_eht_info_t *ehti, scb_t *scb);
extern uint8 wlc_eht_get_bfe_phy_mu_feedback_ng16(wlc_eht_info_t *ehti);

/* dispatch events for EHT static puncturing */
extern void wlc_eht_send_event(wlc_info_t *wlc, wlc_eht_event_reason_t reason, chanspec_t chspec);

/* set deferred CSA static puncture bitmap */
extern void wlc_eht_set_pending_dissubchans_bmp(wlc_eht_info_t *ehti, uint16 part_bmp,
		chanspec_t chspec);
extern void wlc_eht_reset_pending_dissubchans_bmp(wlc_eht_info_t *ehti);

/* combine puncture bitmap of different puncture features */
extern uint16 wlc_eht_get_combined_punct_bmp(wlc_eht_info_t *ehti, uint16 punct_bmp,
	chanspec_t chspec, wl_punct_bmp_type punct_type, wl_punct_prio_type punct_prio);

#ifdef WL11BN
/* derive NPCA disabled subchannel bitmap for a detected OBSS interferer, for an npca_chanspec
 * at the same (full) bandwidth as the home chanspec
 */
bool wlc_eht_get_npca_punct_bmp_full_bw(wlc_info_t *wlc, enum wl_bw_e obss_bw, uint8 npca_pri_chan,
	uint16 *npca_punct_bmp);
/* derive NPCA disabled subchannel bitmap for an npca_chanspec at half the bandwidth of the home
 * chanspec, by masking the EHT static puncture bitmap to the NPCA secondary half
 */
bool wlc_eht_get_npca_punct_bmp_half_bw(wlc_info_t *wlc, chanspec_t npca_chanspec,
	uint16 *npca_punct_bmp);
/* validate and apply NPCA static puncture bitmap, regenerating ucode RU/MRU tables if changed */
int wlc_eht_set_npca_punct_bmp(wlc_info_t *wlc, chanspec_t npca_chspec, uint16 npca_punct_bmp);
/* retrieve current applied NPCA disabled subhchannel bitmap */
uint16 wlc_eht_get_npca_punct_bmp(wlc_info_t *wlc);
/* retrieve lower bandwidth applied NPCA disabled subchannel bitmap */
uint16 wlc_eht_get_npca_lower_bw_punct_bmp(wlc_info_t *wlc);
/* retrieve NPCA chanspec associated to the NPCA disabled subchannel bitmap */
chanspec_t wlc_eht_get_npca_chanspec(wlc_info_t *wlc);
#endif /* WL11BN */

#ifdef WL11BN
/* returns converted EHT puncture bitmap for DBE chanspec */
extern bool wlc_eht_get_dbe_punct_bmp(wlc_info_t *wlc, chanspec_t dbe_chspec,
	uint16 *dbe_punct_bmp);
/* validate and apply DBE static puncture bitmap, regenerating ucode RU/MRU tables if changed */
int wlc_eht_set_dbe_punct_bmp(wlc_info_t *wlc, chanspec_t dbe_chspec, uint16 dbe_punct_bmp);
/* reset DBE puncture administration on DBE deactivation */
void wlc_eht_reset_dbe_punct_bmp(wlc_info_t *wlc);
/* apply a DBE puncture bitmap change for the already-active DBE chspec */
int wlc_eht_update_dbe_dissubchan(wlc_info_t *wlc, chanspec_t eht_chspec, chanspec_t dbe_chspec,
	uint16 dbe_punct_bmp);
#endif /* WL11BN */

/* get static puncturing state info */
bool wlc_eht_get_pending_csa_triggered_punc_state(wlc_eht_info_t *ehti);
bool wlc_eht_get_valid_pending_csa_punc_state(wlc_eht_info_t *ehti);

/* get static puncture bitmap value */
uint16 wlc_eht_get_disabled_subchans_bmp(wlc_eht_info_t *ehti);
uint16 wlc_eht_get_lower_bw_dissubchans_bmp(wlc_eht_info_t *ehti);
chanspec_t wlc_eht_get_disabled_subchans_chspec(wlc_eht_info_t *ehti);
uint16 wlc_eht_get_pending_dissubchans_bmp(wlc_eht_info_t *ehti);

#ifdef WL11BN
/* get DBE puncture bitmap values */
uint16 wlc_eht_get_dbe_dissubchans_bmp(wlc_eht_info_t *ehti);
chanspec_t wlc_eht_get_dbe_dissubchans_chspec(wlc_eht_info_t *ehti);

/* set/get the pre-DBE home chanspec */
void wlc_eht_set_dbe_pre_home_chspec(wlc_eht_info_t *ehti, chanspec_t chspec);
chanspec_t wlc_eht_get_dbe_pre_home_chspec(wlc_eht_info_t *ehti);

uint16 wlc_eht_get_dbe_home_dissubchans_bmp(wlc_eht_info_t *ehti);
#endif /* WL11BN */

/* store feature puncture bitmap */
extern void wlc_store_part_punct_bmp(wlc_eht_info_t * ethi, uint16 punct_bmp, chanspec_t chspec,
	wl_punct_bmp_type type);

/* validate puncture bitmap against home chanspec and when valid, apply it */
int wlc_eht_process_dissubchan(wlc_info_t *wlc, uint16 punc_bmp);

/* reset disabled/punctured 20MHz subchannels bitmap; pass reg=true to reset regulatory bmps too */
void wlc_eht_reset_disabled_sub_channels(wlc_eht_info_t *ehti, bool reg, chanspec_t chspec);

/* STA centric, update STA punctured bmp after receiving Disabled Subchannel Bitmap from Root AP */
void wlc_eht_rootap_punct_upd(wlc_eht_info_t *ehti, uint16 bss_punc_bmp, chanspec_t target_chspec,
		wlc_bsscfg_t *cfg);

/* get maximum bandwidth not covering any punctured 20MHz subchannel */
chanspec_bw_t wlc_eht_max_pre_eht_bw_punct(wlc_info_t *wlc, chanspec_t chspec, uint16 punc_bmp);

/* validate static puncture bitmap for given chanspec */
bool wlc_eht_validate_punc_bmp(uint16 punc_bmp, chanspec_t chspec);

/* returns the Bandwidth Indication IE size including TLV header */
uint wlc_eht_bw_ind_ie_size(wlc_info_t *wlc, chanspec_t chspec);

void wlc_eht_upd_scb_rateset_mcs(wlc_eht_info_t *ehti, struct scb *scb, enum wl_bw_e link_bw);

extern void wlc_eht_apply_omi(wlc_info_t *wlc, scb_t *scb, enum wl_sta_omi_bw_e omi_bw,
	uint8 omi_rxnss);
/* Protected EHT action frame handler */
void wlc_frameaction_ehtp(wlc_eht_info_t *ehti, uint action_id, scb_t *scb,
	wlc_d11rxhdr_t *wrxh, struct dot11_management_header *hdr, uint8 *body, uint body_len);

extern eht_op_info_chan_width_t wlc_eht_channel_bw_to_eht_op_info_chan_width(chanspec_t chspec);

extern uint8 wlc_eht_scb_get_epcs_token(wlc_eht_info_t *ehti, scb_t *scb);

extern int wlc_eht_update_scb_epcs_active(wlc_eht_info_t *ehti, scb_t *scb, bool set);
#if defined(BCMDBG) || defined(TESTBED_AP_11BE)
extern int8 wlc_eht_ext_nltf_mode(wlc_eht_info_t *ehti);
#endif
#ifdef STA
chanspec_t wlc_eht_chanspec(wlc_eht_info_t *ehti, eht_op_ie_t *op_ie, chanspec_t chspec);
#endif /* STA */

#ifdef WL11BE
extern void wlc_eht_phy_validate_subband_rssi_bmap(void *wi, uint16 punct_subrssi);
extern uint16 wlc_eht_get_part_punct_bmp(wlc_eht_info_t *ehti, wl_punct_bmp_type type);
extern chanspec_t wlc_eht_get_part_punct_chanspec(wlc_eht_info_t *ehti, wl_punct_bmp_type type);
#endif /* WL11BE */
extern int wlc_eht_combine_convert_validate_punct_bmp(wlc_info_t *wlc, uint16 inbmp,
	chanspec_t chanspec, wl_punct_bmp_type type, uint16 *comb_punct_bmp);
extern void wlc_eht_punct_send_event(wlc_info_t *wlc, chanspec_t chspec, uint16 type_punct_bmp,
	wl_punct_bmp_type punct_type, uint16 comb_punct_bmp, bool recommended);

#ifdef TESTBED_AP_11BE_R2
extern void wlc_eht_set_rtwt_cap(wlc_eht_info_t *ehti);
#endif /* TESTBED_AP_11BE_R2 */

#endif /* _wlc_eht_h_ */
