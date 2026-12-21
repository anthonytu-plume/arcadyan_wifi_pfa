/*
 * Single stage Queuing and Scheduling module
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
 * $Id: pciedev_sqs.c 880652 2026-10-15 10:04:48Z $
 */
#if defined(WLTAF) && (defined(BCMDBG) || defined(TAF_USE_EVENT_LOG))
#define TAF_DEBUG_VERBOSE
#endif

#include <typedefs.h>
#include <osl.h>
#include <d11_cfg.h>
#include <pciedev_dmaindices.h>
#include <pciedev_priv.h>
#include <pciedev_ctrlflow.h>
#include <pciedev_txflow.h>
#include <pciedev.h>
#include <pciedev_dbg.h>
#include <pciedev_sqs.h>
#include <bcm_buzzz.h>
#include <bcmutils.h>
#include <msgtrace.h>
#include <dngl_msgtrace.h>
#include <hwa_lib.h>
#include <wlc_cfg.h>

#define PCIEDEV_SQS_PRINT			printf
#define PCIEDEV_SQS_BPRINT(b, fmt, ...) ((b) ? \
	bcm_bprintf(b, fmt, ##__VA_ARGS__) : \
	PCIEDEV_SQS_PRINT(fmt, ##__VA_ARGS__))

#define PCIEDEV_SQS_NOOP                    do { /* noop */ } while (0)

/** debug prints */
#define PCIEDEV_SQS_ERROR(args)		printf args
#define PCIEDEV_SQS_DEBUG(args)		PCIEDEV_SQS_NOOP
#define FLOW_RING_DUMP(flow_ring, str)	PCIEDEV_SQS_DEBUG(("%s  : ringid %d v_pkts %d " \
		"spp_sched %d spp_unsched %d v2r_sched %d " \
		"v2r_unsched %d v2r suppress  %d\n",  str, flow_ring->cmn.ringid,  \
		MSGBUF_V_PKTS(flow_ring), MSGBUF_SPP_SCHED(flow_ring),  \
		MSGBUF_SPP_UNSCHED(flow_ring), MSGBUF_V2R_SCHED(flow_ring), \
		MSGBUF_V2R_UNSCHED(flow_ring), \
		MSGBUF_V2R_SUPPRESS(flow_ring)));

#if defined(BCMDBG)
static bool pciedev_fetch_pend_is_sane(void* ctx, uint16 ringid, uint16 cnt);
#endif

inline uint32
msgbuf_sqs_spp_pkts_sched(flowring_t* flow_ring)
{
	uint32 tot = 0;
	uint8  sqs_client;
	FOREACH_SQS_SCHED_CLIENT(sqs_client) {
		tot += (MSGBUF_SQS_CLIENT(flow_ring, sqs_client).spp_pkts);
	}
	return tot;
}

inline uint32
msgbuf_sqs_v2r_pkts_sched(flowring_t* flow_ring)
{
	uint32 tot = 0;
	uint8  sqs_client;
	FOREACH_SQS_SCHED_CLIENT(sqs_client) {
		tot += (MSGBUF_SQS_CLIENT(flow_ring, sqs_client).v2r_pkts);
	}
	return tot;
}

uint16
pciedev_msgbuf_sqs_v_pkts(void* ctx, uint16 ringid)
{
	struct dngl_bus * pciedev = (struct dngl_bus *)ctx;
	flowring_t *flow_ring = pciedev->h2d_submitring_ptr[ringid];

	ASSERT(flow_ring);
	return MSGBUF_V_PKTS(flow_ring);
}

uint16
pciedev_msgbuf_sqs_spp_sched(void* ctx, uint16 ringid)
{
	struct dngl_bus * pciedev = (struct dngl_bus *)ctx;
	flowring_t *flow_ring = pciedev->h2d_submitring_ptr[ringid];

	ASSERT(flow_ring);
	return MSGBUF_SPP_SCHED(flow_ring);
}

uint16
pciedev_msgbuf_sqs_spp_unsched(void* ctx, uint16 ringid)
{
	struct dngl_bus * pciedev = (struct dngl_bus *)ctx;
	flowring_t *flow_ring = pciedev->h2d_submitring_ptr[ringid];

	ASSERT(flow_ring);
	return MSGBUF_SPP_UNSCHED(flow_ring);
}

uint16
pciedev_msgbuf_sqs_client_spp_pkts(void* ctx, uint16 ringid, uint8 sqs_client)
{
	struct dngl_bus * pciedev = (struct dngl_bus *)ctx;
	flowring_t *flow_ring = pciedev->h2d_submitring_ptr[ringid];

	ASSERT(flow_ring);
	return MSGBUF_CLIENT_SPP_PKTS(flow_ring, sqs_client);
}

