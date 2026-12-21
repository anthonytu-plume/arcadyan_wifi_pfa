/*
 * Cache based flow processing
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
 * $Id: wlc_cfp.h 880874 2026-10-20 17:23:05Z $
 */

#ifndef _WLC_CFP_H_
#define _WLC_CFP_H_

#if !defined(DONGLEBUILD)
#include <linuxver.h>
#endif /* !defined(DONGLEBUILD) */
#if defined(BCM_PKTFWD)
#include <wl_pktfwd.h>
#endif /* BCM_PKTFWD */

#if defined(BCM_AWL)
#include <wl_awl.h>
#endif /* BCM_AWL */

/** Not applicable OSH for PKT macros */
#ifndef PKT_OSH_NA
#define PKT_OSH_NA                      NULL
#endif

#define WLC_CFP_NOOP                    do { /* noop */ } while (0)

/** debug prints */
#define WLC_CFP_ERROR(args)             printf args

#if defined(BCMDBG) || defined(WL_DP_DBG)
#define CFP_DUMP
#endif

/* Bit values for CFP_DEBUG_LEVEL to select debug output level */
#define CFP_DEBUG_NONE          0
#define CFP_DEBUG_ENABLE        1
#define CFP_TRACE_ENABLE        2
#define CFP_TX_TRACE_ENABLE     4
#define CFP_RX_TRACE_ENABLE     8

#ifdef CFP_DEBUG
/* By default, to turn on all debug output */
#define CFP_DEBUG_LEVEL (CFP_DEBUG_ENABLE | CFP_TRACE_ENABLE | \
			CFP_TX_TRACE_ENABLE | CFP_RX_TRACE_ENABLE)
#else
/* Disable all debug output */
#define CFP_DEBUG_LEVEL CFP_DEBUG_NONE
#endif

#if (CFP_DEBUG_LEVEL & CFP_DEBUG_ENABLE)
#define WLC_CFP_DEBUG(args)             printf args
#else
#define WLC_CFP_DEBUG(args)             WLC_CFP_NOOP
#endif
#if (CFP_DEBUG_LEVEL & CFP_TRACE_ENABLE)
#define WLC_CFP_TRACE(args)             printf args
#else
#define WLC_CFP_TRACE(args)             WLC_CFP_NOOP
#endif
#if (CFP_DEBUG_LEVEL & CFP_TX_TRACE_ENABLE)
#define WLC_CFP_TX_TRACE(args)          printf args
#else
#define WLC_CFP_TX_TRACE(args)          WLC_CFP_NOOP
#endif
#if (CFP_DEBUG_LEVEL & CFP_RX_TRACE_ENABLE)
#define WLC_CFP_RX_TRACE(args)          printf args
#else
#define WLC_CFP_RX_TRACE(args)          WLC_CFP_NOOP
#endif

/* data APIs */

/** CFP public module states */
struct wlc_cfp_info {
	bool _tcb;	/**< runtime enable check for Transmit Control Block */
	bool _rcb;	/**< runtime enable check for Recieve Control Block */
#if defined(WL_SPC) || defined(BCM_WKB)
#define SPC_TX_LAN	(1 << 0) /* SPC TX transformation enabled on LAN side (XBOW) */
#define SPC_RX_WLAN	(1 << 1) /* SPC RX transformation enabled on WLAN side */
#define SPC_MODE_ALL	(SPC_TX_LAN | SPC_RX_WLAN)
	uint8 _spc;	/**< runtime mode check for Single Packet Context aggregation */
#endif /* WL_SPC || BCM_WKB */
};

/** MACROs return the enab value for Transmit and Receive Control Blocks */
#define CFP_TCB_ENAB(cfp) (cfp)->_tcb
#define CFP_RCB_ENAB(cfp) (cfp)->_rcb
#if defined(WL_SPC) || defined(BCM_WKB)
#define CFP_SPC_TX_LAN(cfp)	((cfp)->_spc & SPC_TX_LAN)
#define CFP_SPC_RX(cfp)		((cfp)->_spc & SPC_RX_WLAN)
#define CFP_SPC_MODE(cfp)	(cfp)->_spc
#endif /* WL_SPC || BCM_WKB */

extern wlc_cfp_info_t* wlc_cfp_attach(wlc_info_t *wlc);
extern void wlc_cfp_detach(wlc_cfp_info_t *cfp_info);

/** SCB CFP state update changes */
extern void wlc_cfp_state_update(wlc_info_t *wlc);
extern void wlc_cfp_scb_state_upd(wlc_info_t *wlc, struct scb *scb);

/** Set TCB/RCB states */

/* Set TCB states */
extern void wlc_cfp_tcb_upd_cache_state(wlc_info_t *wlc, struct scb *scb, bool valid);
extern void wlc_cfp_tcb_upd_ini_state(wlc_info_t *wlc, struct scb *scb, int prio, bool valid);
extern void wlc_cfp_tcb_upd_pause_state(wlc_info_t *wlc, struct scb *scb, bool valid);
extern int wlc_cfp_tcb_cache_invalidate(wlc_info_t *wlc, int16 flowid);
extern bool wlc_cfp_tcb_is_EST(wlc_info_t *wlc, scb_t *scb, tx_flow_data_t *txflow);
extern bool wlc_cfp_tcb_is_ini_valid(wlc_info_t *wlc, struct scb *scb, uint8 prio);

extern void wlc_cfp_rxflow_init(rx_flow_data_t *rxflow);
extern void wlc_cfp_txflow_init(tx_flow_data_t *txflow);

