/*
 * wlc_taf_priv_ias.h
 *
 * STRICTLY for use by taf ias scheduler module only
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
 * $Id: wlc_taf_priv_ias.h 879349 2026-09-21 08:19:32Z $
 *
 */
#ifndef _wlc_taf_priv_ias_h_
#define _wlc_taf_priv_ias_h_

#include <wlc_taf_cmn.h>

#if !defined(TAF_IAS_MODULE)
#if !defined(BCMDBG)
#error only for private use by taf ias module
#else
#ifdef __GNUC__
#pragma message "only for private use by taf ias module"
#endif /* __GNUC__ */
#endif /* BCMDBG */
#endif /* TAF_IAS_MODULE */

#include <wl_export.h>
#include <wlc_stf.h>
#include <wlc_bts.h>

#define TAF_COEFF_IAS_DEF             4032
#define TAF_COEFF_IAS_FACTOR          12 /* (1<<12) is 4096, approx 4ms */
#define TAF_COEFF_IAS_MAX_BITS        12
#define TAF_COEFF_IAS_MAX             (1 << TAF_COEFF_IAS_MAX_BITS)
#define TAF_COEFF_IAS_MAX_CFG         (((1 << TAF_COEFF_IAS_MAX_BITS) * 255) / 256)
#define TAF_SCORE_IAS_MAX             (TAF_SCORE_MAX / TAF_COEFF_IAS_MAX) /* max val prior norm */
#define TAF_SCORE_IAS_REL_MAX         10000

#if TAF_SCORE_IAS_REL_MAX > BCM_UINT16_MAX
#error TAF_SCORE_IAS_REL_MAX too big
#endif

#define TAF_STATS_MAX_BITS            (32 - TAF_COEFF_IAS_MAX_BITS - 1)
#define TAF_STATS_MAX_VAL             (1 << TAF_STATS_MAX_BITS)
#define TAF_STATS_SCALE_SHIFT         6
#define TAF_STATS_RATESCALE_SHIFT     8
#define TAF_STATS_QNTM                (1 << TAF_STATS_SCALE_SHIFT)
#define TAF_STATS_VALID(s)            ((s) >= (3 * TAF_STATS_QNTM / 4))

#define TAF_TIME_HIGH_MAX             16000
#define TAF_TIME_LOW_MAX              16000
#define TAF_TIME_HIGH_DEFAULT          5400
#define TAF_TIME_LOW_DEFAULT          (TAF_TIME_HIGH_DEFAULT - 1500)
#define TAF_TIME_ATOS_HIGH_DEFAULT    TAF_TIME_HIGH_DEFAULT
#define TAF_TIME_ATOS_LOW_DEFAULT     TAF_TIME_LOW_DEFAULT
#define TAF_TIME_ATOS2_HIGH_DEFAULT   (TAF_TIME_ATOS_HIGH_DEFAULT + 400)
#define TAF_TIME_ATOS2_LOW_DEFAULT    TAF_TIME_LOW_DEFAULT

/* TAF low latency mode defines */
#define TAF_LOWLAT_ATOS_HIGH_DEFAULT  (TAF_TIME_ATOS_HIGH_DEFAULT / 2)
#define TAF_LOWLAT_ATOS_LOW_DEFAULT   0
#define TAF_LOWLAT_ATOS2_HIGH_DEFAULT (TAF_TIME_ATOS2_HIGH_DEFAULT / 2)
#define TAF_LOWLAT_ATOS2_LOW_DEFAULT  0
#define TAF_TIME_LOWLAT_HIGH_DEFAULT  (TAF_TIME_HIGH_DEFAULT / 2)
#define TAF_TIME_LOWLAT_LOW_DEFAULT   0

#if TAF_ENABLE_TAB
#define TAF_TAB_PS_PUQ_CLEAR          TAF_TIME_HIGH_MAX
#define TAF_TAB_SCALE_SHIFT           14
#define TAF_TAB_SCALE_FACTOR          (1 << TAF_TAB_SCALE_SHIFT)
#endif

#define TAF_IAS_NCOUNT_SMALL          160 /* ncount_flow value above which a flow is considered */

/* to save computational effort, assume fix durations - packet overhead times in us */
#define TAF_NAR_OVERHEAD              330 /* biased a little high for adjusted 'fairness' */
#define TAF_AMPDU_NO_RTS_OVERHEAD     210
#define TAF_AMPDU_RTS_OVERHEAD        260
#define TAF_RX_PKT_OVERHEAD           160 /* used for rx monitor airtime estimation */
#define TAF_RTS_OVERHEAD              (TAF_AMPDU_RTS_OVERHEAD - TAF_AMPDU_NO_RTS_OVERHEAD)
#define TAF_UL_OVERHEAD               0

#define TAF_IAS_RETRIG_TIME_UL     TAF_TIME_LOW_DEFAULT
#define TAF_IAS_RETRIG_POLL        800
#define TAF_IAS_HPP_TUIT           3900 /* allowed HPP traffic in-flight limit */
#define TAF_IAS_L2_RETRIG_POLL     250
#define TAF_IAS_HISTORY            50000

#define TAF_OPT_EXIT_EARLY             0
#define TAF_OPT_TID_RE_SORT            1
#define TAF_OPT_PKT_NAR_OVERHEAD       5
#define TAF_OPT_PKT_AMPDU_OVERHEAD     6
#define TAF_OPT_PKT_UL_OVERHEAD        7
#define TAF_OPT_POST_REL_SORT          8
#define TAF_OPT_ULTID_IGNRE           12
#define TAF_OPT_RELINQUISH            13
#define TAF_OPT_HIGHPRIO              22

#define TAF_OPT(m, f)              ((ias_cfg(m).options & (1 << TAF_OPT_##f)) != 0)

#define TAF_OPT_IAS_IMMED_LOOSE        0
#define TAF_OPT_IAS_TOOMUCH            1
#define TAF_OPT_IAS_TOOMUCH_CUMUL      2
#define TAF_OPT_IAS_TOOMUCH_LOOSE      3
#define TAF_OPT_IAS_SFAIL_LOOSE        4
#define TAF_OPT_IAS_AUTOBW20_SUPER     5
#define TAF_OPT_IAS_AUTOBW40_SUPER     6

#define TAF_OPT_IAS_RETRIGGER          8
#define TAF_OPT_IAS_FREE_RELEASE       9
#define TAF_OPT_IAS_FLUSH_PAIRING     10
#define TAF_OPT_IAS_FLUSH_FREE_REL    11
#define TAF_OPT_IAS_DEFER_UL          12
#define TAF_OPT_IAS_DEFER_SUPER       13
#define TAF_OPT_IAS_RETRO_SCORE       14

#if TAF_ENABLE_UL
#define TAF_OPT_IAS_ULSTATUS_FORCE_MIMO  15
#define TAF_OPT_IAS_ULSTATUS_FORCE_OFDMA 16
#define TAF_OPT_IAS_ULSTATUS_LOWER    17
#define TAF_OPT_IAS_ULGI_ADJ          19
#endif
#define TAF_OPT_IAS_RETRIG_RESCH      18

#define TAF_OPT_IAS_RETRIG_RESCH_HPP  20
#define TAF_OPT_IAS_RETRIG_HPP_CLEAR  21
#if TAF_ENABLE_NSS_ROTN
#define TAF_OPT_IAS_NSS_FLAG          22
#endif

#if TAF_ENABLE_MLO_V1
#define TAF_OPT_IAS_MLO_ENABLE        23
#define TAF_OPT_IAS_MLO_ADJ_BW_SCALE  24
#define TAF_OPT_IAS_MLO_ADJ_TAF_SCORE 25
#endif

#define TAF_OPT_IAS_SOLO_RELEASE      27	/* Force immediate trigger for single flows */
#define TAF_OPT_IAS_IMMED_STAR        28	/* Allow immediate star. 0 forces immed trigger */

#define TAF_OPT_IAS_OUTPUT_FULL       29
#define TAF_OPT_IAS_OUTPUT_FULL_PULL  30
#define TAF_OPT_IAS_DYN_BARRIER       31

#define TAF_IAS_OPT(i, f)             (((i)->options & (1 << TAF_OPT_IAS_##f)) != 0)

#define TAF_OPT2_IAS_INFREQ_IMP        0

#define TAF_IAS_OPT2(i, f)             (((i)->options2 & (1 << TAF_OPT2_IAS_##f)) != 0)

#if TAF_ENABLE_TAB
#define TAF_OPT_TAB_RETRO_SCORE        0
#define TAF_OPT_TAB_MU_BANKING         1
#define TAF_OPT_TAB_MU_TAB_SCALE       2
#define TAF_OPT_TAB_MU_FIX             3
#define TAF_OPT_TAB_MU_FIX2            4
#define TAF_OPT_TAB_MIN_REL            5
#define TAF_OPT_TAB_MURATE_STATUS      6
#define TAF_OPT_TAB_MU_RETRO           7
#define TAF_OPT_TAB_MU_RETRO2          8
#define TAF_OPT_TAB_MU_PAIR            9

#define TAF_TAB_OPT(i, f)             (((i)->tab_options & (1 << TAF_OPT_TAB_##f)) != 0)
#endif

#if TAF_ENABLE_MU_TX
#define TAF_OPT_MIMO_MEAN              0
#define TAF_OPT_MIMO_MIN               1
#define TAF_OPT_MIMO_MEDIAN            2
#define TAF_OPT_MIMO_MAX               3
#define TAF_OPT_MIMO_PAIR              4
#define TAF_OPT_MIMO_SWEEP             5
#define TAF_OPT_MIMO_AGG_HOLD          6
#define TAF_OPT_MIMO_PAIR_MAXMU        8
#define TAF_OPT_MIMO_MAX_STREAMS       9
#define TAF_OPT_MIMO_BRIDGE_PAIR_DL   17
#define TAF_OPT_MIMO_BRIDGE_PAIR_UL   18
#define TAF_OPT_MIMO_MEAN_UL          19
#define TAF_OPT_MIMO_MIN_UL           20
#define TAF_OPT_MIMO_MEDIAN_UL        21
#define TAF_OPT_MIMO_MAX_UL           22
#define TAF_OPT_MIMO_PAIR_UL          23
#define TAF_OPT_MIMO_SWEEP_UL         24
#define TAF_OPT_MIMO_PAIR_MAXMU_UL    25
#define TAF_OPT_MIMO_MAX_STREAMS_UL   26
#define TAF_OPT_MIMO_CAP_TRAFFIC_UL   27
#define TAF_MIMO_OPT(m, f)            ((ias_cfg(m).mu_mimo_opt & (1 << TAF_OPT_MIMO_##f)) != 0)

#define TAF_OPT_OFDMA_PAIR             4
#define TAF_OPT_OFDMA_SWEEP            5
#define TAF_OPT_OFDMA_AGG_HOLD         6
#define TAF_OPT_OFDMA_INT_EXTEND       7
#define TAF_OPT_OFDMA_TOO_SMALL        8
#define TAF_OPT_OFDMA_TOO_LARGE        9
#define TAF_OPT_OFDMA_MAXN_REL_DL     10
#define TAF_OPT_OFDMA_MAXN_REL_UL     11
#define TAF_OPT_OFDMA_ULTID_IGNRE     12
#define TAF_OPT_OFDMA_FORCE_PAIR      13
#define TAF_OPT_OFDMA_TOO_SMALLUL     14
#define TAF_OPT_OFDMA_TOO_LARGEUL     15
#define TAF_OPT_OFDMA_SPLIT_UL        16
#define TAF_OPT_OFDMA_BRIDGE_PAIR_DL  17
#define TAF_OPT_OFDMA_BRIDGE_PAIR_UL  18
#define TAF_OPT_OFDMA_MAX_BUMP_UL     19
#define TAF_OPT_OFDMA_UL_TRIGG_ST     20
#define TAF_OPT_OFDMA_UL_ODD          21
#define TAF_OPT_OFDMA_UL_OBOOST       22
#define TAF_OPT_OFDMA_AGG_POLICY      23
#define TAF_OPT_OFDMA_DL_ODD          24

#define TAF_OFDMA_OPT(m, f)           ((ias_cfg(m).mu_ofdma_opt & (1 << TAF_OPT_OFDMA_##f)) != 0)
#endif /* TAF_ENABLE_MU_TX */