uint16
pciedev_msgbuf_sqs_spp_pkts(void* ctx, uint16 ringid)
{
	struct dngl_bus * pciedev = (struct dngl_bus *)ctx;
	flowring_t *flow_ring = pciedev->h2d_submitring_ptr[ringid];

	ASSERT(flow_ring);
	return MSGBUF_SPP_PKTS(flow_ring);
}

uint16
pciedev_msgbuf_sqs_v2r_sched(void* ctx, uint16 ringid)
{
	struct dngl_bus * pciedev = (struct dngl_bus *)ctx;
	flowring_t *flow_ring = pciedev->h2d_submitring_ptr[ringid];

	ASSERT(flow_ring);
	return MSGBUF_V2R_SCHED(flow_ring);
}

uint16
pciedev_msgbuf_sqs_v2r_unsched(void* ctx, uint16 ringid)
{
	struct dngl_bus * pciedev = (struct dngl_bus *)ctx;
	flowring_t *flow_ring = pciedev->h2d_submitring_ptr[ringid];

	ASSERT(flow_ring);
	return MSGBUF_V2R_UNSCHED(flow_ring);
}

uint16
pciedev_msgbuf_sqs_v2r_suppress(void* ctx, uint16 ringid)
{
	struct dngl_bus * pciedev = (struct dngl_bus *)ctx;
	flowring_t *flow_ring = pciedev->h2d_submitring_ptr[ringid];

	ASSERT(flow_ring);
	return MSGBUF_V2R_SUPPRESS(flow_ring);
}

uint16
pciedev_msgbuf_sqs_client_v2r_pkts(void* ctx, uint16 ringid, uint8 sqs_client)
{
	struct dngl_bus * pciedev = (struct dngl_bus *)ctx;
	flowring_t *flow_ring = pciedev->h2d_submitring_ptr[ringid];

	ASSERT(flow_ring);
	return MSGBUF_CLIENT_V2R_PKTS(flow_ring, sqs_client);
}

uint16
pciedev_msgbuf_sqs_v2r_pkts(void* ctx, uint16 ringid)
{
	struct dngl_bus * pciedev = (struct dngl_bus *)ctx;
	flowring_t *flow_ring = pciedev->h2d_submitring_ptr[ringid];

	ASSERT(flow_ring);
	return MSGBUF_V2R_PKTS(flow_ring);
}

#ifdef PCIEDEV_SQS_DBG
uint16
pciedev_msgbuf_sqs_v_pkts_max(void* ctx, uint16 ringid)
{
	struct dngl_bus * pciedev = (struct dngl_bus *)ctx;
	flowring_t *flow_ring = pciedev->h2d_submitring_ptr[ringid];

	ASSERT(flow_ring);
	return MSGBUF_V_PKTS_MAX(flow_ring);
}

uint32
pciedev_msgbuf_sqs_cum_pkts(void* ctx, uint16 ringid)
{
	struct dngl_bus * pciedev = (struct dngl_bus *)ctx;
	flowring_t *flow_ring = pciedev->h2d_submitring_ptr[ringid];

	ASSERT(flow_ring);
	return MSGBUF_CUM_PKTS(flow_ring);
}

uint32
pciedev_msgbuf_sqs_rewind_cnt(void* ctx, uint16 ringid)
{
	struct dngl_bus * pciedev = (struct dngl_bus *)ctx;
	flowring_t *flow_ring = pciedev->h2d_submitring_ptr[ringid];

	ASSERT(flow_ring);
	return MSGBUF_REWIND_CNT(flow_ring);
}

uint32
pciedev_msgbuf_sqs_bq_trim_cnt(void* ctx, uint16 ringid)
{
	struct dngl_bus * pciedev = (struct dngl_bus *)ctx;
	flowring_t *flow_ring = pciedev->h2d_submitring_ptr[ringid];

	ASSERT(flow_ring);
	return MSGBUF_BQTRIM_CNT(flow_ring);
}
#endif /* PCIEDEV_SQS_DBG */

