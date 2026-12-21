/*
 * A-MPDU Tx (with extended Block Ack) related header file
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
 * $Id: wlc_ampdu.h 880874 2026-10-20 17:23:05Z $
*/

#ifndef _wlc_ampdu_tx_h_
#define _wlc_ampdu_tx_h_

#include <wlc_tx.h>
#include <wlc_ampdu_cmn.h>
#include <wlc_rate_sel.h>

#if defined(BCMDBG) || defined(WLTEST) || defined(BCMDBG_AMPDU)
#define WLC_AMPDU_DUMP
#endif

#define	AMPDU_MAX_DUR		5416		/**< max dur of tx ampdu (in usec) */
#define	AMPDU_DEF_MAX_RELEASE_AQM	64	/**< max # of mpdus released at a time */

typedef struct scb_ampdu_tx scb_ampdu_tx_t;
typedef struct scb_ampdu_tid_ini scb_ampdu_tid_ini_t;
typedef struct ampdu_tx_scb_stats ampdu_tx_scb_stats_t;

/* AMPDU TX session
 *
 * Structure layout critical to datapath performance for per flow context
 */
struct scb_ampdu_tid_ini {
	struct scb_ampdu_tid_ini *eval_next; /**< point to the next ini for txeval only */
	uint8 tid;		/**< initiator tid for easy lookup */
	uint8 ba_state;		/**< ampdu ba state */
	uint16 ba_wsize;	/**< negotiated ba window size (in pdu) */
	uint16 off_cnt;		/**< number of sec in off state before next try */
	uint16 barpending_seq;	/**< seqnum for bar */
	uint32 tx_in_transit;	/**< #packets have left the AMPDU module and haven't been freed */
	uint16 acked_seq;	/**< last ack received */
	uint16 start_seq;	/**< seqnum of first unack'ed mpdu, increments when window moves */
	uint16 max_seq;		/**< max unacknowledged seqnum released towards hardware */
	uint16 tx_exp_seq;	/**< next exp seq in sendampdu */
	uint16 next_enq_seq;	/**< last pkt seq that has been sent to txfifo */
	uint16 bar_ackpending_seq; /**< seqnum of bar for which ack is pending */
	bool alive;		/**< true if making forward progress */
	bool bar_ackpending;	/**< true if there is a bar for which ack is pending */
	uint8 retry_bar;	/**< reason code if bar to be retried at watchdog */
	uint8 bar_cnt;		/**< number of bars sent with no progress */
	uint8 dead_cnt;		/**< number of sec without the window moving */
	uint8 addba_req_cnt;	/**< number of addba_req sent with no progress */
	uint8 cleanup_ini_cnt;	/**< number of sec waiting in pending off state */
	struct scb *scb;	/**< backptr for easy lookup */
	uint32	last_addba_ts;	/**< timestamp of last addba req sent */
	uint32	last_wd_ts;	/**< timestamp at watchdog  */
#ifdef WL_BA1024
	uint8	ext_param_set;	/**< negotiated ADDBA Extension element ext_param_set */
#endif /* WL_BA1024 */
};

#ifdef BCMDBG
typedef struct scb_ampdu_cnt_tx {
	uint32 txdrop;
	uint32 txstuck;
	uint32 txaddbareq;
	uint32 txrlag;
	uint32 txnoroom;
	uint32 sdurejected;
	uint32 txlost;
	uint32 txbar;
	uint32 txreg_noack;
	uint32 noba;
	uint32 nocts;
	uint32 rxaddbaresp;
#ifdef WL_POLL_IDLE_STA
	uint32 txbaridlescb;
	uint32 rxbaidlescb;
#endif /* WL_POLL_IDLE_STA */
	uint32 txunfl_slowpcie;
} scb_ampdu_cnt_tx_t;
#endif	/* BCMDBG */

/**
 * SCB secondary cubby structure. Ini and resp are dynamically allocated if needed. A lot of
 * instances of this structure can be generated on e.g. APs, so be careful with respect to
 * memory size of this struct.
 */
