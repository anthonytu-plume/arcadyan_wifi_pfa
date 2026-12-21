/*
 * wlc_nar.h
 *
 * This module contains the external definitions for the NAR transmit module.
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
 * $Id: wlc_nar.h 879349 2026-09-21 08:19:32Z $
 *
 */

/**
 * Hooked in the transmit path at the same level as the A-MPDU transmit module, it provides balance
 * amongst MPDU and AMPDU traffic by regulating the number of in-transit packets for non-aggregating
 * stations.
 */

#if !defined(__WLC_NAR_H__)
#define __WLC_NAR_H__

/*
 * Module attach and detach functions.
 */
extern wlc_nar_info_t *wlc_nar_attach(wlc_info_t *);

extern void wlc_nar_detach(wlc_nar_info_t *);

extern uint16 wlc_nar_tx_packet(wlc_nar_info_t *nit, scb_t *scb, void *pkt);
extern uint16 wlc_nar_tx_packet_list(wlc_nar_info_t *nit, scb_t *scb, void *pkt);
extern void wlc_nar_dotxstatus(wlc_nar_info_t *nit, scb_t *scb, void *sdu, wlc_txs_t *txs,
	wlc_txs_rtc_t *rtc, bool pps_retry, uint32 tx_rate_prim, ratespec_t pri_rspec);

extern void wlc_nar_addba(wlc_nar_info_t *nit, struct scb *scb, int prio);
extern uint wlc_nar_count_queued_packets(wlc_nar_info_t *nit);
extern void wlc_nar_flush_scb_tid(wlc_info_t *wlc, scb_t *scb, uint8 tid);
extern void wlc_nar_enqueue_packet(wlc_info_t *wlc, struct scb *scb, void *pkt);
extern void wlc_nar_taf_link_upd(wlc_nar_info_t *nit, scb_t *scb, int prio, bool prio_is_agg);

extern void wlc_nar_scb_close_link(wlc_info_t *wlc, struct scb *scb);

#ifdef WLTAF
extern void * wlc_nar_get_taf_scb_info(void *narh, uint16 flowid);
extern void * wlc_nar_get_taf_scb_tid_info(void *narh, void *scb_h, int tid);
extern bool wlc_nar_taf_release(void* narh, void* scbh, void* tidh, bool force,
	taf_scheduler_public_t* taf);
extern uint16 wlc_nar_get_taf_scb_tid_pktlen(void *narh, void *scbh, void *tidh,
	uint32 ts, uint16 * psize, uint8* aggsf);

#if defined(WLSQS) && defined(WLSPP)
extern uint16 wlc_nar_taf_relinquish(void *narh, void *scbh, void *tidh, uint32 count);
#endif /* WLSQS && WLSPP */
#endif /* WLTAF */

#if defined(PKTQ_LOG)
extern struct pktq *wlc_nar_txq(wlc_info_t* wlc, struct scb* scb);
#endif /* PKTQ_LOG */

extern uint32 wlc_nar_tx_in_tansit(wlc_nar_info_t *nit);
extern uint16 wlc_scb_nar_multiprio_in_transit_pkts(void* ctx, struct scb *scb, uint8 priobitmap);
extern uint16 wlc_scb_nar_n_pkts(void* ctx, uint16 flowid, uint8 prio);
extern uint16 wlc_scb_nar_in_transit_pkts(void* ctx, uint16 flowid, uint8 prio);
extern uint wlc_nar_scb_txpktcnt(wlc_nar_info_t * nit, struct scb *scb);
extern uint wlc_nar_scb_pktq_mlen(wlc_nar_info_t * nit, struct scb *scb, uint32 priobitmap);
extern int wlc_nar_release_from_queue_ex(wlc_nar_info_t *nit, struct scb *scb, int prio);
extern int wlc_nar_ps_send(wlc_nar_info_t *nit, struct scb *scb, uint8 tid_bmp);

#if defined(WLAMSDU_TX)
/*
 * Policy for attempting software A-MSDU when dequeuing from NAR (wlc_nar.c).
 */
#define WLC_NAR_AMSDU(wlc, scb, tid) \
	((AMSDU_TX_ENAB((wlc)->pub) && \
	(SCB_AMSDU(scb) != 0) && AMSDU_TX_AC_ENAB((wlc)->ami, (tid))) && \
	(RSPEC_ISHT((scb)->scb_stats.tx_rate) || RSPEC_GE_VHT((scb)->scb_stats.tx_rate)) && \
	(((scb)->wsec & (WEP_ENABLED | TKIP_ENABLED)) == 0))
#else /* !WLAMSDU_TX */
#define WLC_NAR_AMSDU(wlc, scb, tid)	FALSE
#endif /* WLAMSDU_TX */

#endif /* __WLC_NAR_H__ */
