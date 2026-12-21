/*
 * QoS Management - Smart Haul Feature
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
 * <<Broadcom-WL-IPTag/Proprietary>>
 *
 * $Id: qm_mlo_sh_utils.c $
 */

#include <fcntl.h>
#include <sys/stat.h>

#include <bcmparams.h>
#include <bcmiov.h>
#include "qm_utils.h"
#include "qm_main.h"
#ifdef BCM_QOSMGMT_MULTIAP
#include <qm_cli.h>
#include "qm_mesh_utils.h"
#include "qm_mlo_sh_utils.h"
#include "qm_mlo_sh_algo.h"
#endif /* BCM_QOSMGMT_MULTIAP */

#define SH_CHANSPEC_STR_MAX 20

/* offset between the expected stats collection and algo run */
#define SH_ROOT_ALGO_OFFSET_MS 500	/* 500 ms */

#define SH_CAP_RESP_TM 3000		/* 3 seconds */
#define SH_ROOT_CAP_RESP_PEND_MAX 5	/* retry times beofre downgrade or claim fail */
#define SH_ROOT_CAP_QUERY_PREF_VER 2	/* try ver 2 first */

#define SH_AGENT_BEACON_MAX_TTL 5
#define SH_BEACON_INTV_MAX	10
#define SH_DEV_TTL_MAX		10

#ifndef MLO_STR
#define MLO_STR 0
#endif

#ifndef MIN
#define MIN(a, b) ((a) > (b) ? (b) : (a))
#endif

/* This marks the start of a packed structure section. */
#include <packed_section_start.h>
/* inefficient, but needs to be backward compatible to v1 */
typedef struct sh_cap_query_v1 {
	uint8 ver;
	struct ether_addr root_almac;
} sh_cap_query_v1_t;

typedef struct sh_cap_resp_v1 {
	uint8 ver;
	uint8 resv;
	struct ether_addr almac;
	struct ether_addr root_almac;
	struct ether_addr self_mld_addr;
	uint8 mlo_num_links;
	sh_mlo_link_info_t mlo_link_info[MAX_MLO_LINKS];
	uint8 pads[2];
} sh_cap_resp_v1_t;

typedef struct sh_cap_query_v2 {
	uint8 ver;
	uint8 pad;
	struct ether_addr root_almac;
	struct ether_addr rptr_almac;	/* almac of the recver */
} sh_cap_query_v2_t;

typedef struct sh_cap_resp_v2 {
	uint8 ver;
	uint8 nlink;			/* num of mlo links, max 4 */
	struct ether_addr root_almac;
	struct ether_addr self_almac;
	struct ether_addr self_mld;
	uint8 wlc_unit[MAX_MLO_LINKS];
	uint8 link_id[MAX_MLO_LINKS];
	chanspec_t chspec[MAX_MLO_LINKS];
} sh_cap_resp_v2_t;

/* unicast timing sync protocol
 *
 * beacon: from root ap to all smarthaul repeaters, not broadcast, more like a multicast.
 *	It carries part of beacon's info, part of probe's (request for stats)
 *	The repeaters uses the beacon info to align its timing to the root ap, so they can
 *	collect and send their stats at about the same time.
 *
 * stats: from smarthaul repeaters (v2 or later) to the root ap.
 *	It carries the stats, and also timing info to allow the root ap to correlate the stats
 *	to the specific stats cycle, estimated round trip time, current repeater timer drift, etc
 *
 * The protocol is designed to keep it simple on repeaters and let the root to do most of the
 * calculations and adjustments.
 *
 * The current plan is to use HLD. It may switch to direct L4 (UDP) or L2 (TBD) messages if the
 * overhead of HLD is unbearable.
 */
typedef struct sh_beacon {
	uint16 sh_idx;		/* root assigned sh_idx */
	uint16 cycle_cnt;	/* to align the stats sequence */
	uint16 cycle_ms;
	uint16 delay_2ma;	/* average 2-way propagation delay */
	uint32 root_time;	/* time beacon is built/sent */
} sh_beacon_t;

/* TBD: add ver */
typedef struct sh_beacon_msg {
	uint8 ver;
	uint8 intv;		/* beacon interval, unit in cycles */
	uint16 size;
	sh_beacon_t beacon;
} sh_beacon_msg_t;

typedef struct sh_agent_stats {
	uint16 sh_idx;		/* copied back from last recved beacon */
	uint16 cycle_cnt;	/* copied back from last recved beacon */
	uint32 root_time;	/* copied back from last recved beacon */

	sh_stats_t sh_stats[1];	/* at least chanim status */
} sh_agent_stats_t;

/* TBD: add ver */
typedef struct sh_agent_stats_msg {
	uint8 ver;
	uint8 stat_cnt;		/* >= 1 */
	uint16 size;
	sh_agent_stats_t agent_stats;
} sh_agent_stats_msg_t;

/* This marks the end of a packed structure section. */
#include <packed_section_end.h>

typedef union sh_cap_query {
	sh_cap_query_v1_t v1;
	sh_cap_query_v2_t v2;
} sh_cap_query_t;

typedef union sh_cap_resp {
	sh_cap_resp_v1_t v1;
	sh_cap_resp_v2_t v2;
} sh_cap_resp_t;

typedef enum sh_mlo_bss_type {
	SH_MLO_FH_BSS,
	SH_MLO_BH_BSS,
	SH_MLO_BH_STA,
	SH_MLO_AP_BSS,		/* non-mesh AP BSS types */
	SH_MLO_BSS_OTH,		/* non-mesh non-AP BSS types */
	SH_MLO_BSS_INVALID,
	SH_MLO_BSS_MAX = SH_MLO_BSS_INVALID
} sh_mlo_bss_type_t;

/* follow mlo tidmap_enab definitions */
#define SH_TIDMAP_DISAB		0
#define SH_TIDMAP_ENAB_FULL	1
#define SH_TIDMAP_ENAB_PARTIAL	2
#define SH_TIDMAP_UNDEF		0xFF

typedef struct sh_mlo_bss {
	struct sh_mlo_bss *next;
	uint8 mld_unit;
	uint8 num_links;
	uint8 tidmap_enab;
	uint8 bsscfg_unit;
	sh_mlo_bss_type_t type;
	char ifname[IFNAMSIZ];
	struct ether_addr self_mld_addr;
} sh_mlo_bss_t;

typedef struct sh_dev_info {
	struct sh_dev_info *next;
	struct ether_addr almac;
	sh_mlo_info_t mlo_info;		/* AP view of dev mlo info, including BH */
	sh_mlo_info_t agent_mlo_info;	/* agent view of BH only mlo info */
	sh_mlo_bss_t *mlo_bss;
	/* TBD: all it's BH AP related info */

	uint32 stats_cycle;	/* last cycle this dev got valid stats */
	uint32 cons_cycle;	/* cycle this dev got constructed */
	uint32 lkch_cycle;	/* cycle of last link change */
	uint32 lkch_cnt;	/* # of link changes */

	/* cap & beacon exch field, mlost valid for agents only */
	sh_idx_t sh_idx;
	uint16 delay_2ma;	/* moving average of 2-way propagation delay, if agent */
	uint8 beacon_pend;	/* only send 1 beacon every K >= 1 cycles */

	uint8 cap_resp_pend;	/* retry if no cap resp recved yet */
	uint8 cap_query_ver;	/* cur tried cap_query version */

	uint8 active_link_map;	/* copy of last nbr update, invalid for remote agents */
	uint8 flags;
} sh_dev_info_t;

/*
 * This represents a smarthaul repeater agent
 *
 * By 24.1, smarthaul agents only notify the smarthaul root of its existance
 *
 * Post 24.1, smarthaul agents will do the following under guidances from the root
 *	time sync to smarthaul root
 *	collect stats and sends stats at time specified by root
 *	execute linkset change cmds sent by root for its downstream mlo devices
 */
typedef struct sh_agent_info {
	struct sh_utils *sh;	/* back pointer */
	sh_dev_info_t dev;

	/* cap exchange fields */
	uint8 cap_resp_pend;
	uint8 cap_query_ver;

	/* time sync fields */
	sh_beacon_t beacon;	/* last recved beacon */
	uint32 beacon_time;	/* local time beacon recved */
	int16 time_offset;	/* time offset used by stats msgs, unit in ms */
	uint8 beacon_ttl;	/* max missing N beacons */
	uint8 beacon_intv;
} sh_agent_info_t;

/*
 * smarthaul root
 *	provides platform utilities to the root algorithm of both smarthaul and idls
 */
typedef struct sh_root_info {
	struct sh_utils *sh;	/* back pointer */
	sh_dev_info_t *devs;
	sh_dev_info_t local_dev;
	uint8 num_devs;
	uint8 beacon_intv;	/* how many cycles to send 1 beacon */
	bool algo_timer_on;
	uint16 algo_cnt;	/* increases every time algo runs */
	uint16 cycle_cnt;	/* increases every stats timer */
	uint32 cycle_time;	/* in units of ms, cycle start time */
	struct sh_algo_info *algo_info;

	/* Following bit vector keeps track of allocated smart haul link index.
	 * Add agent/repeater function will search for first non-zero bit and
	 * assign the associated bit position as the new repeater's smart haul index.
	 * Delete agent/repeater routine will clear bit
	 * associated with repeater's smart haul index.
	 */
	uint8 bitvec[SH_IDX_MASK_LEN];
} sh_root_info_t;

struct sh_utils {
	qosmgmt_t *qosmgmt;	/* back pointer */
	bool enabled;
	bool is_root;
	bool stopped;
	bool stats_timer_on;
	bool cap_resp_timer_on;
	bool inited;
	int8 ref_cnt;
	int cycle_ms;	/* cycle duration in miliseconds */

	union {		/* unamed union */
		sh_agent_info_t agent;
		sh_root_info_t root;
	};
	sh_mlo_bss_t *mlo_bss_list;

	/* the root AP has 2 almacs, one for the controller, one for the agent. Smarthaul protocol
	 * uses the root almac.
	 */
	struct ether_addr root_almac;	/* root agent */
	struct ether_addr ctrl_almac;	/* controller */
	sh_dev_info_t *local_dev;
};

/* forward static function declarations */
static void sh_utils_stats_timer_cb(bcm_usched_handle *hdl, void *arg);
static void sh_utils_cap_resp_timer_cb(bcm_usched_handle *hdl, void *arg);
static void sh_utils_algo_timer_cb(bcm_usched_handle *hdl, void *arg);
static int sh_utils_get_self_almac(struct sh_utils *sh, struct ether_addr *almac);
static int sh_root_send_cap_query(sh_root_info_t *root, sh_dev_info_t *dev, bool is_timer);
static sh_dev_info_t *sh_root_construct_dev(sh_root_info_t *root, uint8 flags,
		struct ether_addr *ea, wl_mlo_scb_info_t *msi, sh_mlo_bss_t *mlo_bss);
static int sh_root_destruct_dev(sh_root_info_t *root, sh_dev_info_t *dev);
static sh_dev_info_t *sh_root_find_dev_by_mld(sh_root_info_t *root, struct ether_addr *ea);
static void sh_root_ttl_eval_devs(sh_root_info_t *root);
static void sh_root_purge_del_devs(sh_root_info_t *root);
static void sh_root_mark_del_dev(sh_root_info_t *root, sh_dev_info_t *dev);
static sh_dev_info_t *sh_root_find_dev_by_almac(sh_root_info_t *root, struct ether_addr *ea);
static int sh_root_upd_dev_to_algo(sh_root_info_t *root, sh_dev_info_t *dev);
static int sh_root_upd_stats_to_algo(sh_root_info_t *root, sh_dev_info_t *dev,
		sh_stats_t *sh_stats);
static int sh_agent_send_cap_resp(sh_agent_info_t *agent);

/* member set/get methods */

#define DEV_MLD_MACF(dev) ETHER_TO_MACF(*(sh_dev_get_mld(dev)))
#define DEV_ALMAC_MACF(dev) ETHER_TO_MACF(*(sh_dev_get_almac(dev)))
#define AGENT_MLD_MACF(agent) ETHER_TO_MACF(*(sh_agent_get_agent_mld(agent)))
#define AGENT_ALMAC_MACF(agent) ETHER_TO_MACF(*(sh_agent_get_agent_almac(agent)))
#define AGENT_ROOT_ALMAC_MACF(agent) ETHER_TO_MACF(*(sh_agent_get_root_almac(agent)))
#define ROOT_MLD_MACF(root) ETHER_TO_MACF(*(sh_root_get_root_mld(dev)))
#define ROOT_ALMAC_MACF(root) ETHER_TO_MACF(*(sh_root_get_root_almac(root)))

static const char *mlo_bss_type_names[SH_MLO_BSS_MAX + 1] = {"fh_bss", "bh_bss", "bh_sta",
		"ap_bss", "bss_oth", "bss_inv"};
#define MLO_BSS_TYPE_NAME(t) mlo_bss_type_names[(t)]

static struct ether_addr *
sh_dev_get_almac(sh_dev_info_t *dev)
{
	return &dev->almac;
}

static struct ether_addr *
sh_dev_get_mld(sh_dev_info_t *dev)
{
	return &dev->mlo_info.self_mld_addr;
}

static struct ether_addr *
sh_agent_get_root_almac(sh_agent_info_t *agent)
{
	return &agent->sh->root_almac;
}

static struct ether_addr *
sh_agent_get_agent_almac(sh_agent_info_t *agent)
{
	return sh_dev_get_almac(&agent->dev);
}

static struct ether_addr *
sh_agent_get_agent_mld(sh_agent_info_t *agent)
{
	return sh_dev_get_mld(&agent->dev);
}

static struct ether_addr *
sh_root_get_root_almac(sh_root_info_t *root)
{
	return &root->sh->root_almac;
}

static struct ether_addr *
sh_root_get_rptr_almac(sh_root_info_t *root, sh_dev_info_t *dev)
{
	ASSERT(dev->flags & SH_MLO_FLAG_RPTR);
	return sh_dev_get_almac(dev);
}

static void
sh_utils_destruct(struct sh_utils *sh)
{
	/* decouple & free */
	ASSERT(sh && (sh == sh->qosmgmt->sh) && !sh->ref_cnt && !sh->enabled && !sh->inited);
	sh->qosmgmt->sh = NULL;
	SH_INFO("sh %p freed\n", sh);
	MFREE(sh);
}

static int
sh_utils_ref_inc(struct sh_utils *sh)
{
	ASSERT(sh->ref_cnt);
	sh->ref_cnt++;
	SH_TRACE("sh ref inc => %d\n", sh->ref_cnt);
	return sh->ref_cnt;
}

static int
sh_utils_ref_dec(struct sh_utils *sh)
{
	ASSERT(sh->ref_cnt);
	sh->ref_cnt--;
	SH_TRACE("sh ref dec => %d\n", sh->ref_cnt);
	if (sh->ref_cnt == 0) {
		sh_utils_destruct(sh);
		return 0;
	}

	return sh->ref_cnt;
}

static void
sh_utils_set_mlo_info(struct sh_utils *sh, wl_mlo_info_t *mlo_info_v1, sh_mlo_info_t *mlo_info)
{
	eacopy(&mlo_info_v1->self_mld_addr, &mlo_info->self_mld_addr);
	mlo_info->mlo_num_links = mlo_info_v1->num_links;

	SH_TRACE("mld_unit %u num_links %d, enab %x, up_bm %x, active %u, #scb %u, neg_mode %u\n",
		mlo_info_v1->mld_unit, mlo_info_v1->num_links, mlo_info_v1->enab,
		mlo_info_v1->mlo_active, mlo_info_v1->linkup_mlc_wlc_up_bm,
		mlo_info_v1->no_of_mlo_scb, mlo_info_v1->tid_map_neg_mode);

	for (int i = 0; i < MAX_MLO_LINKS; i++) {
		sh_mlo_link_info_t *lk = &mlo_info->mlo_link_info[i];
		wl_mlo_link_info_t *lk_v1 = &mlo_info_v1->mli[i];

		lk->wlc_unit = lk_v1->wlc_unit;
		lk->link_id = lk_v1->link_id;
		lk->chspec = lk_v1->chspec;

		SH_TRACE("\t%u: link_id %u, wlc %u, bsscfg %u, mode %u, chspec %x, chan_count %u "
			MACF "\n", i, lk_v1->link_id, lk_v1->wlc_unit, lk_v1->bsscfg_unit,
			lk_v1->mode, lk_v1->chspec, lk_v1->chan_count,
			ETHERP_TO_MACF(&lk_v1->link_addr));
	}
}