typedef struct scb_ampdu_tx_sec {
	/**< store the first addba token for each tid */
	uint8 addba_token_base[AMPDU_MAX_SCB_TID];
	uint8 max_rxfactor;             /**< max ampdu length exponent (full, including base) */
	uint8 mpdu_density;		/**< min mpdu start spacing, avoids rx ovfl @ remote node */
#ifdef BCMDBG
	scb_ampdu_cnt_tx_t cnt;
#endif	/* BCMDBG */
#ifdef WL_POLL_IDLE_STA
	bool idle_send_bar;	/**< flag per scb used for txbaridlescb rxbaidlescb counters */
#endif /* WL_POLL_IDLE_STA */
	uint8 dynfragtidmask;           /**< indicates which TIDs have dynamic fragment enable */
	uint8 htvht_rxfactor;           /**< partial max ampdu length exponent from HT or VHT IE */
	uint8 he_rxfactor_ext;		/**< max ampdu length exponent extension from HE IE  */
	uint8 eht_rxfactor_ext;		/**< max ampdu length exponent extension from EHT IE  */
	uint8 fail_cnt_tid[AMPDU_MAX_SCB_TID];	/**< per-tid consecutive addba failure */
} scb_ampdu_tx_sec_t;

struct ampdu_tx_scb_stats {
	uint32 tx_pkts[AC_COUNT];
	uint32 tx_bytes[AC_COUNT];
};

/*
 * This is the SCB primary cubby container structure
 *
 * Datapatch critical data, modify with care.
 */
struct scb_ampdu_tx {
	uint16 max_pdu;			/**< max pdus allowed in ampdu */
	uint16 release;			/**< # of mpdus released at a time */
	ampdu_tx_scb_stats_t ampdu_scb_stats;
#ifdef BCMDBG
	uint32 txmpdu;
#endif
	uint8  ba_req_pending;		/**< TRUE until a ba_req tx is finished */
};

typedef struct corerev_bawsize {
	uint16 ba_tx_wsize;
	uint16 ba_rx_wsize;
	uint16 ba_rx_max_wsize;
} corerev_bawsize_t;

extern const corerev_bawsize_t *wlc_ampdu_get_bawsize_by_corerev(wlc_info_t *wlc);

extern ampdu_tx_info_t *wlc_ampdu_tx_attach(wlc_info_t *wlc);
extern void wlc_ampdu_tx_detach(ampdu_tx_info_t *ampdu_tx);

/**
 * @brief Enable A-MPDU aggregation for the specified SCB
 *
 */
extern void wlc_ampdu_tx_scb_enable(ampdu_tx_info_t *ampdu_tx, struct scb *scb);

/**
 * @brief Disable A-MPDU aggregation for the specified SCB
 *
 */
extern void wlc_ampdu_tx_scb_disable(ampdu_tx_info_t *ampdu_tx, struct scb *scb);

extern void wlc_ampdu_tx_packet(wlc_info_t *wlc, scb_t *scb, void *pkt);
extern uint wlc_ampdu_txpktcnt(ampdu_tx_info_t *ampdu_tx);
extern void wlc_ampdu_flush_scb_tid(wlc_info_t *wlc, scb_t *scb, uint8 tid);

extern int wlc_sendampdu(ampdu_tx_info_t *ampdu_tx, void **pkt, struct spktq *output_q,
	int *supplied_time, uint fifo);

extern void wlc_ampdu_free_chain(ampdu_tx_info_t *ampdu_tx, void *p, wlc_txs_t *txs,
	wlc_txs_rtc_t *rtc);
extern void wlc_ampdu_dotxstatus_ncons(ampdu_tx_info_t *ampdu_tx, struct scb *scb, void *p,
	wlc_txs_t *txs, wlc_txs_rtc_t *rtc);
extern void wlc_ampdu_dotxstatus_ratesel(ampdu_tx_info_t *ampdu_tx, struct scb *scb,
	wlc_txs_t *txs, wlc_txs_rtc_t *rtc);