#define NUM_IAS_SCHEDULERS            (LAST_IAS_SCHEDULER - FIRST_IAS_SCHEDULER + 1)
#define IAS_INDEX(type)               ((type) - FIRST_IAS_SCHEDULER)
#define IAS_INDEXM(M)                 IAS_INDEX((M)->type)

#define TAF_STATE_HIGHER_PEND         0

#define TAF_IAS_DUMP_STRING_LEN      16

#define TAF_IAS_RXMON_IDLE_LIMIT      30000
#define TAF_IAS_RXMON_HOLD_SMALL     400000
#define TAF_IAS_RXMON_HOLD_LARGE    2500000

#if TAF_ENABLE_UL
#define TAF_PKT_SIZE_INIT_UL(rxs)       MAX(TAF_PKT_SIZE_DEFAULT_UL, (rxs)->pkt_size_max)

#define TAF_PKT_TAG_INDEX(_p, _type) \
	(TAF_TYPE_IS_DL(type) ? TAF_GET_TAG_IDX(WLPKTTAG(_p)) : WLULPKTTAG(_p)->index)
#define TAF_PKT_TAG_UNITS(_p, _type) \
	(TAF_TYPE_IS_DL(_type) ? TAF_GET_TAG_UNITS(WLPKTTAG(_p)) : WLULPKTTAG(_p)->units)
#else
#define TAF_PKT_TAG_INDEX(_p, _type)    WLPKTTAG(_p)->taf.ias.index
#define TAF_PKT_TAG_UNITS(_p, _type)    WLPKTTAG(_p)->pktinfo.taf.ias.units
#define TAF_PKT_SIZE_INIT_UL(rs)        TAF_PKT_SIZE_DEFAULT_UL
#endif /* TAF_ENABLE_UL */

#define TAF_PKT_TAG_IMPORTANT(_p, _type)        (TAF_TYPE_IS_DL(_type) ? \
						TAF_GET_TAG_IMPORTANT(WLPKTTAG(_p)) : FALSE)

#define TAF_PKT_TAG_HPPONLY(_p, _type)          (TAF_TYPE_IS_DL(_type) ? \
						TAF_GET_TAG_HPPONLY(WLPKTTAG(_p)) : FALSE)

#if TAF_ENABLE_TAB
/* packet over-release margin */
#define TAF_TAB_REL_EXPAND                42
#define TAF_TAB_VAL_EXPAND(_val)          ((((_val) * TAF_TAB_REL_EXPAND) / 256) + (_val))
#else
#define TAF_TAB_VAL_EXPAND(_val)          (_val)
#endif

typedef enum {
	TAF_TRIGGER_NONE,
	TAF_TRIGGER_IMMEDIATE,
	TAF_TRIGGER_IMMEDIATE_STAR,
	TAF_TRIGGER_IMMEDIATE_SUPER_RESCHED,
	TAF_TRIGGER_STAR_THRESHOLD,
	TAF_TRIGGER_TIMER,
	TAF_TRIGGER_DEFER,
	TAF_TRIGGER_HPPONLY,
	TAF_NUM_TRIGGERS
} taf_trigger_cause_t;

typedef struct {
	uint16  release_pcount;
	uint16  release_ncount;
	uint32  release_bytes;
	uint32  release_units;
} taf_ias_tx_upd_stats_t;

typedef struct {
	struct {
		uint32 released_units;
#if TAF_ENABLE_TAB
		uint32 released_tab_units;
#endif
#if TAF_ENABLE_HIGHPRIO
		struct {
			uint32 released_units;
		} hpp;
#endif
	} real[TAF_NUM_LIST_TYPES];
#if TAF_ENABLE_DELEGATE
	struct {
		uint32 released_units[TAF_NUM_TRAFFIC_LEVELS];
		uint32 released_tab_units;
#if TAF_ENABLE_HIGHPRIO
		struct {
			uint32 released_tab_units;
		} hpp;
#endif /* TAF_ENABLE_HIGHPRIO */
	} remote;
#endif /* TAF_ENABLE_DELEGATE */
	struct {
		uint32 released_units[TAF_NUM_TRAFFIC_LEVELS];
#if TAF_ENABLE_TAB
		uint32 released_tab_units;
		uint32 pending_tab_units;
#endif
	} total;
	struct {
		uint32 window_dur_units;
		uint32 mu_window_dur_units;
		uint32 rounding_units;
	} extend;

	struct {
		taf_ias_tx_upd_stats_t stats;

#if TAF_ENABLE_TAB
		uint32  release_tab_units;
#endif
#if TAF_ENABLE_SQS_PULL
		uint32  virtual_units;
#endif
#if TAF_ENABLE_HIGHPRIO
		struct {
			uint16  release_pcount;
			uint16  release_ncount;
			uint32  release_bytes;
			uint32  release_units;
		} hpp;
#endif
	} data[TAF_NUM_TRAFFIC_LEVELS];
	uint32 total_units_in_transit[TAF_NUM_LIST_TYPES];
	uint32 cumul_units[TAF_MAX_NUM_WINDOWS][TAF_NUM_LIST_TYPES];
	uint32 total_sched_units[TAF_MAX_NUM_WINDOWS][TAF_NUM_LIST_TYPES];
#if TAF_ENABLE_TAB
	uint8  released_tabs[TAF_MAX_NUM_WINDOWS][TAF_NUM_TAB_TYPES];
	uint8  completed_tabs[TAF_MAX_NUM_WINDOWS][TAF_NUM_TAB_TYPES];
#endif
#if TAF_ENABLE_DELEGATE
	uint32 remote_units_in_transit[TAF_NUM_LIST_TYPES];
#if TAF_ENABLE_HIGHPRIO
	uint32 remote_hpp_units_in_transit[TAF_NUM_LIST_TYPES];
#endif /* TAF_ENABLE_HIGHPRIO */
#endif /* TAF_ENABLE_DELEGATE */
	uint32 resched_units[2];
#if TAF_ENABLE_TAB
	uint32 tab_req;
#endif
#if TAF_ENABLE_HIGHPRIO
	struct {
		uint32 total_units_in_transit[TAF_NUM_LIST_TYPES];
		uint32 total_sched_units[TAF_MAX_NUM_WINDOWS][TAF_NUM_LIST_TYPES];
		uint32 cumul_units[TAF_MAX_NUM_WINDOWS][TAF_NUM_LIST_TYPES];
	} hpp;
#endif
	uint16 high[NUM_IAS_SCHEDULERS];
	uint16 low[NUM_IAS_SCHEDULERS];
	uint16 release_type_present;
	uint16 bw_type_present;
	uint16 pairing_id;
	uint16 last_paired[TAF_NUM_LIST_TYPES];
	uint8  resched_index[2];
	int8   prev_resched_index;
	uint8  cycle_now;
	uint8  cycle_next;
	uint8  cycle_ready;
	uint8  was_reset;
	uint8  barrier_req;
	int8   bw;
#if TAF_ENABLE_DELEGATE
	bool   remote_blocked;
#endif
	bool   resch_retriggered;
	bool   star_packet_received;
	bool   waiting_schedule;
	bool   free_release;
	bool   solo_release;		/* releasing packets for single flow (prefer immed trig) */
	bool   under_scheduled;
#if TAF_ENABLE_SQS_PULL
	bool   vpull_is_blocked;
#endif
#if TAF_ENABLE_MLO_V1
	uint8  mlo_window_bmp;
	/* following struct is to hold scheduling information used by mlo sch func */
	/* this helps keep local function stack smaller */
	struct {
		uint32            allocated_units_per_link[WLC_MAX_MLO_LINKS];
		taf_scb_cubby_t*  items[WLC_MAX_MLO_LINKS][TAF_MAX_MU_MIMO];
		uint32            sched_traffic_units[WLC_MAX_MLO_LINKS][TAF_MAX_MU_MIMO];
		mlo_link_id_t     reference_link;
		uint16            reference_bw;
	} mlo;
#endif /* TAF_ENABLE_MLO_V1 */
#if TAF_ENABLE_HIGHPRIO
	bool   hpp_only;
	taf_traffic_map_t hpp_available;
#endif
#if TAF_ENABLE_NAR
	taf_traffic_map_t nar_traffic_map;	/* Any NAR traffic ? If so, disable solo_release */
#endif /* TAF_ENABLE_NAR */
	taf_traffic_map_t intermediate_sort;
	taf_trigger_cause_t trigger;
#if TAF_ENABLE_TAB
	taf_trigger_cause_t cur_trigger;
#endif
	uint32 est_release_units[TAF_NUM_TRAFFIC_LEVELS][TAF_NUM_LIST_TYPES];
	uint32 super_sched_last;
#if TAF_ENABLE_MU_TX
	taf_station_count_t  active_mu_count[TAF_NUM_MU_TECH_TYPES][TAF_MAXPRIO];
#endif
	struct {
#if TAF_ENABLE_MU_BOOST
		taf_station_count_t  last_active_mimo_count[TAF_NUM_DLMU_MIMO_TECHS];
		taf_station_count_t  active_mimo_count[TAF_NUM_DLMU_MIMO_TECHS];
		taf_station_count_t  max_mimo_count[TAF_NUM_DLMU_MIMO_TECHS];
#endif
	} dl;
#if defined(TAF_DBG) && defined(WLSPP)
	struct {
		uint32 relinquished;	/* relinquished packets this scheduler cycle */
		uint32 unrelinquished;	/* unrelinquished packets this scheduler cycle */
	} debug;
#endif /* TAF_DBG && WLSPP */
} taf_ias_uni_state_t;

#if TAF_ENABLE_TAB
#define UNI_DATA(_uni, _field)     ((_uni)->data[TAF_TRAFFIC_LEVEL1].stats._field + \
						(_uni)->data[TAF_TRAFFIC_LEVEL2].stats._field)
#else
#define UNI_DATA(_uni, _field)     ((_uni)->data[TAF_TRAFFIC_LEVEL1].stats._field)
#endif

#if TAF_ENABLE_UL
#if TAF_ENABLE_HIGHPRIO
#define TAF_IAS_PRIO_REAL(uni, type)	(((type) == TAF_TYPE_ALL) ? \
					((uni)->real[TAF_TYPE_DL].hpp.released_units + \
					(uni)->real[TAF_TYPE_UL].hpp.released_units) : \
					(uni)->real[type].hpp.released_units)

#define TAF_IAS_PRIO_TUIT(uni, type)	(((type) == TAF_TYPE_ALL) ? \
					((uni)->hpp.total_units_in_transit[TAF_TYPE_DL] + \
					(uni)->hpp.total_units_in_transit[TAF_TYPE_UL]) : \
					(uni)->hpp.total_units_in_transit[type])

#define TAF_IAS_PRIO_TOTAL_SCHED(uni, idx, type)    \
					(((type) == TAF_TYPE_ALL) ? \
					((uni)->hpp.total_sched_units[idx][TAF_TYPE_DL] + \
					(uni)->hpp.total_sched_units[idx][TAF_TYPE_UL]) : \
					(uni)->hpp.total_sched_units[idx][type])

#define TAF_IAS_PRIO_CUMUL(uni, idx, type)    \
					(((type) == TAF_TYPE_ALL) ? \
					((uni)->hpp.cumul_units[idx][TAF_TYPE_DL] + \
					(uni)->hpp.cumul_units[idx][TAF_TYPE_UL]) : \
					(uni)->hpp.cumul_units[idx][type])
#else /* TAF_ENABLE_HIGHPRIO */
#define TAF_IAS_PRIO_REAL(uni, type)    0
#define TAF_IAS_PRIO_TUIT(uni, type)    0
#define TAF_IAS_PRIO_CUMUL(uni, idx, type)   0
#define TAF_IAS_PRIO_TOTAL_SCHED(uni, idx, type)   0
#endif /* TAF_ENABLE_HIGHPRIO */

#define TAF_IAS_TUIT(uni, type)		(((type) == TAF_TYPE_ALL) ? \
					((uni)->total_units_in_transit[TAF_TYPE_DL] + \
					(uni)->total_units_in_transit[TAF_TYPE_UL]) : \
					(uni)->total_units_in_transit[type])

#define TAF_IAS_REAL(uni, type)		(((type) == TAF_TYPE_ALL) ? \
					((uni)->real[TAF_TYPE_DL].released_units + \
					(uni)->real[TAF_TYPE_UL].released_units) : \
					(uni)->real[type].released_units)

