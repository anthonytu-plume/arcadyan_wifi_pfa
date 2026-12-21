/*
 * A-MPDU Rx (with extended Block Ack) related header file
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
 * $Id: wlc_ampdu_rx.h 879349 2026-09-21 08:19:32Z $
*/

#ifndef _wlc_ampdu_rx_h_
#define _wlc_ampdu_rx_h_

#if defined(WL_LINKSTAT)
#include <wlc_linkstats.h>
#endif
#include <wlc_types.h>
#include <bcmwifi_rspec.h>
#ifdef DONGLEBUILD
#include <hnd_cplt.h>
#include <hndbmp.h>
#endif /* DONGLEBUILD */
#include <wlc_ampdu_cmn.h>

/* ***Structure layout critical to datapath performance***
 * Please: Remove unused fields. Add fields with care.
 */
typedef struct scb_ampdu_tid_rx_stats {
	uint16 aggn;
#if defined(WLTAF) || defined(SCB_TRAFFIC_MONITOR)
	uint16 max_agglen;
	uint16 min_agglen;
#endif
#if defined(WLTAF) || defined(SCB_TRAFFIC_MONITOR) || defined(PKTQ_LOG)
	uint32 total_agglen;
#endif
	uint32 saved_rate;
#ifdef BCM_BUZZZ_LAT
	uint32 first_mpdu_pktid;
	uint32 last_mpdu_pktid;
#endif /* BCM_BUZZZ_LAT */
} scb_ampdu_tid_rx_stats_t;

/* AMPDU TID Responder. State for a negotiated BA session, per priority/TID/traffic class
 *
 * ***Structure layout critical to datapath performance***
 * Please: Remove unused fields. Add fields with care.
 */
typedef struct scb_ampdu_tid_resp {
	uint8 ba_state;		/**< ampdu ba state */
	uint8 dead_cnt;		/**< number of sec without any progress */
	bool alive;		/**< true if making forward progress */
#ifdef WLAMPDU_RXOOO_PROCESS
	bool ooo_process;
#endif /* WLAMPDU_RXOOO_PROCESS */
	uint16 peer_wsize;	/**< negotiated ba window size (in pdu) */
	uint16 ba_wsize;	/**< for internal computation, may differ from peer_wsize for MLO */
	uint16 exp_seq;		/**< next expected seq */
	uint16 queued;		/**< number of queued packets */
#ifdef WL_BA1024
	uint8 ext_param_set;	/**< negotiated ADDBA Extension element ext_param_set */
#endif /* WL_BA1024 */

#if defined(WLAMPDU_RXOOO_PROCESS) || (defined(WLAMPDU_HOSTREORDER) && \
	defined(BCMPCIEDEV))
	uint16 fast_start_seq;	/** Starting seq of CFP/PKTC binning */
#endif /* WLAMPDU_RXOOO_PROCESS || ( WLAMPDU_HOSTREORDER & BCMPCIEDEV) */
#if defined(WLAMPDU_HOSTREORDER) && defined(BCMPCIEDEV)
#if defined(WLAMPDU_BMPARQ)
	uint8 bmp_usr_idx;	/**< BMP user's index */
	bmp_idx_t bmp_idx;	/**< BMP HBM buffer's index */
#endif /* WLAMPDU_BMPARQ */
#else /* ! (WLAMPDU_HOSTREORDER && BCMPCIEDEV) */

#if !defined(WLAMPDU_HOSTREORDER)
#if !defined(BCMPKTIDMAP)
	void	**wrxh;		/**< saved rxh queue */
#endif /* ! BCMPKTIDMAP */
#else /* WLAMPDU_HOSTREORDER */
	uint16	flow_id;
	void	* tohost_ctrlpkt;
	uint32	* host_pkt_pending;	/* Bitmap for packets queued in RxReorder queue */