extern void wlc_ampdu_dotxstatus_regmpdu(ampdu_tx_info_t *ampdu_tx, struct scb *scb, void *p,
	wlc_txs_t *txs, wlc_txs_rtc_t *rtc);
extern bool wlc_ampdu_dotxstatus_pending(wlc_info_t *wlc, wlc_txs_t *txs, wlc_txs_rtc_t *rtc);

extern bool wlc_ampdu_frameburst_override(ampdu_tx_info_t *ampdu_tx, struct scb *scb);
extern void wlc_ampdu_tx_set_bsscfg_aggr_override(ampdu_tx_info_t *ampdu_tx,
	wlc_bsscfg_t *bsscfg, int8 txaggr);
extern uint16 wlc_ampdu_tx_get_bsscfg_aggr(ampdu_tx_info_t *ampdu_tx, wlc_bsscfg_t *bsscfg);
extern void wlc_ampdu_tx_set_bsscfg_aggr(ampdu_tx_info_t *ampdu_tx, wlc_bsscfg_t *bsscfg,
	bool txaggr, uint16 conf_TID_bmap);
extern void wlc_ampdu_btcx_tx_dur(wlc_info_t *wlc, bool btcx_ampdu_dur);

extern uint16 wlc_ampdu_prio_queue_seg_cnt(void *osh, void *p);
extern bool wlc_ampdu_tx_scb_tid_vip(wlc_info_t *wlc, struct scb * scb, uint8 tid);
extern void wlc_ampdu_addba_req_txstatus_cb(wlc_info_t *wlc, uint txstatus, void *arg, void *pkt);

#define AMU_EPOCH_NO_CHANGE		-1	/**< No-epoch change but change params */
#define AMU_EPOCH_CHG_MPDU		1	/**< Epoch change due to mpdu */
#define AMU_EPOCH_CHG_AMPDU		2	/**< Epoch change due to ampdu */
#define AMU_EPOCH_CHG_DSTTID		3	/**< Epoch change due to dst/tid */
#define AMU_EPOCH_CHG_SEQ		4	/**< Epoch change due to discontinuous seq no */
#define AMU_EPOCH_CHG_TXC_UPD		5	/**< Epoch change due to txcache update  */
#define AMU_EPOCH_CHG_HTC		6	/**< Epoch change due to HTC+ */
#define AMU_EPOCH_CHG_PPS		7	/**< Epoch change due to D11AC_TXC_PPS */
#define AMU_EPOCH_CHG_RATEMEM		8	/**< Epoch change due to ratemem index change */

extern void wlc_ampdu_update_epoch(ampdu_tx_info_t *ampdu_tx, int fifo, bool is_ampdu,
	struct scb *scb, uint8 tid, bool has_seq_hole, wlc_txh_info_t *txh_info);
extern void wlc_ampdu_update_epoch_data(ampdu_tx_info_t *ampdu_tx, int fifo, void *pkt);
extern int wlc_dump_aggfifo(void *wlc, struct bcmstrbuf *b);
extern void BCMWATCHDOG(wlc_ampdu_fill_link_entry_info)(ampdu_tx_info_t *ampdu_tx, struct scb *scb,
	d11linkmem_entry_t* link_entry);
extern void wlc_ampdu_fill_link_entry_pkteng(wlc_info_t *wlc, d11linkmem_entry_t *link_entry);

#define TXFS_WSZ_AC_BE	32
#define TXFS_WSZ_AC_BK	10
#define TXFS_WSZ_AC_VI	4
#define TXFS_WSZ_AC_VO	4

#define AMPDU_MAXDUR_INVALID_VAL 0xffff
#define AMPDU_MAXDUR_INVALID_IDX 0xff

#if defined(WLTAF) || defined(WLCFP)
extern void wlc_ampdu_scb_close_link(wlc_info_t *wlc, struct scb *scb);
#else /* !WLTAF && !WLCFP */
#define wlc_ampdu_scb_close_link(a, b)	do {} while (0)
#endif /* WLTAF || WLCFP */

extern void ampdu_cleanup_tid_ini(ampdu_tx_info_t *ampdu_tx, struct scb *scb,
	uint8 tid, bool force);