#if TAF_ENABLE_TAB
#define TAF_IAS_TAB_REAL(uni, type)	(((type) == TAF_TYPE_ALL) ? \
					((uni)->real[TAF_TYPE_DL].released_tab_units + \
					(uni)->real[TAF_TYPE_UL].released_tab_units) : \
					(uni)->real[type].released_tab_units)
#endif

#define TAF_IAS_CUMUL(uni, idx, type)    \
					(((type) == TAF_TYPE_ALL) ? \
					((uni)->cumul_units[idx][TAF_TYPE_DL] + \
					(uni)->cumul_units[idx][TAF_TYPE_UL]) : \
					(uni)->cumul_units[idx][type])

#define TAF_IAS_TOTAL_SCHED(uni, idx, type)    \
					(((type) == TAF_TYPE_ALL) ? \
					((uni)->total_sched_units[idx][TAF_TYPE_DL] + \
					(uni)->total_sched_units[idx][TAF_TYPE_UL]) : \
					(uni)->total_sched_units[idx][type])

#define TAF_IAS_EST_UNITS(uni, type, lvl)   \
					(((type) == TAF_TYPE_ALL) ? \
					((uni)->est_release_units[lvl][TAF_TYPE_DL] + \
					(uni)->est_release_units[lvl][TAF_TYPE_UL]) : \
					(uni)->est_release_units[lvl][type])
#else /* TAF_ENABLE_UL */

#if TAF_ENABLE_HIGHPRIO
#define TAF_IAS_PRIO_REAL(uni, type)	((uni)->real[TAF_TYPE_DL].hpp.released_units)

#define TAF_IAS_PRIO_TUIT(uni, type)	((uni)->hpp.total_units_in_transit[TAF_TYPE_DL])

#define TAF_IAS_PRIO_TOTAL_SCHED(uni, idx, type)    \
					((uni)->hpp.total_sched_units[idx][TAF_TYPE_DL])

#define TAF_IAS_PRIO_CUMUL(uni, idx, type) \
					((uni)->hpp.cumul_units[idx][TAF_TYPE_DL])
#else /* TAF_ENABLE_HIGHPRIO */
#define TAF_IAS_PRIO_REAL(uni, type)    0
#define TAF_IAS_PRIO_TUIT(uni, type)    0
#define TAF_IAS_PRIO_CUMUL(uni, idx, type)   0
#define TAF_IAS_PRIO_TOTAL_SCHED(uni, idx, type)   0
#endif /* TAF_ENABLE_HIGHPRIO */

#define TAF_IAS_TUIT(uni, type)		(uni)->total_units_in_transit[TAF_TYPE_DL]
#define TAF_IAS_REAL(uni, type)		(uni)->real[TAF_TYPE_DL].released_units
#if TAF_ENABLE_TAB
#define TAF_IAS_TAB_REAL(uni, type)	(uni)->real[TAF_TYPE_DL].released_tab_units
#endif
#define TAF_IAS_CUMUL(uni, idx, type)	(uni)->cumul_units[idx][TAF_TYPE_DL]
#define TAF_IAS_TOTAL_SCHED(uni, idx, type)	\
					(uni)->total_sched_units[idx][TAF_TYPE_DL]

#define TAF_IAS_EST_UNITS(uni, type, lvl)    (uni)->est_release_units[lvl][TAF_TYPE_DL]
#endif /* TAF_ENABLE_UL */

#ifndef TAF_IAS_TAB_REAL
#define TAF_IAS_TAB_REAL(uni, type)	TAF_IAS_REAL(uni, type)
#endif

#if TAF_ENABLE_HIGHPRIO
#define TAF_HPPONLY(_ustate)       (_ustate)->hpp_only
#define TAF_IAS_IMPORTANT(_ias)    (_ias)->important
#define TAF_IAS_TXTHRTLE(_ias)     (_ias)->txthrottle
#define TAF_IAS_INFREQUENT(_ias)   (_ias)->infrequent
#else
#define TAF_HPPONLY(_ustate)       FALSE
#define TAF_IAS_IMPORTANT(_ias)    FALSE
#define TAF_IAS_TXTHRTLE(_ias)     FALSE
#define TAF_IAS_INFREQUENT(_ias)   FALSE
#endif /* TAF_ENABLE_HIGHPRIO */

#define TAF_IAS_NSS_FLAG(_ias)    (_ias)->nss_flag

#define TAF_IAS_RESCHED_UNITS(ts)  ((ts)->resched_units[(ts)->cycle_next])
#define TAF_IAS_RESCHED_IDX(ts)    ((ts)->resched_index[(ts)->cycle_next])
#define TAF_IAS_EXTEND(ts)         ((ts)->extend.window_dur_units + \
				   (ts)->extend.mu_window_dur_units + (ts)->extend.rounding_units)

typedef struct {
	uint16 index[TAF_NUM_LIST_TYPES];
#if TAF_ENABLE_TAB
	uint16 index_tab[TAF_NUM_TAB_TYPES];
#endif
	/* the following is used for tracking average packet size */
	struct {
		uint16  pkt_size_mean[TAF_NUM_STAT_TYPES];
		uint32  calc_timestamp[TAF_NUM_STAT_TYPES];
		uint32  sched_count[TAF_NUM_INSTANCE_ID][TAF_NUM_LIST_TYPES];
#if TAF_ENABLE_TAB
		uint32  sched_tab_count[TAF_NUM_TAB_TYPES];
		uint32  sched_l2_tab_count[TAF_NUM_TAB_TYPES];
#if TAF_ENABLE_MU_TX
		uint32  mufirst[TAF_NUM_TAB_TYPES];
#endif
#endif /* TAF_ENABLE_TAB */
#if TAF_ENABLE_MU_TX
		uint32  scaled_mu_count[TAF_NUM_LIST_TYPES];
#endif
		struct {
			struct {
				uint32  total_ncount;
				uint32  total_pcount;
				uint32  total_bytes;
			} nexus[TAF_NUM_INSTANCE_ID];
			uint32  total_units;
		} release;

#if TAF_ENABLE_TAB
		struct {
			uint32  total_units;
			uint32  consumed_units;
			uint32  reason_empty;
			uint32  reason_consume;
			uint32  reason_noconsume;
			/* uint32  reason_emlsr; */
			uint32  reason_other;

			uint32  usercount;
			uint32  status_count;
#if TAF_ENABLE_HIGHPRIO
			uint32  hpp_count;
#endif /* TAF_ENABLE_HIGHPRIO */
		} tab;
#endif /* TAF_ENABLE_TAB */
#if TAF_ENABLE_UL
		struct {
			uint32  total_units;
			uint32  total_bytes;
			int32   adj_bytes;
			uint32  calc_timestamp;
#ifdef TAF_DBG
			uint32  update_count;
#endif
		} ul;
#endif /* TAF_ENABLE_UL */
		struct {
			uint32  scaled_pcount;	/* agg pdus - # of mpdus in an ampdu */
			uint32  scaled_acount;	/* ampdu counts scaled by TAF_STATS_QNTM */
		} tx;
#if TAF_ENABLE_HIGHPRIO
		struct {
			uint32  start;
			uint32  max;
			uint32  total;
			uint32  count;
		} hpp;
#endif
	} data;
#if TAF_ENABLE_HIGHPRIO
	struct {
		uint32 txthrtl_cnt;	/* HPP and TXthrottle cnt */
		uint32 only_cnt;	/* HPP only cnt */
	} hpp;
#endif /* TAF_ENABLE_HIGHPRIO */
} taf_ias_sched_rel_stats_t;

#define TAF_IAS_PKT_SIZE(_isched, _type)    \
				((_isched)->rel_stats.data.pkt_size_mean[TAF_TYPE_TO_STAT(_type)])

#include <packed_section_start.h>

#define TAF_IAS_MAX_PAIRING_BITS   5
#define TAF_IAS_MAX_PAIRING        ((1 << TAF_IAS_MAX_PAIRING_BITS) - 1)

#define TAF_IAS_MAX_UNITS_BITS     18
#define TAF_IAS_MAX_UNITS          ((1 << TAF_IAS_MAX_UNITS_BITS) - 1)

#define TAF_IAS_MAX_MU_BITS        4
#define TAF_IAS_MAX_MU             TAF_BASE1_GET((1 << TAF_IAS_MAX_MU_BITS) - 1)

#if TAF_MAX_MU > TAF_IAS_MAX_MU
#error TAF_IAS_MAX_MU
#endif

#if !defined(DONGLEBUILD) && (defined(WL_SPC) || defined(BCM_WKB))
#define TAF_IAS_AGGX_PKT_SIZE_LIMIT 6500
#else
#define TAF_IAS_AGGX_PKT_SIZE_LIMIT 1000
#endif

#define TAF_IAS_SCORE_ADJ_BITS     5
#define TAF_IAS_SCORE_ADJ_NORM     (1 << TAF_IAS_SCORE_ADJ_BITS)
#define TAF_IAS_SCORE_ADJ_MAX      (TAF_IAS_SCORE_ADJ_NORM - 1)

#if (TAF_ENABLE_TAB && (TAF_IAS_MAX_PAIRING_BITS + TAF_INDEX_BITS > \
	D11TAB_GROUP_ID_BITS))
#error check me
#endif

typedef struct {
#if TAF_ENABLE_MU_TX
	uint32  mu_units:TAF_IAS_MAX_UNITS_BITS;
#endif
	uint32  units:TAF_IAS_MAX_UNITS_BITS;
	uint32  pairing_id:TAF_IAS_MAX_PAIRING_BITS;
	uint32  score_adj:TAF_IAS_SCORE_ADJ_BITS;
	uint32  curtailed:1;
	uint32  restricted:1;
	uint32  done:1;
	uint32  completed:1;
} taf_ias_rel_config_t;

#if TAF_ENABLE_TAB
typedef struct {
	uint32  units:TAF_IAS_MAX_UNITS_BITS;
	uint32  index:TAF_INDEX_BITS;
	uint32  level2:1;
#if TAF_ENABLE_MU_TX
	uint32  paired:1;
	uint32  mufirst:1;
#endif
	uint32  important:1;
	uint32  hpp_only:1;
	uint32  puq_ps_clear:1;
	uint32  dontq:1;
	uint32  cancel:1;
	uint32  remote:1;
	uint32  notused:2;
} taf_ias_rel_config_tab_t;

/* size check - keeping to 4 bytes is a goal */
TAF_COMPILE_ASSERT(taf_ias_rel_config_tab_t, sizeof(taf_ias_rel_config_tab_t) <= sizeof(uint32));
#endif /* TAF_ENABLE_TAB */

/* size check - keeping to 8 bytes is a goal */
TAF_COMPILE_ASSERT(taf_ias_rel_config_t, sizeof(taf_ias_rel_config_t) <= 2 * sizeof(uint32));

#define TAF_IAS_MAX_AGGN_BITS      10
#define TAF_IAS_MAX_AGGN           TAF_GET_AGG(((1 << TAF_IAS_MAX_AGGN_BITS) - 1))

#if TAF_ENABLE_HIGHPRIO

#define TAF_GET_TXTHROTTLE_TID(scb_taf, tid)	((TAF_IAS_TID_STATE(scb_taf, tid)) ? \
						(TAF_IAS_TID_STATE(scb_taf, tid))->txthrottle : 0)
#endif /* TAF_ENABLE_HIGHPRIO */

#define TAF_IAS_MAX_AGGSF_BITS     4
#define TAF_IAS_MAX_AGGSF          TAF_GET_AGG(((1 << TAF_IAS_MAX_AGGSF_BITS) - 1))

#define TAF_IAS_ULTXDUR_BITS       16

#define TAF_FLAG_BITS              1

#if TAF_ENABLE_DELEGATE
#include <wlc_taf_delegate.h>
typedef struct {
	taf_delegate_traffic_info_t traffic_info;
	uint8 tid;
} taf_ias_get_delegate_traffic_t;
#endif /* TAF_ENABLE_DELEGATE */

#if TAF_ENABLE_TAB
#define TAF_TAB_INFLIGHT_BITS      2
#define TAF_MAX_TAB_INFLIGHT       ((1 << TAF_TAB_INFLIGHT_BITS) - 1)

#define TAF_PKTS_INFLIGHT_BITS     8
#define TAF_MAX_PKTS_INFLIGHT      ((1 << TAF_PKTS_INFLIGHT_BITS) - 1)