#ifdef WLSPP
void
pciedev_sqs_msgbuf_spp_rewind(void* ctx, uint16 ringid, uint16 pkt_cnt,
		uint8 sqs_client, bool bq_trim)
{
	struct dngl_bus * pciedev = (struct dngl_bus *)ctx;
	flowring_t *flow_ring;

	/* Retrieve Flow ring ptr */
	flow_ring = pciedev->h2d_submitring_ptr[ringid];
	ASSERT(flow_ring);

	/* Decrement spp pend count */
	ASSERT(PCIEDEV_SQS_CLIENT_SPP_PKTS(pciedev, sqs_client) 	>= pkt_cnt);
	ASSERT(MSGBUF_CLIENT_SPP_PKTS(flow_ring, sqs_client) 		>= pkt_cnt);
	PCIEDEV_SQS_CLIENT_SPP_PKTS(pciedev, sqs_client)		-= pkt_cnt;
	MSGBUF_CLIENT_SPP_PKTS(flow_ring, sqs_client)			-= pkt_cnt;

	if (!bq_trim) {
		/* Increment V pkts count */
		MSGBUF_V_PKTS(flow_ring)	+= pkt_cnt;
		PCIEDEV_SQS_V_PKTS(pciedev)	+= pkt_cnt;
#ifdef PCIEDEV_SQS_DBG
		/* Stats */
		MSGBUF_REWIND_CNT(flow_ring)	+= pkt_cnt;
#endif
	}

	FLOW_RING_DUMP(flow_ring, "spp_rewind");
#ifdef PCIEDEV_SQS_DBG
	pciedev_vpkts_audit(pciedev, __FUNCTION__, ringid);
#endif
}

void
pciedev_sqs_msgbuf_spp_enqueue(void* ctx, uint16 ringid, uint16 pkt_cnt, uint8 sqs_client)
{
	struct dngl_bus * pciedev = (struct dngl_bus *)ctx;
	flowring_t *flow_ring;

	/* Retrieve Flow ring ptr */
	flow_ring = pciedev->h2d_submitring_ptr[ringid];
	ASSERT(flow_ring);

	/* Sanity check for the virtual packets */
	ASSERT(PCIEDEV_SQS_V_PKTS(pciedev) >= pkt_cnt);
	ASSERT(MSGBUF_V_PKTS(flow_ring) >= pkt_cnt);

	/* Decrement virtual pkt count */
	MSGBUF_V_PKTS(flow_ring)	-= pkt_cnt;
	PCIEDEV_SQS_V_PKTS(pciedev)	-= pkt_cnt;

	/* Increment SPP pkt count */
	MSGBUF_CLIENT_SPP_PKTS(flow_ring, sqs_client)		+= pkt_cnt;
	PCIEDEV_SQS_CLIENT_SPP_PKTS(pciedev, sqs_client)	+= pkt_cnt;

	FLOW_RING_DUMP(flow_ring, "spp_enqueue");

#ifdef PCIEDEV_SQS_DBG
	pciedev_vpkts_audit(pciedev, __FUNCTION__, ringid);
#endif
}
#endif /* WLSPP */

void
pciedev_sqs_msgbuf_v2r_enqueue(void* ctx, uint16 ringid, uint16 pkt_cnt, uint8 sqs_client)
{
	struct dngl_bus * pciedev = (struct dngl_bus *)ctx;
	flowring_t *flow_ring;

	/* Retrieve Flow ring ptr */
	flow_ring = pciedev->h2d_submitring_ptr[ringid];
	ASSERT(flow_ring);
#ifdef WLSPP
	/* Decrement SPP count */
	ASSERT(PCIEDEV_SQS_CLIENT_SPP_PKTS(pciedev, sqs_client) 	>= pkt_cnt);
	ASSERT(MSGBUF_CLIENT_SPP_PKTS(flow_ring, sqs_client) 		>= pkt_cnt);
	PCIEDEV_SQS_CLIENT_SPP_PKTS(pciedev, sqs_client)		-= pkt_cnt;
	MSGBUF_CLIENT_SPP_PKTS(flow_ring, sqs_client)			-= pkt_cnt;
#else
	/* Decrement V pkt count */
	ASSERT(PCIEDEV_SQS_V_PKTS(pciedev) >= pkt_cnt);
	ASSERT(MSGBUF_V_PKTS(flow_ring) >= pkt_cnt);
	PCIEDEV_SQS_V_PKTS(pciedev)	-= pkt_cnt;
	MSGBUF_V_PKTS(flow_ring)	-= pkt_cnt;
#endif /* !WLSPP */

	/* Increment V2R pkt count */
	MSGBUF_CLIENT_V2R_PKTS(flow_ring, sqs_client)		+= pkt_cnt;
	PCIEDEV_SQS_CLIENT_V2R_PKTS(pciedev, sqs_client)	+= pkt_cnt;
	PCIEDEV_SQS_CLIENT_SVC_CNT(pciedev, sqs_client)		+= pkt_cnt;

	FLOW_RING_DUMP(flow_ring, "v2r_enqueue");
#ifdef PCIEDEV_SQS_DBG
	pciedev_vpkts_audit(pciedev, __FUNCTION__, ringid);
#endif
}

