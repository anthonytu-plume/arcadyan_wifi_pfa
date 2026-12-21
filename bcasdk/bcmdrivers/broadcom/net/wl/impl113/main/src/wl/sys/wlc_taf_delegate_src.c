/*
 * This file implements the external API for the TAF delegate TAF Support functions (tsf) module.
 *
 * These are the functions invoked by TAF when communicating with a traffic source, and registered
 * as the DELEGATE traffic source.
 *
 * The DELEGATE traffic source exists on the AAP only, and forwards all requests to the MAP.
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
 * $Id: wlc_taf_delegate_src.c 877811 2026-08-23 21:37:16Z $
 */

#include <wlc_cfg.h>

#if defined(WLTAF_DELEGATE)

#define TAF_MODULE
#include <wlc_taf_cmn.h>	/* We get TAF_ENABLE_DELEGATE from here */

#if TAF_ENABLE_DELEGATE

#include <wlc.h>
#include <wlc_dump.h>
#include <wlc_scb.h>
#include <wlc_nar.h>		/* wlc_scb_nar_n_pkts() */
#include <wlc_mlo_mlc.h>
#include <wlc_taf_delegate.h>

#define TAF_DELEGATE_MODULE
#include <wlc_taf_delegate_rpc.h>
#include <wlc_taf_delegate_priv.h>
#include <wlc_taf_delegate_src.h>

/***************************************************************************************************
 *
 * TAF integration as a traffic source (AAP side).
 *
 * The idea here is that we provide traffic source functions on the AAPs and dispatch them
 * to the delegate instances on the MAP where necessary.
 *
 */

#define SCB_TO_SCBH(scb)	TAF_PARAM(SCB_FLOWID(scb))
#define SCBH_TO_SCB(wlc, scbh)	wlc_scb_flowid_lookup((wlc), ((uint16)(size_t)(scbh)))

#define TIDH_TO_TID(tidh)	(int)(((uint8)(size_t)(tidh)) & 0x7)
#define TIDH_TO_LVL(tidh)	((taf_traffic_level_t)(((uint8)(size_t)(tidh)) >> 6))
#define TID_TO_TIDH(tid, lvl)	(((uint8)(tid)) | (((uint8)(lvl)) << 6))

#define CTX_TO_TAF_DELEGATE_INFO(ctx) ((wlc_taf_delegate_info_t *)ctx)

static void * BCMFASTPATH
taf_delegate_src_scb_h(void *ctx, uint16 flowid)
{
	wlc_taf_delegate_info_t *tdi = CTX_TO_TAF_DELEGATE_INFO(ctx);
	struct scb *scb = NULL;

	UNUSED_PARAMETER(tdi);

	scb = wlc_scb_flowid_lookup(tdi->wlc, flowid);
	if (scb) {
		TAF_DELEGATE_SRC_DEBUG(tdi, MACF", flowid %d aid %d\n",
				ETHER_TO_MACF(scb->ea), SCB_FLOWID(scb), SCB_AID(scb));

		return SCB_TO_SCBH(scb);
	}
	return NULL;
}

static void * BCMFASTPATH
taf_delegate_src_tid_h(void *ctx, void *scb_h, int tid)
{
	wlc_taf_delegate_info_t *tdi = CTX_TO_TAF_DELEGATE_INFO(ctx);
	struct scb *scb = SCBH_TO_SCB(tdi->wlc, scb_h);

	UNUSED_PARAMETER(tdi);

	if (scb) {
		uint8 tidh = TID_TO_TIDH(tid, TAF_TRAFFIC_LEVEL1);

		TAF_DELEGATE_SRC_DEBUG(tdi, MACF", flowid %d, aid %d. tid %d\n",
			ETHER_TO_MACF(scb->ea), SCB_FLOWID(scb), SCB_AID(scb), tid);

		return TAF_PARAM(tidh);
	}
	return NULL;
}