#define TAF_MU_STAT_SHIFT          4
#define TAF_MU_STAT_ROUNDUP(m)     (((m) + ((1 << TAF_MU_STAT_SHIFT) - 1)) >> TAF_MU_STAT_SHIFT)
#define TAF_MU_STAT_BITS           (4 + TAF_MU_STAT_SHIFT)
#define TAF_MU_STAT_MAX            ((1 << (TAF_MU_STAT_BITS - TAF_MU_STAT_SHIFT)) - 1)
#endif

typedef struct BWL_PRE_PACKED_STRUCT taf_ias_sched_data {
	taf_sched_handle_t handle[TAF_NUM_SCHED_SOURCES];
	taf_ias_sched_rel_stats_t rel_stats;
	taf_ias_rel_config_t  release_config[TAF_NUM_LIST_TYPES];
	uint8              aggsf[TAF_NUM_SITES];
	uint16             agg_wait_short_timestamp;
#if TAF_ENABLE_TAB
#if TAF_ENABLE_MU_TX
	uint16             next_mu_flow;
	uint16             prev_mu_flow;
#endif
	uint16             last_tab_status_fid;
	uint16             puq_clear_short_timestamp;
	uint16             lock_out_short_timestamp;
	uint16             output_depth;
	uint16             last_inflight;
	taf_ias_rel_config_tab_t tab_config[TAF_NUM_TAB_TYPES];
#if TAF_ENABLE_MU_TX
	uint32             mu_stat:TAF_MU_STAT_BITS;				/* 8 bits / t 8 */
#endif
	uint32             min_l2:TAF_PKTS_INFLIGHT_BITS;			/* 8 bits / t 16 */
	uint32             aggmpdu:TAF_IAS_MAX_AGGN_BITS;			/* 10 bits */
	uint32             puq_clearing:TAF_FLAG_BITS;				/* 1 bits / t 25 */
#endif /* TAF_ENABLE_TAB */
	uint32             source_used:TAF_NUM_SCHED_SOURCES;			/* 7 bits / t 32 */
	uint32             mu_cnt:TAF_IAS_MAX_MU_BITS;				/* 4 bits / t 4 */
	uint32             last_mu:TAF_IAS_MAX_MU_BITS;				/* 4 bits / t 8 */
#if TAF_ENABLE_NSS_ROTN
	uint32             nss_flag:TAF_FLAG_BITS;                              /* 1 bits / t 9 */
#endif
#if TAF_ENABLE_RX_MON
	uint32             rx_aggn:TAF_IAS_MAX_AGGN_BITS;			/* 10 bits */
	uint32             rx_max_aggn:TAF_IAS_MAX_AGGN_BITS;			/* 10 bits */
#endif
#if TAF_ENABLE_HIGHPRIO
	uint32             txthrottle:TAF_FLAG_BITS;				/* 1 bits / t 10 */
	uint32             important:TAF_FLAG_BITS;				/* 1 bits / t 11 */
	uint32             infrequent:TAF_FLAG_BITS;				/* 1 bits / t 12 */
#endif
#if TAF_ENABLE_UL
	uint32             source_updated:TAF_NUM_SCHED_SOURCES;		/* 7 bits / t 19 */
	uint32             ul_mu_cnt:TAF_IAS_MAX_MU_BITS;			/* 4 bits / t 23 */
	uint32             ul_last_mu:TAF_IAS_MAX_MU_BITS;			/* 4 bits / t 27 */
	uint32             ul_txdur:TAF_IAS_ULTXDUR_BITS;			/* 16 bits / t 16 */
#endif /* TAF_ENABLE_UL */
} BWL_POST_PACKED_STRUCT taf_ias_sched_data_t;
#include <packed_section_end.h>

#define TAF_IAS_STATIC_CONTEXT     TAF_STATIC_CONTEXT

#if TAF_ENABLE_TAB
#define TAF_IAS_SCHED_MINL2(_cub, _td)		do { \
							if (TAF_FLOW_LOCAL(_cub)) { \
								taf_ias_min_level2((_cub), (_td)); \
							} \
						} while (0)
#else
#define TAF_IAS_SCHED_MINL2(_cub, _tid)     do {} while (0)
#endif /* TAF_ENABLE_TAB */

/* size check */
#if TAF_IAS_STATIC_CONTEXT
TAF_COMPILE_ASSERT(taf_ias_sched_data_t, sizeof(taf_ias_sched_data_t) <= TAF_STATIC_CONTEXT_SIZE);
#endif /* TAF_IAS_STATIC_CONTEXT */

typedef struct taf_ias_coeff {
	uint8              time_shift;
	uint16             coeff1;
	uint16             coeff10;
	uint16             coeff100;
	uint32             normalise;
} taf_ias_coeff_t;

typedef enum {
	TAF_IAS_CYCLE_RESET,
	TAF_IAS_CYCLE_START,
	TAF_IAS_CYCLE_COMPLETE
} taf_ias_state_t;

/* taf_ias_info is GLOBAL shared across all different EBOS/PRR/ATOS/ATOS2 */
typedef struct taf_ias_group_info {
	wlc_taf_info_t*    taf_info;
	taf_ias_uni_state_t unified_state;
	/* ias_ready_to_schedule is here so all EBOS/ATOS etc schedulers can peek status */
	taf_ready_to_schedule_t  ias_ready_to_schedule[NUM_IAS_SCHEDULERS];
	taf_ias_state_t    ias_state;
	taf_ias_coeff_t    coeff;
	volatile bool *    bounce_protect_p;
#if TAF_ENABLE_AGGH
	bcm_timer_t *      agg_hold_timer;
	uint32             agg_hold_start_time;
	uint32             agg_hold_threshold;
	uint8              agg_hold;
	bool               agg_hold_exit_pending;
	bool               agg_hold_expired;
	bool               agg_hold_prevent;
#endif /* TAF_ENABLE_AGGH */
	bool               throttle;
	bool               under_subscribed;
	bool               over_subscribed;
	bool               retrig_barrier_wait;
	bool               retrig_resch;
	bool               retrig_resch_wait_widx;
	uint8              prev_tag_star_index; /* used to separate scheduler periods */
	uint8              tag_star_index;     /* used to separate scheduler periods */
	bool               protected_mode; /* used as a flag so that wlc_send_q should be refused */
	taf_traffic_map_t  sched_active;
#ifdef TAF_DBG
	uint16             retrig_offset;
	uint16             retrig_absolute;
#endif
	uint32             last_retrig_resch_endtime;
	uint32             last_under_scheduled;
	uint32             retrigger_timer[TAF_NUM_LIST_TYPES];
	uint16             min_mpdu_dur[TAF_NUM_LIST_TYPES];
	struct {
		bool       set[TAF_NUM_LIST_TYPES];
		bool       deferred[TAF_NUM_LIST_TYPES];
	} resync;
	uint16             freq_limit;
	uint32             barrier;             /* barrier setting in use */
	uint32             sta_barrier;         /* static barrier config */
#if TAF_ENABLE_MU_TX
	uint32             dyn_barrier;         /* dynamic barrier config */
#endif /* TAF_ENABLE_MU_TX */
	uint32             immed_was_set:1,	// The 'immed' value was set using an iovar.
	/* */		   immed:31;		// Immediate threshold value.
	uint32             options;
	uint32             options2;
#if TAF_ENABLE_TAB
	uint32             tab_options;
	uint32             mu_exp;
#endif
	uint32             now_time;
	uint32             cpu_time;
	uint32             cpu_elapsed_time;
	uint32             resync_start[TAF_NUM_LIST_TYPES];
#ifdef TAF_DBG
	uint32             data_block_start;
	uint32             data_block_prev_in_transit;
#endif
	uint32             ncount_flow_last;
	uint32             ncount_flow;
	uint32             ncount_flow_max_last;	/* max ncount flow value in last cycle */
	uint32             ncount_flow_max;		/* max ncount flow value in curr cycle */
	uint32             ncount_flow_active_last;	/* number of active flows in last cycle */
	uint32             ncount_flow_active;		/* number of active flows in curr cycle */
	uint32             ncount_ias_flow_active_last;	/* ebos & atos2 flows in last cycle */
	uint32             ncount_ias_flow_active;	/* ebos & atos2 flows in curr cycle */
	uint16             ncount_station_active;	/* number of active station in curr cycle */
	uint16             ncount_station_active_last;	/* number of active station in last cycle */
	uint32             sched_start;
	struct {
		uint32 uflow_low;
		uint32 uflow_high;
		uint32 target_high;
		uint32 target_low;
		uint32 immed_trig;
		uint32 immed_star;
		uint32 prev_release_time;
		uint32 time_delta;
		uint32 super_sched;
		uint32 super_sched_collapse;
		uint32 sched_count;
		uint32 sched_duration;
		uint32 sched_duration_timestamp;
		uint32 release_duration;
	} data;
	struct {
		uint32 uflow_low;
		uint32 uflow_high;
		uint32 target_high;
		uint32 target_low;
		uint32 immed_trig;
		uint32 immed_star;
		uint32 resync_time[TAF_NUM_LIST_TYPES];
		uint32 resync_req[TAF_NUM_LIST_TYPES];
		uint32 resync_end[TAF_NUM_LIST_TYPES];
		uint64 average_high;
		uint64 sched_duration;
		uint32 max_duration;
		uint32 super_sched;
		uint32 super_sched_start;
		uint32 super_sched_collapse;
		uint32 barrier_req;
		uint32 traffic_stat_overflow;
		uint32 agg_hold_count;
		uint32 agg_hold_max_time;
		uint64 agg_hold_total_time;
#ifdef TAF_DEBUG_VERBOSE
		uint32 barrier_start;
		uint32 wait_start;
#endif /* TAF_DEBUG_VERBOSE */
#ifdef TAF_DBG
		uint32 completion[TAF_NUM_REL_COMPLETE_TYPES];
#ifdef WLSPP
		uint32 peak_relinquished; /* peak relinquished packets this display interval */
		uint32 peak_unrelinquished; /* peak unrelinquished packets this display interval */
#endif /* WLSPP */
#if TAF_ENABLE_TAB
		uint32 remote_blocked;
#endif
		uint32 taf_sched_trig[TAF_NUM_SCHED_TRIG_TYPES]; /* histgrm TAF schedule triggers */
#endif /* TAF_DBG */
	} debug;
} taf_ias_group_info_t;

typedef struct taf_ias_sched_params_info {
	uint32 low;
	uint32 high;
} taf_ias_sched_params_t;

typedef struct taf_ias_method_info {
	uint32             high;
	uint32             low;
	uint32             total_score;
	uint8*             score_weights;
	uint32             release_limit;
	uint16             opt_aggp_limit;
	uint8              agg_wait;
	bool               data_block;
#if TAF_ENABLE_HIGHPRIO
	bool               highprio_allow;
#endif
#if TAF_ENABLE_TAB && defined(TAF_DEBUG_VERBOSE)
	taf_traffic_map_t  dump_empty;
	taf_traffic_map_t  dump_empty_assert;
#endif
	taf_traffic_map_t  tid_active;
	taf_traffic_map_t  sched_active;
	taf_traffic_map_t  scheduled;
	uint32             options;
	taf_ias_group_info_t* ias_info;
#if TAF_ENABLE_MU_TX
	uint16*            mu_pair;
	uint16*            mu_user_rel_limit[TAF_NUM_MU_TECH_TYPES];
	uint32             mu_mimo_opt;
	uint32             mu_ofdma_opt;
	uint32             mu_nss2_thr;  // used by NSS2 rotation algo
#if TAF_ENABLE_MLO_V1
	taf_mlo_mu_rate_t  mlo_mu_rate;
#endif /* TAF_ENABLE_MLO_V1 */
#endif /* TAF_ENABLE_MU_TX */
#if TAF_ENABLE_SQS_PULL
	uint16             pre_rel_limit[TAF_NUM_SCHED_SOURCES];
	uint32             margin;
#endif /* TAF_ENABLE_SQS_PULL */
#if TAF_ENABLE_UL
	uint32             overhead_ul;
#endif
	taf_ias_sched_params_t sched_params[TAF_NUM_MODE_TYPES];
} taf_ias_method_info_t;

typedef struct {
	taf_method_info_t       method;
	taf_ias_method_info_t   ias;
} taf_ias_container_t;

#define TAF_IAS_GROUP_INFO(_t) \
			((taf_ias_group_info_t*)((_t)->group_context[TAF_SCHEDULER_IAS_METHOD]))

#define TAF_IAS_METHOD_GROUP_INFO(_m)    ias_cfg(_m).ias_info