void
pciedev_sqs_msgbuf_v2r_dequeue(void* ctx, uint16 ringid, uint16 pkt_cnt, uint8 sqs_client)
{
	struct dngl_bus * pciedev = (struct dngl_bus *)ctx;
	flowring_t *flow_ring;

	/* Retrieve Flow ring ptr */
	flow_ring = pciedev->h2d_submitring_ptr[ringid];
	ASSERT(flow_ring);

	/* Decrement V2R count */
	ASSERT(PCIEDEV_SQS_CLIENT_V2R_PKTS(pciedev, sqs_client) 	>= pkt_cnt);
	ASSERT(MSGBUF_CLIENT_V2R_PKTS(flow_ring, sqs_client) 		>= pkt_cnt);
	PCIEDEV_SQS_CLIENT_V2R_PKTS(pciedev, sqs_client)		-= pkt_cnt;
	MSGBUF_CLIENT_V2R_PKTS(flow_ring, sqs_client)			-= pkt_cnt;

	FLOW_RING_DUMP(flow_ring, "v2r_dequeue");
}

void
pciedev_sqs_msgbuf_v_pkts_rewind(void* ctx, uint16 ringid, uint16 pkt_cnt)
{
	struct dngl_bus * pciedev = (struct dngl_bus *)ctx;
	flowring_t *flow_ring;

	/* Retrieve Flow ring ptr */
	flow_ring = pciedev->h2d_submitring_ptr[ringid];
	ASSERT(flow_ring);

	/* Increment V pkt count */
	MSGBUF_V_PKTS(flow_ring)	+= pkt_cnt;
	PCIEDEV_SQS_V_PKTS(pciedev)	+= pkt_cnt;

#ifdef PCIEDEV_SQS_DBG
	MSGBUF_REWIND_CNT(flow_ring)	+= pkt_cnt;
	MSGBUF_V_PKTS_MAX(flow_ring)	= MAX(MSGBUF_V_PKTS_MAX(flow_ring),
		MSGBUF_V_PKTS(flow_ring));
	pciedev_vpkts_audit(pciedev, __FUNCTION__, ringid);
#endif
	FLOW_RING_DUMP(flow_ring, "vpkt_rewind");
}

void
pciedev_sqs_msgbuf_v_pkts_delete(void* ctx, uint16 ringid, uint16 pkt_cnt)
{
	struct dngl_bus * pciedev = (struct dngl_bus *)ctx;
	flowring_t *flow_ring;

	/* Retrieve Flow ring ptr */
	flow_ring = pciedev->h2d_submitring_ptr[ringid];
	ASSERT(flow_ring);

	/* Decrement V pkt count */
	ASSERT(PCIEDEV_SQS_V_PKTS(pciedev) >= pkt_cnt);
	ASSERT(MSGBUF_V_PKTS(flow_ring) >= pkt_cnt);
	MSGBUF_V_PKTS(flow_ring)	-= pkt_cnt;
	PCIEDEV_SQS_V_PKTS(pciedev)	-= pkt_cnt;
}

void
pciedev_sqs_msgbuf_v_pkts_enqueue(void* ctx, uint16 ringid, uint16 pkt_cnt)
{
	struct dngl_bus * pciedev = (struct dngl_bus *)ctx;
	flowring_t *flow_ring;

	/* Retrieve Flow ring ptr */
	flow_ring = pciedev->h2d_submitring_ptr[ringid];
	ASSERT(flow_ring);

	/* Increment V pkts */
	MSGBUF_V_PKTS(flow_ring)	+= pkt_cnt;
	PCIEDEV_SQS_V_PKTS(pciedev)	+= pkt_cnt;

#ifdef PCIEDEV_SQS_DBG
	MSGBUF_CUM_PKTS(flow_ring)	+= pkt_cnt;
	MSGBUF_V_PKTS_MAX(flow_ring)	= MAX(MSGBUF_V_PKTS_MAX(flow_ring),
		MSGBUF_V_PKTS(flow_ring));
	pciedev_vpkts_audit(pciedev, __FUNCTION__, ringid);
#endif
	FLOW_RING_DUMP(flow_ring, "vpkt_enqueue");
}