#endif /*  WLAMPDU_HOSTREORDER */
#endif /* ! (WLAMPDU_HOSTREORDER && BCMPCIEDEV) */
	scb_ampdu_tid_rx_stats_t *rx_stats;

	union {
		uint16  * rxcplid;	/**< RxReorder queue of 16bit RxCpl ID */
		uint32  * rch_pktid;	/**< RxReorder queue of 32bit RCH Host PKTIDs */
		uint16  * pktid;	/**< RxReorder queue of 16bit pktid */
		void    ** pkt_p;	/**< RxReorder queue of pkt pointers */
		void    * rxq;		/**< RxReorder queue opaque pointer */
	};
} scb_ampdu_tid_resp_t;

/** structure to store per-tid state for the ampdu resp when off. statically allocated. */
typedef struct scb_ampdu_tid_resp_off {
	bool ampdu_recd;	/**< TRUE is ampdu was recd in the 1 sec window */
	uint8 ampdu_cnt;	/**< number of secs during which ampdus are recd */
} scb_ampdu_tid_resp_off_t;

#if defined(BCMDBG) || defined(BCMDBG_AMPDU)
typedef struct scb_ampdu_rx_cnt {
	uint32 rxstuck;
	uint32 rxholes;
	uint32 txaddbaresp;
	uint32 rxlegacy;
	uint32 rxdup;
	uint32 rxoow;
	uint32 rxdelba;
	uint32 rxbar;
} scb_ampdu_rx_cnt_t;
#endif	/* BCMDBG */

/* SCB AMPDU RX secondary cubby structure.
 * Note: secondary cubby is for non-critical data that is accessed exclusively
 * outside of the TX/RX datapath. Do not add field members accessed in performance datapath.
 */
typedef struct {
#if defined(BCMDBG) || defined(BCMDBG_AMPDU)
	scb_ampdu_rx_cnt_t	cnt;
#endif
	scb_ampdu_tid_resp_off_t resp_off[AMPDU_MAX_SCB_TID];	/**< info when resp is off */
} scb_ampdu_rx_cubby_t;

/* SCB's AMPDU RX critical data, used in the RX datapath.
 *
 * ***Structure layout critical to datapath performance***
 * Please: Remove unused fields. Add fields with care.
 */
#if defined(BCMDBG) || defined(BCMDBG_AMPDU)
#ifdef WL_MLO
#define SCB_AMPDU_RXDUMP_IDX WLC_MAX_MLO_LINKS
#else /* WL_MLO */
#define SCB_AMPDU_RXDUMP_IDX 1
#endif /* WL_MLO */
#endif

typedef struct scb_ampdu_rx_mlo {
	uint32 rxampdu;
	uint32 rxmpdu;
} scb_ampdu_rx_mlo_t;

typedef struct scb_ampdu_rx {
#if defined(BCMDBG) || defined(BCMDBG_AMPDU)
	// Counters used in critical datapath
	scb_ampdu_rx_mlo_t rxcount[SCB_AMPDU_RXDUMP_IDX];
#endif	/* BCMDBG */

	struct {
		uint16 aggn;
		uint16 agglen;
		uint32 recv_bytes;
	} ema;
} scb_ampdu_rx_t;

extern ampdu_rx_info_t *wlc_ampdu_rx_attach(wlc_info_t *wlc);
extern void wlc_ampdu_rx_detach(ampdu_rx_info_t *ampdu_rx);
extern void scb_ampdu_rx_flush(ampdu_rx_info_t *ampdu_rx, struct scb *scb);

extern int wlc_ampdu_rx_set(ampdu_rx_info_t *ampdu_rx, bool on);
extern void wlc_ampdu_rx_set_bsscfg_aggr_override(ampdu_rx_info_t *ampdu_rx,
	wlc_bsscfg_t *bsscfg, int8 rxaggr);
extern void wlc_ampdu_rx_set_bsscfg_aggr(ampdu_rx_info_t *ampdu_rx, wlc_bsscfg_t *bsscfg,
	bool rxaggr, uint16 conf_TID_bmap);
extern void wlc_ampdu_shm_upd(ampdu_rx_info_t *ampdu_rx);

extern void ampdu_cleanup_tid_resp(ampdu_rx_info_t *ampdu_rx, struct scb *scb,
	uint8 tid);

