/*
 * Common OS-independent driver header file for rate selection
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
 * $Id: wlc_rate_sel.h 879349 2026-09-21 08:19:32Z $
 */

#ifndef	_WLC_RATE_SEL_H_
#define	_WLC_RATE_SEL_H_

/* constants for alert mode */
#define RATESEL_ALERT_IDLE	1	/* watch out for idle time only */
#define RATESEL_ALERT_RSSI	2	/* watch out for rssi change only */
#define RATESEL_ALERT_PRI	4	/* adjust primary rate: only if alert_rssi is ON */
#define RATESEL_ALERT_ALL	0x7

#define PSR_UNINIT		0xFFFFFFFF	/* Mark the PSR value as uninitialized */

/* flags used to get stats */
#define RTSTAT_GET_TYPE_MASK	0x3 /* = 1/2: get su/mu */
#define RTSTAT_GET_TYPE_SU	0x1
#define RTSTAT_GET_TYPE_MU	0x2

enum {
	RTSTAT_TYPE_INIT = 0,  /* just init, hasn't got any txs */
	RTSTAT_TYPE_SU   = 1,  /* last txs is for su */
	RTSTAT_TYPE_MU   = 2,  /* last txs is mu: any-mu starts from here */
};
#define RTSTAT_TYPE_VHTMU	(RTSTAT_TYPE_MU + TX_STATUS_MUTP_VHTMU)
#define RTSTAT_TYPE_HEMM	(RTSTAT_TYPE_MU + TX_STATUS_MUTP_HEMM)
#define RTSTAT_TYPE_HEOM	(RTSTAT_TYPE_MU + TX_STATUS_MUTP_HEOM)
#define RTSTAT_TYPE_HEMOM	(RTSTAT_TYPE_MU + TX_STATUS_MUTP_HEMOM)

typedef void rssi_ctx_t;
typedef struct rcb rcb_t;
typedef struct rcb_itxs rcb_itxs_t;

/* D11 rev >= 40 supports 4 txrates, earlier revs support 2 */
#define RATESEL_TXRATES_MAX	4

/* entries for MCS Fall Back Rates */
#define RATESEL_MFBR_NUM	4

typedef struct ratesel_txparams {
	uint8 num; /* effective # of rates */
	ratespec_t rspec[RATESEL_TXRATES_MAX];
	bool request_ndpa;
} ratesel_txparams_t;

typedef struct ratesel_txs {
	ratespec_t txrspec[RATESEL_MFBR_NUM];
	uint16 tx_cnt[RATESEL_MFBR_NUM];
	uint16 txsucc_cnt[RATESEL_MFBR_NUM];
	uint16 txrts_cnt;
	uint16 rxcts_cnt;
	uint16 ncons;
	uint16 nlost;
	uint16 rate_flags;
	uint8 ac;
} ratesel_txs_t;

/* for trigger txstatus */
typedef struct ratesel_tgtxs {
	ratespec_t txrspec;
	uint8 rtidx;
	uint8 txcnt;
	uint8 ruidx;
	uint16 gdelim;
	uint16 gfcs;
	uint8 epoch;
	bool issp_sts;
	bool mcsovrd;
} ratesel_tgtxs_t;

typedef struct ratesel_init {
	uint		rcb_sz;
	struct scb	*scb;		/* pointer to scb */
	wlc_rateset_t	*rateset;	/* pointer to rates */
	enum wl_bw_e	bw;		/* bandwidth */
	int8		sgi_tx;		/* SGI flags */
	uint8		ldpc_tx;	/* flag indicate if ldpc is on */
	uint8		vht_ratemask;	/* permission bitmap for rates */
	uint32		max_rate;	/* maximum rate rate */
	uint32		min_rate;	/* minimum rate */
	chanspec_t	chspec;		/* channel spec */
	bool		bw_auto_dl;	/* if use dl bw_auto policy */
	bool		bw_auto_ul;	/* if use ul bw_auto policy */
	bool		rate_init;	/* cache of rate_init */
	uint8		ulepoch;	/* cache of ul epoch */
	uint8		ulrateid;	/* cache of ul rateid */
	uint32		*curspec;	/* pointer to SCB cubby's array of cached ratespecs */
} ratesel_init_t;