static void * BCMFASTPATH
taf_delegate_src2_tid_h(void *ctx, void *scb_h, int tid)
{
	wlc_taf_delegate_info_t *tdi = CTX_TO_TAF_DELEGATE_INFO(ctx);
	struct scb *scb = SCBH_TO_SCB(tdi->wlc, scb_h);

	UNUSED_PARAMETER(tdi);

	if (scb) {
		uint8 tidh = TID_TO_TIDH(tid, TAF_TRAFFIC_LEVEL2);

		TAF_DELEGATE_SRC_DEBUG(tdi, MACF", flowid %d, aid %d. tid %d\n",
			ETHER_TO_MACF(scb->ea), SCB_FLOWID(scb), SCB_AID(scb), tid);

		return TAF_PARAM(tidh);
	}
	return NULL;
}

/*
 * Return the number of packets waiting to be transmitted for a given (scb, tid) combo.
 */
static uint16 BCMFASTPATH
taf_delegate_src_qlen(void *ctx, void *scbh, void *tidh, uint32 ts, uint16 * psize, uint8* aggsf)
{
	wlc_taf_delegate_info_t *tdi = CTX_TO_TAF_DELEGATE_INFO(ctx);
	int tid = TIDH_TO_TID(tidh);
	taf_traffic_level_t level = TIDH_TO_LVL(tidh);
	struct scb *scb = SCBH_TO_SCB(tdi->wlc, scbh);
	int rc;
	taf_delegate_traffic_info_t traffic_info;

	if (TAF_DELEGATE_IS_DISABLED(tdi)) {
		return 0;
	}
	TAF_ASSERT(psize && aggsf);

	if (!psize || !aggsf) {
		return 0;
	}

	TAF_DELEGATE_SRC_DEBUGN(tdi, MACF", flowid %d, aid %d, tid %d, ts %u\n",
			ETHER_TO_MACF(scb->ea), SCB_FLOWID(scb), SCB_AID(scb), tid, ts);

	if (SCB_IS_UNUSABLE(scb) || !SCB_MLD_MLINK(scb) || !WLC_IS_MLC_AAP(tdi->wlc)) {
		return 0;
	}

	/*
	 * TODO: For now we use a sync call for quick integration into the existing TAF logic.
	 * Ultimately, we will want to use an async bulk update from the MAP to fill our cache.
	 */

	rc = wlc_taf_delegate_aap_get_map_traffic(tdi, scb, tid, &traffic_info);

	if ((rc != BCME_OK) || ((traffic_info.aggsf == 0) && (traffic_info.pktsize == 0))) {
		wlc_taf_sched_state(tdi->taf_info, SCB_FLOWID_INVALID, ALLPRIO, TRUE, TAF_DELEGATE1,
			TAF_SCHED_STATE_REMOTE_BLOCK);

		TAF_DELEGATE_SRC_DEBUG(tdi, "failed to get level %d traffic, rc %d\n", level, rc);

		return 0;
	}

	*psize = traffic_info.pktsize;
	TAF_SET_AGG(*aggsf, traffic_info.aggsf);

	TAF_DELEGATE_SRC_DEBUGN(tdi, MACF" tid %d, level %d, count %u, pktsize %d, aggsf %d\n",
		ETHER_TO_MACF(scb->ea), tid, level + 1,
		level == TAF_TRAFFIC_LEVEL1 ? traffic_info.level1 : traffic_info.level2,
		traffic_info.pktsize, traffic_info.aggsf);

	switch (level) {
		case TAF_TRAFFIC_LEVEL1:
			return traffic_info.level1;
		case TAF_TRAFFIC_LEVEL2:
			return traffic_info.level2;
		default:
			TAF_ASSERT(0);
	}
	return traffic_info.level1 + (traffic_info.level2 * traffic_info.aggsf);
}