static uint32
sh_utils_get_now(struct sh_utils *sh)
{
	return 0;	/* return value unit in miliseconds */
}

static int
sh_utils_cancel_timer(struct sh_utils *sh, bcm_usched_timerscbfn cb)
{
	qosmgmt_t *qosmgmt;
	BCM_USCHED_STATUS status;

	ASSERT(sh && sh->qosmgmt && sh->ref_cnt);
	qosmgmt = sh->qosmgmt;

	status = bcm_usched_remove_timer(qosmgmt->usched_hdl, cb, (void *)sh);
	SH_TRACE("cancel timer %p err %s\n", (void *)cb, bcm_usched_strerror(status));
	if ((status != BCM_USCHEDE_OK) && (status != BCM_USCHEDE_NO_TIMERS)) {
		/* maybe timer cb is waiting for the mutex, let it finish */
		SH_ERROR("timer cancel for cb %p failed\n", (void *)cb);
		return BCME_ERROR;
	}

	if (cb == sh_utils_stats_timer_cb)
		sh->stats_timer_on = FALSE;
	else if (cb == sh_utils_cap_resp_timer_cb)
		sh->cap_resp_timer_on = FALSE;
	else if (cb == sh_utils_algo_timer_cb)
		sh->root.algo_timer_on = FALSE;
	else
		ASSERT(FALSE);

	if (status == BCM_USCHEDE_OK)
		sh_utils_ref_dec(sh);

	return BCME_OK;
}

static int
sh_utils_schedule_timer(struct sh_utils *sh, bcm_usched_timerscbfn cb, uint dur_ms, bool recur)
{
	qosmgmt_t *qosmgmt;
	BCM_USCHED_STATUS status;

	ASSERT(sh && sh->qosmgmt);
	qosmgmt = sh->qosmgmt;

	if ((cb == sh_utils_stats_timer_cb) && sh->stats_timer_on) {
		SH_ERROR("prev stats_timer is pending, skip\n");
		return BCME_ERROR;
	}
	if ((cb == sh_utils_algo_timer_cb) && sh->root.algo_timer_on) {
		SH_ERROR("prev algo_timer is pending, skip\n");
		return BCME_ERROR;
	}
	if ((cb == sh_utils_cap_resp_timer_cb) && sh->cap_resp_timer_on) {
		SH_ERROR("prev cap_resps_timer is pending, skip\n");
		return BCME_ERROR;
	}

	status = bcm_usched_add_timer(qosmgmt->usched_hdl, dur_ms * 1000, recur, cb, (void *)sh);
	SH_TRACE("sched timer %p, dur_ms %u, %s, %s\n", (void *)cb, dur_ms,
			recur ? "recur" : "one-shot", bcm_usched_strerror(status));

	if (status != BCM_USCHEDE_OK) {
		SH_ERROR("failed to schedule timer, cb=%p, dur %u\n", (void *)cb, dur_ms);
		return BCME_ERROR;
	}

	if (cb == sh_utils_stats_timer_cb)
		sh->stats_timer_on = TRUE;
	else if (cb == sh_utils_cap_resp_timer_cb)
		sh->cap_resp_timer_on = TRUE;
	else if (cb == sh_utils_algo_timer_cb)
		sh->root.algo_timer_on = TRUE;
	else
		ASSERT(FALSE);

	sh_utils_ref_inc(sh);
	return BCME_OK;
}

static int
sh_mlo_info_dump(sh_mlo_info_t *mi, char *resp_buf, uint resp_size)
{
	int resp_len = 0;

	for (int i = 0; i < mi->mlo_num_links; i++) {
		/* TBD: check size/type of chspec */
		char chanspec_string[SH_CHANSPEC_STR_MAX];
		sh_mlo_link_info_t *link = &mi->mlo_link_info[i];
		wf_chspec_ntoa(link->chspec, chanspec_string);
		SH_RESP("\t link %u, link_id %u, wlc_unit %u, chspec %s (0x04%x)\n",
				i, link->link_id, link->wlc_unit, chanspec_string,
				link->chspec);
	}

	return resp_len;
}

static int
sh_dev_dump(sh_dev_info_t *dev, char *resp_buf, uint resp_size)
{
	int resp_len = 0;

	SH_RESP("Dev %x, flags %x, almac " MACF ", mld " MACF ", num_link %u, if %s, delay %u\n",
			dev->sh_idx, dev->flags, DEV_ALMAC_MACF(dev), DEV_MLD_MACF(dev),
			dev->mlo_info.mlo_num_links, dev->mlo_bss ? dev->mlo_bss->ifname : "",
			dev->delay_2ma);
	if (dev->flags & SH_MLO_FLAG_RPTR)
		SH_RESP("\t beacon_pend %u, cap ver %u resp_pend %u\n",
				dev->beacon_pend, dev->cap_query_ver, dev->cap_resp_pend);

	SH_RESP("\t cons_c %u, stats_c %u, lkch_c %u ch_cnt %u, lkmp %x\n",
			dev->cons_cycle, dev->stats_cycle, dev->lkch_cycle,
			dev->lkch_cnt, dev->active_link_map);

	resp_len += sh_mlo_info_dump(&dev->mlo_info, resp_buf + resp_len, resp_size - resp_len);

	if (dev->flags & SH_MLO_FLAG_AGENT) {
		SH_RESP("\tAgent view BH mlo info:\n");
		resp_len += sh_mlo_info_dump(&dev->agent_mlo_info, resp_buf + resp_len,
				resp_size - resp_len);
	}

	return resp_len;
}

static int
sh_agent_dump(sh_agent_info_t *agent, char *resp_buf, uint resp_size)
{
	int resp_len = 0;

	SH_RESP("Agent: root almac " MACF "\n", AGENT_ROOT_ALMAC_MACF(agent));
	if (agent->beacon_ttl == 0) {
		SH_RESP("\tNo valid beacon\n");
	} else {
		sh_beacon_t *beacon = &agent->beacon;
		SH_RESP("\tBeacon sh_idx %x, cycle_ms %u cnt %d, root_time=%u, delay %u\n",
			beacon->sh_idx, beacon->cycle_ms, beacon->cycle_cnt, beacon->root_time,
			beacon->delay_2ma);
		SH_RESP("\t Local recv_time %u, offset %d, beacon_intv %u\n",
			agent->beacon_time, agent->time_offset, agent->beacon_intv);
	}

	SH_RESP("cap ver %u, timer %s, resp_pend %u\n", agent->cap_query_ver,
			agent->sh->cap_resp_timer_on ? "on" : "off", agent->cap_resp_pend);

	SH_RESP("Local dev:\n");
	resp_len += sh_dev_dump(&agent->dev, resp_buf + resp_len, resp_size - resp_len);

	return resp_len;
}

static int
sh_root_dump(sh_root_info_t *root, char *resp_buf, uint resp_size)
{
	sh_dev_info_t *dev;
	int resp_len = 0;

	SH_RESP("Root: almac " MACF ", cycle time %u cnt %u, algo timer %s cnt %u, "
			"cap timer %s\n", ROOT_ALMAC_MACF(root), root->cycle_time,
			root->cycle_cnt, root->algo_timer_on ? "on" : "off", root->algo_cnt,
			root->sh->cap_resp_timer_on ? "on" : "off");
	resp_len += sh_dev_dump(&root->local_dev, resp_buf + resp_len, resp_size - resp_len);

	SH_RESP("SH managed %u mlo devs: \n\n", root->num_devs);

	for (dev = root->devs; dev; dev = dev->next)
		resp_len += sh_dev_dump(dev, resp_buf + resp_len, resp_size - resp_len);

	SH_RESP("\n");

	resp_len += sh_algo_dump(resp_buf + resp_len, resp_size - resp_len);

	SH_PRINT("\n");

	/* any way to dump bitvec? */

	return resp_len;
}

static int
sh_utils_get_dev_sta_stats(struct sh_utils *sh, sh_dev_info_t *dev, sh_stats_t *sh_stats)
{
	/* TBD: extend it to support agents */
	ASSERT(sh->is_root);
	ASSERT(dev->flags & SH_MLO_FLAG_NBR);	/* only locally associated */

	/* TBD: consolidate all iovar handling in utils.c */
	return sh_get_mlo_sta_stats(dev->sh_idx, sh_stats);
}

static int
sh_utils_get_chanim_stats(struct sh_utils *sh, sh_stats_t *sh_stats)
{
	/* chanim iovar related variables */
	char ioctl_buf[WLC_IOCTL_MEDLEN];
	char chanspec_string[SH_CHANSPEC_STR_MAX];
	char ifname[IFNAMSIZ];
	wl_chanim_stats_t *chanim_list;
	chanim_stats_t *chanim_stats;

	/* sh objects */
	struct sh_stat_chanim *sh_chanim;
	sh_dev_info_t *local_dev = sh->local_dev;
	sh_mlo_info_t *mlo_info = &local_dev->mlo_info;
	sh_mlo_link_info_t *sh_link;
	int ret = BCME_OK, i;
	uint8 wlc_unit;

	/* partial init */
	bzero(sh_stats, sizeof(*sh_stats));
	sh_stats->type = SH_STAT_CHANIM;
	sh_stats->cnt = 0;

	SH_TRACE("Start collecting stats. mlo_num_links: %d\n", mlo_info->mlo_num_links);
	for (i = 0; i < mlo_info->mlo_num_links; i++) {
		bzero(ifname, sizeof(ifname));
		bzero(ioctl_buf, sizeof(ioctl_buf));

		strlcpy(ioctl_buf, "chanim_stats", sizeof(ioctl_buf));
		chanim_list = (wl_chanim_stats_t *)(ioctl_buf + strlen("chanim_stats") + 1);
		chanim_list->buflen = sizeof(ioctl_buf);
		chanim_list->count = 1;
		chanim_list->version = WL_CHANIM_STATS_VERSION;

		/* assume the local mlo link is always ordered from 0 to MAX */
		sh_link = &mlo_info->mlo_link_info[i];

		wlc_unit = sh_link->wlc_unit;
		snprintf(ifname, sizeof(ifname), "wl%d", wlc_unit);
		ret = wl_ioctl(ifname, WLC_GET_VAR, ioctl_buf, sizeof(ioctl_buf));
		if (ret != BCME_OK) {
			SH_ERROR("%s chanim_stats iovar error %d\n", ifname, ret);
			return ret;
		}

		chanim_list = (wl_chanim_stats_t *)ioctl_buf;
		chanim_stats = chanim_list->stats;
		ASSERT(sizeof(chanim_stats->chanspec) == sizeof(uint16));
		chanim_stats->chanspec = dtoh16(chanim_stats->chanspec);

		/* TBD: verify chanspec not changed ? */
		if (chanim_stats ->chanspec != sh_link->chspec) {
			SH_INFO("local chanspec	changed? %x => %x\n", sh_link->chspec,
					chanim_stats ->chanspec);

			/* TBD: how to handle this case? */
			sh_link->chspec = chanim_stats ->chanspec;
		}

		ASSERT(sh_stats->cnt == i);
		sh_chanim = &sh_stats->chanim[i];
		sh_chanim->mlo_unit = mlo_info->mlo_link_info[i].link_id;
		sh_chanim->txop = chanim_stats->ccastats[CCASTATS_TXOP];
		sh_chanim->obss = chanim_stats->ccastats[CCASTATS_OBSS];
		sh_chanim->tx = chanim_stats->ccastats[CCASTATS_TXDUR];
		sh_chanim->inbss = chanim_stats->ccastats[CCASTATS_INBSS];
		sh_chanim->nocat = chanim_stats->ccastats[CCASTATS_NOCTG];
		sh_chanim->nopkt = chanim_stats->ccastats[CCASTATS_NOPKT];
		sh_chanim->badtx = chanim_stats->ccastats[CCASTATS_BDTXDUR];

		wf_chspec_ntoa(chanim_stats->chanspec, chanspec_string);
		SH_TRACE("Link %u chanspec: %s (0x%x) mu %u txop %u inbss %u obss %u\n", i,
				chanspec_string, chanim_stats->chanspec, sh_chanim->mlo_unit,
				sh_chanim->txop, sh_chanim->tx + sh_chanim->inbss,
				sh_chanim->obss + sh_chanim->nocat + sh_chanim->nopkt);

		sh_stats->cnt++;
	}

	return ret;
}

static void
sh_utils_msi_trace(char *msg, wl_mlo_scb_info_t *msi)
{
	uint8 lk = (msi->scb_link_id < MAX_MLO_LINKS) ? msi->scb_link_id : 0;
	SH_TRACE("\t%s msi: ea " MACF " mld " MACF ", aid %u, amt_idx %u, lkid %u, lkmp %x,"
			"tdmp %x, mode %u, tidmap 0x%x[up]/0x%x[dn]\n", msg,
			ETHER_TO_MACF(msi->ea), ETHER_TO_MACF(msi->peer_mld_addr),
			msi->aid, msi->amt_idx, msi->scb_link_id, msi->active_link_map,
			msi->tid_map, msi->mode, msi->ttlm[lk][0], msi->ttlm[lk][1]);
}

static wl_mlo_info_t *
sh_utils_get_mlo_info_v1(struct sh_utils *sh, char *ifname, uint8 *resp_buf, uint resp_len)
{
	uint8 cmd_buf[WLC_IOCTL_SMLEN];
	uint8 *rem = cmd_buf;
	uint16 rem_len = sizeof(cmd_buf);
	wl_mlo_info_t *mlo_info_v1;
	int i, ret, nscb, exp_len = sizeof(*mlo_info_v1);

	ASSERT(sh && sh->enabled);

	bzero(cmd_buf, sizeof(cmd_buf));
	ret = bcm_pack_xtlv_entry(&rem, &rem_len, WL_MLO_CMD_INFO,
		BCM_XTLV_HDR_SIZE, NULL, BCM_XTLV_OPTION_ALIGN32);
	if (ret != BCME_OK)
		return NULL;

	bzero(resp_buf, resp_len);
	ret = wl_iovar_getbuf(ifname, "mlo", cmd_buf, WLC_IOCTL_SMLEN, resp_buf, resp_len);
	if (ret != BCME_OK) {
		SH_ERROR("%s mlo info err %d\n", ifname, ret);
		return NULL;
	}

	mlo_info_v1 = (wl_mlo_info_t *)resp_buf;
	if (mlo_info_v1->ver != WL_MLO_INFO_VER) {
		SH_ERROR("%s mlo_info_v1 expected ver: %u but received ver: %u\n",
				ifname, WL_MLO_INFO_VER, mlo_info_v1->ver);
		/* assert to catch attention of this ver change */
		ASSERT(FALSE);
		goto exit;
	}

	mlo_info_v1->len = dtoh16(mlo_info_v1->len);
	nscb = mlo_info_v1->no_of_mlo_scb;
	exp_len += nscb * sizeof(*mlo_info_v1->msi);
	if ((mlo_info_v1->len > resp_len) || (mlo_info_v1->len < exp_len)) {
		SH_ERROR("bad mlo_info_v1 len %d, exp %d, resp_len %u nscb %d\n",
				mlo_info_v1->len, exp_len, resp_len, nscb);
		ASSERT(FALSE);
		goto exit;
	}

	if (!mlo_info_v1->mlo_active || !mlo_info_v1->enab || (mlo_info_v1->num_links < 2)) {
		/* if mlo disabled or num of links less than 2 skip this iterface */
		SH_INFO("mlo info not enabled or invalid\n");
		goto exit;
	}

	if (mlo_info_v1->num_links > MAX_MLO_LINKS) {
		SH_ERROR("Unexpected link counts: %u. Max possible: %u\n",
				mlo_info_v1->num_links, MAX_MLO_LINKS);
		goto exit;
	}

	SH_TRACE("mlo_info_v1: %s, mld_unit%d:: nlink %u, nscb %u, mld " MACF "\n",
			ifname, mlo_info_v1->mld_unit, mlo_info_v1->num_links,
			mlo_info_v1->no_of_mlo_scb, ETHER_TO_MACF(mlo_info_v1->self_mld_addr));

	for (i = 0; i < mlo_info_v1->num_links; i++) {
		mlo_info_v1->mli[i].chspec = dtoh16(mlo_info_v1->mli[i].chspec);
	}

	return mlo_info_v1;

exit:
	SH_HEXDUMP("bad mlo_info_v1", resp_buf, exp_len);
	return NULL;
}

static wl_mlo_scb_info_t *
sh_mlo_get_scb_info(wl_mlo_info_t *mlo_info_v1, struct ether_addr *ea)
{
	for (int i = 0; i < mlo_info_v1->no_of_mlo_scb; i++) {
		wl_mlo_scb_info_t *msi = &mlo_info_v1->msi[i];
		if (!eacmp(ea, &msi->ea) || !eacmp(ea, &msi->peer_mld_addr))
			return msi;
	}
	return NULL;
}

