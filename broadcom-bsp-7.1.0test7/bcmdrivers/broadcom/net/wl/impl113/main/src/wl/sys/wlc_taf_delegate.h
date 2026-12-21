/*
 * This file declares the external API to the TAF Delegate module.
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
 * $Id: wlc_taf_delegate.h 879349 2026-09-21 08:19:32Z $
 */

#ifndef _WLC_TAF_DELEGATE_H_
#define _WLC_TAF_DELEGATE_H_

/***************************************************************************************************
 *
 * This header file contains delegate specific declarations, for use exclusively from within TAF.
 */
#if !defined(TAF_MODULE)
#error This header file is intended for taf/delegate internal use. Do not include it from your code.
#endif

#if defined(WLTAF_DELEGATE)
#define TAF_DELEGATE_SCB_FLOWID_INVALID 0
#if TAF_ENABLE_DELEGATE

typedef struct wlc_taf_delegate_info wlc_taf_delegate_info_t;
/*
 * delegate traffic info, used for sync/async requests as well as cache.
 */
typedef struct {
	uint16	level1;	/* level 1 traffic */
	uint16	level2;	/* level 2 traffic */
	uint16	pktsize;	/* current mean packet size */
	uint8	aggsf;	/* current aggsf */
} taf_delegate_traffic_info_t;

/*
 * Sync requests.
 */

/*
 * Enable or disable the delegate traffic source for (scb, tid) on all active AAPs for that scb.
 */
int wlc_taf_delegate_map_update_ts(wlc_taf_info_t *taf_info, scb_t *scb, uint8 tid,
		taf_source_type_t s_idx, taf_link_state_t state);

/*
 * Trigger a TAB release on all AAPs.
 */
int wlc_taf_delegate_map_trigger_aap_release(wlc_taf_info_t *taf_info);

#if TAF_ENABLE_HIGHPRIO
/*
 * Trigger a TAB release on all AAPs.
 */
int wlc_taf_delegate_map_notify_aap_highp(wlc_taf_info_t *taf_info);
#endif

/*
 * Check whether the peer at the end of the rpc handle responds.
 */
int wlc_taf_delegate_ping(wlc_taf_delegate_info_t *tdi, mlo_link_id_t peer);

/*
 * AAP: Request traffic information (level1, level2, etc) for a single (scb,tid) flow from the MAP.
 */
int wlc_taf_delegate_aap_get_map_traffic(wlc_taf_delegate_info_t *tdi, struct scb *scb, uint8 tid,
		taf_delegate_traffic_info_t *ret_traffic);

/*
 * AAP: Request release of a number of packets.
 */
int wlc_taf_delegate_aap_send_release_request(wlc_taf_delegate_info_t *tdi, struct scb *scb,
		uint8 tid, uint16 *count);

/*
 * AAP: Send an EOPS request to the MAP, indicating the end of our pull set.
 */
int wlc_taf_delegate_aap_send_eops_request(wlc_taf_delegate_info_t *tdi);

/*
 * MAP: Send an EOPS response to an AAP.
 */
int wlc_taf_delegate_map_send_eops_response(wlc_taf_delegate_info_t *tdli, mlo_link_id_t link_id);

/*
 * MAP: Send memory addresses to an AAP.
 */
int BCMFASTPATH
wlc_taf_delegate_map_send_memory(wlc_taf_delegate_info_t *tdi, mlo_link_id_t link_id);

/*
 * MAP: Propagate data block status to all AAPs
 */
int wlc_taf_delegate_map_propagate_data_block(wlc_taf_info_t *taf_info, bool blocked);

/*
 * MAP: Send a flow control (suspend/resume) message to a single AAP.
 */
int wlc_taf_delegate_map_send_flow_control(wlc_taf_delegate_info_t *tdi, mlo_link_id_t link_id,
	scb_t *scb, uint tid, bool l1_flow, bool suspend);

/*
 * TAF iovar integration
 */
int wlc_taf_delegate_command(wlc_info_t *wlc, bcmstrbuf_t *b, char *cmd);

/*
 * Delegate dump function integration into TAF
 */
int wlc_taf_delegate_dump(wlc_taf_delegate_info_t *tdi, struct bcmstrbuf *b, bool clear);

/*
 * attach/detach functions.
 *
 */
wlc_taf_delegate_info_t * BCMATTACHFN(wlc_taf_delegate_attach)(wlc_taf_info_t *taf_info);

void BCMATTACHFN(wlc_taf_delegate_detach)(wlc_taf_delegate_info_t *tdi);

/*
 * Test whether the taf delegate is enabled.
 */
int wlc_taf_delegate_is_enabled(wlc_info_t *wlc);

/*
 * Enable or disable the AAP side level 2 traffic source for (scb, tid).
 */
int wlc_taf_delegate_aap_update_ts_l2(wlc_taf_info_t *taf_info, scb_t *scb, int tid, bool enable);

/*
 * Update MAP flowid on AAP side for delegate MLC interactions for (scb).
 */
int wlc_taf_delegate_aap_update_scb_map_flowid(wlc_taf_info_t *taf_info,
	taf_scb_cubby_t* scb_taf, uint16 map_flowid, uint16 map_maxflows);

/*
 * Get and optionally clear the accumulated mlc wait time (spinwait time for sending sync messages)
 */
uint32 wlc_taf_delegate_get_mlc_wait_time(wlc_taf_delegate_info_t *tdi, bool clear);

/*
 * RPC reconfiguration when MAP role migration is triggered
 */
int wlc_taf_delegate_rpc_reconfig(wlc_taf_info_t *taf_info, mlo_link_id_t new_mlo_unit);

/*
 * Reset remote_sched_inflight when MLO active link update
 */
void wlc_taf_delegate_reset_remote_sched_inflight(wlc_taf_info_t *taf_info);

/*
 * Get address of current traffic information for a given scb and tid (valid on both MAP and AAPs).
 */
taf_delegate_traffic_info_t *wlc_taf_delegate_database_entry(wlc_taf_delegate_info_t *tdi,
	uint16 map_flow_id, uint8 tid);

/*
 * Update a single flow in the taf delegate database. MAP only, no-op on AAP.
 */
int wlc_taf_delegate_database_update_flow(wlc_taf_delegate_info_t *tdi, uint16 flowid, uint8 tid);

/*
 * Update only the L2 counts for a single flow in the taf delegate database. MAP only, no-op on AAP.
 */
int wlc_taf_delegate_database_update_flow_l2(wlc_taf_delegate_info_t *tdi, uint16 flowid, uint8 tid,
		uint32 l2_packet_count);
/*
 * Clean up flows when an scb disappears. MAP and AAP.
 */
int wlc_taf_delegate_cleanup_flows(wlc_taf_info_t *taf_info, taf_scb_cubby_t *scb_taf);

/*
 * Update all flows for a given scb (on the MAP), and send a cross-trigger to all AAPs.
 */
int wlc_taf_delegate_database_sync_scb_flows(wlc_taf_info_t *taf_info, scb_t *scb);

#if TAF_ENABLE_HIGHPRIO
void wlc_taf_delegate_reset_remote_sched_hpp_inflight(wlc_taf_info_t *taf_info);
#endif /* TAF_ENABLE_HIGHPRIO */
#endif /* TAF_ENABLE_DELEGATE */

#endif /* WLTAF_DELEGATE */

#endif /* _WLC_TAF_DELEGATE_H_ */
