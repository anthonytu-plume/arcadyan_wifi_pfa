/*
 * PCIEDEV SQS module structures and macro definitions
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
 * $Id: pciedev_sqs.h 857120 2025-06-11 05:42:40Z $
 */

#ifndef _pciedev_sqs_h__
#define _pciedev_sqs_h__

#include <typedefs.h>
#include <osl.h>
#include <pciedev_priv.h>

#define	MSGBUF_SQS_Q(flow_ring)			((flow_ring)->sqs_q)

#define	MSGBUF_SQS_CLIENT(flow_ring, cid)	(MSGBUF_SQS_Q(flow_ring).client[cid])

#define MSGBUF_V_PKTS(flow_ring)		(MSGBUF_SQS_Q(flow_ring).v_pkts)
#define MSGBUF_V_PKTS_MAX(flow_ring)		(MSGBUF_SQS_Q(flow_ring).v_pkts_max)
#define MSGBUF_V2R_SUPPRESS(flow_ring)		(MSGBUF_SQS_Q(flow_ring).v2r_suppress)
#define MSGBUF_CUM_PKTS(flow_ring)		(MSGBUF_SQS_Q(flow_ring).cum_pkts)
#define MSGBUF_REWIND_CNT(flow_ring)		(MSGBUF_SQS_Q(flow_ring).rewind_cnt)
#define MSGBUF_BQTRIM_CNT(flow_ring)		(MSGBUF_SQS_Q(flow_ring).bq_trim_cnt)

#define MSGBUF_SPP_SCHED(flow_ring)		(msgbuf_sqs_spp_pkts_sched(flow_ring))
#define MSGBUF_SPP_UNSCHED(flow_ring)		(MSGBUF_SQS_CLIENT(flow_ring, \
						SQS_CLIENT_UNSCHEDULED).spp_pkts)
#define MSGBUF_CLIENT_SPP_PKTS(flow_ring, cid)	(MSGBUF_SQS_CLIENT(flow_ring, cid).spp_pkts)
#define MSGBUF_SPP_PKTS(flow_ring)		((MSGBUF_SPP_SCHED(flow_ring)) + \
						(MSGBUF_SPP_UNSCHED(flow_ring)))

#define MSGBUF_V2R_SCHED(flow_ring)		(msgbuf_sqs_v2r_pkts_sched(flow_ring))
#define MSGBUF_V2R_UNSCHED(flow_ring)		(MSGBUF_SQS_CLIENT(flow_ring, \
						SQS_CLIENT_UNSCHEDULED).v2r_pkts)
#define MSGBUF_CLIENT_V2R_PKTS(flow_ring, cid)	(MSGBUF_SQS_CLIENT(flow_ring, cid).v2r_pkts)
#define MSGBUF_V2R_PKTS(flow_ring)		(MSGBUF_V2R_SCHED(flow_ring) + \
						MSGBUF_V2R_UNSCHED(flow_ring) + \
						MSGBUF_V2R_SUPPRESS(flow_ring))
#define PCIEDEV_SQS_CNTRS(bus)		((sqs_info_t*)wlc_sqs_get_glbl_cntrs(bus->wlc_ctx))
#define PCIEDEV_SQS_V_PKTS(bus)		(PCIEDEV_SQS_CNTRS(bus)->v_pkts)
#define PCIEDEV_SQS_V2R_SUPPRESS(bus)	(PCIEDEV_SQS_CNTRS(bus)->v2r_suppress)
#define PCIEDEV_SQS_DUMP_TS(bus)	(PCIEDEV_SQS_CNTRS(bus)->dump_ts)
/* sqs client */
#define	PCIEDEV_SQS_CLIENT(bus, cid)		(PCIEDEV_SQS_CNTRS(bus)->client[cid])

#define PCIEDEV_SQS_CLIENT_SVC_CNT(bus, cid)	(PCIEDEV_SQS_CLIENT(bus, cid).svc_cnt)
#define PCIEDEV_SQS_CLIENT_SPP_PKTS(bus, cid)	(PCIEDEV_SQS_CLIENT(bus, cid).spp_pkts)
#define PCIEDEV_SQS_CLIENT_V2R_PKTS(bus, cid) (PCIEDEV_SQS_CLIENT(bus, cid).v2r_pkts)

#define PCIEDEV_SQS_V2R_PKTS(bus) (wlc_sqs_v2r_pkts(bus->wlc_ctx, SQS_CLIENT_ALL))

/* Per flow counters */
void pciedev_sqs_msgbuf_stats_init(void* ctx, uint16 ringid);
void pciedev_sqs_msgbuf_q_reset(struct dngl_bus *pciedev, flowring_t* flow_ring);
void pciedev_sqs_msgbuf_deinit(void* ctx, flowring_t* flow_ring);

#ifdef WLSPP
void pciedev_sqs_msgbuf_spp_enqueue(void* ctx, uint16 ringid, uint16 pkt_cnt, uint8 sqs_client);
void pciedev_sqs_msgbuf_spp_rewind(void* ctx, uint16 ringid, uint16 pkt_cnt,
		uint8 sqs_client, bool bq_trim);
#endif

void pciedev_sqs_msgbuf_v2r_enqueue(void* ctx, uint16 ringid, uint16 pkt_cnt, bool unsched_req);
void pciedev_sqs_msgbuf_v2r_dequeue(void* ctx, uint16 ringid, uint16 pkt_cnt, bool unsched_req);
void pciedev_sqs_msgbuf_v_pkts_rewind(void* ctx, uint16 ringid, uint16 pkt_cnt);
void pciedev_sqs_msgbuf_v_pkts_delete(void* ctx, uint16 ringid, uint16 pkt_cnt);
void pciedev_sqs_msgbuf_v_pkts_enqueue(void* ctx, uint16 ringid, uint16 pkt_cnt);
uint32 msgbuf_sqs_spp_pkts_sched(flowring_t* flow_ring);
uint32 msgbuf_sqs_v2r_pkts_sched(flowring_t* flow_ring);
#endif /* _pciedev_sqs_h__ */
