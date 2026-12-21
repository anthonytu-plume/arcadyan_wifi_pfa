/*
 * This file implements the WL driver infrastructure for the TAF Delegate module.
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
 * $Id: wlc_taf_delegate.c 879349 2026-09-21 08:19:32Z $
 */

#if defined(WLTAF_DELEGATE)

#define TAF_MODULE
#include <wlc_taf_cmn.h>	/* We get TAF_ENABLE_DELEGATE from here */

#if TAF_ENABLE_DELEGATE

#define TAF_IAS_MODULE
#include <wlc_taf_priv_ias.h>	/* The delegate is an IAS scheduler */

#include <wlc.h>
#include <wlc_dump.h>
#include <wlc_mlo_mlc.h>
#include <wlc_taf_delegate.h>
#include <wlc_taf_delegate_rpc.h>

#define TAF_DELEGATE_MODULE
#include <wlc_taf_delegate_priv.h>

#if !defined(DONGLEBUILD)
/* Shared global data structure to share taf delegate state b/w radios in NIC mode */
static struct {
	uint32		remote_sched_inflight[TAF_DELEGATE_MAX_LINKS];
	uint32		remote_sched_hpp_inflight[TAF_DELEGATE_MAX_LINKS];
	taf_delegate_traffic_info_t *map_database; /* MAP database pointer */
} taf_delegate_shared_g;

#endif /* !defined(DONGLEBUILD) */

#define TD_GENERIC_MSG_TYPE_SYNC	0	// Send generic messages using mlc sync
#define TD_GENERIC_MSG_TYPE_ASYNC	1	// Send generic messages using mlc async

#define TD_GENERIC_MSG_TYPE TD_GENERIC_MSG_TYPE_ASYNC

#if TIMING_DEBUG_ENABLED

#define TIMING_DEBUG_START(_tdli, _var) \
	uint32 (_var) = taf_timestamp((_tdli)->taf_info)

static void
td_timing_debug_stop(wlc_taf_delegate_rpc_info_t *tdli, uint32 *usecs,
		delegate_message_stats_t *stats,
		unsigned msg_id, unsigned msg_count, bool tx, int rc)
{
	*usecs = taf_timestamp(tdli->taf_info) - *usecs;

	TAF_ASSERT(msg_id < msg_count);

	if (msg_id < msg_count) {
		if (tx) {
			intstats_value_update(&stats[msg_id].timings_tx, *usecs);
			stats[msg_id].counts_tx++;
			if (rc != BCME_OK) {
				stats[msg_id].errors_tx++;
			}
		} else {
			intstats_value_update(&stats[msg_id].timings_rx, *usecs);
			stats[msg_id].counts_rx++;
			if (rc != BCME_OK) {
				stats[msg_id].errors_rx++;
			}
		}
	}

}

#define TIMING_DEBUG_STOP(_tdli, _var, _stats, _msgid, _msgcnt, _tx, _rc)  do { \
	td_timing_debug_stop((_tdli), &(_var), (_stats), (_msgid), (_msgcnt), (_tx), (_rc)); \
	} while (0)

#define TIMING_DEBUG_LOG(_tdli, s...) do { TAF_LINK_DEBUG((_tdli), s); } while (0)

#define TIMING_DEBUG_ADD(_count, _usecs) do { (_count) += (_usecs); } while (0)

#else
#define TIMING_DEBUG_START(_tdli, _var)
#define TIMING_DEBUG_STOP(_tdli, _var, _stats, _msgid, _msgcnt, _tx, _rc)
#define TIMING_DEBUG_LOG(_tdli, s...)
#define TIMING_DEBUG_ADD(_count, _usecs)
#endif /* not (TIMING_DEBUG_ENABLED) */

/***************************************************************************************************
 *
 * For identifying an SCB (or an RSB) across MAP and AAPs, we use the MAP side flow id.
 *
 * On the AAPs, we maintain a mapping table for fast lookups of the local flow id. This
 * table is populated with the local flow id when the MAP enables a traffic source on the
 * AAP. The MAP flow id is also stored on the AAP along with the scb, for use in AAP to MAP
 * messages.
 *
 * Since it is theoretically possible for the MAP and AAPs to have different wlc->maxscb values,
 * affecting the max flows, RSB_FLOWID_STARTID cutoff point, and even the "invalid flowid" value,
 * we adopt the MAXFLOWS value from the MAP (passed in the enable_ts message from the MAP) and
 * use our own "invalid flowid" constant internally in this compilation unit.
 *
 */
STATIC_ASSERT(SCB_USER_FLOWID_STARTID > TAF_DELEGATE_SCB_FLOWID_INVALID) /* flowid 0 is not valid */
STATIC_ASSERT(SCB_USER_FLOWID_TOTAL < (1<<12));	/* Only 12 bits available (for bulk updates) */

static int taf_delegate_rpc_init(wlc_taf_delegate_info_t *tdi, mlo_link_id_t peer);
static void taf_delegate_rpc_deinit(wlc_taf_delegate_info_t *tdi);

static bool
td_map_flowid_is_valid(wlc_taf_delegate_info_t *tdi, uint16 map_flowid)
{
	return (tdi->flow_map &&
		(map_flowid > TAF_DELEGATE_SCB_FLOWID_INVALID) &&
		(map_flowid < tdi->flow_map->maxflows));
}

static inline unsigned
td_flow_map_size(uint16 maxflows)
{
	return sizeof(wlc_taf_delegate_flow_map_t) + sizeof(uint16) * maxflows;
}

static wlc_taf_delegate_flow_map_t *
td_flow_map_create(wlc_taf_delegate_info_t *tdi, uint16 maxflows)
{
	wlc_taf_delegate_flow_map_t *flow_map;

	TAF_ASSERT(maxflows != 0);
	unsigned maplen = td_flow_map_size(maxflows);

	TAF_DELEGATE_DEBUG(tdi, "allocating flow map for %u entries (%u bytes)\n",
			maxflows, maplen);

	flow_map = MALLOCZ(tdi->wlc->osh, maplen);
	if (flow_map) {
		flow_map->maxflows = maxflows;
	} else {
		TAF_DELEGATE_ERROR(tdi, "failed to allocate %u bytes, maxflows %u\n",
				maplen, maxflows);
	}
	return flow_map;
}

static void
td_flow_map_destroy(wlc_taf_delegate_info_t *tdi)
{
	if (tdi->flow_map) {
		TAF_DELEGATE_DEBUG(tdi, "freeing flow map\n");
		MFREE(tdi->wlc->osh, tdi->flow_map, td_flow_map_size(tdi->flow_map->maxflows));
		tdi->flow_map = NULL;
	}
}

static uint16 BCMFASTPATH
td_flow_map_maxflows(wlc_taf_delegate_info_t *tdi)
{
	return (tdi->flow_map) ? tdi->flow_map->maxflows : 0;
}

static int BCMFASTPATH
td_flow_map_update(wlc_taf_delegate_info_t *tdi, uint16 map_flowid, uint16 local_flowid)
{
	if (tdi->flow_map && td_map_flowid_is_valid(tdi, map_flowid)) {
		if (tdi->flow_map->local_flowid[map_flowid] != local_flowid) {
			tdi->update_database_dma_entries = TRUE;
		}
		tdi->flow_map->local_flowid[map_flowid] = local_flowid;
		return BCME_OK;
	}

	TAF_DELEGATE_ERROR(tdi, "cannot update flow map[%u] to %u%s\n",
			map_flowid, local_flowid, (tdi->flow_map) ? "":" (no flow map)");

	return BCME_ERROR;
}

static uint16 BCMFASTPATH
td_flow_map_lookup(wlc_taf_delegate_info_t *tdi, uint16 map_flowid)
{
	if (tdi->flow_map && td_map_flowid_is_valid(tdi, map_flowid)) {
		return tdi->flow_map->local_flowid[map_flowid];
	}

	TAF_DELEGATE_ERROR(tdi, "cannot lookup flow map[%u]%s\n", map_flowid,
			(tdi->flow_map) ? "" : " (no flow map)");

	return TAF_DELEGATE_SCB_FLOWID_INVALID;
}

typedef struct {
	uint16 map_flowid;	/*  MAP side flow id, for fast SCB/RSB lookup */
} td_scb_lookup_key_t;

#if TAF_DELEGATE_DEBUG_ENABLED
typedef enum {
	td_scb_key_type_invalid,
	td_scb_key_type_scb,
	td_scb_key_type_rsb
} td_scb_key_type_t;

static td_scb_key_type_t BCMFASTPATH
td_scb_key_type(wlc_taf_delegate_info_t *tdi, uint16 map_flowid)
{
	wlc_info_t *wlc = tdi->wlc;

	if (WLC_IS_MLC_MAIN(wlc)) {

		if ((map_flowid < SCB_USER_FLOWID_STARTID) ||
			(map_flowid >= SCB_MAX_FLOWS(wlc->maxscb))) {
			return td_scb_key_type_invalid;
		}

#if defined(WDS_FREXP)
		if (map_flowid >= RSB_FLOWID_STARTID(wlc)) {
			return td_scb_key_type_rsb;
		}
#endif /* defined(WDS_FREXP */
		return td_scb_key_type_scb;
	}

	/* AAP side categorization relies on the MAP-provided maxflows value */

	if ((!tdi->flow_map) ||
		(map_flowid < SCB_USER_FLOWID_STARTID) ||
		(map_flowid >= td_flow_map_maxflows(tdi))) {

		return td_scb_key_type_invalid;
	}

#if defined(WDS_FREXP)
	if (map_flowid >= td_flow_map_maxflows(tdi) - WDS_RSB_MAX_FLOWS) {
		return td_scb_key_type_rsb;
	}
#endif /* defined(WDS_FREXP */

	return td_scb_key_type_scb;

}

#if defined(WDS_FREXP)
static wds_rsb_t * BCMFASTPATH
td_index_to_rsb(wlc_taf_delegate_info_t *tdi, uint16 map_flowid)
{
	uint16 local_flowid;

	if (WLC_IS_MLC_MAIN(tdi->wlc)) {
		local_flowid = map_flowid;
	} else {
		local_flowid = td_flow_map_lookup(tdi, map_flowid);
	}

	if (local_flowid != TAF_DELEGATE_SCB_FLOWID_INVALID) {
		return wlc_rsb_flowid_lookup(tdi->wlc, local_flowid);
	}
	return NULL;
}
#endif	/* defined(WDS_FREXP) */
#endif /* (TAF_DELEGATE_DEBUG_ENABLED) */

static uint16 BCMFASTPATH
td_scb_to_index(wlc_taf_delegate_info_t *tdi, scb_t *scb)
{
	uint16 local_flowid = SCB_FLOWID(scb);

	if (WLC_IS_MLC_MAIN(tdi->wlc)) {
		return local_flowid;
	}

	/* AAP side takes the map flowid from the scb TAF cubby */

	if (tdi->flow_map) {
		taf_scb_cubby_t *scb_taf = SCB_TAF_CUBBY(tdi->wlc->taf_handle, scb);
		if (scb_taf) {
			return scb_taf->delegate_info.aap.map_flowid;
		}
	}
	return TAF_DELEGATE_SCB_FLOWID_INVALID;

}

static scb_t * BCMFASTPATH
td_index_to_scb(wlc_taf_delegate_info_t *tdi, uint16 map_flowid)
{
	uint16 local_flowid;

	if (WLC_IS_MLC_MAIN(tdi->wlc)) {
		return wlc_scb_flowid_lookup(tdi->wlc, map_flowid);
	}

	/* AAP side needs to translate the map flowid to a local flowid */

	local_flowid = td_flow_map_lookup(tdi, map_flowid);
	if (local_flowid != TAF_DELEGATE_SCB_FLOWID_INVALID) {

		return wlc_scb_flowid_lookup(tdi->wlc, local_flowid);
	}

	return NULL;
}

static void BCMFASTPATH
td_scb_key_setup(wlc_taf_delegate_info_t *tdi, scb_t *scb, td_scb_lookup_key_t *key)
{
	key->map_flowid = td_scb_to_index(tdi, scb);
}

static scb_t * BCMFASTPATH
td_scb_key_lookup(wlc_taf_delegate_info_t *tdi, td_scb_lookup_key_t *key)
{
	return td_index_to_scb(tdi, key->map_flowid);
}

#if TAF_DELEGATE_DEBUG_ENABLED
#define TD_SCB_KEY_FORMAT	"[map_flowid %u]"
#define TD_SCB_KEY_PARAMS(k)	(k)->map_flowid
#endif /* TAF_DELEGATE_DEBUG_ENABLED */

/***************************************************************************************************
 *
 * Flow info (l1/l2 packet counts, packet size, and aggsf for each scb/tid). 64 bits each.
 *
 * Saving some memory by not storing reserved or internal scb info, and adjusting the index
 * into our array accordingly.
 *
 * +-----------------------+
 * | SCB_FLOWID_RSVD_TOTAL | (not stored)
 * +-----------------------+
 * |  user (scb) flow ids  |
 * |           .           | (storing 8 tids per "flowid")
 * |     (wlc->maxscb)     |
 * +-----------------------+
 * | internal scb flow ids | (not stored)
 * +-----------------------+
 * |   RSB_FLOWID_STARTID  |
 * |           .           | (storing 8 tids per "flowid")
 * |  (WDS_RSB_MAX_FLOWS)  |
 * +-----------------------+
 *
 *
 */

static inline uint16
td_database_scb_count(wlc_taf_delegate_info_t *tdi)
{
	return tdi->map_scb_count;
}

static inline map_flowid_t
td_database_scb_first_flowid(wlc_taf_delegate_info_t *tdi)
{
	return tdi->map_scb_first;
}

static inline map_flowid_t
td_database_scb_last_flowid(wlc_taf_delegate_info_t *tdi)
{
	return td_database_scb_first_flowid(tdi) + td_database_scb_count(tdi) - 1;
}

static inline uint16
td_database_scb_first_index(wlc_taf_delegate_info_t *tdi)
{
	return 0;
}

static inline uint16
td_database_scb_last_index(wlc_taf_delegate_info_t *tdi)
{
	return td_database_scb_first_index(tdi) + td_database_scb_count(tdi) - 1;
}

#if defined(WDS_FREXP)

static inline uint16 td_database_rsb_count(wlc_taf_delegate_info_t *tdi)
{
	return tdi->map_rsb_count;
}

static inline map_flowid_t
td_database_rsb_first_flowid(wlc_taf_delegate_info_t *tdi)
{
	return tdi->map_rsb_first;
}

static inline map_flowid_t
td_database_rsb_last_flowid(wlc_taf_delegate_info_t *tdi)
{
	return td_database_rsb_first_flowid(tdi) + td_database_rsb_count(tdi) - 1;
}

static inline uint16
td_database_rsb_first_index(wlc_taf_delegate_info_t *tdi)
{
	return td_database_scb_last_index(tdi) + 1;
}

static inline uint16
td_database_rsb_last_index(wlc_taf_delegate_info_t *tdi)
{
	return td_database_rsb_first_index(tdi) + td_database_rsb_count(tdi) - 1;
}

static inline bool td_database_index_is_rsb(wlc_taf_delegate_info_t *tdi, uint16 index)
{
	index /= NUMPRIO;
	return ((index >= td_database_rsb_first_index(tdi)) &&
		(index <= td_database_rsb_last_index(tdi)));
}

static inline bool td_database_flowid_is_rsb(wlc_taf_delegate_info_t *tdi, map_flowid_t mfid)
{
	return ((mfid >= td_database_rsb_first_flowid(tdi)) &&
		(mfid <= td_database_rsb_last_flowid(tdi)));
}

#endif /* WDS_FREXP */

/* return the maximum number of entries (= SCB + RSB) the database can hold */
static uint16 BCMFASTPATH
td_database_entry_count(wlc_taf_delegate_info_t *tdi)
{
	uint max_flows = td_database_scb_count(tdi);
#ifdef WDS_FREXP
	max_flows += td_database_rsb_count(tdi);
#endif
	return max_flows;
}

static inline bool td_database_index_is_scb(wlc_taf_delegate_info_t *tdi, uint16 index)
{
	index /= NUMPRIO;
	return ((index >= td_database_scb_first_index(tdi)) &&
		(index <= td_database_scb_last_index(tdi)));
}

static inline bool td_database_flowid_is_scb(wlc_taf_delegate_info_t *tdi, map_flowid_t mfid)
{
	return ((mfid >= td_database_scb_first_flowid(tdi)) &&
		(mfid <= td_database_scb_last_flowid(tdi)));
}

/* return the DMA transfer size (number of flows, times number of TIDs) */
static inline uint16
td_database_dma_size(wlc_taf_delegate_info_t *tdi)
{
	return sizeof(*tdi->delegate_database) * td_database_entry_count(tdi) * NUMPRIO;
}

/* convert a flowid (identifying an SCB/RSB) to an index to the tid 0 entry into our database */
static int BCMFASTPATH
td_database_id2index(wlc_taf_delegate_info_t *tdi, map_flowid_t map_flowid)
{
	wlc_info_t *wlc = tdi->wlc;

	BCM_REFERENCE(wlc);
	if (td_database_flowid_is_scb(tdi, map_flowid)) {

		return (td_database_scb_first_index(tdi)
			+ map_flowid
			- td_database_scb_first_flowid(tdi)) * NUMPRIO;
	}
#ifdef WDS_FREXP
	if (td_database_flowid_is_rsb(tdi, map_flowid)) {
		return (td_database_rsb_first_index(tdi)
			+ map_flowid
			- td_database_rsb_first_flowid(tdi)) * NUMPRIO;
	}
#endif
	WL_TAFERR(wlc, "invalid flow id %u\n", map_flowid);
	WL_TAFERR(wlc, "scb flowids from %u to %u\n", td_database_scb_first_flowid(tdi),
		td_database_scb_last_flowid(tdi));
#if defined(WDS_FREXP)
	WL_TAFERR(wlc, "rsb flowids from %u to %u\n", td_database_rsb_first_flowid(tdi),
		td_database_rsb_last_flowid(tdi));
#endif
	return BCME_ERROR;
}

/* convert a database index to a map_flowid_t (an SCB/RSB), return flowid (stripped of TID) */
#if TAF_DELEGATE_DEBUG_ENABLED /* only used in dump function at this time */
static map_flowid_t BCMFASTPATH
td_database_index2id(wlc_taf_delegate_info_t *tdi, uint16 index)
{
	wlc_info_t *wlc = tdi->wlc;

	BCM_REFERENCE(wlc);
	if (td_database_index_is_scb(tdi, index)) {
		return td_database_scb_first_flowid(tdi)
			+ index / NUMPRIO - td_database_scb_first_index(tdi);
	}
#ifdef WDS_FREXP
	if (td_database_index_is_rsb(tdi, index)) {
		return td_database_rsb_first_flowid(tdi)
			+ index / NUMPRIO - td_database_rsb_first_index(tdi);
	}
#endif
	WL_TAFERR(wlc, "invalid index %u, max is %u\n", index, td_database_entry_count(tdi) - 1);
	return SCB_FLOWID_INVALID;
}
#endif /* TAF_DELEGATE_DEBUG_ENABLED */

