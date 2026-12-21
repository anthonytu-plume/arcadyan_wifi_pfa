/*
 * WL MSGBUF SQS module structures and macro definitions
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
 * $Id: wl_sqs.h 879349 2026-09-21 08:19:32Z $
 */
#if !defined(_wl_sqs_h_)
#define _wl_sqs_h_

#define	WL_MSGBUF_FLOWRING_SQS_CLIENT(_flowring_, _cid_) \
	(WL_MSGBUF_FLOWRING_SQS_Q(_flowring_)->client[_cid_])

#define WL_MSGBUF_FLOWRING_V_PKTS(_flowring_) \
	(WL_MSGBUF_FLOWRING_SQS_Q(_flowring_)->v_pkts)

#define WL_MSGBUF_FLOWRING_V_PKTS_MAX(_flowring_) \
	(WL_MSGBUF_FLOWRING_SQS_Q(_flowring_)->v_pkts_max)

#define WL_MSGBUF_FLOWRING_V2R_SUPPRESS(_flowring_) \
	(WL_MSGBUF_FLOWRING_SQS_Q(_flowring_)->v2r_suppress)

#define WL_MSGBUF_FLOWRING_CUM_PKTS(_flowring_) \
	(WL_MSGBUF_FLOWRING_SQS_Q(_flowring_)->cum_pkts)

#define WL_MSGBUF_FLOWRING_REWIND_CNT(_flowring_) \
	(WL_MSGBUF_FLOWRING_SQS_Q(_flowring_)->rewind_cnt)

#define WL_MSGBUF_FLOWRING_BQTRIM_CNT(_flowring_) \
	(WL_MSGBUF_FLOWRING_SQS_Q(_flowring_)->bq_trim_cnt)

#define WL_MSGBUF_FLOWRING_CLIENT_SPP_PKTS(_flowring_, _cid_) \
	(WL_MSGBUF_FLOWRING_SQS_CLIENT(_flowring_, _cid_).spp_pkts)

#define WL_MSGBUF_FLOWRING_SPP_SCHED(_flowring_) \
	(msgbuf_sqs_spp_pkts_sched(_flowring_))

#define WL_MSGBUF_FLOWRING_SPP_UNSCHED(_flowring_) \
	(WL_MSGBUF_FLOWRING_CLIENT_SPP_PKTS(_flowring_, SQS_CLIENT_UNSCHEDULED))

#define WL_MSGBUF_FLOWRING_SPP_PKTS(_flowring_) \
	((WL_MSGBUF_FLOWRING_SPP_SCHED(_flowring_)) + \
	(WL_MSGBUF_FLOWRING_SPP_UNSCHED(_flowring_)))

#define WL_MSGBUF_FLOWRING_CLIENT_V2R_PKTS(_flowring_, _cid_) \
	(WL_MSGBUF_FLOWRING_SQS_CLIENT(_flowring_, _cid_).v2r_pkts)

#define WL_MSGBUF_FLOWRING_V2R_SCHED(_flowring_) \
	(msgbuf_sqs_v2r_pkts_sched(_flowring_))

#define WL_MSGBUF_FLOWRING_V2R_UNSCHED(_flowring_) \
	(WL_MSGBUF_FLOWRING_CLIENT_V2R_PKTS(_flowring_, SQS_CLIENT_UNSCHEDULED))

#define WL_MSGBUF_FLOWRING_V2R_PKTS(_flowring_) \
	(WL_MSGBUF_FLOWRING_V2R_SCHED(_flowring_) + \
	WL_MSGBUF_FLOWRING_V2R_UNSCHED(_flowring_) + \
	WL_MSGBUF_FLOWRING_V2R_SUPPRESS(_flowring_))

#define WL_SQS_CNTRS(_wl_)                  ((sqs_info_t *)wlc_sqs_get_glbl_cntrs((_wl_)->wlc))
#define WL_SQS_V_PKTS(_wl_)                 WL_SQS_CNTRS(_wl_)->v_pkts
#define WL_SQS_V2R_SUPPRESS(_wl_)           WL_SQS_CNTRS(_wl_)->v2r_suppress
#define WL_SQS_DUMP_TS(_wl_)                WL_SQS_CNTRS(_wl_)->dump_ts
/* sqs client */
#define	WL_SQS_CLIENT(_wl_, _cid_)          (WL_SQS_CNTRS(_wl_)->client[(_cid_)])

#define WL_SQS_CLIENT_SVC_CNT(_wl_, _cid_)  (WL_SQS_CLIENT(_wl_, _cid_).svc_cnt)
#define WL_SQS_CLIENT_SPP_PKTS(_wl_, _cid_) (WL_SQS_CLIENT(_wl_, _cid_).spp_pkts)
#define WL_SQS_CLIENT_V2R_PKTS(_wl_, _cid_) (WL_SQS_CLIENT(_wl_, _cid_).v2r_pkts)

#define WL_SQS_V2R_PKTS(_wl_) (wlc_sqs_v2r_pkts((_wl_)->wlc, SQS_CLIENT_ALL))