extern void wlc_ampdu_recvdata(ampdu_rx_info_t *ampdu_rx, struct scb *scb, struct wlc_frminfo *f);

extern void wlc_ampdu_clear_rx_dump(ampdu_rx_info_t *ampdu_rx);
extern int wlc_ampdu_rx_dump(ampdu_rx_info_t *ampdu_rx, struct bcmstrbuf *b);

extern int wlc_send_addba_resp(wlc_info_t *wlc, struct scb *scb, uint16 status,
	uint8 token, uint16 timeout, uint16 param_set, uint8 ext_param_set);
extern void wlc_ampdu_recv_addba_req_resp(ampdu_rx_info_t *ampdu_rx, struct scb *scb,
	dot11_addba_req_t *addba_req, int body_len);
extern void wlc_ampdu_recv_bar(ampdu_rx_info_t *ampdu_rx, struct scb *scb, uint8 *body,
	int body_len);
extern void BCMWATCHDOG(wlc_ampdu_recv_fill_link_entry_info)(ampdu_rx_info_t *ampdu_rx,
	struct scb* scb, d11linkmem_entry_t* link_entry);

#define AMPDU_RESP_NO_BAPOLICY_TIMEOUT	3	/* # of sec rcving ampdu wo bapolicy */

extern uint8 wlc_ampdu_get_rx_factor(wlc_info_t *wlc);
extern void wlc_ampdu_update_ie_param(ampdu_rx_info_t *ampdu_rx);

extern uint8 wlc_ampdu_rx_get_mpdu_density(ampdu_rx_info_t *ampdu_rx);
extern void wlc_ampdu_rx_set_mpdu_density(ampdu_rx_info_t *ampdu_rx, uint8 mpdu_density);
extern void wlc_ampdu_rx_ba_wsize_config(ampdu_rx_info_t* ampdu_rx);
extern uint16 wlc_ampdu_rx_get_ba_rx_wsize(ampdu_rx_info_t *ampdu_rx, int8 tid);
extern uint16 wlc_ampdu_rx_get_ba_max_rx_wsize(ampdu_rx_info_t *ampdu_rx);
extern void wlc_ampdu_rx_recv_delba(ampdu_rx_info_t *ampdu_rx, struct scb *scb, uint8 tid,
	uint8 category, uint16 initiator, uint16 reason);
extern void wlc_ampdu_rx_send_delba(ampdu_rx_info_t *ampdu_rx, struct scb *scb, uint8 tid,
	uint16 initiator, uint16 reason);
extern int wlc_ampdu_rx_queued_pkts(ampdu_rx_info_t * ampdu_rx,
	struct scb * scb, int tid);
extern void wlc_ampdu_rx_dump_queued_pkts(ampdu_rx_info_t * ampdu_rx,
	struct scb * scb, int tid, struct bcmstrbuf *b);
#if defined(PKTC) || defined(PKTC_DONGLE)
extern bool wlc_ampdu_chainable(wlc_info_t *wlc, void *p, struct scb *scb,
	uint16 seq, uint16 tid);
#endif

void wlc_ampdu_update_rxcounters(ampdu_rx_info_t *ampdu_rx, uint8 ft, uint8 fmt, struct scb *scb,
	uint8 *plcp, void *p, uint8 prio, wlc_d11rxhdr_t *wrxh, d11rxhdr_t *rxh, ratespec_t rspec,
	bool is_first_mpdu);

extern void wlc_ampdu_agg_state_update_rx_all(wlc_info_t *wlc, bool aggr);

extern bool wlc_scb_ampdurx_on(wlc_info_t *wlc, struct scb *scb);
extern bool wlc_scb_ampdurx_on_tid(wlc_info_t *wlc, struct scb *scb, uint8 prio);

#ifdef WLCFP
extern void* wlc_cfp_get_ampdu_rx_cubby(wlc_info_t *wlc, struct scb *scb);
#define GET_AMPDU_RX_CUBBY(wlc, scb)	\
	wlc_cfp_get_ampdu_rx_cubby(wlc, scb)