static int BCMFASTPATH
td_database_index(wlc_taf_delegate_info_t *tdi, uint16 map_flowid, uint8 tid)
{
	TAF_ASSERT(tid < NUMPRIO);

	int index = td_database_id2index(tdi, map_flowid);
	if (index >= 0) {
		index = index + tid;
	}
	return index;
}

static void
td_database_free(wlc_taf_delegate_info_t *tdi)
{
	TAF_ASSERT(tdi->delegate_database != NULL);

	if (tdi->delegate_database) {
		wlc_info_t *wlc = tdi->wlc;

		TAF_DELEGATE_DEBUG(tdi, "freeing delegate database, %u bytes @%p\n",
			td_database_dma_size(tdi), tdi->delegate_database);

		MFREE(wlc->osh, tdi->delegate_database, td_database_dma_size(tdi));
		tdi->delegate_database = NULL;
	}
}

static int
td_database_alloc(wlc_taf_delegate_info_t *tdi)
{
	wlc_info_t *wlc = tdi->wlc;
	uint dti_size;

	dti_size = td_database_dma_size(tdi);

	TAF_ASSERT(tdi->delegate_database == NULL);

	tdi->delegate_database = MALLOCZ(wlc->osh, dti_size);
	if (!tdi->delegate_database) {

		WL_ERROR(("wl%d: %s: out of mem to allocate %u bytes, malloced %d bytes\n",
				wlc->pub->unit, __FUNCTION__, dti_size, MALLOCED(wlc->pub->osh)));

		return BCME_NOMEM;
	}

	TAF_DELEGATE_DEBUG(tdi, "Allocated %u bytes @%p for traffic info "
		"(%u scb + %u rsb -> %u * %u prios -> %u flows)\n",
		dti_size,
		tdi->delegate_database,
		td_database_scb_count(tdi),
#if defined(WDS_FREXP)
		td_database_rsb_count(tdi),
#else
		0,
#endif
		td_database_entry_count(tdi),
		NUMPRIO,
		td_database_entry_count(tdi) * NUMPRIO);

	return BCME_OK;
}

/*
 * For a start, update the delegate traffic info database when requested, ie:
 *  - when sending a remote trigger, update the whole database
 *  - when sending an eops response, update the whole database
 *  - when decrementing the L2 count for a flow, update that specific flow only
 *  This is only done on the MAP side.
 *
 * Eventually we may want to keep the actual values on the MAP in that database, to avoid having
 * to maintain a separate copy - that way, it will always be up to date, and use memory only for
 * a single copy.
 *
 * On the AAPs, we always need to DMA the data across - either in bulk as we do now, or possibly
 * for each individual scb when requested (ie, fetch only active flows). Need to evaluate the dma
 * overhead for transferring a single flow (scb,tid) or a full scb (scb, tids 0-7) to determine
 * if that is preferable to transferring the entire database.
 */
typedef enum {
	map_flow_action_clear,
	map_flow_action_prime,
	map_flow_action_update,
	map_flow_action_update_l2
} map_flow_action_t;

static int BCMFASTPATH
td_database_update_map_flow(wlc_taf_delegate_info_t *tdi, uint16 flowid, int tid,
		map_flow_action_t action, bool is_full_update, uint32 count)
{
	wlc_taf_info_t *taf_info = tdi->taf_info;
	taf_ias_get_delegate_traffic_t request;
	taf_delegate_traffic_info_t *ti;
	int rc;

	ti = wlc_taf_delegate_database_entry(tdi, flowid, tid);
	if (!ti) {
		TAF_DELEGATE_ERROR(tdi, "Failed to get database entry(%u, %d)\n", flowid, tid);
		return BCME_NOTFOUND;
	}

	CALL_DEBUG_START(tdi, usecs);

	switch (action) {

	case map_flow_action_update_l2:
		/* update L2 packet count only, using passed value */
		ti->level2 = count;
		break;

	case map_flow_action_update:
		/* fetch the data before updating it, as DMA can intervene any time */
		request.tid = tid;
		rc = wlc_taf_scb_state_update(taf_info, flowid,
			TAF_NO_SOURCE, TAF_PARAM(&request),
			TAF_SCBSTATE_GET_DELEGATE_TRAFFIC);

		if (rc == BCME_OK) {

			/* invalidate data in case a DMA fetches it before it is fully updated */
			*(volatile uint8 *)&ti->aggsf = 0;
			ti->level1 = request.traffic_info.level1;
			ti->level2 = request.traffic_info.level2;
			ti->pktsize = request.traffic_info.pktsize;
			/* write the last byte, validating the data */
			*(volatile uint8 *)&ti->aggsf = request.traffic_info.aggsf;
		} else {
			ti->aggsf = 0; /* just invalidate the data */
		}
		break;

	case map_flow_action_clear:
		bzero(ti, sizeof(*ti));
		break;

	case map_flow_action_prime:
		bzero(ti, sizeof(*ti));
		ti->pktsize = TAF_PKT_SIZE_DEFAULT_DL;
		ti->aggsf = 1;
		break;
	}

	if (!is_full_update) {
		CALL_DEBUG_STOP(tdi, usecs, taf_delegate_call_type_db_update_flow);
	}

	return BCME_OK;
}

static int BCMFASTPATH
td_database_update_map(wlc_taf_delegate_info_t *tdi)
{
	wlc_info_t *wlc = tdi->wlc;
	struct scb_iter scbiter;
	scb_t *scb;

	TAF_ASSERT(tdi->delegate_database);
	if (!tdi->delegate_database) {
		return BCME_NOMEM;
	}

	CALL_DEBUG_START(tdi, usecs);

	FOREACHSCB(wlc->scbstate, &scbiter, scb) {

		if (SCB_IS_UNUSABLE(scb) || SCB_INTERNAL(scb) || !SCB_MLD_MLINK(scb)) {
			continue;
		}

		for (uint8 tid = 0; tid < NUMPRIO; ++tid) {
			td_database_update_map_flow(tdi, SCB_FLOWID(scb), tid,
				map_flow_action_update, TRUE, 0);
		} /* for each tid */

#ifdef WDS_FREXP
		{
			wds_rsb_t* rsb = wlc_wds_rsb_lkp(scb);
			while (rsb) {
				for (uint8 tid = 0; tid < NUMPRIO; ++tid) {
					td_database_update_map_flow(tdi, RSB_FLOWID(rsb), tid,
						map_flow_action_update, TRUE, 0);
				} /* for each tid */
				rsb = rsb->next;
			} /* for all rsb */
		}
#endif /* WDS_FREXP */

	} /* for each scb */

	CALL_DEBUG_STOP(tdi, usecs, taf_delegate_call_type_db_update_full);

	return BCME_OK;
}

static void
td_database_dma_entry_destroy(wlc_taf_delegate_info_t *tdi)
{
	if (tdi->delegate_database_dma_entry) {
		uint size = tdi->database_dma_entry_max_cnt * sizeof(taf_delegate_dma_entry_t);

		MFREE(tdi->wlc->osh, tdi->delegate_database_dma_entry, size);

		tdi->delegate_database_dma_entry = NULL;
	}
}

static int BCMFASTPATH
td_database_update_dma_entries(wlc_taf_delegate_info_t *tdi)
{
	taf_delegate_dma_entry_t *dma_entry;
	uint16 maxflows = td_flow_map_maxflows(tdi);
	/* Number of bytes per one FLOWID */
	const uint16 bytes_per_flowid = (sizeof(taf_delegate_traffic_info_t) * NUMPRIO);
	/* Number of FLOWIDs that can be accomodated in one DMA request */
	const uint16 flows_per_dma_entry = (MLC_ACCESS_DMA_MAX / bytes_per_flowid);
	uint16 flowid, startflowid;
	int16  endflowid;

	TAF_ASSERT(mlo_is_map_FD(tdi->wlc->mlc_dev));
	if (tdi->flow_map == NULL) {
		return BCME_ERROR;
	}

	tdi->database_dma_entry_cnt = 0;
	if (tdi->delegate_database_dma_entry == NULL) {
		uint16 size;

		tdi->database_dma_entry_max_cnt =
			(maxflows + flows_per_dma_entry - 1) / flows_per_dma_entry;

		size = tdi->database_dma_entry_max_cnt * sizeof(taf_delegate_dma_entry_t);

		tdi->delegate_database_dma_entry = MALLOCZ(tdi->wlc->osh, size);
		if (tdi->delegate_database_dma_entry == NULL) {
			TAF_DELEGATE_ERROR(tdi, "database DMA allocation failed\n");
			return BCME_NOMEM;
		}
	}

	endflowid = -1;
	flowid = startflowid = 0;

	do {
		/* If found a valid local flowid that update the start and end flow ids
		 * so that a dma entry start offset and bytes can be updated
		 */
		if (tdi->flow_map->local_flowid[flowid] != TAF_DELEGATE_SCB_FLOWID_INVALID) {
			if (startflowid > endflowid) {
				startflowid = flowid;
			}
			endflowid = flowid;
		}

		flowid++;

		/* Populate dma entry if
		 *  - active flowid is detected AND
		 *  - (MAX contiguous FLOWIDs it can accomodate is met OR
		 *     Reached End of SCB flowids (RSB flowids will go as separate dma entry) OR
		 *     Reached end of FLOWIDs)
		 */
		if ((endflowid >= startflowid) &&
			(((flowid - startflowid) == flows_per_dma_entry) ||
			(flowid == td_database_scb_last_flowid(tdi) + 1) ||
			(flowid == maxflows))) {

			dma_entry = &tdi->delegate_database_dma_entry[tdi->database_dma_entry_cnt];

			dma_entry->start_offset = (td_database_id2index(tdi, startflowid) *
				sizeof(taf_delegate_traffic_info_t));
			dma_entry->bytes = ((endflowid - startflowid + 1) * bytes_per_flowid);

			TAF_ASSERT(dma_entry->bytes <= MLC_ACCESS_DMA_MAX);

			tdi->database_dma_entry_cnt++;
			endflowid = -1;
		}
	} while (flowid < maxflows);

	return BCME_OK;
}

static int BCMFASTPATH
td_database_update_aap(wlc_taf_delegate_info_t *tdi)
{
	int rc = BCME_OK;

	if (mlo_is_map_FD(tdi->wlc->mlc_dev)) {

		uint64 addr;
		haddr64_t haddr;

		TAF_ASSERT(tdi->delegate_database);
		if (!tdi->delegate_database) {
			return BCME_NOMEM;
		}

		if (HADDR64_IS_ZERO(tdi->delegate_database_map_ptr)) {
			/* No can do yet, need to get the address from the MAP first */
			return BCME_BADADDR;
		}

		 /* Pull the data from the MAP using DMA */

		wlc_taf_delegate_rpc_info_t *tdli = TAF_DELEGATE_LINK_INFO_P(tdi, MLO_MAP_LINKID);
		TAF_ASSERT(tdli);

		TIMING_DEBUG_START(tdli, usecs);

		if (tdi->update_database_dma_entries) {
			/* (Re)Populate DMA entries for Database pull */
			if ((rc = td_database_update_dma_entries(tdi)) != BCME_OK) {
				TAF_DELEGATE_ERROR(tdi, "couldn't update database dma entries\n");
				return rc;
			}
			tdi->update_database_dma_entries = FALSE;
		}

		HADDR64_TO_U64(tdi->delegate_database_map_ptr, addr);

		for (int idx = 0; idx < tdi->database_dma_entry_cnt; idx++) {
			HADDR64_FROM_U64(haddr,
				(addr + tdi->delegate_database_dma_entry[idx].start_offset));

			rc = wlc_taf_delegate_rpc_peer_dma_rd(tdli,
				haddr,
				tdi->delegate_database_dma_entry[idx].bytes,
				(((char *)tdi->delegate_database) +
				tdi->delegate_database_dma_entry[idx].start_offset));
			if (rc != BCME_OK) {
				TAF_DELEGATE_ERROR(tdi, "td database read failed\n");
			}
		}

		TIMING_DEBUG_STOP(tdli, usecs, tdli->stats.mlc_access,
			taf_delegate_mlc_access_type_dma_rd,
			taf_delegate_mlc_access_type_count, TRUE, rc);

		TIMING_DEBUG_LOG(tdli, "updated aap traffic info in %uus, status %d\n", usecs, rc);
	} else {
#if !defined(DONGLEBUILD)
		/*
		 * On NIC-only systems, we directly reference the NIC database, however we may
		 * learn about that only once MLO has synced, so we have already allocated the
		 * memory for holding the database. Once the MAP has set the global pointer we
		 * can free the AAP database.
		 */
		if (taf_delegate_shared_g.map_database && tdi->delegate_database) {

			TAF_DELEGATE_DEBUG(tdi,
				"AAP freeing %u bytes @%p (replaced by NIC MAP db @%p)\n",
				td_database_dma_size(tdi), tdi->delegate_database,
				taf_delegate_shared_g.map_database);

			TAF_ASSERT(taf_delegate_shared_g.map_database != tdi->delegate_database);

			td_database_free(tdi);

		}
#endif /* not DONGLEBUILD */
	}

	return rc;
}

static int
td_database_create(wlc_taf_delegate_info_t *tdi)
{
	int rc = td_database_alloc(tdi);

#if !defined(DONGLEBUILD)
	if (WLC_IS_MLC_MAIN(tdi->wlc)) {
		/*
		 * On the MAP, we set up a global pointer to the memory we allocated for AAPs to
		 * access the data directly.
		 */
		if (taf_delegate_shared_g.map_database != tdi->delegate_database) {
			taf_delegate_shared_g.map_database = tdi->delegate_database;
		}
	}
#endif /* not DONGLEBUILD */

	return rc;
}

static void
td_database_destroy(wlc_taf_delegate_info_t *tdi)
{
#if !defined(DONGLEBUILD)
	if (WLC_IS_MLC_MAIN(tdi->wlc)) {
		taf_delegate_shared_g.map_database = NULL;
	}
#endif /* not DONGLEBUILD */

	if (tdi->delegate_database) {
		td_database_free(tdi);
		tdi->delegate_database_cycle = 0;
		HADDR64_ZERO(tdi->delegate_database_map_ptr);
	}
}

/*
 * Clear the flow info database and its associated MAP DMA pointer (ie, for mlo role switch).
 *
 * On the MAP, the DMA pointer is not used. AAPs will request it from the MAP if it is NULL.
 *
 */
static void
td_database_reset(wlc_taf_delegate_info_t *tdi)
{
	if (!HADDR64_IS_ZERO(tdi->delegate_database_map_ptr)) {

		TAF_DELEGATE_DEBUG(tdi, "resetting dma ptr "HADDR64_FMT"\n",
			HADDR64_VAL(tdi->delegate_database_map_ptr));

		HADDR64_ZERO(tdi->delegate_database_map_ptr);

	}

	if (tdi->delegate_database) {
		TAF_DELEGATE_DEBUG(tdi, "clearing database (%u bytes @%p)\n",
			td_database_dma_size(tdi), tdi->delegate_database);

		tdi->delegate_database_cycle = 0;
		bzero(tdi->delegate_database, td_database_dma_size(tdi));
		if (WLC_IS_MLC_MAIN(tdi->wlc)) {
			td_database_update_map(tdi);
		}
	}

#if !defined(DONGLEBUILD)
	if (WLC_IS_MLC_MAIN(tdi->wlc)) {
		taf_delegate_shared_g.map_database = NULL;
	}
#endif /* not DONGLEBUILD */

}

/***************************************************************************************************
 *
 * Structure definitions for generic messages. These are short send-and-forget messages intended
 * to trigger some action on the peer, intended to be sent synchronously or asynchronously. Must
 * be at most 10 bytes to fit in the sync messages. Also must be packed to fit in there.
 */
#include <packed_section_start.h>
typedef BWL_PRE_PACKED_STRUCT struct {
	taf_delegate_generic_msg_type_t msgtype : 16;
	td_scb_lookup_key_t key;
	uint8 key_is_valid;	/* if not set, scb/rsb is NULL */
	int8 tid;		/* tid (including signed ALLPRIO) */
	uint32 p1;	/* 32 bits of message specific data */
} BWL_POST_PACKED_STRUCT taf_delegate_generic_message_t;
#include <packed_section_end.h>
/***************************************************************************************************
 *
 * Structure definitions for synchronous requests and results.
 *
 * These rely on mlo, which itself is based on mlc, which sits atop 4 32-bit hardware registers.
 *
 * The first register is reserved for mlc purposes (axi addressing, sequence numbers etc).
 *
 * For the requests, the first byte of the second register is reserved for mlo purposes, ie,
 * storing the mlo message type (here the mlo message type indicates a TAF message), and the
 * second byte is reserved for our own rpc message type, which leaves us 10 bytes for passing
 * any request data.
 *
 * For responses, all three registers are available.
 *
 */
typedef union {

	taf_delegate_rpc_sync_request_t rpc_request;

	struct {
		uint16 __reserved__;	/* reserved for mlc/rpc */
		uint16 unused;
		uint32 echo1;
		uint32 echo2;
	} ping_request;

	struct {
		uint16 __reserved__;	/* reserved for mlc/rpc */
		td_scb_lookup_key_t key;
		uint16 requested_count;	/* requested packet count */
		uint8 tid;
#if TAF_DELEGATE_MLC_DEBUG_ENABLED
		uint8 filler_1;
		uint32 request_id;
#endif /* TAF_DELEGATE_MLC_DEBUG_ENABLED */
	} release_request;

	struct {
		uint16 __reserved__;	/* reserved for mlc/rpc */
		taf_delegate_generic_message_t message;
	} generic;

} taf_delegate_sync_request_t;

STATIC_ASSERT(sizeof(taf_delegate_sync_request_t) == sizeof(taf_delegate_rpc_sync_request_t));

typedef union {

	taf_delegate_rpc_sync_results_t rpc_results;

	struct {
		uint32 local_time;
		uint32 echo1;
		uint32 echo2;
	} ping_response;

	struct {
		uint16 accepted_count[TAF_NUM_TRAFFIC_LEVELS];
#if TAF_DELEGATE_MLC_DEBUG_ENABLED
		uint16 filler_1;
		uint32 response_id;
#endif /* TAF_DELEGATE_MLC_DEBUG_ENABLED */
	} release_response;

} taf_delegate_sync_results_t;

STATIC_ASSERT(sizeof(taf_delegate_sync_results_t) == sizeof(taf_delegate_rpc_sync_results_t));

/***************************************************************************************************
 *
 * Structure definitions for asynchronous messages.
 *
 * These consist of a header field reserved for the rpc layer, and the actual message.
 *
 */

typedef enum {
	td_ts_action_none,
	td_ts_action_enable,
	td_ts_action_disable
} td_ts_action_t;

typedef struct {
	taf_delegate_rpc_async_req_header_t header;	/* standard async message header */
	struct ether_addr mld_ea;			/* MLD mac address */
	uint8 tid;					/* TID being enabled or disabled */
	td_ts_action_t action : 8;			/* What action to perform on the ts */
} taf_delegate_async_enable_ts_msg_t;