#define HT_LDPC		(1<<0)
#define VHT_LDPC	(1<<1)
#define HE_LDPC		(1<<2)

typedef struct {
	ratesel_info_t  *rsi;
	struct scb      *scb;
} rcb_context_t;

#define RCB_CTX(rsi, scb) ((rcb_context_t) { (rsi), (scb) })

/* Ratesel accessors */
#define SCB_RCB(scb)		SCB_CD(scb)->rcb
#define SCB_RCB_ITXS(scb)	SCB_CD(scb)->rcb_itxs
#define SCB_RCB_CURSPEC(scb)	SCB_CD(scb)->rcb_curspec
#define SCB_RCB_LINK_BW(scb)	SCB_CD(scb)->link_bw
#define SCB_AAP_RSPEC(scb, idx)	(SCB_CD(scb)->aap_rpsec[idx])

extern ratesel_info_t *wlc_ratesel_attach(wlc_info_t *wlc);
extern void wlc_ratesel_detach(ratesel_info_t *rsi);

#if defined(BCMDBG)
extern int wlc_ratesel_scbdump(rcb_context_t *rcbc, struct bcmstrbuf *b);
extern int wlc_ratesel_get_fixrate(struct scb *scb, struct bcmstrbuf *b);
extern int wlc_ratesel_set_fixrate(rcb_context_t *rcbc, wlc_txc_info_t *txc, uint8 val);
#endif
extern void wlc_ratesel_dump_rateset(rcb_context_t *rcbc, struct bcmstrbuf *b);
extern bool wlc_ratesel_set_alert(ratesel_info_t *rsi, uint8 mode);

#if defined(WL_ULRT_DRVR)
/* Update UL MMU group driver rate selection for a trigger response from usr_idx (the
 * responding scb's UL scheduling index, i.e. wlc_ulmu.c's schpos). Group/position, mcs, and
 * the up/down decision are all resolved internally from d11txsts. Callers holding only wlc
 * go through wlc_scb_ratesel_ulrt_mmu_upd().
 */
extern void wlc_ratesel_ulrt_mmu_upd(ratesel_info_t *rsi, uint16 usr_idx, d11txsts_t *d11txsts);

/* Periodic age-out of UL MMU rate-selection table entries; see wlc_ulmu.c's watchdog.
 * Callers holding only wlc go through wlc_scb_ratesel_ulrt_mmu_chk_active().
 */
extern void wlc_ratesel_ulrt_mmu_chk_active(ratesel_info_t *rsi);
#endif /* WL_ULRT_DRVR */

/* initialize per-scb state utilized by rate selection */
extern void wlc_ratesel_init(ratesel_info_t *rsi, ratesel_init_t * ratesel_init);
extern void wlc_ratesel_init_params_sync(rcb_context_t *rcbc, ratesel_init_t *init);
#if defined(WL_MU_TX)
extern void wlc_ratesel_init_rcb_itxs(rcb_itxs_t *rcb_itxs);
#endif /* defined(WL_MU_TX) */

#if defined(WL_RATESEL_SHLADDER)
extern void wlc_ratesel_ladder_deregister_dlul(rcb_context_t *rcbc);
extern void wlc_ratesel_scb_ladder_dump(rcb_context_t *rcbc, struct bcmstrbuf *b);
extern void wlc_ratesel_ladder_dump(ratesel_info_t *rsi, struct bcmstrbuf *b);
#endif /* WL_RATESEL_SHLADDER */

extern void wlc_ratesel_rfbr(rcb_context_t *rcbc);

/* update per-scb state upon received tx status */
extern void wlc_ratesel_upd_txstatus_normalack(rcb_context_t *rcbc,
	wlc_txs_t *txs, wlc_txs_rtc_t *rtc, uint16 sfbl, uint16 lfbl, uint8 tx_mcs,
	bool sgi, rcb_itxs_t *rcb_itxs);

/* change the throughput-based algo parameters upon ACI mitigation state change */
extern void wlc_ratesel_aci_change(ratesel_info_t *rsi, bool aci_state);