extern void scb_ampdu_tx_flush(ampdu_tx_info_t *ampdu_tx, struct scb *scb);

extern void wlc_ampdu_clear_tx_dump(ampdu_tx_info_t *ampdu_tx);

extern void wlc_ampdu_recv_ba(ampdu_tx_info_t *ampdu_tx, struct scb *scb, uint8 *body,
	int body_len);
extern void wlc_ampdu_recv_addba_req_ini(ampdu_tx_info_t *ampdu_tx, struct scb *scb,
	dot11_addba_req_t *addba_req, int body_len);
extern void wlc_ampdu_recv_addba_resp(ampdu_tx_info_t *ampdu_tx, struct scb *scb,
	uint8 *body, int body_len);

#if defined(BCMDBG) || defined(WLTEST) || defined(BCMDBG_AMPDU)
extern int wlc_ampdu_tx_dump(ampdu_tx_info_t *ampdu_tx, struct bcmstrbuf *b);
extern int wlc_ampdu_tx_scb_dump(ampdu_tx_info_t *ampdu_tx, struct bcmstrbuf *b);
#if defined(WL_EAP_STATS)
extern void wlc_ampdu_tx_cnt_get(ampdu_tx_info_t *ampdu_tx, wl_ampdu_cnt_t *ampdu_cnt_ptr);
extern void wlc_ampdu_rx_cnt_get(ampdu_rx_info_t *ampdu_rx, wl_ampdu_cnt_t *ampdu_cnt_ptr);
#endif /* WL_EAP_STATS */
#endif /* BCMDBG || WLTEST */

extern void wlc_ampdu_tx_set_mpdu_density(ampdu_tx_info_t *ampdu_tx, uint8 mpdu_density);
extern uint8 wlc_ampdu_tx_get_mpdu_density(ampdu_tx_info_t *ampdu_tx);
extern uint16 wlc_ampdu_tx_get_ba_tx_wsize(ampdu_tx_info_t *ampdu_tx, int8 tid);
extern uint16 wlc_ampdu_tx_get_ba_max_tx_wsize(ampdu_tx_info_t *ampdu_tx, int8 tid);
extern void wlc_ampdu_tx_send_delba(ampdu_tx_info_t *ampdu_tx, struct scb *scb, uint8 tid,
	uint16 initiator, uint16 reason);
extern void wlc_ampdu_tx_recv_delba(ampdu_tx_info_t *ampdu_tx, struct scb *scb, uint8 tid,
	uint8 category, uint16 initiator, uint16 reason);
extern int wlc_ampdu_tx_set(ampdu_tx_info_t *ampdu_tx, bool on);

extern bool BCMFASTPATH wlc_ampdu_ba_on_tid(struct scb *scb, uint8 tid);
extern bool BCMFASTPATH wlc_ampdu_tx_bsscfg_tid_agg_enabled(wlc_info_t *wlc, struct scb *scb,
	uint8 tid);

#ifdef WLTAF
extern void * BCMFASTPATH
wlc_ampdu_get_taf_scb_info(void *ampdu_h, uint16 flowid);
extern void * BCMFASTPATH
wlc_ampdu_get_taf_scb_tid_info(void *ampdu_h, void *scb_h, int tid);
extern bool wlc_ampdu_taf_release(void* ampduh, void* scbh, void* tidh, bool force,
	taf_scheduler_public_t* taf);
extern uint16 BCMFASTPATH
wlc_ampdu_get_taf_scb_tid_pktlen(void *ampdu_h, void *scbh, void *tidh,
	uint32 ts, uint16 * psize, uint8* aggsf);

#if defined(WLSQS) && defined(WLSPP)
extern uint16 BCMFASTPATH
wlc_ampdu_taf_relinquish(void *ampdu_h, void *scbh, void *tidh, uint32 count);
#endif /* WLSQS && WLSPP */
extern uint16 BCMFASTPATH
wlc_ampdu_get_taf_max_pdu(void *ampdu_h, void *flowidh);
#endif /* WLTAF */

