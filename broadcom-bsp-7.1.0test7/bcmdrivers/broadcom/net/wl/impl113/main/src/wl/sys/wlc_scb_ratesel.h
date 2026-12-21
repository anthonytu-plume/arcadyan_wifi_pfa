/*
 * Wrapper to scb rate selection algorithm of Broadcom
 * algorithm of Broadcom 802.11b DCF-only Networking Adapter.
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
 *
 * $Id: wlc_scb_ratesel.h 880496 2026-10-13 14:32:51Z $
 */

#ifndef	_WLC_SCB_RATESEL_H_
#define	_WLC_SCB_RATESEL_H_

#include <wlc_rate_sel.h>

extern wlc_ratesel_info_t *wlc_scb_ratesel_attach(wlc_info_t *wlc);
extern void wlc_scb_ratesel_detach(wlc_ratesel_info_t *wrsi);

#if defined(BCMDBG)
extern int wlc_scb_ratesel_scbdump(wlc_ratesel_info_t *wrsi, struct scb *scb, struct bcmstrbuf *b);
extern int wlc_scb_ratesel_get_fixrate(wlc_ratesel_info_t *wrsi, struct scb *scb,
	struct bcmstrbuf *b);
extern int wlc_scb_ratesel_set_fixrate(wlc_ratesel_info_t *wrsi, wlc_txc_info_t *txc,
	struct scb *scb, uint8 val);
#endif

/* get primary rate */
extern ratespec_t wlc_scb_ratesel_get_primary(wlc_info_t *wlc, struct scb *scb);

/* Cleanup raw ratespec from rate module */
extern ratespec_t wlc_scb_ratesel_rspec_cleanup(wlc_info_t *wlc, struct scb *scb,
	wlcband_t *scbband, ratespec_t rspec, bool rspec_overide);

/* select transmit rate given per-scb state */
extern bool wlc_scb_ratesel_gettxrate(wlc_ratesel_info_t *wrsi, scb_t *scb,
	ratesel_txparams_t *cur_rate);
extern ratespec_t wlc_scb_ratesel_get_opstats(wlc_ratesel_info_t *wrsi,
	struct scb *scb, uint16 flags);

/* update per-scb state upon received tx status */
extern void wlc_scb_ratesel_upd_txstatus_normalack(wlc_ratesel_info_t *wrsi, struct scb *scb,
	wlc_txs_t *txs, wlc_txs_rtc_t *rtc, uint16 sfbl, uint16 lfbl, uint8 mcs,
	bool sgi, uint8 ac);

/* change the throughput-based algo parameters upon ACI mitigation state change */
extern void wlc_scb_ratesel_aci_change(wlc_ratesel_info_t *wrsi, bool aci_state);

extern void wlc_scb_ratesel_upd_txs_ampdu(wlc_ratesel_info_t *wrsi, struct scb *scb,
	ratesel_txs_t *rs_txs, wlc_txs_t *txs, wlc_txs_rtc_t *rtc);

#if defined(WL_MU_TX)
extern void wlc_scb_ratesel_init_rcb_itxs(wlc_ratesel_info_t *wrsi, struct scb *scb, uint8 ac);
extern void wlc_scb_ratesel_upd_itxs(wlc_ratesel_info_t *wrsi, struct scb *scb,
	ratesel_txs_t *rs_txs, wlc_txs_t *txs, wlc_txs_rtc_t *rtc);
extern void wlc_scb_ratesel_upd_txs_trig(wlc_ratesel_info_t *wrsi, struct scb *scb,
	ratesel_tgtxs_t *tgtxs, wlc_txs_rtc_t *rtc);
extern ratespec_t wlc_scb_ratesel_get_ulrt_rspec(wlc_ratesel_info_t *wrsi,
	struct scb *scb, uint8 rtidx);
extern ratespec_t wlc_scb_ratesel_get_ulmimo_rspec(wlc_ratesel_info_t *wrsi,
	struct scb *scb, uint8 rtidx);