static int
sh_utils_bss_get_mlo_scb_info(struct sh_utils *sh, sh_mlo_bss_t *mlo_bss,
		struct ether_addr *ea, wl_mlo_scb_info_t *msi)
{
	wl_mlo_info_t *mlo_info_v1;
	wl_mlo_scb_info_t *scb_info;
	uint8 resp_buf[WLC_IOCTL_MAXLEN];

	/* local dev mlo info must be initialized */
	mlo_info_v1 = sh_utils_get_mlo_info_v1(sh, mlo_bss->ifname, resp_buf, sizeof(resp_buf));
	if (!mlo_info_v1) {
		SH_ERROR("Failed to get %s (map) mlo info\n", mlo_bss->ifname);
		return BCME_ERROR;
	}

	scb_info = sh_mlo_get_scb_info(mlo_info_v1, ea);
	if (scb_info) {
		/* let the compiler to find the best way to copy */
		*msi = *scb_info;
		return BCME_OK;
	}
	return BCME_NOTFOUND;
}

#ifdef TBD
static bool
sh_root_is_almac_nbr(sh_root_info_t *root, struct ether_addr *almac)
{
	return qosmgmt_mesh_is_neighbor(almac);
}
#endif

static bool
sh_root_is_ea_bh_nbr_mld(sh_root_info_t *root, struct ether_addr *ea,
	wl_mlo_scb_info_t *scb_info)
{
	sh_mlo_bss_t *mlo_bss = root->local_dev.mlo_bss;

	if (mlo_bss->type != SH_MLO_BH_BSS)
		return FALSE;

	if (BCME_OK != sh_utils_bss_get_mlo_scb_info(root->sh, mlo_bss, ea, scb_info))
		return FALSE;

	/* only STR matters */
	return (scb_info->mode == MLO_STR) && !eacmp(ea, &scb_info->peer_mld_addr);
}

static bool
sh_root_is_agent_stats_valid(sh_root_info_t *root, sh_dev_info_t *dev)
{
	/* TBD: impl in phase 2 */
	ASSERT((dev->flags & SH_MLO_FLAG_SHRPTR) == SH_MLO_FLAG_SHRPTR);
	return FALSE;
}

static int
sh_root_get_agent_chanim_stats(sh_root_info_t *root, sh_dev_info_t *dev, sh_stats_t *sh_stats)
{
	/* TBD: impl in phase 2 */
	ASSERT((dev->flags & SH_MLO_FLAG_SHRPTR) == SH_MLO_FLAG_SHRPTR);
	return BCME_ERROR;
}

static bool
sh_root_is_cap_resp_pending(sh_root_info_t *root)
{
	sh_dev_info_t *dev;

	/* at least 1 dev is pending for cap_resp? */
	for (dev = root->devs; dev; dev = dev->next) {
		if (dev->flags & SH_MLO_FLAG_DEL)
			continue;

		if (dev->cap_resp_pend) {
			/* must be rptrs without cap handshake finished */
			ASSERT((dev->flags & (SH_MLO_FLAG_RPTR | SH_MLO_FLAG_AGENT))
					== SH_MLO_FLAG_RPTR);
			return TRUE;
		}
	}
	return FALSE;
}

static int
sh_agent_schedule_stats_timer(sh_agent_info_t *agent)
{
	int delay_ms;
	delay_ms = agent->beacon.cycle_ms + agent->time_offset;
	if (delay_ms < 0) {
		SH_INFO("Negative delay %d, cycle_ms %u, timer_offset %d\n", delay_ms,
				agent->beacon.cycle_ms, agent->time_offset);
		agent->time_offset = -1 * agent->beacon.cycle_ms;
		delay_ms = 0;
	}

	return sh_utils_schedule_timer(agent->sh, sh_utils_stats_timer_cb, delay_ms, FALSE);
}

static void
sh_utils_cancel_cap_resp_timer(struct sh_utils *sh)
{

	if (!sh->cap_resp_timer_on)
		return;

	SH_TRACE("cancel cap_resp timer\n");
	sh_utils_cancel_timer(sh, sh_utils_cap_resp_timer_cb);
}

static void
sh_agent_schedule_cap_resp_timer(sh_agent_info_t *agent)
{
	/* double check it is necessary */
	if (!agent->cap_resp_pend || agent->sh->cap_resp_timer_on) {
		SH_TRACE("skip cap_resp timer, cap_resp_pend %d, cap_resp_timer_on %d\n",
				agent->cap_resp_pend ? 1 : 0,
				agent->sh->cap_resp_timer_on ? 1 : 0);
		return;
	}

	/* start a one-shot timer to re-evaluate later */
	if (BCME_OK == sh_utils_schedule_timer(agent->sh, sh_utils_cap_resp_timer_cb,
			SH_CAP_RESP_TM, FALSE)) {
		SH_TRACE("started cap_resp timer\n");
		return;
	}

	SH_ERROR("failed to start cap_resp_timer\n");
	/* root is supposed to send multiple cap_query msgs */
}

static void
sh_agent_collect_stats(sh_agent_info_t *agent)
{
	struct sh_utils *sh = agent->sh;

	/* agent cycle is always one-shot */
	sh->stats_timer_on = FALSE;
	ASSERT(agent->beacon_ttl);
	if (--agent->beacon_ttl == 0) {
		/* not on-boarded, cleaup and stop */
		SH_INFO("Agent disconnected from root, stop\n");
		return;
	}

	/* TBD: collect 1 chanim stats, N sta stats, send up to root ap */
	SH_TRACE("all stats collected and sent\n");

	/* reschedule the cycle timer */
	(void)sh_agent_schedule_stats_timer(agent);
}

static void
sh_root_collect_stats(sh_root_info_t *root)
{
	sh_stats_t sh_stats;
	sh_dev_info_t *dev, *dev_next;

	/* TBD: invalidate all existing stats, and mark beginning */

	/* collect local AP chanim stats */
	if (sh_utils_get_chanim_stats(root->sh, &sh_stats) == BCME_OK)
		(void)sh_stats_upd(SH_IDX_ROOTAP, &sh_stats);

	/* collect sta info stats of all nbr mlo devices, including nbr agents */
	SH_TRACE("root check nbr sta_info stats\n");
	for (dev = root->devs; dev; dev = dev_next) {
		dev_next = dev->next;

		if (dev->flags & SH_MLO_FLAG_DEL)
			continue;

		/* skip mlo devs not directly associated to root */
		if (!(dev->flags & SH_MLO_FLAG_NBR)) {
			SH_TRACE("dev %x mld=" MACF ", almac=" MACF ", not nbr, flags %x,"
				" skip\n", dev->sh_idx, DEV_MLD_MACF(dev),
				DEV_ALMAC_MACF(dev), dev->flags);
			continue;
		}

		/* collect sta info stats through local iovar */
		if (BCME_OK == sh_utils_get_dev_sta_stats(root->sh, dev, &sh_stats)) {
			dev->stats_cycle = root->cycle_cnt;
			(void)sh_root_upd_stats_to_algo(root, dev, &sh_stats);
			continue;
		}
	}

	/* TBD: check if non-nbr mlo repeater agents have reported stats */
	SH_TRACE("root check agent (chanim & remote sta) stats\n");
	for (dev = root->devs; dev; dev = dev_next) {
		dev_next = dev->next;

		if (dev->flags & SH_MLO_FLAG_DEL)
			continue;

		/* skip remote mlo repeaters if not responded to the query yet */
		if (!(dev->flags & SH_MLO_FLAG_AGENT)) {
			SH_TRACE("dev %x mld=" MACF ", almac=" MACF ", not agent, flags %x,"
				" skip\n", dev->sh_idx, DEV_MLD_MACF(dev),
				DEV_ALMAC_MACF(dev), dev->flags);
			continue;
		}

		/* The agents has both chanim and sta stats to report */
		if (sh_root_is_agent_stats_valid(root, dev)) {
			/* TBD: single stats_cycle is not enough to differentiate local stats
			 * and remote states update
			 */
			dev->stats_cycle = root->cycle_cnt;
			if (BCME_OK == sh_root_get_agent_chanim_stats(root, dev, &sh_stats))
				(void)sh_root_upd_stats_to_algo(root, dev, &sh_stats);

			/* TBD: phase 2 add more stats */
			/* loop through all sta stats, call stats upd */
			continue;
		}
	}

	SH_TRACE("done with stats collection\n");
	/* TBD: mark all local stats ready */
}

static void
sh_root_schedule_cap_resp_timer(sh_root_info_t *root)
{
	if (root->sh->cap_resp_timer_on)
		return;

	if (!sh_root_is_cap_resp_pending(root))
		return;

	/* start a recurring timer to re-evaluate later */
	if (BCME_OK == sh_utils_schedule_timer(root->sh, sh_utils_cap_resp_timer_cb,
			SH_CAP_RESP_TM, TRUE)) {
		SH_TRACE("started cap_resp timer\n");
		return;
	}

	SH_ERROR("failed to start cap_resp_timer\n");
	/* root has a stats timer to fallback on */
}

/*
 * cap handshake protocol:
 *
 * root behavior:
 * 1. sends cap_query, then set cap_resp_pend to N. Every cap resp timer, it is decremented by 1.
 * 2. if cap_resp_pend > 0 and the rptr has not been upgraded to a smarthaul agent, try again
 * 3. reception of a valid cap_resp clears cap_resp_pend and upgrades the rptr to smarthaul agent.
 * 4. when cap_resp_pend becomes 0 and still no upgrade yet, reduce the ver and try again
 * 5. if the last ver == 1, remove this dev out of devs list.
 *
 * agent behavior:
 * 1. upoin reception of cap_query, check if a valid cap_resp can be build (all info ready), if yes,
 *    send cap_resp and clears cap_resp_pend, otherwise set to cap_resp_pend = 1
 * 2. if cannot send cap_resp yet due to missing info, copy cap_query info ( ver, root_almac, etc.),
 *    leave cap_resp_pend to 1.
 *    when the missing info becomes available, send cap_resp and clear cap_resp_pend
 */

static int
sh_agent_recv_cap_query(sh_agent_info_t *agent, char *data, int len)
{
	sh_cap_query_t *cap_query = (sh_cap_query_t *)data;
	struct ether_addr *msg_root_almac;
	struct ether_addr *root_almac = sh_agent_get_root_almac(agent);
	int ver = -1;

	/* sanity check the query msg */
	switch (len) {
	case sizeof(cap_query->v1):
		ver = 1;
		break;

	case sizeof(cap_query->v2):
		ver = 2;
		break;

	default:
		break;
	}

	/* in case future versions just extend the protocol */
	if ((ver == -1) && (len > sizeof(cap_query->v2)))
		ver = 2;

	/* still invalid? */
	if (ver == -1) {
		SH_ERROR("agent recv cap_query with unexpected len=%d\n", len);
		return BCME_ERROR;
	}

	/* all version use the same byte as ver */
	if (cap_query->v1.ver < ver) {
		SH_ERROR("unexpected cap_query ver %d, expect >= %d\n", cap_query->v1.ver, ver);
		return BCME_ERROR;
	}

	msg_root_almac = (ver == 2) ? &cap_query->v2.root_almac : &cap_query->v1.root_almac;
	if (ETHER_ISNULLADDR(msg_root_almac)) {
		SH_ERROR("null root_almac in cap_query\n");
		return BCME_ERROR;
	}

	if (ver == 2) {
		struct ether_addr *msg_almac = &cap_query->v2.rptr_almac;
		struct ether_addr *almac = sh_agent_get_agent_almac(agent);

		if (ETHER_ISNULLADDR(msg_almac)) {
			SH_ERROR("null rptr almac in cap_query v2\n");
			return BCME_ERROR;
		} else if (!ETHER_ISNULLADDR(almac) && eacmp(almac, msg_almac)) {
			SH_ERROR("agent almac " MACF " overwritten by " MACF " in cap_query v2\n",
					ETHER_TO_MACF(*almac), ETHER_TO_MACF(*msg_almac));
			return BCME_ERROR;
		}
		SH_TRACE("cap_query v2 set new almac from " MACF " to " MACF "\n",
				ETHER_TO_MACF(*almac), ETHER_TO_MACF(*msg_almac));
		eacopy(msg_almac, almac);
	}

	if (!ETHER_ISNULLADDR(root_almac) && eacmp(root_almac, msg_root_almac)) {
		SH_ERROR("reject cap_query: root_almac mismatch " MACF " vs " MACF "\n",
				ETHER_TO_MACF(*root_almac), ETHER_TO_MACF(*msg_root_almac));
		return BCME_ERROR;
	}

	/* update to the latest cap handshake info, and set cap_resp pending */
	eacopy(msg_root_almac, root_almac);
	agent->cap_query_ver = ver;
	agent->cap_resp_pend = 1;
	return BCME_OK;
}

static int
sh_root_send_cap_query(sh_root_info_t *root, sh_dev_info_t *dev, bool is_timer)
{
	struct sh_utils *sh = root->sh;
	struct ether_addr *root_almac = sh_root_get_root_almac(root);
	struct ether_addr *rptr_almac = sh_root_get_rptr_almac(root, dev);
	sh_cap_query_t cap_query;
	int ret, query_len = 0;

	ASSERT((dev->flags & (SH_MLO_FLAG_RPTR | SH_MLO_FLAG_AGENT)) == SH_MLO_FLAG_RPTR);
	ASSERT(!ETHER_ISNULLADDR(rptr_almac));
	ASSERT(dev->cap_resp_pend && dev->cap_query_ver);

	/* always schedule the guarding timer which will do nothing if no cap_resp pending */
	if (!sh->cap_resp_timer_on)
		sh_root_schedule_cap_resp_timer(root);

	/* skip if mesh root agent is not initialized properly yet */
	if (ETHER_ISNULLADDR(root_almac)) {
		if (sh_utils_get_self_almac(sh, root_almac) != BCME_OK) {
			SH_ERROR("no root almac to send query\n");
			ret = BCME_NOTREADY;
			goto exit;
		}
	}

	/* build a new cap_query message based on the current ver */
	bzero(&cap_query, sizeof(cap_query));
	switch (dev->cap_query_ver) {
	case 1:
		cap_query.v1.ver = 1;
		eacopy(root_almac, &cap_query.v1.root_almac);
		query_len = sizeof(cap_query.v1);
		break;

	case 2:
		cap_query.v2.ver = 2;
		eacopy(root_almac, &cap_query.v2.root_almac);
		eacopy(rptr_almac, &cap_query.v2.rptr_almac);
		query_len = sizeof(cap_query.v2);
		break;

	default:
		ASSERT(FALSE);
		return BCME_ERROR;
	}

	/* send the cap_query msg out */
	SH_TRACE("cap_query v%d rptr " MACF ". root " MACF ", ix %x flags %x pend %d len %d\n",
			dev->cap_query_ver, ETHER_TO_MACF(*rptr_almac), ETHER_TO_MACF(*root_almac),
			dev->sh_idx, dev->flags, dev->cap_resp_pend, query_len);

	ret = qosmgmt_mesh_send_hldata(sh->qosmgmt, QM_CMD_SMART_HAUL_CAP_QUERY, rptr_almac,
			(char *)&cap_query, query_len);
	if (ret)
		SH_ERROR("failed to send cap_query to " MACF ", err %d\n",
				ETHER_TO_MACF(*rptr_almac), ret);

	/* do not age-out this dev while querying it */
	dev->stats_cycle = root->cycle_cnt;

exit:
	if (is_timer)
		dev->cap_resp_pend--;

	/* no need to continue with it if the repeater does not support smart haul */
	if (!dev->cap_resp_pend && (dev->cap_query_ver == 1)) {
		SH_INFO("Dev %x " MACF " cap_resp_pend 0, flags %x remove\n",
				dev->sh_idx, DEV_ALMAC_MACF(dev),
				dev->flags);

		/* TBD: keep it but use data model to find out its MLD */

		/* 24.1 just delete it */
		sh_root_mark_del_dev(root, dev);
		return BCME_OK;
	}

	/* downgrade the cap_query version if no cap_resp after N tries */
	if (!dev->cap_resp_pend && (dev->cap_query_ver > 1)) {
		dev->cap_query_ver--;
		dev->cap_resp_pend = SH_ROOT_CAP_RESP_PEND_MAX;
		SH_TRACE("Downgrade cap ver to %u for dev %x " MACF "\n", dev->cap_query_ver,
				dev->sh_idx, DEV_ALMAC_MACF(dev));
	}

	return ret;
}