typedef struct {
	taf_delegate_rpc_async_req_header_t header;	/* standard async message header */
	taf_delegate_generic_message_t message;
} taf_delegate_async_generic_message_t;

typedef struct {
	taf_delegate_rpc_async_req_header_t header;	/* standard async message header */
	haddr64_t remote_sched_inflight_addr;
	haddr64_t remote_sched_hpp_inflight_addr;
	haddr64_t database_dma_addr;
	uint16 map_scb_first;
	uint16 map_scb_count;
	uint16 map_rsb_first;
	uint16 map_rsb_count;
} taf_delegate_async_memory_t;

/***************************************************************************************************
 *
 * delegate debug functions
 */

#if TAF_DELEGATE_DEBUG_ENABLED
static const char * BCMFASTPATH
taf_delegate_async_msg_type_name(taf_delegate_async_msg_type_t t)
{
#define MAGIC(word) [taf_delegate_async_msg_type_##word] = #word

	static const char *names[] = {
			MAGIC(enable_ts),
			MAGIC(generic_message),
			MAGIC(memory),
	};

	STATIC_ASSERT(ARRAYSIZE(names) == taf_delegate_async_msg_type_count);

	return (t < taf_delegate_async_msg_type_count) ? names[t] : "?";

#undef MAGIC
}

static const char * BCMFASTPATH
taf_delegate_sync_req_type_name(taf_delegate_sync_req_type_t t)
{
#define MAGIC(word) [taf_delegate_sync_req_type_##word] = #word

	static const char *names[] = {
			MAGIC(ping),
			MAGIC(release),
			MAGIC(generic_message),
	};

	STATIC_ASSERT(ARRAYSIZE(names) == taf_delegate_sync_req_type_count);

	return (t < taf_delegate_sync_req_type_count) ? names[t] : "?";

#undef MAGIC
}

static const char * BCMFASTPATH
taf_delegate_generic_message_name(taf_delegate_generic_msg_type_t m)
{
#define MAGIC(word) [taf_delegate_generic_msg_type_##word] = #word

	static const char *names[] = {
			MAGIC(remote_schedule),
			MAGIC(eops_request),
			MAGIC(eops_response),
			MAGIC(data_block),
			MAGIC(flow_control),
			MAGIC(get_map_dmaptr),
	};

	STATIC_ASSERT(ARRAYSIZE(names) == taf_delegate_generic_msg_type_count);

	return (m < taf_delegate_generic_msg_type_count) ? names[m] : "?";

#undef MAGIC
}

static const char *
td_mlc_access_message_name(taf_delegate_mlc_access_type_t m)
{
#define MAGIC(word) [taf_delegate_mlc_access_type_##word] = #word

	static const char *names[] = {
			MAGIC(dma_rd),
	};

	STATIC_ASSERT(ARRAYSIZE(names) == taf_delegate_mlc_access_type_count);

	return (m < taf_delegate_mlc_access_type_count) ? names[m] : "?";

#undef MAGIC

}

#endif /* (TAF_DELEGATE_DEBUG_ENABLED) */

/***************************************************************************************************
 *
 * Async requests
 *
 */
static int BCMFASTPATH
wlc_taf_delegate_send_async_message(wlc_taf_delegate_rpc_handle_t h, void *data, unsigned len)
{
	wlc_taf_delegate_rpc_info_t *tdli = h;
	int rc;

	if (!tdli || tdli->link_state == taf_delegate_rpc_state_disabled ||
			TAF_DELEGATE_IS_DISABLED(tdli->delegate_info)) {
		return BCME_DISABLED;
	}

	TIMING_DEBUG_START(tdli, usecs);

	rc = wlc_taf_delegate_rpc_send_async(h, data, len);

	taf_delegate_rpc_async_req_header_t *header = data;
	BCM_REFERENCE(header);

	TIMING_DEBUG_STOP(tdli, usecs, tdli->stats.async, header->type,
			taf_delegate_async_msg_type_count, TRUE, rc);

	TIMING_DEBUG_LOG(tdli,
		"completed async send request type %s, idx 0x%x, time %uus, status %d\n",
		taf_delegate_async_msg_type_name(header->type), header->sched_index, usecs, rc);

	if (rc != BCME_OK) {
		TAF_DELEGATE_ERROR(tdli->delegate_info,
			"mlc async send to link %u, bad status %d\n",
			tdli->link_id, rc);
	}
	return rc;
}

/***************************************************************************************************
 *
 * Async message handlers, processing specific async messages on the receiving end.
 *
 */

/***************************************************************************************************
 *
 * Enable the AAP delegate traffic Source. Requested on the MAP, handled on an AAP.
 *
 * The `enable_ts` message is the very first message sent from the MAP to an AAP. It conveys
 * the MLD address as well as the MAP side flow id and max flows, which we use to set up our
 * flow mapping table for use in subsequent requests.
 *
 */
#if (TAF_DELEGATE_DEBUG_ENABLED && (TAF_LOG_CAPABLE || defined(TAF_USE_EVENT_LOG)))
static const char *
td_ts_action_name(td_ts_action_t action)
{
	switch (action) {
	case td_ts_action_none: return "none";
	case td_ts_action_enable: return "enable";
	case td_ts_action_disable: return "disable";
	}
	return "invalid";
}
#endif /* TAF_DELEGATE_DEBUG_ENABLED */

static void BCMFASTPATH
td_taf_link_state_update(wlc_taf_delegate_info_t *tdi, scb_t *scb, uint8 tid,
	taf_link_state_t state, taf_traffic_level_t level)
{
	wlc_taf_info_t *taf_info = tdi->wlc->taf_handle;
	taf_scb_cubby_t *scb_taf;

	if (SCB_IS_UNUSABLE(scb)) {
		return;
	}

	scb_taf = SCB_TAF_CUBBY(taf_info, scb);
	if (scb_taf) {
		taf_traffic_map_t cur_tidmap;
		taf_traffic_map_t new_tidmap;
		taf_source_index_public_t source;

		TAF_ASSERT(level == TAF_TRAFFIC_LEVEL1 || level == TAF_TRAFFIC_LEVEL2);

		source = (level == TAF_TRAFFIC_LEVEL1) ? TAF_DELEGATE1 : TAF_DELEGATE2;

		cur_tidmap = scb_taf->delegate_info.aap.active_tids_per_level[level];

		switch (state) {

		case TAF_LINKSTATE_ACTIVE:
			new_tidmap = cur_tidmap | (1 << tid);
			break;

		case TAF_LINKSTATE_NOT_ACTIVE:
			new_tidmap = cur_tidmap & ~(1 << tid);
			break;

		default:
			TAF_DELEGATE_ERROR(tdi, "Unexpected link state %d\n", state);
			TAF_ASSERT(0);
			return;
		}

		scb_taf->delegate_info.aap.active_tids_per_level[level] = new_tidmap;

		/* update delegate level if it changed state */

		if (cur_tidmap ^ new_tidmap) {

			wlc_taf_scb_state_update(taf_info, SCB_FLOWID(scb), source, NULL,
				new_tidmap ? TAF_SCBSTATE_SOURCE_ENABLE
					: TAF_SCBSTATE_SOURCE_DISABLE);

			wlc_taf_link_state(taf_info, scb, tid, source, state);
		}
	}
}

int
wlc_taf_delegate_aap_update_scb_map_flowid(wlc_taf_info_t *taf_info,
	taf_scb_cubby_t* scb_taf, uint16 map_flowid, uint16 map_maxflows)
{
	wlc_taf_delegate_info_t *tdi = taf_info->delegate_info;

	if (TAF_DELEGATE_IS_DISABLED(tdi)) {
		return BCME_DISABLED;
	}
	/* Create the MAP-flowid to AAP-flowid mapping table if needed */

	if (!tdi->flow_map && map_maxflows) {
		tdi->flow_map = td_flow_map_create(tdi, map_maxflows);
		if (!tdi->flow_map) {
			TAF_DELEGATE_ERROR(tdi, "No memory for TD flow map\n");
			return BCME_NOMEM;
		}
		if (map_maxflows != td_flow_map_maxflows(tdi)) {
			TAF_DELEGATE_ERROR(tdi, "maxflows change on MAP from %u to %u (ignored)\n",
					td_flow_map_maxflows(tdi), map_maxflows);
		}
	}

	if (scb_taf && (scb_taf->delegate_info.aap.map_flowid != map_flowid)) {
		TAF_ASSERT(tdi->flow_map);
		TAF_ASSERT(!(td_map_flowid_is_valid(tdi, scb_taf->delegate_info.aap.map_flowid) &&
				td_map_flowid_is_valid(tdi, map_flowid)));
		TAF_DELEGATE_DEBUG(tdi, MACF" updating scb map flow id from %u to %u\n",
			TAF_ETHERC(scb_taf),
			scb_taf->delegate_info.aap.map_flowid,
			map_flowid);

		if (td_map_flowid_is_valid(tdi, scb_taf->delegate_info.aap.map_flowid)) {
			td_flow_map_update(tdi,
				scb_taf->delegate_info.aap.map_flowid,
				TAF_DELEGATE_SCB_FLOWID_INVALID);
		}

		if (td_map_flowid_is_valid(tdi, map_flowid)) {
			td_flow_map_update(tdi, map_flowid, TAF_GET_FLOWID(scb_taf));
		}

		scb_taf->delegate_info.aap.map_flowid = map_flowid;
	}

	return BCME_OK;
}

static void BCMFASTPATH
td_taf_disable_ts(wlc_taf_delegate_info_t *tdi, scb_t *scb, uint8 tid,
	taf_traffic_level_t level)
{
	td_taf_link_state_update(tdi, scb, tid, TAF_LINKSTATE_NOT_ACTIVE, level);
}

static void BCMFASTPATH
td_taf_enable_ts(wlc_taf_delegate_info_t *tdi, scb_t *scb, uint8 tid,
	taf_traffic_level_t level)
{
	if (scb) {
		taf_scb_cubby_t *scb_taf = SCB_TAF_CUBBY(tdi->wlc->taf_handle, scb);

		if (scb_taf == NULL) {
			TAF_DELEGATE_DEBUG(tdi, "No SCB TAF cubby\n");
			return;
		}

		if (!td_map_flowid_is_valid(tdi, scb_taf->delegate_info.aap.map_flowid)) {
			TAF_DELEGATE_ERROR(tdi, "MAP flowid not valid\n");
			ASSERT(0);
			return;
		}
		td_taf_link_state_update(tdi, scb, tid, TAF_LINKSTATE_ACTIVE, level);
	}
}

static int BCMFASTPATH
taf_async_request_handler_enable_ts(wlc_taf_delegate_rpc_info_t *tdli,
		void *msgptr, unsigned msglen)
{
	taf_delegate_async_enable_ts_msg_t *msg = msgptr;
	wlc_taf_delegate_info_t *tdi = tdli->delegate_info;
	wlc_info_t *wlc = tdi->wlc;

	TAF_ASSERT(WLC_IS_MLC_AAP(wlc));

	if (msglen < sizeof(*msg)) {
		TAF_DELEGATE_ERROR(tdi,
			"message too short, expected %u, got %u\n", (unsigned)sizeof(*msg), msglen);
		return BCME_BADLEN;
	}

	TAF_DELEGATE_DEBUG(tdi, "MLD "MACF
		", tid %u action %s\n",
		ETHER_TO_MACF(msg->mld_ea), msg->tid, td_ts_action_name(msg->action));

	/* Look up the local scb using the mld address in the message */

	scb_t *scb = wlc_scb_get_mlo_scb_matching_link_ea(wlc, &msg->mld_ea);
	if (!scb) {
		TAF_DELEGATE_DEBUG(tdi, "no local flow associated with "MACF"\n",
			ETHER_TO_MACF(msg->mld_ea));
	}

	/* Handle the traffic source disable case - invalidate the flow map entry */

	if (msg->action == td_ts_action_disable) {
		td_taf_disable_ts(tdi, scb, msg->tid, TAF_TRAFFIC_LEVEL1);
		return BCME_OK;
	}

	TAF_ASSERT(msg->action == td_ts_action_enable);

	/* Handling the traffic source enable case */

	td_taf_enable_ts(tdi, scb, msg->tid, TAF_TRAFFIC_LEVEL1);

	return BCME_OK;
}

static int BCMFASTPATH
td_map_send_enable_ts(wlc_taf_delegate_rpc_info_t *tdli, struct scb *scb, uint8 tid,
		td_ts_action_t action)
{
	taf_delegate_async_enable_ts_msg_t request;

	TAF_ASSERT(tdli);
	TAF_ASSERT(scb);

	bzero(&request, sizeof(request));

	taf_delegate_rpc_async_header_setup(&request, taf_delegate_async_msg_type_enable_ts,
		tdli->taf_info->scheduler_index & 0xFFFF);

	eacopy(&scb->ea, &request.mld_ea);
	request.tid = tid;
	request.action = action;

	return wlc_taf_delegate_send_async_message(tdli, &request, sizeof(request));
}

/*
 * External API function for controlling level 2 delegate traffic source on the AAP.
 */
int BCMFASTPATH
wlc_taf_delegate_aap_update_ts_l2(wlc_taf_info_t *taf_info, scb_t *scb, int tid, bool enable)
{
	wlc_taf_delegate_info_t *tdi = taf_info->delegate_info;

	if (TAF_DELEGATE_IS_DISABLED(tdi)) {
		return BCME_DISABLED;
	}

	TAF_ASSERT(WLC_IS_MLC_AAP(TAF_WLCT(taf_info)));

	TAF_DELEGATE_DEBUG(tdi, "MLD "MACF", SCB "MACF", tid %u, %sable\n",
		ETHER_TO_MACF(scb->mld_addr), ETHER_TO_MACF(scb->ea),
		tid, enable ? "en":"dis");

	if (enable) {
		td_taf_enable_ts(tdi, scb, tid, TAF_TRAFFIC_LEVEL2);
	} else {
		td_taf_disable_ts(tdi, scb, tid, TAF_TRAFFIC_LEVEL2);
	}
	return BCME_OK;
}

/***************************************************************************************************
 *
 * Common function to send a fast sync request to a peer.
 */
static int BCMFASTPATH
taf_delegate_sync_request(wlc_taf_delegate_rpc_info_t *tdli,
		taf_delegate_sync_req_type_t req_type,
		taf_delegate_sync_request_t *request,
		taf_delegate_sync_results_t *results)
{
	int rc;

	if (TAF_DELEGATE_IS_DISABLED(tdli->delegate_info)) {
		return BCME_DISABLED;
	}

	TAF_ASSERT(req_type < taf_delegate_sync_req_type_count);

	/* Send the request to the peer associated with this tdi */
	TAF_LINK_DEBUG(tdli, "sending sync request type %s to link %s\n",
			taf_delegate_sync_req_type_name(req_type),
			wlc_taf_delegate_rpc_peer_name(tdli->link_id));

	TIMING_DEBUG_START(tdli, usecs);

	rc = wlc_taf_delegate_rpc_sync_request(tdli, req_type,
			(request) ? &request->rpc_request : NULL,
			(results) ? &results->rpc_results : NULL);

	TIMING_DEBUG_STOP(tdli, usecs, tdli->stats.sync, req_type,
			taf_delegate_sync_req_type_count, TRUE, rc);

	TIMING_DEBUG_LOG(tdli, "completed sync request type %s, time %uus, status %d\n",
			taf_delegate_sync_req_type_name(req_type), usecs, rc);

	TIMING_DEBUG_ADD(tdli->delegate_info->accum_mlc_sync_wait_time, usecs);

	return rc;

}

uint32 wlc_taf_delegate_get_mlc_wait_time(wlc_taf_delegate_info_t *tdi, bool clear)
{
#if TIMING_DEBUG_ENABLED
	uint32 usecs = tdi->accum_mlc_sync_wait_time;
	if (clear) {
		tdi->accum_mlc_sync_wait_time = 0;
	}
	return usecs;
#else
	return 0;
#endif
}

/*
 * All sync requests and their corresponding handlers are implemented using three functions:
 *
 * - The handler itself, invoked on the receiving end as a callback from the mlc layer. This
 *   function has a fixed signature. It processes the request data and sets up the response
 *   as quickly as possible. Should return BCME_OK to keep the mlc layer happy, any other
 *   return status will be fatal.
 *
 * - The internal requester function, setting up the request data and sending it on its way.
 *   This function is static, and assumes that it gets valid parameters, asserting if not.
 *
 * - The external requester function, verifying the parameters and returning a BCME error if
 *   they are not ok; returning the result from the internal requester function otherwise.
 */

/***************************************************************************************************
 *
 * Ping request. May be invoked on either MAP or AAP.
 *
 * Returns echo1 incremented by one, and echo2 decremented by one.
 *
 */
static int BCMFASTPATH
taf_sync_req_hndlr_ping(wlc_taf_delegate_rpc_info_t *tdli,
		taf_delegate_sync_request_t *request,
		taf_delegate_sync_results_t *results)
{
	TAF_LINK_DEBUG(tdli, "(0x%08x, 0x%08x) handled on %cAP\n",
			request->ping_request.echo1,
			request->ping_request.echo2,
			((WLC_IS_MLC_MAIN(tdli->delegate_info->wlc)) ? 'M':'A'));

	TAF_ASSERT(results);
	if (results) {
		results->ping_response.local_time = (time_us_t)OSL_SYSUPTIME_US();
		results->ping_response.echo1 = request->ping_request.echo1+1;
		results->ping_response.echo2 = request->ping_request.echo2-1;
	}
	return BCME_OK;
}

static int BCMFASTPATH
taf_delegate_ping(wlc_taf_delegate_rpc_info_t *tdli)
{
	taf_delegate_sync_request_t request;
	taf_delegate_sync_results_t results;
	int rc;

	TAF_ASSERT(tdli);

	expl_memset(&request, 0, sizeof(request));

	request.ping_request.echo1 = 0x12345678;
	request.ping_request.echo2 = 0x87654321;

	rc = taf_delegate_sync_request(tdli, taf_delegate_sync_req_type_ping,
			&request, &results);

	TAF_LINK_DEBUG(tdli, "ping status %u, check %x %x, peer time %u (delta %u)\n", rc,
			results.ping_response.echo1,
			results.ping_response.echo2,
			results.ping_response.local_time,
			(time_us_t)OSL_SYSUPTIME_US() - results.ping_response.local_time);

	if (rc == BCME_OK) {
		/*
		 * The return status from mlc requests is always BCME_OK (otherwise mlc asserts).
		 * Check whether the data matches what we expect from a ping that *really* worked.
		 */
		if ((request.ping_request.echo1 != results.ping_response.echo1-1) ||
			(request.ping_request.echo2 != results.ping_response.echo2+1)) {
			rc = BCME_ERROR;
		}
	}

	return rc;
}