void
pciedev_sqs_msgbuf_stats_init(void* ctx, uint16 ringid)
{
#ifdef PCIEDEV_SQS_DBG
	struct dngl_bus * pciedev = (struct dngl_bus *)ctx;
	flowring_t* flow_ring;

	flow_ring = pciedev->h2d_submitring_ptr[ringid];
	ASSERT(flow_ring);

	MSGBUF_V_PKTS_MAX(flow_ring) = MSGBUF_V_PKTS(flow_ring);
	MSGBUF_CUM_PKTS(flow_ring) = 0;
	MSGBUF_REWIND_CNT(flow_ring) = 0;
	MSGBUF_BQTRIM_CNT(flow_ring) = 0;
#endif /* PCIEDEV_SQS_DBG */
}

/* reset sqs q counters */
void
pciedev_sqs_msgbuf_q_reset(struct dngl_bus *pciedev, flowring_t* flow_ring)
{
	sqs_virt_q_t	*sqs;

	sqs = &MSGBUF_SQS_Q(flow_ring);
	memset(sqs, 0, sizeof(sqs_virt_q_t));
}

/* SCB sqs deinit handler */
void
pciedev_sqs_msgbuf_deinit(void* ctx, flowring_t* flow_ring)
{
	struct dngl_bus * pciedev = (struct dngl_bus *)ctx;
	uint16 v_pkts;

	/* Decrement the global V pkt count if flow ring is getting deleted */
	v_pkts = MSGBUF_V_PKTS(flow_ring);
	if (v_pkts) {
		ASSERT(PCIEDEV_SQS_V_PKTS(pciedev) >= v_pkts);
		PCIEDEV_SQS_V_PKTS(pciedev) -= v_pkts;
		MSGBUF_V_PKTS(flow_ring) = 0;
	}

	ASSERT(MSGBUF_SPP_PKTS(flow_ring) == 0);
	ASSERT(MSGBUF_V2R_PKTS(flow_ring) == 0);
}

/**
 * SQS : Abstract Flowrings as an extension of SCB MPDU Queues, eliminating
 * a dual stage scheduling in a full dongle driver.
 */

int /* wl bus:sqs_vpkts debug dump the vpkts for flowrings */
BCMPAGEABLEFN(sqs_vpkts_dump)(struct dngl_bus *pciedev, uint16 scb_flowid)
{
	flowring_t *flow_ring;	/* flow ring hdl */
	struct dll *cur;		/* d11 hdl */
	int new_wr, old_wr;
	int wr_delta, ntxp_active;
	char addr_str[ETHER_ADDR_STR_LEN];
	uint8 tid_ac;

	cur = dll_head_p(&pciedev->active_flowring_list);
	while (!dll_end(cur, &pciedev->active_flowring_list)) {
		/* List of flowrings in the given priority */
		flow_ring = CONTAINEROF(cur, flowring_t, node);

		/* Check for matching scb_flowid */
		if ((scb_flowid != (uint16)SCB_ALL_FLOWS) &&
			(flow_ring->scb_flowid != scb_flowid)) {
			cur = dll_next_p(cur);
			continue;
		}

		/* print the read/write pointers */
		bcm_ether_ntoa((struct ether_addr *)flow_ring->da, addr_str);
		old_wr = MSGBUF_WR_IDX_PEEKED(flow_ring);
		new_wr = MSGBUF_WR(flow_ring);
		wr_delta = READ_AVAIL_SPACE(new_wr, old_wr, MSGBUF_MAX(flow_ring));
		ntxp_active = NTXPACTIVE((flow_ring)->cmn.fetch_ptr, new_wr,
			MSGBUF_MAX(flow_ring));

		tid_ac = MSGBUF_TID(flow_ring);

		printf("da<%s> old_wr<%u> new_wr<%u> delta<%u> active<%u> fetch_ptr<%u>\n",
			addr_str, old_wr, new_wr, wr_delta, ntxp_active,
			flow_ring->cmn.fetch_ptr);
		printf("   tid<%u> vpkts<%u> v2r<%u>\n",
			tid_ac, MSGBUF_V_PKTS(flow_ring), MSGBUF_V2R_PKTS(flow_ring));

		/* next node */
		cur = dll_next_p(cur);
	}

	return BCME_OK;
}

void
sqs_vpkts_rewind(struct dngl_bus *pciedev, flowring_t *flow_ring, uint16 count)
{
	uint8 tid_ac = MSGBUF_TID(flow_ring);

	/* SQS counters */
	pciedev_sqs_msgbuf_v_pkts_rewind(pciedev, flow_ring->cmn.ringid, count);

	wlc_sqs_vpkts_rewind(pciedev->wlc_ctx, flow_ring->scb_flowid, tid_ac, count);
}