static int
sh_root_upgrade_rptr_to_agent(sh_root_info_t *root, sh_dev_info_t *dev, sh_mlo_info_t *mlo)
{
	sh_dev_info_t *dev2;
	wl_mlo_scb_info_t scb_info;

	/* dev must be waiting for cap resp */
	if ((dev->flags & (SH_MLO_FLAG_RPTR | SH_MLO_FLAG_AGENT)) != SH_MLO_FLAG_RPTR) {
		SH_ERROR("rptr %x almac " MACF " not waiting for cap_resp, flags %x\n",
				dev->sh_idx, DEV_ALMAC_MACF(dev), dev->flags);
		return BCME_ERROR;
	}

	/* upgrade the rptr */
	dev->flags |= SH_MLO_FLAG_STA | SH_MLO_FLAG_AGENT;
	if (sh_root_is_ea_bh_nbr_mld(root, &mlo->self_mld_addr, &scb_info)) {
		dev->flags |= SH_MLO_FLAG_NBR;
		ASSERT(!dev->mlo_bss && root->local_dev.mlo_bss &&
				(root->local_dev.mlo_bss->type == SH_MLO_BH_BSS));
		dev->mlo_bss = root->local_dev.mlo_bss;
		if (dev->mlo_bss && (dev->mlo_bss->tidmap_enab == SH_TIDMAP_ENAB_PARTIAL)) {
			dev->flags |= SH_MLO_FLAG_PT2L;
		}
		dev2 = sh_root_find_dev_by_mld(root, &mlo->self_mld_addr);
		if (dev2) {
			ASSERT(dev2 != dev);
			ASSERT(dev2->flags & SH_MLO_FLAG_NBR);
			ASSERT(dev2->flags & SH_MLO_FLAG_STA);
			ASSERT(!(dev2->flags & SH_MLO_FLAG_RPTR));

			/* both dev and dev2 actually point to the same physical dev, merge the 2:
			 * although dev2 has been notified to the algo, the mlo info is from the
			 * root ap's view. updating mlo_info to the rptr's view might cause
			 * unnecessary issues. So remove dev2
			 */
			/* delete the new agent dev which is redundanct to the nbr sta dev */
			SH_INFO("merge the nbr sta dev %x into the rptr dev %x\n",
					dev2->sh_idx, dev->sh_idx);
			dev->mlo_info = dev2->mlo_info;
			sh_root_mark_del_dev(root, dev2);

			/* move on */
		}
	}

	/* copy the mlo info */
	dev->agent_mlo_info = *mlo;
	eacopy(&mlo->self_mld_addr, sh_dev_get_mld(dev));

	SH_TRACE("add agent %x %s almac=" MACF ", mld=" MACF ", flags %x to algo\n",
			dev->sh_idx, (dev->flags & SH_MLO_FLAG_NBR) ? "nbr" : "remote",
			DEV_ALMAC_MACF(dev), DEV_MLD_MACF(dev),
			dev->flags);

	/* notify algo */
	if (dev->flags & SH_MLO_FLAG_NBR)
		sh_root_upd_dev_to_algo(root, dev);

	/* clear the cap_resp_pending state */
	dev->cap_resp_pend = 0;
	dev->stats_cycle = root->cycle_cnt;
	dev->lkch_cycle = root->cycle_cnt;
	dev->lkch_cnt++;
	return BCME_OK;
}

static int
sh_root_recv_cap_resp_v1(sh_root_info_t *root, sh_cap_resp_v1_t *resp)
{
	sh_mlo_info_t mlo;
	sh_dev_info_t *dev;
	int i;

	/* agent almac should not be null */
	if (ETHER_ISNULLADDR(&resp->almac)) {
		SH_ERROR("cap_resp v1 null almac\n");
		return BCME_ERROR;
	}

	dev = sh_root_find_dev_by_almac(root, &resp->almac);
	if (!dev || eacmp(sh_root_get_root_almac(root), &resp->root_almac)) {
		SH_ERROR("cap_resp v1 bad almac " MACF " or root almac " MACF ", exp "
				MACF ", dev %p\n",
				ETHER_TO_MACF(resp->almac),
				ETHER_TO_MACF(resp->root_almac),
				ETHER_TO_MACF(*(sh_root_get_root_almac(root))),
				dev);
		return BCME_ERROR;
	}

	if (resp->mlo_num_links > MAX_MLO_LINKS) {
		SH_ERROR("mlo %u nlink out of range\n", resp->mlo_num_links);
		return BCME_ERROR;
	}

	/* link info could be different, use the agent's own view */
	eacopy(&resp->self_mld_addr, &mlo.self_mld_addr);
	mlo.mlo_num_links = resp->mlo_num_links;
	bcopy(&resp->mlo_link_info, &mlo.mlo_link_info, sizeof(mlo.mlo_link_info));

	SH_TRACE("recv cap_resp v1 from agent %x, almac " MACF ", root_almac " MACF ", nlink %u\n",
			dev->sh_idx, ETHER_TO_MACF(resp->almac), ETHER_TO_MACF(resp->root_almac),
			mlo.mlo_num_links);

	for (i = 0; i < mlo.mlo_num_links; i++) {
		sh_mlo_link_info_t *link = &mlo.mlo_link_info[i];

		/* one more sanity check. TBD: how to verify chspec? */
		if ((link->wlc_unit >= MAX_MLO_LINKS) || (link->link_id >= MAX_MLO_LINKS)) {
			SH_ERROR("\tlink %d bad info, wlc %u, link_id %u, chspec %x\n",
					i, link->wlc_unit, link->link_id, link->chspec);
			return BCME_ERROR;
		}

		SH_TRACE("\tlink %d link_id %u, wlc %d, chspec %x\n",
				i, link->link_id, link->wlc_unit, link->chspec);
	}

	sh_root_upgrade_rptr_to_agent(root, dev, &mlo);
	return BCME_OK;
}

static int
sh_root_recv_cap_resp_v2(sh_root_info_t *root, sh_cap_resp_v2_t *resp)
{
	sh_mlo_info_t mlo;
	sh_dev_info_t *dev;
	int i;

	/* agent almac should not be null */
	if (ETHER_ISNULLADDR(&resp->self_almac)) {
		SH_ERROR("cap_resp v2 null self_almac\n");
		return BCME_ERROR;
	}

	dev = sh_root_find_dev_by_almac(root, &resp->self_almac);
	if (!dev || eacmp(sh_root_get_root_almac(root), &resp->root_almac)) {
		SH_ERROR("cap_resp v2 bad " MACF " and root " MACF "\n",
				ETHER_TO_MACF(resp->self_almac),
				ETHER_TO_MACF(resp->root_almac));
		return BCME_ERROR;
	}

	if (resp->nlink > MAX_MLO_LINKS) {
		SH_ERROR("mlo %u nlink out of range\n", resp->nlink);
		return BCME_ERROR;
	}

	if (ETHER_ISNULLADDR(&resp->self_mld)) {
		SH_ERROR("cap_resp v2 does not carry mld\n");
		return BCME_ERROR;
	}

	SH_TRACE("recv cap_resp v2 from agent %x, almac " MACF ", root_almac " MACF ", mld "
			MACF ", nlink %u\n", dev->sh_idx, ETHER_TO_MACF(resp->self_almac),
			ETHER_TO_MACF(resp->root_almac), ETHER_TO_MACF(resp->self_mld),
			resp->nlink);

	eacopy(&resp->self_mld, &mlo.self_mld_addr);
	mlo.mlo_num_links = resp->nlink;

	for (i = 0; i < resp->nlink; i++) {
		sh_mlo_link_info_t *link = &mlo.mlo_link_info[i];
		chanspec_t chspec = resp->chspec[i];

		link->wlc_unit = resp->wlc_unit[i];
		link->link_id = resp->link_id[i];
		link->chspec = ntoh16(chspec); /* must convert to host order */

		/* one more sanity check. TBD: how to verify chspec? */
		if ((link->wlc_unit >= MAX_MLO_LINKS) || (link->link_id >= MAX_MLO_LINKS)) {
			SH_ERROR("\tlink %d bad info, wlc %u, link_id %u, chspec %x -> %x\n",
					i, link->wlc_unit, link->link_id, chspec, link->chspec);
			return BCME_ERROR;
		}

		SH_TRACE("\tlink %d link_id %u, wlc %d, chspec %x ntoh16 -> %x\n",
				i, link->link_id, link->wlc_unit, chspec, link->chspec);
	}

	sh_root_upgrade_rptr_to_agent(root, dev, &mlo);
	return BCME_OK;
}

static int
sh_root_recv_cap_resp(sh_root_info_t *root, char *data, int len)
{
	sh_cap_resp_t *cap_resp;
	int min_len = MIN(sizeof(cap_resp->v1), sizeof(cap_resp->v2));
	int ret = BCME_OK;

	/* sanity check cap resp msg */
	cap_resp = (sh_cap_resp_t *)data;
	if (len < min_len) {
		/* root decides the max ver it sends out, so no need to handle later vers */
		SH_ERROR("bad cap_resp len %d\n", len);
		return BCME_ERROR;
	}

	if (cap_resp->v1.ver == 1) {
		if (len < sizeof(cap_resp->v1)) {
			SH_ERROR("cap_resp v1 bad len %d, exp %u\n", len,
					(uint)sizeof(cap_resp->v1));
			return BCME_ERROR;
		}

		ret = sh_root_recv_cap_resp_v1(root, &cap_resp->v1);

	} else {
		/* so far only 2 versions, change if new version support is added */
		if (len != sizeof(cap_resp->v2)) {
			SH_ERROR("cap_resp v2 bad len %d, exp %u\n", len,
					(uint)sizeof(cap_resp->v2));
			return BCME_ERROR;
		}

		if (cap_resp->v2.ver != 2) {
			SH_ERROR("cap_resp exp ver 2 but recved %u\n", cap_resp->v2.ver);
			return BCME_ERROR;
		}

		ret = sh_root_recv_cap_resp_v2(root, &cap_resp->v2);
	}

	if (ret != BCME_OK) {
		SH_ERROR("recv_cap_resp_v%d err %d\n", len == sizeof(sh_cap_resp_v2_t)
				? 2 : 1, ret);
		return BCME_ERROR;
	}

	return BCME_OK;
}

static void
sh_agent_build_v1_cap_resp(sh_agent_info_t *agent, sh_cap_resp_t *cap_resp, int *resp_len)
{
	sh_dev_info_t *dev = &agent->dev;
	sh_cap_resp_v1_t *resp = &cap_resp->v1;
	int i;

	/* build cap_resp message */
	ASSERT(agent->cap_query_ver == 1);
	resp->ver = agent->cap_query_ver;
	eacopy(sh_agent_get_agent_almac(agent), &resp->almac);
	eacopy(sh_agent_get_root_almac(agent), &resp->root_almac);
	eacopy(&dev->mlo_info.self_mld_addr, &resp->self_mld_addr);
	resp->mlo_num_links = dev->mlo_info.mlo_num_links;
	bcopy(&dev->mlo_info.mlo_link_info, &resp->mlo_link_info,
		sizeof(resp->mlo_link_info));

	SH_TRACE("cap_resp v1, almac " MACF ", root_almac " MACF ", nlink %u\n",
			ETHER_TO_MACF(resp->almac), ETHER_TO_MACF(resp->root_almac),
			dev->mlo_info.mlo_num_links);

	/* make sure endianess is all correct */
	for (i = 0; i < dev->mlo_info.mlo_num_links; i++) {
		sh_mlo_link_info_t *link = &resp->mlo_link_info[i];
		SH_TRACE("\tlink %d link_id %d wlc%d chspec %x\n", i, link->link_id,
				link->wlc_unit, link->chspec);
	}

	*resp_len = sizeof(*resp);
}

static void
sh_agent_build_v2_cap_resp(sh_agent_info_t *agent, sh_cap_resp_t *cap_resp, int *resp_len)
{
	sh_dev_info_t *dev = &agent->dev;
	sh_cap_resp_v2_t *resp = &cap_resp->v2;
	int i;

	/* build cap_resp message */
	ASSERT(agent->cap_query_ver == 2);
	resp->ver = agent->cap_query_ver;
	eacopy(sh_agent_get_agent_almac(agent), &resp->self_almac);
	eacopy(sh_agent_get_root_almac(agent), &resp->root_almac);
	eacopy(sh_agent_get_agent_mld(agent), &resp->self_mld);
	resp->nlink = dev->mlo_info.mlo_num_links;

	SH_TRACE("cap_resp v2, almac " MACF ", root_almac " MACF ", mld " MACF ", nlink %u\n",
			ETHER_TO_MACF(resp->self_almac), ETHER_TO_MACF(resp->root_almac),
			ETHER_TO_MACF(resp->self_mld), resp->nlink);

	/* make sure endianess is all correct */
	for (i = 0; i < dev->mlo_info.mlo_num_links; i++) {
		sh_mlo_link_info_t *link = &dev->mlo_info.mlo_link_info[i];
		uint32 chspec = link->chspec;

		resp->wlc_unit[i] = link->wlc_unit;
		resp->link_id[i] = link->link_id;

		/* convert to net order */
		resp->chspec[i] = hton16(chspec);

		SH_TRACE("\tlink %d link_id %d wlc%d chspec %x hton16 -> %x\n",
				i, link->link_id, link->wlc_unit, chspec, resp->chspec[i]);
	}

	*resp_len = sizeof(*resp);
}

static int
sh_agent_send_cap_resp(sh_agent_info_t *agent)
{
	sh_cap_resp_t cap_resp;
	struct ether_addr *root_almac = sh_agent_get_root_almac(agent);
	struct ether_addr *agent_almac = sh_agent_get_agent_almac(agent);
	struct ether_addr *agent_mld = sh_agent_get_agent_mld(agent);
	int ret, resp_len;

	ASSERT(agent->cap_resp_pend);

	/* all resp fields ready? */
	if (ETHER_ISNULLADDR(root_almac) || ETHER_ISNULLADDR(agent_almac) ||
			ETHER_ISNULLADDR(agent_mld)) {
		SH_TRACE("agent cap resp not ready, r_almac " MACF ", a_almac " MACF ", mld "
				MACF "\n", ETHER_TO_MACF(*root_almac),
				ETHER_TO_MACF(*agent_almac), ETHER_TO_MACF(*agent_mld));
		ret = BCME_NOTREADY;
		goto exit;
	}

	switch (agent->cap_query_ver) {
	case 1:
		sh_agent_build_v1_cap_resp(agent, &cap_resp, &resp_len);
		break;

	case 2:
		sh_agent_build_v2_cap_resp(agent, &cap_resp, &resp_len);
		break;

	default:
		ASSERT(FALSE);
		return BCME_UNSUPPORTED;
	}

	/* WAR: make sure the agent side mesh states to fully settle bf sending resp */
	usleep(500 * 1000);

	/* send the HLD message */
	SH_TRACE("cap_resp v%d agent " MACF " to root " MACF " flags %x pend %u, len %u\n",
			agent->cap_query_ver, AGENT_ALMAC_MACF(agent),
			AGENT_ROOT_ALMAC_MACF(agent), agent->dev.flags, agent->cap_resp_pend,
			resp_len);
	ret = qosmgmt_mesh_send_hldata(agent->sh->qosmgmt, QM_CMD_SMART_HAUL_CAP_RESP,
			root_almac, (char *)&cap_resp, resp_len);
	if (ret != BCME_OK) {
		SH_ERROR("failed to send cap_resp to " MACF ", err %d\n",
				ETHER_TO_MACF(*root_almac), ret);
		goto exit;
	}

	/* clear the pending flag if sent out successfully */
	agent->cap_resp_pend = 0;
	agent->dev.flags |= SH_MLO_FLAG_AGENT;
	return BCME_OK;

exit:
	sh_agent_schedule_cap_resp_timer(agent);
	return ret;
}

static bool
sh_root_is_nbr_mlo_info_changed(sh_root_info_t *root, sh_dev_info_t *dev, wl_mlo_scb_info_t *msi)
{
	sh_mlo_info_t *mi = &dev->mlo_info;

	ASSERT(dev->flags & SH_MLO_FLAG_NBR);
	if (eacmp(&mi->self_mld_addr, &msi->peer_mld_addr) || (msi->mode != MLO_STR)) {
		SH_TRACE("dev %x flags %x mode %u or addr change " MACF "\n", dev->sh_idx,
				dev->flags, msi->mode, ETHER_TO_MACF(msi->peer_mld_addr));
		return TRUE;
	}

	if (msi->active_link_map != dev->active_link_map) {
		SH_TRACE("dev %x flags %x active_linkmap changed, %x to %x\n", dev->sh_idx,
				dev->flags, dev->active_link_map, msi->active_link_map);
		return TRUE;
	}

	return FALSE;
}