static uint32 taf_delegate_calc_units(uint32 packets, taf_scheduler_public_t* taf)
{
	uint32 units = 0;

	if (packets > 0) {
		uint32 pktbytes = taf->ias.estimated_pkt_size_mean;
		uint32 aggsf = (taf->ias.aggsf > 1) ? taf->ias.aggsf : 1;
		uint32 num_agg = packets / aggsf;

		if (num_agg > 0) {
			uint32 taf_pkt_time_units =
				TAF_PKTBYTES_TO_UNITS((pktbytes * aggsf), taf->ias.pkt_rate,
				taf->ias.byte_rate, taf->ias.min_mpdu_dur_units);

			units = taf_pkt_time_units * num_agg;
		}
		packets -= num_agg * aggsf;

		if (packets > 0) {
			uint32 taf_pkt_time_units =
				TAF_PKTBYTES_TO_UNITS((pktbytes * packets), taf->ias.pkt_rate,
				taf->ias.byte_rate, taf->ias.min_mpdu_dur_units);

			units += taf_pkt_time_units;
		}
	}
	return units;
}

/*
 * Returns TRUE if some packets were released, FALSE otherwise.
 */
static bool BCMFASTPATH
taf_delegate_src_rel(void *ctx, void *scbh, void *tidh, bool force, taf_scheduler_public_t* taf)
{
	wlc_taf_delegate_info_t *tdi = CTX_TO_TAF_DELEGATE_INFO(ctx);
	wlc_taf_info_t* taf_info = tdi->taf_info;
	wlc_info_t *wlc = tdi->wlc;
	int tid = TIDH_TO_TID(tidh);
	taf_traffic_level_t level = TIDH_TO_LVL(tidh);
	struct scb *scb = SCBH_TO_SCB(tdi->wlc, scbh);
	taf_scb_cubby_t* scb_taf = scb ? SCB_TAF_CUBBY(taf_info, scb) : NULL;
	int rc;
	uint16 requested;
	uint16 count;

	int32 taf_pkt_time_units;
	int32 taf_pkt_units_to_fill;
	uint32 taf_pkt_units_to_fill_orig;
	int32 max_virtual_release;
	uint16 pktbytes;
	int32 margin = 0;
	uint16 aggsf;
	uint32 released_units = 0;

	TAF_ASSERT(scb_taf);

	if (TAF_DELEGATE_IS_DISABLED(tdi)) {
		taf->complete = TAF_REL_COMPLETE_ERR;
		return FALSE;
	}

	TAF_DELEGATE_SRC_DEBUGN(tdi, MACF", flowid %d, aid %d, tid %d, force %d, taf %p\n",
			TAF_SAFE_ETHERS(scb), SCB_FLOWID(scb), SCB_AID(scb), tid, force, taf);

	if (SCB_IS_UNUSABLE(scb) || !SCB_MLD_MLINK(scb) || !WLC_IS_MLC_AAP(tdi->wlc)) {
		taf->complete = TAF_REL_COMPLETE_ERR;
		return FALSE;
	}

	TAF_ASSERT(TAF_IS_IAS(taf->how) && TAF_IS_TAB(taf->how));
	TAF_ASSERT(tid >= 0 && tid < NUMPRIO);
	TAF_ASSERT(TAF_OPSTATE_GET(taf_info) == TAF_SCHEDULE_VIRTUAL_PACKETS);

	/*
	 * TODO: For now we use a sync call for quick integration into the existing TAF logic.
	 * Ultimately, we will want to send an async release request to the MAP with all flows
	 * to release.
	 */

	 if (taf->ias.is_ps_mode) {
		/* regardless set emptied flag as the available traffic (ie in PS) is none
		 * so this is effectively empty
		 */
		taf->ias.was_emptied = TRUE;
		taf->complete = TAF_REL_COMPLETE_PS;

		wlc_apps_pvb_update(wlc, scb);
		return FALSE;
	}

	if (level == TAF_TRAFFIC_LEVEL2) {
		/* use existing TAF level2 release function */
		bool result;
		void * puq_srch = TAF_GET_SRC_HANDLE(taf_info, TAF_SOURCE_PUQ);
		void * puq_scbh = taf_info->funcs[TAF_SOURCE_PUQ].scb_h_fn(puq_srch,
			SCB_FLOWID(scb));
		void * puq_tidh = taf_info->funcs[TAF_SOURCE_PUQ].tid_h_fn(puq_srch, puq_scbh, tid);

		result = taf_info->funcs[TAF_SOURCE_PUQ].release_fn(puq_srch,
			puq_scbh, puq_tidh, force, taf);

		return result;
	}

	TAF_ASSERT(level == TAF_TRAFFIC_LEVEL1);

	taf_pkt_units_to_fill = taf->ias.total.units_to_fill;

	if ((taf->ias.released_units_limit > 0) &&
		(taf_pkt_units_to_fill > taf->ias.released_units_limit)) {

		taf_pkt_units_to_fill = taf->ias.released_units_limit;
	}

	taf_pkt_units_to_fill_orig = taf_pkt_units_to_fill;

	if (taf->ias.overrelease_target &&
		taf_pkt_units_to_fill < taf->ias.overrelease_target) {

		taf_pkt_units_to_fill = taf->ias.overrelease_target;
	}

	WL_TAFN(wlc, MACF" tid %u, level %d, units_to_fill target %u, overrelease %u, "
		"tab_release_limit %u, result %u\n",
		ETHER_TO_MACF(scb->ea), tid, level + 1, taf_pkt_units_to_fill_orig,
		taf->ias.overrelease_target, taf->ias.tab_release_limit, taf_pkt_units_to_fill);

	if (taf_pkt_units_to_fill <= 0) {
		WL_ERROR(("%s: taf_pkt_units_to_fill = %d, actual.released_units = %u, "
			"virtual.released_units = %u\n", __FUNCTION__, taf_pkt_units_to_fill,
			taf->ias.actual.released_units, taf->ias.virtual.released_units));
		WL_ERROR(("pending.released_units = %u, total.released_units %u, "
			"time_limit_units %u\n", taf->ias.pending.released_units,
			taf->ias.total.released_units, taf->ias.time_limit_units));
		TAF_ASSERT(!(taf_pkt_units_to_fill <= 0));

		taf->complete = TAF_REL_COMPLETE_ERR;
		return FALSE;
	}

	aggsf = (taf->ias.aggsf > 1) ? taf->ias.aggsf : 1;

	pktbytes = taf->ias.estimated_pkt_size_mean;

	taf_pkt_time_units = TAF_PKTBYTES_TO_UNITS((pktbytes * aggsf), taf->ias.pkt_rate,
		taf->ias.byte_rate, taf->ias.min_mpdu_dur_units);

	if (taf_pkt_time_units < aggsf) {
		WL_ERROR(("%s: taf_pkt_time_units = %d, pktbytes = %u, pkt_rate = %u, "
			"byte_rate = %u\n", __FUNCTION__, taf_pkt_time_units, pktbytes,
			taf->ias.pkt_rate, taf->ias.byte_rate));
		taf_pkt_time_units = aggsf;
	}

	max_virtual_release = (taf_pkt_units_to_fill / taf_pkt_time_units);

	if (max_virtual_release * taf_pkt_time_units < taf_pkt_units_to_fill) {
		/* round up */
		max_virtual_release++;
	}

	margin = ((max_virtual_release * taf->ias.margin) >> 8);
	if (margin == 0) {
		margin = 1;
	}

	max_virtual_release *= aggsf;
	margin *= aggsf;

	WL_TAFF(wlc, MACF" tid %u tab: release %u, margin %u (%u), taf_pkt_time_units %u,"
		"taf_pkt_units_to_fill %u\n",
		ETHER_TO_MACF(scb->ea), tid,
		max_virtual_release, margin, taf->ias.margin,
		taf_pkt_time_units, taf_pkt_units_to_fill);

	taf_pkt_time_units /= aggsf;

	WL_TAFN(wlc, MACF" tid %u time_limit_units %u, actual.released_units %u, "
		"virtual.released_units %u, total.released_units %u, taf_pkt_units_to_fill %u, "
		"taf_pkt_time_units %u\n", ETHER_TO_MACF(scb->ea), tid,
		taf->ias.time_limit_units, taf->ias.actual.released_units,
		taf->ias.virtual.released_units, taf->ias.total.released_units,
		taf_pkt_units_to_fill, taf_pkt_time_units);

	WL_TAFF(wlc, "max_virtual_release %u, margin %u, pktbytes %u, "
		"aggsf %u, byte_rate %u, pkt_rate %u\n",
		max_virtual_release, margin,
		pktbytes, taf->ias.aggsf, taf->ias.byte_rate, taf->ias.pkt_rate);

	if (taf->ias.traffic_count_available < (margin + max_virtual_release)) {
		if (max_virtual_release >= taf->ias.traffic_count_available) {
			margin = 0;
			max_virtual_release = taf->ias.traffic_count_available;
		} else {
			TAF_ASSERT(level == TAF_TRAFFIC_LEVEL1);
			margin = taf->ias.traffic_count_available - max_virtual_release;
		}
	}

	count = requested = max_virtual_release + margin;

	if (count == 0) {
		taf->complete = TAF_REL_COMPLETE_NOTHING;
		return FALSE;
	}

	rc = wlc_taf_delegate_aap_send_release_request(tdi, scb, tid, &count);

	if (rc != BCME_OK) {
		TAF_DELEGATE_SRC_DEBUG(tdi,
				MACF" failed to request release of %u packets, rc %d\n",
				TAF_ETHERS(scb), requested, rc);
		return FALSE;
	}

	if (count == 0) {
		taf->complete = TAF_REL_COMPLETE_BLOCKED_REMOTE;
		taf->ias.was_emptied = TRUE;
		TAF_DELEGATE_SRC_DEBUG(tdi, MACF" tid %d, requested %d, %s\n",
			TAF_ETHERS(scb), tid, requested,  TAF_REL_COMPLETE_TXT(taf->complete));
	} else {
		taf->ias.remote.release += count;
		taf->ias.remote.released_units += (released_units =
			taf_delegate_calc_units(count, taf));
		taf->ias.actual.tab_release = MIN(released_units, taf_pkt_units_to_fill_orig);

		taf->complete = (count >= requested) ?
			TAF_REL_COMPLETE_FULFILLED : TAF_REL_COMPLETE_RESTRICTED;
		taf->ias.was_emptied = TRUE;
	}

	TAF_DELEGATE_SRC_DEBUG(tdi, MACF" requested release of %u packets, %u accepted, %u units\n",
		TAF_ETHERS(scb), requested, count, released_units);

	return (count > 0);

}