extern uint32 msgbuf_sqs_spp_pkts_sched(void *msgbuf_flowring);
extern uint32 msgbuf_sqs_v2r_pkts_sched(void *msgbuf_flowring);

extern uint16 wl_msgbuf_sqs_v_pkts(void *ctx, uint16 flowid);
extern uint16 wl_msgbuf_sqs_spp_sched(void *ctx, uint16 flowid);
extern uint16 wl_msgbuf_sqs_spp_unsched(void *ctx, uint16 flowid);
extern uint16 wl_msgbuf_sqs_client_spp_pkts(void *ctx, uint16 flowid,
	uint8 sqs_client);
extern uint16 wl_msgbuf_sqs_spp_pkts(void *ctx, uint16 flowid);
extern uint16 wl_msgbuf_sqs_v2r_sched(void *ctx, uint16 flowid);
extern uint16 wl_msgbuf_sqs_v2r_unsched(void *ctx, uint16 flowid);
extern uint16 wl_msgbuf_sqs_v2r_suppress(void *ctx, uint16 flowid);
extern uint16 wl_msgbuf_sqs_client_v2r_pkts(void *ctx, uint16 flowid,
	uint8 sqs_client);
extern uint16 wl_msgbuf_sqs_v2r_pkts(void *ctx, uint16 flowid);

#if defined(SQS_DBG)
extern uint16 wl_msgbuf_sqs_v_pkts_max(void *ctx, uint16 flowid);
extern uint32 wl_msgbuf_sqs_cum_pkts(void *ctx, uint16 flowid);
extern uint32 wl_msgbuf_sqs_rewind_cnt(void *ctx, uint16 flowid);
extern uint32 wl_msgbuf_sqs_bq_trim_cnt(void *ctx, uint16 flowid);
#endif /* SQS_DBG */

#if defined(WLSPP)
extern void wl_sqs_msgbuf_spp_rewind(void *ctx, uint16 flowid, uint16 pkt_cnt,
	uint8 sqs_client, bool bq_trim);
extern void wl_sqs_msgbuf_spp_enqueue(void *ctx, uint16 flowid, uint16 pkt_cnt,
	uint8 sqs_client);
#endif /* WLSPP */

extern void wl_sqs_msgbuf_v2r_enqueue(void *ctx, uint16 flowid, uint16 pkt_cnt,
	uint8 sqs_client);
extern void wl_sqs_msgbuf_v2r_dequeue(void *ctx, uint16 flowid, uint16 pkt_cnt,
	uint8 sqs_client);
extern void wl_sqs_msgbuf_v_pkts_rewind(void *ctx, uint16 flowid, uint16 pkt_cnt);
extern void wl_sqs_msgbuf_v_pkts_delete(void *ctx, uint16 flowid, uint16 pkt_cnt);
extern void wl_sqs_msgbuf_v_pkts_enqueue(void *ctx, uint16 flowid, uint16 pkt_cnt);
extern void wl_sqs_msgbuf_stats_init(void *ctx, uint16 flowid);
extern void wl_sqs_msgbuf_q_reset(void *ctx, void *msgbuf_flowring);
extern void wl_sqs_msgbuf_deinit(void *ctx, void *msgbuf_flowring);
extern void sqs_vpkts_rewind(void *ctx, uint16 flowid, uint16 count);
extern bool sqs_flowring_active(void *ctx, uint16 flowid);
#if defined(HWSPC_TXPOST_BUILD)
extern uint16 sqs_v2r_request_hwspc(void *ctx, uint8 trans, uint16 flowid,
	uint16 v2r_request, uint32 sqs_client);
#endif /* HWSPC_TXPOST_BUILD */
#if defined(WL_FWSPC)
extern uint16 sqs_v2r_request_fwspc(void *ctx, uint8 trans, uint16 flowid,
	uint16 v2r_request, uint32 sqs_client);
#endif /* WL_FWSPC */
extern uint16 sqs_v2r_request(void *ctx, uint16 flowid, uint16 v2r_request,
	uint8 sqs_client, bool enq_head);
extern int sqs_fetch_packets_force(void *ctx, void *msgbuf_flowring);
extern void wl_sqs_msgbuf_stride_resume(void *ctx);
extern void wl_sqs_v2r_dequeue(void *ctx, uint16 flowid,
	uint16 pkt_count, bool taf_release, uint8 sqs_client);
extern void wl_sqs_msgbuf_update_rdptr(void *ctx, uint16 flowid, uint16 nitems);
extern uint16 wl_sqs_msgbuf_data_cancel(void* ctx, uint16 flowid,
	bool relinquish, uint32 rewind_cnt);
extern void wl_sqs_msgbuf_txpost_sendup_block(void *ctx, bool block);
extern bool wl_sqs_msgbuf_txpost_sendup_is_blocked(void *ctx);
extern int wl_sqs_vpkts_dump(struct wl_info *wl, uint16 scb_flowid, struct bcmstrbuf *buf);
#endif /* ! _wl_sqs_h_ */