int BCMFASTPATH
wlc_taf_delegate_ping(wlc_taf_delegate_info_t *tdi, mlo_link_id_t peer)
{
	wlc_taf_delegate_rpc_info_t *tdli;

	if (peer >= TAF_DELEGATE_MAX_LINKS) {
		return BCME_BADARG;
	}

	if (TAF_DELEGATE_IS_DISABLED(tdi)) {
		return BCME_DISABLED;
	}

	tdli = TAF_DELEGATE_LINK_INFO_P(tdi, peer);
	if (!tdli) {
		return BCME_BADARG;
	}

	return taf_delegate_ping(tdli);
}

static int BCMFASTPATH
taf_delegate_probe(wlc_taf_delegate_rpc_info_t *tdli)
{
	int rc;

	TAF_ASSERT(tdli);

	rc = taf_delegate_ping(tdli);

	wlc_taf_delegate_rpc_state_set(tdli, (rc == BCME_OK) ?
			taf_delegate_rpc_state_up : taf_delegate_rpc_state_unknown);

	return rc;
}

static uint16 BCMFASTPATH
taf_delegate_cache_validity(wlc_taf_delegate_rpc_info_t *tdli)
{
	return tdli->taf_info->scheduler_index & BCM_UINT16_MAX;
}

static int BCMFASTPATH
taf_delegate_get_cached_traffic(wlc_taf_delegate_rpc_info_t *tdli, scb_t *scb, uint8 tid,
	taf_delegate_traffic_info_t *ret_traffic)
{
	uint16 cache_validity = 0; /* not used on full NIC platform */
	wlc_taf_delegate_info_t *tdi = tdli->delegate_info;

	if (mlo_is_map_FD(tdi->wlc->mlc_dev)) {

		cache_validity = taf_delegate_cache_validity(tdli);

		if (tdi->delegate_database_cycle != cache_validity) {

			/* cache invalid, DMA read new values from MAP */

			DEBUG_STATS_INC(tdli->stats.cache_misses);

			if (td_database_update_aap(tdi) == BCME_OK) {
				tdi->delegate_database_cycle = cache_validity;
			}
		}
	} else {
#if !defined(DONGLEBUILD)
		/*
		 * On a NIC-only system, free the per-radio database if the NIC global database
		 * pointer is non-null. That global database pointer will be set up (by the MAP)
		 * to point to the MAP delegate_database, allowing AAPs to get rid of their
		 * private copies.
		 */
		td_database_update_aap(tdi);
#endif /* not DONGLEBUILD */
	}

	if (tdi->delegate_database_cycle == cache_validity) {
		taf_delegate_traffic_info_t *ti;
		uint16 map_flowid = td_scb_to_index(tdi, scb);
		if (map_flowid != TAF_DELEGATE_SCB_FLOWID_INVALID) {
			ti = wlc_taf_delegate_database_entry(tdi, map_flowid, tid);
			if (ti) {
				/*
				 * if the dma transfer occurred while updating the data,
				 * aggsf will be 0.
				 */
				if (ti->aggsf) {
					*ret_traffic = *ti; /* structure copy */
					return BCME_OK;
				} else {
					TAF_DELEGATE_DEBUG(tdi,
						"dma @%p l1 %u l2 %u aggsf %u pktsize %u\n",
						ti, ti->level1, ti->level2, ti->aggsf, ti->pktsize);
				}
			}
		}
	}

	return BCME_DATA_NOTFOUND;
}

static int BCMFASTPATH
taf_delegate_get_map_traffic(wlc_taf_delegate_rpc_info_t *tdli, struct scb *scb, uint8 tid,
		taf_delegate_traffic_info_t *ret_traffic)
{
	int rc;

	TAF_ASSERT(tdli);
	TAF_ASSERT(scb);
	TAF_ASSERT(ret_traffic);

	rc = taf_delegate_get_cached_traffic(tdli, scb, tid, ret_traffic);
	if (rc == BCME_OK) {
		DEBUG_STATS_INC(tdli->stats.cache_hits);
	}

	return rc;
}

int BCMFASTPATH
wlc_taf_delegate_aap_get_map_traffic(wlc_taf_delegate_info_t *tdi, struct scb *scb, uint8 tid,
		taf_delegate_traffic_info_t *ret_traffic)
{
	wlc_taf_delegate_rpc_info_t *tdli = TAF_DELEGATE_LINK_INFO_P(tdi, MLO_MAP_LINKID);

	if (TAF_DELEGATE_IS_DISABLED(tdi)) {
		return BCME_DISABLED;
	}

	if (!tdli || !scb || !ret_traffic) {
		return BCME_BADARG;
	}

	return taf_delegate_get_map_traffic(tdli, scb, tid, ret_traffic);
}

#if TAF_ENABLE_SQS_PULL
static sqs_client_e convert_instance_sqsclient(wlc_info_t *wlc, taf_instance_id_t instance)
{
	sqs_client_e sqsclient = SQS_CLIENT_TAF_LOCAL;

	if (!WLC_IS_MLC_MAIN(wlc)) {
		TAF_ASSERT(0);
		return sqsclient;
	}

	switch (instance) {
		case TAF_INSTANCE_ID_LOCAL:
			sqsclient = SQS_CLIENT_TAF_LOCAL;
			break;
		case TAF_INSTANCE_ID_DELEGATE_1:
			sqsclient = SQS_CLIENT_TAF_PROXY_AAP1;
			break;
		case TAF_INSTANCE_ID_DELEGATE_2:
			sqsclient = SQS_CLIENT_TAF_PROXY_AAP2;
			break;
		default:
			WL_TAFERR(wlc, "invalid instance %d\n", instance);
			TAF_ASSERT(0);
			break;
	}
	return sqsclient;
}
#endif /* TAF_ENABLE_SQS_PULL */

/***************************************************************************************************
 *
 * Release request. Requested on an AAP, handled on the MAP.
 *
 * Inputs: scb key, tid, requested packet count.
 *
 * Results: accepted packet count.
 *
 */
static int BCMFASTPATH
taf_sync_req_hndlr_release(wlc_taf_delegate_rpc_info_t *tdli,
		taf_delegate_sync_request_t *request,
		taf_delegate_sync_results_t *results)
{
	wlc_taf_delegate_info_t *tdi = tdli->delegate_info;
	wlc_taf_info_t * taf_info = tdli->taf_info;
	wlc_info_t *wlc = TAF_WLCT(taf_info);
	scb_t *scb;
	int tid = request->release_request.tid;
	taf_instance_id_t instance = TAF_LINKID_TO_INSTANCE(taf_info, tdli->link_id);
	taf_schedule_state_t opstate = TAF_OPSTATE_GETI(taf_info, instance);
	taf_scb_cubby_t *scb_taf;
	uint8 mylinkmap = (1 << tdli->link_id);
	uint8 aggsf = 1;
#if TAF_ENABLE_SQS_PULL
	uint16 virtual_release = 0;
#else
	TAF_DELEGATE_ERROR(tdli->delegate_info, "NOT ENABLE SQS PULL\n");
	TAF_ASSERT(0);
#endif

	TAF_ASSERT(WLC_IS_MLC_MAIN(tdli->delegate_info->wlc));

	TAF_DELEGATE_DEBUG(tdi, TD_SCB_KEY_FORMAT"(tid %u) handled on %cAP for instance %d\n",
			TD_SCB_KEY_PARAMS(&request->release_request.key),
			request->release_request.tid,
			((WLC_IS_MLC_MAIN(tdli->delegate_info->wlc)) ? 'M':'A'),
			instance);

	TAF_ASSERT(results);
	results->release_response.accepted_count[TAF_TRAFFIC_LEVEL1] = 0;
	results->release_response.accepted_count[TAF_TRAFFIC_LEVEL2] = 0;

#if TAF_DELEGATE_MLC_DEBUG_ENABLED
	/* send negated request id back, for checking that the response matches the request */
	TAF_DELEGATE_DEBUG(tdi, "processing release request id %u from link %d\n",
		request->release_request.request_id, tdli->link_id);

	results->release_response.response_id = ~request->release_request.request_id;
#endif

	TAF_ASSERT(!taf_info->data_block);

	scb = td_scb_key_lookup(tdi, &request->release_request.key);
	if (scb == NULL) {
		TAF_DELEGATE_ERROR(tdi,
				"SCB for key "TD_SCB_KEY_FORMAT" has disappeared, returning 0\n",
				TD_SCB_KEY_PARAMS(&request->release_request.key));
		return BCME_OK;
	}

	if (SCB_MARKED_DEL(scb) || SCB_DEL_IN_PROGRESS(scb)) {
		TAF_DELEGATE_ERROR(tdi,
				"delete in progress for "MACF" tid %u, returning 0\n",
				ETHER_TO_MACF(scb->ea), tid);
		return BCME_OK;
	}

	if (wlc_taf_sched_state(tdli->taf_info, SCB_FLOWID(scb), tid, 0, TAF_NO_SOURCE,
			TAF_SCHED_STATE_DL_SUSPEND_STATUS)) {
		TAF_DELEGATE_ERROR(tdi,
			"can't schedule "MACF" tid %u due to suspended flow, returning 0\n",
			ETHER_TO_MACF(scb->ea), tid);
		return BCME_OK;
	}

	if (!wlc_puqmgr_is_traffic_release_allowed(wlc, scb, tid, tdli->link_id, TRUE)) {
		TAF_DELEGATE_ERROR(tdi,
			"can't schedule "MACF" tid %u due to PUQs , returning 0\n",
			ETHER_TO_MACF(scb->ea), tid);
		return BCME_OK;
	}

	scb_taf = SCB_TAF_CUBBY(taf_info, scb);

	TAF_ASSERT(scb_taf &&
		scb_taf->info.pkt_pull[instance].request[tid] == 0 &&
		(scb_taf->info.pkt_pull_map[instance] & (1 << tid)) == 0);

	if (TAF_MLO_SKIP(scb_taf, mylinkmap, TAF_SOURCE_UNDEFINED)) {
		TAF_DELEGATE_ERROR(tdi,
			"SCB "MACF" link %d is inactive, returning 0\n",
			ETHER_TO_MACF(scb->ea), tdli->link_id);
		return BCME_OK;
	}

	/* clean-up relinquish */
	TAF_ASSERT((scb_taf->info.relinque_req[instance] & (1 << tid)) == 0);
	scb_taf->info.relinquished[instance] &= ~(1 << tid);

	aggsf = taf_ias_aggsf(scb_taf, tid);

	/* too many pkts requested, indicating BA mismatch */
	if (!wlc_ampdu_ba_en(wlc, scb, tid) &&
			(request->release_request.requested_count > (35 * aggsf))) {
		TAF_DELEGATE_DEBUG(tdi,
			"SCB "MACF" link %d tid:%d AAP BA mismatch adj req cnt from %d to %d\n",
			ETHER_TO_MACF(scb->ea), tdli->link_id, tid,
			request->release_request.requested_count, (35 * aggsf));
		request->release_request.requested_count = (35 * aggsf);
	}
	virtual_release = wlc_sqs_taf_delegate_release(wlc, SCB_FLOWID(scb), tid,
		request->release_request.requested_count,
		convert_instance_sqsclient(wlc, instance), FALSE,
		(scb_taf->active_mlo_link_bmp == 0), aggsf);

	results->release_response.accepted_count[TAF_TRAFFIC_LEVEL1] = virtual_release;
	/* TODO: only necessary to support level1, so remove array */
	results->release_response.accepted_count[TAF_TRAFFIC_LEVEL2] = 0;

	if (virtual_release) {
		taf_ias_sched_rel_stats_t* rel_stats = TAF_IAS_TID_STATS(scb_taf, tid);
		uint32 now_time = taf_timestamp(taf_info);

		TAF_IAS_NOWTIME_SYNC(scb_taf->method, now_time);

		taf_info->total_pull_rqsts[instance]++;
		TAF_PKTPULL_REQ_INCR(scb_taf, tid, instance, virtual_release);

		scb_taf->info.pkt_pull_map[instance] |= (1 << tid);
		scb_taf->info.pkt_pull_req[instance] |= (1 << tid);

		TAF_ASSERT(instance >= TAF_INSTANCE_ID_LOCAL && instance < TAF_NUM_INSTANCE_ID);

		taf_ias_decay_dl_stats(rel_stats,
			taf_ias_coeff_p(scb_taf->method), now_time, TRUE);

		TAF_U32_INC(rel_stats->data.sched_count[instance][TAF_TYPE_DL],
			TAF_STATS_QNTM);
	}

	if (virtual_release && opstate != TAF_SCHEDULE_VIRTUAL_PACKETS) {
		TAF_OPSTATE_SETI(taf_info, TAF_SCHEDULE_VIRTUAL_PACKETS, instance);
	}

	return BCME_OK;
}

static int BCMFASTPATH
taf_delegate_aap_send_release_request(wlc_taf_delegate_rpc_info_t *tdli, struct scb *scb, uint8 tid,
		uint16 *count)
{
	wlc_taf_delegate_info_t *tdi = tdli->delegate_info;
	taf_delegate_sync_request_t request;
	taf_delegate_sync_results_t results;
	int rc;

	TAF_ASSERT(tdli);
	TAF_ASSERT(count);

	expl_memset(&request, 0, sizeof(request));

	td_scb_key_setup(tdi, scb, &request.release_request.key);
	request.release_request.tid = tid;
	request.release_request.requested_count = *count;

#if TAF_DELEGATE_MLC_DEBUG_ENABLED
	tdli->latest_request_id++;
	request.release_request.request_id = tdli->latest_request_id;

	TAF_DELEGATE_DEBUG(tdi, "sending release request id %u\n",
		request.release_request.request_id);

#endif /* TAF_DELEGATE_MLC_DEBUG_ENABLED */
	rc = taf_delegate_sync_request(tdli, taf_delegate_sync_req_type_release,
			&request, &results);

	TAF_DELEGATE_DEBUG(tdi,
			"release request status %u, accepted count %u/%u\n", rc,
			results.release_response.accepted_count[TAF_TRAFFIC_LEVEL1],
			results.release_response.accepted_count[TAF_TRAFFIC_LEVEL2]);

	if (rc == BCME_OK) {

#if TAF_DELEGATE_MLC_DEBUG_ENABLED
		/* check that the negated response id matches our request id */
		if (~results.release_response.response_id != request.release_request.request_id) {

			TAF_DELEGATE_ERROR(tdi,
				"mlc sync request/response mismatch, reqid %u, rspid %u\n",
				request.release_request.request_id,
				~results.release_response.response_id);

			TAF_ASSERT(~results.release_response.response_id ==
				request.release_request.request_id);

			return BCME_ERROR;
		}
#endif /* TAF_DELEGATE_MLC_DEBUG_ENABLED */

		*count = results.release_response.accepted_count[TAF_TRAFFIC_LEVEL1] +
			results.release_response.accepted_count[TAF_TRAFFIC_LEVEL2];
	}

	return rc;
}

int BCMFASTPATH
wlc_taf_delegate_aap_send_release_request(wlc_taf_delegate_info_t *tdi, struct scb *scb, uint8 tid,
		uint16 *count)
{
	wlc_taf_delegate_rpc_info_t *tdli = TAF_DELEGATE_LINK_INFO_P(tdi, MLO_MAP_LINKID);

	if (TAF_DELEGATE_IS_DISABLED(tdi)) {
		return BCME_DISABLED;
	}

	if (!tdli || !scb || !count) {
		return BCME_BADARG;
	}

	return taf_delegate_aap_send_release_request(tdli, scb, tid, count);
}

/***************************************************************************************************
 *
 * TAF delegate generic messages. These are all send-and-forget, and are intended to trigger some
 * action on the remote peer.
 */
static int BCMFASTPATH
taf_delegate_genmsg_hndlr_remote_schedule(wlc_taf_delegate_rpc_info_t *tdli,
		scb_t *scb_unused, int tid_unused, uint32 p1)
{
	wlc_info_t *wlc = tdli->delegate_info->wlc;
	wlc_taf_delegate_info_t *tdi = tdli->delegate_info;
	int rc = BCME_OK;

	BCM_REFERENCE(tdi);

	TAF_DELEGATE_DEBUG(tdi, "map -> aap (%d) cross-trigger %u\n", tdli->link_id, p1);

	if (p1 == taf_delegate_msg_prio_normal) {
		if (mlo_is_map_FD(wlc->mlc_dev)) {
			if ((rc = wlc_taf_delegate_rpc_peer_mem_wr(tdli,
				tdli->taf_info->remote_sched_inflight_addr, 0)) != BCME_OK) {
				TAF_DELEGATE_ERROR(tdi, "failed to memwr addr" HADDR64_FMT "\n",
					HADDR64_VAL(tdli->taf_info->remote_sched_inflight_addr));
				return rc;
			}
		} else {
#if !defined(DONGLEBUILD)
			/* Use global variable for full NIC case */
			taf_delegate_shared_g.remote_sched_inflight[WLC_LINKID(wlc)] = 0;
#else
			TAF_ASSERT(0); /* NIC acting as MAP is not a supported configuration */
			return BCME_UNSUPPORTED;
#endif
		}

		wlc_taf_delayed_trig(wlc->taf_handle, 0);

	}
#if TAF_ENABLE_HIGHPRIO
	else if (p1 == taf_delegate_msg_prio_high) {
		taf_ias_uni_state_t* uni_state = taf_get_uni_state(tdli->taf_info);

		if (mlo_is_map_FD(wlc->mlc_dev)) {
			if ((rc = wlc_taf_delegate_rpc_peer_mem_wr(tdli,
				tdli->taf_info->remote_sched_hpp_inflight_addr, 0)) != BCME_OK) {
				TAF_DELEGATE_ERROR(tdi, "failed to memwr hpp addr" HADDR64_FMT "\n",
					HADDR64_VAL(tdli->taf_info
						->remote_sched_hpp_inflight_addr));
				return rc;
			}
		} else {
#if !defined(DONGLEBUILD)
			/* Use global variable for full NIC case */
			taf_delegate_shared_g.remote_sched_hpp_inflight[WLC_LINKID(wlc)] = 0;
#else
			TAF_ASSERT(0); /* NIC acting as MAP is not a supported configuration */
			return BCME_UNSUPPORTED;
#endif
		}

		if (!uni_state->hpp_available) {
			uni_state->hpp_available = 0xFF;

			taf_retrig_start(tdli->taf_info, TAF_TIME_LOWLAT_HIGH_DEFAULT, NULL);
		}
	}
#endif /* TAF_ENABLE_HIGHPRIO */
	else {
		TAF_ASSERT(0);
	}
	return rc;
}