/** Miscellaneous Wireless CFP helper functions for ingress device|bus layer. */

/** Check if CFP enabled for given ID. Fetch wireless tx packet exptime. */
#if defined(DONGLEBUILD)
extern bool wlc_cfp_tx_enabled(int cfp_unit, uint16 cfp_flowid, uint8 prio,
	uint32* cfp_exptime);
#else  /* ! DONGLEBUILD */
extern bool wlc_cfp_tx_enabled(int cfp_unit, uint16 cfp_flowid, uint8 prio);
extern bool wlc_cfp_tx_enabled_int(int cfp_unit, uint16 cfp_flowid, uint8 prio);
#endif /* ! DONGLEBUILD */

/** Prepare a CFP capable packet. */
extern void wlc_cfp_pkt_prepare(int cfp_unit, uint16 cfp_flowid, uint8 prio,
	void *pkt, uint32 cfp_exptime); /* Settup pkttag, OSH to/frm native, ... */
#if !defined(DONGLEBUILD) && (defined(BCM_PKTFWD) || defined(BCM_WKB_LITE))
/** Prepare pkttag and wlanext for CFP capable packet. */
extern void wlc_cfp_pkttag_ext_prepare(wlc_info_t * wlc, uint16 flowid, uint8 prio,
	wlc_pkttag_t * pkttag, struct wlan_ext * wlanext);
#endif /* !DONGLEBUILD && (BCM_PKTFWD || BCM_WKB_LITE) */

/** Wireless CFP capable transmit fastpath entry point */
#if defined(WLSPP_NIC)
extern void wlc_cfp_tx_sendup_nic(wlc_info_t *wlc, struct scb *scb, uint16 flowid, uint8 prio,
	void *pktlist_head, void *pktlist_tail, uint16 pkt_count, uint16 databuf_count);
extern void wlc_cfp_tx_sendup_pktfwd_sqs(int cfp_unit, uint16 cfp_flowid, uint8 prio,
	void *pktlist_head, void *pktlist_tail, uint16 pkt_count);
#endif /* WLSPP_NIC */
#if !defined(DONGLEBUILD) && defined(WLSQS)
extern void wlc_cfp_schedule_trigger(int cfp_unit);
#endif /* !DONGLEBUILD && WLSQS */
extern void wlc_cfp_tx_sendup(int cfp_unit, uint16 cfp_flowid, uint8 prio,
	void *pktlist_head, void *pktlist_tail, uint16 pkt_count);

extern bool wlc_cfp_capable(wlc_info_t* wlc, struct scb *scb, uint8 tid);
extern bool wlc_cfp_enable(wlc_info_t* wlc, struct scb *scb, uint8 tid);

/** CFP RX Exported Functions */
/* Handle a given packet if chainable, put on chain, otherwise process list and recv packet */
void wlc_cfp_rxframe(wlc_info_t *wlc, void* p);
/* Sendup Chained CFP packets, and unchained packet p if not NULL. */
extern void wlc_cfp_rx_sendup(wlc_info_t *wlc, void* p);

int wlc_cfp_scb_dump_id(wlc_cfp_info_t * cfp_info, uint16 flowid, struct bcmstrbuf *b);
#ifdef CFP_DUMP
extern int wlc_cfp_dump(void *ctx, struct bcmstrbuf *b);
extern void wlc_cfp_scb_qstats_dump_id(void *ctx, uint16 idx, struct bcmstrbuf *b);
extern  int wlc_cfp_scb_qstats_dump(void *ctx, struct bcmstrbuf *b);
#endif

typedef uint16 (*scb_qstats_fn)(void* ctx, uint16 flowid, uint8 prio);
extern void wlc_cfp_scb_qstats_dump_fmt(wlc_info_t *wlc, struct bcmstrbuf *b,
	uint16 flowid, char* stat_string, scb_qstats_fn stat_fn);
uint16 wlc_scb_cq_pkts(void* ctx, uint16 flowid, uint8 prio);
uint16 wlc_scb_fifo_pkts(void* ctx, uint16 flowid, uint8 prio);

#if defined(WL_SPC) || defined(BCM_WKB)
extern void *wlc_cfp_spc_count(wlc_info_t *wlc, void *pktlist_head, void *pktlist_tail,
		uint16 *pkt_cnt, uint16 *databuf_cnt, uint16 *process_len,
		struct scb *scb, uint8 tid, bool *cfp_tx);

/* External API: convert to PKTNEXT format without adjusting padding.
 * Callers that break up the AMSDU are responsible for removing its padding.
 */
extern uint8 wlc_cfp_spc_tx_detransform(wlc_info_t *wlc, void *pkt);

/* WLAN API: set deagg only when the caller will unlink the MSDUs into
 * separate packets; this also strips their AMSDU padding.
 */
extern uint8 wlc_cfp_spc_tx_detransform_ex(wlc_info_t *wlc, void *pkt, bool deagg);
#endif /* WL_SPC || BCM_WKB */

#if defined(BCM_SPC_RX) || defined(BCM_WKB)
extern void *wlc_cfp_spc_rx_detransform(wlc_info_t *wlc, void *pkt);
extern int wlc_cfp_spc_add_frag(wlc_info_t *wlc, void *head, void *frag);
extern void wlc_cfp_spc_rxsendup_cnt_upd(wlc_info_t *wlc, scb_t *scb, uint8 prio,
		bool spc_path, uint32 cnt);
#endif /* BCM_SPC_RX || BCM_WKB */

#endif  /* _WLC_CFP_H_ */
