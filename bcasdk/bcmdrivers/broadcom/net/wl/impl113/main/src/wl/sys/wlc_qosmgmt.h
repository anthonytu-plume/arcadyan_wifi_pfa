/*
 * Qos Management module for Broadcom 802.11 Networking Adapter Device Drivers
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
 * $Id: wlc_qosmgmt.h 879450 2026-09-23 10:11:39Z $
 */

/* Header file for QosMap,
 * Mirrored Stream Classification Service (MSCS) and
 * Stream Classification Service (SCS)
 */

#ifndef _wlc_qosmgmt_h_
#define _wlc_qosmgmt_h_

#include <typedefs.h>
#include <wlc_types.h>
#include <bcmiov.h>
#include <802.1d.h>		/* NUMPRIO (= 8, TIDs 0-7) */

/*
 * Per-SCB, per-TID counters for "wl qosmgmt mpdu_stats".
 * Arrays are indexed by TID (0 .. NUMPRIO-1).
 */
struct wlc_mpdu_counters {
	uint32 mpdu_success[NUMPRIO];	/* MPDUs acked by peer, per TID */
	uint32 mpdu_fail[NUMPRIO];	/* MPDUs dropped after max retries, per TID */
};
typedef struct wlc_mpdu_counters wlc_mpdu_counters_t;

/*
 * Per-SCB, per-TID counters for "wl qosmgmt rts_stats".
 * Arrays are indexed by TID (0 .. NUMPRIO-1).
 */
struct wlc_rts_counters {
	uint32 rts_success[NUMPRIO];	/* RTS frames for which CTS received, per TID */
	uint32 rts_fail[NUMPRIO];	/* RTS frames for which no CTS received, per TID */
};
typedef struct wlc_rts_counters wlc_rts_counters_t;

#ifdef BCM_QOSMGMT_R4
#define WLC_LATENCY_HIST_MAX_BINS	8
typedef struct wlc_qm_latency_hist_cfg {
	uint32 bounds[WLC_LATENCY_HIST_MAX_BINS - 1];	/* upper bounds in ms */
	uint8  num_bins;	/* number of bins [2..8] */
} wlc_qm_latency_hist_cfg_t;

typedef struct qm_latency_per_tid {
	uint32 count;
	uint32 max;
	uint32 hist[WLC_LATENCY_HIST_MAX_BINS];
} qm_latency_per_tid_t;
#endif /* BCM_QOSMGMT_R4 */

extern wlc_mpdu_counters_t *wlc_mpdu_counters(struct wlc_info *, struct scb *);
extern wlc_rts_counters_t  *wlc_rts_counters(struct wlc_info *, struct scb *);

struct wlc_qosmgmt_info {
	wlc_info_t *wlc;		/* wlc handler */
	uint16 cfgh;			/* bsscfg cubby handler */
	uint16 scb_sec_handle;		/* scb cubby handle to retrieve data from scb */
	uint16 mpdu_scb_handle;		/* SCB cubby handle for wlc_mpdu_counters_t */
	uint16 rts_scb_handle;		/* SCB cubby handle for wlc_rts_counters_t */
#ifdef BCM_QOSMGMT_R4
	int latency_count;
	uint16 latency_scb_handle;		/* SCB cubby handle for latency_scb_cubby_t */
	wlc_qm_latency_hist_cfg_t latency_hist_cfg;	/* global latency histogram configuration */
#endif /* BCM_QOSMGMT_R4 */
	bcm_iov_parse_context_t *iov_parse_ctx;
};

/* attach/detach interface */
wlc_qosmgmt_info_t *wlc_qosmgmt_attach(wlc_info_t *wlc);
void wlc_qosmgmt_detach(wlc_qosmgmt_info_t *qosmgmt);

bool wlc_qosmgmt_capable(wlc_qosmgmt_info_t *qosmgmt, struct scb *scb, wl_qosmgmt_map_t flag);

void wlc_qosmgmt_process_action_frame(wlc_qosmgmt_info_t *qosmgmt, struct scb *scb,
	uint action_id, uint8 *body, int body_len);

bool wlc_is_qosmgmt_frame(wlc_qosmgmt_info_t *qosmgmt, uint action_category,
	uint8 *body, int body_len);

void wlc_qosmgmt_process_extcap_ie(wlc_qosmgmt_info_t *qosmgmt, bcm_tlv_t *ie, struct scb *scb);

void wlc_qosmgmt_process_vs_ie(wlc_qosmgmt_info_t *qosmgmt, struct scb *scb,
	void *body, int body_len);

bool wlc_qosmgmt_asr_enabled(wlc_qosmgmt_info_t *qosmgmt, wlc_bsscfg_t *bsscfg);
bool wlc_qosmgmt_scs_qoschar_enabled(wlc_qosmgmt_info_t *qosmgmt, wlc_bsscfg_t *bsscfg);

#ifdef BCM_QOSMGMT_R4
qm_latency_per_tid_t* wlc_qosmgmt_latency_alloc_auto(wlc_info_t *wlc, struct scb *scb, uint8 t);
void wlc_qosmgmt_latency_update_stats(wlc_info_t *wlc, qm_latency_per_tid_t *tid_stats,
	uint32 umac_delay, uint32 num_pkts);
#endif /* BCM_QOSMGMT_R4 */

#endif /* _wlc_qosmgmt_h_ */