static int BCMFASTPATH
taf_delegate_genmsg_hndlr_eops_request(wlc_taf_delegate_rpc_info_t *tdli,
		scb_t *scb, int tid, uint32 p1)
{
	wlc_taf_info_t * taf_info = tdli->taf_info;
	wlc_info_t *wlc = TAF_WLCT(taf_info);
	taf_method_info_t *delsched = taf_get_method_info(taf_info, TAF_IAS_DELEGATE);
	taf_instance_id_t instance = TAF_LINKID_TO_INSTANCE(taf_info, tdli->link_id);
	sqs_client_e client = convert_instance_sqsclient(wlc, instance);

	TAF_ASSERT(tdli->link_id != MLO_MAP_LINKID);

	TAF_DELEGATE_DEBUG(tdli->delegate_info, "link %d, sqs client %d pull %d eops_rqst%d\n",
		tdli->link_id, client, taf_info->total_pull_rqsts[instance],
		taf_info->eops_rqst[instance]);

	if (TAF_OPSTATE_GETI(taf_info, (taf_instance_id_t)tdli->link_id) !=
		TAF_SCHEDULE_VIRTUAL_PACKETS) {
		TAF_DELEGATE_ERROR(tdli->delegate_info, "bad opstate %s\n",
			taf_opstate_name(TAF_OPSTATE_GETI(taf_info,
				(taf_instance_id_t)tdli->link_id)));

		TAF_ASSERT(0);
		return BCME_OK;
	}

	if (taf_info->total_pull_rqsts[instance] == 0) {
		/* No pull requests pending; This can happen because of a relinquish */
		TAF_DELEGATE_DEBUG(tdli->delegate_info, "no pending pulls(link %d) "
			"send eops response\n", tdli->link_id);
		TAF_OPSTATE_SETI(taf_info, TAF_STATE_RESET,
			TAF_LINKID_TO_INSTANCE(taf_info, tdli->link_id));
		wlc_taf_delegate_map_send_eops_response(tdli->delegate_info, tdli->link_id);
		return BCME_OK;
	}
	wlc_sqs_eops_rqst(wlc->sqs, client);
	taf_info->eops_rqst[instance]++;

	TAF_OPSTATE_SETI(taf_info, TAF_MARKUP_REAL_PACKETS,
		TAF_LINKID_TO_INSTANCE(taf_info, tdli->link_id));

	if (delsched) {
		TAF_READY_TO_SCHEDULE_SET(delsched, TAF_RTS_TID_ALL);
	}

	return BCME_OK;
}

static int BCMFASTPATH
taf_delegate_genmsg_hndlr_eops_response(wlc_taf_delegate_rpc_info_t *tdli,
		scb_t *scb, int tid, uint32 p1)
{
	wlc_taf_info_t * taf_info = tdli->taf_info;
	taf_ias_uni_state_t* uni_state = taf_get_uni_state(tdli->taf_info);

	TAF_DELEGATE_DEBUG(tdli->delegate_info, "link %d, r_eops %d l_eops %d\n", tdli->link_id,
		taf_info->remote_eops_rqst, taf_info->eops_rqst[TAF_INSTANCE_ID_LOCAL]);
	if (taf_info->remote_eops_rqst) {
		taf_info->remote_eops_rqst--;
	}
	else {
		TAF_ASSERT(0);
		return BCME_OK;
	}

	if (taf_info->remote_eops_rqst == 0) {
		taf_info->total_remote_requests = 0;
		WL_TAFT1(taf_info, "real%s.released_units %u --> %u, "
			"real%s.released_tab_units %u --> %u,"
			"tuit%s %u --> %u"
#if TAF_ENABLE_HIGHPRIO
			",hpp tuit%s %u --> %u"
#endif
			"%c",
			TAF_TYPE(TAF_TYPE_DL),
			uni_state->real[TAF_TYPE_DL].released_units,
			uni_state->real[TAF_TYPE_DL].released_units +
			// uni_state->remote.released_units[TAF_TRAFFIC_LEVEL1],
			uni_state->remote.released_tab_units,

			TAF_TYPE(TAF_TYPE_DL),
			uni_state->real[TAF_TYPE_DL].released_tab_units,
			uni_state->real[TAF_TYPE_DL].released_tab_units +
			uni_state->remote.released_tab_units,
			TAF_TYPE(TAF_TYPE_DL),
			uni_state->total_units_in_transit[TAF_TYPE_DL],
			uni_state->total_units_in_transit[TAF_TYPE_DL] +
			uni_state->remote.released_tab_units,
#if TAF_ENABLE_HIGHPRIO
			TAF_TYPE(TAF_TYPE_DL),
			uni_state->hpp.total_units_in_transit[TAF_TYPE_DL],
			uni_state->hpp.total_units_in_transit[TAF_TYPE_DL] +
			uni_state->remote.hpp.released_tab_units,
#endif
			'\n');

		uni_state->real[TAF_TYPE_DL].released_units +=
			// uni_state->remote.released_units[TAF_TRAFFIC_LEVEL1];
			uni_state->remote.released_tab_units;

		uni_state->real[TAF_TYPE_DL].released_tab_units +=
			uni_state->remote.released_tab_units;

		uni_state->total_units_in_transit[TAF_TYPE_DL] +=
			uni_state->remote.released_tab_units;

		uni_state->remote_units_in_transit[TAF_TYPE_DL] +=
			uni_state->remote.released_tab_units;

#if TAF_ENABLE_HIGHPRIO
		uni_state->hpp.total_units_in_transit[TAF_TYPE_DL] +=
			uni_state->remote.hpp.released_tab_units;

		uni_state->remote_hpp_units_in_transit[TAF_TYPE_DL] +=
			uni_state->remote.hpp.released_tab_units;
#endif /* TAF_ENABLE_HIGHPRIO */

		wlc_taf_schedule(taf_info, TAF_SQS_V2R_COMPLETE_TID, SCB_FLOWID_INVALID, FALSE);
	}
	return BCME_OK;
}

static int BCMFASTPATH
taf_delegate_genmsg_hndlr_data_block(wlc_taf_delegate_rpc_info_t *tdli,
		scb_t *scb, int tid, uint32 p1)
{
	TAF_DELEGATE_DEBUG(tdli->delegate_info, "map data_block is %d\n", p1);

	wlc_taf_sched_state(tdli->delegate_info->wlc->taf_handle, SCB_FLOWID_INVALID, ALLPRIO,
		p1, TAF_NO_SOURCE, TAF_SCHED_STATE_DATA_BLOCK_REMOTE);

	return BCME_OK;
}

/* bit assigments in the "flow control" message parameter */
#define TD_FLOW_CONTROL_MASK_SUSPEND 0x00000001
#define TD_FLOW_CONTROL_MASK_L1_FLOW 0x00000002

static int BCMFASTPATH
taf_delegate_genmsg_hndlr_flow_control(wlc_taf_delegate_rpc_info_t *tdli,
		scb_t *scb, int tid, uint32 p1)
{
	TAF_DELEGATE_DEBUG(tdli->delegate_info, MACF" tid %d %sflow being %sed\n",
		TAF_SAFE_ETHERS(scb),
		tid,
		(p1 & TD_FLOW_CONTROL_MASK_L1_FLOW) ? "L1 " : "",
		(p1 & TD_FLOW_CONTROL_MASK_SUSPEND) ? "suspend" : "resum");

	const taf_sched_state_t state_table[] = { /* map parameter bits to taf_sched_state_t */
		[0b00] = TAF_SCHED_STATE_DL_RESUME,
		[0b01] = TAF_SCHED_STATE_DL_SUSPEND,
		[0b10] = TAF_SCHED_STATE_DL_L1_RESUME,
		[0b11] = TAF_SCHED_STATE_DL_L1_SUSPEND
	};

	TAF_ASSERT(p1 < ARRAYSIZE(state_table));

	if (p1 < ARRAYSIZE(state_table)) {

		wlc_taf_sched_state(tdli->taf_info, SCB_FLOWID(scb), tid, TAF_INSTANCE_ID_LOCAL,
			TAF_NO_SOURCE, state_table[p1]);

		return BCME_OK;
	}
	return BCME_BADARG;
}

static int BCMFASTPATH
taf_delegate_genmsg_hndlr_get_map_dmaptr(wlc_taf_delegate_rpc_info_t *tdli,
		scb_t *scb, int tid, uint32 p1)
{
	TAF_DELEGATE_DEBUG(tdli->delegate_info, "request for MAP dma pointer\n");

	return wlc_taf_delegate_map_send_memory(tdli->delegate_info, tdli->link_id);
}

typedef int (*taf_delegate_genmsg_hndlr_t)(wlc_taf_delegate_rpc_info_t *,
		scb_t *scb, int tid, uint32 p1);