extern bool wlc_cfp_ampdu_chainable(wlc_info_t *wlc, scb_t *scb, wlc_rxhinfo_t *rxhinfo,
	uint16 seq, uint16 tid);
#endif /* WLCFP */

#if defined(WLCFP) || defined(PKTC_DONGLE)
#if defined(WLAMPDU_RXOOO_PROCESS) || (defined(WLAMPDU_HOSTREORDER) && \
	defined(BCMPCIEDEV))
extern void wlc_ampdu_fast_release_ordered(wlc_info_t *wlc, struct scb *scb, uint16 tid);
#endif /* WLAMPDU_HOSTREORDER && BCMPCIEDEV */
#endif /* WLCFP || PKTC_DONGLE */

#if defined(BCMHWA) || (defined(WL_HWSPC) && defined(HWSPC_RXPATH_BUILD))
extern void wlc_ampdu_rx_flush_all(wlc_info_t *wlc);
#endif /* BCMHWA || (WL_HWSPC && HWSPC_RXPATH_BUILD) */

extern void wlc_ampdu_ulmu_reqbytes_upd(ampdu_rx_info_t *ampdu_rx, scb_t *scb);
extern uint32 wlc_ampdu_ulmu_reqbytes_get(ampdu_rx_info_t *ampdu_rx, scb_t *scb);

#if defined(WL_EAP_STATS)
void wlc_ampdu_rx_cnt_get(ampdu_rx_info_t *ampdu_rx, wl_ampdu_cnt_t *ampdu_cnt_ptr);
#endif /* WL_EAP_STATS */

#if defined(DONGLEBUILD)
extern int	wlc_ampdu_rx_link_pcie_ipc(wlc_info_t * wlc);
#endif /* DONGLEBUILD */

#if defined(WLAMPDU_BMPARQ)
/* Demarcate the start and end of BMP epoch for ARQ user */
extern void	wlc_ampdu_rx_bmparq_bgn(wlc_info_t * wlc);
extern void	wlc_ampdu_rx_bmparq_end(wlc_info_t * wlc);
#if defined(WLCFP)
extern void	wlc_cfp_ampdu_rx_bmparq_buf(wlc_info_t * wlc, scb_t * scb, rx_flow_data_t *rxflow,
	bool force_alloc);
extern void	wlc_cfp_ampdu_rx_bmparq_clr(wlc_info_t * wlc, scb_t * scb, rx_flow_data_t *rxflow);
#endif /* WLCFP */
#endif /* WLAMPDU_BMPARQ */
#ifdef WL_MLO
extern void wlc_ampdu_get_bsscfg_ba_rx_wsize_tids(wlc_info_t *wlc, wlc_bsscfg_t *cfg,
		uint16 *ba_rx_wsize);
extern int wlc_send_addba_resp_1k(wlc_info_t *wlc, struct scb *scb, uint16 status,
		uint8 token, uint16 timeout, uint16 param_set); // craig
#endif /* WL_MLO */
extern int wlc_ampdu_get_rch_sz(wlc_info_t *wlc);

extern uint16 wlc_ampdu_rx_get_bsscfg_ba_rx_wsize(ampdu_rx_info_t *ampdu_rx,
		wlc_bsscfg_t *bsscfg, int8 tid);
extern int wlc_ampdu_rx_set_bsscfg_ba_rx_wsize(ampdu_rx_info_t *ampdu_rx,
		wlc_bsscfg_t *bsscfg, int8 tid, int16 wsize);

#ifdef WL11BN
/* Rx-specific functions for UHR link reconfiguration */
extern void wlc_ampdu_rx_get_scb_context(wlc_info_t *wlc, struct scb *scb,
		wlc_uhr_scb_ctx_t *scb_ctx);
extern void wlc_ampdu_rx_get_scb_tid_seq(wlc_info_t *wlc, struct scb *scb,
		wlc_uhr_scb_ctx_t *scb_ctx);
extern void
wlc_ampdu_rx_resp_init(wlc_info_t *wlc, scb_t *scb, scb_ctx_t *rx_ctx, uint8 tid);
#endif /* WL11BN */

#endif /* _wlc_ampdu_rx_h_ */
