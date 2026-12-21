/*
 * WLAN Sub PPDU Processing Module
 * < Confluence:WLAN Sub PPDU Processing >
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
 * $Id: wlc_spp.h 878521 2026-09-04 02:09:06Z $
 */

#ifndef _WLC_SPP_H_
#define _WLC_SPP_H_

#include <wlc_types.h>
#if defined(BCMDBG) || defined(WL_DP_DBG)
#define SPP_DBG
#endif

typedef uint16 (*pgi_cb_fn)(void *arg, uint8 trans, uint16 ringid,
	uint16 request_cnt, uint32 flags);
wlc_spp_info_t* wlc_spp_attach(wlc_info_t* wlc);
void wlc_spp_detach(wlc_spp_info_t *sppi);

/* SPP Schedule */
void wlc_spp_schedule(void* ctx);
void wlc_spp_schedule_ovr(void* ctx, uint8 src_idx, bool use_resv_pool);

/* page in callback register */
void wlc_spp_pgi_register(void* ctx, uint8 src_idx, pgi_cb_fn, void* arg);

#ifndef SPP_TID_UNUSED
/* SPP_TID_UNUSED is only for TXP and is chosen not to conflict with possible TIDs or,
 * to be on the safer side, for HWA_PP_PAGEIN_* and HWA_PP_PAGEMGR_* commands.
 */
#define SPP_TID_UNUSED 0xFF
#endif /* SPP_TID_UNUSED */

/* Submit TXP request */
uint16 wlc_spp_txp_req(void* ctx, uint8 trans, uint16 ringid,
	uint16 req_cnt, uint32 flags, bool head);
/* Delete TXP request */
uint16 wlc_spp_txp_delete(void* ctx, uint16 ringid, uint16 flowid, uint8 tid,
	int16 req_cnt, bool taf_reset);
/* Submit TXS request */
uint16 wlc_spp_txs_req(void* ctx, uint8 trans, uint16 req_cnt, uint16 fifo, uint32 flags);

/* Delete TXS request */
void wlc_spp_txs_delete(void* ctx, uint16 fifo);

/* Submit RXP  request */
void wlc_spp_rxp_req(void* ctx, uint8 trans, uint32 core, uint16 req_cnt, uint32 flags);

#ifdef WL_HWSPC
/* Returns the unconsumed remainder of req_cnt that could not be applied
 * against the core's outstanding pend count (see wlc_spp.c for why this
 * can be nonzero and how callers should handle it).
 */
uint16 wlc_spp_rxp_decr_pend_cnt(void* ctx, uint32 core, uint16 req_cnt);

/* Telemetry hook for the 6721B0 resp_sdu_backlog carry-forward mechanism.
 * backlog_tot is the aggregate resp_sdu_backlog across all RX cores as of
 * this access.
 */
void wlc_spp_rxp_war_backlog_upd(void* ctx, uint32 backlog_tot);
#endif /* WL_HWSPC */

/* Delete pending RXP requests */
void wlc_spp_rxp_delete(void* ctx);

#if defined(DONGLEBUILD)
/* Reset TXP/TXS/RXP inflight counters (fatal HWA page-in recovery).
 * SPP-pending packets for each source must already be rewound/deleted by the
 * caller before this is invoked.
 */
void wlc_spp_fatal_reset_inflight(void* ctx);

/* Submit PMP request */
void wlc_spp_pmp_req(void* ctx, uint8 trans, uint16 pkt_mapid, uint16 req_cnt, uint32 flags);

/* Delete PMP request */
void wlc_spp_pmp_delete(void* ctx);
#endif /* DONGLEBUILD */

/* Enable state of a SPP source */
bool wlc_spp_src_is_enabled(void* ctx, uint8 src_idx);

/* Counter update */
#if !defined(DONGLEBUILD)
/* Return sheduler free count value for any SPP source */
int16 wlc_spp_src_free_cnt(void* ctx, uint8 src_idx);
bool wlc_spp_schedule_deauth(wlc_info_t *wlc, struct scb *scb);
bool wlc_spp_schedule_scb_free(wlc_info_t *wlc, struct scb *scb);
#endif /* !DONGLEBUILD */

#if defined(DONGLEBUILD)
void wlc_spp_sched_ctr_decr(void* ctx, uint8 src_idx,
	uint8 ctr_type, uint16 val);
void wlc_spp_sched_ctr_incr(void* ctx, uint8 src_idx,
	uint8 ctr_type, uint16 val);

uint16 wlc_spp_src_inflight_cnt(void* ctx, uint8 src_idx);
uint16 wlc_spp_src_active_cnt(void* ctx, uint8 src_idx);
uint16 wlc_spp_src_inuse_cnt(void* ctx, uint8 src_idx);
uint16 wlc_spp_ddbm_inflight(void* ctx);
uint16 wlc_spp_ddbm_active(void* ctx);
uint16 wlc_spp_ddbm_avail(void* ctx);
#endif /* DONGLEBUILD */
uint16 wlc_spp_src_pend_cnt_tot(void* ctx, uint8 src_idx);
uint16 wlc_spp_rxp_req_pend_cnt(void* ctx, uint32 core);

#ifdef SPP_DBG
int wlc_spp_dump(void *ctx, struct bcmstrbuf *b);
#else /* !SPP_DBG */
#define wlc_spp_dump(ctx, b)
#endif /* !SPP_DBG */
#endif /* _WLC_SPP_H_ */
