/*
 * MSDU aggregation related header file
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
 * $Id: wlc_amsdu.h 879746 2026-09-30 03:49:49Z $
*/

#ifndef _wlc_amsdu_h_
#define _wlc_amsdu_h_

#if defined(BCM_WKB)
/* WKB supports 16-in-1 AMSDU via Leader and FTE chained using PKTNEXT. */
#define MAX_SPCRX_SUBFRAMES	(WKB_FRAGCNT_MAX * 2u)
#elif defined(BCM_SPC_RX)
/* Max subframes can not more than skb_shinfo frags array */
#define MAX_SPCRX_SUBFRAMES	MAX_SKB_FRAGS
#else /* ! BCM_SPC_RX */
#define MAX_SPCRX_SUBFRAMES	MAX_RX_SUBFRAMES
#endif /*!  BCM_SPC_RX */

/* A-MSDU policy limits */

/* Ethernet Frames from Host will have LLC inserted */
#define AMSDU_ETHER_MAX_LEN	(DOT11_LLC_SNAP_HDR_LEN + ETHER_MAX_LEN)

extern amsdu_info_t *wlc_amsdu_attach(wlc_info_t *wlc);
extern void wlc_amsdu_detach(amsdu_info_t *ami);
extern bool wlc_amsdu_tx_cap(amsdu_info_t *ami);
extern bool wlc_amsdurx_cap(amsdu_info_t *ami);
extern uint wlc_amsdu_mtu_get(amsdu_info_t *ami); /* amsdu MTU, depend on rx fifo limit */
extern void wlc_amsdu_flush(amsdu_info_t *ami, int fifo, bool force);
extern void *wlc_recvamsdu(amsdu_info_t *ami, wlc_d11rxhdr_t *wrxh, void *p, uint16 *padp,
		bool chained_sendup);
extern int wlc_amsdu_deagg_hw(amsdu_info_t *ami, struct scb *scb,
	struct wlc_frminfo *f);
#ifdef WLAMSDU_SWDEAGG
extern void wlc_amsdu_deagg_sw(amsdu_info_t *ami, struct scb *scb,
	struct wlc_frminfo *f);
#endif /* SWDEAGG */
#if defined(PP_XPM) || defined(BCM_WKB)
extern d11rxhdr_t *wlc_amsdu_get_last_rxhdr(wlc_info_t *wlc, void *pkt);
#endif /* PP_XPM || BCM_WKB */

#ifdef WLAMSDU_TX
extern int wlc_amsdu_set(amsdu_info_t *ami, bool val);
extern void wlc_amsdu_agglimit_frag_upd(amsdu_info_t *ami);
extern void wlc_amsdu_scb_agglimit_calc(amsdu_info_t *ami, struct scb *scb);
extern void wlc_amsdu_tx_scb_set_max_agg_size(amsdu_info_t *ami, struct scb *scb, uint16 n_bytes);
extern void wlc_amsdu_txflow_init(amsdu_info_t *ami, struct scb *scb, tx_flow_data_t *txflow,
	uint8 prio);

extern bool wlc_amsdu_chk_priority_enable(amsdu_info_t *ami, uint8 tid);
extern void wlc_amsdu_tx_scb_aggsf_upd(amsdu_info_t *ami, struct scb *scb);
#endif /* WLAMSDU_TX */

#if defined(PKTC) || defined(PKTC_DONGLE)
extern int32 wlc_amsdu_pktc_deagg_hw(amsdu_info_t *ami, void **pp, wlc_rfc_t *rfc,
	uint16 *index, bool *chained_sendup, struct scb *scb, uint16 sec_offset, uint16 fc);
#endif /* defined(PKTC) || defined(PKTC_TX_DONGLE) */

extern bool wlc_amsdu_is_rxmax_valid(amsdu_info_t *ami);
#ifdef WL_PER_VAP_CONFIG
extern amsdu_info_t* alloc_amsdu_info(wlc_info_t *wlc, wlc_bsscfg_t *bsscfg);
extern void clear_amsdu_stats(amsdu_info_t* ami);
extern void copy_amsdu_info(wlc_info_t *wlc, wlc_bsscfg_t *bsscfg);
extern void free_amsdu_info(wlc_info_t *wlc, amsdu_info_t *ami);
#endif /* WL_PER_VAP_CONFIG */

#ifdef WLCFP
extern void * wlc_cfp_recvamsdu(amsdu_info_t *ami, wlc_d11rxhdr_t *wrxh, void *pkt_ctx_p,
	bool* chainable, struct scb *scb);
extern void wlc_cfp_amsdu_tx_counter_histogram_upd(wlc_info_t *wlc, uint32 nmsdu, uint32 totlen);
extern void wlc_amsdu_agg_stats_upd(wlc_info_t *wlc, uint8 msdu_cnt, uint32 totlen);
#if !defined(BCMDBG) && !defined(BCMDBG_AMSDU)
extern void wlc_cfp_amsdu_tx_counter_upd(wlc_info_t *wlc, uint32 tot_nmsdu, uint32 tot_namsdu);
#endif /* !BCMDBG && !BCMDBG_AMSDU */