/* Check if the Flow ring is open for data transfer */
bool
sqs_flow_ring_active(void* arg, uint16 ringid)
{
	struct dngl_bus *pciedev = (struct dngl_bus *)arg;
	flowring_t *flow_ring;

	flow_ring = pciedev->h2d_submitring_ptr[ringid];
	ASSERT(flow_ring);

	/* Block V2R request if suppression pending or caller from
	 * wlc_sqs_pull_packets_register which doesn't consider fast deletion.
	 */
	if ((FLOW_RING_SUP_PEND_ISSET(flow_ring)) ||
		FLOW_RING_FLUSH_PEND_ISSET(flow_ring) ||
		FLOW_RING_FAST_DELETE_ISSET(flow_ring) ||
		FALSE) {
		return FALSE;
	} else  {
		return TRUE;
	}

}

uint16 /* Handle a V2R request */
sqs_v2r_request_hwa(void* arg, uint8 trans, uint16 ringid, uint16 v2r_request, uint32 sqs_client)
{
	struct dngl_bus *pciedev = (struct dngl_bus *)arg;
	flowring_t *flow_ring;
	uint16 wi_index;
	int trans_id;
	uint16 transfer_count;
	int hbm_avail = hwa_hbm_avail(hwa_dev);

	flow_ring = pciedev->h2d_submitring_ptr[ringid];
	ASSERT(flow_ring);
	/* For fast delete flows, never fetch any more packets */
	ASSERT(!FLOW_RING_FAST_DELETE_ISSET(flow_ring));
	ASSERT(!FLOW_RING_SUP_PEND_ISSET(flow_ring));

	transfer_count = v2r_request;

	/* While txposting to WL layer is active, read/fetch ptrs are not synced up
	 * Dont proceed with any more fetch request which will corrupt
	 * fetch ptrs leading to duplicate tx completions
	 *
	 * Need additional check here since SPP directly calls sqs_v2r_request_hwa
	 */
	if (pciedev->txpost_sendup_block) {
		return 0;
	}

#ifdef HWA_MLO_BUILD
	/* Fetch one packet at a time for BCMC flow ring */
	if (MSGBUF_BCMC(flow_ring)) {
		transfer_count = 1;
	}
#endif /* HWA_MLO_BUILD */

	/* Keep V2R fetches in chunk size of 64 for better TAF releases */
	if (MSGBUF_FLRNG_PKTS(flow_ring) < transfer_count) {
		transfer_count = MSGBUF_FLRNG_PKTS(flow_ring);
	}

	if (hbm_avail < transfer_count) {
		return 0;
	}

	wi_index = flow_ring->cmn.fetch_ptr;

#ifdef HWA_PKTPGR_PACKING_N_WI
	if (MSGBUF_AGGSF(flow_ring) > 1) {
		/* Optimize the aggregation according to the aggsf. */
		if (transfer_count >= HWA_PKTPGR_TXPOST_MAX_PACKETFETCH_COUNT) {
			transfer_count = (HWA_PKTPGR_TXPOST_MAX_PACKETFETCH_COUNT /
				MSGBUF_AGGSF(flow_ring)) * MSGBUF_AGGSF(flow_ring);
		}
	} else {
		/* Limit the max to PCIEDEV_MAX_PACKETFETCH_COUNT if the aggsf is 1. */
		transfer_count = MIN(transfer_count, PCIEDEV_MAX_PACKETFETCH_COUNT);
	}
#endif /* HWA_PKTPGR_PACKING_N_WI */
	if (transfer_count == 0) {
		return 0;
	}

	trans_id = hwa_txpost_schedcmd_request(hwa_dev,
		flow_ring->cmn.ringid, wi_index, transfer_count, sqs_client);
	if (trans_id == HWA_FAILURE) {
		/* schedcmd could fail due to queue full */
		PCI_TRACE(("%s: hwa_txpost_schedcmd_request failed\n", __FUNCTION__));
		return 0;
	}

	ASSERT(MSGBUF_V2R_SUPPRESS(flow_ring) == 0);

	flow_ring->cmn.fetch_ptr = (wi_index + transfer_count) % MSGBUF_MAX(flow_ring);

	BUZZZ_KPI_QUE1(KPI_QUE_BUS_RP_UPD, 2, flow_ring->cmn.fetch_ptr,
		flow_ring->cmn.ringid);
	BUZZZ_KPI_LAT(KPI_QUE_BUS_RP_UPD, 2, flow_ring->cmn.fetch_ptr,
		flow_ring->cmn.ringid);

	if (MSGBUF_RD(flow_ring) > flow_ring->cmn.fetch_ptr) {
		MSGBUF_SET_CURPHASE(flow_ring, ~MSGBUF_CURPHASE(flow_ring));
	}

	/* Update HBM credit */
	hwa_hbm_avail_sub(hwa_dev, transfer_count);

	pciedev_sqs_msgbuf_v2r_enqueue(pciedev, ringid, transfer_count, sqs_client);

#if defined(BCMDBG)
	if (!pciedev_fetch_pend_is_sane(pciedev, ringid, transfer_count)) {
		ASSERT(0);
	}
#endif /* BCMDBG */

	return transfer_count;
}