#ifdef WL_POLL_IDLE_STA
extern void wlc_ampdu_send_bar_to_idle_scbs(ampdu_tx_info_t * ampdu, struct scb *scb);
#endif /* WL_POLL_IDLE_STA */

void wlc_ampdu_txeval_alltid(wlc_info_t *wlc, struct scb *scb, bool force);
extern void wlc_ampdu_agg_state_update_tx_all(wlc_info_t *wlc, bool aggr);

extern bool BCMFASTPATH
wlc_ampdu_txeval_action(ampdu_tx_info_t *ampdu_tx, uint16 flowid,
	scb_ampdu_tid_ini_t* ini, bool force, taf_scheduler_public_t* taf);
extern int wlc_ampdu_get_epoch(ampdu_tx_info_t *ampdu_tx, int fifo);

extern void wlc_ampdu_txflow_init(wlc_info_t *wlc, tx_flow_data_t *txflow);
extern void wlc_ampdu_txflow_deinit(wlc_info_t *wlc, tx_flow_data_t *txflow);

extern void scb_ampdu_update_config_mu(ampdu_tx_info_t *ampdu_tx, scb_t *scb);
extern void scb_ampdu_update_config(ampdu_tx_info_t *ampdu_tx, struct scb *scb);
extern void scb_ampdu_check_config(wlc_info_t *wlc, struct scb *scb);
extern void scb_ampdu_update_config_all(ampdu_tx_info_t *ampdu_tx);

#if defined(WL_MU_TX)
extern bool wlc_ampdu_scbstats_get_and_clr(wlc_info_t *wlc, struct scb *scb,
	ampdu_tx_scb_stats_t *ampdu_scb_stats);
extern void BCMFASTPATH
wlc_ampdu_dotxstatus_intermediate(ampdu_tx_info_t *ampdu_tx, wlc_txs_t *txs,
	wlc_txs_rtc_t *rtc);
#endif /* defined(WL_MU_TX) */
extern void wlc_ampdu_reqmpdu_to_aqm_aggregatable(wlc_info_t *wlc, void *p);
extern uint wlc_ampdu_scb_txpktcnt(ampdu_tx_info_t *ampdu_tx, struct scb *scb);
extern uint wlc_ampdu_scb_pktq_mlen(ampdu_tx_info_t *ampdu_tx, struct scb *scb, uint32 priobitmap);

#ifdef WLCFP
/** Cached Flow Processing Interface to AMPDU Module */
/**
 * CFP AMPDU TX ENTRY: CFP Module -> AMPDU Module handoff
 * CFP Transmit fastpath entry point into AMPDU module.
 */
extern void wlc_cfp_ampdu_entry(wlc_info_t *wlc, uint8 prio,
	void *pktlist_head, void *pktlist_tail, uint16 pktlist_count,
	uint16 databuf_count, uint16 flowid, struct scb *scb);

extern bool wlc_cfp_ampdu_ps_send(wlc_info_t *wlc, struct scb *scb, uint32 tid_bmp,
	uint32 extra_flags);
extern void
	wlc_ampdu_scb_enable_cfp(wlc_info_t *wlc, struct scb *scb, uint8 tid);
#endif /* WLCFP */

extern uint16 wlc_scb_ampdu_in_transit_pkts(void* ctx, uint16 flowid, uint8 prio);
extern uint16 wlc_scb_ampdu_multiprio_in_transit_pkts(void* ctx, struct scb *scb, uint8 priobitmap);
extern uint16 wlc_scb_ampdu_n_pkts(void* ctx, uint16 flowid, uint8 prio);

#define PKTS_TO_MPDUS(aggsf, pkt_cnt) (((pkt_cnt) + ((aggsf) - 1)) / (aggsf))
#define MPDUS_TO_PKTS(aggsf, mpdu_cnt)	((mpdu_cnt) * (aggsf))