#if defined(BCMSPLITRX)
#if defined(BCMDBG) || defined(BCMDBG_AMSDU)
extern void wlc_cfp_amsdu_rx_histogram_upd(wlc_info_t *wlc, uint16 msdu_count, uint16 amsdu_bytes);
#endif /* BCMDBG || BCMDBG_AMSDU */
#if defined(BCM_WKB)
extern int32 wlc_cfp_amsdu_deagg_splitrx(amsdu_info_t *ami, void *pkt, uint32 *index,
	struct scb *scb, uint16 fc);
#endif /* BCM_WKB */
#endif /* BCMSPLITRX */

#if defined(BCM_SPC_RX) || defined(BCM_WKB)
extern int32 wlc_cfp_amsdu_deagg_spc(amsdu_info_t *ami, void *p, uint32 *index, struct scb *scb,
	uint16 fc);
#endif /* BCM_SPC_RX || BCM_WKB */
#if !defined(DONGLEBUILD) && !defined(BCM_WKB)
extern int32 wlc_cfp_amsdu_deagg_hw(amsdu_info_t *ami, void *p, uint32 *index, struct scb *scb,
	uint16 fc);
#endif /* !DONGLEBUILD && !BCM_WKB */
#endif /* WLCFP */

#ifdef WL11K_ALL_MEAS
extern void wlc_amsdu_get_stats(wlc_info_t *wlc, rrm_stat_group_11_t *g11);
#endif /* WL11K_ALL_MEAS */

extern uint8 wlc_amsdu_scb_max_sframes(amsdu_info_t *ami, struct scb *scb, uint8 prio);
extern uint8 wlc_amsdu_scb_priomap_max_sframes(amsdu_info_t *ami, struct scb *scb, uint8 prio_map);
extern uint16 wlc_amsdu_scb_max_agg_len(amsdu_info_t *ami, struct scb *scb, uint8 tid);
extern void wlc_amsdu_agg_limit_upd(amsdu_info_t *ami);
extern void wlc_amsdu_scb_flowid_agg_params(wlc_info_t *wlc, uint16 scb_flowid, uint8 tid,
	uint8 *max_sframes_p, uint16 *agg_bytes_max_p);
extern uint32 wlc_amsdu_msdu_cnt(wlc_info_t *wlc, void *p);

extern uint8 wlc_amsdu_agg_attempt(amsdu_info_t *ami, scb_t *scb, struct pktq *pktq,
	struct spktq *spktq, void *p);
#ifdef	WLCFP
#if (defined(BCM_DHDHDR) || defined(BCM_TX_MAC_LLC_OFFLOAD))&& defined(DONGLEBUILD)
extern void wlc_amsdu_subframe_insert(wlc_info_t* wlc, void* head);
#endif /* (BCM_DHDHDR || BCM_TX_MAC_LLC_OFFLOAD) && DONGLEBUILD */
#endif /* WLCFP */

#if defined(BCMHWA)
extern void wlc_amsdu_hwa_single_txlfrag_fixup(wlc_info_t *wlc, void *head);
extern void wlc_amsdu_hwa_pkteng_single_txlfrag_fixup(wlc_info_t *wlc, void *head);
extern void wlc_amsdu_hwa_frc_upd(wlc_info_t *wlc, struct scb *scb,
	uint32 ring_id, uint8 tid);
#endif

#if defined(HWSPC_TXPOST_BUILD)
extern void wlc_amsdu_hwspc_spc_fixup(wlc_info_t *wlc, void *head);
extern void wlc_amsdu_hwspc_frc_upd(wlc_info_t *wlc, struct scb *scb,
	uint32 ring_id, uint8 tid);
#endif /* HWSPC_TXPOST_BUILD */

extern bool wlc_amsdu_validate_sf_hdr(wlc_info_t *wlc, struct scb *scb, struct ether_header *eh);
extern bool wlc_amsdu_validate_sf_encryption(wlc_info_t *wlc, struct scb *scb, void *pbody,
		uint32 len, uint16 fc, bool hdr_conv);
#ifdef WL_MLO
extern int wlc_amsdu_get_client_params(wlc_info_t *wlc, struct scb *scb,
	link_rate_amsdu_info_t *rate_amsdu_info);

extern uint16 wlc_amsdu_get_mtu_pref(wlc_info_t *wlc, struct scb *scb);
#endif /* WL_MLO */

extern uint8 wlc_amsdu_get_txpolicy_max_sframes(wlc_info_t *wlc, struct scb *scb);
extern void wlc_amsdu_set_txpolicy_max_sframes(wlc_info_t *wlc, struct scb *scb, uint32 val);

#endif /* _wlc_amsdu_h_ */