/* Convert virtual packets in Host to real pkts in dongle
 * @param ringid  Flow irngid
 * @param v2r_request  No of packets to be fetched.
 * @param sqs_force : Request coming form a TAF scheduler or not
 *
 * This may fail to schedule the fetch request for all the requested packets.
 * Return back the remaining no of packets to be fetched.
 */

uint16 /* Handle a V2R request */
sqs_v2r_request(void* arg, uint16 ringid, uint16 v2r_request, uint8 sqs_client, bool enq_head)
{
	uint16 ret = 0;
	uint32 pktinflight;
	struct dngl_bus *pciedev = (struct dngl_bus *)arg;
	flowring_t *flow_ring;
	flow_ring = pciedev->h2d_submitring_ptr[ringid];

	ASSERT(flow_ring);

	PCI_TRACE(("%s: ringid %d v2r_request %d flags %x\n\n",
		__FUNCTION__, ringid,
		v2r_request, sqs_client));

	/* For fast delete flows, never fetch any more packets */
	ASSERT(!FLOW_RING_FAST_DELETE_ISSET(flow_ring));

	/* While txposting to WL layer is active, read/fetch ptrs are not synced up
	 * Dont proceed with any more fetch request which will corrupt
	 * fetch ptrs leading to duplicate tx completions
	 */
	if (pciedev->txpost_sendup_block | FLOW_RING_SUP_PEND_ISSET(flow_ring) |
		(v2r_request == 0)) {
		return 0;
	}

	/* Prevent pktinflight uint16 overflow: cap v2r_request to available headroom */
	pktinflight = flow_ring->pktinflight;
	if ((pktinflight + v2r_request) > BCM_UINT16_MAX) {
		v2r_request = BCM_UINT16_MAX - flow_ring->pktinflight;
		if (v2r_request == 0) {
			return 0;
		}
	}

#ifdef WLSPP
	/* Submit txp request into SPP layer */
	ret = wlc_spp_txp_req(pciedev->wlc_ctx, SPP_TID_UNUSED, ringid, v2r_request,
		sqs_client, enq_head);

	/* Update SPP queued cnt within SQS module */
	if (ret) {
#ifdef BCM_BUZZZ_LAT
		uint16 wi_index = flow_ring->cmn.fetch_ptr;
		wi_index = (wi_index + v2r_request) % MSGBUF_MAX(flow_ring);
		BUZZZ_KPI_LAT(KPI_QUE_BUS_SPP_ENQ, 2, wi_index, flow_ring->cmn.ringid);
#endif /* BCM_BUZZZ_LAT */
		pciedev_sqs_msgbuf_spp_enqueue(pciedev, ringid, ret, sqs_client);
	}
#else /* !WLSPP */
	ret = sqs_v2r_request_hwa(arg, 0, ringid, v2r_request, sqs_client);
#endif /* !WLSPP */
	return ret;
}

/**
 * This function will be called from below path:
 * 1. Packet processing related to power save mode for AP mode.
 * 2. Flow ring flush processing.
 */