#define TAF_IAS_TID_STATE(scb_taf, tid)  ((taf_ias_sched_data_t*)(TAF_CUBBY_TIDINFO(scb_taf, tid)))
#define TAF_IAS_SCB_RX_STATS(_s_t)       &((_s_t)->info.scb_stats.ias.rx)

#ifdef TAF_DBG
#define TAF_IAS_TID_STATS(_s_t, _t)      taf_ias_get_tid_stats(_s_t, _t)

static INLINE taf_ias_sched_rel_stats_t* taf_ias_get_tid_stats(taf_scb_cubby_t *scb_taf, int tid)
{
	taf_ias_sched_data_t *ias_sched = TAF_IAS_TID_STATE(scb_taf, tid);

	if (ias_sched) {
		return &ias_sched->rel_stats;
	}
	TAF_ASSERT(0);
	return NULL;
}
#else
#define TAF_IAS_TID_STATS(_s_t, _t)     &((TAF_IAS_TID_STATE(_s_t, _t))->rel_stats)
#endif

#define taf_get_uni_state(_taf)         &(TAF_IAS_GROUP_INFO(_taf)->unified_state)
#define taf_method_get_uni_state(_m)    &(TAF_IAS_METHOD_GROUP_INFO(_m)->unified_state)

#define ias_cfg(method)                 ((taf_ias_container_t*)method)->ias

#define TAF_IAS_TAB_INFLIGHT_TGT(_cubby, _tid)    taf_ias_tab_inflight_tgt_fn(_cubby, _tid)

static INLINE uint32 taf_ias_tab_inflight_tgt_fn(taf_scb_cubby_t *scb_taf, int tid)
{
	wlc_taf_info_t* taf_info = scb_taf->method->taf_info;
	taf_ias_group_info_t* ias_info;
	taf_ias_sched_rel_stats_t* rel_stats;
	uint32 high;

	if (TAF_MODE_IS_LAT(taf_info)) {
		return 0;
	}

	high = TAF_MICROSEC_TO_UNITS(ias_cfg(scb_taf->method).high);
	ias_info = TAF_IAS_GROUP_INFO(taf_info);
	rel_stats = TAF_IAS_TID_STATS(scb_taf, tid);

	if (SCB_TABS_INFLT_VAL(scb_taf->scb, tid)) {
		return (5 * high) / 2;
	}

	/*
	 * less frequent scheduling means PUQ occupancy info has chance to catch up, so over-fill
	 * factor can be reduced
	 */
	if (rel_stats->data.sched_count[TAF_INSTANCE_ID_LOCAL][TAF_TYPE_DL] <
		(5 * (ias_info->data.sched_count >> 4))) {

		return (12 * high) / 8;
	}
#if TAF_ENABLE_SUPER_TAB
	if (taf_info->super_active) {
		return (24 * high) / 8;
	}
#endif
	return (14 * high) / 8;
}

#define TAF_IAS_NOWTIME(_m)             *((_m)->now_time_p)
#define TAF_IAS_INFO_NOWTIME(_i)        (_i)->now_time

#ifdef TAF_DEBUG_VERBOSE
#define TAF_IAS_NOWTIME_SYNC(_m, _ts)   do { \
						uint32 _cur_nowtime = TAF_IAS_NOWTIME(_m); \
						uint32 _new_nowtime = (_ts); \
						TAF_IAS_NOWTIME(_m) = _new_nowtime; \
						if ((!wlc_bts_is_enabled((_m)->taf_info->wlc)) && \
							(_cur_nowtime != 0) && \
							(_new_nowtime != 0) && \
							(_new_nowtime - _cur_nowtime) > \
							TAF_MAX_TIME_DISCONTINUITY) { \
							WL_ERROR(("%s: time discon %u -> %u\n", \
								__FUNCTION__, \
								_cur_nowtime, _new_nowtime)); \
						} \
					} while (0)

#define TAF_IAS_INFO_NOWTIME_SYNC(_i, _ts)   do { \
						uint32 _cur_nowtime = TAF_IAS_INFO_NOWTIME(_i); \
						uint32 _new_nowtime = (_ts); \
						TAF_IAS_INFO_NOWTIME(_i) = _new_nowtime; \
						if ((!wlc_bts_is_enabled((_i)->taf_info->wlc)) && \
							(_cur_nowtime != 0) && \
							(_new_nowtime != 0) && \
							(_new_nowtime - _cur_nowtime) > \
							TAF_MAX_TIME_DISCONTINUITY) { \
							WL_ERROR(("%s: time discon %u -> %u\n", \
								__FUNCTION__, \
								_cur_nowtime, _new_nowtime)); \
						} \
					} while (0)
#else
#define TAF_IAS_NOWTIME_SYNC(_m, _ts)   do { \
						TAF_IAS_NOWTIME(_m) = (_ts); \
					} while (0)

#define TAF_IAS_INFO_NOWTIME_SYNC(_i, _ts)   do { \
						TAF_IAS_INFO_NOWTIME(_i) = (_ts); \
					} while (0)
#endif /* TAF_DEBUG_VERBOSE */

#define TAF_IAS_SOURCE_ENABLED(_i, _s)   ((_i)->source_used & (1 << (_s)))

#define TAF_IAS_DECAY64(coeff, param, bits)  \
				do { \
					if ((param) > 0) { \
						uint64 _lcalc; \
						_lcalc = (uint64)(param) * (uint64)(coeff); \
						_lcalc += (uint64)(1 << ((bits) - 1)); \
						_lcalc >>= (bits); \
						if ((uint32)_lcalc < (param)) { \
							param = (uint32)_lcalc; \
						} else { --(param); } \
					} \
				} while (0)

#define TAF_IAS_DECAY_STATS(coeff, param)  TAF_IAS_DECAY64((coeff), (param), TAF_STATS_MAX_BITS)

#define TAF_IAS_DECAY_SIGNED_STATS(coeff, signed_param)  \
				do { \
			                bool _neg = (signed_param) < 0; \
		                        uint32 _param = _neg ? \
						(uint32) -(signed_param) : (uint32)(signed_param); \
					TAF_IAS_DECAY_STATS(coeff, _param); \
					if (_neg) { \
					        signed_param = -(int32)_param; \
					} else { \
					        signed_param = (int32)_param; \
					} \
				} while (0);

#define taf_ias_coeff_p(_m)             (&(ias_cfg(_m).ias_info->coeff))
#define taf_ias_norm(_m)                ias_cfg(_m).ias_info->coeff.normalise

#define TAF_IAS_SRC_UPDATED(_c, _t, _s) (((TAF_IAS_TID_STATE(_c, _t))->source_updated & \
						(1 << (_s))) != 0)
#if TAF_ENABLE_UL
#define TAF_IAS_UL_WAS_BUMPED(_c, _t)   TAF_IAS_SRC_UPDATED(_c, _t, TAF_SOURCE_UL)
#endif

TAF_COMPILE_ASSERT(TAF_PKTBYTES_COEFF,
	TAF_MICROSEC_TO_UNITS(TAF_PKTBYTES_COEFF) <= (BCM_UINT32_MAX / 8000));

#if TAF_ENABLE_TAB
#define TAF_REL_UNITS_LIMIT_CHECK(_rel_units, _new_units) \
	TAF_ASSERT(((uint32)_rel_units + (uint32)_new_units) <= TAF_IAS_MAX_UNITS)
#endif

#if defined(TAF_DEBUG_VERBOSE)

#if TAF_ENABLE_UL

#define DBG_UNITS_ARE_SCHEDULED(array, idx)					\
	(array[idx][TAF_TYPE_DL] || array[idx][TAF_TYPE_UL])

#define DBG_PRINT_UNITS(taf_info, idx, sched, cumul, tsi)			\
		WL_TAFT3(taf_info, "total_sched_units[%u] DL%6u UL%6u,"		\
				" cumul %6u %6u, uit %6u %6u %s\n",		\
		idx,								\
		sched[idx][TAF_TYPE_DL],					\
		sched[idx][TAF_TYPE_UL],					\
		cumul[idx][TAF_TYPE_DL],					\
		cumul[idx][TAF_TYPE_UL],					\
		sched[idx][TAF_TYPE_DL] - cumul[idx][TAF_TYPE_DL],		\
		sched[idx][TAF_TYPE_UL] - cumul[idx][TAF_TYPE_UL],		\
		(idx == tsi) ? " < index" :					\
		(idx == TAF_MAKE_WINDOW_INDEX(tsi - 2)) ? " < barrier" : "");

#else // not (TAF_ENABLE_UL)

#define DBG_UNITS_ARE_SCHEDULED(array, idx) (array[idx][TAF_TYPE_DL])

#define DBG_PRINT_UNITS(taf_info, idx, sched, cumul, tsi)			\
		WL_TAFT3(taf_info, "total_sched_units[%u] %6u,"			\
				" cumul %6u, uit %6u %s\n",			\
		idx,								\
		sched[idx][TAF_TYPE_DL],					\
		cumul[idx][TAF_TYPE_DL],					\
		sched[idx][TAF_TYPE_DL] - cumul[idx][TAF_TYPE_DL],		\
		(idx == tsi) ? " < index" :					\
		(idx == TAF_MAKE_WINDOW_INDEX(tsi - 2)) ? " < barrier" : "");

#endif // not (TAF_ENABLE_UL)

#if TAF_ENABLE_HIGHPRIO

#if TAF_ENABLE_UL

#define DBG_PRINT_HPP_UNITS(taf_info, array, idx)				\
	do {									\
		WL_TAFT3(taf_info, "hpp.total_sched_units[%u] DL%6u UL%6u\n",	\
			idx, array[idx][TAF_TYPE_DL], array[idx][TAF_TYPE_UL]); \
	} while (0)

#else // not (TAF_ENABLE_UL)

#define DBG_PRINT_HPP_UNITS(taf_info, array, idx)				\
	do {									\
		WL_TAFT3(taf_info, "hpp.total_sched_units[%u] %6u\n",		\
			idx, array[idx][TAF_TYPE_DL]);				\
	} while (0)

#endif // not (TAF_ENABLE_UL)

#define TAF_IAS_DEBUG_DUMP_OUTSTANDING_HPP_UNITS(taf_info, uni_state) do {	\
	unsigned hidx;								\
	for (hidx = 0; hidx < TAF_MAX_NUM_WINDOWS; ++hidx) {			\
		if (DBG_UNITS_ARE_SCHEDULED(uni_state->hpp.total_sched_units,	\
				hidx)) {					\
			DBG_PRINT_HPP_UNITS(taf_info,				\
				uni_state->hpp.total_sched_units, hidx);	\
		}								\
	}									\
} while (0)

#else // not TAF_ENABLE_HIGHPRIO

#define TAF_IAS_DEBUG_DUMP_OUTSTANDING_HPP_UNITS(taf_info, uni_state)	do {} while (0)

#endif // not TAF_ENABLE_HIGHPRIO

#define TAF_IAS_DEBUG_DUMP_OUTSTANDING_UNITS(taf_info, uni_state, tsi) do {	\
	unsigned widx;								\
	for (widx = 0; widx < TAF_MAX_NUM_WINDOWS; ++widx) {			\
		if (DBG_UNITS_ARE_SCHEDULED(uni_state->total_sched_units,	\
			widx)) {						\
			DBG_PRINT_UNITS(taf_info, widx,				\
					uni_state->total_sched_units,		\
					uni_state->cumul_units, tsi);		\
		}								\
	}									\
	TAF_IAS_DEBUG_DUMP_OUTSTANDING_HPP_UNITS(taf_info, uni_state);		\
} while (0)

#define TAF_SET_UNI_TRIGGER_CAUSE(taf_info, uni_state, trig) do { \
	WL_TAFT3(taf_info, "L%u,%s uni_state trigger change from (%u) to (%u)\n", \
		__LINE__, \
		TAF_HPPONLY(uni_state) ? "hpponly" : "normal ", \
		uni_state->trigger, trig); \
	uni_state->trigger = trig; \
} while (0)

#else // not defined(TAF_DEBUG_VERBOSE)

#define TAF_SET_UNI_TRIGGER_CAUSE(taf_info, uni_state, trig) \
	do { uni_state->trigger = trig; } while (0)

#define TAF_IAS_DEBUG_DUMP_OUTSTANDING_UNITS(taf_info, uni_state, tsi)	do {} while (0)

#endif // not defined(TAF_DEBUG_VERBOSE)