#ifdef WLCNTSCB
#ifndef WL_MLO
#define wlc_mlo_scb_has_non_legacy_rate(a, b)	FALSE
#endif /* !WL_MLO */
#ifdef BCMQT
#define WLC_AMSDU_IN_AMPDU(wlc, scb, tid) \
	((AMSDU_TX_ENAB((wlc)->pub) & (SCB_AMSDU_IN_AMPDU(scb) != 0) & \
	(SCB_AMSDU(scb) != 0) & AMSDU_TX_AC_ENAB((wlc)->ami, (tid))))
#else
#define WLC_AMSDU_IN_AMPDU(wlc, scb, tid) \
	((AMSDU_TX_ENAB((wlc)->pub) & (SCB_AMSDU_IN_AMPDU(scb) != 0) & \
	(SCB_AMSDU(scb) != 0) & AMSDU_TX_AC_ENAB((wlc)->ami, (tid))) & \
	(RSPEC_GE_VHT((scb)->scb_stats.tx_rate) || (wlc_mlo_scb_has_non_legacy_rate(wlc, scb))))
#endif
#else /* WLCNTSCB */
#define WLC_AMSDU_IN_AMPDU(wlc, scb, tid) FALSE
#endif /* WLCNTSCB */

#define WLC_AMPDU_PKTS_TO_MPDUS(wlc, scb, tid, pkt_cnt) \
	({ \
		uint8 aggsf = WLC_AMSDU_IN_AMPDU((wlc), (scb), (tid)) ? \
			(wlc_amsdu_scb_max_sframes((wlc)->ami, (scb), (tid)) - 1) : 1; \
		aggsf = MAX(aggsf, 1); \
		PKTS_TO_MPDUS(aggsf, pkt_cnt); \
	})

#if defined(BCM_PKTFWD_FLCTL)
extern void wlc_ampdu_get_link_credits(wlc_info_t *wlc, struct scb *scb, int32 *credits);
#endif /* BCM_PKTFWD_FLCTL */

void wlc_ampdu_scb_set_params(wlc_info_t *wlc, struct scb *scb, uint8 mpdu_density,
	uint8 htvht_rxfactor, uint8 he_rxfactor_ext, uint8 eht_rxfactor_ext);
extern int wlc_ampdu_tx_intransit_get(wlc_info_t *wlc);
extern void wlc_ampdu_scb_reset_alive(wlc_info_t * wlc, struct scb *scb);
extern void wlc_ampdu_tx_ba_wsize_config(ampdu_tx_info_t* ampdu_tx);
extern int wlc_ampdu_tx_scb_ini_wsize(ampdu_tx_info_t* ampdu_tx, struct scb *scb, uint8 tid);
#ifdef WL_MLO
extern int wlc_ampdu_scb_is_enable(wlc_info_t *wlc, scb_t *scb);
#endif /* WL_MLO */
extern int wlc_ampdu_sizeof_ampdu_txs(void);
extern bool wlc_ampdu_ba_en(wlc_info_t *wlc, scb_t *scb, uint8 tid);
extern void wlc_ampdu_get_bsscfg_ba_tx_wsize_tids(wlc_info_t *wlc, wlc_bsscfg_t *cfg,
		uint16 *ba_tx_wsize);
extern uint16 wlc_ampdu_get_mlo_scb_max_rxfactor(wlc_info_t *wlc, scb_t *scb);
#ifdef WL11BN
#ifndef WL11BE
#error "Cannot have WL11BN without WL11BE"
#endif /* !WL11BE */
#define IS_TX_STATUS_MU_MIMO(txs_mutype) \
	((txs_mutype) == TX_STATUS_MUTP_VHTMU || (txs_mutype) == TX_STATUS_MUTP_HEMM || \
		(txs_mutype) == TX_STATUS_MUTP_EHTMM || (txs_mutype) == TX_STATUS_MUTP_UHRMM)
#define IS_TX_STATUS_MU_OFDMA(txs_mutype) \
	((txs_mutype) == TX_STATUS_MUTP_HEOM || (txs_mutype) == TX_STATUS_MUTP_EHTOM || \
		(txs_mutype) == TX_STATUS_MUTP_UHROM)