int
sqs_fetch_packets_force(struct dngl_bus *pciedev, flowring_t *flow_ring)
{
	int v2r_request;
	int ret = 0;

	/* No more fetch allowed after a flow ring delete request */
	if (FLOW_RING_FAST_DELETE_ISSET(flow_ring)) {
		return 0;
	}

	/* While txposting to WL layer is active, read/fetch ptrs are not synced up
	 * Dont proceed with any more fetch request which will corrupt
	 * fetch ptrs leading to duplicate tx completions
	 */
	if (pciedev->txpost_sendup_block) {
		return 0;
	}
#ifdef WLSPP
	/* Pending requests in SPP will include virtual pkt cnt from
	 * flow ring and backup queue. After a delete request host will not
	 * move any more pkt from backup queue into flow ring.
	 * Remove all such stale request from SPP queue before adding a new request.
	 * sqs_fetch_packets_force request pkts only from flow ring and
	 * doesnt consider backup queue entries.
	 */
	if (MSGBUF_SPP_PKTS(flow_ring) > 0) {
		wlc_spp_txp_delete(pciedev->wlc_ctx, flow_ring->cmn.ringid,
			flow_ring->scb_flowid, MSGBUF_TID(flow_ring), -1, FALSE);
		ASSERT(MSGBUF_SPP_PKTS(flow_ring) == 0);
	}

#endif /* WLSPP */
	/* Update virtual packets */
	msgbuf_vpkts_enq(pciedev, flow_ring);

	/* Estimate the v2r fetch count */
	v2r_request = MSGBUF_FLRNG_PKTS(flow_ring);

	if (v2r_request > 0) {
		/* Forward v2r_request to sqs_v2r subsystem, to allocate
		 * lfrags, convert virtual to real, and pass up real on
		 * completion of DMA.
		 */
		ret = sqs_v2r_request(pciedev, flow_ring->cmn.ringid, v2r_request,
			SQS_CLIENT_UNSCHEDULED, TRUE);
#ifdef WLSPP
		/* Trigger SPP scheduler in override mode */
		if (wlc_spp_is_enabled(pciedev->wlc_ctx)) {
			wlc_spp_schedule_ovr(pciedev->wlc_ctx, SPP_SCHED_SRC_TXP_UNSCHED, FALSE);
		}
#endif /* WLSPP */
	}

	return ret;

}

#if defined(BCMDBG)
static bool
pciedev_fetch_pend_is_sane(void* ctx, uint16 ringid, uint16 cnt)
{
	struct dngl_bus * pciedev = (struct dngl_bus *)ctx;

	flowring_t *flow_ring;

	/* Retrieve Flow ring ptr */
	flow_ring = pciedev->h2d_submitring_ptr[ringid];
	ASSERT(flow_ring);

	if (MSGBUF_V2R_PKTS(flow_ring) != FETCH_PEND_CNT(flow_ring)) {
		PCI_ERROR(("Fetch cnt MISMATCH msgbuf cnt (%d, %d, %d) rdptr based cnt %d !!!\n",
			MSGBUF_V2R_SCHED(flow_ring), MSGBUF_V2R_UNSCHED(flow_ring),
			MSGBUF_V2R_SUPPRESS(flow_ring), FETCH_PEND_CNT(flow_ring)));
		FLRING_DUMP(pciedev, flow_ring);
		return FALSE;
	} else {
		return TRUE;
	}
}
#endif /* BCMDBG */

void pciedev_schedule_sqs_timer(struct dngl_bus *pciedev)
{
	if (!pciedev_ds_in_host_sleep(pciedev)) {
		worklet_schedule(pciedev->flow_schedule_worklet);
	}
}

void
pciedev_sqs_stride_resume(struct dngl_bus *pciedev)
{
	pciedev_schedule_sqs_timer(pciedev);
}

void
pciedev_sqs_v2r_dequeue(struct dngl_bus *pciedev, uint16 ringid,
	uint16 pkt_count, bool taf_release, uint8 sqs_client)
{
	flowring_t *flow_ring = pciedev->h2d_submitring_ptr[ringid];

	ASSERT(flow_ring);
	if (FLOW_RING_SUP_PEND_ISSET(flow_ring)) {
		ASSERT(MSGBUF_V2R_SUPPRESS(flow_ring) >= pkt_count);
		ASSERT(PCIEDEV_SQS_V2R_SUPPRESS(pciedev) >= pkt_count);
		MSGBUF_V2R_SUPPRESS(flow_ring) -= pkt_count;
		PCIEDEV_SQS_V2R_SUPPRESS(pciedev) -= pkt_count;
		return;
	}

	/* Decrement total outstanding V2R request in system */
	if (MSGBUF_CLIENT_V2R_PKTS(flow_ring, sqs_client) > 0) {
		pciedev_sqs_msgbuf_v2r_dequeue(pciedev, ringid, pkt_count, sqs_client);

		if (taf_release) {
			wlc_sqs_v2r_dequeue(pciedev->wlc_ctx, flow_ring->scb_flowid,
				MSGBUF_TID(flow_ring), pkt_count, sqs_client, taf_release);
		}
	}
}