void BCMFASTPATH
taf_ias_decay_dl_stats(taf_ias_sched_rel_stats_t* rel_stats, taf_ias_coeff_t* decay,
	uint32 now_time, bool delegated);
#if TAF_ENABLE_RX_MON
void BCMFASTPATH taf_ias_decay_rx_stats(taf_ias_sched_rel_stats_t* rel_stats,
	taf_ias_scb_rx_stats_t* rx_stats,
	taf_ias_coeff_t* decay,
	int tid, uint32 now_time, bool delegated);
#endif

taf_rspec_index_t BCMFASTPATH
taf_ias_get_rindex(taf_scb_cubby_t *scb_taf, taf_list_type_t type, taf_tech_type_t tech);

static INLINE uint32 BCMFASTPATH taf_ias_rel_stats_tx_nss100(taf_scheduler_scb_stats_t* scb_stats)
{
	uint32 total_pcount = 0;
	int nss;

	for (nss = 0; nss < TAF_MAX_MU_NSS; nss++) {
		total_pcount += scb_stats->global.rdata.tx.total_pcount[nss];
	}
	if (TAF_STATS_VALID(total_pcount)) {
		return taf_muldiv64(100, scb_stats->global.rdata.tx.total_nss, total_pcount);
	}
	return 0;
}

static INLINE uint32 BCMFASTPATH taf_ias_tx_nss100(taf_scb_cubby_t * scb_taf)
{
	taf_scheduler_scb_stats_t* rel_stats = TAF_SCH_SCB_STATS(scb_taf);

	return taf_ias_rel_stats_tx_nss100(rel_stats);
}

static INLINE uint32 BCMFASTPATH taf_ias_rel_stats_tx_air1000(taf_scheduler_scb_stats_t* scb_stats,
	uint32 norm)
{
	if (TAF_STATS_VALID(scb_stats->global.rdata.tx.total_airtime)) {
		return taf_muldiv64(1000,
			TAF_UNITS_TO_MICROSEC(scb_stats->global.rdata.tx.total_airtime), norm);
	}
	return 0;
}

static INLINE uint32 taf_ias_tx_air1000(taf_scb_cubby_t * scb_taf)
{
	taf_scheduler_scb_stats_t* scb_stats = TAF_SCH_SCB_STATS(scb_taf);

	return taf_ias_rel_stats_tx_air1000(scb_stats, taf_ias_norm(scb_taf->method));
}

static INLINE uint32 BCMFASTPATH taf_ias_rel_stats_tx_nssairc(taf_scheduler_scb_stats_t* scb_stats)
{
	if (TAF_STATS_VALID(scb_stats->global.rdata.tx.total_airtime)) {
		return taf_shiftdiv64(24, taf_ias_rel_stats_tx_nss100(scb_stats),
			scb_stats->global.rdata.tx.total_airtime);
	}
	return 0;
}

static INLINE uint32 BCMFASTPATH taf_ias_tx_nssairc(taf_scb_cubby_t * scb_taf)
{
	taf_scheduler_scb_stats_t* scb_stats = TAF_SCH_SCB_STATS(scb_taf);

	return taf_ias_rel_stats_tx_nssairc(scb_stats);
}

static INLINE uint32 BCMFASTPATH taf_ias_rel_stats_tx_rate_nss(
		taf_scheduler_scb_stats_t* scb_stats, int nss)
{
	uint32 shift = TAF_STATS_SCALE_SHIFT + TAF_STATS_RATESCALE_SHIFT;

	if (nss < 0 || nss > TAF_MAX_MU_NSS) {
		TAF_ASSERT(0);
		return 0;
	}

	if (nss == 0) {
		int index;
		uint32 total_rate = 0;
		uint32 total_pcount = 0;

		for (index = 0; index < TAF_MAX_MU_NSS; index ++) {
			total_rate += scb_stats->global.rdata.tx.total_rate[index];
			total_pcount += scb_stats->global.rdata.tx.total_pcount[index];
		}
		if (TAF_STATS_VALID(total_pcount) && TAF_STATS_VALID(total_rate)) {
			return taf_shiftdiv64(shift, total_rate, total_pcount);
		}
		return 0;
	}

	nss--;

	if (TAF_STATS_VALID(scb_stats->global.rdata.tx.total_pcount[nss])) {
		/* all is fine */

	} else if (nss == 0 && TAF_STATS_VALID(scb_stats->global.rdata.tx.total_pcount[1])) {
		/* we are asked NSS 1 rate but don't have it, but we do have NSS 2 rate,
		* so use half of that
		*/
		nss = 1;
		TAF_ASSERT(shift > 0);
		shift--;

	} else if (nss == 1 && TAF_STATS_VALID(scb_stats->global.rdata.tx.total_pcount[0])) {
		/* we are asked NSS 2 rate but don't have it, but we do have NSS 1 rate,
		* so use twice that
		*/
		nss = 0;
		shift++;
	} else {
		return 0;
	}

	return taf_shiftdiv64(shift,
		scb_stats->global.rdata.tx.total_rate[nss],
		scb_stats->global.rdata.tx.total_pcount[nss]);
}

static INLINE uint32 BCMFASTPATH taf_ias_tx_rate_nss(taf_scb_cubby_t * scb_taf, int nss)
{
	taf_scheduler_scb_stats_t* scb_stats = TAF_SCH_SCB_STATS(scb_taf);

	return taf_ias_rel_stats_tx_rate_nss(scb_stats, nss);
}

static INLINE uint32 BCMFASTPATH taf_ias_rel_stats_tx_pkt_size(taf_ias_sched_rel_stats_t* rel_stats)
{
#if TAF_ENABLE_DELEGATE
	uint32 total_ncount = 0;
	uint32 total_bytes = 0;
	taf_instance_id_t instance;

	for (instance = TAF_INSTANCE_ID_LOCAL; instance < TAF_NUM_INSTANCE_ID; instance ++) {
		total_ncount += rel_stats->data.release.nexus[instance].total_ncount;
		total_bytes += rel_stats->data.release.nexus[instance].total_bytes;
	}
#else
	uint32 total_ncount = rel_stats->data.release.nexus[TAF_INSTANCE_ID_LOCAL].total_ncount;
	uint32 total_bytes = rel_stats->data.release.nexus[TAF_INSTANCE_ID_LOCAL].total_bytes;
#endif
	if (TAF_STATS_VALID(total_ncount)) {
		uint32 pkt_size_mean;
		pkt_size_mean = taf_shiftdiv64(TAF_STATS_SCALE_SHIFT, total_bytes, total_ncount);
		if (pkt_size_mean == 0) {
			return TAF_PKT_SIZE_DEFAULT_DL;
		}
		return pkt_size_mean;
	} else {
		return TAF_PKT_SIZE_DEFAULT_DL;
	}
}

#if TAF_ENABLE_TAB
static INLINE uint32 BCMFASTPATH taf_ias_tab_consume(taf_scb_cubby_t * scb_taf, int tid)
{
	taf_ias_sched_rel_stats_t* rel_stats = TAF_IAS_TID_STATS(scb_taf, tid);

	if (rel_stats) {
		uint32 total =
			rel_stats->data.tab.reason_empty + rel_stats->data.tab.reason_other;

		if (TAF_STATS_VALID(total)) {
			return  taf_shiftdiv64(TAF_STATS_SCALE_SHIFT,
				rel_stats->data.tab.consumed_units, total);
		}
	}
	return 0;
}

static INLINE uint32 BCMFASTPATH taf_ias_tab_airconsume(taf_scb_cubby_t * scb_taf, int tid)
{
	taf_ias_sched_rel_stats_t* rel_stats = TAF_IAS_TID_STATS(scb_taf, tid);

	if (rel_stats && TAF_STATS_VALID(rel_stats->data.tab.consumed_units)) {

		return taf_muldiv64(1000,
			TAF_UNITS_TO_MICROSEC(rel_stats->data.tab.consumed_units),
			taf_ias_norm(scb_taf->method));
	}
	return 0;
}
#endif /* TAF_ENABLE_TAB */

#if TAF_ENABLE_MU_TX
static INLINE uint32 BCMFASTPATH
taf_ias_rel_stats_mu100_usrs(taf_ias_sched_rel_stats_t* rel_stats, bool tab, taf_list_type_t type)
{
	uint32 sched_count;

#if TAF_ENABLE_TAB
	if (tab) {
		sched_count = rel_stats->data.sched_tab_count[type];
	} else
#endif /* TAF_ENABLE_TAB */
	{
		sched_count = rel_stats->data.sched_count[TAF_INSTANCE_ID_LOCAL][type];
	}

	if (TAF_STATS_VALID(sched_count)) {
		return ((rel_stats->data.scaled_mu_count[type] * 100) +
			(sched_count >> 2)) / sched_count;
	}
	return 0;
}

static INLINE uint32 BCMFASTPATH
taf_ias_tx_stats_mu100_usrs(taf_ias_sched_rel_stats_t* rel_stats, bool tab, taf_list_type_t type)
{
	uint32 sched_count;

#if TAF_ENABLE_TAB
	TAF_ASSERT(!tab || (type < TAF_NUM_TAB_TYPES));

	if (tab && TAF_STATS_VALID(rel_stats->data.tab.usercount)) {
		TAF_ASSERT(TAF_TYPE_IS_DL(type));

		sched_count = rel_stats->data.tab.status_count;

		if (sched_count > rel_stats->data.tab.reason_noconsume) {
			uint32 result;

			sched_count -= rel_stats->data.tab.reason_noconsume;

			result = ((rel_stats->data.tab.usercount * 100) +
				(sched_count >> 2)) / sched_count;

			if (result > TAF_MU_STAT_MAX * 100) {
				result = TAF_MU_STAT_MAX * 100;
			}
			return result;
		} else {
			return 0;
		}
	}
#endif /* TAF_ENABLE_TAB */

	sched_count =
#if TAF_ENABLE_TAB
		tab ? rel_stats->data.sched_tab_count[type] :
#endif
		rel_stats->data.sched_count[TAF_INSTANCE_ID_LOCAL][type];

	if (TAF_STATS_VALID(sched_count)) {
		return ((rel_stats->data.scaled_mu_count[type] * 100) +
			(sched_count >> 2)) / sched_count;
	}
	return 0;
}

#endif /* TAF_ENABLE_MU_TX */

static INLINE uint32 taf_ias_future_traffic(taf_scb_cubby_t* scb_taf, int tid, bool remain)
{
	uint32 future_traffic = 0;
	wlc_taf_info_t* taf_info = scb_taf->method->taf_info;

	BCM_REFERENCE(taf_info);

#if TAF_ENABLE_DELEGATE
	if (TAB_ENABLED(taf_info) && SCB_MLO_CAP(scb_taf->scb) &&
		WLC_IS_MLC_MAIN(TAF_WLCT(taf_info))) {

		taf_instance_id_t instance;

		for (instance = TAF_INSTANCE_ID_LOCAL; instance < TAF_NUM_INSTANCE_ID; instance++) {
			future_traffic += scb_taf->info.pkt_pull[instance].request[tid];
		}
		return future_traffic;
	}
#endif
	future_traffic = remain ? 1 : 0;

#if TAF_ENABLE_SQS_PULL
	if (TAF_STATE_VIRTUAL_PKTS(taf_info)) {
		future_traffic = scb_taf->info.traffic.count[TAF_SOURCE_HOST_SQS][tid];
	} else {
		future_traffic = scb_taf->info.pkt_pull[TAF_INSTANCE_ID_LOCAL].request[tid];
	}

#endif /* TAF_ENABLE_SQS_PULL */

	return future_traffic;
}

static INLINE bool taf_ias_traffic_remain(taf_scb_cubby_t* scb_taf, int tid,
	taf_source_type_t s_idx, taf_list_type_t type)
{
	taf_traffic_map_t map = 0;
	scb_taf->info.traffic.available[TAF_TRAFFIC_LEVEL1][type] = 0;
#if TAF_ENABLE_TAB
	scb_taf->info.traffic.available[TAF_TRAFFIC_LEVEL2][type] = 0;
#endif

	if (TAF_TYPE_IS_DL(type)) {
		for (; s_idx < TAF_NUM_SCHED_SOURCES; s_idx++) {
			taf_traffic_level_t lvl;
			if (!TAF_SOURCE_IS_DL(s_idx)) {
				continue;
			}
			lvl = TAF_SRC_LEVEL(s_idx);
			scb_taf->info.traffic.available[lvl][TAF_TYPE_DL] |=
				scb_taf->info.traffic.map[s_idx];
		}
	} else {
#if TAF_ENABLE_UL
		scb_taf->info.traffic.available[TAF_TRAFFIC_LEVEL1][TAF_TYPE_UL] |=
			scb_taf->info.traffic.map[TAF_SOURCE_UL];
#endif
	}
	map = scb_taf->info.traffic.available[TAF_TRAFFIC_LEVEL1][type];
#if TAF_ENABLE_TAB
	map |= scb_taf->info.traffic.available[TAF_TRAFFIC_LEVEL2][type];
#endif
	return (map & (1 << tid)) != 0;
}

