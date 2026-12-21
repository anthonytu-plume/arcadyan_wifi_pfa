/*
 * Common (OS-independent) portion of
 * Broadcom 802.11 Networking Device Driver
 *
 * Beamforming support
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
 * $Id: wlc_txbf.h 879349 2026-09-21 08:19:32Z $
 */

#ifndef _wlc_txbf_h_
#define _wlc_txbf_h_

#include <wlc_txcfg.h>

#define HT_CAP_TXBF_CAP_C_BFR_ANT_DEF_VAL	2
#define TXBF_N_DFT_BFE_CAP (HT_CAP_TXBF_CAP_NDP_RX | \
	(HT_CAP_TXBF_FB_TYPE_IMMEDIATE << HT_CAP_TXBF_CAP_EXPLICIT_C_FB_SHIFT) | \
	(HT_CAP_TXBF_CAP_C_BFR_ANT_DEF_VAL << HT_CAP_TXBF_CAP_C_BFR_ANT_SHIFT) | \
	(2 << HT_CAP_TXBF_CAP_CHAN_ESTIM_SHIFT))

#define TXBF_N_BFE_CAP_MASK	(HT_CAP_TXBF_CAP_NDP_RX | \
		HT_CAP_TXBF_CAP_EXPLICIT_C_FB_MASK)

#define TXBF_N_DFT_BFR_CAP	(HT_CAP_TXBF_CAP_NDP_TX | HT_CAP_TXBF_CAP_EXPLICIT_C_STEERING)

#define TXBF_N_SUPPORTED_BFR(txbf_cap) (((txbf_cap) & \
		(TXBF_N_DFT_BFR_CAP)) == (TXBF_N_DFT_BFR_CAP))
#define TXBF_N_SUPPORTED_BFE(txbf_cap) (((txbf_cap) & (TXBF_N_BFE_CAP_MASK)) == \
		(HT_CAP_TXBF_CAP_NDP_RX | \
		(HT_CAP_TXBF_FB_TYPE_IMMEDIATE << HT_CAP_TXBF_CAP_EXPLICIT_C_FB_SHIFT)))

#define BF_SHM_IDX_INV 0xFF
#ifdef WL_BEAMFORMING
extern bool wlc_txbf_mutx_enabled(wlc_txbf_info_t *txbf, enum dlmmu_subtype_e tx_type);
extern bool wlc_txbf_murx_capable(wlc_txbf_info_t *txbf);
#else
#define wlc_txbf_mutx_enabled(x) FALSE
#define wlc_txbf_murx_capable(x) FALSE
#endif /* WL_BEAMFORMING */

/* beamformer capabilities */
#define TXBF_HT_VHT_SU_BFR_CAP	0x01 /* HT or VHT SU-MIMO capable beamformer */
#define TXBF_VHT_MU_BFR_CAP	0x02
#define TXBF_HE_SU_BFR_CAP	0x04
#define TXBF_HE_MU_BFR_CAP	0x08
#define TXBF_HE_CQI_BFR_CAP	0x10
#define TXBF_EHT_SU_BFR_CAP	0x20
#define TXBF_EHT_MU_BFR_CAP	0x40
#define TXBF_EHT_CQI_BFR_CAP	0x80

#define TXBF_VHT_SU_MU_BFR_CAP	(TXBF_HT_VHT_SU_BFR_CAP | TXBF_VHT_MU_BFR_CAP) /* 0x03 */
#define TXBF_HE_SU_MU_BFR_CAP	(TXBF_HE_SU_BFR_CAP | TXBF_HE_MU_BFR_CAP) /* 0x0c */
#define TXBF_EHT_SU_MU_BFR_CAP	(TXBF_EHT_SU_BFR_CAP | TXBF_EHT_MU_BFR_CAP)