#define GENERIC_MESSAGE_HANDLER(name) \
	[taf_delegate_generic_msg_type_##name] = taf_delegate_genmsg_hndlr_##name

static const taf_delegate_genmsg_hndlr_t generic_message_handlers[] = {
	GENERIC_MESSAGE_HANDLER(remote_schedule),
	GENERIC_MESSAGE_HANDLER(eops_request),
	GENERIC_MESSAGE_HANDLER(eops_response),
	GENERIC_MESSAGE_HANDLER(data_block),
	GENERIC_MESSAGE_HANDLER(flow_control),
	GENERIC_MESSAGE_HANDLER(get_map_dmaptr),
};

#undef GENERIC_MESSAGE_HANDLER

STATIC_ASSERT(ARRAYSIZE(generic_message_handlers) == taf_delegate_generic_msg_type_count);

static int BCMFASTPATH
taf_request_handler_generic_message(wlc_taf_delegate_rpc_info_t *tdli,
		taf_delegate_generic_message_t *request)
{
	taf_delegate_generic_msg_type_t msgtype;
	int rc;

	msgtype = request->msgtype;

	TAF_LINK_DEBUG(tdli, "generic msg %s(%s, %d, %08x)\n",
			taf_delegate_generic_message_name(msgtype),
			request->key_is_valid ? "SCB" : "NULL",
			request->tid,
			request->p1);

	if ((msgtype < taf_delegate_generic_msg_type_count) &&
			generic_message_handlers[msgtype]) {

		scb_t *scb;
		int tid = request->tid;

		if (request->key_is_valid) {
			scb = td_scb_key_lookup(tdli->delegate_info, &request->key);
		} else {
			scb = NULL;
		}

		TIMING_DEBUG_START(tdli, usecs);

		rc = generic_message_handlers[msgtype](tdli, scb, tid, request->p1);

		TIMING_DEBUG_STOP(tdli, usecs, tdli->stats.generic, msgtype,
				taf_delegate_generic_msg_type_count, FALSE, rc);

		TIMING_DEBUG_LOG(tdli, "handled generic message type %s in %uus, status %d\n",
				taf_delegate_generic_message_name(msgtype), usecs, rc);

	} else {
		TAF_DELEGATE_ERROR(tdli->delegate_info, "unhandled message type %s(%d)\n",
			taf_delegate_generic_message_name(msgtype),
			msgtype);
		rc = BCME_BADARG;
	}
	return rc;
}

static int BCMFASTPATH
taf_sync_req_hndlr_generic_message(wlc_taf_delegate_rpc_info_t *tdli,
		taf_delegate_sync_request_t *request,
		taf_delegate_sync_results_t *results)
{
	return taf_request_handler_generic_message(tdli, &request->generic.message);
}

static int BCMFASTPATH
taf_async_request_handler_generic_message(wlc_taf_delegate_rpc_info_t *tdli, void *msgptr,
	unsigned msglen)
{
	taf_delegate_async_generic_message_t *msg = msgptr;

	if (msglen != sizeof(*msg)) {
		return BCME_BADLEN;
	}
	return taf_request_handler_generic_message(tdli, &msg->message);
}

static int BCMFASTPATH
taf_async_request_handler_memory(wlc_taf_delegate_rpc_info_t *tdli, void *msgptr,
	unsigned msglen)
{
	taf_delegate_async_memory_t *msg = msgptr;
	wlc_taf_delegate_info_t *tdi = tdli->delegate_info;
	int rc = BCME_OK;

	if (msglen != sizeof(*msg)) {
		return BCME_BADLEN;
	}
	tdli->taf_info->remote_sched_inflight_addr = msg->remote_sched_inflight_addr;

#if TAF_ENABLE_HIGHPRIO
	tdli->taf_info->remote_sched_hpp_inflight_addr = msg->remote_sched_hpp_inflight_addr;
#endif

	TAF_LINK_DEBUG(tdli, "updating dma ptr "HADDR64_FMT", map maxscb %u, maxrsb %u\n",
		HADDR64_VAL(msg->database_dma_addr),
		msg->map_scb_count, msg->map_rsb_count);

	if ((tdi->map_scb_first != msg->map_scb_first) ||
#if defined(WDS_FREXP)
		(tdi->map_rsb_first != msg->map_rsb_first) ||
		(tdi->map_rsb_count != msg->map_rsb_count) ||
#endif
		(tdi->map_scb_count != msg->map_scb_count)) {
		/*
		 * For a NIC+FD MLO setup, the MAP can have a different max SCB or RSB value than
		 * the AAP. Re-allocate our database accordingly, provided the MAP numbers can fit
		 * on the AAP.
		 */

		if (tdi->delegate_database) {
			td_database_free(tdi);
		}

		if ((msg->map_scb_count <= tdi->wlc->maxscb) &&
#if defined(WDS_FREXP)
			(msg->map_rsb_count <= WDS_RSB_MAX_FLOWS) &&
#endif
			((msg->map_scb_count + msg->map_rsb_count) <
				SCB_MAX_FLOWS(tdi->wlc->maxscb))) {

			TAF_DELEGATE_DEBUG(tdi, "changing scb database from (%u/%u) to (%u/%u)\n",
				tdi->map_scb_first, tdi->map_scb_count,
				msg->map_scb_first, msg->map_scb_count);

			tdi->map_scb_first = msg->map_scb_first;
			tdi->map_scb_count = msg->map_scb_count;
#if defined(WDS_FREXP)
			TAF_DELEGATE_DEBUG(tdi, "changing rsb database from (%u/%u) to (%u/%u)\n",
				tdi->map_rsb_first, tdi->map_rsb_count,
				tdi->map_rsb_count, msg->map_rsb_count);

			tdi->map_rsb_first = msg->map_rsb_first;
			tdi->map_rsb_count = msg->map_rsb_count;
#endif
			rc = td_database_alloc(tdi);

		} else {

			rc = BCME_BUFTOOLONG;

			TAF_DELEGATE_ERROR(tdi, "map/aap flow count mismatch, map %u/%u,%u/%u,"
				" cur %u/%u,%u/%u, aap %u/%u,%u/%u%c",
				msg->map_scb_first,
				msg->map_scb_count,
#if defined(WDS_FREXP)
				msg->map_rsb_first,
				msg->map_rsb_count,
#else
				0, 0,
#endif
				tdi->map_scb_first,
				tdi->map_scb_count,
#if defined(WDS_FREXP)
				tdi->map_rsb_first,
				tdi->map_rsb_count,
#else
				0, 0,
#endif
				SCB_USER_FLOWID_STARTID,
				tdi->wlc->maxscb,
#if defined(WDS_FREXP)
				RSB_FLOWID_STARTID(tdi->wlc),
				WDS_RSB_MAX_FLOWS,
#else
				0, 0,
#endif
				'\n');

			TAF_ASSERT(0);
		}
	}

	if (rc == BCME_OK) {
		tdli->delegate_info->delegate_database_map_ptr = msg->database_dma_addr;
	}

	return rc;
}

static int BCMFASTPATH
wlc_taf_delegate_generic_message(wlc_taf_delegate_rpc_info_t *tdli,
		taf_delegate_generic_msg_type_t msgtype,
		scb_t *scb, int tid, uint32 p1)
{
#if (TD_GENERIC_MSG_TYPE == TD_GENERIC_MSG_TYPE_SYNC)
	taf_delegate_sync_request_t sync_request;
	taf_delegate_generic_message_t *message = &sync_request.generic.message;
#elif (TD_GENERIC_MSG_TYPE == TD_GENERIC_MSG_TYPE_ASYNC)
	taf_delegate_async_generic_message_t async_request;
	taf_delegate_generic_message_t *message = &async_request.message;
#endif

	int rc;

	TAF_ASSERT(tdli);

#if (TD_GENERIC_MSG_TYPE == TD_GENERIC_MSG_TYPE_SYNC)
	expl_memset(&sync_request, 0, sizeof(sync_request));
#elif (TD_GENERIC_MSG_TYPE == TD_GENERIC_MSG_TYPE_ASYNC)
	expl_memset(&async_request, 0, sizeof(async_request));
#endif

	if (!tdli) {
		return BCME_BADARG;
	}

	if (TAF_DELEGATE_IS_DISABLED(tdli->delegate_info)) {
		return BCME_DISABLED;
	}

	message->msgtype = msgtype;
	if (scb) {
		td_scb_key_setup(tdli->delegate_info, scb, &message->key);
		message->key_is_valid = TRUE;
	}
	message->tid = tid;
	message->p1 = p1;

	TIMING_DEBUG_START(tdli, usecs);

#if (TD_GENERIC_MSG_TYPE == TD_GENERIC_MSG_TYPE_SYNC)

	rc = taf_delegate_sync_request(tdli, taf_delegate_sync_req_type_generic_message,
			&sync_request, NULL); /* no response expected */

#elif (TD_GENERIC_MSG_TYPE == TD_GENERIC_MSG_TYPE_ASYNC)

	taf_delegate_rpc_async_header_setup(&async_request,
		taf_delegate_async_msg_type_generic_message,
		tdli->taf_info->scheduler_index & 0xFFFF);
	rc = wlc_taf_delegate_send_async_message(tdli, &async_request, sizeof(async_request));

#endif
	TIMING_DEBUG_STOP(tdli, usecs, tdli->stats.generic, msgtype,
			taf_delegate_generic_msg_type_count, TRUE, rc);

	TIMING_DEBUG_LOG(tdli, "sent generic msg type %s, time %uus, status %d\n",
			taf_delegate_generic_message_name(msgtype), usecs, rc);

	return rc;
}

int BCMFASTPATH
wlc_taf_delegate_aap_send_eops_request(wlc_taf_delegate_info_t *tdi)
{
	int ret;

	if (!WLC_IS_MLC_AAP(tdi->wlc)) {
		TAF_DELEGATE_ERROR(tdi, "function is only valid on AAP\n");
		return BCME_BADADDR;
	}

	ret = wlc_taf_delegate_generic_message(TAF_DELEGATE_LINK_INFO_P(tdi, MLO_MAP_LINKID),
			taf_delegate_generic_msg_type_eops_request, NULL, 0, 0);

	TAF_DELEGATE_DEBUG(tdi, "eops_rqst %d ret %d\n",
			tdi->taf_info->remote_eops_rqst, ret);

	return ret;
}

int BCMFASTPATH
wlc_taf_delegate_map_send_eops_response(wlc_taf_delegate_info_t *tdi, mlo_link_id_t link_id)
{
	int ret;

	if (!WLC_IS_MLC_MAIN(tdi->wlc)) {
		TAF_DELEGATE_ERROR(tdi, "function is only valid on MAP\n");
		return BCME_BADADDR;
	}

	/* Indicate TAF traffic pull is complete to PUQMGR */
	wlc_puqmgr_taf_traffic_pull_complete(tdi->wlc, link_id);

	ret = wlc_taf_delegate_generic_message(TAF_DELEGATE_LINK_INFO_P(tdi, link_id),
			taf_delegate_generic_msg_type_eops_response, NULL, 0, 0);

	TAF_DELEGATE_DEBUG(tdi, "link %d eops_rqst %d ret %d\n",
			link_id, tdi->taf_info->eops_rqst[link_id], ret);

	return ret;
}

int BCMFASTPATH
wlc_taf_delegate_map_send_flow_control(wlc_taf_delegate_info_t *tdi, mlo_link_id_t link_id,
	scb_t *scb, uint tid, bool l1_flow, bool suspend)
{
	int rc;

	if (!WLC_IS_MLC_MAIN(tdi->wlc)) {
		TAF_DELEGATE_ERROR(tdi, "function is only valid on MAP\n");
		return BCME_BADADDR;
	}

	uint32 p1 = 0;

	if (suspend) {
		p1 |= TD_FLOW_CONTROL_MASK_SUSPEND;
	}

	if (l1_flow) {
		p1 |= TD_FLOW_CONTROL_MASK_L1_FLOW;
	}

	rc = wlc_taf_delegate_generic_message(TAF_DELEGATE_LINK_INFO_P(tdi, link_id),
			taf_delegate_generic_msg_type_flow_control, scb, tid, p1);

	TAF_DELEGATE_DEBUG(tdi, MACF" tid %d %sflow being %sed on link %d, ret %d\n",
			TAF_SAFE_ETHERS(scb), tid,
			(l1_flow) ? "L1 " : "",
			(suspend) ? "suspend" : "resum",
			link_id, rc);

	if (rc != BCME_OK) {
		WL_TAFERR(tdi->wlc, "failed to send flow control %s %sto link %u, status %d\n",
			(suspend) ? "suspend" : "resume",
			(l1_flow) ? "L1 ":"",
			link_id, rc);
	}

	return rc;
}

int BCMFASTPATH
wlc_taf_delegate_map_send_memory(wlc_taf_delegate_info_t *tdi, mlo_link_id_t link_id)
{
	wlc_taf_delegate_rpc_info_t *tdli = TAF_DELEGATE_LINK_INFO_P(tdi, link_id);
	taf_delegate_async_memory_t async_request;
	int ret;
	uint64 addr;
	wlc_info_t *wlc = tdi->wlc;

	if (tdli == NULL) {
		return BCME_ERROR;
	}

	bzero(&async_request, sizeof(async_request));

	taf_delegate_rpc_async_header_setup(&async_request,
		taf_delegate_async_msg_type_memory,
		tdli->taf_info->scheduler_index & 0xFFFF);

	addr = (uint64)(size_t)&tdli->taf_info->remote_sched_inflight[link_id];
	HADDR64_FROM_U64(async_request.remote_sched_inflight_addr, addr);

#if TAF_ENABLE_HIGHPRIO
	addr = (uint64)(size_t)&tdli->taf_info->remote_sched_hpp_inflight[link_id];
	HADDR64_FROM_U64(async_request.remote_sched_hpp_inflight_addr, addr);
#endif /* TAF_ENABLE_HIGHPRIO */

	addr = (uint64)(size_t)tdi->delegate_database;
	HADDR64_FROM_U64(async_request.database_dma_addr, addr);

	async_request.map_scb_first = SCB_USER_FLOWID_STARTID;
	async_request.map_scb_count = wlc->maxscb;
#if defined(WDS_FREXP)
	async_request.map_rsb_first = RSB_FLOWID_STARTID(wlc);
	async_request.map_rsb_count = WDS_RSB_MAX_FLOWS;
#endif

	ret = wlc_taf_delegate_send_async_message(tdli, &async_request, sizeof(async_request));

	return ret;
}

/***************************************************************************************************
 *
 * Synchronous request receiver side handlers. All handlers must follow the signature below.
 *
 */
typedef int (*taf_delegate_sync_request_handler_t)(wlc_taf_delegate_rpc_info_t *,
		taf_delegate_sync_request_t *request,
		taf_delegate_sync_results_t *results);

#define SYNC_HANDLER(name) [taf_delegate_sync_req_type_##name] = taf_sync_req_hndlr_##name

static const taf_delegate_sync_request_handler_t sync_handlers[] = {
	SYNC_HANDLER(ping),
	SYNC_HANDLER(release),
	SYNC_HANDLER(generic_message),
};

#undef SYNC_HANDLER

STATIC_ASSERT(ARRAYSIZE(sync_handlers) == taf_delegate_sync_req_type_count);

/*
 * Registered synchronous request handler for taf delegate messages. Here we further dispatch
 * based on the actual message type.
 */
static int BCMFASTPATH
taf_sync_request_handler(wlc_taf_delegate_rpc_handle_t h,
		uint8 req_type,
		taf_delegate_rpc_sync_request_t *request,
		taf_delegate_rpc_sync_results_t *results)
{
	wlc_taf_delegate_rpc_info_t *tdli = h;
	taf_delegate_sync_req_type_t req = req_type;
	int rc;

	TAF_ASSERT(tdli);
	TAF_ASSERT(req < taf_delegate_sync_req_type_count);

	if ((req < taf_delegate_sync_req_type_count) && (sync_handlers[req])) {

		TIMING_DEBUG_START(tdli, usecs);

		rc = sync_handlers[req](tdli,
				(taf_delegate_sync_request_t *)request,
				(taf_delegate_sync_results_t *)results);

		TIMING_DEBUG_STOP(tdli, usecs, tdli->stats.sync, req,
				taf_delegate_sync_req_type_count, FALSE, rc);

		TIMING_DEBUG_LOG(tdli, "handled sync request type %s in %uus, status %d\n",
				taf_delegate_sync_req_type_name(req), usecs, rc);

	} else {
		TAF_DELEGATE_ERROR(tdli->delegate_info, "no handler for request %s(%u)\n",
			taf_delegate_sync_req_type_name(req), req);
		rc = BCME_BADARG;
	}

	return rc;

}

/***************************************************************************************************
 *
 * Registered async message handler, called from mlc code.
 *
 * All handlers must be implemented following the signature below so they can be added to the
 * async_msg_handlers dispatch table.
 */
typedef int (*taf_delegate_async_msg_handler_t)(wlc_taf_delegate_rpc_info_t *tdli,
		void *msg, unsigned msglen);

#define ASYNC_HANDLER(name) [taf_delegate_async_msg_type_##name] = taf_async_request_handler_##name

static const
taf_delegate_async_msg_handler_t async_msg_handlers[] = {
		ASYNC_HANDLER(generic_message),
		ASYNC_HANDLER(enable_ts),
		ASYNC_HANDLER(memory),
};

#undef ASYNC_HANDLER

STATIC_ASSERT(ARRAYSIZE(async_msg_handlers) == taf_delegate_async_msg_type_count);

static int  BCMFASTPATH
taf_delegate_process_async_msg(wlc_taf_delegate_rpc_handle_t h,
		uint8 msg_type, void *msg, unsigned msglen)
{
	wlc_taf_delegate_rpc_info_t *tdli = h;
	taf_delegate_rpc_async_req_header_t *header;
	int rc = BCME_UNSUPPORTED;

	TAF_ASSERT(tdli);

	if (msglen < sizeof(taf_delegate_rpc_async_req_header_t)) {
		TAF_DELEGATE_ERROR(tdli->delegate_info,
				"async request too short, %u bytes\n", msglen);
		return BCME_BADLEN;
	}

	header = (taf_delegate_rpc_async_req_header_t *)msg;

	TAF_ASSERT(header->type < taf_delegate_async_msg_type_count);

	TAF_LINK_DEBUG(tdli, "(type %s(%u), param len %u) from %s\n",
			taf_delegate_async_msg_type_name(header->type),
			header->type, msglen, wlc_taf_delegate_rpc_peer_name(tdli->link_id));

	if ((header->type < taf_delegate_async_msg_type_count) &&
			async_msg_handlers[header->type]) {

		TIMING_DEBUG_START(tdli, usecs);

		rc = async_msg_handlers[header->type](tdli, msg, msglen);

		TIMING_DEBUG_STOP(tdli, usecs, tdli->stats.async, header->type,
				taf_delegate_async_msg_type_count, FALSE, rc);

		TIMING_DEBUG_LOG(tdli, "handled async request type %s in %uus, status %d\n",
				taf_delegate_async_msg_type_name(header->type), usecs, rc);

	} else {
		TAF_DELEGATE_ERROR(tdli->delegate_info, "no handler for request %s(%u)\n",
			taf_delegate_async_msg_type_name(header->type), header->type);
		rc = BCME_BADARG;
	}

	return rc;
}

/*
 * MAP: Synchronously propagate a data block to the AAPs.
 */
int BCMFASTPATH
wlc_taf_delegate_map_propagate_data_block(wlc_taf_info_t *taf_info, bool data_block)
{
	wlc_info_t *wlc = TAF_WLCT(taf_info);
	wlc_taf_delegate_info_t *tdi = TDI_FROM_TAF_INFO(taf_info);
	wlc_taf_delegate_rpc_info_t *tdli;
	taf_delegate_sync_request_t request;
	mlo_link_id_t link_id;

	TAF_ASSERT(WLC_IS_MLC_MAIN(wlc));

	expl_memset(&request, 0, sizeof(request));

	if (TAF_DELEGATE_IS_DISABLED(tdi)) {
		return BCME_DISABLED;
	}

	request.generic.message.msgtype = taf_delegate_generic_msg_type_data_block;
	request.generic.message.p1 = data_block;

	TAF_DELEGATE_DEBUG(tdi, "propagating data_block %d\n", data_block);

	FOREACH_MLO_AAP(wlc->mlc_dev, link_id) {

		if (link_id >= TAF_DELEGATE_MAX_LINKS) {
			/*
			 * TAF may support fewer links than the global system definitions
			 * in order to not allocate memory unnecessarily if these links are not used
			 */
			break;
		}

		tdli = TAF_DELEGATE_LINK_INFO_P(tdi, link_id);

		if (tdli) {
			taf_delegate_sync_request(tdli, taf_delegate_sync_req_type_generic_message,
					&request, NULL);
		} else {
			TAF_DELEGATE_ERROR(tdi, "no link info\n");
		}
	}
	return BCME_OK;
}

/*
 * MAP: Enable the DELEGATE traffic source on an AAP.
 */
static int BCMFASTPATH
td_map_bcast_ts_update(wlc_info_t *wlc, struct scb *scb, uint8 tid,
	td_ts_action_t action)
{
	taf_scb_cubby_t *scb_taf = SCB_TAF_CUBBY(wlc->taf_handle, scb);
	int link_id;
	wlc_taf_delegate_info_t *tdi = TDI_FROM_WLC(wlc);
	uint32 fail = 0;

	TAF_ASSERT(scb);

	if (!WLC_IS_MLC_MAIN(wlc)) {
		return BCME_BADADDR;
	}

	TAF_DELEGATE_DEBUG(tdi, MACF" link for tid %d action %s\n",
		ETHER_TO_MACF(scb->ea), tid, td_ts_action_name(action));

	FOREACH_MLO_AAP(wlc->mlc_dev, link_id) {

		if (link_id >= TAF_DELEGATE_MAX_LINKS) {
			/*
			 * TAF may support fewer links than the global system definitions
			 * in order to not allocate memory unnecessarily if these links are not used
			 */
			break;
		}

		/*
		 * If an aap mlo link is assoc'ed for our scb, enable its delegate traffic source.
		 */
		if (IS_MLO_LINK_ACTIVE(TAF_MLO_ASSOC_BMP(scb_taf), link_id)) {

			wlc_taf_delegate_rpc_info_t *tdli = TAF_DELEGATE_LINK_INFO_P(tdi, link_id);

			if (tdli) {
				TAF_DELEGATE_DEBUG(tdi, "scb active on link id %u\n", link_id);
				if (td_map_send_enable_ts(tdli, scb, tid, action)
					!= BCME_OK) {
					fail |= (1 << link_id);
					TAF_DELEGATE_ERROR(tdi, "link %u fail\n", link_id);

				}
			} else {
				TAF_DELEGATE_ERROR(tdi, "no link info\n");
			}

		} else {
			TAF_DELEGATE_DEBUG(tdi, "scb not active on link id %u\n", link_id);
		}

	}
	return fail == 0 ? BCME_OK : BCME_ERROR;
}

int BCMFASTPATH
wlc_taf_delegate_map_update_ts(wlc_taf_info_t *taf_info, scb_t *scb, uint8 tid,
		taf_source_type_t s_idx, taf_link_state_t state)
{
	/* As taf_link_state_t has evolved to include non-states, we need to filter the state */
	const unsigned states_we_care_about =
		(1 << TAF_LINKSTATE_NONE) |
		(1 << TAF_LINKSTATE_INIT) |
		(1 << TAF_LINKSTATE_ACTIVE) |
		(1 << TAF_LINKSTATE_NOT_ACTIVE) |
		(1 << TAF_LINKSTATE_HARD_RESET) |
		(1 << TAF_LINKSTATE_SOFT_RESET) |
		(1 << TAF_LINKSTATE_REMOVE);

	const unsigned sources_we_care_about = /* traffic sources considered as delegate level 1 */
		(1 << TAF_SOURCE_NAR) |
#if TAF_ENABLE_PSQ_PULL
		(1 << TAF_SOURCE_PSQ) |
#endif
#if TAF_ENABLE_SQS_PULL
		(1 << TAF_SOURCE_HOST_SQS) |
#endif
		(1 << TAF_SOURCE_AMPDU);

	wlc_info_t *wlc = TAF_WLCT(taf_info);
	wlc_taf_delegate_info_t *tdi = TDI_FROM_TAF_INFO(taf_info);
	uint8 new_ts = (1 << s_idx);

	if (TAF_DELEGATE_IS_DISABLED(tdi)) {
		return BCME_DISABLED;
	}

	if ((states_we_care_about & (1 << state)) == 0) {
		return BCME_NOTENABLED;	/* not an actual link state, ignore */
	}

	if ((sources_we_care_about & new_ts) == 0) {
		/* Nothing we care about here */
		return BCME_NOTENABLED;
	}

	if (!SCB_MLD_MLINK(scb)) {
		return BCME_BADADDR;
	}

	/*
	 * If any of the MAP traffic sources [NAR, AMPDU, SQS] is enabled or disabled,  update the
	 * [DELEGATE level 1] traffic source on all AAPs on which this association is active.
	 *
	 * Delegate level 2 traffic sources are controlled from SQS control block updates.
	 */
	taf_scb_cubby_t *scb_taf = SCB_TAF_CUBBY(taf_info, scb);

	TAF_DELEGATE_DEBUG(tdi,
		MACF" link for tid %d %s mask %02x state %s (current active mask 0x%02x)\n",
		ETHER_TO_MACF(scb->ea), tid, TAF_SOURCE_NAME(s_idx),
		new_ts, TAF_LINK_STATE_TXT(state),
		scb_taf->delegate_info.map.active_sources_per_tid[tid]);

	STATIC_ASSERT((sizeof(scb_taf->delegate_info.map.active_sources_per_tid[0]) * NBBY)
			>= TAF_NUM_SCHED_SOURCES);

	uint8 old_ts = scb_taf->delegate_info.map.active_sources_per_tid[tid];

	if (state == TAF_LINKSTATE_ACTIVE) {
		new_ts = old_ts | new_ts;
	} else {
		new_ts = old_ts & ~new_ts;
	}

	if (/* (old_ts == 0) && */ (new_ts != 0)) {
		/*
		 * no active source -> one or more active sources, enable.
		 */
		if (old_ts == 0) {
			td_database_update_map_flow(tdi, SCB_FLOWID(scb), tid,
				map_flow_action_prime, FALSE, 0);
		}
		td_map_bcast_ts_update(wlc, scb, tid, td_ts_action_enable);

	} else if ((old_ts != 0) && (new_ts == 0)) {
		/*
		 * one or more active sources -> no active source, disable.
		 */
		td_map_bcast_ts_update(wlc, scb, tid, td_ts_action_disable);
	}

	scb_taf->delegate_info.map.active_sources_per_tid[tid] = new_ts;

	return BCME_OK;
}

/*
 * MAP: Trigger the scheduler to release a TAB on all AAPs
 */
int BCMFASTPATH
wlc_taf_delegate_map_trigger_aap_release(wlc_taf_info_t *taf_info)
{
	wlc_info_t *wlc = TAF_WLCT(taf_info);
	wlc_taf_delegate_info_t *tdi = TDI_FROM_TAF_INFO(taf_info);
	wlc_taf_delegate_rpc_info_t *tdli;
	int link_id;

	if (TAF_DELEGATE_IS_DISABLED(tdi)) {
		return BCME_DISABLED;
	}

	TAF_ASSERT(WLC_IS_MLC_MAIN(wlc));

	if (!wlc->pub->mlo_active) {
		return BCME_NOTREADY;
	}

	FOREACH_MLO_AAP(wlc->mlc_dev, link_id) {

		if (link_id >= TAF_DELEGATE_MAX_LINKS) {
			/*
			 * TAF may support fewer links than the global system definitions
			 * in order to not allocate memory unnecessarily if these links are not used
			 */
			break;
		}

		tdli = TAF_DELEGATE_LINK_INFO_P(tdi, link_id);

		if (tdli) {
			uint32 *rsiptr = NULL;
			if (mlo_is_map_FD(wlc->mlc_dev)) {
				rsiptr = &taf_info->remote_sched_inflight[link_id];
			} else {
#if !defined(DONGLEBUILD)
				/* Use global variable for full NIC case */
				rsiptr = &taf_delegate_shared_g.remote_sched_inflight[link_id];
#else
				WL_TAFERR(wlc, "unsupported configuration, MAP must be FD\n");
				TAF_ASSERT(rsiptr); /* MAP must be FD */
				return BCME_UNSUPPORTED;
#endif
			}
			if (TAF_OPSTATE_GETI(taf_info, link_id) == TAF_STATE_RESET &&
				(*rsiptr == 0)) {

				(*rsiptr)++;

				wlc_taf_delegate_generic_message(tdli,
					taf_delegate_generic_msg_type_remote_schedule,
					NULL, TAF_DEFAULT_UNIFIED_TID,
					taf_delegate_msg_prio_normal);
			} else {
				TAF_DELEGATE_DEBUG(tdi, "skip remote release(0x%x, %d, %d)\n",
					TAF_OPSTATE_GETI(taf_info, link_id), link_id, *rsiptr);
			}
		} else {
			TAF_DELEGATE_ERROR(tdi, "no link info for link %u\n", link_id);
		}
	}
	return BCME_OK;
}

#if TAF_ENABLE_HIGHPRIO
/*
 * MAP: API to notify AAPs of hpp traffic availability
 */
int BCMFASTPATH
wlc_taf_delegate_map_notify_aap_highp(wlc_taf_info_t *taf_info)
{
	wlc_info_t *wlc = TAF_WLCT(taf_info);
	wlc_taf_delegate_info_t *tdi = TDI_FROM_TAF_INFO(taf_info);
	mlo_link_id_t link_id;

	if (TAF_DELEGATE_IS_DISABLED(tdi)) {
		return BCME_DISABLED;
	}

	TAF_ASSERT(WLC_IS_MLC_MAIN(wlc));

	if (!wlc->pub->mlo_active) {
		return BCME_NOTREADY;
	}

	FOREACH_MLO_AAP(wlc->mlc_dev, link_id) {

		if (link_id >= TAF_DELEGATE_MAX_LINKS) {
			/*
			 * TAF may support fewer links than the global system definitions
			 * in order to not allocate memory unnecessarily if these links are not used
			 */
			break;
		}

		wlc_taf_delegate_rpc_info_t *tdli = TAF_DELEGATE_LINK_INFO_P(tdi, link_id);

		if (tdli) {
			uint32 *rshiptr = NULL;
			if (mlo_is_map_FD(wlc->mlc_dev)) {
				rshiptr = &taf_info->remote_sched_hpp_inflight[link_id];
			} else {
#if !defined(DONGLEBUILD)
				/* Use global variable for full NIC case */
				rshiptr = &taf_delegate_shared_g.remote_sched_hpp_inflight[link_id];
#else
				WL_TAFERR(wlc, "unsupported configuration, MAP must be FD\n");
				TAF_ASSERT(rshiptr); /* MAP must be FD */
				return BCME_UNSUPPORTED;
#endif
			}
			if (*rshiptr == 0) {

				(*rshiptr)++;

				wlc_taf_delegate_generic_message(tdli,
					taf_delegate_generic_msg_type_remote_schedule,
					NULL, TAF_DEFAULT_UNIFIED_TID,
					taf_delegate_msg_prio_high);
			} else {
				TAF_DELEGATE_DEBUG(tdi,
					"skip remote notify hpp(0x%x, %d, %d)\n",
					TAF_OPSTATE_GETI(taf_info, (taf_instance_id_t)link_id),
						(taf_instance_id_t)link_id, *rshiptr);
			}
		} else {
			TAF_DELEGATE_ERROR(tdi, "no link info for link %u\n", link_id);
		}
	}
	return BCME_OK;
}
#endif /* TAF_ENABLE_HIGHPRIO */

int BCMFASTPATH
wlc_taf_delegate_is_enabled(wlc_info_t *wlc)
{
	wlc_taf_delegate_info_t *tdi = TDI_FROM_WLC(wlc);

	return (tdi && TAF_DELEGATE_IS_ENABLED(tdi));
}

/***************************************************************************************************
 *
 * wl driver integration (dump/dump_clear, iovars, attach/detach)
 *
 */

static const char *module_name = "taf_delegate";

#if TAF_DELEGATE_DEBUG_ENABLED

#if TIMING_DEBUG_ENABLED

typedef const char *(*namefunc_t)(int);

static void
BCMPAGEABLEFN(taf_delegate_dump_message_stats)(struct bcmstrbuf *b, delegate_message_stats_t *stats,
		unsigned count, const char *heading, namefunc_t namefunc)
{
	bool header_printed = FALSE;

	for (unsigned i = 0; i < count; ++i) {

		if (stats[i].counts_tx ||
			stats[i].counts_rx) {

			if (!header_printed) {

				header_printed = TRUE;

				BCM_BPRINT(b, "%16s %9s %9s %9s %9s %9s %9s %9s\n",
						heading, "direction",
						"count", "errors",
						"min(us)", "avg(us)", "max(us)", "total(us)");
			}

			if (stats[i].counts_tx) {
				intstats_val_t *ivp = &stats[i].timings_tx;

				BCM_BPRINT(b, "%16s %9s %9u %9u %9u %9u %9u %9u\n",
					namefunc(i),
					"sent",
					stats[i].counts_tx,
					stats[i].errors_tx,
					intstats_value_min(ivp),
					intstats_value_avg(ivp),
					intstats_value_max(ivp),
					intstats_value_tot(ivp));
			}
			if (stats[i].counts_rx) {
				intstats_val_t *ivp = &stats[i].timings_rx;

				BCM_BPRINT(b, "%16s %9s %9u %9u %9u %9u %9u %9u\n",
					namefunc(i),
					"received",
					stats[i].counts_rx,
					stats[i].errors_rx,
					intstats_value_min(ivp),
					intstats_value_avg(ivp),
					intstats_value_max(ivp),
					intstats_value_tot(ivp));

			}
		}
	}

}
#endif /* (TIMING_DEBUG_ENABLED) */

#if CALL_DEBUG_ENABLED
static const char *td_call_type_name(taf_delegate_call_type_t t)
{
	switch (t) {
	case taf_delegate_call_type_db_update_flow: return "flow db update";
	case taf_delegate_call_type_db_update_full: return "full db update";
	case taf_delegate_call_type_count: break;
	}
	return "?";
}

static void
BCMPAGEABLEFN(taf_delegate_dump_call_stats)(wlc_taf_delegate_info_t *tdi, struct bcmstrbuf *b)
{
	bool header_printed = FALSE;

	for (uint i = 0; i < taf_delegate_call_type_count; ++i)
	{
		taf_delegate_call_stats_t *p = tdi->calls;

		if (p[i].count) {
			if (!header_printed) {
				BCM_BPRINT(b, "%20s %9s %9s %9s %9s %9s\n", "Called function",
					"count", "min(us)", "ave(us)", "max(us)", "total(us)");
				header_printed = TRUE;
			}

			BCM_BPRINT(b, "%20s %9u %9u %9u %9u %9u\n", td_call_type_name(i),
				p[i].count,
				intstats_value_min(&p[i].timings),
				intstats_value_avg(&p[i].timings),
				intstats_value_max(&p[i].timings),
				intstats_value_tot(&p[i].timings));
		}
	}
}

#define DUMP_CALL_STATS(_tdi, _b) taf_delegate_dump_call_stats(_tdi, _b)
#else
#define DUMP_CALL_STATS(_tdi, _b) /* nada */
#endif /* CALL_DEBUG_ENABLED */

static void
BCMPAGEABLEFN(td_dump_aap_scb_info)(wlc_taf_delegate_info_t *tdi, taf_scb_cubby_t *scb_taf,
	struct bcmstrbuf *b)
{
	if (!scb_taf) {
		BCM_BPRINT(b, "TAF cubby -- null --");
		return;
	}

	if (TAF_IS_WDS_STA(scb_taf)) {
		BCM_BPRINT(b, "RSB "MACF, TAF_ETHERC(scb_taf));
	} else {
		BCM_BPRINT(b, "SCB "MACF" MLD "MACF, TAF_ETHERC(scb_taf),
			ETHER_TO_MACF(scb_taf->scb->mld_addr));
	}

	if (scb_taf) {
		BCM_BPRINT(b, " active l1 %02x l2 %02x, mfi %d",
			scb_taf->delegate_info.aap.active_tids_per_level[TAF_TRAFFIC_LEVEL1],
			scb_taf->delegate_info.aap.active_tids_per_level[TAF_TRAFFIC_LEVEL2],
			scb_taf->delegate_info.aap.map_flowid);
	}
}

static void
BCMPAGEABLEFN(td_dump_flow_map)(wlc_taf_delegate_info_t *tdi, struct bcmstrbuf *b)
{
	if (WLC_IS_MLC_AAP(tdi->wlc) && (tdi->flow_map)) {

		BCM_BPRINT(b, "Flow mappings [%u..%u]\n", SCB_USER_FLOWID_STARTID,
				td_flow_map_maxflows(tdi));

		for (unsigned map_flowid = SCB_USER_FLOWID_STARTID;
			map_flowid < td_flow_map_maxflows(tdi);
			++map_flowid) {

			td_scb_key_type_t kt = td_scb_key_type(tdi, map_flowid);

			if (kt != td_scb_key_type_invalid) {

				scb_t *scb;
				uint16 local_flowid = td_flow_map_lookup(tdi, map_flowid);

				if (local_flowid != TAF_DELEGATE_SCB_FLOWID_INVALID) {

					BCM_BPRINT(b, "map %3u, loc %3u, type %u ",
							map_flowid, local_flowid, kt);

					switch (kt) {

					case td_scb_key_type_scb:
						scb = td_index_to_scb(tdi, map_flowid);
						td_dump_aap_scb_info(tdi,
							SCB_TAF_CUBBY(tdi->taf_info, scb), b);
						break;

#if defined(WDS_FREXP)
					case td_scb_key_type_rsb:
					{
						wds_rsb_t *rsb = td_index_to_rsb(tdi, map_flowid);
						td_dump_aap_scb_info(tdi, RSB_TAF_CUBBY(rsb), b);
						break;
					}
#endif
					default:
						break;
					}
					BCM_BPRINT(b, "\n");
				}
			}
		}

	}
}

static void
BCMPAGEABLEFN(td_dump_database)(wlc_taf_delegate_info_t *tdi, struct bcmstrbuf *b)
{
	uint index;
	uint nflows = 0;
	bool header_done = FALSE;
	wlc_info_t *wlc = tdi->wlc;
	taf_delegate_traffic_info_t *database;

	if (mlo_is_map_FD(wlc->mlc_dev)) {
		database = tdi->delegate_database;
	} else {
#if !defined(DONGLEBUILD)
		database = taf_delegate_shared_g.map_database;
#else
		database = NULL;
#endif
	}

	if (!database) {
		BCM_BPRINT(b, "no database\n");
		return;
	}

	BCM_BPRINT(b, "database @%p as seen from this "
#if !defined(DONGLEBUILD)
		"NIC"
#else
		"DONGLE"
#endif
		" %s (MAP is %s):\n",
		database,
		WLC_IS_MLC_MAIN(wlc) ? "MAP" : "AAP",
		mlo_is_map_FD(wlc->mlc_dev) ? "FD" : "NIC");

	for (index = 0; index < td_database_entry_count(tdi); ++index) {

		for (uint8 tid = 0; tid < NUMPRIO; ++tid) {

			taf_delegate_traffic_info_t *ti;

			ti = &database[index * NUMPRIO + tid];
			if (ti->aggsf && ti->pktsize) {

				if (!header_done) {
					BCM_BPRINT(b, "%5s %6s %3s %5s %5s %5s %5s\n",
						"index",
						"flowid",
						"tid",
						"lvl1",
						"lvl2",
						"pktsz",
						"aggsf");
					header_done = TRUE;
				}

				BCM_BPRINT(b, "%5u %6d %3u %5u %5u %5u %5u\n",
					index * NUMPRIO + tid,
					td_database_index2id(tdi, index * NUMPRIO),
					tid,
					ti->level1,
					ti->level2,
					ti->pktsize,
					ti->aggsf);
				++nflows;
			}
		}
	}
	BCM_BPRINT(b, "%5u/%u active flow%s\n", nflows, td_database_entry_count(tdi) * NUMPRIO,
		(nflows == 1) ? "":"s");
}

static int
BCMPAGEABLEFN(taf_delegate_dump)(void *ctx, struct bcmstrbuf *b)
{
	wlc_taf_delegate_info_t *tdi = ctx;
	wlc_taf_delegate_rpc_info_t *tdli;
	int link_id;

	if (TAF_DELEGATE_IS_DISABLED(tdi)) {
		BCM_BPRINT(b, "delegate is disabled.\n");
		return BCME_DISABLED;
	}

	BCM_BPRINT(b, "%s dump (%s)\n", module_name,
			wlc_taf_delegate_rpc_peer_name(mlo_unit(tdi->wlc->mlc_dev)));

	if (tdi->error_count) {
		BCM_BPRINT(b, "Total number of errors: %u\n", tdi->error_count);
	}

	FOREACH_MLO_AP(tdi->wlc->mlc_dev, link_id) {

		if (link_id >= TAF_DELEGATE_MAX_LINKS) {
			/*
			 * TAF may support fewer links than the global system definitions
			 * in order to not allocate memory unnecessarily if these links are not used
			 */
			break;
		}

		tdli = TAF_DELEGATE_LINK_INFO_P(tdi, link_id);

		if (tdli) {

			BCM_BPRINT(b, "- link to %s, state %s, cache hits %u, misses %u\n",
					wlc_taf_delegate_rpc_peer_name(link_id),
					wlc_taf_delegate_rpc_state_name(tdli->link_state),
					tdli->stats.cache_hits, tdli->stats.cache_misses);

#if TIMING_DEBUG_ENABLED

			taf_delegate_dump_message_stats(b, tdli->stats.async,
					taf_delegate_async_msg_type_count,
					"Async message",
					(namefunc_t)taf_delegate_async_msg_type_name);

			taf_delegate_dump_message_stats(b, tdli->stats.sync,
					taf_delegate_sync_req_type_count,
					"Sync message",
					(namefunc_t)taf_delegate_sync_req_type_name);

			taf_delegate_dump_message_stats(b, tdli->stats.generic,
					taf_delegate_generic_msg_type_count,
					"Generic message",
					(namefunc_t)taf_delegate_generic_message_name);

			taf_delegate_dump_message_stats(b, tdli->stats.mlc_access,
				taf_delegate_mlc_access_type_count, "mlc access",
				(namefunc_t)td_mlc_access_message_name);

#endif /* (TIMING_DEBUG_ENABLED) */
		}
	}

	td_dump_flow_map(tdi, b);

	td_dump_database(tdi, b);

	DUMP_CALL_STATS(tdi, b);

	return BCME_OK;
}

static int
BCMPAGEABLEFN(taf_delegate_dump_clear)(void *ctx)
{
	wlc_taf_delegate_info_t *tdi = ctx;
	wlc_taf_delegate_rpc_info_t *tdli;
	int link_id;

	if (TAF_DELEGATE_IS_DISABLED(tdi)) {
		return BCME_DISABLED;
	}

	tdi->error_count = 0;

#if TIMING_DEBUG_ENABLED

	FOREACH_MLO_AP(tdi->wlc->mlc_dev, link_id) {

		if (link_id >= TAF_DELEGATE_MAX_LINKS) {
			/*
			 * TAF may support fewer links than the global system definitions
			 * in order to not allocate memory unnecessarily if these links are not used
			 */
			break;
		}

		tdli = TAF_DELEGATE_LINK_INFO_P(tdi, link_id);

		if (tdli) {
			bzero(&tdli->stats, sizeof(tdli->stats));
		}
	}

#endif /* (TIMING_DEBUG_ENABLED) */

#if CALL_DEBUG_ENABLED
	bzero(tdi->calls, sizeof(tdi->calls));
#endif /* CALL_DEBUG_ENABLED */

	return BCME_OK;
}
#endif /* TAF_DELEGATE_DEBUG_ENABLED */

int
BCMPAGEABLEFN(wlc_taf_delegate_dump)(wlc_taf_delegate_info_t *tdi, struct bcmstrbuf *b, bool clear)
{
#if TAF_DELEGATE_DEBUG_ENABLED
	int rc = taf_delegate_dump(tdi, b);
	if (clear) {
		taf_delegate_dump_clear(tdi);
	}
	return rc;
#else
	return BCME_UNSUPPORTED;
#endif
}

static void
td_watchdog_update_dmaptr(wlc_taf_delegate_info_t *tdi)
{
	if (HADDR64_IS_ZERO(tdi->delegate_database_map_ptr)) {

		wlc_taf_delegate_rpc_info_t *tdli = TAF_DELEGATE_LINK_INFO_P(tdi, MLO_MAP_LINKID);

		if (tdli->link_state == taf_delegate_rpc_state_up) {
			if (wlc_mlo_is_operable(tdi->wlc)) {
				TAF_DELEGATE_DEBUG(tdi, "requesting DMA pointers from MAP\n");
				/* Link is up and mlo is functional. Request the MAP dma address */
				wlc_taf_delegate_generic_message(tdli,
					taf_delegate_generic_msg_type_get_map_dmaptr, NULL, 0, 0);
			} else {
				TAF_DELEGATE_DEBUG(tdi, "waiting for mlo...\n");
			}
		}
	}

}

static watchdog_result_t BCMFASTPATH
taf_delegate_watchdog(void *handle)
{
	wlc_taf_delegate_info_t *tdi = handle;
	wlc_taf_delegate_rpc_info_t *tdli;
	wlc_info_t *wlc = tdi->wlc;
	int link_id;

	if (TAF_DELEGATE_IS_DISABLED(tdi) || !TAF_TAB_ENABLED(wlc->pub)) {
		return WATCHDOG_RESULT_OK;
	}

	FOREACH_MLO_AP(wlc->mlc_dev, link_id) {

		if (link_id >= TAF_DELEGATE_MAX_LINKS) {
			/*
			 * TAF may support fewer links than the global system definitions
			 * in order to not allocate memory unnecessarily if these links are not used
			 */
			break;
		}

		tdli = TAF_DELEGATE_LINK_INFO_P(tdi, link_id);

		if (tdli && tdli->link_state == taf_delegate_rpc_state_unknown) {
			taf_delegate_probe(tdli);
		}
	}

	if (WLC_IS_MLC_AAP(wlc)) {
		td_watchdog_update_dmaptr(tdi);
	}

#if !defined(DONGLEBUILD)
	if (WLC_IS_MLC_MAIN(wlc)) {
		/*
		 * After an MLO role change, an AAP that has become a MAP may not have a database
		 * allocated. Do that dynamically now, and set up the global NIC database pointer.
		 */
		if (!tdi->delegate_database) {
			td_database_alloc(tdi);
		}
		if (taf_delegate_shared_g.map_database != tdi->delegate_database) {
			taf_delegate_shared_g.map_database = tdi->delegate_database;
		}
	}
#endif /* !defined(DONGLEBUILD) */

	return WATCHDOG_RESULT_OK;
}

static int BCMFASTPATH
taf_delegate_up(void *handle)
{
	wlc_taf_delegate_info_t *tdi = handle;

	BCM_REFERENCE(tdi);

	TAF_DELEGATE_DEBUG(tdi, "\n");

	return BCME_OK;
}

static void BCMFASTPATH
taf_delegate_down(void *handle)
{
	wlc_taf_delegate_info_t *tdi = handle;

	BCM_REFERENCE(tdi);

	TAF_DELEGATE_DEBUG(tdi, "\n");

}

wlc_taf_delegate_info_t *
BCMATTACHFN(wlc_taf_delegate_attach)(wlc_taf_info_t *taf_info)
{
	wlc_taf_delegate_info_t *tdi;
	wlc_info_t *wlc = TAF_WLCT(taf_info);
	int link_id;

	tdi = MALLOCZ(wlc->osh, sizeof(*tdi));
	if (!tdi) {
		WL_ERROR(("wl%d: %s: out of mem, malloced %d bytes\n",
				wlc->pub->unit, __FUNCTION__, MALLOCED(wlc->pub->osh)));
		goto fail;
	}

	tdi->wlc = wlc;
	tdi->taf_info = taf_info;

	tdi->map_scb_first = SCB_USER_FLOWID_STARTID;
	tdi->map_scb_count = wlc->maxscb;
#if defined(WDS_FREXP)
	tdi->map_rsb_first = RSB_FLOWID_STARTID(wlc);
	tdi->map_rsb_count = WDS_RSB_MAX_FLOWS;
#endif

#if TAF_DELEGATE_DEBUG_ENABLED
	tdi->debug_bits = TAF_DELEGATE_DEFAULT_DEBUG_BITS;
#endif /* (TAF_DELEGATE_DEBUG_ENABLED) */

	MALLOC_SET_NOPERSIST(wlc);
	for (link_id = MLO_MAP_LINKID; link_id < mlo_total(wlc->mlc_dev); link_id++) {

		if (link_id >= TAF_DELEGATE_MAX_LINKS) {
			/*
			 * TAF may support fewer links than the global system definitions
			 * in order to not allocate memory unnecessarily if these links are not used
			 */
			break;
		}

		// On the MAP, we want to allocate a link info for each AAP link.
		// On all AAPs, we only want a link info for the MAP link.

		switch (link_id) {
		/*
		 * Enable selected links for probing in the watchdog.
		 */
		case MLO_MAP_LINKID:
			if (WLC_IS_MLC_AAP(wlc)) {
				if (taf_delegate_rpc_init(tdi, link_id) != BCME_OK) {
					MALLOC_CLEAR_NOPERSIST(wlc);
					goto fail;
				}
			}
			break;
		case MLO_AAP0_LINKID:
		case MLO_AAP1_LINKID:
#if (WLC_MAX_MLO_LINKS > 3)
		case MLO_AAP2_LINKID:
#endif /* WLC_MAX_MLO_LINKS */
			if (WLC_IS_MLC_MAIN(wlc)) {
				TAF_OPSTATE_SETI(taf_info, TAF_STATE_RESET,
					TAF_LINKID_TO_INSTANCE(taf_info, link_id));

				if (taf_delegate_rpc_init(tdi, link_id) != BCME_OK) {
					MALLOC_CLEAR_NOPERSIST(wlc);
					goto fail;
				}
			}
			break;
		}
	}
	MALLOC_CLEAR_NOPERSIST(wlc);

	if (td_database_create(tdi) != BCME_OK) {
		goto fail;
	}

	if (wlc_module_register(wlc->pub,
		NULL,	/* no iovars - use the 'wl taf delegate' command */
		module_name, tdi,
		NULL,	/* no iovars */
		NULL, taf_delegate_up, taf_delegate_down)) {
		WL_ERROR(("wl%d: %s: wlc_module_register failed\n", wlc->pub->unit, __FUNCTION__));
		goto fail;
	}
	wlc_watchdog_add(wlc, taf_delegate_watchdog, tdi);

#if TAF_DELEGATE_DEBUG_ENABLED
	wlc_dump_add_fns(wlc, module_name, taf_delegate_dump, taf_delegate_dump_clear, tdi);
#endif /* (TAF_DELEGATE_DEBUG_ENABLED) */

	return tdi;

fail:
	wlc_taf_delegate_detach(tdi);
	return NULL;
}

void
BCMATTACHFN(wlc_taf_delegate_detach)(wlc_taf_delegate_info_t *tdi)
{
	if (!tdi) {
		return;
	}

	taf_delegate_rpc_deinit(tdi);

	td_flow_map_destroy(tdi);

	td_database_destroy(tdi);

	td_database_dma_entry_destroy(tdi);

	wlc_module_unregister(tdi->wlc->pub, module_name, tdi);

	MFREE(tdi->wlc->pub->osh, tdi, sizeof(*tdi));

}

/***************************************************************************************************
 *
 * TAF IOVAR integration.
 *
 */
typedef struct {
	const char *command;
	int (*action)(wlc_info_t *wlc, bcmstrbuf_t *b, char *params);
} td_iovar_action_t;

static int
td_parse_show_cmds(const td_iovar_action_t *table, bcmstrbuf_t *b)
{
	BCM_BPRINT(b, "valid options are: ");
	for (int i = 0; table[i].command; ++i) {
		if (table[i].action) {
			BCM_BPRINT(b, " %s", table[i].command);
		}
	}
	BCM_BPRINT(b, "\n");
	return BCME_OK;
}

static int
td_parse_command(const td_iovar_action_t *table, wlc_info_t *wlc, bcmstrbuf_t *b, char *cmd)
{
	int nfound = 0;
	const td_iovar_action_t *action;
	int cmdlen = strlen(cmd);

	if (cmdlen == 0) {
		return td_parse_show_cmds(table, b);
	}

	for (int i = 0; table[i].command; ++i) {
		if (!strncmp(table[i].command, cmd, cmdlen)) {
			action = &table[i];
			++nfound;
		}
	}

	switch (nfound) {
		case 0:
			BCM_BPRINT(b, "command '%s' not found\n", cmd);
			return BCME_NOTFOUND;
		case 1:
			break;
		default:
			BCM_BPRINT(b, "command '%s' is ambiguous\n", cmd);
			return BCME_STRLEN;
	}

	if (action->action == NULL) {
		return td_parse_show_cmds(table, b);
	}

	cmd += cmdlen + 1;

	return action->action(wlc, b, cmd);

}

static int
BCMPAGEABLEFN(td_cmd_dump)(wlc_info_t *wlc, bcmstrbuf_t *b, char *cmd)
{
#if TAF_DELEGATE_DEBUG_ENABLED
	taf_delegate_dump(TDI_FROM_WLC(wlc), b);
#endif /* TAF_DELEGATE_DEBUG_ENABLED */
	return BCME_OK;
}

#if TAF_DELEGATE_DEBUG_ENABLED
static int
td_parse_value(bcmstrbuf_t *b, char *cmd, uint32 *retval)
{
	char *end;
	uint32 value = bcm_strtoul(cmd, &end, 0);
	if (*cmd && !*end) {
		*retval = value;
		return BCME_OK;
	}
	BCM_BPRINT(b, "invalid numeric value '%s'\n", cmd);
	return BCME_BADARG;
}

static int
td_cmd_debug(wlc_info_t *wlc, bcmstrbuf_t *b, char *cmd)
{
	wlc_taf_delegate_info_t *tdi = TDI_FROM_WLC(wlc);

	if (*cmd) {
		uint32 value;
		int rc = td_parse_value(b, cmd, &value);
		if (rc != BCME_OK) {
			return rc;
		}
		tdi->debug_bits = value;
	}
	BCM_BPRINT(b, "taf delegate debug is %#x\n", tdi->debug_bits);
	return BCME_OK;
}

static int
td_cmd_rpc_ping(wlc_info_t *wlc, bcmstrbuf_t *b, char *cmd)
{
	if (*cmd) {
		uint32 value;
		int rc = td_parse_value(b, cmd, &value);
		if ((rc == BCME_OK) && (value < TAF_DELEGATE_MAX_LINKS)) {
			return wlc_taf_delegate_ping(TDI_FROM_WLC(wlc), value);
		}
	}
	BCM_BPRINT(b, "usage: taf delegate rpc ping <peer>\n  peer: 0=MAP, 1=AAP0, ...\n");
	return BCME_BADARG;
}

/*
 * wl taf delegate rpc trigger [tid]
 *
 * Command for testing functionality and timing of the taf remote scheduler trigger.
 * Only works on the MAP, triggers all AAPs.
 */
static int
td_cmd_rpc_trigger(wlc_info_t *wlc, bcmstrbuf_t *b, char *cmd)
{

	if (!WLC_IS_MLC_MAIN(wlc)) {
		BCM_BPRINT(b, "`delegate rpc trigger` is only valid on the MAP\n");
		return BCME_OK;
	}

#if TAF_ENABLE_HIGHPRIO
	bool hpp = FALSE;

	if (*cmd) {
		if (!strncmp("hpp", cmd, strlen(cmd))) {
			hpp = TRUE;
		} else {
			BCM_BPRINT(b, "usage: taf delegate rpc trigger [hpp]\n");
			return BCME_OK;
		}
	}

	BCM_BPRINT(b, "sending remote %strigger\n", hpp ? "hpp ":"");

	if (hpp) {
		return wlc_taf_delegate_map_notify_aap_highp(wlc->taf_handle);
	}
#else
	BCM_BPRINT(b, "sending remote trigger\n");
#endif /* TAF_ENABLE_HIGHPRIO */

	return wlc_taf_delegate_map_trigger_aap_release(wlc->taf_handle);
}

static int
td_cmd_rpc(wlc_info_t *wlc, bcmstrbuf_t *b, char *cmd)
{
	static const td_iovar_action_t table[] = {
			{ "ping", 	td_cmd_rpc_ping },
			{ "trigger", 	td_cmd_rpc_trigger },
			{ "help",	NULL },
			{ NULL, NULL }
	};
	return td_parse_command(table, wlc, b, cmd);
}

static int
td_cmd_db_reset(wlc_info_t *wlc, bcmstrbuf_t *b, char *cmd)
{
	td_database_reset(wlc->taf_handle->delegate_info);
	return BCME_OK;
}

static int
td_cmd_db_update(wlc_info_t *wlc, bcmstrbuf_t *b, char *cmd)
{
	if (WLC_IS_MLC_MAIN(wlc)) {
		td_database_update_map(wlc->taf_handle->delegate_info);
	}

	if (WLC_IS_MLC_AAP(wlc)) {
		td_database_update_aap(wlc->taf_handle->delegate_info);
	}

	return BCME_OK;
}

static int
BCMPAGEABLEFN(td_cmd_db_dump)(wlc_info_t *wlc, bcmstrbuf_t *b, char *cmd)
{
	void *p = NULL;
	wlc_taf_info_t *taf_info = wlc->taf_handle;
	wlc_taf_delegate_info_t *tdi = taf_info->delegate_info;

	if (mlo_is_map_FD(wlc->mlc_dev)) {
		p = tdi->delegate_database;
	} else {
#if !defined(DONGLEBUILD)
		p = taf_delegate_shared_g.map_database;
#else
		BCM_BPRINT(b, "invalid configuration, NIC cannot be MAP !\n");
#endif /* not DONGLEBUILD */
	}

	BCM_BPRINT(b, "tdi->db %p, db %p\n", tdi->delegate_database, p);

	td_dump_database(tdi, b);

	return BCME_OK;
}

static int
td_cmd_database(wlc_info_t *wlc, bcmstrbuf_t *b, char *cmd)
{
	static const td_iovar_action_t table[] = {
		{ "dump",	td_cmd_db_dump },
		{ "reset",	td_cmd_db_reset },
		{ "update",	td_cmd_db_update },
		{ NULL, NULL }
	};
	return td_parse_command(table, wlc, b, cmd);
}

#endif /* TAF_DELEGATE_DEBUG_ENABLED */

int wlc_taf_delegate_command(wlc_info_t *wlc, bcmstrbuf_t *b, char *cmd)
{
	static const td_iovar_action_t table[] = {
#if TAF_DELEGATE_DEBUG_ENABLED
			{ "debug-mask",	td_cmd_debug },
			{ "database",	td_cmd_database },
			{ "rpc",	td_cmd_rpc },
#endif
			{ "dump",	td_cmd_dump },
			{ "help",	NULL },
			{ NULL, NULL }
	};

	cmd += strlen(cmd) + 1;	/* skip the "delegate" command */

	if (*cmd == '\0') {
		bool enabled = wlc_taf_delegate_is_enabled(wlc);
		BCM_BPRINT(b, "taf delegate is %sabled, %sable taf tab to change\n",
				(enabled) ? "en" : "dis", (enabled) ? "dis" : "en");
		return BCME_OK;
	}

	return td_parse_command(table, wlc, b, cmd);
}

static int
taf_delegate_rpc_init(wlc_taf_delegate_info_t *tdi, mlo_link_id_t peer)
{
	wlc_info_t *wlc = tdi->wlc;
	wlc_taf_delegate_rpc_info_t *tdli;

	TAF_DELEGATE_DEBUG(tdi, "(peer %u)\n", peer);

	TAF_ASSERT(peer < TAF_DELEGATE_MAX_LINKS);		/* in range */
	TAF_ASSERT(peer != WLC_LINKID(wlc));		/* and not ourselves */
	TAF_ASSERT(tdi->link_info[peer] == NULL);		/* and not yet allocated */

	tdli = MALLOCZ(wlc->osh, sizeof(*tdli));

	if (!tdli) {
		WL_ERROR(("failed to allocate %u-byte taf delegate rpc info for peer %u\n",
				(unsigned)sizeof(*tdli), peer));
		return BCME_NOMEM;
	}

	tdli->delegate_info = tdi;
	tdli->link_id = peer;
	tdli->link_state = taf_delegate_rpc_state_unknown;
	tdli->sync_handler_fn = taf_sync_request_handler;
	tdli->async_msg_handler_fn = taf_delegate_process_async_msg;
	tdli->taf_info = tdi->taf_info;

	tdi->link_info[peer] = tdli;

#if !defined(DONGLEBUILD)
	bzero(&taf_delegate_shared_g, sizeof(taf_delegate_shared_g));
#endif

	return BCME_OK;
}

static void
taf_delegate_rpc_deinit(wlc_taf_delegate_info_t *tdi)
{
	int link_id;

	for (link_id = MLO_MAP_LINKID; link_id < mlo_total(tdi->wlc->mlc_dev); link_id++) {
		wlc_taf_delegate_rpc_info_t *tdli = tdi->link_info[link_id];

		if (tdli) {
			bzero(tdli, sizeof(*tdli));
			MFREE(tdi->wlc->osh, tdli, sizeof(*tdli));
			tdi->link_info[link_id] = NULL;
		}
	}
}

/*
 * RPC reconfiguration when MAP role migration is triggered
 */
int
wlc_taf_delegate_rpc_reconfig(wlc_taf_info_t *taf_info, mlo_link_id_t new_link_id)
{
	wlc_taf_delegate_info_t *tdi = TDI_FROM_TAF_INFO(taf_info);
	mlo_link_id_t peer;
	int ret = BCME_OK;

	if (!tdi) {
		return ret;
	}

	taf_delegate_rpc_deinit(tdi);

	td_flow_map_destroy(tdi);

	td_database_reset(tdi);

	if (new_link_id != MLO_MAP_LINKID) {
		if ((ret = taf_delegate_rpc_init(tdi, MLO_MAP_LINKID)) != BCME_OK) {
			WL_ERROR(("%s: rpc init failed for link_id %d\n",
				__FUNCTION__, MLO_MAP_LINKID));
			goto rpc_reconfig_fail;
		}
	} else {
		for (peer = MLO_AAP0_LINKID; peer < mlo_total(tdi->wlc->mlc_dev); peer++) {
			if ((ret = taf_delegate_rpc_init(tdi, peer)) != BCME_OK) {
				WL_ERROR(("%s: rpc init failed for link_id %d\n",
					__FUNCTION__, peer));
				goto rpc_reconfig_fail;
			}
		}
	}

	return ret;

rpc_reconfig_fail:
	taf_delegate_rpc_deinit(tdi);

	return ret;
}

void
wlc_taf_delegate_reset_remote_sched_inflight(wlc_taf_info_t *taf_info)
{
#if !defined(DONGLEBUILD)
	bzero(&taf_delegate_shared_g.remote_sched_inflight,
		sizeof(taf_delegate_shared_g.remote_sched_inflight));
#else
	bzero(&taf_info->remote_sched_inflight,
		sizeof(taf_info->remote_sched_inflight));
#endif /* !DONGLEBUILD */
}

taf_delegate_traffic_info_t * BCMFASTPATH
wlc_taf_delegate_database_entry(wlc_taf_delegate_info_t *tdi, uint16 map_flowid, uint8 tid)
{

	int index = td_database_index(tdi, map_flowid, tid);
	if (index >= 0) {

		if (mlo_is_map_FD(tdi->wlc->mlc_dev)) {
			if (tdi->delegate_database) {
				return &tdi->delegate_database[index];
			}
		} else {
#if !defined(DONGLEBUILD)
			if (taf_delegate_shared_g.map_database) {
				return &taf_delegate_shared_g.map_database[index];
			}
#else
			WL_TAFERR(tdi->wlc, "invalid configuration, NIC cannot be MAP\n");
#endif /* not DONGLEBUILD */
		}
	}
	return NULL;
}

int BCMFASTPATH
wlc_taf_delegate_database_update_flow(wlc_taf_delegate_info_t *tdi, uint16 flowid, uint8 tid)
{
	if (TAF_DELEGATE_IS_DISABLED(tdi)) {
		return BCME_DISABLED;
	}

	if (WLC_IS_MLC_MAIN(tdi->wlc)) {
		return td_database_update_map_flow(tdi, flowid, tid,
				map_flow_action_update, FALSE, 0);
	}

	return BCME_OK;
}

int BCMFASTPATH
wlc_taf_delegate_database_update_flow_l2(wlc_taf_delegate_info_t *tdi, uint16 flowid, uint8 tid,
		uint32 l2_packet_count)
{
	if (TAF_DELEGATE_IS_DISABLED(tdi)) {
		return BCME_DISABLED;
	}

	if (WLC_IS_MLC_MAIN(tdi->wlc)) {
		return td_database_update_map_flow(tdi, flowid, tid,
				map_flow_action_update_l2, FALSE, l2_packet_count);
	}

	return BCME_OK;
}

int BCMFASTPATH
wlc_taf_delegate_database_sync_scb_flows(wlc_taf_info_t *taf_info, scb_t *scb)
{
	wlc_info_t *wlc = TAF_WLCT(taf_info);

	if (WLC_IS_MLC_MAIN(wlc)) {

		TAF_DELEGATE_DEBUG(taf_info->delegate_info, MACF" updating all flows\n",
				TAF_SAFE_ETHERS(scb));

		for (uint tid = 0; tid < NUMPRIO; ++tid) {
			td_database_update_map_flow(taf_info->delegate_info, SCB_FLOWID(scb), tid,
				map_flow_action_update, FALSE, 0);
		}
		wlc_taf_delegate_map_trigger_aap_release(taf_info);
	}
	return BCME_OK;
}

int wlc_taf_delegate_cleanup_flows(wlc_taf_info_t *taf_info, taf_scb_cubby_t* scb_taf)
{
	wlc_info_t *wlc = TAF_WLCT(taf_info);

	if (TAF_DELEGATE_IS_DISABLED(taf_info->delegate_info)) {
		return BCME_DISABLED;
	}

	if (WLC_IS_MLC_MAIN(wlc)) {
		for (uint tid = 0; tid < NUMPRIO; ++tid) {
			td_database_update_map_flow(taf_info->delegate_info,
				TAF_GET_FLOWID(scb_taf), tid, map_flow_action_clear, FALSE, 0);
		}
	}

	if (WLC_IS_MLC_AAP(wlc)) {
		wlc_taf_delegate_aap_update_scb_map_flowid(taf_info, scb_taf,
			TAF_DELEGATE_SCB_FLOWID_INVALID, 0);
		td_database_update_aap(taf_info->delegate_info);
	}

	return BCME_OK;
}

#if TAF_ENABLE_HIGHPRIO
void
wlc_taf_delegate_reset_remote_sched_hpp_inflight(wlc_taf_info_t *taf_info)
{
	bzero(&taf_info->remote_sched_hpp_inflight,
		sizeof(taf_info->remote_sched_hpp_inflight));

#if !defined(DONGLEBUILD)
	bzero(&taf_delegate_shared_g.remote_sched_hpp_inflight,
		sizeof(taf_delegate_shared_g.remote_sched_hpp_inflight));
#endif

}
#endif /* TAF_ENABLE_HIGHPRIO */
#endif /* TAF_ENABLE_DELEGATE */

#endif /* defined(WLTAF_DELEGATE) */
