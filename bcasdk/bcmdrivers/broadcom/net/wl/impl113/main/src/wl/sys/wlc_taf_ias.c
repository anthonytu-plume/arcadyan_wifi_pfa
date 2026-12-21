/*
 * wlc_taf_ias.c
 *
 * This file implements the WL driver infrastructure for the TAF module.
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
 * $Id: wlc_taf_ias.c 879746 2026-09-30 03:49:49Z $
 *
 */
/*
 * Include files.
 */

#define TAF_MODULE
#include <wlc_taf_cmn.h>

#ifdef WLTAF_IAS
#define TAF_IAS_MODULE
#include <wlc_taf_priv_ias.h>

#include <wlc_puqmgr.h>
#include <wlc_apps.h>
#include <wlc_twt.h>
#if TAF_ENABLE_UL
#include <wlc_txtime.h>
#endif

#ifdef WL_BMPTSC
#include <bcmhme.h>
#include <hndbmp.h>
#endif

#if defined(WL_SBFNIC)
#include <wlc_sbf_nic.h>
#endif /* WL_SBFNIC */

const unsigned IAS_IMMED_VALUE = 24000;		// Immed value when not using SPP, or BA256 disabled
const unsigned IAS_IMMED_VALUE_SPP_BA256 = 105000; // Immed value when using SPP and BA256 enabled

#define TAF_AGG_WAIT_DEF 10	/* default aggp_wait time in milliseconds */

/*
 * Static function definitions, local to this compilation unit.
 */
static void* BCMATTACHFN(taf_ias_method_attach)(wlc_taf_info_t *taf_info, taf_scheduler_kind type);
static int   BCMATTACHFN(taf_ias_method_detach)(void* context);

static void taf_ias_up(void* context);
static void taf_ias_down(void* context);
static taf_list_t ** taf_ias_get_list_head_ptr(void * context);
static uint32 taf_ias_get_flow_size(void * context);

static int  taf_ias_dump(void *handle, struct bcmstrbuf *b);
static bool taf_ias_rate_override(void* handle, ratespec_t rspec, wlcband_t *band);

static bool taf_ias_link_state(void *handle, taf_scb_cubby_t* scb_taf, int tid,
	taf_source_type_t s_idx, taf_link_state_t state);
static int taf_ias_scb_state(void *handle, taf_scb_cubby_t* scb_taf, taf_source_type_t s_idx,
	void* update, taf_scb_state_t state);

static bool taf_ias_tx_status(void * handle, taf_scb_cubby_t* scb_taf, int tid, void * p,
	taf_txpkt_state_t status);

static int taf_ias_iovar(void *handle, taf_scb_cubby_t * scb_taf, const char* cmd,
	wl_taf_define_t* result, struct bcmstrbuf* b);

static int32 taf_ias_sched_state(void *, taf_scb_cubby_t *, int tid, int count,
	taf_source_type_t s_idx, taf_sched_state_t);

static int taf_ias_traffic_stats(void *, taf_scb_cubby_t *, int, taf_traffic_stats_t *);

static int taf_ias_group_sched_upd(wlc_taf_info_t *taf_info,
	taf_sched_trig_type_t taf_sched_trig_type);

static bool BCMFASTPATH taf_ias_traffic_lost(taf_method_info_t* method, taf_scb_cubby_t* scb_taf,
	int tid, uint32 units, uint8 index, bool important, bool hpp_only, bool remote,
	taf_list_type_t type);

static void taf_ias_unified_reset(taf_method_info_t* method);

static int taf_ias_group_dump(void *handle, struct bcmstrbuf *b);

static int taf_ias_group_iovar(void *handle, taf_scb_cubby_t * scb_taf, const char* cmd,
	wl_taf_define_t* result, struct bcmstrbuf* b);

static bool taf_ias_group_retrig(wlc_taf_info_t* taf_info);
#if TAF_ENABLE_MU_TX
static bool taf_ias_group_mu_admit(wlc_taf_info_t* taf_info, int count);
#endif

static void taf_ias_rate_to_units(wlc_taf_info_t *taf_info, taf_scb_cubby_t* scb_taf, uint32 tech);

static int taf_ias_set_source(taf_method_info_t* method, taf_scb_cubby_t* scb_taf,
	taf_source_type_t s_idx, bool set);

static bool BCMFASTPATH
taf_ias_sched_update(taf_method_info_t *method, taf_schedule_state_t op_state,
	taf_scb_cubby_t *scb_taf, int tid, taf_ias_uni_state_t *uni_state,
	taf_release_context_t *context, taf_list_type_t type);

static void BCMFASTPATH
taf_ias_score_update(taf_method_info_t *method, taf_scb_cubby_t *scb_taf, int tid,
	taf_schedule_state_t op_state, uint32 real_units, uint32 pend_units,
	taf_list_type_t type, bool tab);

static bool BCMFASTPATH taf_ias_rel_first(taf_method_info_t *method, taf_scb_cubby_t *scb_taf,
		int tid, taf_schedule_state_t op_state, taf_list_type_t type, bool tab);
#if TAF_ENABLE_SQS_PULL && TAF_LOGL2
static bool taf_ias_data_block(taf_method_info_t *method);
#endif

static bool taf_ias_scb_data_block(taf_scb_cubby_t* scb_taf);

static bool BCMFASTPATH
taf_get_rate(wlc_taf_info_t *taf_info, taf_scb_cubby_t* scb_taf, taf_rspec_index_t rindex,
	taf_rate *result);

static uint32 taf_ias_dltraffic_wait(taf_method_info_t* method, struct scb* scb, int tid,
	taf_traffic_active_t* result);

#if TAF_ENABLE_HIGHPRIO
static int taf_ias_sched_highp(void* handle, taf_scb_cubby_t *scb_taf, int tid,
	taf_list_type_t type);
static int taf_ias_notify_highp(void *handle, taf_scb_cubby_t *scb_taf, int tid,
	taf_source_type_t s_idx);
#endif /* TAF_ENABLE_HIGHPRIO */

#if TAF_ENABLE_RX_MON
static bool taf_ias_rx_status(void * handle, taf_scb_cubby_t* scb_taf, int tid, int count,
	void * data, taf_rxpkt_state_t status);
static void taf_ias_rx_mon_clear(taf_method_info_t* method,
	taf_ias_sched_rel_stats_t* rel_stats,
	taf_ias_scb_rx_stats_t* rx_stats,
	uint32 now_time);
#endif /* TAF_ENABLE_RX_MON */

#ifdef TAF_PKTQ_LOG
static uint32 taf_ias_dpstats_dump(void * handle, taf_scb_cubby_t* scb_taf,
	mac_log_counters_t* mac_log, bool clear, uint64 systime, uint32 prec_mask);
#endif

#if TAF_ENABLE_SQS_PULL
static int32 taf_iasm_sched_state(void *, taf_scb_cubby_t *, int tid, int count,
	taf_source_type_t s_idx, taf_sched_state_t);
#endif /* TAF_ENABLE_SQS_PULL */

#if TAF_ENABLE_DELEGATE
static taf_traffic_site_t taf_ias_get_site(taf_scb_cubby_t *scb_taf, int tid)
{
	wlc_taf_info_t * taf_info = scb_taf->method->taf_info;

	if (TAB_ENABLED(taf_info) && TAF_IS_MLO(scb_taf)) {
		wlc_info_t* wlc = TAF_WLCT(taf_info);

		if (WLC_IS_MLC_AAP(wlc)) {
			return TAF_SITE_REMOTE;
		}
	}

	return TAF_SITE_LOCAL;
}
#else
#define taf_ias_get_site(_cub, _tid)    TAF_SITE_LOCAL
#endif /* TAF_ENABLE_DELEGATE */

#if TAF_ENABLE_TAB
static void taf_ias_tab_cleanup(wlc_taf_info_t* taf_info, taf_scb_cubby_t *scb_taf,
	int tid, bool l1, bool l2, const char* reason);
#endif

#define TAF_SITE_IS_LOCAL(_cub, _tid)    (taf_ias_get_site((_cub), (_tid)) == TAF_SITE_LOCAL)

#if TAF_ENABLE_TAB || TAF_ENABLE_SQS_PULL
static bool BCMFASTPATH taf_ias_fifo_is_full(taf_scb_cubby_t *scb_taf, int tid,
	taf_ias_group_info_t* ias_info, taf_list_type_t type)
{
	bool is_full = FALSE;
#ifdef BCMHWA
	wlc_taf_info_t * taf_info = ias_info->taf_info;
	taf_ias_sched_data_t * ias_sched = TAF_IAS_TID_STATE(scb_taf, tid);

	TAF_ASSERT(ias_sched);

	is_full = ias_sched->release_config[type].curtailed;

	if (!is_full && TAF_IAS_OPT(ias_info, OUTPUT_FULL) &&
		((TAB_ENABLED(taf_info) && !taf_info->puq_avail_check) || taf_info->cont_rel)) {

		uint32 aggsf = TAF_GET_AGG(ias_sched->aggsf[TAF_SITE_LOCAL]);
		uint16 space_remaining =
			wlc_scb_txfifo_avail_mpdu_space(TAF_WLCT(taf_info),
				scb_taf->scb, tid, aggsf, taf_info->puq_avail_check);

		is_full = space_remaining < (TAF_VIRTUAL_CHUNK_SIZE / aggsf);

		if (is_full) {
			WL_TAFC(scb_taf, "tid %u, not enough space remaining %u\n",
				tid, space_remaining);
			ias_sched->release_config[type].curtailed = 1;
		} else {
			WL_TAFCN(scb_taf, "tid %u, remaining %u\n", tid, space_remaining);
		}
	}
#endif /* BCMHWA */
	return is_full;
}
#endif /*  TAF_ENABLE_TAB || TAF_ENABLE_SQS_PULL */

#if TAF_ENABLE_TAB
/*
 * this is tracking the low-watermark (minimum) level 2 traffic availability;
 * in TAB design, with oversubscribed traffic, level 2 (PUQ) traffic availability should not
 * drop to zero and so we have interest to monitor this and debug in case it does fall to zero
 */
static void BCMFASTPATH taf_ias_min_level2(taf_scb_cubby_t * scb_taf, int tid)
{
	taf_ias_sched_data_t * ias_sched = TAF_IAS_TID_STATE(scb_taf, tid);
	uint16 inflight = TAF_SCB_PKTS_IN_FLT(scb_taf, tid);

	if (!TAF_FLOW_LOCAL(scb_taf)) {
		return;
	}
#if defined(BCMHWA)
	if (ias_sched && inflight == 0) {
		wlc_taf_info_t* taf_info = scb_taf->method->taf_info;

		uint16 space_remaining =
			wlc_scb_txfifo_avail_mpdu_space(TAF_WLCT(taf_info),
				scb_taf->scb, tid, TAF_GET_AGG(ias_sched->aggsf[TAF_SITE_LOCAL]),
				taf_info->puq_avail_check);

		if (space_remaining != ias_sched->output_depth) {
			WL_TAFC(scb_taf, "tid %u o/p depth %u --> %u\n",
				tid, ias_sched->output_depth, space_remaining);
			ias_sched->output_depth = space_remaining;
		}
	}
#endif

	if (ias_sched && inflight < ias_sched->last_inflight) {
		ias_sched->last_inflight = 0;
	}

	if (!scb_taf->info.inoperative && ias_sched && !ias_sched->puq_clearing) {
		if (inflight < ias_sched->min_l2) {

			ias_sched->min_l2 = inflight;

			if (inflight == 0) {
#ifdef TAF_DEBUG_VERBOSE
				taf_method_info_t * method = scb_taf->method;

				if ((ias_cfg(method).dump_empty & (1 << tid)) != 0) {
					wlc_taf_info_t * taf_info = method->taf_info;

					WL_TAF_SET_DUMP(taf_info);

					ias_cfg(method).dump_empty &= ~(1 << tid);
					if ((ias_cfg(method).dump_empty_assert & (1 << tid)) != 0) {
						taf_info->trace.assert_after_dump = TRUE;
					}
				}
#endif
				WL_TAFC(scb_taf, "tid %u inflight 0!\n", tid);
			}
		}
	} else if (ias_sched && inflight == 0) {
		if (ias_sched->puq_clearing && ias_sched->puq_clear_short_timestamp) {

			uint32 clearing_elapsed =
				TAF_SHORT_NOWTIME_ELAPSED(ias_sched->puq_clear_short_timestamp,
				taf_timestamp(scb_taf->method->taf_info));

			if (clearing_elapsed > 100000) {
				/* Puq clearing took more than 100 ms */
				WL_TAFERR_DUMP(TAF_WLCM(scb_taf->method),
					MACF" tid %u puq clearing took %uus\n",
					TAF_ETHERC(scb_taf), tid, clearing_elapsed);
			}
		}
		ias_sched->puq_clearing = 0;
		ias_sched->puq_clear_short_timestamp = 0;
	}
}
#endif /* TAF_ENABLE_TAB */

#if TAF_ENABLE_UL
static uint32 BCMFASTPATH taf_ias_ul_Kbits_phy(taf_scb_cubby_t * scb_taf)
{
	taf_tech_type_t tech = TAF_TECH_IS_UL_MIMO(scb_taf) ?
		TAF_TECH_UL_HEMUMIMO : TAF_TECH_UL_HEOFDMA;
	taf_rspec_index_t rindex = taf_ias_get_rindex(scb_taf, TAF_TYPE_UL, tech);
	ratespec_t ratespec = 0;

	TAF_ASSERT(rindex < TAF_NUM_RATES);

	if (TAF_RIDX_NO_RSPEC(rindex)) {
		return scb_taf->info.scb_stats.global.rdata.rate[rindex].rate;
	} else {
		ratespec = scb_taf->info.scb_stats.global.rdata.rate[rindex].rspec;
	}
	if (ratespec == 0) {
		taf_rate result;
		if (taf_get_rate(scb_taf->method->taf_info, scb_taf, rindex, &result)) {
			scb_taf->info.scb_stats.global.rdata.rate[rindex].rspec =
				ratespec = result.rspec;
			scb_taf->info.scb_stats.global.rdata.rate[rindex].rate =
				wf_rspec_to_rate(ratespec);
		}
	}
	if (ratespec != 0) {
		return scb_taf->info.scb_stats.global.rdata.rate[rindex].rate;
	}
	return 0;
}
#endif /* TAF_ENABLE_UL */

const taf_scheduler_def_t taf_ias_scheduler =
{
	taf_ias_method_attach,
	taf_ias_method_detach,
	taf_ias_up,
	taf_ias_down,
	taf_ias_get_list_head_ptr,
	taf_ias_get_flow_size
};

/* scoring weights according AC (via tid), normalised to 256;
 * lower score gives higher air access ratio
 */
static uint8 taf_tid_score_weights[NUMPRIO] = {
	 80,	/* 0	AC_BE	Best Effort */
	 80,	/* 1	AC_BK	Background */
	 80,	/* 2	AC_BK	Background */
	 80,	/* 3	AC_BE	Best Effort */
	 80,	/* 4	AC_VI	Video */
	 80,	/* 5	AC_VI	Video */
	 80,	/* 6	AC_VO	Voice */
	 80	/* 7	AC_VO	Voice */
};

#if TAF_ENABLE_MU_TX
static uint16 taf_mu_pair[TAF_MAX_MU] = {
	0,
	360,  /* 2 */
	360,  /* 3 */
	360,  /* 4 */
	360,  /* 5 */
	360,  /* 6 */
	360,  /* 7 */
	360   /* 8 */
};

#ifdef WLSPP
#define TAF_MU_MIMO_REL_DEFAULT TAF_TIME_HIGH_DEFAULT
#else
#define TAF_MU_MIMO_REL_DEFAULT 5000
#endif

/* mu_mimo release limit table for core_rev >= 132 */
static uint16 taf_mu_mimo_rel_limit[TAF_MAX_MU_MIMO] = {
	TAF_TIME_HIGH_DEFAULT,
	TAF_MU_MIMO_REL_DEFAULT, /* 2 */
	TAF_MU_MIMO_REL_DEFAULT, /* 3 */
	TAF_MU_MIMO_REL_DEFAULT, /* 4 */
	TAF_MU_MIMO_REL_DEFAULT,  /* 5 */
#if TAF_MAX_MU_MIMO > 5
	TAF_MU_MIMO_REL_DEFAULT,  /* 6 */
	TAF_MU_MIMO_REL_DEFAULT,  /* 7 */
	TAF_MU_MIMO_REL_DEFAULT,  /* 8 */
#endif
};

static uint16 taf_dl_ofdma_rel_limit[TAF_MAX_MU_OFDMA] = {
	TAF_TIME_HIGH_DEFAULT,      /* 1 */
	TAF_TIME_HIGH_DEFAULT,      /* 2 */
	TAF_TIME_HIGH_DEFAULT,      /* 3 */
	TAF_TIME_HIGH_DEFAULT,      /* 4 */
	TAF_TIME_HIGH_DEFAULT,      /* 5 */
	TAF_TIME_HIGH_DEFAULT,      /* 6 */
	TAF_TIME_HIGH_DEFAULT,      /* 7 */
	TAF_TIME_HIGH_DEFAULT       /* 8 */
};
#if TAF_ENABLE_UL
static uint16 taf_ul_ofdma_rel_limit[TAF_MAX_MU_OFDMA] = {
	5300,      /* 1 */
	5300 / 2,  /* 2 */
	4200 / 3,  /* 3 */
	5300 / 4,  /* 4 */
	5300 / 6,  /* 5 */
	5300 / 6,  /* 6 */
	5300 / 8,  /* 7 */
	5300 / 8,  /* 8 */
};
#endif /* TAF_ENABLE_UL */
#endif /* TAF_ENABLE_MU_TX */

#if TAF_ENABLE_MLO_V1
#define MAX_MLO_MU_USERS     4
static taf_rspec_index_t taf_mlo_link_to_rindex[WLC_MAX_MLO_LINKS] = {
	TAF_RSPEC_MLO_MAP,
	TAF_RSPEC_MLO_AAP0,
	TAF_RSPEC_MLO_AAP1,
#if (WLC_MAX_MLO_LINKS > 3)
	TAF_RSPEC_MLO_AAP2
#endif /* WLC_MAX_MLO_LINKS */
};
static uint8 taf_mlo_rindex_to_link[WLC_MAX_MLO_LINKS] = {
	MLO_MAP_LINKID,
	MLO_AAP0_LINKID,
	MLO_AAP1_LINKID,
#if (WLC_MAX_MLO_LINKS > 3)
	MLO_AAP2_LINKID,
#endif /* WLC_MAX_MLO_LINKS */
};
#endif /* TAF_ENABLE_MLO_V1 */

static taf_ias_sched_data_t* BCMFASTPATH
taf_ias_sched_valid(taf_scb_cubby_t *scb_taf, taf_list_type_t type, int tid);

#if TAF_ENABLE_SQS_PULL && defined(WLSPP)
static int32 BCMFASTPATH taf_ias_flow_complete(taf_method_info_t *method, taf_scb_cubby_t * scb_taf,
	int tid, taf_instance_id_t instance, taf_list_type_t type)
{
	uint8 sources[] = {
		TAF_SOURCE_AMPDU,
#if TAF_ENABLE_NAR
		TAF_SOURCE_NAR
#endif
	};
	taf_source_type_t s_idx;
	wlc_taf_info_t* taf_info;
	taf_ias_sched_data_t* ias_sched = TAF_IAS_TID_STATE(scb_taf, tid);
	uint32 relinquish_count = 0;
	int index;

	TAF_ASSERT(ias_sched);

	if (!TAF_OPT(method, RELINQUISH) || !TAF_TYPE_IS_DL(type)) {
		return 0;
	}
	if (instance == TAF_INSTANCE_ID_LOCAL) {
		ias_sched->release_config[type].completed = 1;
	}
#if TAF_ENABLE_DELEGATE
	else {
		TAF_ASSERT(TAB_ENABLED(method->taf_info) && TAF_IS_MLO(scb_taf));

		scb_taf->info.relinque_req[instance] &= ~(1 << tid);
	}
#endif

	if (scb_taf->info.relinquished[instance] & (1 << tid)) {
		if (instance == TAF_INSTANCE_ID_LOCAL) {
			WL_TAFM2(method, MACF" tid %u instance %d already relinquished\n",
				TAF_ETHERC(scb_taf), tid, instance);
		}
		return 0;
	}

	taf_info = method->taf_info;

	if (scb_taf->info.pkt_pull[instance].request[tid] > 0) {
		/* pull cycle is over for this flow */
		WL_TAFC(scb_taf, "zeroing instance %d outstanding pull %d\n",
			instance, scb_taf->info.pkt_pull[instance].request[tid]);
		taf_pkt_pull_upd(taf_info, scb_taf, tid,
			scb_taf->info.pkt_pull[instance].request[tid], instance);
	}

	for (index = 0; index < ARRAYSIZE(sources); index ++) {
		uint16 (*pktqlen_fn) (void *, void *, void *, uint32, uint16*, uint8*);
		uint16 (*relinquish_fn) (void *, void *, void *, uint32);
		uint16 pktq_len;
		void* srch;

		s_idx = (taf_source_type_t)sources[index];
		TAF_ASSERT(TAF_SOURCE_IS_AMPDU(s_idx) || TAF_SOURCE_IS_NAR(s_idx));
		TAF_ASSERT(TAF_SOURCE_IS_LOCAL(s_idx));

		if (!TAF_IAS_SOURCE_ENABLED(ias_sched, s_idx) ||
			!(relinquish_fn = taf_info->funcs[s_idx].relinquish_fn) ||
			!(pktqlen_fn = taf_info->funcs[s_idx].pktqlen_fn)) {
			continue;
		}

		pktq_len = pktqlen_fn((srch = TAF_GET_SRC_HANDLE(taf_info, s_idx)),
			ias_sched->handle[s_idx].scbh, ias_sched->handle[s_idx].tidh,
			TAF_IAS_NOWTIME(method), &TAF_IAS_PKT_SIZE(ias_sched, TAF_TYPE_DL),
		        &ias_sched->aggsf[TAF_SOURCE_SITE(s_idx)]);

		if (pktq_len == 0) {
			WL_TAFM2(method, MACF" tid %u instance %d done, %s has no excess "
				"packets\n",
				TAF_ETHERC(scb_taf), tid, instance, TAF_SOURCE_NAME(s_idx));
			continue;
		}

		relinquish_count = relinquish_fn(srch,
			ias_sched->handle[s_idx].scbh, ias_sched->handle[s_idx].tidh,
			MIN(pktq_len, scb_taf->info.last_pkt_pull_dequeue[instance]));

		WL_TAFM1(method, MACF" tid %u instance %d done, %s has %u packets (%u in chunk), "
			"relinquished %u\n",
			TAF_ETHERC(scb_taf), tid, instance, TAF_SOURCE_NAME(s_idx), pktq_len,
			scb_taf->info.last_pkt_pull_dequeue[instance],
			relinquish_count);

		if (relinquish_count) {
#if defined(TAF_DBG) && defined(WLSPP)
			taf_ias_uni_state_t *uni_state = taf_get_uni_state(taf_info);
			if (uni_state) {
				uni_state->debug.relinquished += relinquish_count;
			}
#endif /* defined(TAF_DBG) && defined(WLSPP) */
			break;
		}
	}
	scb_taf->info.relinquished[instance] |= (1 << tid);
	scb_taf->info.last_pkt_pull_dequeue[instance] = 0;

	return relinquish_count;
}
#endif /* TAF_ENABLE_SQS_PULL && WLSPP */

static void BCMFASTPATH taf_ias_list_recombine_sort(taf_method_info_t *method)
{
	TAF_ASSERT(method->ordering == TAF_LIST_SCORE_MINIMUM);
	WL_TAFM2(method, "recombine active to main list and full sort\n");

	wlc_taf_list_append(&method->list, method->active_list);
	method->active_list = NULL;
	wlc_taf_sort_list(method->taf_info, &method->list,
			method->ordering, TAF_IAS_NOWTIME(method));
}

static taf_list_t ** taf_ias_get_list_head_ptr(void * context)
{
	taf_method_info_t *method = (taf_method_info_t *) context;

	if (method->active_list && method->ordering == TAF_LIST_SCORE_MINIMUM) {
		taf_ias_list_recombine_sort(method);
	}
	return &method->list;
}

static taf_list_t * taf_ias_get_list_head(taf_method_info_t * method)
{
	return *taf_ias_get_list_head_ptr(method);
}

static uint32 taf_ias_get_flow_size(void * context)
{
	taf_method_info_t *method = (taf_method_info_t *) context;

	if (method) {
		return sizeof(taf_ias_sched_data_t);
	}
	return 0;
}

static bool BCMFASTPATH taf_ias_nar_traffic(taf_scb_cubby_t * scb_taf, int tid,
	taf_source_type_t s_idx)
{
#if TAF_ENABLE_NAR
	bool is_nar = TAF_SOURCE_IS_NAR(s_idx);
	taf_link_state_t state;

#if TAF_ENABLE_DELEGATE
	if (!is_nar &&
		(TAF_SOURCE_IS_REMOTE(s_idx) ||
		taf_ias_get_site(scb_taf, tid) == TAF_SITE_REMOTE)) {

		return !taf_is_ba_on_for_tid(scb_taf, tid);
	}
#endif /* TAF_ENABLE_DELEGATE */

	if (!is_nar && TAF_SOURCE_IS_DL(s_idx) && !TAF_SOURCE_IS_AMPDU(s_idx) &&
		(state = scb_taf->info.linkstate[TAF_SOURCE_AMPDU][tid]) != TAF_LINKSTATE_ACTIVE) {

		is_nar = TRUE;
	}
	if (is_nar &&
		(state = scb_taf->info.linkstate[TAF_SOURCE_NAR][tid]) != TAF_LINKSTATE_ACTIVE) {
		WL_TAFM2(scb_taf->method, MACF" tid %u is_nar with link state %s\n",
			TAF_ETHERC(scb_taf), tid, TAF_LINK_STATE_TXT(state));

		taf_ias_set_source(scb_taf->method, scb_taf, TAF_SOURCE_NAR, TRUE);
	}
	return is_nar;
#else
	return FALSE;
#endif /* TAF_ENABLE_NAR */
}

taf_rspec_index_t BCMFASTPATH
taf_ias_get_rindex(taf_scb_cubby_t *scb_taf, taf_list_type_t type, taf_tech_type_t tech)
{
	uint16 ratespec_mask = scb_taf->info.scb_stats.global.rdata.ratespec_mask;
	taf_ias_group_info_t* ias_info = TAF_IAS_METHOD_GROUP_INFO(scb_taf->method);
	taf_ias_sched_data_t *ias_sched = NULL;

	BCM_REFERENCE(ias_info);
	BCM_REFERENCE(ias_sched);

#if TAF_ENABLE_TAB
	if (TAB_ENABLED(scb_taf->method->taf_info) && TAF_TYPE_IS_DL(type)) {
		if (TAF_TECH_IDX_IS_DLMIMO(tech) && (ratespec_mask & (1 << TAF_RSPEC_DL_STATUS)) &&
			TAF_TAB_OPT(ias_info, MURATE_STATUS)) {

			return TAF_RSPEC_DL_STATUS;
		}
		return TAF_RSPEC_SU_DL;
	}
#endif

#if TAF_ENABLE_UL
	if (TAF_TYPE_IS_UL(type)) {
		taf_rspec_index_t ridx = TAF_NUM_RATES;

		if (TAF_TECH_IDX_IS_ULMIMO(tech) && TAF_IAS_OPT(ias_info, ULSTATUS_FORCE_MIMO) &&
			(ratespec_mask & (1 << TAF_RSPEC_UL_STATUS))) {
			return TAF_RSPEC_UL_STATUS;
		}
		if (TAF_TECH_IDX_IS_ULOFDMA(tech) && TAF_IAS_OPT(ias_info, ULSTATUS_FORCE_OFDMA) &&
			(ratespec_mask & (1 << TAF_RSPEC_UL_STATUS))) {
			return TAF_RSPEC_UL_STATUS;
		}
		if (TAF_TECH_IDX_IS_ULMIMO(tech) &&
			(ratespec_mask & (1 << TAF_RSPEC_ULMIMO))) {
			ridx = TAF_RSPEC_ULMIMO;
		} else if (TAF_TECH_IDX_IS_ULOFDMA(tech) &&
			(ratespec_mask & (1 << TAF_RSPEC_ULOFDMA))) {
			ridx = TAF_RSPEC_ULOFDMA;
		}
		if ((ridx < TAF_NUM_RATES) && TAF_IAS_OPT(ias_info, ULSTATUS_LOWER) &&
			(ratespec_mask & (1 << TAF_RSPEC_UL_STATUS)) &&
			((32 *
			scb_taf->info.scb_stats.global.rdata.rate[TAF_RSPEC_UL_STATUS].rate) <
			(31 * scb_taf->info.scb_stats.global.rdata.rate[ridx].rate))) {

			return TAF_RSPEC_UL_STATUS;
		}
		if (ridx < TAF_NUM_RATES) {
			return ridx;
		}
		goto error;
	}
#endif /* TAF_ENABLE_UL */

#if TAF_ENABLE_MU_TX
	if (!scb_taf->info.inoperative && TAF_TECH_IDX_IS_DLMIMO(tech)) {
		if (!TAF_IS_MLO(scb_taf)) {
#if TAF_ENABLE_NSS_ROTN
			ias_sched =
				(taf_ias_sched_data_t*) (TAF_IAS_TID_STATE(scb_taf, 0));

			if (ias_sched && TAF_IAS_OPT(ias_info, NSS_FLAG)) {
				if ((ias_sched->nss_flag == 0) &&
					(ratespec_mask & (1 << TAF_RSPEC_MU_DL_NSS1))) {
					return TAF_RSPEC_MU_DL_NSS1;
				}
				if ((ias_sched->nss_flag == 1) &&
					(ratespec_mask & (1 << TAF_RSPEC_MU_DL_NSS2))) {
					return TAF_RSPEC_MU_DL_NSS2;
				}
			}
#endif

#if TAF_ENABLE_MU_BOOST
			if (ratespec_mask & (1 << TAF_RSPEC_MU_DL_BOOST)) {
				return TAF_RSPEC_MU_DL_BOOST;
			}
#endif
			if (ratespec_mask & (1 << TAF_RSPEC_MU_DL_INSTANT)) {
				return TAF_RSPEC_MU_DL_INSTANT;
			}
		} else {
#if TAF_ENABLE_MLO_V1
			TAF_ASSERT(!TAB_ENABLED(scb_taf->method->taf_info));

			if ((ias_cfg(scb_taf->method).mlo_mu_rate ==
					TAF_MLO_RSPEC_MU_INSTANT) &&
					(ratespec_mask & (1 << TAF_RSPEC_MU_DL_INSTANT))) {
				return TAF_RSPEC_MU_DL_INSTANT;
			}
			if ((ias_cfg(scb_taf->method).mlo_mu_rate ==
					TAF_MLO_RSPEC_SU_INSTANT) &&
					(ratespec_mask & (1 << TAF_RSPEC_SU_DL_INSTANT))) {
				return TAF_RSPEC_SU_DL_INSTANT;
			}

			if (ratespec_mask & (1 << TAF_RSPEC_SU_DL)) {
				return TAF_RSPEC_SU_DL;
			}
#endif /* TAF_ENABLE_MLO_V1 */
		}

		goto error;
	}
	if (!scb_taf->info.inoperative && tech == TAF_TECH_DL_HEOFDMA) {
	}
#endif /* TAF_ENABLE_MU_TX */

#if TAF_ENABLE_MLO_V1
	if (!TAB_ENABLED(scb_taf->method->taf_info) &&
			scb_taf->info.traffic.mlo_sch_info.scheduled) {
		if ((ratespec_mask & (1 << TAF_RSPEC_MLO_MAP)) &&
			(scb_taf->info.mlo_link_info.link_in_use == MLO_MAP_LINKID)) {
			return TAF_RSPEC_MLO_MAP;
		}

		if ((ratespec_mask & (1 << TAF_RSPEC_MLO_AAP0)) &&
			(scb_taf->info.mlo_link_info.link_in_use == MLO_AAP0_LINKID)) {
			return TAF_RSPEC_MLO_AAP0;
		}

		if ((ratespec_mask & (1 << TAF_RSPEC_MLO_AAP1)) &&
			(scb_taf->info.mlo_link_info.link_in_use == MLO_AAP1_LINKID)) {
			return TAF_RSPEC_MLO_AAP1;
		}

#if (WLC_MAX_MLO_LINKS > 3)
		if ((ratespec_mask & (1 << TAF_RSPEC_MLO_AAP2)) &&
			(scb_taf->info.mlo_link_info.link_in_use == MLO_AAP2_LINKID)) {
			return TAF_RSPEC_MLO_AAP2;
		}
#endif /* WLC_MAX_MLO_LINKS */
	}
#endif /* TAF_ENABLE_MLO_V1 */

	if (ratespec_mask & (1 << TAF_RSPEC_SU_DL_INSTANT)) {
		return TAF_RSPEC_SU_DL_INSTANT;
	}

	if (ratespec_mask & (1 << TAF_RSPEC_SU_DL)) {
		return TAF_RSPEC_SU_DL;
	}
	taf_ias_rate_to_units(scb_taf->method->taf_info, scb_taf, TAF_TECH_DL_SU_MASK);
#if TAF_ENABLE_MU_TX
error:
#endif
	if (!TAB_ENABLED(scb_taf->method->taf_info)) {
		WL_TAFERR_DUMP(TAF_WLCC(scb_taf), MACF"%s tech %d, ratemask 0x%x, "
			"tech_en mask 0x%x\n"
#if TAF_ENABLE_NSS_ROTN
			"nss_flag_opt %d, nss_flag %d, "
#endif
#if TAF_ENABLE_MLO_V1
			"mlo_mu_rate %d, mlo scheduled %d, mlo link_in_use %d, "
#endif
			"mlo_cap %d\n",
			TAF_ETHERC(scb_taf), TAF_TYPE(type),
			tech, ratespec_mask, scb_taf->info.tech_enable_mask,
#if TAF_ENABLE_NSS_ROTN
			TAF_IAS_OPT(ias_info, NSS_FLAG),
			(TAF_IAS_TID_STATE(scb_taf, 0)) ?
				(TAF_IAS_TID_STATE(scb_taf, 0))->nss_flag : -1,
#endif
#if TAF_ENABLE_MLO_V1
			ias_cfg(scb_taf->method).mlo_mu_rate,
			scb_taf->info.traffic.mlo_sch_info.scheduled,
			scb_taf->info.mlo_link_info.link_in_use,
#endif
			TAF_IS_MLO(scb_taf));
	} else {
		WL_TAFERR_DUMP(TAF_WLCC(scb_taf), MACF"%s tech %d, ratemask 0x%x, "
			"tech_en mask 0x%x\n"
#if TAF_ENABLE_NSS_ROTN
			"nss_flag_opt %d, nss_flag %d, "
#endif
			"mlo_cap %d\n",
			TAF_ETHERC(scb_taf), TAF_TYPE(type),
			tech, ratespec_mask, scb_taf->info.tech_enable_mask,
#if TAF_ENABLE_NSS_ROTN
			TAF_IAS_OPT(ias_info, NSS_FLAG),
			(TAF_IAS_TID_STATE(scb_taf, 0)) ?
				(TAF_IAS_TID_STATE(scb_taf, 0))->nss_flag : -1,
#endif
			TAF_IS_MLO(scb_taf));
	}
	TAF_ASSERT(0);
	return TAF_RSPEC_SU_DL;
}

static void BCMFASTPATH taf_ias_get_pktrate(taf_scb_cubby_t *scb_taf, int tid,
	taf_ias_sched_data_t* ias_sched, uint16 agg, taf_rspec_index_t rindex,
	taf_source_type_t s_idx, bool rts_en, uint32* pkt_rate, uint32* byte_rate, uint32* kbps)
{
	taf_scheduler_scb_stats_t * scb_stats = &scb_taf->info.scb_stats;
	uint32 aggmpdu = 1;

	TAF_ASSERT(rindex < TAF_NUM_RATES);

	if (TAF_SOURCE_IS_DL(s_idx)) {
		if (agg == 0) {
			agg = 1;
			/* Temporarily bypass until we understand why this is firing */
			// TAF_ASSERT(TAF_SOURCE_IS_UL(s_idx));
		}
	}

#if TAF_ENABLE_NAR
	if (taf_ias_nar_traffic(scb_taf, tid, s_idx)) {
		WL_TAFCN(scb_taf, "NAR %s ridx %d, byte rate %u, pkt rate %u\n",
			TAF_SOURCE_NAME(s_idx),
			rindex,
			scb_stats->ias.data.nar_byte_rate,
			scb_stats->ias.data.nar_pkt_rate);

		*pkt_rate = scb_stats->ias.data.nar_pkt_rate;
		*byte_rate = scb_stats->ias.data.nar_byte_rate;

		if (agg > 1) {
			*pkt_rate /= agg;
		}
	} else /* fall through */
#endif /* TAF_ENABLE_NAR */

	if (TAF_SOURCE_IS_UL(s_idx)) {
		TAF_ASSERT(!TAB_ENABLED(scb_taf->method->taf_info));
#if TAF_ENABLE_UL
		agg = TAF_GET_AGG(ias_sched->rx_max_aggn);
		agg = MIN(agg, scb_taf->info.traffic.count[TAF_SOURCE_UL][tid]);
		agg = agg * TAF_BASE1_GET(ias_sched->ul_mu_cnt);

		WL_TAFM4(scb_taf->method, MACF" tid %u max_aggn %u, mu %u, agg %u\n",
			TAF_ETHERC(scb_taf), tid,  TAF_GET_AGG(ias_sched->rx_max_aggn),
			TAF_BASE1_GET(ias_sched->ul_mu_cnt),
			agg);

		*byte_rate = scb_stats->ias.data.byte_rate[rindex];
		*pkt_rate = scb_stats->ias.data.pkt_rate[rindex];
		if (kbps) {
			*kbps = scb_stats->global.rdata.rate[rindex].rate;
		}

		if (TAF_OPT(scb_taf->method, PKT_UL_OVERHEAD) && agg > 0) {
			*pkt_rate += (scb_stats->ias.data.overhead_ul <<
				TAF_PKTBYTES_COEFF_BITS) / agg;
		}
#endif /* TAF_ENABLE_UL */
	} else {
		bool is_ampdu = (ias_sched->source_used & (1 << TAF_SOURCE_AMPDU)) != 0;

		aggmpdu =
#if TAF_ENABLE_TAB
			TAB_ENABLED(scb_taf->method->taf_info) ? ias_sched->aggmpdu :
#endif
			scb_taf->info.max_pdu;

#if TAF_ENABLE_DELEGATE
		if (!is_ampdu && (scb_taf->info.source_use_mask & (1 << TAF_SOURCE_DELEGATE_L2))) {

			is_ampdu = taf_is_ba_on_for_tid(scb_taf, tid);
			if (!is_ampdu) {
				WL_TAFC(scb_taf, "tid %u %s not AMPDU\n", tid,
					TAF_SOURCE_NAME(TAF_SOURCE_DELEGATE_L2));
			}
		}
#endif
		WL_TAFCN(scb_taf, "AMPDU (%d) %s ridx %d, byte rate %u, pkt rate %u\n",
			is_ampdu,
			TAF_SOURCE_NAME(s_idx), rindex,
			scb_stats->ias.data.byte_rate[rindex],
			scb_stats->ias.data.pkt_rate[rindex]);

		agg = agg * TAF_BASE1_GET(ias_sched->mu_cnt);

		*pkt_rate = scb_stats->ias.data.pkt_rate[rindex];

		if (is_ampdu && TAF_OPT(scb_taf->method, PKT_AMPDU_OVERHEAD) &&
			aggmpdu >= 1) {

			uint32 adjust = ((rts_en ? scb_stats->ias.data.overhead_with_rts :
				scb_stats->ias.data.overhead_without_rts) <<
				TAF_PKTBYTES_COEFF_BITS) / aggmpdu;

			*pkt_rate += adjust;
		}
		if (agg > 1) {
			*pkt_rate /= agg;
		}
		*byte_rate = scb_stats->ias.data.byte_rate[rindex];
	}

	WL_TAFM3(scb_taf->method, MACF" tid %u, %s agg %u, aggmpdu %u, rate %u, ridx %u,"
		"byte_rate %u, pkt_rate %u\n",
		TAF_ETHERC(scb_taf), tid, TAF_SOURCE_NAME(s_idx), agg, aggmpdu,
		scb_stats->global.rdata.rate[rindex].rate, rindex,
		*byte_rate, *pkt_rate);
}

static uint32 BCMFASTPATH
taf_ias_est_rel_time(taf_scb_cubby_t *scb_taf, int tid, taf_ias_group_info_t* ias_info,
	taf_ias_sched_data_t* ias_sched, int len, taf_rspec_index_t rindex, taf_source_type_t s_idx,
	taf_list_type_t type, taf_traffic_level_t level)
{
	uint16 est_pkt_size;
	uint32 pktbytes;
	uint32 pkt_rate = 0;
	uint32 byte_rate = 0;
	uint32 aggsf = 1;
	uint32 dur;
	uint32 aggpkts;
	taf_traffic_site_t site;

	if (ias_sched == NULL) {
		TAF_ASSERT(0);
		return 0;
	}

	if (TAF_TYPE_IS_DL(type)) {
		if (s_idx < TAF_SOURCE_UNDEFINED) {
			site = TAF_SOURCE_SITE(s_idx);
		} else
#if TAF_ENABLE_DELEGATE
		if ((scb_taf->info.remote_site_active_map & (1 << tid))) {
			site =  TAF_SITE_REMOTE;
		} else
#endif
		{
			site = TAF_SITE_LOCAL;
		}
		aggsf = TAF_GET_AGG(ias_sched->aggsf[site]);
	}
#if TAF_ENABLE_UL
	else {
		site = TAF_SITE_LOCAL;
	}
#endif
	TAF_ASSERT(rindex < TAF_NUM_RATES);

	if (TAF_TYPE_IS_DL(type)) {
		est_pkt_size = ias_sched->rel_stats.data.pkt_size_mean[TAF_STAT_DL];

		if ((TAF_SOURCE_IS_LEVEL2(s_idx) || (level > TAF_TRAFFIC_LEVEL1)) && aggsf > 1) {
			est_pkt_size *= aggsf;
			aggsf = 1;
		}
		if (est_pkt_size == 0) {
			est_pkt_size = TAF_PKT_SIZE_DEFAULT_DL;
		}

	} else {
#if TAF_ENABLE_UL
		est_pkt_size = taf_ul_pktsize(ias_sched->rel_stats.data.pkt_size_mean[TAF_STAT_RX],
			ias_sched->rel_stats.data.rx.pkt_size_max);
		if (est_pkt_size == 0) {
			est_pkt_size = TAF_PKT_SIZE_INIT_UL(&ias_sched->rel_stats);
		}
#endif
	}

	aggpkts = len / aggsf;

	taf_ias_get_pktrate(scb_taf, tid, ias_sched, 1, rindex, s_idx, FALSE,
		&pkt_rate, &byte_rate, NULL);

	pktbytes = TAF_PKTBYTES_TO_UNITS(est_pkt_size * aggsf, pkt_rate, byte_rate,
		ias_info->min_mpdu_dur[type]);
	dur = aggpkts * pktbytes;

	if (len > (aggpkts * aggsf)) {
		pktbytes = TAF_PKTBYTES_TO_UNITS(est_pkt_size * (len - (aggpkts * aggsf)), pkt_rate,
			byte_rate, ias_info->min_mpdu_dur[type]);

		dur += pktbytes;
	}
	WL_TAFM4(scb_taf->method, MACF" tid %u, ridx %u, pktsize %u, pkt_rate %u, byte rate %u, "
		"aggsf %u, len %u, aggpkts %u, remain %u, dur %u\n",
		TAF_ETHERC(scb_taf), tid, rindex, est_pkt_size, pkt_rate, byte_rate, aggsf, len,
		aggpkts, len - aggpkts * aggsf, dur);

	return dur;
}

#if TAF_ENABLE_MU_TX
static uint32 BCMFASTPATH
taf_ias_get_new_traffic_estimate(taf_scb_cubby_t *scb_taf, int tid, taf_rspec_index_t rindex,
	taf_list_type_t type, taf_traffic_level_t lvl)
{
	uint32 est_release_total = 0;
	uint32 total_pkt_count = 0;
	taf_source_type_t s_idx;

	for (s_idx = TAF_FIRST_REAL_SOURCE; s_idx < TAF_NUM_SCHED_SOURCES; s_idx ++) {
		if (type != TAF_SRC_TO_TYPE(s_idx)) {
			continue;
		}
#if TAF_ENABLE_TAB
		if (((lvl == TAF_TRAFFIC_LEVEL1) && (TAF_SOURCE_IS_LEVEL1(s_idx))) ||
			((lvl == TAF_TRAFFIC_LEVEL2) && (TAF_SOURCE_IS_LEVEL2(s_idx))))
#endif
		{
			total_pkt_count += scb_taf->info.traffic.count[s_idx][tid];
		}
	}
	if (total_pkt_count > 0) {
		est_release_total = taf_ias_est_rel_time(scb_taf, tid,
				TAF_IAS_METHOD_GROUP_INFO(scb_taf->method),
				TAF_IAS_TID_STATE(scb_taf, tid),
				total_pkt_count, rindex, TAF_SOURCE_UNDEFINED, type, lvl);
	}

	return est_release_total;
}
#endif /* TAF_ENABLE_MU_TX */

#ifdef TAF_DBG
static void BCMFASTPATH
taf_ias_zero_data(taf_method_info_t *method, taf_scb_cubby_t *scb_taf, bool zero_data)
{
	if (!zero_data && scb_taf->info.scb_stats.ias.debug.zero_data_start != 0) {
		uint32 elapsed = TAF_IAS_NOWTIME(method) -
			scb_taf->info.scb_stats.ias.debug.zero_data_start;

		scb_taf->info.scb_stats.ias.debug.zero_data_start = 0;

		if (elapsed > scb_taf->info.scb_stats.ias.debug.zero_data_max) {
			scb_taf->info.scb_stats.ias.debug.zero_data_max = elapsed;
		}

		if (elapsed > 0) {
			scb_taf->info.scb_stats.ias.debug.zero_data_total += elapsed;

			WL_TAFM2(method, MACF"%s had no data to send for %u us\n",
				TAF_ETHERC(scb_taf), TAF_TYPE(TAF_TYPE_DL), elapsed);
		}
	}
	if (zero_data && scb_taf->info.scb_stats.ias.debug.zero_data_start == 0) {
		scb_taf->info.scb_stats.ias.debug.zero_data_start = TAF_IAS_NOWTIME(method);
	}
}
#endif /* TAF_DBG */

#if TAF_ENABLE_HIGHPRIO
static void BCMFASTPATH
taf_ias_hpp_data(taf_method_info_t *method, taf_scb_cubby_t *scb_taf, int tid, bool start)
{
	taf_ias_sched_data_t *ias_sched = TAF_IAS_TID_STATE(scb_taf, tid);
	taf_ias_sched_rel_stats_t * rel_stats;

	if (!ias_sched) {
		return;
	}
	rel_stats = &ias_sched->rel_stats;

	if (!start && rel_stats->data.hpp.start != 0) {
		uint32 elapsed = TAF_IAS_NOWTIME(method) - rel_stats->data.hpp.start;
		bool new_max = FALSE;

		BCM_REFERENCE(new_max);

		if (elapsed > rel_stats->data.hpp.max) {
			rel_stats->data.hpp.max = elapsed;
			new_max = TRUE;
#ifdef TAF_DEBUG_VERBOSE
			if (TAF_IAS_OPT(TAF_IAS_METHOD_GROUP_INFO(method), RETRIG_RESCH_HPP) &&
				elapsed >
				(taf_method_get_uni_state(method))->high[IAS_INDEXM(method)]) {

				WL_TAF_SET_DUMP(method->taf_info);
			}
#endif
		}
		rel_stats->data.hpp.total += elapsed;
		rel_stats->data.hpp.count++;

		WL_TAFM2(method, "%s"MACF"%s tid %u enqueue to release delay %uus "
			"(ave %uus, max %uus) [%u,%u] (%u)%s\n",
			WL_TAF_GET_DUMP(method->taf_info) ? "(DUMP) ":"",
			TAF_ETHERC(scb_taf), TAF_TYPE(TAF_TYPE_DL), tid, elapsed,
			rel_stats->data.hpp.total / rel_stats->data.hpp.count,
			rel_stats->data.hpp.max,
			rel_stats->data.hpp.count,
			rel_stats->data.hpp.total,
			rel_stats->data.hpp.start, new_max ? " NEW HPP MAX":"");

		rel_stats->data.hpp.start = 0;

	} else if (!start) {
		WL_TAFM2(method, MACF"%s tid %u no notification\n",
			TAF_ETHERC(scb_taf), TAF_TYPE(TAF_TYPE_DL), tid);
	}

	if (start && rel_stats->data.hpp.start == 0) {
		TAF_IAS_NOWTIME_SYNC(method, taf_timestamp(method->taf_info));

		rel_stats->data.hpp.start = TAF_IAS_NOWTIME(method);
		WL_TAFM2(method, MACF"%s tid %u set start (%u)\n",
			TAF_ETHERC(scb_taf), TAF_TYPE(TAF_TYPE_DL), tid,
			rel_stats->data.hpp.start);
	}

}
#endif /* TAF_ENABLE_HIGHPRIO */

static void BCMFASTPATH
taf_ias_upd_item_stat(taf_method_info_t *method, taf_scb_cubby_t *scb_taf,
	taf_ias_uni_state_t* uni_state, taf_ias_group_info_t* ias_info)
{
	wlc_taf_info_t* taf_info = method->taf_info;
	int tid;
#ifdef TAF_DBG
	bool zero_data = TRUE;
#endif
#if TAF_ENABLE_TAB
	uint32 tgt;
#endif
#if TAF_ENABLE_TAB && TAF_ENABLE_HIGHPRIO
	bool hpp_available = FALSE;
#endif
#if TAF_ENABLE_DELEGATE
	bool valid_on_aap = FALSE;
	if (TAB_ENABLED(taf_info) && !TAF_FLOW_LOCAL(scb_taf)) {
			valid_on_aap = TRUE;
	}
#endif

	scb_taf->info.flow_active = 0;

	if (taf_ias_scb_data_block(scb_taf)) {
		return;
	}

	FOR_EACH_PRIO_BY_SERVICE_ORDER(tid) {
		taf_ias_sched_data_t* ias_sched;
		taf_source_type_t s_idx;
		uint32 total_pkt_count[TAF_NUM_TRAFFIC_LEVELS][TAF_NUM_LIST_TYPES];
		bool suspended[TAF_NUM_LIST_TYPES];
		taf_rspec_index_t rindex = TAF_NUM_RATES;
		uint32 ncount_flow;
		taf_traffic_level_t level;
		bool traffic_init = FALSE;
#if TAF_ENABLE_UL
		uint32 ul_pend_trig_count = 0;

		BCM_REFERENCE(ul_pend_trig_count);
#endif
#if TAF_ENABLE_TAB && TAF_ENABLE_HIGHPRIO
		if (TAB_ENABLED(taf_info)) {
			hpp_available = FALSE;
		}
#endif
#if TAF_ENABLE_DELEGATE
		taf_traffic_site_t site = TAF_SITE_UNDEFINED;
#endif

#if TAF_ENABLE_TAB
		TAF_CHECK_L2_PEND_TIME(scb_taf, tid, TAF_IAS_NOWTIME(method));

		if (TAF_GET_L2_PENDING(scb_taf, tid) &&
#if TAF_ENABLE_DELEGATE
			(!TAF_IS_MLO(scb_taf) || WLC_IS_MLC_MAIN(TAF_WLCM(method))) &&
#endif
			TAF_SCB_PKTS_IN_FLT(scb_taf, tid) == 0) {

			TAF_CLEAR_L2_PENDING(scb_taf, tid);
		}
#endif /* TAF_ENABLE_TAB */

		TAF_CLEAR_L2_FORCE(scb_taf, tid);

		if ((ias_sched = TAF_IAS_TID_STATE(scb_taf, tid)) == NULL) {
			if (TAF_SCB_PKTS_IN_FLT(scb_taf, tid)) {
#if TAF_ENABLE_TAB
				if (TAB_ENABLED(taf_info)) {
					TAF_SET_L2_ALLOW(scb_taf, tid);
				}
#endif
				WL_TAFM2(method, MACF" tid %u%s no context "
					"(in flight %3u)%s\n",
					TAF_ETHERC(scb_taf), tid, TAF_TYPE(TAF_TYPE_DL),
					TAF_SCB_PKTS_IN_FLT(scb_taf, tid),
					scb_taf->info.inoperative ? " PS" : "");
			} else {
				WL_TAFM4(method, MACF" tid %u%s no context%s\n",
					TAF_ETHERC(scb_taf), tid, TAF_TYPE(TAF_TYPE_DL),
					scb_taf->info.inoperative ? " PS" : "");
			}
			continue;
		}
		expl_memset(&ias_sched->release_config, 0, sizeof(ias_sched->release_config));

#if TAF_ENABLE_TAB
		expl_memset(&ias_sched->tab_config, 0, sizeof(ias_sched->tab_config));
#if TAF_ENABLE_MU_TX
		ias_sched->next_mu_flow = SCB_FLOWID_INVALID;
		ias_sched->prev_mu_flow = SCB_FLOWID_INVALID;
#endif
#endif /* TAF_ENABLE_TAB */
		expl_memset(&ias_sched->release_config, 0, sizeof(ias_sched->release_config));

		if (TAF_IS_SUSPENDED(scb_taf, tid, TAF_TYPE_DL)) {
			continue;
		}

#if TAF_ENABLE_HIGHPRIO
		if (TAF_HPPONLY(uni_state) && !(scb_taf->info.hpp_available & (1 << tid)) &&
#if TAF_ENABLE_DELEGATE
			!(valid_on_aap && TAF_IAS_IMPORTANT(ias_sched)) &&
#endif /* TAF_ENABLE_DELEGATE */
			TRUE) {
			WL_TAFM4(method, MACF" tid %u no hpp\n",
				TAF_ETHERC(scb_taf), tid);
			continue;
		}

		if (TAF_HPPONLY(uni_state) && !TAF_IAS_IMPORTANT(ias_sched)) {
			WL_TAFERR(TAF_WLCM(method), MACF" tid %u hpp conflict\n",
				TAF_ETHERC(scb_taf), tid);
			continue;
		}

#if TAF_ENABLE_TAB
		if (TAB_ENABLED(taf_info) && TAF_IAS_IMPORTANT(ias_sched) &&
			((scb_taf->info.hpp_available & (1 << tid)) ||
#if TAF_ENABLE_DELEGATE
			valid_on_aap ||
#endif /* TAF_ENABLE_DELEGATE */
			FALSE) &&
			(SCB_TABS_INFLT_VAL(scb_taf->scb, tid) >= TAF_MAX_TAB_INFLIGHT)) {
			/* clear for now so that non-HPP can get a chance */
			scb_taf->info.hpp_available &= ~(1 << tid);
			WL_TAFM4(method, MACF" tid %u too much hpp\n",
				TAF_ETHERC(scb_taf), tid);
			continue;
		}
#endif /* TAF_ENABLE_TAB */
#endif /* TAF_ENABLE_HIGHPRIO */
#if TAF_ENABLE_UL
		ias_sched->source_updated = 0;
#endif
		expl_memset(&total_pkt_count, 0, sizeof(total_pkt_count));
		suspended[TAF_TYPE_DL] = FALSE;
#if TAF_ENABLE_UL
		suspended[TAF_TYPE_UL] = FALSE;
		taf_ias_decay_rx_stats(&ias_sched->rel_stats,
			TAF_IAS_SCB_RX_STATS(scb_taf),
			taf_ias_coeff_p(method),
			tid, TAF_IAS_NOWTIME(method), FALSE);
#endif
		ncount_flow = ias_sched->rel_stats.data.
			release.nexus[TAF_INSTANCE_ID_LOCAL].total_ncount >> TAF_STATS_SCALE_SHIFT;

		ias_info->ncount_flow_max = MAX(ncount_flow, ias_info->ncount_flow_max);

		if (
#if TAF_ENABLE_TAB
			(TAB_ENABLED(taf_info) &&
			TAF_STATS_VALID(ias_sched->rel_stats.data.sched_tab_count[TAF_TYPE_DL])) ||
#endif
			(!TAB_ENABLED(taf_info) && TAF_STATS_VALID(ias_sched->rel_stats.data.
			sched_count[TAF_INSTANCE_ID_LOCAL][TAF_TYPE_DL]))) {

			ias_info->ncount_flow_active++;
			if (method->type != TAF_ATOS) {
				ias_info->ncount_ias_flow_active++;
			}
			if (scb_taf->info.flow_active == 0) {
				ias_info->ncount_station_active++;
#if TAF_ENABLE_UL
#endif
			}
			scb_taf->info.flow_active |= (1 << tid);
		}

		TAF_U32_INC(ias_info->ncount_flow, ncount_flow);

#if TAF_ENABLE_HIGHPRIO
		if (TAF_IAS_OPT2(ias_info, INFREQ_IMP) &&
			(ias_sched->rel_stats.data.sched_count[TAF_INSTANCE_ID_LOCAL][TAF_TYPE_DL] <
			(1 * (ias_info->data.sched_count >> 3))) &&
			(scb_taf->info.scb_stats.ias.data.fairness[TAF_TYPE_DL] <
			(TAF_SCORE_IAS_REL_MAX / 4))) {

			TAF_IAS_INFREQUENT(ias_sched) = 1;
		} else {
			TAF_IAS_INFREQUENT(ias_sched) = 0;
		}
#endif

		/* this loops over AMPDU, NAR (and SQS, UL if used) */
		for (s_idx = TAF_FIRST_REAL_SOURCE; s_idx < TAF_NUM_SCHED_SOURCES; s_idx ++) {
			taf_sched_handle_t* handle = &ias_sched->handle[s_idx];
			void * srch;
			taf_list_type_t type;
			bool resync;

			if (!TAF_IAS_SOURCE_ENABLED(ias_sched, s_idx)) {
				WL_TAFM4(method, MACF" tid %u source %s inactive\n",
					TAF_ETHERC(scb_taf), tid, TAF_SOURCE_NAME(s_idx));
				continue;
			}
#ifdef WDS_FREXP
			/* For repeated clients no need to check other than
			 * 1. SQS for no-MLO clients.
			 * 2. SQS for MLO client on MAP
			 * 3. Delegate for MLO client on AAP
			 */
			if (TAF_IS_WDS_STA(scb_taf)) {
#ifdef WL_MLO
				if (TAF_IS_MLO(scb_taf)) {
					/* For MLO client check if this is MAP */
					if (WLC_IS_MLC_MAIN(TAF_WLCT(taf_info))) {
						if (!TAF_SOURCE_IS_SQS(s_idx)) {
							continue;
						}
					} else {
#if TAF_ENABLE_TAB
						if (!TAF_SOURCE_IS_DELEGATE(s_idx)) {
							continue;
						}
#else
						continue;
#endif /* TAF_ENABLE_TAB */
					}
				} else
#endif /* # WL_MLO */
				{
					if (!TAF_SOURCE_IS_SQS(s_idx)) {
						continue;
					}
				}
			}
#endif /* WDS_FREXP */
			type = TAF_SRC_TO_TYPE(s_idx);

			if (!TAF_TYPE_VALID(scb_taf, type)) {
				WL_TAFM4(method, MACF" tid %u source %s not %s\n",
					TAF_ETHERC(scb_taf), tid, TAF_SOURCE_NAME(s_idx),
					TAF_TYPE(type));
				continue;
			}

#if TAF_ENABLE_DELEGATE
			if (site != TAF_SITE_UNDEFINED && TAF_SOURCE_SITE(s_idx) != site) {
				TAF_ASSERT(TAF_IS_MLO(scb_taf));

				WL_TAFM1(method, MACF" tid %u %s site %d skipped\n",
					TAF_ETHERC(scb_taf), tid, TAF_SOURCE_NAME(s_idx), site);
				continue;
			}

			if (TAF_SOURCE_IS_REMOTE(s_idx)) {
				TAF_ASSERT(TAB_ENABLED(taf_info));

				if (uni_state->remote_blocked) {
					WL_TAFM2(method, MACF" tid %u qlen %8s: remote mlc block\n",
						TAF_ETHERC(scb_taf), tid, TAF_SOURCE_NAME(s_idx));
					continue;
				}
				if (taf_is_remote_data_blocked(taf_info)) {
					WL_TAFM2(method, MACF" tid %u qlen %8s: remote data "
						"block\n",
						TAF_ETHERC(scb_taf), tid, TAF_SOURCE_NAME(s_idx));
					continue;
				}
			}
#endif /* TAF_ENABLE_DELEGATE */
#if TAF_ENABLE_TAB
			if (TAB_ENABLED(taf_info) && TAF_SOURCE_IS_LEVEL1(s_idx) &&
				(TAF_IS_L1_DATABLOCKED(scb_taf) ||
				TAF_IS_L1_SUSPENDED(scb_taf, tid, TAF_TYPE_DL))) {

				WL_TAFM2(method, MACF" tid %u L1 suspended (%d) or blocked (%d)\n",
					TAF_ETHERC(scb_taf), tid,
					TAF_IS_L1_SUSPENDED(scb_taf, tid, TAF_TYPE_DL),
					TAF_IS_L1_DATABLOCKED(scb_taf));

				continue;
			}

			if (TAF_SOURCE_IS_LEVEL2(s_idx)) {
				if (TAB_ENABLED(taf_info)) {
					if (TAF_IS_L2_DATABLOCKED(scb_taf)) {
						WL_TAFM2(method, MACF" tid %u L2 blocked\n",
							TAF_ETHERC(scb_taf), tid);
						continue;
					}
				} else {
					continue;
				}
			}
#endif /* TAF_ENABLE_TAB */
#if TAF_ENABLE_SQS_PULL
			if (TAF_SOURCE_IS_SQS(s_idx) && uni_state->vpull_is_blocked) {
				WL_TAFM2(method, MACF" tid %u qlen %8s: vpull block\n",
					TAF_ETHERC(scb_taf), tid, TAF_SOURCE_NAME(s_idx));
				continue;
			}
#endif
			resync = ias_info->resync.set[type] &&
				!(TAF_TYPE_IS_DL(type) && TAF_IAS_IMPORTANT(ias_sched));

			if (!suspended[type] &&
				(suspended[type] = TAF_IS_SUSPENDED(scb_taf, tid, type))) {

				WL_TAFM2(method, MACF"%s tid %u suspended (in flight %3u)\n",
					TAF_ETHERC(scb_taf), TAF_TYPE(type), tid,
#if TAF_ENABLE_UL
					TAF_TYPE_IS_UL(type) ? ul_pend_trig_count :
#endif
				        TAF_SCB_PKTS_IN_FLT(scb_taf, tid));

			}
#ifndef TAF_DBG
			if (suspended[type]) {
				continue;
			}
#endif
			srch = TAF_GET_SRC_HANDLE(taf_info, s_idx);

			if (!suspended[type] && taf_info->funcs[s_idx].update_fn) {
				bool over_fair = ((TAF_LIST(scb_taf, type)).next == NULL) &&
					ias_info->over_subscribed;
				bool updated =
					taf_info->funcs[s_idx].update_fn(srch, handle->scbh,
					handle->tidh, TAF_IAS_NOWTIME(method), over_fair);

				if (updated) {
#if TAF_ENABLE_UL
					ias_sched->source_updated |= (1 << s_idx);
#endif
#if defined(TAF_DBG) && TAF_ENABLE_UL
					if (TAF_SOURCE_IS_UL(s_idx)) {
						TAF_U32_INC(ias_sched->
							rel_stats.data.ul.update_count,
							TAF_STATS_QNTM);
					}
#endif
					WL_TAFM2(method, MACF"%s tid %u updated\n",
						TAF_ETHERC(scb_taf), TAF_TYPE(type), tid);
				}
			}

			if ((scb_taf->info.traffic.count[s_idx][tid] =
				taf_info->funcs[s_idx].pktqlen_fn(srch, handle->scbh,
					handle->tidh,
					TAF_IAS_NOWTIME(method),
					&TAF_IAS_PKT_SIZE(ias_sched, TAF_SRC_TO_TYPE(s_idx)),
					&ias_sched->aggsf[TAF_SOURCE_SITE(s_idx)]))) {
#if TAF_ENABLE_DELEGATE
				if (site == TAF_SITE_UNDEFINED) {
					site = TAF_SOURCE_SITE(s_idx);

					if (site == TAF_SITE_REMOTE) {
						scb_taf->info.remote_site_active_map |= (1 << tid);
					}
				} else {
					TAF_ASSERT(site == TAF_SOURCE_SITE(s_idx));
				}
#endif
				if (!resync ||
					(TAB_ENABLED(taf_info) && TAF_SOURCE_IS_LEVEL2(s_idx))) {

					scb_taf->info.traffic.map[s_idx] |= (1 << tid);
					total_pkt_count[TAF_SRC_LEVEL(s_idx)][type] +=
						scb_taf->info.traffic.count[s_idx][tid];
				}
#ifdef TAF_DBG
				if (TAF_SOURCE_IS_LEVEL1(s_idx) && TAF_TYPE_IS_DL(type)) {
					zero_data = FALSE;
				}
#endif
#if TAF_ENABLE_TAB
				if (TAF_SOURCE_IS_LEVEL2(s_idx) && ias_sched->output_depth > 0) {
					uint32 full_mark = ias_sched->output_depth -
						(ias_sched->output_depth >> 5);

					if (scb_taf->info.traffic.count[s_idx][tid] > full_mark) {
						TAF_SET_L2_FULL(scb_taf, tid);
					} else {
						TAF_CLEAR_L2_FULL(scb_taf, tid);
					}
				}
#endif

#if TAF_ENABLE_DELEGATE && TAF_ENABLE_HIGHPRIO
				if (valid_on_aap && TAF_IAS_IMPORTANT(ias_sched)) {
					scb_taf->info.hpp_available |= (1 << tid);
				}
#endif /* TAF_ENABLE_DELEGATE */
				WL_TAFM1(method, MACF" tid %u qlen %8s: %4u%s%s%s%s%s%s%s\n",
					TAF_ETHERC(scb_taf), tid, TAF_SOURCE_NAME(s_idx),
					scb_taf->info.traffic.count[s_idx][tid],
				        scb_taf->info.inoperative ? " PS":"",
					TAF_SOURCE_IS_LEVEL2(s_idx) &&
					TAF_L2_IS_FULL(scb_taf, tid) ? " FULL":"",
					TAF_GET_L2_INFLIGHT(scb_taf, tid) ? " L2INFLT":"",
				        (resync && TAF_SOURCE_IS_LEVEL1(s_idx)) ? " RESYNC":"",
				        suspended[type] ? " SUSPEND":"",
					TAF_IAS_IMPORTANT(ias_sched) ? " HPP":"",
				        (TAF_IAS_IMPORTANT(ias_sched) &&
					TAF_HPPONLY(uni_state)) ? "-ONLY":"");

#if defined(BCMHWA) && TAF_ENABLE_TAB
				if (TAB_ENABLED(taf_info) && TAF_SOURCE_IS_AMPDU(s_idx)) {
					TAF_ASSERT(scb_taf->info.traffic.count[s_idx][tid] <=
						TAF_MAX_AMPDU_LEN_LIMIT);
				}
#endif

#ifdef WLSPP
				if (TAF_SOURCE_IS_REAL(s_idx) && TAF_SOURCE_IS_LEVEL1(s_idx) &&
					!uni_state->vpull_is_blocked &&
					TAF_SOURCE_IS_LOCAL(s_idx) && !TAF_SOURCE_IS_PSQ(s_idx) &&
					TAF_OPT(method, RELINQUISH)) {

#ifdef TAF_DEBUG_VERBOSE
					if ((!TAF_MODE_IS_LAT(taf_info) ||
						!TAF_IAS_OPT(TAF_IAS_METHOD_GROUP_INFO(method),
						RETRIG_RESCH_HPP)) && !TAB_ENABLED(taf_info)) {

						WL_TAF_SET_DUMP(method->taf_info);
					}
#endif
					WL_TAFT1(taf_info,
						"%s"MACF" tid %u %s not relinquished (%u)\n",
						WL_TAF_GET_DUMP(method->taf_info) ? "(DUMP) ":"",
						TAF_ETHERC(scb_taf), tid, TAF_SOURCE_NAME(s_idx),
						scb_taf->info.traffic.count[s_idx][tid]);
#ifdef TAF_DBG
					uni_state->debug.unrelinquished +=
							scb_taf->info.traffic.count[s_idx][tid];
#endif /* TAF_DBG */

					/* should assert as it means we have on-dongle packets */
				}
#endif /* WLSPP */
#if TAF_ENABLE_TAB && TAF_ENABLE_HIGHPRIO
				if (TAB_ENABLED(taf_info) && TAF_SOURCE_IS_LEVEL1(s_idx)) {
					hpp_available |= TRUE;
				}
#endif
			}
#if TAF_ENABLE_TAB && TAF_ENABLE_HIGHPRIO
			else if (TAB_ENABLED(taf_info) && TAF_SOURCE_IS_LEVEL1(s_idx)) {
				hpp_available |= FALSE;
			}
#endif /* TAF_ENABLE_TAB */
		}
#if TAF_ENABLE_UL
		rindex = scb_taf->info.scb_stats.ias.data.ridx_used[TAF_TYPE_UL];

		if (!suspended[TAF_TYPE_UL] &&
			total_pkt_count[TAF_TRAFFIC_LEVEL1][TAF_TYPE_UL] > 0) {

			if (!TAF_RIDX_IS_UL(rindex)) {
				taf_scheduler_scb_stats_t * scb_stats = &scb_taf->info.scb_stats;
				scb_stats->ias.data.ridx_used[TAF_TYPE_UL] = rindex =
					TAF_TECH_IS_UL_MIMO(scb_taf) ?
					TAF_RSPEC_ULMIMO : TAF_RSPEC_ULOFDMA;
			}

			ias_sched->rel_stats.data.pkt_size_mean[TAF_STAT_RX] =
				taf_ias_rx_pkt_size(scb_taf, tid);
			TAF_SET_AGG(ias_sched->rx_aggn, taf_ias_rx_aggn(scb_taf, tid));
			TAF_SET_AGG(ias_sched->rx_max_aggn, taf_ias_rx_max_aggn(scb_taf, tid));

			ias_sched->ul_txdur = 0;
			ias_sched->ul_mu_cnt = ias_sched->ul_last_mu;

			WL_TAFM3(method, MACF" aggn: avg %u, peak %u\n", TAF_ETHERC(scb_taf),
				TAF_GET_AGG(ias_sched->rx_aggn),
				TAF_GET_AGG(ias_sched->rx_max_aggn));
		}

		/* for UL scheduling where we have actual RSPEC, refine rate
		 * by accounting for bits/symbol and OFDMA tones in use
		 */
		if (!suspended[TAF_TYPE_UL] &&
			total_pkt_count[TAF_TRAFFIC_LEVEL1][TAF_TYPE_UL] > 0 &&
			!TAF_RIDX_IS_UL_STATUS(rindex)) {

			void* srch = TAF_GET_SRC_HANDLE(taf_info, TAF_SOURCE_UL);
			uint16 aggn;
			uint16 mlen;
			uint32 ndbps;
			taf_scheduler_scb_stats_t * scb_stats = &scb_taf->info.scb_stats;
			uint32 achieved_mu;

			if ((scb_taf->info.scb_stats.global.rdata.ratespec_mask &
					(1 << rindex)) == 0) {
				WL_TAFERR(TAF_WLCM(method), MACF" rindex %d missing 0x%x/0x%x\n",
					TAF_ETHERC(scb_taf), rindex,
					scb_taf->info.scb_stats.global.rdata.ratespec_mask,
					scb_taf->info.tech_enable_mask);

				TAF_ASSERT(0);
				continue;
			}
			if ((achieved_mu = taf_ias_rx_ulusrs100(scb_taf, tid)) > 0) {
				/* this is scaled by 100, downscale */
				achieved_mu = (achieved_mu + 50) / 100;
			} else {
				achieved_mu = TAF_BASE1_GET(ias_sched->ul_last_mu);
			}
			if (achieved_mu > TAF_MAX_MU) {
				achieved_mu = TAF_MAX_MU;
			}

			aggn = TAF_GET_AGG(ias_sched->rx_max_aggn);
			aggn = MIN(aggn, total_pkt_count[TAF_TRAFFIC_LEVEL1][TAF_TYPE_UL]);

			mlen = taf_ul_pktsize(ias_sched->rel_stats.data.pkt_size_mean[TAF_STAT_RX],
				ias_sched->rel_stats.data.rx.pkt_size_max);

			ndbps = scb_stats->global.rdata.rate[rindex].ndbps;

			if (TAF_RIDX_IS_ULOFDMA(rindex) && (achieved_mu > 1) &&
				(achieved_mu <= TAF_MAX_MU_OFDMA)) {

				uint32 factor1, factorX;

				factorX = taf_ofdma_rate_factor[uni_state->bw][achieved_mu - 1];
				factor1 = taf_ofdma_rate_factor[uni_state->bw][0];
				ndbps *= (factorX * achieved_mu);
				ndbps += (factor1 >> 1);
				ndbps /= factor1;
				WL_TAFM3(method, MACF" ndbps %u --> %u (mu %u)\n",
					TAF_ETHERC(scb_taf),
					scb_stats->global.rdata.rate[rindex].ndbps, ndbps,
					achieved_mu);
			}
			scb_stats->global.rdata.rate[rindex].ndbps_effect = ndbps;

			TAF_ASSERT(ndbps > 0);

			ias_sched->ul_txdur = wlc_ulmu_taf_trig_dur(srch, scb_taf->scb,
				aggn, mlen, ndbps);

			if (ias_sched->ul_txdur > 0) {
				scb_stats->ias.data.byte_rate[rindex] =
					(TAF_PKTBYTES_COEFF * ias_sched->ul_txdur) / (aggn * mlen);

				WL_TAFM3(method, MACF" byte_rate %u, pkt_rate %u (eff kbps %u)\n",
					TAF_ETHERC(scb_taf),
					scb_stats->ias.data.byte_rate[rindex],
					scb_stats->ias.data.pkt_rate[rindex],
					TAF_EFF_RATE_KBPS(scb_stats->ias.data.pkt_rate[rindex],
					scb_stats->ias.data.byte_rate[rindex]));
			}
		}

		if (!suspended[TAF_TYPE_UL] &&
			total_pkt_count[TAF_TRAFFIC_LEVEL1][TAF_TYPE_UL] > 0) {

			scb_taf->info.traffic.est_units[TAF_TRAFFIC_LEVEL1][TAF_TYPE_UL][tid] =
				taf_ias_est_rel_time(scb_taf, tid, ias_info, ias_sched,
				total_pkt_count[TAF_TRAFFIC_LEVEL1][TAF_TYPE_UL], rindex,
				TAF_SOURCE_UL, TAF_TYPE_UL, TAF_TRAFFIC_LEVEL1);

			uni_state->est_release_units[TAF_TRAFFIC_LEVEL1][TAF_TYPE_UL] +=
				scb_taf->info.traffic.
				est_units[TAF_TRAFFIC_LEVEL1][TAF_TYPE_UL][tid];

			scb_taf->info.traffic.available[TAF_TRAFFIC_LEVEL1][TAF_TYPE_UL] |=
				(1 << tid);

			if (!scb_taf->info.inoperative &&
				TAF_TECH_MASK_IS_UL(scb_taf->info.tech_enable_mask)) {

				taf_tech_type_t tech;

				for (tech = TAF_TECH_UL_FIRST; tech <= TAF_TECH_UL_LAST; tech++) {
					if (scb_taf->info.mu_tech_en[tech] & (1 << tid)) {
						uni_state->active_mu_count[tech][tid]++;
					}
				}
			}

			WL_TAFM1(method, MACF"%s est UL %5u units, pkt size %u, aggn %u/%u, "
				"trigg dur %u units, rel_score %4u (inflt %3u)%s\n",
				TAF_ETHERC(scb_taf), TAF_TYPE(TAF_TYPE_UL),
				scb_taf->info.traffic.
				est_units[TAF_TRAFFIC_LEVEL1][TAF_TYPE_UL][tid],
				taf_ul_pktsize(ias_sched->rel_stats.data.pkt_size_mean[TAF_STAT_RX],
				ias_sched->rel_stats.data.rx.pkt_size_max),
				TAF_GET_AGG(ias_sched->rx_aggn),
				TAF_GET_AGG(ias_sched->rx_max_aggn), ias_sched->ul_txdur,
				scb_taf->info.scb_stats.ias.data.relative_score[TAF_TYPE_UL],
				ul_pend_trig_count, scb_taf->info.inoperative ? " PS":"");
		}
#endif /* TAF_ENABLE_UL */

		for (level = TAF_TRAFFIC_LEVEL1; level < TAF_NUM_TRAFFIC_LEVELS; level++) {

			scb_taf->info.traffic.est_units[level][TAF_TYPE_DL][tid] = 0;

			if (!suspended[TAF_TYPE_DL] && (total_pkt_count[level][TAF_TYPE_DL]) > 0) {
#if TAF_ENABLE_TAB
				TAF_ASSERT(level == TAF_TRAFFIC_LEVEL1 || TAB_ENABLED(taf_info));
#endif
				if (!traffic_init) {
#if TAF_ENABLE_TAB && TAF_ENABLE_MU_TX
					uint32 mu_seen = taf_ias_tx_stats_mu100_usrs(
						TAF_IAS_TID_STATS(scb_taf, tid),
						TRUE, TAF_TYPE_DL);

					// if (TAB_ENABLED(taf_info)) {
					//	rindex = TAF_RSPEC_SU_DL;
					// } else
#endif
					{
						rindex = scb_taf->info.scb_stats.ias.data.
							ridx_used[TAF_TYPE_DL];
					}

					if ((scb_taf->info.scb_stats.global.rdata.ratespec_mask &
						(1 << rindex)) == 0) {

						TAF_ASSERT(rindex != TAF_RSPEC_SU_DL);
						rindex = TAF_RSPEC_SU_DL;
						scb_taf->info.scb_stats.ias.data.
							ridx_used[TAF_TYPE_DL] = TAF_RSPEC_SU_DL;
					}

					if (TAF_SITE_IS_LOCAL(scb_taf, tid)) {
						TAF_SET_AGG(ias_sched->aggsf[TAF_SITE_LOCAL],
							taf_ias_aggsf(scb_taf, tid));
					}

					ias_sched->mu_cnt = ias_sched->last_mu;
#if TAF_ENABLE_TAB
#if TAF_ENABLE_MU_TX
					ias_sched->mu_stat = (mu_seen << TAF_MU_STAT_SHIFT) / 100;
#endif
					ias_sched->aggmpdu = taf_ias_aggmpdu(scb_taf, tid);
#endif /* TAF_ENABLE_TAB */
#if TAF_ENABLE_MU_TX

					uint32 source_mask =
#if TAF_ENABLE_DELEGATE
						valid_on_aap ? (1 << TAF_SOURCE_DELEGATE_L1 |
							1 << TAF_SOURCE_DELEGATE_L2) :
#endif
							(1 << TAF_SOURCE_AMPDU);

					if (!scb_taf->info.inoperative &&
						TAF_TECH_MASK_IS_DLMU(scb_taf->
							info.tech_enable_mask) &&
							(ias_sched->source_used & source_mask)) {

						taf_tech_type_t tech;

						for (tech = TAF_TECH_DL_FIRST_MU;
							tech <= TAF_TECH_DL_LAST_MU;
							tech++) {

							if (scb_taf->info.mu_tech_en[tech] &
								(1 << tid)) {

								uni_state->
								active_mu_count[tech][tid]++;
							}
						}
					}
#endif /* TAF_ENABLE_MU_TX */
					traffic_init = TRUE;
				}

				scb_taf->info.traffic.est_units[level][TAF_TYPE_DL][tid] =
					taf_ias_est_rel_time(scb_taf, tid, ias_info, ias_sched,
					total_pkt_count[level][TAF_TYPE_DL],
					rindex, TAF_SOURCE_UNDEFINED, TAF_TYPE_DL, level);

				uni_state->est_release_units[level][TAF_TYPE_DL] +=
					scb_taf->info.traffic.est_units[level][TAF_TYPE_DL][tid];

				scb_taf->info.traffic.available[level][TAF_TYPE_DL] |= (1 << tid);

				WL_TAFM2(method, MACF"%s estimated "
#if TAF_ENABLE_TAB
					"level %u "
#endif
					"%sU %5u units, pkt size %u, aggsf %u, "
					"rel_score %4u (in flight %3u)%s\n",
					TAF_ETHERC(scb_taf), TAF_TYPE(TAF_TYPE_DL),
#if TAF_ENABLE_TAB
					level + 1,
#endif
					TAF_RIDX_IS_SU(rindex) ? "S" : "M",
					scb_taf->info.traffic.est_units[level][TAF_TYPE_DL][tid],
					ias_sched->rel_stats.data.pkt_size_mean[TAF_STAT_DL],
					TAF_GET_AGG(ias_sched->aggsf[taf_ias_get_site(scb_taf,
					tid)]),
					scb_taf->info.scb_stats.ias.data.
					relative_score[TAF_TYPE_DL],
					TAF_SCB_PKTS_IN_FLT(scb_taf, tid),
					scb_taf->info.inoperative ? " PS":"");
			}
		}

#if TAF_ENABLE_TAB
		if (!traffic_init) {
			TAF_CLEAR_DONTQ(scb_taf, tid);
		}

		tgt = TAF_IAS_TAB_INFLIGHT_TGT(scb_taf, tid);

		if (((total_pkt_count[TAF_TRAFFIC_LEVEL1][TAF_TYPE_DL] <
			TAF_GET_AGG(ias_sched->aggsf[taf_ias_get_site(scb_taf, tid)])) ||
			(scb_taf->info.inoperative && SCB_PS_TXFIFO_BLK(scb_taf->scb))) &&
			total_pkt_count[TAF_TRAFFIC_LEVEL2][TAF_TYPE_DL] != 0) {

			TAF_SET_L2_ALLOW(scb_taf, tid);

		} else if (scb_taf->info.inoperative && !SCB_PS_TXFIFO_BLK(scb_taf->scb) &&
			TAF_GET_DONTQ(scb_taf, tid) &&
			total_pkt_count[TAF_TRAFFIC_LEVEL2][TAF_TYPE_DL] != 0) {

			TAF_SET_L2_ALLOW(scb_taf, tid);

		} else if (scb_taf->info.traffic.est_units[TAF_TRAFFIC_LEVEL2][TAF_TYPE_DL][tid] >=
			tgt) {

			TAF_SET_L2_ALLOW(scb_taf, tid);

		} else if (!SCB_TABS_INFLT_VAL(scb_taf->scb, tid) && TAF_L2_IS_FULL(scb_taf, tid)) {

			TAF_SET_L2_ALLOW(scb_taf, tid);

		} else {
			TAF_CLEAR_L2_ALLOW(scb_taf, tid);
		}

		if (scb_taf->info.inoperative && TAF_L2_ALLOW(scb_taf, tid) &&
			(!ias_sched->puq_clearing ||
			(SCB_TABS_INFLT_VAL(scb_taf->scb, tid) == 0)) &&
			total_pkt_count[TAF_TRAFFIC_LEVEL2][TAF_TYPE_DL] != 0 &&
			(SCB_PS_TXFIFO_BLK(scb_taf->scb) || TAF_GET_DONTQ(scb_taf, tid) ||
			SCB_TWTPS(scb_taf->scb))) {

			TAF_LISTDL(scb_taf).tab |= (1 << tid);
			ias_cfg(method).scheduled |= (1 << tid);
			ias_sched->tab_config[TAF_TYPE_DL].level2 = 1;
			ias_sched->tab_config[TAF_TYPE_DL].puq_ps_clear = 1;
			ias_sched->tab_config[TAF_TYPE_DL].dontq =
				(!SCB_PS_TXFIFO_BLK(scb_taf->scb) && TAF_GET_DONTQ(scb_taf, tid)) ?
				1 : 0;
			ias_sched->tab_config[TAF_TYPE_DL].units =
				TAF_MICROSEC_TO_UNITS(TAF_TAB_PS_PUQ_CLEAR);
			WL_TAFC(scb_taf, "tid %u set tab config to %u units\n", tid,
				ias_sched->tab_config[TAF_TYPE_DL].units);
			ias_sched->tab_config[TAF_TYPE_DL].index = ias_info->tag_star_index;
			uni_state->tab_req ++;

			WL_TAFM1(method, MACF"%s tid %u set [tab] PUQ clear in PS (%u pkts, "
				"block %d, dontq %d, twt %d)\n",
				TAF_ETHERC(scb_taf), TAF_TYPE(TAF_TYPE_DL), tid,
				total_pkt_count[TAF_TRAFFIC_LEVEL2][TAF_TYPE_DL],
				SCB_PS_TXFIFO_BLK(scb_taf->scb), TAF_GET_DONTQ(scb_taf, tid),
				SCB_TWTPS(scb_taf->scb));
		}

		TAF_IAS_SCHED_MINL2(scb_taf, tid);

		if (scb_taf->info.inoperative && !SCB_PS_TXFIFO_BLK(scb_taf->scb) &&
			!TAF_GET_DONTQ(scb_taf, tid) && !TAF_GET_L2_INFLIGHT(scb_taf, tid) &&
			!TAF_GET_L2_PENDING(scb_taf, tid) &&
			total_pkt_count[TAF_TRAFFIC_LEVEL2][TAF_TYPE_DL] != 0) {

			WL_TAFM1(method, MACF" tid %u PUQ %u for unblocked PS\n",
				TAF_ETHERC(scb_taf), tid,
				total_pkt_count[TAF_TRAFFIC_LEVEL2][TAF_TYPE_DL]);
		}

#endif /* TAF_ENABLE_TAB */
		if (!traffic_init && !suspended[TAF_TYPE_DL] &&
			TAF_SCB_PKTS_IN_FLT(scb_taf, tid) > 0) {

			WL_TAFM3(method, MACF"%s nothing queued, pkt size %u, aggsf %u, "
				"rel_score %4u (in flight %3u)%s\n",
				TAF_ETHERC(scb_taf), TAF_TYPE(TAF_TYPE_DL),
				ias_sched->rel_stats.data.pkt_size_mean[TAF_STAT_DL],
				TAF_GET_AGG(ias_sched->aggsf[taf_ias_get_site(scb_taf, tid)]),
				scb_taf->info.scb_stats.ias.data.relative_score[TAF_TYPE_DL],
				TAF_SCB_PKTS_IN_FLT(scb_taf, tid),
				scb_taf->info.inoperative ? " PS":"");
		}

		if (!TAF_TRAFFIC_AVAIL(scb_taf, tid, TAF_TYPE_DL)) {
			scb_taf->info.force &= ~(1 << tid);
		}
#if TAF_ENABLE_TAB && TAF_ENABLE_HIGHPRIO
		if (TAB_ENABLED(taf_info)) {
			if (!hpp_available) {
				scb_taf->info.hpp_available &= ~(1 << tid);
			}
		}
#endif /* TAF_ENABLE_TAB */
	}

#ifdef TAF_DBG
	taf_ias_zero_data(method, scb_taf, zero_data);
#endif /* TAF_DBG */

	ias_cfg(method).sched_active |=
		scb_taf->info.traffic.available[TAF_TRAFFIC_LEVEL1][TAF_TYPE_DL];
#if TAF_ENABLE_TAB
	ias_cfg(method).sched_active |=
		scb_taf->info.traffic.available[TAF_TRAFFIC_LEVEL2][TAF_TYPE_DL];
#endif
#if TAF_ENABLE_UL
	ias_cfg(method).sched_active |=
		scb_taf->info.traffic.available[TAF_TRAFFIC_LEVEL1][TAF_TYPE_UL];
#endif
#if TAF_ENABLE_MU_BOOST
	if (scb_taf->info.traffic.available[TAF_TRAFFIC_LEVEL1][TAF_TYPE_DL] &&
		TAF_TECH_MASK_IS_DLMIMO(scb_taf->info.tech_enable_mask)) {
		taf_tech_type_t tech;

		for (tech = TAF_TECH_DL_FIRST_MUMIMO; tech <= TAF_TECH_DL_LAST_MUMIMO; tech++) {
			if (scb_taf->info.mu_tech_en[tech]) {
				uni_state->dl.active_mimo_count[TAF_TECH_DLMU_MIMO_IDX(tech)]++;
			}
		}
	}
#endif
#if TAF_ENABLE_DELEGATE
	BCM_REFERENCE(valid_on_aap);
#endif /* TAF_ENABLE_DELEGATE */
}

#if TAF_ENABLE_MLO_V1
static int BCMFASTPATH
taf_get_mlo_link_id(taf_rspec_index_t rindex)
{
	int mlo_link_id = MLO_MAP_LINKID;

	if (rindex >= TAF_RSPEC_MLO_FIRST && rindex <= TAF_RSPEC_MLO_LAST) {
		return taf_mlo_rindex_to_link[rindex - TAF_RSPEC_MLO_FIRST];
	}

	return mlo_link_id;
}

static taf_rspec_index_t BCMFASTPATH
taf_get_mlo_ridx(mlo_link_id_t mlo_link_id)
{
	TAF_ASSERT(mlo_link_id < WLC_MAX_MLO_LINKS);
	return taf_mlo_link_to_rindex[mlo_link_id];
}
#endif /* TAF_ENABLE_MLO_V1 */

static uint32 BCMFASTPATH taf_ias_units_to_score(taf_method_info_t* method,
	taf_scb_cubby_t *scb_taf, int tid, taf_tech_type_t tech, uint32 units)
{
	uint8* score_weights = ias_cfg(method).score_weights;
	uint32 score = ((units * score_weights[tid]) + 128) >> 8;
	taf_ias_sched_data_t* ias_sched = TAF_IAS_TID_STATE(scb_taf, tid);
	taf_list_type_t type = TAF_TYPE_DL;

	TAF_ASSERT(ias_sched);

#if TAF_ENABLE_MU_BOOST
	if (method->ordering == TAF_LIST_SCORE_MINIMUM && TAF_TECH_IDX_IS_DLMIMO(tech)) {
		wlc_taf_info_t* taf_info = method->taf_info;

		if ((taf_info->mu_boost == TAF_MUBOOST_FACTOR ||
				taf_info->mu_boost == TAF_MUBOOST_RATE_FACTOR) &&
			(scb_taf->info.scb_stats.global.rdata.mu_clients_count > 0)) {

			uint8 boost_factor = taf_ias_boost_factor(scb_taf);

			if (boost_factor > 1) {
				score /= boost_factor;
			}
		}
	}
#endif /* TAF_ENABLE_MU_BOOST */

#if TAF_ENABLE_MLO_V1
	if (!TAB_ENABLED(method->taf_info)) {
		taf_ias_group_info_t* ias_info = TAF_IAS_METHOD_GROUP_INFO(method);
		if (TAF_TECH_IDX_IS_DL(tech) && (method->taf_info->is_running_on_map) &&
			(TAF_IAS_OPT(ias_info, MLO_ENABLE)) &&
			(TAF_IAS_OPT(ias_info, MLO_ADJ_TAF_SCORE))) {
			if (TAF_IS_MLO(scb_taf)) {
				/* consider only a fraction of AAP release to prevent a client being
				* released based on AAP rates forever. This will also help reorder
				* the TAF sch list properly
				*/
				if ((scb_taf->info.traffic.mlo_sch_info.scheduled) &&
					(scb_taf->info.mlo_link_info.link_in_use !=
						(taf_get_uni_state(method->taf_info))->
							mlo.reference_link)) {
					if (scb_taf->info.mlo_link_info.release_len_scale_down) {
						score = ((units * score_weights[tid]) + 32) >>
							(6 + scb_taf->info.mlo_link_info.
								score_factor);
					} else {
						score = ((units * score_weights[tid]) + 32) >>
							(6 - scb_taf->info.mlo_link_info.
								score_factor);
					}
				} else {
					score = ((units * score_weights[tid]) + 32) >> 6;
				}
			} else {
				score = ((units * score_weights[tid]) + 32) >> 6;
			}
		}
	}
#endif /* TAF_ENABLE_MLO_V1 */

#if defined(WLATM_PERC)
	if (scb_taf->scb->sched_staperc) {
		/* If ATM percentages are applied, normalise the scores here */
		score = score / scb_taf->scb->sched_staperc;
	}
#endif /* WLATM_PERC */

#if TAF_ENABLE_UL
	if (TAF_TECH_IDX_IS_UL(tech)) {
		TAF_ASSERT(!TAF_TECH_IDX_IS_DL(tech));
		type = TAF_TYPE_UL;
	}
#endif
	if (ias_sched && ias_sched->release_config[type].score_adj) {
		score *= ias_sched->release_config[type].score_adj;
		score = score >> TAF_IAS_SCORE_ADJ_BITS;
	}

	if (score == 0 && units > 0) {
		score = 1;
	}

	return score;
} /* taf_ias_units_to_score */

static bool BCMFASTPATH
taf_get_rate(wlc_taf_info_t *taf_info, taf_scb_cubby_t* scb_taf, taf_rspec_index_t rindex,
	taf_rate *result)
{
	wlc_info_t* wlc = TAF_WLCT(taf_info);
	struct scb * scb = scb_taf->scb;
	bool ret = TRUE;
#if TAF_ENABLE_MU_BOOST
	uint8 boost_factor;
#endif

	switch (rindex) {
#if TAF_ENABLE_MLO_V1
		case TAF_RSPEC_MLO_AAP0:
			/* fall through */
		case TAF_RSPEC_MLO_AAP1:
#if (WLC_MAX_MLO_LINKS > 3)
			/* fall through */
		case TAF_RSPEC_MLO_AAP2:
#endif /* WLC_MAX_MLO_LINKS > 3 */
			if (!TAB_ENABLED(taf_info)) {
				if (wlc_scb_ratesel_get_primary_mlo(
						wlc, scb, taf_get_mlo_link_id(rindex),
						&result->rspec) != BCME_OK) {
					result->rspec = 0;
				}
			} else {
				result->rspec = 0;
			}
			result->rate = 0;
			if (result->rspec == 0) {
				return FALSE;
			}
			break;
		case TAF_RSPEC_MLO_MAP:
			/* fall through */
#endif /* TAF_ENABLE_MLO_V1 */
		case TAF_RSPEC_SU_DL:
			result->rspec = wlc_scb_ratesel_get_primary(wlc, scb);
			result->rate = 0;
			TAF_ASSERT(result->rspec != 0);
			break;
		case TAF_RSPEC_SU_DL_INSTANT:
#if TAF_ENABLE_MU_TX
		case TAF_RSPEC_MU_DL_INSTANT:
#endif
			result->rspec = wlc_scb_ratesel_get_opstats(wlc->wrsi, scb,
				(rindex == TAF_RSPEC_SU_DL_INSTANT ?
				RTSTAT_GET_TYPE_SU : RTSTAT_GET_TYPE_MU));
			result->rate = 0;
			break;
#if TAF_ENABLE_TAB
		case TAF_RSPEC_DL_STATUS:
			result->rspec = 0;
			result->rate = taf_ias_tx_rate_nss(scb_taf, 0);
			if (result->rate == 0) {
				return FALSE;
			}
			break;
#endif
#if TAF_ENABLE_NSS_ROTN
		case TAF_RSPEC_MU_DL_NSS1:
			result->rspec = 0;
			result->rate = taf_ias_tx_rate_nss(scb_taf, 1);
			if (result->rate == 0) {
				return FALSE;
			}
			break;
		case TAF_RSPEC_MU_DL_NSS2:
			result->rspec = 0;
			result->rate = taf_ias_tx_rate_nss(scb_taf, 2);
			if (result->rate == 0) {
				return FALSE;
			}
			break;
#endif /* TAF_ENABLE_NSS_ROTN */

#if TAF_ENABLE_MU_BOOST
		case TAF_RSPEC_MU_DL_BOOST:
			result->rate = wlc_scb_ratesel_get_muboost(wlc->wrsi, scb,
				&scb_taf->info.scb_stats.global.rdata.mu_clients_count);
			result->rspec = 0;
			boost_factor = taf_ias_boost_factor(scb_taf);

			if (result->rate == 0 ||
				scb_taf->info.scb_stats.global.rdata.mu_clients_count == 0) {
				if (!taf_info->cont_rel || !taf_info->bypass) {
					WL_TAFERR(TAF_WLCT(taf_info), MACF" null mu boost (%u: "
					"rate %u, clients %u, factor %u)\n",
					TAF_ETHERC(scb_taf), rindex, result->rate,
					scb_taf->info.scb_stats.global.rdata.mu_clients_count,
					boost_factor);
				}
				return FALSE;
			}
			if (boost_factor > 1) {
				result->rate /= boost_factor;
			}
			break;
#endif /* TAF_ENABLE_MU_BOOST */

#if TAF_ENABLE_UL
		case TAF_RSPEC_ULOFDMA:
		case TAF_RSPEC_ULMIMO:
			result->rspec = TAF_RIDX_IS_ULMIMO(rindex) ?
				wlc_scb_ratesel_get_ulmimo_rspec(wlc->wrsi, scb, 0) :
				wlc_scb_ratesel_get_ulrt_rspec(wlc->wrsi, scb, 0);
			result->rate = 0;
			if (result->rspec == ULMU_RSPEC_INVD) {
				result->rspec = wlc_scb_ratesel_get_primary(wlc, scb);
				TAF_ASSERT(result->rspec != 0);
				break;
			}
			break;
		case TAF_RSPEC_UL_STATUS:
			result->rspec = 0;
			result->rate = taf_ias_rx_rate(scb_taf, TAF_UL_PRIO);
			if (TAF_IAS_OPT(TAF_IAS_GROUP_INFO(taf_info), ULGI_ADJ)) {
				result->rate = taf_muldiv64(result->rate, 144, 128);
			}
			if (result->rate == 0) {
				return FALSE;
			}
			break;
#endif /* TAF_ENABLE_UL */
		default:
			ret = FALSE;
			result->rspec = 0;
			result->rate = 0;
			TAF_ASSERT(0);
	}

#if TAF_ENABLE_MU_BOOST
	if (rindex == TAF_RSPEC_MU_DL_BOOST) {
		WL_TAFT2(taf_info, MACF" boost rate is %u (type %u), mu clients %u\n",
			TAF_ETHERS(scb), result->rate, rindex,
			scb_taf->info.scb_stats.global.rdata.mu_clients_count);
	} else
#endif
	{
		WL_TAFT4(taf_info, MACF" rspec is 0x%8x (type %u)\n", TAF_ETHERS(scb),
			result->rspec, rindex);
	}

	return ret;
}

static void BCMFASTPATH taf_ias_pkt_overhead(wlc_taf_info_t *taf_info,
	taf_scb_cubby_t* scb_taf, taf_scheduler_scb_stats_t* scb_stats, taf_rspec_index_t rindex)
{
	taf_method_info_t* method = scb_taf->method;
	bool is_ampdu = (scb_taf->info.source_use_mask & (1 << TAF_SOURCE_AMPDU));

#if TAF_ENABLE_DELEGATE
	if (!is_ampdu && (scb_taf->info.source_use_mask & (1 << TAF_SOURCE_DELEGATE_L2))) {
		is_ampdu = scb_taf->delegate_info.ba_map != 0;
	}
#endif
	if (TAF_RIDX_IS_DL(rindex)) {
		scb_stats->ias.data.pkt_rate[rindex] = (scb_stats->ias.data.byte_rate[rindex] *
			wlc_airtime_dot11hdrsize(scb_taf->scb->wsec));
	} else {
		scb_stats->ias.data.pkt_rate[rindex] = 0;
	}

#if TAF_ENABLE_NAR
	if (rindex == TAF_RSPEC_SU_DL &&
		(!is_ampdu || (scb_taf->info.source_use_mask & (1 << TAF_SOURCE_NAR)))) {

		scb_stats->ias.data.nar_byte_rate = scb_stats->ias.data.byte_rate[rindex];

		if (TAF_OPT(method, PKT_NAR_OVERHEAD)) {
			scb_stats->ias.data.nar_pkt_rate =
				TAF_MICROSEC_TO_UNITS(TAF_NAR_OVERHEAD) << TAF_PKTBYTES_COEFF_BITS;

			WL_TAFM2(method, MACF" %s overhead %uus\n", TAF_ETHERC(scb_taf),
				TAF_SOURCE_NAME(TAF_SOURCE_NAR), TAF_NAR_OVERHEAD);
		} else {
			scb_stats->ias.data.nar_pkt_rate = scb_stats->ias.data.pkt_rate[rindex];
		}
	}
#endif /* TAF_ENABLE_NAR */
	if (TAF_OPT(method, PKT_AMPDU_OVERHEAD) && rindex == TAF_RSPEC_SU_DL && is_ampdu) {

		WL_TAFT3(taf_info, MACF" %s with rts %uus, no rts %uus, rts %uus\n",
			TAF_ETHERC(scb_taf), TAF_SOURCE_NAME(TAF_SOURCE_AMPDU),
			TAF_AMPDU_RTS_OVERHEAD,
			TAF_AMPDU_NO_RTS_OVERHEAD,
			TAF_RTS_OVERHEAD);

		scb_stats->ias.data.overhead_with_rts =
				TAF_MICROSEC_TO_UNITS(TAF_AMPDU_RTS_OVERHEAD);

		scb_stats->ias.data.overhead_without_rts =
				TAF_MICROSEC_TO_UNITS(TAF_AMPDU_NO_RTS_OVERHEAD);
	}
#if TAF_ENABLE_UL
	if (TAF_OPT(method, PKT_UL_OVERHEAD) && TAF_RIDX_IS_UL(rindex) &&
		(scb_taf->info.source_use_mask & (1 << TAF_SOURCE_UL))) {

		scb_stats->ias.data.overhead_ul =
			TAF_MICROSEC_TO_UNITS(ias_cfg(method).overhead_ul);
		WL_TAFT2(taf_info, MACF" %s %uus\n",
			TAF_ETHERC(scb_taf), TAF_SOURCE_NAME(TAF_SOURCE_UL),
			scb_stats->ias.data.overhead_ul);
	}
#endif
}

static void BCMFASTPATH
taf_ias_rate_to_units(wlc_taf_info_t *taf_info, taf_scb_cubby_t* scb_taf, uint32 tech)
{
	taf_rspec_index_t rindex;
	taf_rate rate;
	taf_scheduler_scb_stats_t* scb_stats = &scb_taf->info.scb_stats;
	uint32 rate_sel = taf_info->use_sampled_rate_sel;
#if TAF_ENABLE_MU_BOOST
	uint8 boost = TAB_ENABLED(taf_info) ? 0 : taf_info->mu_boost;
	bool boost_rate = (boost == TAF_MUBOOST_RATE || boost == TAF_MUBOOST_RATE_FACTOR);
#endif

	expl_memset(&rate, 0, sizeof(rate));

#if TAF_ENABLE_MU_TX
	rate_sel &= (taf_info->mu | TAF_TECH_DL_SU_MASK);
#endif
#if TAF_ENABLE_UL
	rate_sel |= TAF_TECH_UL_MU_MASK;
#endif
	tech &= rate_sel;
	scb_stats->global.rdata.ratespec_mask = 0;

	for (rindex = TAF_RSPEC_SU_DL; rindex < TAF_NUM_RATES; rindex++) {
#if TAF_ENABLE_TAB
		if (TAB_ENABLED(taf_info) && !TAF_RIDX_TAB_USED(rindex)) {
			continue;
		}
		if (!TAB_ENABLED(taf_info) && TAF_RIDX_IS_DL_STATUS(rindex)) {
			continue;
		}
#endif
		if (rindex == TAF_RSPEC_SU_DL_INSTANT && ((tech & TAF_TECH_DL_SU_MASK) == 0)) {
			continue;
		}

#if TAF_ENABLE_UL
		if (TAF_RIDX_IS_UL(rindex) && !TAF_TYPE_VALID(scb_taf, TAF_TYPE_UL)) {
			continue;
		}
		if (TAF_RIDX_IS_ULOFDMA(rindex) && !TAF_TECH_MASK_IS_ULOFDMA(tech)) {
			continue;
		}
		if (TAF_RIDX_IS_ULMIMO(rindex) && !TAF_TECH_MASK_IS_ULMIMO(tech)) {
			continue;
		}
		if (TAF_RIDX_IS_UL_STATUS(rindex) && !TAF_TECH_MASK_IS_UL(tech)) {
			continue;
		}
#endif
		if (TAF_RIDX_IS_DL(rindex)) {
			TAF_ASSERT(TAF_TYPE_VALID(scb_taf, TAF_TYPE_DL));
		}

		if (TAF_RIDX_IS_MUMIMO(rindex) && !TAF_TECH_MASK_IS_DLMIMO(tech)) {
			continue;
		}
#if TAF_ENABLE_MU_BOOST
		if (TAF_RIDX_IS_BOOST(rindex) && (TAF_IS_MLO(scb_taf) || !boost_rate)) {
			continue;
		}
#endif
#if TAF_ENABLE_MLO_V1
		if (TAB_ENABLED(taf_info) && TAF_RIDX_IS_MLO(rindex)) {
			continue;

		}
		if (!TAB_ENABLED(taf_info) && TAF_IS_MLO(scb_taf)) {
			if ((rindex == TAF_RSPEC_MLO_AAP0) &&
					!IS_AAP0_LINK_ACTIVE(taf_info->active_mlo_link_bmp)) {
				continue;
			} else if ((rindex == TAF_RSPEC_MLO_AAP1) &&
					!IS_AAP1_LINK_ACTIVE(taf_info->active_mlo_link_bmp)) {
				continue;
			}
#if (WLC_MAX_MLO_LINKS > 3)
			else if ((rindex == TAF_RSPEC_MLO_AAP2) &&
					!IS_AAP2_LINK_ACTIVE(taf_info->active_mlo_link_bmp)) {
				continue;
			}
#endif
		}
#endif /* TAF_ENABLE_MLO_V1 */
		if (!taf_get_rate(taf_info, scb_taf, rindex, &rate)) {
			WL_TAFT3(taf_info, MACF" ridx %u skip\n", TAF_ETHERC(scb_taf), rindex);
			continue;
		}

		if (!TAF_RIDX_NO_RSPEC(rindex) && rate.rspec == 0) {
			WL_TAFT2(taf_info, "ridx %u rspec is 0, use SU\n", rindex);
			TAF_ASSERT(rindex > TAF_RSPEC_SU_DL);
			rate.rspec = scb_stats->global.rdata.rate[TAF_RSPEC_SU_DL].rspec;
		}

		scb_stats->global.rdata.ratespec_mask |= (1 << rindex);

		WL_TAFT4(taf_info, MACF" ratespec_mask 0x%x\n", TAF_ETHERC(scb_taf),
			scb_stats->global.rdata.ratespec_mask);

		if ((!TAF_RIDX_NO_RSPEC(rindex) &&
			scb_stats->global.rdata.rate[rindex].rspec != rate.rspec) ||
			(TAF_RIDX_NO_RSPEC(rindex) &&
			scb_stats->global.rdata.rate[rindex].rate != rate.rate)) {

			uint32 byte_rate;
			taf_rate_unit_t rate_unit = TAF_RATE_UNIT_DL;
#if TAF_ENABLE_MU_TX && defined(TAF_DBG)
			uint8 prev_nss = 0;
#endif

			WL_TAFT2(taf_info, MACF" updating ridx %d (0x%x/%d)\n",
				TAF_ETHERC(scb_taf), rindex,
				rate.rspec, rate.rate);

			switch (rindex) {
#if TAF_ENABLE_UL
				case TAF_RSPEC_ULOFDMA:
				case TAF_RSPEC_ULMIMO:
					scb_stats->global.rdata.rate[rindex].ndbps =
						wlc_txtime_Ndbps(rate.rspec);

					WL_TAFT2(taf_info, MACF"%s %d:ndpbs %u\n",
						TAF_ETHERC(scb_taf), TAF_TYPE(TAF_TYPE_UL), rindex,
						scb_stats->global.rdata.rate[rindex].ndbps);

					rate_unit = TAF_RIDX_IS_ULMIMO(rindex) ?
						TAF_RATE_UNIT_ULMIMO : TAF_RATE_UNIT_ULOFDMA;
#endif /* TAF_ENABLE_UL */
#if TAF_ENABLE_MU_TX
					/* fall-through */
				case TAF_RSPEC_MU_DL_INSTANT:
					if (rindex == TAF_RSPEC_MU_DL_INSTANT) {
						rate_unit = TAF_RATE_UNIT_MU;
#ifdef TAF_DBG
						prev_nss = scb_stats->global.rdata.
							unit[rate_unit].max_nss;
#endif /* TAF_DBG */
					}
#endif /* TAF_ENABLE_MU_TX */
#if TAF_ENABLE_MLO_V1
					/* fall-through */
				case TAF_RSPEC_MLO_MAP:
				case TAF_RSPEC_MLO_AAP0:
				case TAF_RSPEC_MLO_AAP1:
#if (WLC_MAX_MLO_LINKS > 3)
				case TAF_RSPEC_MLO_AAP2:
#endif /* WLC_MAX_MLO_LINKS */
#endif /* TAF_ENABLE_MLO_V1 */
					/* fall-through */
				case TAF_RSPEC_SU_DL:
				{
					uint32 max_bw_mhz = wlc_rspec_bw_mhz(rate.rspec);
					taf_bw_t idx = TAF_BW_20MHZ;

					switch (max_bw_mhz) {
						case 20: break;
						case 40: idx = TAF_BW_40MHZ; break;
						case 80: idx = TAF_BW_80MHZ; break;
						case 160: idx = TAF_BW_160MHZ; break;
#ifdef TAF_11BE
						case 320: idx = TAF_BW_320MHZ; break;
#endif
						default:
							WL_TAFERR(TAF_WLCT(taf_info), MACF" "
								"invalid bw %u (0x%x)\n",
								TAF_ETHERC(scb_taf),
								max_bw_mhz, rate.rspec);
							TAF_ASSERT(0);
					}
#if TAF_ENABLE_MLO_V1
					if (TAB_ENABLED(taf_info) ||
						!TAF_RIDX_IS_MLO_AAP(rindex))
#endif /* TAF_ENABLE_MLO_V1 */
					{
						scb_stats->global.rdata.unit[rate_unit].bw_idx =
							idx;
						scb_stats->global.rdata.unit[rate_unit].max_nss =
							wlc_ratespec_nss(rate.rspec);
#ifdef TAF_DBG
						scb_stats->global.rdata.unit[rate_unit].mcs =
							wlc_ratespec_mcs(rate.rspec);
						scb_stats->global.rdata.unit[rate_unit].encode =
							(rate.rspec & WL_RSPEC_ENCODING_MASK) >>
							WL_RSPEC_ENCODING_SHIFT;
#if TAF_ENABLE_MU_TX
						if (prev_nss && prev_nss !=
							scb_stats->global.
							rdata.unit[rate_unit].max_nss) {
							WL_TAFT2(taf_info, MACF" (%u) NSS switch ! "
								"%u --> %u\n",
								TAF_ETHERC(scb_taf), rindex,
								prev_nss, scb_stats->global.rdata.
								unit[rate_unit].max_nss);
						}
#endif /* TAF_ENABLE_MU_TX */
#endif /* TAF_DBG */
					}
				}
					break;
				default:
					break;
			}

			scb_stats->global.rdata.rate[rindex].rspec = rate.rspec;

			if (rate.rspec != 0 && rate.rate == 0) {
				scb_stats->global.rdata.rate[rindex].rate =
					wf_rspec_to_rate(rate.rspec);
			} else if (TAF_RIDX_NO_RSPEC(rindex)) {
				scb_stats->global.rdata.rate[rindex].rate = rate.rate;
			}

			if (scb_stats->global.rdata.rate[rindex].rate == 0) {
				WL_TAFERR(TAF_WLCT(taf_info), MACF" zero rate (type %u, "
					"rspec 0x%x, rate %u)\n",
					TAF_ETHERC(scb_taf), rindex, rate.rspec, rate.rate);
			}
			TAF_ASSERT(scb_stats->global.rdata.rate[rindex].rate != 0);

			byte_rate =  wlc_airtime_payload_time_us_rate(0,
					scb_stats->global.rdata.rate[rindex].rate,
					TAF_MICROSEC_TO_UNITS(TAF_PKTBYTES_COEFF));
			scb_stats->ias.data.byte_rate[rindex] = byte_rate;

			if (scb_stats->ias.data.byte_rate[rindex] == 0) {
				WL_TAFERR(TAF_WLCT(taf_info), MACF" zero byte rate (type %u, "
					"rate %u, rspec 0x%x)\n",
					TAF_ETHERC(scb_taf), rindex,
					scb_stats->global.rdata.rate[rindex].rate, rate.rspec);
				TAF_ASSERT(scb_stats->ias.data.byte_rate[rindex]);
			}
			taf_ias_pkt_overhead(taf_info, scb_taf, scb_stats, rindex);

			WL_TAFCN(scb_taf, "ridx %d, byte rate %u, pkt rate %u\n",
				rindex,
				scb_stats->ias.data.byte_rate[rindex],
				scb_stats->ias.data.pkt_rate[rindex]);
		}
	}
}

static void taf_ias_flush_rspec(taf_scb_cubby_t *scb_taf)
{
	taf_scheduler_scb_stats_t* scb_stats = &scb_taf->info.scb_stats;
	wlc_taf_info_t* taf_info = scb_taf->method->taf_info;

	expl_memset(&scb_stats->global.rdata, 0, sizeof(scb_stats->global.rdata));

	if (scb_taf->info.tid_enabled != 0 && wlc_taf_scheduler_blocked(taf_info)) {
		/* normally rate info is re-filled at start of scheduler cycle;
		 * in case rate info is flushed mid-cycle, it needs to be specifically
		 * refreshed now as it may be required for use
		 */
		taf_ias_rate_to_units(taf_info, scb_taf,
			scb_taf->info.tech_enable_mask | TAF_TECH_DL_SU_MASK);
	}
}

static void taf_ias_clean_all_rspecs(taf_method_info_t *method)
{
	taf_list_t* list = taf_ias_get_list_head(method);
	wlc_taf_info_t* taf_info = method->taf_info;
	taf_ias_group_info_t* ias_info = TAF_IAS_GROUP_INFO(taf_info);

	ias_info->min_mpdu_dur[TAF_TYPE_DL] =
		TAF_MPDU_DENS_TO_UNITS(taf_info->mpdu_dens[TAF_TYPE_DL]);
#if TAF_ENABLE_UL
	ias_info->min_mpdu_dur[TAF_TYPE_UL] =
		TAF_MPDU_DENS_TO_UNITS(taf_info->mpdu_dens[TAF_TYPE_UL]);
#endif
	while (list) {
		taf_scb_cubby_t *scb_taf = list->scb_taf;

		if (TAF_TYPE_IS_DL(list->type)) {
			taf_ias_flush_rspec(scb_taf);
		}
		list = list->next;
	}
}

static void BCMFASTPATH taf_ias_item_completd(taf_scb_cubby_t* scb_taf, taf_instance_id_t instance)
{
#if TAF_ENABLE_SQS_PULL
	wlc_taf_info_t* taf_info = scb_taf->method->taf_info;
	int tid;

#if TAF_ENABLE_DELEGATE
	if (TAF_IS_MLO(scb_taf) && instance != TAF_INSTANCE_ID_LOCAL) {
		WL_TAFC(scb_taf, "is MLO and instance is %d\n", instance);
	}

	if (instance == TAF_INSTANCE_ID_LOCAL) {
		scb_taf->info.remote_site_active_map = 0;
	}
#endif
	TAF_ASSERT(instance == TAF_INSTANCE_ID_LOCAL ||
		(TAB_ENABLED(taf_info) && TAF_IS_MLO(scb_taf)));

	for (tid = 0; tid < TAF_MAXPRIO; tid++) {
		if ((scb_taf->info.pkt_pull[instance].request[tid] > 0) ||
			(scb_taf->info.pkt_pull_map[instance] & (1 << tid))) {

			WL_TAFT2(taf_info, MACF" tid %u instance %d, %s"
				"clearing pkt_pull_request=%u, "
				"map = 0x%x, total_pull_rqsts=%u%s%s\n",
				TAF_ETHERC(scb_taf), tid, instance,
#ifdef WLSPP
				(scb_taf->info.relinquished[instance] & (1 << tid)) ?
				"was relinquished, " :
#endif
				"",
				scb_taf->info.pkt_pull[instance].request[tid],
				scb_taf->info.pkt_pull_map[instance],
				taf_info->total_pull_rqsts[instance],
				scb_taf->info.inoperative ? " PS":"",
				(SCB_MARKED_DEL(scb_taf->scb) ||
				SCB_DEL_IN_PROGRESS(scb_taf->scb)) ? " DELETE":"");

			TAF_WARN(taf_info,
				scb_taf->info.pkt_pull_map[instance] & (1 << tid));

			taf_pkt_pull_upd(taf_info, scb_taf, tid,
				scb_taf->info.pkt_pull[instance].request[tid],
				instance);
		}
	}

	scb_taf->info.pkt_pull_map[instance] = 0;
	scb_taf->info.pkt_pull_dequeue[instance] = 0;
#ifdef WLSPP
	scb_taf->info.last_pkt_pull_dequeue[instance] = 0;
	scb_taf->info.relinquished[instance] = 0;
#if TAF_ENABLE_DELEGATE
	scb_taf->info.relinque_req[instance] = 0;
	scb_taf->info.pkt_pull_req[instance] = 0;
#endif /* TAF_ENABLE_DELEGATE */
#endif /* WLSPP */
	if (instance == TAF_INSTANCE_ID_LOCAL) {
		scb_taf->pscore = 0;
	}
#endif /* TAF_ENABLE_SQS_PULL */

	if (instance == TAF_INSTANCE_ID_LOCAL) {
		expl_memset(&scb_taf->info.traffic, 0, sizeof(scb_taf->info.traffic));
		expl_memset(scb_taf->info.tech_type, TAF_TECH_UNASSIGNED,
		       sizeof(scb_taf->info.tech_type));
	}
#if TAF_ENABLE_SQS_PULL
	scb_taf->info.sqs_released[instance] = 0;
#endif /* TAF_ENABLE_SQS_PULL */
}

static void BCMFASTPATH taf_ias_upd_item(taf_method_info_t *method, taf_scb_cubby_t* scb_taf)
{
	wlc_taf_info_t *taf_info = method->taf_info;
	taf_ias_group_info_t* ias_info = TAF_IAS_GROUP_INFO(taf_info);

	WL_TAFM4(method, MACF"\n", TAF_ETHERC(scb_taf));

	/* Assume rate info is the same throughout all scheduling interval. */
	taf_ias_rate_to_units(taf_info, scb_taf,
		scb_taf->info.tech_enable_mask | TAF_TECH_DL_SU_MASK);

	scb_taf->info.scb_stats.ias.data.fairness[TAF_TYPE_DL] = 0;
	scb_taf->info.scb_stats.ias.data.relative_score[TAF_TYPE_DL] = 0;
#if TAF_ENABLE_UL
	scb_taf->info.scb_stats.ias.data.fairness[TAF_TYPE_UL] = 0;
	scb_taf->info.scb_stats.ias.data.relative_score[TAF_TYPE_UL] = 0;
#endif

	if (ias_cfg(method).total_score) { /* avoid divide by 0 */
		scb_taf->info.scb_stats.ias.data.relative_score[TAF_TYPE_DL] =
			taf_muldiv64(TAF_TYPE_SCORE(scb_taf, TAF_TYPE_DL), TAF_SCORE_IAS_REL_MAX,
			ias_cfg(method).total_score);
#if TAF_ENABLE_UL
		scb_taf->info.scb_stats.ias.data.relative_score[TAF_TYPE_UL] =
			taf_muldiv64(TAF_TYPE_SCORE(scb_taf, TAF_TYPE_UL), TAF_SCORE_IAS_REL_MAX,
			ias_cfg(method).total_score);
#endif
		if (ias_info->ncount_station_active_last > 0) {
			uint32 fairness =
				scb_taf->info.scb_stats.ias.data.relative_score[TAF_TYPE_DL] *
				ias_info->ncount_station_active_last;

			scb_taf->info.scb_stats.ias.data.fairness[TAF_TYPE_DL] =
				MIN(BCM_UINT16_MAX, fairness);
#if TAF_ENABLE_UL
			fairness =
				scb_taf->info.scb_stats.ias.data.relative_score[TAF_TYPE_UL] *
				ias_info->ncount_station_active_last;

			scb_taf->info.scb_stats.ias.data.fairness[TAF_TYPE_UL] =
				MIN(BCM_UINT16_MAX, fairness);
#endif
		}
	}
}

static void taf_ias_set_coeff(uint32 coeff, taf_ias_coeff_t* decay_coeff)
{
	uint32 index = 1;
	uint32 value = coeff << 6;
	uint64 normalise;

	decay_coeff->coeff1 = coeff;

	while (index < 10) {
		index++;
		value *= coeff;
		value >>= TAF_COEFF_IAS_MAX_BITS;
	}
	coeff = (value + (1 << 5)) >> 6;
	decay_coeff->coeff10 = coeff;

	while (index < 100) {
		index += 10;
		value *= coeff;
		value >>= TAF_COEFF_IAS_MAX_BITS;
	}
	coeff = (value + (1 << 5)) >> 6;
	decay_coeff->coeff100 = coeff;

	/* use Pade' approximation to calculate (1 << time_shift) / ln(TAF_COEFF_IAS_MAX / coeff) */
	coeff = decay_coeff->coeff1;
	value = TAF_COEFF_IAS_MAX - coeff;

	normalise = ((6 * (uint64)coeff) + (4 * (uint64)value));
	normalise *= (uint64)(coeff) * (uint64)(1 << decay_coeff->time_shift);

	value = (6 * coeff + value) * value;

	decay_coeff->normalise = taf_div64(normalise, value);

	WL_TAF_LOGMSG(("%s: coeff1 %u, coeff10 %u, coeff100 %u, time_shift %u, normalise %u\n",
	       __FUNCTION__, decay_coeff->coeff1, decay_coeff->coeff10, decay_coeff->coeff100,
	       decay_coeff->time_shift, decay_coeff->normalise));
}

static uint32 BCMFASTPATH
taf_ias_decay_score(uint32 initial, taf_ias_coeff_t* decay_coeff, uint32 elapsed, int32* correct)
{
	/* The decay coeff, is how much fractional reduction to occur per time interval
	 * of elapsed time. This is an exponential model.
	 */
	uint32 value = initial;
	uint32 counter;

	if (elapsed > 10 * 1000000 /* 10 seconds */) {
		/* if it is a long time, just reset the score */
		return 0;
	}

	counter = elapsed >> decay_coeff->time_shift;
	if (correct) {
		*correct = (int32)(elapsed) - (int32)(counter << decay_coeff->time_shift);
	}

	/* use 64 bit only where necessary */
	while (value > (1 << (32 - TAF_COEFF_IAS_MAX_BITS)) && (counter >= 100)) {
		uint64 value64 = (uint64)value * (uint64)decay_coeff->coeff100;
		value64 += (1 << (TAF_COEFF_IAS_MAX_BITS - 1));
		value64 >>= TAF_COEFF_IAS_MAX_BITS; /* normalise coeff */
		value = (uint32)value64;
		if (value == initial) {
			return value - 1;
		}
		counter -= 100;
	}
	while (value > (1 << (32 - TAF_COEFF_IAS_MAX_BITS)) && (counter >= 10)) {
		uint64 value64 = (uint64)value * (uint64)decay_coeff->coeff10;
		value64 += (1 << (TAF_COEFF_IAS_MAX_BITS - 1));
		value64 >>= TAF_COEFF_IAS_MAX_BITS; /* normalise coeff */
		value = (uint32)value64;
		if (value == initial) {
			return value - 1;
		}

	}
	while (value > (1 << (32 - TAF_COEFF_IAS_MAX_BITS)) && counter) {
		uint64 value64  = (uint64)value * (uint64)decay_coeff->coeff1;
		value64 += (1 << (TAF_COEFF_IAS_MAX_BITS - 1));
		value64 >>= TAF_COEFF_IAS_MAX_BITS; /* normalise coeff */
		value = (uint32)value64;
		if (value == initial) {
			return value;
		}
		counter--;
	}

	/* 32 bit */
	while (value && (counter >= 100)) {
		value = value * decay_coeff->coeff100;
		value += (1 << (TAF_COEFF_IAS_MAX_BITS - 1));
		value >>= TAF_COEFF_IAS_MAX_BITS; /* normalise coeff */
		if (value == initial) {
			return value - 1;
		}
		counter -= 100;
	}
	while (value && (counter >= 10)) {
		value = value * decay_coeff->coeff10;
		value += (1 << (TAF_COEFF_IAS_MAX_BITS - 1));
		value >>= TAF_COEFF_IAS_MAX_BITS; /* normalise coeff */
		if (value == initial) {
			return value - 1;
		}
		counter -= 10;
	}
	while (value && counter) {
		value = value * decay_coeff->coeff1;
		value += (1 << (TAF_COEFF_IAS_MAX_BITS - 1));
		value >>= TAF_COEFF_IAS_MAX_BITS; /* normalise coeff */
		if (value == initial) {
			return value;
		}
		counter--;
	}
	return value;
}

static void BCMFASTPATH taf_ias_pre_upd_list(taf_method_info_t *method)
{
	taf_ias_group_info_t* ias_info = TAF_IAS_METHOD_GROUP_INFO(method);
	taf_list_t *item;
	uint32 total_score = 0;
	uint32 now_time = TAF_IAS_NOWTIME(method);
	taf_list_type_t type;
	uint32 prev_score;

	if (method->active_list) {
		WL_TAFERR(TAF_WLCM(method), "active_list exists!!\n");
	}
	TAF_ASSERT(method->active_list == NULL);

#if !TAF_ENABLE_SQS_PULL
	if (method->ordering != TAF_LIST_SCORE_MINIMUM) {
		return;
	}
#endif
	ias_info->ncount_station_active = 0;

	for (item = method->list; item; item = item->next) {
		int32  time_correction = 0;
		uint32 elapsed;
		uint32 score;
		taf_scb_cubby_t* scb_taf;

		TAF_ASSERT(TAF_LIST_VALID(item));

		scb_taf = item->scb_taf;

#if TAF_ENABLE_MLO_V1
		/* If a MLO_LINK_INFO update is pending (config was locked), apply it now */
		if (scb_taf->pending_mlo_link_info.update_pending) {
			taf_scb_mlo_link_update(method->taf_info, scb_taf,
				scb_taf->pending_mlo_link_info, TRUE);
		}
#endif

		type = item->type;

		if (TAF_TYPE_IS_DL(type)) {
			taf_ias_item_completd(scb_taf, TAF_INSTANCE_ID_LOCAL);
		}

		if (method->ordering != TAF_LIST_SCORE_MINIMUM) {
			continue;
		}
#if TAF_ENABLE_DELEGATE
		if (TAF_MLO_SKIP(scb_taf, taf_mlo_linkid_bmp(TAF_WLCM(method)),
			TAF_SOURCE_UNDEFINED)) {

			continue;
		}
#endif
		if (SCB_MARKED_DEL(scb_taf->scb) || SCB_DEL_IN_PROGRESS(scb_taf->scb)) {
			scb_taf->info.force = 0;
			/* max score means least priority for IAS */
			TAF_TYPE_SCORE(scb_taf, type) = TAF_SCORE_MAX;
			item->changed = TRUE;
			WL_TAFM1(method, MACF"%s will be deleted\n", TAF_ETHERC(scb_taf),
				TAF_TYPE(type));
			continue;
		}
		if (scb_taf->info.tid_enabled == 0 ||
			(score = TAF_TYPE_SCORE(scb_taf, type)) == 0) {
			scb_taf->info.scb_stats.ias.data.dcaytimestamp[type] = now_time;
			continue;
		}

		prev_score = score;

		if (TAF_TYPE_RSCORE(scb_taf, type) >= 0) {
			score += (uint32)TAF_TYPE_RSCORE(scb_taf, type);
		} else {
			uint32 score_adj = (uint32)(-TAF_TYPE_RSCORE(scb_taf, type));

			if (score > score_adj) {
				score -= score_adj;
			} else {
				score = 0;
			}
		}
		TAF_TYPE_RSCORE(scb_taf, type) = 0;

		BCM_REFERENCE(prev_score);
		WL_TAFC(scb_taf, "score adj %d --> %d\n", prev_score, score);
		BCM_REFERENCE(prev_score);

		elapsed = now_time -
			scb_taf->info.scb_stats.ias.data.dcaytimestamp[type];

		score = taf_ias_decay_score(score,
			taf_ias_coeff_p(method), elapsed, &time_correction);

		item->changed = (score != TAF_TYPE_SCORE(scb_taf, type));

		if ((item->changed) || (score == 0)) {
			TAF_TYPE_SCORE(scb_taf, type) = score;
			scb_taf->info.scb_stats.ias.data.dcaytimestamp[type] =
				now_time - time_correction;
		}
		WL_TAFM3(method, MACF" %s score %d%s\n",
			TAF_ETHERC(scb_taf), TAF_TYPE(type), score, item->changed ? " upd" : "");
		total_score += score;
	}
	ias_cfg(method).total_score = total_score;
}

static void BCMFASTPATH taf_ias_post_upd_list(taf_method_info_t *method)
{
	taf_list_t *item;
	taf_ias_group_info_t* ias_info = TAF_IAS_METHOD_GROUP_INFO(method);
	taf_ias_uni_state_t* uni_state = &ias_info->unified_state;
#if TAF_ENABLE_MU_BOOST
	taf_tech_type_t tech;
#endif
#if TAF_ENABLE_DELEGATE
	bool valid_on_aap = FALSE;

	BCM_REFERENCE(valid_on_aap);
#endif
	for (item = method->list; item; item = item->next) {
		taf_scb_cubby_t* scb_taf = item->scb_taf;

#if TAF_ENABLE_DELEGATE
		if (TAF_MLO_SKIP(scb_taf, taf_mlo_linkid_bmp(TAF_WLCM(method)),
				TAF_SOURCE_UNDEFINED)) {
			continue;
		}
#endif

		item->used = 0;
		item->bridged = 0;
		item->changed = FALSE;
#if TAF_ENABLE_TAB
		item->tab = 0;
#endif

		if ((scb_taf->info.tid_enabled == 0) || !TAF_TYPE_IS_DL(item->type) ||
			SCB_MARKED_DEL(scb_taf->scb) || SCB_DEL_IN_PROGRESS(scb_taf->scb)) {
			continue;
		}
#if TAF_ENABLE_DELEGATE
		if (TAB_ENABLED(method->taf_info) && !TAF_FLOW_LOCAL(scb_taf)) {
			valid_on_aap = TRUE;
		} else {
			valid_on_aap = FALSE;
		}
#endif
#if TAF_ENABLE_HIGHPRIO
		if (TAF_HPPONLY(uni_state) && !(scb_taf->info.hpp_available) &&
#if TAF_ENABLE_DELEGATE
			!(valid_on_aap && scb_taf->info.dllsa) &&
#endif /* TAF_ENABLE_DELEGATE */
			TRUE) {
			continue;
		}
#endif /* TAF_ENABLE_HIGHPRIO */
		taf_ias_upd_item(method, scb_taf);
		taf_ias_upd_item_stat(method, scb_taf, uni_state, ias_info);
	}
#if TAF_ENABLE_DELEGATE && TAF_ENABLE_HIGHPRIO
	if (TAB_ENABLED(method->taf_info) && WLC_IS_MLC_AAP(TAF_WLCT(method->taf_info)) &&
		uni_state->hpp_available == 0xFF) {
		uni_state->hpp_available = 0;
	}
#endif
#if TAF_ENABLE_MU_BOOST
	for (tech = TAF_TECH_DL_FIRST_MUMIMO; tech <= TAF_TECH_DL_LAST_MUMIMO; tech++) {
		int idx = TAF_TECH_DLMU_MIMO_IDX(tech);

		if (uni_state->dl.active_mimo_count[idx] > uni_state->dl.max_mimo_count[idx]) {
			uni_state->dl.max_mimo_count[idx] = uni_state->dl.active_mimo_count[idx];
		}
	}
#endif

#if TAF_ENABLE_MLO_V1
	if (!TAB_ENABLED(method->taf_info)) {
		if (WLC_IS_MLC_MAIN(TAF_WLCT(method->taf_info)) &&
			(!MLO_DOWN(TAF_WLCT(method->taf_info)->pub))) {
			method->taf_info->is_running_on_map = TRUE;
			ias_info->options |= (1 << TAF_OPT_IAS_MLO_ENABLE);
			ias_info->options |= (1 << TAF_OPT_IAS_MLO_ADJ_TAF_SCORE);
			ias_info->options |= (1 << TAF_OPT_IAS_MLO_ADJ_BW_SCALE);
		} else {
			method->taf_info->is_running_on_map = FALSE;
		}
	}
#endif /* TAF_ENABLE_MLO_V1 */
}

#if TAF_ENABLE_AGGH
static void taf_ias_agghold_stat(wlc_taf_info_t * taf_info, taf_ias_group_info_t* ias_info,
	uint32 time)
{
	uint32 elapsed = 0;

	if  (ias_info->agg_hold_start_time != 0) {

		elapsed = time - ias_info->agg_hold_start_time;
		++ias_info->debug.agg_hold_count;
		ias_info->agg_hold_start_time = 0;

		WL_TAFT2(taf_info, "aggregation hold ended, %uus elapsed\n", elapsed);
	} else {
		TAF_ASSERT(0);
	}

	if (elapsed > ias_info->debug.agg_hold_max_time) {
		ias_info->debug.agg_hold_max_time = elapsed;
		WL_TAFT4(taf_info, "new max hold %u\n", ias_info->debug.agg_hold_max_time);
	}

	ias_info->debug.agg_hold_total_time += (uint64)elapsed;
}

static void taf_ias_aggh_tmr_exp(bcm_timer_t *timer)
{
	wlc_taf_info_t * taf_info = (wlc_taf_info_t*)timer_get_context(timer);
	taf_ias_group_info_t* ias_info = TAF_IAS_GROUP_INFO(taf_info);

	TAF_ASSERT(ias_info);

	ias_info->now_time = taf_timestamp(taf_info);

	ias_info->agg_hold_expired = TRUE;
#if !TAF_ENABLE_SQS_PULL
	ias_info->agg_hold_exit_pending = FALSE;
#endif

	WL_TAFT2(taf_info, "aggregation hold timer expired%s%s\n",
#if TAF_ENABLE_UL
		ias_info->resync.set[TAF_TYPE_UL] ? " resync_ul" :
#endif
		"",
	        ias_info->resync.set[TAF_TYPE_DL] ? " resync" : "");
	taf_ias_agghold_stat(taf_info, ias_info, ias_info->now_time);

	ias_info->throttle = FALSE;

	if (!wlc_taf_scheduler_blocked(taf_info)) {
#if TAF_ENABLE_SQS_PULL
		ias_info->agg_hold_exit_pending = FALSE;
#endif
		wlc_taf_schedule(taf_info, TAF_DEFAULT_UNIFIED_TID, SCB_FLOWID_INVALID, FALSE);
	}
}

static int taf_ias_agghold_exp(taf_ias_group_info_t* ias_info)
{
	return ias_info->agg_hold_expired;
}

static int taf_ias_agghold_start(wlc_taf_info_t * taf_info, int ms, uint32 time)
{
	taf_ias_group_info_t* ias_info = TAF_IAS_GROUP_INFO(taf_info);

	if (ias_info->agg_hold_prevent) {
		return BCME_NOTREADY;
	}
	if (timer_start_ms_if_inactive(ias_info->agg_hold_timer, ms, FALSE) == FALSE) {
		return BCME_BUSY;
	}
	TAF_ASSERT(ias_info->agg_hold_start_time == 0);

	ias_info->agg_hold_exit_pending = TRUE;
	ias_info->agg_hold_start_time = time;

	WL_TAFT2(taf_info, "agg hold timer started %ums\n", ms);
	return BCME_OK;
}

static bool taf_ias_agghold_stop(wlc_taf_info_t * taf_info, taf_ias_group_info_t* ias_info,
	uint32 time)
{
	if (timer_is_active(ias_info->agg_hold_timer)) {
		timer_stop(ias_info->agg_hold_timer);
		taf_ias_agghold_stat(taf_info, ias_info, time);
	}
	ias_info->agg_hold_exit_pending = FALSE;

	return !timer_is_active(ias_info->agg_hold_timer);
}

static bool taf_ias_agghold_is_active(taf_ias_group_info_t* ias_info)
{
	TAF_ASSERT(!ias_info->agg_hold_expired || !timer_is_active(ias_info->agg_hold_timer));
	return (timer_is_active(ias_info->agg_hold_timer) || ias_info->agg_hold_exit_pending);
}

static bool taf_ias_agghold_was_active(taf_ias_group_info_t* ias_info)
{
	return ias_info->agg_hold_expired;
}

static void taf_ias_agghold_clear(taf_ias_group_info_t* ias_info)
{
	ias_info->agg_hold_expired = FALSE;
	ias_info->agg_hold_prevent = FALSE;
}

static void taf_ias_agghold_prevent(taf_ias_group_info_t* ias_info)
{
	ias_info->agg_hold_prevent = TRUE;
}

static bool taf_ias_agghold_reset(taf_method_info_t * method)
{
	taf_ias_group_info_t* ias_info = TAF_IAS_METHOD_GROUP_INFO(method);
	taf_ias_agghold_clear(ias_info);
	return taf_ias_agghold_stop(method->taf_info, ias_info, TAF_IAS_NOWTIME(method));
}
#endif /* TAF_ENABLE_AGGH */

static BCMFASTPATH int
taf_ias_retrig_start(wlc_taf_info_t * taf_info, int32 us, uint32* end_time)
{
	taf_ias_group_info_t* ias_info = TAF_IAS_GROUP_INFO(taf_info);
	bool auto_retrig = (us < 0);
	int ret;

#if TAF_ENABLE_TAB
	if (auto_retrig && TAB_ENABLED(taf_info) && ias_info->sched_active &&
		(TXPKTPENDTOT(TAF_WLCT(taf_info)) > 0 ||
		TAF_IAS_EST_UNITS(taf_get_uni_state(taf_info), TAF_TYPE_ALL,
		TAF_TRAFFIC_LEVEL2) > 0) &&
		wlc_tab_get_pend_cnt(TAF_WLCT(taf_info)) == 0) {

		us = TAF_IAS_L2_RETRIG_POLL;
		WL_TAFT1(taf_info, "L2 traffic retrig dur %uus\n", us);
	}
#endif
	if (us < 0) {
#if TAF_ENABLE_UL
		if (wlc_taf_uladmit_count(taf_info, TRUE) > 0) {
			us = ias_info->retrigger_timer[TAF_TYPE_UL];
		} else
#endif
		{
			us = ias_info->retrigger_timer[TAF_TYPE_DL];
		}
	}

	ret = taf_retrig_start(taf_info, (uint32)us, end_time);

	if (ret == BCME_BUSY && auto_retrig) {
		ret = BCME_OK;
	}
	return ret;
}

static void taf_ias_up(void * context)
{
	taf_method_info_t *method = (taf_method_info_t *) context;
	taf_ias_group_info_t *ias_info = TAF_IAS_METHOD_GROUP_INFO(method);

	BCM_REFERENCE(method);
	BCM_REFERENCE(ias_info);

#if defined(WLSPP)
	/*
	 * Unless set manually through an iovar, update 'immed' based on ampdu_host_extba. This
	 * ensures we will not override a user specified immed value.
	 */
	if (!ias_info->immed_was_set) {

		ias_info->immed_was_set = 1;
		ias_info->immed = (WLC_AMPDU_BA256_IS_ENABLED(TAF_WLCM(method))) ?
				IAS_IMMED_VALUE_SPP_BA256 : IAS_IMMED_VALUE;

	}
#endif /* defined(WLSPP) */

#if !defined(TAF_DBG) && TAF_ENABLE_AGGH
	if (taf_ul_enabled(method->taf_info)) {

		ias_info->agg_hold = 0;
	}
#endif /* !defined(TAF_DBG) */
#if TAF_ENABLE_TAB && TAF_ENABLE_AGGH
	if (TAB_ENABLED(method->taf_info)) {
		ias_info->agg_hold = 0;
	}
#endif

#if TAF_ENABLE_MLO_V1
	if (!TAB_ENABLED(method->taf_info)) {
		if (WLC_IS_MLC_MAIN(TAF_WLCT(method->taf_info)) &&
			(!MLO_DOWN(TAF_WLCT(method->taf_info)->pub))) {
			method->taf_info->is_running_on_map = TRUE;
			ias_info->options |= (1 << TAF_OPT_IAS_MLO_ENABLE);
			ias_info->options |= (1 << TAF_OPT_IAS_MLO_ADJ_TAF_SCORE);
			ias_info->options |= (1 << TAF_OPT_IAS_MLO_ADJ_BW_SCALE);
		} else {
			method->taf_info->is_running_on_map = FALSE;
		}
	}
#endif /* TAF_ENABLE_MLO_V1 */
}

static void taf_ias_down(void * context)
{
#if TAF_ENABLE_AGGH
	taf_ias_agghold_reset(context);
#endif
}

#if TAF_ENABLE_MU_TX
#ifdef WL_MU_GROUP_BSS
static bool BCMFASTPATH taf_ias_bsscfg_different(taf_method_info_t* method,
	taf_scb_cubby_t **scb_taf_p, taf_scb_cubby_t *scb_taf_test, uint8 count)
{
	uint8 cfg_idx = WLC_BSSCFG_IDX(SCB_BSSCFG(scb_taf_test->scb));

	while (count--) {
		TAF_ASSERT(*scb_taf_p);
		if (WLC_BSSCFG_IDX(SCB_BSSCFG((*scb_taf_p)->scb)) != cfg_idx) {
			WL_TAFM2(method, MACF" BSS cfg_idx %u differs from "MACF"\n",
				TAF_ETHERC(scb_taf_test), cfg_idx, TAF_ETHERC(*scb_taf_p));
			return TRUE;
		}
		++scb_taf_p;
	}
	WL_TAFM4(method, MACF" BSS cfg_idx %u matches list\n", TAF_ETHERC(scb_taf_test), cfg_idx);
	return FALSE;
}
#endif /* WL_MU_GROUP_BSS */

static bool BCMFASTPATH taf_ias_bridge_list(taf_method_info_t* method, taf_list_t* paired,
	taf_list_t* bridge, int tid)
{
	taf_list_t* insert_next = paired;
	taf_list_t* bridge_next;

	/* need to move all unassigned bridged list items to come after new bridge paired item */
	while (bridge && bridge != paired) {
		taf_tech_type_t tech_type = bridge->scb_taf->info.tech_type[bridge->type][tid];

		if (tech_type != TAF_TECH_UNASSIGNED) {
			WL_TAFM2(method, "cannot bridge "MACF"%s tid %u %s\n",
				TAF_ETHERC(bridge->scb_taf),
				TAF_TYPE(bridge->type), tid,
				TAF_TECH_NAME(tech_type));
			return FALSE;
		}
		bridge_next = bridge->next;

		WL_TAFM2(method, "bridging inter "MACF"%s\n",
			TAF_ETHERC(bridge->scb_taf),
			TAF_TYPE(bridge->type));
		wlc_taf_list_remove(&method->list, bridge);
		wlc_taf_list_insert(insert_next, bridge);
		bridge->bridged |= (1 << tid);
		insert_next = bridge;
		bridge = bridge_next;
	}
	return TRUE;
}

static uint32 BCMFASTPATH taf_ias_max_bridge_score(taf_method_info_t* method,
	taf_scb_cubby_t* scb_taf, taf_list_type_t type, int mu_user_count)
{
	uint32 pair_limit = ias_cfg(method).mu_pair[mu_user_count];

	/* enforce tighter pairing if we release out of list order */
	pair_limit = (3 * pair_limit) / 4;
	pair_limit += TAF_COEFF_IAS_MAX;
	return (TAF_SCORE(scb_taf, type) * pair_limit) >> TAF_COEFF_IAS_MAX_BITS;
}

static bool BCMFASTPATH taf_ias_mu_pair(taf_method_info_t* method, taf_scb_cubby_t* scb_taf,
	taf_scb_cubby_t* scb_taf_next, taf_list_type_t type, int mu_user_count, bool bridge)
{
	uint32 pair_limit = ias_cfg(method).mu_pair[mu_user_count];
	uint32 diff;
	uint32 pro_limit;

	if (bridge) {
		/* enforce tighter pairing if we release out of list order */
		pair_limit = (3 * pair_limit) / 4;
	}

	pro_limit = (TAF_SCORE(scb_taf, type) * pair_limit) >> TAF_COEFF_IAS_MAX_BITS;

	if (pro_limit == 0) {
		pro_limit = pair_limit / 4;
	}
	diff = TAF_SCORE(scb_taf_next, type) - TAF_SCORE(scb_taf, type);

	if (diff > pro_limit) {
		WL_TAFM2(method, "score diff %u (%u/%u) "MACF"%s is too large "
			"(limit %u/%u)%s\n", diff,
			TAF_SCORE(scb_taf_next, type), TAF_SCORE(scb_taf, type),
			TAF_ETHERC(scb_taf_next), TAF_TYPE(type),
			pro_limit, pair_limit,
			bridge ? " (bridge)" : "");
		return FALSE;
	}
	return TRUE;
}

static uint32 BCMFASTPATH taf_ias_tech_alloc(taf_method_info_t* method, taf_scb_cubby_t **scb_taf_p,
	uint8 mu_user_count, uint32 rel_limit_units, taf_tech_type_t tech_idx, uint16 pairing_id,
	bool force, int tid, uint16 score_adj, taf_list_type_t type)
{
	int index;
	uint32 total_mu_traffic = 0;

	TAF_ASSERT(rel_limit_units <= TAF_IAS_MAX_UNITS);
	TAF_ASSERT(pairing_id <= TAF_IAS_MAX_PAIRING);
	TAF_ASSERT(mu_user_count >= 1 && mu_user_count <= TAF_IAS_MAX_MU);
	TAF_ASSERT(score_adj <= TAF_IAS_SCORE_ADJ_MAX);

	for (index = 0; index < mu_user_count; index++) {
		taf_scb_cubby_t * scb_taf = scb_taf_p[index];

		scb_taf->info.tech_type[type][tid] = tech_idx;

		if (tech_idx < TAF_NUM_TECH_TYPES) {
			taf_ias_sched_data_t* ias_sched = TAF_IAS_TID_STATE(scb_taf, tid);

			ias_sched->release_config[type].units = rel_limit_units;
			ias_sched->release_config[type].pairing_id = pairing_id;
			if (TAF_TYPE_IS_DL(type)) {
				TAF_BASE1_SET(ias_sched->mu_cnt, mu_user_count);
				ias_sched->last_mu = ias_sched->mu_cnt;
#if TAF_ENABLE_TAB
				if (index + 1 < mu_user_count) {
					taf_scb_cubby_t * next_scb_taf = scb_taf_p[index + 1];
					ias_sched->next_mu_flow = TAF_GET_FLOWID(next_scb_taf);
				} else {
					ias_sched->next_mu_flow = SCB_FLOWID_INVALID;
				}
				if (index > 0) {
					taf_scb_cubby_t * prev_scb_taf = scb_taf_p[index - 1];
					ias_sched->prev_mu_flow = TAF_GET_FLOWID(prev_scb_taf);
				} else {
					ias_sched->prev_mu_flow = SCB_FLOWID_INVALID;
				}

				if (mu_user_count > 1) {
					ias_sched->tab_config[type].paired = 1;
					ias_sched->tab_config[type].mufirst = (index == 0) ? 1 : 0;
				} else {
					ias_sched->tab_config[type].paired = 0;
					ias_sched->tab_config[type].mufirst = 0;
				}

				if (TAF_TECH_IDX_IS_DLMIMO(tech_idx) &&
					TAF_L2_IS_FULL(scb_taf, tid)) {

					TAF_SET_L2_FORCE(scb_taf, tid);
				}
#endif /* TAF_ENABLE_TAB */
			} else {
#if TAF_ENABLE_UL
				TAF_BASE1_SET(ias_sched->ul_mu_cnt, mu_user_count);
				ias_sched->ul_last_mu = ias_sched->ul_mu_cnt;
#endif
			}
			ias_sched->release_config[type].score_adj = score_adj;

			{
				if (force) {
					total_mu_traffic += rel_limit_units;
				} else {
					uint32 traffic = TAF_TRAFFIC_EST(scb_taf, tid, type);

					traffic = MIN(rel_limit_units, traffic);

					total_mu_traffic += traffic;

					ias_sched->release_config[type].mu_units = traffic;
				}
			}

			WL_TAFM2(method, "set rel limit %u to "MACF"%s tid %u %s (pairing %u)\n",
				ias_sched->release_config[type].units, TAF_ETHERC(scb_taf),
				TAF_TYPE(type), tid, TAF_TECH_NAME(tech_idx), pairing_id);
		}
	}
	return total_mu_traffic;
}

static uint32 BCMFASTPATH taf_ias_check_upd_rate(taf_scb_cubby_t *scb_taf,
	taf_tech_type_t tech_idx, int tid, taf_ias_uni_state_t *uni_state, taf_list_type_t type)
{
	taf_rspec_index_t r_idx = taf_ias_get_rindex(scb_taf, type, tech_idx);

	TAF_ASSERT(r_idx < TAF_NUM_RATES);

	if (r_idx != scb_taf->info.scb_stats.ias.data.ridx_used[type] &&
			scb_taf->info.scb_stats.global.rdata.ratespec_mask & (1 << r_idx)) {

		taf_traffic_level_t lvl;

		for (lvl = TAF_TRAFFIC_LEVEL1; lvl < TAF_NUM_TRAFFIC_LEVELS; lvl++) {
			if (uni_state->est_release_units[lvl][type] >
					scb_taf->info.traffic.est_units[lvl][type][tid]) {

				uni_state->est_release_units[lvl][type] -=
					scb_taf->info.traffic.est_units[lvl][type][tid];

			} else {
				uni_state->est_release_units[lvl][type] = 0;
			}

			scb_taf->info.traffic.est_units[lvl][type][tid] =
				taf_ias_get_new_traffic_estimate(scb_taf, tid, r_idx, type, lvl);

			uni_state->est_release_units[lvl][type] +=
				scb_taf->info.traffic.est_units[lvl][type][tid];
		}
		scb_taf->info.scb_stats.ias.data.ridx_used[type] = r_idx;
	}
	return TAF_TRAFFIC_EST(scb_taf, tid, type);
}

static bool BCMFASTPATH taf_ias_release_as_su(taf_scb_cubby_t *scb_taf, int tid,
	taf_rspec_index_t r_idx)
{
	uint16 qlen_usec = 0;
	uint32 byte_units;
	uint32 est_pkt_size;
	taf_ias_sched_data_t* ias_sched;
	wlc_taf_info_t * taf_info = scb_taf->method->taf_info;

	if (!taf_info->dlofdma_aggx ||
		!TAF_OFDMA_OPT(scb_taf->method, AGG_POLICY) ||
		(!TAF_IAS_TID_STATE(scb_taf, tid))) {
		return FALSE;
	}

	ias_sched = TAF_IAS_TID_STATE(scb_taf, tid);
	est_pkt_size = ias_sched->rel_stats.data.pkt_size_mean[TAF_STAT_DL];

	if (est_pkt_size <= TAF_IAS_AGGX_PKT_SIZE_LIMIT) {
		return FALSE;
	}

	byte_units = taf_ias_get_new_traffic_estimate(scb_taf, tid, r_idx, TAF_TYPE_DL,
		TAF_TRAFFIC_LEVEL1);
	qlen_usec = TAF_UNITS_TO_MICROSEC(byte_units);

	WL_TAFM2(scb_taf->method, "OFDMA over subscription : "MACF" queue len %u/thr %u usec\n",
		TAF_ETHERC(scb_taf), qlen_usec, taf_info->ofdma_aggx_threshold);

	if (qlen_usec >= taf_info->ofdma_aggx_threshold) {
		return TRUE;
	}

	return FALSE;
}

static bool BCMFASTPATH taf_ias_dl_ofdma_suitable(taf_scb_cubby_t *scb_taf, int tid,
	taf_tech_type_t tech_idx)
{
	wlc_taf_info_t * taf_info = scb_taf->method->taf_info;
	wlc_info_t* wlc = TAF_WLCT(taf_info);
	bool is_ampdu = (scb_taf->info.linkstate[TAF_SOURCE_AMPDU][tid] == TAF_LINKSTATE_ACTIVE);

	/* skip if it is an RSB */
	if (TAF_IS_WDS_STA(scb_taf)) {
		return FALSE;
	}
#if TAF_ENABLE_MLO_V1
	if (!TAB_ENABLED(scb_taf->method->taf_info) && TAF_IS_MLO(scb_taf) &&
		!IS_MLO_LINK_TID_ACTIVE(scb_taf->method->taf_info, MLO_MAP_LINKID, tid)) {
		return FALSE;
	}
#endif
#if TAF_ENABLE_DELEGATE
	if (!is_ampdu && (scb_taf->info.source_use_mask & (1 << TAF_SOURCE_DELEGATE_L2))) {
		is_ampdu = taf_is_ba_on_for_tid(scb_taf, tid);
	}
#endif
	if ((scb_taf->info.mu_tech_en[tech_idx] & scb_taf->info.tid_enabled & (1 << tid)) == 0) {
		return FALSE;
	}
	if (scb_taf->info.inoperative || TAF_IS_SUSPENDED(scb_taf, tid, TAF_TYPE_DL)) {
		return FALSE;
	}
	if (scb_taf->info.tech_type[TAF_TYPE_DL][tid] < TAF_TECH_UNASSIGNED) {
		return FALSE;
	}
	if (SCB_MARKED_DEL(scb_taf->scb) || SCB_DEL_IN_PROGRESS(scb_taf->scb)) {
		return FALSE;
	}
#if TAF_ENABLE_PSQ_PULL && TAF_ENABLE_SQS_PULL
	/* for SQS platform, don't MU pair stations having PSQ packets available */
	if (scb_taf->info.traffic.count[TAF_SOURCE_PSQ][tid] != 0) {
		return FALSE;
	}
#endif
	if (!is_ampdu) {
		return FALSE;
	}
	if (TAF_TRAFFIC_EST(scb_taf, tid, TAF_TYPE_DL) == 0) {
		return FALSE;
	}
	if (RSPEC_ISCCK(scb_taf->info.scb_stats.global.rdata.rate[TAF_RSPEC_SU_DL].rspec)) {
		return FALSE;
	}
	if (TAF_GET_OFDMA_MAXN(taf_info, taf_bw_idx_dl(scb_taf)) == 0) {
		return FALSE;
	}
#if TAF_ENABLE_HIGHPRIO
	if ((TAF_IAS_TID_STATE(scb_taf, tid))->important) {
		return FALSE;
	}
#endif

#if TAF_ENABLE_TAB
	if (TAB_ENABLED(scb_taf->method->taf_info)) {
		taf_ias_sched_data_t* ias_sched = TAF_IAS_TID_STATE(scb_taf, tid);
		if (ias_sched->lock_out_short_timestamp) {
			uint32 lock_out_elapsed =
				TAF_SHORT_NOWTIME_ELAPSED(ias_sched->lock_out_short_timestamp,
				taf_timestamp(scb_taf->method->taf_info));

			/* NB short time stamp are 1000us resolution */
			if (lock_out_elapsed < 2000) { /* 2 millisecond block */
				WL_TAFM2(scb_taf->method, MACF" tid %u, lock_out\n",
				TAF_ETHERC(scb_taf), tid);
				return FALSE;
			}
		}
	}
#endif /* TAF_ENABLE_TAB */

	if (taf_ias_release_as_su(scb_taf, tid, TAF_RSPEC_SU_DL)) {
		return FALSE;
	}
#ifdef WLCFP
	/* CFP capable flow and temporarily fast path disabled */
	if (TAF_CFP_MUST_SEED(scb_taf, tid)) {

		return FALSE;
	}
#endif /* WLCFP */

	BCM_REFERENCE(wlc);
	return TRUE;
}

static bool BCMFASTPATH taf_ias_dl_ofdma(taf_method_info_t* method, taf_tech_type_t tech_idx,
	taf_list_t *list, taf_ias_uni_state_t *uni_state, int tid)
{
	wlc_taf_info_t* taf_info = method->taf_info;
	taf_scb_cubby_t *items[TAF_MAX_MU_OFDMA];
	taf_scb_cubby_t *scb_taf = list->scb_taf;
	taf_scb_cubby_t *scb_taf_next = NULL;
	uint32 mu_user_count = 1;
	uint32 min_mu_traffic;
	uint32 time_limit_units;
	uint32 user_time_limit_units;
	uint32 total_mu_traffic = 0;
	int bw_idx = taf_bw_idx_dl(scb_taf);
	taf_list_t* bridge = NULL;
	bool inter_traffic = FALSE;
	uint32 admit_count = uni_state->active_mu_count[tech_idx][tid];

	if (!TAF_TYPE_IS_DL(list->type)) {
		return FALSE;
	}

	TAF_ASSERT(TAF_TECH_IDX_IS_DLOFDMA(tech_idx));
	TAF_ASSERT(ias_cfg(method).mu_user_rel_limit[tech_idx]);

	time_limit_units = taf_ias_window_remain(method, uni_state, TAF_TYPE_DL);

	if (time_limit_units == 0) {
		return FALSE;
	}

	if (!taf_ias_dl_ofdma_suitable(scb_taf, tid, tech_idx)) {
		return FALSE;
	}

	items[0] = scb_taf;

	WL_TAFM2(method, "this %s item is "MACF"%s %u units tid %u score %u, "
		"rel score %u, bw_idx %u (opt 0x%x)\n",
		TAF_TECH_NAME(tech_idx), TAF_ETHERC(scb_taf), TAF_TYPE(TAF_TYPE_DL),
		TAF_TRAFFIC_EST(scb_taf, tid, TAF_TYPE_DL), tid, scb_taf->score[TAF_TYPE_DL],
		scb_taf->info.scb_stats.ias.data.relative_score[TAF_TYPE_DL], bw_idx,
		ias_cfg(method).mu_ofdma_opt);

	min_mu_traffic = TAF_TRAFFIC_EST(scb_taf, tid, TAF_TYPE_DL);
	total_mu_traffic = min_mu_traffic;

	while (list && (mu_user_count < admit_count)) {
		uint32 fraction;
		uint32 next_traffic;
		uint32 max_bridge_score = 0;
		bool inter_traffic_pending = FALSE;

		for (list = list->next; list && (mu_user_count < admit_count); list = list->next) {
			scb_taf_next = list->scb_taf;

			if (scb_taf_next->info.inoperative) {
				WL_TAFM3(method, "skipping "MACF" in ps mode\n",
					TAF_ETHERC(scb_taf_next));
				continue;
			}

			if (TAF_TYPE_IS_DL(list->type) &&
				taf_ias_dl_ofdma_suitable(scb_taf_next, tid, tech_idx)) {

				if (bridge && (taf_ias_check_upd_rate(scb_taf_next, tech_idx, tid,
					uni_state, TAF_TYPE_DL) <
					((3 * total_mu_traffic) / (5 * mu_user_count)))) {

					WL_TAFM2(method, "bridge broke "MACF"%s insufficient "
						"traffic\n",
						TAF_ETHERC(scb_taf_next), TAF_TYPE(TAF_TYPE_DL));
					bridge = NULL;
					max_bridge_score = 0;
					inter_traffic_pending = TRUE;
				}
				if (bridge) {
					WL_TAFM2(method, "bridge end "MACF"%s\n",
						TAF_ETHERC(scb_taf_next), TAF_TYPE(TAF_TYPE_DL));
				}
				inter_traffic = inter_traffic_pending;
				break;
			}

			if ((scb_taf_next->info.tech_type[list->type][tid] ==
				TAF_TECH_DONT_ASSIGN) ||
				(TAF_TRAFFIC_EST(scb_taf_next, tid, list->type) == 0)) {

				continue;
			}

			if (bridge) {
				if (TAF_SCORE(scb_taf_next, list->type) > max_bridge_score) {
					WL_TAFM2(method, "bridge broke "MACF"%s\n",
						TAF_ETHERC(scb_taf_next), TAF_TYPE(list->type));
					bridge = NULL;
					max_bridge_score = 0;
					inter_traffic = TRUE;
					break;
				} else {
					WL_TAFM2(method, "bridge contu "MACF"%s\n",
						TAF_ETHERC(scb_taf_next), TAF_TYPE(list->type));
					continue;
				}
			}

			if (!inter_traffic_pending && TAF_OFDMA_OPT(method, BRIDGE_PAIR_DL) &&
				(mu_user_count < TAF_GET_OFDMA_MAXN(taf_info, bw_idx)) &&
				((max_bridge_score = taf_ias_max_bridge_score(method, scb_taf,
				TAF_TYPE_DL, mu_user_count)) >
				TAF_SCORE(scb_taf_next, list->type))) {

				bridge = list;
				WL_TAFM2(method, "bridge start "MACF"%s\n",
					TAF_ETHERC(scb_taf_next), TAF_TYPE(list->type));
				continue;
			}

			WL_TAFM2(method, "inter traffic "MACF"%s\n",
				TAF_ETHERC(scb_taf_next), TAF_TYPE(list->type));
			inter_traffic = TRUE;
			break;
		}

		if (!list || !scb_taf_next) {
			bridge = NULL;
			WL_TAFM3(method, "no next %u %s item found\n", mu_user_count + 1,
				TAF_TECH_NAME(tech_idx));
			if (bridge) {
				WL_TAFM2(method, "bridge terminated\n");
				bridge = NULL;
			}
			break;
		}

		if (inter_traffic) {
			WL_TAFM2(method, "intermediate traffic ends %s pairing\n",
				TAF_TECH_NAME(tech_idx));
			inter_traffic = FALSE;
			break;
		}

		TAF_ASSERT(TAF_TYPE_IS_DL(list->type));

#ifdef WL_MU_GROUP_BSS
		if (TAF_WLCT(taf_info)->mu_group_by_bss &&
			taf_ias_bsscfg_different(method, items, scb_taf_next, mu_user_count)) {

			WL_TAFM2(method, "skipping "MACF" due to bsscfg mismatch\n",
				TAF_ETHERC(scb_taf_next));
			scb_taf_next->info.tech_type[TAF_TYPE_DL][tid] = TAF_TECH_DONT_ASSIGN;
			continue;
		}
#endif /* WL_MU_GROUP_BSS */

		if (bridge || TAF_OFDMA_OPT(method, PAIR)) {
			if (!taf_ias_mu_pair(method, scb_taf, scb_taf_next, TAF_TYPE_DL,
				mu_user_count, bridge != NULL)) {
				bridge = NULL;
				break;
			}
		}

		next_traffic = TAF_TRAFFIC_EST(scb_taf_next, tid, TAF_TYPE_DL);

		fraction = (mu_user_count + 1) * next_traffic;

		if (TAF_OFDMA_OPT(method, TOO_SMALL) &&
			(fraction < time_limit_units) && (fraction < min_mu_traffic)) {

			bridge = NULL;
			WL_TAFM2(method, "traffic available is too small (%u/%u/%u)\n",
				fraction, time_limit_units, min_mu_traffic);
			break;
		}
		if (TAF_OFDMA_OPT(method, TOO_LARGE) &&
			(((mu_user_count + 1) * min_mu_traffic) < time_limit_units) &&
			(next_traffic > time_limit_units)) {

			bridge = NULL;
			WL_TAFM2(method, "traffic available too large for pairing "
				"(%u/%u)\n",  time_limit_units, min_mu_traffic);
			break;
		}

		if (bridge) {
			bool bridged = taf_ias_bridge_list(method, list, bridge, tid);

			if (!bridged) {
				WL_TAFM2(method, "failed to bridge intermediate traffic\n");
				bridge = NULL;
				break;
			}
		}

		WL_TAFM2(method, "next %s item %sis "MACF"%s %u units tid %u score "
			"%u, rel_score %u\n",
			TAF_TECH_NAME(tech_idx), bridge ? "(bridged) " : "",
			TAF_ETHERC(scb_taf_next),
			TAF_TYPE(list->type), next_traffic, tid,
			scb_taf_next->score[TAF_TYPE_DL],
			scb_taf_next->info.scb_stats.ias.data.relative_score[TAF_TYPE_DL]);

		items[mu_user_count] = scb_taf_next;

#if TAF_ENABLE_MLO_V1
		if (!TAB_ENABLED(method->taf_info)) {
			scb_taf_next->info.mlo_link_info.release_len_scale_down = FALSE;
		}
#endif

		if (next_traffic < min_mu_traffic) {
			min_mu_traffic = next_traffic;
		}
		bw_idx = MAX(bw_idx, taf_bw_idx_dl(scb_taf));
		mu_user_count++;
		total_mu_traffic = min_mu_traffic * mu_user_count;

		if ((bridge || TAF_OFDMA_OPT(method, MAXN_REL_DL)) &&
			(mu_user_count >= TAF_GET_OFDMA_MAXN(taf_info, bw_idx))) {
			bridge = NULL;
			WL_TAFM2(method, "ending due to maxN mu_user_count (%u)\n", mu_user_count);
			break;
		}

		bridge = NULL;
		if (mu_user_count >= TAF_MAX_MU_OFDMA || (mu_user_count >= admit_count)) {
			WL_TAFM2(method, "ending due to mu_user_count limit (%u)\n", mu_user_count);
			break;
		}
	}

	if (mu_user_count == 1) {
		WL_TAFM2(method, "only 1 %s user\n", TAF_TECH_NAME(tech_idx));
		return FALSE;
	}

#if TAF_ENABLE_TAB
	if (TAB_ENABLED(taf_info) && TAF_OFDMA_OPT(method, DL_ODD) && !uni_state->free_release &&
		TAF_ODD_USERS(mu_user_count)) {

		WL_TAFM2(method, "%u odd-user optimisation\n", mu_user_count);
		do {
			mu_user_count--;
			uni_state->active_mu_count[tech_idx][tid]--;
			items[mu_user_count]->info.tech_type[TAF_TYPE_DL][tid] =
				TAF_TECH_DONT_ASSIGN;
		} while (TAF_ODD_USERS(mu_user_count));

		TAF_ASSERT(mu_user_count >= 2);
	}
#endif

	TAF_ASSERT(uni_state->active_mu_count[tech_idx][tid] >= mu_user_count);
	uni_state->active_mu_count[tech_idx][tid] -= mu_user_count;

#if TAF_ENABLE_MLO_V1
	if (!TAB_ENABLED(method->taf_info)) {
		scb_taf->info.mlo_link_info.release_len_scale_down = FALSE;
	}
#endif

	if (!inter_traffic) {
		uint16* rel_limit_p = ias_cfg(method).mu_user_rel_limit[tech_idx];
		uint32 user_rel_limit = TAF_MICROSEC_TO_UNITS(rel_limit_p[mu_user_count - 1]);

		user_time_limit_units =
			time_limit_units / MIN(mu_user_count, TAF_GET_OFDMA_MAXN(taf_info, bw_idx));
		user_time_limit_units = MIN(user_time_limit_units, min_mu_traffic);

		if (user_rel_limit && user_time_limit_units > user_rel_limit) {
			WL_TAFM2(method, "%s %u limiting to %uus (%u)\n",
				TAF_TECH_NAME(tech_idx), mu_user_count,
				TAF_UNITS_TO_MICROSEC(user_rel_limit), user_rel_limit);

			user_time_limit_units = user_rel_limit;
		}

		if (ias_cfg(method).release_limit > 0) {
			uint32 global_rel_limit =
				TAF_MICROSEC_TO_UNITS(ias_cfg(method).release_limit);
			user_time_limit_units = MIN(user_time_limit_units, global_rel_limit);
		}

		WL_TAFM1(method, "final %s: %u users, %u traffic per user, "
			"bw_idx %u - maxN %u\n",
			TAF_TECH_NAME(tech_idx), mu_user_count, user_time_limit_units,
			bw_idx, TAF_GET_OFDMA_MAXN(taf_info, bw_idx));
	} else {
		WL_TAFM4(method, "intermediate traffic sweep this %s release\n",
			TAF_TECH_NAME(tech_idx));
		tech_idx = TAF_TECH_DONT_ASSIGN;
		user_time_limit_units = 0;
	}

	total_mu_traffic = taf_ias_tech_alloc(method, items, mu_user_count, user_time_limit_units,
		tech_idx, ++uni_state->pairing_id, FALSE, tid, 0, TAF_TYPE_DL);

#if TAF_ENABLE_MLO_V1
	if (!TAB_ENABLED(method->taf_info)) {
		uni_state->mlo.allocated_units_per_link[MLO_MAP_LINKID] += total_mu_traffic;
		uni_state->mlo.reference_link = MLO_MAP_LINKID;
		uni_state->mlo.reference_bw =
			wlc_rspec_bw_mhz(scb_taf->info.scb_stats.global.rdata.
				rate[TAF_RSPEC_SU_DL].rspec);
	}
#endif /* TAF_ENABLE_MLO_V1 */

	if (total_mu_traffic > time_limit_units) {
		uni_state->extend.window_dur_units += total_mu_traffic - time_limit_units;

		WL_TAFM2(method, "%s extend units %u\n", TAF_TECH_NAME(tech_idx),
			total_mu_traffic - time_limit_units);
	}

	if (uni_state->last_paired[TAF_TYPE_DL] == 0) {
		uni_state->last_paired[TAF_TYPE_DL] = uni_state->pairing_id;
	}

	return TRUE;
}

#if TAF_ENABLE_UL
static bool BCMFASTPATH taf_ias_ul_ofdma_suitable(taf_scb_cubby_t *scb_taf, int tid,
	taf_tech_type_t tech_idx, int bw_idx)
{
	if ((scb_taf->info.mu_tech_en[tech_idx] & scb_taf->info.tid_enabled &
		(1 << tid)) == 0) {
		return FALSE;
	}
	if (scb_taf->info.inoperative || TAF_IS_SUSPENDED(scb_taf, tid, TAF_TYPE_UL)) {
		return FALSE;
	}
	if (scb_taf->info.tech_type[TAF_TYPE_UL][tid] < TAF_TECH_UNASSIGNED) {
		return FALSE;
	}
	if (SCB_MARKED_DEL(scb_taf->scb) || SCB_DEL_IN_PROGRESS(scb_taf->scb)) {
		return FALSE;
	}
	if (scb_taf->info.linkstate[TAF_SOURCE_UL][tid] != TAF_LINKSTATE_ACTIVE) {
		return FALSE;
	}
	if (scb_taf->info.tech_type[TAF_TYPE_UL][tid] < TAF_TECH_UNASSIGNED) {
		return FALSE;
	}
	if (TAF_TRAFFIC_EST(scb_taf, tid, TAF_TYPE_UL) == 0) {
		return FALSE;
	}
	if (taf_bw_idx_dl(scb_taf) != bw_idx) {
		return FALSE;
	}
	if (scb_taf->method->taf_info->ulofdma_maxn[bw_idx] == 0) {
		return FALSE;
	}
	return TRUE;
}

static bool BCMFASTPATH taf_ias_ul_ofdma(taf_method_info_t* method, taf_tech_type_t tech_idx,
	taf_list_t *list, taf_ias_uni_state_t *uni_state, int tid)
{
	wlc_taf_info_t* taf_info = method->taf_info;
	taf_scb_cubby_t *items[TAF_MAX_MU_OFDMA];
	taf_scb_cubby_t *scb_taf = list->scb_taf;
	taf_scb_cubby_t *scb_taf_next = NULL;
	uint32 mu_user_count = 1;
	uint32 min_mu_traffic;
	uint32 bump_mu_traffic;
	uint32 time_limit_units;
	uint32 user_time_limit_units;
	uint32 total_mu_traffic = 0;
	int bw_idx_dl = taf_bw_idx_dl(scb_taf);
	int bw_idx_max = taf_bw_idx_ul_of(scb_taf);
	int bw_idx_min = bw_idx_max;
	taf_list_t* bridge = NULL;
	bool inter_traffic = FALSE;
	uint32 admit_count = uni_state->active_mu_count[tech_idx][tid];
	uint16 score_adj = 0;

	if (!TAF_TYPE_IS_UL(list->type) || admit_count == 0) {
		return FALSE;
	}

	TAF_ASSERT(TAF_TECH_IDX_IS_ULOFDMA(tech_idx));
	TAF_ASSERT(ias_cfg(method).mu_user_rel_limit[tech_idx]);
	TAF_ASSERT(tid == TAF_UL_PRIO);

	time_limit_units = taf_ias_window_remain(method, uni_state, TAF_TYPE_UL);

	if (time_limit_units == 0) {
		return FALSE;
	}

	if (!taf_ias_ul_ofdma_suitable(scb_taf, tid, tech_idx, bw_idx_dl)) {
		return FALSE;
	}

	items[0] = scb_taf;

	WL_TAFM2(method, "this %s item is "MACF"%s %u units tid %u score %u, "
		"rel score %u, bw_idx %u/%u (opt 0x%x)%s\n",
		TAF_TECH_NAME(tech_idx), TAF_ETHERC(scb_taf), TAF_TYPE(TAF_TYPE_UL),
		TAF_TRAFFIC_EST(scb_taf, tid, TAF_TYPE_UL), tid, scb_taf->score[TAF_TYPE_UL],
		scb_taf->info.scb_stats.ias.data.relative_score[TAF_TYPE_UL], bw_idx_dl, bw_idx_max,
		ias_cfg(method).mu_ofdma_opt, TAF_IAS_UL_WAS_BUMPED(scb_taf, tid) ?
		" was bumped" : "");

	min_mu_traffic = scb_taf->info.traffic.est_units[TAF_TRAFFIC_LEVEL1][TAF_TYPE_UL][tid];
	total_mu_traffic = min_mu_traffic;

	if (TAF_IAS_UL_WAS_BUMPED(scb_taf, tid) && TAF_OFDMA_OPT(method, MAX_BUMP_UL)) {
		bump_mu_traffic = min_mu_traffic;
	} else {
		bump_mu_traffic = 0;
	}

	while (list && (mu_user_count < admit_count)) {
		uint32 fraction;
		uint32 next_traffic;
		uint32 max_bridge_score = 0;
		bool inter_traffic_pending = FALSE;

		for (list = list->next; list && (mu_user_count < admit_count); list = list->next) {
			scb_taf_next = list->scb_taf;

			if (scb_taf_next->info.inoperative) {
				WL_TAFM3(method, "skipping "MACF" in ps mode\n",
					TAF_ETHERC(scb_taf_next));
				continue;
			}

			if (TAF_TYPE_IS_UL(list->type) &&
				taf_ias_ul_ofdma_suitable(scb_taf_next, tid, tech_idx, bw_idx_dl)) {

				if (bridge &&
					(TAF_TRAFFIC_EST(scb_taf_next, tid, TAF_TYPE_UL) <
					((3 * total_mu_traffic) / (5 * mu_user_count)))) {

					WL_TAFM2(method, "bridge broke "MACF"%s insufficient "
						"traffic\n",
						TAF_ETHERC(scb_taf_next), TAF_TYPE(TAF_TYPE_DL));
					bridge = NULL;
					max_bridge_score = 0;
					inter_traffic_pending = TRUE;
				}
				if (bridge) {
					WL_TAFM2(method, "bridge end "MACF"%s\n",
						TAF_ETHERC(scb_taf_next), TAF_TYPE(TAF_TYPE_UL));
				}
				inter_traffic = inter_traffic_pending;
				break;
			}

			if ((scb_taf_next->info.tech_type[list->type][tid] ==
				TAF_TECH_DONT_ASSIGN) ||
				(TAF_TRAFFIC_EST(scb_taf_next, tid, list->type) == 0)) {

				continue;
			}

			if (bridge) {
				if (TAF_SCORE(scb_taf_next, list->type) > max_bridge_score) {
					WL_TAFM2(method, "bridge broke "MACF"%s\n",
						TAF_ETHERC(scb_taf_next), TAF_TYPE(list->type));
					bridge = NULL;
					max_bridge_score = 0;
					inter_traffic = TRUE;
					break;
				} else {
					WL_TAFM2(method, "bridge contu "MACF"%s\n",
						TAF_ETHERC(scb_taf_next), TAF_TYPE(list->type));
					continue;
				}
			}

			if (!inter_traffic_pending && TAF_OFDMA_OPT(method, BRIDGE_PAIR_UL) &&
				(mu_user_count < taf_info->ulofdma_maxn[bw_idx_dl]) &&
				((max_bridge_score = taf_ias_max_bridge_score(method, scb_taf,
				TAF_TYPE_UL, mu_user_count)) >
				TAF_SCORE(scb_taf_next, list->type))) {

				bridge = list;
				WL_TAFM2(method, "bridge start "MACF"%s\n",
					TAF_ETHERC(scb_taf_next), TAF_TYPE(list->type));
				continue;
			}

			WL_TAFM2(method, "inter traffic "MACF"%s\n",
				TAF_ETHERC(scb_taf_next), TAF_TYPE(list->type));
			inter_traffic = TRUE;
			break;
		}

		if (!list || !scb_taf_next) {
			bridge = NULL;
			WL_TAFM3(method, "no next %u %s item found\n", mu_user_count + 1,
				TAF_TECH_NAME(tech_idx));
			if (bridge) {
				WL_TAFM2(method, "bridge terminated\n");
				bridge = NULL;
			}
			break;
		}

		if (inter_traffic) {
			WL_TAFM1(method, "intermediate traffic ends %s pairing\n",
				TAF_TECH_NAME(tech_idx));
			inter_traffic = FALSE;
			break;
		}

#ifdef WL_MU_GROUP_BSS
		if (TAF_WLCT(taf_info)->mu_group_by_bss &&
			taf_ias_bsscfg_different(method, items, scb_taf_next, mu_user_count)) {

			WL_TAFM2(method, "skipping "MACF" due to bsscfg mismatch\n",
				TAF_ETHERC(scb_taf_next));
			scb_taf_next->info.tech_type[TAF_TYPE_UL][tid] = TAF_TECH_DONT_ASSIGN;
			continue;
		}
#endif /* WL_MU_GROUP_BSS */

		TAF_ASSERT(TAF_TYPE_IS_UL(list->type));
		next_traffic =
			scb_taf_next->info.traffic.est_units[TAF_TRAFFIC_LEVEL1][TAF_TYPE_UL][tid];

		if (bridge || TAF_OFDMA_OPT(method, PAIR)) {
			if (!taf_ias_mu_pair(method, scb_taf, scb_taf_next, TAF_TYPE_UL,
				mu_user_count, bridge != NULL)) {

				if (next_traffic <= bump_mu_traffic &&
					(mu_user_count + 1) * bump_mu_traffic <= time_limit_units) {

					WL_TAFM2(method, MACF" tid %u pairable due to traffic "
						"within range of previous bumped stations\n",
						TAF_ETHERC(scb_taf_next), tid);

				} else if (TAF_OFDMA_OPT(method, MAX_BUMP_UL) &&
					TAF_IAS_UL_WAS_BUMPED(scb_taf_next, tid) &&
					((mu_user_count + 1) * next_traffic) <= time_limit_units) {

					WL_TAFM2(method, MACF" tid %u pairable due to station "
						"bump\n", TAF_ETHERC(scb_taf_next), tid);
				} else {
					bridge = NULL;
					break;
				}
			}
		}

		fraction = (mu_user_count + 1) * next_traffic;

		if (TAF_OFDMA_OPT(method, TOO_SMALLUL) &&
			(next_traffic > bump_mu_traffic) &&
			(fraction < time_limit_units) && (fraction < (min_mu_traffic >> 1))) {

			bridge = NULL;
			WL_TAFM2(method, MACF" tid %u traffic available is too small (%u/%u/%u)\n",
				TAF_ETHERC(scb_taf_next), tid, fraction, time_limit_units,
				min_mu_traffic);
			break;
		}
		if (TAF_OFDMA_OPT(method, TOO_LARGEUL) &&
			(((mu_user_count + 1) * min_mu_traffic) < time_limit_units) &&
			(next_traffic > time_limit_units)) {

			bridge = NULL;
			WL_TAFM2(method, MACF" tid %u traffic available too large for pairing "
				"(%u/%u)\n",
				TAF_ETHERC(scb_taf_next), tid, time_limit_units, min_mu_traffic);
			break;
		}

		if (bridge) {
			bool bridged = taf_ias_bridge_list(method, list, bridge, tid);

			if (!bridged) {
				WL_TAFM2(method, "failed to bridge intermediate traffic\n");
				bridge = NULL;
				break;
			}
		}

		WL_TAFM2(method, "next %s item %sis "MACF"%s %u units tid %u score "
			"%u, rel_score %u%s\n",
			TAF_TECH_NAME(tech_idx), bridge ? "(bridged) " : "",
			TAF_ETHERC(scb_taf_next),
			TAF_TYPE(list->type), next_traffic, tid,
			scb_taf_next->score[TAF_TYPE_UL],
			scb_taf_next->info.scb_stats.ias.data.relative_score[TAF_TYPE_UL],
			TAF_IAS_UL_WAS_BUMPED(scb_taf_next, tid) ? " was bumped" : "");

		items[mu_user_count] = scb_taf_next;

		if (next_traffic < min_mu_traffic) {
			min_mu_traffic = next_traffic;
		}

		if (TAF_OFDMA_OPT(method, MAX_BUMP_UL) &&
			TAF_IAS_UL_WAS_BUMPED(scb_taf_next, tid) &&
			(next_traffic > bump_mu_traffic)) {

			bump_mu_traffic = next_traffic;
		}
		bw_idx_max = MAX(bw_idx_max, taf_bw_idx_ul_of(scb_taf));
		bw_idx_min = MIN(bw_idx_min, taf_bw_idx_ul_of(scb_taf));

		mu_user_count++;

		total_mu_traffic = MAX(min_mu_traffic, bump_mu_traffic) * mu_user_count;

		if ((bridge || TAF_OFDMA_OPT(method, MAXN_REL_UL)) &&
			(mu_user_count >= taf_info->ulofdma_maxn[bw_idx_dl])) {
			bridge = NULL;
			WL_TAFM2(method, "ending due to maxN mu_user_count (%u)\n", mu_user_count);
			break;
		}

		bridge = NULL;
		if (mu_user_count >= TAF_MAX_MU_OFDMA || (mu_user_count >= admit_count)) {
			WL_TAFM2(method, "ending due to mu_user_count limit (%u)\n", mu_user_count);
			break;
		}
	}

	mu_user_count = MIN(mu_user_count, taf_info->ulofdma_maxn[bw_idx_dl]);

	if (mu_user_count == 1) {
		WL_TAFM2(method, "only 1 %s user\n", TAF_TECH_NAME(tech_idx));
		return FALSE;
	}

	if (TAF_OFDMA_OPT(method, UL_ODD) && !uni_state->free_release &&
			TAF_ODD_USERS(mu_user_count)) {

		WL_TAFM2(method, "%u odd-user optimisation\n", mu_user_count);
		do {
			mu_user_count--;
			uni_state->active_mu_count[tech_idx][tid]--;
			items[mu_user_count]->info.tech_type[TAF_TYPE_UL][tid] =
				TAF_TECH_DONT_ASSIGN;
		} while (TAF_ODD_USERS(mu_user_count));

		TAF_ASSERT(mu_user_count >= 2);
	}

	TAF_ASSERT(uni_state->active_mu_count[tech_idx][tid] >= mu_user_count);
	uni_state->active_mu_count[tech_idx][tid] -= mu_user_count;

	if (!inter_traffic) {
		uint16* rel_limit_p = ias_cfg(method).mu_user_rel_limit[tech_idx];
		uint32 user_rel_limit = TAF_MICROSEC_TO_UNITS(rel_limit_p[mu_user_count - 1]);

		user_time_limit_units = time_limit_units / mu_user_count;

		if (TAF_OFDMA_OPT(method, UL_OBOOST) && (bw_idx_dl == TAF_BW_160MHZ) &&
			(bw_idx_max == TAF_BW_80MHZ) && (bw_idx_max == bw_idx_min) &&
			!TAF_ODD_USERS(mu_user_count)) {
			/* this is a group of stations supporting only 80MHz MU1 UL trigger but
			 * capable of partaking in full 160MHz channel
			 */
			if (taf_info->super_active) {
				WL_TAFM2(method, "OBOOST %u -> %u\n",
					user_time_limit_units, user_time_limit_units * 2);
				user_time_limit_units *= 2;
				user_rel_limit *= 2;
			} else {
				WL_TAFM2(method, "OBOOST\n");
			}
			score_adj = (TAF_IAS_SCORE_ADJ_NORM * 17) / 32;
		}

		user_time_limit_units = MIN(user_time_limit_units, min_mu_traffic);

		if (user_rel_limit && user_time_limit_units > user_rel_limit) {
			WL_TAFM2(method, "%s %u limiting to %uus (%u)\n",
				TAF_TECH_NAME(tech_idx), mu_user_count,
				TAF_UNITS_TO_MICROSEC(user_rel_limit), user_rel_limit);

			user_time_limit_units = user_rel_limit;
		}

		if (ias_cfg(method).release_limit > 0) {
			uint32 global_rel_limit =
				TAF_MICROSEC_TO_UNITS(ias_cfg(method).release_limit);
			user_time_limit_units = MIN(user_time_limit_units, global_rel_limit);
		}

		WL_TAFM1(method, "final %s: %u users, %u traffic per user, "
			"bw_idx %u - maxN %u%s\n",
			TAF_TECH_NAME(tech_idx), mu_user_count, user_time_limit_units,
			bw_idx_dl, taf_info->ulofdma_maxn[bw_idx_dl],
			(bump_mu_traffic > 0) ? " max bumped" : "");
	} else {
		WL_TAFM4(method, "intermediate traffic so sweep this %s release\n",
			TAF_TECH_NAME(tech_idx));
		tech_idx = TAF_TECH_DONT_ASSIGN;
		user_time_limit_units = 0;
	}

	total_mu_traffic = taf_ias_tech_alloc(method, items, mu_user_count, user_time_limit_units,
		tech_idx, ++uni_state->pairing_id, bump_mu_traffic > 0, tid, score_adj,
		TAF_TYPE_UL);

	if (total_mu_traffic > time_limit_units) {
		uni_state->extend.window_dur_units += total_mu_traffic - time_limit_units;

		WL_TAFM2(method, "%s extend units %u\n", TAF_TECH_NAME(tech_idx),
			total_mu_traffic - time_limit_units);
	}

	if (uni_state->last_paired[TAF_TYPE_UL] == 0) {
		uni_state->last_paired[TAF_TYPE_UL] = uni_state->pairing_id;
	}
	return TRUE;
}
#endif /* TAF_ENABLE_UL */

static bool BCMFASTPATH taf_ias_dl_mimo_suitable(taf_scb_cubby_t *scb_taf, int bw_idx,
	uint32 streams_max, int tid, taf_tech_type_t tech_idx)
{
	wlc_info_t* wlc = TAF_WLCC(scb_taf);
	uint32 streams;
	bool is_ampdu = (scb_taf->info.linkstate[TAF_SOURCE_AMPDU][tid] == TAF_LINKSTATE_ACTIVE);

	/* skip if it an RSB */
	if (TAF_IS_WDS_STA(scb_taf)) {

		return FALSE;
	}
#if TAF_ENABLE_MLO_V1
	if (!TAB_ENABLED(scb_taf->method->taf_info) && TAF_IS_MLO(scb_taf) &&
		!IS_MLO_LINK_TID_ACTIVE(scb_taf->method->taf_info, MLO_MAP_LINKID, tid)) {
		return FALSE;
	}
#endif
#if TAF_ENABLE_DELEGATE
	if (!is_ampdu && (scb_taf->info.source_use_mask & (1 << TAF_SOURCE_DELEGATE_L2))) {
		is_ampdu = taf_is_ba_on_for_tid(scb_taf, tid);
	}
#endif
	if ((scb_taf->info.mu_tech_en[tech_idx] & scb_taf->info.tid_enabled & (1 << tid)) == 0) {
		WL_TAFC(scb_taf, "tid %d here %d\n", tid, __LINE__);

		return FALSE;
	}
	if (scb_taf->info.inoperative || TAF_IS_SUSPENDED(scb_taf, tid, TAF_TYPE_DL)) {
		WL_TAFC(scb_taf, "tid %d here %d\n", tid, __LINE__);
		return FALSE;
	}
	if (scb_taf->info.tech_type[TAF_TYPE_DL][tid] < TAF_TECH_UNASSIGNED) {
		WL_TAFC(scb_taf, "tid %d here %d\n", tid, __LINE__);
		return FALSE;
	}
	if (SCB_MARKED_DEL(scb_taf->scb) || SCB_DEL_IN_PROGRESS(scb_taf->scb)) {
		WL_TAFC(scb_taf, "tid %d here %d\n", tid, __LINE__);
		return FALSE;
	}
#if TAF_ENABLE_PSQ_PULL && TAF_ENABLE_SQS_PULL
	/* for SQS platform, don't MU pair stations having PSQ packets available */
	if (scb_taf->info.traffic.count[TAF_SOURCE_PSQ][tid] != 0) {
		WL_TAFC(scb_taf, "tid %d here %d\n", tid, __LINE__);
		return FALSE;
	}
#endif
	if (!is_ampdu) {
		WL_TAFC(scb_taf, "tid %d here %d\n", tid, __LINE__);
		return FALSE;
	}
	if (TAF_TRAFFIC_EST(scb_taf, tid, TAF_TYPE_DL) == 0) {
		WL_TAFC(scb_taf, "tid %d here %d\n", tid, __LINE__);
		return FALSE;
	}
	if (taf_bw_idx_dl(scb_taf) != bw_idx) {
		WL_TAFC(scb_taf, "tid %d here %d\n", tid, __LINE__);
		return FALSE;
	}
	if ((streams = taf_nss_dl(scb_taf)) >= streams_max || (streams_max == 4 && streams == 3)) {
		WL_TAFC(scb_taf, "tid %d here %d\n", tid, __LINE__);
		return FALSE;
	}

#if TAF_ENABLE_TAB
	// if (TAB_ENABLED(scb_taf->method->taf_info)) {
	//	if (!TAF_L2_ALLOW(scb_taf, tid) && TAF_L2_IS_FULL(scb_taf, tid) &&
	//		!TAF_CAN_L2_FORCE(scb_taf, tid)) {

	//		WL_TAFC(scb_taf, "tid %d cannot rel full puq\n", tid);
	//		WL_TAFC(scb_taf, "tid %d here %d\n", tid, __LINE__);
	//		return FALSE;
	//	}
	// }
	if (TAB_ENABLED(scb_taf->method->taf_info)) {
		taf_ias_sched_data_t* ias_sched = TAF_IAS_TID_STATE(scb_taf, tid);
		if (ias_sched->lock_out_short_timestamp) {
			uint32 lock_out_elapsed =
				TAF_SHORT_NOWTIME_ELAPSED(ias_sched->lock_out_short_timestamp,
				taf_timestamp(scb_taf->method->taf_info));

			/* NB short time stamp are 1000us resolution */
			if (lock_out_elapsed < 2000) { /* 2 millisecond block */
				WL_TAFM2(scb_taf->method, MACF" tid %u, lock_out\n",
				TAF_ETHERC(scb_taf), tid);
				return FALSE;
			}
		}
	}
#endif /* TAF_ENABLE_TAB */

	if (!TAB_ENABLED(scb_taf->method->taf_info)) {
		uint16 ratespec_mask = (1 << TAF_RSPEC_MU_DL_INSTANT);
#if TAF_ENABLE_MU_BOOST
		if (!TAF_IS_MLO(scb_taf)) {
			ratespec_mask |= (1 << TAF_RSPEC_MU_DL_BOOST);
		}
#endif
		if ((ratespec_mask & scb_taf->info.scb_stats.global.rdata.ratespec_mask) == 0) {
			WL_TAFM2(scb_taf->method, MACF" no rate info\n", TAF_ETHERC(scb_taf));

			WL_TAFC(scb_taf, "tid %d here %d\n", tid, __LINE__);
			return FALSE;
		}
	}
#if TAF_ENABLE_HIGHPRIO
	if ((TAF_IAS_TID_STATE(scb_taf, tid))->important) {
		WL_TAFC(scb_taf, "tid %d here %d\n", tid, __LINE__);
		return FALSE;
	}
#endif
#ifdef WLCFP
	/* CFP capable flow and temporarily fast path disabled */
	if (TAF_CFP_MUST_SEED(scb_taf, tid)) {

		WL_TAFC(scb_taf, "tid %d here %d\n", tid, __LINE__);
		return FALSE;
	}
#endif /* WLCFP */
	BCM_REFERENCE(wlc);

	return TRUE;
}

#if TAF_ENABLE_NSS_ROTN
static void BCMFASTPATH taf_ias_compute_nss_score(
		taf_method_info_t* method, taf_scb_cubby_t* scb_taf, int tid)
{
	scb_taf->nss_score = taf_ias_tx_nssairc(scb_taf); /* ratio of NSS and Airtime */
}
#endif

static bool BCMFASTPATH taf_ias_dl_mimo(taf_method_info_t* method, taf_tech_type_t tech_idx,
	taf_list_t *list, taf_ias_uni_state_t *uni_state, int tid)
{
	taf_scb_cubby_t *items[TAF_MAX_MU_MIMO];
	uint32 traffic_estimate[TAF_MAX_MU_MIMO];
	taf_scb_cubby_t *scb_taf = NULL;
	taf_scb_cubby_t *scb_taf_next = NULL;
	uint32 mu_user_count = 1;
	uint32 time_limit_units;
	uint32 streams = 0;
	uint32 streams_max = TAF_WLCM(method)->stf->op_txstreams;
	uint32 min_mu_traffic;
	uint32 max_mu_traffc;
	int  bw_idx;
	uint32 orig_release;
	uint32 total_mu_traffic;
	uint32 release_len;
	taf_list_t* bridge = NULL;
	bool inter_traffic = FALSE;
	uint32 admit_count = uni_state->active_mu_count[tech_idx][tid];
	taf_ias_group_info_t* ias_info;
#if TAF_ENABLE_TAB
	bool  tab_en = TAB_ENABLED(method->taf_info);
	uint32 max_mu_seen = 0;
	taf_ias_sched_data_t* ias_sched;
#endif

	TAF_ASSERT(list != NULL);

	scb_taf = list->scb_taf;
	TAF_ASSERT(scb_taf);

	if (!TAF_TYPE_IS_DL(list->type) || streams_max < 2) {
		return FALSE;
	}

	TAF_ASSERT(TAF_TECH_IDX_IS_DLMIMO(tech_idx));
	TAF_ASSERT(ias_cfg(method).mu_user_rel_limit[tech_idx]);

	time_limit_units = taf_ias_window_remain(method, uni_state, TAF_TYPE_DL);

	if (time_limit_units == 0) {
		return FALSE;
	}

#if TAF_ENABLE_TAB
	if (!(ias_sched = TAF_IAS_TID_STATE(scb_taf, tid))) {
		TAF_ASSERT(0);
		return FALSE;
	}
	if (TAF_L2_IS_FULL(scb_taf, tid)) {

		TAF_SET_L2_FORCE(scb_taf, tid);
	}
#endif

	bw_idx = taf_bw_idx_dl(scb_taf);
	if (!taf_ias_dl_mimo_suitable(scb_taf, bw_idx, streams_max, tid, tech_idx)) {

		return FALSE;
	}

	/* need to re-evaluate traffic according to MU rate info */
	traffic_estimate[0] =
		taf_ias_check_upd_rate(scb_taf, tech_idx, tid, uni_state, TAF_TYPE_DL);

#if TAF_ENABLE_TAB
	if (tab_en) {
		max_mu_seen = ias_sched->mu_stat;
	}
#endif

	WL_TAFM2(method, "this %s item is "MACF"%s MU %6u units tid %u, "
#if TAF_ENABLE_TAB
		"max mu seen %d, "
#endif
		"rel score %4u, mu rate %ux%2u(%u), su rate %ux%2u(%u)  (opt 0x%x)\n",
		TAF_TECH_NAME(tech_idx), TAF_ETHERC(scb_taf), TAF_TYPE(TAF_TYPE_DL),
		traffic_estimate[0], tid,
#if TAF_ENABLE_TAB
		TAF_MU_STAT_ROUNDUP(max_mu_seen),
#endif
		scb_taf->info.scb_stats.ias.data.relative_score[TAF_TYPE_DL], taf_nss_mu(scb_taf),
		taf_mcs_mu(scb_taf), taf_encode_mu(scb_taf), taf_nss_dl(scb_taf),
		taf_mcs_dl(scb_taf), taf_encode_dl(scb_taf), ias_cfg(method).mu_mimo_opt);

	streams = 1;

	items[0] = scb_taf;
	orig_release = traffic_estimate[0];

	ias_info = TAF_IAS_METHOD_GROUP_INFO(scb_taf->method);
	BCM_REFERENCE(ias_info);

#if TAF_ENABLE_NSS_ROTN
	if (TAF_IAS_OPT(ias_info, NSS_FLAG)) {
		taf_ias_compute_nss_score(method, scb_taf, tid);
	}
#endif

	min_mu_traffic = orig_release;
	max_mu_traffc = orig_release;
	total_mu_traffic = orig_release;

	while (list && (mu_user_count < admit_count)) {
		uint32 max_bridge_score = 0;
		bool inter_traffic_pending = FALSE;
		bool sweep = FALSE;

		for (list = list->next; list && (mu_user_count < admit_count); list = list->next) {
			scb_taf_next = list->scb_taf;

			if (scb_taf_next->info.inoperative) {
				WL_TAFM3(method, "skipping "MACF" in ps mode\n",
					TAF_ETHERC(scb_taf_next));
				continue;
			}

			if (TAF_TYPE_IS_DL(list->type) &&
				taf_ias_dl_mimo_suitable(scb_taf_next, bw_idx, streams_max,
					tid, tech_idx)) {

				if ((sweep || bridge) &&
					(taf_ias_check_upd_rate(scb_taf_next, tech_idx, tid,
					uni_state, TAF_TYPE_DL) <
					((3 * total_mu_traffic) / (5 * mu_user_count)))) {

					WL_TAFM2(method, "%s broke "MACF"%s insufficient traffic\n",
						bridge ? "bridge" : "sweep",
						TAF_ETHERC(scb_taf_next), TAF_TYPE(TAF_TYPE_DL));
					bridge = NULL;
					max_bridge_score = 0;
					sweep = FALSE;
					inter_traffic_pending = TRUE;
				}
				if (bridge) {
					WL_TAFM2(method, "bridge ended "MACF"%s\n",
						TAF_ETHERC(scb_taf_next), TAF_TYPE(TAF_TYPE_DL));
				}
				inter_traffic = inter_traffic_pending;
				break;
			}

			if ((scb_taf_next->info.tech_type[list->type][tid] ==
				TAF_TECH_DONT_ASSIGN) ||
				(TAF_TRAFFIC_EST(scb_taf_next, tid, list->type) == 0)) {

				continue;
			}

			if (bridge) {
				if (TAF_SCORE(scb_taf_next, list->type) > max_bridge_score) {
					WL_TAFM2(method, "bridge broke "MACF"%s\n",
						TAF_ETHERC(scb_taf_next), TAF_TYPE(list->type));
					bridge = NULL;
					max_bridge_score = 0;

					if ((mu_user_count < (streams_max - 1)) &&
						(mu_user_count < admit_count) &&
						TAF_MIMO_OPT(method, SWEEP)) {

						WL_TAFM2(method, "try sweeping\n");
						inter_traffic_pending = TRUE;
						sweep = TRUE;
						continue;
					}
					inter_traffic = TRUE;
					break;
				} else {
					WL_TAFM2(method, "bridge contu "MACF"%s\n",
						TAF_ETHERC(scb_taf_next), TAF_TYPE(list->type));
					continue;
				}
			}

			if (!inter_traffic_pending && TAF_MIMO_OPT(method, BRIDGE_PAIR_DL) &&
				(mu_user_count < streams_max) &&
				((max_bridge_score = taf_ias_max_bridge_score(method, scb_taf,
				TAF_TYPE_DL, mu_user_count)) >
				TAF_SCORE(scb_taf_next, list->type))) {

				bridge = list;
				WL_TAFM2(method, "bridge start "MACF"%s\n",
					TAF_ETHERC(scb_taf_next), TAF_TYPE(list->type));
				continue;
			}

			WL_TAFM2(method, "inter traffic "MACF"%s\n",
				TAF_ETHERC(scb_taf_next), TAF_TYPE(list->type));

			if (mu_user_count >= streams_max) {
				inter_traffic = TRUE;
				break;
			}

			if (TAF_MIMO_OPT(method, SWEEP)) {
				if (!sweep) {
					inter_traffic_pending = TRUE;
					sweep = TRUE;
					WL_TAFM2(method, "try sweeping\n");
				}
				continue;
			}
			inter_traffic = TRUE;
			break;

		}

		if (!list || !scb_taf_next) {
			WL_TAFM3(method, "no next %u %s item found\n", mu_user_count + 1,
				TAF_TECH_NAME(tech_idx));
			if (bridge) {
				WL_TAFM2(method, "bridge terminated\n");
				bridge = NULL;
			}
			break;
		}

		if (inter_traffic && !sweep) {
			WL_TAFM1(method, "intermediate traffic ends %s pairing\n",
				TAF_TECH_NAME(tech_idx));
			inter_traffic = FALSE;
			break;
		}

#ifdef WL_MU_GROUP_BSS
		if (TAF_WLCM(method)->mu_group_by_bss &&
			taf_ias_bsscfg_different(method, items, scb_taf_next, mu_user_count)) {

			WL_TAFM2(method, "skipping "MACF" due to bsscfg mismatch\n",
				TAF_ETHERC(scb_taf_next));
			scb_taf_next->info.tech_type[TAF_TYPE_DL][tid] = TAF_TECH_DONT_ASSIGN;
			continue;
		}
#endif /* WL_MU_GROUP_BSS */

		TAF_ASSERT(TAF_TYPE_IS_DL(list->type));
		TAF_ASSERT(!bridge || !sweep);

		if (bridge || TAF_MIMO_OPT(method, PAIR) ||
#if TAF_ENABLE_TAB
			(tab_en && TAF_TAB_OPT(ias_info, MU_PAIR) &&
			(mu_user_count + 1) > TAF_MU_STAT_ROUNDUP(max_mu_seen)) ||
			(!tab_en && (mu_user_count >= streams_max) &&
			TAF_MIMO_OPT(method, PAIR_MAXMU)))
#else
			((mu_user_count >= streams_max) &&
			TAF_MIMO_OPT(method, PAIR_MAXMU)))
#endif
		{

			if (!taf_ias_mu_pair(method, scb_taf, scb_taf_next, TAF_TYPE_DL,
				mu_user_count, bridge != NULL)) {
				bridge = NULL;
				break;
			}
		}

		if (bridge) {
			bool bridged = taf_ias_bridge_list(method, list, bridge, tid);

			if (!bridged) {
				WL_TAFM2(method, "failed to bridge intermediate traffic\n");
				bridge = NULL;
				break;
			}
		}
		items[mu_user_count] = scb_taf_next;

#if TAF_ENABLE_NSS_ROTN
		if (TAF_IAS_OPT(ias_info, NSS_FLAG)) {
			/* For NSS2 rotation */
			taf_ias_compute_nss_score(method, scb_taf_next, tid);
		}
#endif
#if TAF_ENABLE_MLO_V1
		if (!TAB_ENABLED(method->taf_info)) {
			scb_taf_next->info.mlo_link_info.release_len_scale_down = FALSE;
		}
#endif
		traffic_estimate[mu_user_count] =
			taf_ias_check_upd_rate(scb_taf_next, tech_idx, tid, uni_state, TAF_TYPE_DL);

		++streams;

		total_mu_traffic += traffic_estimate[mu_user_count];

		max_mu_traffc = MAX(max_mu_traffc, traffic_estimate[mu_user_count]);
		min_mu_traffic = MIN(min_mu_traffic, traffic_estimate[mu_user_count]);

#if TAF_ENABLE_TAB
		if (tab_en) {
			taf_ias_sched_data_t* ias_sched_next = TAF_IAS_TID_STATE(scb_taf_next, tid);

			max_mu_seen = MAX(max_mu_seen, ias_sched_next->mu_stat);
		}
#endif

		WL_TAFM2(method, "next %s item %sis "MACF"%s MU %6u units tid %u, "
#if TAF_ENABLE_TAB
			"max mu seen %d, "
#endif
			"rel_score %4u, mu rate %ux%2u(%u), su rate %ux%2u(%u) %s\n",
			TAF_TECH_NAME(tech_idx), bridge ? "(bridged) " : "",
			TAF_ETHERC(scb_taf_next), TAF_TYPE(list->type),
			traffic_estimate[mu_user_count], tid,
#if TAF_ENABLE_TAB
			TAF_MU_STAT_ROUNDUP(max_mu_seen),
#endif
			scb_taf_next->info.scb_stats.ias.data.relative_score[TAF_TYPE_DL],
			taf_nss_mu(scb_taf_next), taf_mcs_mu(scb_taf_next), taf_encode_mu(scb_taf),
			taf_nss_dl(scb_taf_next), taf_mcs_dl(scb_taf_next), taf_encode_dl(scb_taf),
			inter_traffic ? "(inter)" : "");

		mu_user_count++;

		if (mu_user_count >= TAF_MAX_MU_MIMO || (mu_user_count >= admit_count) ||
#if TAF_ENABLE_TAB
			(tab_en && (mu_user_count >= TAF_MAX_MU_MIMO_TAB)) ||
#endif
			(sweep && !bridge) ||
			((mu_user_count >= streams_max) &&
			(TAF_MODE_IS_LAT(method->taf_info) ||
			bridge || TAF_MIMO_OPT(method, MAX_STREAMS)))) {

			bridge = NULL;

			WL_TAFM2(method, "ending %s due to mu_user_count of %u\n",
				TAF_TECH_NAME(tech_idx), mu_user_count);
			break;
		}
		bridge = NULL;
	}

	if (mu_user_count == 1) {
		WL_TAFM2(method, "only 1 %s user\n", TAF_TECH_NAME(tech_idx));
		return FALSE;
	}

	TAF_ASSERT(uni_state->active_mu_count[tech_idx][tid] >= mu_user_count);
	uni_state->active_mu_count[tech_idx][tid] -= mu_user_count;
#if TAF_ENABLE_MLO_V1
	if (!TAB_ENABLED(method->taf_info)) {
		scb_taf->info.mlo_link_info.release_len_scale_down = FALSE;
	}
#endif

#if TAF_ENABLE_NSS_ROTN
	/* NSS recommendation */
	if (!TAB_ENABLED(method->taf_info) && (TAF_IAS_OPT(ias_info, NSS_FLAG)) &&
		(mu_user_count > 1)) {

		int nss_score = 0;
		taf_scb_cubby_t* tmp_scb_taf = NULL; /* STA with lowest NSS score */
		int item_index = 0;
		taf_scb_cubby_t* tmp_next_scb_taf = NULL; /* STA with next lowest score */
		int num_sta_1_1 = 0;
		int i = 0;

		for (i = 0; i < mu_user_count; i++) {
			scb_taf = items[i];

			if (taf_nss_dl(scb_taf) <= 1) { /* skip if the STA supports only 1 stream */
				continue;
			}

			if (tmp_scb_taf == NULL) {
				nss_score = scb_taf->nss_score;
				tmp_scb_taf = scb_taf;
				item_index = i;
			}
			else {
				if (scb_taf->nss_score < nss_score) {
					nss_score = scb_taf->nss_score;
					tmp_scb_taf = scb_taf;
					item_index = i;
				}
			}

			ias_sched = (taf_ias_sched_data_t*) (TAF_IAS_TID_STATE(scb_taf, 0));
			if (ias_sched == NULL) {
				continue;
			}

			/* Reset packet release rate if allocated based on NSS 2 */
			if (ias_sched->nss_flag == 1) {
				uint32 prev_traffic_estimate;
				uint32 delta = 0;

				prev_traffic_estimate = traffic_estimate[i];

				ias_sched->nss_flag = 0;

				traffic_estimate[item_index] =
					taf_ias_check_upd_rate(scb_taf, tech_idx, tid,
						uni_state, TAF_TYPE_DL);

				total_mu_traffic += (traffic_estimate[i] - prev_traffic_estimate);

				if (prev_traffic_estimate > traffic_estimate[i]) {
					delta = prev_traffic_estimate - traffic_estimate[i];
				}

				total_mu_traffic = total_mu_traffic - delta;
				max_mu_traffc = MAX(max_mu_traffc, traffic_estimate[i]);
				min_mu_traffic = MIN(min_mu_traffic, traffic_estimate[i]);
			}
			ias_sched->nss_flag = 0;

			scb_taf->bit_pos = (scb_taf->bit_pos + 1) % TAF_NSS2_REQ_HIST_WINDOW;
			scb_taf->nss_req_hist = scb_taf->nss_req_hist & ~(1 << scb_taf->bit_pos);
		}

		/* Atleast one STA is NSS2 capable and
		   tmp_scb_taf is the STA with lowest NSS2 score
		*/
		if (tmp_scb_taf) {
			/* Search for next STA with low NSS score */
			for (i = 0; i < mu_user_count; i++) {
				scb_taf = items[i];

				/* skip if the STA supports only 1 stream */
				if (scb_taf == tmp_scb_taf || taf_nss_dl(scb_taf) <= 1) {
					if (taf_nss_dl(scb_taf) <= 1) {
						num_sta_1_1++;
					}
					continue;
				}

				if (tmp_next_scb_taf == NULL) {
					nss_score = scb_taf->nss_score;
					tmp_next_scb_taf = scb_taf;
				}
				else {
					if (scb_taf->nss_score < nss_score) {
						nss_score = scb_taf->nss_score;
						tmp_next_scb_taf = scb_taf;
					}
				}
			}

			/* Skip NSS rotation. if the NSS scores of bottom two STA are close  */
			if (tmp_next_scb_taf &&
				(tmp_next_scb_taf->nss_score - tmp_scb_taf->nss_score) <=
					ias_cfg(method).mu_nss2_thr) {
				tmp_scb_taf = NULL;
			}
		}

		if (tmp_scb_taf) {
			uint32 prev_traffic_estimate;
			uint32 delta = 0;
			int avg = 0;

			for (i = 0; i < TAF_NSS2_REQ_HIST_WINDOW; i++) {
				if (i == tmp_scb_taf->bit_pos) {
					continue;
				}
				avg = avg + ((tmp_scb_taf->nss_req_hist & (1 << i)) >> i) + 1;
			}

			avg = (avg * 100) / (TAF_NSS2_REQ_HIST_WINDOW - 1);

			if (avg < taf_ias_tx_nss100(tmp_scb_taf)) {

				ias_sched =
					(taf_ias_sched_data_t*) (TAF_IAS_TID_STATE(tmp_scb_taf, 0));
				ias_sched->nss_flag = 1;

				tmp_scb_taf->nss_req_hist = tmp_scb_taf->nss_req_hist |
					(1 << (tmp_scb_taf->bit_pos));

				streams++;

				/* Update packet release for the STA with NSS2 */
				prev_traffic_estimate = traffic_estimate[item_index];

				traffic_estimate[item_index] = taf_ias_check_upd_rate(
						tmp_scb_taf, tech_idx, tid, uni_state, TAF_TYPE_DL);

				total_mu_traffic +=
					(traffic_estimate[item_index] - prev_traffic_estimate);

				if (prev_traffic_estimate > traffic_estimate[item_index]) {
					delta = prev_traffic_estimate -
						traffic_estimate[item_index];
				}

				/* Update aggregate release rate */
				total_mu_traffic = total_mu_traffic - delta;
				max_mu_traffc =
					MAX(max_mu_traffc, traffic_estimate[item_index]);
				min_mu_traffic =
					MIN(min_mu_traffic, traffic_estimate[item_index]);

				/* if true - need to evict a user from the
					already scheduled MU list
				*/
				if (mu_user_count >= streams_max) {
					int high = 0;
					int idx = mu_user_count;
					int j = 0;

					for (j = 0; j < mu_user_count; j++) {
						scb_taf = items[j];

						if (scb_taf != tmp_scb_taf &&
								scb_taf->score[TAF_TYPE_DL] >
								high) {
							high = scb_taf->score[TAF_TYPE_DL];
							idx = j;
						}
					}

					if (idx != mu_user_count) {
						total_mu_traffic =
							total_mu_traffic - traffic_estimate[idx];
						for (; idx < mu_user_count-1; idx++) {
							traffic_estimate[idx] =
								traffic_estimate[idx+1];
							items[idx] = items[idx+1];
						}
						mu_user_count--;
						streams--;
						max_mu_traffc = traffic_estimate[0];
						min_mu_traffic = traffic_estimate[0];

						for (idx = 1; idx < mu_user_count; idx++) {
							max_mu_traffc = MAX(max_mu_traffc,
								traffic_estimate[idx]);
							min_mu_traffic = MIN(min_mu_traffic,
								traffic_estimate[idx]);
						}
					}
				}
			}
		}
	}
#endif /* TAF_ENABLE_NSS_ROTN */

	if (!inter_traffic) {
		uint16* rel_limit_p = ias_cfg(method).mu_user_rel_limit[tech_idx];
		uint32 user_rel_limit = rel_limit_p ?
			TAF_MICROSEC_TO_UNITS(rel_limit_p[mu_user_count - 1]) : 0;

		TAF_ASSERT(bridge == NULL);

		if (TAF_MIMO_OPT(method, MEAN)) {
			release_len = total_mu_traffic / mu_user_count;

		} else if (TAF_MIMO_OPT(method, MIN)) {
			release_len = min_mu_traffic;

		} else if (TAF_MIMO_OPT(method, MEDIAN)) {
			release_len = (min_mu_traffic + max_mu_traffc) / 2;

		} else {
			release_len = max_mu_traffc;
		}

		if (user_rel_limit && release_len > user_rel_limit) {
			WL_TAFM2(method, "%s release %u limiting to %uus (%u)\n",
				TAF_TECH_NAME(tech_idx), mu_user_count,
				TAF_UNITS_TO_MICROSEC(user_rel_limit), user_rel_limit);

			release_len = user_rel_limit;
		}

		if (release_len > time_limit_units) {
			WL_TAFM2(method, "mu-mimo release limiting to remaining window %uus (%u)\n",
				TAF_UNITS_TO_MICROSEC(time_limit_units), time_limit_units);
			release_len = time_limit_units;
		}

		if (ias_cfg(method).release_limit > 0 &&
			release_len > ias_cfg(method).release_limit) {

			uint32 global_rel_limit =
				TAF_MICROSEC_TO_UNITS(ias_cfg(method).release_limit);

			WL_TAFM2(method, "mu-mimo release limiting to global limit %uus (%u)\n",
				ias_cfg(method).release_limit, global_rel_limit);
			release_len = global_rel_limit;
		}

		WL_TAFM1(method, "final %s: %u users, %u/%u min/max "
			"traffic, %u per user\n", TAF_TECH_NAME(tech_idx), mu_user_count,
			min_mu_traffic, max_mu_traffc, release_len);
	} else {
		WL_TAFM1(method, "intermediate traffic so sweep this %s release\n",
			TAF_TECH_NAME(tech_idx));
		tech_idx = TAF_TECH_DONT_ASSIGN;
		release_len = 0;
	}

	total_mu_traffic = taf_ias_tech_alloc(method, items, mu_user_count, release_len, tech_idx,
		++uni_state->pairing_id, FALSE, tid, 0, TAF_TYPE_DL);

#if TAF_ENABLE_MLO_V1
	if (!TAB_ENABLED(method->taf_info)) {
		uni_state->mlo.allocated_units_per_link[MLO_MAP_LINKID] += total_mu_traffic;
		uni_state->mlo.reference_link = MLO_MAP_LINKID;
		uni_state->mlo.reference_bw =
			wlc_rspec_bw_mhz(scb_taf->info.scb_stats.global.rdata.
				rate[TAF_RSPEC_SU_DL].rspec);
	}
#endif /* TAF_ENABLE_MLO_V1 */

	if (total_mu_traffic > time_limit_units) {
		uni_state->extend.mu_window_dur_units += total_mu_traffic - time_limit_units;

		WL_TAFM2(method, "%s extend units %u\n", TAF_TECH_NAME(tech_idx),
			total_mu_traffic - time_limit_units);
	}

	return TRUE;
}
#endif /* TAF_ENABLE_MU_TX */

#if TAF_ENABLE_UL
static bool BCMFASTPATH taf_ias_ul_mimo_suitable(taf_scb_cubby_t *scb_taf, int bw_idx,
	uint32 streams_max, int tid, taf_tech_type_t tech_idx)
{
	uint32 streams;
	uint16 ratespec_mask;

	if ((scb_taf->info.mu_tech_en[tech_idx] & scb_taf->info.tid_enabled & (1 << tid)) == 0) {
		return FALSE;
	}
	if (scb_taf->info.inoperative || TAF_IS_SUSPENDED(scb_taf, tid, TAF_TYPE_UL)) {
		return FALSE;
	}
	if (scb_taf->info.tech_type[TAF_TYPE_UL][tid] < TAF_TECH_UNASSIGNED) {
		return FALSE;
	}
	if (SCB_MARKED_DEL(scb_taf->scb) || SCB_DEL_IN_PROGRESS(scb_taf->scb)) {
		return FALSE;
	}
	if (scb_taf->info.linkstate[TAF_SOURCE_UL][tid] != TAF_LINKSTATE_ACTIVE) {
		return FALSE;
	}
	if (TAF_TRAFFIC_EST(scb_taf, tid, TAF_TYPE_UL) == 0) {
		return FALSE;
	}
	if (taf_bw_idx_ul_mm(scb_taf) != bw_idx) {
		return FALSE;
	}
	if ((streams = taf_nss_ul_mm(scb_taf)) >= streams_max ||
		(streams_max == 4 && streams == 3)) {

		return FALSE;
	}
	ratespec_mask = (1 << TAF_RSPEC_ULMIMO);
	if ((ratespec_mask & scb_taf->info.scb_stats.global.rdata.ratespec_mask) == 0) {
		WL_TAFM2(scb_taf->method, MACF" no rate info\n", TAF_ETHERC(scb_taf));
		return FALSE;
	}
	return TRUE;
}

static bool BCMFASTPATH taf_ias_ul_mimo(taf_method_info_t* method, taf_tech_type_t tech_idx,
	taf_list_t *list, taf_ias_uni_state_t *uni_state, int tid)
{
	taf_scb_cubby_t *items[TAF_MAX_MU_MIMO];
	uint32 traffic_estimate[TAF_MAX_MU_MIMO];
	taf_scb_cubby_t *scb_taf = NULL;
	taf_scb_cubby_t *scb_taf_next = NULL;
	uint32 mu_user_count = 1;
	uint32 time_limit_units;
	uint32 streams = 0;
	uint32 streams_max = TAF_WLCM(method)->stf->op_txstreams;
	uint32 min_mu_traffic;
	uint32 max_mu_traffc;
	int  bw_idx;
	uint32 orig_release;
	uint32 total_mu_traffic;
	uint32 release_len;
	taf_list_t* bridge = NULL;
	bool inter_traffic = FALSE;
	uint32 admit_count = uni_state->active_mu_count[tech_idx][tid];

	scb_taf = list->scb_taf;
	TAF_ASSERT(scb_taf);

	if (!TAF_TYPE_IS_UL(list->type) || streams_max < 2) {
		return FALSE;
	}

	TAF_ASSERT(TAF_TECH_IDX_IS_ULMIMO(tech_idx));
	TAF_ASSERT(ias_cfg(method).mu_user_rel_limit[tech_idx]);

	time_limit_units = taf_ias_window_remain(method, uni_state, TAF_TYPE_UL);

	if (time_limit_units == 0) {
		return FALSE;
	}

	bw_idx = taf_bw_idx_ul_mm(scb_taf);

	if (!taf_ias_ul_mimo_suitable(scb_taf, bw_idx, streams_max, tid, tech_idx)) {
		return FALSE;
	}

	/* need to re-evaluate traffic according to MU rate info */
	traffic_estimate[0] =
		taf_ias_check_upd_rate(scb_taf, tech_idx, tid, uni_state, TAF_TYPE_UL);

	WL_TAFM2(method, "this %s item is "MACF"%s MU %6u units tid %u, "
		"rel score %4u, rate %ux%2u(%u)  (opt %u)\n",
		TAF_TECH_NAME(tech_idx), TAF_ETHERC(scb_taf), TAF_TYPE(TAF_TYPE_UL),
		traffic_estimate[0], tid,
		scb_taf->info.scb_stats.ias.data.relative_score[TAF_TYPE_UL],
		taf_nss_ul_mm(scb_taf), taf_mcs_ul_mm(scb_taf), taf_encode_ul_mm(scb_taf),
		ias_cfg(method).mu_mimo_opt);

	streams = 1;
	items[0] = scb_taf;
	orig_release = traffic_estimate[0];

	min_mu_traffic = orig_release;
	max_mu_traffc = orig_release;
	total_mu_traffic = orig_release;

	while (mu_user_count < admit_count) {
		uint32 max_bridge_score = 0;
		bool inter_traffic_pending = FALSE;
		bool sweep = FALSE;

		for (list = list->next; list && (mu_user_count < admit_count); list = list->next) {
			scb_taf_next = list->scb_taf;

			if (scb_taf_next->info.inoperative) {
				WL_TAFM3(method, "skipping "MACF" in ps mode\n",
					TAF_ETHERC(scb_taf_next));
				continue;
			}

			if (TAF_TYPE_IS_UL(list->type) &&
				taf_ias_ul_mimo_suitable(scb_taf_next, bw_idx, streams_max,
					tid, tech_idx)) {

				if ((sweep || bridge) &&
					(taf_ias_check_upd_rate(scb_taf_next, tech_idx, tid,
					uni_state, TAF_TYPE_UL) <
					((3 * total_mu_traffic) / (5 * mu_user_count)))) {

					WL_TAFM2(method, "%s broke "MACF"%s insufficient traffic\n",
						bridge ? "bridge" : "sweep",
						TAF_ETHERC(scb_taf_next), TAF_TYPE(TAF_TYPE_UL));
					bridge = NULL;
					max_bridge_score = 0;
					sweep = FALSE;
					inter_traffic_pending = TRUE;
				}
				if (bridge) {
					WL_TAFM2(method, "bridge ended "MACF"%s\n",
						TAF_ETHERC(scb_taf_next), TAF_TYPE(TAF_TYPE_UL));
				}
				inter_traffic = inter_traffic_pending;
				break;
			}

			if ((scb_taf_next->info.tech_type[list->type][tid] ==
				TAF_TECH_DONT_ASSIGN) ||
					(TAF_TRAFFIC_EST(scb_taf_next, tid, list->type) == 0)) {
				continue;
			}

			if (bridge) {
				if (TAF_SCORE(scb_taf_next, list->type) > max_bridge_score) {
					WL_TAFM2(method, "bridge broke "MACF"%s\n",
						TAF_ETHERC(scb_taf_next), TAF_TYPE(list->type));
					bridge = NULL;
					max_bridge_score = 0;

					if ((mu_user_count < (streams_max - 1)) &&
						(mu_user_count < admit_count) &&
						TAF_MIMO_OPT(method, SWEEP_UL)) {

						WL_TAFM2(method, "try sweeping\n");
						inter_traffic_pending = TRUE;
						sweep = TRUE;
						continue;
					}
					inter_traffic = TRUE;
					break;
				} else {
					WL_TAFM2(method, "bridge contu "MACF"%s\n",
						TAF_ETHERC(scb_taf_next), TAF_TYPE(list->type));
					continue;
				}
			}

			if (!inter_traffic_pending && TAF_MIMO_OPT(method, BRIDGE_PAIR_UL) &&
				(mu_user_count < streams_max) &&
				((max_bridge_score = taf_ias_max_bridge_score(method, scb_taf,
				TAF_TYPE_UL, mu_user_count)) >
				TAF_SCORE(scb_taf_next, list->type))) {

				bridge = list;
				WL_TAFM2(method, "bridge start "MACF"%s\n",
					TAF_ETHERC(scb_taf_next), TAF_TYPE(list->type));
				continue;
			}

			WL_TAFM2(method, "inter traffic "MACF"%s\n",
				TAF_ETHERC(scb_taf_next), TAF_TYPE(list->type));

			if (mu_user_count >= streams_max) {
				inter_traffic = TRUE;
				break;
			}

			if (TAF_MIMO_OPT(method, SWEEP_UL)) {
				if (!sweep) {
					inter_traffic_pending = TRUE;
					sweep = TRUE;
					WL_TAFM2(method, "try sweeping\n");
				}
				continue;
			}
			inter_traffic = TRUE;
			break;

		}

		if (!list || !scb_taf_next) {
			WL_TAFM3(method, "no next %u %s item found\n", mu_user_count + 1,
				TAF_TECH_NAME(tech_idx));
			if (bridge) {
				WL_TAFM2(method, "bridge terminated\n");
				bridge = NULL;
			}
			break;
		}

		if (inter_traffic && !sweep) {
			WL_TAFM1(method, "intermediate traffic ends %s pairing\n",
				TAF_TECH_NAME(tech_idx));
			inter_traffic = FALSE;
			break;
		}

#ifdef WL_MU_GROUP_BSS
		if (TAF_WLCM(method)->mu_group_by_bss &&
			taf_ias_bsscfg_different(method, items, scb_taf_next, mu_user_count)) {

			WL_TAFM2(method, "skipping "MACF" due to bsscfg mismatch\n",
				TAF_ETHERC(scb_taf_next));
			scb_taf_next->info.tech_type[TAF_TYPE_UL][tid] = TAF_TECH_DONT_ASSIGN;
			continue;
		}
#endif /* WL_MU_GROUP_BSS */

		TAF_ASSERT(TAF_TYPE_IS_UL(list->type));
		TAF_ASSERT(!bridge || !sweep);

		if (bridge || TAF_MIMO_OPT(method, PAIR_UL) ||
			((mu_user_count >= streams_max) && TAF_MIMO_OPT(method, PAIR_MAXMU_UL))) {

			if (!taf_ias_mu_pair(method, scb_taf, scb_taf_next, TAF_TYPE_UL,
				mu_user_count, bridge != NULL)) {
				bridge = NULL;
				break;
			}
		}

		if (bridge) {
			bool bridged = taf_ias_bridge_list(method, list, bridge, tid);

			if (!bridged) {
				WL_TAFM2(method, "failed to bridge intermediate traffic\n");
				bridge = NULL;
				break;
			}
		}
		items[mu_user_count] = scb_taf_next;

		traffic_estimate[mu_user_count] =
			taf_ias_check_upd_rate(scb_taf_next, tech_idx, tid, uni_state, TAF_TYPE_UL);

		++streams;

		total_mu_traffic += traffic_estimate[mu_user_count];

		max_mu_traffc = MAX(max_mu_traffc, traffic_estimate[mu_user_count]);
		min_mu_traffic = MIN(min_mu_traffic, traffic_estimate[mu_user_count]);

		WL_TAFM2(method, "next %s item %sis "MACF"%s MU %6u units tid %u, "
			"rel_score %4u, rate %ux%2u(%u) %s\n",
			TAF_TECH_NAME(tech_idx), bridge ? "(bridged) " : "",
			TAF_ETHERC(scb_taf_next), TAF_TYPE(list->type),
			traffic_estimate[mu_user_count], tid,
			scb_taf_next->info.scb_stats.ias.data.relative_score[TAF_TYPE_UL],
			taf_nss_ul_mm(scb_taf_next), taf_mcs_ul_mm(scb_taf_next),
			taf_encode_ul_mm(scb_taf), inter_traffic ? "(inter)" : "");

		mu_user_count++;

		if (mu_user_count >= TAF_MAX_MU_MIMO || (mu_user_count >= admit_count) ||
			((mu_user_count >= streams_max) &&
			(bridge || TAF_MIMO_OPT(method, MAX_STREAMS_UL)))) {

			bridge = NULL;

			WL_TAFM2(method, "ending %s due to mu_user_count of %u\n",
				TAF_TECH_NAME(tech_idx), mu_user_count);
			break;
		}
		bridge = NULL;
	}

	if (mu_user_count == 1) {
		WL_TAFM2(method, "only 1 %s user\n", TAF_TECH_NAME(tech_idx));
		return FALSE;
	}

	TAF_ASSERT(uni_state->active_mu_count[tech_idx][tid] >= mu_user_count);
	uni_state->active_mu_count[tech_idx][tid] -= mu_user_count;

	if (!inter_traffic) {
		uint16* rel_limit_p = ias_cfg(method).mu_user_rel_limit[tech_idx];
		uint32 user_rel_limit = rel_limit_p ?
			TAF_MICROSEC_TO_UNITS(rel_limit_p[mu_user_count - 1]) : 0;

		TAF_ASSERT(bridge == NULL);

		if (TAF_MIMO_OPT(method, CAP_TRAFFIC_UL)) {
			uint32 midx;

			total_mu_traffic = 0;

			for (midx = 0; midx < mu_user_count; midx++) {
				uint32 traffic = traffic_estimate[midx];

				if (user_rel_limit && traffic > user_rel_limit) {
					traffic = user_rel_limit;
				}
				if (traffic > time_limit_units) {
					traffic = time_limit_units;
				}
				total_mu_traffic += traffic;
			}
		}

		if (TAF_MIMO_OPT(method, MEAN_UL)) {
			release_len = total_mu_traffic / mu_user_count;

			WL_TAFM4(method, "mean %u/%u/%u\n",
				release_len, total_mu_traffic, mu_user_count);

		} else if (TAF_MIMO_OPT(method, MIN_UL)) {
			release_len = min_mu_traffic;

			WL_TAFM4(method, "min %u/%u/%u\n",
				release_len, total_mu_traffic, mu_user_count);

		} else if (TAF_MIMO_OPT(method, MEDIAN_UL)) {
			release_len = (min_mu_traffic + max_mu_traffc) / 2;

			WL_TAFM4(method, "median %u/%u/%u\n",
				release_len, total_mu_traffic, mu_user_count);

		} else {
			release_len = max_mu_traffc;

			WL_TAFM4(method, "default %u/%u/%u\n",
				release_len, total_mu_traffic, mu_user_count);
		}

		if (user_rel_limit && release_len > user_rel_limit) {
			WL_TAFM2(method, "%s release %u limiting to %uus (%u)\n",
				TAF_TECH_NAME(tech_idx), mu_user_count,
				TAF_UNITS_TO_MICROSEC(user_rel_limit), user_rel_limit);

			release_len = user_rel_limit;
		}

		if (release_len > time_limit_units) {
			WL_TAFM2(method, "mu-mimo release limiting to remaining window %uus (%u)\n",
				TAF_UNITS_TO_MICROSEC(time_limit_units), time_limit_units);
			release_len = time_limit_units;
		}

		if (ias_cfg(method).release_limit > 0 &&
			release_len > ias_cfg(method).release_limit) {

			uint32 global_rel_limit =
				TAF_MICROSEC_TO_UNITS(ias_cfg(method).release_limit);

			WL_TAFM2(method, "mu-mimo release limiting to global limit %uus (%u)\n",
				ias_cfg(method).release_limit, global_rel_limit);
			release_len = global_rel_limit;
		}

		WL_TAFM1(method, "final %s: %u users, %u/%u min/max "
			"traffic, %u per user\n", TAF_TECH_NAME(tech_idx), mu_user_count,
			min_mu_traffic, max_mu_traffc, release_len);
	} else {
		WL_TAFM1(method, "intermediate traffic so sweep this %s release\n",
			TAF_TECH_NAME(tech_idx));
		tech_idx = TAF_TECH_DONT_ASSIGN;
		release_len = 0;
	}

	total_mu_traffic = taf_ias_tech_alloc(method, items, mu_user_count, release_len, tech_idx,
		++uni_state->pairing_id, FALSE, tid, 0, TAF_TYPE_UL);

	if (total_mu_traffic > time_limit_units) {
		uni_state->extend.mu_window_dur_units += total_mu_traffic - time_limit_units;

		WL_TAFM2(method, "%s extend units %u\n", TAF_TECH_NAME(tech_idx),
			total_mu_traffic - time_limit_units);
	}
	return TRUE;
}
#endif /* #if TAF_ENABLE_UL */

#if TAF_ENABLE_MU_TX
static void BCMFASTPATH taf_ias_analyse_mu(taf_method_info_t* method,
	taf_list_t *list, taf_ias_uni_state_t *uni_state, int tid)
{
	taf_tech_type_t tech_idx;
	taf_tech_type_t tech_idx_end;
	taf_scb_cubby_t *scb_taf = list->scb_taf;

	TAF_ASSERT(tid >= 0 && tid < NUMPRIO);

	if (method->type == TAF_EBOS) {
		return;
	}

	if (scb_taf->info.inoperative) {

		return;
	}

	if (scb_taf->info.tech_type[list->type][tid] < TAF_TECH_UNASSIGNED) {

		WL_TAFM4(method, MACF"%s tid %u is already allocated for %s (%d units)\n",
			TAF_ETHERC(scb_taf), TAF_TYPE(list->type), tid,
			TAF_TECH_NAME(scb_taf->info.tech_type[list->type][tid]),
			(TAF_IAS_TID_STATE(scb_taf, tid))->release_config[list->type].units);
		return;
	}

	if (TAF_TYPE_IS_DL(list->type)) {
		tech_idx = TAF_TECH_DL_FIRST_MU;
		tech_idx_end = TAF_TECH_DL_LAST_MU;
	}
#if TAF_ENABLE_UL
	else if (TAF_TYPE_IS_UL(list->type)) {
		tech_idx = TAF_TECH_UL_FIRST;
		tech_idx_end = TAF_TECH_UL_LAST;
	}
#endif
	else {
		return;
	}

	for (; scb_taf->info.tech_type[list->type][tid] == TAF_TECH_UNASSIGNED &&
			tech_idx <= tech_idx_end;
			tech_idx++) {
		wlc_taf_info_t* taf_info = method->taf_info;

		if (!(taf_info->mu & (1 << tech_idx))) {
			continue;
		}
		if (!(scb_taf->info.mu_tech_en[tech_idx] &
			taf_info->mu_g_enable_mask[tech_idx] & (1 << tid))) {
			continue;
		}

		if (TAF_TYPE_IS_DL(list->type) &&
			uni_state->active_mu_count[tech_idx][tid] < 2) {
			/* need at least 2 active stations for downlink MU */

			continue;
		}
		switch (tech_idx) {
#ifdef TAF_11BE
			case TAF_TECH_DL_EHTMUMIMO:
#endif
			case TAF_TECH_DL_HEMUMIMO:
			case TAF_TECH_DL_VHMUMIMO:

				taf_ias_dl_mimo(method, tech_idx, list, uni_state, tid);
				continue;
#ifdef TAF_11BE
			case TAF_TECH_DL_EHTOFDMA:
#endif
			case TAF_TECH_DL_HEOFDMA:
				taf_ias_dl_ofdma(method, tech_idx, list, uni_state, tid);
				continue;
#if TAF_ENABLE_UL
#ifdef TAF_11BE
			case TAF_TECH_UL_EHTMUMIMO:
#endif
			case TAF_TECH_UL_HEMUMIMO:
				taf_ias_ul_mimo(method, tech_idx, list, uni_state, tid);
				continue;
#ifdef TAF_11BE
			case TAF_TECH_UL_EHTOFDMA:
#endif
			case TAF_TECH_UL_HEOFDMA:
				taf_ias_ul_ofdma(method, tech_idx, list, uni_state, tid);
				continue;
#endif /* TAF_ENABLE_UL */
			default:
				TAF_ASSERT(0);
		}
		break;
	}
}
#endif /* TAF_ENABLE_MU_TX */

#if TAF_ENABLE_MLO_V1
static uint32 BCMFASTPATH taf_ias_check_upd_mlo_rate(taf_scb_cubby_t *scb_taf,
	taf_tech_type_t tech_idx, int tid, taf_ias_uni_state_t *uni_state,
	taf_list_type_t type, mlo_link_id_t link_index)
{
	taf_rspec_index_t r_idx = TAF_RSPEC_MLO_MAP;
	taf_scheduler_scb_stats_t * scb_stats = &scb_taf->info.scb_stats;
	ratespec_t rspec;

	if (link_index == MLO_MAP_LINKID) {
		rspec = scb_stats->global.rdata.rate[r_idx].rspec;

		if (!(scb_taf->info.scb_stats.global.rdata.ratespec_mask & (1 << r_idx)) ||
			(!rspec)) {
			WL_TAFERR(TAF_WLCM(scb_taf->method),
				MACF" invalid rspec for link wl%d - MLO derived ridx %d, "
				"rspec 0x%x, rspec mask 0x%x\n",
				TAF_ETHERC(scb_taf), link_index, r_idx, rspec,
				scb_taf->info.scb_stats.global.rdata.ratespec_mask);
			WL_TAFM1(scb_taf->method,
				MACF" invalid rspec for link wl%d - MLO derived ridx %d, "
				"rspec 0x%x, rspec mask 0x%x\n",
				TAF_ETHERC(scb_taf), link_index, r_idx, rspec,
				scb_taf->info.scb_stats.global.rdata.ratespec_mask);
			return 0;
		}

		scb_taf->info.mlo_link_info.release_len_scale_down = FALSE;
		scb_taf->info.mlo_link_info.link_in_use = MLO_MAP_LINKID;
		uni_state->mlo.reference_link = MLO_MAP_LINKID;
		uni_state->mlo.reference_bw = wlc_rspec_bw_mhz(rspec);
		scb_taf->info.mlo_link_info.score_factor = 0;
	} else {
		r_idx = taf_get_mlo_ridx(link_index);
		rspec = scb_stats->global.rdata.rate[r_idx].rspec;

		if (!(scb_taf->info.scb_stats.global.rdata.ratespec_mask & (1 << r_idx)) ||
			(!rspec)) {
			WL_TAFERR(TAF_WLCM(scb_taf->method),
				MACF" invalid rspec for link wl%d - MLO derived ridx %d, "
				"rspec 0x%x, rspec mask 0x%x\n",
				TAF_ETHERC(scb_taf), link_index, r_idx, rspec,
				scb_taf->info.scb_stats.global.rdata.ratespec_mask);
			WL_TAFM1(scb_taf->method,
				MACF" invalid rspec for link wl%d - MLO derived ridx %d, "
				"rspec 0x%x, rspec mask 0x%x\n",
				TAF_ETHERC(scb_taf), link_index, r_idx, rspec,
				scb_taf->info.scb_stats.global.rdata.ratespec_mask);
			return 0;
		}

		scb_taf->info.mlo_link_info.link_in_use = link_index;

		if (uni_state->mlo.reference_link == MLO_INVALID_LINKID) {
			uni_state->mlo.reference_link = link_index;
			uni_state->mlo.reference_bw = wlc_rspec_bw_mhz(rspec);
		}

		if (link_index != uni_state->mlo.reference_link &&
			TAF_IAS_OPT(TAF_IAS_METHOD_GROUP_INFO(scb_taf->method),
				MLO_ADJ_BW_SCALE)) {
			uint16 bw_aap;
			uint16 bw_map;

			bw_aap = wlc_rspec_bw_mhz(rspec);
			bw_map = uni_state->mlo.reference_bw;

			if (bw_aap == bw_map)   {
				scb_taf->info.mlo_link_info.release_len_scale_down = FALSE;
				scb_taf->info.mlo_link_info.score_factor = 0;
			} else if (bw_aap < bw_map)   {
				scb_taf->info.mlo_link_info.release_len_scale_down = TRUE;
				if (bw_aap == (bw_map >> 1)) {
					scb_taf->info.mlo_link_info.score_factor = 1;
				} else if (bw_aap == (bw_map >> 2)) {
					scb_taf->info.mlo_link_info.score_factor = 2;
				} else if (bw_aap == (bw_map >> 3)) {
					scb_taf->info.mlo_link_info.score_factor = 3;
				} else {
					scb_taf->info.mlo_link_info.score_factor = 4;
				}
			} else {
				scb_taf->info.mlo_link_info.release_len_scale_down = FALSE;
				if (bw_map == (bw_aap >> 1)) {
					scb_taf->info.mlo_link_info.score_factor = 1;
				} else if (bw_map == (bw_aap >> 2)) {
					scb_taf->info.mlo_link_info.score_factor = 2;
				} else if (bw_map == (bw_aap >> 3)) {
					scb_taf->info.mlo_link_info.score_factor = 3;
				} else {
					scb_taf->info.mlo_link_info.score_factor = 4;
				}
			}
		} else {
			scb_taf->info.mlo_link_info.release_len_scale_down = FALSE;
			scb_taf->info.mlo_link_info.score_factor = 0;
		}
	}

	if (uni_state->est_release_units[TAF_TRAFFIC_LEVEL1][type] >
		scb_taf->info.traffic.est_units[TAF_TRAFFIC_LEVEL1][type][tid]) {

		uni_state->est_release_units[TAF_TRAFFIC_LEVEL1][type] -=
			scb_taf->info.traffic.est_units[TAF_TRAFFIC_LEVEL1][type][tid];
	} else {
		uni_state->est_release_units[TAF_TRAFFIC_LEVEL1][type] = 0;
	}

	scb_taf->info.traffic.est_units[TAF_TRAFFIC_LEVEL1][type][tid] =
		taf_ias_get_new_traffic_estimate(scb_taf, tid, r_idx, type, TAF_TRAFFIC_LEVEL1);

	WL_TAFM3(scb_taf->method, MACF" MLO derived ridx %d, rspec 0x%x, MCS %d "
		"link wl%d, bw %d, est rate units %u, scale down %d\n",
		TAF_ETHERC(scb_taf), r_idx, rspec, wlc_ratespec_mcs(rspec),
		link_index, wlc_rspec_bw_mhz(rspec),
		scb_taf->info.traffic.est_units[TAF_TRAFFIC_LEVEL1][type][tid],
		scb_taf->info.mlo_link_info.release_len_scale_down);

	uni_state->est_release_units[TAF_TRAFFIC_LEVEL1][type] +=
		scb_taf->info.traffic.est_units[TAF_TRAFFIC_LEVEL1][type][tid];
	scb_taf->info.scb_stats.ias.data.ridx_used[type] = r_idx;

	return scb_taf->info.traffic.est_units[TAF_TRAFFIC_LEVEL1][type][tid];
}

static uint32 BCMFASTPATH taf_ias_mlo_upd_rel(taf_scb_cubby_t *scb_taf,
	int tid, mlo_link_id_t aap_link, uint32 time_limit_per_scb, bool use_best_link)
{
	taf_scheduler_scb_stats_t *scb_stats;
	taf_ias_sched_data_t* ias_sched;
	uint32 aap_rate;
	uint32 ref_link_rate;
	uint32 time_limit = 0;
	uint32 time_limit_per_scb_scaled;

	scb_stats = &scb_taf->info.scb_stats;
	ias_sched = taf_ias_sched_valid(scb_taf, TAF_TYPE_DL, tid);

	ref_link_rate = scb_stats->global.rdata.rate[scb_taf->
		info.scb_stats.ias.data.ridx_used[TAF_TYPE_DL]].rate;
	aap_rate = scb_stats->global.rdata.rate[taf_get_mlo_ridx(aap_link)].rate;

	/* if aap_rate is higher than reference link swap */
	/* ridx in use so that max release can take place */
	if (!use_best_link || (aap_rate <= ref_link_rate)) {
		time_limit_per_scb_scaled =
			taf_muldiv64(aap_rate, time_limit_per_scb, ref_link_rate);
	} else {
		ias_sched->release_config[TAF_TYPE_DL].units =
			taf_muldiv64(ref_link_rate, ias_sched->
				release_config[TAF_TYPE_DL].units, aap_rate);

		scb_taf->info.scb_stats.ias.data.ridx_used[TAF_TYPE_DL] =
			taf_get_mlo_ridx(aap_link);

		scb_taf->info.mlo_link_info.link_in_use = aap_link;
		time_limit_per_scb_scaled = time_limit_per_scb;
	}

	time_limit = scb_taf->info.traffic.est_units[TAF_TRAFFIC_LEVEL1][TAF_TYPE_DL][tid] -
		ias_sched->release_config[TAF_TYPE_DL].units;
	time_limit = MIN(time_limit_per_scb_scaled, time_limit);
	ias_sched->release_config[TAF_TYPE_DL].units =
		MIN(time_limit + ias_sched->release_config[TAF_TYPE_DL].units,
			TAF_IAS_MAX_UNITS);

	WL_TAFM1(scb_taf->method, MACF" mlo links %s : %s, "
		"rates %u : %u, ext units per scb %u, scaled %u, updated rel %u\n",
		TAF_ETHERC(scb_taf), MLO_LINK(scb_taf->info.mlo_link_info.link_in_use),
		MLO_LINK(aap_link), ref_link_rate, aap_rate,
		time_limit_per_scb, time_limit, ias_sched->release_config[TAF_TYPE_DL].units);

	return time_limit;
}

static int BCMFASTPATH taf_ias_mlo_ext_rel(taf_method_info_t* method,
	taf_list_t *list, taf_ias_uni_state_t *uni_state, int tid)
{
	uint8 mu_user_count = 0;
	taf_scb_cubby_t **items;
	taf_scb_cubby_t *scb_taf = NULL;
	taf_ias_sched_data_t* ias_sched = NULL;
	uint32 est_time_limit_units_per_link[WLC_MAX_NUM_AAP];
	uint8 est_mlo_users_per_link[WLC_MAX_NUM_AAP];
	uint8 est_mlo_window_bmp = method->taf_info->active_mlo_link_bmp;
	uint32 window_time_units = taf_ias_window_configured(method, uni_state, TAF_TYPE_DL);
	mlo_link_id_t link_id;
	uint8 mlo_user_count_per_link[WLC_MAX_MLO_LINKS];
	uint8 mlo_user_count_idx;
	uint8 est_mlo_user_avail_bmp = method->taf_info->active_mlo_link_bmp;
	uint8 mlo_mu_user_alloc_bmp = method->taf_info->active_mlo_link_bmp;
	wlc_info_t* wlc = TAF_WLCM(method);

	if (!GET_ACTIVE_AAP_LINKS(uni_state->mlo_window_bmp)) {
		return 0;
	}

	expl_memset(est_time_limit_units_per_link, 0, sizeof(est_time_limit_units_per_link));
	expl_memset(est_mlo_users_per_link, 0, sizeof(est_mlo_users_per_link));
	expl_memset(mlo_user_count_per_link, 0, sizeof(mlo_user_count_per_link));

	/* set MAP inactive as we are interested only in AAP links */
	SET_MAP_LINK_INACTIVE(est_mlo_user_avail_bmp);

	while (list) {
		scb_taf = list->scb_taf;
		list = list->next;

		/* If perTID ias sched is not available skip SCB from the list */
		ias_sched = taf_ias_sched_valid(scb_taf, TAF_TYPE_DL, tid);
		if (!ias_sched) {
			continue;
		}

		if ((scb_taf->info.inoperative) || (!TAF_IS_MLO(scb_taf)) ||
			!GET_ACTIVE_AAP_LINKS(scb_taf->active_mlo_link_bmp)) {
			continue;
		}

		if (scb_taf->info.tech_type[TAF_TYPE_DL][tid] == TAF_TECH_UNASSIGNED) {
			FOREACH_MLO_AUX_LINKID(wlc, link_id) {
				if (est_mlo_users_per_link[link_id - 1] >= MAX_MLO_MU_USERS) {
					SET_MLO_LINK_INACTIVE(est_mlo_user_avail_bmp, link_id);
					continue;
				}
				if (IS_MLO_LINK_ACTIVE(est_mlo_window_bmp, link_id) &&
					IS_MLO_LINK_TID_ACTIVE(method->taf_info, link_id, tid) &&
					IS_MLO_LINK_ACTIVE(scb_taf->active_mlo_link_bmp, link_id)) {
					est_time_limit_units_per_link[link_id - 1] +=
						taf_ias_check_upd_mlo_rate(scb_taf, TAF_TECH_DL_SU,
							tid, uni_state, TAF_TYPE_DL, link_id);
					if (est_time_limit_units_per_link[link_id - 1] >=
						window_time_units) {
						SET_MLO_LINK_INACTIVE(est_mlo_window_bmp, link_id);
					}
					est_mlo_users_per_link[link_id - 1]++;
					break;
				}
			}
		} else if (scb_taf->info.tech_type[TAF_TYPE_DL][tid] < TAF_TECH_DONT_ASSIGN) {
			WL_TAFM4(method, MACF" %s tid %u is already allocated for %s (%d units)\n",
				TAF_ETHERC(scb_taf), TAF_TYPE(TAF_TYPE_DL), tid,
				TAF_TECH_NAME(scb_taf->info.tech_type[TAF_TYPE_DL][tid]),
				(TAF_IAS_TID_STATE(scb_taf, tid))->
					release_config[TAF_TYPE_DL].units);

			FOREACH_MLO_AUX_LINKID(wlc, link_id) {
				if (IS_MLO_LINK_ACTIVE(scb_taf->active_mlo_link_bmp, link_id) &&
					IS_MLO_LINK_TID_ACTIVE(method->taf_info, link_id, tid)) {
					items = uni_state->mlo.items[link_id];
					mlo_user_count_idx = mlo_user_count_per_link[link_id];

					if (mlo_user_count_idx >= TAF_MAX_MU_MIMO) {
						SET_MLO_LINK_INACTIVE(mlo_mu_user_alloc_bmp,
							link_id);
						break;
					}
					items[mlo_user_count_idx] = scb_taf;
					mlo_user_count_per_link[link_id] = ++mlo_user_count_idx;
				}
			}
		}
		/* avoid unnecessary traversal of the list */
		if (!est_mlo_user_avail_bmp && !mlo_mu_user_alloc_bmp) {
			break;
		}
	}

	FOREACH_MLO_AUX_LINKID(wlc, link_id) {
		mu_user_count += mlo_user_count_per_link[link_id];
	}

	if (est_mlo_window_bmp && mu_user_count > 0) {
		uint8 i;
		uint32 time_limit;
		uint32 total_mlo_traffic = 0;
		uint32 time_limit_per_scb = 0;

		FOREACH_MLO_AUX_LINKID(wlc, link_id) {
			mlo_user_count_idx = mlo_user_count_per_link[link_id];
			if (!IS_MLO_LINK_ACTIVE(est_mlo_window_bmp, link_id) ||
				!IS_MLO_LINK_TID_ACTIVE(method->taf_info, link_id, tid) ||
				!mlo_user_count_idx) {
				continue;
			}
			items = uni_state->mlo.items[link_id];
			time_limit_per_scb =
				(window_time_units - est_time_limit_units_per_link[link_id - 1]) /
				mlo_user_count_idx;

			if (!time_limit_per_scb) {
				continue;
			}

			for (i = 0; i < mlo_user_count_idx; i++) {
				scb_taf = items[i];
				ias_sched = taf_ias_sched_valid(scb_taf, TAF_TYPE_DL, tid);

				if (scb_taf->info.traffic.
					est_units[TAF_TRAFFIC_LEVEL1][TAF_TYPE_DL][tid] >
					ias_sched->release_config[TAF_TYPE_DL].units) {

					scb_taf->info.mlo_link_info.link_in_use = MLO_MAP_LINKID;

					time_limit = taf_ias_mlo_upd_rel(scb_taf, tid,
							link_id, time_limit_per_scb, FALSE);
					total_mlo_traffic += time_limit;

					uni_state->mlo.allocated_units_per_link[link_id] +=
						time_limit;

					if (uni_state->mlo.allocated_units_per_link[link_id] >=
						window_time_units) {
						SET_MLO_LINK_INACTIVE(uni_state->mlo_window_bmp,
							link_id);
					}

					WL_TAFM1(method, MACF" mlo links %s <- %s, "
						"ext units per scb %u, scaled %u\n",
						TAF_ETHERC(scb_taf), MLO_LINK(MLO_MAP_LINKID),
						MLO_LINK(link_id), time_limit_per_scb, time_limit);
				}
			}
		}
		uni_state->extend.window_dur_units += total_mlo_traffic;

		WL_TAFM2(method, "num scb %d, MLO ext units per scb %u, ext units %u\n",
			mu_user_count, time_limit_per_scb, total_mlo_traffic);
	}

	return mu_user_count;
}

static uint8 BCMFASTPATH taf_ias_mlo_mu_rel(taf_method_info_t* method,
	taf_list_t *list, taf_list_t *aap_bridge_list, taf_ias_uni_state_t *uni_state,
	int tid, taf_scb_cubby_t *items[],
	uint8 mlo_user_count, uint32* traffic_estimate, mlo_link_id_t aap_link,
	uint32* max_ofdma_release, uint8* mlo_extended_user_count_per_link)
{
	uint8 mu_user_count = 1;
	uint8 max_mu_user_count = MAX_MLO_MU_USERS;
	taf_scb_cubby_t *scb_taf = NULL;
	taf_scb_cubby_t *bridge_scb_taf = NULL;
	taf_tech_type_t tech_idx = TAF_TECH_DL_EHTOFDMA;
	taf_ias_sched_data_t* ias_sched = NULL;
	mlo_link_id_t link_id;

	TAF_ASSERT(traffic_estimate);
	TAF_ASSERT(items);
	TAF_ASSERT(max_ofdma_release);

	while (list && mu_user_count < max_mu_user_count) {
		scb_taf = list->scb_taf;
		list = list->next;

		/* schedule a client that has lower score from both lists */
		if (aap_bridge_list &&
			IS_MAP_LINK_ACTIVE(scb_taf->active_mlo_link_bmp) &&
			IS_MLO_LINK_TID_ACTIVE(method->taf_info, MLO_MAP_LINKID, tid)) {

			while (aap_bridge_list) {
				bridge_scb_taf = aap_bridge_list->scb_taf;
				if (IS_MLO_LINK_ACTIVE(bridge_scb_taf->
					active_mlo_link_bmp, aap_link)) {
					break;
				}
				aap_bridge_list = aap_bridge_list->next;
			}

			if (aap_bridge_list && (TAF_SCORE(scb_taf, TAF_TYPE_DL) >
				TAF_SCORE(bridge_scb_taf, TAF_TYPE_DL))) {
				scb_taf = bridge_scb_taf;
				aap_bridge_list = aap_bridge_list->next;
				if (list) {
					list = list->prev;
				}
			}
		}

		/* If perTID ias sched is not available skip SCB from the list */
		ias_sched = taf_ias_sched_valid(scb_taf, TAF_TYPE_DL, tid);
		if (!ias_sched) {
			continue;
		}

		if ((scb_taf->info.inoperative) || (!TAF_IS_MLO(scb_taf)) ||
			!IS_MLO_LINK_ACTIVE(scb_taf->active_mlo_link_bmp, aap_link) ||
			!IS_MLO_LINK_TID_ACTIVE(method->taf_info, aap_link, tid) ||
			(scb_taf->info.traffic.mlo_sch_info.skip_sch)) {
			continue;
		}

		if ((scb_taf->info.tech_type[TAF_TYPE_DL][tid] < TAF_TECH_UNASSIGNED)) {
			WL_TAFM4(method, MACF" %s tid %u is already allocated for %s (%d units)\n",
				TAF_ETHERC(scb_taf), TAF_TYPE(TAF_TYPE_DL), tid,
				TAF_TECH_NAME(scb_taf->info.tech_type[TAF_TYPE_DL][tid]),
				(TAF_IAS_TID_STATE(scb_taf, tid))->
					release_config[TAF_TYPE_DL].units);
			continue;
		}

		if (scb_taf->mlo_client_mode == MLO_EMLSR ||
			scb_taf->mlo_client_mode == MLO_STR) {
			wlc_info_t* wlc = TAF_WLCM(method);

			traffic_estimate[mlo_user_count] =
				taf_ias_check_upd_mlo_rate(scb_taf, tech_idx, tid,
					uni_state, TAF_TYPE_DL, aap_link);

			if (!traffic_estimate[mlo_user_count]) {
				scb_taf->info.traffic.mlo_sch_info.skip_sch = TRUE;
				continue;
			}

			items[mlo_user_count] = scb_taf;
			scb_taf->info.tech_type[TAF_TYPE_DL][tid] = tech_idx;
			scb_taf->info.traffic.mlo_sch_info.scheduled = TRUE;

			mlo_user_count++;
			mu_user_count++;

			FOREACH_MLO_AUX_LINKID(wlc, link_id) {
				if (IS_MLO_LINK_ACTIVE(scb_taf->active_mlo_link_bmp, link_id) &&
					IS_MLO_LINK_TID_ACTIVE(method->taf_info, link_id, tid)) {
					mlo_extended_user_count_per_link[link_id]++;
				}
			}

			WL_TAFM3(method,
				MACF" %s tid %u to be released like OFDMA, mode: %s, ridx %d\n",
				TAF_ETHERC(scb_taf), TAF_TYPE(TAF_TYPE_DL), tid,
				(scb_taf->mlo_client_mode == MLO_EMLSR) ? "EMLSR" : "STR",
				scb_taf->info.scb_stats.ias.data.ridx_used[TAF_TYPE_DL]);
		}
	}

	if (mu_user_count > 1) {
		int i;
		uint32 time_limit =
			(taf_ias_window_configured(method, uni_state, TAF_TYPE_DL) -
				uni_state->mlo.allocated_units_per_link[aap_link]) /
				mu_user_count;
		*max_ofdma_release = time_limit;
		for (i = (mlo_user_count - mu_user_count);
			i < mlo_user_count; i++) {
			if (traffic_estimate[i] > time_limit) {
				traffic_estimate[i] = time_limit;
			}
		}
	}

	return mlo_user_count;
}

static int BCMFASTPATH taf_ias_analyse_mlo(taf_method_info_t* method,
	taf_list_t *list, taf_ias_uni_state_t *uni_state, int tid)
{
	taf_scb_cubby_t **items;
	uint32 *sched_traffic_units;
	taf_scb_cubby_t *scb_taf = NULL;
	taf_scb_cubby_t *next_scb_taf = NULL;
	uint32 time_limit_units, time_limit_units_orig;
	uint32 max_mlo_traffc[WLC_MAX_MLO_LINKS];
	uint32 total_mlo_traffic = 0;
	uint32 release_len;
	uint8 mlo_num_links = 0;
	uint8 mlo_user_count = 0;
	uint8 mlo_user_count_idx;
	uint8 mlo_user_count_per_link[WLC_MAX_MLO_LINKS];
	uint8 mlo_extended_user_count_per_link[WLC_MAX_MLO_LINKS];
	uint8 mlo_num_links_in_use = 0;
	taf_tech_type_t tech_idx = TAF_TECH_DL_SU;
	bool map_in_use_by_single_link = FALSE;
	uint8 mlo_active_link_bmp = 0;
	taf_ias_sched_data_t* ias_sched = NULL;
	mlo_link_id_t link_id = 0;
	wlc_info_t* wlc = TAF_WLCM(method);

	TAF_ASSERT(tid >= 0 && tid < NUMPRIO);
#if TAF_ENABLE_TAB
	TAF_ASSERT(!TAB_ENABLED(method->taf_info));
#endif

	if (method->type == TAF_EBOS || list == NULL) {
		return mlo_user_count;
	}

	scb_taf = list->scb_taf;

	if ((scb_taf->info.inoperative) || (!TAF_IS_MLO(scb_taf))) {
		WL_TAFM1(method, MACF" skip non mlo/ps scb, num links config %d,"
			"window avail 0x%x\n", TAF_ETHERC(scb_taf),
			method->taf_info->num_active_mlo_links, uni_state->mlo_window_bmp);
		return mlo_user_count;
	}

	if (taf_ias_window_total(method, uni_state, TAF_TYPE_DL) >
		uni_state->mlo.allocated_units_per_link[MLO_MAP_LINKID]) {
		time_limit_units = taf_ias_window_total(method, uni_state, TAF_TYPE_DL) -
			uni_state->mlo.allocated_units_per_link[MLO_MAP_LINKID];
	} else {
		time_limit_units = 0;
	}
	if (!time_limit_units || (time_limit_units <= TAF_IAS_EXTEND(uni_state))) {
		SET_MAP_LINK_INACTIVE(uni_state->mlo_window_bmp); /* mark MAP win as full */
		time_limit_units = 0;
	}

	time_limit_units_orig = time_limit_units;

	/* Return if MLO clients are already scheduled */
	if (!uni_state->mlo_window_bmp) {
		WL_TAFM1(method, MACF" no free space for MLO scheduling, bmp: 0x%x\n",
			TAF_ETHERC(scb_taf), uni_state->mlo_window_bmp);
		return mlo_user_count;
	}

	/* Determine the available number of MLO links for scheduling */
	mlo_num_links = method->taf_info->num_active_mlo_links;

	if (mlo_num_links <= 1) {
		WL_TAFM1(method, MACF" insufficient MLO links %d\n",
			TAF_ETHERC(scb_taf), mlo_num_links);
		return mlo_user_count;
	}

	/* If non MLO users are already scheduled, reduce the number of availble links */
	mlo_active_link_bmp = uni_state->mlo_window_bmp;

	/* adjust based on tid link map */
	for (link_id = 0; link_id < WLC_MAX_MLO_LINKS; link_id++) {
		if (!IS_MLO_LINK_TID_ACTIVE(method->taf_info, link_id, tid)) {
			SET_MLO_LINK_INACTIVE(mlo_active_link_bmp, link_id);
		}
	}

	if (!(mlo_active_link_bmp & scb_taf->active_mlo_link_bmp)) {
		WL_TAFM1(method, MACF" insufficient MLO links 0x%x/0x%x\n",
			TAF_ETHERC(scb_taf), mlo_active_link_bmp, scb_taf->active_mlo_link_bmp);
		return mlo_user_count;
	}

	scb_taf->info.traffic.mlo_sch_info.marked = TRUE;

	expl_memset(max_mlo_traffc, 0, sizeof(max_mlo_traffc));
	expl_memset(mlo_user_count_per_link, 0, sizeof(mlo_user_count_per_link));
	expl_memset(mlo_extended_user_count_per_link, 0, sizeof(mlo_extended_user_count_per_link));

	while (list && mlo_num_links_in_use < mlo_num_links) {
		scb_taf = list->scb_taf;
		list = list->next;

		/* If perTID ias sched is not available skip SCB from the list */
		ias_sched = taf_ias_sched_valid(scb_taf, TAF_TYPE_DL, tid);
		if (!ias_sched) {
			continue;
		}

		if ((scb_taf->info.inoperative) || (!TAF_IS_MLO(scb_taf)) ||
			!(mlo_active_link_bmp & scb_taf->active_mlo_link_bmp)) {
			/* leave room for the non MLO user in the middle of the list */
			if ((!TAF_IS_MLO(scb_taf)) ||
				!(mlo_active_link_bmp & scb_taf->active_mlo_link_bmp)) {
				scb_taf->info.traffic.mlo_sch_info.skip_sch = TRUE;
				/* non-MLO/single link user that gets scheduled next */
				if ((!TAF_IS_MLO(scb_taf) ||
					/* single link user on MAP */
					(IS_MLO_SINGLE_LINK_MAP(scb_taf->active_mlo_link_bmp) &&
					IS_MAP_LINK_ACTIVE(mlo_active_link_bmp))) &&
					(next_scb_taf == NULL)) {
					next_scb_taf = scb_taf;
				}
			}
			continue;
		}

		if ((scb_taf->info.tech_type[TAF_TYPE_DL][tid] < TAF_TECH_UNASSIGNED)) {
			WL_TAFM4(method, MACF"%s tid %u is already allocated for %s (%d units)\n",
				TAF_ETHERC(scb_taf), TAF_TYPE(TAF_TYPE_DL), tid,
				TAF_TECH_NAME(scb_taf->info.tech_type[TAF_TYPE_DL][tid]),
				(TAF_IAS_TID_STATE(scb_taf, tid))->
					release_config[TAF_TYPE_DL].units);
			continue;
		}

		if (scb_taf->mlo_client_mode == MLO_EMLSR ||
			scb_taf->mlo_client_mode == MLO_STR) {

			/* First MLO user? most likely be scheduled on MAP */
			if (IS_MAP_LINK_ACTIVE(mlo_active_link_bmp) &&
				IS_MAP_LINK_ACTIVE(scb_taf->active_mlo_link_bmp) &&
				IS_MLO_LINK_TID_ACTIVE(method->taf_info, MLO_MAP_LINKID, tid) &&
				mlo_user_count_per_link[MLO_MAP_LINKID] < TAF_MAX_MU_MIMO) {

				tech_idx = TAF_TECH_DL_SU;

				items = uni_state->mlo.items[MLO_MAP_LINKID];
				sched_traffic_units =
					uni_state->mlo.sched_traffic_units[MLO_MAP_LINKID];
				mlo_user_count_idx = mlo_user_count_per_link[MLO_MAP_LINKID];

				sched_traffic_units[mlo_user_count_idx] =
					taf_ias_check_upd_mlo_rate(scb_taf, tech_idx, tid,
						uni_state, TAF_TYPE_DL, MLO_MAP_LINKID);

				if (!sched_traffic_units[mlo_user_count_idx]) {
					continue;
				}

				if (time_limit_units <= sched_traffic_units[mlo_user_count_idx]) {
					sched_traffic_units[mlo_user_count_idx] = time_limit_units;
					/* mark MAP link as used */
					SET_MAP_LINK_INACTIVE(mlo_active_link_bmp);
				}

				time_limit_units -= sched_traffic_units[mlo_user_count_idx];

				/* scheduled single link on MAP? mark no room for non MLO */
				if (IS_MLO_SINGLE_LINK(scb_taf->active_mlo_link_bmp)) {
					map_in_use_by_single_link = TRUE;
					mlo_num_links_in_use++;
				}

				if (max_mlo_traffc[MLO_MAP_LINKID] <
					sched_traffic_units[mlo_user_count_idx]) {
					max_mlo_traffc[MLO_MAP_LINKID] =
						sched_traffic_units[mlo_user_count_idx];
				}

				items[mlo_user_count_idx] = scb_taf;
				mlo_user_count_per_link[MLO_MAP_LINKID]++;

				FOREACH_MLO_AUX_LINKID(wlc, link_id) {
					if (IS_MLO_LINK_ACTIVE(scb_taf->active_mlo_link_bmp,
						link_id) &&
						IS_MLO_LINK_TID_ACTIVE(method->taf_info, link_id,
						tid)) {
						mlo_extended_user_count_per_link[link_id]++;
					}
				}

				mlo_user_count++;

				WL_TAFM2(method, MACF" %s tid %u to be released like SU, "
					"mode: %s on %s\n",
					TAF_ETHERC(scb_taf), TAF_TYPE(TAF_TYPE_DL), tid,
					(scb_taf->mlo_client_mode == MLO_EMLSR) ? "EMLSR" : "STR",
					MLO_LINK(MLO_MAP_LINKID));
			} else {
				/* Subsequent user will most likely be scheduled */
				/* on one of the AAPs */
				uint8 aap_bmp;
				uint8 bmp = AAP0_BIT;
				mlo_link_id_t aap_link = MLO_AAP0_LINKID;
				uint8 mlo_user_count_with_ofdma;
				uint32 max_mlo_mu_release = 0;
				taf_list_t* aap_bridge_list = NULL;

				if (IS_MAP_LINK_ACTIVE(scb_taf->active_mlo_link_bmp) &&
					IS_MLO_LINK_TID_ACTIVE(method->taf_info, MLO_MAP_LINKID,
					tid) && list) {
					/* check if MAP is active on SCB, and any other SCB */
					/* with AAP alone is waiting at the end */
					taf_scb_cubby_t* bridge_scb_taf;
					uint32 bridge_score = TAF_SCORE(scb_taf, TAF_TYPE_DL);
					aap_bridge_list = list;

					while (aap_bridge_list) {
						bridge_scb_taf = aap_bridge_list->scb_taf;
						aap_bridge_list = aap_bridge_list->next;

						ias_sched = taf_ias_sched_valid(bridge_scb_taf,
							TAF_TYPE_DL, tid);
						if (!ias_sched) {
							continue;
						}

						if ((bridge_scb_taf->info.inoperative) ||
							(!TAF_IS_MLO(bridge_scb_taf)) ||
							(bridge_scb_taf->info.traffic.mlo_sch_info.
							skip_sch)) {
							continue;
						}

						if (bridge_scb_taf->
							info.tech_type[TAF_TYPE_DL][tid] <
							TAF_TECH_UNASSIGNED) {
							continue;
						}

						if (!IS_MAP_LINK_ACTIVE(bridge_scb_taf->
							active_mlo_link_bmp) &&
							(GET_ACTIVE_AAP_LINKS(bridge_scb_taf->
							active_mlo_link_bmp) &
							mlo_active_link_bmp)) {
							if (bridge_score >
								TAF_SCORE(bridge_scb_taf,
								TAF_TYPE_DL)) {
								list = list->prev;
								scb_taf = bridge_scb_taf;
							} else {
								if (aap_bridge_list) {
									aap_bridge_list =
										aap_bridge_list->
										prev;
								}
							}
							break;
						}
					}
				}

				aap_bmp = GET_ACTIVE_AAP_LINKS(scb_taf->active_mlo_link_bmp) &
					mlo_active_link_bmp;
				if (!aap_bmp) {
					continue;
				}

				while ((aap_link < WLC_MLO_TOTAL(wlc)) &&
					(!(aap_bmp & bmp) ||
					!IS_MLO_LINK_TID_ACTIVE(method->taf_info, aap_link, tid))) {
					bmp = bmp << 1;
					aap_link++;
				}

				if ((aap_link >= WLC_MLO_TOTAL(wlc)) ||
					!IS_MLO_LINK_TID_ACTIVE(method->taf_info, aap_link, tid) ||
					(mlo_user_count_per_link[aap_link] >= TAF_MAX_MU_MIMO)) {
					continue;
				}

				tech_idx = TAF_TECH_DL_EHTOFDMA;

				items = uni_state->mlo.items[aap_link];
				sched_traffic_units = uni_state->mlo.sched_traffic_units[aap_link];
				mlo_user_count_idx = mlo_user_count_per_link[aap_link];

				sched_traffic_units[mlo_user_count_idx] =
					taf_ias_check_upd_mlo_rate(scb_taf, tech_idx, tid,
						uni_state, TAF_TYPE_DL, aap_link);

				if (!sched_traffic_units[mlo_user_count_idx]) {
					scb_taf->info.traffic.mlo_sch_info.skip_sch = TRUE;
					continue;
				}

				/* mark respective AAP link as used */
				SET_MLO_LINK_INACTIVE(mlo_active_link_bmp, aap_link);
				scb_taf->info.tech_type[TAF_TYPE_DL][tid] = TAF_TECH_DL_SU;

				if (max_mlo_traffc[aap_link] <
					sched_traffic_units[mlo_user_count_idx]) {
					max_mlo_traffc[aap_link] =
						sched_traffic_units[mlo_user_count_idx];
				}

				mlo_num_links_in_use++;
				items[mlo_user_count_idx] = scb_taf;
				mlo_user_count_idx++;

				for (link_id = aap_link+1; link_id < WLC_MLO_TOTAL(wlc);
					link_id++) {
					if (IS_MLO_LINK_ACTIVE(scb_taf->active_mlo_link_bmp,
						link_id) &&
						IS_MLO_LINK_TID_ACTIVE(method->taf_info,
						link_id, tid)) {
						mlo_extended_user_count_per_link[link_id]++;
					}
				}

				/* OFDMA type of release only either if MMU is enabled or */
				/* the flow is under subscribed or the SCB has no MAP link */
				if (!IS_MAP_LINK_ACTIVE(scb_taf->active_mlo_link_bmp) ||
					!IS_MLO_LINK_TID_ACTIVE(method->taf_info,
					MLO_MAP_LINKID, tid) ||
					((scb_taf->info.mu_tech_en[TAF_TECH_DL_EHTMUMIMO] &
					(1 << tid)) || (!taf_ias_release_as_su(scb_taf, tid,
					scb_taf->info.scb_stats.ias.
						data.ridx_used[TAF_TYPE_DL])))) {
					mlo_user_count_with_ofdma =
						taf_ias_mlo_mu_rel(method, list, aap_bridge_list,
							uni_state, tid, items, mlo_user_count_idx,
							sched_traffic_units, aap_link,
							&max_mlo_mu_release,
							mlo_extended_user_count_per_link);
				} else {
					mlo_user_count_with_ofdma = 0;
				}

				if (mlo_user_count_with_ofdma > mlo_user_count_idx) {
					WL_TAFM2(method, MACF"%s tid %u to be released like OFDMA, "
						"mode: %s on %s, total OFDMA users %d\n",
						TAF_ETHERC(scb_taf), TAF_TYPE(TAF_TYPE_DL), tid,
						(scb_taf->mlo_client_mode == MLO_EMLSR) ?
						"EMLSR" : "STR", MLO_LINK(aap_link),
						(mlo_user_count_with_ofdma -
						mlo_user_count_idx + 1));

					if (max_mlo_mu_release <
						sched_traffic_units[mlo_user_count_idx -1]) {
							sched_traffic_units[mlo_user_count_idx -1] =
								max_mlo_mu_release;
					}
					max_mlo_traffc[aap_link] = max_mlo_mu_release;
					mlo_user_count_idx = mlo_user_count_with_ofdma;
				} else {
					tech_idx = TAF_TECH_DL_SU;
					WL_TAFM2(method, MACF"%s tid %u to be released like SU, "
						"mode: %s on %s\n",
						TAF_ETHERC(scb_taf), TAF_TYPE(TAF_TYPE_DL), tid,
						(scb_taf->mlo_client_mode == MLO_EMLSR) ?
						"EMLSR" : "STR", MLO_LINK(aap_link));
				}
				mlo_user_count_per_link[aap_link] = mlo_user_count_idx;
				mlo_user_count += mlo_user_count_idx;
			}

			scb_taf->info.tech_type[TAF_TYPE_DL][tid] = tech_idx;
			scb_taf->info.traffic.mlo_sch_info.scheduled = TRUE;
		}
	}

	if (mlo_user_count) {
		uint32 window_time_units;
		uint32 allocated_units_per_mlo_link;
		uint32 ext_time_units = 0;
		mlo_link_id_t i;

		uni_state->mlo_window_bmp = mlo_active_link_bmp;

		window_time_units =
			taf_ias_window_configured(scb_taf->method, uni_state, TAF_TYPE_DL);

		FOREACH_MLO_LINKID(wlc, link_id) {
			if ((!IS_MLO_LINK_TID_ACTIVE(method->taf_info, link_id, tid)) ||
				(!mlo_user_count_per_link[link_id])) {
				continue;
			}

			allocated_units_per_mlo_link = 0;

			release_len = max_mlo_traffc[link_id];

			if (ias_cfg(method).release_limit > 0 &&
				release_len >
					TAF_MICROSEC_TO_UNITS(ias_cfg(method).release_limit)) {
				uint32 global_rel_limit =
					TAF_MICROSEC_TO_UNITS(ias_cfg(method).release_limit);

				WL_TAFM2(method, "MLO release limiting to global limit %uus (%u)\n",
					ias_cfg(method).release_limit, global_rel_limit);
				release_len = global_rel_limit;
			}
			else if (release_len > window_time_units) {
				release_len = window_time_units;
			}

			if (release_len > TAF_IAS_MAX_UNITS) {
				release_len = TAF_IAS_MAX_UNITS;
			}

			items = uni_state->mlo.items[link_id];

			if (link_id == MLO_MAP_LINKID) {
				tech_idx = TAF_TECH_DL_SU;
			} else {
				tech_idx = TAF_TECH_DL_EHTOFDMA;
			}

			allocated_units_per_mlo_link = taf_ias_tech_alloc(method,
				items, mlo_user_count_per_link[link_id], release_len, tech_idx,
				++uni_state->pairing_id, FALSE, tid, 0, TAF_TYPE_DL);

			uni_state->mlo.allocated_units_per_link[link_id] += total_mlo_traffic;
			total_mlo_traffic += allocated_units_per_mlo_link;
		}

		if (total_mlo_traffic > time_limit_units_orig) {
			ext_time_units = total_mlo_traffic - time_limit_units_orig;
			uni_state->extend.window_dur_units += ext_time_units;

			WL_TAFM2(method, "MLO alloc units %u, extend units %u, tot ext dur %u\n",
				total_mlo_traffic, ext_time_units,
				uni_state->extend.window_dur_units);
		}

		ext_time_units = 0;

		/* try to fill any left over spectral holes */
		FOREACH_MLO_LINKID(wlc, link_id) {
			if ((!IS_MLO_LINK_TID_ACTIVE(method->taf_info, link_id, tid)) ||
				(!mlo_user_count_per_link[link_id])) {
				continue;
			}

			items = uni_state->mlo.items[link_id];

			for (i = MLO_AAP0_LINKID; i < WLC_MLO_TOTAL(wlc); i++) {
				uint32 time_limit;
				uint32 time_limit_per_scb;

				if ((i == link_id) ||
					(!IS_MLO_LINK_ACTIVE(method->taf_info->active_mlo_link_bmp,
						i)) ||
					(!IS_MLO_LINK_TID_ACTIVE(method->taf_info, i, tid))) {
					continue;
				}

				if (mlo_extended_user_count_per_link[i]) {
					time_limit_per_scb =
						(window_time_units -
						uni_state->mlo.allocated_units_per_link[i]) /
						mlo_extended_user_count_per_link[i];
				} else {
					time_limit_per_scb =
						(window_time_units -
						uni_state->mlo.allocated_units_per_link[i]);
				}

				if (!time_limit_per_scb) {
					continue;
				}

				for (mlo_user_count_idx = 0;
					mlo_user_count_idx < mlo_user_count_per_link[link_id];
					mlo_user_count_idx++) {

					time_limit = 0;
					scb_taf = items[mlo_user_count_idx];
					ias_sched = taf_ias_sched_valid(scb_taf, TAF_TYPE_DL, tid);

					if (!IS_MLO_LINK_ACTIVE(scb_taf->active_mlo_link_bmp, i) ||
						(!IS_MLO_LINK_TID_ACTIVE(method->taf_info,
						i, tid)) ||
						(scb_taf->info.mlo_link_info.link_in_use == i)) {
						continue;
					}

					if (scb_taf->info.traffic.
						est_units[TAF_TRAFFIC_LEVEL1][TAF_TYPE_DL][tid] >
						ias_sched->release_config[TAF_TYPE_DL].units) {
						time_limit = taf_ias_mlo_upd_rel(scb_taf,
							tid, i, time_limit_per_scb, TRUE);
						total_mlo_traffic += time_limit;
						ext_time_units += time_limit;
					}

					uni_state->mlo.allocated_units_per_link[i] +=
						time_limit_per_scb;
					SET_MLO_LINK_INACTIVE(uni_state->mlo_window_bmp, i);

					WL_TAFM2(method, MACF" rates ref link %s, other %s, "
						"MLO ext units per scb %u, scaled %u\n",
						TAF_ETHERC(scb_taf), MLO_LINK(link_id), MLO_LINK(i),
						time_limit_per_scb, time_limit);
				}
			}
		}
		if (ext_time_units) {
			uni_state->extend.window_dur_units += ext_time_units;

			WL_TAFM1(method, "MLO after filling spectral holes - "
				"total mlo alloc %u, extend units %u, tot ext dur %u\n",
				total_mlo_traffic, ext_time_units,
				uni_state->extend.window_dur_units);
		}

		/* Create space for a Non-MLO user  if only one MLO user is scheduled */
		if ((time_limit_units != 0) && !map_in_use_by_single_link &&
			(mlo_num_links_in_use < mlo_num_links) && next_scb_taf &&
			(uni_state->extend.window_dur_units == 0) &&
			next_scb_taf->info.traffic.mlo_sch_info.skip_sch) {
			uni_state->extend.window_dur_units += window_time_units;
			next_scb_taf->info.traffic.mlo_sch_info.skip_sch = FALSE;
			WL_TAFM2(method,
				MACF"MLO tech %s extend units for a Non MLO user by %u\n",
				TAF_ETHERC(next_scb_taf), TAF_TECH_NAME(tech_idx),
				window_time_units);
		}
	}

	return mlo_user_count;
}
#endif /* TAF_ENABLE_MLO_V1 */

static void BCMFASTPATH taf_ias_sched_active_list(taf_method_info_t *method)
{
	taf_list_t* item = method->list;
	taf_list_t* local_list_end = NULL;

	if (method->active_list) {
		WL_TAFM2(method, "active list already generated\n");
		return;
	}

	while (item) {
		taf_list_t* next = item->next;

		if (item->used || item->bridged || item->changed) {
			WL_TAFM3(method, MACF"%s used %u, bridged %u, changed %u\n",
				TAF_ETHERC(item->scb_taf),
				TAF_TYPE(item->type), item->used, item->bridged, item->changed);

			wlc_taf_list_remove(&method->list, item);

			item->prev = local_list_end;

			if (local_list_end != NULL) {
				local_list_end->next = item;
			} else if (method->active_list == NULL) {
				method->active_list = item;
			}
			local_list_end = item;
		}
		item = next;
	}
}

static void BCMFASTPATH taf_ias_list_separate_sort(taf_method_info_t *method)
{
	TAF_ASSERT(method->ordering == TAF_LIST_SCORE_MINIMUM);

	WL_TAFM3(method, "\n");

	taf_ias_sched_active_list(method);

	if (method->active_list) {
		WL_TAFM3(method, "sort active list\n");
		wlc_taf_sort_list(method->taf_info, &method->active_list, TAF_LIST_SCORE_MINIMUM,
			TAF_IAS_NOWTIME(method));

		WL_TAFM3(method, "merge active and idle lists\n");
		method->list = wlc_taf_merge_list(method->taf_info, &method->active_list,
			&method->list, TAF_LIST_SCORE_MINIMUM, TAF_IAS_NOWTIME(method));
	}
}

static void BCMFASTPATH taf_ias_prepare_list(taf_method_info_t *method)
{
	if (method->list == NULL) {
		WL_TAFM4(method, "empty list\n");
		return;
	}

	taf_ias_pre_upd_list(method);

	if (method->ordering == TAF_LIST_SCORE_MINIMUM) {
		if (!TAF_OPT(method, POST_REL_SORT)) {
			taf_ias_list_separate_sort(method);
		}
	}
	TAF_ASSERT(method->active_list == NULL);

	taf_ias_post_upd_list(method);
}

static void BCMFASTPATH taf_ias_list_completed(taf_method_info_t *method)
{
	taf_list_t *item;
#if TAF_ENABLE_HIGHPRIO
	taf_ias_uni_state_t* uni_state = taf_method_get_uni_state(method);

	uni_state->hpp_available = 0;
#endif

	if (ias_cfg(method).scheduled && method->ordering == TAF_LIST_SCORE_MINIMUM &&
		TAF_OPT(method, POST_REL_SORT)) {

		taf_ias_list_separate_sort(method);
	}

	for (item = method->list; item; item = item->next) {
		if (TAF_TYPE_IS_DL(item->type)) {
			taf_scb_cubby_t *scb_taf = item->scb_taf;

			BCM_REFERENCE(scb_taf);
#if TAF_ENABLE_HIGHPRIO
			scb_taf->info.dl_notify = scb_taf->info.tid_enabled & scb_taf->info.dllsa;

			if (!scb_taf->info.inoperative &&
				scb_taf->info.hpp_available) {
				uni_state->hpp_available |= scb_taf->info.hpp_available;
			}
#endif /* TAF_ENABLE_HIGHPRIO */
		}
	}
#if TAF_ENABLE_HIGHPRIO
	if (uni_state->hpp_available) {
		taf_ias_retrig_start(method->taf_info,
			TAF_TIME_LOWLAT_HIGH_DEFAULT, NULL);
	}
#endif /* TAF_ENABLE_HIGHPRIO */
}

static void BCMFASTPATH taf_ias_unified_completed(wlc_taf_info_t* taf_info,
		taf_ias_uni_state_t *uni_state)
{
	expl_memset(&uni_state->real, 0, sizeof(uni_state->real));
#if TAF_ENABLE_UL
	uni_state->est_release_units[TAF_TRAFFIC_LEVEL1][TAF_TYPE_UL] = 0;
	uni_state->last_paired[TAF_TYPE_UL] = 0;
#endif
#if TAF_ENABLE_DELEGATE
	uni_state->remote.released_units[TAF_TRAFFIC_LEVEL1] = 0;
	uni_state->remote.released_units[TAF_TRAFFIC_LEVEL2] = 0;
	uni_state->remote.released_tab_units = 0;
#if TAF_ENABLE_HIGHPRIO
	uni_state->remote.hpp.released_tab_units = 0;
#endif
#endif /* TAF_ENABLE_DELEGATE */
	uni_state->total.released_units[TAF_TRAFFIC_LEVEL1] = 0;
#if TAF_ENABLE_TAB
	uni_state->total.released_units[TAF_TRAFFIC_LEVEL2] = 0;
	uni_state->total.released_tab_units = 0;
	uni_state->total.pending_tab_units = 0;
	uni_state->est_release_units[TAF_TRAFFIC_LEVEL2][TAF_TYPE_DL] = 0;
#endif
	expl_memset(&uni_state->extend, 0, sizeof(uni_state->extend));
	uni_state->est_release_units[TAF_TRAFFIC_LEVEL1][TAF_TYPE_DL] = 0;
	uni_state->waiting_schedule = 0;
	uni_state->release_type_present = 0;
	uni_state->bw_type_present = 0;
	uni_state->pairing_id = 0;
	uni_state->last_paired[TAF_TYPE_DL] = 0;
	uni_state->intermediate_sort = 0;
#if TAF_ENABLE_NAR
	uni_state->nar_traffic_map = 0;
#endif
#if TAF_ENABLE_MU_TX
	expl_memset(&uni_state->active_mu_count, 0, sizeof(uni_state->active_mu_count));
#endif
#if TAF_ENABLE_MU_BOOST
	memcpy(&uni_state->dl.last_active_mimo_count, &uni_state->dl.active_mimo_count,
	       sizeof(uni_state->dl.last_active_mimo_count));
	expl_memset(&uni_state->dl.active_mimo_count, 0, sizeof(uni_state->dl.active_mimo_count));
#endif
	uni_state->star_packet_received = FALSE;
	uni_state->resch_retriggered = FALSE;
#if TAF_ENABLE_MLO_V1
	if (!TAB_ENABLED(taf_info)) {
		uni_state->mlo_window_bmp = 0;
		expl_memset(&uni_state->mlo, 0, sizeof(uni_state->mlo));
		uni_state->mlo.reference_link = MLO_INVALID_LINKID;
	}
#endif
#if defined(TAF_DBG) && defined(WLSPP)
	expl_memset(&uni_state->debug, 0, sizeof(uni_state->debug));
#endif /* TAF_DBG && WLSPP */
}

static void BCMFASTPATH
taf_ias_optimise_aggsf(taf_release_context_t *context, taf_traffic_site_t site,
	taf_ias_sched_data_t* ias_sched)
{
	context->public.ias.aggsf = TAF_GET_AGG(ias_sched->aggsf[site]);
}

static void BCMFASTPATH
taf_ias_optimise_agg(taf_scb_cubby_t *scb_taf, int tid, taf_ias_sched_data_t* ias_sched,
	taf_trigger_cause_t trigger, taf_release_context_t *context)
{
	/* aggregation optimisation */

	/* hold_for_aggs = AMSDU optimise */
	bool hold_for_aggs = (trigger != TAF_TRIGGER_STAR_THRESHOLD);
	/* hold_for_aggp = AMPDU optimise */
	bool hold_for_aggp = FALSE;
	taf_method_info_t* scb_method = scb_taf->method;
	wlc_taf_info_t *taf_info = scb_method->taf_info;
	uint32 wme_ac = SCB_WME(scb_taf->scb) ? WME_PRIO2AC(tid) : AC_BE;
	int32 in_flight =
#if TAF_ENABLE_TAB
		context->tab ? SCB_TABS_INFLT_VAL(scb_taf->scb, tid) :
#endif
		TAF_SCB_PKTS_IN_FLT(scb_taf, tid);
#if TAF_ENABLE_MU_TX
	bool mu_agg_hold = TRUE;
#else
	const bool mu_agg_hold = TRUE;
#endif /* TAF_ENABLE_MU_TX */
	bool tab_enable = context->tab;
	taf_instance_id_t instance = TAF_INSTANCE_ID_LOCAL;

	BCM_REFERENCE(instance);

#if TAF_ENABLE_DELEGATE
	instance = context->instance;
#endif

	/* if max agg_wait time is defined, unblock if HOL has been blocked enough */
	if (ias_cfg(scb_method).agg_wait && ias_sched->agg_wait_short_timestamp) {
		uint32 nowtime = taf_timestamp(taf_info);

		if (TAF_SHORT_NOWTIME_ELAPSED(ias_sched->agg_wait_short_timestamp, nowtime)
				> TAF_GET_SHORT_TIMESTAMP(ias_cfg(scb_method).agg_wait)) {
			context->public.ias.opt_aggs = FALSE;
			context->public.ias.opt_aggp = FALSE;
			WL_TAFM2(scb_method, MACF" tid %u agg_wait expired, dur %u, "
				"instance %u\n", TAF_ETHERC(scb_taf), tid,
				TAF_SHORT_NOWTIME_ELAPSED(ias_sched->agg_wait_short_timestamp,
				nowtime), instance);
			return;
		}
	}

	if (scb_taf->info.inoperative || scb_taf->info.twt_sp) {
		context->public.ias.opt_aggs = FALSE;
		context->public.ias.opt_aggp = FALSE;
		return;
	}

#ifdef WDS_FREXP
	if (TAF_IS_WDS_STA(scb_taf)) {
		context->public.ias.opt_aggs = FALSE;
		context->public.ias.opt_aggp = FALSE;
		return;
	}
#endif /* WDS_FREXP */

#if TAF_ENABLE_TAB
#ifdef WLCFP
	if (tab_enable && TAF_CFP_MUST_SEED(scb_taf, tid)) {
		context->public.ias.opt_aggs = FALSE;
		context->public.ias.opt_aggp = FALSE;
		return;
	}
#endif /* WLCFP */
#endif /* TAF_ENABLE_TAB */

#if TAF_ENABLE_MU_TX
	if (!tab_enable && TAF_TECH_IDX_IS_DLOFDMA(scb_taf->info.tech_type[TAF_TYPE_DL][tid]) &&
		(ias_sched->mu_cnt > 0) && !TAF_OFDMA_OPT(scb_method, AGG_HOLD)) {

		mu_agg_hold = FALSE;

	} else if (!tab_enable &&
		TAF_TECH_IDX_IS_DLMIMO(scb_taf->info.tech_type[TAF_TYPE_DL][tid]) &&
		(ias_sched->mu_cnt > 0) && !TAF_MIMO_OPT(scb_method, AGG_HOLD)) {

		mu_agg_hold = FALSE;
	}
#endif /* TAF_ENABLE_MU_TX */

	/* This controls aggregation optimisation for real packet release - release
	 * function can be used to optimise (hold back) packets for aggregation.
	 * Aggregation optimisation is only done in case of immediate triggering;
	 * if normal IAS TX window is working, do not do this normally.
	 */

	if ((scb_method->type == TAF_EBOS) ||
#if TAF_ENABLE_HIGHPRIO
		TAF_IAS_IMPORTANT(ias_sched) || TAF_IAS_INFREQUENT(ias_sched) ||
#endif
		(wme_ac == AC_VO)) {
		/* traffic is prioritised, do not hold back for aggregation */
		hold_for_aggs = FALSE;
	}

	/* check traffic in-transit, if 0 do not hold for aggregation as left over
	* aggregation packets might never get sent without follow-up
	* new traffic which is not guaranteed to come
	*/
	hold_for_aggs = hold_for_aggs && (in_flight > 0) && mu_agg_hold;

#if TAF_ENABLE_TAB
	if (context->tab) {
		hold_for_aggs = hold_for_aggs && TAF_L2_ALLOW(scb_taf, tid);
	}
#endif
	/* if already plenty of in flight traffic, do not hold AMPDU as AQM can be fed */
	hold_for_aggp = hold_for_aggs &&
		((!tab_enable && (in_flight < scb_taf->info.max_pdu)) ||
		(tab_enable && in_flight == 0)) &&
		mu_agg_hold;

#if TAF_ENABLE_SQS_PULL
	{
		/* Is there more traffic on the way very soon...? Aggregation can be held as
		 * forthcoming traffic will add to packets already available. Leftover aggregation
		 * packets will ripple forward into the new arriving data where this decision will
		 * be made again next time.
		 */
		uint32 future_traffic = taf_ias_future_traffic(scb_taf, tid, FALSE);

		if (!future_traffic &&
			(scb_taf->info.sqs_released[instance] & (1 << tid))) {
			/*
			 * Some traffic was released but there is no more - this is the last cycle
			 * of SQS, don't hold the last part of the release for AMPDU agg purposes
			 * (AMPDU agg is relevant for releasing at all; once something is released,
			 * finish the job)
			 */
			hold_for_aggp = FALSE;
		}

		hold_for_aggs = hold_for_aggs || future_traffic;
		hold_for_aggp = hold_for_aggp || future_traffic;

		/*
		 * Remember the future traffic for the ampdu release later on.
		 */
		context->public.ias.future_traffic = MIN(future_traffic, BCM_UINT16_MAX);

	}
#endif /* TAF_ENABLE_SQS_PULL */

	/* flag to enable aggregation optimisation or not */
	context->public.ias.opt_aggs = hold_for_aggs;
	context->public.ias.opt_aggp = !context->tab && hold_for_aggp;

	/* pdu number threshold for AMPDU holding */
	context->public.ias.opt_aggp_limit =
		ias_cfg(scb_method).opt_aggp_limit < scb_taf->info.max_pdu ?
		ias_cfg(scb_method).opt_aggp_limit : scb_taf->info.max_pdu;

}

#if TAF_ENABLE_TAB
#if TAF_ENABLE_MU_TX
static void BCMFASTPATH
taf_ias_tab_mu_clean(taf_method_info_t *method, taf_scb_cubby_t *scb_taf, int tid,
	taf_list_type_t type, taf_ias_sched_data_t* ias_sched)
{
	wlc_taf_info_t* taf_info = method->taf_info;
	taf_scb_cubby_t *items[TAF_MAX_MU];
	taf_scb_cubby_t * item_scb_taf = scb_taf;
	uint32 pairing_id = ias_sched->release_config[type].pairing_id;
	uint32 release_len = ias_sched->release_config[type].units;
	taf_tech_type_t tech_idx = scb_taf->info.tech_type[type][tid];
	uint32 mu_count = 0;

	TAF_ASSERT(TAF_TYPE_IS_DL(type)); /* UL not handled yet */

	WL_TAFC(scb_taf, "tid %u\n", tid);
	ias_sched->tab_config[type].cancel = 1;

	while (item_scb_taf) {
		taf_ias_sched_data_t* item_ias_sched = TAF_IAS_TID_STATE(item_scb_taf, tid);

		TAF_ASSERT(item_ias_sched);
		TAF_ASSERT(item_ias_sched->tab_config[type].paired);
		TAF_ASSERT(item_ias_sched->release_config[type].pairing_id == pairing_id);

		if (item_scb_taf->info.tech_type[type][tid] != tech_idx) {
			WL_TAFERR(TAF_WLCT(taf_info), "repaired "MACF" tid %u tech %s is "
				"not matching "MACF" %s being cleaned\n",
				TAF_ETHERC(item_scb_taf), tid,
				TAF_TECH_NAME(item_scb_taf->info.tech_type[type][tid]),
				TAF_ETHERC(scb_taf), TAF_TECH_NAME(tech_idx));
		}

		if (item_ias_sched->prev_mu_flow != SCB_FLOWID_INVALID) {
			item_scb_taf = taf_get_cubby_flow(taf_info, item_ias_sched->prev_mu_flow);
		} else {
			break;
		}
	}
	TAF_ASSERT(item_scb_taf);

	while (item_scb_taf && mu_count < TAF_MAX_MU) {
		taf_ias_sched_data_t* item_ias_sched = TAF_IAS_TID_STATE(item_scb_taf, tid);

		if (item_scb_taf != scb_taf) {
			TAF_ASSERT(item_ias_sched);
			TAF_ASSERT(item_ias_sched->tab_config[type].paired);
			TAF_ASSERT(item_ias_sched->release_config[type].pairing_id == pairing_id);

			if (item_scb_taf->info.tech_type[type][tid] != tech_idx) {
				WL_TAFERR(TAF_WLCT(taf_info), "repaired "MACF" tid %u tech %s is "
					"not matching "MACF" %s being cleaned\n",
					TAF_ETHERC(item_scb_taf), tid,
					TAF_TECH_NAME(item_scb_taf->info.tech_type[type][tid]),
					TAF_ETHERC(scb_taf), TAF_TECH_NAME(tech_idx));
			}

			items[mu_count] = item_scb_taf;
			mu_count++;
			WL_TAFC(item_scb_taf, "tid %u is newly mu paired, new mu count %u\n",
				tid, mu_count);
		}

		if (item_ias_sched->next_mu_flow != SCB_FLOWID_INVALID) {
			item_scb_taf = taf_get_cubby_flow(taf_info, item_ias_sched->next_mu_flow);
		} else {
			break;
		}

	}

	ias_sched->tab_config[type].paired = FALSE;
	ias_sched->next_mu_flow = SCB_FLOWID_INVALID;
	ias_sched->prev_mu_flow = SCB_FLOWID_INVALID;

	TAF_ASSERT(mu_count < TAF_MAX_MU);

	if (mu_count >= 1) {
		WL_TAFM1(method, "final new mu total count is %u\n", mu_count);
		taf_ias_tech_alloc(method, items, mu_count, release_len, tech_idx, pairing_id,
			FALSE, tid, 0, TAF_TYPE_DL);

		return;
	}
}
#endif /* TAF_ENABLE_MU_TX */

static uint32 BCMFASTPATH
taf_ias_tab_fill(taf_method_info_t *method, taf_scb_cubby_t *scb_taf, int tid,
	taf_list_type_t type, taf_ias_sched_data_t* ias_sched, bool clean)
{
	wlc_info_t* wlc = TAF_WLCM(method);
	void * tabdriver = wlc->tab;
	void * tab;
	d11tab_txd_t * tab_txd;
	uint32 duration_units = 0;
	uint8 puqidx;
	uint32 time;
	uint32 inflight = 0;
	taf_source_type_t s_idx = TAF_SOURCE_UNDEFINED;
	taf_ias_group_info_t* ias_info = TAF_IAS_METHOD_GROUP_INFO(method);
	taf_ias_uni_state_t* uni_state = &ias_info->unified_state;
	taf_ias_sched_rel_stats_t * rel_stats;

	BCM_REFERENCE(uni_state);

	if (!TAF_TYPE_IS_DL(type)) {
		WL_TAFERR(wlc, "%s not done yet\n", TAF_TYPE(type));
		TAF_ASSERT(0);
		goto fail;
	}
	TAF_ASSERT(type < TAF_NUM_TAB_TYPES);

	if (ias_sched->tab_config[type].cancel) {
		WL_TAFM1(method, MACF" tid %u is cancelled\n", TAF_ETHERC(scb_taf), tid);
		goto fail;
	}

	if (!SCB_HAS_AMT(scb_taf->scb)) {
		/* SCB without AMT/RLM allocation uses mgmt PUQ */
		WL_TAFM1(method, MACF" tid %u is no AMT\n", TAF_ETHERC(scb_taf), tid);
		goto fail;
	}

#if TAF_ENABLE_DELEGATE
	if (ias_sched->tab_config[type].remote) {
		if (!(TAF_IS_MLO(scb_taf) && WLC_IS_MLC_AAP(wlc))) {
			WL_TAFERR(wlc, MACF" remote tab for non mlo scb\n",
				TAF_ETHERC(scb_taf));
			TAF_ASSERT(0);
			goto fail;
		}
		/* Get the puq idx from mlo cubby */
		puqidx = wlc_mlo_get_map_puq_idx(wlc, scb_taf->scb, tid);
		if (!WLC_HW_FIFO_IS_MLO(wlc, puqidx)) {
			WL_TAFERR(wlc, "non mlo puq %d\n", puqidx);
			TAF_ASSERT(0);
			goto fail;
		}

		if (wlc_puqmgr_puq_index_is_mgmt(TAF_WLCM(method), puqidx)) {
			WL_TAFERR(wlc, "mlo mgmt puq for "MACF" tid %d)\n",
				TAF_ETHERC(scb_taf), tid);
			goto fail;
		}

	}
	else
#endif /* TAF_ENABLE_DELEGATE */
	{
		if ((inflight = TAF_SCB_PKTS_IN_FLT(scb_taf, tid)) == 0) {
			if (!ias_sched->tab_config[type].puq_ps_clear) {
				WL_TAFM1(method, MACF" tid %u, no pkts in-flight ! (cq %u)\n",
					TAF_ETHERC(scb_taf), tid,
					SCB_PKTS_INFLT_CQCNT_VAL(scb_taf->scb, tid));
			}
			goto fail;
		}

		puqidx = scb_taf->scb->puq_idx[tid];
		if (!wlc_puqmgr_puq_index_is_alloc(TAF_WLCM(method), puqidx)) {
#if TAF_ENABLE_DELEGATE
			WL_TAFERR(wlc, MACF" tid %u, no puq %s\n", TAF_ETHERC(scb_taf), tid,
					(TAF_IS_MLO(scb_taf) && WLC_IS_MLC_AAP(wlc)) ?
					"- MLO STA local traffic on AAP" : "");
			TAF_ASSERT(TAF_IS_MLO(scb_taf) && WLC_IS_MLC_AAP(wlc));
#else
			WL_TAFERR(wlc, MACF" tid %u, no puq\n", TAF_ETHERC(scb_taf), tid);
			TAF_ASSERT(0);
#endif
			goto fail;
		}
	}

	if (SCB_TABS_INFLT_VAL(scb_taf->scb, tid) >= TAF_MAX_TAB_INFLIGHT) {
		WL_TAFERR_COND(wlc, FALSE, MACF" tid %u, too many tabs in flight %u\n",
			TAF_ETHERC(scb_taf), tid, SCB_TABS_INFLT_VAL(scb_taf->scb, tid));
		goto fail;
	}

	if (clean) {
		return ~0;
	}

	rel_stats = &ias_sched->rel_stats;
	duration_units = ias_sched->tab_config[type].units;

	TAF_ASSERT(duration_units > 0);

	if (!(tab = wlc_tab_pkt_get(tabdriver))) {
		WL_TAFERR(wlc, "cannot allocate tab\n");
		TAF_ASSERT(0);
		goto fail;
	}

	tab_txd = (d11tab_txd_t*) ((uint8 *)PKTDATA(wlc->osh, tab) + WLTAB_PAD_SZ);

	tab_txd->lmac.puqidx = puqidx;
	tab_txd->lmac.type = TAF_TYPE_IS_DL(type) ? 0 : 1;
	tab_txd->lmac.score = 0;
	tab_txd->lmac.nss = 0;
	tab_txd->lmac.unused0 = 0;
	tab_txd->lmac.hpp = 0;

	tab_txd->umac.scb_flowid = TAF_GET_FLOWID_GLOBAL(scb_taf);
	tab_txd->umac.taf_scb_idx = scb_taf->taf_scb_idx;
	tab_txd->umac.prio = tid;
	tab_txd->umac.index = ias_sched->tab_config[type].index;
	tab_txd->umac.level2 = ias_sched->tab_config[type].level2;
	if (ias_sched->tab_config[type].puq_ps_clear) {
		ias_sched->puq_clearing = tab_txd->umac.puq_ps_clear = 1;
	} else {
		tab_txd->umac.puq_ps_clear = 0;
	}
	tab_txd->umac.dontq = ias_sched->tab_config[type].dontq;

	TAF_ASSERT(method->type >= 0 && method->type < (1 << D11TAB_METHOD_TYPE_BITS));
	tab_txd->umac.method_type = method->type;

	if (ias_sched->tab_config[type].dontq) {
		TAF_ASSERT(TAF_GET_DONTQ(scb_taf, tid) && ias_sched->tab_config[type].level2);
		TAF_CLEAR_DONTQ(scb_taf, tid);
	}

	if (tab_txd->umac.level2) {
		TAF_ASSERT(scb_taf->info.l2tab_inflight[tid] < TAF_MAX_TAB_INFLIGHT);
		scb_taf->info.l2tab_inflight[tid]++;
	}

#if TAF_ENABLE_DELEGATE
	if (ias_sched->tab_config[type].remote) {
		s_idx = ias_sched->tab_config[type].level2 ?
			TAF_SOURCE_DELEGATE_L2 : TAF_SOURCE_DELEGATE_L1;

		tab_txd->umac.remote = 1;
	} else /* fall-through condition */
#endif
	{
		tab_txd->umac.remote = 0;
	}

	TAF_SET_TAG_IDX(WLPKTTAG(tab), tab_txd->umac.index);
	TAF_SET_TAG_UNITS(WLPKTTAG(tab), TAF_PKTTAG_TAB);
	TAF_SET_TAG(WLPKTTAG(tab));
	TAF_SET_TAG_IMPORTANT(WLPKTTAG(tab), ias_sched->tab_config[type].important);
	TAF_SET_TAG_HPPONLY(WLPKTTAG(tab), ias_sched->tab_config[type].hpp_only);
#if TAF_ENABLE_HIGHPRIO
	if (ias_sched->tab_config[type].hpp_only) {
		rel_stats->data.tab.hpp_count++;
	}
#endif /* TAF_ENABLE_DELEGATE */

	tab_txd->lmac.mucount =
#if TAF_ENABLE_UL
		TAF_TYPE_IS_UL(type) ? TAF_BASE1_GET(ias_sched->ul_mu_cnt) :
#endif
		TAF_BASE1_GET(ias_sched->mu_cnt);

#if TAF_ENABLE_MU_TX
	TAF_U32_INC(rel_stats->data.scaled_mu_count[type],
		tab_txd->lmac.mucount << TAF_STATS_SCALE_SHIFT);
#endif
	tab_txd->lmac.unused1 = 0;

	tab_txd->umac.tafduration[0] = duration_units & 0xFFFF;
	tab_txd->umac.tafduration[1] = duration_units >> 16;

	taf_ias_score_update(method, scb_taf, tid, TAF_TAB_COMPLETE, duration_units, 0, type, TRUE);
	taf_ias_rel_first(method, scb_taf,  tid, TAF_TAB_COMPLETE, type, TRUE);

	if (tab_txd->umac.level2) {
		TAF_U32_INC(rel_stats->data.sched_l2_tab_count[type], TAF_STATS_QNTM);
	}

	TAF_U32_INC(rel_stats->data.tab.total_units, duration_units);

	if (taf_ias_nar_traffic(scb_taf, tid, s_idx)) {
		tab_txd->umac.tafdur_scale = (3 << TAF_TAB_SCALE_SHIFT) / 4;
	} else {
		uint32 taf_scale = TAF_TAB_SCALE_FACTOR;

		tab_txd->umac.tafdur_scale = (uint16)taf_scale;
	}

	TAF_ASSERT(duration_units <= (1 << (32 - TAF_TAB_SCALE_SHIFT)));

	tab_txd->lmac.duration =
		TAF_UNITS_TO_MICROSEC(((duration_units * (tab_txd->umac.tafdur_scale)) >>
		TAF_TAB_SCALE_SHIFT));

#if TAF_ENABLE_MU_TX
	if (TAF_TECH_IDX_IS_DLMU(scb_taf->info.tech_type[type][tid])) {

		tab_txd->lmac.mufirst = ias_sched->tab_config[type].mufirst;

		if (TAF_TAB_OPT(ias_info, MU_FIX)) {
			tab_txd->lmac.duration = 1;
		} else if (TAF_TAB_OPT(ias_info, MU_FIX2)) {
			tab_txd->lmac.duration = 1000;
		}
		tab_txd->lmac.lifetime = ias_info->mu_exp;
	} else
#endif
	{
		tab_txd->lmac.mufirst = 0;
		tab_txd->lmac.lifetime = 0;
	}
#if TAF_ENABLE_MU_TX
	if (tab_txd->lmac.mufirst) {
		TAF_U32_INC(rel_stats->data.mufirst[type], TAF_STATS_QNTM);
	}
#endif
	tab_txd->lmac.group_id = (ias_sched->tab_config[type].index << TAF_IAS_MAX_PAIRING_BITS) |
		ias_sched->release_config[type].pairing_id;

	time = taf_timestamp(method->taf_info);
	tab_txd->umac.time[0] = time & 0xFFFF;
	tab_txd->umac.time[1] = time >> 16;

	tab_txd->umac.taf_tagged = TAF_IS_TAGGED(WLPKTTAG(tab));
	tab_txd->umac.tag_method = TAF_GET_TAG_MTHD(WLPKTTAG(tab));
	tab_txd->umac.tag_pktinfo = TAF_GET_TAG_PKTINFO(WLPKTTAG(tab));

	if (wlc_tab_pkt_enq(tabdriver, tab) == BCME_OK) {
		if (inflight > (ias_sched->aggmpdu / 2)) {
			ias_sched->last_inflight = inflight - (ias_sched->aggmpdu / 2);
		} else {
			ias_sched->last_inflight = 0;
		}

		WL_TAFM1(method, "[tab] fid: 0x%x "MACF" tid %u (pkts inflight %u), puq %u, "
			"lmac duration %uus, taf duration %uus (%u units), "
			"mu count %u%s, group_id %d, "
			"%s %s\n",
			tab_txd->lmac.frameid,
			TAF_ETHERC(scb_taf), tid, inflight, puqidx,
			tab_txd->lmac.duration,
			TAF_UNITS_TO_MICROSEC(duration_units), duration_units,
			tab_txd->lmac.mucount,
			tab_txd->lmac.mufirst ? " mu_first" :  "",
			tab_txd->lmac.group_id,
			tab_txd->umac.level2 ? "L2" : "",
#if TAF_ENABLE_HIGHPRIO
			ias_sched->tab_config[type].hpp_only ? "hpp" :
#endif
			"");

		return duration_units;
	} else {
		WL_TAFERR(wlc, "cannot enqueue tab\n");
	}
fail:
	if (!ias_sched->tab_config[type].puq_ps_clear && !clean) {
		taf_ias_traffic_lost(method, scb_taf, tid, ias_sched->tab_config[type].units,
			ias_sched->tab_config[type].index,
			ias_sched->tab_config[type].important,
			ias_sched->tab_config[type].hpp_only,
			ias_sched->tab_config[type].remote,
			type);
	}
	taf_ias_retrig_start(method->taf_info, TAF_IAS_L2_RETRIG_POLL, NULL);
	return 0;
}

static uint32 BCMFASTPATH
taf_ias_tab_generate(taf_method_info_t *method, taf_release_context_t *context, bool clean)
{
	taf_list_t *item;
	uint32 tab_count = 0;
	taf_scb_cubby_t *scb_taf = NULL;
	int tid = 0;
	int widx = -1;
	uint32 total_tabdur_units = 0;
	taf_ias_uni_state_t* uni_state = taf_method_get_uni_state(method);

	for (item = method->list; item && tab_count < uni_state->tab_req; item = item->next) {
		taf_list_type_t type;
		bool fail = FALSE;

		if (!item->tab && !clean) {
			WL_TAFM3(method, MACF" not flagged for tabbing\n",
				TAF_ETHERC(item->scb_taf));
			continue;
		}

		scb_taf = item->scb_taf;
		type = item->type;
		TAF_ASSERT(type < TAF_NUM_TAB_TYPES);

		if (!TAF_TYPE_IS_DL(type)) {
			WL_TAFERR(TAF_WLCM(method), MACF" type %s not supported yet!\n",
				TAF_ETHERC(scb_taf), TAF_TYPE(type));
			continue;
		}

		FOR_EACH_PRIO_BY_SERVICE_ORDER(tid) {
			taf_ias_sched_data_t* ias_sched = TAF_IAS_TID_STATE(scb_taf, tid);
			uint32 tabdur_units;

			if (!(item->tab & (1 << tid))) {
				if (ias_sched) {
					if (!clean) {
						expl_memset(&ias_sched->tab_config,
							0, sizeof(ias_sched->tab_config));
#if TAF_ENABLE_MU_TX
						ias_sched->next_mu_flow = SCB_FLOWID_INVALID;
						ias_sched->prev_mu_flow = SCB_FLOWID_INVALID;
#endif
					}
#if TAF_ENABLE_MU_TX
					else if (ias_sched->tab_config[type].paired) {
						WL_TAFM2(method, MACF" tid %u is MU "
							"paired and not flagged for tabbing\n",
							TAF_ETHERC(scb_taf), tid);
						taf_ias_tab_mu_clean(method, scb_taf, tid,
							type, ias_sched);
					}
#endif
				}
				continue;
			}

			TAF_ASSERT(ias_sched);
			TAF_ASSERT(uni_state->tab_req > 0);

			if (clean &&
				(ias_sched->tab_config[type].units == 0 ||
				ias_sched->tab_config[type].cancel)) {

				WL_TAFM1(method, MACF" tid %u, %s\n",
					TAF_ETHERC(scb_taf), tid,
					ias_sched->tab_config[type].cancel ?
					"cancelled" : "zero duration");

#if TAF_ENABLE_MU_TX
				if (ias_sched->tab_config[type].paired) {
					WL_TAFM2(method, MACF" tid %u is MU paired and "
						"zero duration\n",
						TAF_ETHERC(scb_taf), tid);
					taf_ias_tab_mu_clean(method, scb_taf, tid,
						type, ias_sched);
				}
#endif
				item->tab &= ~(1 << tid);
				uni_state->tab_req--;

				if (!ias_sched->tab_config[type].puq_ps_clear) {
					taf_ias_traffic_lost(method, scb_taf, tid,
							ias_sched->tab_config[type].units,
							ias_sched->tab_config[type].index,
							ias_sched->tab_config[type].important,
							ias_sched->tab_config[type].hpp_only,
							ias_sched->tab_config[type].remote,
							type);
				}
				continue;
			}

			if (clean && ias_sched->tab_config[type].level2 &&
				scb_taf->info.l2tab_inflight[tid]) {

				WL_TAFM1(method, MACF" tid %u level 2 already in flight "
					"(total in flight %u)\n",
					TAF_ETHERC(scb_taf), tid,
					SCB_TABS_INFLT_VAL(scb_taf->scb, tid));
#if TAF_ENABLE_MU_TX
				if (ias_sched->tab_config[type].paired) {
					taf_ias_tab_mu_clean(method, scb_taf, tid, type, ias_sched);
				}
#endif
				item->tab &= ~(1 << tid);
				uni_state->tab_req--;
				taf_ias_traffic_lost(method, scb_taf, tid,
						ias_sched->tab_config[type].units,
						ias_sched->tab_config[type].index,
						ias_sched->tab_config[type].important,
						ias_sched->tab_config[type].hpp_only,
						ias_sched->tab_config[type].remote,
						type);
				continue;
			}

#if TAF_ENABLE_MU_TX
			if (clean && ias_sched->tab_config[type].paired &&
				!taf_ias_tab_fill(method, scb_taf, tid, type, ias_sched, TRUE)) {

				WL_TAFM1(method, MACF" tid %u is MU paired and "
					"tab will fail\n",
					TAF_ETHERC(scb_taf), tid);

				taf_ias_tab_mu_clean(method, scb_taf, tid, type, ias_sched);

				item->tab &= ~(1 << tid);
				uni_state->tab_req--;

				taf_ias_traffic_lost(method, scb_taf, tid,
						ias_sched->tab_config[type].units,
						ias_sched->tab_config[type].index,
						ias_sched->tab_config[type].important,
						ias_sched->tab_config[type].hpp_only,
						ias_sched->tab_config[type].remote,
						type);
				continue;
			}
#endif /* TAF_ENABLE_MU_TX */

			if (clean) {
				continue;
			}

			item->tab &= ~(1 << tid);

			if (widx == -1) {
				if (ias_sched->tab_config[type].puq_ps_clear == FALSE) {
					widx = ias_sched->tab_config[type].index;
				}
#ifdef TAF_DEBUG_VERBOSE
				context->public.ias.index = ias_sched->tab_config[type].index;
#endif
			}
#ifdef TAF_DEBUG_VERBOSE
			TAF_ASSERT((ias_sched->tab_config[type].index == widx) ||
					(ias_sched->tab_config[type].puq_ps_clear));
#endif

			tabdur_units =
				taf_ias_tab_fill(method, scb_taf, tid, type, ias_sched, FALSE);

			if (tabdur_units > 0) {
				tab_count++;

				total_tabdur_units +=
					ias_sched->tab_config[type].puq_ps_clear ?
					0 : tabdur_units;
				WL_TAFC(scb_taf, "tid %u, %u units, tab in "
					"flight++ --> %u\n", tid, tabdur_units,
					SCB_TABS_INFLT_VAL(scb_taf->scb, tid));

				/* release means that pkts are in a puq, so set L2 pend */
				TAF_SET_L2_PENDING(scb_taf, tid);

				uni_state->released_tabs[ias_sched->tab_config[type].index][type]++;

				if (scb_taf->info.l2tab_inflight[tid]) {
					TAF_SET_L2_INFLIGHT(scb_taf, tid);
				}
			} else {
				if (!ias_sched->tab_config[type].puq_ps_clear) {
					fail = TRUE;
				}
				TAF_ASSERT(uni_state->tab_req > 0);
				uni_state->tab_req--;
			}
			expl_memset(&ias_sched->tab_config,
				0, sizeof(ias_sched->tab_config));
#if TAF_ENABLE_MU_TX
			ias_sched->next_mu_flow = SCB_FLOWID_INVALID;
			ias_sched->prev_mu_flow = SCB_FLOWID_INVALID;
#endif
		}
		if (fail) {
			if (SCB_HAS_AMT(scb_taf->scb)) {
				WL_TAFM1(method, MACF" tab FAILURE\n", TAF_ETHERC(scb_taf));
			}
		}
	}

#ifdef TAF_DEBUG_VERBOSE
	if (!clean) {
		context->tabdur_units += total_tabdur_units;
	}

	if (widx >= 0 && !clean) {
		WL_TAFM2(method, "window %u total tab duration released %uus (%u units), "
			"sched %u, cumul %u\n", widx,
			TAF_UNITS_TO_MICROSEC(total_tabdur_units), total_tabdur_units,
			uni_state->total_sched_units[widx][TAF_TYPE_DL],
			uni_state->cumul_units[widx][TAF_TYPE_DL]);
	}
#endif /* TAF_DEBUG_VERBOSE */

	if (clean) {
		/* run over everything again and release TABS */
		return taf_ias_tab_generate(method, context, FALSE);
	}

	return tab_count;
}

static void BCMFASTPATH
taf_ias_tab_release(wlc_taf_info_t* taf_info, taf_release_context_t *context)
{
	taf_scheduler_kind sched = TAF_EBOS;
	taf_ias_uni_state_t *uni_state = taf_get_uni_state(taf_info);

	BCM_REFERENCE(uni_state);

	for (; sched <= LAST_IAS_SCHEDULER; sched++) {
		taf_method_info_t* method = taf_get_method_info(taf_info, sched);

		if (!method || !method->list || !ias_cfg(method).tid_active ||
			!ias_cfg(method).scheduled) {

			if (method && method->list) {
				if (ias_cfg(method).tid_active) {
					WL_TAFM2(method, "nothing to tab\n");
				}
			}
			continue;
		}
		context->tab_count += taf_ias_tab_generate(method, context, TRUE);
	}

	WL_TAFT2(taf_info, "total tabs released %u\n\n", context->tab_count);

#ifdef TAF_DEBUG_VERBOSE
	if (context->tab_count) {
		int widx = context->public.ias.index;

		WL_TAFT2(taf_info, "window %u, sched %u, tabdur %u, cumul %u, hpp only %d\n",
			widx, uni_state->total_sched_units[widx][TAF_TYPE_DL],
			context->tabdur_units, uni_state->cumul_units[widx][TAF_TYPE_DL],
#if TAF_ENABLE_HIGHPRIO
			uni_state->hpp_only);
#else
			0);
#endif

#if TAF_ENABLE_HIGHPRIO
		if (!uni_state->hpp_only && uni_state->cur_trigger != TAF_TRIGGER_IMMEDIATE)
#endif /* TAF_ENABLE_HIGHPRIO */
		{
			bool fm = uni_state->total_sched_units[widx][TAF_TYPE_DL] ==
				(context->tabdur_units +
				uni_state->cumul_units[widx][TAF_TYPE_DL]);

			if (!fm) {
				WL_TAFERR(TAF_WLCT(taf_info), "%s fm check fail: widx %d, "
					"total_sched_units = %d != "
					"tabdur_units %d + cumul_units %d\n",
					TAF_TYPE(TAF_TYPE_DL), widx,
					uni_state->total_sched_units[widx][TAF_TYPE_DL],
					context->tabdur_units,
					uni_state->cumul_units[widx][TAF_TYPE_DL]);
			}
			TAF_ASSERT(fm);
		}
	}
#endif /* TAF_DEBUG_VERBOSE */
#if TAF_ENABLE_HIGHPRIO
	uni_state->hpp_only = FALSE;
#endif /* TAF_ENABLE_HIGHPRIO */
}
#endif /* TAF_ENABLE_TAB */

#if TAF_ENABLE_UL
static void BCMFASTPATH
taf_ias_optimise_ulagg(taf_scb_cubby_t *scb_taf, int tid, taf_ias_uni_state_t* uni_state,
	taf_release_context_t *context)
{
	taf_ias_sched_data_t* ias_sched;

	if (uni_state->under_scheduled && (ias_sched = TAF_IAS_TID_STATE(scb_taf, tid))) {
		/* aggregation optimisation */
		context->public.ias.opt_aggp = TAF_GET_AGG(ias_sched->rx_max_aggn);
	} else {
		context->public.ias.opt_aggp = 0;
	}

}
#endif /* TAF_ENABLE_UL */

static taf_release_complete_t BCMFASTPATH
taf_ias_send_source(taf_method_info_t *method, taf_scb_cubby_t *scb_taf,
	int tid, taf_source_type_t s_idx, taf_ias_uni_state_t* uni_state,
	taf_ias_sched_data_t* ias_sched, taf_release_context_t *context, taf_list_type_t type)
{
	wlc_taf_info_t* taf_info = method->taf_info;
	uint32 actual_release = 0;
#if TAF_ENABLE_TAB
	uint32 released_tab_units = 0;
	uint32 remote_release = 0;
#endif
#if TAF_ENABLE_SQS_PULL
	uint32 virtual_release = 0;
	uint32 pending_release = 0;
#else
#if defined(TAF_DBG) || defined(TAF_USE_EVENT_LOG)
	const uint32 virtual_release = 0;
	const uint32 pending_release = 0;
#endif /* TAF_DBG || TAF_USE_EVENT_LOG */
#endif /* TAF_ENABLE_SQS_PULL */
	uint32 extend_units = 0;
	uint32 released_units = 0;
	uint32 released_bytes = 0;
	uint32 time_limit_units;
	uint32 time_limit_units_tab;
	bool force;
	uint32 pre_qlen = 0;
	uint32 post_qlen = 0;
	uint32 release_n = 0;
	taf_ias_group_info_t* ias_info;
	taf_traffic_level_t lvl = TAF_SRC_LEVEL(s_idx);

	TAF_ASSERT(ias_sched);

#if defined(TAF_DBG) || defined(TAF_USE_EVENT_LOG)
	BCM_REFERENCE(virtual_release);
	BCM_REFERENCE(pending_release);
#endif /* TAF_DBG || TAF_USE_EVENT_LOG */

	if (!TAF_IAS_SOURCE_ENABLED(ias_sched, s_idx)) {
		return TAF_REL_COMPLETE_NOTHING;
	}

	if (TAF_IS_SUSPENDED(scb_taf, tid, type)) {
		return TAF_REL_COMPLETE_BLOCKED_SUSP_FIFOS;
	}

#if TAF_ENABLE_DELEGATE
	if (TAF_SOURCE_IS_REMOTE(s_idx) && uni_state->remote_blocked) {
		return TAF_REL_COMPLETE_BLOCKED_REMOTE;
	}
	if (TAF_SOURCE_IS_REMOTE(s_idx) && taf_is_remote_data_blocked(taf_info)) {
		return TAF_REL_COMPLETE_BLOCKED_DATAFIFO;
	}
#endif
	context->public.ias.min_rel_count = 0;

	ias_info = TAF_IAS_GROUP_INFO(taf_info);

#if TAF_ENABLE_TAB
	if (TAB_ENABLED(taf_info)) {
		if ((TAF_SOURCE_IS_LEVEL1(s_idx) && TAF_IS_L1_DATABLOCKED(scb_taf)) ||
			(TAF_SOURCE_IS_LEVEL2(s_idx) && TAF_IS_L2_DATABLOCKED(scb_taf))) {

			return TAF_REL_COMPLETE_BLOCKED_DATAFIFO;
		}
		if (TAF_SOURCE_IS_LEVEL1(s_idx) &&
			TAF_IS_L1_SUSPENDED(scb_taf, tid, TAF_TYPE_DL)) {

			return TAF_REL_COMPLETE_BLOCKED_SUSP_FIFOS;
		}

		if (TAF_SOURCE_IS_LEVEL2(s_idx) &&
			SCB_TABS_INFLT_VAL(scb_taf->scb, tid) >= 2) {

			WL_TAFM1(method, MACF" tid %u, skip level 2 source %s with many tabs "
				"in flight %u\n", TAF_ETHERC(scb_taf),
				tid, TAF_SOURCE_NAME(s_idx),
				SCB_TABS_INFLT_VAL(scb_taf->scb, tid));
			return TAF_REL_COMPLETE_NOTHING;
		}
	}
#endif /* TAF_ENABLE_TAB */

	time_limit_units = taf_ias_window_total(method, uni_state, type);
	force = (scb_taf->info.force & (1 << tid)) ? TRUE : FALSE;
	context->public.ias.was_emptied = FALSE;
	context->public.ias.is_ps_mode = scb_taf->info.inoperative;

#if TAF_ENABLE_DELEGATE
	if (TAF_SOURCE_IS_PSQ(s_idx)) {
		context->public.ias.mlo_inactive = (scb_taf->info.mlo_inactive_map & (1 << tid)) ?
			TAB_ENABLED(taf_info) : FALSE;
	} else {
		context->public.ias.mlo_inactive = FALSE;
	}
#endif
#if TAF_ENABLE_TAB
	if (lvl == TAF_TRAFFIC_LEVEL2 && TAF_SOURCE_IS_LOCAL(s_idx)) {
		/* update the DB */
		scb_taf->info.traffic.count[s_idx][tid] =
			TAF_SCB_PKTS_IN_FLT(scb_taf, tid);
	}
#endif
	context->public.ias.traffic_count_available = scb_taf->info.traffic.count[s_idx][tid];
	context->public.ias.min_mpdu_dur_units = ias_info->min_mpdu_dur[type];

#if TAF_ENABLE_SQS_PULL
	if (TAF_SOURCE_IS_VIRTUAL(s_idx)) {
		TAF_ASSERT(scb_taf->info.pkt_pull[TAF_INSTANCE_ID_LOCAL].request[tid] == 0);
		/* margin here is used to ask SQS for extra packets beyond nominal */

		context->public.ias.margin = ias_cfg(method).margin;
	}
#endif /* TAF_ENABLE_SQS_PULL */

#ifdef BCMHWA
	if (((TAF_SOURCE_IS_VIRTUAL(s_idx) && TAF_IAS_OPT(ias_info, OUTPUT_FULL_PULL)) ||
		(TAF_SOURCE_IS_REAL(s_idx) && TAF_IAS_OPT(ias_info, OUTPUT_FULL)))) {

		bool check_output = taf_info->cont_rel;
#if TAF_ENABLE_TAB
		if (TAB_ENABLED(taf_info) && !taf_info->puq_avail_check && !check_output &&
			scb_taf->timestamp[type] &&
			SCB_TABS_INFLT_VAL(scb_taf->scb, tid) == 0) {

			uint32 elapsed =
				TAF_IAS_NOWTIME(method) - scb_taf->timestamp[type];
			/*
			 * if last release was some time ago, it is unlikely the
			 * available space will improve due to unprocessed txstatus,
			 * so we should be able to rely on the value right now
			 */
			check_output = (elapsed > TAF_TIME_HIGH_MAX);
		}
#endif /* TAF_ENABLE_TAB */

		if (check_output) {
			uint16 space_remaining =
				wlc_scb_txfifo_avail_mpdu_space(TAF_WLCT(taf_info),
				scb_taf->scb, tid,
				TAF_GET_AGG(ias_sched->aggsf[TAF_SITE_LOCAL]),
				taf_info->puq_avail_check);

			WL_TAFM1(method, MACF"%s tid %u puq space_remaining %u\n",
				TAF_ETHERC(scb_taf), TAF_TYPE(TAF_TYPE_DL), tid, space_remaining);

			context->public.ias.max_npkt_limit = space_remaining *
				TAF_GET_AGG(ias_sched->aggsf[TAF_SITE_LOCAL]);
			context->public.ias.max_npkt_limit_check = TRUE;
		}
	}
#endif /* BCMHWA */

	if (TAF_SOURCE_IS_LOCAL(s_idx) && TAF_SOURCE_IS_REAL(s_idx) && TAF_SOURCE_IS_DL(s_idx) &&
		!TAF_SOURCE_IS_PSQ(s_idx)) {

		/* Record exact level of queue before; this is required because AMSDU
		* in AMPDU is variable according to various configs and situations, and it
		* is necessary to measure this again after release to see what actually went
		* for accurate packet size estimation
		*/
		pre_qlen = taf_info->funcs[s_idx].pktqlen_fn(TAF_GET_SRC_HANDLE(taf_info, s_idx),
			ias_sched->handle[s_idx].scbh, ias_sched->handle[s_idx].tidh,
			TAF_IAS_NOWTIME(method), &TAF_IAS_PKT_SIZE(ias_sched, TAF_TYPE_DL),
			&ias_sched->aggsf[TAF_SOURCE_SITE(s_idx)]);

		if (pre_qlen == 0) {
			if (TAB_ENABLED(taf_info) && TAF_IS_MLO(scb_taf) &&
				(TAF_SOURCE_IS_PUQ(s_idx) ||
				((scb_taf->info.inoperative) && TAF_SOURCE_IS_PSQ(s_idx)))) {
				WL_TAFM1(method, MACF"%s tid %u source %s is empty (was %u)\n",
						TAF_ETHERC(scb_taf), TAF_TYPE(TAF_TYPE_DL), tid,
						TAF_SOURCE_NAME(s_idx),
						scb_taf->info.traffic.count[s_idx][tid]);
			} else {
				WL_TAFERR(TAF_WLCT(taf_info),
						MACF"%s tid %u source %s is empty (was %u)\n",
						TAF_ETHERC(scb_taf), TAF_TYPE(TAF_TYPE_DL), tid,
						TAF_SOURCE_NAME(s_idx),
						scb_taf->info.traffic.count[s_idx][tid]);
			}
			TAF_ASSERT(TAF_SOURCE_IS_PUQ(s_idx) ||
				((scb_taf->info.inoperative) && TAF_SOURCE_IS_PSQ(s_idx)));

			context->public.complete = TAF_REL_COMPLETE_ERR;
			context->public.ias.was_emptied = TRUE;
			return context->public.complete;
		}
	}

#if TAF_ENABLE_TAB
	TAF_IAS_SCHED_MINL2(scb_taf, tid);

	if (context->tab) {
		uint32 consume = taf_ias_tab_consume(scb_taf, tid);
		uint32 tgt = TAF_IAS_TAB_INFLIGHT_TGT(scb_taf, tid);

		if (scb_taf->info.traffic.est_units[TAF_TRAFFIC_LEVEL2][TAF_TYPE_DL][tid] < tgt &&
			!taf_ias_nar_traffic(scb_taf, tid, s_idx)) {

			context->public.ias.overrelease_target = tgt -
			scb_taf->info.traffic.est_units[TAF_TRAFFIC_LEVEL2][TAF_TYPE_DL][tid];
			time_limit_units_tab = TAF_TAB_VAL_EXPAND(time_limit_units);
			consume = TAF_TAB_VAL_EXPAND(consume);
			time_limit_units_tab =
				MAX(time_limit_units_tab, context->public.ias.overrelease_target);
			time_limit_units_tab = MAX(time_limit_units_tab, consume);
		} else {
			context->public.ias.overrelease_target = 0;
			time_limit_units_tab = time_limit_units;
		}
		context->public.ias.tab_release_limit = time_limit_units_tab;
	} else
#endif /* TAF_ENABLE_TAB */
	{
		time_limit_units_tab = time_limit_units;
	}

	context->public.complete = TAF_REL_COMPLETE_TIME_LIMIT;
	context->public.ias.time_limit_units = time_limit_units;

	if (TAF_TYPE_IS_DL(type) && !scb_taf->info.inoperative) {
		if (TAF_SOURCE_IS_AMPDU(s_idx)) {
			/* aggregation optimisation */
			taf_ias_optimise_agg(scb_taf, tid, ias_sched, uni_state->trigger, context);
		}
#if TAF_ENABLE_NAR
		else if (TAF_SOURCE_IS_NAR(s_idx)) {
			uni_state->nar_traffic_map |= (1 << tid);
		}
#endif
	} else if (TAF_SOURCE_IS_UL(s_idx)) {
#if TAF_ENABLE_UL
		/* UL aggregation optimisation */
		taf_ias_optimise_ulagg(scb_taf, tid, uni_state, context);
#endif
	} else {
		context->public.ias.opt_aggs = FALSE;
		context->public.ias.opt_aggp = FALSE;
		context->public.ias.aggsf = 1;
	}

	if ((TAF_IAS_TOTAL_RELUNITS(uni_state) + released_units) >= time_limit_units_tab) {
		WL_TAFM2(method, MACF" tid %u %s TAF_IAS_TOTAL_RELUNITS = %u, released_units = %u, "
			"time_limit_units_tab %u\n",
			TAF_ETHERC(scb_taf), tid, TAF_SOURCE_NAME(s_idx),
			TAF_IAS_TOTAL_RELUNITS(uni_state), released_units, time_limit_units_tab);
	}

	/* for accounting, real or virtual both get counted here */
	while ((TAF_IAS_TOTAL_RELUNITS(uni_state) + released_units) < time_limit_units_tab) {

		bool result;
#if TAF_ENABLE_TAB
		bool tab_limit =
			(TAF_IAS_TOTAL_RELUNITS(uni_state) + released_units) >= time_limit_units;

		if (tab_limit) {
			WL_TAFM1(method, MACF"%s tid %u source %s tab limit %u/%u/%u\n",
				TAF_ETHERC(scb_taf), TAF_TYPE(type), tid, TAF_SOURCE_NAME(s_idx),
				TAF_IAS_TOTAL_RELUNITS(uni_state), released_units,
				time_limit_units);
		}
#endif
		context->public.ias.total.released_units = TAF_IAS_TOTAL_RELUNITS(uni_state) +
				released_units;

		context->public.ias.total.units_to_fill = (signed)time_limit_units -
			(signed)(context->public.ias.actual.released_units +
#if TAF_ENABLE_SQS_PULL
			context->public.ias.virtual.released_units +
			context->public.ias.pending.released_units +
#endif
			context->public.ias.total.released_units);

		context->public.mode = TAF_SOURCE_IS_REAL(s_idx) ?
#ifdef WLCFP
			TAF_RELEASE_MODE_REAL_FAST :
#else
			TAF_RELEASE_MODE_REAL :
#endif /* WLCFP */
			TAF_RELEASE_MODE_VIRTUAL;

		context->public.complete = TAF_REL_COMPLETE_NULL;
		context->public.ias.bounced = FALSE;

		ias_info->bounce_protect_p = &context->public.ias.bounced;

		result = taf_info->funcs[s_idx].release_fn(TAF_GET_SRC_HANDLE(taf_info, s_idx),
			ias_sched->handle[s_idx].scbh, ias_sched->handle[s_idx].tidh, force,
			&context->public);

		if (!scb_taf->info.inoperative && context->public.ias.bounced) {
			WL_TAFERR(TAF_WLCT(taf_info), MACF"%s tid %u source %s bounced\n",
				TAF_ETHERC(scb_taf), TAF_TYPE(type), tid, TAF_SOURCE_NAME(s_idx));
		}

		ias_info->bounce_protect_p = NULL;

#if TAF_ENABLE_TAB
		if (TAF_SOURCE_IS_REMOTE(s_idx) && TAF_SOURCE_IS_LEVEL1(s_idx)) {
			TAF_ASSERT(context->public.ias.actual.release == 0);
			TAF_ASSERT(context->public.ias.virtual.release == 0);

			TAF_ASSERT(context->tab);

			remote_release += context->public.ias.remote.release;
			context->public.ias.remote.release = 0;

			released_units += context->public.ias.remote.released_units;
			context->public.ias.remote.released_units = 0;

			released_units += context->public.ias.pending.released_units;
			context->public.ias.pending.released_units = 0;
		} else
#endif /* TAF_ENABLE_TAB */
#if TAF_ENABLE_SQS_PULL
		if (TAF_SOURCE_IS_VIRTUAL(s_idx)) {
			TAF_ASSERT(context->public.ias.actual.release == 0);

			virtual_release += context->public.ias.virtual.release;
			context->public.ias.virtual.release = 0;

			pending_release += context->public.ias.pending.release;
			context->public.ias.pending.release = 0;

			released_units += context->public.ias.virtual.released_units;
			context->public.ias.virtual.released_units = 0;

			released_units += context->public.ias.pending.released_units;
			context->public.ias.pending.released_units = 0;
		} else
#endif /* TAF_ENABLE_SQS_PULL */
		{
			actual_release += context->public.ias.actual.release;
			context->public.ias.actual.release = 0;

			released_units += context->public.ias.actual.released_units;
			context->public.ias.actual.released_units = 0;

			released_bytes += context->public.ias.actual.released_bytes;
			context->public.ias.actual.released_bytes = 0;
		}

		extend_units += context->public.ias.extend.units;
		context->public.ias.extend.units = 0;
#if TAF_ENABLE_TAB
		if (context->tab) {
			TAF_ASSERT(type < TAF_NUM_TAB_TYPES);

			if (!tab_limit) {
				bool act_tr = context->public.ias.actual.tab_release > 0;

				released_tab_units += context->public.ias.actual.tab_release;

				if (act_tr) {
					if (TAF_SOURCE_IS_LEVEL2(s_idx)) {
						ias_sched->tab_config[type].level2 = 1;
					}
					if (TAF_SOURCE_IS_REMOTE(s_idx)) {
						ias_sched->tab_config[type].remote = 1;
					}
				}

				if ((TAF_SOURCE_IS_SQS(s_idx) || TAF_SOURCE_IS_DELEGATE1(s_idx)) &&
					context->public.complete == TAF_REL_COMPLETE_RESTRICTED) {

					ias_sched->release_config[type].restricted = 1;
				}

				if (act_tr &&
					(TAF_SOURCE_IS_REMOTE(s_idx) ||
					TAF_SOURCE_IS_REAL(s_idx))) {

					TAF_REL_UNITS_LIMIT_CHECK(ias_sched->tab_config[type].units,
						context->public.ias.actual.tab_release);

					ias_sched->tab_config[type].units +=
						context->public.ias.actual.tab_release;

					if (ias_sched->release_config[type].units &&
						(ias_sched->tab_config[type].units >
						ias_sched->release_config[type].units)) {

						uint32 delta = ias_sched->tab_config[type].units -
							ias_sched->release_config[type].units;

						WL_TAFM3(method, MACF" tid %u capping [tab] %u "
							"--> %u\n",
							TAF_ETHERC(scb_taf), tid,
							ias_sched->tab_config[type].units,
							ias_sched->release_config[type].units);

						ias_sched->tab_config[type].units =
							ias_sched->release_config[type].units;

						if (released_tab_units >= delta) {
							released_tab_units -= delta;
						} else {
							WL_TAFERR(TAF_WLCM(method), MACF" tid %u "
								"released_tab_units %u, delta %u, "
								"rel limit %u, tab_units %u\n",
								TAF_ETHERC(scb_taf), tid,
								released_tab_units, delta,
								ias_sched->release_config[type].
								units,
								ias_sched->tab_config[type].units);
							TAF_ASSERT(0);
						}
					}
					if (ias_sched->release_config[type].units &&

						(ias_sched->tab_config[type].units <
						ias_sched->release_config[type].units) &&

						(ias_sched->release_config[type].restricted ||
						(TAF_SOURCE_IS_LOCAL(s_idx) &&
						taf_ias_fifo_is_full(scb_taf, tid, ias_info,
						type)))) {

						uint32 delta =
							ias_sched->release_config[type].units -
							ias_sched->tab_config[type].units;

						WL_TAFM2(method, MACF" tid %u curtailed, "
							"raising [tab] %u --> %u\n",
							TAF_ETHERC(scb_taf), tid,
							ias_sched->tab_config[type].units,
							ias_sched->release_config[type].units);

						ias_sched->tab_config[type].units =
							ias_sched->release_config[type].units;

						released_tab_units += delta;
					}
				} else if (TAF_SOURCE_IS_SQS(s_idx) && taf_info->puq_avail_check &&
					ias_sched->release_config[type].restricted &&
					ias_sched->release_config[type].units > 0 &&
					ias_sched->release_config[type].units >
					released_tab_units) {

					WL_TAFM2(method, MACF" tid %u %s restricted, "
						"raising release %u --> %u\n",
						TAF_ETHERC(scb_taf), tid, TAF_SOURCE_NAME(s_idx),
						released_tab_units,
						ias_sched->release_config[type].units);

					released_tab_units = ias_sched->release_config[type].units;
				}
			}

			WL_TAFM2(method, MACF"%s tid %u, rel %u/%u, [tab] %u/%u/%u %s%s\n",
				TAF_ETHERC(scb_taf), TAF_TYPE(type), tid,
				released_units, actual_release,
				context->public.ias.actual.tab_release,
				ias_sched->tab_config[type].units, released_tab_units,
				TAF_SOURCE_IS_LEVEL2(s_idx) ? "L2" : "",
				tab_limit ? "TL" : "");

			context->public.ias.actual.tab_release = 0;
		}
#endif /* TAF_ENABLE_TAB */
		if (context->public.ias.was_emptied) {
			break;
		}
#if TAF_ENABLE_SQS_PULL
		if ((TAF_SOURCE_IS_REAL(s_idx) && context->public.ias.actual.release == 0) ||
			(TAF_SOURCE_IS_VIRTUAL(s_idx) &&
			context->public.ias.virtual.release == 0) ||
			!result)
#else
		if (context->public.ias.actual.release == 0 || !result)
#endif /* TAF_ENABLE_SQS_PULL */
		{
			break;
		}

		if (force && released_units >= TAF_MICROSEC_TO_UNITS(taf_info->force_time)) {
			scb_taf->info.force &= ~(1 << tid);
			break;
		}
	}

	if (released_units) {
		if (TAF_SOURCE_IS_LOCAL(s_idx) && TAF_SOURCE_IS_REAL(s_idx) &&
			TAF_SOURCE_IS_DL(s_idx) && !TAF_SOURCE_IS_PSQ(s_idx)) {

			post_qlen = taf_info->funcs[s_idx].pktqlen_fn(
				TAF_GET_SRC_HANDLE(taf_info, s_idx),
				ias_sched->handle[s_idx].scbh, ias_sched->handle[s_idx].tidh,
				TAF_IAS_NOWTIME(method),
				&ias_sched->rel_stats.data.pkt_size_mean[TAF_STAT_DL],
				&ias_sched->aggsf[TAF_SOURCE_SITE(s_idx)]);

#if defined(WL_SPC) || defined(BCM_WKB)
			/**
			 * Release path may detransform pre-aggregated packets and reenqueue
			 * resulting legacy (next-linked) packet chain back to AMDU queue;
			 * therefore pre_qlen > post_qlen assumption may not hold. These cases
			 * are observed in roaming scenarios. As these cases are relatively
			 * infrequent, TAF will skip updating stats for this TAF cycle by
			 * setting post_qlen to pre_qlen, so that release_n becomes zero.
			 */
			if (post_qlen > pre_qlen) {
				post_qlen = pre_qlen;
			}
#endif /* defined(WL_SPC) || defined(BCM_WKB) */
			TAF_ASSERT(pre_qlen >= post_qlen);

			scb_taf->info.traffic.count[s_idx][tid] = post_qlen;
			release_n = pre_qlen - post_qlen;
		}

#if TAF_ENABLE_MU_TX
		if (TAF_TECH_IDX_IS_DLMU(scb_taf->info.tech_type[type][tid]) &&
			TAF_OPSTATE_IS_VIRTUAL_PKTS(TAF_OPSTATE_GET(method->taf_info)) &&
			ias_sched->release_config[type].mu_units > 0 &&
			released_units < ias_sched->release_config[type].mu_units) {

			if (uni_state->extend.mu_window_dur_units + released_units >=
				ias_sched->release_config[type].mu_units) {

				uni_state->extend.mu_window_dur_units += released_units;

				uni_state->extend.mu_window_dur_units -=
					ias_sched->release_config[type].mu_units;
			} else {
				uni_state->extend.mu_window_dur_units = 0;
			}
			WL_TAFM1(method, "%s new mu window extend = %u\n",
				TAF_TECH_NAME(scb_taf->info.tech_type[type][tid]),
				uni_state->extend.mu_window_dur_units);
		}
#endif /* TAF_ENABLE_MU_TX */

#if (TAF_ENABLE_SQS_PULL || TAF_ENABLE_TAB) && !TAF_LOGL4
		if (method->type != TAF_VIRTUAL_MARKUP)
#endif
		{
			WL_TAFM1(method, MACF"%s tid %u %s: tot_units %6u, rel %5u, "
#if TAF_ENABLE_TAB
				"[tab] %u, "
#endif
				"ext %3u, "
				"%3u real (%3un) "
#if TAF_ENABLE_SQS_PULL
				"/ %3u virt "
#endif
#if TAF_ENABLE_TAB
				"/ %3u rmte "
#endif
				"/ %2u pend, ridx %u, %u:%s%s\n",
				TAF_ETHERC(scb_taf), TAF_TYPE(type), tid,
				TAF_SOURCE_NAME(s_idx), TAF_IAS_TOTAL_RELUNITS(uni_state),
				released_units,
#if TAF_ENABLE_TAB
				released_tab_units,
#endif
				extend_units,
				actual_release, release_n,
#if TAF_ENABLE_SQS_PULL
				virtual_release,
#endif
#if TAF_ENABLE_TAB
				remote_release,
#endif
				pending_release,
#if TAF_ENABLE_MU_TX
				scb_taf->info.scb_stats.ias.data.ridx_used[type],
#else
				0,
#endif
				context->public.complete,
				TAF_REL_COMPLETE_TXT(context->public.complete),
				context->public.ias.was_emptied ? " E":"");
		}
	} else {
#if TAF_ENABLE_SQS_PULL && !TAF_LOGL3
		if (method->type != TAF_VIRTUAL_MARKUP ||
			context->public.complete >= TAF_REL_COMPLETE_NOTHING)
#endif
		{
			WL_TAFM1(method, MACF"%s %s: no release (%u/%u) reason %02u:%s\n",
				TAF_ETHERC(scb_taf), TAF_TYPE(type), TAF_SOURCE_NAME(s_idx),
				TAF_IAS_TOTAL_RELUNITS(uni_state), time_limit_units,
				context->public.complete,
				TAF_REL_COMPLETE_TXT(context->public.complete));
#if TAF_ENABLE_MU_TX && TAF_ENABLE_TAB
			if (TAB_ENABLED(taf_info) &&
				TAF_TECH_IDX_IS_DLMU(scb_taf->info.tech_type[type][tid]) &&
				ias_sched->release_config[type].mu_units > 0) {

				if (uni_state->extend.mu_window_dur_units >=
					ias_sched->release_config[type].mu_units) {

					uni_state->extend.mu_window_dur_units -=
						ias_sched->release_config[type].mu_units;
				} else {
					uni_state->extend.mu_window_dur_units = 0;
				}
				WL_TAFM1(method, "%s new mu window extend = %u\n",
					TAF_TECH_NAME(scb_taf->info.tech_type[type][tid]),
					uni_state->extend.mu_window_dur_units);
			}
#endif /* TAF_ENABLE_MU_TX  && TAF_ENABLE_TAB */
		}
	}

	/* the following is statistics across the TID state which is global across all SCB using
	 * that TID
	 */

	uni_state->total.released_units[lvl] +=
#if TAF_ENABLE_TAB
		TAB_ENABLED(taf_info) ?  released_tab_units :
#endif
		released_units;

#if TAF_ENABLE_TAB
	if (TAF_SOURCE_IS_REAL(s_idx)) {
		uni_state->total.released_tab_units += released_tab_units;
	}
	if (TAF_SOURCE_IS_REMOTE(s_idx)) {
		uni_state->total.pending_tab_units += released_tab_units;
	}
	WL_TAFM3(method, "total released L1 units %u / L2 units %u\n",
		uni_state->total.released_units[TAF_TRAFFIC_LEVEL1],
		uni_state->total.released_units[TAF_TRAFFIC_LEVEL2]);
#else
	WL_TAFM2(method, "total released units %u\n",
		uni_state->total.released_units[TAF_TRAFFIC_LEVEL1]);
#endif
	if (TAF_SOURCE_IS_REAL(s_idx) &&
		TAF_IAS_TOTAL_RELUNITS(uni_state) >= time_limit_units_tab &&
		!ias_sched->release_config[type].done) {

		ias_sched->release_config[type].done = 1;
		WL_TAFM2(method, MACF"%s tid %u setting done %u units > %u\n",
			TAF_ETHERC(scb_taf), TAF_TYPE(type), tid,
			TAF_IAS_TOTAL_RELUNITS(uni_state), time_limit_units_tab);
	}

	uni_state->extend.rounding_units += extend_units;

#if TAF_ENABLE_DELEGATE
	if (remote_release) {
		TAF_ASSERT(TAF_SOURCE_IS_REMOTE(s_idx));

		context->remote_release += remote_release;
		taf_info->total_remote_requests++;

		TAF_ASSERT(scb_taf->info.traffic.count[s_idx][tid] >= remote_release);
		scb_taf->info.traffic.count[s_idx][tid] -= remote_release;

		/* TODO: handle Level2 */
		uni_state->remote.released_units[TAF_TRAFFIC_LEVEL1] += released_units;
		uni_state->remote.released_tab_units += released_tab_units;
//		uni_state->data[TAF_TRAFFIC_LEVEL1].virtual_units += released_tab_units;
#if TAF_ENABLE_HIGHPRIO
		if (TAF_IAS_IMPORTANT(ias_sched) || TAF_IAS_INFREQUENT(ias_sched)) {
			uni_state->remote.hpp.released_tab_units += released_tab_units;
		}
#endif
	}
#endif /* TAF_ENABLE_DELEGATE */

#if TAF_ENABLE_SQS_PULL
	if (virtual_release) {
		TAF_ASSERT(TAF_SOURCE_IS_VIRTUAL(s_idx));
		context->virtual_release += virtual_release;
		TAF_PKTPULL_REQ_INCR(scb_taf, tid, TAF_INSTANCE_ID_LOCAL, virtual_release);
		scb_taf->info.pkt_pull_map[TAF_INSTANCE_ID_LOCAL] |= (1 << tid);
		taf_info->total_pull_rqsts[TAF_INSTANCE_ID_LOCAL]++;
		uni_state->data[TAF_TRAFFIC_LEVEL1].virtual_units +=
#if TAF_ENABLE_TAB
			context->tab ? released_tab_units :
#endif
			released_units;
		TAF_ASSERT(scb_taf->info.traffic.count[TAF_SOURCE_HOST_SQS][tid] >=
			virtual_release);
		scb_taf->info.traffic.count[TAF_SOURCE_HOST_SQS][tid] -= virtual_release;

		WL_TAFT3(taf_info, "total_pull_rqsts %u\n",
			taf_info->total_pull_rqsts[TAF_INSTANCE_ID_LOCAL]);
	}
	context->pending_release += pending_release;
#endif /* TAF_ENABLE_SQS_PULL */

	if (actual_release) {
#if TAF_ENABLE_SQS_PULL
		TAF_ASSERT(TAF_SOURCE_IS_REAL(s_idx));

		if (TAF_TYPE_IS_DL(type)) {
			scb_taf->info.sqs_released[TAF_INSTANCE_ID_LOCAL] |= (1 << tid);
		}
#endif /* TAF_ENABLE_SQS_PULL */

#if TAF_ENABLE_UL
		if (TAF_SOURCE_IS_UL(s_idx)) {
			if (scb_taf->info.traffic.count[s_idx][tid] >= actual_release) {
				scb_taf->info.traffic.count[TAF_SOURCE_UL][tid] -= actual_release;
			} else {
				WL_TAFERR_DUMP(TAF_WLCT(taf_info),
					MACF"%s tid %u excess packets release (%u, %u)\n",
					TAF_ETHERC(scb_taf), TAF_TYPE(TAF_TYPE_UL), tid,
					scb_taf->info.traffic.count[TAF_SOURCE_UL][tid],
					actual_release);
				scb_taf->info.traffic.count[TAF_SOURCE_UL][tid] = 0;
			}
		}
#endif

#if TAF_ENABLE_TAB
		if (context->tab) {
			WL_TAFT3(taf_info, "tuit %s %u --> %u (%s: level %d, remote %d)\n",
				TAF_TYPE(type),
				uni_state->total_units_in_transit[type],
				uni_state->total_units_in_transit[type] + released_tab_units,
				TAF_SOURCE_NAME(s_idx), TAF_SOURCE_IS_LEVEL2(s_idx) ? 2 : 1,
				TAF_SOURCE_IS_REMOTE(s_idx));

			if (TAF_OPSTATE_IS_VIRTUAL_PKTS(TAF_OPSTATE_GET(method->taf_info)) ||
				(TAF_LISTDL(scb_taf).tab & (1 << tid))) {

				uni_state->real[type].released_units += released_tab_units;
				uni_state->total_units_in_transit[type] += released_tab_units;
#if TAF_ENABLE_DELEGATE
				if (TAF_SOURCE_IS_REMOTE(s_idx) && TAF_SOURCE_IS_LEVEL2(s_idx)) {
					uni_state->remote_units_in_transit[type] +=
						released_tab_units;
#if TAF_ENABLE_HIGHPRIO
					if (TAF_IAS_IMPORTANT(ias_sched) ||
						TAF_IAS_INFREQUENT(ias_sched)) {

						uni_state->remote_hpp_units_in_transit[type] +=
							released_tab_units;
					}
#endif /* TAF_ENABLE_HIGHPRIO */
				}
#endif /* TAF_ENABLE_DELEGATE */
			}
			uni_state->real[type].released_tab_units += released_tab_units;
		} else
#endif /* TAF_ENABLE_TAB */
		{
			uni_state->real[type].released_units += released_units;
			uni_state->total_units_in_transit[type] += released_units;
		}

		/* the following statistics are temporary prior to update into SCB,TID link */
		uni_state->data[lvl].stats.release_pcount += actual_release;
		uni_state->data[lvl].stats.release_units += released_units;
#if TAF_ENABLE_TAB
		uni_state->data[lvl].release_tab_units += released_tab_units;
#endif
		uni_state->data[lvl].stats.release_bytes += released_bytes;

		if (TAF_TYPE_IS_DL(type)) {
			uni_state->data[lvl].stats.release_ncount += release_n;

			WL_TAFM3(method, MACF"%s tid %u important %d\n", TAF_ETHERC(scb_taf),
				TAF_TYPE(TAF_TYPE_DL), tid, TAF_IAS_IMPORTANT(ias_sched));
#if TAF_ENABLE_HIGHPRIO
			if (TAF_IAS_IMPORTANT(ias_sched) || TAF_IAS_INFREQUENT(ias_sched)) {
				if (!TAF_SOURCE_IS_DELEGATE2(s_idx)) {
					uni_state->data[lvl].hpp.release_pcount += actual_release;
					uni_state->data[lvl].hpp.release_units += released_units;
					uni_state->data[lvl].hpp.release_bytes += released_bytes;
					uni_state->data[lvl].hpp.release_ncount += release_n;
					uni_state->real[type].hpp.released_units += released_units;
				}
#if TAF_ENABLE_TAB
				if (context->tab) {
					uni_state->hpp.total_units_in_transit[type] +=
						released_tab_units;
				} else
#endif /* TAF_ENABLE_TAB */
				{
					uni_state->hpp.total_units_in_transit[type] +=
						released_units;
				}
			}
#endif /* TAF_ENABLE_HIGHPRIO */
		}

		/* this is global across the whole scheduling interval */
		context->actual_release += actual_release;
		context->actual_release_n += release_n;

#if TAF_ENABLE_HIGHPRIO
		if (TAF_IAS_TXTHRTLE(ias_sched) && TAF_IAS_IMPORTANT(ias_sched)) {
			ias_sched->rel_stats.hpp.txthrtl_cnt++;
		} else if (TAF_IAS_IMPORTANT(ias_sched)) {
			ias_sched->rel_stats.hpp.only_cnt++;
		}
#endif
	}
#if TAF_ENABLE_SQS_PULL
	else if (TAF_STATE_VIRTUAL_PKTS(taf_info) && TAF_SOURCE_IS_AMPDU(s_idx) &&
		context->public.complete == TAF_REL_COMPLETE_NOTHING_AGG) {

		context->public.complete = TAF_REL_COMPLETE_WAITING_V2R;
	}
#endif

	if (scb_taf->info.traffic.count[s_idx][tid] == 0) {
		scb_taf->info.traffic.map[s_idx] &= ~(1 << tid);
	}

#ifdef TAF_DBG
	TAF_ASSERT(context->public.complete >= 0 &&
		context->public.complete < TAF_NUM_REL_COMPLETE_TYPES);
	ias_info->debug.completion[context->public.complete]++;
#endif
	if (TAF_REL_COMPLETE_IS_BLOCKED(context->public.complete) ||
		(TAF_SOURCE_IS_REAL(s_idx) &&
		context->public.complete == TAF_REL_COMPLETE_RESTRICTED)) {

		WL_TAFT1(taf_info, MACF"%s tid %u resync due to %s (%s)\n",
			TAF_ETHERC(scb_taf), TAF_TYPE(type), tid,
			TAF_REL_COMPLETE_TXT(context->public.complete), TAF_SOURCE_NAME(s_idx));

		ias_info->resync.set[type] = TRUE;
	}
#ifdef TAF_DEBUG_VERBOSE
	if (TRUE &&
#ifndef TAF_MEMTRACE_USE_EVENT_LOG
		taf_info->trace.buf &&
#endif /* TAF_MEMTRACE_USE_EVENT_LOG */
		(context->public.complete >= TAF_REL_COMPLETE_ERR &&
		context->public.complete <= TAF_REL_COMPLETE_BOUNCED) &&
		(!TAF_MODE_IS_LAT(taf_info) || !TAF_IAS_OPT(ias_info, RETRIG_RESCH_HPP))) {

		WL_TAFT1(taf_info, "(DUMP) "MACF"%s tid %u auto flagged dump due to %s (%s)\n",
			TAF_ETHERC(scb_taf), TAF_TYPE(type), tid,
			TAF_REL_COMPLETE_TXT(context->public.complete), TAF_SOURCE_NAME(s_idx));
		WL_TAF_SET_DUMP(taf_info);
	}
#endif /* TAF_DEBUG_VERBOSE */

	return context->public.complete;
}

void BCMFASTPATH taf_ias_decay_dl_stats(taf_ias_sched_rel_stats_t* rel_stats,
	taf_ias_coeff_t* decay, uint32 now_time, bool delegated)
{
	uint32 elapsed;
	int32 time_correction = 0;
	uint32 coeff;

	if (rel_stats->data.calc_timestamp[TAF_STAT_DL] != 0) {
		elapsed = now_time - rel_stats->data.calc_timestamp[TAF_STAT_DL];
	} else {
		elapsed = 0;
		rel_stats->data.calc_timestamp[TAF_STAT_DL] = now_time;
	}

	TAF_ASSERT(elapsed < TAF_TIMER_WRAP_LIMIT);
	coeff = taf_ias_decay_score(TAF_STATS_MAX_VAL, decay, elapsed, &time_correction);

	if (coeff < TAF_STATS_MAX_VAL) {
		taf_instance_id_t instance;

		rel_stats->data.calc_timestamp[TAF_STAT_DL] = now_time - time_correction;

		TAF_IAS_DECAY_STATS(coeff, rel_stats->data.release.total_units);

		for (instance = TAF_INSTANCE_ID_LOCAL; instance < TAF_NUM_INSTANCE_ID;
			instance++) {

			TAF_IAS_DECAY_STATS(coeff,
				rel_stats->data.release.nexus[instance].total_ncount);

			TAF_IAS_DECAY_STATS(coeff,
				rel_stats->data.release.nexus[instance].total_pcount);

			TAF_IAS_DECAY_STATS(coeff,
				rel_stats->data.release.nexus[instance].total_bytes);

			TAF_IAS_DECAY_STATS(coeff,
				rel_stats->data.sched_count[instance][TAF_TYPE_DL]);

			if (!delegated) {
				break;
			}
		}

#if TAF_ENABLE_TAB
		TAF_IAS_DECAY_STATS(coeff, rel_stats->data.tab.usercount);
		TAF_IAS_DECAY_STATS(coeff, rel_stats->data.tab.status_count);
		TAF_IAS_DECAY_STATS(coeff, rel_stats->data.sched_tab_count[TAF_TYPE_DL]);
		TAF_IAS_DECAY_STATS(coeff, rel_stats->data.sched_l2_tab_count[TAF_TYPE_DL]);
#if TAF_ENABLE_MU_TX
		TAF_IAS_DECAY_STATS(coeff, rel_stats->data.mufirst[TAF_TYPE_DL]);
#endif
		TAF_IAS_DECAY_STATS(coeff, rel_stats->data.tab.total_units);
		TAF_IAS_DECAY_STATS(coeff, rel_stats->data.tab.consumed_units);
		TAF_IAS_DECAY_STATS(coeff, rel_stats->data.tab.reason_empty);
		TAF_IAS_DECAY_STATS(coeff, rel_stats->data.tab.reason_noconsume);
		TAF_IAS_DECAY_STATS(coeff, rel_stats->data.tab.reason_consume);
		TAF_IAS_DECAY_STATS(coeff, rel_stats->data.tab.reason_other);
#endif /* TAF_ENABLE_TAB */
		TAF_IAS_DECAY_STATS(coeff, rel_stats->data.tx.scaled_pcount);
		TAF_IAS_DECAY_STATS(coeff, rel_stats->data.tx.scaled_acount);
#if TAF_ENABLE_MU_TX
		TAF_IAS_DECAY_STATS(coeff, rel_stats->data.scaled_mu_count[TAF_TYPE_DL]);
#endif
	}
}

#if TAF_ENABLE_RX_MON
void BCMFASTPATH taf_ias_decay_rx_stats(taf_ias_sched_rel_stats_t* rel_stats,
	taf_ias_scb_rx_stats_t* rx_stats,
	taf_ias_coeff_t* decay,
	int tid, uint32 now_time, bool delegated)
{
	uint32 elapsed;
	int32 time_correction = 0;
	uint32 coeff;

	if (tid != TAF_UL_PRIO) {
		return;
	}

	if (rel_stats->data.calc_timestamp[TAF_STAT_RX] != 0) {
		elapsed = now_time - rel_stats->data.calc_timestamp[TAF_STAT_RX];
	} else {
		elapsed = 0;
		rel_stats->data.calc_timestamp[TAF_STAT_RX] = now_time;
	}

	TAF_ASSERT(elapsed < TAF_TIMER_WRAP_LIMIT);
	coeff = taf_ias_decay_score(TAF_STATS_MAX_VAL, decay, elapsed, &time_correction);

	if (coeff < TAF_STATS_MAX_VAL) {
		rel_stats->data.calc_timestamp[TAF_STAT_RX] = now_time - time_correction;

		TAF_IAS_DECAY_STATS(coeff, rx_stats->bytes);
		TAF_IAS_DECAY_STATS(coeff, rx_stats->time);
		TAF_IAS_DECAY_STATS(coeff, rx_stats->scaled_pcount);
		TAF_IAS_DECAY_STATS(coeff, rx_stats->scaled_acount);
		TAF_IAS_DECAY_STATS(coeff, rx_stats->max_pcount);

		TAF_IAS_DECAY_STATS(coeff, rx_stats->scaled_trig_null_count);
		TAF_IAS_DECAY_STATS(coeff, rx_stats->scaled_trig_count);
		TAF_IAS_DECAY_STATS(coeff, rx_stats->total_dur_units);
		TAF_IAS_DECAY_STATS(coeff, rx_stats->rate);
		TAF_IAS_DECAY_STATS(coeff, rx_stats->scaled_nusrs);

		TAF_U32_INC(rx_stats->time,
			now_time - rx_stats->prev_timestamp);
		rx_stats->prev_timestamp = now_time;
	}
}
#endif /* TAF_ENABLE_RX_MON */

static void BCMFASTPATH taf_ias_decay_sch_stats(taf_scheduler_scb_stats_t* sch_stats,
	taf_ias_coeff_t* decay, uint32 now_time)
{
	uint32 elapsed;
	int32 time_correction = 0;
	uint32 coeff;

	if (sch_stats->global.rdata.tx.calc_timestamp != 0) {
		elapsed = now_time - sch_stats->global.rdata.tx.calc_timestamp;
	} else {
		elapsed = 0;
		sch_stats->global.rdata.tx.calc_timestamp = now_time;
	}

	TAF_ASSERT(elapsed < TAF_TIMER_WRAP_LIMIT);
	coeff = taf_ias_decay_score(TAF_STATS_MAX_VAL, decay, elapsed, &time_correction);

	if (coeff < TAF_STATS_MAX_VAL) {
		int nss;

		sch_stats->global.rdata.tx.calc_timestamp = now_time - time_correction;

		for (nss = 0; nss < TAF_MAX_MU_NSS; nss++) {
			TAF_IAS_DECAY_STATS(coeff, sch_stats->global.rdata.tx.total_pcount[nss]);
			TAF_IAS_DECAY_STATS(coeff, sch_stats->global.rdata.tx.total_rate[nss]);
		}
		TAF_IAS_DECAY_STATS(coeff, sch_stats->global.rdata.tx.total_nss);
		TAF_IAS_DECAY_STATS(coeff, sch_stats->global.rdata.tx.total_airtime);
	}
}

static void BCMFASTPATH
taf_ias_tx_sched_upd(taf_scb_cubby_t *scb_taf, taf_ias_tx_upd_stats_t *stats,
	taf_ias_sched_data_t* ias_sched, uint32 timestamp, taf_ias_coeff_t* decay,
	taf_instance_id_t instance)
{
	/*
	* This calculates the average packet size from what has been released. It is going to be
	* used under SQS, to forward predict how many virtual packets to be converted.
	*/
	taf_ias_sched_rel_stats_t* rel_stats;
	uint32 ncount = stats->release_ncount;
	uint32 pcount;
	uint32 release_units;
	uint32 release_bytes;

	if (ncount == 0) {
		return;
	}

	rel_stats = &ias_sched->rel_stats;
	pcount = stats->release_pcount;
	release_units = stats->release_units;
	release_bytes = stats->release_bytes;

	WL_TAFCN(scb_taf, "instance %d, rel bytes %u, rel p %u, rel n %u\n", instance,
		release_bytes, pcount, ncount);

	taf_ias_decay_dl_stats(rel_stats, decay,
		timestamp, TAF_IS_MAP_MLO(scb_taf));

	/* HOL blocking resolved, reset the starting timestamp */
	if (ias_sched->agg_wait_short_timestamp) {
		ias_sched->agg_wait_short_timestamp = 0;
	}

	/*
	* packet counts are scaled here, as at low data rates, the discrete low packet count
	* loses precision when doing exponential decay; the scaling gives a
	* notional fractional pkt count to help the accuracy
	*/
	TAF_U32_INC(rel_stats->data.release.nexus[instance].total_ncount,
		(ncount << TAF_STATS_SCALE_SHIFT));
	TAF_U32_INC(rel_stats->data.release.nexus[instance].total_pcount,
		(pcount << TAF_STATS_SCALE_SHIFT));
	TAF_U32_INC(rel_stats->data.release.nexus[instance].total_bytes, release_bytes);

	if (instance == TAF_INSTANCE_ID_LOCAL) {
		TAF_U32_INC(rel_stats->data.release.total_units, release_units);
	}
	TAF_ASSERT(rel_stats->data.release.nexus[instance].total_ncount);

	rel_stats->data.pkt_size_mean[TAF_STAT_DL] = taf_ias_rel_stats_tx_pkt_size(rel_stats);
}

#if TAF_ENABLE_UL
static void BCMFASTPATH
taf_ias_ul_decay_stats(taf_ias_sched_rel_stats_t* rel_stats, taf_ias_coeff_t* decay,
	uint32 timestamp)
{
	uint32 elapsed;
	uint32 coeff;
	int32 time_correction = 0;

	if (rel_stats->data.ul.calc_timestamp != 0) {
		elapsed = timestamp - rel_stats->data.ul.calc_timestamp;
	} else {
		elapsed = 0;
		rel_stats->data.ul.calc_timestamp = timestamp;
	}
	TAF_ASSERT(elapsed < TAF_TIMER_WRAP_LIMIT);

	coeff = taf_ias_decay_score(TAF_STATS_MAX_VAL, decay, elapsed, &time_correction);

	if (coeff < TAF_STATS_MAX_VAL) {
		rel_stats->data.ul.calc_timestamp = timestamp - time_correction;

		TAF_IAS_DECAY_STATS(coeff, rel_stats->data.ul.total_units);
		TAF_IAS_DECAY_STATS(coeff, rel_stats->data.ul.total_bytes);
		TAF_IAS_DECAY_SIGNED_STATS(coeff, rel_stats->data.ul.adj_bytes);
		TAF_IAS_DECAY_STATS(coeff, rel_stats->data.sched_count[TAF_TYPE_UL]);
#if TAF_ENABLE_TAB
		TAF_IAS_DECAY_STATS(coeff, rel_stats->data.sched_tab_count[TAF_TYPE_UL]);
#endif
		TAF_IAS_DECAY_STATS(coeff, rel_stats->data.scaled_mu_count[TAF_TYPE_UL]);
#ifdef TAF_DBG
		TAF_IAS_DECAY_STATS(coeff, rel_stats->data.ul.update_count);
#endif
	}
}

static void BCMFASTPATH
taf_ias_ul_sched_upd(taf_scb_cubby_t *scb_taf, taf_ias_uni_state_t *uni_state,
	taf_ias_sched_data_t* ias_sched, uint32 timestamp, taf_ias_coeff_t* decay, bool first)
{
	uint32 release_units = uni_state->data[TAF_TRAFFIC_LEVEL1].stats.release_units;
	uint32 release_bytes = uni_state->data[TAF_TRAFFIC_LEVEL1].stats.release_bytes;
	taf_ias_sched_rel_stats_t* rel_stats = &ias_sched->rel_stats;

	if (release_units == 0) {
		return;
	}

	taf_ias_ul_decay_stats(rel_stats, decay, timestamp);

	TAF_U32_INC(rel_stats->data.ul.total_bytes, release_bytes);
	TAF_U32_INC(rel_stats->data.ul.total_units, release_units);
	if (first) {
		TAF_U32_INC(rel_stats->data.sched_count[TAF_TYPE_UL], TAF_STATS_QNTM);
		TAF_U32_INC(rel_stats->data.scaled_mu_count[TAF_TYPE_UL],
			TAF_BASE1_GET(ias_sched->ul_mu_cnt) << TAF_STATS_SCALE_SHIFT);
	}
}

static void BCMFASTPATH
taf_ias_ul_sched_adj(taf_scb_cubby_t *scb_taf, int32 byte_adjust,
	taf_ias_sched_data_t* ias_sched, uint32 timestamp, taf_ias_coeff_t* decay)
{
	taf_ias_sched_rel_stats_t* rel_stats = &ias_sched->rel_stats;

	taf_ias_ul_decay_stats(rel_stats, decay, timestamp);

	if (byte_adjust >= 0) {
		TAF_S32_INC(rel_stats->data.ul.adj_bytes, (uint32)byte_adjust);
		TAF_U32_INC(rel_stats->data.ul.total_bytes, (uint32)byte_adjust);
	} else {
		byte_adjust = -byte_adjust;
		TAF_S32_DEC(rel_stats->data.ul.adj_bytes, (uint32)byte_adjust);
		TAF_U32_DEC(rel_stats->data.ul.total_bytes, (uint32)byte_adjust);
	}
}
#endif /* TAF_ENABLE_UL */

static bool BCMFASTPATH taf_ias_rel_first(taf_method_info_t *method, taf_scb_cubby_t *scb_taf,
	int tid, taf_schedule_state_t op_state, taf_list_type_t type, bool tab)
{
	bool first = FALSE;
	taf_ias_sched_rel_stats_t* rel_stats = NULL;
	taf_ias_sched_data_t* ias_sched = TAF_IAS_TID_STATE(scb_taf, tid);

	BCM_REFERENCE(ias_sched);

	if (TAF_OPSTATE_IS_REAL_PKTS(op_state) &&
		(rel_stats = TAF_IAS_TID_STATS(scb_taf, tid)) &&
		(method->taf_info->scheduler_index & 0xFFFF) != rel_stats->index[type]) {

		rel_stats->index[type] = (method->taf_info->scheduler_index) & 0xFFFF;

		if (!tab) {
#if TAF_ENABLE_MU_TX
			TAF_U32_INC(rel_stats->data.scaled_mu_count[type],
				TAF_BASE1_GET(ias_sched->mu_cnt) << TAF_STATS_SCALE_SHIFT);
#endif
			/* record the release time */
			scb_taf->timestamp[type] = TAF_IAS_NOWTIME(method);
			first = TRUE;
		}
		TAF_U32_INC(rel_stats->data.sched_count[TAF_INSTANCE_ID_LOCAL][type],
			TAF_STATS_QNTM);
	}

#if TAF_ENABLE_TAB
	if (TAF_OPSTATE_IS_TAB_COMPLETE(op_state) && tab &&
		(rel_stats = TAF_IAS_TID_STATS(scb_taf, tid)) &&
		(method->taf_info->scheduler_index & 0xFFFF) != rel_stats->index_tab[type]) {

		rel_stats->index_tab[type] = (method->taf_info->scheduler_index) & 0xFFFF;

		/* record the release time */
		scb_taf->timestamp[type] = TAF_IAS_NOWTIME(method);
		first = TRUE;

		TAF_U32_INC(rel_stats->data.sched_tab_count[type], TAF_STATS_QNTM);
	}
#endif /* TAF_ENABLE_TAB */

	return first;
}

static void BCMFASTPATH
taf_ias_score_update(taf_method_info_t *method, taf_scb_cubby_t *scb_taf, int tid,
		taf_schedule_state_t op_state, uint32 real_units, uint32 pend_units,
		taf_list_type_t type, bool tab)
{
	/* These following very few lines of code, encompass the entire difference between
	* EBOS, ATOS and ATOS2. The concept expressed here is critical to the essential behaviour,
	* and nothing much else is different in any way.
	* In every other respect, EBOS, ATOS and ATOS2 are identical. ATOS2 behaviour happens just
	* as a consequence of coming after ATOS.
	*/
	switch (method->type) {
		case TAF_ATOS:
		case TAF_ATOS2:
#if TAF_MORE_ATOS
		case TAF_ATOS3:
		case TAF_ATOS4:
#endif
			break;

		default:
			/* EBOS does not have a score update */
			return;
	}

	if (real_units && (!tab || TAF_OPSTATE_IS_TAB_COMPLETE(op_state))) {
		/* this is scheduled airtime scoring */
		uint32 new_score = taf_ias_units_to_score(method, scb_taf, tid,
			scb_taf->info.tech_type[type][tid], real_units);

		scb_taf->score[type] =
			MIN(TAF_TYPE_SCORE(scb_taf, type) + new_score,
			TAF_SCORE_IAS_MAX);
	}

#if TAF_ENABLE_SQS_PULL || TAF_ENABLE_TAB
	if (pend_units) {
		/* this is scheduled airtime scoring */
		uint32 new_pscore = taf_ias_units_to_score(method, scb_taf, tid,
			scb_taf->info.tech_type[type][tid], pend_units);

		TAF_ASSERT(!TAF_OPSTATE_IS_TAB_COMPLETE(op_state));

		scb_taf->pscore =
			MIN(scb_taf->pscore + new_pscore, TAF_SCORE_IAS_MAX);

		WL_TAFM3(method, MACF" tid %u, score = %u, pscore = %u\n",
			TAF_ETHERC(scb_taf), tid,
			scb_taf->score[TAF_TYPE_DL], scb_taf->pscore);
	}
#endif
}

static void BCMFASTPATH taf_ias_sched_log(taf_scb_cubby_t *scb_taf, int tid,
		taf_ias_uni_state_t *uni_state, taf_ias_sched_data_t* ias_sched,
		taf_list_type_t type)
{
	taf_traffic_level_t level;

	for (level = TAF_TRAFFIC_LEVEL1; level < TAF_NUM_TRAFFIC_LEVELS; level++) {

		if (uni_state->data[level].stats.release_ncount == 0) {
			continue;
		}

		WL_TAFCN(scb_taf, "%s tid %u "
#if TAF_ENABLE_TAB
			"L%u "
#endif
			"rate %7u, rel %3u pkts (%3u npkts) %5u units (%4u us), "
#if TAF_ENABLE_TAB
			"%5u [tab] units (%4u us), "
#endif
			"total "
#if TAF_ENABLE_TAB
			"L1+L2 "
#endif
			"%5u us"
#if TAF_ENABLE_TAB
			", total [tab] %5u us, rel limit %5uus, remote pend %5u us"
#endif
			"%s\n",
			TAF_TYPE(type), tid,
#if TAF_ENABLE_TAB
			level + 1,
#endif
#if TAF_ENABLE_MU_TX
			scb_taf->info.scb_stats.global.rdata.rate
			[scb_taf->info.scb_stats.ias.data.ridx_used[type]].rate,
#else
			scb_taf->info.scb_stats.global.rdata.rate[TAF_RSPEC_SU_DL].rate,
#endif
			uni_state->data[level].stats.release_pcount,
			uni_state->data[level].stats.release_ncount,
			uni_state->data[level].stats.release_units,
			TAF_UNITS_TO_MICROSEC(uni_state->data[level].stats.release_units),
#if TAF_ENABLE_TAB
			uni_state->data[level].release_tab_units,
			TAF_UNITS_TO_MICROSEC(uni_state->data[level].release_tab_units),
#endif
			TAF_UNITS_TO_MICROSEC(UNI_DATA(uni_state, release_units)),
#if TAF_ENABLE_TAB
			TAF_UNITS_TO_MICROSEC(uni_state->total.released_tab_units),
			TAF_UNITS_TO_MICROSEC(ias_sched->release_config[type].units),
			TAF_UNITS_TO_MICROSEC(uni_state->total.pending_tab_units),
#endif
			ias_sched->release_config[type].done ? " DONE":"");

#if TAF_ENABLE_HIGHPRIO
			if (TAF_IAS_IMPORTANT(ias_sched) || TAF_IAS_TXTHRTLE(ias_sched) ||
				TAF_IAS_INFREQUENT(ias_sched)) {
				WL_TAFC(scb_taf, "%s tid %u%s%s%s\n", TAF_TYPE(type), tid,
					TAF_IAS_IMPORTANT(ias_sched) ? ", important" : "",
					TAF_IAS_INFREQUENT(ias_sched) ? ", infrequent" : "",
					TAF_IAS_TXTHRTLE(ias_sched) ? ", txthrottle" : "");
			}
#endif
	}
}

static bool BCMFASTPATH
taf_ias_sched_update(taf_method_info_t *method, taf_schedule_state_t op_state,
	taf_scb_cubby_t *scb_taf, int tid, taf_ias_uni_state_t *uni_state,
	taf_release_context_t *context, taf_list_type_t type)
{
	taf_ias_sched_data_t* ias_sched = TAF_IAS_TID_STATE(scb_taf, tid);
	bool first = FALSE;
	uint32 level1_release_units = uni_state->data[TAF_TRAFFIC_LEVEL1].stats.release_units;
#if TAF_ENABLE_TAB
	uint32 level2_release_units = uni_state->data[TAF_TRAFFIC_LEVEL2].stats.release_units;
#endif
	uint32 pending_release_units =
#if TAF_ENABLE_DELEGATE
		uni_state->remote.released_units[TAF_TRAFFIC_LEVEL1] +
#endif
#if TAF_ENABLE_SQS_PULL
		uni_state->data[TAF_TRAFFIC_LEVEL1].virtual_units +
#endif
		0;

	BCM_REFERENCE(first);
	TAF_ASSERT(!TAF_OPSTATE_IS_TAB_COMPLETE(op_state));

#if TAF_ENABLE_TAB
	if (TAF_TYPE_IS_DL(type) && context->tab && TAF_OPSTATE_IS_VIRTUAL_PKTS(op_state)) {
		WL_TAFM2(method, MACF"%s tid %u, L1 %u units, L2 %u units, pend %u units\n",
			TAF_ETHERC(scb_taf), TAF_TYPE(type), tid,
			level1_release_units, level2_release_units, pending_release_units);

		pending_release_units += level1_release_units + level2_release_units;
		level1_release_units = 0;
		level2_release_units = 0;
	}
#endif
	/* clear the force status */
	scb_taf->info.force &= ~(1 << tid);

	if (!pending_release_units &&
#if TAF_ENABLE_TAB
		!level2_release_units && !ias_sched->release_config[type].curtailed &&
#endif
		!level1_release_units) {

		/* reset before next scheduler cycle */
		expl_memset(&uni_state->data, 0, sizeof(uni_state->data));
		return FALSE;
	}

	TAF_IAS_NOWTIME_SYNC(method, taf_timestamp(method->taf_info));

	if (pending_release_units > 0 || level1_release_units > 0) {
		first = taf_ias_rel_first(method, scb_taf, tid, op_state, type, context->tab);
		taf_ias_score_update(method, scb_taf, tid, op_state,
			level1_release_units, pending_release_units, type, context->tab);
	}

	if (TAF_TYPE_IS_DL(type)) {
#if TAF_ENABLE_SQS_PULL
		if (TAF_OPSTATE_IS_VIRTUAL_PKTS(op_state) && pending_release_units == 0) {
			ias_sched->release_config[TAF_TYPE_DL].done = 1;
		}
#else
		ias_sched->release_config[TAF_TYPE_DL].done = 1;
#endif
	}

	if (TAF_TYPE_IS_DL(type)) {
		if (level1_release_units > 0) {
			taf_ias_tx_sched_upd(scb_taf, &uni_state->data[TAF_TRAFFIC_LEVEL1].stats,
				ias_sched, TAF_IAS_NOWTIME(method), taf_ias_coeff_p(method),
				TAF_INSTANCE_ID_LOCAL);
		}
#if TAF_ENABLE_TAB
		else if (level2_release_units > 0) {
			taf_ias_decay_dl_stats(&ias_sched->rel_stats,
				taf_ias_coeff_p(method),
				TAF_IAS_NOWTIME(method), TAF_IS_MAP_MLO(scb_taf));
		}
#endif
#if TAF_ENABLE_HIGHPRIO
		if (uni_state->data[TAF_TRAFFIC_LEVEL1].hpp.release_ncount > 0) {

			taf_ias_hpp_data(method, scb_taf, tid, FALSE);
		}
#endif
	} else {
#if TAF_ENABLE_UL
		taf_ias_ul_sched_upd(scb_taf, uni_state, ias_sched,
			TAF_IAS_NOWTIME(method), taf_ias_coeff_p(method), first);
#endif
	}

	taf_ias_sched_log(scb_taf, tid, uni_state, ias_sched, type);

	/* reset before next scheduler cycle */
	expl_memset(&uni_state->data, 0, sizeof(uni_state->data));
	return TRUE;
}

static void BCMFASTPATH taf_ias_sched_rate(taf_scb_cubby_t *scb_taf, int tid,
	taf_rspec_index_t rindex, taf_source_type_t s_idx, taf_ias_sched_data_t* ias_sched,
	taf_release_context_t *context)
{
	uint8 agg = TAF_GET_AGG(ias_sched->aggsf[TAF_SOURCE_SITE(s_idx)]);
	taf_rate * rateinfo = &scb_taf->info.scb_stats.global.rdata.rate[rindex];

	context->public.ias.aggsf = agg;

#if TAF_ENABLE_UL
	if (TAF_RIDX_IS_UL(rindex) && (rateinfo->ndbps > 0) && (rateinfo->ndbps_effect != 0) &&
		(rateinfo->ndbps != rateinfo->ndbps_effect)) {

		TAF_ASSERT(TAF_SOURCE_IS_UL(s_idx));

		context->public.ias.eff_phy_kbps = taf_muldiv64(rateinfo->rate,
			rateinfo->ndbps_effect, rateinfo->ndbps);
		WL_TAFM3(scb_taf->method, MACF" tid %u eff_phy_kbps = %u (%u, %u, %u)\n",
			TAF_ETHERC(scb_taf), tid, context->public.ias.eff_phy_kbps,
			rateinfo->ndbps_effect, rateinfo->ndbps, rateinfo->rate);
	} else
#endif
	{
		context->public.ias.eff_phy_kbps = rateinfo->rate;
	}

	taf_ias_get_pktrate(scb_taf, tid, ias_sched, 1, rindex, s_idx, FALSE,
		&context->public.ias.pkt_rate, &context->public.ias.byte_rate,
		&context->public.ias.kbps);
#if TAF_ENABLE_TAB
	if (TAB_ENABLED(scb_taf->method->taf_info) && rindex != TAF_RSPEC_SU_DL) {
		taf_ias_get_pktrate(scb_taf, tid, ias_sched, 1, TAF_RSPEC_SU_DL, s_idx, FALSE,
			&context->public.ias.alternate.pkt_rate,
			&context->public.ias.alternate.byte_rate,
			NULL);
	} else {
		context->public.ias.alternate.pkt_rate =
			context->public.ias.alternate.byte_rate = 0;
	}
#endif
}

static void BCMFASTPATH taf_ias_sched_clear(taf_release_context_t *context)
{
#if TAF_ENABLE_TAB
	if (context->tab) {
		context->public.how = TAF_RELEASE_LIKE_IAS_TAB;
	} else
#endif
	{
		context->public.how = TAF_RELEASE_LIKE_IAS;
	}
#if TAF_ENABLE_SQS_PULL
	context->public.ias.virtual.released_units = 0;
	context->public.ias.virtual.release = 0;
#endif /* TAF_ENABLE_SQS_PULL */
	context->public.ias.actual.released_units = 0;
	context->public.ias.actual.released_bytes = 0;
	context->public.ias.actual.release = 0;
#if TAF_ENABLE_TAB
	context->public.ias.actual.tab_release = 0;
#endif
	context->public.ias.timestamp = context->now_time;
}

static bool BCMFASTPATH
taf_ias_tracking_end(taf_method_info_t *method, taf_scb_cubby_t *scb_taf, taf_list_type_t type,
	taf_ias_sched_data_t* ias_sched, taf_release_complete_t complete)
{
	bool limited = FALSE;

	if (!limited && ias_sched->release_config[type].done) {
		limited = TRUE;
	}

	if (limited && complete > TAF_REL_COMPLETE_NULL) {
		WL_TAFM2(method, MACF"%s %s\n",
			TAF_ETHERC(scb_taf), TAF_TYPE(type), TAF_REL_COMPLETE_TXT(complete));
	}
	return limited;
}

static void BCMFASTPATH
taf_ias_init_tracking(taf_method_info_t *method, taf_scb_cubby_t *scb_taf,
	taf_ias_sched_data_t* ias_sched, taf_schedule_state_t op_state, bool force,
	taf_list_type_t type, taf_release_context_t *context)
{
	wlc_taf_info_t* taf_info = method->taf_info;
#if TAF_ENABLE_SQS_PULL
	const bool init_tracking = TAF_OPSTATE_IS_VIRTUAL_PKTS(op_state);
#else
	const bool init_tracking = TRUE;
#endif

	/* init the scb tracking for release limiting */
	if (init_tracking) {
		if (ias_sched->release_config[type].units == 0) {

			if (force && TAF_TYPE_IS_DL(type)) {
				ias_sched->release_config[type].units =
					TAF_MICROSEC_TO_UNITS(taf_info->force_time);
			} else {
				ias_sched->release_config[type].units =
					TAF_MICROSEC_TO_UNITS(ias_cfg(method).release_limit);
			}
		}
	}

#if TAF_ENABLE_TAB
	if (context->tab) {
		uint32 rel_limit = TAF_TAB_VAL_EXPAND(ias_sched->release_config[type].units);

		if (context->public.ias.tab_release_limit > rel_limit) {
			context->public.ias.tab_release_limit = rel_limit;
		}
	}
#endif
	context->public.ias.released_units_limit = ias_sched->release_config[type].units;
	context->public.ias.pairing_id = ias_sched->release_config[type].pairing_id;
	context->public.ias.mu_pair_count =
#if TAF_ENABLE_UL
		TAF_TYPE_IS_UL(type) ? TAF_BASE1_GET(ias_sched->ul_mu_cnt) :
#endif
		TAF_BASE1_GET(ias_sched->mu_cnt);

	WL_TAFM3(method, MACF"%s tracking init %u\n", TAF_ETHERC(scb_taf), TAF_TYPE(type),
		context->public.ias.released_units_limit);
}

static void BCMFASTPATH
taf_ias_upd_tracking(taf_method_info_t *method, taf_scb_cubby_t *scb_taf, int tid,
	taf_ias_sched_data_t* ias_sched, taf_ias_uni_state_t* uni_state, taf_list_type_t type,
	taf_source_type_t s_idx, bool remain, taf_release_complete_t complete)
{
	if (!TAB_ENABLED(method->taf_info) && ias_sched->release_config[type].units > 0) {
		WL_TAFM2(method, MACF" rel_limit %u, rel units %u\n", TAF_ETHERC(scb_taf),
			ias_sched->release_config[type].units,
			uni_state->data[TAF_TRAFFIC_LEVEL1].stats.release_units);

		if (ias_sched->release_config[type].units >
			uni_state->data[TAF_TRAFFIC_LEVEL1].stats.release_units) {

			ias_sched->release_config[type].units -=
				uni_state->data[TAF_TRAFFIC_LEVEL1].stats.release_units;
		} else {
			/* flag release limit already reached */
			ias_sched->release_config[type].done = 1;
			ias_sched->release_config[type].units = 0;
		}
	}

	if (TAF_TYPE_IS_DL(type) && !ias_sched->release_config[TAF_TYPE_DL].done) {

		switch (complete) {
			case TAF_REL_COMPLETE_NOTHING_AGG:
				if (ias_cfg(method).agg_wait) {
					if (!ias_sched->agg_wait_short_timestamp) {
						wlc_taf_info_t *taf_info = method->taf_info;
						uint32 nowtime = taf_timestamp(taf_info);

						ias_sched->agg_wait_short_timestamp =
							TAF_CONVRT_SHORT_TIMESTAMP(nowtime);

						WL_TAFM2(method, MACF"%s tid %u agg_wait ts %u\n",
							TAF_ETHERC(scb_taf), TAF_TYPE(type), tid,
							ias_sched->agg_wait_short_timestamp);
					}
				}
				/* fall-through */
			case TAF_REL_COMPLETE_EMPTIED:
			case TAF_REL_COMPLETE_FULFILLED:
				if (taf_ias_future_traffic(scb_taf, tid, remain)) {
					WL_TAFM3(method,  MACF"%s tid %u "
						"future traffic (remain %u), %s %s\n",
						TAF_ETHERC(scb_taf), TAF_TYPE(type), tid, remain,
						TAF_SOURCE_NAME(s_idx),
						TAF_REL_COMPLETE_TXT(complete));
					break;
				} else {
					WL_TAFM2(method,  MACF"%s tid %u "
						"no more traffic, %s %s\n",
						TAF_ETHERC(scb_taf), TAF_TYPE(type), tid,
						TAF_SOURCE_NAME(s_idx),
						TAF_REL_COMPLETE_TXT(complete));
				}
				/* fall-through */
			case TAF_REL_COMPLETE_CFP_START:
			case TAF_REL_COMPLETE_ERR:
			case TAF_REL_COMPLETE_CFP_ERR:
			case TAF_REL_COMPLETE_NO_BUF:
			case TAF_REL_COMPLETE_BLOCKED_DATAFIFO:
			case TAF_REL_COMPLETE_BLOCKED_SUSP_FIFOS:
			case TAF_REL_COMPLETE_BLOCKED_ACTIVE_QUEUE:
			case TAF_REL_COMPLETE_BLOCKED_SCB_TXEVAL:
			case TAF_REL_COMPLETE_BLOCKED_TX_PENDING:
			case TAF_REL_COMPLETE_BLOCKED_NO_ROOM:
			case TAF_REL_COMPLETE_BLOCKED_DROPBLOCK:
#ifdef HNDPQP
			case TAF_REL_COMPLETE_PQP_WAIT:
#endif
			case TAF_REL_COMPLETE_FULL:
			case TAF_REL_COMPLETE_BOUNCED:
			case TAF_REL_COMPLETE_RESTRICTED:
			case TAF_REL_COMPLETE_TIME_LIMIT:
			case TAF_REL_COMPLETE_REL_LIMIT:
#if TAF_ENABLE_TAB
			case TAF_REL_COMPLETE_TAB_LIMIT:
#endif
#if TAF_ENABLE_DELEGATE
			case TAF_REL_COMPLETE_BLOCKED_REMOTE:
#endif

			case TAF_REL_COMPLETE_FULFILLED_PS:
			case TAF_REL_COMPLETE_EMPTIED_PS:
			case TAF_REL_COMPLETE_PS:
			case TAF_REL_COMPLETE_PARTIAL:
				WL_TAFM2(method,  MACF"%s tid %u set done, %s %s\n",
					TAF_ETHERC(scb_taf), TAF_TYPE(type), tid,
					TAF_SOURCE_NAME(s_idx), TAF_REL_COMPLETE_TXT(complete));
				ias_sched->release_config[TAF_TYPE_DL].done = 1;
				break;
#ifdef WLSQS
			case TAF_REL_COMPLETE_WAITING_V2R:
#endif
			case TAF_REL_COMPLETE_NOTHING:
				break;

#if TAF_ENABLE_TAB
			case TAF_REL_COMPLETE_AGG_TAB:
				/* fall-through */

			case TAF_REL_COMPLETE_L2_PENDING:
				taf_retrig_start(method->taf_info, TAF_IAS_L2_RETRIG_POLL, NULL);
				break;

			case TAF_REL_COMPLETE_L2_UNAVAIL:
				/*
				 * this would ideally fall-through to default to avoid code
				 * duplication, but compiler is being obstinate a fall through
				 * comment cannot be inside pre-processor conditional compile
				 * flags, so putting a fall-through outside of conditional compile
				 * would to make compiler happy would actually result in faulty
				 * code design
				 */
				WL_TAFERR_DUMP(TAF_WLCM(method),
					MACF"%s tid %u invalid status %s %d\n",
					TAF_ETHERC(scb_taf), TAF_TYPE(type), tid,
					TAF_REL_COMPLETE_TXT(complete), complete);
				break;
#endif /* TAF_ENABLE_TAB */
			default:
				WL_TAFERR_DUMP(TAF_WLCM(method),
					MACF"%s tid %u invalid status %s %d\n",
					TAF_ETHERC(scb_taf), TAF_TYPE(type), tid,
					TAF_REL_COMPLETE_TXT(complete), complete);
#ifdef CMWIFI
#ifndef DONGLEBUILD
				/**
				 * As CMWIFI does not support tinycore, and the TAF_ASSERT
				 * in question can only be reproduced for NIC, we are adding
				 * manual dumps for the investigation of BCAWLAN-276776
				 *
				 * TODO: This piece of code should be removed
				 *       once the debug effort is completed.
				 */
				dump_stack();
				WL_ERROR(("local-vars: method: %p, taf_scb_cubby: %p, "
					"tid: %u, ias_sched: %p, uni_state: %p type: %d, "
					"s_idx: %d, remain: %d, complete: %d\n",
					method, scb_taf, tid, ias_sched, uni_state, type,
					s_idx, remain, complete));
				print_hex_dump(KERN_INFO, "taf_info:",  DUMP_PREFIX_OFFSET, 32, 4,
					method->taf_info, sizeof(wlc_taf_info_t), true);
				print_hex_dump(KERN_INFO, "method:",    DUMP_PREFIX_OFFSET, 32, 4,
					method, sizeof(taf_method_info_t), true);
				print_hex_dump(KERN_INFO, "scb_cubby:", DUMP_PREFIX_OFFSET, 32, 4,
					scb_taf, sizeof(taf_scb_cubby_t), true);
				print_hex_dump(KERN_INFO, "ias_sched:", DUMP_PREFIX_OFFSET, 32, 4,
					ias_sched, sizeof(taf_ias_sched_data_t), true);
				print_hex_dump(KERN_INFO, "uni_state:", DUMP_PREFIX_OFFSET, 32, 4,
					uni_state, sizeof(taf_ias_uni_state_t), true);
#endif /* !DONGLEBUILD */
#endif /* CMWIFI */
				TAF_ASSERT(0);
				break;
		}
	}
}

#if TAF_ENABLE_SQS_PULL
static uint32 BCMFASTPATH taf_ias_real_packet_count(taf_scb_cubby_t *scb_taf, int tid,
	taf_list_type_t type)
{
	taf_source_type_t s_idx;
	uint32 count = 0;

	for (s_idx = TAF_FIRST_REAL_SOURCE; s_idx < TAF_NUM_REAL_SOURCES; s_idx++) {
		TAF_ASSERT(TAF_SOURCE_IS_REAL(s_idx));

		if (TAF_IS_WDS_STA(scb_taf)) {
			continue;
		}

		if (!taf_src_type_match(s_idx, type) || !TAF_SOURCE_IS_LOCAL(s_idx)) {
			continue;
		}
		count += scb_taf->info.traffic.count[s_idx][tid];
	}
	return count;
}
#endif /* TAF_ENABLE_SQS_PULL */

static bool BCMFASTPATH
taf_ias_sched_send(taf_method_info_t *method, taf_scb_cubby_t *scb_taf, int tid,
	taf_ias_uni_state_t *uni_state, taf_ias_sched_data_t* ias_sched,
	taf_release_context_t *context, taf_schedule_state_t op_state, taf_list_type_t type,
	bool agg_hold)
{
	wlc_taf_info_t* taf_info = method->taf_info;
	taf_ias_group_info_t* ias_info = TAF_IAS_METHOD_GROUP_INFO(method);
	const bool force = (scb_taf->info.force & (1 << tid)) ? (taf_info->force_time > 0) : FALSE;
	taf_source_type_t start_source, end_source, s_idx;
	taf_rspec_index_t rindex;
	taf_ias_sched_rel_stats_t* rel_stats = &ias_sched->rel_stats;
	bool traffic_remain = TRUE;

	BCM_REFERENCE(ias_info);

	if (taf_ias_tracking_end(method, scb_taf, type, ias_sched, TAF_REL_COMPLETE_NULL)) {
		/* have to return TRUE here (as if emptied) so IAS continues with next station */
		return TRUE;
	}
	taf_ias_sched_clear(context);

	rindex = taf_ias_get_rindex(scb_taf, type, scb_taf->info.tech_type[type][tid]);

	context->public.type = taf_tech_to_mutype(scb_taf->info.tech_type[type][tid]);
#if TAF_ENABLE_HIGHPRIO
	context->public.ias.important = TAF_IAS_IMPORTANT(ias_sched);
	context->public.ias.txthrottle = TAF_IAS_TXTHRTLE(ias_sched);
	context->public.ias.hpp_only = TAF_HPPONLY(uni_state);
#endif
	if (TAF_IAS_INFREQUENT(ias_sched) && !context->public.ias.important) {
		context->public.ias.important  = 1;
		WL_TAFC(scb_taf, "tid %u set important override due to small flow\n", tid);
	}

#if TAF_ENABLE_NSS_ROTN
	/* NSS flag */
	context->public.ias.nss_flag = TAF_IAS_NSS_FLAG(ias_sched);
#else
	context->public.ias.nss_flag = FALSE;
#endif
	uni_state->release_type_present |= (1 << scb_taf->info.tech_type[type][tid]);
	uni_state->bw_type_present |= (1 << taf_bw_idx(scb_taf, (taf_rate_unit_t)type));

	scb_taf->info.scb_stats.ias.data.ridx_used[type] = rindex;

	if (TAF_TYPE_IS_DL(type)) {
		context->public.ias.estimated_pkt_size_mean =
			rel_stats->data.pkt_size_mean[TAF_STAT_DL];
	} else {
#if TAF_ENABLE_UL
		context->public.ias.estimated_pkt_size_mean =
			taf_ul_pktsize(rel_stats->data.pkt_size_mean[TAF_STAT_RX],
			rel_stats->data.rx.pkt_size_max);
#endif
	}

	if (context->public.ias.estimated_pkt_size_mean == 0) {
		context->public.ias.estimated_pkt_size_mean = TAF_TYPE_IS_DL(type) ?
			TAF_PKT_SIZE_DEFAULT_DL : TAF_PKT_SIZE_INIT_UL(rel_stats);
	}

	if (!agg_hold) {
		taf_ias_init_tracking(method, scb_taf, ias_sched, op_state, force, type, context);
	}

#if TAF_ENABLE_UL
	if (TAF_TYPE_IS_UL(type)) {
		start_source = TAF_SOURCE_UL;
		end_source = TAF_SOURCE_UL;
	} else
#endif
#if TAF_ENABLE_SQS_PULL
	if (TAF_OPSTATE_IS_VIRTUAL_PKTS(op_state)) {
		start_source = TAF_FIRST_REAL_SOURCE;
		end_source = TAF_NUM_SCHED_SOURCES - 1;
	} else
#endif
	{
		start_source = TAF_FIRST_REAL_SOURCE;
		end_source = TAF_NUM_REAL_SOURCES - 1;
	}

	for (s_idx = start_source; s_idx <= end_source; s_idx++) {
		taf_release_complete_t complete;
		uint32 pending;
		bool emptied = FALSE;
#if TAF_ENABLE_SQS_PULL
		uint32 v_prior_released = 0;
		uint32 real_prior_released = 0;
#endif

		BCM_REFERENCE(pending);

		if (!taf_src_type_match(s_idx, type)) {
			continue;
		}
		if (!(scb_taf->info.source_use_mask & (1 << s_idx))) {
			continue;
		}
		if (scb_taf->info.linkstate[s_idx][tid] != TAF_LINKSTATE_ACTIVE) {
			continue;
		}

#if TAF_ENABLE_DELEGATE
		if (TAF_MLO_SKIP(scb_taf, taf_mlo_linkid_bmp(TAF_WLCT(taf_info)), s_idx)) {
			WL_TAFM2(method, MACF" assoc bmp %x, linkmap not enabled\n",
				TAF_ETHERC(scb_taf), TAF_MLO_ASSOC_BMP(scb_taf));
			continue;
		}
#endif
#if TAF_ENABLE_TAB
		if (TAF_SOURCE_IS_LEVEL2(s_idx)) {
			if (TAB_ENABLED(taf_info)) {
				if (!TAF_OPSTATE_IS_VIRTUAL_PKTS(op_state)) {
					WL_TAFM3(method, MACF" tid %u, level 2 "
						"not allowed in %s\n", TAF_ETHERC(scb_taf), tid,
						taf_opstate_name(op_state));
					continue;
				}
				if (!TAF_L2_ALLOW(scb_taf, tid)) {
					WL_TAFM2(method, MACF" tid %u, level 2 not "
						"allowed (0x%x/0x%x/0x%d)\n",
						TAF_ETHERC(scb_taf), tid,
						scb_taf->info.level2_allowed,
						scb_taf->info.level2_inflight,
						scb_taf->info.level2_pending);
					continue;
				}
				WL_TAFM2(method, MACF" tid %u, level 2 is allowed\n",
					TAF_ETHERC(scb_taf), tid);
			} else {
				continue;
			}
		}
#endif /* TAF_ENABLE_TAB */
		if ((pending = scb_taf->info.traffic.count[s_idx][tid]) == 0) {
			WL_TAFM2(method, MACF"%s tid %u %s pending 0\n",
				TAF_ETHERC(scb_taf), TAF_TYPE(type), tid, TAF_SOURCE_NAME(s_idx));
			continue;
		}

#if TAF_ENABLE_SQS_PULL
		if (TAF_SOURCE_IS_DL(s_idx) && TAF_OPSTATE_IS_VIRTUAL_PKTS(op_state)) {

			const bool is_mu = TAF_TECH_IDX_IS_DLMU(scb_taf->info.tech_type[type][tid]);

			/* multi-stage if to make it less complex to handle real packets
			 * already available during virtual phase
			 */
			if (TAF_SOURCE_IS_SQS(s_idx) && uni_state->vpull_is_blocked) {
				/* skip pull requests */
				/* For IAS purpose, consider this is emptied */
				scb_taf->info.traffic.map[s_idx] &= ~(1 << tid);
				continue;

			} else if (TAF_SOURCE_IS_SQS(s_idx)) {
				v_prior_released = context->virtual_release;
				/* do release if sqs has enough vpkt to meet aggsf expectation */
#if TAF_ENABLE_TAB
				uint32 sqs_qlen = scb_taf->info.traffic.count
						[TAF_SOURCE_HOST_SQS][tid];

				WL_TAFM3(method, MACF"%s tid %u sqs_qlen %u agg_sf %u "
						"tab_inflight %u, opt_aggs %u\n",
						TAF_ETHERC(scb_taf), TAF_TYPE(type), tid,
						sqs_qlen, context->public.ias.aggsf,
						SCB_TABS_INFLT_VAL(scb_taf->scb, tid),
						context->public.ias.opt_aggs);

				if (!scb_taf->info.inoperative &&
					SCB_TABS_INFLT_VAL(scb_taf->scb, tid) &&
						(sqs_qlen > 0) && (sqs_qlen <
						context->public.ias.aggsf)) {
					WL_TAFM1(method, MACF"%s tid %u skip sqs\n",
							TAF_ETHERC(scb_taf), TAF_TYPE(type), tid);
					scb_taf->info.traffic.count[TAF_SOURCE_HOST_SQS][tid] = 0;
					scb_taf->info.traffic.map[TAF_SOURCE_HOST_SQS] &=
							~(1 << tid);
					continue;
				}
#endif /* TAF_ENABLE_TAB */
			} else if (agg_hold) {
				/* For IAS purpose, consider this is emptied */
				scb_taf->info.traffic.map[s_idx] &= ~(1 << tid);
				continue;
			} else if (TAF_SOURCE_IS_NAR(s_idx) || TAF_SOURCE_IS_PSQ(s_idx)) {
				/* do release */
			} else if (scb_taf->info.inoperative || force ||
				(scb_taf->info.traffic.count[TAF_SOURCE_HOST_SQS][tid] == 0) ||
				((pending >= ias_cfg(method).pre_rel_limit[s_idx]) && !is_mu)) {
				/* do release */
			} else if (TAF_SCB_PKTS_IN_FLT(scb_taf, tid) == 0 && !is_mu) {
				/* do release */
#if TAF_ENABLE_TAB
#ifdef WLCFP
			}  else if (TAB_ENABLED(taf_info) &&
				TAF_SOURCE_IS_REAL(s_idx) && TAF_SOURCE_IS_LEVEL1(s_idx) &&
				TAF_CFP_MUST_SEED(scb_taf, tid)) {
				/* do release */
#endif /* WLCFP */
			} else if (TAB_ENABLED(taf_info) &&
				TAF_SOURCE_IS_REAL(s_idx) && TAF_SOURCE_IS_LEVEL2(s_idx) &&
				TAF_L2_ALLOW(scb_taf, tid)) {
				/* do release */
#endif /* TAF_ENABLE_TAB */
			} else {
				WL_TAFM2(method, "skip real vphase rel to "MACF" tid %u %s "
					"only %u pending (thresh %u), v_avail %u, ps %u, mu %u, "
					"vpull block %u\n",
					TAF_ETHERC(scb_taf), tid, TAF_SOURCE_NAME(s_idx),
					pending, MIN(ias_cfg(method).pre_rel_limit[s_idx],
					scb_taf->info.max_pdu),
					scb_taf->info.traffic.count[TAF_SOURCE_HOST_SQS][tid],
					scb_taf->info.inoperative, is_mu,
					uni_state->vpull_is_blocked);

				/* For IAS purpose, consider this is emptied */
				scb_taf->info.traffic.map[s_idx] &= ~(1 << tid);
				continue;
			}

			if (TAF_SOURCE_IS_REAL(s_idx) && TAF_SOURCE_IS_LEVEL1(s_idx)) {
				if (real_prior_released == 0) {
					real_prior_released = context->actual_release;
				}
				WL_TAFM2(method, "try real vphase rel to "MACF"%s tid %u %s "
					"%u pending, v_avail %u, ps %u "
					"force %u tx-in-transit %u, mu %u\n",
					TAF_ETHERC(scb_taf), TAF_TYPE(type), tid,
					TAF_SOURCE_NAME(s_idx), pending,
					scb_taf->info.traffic.count[TAF_SOURCE_HOST_SQS][tid],
					scb_taf->info.inoperative, force,
					TAF_SCB_PKTS_IN_FLT(scb_taf, tid), is_mu);
			}
		}
#endif /* TAF_ENABLE_SQS_PULL */

		taf_ias_sched_rate(scb_taf, tid, rindex, s_idx, ias_sched, context);

		complete = taf_ias_send_source(method, scb_taf, tid, s_idx, uni_state, ias_sched,
			context, type);

		WL_TAFM3(method,  MACF"%s tid %u %s = %s\n",
			TAF_ETHERC(scb_taf), TAF_TYPE(type), tid,
			TAF_SOURCE_NAME(s_idx),
			TAF_REL_COMPLETE_TXT(complete));

#if TAF_ENABLE_SQS_PULL
		/* handle the case that no virtual packets can be pulled and we skipped existing
		 * real packets available; if so, go back to release the real packets
		 */
		if (TAF_SOURCE_IS_SQS(s_idx) &&
			(scb_taf->info.traffic.count[TAF_SOURCE_HOST_SQS][tid] > 0) &&
			(context->virtual_release - v_prior_released == 0) &&
			(context->actual_release - real_prior_released == 0) &&
			(pending = taf_ias_real_packet_count(scb_taf, tid, TAF_TYPE_DL)) != 0 &&
			!scb_taf->info.inoperative && !agg_hold &&
			(TAF_SCB_PKTS_IN_FLT(scb_taf, tid) == 0)) {

				/* no virtual traffic released & no real traffic was pre-released */
				WL_TAFM1(method, MACF"%s tid %u pre-release not completed and "
					"without virtual rel (virtual avail %u, real avail %u); "
					"try real packets once again....\n",
					TAF_ETHERC(scb_taf), TAF_TYPE(type), tid,
					scb_taf->info.traffic.count[TAF_SOURCE_HOST_SQS][tid],
					pending);

				scb_taf->info.traffic.count[TAF_SOURCE_HOST_SQS][tid] = 0;
				scb_taf->info.traffic.map[TAF_SOURCE_HOST_SQS] &= ~(1 << tid);
				/* go around again... NB: loop counter s_idx will be ++ */
				s_idx = start_source - 1;
				continue;
		}

		if (TAF_SOURCE_IS_REAL(s_idx) && TAF_SOURCE_IS_LEVEL1(s_idx) &&
			taf_ias_fifo_is_full(scb_taf, tid, TAF_IAS_GROUP_INFO(taf_info), type)) {
#ifdef TAF_DBG
				ias_info->debug.completion[complete]--;
#endif
				complete = TAF_REL_COMPLETE_NO_BUF;
				WL_TAFF(TAF_WLCM(method), "setting no buf (%d)\n", __LINE__);
#ifdef TAF_DBG
				ias_info->debug.completion[complete]++;
#endif
		}
#endif /* TAF_ENABLE_SQS_PULL */

		if (context->public.ias.was_emptied) {
			emptied = TRUE;
		}
		switch (complete) {
			case TAF_REL_COMPLETE_RESTRICTED:
			case TAF_REL_COMPLETE_CFP_ERR:
			case TAF_REL_COMPLETE_FULL:
			case TAF_REL_COMPLETE_BLOCKED_DATAFIFO:
			case TAF_REL_COMPLETE_BLOCKED_SUSP_FIFOS:
			case TAF_REL_COMPLETE_BLOCKED_ACTIVE_QUEUE:
			case TAF_REL_COMPLETE_BLOCKED_SCB_TXEVAL:
			case TAF_REL_COMPLETE_BLOCKED_TX_PENDING:
			case TAF_REL_COMPLETE_BLOCKED_NO_ROOM:
			case TAF_REL_COMPLETE_BLOCKED_DROPBLOCK:
			case TAF_REL_COMPLETE_NO_BUF:
			case TAF_REL_COMPLETE_ERR:
			case TAF_REL_COMPLETE_PS:
				context->status = TAF_CYCLE_FAILURE;
				break;
#if TAF_ENABLE_TAB
			case TAF_REL_COMPLETE_TAB_LIMIT:
#endif
			case TAF_REL_COMPLETE_REL_LIMIT:
				emptied = TRUE;
				break;
			default:
				break;
		}

		if (emptied) {
			scb_taf->info.traffic.map[s_idx] &= ~(1 << tid);
			scb_taf->info.traffic.count[s_idx][tid] = 0;
#if TAF_ENABLE_HIGHPRIO
#if TAF_ENABLE_SQS_PULL
			if (TAF_SOURCE_IS_VIRTUAL(s_idx) && scb_taf->info.hpp_available) {
				scb_taf->info.hpp_available &= ~(1 << tid);
			}
#else
			scb_taf->info.hpp_available &= ~(1 << tid);
#endif /* TAF_ENABLE_SQS_PULL */
#endif /* TAF_ENABLE_HIGHPRIO */
#if TAF_ENABLE_DELEGATE
			if (TAF_SOURCE_IS_PSQ(s_idx)) {
				scb_taf->info.mlo_inactive_map &= ~(1 << tid);
			}
#endif
		}

		traffic_remain = taf_ias_traffic_remain(scb_taf, tid, s_idx, type);

		if (TAF_SOURCE_IS_REAL(s_idx)) {
			taf_ias_upd_tracking(method, scb_taf, tid, ias_sched, uni_state, type,
				s_idx, traffic_remain, complete);
		}

		if (TAF_SOURCE_IS_REAL(s_idx) &&
			taf_ias_tracking_end(method, scb_taf, type, ias_sched, complete)) {
				/* release tracking completed */
			WL_TAFM2(method, MACF"%s tid %u tracking end %s\n",
				TAF_ETHERC(scb_taf), TAF_TYPE(type), tid,
				TAF_REL_COMPLETE_TXT(complete));
			return TRUE;
		}
		if (!traffic_remain) {
			WL_TAFM3(method, MACF"%s tid %u no traffic_remain\n",
				TAF_ETHERC(scb_taf), TAF_TYPE(type), tid);
#if TAF_ENABLE_HIGHPRIO
			if (TAB_ENABLED(scb_taf->method->taf_info)) {
#if TAF_ENABLE_SQS_PULL
				if (TAF_SOURCE_IS_REAL(s_idx) && scb_taf->info.hpp_available &&
					!scb_taf->info.traffic.count[TAF_SOURCE_HOST_SQS][tid]) {
					scb_taf->info.hpp_available &= ~(1 << tid);
				}
#else
				scb_taf->info.hpp_available &= ~(1 << tid);
#endif /* TAF_ENABLE_SQS_PULL */
			}
#endif /* TAF_ENABLE_HIGHPRIO */
			return TRUE;
		}
	}

	/* return whether SCB, TID was emptied (TRUE) across all sources (or not) */
	return (traffic_remain == FALSE);
}

static uint32 BCMFASTPATH
taf_ias_psq_pend(taf_scb_cubby_t *scb_taf, int tid)
{
	uint32 count = wlc_apps_scb_txpktcnt(TAF_WLCC(scb_taf), SCB_FLOWID(scb_taf->scb), tid);

	return count;
}

static taf_ias_sched_data_t* BCMFASTPATH
taf_ias_sched_valid(taf_scb_cubby_t *scb_taf, taf_list_type_t type, int tid)
{
	taf_ias_sched_data_t* ias_sched = NULL;
#if TAF_ENABLE_TAB
	taf_ias_uni_state_t *uni_state = taf_get_uni_state(scb_taf->method->taf_info);
	const bool tab_enabled = TAB_ENABLED(scb_taf->method->taf_info);
#endif
#if TAF_ENABLE_DELEGATE
	if (tab_enabled && TAF_MLO_SKIP(scb_taf, taf_mlo_linkid_bmp(TAF_WLCM(scb_taf->method)),
			TAF_SOURCE_UNDEFINED)) {
		WL_TAFM2(scb_taf->method, MACF" assoc bmp %x // linkmap not enabled\n",
			TAF_ETHERC(scb_taf), TAF_MLO_ASSOC_BMP(scb_taf));
		goto valid_end;
	}
#endif
	if (TAF_IS_SUSPENDED(scb_taf, tid, type)) {
		WL_TAFM2(scb_taf->method, MACF"%s tid %u, suspended\n",
			TAF_ETHERC(scb_taf), TAF_TYPE(type), tid);
		goto valid_end;
	}

	if (SCB_MARKED_DEL(scb_taf->scb) || SCB_DEL_IN_PROGRESS(scb_taf->scb) ||
		SCB_MARKED_DEL_IMMED(scb_taf->scb) || SCB_CLEANUP_IN_PROGRESS(scb_taf->scb)) {
		WL_TAFM4(scb_taf->method, MACF"%s tid %u, deletion\n",
			TAF_ETHERC(scb_taf), TAF_TYPE(type), tid);
		goto valid_end;
	}

	if (scb_taf->scb->dropblock_dur > 0) {
		WL_TAFM2(scb_taf->method, MACF"%s tid %u, dropblock_dur %u\n",
			TAF_ETHERC(scb_taf), TAF_TYPE(type), tid, scb_taf->scb->dropblock_dur);
		goto valid_end;
	}

	if (!TAF_TRAFFIC_AVAIL(scb_taf, tid, type)) {
		WL_TAFM3(scb_taf->method, MACF"%s tid %u, no traffic\n",
			TAF_ETHERC(scb_taf), TAF_TYPE(type), tid);
#if TAF_ENABLE_TAB
		WL_TAFM3(scb_taf->method, MACF"%s tid %u, L2 allow 0x%x, inflight 0x%x, "
			"pending 0x%x\n",
			TAF_ETHERC(scb_taf), TAF_TYPE(type), tid,
			scb_taf->info.level2_allowed,
			scb_taf->info.level2_inflight,
			scb_taf->info.level2_pending);
#endif
		goto valid_end;
	}

#if TAF_ENABLE_TAB
	TAF_ASSERT(type < TAF_NUM_TAB_TYPES || !tab_enabled);

	if (tab_enabled &&
		uni_state->trigger != TAF_TRIGGER_IMMEDIATE &&
		SCB_TABS_INFLT_VAL(scb_taf->scb, tid) >= TAF_MAX_TAB_INFLIGHT) {

		WL_TAFM2(scb_taf->method, MACF"%s tid %u, too many tabs in flight %u\n",
			TAF_ETHERC(scb_taf), TAF_TYPE(type), tid,
			SCB_TABS_INFLT_VAL(scb_taf->scb, tid));
		goto valid_end;
	}
#endif

	if (!(ias_sched = TAF_IAS_TID_STATE(scb_taf, tid))) {
		WL_TAFM4(scb_taf->method, MACF"%s tid %u, no context\n",
			TAF_ETHERC(scb_taf), TAF_TYPE(type), tid);
	}

	if (TAF_SCB_PS_ON(scb_taf)) {
		uint32 count = 0;

#if TAF_ENABLE_TAB
		if (TAF_TYPE_IS_DL(type) && tab_enabled) {
			count = TAF_SCB_PKTS_IN_FLT(scb_taf, tid);
		}
#endif
		if (TAF_TYPE_IS_DL(type) && (count += taf_ias_psq_pend(scb_taf, tid)) > 0) {
			wlc_info_t *wlc = TAF_WLCC(scb_taf);
			struct scb* scb = scb_taf->scb;

			/* Check packet AC is delivery-enabled or legacy. */
			if (AC_BITMAP_TST(scb->apsd.ac_delv, prio2ac[tid])) {
				/* If APSD Unscheduled Service Period in progress,
				 * max packets in psq should be apsd_cnt to
				 * satisfy the apsd trigger process.
				 */
				if (wlc_apps_psq_delv_count(wlc, scb) >=
					wlc_apps_scb_apsd_cnt(wlc, scb_taf->scb)) {
					ias_sched = NULL;
				}
			} else {
				if (wlc_apps_psq_ndelv_count(wlc, scb)) {
					ias_sched = NULL;
				}
			}

			if (!ias_sched) {
				WL_TAFM2(scb_taf->method, MACF"%s tid %u, power save %u pending\n",
					TAF_ETHERC(scb_taf), TAF_TYPE(type), tid, count);
			}
#if TAF_ENABLE_TAB
			else {
				if (ias_sched->tab_config[TAF_TYPE_DL].puq_ps_clear) {
					WL_TAFM2(scb_taf->method,
						"skipping "MACF"%s tid %u due to PUQ PS clear\n",
						TAF_ETHERC(scb_taf), TAF_TYPE(type), tid);
					ias_sched = NULL;
				} else {
					TAF_ASSERT(ias_sched->tab_config[TAF_TYPE_DL].units == 0);
				}
			}
#endif
		} else {
			WL_TAFM4(scb_taf->method, MACF"%s tid %u, power save\n",
				TAF_ETHERC(scb_taf), TAF_TYPE(type), tid);
		}
	}

valid_end:
	if (!ias_sched || scb_taf->info.inoperative) {
		/* cannot force so clear the force status */
		scb_taf->info.force &= ~(1 << tid);
	}

	return ias_sched;
}

static bool BCMFASTPATH
taf_ias_sched_scb(taf_method_info_t *method, taf_ias_uni_state_t *uni_state,
	int tid, taf_release_context_t *context)
{
	uint32 highunits = TAF_MICROSEC_TO_UNITS(uni_state->high[IAS_INDEXM(method)]);
	uint32 lowunits = TAF_MICROSEC_TO_UNITS(uni_state->low[IAS_INDEXM(method)]);
	taf_list_t *list;
	taf_ias_group_info_t* ias_info = TAF_IAS_METHOD_GROUP_INFO(method);
#if TAF_ENABLE_SQS_PULL && TAF_ENABLE_AGGH
	const bool agg_hold = taf_ias_agghold_is_active(ias_info);
#else
	const bool agg_hold = FALSE;
#endif
	bool tab_enabled = TAB_ENABLED(method->taf_info);
#if TAF_ENABLE_MLO_V1
	bool consider_mlo = !tab_enabled &&
		(TAF_TYPE_IS_DL(method->list->type) &&
		(TAF_IS_MLO_V1_MAP(method->taf_info)) &&
		(method->taf_info->num_active_mlo_links > 1));
	bool map_tid_link_active =
		IS_MLO_LINK_TID_ACTIVE(method->taf_info, MLO_MAP_LINKID, tid);
#endif /* TAF_ENABLE_MLO_V1 */

#if defined(TAF_DBG) && TAF_ENABLE_MU_TX
	taf_tech_type_t tech = TAF_TECH_DL_FIRST_MU;

	for (; !uni_state->free_release && tech < TAF_NUM_MU_TECH_TYPES; tech++) {
		taf_station_count_t active = uni_state->active_mu_count[tech][tid];

		if (active) {
			WL_TAFM2(method, "%s tid %u: %u active stations\n",
				TAF_TECH_NAME(tech), tid, active);
		}
	}
#endif

	BCM_REFERENCE(ias_info);
	BCM_REFERENCE(tab_enabled);

	for (list = method->list; list; list = list->next) {
		taf_scb_cubby_t *scb_taf = list->scb_taf;
		taf_ias_sched_data_t* ias_sched;
		taf_list_type_t type = list->type;
		bool emptied = TRUE;
		bool unassigned = TRUE;

		TAF_ASSERT(scb_taf->method == method);

		if (taf_ias_scb_data_block(scb_taf)) {
			continue;
		}

#if TAF_ENABLE_DELEGATE
		if (TAF_MLO_SKIP(scb_taf, taf_mlo_linkid_bmp(TAF_WLCM(method)),
				TAF_SOURCE_UNDEFINED)) {
			continue;
		}
#endif
		TAF_ASSERT((list->used & (1 << tid)) == 0);

		if (!(ias_sched = taf_ias_sched_valid(scb_taf, type, tid))) {
			continue;
		}
#if TAF_ENABLE_TAB
		if (tab_enabled && ias_sched->puq_clearing) {
			WL_TAFM2(method, MACF" tid %u, puq_clearing\n", TAF_ETHERC(scb_taf), tid);
			continue;
		}

		if (tab_enabled && ias_sched->lock_out_short_timestamp) {
			uint32 lock_out_elapsed =
				TAF_SHORT_NOWTIME_ELAPSED(ias_sched->lock_out_short_timestamp,
				taf_timestamp(method->taf_info));

			/* NB short time stamp are 1000us resolution */
			if (lock_out_elapsed < 2000) { /* 2 millisecond block */
				WL_TAFM2(method, MACF" tid %u, lock_out\n",
				TAF_ETHERC(scb_taf), tid);
				continue;
			}
		}
		ias_sched->lock_out_short_timestamp = 0;
#endif /* TAF_ENABLE_TAB */
#if TAF_ENABLE_MU_TX
		if (scb_taf->info.tech_type[type][tid] == TAF_TECH_DONT_ASSIGN) {
			WL_TAFM1(method,
				"skipping "MACF"%s tid %u due to MU optimisation\n",
				TAF_ETHERC(scb_taf), TAF_TYPE(type), tid);
			continue;
		}
#endif

#if TAF_ENABLE_HIGHPRIO
		if (TAF_HPPONLY(uni_state)) {
			bool do_hpp = TAF_IAS_IMPORTANT(ias_sched) &&
				((scb_taf->info.hpp_available & (1 << tid)) != 0);

			WL_TAFM1(method,
				"s%sing "MACF"%s tid %u due to HPP optimisation (0x%x)\n",
				do_hpp ? "elect" : "kipp",
				TAF_ETHERC(scb_taf), TAF_TYPE(type), tid,
				scb_taf->info.hpp_available);
			if (!do_hpp) {
				continue;
			}
		}
#endif

#if TAF_ENABLE_MLO_V1
		if (!tab_enabled) {
			consider_mlo = (consider_mlo && (uni_state->mlo_window_bmp != 0));
		}
#endif

		/* Traffic release allowed check with PUQ Mgr not needed in case of AAP
		 * as PUQ management happens on MAP for MLO SCB
		 */
		if (TAF_TYPE_IS_DL(type) &&
#if TAF_ENABLE_DELEGATE
			TAF_FLOW_LOCAL(scb_taf) &&
#endif /* TAF_ENABLE_DELEGATE */
			!wlc_puqmgr_is_traffic_release_allowed(TAF_WLCM(method),
				scb_taf->scb, tid, PUQMGR_LOCAL_LINKID, FALSE)) {
			WL_TAFM1(method,
				"can't schedule "MACF"%s tid %u due to PUQs; exit cycle\n",
				TAF_ETHERC(scb_taf), TAF_TYPE(TAF_TYPE_DL), tid);
				return TRUE;
		}

#if TAF_ENABLE_MU_TX
		unassigned = (scb_taf->info.tech_type[type][tid] == TAF_TECH_UNASSIGNED);
#endif
		if ((TAF_IAS_TOTAL_RELUNITS(uni_state) > (lowunits + TAF_IAS_EXTEND(uni_state))) &&
			TAF_OPT(method, EXIT_EARLY) && (method->type == TAF_ATOS) && !agg_hold &&
			unassigned && (lowunits > 0) &&
			((WME_PRIO2AC(tid) == AC_BE) || (WME_PRIO2AC(tid) == AC_BK))) {

			uint32 traffic_next = TAF_TRAFFIC_EST(scb_taf, tid, type);
			uint32 limit = taf_ias_window_remain(method, uni_state, type);

			if ((traffic_next > limit) &&
#if TAF_ENABLE_MLO_V1
				(!consider_mlo) &&
#endif
				(!TAF_TYPE_IS_DL(type) ||
				!taf_ias_nar_traffic(scb_taf, tid, TAF_SOURCE_UNDEFINED))) {

					WL_TAFM1(method, MACF"%s tid %u has %u traffic, space "
						"remaining %u, exit cycle now\n",
						TAF_ETHERC(scb_taf),
						TAF_TYPE(type), tid, traffic_next, limit);
				return TRUE;
			}
		}

#if TAF_ENABLE_MU_TX
		if (!agg_hold &&
#if TAF_ENABLE_HIGHPRIO
			!TAF_IAS_IMPORTANT(ias_sched) && !TAF_IAS_INFREQUENT(ias_sched) &&
#endif
#if TAF_ENABLE_DELEGATE
			!scb_taf->info.mlo_inactive_map &&
#endif
#if TAF_ENABLE_MLO_V1
			(tab_enabled || !TAF_IS_MLO(scb_taf) || map_tid_link_active) &&
#endif
			!uni_state->free_release) {

			taf_ias_analyse_mu(method, list, uni_state, tid);

			if (scb_taf->info.tech_type[type][tid] == TAF_TECH_DONT_ASSIGN) {
				WL_TAFM1(method,
					"skipping "MACF"%s tid %u due to MU optimisation\n",
					TAF_ETHERC(scb_taf), TAF_TYPE(type), tid);
				continue;
			}
		}
#endif /* TAF_ENABLE_MU_TX */
		unassigned = (scb_taf->info.tech_type[type][tid] == TAF_TECH_UNASSIGNED);

		if (unassigned) {
			if (TAF_TYPE_IS_DL(type)) {
#if TAF_ENABLE_MLO_V1
				uint32 mlo_user_cnt = 0;
#endif
#if TAF_ENABLE_MU_TX
				/* MU station is being sent as SU, update mu status count */
				if (!scb_taf->info.inoperative &&
					TAF_TECH_MASK_IS_DLMU(scb_taf->info.tech_enable_mask)) {

					taf_tech_type_t tt;
					uint32 source_mask = 0x0;
#if TAF_ENABLE_DELEGATE
					bool valid_on_aap = FALSE;
					if (TAB_ENABLED(method->taf_info) &&
						!TAF_FLOW_LOCAL(scb_taf)) {
						valid_on_aap = TRUE;
					}
					source_mask = valid_on_aap ? (1 << TAF_SOURCE_DELEGATE_L1 |
						1 << TAF_SOURCE_DELEGATE_L2) :
						(1 << TAF_SOURCE_AMPDU);
#else
					source_mask = (1 << TAF_SOURCE_AMPDU);
#endif
					for (tt = TAF_TECH_DL_FIRST_MU; tt <= TAF_TECH_DL_LAST_MU;
						tt++) {

						if ((scb_taf->info.mu_tech_en[tt] & (1 << tid))) {
							if (uni_state->active_mu_count[tt][tid] &&
								(ias_sched->source_used &
									source_mask)) {

								--uni_state->
								active_mu_count[tt][tid];
							}
						}
					}
				}
#endif /* TAF_ENABLE_MU_TX */
				// if (scb_taf->info.tech_type[type][tid] == TAF_TECH_DONT_ASSIGN) {
				//	continue;
				// }

				ias_sched->last_mu = ias_sched->mu_cnt = 0;
#if TAF_ENABLE_MLO_V1
				if (!tab_enabled && scb_taf->info.traffic.mlo_sch_info.skip_sch) {
					WL_TAFM4(method, MACF" skip user\n ",
						TAF_ETHERC(scb_taf));
					continue;
				}
				if (!tab_enabled &&
					(TAF_IS_MLO_V1_MAP(method->taf_info)) &&
					(TAF_IAS_OPT(ias_info, MLO_ENABLE))) {

					if (((mlo_user_cnt = taf_ias_analyse_mlo(method,
						list, uni_state, tid)) == 0) ||
						((scb_taf->info.tech_type[type][tid] ==
						TAF_TECH_UNASSIGNED) &&
						!scb_taf->info.traffic.mlo_sch_info.marked)) {

						if (!IS_MAP_LINK_ACTIVE(uni_state->
							mlo_window_bmp) ||
							(uni_state->total.
							released_units[TAF_TRAFFIC_LEVEL1] >=
							(highunits + TAF_IAS_EXTEND(uni_state)))) {

							WL_TAFM3(method,
								"release window completed "
								"(%u, %u)\n",
								uni_state->total.
								released_units[TAF_TRAFFIC_LEVEL1],
								(highunits +
								TAF_IAS_EXTEND(uni_state)));
							continue;
						}

						if (TAF_IS_MLO(scb_taf) && !map_tid_link_active) {
							continue;
						}

						scb_taf->info.tech_type[TAF_TYPE_DL][tid] =
							TAF_TECH_DL_SU;
						uni_state->mlo.
							allocated_units_per_link[MLO_MAP_LINKID] +=
							taf_ias_check_upd_rate(scb_taf,
								TAF_TECH_DL_SU, tid,
								uni_state, TAF_TYPE_DL);

						if (uni_state->mlo.reference_link ==
								MLO_INVALID_LINKID) {
							uni_state->mlo.reference_link =
								MLO_MAP_LINKID;
							uni_state->mlo.reference_bw =
								wlc_rspec_bw_mhz(scb_taf->info.
								scb_stats.global.rdata.
								rate[TAF_RSPEC_SU_DL].rspec);
						}
					}
				} else {
					scb_taf->info.tech_type[TAF_TYPE_DL][tid] = TAF_TECH_DL_SU;
				}
				WL_TAFM1(method, MACF"%s tid %u to be released like SU\n ",
					TAF_ETHERC(scb_taf), TAF_TYPE(TAF_TYPE_DL), tid);

				if (!tab_enabled) {
					WL_TAFM1(method, MACF"%s tid %u MLO users cnt %d\n",
						TAF_ETHERC(scb_taf), TAF_TYPE(TAF_TYPE_DL),
						tid, mlo_user_cnt);
				}
#else
				scb_taf->info.tech_type[TAF_TYPE_DL][tid] = TAF_TECH_DL_SU;

				WL_TAFM1(method, MACF"%s tid %u to be released like SU\n ",
					TAF_ETHERC(scb_taf), TAF_TYPE(TAF_TYPE_DL), tid);
#endif /* TAF_ENABLE_MLO_V1 */

			}
#if TAF_ENABLE_UL
			if (TAF_TYPE_IS_UL(type) && !agg_hold) {
				scb_taf->info.tech_type[TAF_TYPE_UL][tid] =
					TAF_TECH_IS_UL_MIMO(scb_taf) ?
					TAF_TECH_UL_HEMUMIMO : TAF_TECH_UL_HEOFDMA;

				ias_sched->release_config[TAF_TYPE_UL].pairing_id =
					++uni_state->pairing_id;

				ias_sched->ul_last_mu = ias_sched->ul_mu_cnt = 0;

				if (uni_state->last_paired[TAF_TYPE_UL] == 0) {
					uni_state->last_paired[TAF_TYPE_UL] =
						uni_state->pairing_id;
				}
				/* MU station is being sent as MU1, update mu status count */
				if (!scb_taf->info.inoperative &&
					TAF_TECH_MASK_IS_UL(scb_taf->info.tech_enable_mask)) {

					taf_tech_type_t tt;

					for (tt = TAF_TECH_UL_FIRST; tt <= TAF_TECH_UL_LAST; tt++) {
						if ((scb_taf->info.mu_tech_en[tt] & (1 << tid)) &&
							uni_state->active_mu_count[tt][tid]) {
							--uni_state->active_mu_count[tt][tid];
						}
					}
				}

				WL_TAFM3(method, MACF"%s tid %u released like 1-MU "
					"(pairing %u)\n",
					TAF_ETHERC(scb_taf), TAF_TYPE(TAF_TYPE_UL), tid,
					ias_sched->release_config[TAF_TYPE_UL].pairing_id);
			}
#endif /* TAF_ENABLE_UL */
		}
#if TAF_ENABLE_MLO_V1
		else {
			if (!tab_enabled) {
				/* check for spectral holes */
				uint32 time_limit_units =
					taf_ias_window_total(method, uni_state, TAF_TYPE_DL) -
					uni_state->mlo.allocated_units_per_link[MLO_MAP_LINKID];

				if (IS_MAP_LINK_ACTIVE(uni_state->mlo_window_bmp) &&
						(!time_limit_units)) {
					taf_ias_mlo_ext_rel(method, method->list, uni_state, tid);
				}
			}
		}
#endif /* TAF_ENABLE_MLO_V1 */

#if TAF_ENABLE_UL
		if (TAF_TYPE_IS_UL(type) &&
			(ias_sched->release_config[TAF_TYPE_UL].pairing_id != 0) &&
			(ias_sched->release_config[TAF_TYPE_UL].pairing_id !=
			uni_state->last_paired[TAF_TYPE_UL])) {

			bool flush = FALSE;

			WL_TAFM4(method, MACF" tid %u pairing %u, last pairing %u\n",
				TAF_ETHERC(scb_taf), tid,
				ias_sched->release_config[TAF_TYPE_UL].pairing_id,
				uni_state->last_paired[TAF_TYPE_UL]);

			if (uni_state->free_release) {
				if (TAF_IAS_OPT(ias_info, FLUSH_FREE_REL)) {
					flush = TRUE;
				}
			} else {
				if (TAF_IAS_OPT(ias_info, FLUSH_PAIRING)) {
					flush = TRUE;
				}
			}
			if (flush) {
				taf_flush_source(method->taf_info, TAF_SOURCE_UL, tid, TRUE);
			}
			uni_state->last_paired[TAF_TYPE_UL] =
				ias_sched->release_config[TAF_TYPE_UL].pairing_id;
		}
#endif /* TAF_ENABLE_UL */

		if (!TAF_IS_SUSPENDED(scb_taf, tid, TAF_TYPE_DL) && !agg_hold) {
			taf_ias_optimise_aggsf(context, taf_ias_get_site(scb_taf, tid), ias_sched);

			emptied = taf_ias_sched_send(method, scb_taf, tid, uni_state, ias_sched,
				context, TAF_OPSTATE_GET(method->taf_info), type, agg_hold);
		}

		if (!agg_hold &&
			taf_ias_sched_update(method, TAF_OPSTATE_GET(method->taf_info),
				scb_taf, tid, uni_state, context,
				type)) {
#if TAF_ENABLE_TAB
			if (context->tab) {
				list->tab |= (1 << tid);
				ias_sched->tab_config[TAF_TYPE_DL].index =
					context->public.ias.index;
				ias_sched->tab_config[TAF_TYPE_DL].important =
					TAF_IAS_IMPORTANT(ias_sched) ||
					TAF_IAS_INFREQUENT(ias_sched);
				ias_sched->tab_config[TAF_TYPE_DL].hpp_only =
					TAF_HPPONLY(uni_state);
				uni_state->tab_req ++;
			}
#endif
			if (method->ordering == TAF_LIST_SCORE_MINIMUM) {
				list->used |= (1 << tid);
				uni_state->intermediate_sort = (1 << tid);
			}
			ias_cfg(method).scheduled |= (1 << tid);
		}
#if TAF_ENABLE_TAB
		else if (context->tab) {
			WL_TAFM2(method, MACF"%s tid %u no tab\n",
				TAF_ETHERC(scb_taf), TAF_TYPE(type), tid);
		}
#endif

		WL_TAFM3(method, MACF"%s tid %u  emptied %d, rel units %u, high %u\n",
			TAF_ETHERC(scb_taf), TAF_TYPE(type), tid, emptied,
			TAF_IAS_TOTAL_RELUNITS(uni_state), (highunits + TAF_IAS_EXTEND(uni_state)));

#if TAF_ENABLE_MLO_V1
		if (!TAB_ENABLED(scb_taf->method->taf_info) && consider_mlo) {
			continue;
		}
#endif
		if (!emptied) {
			WL_TAFM3(method, MACF"%s tid %u not emptied\n",
				TAF_ETHERC(scb_taf), TAF_TYPE(type), tid);
			return TRUE;
		}
		if (TAF_IAS_TOTAL_RELUNITS(uni_state) >= (highunits + TAF_IAS_EXTEND(uni_state))) {
			WL_TAFM2(method, "release window completed (%u, %u)\n",
				TAF_IAS_TOTAL_RELUNITS(uni_state),
				(highunits + TAF_IAS_EXTEND(uni_state)));
			return TRUE;
		}
	}
	return FALSE;
}

static bool BCMFASTPATH
taf_ias_sched_all_scb(taf_method_info_t *method, taf_ias_uni_state_t *uni_state,
	int tid, taf_release_context_t *context)
{
	wlc_taf_info_t* taf_info = method->taf_info;
	bool ret;

	if (TAF_BULK_COMMIT(taf_info)) {
		taf_open_all_sources(taf_info, tid);
	}

	ret = taf_ias_sched_scb(method, uni_state, tid, context);

#if TAF_ENABLE_UL
	taf_flush_source(taf_info, TAF_SOURCE_UL, tid, FALSE);
#endif
	return ret;
}

static void taf_ias_time_settings_sync(taf_method_info_t* method)
{
	wlc_taf_info_t* taf_info = method->taf_info;
	taf_ias_uni_state_t* uni_state = taf_get_uni_state(taf_info);

	WL_TAFM1(method, "high = %us, low = %uus\n", ias_cfg(method).high, ias_cfg(method).low);

	uni_state->high[IAS_INDEXM(method)] = ias_cfg(method).high;
	uni_state->low[IAS_INDEXM(method)] = ias_cfg(method).low;
}

static bool BCMFASTPATH
taf_ias_schedule_all(taf_method_info_t* method, taf_ias_uni_state_t *uni_state,
	taf_release_context_t* context)
{
	bool finished = FALSE;
	int tid;

	uni_state->intermediate_sort = 0;

	WL_TAFM3(method, "total est units "
#if TAF_ENABLE_UL
		"%u + %u = "
#endif
		"%u (total in transit "
#if TAF_ENABLE_HIGHPRIO
		"[hpp %u] "
#endif
#if TAF_ENABLE_UL
		"%u + %u = "
#endif
		"%u)\n",
#if TAF_ENABLE_UL
		TAF_IAS_EST_UNITS(uni_state, TAF_TYPE_DL, TAF_TRAFFIC_LEVEL1),
		TAF_IAS_EST_UNITS(uni_state, TAF_TYPE_UL, TAF_TRAFFIC_LEVEL1),
#endif
		TAF_IAS_EST_UNITS(uni_state, TAF_TYPE_ALL, TAF_TRAFFIC_LEVEL1),
#if TAF_ENABLE_HIGHPRIO
		TAF_IAS_PRIO_TUIT(uni_state, TAF_TYPE_DL),
#endif
#if TAF_ENABLE_UL
		TAF_IAS_TUIT(uni_state, TAF_TYPE_DL),
		TAF_IAS_TUIT(uni_state, TAF_TYPE_UL),
#endif
		TAF_IAS_TUIT(uni_state, TAF_TYPE_ALL));

	FOR_EACH_PRIO_BY_SERVICE_ORDER(tid) {
		if (ias_cfg(method).sched_active & (1 << tid)) {
			if (uni_state->intermediate_sort && TAF_OPT(method, TID_RE_SORT)) {

				WL_TAFM2(method, "intermediate list sort now tid %d, prev tid %d\n",
					tid, taf_bitpos(uni_state->intermediate_sort));
				taf_ias_list_separate_sort(method);
			}
			uni_state->intermediate_sort = 0;
			finished = taf_ias_sched_all_scb(method, uni_state, tid, context);
			if (finished) {
				break;
			}
		}
	}

	return finished;
}

static BCMFASTPATH bool
taf_ias_super_resched(wlc_taf_info_t* taf_info, taf_ias_uni_state_t *uni_state,
	uint32 low_units, uint32 high_units, taf_release_context_t *context)
{
	bool extra_cycle = FALSE;
#if TAF_ENABLE_MU_TX
	bool super = (taf_info->super & uni_state->release_type_present) != 0;
#else
	bool super = taf_info->super;
#endif
	taf_ias_group_info_t* ias_info = TAF_IAS_GROUP_INFO(taf_info);
	uint32 dur = taf_ias_rel_duration(ias_info);

#if !TAF_ENABLE_SUPER_TAB
	TAF_ASSERT(!context->tab);
#endif

	if (!context->tab && !super && !TAF_IAS_OPT(ias_info, RETRIG_RESCH) &&
		((uni_state->bw_type_present &
		((1 << TAF_BW_160MHZ) |
#ifdef TAF_11BE
		(1 << TAF_BW_320MHZ) |
#endif
		(1 << TAF_BW_80MHZ))) == 0)) {

		if ((uni_state->bw_type_present & (1 << TAF_BW_40MHZ)) &&
			TAF_IAS_OPT(ias_info, AUTOBW40_SUPER)) {

			super = TRUE;
		} else if ((uni_state->bw_type_present & (1 << TAF_BW_20MHZ)) &&
			TAF_IAS_OPT(ias_info, AUTOBW20_SUPER)) {

			super = TRUE;
		}
	}

	if (super && (dur < ((low_units + high_units) / 2))) {
		WL_TAFT2(taf_info, "mean rel %u insufficient, low %u, high %u\n",
			dur, low_units, high_units);
		super = FALSE;
	}

	if (taf_info->super_active) {
		if (super) {
			uni_state->super_sched_last = context->now_time;

		} else if (uni_state->cycle_next == 0 && uni_state->cycle_now == 0) {
			taf_info->super_active = FALSE;
			uni_state->super_sched_last = 0;
			uni_state->cycle_ready = 0;

		} else if (uni_state->super_sched_last != 0) {
			uint32 elapsed = context->now_time - uni_state->super_sched_last;
			uint32 limit = TAF_UNITS_TO_MICROSEC(high_units) * TAF_MAX_NUM_WINDOWS;

			if (elapsed > limit) {
				taf_info->super_active = FALSE;
				uni_state->super_sched_last = 0;
				uni_state->cycle_ready = 0;
				WL_TAFT2(taf_info, "super scheduling to end due to %uus elapsed "
					"with ineligible traffic\n", elapsed);
			}
		} else {
			taf_info->super_active = FALSE;
			uni_state->cycle_ready = 0;
		}
	}

	if (super && uni_state->cycle_next == 0 && uni_state->cycle_now == 0 &&
		TAF_IAS_REAL(uni_state, TAF_TYPE_ALL) >= low_units &&
		uni_state->barrier_req == 0 && context->status == TAF_CYCLE_INCOMPLETE) {

		taf_list_type_t typ =
#if TAF_ENABLE_UL
			(taf_info->super & TAF_TECH_UL_MU_MASK) ? TAF_TYPE_ALL :
#endif
			TAF_TYPE_DL;
		uint32 est_traffic = TAF_IAS_EST_UNITS(uni_state, typ, TAF_TRAFFIC_LEVEL1);

#if !TAF_ENABLE_UL
		BCM_REFERENCE(typ);
#endif

		if (est_traffic > TAF_IAS_REAL(uni_state, typ)) {
			est_traffic -= TAF_IAS_REAL(uni_state, typ);
		} else {
			est_traffic = 0;
		}

		if (est_traffic > high_units) {
#if TAF_ENABLE_MU_TX
			WL_TAFT2(taf_info, "do super reschedule (0x%x, 0x%x, %u)\n",
				taf_info->super, uni_state->release_type_present, est_traffic);
#else
			WL_TAFT2(taf_info, "do super reschedule (%u)\n", est_traffic);
#endif
			/* insert an extra cycle */
			extra_cycle = TRUE;
			taf_info->super_active = TRUE;
			uni_state->super_sched_last = context->now_time;
			uni_state->cycle_ready = 0;
		} else {
			WL_TAFT4(taf_info, "insufficient traffic to super-sched (0x%x, 0x%x, 0x%x, "
				"type %u, %u, %u, %u)\n",
				taf_info->super, uni_state->release_type_present, super, typ,
				TAF_IAS_REAL(uni_state, typ),
				TAF_IAS_EST_UNITS(uni_state, typ, TAF_TRAFFIC_LEVEL1),
				high_units);
		}
	}
	return extra_cycle;
}

/* decide between immediate star packet triggering or else infinite immediate triggering */
static BCMFASTPATH
bool taf_ias_immed_star(wlc_taf_info_t *taf_info, taf_ias_group_info_t *ias_info,
	taf_ias_uni_state_t *uni_state, uint32 low_units, uint32 high_units)
{

#if TAF_ENABLE_TAB
	/* Restrict Infinite immediate release to single flow active scenarios */
	if (TAB_ENABLED(taf_info) &&
		(ias_info->ncount_flow_active_last > 1 && ias_info->ncount_flow_active > 1)) {
		return TRUE;
	}
#endif

#if defined(BME_PKTFETCH)
	{
		static const uint32 tuit_limit =
			TAF_MICROSEC_TO_UNITS(TAF_TIME_HIGH_DEFAULT * TAF_MAX_NUM_WINDOWS * 2);

		uint32 tuit = TAF_IAS_TUIT(uni_state, TAF_TYPE_ALL);

		if (tuit > tuit_limit) {

			WL_TAFT2(taf_info,
					"in flight (%uus) exceeds %uus limit\n",
					TAF_UNITS_TO_MICROSEC(tuit),
					TAF_UNITS_TO_MICROSEC(tuit_limit));
			return TRUE;
		}
	}
#endif /* BME_PKTFETCH */

#if TAF_ENABLE_SQS_PULL
	if (ias_info->ncount_flow >= ias_info->immed) {

		/* infinite immediate triggering */

		WL_TAFT2(taf_info, "ncount flow %u >= %u\n", ias_info->ncount_flow,
				ias_info->immed);

		return FALSE;
	}
#endif /* TAF_ENABLE_SQS_PULL */

	if (uni_state->solo_release) {
#if TAF_ENABLE_NAR
		if (uni_state->nar_traffic_map) {
			WL_TAFT2(taf_info, "solo_release bypassed (nar traffic map %02x)\n",
					uni_state->nar_traffic_map);
		} else
#endif /* TAF_ENABLE_NAR */
		{
			WL_TAFT2(taf_info, "solo_release\n");
			return FALSE;
		}
	}

	if (TAF_IAS_OPT(ias_info, IMMED_STAR)) {

		return TRUE;
	}

	return FALSE;
}

static BCMFASTPATH void
taf_ias_reset_window_state(taf_method_info_t *method, taf_ias_uni_state_t *uni_state)
{
	wlc_taf_info_t* taf_info = method->taf_info;
	taf_ias_group_info_t* ias_info = TAF_IAS_GROUP_INFO(taf_info);
	taf_list_type_t type;

	for (type = TAF_TYPE_DL; type < TAF_NUM_LIST_TYPES; type ++) {
		uni_state->cumul_units[ias_info->tag_star_index][type] = 0;
		uni_state->total_sched_units[ias_info->tag_star_index][type] = 0;
#if TAF_ENABLE_HIGHPRIO
		uni_state->hpp.cumul_units[ias_info->tag_star_index][type] = 0;
		uni_state->hpp.total_sched_units[ias_info->tag_star_index][type] = 0;
#endif
#if TAF_ENABLE_TAB
		if (type < TAF_NUM_TAB_TYPES) {
			uni_state->released_tabs[ias_info->tag_star_index][type] = 0;
			uni_state->completed_tabs[ias_info->tag_star_index][type] = 0;
		}
#endif
	}
}

static BCMFASTPATH void
taf_ias_window_advance(taf_method_info_t *method, taf_ias_uni_state_t *uni_state)
{
	wlc_taf_info_t* taf_info = method->taf_info;
	taf_ias_group_info_t* ias_info = TAF_IAS_GROUP_INFO(taf_info);

	ias_info->tag_star_index =
		TAF_NEXT_WINDOW_INDEX(ias_info->tag_star_index);
#if TAF_ENABLE_TAB
	if (TAB_ENABLED(taf_info)) {
		taf_ias_reset_window_state(method, uni_state);
	}
#endif
}

static BCMFASTPATH void
taf_ias_self_trigger(taf_ias_group_info_t* ias_info, taf_release_context_t *context,
	taf_ias_uni_state_t *uni_state)
{
	wlc_taf_info_t* taf_info = ias_info->taf_info;
	uint32 real_release = context->tab ?
		TAF_IAS_TAB_REAL(uni_state, TAF_TYPE_ALL) : TAF_IAS_REAL(uni_state, TAF_TYPE_ALL);
	int32 retrig = real_release;
	uint8 cnext = uni_state->cycle_next;
	int32 offset;

#if TAF_ENABLE_HIGHPRIO
	if ((!ias_info->over_subscribed) ||
		(context->tab && TAF_GET_CUR_MODE(taf_info) == TAF_MODE_LAT)) {
		return;
	}
#endif

#ifdef TAF_DBG
	if (ias_info->retrig_offset > 0) {
		offset = ias_info->retrig_offset;
	} else
#endif
	{
		offset = taf_ias_cpu_overhead(ias_info);
		offset += offset >> 4;
	}

	if (retrig > uni_state->extend.mu_window_dur_units) {
		retrig -= uni_state->extend.mu_window_dur_units;
	}

	retrig = TAF_UNITS_TO_MICROSEC(retrig);

	if (retrig > offset) {
		retrig -= offset;
	} else {
		retrig = TAF_UNITS_TO_MICROSEC(uni_state->
			resched_units[cnext]);
	}

#if TAF_ENABLE_HIGHPRIO
	if (TAF_HPPONLY(uni_state) &&
		ias_info->last_retrig_resch_endtime != 0) {

		uint32 delta;

		TAF_IAS_INFO_NOWTIME_SYNC(ias_info,
			taf_timestamp(taf_info));

		delta = TAF_IAS_INFO_NOWTIME(ias_info) -
			ias_info->last_retrig_resch_endtime;

		if (delta < TAF_TIMER_WRAP_LIMIT) {
			retrig = delta;
			WL_TAFT2(taf_info, "propagate previous "
				"retrigger %uus hpp\n", retrig);
		} else {
			retrig = 0;
		}
	}
#endif /* TAF_ENABLE_HIGHPRIO */
#ifdef TAF_DBG
	if (ias_info->retrig_absolute > 0) {
		WL_TAFT1(taf_info, "retrigger time override "
			"(%u --> %u)\n",
			retrig, ias_info->retrig_absolute);
		retrig = ias_info->retrig_absolute;
	}
#endif
	ias_info->retrig_barrier_wait = FALSE;
	ias_info->retrig_resch_wait_widx = FALSE;
	ias_info->retrig_resch = TRUE;
	taf_ias_retrig_start(taf_info, retrig,
		&ias_info->last_retrig_resch_endtime);
}

static BCMFASTPATH bool
taf_ias_completed(taf_method_info_t *method, taf_release_context_t *context,
	taf_ias_uni_state_t *uni_state, bool finished)
{
	wlc_taf_info_t* taf_info = method->taf_info;
	taf_ias_group_info_t* ias_info = TAF_IAS_GROUP_INFO(taf_info);
	uint32 duration;
	uint32 real_release = context->tab ?
		TAF_IAS_TAB_REAL(uni_state, TAF_TYPE_ALL) : TAF_IAS_REAL(uni_state, TAF_TYPE_ALL);
	uint32 tuit = TAF_IAS_TUIT(uni_state, TAF_TYPE_ALL);
#if TAF_ENABLE_SQS_PULL
	bool virtual_scheduling = (TAF_STATE_VIRTUAL_PKTS(taf_info) && // IDLE ? instance ?
		method->type != TAF_VIRTUAL_MARKUP);
	bool v2r_pending = virtual_scheduling && (context->virtual_release > 0);
#endif /* TAF_ENABLE_SQS_PULL */

	WL_TAFM3(method, "\n");

#if TAF_ENABLE_DELEGATE
	v2r_pending = v2r_pending || (virtual_scheduling && (context->remote_release > 0));
#endif

	if (!finished) {
		finished = (method->type == LAST_IAS_SCHEDULER);
	}

	if (finished) {
		ias_info->protected_mode = FALSE;
	}

#if TAF_ENABLE_SQS_PULL
	if (virtual_scheduling) {
		if (finished) {
			if (v2r_pending) {
				taf_method_info_t *vmarkup = taf_get_method_info(method->taf_info,
					TAF_VIRTUAL_MARKUP);

				TAF_READY_TO_SCHEDULE_SET(vmarkup, TAF_RTS_TID_ALL);

				WL_TAFT1(taf_info, "vsched phase exit %uus real, %uus "
					"virtual (%u act_pkts / %u vrt_pkts / %u pnd_pkts"
#if TAF_ENABLE_DELEGATE
					" / %u rmt_pkts"
#endif
					"), TAF_VIRTUAL_MARKUP pulls %u\n",
					TAF_UNITS_TO_MICROSEC(real_release),
					TAF_UNITS_TO_MICROSEC(TAF_IAS_TOTAL_RELUNITS(uni_state) -
						real_release),
					context->actual_release, context->virtual_release,
					context->pending_release,
#if TAF_ENABLE_DELEGATE
					context->remote_release,
#endif
					method->taf_info->total_pull_rqsts[TAF_INSTANCE_ID_LOCAL]);

				WL_TAFT2(taf_info, "vsched phase tuit "
#if TAF_ENABLE_UL
					"%u + %u = "
#endif
					"%u\n",
#if TAF_ENABLE_UL
					TAF_IAS_TUIT(uni_state, TAF_TYPE_DL),
					TAF_IAS_TUIT(uni_state, TAF_TYPE_UL),
#endif
					tuit);
			}
#if TAF_ENABLE_TAB
			if (context->tab) {
				if (real_release >=
					uni_state->total.released_units[TAF_TRAFFIC_LEVEL2]) {

					uni_state->total.released_units[TAF_TRAFFIC_LEVEL1] =
						real_release -
						uni_state->total.released_units[TAF_TRAFFIC_LEVEL2];
				} else {
					WL_TAFERR_DUMP(TAF_WLCT(taf_info), "real_release %u < "
						"TAF_TRAFFIC_LEVEL2 %u\n",
						real_release,
						uni_state->total.
						released_units[TAF_TRAFFIC_LEVEL2]);

					uni_state->total.released_units[TAF_TRAFFIC_LEVEL1] = 0;
				}
			} else
#endif /* TAF_ENABLE_TAB */
			{
				uni_state->total.released_units[TAF_TRAFFIC_LEVEL1] = real_release;
			}
			uni_state->extend.rounding_units = 0;
		}
		if (v2r_pending) {
			return finished;
		}
	} else if (method->type == TAF_VIRTUAL_MARKUP && finished) {
		TAF_ASSERT(!v2r_pending);
		TAF_READY_TO_SCHEDULE_CLEAR(method);
	}
#endif /* TAF_ENABLE_SQS_PULL */

	if (finished) {
#if TAF_ENABLE_AGGH
		if (taf_ias_agghold_is_active(ias_info) && taf_ias_agghold_exp(ias_info)) {

			TAF_ASSERT(real_release == 0);

			taf_ias_agghold_stop(taf_info, ias_info, TAF_IAS_NOWTIME(method));
#if TAF_ENABLE_SQS_PULL
			uni_state->total.released_units[TAF_TRAFFIC_LEVEL1] = 0;
#if TAF_ENABLE_TAB
			uni_state->total.released_units[TAF_TRAFFIC_LEVEL2] = 0;
#endif
			expl_memset(&uni_state->extend, 0, sizeof(uni_state->extend));
			finished = FALSE;

			WL_TAFM1(method, "scheduling following aggregation timeout\n");
#endif /* TAF_ENABLE_SQS_PULL */
		} else {
			taf_ias_agghold_clear(ias_info);
		}
#endif /* TAF_ENABLE_AGGH */
	}

	if (finished) {
		duration = ias_info->sched_start != 0 ?
			(TAF_IAS_NOWTIME(method) - ias_info->sched_start) : 0;

		ias_info->debug.sched_duration += duration;

		if (duration > ias_info->debug.max_duration) {
			ias_info->debug.max_duration = duration;
		}
		ias_info->sched_start = 0;

		taf_close_all_sources(taf_info, ALLPRIO);

		if (real_release > 0) {
			ias_info->prev_tag_star_index = context->public.ias.index;
			WL_TAFI3(ias_info, "prev_tag_star_index %u (rel %u)\n",
				ias_info->prev_tag_star_index, real_release);
		}

		if (ias_info->resync.deferred[TAF_TYPE_DL]) {
			ias_info->resync.set[TAF_TYPE_DL] = TRUE;
			ias_info->resync.deferred[TAF_TYPE_DL] = FALSE;
		}
#if TAF_ENABLE_UL
		if (ias_info->resync.deferred[TAF_TYPE_UL]) {
			ias_info->resync.set[TAF_TYPE_UL] = TRUE;
			ias_info->resync.deferred[TAF_TYPE_UL] = FALSE;
		}
#endif
	}

	if (finished && (real_release > 0)) {
		uint32 low_units = TAF_MICROSEC_TO_UNITS(uni_state->low[IAS_INDEXM(method)]);
		uint32 high_units = TAF_MICROSEC_TO_UNITS(uni_state->high[IAS_INDEXM(method)]);
		uint8 cnext = uni_state->cycle_next;
		uint8 cnow = uni_state->cycle_now;
		bool immed_star = FALSE;
		taf_list_type_t type;
#if !TAF_ENABLE_SQS_PULL
		taf_method_info_t *scheduler = method;
#else
		taf_method_info_t *scheduler = taf_get_method_info(method->taf_info,
			TAF_SCHEDULER_START);

		if (scheduler == NULL) {
			TAF_ASSERT(0);
			return finished;
		}
#endif /* !TAF_ENABLE_SQS_PULL */

		TAF_U32_INC(ias_info->data.sched_count, TAF_STATS_QNTM);
		TAF_U32_INC(ias_info->data.release_duration, real_release);
		TAF_U32_INC(ias_info->data.sched_duration, TAF_MICROSEC_TO_UNITS(duration));

		if (TAF_IAS_EXTEND(uni_state) > 0) {
			if (real_release > high_units) {
				high_units = MIN(real_release,
					high_units + TAF_IAS_EXTEND(uni_state));
			}
			if ((low_units > 0) && (real_release > low_units) &&
				!TAF_MODE_IS_LAT(taf_info)) {

				low_units += high_units -
					TAF_MICROSEC_TO_UNITS(uni_state->high[IAS_INDEXM(method)]);
			}
		}

		WL_TAFT3(taf_info, "high %uus, low %uus, extend %uus\n",
			TAF_UNITS_TO_MICROSEC(high_units),
			TAF_UNITS_TO_MICROSEC(low_units),
			TAF_UNITS_TO_MICROSEC(TAF_IAS_EXTEND(uni_state)));

		WL_TAFT2(taf_info, "tuit "
#if TAF_ENABLE_UL
			"%u + %u = "
#endif
			"%u\n",
#if TAF_ENABLE_UL
			TAF_IAS_TUIT(uni_state, TAF_TYPE_DL), TAF_IAS_TUIT(uni_state, TAF_TYPE_UL),
#endif
			tuit);

#if TAF_ENABLE_HIGHPRIO
		WL_TAFT1(taf_info, "hpp tuit %u\n", TAF_IAS_PRIO_TUIT(uni_state, TAF_TYPE_ALL));
#endif

		if (real_release < high_units) {
			ias_info->data.uflow_high++;
			ias_info->debug.uflow_high++;
		} else {
			ias_info->data.target_high++;
			ias_info->debug.target_high++;
		}

		ias_info->debug.average_high += real_release;

		ias_info->data.time_delta =
			TAF_IAS_NOWTIME(method) - ias_info->data.prev_release_time;
		ias_info->data.prev_release_time = TAF_IAS_NOWTIME(method);

		if (TAF_IAS_OPT(ias_info, TOOMUCH) && (low_units > 0) && !TAF_HPPONLY(uni_state) &&
			(real_release < low_units) &&
			(uni_state->trigger == TAF_TRIGGER_IMMEDIATE) &&
			(tuit > (low_units + high_units)) &&
			(cnext == 0) && (cnow == 0)) {

			/* scheduler triggering runaway prevention */
			WL_TAFT1(taf_info, "too much immediate trig traffic in transit "
				"%uus, %s barrier (%u)\n",
				TAF_UNITS_TO_MICROSEC(tuit),
				uni_state->barrier_req == 0 ? "request" : "insert",
				uni_state->barrier_req);

			if (uni_state->barrier_req == 0) {
				uni_state->barrier_req = 1;
			} else {
				low_units = TAF_IAS_OPT(ias_info, TOOMUCH_LOOSE) ?
					real_release - 1 : 0;
				ias_info->data.uflow_low++;
				ias_info->debug.uflow_low++;

				TAF_IAS_DEBUG_DUMP_OUTSTANDING_UNITS(taf_info, uni_state,
						ias_info->tag_star_index);

				expl_memset(&uni_state->total_sched_units, 0,
				       sizeof(uni_state->total_sched_units));
#if TAF_ENABLE_HIGHPRIO
				expl_memset(&uni_state->hpp.total_sched_units, 0,
				       sizeof(uni_state->hpp.total_sched_units));
#endif
			}
		} else if (uni_state->barrier_req != 0) {
			WL_TAFT1(taf_info, "clear barrier request (tuit %uus, rel %uus)\n",
				TAF_UNITS_TO_MICROSEC(tuit), TAF_UNITS_TO_MICROSEC(real_release));

			uni_state->barrier_req = 0;
		}

#if TAF_ENABLE_HIGHPRIO
		if (TAF_HPPONLY(uni_state)) {
			if (cnext == 1) {
				WL_TAFT1(taf_info, "cycle_next is 1 and hpp-only\n");
				uni_state->cycle_next = cnext = 0;
				uni_state->barrier_req = 0;
				ias_info->data.super_sched_collapse++;
				ias_info->debug.super_sched_collapse++;
			}
			WL_TAFT3(taf_info, "HPP only (%u:%u)\n",
				uni_state->resched_index[cnext],
				TAF_UNITS_TO_MICROSEC(uni_state->resched_units[cnext]));
		} else
#endif
		if (TAF_IAS_REAL(uni_state, TAF_TYPE_ALL) > low_units) {
			uni_state->resched_units[cnext] =
				real_release - low_units;
			if (uni_state->barrier_req == 0) {
				ias_info->data.target_low++;
				ias_info->debug.target_low++;
			} else {
				uni_state->barrier_req = 0;
			}
			if (cnext == 1) {
				ias_info->data.super_sched++;
				ias_info->debug.super_sched++;
			}
		} else {
			/* TX window underflow */
			ias_info->data.uflow_low++;
			ias_info->debug.uflow_low++;

			if (cnext == 1) {
#if !TAF_ENABLE_SUPER_TAB
				TAF_ASSERT(!context->tab);
#endif
				WL_TAFT1(taf_info, "cycle_next is 1 and low underflow, wait for "
					"all traffic to clear\n");
				/* this will wait to clear out entire data path to allow
				 * super-scheduling to resume again- prevent run-away
				 */
				uni_state->cycle_next = cnext = 0;
				uni_state->resched_units[0] = TAF_IAS_OPT(ias_info, SFAIL_LOOSE) ?
					1 : real_release;
				uni_state->barrier_req = 0;
				ias_info->data.super_sched_collapse++;
				ias_info->debug.super_sched_collapse++;
				ias_info->debug.immed_star++;
				ias_info->data.immed_star++;
				context->status = TAF_CYCLE_FAILURE;
			} else if (cnow == 1) {
				WL_TAFT1(taf_info, "cycle_now is 1 and low underflow\n");
				uni_state->resched_units[0] = 1;

			} else if (taf_ias_immed_star(taf_info, ias_info, uni_state,
					low_units, high_units)) {

				/* infrequent, small volume data */
				uni_state->resched_units[0] = TAF_IAS_OPT(ias_info, IMMED_LOOSE) ?
					1 : real_release;
				WL_TAFT2(taf_info, "star pkt instead of immed trigger "
					"(%u, %u, %u)\n", ias_info->ncount_flow, ias_info->immed,
					uni_state->resched_units[0]);
				ias_info->debug.immed_star++;
				ias_info->data.immed_star++;
				TAF_SET_UNI_TRIGGER_CAUSE(taf_info, uni_state,
						TAF_TRIGGER_IMMEDIATE_STAR);
				immed_star = TRUE;
			} else {
				/* immediate re-trigger mode */
				uni_state->resched_units[0] = 0;
				ias_info->debug.immed_trig++;
				ias_info->data.immed_trig++;
			}
		}

		if (!TAF_HPPONLY(uni_state)) {
			uni_state->resched_index[cnext] = context->public.ias.index;
		}

#if TAF_ENABLE_HIGHPRIO
		if (TAF_HPPONLY(uni_state)) {
			WL_TAFT1(taf_info, "HPP-ONLY retrig (%uus, %u/%dus)\n",
				TAF_UNITS_TO_MICROSEC(real_release),
				uni_state->resched_index[cnext],
				TAF_UNITS_TO_MICROSEC(uni_state->resched_units[cnext]));

			TAF_ASSERT(uni_state->barrier_req == 0);
		}
#endif
		if (!TAF_HPPONLY(uni_state) && uni_state->resched_units[cnext] > 0) {
			bool star_pkt_seen;
			uint32 cumul_units =
				TAF_IAS_CUMUL(uni_state, uni_state->resched_index[cnext],
				TAF_TYPE_ALL);

			star_pkt_seen = (cumul_units >= uni_state->resched_units[cnext]);

			if (taf_info->super_active && cnext && uni_state->cycle_ready == 0) {
				uni_state->cycle_ready = 1;
			}

			if (star_pkt_seen) {
				WL_TAFT1(taf_info, "final exit %uus released, trigger %u:%u "
					"already seen (prev rel is %u, in transit %u), sched dur "
					"%uus, r_t_s 0x%x\n%s",
					TAF_UNITS_TO_MICROSEC(real_release),
					uni_state->resched_index[cnext],
					uni_state->resched_units[cnext],
					ias_info->data.time_delta,
					TXPKTPENDTOT(TAF_WLCT(taf_info)),
					duration,
					TAF_R_T_S_DEBUG_VALUE(scheduler),
#if TAF_ENABLE_TAB
					context->tab ? "" :
#endif
					"\n");

				TAF_SET_UNI_TRIGGER_CAUSE(taf_info, uni_state, TAF_TRIGGER_NONE);

				if (TAF_IAS_OPT(ias_info, RETRIGGER)) {
					taf_ias_retrig_start(taf_info, 0, NULL);
				}
			} else {
				bool extra_cycle =
#if TAF_ENABLE_TAB
					context->tab ? FALSE :
#endif
					taf_ias_super_resched(taf_info, uni_state, low_units,
					high_units, context);

				if (extra_cycle || taf_info->cont_rel) {
					TAF_ASSERT(!context->tab);
					TAF_READY_TO_SCHEDULE_SET(scheduler, TAF_RTS_TID_ALL);
				} else {
					TAF_READY_TO_SCHEDULE_CLEAR(scheduler);
#if TAF_ENABLE_TAB
					TAF_ASSERT(!context->tab || uni_state->tab_req > 0);
#endif
				}

				WL_TAFT1(taf_info, "final exit %uus released "
					"%s trig %u:%uus (prev rel is %u, in transit "
					"%u), sched dur %uus, r_t_s 0x%x%s\n%s",
					TAF_UNITS_TO_MICROSEC(real_release),
					cnext ? "next" : "now",
					uni_state->resched_index[cnext],
					TAF_UNITS_TO_MICROSEC(uni_state->resched_units[cnext]),
					ias_info->data.time_delta,
					TXPKTPENDTOT(TAF_WLCT(taf_info)),
					duration,
					TAF_R_T_S_DEBUG_VALUE(scheduler),
					extra_cycle ? " RESCHED" : "",
#if TAF_ENABLE_TAB
					context->tab ? "" :
#endif
					"\n");

				if (!immed_star) {
					TAF_SET_UNI_TRIGGER_CAUSE(taf_info, uni_state, extra_cycle ?
						TAF_TRIGGER_IMMEDIATE_SUPER_RESCHED :
						TAF_TRIGGER_STAR_THRESHOLD);
				}

				if (extra_cycle) {
					uni_state->cycle_next = cnext = 1;
					ias_info->debug.super_sched_start++;

					if (TAF_IAS_OPT(ias_info, RETRIGGER)) {
						taf_ias_retrig_start(taf_info, 0, NULL);
					}

				} else if (taf_info->super_active && cnext == 1 && cnow == 1) {

					uni_state->cycle_now = cnow = 0;
				}

				if (!context->tab && !extra_cycle && !taf_info->super_active &&
					ias_info->over_subscribed &&
					TAF_IAS_OPT(ias_info, RETRIG_RESCH)) {
					taf_ias_self_trigger(ias_info, context, uni_state);
				}
			}

			if (!TAF_HPPONLY(uni_state)) {
				taf_ias_window_advance(method, uni_state);

				WL_TAFT3(taf_info, "tag_star_index = %u\n",
					ias_info->tag_star_index);
			}
		} else {

#if TAF_ENABLE_HIGHPRIO
			if (TAF_HPPONLY(uni_state)) {
				TAF_SET_UNI_TRIGGER_CAUSE(taf_info, uni_state, TAF_TRIGGER_HPPONLY);
				TAF_READY_TO_SCHEDULE_CLEAR_HPP(scheduler);
			} else
#endif
			{
				TAF_SET_UNI_TRIGGER_CAUSE(taf_info, uni_state,
						TAF_TRIGGER_IMMEDIATE);
			}

			WL_TAFT1(taf_info, "final exit %uus released, immed "
				"retrig (%u) (prev rel is %u, in transit %u), "
				"sched dur %uus, r_t_s 0x%x\n%s",
				TAF_UNITS_TO_MICROSEC(real_release),
				uni_state->resched_index[cnext],
				ias_info->data.time_delta, TXPKTPENDTOT(TAF_WLCT(taf_info)),
				duration,
				TAF_R_T_S_DEBUG_VALUE(scheduler),
#if TAF_ENABLE_TAB
				context->tab ? "" :
#endif
				"\n");

			if (uni_state->barrier_req == 1) {
				TAF_ASSERT(!TAF_HPPONLY(uni_state));
				taf_ias_window_advance(method, uni_state);

				WL_TAFT1(taf_info, "increment index to %u due to barrier req\n",
					ias_info->tag_star_index);
				++ias_info->debug.barrier_req;
			}
		}
		for (type = TAF_TYPE_DL; type < TAF_NUM_LIST_TYPES; type ++) {
			uni_state->total_sched_units[context->public.ias.index][type] =
				TAF_IAS_REAL(uni_state, type);
#if TAF_ENABLE_HIGHPRIO
			uni_state->hpp.total_sched_units[context->public.ias.index][type] =
				TAF_IAS_PRIO_REAL(uni_state, type);
#endif
		}
		taf_info->release_count++;
	} else if (finished) {
#if TAF_ENABLE_TAB
		if (TAB_ENABLED(taf_info)) {
			switch (TAF_OPSTATE_GET(taf_info)) {
				case TAF_STATE_RESET:
					break;

#if TAF_ENABLE_SQS_PULL
				case TAF_SCHEDULE_VIRTUAL_PACKETS:
					if (!uni_state->tab_req) {
						TAF_OPSTATE_SET(taf_info, TAF_STATE_RESET);
					}
					break;
#endif

				case TAF_MARKUP_REAL_PACKETS:
					if (uni_state->tab_req) {
						WL_TAFT1(taf_info, "tab_req in markup with "
							"nothing released in window %u, "
							"barrier_req %u\n",
							ias_info->tag_star_index,
							uni_state->barrier_req);
						break;
					}

					/* fall through */

				default:
					WL_TAFERR_DUMP(TAF_WLCT(taf_info), "bad op_state %s\n",
						taf_opstate_name(TAF_OPSTATE_GET(taf_info)));

					TAF_OPSTATE_SET(taf_info, TAF_STATE_RESET);
					// TAF_ASSERT(0);
			}
		}
#endif /* TAF_ENABLE_TAB */

		if (tuit == 0 && TAF_IAS_OPT(ias_info, RETRIGGER) &&
			taf_ias_retrig_start(taf_info, -1, NULL) == BCME_OK) {

#if TAF_ENABLE_HIGHPRIO
			if (TAF_HPPONLY(uni_state)) {
				TAF_SET_UNI_TRIGGER_CAUSE(taf_info, uni_state, TAF_TRIGGER_HPPONLY);
				if (TAB_ENABLED(taf_info) && !uni_state->hpp_available) {
					TAF_READY_TO_SCHEDULE_CLEAR_HPP(method);
#if TAF_ENABLE_TAB
					taf_info->retrig_post_hpp_only = TRUE;
#endif /* TAF_ENABLE_TAB */
				}
			} else
#endif /* TAF_ENABLE_HIGHPRIO */
			{
				TAF_SET_UNI_TRIGGER_CAUSE(taf_info, uni_state, TAF_TRIGGER_TIMER);
			}

			WL_TAFT1(taf_info, "final exit nothing released, start retrigger timer; "
				"retrig (%u) (in transit %u)\n%s",
				uni_state->resched_index[uni_state->cycle_next],
				TXPKTPENDTOT(TAF_WLCT(taf_info)),
#if TAF_ENABLE_TAB
				context->tab ? "" :
#endif
				"\n");
		} else {
			if (uni_state->trigger != TAF_TRIGGER_DEFER) {
#if TAF_ENABLE_HIGHPRIO
				if (TAF_HPPONLY(uni_state)) {
					TAF_SET_UNI_TRIGGER_CAUSE(taf_info, uni_state,
							TAF_TRIGGER_HPPONLY);
					if (TAB_ENABLED(taf_info) && !uni_state->hpp_available) {
						TAF_READY_TO_SCHEDULE_CLEAR_HPP(method);
#if TAF_ENABLE_TAB
						taf_info->retrig_post_hpp_only = TRUE;
#endif /* TAF_ENABLE_TAB */
					}
				} else
#endif /* TAF_ENABLE_HIGHPRIO */
				{
					TAF_SET_UNI_TRIGGER_CAUSE(taf_info, uni_state,
							TAF_TRIGGER_IMMEDIATE);
				}
			}

			WL_TAFT1(taf_info, "final exit nothing released, immed "
				"retrig (%u) (in transit %u)\n%s",
				uni_state->resched_index[uni_state->cycle_next],
				TXPKTPENDTOT(TAF_WLCT(taf_info)),
#if TAF_ENABLE_TAB
				context->tab ? "" :
#endif
				"\n");
		}
	}

	if (finished) {
#if TAF_ENABLE_HIGHPRIO
		if (!TAB_ENABLED(taf_info)) {
			uni_state->hpp_only = FALSE;
		} else {
			if (taf_info->sched_cur_mode != TAF_MODE_LAT) {
				if (uni_state->hpp_only) {
					WL_TAFT1(taf_info,
							"sched mode is not latency,"
							" clearing hpp only flag\n");
					uni_state->hpp_only = FALSE;
				}
			}
		}

		if (TAF_IAS_OPT(ias_info, RETRIG_RESCH_HPP) && uni_state->hpp_available &&
			!taf_info->super_active) {
			/* new packets arriving in middle of previous scheduling */
			taf_ias_retrig_start(taf_info, 0, NULL);
		}
#endif /* TAF_ENABLE_HIGHPRIO */

#if defined(TAF_DBG) && defined(WLSPP)
		ias_info->debug.peak_unrelinquished = MAX(ias_info->debug.peak_unrelinquished,
				uni_state->debug.unrelinquished);
		ias_info->debug.peak_relinquished = MAX(ias_info->debug.peak_relinquished,
				uni_state->debug.relinquished);
#endif /* defined(TAF_DBG) && defined(WLSPP) */

		taf_ias_unified_completed(taf_info, uni_state);

		ias_info->ncount_flow_last = ias_info->ncount_flow;
		ias_info->ncount_flow_max_last = ias_info->ncount_flow_max;
		ias_info->ncount_flow_active_last = ias_info->ncount_flow_active;
		ias_info->ncount_flow = 0;

		if (taf_info->super_active) {
			WL_TAFT2(taf_info, "super sched: wait %u/%u, cycle now %u; cycle next "
				"%u (%u/%u), ready %u, wait sched %u\n\n",
				uni_state->resched_index[0],
				TAF_UNITS_TO_MICROSEC(uni_state->resched_units[0]),
				uni_state->cycle_now, uni_state->cycle_next,
				uni_state->resched_index[1],
				TAF_UNITS_TO_MICROSEC(uni_state->resched_units[1]),
				uni_state->cycle_ready,
				uni_state->waiting_schedule);
		}

#if TAF_ENABLE_MU_TX
		if (!TAB_ENABLED(taf_info)) {
			bool active_mu = FALSE;
			taf_tech_type_t tech_idx;

			for (tech_idx = TAF_TECH_DL_FIRST_MUMIMO;
				tech_idx <= TAF_TECH_DL_LAST_MUMIMO; tech_idx++) {
				if (uni_state->dl.max_mimo_count[tech_idx]) {
					active_mu = TRUE;
					break;
				}
			}

			if (TAF_IAS_OPT(ias_info, DYN_BARRIER) && TAF_MODE_IS_PERF(taf_info) &&
				active_mu && !ias_info->ncount_ias_flow_active_last &&
				!ias_info->ncount_ias_flow_active) {
				ias_info->barrier = ias_info->dyn_barrier;
			} else {
				ias_info->barrier = ias_info->sta_barrier;
			}
		}
#endif /* TAF_ENABLE_MU_TX */

		ias_info->ncount_ias_flow_active_last = ias_info->ncount_ias_flow_active;
		ias_info->ncount_station_active_last = ias_info->ncount_station_active;

		context->status = TAF_CYCLE_COMPLETE;
		ias_info->ias_state = TAF_IAS_CYCLE_COMPLETE;

		WL_TAFT3(taf_info, "scheduler overhead %uus\n", taf_ias_cpu_overhead(ias_info));
	}

#if TAF_ENABLE_TAB
	if (finished && context->tab &&
		(TAF_STATE_MARKUP_PKTS(taf_info) || uni_state->tab_req ||
		(TAF_STATE_VIRTUAL_PKTS(taf_info) && v2r_pending == 0))) {

		if ((real_release > 0) || uni_state->tab_req) {
			taf_method_info_t *tabrel = taf_get_method_info(taf_info, TAF_IAS_TAB);

			TAF_READY_TO_SCHEDULE_SET(tabrel, TAF_RTS_TID_ALL);

			TAF_OPSTATE_SET(taf_info, TAF_TAB_COMPLETE);
			taf_ias_retrig_start(taf_info, 0, NULL);
			return finished;
		}
	}
#endif /* TAF_ENABLE_TAB */
	return finished;
}

#if TAF_ENABLE_SQS_PULL && TAF_LOGL2
static bool taf_ias_data_block(taf_method_info_t *method)
{
#ifdef TAF_DBG
	wlc_taf_info_t *taf_info = method->taf_info;
	taf_ias_group_info_t* ias_info = TAF_IAS_GROUP_INFO(taf_info);
#endif /* TAF_DBG */

	if (ias_cfg(method).data_block) {
#ifdef TAF_DBG
		if (ias_info->data_block_start == 0) {
			ias_info->data_block_start = TAF_IAS_NOWTIME(method);
			ias_info->data_block_prev_in_transit =
				TXPKTPENDTOT(TAF_WLCT(taf_info));
			WL_TAFM1(method, "exit due to data_block (START)\n");
		}
		if (!TAB_ENABLED(taf_info) && TXPKTPENDTOT(TAF_WLCT(taf_info)) !=
				ias_info->data_block_prev_in_transit) {
			ias_info->data_block_prev_in_transit =
				TXPKTPENDTOT(TAF_WLCT(taf_info));
			WL_TAFM1(method, "exit due to data_block (%uus)\n",
				(TAF_IAS_NOWTIME(method) - ias_info->data_block_start));
		}
#endif /* TAF_DBG */
		/* handle data_block condition during scheduling */
	}
#ifdef TAF_DBG
	else if (ias_info->data_block_start) {
		ias_info->data_block_start = 0;
	}
#endif /* TAF_DBG */
	return FALSE;
}
#endif /* TAF_LOGL2 */

static bool taf_ias_scb_data_block(taf_scb_cubby_t *scb_taf)
{
	taf_method_info_t* method = scb_taf->method;
#if TAF_ENABLE_MLO_V1
	uint8 active_link_bmp = (scb_taf->pending_mlo_link_info.update_pending) ?
		scb_taf->pending_mlo_link_info.active_link_map : scb_taf->active_mlo_link_bmp;
#endif /* TAF_ENABLE_MLO_V1 */

	if ((ias_cfg(method).data_block) &&
		(!TAF_IS_MLO(scb_taf) ||
#if TAF_ENABLE_MLO_V1
		IS_MLO_SINGLE_LINK_MAP(active_link_bmp) ||
#endif /* TAF_ENABLE_MLO_V1 */
		FALSE))
	{
		return TRUE;
	}
	return FALSE;
}

#if TAF_ENABLE_TAB
static void taf_ias_tab_cleanup(wlc_taf_info_t* taf_info, taf_scb_cubby_t *scb_taf,
	int tid, bool l1, bool l2, const char* reason)
{
	taf_traffic_map_t map = TAF_LISTDL(scb_taf).tab;

	/* TODO: UL eventually, this is DL only */
	if (map) {
		int ltid = (tid == ALLPRIO ? 0 : tid);

		WL_TAFC(scb_taf, "cleaning pending tabs (0x%x/0x%x) %s in state %s\n",
			map, scb_taf->info.dontq, reason,
			taf_opstate_name(TAF_OPSTATE_GET(taf_info)));

		for (; map && ltid < NUMPRIO; ltid++) {
			taf_ias_sched_data_t* ias_sched;

			if ((map & (1 << ltid)) && (ias_sched = TAF_IAS_TID_STATE(scb_taf, ltid))) {
				bool tab_is_l2 = ias_sched->tab_config[TAF_TYPE_DL].level2;
				bool tab_is_l1 = !tab_is_l2;

				if ((tab_is_l1 && l1) || (tab_is_l2 && l2)) {

					TAF_CLEAR_DONTQ(scb_taf, ltid);
					ias_sched->tab_config[TAF_TYPE_DL].cancel = 1;

					if (ias_sched->tab_config[TAF_TYPE_DL].paired) {
						taf_ias_tab_mu_clean(scb_taf->method, scb_taf, ltid,
							TAF_TYPE_DL, ias_sched);
					}
				}
			}
			map &= ~(1 << ltid);

			if (tid != ALLPRIO) {
				break;
			}
		}
	}
}

static void taf_ias_tab_cleanup_all(taf_method_info_t* method, const char* reason)
{
	taf_ias_group_info_t* ias_info = TAF_IAS_METHOD_GROUP_INFO(method);
	taf_list_t* list;

	if (ias_info->unified_state.tab_req == 0) {
		return;
	}
	if (method->list == NULL) {
		return;
	}

	list = taf_ias_get_list_head(method);

	while (list) {
		if (TAF_TYPE_IS_DL(list->type)) {
			taf_scb_cubby_t *scb_taf = list->scb_taf;

			taf_ias_tab_cleanup(method->taf_info, scb_taf, ALLPRIO,
				TAF_IS_L1_DATABLOCKED(scb_taf),
				TAF_IS_L2_DATABLOCKED(scb_taf),
				reason);
		}
		list = list->next;
	}
}
#endif /* TAF_ENABLE_TAB */

#if TAF_ENABLE_SQS_PULL
/* this is to PUSH all the virtual packets previously PULLED which have become real;
 * this is a 'hidden' IAS scheduler dedicated to v2r completion processing
 */
static bool BCMFASTPATH taf_ias_markup(wlc_taf_info_t *taf_info, taf_release_context_t *context,
	void *scheduler_context)
{
	taf_method_info_t *method = scheduler_context;
	int tid = context->tid;
	bool v2r_event = (context->tid == TAF_SQS_V2R_COMPLETE_TID);
	uint32 prev_time;
	taf_ias_uni_state_t * uni_state = taf_get_uni_state(taf_info);
	taf_ias_group_info_t* ias_info = TAF_IAS_GROUP_INFO(taf_info);
	taf_scb_cubby_t* scb_taf = v2r_event ? NULL : TAF_GET_CONTEXT_CUBBY(taf_info, context);
#if TAF_ENABLE_TAB
	taf_instance_id_t instance = TAF_SCHEDULER_INSTANCE(context);
#endif

	prev_time = context->now_time;
	TAF_IAS_NOWTIME_SYNC(method, prev_time);

#if TAF_ENABLE_TAB
	switch (TAF_OPSTATE_GET(taf_info)) {
		case TAF_MARKUP_REAL_PACKETS:
			break;

		default:
			WL_TAFERR(TAF_WLCT(taf_info), "bad op_state %s(%d)\n",
				taf_opstate_name(TAF_OPSTATE_GET(taf_info)),
				TAF_OPSTATE_GET(taf_info));
			TAF_ASSERT(0);
	}

	if (instance != TAF_INSTANCE_ID_LOCAL) {
		WL_TAFERR(TAF_WLCT(taf_info), "instance: is not local\n");
		goto markup_end;
	}
#endif /* TAF_ENABLE_TAB */

	ias_info->protected_mode = TRUE;

	if (!context->tab && !TAF_STATE_MARKUP_PKTS(taf_info)) {
		WL_TAFERR(TAF_WLCT(taf_info), "NOT IN MARKUP PHASE\n");
		TAF_ASSERT(0);
		goto markup_end;
	}
	if (!v2r_event && scb_taf == NULL) {
		TAF_ASSERT(0);
		goto markup_end;
	}

	if (!v2r_event && (scb_taf->info.pkt_pull_dequeue[TAF_INSTANCE_ID_LOCAL] == 0)) {
		uint32 tuit;

		tuit = TAF_IAS_TUIT(uni_state, TAF_TYPE_ALL);

		WL_TAFM4(method, MACF" tid %u got no new dequeued "
			"packets (%u) %s\n",
			TAF_ETHERC(scb_taf), tid,
			scb_taf->info.pkt_pull_dequeue[TAF_INSTANCE_ID_LOCAL],
			scb_taf->info.inoperative ? "in PS mode":"- exit");

		if (tuit == 0 && taf_info->total_pull_rqsts[TAF_INSTANCE_ID_LOCAL] == 0) {
			WL_TAFM2(method, "empty trigger with nothing in flight\n");
			taf_ias_retrig_start(taf_info, 0, NULL);
		}
		if (!scb_taf->info.inoperative) {
			goto markup_end;
		}
	}

	if (!v2r_event && !(scb_taf->info.tid_enabled & (1 << tid))) {
		/* this is an assertfail level problem */
		WL_TAFERR(TAF_WLCT(taf_info), "tid %u not enabled (0x%x/0x%x/%u/%u)\n",
			tid, scb_taf->info.tid_enabled,
			scb_taf->info.pkt_pull_map[TAF_INSTANCE_ID_LOCAL],
			scb_taf->info.pkt_pull_dequeue[TAF_INSTANCE_ID_LOCAL],
			scb_taf->info.inoperative);
		TAF_ASSERT(v2r_event || (scb_taf->info.tid_enabled & (1 << tid)));
		goto markup_end;
	}

	if (!v2r_event && (SCB_MARKED_DEL(scb_taf->scb) || SCB_DEL_IN_PROGRESS(scb_taf->scb))) {
		WL_TAFM2(method, MACF" delete%s (mark 0x%x)\n",
			TAF_ETHERC(scb_taf), scb_taf->info.inoperative ? " in PS mode" : "",
		        (scb_taf->scb->mark));
		scb_taf->info.pkt_pull_dequeue[TAF_INSTANCE_ID_LOCAL] = 0;

		goto markup_end;
	}

	context->public.ias.index = ias_info->tag_star_index;

	WL_TAFM4(method, MACF" v2r_event=%d\n", TAF_SAFE_ETHERC(scb_taf), v2r_event);

	if (!v2r_event) {
		taf_ias_sched_data_t* ias_sched = TAF_IAS_TID_STATE(scb_taf, tid);
#if TAF_ENABLE_AGGH
		const bool agg_hold = taf_ias_agghold_is_active(ias_info);
#else
		const bool agg_hold = FALSE;
#endif
		TAF_ASSERT(ias_sched);

		/* new packets arrived and will be enqueued to AMPDU or NAR */
		if (scb_taf->info.linkstate[TAF_SOURCE_AMPDU][tid] == TAF_LINKSTATE_ACTIVE) {
			scb_taf->info.traffic.map[TAF_SOURCE_AMPDU] |= (1 << tid);
			scb_taf->info.traffic.count[TAF_SOURCE_AMPDU][tid] +=
				scb_taf->info.pkt_pull_dequeue[TAF_INSTANCE_ID_LOCAL];

#if TAF_ENABLE_NAR
		} else if (scb_taf->info.linkstate[TAF_SOURCE_NAR][tid] == TAF_LINKSTATE_ACTIVE) {
			scb_taf->info.traffic.map[TAF_SOURCE_NAR] |= (1 << tid);
			scb_taf->info.traffic.count[TAF_SOURCE_NAR][tid] +=
				scb_taf->info.pkt_pull_dequeue[TAF_INSTANCE_ID_LOCAL];
#endif /* TAF_ENABLE_NAR */
		} else {
			WL_TAFERR_DUMP(TAF_WLCT(taf_info), MACF" tid %u no active linkstate "
				"(%u, 0x%x, 0x%x)%s\n",
				TAF_ETHERC(scb_taf), tid,
				scb_taf->info.pkt_pull[TAF_INSTANCE_ID_LOCAL].request[tid],
				scb_taf->info.pkt_pull_map[TAF_INSTANCE_ID_LOCAL],
				scb_taf->info.tid_enabled,
				scb_taf->info.inoperative ? " PS" : "");

			if ((scb_taf->info.pkt_pull_dequeue[TAF_INSTANCE_ID_LOCAL] != 0) ||
				(scb_taf->info.pkt_pull[TAF_INSTANCE_ID_LOCAL].request[tid] > 0) ||
				(scb_taf->info.pkt_pull_map[TAF_INSTANCE_ID_LOCAL] & (1 << tid)) ||
				!scb_taf->info.inoperative) {

				TAF_ASSERT(0);
			}
			goto markup_end;
		}
		scb_taf->info.traffic.available[TAF_TRAFFIC_LEVEL1][TAF_TYPE_DL] |= (1 << tid);

		if (!taf_ias_scb_data_block(scb_taf) && !agg_hold && !taf_info->scheduler_inhibit &&
#if TAF_ENABLE_SQS_PULL && defined(WLSPP)
			!(scb_taf->info.relinquished[TAF_INSTANCE_ID_LOCAL] & (1 << tid)) &&
#endif
			!ias_sched->release_config[TAF_TYPE_DL].completed &&
			!TAF_IS_SUSPENDED(scb_taf, tid, TAF_TYPE_DL)) {

#ifdef WLSPP
			scb_taf->info.last_pkt_pull_dequeue[TAF_INSTANCE_ID_LOCAL] =
				scb_taf->info.pkt_pull_dequeue[TAF_INSTANCE_ID_LOCAL];
#endif

			if (scb_taf->info.inoperative) {
				/* unsolicited ps poll */
				scb_taf->info.tech_type[TAF_TYPE_DL][tid] = TAF_TECH_DL_SU;

				if (!(scb_taf->info.scb_stats.global.rdata.ratespec_mask &
					(1 << TAF_RSPEC_SU_DL))) {

					taf_ias_rate_to_units(taf_info, scb_taf,
						TAF_TECH_DL_SU_MASK);
				}
			}
			taf_ias_sched_send(method, scb_taf, tid, uni_state,
				ias_sched, context,
				TAF_SCHEDULE_REAL_PACKETS, TAF_TYPE_DL, agg_hold);

			taf_ias_sched_update(scb_taf->method, TAF_SCHEDULE_REAL_PACKETS,
				scb_taf, tid, uni_state, context, TAF_TYPE_DL);
		} else {
#ifdef TAF_DBG
			taf_inhibit_dump(TAF_WLCT(taf_info), &taf_info->trace);
#endif
			WL_TAFM2(method, MACF" tid %u release withheld (%d/%d/%d/"
#if TAF_ENABLE_SQS_PULL && defined(WLSPP)
				"%d/"
#endif
				"%d/%d)\n",
				TAF_ETHERC(scb_taf), tid,
				taf_ias_data_block(method), agg_hold, taf_info->scheduler_inhibit,
#if TAF_ENABLE_SQS_PULL && defined(WLSPP)
				(scb_taf->info.relinquished[TAF_INSTANCE_ID_LOCAL] &
				(1 << tid)) >> tid,
#endif
				ias_sched->release_config[TAF_TYPE_DL].completed,
				TAF_IS_SUSPENDED(scb_taf, tid, TAF_TYPE_DL));

			ias_sched->release_config[TAF_TYPE_DL].completed = 1;
		}

		if (!ias_sched->release_config[TAF_TYPE_DL].done) {
#ifdef WLSPP
			scb_taf->info.last_pkt_pull_dequeue[TAF_INSTANCE_ID_LOCAL] = 0;
#endif
		}
		scb_taf->info.pkt_pull_dequeue[TAF_INSTANCE_ID_LOCAL] = 0;

		if ((scb_taf->info.pkt_pull_map[TAF_INSTANCE_ID_LOCAL] & (1 << tid)) == 0) {
			/* reset release limit tracking after pull cycle has completed */
			ias_sched->release_config[TAF_TYPE_DL].units = 0;
		}
		WL_TAFM3(method, "total_pull_rqsts %u\n",
			taf_info->total_pull_rqsts[TAF_INSTANCE_ID_LOCAL]);
	} else {
		WL_TAFM3(method, "v2r completion\n");
	}

markup_end:
	context->now_time = taf_timestamp(taf_info);
	TAF_IAS_NOWTIME_SYNC(method, context->now_time);

	ias_info->protected_mode = FALSE;
	ias_info->cpu_time += (context->now_time - prev_time);

	if (wlc_taf_marked_up(taf_info)) {
		return taf_ias_completed(method, context, uni_state, TRUE);
	}

	return TRUE;
}
#endif /* TAF_ENABLE_SQS_PULL */

static bool BCMFASTPATH
taf_ias_group_process(taf_ias_group_info_t* ias_info, taf_ias_uni_state_t *uni_state,
	taf_scheduler_kind scheduler, taf_release_context_t *context)
{
	wlc_taf_info_t* taf_info = ias_info->taf_info;

	taf_retrig_stop(taf_info);
	ias_info->retrig_resch = FALSE;
	ias_info->retrig_resch_wait_widx = FALSE;

	TAF_ASSERT(TAF_SCHEDULER_INSTANCE(context) == TAF_INSTANCE_ID_LOCAL);

	ias_info->sched_active = 0;

#if TAF_ENABLE_TAB
	uni_state->tab_req = 0;

	if (TAB_ENABLED(taf_info) && TAF_STATE_IN_RESET(taf_info)) {
		TAF_OPSTATE_SET(taf_info, TAF_SCHEDULE_VIRTUAL_PACKETS);
	}
#endif

#if TAF_ENABLE_SQS_PULL
	uni_state->vpull_is_blocked = TAF_STATE_VIRTUAL_PKTS(taf_info) && // TODO: instance
		wlc_sqs_vphase_is_blocked(TAF_WLCT(taf_info));

	if (uni_state->vpull_is_blocked) {
		WL_TAFI1(ias_info, "vpull is blocked\n");
	}
#endif

	if (ias_info->last_retrig_resch_endtime != 0) {
		uint32 elapsed =
			TAF_IAS_INFO_NOWTIME(ias_info) - ias_info->last_retrig_resch_endtime;

		if (elapsed < TAF_TIMER_WRAP_LIMIT) {
			ias_info->last_retrig_resch_endtime = 0;
		}
	}
	return TRUE;
}

/* Update the solo_release flag based on */
static void BCMFASTPATH
taf_ias_update_solo_release(wlc_taf_info_t *taf_info, taf_ias_group_info_t *ias_info,
		taf_ias_uni_state_t *uni_state)
{

	if (ias_info->ncount_flow_max_last < TAF_IAS_NCOUNT_SMALL) {

		/* prevent mathematical issues due to traffic start / initial condtions */

		uni_state->solo_release = FALSE;

	} else if (TAF_IAS_OPT(ias_info, SOLO_RELEASE)) {

		uint32 threshold = ias_info->ncount_flow_last;
		uint32 delta = threshold >> 3;
		uint32 flows = ias_info->ncount_flow_active_last > 2 ?
			ias_info->ncount_flow_active_last - 1 : 1;

		if (uni_state->solo_release) {
			/* hysteresis for entering and staying in solo scheduling */
			delta += threshold >> 4;
		}
		if (flows > 1) {
			/* as number of flows goes up, rapidly increase threshold for
			 * solo scheduling
			 */
			threshold -= delta / (flows * (flows - 1));
		} else {
			threshold -= delta;
		}

		if (ias_info->ncount_flow_max_last > threshold) {
			WL_TAFT2(taf_info, "solo traffic flow %s (%u, %u, %u)\n",
				uni_state->solo_release ? "continue" : "detected",
				ias_info->ncount_flow_active_last,
				ias_info->ncount_flow_max_last, ias_info->ncount_flow_last);

			uni_state->solo_release = TRUE;

		} else {
			if (ias_info->unified_state.solo_release) {
				WL_TAFT2(taf_info, "cancel solo traffic mode (%u, %u, %u)\n",
					ias_info->ncount_flow_active_last,
					ias_info->ncount_flow_max_last,
					ias_info->ncount_flow_last);
			}
			uni_state->solo_release = FALSE;
		}
	} else {
		uni_state->solo_release = FALSE;
	}

	ias_info->ncount_flow_max = 0;
	ias_info->ncount_flow_active = 0;
	ias_info->ncount_ias_flow_active = 0;
}

static bool BCMFASTPATH
taf_ias_schedule(wlc_taf_info_t *taf_info, taf_release_context_t *context,
	void *scheduler_context)
{
	taf_method_info_t *method = scheduler_context;
	bool finished = FALSE;
	taf_ias_group_info_t* ias_info;
	taf_ias_uni_state_t *uni_state = taf_get_uni_state(taf_info);
	uint32 prev_time;
	uint32 prev_est_units;
	uint32 now_est_units;
	uint32 real_release;
	taf_list_type_t type;

	WL_TAFM4(method, "op_state[%u] = %s\n",
		TAF_SCHEDULER_INSTANCE(context),
		taf_opstate_name(TAF_OPSTATE_GETI(method->taf_info,
			TAF_SCHEDULER_INSTANCE(context))));

	prev_time = context->now_time;
	TAF_IAS_NOWTIME_SYNC(method, prev_time);

#if TAF_ENABLE_TAB
	switch (TAF_OPSTATE_GETI(taf_info, TAF_SCHEDULER_INSTANCE(context))) {
		case TAF_STATE_RESET:
			uni_state->cur_trigger = uni_state->trigger;
			break;

#if TAF_ENABLE_SQS_PULL
		case TAF_SCHEDULE_VIRTUAL_PACKETS:
			break;
#endif
		default:
			WL_TAFERR(TAF_WLCT(taf_info), "bad op_state[%u] %s(%d)\n",
				TAF_SCHEDULER_INSTANCE(context),
				taf_opstate_name(TAF_OPSTATE_GETI(taf_info,
					TAF_SCHEDULER_INSTANCE(context))),
				TAF_OPSTATE_GETI(taf_info, TAF_SCHEDULER_INSTANCE(context)));
			TAF_ASSERT(0);
	}
#endif /* TAF_ENABLE_TAB */

	if (!ias_cfg(method).tid_active) {
		if (method->type != LAST_IAS_SCHEDULER) {
			WL_TAFM4(method, "not active\n");
			return FALSE;
		} else {
			ias_info = TAF_IAS_GROUP_INFO(taf_info);
			goto ias_exit;
		}
	}

#if TAF_ENABLE_SQS_PULL
	if (!context->tab) {
		TAF_ASSERT(TAF_OPSTATE_GETI(taf_info, TAF_SCHEDULER_INSTANCE(context)) !=
			TAF_MARKUP_REAL_PACKETS);
	}
#endif /* TAF_ENABLE_SQS_PULL */

	ias_cfg(method).scheduled = 0;

	ias_info = TAF_IAS_GROUP_INFO(taf_info);
	uni_state = taf_get_uni_state(taf_info);
	uni_state->was_reset = 0;
	uni_state->bw = context->bw;

	TAF_IAS_DEBUG_DUMP_OUTSTANDING_UNITS(taf_info, uni_state, ias_info->tag_star_index);

#if TAF_ENABLE_HIGHPRIO
	if (TAF_HPPONLY(uni_state)) {
		WL_TAFM1(method, "HPP only (widx = %u)\n", ias_info->tag_star_index);
	}
#endif
	TAF_ASSERT(uni_state->bw >= TAF_BW_20MHZ && uni_state->bw <= TAF_MAX_BW_IDX);

#if TAF_ENABLE_UL
	if (TAF_IAS_OPT(ias_info, DEFER_UL) && (ias_info->ias_state == TAF_IAS_CYCLE_COMPLETE) &&
		!TAF_HPPONLY(uni_state) &&
		(uni_state->trigger != TAF_TRIGGER_DEFER) &&
		(uni_state->trigger != TAF_TRIGGER_STAR_THRESHOLD) &&
		(uni_state->trigger != TAF_TRIGGER_IMMEDIATE_SUPER_RESCHED) &&
		(TAF_IAS_TUIT(uni_state, TAF_TYPE_DL) == 0) &&
		(TAF_IAS_TUIT(uni_state, TAF_TYPE_UL) != 0)) {

		WL_TAFM2(method, "defer%s scheduling with %u units in transit (%u)\n",
			TAF_TYPE(TAF_TYPE_UL), TAF_IAS_TUIT(uni_state, TAF_TYPE_UL),
			uni_state->trigger);

		ias_info->resync.set[TAF_TYPE_UL] = TRUE;
		TAF_SET_UNI_TRIGGER_CAUSE(taf_info, uni_state, TAF_TRIGGER_DEFER);
	}
#endif /* TAF_ENABLE_UL */

	for (type = TAF_TYPE_DL; type < TAF_NUM_LIST_TYPES; type ++) {
		if (ias_info->resync.set[type] &&
#if TAF_ENABLE_UL
			(TAF_TYPE_IS_DL(type) ||
			(ULTRIGPENDTOT(TAF_WLCT(taf_info)) == 0)) &&
#endif
			(TAF_IAS_TUIT(uni_state, type) == 0)) {

			ias_info->resync.set[type] = FALSE;

			if (ias_info->resync_start[type] != 0) {
				WL_TAFT2(taf_info, "resync%s duration %uus\n", TAF_TYPE(type),
					context->now_time - ias_info->resync_start[type]);

				ias_info->debug.resync_time[type] +=
					context->now_time - ias_info->resync_start[type];
				ias_info->resync_start[type] = 0;
				ias_info->debug.resync_end[type]++;
			}
		}
		if (ias_info->resync.set[type] && ias_info->resync_start[type] == 0) {
			ias_info->debug.resync_req[type]++;
			ias_info->resync_start[type] = context->now_time;

			WL_TAFT2(taf_info, "resync%s scheduling with %u units in transit\n",
				TAF_TYPE(type), TAF_IAS_TUIT(uni_state, type));

			if (TAF_IAS_OPT(ias_info, RETRIGGER)) {
				/* safety net waiting for traffic to clear */
				taf_ias_retrig_start(taf_info, 100*1000, NULL);
			}
		}
	}

	if (!TAB_ENABLED(taf_info) && TAF_IAS_OPT(ias_info, DEFER_SUPER) &&
		(ias_info->ias_state == TAF_IAS_CYCLE_COMPLETE) &&
		(uni_state->cycle_now == 1) && (uni_state->cycle_next == 1) &&
		!TAF_HPPONLY(uni_state) &&
		(uni_state->trigger != TAF_TRIGGER_IMMEDIATE_SUPER_RESCHED) &&
		(TAF_IAS_TUIT(uni_state, TAF_TYPE_ALL) > 0)) {

		uint32 prev_rel = context->now_time - ias_info->data.prev_release_time;
		uint32 min_interval =
			uni_state->high[IAS_INDEXM(method)] - uni_state->low[IAS_INDEXM(method)];

		if (prev_rel < min_interval) {
			WL_TAFM2(method, "defer super-scheduler, insufficient interval (%u/%u), "
				"tuit %u\n",
				prev_rel, min_interval, TAF_IAS_TUIT(uni_state, TAF_TYPE_ALL));

			TAF_SET_UNI_TRIGGER_CAUSE(taf_info, uni_state, TAF_TRIGGER_DEFER);

			if (TAF_IAS_OPT(ias_info, RETRIGGER)) {
				taf_ias_retrig_start(taf_info, (min_interval - prev_rel), NULL);
			}
			goto ias_finish;
		}
	}

	WL_TAFM3(method, "start, ias complete %d\n",
		(ias_info->ias_state == TAF_IAS_CYCLE_COMPLETE));

	if ((TAF_SCHEDULER_INSTANCE(context) == TAF_INSTANCE_ID_LOCAL) &&
		(ias_info->ias_state == TAF_IAS_CYCLE_COMPLETE ||
		ias_info->ias_state == TAF_IAS_CYCLE_RESET)) {

		ias_info->ias_state = TAF_IAS_CYCLE_START;

		if (!taf_ias_group_process(ias_info, uni_state, method->type, context)) {
			goto ias_finish;
		}
		ias_info->protected_mode = TRUE;
	}

	if (ias_info->sched_start == 0) {
		uint32 elapsed = context->now_time - ias_info->data.sched_duration_timestamp;
		uint32 coeff;
		int32 time_correction = 0;
		uint32 freq;

		coeff = taf_ias_decay_score(TAF_STATS_MAX_VAL, taf_ias_coeff_p(method), elapsed,
			&time_correction);

		if (coeff < TAF_STATS_MAX_VAL) {
			ias_info->data.sched_duration_timestamp =
				context->now_time - time_correction;

			TAF_IAS_DECAY_STATS(coeff, ias_info->data.sched_duration);
			TAF_IAS_DECAY_STATS(coeff, ias_info->data.sched_count);
			TAF_IAS_DECAY_STATS(coeff, ias_info->data.release_duration);
		}
		ias_info->sched_start = context->now_time;

		taf_ias_update_solo_release(taf_info, ias_info, uni_state);

		freq = taf_ias_sched_freq(ias_info);

		ias_info->throttle = (uni_state->trigger != TAF_TRIGGER_IMMEDIATE_SUPER_RESCHED) &&
			((ias_info->freq_limit > 0) && (freq >= ias_info->freq_limit)) &&
			!TAF_HPPONLY(uni_state);

		WL_TAFT2(taf_info, "release freq %u, sched rel dur %uus\n", freq,
			TAF_UNITS_TO_MICROSEC(taf_ias_rel_duration(ias_info)));

	}

	if (ias_info->throttle) {
		if ((ias_info->freq_limit > 0) && TAF_IAS_OPT(ias_info, RETRIGGER) &&
			(taf_ias_retrig_start(taf_info, (1000000 / ias_info->freq_limit), NULL)) ==
			BCME_OK) {
			/* do nothing */

		} else if (TAF_IAS_TUIT(uni_state, TAF_TYPE_ALL) == 0) {
			ias_info->throttle = FALSE;
		}
	}
	if (ias_info->throttle) {
		WL_TAFT1(taf_info, "throttle\n");
		goto ias_finish;
	}

	ias_cfg(method).sched_active = 0;
	method->counter++;

	real_release = TAF_IAS_REAL(uni_state, TAF_TYPE_ALL);
	prev_est_units = TAF_IAS_EST_UNITS(uni_state, TAF_TYPE_ALL, TAF_TRAFFIC_LEVEL1);

	if (TAF_IAS_TOTAL_RELUNITS(uni_state) > 0) {
		context->state[TAF_SCHED_INDEX(method->type)] |= (1 << TAF_STATE_HIGHER_PEND);
	}

#if TAF_ENABLE_MLO_V1
	if (!TAB_ENABLED(method->taf_info) && TAF_IS_MLO_V1_MAP(method->taf_info)) {
		uni_state->mlo_window_bmp = method->taf_info->active_mlo_link_bmp;
		expl_memset(&uni_state->mlo, 0, sizeof(uni_state->mlo));
		uni_state->mlo.reference_link = MLO_INVALID_LINKID;
	}
#endif /* TAF_ENABLE_MLO_V1 */

	taf_ias_prepare_list(method);

	now_est_units = TAF_IAS_EST_UNITS(uni_state, TAF_TYPE_ALL, TAF_TRAFFIC_LEVEL1);

	if (now_est_units > prev_est_units) {
		uint32 new_traffic = now_est_units - prev_est_units;

		WL_TAFM3(method, "est new units %u (total in transit %u, total released %u)\n",
			new_traffic, TAF_IAS_TUIT(uni_state, TAF_TYPE_ALL), real_release);

#if TAF_ENABLE_AGGH
		if ((TAF_IAS_TOTAL_RELUNITS(uni_state) == 0) && (ias_info->agg_hold > 0)) {
			if ((new_traffic < ias_info->agg_hold_threshold) &&
				!TAF_HPPONLY(uni_state)) {

				if (!taf_ias_agghold_was_active(ias_info) &&
						!taf_ias_agghold_is_active(ias_info)) {

					taf_ias_agghold_start(taf_info, ias_info->agg_hold,
						context->now_time);
				}
#if !TAF_ENABLE_SQS_PULL
				if (taf_ias_agghold_is_active(ias_info)) {
					ias_cfg(method).sched_active = 0;
					WL_TAFM2(method, "aggregation hold active\n");
				}
#endif /* !TAF_ENABLE_SQS_PULL */
			} else {
				if (taf_ias_agghold_is_active(ias_info)) {
					WL_TAFM1(method, "enough traffic to end agg_hold\n");
					taf_ias_agghold_stop(taf_info, ias_info, context->now_time);
					taf_ias_agghold_clear(ias_info);
				}
			}
		}
#else
		BCM_REFERENCE(new_traffic);
#endif /* TAF_ENABLE_AGGH */
	}

	if ((ias_info->tag_star_index == ias_info->prev_tag_star_index) &&
		(uni_state->trigger != TAF_TRIGGER_STAR_THRESHOLD) &&
#if TAF_ENABLE_HIGHPRIO
		(uni_state->trigger != TAF_TRIGGER_HPPONLY) &&	// no increment for hpp packets
		(TAF_GET_CUR_MODE(taf_info) != TAF_MODE_LAT) &&	// no increment if in latency mode
#endif
		(real_release == 0) &&
		(now_est_units > TAF_MICROSEC_TO_UNITS(uni_state->low[IAS_INDEXM(method)]))) {

		expl_memset(&uni_state->total_sched_units, 0, sizeof(uni_state->total_sched_units));
#if TAF_ENABLE_HIGHPRIO
		expl_memset(&uni_state->hpp.total_sched_units, 0,
		       sizeof(uni_state->hpp.total_sched_units));
#endif
		taf_ias_window_advance(method, uni_state);

		WL_TAFM1(method,
			"ias state %u trigger %u incremented tag index %u --> %u (%u, %u)\n",
			ias_info->ias_state, uni_state->trigger,
			ias_info->prev_tag_star_index, ias_info->tag_star_index, now_est_units,
			TAF_MICROSEC_TO_UNITS(uni_state->low[IAS_INDEXM(method)]));
	}

	if (now_est_units < TAF_MICROSEC_TO_UNITS(uni_state->low[IAS_INDEXM(method)])) {
		uni_state->under_scheduled = TRUE;
		uni_state->free_release =
			(TAF_HPPONLY(uni_state) ||
			(uni_state->trigger != TAF_TRIGGER_STAR_THRESHOLD)) &&
			TAF_IAS_OPT(ias_info, FREE_RELEASE);
		if (uni_state->free_release) {
			WL_TAFM2(method, "free release\n");
		}
	} else {
		uni_state->free_release = TAF_HPPONLY(uni_state);
		uni_state->under_scheduled = FALSE;
		WL_TAFM4(method, "%sfree release %u, %u, %u\n",
			uni_state->free_release ? "no " : "",
			TAF_IAS_EST_UNITS(uni_state, TAF_TYPE_ALL, TAF_TRAFFIC_LEVEL1),
			TAF_MICROSEC_TO_UNITS(uni_state->low[IAS_INDEXM(method)]),
			uni_state->trigger);
	}

	if (uni_state->trigger == TAF_TRIGGER_STAR_THRESHOLD) {
		ias_info->under_subscribed = FALSE;
	} else {
		ias_info->under_subscribed = uni_state->under_scheduled;
	}

	if (ias_info->under_subscribed) {
		ias_info->over_subscribed = FALSE;
		ias_info->last_under_scheduled = TAF_IAS_INFO_NOWTIME(ias_info);
	}

	if (ias_info->last_under_scheduled) {
		uint32 elapsed = TAF_IAS_INFO_NOWTIME(ias_info) - ias_info->last_under_scheduled;

		if (elapsed > TAF_IAS_HISTORY) {
			ias_info->over_subscribed = TRUE;
		}
	} else {
		ias_info->over_subscribed = TRUE;
	}

#if TAF_ENABLE_TAB
	if (context->tab) {
		context->public.how = TAF_RELEASE_LIKE_IAS_TAB;
	} else
#endif
	{
		context->public.how = TAF_RELEASE_LIKE_IAS;
	}

	context->public.ias.index = ias_info->tag_star_index;
	taf_ias_reset_window_state(method, uni_state);

	if (ias_cfg(method).sched_active) {
		ias_info->sched_active |= ias_cfg(method).sched_active;
		finished = taf_ias_schedule_all(method, uni_state, context);
	}

ias_finish:
	taf_ias_list_completed(method);

ias_exit:
	context->now_time = taf_timestamp(taf_info);
	TAF_IAS_NOWTIME_SYNC(method, context->now_time);

	ias_info->cpu_time += (context->now_time - prev_time);
	return taf_ias_completed(method, context, uni_state, finished);
}

static int BCMATTACHFN(taf_ias_method_detach)(void* context)
{
	taf_ias_container_t* container = context;
	taf_method_info_t* method = container ? &container->method : NULL;

	TAF_ASSERT((void*)method == (void*)container);

	if (container) {
		wlc_taf_info_t* taf_info = method->taf_info;

		TAF_ASSERT(taf_info->group_use_count[method->group] > 0);
		taf_info->group_use_count[method->group]--;

		if (taf_info->group_use_count[method->group] == 0) {
			taf_ias_group_info_t* ias_info = TAF_IAS_GROUP_INFO(taf_info);

			if (ias_info) {
#if TAF_ENABLE_AGGH
				if (ias_info->agg_hold_timer) {
					timer_destroy(ias_info->agg_hold_timer);
				}
#endif
				MFREE(TAF_WLCT(taf_info)->pub->osh, ias_info, sizeof(*ias_info));
			}
			taf_info->group_context[method->group] = NULL;
		}
		MFREE(TAF_WLCT(taf_info)->pub->osh, container, sizeof(*container));
	} else {
		TAF_ASSERT(0);
	}
	return BCME_OK;
}

static int taf_ias_watchdog(void* handle)
{
	taf_method_info_t* method = handle;
	wlc_taf_info_t* taf_info = method->taf_info;
	taf_ias_group_info_t* ias_info = TAF_IAS_GROUP_INFO(taf_info);
#ifdef TAF_DEBUG_VERBOSE
	bool do_dump = FALSE;
#endif
	wlc_info_t *wlc = TAF_WLCT(taf_info);
	taf_ias_uni_state_t* uni_state = taf_get_uni_state(taf_info);
	uint32 tuit, now_time;

	BCM_REFERENCE(ias_info);

#if TAF_ENABLE_SQS_PULL
	TAF_ASSERT(method->type != TAF_VIRTUAL_MARKUP);
#endif
#if TAF_ENABLE_TAB
	TAF_ASSERT(method->type != TAF_IAS_TAB);
#endif
	TAF_ASSERT(!ias_info->protected_mode);
	ias_info->protected_mode = FALSE;

	if (method->list == NULL && method->active_list == NULL) {
		ias_cfg(method).tid_active = 0;
		WL_TAFM4(method, "no links active\n");
		return BCME_OK;
	}
	now_time = taf_timestamp(taf_info);
	TAF_IAS_NOWTIME_SYNC(method, now_time);

#ifdef TAF_DEBUG_VERBOSE
	if (ias_info->debug.barrier_start != 0) {
		int8 last_sched = uni_state->prev_resched_index - (ias_info->barrier - 1);
		uint32 elapsed;
#if !TAF_LOGL1
		BCM_REFERENCE(elapsed);
#endif

		if (last_sched < 0) {
			last_sched += TAF_MAX_NUM_WINDOWS;
		}
		TAF_IAS_NOWTIME_SYNC(method, now_time);

		elapsed = now_time - ias_info->debug.barrier_start;

		WL_TAFM1(method, "waiting barrier (prev window %d, current delay %uus)\n",
			last_sched, elapsed);
	}
#endif /* TAF_DEBUG_VERBOSE */

	if (!wlc_taf_scheduler_blocked(taf_info)) {
		taf_traffic_map_t enabled = 0;
		taf_list_t* list = taf_ias_get_list_head(method);
		int tid;

#if TAF_ENABLE_MU_BOOST
		memcpy(&uni_state->dl.max_mimo_count, &uni_state->dl.last_active_mimo_count,
		       sizeof(uni_state->dl.max_mimo_count));
#endif
		while (list) {
			taf_scb_cubby_t *scb_taf;

			scb_taf = list->scb_taf;
			enabled |= scb_taf->info.tid_enabled;

			for (tid = 0; scb_taf->info.tid_enabled && tid < NUMPRIO; tid++) {
				taf_ias_sched_data_t *ias_sched;

				if (!(scb_taf->info.tid_enabled & (1 << tid)) ||
					!(ias_sched = TAF_IAS_TID_STATE(scb_taf, tid))) {
					continue;
				}

				if (TAF_TYPE_IS_DL(list->type)) {
					taf_ias_decay_dl_stats(&ias_sched->rel_stats,
						taf_ias_coeff_p(method), now_time,
						TAF_IS_MAP_MLO(scb_taf));
					taf_ias_decay_sch_stats(TAF_SCH_SCB_STATS(scb_taf),
						taf_ias_coeff_p(method), now_time);
#if TAF_ENABLE_RX_MON
					taf_ias_decay_rx_stats(&ias_sched->rel_stats,
						TAF_IAS_SCB_RX_STATS(scb_taf),
						taf_ias_coeff_p(method),
						tid, now_time, FALSE);
#endif
				}
#if TAF_ENABLE_UL
				else if (TAF_TYPE_IS_UL(list->type)) {
					taf_ias_ul_decay_stats(&ias_sched->rel_stats,
						taf_ias_coeff_p(method), now_time);
				}
#endif /* TAF_ENABLE_UL */
			}
			list = list->next;
		}
		if (ias_cfg(method).tid_active != enabled) {
			WL_TAFM1(method, "current enable 0x%x, checked enable 0x%x\n",
				ias_cfg(method).tid_active, enabled);
			ias_cfg(method).tid_active = enabled;
		}
	}

	if (TXPKTPENDTOT(wlc)) {
		/* if not idle, just exit this housekeeping now */
		return BCME_OK;
	}

	/* Check for active transmission from AMPDU/NAR paths */
#if TAF_ENABLE_NAR
	if (wlc_nar_tx_in_tansit(wlc->nar_handle)) {
		return BCME_OK;
	}
#endif

	if (wlc_ampdu_tx_intransit_get(wlc)) {
		return BCME_OK;
	}

#if TAF_ENABLE_UL
	if (ULTRIGPENDTOT(wlc)) {
		/* if not idle, just exit this housekeeping now */
		return BCME_OK;
	}
#endif /* TAF_ENABLE_UL */

	tuit = TAF_IAS_TUIT(uni_state, TAF_TYPE_ALL);

#if TAF_ENABLE_DELEGATE
	if (TAB_ENABLED(taf_info)) {
		/* NB TYPE_UL not handled currently */
		if (tuit < uni_state->remote_units_in_transit[TAF_TYPE_DL]) {
			WL_TAFERR_DUMP(TAF_WLCT(taf_info), "tuit %u < remote tuit %u\n",
				tuit, uni_state->remote_units_in_transit[TAF_TYPE_DL]);
		}

		if (tuit > uni_state->remote_units_in_transit[TAF_TYPE_DL]) {
			tuit -= uni_state->remote_units_in_transit[TAF_TYPE_DL];
		} else {
			tuit = 0;
		}
	}
#endif

	/* total packets pending is zero (as watchdog exits earlier if not) */
	if (tuit > 0) {
		WL_TAFERR(wlc, "(%x) "
#if TAF_ENABLE_DELEGATE
			"[remote %u], local "
#endif
#if TAF_ENABLE_UL
			"%u + %u = "
#endif
			"%u units in transit (expect 0)\n",
			taf_info->scheduler_index,
#if TAF_ENABLE_DELEGATE
			uni_state->remote_units_in_transit[TAF_TYPE_DL],
#endif
#if TAF_ENABLE_UL
			TAF_IAS_TUIT(uni_state, TAF_TYPE_DL), TAF_IAS_TUIT(uni_state, TAF_TYPE_UL),
#endif
			tuit);
#ifdef TAF_DEBUG_VERBOSE
		do_dump  = TRUE;
#endif
		if (!TAB_ENABLED(taf_info)) {
			taf_ias_unified_reset(method);
		}
	}

#if TAF_ENABLE_HIGHPRIO
	tuit = TAF_IAS_PRIO_TUIT(uni_state, TAF_TYPE_ALL);

#if TAF_ENABLE_DELEGATE
	if (TAB_ENABLED(taf_info)) {
		/* NB TYPE_UL not handled currently */
		if (tuit < uni_state->remote_hpp_units_in_transit[TAF_TYPE_DL]) {
			WL_TAFERR_DUMP(TAF_WLCT(taf_info), "tuit %u < remote hpp tuit %u\n",
				tuit, uni_state->remote_hpp_units_in_transit[TAF_TYPE_DL]);
		}

		if (tuit > uni_state->remote_hpp_units_in_transit[TAF_TYPE_DL]) {
			tuit -= uni_state->remote_hpp_units_in_transit[TAF_TYPE_DL];
		} else {
			tuit = 0;
		}
	}
#endif

	/* total packets pending is zero (as watchdog exits earlier if not) */
	if (tuit > 0) {
		WL_TAFERR(wlc, "(%x) "
#if TAF_ENABLE_DELEGATE
			"[remote %u], local "
#endif
#if TAF_ENABLE_UL
			"%u + %u = "
#endif
			"%u hpp units in transit (expect 0)\n",
			taf_info->scheduler_index,
#if TAF_ENABLE_DELEGATE
			uni_state->remote_hpp_units_in_transit[TAF_TYPE_DL],
#endif
#if TAF_ENABLE_UL
			TAF_IAS_PRIO_TUIT(uni_state, TAF_TYPE_DL),
			TAF_IAS_PRIO_TUIT(uni_state, TAF_TYPE_UL),
#endif
			tuit);
#ifdef TAF_DEBUG_VERBOSE
		do_dump  = TRUE;
#endif
		taf_ias_unified_reset(method);
	}
#endif /* TAF_ENABLE_HIGHPRIO */

	if (TAF_READY_TO_SCHEDULE(method) == 0) {
		WL_TAFERR(wlc, "(%x) (%s) not ready to schedule (%x)\n",
			taf_info->scheduler_index, TAF_SCHED_NAME(method),
			ias_cfg(method).tid_active);
#ifdef TAF_DEBUG_VERBOSE
		do_dump  = TRUE;
#endif
	}

#ifdef TAF_DEBUG_VERBOSE
	if (do_dump && !TAB_ENABLED(taf_info)) {
		wlc_taf_memtrace_dump(taf_info);
	}
#endif /* TAF_DEBUG_VERBOSE */

	return BCME_OK;
}

#if TAF_ENABLE_TAB
static bool BCMFASTPATH
taf_ias_tab_schedule(wlc_taf_info_t *taf_info, taf_release_context_t *context,
	void *scheduler_context)
{
	taf_method_info_t *method = scheduler_context;
	taf_ias_uni_state_t* uni_state = taf_method_get_uni_state(method);
	taf_ias_group_info_t* ias_info = TAF_IAS_GROUP_INFO(taf_info);

	TAF_ASSERT(TAF_SCHEDULER_INSTANCE(context) == TAF_INSTANCE_ID_LOCAL);
	TAF_ASSERT(TAF_OPSTATE_GET(taf_info) == TAF_TAB_COMPLETE);

	WL_TAFM2(method,
		"op_state %s\n",
		taf_opstate_name(TAF_OPSTATE_GETI(taf_info, TAF_SCHEDULER_INSTANCE(context))));

	taf_ias_tab_release(taf_info, context);

	if (context->tab_count != uni_state->tab_req) {
		WL_TAFERR_DUMP(TAF_WLCT(taf_info), "tab count mismatch %u / %u\n",
			context->tab_count, uni_state->tab_req);
	}

	uni_state->tab_req = 0;

	TAF_OPSTATE_SET(taf_info, TAF_STATE_RESET);

	TAF_READY_TO_SCHEDULE_CLEAR(method);

#if TAF_ENABLE_HIGHPRIO
	if (uni_state->hpp_available) {
		taf_retrig_start(taf_info, TAF_TIME_LOWLAT_HIGH_DEFAULT, NULL);
	} else
#endif
	{
		if (!ias_info->over_subscribed) {
			taf_ias_retrig_start(taf_info, -1, NULL);
		} else if (TAF_IAS_OPT(ias_info, RETRIG_RESCH)) {
			taf_ias_self_trigger(ias_info, context, uni_state);
		}
	}

	return TRUE;
}

static int32 taf_ias_tab_schedstate(void * handle, taf_scb_cubby_t * scb_taf, int tid, int count,
	taf_source_type_t s_idx, taf_sched_state_t state)
{
	taf_method_info_t* method = handle;

	switch (state) {
		case TAF_SCHED_STATE_DATA_BLOCK_FIFO:
			ias_cfg(method).data_block = count ? TRUE : FALSE;
			WL_TAFM1(method, "data block %u\n", ias_cfg(method).data_block);
			break;

		case TAF_SCHED_STATE_RESET:
			WL_TAFM1(method, "RESET\n");
			TAF_READY_TO_SCHEDULE_CLEAR(method);
			break;

		default:
			break;
	}
	return BCME_OK;
}
#endif /* TAF_ENABLE_TAB */

#if TAF_ENABLE_DELEGATE
static taf_release_complete_t BCMFASTPATH
taf_iasd_send_source(taf_method_info_t *method, taf_scb_cubby_t *scb_taf, int tid,
	taf_source_type_t s_idx, taf_ias_sched_data_t* ias_sched, taf_release_context_t *context,
	taf_list_type_t type)
{
	wlc_taf_info_t* taf_info = method->taf_info;
	uint32 pre_qlen = 0;
	uint32 post_qlen = 0;
	taf_ias_tx_upd_stats_t stats;
	taf_ias_group_info_t* ias_info;

	expl_memset(&stats, 0, sizeof(stats));

	if (!(TAF_SOURCE_IS_LOCAL(s_idx) && TAF_SOURCE_IS_REAL(s_idx) &&
		TAF_SOURCE_IS_DL(s_idx) &&
		!TAF_SOURCE_IS_PSQ(s_idx) && TAF_TYPE_IS_DL(type))) {

		TAF_ASSERT(TAF_TYPE_IS_DL(type));
		context->public.complete = TAF_REL_COMPLETE_ERR;
		context->public.ias.was_emptied = FALSE;
		return context->public.complete;
	}

	WL_TAFM1(method, MACF" tid %u [instance %d]\n",
		TAF_ETHERC(scb_taf), tid, context->instance);

	ias_info = TAF_IAS_GROUP_INFO(taf_info);

	/* Record exact level of queue before; this is required because AMSDU
	* in AMPDU is variable according to various configs and situations, and it
	* is necessary to measure this again after release to see what actually went
	* for accurate packet size estimation
	*/
	pre_qlen = taf_info->funcs[s_idx].pktqlen_fn(TAF_GET_SRC_HANDLE(taf_info, s_idx),
			ias_sched->handle[s_idx].scbh, ias_sched->handle[s_idx].tidh,
			TAF_IAS_NOWTIME(method), &TAF_IAS_PKT_SIZE(ias_sched, TAF_TYPE_DL),
			&ias_sched->aggsf[TAF_SOURCE_SITE(s_idx)]);

#ifdef BCMHWA
	if (TAF_IAS_OPT(ias_info, OUTPUT_FULL) && !taf_info->puq_avail_check &&
		TAF_SOURCE_IS_REAL(s_idx) && TAF_SOURCE_IS_LEVEL1(s_idx)) {
		uint8 aggsf = taf_ias_aggsf(scb_taf, tid);
		uint16 space_remaining = wlc_scb_txfifo_avail_mpdu_space(TAF_WLCT(taf_info),
			scb_taf->scb, tid, aggsf, taf_info->puq_avail_check);

		if ((space_remaining * aggsf) < pre_qlen) {

			WL_TAFM1(method, MACF" tid %u, not enough space (%d) remaining, qlen %u\n",
				TAF_ETHERC(scb_taf), tid, space_remaining, pre_qlen);
			WL_TAFF(TAF_WLCM(method), "setting no buf (%d)\n", __LINE__);
#ifdef TAF_DBG
			ias_info->debug.completion[TAF_REL_COMPLETE_NO_BUF]++;
#endif
			return TAF_REL_COMPLETE_NO_BUF;
		}
	}
#endif /* BCMHWA */
	context->public.ias.min_mpdu_dur_units = ias_info->min_mpdu_dur[type];
	context->public.ias.is_ps_mode = (scb_taf->active_mlo_link_bmp == 0);
	context->public.ias.traffic_count_available = pre_qlen;

	if (pre_qlen == 0) {
		WL_TAFERR_DUMP(TAF_WLCT(taf_info),
			MACF"%s tid %u source %s is empty (was %u) [instance %d]\n",
			TAF_ETHERC(scb_taf), TAF_TYPE(TAF_TYPE_DL), tid,
			TAF_SOURCE_NAME(s_idx),
			scb_taf->info.traffic.count[s_idx][tid],
		        context->instance);

		context->public.complete = TAF_REL_COMPLETE_EMPTIED;
		context->public.ias.was_emptied = TRUE;
		return context->public.complete;
	}

	TAF_IAS_SCHED_MINL2(scb_taf, tid);

	if (TAF_TYPE_IS_DL(type) && !context->public.ias.is_ps_mode) {
		if (TAF_SOURCE_IS_AMPDU(s_idx)) {
			/* aggregation optimisation */
			taf_ias_optimise_agg(scb_taf, tid, ias_sched, TAF_TRIGGER_NONE, context);
		}
	} else {
		context->public.ias.opt_aggs = FALSE;
		context->public.ias.opt_aggp = FALSE;
		context->public.ias.aggsf = 1;
	}

	context->public.mode =
#ifdef WLCFP
		TAF_RELEASE_MODE_REAL_FAST;
#else
		TAF_RELEASE_MODE_REAL;
#endif /* WLCFP */

	context->public.complete = TAF_REL_COMPLETE_NULL;
	context->public.ias.bounced = FALSE;
	ias_info->bounce_protect_p = &context->public.ias.bounced;

	taf_info->funcs[s_idx].release_fn(TAF_GET_SRC_HANDLE(taf_info, s_idx),
			ias_sched->handle[s_idx].scbh, ias_sched->handle[s_idx].tidh, FALSE,
			&context->public);

	if (!context->public.ias.is_ps_mode && context->public.ias.bounced) {
		WL_TAFERR_DUMP(TAF_WLCT(taf_info), MACF"%s tid %u [instance %d], "
			"source %s bounced\n",
			TAF_ETHERC(scb_taf), TAF_TYPE(type), tid, context->instance,
			TAF_SOURCE_NAME(s_idx));
	}

	ias_info->bounce_protect_p = NULL;
	stats.release_pcount = context->public.ias.actual.release;
	stats.release_bytes = context->public.ias.actual.released_bytes;

	/* NB units is wrong for delegate */
	stats.release_units = context->public.ias.actual.released_units;

	if (stats.release_pcount || stats.release_ncount) {
#if TAF_ENABLE_SQS_PULL
		TAF_ASSERT(TAF_SOURCE_IS_REAL(s_idx));
#endif /* TAF_ENABLE_SQS_PULL */

		if (TAF_TYPE_IS_DL(type)) {
			scb_taf->info.sqs_released[context->instance]
				|= (1 << tid);
		}

		if (TAF_SOURCE_IS_LOCAL(s_idx) && TAF_SOURCE_IS_REAL(s_idx) &&
			TAF_SOURCE_IS_DL(s_idx) && !TAF_SOURCE_IS_PSQ(s_idx)) {

			post_qlen = taf_info->funcs[s_idx].pktqlen_fn(
				TAF_GET_SRC_HANDLE(taf_info, s_idx),
				ias_sched->handle[s_idx].scbh,
				ias_sched->handle[s_idx].tidh, TAF_IAS_NOWTIME(method),
				&ias_sched->rel_stats.data.pkt_size_mean[TAF_STAT_DL],
				&ias_sched->aggsf[TAF_SOURCE_SITE(s_idx)]);

#if defined(WL_SPC) || defined(BCM_WKB)
			/**
			 * Release path may detransform pre-aggregated packets and reenqueue
			 * resulting legacy (next-linked) packet chain back to AMDU queue;
			 * therefore pre_qlen > post_qlen assumption may not hold. These cases
			 * are observed in roaming scenarios. As these cases are relatively
			 * infrequent, TAF will skip updating stats for this TAF cycle by
			 * setting post_qlen to pre_qlen, so that release_n becomes zero.
			 */
			if (post_qlen > pre_qlen) {
				post_qlen = pre_qlen;
			}
#endif /* defined(WL_SPC) || defined(BCM_WKB) */
			TAF_ASSERT(pre_qlen >= post_qlen);

			scb_taf->info.traffic.count[s_idx][tid] = post_qlen;
			stats.release_ncount = pre_qlen - post_qlen;
		}

		WL_TAFM1(method, MACF"%s tid %u [instance %d] %s: rel %5u units, "
			"%3u real (%3un) %u:%s"
#ifdef BCMHWA
			", puq remaining %d"
#endif
			", pkts remaining %u (%u before) %s\n",
			TAF_ETHERC(scb_taf), TAF_TYPE(type), tid,
			context->instance,
			TAF_SOURCE_NAME(s_idx),
			stats.release_units,
			stats.release_pcount, stats.release_ncount,
			context->public.complete,
			TAF_REL_COMPLETE_TXT(context->public.complete),
#ifdef BCMHWA
			wlc_scb_txfifo_avail_mpdu_space(TAF_WLCT(taf_info),
			scb_taf->scb, tid, TAF_GET_AGG(ias_sched->aggsf[TAF_SITE_LOCAL]),
			taf_info->puq_avail_check),
#endif
			post_qlen, pre_qlen,
			context->public.ias.was_emptied ? " E":"");

		/* this is global across the whole scheduling interval */
		context->actual_release += stats.release_pcount;
		context->actual_release_n += stats.release_ncount;

		taf_ias_tx_sched_upd(scb_taf, &stats, ias_sched,
			TAF_IAS_NOWTIME(method), taf_ias_coeff_p(method), context->instance);

#if TAF_ENABLE_HIGHPRIO
		if (TAF_IAS_IMPORTANT(ias_sched)) {
			taf_ias_hpp_data(method, scb_taf, tid, FALSE);
		}
#endif
	} else {
		stats.release_ncount = 0;

		WL_TAFM1(method, MACF"%s tid %u [instance %d] %s: no release reason %02u:%s, "
			"%u pkts are still available\n",
			TAF_ETHERC(scb_taf), TAF_TYPE(type), tid,
			context->instance, TAF_SOURCE_NAME(s_idx),
			context->public.complete,
			TAF_REL_COMPLETE_TXT(context->public.complete),
			taf_info->funcs[s_idx].pktqlen_fn(TAF_GET_SRC_HANDLE(taf_info, s_idx),
				ias_sched->handle[s_idx].scbh,
				ias_sched->handle[s_idx].tidh, TAF_IAS_NOWTIME(method),
				&ias_sched->rel_stats.data.pkt_size_mean[TAF_STAT_DL],
				&ias_sched->aggsf[TAF_SOURCE_SITE(s_idx)]));
	}

	if (scb_taf->info.traffic.count[s_idx][tid] == 0) {
		scb_taf->info.traffic.map[s_idx] &= ~(1 << tid);
	}

#ifdef TAF_DBG
	TAF_ASSERT(context->public.complete >= 0 &&
		context->public.complete < TAF_NUM_REL_COMPLETE_TYPES);
	ias_info->debug.completion[context->public.complete]++;
#endif
	if (TAF_REL_COMPLETE_IS_BLOCKED(context->public.complete) ||
			(TAF_SOURCE_IS_REAL(s_idx) &&
			context->public.complete == TAF_REL_COMPLETE_RESTRICTED)) {

		WL_TAFT1(taf_info, MACF"%s tid %u [instance %d] resync due to %s (%s)\n",
			TAF_ETHERC(scb_taf), TAF_TYPE(type), tid, context->instance,
			TAF_REL_COMPLETE_TXT(context->public.complete), TAF_SOURCE_NAME(s_idx));

		ias_info->resync.set[type] = TRUE;
	}
#ifdef TAF_DEBUG_VERBOSE
	if (TRUE &&
#ifndef TAF_MEMTRACE_USE_EVENT_LOG
		taf_info->trace.buf &&
#endif /* TAF_MEMTRACE_USE_EVENT_LOG */
			(context->public.complete >= TAF_REL_COMPLETE_ERR &&
			context->public.complete <= TAF_REL_COMPLETE_BOUNCED) &&
			(!TAF_MODE_IS_LAT(taf_info) || !TAF_IAS_OPT(ias_info, RETRIG_RESCH_HPP))) {

		WL_TAFT1(taf_info, "(DUMP) "MACF"%s tid %u [instance %d] auto flagged "
			"dump due to %s (%s)\n",
			TAF_ETHERC(scb_taf), TAF_TYPE(type), tid, context->instance,
			TAF_REL_COMPLETE_TXT(context->public.complete), TAF_SOURCE_NAME(s_idx));
		taf_info->trace.do_trace_dump = TRUE;
	}
#endif /* TAF_DEBUG_VERBOSE */

	return context->public.complete;
}

static bool BCMFASTPATH
taf_iasd_send(taf_method_info_t *method, taf_scb_cubby_t *scb_taf, int tid,
		taf_release_context_t *context, taf_list_type_t type)
{
	taf_source_type_t start_source, end_source, s_idx;
	taf_ias_sched_data_t* ias_sched = TAF_IAS_TID_STATE(scb_taf, tid);

	TAF_ASSERT(TAF_TYPE_IS_DL(type));
	TAF_ASSERT(ias_sched);

	taf_ias_sched_clear(context);

	context->public.how = TAF_RELEASE_LIKE_IAS_DELEGATE;

	context->public.type = TAF_REL_TYPE_NOT_ASSIGNED;
#if TAF_ENABLE_HIGHPRIO
	context->public.ias.important = FALSE;
	context->public.ias.txthrottle =  FALSE;
	context->public.ias.hpp_only =  FALSE;
#endif
	context->public.ias.nss_flag =  FALSE;

	if (TAF_TYPE_IS_DL(type)) {
		context->public.ias.estimated_pkt_size_mean = TAF_IAS_PKT_SIZE(ias_sched, type);
	}

	if (context->public.ias.estimated_pkt_size_mean == 0) {
		WL_TAFERR(TAF_WLCM(method), MACF" tid %u invalid pkt size\n",
			TAF_ETHERC(scb_taf), tid);
		context->public.ias.estimated_pkt_size_mean = TAF_PKT_SIZE_DEFAULT_DL;
	}

	start_source = taf_ias_nar_traffic(scb_taf, tid, TAF_SOURCE_UNDEFINED) ?
		TAF_SOURCE_NAR : TAF_SOURCE_AMPDU;

	end_source = start_source;

	for (s_idx = start_source; s_idx <= end_source; s_idx++) {
		taf_release_complete_t complete;

		BCM_REFERENCE(complete);

		if (!taf_src_type_match(s_idx, type)) {
			continue;
		}

		complete = taf_iasd_send_source(method, scb_taf, tid, s_idx, ias_sched, context,
			type);

		WL_TAFM2(method,  MACF"%s tid %u %s = %s\n",
			TAF_ETHERC(scb_taf), TAF_TYPE(type), tid,
			TAF_SOURCE_NAME(s_idx),
			TAF_REL_COMPLETE_TXT(complete));

		if (complete == TAF_REL_COMPLETE_NO_BUF) {
			WL_TAFF(TAF_WLCM(method), "setting no buf (%d)\n", __LINE__);
			WL_TAFM1(method, "no buffer - completing flow\n");

			scb_taf->info.relinque_req[TAF_SCHEDULER_INSTANCE(context)] |= (1 << tid);

		}
	}

	return TRUE;
}

/*
 * TAF delegate scheduler function (acting on behalf of an MLO AAP radio instance).
 */
static bool BCMFASTPATH
taf_iasd_schedule(wlc_taf_info_t *taf_info,
		taf_release_context_t *context,
		void *scheduler_context)
{
	taf_method_info_t *method = scheduler_context;
	taf_instance_id_t instance = TAF_SCHEDULER_INSTANCE(context);
	int tid = context->tid;
	taf_scb_cubby_t* scb_taf = context->scb ? SCB_TAF_CUBBY(taf_info, context->scb) : NULL;
	taf_ias_group_info_t* ias_info = TAF_IAS_GROUP_INFO(taf_info);
	bool v2r_event = (context->tid == TAF_SQS_V2R_COMPLETE_TID);
	bool finished = FALSE;

	TAF_ASSERT(wlc_taf_delegate_is_enabled(TAF_WLCT(taf_info)));

	if (!WLC_IS_MLC_MAIN(TAF_WLCT(taf_info))) {
		TAF_ASSERT(0);
		goto delegate_end;
	}

	TAF_ASSERT(context->tab);

	TAF_IAS_NOWTIME_SYNC(method, context->now_time);

	if (!context->scb && scb_taf) {
		context->scb = scb_taf->scb;
	}

	if (instance == TAF_INSTANCE_ID_LOCAL) {
		WL_TAFERR(TAF_WLCT(taf_info), "instance: is local\n");
		goto delegate_end;
	}

	if (context->scb) {
		WL_TAFM1(method, "received "MACF" tid %d, context instance %d, last instance %d "
			"v2r event %d\n", TAF_ETHERS(context->scb), context->tid, instance,
			taf_info->last_instance, v2r_event);
	} else {
		WL_TAFM1(method, "received  tid %d, context instance %d, last instance %d "
			"v2r event %d\n", context->tid, instance, taf_info->last_instance,
			v2r_event);
	}

	WL_TAFM1(method,
		"op_state %s"
		"%s\n",
		taf_opstate_name(TAF_OPSTATE_GETI(method->taf_info,
			TAF_SCHEDULER_INSTANCE(context))),
		"");

	if (v2r_event) {
		taf_scb_cubby_t *scb_taf_cleanup = taf_info->head;

		wlc_taf_delegate_map_send_eops_response(taf_info->delegate_info,
			(mlo_link_id_t)instance);

		while (scb_taf_cleanup) {
			if (scb_taf_cleanup->info.pkt_pull_req[instance]) {
				WL_TAFT1(taf_info, MACF" cleanup instance %d map 0x%x\n",
					TAF_ETHERC(scb_taf_cleanup), instance,
					scb_taf_cleanup->info.pkt_pull_req[instance]);
				taf_ias_item_completd(scb_taf_cleanup, instance);
			}
			scb_taf_cleanup = scb_taf_cleanup->next;
		}

		TAF_OPSTATE_SETI(taf_info, TAF_STATE_RESET, instance);

		TAF_READY_TO_SCHEDULE_CLEAR(method); // TODO: multi-instance RTS

		goto delegate_end;
	}

	if (!scb_taf) {
		goto delegate_end;
	}

	ias_info->protected_mode = TRUE;

	if (scb_taf->info.pkt_pull_dequeue[instance] == 0) {
		WL_TAFM1(method, MACF" tid %u got no new dequeued packets (%u) %s\n",
			TAF_ETHERC(scb_taf), tid, scb_taf->info.pkt_pull_dequeue[instance],
			scb_taf->info.inoperative ? "in PS mode":"- exit");
	}

	scb_taf->info.last_pkt_pull_dequeue[instance] = scb_taf->info.pkt_pull_dequeue[instance];

	if ((SCB_MARKED_DEL(scb_taf->scb) || SCB_DEL_IN_PROGRESS(scb_taf->scb))) {
		WL_TAFM2(method, MACF" delete%s (mark 0x%x)\n",
			TAF_ETHERC(scb_taf), scb_taf->info.inoperative ? " in PS mode" : "",
			(scb_taf->scb->mark));

		goto delegate_end;
	}

	if ((scb_taf->info.relinque_req[instance] & (1 << tid))) {
		WL_TAFERR(TAF_WLCT(taf_info), MACF" tid %u. relinque req (pull %u, "
			"relinquish map 0x%x)\n",
			TAF_ETHERC(scb_taf), tid, scb_taf->info.pkt_pull[instance].request[tid],
			scb_taf->info.relinquished[instance]);

		goto delegate_end;

	}

	taf_iasd_send(method, scb_taf, tid, context, TAF_TYPE_DL);

	if ((scb_taf->info.relinque_req[instance] & (1 << tid)) == 0) {
		scb_taf->info.last_pkt_pull_dequeue[instance] = 0;
	}

	finished = TRUE; // TODO

delegate_end:
	if (scb_taf) {
		/*
		 * reset to 0 in advance for next dequeued chunk
		 * this indicates the prior chunk has been fully processed
		 */
		scb_taf->info.pkt_pull_dequeue[instance] = 0;
	}
	ias_info->protected_mode = FALSE;

	return finished;
}

static int32 BCMFASTPATH
taf_iasd_schedstate(void *handle,
	taf_scb_cubby_t *scb_taf,
	int tid,
	int count,
	taf_source_type_t s_idx,
	taf_sched_state_t state)
{
	taf_method_info_t *method = handle;

	if (!wlc_taf_delegate_is_enabled(TAF_WLCT(method->taf_info))) {
		return BCME_OK;	/* silently ignore (do not return failure, that would assert) */
	}

	if (!WLC_IS_MLC_MAIN(TAF_WLCT(method->taf_info))) {
		TAF_READY_TO_SCHEDULE_CLEAR(method);
		return BCME_OK;	/* silently ignore on other than MAP */
	}

	WL_TAFM3(method, MACF" tid %2d count %d source %s(%d) state %d\n",
			TAF_SAFE_ETHERC(scb_taf),
			tid,
			count,
			TAF_SOURCE_NAME(s_idx), s_idx,
			state);

	switch (state) {
		case TAF_SCHED_STATE_RESET:
			WL_TAFM1(method, "RESET\n");
			TAF_READY_TO_SCHEDULE_CLEAR(method);
			break;

		default:
			break;
	}
	return BCME_OK;
}

static int
BCMPAGEABLEFN(taf_iasd_dump)(void *handle, struct bcmstrbuf *b)
{
	taf_method_info_t *method = handle;

	return wlc_taf_delegate_dump(method->taf_info->delegate_info, b, TRUE);
}

#endif /* TAF_ENABLE_DELEGATE */

static const taf_group_funcs_t taf_ias_group_funcs = {
	taf_ias_group_dump,       /* dump_fn         */
	taf_ias_group_iovar,      /* iovar_fn        */
	taf_ias_group_retrig,     /* retrigger_fn    */
#if TAF_ENABLE_MU_TX
	taf_ias_group_mu_admit,   /* can_mu_admit_fn */
#endif
	taf_ias_group_sched_upd   /* schedule_stat_fn */
};

static const taf_scheduler_fn_t taf_ias_funcs = {
	taf_ias_schedule,        /* scheduler_fn     */
	taf_ias_watchdog,        /* watchdog_fn      */
	taf_ias_dump,            /* dump_fn          */
	taf_ias_link_state,      /* linkstate_fn     */
	taf_ias_scb_state,       /* scbstate_fn      */
	NULL,                    /* bssstate_fn      */
	taf_ias_rate_override,   /* rateoverride_fn  */
	taf_ias_iovar,           /* iovar_fn         */
	taf_ias_tx_status,       /* txstat_fn        */
#if TAF_ENABLE_RX_MON
	taf_ias_rx_status,       /* rxstat_fn        */
#else
	NULL,                    /* rxstat_fn        */
#endif
	taf_ias_sched_state,     /* schedstate_fn    */
	taf_ias_traffic_stats,   /* traffic_stats_fn */
#if TAF_ENABLE_HIGHPRIO
	taf_ias_sched_highp,     /* prio_set_fn      */
	taf_ias_notify_highp,    /* notify_fn        */
#endif
#ifdef TAF_PKTQ_LOG
	taf_ias_dpstats_dump,    /* dpstats_log_fn   */
#endif
};

#if TAF_ENABLE_SQS_PULL
static const taf_scheduler_fn_t taf_ias_markup_funcs = {
	taf_ias_markup,          /* scheduler_fn     */
	NULL,                    /* watchdog_fn      */
	NULL,                    /* dump_fn          */
	NULL,                    /* linkstate_fn     */
	NULL,                    /* scbstate_fn      */
	NULL,                    /* bssstate_fn      */
	NULL,                    /* rateoverride_fn  */
	taf_ias_iovar,           /* iovar_fn         */
	NULL,                    /* txstat_fn        */
	NULL,                    /* rxstat_fn        */
	taf_iasm_sched_state,    /* schedstate_fn    */
	NULL,                    /* traffic_stats_fn */
#if TAF_ENABLE_HIGHPRIO
	NULL,                    /* prio_set_fn      */
	NULL,                    /* notify_fn        */
#endif
#ifdef TAF_PKTQ_LOG
	NULL,                    /* dpstats_log_fn  */
#endif
};
#endif /* TAF_ENABLE_SQS_PULL */

#if TAF_ENABLE_DELEGATE
static const taf_scheduler_fn_t taf_ias_delegate_funcs = {
	taf_iasd_schedule,	/* scheduler_fn     */
	NULL,			/* watchdog_fn      */
	taf_iasd_dump,		/* dump_fn          */
	NULL,			/* linkstate_fn     */
	NULL,			/* scbstate_fn      */
	NULL,			/* bssstate_fn      */
	NULL,			/* rateoverride_fn  */
	taf_ias_iovar,		/* iovar_fn         */
	NULL,			/* txstat_fn        */
	NULL,			/* rxstat_fn        */
	taf_iasd_schedstate,	/* schedstate_fn    */
	NULL,			/* traffic_stats_fn */
#if TAF_ENABLE_HIGHPRIO
	NULL,			/* prio_set_fn      */
	NULL,			/* notify_fn        */
#endif
#ifdef TAF_PKTQ_LOG
	NULL,			/* dpstats_log_fn  */
#endif
};
#endif /* TAF_ENABLE_DELEGATE */

#if TAF_ENABLE_TAB
static const taf_scheduler_fn_t taf_ias_tab_funcs = {
	taf_ias_tab_schedule,	/* scheduler_fn     */
	NULL,			/* watchdog_fn      */
	NULL,			/* dump_fn          */
	NULL,			/* linkstate_fn     */
	NULL,			/* scbstate_fn      */
	NULL,			/* bssstate_fn      */
	NULL,			/* rateoverride_fn  */
	NULL,			/* iovar_fn         */
	NULL,			/* txstat_fn        */
	NULL,			/* rxstat_fn        */
	taf_ias_tab_schedstate,	/* schedstate_fn    */
	NULL,			/* traffic_stats_fn */
#if TAF_ENABLE_HIGHPRIO
	NULL,			/* prio_set_fn      */
	NULL,			/* notify_fn        */
#endif
#ifdef TAF_PKTQ_LOG
	NULL,			/* dpstats_log_fn  */
#endif
};
#endif /* TAF_ENABLE_DELEGATE */

#define TAFNAME  ""

static const char* taf_ias_name[] = {
#if TAF_ENABLE_TAB
	TAFNAME"tabrel",
#endif
#if TAF_ENABLE_SQS_PULL
	TAFNAME"markup",
#endif /* TAF_ENABLE_SQS_PULL */
#if TAF_ENABLE_DELEGATE
	TAFNAME"delegate",
#endif /* TAF_ENABLE_DELEGATE */
	TAFNAME"ebos", TAFNAME"prr", TAFNAME"atos", TAFNAME"atos2",
#if TAF_MORE_ATOS
	TAFNAME"atos3", TAFNAME"atos4",
#endif
};

TAF_COMPILE_ASSERT(taf_ias_name, (ARRAYSIZE(taf_ias_name) == NUM_IAS_SCHEDULERS));

static void* BCMATTACHFN(taf_ias_method_attach)(wlc_taf_info_t *taf_info, taf_scheduler_kind type)
{
	taf_ias_container_t* container;
	taf_method_info_t* method;
	taf_ias_group_info_t* ias_info = NULL;
	taf_source_type_t source;
	taf_ias_method_info_t* cfg_ias;

	TAF_ASSERT(TAF_TYPE_IS_IAS(type));

	if (type == TAF_PSEUDO_RR) {
		/* not supported any more */
		return NULL;
	}

	container = (taf_ias_container_t*) MALLOCZ(TAF_WLCT(taf_info)->pub->osh,
		sizeof(*container));

	if (container == NULL) {
		goto exitfail;
	}
	method = &container->method;
	TAF_ASSERT((void*)method == (void*)container);

	cfg_ias = &ias_cfg(method);

	method->taf_info = taf_info;
	method->type = type;
	method->ordering = TAF_LIST_SCORE_MINIMUM;
	method->scheme = TAF_ORDERED_PULL_SCHEDULING;

	method->group = TAF_SCHEDULER_IAS_METHOD;

	switch (type) {

#if TAF_ENABLE_TAB
	case TAF_IAS_TAB:
		method->funcs = taf_ias_tab_funcs;
		break;
#endif

#if TAF_ENABLE_SQS_PULL
	case TAF_VIRTUAL_MARKUP:
		method->funcs = taf_ias_markup_funcs;
		break;
#endif /* TAF_ENABLE_SQS_PULL */

#if TAF_ENABLE_DELEGATE
	case TAF_IAS_DELEGATE:
		method->funcs = taf_ias_delegate_funcs;
		break;
#endif /* TAF_ENABLE_DELEGATE */

	default:
		method->funcs = taf_ias_funcs;
		break;
	}
	method->name = taf_ias_name[IAS_INDEX(type)] + sizeof(TAFNAME) - 1;

	method->score_init = 0;

	/*
	 * done once only (first time) even though this function might be called several times
	 * for each scheduler sub-type (EBOS, PRR, ATOS, ATOS2....)
	 */

	if (taf_info->group_use_count[TAF_SCHEDULER_IAS_METHOD] == 0) {
		ias_info = (taf_ias_group_info_t*)MALLOCZ(TAF_WLCT(taf_info)->pub->osh,
			sizeof(*ias_info));
		if (ias_info == NULL) {
			goto exitfail;
		}
		taf_info->group_context[TAF_SCHEDULER_IAS_METHOD] = ias_info;
		taf_info->group_funcs[TAF_SCHEDULER_IAS_METHOD] = &taf_ias_group_funcs;
		ias_info->taf_info = taf_info;
#if defined(WLSPP)
		ias_info->immed = IAS_IMMED_VALUE_SPP_BA256;
#else
		ias_info->immed = IAS_IMMED_VALUE;
#endif
		ias_info->freq_limit = 0;
		ias_info->barrier = 2;
		ias_info->sta_barrier = 2;
#if TAF_ENABLE_MU_TX
		ias_info->dyn_barrier = 3;
#endif /* TAF_ENABLE_MU_TX */
		ias_info->now_time = taf_timestamp(taf_info);
		ias_info->coeff.time_shift = TAF_COEFF_IAS_FACTOR;
		taf_ias_set_coeff(TAF_COEFF_IAS_DEF, &ias_info->coeff);
		ias_info->options =
			(1 << TAF_OPT_IAS_TOOMUCH) |
			(1 << TAF_OPT_IAS_TOOMUCH_LOOSE) |
			(1 << TAF_OPT_IAS_SFAIL_LOOSE) |
			(1 << TAF_OPT_IAS_IMMED_LOOSE) |
			(1 << TAF_OPT_IAS_FREE_RELEASE) |
			(1 << TAF_OPT_IAS_IMMED_STAR) |
			(1 << TAF_OPT_IAS_DEFER_SUPER) |
			(1 << TAF_OPT_IAS_FLUSH_PAIRING) |
			(1 << TAF_OPT_IAS_DEFER_UL) |
#if TAF_ENABLE_UL
			(1 << TAF_OPT_IAS_ULSTATUS_FORCE_MIMO) |
			(1 << TAF_OPT_IAS_ULSTATUS_LOWER) |
			(1 << TAF_OPT_IAS_ULGI_ADJ) |
#endif
			(1 << TAF_OPT_IAS_RETRIGGER) |
#if TAF_ENABLE_HIGHPRIO
			(1 << TAF_OPT_IAS_RETRIG_RESCH_HPP) |
			(1 << TAF_OPT_IAS_RETRIG_HPP_CLEAR) |
#endif
			(1 << TAF_OPT_IAS_RETRIG_RESCH) |
			(1 << TAF_OPT_IAS_OUTPUT_FULL) |
			(1 << TAF_OPT_IAS_DYN_BARRIER);

		ias_info->options2 = (1 << TAF_OPT2_IAS_INFREQ_IMP);

#if TAF_ENABLE_TAB
		ias_info->tab_options =
			(1 << TAF_OPT_TAB_RETRO_SCORE) |
			(1 << TAF_OPT_TAB_MU_FIX) |
			(1 << TAF_OPT_TAB_MURATE_STATUS);
#endif
		TAF_ASSERT(TAF_WLCT(taf_info)->stf && TAF_WLCT(taf_info)->stf->op_txstreams != 0);

		/* Enable solo release by default */
		ias_info->options |= (1 << TAF_OPT_IAS_SOLO_RELEASE);

#if TAF_ENABLE_NSS_ROTN
		/* Enable NSS rotation support at ucode */
		if (TAF_IAS_OPT(ias_info, NSS_FLAG)) {
			wlc_bmac_mhf(TAF_WLCT(taf_info)->hw, MXHF1,
				MXHF1_MMU_NSS2RECC, MXHF1_MMU_NSS2RECC, WLC_BAND_ALL);
		}
#endif

#if TAF_ENABLE_AGGH
		ias_info->agg_hold_timer =
			timer_create(TAF_WLCT(taf_info)->pub->osh, taf_ias_aggh_tmr_exp, taf_info);
		if (ias_info->agg_hold_timer == NULL) {
			WL_TAFERR(TAF_WLCT(taf_info), "timer_create for ias_agg_hold "
				"failed\n");
			goto exitfail;
		}
#endif
		ias_info->retrigger_timer[TAF_TYPE_DL] = TAF_RETRIG_TIME_NORM;
#if TAF_ENABLE_UL
		ias_info->retrigger_timer[TAF_TYPE_UL] = TAF_IAS_RETRIG_TIME_UL;
#endif
	} else {
		ias_info = TAF_IAS_GROUP_INFO(taf_info);
		TAF_ASSERT(ias_info);
	}
	taf_info->group_use_count[TAF_SCHEDULER_IAS_METHOD] ++;
	method->now_time_p = &ias_info->now_time;

#if TAF_ENABLE_MLO_V1
	if (!TAB_ENABLED(taf_info)) {
		if (WLC_IS_MLC_MAIN(TAF_WLCT(taf_info))) {
			taf_info->is_running_on_map = TRUE;
			ias_info->options |= (1 << TAF_OPT_IAS_MLO_ENABLE);
			ias_info->options |= (1 << TAF_OPT_IAS_MLO_ADJ_TAF_SCORE);
			ias_info->options |= (1 << TAF_OPT_IAS_MLO_ADJ_BW_SCALE);
		} else {
			taf_info->is_running_on_map = FALSE;
		}
	}
#endif /* TAF_ENABLE_MLO_V1 */

	cfg_ias->ias_info = ias_info;

#if TAF_ENABLE_SQS_PULL
#if TAF_ENABLE_NAR
	cfg_ias->pre_rel_limit[TAF_SOURCE_NAR] = 1;
#endif /* TAF_ENABLE_NAR */

	cfg_ias->pre_rel_limit[TAF_SOURCE_AMPDU] = 32;

#if TAF_ENABLE_UL
	cfg_ias->pre_rel_limit[TAF_SOURCE_UL] = 65535;
	cfg_ias->overhead_ul = TAF_UL_OVERHEAD;
#endif
	cfg_ias->pre_rel_limit[TAF_SOURCE_HOST_SQS] = 0;
	/* with SQS, margin is the amount of extra pkts to request beyond estimate */
	cfg_ias->margin = 14;

#if TAF_ENABLE_PSQ_PULL
	cfg_ias->pre_rel_limit[TAF_SOURCE_PSQ] = 0;
#endif
#endif /* TAF_ENABLE_SQS_PULL */

#if TAF_ENABLE_TAB
	cfg_ias->pre_rel_limit[TAF_SOURCE_PUQ] = 0;
#endif
	cfg_ias->release_limit = 0;

#if TAF_ENABLE_MU_TX
	cfg_ias->mu_nss2_thr = 120;
#if TAF_ENABLE_MLO_V1
	if (!TAB_ENABLED(taf_info)) {
		cfg_ias->mlo_mu_rate = TAF_MLO_RSPEC_MU_INSTANT;
	}
#endif /* TAF_ENABLE_MLO_V1 */
#endif /* TAF_ENABLE_MU_TX */

	switch (type) {
#if TAF_ENABLE_TAB
		case TAF_IAS_TAB:
			break;
#endif

#if TAF_ENABLE_SQS_PULL
		case TAF_VIRTUAL_MARKUP:
			/* fall through */
#endif /* TAF_ENABLE_SQS_PULL */
		case TAF_EBOS :
			method->ordering = TAF_LIST_SCORE_FIXED_INIT_MINIMUM;
			method->score_init = 1;
			cfg_ias->high = TAF_TIME_HIGH_DEFAULT;
			cfg_ias->low = TAF_TIME_LOW_DEFAULT;
#if TAF_ENABLE_HIGHPRIO
			cfg_ias->highprio_allow = TRUE;
			cfg_ias->sched_params[TAF_MODE_LAT].high  =
				TAF_TIME_LOWLAT_HIGH_DEFAULT;
			cfg_ias->sched_params[TAF_MODE_LAT].low  =
				TAF_TIME_LOWLAT_LOW_DEFAULT;
#endif
			cfg_ias->sched_params[TAF_MODE_PERF].high  =
				cfg_ias->high;
			cfg_ias->sched_params[TAF_MODE_PERF].low  =
				cfg_ias->low;
			cfg_ias->opt_aggp_limit = 0;
			cfg_ias->agg_wait = 0;
			cfg_ias->score_weights = NULL;
#if TAF_ENABLE_MU_TX
			cfg_ias->mu_pair = NULL;
			cfg_ias->mu_mimo_opt = 0;
			cfg_ias->mu_ofdma_opt = 0;
#endif /* TAF_ENABLE_MU_TX */
			cfg_ias->options =
				(1 << TAF_OPT_PKT_NAR_OVERHEAD) |
				(1 << TAF_OPT_PKT_AMPDU_OVERHEAD) |
				(1 << TAF_OPT_PKT_UL_OVERHEAD) |
				(1 << TAF_OPT_ULTID_IGNRE) |
				(1 << TAF_OPT_RELINQUISH);
			break;

		case TAF_ATOS:
			cfg_ias->high = TAF_TIME_ATOS_HIGH_DEFAULT;
			cfg_ias->low = TAF_TIME_ATOS_LOW_DEFAULT;
#if TAF_ENABLE_HIGHPRIO
			cfg_ias->highprio_allow = TRUE;
			cfg_ias->sched_params[TAF_MODE_LAT].high  =
				TAF_LOWLAT_ATOS_HIGH_DEFAULT;
			cfg_ias->sched_params[TAF_MODE_LAT].low  =
				TAF_LOWLAT_ATOS_LOW_DEFAULT;
#endif
			cfg_ias->sched_params[TAF_MODE_PERF].high  =
				cfg_ias->high;
			cfg_ias->sched_params[TAF_MODE_PERF].low  =
				cfg_ias->low;
			cfg_ias->opt_aggp_limit = 63;
			cfg_ias->agg_wait = TAF_AGG_WAIT_DEF;
			cfg_ias->score_weights = taf_tid_score_weights;

#if TAF_ENABLE_UL
			cfg_ias->mu_user_rel_limit[TAF_TECH_UL_HEOFDMA] = taf_ul_ofdma_rel_limit;
			cfg_ias->mu_user_rel_limit[TAF_TECH_UL_HEMUMIMO] = taf_mu_mimo_rel_limit;
#ifdef TAF_11BE
			cfg_ias->mu_user_rel_limit[TAF_TECH_UL_EHTMUMIMO] = taf_mu_mimo_rel_limit;
#endif
#endif /* TAF_ENABLE_UL */
#if TAF_ENABLE_MU_TX
			cfg_ias->mu_pair = taf_mu_pair;
			cfg_ias->mu_user_rel_limit[TAF_TECH_DL_HEOFDMA] = taf_dl_ofdma_rel_limit;

			cfg_ias->mu_user_rel_limit[TAF_TECH_DL_VHMUMIMO] = taf_mu_mimo_rel_limit;
			cfg_ias->mu_user_rel_limit[TAF_TECH_DL_HEMUMIMO] = taf_mu_mimo_rel_limit;
#ifdef TAF_11BE
			cfg_ias->mu_user_rel_limit[TAF_TECH_DL_EHTMUMIMO] = taf_mu_mimo_rel_limit;
			cfg_ias->mu_user_rel_limit[TAF_TECH_DL_EHTOFDMA] = taf_dl_ofdma_rel_limit;
#endif

			cfg_ias->mu_mimo_opt =
				(1 << TAF_OPT_MIMO_MEAN) |
				(1 << TAF_OPT_MIMO_SWEEP) |
				(1 << TAF_OPT_MIMO_BRIDGE_PAIR_DL) |
				(1 << TAF_OPT_MIMO_BRIDGE_PAIR_UL) |
				(1 << TAF_OPT_MIMO_PAIR_MAXMU) |
				(1 << TAF_OPT_MIMO_MEAN_UL) |
				(1 << TAF_OPT_MIMO_SWEEP_UL) |
				(1 << TAF_OPT_MIMO_PAIR_MAXMU_UL);

			cfg_ias->mu_ofdma_opt =
				(1 << TAF_OPT_OFDMA_TOO_SMALL) |
				(1 << TAF_OPT_OFDMA_TOO_SMALLUL) |
				(1 << TAF_OPT_OFDMA_TOO_LARGE) |
				(1 << TAF_OPT_OFDMA_TOO_LARGEUL) |
				(1 << TAF_OPT_OFDMA_PAIR) |
				(1 << TAF_OPT_OFDMA_ULTID_IGNRE) |
				(1 << TAF_OPT_OFDMA_BRIDGE_PAIR_DL) |
				(1 << TAF_OPT_OFDMA_BRIDGE_PAIR_UL) |
#if TAF_ENABLE_TAB
				(1 << TAF_OPT_OFDMA_DL_ODD) |
#endif
				(1 << TAF_OPT_OFDMA_UL_ODD) |
				(1 << TAF_OPT_OFDMA_UL_OBOOST);
#endif /* TAF_ENABLE_MU_TX */
			cfg_ias->options =
				(1 << TAF_OPT_EXIT_EARLY) |
				(1 << TAF_OPT_PKT_NAR_OVERHEAD) |
				(1 << TAF_OPT_PKT_AMPDU_OVERHEAD) |
				(1 << TAF_OPT_PKT_UL_OVERHEAD) |
				(1 << TAF_OPT_ULTID_IGNRE) |
#if TAF_ENABLE_HIGHPRIO
				(1 << TAF_OPT_HIGHPRIO) |
#endif /* TAF_ENABLE_HIGHPRIO */
				(1 << TAF_OPT_TID_RE_SORT) |
				(1 << TAF_OPT_RELINQUISH);
			break;

#if TAF_MORE_ATOS
		case TAF_ATOS3:
			/* fall through */
		case TAF_ATOS4:
			/* fall through */
#endif
		case TAF_ATOS2:
			cfg_ias->high = TAF_TIME_ATOS2_HIGH_DEFAULT;
			cfg_ias->low = TAF_TIME_ATOS2_LOW_DEFAULT;
#if TAF_ENABLE_HIGHPRIO
			cfg_ias->highprio_allow = FALSE;
			cfg_ias->sched_params[TAF_MODE_LAT].high  =
				TAF_LOWLAT_ATOS2_HIGH_DEFAULT;
			cfg_ias->sched_params[TAF_MODE_LAT].low  =
				TAF_LOWLAT_ATOS2_LOW_DEFAULT;
#endif
			cfg_ias->sched_params[TAF_MODE_PERF].high  =
				cfg_ias->high;
			cfg_ias->sched_params[TAF_MODE_PERF].low  =
				cfg_ias->low;
			cfg_ias->opt_aggp_limit = 31;
			cfg_ias->agg_wait = TAF_AGG_WAIT_DEF;
			cfg_ias->score_weights = taf_tid_score_weights;
#if TAF_ENABLE_UL
			cfg_ias->mu_user_rel_limit[TAF_TECH_UL_HEOFDMA] = taf_ul_ofdma_rel_limit;
			cfg_ias->mu_user_rel_limit[TAF_TECH_UL_HEMUMIMO] = taf_mu_mimo_rel_limit;
#endif
#if TAF_ENABLE_MU_TX
			cfg_ias->mu_pair = taf_mu_pair;
			cfg_ias->mu_user_rel_limit[TAF_TECH_DL_HEOFDMA] = taf_dl_ofdma_rel_limit;

			cfg_ias->mu_user_rel_limit[TAF_TECH_DL_VHMUMIMO] = taf_mu_mimo_rel_limit;
			cfg_ias->mu_user_rel_limit[TAF_TECH_DL_HEMUMIMO] = taf_mu_mimo_rel_limit;
#ifdef TAF_11BE
			cfg_ias->mu_user_rel_limit[TAF_TECH_DL_EHTMUMIMO] = taf_mu_mimo_rel_limit;
			cfg_ias->mu_user_rel_limit[TAF_TECH_DL_EHTOFDMA] = taf_dl_ofdma_rel_limit;
#endif

			cfg_ias->mu_mimo_opt =
				(1 << TAF_OPT_MIMO_MEAN) |
				(1 << TAF_OPT_MIMO_SWEEP) |
				(1 << TAF_OPT_MIMO_BRIDGE_PAIR_DL) |
				(1 << TAF_OPT_MIMO_BRIDGE_PAIR_UL) |
				(1 << TAF_OPT_MIMO_PAIR_MAXMU) |
				(1 << TAF_OPT_MIMO_MEAN_UL) |
				(1 << TAF_OPT_MIMO_SWEEP_UL) |
				(1 << TAF_OPT_MIMO_PAIR_MAXMU_UL);

			cfg_ias->mu_ofdma_opt =
				(1 << TAF_OPT_OFDMA_TOO_SMALL) |
				(1 << TAF_OPT_OFDMA_TOO_SMALLUL) |
				(1 << TAF_OPT_OFDMA_TOO_LARGE) |
				(1 << TAF_OPT_OFDMA_TOO_LARGEUL) |
				(1 << TAF_OPT_OFDMA_PAIR) |
				(1 << TAF_OPT_OFDMA_ULTID_IGNRE) |
				(1 << TAF_OPT_OFDMA_BRIDGE_PAIR_DL) |
				(1 << TAF_OPT_OFDMA_BRIDGE_PAIR_UL) |
#if TAF_ENABLE_TAB
				(1 << TAF_OPT_OFDMA_DL_ODD) |
#endif
				(1 << TAF_OPT_OFDMA_UL_ODD) |
				(1 << TAF_OPT_OFDMA_UL_OBOOST);
#endif /* TAF_ENABLE_MU_TX */
			cfg_ias->options =
				(1 << TAF_OPT_EXIT_EARLY) |
				(1 << TAF_OPT_PKT_NAR_OVERHEAD) |
				(1 << TAF_OPT_PKT_AMPDU_OVERHEAD) |
				(1 << TAF_OPT_PKT_UL_OVERHEAD) |
				(1 << TAF_OPT_ULTID_IGNRE) |
				(1 << TAF_OPT_TID_RE_SORT) |
				(1 << TAF_OPT_RELINQUISH);
			break;

#if TAF_ENABLE_DELEGATE
		case TAF_IAS_DELEGATE:
			break;
#endif /* TAF_ENABLE_DELEGATE */

		/* TAF_PSEUDO_RR not supported */
		default:
			MFREE(TAF_WLCT(taf_info)->pub->osh, container, sizeof(*container));
			WL_TAFERR(TAF_WLCT(taf_info), "unknown taf scheduler type %u\n", type);
			TAF_ASSERT(0);
			return NULL;
	}

#if TAF_ENABLE_MU_TX
	cfg_ias->mu_ofdma_opt |= (1 << TAF_OPT_OFDMA_AGG_POLICY);
#endif

	taf_ias_time_settings_sync(method);

	if (method->type == taf_info->default_scheduler) {
		taf_info->default_score = method->score_init;
	}

	switch (type) {
#if TAF_ENABLE_TAB
		case TAF_IAS_TAB:
			TAF_READY_TO_SCHEDULE_SET_PTR(method,
				&ias_info->ias_ready_to_schedule[IAS_INDEX(type)]);
			TAF_READY_TO_SCHEDULE_CLEAR(method);
			break;
#endif /* TAF_ENABLE_TAB */

#if TAF_ENABLE_SQS_PULL
	case TAF_VIRTUAL_MARKUP:
		TAF_READY_TO_SCHEDULE_SET_PTR(method,
				&ias_info->ias_ready_to_schedule[IAS_INDEX(type)]);
		TAF_READY_TO_SCHEDULE_CLEAR(method);
		break;
#endif /* TAF_ENABLE_SQS_PULL */

#if TAF_ENABLE_DELEGATE
	case TAF_IAS_DELEGATE:
		/*
		 * TODO: Actually set up the rts pointer on a per-instance basis, and
		 * only for those delegates that actually exist in the system.
		 */
		TAF_READY_TO_SCHEDULE_SET_PTR(method,
				&ias_info->ias_ready_to_schedule[IAS_INDEX(type)]);
		TAF_READY_TO_SCHEDULE_CLEAR(method);
		break;

#endif /* TAF_ENABLE_DELEGATE */

	default:
		TAF_READY_TO_SCHEDULE_SET_PTR(method,
				&ias_info->ias_ready_to_schedule[IAS_INDEX(LAST_IAS_SCHEDULER)]);
		TAF_READY_TO_SCHEDULE_SET(method, TAF_RTS_TID_ALL);
		break;
	}

	for (source = 0; source < TAF_NUM_SCHED_SOURCES; source ++) {
		TAF_ASSERT(taf_info->source_handle_p[source]);
		TAF_ASSERT(taf_info->funcs[source].scb_h_fn);
		TAF_ASSERT(taf_info->funcs[source].tid_h_fn);
		TAF_ASSERT(taf_info->funcs[source].pktqlen_fn);
	}
	return container;
exitfail:
	if (container) {
		MFREE(TAF_WLCT(taf_info)->pub->osh, container, sizeof(*container));
	}
	WL_TAFERR(TAF_WLCT(taf_info), "memory alloc fail\n");
	return NULL;
}

static char *
BCMPAGEABLEFN(taf_ias_dump_rate_str)(char *s, uint32 kbits, int size)
{
	if (kbits >= 7999) {
		uint32 units = kbits / 1000;
		uint32 frac = kbits % 1000;

		frac = (frac + 50) / 100;
		if (frac >= 10) {
			frac -= 10;
			++units;
		}
		snprintf(s, size, "%u.%01u Mbits", units, frac);
	} else {
		snprintf(s, size, "%u Kbits", kbits);
	}
	return s;
}

static char*
BCMPAGEABLEFN(taf_ias_dump_time_delay)(char *s, uint32 delay, int size)
{
	if (delay <= 8999) {
		snprintf(s, size, "%uus", delay);
	} else if (delay <= 8999999) {
		uint32 units = delay / 1000;
		uint32 frac = delay % 1000;

		frac = (frac + 50) / 100;
		if (frac >= 10) {
			frac -= 10;
			++units;
		}

		snprintf(s, size, "%u.%01ums",  units, frac);
	} else if (delay < (1000000 * 60 * 2)) {
		uint32 units = delay / 1000000;
		uint32 frac = delay % 1000000;

		frac = (frac + 5000) / 10000;
		if (frac >= 100) {
			frac -= 100;
			++units;
		}

		snprintf(s, size, "%u.%02us",  units, frac);
	} else {
		uint32 units = delay / (60 * 1000000);
		uint32 frac = delay % (60 * 1000000);

		snprintf(s, size, "%umins %02us",  units, (frac / 1000000));
	}
	return s;
}

static char *taf_ias_dump_value_str(char *s, uint32 number, uint32 norm, const char* suffix,
	int size)
{
	uint32 value;

	if (norm > 0) {
		value = taf_muldiv64(1000, number, norm);
	} else {
		value = number;
	}

	if (!suffix) {
		suffix = "";
	}

	if (value >= 1000) {
		snprintf(s, size, "%u%s", (value + 5) / 10, suffix);
	} else if (value >= 100) {
		snprintf(s, size, "%u.%u%s", value / 10, value % 10, suffix);
	} else {
		snprintf(s, size, "%u.%02u%s", value / 10, value % 100, suffix);
	}
	return s;
}

static char *taf_ias_dump_percent_str(char *s, uint32 number, uint32 norm, int size)
{
	return taf_ias_dump_value_str(s, number, norm, "%", size);
}

static int
BCMPAGEABLEFN(taf_ias_group_dump)(void *handle, struct bcmstrbuf *b)
{
	wlc_taf_info_t *taf_info = handle;
	taf_ias_group_info_t* ias_info = TAF_IAS_GROUP_INFO(taf_info);
	taf_ias_uni_state_t* uni_state = taf_get_uni_state(taf_info);
	int index;
	uint32 total_count;
	uint32 ave_high = 0;
	uint32 ave_dur = 0;
	uint32 now_time = taf_timestamp(taf_info);
	uint32 prev_time = ias_info->cpu_elapsed_time;
	uint32 cpu_norm = 0;
	uint32 ave_agg_hold = 0;
#ifdef TAF_DBG
	taf_release_complete_t rel_complete;
	taf_sched_trig_type_t	sched_trig;
#endif /* TAF_DBG */
#if TAF_ENABLE_DELEGATE
	uint32 mlc_wait_usecs = wlc_taf_delegate_get_mlc_wait_time(taf_info->delegate_info, TRUE);
	uint32 mlc_wait_pct = 0;
#endif /* TAF_ENABLE_DELEGATE */
	char output[20];
	char* tstamp;

	if (!taf_info->enabled) {
		bcm_bprintf(b, "taf must be enabled first\n");
		return BCME_OK;
	}

	if (ias_info->debug.agg_hold_count > 0) {
		ave_agg_hold = taf_div64(ias_info->debug.agg_hold_total_time,
			ias_info->debug.agg_hold_count);
	}
	total_count = ias_info->debug.target_high + ias_info->debug.uflow_high;

	if (total_count > 0) {
		ave_high = taf_div64(ias_info->debug.average_high, total_count);
		ave_dur = taf_div64(ias_info->debug.sched_duration, total_count);
	}

	TAF_IAS_INFO_NOWTIME_SYNC(ias_info, now_time);
	ias_info->cpu_elapsed_time = now_time;

	if (prev_time != 0) {
		uint32 elapsed = ias_info->cpu_elapsed_time - prev_time;

		taf_ias_dump_time_delay(output, elapsed, sizeof(output));
#if TAF_ENABLE_DELEGATE
		mlc_wait_pct = taf_muldiv64(10000, mlc_wait_usecs, elapsed);
#endif
		elapsed /= 10000;
		if (elapsed) {
			cpu_norm = (ias_info->cpu_time + (elapsed >> 1)) / elapsed;
		}
	} else {
		output[0] = 0;
	}

#ifndef BCMDBG_EXCLUDE_HW_TIMESTAMP
	if (wl_msg_level2 & WL_TIMESTAMP_VAL) {
		tstamp = wlc_dbg_get_hw_timestamp();
	} else
#endif
	{
		tstamp = "";
	}

	bcm_bprintf(b, "%s%s freq %u, cpu time = %uus, cpu_norm = %u/10000\n",
		tstamp, taf_group_name[TAF_SCHEDULER_IAS_METHOD], taf_ias_sched_freq(ias_info),
		ias_info->cpu_time, cpu_norm);

	if (taf_info->cont_rel) {
		bcm_bprintf(b, "CONTINUOUS RELEASE\n");
	}
	ias_info->cpu_time = 0;

	bcm_bprintf(b, "last dump %s, ncount flow %u, active flows %u, active stations %u, "
		"%s mode\n",
		output[0] ? output : "X",
		ias_info->ncount_flow_last,
		ias_info->ncount_flow_active_last, ias_info->ncount_station_active_last,
		TAF_MODE_TEXT(TAF_GET_CUR_MODE(taf_info)));

#ifdef TAF_DBG
	bcm_bprintf(b, "sched_trig:\n");
	for (sched_trig = 0; sched_trig < TAF_NUM_SCHED_TRIG_TYPES; sched_trig++) {

		if (ias_info->debug.taf_sched_trig[sched_trig] == 0) {
			continue;
		}
		bcm_bprintf(b, "%-14s %8u", TAF_SCHED_TRIG_TXT(sched_trig),
				ias_info->debug.taf_sched_trig[sched_trig]);

		if ((sched_trig % 4) == 3) {
			bcm_bprintf(b, "\n");
		} else if (sched_trig < (TAF_NUM_SCHED_TRIG_TYPES - 1)) {
			bcm_bprintf(b, ",  ");
		}
	}
	bcm_bprintf(b, "\n");
#endif /* TAF_DBG */

	bcm_bprintf(b,
		"unified\n"
		"target high    %8u,  uflow high     %8u,  ave_high us    %8u\n"
		"target low     %8u,  uflow low      %8u,  rel_dur us     %8u\n"
		"immed trigg    %8u,  immed star     %8u\n"
		"resync req     %8u,  resync end     %8u\n"
#if TAF_ENABLE_UL
		"ul resync req  %8u,  ul resync end  %8u\n"
#endif
		"super sched    %8u,  ssched start   %8u,  ssched fail    %8u\n"
#if TAF_ENABLE_UL
		"tuit dl        %8u,  tuit ul        %8u,  tuit all       %8u\n"
#else
		"tuit           %8u"
#endif
#if TAF_ENABLE_DELEGATE
		",  tuit remote    %8u"
#endif
#if TAF_ENABLE_HIGHPRIO
		",  tuit dl prio   %8u"
#if TAF_ENABLE_DELEGATE
		",  tuit remote hpp    %8u"
#endif /* TAF_ENABLE_DELEGATE */
#endif /* TAF_ENABLE_HIGHPRIO */
		"\n"
#if TAF_ENABLE_TAB
#ifdef TAF_DBG
		"remote block   %8u\n"
#endif
#endif /* TAF_ENABLE_TAB */
		"overflow       %8u,  barrier req    %8u\n"
		"agg hold       %8u,  max hold us    %8u,  ave hold us    %8u\n"
		"ave sched dur us %6u,  max sched dur us %6u,  overhead us    %8u (%2u%%)\n",

		ias_info->debug.target_high, ias_info->debug.uflow_high,
		TAF_UNITS_TO_MICROSEC(ave_high),
		ias_info->debug.target_low, ias_info->debug.uflow_low,
		TAF_UNITS_TO_MICROSEC(taf_ias_rel_duration(ias_info)),
		ias_info->debug.immed_trig, ias_info->debug.immed_star,
		ias_info->debug.resync_req[TAF_TYPE_DL], ias_info->debug.resync_end[TAF_TYPE_DL],
#if TAF_ENABLE_UL
		ias_info->debug.resync_req[TAF_TYPE_UL], ias_info->debug.resync_end[TAF_TYPE_UL],
#endif
		ias_info->debug.super_sched, ias_info->debug.super_sched_start,
		ias_info->debug.super_sched_collapse,
#if TAF_ENABLE_UL
		TAF_IAS_TUIT(uni_state, TAF_TYPE_DL), TAF_IAS_TUIT(uni_state, TAF_TYPE_UL),
#endif
		TAF_IAS_TUIT(uni_state, TAF_TYPE_ALL),
#if TAF_ENABLE_DELEGATE
		uni_state->remote_units_in_transit[TAF_TYPE_DL],
#endif
#if TAF_ENABLE_HIGHPRIO
		TAF_IAS_PRIO_TUIT(uni_state, TAF_TYPE_DL),
#if TAF_ENABLE_DELEGATE
		uni_state->remote_hpp_units_in_transit[TAF_TYPE_DL],
#endif /* TAF_ENABLE_DELEGATE */
#endif /* TAF_ENABLE_HIGHPRIO */
#if TAF_ENABLE_TAB
#ifdef TAF_DBG
		ias_info->debug.remote_blocked,
#endif /* TAF_DBG */
#endif /* TAF_ENABLE_TAB */
		ias_info->debug.traffic_stat_overflow, ias_info->debug.barrier_req,
		ias_info->debug.agg_hold_count, ias_info->debug.agg_hold_max_time,
		ave_agg_hold,
		ave_dur, ias_info->debug.max_duration, taf_ias_cpu_overhead(ias_info),
		taf_ias_cpu_overhead_pct(ias_info));

#if TAF_ENABLE_DELEGATE
	if (WLC_IS_MLC_AAP(TAF_WLCT(taf_info))) {
		uint32 avg_wait_usecs = total_count ? taf_div64(mlc_wait_usecs, total_count) : 0;
		uint32 avg_wait_pct = taf_muldiv64(10000, avg_wait_usecs, ave_dur);

		taf_ias_dump_time_delay(output,  mlc_wait_usecs, sizeof(output));

		bcm_bprintf(b, "ave mlc wait us %7u,"
			    "  mlc overhead    %3u.%02u%%,"
			    "  total wait   %10s (%u.%02u%%)\n",
			    avg_wait_usecs,
			    avg_wait_pct / 100, avg_wait_pct % 100,
			    output, mlc_wait_pct / 100, mlc_wait_pct % 100);
	}
#endif /* TAF_ENABLE_DELEGATE */

	BCM_REFERENCE(index);
#ifdef TAF_DBG
#ifdef WLSPP
	bcm_bprintf(b, "%-14s %8u,  %-14s %8u\n",
			"max relinquish",
			ias_info->debug.peak_relinquished,
			"max retained",
			ias_info->debug.peak_unrelinquished);
#endif /* WLSPP */

	bcm_bprintf(b, "\nrelease stop\n");

	for (rel_complete = TAF_REL_COMPLETE_NULL;
		rel_complete < TAF_NUM_REL_COMPLETE_TYPES; rel_complete++) {

		bcm_bprintf(b, "%-14s %8u", TAF_REL_COMPLETE_TXT(rel_complete),
				ias_info->debug.completion[rel_complete]);

		if ((rel_complete % 4) == 3) {
			bcm_bprintf(b, "\n");
		} else if (rel_complete < (TAF_NUM_REL_COMPLETE_TYPES - 1)) {
			bcm_bprintf(b, ",  ");
		}
	}
	bcm_bprintf(b, "\n");
#endif /* TAF_DBG */

	expl_memset(&ias_info->debug, 0, sizeof(ias_info->debug));
	return BCME_OK;
}

#if TAF_ENABLE_RX_MON
static void taf_ias_dump_rx_mon(taf_method_info_t* method, taf_scb_cubby_t *scb_taf,
	taf_traffic_stats_t * tid_stats, struct bcmstrbuf *b, bool taf_ul, bool ul_tid_ignore)
{
	taf_traffic_map_t has_stats = 0;
	taf_traffic_stats_t *stats;
	bool output = FALSE;
	int tid;

	/* Calculate stats for each tid first */
	for (tid = 0; tid < NUMPRIO; tid ++) {
		if (ul_tid_ignore && tid != TAF_UL_PRIO) {
			continue;
		}
		stats = &tid_stats[tid];
		stats->kind = TAF_TRAFFIC_STATS_RX;
		stats->instance = TAF_INSTANCE_ID_LOCAL;

		if (taf_ias_traffic_stats(method, scb_taf, tid, stats) == BCME_OK) {
			has_stats |= (1 << tid);
		}
	}

	for (tid = 0; tid < NUMPRIO; tid ++) {
		char tput[TAF_IAS_DUMP_STRING_LEN];
		char rate[TAF_IAS_DUMP_STRING_LEN];
		char pcent[TAF_IAS_DUMP_STRING_LEN];

		if ((has_stats & (1 << tid)) == 0) {
			continue;
		}
		stats = &tid_stats[tid];

		if (!stats->active) {
			continue;
		}

		if (output == FALSE) {
			char* admit;
			char* tech;

			if (SCB_GE_HE_ULMU_ADM(scb_taf->scb)) {
				if (taf_ul) {
					admit = "";
				} else {
					admit = "not taf but ";
				}
				tech = SCB_HE_ULMMU_ADM(scb_taf->scb) ? "mimo" : "ofdma";
			} else {
				admit = "non ";
				tech = "su";
			}

			bcm_bprintf(b, "\n%striggered ul-%s traffic%s", admit, tech,
					ul_tid_ignore ? " (unified tid)" : "");

			bcm_bprintf(b, "\n    rx tid: ");

			bcm_bprintf(b, "pktlen min /  avg /  max,"
				" rx agg avg/max, rx pkts/s, rx aggpkts/s");

			bcm_bprintf(b, ", trgnls/s, trgr/s, trgr/rel,  sudur,    mu,"
				" airtime");

			bcm_bprintf(b, ",     rx tput/s,   rx phy rate");

			bcm_bprintf(b, "\n");
			output = TRUE;
		}

		bcm_bprintf(b, "         %u: ", tid);

		bcm_bprintf(b, "     %5u /%5u /%5u,  %8u /%3u,  %8u,  %11u",
			stats->rx.pktlen.min,
			stats->rx.pktlen.avg, stats->rx.pktlen.max,
			stats->rx.mon.aggn, stats->rx.mon.aggn_max,
			stats->rx.mon.ppkts, stats->rx.mon.apkts);

		bcm_bprintf(b, ", %6u.%1u, %6u, %6u.%1u, %4uus, %2u.%02u, %7s",
			stats->rx.mon.trignull_dcount / 10,
			stats->rx.mon.trignull_dcount % 10,
			(stats->rx.mon.triggers_dcount + 5) / 10,
			stats->rx.mon.triggers_sched_dcount / 10,
			stats->rx.mon.triggers_sched_dcount % 10,
			stats->rx.mon.sudur,
			stats->rx.mon.nusrs_dcount / 100, stats->rx.mon.nusrs_dcount % 100,
			taf_ias_dump_percent_str(pcent, stats->rx.mon.airtime, 0, sizeof(pcent)));

		bcm_bprintf(b, ",  %12s,  %12s",
			taf_ias_dump_rate_str(tput, stats->rx.mon.Kbits, sizeof(tput)),
			taf_ias_dump_rate_str(rate, stats->rx.mon.rate_Kbits, sizeof(rate)));

		bcm_bprintf(b, "\n");
	}
}
#endif /* TAF_ENABLE_RX_MON */

int BCMPAGEABLEFN(taf_ias_dump)(void *handle, struct bcmstrbuf *b)
{
	taf_method_info_t* method = handle;
	wlc_taf_info_t *taf_info = method->taf_info;
	taf_list_t*  list = taf_ias_get_list_head(method);
	bool ul_tid_ignore;
	uint32 now_time;
	taf_traffic_stats_t * tid_stats_inst[TAF_NUM_INSTANCE_ID];
	taf_instance_id_t instance;
	bool is_mlo_map = FALSE;

	BCM_REFERENCE(now_time);
#if !TAF_ENABLE_RX_MON
	BCM_REFERENCE(ul_tid_ignore);
#endif
	if (!taf_info->enabled) {
		bcm_bprintf(b, "taf must be enabled first\n");
		return BCME_OK;
	}
	if (taf_info->bypass) {
		bcm_bprintf(b, "taf is bypassed\n");
	}

	TAF_ASSERT(TAF_TYPE_IS_IAS(method->type));

	expl_memset(tid_stats_inst, 0, sizeof(tid_stats_inst));

	for (instance = TAF_INSTANCE_ID_LOCAL; instance < TAF_NUM_INSTANCE_ID; instance ++) {
		tid_stats_inst[instance] =
			MALLOC(TAF_WLCT(taf_info)->pub->osh, NUMPRIO * sizeof(taf_traffic_stats_t));

		if (!tid_stats_inst[instance]) {
			WL_TAFERR(TAF_WLCT(taf_info), "malloc fail for stats %d\n", instance);
			break;
		}

#if TAF_ENABLE_DELEGATE
		if (!TAB_ENABLED(taf_info) || !WLC_IS_MLC_MAIN(TAF_WLCT(taf_info))) {
			break;
		}
#endif
	}

	if (tid_stats_inst[TAF_INSTANCE_ID_LOCAL] == NULL) {
		return BCME_NOMEM;
	}

	if (TAB_ENABLED(taf_info)) {
#if TAF_ENABLE_TAB
		bcm_bprintf(b, "[tab");
#endif
#if TAF_ENABLE_DELEGATE
		bcm_bprintf(b, DGATE_IDXF DGATE_COMMA DGATE_IDX(TAF_WLCT(taf_info)));
#endif
#if TAF_ENABLE_TAB
		bcm_bprintf(b, "]\n");
#endif
	}
	bcm_bprintf(b, "%s count %d, high = %uus, low = %uus, r_t_s 0x%x\n",
		TAF_SCHED_NAME(method), method->counter,
		ias_cfg(method).high, ias_cfg(method).low,
		TAF_R_T_S_DEBUG_VALUE(method));

	method->counter = 0;

	taf_ias_group_dump(taf_info, b);
	now_time = TAF_IAS_NOWTIME(method);
	WL_TAFM1(method, "%u\n", now_time);

#if TAF_ENABLE_UL
	ul_tid_ignore = TAF_OFDMA_OPT(method, ULTID_IGNRE);
#elif TAF_ENABLE_RX_MON
	ul_tid_ignore = TAF_OPT(method, ULTID_IGNRE);
#endif
	while (list) {
		taf_scb_cubby_t *scb_taf = list->scb_taf;
		taf_list_type_t type = list->type;
		taf_scheduler_scb_stats_t* scb_stats = &scb_taf->info.scb_stats;
		taf_traffic_stats_t *stats;
		int tid;
		bool output = FALSE;
		taf_traffic_map_t has_stats[TAF_NUM_INSTANCE_ID];
#ifdef TAF_DBG
		taf_rspec_index_t rindex;
#endif /* TAF_DBG */

#if TAF_ENABLE_DELEGATE
		is_mlo_map = TAB_ENABLED(taf_info) && WLC_IS_MLC_MAIN(TAF_WLCT(taf_info)) &&
			SCB_IS_MLO(scb_taf->scb);
#endif

#if TAF_ENABLE_MLO_V1
		if (!TAB_ENABLED(taf_info) && TAF_IS_MLO_V1_MAP(taf_info) &&
			TAF_IS_MLO(scb_taf)) {

			char pcent[TAF_IAS_DUMP_STRING_LEN];

			bcm_bprintf(b, "---\n"MACF"%s %s score %4u  (fairness %6s) %s "
				"MLO links %s%s%s\n",
				TAF_ETHERC(scb_taf), TAF_GET_RSB(scb_taf) ? "-R":"",
				TAF_TYPE(type),
				scb_stats->ias.data.relative_score[type],
				taf_ias_dump_percent_str(pcent,
					scb_taf->info.scb_stats.ias.data.fairness[type],
					TAF_SCORE_IAS_REL_MAX, sizeof(pcent)),
				scb_taf->info.inoperative ? " PS ":"",
				(scb_taf->active_mlo_link_bmp&0x1) ? " M:":" ",
				(scb_taf->active_mlo_link_bmp&0x2) ? "A0:":"",
				(scb_taf->active_mlo_link_bmp&0x4) ? "A1":"");
		} else /* fall through to !TAF_ENABLE_MLO_V1 case */
#endif /* TAF_ENABLE_MLO_V1 */
		{
			char pcent[TAF_IAS_DUMP_STRING_LEN];

			bcm_bprintf(b, "---\n"MACF"%s %s score %4u (fairness %6s) %s",
				TAF_ETHERC(scb_taf), TAF_GET_RSB(scb_taf) ? "-R" : "",
				TAF_TYPE(type), scb_stats->ias.data.relative_score[type],
				taf_ias_dump_percent_str(pcent,
					scb_taf->info.scb_stats.ias.data.fairness[type],
					TAF_SCORE_IAS_REL_MAX, sizeof(pcent)),
				scb_taf->info.inoperative ? " PS":"");

			taf_mlo_info(scb_taf, b);
#if TAF_ENABLE_TAB
			if (TAF_IS_L1_DATABLOCKED(scb_taf) || TAF_IS_L2_DATABLOCKED(scb_taf)) {
				bcm_bprintf(b, "%s%s datablock",
					TAF_IS_L1_DATABLOCKED(scb_taf) ? " L1" : "",
					TAF_IS_L2_DATABLOCKED(scb_taf) ? "/L2" : "");
			}
#endif
			bcm_bprintf(b, "\n");
		}

#ifdef TAF_DBG
		if (TAF_TYPE_IS_DL(type)) {
			char tput[TAF_IAS_DUMP_STRING_LEN];
			bool c = FALSE;

			if (scb_taf->info.inoperative && scb_stats->ias.debug.ps_enter) {
				uint32 ps_elapsed = now_time - scb_stats->ias.debug.ps_enter;
				bcm_bprintf(b, "(ongoing %s)",
					taf_ias_dump_time_delay(tput, ps_elapsed, sizeof(tput)));
				c = TRUE;
			}
			if (scb_stats->ias.debug.ps_count > 0) {
				bcm_bprintf(b, "%sps count %u", c ? ", " : "",
					scb_stats->ias.debug.ps_count);

				scb_stats->ias.debug.ps_count = 0;
				c = TRUE;
			}
			if (scb_stats->ias.debug.ps_total > 0) {
				bcm_bprintf(b, "%sps total time %s", c ? ", " : "",
					taf_ias_dump_time_delay(tput,
					scb_stats->ias.debug.ps_total, sizeof(tput)));

				scb_stats->ias.debug.ps_total = 0;
				c = TRUE;
			}
			if (c) {
				bcm_bprintf(b, "\n");
			}

		}

		if (TAF_TYPE_IS_DL(type)) {
			char tput[TAF_IAS_DUMP_STRING_LEN];
			bool c = FALSE;

			if (scb_stats->ias.debug.zero_data_start != 0) {
				uint32 zero_data_elapsed =
					now_time - scb_stats->ias.debug.zero_data_start;

				bcm_bprintf(b, "no%s data for ongoing %s",
					TAF_TYPE(TAF_TYPE_DL),
					taf_ias_dump_time_delay(tput, zero_data_elapsed,
						sizeof(tput)));
				c = TRUE;
			}
			if (scb_stats->ias.debug.zero_data_max != 0) {
				bcm_bprintf(b, "%smax period no%s data %s", c ? ", " : "",
					TAF_TYPE(TAF_TYPE_DL),
					taf_ias_dump_time_delay(tput,
					scb_stats->ias.debug.zero_data_max, sizeof(tput)));
				scb_stats->ias.debug.zero_data_max = 0;
				c = TRUE;
			}
			if (scb_stats->ias.debug.zero_data_total != 0) {
				bcm_bprintf(b, "%stotal period no%s data %s", c ? ", " : "",
					TAF_TYPE(TAF_TYPE_DL),
					taf_ias_dump_time_delay(tput,
					scb_stats->ias.debug.zero_data_total, sizeof(tput)));
				scb_stats->ias.debug.zero_data_total = 0;
				c = TRUE;
			}
			if (c) {
				bcm_bprintf(b, "\n");
			}
		}
#endif /* TAF_DBG */
		expl_memset(has_stats, 0, sizeof(has_stats));

		/* Calculate stats for each tid first */
		for (tid = 0; TAF_TYPE_IS_DL(type) && tid < NUMPRIO; tid ++) {
			for (instance = TAF_INSTANCE_ID_LOCAL; instance < TAF_NUM_INSTANCE_ID;
				instance++) {
				taf_traffic_stats_t * tid_stats = tid_stats_inst[instance];

				if (tid_stats == NULL) {
					continue;
				}
				if (!is_mlo_map && instance > TAF_INSTANCE_ID_LOCAL) {
					continue;
				}
				stats = &tid_stats[tid];
				stats->kind = TAF_TRAFFIC_STATS_DL;
				stats->instance = instance;
				stats->inc_rsb_stats = FALSE;

				if (taf_ias_traffic_stats(method, scb_taf, tid, stats) == BCME_OK) {
					has_stats[instance] |= (1 << tid);
				}
			}
		}
		/* Display downlink first */
		for (tid = 0; TAF_TYPE_IS_DL(type) && tid < NUMPRIO; tid ++) {
			for (instance = TAF_INSTANCE_ID_LOCAL; instance < TAF_NUM_INSTANCE_ID;
				instance ++) {

				char tput[TAF_IAS_DUMP_STRING_LEN];
				char pcent[TAF_IAS_DUMP_STRING_LEN];
				char intvl[TAF_IAS_DUMP_STRING_LEN];
#if TAF_ENABLE_HIGHPRIO
				char dly_ave[TAF_IAS_DUMP_STRING_LEN];
				char dly_max[TAF_IAS_DUMP_STRING_LEN];
#endif
				taf_ias_sched_data_t *ias_sched;
				taf_traffic_stats_t * tid_stats = tid_stats_inst[instance];

				if (!is_mlo_map && instance > TAF_INSTANCE_ID_LOCAL) {
					continue;
				}
				if (tid_stats == NULL) {
					if (is_mlo_map) {
						bcm_bprintf(b, "instance %d mem alloc fail\n",
							instance);
					}
					continue;
				}

				if ((has_stats[instance] & (1 << tid)) == 0 ||
					!tid_stats[tid].active) {

					if ((instance == TAF_INSTANCE_ID_LOCAL) &&
						(TAF_IS_SUSPENDED(scb_taf, tid, TAF_TYPE_DL) ||
#if TAF_ENABLE_TAB
						TAF_IS_L1_SUSPENDED(scb_taf, tid, TAF_TYPE_DL) ||
#endif
						FALSE)) {

						char * msg;
#if TAF_ENABLE_TAB
						if (TAF_IS_L1_SUSPENDED(scb_taf, tid,
							TAF_TYPE_DL) &&
							!TAF_IS_SUSPENDED(scb_taf, tid,
							TAF_TYPE_DL)) {

							msg = "L1 ";
						} else
#endif
						{
							msg = "";

						}
						bcm_bprintf(b, "         %u  %ssuspend\n",
							tid, msg);
					}
					continue;
				}

				stats = &tid_stats[tid];
				if (!stats->active) {
					continue;
				}

				if (!(ias_sched = TAF_IAS_TID_STATE(scb_taf, tid))) {
					TAF_ASSERT(0);
					continue;
				}

				if (output == FALSE) {
					bcm_bprintf(b, "\n    dl tid:");
#if TAF_ENABLE_DELEGATE
					if (TAB_ENABLED(taf_info) &&
						WLC_IS_MLC_MAIN(TAF_WLCT(taf_info))) {
						bcm_bprintf(b, "i");
					} else
#endif
					{
						bcm_bprintf(b, " ");
					}

					bcm_bprintf(b, " sched intvl/freq, pkt len, "
#if TAF_ENABLE_HIGHPRIO
						"delay (ave/max), "
#endif
						"sched rel, sched bytes / mpdus, "
						"rel npkts/s, rel ppkts/s, "
						"aggsf achvd/max, ");

					if (!TAB_ENABLED(taf_info)) {
						bcm_bprintf(b, "    mu, ");
					}
					bcm_bprintf(b, "airtime,    rel tput/s");
#if TAF_ENABLE_TAB
					bcm_bprintf(b, ",  puq");
#endif
					bcm_bprintf(b, "\n");

					output = TRUE;
				}

				bcm_bprintf(b, "        %c%u",
#if TAF_ENABLE_HIGHPRIO
					ias_sched->rel_stats.data.hpp.count > 0 ? '!' :
					TAF_IAS_INFREQUENT(ias_sched) ? '^' :
#endif
					' ', tid);

#if TAF_ENABLE_DELEGATE
				if (TAB_ENABLED(taf_info) && WLC_IS_MLC_MAIN(TAF_WLCT(taf_info)) &&
					SCB_IS_MLO(scb_taf->scb)) {

					bcm_bprintf(b, ":%d", instance);
				} else
#endif
				{
					bcm_bprintf(b, ": ");
				}

				bcm_bprintf(b, " %10s /%4u, %7u, ",
					taf_ias_dump_time_delay(intvl,
						stats->dl.per_second.interval, sizeof(intvl)),
						stats->dl.per_second.count,
						stats->dl.release.npacket_len);
#if TAF_ENABLE_HIGHPRIO
				bcm_bprintf(b, "%7s/%7s, ",
					taf_ias_dump_time_delay(dly_ave,
						ias_sched->rel_stats.data.hpp.count > 0 ?
						ias_sched->rel_stats.data.hpp.total /
						ias_sched->rel_stats.data.hpp.count : 0,
						sizeof(dly_ave)),
					taf_ias_dump_time_delay(dly_max,
						ias_sched->rel_stats.data.hpp.max,
						sizeof(dly_max)));
#endif /* TAF_ENABLE_HIGHPRIO */
				if (instance == TAF_INSTANCE_ID_LOCAL) {
					bcm_bprintf(b, "%7uus, ",
						TAF_UNITS_TO_MICROSEC(stats->dl.release.units));
				}
#if TAF_ENABLE_DELEGATE
				else {
					bcm_bprintf(b, "        -, ");
				}
#endif

				bcm_bprintf(b, "%11u / %5u,  %10u,  %10u,  %9u /%3u, ",
					stats->dl.release.bytes, stats->dl.release.ppkts,
					stats->dl.per_second.npkts,
					stats->dl.per_second.ppkts,
					stats->dl.aggsf.achvd, stats->dl.aggsf.max);

				if (!TAB_ENABLED(taf_info)) {
					bcm_bprintf(b, " %2u.%02u, ",
						stats->dl.release.nusrs_dcount / 100,
						stats->dl.release.nusrs_dcount % 100);
				}

				if (instance == TAF_INSTANCE_ID_LOCAL) {
					bcm_bprintf(b, "%7s, ", taf_ias_dump_percent_str(pcent,
						stats->dl.per_second.airtime, 0, sizeof(pcent)));
				}
#if TAF_ENABLE_DELEGATE
				else {
					bcm_bprintf(b, "      -, ");
				}
#endif
				bcm_bprintf(b, "%13s", taf_ias_dump_rate_str(tput,
					stats->dl.per_second.Kbits, sizeof(tput)));
#if TAF_ENABLE_HIGHPRIO
				ias_sched->rel_stats.data.hpp.count = 0;
				ias_sched->rel_stats.data.hpp.total = 0;
				ias_sched->rel_stats.data.hpp.max = 0;
#endif
#if TAF_ENABLE_TAB
				bcm_bprintf(b, ", %4u", ias_sched->output_depth);
#endif
				bcm_bprintf(b, "\n");
			}
		}

		output = FALSE;
		expl_memset(has_stats, 0, sizeof(has_stats));

		/* Calculate stats for each tid first */
		for (tid = 0; TAF_TYPE_IS_DL(type) && tid < NUMPRIO; tid ++) {
			taf_traffic_stats_t * tid_stats = tid_stats_inst[TAF_INSTANCE_ID_LOCAL];

			stats = &tid_stats[tid];
			stats->kind = TAF_TRAFFIC_STATS_TX;
			stats->instance = TAF_INSTANCE_ID_LOCAL;
			stats->inc_rsb_stats = FALSE;

			if (taf_ias_traffic_stats(method, scb_taf, tid, stats) == BCME_OK) {
				has_stats[TAF_INSTANCE_ID_LOCAL] |= (1 << tid);
			}
		}

		for (tid = 0; TAF_TYPE_IS_DL(type) && tid < NUMPRIO; tid ++) {
			taf_traffic_stats_t * tid_stats = tid_stats_inst[TAF_INSTANCE_ID_LOCAL];

			if ((has_stats[TAF_INSTANCE_ID_LOCAL] & (1 << tid)) == 0) {
				continue;
			}
			stats = &tid_stats[tid];

			if (!stats->active) {
				continue;
			}
			if (output == FALSE) {
				bcm_bprintf(b, "\n    tx tid:   agg pdus,   agg sdus, "
					"agg len bytes,  duration,  agg packets/s,   nss, "
					"airtime\n");
				output = TRUE;
			}
			bcm_bprintf(b, "         %u: %8u.%1u, %8u.%1u,  %12u,  %6uus,  %13u,"
				"  %1u.%02u,  %3u.%1u%%\n",
				tid, stats->tx.agg.dmpdus / 10, stats->tx.agg.dmpdus % 10,
				stats->tx.agg.dsdus / 10, stats->tx.agg.dsdus % 10,
				stats->tx.agg.bytes, stats->tx.agg.duration,
				stats->tx.agg.apkts,
				stats->tx.mon.nss100 / 100, stats->tx.mon.nss100 % 100,
				stats->tx.mon.airtime / 10,  stats->tx.mon.airtime % 10);
		}

#if TAF_ENABLE_TAB
		output = FALSE;
		expl_memset(has_stats, 0, sizeof(has_stats));

		/* Calculate stats for each tid first */
		for (tid = 0;
			TAB_ENABLED(taf_info) && TAF_TYPE_IS_DL(type) && tid < NUMPRIO; tid ++) {

			taf_ias_sched_data_t *ias_sched = TAF_IAS_TID_STATE(scb_taf, tid);
			taf_traffic_stats_t * tid_stats = tid_stats_inst[TAF_INSTANCE_ID_LOCAL];

			if (!ias_sched) {
				continue;
			}

			stats = &tid_stats[tid];
			stats->kind = TAF_TRAFFIC_STATS_TB;
			stats->instance = TAF_INSTANCE_ID_LOCAL;

			if (taf_ias_traffic_stats(method, scb_taf, tid, stats) == BCME_OK) {
				has_stats[TAF_INSTANCE_ID_LOCAL] |= (1 << tid);
				ias_sched->min_l2 = TAF_MAX_PKTS_INFLIGHT;
				TAF_IAS_SCHED_MINL2(scb_taf, tid);
			}
		}

		for (tid = 0;
			TAB_ENABLED(taf_info) && TAF_TYPE_IS_DL(type) && tid < NUMPRIO; tid ++) {

			char pcent1[TAF_IAS_DUMP_STRING_LEN];
			char pcent2[TAF_IAS_DUMP_STRING_LEN];
			char pcent3[TAF_IAS_DUMP_STRING_LEN];
			char pcent4[TAF_IAS_DUMP_STRING_LEN];
			char val2[TAF_IAS_DUMP_STRING_LEN];
			char val3[TAF_IAS_DUMP_STRING_LEN];
			char intvl[TAF_IAS_DUMP_STRING_LEN];
			taf_traffic_site_t site = taf_ias_get_site(scb_taf, tid);
			taf_traffic_stats_t * tid_stats = tid_stats_inst[TAF_INSTANCE_ID_LOCAL];

			if ((has_stats[TAF_INSTANCE_ID_LOCAL] & (1 << tid)) == 0) {
				continue;
			}
			stats = &tid_stats[tid];

			if (!stats->active) {
				continue;
			}
			if (output == FALSE) {
				bcm_bprintf(b, "\n    tb tid:   tab intvl/freq,  ");

				if (site == TAF_SITE_LOCAL) {
					bcm_bprintf(b, "min_l2,  ");
				}
				bcm_bprintf(b, "tab dur, mu1st, status,   mu rel/st, tab airtime, "
					"reason emptd, "
					"  no_consume, consumed, consume air, tab aggp, aggp dur"
					"%s",
#if TAF_ENABLE_DELEGATE
					site == TAF_SITE_REMOTE ? " [remote]" :
#endif
					"");
				bcm_bprintf(b, "\n");

				output = TRUE;
			}
			bcm_bprintf(b, "        %c%u: %10s /%4u, ",
#if TAF_ENABLE_HIGHPRIO
				stats->tb.release.hpp_count > 0 ? '!' :
#endif
				' ', tid,
				taf_ias_dump_time_delay(intvl, stats->tb.per_second.interval,
				sizeof(intvl)),
				stats->tb.per_second.count);

			if (site == TAF_SITE_LOCAL) {
				bcm_bprintf(b, " %6u, ", stats->tb.min_l2);
			}

			bcm_bprintf(b, "%6uus, %5u, %6u, %2u.%02u/%2u.%02u,     %7s, %4s (%5s), "
				"%4s (%5s), %6uus,     %7s,   %3u.%02u,  %5uus"
				"%c",
				TAF_UNITS_TO_MICROSEC(stats->tb.release.units),
				stats->tb.per_second.mufirst,
				stats->tb.per_second.status,
				stats->tb.release.nusrs_dcount / 100,
				stats->tb.release.nusrs_dcount % 100,
#if TAF_ENABLE_MU_TX
				stats->tb.status.nusrs_dcount / 100,
				stats->tb.status.nusrs_dcount % 100,
#else
				0, 0,
#endif
				taf_ias_dump_percent_str(pcent1, stats->tb.per_second.airtime,
					0, sizeof(pcent1)),
				taf_ias_dump_value_str(val2, stats->tb.status.rate10.reason_empty,
					0, NULL, sizeof(val2)),
				taf_ias_dump_percent_str(pcent2,
					stats->tb.status.pcent.reason_empty,
					10000, sizeof(pcent2)),
				taf_ias_dump_value_str(val3,
					stats->tb.status.rate10.reason_noconsume,
					0, NULL, sizeof(val3)),
				taf_ias_dump_percent_str(pcent3,
					stats->tb.status.pcent.reason_noconsume,
					10000, sizeof(pcent3)),
				TAF_UNITS_TO_MICROSEC(stats->tb.status.units_consumed),
				taf_ias_dump_percent_str(pcent4, stats->tb.status.airtime_consumed,
					0, sizeof(pcent4)),
				stats->tb.status.aggp_per_tab / 100,
				stats->tb.status.aggp_per_tab % 100,
				stats->tb.status.aggp_dur,
				'\n');

#if TAF_ENABLE_HIGHPRIO
			stats->tb.release.hpp_count = 0;
#endif
		}

#endif /* TAF_ENABLE_TAB */

#if TAF_ENABLE_UL
		if (TAF_TYPE_IS_DL(type) && !taf_list_find(scb_taf, TAF_TYPE_UL))
#endif
		{
#if TAF_ENABLE_RX_MON
			taf_traffic_stats_t * tid_stats = tid_stats_inst[TAF_INSTANCE_ID_LOCAL];
			taf_ias_dump_rx_mon(method, scb_taf, tid_stats, b, FALSE, ul_tid_ignore);
#endif
		}

#if TAF_ENABLE_UL
		/* Display uplink information */
		output = FALSE;
		has_stats = 0;

		/* Calculate stats for each tid first */
		for (tid = 0; TAF_TYPE_IS_UL(type) && tid < NUMPRIO; tid ++) {
			if (ul_tid_ignore && tid != TAF_UL_PRIO) {
				continue;
			}
			stats = &tid_stats[tid];
			stats->kind = TAF_TRAFFIC_STATS_UL;
			stats->instance = TAF_INSTANCE_ID_LOCAL;

			if (taf_ias_traffic_stats(method, scb_taf, tid, stats) == BCME_OK) {
				has_stats |= (1 << tid);
			}
		}

		for (tid = 0; TAF_TYPE_IS_UL(type) && tid < NUMPRIO; tid ++) {
			int32 deci_pkts;
			uint32 deci_rel_pkts[2];
			taf_ias_sched_data_t *ias_sched;
			bool neg;

			char tput[TAF_IAS_DUMP_STRING_LEN];
			char adj[TAF_IAS_DUMP_STRING_LEN];
			char pcent[TAF_IAS_DUMP_STRING_LEN];
			char intvl[TAF_IAS_DUMP_STRING_LEN];

			if ((has_stats & (1 << tid)) == 0) {
				continue;
			}

			if (!(ias_sched = TAF_IAS_TID_STATE(scb_taf, tid))) {
				TAF_ASSERT(0);
				continue;
			}
			stats = &tid_stats[tid];

			if (!stats->active) {
				continue;
			}

			/* For taf scheduled stations, display also scheduled target */
			if (output == FALSE) {
				bcm_bprintf(b, "\n    ul tid: sched intvl/freq, ");
#ifdef TAF_DBG
				bcm_bprintf(b, " bump/s, ");
#endif
				bcm_bprintf(b, "sched rel, "
					"sched bytes / (avg/max) mpdus, sched pkts/s, "
					"over dpkts,  txdur,    mu, airtime,  sched tput/s"
					",    adj tput/s");
				bcm_bprintf(b, "\n");
				output = TRUE;
			}

			bcm_bprintf(b, "         %u: %10s /%4u, ", tid,
				taf_ias_dump_time_delay(intvl, stats->ul.per_second.interval,
				sizeof(intvl)), stats->ul.per_second.count);
#ifdef TAF_DBG
			bcm_bprintf(b, "%5u.%1u, ",
				stats->ul.per_second.update_dcount / 10,
				stats->ul.per_second.update_dcount % 10);
#endif
			deci_pkts = taf_ias_sched_ul_deci_overpkts(scb_taf, tid);

			deci_rel_pkts[0] = (10 * stats->ul.release.bytes +
				(stats->ul.pktlen.avg >> 1)) / stats->ul.pktlen.avg;

			deci_rel_pkts[1] = (10 * stats->ul.release.bytes +
				(stats->ul.pktlen.max >> 1)) / stats->ul.pktlen.max;

			if (stats->ul.per_second.Kbits_adj < 0) {
				neg = TRUE;
				stats->ul.per_second.Kbits_adj = -stats->ul.per_second.Kbits_adj;
			} else {
				neg = FALSE;
			}

			bcm_bprintf(b, "%7uus,   %9u / %4u.%1u / %4u.%1u, "
				"%12u,    %s%6u, %4uus, %2u.%02u, %7s,  %12s, %c%12s",
				TAF_UNITS_TO_MICROSEC(stats->ul.release.units),
				stats->ul.release.bytes, deci_rel_pkts[0] / 10,
				deci_rel_pkts[0] % 10,
				deci_rel_pkts[1] / 10, deci_rel_pkts[1] % 10,
				stats->ul.per_second.ppkts,
				deci_pkts < 0 ? "-" : " ", ABS(deci_pkts),
				TAF_UNITS_TO_MICROSEC(ias_sched->ul_txdur),
				stats->ul.release.nusrs_dcount / 100,
				stats->ul.release.nusrs_dcount % 100,
				taf_ias_dump_percent_str(pcent, stats->ul.per_second.airtime,
					0, sizeof(pcent)),
				taf_ias_dump_rate_str(tput, stats->ul.per_second.Kbits,
					0, sizeof(tput)),
				neg ? '-' : '+',
				taf_ias_dump_rate_str(adj, stats->ul.per_second.Kbits_adj,
					sizeof(adj)));

			bcm_bprintf(b, "\n");
		}

		if (TAF_TYPE_IS_UL(type)) {
			taf_ias_dump_rx_mon(method, scb_taf, tid_stats, b, TRUE, ul_tid_ignore);
		}
#endif /* TAF_ENABLE_UL */

#ifdef TAF_DBG
		bcm_bprintf(b, "\n");

		for (rindex = TAF_RSPEC_SU_DL; rindex < TAF_NUM_RATES; rindex++) {
			ratespec_t rspec = scb_stats->global.rdata.rate[rindex].rspec;
			uint32 rate = scb_stats->global.rdata.rate[rindex].rate;
			bool sgi = FALSE;

			if ((rspec == 0 && !TAF_RIDX_NO_RSPEC(rindex)) ||
				((scb_stats->global.rdata.ratespec_mask & (1 << rindex)) == 0)) {
				continue;
			}
#if TAF_ENABLE_UL
			if (TAF_TYPE_IS_UL(type) && !TAF_RIDX_IS_UL(rindex)) {
				continue;
			}
			if (TAF_TYPE_IS_DL(type) && TAF_RIDX_IS_UL(rindex)) {
				continue;
			}
#endif
			if (scb_taf->info.scb_stats.ias.data.ridx_used[type] == rindex) {
				bcm_bprintf(b, ">");
			} else {
				bcm_bprintf(b, " ");
			}

			if (!TAF_RIDX_NO_RSPEC(rindex)) {
				switch ((rspec & WL_RSPEC_ENCODING_MASK) >>
					WL_RSPEC_ENCODING_SHIFT) {

					case WL_RSPEC_ENCODE_HE >> WL_RSPEC_ENCODING_SHIFT:
						sgi = HE_IS_GI_0_8us(RSPEC_HE_LTF_GI(rspec));
						break;
					case WL_RSPEC_ENCODE_VHT >> WL_RSPEC_ENCODING_SHIFT:
					case WL_RSPEC_ENCODE_HT >> WL_RSPEC_ENCODING_SHIFT:
						sgi = RSPEC_ISSGI(rspec);
					default:
						break;
				}
			}
#if TAF_ENABLE_MU_BOOST
			if (TAF_RIDX_IS_BOOST(rindex) &&
				(taf_info->mu_boost == TAF_MUBOOST_FACTOR ||
				taf_info->mu_boost == TAF_MUBOOST_RATE_FACTOR)) {

				bcm_bprintf(b, "ridx %u:                   mu clients %u, "
					"boost factor %u,        rate %7u\n",
					rindex,
					scb_taf->info.scb_stats.global.rdata.mu_clients_count,
					taf_ias_boost_factor(scb_taf), rate);
			} else
#endif /* TAF_ENABLE_MU_BOOST */
#if TAF_ENABLE_UL
			if (TAF_RIDX_IS_UL_STATUS(rindex)) {
				bcm_bprintf(b, "ridx %u: %59s %7u\n",
					rindex, "rate", rate);
			} else
#endif
			{
				bcm_bprintf(b, "ridx %u: rspec 0x%08x, nss %u, bw %3u, mcs %2u, "
					"phy %u, sgi %u, rate %7u\n",
					rindex, rspec, wlc_ratespec_nss(rspec),
					wlc_rspec_bw_mhz(rspec), wlc_ratespec_mcs(rspec),
					(rspec & WL_RSPEC_ENCODING_MASK) >> WL_RSPEC_ENCODING_SHIFT,
					sgi, rate);
			}
		}
		bcm_bprintf(b, "\n");
#endif /* TAF_DBG */
		list = list->next;
	}

	for (instance = TAF_INSTANCE_ID_LOCAL; instance < TAF_NUM_INSTANCE_ID; instance++) {
		if (tid_stats_inst[instance]) {
			MFREE(TAF_WLCT(taf_info)->pub->osh, tid_stats_inst[instance],
			      NUMPRIO * sizeof(taf_traffic_stats_t));
			tid_stats_inst[instance] = 0;
		}
	}
	return BCME_OK;
}

static void taf_ias_unified_reset(taf_method_info_t* method)
{
	taf_ias_group_info_t* ias_info = TAF_IAS_METHOD_GROUP_INFO(method);
	taf_ias_uni_state_t* uni_state;

#if TAF_ENABLE_TAB
	if (method->type == TAF_IAS_TAB) {
		return;
	}
#endif

#if TAF_ENABLE_AGGH
	taf_ias_agghold_reset(method);
#endif
	uni_state = taf_method_get_uni_state(method);

	if (uni_state->was_reset) {
		return;
	}

	WL_TAFM1(method, "\n");

#if TAF_ENABLE_TAB
	uni_state->tab_req = 0;
#endif
#if TAF_ENABLE_DELEGATE
	uni_state->remote_blocked = FALSE;
#endif
	TAF_SET_UNI_TRIGGER_CAUSE(method->taf_info, uni_state, TAF_TRIGGER_NONE);
	uni_state->star_packet_received = FALSE;
	uni_state->resch_retriggered = FALSE;
	uni_state->super_sched_last = 0;

	uni_state->pairing_id = 0;
	uni_state->last_paired[TAF_TYPE_DL] = 0;
#if TAF_ENABLE_UL
	uni_state->last_paired[TAF_TYPE_UL] = 0;
#endif
	uni_state->prev_resched_index = -1;
	uni_state->resched_units[0] = 0;
	uni_state->resched_units[1] = 0;
	uni_state->resched_index[0] = ias_info->tag_star_index;
	uni_state->cycle_now = 0;
	uni_state->cycle_next = 0;
	uni_state->cycle_ready = 0;
	uni_state->barrier_req = 0;
	uni_state->solo_release = FALSE;

#if TAF_ENABLE_NAR
	uni_state->nar_traffic_map = 0;
#endif

	ias_info->ncount_flow_max = 0;
	ias_info->ncount_flow_max_last = 0;
	ias_info->ncount_flow_active = 0;
	ias_info->ncount_flow_active_last = 0;
	ias_info->ncount_ias_flow_active = 0;
	ias_info->ncount_ias_flow_active_last = 0;
	ias_info->ncount_station_active = 0;
	ias_info->ncount_station_active_last = 0;
	ias_info->throttle = FALSE;
	ias_info->retrig_barrier_wait = FALSE;
	ias_info->retrig_resch = FALSE;
	ias_info->retrig_resch_wait_widx = FALSE;
	ias_info->last_retrig_resch_endtime = 0;
	ias_info->ias_state = TAF_IAS_CYCLE_RESET;

	uni_state->high[IAS_INDEXM(method)] = ias_cfg(method).high;
	uni_state->low[IAS_INDEXM(method)] = ias_cfg(method).low;

#if TAF_ENABLE_HIGHPRIO
	uni_state->hpp_only = FALSE;
	uni_state->hpp_available = 0;

	expl_memset(&uni_state->hpp, 0, sizeof(uni_state->hpp));
#endif
	expl_memset(&ias_info->data, 0, sizeof(ias_info->data));
	expl_memset(&ias_info->debug, 0, sizeof(ias_info->debug));
	expl_memset(&uni_state->real, 0, sizeof(uni_state->real));
	expl_memset(&uni_state->data, 0, sizeof(uni_state->data));
	expl_memset(&uni_state->total, 0, sizeof(uni_state->total));
	expl_memset(&uni_state->extend, 0, sizeof(uni_state->extend));
	expl_memset(&uni_state->cumul_units, 0, sizeof(uni_state->cumul_units));
	expl_memset(&uni_state->total_sched_units, 0, sizeof(uni_state->total_sched_units));
	expl_memset(&uni_state->total_units_in_transit, 0,
		sizeof(uni_state->total_units_in_transit));
#if TAF_ENABLE_DELEGATE
	expl_memset(&uni_state->remote_units_in_transit, 0,
		sizeof(uni_state->remote_units_in_transit));
#if TAF_ENABLE_HIGHPRIO
	expl_memset(&uni_state->remote_hpp_units_in_transit, 0,
		sizeof(uni_state->remote_hpp_units_in_transit));
#endif /* TAF_ENABLE_HIGHPRIO */
#endif /* TAF_ENABLE_DELEGATE */
#if TAF_ENABLE_MU_TX
	expl_memset(&uni_state->active_mu_count, 0, sizeof(uni_state->active_mu_count));
#endif
#if TAF_ENABLE_MU_BOOST
	expl_memset(&uni_state->dl.active_mimo_count, 0, sizeof(uni_state->dl.active_mimo_count));
	expl_memset(&uni_state->dl.max_mimo_count, 0, sizeof(uni_state->dl.max_mimo_count));
#endif
	uni_state->was_reset++;
#if TAF_ENABLE_MLO_V1
	if (!TAB_ENABLED(method->taf_info)) {
		uni_state->mlo_window_bmp = method->taf_info->active_mlo_link_bmp;
	}
#endif

	TAF_READY_TO_SCHEDULE_SET(method, TAF_RTS_TID_ALL);

	WL_TAFM1(method, "r_t_s 0x%x\n", TAF_R_T_S_DEBUG_VALUE(method));
}

static void taf_ias_upd_ts2_scb_flag(taf_scb_cubby_t *scb_taf)
{
	struct scb* scb = scb_taf->scb;

	scb->flags4 &= ~(SCB4_TS_MASK);

	switch (scb_taf->method->type) {
		case TAF_EBOS:
			scb->flags4 |= SCB4_TS_EBOS;
			break;
		case TAF_ATOS:
			scb->flags4 |= SCB4_TS_ATOS;
			break;
		case TAF_ATOS2:
			scb->flags4 |= SCB4_TS_ATOS2;
			break;
#if TAF_MORE_ATOS
		case TAF_ATOS3:
			scb->flags4 |= SCB4_TS_ATOS3;
			break;
		case TAF_ATOS4:
			scb->flags4 |= SCB4_TS_ATOS4;
			break;
#endif
		default:
			break;
	}

#if TAF_ENABLE_NSS_ROTN
	scb_taf->nss_req_hist = 0;
	scb_taf->bit_pos = (TAF_NSS2_REQ_HIST_WINDOW - 1);
#endif
}

static int taf_ias_sched_reset(taf_method_info_t* method, taf_scb_cubby_t *scb_taf, int tid,
	taf_source_type_t s_idx)
{
	wlc_taf_info_t* taf_info = method->taf_info;
	taf_ias_sched_data_t *ias_sched = TAF_IAS_TID_STATE(scb_taf, tid);

	TAF_ASSERT(ias_sched);

	if (!ias_sched) {
		return BCME_ERROR;
	}

#if TAF_ENABLE_TAB
	if (TAF_SOURCE_IS_LEVEL1(s_idx)) {
		TAF_CLEAR_L2_ALLOW(scb_taf, tid);
	}
	ias_sched->min_l2 = TAF_MAX_PKTS_INFLIGHT;
	TAF_IAS_SCHED_MINL2(scb_taf, tid);

	ias_sched->puq_clearing = FALSE;
	ias_sched->puq_clear_short_timestamp = 0;
	ias_sched->lock_out_short_timestamp = 0;
	ias_sched->last_inflight = 0;
#endif
	if (TAF_IAS_SOURCE_ENABLED(ias_sched, s_idx)) {
		void* src_h = TAF_GET_SRC_HANDLE(taf_info, s_idx);
		TAF_ASSERT(src_h);

		WL_TAFM1(method, "reset %s for "MACF"%s tid %u\n", TAF_SOURCE_NAME(s_idx),
			TAF_ETHERC(scb_taf), TAF_TYPE(TAF_SRC_TO_TYPE(s_idx)), tid);

		ias_sched->handle[s_idx].scbh =
			taf_info->funcs[s_idx].scb_h_fn(src_h, TAF_GET_FLOWID(scb_taf));
		ias_sched->handle[s_idx].tidh =
			taf_info->funcs[s_idx].tid_h_fn(src_h, ias_sched->handle[s_idx].scbh, tid);

		ias_cfg(method).tid_active |= (1 << tid);
		scb_taf->info.traffic.map[s_idx] |= (1 << tid);

		if (TAF_SOURCE_IS_DL(s_idx)) {
			taf_instance_id_t instance;

			ias_sched->rel_stats.data.calc_timestamp[TAF_STAT_DL] =
				TAF_IAS_NOWTIME(method);
			/* initial bias in packet averaging initialisation */
			ias_sched->rel_stats.data.pkt_size_mean[TAF_STAT_DL] =
				TAF_PKT_SIZE_DEFAULT_DL;

			expl_memset(&ias_sched->rel_stats.data.release, 0,
			       sizeof(ias_sched->rel_stats.data.release));

			for (instance = TAF_INSTANCE_ID_LOCAL; instance < TAF_NUM_INSTANCE_ID;
					instance++) {

				ias_sched->rel_stats.data.release.nexus[instance].total_ncount =
					4 * TAF_STATS_QNTM;
				ias_sched->rel_stats.data.release.nexus[instance].total_bytes =
					4 * TAF_PKT_SIZE_DEFAULT_DL;
#if TAF_ENABLE_DELEGATE
				if (!TAB_ENABLED(taf_info) || !TAF_IS_MLO(scb_taf) ||
					!WLC_IS_MLC_MAIN(TAF_WLCT(taf_info))) {

					break;
				}
#endif
			}
		}
#if TAF_ENABLE_UL
		if (TAF_SOURCE_IS_UL(s_idx)) {
			expl_memset(&ias_sched->rel_stats.data.ul, 0,
			       sizeof(ias_sched->rel_stats.data.ul));
		}
#endif
		taf_ias_flush_rspec(scb_taf);

		WL_TAFM1(method, "ias_sched for "MACF"%s tid %u source %s reset "
			"r_t_s 0x%x\n",  TAF_ETHERC(scb_taf), TAF_TYPE(TAF_SRC_TO_TYPE(s_idx)), tid,
			TAF_SOURCE_NAME(s_idx),
			TAF_R_T_S_DEBUG_VALUE(method));

	} else {
		ias_sched->handle[s_idx].scbh = NULL;
		ias_sched->handle[s_idx].tidh = NULL;

		WL_TAFM1(method, "ias_sched for "MACF"%s tid %u source %s unused r_t_s 0x%x\n",
			TAF_ETHERC(scb_taf), TAF_TYPE(TAF_SRC_TO_TYPE(s_idx)), tid,
			TAF_SOURCE_NAME(s_idx),
			TAF_R_T_S_DEBUG_VALUE(method));

	}
#if TAF_ENABLE_HIGHPRIO
	taf_ias_sched_highp(method, scb_taf, tid, TAF_TYPE_DL);
#if TAF_ENABLE_UL
	taf_ias_sched_highp(method, scb_taf, tid, TAF_TYPE_UL);
#endif
#endif /* TAF_ENABLE_HIGHPRIO */
	return BCME_OK;
}

static int taf_ias_tid_remove(taf_method_info_t* method, taf_scb_cubby_t *scb_taf, int tid)
{
	taf_ias_sched_data_t *ias_sched = TAF_IAS_TID_STATE(scb_taf, tid);

	TAF_ASSERT(ias_sched);
	if (ias_sched) {
#if TAF_ENABLE_TAB
		taf_ias_uni_state_t* uni_state = taf_method_get_uni_state(method);
		/* when UL is supported by TAB, replace by 'type' loop */
		const taf_list_type_t type = TAF_TYPE_DL;

		if (uni_state->tab_req > 0 && (TAF_LIST(scb_taf, type).tab & (1 << tid)) &&
			ias_sched->tab_config[type].units > 0) {

			if (ias_sched->tab_config[type].cancel ||
				ias_sched->tab_config[type].puq_ps_clear) {

				WL_TAFERR(TAF_WLCM(method), MACF" tid %u: cancel %d, "
					"puq_clear %d\n",
					TAF_ETHERC(scb_taf), tid,
					ias_sched->tab_config[type].cancel,
					ias_sched->tab_config[type].puq_ps_clear);
			}

			TAF_ASSERT(TAF_TYPE_IS_DL(type)); /* UL not supported yet */
			TAF_CLEAR_DONTQ(scb_taf, tid);
			TAF_LIST(scb_taf, type).tab &= ~(1 << tid);

			if (!ias_sched->tab_config[TAF_TYPE_DL].puq_ps_clear) {
				taf_ias_traffic_lost(method, scb_taf, tid,
					ias_sched->tab_config[type].units,
					ias_sched->tab_config[type].index,
					ias_sched->tab_config[type].important,
					ias_sched->tab_config[type].hpp_only,
					ias_sched->tab_config[type].remote, type);
			}

			uni_state->tab_req --;
		}
#endif /* TAF_ENABLE_TAB */
#if TAF_IAS_STATIC_CONTEXT
		WL_TAFM2(method, "ias_sched for "MACF" tid %u reset NULL (in flight count %u)\n",
			TAF_ETHERC(scb_taf), tid, TAF_SCB_PKTS_IN_FLT(scb_taf, tid));
#else
		WL_TAFM2(method, "ias_sched for "MACF" tid %u destroyed (in flight count %u)\n",
			TAF_ETHERC(scb_taf), tid, TAF_SCB_PKTS_IN_FLT(scb_taf, tid));
		taf_sched_data_free(method, scb_taf, tid, sizeof(*ias_sched));
#endif
		TAF_CUBBY_TIDINFO_P(scb_taf, tid) = NULL;
	}
	scb_taf->info.tid_enabled &= ~(1 << tid);
	scb_taf->info.traffic.est_units[TAF_TRAFFIC_LEVEL1][TAF_TYPE_DL][tid] = 0;
	scb_taf->info.traffic.available[TAF_TRAFFIC_LEVEL1][TAF_TYPE_DL] &= ~(1 << tid);
#if TAF_ENABLE_TAB
	scb_taf->info.traffic.est_units[TAF_TRAFFIC_LEVEL2][TAF_TYPE_DL][tid] = 0;
	scb_taf->info.traffic.available[TAF_TRAFFIC_LEVEL2][TAF_TYPE_DL] &= ~(1 << tid);
#endif
#if TAF_ENABLE_UL
	scb_taf->info.traffic.est_units[TAF_TRAFFIC_LEVEL1][TAF_TYPE_UL][tid] = 0;
	scb_taf->info.traffic.available[TAF_TRAFFIC_LEVEL1][TAF_TYPE_UL] &= ~(1 << tid);
#if TAF_ENABLE_TAB
	scb_taf->info.traffic.available[TAF_TRAFFIC_LEVEL2][TAF_TYPE_UL] &= ~(1 << tid);
#endif
#endif /* TAF_ENABLE_UL */
#if TAF_ENABLE_SQS_PULL
	if ((TAF_STATE_MARKUP_PKTS(method->taf_info)) &&
		((scb_taf->info.pkt_pull[TAF_INSTANCE_ID_LOCAL].request[tid] > 0) ||
		(scb_taf->info.pkt_pull_map[TAF_INSTANCE_ID_LOCAL] & (1 << tid)))) {

		wlc_taf_info_t * taf_info = method->taf_info;

		WL_TAFM1(method, "pkt pull req for "MACF" tid %u was %u, total pull count %u, "
			"reset\n", TAF_ETHERC(scb_taf), tid,
			scb_taf->info.pkt_pull[TAF_INSTANCE_ID_LOCAL].request[tid],
			taf_info->total_pull_rqsts[TAF_INSTANCE_ID_LOCAL]);

		taf_pkt_pull_upd(taf_info, scb_taf, tid,
			scb_taf->info.pkt_pull[TAF_INSTANCE_ID_LOCAL].request[tid],
			TAF_INSTANCE_ID_LOCAL);
	}
#endif /* TAF_ENABLE_SQS_PULL */
	return BCME_OK;
}

#if TAF_ENABLE_HIGHPRIO
static int BCMFASTPATH taf_ias_notify_highp(void *handle, taf_scb_cubby_t *scb_taf, int tid,
	taf_source_type_t s_idx)
{
	taf_method_info_t* method = (taf_method_info_t*) handle;
	taf_ias_uni_state_t* uni_state = taf_method_get_uni_state(method);
	taf_list_type_t type = TAF_SRC_TO_TYPE(s_idx);

	if (!TAF_TYPE_IS_DL(type)) {
		/* to do */
		TAF_ASSERT(0);
		return BCME_ERROR;
	}

#if TAF_ENABLE_TAB
	if (!TAF_SOURCE_IS_LOCAL(s_idx)) {
		TAF_ASSERT(0);
	}
#endif

	scb_taf->info.dl_notify &= ~(1 << tid);

	taf_ias_hpp_data(method, scb_taf, tid, TRUE);
#ifdef TAF_DBG
	taf_ias_zero_data(method, scb_taf, FALSE);
#endif

#if TAF_ENABLE_DELEGATE
	wlc_taf_info_t* taf_info = method->taf_info;
	if (TAB_ENABLED(taf_info) && WLC_IS_MLC_MAIN(TAF_WLCT(taf_info)) &&
		TAF_IS_MLO(scb_taf)) {

		uint8 otherlinkmap = (TAF_MLO_ASSOC_BMP(scb_taf) & ~MAP_BIT);

		if (otherlinkmap) {
			WL_TAFT1(taf_info, MACF" tid %u remote trigger 0x%x\n",
				TAF_ETHERC(scb_taf), tid, otherlinkmap);
			wlc_taf_delegate_map_notify_aap_highp(method->taf_info);
		}

		if (!(TAF_MLO_ASSOC_BMP(scb_taf) & MAP_BIT)) {
			WL_TAFM2(method, MACF"%s tid %u %s MAP is not assoc\n", TAF_ETHERC(scb_taf),
				TAF_TYPE(type), tid, TAF_SOURCE_NAME(s_idx));
			return BCME_OK;
		}
	}
#endif /* TAF_ENABLE_DELEGATE */

	scb_taf->info.hpp_available |= (1 << tid);

	if (!scb_taf->info.inoperative && !TAF_IS_SUSPENDED(scb_taf, tid, type)) {
		uni_state->hpp_available |= (1 << tid);
	}

	WL_TAFM2(method, MACF"%s tid %u %s%s\n", TAF_ETHERC(scb_taf),
		TAF_TYPE(type), tid, TAF_SOURCE_NAME(s_idx),
		scb_taf->info.inoperative ? " PS":"");

	taf_ias_retrig_start(method->taf_info, TAF_TIME_LOWLAT_HIGH_DEFAULT, NULL);

	return BCME_OK;
}

static int BCMFASTPATH taf_ias_sched_highp(void *handle, taf_scb_cubby_t *scb_taf, int tid,
	taf_list_type_t type)
{
	taf_method_info_t* method = (taf_method_info_t*) handle;
	taf_ias_sched_data_t *ias_sched = TAF_IAS_TID_STATE(scb_taf, tid);

	if (!TAF_TYPE_IS_DL(type) || (ias_sched = TAF_IAS_TID_STATE(scb_taf, tid)) == NULL) {
		return BCME_ERROR;
	}

	switch (method->type) {
		case TAF_EBOS:
			TAF_IAS_IMPORTANT(ias_sched) = 1;
			break;

		case TAF_ATOS:
			if (TAF_OPT(method, HIGHPRIO)) {
				if (TAF_GET_DLLSA_TID(scb_taf, tid)) {
					/* if downlink flow is LSA, mark it as important. */
					TAF_IAS_IMPORTANT(ias_sched) = 1;
				} else {
					TAF_IAS_IMPORTANT(ias_sched) = 0;
				}

				if (TAF_GET_DLTXTLSA_TID(scb_taf, tid)) {
					/* if ullink flow as LSA and DL Txthrtle is enabled,
					 * then enable txthrottle.
					 */
					TAF_IAS_TXTHRTLE(ias_sched) = 1;
				} else {
					TAF_IAS_TXTHRTLE(ias_sched) = 0;
				}

			} else {
				TAF_IAS_IMPORTANT(ias_sched) = 0;
				TAF_IAS_TXTHRTLE(ias_sched) = 0;
			}
			break;

		default:
			/* eg TAF_ATOS2 which is low priority network */
			TAF_IAS_IMPORTANT(ias_sched) = 0;
			TAF_IAS_TXTHRTLE(ias_sched) = 0;
			break;
	}

	scb_taf->info.dl_notify = scb_taf->info.tid_enabled & scb_taf->info.dllsa;
	return BCME_OK;
}
#endif /* TAF_ENABLE_HIGHPRIO */

static int taf_ias_sched_init(taf_method_info_t* method, taf_scb_cubby_t *scb_taf, int tid)
{
	taf_ias_sched_data_t *ias_sched = NULL;

	TAF_ASSERT(TAF_CUBBY_TIDINFO(scb_taf, tid) == NULL);

#if TAF_IAS_STATIC_CONTEXT
	ias_sched = (taf_ias_sched_data_t*) &scb_taf->info.static_context[tid][0];
	expl_memset(ias_sched, 0, sizeof(*ias_sched));

	WL_TAFM2(method, "ias_sched for "MACF" tid %u static assigned\n", TAF_ETHERC(scb_taf), tid);
#else
	ias_sched = (taf_ias_sched_data_t*) taf_sched_data_alloc(method, scb_taf,
		tid, sizeof(*ias_sched));

	if (!ias_sched) {
		WL_TAFERR(TAF_WLCM(method), "malloc fail (%u)\n", (uint32)sizeof(*ias_sched));
		return BCME_NOMEM;
	}
	WL_TAFM2(method, "ias_sched for "MACF" tid %u created, ias_sched %p\n",
		TAF_ETHERC(scb_taf), tid, ias_sched);
#endif /* TAF_IAS_STATIC_CONTEXT */

	TAF_CUBBY_TIDINFO_P(scb_taf, tid) = ias_sched;

#if TAF_ENABLE_TAB
	ias_sched->min_l2 = TAF_MAX_PKTS_INFLIGHT;
	TAF_IAS_SCHED_MINL2(scb_taf, tid);
#endif

	scb_taf->info.tid_enabled |= (1 << tid);

#if TAF_ENABLE_HIGHPRIO
	taf_ias_sched_highp(method, scb_taf, tid, TAF_TYPE_DL);
#if TAF_ENABLE_UL
	taf_ias_sched_highp(method, scb_taf, tid, TAF_TYPE_UL);
#endif
#endif /* TAF_ENABLE_HIGHPRIO */
	return BCME_OK;
}

#if TAF_ENABLE_DELEGATE

static void BCMFASTPATH
taf_ias_flow_database_update_l2(taf_method_info_t *method, taf_scb_cubby_t *scb_taf, int tid)
{
	wlc_taf_info_t *taf_info = method->taf_info;

	if (TAB_ENABLED(taf_info) && !SCB_IS_UNUSABLE(scb_taf->scb) &&
		SCB_MLD_MLINK(scb_taf->scb) && WLC_IS_MLC_MAIN(TAF_WLCT(taf_info))) {

		uint16 l2_count = 0;
		const taf_source_type_t s_idx = TAF_SOURCE_PUQ;

		taf_ias_sched_data_t* ias_sched = TAF_IAS_TID_STATE(scb_taf, tid);

		if (ias_sched && TAF_IAS_SOURCE_ENABLED(ias_sched, s_idx)) {
#if 0000
			// Alternative 1, use proper pktqlen fn
			void *srch = TAF_GET_SRC_HANDLE(taf_info, s_idx);

			l2_count = taf_info->funcs[s_idx].pktqlen_fn(srch,
					ias_sched->handle[s_idx].scbh,
					ias_sched->handle[s_idx].tidh,
					TAF_IAS_NOWTIME(method),
					&TAF_IAS_PKT_SIZE(ias_sched, TAF_TYPE_DL),
					&ias_sched->aggsf[TAF_SOURCE_SITE(s_idx)]);
#else
			// Alternative 2, peek into SCB directly. Saves ~30 cycles, but needs
			// to be kept in sync with pktqlen_fn. Less maintainable.
			l2_count = TAF_SCB_PKTS_IN_FLT(scb_taf, tid);
#endif
		}
		wlc_taf_delegate_database_update_flow_l2(taf_info->delegate_info,
			TAF_GET_FLOWID(scb_taf), tid, l2_count);
	}
}

#define TAF_FLOW_DATABASE_UPDATE_L2(_meth, _scb_taf, _tid) \
	taf_ias_flow_database_update_l2(_meth, _scb_taf, _tid)
#else
#define TAF_FLOW_DATABASE_UPDATE_L2(_meth, _scb_taf, _tid)
#endif /* TAF_ENABLE_DELEGATE */

bool taf_ias_link_state(void *handle, taf_scb_cubby_t* scb_taf, int tid, taf_source_type_t s_idx,
	taf_link_state_t state)
{
	taf_method_info_t* method = handle;
	struct scb* scb = NULL;
	int status = BCME_OK;
	taf_ias_sched_data_t* ias_sched;

	BCM_REFERENCE(scb);

	TAF_ASSERT(scb_taf || (state == TAF_LINKSTATE_NOT_ACTIVE) ||
		(state == TAF_LINKSTATE_REMOVE));

	if (!scb_taf) {
		return FALSE;
	}

	scb = scb_taf->scb;

	if (s_idx >= TAF_SOURCE_UNDEFINED) {
		if (state == TAF_LINKSTATE_HARD_RESET) {
			taf_ias_unified_reset(method);
		}
		return FALSE;
	}
	ias_sched = TAF_IAS_TID_STATE(scb_taf, tid);

	switch (state) {
		case TAF_LINKSTATE_INIT:
			if (!ias_sched) {
				status = taf_ias_sched_init(method, scb_taf, tid);
				if (status == BCME_OK) {
					ias_sched = TAF_IAS_TID_STATE(scb_taf, tid);
				}
			}
			if (ias_sched) {
				scb_taf->info.linkstate[s_idx][tid] = state;
			}
			break;

		case TAF_LINKSTATE_ACTIVE:
#if TAF_ENABLE_TAB
			if (TAF_SOURCE_IS_LEVEL1(s_idx)) {
				TAF_CLEAR_L2_ALLOW(scb_taf, tid);
			}
			if (TAF_SOURCE_IS_LEVEL2(s_idx)) {
				taf_ias_retrig_start(method->taf_info, 0, NULL);

			}
#endif
			if (scb_taf->info.linkstate[s_idx][tid] == TAF_LINKSTATE_NONE) {
				if (!ias_sched) {
					status = taf_ias_sched_init(method, scb_taf, tid);
					if (status == BCME_OK) {
						ias_sched = TAF_IAS_TID_STATE(scb_taf, tid);
					}
				}
			}
			if (ias_sched) {
				ias_sched->source_used |= (1 << s_idx);
				status = taf_ias_sched_reset(method, scb_taf, tid, s_idx);
				WL_TAFM2(method, "ias_sched for "MACF" tid %u %s active\n",
					TAF_ETHERC(scb_taf), tid, TAF_SOURCE_NAME(s_idx));
				scb_taf->info.linkstate[s_idx][tid] = state;
			}
#if TAF_ENABLE_HIGHPRIO
			taf_ias_sched_highp(method, scb_taf, tid, TAF_TYPE_DL);
#if TAF_ENABLE_UL
			taf_ias_sched_highp(method, scb_taf, tid, TAF_TYPE_UL);
#endif
#endif /* TAF_ENABLE_HIGHPRIO */
			break;

		case TAF_LINKSTATE_NOT_ACTIVE:
			if (ias_sched) {
				ias_sched->source_used &= ~(1 << s_idx);
				status = taf_ias_sched_reset(method, scb_taf, tid, s_idx);
#if TAF_ENABLE_DELEGATE
				/* cancel any pending tab reqs for delegate2 */
				if (TAF_SOURCE_IS_DELEGATE2(s_idx) &&
					(TAF_LISTDL(scb_taf).tab & (1 << tid))) {
					ias_sched->tab_config[TAF_TYPE_DL].cancel = 1;
				}
#endif /* TAF_ENABLE_DELEGATE */
			}
			scb_taf->info.linkstate[s_idx][tid]  = state;
			WL_TAFM2(method, "ias_sched for "MACF" tid %u %s now inactive\n",
				TAF_ETHERC(scb_taf), tid, TAF_SOURCE_NAME(s_idx));
			break;

		case TAF_LINKSTATE_NONE:
		case TAF_LINKSTATE_REMOVE:
			scb_taf->info.linkstate[s_idx][tid] = TAF_LINKSTATE_NONE;
			scb_taf->info.traffic.count[s_idx][tid] = 0;
			scb_taf->info.traffic.map[s_idx] &= ~(1 << tid);
#if TAF_ENABLE_HIGHPRIO
			if (!TAF_SOURCE_IS_PUQ(s_idx)) {
				TAF_CLEAR_DLLSA_TID(scb_taf, tid);
				TAF_CLEAR_DLTXTLSA_TID(scb_taf, tid);
			}
#endif
			if (ias_sched) {
				taf_source_type_t _idx;
				bool allfree = TRUE;

				ias_sched->source_used &= ~(1 << s_idx);

#if TAF_ENABLE_TAB
				/* cancel any pending tab reqs for PUQ / delegate2 */
				if (TAB_ENABLED(method->taf_info) &&
					TAF_SOURCE_IS_LEVEL2(s_idx) &&
					(TAF_LISTDL(scb_taf).tab & (1 << tid))) {
					ias_sched->tab_config[TAF_TYPE_DL].cancel = 1;
				}
#endif /* TAF_ENABLE_TAB */

				for (_idx = 0; _idx < TAF_NUM_SCHED_SOURCES; _idx++) {
					if (scb_taf->info.linkstate[_idx][tid] !=
							TAF_LINKSTATE_NONE) {
						allfree = FALSE;
						break;
					}
				}
				WL_TAFM2(method, "%s for %s "MACF" tid %u%s\n",
					TAF_LINK_STATE_TXT(state), TAF_SOURCE_NAME(s_idx),
					TAF_ETHERC(scb_taf), tid, allfree ? " all free" : "");

				if (allfree) {
					status = taf_ias_tid_remove(method, scb_taf, tid);
				}
			}
			break;

		case TAF_LINKSTATE_HARD_RESET:
			if (ias_sched) {
				taf_ias_sched_reset(method, scb_taf, tid, s_idx);
			}
			taf_ias_unified_reset(method);
			break;

		case TAF_LINKSTATE_SOFT_RESET:
			if (ias_sched) {
				taf_ias_sched_reset(method, scb_taf, tid, s_idx);
			}
			break;

#if TAF_ENABLE_TAB
		case TAF_LINKSTATE_INFLIGHT_INCR:
			if (ias_sched && ias_sched->puq_clearing) {
				WL_TAFM2(method, MACF" tid %u %s puq_clearing --> 0, elapsed %uus, "
					"dontq %d, tabs in flight %d (L2 %d), ps %d/%d\n",
					TAF_ETHERC(scb_taf), tid, TAF_LINK_STATE_TXT(state),
					TAF_SHORT_NOWTIME_ELAPSED(ias_sched->
					puq_clear_short_timestamp,
					taf_timestamp(method->taf_info)),
					TAF_GET_DONTQ(scb_taf, tid),
					SCB_TABS_INFLT_VAL(scb_taf->scb, tid),
					TAF_GET_L2_PENDING(scb_taf, tid),
					scb_taf->info.inoperative, SCB_PS(scb_taf->scb));

				ias_sched->puq_clearing = 0;
				ias_sched->puq_clear_short_timestamp = 0;
			}

			TAF_FLOW_DATABASE_UPDATE_L2(method, scb_taf, tid);
			break;

		case TAF_LINKSTATE_INFLIGHT_DECR:
			if (TAF_GET_L2_PENDING(scb_taf, tid)) {
				taf_ias_group_info_t* ias_info = TAF_IAS_METHOD_GROUP_INFO(method);

				TAF_CLEAR_L2_PENDING(scb_taf, tid);

				if (!ias_info->retrig_resch) {
					taf_ias_retrig_start(method->taf_info, 0, NULL);
				}
			}
			TAF_IAS_SCHED_MINL2(scb_taf, tid);

			TAF_FLOW_DATABASE_UPDATE_L2(method, scb_taf, tid);
			break;

		case TAF_LINKSTATE_DONTQ:
			if (scb_taf->info.inoperative && TAB_ENABLED(method->taf_info)) {
				WL_TAFM1(method, MACF" tid %u %s\n",
					TAF_ETHERC(scb_taf), tid, TAF_LINK_STATE_TXT(state));
				TAF_SET_DONTQ(scb_taf, tid);
				taf_ias_retrig_start(method->taf_info,
					TAF_IAS_L2_RETRIG_POLL, NULL);
			}
			break;
#endif /* TAF_ENABLE_TAB */

		default:
			status = BCME_ERROR;
			TAF_ASSERT(0);
	}
	/*
	 * return TRUE if we handled it
	 */
	if (status == BCME_OK) {
		return TRUE;
	}
	return FALSE;
}

static int taf_ias_set_source(taf_method_info_t* method, taf_scb_cubby_t* scb_taf,
	taf_source_type_t s_idx, bool set)
{
	if (scb_taf) {
		bool previous = (scb_taf->info.source_use_mask & (1 << s_idx)) != 0;

		if (set) {
			scb_taf->info.source_use_mask |= (1 << s_idx);
		} else {
			scb_taf->info.source_use_mask &= ~(1 << s_idx);
		}

		if (set && !previous) {
			/* flush rspec in order to calculate rate info again */
			taf_ias_flush_rspec(scb_taf);
		}
		if (!set) {
			scb_taf->info.traffic.map[s_idx] = 0;
		}

		if (TAF_SOURCE_IS_AMPDU(s_idx) && set) {
			wlc_taf_info_t* taf_info = method->taf_info;
			void * source_h = TAF_GET_SRC_HANDLE(taf_info, s_idx);
			void * scb_h = taf_info->funcs[s_idx].scb_h_fn(source_h,
				TAF_GET_FLOWID(scb_taf));
			scb_taf->info.max_pdu = wlc_ampdu_get_taf_max_pdu(source_h, scb_h);
		}
		return BCME_OK;
	}
	return BCME_ERROR;
}

static uint32 taf_ias_dltraffic_wait(taf_method_info_t* method, struct scb* scb, int chosen_tid,
	taf_traffic_active_t* result)
{
	wlc_taf_info_t* taf_info = method->taf_info;
	taf_scb_cubby_t* scb_taf = SCB_TAF_CUBBY(taf_info, scb);
	uint32 pending = 0;
	uint32 ps_pending = 0;
	int tid;
	taf_source_type_t s_idx;

	if (!scb_taf) {
		return 0;
	}

	if (result) {
		expl_memset(result, 0, sizeof(*result));
		result->tid = chosen_tid;
	}

	for (s_idx = 0; s_idx < TAF_NUM_SCHED_SOURCES; s_idx ++) {
		uint16 (*pktqlen_fn) (void *, void *, void *, uint32, uint16*, uint8*) =
			taf_info->funcs[s_idx].pktqlen_fn;
		void * srch;

		if (!TAF_SOURCE_IS_DL(s_idx) || !pktqlen_fn || !TAF_SOURCE_IS_LOCAL(s_idx)) {
			/* this counts local DL traffic only */
			continue;
		}

#if TAF_ENABLE_DELEGATE
		if (!result && TAF_MLO_SKIP(scb_taf, taf_mlo_linkid_bmp(TAF_WLCM(method)), s_idx)) {
			continue;
		}
#endif
		srch = TAF_GET_SRC_HANDLE(taf_info, s_idx);

		for (tid = 0; tid < TAF_NUMPRIO(s_idx); tid++) {
			taf_ias_sched_data_t* ias_sched = TAF_IAS_TID_STATE(scb_taf, tid);

			if ((chosen_tid != ALLPRIO) && tid != chosen_tid) {
				/* not the tid we care about */
				continue;
			}
#if TAF_ENABLE_TAB
			/* result is only set for the MAP to answer remote delegate traffic count */
			if (!result && TAF_SOURCE_IS_LEVEL2(s_idx) &&
				TAF_GET_L2_PENDING(scb_taf, tid)) {

				TAF_CHECK_L2_PEND_TIME(scb_taf, tid, TAF_IAS_NOWTIME(method));

				if (TAF_GET_L2_PENDING(scb_taf, tid)) {
					continue;
				}
			}
#endif
			scb_taf->info.traffic.map[s_idx] &= ~(1 << tid);
			scb_taf->info.traffic.count[s_idx][tid] = 0;

			if (!result && TAF_IS_SUSPENDED(scb_taf, tid, TAF_TYPE_DL)) {
				continue;
			}

			if (ias_sched && TAF_IAS_SOURCE_ENABLED(ias_sched, s_idx)) {
				uint16 pktq_len;
				pktq_len = pktqlen_fn(srch, ias_sched->handle[s_idx].scbh,
					ias_sched->handle[s_idx].tidh, TAF_IAS_NOWTIME(method),
					&TAF_IAS_PKT_SIZE(ias_sched, TAF_TYPE_DL),
					&ias_sched->aggsf[TAF_SOURCE_SITE(s_idx)]);

				scb_taf->info.traffic.count[s_idx][tid] = pktq_len;
				pending += pktq_len;
				if (pktq_len) {
					scb_taf->info.traffic.map[s_idx] |= (1 << tid);
					scb_taf->info.
						traffic.available[TAF_SRC_LEVEL(s_idx)]
						[TAF_SRC_TO_TYPE(s_idx)] |= (1 << tid);
					if (TAF_SOURCE_IS_PSQ(s_idx)) {
						ps_pending = pktq_len;
					}
					if (result) {
						result->traffic[TAF_SRC_LEVEL(s_idx)] += pktq_len;
					}
				}
			}
		}
	}
	BCM_REFERENCE(ps_pending);
	if (result == NULL) {
		WL_TAFM1(method, MACF" tid %d - %u (ps %u, psq %u)\n", TAF_ETHERS(scb), chosen_tid,
			pending, scb_taf->info.inoperative, ps_pending);
	}
	return pending;
}

static void taf_ias_scb_ps_mode(taf_method_info_t* method, taf_scb_cubby_t* scb_taf)
{
	wlc_taf_info_t* taf_info = method->taf_info;
	uint32 elapsed = 0;

	BCM_REFERENCE(elapsed);
	BCM_REFERENCE(taf_info);

	if (!scb_taf) {
		return;
	}

#ifdef WDS_FREXP
	if (TAF_IS_WDS_STA(scb_taf)) {
		taf_scb_cubby_t *wds_scb_taf = SCB_TAF_CUBBY(taf_info, scb_taf->scb);
		scb_taf->info.inoperative = wds_scb_taf->info.inoperative;
	}
#endif /* WDS_FREXP */

#ifdef TAF_DBG
	TAF_IAS_NOWTIME_SYNC(method, taf_timestamp(taf_info));

	if (scb_taf->info.inoperative) {
		if (scb_taf->info.scb_stats.ias.debug.ps_enter == 0) {
			scb_taf->info.scb_stats.ias.debug.ps_enter = TAF_IAS_NOWTIME(method);
			scb_taf->info.scb_stats.ias.debug.ps_enter_index =
				taf_info->scheduler_index;
			scb_taf->info.scb_stats.ias.debug.ps_count++;
		}
	} else {
		if (scb_taf->info.scb_stats.ias.debug.ps_enter != 0) {
			elapsed = TAF_IAS_NOWTIME(method) -
				scb_taf->info.scb_stats.ias.debug.ps_enter;
			scb_taf->info.scb_stats.ias.debug.ps_enter = 0;
			scb_taf->info.scb_stats.ias.debug.ps_total += elapsed;
		}
	}

	WL_TAFT1(taf_info, MACF" PS mode O%s op state %s, elapsed %u, %x/%x (%d)\n",
		TAF_ETHERC(scb_taf), scb_taf->info.inoperative ? "N" : "FF",
		taf_opstate_name(TAF_OPSTATE_GET(taf_info)),
		elapsed,
		taf_info->scheduler_index,
		scb_taf->info.scb_stats.ias.debug.ps_enter_index,
		taf_info->scheduler_index - scb_taf->info.scb_stats.ias.debug.ps_enter_index);
#endif /* TAF_DBG */

	if (!scb_taf->info.inoperative) {
		taf_ias_group_info_t* ias_info = TAF_IAS_GROUP_INFO(taf_info);

		BCM_REFERENCE(ias_info);

#if TAF_ENABLE_HIGHPRIO
		ias_info->unified_state.hpp_available |= scb_taf->info.hpp_available;
#endif
#if TAF_ENABLE_AGGH
		if (ias_info->agg_hold > 0) {
			WL_TAFM2(method, "prevent agg hold due to power save exit\n");
			taf_ias_agghold_prevent(ias_info);
		}
#endif
#if TAF_ENABLE_TAB
		/* TODO: UL eventually, this is DL only */
		if (ias_info->unified_state.tab_req > 0) {

			taf_ias_tab_cleanup(taf_info, scb_taf, ALLPRIO, TRUE, TRUE, "PS off");

			/*
			 * there was a tab packet sent during ps state, and now ps
			 * state is removed, followup with another scheduling cycle
			 * to attempt to clear this
			 */
			taf_ias_retrig_start(taf_info, 0, NULL);
		}
#endif /* TAF_ENABLE_TAB */
	}

	if (scb_taf->pull_cleanup) {
		taf_instance_id_t instance;

		for (instance = TAF_INSTANCE_ID_LOCAL; instance < TAF_NUM_INSTANCE_ID; instance++) {
#if TAF_ENABLE_DELEGATE
			if (instance > TAF_INSTANCE_ID_LOCAL &&
					!SCB_MLO_CAP(scb_taf->scb)) {
				continue;
			}
#endif
			WL_TAFM2(method, MACF" instance %d\n", TAF_ETHERC(scb_taf), instance);

			taf_ias_item_completd(scb_taf, instance);

			if (!TAB_ENABLED(taf_info)) {
				break;
			}
		}
		scb_taf->pull_cleanup = FALSE;
	}
}

#if TAF_ENABLE_MU_TX
static INLINE
void taf_ias_mu_state_upd(wlc_taf_info_t* taf_info, taf_scb_cubby_t* scb_taf, taf_tech_type_t idx,
	taf_traffic_map_t new_state)
{
	taf_traffic_map_t prev_state = scb_taf->info.mu_tech_en[idx];
	taf_traffic_map_t state_upd;
	taf_list_type_t type =
#if TAF_ENABLE_UL
		TAF_TECH_IDX_IS_UL(idx) ? TAF_TYPE_UL :
#endif
		TAF_TYPE_DL;
	int tid;

	scb_taf->info.mu_tech_en[idx] = new_state;

	if (new_state && prev_state == 0) {
		taf_info->mu_admit_count[idx]++;

	} else if (prev_state && new_state == 0) {
		TAF_ASSERT(taf_info->mu_admit_count[idx]);
		if (taf_info->mu_admit_count[idx]) {
			taf_info->mu_admit_count[idx]--;
		}
	}

	if (scb_taf->info.mu_tech_en[idx]) {
		scb_taf->info.tech_enable_mask |= (1 << idx);
	} else {
		scb_taf->info.tech_enable_mask &= ~(1 << idx);
	}

#if TAF_ENABLE_MU_BOOST
	taf_info->mu_boost_factor[idx] = MIN(TAF_WLCT(taf_info)->stf->op_txstreams,
		taf_info->mu_admit_count[idx]);
#endif
	if (!TAF_TECH_MASK_IS_DLMIMO(scb_taf->info.tech_enable_mask)) {
		expl_memset(&scb_taf->info.scb_stats.global.rdata.unit[TAF_RATE_UNIT_MU],
		       0, sizeof(scb_taf->info.scb_stats.global.rdata.unit[TAF_RATE_UNIT_MU]));
	}

	scb_taf->info.scb_stats.ias.data.ridx_used[type] = TAF_RSPEC_SU_DL;

	state_upd = (new_state ^ prev_state);

	if (state_upd) {
		WL_TAFM1(scb_taf->method, MACF" %sset %s (count %u)\n", TAF_ETHERC(scb_taf),
			scb_taf->info.mu_tech_en[idx] ? "" : "un",
			TAF_TECH_NAME(idx), taf_info->mu_admit_count[idx]);
	}

	for (tid = 0; tid < NUMPRIO; tid++) {
		taf_ias_sched_data_t* ias_sched;

		if ((state_upd & (1 << tid)) &&
			(ias_sched = TAF_IAS_TID_STATE(scb_taf, tid))) {
#if TAF_ENABLE_UL
			if (TAF_TYPE_IS_UL(type)) {
				expl_memset(&ias_sched->rel_stats.data.ul, 0,
				       sizeof(ias_sched->rel_stats.data.ul));
				TAF_SET_SHORT_TIMESTAMP(ias_sched->
					rel_stats.data.rx.tgnull_short_timestamp, 0);

				ias_sched->rel_stats.data.pkt_size_mean[TAF_STAT_RX] =
					taf_ias_rx_pkt_size(scb_taf, tid);
				TAF_SET_AGG(ias_sched->rx_aggn, taf_ias_rx_aggn(scb_taf, tid));
				TAF_SET_AGG(ias_sched->rx_max_aggn,
					taf_ias_rx_max_aggn(scb_taf, tid));
			}
#endif /* TAF_ENABLE_UL */
#if TAF_ENABLE_HIGHPRIO
			taf_ias_sched_highp(scb_taf->method, scb_taf, tid, type);
#endif
		}
	}

#if TAF_ENABLE_SQS_PULL
	if (!TAF_TYPE_IS_DL(type)) {
		return;
	}

	if (TAF_STATE_MARKUP_PKTS(taf_info) &&
		((state_upd = state_upd &
		scb_taf->info.pkt_pull_map[TAF_INSTANCE_ID_LOCAL]) != 0)) {

		WL_TAFERR(TAF_WLCT(taf_info), MACF" %s state change (0x%x -> 0x%x) while waiting "
			"for vpkts (map 0x%x)\n",
			TAF_ETHERC(scb_taf), TAF_TECH_NAME(idx), prev_state,
			scb_taf->info.mu_tech_en[idx],
			scb_taf->info.pkt_pull_map[TAF_INSTANCE_ID_LOCAL]);

		for (tid = 0; tid < NUMPRIO; tid++) {
			taf_ias_sched_data_t* ias_sched;
			taf_instance_id_t instance;

			if (!(state_upd & (1 << tid))) {
				continue;
			}

			for (instance = TAF_INSTANCE_ID_LOCAL;
				instance < TAF_NUM_INSTANCE_ID; instance++) {
#if TAF_ENABLE_DELEGATE
				if (instance > TAF_INSTANCE_ID_LOCAL &&
					!SCB_MLO_CAP(scb_taf->scb)) {
					continue;
				}
#endif

				taf_ias_item_completd(scb_taf, instance);

				if (!TAB_ENABLED(taf_info)) {
					break;
				}
			}

#ifdef WLSQS
			wlc_sqs_scb_tid_cancel(TAF_WLCT(taf_info), TAF_GET_FLOWID(scb_taf),
				tid, FALSE, 0, FALSE);
#endif /* WLSQS */
			if ((ias_sched = TAF_IAS_TID_STATE(scb_taf, tid))) {
				scb_taf->info.tech_type[TAF_TYPE_DL][tid] = TAF_TECH_DL_SU;

				ias_sched->release_config[TAF_TYPE_DL].done = 1;

				/* set release limit to 1 (minimum release)  */
				ias_sched->release_config[TAF_TYPE_DL].units = 1;
			}
		}
	}
#endif /* TAF_ENABLE_SQS_PULL */
}
#endif /* TAF_ENABLE_MU_TX */

#ifdef WDS_FREXP
static void BCMFASTPATH taf_ias_copy_mu_state(wlc_taf_info_t* taf_info, taf_scb_cubby_t *scb_taf)
{
	taf_tech_type_t idx;
	taf_scb_cubby_t *wds_scb_taf = SCB_TAF_CUBBY(taf_info, scb_taf->scb);

	scb_taf->info.inoperative = wds_scb_taf->info.inoperative;
#if TAF_ENABLE_MU_TX
	for (idx = TAF_TECH_DL_FIRST_MU; idx < TAF_NUM_MU_TECH_TYPES; idx++) {
		taf_ias_mu_state_upd(taf_info, scb_taf, idx, wds_scb_taf->info.mu_tech_en[idx]);
	}
#endif /* TAF_ENABLE_MU_TX */
#if TAF_ENABLE_MLO_V1
	if (!TAB_ENABLED(taf_info)) {
		scb_taf->num_active_mlo_links = wds_scb_taf->num_active_mlo_links;
		scb_taf->active_mlo_link_bmp = wds_scb_taf->active_mlo_link_bmp;
		scb_taf->pending_mlo_link_info = wds_scb_taf->pending_mlo_link_info;
		scb_taf->mlo_client_mode = wds_scb_taf->mlo_client_mode;
	}
#endif /* TAF_ENABLE_MLO_V1 */

	BCM_REFERENCE(idx);
	BCM_REFERENCE(wds_scb_taf);
}
#endif /* WDS_FREXP */

#if TAF_ENABLE_DELEGATE
static int
taf_ias_get_delegate_traffic(taf_scb_cubby_t *scb_taf, taf_method_info_t *method,
	taf_ias_get_delegate_traffic_t *request)
{
	int rc = BCME_BADARG;

	if (request) {
		taf_ias_sched_data_t *ias_sched;

		if (scb_taf && (request->tid < NUMPRIO)) {
			ias_sched = TAF_IAS_TID_STATE(scb_taf, request->tid);
		} else {
			ias_sched = NULL;
		}

		if (ias_sched) {
			/* same functionality as taf_ias_dltraffic_wait(), optimized for datapath */
			uint32 traffic[TAF_NUM_TRAFFIC_LEVELS] = { 0, 0 };
			wlc_taf_info_t *taf_info = method->taf_info;
			taf_source_type_t s_idx = TAF_FIRST_REAL_SOURCE;

			for (; s_idx < TAF_FIRST_REAL_SOURCE+TAF_NUM_SCHED_SOURCES; ++s_idx) {

				uint16 (*pktqlen_fn) (void *, void *, void *, uint32,
					uint16*, uint8*) = taf_info->funcs[s_idx].pktqlen_fn;

				if (pktqlen_fn &&
					TAF_SOURCE_IS_DL(s_idx) &&
					TAF_SOURCE_IS_LOCAL(s_idx) &&
					TAF_IAS_SOURCE_ENABLED(ias_sched, s_idx)) {

					/* count enabled local DL traffic only */

					traffic[TAF_SRC_LEVEL(s_idx)] +=
						pktqlen_fn(TAF_GET_SRC_HANDLE(taf_info, s_idx),
							ias_sched->handle[s_idx].scbh,
							ias_sched->handle[s_idx].tidh,
							TAF_IAS_NOWTIME(method),
							&TAF_IAS_PKT_SIZE(ias_sched, TAF_TYPE_DL),
							&ias_sched->aggsf[TAF_SOURCE_SITE(s_idx)]);
				}
			}

			request->traffic_info.level1 = traffic[TAF_TRAFFIC_LEVEL1];
			request->traffic_info.level2 = traffic[TAF_TRAFFIC_LEVEL2];
			request->traffic_info.aggsf = taf_ias_aggsf(scb_taf, request->tid);
			request->traffic_info.pktsize
				= ias_sched->rel_stats.data.pkt_size_mean[TAF_STAT_DL];

			rc = BCME_OK;
		} else {
			request->traffic_info.aggsf = 0;
			request->traffic_info.pktsize = TAF_PKT_SIZE_DEFAULT_DL;
			request->traffic_info.level1 = 0;
			request->traffic_info.level2 = 0;
		}
	}
	return rc;
}
#endif /* TAF_ENABLE_DELEGATE */

int
taf_ias_scb_state(void *handle, taf_scb_cubby_t* scb_taf, taf_source_type_t s_idx,
	void* data, taf_scb_state_t state)
{
	taf_method_info_t* method = handle;
	struct scb* scb = NULL;
	int status = BCME_OK;
	int tid;
	bool active;
	taf_ias_sched_data_t* ias_sched;

	if (scb_taf) {
		scb = scb_taf->scb;
		TAF_ASSERT(scb);
	} else {
		TAF_ASSERT(FALSE);
		return BCME_BADARG;
	}

#if TAF_ENABLE_DELEGATE
	if (scb_taf && TAB_ENABLED(method->taf_info) && SCB_MLD_MLINK(scb_taf->scb)) {
		switch (state) {
			case TAF_SCBSTATE_GET_TRAFFIC_ACTIVE:
			case TAF_SCBSTATE_GET_TRAFFIC_LEVELS:
			case TAF_SCBSTATE_GET_DELEGATE_TRAFFIC:
			case TAF_SCBSTATE_SOURCE_ENABLE:
			case TAF_SCBSTATE_SOURCE_DISABLE:
			case TAF_SCBSTATE_SOURCE_UPDATE:
			case TAF_SCBSTATE_POWER_SAVE:
				break;

			default:
				if (!(TAF_MLO_ASSOC_BMP(scb_taf) &
						taf_mlo_linkid_bmp(TAF_WLCM(method)))) {

					WL_TAFM2(method, MACF" mlo skip (0x%x/0x%x)\n",
						TAF_ETHERC(scb_taf),
						TAF_MLO_ASSOC_BMP(scb_taf),
						taf_mlo_linkid_bmp(TAF_WLCM(method)));

					return BCME_NOTASSOCIATED;
				}
		}
	}
#endif /* TAF_ENABLE_DELEGATE */
	switch (state) {

		case TAF_SCBSTATE_INIT:
			if (scb_taf) {
				taf_ias_upd_ts2_scb_flag(scb_taf);
#if TAF_ENABLE_NSS_ROTN
				scb_taf->nss_req_hist = 0;
				scb_taf->bit_pos = (TAF_NSS2_REQ_HIST_WINDOW - 1);
#endif
				TAF_IAS_NOWTIME_SYNC(method, taf_timestamp(method->taf_info));
				scb_taf->timestamp[TAF_TYPE_DL] = TAF_IAS_NOWTIME(method);
#if TAF_ENABLE_UL
				scb_taf->timestamp[TAF_TYPE_UL] = TAF_IAS_NOWTIME(method);
#endif
#if defined(WDS_FREXP) && defined(TAF_ENABLE_MU_TX)
				if (TAF_IS_WDS_STA(scb_taf)) {
					taf_ias_copy_mu_state(method->taf_info, scb_taf);
				}
#endif /* WDS_FREXP && TAF_ENABLE_MU_TX */
			} else {
				TAF_ASSERT(0);
			}
			break;

		case TAF_SCBSTATE_CLOSE:
			if (scb_taf) {
				for (tid = 0; tid < TAF_MAXPRIO; tid++) {
					ias_sched = TAF_IAS_TID_STATE(scb_taf, tid);

					if (ias_sched) {
						ias_sched->
							release_config[TAF_TYPE_DL].completed = 1;
						ias_sched->
							release_config[TAF_TYPE_DL].done = 1;
#if TAF_ENABLE_UL
						ias_sched->
							release_config[TAF_TYPE_UL].completed = 1;
						ias_sched->
							release_config[TAF_TYPE_UL].done = 1;
#endif
					}
				}
			}
			/* fall through */
		case TAF_SCBSTATE_EXIT:
			if (scb_taf) {
				taf_instance_id_t instance;

				for (instance = TAF_INSTANCE_ID_LOCAL;
					instance < TAF_NUM_INSTANCE_ID; instance++) {
#if TAF_ENABLE_DELEGATE
					if (instance > TAF_INSTANCE_ID_LOCAL &&
						!TAF_IS_MLO(scb_taf)) {
						continue;
					}
#endif
					WL_TAFM2(method, MACF" instance %d %s\n",
						TAF_ETHERC(scb_taf), instance,
						TAF_SCB_STATE_TXT(state));

					taf_ias_item_completd(scb_taf, instance);

					if (!TAB_ENABLED(method->taf_info)) {
						break;
					}
				}
			}
			break;

		case TAF_SCBSTATE_RESET:
			if (scb_taf) {
				taf_list_scoring_order_t order = method->ordering;
				taf_instance_id_t instance;

				for (instance = TAF_INSTANCE_ID_LOCAL;
					instance < TAF_NUM_INSTANCE_ID; instance++) {
#if TAF_ENABLE_DELEGATE
					if (instance > TAF_INSTANCE_ID_LOCAL &&
						!TAF_IS_MLO(scb_taf)) {
						continue;
					}
#endif
					WL_TAFM2(method, MACF" instance %d %s\n",
						TAF_ETHERC(scb_taf), instance,
						TAF_SCB_STATE_TXT(state));

					taf_ias_item_completd(scb_taf, instance);

					if (!TAB_ENABLED(method->taf_info)) {
						break;
					}
				}

#if TAF_ENABLE_SQS_PULL
				wlc_sqs_scb_cancel_v2r(TAF_WLCM(method),
					TAF_GET_FLOWID(scb_taf), ALLPRIO,
					((uint32)(size_t)data ? TRUE : FALSE));
#endif

				taf_ias_flush_rspec(scb_taf);
#if TAF_ENABLE_HIGHPRIO
				scb_taf->info.dl_notify =
					scb_taf->info.tid_enabled & scb_taf->info.dllsa;
#endif
				scb_taf->info.max_pdu = 0;

				for (tid = 0; tid < TAF_MAXPRIO; tid++) {
					ias_sched = TAF_IAS_TID_STATE(scb_taf, tid);
#if TAF_ENABLE_TAB
					TAF_SET_L2_ALLOW(scb_taf, tid);
					TAF_CLEAR_DONTQ(scb_taf, tid);
#endif
					if (ias_sched) {
						expl_memset(&ias_sched->release_config, 0,
						       sizeof(ias_sched->release_config));
						ias_sched->last_mu = 0;
#if TAF_ENABLE_UL
						ias_sched->ul_last_mu = 0;
#endif
#if TAF_ENABLE_RX_MON
						taf_ias_rx_mon_clear(method, &ias_sched->rel_stats,
							TAF_IAS_SCB_RX_STATS(scb_taf),
							TAF_IAS_NOWTIME(method));
#endif
						if (TAF_IAS_SOURCE_ENABLED(ias_sched,
							TAF_SOURCE_AMPDU) &&
							scb_taf->info.max_pdu == 0) {

							wlc_taf_info_t* taf_info = method->taf_info;
							void * source_h =
								TAF_GET_SRC_HANDLE(taf_info,
								TAF_SOURCE_AMPDU);
							void * scb_h =
								taf_info->funcs[TAF_SOURCE_AMPDU].
								scb_h_fn(source_h,
									SCB_FLOWID(scb_taf->scb));
							scb_taf->info.max_pdu =
								wlc_ampdu_get_taf_max_pdu(source_h,
									scb_h);
						}
					}
				}
				scb_taf->timestamp[TAF_TYPE_DL] = TAF_IAS_NOWTIME(method);
				TAF_LISTDL(scb_taf).used = 0;
				TAF_LISTDL(scb_taf).bridged = 0;
				TAF_LISTDL(scb_taf).changed = 0;
#if TAF_ENABLE_UL
				scb_taf->timestamp[TAF_TYPE_UL] = scb_taf->timestamp[TAF_TYPE_DL];
				TAF_LISTUL(scb_taf).used = 0;
				TAF_LISTUL(scb_taf).bridged = 0;
				TAF_LISTUL(scb_taf).changed = 0;
#endif
				scb_taf->info.inoperative = scb->apps_tx;
				scb_taf->info.force = 0;

#if TAF_ENABLE_DELEGATE
				if (scb_taf->info.inoperative) {
					taf_mlo_ps_on(method->taf_info, scb_taf);
				}
				else {
					taf_mlo_ps_off(method->taf_info, scb_taf);
				}
#endif
				if (order == TAF_LIST_SCORE_MINIMUM ||
					order == TAF_LIST_SCORE_MAXIMUM) {
					scb_taf->score[TAF_TYPE_DL] = method->score_init;
#if TAF_ENABLE_UL
					scb_taf->score[TAF_TYPE_UL] = method->score_init;
#endif
				}

#ifdef TAF_DBG
				expl_memset(&scb_taf->info.scb_stats.ias.debug, 0,
				       sizeof(scb_taf->info.scb_stats.ias.debug));
				scb_taf->info.scb_stats.ias.debug.zero_data_start =
					scb_taf->timestamp[TAF_TYPE_DL];
				if (scb_taf->info.inoperative) {
					scb_taf->info.scb_stats.ias.debug.ps_enter =
						scb_taf->timestamp[TAF_TYPE_DL];
					scb_taf->info.scb_stats.ias.debug.ps_enter_index =
						method->taf_info->scheduler_index;
				}
#endif
				WL_TAFM1(method, MACF" SCB RESET\n", TAF_SAFE_ETHERS(scb));
			}
			break;

		case TAF_SCBSTATE_SOURCE_ENABLE:
		case TAF_SCBSTATE_SOURCE_DISABLE:
			if (s_idx != TAF_SOURCE_UNDEFINED) {
				active = (state != TAF_SCBSTATE_SOURCE_DISABLE) ? TRUE : FALSE;
				status = taf_ias_set_source(method, scb_taf, s_idx, active);
				WL_TAFM1(method, MACF" %s %s\n", TAF_ETHERC(scb_taf),
					TAF_SOURCE_NAME(s_idx), active ? "ON" : "OFF");
			}
			break;

		case TAF_SCBSTATE_SOURCE_UPDATE:
			active = (scb_taf->info.source_use_mask & (1 << s_idx)) != 0;
			status = taf_ias_set_source(method, scb_taf, s_idx, active);
			WL_TAFM3(method, MACF" %s update\n", TAF_ETHERC(scb_taf),
				TAF_SOURCE_NAME(s_idx));
			break;

		case TAF_SCBSTATE_POWER_SAVE:
			taf_ias_scb_ps_mode(method, scb_taf);
			break;

		case TAF_SCBSTATE_NONE:
			break;

		case TAF_SCBSTATE_GET_TRAFFIC_ACTIVE:
			/* this is a GET query, with "data" being a uint32 pointer to pass the
			 * desired tid (ALLPRIO for all) and return pending traffic; typically
			 * called from wlc_apps for pvb update, or from delegate functions.
			 */
			TAF_ASSERT(data);
			* (uint32 *) data =
				taf_ias_dltraffic_wait(method, scb, *(int32 *)data, NULL);
			break;

#if TAF_ENABLE_TAB
		case TAF_SCBSTATE_GET_TRAFFIC_LEVELS:
			if (!TAB_ENABLED(method->taf_info)) {
				return BCME_UNSUPPORTED;
			}
			TAF_ASSERT(data);

			if (data) {
				taf_traffic_active_t* levels = (taf_traffic_active_t*)data;

				taf_ias_dltraffic_wait(method, scb, levels->tid, levels);
			} else {
				status = BCME_BADADDR;
			}
			break;
#endif /* TAF_ENABLE_TAB */

#if TAF_ENABLE_DELEGATE
		case TAF_SCBSTATE_GET_DELEGATE_TRAFFIC:
			status = taf_ias_get_delegate_traffic(scb_taf, method, data);
			break;
#endif /* TAF_ENABLE_DELEGATE */

		case TAF_SCBSTATE_MU_DL_VHMIMO:
		case TAF_SCBSTATE_MU_DL_HEMIMO:
		case TAF_SCBSTATE_MU_DL_HEOFDMA:
		case TAF_SCBSTATE_MU_UL_HEOFDMA:
		case TAF_SCBSTATE_MU_UL_HEMIMO:
#ifdef TAF_11BE
		case TAF_SCBSTATE_MU_DL_EHTMIMO:
		case TAF_SCBSTATE_MU_DL_EHTOFDMA:
		case TAF_SCBSTATE_MU_UL_EHTOFDMA:
		case TAF_SCBSTATE_MU_UL_EHTMIMO:
#endif
#if TAF_ENABLE_MU_TX
			if (scb_taf) {
				taf_tech_type_t idx;
#if TAF_ENABLE_UL
				taf_list_type_t type = TAF_TYPE_DL;
#endif
				switch (state) {
					case TAF_SCBSTATE_MU_DL_VHMIMO:
						idx = TAF_TECH_DL_VHMUMIMO;
						break;
					case TAF_SCBSTATE_MU_DL_HEMIMO:
						idx = TAF_TECH_DL_HEMUMIMO;
						break;
					case TAF_SCBSTATE_MU_DL_HEOFDMA:
						idx = TAF_TECH_DL_HEOFDMA;
						break;
#ifdef TAF_11BE
					case TAF_SCBSTATE_MU_DL_EHTMIMO:
						idx = TAF_TECH_DL_EHTMUMIMO;
						break;
					case TAF_SCBSTATE_MU_DL_EHTOFDMA:
						idx = TAF_TECH_DL_EHTOFDMA;
						break;
#endif
#if TAF_ENABLE_UL
					case TAF_SCBSTATE_MU_UL_HEOFDMA:
						idx = TAF_TECH_UL_HEOFDMA;
						type = TAF_TYPE_UL;
						break;
					case TAF_SCBSTATE_MU_UL_HEMIMO:
						idx = TAF_TECH_UL_HEMUMIMO;
						type = TAF_TYPE_UL;
						break;
#ifdef TAF_11BE
					case TAF_SCBSTATE_MU_UL_EHTOFDMA:
						idx = TAF_TECH_UL_EHTOFDMA;
						type = TAF_TYPE_UL;
						break;
					case TAF_SCBSTATE_MU_UL_EHTMIMO:
						idx = TAF_TECH_UL_EHTMUMIMO;
						type = TAF_TYPE_UL;
						break;
#endif
#endif /* TAF_ENABLE_UL */
					default:
						return BCME_ERROR;
				}
#if TAF_ENABLE_UL
				if (TAF_TYPE_IS_UL(type)) {
					if (!taf_ul_enabled(method->taf_info)) {
						return BCME_ERROR;
					}

					TAF_ASSERT(!TAB_ENABLED(method->taf_info));

					wlc_taf_handle_ul_transition(scb_taf,
						data ? TRUE : FALSE);
					if (data) {
						taf_ias_retrig_start(method->taf_info, 0, NULL);
					}
				}
#endif /* TAF_ENABLE_UL */
				taf_ias_mu_state_upd(method->taf_info, scb_taf, idx,
					(taf_traffic_map_t) ((data) ? ~0 : 0));
			}
#endif /* TAF_ENABLE_MU_TX */
			break;

		case TAF_SCBSTATE_UPDATE_BSSCFG:
		case TAF_SCBSTATE_DWDS:
		case TAF_SCBSTATE_WDS:
		case TAF_SCBSTATE_OFF_CHANNEL:
		case TAF_SCBSTATE_DATA_BLOCK_OTHER:
			WL_TAFM4(method, MACF" TO DO - %s\n", TAF_SAFE_ETHERS(scb),
				TAF_SCB_STATE_TXT(state));

			break;
		default:
			TAF_ASSERT(0);
	}
	return status;
}

/* Wrapper function to enable/disable rate overide for the entire driver,
 * called by rate override code
 */
static bool taf_ias_rate_override(void* handle, ratespec_t rspec, wlcband_t *band)
{
	taf_method_info_t* method = handle;
	taf_list_t* list = taf_ias_get_list_head(method);

	WL_TAFM3(method, "0x%x\n", rspec);

	while (list) {
		taf_scb_cubby_t *scb_taf = list->scb_taf;

		if (TAF_TYPE_IS_DL(list->type)) {
			taf_ias_flush_rspec(scb_taf);
		}
		list = list->next;
	}
	return BCME_OK;
}

static bool BCMFASTPATH
taf_ias_retrig_update(wlc_taf_info_t* taf_info)
{
	taf_ias_group_info_t* ias_info;
	uint32 retrig_wait;
	uint32 tuit;
	int32 offset;
	int32 retrig;
	taf_ias_uni_state_t* uni_state;

	ias_info = TAF_IAS_GROUP_INFO(taf_info);
	uni_state = &ias_info->unified_state;

	if (!taf_waiting_for_retrigger(taf_info) || taf_info->retrigger_end_time == 0) {
		return FALSE;
	}

	retrig_wait = taf_info->retrigger_end_time - TAF_IAS_INFO_NOWTIME(ias_info);

	if (retrig_wait > TAF_TIMER_WRAP_LIMIT) {
		return FALSE;
	}

	tuit = TAF_IAS_TUIT(uni_state, TAF_TYPE_ALL);
	retrig = TAF_UNITS_TO_MICROSEC(tuit);

#ifdef TAF_DBG
	if (ias_info->retrig_offset > 0) {
		offset = ias_info->retrig_offset;
	} else
#endif
	{
		offset = taf_ias_cpu_overhead(ias_info);
		offset += offset >> 4;
	}

	if (retrig > offset) {
		retrig -= offset;
	} else {
		retrig = 0;
	}

	WL_TAFT1(taf_info, "retrig_wait %u, tuit %u, offset %u, retrig %u, idx %u:%u\n",
		retrig_wait, tuit, offset, retrig, uni_state->prev_resched_index,
		TAF_IAS_CUMUL(uni_state, uni_state->prev_resched_index, TAF_TYPE_ALL));

	if ((retrig < retrig_wait) && (retrig_wait - retrig) > 50) {
		taf_ias_retrig_start(taf_info, retrig, NULL);
		return TRUE;
	}
	return FALSE;
}

#if TAF_ENABLE_MU_TX
static bool BCMFASTPATH
taf_ias_group_mu_admit(wlc_taf_info_t* taf_info, int count)
{
#if TAF_ENABLE_HIGHPRIO
	taf_ias_group_info_t* ias_info = TAF_IAS_GROUP_INFO(taf_info);
	taf_ias_uni_state_t* uni_state = &ias_info->unified_state;

	if (TAF_MODE_IS_LAT(taf_info) && uni_state->hpp_available && count <= 1) {
		WL_TAFI2(ias_info, "postpone mu admit (count %d)\n", count);
		return FALSE;
	}
#endif
	return TRUE;
}
#endif /* TAF_ENABLE_MU_TX */

/* complete scheduling in case of late arrival of star packet */
static bool BCMFASTPATH
taf_ias_group_retrig(wlc_taf_info_t* taf_info)
{
	taf_ias_group_info_t* ias_info = TAF_IAS_GROUP_INFO(taf_info);
	taf_ias_uni_state_t* uni_state = &ias_info->unified_state;
	int8 last_sched;
	taf_ready_to_schedule_t* ready_to_schedule_ptr;
#if TAF_ENABLE_HIGHPRIO
	bool hpp = TAF_IAS_OPT(ias_info, RETRIG_RESCH_HPP) && uni_state->hpp_available &&
		TAF_MODE_IS_LAT(taf_info);
#else
	const bool hpp = FALSE;
#endif

	if (!TAF_IAS_OPT(ias_info, RETRIG_RESCH)) {
		return FALSE;
	}

	ready_to_schedule_ptr = &ias_info->ias_ready_to_schedule[IAS_INDEX(LAST_IAS_SCHEDULER)];

	WL_TAFI1(ias_info, "r_t_s 0x%x%s tag_star_index=%u\n",
			TAF_R_T_S_DEBUG_VALUE_P(ready_to_schedule_ptr),
			hpp ? " hpp" : "",
			ias_info->tag_star_index);

	TAF_IAS_DEBUG_DUMP_OUTSTANDING_UNITS(taf_info, uni_state, ias_info->tag_star_index);

	if (TAF_READY_TO_SCHEDULE_P(ready_to_schedule_ptr) ||
			uni_state->star_packet_received ||
			uni_state->waiting_schedule) {
		return FALSE;
	}

#if TAF_ENABLE_HIGHPRIO
	if (hpp && TAF_IAS_OPT(ias_info, RETRIG_HPP_CLEAR) &&
		(TAF_IAS_PRIO_TUIT(uni_state, TAF_TYPE_ALL) >=
		TAF_MICROSEC_TO_UNITS(TAF_IAS_HPP_TUIT))) {

		WL_TAFI1(ias_info, "waiting for hpp in transit (%u >= %u) to clear\n",
			TAF_IAS_PRIO_TUIT(uni_state, TAF_TYPE_ALL),
			TAF_MICROSEC_TO_UNITS(TAF_IAS_HPP_TUIT));
		taf_ias_retrig_start(taf_info, TAF_IAS_RETRIG_POLL, NULL);
		return FALSE;
	}
#endif

	if (!hpp &&
		(taf_info->super_active || (uni_state->cycle_next != 0) ||
		(uni_state->cycle_now != 0) ||
		!ias_info->over_subscribed || !ias_info->retrig_resch)) {
		return FALSE;
	}

#if TAF_ENABLE_SQS_PULL
	if (!TAF_STATE_IN_RESET(taf_info)) { // Retrigger if not IDLE
		taf_ias_retrig_start(taf_info, TAF_IAS_RETRIG_POLL, NULL);
		return FALSE;
	}
#endif /* TAF_ENABLE_SQS_PULL */

	last_sched = uni_state->prev_resched_index;

	if (!hpp && ias_info->barrier && last_sched >= 0) {
		uint8 barrier_widx = TAF_MAKE_WINDOW_INDEX(last_sched - (ias_info->barrier - 1));

		if (TAF_IAS_CUMUL(uni_state, barrier_widx, TAF_TYPE_ALL) <
				TAF_IAS_TOTAL_SCHED(uni_state, barrier_widx, TAF_TYPE_ALL)) {

			WL_TAFI1(ias_info, "hard barrier (%u) incomplete\n", barrier_widx);

			taf_ias_retrig_start(taf_info, TAF_IAS_RETRIG_POLL, NULL);
			return FALSE;
		}
	}

	if (!hpp && (last_sched >= 0)) {
		if (5 * TAF_IAS_CUMUL(uni_state, last_sched, TAF_TYPE_ALL) <
			2 * TAF_IAS_TOTAL_SCHED(uni_state, last_sched, TAF_TYPE_ALL)) {

			WL_TAFI1(ias_info, "waiting half barrier widx %d (in transit %u, "
				"%u/%u/%u)\n",
				last_sched, TXPKTPENDTOT(TAF_WLCT(taf_info)),
				TAF_IAS_CUMUL(uni_state, last_sched, TAF_TYPE_ALL),
				TAF_IAS_TOTAL_SCHED(uni_state, last_sched, TAF_TYPE_ALL),
				TAF_IAS_TUIT(uni_state, TAF_TYPE_ALL));
			ias_info->retrig_barrier_wait = TRUE;

#if TAF_ENABLE_HIGHPRIO
			if (TAF_IAS_PRIO_TUIT(uni_state, TAF_TYPE_ALL) > 0) {
				WL_TAFI1(ias_info, "hpp in transit (%u)\n",
					TAF_IAS_PRIO_TUIT(uni_state, TAF_TYPE_ALL));
			}
			if (TAF_MODE_IS_LAT(taf_info) && TAF_IAS_OPT(ias_info, RETRIG_RESCH_HPP)) {
				taf_ias_retrig_start(taf_info, TAF_IAS_RETRIG_POLL, NULL);
			}
#endif
			return FALSE;
		}
	}

	if (!hpp && (last_sched >= 0) &&
		ias_info->retrig_barrier_wait && !ias_info->retrig_resch_wait_widx) {

		uint32 wait;
		uint32 offset;

		wait = TAF_IAS_TOTAL_SCHED(uni_state, last_sched, TAF_TYPE_ALL) -
		       TAF_IAS_CUMUL(uni_state, last_sched, TAF_TYPE_ALL);

		ias_info->retrig_resch_wait_widx = TRUE;
		wait = TAF_UNITS_TO_MICROSEC(wait);
		offset = taf_ias_cpu_overhead(ias_info);

		if (wait > offset) {
			wait -= offset;
#if TAF_ENABLE_HIGHPRIO
			if (TAF_MODE_IS_LAT(taf_info) && TAF_IAS_OPT(ias_info, RETRIG_RESCH_HPP)) {
				wait = MIN(wait, TAF_IAS_RETRIG_POLL);
			}
#endif
			taf_ias_retrig_start(taf_info, wait, NULL);
			return FALSE;
		}
	}

	WL_TAFI1(ias_info, "cumulative %d:%d/%d (prev %d/%d) reschedule=%d (tuit %u)%s\n\n",
		uni_state->resched_index[0], TAF_UNITS_TO_MICROSEC(TAF_IAS_CUMUL(uni_state,
		uni_state->resched_index[0], TAF_TYPE_ALL)),
		TAF_UNITS_TO_MICROSEC(uni_state->resched_units[0]),
		last_sched, last_sched >= 0 ?
		TAF_UNITS_TO_MICROSEC(TAF_IAS_CUMUL(uni_state, last_sched, TAF_TYPE_ALL)) : 0,
		TAF_UNITS_TO_MICROSEC(uni_state->resched_units[0]),
		TAF_IAS_TUIT(uni_state, TAF_TYPE_ALL), hpp ? " HPP" : "");

#if TAF_ENABLE_HIGHPRIO
	uni_state->hpp_only = hpp;
#endif
	uni_state->resch_retriggered = TRUE;
	ias_info->retrig_resch = FALSE;

	WL_TAFI1(ias_info, "setting%s r_t_s\n", (hpp) ? " HPP":"");
	if (hpp) {
		TAF_READY_TO_SCHEDULE_SET_HPP_P(ready_to_schedule_ptr, TAF_RTS_TID_ALL);
	} else {
		TAF_READY_TO_SCHEDULE_SET_P(ready_to_schedule_ptr, TAF_RTS_TID_ALL);
	}

	if (!hpp) {
		uni_state->prev_resched_index = uni_state->resched_index[0];
		uni_state->resched_index[0] = ias_info->tag_star_index;
	}

	return TRUE;
}

/* current implementation has no conversion factor of DL nor UL pkttag to units, so the
 * compile time assert is to check this is case
 */
TAF_COMPILE_ASSERT(pkttag_units, TAF_PKTTAG_TO_UNITS(TAF_PKTTAG_RESERVED) == TAF_PKTTAG_RESERVED);

static bool BCMFASTPATH
taf_ias_handle_star(taf_method_info_t* method, int tid, uint32 pkttag_units,
	uint8 index, bool important, bool hpp_only, bool remote, taf_list_type_t type)
{
	wlc_taf_info_t* taf_info = method->taf_info;
	taf_ias_uni_state_t* uni_state = taf_get_uni_state(taf_info);
	taf_ias_group_info_t* ias_info = TAF_IAS_METHOD_GROUP_INFO(method);
	bool prev_complete = TRUE;
	int8 last_sched = -1;
	uint32 units;
	uint32 now_time = 0;
	uint32 cumul_units;

	/* need to convert pkttag_units to units it case it is scaled (currently not scaled) */
	units = pkttag_units;

#if TAF_ENABLE_HIGHPRIO
	if (hpp_only) {
		/* HPP-only traffic is released outside of TAF windowing so don't count it
		 * towards window completion
		 */
	} else
#endif
	{
		uni_state->cumul_units[index][type] += units;
	}

#if TAF_ENABLE_DELEGATE
	if (remote) {
		TAF_ASSERT(TAB_ENABLED(taf_info) && TAF_TYPE_IS_DL(type));

		if (uni_state->remote_units_in_transit[type] >= units) {
			uni_state->remote_units_in_transit[type] -= units;
		} else {
			WL_TAFERR_DUMP(TAF_WLCT(taf_info),
			       "(%x) remote overflow (%u)%s %u/%u/%u/%u%s hpp=%d/%d%s\n",
			       taf_info->scheduler_index,
			       index, TAF_TYPE(type), units,
			       TAF_IAS_CUMUL(uni_state, index, type),
			       TAF_IAS_TOTAL_SCHED(uni_state, index, type),
			       uni_state->remote_units_in_transit[type],
			       taf_scheduler_running(taf_info) ? " taf running" : "",
			       important, hpp_only,
			       ias_info->bounce_protect_p ?
			       (*ias_info->bounce_protect_p ? " bounced" : "") : "");
			++ias_info->debug.traffic_stat_overflow;
			uni_state->remote_units_in_transit[type] = 0;
		}
#if TAF_ENABLE_HIGHPRIO
		if (important && TAF_TYPE_IS_DL(type)) {
			if (uni_state->remote_hpp_units_in_transit[type] >= units) {
				uni_state->remote_hpp_units_in_transit[type] -= units;
			} else {
				WL_TAFERR_DUMP(TAF_WLCT(taf_info),
				       "(%x) remote hpp overflow (%u)%s "
				       "%u/%u/%u/%u%s hpp=%d/%d%s\n",
				       taf_info->scheduler_index,
				       index, TAF_TYPE(type), units,
				       TAF_IAS_CUMUL(uni_state, index, type),
				       TAF_IAS_TOTAL_SCHED(uni_state, index, type),
				       uni_state->remote_hpp_units_in_transit[type],
				       taf_scheduler_running(taf_info) ? " taf running" : "",
				       important, hpp_only,
				       ias_info->bounce_protect_p ?
				       (*ias_info->bounce_protect_p ? " bounced" : "") : "");
				++ias_info->debug.traffic_stat_overflow;
				uni_state->remote_hpp_units_in_transit[type] = 0;
			}
		}
#endif /* TAF_ENABLE_HIGHPRIO */
	}
#endif /* TAF_ENABLE_DELEGATE */

	if (uni_state->total_units_in_transit[type] >= units) {
		uni_state->total_units_in_transit[type] -= units;
	} else {
		WL_TAFERR_DUMP(TAF_WLCT(taf_info),
			"(%x) overflow (%u)%s %u/%u/%u/%u%s hpp=%d/%d%s\n",
			taf_info->scheduler_index,
			index, TAF_TYPE(type), units,
			TAF_IAS_CUMUL(uni_state, index, type),
			TAF_IAS_TOTAL_SCHED(uni_state, index, type),
			uni_state->total_units_in_transit[type],
			taf_scheduler_running(taf_info) ? " taf running" : "",
			important, hpp_only,
		        ias_info->bounce_protect_p ?
			(*ias_info->bounce_protect_p ? " bounced" : "") : "");
		++ias_info->debug.traffic_stat_overflow;
		uni_state->total_units_in_transit[type] = 0;
	}

#if TAF_ENABLE_HIGHPRIO
	if (important && TAF_TYPE_IS_DL(type)) {
		if (uni_state->hpp.total_units_in_transit[type] >= units) {
			uni_state->hpp.total_units_in_transit[type] -= units;
			uni_state->hpp.cumul_units[index][type] += units;
		} else {
			WL_TAFERR_DUMP(TAF_WLCT(taf_info), "(%x) important overflow (%u)%s "
				"%u/%u/%u/%u/%u/%u%s hpp=%d/%d\n",
				taf_info->scheduler_index,
				index, TAF_TYPE(type), units,
				TAF_IAS_CUMUL(uni_state, index, type),
				TAF_IAS_PRIO_CUMUL(uni_state, index, type),
				TAF_IAS_TOTAL_SCHED(uni_state, index, type),
				TAF_IAS_PRIO_TOTAL_SCHED(uni_state, index, type),
				uni_state->hpp.total_units_in_transit[type],
				taf_scheduler_running(taf_info) ? " taf running" : "",
				important, hpp_only);
			++ias_info->debug.traffic_stat_overflow;
			uni_state->hpp.total_units_in_transit[type] = 0;
		}

	} else if (important) {
		TAF_ASSERT(0);
	}
	if (TAF_IAS_PRIO_TUIT(uni_state, TAF_TYPE_DL) > TAF_IAS_TUIT(uni_state, TAF_TYPE_DL)) {
		WL_TAFERR_DUMP(TAF_WLCT(taf_info), "%s hpp miscount: %u > %u hpp=%d/%d\n",
			TAF_TYPE(TAF_TYPE_DL),
			TAF_IAS_PRIO_TUIT(uni_state, TAF_TYPE_DL),
			TAF_IAS_TUIT(uni_state, TAF_TYPE_DL), important, hpp_only);
	}
#endif /* TAF_ENABLE_HIGHPRIO */

	WL_TAFM3(method, "idx %u, %u%s/%u/%u, %u:%u/%u/%u hpp=%d/%d\n",
		index, pkttag_units, TAF_TYPE(type),
		uni_state->cumul_units[index][type], uni_state->total_units_in_transit[type],
		uni_state->resched_index[0], uni_state->resched_units[0],
	        TAF_IAS_CUMUL(uni_state, uni_state->resched_index[0], TAF_TYPE_ALL),
		uni_state->waiting_schedule, important, hpp_only);

	if (ias_info->barrier && (last_sched = uni_state->prev_resched_index) >= 0) {
		last_sched -= (ias_info->barrier - 1);
		if (last_sched < 0) {
			last_sched += TAF_MAX_NUM_WINDOWS;
		}
		if (TAF_IAS_CUMUL(uni_state, last_sched, TAF_TYPE_ALL) <
				TAF_IAS_TOTAL_SCHED(uni_state, last_sched, TAF_TYPE_ALL)) {
			prev_complete = FALSE;
#if TAF_ENABLE_TAB
			if (TAB_ENABLED(taf_info)) {
				WL_TAFT2(taf_info, "%u barrier index %u units outstanding "
					"(%u/%u)\n",
					TAF_IAS_TOTAL_SCHED(uni_state, last_sched, TAF_TYPE_ALL) -
					TAF_IAS_CUMUL(uni_state, last_sched, TAF_TYPE_ALL),
					last_sched,
					TAF_IAS_CUMUL(uni_state, last_sched, TAF_TYPE_ALL),
					TAF_IAS_TOTAL_SCHED(uni_state, last_sched, TAF_TYPE_ALL));
			}
#endif
		}
	}

	cumul_units = TAF_IAS_CUMUL(uni_state, uni_state->resched_index[0], TAF_TYPE_ALL);

#ifdef TAF_DEBUG_VERBOSE
	if (cumul_units >= uni_state->resched_units[0]) {

		if (uni_state->waiting_schedule) {
			if (ias_info->debug.wait_start == 0) {
				WL_TAFT2(taf_info, "waiting for super scheduler\n");
				ias_info->debug.wait_start =
					taf_nowtime(taf_info, &now_time);
			}
		} else {
			if (ias_info->debug.wait_start != 0) {
				uint32 elapsed = taf_nowtime(taf_info, &now_time) -
					ias_info->debug.wait_start;
#if !TAF_LOGL2
				BCM_REFERENCE(elapsed);
#endif
				ias_info->debug.wait_start = 0;
				WL_TAFT2(taf_info, "supersched wait time %u us\n", elapsed);
			}
			if (!prev_complete && ias_info->debug.barrier_start == 0) {
				ias_info->debug.barrier_start =
					taf_nowtime(taf_info, &now_time);
				WL_TAFT2(taf_info, "waiting barrier (prev window %d)\n",
					last_sched);
			}
			if (prev_complete && ias_info->debug.barrier_start != 0) {
				uint32 elapsed = taf_nowtime(taf_info, &now_time) -
					ias_info->debug.barrier_start;
#if !TAF_LOGL2
				BCM_REFERENCE(elapsed);
#endif
				ias_info->debug.barrier_start = 0;

				WL_TAFT2(taf_info, "barrier total elapsed (waiting window %d) "
					"%u us\n", last_sched, elapsed);
			}
		}
	}
#endif /* TAF_DEBUG_VERBOSE */

	if (cumul_units >= uni_state->resched_units[0] && prev_complete &&
		!uni_state->waiting_schedule) {

		if (uni_state->star_packet_received) {
			return TRUE;
		}
		uni_state->star_packet_received = TRUE;

		TAF_READY_TO_SCHEDULE_SET(method, TAF_RTS_TID_ALL);

		WL_TAFT1(taf_info, "cumulative %d/%d  reschedule=%d, complete\n\n",
			uni_state->resched_index[0],
			TAF_UNITS_TO_MICROSEC(cumul_units),
			TAF_UNITS_TO_MICROSEC(uni_state->resched_units[0]));

		uni_state->prev_resched_index = uni_state->resched_index[0];

#if TAF_ENABLE_TAB
		if (TAB_ENABLED(taf_info)) {
			taf_ias_retrig_start(taf_info, 0, NULL);
		}
#endif
		if (uni_state->cycle_next == 1 && uni_state->cycle_now == 0) {
			if (uni_state->cycle_ready) {
				uni_state->resched_index[0]  = uni_state->resched_index[1];
				uni_state->resched_units[0]  = uni_state->resched_units[1];
				uni_state->star_packet_received = FALSE;
				uni_state->cycle_now = 1;
				uni_state->waiting_schedule = 1;
				WL_TAFT2(taf_info, "update star pkt %u:%u\n",
					uni_state->resched_index[0], uni_state->resched_units[0]);
			} else  {
				WL_TAFT2(taf_info, "super sched not ready\n");
			}
		} else if (uni_state->cycle_next == 0 && uni_state->cycle_now == 1) {
			uni_state->cycle_now = 0;
		} else {
			uni_state->resched_index[0] = ias_info->tag_star_index;
			uni_state->cycle_now = 0;
			uni_state->cycle_next = 0;
		}
		if (taf_info->super_active) {
			WL_TAFT1(taf_info, "super sched: wait %u/%u, cycle now %u; cycle next "
				"%u, prev index %u, ready %u, wait sched %u\n\n",
				uni_state->resched_index[0],
				TAF_UNITS_TO_MICROSEC(uni_state->resched_units[0]),
				uni_state->cycle_now, uni_state->cycle_next,
				uni_state->prev_resched_index, uni_state->cycle_ready,
				uni_state->waiting_schedule);
		}
	}

	if (now_time != 0) {
		TAF_IAS_NOWTIME_SYNC(method, now_time);
	}

	return TRUE;
}

static void BCMFASTPATH taf_ias_retro_score(taf_method_info_t* method, taf_scb_cubby_t* scb_taf,
	int tid, taf_list_type_t type, uint32 units_decr, uint32 units_incr)
{
	uint32 adj;
	bool net_incr;

	if (!scb_taf || !TAF_IAS_TID_STATE(scb_taf, tid)) {
		return;
	}

	if (method->ordering != TAF_LIST_SCORE_MINIMUM) {
		return;
	}

#if TAF_ENABLE_TAB
	if (TAB_ENABLED(method->taf_info) &&
		!TAF_TAB_OPT(TAF_IAS_METHOD_GROUP_INFO(method), RETRO_SCORE)) {
		return;
	} else
#endif
	if (!TAB_ENABLED(method->taf_info) &&
		!TAF_IAS_OPT(TAF_IAS_METHOD_GROUP_INFO(method), RETRO_SCORE)) {

		return;
	}

	if (units_decr > units_incr) {
		adj = units_decr - units_incr;
		net_incr = FALSE;
	} else {
		adj = units_incr - units_decr;
		net_incr = TRUE;
	}

	adj = taf_ias_units_to_score(method, scb_taf, tid,
		scb_taf->info.tech_type[type][tid], adj);

	if (net_incr) {
		TAF_TYPE_RSCORE(scb_taf, type) += (int32)adj;
	} else {
		TAF_TYPE_RSCORE(scb_taf, type) -= (int32)adj;
	}
	WL_TAFM2(method, MACF"%s %s %uus (%u units), net adj %s %uus (%u units)\n",
		TAF_ETHERC(scb_taf), TAF_TYPE(type),
		net_incr ? "+" : "-", TAF_UNITS_TO_MICROSEC(adj), adj,
		TAF_TYPE_RSCORE(scb_taf, type) >= 0 ? "+" : "-",
		TAF_UNITS_TO_MICROSEC((ABS(TAF_TYPE_RSCORE(scb_taf, type)))),
		ABS(TAF_TYPE_RSCORE(scb_taf, type)));
}

static bool BCMFASTPATH taf_ias_traffic_lost(taf_method_info_t* method, taf_scb_cubby_t* scb_taf,
	int tid, uint32 units, uint8 index, bool important, bool hpp_only, bool remote,
	taf_list_type_t type)
{
#if TAF_ENABLE_TAB
	if (TAB_ENABLED(method->taf_info) && SCB_HAS_AMT(scb_taf->scb)) {
		WL_TAFM1(method, MACF"%s tid %u [tab] %u:%u/%d/%d\n",
			TAF_ETHERC(scb_taf), TAF_TYPE(type), tid, units, index,
			important, hpp_only);
	}
#endif
	switch (method->type) {
		case TAF_EBOS:
			break;

		case TAF_ATOS:
		case TAF_ATOS2:
#if TAF_MORE_ATOS
		case TAF_ATOS3:
		case TAF_ATOS4:
#endif
			if (scb_taf && TAF_IAS_TID_STATE(scb_taf, tid)) {
				taf_ias_retro_score(method, scb_taf, tid, type, units, 0);
			} else {
				WL_TAFM2(method, "bad params "MACF" tid %u\n",
					TAF_SAFE_ETHERC(scb_taf), tid);
			}
			break;

		/* TAF_PSEUDO_RR not supported */
		default:
			TAF_ASSERT(0);
			break;
	}

	return taf_ias_handle_star(method, tid, units, index, important, hpp_only, remote, type);
}

/* function has to be 'safe' in case scb_taf is NULL */
static bool BCMFASTPATH taf_ias_pkt_lost(taf_method_info_t* method, taf_scb_cubby_t* scb_taf,
	int tid, void * p, taf_txpkt_state_t status, taf_list_type_t type)
{
	taf_ias_uni_state_t* uni_state = taf_method_get_uni_state(method);
	uint8 pkttag_index = TAF_PKT_TAG_INDEX(p, type);
	uint32 taf_pkt_time_units = TAF_PKTTAG_TO_UNITS(TAF_PKT_TAG_UNITS(p, type));

	BCM_REFERENCE(uni_state);

#if TAF_ENABLE_TAB
	if (TAF_GET_TAG_TAB(WLPKTTAG(p))) {
		return TRUE;
	}
	if (TAB_ENABLED(method->taf_info)) {
		WL_TAFERR_DUMP(TAF_WLCM(method), MACF" tid %u, unexpected non-tab lost packet "
			"(%d/%d/%s)\n",
			TAF_SAFE_ETHERC(scb_taf), tid, TAF_IS_TAGGED(WLPKTTAG(p)),
			wlc_taf_scheduler_blocked(method->taf_info),
			taf_opstate_name(TAF_OPSTATE_GET(method->taf_info)));
	}
#endif /* TAF_ENABLE_TAB */

	WL_TAFT3(method->taf_info, MACF"/%u, %u - %u/%u (%u) %s (tuit %u)\n",
		TAF_SAFE_ETHERC(scb_taf), tid, (uint32)TAF_UNITS_TO_MICROSEC(taf_pkt_time_units),
		pkttag_index,
		TAF_UNITS_TO_MICROSEC(TAF_IAS_TOTAL_SCHED(uni_state, pkttag_index, type)),
		uni_state->resched_index[0], TAF_TXPKT_STAT_TEXT(status),
		TAF_IAS_TUIT(uni_state, type));

	return taf_ias_traffic_lost(method, scb_taf, tid, taf_pkt_time_units, pkttag_index,
		TAF_PKT_TAG_IMPORTANT(p, type), TAF_PKT_TAG_HPPONLY(p, type), FALSE, type);
}

#if TAF_ENABLE_RX_MON
static void taf_ias_rx_mon_clear(taf_method_info_t* method,
	taf_ias_sched_rel_stats_t* rel_stats,
	taf_ias_scb_rx_stats_t* rx_stats,
	uint32 now_time)
{
	uint32 time_offset = now_time - TAF_IAS_RXMON_HOLD_LARGE;
	WL_TAFM2(method, "\n");

#if TAF_ENABLE_UL
	expl_memset(&rel_stats->data.ul, 0, sizeof(rel_stats->data.ul));
#endif
	expl_memset(rx_stats, 0, sizeof(*rx_stats));

	TAF_SET_SHORT_TIMESTAMP(rx_stats->max_aggn_short_timestamp, time_offset);
	TAF_SET_SHORT_TIMESTAMP(rx_stats->max_plen_short_timestamp, time_offset);
	TAF_SET_SHORT_TIMESTAMP(rx_stats->min_plen_short_timestamp, time_offset);

	rx_stats->prev_timestamp =
		rel_stats->data.calc_timestamp[TAF_STAT_RX] = time_offset;

	rel_stats->data.pkt_size_mean[TAF_STAT_RX] =
		rx_stats->pkt_size_min =
		rx_stats->pkt_size_max = TAF_PKT_SIZE_DEFAULT_UL;
}
#endif /* TAF_ENABLE_RX_MON */

#if TAF_ENABLE_RX_MON
static void BCMFASTPATH taf_ias_rx_mon_bytes(taf_scb_cubby_t* scb_taf,
	taf_ias_sched_rel_stats_t* rel_stats, taf_rxpkt_stats_t * stats, uint32 now_time)
{
	taf_ias_scb_rx_stats_t* rx_stats = TAF_IAS_SCB_RX_STATS(scb_taf);

	TAF_U32_INC(rx_stats->bytes, stats->rx.total_agglen);

	if (rel_stats->data.pkt_size_mean[TAF_STAT_RX] == 0) {
		rel_stats->data.pkt_size_mean[TAF_STAT_RX] =
			taf_ias_rx_stats_rx_pkt_size(rx_stats);
	}

	if (!SCB_GE_HE_ULMU_ADM(scb_taf->scb) && stats->rx.rate > 0) {
		/* this is non-triggered UL traffic, approximation for SU uplink */
		TAF_U32_INC(rx_stats->total_dur_units,
			TAF_MICROSEC_TO_UNITS(TAF_RX_PKT_OVERHEAD +
			((stats->rx.total_agglen * 8000) / stats->rx.rate)));

	}
}

static void BCMFASTPATH taf_ias_rx_mon_agg(taf_scb_cubby_t* scb_taf,
	taf_ias_sched_rel_stats_t* rel_stats, taf_rxpkt_stats_t * stats, uint32 now_time)
{
	uint32 max_rx_wsize = taf_scb_max_rx_wsize(scb_taf);
	taf_ias_scb_rx_stats_t* rx_stats = TAF_IAS_SCB_RX_STATS(scb_taf);
	uint32 max_aggn = taf_ias_rel_stats_rx_max_aggn(rx_stats, max_rx_wsize);
	uint32 aggn = MAX(stats->rx.rxstat_aggn, stats->rx.aggn);

	if (aggn > max_rx_wsize) {
		WL_TAFERR(TAF_WLCC(scb_taf), MACF" AGGN %u\n", TAF_ETHERC(scb_taf), aggn);
		TAF_ASSERT(0);
		return;
	}
	if (aggn == 0) {
		return;
	}

	TAF_U32_INC(rx_stats->scaled_pcount, aggn << TAF_STATS_SCALE_SHIFT);
	TAF_U32_INC(rx_stats->scaled_acount, TAF_STATS_QNTM);

	if ((rx_stats->max_aggn_short_timestamp != 0) && (aggn < max_aggn) &&
		TAF_SHORT_NOWTIME_ELAPSED(rx_stats->max_aggn_short_timestamp, now_time) >
		TAF_IAS_RXMON_HOLD_SMALL) {

		TAF_U32_INC(rx_stats->max_pcount,
			(3 * max_aggn + aggn - 3) << (TAF_STATS_SCALE_SHIFT - 2));
		return;
	}

	if (aggn >= max_aggn) {
		if (aggn > max_aggn) {
			WL_TAFM2(scb_taf->method, MACF" new max aggn %u -> %u\n",
				TAF_ETHERC(scb_taf), max_aggn, aggn);
		}
		TAF_SET_SHORT_TIMESTAMP(rx_stats->max_aggn_short_timestamp, now_time);
		max_aggn = aggn;
	}

	rx_stats->max_pcount = (max_aggn * rx_stats->scaled_acount);
}

static void BCMFASTPATH taf_ias_rx_mon_plen(taf_scb_cubby_t* scb_taf,
	taf_ias_sched_rel_stats_t* rel_stats, taf_rxpkt_stats_t * stats, uint32 now_time)
{
	taf_ias_scb_rx_stats_t* rx_stats = TAF_IAS_SCB_RX_STATS(scb_taf);
	uint32 max_plen = rx_stats->pkt_size_max;
	uint32 min_plen = rx_stats->pkt_size_min;
	uint32 plen;

	plen = stats->rx.max_agglen;

	if ((rx_stats->max_plen_short_timestamp != 0) && (plen < max_plen) &&
		TAF_SHORT_NOWTIME_ELAPSED(rx_stats->max_plen_short_timestamp, now_time) <
		TAF_IAS_RXMON_HOLD_LARGE) {

	} else if (plen >= max_plen) {
		if (plen > max_plen) {
			WL_TAFM2(scb_taf->method, MACF" new max plen %u -> %u\n",
				TAF_ETHERC(scb_taf), max_plen, plen);
		}
		TAF_SET_SHORT_TIMESTAMP(rx_stats->max_plen_short_timestamp, now_time);
		rx_stats->pkt_size_max = plen;

	} else {
		WL_TAFM2(scb_taf->method, MACF" reset max plen %u -> %u\n",
			TAF_ETHERC(scb_taf), max_plen, plen);
		rx_stats->pkt_size_max = plen;
	}

	plen = stats->rx.min_agglen;

	if ((rx_stats->min_plen_short_timestamp != 0) && (plen > min_plen) &&
		TAF_SHORT_NOWTIME_ELAPSED(rx_stats->min_plen_short_timestamp, now_time) <
		TAF_IAS_RXMON_HOLD_LARGE) {

	} else if (plen <= min_plen) {
		if (plen < min_plen) {
			WL_TAFM2(scb_taf->method, MACF" new min plen %u -> %u\n",
				TAF_ETHERC(scb_taf), min_plen, plen);
		}
		TAF_SET_SHORT_TIMESTAMP(rx_stats->min_plen_short_timestamp, now_time);
		rx_stats->pkt_size_min = plen;

	} else {
		WL_TAFM2(scb_taf->method, MACF" reset min plen %u -> %u\n",
			TAF_ETHERC(scb_taf), min_plen, plen);
		rx_stats->pkt_size_min = plen;
	}

	WL_TAFM3(scb_taf->method, MACF" min = %u, max = %u, mean = %u\n", TAF_ETHERC(scb_taf),
		rx_stats->pkt_size_min,
		rx_stats->pkt_size_max,
		rel_stats->data.pkt_size_mean[TAF_STAT_RX]);
}
#endif /* TAF_ENABLE_RX_MON */

#if TAF_ENABLE_RX_MON
static void BCMFASTPATH taf_ias_rx_mon_qn(taf_scb_cubby_t* scb_taf,
	taf_ias_sched_rel_stats_t* rel_stats, taf_rxpkt_stats_t * stats, uint32 now_time)
{
	taf_ias_scb_rx_stats_t* rx_stats = TAF_IAS_SCB_RX_STATS(scb_taf);

	if (rx_stats->bytes > stats->tgsts.total_qos_null_len) {
		rx_stats->bytes -= stats->tgsts.total_qos_null_len;
	} else {
		WL_TAFM1(scb_taf->method, MACF" qn byte adjust underflow! %u / %u\n",
			TAF_ETHERC(scb_taf), rx_stats->bytes,
			stats->tgsts.total_qos_null_len);
		rx_stats->bytes = 0;
	}

	if (stats->tgsts.qos_null_only) {
		TAF_U32_INC(rx_stats->scaled_trig_null_count, TAF_STATS_QNTM);
		TAF_SET_SHORT_TIMESTAMP(rx_stats->tgnull_short_timestamp, now_time);
	}
}

static void BCMFASTPATH taf_ias_rx_mon_tgsts(taf_scb_cubby_t* scb_taf,
		taf_ias_sched_rel_stats_t* rel_stats, taf_rxpkt_stats_t * stats, uint32 now_time)
{
	uint32 overhead;
	uint8  nusrs = stats->tgsts.nusrs;
	taf_ias_scb_rx_stats_t* rx_stats = TAF_IAS_SCB_RX_STATS(scb_taf);

	TAF_ASSERT(stats->tgsts.trig_count <= 1);

	if (stats->tgsts.trig_count != 1) {
		return;
	}
	TAF_U32_INC(rx_stats->scaled_trig_count,
		stats->tgsts.trig_count << TAF_STATS_SCALE_SHIFT);

	TAF_U32_INC(rx_stats->scaled_nusrs, nusrs << TAF_STATS_SCALE_SHIFT);

	if (stats->tgsts.nusrs > 0) {
#if TAF_ENABLE_UL
		overhead = (ias_cfg(scb_taf->method).overhead_ul) / stats->tgsts.nusrs;
#else
		overhead = TAF_RX_PKT_OVERHEAD / stats->tgsts.nusrs;
#endif
	} else {
		overhead = 0;
	}

	TAF_U32_INC(rx_stats->total_dur_units,
		TAF_MICROSEC_TO_UNITS(stats->tgsts.duration + overhead));

	TAF_U32_INC(rx_stats->rate, stats->tgsts.rate);

	WL_TAFM4(scb_taf->method, MACF" sudur %u, trig_count %u\n",
		TAF_ETHERC(scb_taf), stats->tgsts.duration, stats->tgsts.trig_count);
}
#endif /* TAF_ENABLE_UL */

#if TAF_ENABLE_RX_MON
static bool BCMFASTPATH taf_ias_rx_status(void * handle, taf_scb_cubby_t* scb_taf, int tid,
	int count, void * data, taf_rxpkt_state_t status)
{
	bool ret = TRUE;
	taf_method_info_t* method = handle;
	taf_ias_sched_data_t* ias_sched;
	taf_ias_sched_rel_stats_t* rel_stats;
	int stats_tid;
	bool ul_admitted = SCB_GE_HE_ULMU_ADM(scb_taf->scb);
	bool byte_update = FALSE;
	bool aggn_update = FALSE;
	bool plen_update = FALSE;
	bool qnull_update = FALSE;
	taf_ias_scb_rx_stats_t *rx_stats;

	if (!isset(&scb_taf->info.unified_rx_tid_ignore_bmp, tid)) {
		if (status == TAF_RXPKT_STATUS_UPDATE_BYTE_PKT_RATE) {
			if (ul_admitted && (count == 0)) {
				/* received a non-ampdu packet from UL admitted station */
				WL_TAFM2(method, MACF" tid %u received non AMPDU pkt size %u from "
					"UL admitted station\n", TAF_ETHERC(scb_taf), tid,
					((taf_rxpkt_stats_t*)data)->rx.total_agglen);
			}
			byte_update = (count >= 0);
			plen_update = TRUE;
			aggn_update = TRUE;

		} else if (status == TAF_RXPKT_STATUS_UPDATE_BYTE_PKT_RATE_TRIG_STATUS) {
			byte_update = (count != 0);
			qnull_update = ul_admitted;

		} else if (status == TAF_RXPKT_STATUS_UPDATE_QOS_NULL) {
			qnull_update = ul_admitted;
		}
	}

	if (byte_update || aggn_update || plen_update || qnull_update) {
		TAF_ASSERT(data);

		if (data == NULL) {
			return FALSE;
		}
	}

#if TAF_ENABLE_UL
	if (ul_admitted && TAF_OFDMA_OPT(method, ULTID_IGNRE)) {
		stats_tid = TAF_UL_PRIO;
	} else
#endif
	if (TAF_OPT(method, ULTID_IGNRE))  {
		stats_tid = TAF_UL_PRIO;
	} else {
		stats_tid = tid;
	}

	ias_sched = TAF_IAS_TID_STATE(scb_taf, stats_tid);

#if TAF_ENABLE_UL || TAF_ENABLE_RX_MON
	if (ias_sched == NULL) {
		taf_source_type_t s_idx = TAF_SOURCE_AMPDU;
#if TAF_ENABLE_UL
		s_idx = TAF_SOURCE_UL;
#endif /* TAF_ENABLE_UL */
		taf_ias_link_state(method, scb_taf, stats_tid, s_idx, TAF_LINKSTATE_INIT);
		ias_sched = TAF_IAS_TID_STATE(scb_taf, stats_tid);
	}
#endif /* TAF_ENABLE_UL || TAF_ENABLE_RX_MON */
	if (ias_sched == NULL) {
		WL_TAFM3(method, MACF" tid %u no ias_sched\n", TAF_ETHERC(scb_taf), stats_tid);
		return FALSE;
	}

	rel_stats = &ias_sched->rel_stats;
	rx_stats = TAF_IAS_SCB_RX_STATS(scb_taf);
	switch (status) {
		case TAF_RXPKT_STATUS_UPDATE_BYTE_PKT_RATE_TRIG_STATUS:
			taf_ias_rx_mon_tgsts(scb_taf, rel_stats,
				(taf_rxpkt_stats_t *)data, TAF_IAS_NOWTIME(method));
			/* fall through */

		case TAF_RXPKT_STATUS_UPDATE_BYTE_PKT_RATE:
			if (count < 0) {
				return ret;
			}

			if (byte_update) {
				taf_rxpkt_stats_t * stats = data;
				uint32 now_time = taf_timestamp(method->taf_info);

				TAF_IAS_NOWTIME_SYNC(method, now_time);
				taf_ias_decay_rx_stats(rel_stats, rx_stats,
					taf_ias_coeff_p(method),
					tid, now_time, FALSE);

				taf_ias_rx_mon_bytes(scb_taf, rel_stats,
					stats, TAF_IAS_NOWTIME(method));

				WL_TAFM3(method, MACF" tid %u/%u, byte count %u, rate %u Kbits/s, "
					"pps %u\n",
					TAF_ETHERC(scb_taf), tid, stats_tid,
					stats->rx.total_agglen,
					taf_ias_rx_Kbits_flow(scb_taf, stats_tid),
					taf_ias_rx_pcount_flow(scb_taf, stats_tid));
			}

			if (aggn_update) {
				taf_rxpkt_stats_t * stats = data;

				taf_ias_rx_mon_agg(scb_taf, rel_stats,
					stats, TAF_IAS_NOWTIME(method));
				WL_TAFM3(method, MACF" tid %u/%u, aggn = %3u, rx_stat aggn = "
					"%3u\n", TAF_ETHERC(scb_taf), tid, stats_tid,
					stats->rx.aggn,
					stats->rx.rxstat_aggn);
			}

			if (plen_update) {
				taf_rxpkt_stats_t * stats = data;

				taf_ias_rx_mon_plen(scb_taf, rel_stats,
					stats, TAF_IAS_NOWTIME(method));
				WL_TAFM3(method, MACF" tid %u/%u, min = %5u, max = %5u\n",
					TAF_ETHERC(scb_taf), tid, stats_tid, stats->rx.min_agglen,
					stats->rx.max_agglen);
			}

			/* fall through */
		case  TAF_RXPKT_STATUS_UPDATE_QOS_NULL:
			if (qnull_update) {
				taf_rxpkt_stats_t * stats = data;

				taf_ias_rx_mon_qn(scb_taf, rel_stats,
					stats, TAF_IAS_NOWTIME(method));

				if (stats->tgsts.qos_nulls > 0) {
					WL_TAFM3(method, MACF" tid %u/%u, qosnull bytes = %u, "
						"qosnull = %u, qosnull_only = %u\n",
						TAF_ETHERC(scb_taf), tid, stats_tid,
						stats->tgsts.total_qos_null_len,
						stats->tgsts.qos_nulls,
						stats->tgsts.qos_null_only);
				}
			}
			break;

		case TAF_RXPKT_STATUS_GET_BYTE_RATE:
			/* data contains a pointer to uint32 of Kbits/sec */
			if (data == NULL) {
				return FALSE;
			}
			*((uint32*)data) = taf_ias_rx_Kbits_flow(scb_taf, stats_tid);
			break;

		case TAF_RXPKT_STATUS_GET_PHY_RATE:
			/* data contains a pointer to uint32 of Kbits/sec */
			if (data == NULL) {
				return FALSE;
			}
#if TAF_ENABLE_UL
			*((uint32*)data) = taf_ias_ul_Kbits_phy(scb_taf);
#endif
			if (*((uint32*)data) == 0) {
				*((uint32*)data) = taf_ias_rx_Kbits_flow(scb_taf, stats_tid);
			}
			break;

		case TAF_RXPKT_STATUS_GET_RX_AGG_PKT_RATE:
			/* data contains a pointer to uint32 of avg ampdu rate */
			if (data == NULL) {
				return FALSE;
			}
			*((uint32*)data) = taf_ias_rx_acount_flow(scb_taf, stats_tid);
			break;

		case TAF_RXPKT_STATUS_GET_RX_AGGREGATION:
			/* data contains a pointer to uint32 of aggregation */
			if (data == NULL) {
				return FALSE;
			}
			*((uint32*)data) = taf_ias_rx_aggn(scb_taf, tid);
#if TAF_ENABLE_UL
			TAF_SET_AGG(ias_sched->rx_aggn, *((uint32*)data));
#endif
			break;

		case TAF_RXPKT_STATUS_GET_MAX_RX_AGGREGATION:
			/* data contains a pointer to uint32 of aggregation */
			if (data == NULL) {
				return FALSE;
			}
			*((uint32*)data) = taf_ias_rx_max_aggn(scb_taf, tid);
#if TAF_ENABLE_UL
			TAF_SET_AGG(ias_sched->rx_max_aggn, *((uint32*)data));
#endif
			break;

		case TAF_RXPKT_STATUS_GET_QNULL_DECI_RATE:
			/* data contains a pointer to uint32 of qosnull * 10, per second */
			if (data == NULL) {
				return FALSE;
			}
			*((uint32*)data) = taf_ias_rx_trignull10_rate(scb_taf, stats_tid);
			break;

		case TAF_RXPKT_STATUS_GET_QNULL_ELAPSED:
			/* data contains a pointer to uint32 of us elapsed since last qosnull */
			if (data == NULL) {
				return FALSE;
			}
			*((uint32*)data) =
				TAF_SHORT_NOWTIME_ELAPSED(rx_stats->tgnull_short_timestamp,
					TAF_IAS_NOWTIME(method));
			break;

#if TAF_ENABLE_UL
		case TAF_RXPKT_STATUS_UPDATE_SCHED_BYTES:
			if (count != 0) {
				WL_TAFM3(method, MACF" tid %u %s %d%s\n",
					TAF_ETHERC(scb_taf), tid,
					TAF_RXPKT_STAT_TEXT(status), count,
					data != NULL ? " banked" : "");
				taf_ias_ul_sched_adj(scb_taf, count, ias_sched,
					TAF_IAS_NOWTIME(method), taf_ias_coeff_p(method));
			}
			break;

		case TAF_RXPKT_STATUS_GET_PKT_INFO:
			/* data contains a pointer to taf_rxpkt_info_t */
			if (data != NULL) {
				taf_rxpkt_info_t * pkt_info = (taf_rxpkt_info_t *) data;

				ias_sched->rel_stats.data.pkt_size_mean[TAF_STAT_RX] =
					taf_ias_rx_pkt_size(scb_taf, tid);
				TAF_SET_AGG(ias_sched->rx_aggn, taf_ias_rx_aggn(scb_taf, tid));
				TAF_SET_AGG(ias_sched->rx_max_aggn,
					taf_ias_rx_max_aggn(scb_taf, tid));

				pkt_info->size.average = rel_stats->data.pkt_size_mean[TAF_STAT_RX];

				if (pkt_info->size.average == 0) {
					pkt_info->size.average = TAF_PKT_SIZE_INIT_UL(rel_stats);
				}

				pkt_info->size.peak = rel_stats->data.rx.pkt_size_max;
				if (pkt_info->size.peak == 0) {
					pkt_info->size.peak = TAF_PKT_SIZE_INIT_UL(rel_stats);
				}

				pkt_info->aggn.average = TAF_GET_AGG(ias_sched->rx_aggn);

				if (pkt_info->aggn.average == 0) {
					TAF_ASSERT(0);
					pkt_info->aggn.average = 16;
				}

				pkt_info->aggn.peak = TAF_GET_AGG(ias_sched->rx_max_aggn);

				if (pkt_info->aggn.peak == 0) {
					TAF_ASSERT(0);
					pkt_info->aggn.peak = 16;
				}
			} else {
				ret = FALSE;
			}
			break;
#endif /* TAF_ENABLE_UL */

		case TAF_RXPKT_STATUS_GET_RX_PKT_RATE:
			/* data contains a pointer to uint32 of avg packet rate */
			if (data == NULL) {
				return FALSE;
			}
			*((uint32*)data) = taf_ias_rx_pcount_flow(scb_taf, stats_tid);
			break;

#if TAF_ENABLE_UL
		case TAF_RXPKT_STATUS_GET_SCHED_RATE:
			/* data contains a pointer to uint32 of avg packet rate */
			if (data == NULL) {
				return FALSE;
			}
			*((uint32*)data) = taf_ias_sched_ul_Kbits_flow(scb_taf, stats_tid);
			break;

		case TAF_RXPKT_STATUS_GET_SCHED_DPKT_OVER:
			/* data contains a pointer to int32 of deci-pkts */
			if (data == NULL) {
				return FALSE;
			}
			*((int32*)data) = taf_ias_sched_ul_deci_overpkts(scb_taf, stats_tid);
			break;
#endif /* TAF_ENABLE_UL */

		default:
			ret = FALSE;
			break;
	}
	return ret;
}
#endif /* TAF_ENABLE_RX_MON */

static taf_list_type_t taf_ias_tx_status_type(taf_txpkt_state_t status)
{
#if TAF_ENABLE_UL
	if (status == TAF_TXPKT_STATUS_TRIGGER_COMPLETE ||
		status == TAF_TXPKT_STATUS_UL_SUPPRESSED) {

		return TAF_TYPE_UL;
	}
#endif
	return TAF_TYPE_DL;
}

#if TAF_ENABLE_TAB
static void BCMFASTPATH taf_ias_tab_status(taf_method_info_t* method,
	taf_scb_cubby_t* scb_taf, int tid, taf_list_type_t type, void* p, bool intermediate)
{
	taf_tab_status_t * taf_tab_status = (taf_tab_status_t *)p;
	uint8 window = taf_tab_status->taf.ias.index;
	taf_ias_sched_data_t* ias_sched = scb_taf ? TAF_IAS_TID_STATE(scb_taf, tid) : NULL;
	bool flush = taf_tab_status->puq_ps_clear;
	taf_ias_uni_state_t* uni_state = taf_method_get_uni_state(method);
	uint32 nowtime = taf_timestamp(method->taf_info);
	bool same_fid_continue;

	TAF_IAS_NOWTIME_SYNC(method, nowtime);

	if (scb_taf && ias_sched) {
		same_fid_continue = (taf_tab_status->fid == ias_sched->last_tab_status_fid);
		ias_sched->last_tab_status_fid = taf_tab_status->fid;
	} else {
		same_fid_continue = FALSE;
	}

	WL_TAFM2(method, MACF" tid %u, fid 0x%x %s window %d group %d%s, req %uus (taf %u units) / "
		"consumed %uus (scaled %us), ave consumed %u/1000%s%s%s%s\n",
		TAF_SAFE_ETHERC(scb_taf), tid, taf_tab_status->fid,
		same_fid_continue ? "continue" : "start",
		window,
		taf_tab_status->group_id, taf_tab_status->mufirst ? " mu_first" : "",
		taf_tab_status->requested_dur,
		taf_tab_status->taf_requested_dur,
		taf_tab_status->consumed_dur, taf_tab_status->lasttx_scaled_dur,
		scb_taf && ias_sched ? taf_ias_tab_airconsume(scb_taf, tid) : 0,
		taf_tab_status->level2 ? " L2":"",
		flush ? " puq_clr" : "",
		taf_tab_status->dontq ? " dontq" : "",
		intermediate ? " intermediate" : " complete");

	if (scb_taf && ias_sched) {
		taf_ias_decay_dl_stats(&ias_sched->rel_stats, taf_ias_coeff_p(method),
			nowtime, TAF_IS_MAP_MLO(scb_taf));

		if (!same_fid_continue || taf_tab_status->lasttx_usercount > 0) {
			TAF_U32_INC(ias_sched->rel_stats.data.tab.status_count, TAF_STATS_QNTM);
		}

		if (taf_tab_status->lasttx_usercount > 0) {
			if (taf_tab_status->consumed_dur > 0) {
				taf_ias_group_info_t* ias_info = TAF_IAS_METHOD_GROUP_INFO(method);
				uint32 retro_update;

				if (taf_tab_status->lasttx_usercount >= 2 &&
					TAF_TAB_OPT(ias_info, MU_RETRO)) {

					uint32 streams_max = TAF_WLCM(method)->stf->op_txstreams;
					uint32 streams_cap = taf_nss_dl(scb_taf);

					if (taf_tab_status->lasttx_scaled_dur == 0) {

						retro_update = taf_tab_status->lasttx_actual_dur /
							streams_max;

					} else if (taf_tab_status->lasttx_scaled_dur  <
							(taf_tab_status->lasttx_actual_dur / 2)) {

						retro_update = taf_tab_status->lasttx_actual_dur /
							streams_max;
					} else {
						retro_update = (taf_tab_status->lasttx_actual_dur *
							streams_cap) / streams_max;
					}
				} else if (taf_tab_status->lasttx_usercount >= 2 &&
					TAF_TAB_OPT(ias_info, MU_RETRO2)) {

					uint32 streams_max = TAF_WLCM(method)->stf->op_txstreams;
					uint32 streams_cap = taf_nss_dl(scb_taf);

					retro_update =
						(taf_tab_status->lasttx_actual_dur * streams_cap) /
						streams_max;
				} else {
					retro_update = taf_tab_status->lasttx_scaled_dur;
				}

				TAF_U32_INC(ias_sched->rel_stats.data.tab.usercount,
					taf_tab_status->lasttx_usercount << TAF_STATS_SCALE_SHIFT);
				taf_ias_retro_score(method, scb_taf, tid, type, 0,
					TAF_MICROSEC_TO_UNITS(retro_update));
			}
		}
	}

	if (intermediate) {
		return;
	}

	if (scb_taf && ias_sched) {
		/*
		 * NB tab-in-flight is decremented subsequently, so right now, the tab in flight
		 * is 1 more than it will be after this completion callback finishes
		 */
		WL_TAFC(scb_taf, "tid %u, tab in flight-- --> %u\n", tid,
			SCB_TABS_INFLT_VAL(scb_taf->scb, tid) - 1);

		if (taf_tab_status->consumed_dur > 0) {
			TAF_U32_INC(ias_sched->rel_stats.data.tab.reason_consume, TAF_STATS_QNTM);
		} else if (!flush) {
			TAF_U32_INC(ias_sched->rel_stats.data.tab.reason_noconsume, TAF_STATS_QNTM);

			if (taf_tab_status->mufirst && !scb_taf->info.inoperative &&
				taf_tab_status->reason == TAB_COMPL_RSN_GROUPTAB) {

				WL_TAFERR(TAF_WLCM(method), MACF" tid %u was mufirst and "
					"not consumed\n",
					TAF_ETHERC(scb_taf), tid);
			}
		}

		if (taf_tab_status->reason == TAB_COMPL_RSN_PUQEMPTY /* PUQ empty */ && !flush) {
			TAF_U32_INC(ias_sched->rel_stats.data.tab.reason_empty, TAF_STATS_QNTM);
			TAF_CLEAR_L2_ALLOW(scb_taf, tid);

		} else if (!flush) { /* reason other than empty */
			TAF_U32_INC(ias_sched->rel_stats.data.tab.reason_other, TAF_STATS_QNTM);
			TAF_CHECK_L2_PEND_TIME(scb_taf, tid, nowtime);

			/* puq is not empty, make sure a retrig will happen */
			if (SCB_TABS_INFLT_VAL(scb_taf->scb, tid) == 0) {
				taf_ias_retrig_start(method->taf_info,
						TAF_IAS_L2_RETRIG_POLL, NULL);
			}
		}

		if (taf_tab_status->reason == TAB_COMPL_RSN_EMLSRBUSY && !flush) {
			TAF_SET_SHORT_TIMESTAMP(ias_sched->lock_out_short_timestamp, nowtime);
		}
		if (taf_tab_status->reason == TAB_COMPL_RSN_SHDMAXN0 /* shadow max N */ && !flush) {
			TAF_SET_SHORT_TIMESTAMP(ias_sched->lock_out_short_timestamp, nowtime);
		}

		if (TAF_GET_L2_PENDING(scb_taf, tid) &&
			scb_taf->info.l2_tab_short_timestamp[tid] == 0) {

			TAF_SET_L2_PEND_TIME(scb_taf, tid, nowtime);
		}
		if (taf_tab_status->level2) {
			if (scb_taf->info.l2tab_inflight[tid]) {
				TAF_ASSERT(TAF_GET_L2_INFLIGHT(scb_taf, tid));
				scb_taf->info.l2tab_inflight[tid]--;
				if (scb_taf->info.l2tab_inflight[tid] == 0) {
					TAF_CLEAR_L2_INFLIGHT(scb_taf, tid);
				}
			} else {
				WL_TAFERR(TAF_WLCM(method),
					MACF" tid %u L2 tab with none in flight\n",
					TAF_ETHERC(scb_taf), tid);
				TAF_ASSERT(!TAF_GET_L2_INFLIGHT(scb_taf, tid));
			}
		}
		TAF_U32_INC(ias_sched->rel_stats.data.tab.consumed_units,
			TAF_MICROSEC_TO_UNITS(taf_tab_status->consumed_dur));
	} else {
		WL_TAFERR(TAF_WLCM(method), MACF" tid %u no context\n",
			TAF_SAFE_ETHERC(scb_taf), tid);
	}

	uni_state->completed_tabs[window][type]++;

	if (!flush) {
		taf_ias_retro_score(method, scb_taf, tid, type, taf_tab_status->taf_requested_dur,
			0);

		taf_ias_handle_star(method, tid, taf_tab_status->taf_requested_dur,
			window,
			taf_tab_status->taf.ias.important,
			taf_tab_status->taf.ias.hpp_only, taf_tab_status->remote, TAF_TYPE_DL);
	} else {
		if (scb_taf && !taf_tab_status->dontq && taf_tab_status->consumed_dur) {
			/* we can tx pkts with PSDONTQ set, with SCB in PS or PS transition mode.
			 * (eg) valid SCB in PS transition, can recv auth req pkt in PMF mode,
			 * could result in SA query sent with PSDONTQ flag. Future cases include
			 * PSPRETEND pkts tx in PS mode causing non-zero airtime for flush tabs.
			 */
			WL_TAFERR_DUMP(TAF_WLCM(method), MACF" tid %u flush with "
				"consumed airtime! %uus%s\n",
				TAF_SAFE_ETHERC(scb_taf), tid, taf_tab_status->consumed_dur,
				scb_taf->info.inoperative ? " PS" : "");
		}
		if (scb_taf && ias_sched) {
			uint32 inflight = TAF_SCB_PKTS_IN_FLT(scb_taf, tid);
			if (inflight > 0) {
				WL_TAFC(scb_taf, "tid %u, puq clear tab complete but "
					"%u packets still waiting\n", tid, inflight);

				TAF_SET_SHORT_TIMESTAMP(ias_sched->puq_clear_short_timestamp,
					nowtime);
			}
		}
	}
}
#endif /* TAF_ENABLE_TAB */

/* function has to be 'safe' in case scb_taf is NULL */
bool BCMFASTPATH taf_ias_tx_status(void * handle, taf_scb_cubby_t* scb_taf, int tid, void * p,
	taf_txpkt_state_t status)
{
	taf_method_info_t* method = handle;
	bool ret = FALSE;
	taf_list_type_t type = taf_ias_tx_status_type(status);
	taf_ias_sched_data_t* ias_sched;
	taf_ias_group_info_t* ias_info = TAF_IAS_METHOD_GROUP_INFO(method);

#if !TAF_ENABLE_UL
	BCM_REFERENCE(type);
#endif
	WL_TAFM4(method, MACF" tid %u %s%s\n", TAF_SAFE_ETHERC(scb_taf), tid,
		TAF_TXPKT_STAT_TEXT(status),
		(taf_scheduler_running(method->taf_info)) ? " (scheduler running)":"");

	if (taf_scheduler_running(method->taf_info)) {
		bool is_tagged = FALSE;

		switch (status) {
#if TAF_ENABLE_UL
			case TAF_TXPKT_STATUS_UL_SUPPRESSED:
			case TAF_TXPKT_STATUS_TRIGGER_COMPLETE:
				/* multiple fall throughs */

				TAF_ASSERT(TAF_TYPE_IS_UL(type));
				is_tagged = TAF_IS_TAGGED(WLULPKTTAG(p));
				break;
#endif

			case TAF_TXPKT_STATUS_REGMPDU:
			case TAF_TXPKT_STATUS_PKTFREE:
			case TAF_TXPKT_STATUS_PKTFREE_RESET:
			case TAF_TXPKT_STATUS_PKTFREE_DROP:
			case TAF_TXPKT_STATUS_SUPPRESSED:
			case TAF_TXPKT_STATUS_SUPPRESSED_FREE:
			case TAF_TXPKT_STATUS_PS_QUEUED:
			case TAF_TXPKT_STATUS_REQUEUED:
				/* multiple fall throughs */

				TAF_ASSERT(TAF_TYPE_IS_DL(type));
				is_tagged = TAF_IS_TAGGED(WLPKTTAG(p));
				break;

			case TAF_TXPKT_STATUS_UPDATE_TXSTATS:
			case TAF_TXPKT_STATUS_UPDATE_RATE:
				/* pointer 'p' is overridden with not-a-pointer value, is_tagged
				 * is FALSE
				 */
				is_tagged = FALSE;
				break;

			default:
				is_tagged = FALSE;
				TAF_ASSERT(0);
				break;
		}
		BCM_REFERENCE(is_tagged);

		if (is_tagged && (TAF_PKT_TAG_UNITS(p, type) <= TAF_PKTTAG_RESERVED)) {
			if (ias_info->bounce_protect_p) {
				*ias_info->bounce_protect_p = TRUE;
			}

			if (ias_info->protected_mode || !method->taf_info->scheduler_inhibit) {
				WL_TAFERR(TAF_WLCM(method), MACF"%s tid %u scheduler active %s "
					"(op_state = %s(%d), inhibit %u, bounce protect = %u)\n",
					TAF_SAFE_ETHERC(scb_taf), TAF_TYPE(type), tid,
					TAF_TXPKT_STAT_TEXT(status),
					taf_opstate_name(TAF_OPSTATE_GET(method->taf_info)),
					TAF_OPSTATE_GET(method->taf_info),
					method->taf_info->scheduler_inhibit,
					ias_info->bounce_protect_p ?
					*ias_info->bounce_protect_p : 0);
			} else {
				WL_TAFM1(method, MACF"%s tid %u scheduler active %s "
					"(op_state = %s(%d), inhibit %u)\n",
					TAF_SAFE_ETHERC(scb_taf), TAF_TYPE(type), tid,
					TAF_TXPKT_STAT_TEXT(status),
					taf_opstate_name(TAF_OPSTATE_GET(method->taf_info)),
					TAF_OPSTATE_GET(method->taf_info),
					method->taf_info->scheduler_inhibit);
			}
#ifdef TAF_DEBUG_VERBOSE
			WL_TAFM1(method, MACF"%s tid %u cur widx = %u, tagged widx = %u, "
				"units = %u, len = %u, source use 0x%x\n",
				TAF_SAFE_ETHERC(scb_taf), TAF_TYPE(type), tid,
				TAF_IAS_GROUP_INFO(method->taf_info)->tag_star_index,
				TAF_PKT_TAG_INDEX(p, type), TAF_PKT_TAG_UNITS(p, type),
				pkttotlen(TAF_WLCM(method)->osh, p),
				(scb_taf && TAF_IAS_TID_STATE(scb_taf, tid)) ?
				(TAF_IAS_TID_STATE(scb_taf, tid))->source_used : 0);

			if (scb_taf && scb_taf->scb) {
				struct pktq *q = !scb_taf->info.inoperative ?
					WLC_GET_CQ(TAF_WLCM(method)) :
					wlc_apps_get_psq(TAF_WLCM(method), scb_taf->scb);

				BCM_REFERENCE(q);

				WL_TAFM1(method, "queue avail %u (ps %u), cur rate %u, inflt %u\n",
					MIN(pktq_avail(q),
					pktqprio_avail_pkts(q, tid)),
					scb_taf->info.inoperative,
#if TAF_ENABLE_MU_TX
					scb_taf->info.scb_stats.global.rdata.rate
					[scb_taf->info.scb_stats.ias.data.ridx_used[type]].rate,
#else
					scb_taf->info.scb_stats.global.rdata.
					rate[TAF_RSPEC_SU_DL].rate,
#endif
					TAF_SCB_PKTS_IN_FLT(scb_taf, tid));
			}
			if (!method->taf_info->scheduler_inhibit) {
				WL_TAFERR_DUMP(TAF_WLCM(method), "status during scheduling\n");
				// TAF_ASSERT(0);
			}
#endif /* TAF_DEBUG_VERBOSE */
		} else if (is_tagged &&
			(ias_info->protected_mode ||
			!taf_scheduler_inhibited(method->taf_info))) {
			TAF_ASSERT(TAF_PKT_TAG_UNITS(p, type) == TAF_PKTTAG_PS);
		}
	}

	switch (status) {
		case TAF_TXPKT_STATUS_UPDATE_TXSTATS:
			ias_info = TAF_IAS_METHOD_GROUP_INFO(method);
			TAF_IAS_NOWTIME_SYNC(method, taf_timestamp(method->taf_info));

			if (scb_taf && p && (ias_sched = TAF_IAS_TID_STATE(scb_taf, tid))) {
				taf_txpkt_stats_t * taf_txstats = (taf_txpkt_stats_t *)p;
				taf_scheduler_scb_stats_t *scb_stats = TAF_SCH_SCB_STATS(scb_taf);

				taf_ias_decay_dl_stats(&ias_sched->rel_stats,
					taf_ias_coeff_p(method),
					TAF_IAS_NOWTIME(method),
					TAF_IS_MAP_MLO(scb_taf));

				taf_ias_decay_sch_stats(scb_stats,
					taf_ias_coeff_p(method), TAF_IAS_NOWTIME(method));

				/* Update ratelsel TXSTATUS */
				WL_TAFM3(method, MACF" tid %u %s (%u, in transit %u)\n",
					TAF_ETHERC(scb_taf), tid, TAF_TXPKT_STAT_TEXT(status),
					(uint32)(size_t)p, TXPKTPENDTOT(TAF_WLCM(method)));

				TAF_U32_INC(ias_sched->rel_stats.data.tx.scaled_pcount,
					taf_txstats->txsts.tx_count << TAF_STATS_SCALE_SHIFT);

				TAF_U32_INC(ias_sched->rel_stats.data.tx.scaled_acount,
					TAF_STATS_QNTM);

				/* Update NSS2 rotation related */
				if (IS_TT_MUMIMO(taf_txstats->txsts.tt) &&
					taf_txstats->txsts.succ_count) {
					int nssidx = taf_txstats->txsts.nssidx;
					int cap_nss = MIN(nssidx, TAF_MAX_MU_NSS - 1);

					TAF_U32_INC(scb_stats->
						global.rdata.tx.total_nss,
						((nssidx + 1) * taf_txstats->txsts.succ_count) <<
							TAF_STATS_SCALE_SHIFT);

					TAF_U32_INC(scb_stats->
						global.rdata.tx.total_rate[cap_nss],
						(taf_txstats->txsts.rate >>
						TAF_STATS_RATESCALE_SHIFT) *
						taf_txstats->txsts.succ_count);

					TAF_U32_INC(scb_stats->
						global.rdata.tx.total_pcount[cap_nss],
						taf_txstats->txsts.succ_count <<
						TAF_STATS_SCALE_SHIFT);

					if (nssidx > cap_nss) {
						WL_TAFM1(method,
							MACF" tid %u nss %u > %u\n",
							TAF_ETHERC(scb_taf), tid,
							nssidx + 1, cap_nss + 1);
					}
				}

				TAF_U32_INC(scb_stats->global.rdata.tx.total_airtime,
					TAF_MICROSEC_TO_UNITS(taf_txstats->txsts.airtime));

				WL_TAFM3(method, MACF" tid %u nss100 %u, air1000 %u,"
					" coeff %u, rate %u/%u\n",
					TAF_ETHERC(scb_taf),
					tid,
					taf_ias_tx_nss100(scb_taf),
					taf_ias_tx_air1000(scb_taf),
					taf_ias_tx_nssairc(scb_taf),
					taf_ias_tx_rate_nss(scb_taf, 1),
					taf_ias_tx_rate_nss(scb_taf, 2));
			}

#if TAF_ENABLE_HIGHPRIO
			if (ias_info->unified_state.hpp_available &&
				!method->taf_info->super_active &&
				TAF_IAS_OPT(ias_info, RETRIG_RESCH_HPP)) {

				taf_ias_retrig_start(method->taf_info, 0, NULL);
			} else
#endif
			if (ias_info->retrig_resch) {
				if (ias_info->retrig_barrier_wait) {
					taf_ias_group_retrig(method->taf_info);
				} else {
					taf_ias_retrig_update(method->taf_info);
				}
			}
			ret = TRUE;
			break;

		case TAF_TXPKT_STATUS_NONE:
		case TAF_TXPKT_STATUS_UPDATE_RATE:
			ret = TRUE;
			break;

		case TAF_TXPKT_STATUS_PKTFREE_RESET:
		case TAF_TXPKT_STATUS_REQUEUED:
			if (TAF_IS_TAGGED(WLPKTTAG(p))) {

				WL_TAFERR_DUMP(TAF_WLCM(method), MACF" tid %u %s\n",
					TAF_SAFE_ETHERC(scb_taf), tid,
					TAF_TXPKT_STAT_TEXT(status));
			}
			/* fall through */
		case TAF_TXPKT_STATUS_PKTFREE_DROP:
		case TAF_TXPKT_STATUS_SUPPRESSED_FREE:
			if (TAF_IS_TAGGED(WLPKTTAG(p)) &&
					TAF_PKT_TAG_UNITS(p, TAF_TYPE_DL) <= TAF_PKTTAG_RESERVED) {

				if (scb_taf && scb_taf->scb) {
					ret = taf_ias_pkt_lost(method, scb_taf, tid, p,
						status, TAF_TYPE_DL);
				}

				if (status == TAF_TXPKT_STATUS_REQUEUED) {
					WLPKTTAG(p)->pktinfo.taf.ias.units = 0;
					TAF_UNSET_TAG(WLPKTTAG(p));
				} else {
					WLPKTTAG(p)->pktinfo.taf.ias.units = TAF_PKTTAG_PROCESSED;
				}
			}
			break;

#if TAF_ENABLE_UL
		case TAF_TXPKT_STATUS_UL_SUPPRESSED:
			if (TAF_IS_TAGGED(WLULPKTTAG(p))) {

				ret = taf_ias_pkt_lost(method, scb_taf, tid,
					p, status, TAF_TYPE_UL);
				WLULPKTTAG(p)->units = TAF_PKTTAG_PROCESSED;
			}
			break;
#else
		case TAF_TXPKT_STATUS_UL_SUPPRESSED:
			TAF_ASSERT(0);
			break;
#endif /* TAF_ENABLE_UL */

		case TAF_TXPKT_STATUS_SUPPRESSED:
		case TAF_TXPKT_STATUS_PS_QUEUED:
#if TAF_ENABLE_PSQ_PULL
			if (TAF_IS_TAGGED(WLPKTTAG(p))) {
				if (TAF_PKT_TAG_UNITS(p, TAF_TYPE_DL) <= TAF_PKTTAG_RESERVED) {
					if (scb_taf && scb_taf->scb) {
						ret = taf_ias_pkt_lost(method, scb_taf, tid, p,
							status, TAF_TYPE_DL);
					}
				}
				WLPKTTAG(p)->pktinfo.taf.ias.units = 0;
				TAF_UNSET_TAG(WLPKTTAG(p));
			}
			break;
#endif /* TAF_ENABLE_SQS_PULL */
		case TAF_TXPKT_STATUS_REGMPDU:
		case TAF_TXPKT_STATUS_PKTFREE:
			if (TAF_IS_TAGGED(WLPKTTAG(p)) && !TAF_GET_TAG_TAB(WLPKTTAG(p)) &&
					TAF_PKT_TAG_UNITS(p, TAF_TYPE_DL) <= TAF_PKTTAG_RESERVED) {

				if (TAB_ENABLED(method->taf_info)) {
					WL_TAFERR(TAF_WLCT(method->taf_info),
						"unexpected %s %u/%u/%u/%u\n",
						TAF_TXPKT_STAT_TEXT(status),
						TAF_PKT_TAG_UNITS(p, TAF_TYPE_DL),
						TAF_PKT_TAG_INDEX(p, TAF_TYPE_DL),
						TAF_PKT_TAG_IMPORTANT(p, TAF_TYPE_DL),
						TAF_PKT_TAG_HPPONLY(p, TAF_TYPE_DL));
				}

				ret = taf_ias_handle_star(method, tid,
					TAF_PKT_TAG_UNITS(p, TAF_TYPE_DL),
					TAF_PKT_TAG_INDEX(p, TAF_TYPE_DL),
					TAF_PKT_TAG_IMPORTANT(p, TAF_TYPE_DL),
					TAF_PKT_TAG_HPPONLY(p, TAF_TYPE_DL), FALSE, TAF_TYPE_DL);
				WLPKTTAG(p)->pktinfo.taf.ias.units = TAF_PKTTAG_PROCESSED;
			}
			break;
#if TAF_ENABLE_UL
		case TAF_TXPKT_STATUS_TRIGGER_COMPLETE:
			if (TAF_IS_TAGGED(WLULPKTTAG(p))) {
				ret = taf_ias_handle_star(method, tid,
					TAF_PKT_TAG_UNITS(p, TAF_TYPE_UL),
					TAF_PKT_TAG_INDEX(p, TAF_TYPE_UL),
					FALSE, FALSE, FALSE, TAF_TYPE_UL);
				WLULPKTTAG(p)->units = TAF_PKTTAG_PROCESSED;
			}
			break;
#else
		case TAF_TXPKT_STATUS_TRIGGER_COMPLETE:
			TAF_ASSERT(0);
			break;
#endif /* TAF_ENABLE_UL */

#ifdef WLTAB
		case TAF_TXPKT_STATUS_TAB_COMPLETE:
#if TAF_ENABLE_TAB
			taf_ias_tab_status(method, scb_taf, tid, TAF_TYPE_DL, p, FALSE);
#else
			TAF_ASSERT(0);
#endif
			ret = TRUE;
			break;

		case TAF_TXPKT_STATUS_TAB_INTERMEDIATE:
#if TAF_ENABLE_TAB
			taf_ias_tab_status(method, scb_taf, tid, TAF_TYPE_DL, p, TRUE);
#else
			TAF_ASSERT(0);
#endif
			ret = TRUE;
			break;

		case TAF_TXPKT_STATUS_INTERMEDIATE:
			if (scb_taf && TAF_GET_L2_PENDING(scb_taf, tid)) {
				TAF_CLEAR_L2_PENDING(scb_taf, tid);
			}
			taf_ias_retrig_start(method->taf_info, 0, NULL);
			ret = TRUE;
			break;
#endif /* WLTAB */

		case TAF_NUM_TXPKT_STATUS_TYPES:
			TAF_ASSERT(0);
			break;
	}

	if (!ret &&
		((p && TAF_TYPE_IS_DL(type) && TAF_IS_TAGGED(WLPKTTAG(p)) &&
			(TAF_PKT_TAG_UNITS(p, TAF_TYPE_DL) == TAF_PKTTAG_PROCESSED)) ||
#if TAF_ENABLE_UL
			(TAF_TYPE_IS_UL(type) && TAF_IS_TAGGED(WLULPKTTAG(p)) &&
			(TAF_PKT_TAG_UNITS(p, TAF_TYPE_UL) == TAF_PKTTAG_PROCESSED)))) {
#else
			FALSE)) {
#endif /* TAF_ENABLE_UL */
		WL_TAFT3(method->taf_info, MACF"%s tid %u, pkt already processed\n",
			TAF_SAFE_ETHERC(scb_taf), TAF_TYPE(type), tid);
		ret = TRUE;
	}

	return ret;
}

#if TAF_ENABLE_TAB
static void taf_ias_restore_config(taf_method_info_t* method)
{
	taf_ias_group_info_t* ias_info = TAF_IAS_METHOD_GROUP_INFO(method);

	BCM_REFERENCE(ias_info);

#if TAF_ENABLE_HIGHPRIO
	ias_cfg(method).highprio_allow = TRUE;
#endif
#if TAF_ENABLE_MLO_V1
	if (WLC_IS_MLC_MAIN(TAF_WLCT(method->taf_info)) &&
			(!MLO_DOWN(TAF_WLCT(method->taf_info)->pub))) {
		method->taf_info->is_running_on_map = TRUE;
		ias_info->options |= (1 << TAF_OPT_IAS_MLO_ENABLE);
		ias_info->options |= (1 << TAF_OPT_IAS_MLO_ADJ_TAF_SCORE);
		ias_info->options |= (1 << TAF_OPT_IAS_MLO_ADJ_BW_SCALE);
	} else {
		method->taf_info->is_running_on_map = FALSE;
	}
#endif /* TAF_ENABLE_MLO_V1 */
	/* Enable solo release by default */
	ias_info->options |= (1 << TAF_OPT_IAS_SOLO_RELEASE);
#if TAF_ENABLE_NSS_ROTN
	/* Enable NSS Recommendation support at ucode */
	if (TAF_IAS_OPT(ias_info, NSS_FLAG)) {
		wlc_bmac_mhf(TAF_WLCT(method->taf_info)->hw, MXHF1,
				MXHF1_MMU_NSS2RECC, MXHF1_MMU_NSS2RECC, WLC_BAND_ALL);
	}
#endif
	ias_info->barrier = 2;
	ias_info->options2 |= (1 << TAF_OPT2_IAS_INFREQ_IMP);
}

/* This function disables currently unsupported / not-yet supported functionality with TAB mode */
static void taf_ias_tab_fix_config(taf_method_info_t* method, int enable)
{
	taf_ias_group_info_t* ias_info = TAF_IAS_METHOD_GROUP_INFO(method);

	BCM_REFERENCE(ias_info);

	if (enable) {
		taf_list_t* list = taf_ias_get_list_head(method);

		method->taf_info->super_active = FALSE;
		ias_info->unified_state.cycle_ready = 0;
#if TAF_ENABLE_MLO_V1
		ias_info->options &= ~(1 << TAF_OPT_IAS_MLO_ENABLE);
		ias_info->options &= ~(1 << TAF_OPT_IAS_MLO_ADJ_BW_SCALE);
		ias_info->options &= ~(1 << TAF_OPT_IAS_MLO_ADJ_TAF_SCORE);
#endif
#if TAF_ENABLE_NSS_ROTN
		ias_info->options &= ~(1 << TAF_OPT_IAS_NSS_FLAG);
#endif
		ias_info->barrier = 1;

		ias_info->options2 &= ~(1 << TAF_OPT2_IAS_INFREQ_IMP);

#if TAF_ENABLE_AGGH
		if (ias_info->agg_hold != 0) {
			taf_ias_agghold_reset(method);
			ias_info->agg_hold = 0;
			WL_TAFERR(TAF_WLCM(method), "disabling agg hold with tab mode\n");
		}
#endif
		while (list) {
			taf_scb_cubby_t *scb_taf = list->scb_taf;

			BCM_REFERENCE(scb_taf);
#if TAF_ENABLE_UL
			if (TAF_TYPE_IS_UL(list->type)) {
				TAF_ASSERT(taf_ul_enabled(method->taf_info));

				WL_TAFERR(TAF_WLCM(method), "evicting "MACF"%s with tab mode\n",
					TAF_ETHERC(scb_taf), TAF_TYPE(TAF_TYPE_UL));

				taf_ias_scb_state(method, scb_taf, TAF_SOURCE_UNDEFINED,
					TAF_PARAM(0), TAF_SCBSTATE_MU_UL_HEOFDMA);
				taf_ias_scb_state(method, scb_taf, TAF_SOURCE_UNDEFINED,
					TAF_PARAM(0), TAF_SCBSTATE_MU_UL_HEMIMO);
#ifdef TAF_11BE
				taf_ias_scb_state(method, scb_taf, TAF_SOURCE_UNDEFINED,
					TAF_PARAM(0), TAF_SCBSTATE_MU_UL_EHTOFDMA);
				taf_ias_scb_state(method, scb_taf, TAF_SOURCE_UNDEFINED,
					TAF_PARAM(0), TAF_SCBSTATE_MU_UL_EHTMIMO);
#endif
				list = list->next;
				wlc_taf_handle_ul_transition(scb_taf, FALSE);
				continue;
			}
#endif /* TAF_ENABLE_UL */
			list = list->next;
		}
	} else { /* TAB disabled */
		taf_ias_restore_config(method);
	}
}
#endif /* TAF_ENABLE_TAB */

#if TAF_ENABLE_SQS_PULL
static int32 taf_iasm_sched_state(void * handle, taf_scb_cubby_t * scb_taf, int tid, int count,
	taf_source_type_t s_idx, taf_sched_state_t state)
{
	taf_method_info_t* method = handle;

	switch (state) {
		case TAF_SCHED_STATE_DATA_BLOCK_FIFO:
			ias_cfg(method).data_block = count ? TRUE : FALSE;
			WL_TAFM1(method, "data block %u\n", ias_cfg(method).data_block);
			break;

		case TAF_SCHED_STATE_RESET:
			WL_TAFM1(method, "RESET\n");
			TAF_READY_TO_SCHEDULE_CLEAR(method);
			break;
		case TAF_SCHED_STATE_SET_MODE:
			ias_cfg(method).high = ias_cfg(method).sched_params[count].high;
			ias_cfg(method).low = ias_cfg(method).sched_params[count].low;
			taf_ias_time_settings_sync(method);
			break;

		default:
			break;
	}
	return BCME_OK;
}
#endif /* TAF_ENABLE_SQS_PULL */

#if TAF_ENABLE_HIGHPRIO
/* Update HPP and TXThrottle bit's based on tid */
static int
taf_ias_mark_hpp_txthrottle(taf_scb_cubby_t* scb_taf, int tid, taf_highprio_t check,
	taf_sched_state_t state)
{
	int ret = BCME_OK;

	switch (state) {
		case TAF_SCHED_STATE_DL_HIGHPRIO:
			if (check == TAF_HIGHPRIO_SET) {
				TAF_SET_DLLSA_TID(scb_taf, tid);
			} else if (check == TAF_HIGHPRIO_CLR) {
				TAF_CLEAR_DLLSA_TID(scb_taf, tid);
			} else if (check == TAF_HIGHPRIO_GET) {
				return TAF_GET_DLLSA_TID(scb_taf, tid);
			}
			break;

		case TAF_SCHED_STATE_DL_THRTLE:
			if (check == TAF_HIGHPRIO_SET) {
				TAF_SET_DLTXTLSA_TID(scb_taf, tid);
			} else if (check == TAF_HIGHPRIO_CLR) {
				TAF_CLEAR_DLTXTLSA_TID(scb_taf, tid);
			} else if (check == TAF_HIGHPRIO_GET) {
				return TAF_GET_DLTXTLSA_TID(scb_taf, tid);
			}
			break;
		default:
			ret = BCME_UNSUPPORTED;
			break;
	}
	return ret;
}
#endif /* TAF_ENABLE_HIGHPRIO */

static int32 taf_ias_sched_state(void * handle, taf_scb_cubby_t * scb_taf, int tid, int count,
	taf_source_type_t s_idx, taf_sched_state_t state)
{
	taf_method_info_t* method = handle;
	taf_ias_group_info_t* ias_info = TAF_IAS_METHOD_GROUP_INFO(method);
#if TAF_ENABLE_SQS_PULL && defined(WLSPP)
	taf_ias_sched_data_t* ias_sched;
#endif

	switch (state) {
		case TAF_SCHED_STATE_DATA_BLOCK_FIFO:
#if TAF_ENABLE_TAB
			if (!ias_cfg(method).data_block && count &&
				TAB_ENABLED(method->taf_info)) {

				taf_ias_tab_cleanup_all(method, TAF_SCHED_STATE_TEXT(state));
			}
#endif
			ias_cfg(method).data_block = count ? TRUE : FALSE;
			WL_TAFM1(method, "data block %u\n", ias_cfg(method).data_block);
			break;

#if TAF_ENABLE_SQS_PULL
		case TAF_SCHED_STATE_REWIND:
			if (scb_taf) {
				taf_instance_id_t instance;

				for (instance = TAF_INSTANCE_ID_LOCAL;
					instance < TAF_NUM_INSTANCE_ID; instance++) {

					WL_TAFM2(method, MACF" tid %u rewind %u pkts (instance %d "
						"pull remain = %u)\n",
						TAF_ETHERC(scb_taf), tid, count, instance,
						scb_taf->info.pkt_pull[instance].request[tid]);
#if TAF_ENABLE_DELEGATE
					if (!TAB_ENABLED(method->taf_info) ||
						!WLC_IS_MLC_MAIN(TAF_WLCM(method)) ||
						!TAF_IS_MLO(scb_taf)) {

						break;
					}
#endif
				}
			}
			break;
#endif /* TAF_ENABLE_SQS_PULL */

		case TAF_SCHED_STATE_RESET:
			taf_ias_clean_all_rspecs(method);
			TAF_READY_TO_SCHEDULE_SET(method, TAF_RTS_TID_ALL);
			WL_TAFM1(method, "clearing r_t_s hpp tids (was %02x)\n",
				TAF_READY_TO_SCHEDULE_GET_HPP(method));
			TAF_READY_TO_SCHEDULE_CLEAR_HPP(method);
			taf_ias_unified_reset(method);
			TAF_IAS_NOWTIME_SYNC(method, taf_timestamp(method->taf_info));
			expl_memset(&ias_info->resync, 0, sizeof(ias_info->resync));
			ias_cfg(method).sched_active = 0;
			ias_cfg(method).scheduled = 0;
			/* fall through */

		case TAF_SCHED_STATE_RESYNC:
			if (wlc_taf_scheduler_blocked(method->taf_info)) {
				ias_info->resync.deferred[TAF_TYPE_DL] = TRUE;
			} else {
				ias_info->resync.set[TAF_TYPE_DL] = TRUE;
			}
#if TAF_ENABLE_UL
			/* fall-through */
		case TAF_SCHED_STATE_RESYNC_UL:
			if (wlc_taf_scheduler_blocked(method->taf_info)) {
				ias_info->resync.deferred[TAF_TYPE_UL] = TRUE;
			} else {
				ias_info->resync.set[TAF_TYPE_UL] = TRUE;
			}
#endif /* TAF_ENABLE_UL */
			/* the following will re-sync lists if they were split */
			WL_TAFM1(method, "%s\n", TAF_SCHED_STATE_TEXT(state));
			(void)taf_ias_get_list_head_ptr(method);
			break;

#if TAF_ENABLE_UL
		case TAF_SCHED_STATE_UL_TID_IGNORE:
			if (count) {
				setbit(&scb_taf->info.unified_rx_tid_ignore_bmp, tid);
			} else {
				clrbit(&scb_taf->info.unified_rx_tid_ignore_bmp, tid);
			}
			break;
#endif /* TAF_ENABLE_UL */

		case TAF_SCHED_STATE_TX_MPDU_DENSITY:
			WL_TAFM1(method, "%s\n", TAF_SCHED_STATE_TEXT(state));
			ias_info->min_mpdu_dur[TAF_TYPE_DL] = TAF_MPDU_DENS_TO_UNITS(count);
			break;
		case TAF_SCHED_STATE_RX_MPDU_DENSITY:
			WL_TAFM1(method, "%s\n", TAF_SCHED_STATE_TEXT(state));
#if TAF_ENABLE_UL
			ias_info->min_mpdu_dur[TAF_TYPE_UL] = TAF_MPDU_DENS_TO_UNITS(count);
#endif
			break;
#if TAF_ENABLE_HIGHPRIO
		case TAF_SCHED_STATE_DL_HIGHPRIO:
			/* Fall through */
		case TAF_SCHED_STATE_DL_THRTLE:
			if (ias_cfg(method).highprio_allow) {
				WL_TAFM2(method, MACF" tid:%d, check:%d\n",
					TAF_ETHERC(scb_taf), tid, count);
				return taf_ias_mark_hpp_txthrottle(scb_taf, tid, count, state);
			} else {
				return BCME_UNSUPPORTED;
			}
			break;
#endif /* TAF_ENABLE_HIGHPRIO */
		case TAF_SCHED_STATE_DL_REL_STATUS:
		{
#if TAF_ENABLE_SQS_PULL && defined(WLSPP)
			taf_instance_id_t instance;
			int ret;

			TAF_INSTANCE(method->taf_info, instance);

			if (TAF_OPSTATE_GETI(method->taf_info, instance) !=
				TAF_MARKUP_REAL_PACKETS) {

				return BCME_NOTREADY;
			}
			if (tid < 0 || tid >= NUMPRIO) {
				return BCME_RANGE;
			}
			if (!(ias_sched = TAF_IAS_TID_STATE(scb_taf, tid))) {
				return BCME_NOTFOUND;
			}

			ret = scb_taf->info.pkt_pull[instance].request[tid];
#if TAF_ENABLE_DELEGATE
			if (instance != TAF_INSTANCE_ID_LOCAL) {
				WL_TAFT1(method->taf_info, MACF" tid %u, instance %d, status %d\n",
					TAF_ETHERC(scb_taf), tid, instance, ret);

			} else /* fall-through elses */
#endif
			if (ias_sched->release_config[TAF_TYPE_DL].done) {
				return 0;
			}
			return ret;
#else
			return BCME_UNSUPPORTED;
#endif /* TAF_ENABLE_SQS_PULL */
			break;
		}

		case TAF_SCHED_STATE_DL_SUSPEND:
			break;
#if TAF_ENABLE_TAB
		case TAF_SCHED_STATE_DL_L1_SUSPEND:
			if (TAB_ENABLED(method->taf_info)) {
				taf_ias_tab_cleanup(method->taf_info, scb_taf, tid,
					TRUE, TRUE, TAF_SCHED_STATE_TEXT(state));
			}
#endif
			break;

		case TAF_SCHED_STATE_DL_RELINQUISH:
		{
#if TAF_ENABLE_SQS_PULL && defined(WLSPP)
			int ret = 0;
			taf_instance_id_t instance;

			TAF_INSTANCE(method->taf_info, instance);

			if (TAF_OPSTATE_GETI(method->taf_info, instance) !=
				TAF_MARKUP_REAL_PACKETS) {

				return BCME_NOTREADY;
			}
			if (tid < 0 || tid >= NUMPRIO) {
				return BCME_RANGE;
			}
			if (!(ias_sched = TAF_IAS_TID_STATE(scb_taf, tid))) {
				return BCME_NOTFOUND;
			}
			if (!TAF_FLOW_LOCAL(scb_taf)) {
				TAF_ASSERT(0);
				return BCME_BADBAND;
			}

			if ((instance == TAF_INSTANCE_ID_LOCAL) &&
				(!ias_sched->release_config[TAF_TYPE_DL].done &&
				!ias_sched->release_config[TAF_TYPE_DL].completed)) {

				WL_TAFM3(method, MACF" tid %u, %s, local instance not done\n",
					TAF_ETHERC(scb_taf), tid,
					TAF_SCHED_STATE_TEXT(state));
				return BCME_BUSY;
			}
#if TAF_ENABLE_DELEGATE
			if (instance != TAF_INSTANCE_ID_LOCAL) {
				TAF_ASSERT(TAB_ENABLED(method->taf_info) &&
					TAF_IS_MLO(scb_taf));

				if (!(scb_taf->info.relinque_req[instance] & (1 << tid))) {
					WL_TAFM3(method, MACF" tid %u, %s, instance %d not "
						"relinquishable\n",
						TAF_ETHERC(scb_taf), tid,
						TAF_SCHED_STATE_TEXT(state), instance);

					return BCME_BUSY;
				}
				instance = TAF_INSTANCE_ID_LOCAL;
			}
#endif /* TAF_ENABLE_DELEGATE */

			do {
				ret += taf_ias_flow_complete(method, scb_taf, tid,
					instance, TAF_TYPE_DL);
#if TAF_ENABLE_DELEGATE
				if (!TAB_ENABLED(method->taf_info) || !TAF_IS_MLO(scb_taf)) {
					break;
				}
				instance++;
#else
				break;
#endif
			} while (instance < TAF_NUM_INSTANCE_ID);

			return ret;
#else
			return BCME_UNSUPPORTED;
#endif /* TAF_ENABLE_SQS_PULL */
		}
		case TAF_SCHED_STATE_SET_MODE:
			ias_cfg(method).high = ias_cfg(method).sched_params[count].high;
			ias_cfg(method).low = ias_cfg(method).sched_params[count].low;
			taf_ias_time_settings_sync(method);
			break;

		case TAF_SCHED_STATE_PROTECTED:
			if (ias_info->protected_mode) {
				WL_TAFI1(ias_info, "protected state permission refused\n");
#if TAF_ENABLE_TAB
				if (TAB_ENABLED(method->taf_info)) {
					/* follow up in case there is any L2 traffic coming later */
					taf_ias_retrig_start(method->taf_info,
						TAF_IAS_L2_RETRIG_POLL, NULL);
				}
#endif
				return BCME_BUSY;
			} else {
				return BCME_OK;
			}
			break;

#if TAF_ENABLE_TAB
		case TAF_SCHED_STATE_TAB_MODE:
			taf_ias_tab_fix_config(method, count);
			break;
#endif /* TAF_ENABLE_TAB */

#if TAF_ENABLE_DELEGATE
		case TAF_SCHED_STATE_REMOTE_BLOCK:
			if (TAB_ENABLED(ias_info->taf_info) && TAF_SOURCE_IS_REMOTE(s_idx)) {
				bool was_blocked = ias_info->unified_state.remote_blocked;

				ias_info->unified_state.remote_blocked = count ? TRUE : FALSE;

				if (was_blocked && !ias_info->unified_state.remote_blocked) {

					WL_TAFI1(ias_info, "unblocking remote\n");

				} else if (!was_blocked && ias_info->unified_state.remote_blocked) {
					taf_ias_retrig_start(ias_info->taf_info,
						TAF_IAS_L2_RETRIG_POLL, NULL);
#ifdef TAF_DBG
					ias_info->debug.remote_blocked++;
#endif
					WL_TAFI1(ias_info, "%s\n",
						TAF_SCHED_STATE_TEXT(state));
				}
				return BCME_OK;
			}
			return BCME_UNSUPPORTED;
			break;

		case TAF_SCHED_STATE_REMOTE_IS_BLOCKED:
			if (TAB_ENABLED(ias_info->taf_info) && TAF_SOURCE_IS_REMOTE(s_idx)) {
				if (ias_info->unified_state.remote_blocked) {
					WL_TAFI1(ias_info, "%s\n", TAF_SCHED_STATE_TEXT(state));

					return BCME_BUSY;
				}
			}
			return BCME_OK;
			break;
#endif /* TAF_ENABLE_DELEGATE */

		default:
			break;
	}
	return BCME_OK;
}

static int taf_ias_dl_trfstats(taf_method_info_t* method, taf_scb_cubby_t * scb_taf, int tid,
	uint32* now_time, taf_traffic_stats_t * stats, bool inc_rsb_stats)
{
	taf_ias_sched_rel_stats_t* rel_stats;
	uint32 normalise = taf_ias_norm(method);
	taf_ias_sched_data_t* ias_sched = TAF_IAS_TID_STATE(scb_taf, tid);
	taf_instance_id_t instance = (taf_instance_id_t)stats->instance;
	uint32 sched_count = 0;
	uint32 total_pcount = 0;
	uint32 total_bytes = 0;
	uint32 total_ncount = 0;
	uint32 total_units = 0;
	uint32 pkt_len = 0;
	uint32 rsb_count = 1;
#if TAF_ENABLE_MU_TX
	uint32 nusrs_dcount = 0;
#endif

	if (!ias_sched) {
		return BCME_NOTFOUND;
	}
	TAF_ASSERT(stats);

	rel_stats = &ias_sched->rel_stats;

	(void)taf_nowtime(method->taf_info, now_time);

	taf_ias_decay_dl_stats(rel_stats, taf_ias_coeff_p(method),
		*now_time, TAF_IS_MAP_MLO(scb_taf));

	stats->dl.aggsf.max = taf_aggsf(scb_taf, tid);
	stats->dl.aggsf.achvd = taf_ias_achvd_aggsf(scb_taf, tid);

	pkt_len = rel_stats->data.pkt_size_mean[TAF_STAT_DL];
	sched_count = rel_stats->data.sched_count[instance][TAF_TYPE_DL];
	total_bytes = rel_stats->data.release.nexus[instance].total_bytes;
	total_ncount = rel_stats->data.release.nexus[instance].total_ncount;
	total_pcount = rel_stats->data.release.nexus[instance].total_pcount;
	total_units = rel_stats->data.release.total_units;

#if TAF_ENABLE_MU_TX
	nusrs_dcount = taf_ias_rel_stats_mu100_usrs(rel_stats, TAB_ENABLED(method->taf_info),
		TAF_TYPE_DL);
#endif

#ifdef WDS_FREXP
	if (SCB_WDS(scb_taf->scb) && inc_rsb_stats) {
		wds_rsb_t* rsb = NULL;

		if ((rsb = wlc_wds_rsb_lkp(scb_taf->scb))) {
			taf_scb_cubby_t* rsb_scb_taf = NULL;
			while (rsb) {
				rsb_scb_taf = RSB_TAF_CUBBY(rsb);
				if (rsb_scb_taf) {
					ias_sched = TAF_IAS_TID_STATE(rsb_scb_taf, tid);
					if (ias_sched) {
						rel_stats = &ias_sched->rel_stats;

						taf_ias_decay_dl_stats(rel_stats,
							taf_ias_coeff_p(method),
							*now_time, TAF_IS_MAP_MLO(rsb_scb_taf));

						if (!TAF_STATS_VALID(rel_stats->data.release.
							nexus[instance].total_ncount)) {
							rsb = rsb->next;
							continue;
						}

						pkt_len += rel_stats->data.
							pkt_size_mean[TAF_STAT_DL];
						rsb_count++;

						sched_count += rel_stats->data.
							sched_count[instance][TAF_TYPE_DL];

						total_bytes += rel_stats->data.
							release.nexus[instance].total_bytes;

						total_ncount += rel_stats->data.release.
							nexus[instance].total_ncount;

						total_pcount += rel_stats->data.release.
							nexus[instance].total_pcount;

						total_units += rel_stats->data.release.total_units;
#if TAF_ENABLE_MU_TX
						nusrs_dcount +=
							taf_ias_rel_stats_mu100_usrs(rel_stats,
							TAB_ENABLED(method->taf_info), TAF_TYPE_DL);
#endif
					}
				}
				rsb = rsb->next;
			}
		}
	}
#endif /* WDS_FREXP */

	if (TAF_STATS_VALID(sched_count)) {
		if (instance == TAF_INSTANCE_ID_LOCAL) {
			stats->dl.release.units = taf_shiftdiv64(TAF_STATS_SCALE_SHIFT,
				total_units, sched_count);
		}

		stats->dl.release.bytes = taf_shiftdiv64(TAF_STATS_SCALE_SHIFT,
			total_bytes, sched_count);

		stats->dl.release.npkts = total_ncount /sched_count;

		stats->dl.release.ppkts = total_pcount / sched_count;

		stats->dl.per_second.interval = taf_shiftdiv64(TAF_STATS_SCALE_SHIFT,
			normalise, sched_count);
#if TAF_ENABLE_MU_TX
		stats->dl.release.nusrs_dcount = nusrs_dcount;
#endif
	} else {
		stats->dl.per_second.interval = 0;
	}

	stats->dl.release.npacket_len = pkt_len / rsb_count;

	stats->active = TAF_STATS_VALID(total_ncount);

	stats->dl.per_second.bytes = taf_muldiv64(1000000, total_bytes, normalise);

	stats->dl.per_second.Kbits = taf_muldiv64(8000, total_bytes, normalise);

	stats->dl.per_second.Mbits = (stats->dl.per_second.Kbits + 500) / 1000;

	stats->dl.per_second.units = taf_muldiv64(1000000, total_units, normalise);

	stats->dl.per_second.airtime = taf_muldiv64(1000,
		TAF_UNITS_TO_MICROSEC(total_units), normalise);

	stats->dl.per_second.ppkts = taf_muldiv64(1000000 >> TAF_STATS_SCALE_SHIFT,
		total_pcount, normalise);

	stats->dl.per_second.npkts = taf_muldiv64(1000000 >> TAF_STATS_SCALE_SHIFT,
		total_ncount, normalise);

	stats->dl.per_second.count = taf_muldiv64(1000000 >> TAF_STATS_SCALE_SHIFT,
		sched_count, normalise);

	return BCME_OK;
}

static int taf_ias_st_trfstats(taf_method_info_t* method, taf_scb_cubby_t * scb_taf, int tid,
	uint32* now_time, taf_traffic_stats_t * stats, bool inc_rsb_stats)
{
	taf_ias_sched_rel_stats_t* rel_stats;
	uint32 normalise = taf_ias_norm(method);
	taf_ias_sched_data_t* ias_sched = TAF_IAS_TID_STATE(scb_taf, tid);
	taf_instance_id_t instance;
	uint32 total_units = 0;
	uint32 total_ncount = 0;
	uint32 total_bytes = 0;
	uint32 scaled_acount = 0;

	if (!ias_sched) {
		return BCME_NOTFOUND;
	}
	TAF_ASSERT(stats);

	instance = (taf_instance_id_t)stats->instance;

	if (instance != TAF_INSTANCE_ID_LOCAL) {
		return BCME_BADBAND;
	}

	rel_stats = &ias_sched->rel_stats;

	(void)taf_nowtime(method->taf_info, now_time);

	taf_ias_decay_dl_stats(rel_stats, taf_ias_coeff_p(method),
		*now_time, TAF_IS_MAP_MLO(scb_taf));
	taf_ias_decay_sch_stats(TAF_SCH_SCB_STATS(scb_taf), taf_ias_coeff_p(method), *now_time);

	if (!TAF_STATS_VALID(rel_stats->data.tx.scaled_acount)) {
		stats->active = FALSE;
		return BCME_OK;
	}
	stats->active = TRUE;

	stats->tx.agg.dmpdus = ((rel_stats->data.tx.scaled_pcount * 10) +
			((rel_stats->data.tx.scaled_acount * 3) >> 2)) /
			(rel_stats->data.tx.scaled_acount);

	if (stats->tx.agg.dmpdus > (scb_taf->info.max_pdu * 10)) {
		stats->tx.agg.dmpdus = scb_taf->info.max_pdu * 10;
	}

	/* ampdu counts per second */
	stats->tx.agg.apkts = taf_muldiv64(1000000 >> TAF_STATS_SCALE_SHIFT,
		rel_stats->data.tx.scaled_acount, normalise);

#if TAF_ENABLE_DELEGATE
	if (SCB_IS_MLO(scb_taf->scb) && !WLC_IS_MLC_MAIN(TAF_WLCM(method))) {
		return BCME_OK;
	}
#endif /* TAF_ENABLE_DELEGATE */

	scaled_acount = rel_stats->data.tx.scaled_acount;
	total_ncount = rel_stats->data.release.nexus[instance].total_ncount;
	total_bytes = rel_stats->data.release.nexus[instance].total_bytes;
	total_units = rel_stats->data.release.total_units;

#ifdef WDS_FREXP
	if (SCB_WDS(scb_taf->scb) && inc_rsb_stats) {
		wds_rsb_t* rsb = NULL;

		if ((rsb = wlc_wds_rsb_lkp(scb_taf->scb))) {
			taf_scb_cubby_t* rsb_scb_taf = NULL;
			while (rsb) {
				rsb_scb_taf = RSB_TAF_CUBBY(rsb);
				if (rsb_scb_taf) {
					ias_sched = TAF_IAS_TID_STATE(rsb_scb_taf, tid);
					if (ias_sched) {
						rel_stats = &ias_sched->rel_stats;

						taf_ias_decay_dl_stats(rel_stats,
							taf_ias_coeff_p(method),
							*now_time, TAF_IS_MAP_MLO(rsb_scb_taf));

						if (!TAF_STATS_VALID(rel_stats->data.release.
							nexus[instance].total_ncount)) {
							rsb = rsb->next;
							continue;
						}

						total_ncount += rel_stats->data.release.
							nexus[instance].total_ncount;

						total_bytes += rel_stats->data.release.
							nexus[instance].total_bytes;
						total_units += rel_stats->data.release.total_units;
					}
				}
				rsb = rsb->next;
			}
		}
	}
#endif /* WDS_FREXP */

	stats->tx.agg.dsdus = ((total_ncount * 10) +
		((scaled_acount * 3) >> 2)) / (scaled_acount);

	stats->tx.agg.bytes = taf_shiftdiv64(TAF_STATS_SCALE_SHIFT,
		total_bytes, scaled_acount);

	stats->tx.agg.duration = taf_shiftdiv64(TAF_STATS_SCALE_SHIFT,
		TAF_UNITS_TO_MICROSEC(total_units), scaled_acount);

	stats->tx.mon.airtime =
		taf_ias_rel_stats_tx_air1000(TAF_SCH_SCB_STATS(scb_taf), normalise);
	stats->tx.mon.nss100 = taf_ias_rel_stats_tx_nss100(TAF_SCH_SCB_STATS(scb_taf));

	return BCME_OK;
}

#if TAF_ENABLE_RX_MON || TAF_ENABLE_UL
static void taf_ias_plen_trfstats(taf_scb_cubby_t * scb_taf, taf_ias_sched_rel_stats_t* rel_stats,
	int tid, taf_stat_type_t type, taf_traffic_plen_stats_t * pstat)
{
	taf_ias_scb_rx_stats_t *rx_stats = TAF_IAS_SCB_RX_STATS(scb_taf);

	if (type == TAF_STAT_RX) {
		pstat->avg = rel_stats->data.pkt_size_mean[TAF_STAT_RX] =
			taf_ias_rx_pkt_size(scb_taf, tid);
		pstat->max =  rx_stats->pkt_size_max;
		pstat->min =  rx_stats->pkt_size_min;
		pstat->used = taf_ul_pktsize(pstat->avg, pstat->max);
	}
}
#endif

#if TAF_ENABLE_RX_MON
static int taf_ias_rx_trfstats(taf_method_info_t* method, taf_scb_cubby_t * scb_taf, int tid,
	uint32* now_time, taf_traffic_stats_t * stats)
{
	taf_ias_sched_rel_stats_t* rel_stats;
	taf_ias_sched_data_t* ias_sched = TAF_IAS_TID_STATE(scb_taf, tid);
	taf_instance_id_t instance;
	taf_ias_scb_rx_stats_t *rx_stats = TAF_IAS_SCB_RX_STATS(scb_taf);
	uint32 max_rx_wsize = taf_scb_max_rx_wsize(scb_taf);

	if (!ias_sched) {
		return BCME_NOTFOUND;
	}
	TAF_ASSERT(stats);

	instance = (taf_instance_id_t)stats->instance;

	if (instance != TAF_INSTANCE_ID_LOCAL) {
		return BCME_BADBAND;
	}

	rel_stats = &ias_sched->rel_stats;

	(void)taf_nowtime(method->taf_info, now_time);

	taf_ias_decay_rx_stats(rel_stats, rx_stats, taf_ias_coeff_p(method),
		tid, *now_time, FALSE);

	if (rx_stats->time < (taf_ias_norm(method) / 2)) {
		WL_TAFERR(TAF_WLCM(method), MACF" tid %u rx.time %u (norm %u)\n",
			TAF_ETHERC(scb_taf), tid, rx_stats->time, taf_ias_norm(method));
		return BCME_DATA_NOTFOUND;
	}

	stats->active = TAF_STATS_VALID(rx_stats->scaled_pcount);

	taf_ias_plen_trfstats(scb_taf, rel_stats, tid, TAF_STAT_RX, &stats->rx.pktlen);

	stats->rx.mon.aggn = taf_ias_rel_stats_rx_aggn(rx_stats, max_rx_wsize);
	stats->rx.mon.aggn_max = taf_ias_rel_stats_rx_max_aggn(rx_stats, max_rx_wsize);

	stats->rx.mon.bytes = taf_muldiv64(1000000,
		rx_stats->bytes, rx_stats->time);

	stats->rx.mon.Kbits = taf_muldiv64(8000,
		rx_stats->bytes, rx_stats->time);

	stats->rx.mon.Mbits = (stats->rx.mon.Kbits + 500) / 1000;

	stats->rx.mon.ppkts = taf_muldiv64(1000000 >> TAF_STATS_SCALE_SHIFT,
		rx_stats->scaled_pcount, rx_stats->time);

	stats->rx.mon.apkts = taf_muldiv64(1000000 >> TAF_STATS_SCALE_SHIFT,
		rx_stats->scaled_acount, rx_stats->time);

	stats->rx.mon.trignull_dcount = taf_ias_rel_stats_trignull10_rate(rx_stats);

	stats->rx.mon.airtime = taf_muldiv64(1000,
		TAF_UNITS_TO_MICROSEC(rx_stats->total_dur_units), rx_stats->time);

	stats->rx.mon.sudur = taf_ias_rx_stats_sudur(rx_stats);
	stats->rx.mon.rate_Kbits = taf_ias_rx_stats_rate(rx_stats);
	stats->rx.mon.nusrs_dcount = taf_ias_rx_stats_ulusrs100(rx_stats);
	stats->rx.mon.triggers_dcount = taf_ias_rx_stats_trig10_rate(rx_stats);

#if TAF_ENABLE_UL
	stats->rx.mon.triggers_sched_dcount = taf_muldiv64(10,
		rx_stats->scaled_trig_count, rel_stats->data.sched_count[TAF_TYPE_UL]);
#endif

	return BCME_OK;
}
#endif /* TAF_ENABLE_RX_MON */

#if TAF_ENABLE_UL
static int taf_ias_ul_trfstats(taf_method_info_t* method, taf_scb_cubby_t * scb_taf, int tid,
	uint32* now_time, taf_traffic_stats_t * stats)
{
	taf_ias_sched_rel_stats_t* rel_stats;
	taf_ias_sched_data_t* ias_sched = TAF_IAS_TID_STATE(scb_taf, tid);
	uint32 normalise = taf_ias_norm(method);
	bool neg;
	taf_instance_id_t instance;

#if TAF_ENABLE_TAB
	if (TAB_ENABLED(method->taf_info)) {
		return BCME_UNSUPPORTED;
	}
#endif
	if (!ias_sched) {
		return BCME_NOTFOUND;
	}
	TAF_ASSERT(stats);

	instance = (taf_instance_id_t)stats->instance;

	if (instance != TAF_INSTANCE_ID_LOCAL) {
		return BCME_BADBAND;
	}

	rel_stats = &ias_sched->rel_stats;

	(void)taf_nowtime(method->taf_info, now_time);

	taf_ias_ul_decay_stats(rel_stats, taf_ias_coeff_p(method), *now_time);

	taf_ias_plen_trfstats(scb_taf, rel_stats, tid, TAF_STAT_RX, &stats->ul.pktlen);

	if (TAF_STATS_VALID(rel_stats->data.sched_count[TAF_TYPE_UL])) {
		stats->ul.per_second.interval = taf_shiftdiv64(TAF_STATS_SCALE_SHIFT,
			normalise, rel_stats->data.sched_count[TAF_TYPE_UL]);
		stats->active = TRUE;
	} else {
		stats->ul.per_second.interval = 0;
		stats->active = FALSE;
	}
	stats->ul.per_second.count = taf_muldiv64(1000000 >> TAF_STATS_SCALE_SHIFT,
		rel_stats->data.sched_count[TAF_TYPE_UL], normalise);

#ifdef TAF_DBG
	if (TAF_STATS_VALID(rel_stats->data.ul.update_count)) {
		stats->ul.per_second.update_interval = taf_shiftdiv64(TAF_STATS_SCALE_SHIFT,
			normalise, rel_stats->data.ul.update_count);
	} else {
		stats->ul.per_second.update_interval = 0;
	}
	stats->ul.per_second.update_dcount = taf_muldiv64(10000000 >> TAF_STATS_SCALE_SHIFT,
		rel_stats->data.ul.update_count, normalise);
#endif /* TAF_DBG */

	stats->ul.per_second.airtime = taf_muldiv64(1000,
		TAF_UNITS_TO_MICROSEC(rel_stats->data.ul.total_units), normalise);

	stats->ul.per_second.Kbits = taf_muldiv64(8000, rel_stats->data.ul.total_bytes, normalise);
	stats->ul.per_second.Mbits = (stats->ul.per_second.Kbits + 500) / 1000;

	neg = rel_stats->data.ul.adj_bytes < 0;
	if (neg) {
		rel_stats->data.ul.adj_bytes = -rel_stats->data.ul.adj_bytes;
	}
	stats->ul.per_second.Kbits_adj = taf_muldiv64(8000, rel_stats->data.ul.adj_bytes,
		normalise);
	if (neg) {
		rel_stats->data.ul.adj_bytes = -rel_stats->data.ul.adj_bytes;
		stats->ul.per_second.Kbits_adj = -stats->ul.per_second.Kbits_adj;
	}

	if (stats->ul.pktlen.avg > 0) {
		stats->ul.per_second.ppkts = taf_muldiv64(1000000,
			rel_stats->data.ul.total_bytes, stats->ul.pktlen.avg * normalise);
	}

	if (TAF_STATS_VALID(rel_stats->data.sched_count[TAF_TYPE_UL])) {
		stats->ul.release.units = taf_shiftdiv64(TAF_STATS_SCALE_SHIFT,
			rel_stats->data.ul.total_units, rel_stats->data.sched_count[TAF_TYPE_UL]);

		stats->ul.release.bytes = taf_shiftdiv64(TAF_STATS_SCALE_SHIFT,
			rel_stats->data.ul.total_bytes, rel_stats->data.sched_count[TAF_TYPE_UL]);
	} else {
		stats->ul.release.units = 0;
		stats->ul.release.bytes = 0;
	}
	stats->ul.release.nusrs_dcount = taf_ias_rel_stats_mu100_usrs(rel_stats,
		TAB_ENABLED(method->taf_info), TAF_TYPE_UL);

	stats->ul.release.deci_pkts = taf_ias_sched_ul_deci_overpkts(scb_taf, tid);
	stats->ul.ul_txdur  = ias_sched->ul_txdur;

	return BCME_OK;
}
#endif /* TAF_ENABLE_UL */

#if TAF_ENABLE_HIGHPRIO
static int taf_ias_hp_trfstats(taf_method_info_t* method, taf_scb_cubby_t * scb_taf, int tid,
	uint32* now_time, taf_traffic_stats_t *stats)
{
	taf_ias_sched_data_t* ias_sched = TAF_IAS_TID_STATE(scb_taf, tid);
	taf_instance_id_t instance;

	if (!ias_sched) {
		return BCME_NOTFOUND;
	}
	TAF_ASSERT(stats);

	instance = (taf_instance_id_t)stats->instance;

	if (instance != TAF_INSTANCE_ID_LOCAL) {
		return BCME_BADBAND;
	}

	/* Update the HPP and TXThrottle counters, only when dllsa/ullsa is enabled */
	if (TAF_GET_DLLSA_TID(scb_taf, tid) || TAF_GET_DLTXTLSA_TID(scb_taf, tid)) {
		stats->active = TRUE;
		stats->hp.txthrtl_cnt = ias_sched->rel_stats.hpp.txthrtl_cnt;
		stats->hp.only_cnt = ias_sched->rel_stats.hpp.only_cnt;

		/* TODO: For now, every dump call clearing the counters */
		expl_memset(&ias_sched->rel_stats.hpp, 0, sizeof(ias_sched->rel_stats.hpp));
	} else {
		stats->active = FALSE;
	}

	return BCME_OK;
}
#endif /* TAF_ENABLE_HIGHPRIO */

#if TAF_ENABLE_TAB
static int taf_ias_tb_trfstats(taf_method_info_t* method, taf_scb_cubby_t * scb_taf, int tid,
	uint32* now_time, taf_traffic_stats_t * stats)
{
	taf_ias_sched_rel_stats_t* rel_stats;
	uint32 normalise = taf_ias_norm(method);
	taf_ias_sched_data_t* ias_sched = TAF_IAS_TID_STATE(scb_taf, tid);
	taf_instance_id_t instance;

	if (!ias_sched) {
		return BCME_NOTFOUND;
	}
	TAF_ASSERT(stats);

	instance = (taf_instance_id_t)stats->instance;

	if (instance != TAF_INSTANCE_ID_LOCAL) {
		return BCME_BADBAND;
	}

	rel_stats = &ias_sched->rel_stats;

	(void)taf_nowtime(method->taf_info, now_time);

	taf_ias_decay_dl_stats(rel_stats, taf_ias_coeff_p(method),
		*now_time, TAF_IS_MAP_MLO(scb_taf));

	stats->tb.min_l2 = ias_sched->min_l2;

	if (TAF_STATS_VALID(rel_stats->data.sched_tab_count[TAF_TYPE_DL])) {
		stats->tb.release.units = taf_shiftdiv64(TAF_STATS_SCALE_SHIFT,
			rel_stats->data.tab.total_units,
			rel_stats->data.sched_tab_count[TAF_TYPE_DL]);

		stats->tb.release.l2_count = taf_shiftdiv64(TAF_STATS_SCALE_SHIFT,
			rel_stats->data.tab.total_units,
			rel_stats->data.sched_tab_count[TAF_TYPE_DL]);

		stats->tb.per_second.interval = taf_shiftdiv64(TAF_STATS_SCALE_SHIFT,
			normalise, rel_stats->data.sched_tab_count[TAF_TYPE_DL]);
#if TAF_ENABLE_MU_TX
		stats->tb.release.nusrs_dcount = taf_ias_rel_stats_mu100_usrs(rel_stats,
			TAB_ENABLED(method->taf_info), TAF_TYPE_DL);
#endif
#if TAF_ENABLE_HIGHPRIO
		stats->tb.release.hpp_count = rel_stats->data.tab.hpp_count;
		rel_stats->data.tab.hpp_count = 0;
#endif
	} else {
		stats->tb.per_second.interval = 0;
	}

	if (TAF_STATS_VALID(rel_stats->data.tab.reason_noconsume) ||
		TAF_STATS_VALID(rel_stats->data.tab.reason_consume)) {

		uint32 total = rel_stats->data.tab.reason_consume +
			rel_stats->data.tab.reason_noconsume;

		stats->tb.status.pcent.reason_empty =  taf_muldiv64(10000,
			rel_stats->data.tab.reason_empty, total);

		stats->tb.status.pcent.reason_noconsume = taf_muldiv64(10000,
			rel_stats->data.tab.reason_noconsume, total);

		/*
		 * stats->tb.status.pcent.reason_emlsr =  taf_muldiv64(1000,
		 * rel_stats->data.tab.reason_lsr, total);
		 */

		stats->tb.status.pcent.reason_other =  taf_muldiv64(1000,
			rel_stats->data.tab.reason_other, total);

		stats->tb.status.rate10.reason_empty =
			taf_muldiv64(10000000 >> TAF_STATS_SCALE_SHIFT,
			rel_stats->data.tab.reason_empty, normalise);

		stats->tb.status.rate10.reason_noconsume =
			taf_muldiv64(10000000 >> TAF_STATS_SCALE_SHIFT,
			rel_stats->data.tab.reason_noconsume, normalise);

		/*
		 * stats->tb.status.rate10.reason_emlsr =
		 * taf_muldiv64(10000000 >> TAF_STATS_SCALE_SHIFT,
		 * rel_stats->data.tab.reason_lsr, normalise);
		 */

		stats->tb.status.rate10.reason_other =
			taf_muldiv64(10000000 >> TAF_STATS_SCALE_SHIFT,
			rel_stats->data.tab.reason_other, normalise);

		stats->tb.status.units_consumed = taf_shiftdiv64(TAF_STATS_SCALE_SHIFT,
			rel_stats->data.tab.consumed_units, rel_stats->data.tab.reason_consume);

		stats->tb.status.airtime_consumed = taf_muldiv64(1000,
			TAF_UNITS_TO_MICROSEC(rel_stats->data.tab.consumed_units), normalise);

		stats->tb.status.aggp_per_tab = taf_muldiv64(100, rel_stats->data.tab.status_count,
			rel_stats->data.sched_tab_count[TAF_TYPE_DL]);

		stats->tb.status.aggp_dur = taf_shiftdiv64(TAF_STATS_SCALE_SHIFT,
			TAF_UNITS_TO_MICROSEC(rel_stats->data.tab.consumed_units),
			rel_stats->data.tab.status_count);
	}

#if TAF_ENABLE_MU_TX
	stats->tb.status.nusrs_dcount = taf_ias_tx_stats_mu100_usrs(rel_stats, TRUE, TAF_TYPE_DL);

	stats->tb.per_second.mufirst = taf_muldiv64(1000000 >> TAF_STATS_SCALE_SHIFT,
		rel_stats->data.mufirst[TAF_TYPE_DL], normalise);
#endif
	stats->active = TAF_STATS_VALID(rel_stats->data.sched_tab_count[TAF_TYPE_DL]);

	stats->tb.per_second.units =
		taf_muldiv64(1000000, rel_stats->data.tab.total_units, normalise);

	stats->tb.per_second.airtime = taf_muldiv64(1000,
		TAF_UNITS_TO_MICROSEC(rel_stats->data.tab.total_units), normalise);

	stats->tb.per_second.count = taf_muldiv64(1000000 >> TAF_STATS_SCALE_SHIFT,
		rel_stats->data.sched_tab_count[TAF_TYPE_DL], normalise);

	stats->tb.per_second.l2_count = taf_muldiv64(1000000 >> TAF_STATS_SCALE_SHIFT,
		rel_stats->data.sched_l2_tab_count[TAF_TYPE_DL], normalise);

	stats->tb.per_second.status = taf_muldiv64(1000000 >> TAF_STATS_SCALE_SHIFT,
		rel_stats->data.tab.status_count, normalise);

	return BCME_OK;
}
#endif /* TAF_ENABLE_TAB */

static int taf_ias_group_sched_upd(wlc_taf_info_t *taf_info,
	taf_sched_trig_type_t taf_sched_trig_type)
{
#ifdef TAF_DBG
	taf_ias_group_info_t* ias_info = TAF_IAS_GROUP_INFO(taf_info);
#endif /* TAF_DBG */
	if ((taf_sched_trig_type < TAF_NUM_SCHED_TRIG_TYPES) &&
			(taf_sched_trig_type >= 0)) {
#ifdef TAF_DBG
		ias_info->debug.taf_sched_trig[taf_sched_trig_type]++;
#endif /* TAF_DBG */
		return BCME_OK;
	}
	return BCME_UNSUPPORTED;
}

static int taf_ias_traffic_stats(void * handle, taf_scb_cubby_t * scb_taf, int tid,
	taf_traffic_stats_t * stats)
{
	taf_method_info_t* method = (taf_method_info_t*)handle;
	uint32 now_time = taf_timestamp(method->taf_info);
	int ret = BCME_UNSUPPORTED;
	taf_instance_id_t instance = stats->instance;
	taf_traffic_stats_kind_t kind = stats->kind;
	bool inc_rsb_stats = stats->inc_rsb_stats;

	if (!TAF_WLCM(method)->pub->up) {
		return BCME_NOTUP;
	}

	if (taf_is_bypass(method->taf_info)) {
		return BCME_UNSUPPORTED;
	}

	TAF_IAS_NOWTIME_SYNC(method, now_time);

#if TAF_ENABLE_DELEGATE
	if (instance < TAF_INSTANCE_ID_LOCAL || instance >= TAF_NUM_INSTANCE_ID) {
		return BCME_BADBAND;
	}
	if (TAB_ENABLED(method->taf_info) && SCB_IS_MLO(scb_taf->scb)) {
		/* do nothing */
	} else /* fall-through else */
#endif
	if (instance != TAF_INSTANCE_ID_LOCAL) {
		return BCME_BADBAND;
	}

	expl_memset(stats, 0, sizeof(*stats));
	stats->kind = kind;
	stats->instance = instance;
	stats->inc_rsb_stats = inc_rsb_stats;

	switch (kind) {
		case TAF_TRAFFIC_STATS_DL:
			ret = taf_ias_dl_trfstats(method, scb_taf, tid, &now_time, stats,
				stats->inc_rsb_stats);
			break;
		case TAF_TRAFFIC_STATS_TX:
			ret = taf_ias_st_trfstats(method, scb_taf, tid, &now_time, stats,
				stats->inc_rsb_stats);
			break;
#if TAF_ENABLE_RX_MON
		case TAF_TRAFFIC_STATS_RX:
			ret = taf_ias_rx_trfstats(method, scb_taf, tid, &now_time, stats);
			break;
#endif
#if TAF_ENABLE_UL
		case TAF_TRAFFIC_STATS_UL:
			ret = taf_ias_ul_trfstats(method, scb_taf, tid, &now_time, stats);
			break;
#endif
#if TAF_ENABLE_HIGHPRIO
		case TAF_TRAFFIC_STATS_HP:
			/* Update HPP and TXthrottle counters */
			ret = taf_ias_hp_trfstats(method, scb_taf, tid, &now_time, stats);
			break;
#endif
#if TAF_ENABLE_TAB
		case TAF_TRAFFIC_STATS_TB:
			ret = taf_ias_tb_trfstats(method, scb_taf, tid, &now_time, stats);
			break;
#endif
		default:
			break;
	}

	return ret;
}

int
BCMPAGEABLEFN(taf_ias_group_iovar)(void *handle, taf_scb_cubby_t * scb_taf, const char* cmd,
	wl_taf_define_t* result, struct bcmstrbuf* b)
{
	wlc_taf_info_t * taf_info = handle;
	taf_ias_group_info_t* ias_info = TAF_IAS_GROUP_INFO(taf_info);
	int status = BCME_UNSUPPORTED;
	const char* local_cmd = cmd;

	if (!cmd) {
		taf_scheduler_kind sched;
		bcm_bprintf(b, "%s group\n", taf_group_name[TAF_SCHEDULER_IAS_METHOD]);
		for (sched = TAF_EBOS; sched <= LAST_IAS_SCHEDULER; sched++) {
			taf_method_info_t* method = taf_get_method_info(taf_info, sched);
			if (method) {
				bcm_bprintf(b, "%d: %s\n", sched, TAF_SCHED_NAME(method));
			}
		}
		return BCME_OK;
	}
	if (scb_taf) {
		WL_TAFT1(taf_info, MACF" "EF_CHAR20"\n", TAF_ETHERC(scb_taf),
			EF_B2C_SAFE_LEN_20(cmd));
	} else {
		WL_TAFT1(taf_info, EF_CHAR20"\n", EF_B2C_SAFE_LEN_20(cmd));
	}

	if (!strcmp(cmd, "sta_barrier")) {
		uint32 barrier = ias_info->sta_barrier;
		int err = wlc_taf_param(&local_cmd, &barrier, 0, (TAF_MAX_NUM_WINDOWS - 2), b);

		if (err == TAF_IOVAR_OK_SET) {
			ias_info->sta_barrier = barrier;
#if !TAF_ENABLE_MU_TX
			ias_info->barrier = barrier;
#endif /* TAF_ENABLE_MU_TX */
		}
		result->misc = ias_info->sta_barrier;
		return err;
	}

#if TAF_ENABLE_MU_TX
	if (!strcmp(cmd, "dyn_barrier")) {
		uint32 barrier = ias_info->dyn_barrier;
		int err = wlc_taf_param(&local_cmd, &barrier, 0, (TAF_MAX_NUM_WINDOWS - 2), b);

		if (err == TAF_IOVAR_OK_SET) {
			ias_info->dyn_barrier = barrier;
		}
		result->misc = ias_info->dyn_barrier;
		return err;
	}
#endif /* TAF_ENABLE_MU_TX */

	if (!strcmp(cmd, "barrier")) {
		uint32 barrier = ias_info->barrier;
		int err = wlc_taf_param(&local_cmd, &barrier, 0, (TAF_MAX_NUM_WINDOWS - 2), b);
		result->misc = ias_info->barrier;
		return err;
	}

	if (!strcmp(cmd, "freq_limit")) {
		uint32 freq_limit = ias_info->freq_limit;
		int err = wlc_taf_param(&local_cmd, &freq_limit, 0, 4095, b);
		if (err == TAF_IOVAR_OK_SET) {
			ias_info->freq_limit = freq_limit;
		}
		result->misc = freq_limit;
		return err;
	}

	if (!strcmp(cmd, "immed")) {
		uint32 immed = ias_info->immed;
		int err = wlc_taf_param(&local_cmd, &immed, 0, 0xFFFFF, b);
		if (err == TAF_IOVAR_OK_SET) {
			ias_info->immed = immed;
			ias_info->immed_was_set = 1;
		}
		result->misc = immed;
		return err;
	}
	if (!strcmp(cmd, "opt")) {
		int err = wlc_taf_param(&local_cmd, &ias_info->options, 0, (uint32)(-1), b);

		result->misc = ias_info->options;
		return err;
	}
	if (!strcmp(cmd, "opt2")) {
		int err = wlc_taf_param(&local_cmd, &ias_info->options2, 0, (uint32)(-1), b);

		result->misc = ias_info->options2;
		return err;
	}
#if TAF_ENABLE_TAB
	if (!strcmp(cmd, "tab_opt")) {
		int err = wlc_taf_param(&local_cmd, &ias_info->tab_options, 0, (uint32)(-1), b);

		result->misc = ias_info->tab_options;
		return err;
	}
	if (!strcmp(cmd, "mu_exp")) {
		int err = wlc_taf_param(&local_cmd, &ias_info->mu_exp, 0, (uint32)(-1), b);

		result->misc = ias_info->mu_exp;
		return err;
	}
#endif
#if TAF_ENABLE_AGGH
	if (!strcmp(cmd, "agg_hold")) {
		uint32 agg_hold = ias_info->agg_hold;
		int err = wlc_taf_param(&local_cmd, &agg_hold, 0, 15, b);

		if (agg_hold && taf_ul_enabled(taf_info)) {
#ifdef TAF_DBG
			bcm_bprintf(b, "agg hold is not yet verified with 'taf ul' enabled and "
				"may not operate properly\n");
#else
			bcm_bprintf(b, "agg hold is not yet supported with 'taf ul' enabled\n");
			agg_hold = 0;
#endif
		}

#if TAF_ENABLE_TAB
		if (TAB_ENABLED(taf_info)) {
			ias_info->agg_hold = 0;
			err = BCME_EPERM;
		} else /* fall through if-else */
#endif
		if (err == TAF_IOVAR_OK_SET) {
			ias_info->agg_hold = agg_hold;
		}
		result->misc = agg_hold;

		return err;
	}
	if (!strcmp(cmd, "agg_hold_threshold")) {
		taf_scheduler_kind sched = TAF_TYPE_IS_IAS(taf_info->default_scheduler) ?
			taf_info->default_scheduler : TAF_ATOS;
		uint32 high = ias_info->unified_state.high[IAS_INDEX(sched)];
		int err = wlc_taf_param(&local_cmd, &ias_info->agg_hold_threshold, 0,
			high >= 800 ? TAF_MICROSEC_TO_UNITS(high - 800) : 0, b);
		result->misc = ias_info->agg_hold_threshold;
		return err;
	}
#endif /* TAF_ENABLE_AGGH */
#ifdef TAF_DBG
	if (!strcmp(cmd, "retrig_offset")) {
		uint32 retrig_offset = ias_info->retrig_offset;

		int err = wlc_taf_param(&local_cmd, &retrig_offset, 0, BCM_UINT16_MAX, b);

		if (err == TAF_IOVAR_OK_SET) {
			ias_info->retrig_offset = retrig_offset;
		}
		result->misc = ias_info->retrig_offset;
		return err;
	}
	if (!strcmp(cmd, "retrig_absolute")) {
		uint32 retrig_abs = ias_info->retrig_absolute;

		int err = wlc_taf_param(&local_cmd, &retrig_abs, 0, BCM_UINT16_MAX, b);

		if (err == TAF_IOVAR_OK_SET) {
			ias_info->retrig_absolute = retrig_abs;
		}
		result->misc = ias_info->retrig_absolute;
		return err;
	}
#endif /* TAF_DBG */
	if (!strcmp(cmd, "retrigger")) {
		int err = wlc_taf_param(&local_cmd, &ias_info->retrigger_timer[TAF_TYPE_DL], 0,
			BCM_UINT32_MAX, b);

		result->misc = ias_info->retrigger_timer[TAF_TYPE_DL];
		return err;
	}
#if TAF_ENABLE_UL
	if (!strcmp(cmd, "retrigger_ul")) {
		int err = wlc_taf_param(&local_cmd, &ias_info->retrigger_timer[TAF_TYPE_UL], 0,
			BCM_UINT32_MAX, b);

		result->misc = ias_info->retrigger_timer[TAF_TYPE_UL];
		return err;
	}
#endif /* TAF_ENABLE_UL */
	return status;
}

int
BCMPAGEABLEFN(taf_ias_iovar)(void *handle, taf_scb_cubby_t * scb_taf, const char* cmd,
	wl_taf_define_t* result, struct bcmstrbuf* b)
{
	taf_method_info_t* method = handle;
	int status = BCME_UNSUPPORTED;
	const char* local_cmd = cmd;

	if (!TAF_TYPE_IS_IAS(method->type)) {
		return BCME_UNSUPPORTED;
	}
	if (!cmd) {
		return BCME_UNSUPPORTED;
	}
	if (scb_taf) {
		WL_TAFM1(method, MACF" "EF_CHAR20"\n", TAF_ETHERC(scb_taf),
			EF_B2C_SAFE_LEN_20(cmd));
	} else {
		WL_TAFM1(method, EF_CHAR20"\n", EF_B2C_SAFE_LEN_20(cmd));
	}

	if (!strcmp(cmd, "coeff") && (method->type != TAF_EBOS)) {
		int err;
		taf_ias_coeff_t * coeff_p = taf_ias_coeff_p(method);
		uint32 coeff = coeff_p->coeff1;
		err = wlc_taf_param(&local_cmd, &coeff, 0, TAF_COEFF_IAS_MAX_CFG, b);
		if (err == TAF_IOVAR_OK_SET) {
			taf_ias_set_coeff(coeff, coeff_p);
		}
		result->misc = coeff_p->coeff1;
		return err;
	}
	if (!strcmp(cmd, "coeff_factor") && (method->type != TAF_EBOS)) {
		int err;
		taf_ias_coeff_t * coeff_p = taf_ias_coeff_p(method);
		uint32 factor = coeff_p->time_shift;
		err = wlc_taf_param(&local_cmd, &factor, 6, 18, b);
		if (err == TAF_IOVAR_OK_SET) {
			coeff_p->time_shift = factor;
			taf_ias_set_coeff(coeff_p->coeff1, coeff_p);
		}
		result->misc = coeff_p->time_shift;
		return err;
	}
	if (!strcmp(cmd, "low")) {
		int err = wlc_taf_param(&local_cmd, &ias_cfg(method).low,
			0, ias_cfg(method).high, b);
		if (err == TAF_IOVAR_OK_SET) {
			taf_ias_time_settings_sync(method);
			ias_cfg(method).sched_params[TAF_GET_CUR_MODE(method->taf_info)].low =
				ias_cfg(method).low;
		}
		if (ias_cfg(method).low < 1000 && TAF_OPT(method, EXIT_EARLY)) {
			bcm_bprintf(b, "warning: exit early option set\n");
		}
		result->misc = ias_cfg(method).low;
		return err;
	}

	if (!strcmp(cmd, "high")) {
		int err = wlc_taf_param(&local_cmd, &ias_cfg(method).high, ias_cfg(method).low,
			TAF_WINDOW_MAX, b);
		if (err == TAF_IOVAR_OK_SET) {
			taf_ias_time_settings_sync(method);
			ias_cfg(method).sched_params[TAF_GET_CUR_MODE(method->taf_info)].high =
				ias_cfg(method).high;
		}
		result->misc = ias_cfg(method).high;
		return err;
	}

#if TAF_ENABLE_MU_TX
	if (!strcmp(cmd, "mu_pair")) {
		int err = BCME_BADARG;

		if (ias_cfg(method).mu_pair == NULL) {
			return err;
		}
		cmd += strlen(cmd) + 1;

		if (*cmd) {
			int idx = bcm_strtoul(cmd, NULL, 0);

			if (idx >= 2 && idx <= TAF_MAX_MU) {
				uint32 score = ias_cfg(method).mu_pair[idx - 1];

				err = wlc_taf_param(&cmd, &score, 0,
					(1 << TAF_COEFF_IAS_MAX_BITS) -1, b);
				if (err == TAF_IOVAR_OK_SET) {
					ias_cfg(method).mu_pair[idx - 1] = score;
				}
				result->misc = ias_cfg(method).mu_pair[idx - 1];
			}
		} else {
			int idx;
			bcm_bprintf(b, "idx: pair(0-4095)\n");

			for (idx = 1; idx < TAF_MAX_MU; idx++) {
				bcm_bprintf(b, " %2u:   %4u\n", idx + 1,
					ias_cfg(method).mu_pair[idx]);
			}
			err = BCME_OK;
		}
		return err;
	}
	if (!strcmp(cmd, "ofdma_limit")) {
		int err = BCME_UNSUPPORTED;
		uint16* rel_limit_p = ias_cfg(method).mu_user_rel_limit[TAF_TECH_DL_HEOFDMA];

		if (rel_limit_p == NULL) {
			return err;
		}
		cmd += strlen(cmd) + 1;

		if (*cmd) {
			int idx = bcm_strtoul(cmd, NULL, 0);

			if (idx >= 1 && idx <= TAF_MAX_MU_MIMO) {
				uint32 score = rel_limit_p[idx - 1];

				err = wlc_taf_param(&cmd, &score, 0, TAF_MICROSEC_MAX, b);
				if (err == TAF_IOVAR_OK_SET) {
					rel_limit_p[idx - 1] = score;
				}
				result->misc = rel_limit_p[idx - 1];
			}
		} else {
			int idx;
			bcm_bprintf(b, "idx: dl-ofdma rel limit us (0-%u)\n", TAF_MICROSEC_MAX);

			for (idx = 0; idx < TAF_MAX_MU_MIMO; idx++) {
				bcm_bprintf(b, " %2u:   %4u\n", idx + 1, rel_limit_p[idx]);
			}
			err = BCME_OK;
		}
		return err;
	}
#if TAF_ENABLE_UL
	if (!strcmp(cmd, "ul_ofdma_limit")) {
		int err = BCME_UNSUPPORTED;
		uint16* rel_limit_p = ias_cfg(method).mu_user_rel_limit[TAF_TECH_UL_HEOFDMA];

		if (rel_limit_p == NULL) {
			return err;
		}
		cmd += strlen(cmd) + 1;

		if (*cmd) {
			int idx = bcm_strtoul(cmd, NULL, 0);

			if (idx >= 1 && idx <= TAF_MAX_MU_MIMO) {
				uint32 score = rel_limit_p[idx - 1];

				err = wlc_taf_param(&cmd, &score, 0, TAF_MICROSEC_MAX, b);
				if (err == TAF_IOVAR_OK_SET) {
					rel_limit_p[idx - 1] = score;
				}
				result->misc = rel_limit_p[idx - 1];
			}
		} else {
			int idx;
			bcm_bprintf(b, "idx: ul-ofdma rel limit us (0-%u)\n", TAF_MICROSEC_MAX);

			for (idx = 0; idx < TAF_MAX_MU_MIMO; idx++) {
				bcm_bprintf(b, " %2u:   %4u\n", idx + 1, rel_limit_p[idx]);
			}
			err = BCME_OK;
		}
		return err;
	}
	if (!strcmp(cmd, "overhead_ul")) {
		int err = wlc_taf_param(&local_cmd, &ias_cfg(method).overhead_ul, 0, UINT32_MAX, b);
		result->misc = ias_cfg(method).overhead_ul;
		return err;
	}
#endif /* TAF_ENABLE_UL */
	if (!strcmp(cmd, "mu_mimo_limit")) {
		int err = BCME_UNSUPPORTED;
		uint16* rel_limit_p = ias_cfg(method).mu_user_rel_limit[TAF_TECH_DL_VHMUMIMO];

		if (rel_limit_p == NULL ||
			rel_limit_p != ias_cfg(method).mu_user_rel_limit[TAF_TECH_DL_HEMUMIMO]) {
			return err;
		}
		cmd += strlen(cmd) + 1;

		if (*cmd) {
			int idx = bcm_strtoul(cmd, NULL, 0);

			if (idx >= 2 && idx <= TAF_MAX_MU_MIMO) {
				uint32 score = rel_limit_p[idx - 1];

				err = wlc_taf_param(&cmd, &score, 0, TAF_MICROSEC_MAX, b);
				if (err == TAF_IOVAR_OK_SET) {
					rel_limit_p[idx - 1] = score;
				}
				result->misc = rel_limit_p[idx - 1];
			}
		} else {
			int idx;
			bcm_bprintf(b, "idx: mimo rel limit us (0-%u)\n", TAF_MICROSEC_MAX);

			for (idx = 1; idx < TAF_MAX_MU_MIMO; idx++) {
				bcm_bprintf(b, " %2u:   %4u\n", idx + 1, rel_limit_p[idx]);
			}
			err = BCME_OK;
		}
		return err;
	}
	if (!strcmp(cmd, "mu_mimo_opt")) {
		int err = wlc_taf_param(&local_cmd, &ias_cfg(method).mu_mimo_opt,
			0, (uint32)(-1), b);

		result->misc = ias_cfg(method).mu_mimo_opt;
		return err;
	}
	if (!strcmp(cmd, "mu_ofdma_opt")) {
		int err = wlc_taf_param(&local_cmd, &ias_cfg(method).mu_ofdma_opt,
			0, (uint32)(-1), b);

		result->misc = ias_cfg(method).mu_ofdma_opt;
		return err;
	}
#endif /* TAF_ENABLE_MU_TX */
	if (!strcmp(cmd, "opt")) {
		int err = wlc_taf_param(&local_cmd, &ias_cfg(method).options, 0, (uint32)(-1), b);

		result->misc = ias_cfg(method).options;
		return err;
	}
	if (!strcmp(cmd, "aggp")) {
		uint32 opt_aggp_limit = ias_cfg(method).opt_aggp_limit;
		int err = wlc_taf_param(&local_cmd, &opt_aggp_limit, 0, 511, b);

		if (err == TAF_IOVAR_OK_SET) {
			ias_cfg(method).opt_aggp_limit = opt_aggp_limit;
		}
		result->misc = ias_cfg(method).opt_aggp_limit;
		return err;
	}
	if (!strcmp(cmd, "agg_wait")) {
		uint32 state = ias_cfg(method).agg_wait;
		int err = wlc_taf_param(&cmd, &state, 0, 255, b);
		if (err == TAF_IOVAR_OK_SET) {
			ias_cfg(method).agg_wait = state;
		}
		result->misc = ias_cfg(method).agg_wait;
		return err;
	}
	if (!strcmp(cmd, "tid_weight")) {
		int err = BCME_BADARG;

		if (ias_cfg(method).score_weights == NULL) {
			return err;
		}
		cmd += strlen(cmd) + 1;

		if (*cmd) {
			int tid = bcm_strtoul(cmd, NULL, 0);

			if (tid >= 0 && tid < NUMPRIO) {
				uint32 weight = ias_cfg(method).score_weights[tid];

				err = wlc_taf_param(&cmd, &weight, 0, BCM_UINT8_MAX, b);
				if (err == TAF_IOVAR_OK_SET) {
					ias_cfg(method).score_weights[tid] = weight;
				}
				result->misc = ias_cfg(method).score_weights[tid];
			}
		} else {
			int tid;
			const char* ac[AC_COUNT] = {"BE", "BK", "VI", "VO"};
			bcm_bprintf(b, "tid: (AC) weight(0-255)\n");

			for (tid = 0; tid < NUMPRIO; tid++) {
				bcm_bprintf(b, "  %d: (%s)    %3u\n", tid, ac[WME_PRIO2AC(tid)],
					ias_cfg(method).score_weights[tid]);
			}
			err = BCME_OK;
		}
		return err;
	}
	if (!strcmp(cmd, "rel_limit")) {
		int err = wlc_taf_param(&local_cmd, &ias_cfg(method).release_limit, 0,
			ias_cfg(method).high, b);
		result->misc = ias_cfg(method).release_limit;
		return err;
	}
#if TAF_ENABLE_SQS_PULL
	if (!strcmp(cmd, "margin")) {
		int err = wlc_taf_param(&local_cmd, &ias_cfg(method).margin, 0, 255, b);
		result->misc = ias_cfg(method).margin;
		return err;
	}
#endif /* TAF_ENABLE_SQS_PULL */

	if (!strcmp(cmd, "reset")) {
		taf_ias_unified_reset(method);
		return BCME_OK;
	}

#if TAF_ENABLE_TAB && defined(TAF_DEBUG_VERBOSE)
	if (!strcmp(cmd, "dump_empty")) {
		uint32 dump_empty = ias_cfg(method).dump_empty |
			ias_cfg(method).dump_empty_assert << 8;
		int err = wlc_taf_param(&local_cmd, &dump_empty, 0, 0xFFFF, b);

		if (err == TAF_IOVAR_OK_SET) {
			ias_cfg(method).dump_empty = (taf_traffic_map_t)(dump_empty & 0xFF);
			ias_cfg(method).dump_empty_assert = (taf_traffic_map_t)(dump_empty >> 8);
		}
		result->misc = ias_cfg(method).dump_empty;
		return err;
	}
#endif

	/* be helpful */
	if (!strcmp(cmd, "ias_opt")) {
		cmd += sizeof("ias_") - 1;
	}
	if (!strcmp(cmd, "opt") ||
#if TAF_ENABLE_AGGH
		!strcmp(cmd, "agg_hold") ||
		!strcmp(cmd, "agg_hold_threshold") ||
#endif
		!strcmp(cmd, "barrier") ||
		!strcmp(cmd, "immed")) {

		bcm_bprintf(b, "deprecated; do 'wl taf %s", taf_get_group_name(method));

		while (*cmd) {
			bcm_bprintf(b, " %s", cmd);
			cmd += strlen(cmd) + 1;
		}
		bcm_bprintf(b, "'\n");
		return BCME_OK;
	}

#if TAF_ENABLE_NSS_ROTN
	if (!strcmp(cmd, "mmu_nss2_thr")) {
		uint32 mu_nss2_thr = ias_cfg(method).mu_nss2_thr;
		int err = wlc_taf_param(&cmd, &mu_nss2_thr, 0, 0xffff, b);

		if (err == TAF_IOVAR_OK_SET) {
			ias_cfg(method).mu_nss2_thr = mu_nss2_thr;
		}
		result->misc = ias_cfg(method).mu_nss2_thr;
		return err;
	}

	if (!strcmp(cmd, "mmu_nss2")) {
		taf_list_t* found;
		struct ether_addr ea;

		cmd += strlen(cmd) + 1;

		bcm_ether_atoe(cmd, &ea);

		found = taf_list_ea_find(taf_get_list_head(method), &ea);

		if (!found) {
			return BCME_UNSUPPORTED;
		}
		scb_taf = found->scb_taf;
		if (scb_taf) {
			/* TID 0 is used for storing this setting */
			taf_ias_sched_data_t *ias_sched =
				(taf_ias_sched_data_t*) (TAF_IAS_TID_STATE(scb_taf, 0));

			if (ias_sched) {
				uint32 nss_flag = ias_sched->nss_flag;
				int err = wlc_taf_param(&cmd, &nss_flag, 0, 1, b);

				if (err == TAF_IOVAR_OK_SET) {
					ias_sched->nss_flag = nss_flag;
				}
				result->misc = ias_sched->nss_flag;
				return err;
			}
			else {
				return BCME_ERROR;
			}
		}
		return BCME_NOTFOUND;
	}
#endif /* TAF_ENABLE_NSS_ROTN */

#if TAF_ENABLE_MLO_V1
	if (!TAB_ENABLED(method->taf_info) && !strcmp(cmd, "mlo_mmu_rate")) {
		uint32 mlo_mu_rate = ias_cfg(method).mlo_mu_rate;
		int err = wlc_taf_param(&cmd, &mlo_mu_rate, TAF_MLO_RSPEC_SU,
			TAF_MLO_RSPEC_LAST, b);

		if (err == TAF_IOVAR_OK_SET) {
			ias_cfg(method).mlo_mu_rate = mlo_mu_rate;
		}
		result->misc = ias_cfg(method).mlo_mu_rate;
		return err;
	}
#endif /* TAF_ENABLE_MLO_V1 */
	return status;
}

#ifdef TAF_PKTQ_LOG /* stub functions */
static uint32 taf_ias_dpstats_dump(void* handle, taf_scb_cubby_t* scb_taf,
	mac_log_counters_t* mac_log, bool clear, uint64 systime, uint32 mask)
{
	return 0;
}
#endif /* TAF_PKTQ_LOG */

uint32 taf_ias_max_units_limit(void)
{
	return TAF_IAS_MAX_UNITS;
}
#endif /* WLTAF_IAS */