/* beamformee capabilities */
#define TXBF_HT_VHT_SU_BFE_CAP		0x0001 /* HT or VHT SU-MIMO capable beamformee */
#define TXBF_VHT_MU_BFE_CAP		0x0002
#define TXBF_HE_SU_BFE_CAP		0x0004
#define TXBF_HE_MU_BFE_CAP		0x0008 /* In HE, MUBFE=1 if SUBFE=1 */
#define TXBF_HE_CQI_BFE_CAP		0x0010
#define TXBF_EHT_SU_BFE_CAP		0x0020
#define TXBF_EHT_MU_BFE_CAP		0x0040
#define TXBF_SU_BFE_SMTH_OVRD_DIS	0x0080
#define TXBF_EHT_CQI_BFE_CAP		0x0100

#define TXBF_VHT_SU_MU_BFE_CAP	(TXBF_HT_VHT_SU_BFE_CAP | TXBF_VHT_MU_BFE_CAP) /* 0x0003 */
#define TXBF_HE_SU_MU_BFE_CAP	(TXBF_HE_SU_BFE_CAP | TXBF_HE_MU_BFE_CAP) /* 0x000c */
#define TXBF_EHT_SU_MU_BFE_CAP	(TXBF_EHT_SU_BFE_CAP | TXBF_EHT_MU_BFE_CAP)

#define TXBF_MU_SOUND_PERIOD_DFT		50	/* VHT MUMIMO 50ms */
#define TXBF_HE_DLOFDMA_SOUND_PERIOD_DFT	100	/* HE DL OFDMA 100ms */

#define TXBF_OFF	0 /* Disable txbf for all rates */
#define TXBF_AUTO	1 /* Enable transmit frames with TXBF considering
			   * regulatory per rate
			   */
#define TXBF_ON		2 /* Force txbf for all rates */
#define BFEN_IMPBF	2 /* return value of wlc_txbf_sel, if implicit txbf is enabled for rate */

#define BF_SOUND_PERIOD_DISABLED 0xffff

enum txbf_cap_type_e {
	TXBF_CAP_TYPE_HT  = 0,
	TXBF_CAP_TYPE_VHT = 1,
	TXBF_CAP_TYPE_HE  = 2,
	TXBF_CAP_TYPE_EHT = 3,
	TXBF_CAP_TYPE_UHR = 6
};

#define MUMAX_NSTS_ALLOWED	2

extern wlc_txbf_info_t *wlc_txbf_attach(wlc_info_t *wlc);
extern void wlc_txbf_detach(wlc_txbf_info_t *txbf);
extern void wlc_txbf_txchain_upd(wlc_txbf_info_t *txbf);
extern void wlc_txbf_rxchain_upd(wlc_txbf_info_t *txbf);
extern uint8 wlc_txbf_sel(wlc_txbf_info_t *txbf, ratespec_t rspec, scb_t *scb, uint8 * shm_index,
	bw_txpwr_t* txpwrs);
extern bool wlc_txbf_bfen(wlc_txbf_info_t *txbf, scb_t *scb, ratespec_t rspec,
	bw_txpwr_t* txpwrs, bool is_imp);
extern void wlc_txbf_fix_rspec_plcp(wlc_txbf_info_t *txbf, ratespec_t *prspec, uint8 *plcp,
wl_tx_chains_t txbf_chains);
extern void wlc_txbf_applied2ovr_upd(wlc_txbf_info_t *txbf, bool bfen);
extern void wlc_txbf_vht_upd_bfr_bfe_cap(wlc_txbf_info_t *txbf, wlc_bsscfg_t *cfg, uint32 *cap);
extern void wlc_txbf_ht_upd_bfr_bfe_cap(wlc_txbf_info_t *txbf, wlc_bsscfg_t *cfg, uint32 *cap);
/* TODO:WL11BE:TXBF: add wlc_txbf_eht_upd_bfr_bfe_cap ? */
extern void wlc_txbf_upd(wlc_txbf_info_t *txbf);
extern void wlc_txbf_impbf_upd(wlc_txbf_info_t *txbf);
extern bool wlc_txbf_get_applied2ovr(wlc_txbf_info_t *txbf);
extern void wlc_txbf_imp_txstatus(wlc_txbf_info_t *txbf, scb_t *scb, wlc_txs_rtc_t *rtc);
extern void wlc_txbf_txstatus_upd(wlc_txbf_info_t *txbf, scb_t *scb,
	wlc_txs_t *txs, wlc_txs_rtc_t *rtc, ratespec_t rspec);