static INLINE uint32 BCMFASTPATH taf_scb_max_rx_wsize(taf_scb_cubby_t * scb_taf)
{
	ASSERT(scb_taf->method && scb_taf->method->taf_info && scb_taf->method->taf_info->wlc);
	return wlc_ampdu_rx_get_ba_max_rx_wsize(scb_taf->method->taf_info->wlc->ampdu_rx);
}

#if TAF_ENABLE_RX_MON
static INLINE uint32 BCMFASTPATH taf_ias_rx_pcount_flow(taf_scb_cubby_t * scb_taf, int tid)
{
	BCM_REFERENCE(tid);
	taf_ias_scb_rx_stats_t *rx_stats = TAF_IAS_SCB_RX_STATS(scb_taf);

	if (TAF_STATS_VALID(rx_stats->time)) {
		return taf_muldiv64(1000000 >> TAF_STATS_SCALE_SHIFT,
			rx_stats->scaled_pcount, rx_stats->time);
	}
	return 0;
}

static INLINE uint32 BCMFASTPATH taf_ias_rx_acount_flow(taf_scb_cubby_t * scb_taf, int tid)
{
	BCM_REFERENCE(tid);
	taf_ias_scb_rx_stats_t *rx_stats = TAF_IAS_SCB_RX_STATS(scb_taf);

	if (TAF_STATS_VALID(rx_stats->time)) {
		return taf_muldiv64(1000000 >> TAF_STATS_SCALE_SHIFT,
			rx_stats->scaled_acount, rx_stats->time);
	}
	return 0;

}

static INLINE uint32 BCMFASTPATH taf_ias_rel_stats_rx_aggn(taf_ias_scb_rx_stats_t* rx_stats,
	uint max_rx_wsize)
{
	uint32 aggn = 1;

	if (TAF_STATS_VALID(rx_stats->scaled_acount)) {
		aggn = (rx_stats->scaled_pcount << TAF_STATS_SCALE_SHIFT) /
		       rx_stats->scaled_acount;

		aggn += TAF_STATS_QNTM >> 1;
		aggn >>= TAF_STATS_SCALE_SHIFT;
	}
	if (aggn == 0 || aggn > max_rx_wsize) {
		WL_TAF_LOGMSG(("%s: aggn=%u, scaled_pcount=%u, scaled_acount=%u\n", __FUNCTION__,
			aggn, rx_stats->scaled_pcount, rx_stats->scaled_acount));
		aggn = (aggn == 0) ? 1 : max_rx_wsize;
	}
	return aggn;
}

static INLINE uint32 BCMFASTPATH taf_ias_rx_aggn(taf_scb_cubby_t * scb_taf, int tid)
{
	uint32 max_rx_wsize = taf_scb_max_rx_wsize(scb_taf);
	uint32 result = taf_ias_rel_stats_rx_aggn(TAF_IAS_SCB_RX_STATS(scb_taf), max_rx_wsize);
	TAF_ASSERT(TAF_IAS_MAX_AGGN >= max_rx_wsize);
	TAF_ASSERT(result <= TAF_IAS_MAX_AGGN);
	return result;
}

static INLINE uint32 BCMFASTPATH taf_ias_rel_stats_rx_max_aggn(taf_ias_scb_rx_stats_t* rx_stats,
	uint32 max_rx_wsize)
{
	uint32 aggn = 16;

	if (TAF_STATS_VALID(rx_stats->scaled_acount)) {
		aggn = (rx_stats->max_pcount << TAF_STATS_SCALE_SHIFT) /
		       rx_stats->scaled_acount;

		aggn += (15 << TAF_STATS_SCALE_SHIFT) >> 4;
		aggn >>= TAF_STATS_SCALE_SHIFT;
	}
	if (aggn == 0 || aggn > max_rx_wsize) {
		WL_TAF_LOGMSG(("%s: aggn=%u, max_pcount=%u, scaled_acount=%u\n", __FUNCTION__, aggn,
			rx_stats->max_pcount, rx_stats->scaled_acount));
		aggn = (aggn == 0) ? 16 : max_rx_wsize;
	}
	return aggn;
}

static INLINE uint32 BCMFASTPATH
taf_ias_rel_stats_rx_max_pkt_size(taf_ias_scb_rx_stats_t* rx_stats)
{
	return rx_stats->pkt_size_max;
}

static INLINE uint32 taf_ias_rx_max_pkt_size(taf_scb_cubby_t * scb_taf, int tid)
{
	uint32 result = taf_ias_rel_stats_rx_max_pkt_size(TAF_IAS_SCB_RX_STATS(scb_taf));
	BCM_REFERENCE(tid);

	return result;
}

static INLINE uint32 BCMFASTPATH taf_ias_rx_max_aggn(taf_scb_cubby_t * scb_taf, int tid)
{
	uint32 max_rx_wsize = taf_scb_max_rx_wsize(scb_taf);
	uint32 result = taf_ias_rel_stats_rx_max_aggn(TAF_IAS_SCB_RX_STATS(scb_taf), max_rx_wsize);
	BCM_REFERENCE(tid);
	TAF_ASSERT(result <= TAF_IAS_MAX_AGGN);
	return result;
}

static INLINE uint32 taf_ias_rx_Mbits_flow(taf_scb_cubby_t * scb_taf, int tid)
{
	taf_ias_scb_rx_stats_t*    rx_stats  = TAF_IAS_SCB_RX_STATS(scb_taf);
	BCM_REFERENCE(tid);

	if (TAF_STATS_VALID(rx_stats->time)) {
		return taf_shiftdiv64(3, rx_stats->bytes, rx_stats->time);
	}
	return 0;
}

static INLINE uint32 BCMFASTPATH taf_ias_rx_Kbits_flow(taf_scb_cubby_t * scb_taf, int tid)
{
	taf_ias_scb_rx_stats_t*    rx_stats  = TAF_IAS_SCB_RX_STATS(scb_taf);
	BCM_REFERENCE(tid);

	if (TAF_STATS_VALID(rx_stats->time)) {
		return taf_muldiv64(8000, rx_stats->bytes, rx_stats->time);
	}
	return 0;
}

static INLINE uint32 BCMFASTPATH taf_ias_rx_stats_rx_pkt_size(taf_ias_scb_rx_stats_t *rx_stats)
{
	if (TAF_STATS_VALID(rx_stats->scaled_pcount)) {
		return taf_shiftdiv64(TAF_STATS_SCALE_SHIFT,
			rx_stats->bytes, rx_stats->scaled_pcount);
	}
	return TAF_PKT_SIZE_INIT_UL(rx_stats);
}

static INLINE uint32 BCMFASTPATH taf_ias_rx_pkt_size(taf_scb_cubby_t * scb_taf, int tid)
{
	taf_ias_scb_rx_stats_t *   rx_stats  = TAF_IAS_SCB_RX_STATS(scb_taf);
	BCM_REFERENCE(tid);
	uint32 mean = taf_ias_rx_stats_rx_pkt_size(rx_stats);

	if (mean < 32) {
		WL_TAFM2(scb_taf->method, MACF" tid %u pktsize %u (%u, %u)\n",
			TAF_ETHERC(scb_taf), tid, mean,
			rx_stats->bytes, rx_stats->scaled_pcount);
		/* ensure pkt size is not less than 32 bytes */
		mean = 32;
	}

	if (rx_stats->pkt_size_max > 0 &&
			mean > rx_stats->pkt_size_max) {

		if (TAF_STATS_VALID(rx_stats->scaled_pcount)) {
			uint32 err = mean - rx_stats->pkt_size_max;

			if (err > 1) {
				WL_TAFM1(scb_taf->method, MACF" tid %u, mean (%u) > max (%u)\n",
					TAF_ETHERC(scb_taf), tid, mean,
					rx_stats->pkt_size_max);
			}
		}
		mean = rx_stats->pkt_size_max;
	}
	if (rx_stats->pkt_size_min > 0 &&
			mean < rx_stats->pkt_size_min) {

		if (TAF_STATS_VALID(rx_stats->scaled_pcount)) {
			uint32 err = rx_stats->pkt_size_min - mean;

			if (err > 1) {
				WL_TAFM1(scb_taf->method, MACF" tid %u, mean (%u) < min (%u)\n",
					TAF_ETHERC(scb_taf), tid, mean,
					rx_stats->pkt_size_min);
			}
		}
		mean = rx_stats->pkt_size_min;
	}
	return mean;
}
#endif /* TAF_ENABLE_RX_MON */

#if TAF_ENABLE_RX_MON
static INLINE uint32 BCMFASTPATH
taf_ias_rel_stats_trignull10_rate(taf_ias_scb_rx_stats_t* rx_stats)
{
	uint32 qn_count = 0;

	if (TAF_STATS_VALID(rx_stats->time)) {
		return taf_muldiv64(10000000 >> TAF_STATS_SCALE_SHIFT,
			rx_stats->scaled_trig_null_count, rx_stats->time);
	}
	return qn_count;
}

static INLINE uint32 BCMFASTPATH taf_ias_rx_trignull10_rate(taf_scb_cubby_t * scb_taf, int tid)
{
	uint32 result = taf_ias_rel_stats_trignull10_rate(TAF_IAS_SCB_RX_STATS(scb_taf));
	BCM_REFERENCE(tid);
	return result;
}

static INLINE uint32 BCMFASTPATH taf_ias_rx_stats_trig10_rate(taf_ias_scb_rx_stats_t* rx_stats)
{
	uint32 count = 0;

	if (TAF_STATS_VALID(rx_stats->time)) {
		return taf_muldiv64(10000000 >> TAF_STATS_SCALE_SHIFT,
			rx_stats->scaled_trig_count, rx_stats->time);
	}
	return count;
}

static INLINE uint32 taf_ias_rx_trig10_rate(taf_scb_cubby_t * scb_taf, int tid)
{
	uint32 result = taf_ias_rx_stats_trig10_rate(TAF_IAS_SCB_RX_STATS(scb_taf));
	BCM_REFERENCE(tid);
	return result;
}

static INLINE uint32 BCMFASTPATH taf_ias_rx_stats_sudur(taf_ias_scb_rx_stats_t* rx_stats)
{
	uint32 denominator = 0;

#if TAF_ENABLE_UL
	if (TAF_STATS_VALID(rx_stats->scaled_trig_count)) {
		denominator = rx_stats->scaled_trig_count;
	} else
#endif
	if (TAF_STATS_VALID(rx_stats->scaled_acount)) {
		denominator = rx_stats->scaled_acount;
	}

	if (denominator > 0) {
		return taf_shiftdiv64(TAF_STATS_SCALE_SHIFT,
			TAF_UNITS_TO_MICROSEC(rx_stats->total_dur_units), denominator);
	}
	return 0;
}

static INLINE uint32 taf_ias_rx_sudur(taf_scb_cubby_t * scb_taf, int tid)
{
	uint32 result = taf_ias_rx_stats_sudur(TAF_IAS_SCB_RX_STATS(scb_taf));
	BCM_REFERENCE(tid);
	return result;
}

static INLINE uint32 BCMFASTPATH taf_ias_rx_stats_rate(taf_ias_scb_rx_stats_t* rx_stats)
{
	uint32 denominator = 0;
	uint32 result = 0;

#if TAF_ENABLE_UL
	if (TAF_STATS_VALID(rx_stats->scaled_trig_count)) {
		denominator = rx_stats->scaled_trig_count;
	} else
#endif
	if (TAF_STATS_VALID(rx_stats->scaled_acount)) {
		denominator = rx_stats->scaled_acount;
	}

	if (denominator > 0) {
		result = taf_shiftdiv64(TAF_STATS_SCALE_SHIFT,
			rx_stats->rate, denominator);

		if (result & (1 << 31)) {
			WL_ERROR(("%s: UNEXPECTED! scaled_trig_count %u\n"
				"scaled_acount %u\nrate %u\ndenominator %u\n", __FUNCTION__,
				rx_stats->scaled_trig_count,
				rx_stats->scaled_acount,
				rx_stats->rate, denominator));
		}
	}
	return result;
}