static void
sh_root_upd_nbr_mlo_info(sh_root_info_t *root, sh_dev_info_t *dev, wl_mlo_scb_info_t *msi)
{
	sh_mlo_info_t *mi = &dev->mlo_info;
	sh_mlo_link_info_t *link_r, *link_d;
	int i, cnt = 0;

	ASSERT(dev->flags & SH_MLO_FLAG_NBR);
	/* build mlo_info from the scb_info */
	mi = &dev->mlo_info;

	/* the nbr dev's mlo_info shared most of the settings, except the
	 * linkset may be a subset
	 */
	for (i = 0; i < MAX_MLO_LINKS; i++) {
		link_r = &root->local_dev.mlo_info.mlo_link_info[i];
		link_d = &mi->mlo_link_info[cnt];

		SH_TRACE("msi link %d: link_id %u, wlc %u, chspec %x\n",
			i, link_r->link_id, link_r->wlc_unit, link_r->chspec);
		if (link_r->chspec && (msi->active_link_map & (1 << link_r->link_id))) {
			*link_d = *link_r;
			cnt++;
		}
	}

	if (cnt != mi->mlo_num_links)
		SH_INFO("dev %x flags %x link cnt changed from %u to %u\n", dev->sh_idx,
				dev->flags, mi->mlo_num_links, cnt);

	mi->mlo_num_links = cnt;
	if (cnt < 2) {
		SH_ERROR("dev %x flags %x mld " MACF " link cnt %d too small, lkmp %x\n",
				dev->sh_idx, dev->flags, ETHER_TO_MACF(msi->peer_mld_addr),
				cnt, msi->active_link_map);
		SH_HEXDUMP("msi", msi, sizeof(*msi));
	}

	/* dump the msi */
	SH_INFO("new msi mode %u, tidmap %x, act_lkmp %x, ass_lkid %u, mld " MACF ", ea " MACF "\n",
			msi->mode, msi->tid_map, msi->active_link_map, msi->scb_link_id,
			ETHER_TO_MACF(msi->peer_mld_addr), ETHER_TO_MACF(msi->ea));

	/* save for later debug */
	dev->active_link_map = msi->active_link_map;
	dev->lkch_cycle = root->cycle_cnt;
	dev->lkch_cnt++;
	SH_INFO("dev %x flags %x mld " MACF " new link cnt %u lkmp %x\n", dev->sh_idx, dev->flags,
			DEV_MLD_MACF(dev), mi->mlo_num_links, dev->active_link_map);
}

static sh_mlo_bss_type_t
sh_utils_get_bss_map(struct sh_utils *sh, char *ifname, bool *p_dwds)
{
	int if_map, if_dwds;

	/* get the bss type, sta, AP (BH, other)? */
	if (wl_iovar_getint(ifname, "map", &if_map)) {
		SH_ERROR("if %s failed to get map\n", ifname);
		return SH_MLO_BSS_INVALID;
	}

	/* get the bss type, sta, AP (BH, other)? */
	if (wl_iovar_getint(ifname, "dwds", &if_dwds)) {
		SH_ERROR("if %s failed to get dwds\n", ifname);
		if_dwds = 0;
		/* move on */
	}

	*p_dwds = if_dwds;

	switch (if_map) {
	case 0:
		return SH_MLO_AP_BSS;
	case 1:
		return SH_MLO_FH_BSS;
	case 2:
		return SH_MLO_BH_BSS;
	case 4:
		return SH_MLO_BH_STA;
	default:
		return SH_MLO_BSS_OTH;
	}

	return SH_MLO_BSS_INVALID;
}

static void
_sh_utils_set_local_dev(struct sh_utils *sh, wl_mlo_info_t *mlo_info_v1, sh_mlo_bss_t *mlo_bss)
{
	sh_dev_info_t *dev = sh->local_dev;
	struct ether_addr *almac;

	sh_utils_set_mlo_info(sh, mlo_info_v1, &dev->mlo_info);
	dev->mlo_bss = mlo_bss;

	if (sh->is_root && sh->inited) {
		almac = sh_root_get_root_almac(&sh->root);
		sh_utils_get_self_almac(sh, almac);
		SH_INFO("new root almac is " MACF "\n", ETHER_TO_MACF(*almac));
	}
}

static void
sh_utils_set_local_dev(struct sh_utils *sh, wl_mlo_info_t *mlo_info_v1, sh_mlo_bss_t *mlo_bss)
{
	sh_dev_info_t *dev = sh->local_dev;

	/* local dev not initialized yet */
	if (!dev->mlo_bss) {
		SH_TRACE("initialize local dev to %s, mld addr " MACF " type %s\n",
				mlo_bss->ifname, ETHER_TO_MACF(mlo_bss->self_mld_addr),
				MLO_BSS_TYPE_NAME(mlo_bss->type));
		_sh_utils_set_local_dev(sh, mlo_info_v1, mlo_bss);
		return;
	}

	if ((sh->is_root && (dev->mlo_bss->type != SH_MLO_BH_BSS)) ||
			(!sh->is_root && (dev->mlo_bss->type != SH_MLO_BH_STA))) {

		/* local dev was initialized to a less preferred bss type */
		SH_TRACE("upgrade local dev from (%s, %s mld addr " MACF ") to "
				"(%s, %s mld addr " MACF ")\n", dev->mlo_bss->ifname,
				MLO_BSS_TYPE_NAME(dev->mlo_bss->type),
				ETHER_TO_MACF(dev->mlo_bss->self_mld_addr),
				mlo_bss->ifname,
				MLO_BSS_TYPE_NAME(mlo_bss->type),
				ETHER_TO_MACF(mlo_bss->self_mld_addr));
	} else {
		/* local dev was the preferred type */
		SH_ERROR("replace local dev from preferred (%s, %s mld addr " MACF ") to "
				"(%s, %s mld addr " MACF ")\n", dev->mlo_bss->ifname,
				MLO_BSS_TYPE_NAME(dev->mlo_bss->type),
				ETHER_TO_MACF(dev->mlo_bss->self_mld_addr),
				mlo_bss->ifname,
				MLO_BSS_TYPE_NAME(mlo_bss->type),
				ETHER_TO_MACF(mlo_bss->self_mld_addr));
	}

	_sh_utils_set_local_dev(sh, mlo_info_v1, mlo_bss);
}

static int
sh_utils_set_mlo_tidmap_enab(struct sh_utils *sh, char *ifname, uint val)
{
	int err;

	err = wl_mloiovar_setint(ifname, "mlo", "tidmap_enab", val);
	if (err != BCME_OK) {
		SH_ERROR("if %s tidmap_enab=%u set err %d\n", ifname,
			val, err);
		return err;
	}

	SH_INFO("if %s tidmap_enab set to %u\n", ifname, val);
	return BCME_OK;
}

static void
sh_root_bss_enum_str_devs(sh_root_info_t *root, sh_mlo_bss_t *mlo_bss)
{
	wl_mlo_info_t *mlo_info_v1;
	uint8 resp_buf[WLC_IOCTL_MAXLEN];
	sh_mlo_bss_type_t bss_type;
	bool is_dwds;
	int i;

	/* local dev mlo info must be initialized */
	mlo_info_v1 = sh_utils_get_mlo_info_v1(root->sh, mlo_bss->ifname,
		resp_buf, sizeof(resp_buf));
	if (!mlo_info_v1) {
		SH_ERROR("Failed to get %s (map) mlo info\n", mlo_bss->ifname);
		return;
	}

	/* is_dwds is only given to satisfy the prototype requirement, not used */
	bss_type = sh_utils_get_bss_map(root->sh, mlo_bss->ifname, &is_dwds);
	if (bss_type == SH_MLO_BSS_INVALID) {
		SH_ERROR("Failed to get %s (map) bss_type\n", mlo_bss->ifname);
		return;
	}

	if (mlo_bss->type != bss_type) {
		SH_INFO("mlo_bss %s switched type from %s to %s\n", mlo_bss->ifname,
				MLO_BSS_TYPE_NAME(mlo_bss->type), MLO_BSS_TYPE_NAME(bss_type));

		if (mlo_bss->type == SH_MLO_BH_BSS) {
			SH_ERROR("mlo_bss %s lost bh_bss status\n", mlo_bss->ifname);
			ASSERT(bss_type != SH_MLO_BH_STA);
			/* fall through */
		}

		mlo_bss->type = bss_type;

		/* is the new type bh_bss? */
		if (bss_type == SH_MLO_BH_BSS) {
			sh_utils_set_local_dev(root->sh, mlo_info_v1, mlo_bss);
		}
	}

	/* if mlo_info is changed, for example link_info[], add logic to update
	 * root local_dev's mlo_info and all nbr devices's mlo_info
	 */
	for (i = 0; i < mlo_info_v1->no_of_mlo_scb; i++) {
		sh_dev_info_t *dev;
		wl_mlo_scb_info_t *msi = &mlo_info_v1->msi[i];

		sh_utils_msi_trace("enum_str", msi);
		if (ETHER_ISNULLADDR(&msi->peer_mld_addr)) {
			SH_INFO("msi->peer_mld_addr is null addr, skip this entry\n");
			continue;
		}

		dev = sh_root_find_dev_by_mld(root, &msi->peer_mld_addr);
		if (!dev) {
			if (msi->mode != MLO_STR)
				continue;

			dev = sh_root_construct_dev(root, SH_MLO_FLAG_STA | SH_MLO_FLAG_NBR,
					&msi->peer_mld_addr, msi, mlo_bss);
			/* construct method already does error logging */
			if (dev)
				SH_TRACE("enum added new dev %x with mld " MACF "\n",
						dev->sh_idx, DEV_MLD_MACF(dev));
			continue;
		} else if (dev->mlo_bss && (dev->mlo_bss != mlo_bss)) {
			SH_INFO("dev %x flags %x mld " MACF " migrated mlo_bss from %s to %s\n",
					dev->sh_idx, dev->flags, DEV_MLD_MACF(dev),
					dev->mlo_bss->ifname, mlo_bss->ifname);
			sh_root_mark_del_dev(root, dev);
			continue;
		}

		dev->mlo_bss = mlo_bss;
		ASSERT(dev->flags & (SH_MLO_FLAG_STA | SH_MLO_FLAG_RPTR));
		if (!(dev->flags & SH_MLO_FLAG_NBR)) {
			SH_TRACE("dev %x flags %x mld " MACF " upgraded to nbr\n", dev->sh_idx,
					dev->flags, DEV_MLD_MACF(dev));
			dev->flags |= SH_MLO_FLAG_NBR;
		}

		if (!sh_root_is_nbr_mlo_info_changed(root, dev, msi)) {
			SH_INFO("dev %x flags %x mld " MACF " mlo info not changed\n",
					dev->sh_idx, dev->flags, DEV_MLD_MACF(dev));
			continue;
		}

		if (msi->mode != MLO_STR) {
			SH_ERROR("dev %x flags %x mld " MACF "mode not STR anymore, del it\n",
					dev->sh_idx, dev->flags, DEV_MLD_MACF(dev));
			sh_root_mark_del_dev(root, dev);
			continue;
		}

		SH_INFO("dev %x flags %x mld " MACF " mlo info changed\n",
				dev->sh_idx, dev->flags, DEV_MLD_MACF(dev));
		sh_root_upd_nbr_mlo_info(root, dev, msi);

		/* notify algo the new link info */
		sh_root_upd_dev_to_algo(root, dev);
	}
}

static void
sh_root_enum_str_devs(sh_root_info_t *root)
{
	sh_mlo_bss_t *mlo_bss = root->sh->mlo_bss_list;
	for (; mlo_bss; mlo_bss = mlo_bss->next) {
		ASSERT(mlo_bss->type != SH_MLO_BH_STA);
		if (mlo_bss->tidmap_enab == SH_TIDMAP_DISAB)
			continue;

		sh_root_bss_enum_str_devs(root, mlo_bss);
	}
}

static bool
sh_root_cap_and_beacon(sh_root_info_t *root, bool is_timer)
{
	sh_dev_info_t *dev;
	int ret;
	bool is_pend = FALSE;

	/* possible that cap_resp is recved already */
	for (dev = root->devs; dev; dev = dev->next) {

		if (dev->flags & SH_MLO_FLAG_DEL)
			continue;

		if (dev->cap_resp_pend) {
			ASSERT((dev->flags & (SH_MLO_FLAG_RPTR | SH_MLO_FLAG_AGENT))
					== SH_MLO_FLAG_RPTR);
			ret = sh_root_send_cap_query(root, dev, is_timer);
			SH_TRACE("sent cap_query, err %d, pend %u\n",
				ret, dev->cap_resp_pend);

			/* move on */

			is_pend = TRUE;
		}
	}
	return is_pend;
}

static void
sh_agent_cap_and_beacon(sh_agent_info_t *agent)
{
	/* cap handshake protocol */
	if (agent->cap_resp_pend)
		(void)sh_agent_send_cap_resp(agent);

	/* TBD: add beacon & stats report handling */
}

static void
sh_utils_cap_and_beacon(struct sh_utils *sh)
{
	if (sh->is_root) {
		if (sh->cap_resp_timer_on)
			return;
		SH_TRACE("sending cap_query\n");
		sh_root_cap_and_beacon(&sh->root, FALSE);

	} else {
		sh_agent_cap_and_beacon(&sh->agent);
	}
}

static void
sh_utils_cap_resp_timer_cb(bcm_usched_handle *hdl, void *arg)
{
	struct sh_utils *sh = (struct sh_utils *)arg;
	int ret;

	ASSERT(sh && sh->ref_cnt && sh->qosmgmt);
	if (!sh->cap_resp_timer_on) {
		SH_ERROR("timer not on, already cancelled\n");
		return;
	}

	if (!sh->enabled) {
		SH_ERROR("sh already disabled, do nothing except timer cleaning up\n");
		if (sh->is_root) {
			sh_utils_cancel_cap_resp_timer(sh);
		} else {
			sh->cap_resp_timer_on = FALSE;
			sh_utils_ref_dec(sh);
		}
		return;
	}

	if (sh->is_root) {
		bool is_pend = FALSE;

		SH_TRACE("sending cap_query\n");
		is_pend = sh_root_cap_and_beacon(&sh->root, TRUE);

		/* if no pending agent at all, stop the cap_resp timer */
		if (!is_pend) {
			SH_TRACE("stop recurring cap_resp timer\n");
			sh_utils_cancel_cap_resp_timer(sh);
		}
		/* recurring timer will check again later */
	} else {
		sh_agent_info_t *agent = &sh->agent;

		sh->cap_resp_timer_on = FALSE;
		if (agent->cap_resp_pend) {
			ret = sh_agent_send_cap_resp(agent);
			SH_TRACE("sent cap_resp in timer_cb, err %d, pend %u\n",
				ret, agent->cap_resp_pend);
		}
		sh_utils_ref_dec(sh);
	}
}

static void
sh_utils_algo_timer_cb(bcm_usched_handle *hdl, void *arg)
{
	struct sh_utils *sh = (struct sh_utils *)arg;
	sh_root_info_t *root = &sh->root;

	/* clear the timer pending flags */
	ASSERT(sh && sh->ref_cnt && sh->qosmgmt);
	ASSERT(sh->is_root && sh->root.algo_timer_on);

	/* one-shot timer has fired and is gone from the scheduler either way,
	 * so give up its ref/flag now before checking enabled -- otherwise
	 * algo_timer_on is left stale TRUE with no ref backing it, and a later
	 * cancel on the stale flag can decrement a ref this timer doesn't own
	 */
	root->algo_timer_on = FALSE;

	if (!sh->enabled)
		goto exit;

	root->algo_cnt++;

	/* let the algo to run & make decisions */
	SH_TRACE("stop taking stats, kick off the algo cycle %u\n", root->algo_cnt);
	sh_algo_run();

exit:
	sh_utils_ref_dec(sh);	/* one-shot, timer is gone so is ref */
}