extern uint8 wlc_txbf_get_bfe_sts_cap(wlc_txbf_info_t *txbf, scb_t *scb);
extern void wlc_txbf_incr_notxbf_rsn(wlc_txbf_info_t *txbf, uint rsn_code, bool is_intr);
#if defined(WLTEST) || defined(WLPKTENG)
extern int8 wlc_txbf_get_mu_txvidx(wlc_info_t *wlc, scb_t *scb);
#endif
#if defined(WL_SMAC)
extern uint8 wlc_txbf_get_mubfi_idx(wlc_txbf_info_t *txbf, scb_t *scb);
#else
#define wlc_txbf_get_mubfi_idx(a, b) ({BCM_REFERENCE(a); (BF_SHM_IDX_INV);})
#endif
#ifdef WL_MU_TX
#if defined(WL_SMAC)
extern bool wlc_txbf_is_mu_bfe(wlc_txbf_info_t *txbf, scb_t *scb);
extern bool wlc_txbf_scb_nsts_check(wlc_txbf_info_t *txbf, scb_t *scb);
#else
#define wlc_txbf_is_mu_bfe(a, b) FALSE
#define wlc_txbf_scb_nsts_check(a, b) FALSE
#endif
#endif /* WL_MU_TX */
extern void wlc_txbf_scb_state_upd(wlc_txbf_info_t *txbf, scb_t *scb,
	uint8* cap_ptr, uint cap_len, enum txbf_cap_type_e cap_tp);
extern void BCMWATCHDOG(wlc_txbf_fill_link_entry)(wlc_txbf_info_t *txbf, wlc_bsscfg_t *cfg,
	scb_t *scb, d11linkmem_entry_t *link_entry);
extern uint8 wlc_txbf_get_txbf_tx(wlc_txbf_info_t *txbf);
#ifdef WL_HC_SOUNDING
extern uint16 wlc_txbf_get_imp_used_tot(wlc_txbf_info_t *txbf);
extern uint16 wlc_txbf_get_imp_low_tot(wlc_txbf_info_t *txbf);
#endif
extern void wlc_txbf_link_entry_dump(wlc_info_t* wlc, d11linkmem_entry_t *link_entry,
	struct bcmstrbuf *b);
extern void wlc_forcesteer(wlc_info_t *wlc, uint8 enable);
extern uint16 wlc_txbf_get_sounding_period(wlc_txbf_info_t *txbf);
extern uint16 wlc_txbf_get_mu_sounding_period(wlc_txbf_info_t *txbf);
extern uint8 wlc_txbf_get_bfr_cap(wlc_txbf_info_t *txbf);
extern uint16 wlc_txbf_get_bfe_cap(wlc_txbf_info_t *txbf, wlc_bsscfg_t *cfg);
extern uint8 wlc_txbf_get_wlc_bfe_cap(wlc_txbf_info_t *txbf);
extern void wlc_txbf_mucap_update(wlc_txbf_info_t *txbf, scb_t *scb);
extern void wlc_txbf_mucap_update_ext(wlc_txbf_info_t *txbf, scb_t *scb);
extern void wlc_txbf_scb_txtype_upd(wlc_info_t *wlc, scb_t *scb, uint16 *);
#if defined(BCMDBG)
extern int wlc_txbf_lmem_check(wlc_txbf_info_t *txbf, scb_t *scb, uint8 mu_type);
#else
#define wlc_txbf_lmem_check(a, b, c) (BCME_OK)
#endif
extern bool wlc_disable_bfe_for_smth(wlc_txbf_info_t *txbf, wlc_bsscfg_t *cfg, bool ishe);
extern void wlc_txbf_bfecap_init(wlc_txbf_info_t *txbf, wlc_bsscfg_t *cfg);
extern void wlc_txbf_txv_avgsnr(wlc_info_t *wlc, scb_t *scb, int16 *snrinfo);
extern void wlc_txbf_program_sounding_link_entry(wlc_info_t *wlc, d11linkmem_entry_t *link_entry);
#endif /* _wlc_txbf_h_ */