extern uint8 wlc_scb_ratesel_get_ulrt_trssi(wlc_ratesel_info_t *wrsi, struct scb *scb);
extern bool wlc_scb_ratesel_is_start_sp(wlc_ratesel_info_t *wrsi, struct scb *scb);
extern uint32 wlc_scb_ratesel_get_muboost(wlc_ratesel_info_t *wrsi, struct scb *scb,
	uint8* num_users);

#if defined(WL_ULRT_DRVR)
extern uint16 wlc_scb_ratesel_get_ulrt_txr(wlc_ratesel_info_t *wrsi, struct scb *scb, uint8 rtidx);
extern uint8 wlc_scb_ratesel_get_ulrt_ruma(wlc_ratesel_info_t *wrsi, struct scb *scb,
	bool adapt_ru);
extern void wlc_scb_ratesel_ulrt_mmu_upd(wlc_ratesel_info_t *wrsi, uint16 usr_idx,
	d11txsts_t *d11txsts);
extern void wlc_scb_ratesel_ulrt_mmu_chk_active(wlc_ratesel_info_t *wrsi);
#if defined(BCMDBG)
extern void wlc_scb_ratesel_ulrt_dump_clr(wlc_ratesel_info_t *wrsi, struct scb *scb);
#else
#define wlc_scb_ratesel_ulrt_dump_clr(a, b)     do {} while (0)
#endif
#endif /* WL_ULRT_DRVR */
#endif /* defined(WL_MU_TX) */

/* update rate_sel */
extern void wlc_scb_ratesel_probe_ready(wlc_ratesel_info_t *wrsi, struct scb *scb);

/* get the fallback rate of the specified mcs rate */
extern bool wlc_scb_ratesel_minrate(wlc_ratesel_info_t *wrsi, struct scb *scb, wlc_txs_t *txs,
	wlc_txs_rtc_t *rtc);

extern void wlc_scb_ratesel_init(wlc_info_t *wlc, struct scb *scb);
extern void wlc_scb_ratesel_init_sync_bw(wlc_info_t *wlc, struct scb *scb, enum wl_bw_e old_bw);
extern void wlc_scb_ratesel_init_all(struct wlc_info *wlc);
extern void wlc_scb_ratesel_init_bss(wlc_info_t *wlc, wlc_bsscfg_t *cfg);
extern void wlc_scb_ratesel_rfbr(wlc_ratesel_info_t *wrsi, struct scb *scb);
extern void wlc_scb_ratesel_rfbr_bss(wlc_info_t *wlc, wlc_bsscfg_t *cfg);
extern void wlc_scb_ratesel_clr_cache(wlc_ratesel_info_t *wrsi, wlc_bsscfg_t *bsscfg, scb_t *scb,
	bool force);

/* Update CLM enabled rates bitmap if condition has changed (e.g. OLPC kicked in) */
extern void wlc_scb_ratesel_ppr_upd(wlc_info_t *wlc);

#define WLC_RATE_FRAG_G_PROTECT		WLC_RATE_11M	/* for fragments in g mode protection */
#define WLC_RATE_FRAG_N_PROTECT		WLC_RATE_24M	/* for fragments in n mode protection */

extern void wlc_scb_ratesel_get_ratecap(wlc_ratesel_info_t * wrsi, struct scb *scb, uint8 *sgi,
	uint16 mcs_bitmap[]);
extern enum wl_bw_e wlc_scb_ratesel_get_link_bw(wlc_info_t *wlc, struct scb *scb);
extern uint8 wlc_scb_ratesel_get_link_nss(wlc_info_t *wlc, struct scb *scb);

extern enum wl_bw_e wlc_scb_ratesel_get_ulmu_link_bw(wlc_info_t *wlc, struct scb *scb);

extern ratespec_t wlc_scb_ratesel_getcurspec(wlc_ratesel_info_t *wrsi, struct scb *scb);

#ifdef WL_MLO
extern int wlc_scb_ratesel_get_primary_mlo(wlc_info_t *wlc, struct scb *scb,
	int mlo_link_id, ratespec_t* rspec);
extern int wlc_scb_ratesel_set_primary_mlo(wlc_info_t *wlc, struct scb *scb,
	int mlo_link_id, ratespec_t rspec);
#endif

#endif	/* _WLC_SCB_RATESEL_H_ */