static void
sh_utils_stats_timer_cb(bcm_usched_handle *hdl, void *arg)
{
	struct sh_utils *sh = (struct sh_utils *)arg;

	ASSERT(sh && sh->ref_cnt && sh->qosmgmt);

	if (!sh->enabled) {
		SH_TRACE("sh not enabled, must be dangling after being cancelled\n");
		sh_utils_ref_dec(sh);
		return;
	}

	/* no need to collect stats if stopped */
	if (sh->stopped) {
		SH_TRACE("sh stopped\n");
		/* smarthaul mgmt and timing sync should still go on */
		/* Agent's stats timer is one-shot. If we exit early due to stop,
		 * we must clear the flag so it can be re-armed upon restart. */
		if (!sh->is_root)
			sh->stats_timer_on = FALSE;
		goto exit;
	}

	if (sh->is_root) {
		sh_root_info_t *root = &sh->root;

		root->cycle_cnt++;
		root->cycle_time = sh_utils_get_now(sh);
		sh_root_enum_str_devs(root);

		/* start the algo timer first, to reduce the impacts of stats collection  */
		if (BCME_OK != sh_utils_schedule_timer(sh, sh_utils_algo_timer_cb,
				SH_ROOT_ALGO_OFFSET_MS, FALSE)) {
			SH_ERROR("algo timer not started, skipe stats collection\n");
			goto exit;
		}

		sh_root_collect_stats(root);
		sh_root_ttl_eval_devs(root);
	} else {
		sh_agent_info_t *agent = &sh->agent;
		sh_agent_collect_stats(agent);
	}

exit:
	if (sh->is_root)
		sh_root_purge_del_devs(&sh->root);
	sh_utils_cap_and_beacon(sh);

	/* agent's stats timer is always one-shot: this instance has fired (any
	 * reschedule above already took its own new ref), so release the ref
	 * taken when it was scheduled, mirroring sh_utils_algo_timer_cb().
	 */
	if (!sh->is_root)
		sh_utils_ref_dec(sh);
}

static int
sh_utils_get_self_almac(struct sh_utils *sh, struct ether_addr *almac)
{
	for (int itr = 0; (itr < 50); itr++) {
		/* this gets the almac of the local agent. the root almac is different */
		(void)qosmgmt_mesh_get_almac(almac);
		if (!ETHER_ISNULLADDR(almac)) {
			return BCME_OK;
		}
		usleep(10 * 1000);	/* sleep for 10ms */
		SH_TRACE("almac not ready, sleep 10ms\n");
	}

	return BCME_NOTREADY;
}

static sh_idx_t
sh_root_alloc_idx(sh_root_info_t *root, sh_dev_info_t *dev)
{
	struct ether_addr *ea = dev->flags &
		SH_MLO_FLAG_NBR ? sh_dev_get_mld(dev) : sh_dev_get_almac(dev);

	/* dev cannot be root, and cannot already be assigned an index */
	ASSERT((dev->flags & (SH_MLO_FLAG_NBR | SH_MLO_FLAG_RPTR)) && !dev->sh_idx);

	for (uint i = 1; i < SH_IDX_MASK_LEN * NBBY; i++) {
		if (isclr(root->bitvec, i)) {
			SH_TRACE("dev " MACF " got idx %x from bitvec\n", ETHER_TO_MACF(*ea), i);
			setbit(root->bitvec, i);
			return i;
		}
	}
	return SH_IDX_INVALID;
}

static void
sh_root_delete_idx(sh_root_info_t *root, sh_idx_t idx)
{
	ASSERT(!isclr(root->bitvec, idx));
	clrbit(root->bitvec, idx);
	SH_TRACE("reclaimed idx %x from bitvec\n", idx);
}

static int
sh_root_upd_stats_to_algo(sh_root_info_t *root, sh_dev_info_t *dev, sh_stats_t *sh_stats)
{
	if (!(dev->flags & SH_MLO_FLAG_ALGO)) {
		SH_TRACE("dev %x flags %x skip upd_stats to algo\n", dev->sh_idx, dev->flags);
		return BCME_ERROR;
	}

	ASSERT(dev->flags & (SH_MLO_FLAG_STA | SH_MLO_FLAG_AGENT));
	SH_TRACE("dev %x flags %x upd_stats type %u\n", dev->sh_idx, dev->flags, sh_stats->type);
	return sh_stats_upd(dev->sh_idx, sh_stats);
}

static int
sh_root_upd_dev_to_algo(sh_root_info_t *root, sh_dev_info_t *dev)
{
	int ret;
	char *ifname = dev->mlo_bss ? dev->mlo_bss->ifname : NULL;

	if (dev->flags & SH_MLO_FLAG_ALGO) {
		sh_upd_mlo(dev->sh_idx, ifname, dev->flags);
		return BCME_OK;
	}

	ret = sh_add_mlo(dev->sh_idx, &dev->mlo_info, ifname,
			dev->flags);
	if (ret == BCME_OK)
		dev->flags |= SH_MLO_FLAG_ALGO;
	return ret;
}

/*
 * TBD: enhance it to a hashtable.
 * For now, just use a single linked list
 */

static void
sh_root_mark_del_dev(sh_root_info_t *root, sh_dev_info_t *dev)
{
	SH_TRACE("dev %x flags %x mld " MACF " mark to be deleted\n", dev->sh_idx, dev->flags,
			DEV_MLD_MACF(dev));
	dev->flags |= SH_MLO_FLAG_DEL;
	if (dev->flags & SH_MLO_FLAG_ALGO) {
		sh_del_mlo(dev->sh_idx);
		dev->flags &= ~SH_MLO_FLAG_ALGO;
	}
}

static void
sh_root_add_mlo_dev(sh_root_info_t *root, sh_dev_info_t *dev)
{
	dev->stats_cycle = root->cycle_cnt;
	dev->next = root->devs;
	root->devs = dev;
	root->num_devs++;
}

static sh_dev_info_t *
sh_root_construct_dev(sh_root_info_t *root, uint8 flags, struct ether_addr *ea,
		wl_mlo_scb_info_t *msi, sh_mlo_bss_t *mlo_bss)
{
	sh_dev_info_t *dev;
	sh_idx_t sh_idx;
	bool is_rptr = flags & SH_MLO_FLAG_RPTR;
	bool is_nbr = flags & SH_MLO_FLAG_NBR;

	/* alloc & init mlo list node */
	dev = MALLOCZ(sizeof(*dev));
	if (!dev) {
		SH_ERROR("failed to alloc mlo for " MACF, ETHER_TO_MACF(*ea));
		return NULL;
	}

	/* partial initialization for the new dev */
	dev->mlo_bss = mlo_bss;
	eacopy(ea, is_rptr ? sh_dev_get_almac(dev) : sh_dev_get_mld(dev));
	dev->flags = flags;
	if (mlo_bss && (mlo_bss->tidmap_enab == SH_TIDMAP_ENAB_PARTIAL)) {
		dev->flags |= SH_MLO_FLAG_PT2L;
	}

	if (is_nbr) {
		ASSERT(msi);
		sh_root_upd_nbr_mlo_info(root, dev, msi);
	}

	/* allocate sh_idx for the new dev */
	sh_idx = sh_root_alloc_idx(root, dev);
	if (sh_idx == SH_IDX_INVALID) {
		SH_ERROR("dev " MACF " failed to get idx\n", ETHER_TO_MACF(*ea));
		MFREE(dev);
		return NULL;
	}

	dev->sh_idx = sh_idx;

	if (BCME_OK != sh_root_upd_dev_to_algo(root, dev)) {
		SH_ERROR("dev %x flags %x ea " MACF " failed to add to algo\n", sh_idx, flags,
				ETHER_TO_MACF(*ea));
		sh_root_destruct_dev(root, dev);
		return NULL;
	}

	/* add mlo into the list */
	sh_root_add_mlo_dev(root, dev);
	SH_INFO("new dev (%p) " MACF " is added with sh_idx %x, %s nbr, flags %x\n", dev,
			ETHER_TO_MACF(*ea), dev->sh_idx, is_nbr ? "is" : "not", dev->flags);

	dev->cons_cycle = root->cycle_cnt;
	dev->stats_cycle = root->cycle_cnt;
	return dev;
}

static int
sh_root_destruct_dev(sh_root_info_t *root, sh_dev_info_t *dev)
{
	sh_dev_info_t *cur = NULL, **prev = NULL;
	int ret = BCME_NOTFOUND;

	if (dev->flags & SH_MLO_FLAG_ALGO)
		sh_del_mlo(dev->sh_idx);

	if (dev->sh_idx && (dev->sh_idx != SH_IDX_INVALID))
		sh_root_delete_idx(root, dev->sh_idx);

	for (cur = root->devs, prev = &root->devs; cur; prev = &cur->next, cur = cur->next) {
		if (cur == dev) {
			ASSERT(root->num_devs);
			SH_TRACE("de-link dev %p, prev %p/%p, next %p, head %p\n", cur,
					prev, *prev, cur->next, root->devs);
			*prev = cur->next;
			root->num_devs--;
			cur->next = NULL;
			ret = BCME_OK;
			break;
		}
	}

	SH_TRACE("del dev (%p) ix=%x destruct, flags %x, mld " MACF ", almac " MACF "\n", dev,
			dev->sh_idx, dev->flags, DEV_MLD_MACF(dev), DEV_ALMAC_MACF(dev));
	if (ret != BCME_OK)
		SH_ERROR("dev %p not found in the root devs list\n", dev);

	ASSERT(!dev->next);
	MFREE(dev);
	return ret;
}

/*
 * It was found that a repeater silently de-registers from the mesh
 * This is to purge those zombie devs
 */
static void
sh_root_ttl_eval_devs(sh_root_info_t *root)
{
	sh_dev_info_t *dev = root->devs;

	for (; dev; dev = dev->next) {
		if (dev->flags & SH_MLO_FLAG_DEL)
			continue;

		if (root->cycle_cnt - dev->stats_cycle > SH_DEV_TTL_MAX) {
			SH_TRACE("ttl timeout dev %x, flags %x, almac " MACF ", mld " MACF "\n",
					dev->sh_idx, dev->flags, DEV_ALMAC_MACF(dev),
					DEV_MLD_MACF(dev));
			sh_root_mark_del_dev(root, dev);
		}
	}
}

/* purge all devices already marked as to be deleted */
static void
sh_root_purge_del_devs(sh_root_info_t *root)
{
	sh_dev_info_t *dev = root->devs, **prev = &root->devs, *next = NULL;

	while (dev) {
		next = dev->next;
		if (!(dev->flags & SH_MLO_FLAG_DEL)) {
			/* move the pair together */
			prev = &dev->next;
			dev = dev->next;
			continue;
		}

		SH_TRACE("purge dev %x flags %x mld " MACF "\n", dev->sh_idx,
				dev->flags, DEV_MLD_MACF(dev));

		/* detach from the devs list to avoid it to be changed by destruct_dev() */
		*prev = next;
		dev->next = NULL;
		ASSERT(root->num_devs);
		root->num_devs--;

		sh_root_destruct_dev(root, dev);
		dev = next;
		ASSERT(*prev == dev);	/* sanity check the list is not broken */
	}
}

#ifdef SH_REMOTE_STATS
static sh_dev_info_t *
sh_root_find_dev_by_idx(sh_root_info_t *root, sh_idx_t idx)
{
	for (sh_dev_info_t *dev = root->devs; dev; dev = dev->next) {
		if (dev->sh_idx == idx)
			return dev;
	}

	return NULL;
}
#endif /* SH_REMOTE_STATS */

static sh_dev_info_t *
sh_root_find_dev_by_mld(sh_root_info_t *root, struct ether_addr *ea)
{
	for (sh_dev_info_t *dev = root->devs; dev; dev = dev->next) {
		if (dev->flags & SH_MLO_FLAG_DEL)
			continue;

		if (!eacmp(ea, sh_dev_get_mld(dev)))
			return dev;
	}

	return NULL;
}

static sh_dev_info_t *
sh_root_find_dev_by_almac(sh_root_info_t *root, struct ether_addr *ea)
{
	for (sh_dev_info_t *dev = root->devs; dev; dev = dev->next) {
		if (dev->flags & SH_MLO_FLAG_DEL)
			continue;

		if (!eacmp(ea, sh_dev_get_almac(dev)))
			return dev;
	}

	return NULL;
}

static sh_dev_info_t *
sh_root_find_dev_by_almac_or_mld(sh_root_info_t *root, struct ether_addr *ea)
{
	sh_dev_info_t *dev;

	if ((dev = sh_root_find_dev_by_mld(root, ea)))
		return dev;

	if ((dev = sh_root_find_dev_by_almac(root, ea)))
		return dev;

	return NULL;
}

static void
sh_root_process_dev_event(sh_root_info_t *root, struct ether_addr *ea, bool is_agent, bool is_add)
{
	sh_dev_info_t *dev;
	wl_mlo_scb_info_t scb_info;

	SH_INFO("root got evt from " MACF " %s %s\n", ETHER_TO_MACF(*ea),
			is_add ? "add" : "del", is_agent ? "rptr" : "client");

	if (is_add) {
		bool is_nbr_mld = FALSE;
		sh_mlo_bss_t *mlo_bss = NULL;
		uint8 flags = is_agent ? SH_MLO_FLAG_RPTR : SH_MLO_FLAG_STA;

		is_nbr_mld = sh_root_is_ea_bh_nbr_mld(root, ea, &scb_info);
		SH_TRACE("new %s " MACF " %s nbr mld\n", is_agent ? "rptr" : "client",
				ETHER_TO_MACF(*ea), is_nbr_mld ? "is" : "not");
		if (is_nbr_mld) {
			flags |= SH_MLO_FLAG_NBR;
			mlo_bss = root->local_dev.mlo_bss;
			ASSERT(mlo_bss);
		}

		/* TBD: if it is already in the list, remove it first? */
		if (sh_root_find_dev_by_almac(root, ea)) {
			SH_TRACE("dev " MACF " already in list\n", ETHER_TO_MACF(*ea));
			/* TBD: check if any info update, flags, link, chspec, etc */
			return;
		}

		dev = sh_root_construct_dev(root, flags, ea, &scb_info, mlo_bss);
		if (!dev) {
			SH_ERROR("failed to construct dev for " MACF "\n", ETHER_TO_MACF(*ea));
			return;
		}

		/* if it is a repeater/agent, send the query message */
		if (is_agent) {
			dev->cap_resp_pend = SH_ROOT_CAP_RESP_PEND_MAX;
			dev->cap_query_ver = SH_ROOT_CAP_QUERY_PREF_VER;
			sh_root_send_cap_query(root, dev, FALSE);
		}

	} else { /* agent / client delete event handling */

		/* if it is not in the list, ignore */
		dev = sh_root_find_dev_by_almac_or_mld(root, ea);
		if (!dev) {
			SH_TRACE("dev " MACF " not in list\n", ETHER_TO_MACF(*ea));
			return;
		}

		SH_INFO("del dev " MACF " with sh_idx %x, flags %x with evnet\n",
				ETHER_TO_MACF(*ea), dev->sh_idx, dev->flags);

		/* TBD: remove all downstream nodes, or add an aging mechanism to flush them out */

		/* remove it from the list */
		sh_root_mark_del_dev(root, dev);
	}
}

static int
sh_agent_recv_tidmap(sh_agent_info_t *agent, char *data, int len)
{
	SH_TRACE("got new tidmap\n");
	return sh_recv_tidmap_from_root(agent->sh->qosmgmt, data, len);
}

static int
sh_agent_recv_beacon(sh_agent_info_t *agent, char *data, int len)
{
	struct sh_utils *sh = agent->sh;
	sh_beacon_msg_t *msg = (sh_beacon_msg_t *)data;
	int ret = BCME_OK;

	/* santity check the beacon msg */

	/* TBD: check ver */
	msg->size = ntoh16(msg->size);
	if ((len != msg->size) || (len < sizeof(*msg))) {
		SH_ERROR("beacon bad len %d\n", len);
		ret = BCME_ERROR;
		goto exit;
	}

	if ((msg->intv == 0) || (msg->intv > SH_BEACON_INTV_MAX)) {
		SH_ERROR("bad beacon intv %u\n", msg->intv);
		ret = BCME_ERROR;
		goto exit;
	}

	/* update to the beacon and adjust the time offset */
	agent->beacon_intv = msg->intv;
	agent->beacon_ttl = msg->intv * SH_AGENT_BEACON_MAX_TTL;
	agent->beacon = msg->beacon;

	agent->beacon.sh_idx = ntoh16(msg->beacon.sh_idx);
	agent->beacon.cycle_cnt = ntoh16(msg->beacon.cycle_cnt);
	agent->beacon.cycle_ms = ntoh16(msg->beacon.cycle_ms);
	agent->beacon.delay_2ma = ntoh16(msg->beacon.delay_2ma);
	agent->beacon.root_time = ntoh32(msg->beacon.root_time);

	/* TBD: get cur local time, and update recv_time */

	/* if timer is not on yet, schedule one */
	if (!sh->stats_timer_on)
		ret = sh_agent_schedule_stats_timer(agent);

	return ret;
exit:
	SH_HEXDUMP("bad beacon", data, len);
	return ret;
}