#else /* WL11BN */
#ifdef WL11BE
#define IS_TX_STATUS_MU_MIMO(txs_mutype) \
	((txs_mutype) == TX_STATUS_MUTP_VHTMU || (txs_mutype) == TX_STATUS_MUTP_HEMM || \
		(txs_mutype) == TX_STATUS_MUTP_EHTMM)
#define IS_TX_STATUS_MU_OFDMA(txs_mutype) \
	((txs_mutype) == TX_STATUS_MUTP_HEOM || (txs_mutype) == TX_STATUS_MUTP_EHTOM)
#else /* WL11BE */
#define IS_TX_STATUS_MU_MIMO(txs_mutype) \
	((txs_mutype) == TX_STATUS_MUTP_VHTMU || (txs_mutype) == TX_STATUS_MUTP_HEMM)
#define IS_TX_STATUS_MU_OFDMA(txs_mutype) ((txs_mutype) == TX_STATUS_MUTP_HEOM)
#endif /* WL11BE */
#endif /* WL11BN */
#define IS_TX_STATUS_SU(txs_mu)		((txs_mu) ? FALSE:TRUE)
#define IS_TX_STATUS_MU(txs_mu)		((txs_mu) ? TRUE:FALSE)
void wlc_ampdu_dotxstatus_blockack(wlc_info_t *wlc, scb_t *scb, wlc_txh_info_t *txh_info);
void wlc_ampdu_max_tx_rel_lowat(wlc_info_t *wlc, bool on);
extern uint16 wlc_ampdu_get_dur(ampdu_tx_info_t *ampdu_tx);
extern uint16 wlc_ampdu_tx_get_bsscfg_ba_tx_wsize(ampdu_tx_info_t *ampdu_tx,
		wlc_bsscfg_t *bsscfg, int8 tid);
extern int wlc_ampdu_tx_set_bsscfg_ba_tx_wsize(ampdu_tx_info_t *ampdu_tx,
		wlc_bsscfg_t *bsscfg, int8 tid, int16 wsize);
#ifdef WLAMSDU_TX
/* Shared by wlc_ampdu_recv_addba_resp() (live ADDBA-resp) and
 * wlc_uhr_sbt_apply_scb_context() (SBT seamless-roam context restore) so both apply the
 * scb-wide "peer accepts A-MSDU in A-MPDU from us" capability identically.
 */
extern void wlc_ampdu_scb_apply_amsdu_in_ampdu_cap(wlc_info_t *wlc, struct scb *scb,
	bool amsdu_sup);
#endif /* WLAMSDU_TX */
#ifdef WL11BN
/* Wrapper functions that call both Tx and Rx functions */
extern void wlc_ampdu_get_scb_context(wlc_info_t *wlc, struct scb *scb,
	wlc_uhr_scb_ctx_t *scb_ctx);
extern void wlc_ampdu_get_scb_tid_seq(wlc_info_t *wlc, struct scb *scb,
	wlc_uhr_scb_ctx_t *scb_ctx);

/* Tx-specific functions */
extern void wlc_ampdu_tx_get_scb_context(wlc_info_t *wlc, struct scb *scb,
	wlc_uhr_scb_ctx_t *scb_ctx);
extern void wlc_ampdu_tx_get_scb_tid_seq(wlc_info_t *wlc, struct scb *scb,
	wlc_uhr_scb_ctx_t *scb_ctx);
extern int
	wlc_ampdu_init_tid_ini_via_uhr_ctx(wlc_info_t *wlc, struct scb *scb, uint8 tid);
extern void
	wlc_ampdu_scb_set_ba_params(wlc_info_t *wlc, struct scb *scb,
		scb_ctx_t *tx_ctx, uint8 tid);
#endif /* WL11BN */

typedef enum {
	SOURCE_AMPDU = 0,
	SOURCE_LSA,
	SOURCE_MAX
} fb_override_source_t;

extern void wlc_ampdu_tx_frameburst_override(wlc_info_t *wlc, fb_override_source_t source,
	bool flag);
#endif /* _wlc_ampdu_tx_h_ */