/* adjust alpha and alpha0 when receiving a txs that indicates NPCA or DBW */
extern void wlc_ratesel_adjust_alpha_npca_dbw(ratesel_info_t *rsi, const wlc_txs_rtc_t *rtc,
	uint8 *alpha0, uint8 *alpha);

extern void wlc_ratesel_upd_txs_ampdu(rcb_context_t *rcbc, rcb_itxs_t *rcb_itxs,
	ratesel_txs_t *rs_txs, wlc_txs_t *txs, wlc_txs_rtc_t *rtc);

#if defined(WL_MU_TX)
extern void wlc_ratesel_upd_itxs(rcb_context_t *rcbc, rcb_itxs_t *rcb_itxs,
	ratesel_txs_t *rs_txs, wlc_txs_t *txs, wlc_txs_rtc_t *rtc);
extern uint32 wlc_ratesel_get_muboost(rcb_t *state, uint8* num_users);
#if defined(WL11AX)
extern void wlc_ratesel_upd_txs_trig(rcb_context_t *rcbc, ratesel_tgtxs_t *tgtxs,
	wlc_txs_rtc_t *rtc);
extern ratespec_t wlc_ratesel_get_ulrt_rspec(rcb_context_t *rcbc, uint8 rtidx);
extern ratespec_t wlc_ratesel_get_ulmimo_rspec(rcb_context_t *rcbc, uint8 rtidx);
extern uint8 wlc_ratesel_get_ulrt_trssi(rcb_t *state);
extern bool wlc_ratesel_is_start_sp(rcb_context_t *rcbc);
#if defined(WL_ULRT_DRVR)
extern ratespec_t wlc_ratesel_get_ulrt_txr(rcb_t *state, uint8 rtidx);
extern uint8 wlc_ratesel_get_ulrt_ruma(rcb_t *state, bool adapt_ru);
#if defined(BCMDBG)
extern void wlc_ratesel_ulrt_dump_clr(rcb_context_t *rcbc);
#endif
#endif /* WL_ULRT_DRVR */
#endif /* defined(WL11AX) */
#endif /* defined(WL_MU_TX) */

/* update rate_sel */
extern void wlc_ratesel_probe_ready(rcb_context_t *rcbc);

ratespec_t wlc_ratesel_getcurspec(struct scb *scb);

/* select transmit rate given per-scb state */
extern bool wlc_ratesel_gettxrate(rcb_context_t *rcbc, ratesel_txparams_t *cur_rate);
extern ratespec_t wlc_ratesel_get_opstats(rcb_context_t *rcbc, uint16 flags);

extern bool wlc_ratesel_minrate(rcb_context_t *rcbc, wlc_txs_t *txs, wlc_txs_rtc_t *rtc);

extern void wlc_ratesel_rcb_sz(uint16 *rcb_sz, uint16 *rcb_itxs_sz);

/* rssi context function pointers */
typedef void (*disable_rssi_t)(rssi_ctx_t *ctx);
typedef int8 (*get_rssi_t)(rssi_ctx_t *);
typedef void (*enable_rssi_t)(rssi_ctx_t *ctx);
extern void wlc_ratesel_rssi_attach(ratesel_info_t *rsi, enable_rssi_t en_fn,
	disable_rssi_t dis_fn, get_rssi_t get_fn);

#ifdef BCMDBG
extern void wlc_ratesel_dump_rcb(struct scb *scb, struct bcmstrbuf *b);
#endif

#define RATESEL_MSG_INFO_VAL	0x01 /* concise rate change msg in addition to WL_RATE */
#define RATESEL_MSG_MORE_VAL	0x02 /* verbose rate change msg */
#define RATESEL_MSG_SP0_VAL	0x04 /* concise spatial/tx_antenna probing msg */
#define RATESEL_MSG_SP1_VAL	0x08 /* verbose spatial/tx_antenna probing msg */
#define RATESEL_MSG_RXA0_VAL	0x10 /* concise rx atenna msg */
#define RATESEL_MSG_RXA1_VAL	0x20 /* verbose rx atenna msg */
#define RATESEL_MSG_SGI0_VAL	0x40 /* concise sgi probe msg */
#define RATESEL_MSG_SGI1_VAL	0x80 /* verbose sgi probe msg */
#define RATESEL_MSG_TXS_VAL	0x100 /* verbose txs msg */
#define RATESEL_MSG_CHG_VAL	0x200 /* verbose rate_chg msg */
#define RATESEL_MSG_RMEM_VAL	0x400 /* concise ratemem msg */
#define RATESEL_MSG_RMEM1_VAL	0x800 /* verbose ratemem msg */
#define RATESEL_MSG_ULRX_VAL	0x1000 /* ulrt msg */
#define RATESEL_MSG_RTSTAT_VAL   0x8000