static int
sh_root_recv_stats(sh_root_info_t *root, char *data, int len)
{
#ifdef SH_REMOTE_STATS
	struct sh_utils *sh = root->sh;
	sh_agent_stats_msg_t *msg = (sh_agent_stats_msg_t *)data;
	int ret = BCME_OK;

	/* santity check the beacon msg */

	/* TBD: check ver */
	msg->size = ntoh16(msg->size);
	if ((len != msg->size) || (len < sizeof(*msg))) {
		SH_ERROR("beacon bad len %d\n", len);
		return BCME_ERROR;
	}

	/* TBD: update the dev stats, after 24.1 done */

	/* root time or cycle_cnt to double check? or use almac instead? */

	return BCME_OK;

#endif /* SH_REMOTE_STATS */
	return BCME_OK;
}

static sh_mlo_bss_t *
sh_utils_find_mlo_bss(struct sh_utils *sh, wl_mlo_info_t *mlo_info_v1)
{
	sh_mlo_bss_t *mlo_bss = sh->mlo_bss_list;

	for (; mlo_bss; mlo_bss = mlo_bss->next) {
		if (mlo_info_v1->mld_unit == mlo_bss->mld_unit)
			return mlo_bss;
	}
	return NULL;
}

/*
 * TBD: original code used the ifnames passed in if_buf instead of wl%d.
 * Check with the team to see if that's really necessary, if yes, algo code
 * also needs to be changed.
 */

/* Input of qm_mlo_info_get list of wireless interfaces with prefix "wl"
 * Find all MLO bsses with multiple links and build a mlo_bss instance for each.
 * If no MLO device found return BCME_ERROR
 */
static int
sh_utils_get_local_mlo_info(struct sh_utils *sh, char *if_buf)
{
	uint8 resp_buf[WLC_IOCTL_MAXLEN];
	char ifname[IFNAMSIZ], *next;
	wl_mlo_info_t *mlo_info_v1 =  NULL;
	sh_dev_info_t *dev;
	sh_mlo_bss_t *mlo_bss;
	struct ether_addr if_ea;
	sh_mlo_bss_type_t bss_type;
	bool is_dwds;
	int ret;

	ASSERT(sh && sh->enabled);
	dev = sh->local_dev;
	bzero(dev, sizeof(*dev));

	/* just for debugging, remove if if_buf is unnecessary */
	SH_TRACE("passed if_buf=%s\n", if_buf);

	foreach(ifname, if_buf, next) {
		uint8 tidmap_enab;
		char *nvram_str;
		char nvram_cmd[IFNAMSIZ + 16];
		bool t2l_safe;

		snprintf(nvram_cmd, sizeof(nvram_cmd), "%s_mlo_tidmap_enab", ifname);

		nvram_str = nvram_get(nvram_cmd);
		tidmap_enab = nvram_str ? strtoul(nvram_str, NULL, 0) : SH_TIDMAP_UNDEF;
		if (tidmap_enab == SH_TIDMAP_DISAB) {
			SH_TRACE("if %s tidmap_enab=0, skip\n", ifname);
			continue;
		}

		mlo_info_v1 = sh_utils_get_mlo_info_v1(sh, ifname, resp_buf, sizeof(resp_buf));
		if (!mlo_info_v1) {
			SH_TRACE("if %s failed to get mlo_info\n", ifname);
			continue;
		}

		if (!mlo_info_v1->enab || (mlo_info_v1->num_links < 2)) {
			SH_TRACE("if %s bad mlo, enab %d, num_links %u\n", ifname,
					mlo_info_v1->enab ? 1 : 0, mlo_info_v1->num_links);
			continue;
		}

		/* get the bss type, sta, AP (BH, other)? */
		bss_type = sh_utils_get_bss_map(sh, ifname, &is_dwds);
		if (bss_type == SH_MLO_BSS_INVALID) {
			SH_ERROR("if %s map type invalid\n", ifname);
			if (tidmap_enab == SH_TIDMAP_UNDEF)
				sh_utils_set_mlo_tidmap_enab(sh, ifname, SH_TIDMAP_ENAB_FULL);
			continue;
		}

		t2l_safe =  (is_dwds || (bss_type == SH_MLO_BH_BSS) || (bss_type == SH_MLO_BH_STA));
		if (!t2l_safe) {
			SH_INFO("t2l not safe for mlo_bss of %s, skip\n", ifname);
			continue;
		}

		if (tidmap_enab == SH_TIDMAP_UNDEF) {
			tidmap_enab = SH_TIDMAP_ENAB_PARTIAL;
			if (sh_utils_set_mlo_tidmap_enab(sh, ifname, tidmap_enab) != BCME_OK) {
				/* Setting PARTIAL failed, fallback to SH_TIDMAP_ENAB_FULL */
				tidmap_enab = SH_TIDMAP_ENAB_FULL;
				if (sh_utils_set_mlo_tidmap_enab(sh, ifname, tidmap_enab) != BCME_OK) {
					tidmap_enab = SH_TIDMAP_DISAB;
				}
			}
		}

		/* skip mlo_bss already added */
		if ((mlo_bss = sh_utils_find_mlo_bss(sh, mlo_info_v1))) {
			SH_TRACE("if %s matches an existing bss %s type %s\n",
					ifname, mlo_bss->ifname,
					MLO_BSS_TYPE_NAME(mlo_bss->type));
			continue;
		}

		/* mlo links each has its own 'bssid' in responding to this cmd */
		ret = wl_iovar_get(ifname, "cur_etheraddr", &if_ea, ETHER_ADDR_LEN);
		if (ret) {
			SH_ERROR("if %s failed to get ethaddr\n", ifname);
			continue;
		}

		/* all mlo links provide the same info, only use the map link */
		if (eacmp(&mlo_info_v1->self_mld_addr, &if_ea)) {
			SH_TRACE("if %s not mld, lk_addr " MACF " mld_addr " MACF "\n",
					ifname, ETHER_TO_MACF(if_ea),
					ETHER_TO_MACF(mlo_info_v1->self_mld_addr));
			continue;
		}

		/* add a new mlo bss */
		mlo_bss = MALLOCZ(sizeof(*mlo_bss));
		if (!mlo_bss) {
			SH_ERROR("failed to alloc mlo_bss for ifname %s\n", ifname);
			continue;
		}

		mlo_bss->type = bss_type;
		mlo_bss->mld_unit = mlo_info_v1->mld_unit;
		mlo_bss->num_links = mlo_info_v1->num_links;
		mlo_bss->tidmap_enab = tidmap_enab;
		strlcpy(mlo_bss->ifname, ifname, sizeof(mlo_bss->ifname));
		eacopy(&mlo_info_v1->self_mld_addr, &mlo_bss->self_mld_addr);
		mlo_bss->bsscfg_unit = mlo_info_v1->mli[0].bsscfg_unit;

		mlo_bss->next = sh->mlo_bss_list;
		sh->mlo_bss_list = mlo_bss;
		/* add INFO log */
		SH_INFO("add mlo_bss for %s, type %s, mld_unit %u, num_links %u, mld "
				MACF "\n", ifname, MLO_BSS_TYPE_NAME(bss_type),
				mlo_bss->mld_unit, mlo_bss->num_links,
				ETHER_TO_MACF(mlo_bss->self_mld_addr));

		if ((bss_type == SH_MLO_BH_BSS) && sh->is_root) {
			sh_utils_set_local_dev(sh, mlo_info_v1, mlo_bss);
		}

		if ((bss_type == SH_MLO_BH_STA) && !sh->is_root) {
			sh_utils_set_local_dev(sh, mlo_info_v1, mlo_bss);
		}

	}

	mlo_bss = sh->local_dev->mlo_bss;
	if (!mlo_bss) {

		/* maybe this is a standalone AP, get the 1st AP BSS */
		if (sh->is_root) {
			mlo_bss = sh->mlo_bss_list;
			for (; mlo_bss; mlo_bss = mlo_bss->next) {
				if ((mlo_bss->type == SH_MLO_AP_BSS) ||
						(mlo_bss->type == SH_MLO_FH_BSS)) {
					SH_INFO("Use standalone bss %s as local dev\n",
							mlo_bss->ifname);
					break;
				}
			}
		} else {
			SH_INFO("rptr no bh_bss\n");
			/* fall through */
		}

		if (!mlo_bss) {
			SH_INFO("no mlo bss, failed sh/idls local dev load\n");
			return BCME_NOTFOUND;
		}

		/* mlo_info not saved, load it again */
		mlo_info_v1 = sh_utils_get_mlo_info_v1(sh, mlo_bss->ifname,
			resp_buf, sizeof(resp_buf));
		if (!mlo_info_v1 || !mlo_info_v1->enab || (mlo_info_v1->num_links < 2)) {
			SH_INFO("if %s failed to reload mlo_info_v1\n", mlo_bss->ifname);
			return BCME_NOTFOUND;
		}

		sh_utils_set_local_dev(sh, mlo_info_v1, mlo_bss);
	}

	SH_TRACE("local_dev mld: " MACF ", num_links %u\n",
			ETHER_TO_MACF(mlo_bss->self_mld_addr), mlo_bss->num_links);

	return BCME_OK;
}

/* is the MAP radio's primary wl interface an AP? */
static bool
sh_utils_is_primary_ap(struct sh_utils *sh)
{
	char ioctl_buf[WLC_IOCTL_SMLEN];
	int ap_mode;
	char ifname[IFNAMSIZ];
	sh_mlo_info_t *sh_mlo = &sh->local_dev->mlo_info;
	uint8 wlc_unit = sh_mlo->mlo_link_info[0].wlc_unit;	/* map wlc_unit */

	/* local dev mlo info must be initialized */
	ASSERT(sh_mlo->mlo_num_links);
	snprintf(ifname, sizeof(ifname), "wl%d", wlc_unit);
	strlcpy(ioctl_buf, "ap", sizeof(ioctl_buf));

	if (BCME_OK != wl_ioctl(ifname, WLC_GET_VAR, ioctl_buf, WLC_IOCTL_SMLEN)) {
		SH_ERROR("ap mode IOV err\n");
		return FALSE;
	}

	ap_mode = dtoh32(*(int *)ioctl_buf);
	SH_TRACE("%s apmode=%x\n", ifname, ap_mode);
	return (ap_mode != 0);
}

int
sh_utils_dump(struct sh_utils *sh, char *resp_buf, uint resp_size)
{
	int resp_len = 0;
	int i = 0;
	sh_mlo_bss_t *mlo_bss;

	ASSERT(sh && sh->ref_cnt && sh->qosmgmt);

	if (!sh->enabled) {
		SH_RESP("sh_utils not enabled\n");
		return resp_len;
	}

	mlo_bss = sh->mlo_bss_list;
	SH_RESP("sh_utils ref %d, is enabled, is_root %d, stopped %d,"
			" stats_timer_on %d, cap_resp_timer_on %d\n", sh->ref_cnt,
			sh->is_root, sh->stopped, sh->stats_timer_on, sh->cap_resp_timer_on);

	for (; mlo_bss; mlo_bss = mlo_bss->next, i++) {
		SH_RESP("\t mlo_bss %d: if %s, type %s, num_links %u, mld_unit %u, mld_addr "
				MACF" tidmap_enab %u bsscfg %u\n", i, mlo_bss->ifname,
				MLO_BSS_TYPE_NAME(mlo_bss->type),
				mlo_bss->num_links, mlo_bss->mld_unit,
				ETHER_TO_MACF(mlo_bss->self_mld_addr), mlo_bss->tidmap_enab,
				mlo_bss->bsscfg_unit);
	}

	if (sh->is_root)
		resp_len += sh_root_dump(&sh->root, resp_buf + resp_len, resp_size - resp_len);
	else if (IS_MESH_REPEATER(sh->qosmgmt->multiap_mode))
		resp_len += sh_agent_dump(&sh->agent, resp_buf + resp_len, resp_size - resp_len);
	else
		SH_RESP("not mesh node\n");

	return resp_len;
}

#ifdef BCM_QOSMGMT_MULTIAP
void
sh_utils_process_agent_event(struct sh_utils *sh, app_event_wbd_agent_status_changed_t *agent_data)
{
	bool is_add = (agent_data->status == MAP_AGENT_ADDED) ? TRUE : FALSE;

	ASSERT(sh && sh->ref_cnt && sh->qosmgmt);

	SH_TRACE("sh %p en=%d root=%d add=%d\n", sh, sh->enabled, sh->is_root, is_add);

	if (sh->enabled && sh->is_root)
		sh_root_process_dev_event(&sh->root, &agent_data->device_id, TRUE, is_add);
}

void
sh_utils_process_client_event(struct sh_utils *sh, app_event_wbd_client_status_changed_t
		*client_data)
{
	bool is_add = (client_data->status == MAP_CLIENT_ADDED) ? TRUE : FALSE;

	ASSERT(sh && sh->ref_cnt && sh->qosmgmt);

	SH_TRACE("sh %p en=%d root=%d add=%d\n", sh, sh->enabled, sh->is_root, is_add);

	if (sh->enabled && sh->is_root)
		sh_root_process_dev_event(&sh->root, &client_data->sta_addr, FALSE, is_add);
}

static void
_sh_utils_process_controller_event(struct sh_utils *sh,
	app_event_wbd_controller_status_changed_t *ctrl_data)
{
	/* Smarthaul does not use the controller's almac for any protocol handshake.
	 * All HLD messages use the root agent almac and repeater agent almac
	 * Here we most just log the event.
	 *
	 * TBD: the repeater can use controller del event to reset its state
	 */
	struct ether_addr *ctrl_almac;
	struct ether_addr *msg_ctrl_almac;
	bool is_add = (ctrl_data->status == MAP_CONTROLLER_ADDED) ? TRUE : FALSE;

	ASSERT(sh);
	SH_TRACE("sh %p en=%d root=%d add=%d\n", sh, sh->enabled, sh->is_root, is_add);
	if (!sh->enabled)
		return;

	SH_HEXDUMP("ctrl_data", ctrl_data, sizeof(*ctrl_data));
	msg_ctrl_almac = &ctrl_data->device_id;
	ctrl_almac = &sh->ctrl_almac;

	SH_TRACE("cur ctrl_almac " MACF ", recved " MACF "\n",
			ETHER_TO_MACF(*ctrl_almac), ETHER_TO_MACF(*msg_ctrl_almac));

	if (is_add)
		eacopy(msg_ctrl_almac, ctrl_almac);
	else
		eacopy(&ether_null, ctrl_almac);

	if (!sh->is_root) {
		sh_agent_info_t *agent = &sh->agent;
		struct ether_addr *agent_almac = sh_agent_get_agent_almac(agent);

		if (!is_add) {
			return;
		}

		if (!agent->cap_resp_pend)
			return;

		/* try to get rptr almac,  resume the cap_resp process either way */
		if (ETHER_ISNULLADDR(agent_almac) &&
			sh_utils_get_self_almac(sh, agent_almac) != BCME_OK) {
			SH_ERROR("agent almac not ready\n");
			/* possible case, move on */
		}
		sh_agent_send_cap_resp(agent);
	}
}