const taf_support_funcs_t *
wlc_taf_delegate1_src_support_functions(void)
{
	static const taf_support_funcs_t funcs = {
		.scb_h_fn	= taf_delegate_src_scb_h,
		.tid_h_fn	= taf_delegate_src_tid_h,
		.update_fn	= NULL, /* taf_delegate_src_update, */
		.pktqlen_fn	= taf_delegate_src_qlen,
		.release_fn	= taf_delegate_src_rel,
		.open_close_fn	= NULL, /* UL only ? */
#if TAF_ENABLE_SQS_PULL && defined(WLSPP)
		.relinquish_fn	= NULL,
#endif /* TAF_ENABLE_SQS_PULL && defined(WLSPP) */
	};

	return &funcs;

}

const taf_support_funcs_t *
wlc_taf_delegate2_src_support_functions(void)
{
	static const taf_support_funcs_t funcs = {
		.scb_h_fn	= taf_delegate_src_scb_h,
		.tid_h_fn	= taf_delegate_src2_tid_h,
		.update_fn	= NULL, /* taf_delegate_src_update, */
		.pktqlen_fn	= taf_delegate_src_qlen,
		.release_fn	= taf_delegate_src_rel,
		.open_close_fn	= NULL, /* UL only ? */
#if TAF_ENABLE_SQS_PULL && defined(WLSPP)
		.relinquish_fn	= NULL,
#endif /* TAF_ENABLE_SQS_PULL && defined(WLSPP) */
	};

	return &funcs;

}
#endif /* TAF_ENABLE_DELEGATE */

#endif /* defined(WLTAF_DELEGATE) */