extern void wlc_ratesel_clr_cache(rcb_context_t *rcbc, bool force);
extern void wlc_ratesel_filter_minrateset(wlc_rateset_t *rateset, wlc_rateset_t *new_rateset,
	bool is40bw, uint8 min_rate);
extern uint8 wlc_ratesel_get_link_nss(rcb_t *state);
extern void wlc_ratesel_get_ratecap(rcb_context_t *rcbc, uint8 *sgi, uint16 mcs_bitmap[]);

/*
 * First nibble to rate;
 * Second nibble to spatial/extended spatial probing;
 * Third to rx antenna.
 */
extern uint16 ratesel_msglevel;
#define RL_INFO(args)	do {if (WL_RATE_ON() && (ratesel_msglevel & RATESEL_MSG_INFO_VAL)) \
				WL_PRINT(args);} while (0)
#define RL_MORE(args)	do {if (WL_RATE_ON() && (ratesel_msglevel & RATESEL_MSG_MORE_VAL)) \
				WL_PRINT(args);} while (0)
#define RL_SP0(args)	do {if (WL_RATE_ON() && (ratesel_msglevel & RATESEL_MSG_SP0_VAL)) \
				WL_PRINT(args);} while (0)
#define RL_SP1(args)	do {if (WL_RATE_ON() && (ratesel_msglevel & RATESEL_MSG_SP1_VAL)) \
				WL_PRINT(args);} while (0)
#define RL_RXA0(args)	do {if (WL_RATE_ON() && (ratesel_msglevel & RATESEL_MSG_RXA0_VAL)) \
				WL_PRINT(args);} while (0)
#define RL_RXA1(args)	do {if (WL_RATE_ON() && (ratesel_msglevel & RATESEL_MSG_RXA1_VAL)) \
				WL_PRINT(args);} while (0)
#define RL_SGI0(args)	do {if (WL_RATE_ON() && (ratesel_msglevel & RATESEL_MSG_SGI0_VAL)) \
				WL_ERROR(args);} while (0)
#define RL_SGI1(args)	do {if (WL_RATE_ON() && (ratesel_msglevel & RATESEL_MSG_SGI1_VAL)) \
				WL_PRINT(args);} while (0)
#define RL_CHG(args)	do {if (WL_RATE_ON() && (ratesel_msglevel & RATESEL_MSG_CHG_VAL)) \
				WL_PRINT(args);} while (0)
#define RL_TXS(args)	do {if (WL_RATE_ON() && (ratesel_msglevel & RATESEL_MSG_TXS_VAL)) \
				WL_PRINT(args);} while (0)
#define RL_RMEM(args)	do {if (WL_RATE_ON() && (ratesel_msglevel & RATESEL_MSG_RMEM_VAL)) \
				WL_PRINT(args);} while (0)
#define RL_RMEM1(args)	do {if (WL_RATE_ON() && (ratesel_msglevel & RATESEL_MSG_RMEM1_VAL)) \
				WL_PRINT(args);} while (0)
#define RL_ULRX(args)	do {if (WL_RATE_ON() && (ratesel_msglevel & RATESEL_MSG_ULRX_VAL)) \
				WL_PRINT(args);} while (0)
#define RL_STAT(args)	do {if (WL_RATE_ON() && (ratesel_msglevel & RATESEL_MSG_RTSTAT_VAL)) \
				WL_PRINT(args);} while (0)

extern int wlc_ratesel_get_client_params(wlc_info_t *wlc, scb_t *scb, void *arg);
#endif	/* _WLC_RATE_H_ */
