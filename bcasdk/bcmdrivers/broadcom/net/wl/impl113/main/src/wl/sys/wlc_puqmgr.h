/*
 * +--------------------------------------------------------------------------+
 *
 *  WLAN protocol stack wrappers to PUQMGR Abstract Data Type.
 *  PUQMGR ADT must not be compromised by layouts of scb/cubbies or schedulers.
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
 * $Id: wlc_puqmgr.h 876773 2026-08-03 02:58:14Z $
 *
 * +--------------------------------------------------------------------------+
 */

#ifndef _wlc_puqmgr_h_
#define _wlc_puqmgr_h_

#include <wlc_types.h>

// Link Id 0 indicates Local link id
#define PUQMGR_LOCAL_LINKID              0

#define PUQMGR_IS_PUQ_STATIC(_puq_idx) \
	(((_puq_idx) <= TX_LAST_RESERVED_FIFO) || ((_puq_idx) == TX_MLO_PUQ_MGMT_FIFO))

struct wlc_puqmgr_info {
	wlc_info_t *wlc;         /* back-pointer to wlc, used for deallocation */
	puqmgr_t   *handle;      /* PUQ manager instance */
	union {
		uint8 u8;
		struct {
			uint8 hold_off_puq_swap : 1; /* hold off PUQ swapping allocation */
			uint8 rsvd              : 7;
		};
	} flags;

#if defined(WL_MLO)
	/* MLO PUQ sync timing and per-caller stats (maintained by wlc_puqmgr.c) */
	uint64		mlo_puq_sync_time;	/* cumulative sync time since last dump (us) */
	uint64		mlo_puq_sync_min_time;	/* minimum single sync duration (us) */
	uint64		mlo_puq_sync_max_time;	/* maximum single sync duration (us) */
	uint64		mlo_puq_sync_dump_time;	/* timestamp (us) of last dump call */
	uint32		mlo_puq_sync_cnt;	/* total sync invocation count since last dump */
#endif /* WL_MLO */
};

extern wlc_puqmgr_info_t * wlc_puqmgr_attach(wlc_info_t * wlc);
extern void                 wlc_puqmgr_detach(wlc_puqmgr_info_t * puqmgr_info);

extern void       wlc_puqmgr_hold_off_puq_swap(wlc_info_t * wlc, bool hold_off);
extern uint16     wlc_puqmgr_puq_index_get(wlc_info_t * wlc,
		struct scb * scb, uint8 prio, bool pcb_upd_defer, bool scb_ignore);
extern void       wlc_puqmgr_puq_index_init(wlc_info_t * wlc,
		struct scb * scb);

extern void       wlc_puqmgr_puq_free_all(wlc_info_t * wlc,
		struct scb * scb, bool force_free);

extern void       wlc_puqmgr_set_puq_active(wlc_info_t * wlc,
		uint16 puq_idx, bool active);
extern void       wlc_puqmgr_sta_bitmap(wlc_info_t * wlc,
		struct scb *scb, uint8 *fifo_bitmap, bool rpt_empty);
extern bool       wlc_puqmgr_puq_is_mgmt(wlc_info_t * wlc,
		struct scb *scb, uint8 prio);
extern bool       wlc_puqmgr_puq_index_is_mgmt(wlc_info_t * wlc, uint16 puq_idx);
extern bool       wlc_puqmgr_puq_is_alloc(wlc_info_t * wlc,
		struct scb *scb, uint8 prio);
extern bool       wlc_puqmgr_puq_index_is_alloc(wlc_info_t * wlc, uint16 puq_idx);
extern bool       wlc_puqmgr_skip_traffic_release(wlc_info_t *wlc,
		struct scb *scb, uint8 prio);
extern bool       wlc_puqmgr_is_traffic_release_allowed(wlc_info_t *wlc,
		struct scb *scb, uint8 prio, uint8 link_id, bool pcb_upd_defer);
extern void       wlc_puqmgr_taf_traffic_pull_complete(wlc_info_t *wlc, uint8 link_id);
extern bool       wlc_puqmgr_puq_traffic_sched_initiate(wlc_info_t *wlc,
		uint16 puq_idx, uint8 linkid);
extern bool       wlc_puqmgr_puq_traffic_sched_complete(wlc_info_t *wlc,
		uint16 puq_idx, uint8 linkid);
extern void       wlc_puqmgr_scb_traffic_sched_complete(wlc_info_t *wlc,
		struct scb *scb, uint8 prio, bool ignore_sqs_fetch);
extern void       wlc_puqmgr_update_puqlmidx(wlc_info_t *wlc, struct scb *scb);
extern void       wlc_puqmgr_check_puq_type_and_update(wlc_info_t *wlc,
		struct scb *scb, uint8 prio);
extern void       wlc_puqmgr_puq_get_scb_tid(wlc_info_t *wlc, uint16 puq_idx,
		scb_t **scb, uint8 *tid);
#ifdef WLTAB
extern void wlc_puqmgr_puq_tabs_done_cb_fn(void *arg, uint16 puq_idx, uint8 link_id);
extern void wlc_puqmgr_mlo_puq_set_orp(wlc_info_t *wlc, uint8 puq_idx);
#endif /* WLTAB */

#if defined(WL_MLO)
extern void wlc_puqmgr_update_mlo_sync_time(wlc_info_t *wlc, uint64 elapsed_us);
#endif /* WL_MLO */

#endif   /* _wlc_puqmgr_h_ */
