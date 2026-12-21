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
 * $Id: wl_sqs.c 879544 2026-09-24 17:27:20Z $
 */
#include <typedefs.h>
#include <osl.h>
#include <bcm_globals.h>
#include <bcmpcie.h>
#include <bcmmsgbuf.h>
#include <bcmendian.h>
#include <bcmutils.h>
#include <ethernet.h>
#include <wl_dbg.h>
#include <hwspc_export.h>
#if defined(WL_FWSPC)
#include <fwspc.h>
#endif
#include <wl_linux.h>
#include <wl_msgbuf.h>
#include <wl_msgbuf_priv.h>
#include <wl_flowring.h>
#include <wlc_sqs.h>
#include <wlc_scb.h>

#define WL_SQS_PRINT                        printf
#define WL_SQS_BPRINT(b, fmt, ...) ((b) ? \
	bcm_bprintf(b, fmt, ##__VA_ARGS__) : \
	WL_SQS_PRINT(fmt, ##__VA_ARGS__))

#define WL_SQS_NOOP                         do { /* noop */ } while (0)

/** debug prints */
#define WL_SQS_ERROR(args)                  printf args
#define WL_SQS_DEBUG(args)                  WL_SQS_NOOP
#define WL_MSGBUF_FLOWRING_SQS_DUMP(_flowring_, _str_) \
	WL_SQS_DEBUG(("%s: ringid %d v_pkts %d " \
		"spp_sched %d spp_unsched %d v2r_sched %d " \
		"v2r_unsched %d v2r suppress %d\n", _str_, \
		WL_MSGBUF_RINGID(_flowring_), \
		WL_MSGBUF_FLOWRING_V_PKTS(_flowring_), \
		WL_MSGBUF_FLOWRING_SPP_SCHED(_flowring_), \
		WL_MSGBUF_FLOWRING_SPP_UNSCHED(_flowring_), \
		WL_MSGBUF_FLOWRING_V2R_SCHED(_flowring_), \
		WL_MSGBUF_FLOWRING_V2R_UNSCHED(_flowring_), \
		WL_MSGBUF_FLOWRING_V2R_SUPPRESS(_flowring_)));

#define wl_sqs_vpkts_audit(_wl_, _fn_, _flowid_)

#if defined(HWSPC_TXPOST_BUILD) && defined(BCMDBG)
static bool wl_sqs_fetch_pend_is_sane(wl_info_t *wl, uint16 flowid,
	uint16 cnt);
#endif /* HWSPC_TXPOST_BUILD && BCMDBG */
void wl_sqs_msgbuf_txpost_sendup_block(void *ctx, bool block);
bool wl_sqs_msgbuf_txpost_sendup_is_blocked(void *ctx);

inline uint32
msgbuf_sqs_spp_pkts_sched(void *msgbuf_flowring)
{
	wl_msgbuf_flowring_t *flowring = (wl_msgbuf_flowring_t *)msgbuf_flowring;
	uint32 tot = 0;
	uint8  sqs_client;

	FOREACH_SQS_SCHED_CLIENT(sqs_client) {
		tot += WL_MSGBUF_FLOWRING_CLIENT_SPP_PKTS(flowring, sqs_client);
	}
	return tot;
} /* msgbuf_sqs_spp_pkts_sched */

inline uint32
msgbuf_sqs_v2r_pkts_sched(void *msgbuf_flowring)
{
	wl_msgbuf_flowring_t *flowring = (wl_msgbuf_flowring_t *)msgbuf_flowring;
	uint32 tot = 0;
	uint8  sqs_client;

	FOREACH_SQS_SCHED_CLIENT(sqs_client) {
		tot += WL_MSGBUF_FLOWRING_CLIENT_V2R_PKTS(flowring, sqs_client);
	}
	return tot;
} /* msgbuf_sqs_v2r_pkts_sched */

uint16
wl_msgbuf_sqs_v_pkts(void *ctx, uint16 flowid)
{
	wl_info_t *wl = (wl_info_t *)ctx;
	wl_msgbuf_flowring_t *flowring;

	flowring = wl_msgbuf_flowrings_pool_fetch_inited(wl, flowid);
	ASSERT(flowring);

	return WL_MSGBUF_FLOWRING_V_PKTS(flowring);
} /* wl_msgbuf_sqs_v_pkts */

uint16
wl_msgbuf_sqs_spp_sched(void *ctx, uint16 flowid)
{
	wl_info_t *wl = (wl_info_t *)ctx;
	wl_msgbuf_flowring_t *flowring;

	flowring = wl_msgbuf_flowrings_pool_fetch_inited(wl, flowid);
	ASSERT(flowring);

	return WL_MSGBUF_FLOWRING_SPP_SCHED(flowring);
} /* wl_msgbuf_sqs_spp_sched */

uint16
wl_msgbuf_sqs_spp_unsched(void *ctx, uint16 flowid)
{
	wl_info_t *wl = (wl_info_t *)ctx;
	wl_msgbuf_flowring_t *flowring;

	flowring = wl_msgbuf_flowrings_pool_fetch_inited(wl, flowid);
	ASSERT(flowring);

	return WL_MSGBUF_FLOWRING_SPP_UNSCHED(flowring);
} /* wl_msgbuf_sqs_spp_unsched */

uint16
wl_msgbuf_sqs_client_spp_pkts(void *ctx, uint16 flowid, uint8 sqs_client)
{
	wl_info_t *wl = (wl_info_t *)ctx;
	wl_msgbuf_flowring_t *flowring;

	flowring = wl_msgbuf_flowrings_pool_fetch_inited(wl, flowid);
	ASSERT(flowring);

	return WL_MSGBUF_FLOWRING_CLIENT_SPP_PKTS(flowring, sqs_client);
} /* wl_msgbuf_sqs_client_spp_pkts */

uint16
wl_msgbuf_sqs_spp_pkts(void *ctx, uint16 flowid)
{
	wl_info_t *wl = (wl_info_t *)ctx;
	wl_msgbuf_flowring_t *flowring;

	flowring = wl_msgbuf_flowrings_pool_fetch_inited(wl, flowid);
	ASSERT(flowring);

	return WL_MSGBUF_FLOWRING_SPP_PKTS(flowring);
} /* wl_msgbuf_sqs_spp_pkts */

uint16
wl_msgbuf_sqs_v2r_sched(void *ctx, uint16 flowid)
{
	wl_info_t *wl = (wl_info_t *)ctx;
	wl_msgbuf_flowring_t *flowring;

	flowring = wl_msgbuf_flowrings_pool_fetch_inited(wl, flowid);
	ASSERT(flowring);

	return WL_MSGBUF_FLOWRING_V2R_SCHED(flowring);
} /* wl_msgbuf_sqs_v2r_sched */

uint16
wl_msgbuf_sqs_v2r_unsched(void *ctx, uint16 flowid)
{
	wl_info_t *wl = (wl_info_t *)ctx;
	wl_msgbuf_flowring_t *flowring;

	flowring = wl_msgbuf_flowrings_pool_fetch_inited(wl, flowid);
	ASSERT(flowring);

	return WL_MSGBUF_FLOWRING_V2R_UNSCHED(flowring);
} /* wl_msgbuf_sqs_v2r_unsched */

uint16
wl_msgbuf_sqs_v2r_suppress(void *ctx, uint16 flowid)
{
	wl_info_t *wl = (wl_info_t *)ctx;
	wl_msgbuf_flowring_t *flowring;

	flowring = wl_msgbuf_flowrings_pool_fetch_inited(wl, flowid);
	ASSERT(flowring);

	return WL_MSGBUF_FLOWRING_V2R_SUPPRESS(flowring);
} /* wl_msgbuf_sqs_v2r_suppress */

uint16
wl_msgbuf_sqs_client_v2r_pkts(void *ctx, uint16 flowid, uint8 sqs_client)
{
	wl_info_t *wl = (wl_info_t *)ctx;
	wl_msgbuf_flowring_t *flowring;

	flowring = wl_msgbuf_flowrings_pool_fetch_inited(wl, flowid);
	ASSERT(flowring);

	return WL_MSGBUF_FLOWRING_CLIENT_V2R_PKTS(flowring, sqs_client);
} /* wl_msgbuf_sqs_client_v2r_pkts */

uint16
wl_msgbuf_sqs_v2r_pkts(void *ctx, uint16 flowid)
{
	wl_info_t *wl = (wl_info_t *)ctx;
	wl_msgbuf_flowring_t *flowring;

	flowring = wl_msgbuf_flowrings_pool_fetch_inited(wl, flowid);
	ASSERT(flowring);

	return WL_MSGBUF_FLOWRING_V2R_PKTS(flowring);
} /* wl_msgbuf_sqs_v2r_pkts */

#if defined(SQS_DBG)
uint16
wl_msgbuf_sqs_v_pkts_max(void *ctx, uint16 flowid)
{
	wl_info_t *wl = (wl_info_t *)ctx;
	wl_msgbuf_flowring_t *flowring;

	flowring = wl_msgbuf_flowrings_pool_fetch_inited(wl, flowid);
	ASSERT(flowring);

	return WL_MSGBUF_FLOWRING_V_PKTS_MAX(flowring);
} /* wl_msgbuf_sqs_v_pkts_max */

uint32
wl_msgbuf_sqs_cum_pkts(void *ctx, uint16 flowid)
{
	wl_info_t *wl = (wl_info_t *)ctx;
	wl_msgbuf_flowring_t *flowring;

	flowring = wl_msgbuf_flowrings_pool_fetch_inited(wl, flowid);
	ASSERT(flowring);

	return WL_MSGBUF_FLOWRING_CUM_PKTS(flowring);
} /* wl_msgbuf_sqs_cum_pkts */

uint32
wl_msgbuf_sqs_rewind_cnt(void *ctx, uint16 flowid)
{
	wl_info_t *wl = (wl_info_t *)ctx;
	wl_msgbuf_flowring_t *flowring;

	flowring = wl_msgbuf_flowrings_pool_fetch_inited(wl, flowid);
	ASSERT(flowring);

	return WL_MSGBUF_FLOWRING_REWIND_CNT(flowring);
} /* wl_msgbuf_sqs_rewind_cnt */

uint32
wl_msgbuf_sqs_bq_trim_cnt(void *ctx, uint16 flowid)
{
	wl_info_t *wl = (wl_info_t *)ctx;
	wl_msgbuf_flowring_t *flowring;

	flowring = wl_msgbuf_flowrings_pool_fetch_inited(wl, flowid);
	ASSERT(flowring);

	return WL_MSGBUF_FLOWRING_BQTRIM_CNT(flowring);
} /* wl_msgbuf_sqs_bq_trim_cnt */
#endif /* SQS_DBG */

#if defined(WLSPP)
void
wl_sqs_msgbuf_spp_rewind(void *ctx, uint16 flowid, uint16 pkt_cnt,
	uint8 sqs_client, bool bq_trim)
{
	wl_info_t *wl = (wl_info_t *)ctx;
	wl_msgbuf_flowring_t *flowring;

	/* txflow may not be associated to a flowring in slow path */
	if (!WL_MSGBUF_FLOWRING_FLOWID_VALID(flowid)) {
		return;
	}

	flowring = wl_msgbuf_flowrings_pool_fetch_inited(wl, flowid);
	ASSERT(flowring);

	/* Decrement spp pend count */
	ASSERT(WL_SQS_CLIENT_SPP_PKTS(wl, sqs_client)                   >= pkt_cnt);
	ASSERT(WL_MSGBUF_FLOWRING_CLIENT_SPP_PKTS(flowring, sqs_client) >= pkt_cnt);
	WL_SQS_CLIENT_SPP_PKTS(wl, sqs_client)                          -= pkt_cnt;
	WL_MSGBUF_FLOWRING_CLIENT_SPP_PKTS(flowring, sqs_client)        -= pkt_cnt;

	if (!bq_trim) {
		/* Increment V pkts count */
		WL_MSGBUF_FLOWRING_V_PKTS(flowring)     += pkt_cnt;
		WL_SQS_V_PKTS(wl)                       += pkt_cnt;
#if defined(SQS_DBG)
		/* Stats */
		WL_MSGBUF_FLOWRING_REWIND_CNT(flowring) += pkt_cnt;
#endif /* SQS_DBG */
	}

	WL_MSGBUF_FLOWRING_SQS_DUMP(flowring, "spp_rewind");

#if defined(SQS_DBG)
	wl_sqs_vpkts_audit(wl, __FUNCTION__, flowid);
#endif /* SQS_DBG */
} /* wl_sqs_msgbuf_spp_rewind */

void
wl_sqs_msgbuf_spp_enqueue(void *ctx, uint16 flowid, uint16 pkt_cnt,
	uint8 sqs_client)
{
	wl_info_t *wl = (wl_info_t *)ctx;
	wl_msgbuf_flowring_t *flowring;

	flowring = wl_msgbuf_flowrings_pool_fetch_inited(wl, flowid);
	ASSERT(flowring);

	/* Sanity check for the virtual packets */
	ASSERT(WL_SQS_V_PKTS(wl)                   >= pkt_cnt);
	ASSERT(WL_MSGBUF_FLOWRING_V_PKTS(flowring) >= pkt_cnt);

	/* Decrement virtual pkt count */
	WL_MSGBUF_FLOWRING_V_PKTS(flowring)        -= pkt_cnt;
	WL_SQS_V_PKTS(wl)                          -= pkt_cnt;

	/* Increment SPP pkt count */
	WL_MSGBUF_FLOWRING_CLIENT_SPP_PKTS(flowring, sqs_client) += pkt_cnt;
	WL_SQS_CLIENT_SPP_PKTS(wl, sqs_client)                   += pkt_cnt;

	WL_MSGBUF_FLOWRING_SQS_DUMP(flowring, "spp_enqueue");

#if defined(SQS_DBG)
	wl_sqs_vpkts_audit(wl, __FUNCTION__, flowid);
#endif /* SQS_DBG */
} /* wl_sqs_msgbuf_spp_enqueue */
#endif /* WLSPP */

void
wl_sqs_msgbuf_v2r_enqueue(void *ctx, uint16 flowid, uint16 pkt_cnt,
	uint8 sqs_client)
{
	wl_info_t *wl = (wl_info_t *)ctx;
	wl_msgbuf_flowring_t *flowring;

	flowring = wl_msgbuf_flowrings_pool_fetch_inited(wl, flowid);
	ASSERT(flowring);

#if defined(WLSPP)
	/* Decrement SPP count */
	ASSERT(WL_SQS_CLIENT_SPP_PKTS(wl, sqs_client)                   >= pkt_cnt);
	ASSERT(WL_MSGBUF_FLOWRING_CLIENT_SPP_PKTS(flowring, sqs_client) >= pkt_cnt);
	WL_SQS_CLIENT_SPP_PKTS(wl, sqs_client)                          -= pkt_cnt;
	WL_MSGBUF_FLOWRING_CLIENT_SPP_PKTS(flowring, sqs_client)        -= pkt_cnt;
#else /* ! WLSPP */
	/* Decrement V pkt count */
	ASSERT(WL_SQS_V_PKTS(wl)                   >= pkt_cnt);
	ASSERT(WL_MSGBUF_FLOWRING_V_PKTS(flowring) >= pkt_cnt);
	WL_SQS_V_PKTS(wl)                          -= pkt_cnt;
	WL_MSGBUF_FLOWRING_V_PKTS(flowring)        -= pkt_cnt;
#endif /* ! WLSPP */

	/* Increment V2R pkt count */
	WL_MSGBUF_FLOWRING_CLIENT_V2R_PKTS(flowring, sqs_client)        += pkt_cnt;
	WL_SQS_CLIENT_V2R_PKTS(wl, sqs_client)                          += pkt_cnt;
	WL_SQS_CLIENT_SVC_CNT(wl, sqs_client)                           += pkt_cnt;

	WL_MSGBUF_FLOWRING_SQS_DUMP(flowring, "v2r_enqueue");

#if defined(SQS_DBG)
	wl_sqs_vpkts_audit(wl, __FUNCTION__, flowid);
#endif /* SQS_DBG */
} /* wl_sqs_msgbuf_v2r_enqueue */

void
wl_sqs_msgbuf_v2r_dequeue(void *ctx, uint16 flowid, uint16 pkt_cnt,
	uint8 sqs_client)
{
	wl_info_t *wl = (wl_info_t *)ctx;
	wl_msgbuf_flowring_t *flowring;

	flowring = wl_msgbuf_flowrings_pool_fetch_inited(wl, flowid);
	ASSERT(flowring);

	/* Decrement V2R count */
	ASSERT(WL_SQS_CLIENT_V2R_PKTS(wl, sqs_client)                   >= pkt_cnt);
	ASSERT(WL_MSGBUF_FLOWRING_CLIENT_V2R_PKTS(flowring, sqs_client) >= pkt_cnt);
	WL_SQS_CLIENT_V2R_PKTS(wl, sqs_client)                          -= pkt_cnt;
	WL_MSGBUF_FLOWRING_CLIENT_V2R_PKTS(flowring, sqs_client)        -= pkt_cnt;

	WL_MSGBUF_FLOWRING_SQS_DUMP(flowring, "v2r_dequeue");
} /* wl_sqs_msgbuf_v2r_dequeue */

void
wl_sqs_msgbuf_v_pkts_rewind(void *ctx, uint16 flowid, uint16 pkt_cnt)
{
	wl_info_t *wl = (wl_info_t *)ctx;
	wl_msgbuf_flowring_t *flowring;

	flowring = wl_msgbuf_flowrings_pool_fetch_inited(wl, flowid);
	ASSERT(flowring);

	/* Increment V pkt count */
	WL_MSGBUF_FLOWRING_V_PKTS(flowring)     += pkt_cnt;
	WL_SQS_V_PKTS(wl)                       += pkt_cnt;

#if defined(SQS_DBG)
	WL_MSGBUF_FLOWRING_REWIND_CNT(flowring) += pkt_cnt;
	WL_MSGBUF_FLOWRING_V_PKTS_MAX(flowring) =
		MAX(WL_MSGBUF_FLOWRING_V_PKTS_MAX(flowring),
		WL_MSGBUF_FLOWRING_V_PKTS(flowring));
	wl_sqs_vpkts_audit(wl, __FUNCTION__, flowid);
#endif /* SQS_DBG */

	WL_MSGBUF_FLOWRING_SQS_DUMP(flowring, "vpkt_rewind");
} /* wl_sqs_msgbuf_v_pkts_rewind */

void
wl_sqs_msgbuf_v_pkts_delete(void *ctx, uint16 flowid, uint16 pkt_cnt)
{
	wl_info_t *wl = (wl_info_t *)ctx;
	wl_msgbuf_flowring_t *flowring;

	/* txflow may not be associated to a flowring in slow path */
	if (!WL_MSGBUF_FLOWRING_FLOWID_VALID(flowid)) {
		return;
	}

	flowring = wl_msgbuf_flowrings_pool_fetch_inited(wl, flowid);
	ASSERT(flowring);

	/* Decrement V pkt count */
	ASSERT(WL_SQS_V_PKTS(wl)                   >= pkt_cnt);
	ASSERT(WL_MSGBUF_FLOWRING_V_PKTS(flowring) >= pkt_cnt);
	WL_MSGBUF_FLOWRING_V_PKTS(flowring)        -= pkt_cnt;
	WL_SQS_V_PKTS(wl)                          -= pkt_cnt;

#if defined(SQS_DBG)
	wl_sqs_vpkts_audit(wl, __FUNCTION__, flowid);
#endif /* SQS_DBG */
} /* wl_sqs_msgbuf_v_pkts_delete */

void
wl_sqs_msgbuf_v_pkts_enqueue(void *ctx, uint16 flowid, uint16 pkt_cnt)
{
	wl_info_t *wl = (wl_info_t *)ctx;
	wl_msgbuf_flowring_t *flowring;

	/* txflow may not be associated to a flowring in slow path */
	if (!WL_MSGBUF_FLOWRING_FLOWID_VALID(flowid)) {
		return;
	}

	flowring = wl_msgbuf_flowrings_pool_fetch_inited(wl, flowid);
	ASSERT(flowring);

	/* Increment V pkts */
	WL_MSGBUF_FLOWRING_V_PKTS(flowring)     += pkt_cnt;
	WL_SQS_V_PKTS(wl)                       += pkt_cnt;

#if defined(SQS_DBG)
	WL_MSGBUF_FLOWRING_CUM_PKTS(flowring)   += pkt_cnt;
	WL_MSGBUF_FLOWRING_V_PKTS_MAX(flowring) = MAX(WL_MSGBUF_FLOWRING_V_PKTS_MAX(flowring),
		WL_MSGBUF_FLOWRING_V_PKTS(flowring));
	wl_sqs_vpkts_audit(wl, __FUNCTION__, flowid);
#endif /* SQS_DBG */

	WL_MSGBUF_FLOWRING_SQS_DUMP(flowring, "vpkt_enqueue");
} /* wl_sqs_msgbuf_v_pkts_enqueue */

void
wl_sqs_msgbuf_stats_init(void *ctx, uint16 flowid)
{
#if defined(SQS_DBG)
	wl_info_t *wl = (wl_info_t *)ctx;
	wl_msgbuf_flowring_t *flowring;

	/* txflow may not be associated to a flowring in slow path */
	if (!WL_MSGBUF_FLOWRING_FLOWID_VALID(flowid)) {
		return;
	}

	flowring = wl_msgbuf_flowrings_pool_fetch_inited(wl, flowid);
	ASSERT(flowring);

	WL_MSGBUF_FLOWRING_V_PKTS_MAX(flowring) = WL_MSGBUF_FLOWRING_V_PKTS(flowring);
	WL_MSGBUF_FLOWRING_CUM_PKTS(flowring) = 0;
	WL_MSGBUF_FLOWRING_REWIND_CNT(flowring) = 0;
	WL_MSGBUF_FLOWRING_BQTRIM_CNT(flowring) = 0;
#endif /* SQS_DBG */
} /* wl_sqs_msgbuf_stats_init */

/* reset sqs q counters */
void
wl_sqs_msgbuf_q_reset(void *ctx, void *msgbuf_flowring)
{
	sqs_virt_q_t *sqs;

	sqs = WL_MSGBUF_FLOWRING_SQS_Q((wl_msgbuf_flowring_t *)msgbuf_flowring);
	memset(sqs, 0, sizeof(sqs_virt_q_t));
} /* wl_sqs_msgbuf_q_reset */

/* SCB sqs deinit handler */
void
wl_sqs_msgbuf_deinit(void *ctx, void *msgbuf_flowring)
{
	wl_info_t *wl = (wl_info_t *)ctx;
	wl_msgbuf_flowring_t *flowring = (wl_msgbuf_flowring_t *)msgbuf_flowring;
	uint16 v_pkts;

	/* Decrement the global V pkt count if flow ring is getting deleted */
	v_pkts = WL_MSGBUF_FLOWRING_V_PKTS(flowring);
	if (v_pkts) {
		ASSERT(WL_SQS_V_PKTS(wl) >= v_pkts);
		WL_SQS_V_PKTS(wl)        -= v_pkts;
		WL_MSGBUF_FLOWRING_V_PKTS(flowring) = 0;
	}

	ASSERT(WL_MSGBUF_FLOWRING_SPP_PKTS(flowring) == 0);
	ASSERT(WL_MSGBUF_FLOWRING_V2R_PKTS(flowring) == 0);
} /* wl_sqs_msgbuf_deinit */

void
sqs_vpkts_rewind(void *ctx, uint16 flowid, uint16 count)
{
	wl_info_t *wl = (wl_info_t *)ctx;
	wl_msgbuf_flowring_t *flowring;

	flowring = wl_msgbuf_flowrings_pool_fetch_inited(wl, flowid);
	ASSERT(flowring);

	/* SQS counters */
	wl_sqs_msgbuf_v_pkts_rewind(wl, flowid, count);

	wlc_sqs_vpkts_rewind((void *)wl->wlc,
		WL_MSGBUF_FLOWRING_SCB_FLOWID(flowring),
		WL_MSGBUF_FLOWRING_TID(flowring),
		count);
} /* sqs_vpkts_rewind */

/* Check if the Flow ring is open for data transfer */
bool
sqs_flowring_active(void *ctx, uint16 flowid)
{
	wl_info_t *wl = (wl_info_t *)ctx;
	wl_msgbuf_flowring_t *flowring;

	/* txflow may not be associated to a flowring in slow path */
	if (!WL_MSGBUF_FLOWRING_FLOWID_VALID(flowid)) {
		return FALSE;
	}

	flowring = wl_msgbuf_flowrings_pool_fetch_inited(wl, flowid);
	ASSERT(flowring);

	/* Block V2R request if suppression pending or caller from
	 * wlc_sqs_pull_packets_register which doesn't consider fast deletion.
	 */
	if ((WL_MSGBUF_FLOWRING_SUP_PEND_ISSET(flowring)) ||
		WL_MSGBUF_FLOWRING_FLUSH_PEND_ISSET(flowring)) {
		return FALSE;
	} else  {
		return TRUE;
	}
} /* sqs_flowring_active */

#if defined(HWSPC_TXPOST_BUILD)
/* refer to sqs_v2r_request_hwa */
uint16 /* Handle a V2R request */
sqs_v2r_request_hwspc(void *ctx, uint8 trans, uint16 flowid,
	uint16 v2r_request, uint32 sqs_client)
{
	wl_info_t *wl = (wl_info_t *)ctx;
	wl_msgbuf_flowring_t *flowring;
	uint16 wi_index;
	int trans_id;
	uint16 transfer_count;

	flowring = wl_msgbuf_flowrings_pool_fetch_inited(wl, flowid);
	ASSERT(flowring);

	/* For suppression pending flows, never fetch any more packets */
	ASSERT(!WL_MSGBUF_FLOWRING_SUP_PEND_ISSET(flowring));

	transfer_count = v2r_request;

	/* While txposting to WL layer is active, read/fetch ptrs are not synced up
	 * Dont proceed with any more fetch request which will corrupt
	 * fetch ptrs leading to duplicate tx completions
	 *
	 * Need additional check here since SPP directly calls sqs_v2r_request_hwa
	 */
	if (wl_sqs_msgbuf_txpost_sendup_is_blocked(ctx)) {
		return 0;
	}

#if defined(HWSPC_MLO_BUILD)
	/* Fetch one packet at a time for BCMC flow ring */
	if (WL_MSGBUF_FLOWRING_BCMC(flowring)) {
		transfer_count = 1;
	}
#endif /* HWSPC_MLO_BUILD */

	/* Keep V2R fetches in chunk size of 64 for better TAF releases */
	if (WL_MSGBUF_FLOWRING_PKTS(flowring) < transfer_count) {
		transfer_count = WL_MSGBUF_FLOWRING_PKTS(flowring);
	}

	if (transfer_count == 0) {
		return 0;
	}

	wi_index = WL_MSGBUF_FLOWRING_FETCH_PTR(flowring);

	trans_id = hwspc_txpost_schedcmd_request(WL_HWSPC_DEVP(wl->wlc),
		flowid, wi_index, transfer_count, sqs_client);
	if (trans_id == HWSPC_FAILURE) {
		/* schedcmd could fail due to queue full */
		WL_ERROR(("wl%d: %s: hwspc_txpost_schedcmd_request failed\n",
			wl->unit, __FUNCTION__));
		return 0;
	}

	ASSERT(WL_MSGBUF_FLOWRING_V2R_SUPPRESS(flowring) == 0);

	WL_MSGBUF_FLOWRING_FETCH_PTR(flowring) = (wi_index + transfer_count) %
		WL_MSGBUF_MAX(flowring);

	if (WL_MSGBUF_RD(flowring) > WL_MSGBUF_FLOWRING_FETCH_PTR(flowring)) {
		// WL_MSGBUF_FLOWRING_CURPHASE(flowring) = ~WL_MSGBUF_FLOWRING_CURPHASE(flowring);
	}

	// rd update in hwspc_txpost_sendup->wl_msgbuf_flowring_update_rdptr

	wl_sqs_msgbuf_v2r_enqueue(wl, flowid, transfer_count, sqs_client);

#if defined(BCMDBG)
	if (!wl_sqs_fetch_pend_is_sane(wl, flowid, transfer_count)) {
		ASSERT(0);
	}
#endif /* BCMDBG */

	return transfer_count;
} /* sqs_v2r_request_hwspc */
#endif /* HWSPC_TXPOST_BUILD */

#if defined(WL_FWSPC)
uint16
sqs_v2r_request_fwspc(void *ctx, uint8 trans, uint16 flowid,
	uint16 v2r_request, uint32 sqs_client)
{
	wl_info_t *wl = (wl_info_t *)ctx;
	wl_msgbuf_flowring_t *flowring;
	uint16 wi_index;
	uint16 transfer_count;

	flowring = wl_msgbuf_flowrings_pool_fetch_inited(wl, flowid);
	ASSERT(flowring);

	ASSERT(!WL_MSGBUF_FLOWRING_SUP_PEND_ISSET(flowring));

	transfer_count = v2r_request;

	if (wl_sqs_msgbuf_txpost_sendup_is_blocked(ctx)) {
		FWSPC_DBG_PR(FWSPC_DBG_TXPOST_REQ,
			"wl%d: V2R req flowid %u: sendup BLOCKED, returning 0 "
			"(fetch_ptr %u rd %u PKTS %u)", wl->unit, flowid,
			WL_MSGBUF_FLOWRING_FETCH_PTR(flowring),
			WL_MSGBUF_RD(flowring), WL_MSGBUF_FLOWRING_PKTS(flowring));
		return 0;
	}

#if defined(HWSPC_MLO_BUILD)
	if (WL_MSGBUF_FLOWRING_BCMC(flowring)) {
		transfer_count = 1;
	}
#endif /* HWSPC_MLO_BUILD */

	if (WL_MSGBUF_FLOWRING_PKTS(flowring) < transfer_count) {
		transfer_count = WL_MSGBUF_FLOWRING_PKTS(flowring);
	}

	if (transfer_count == 0) {
		FWSPC_DBG_PR(FWSPC_DBG_TXPOST_REQ,
			"wl%d: V2R req flowid %u: transfer_count 0, returning "
			"(fetch_ptr %u rd %u PKTS %u v2r_request %u)", wl->unit,
			flowid, WL_MSGBUF_FLOWRING_FETCH_PTR(flowring),
			WL_MSGBUF_RD(flowring), WL_MSGBUF_FLOWRING_PKTS(flowring),
			v2r_request);
		return 0;
	}

	wi_index = WL_MSGBUF_FLOWRING_FETCH_PTR(flowring);

	FWSPC_DBG_PR(FWSPC_DBG_TXPOST_REQ,
		"wl%d: V2R req flowid %u sqs_client %u: fetch_ptr(wi_index) %u "
		"rd %u",
		wl->unit, flowid, sqs_client, wi_index, WL_MSGBUF_RD(flowring));

	FWSPC_DBG_PR(FWSPC_DBG_TXPOST_REQ,
		"wl%d: V2R req flowid %u: v2r_request %u transfer_count %u "
		"PKTS %u max %u",
		wl->unit, flowid, v2r_request, transfer_count,
		WL_MSGBUF_FLOWRING_PKTS(flowring), WL_MSGBUF_MAX(flowring));

	if (fwspc_txpost_schedcmd_request(WL_FWSPC_DEVP(wl->wlc),
		flowid, wi_index, transfer_count, sqs_client) < 0) {
		FWSPC_DBG_PR(FWSPC_DBG_TXPOST_ERR,
			"wl%d: fwspc_txpost_schedcmd_request failed\n", wl->unit);
		return 0;
	}

	ASSERT(WL_MSGBUF_FLOWRING_V2R_SUPPRESS(flowring) == 0);

	WL_MSGBUF_FLOWRING_FETCH_PTR(flowring) = (wi_index + transfer_count) %
		WL_MSGBUF_MAX(flowring);

	wl_sqs_msgbuf_v2r_enqueue(wl, flowid, transfer_count, sqs_client);

#if defined(BCMDBG)
	if (!wl_sqs_fetch_pend_is_sane(wl, flowid, transfer_count)) {
		ASSERT(0);
	}
#endif /* BCMDBG */

	return transfer_count;
} /* sqs_v2r_request_fwspc */
#endif /* WL_FWSPC */

uint16
sqs_v2r_request(void *ctx, uint16 flowid, uint16 v2r_request,
	uint8 sqs_client, bool enq_head)
{
	wl_info_t *wl = (wl_info_t *)ctx;
	wl_msgbuf_flowring_t *flowring;
	uint16 ret = 0;

	flowring = wl_msgbuf_flowrings_pool_fetch_inited(wl, flowid);
	ASSERT(flowring);

	WL_SQS_DEBUG(("wl%d: %s: SQS V2R submit: flowid %u v2r_request %u\n",
		wl->unit, __FUNCTION__, flowid, v2r_request));

	/* While txposting to WL layer is active, read/fetch ptrs are not synced up
	 * Dont proceed with any more fetch request which will corrupt
	 * fetch ptrs leading to duplicate tx completions
	 */
	if (wl_sqs_msgbuf_txpost_sendup_is_blocked(ctx) ||
		WL_MSGBUF_FLOWRING_SUP_PEND_ISSET(flowring) || v2r_request == 0) {
		return 0;
	}

#if defined(HWSPC_TXPOST_BUILD)
#if defined(WLSPP)
	if (wlc_spp_is_enabled((void *)wl->wlc)) {
		/* Submit txp request into SPP layer */
		ret = wlc_spp_txp_req((void *)wl->wlc, SPP_TID_UNUSED, flowid, v2r_request,
			sqs_client, enq_head);

		/* Update SPP queued cnt within SQS module */
		if (ret) {
			wl_sqs_msgbuf_spp_enqueue(wl, flowid,
				ret, sqs_client);
		}
	} else
#endif /* WLSPP */
	{
		ret = sqs_v2r_request_hwspc(wl, 0, flowid,
			v2r_request, sqs_client);
	}
#else /* ! HWSPC_TXPOST_BUILD */
	ret = wl_msgbuf_sqs_v2r_request_legacy(wl, 0, flowid,
		v2r_request, sqs_client);
#endif /* ! HWSPC_TXPOST_BUILD */

	return ret;
} /* sqs_v2r_request */

/* same function as pciedev_sqs.c */
int
sqs_fetch_packets_force(void *ctx, void *msgbuf_flowring)
{
	wl_info_t *wl = (wl_info_t *)ctx;
	wl_msgbuf_flowring_t *flowring = (wl_msgbuf_flowring_t *)msgbuf_flowring;
	int v2r_request;
	int ret = 0;

	/* While txposting to WL layer is active, read/fetch ptrs are not synced up
	 * Dont proceed with any more fetch request which will corrupt
	 * fetch ptrs leading to duplicate tx completions
	 */
	if (wl_sqs_msgbuf_txpost_sendup_is_blocked(ctx)) {
		return 0;
	}

#if defined(WLSPP)
	/* Pending requests in SPP will include virtual pkt cnt from
	 * flow ring and backup queue. After a delete request host will not
	 * move any more pkt from backup queue into flow ring.
	 * Remove all such stale request from SPP queue before adding a new request.
	 * sqs_fetch_packets_force request pkts only from flow ring and
	 * doesnt consider backup queue entries.
	 */
	if (WL_MSGBUF_FLOWRING_SPP_PKTS(flowring) > 0) {
		wlc_spp_txp_delete((void *)wl->wlc, WL_MSGBUF_FLOWRING_FLOWID(flowring),
			WL_MSGBUF_FLOWRING_SCB_FLOWID(flowring),
			WL_MSGBUF_FLOWRING_TID(flowring), -1, FALSE);
		ASSERT(WL_MSGBUF_FLOWRING_SPP_PKTS(flowring) == 0);
	}
#endif /* WLSPP */

	/* Update virtual packets */
	/* pciedev_sqs.c: msgbuf_vpkts_enq */
	wl_msgbuf_flowring_vpkts_enq(wl, flowring);

	/* Estimate the v2r fetch count */
	v2r_request = WL_MSGBUF_FLOWRING_PKTS(flowring);

	if (v2r_request > 0) {
		/* Forward v2r_request to sqs_v2r subsystem, to allocate
		 * lfrags, convert virtual to real, and pass up real on
		 * completion of DMA.
		 */
		ret = sqs_v2r_request(wl, WL_MSGBUF_FLOWRING_FLOWID(flowring),
			v2r_request, SQS_CLIENT_UNSCHEDULED, TRUE);
#if defined(WLSPP)
		/* Trigger SPP scheduler in override mode */
		if (wlc_spp_is_enabled((void *)wl->wlc)) {
			wlc_spp_schedule_ovr((void *)wl->wlc,
				SPP_SCHED_SRC_TXP_UNSCHED, FALSE);
		}
#endif /* WLSPP */
	}

	return ret;
} /* sqs_fetch_packets_force */

#if defined(HWSPC_TXPOST_BUILD) && defined(BCMDBG)
static bool
wl_sqs_fetch_pend_is_sane(wl_info_t *wl, uint16 flowid, uint16 cnt)
{
	wl_msgbuf_flowring_t *flowring;

	flowring = wl_msgbuf_flowrings_pool_fetch_inited(wl, flowid);
	ASSERT(flowring);

	if (WL_MSGBUF_FLOWRING_V2R_PKTS(flowring) !=
		WL_MSGBUF_FLOWRING_FETCH_PEND_CNT(flowring)) {
		WL_ERROR(("wl%d: %s: Fetch cnt MISMATCH (%d, %d, %d) "
			"rdptr based cnt %d\\n", wl->unit, __FUNCTION__,
			WL_MSGBUF_FLOWRING_V2R_SCHED(flowring),
			WL_MSGBUF_FLOWRING_V2R_UNSCHED(flowring),
			WL_MSGBUF_FLOWRING_V2R_SUPPRESS(flowring),
			WL_MSGBUF_FLOWRING_FETCH_PEND_CNT(flowring)));
		return FALSE;
	} else {
		return TRUE;
	}
} /* wl_sqs_fetch_pend_is_sane */
#endif /* HWSPC_TXPOST_BUILD && BCMDBG */

// pciedev_sqs_stride_resume
void
wl_sqs_msgbuf_stride_resume(void *ctx)
{
	wl_info_t *wl = (wl_info_t *)ctx;
	wl_msgbuf_flowring_schedule(wl);
} /* wl_sqs_msgbuf_stride_resume */

// pciedev_sqs_v2r_dequeue
void
wl_sqs_v2r_dequeue(void *ctx, uint16 flowid,
	uint16 pkt_count, bool taf_release, uint8 sqs_client)
{
	wl_info_t *wl = (wl_info_t *)ctx;
	wl_msgbuf_flowring_t *flowring;

	flowring = wl_msgbuf_flowrings_pool_fetch_inited(wl, flowid);
	ASSERT(flowring);

	if (WL_MSGBUF_FLOWRING_SUP_PEND_ISSET(flowring)) {
		ASSERT(WL_MSGBUF_FLOWRING_V2R_SUPPRESS(flowring) >= pkt_count);
		ASSERT(WL_SQS_V2R_SUPPRESS(wl)                   >= pkt_count);
		WL_MSGBUF_FLOWRING_V2R_SUPPRESS(flowring)        -= pkt_count;
		WL_SQS_V2R_SUPPRESS(wl)                          -= pkt_count;
		return;
	}

	/* Decrement total outstanding V2R request in system */
	if (WL_MSGBUF_FLOWRING_CLIENT_V2R_PKTS(flowring, sqs_client) > 0) {
		wl_sqs_msgbuf_v2r_dequeue(wl, flowid, pkt_count, sqs_client);

		if (taf_release) {
			wlc_sqs_v2r_dequeue((void *)wl->wlc,
				WL_MSGBUF_FLOWRING_SCB_FLOWID(flowring),
				WL_MSGBUF_FLOWRING_TID(flowring),
				pkt_count, sqs_client, taf_release);
		}
	}
} /* wl_sqs_v2r_dequeue */

void
wl_sqs_msgbuf_update_rdptr(void *ctx, uint16 flowid, uint16 nitems)
{
	wl_info_t *wl = (wl_info_t *)ctx;

	return wl_msgbuf_flowring_update_rdptr(wl, flowid, nitems);
} /* wl_sqs_msgbuf_update_rdptr */

/* Rollback the flowring fetch ptr back to last read ptr
 *	Resets all pending fetch requests.
 *	Maintain a rollback pending state if fetch pending
 *	Called during
 *	1. PS mode transition
 *	2. TAF suspend from MU transitions
 */
// pciedev_flow_ring_data_cancel
uint16
wl_sqs_msgbuf_data_cancel(void *ctx, uint16 flowid,
	bool relinquish, uint32 rewind_cnt)
{
	wl_info_t *wl = (wl_info_t *)ctx;
	wl_msgbuf_flowring_t *flowring;
	uint16 count = 0;
	uint16 scb_flowid;

	flowring = wl_msgbuf_flowrings_pool_fetch_inited(wl, flowid);
	ASSERT(flowring);

	if (wl->wlc->state == WLC_STATE_GOING_DOWN) {
		uint8 sqs_client;
		uint16 supp_pkts;

		if (WL_MSGBUF_FLOWRING_V2R_PKTS(flowring)) {
			FOREACH_SQS_CLIENT(sqs_client) {
				wl_sqs_v2r_dequeue(wl, flowid,
					WL_MSGBUF_FLOWRING_CLIENT_V2R_PKTS(flowring, sqs_client),
					FALSE, sqs_client);
			}
		}

		supp_pkts = WL_MSGBUF_FLOWRING_V2R_SUPPRESS(flowring);
		if (supp_pkts > 0) {
			WL_MSGBUF_FLOWRING_V2R_SUPPRESS(flowring) = 0;
			WL_SQS_V2R_SUPPRESS(wl) -= supp_pkts;
		}

		WL_MSGBUF_FLOWRING_SUP_PEND_RESET(flowring);
		WL_MSGBUF_FLOWRING_FETCH_PTR(flowring) = WL_MSGBUF_RD(flowring);

		return 0;
	}

	if (WL_MSGBUF_FLOWRING_SUP_PEND_ISSET(flowring)) {
		return count;
	}

	scb_flowid = WL_MSGBUF_FLOWRING_SCB_FLOWID(flowring);
	if (!WLC_SCB_FLOWID_VALID(wl->wlc, scb_flowid)) {
		return count;
	}

	/* Skip the suspend if flow is pending delete */
	if (WL_MSGBUF_FLOWRING_FLUSH_PEND_ISSET(flowring)) {
		return count;
	}

	/* Ignore data suspend while in the middle of txpost processing
	 * Rd ptrs are not yet synchronized to do a flow ring suspend
	 */
	if (wl_sqs_msgbuf_txpost_sendup_is_blocked(ctx) && !relinquish) {
		return count;
	}

	count = WL_MSGBUF_FLOWRING_FETCH_PEND_CNT(flowring);
#if defined(BCMDBG)
	if (!sqs_flowring_active(wl, flowid)) {
		WL_ERROR(("wl%d: %s: flowring not active, flowid %u rewind cnt %u\n",
			wl->unit, __FUNCTION__, flowid, rewind_cnt));
		ASSERT(0);
	}
	if (count != (rewind_cnt + WL_MSGBUF_FLOWRING_V2R_PKTS(flowring))) {
		WL_ERROR(("wl%d: %s: rewind cnt mismatch ERR "
			"flowid %u lcl cnt %u rewind cnt %u\n",
			wl->unit, __FUNCTION__, flowid, count, rewind_cnt));
		ASSERT(0);
	}
#endif /* BCMDBG */

	/* HWSPC/TXPOST rewind is now handled via the suppress-pending flow:
	 * hwspc_in_txpost() will fall through to hwspc_txpost_sendup() which
	 * silently drops the in-flight chunks and clears SUP_PEND once drained.
	 */
	if (HWSPC_ENAB(wl->pub)) {
		WL_TRACE(("wl%d: %s: HWSPC/TXPOST rewind count %u, flowid %u,"
			" rdptr %u, v2r pkts %u, fetch ptr %u, rewind cnt %u\n",
			wl->unit, __FUNCTION__, count, flowid, WL_MSGBUF_RD(flowring),
			WL_MSGBUF_FLOWRING_V2R_PKTS(flowring),
			WL_MSGBUF_FLOWRING_FETCH_PTR(flowring),
			rewind_cnt));
	}
	/* Rewind the fetch pointer */
	WL_MSGBUF_FLOWRING_FETCH_PTR(flowring) = WL_MSGBUF_RD(flowring);

	/* Mark the flow ring as suppression pending.
	 * Reusing the alreading exisitng FLOW_RING_SUP_PENDING flag.
	 * Reset on fetch_pending and inflight ==0
	 */

	/* pciedev layer fetch pend is reset to 0 here so that
	 * a eops response could be immediately sent.
	 * flow ring fetch pending is decremented only when
	 * pkts arrive from hwa fetch - pciedev_hwa_txpost_pkt2native
	 */
	if (WL_MSGBUF_FLOWRING_V2R_PKTS(flowring)) {
		uint8 sqs_client;

		/* Move fetch pending pkt count to suppress_fetch_pend */
		ASSERT(WL_MSGBUF_FLOWRING_V2R_SUPPRESS(flowring) == 0);
		WL_MSGBUF_FLOWRING_V2R_SUPPRESS(flowring) = WL_MSGBUF_FLOWRING_V2R_SCHED(flowring) +
			WL_MSGBUF_FLOWRING_V2R_UNSCHED(flowring);
		WL_SQS_V2R_SUPPRESS(wl) += WL_MSGBUF_FLOWRING_V2R_SUPPRESS(flowring);

		/* SQS layer dequeue of scheduled fetch pending pkts */
		FOREACH_SQS_CLIENT(sqs_client) {
			wl_sqs_v2r_dequeue(wl, flowid,
				WL_MSGBUF_FLOWRING_CLIENT_V2R_PKTS(flowring, sqs_client),
				FALSE, sqs_client);
		}
		WL_MSGBUF_FLOWRING_SUP_PEND_SET(flowring);
	}

	if (count) {
		/* Increment Virtual packets */
		sqs_vpkts_rewind(wl, flowid, count);
	}

	return count;
} /* wl_sqs_msgbuf_data_cancel */

void
wl_sqs_msgbuf_txpost_sendup_block(void *ctx, bool block)
{
	wl_info_t *wl = (wl_info_t *)ctx;
	wl_msgbuf_t *wl_msgbuf = wl->wl_msgbuf;

	ASSERT(wl_msgbuf);

	wl_msgbuf->txpost_sendup_block = block;
} /* wl_sqs_msgbuf_txpost_sendup_block */

bool
wl_sqs_msgbuf_txpost_sendup_is_blocked(void *ctx)
{
	wl_info_t *wl = (wl_info_t *)ctx;
	wl_msgbuf_t *wl_msgbuf = wl->wl_msgbuf;

	ASSERT(wl_msgbuf);

	return wl_msgbuf->txpost_sendup_block;
} /* wl_sqs_msgbuf_txpost_sendup_is_blocked */

/* refer pciedev_sqs.c: sqs_vpkts_dump */
int
wl_sqs_vpkts_dump(struct wl_info *wl, uint16 scb_flowid, struct bcmstrbuf *buf)
{
	wl_msgbuf_t *wl_msgbuf = wl->wl_msgbuf;
	wl_msgbuf_flowring_t *flowring;
	dll_t *item;
	char addr_str[ETHER_ADDR_STR_LEN];
	uint16 old_wr, new_wr;
	uint16 wr_delta, ntxp_active;
	uint8 tid_ac;
	struct scb *scb;

	if (!wl_msgbuf) {
		return BCME_ERROR;
	}

	WL_SQS_BPRINT(buf, "wl%d: vpkts: %u\n", wl->unit, WL_SQS_V_PKTS(wl));

	for (item = dll_head_p(&wl_msgbuf->flowring_active_list);
		!dll_end(&wl_msgbuf->flowring_active_list, item);
		item = dll_next_p(item)) {
		flowring = container_of(item, wl_msgbuf_flowring_t, list);
		ASSERT(flowring != NULL);

		/* Check for matching scb_flowid */
		if ((scb_flowid != (uint16)SCB_ALL_FLOWS) &&
			(WL_MSGBUF_FLOWRING_SCB_FLOWID(flowring) != scb_flowid)) {
			continue;
		}

		/* Get SCB to retrieve MAC address */
		scb = NULL;
		if (WLC_SCB_FLOWID_VALID(wl->wlc, WL_MSGBUF_FLOWRING_SCB_FLOWID(flowring))) {
			scb = wlc_scb_flowid_lookup(wl->wlc,
				WL_MSGBUF_FLOWRING_SCB_FLOWID(flowring));
		}

		if (scb) {
			bcm_ether_ntoa((struct ether_addr *)&scb->ea, addr_str);
		} else {
			snprintf(addr_str, ETHER_ADDR_STR_LEN, "N/A");
		}

		/* Print the read/write pointers */
		old_wr = WL_MSGBUF_FLOWRING_WR_PEEKED(flowring);
		new_wr = WL_MSGBUF_WR(flowring);
		wr_delta = READ_AVAIL_SPACE(new_wr, old_wr, WL_MSGBUF_MAX(flowring));
		ntxp_active = WL_MSGBUF_FLOWRING_PKTS(flowring);

		tid_ac = WL_MSGBUF_FLOWRING_TID(flowring);

		WL_SQS_BPRINT(buf, "da %s flowid: %5u scb_flowid: %5u old_wr: %5u new_wr: %5u "
			"delta: %5u active: %5u fetch_ptr: %5u\n",
			addr_str, WL_MSGBUF_FLOWRING_FLOWID(flowring),
			WL_MSGBUF_FLOWRING_SCB_FLOWID(flowring),
			old_wr, new_wr, wr_delta, ntxp_active,
			WL_MSGBUF_FLOWRING_FETCH_PTR(flowring));
		WL_SQS_BPRINT(buf, "   tid: %5u vpkts: %5u v2r: %5u spp: %5u"
			" (sched: %u unsched: %u)\n",
			tid_ac, WL_MSGBUF_FLOWRING_V_PKTS(flowring),
			WL_MSGBUF_FLOWRING_V2R_PKTS(flowring),
			WL_MSGBUF_FLOWRING_SPP_PKTS(flowring),
			WL_MSGBUF_FLOWRING_SPP_SCHED(flowring),
			WL_MSGBUF_FLOWRING_SPP_UNSCHED(flowring));
	}

	return BCME_OK;
} /* wl_sqs_vpkts_dump */