static INLINE uint32 taf_ias_rx_rate(taf_scb_cubby_t * scb_taf, int tid)
{
	uint32 result = taf_ias_rx_stats_rate(TAF_IAS_SCB_RX_STATS(scb_taf));
	BCM_REFERENCE(tid);
	return result;
}

static INLINE uint32 BCMFASTPATH taf_ias_rx_stats_ulusrs100(taf_ias_scb_rx_stats_t* rx_stats)
{
	if (TAF_STATS_VALID(rx_stats->scaled_trig_count)) {
		return ((rx_stats->scaled_nusrs * 100) +
			(rx_stats->scaled_trig_count >> 2)) /
			rx_stats->scaled_trig_count;
	}
	return 0;
}
#endif /* TAF_ENABLE_RX_MON */

#if TAF_ENABLE_UL
static INLINE uint32 BCMFASTPATH taf_ias_rx_ulusrs100(taf_scb_cubby_t * scb_taf, int tid)
{
	uint32 result = taf_ias_rx_stats_ulusrs100(TAF_IAS_SCB_RX_STATS(scb_taf));
	BCM_REFERENCE(tid);
	return result;
}

static INLINE uint32 BCMFASTPATH taf_ias_sched_ul_Kbits_flow(taf_scb_cubby_t * scb_taf, int tid)
{
	taf_ias_sched_rel_stats_t* rel_stats = TAF_IAS_TID_STATS(scb_taf, tid);

	return taf_muldiv64(8000,
		rel_stats->data.ul.total_bytes, taf_ias_norm(scb_taf->method));
}

static INLINE int32 BCMFASTPATH taf_ias_sched_ul_deci_overpkts(taf_scb_cubby_t * scb_taf, int tid)
{
	taf_ias_sched_rel_stats_t* rel_stats = TAF_IAS_TID_STATS(scb_taf, tid);
	uint16 pktsize = taf_ul_pktsize(rel_stats->data.pkt_size_mean[TAF_STAT_RX],
		rel_stats->data.rx.pkt_size_max);

	uint32 rx_pkts = taf_muldiv64((10 << 2) * taf_ias_norm(scb_taf->method),
		rel_stats->data.rx.scaled_pcount, rel_stats->data.rx.time);

	uint32 sched_pkts = taf_muldiv64((10 << 2) << TAF_STATS_SCALE_SHIFT,
		rel_stats->data.ul.total_bytes, pktsize);

	int32 deci_pkts = (sched_pkts - rx_pkts);

	deci_pkts /= (int32)rel_stats->data.sched_count[TAF_TYPE_UL];

	deci_pkts += 1 << 1;

	return deci_pkts >> 2;
}

static INLINE uint32 BCMFASTPATH taf_ias_ul_agglen(taf_scb_cubby_t * scb_taf, int tid)
{
	taf_ias_sched_data_t* ias_sched = TAF_IAS_TID_STATE(scb_taf, tid);

	if (ias_sched) {
		return TAF_GET_AGG(ias_sched->rx_aggn) *
			ias_sched->rel_stats.data.pkt_size_mean[TAF_STAT_RX];
	}
	return 0;
}

static INLINE uint32 BCMFASTPATH taf_ias_ul_maxagglen(taf_scb_cubby_t * scb_taf, int tid)
{
	taf_ias_sched_data_t* ias_sched = TAF_IAS_TID_STATE(scb_taf, tid);

	if (ias_sched) {
		return TAF_GET_AGG(ias_sched->rx_max_aggn) *
			ias_sched->rel_stats.data.rx.pkt_size_max;
	}
	return 0;
}

static INLINE uint32 BCMFASTPATH taf_ias_ul_normagglen(taf_scb_cubby_t * scb_taf, int tid)
{
	taf_ias_sched_data_t* ias_sched = TAF_IAS_TID_STATE(scb_taf, tid);

	if (ias_sched) {
		return TAF_GET_AGG(ias_sched->rx_max_aggn) *
		       taf_ul_pktsize(ias_sched->rel_stats.data.pkt_size_mean[TAF_STAT_RX],
				ias_sched->rel_stats.data.rx.pkt_size_max);
	}
	return 0;
}
#endif /* TAF_ENABLE_UL */

static INLINE uint16 BCMFASTPATH taf_ias_achvd_aggmpdu(taf_scb_cubby_t * scb_taf, int tid)
{
	taf_ias_sched_rel_stats_t* rel_stats = TAF_IAS_TID_STATS(scb_taf, tid);
	uint32 result = 1;

	if (rel_stats->data.tx.scaled_acount > 0) {
		result = ((rel_stats->data.tx.scaled_pcount) +
			((rel_stats->data.tx.scaled_acount * 3) >> 2)) /
			(rel_stats->data.tx.scaled_acount);
	}
	return MAX(result, 1);
}

static INLINE uint16 BCMFASTPATH taf_ias_aggmpdu(taf_scb_cubby_t *scb_taf, int tid)
{
	uint16 achieved = taf_ias_achvd_aggmpdu(scb_taf, tid);
	uint16 result = MIN(achieved, scb_taf->info.max_pdu);

	return MAX(result, 1);
}

static INLINE uint8 BCMFASTPATH taf_ias_achvd_aggsf(taf_scb_cubby_t * scb_taf, int tid)
{
	taf_ias_sched_rel_stats_t* rel_stats = TAF_IAS_TID_STATS(scb_taf, tid);
	uint32 total_pcount = rel_stats->data.release.nexus[TAF_INSTANCE_ID_LOCAL].total_pcount;
	uint32 total_ncount = rel_stats->data.release.nexus[TAF_INSTANCE_ID_LOCAL].total_ncount;
#if TAF_ENABLE_DELEGATE
	taf_instance_id_t instance;
	wlc_taf_info_t * taf_info = scb_taf->method->taf_info;

	if (SCB_IS_MLO(scb_taf->scb) && WLC_IS_MLC_MAIN(TAF_WLCT(taf_info)) &&
		TAB_ENABLED(taf_info)) {

		for (instance = TAF_INSTANCE_ID_DELEGATE_1; instance < TAF_NUM_INSTANCE_ID;
			instance++) {

			total_pcount += rel_stats->data.release.nexus[instance].total_pcount;
			total_ncount += rel_stats->data.release.nexus[instance].total_ncount;
		}
	}
#endif
	WL_TAFCN(scb_taf, "total_pcount %u, total_ncount %u\n",
		total_pcount, total_ncount);

	if (total_pcount > (20 << TAF_STATS_SCALE_SHIFT)) {
		uint32 aggsf = (total_ncount + ((7 * total_pcount) >> 3)) / total_pcount;

		if (aggsf > 1) {
			/* function returns only the least significant byte (u8) of aggsf */
			TAF_ASSERT(aggsf <= TAF_IAS_MAX_AGGSF);
			return aggsf;
		}
	}
	return 1;
}

static INLINE uint8 BCMFASTPATH taf_ias_aggsf(taf_scb_cubby_t *scb_taf, int tid)
{
	uint8 achieved = taf_ias_achvd_aggsf(scb_taf, tid);
	uint8 limit = taf_aggsf(scb_taf, tid);
	uint8 result = MIN(achieved, limit);

	WL_TAFCN(scb_taf, "achieved %u, limit %u, result %u\n", achieved, limit, result);

	TAF_ASSERT(result <= TAF_IAS_MAX_AGGSF);
	return result;
}

static INLINE uint32 BCMFASTPATH taf_ias_sched_freq(taf_ias_group_info_t* ias_info)
{
	return taf_muldiv64(1000000 >> TAF_STATS_SCALE_SHIFT,
	       ias_info->data.sched_count,  ias_info->coeff.normalise);
}

static INLINE uint32 BCMFASTPATH taf_ias_rel_duration(taf_ias_group_info_t* ias_info)
{
	if (TAF_STATS_VALID(ias_info->data.sched_count)) {
		return taf_shiftdiv64(TAF_STATS_SCALE_SHIFT,
			ias_info->data.release_duration, ias_info->data.sched_count);
	}
	return 0;
}

static INLINE uint32 BCMFASTPATH taf_ias_cpu_overhead(taf_ias_group_info_t* ias_info)
{
	if (TAF_STATS_VALID(ias_info->data.sched_count)) {
		uint32 result = taf_shiftdiv64(TAF_STATS_SCALE_SHIFT,
			ias_info->data.sched_duration, ias_info->data.sched_count);
		return TAF_UNITS_TO_MICROSEC(result);
	}
	return 0;
}

static INLINE uint32 BCMFASTPATH taf_ias_cpu_overhead_pct(taf_ias_group_info_t* ias_info)
{
	return taf_muldiv64(100,
		TAF_UNITS_TO_MICROSEC(ias_info->data.sched_duration), ias_info->coeff.normalise);
}

#if TAF_ENABLE_MU_BOOST
static INLINE uint8 BCMFASTPATH taf_ias_boost_factor(taf_scb_cubby_t * scb_taf)
{
	wlc_taf_info_t* taf_info = scb_taf->method->taf_info;
	taf_ias_uni_state_t* uni_state = taf_get_uni_state(taf_info);
	uint32 boost = 0;
	taf_tech_type_t tech;

	for (tech = TAF_TECH_DL_FIRST_MUMIMO; tech <= TAF_TECH_DL_LAST_MUMIMO; tech++) {
		if (scb_taf->info.mu_tech_en[tech]) {
			boost = uni_state->dl.max_mimo_count[TAF_TECH_DLMU_MIMO_IDX(tech)];
			break;
		}
	}
	return MIN(TAF_WLCT(taf_info)->stf->op_txstreams, boost);
}
#endif /* TAF_ENABLE_MU_BOOST */

static INLINE uint32 BCMFASTPATH taf_ias_window_configured(taf_method_info_t* method,
		taf_ias_uni_state_t* uni_state,  taf_list_type_t type)
{
	uint32 time_limit_units = TAF_MICROSEC_TO_UNITS(uni_state->high[IAS_INDEXM(method)]);

	WL_TAFM4(method, "high = %u, total = %u\n",
		TAF_MICROSEC_TO_UNITS(uni_state->high[IAS_INDEXM(method)]),
		time_limit_units);

	return time_limit_units;
}

static INLINE uint32 BCMFASTPATH taf_ias_window_total(taf_method_info_t* method,
		taf_ias_uni_state_t* uni_state,  taf_list_type_t type)
{
	uint32 time_limit_units = TAF_MICROSEC_TO_UNITS(uni_state->high[IAS_INDEXM(method)]);

	time_limit_units += TAF_IAS_EXTEND(uni_state);

	WL_TAFM4(method, "high = %u, extend = %u/%u, total = %u\n",
		TAF_MICROSEC_TO_UNITS(uni_state->high[IAS_INDEXM(method)]),
		uni_state->extend.window_dur_units, uni_state->extend.rounding_units,
		time_limit_units);

	return time_limit_units;
}

#if TAF_ENABLE_TAB
#define TAF_IAS_TOTAL_RELUNITS(_uni)	((_uni)->total.released_units[TAF_TRAFFIC_LEVEL1] + \
						(_uni)->total.released_units[TAF_TRAFFIC_LEVEL2])
#else
#define TAF_IAS_TOTAL_RELUNITS(_uni)	((_uni)->total.released_units[TAF_TRAFFIC_LEVEL1])
#endif

static INLINE uint32 BCMFASTPATH taf_ias_window_remain(taf_method_info_t* method,
	taf_ias_uni_state_t* uni_state,  taf_list_type_t type)
{
	uint32 time_limit_units = taf_ias_window_total(method, uni_state, type);
	uint32 remain;

	if (time_limit_units > TAF_IAS_TOTAL_RELUNITS(uni_state)) {
		remain = time_limit_units - TAF_IAS_TOTAL_RELUNITS(uni_state);
	} else {
		remain = 0;
	}
	WL_TAFM2(method, "total = %u, released = %u, remain = %u\n",
		time_limit_units, TAF_IAS_TOTAL_RELUNITS(uni_state), remain);

	return remain;
}

#define TAF_ODD_USERS(ucount)   (((ucount) <= 1) ? FALSE : ((ucount & (ucount - 1)) != 0))

#endif /* _wlc_taf_priv_ias_h_ */