static int
_sh_utils_process_smart_haul_msg(struct sh_utils *sh, int cmd, char *data, int len)
{
	sh_root_info_t *root = NULL;
	sh_agent_info_t *agent = NULL;
	struct ether_addr *root_almac;
	struct ether_addr *rptr_almac;
	int ret = BCME_OK;

	if (!sh || !sh->enabled)
		return BCME_OK;

	SH_TRACE("HLD msg. cmd: %d\n", cmd);
	SH_HEXDUMP("HLD msg data", data, len);
	ASSERT(sh->qosmgmt);

	if (!sh->is_root) {
		agent = &sh->agent;
		rptr_almac = sh_agent_get_agent_almac(agent);
		if (ETHER_ISNULLADDR(rptr_almac) &&
			sh_utils_get_self_almac(sh, rptr_almac) != BCME_OK) {
			SH_ERROR("agent almac not ready\n");
			return BCME_NOTREADY;
		}

		if ((cmd == QM_CMD_SMART_HAUL_CAP_RESP) || (cmd == QM_CMD_SMART_HAUL_STATS)) {
			SH_ERROR("agent recved unexpected msg %u\n", cmd);
			return BCME_ERROR;
		}
	} else {
		root = &sh->root;
		root_almac = sh_root_get_root_almac(root);
		if (ETHER_ISNULLADDR(root_almac)) {
			SH_ERROR("root_almac not ready, inited %u, abort\n", sh->inited);
			return BCME_ERROR;
		}
		if ((cmd == QM_CMD_SMART_HAUL_CAP_QUERY) || (cmd == QM_CMD_SMART_HAUL_BEACON) ||
				(cmd == QM_CMD_SMART_HAUL_SET_TIDMAP)) {
			SH_ERROR("root recved unexpected msg %u\n", cmd);
			return BCME_ERROR;
		}
	}

	switch (cmd) {
	case QM_CMD_SMART_HAUL_CAP_QUERY:
		ret = sh_agent_recv_cap_query(agent, data, len);
		if (BCME_OK == ret)
			ret = sh_agent_send_cap_resp(agent);
		break;

	case QM_CMD_SMART_HAUL_CAP_RESP:
		ret = sh_root_recv_cap_resp(root, data, len);
		break;

	case QM_CMD_SMART_HAUL_SET_TIDMAP:
		ret = sh_agent_recv_tidmap(agent, data, len);
		break;

	case QM_CMD_SMART_HAUL_BEACON:
		ret = sh_agent_recv_beacon(agent, data, len);
		break;

	case QM_CMD_SMART_HAUL_STATS:
		ret = sh_root_recv_stats(root, data, len);
		break;

	default:
		SH_ERROR("Message command: %d unsupported\n", cmd);
	}

	return ret;
}

void
sh_utils_process_controller_event(struct sh_utils *sh,
		app_event_wbd_controller_status_changed_t *ctrl_data)
{
	ASSERT(sh && sh->ref_cnt && sh->qosmgmt);

	if (sh->enabled)
		_sh_utils_process_controller_event(sh, ctrl_data);
}

int
sh_utils_process_smart_haul_msg(struct sh_utils *sh, int cmd, char *data, int len)
{
	int ret = BCME_OK;

	ASSERT(sh && sh->ref_cnt && sh->qosmgmt);

	if (sh->enabled)
		ret = _sh_utils_process_smart_haul_msg(sh, cmd, data, len);

	return ret;
}

#endif /* BCM_QOSMGMT_MULTIAP */

bool
sh_utils_need_reload(struct sh_utils *sh, wl_event_msg_t *msg, uint evt_type, uint reason)
{
	uint8 resp_buf[WLC_IOCTL_MAXLEN];
	char *ifname = msg->ifname;
	uint8 ifidx = msg->ifidx;
	uint8 bsscfg_unit = msg->bsscfgidx;
	wl_mlo_info_t *mi;
	sh_mlo_bss_t *mlo_bss;
	bool bss_found = FALSE;
	bool isup = (reason == WLC_E_IF_BSSCFG_UP);

	ASSERT(evt_type == WLC_E_IF);

	if (sh && (reason != WLC_E_IF_BSSCFG_UP) && (reason != WLC_E_IF_BSSCFG_DOWN)) {
		SH_TRACE("%s WLC_E_IF reason %u not interested\n",
			ifname, reason);
		return FALSE;
	}

	if (!sh) {
		if (reason == WLC_E_IF_ADD) {
			SH_TRACE("%s WLC_E_IF reason ADD, try init from nil sh\n",
				ifname);
			return TRUE;
		}

		if  (!isup) {
			/* no mlo link to bring down */
			SH_TRACE("%s WLC_E_IF reason %u no linkup, skip init\n",
				ifname, reason);
			return FALSE;
		}

		/* try to reload if not yet */
		SH_INFO("%s UP reason %u ifidx %u links %u, null sh, need_reload\n",
			ifname, reason, ifidx, bsscfg_unit);
		return TRUE;
	}

	if (!sh->enabled) {
		SH_TRACE("sh/idls not enabled, skip\n");
		return FALSE;
	}

	mlo_bss = sh->mlo_bss_list;
	for (; mlo_bss; mlo_bss = mlo_bss->next) {
		SH_TRACE("\tmlo_bss: map %s mld_unit %u, links %u, bsscfg %u\n",
			mlo_bss->ifname, mlo_bss->mld_unit, mlo_bss->num_links,
			mlo_bss->bsscfg_unit);
		if (mlo_bss->bsscfg_unit == bsscfg_unit) {
			SH_TRACE("%s found mlo_bss, map %s, mld_unit %u, bsscfg %u\n",
				ifname, mlo_bss->ifname, mlo_bss->mld_unit, bsscfg_unit);
			bss_found = TRUE;
			break;
		}
	}

	SH_TRACE("%s ifidx %u, bsscfg_unit %u, bss_found %u\n",
		ifname, ifidx, bsscfg_unit, bss_found ? 1 : 0);

	if (isup) {
		mi = sh_utils_get_mlo_info_v1(sh, ifname, resp_buf, sizeof(resp_buf));
		if (!mi) {
			SH_TRACE("%s (ifidx %u, bsscfg %u) not mlo\n", ifname, ifidx,
				bsscfg_unit);
			return FALSE;
		}

		SH_TRACE("%s mlo info valid\n", ifname);
		if (mi->num_links < 2) {
			SH_TRACE("%s (ifidx %u, bsscfg %u) only %u links\n", ifname, ifidx,
				bsscfg_unit, mi->num_links);
			return FALSE;
		}

		if (!mi->mlo_active) {
			SH_TRACE("%s (ifidx %u, bsscfg %u) not all link up\n",
				ifname, ifidx, bsscfg_unit);
			return FALSE;
		}

		/* if this is the first link, reloading is necessary
		 * if this is a new link added to the same mlo_bss, the num_links must have
		 * changed, which also makes reloading necessary
		 */
		if (bss_found) {
			SH_TRACE("%s added to mlo_bss map %s\n", ifname, mlo_bss->ifname);
		}

		SH_INFO("%s UP ifidx %u links %u, mld_unit %u bsscfg %u, need_reload\n",
			ifname, ifidx, mi->num_links, mi->mld_unit, bsscfg_unit);
		return TRUE;
	}

	/* mlo_info is no longer available after BSSCFG_DOWN, so hard to tell legacy from mlo
	 * bsscfg, so as long as there is an existing STR mlo_bss with the same bsscfg, just
	 * trigger a reload which will re-enumerate all STR mlo bsses.
	 */
	if (bss_found) {
		SH_INFO("%s DN/CH ifidx %u links %u, mld_unit %u bsscfg %u, need_reload\n",
			ifname, ifidx, mlo_bss->num_links, mlo_bss->mld_unit, bsscfg_unit);
		return TRUE;
	}

	SH_TRACE("%s DN (%u) skip reload\n", ifname, reason);
	return FALSE;
}

int
sh_utils_restart(struct sh_utils *sh, char *resp_buf, uint resp_size)
{
	int resp_len = 0;

	ASSERT(sh && sh->ref_cnt && sh->qosmgmt);

	if (!sh->enabled)
		return resp_len;

	if (sh->stopped) {
		sh_dev_info_t *dev;
		sh_root_info_t *root;

		sh->stopped = FALSE;
		SH_RESP("SH restarted\n");

		if (!sh->is_root)
			return resp_len;

		root = &sh->root;
		for (dev = root->devs; dev; dev = dev->next)
			dev->stats_cycle = root->cycle_cnt;
	}

	return resp_len;
}

int
sh_utils_stop(struct sh_utils *sh, char *resp_buf, uint resp_size)
{
	int resp_len = 0;

	ASSERT(sh && sh->ref_cnt && sh->qosmgmt);

	if (!sh->enabled)
		return resp_len;

	if (!sh->stopped) {
		sh_reset_tidmap();	/* TBD: make sure m-rptr support */
		/* TBD: also reset stats valid flags */
		sh->stopped = TRUE;
		SH_RESP("SH stopped\n");
	}

	return resp_len;
}

void
sh_utils_deinit(struct sh_utils *sh)
{
	sh_root_info_t *root;

	ASSERT(sh->ref_cnt && sh->qosmgmt);

	if (!sh->enabled)
		goto exit;

	if (!sh->is_root)
		goto exit;

	root = &sh->root;
	sh_algo_deinit();

	while (root->devs)
		/* remove & free the head of devs list */
		sh_root_destruct_dev(root, root->devs);

exit:
	if (sh->cap_resp_timer_on)
		sh_utils_cancel_timer(sh, sh_utils_cap_resp_timer_cb);

	/* both root and agents may have a timer running, cancel it */
	if (sh->stats_timer_on)
		sh_utils_cancel_timer(sh, sh_utils_stats_timer_cb);

	if (sh->is_root && sh->root.algo_timer_on)
		sh_utils_cancel_timer(sh, sh_utils_algo_timer_cb);

	/* other context should check enabled first, thenn decrement their ref_cnt */
	sh->enabled = FALSE;
	sh->inited = FALSE;
	sh_utils_ref_dec(sh);
}

static int
sh_agent_init(sh_agent_info_t *agent)
{
	struct sh_utils *sh = agent->sh;
	sh_dev_info_t *dev = &agent->dev;

	ASSERT(sh->enabled && !sh->stats_timer_on && !sh->is_root);

	dev->flags = SH_MLO_FLAG_RPTR;

	/* TBD: add timing sync with root ap */
	/* TBD: start collect local stats? */
	return BCME_OK;
}

static int
sh_tidmap_set_cb(void *arg, sh_tidmap_t *tm)
{
	return 0;
}

static int
sh_root_upon_reload(sh_root_info_t *root)
{
	struct ether_addr *root_almac;
	qm_maclist_t *maclist;
	int max_count = QOSMGMT_BUFSIZE_4K / sizeof(struct qm_ifinfo);
	int maclist_size = max_count * sizeof(struct qm_ifinfo);
	int idx, ret = BCME_OK;

	if (!(maclist = MALLOCZ(maclist_size))) {
		SH_ERROR("mem low for maclist\n");
		return BCME_NOMEM;
	}

	maclist->count = max_count;
	ret = qosmgmt_mesh_get_agent_list(maclist);
	if (ret != BCME_OK) {
		SH_ERROR("get_agent_list err=%d\n", ret);
		MFREE(maclist);
		return ret;
	}

	root_almac = sh_root_get_root_almac(root);
	for (idx = 0; idx < maclist->count; idx++) {
		if (!eacmp(&maclist->ifinfo[idx].ea, root_almac)) {
			SH_TRACE("skip root itself ALMAC " MACF "\n",
				ETHERP_TO_MACF(root_almac));
			continue;
		}

		SH_TRACE("reload triggered agent add for " MACF "\n",
			ETHERP_TO_MACF(&maclist->ifinfo[idx].ea));
		sh_root_process_dev_event(root, &maclist->ifinfo[idx].ea,
			TRUE /* is_agent */, TRUE /* is_add */);
	}

	MFREE(maclist);
	return ret;
}

static int
sh_root_init(sh_root_info_t *root)
{
	struct sh_utils *sh = root->sh;
	int ret = BCME_OK;

	ASSERT(sh->enabled && !sh->stats_timer_on);

	/* initialize algo */
	ret = sh_algo_init(sh, sh_tidmap_set_cb);	/* TBD: clean up later */
	if (ret != BCME_OK) {
		SH_ERROR("failed to init the algo, err=%d\n", ret);
		goto exit;
	}
	root->algo_info = sh_algo_info_get();
	ASSERT(root->algo_info);	/* otherwise algo init have failed */
	ASSERT(root->local_dev.mlo_bss);

	/* notify algo the local root ap dev */
	ret = sh_add_mlo(SH_IDX_ROOTAP, &sh->local_dev->mlo_info,
			sh->local_dev->mlo_bss->ifname, SH_MLO_FLAG_NONE);
	if (ret != BCME_OK) {
		SH_ERROR("failed to add the root ap local dev, err=%d\n", ret);
		sh_algo_deinit();
		goto exit;
	}

	/* start the stats timer if all goes well */
	sh->cycle_ms = root->algo_info->cycle_ms;
	ret = sh_utils_schedule_timer(sh, sh_utils_stats_timer_cb, sh->cycle_ms, TRUE);
	if (ret != BCME_OK) {
		/* error msg already printed in the util func */
		sh_algo_deinit();
		goto exit;
	}

exit:
	if (ret == BCME_OK)
		SH_INFO("root init done\n");
	else
		SH_ERROR("root init failed, err %d\n", ret);

	return ret;
}

int
sh_utils_init(qosmgmt_t *qosmgmt, char *if_buf, bool reload)
{
	struct sh_utils *sh;
	char *nvram_str;
	int ret = BCME_OK;
	bool is_root, is_agent, is_mesh = TRUE;
	bool is_primary_ap = FALSE;

	ASSERT(qosmgmt && !qosmgmt->sh);

	/* only handle the case of either root AP or an agent */
	is_root = IS_MESH_ROOT(qosmgmt->multiap_mode);
	is_agent = IS_MESH_REPEATER(qosmgmt->multiap_mode);
	ASSERT(!(is_root && is_agent));
	if (!is_root && !is_agent) {
		is_mesh = FALSE;

		/* maybe it is a standalone AP, the local mlo mode will tell */
		SH_INFO("not a mesh AP, could be a standalone root\n");
		is_root = TRUE;
	}

	sh = MALLOCZ(sizeof(*sh));
	if (!sh) {
		SH_ERROR("mem low\n");
		return BCME_NOMEM;
	}

	bzero(sh, sizeof(*sh));
	nvram_str = nvram_get("smart_haul_enable");
	sh->enabled = nvram_str ? strtoul(nvram_str, NULL, 0) : 1;
	sh->qosmgmt = qosmgmt;
	qosmgmt->sh = sh;
	sh->is_root = is_root;
	sh->ref_cnt = 1;

	if (!sh->enabled)
		goto exit;

#ifdef QM_LOG_FILE
	if (qm_log_file_name) {
		SH_PRINT("Smarthaul/iDLS shares log file %s\n", qm_log_file_name);
	} else {
		char *nvram_str;

		nvram_str = nvram_get("sh_log_enable");
		if (nvram_str && strtoul(nvram_str, NULL, 0)) {
			FILE *file;
			const char *fname = "/tmp/sh_idls.log";

			file = fopen(fname, reload ? "a" : "w");
			if (file) {
				SH_PRINT("Smarthaul/iDLS log file at %s\n", fname);
				fprintf(file, "Smarthaul/iDLS log file\n\n");
				qm_log_file_name = fname;
				fclose(file);
			}
		}
	}
#endif /* QM_LOG_FILE */

	nvram_str = nvram_get("smart_haul_stop");
	sh->stopped = nvram_str ? strtoul(nvram_str, NULL, 0) : 0;
	SH_TRACE("smarthaul %s stats\n", sh->stopped ? "stops" : "starts");

	sh->local_dev = sh->is_root ? &sh->root.local_dev : &sh->agent.dev;
	ret = sh_utils_get_local_mlo_info(sh, if_buf);
	if (ret != BCME_OK) {
		SH_INFO("not a mlo device \n");
		goto exit;
	}

	/* Assume only mesh repeater or WET STA has primary interface a STA */
	is_primary_ap = sh_utils_is_primary_ap(sh);

	if (sh->is_root) {
		sh->root.sh = sh;
		if (!is_mesh) {
			if (!is_primary_ap) {
				SH_ERROR("primary intf is not AP, set standalone, skip\n");
				/* Fall through and keep SH/iDLS on for WET */
				sh->is_root = FALSE;
				goto exit;
			}

			SH_INFO("standalone ap, continue sh_init as smarthaul/idls root\n");
		}
		ret = sh_root_init(&sh->root);
	} else {
		sh->agent.sh = sh;
		ret = sh_agent_init(&sh->agent);
	}

exit:
	SH_INFO("Smarthaul %s is %s, pref ver %u\n", sh->is_root ? "root"
			: (is_agent ? "agent" : "standalone WET or DWDS"),
			sh->enabled && (ret == BCME_OK) ? "enabled" : "not enabled",
			SH_ROOT_CAP_QUERY_PREF_VER);
	if (ret != BCME_OK)
		sh_utils_deinit(sh);
	else {
		sh->inited = TRUE;
		if (reload && sh->is_root) {
			sh_root_upon_reload(&sh->root);
		}
	}

	ASSERT(sizeof(chanspec_t) == sizeof(uint16));
	return ret;
}

void
sh_utils_config_sh_enab(qosmgmt_t *qosmgmt, int enab)
{
	if (qosmgmt->sh) {
		qosmgmt->sh->enabled = enab;
	} else {
		enab = 0;
	}
	SH_INFO("Smart haul %sabled\n", enab ? "en" : "dis");
}
