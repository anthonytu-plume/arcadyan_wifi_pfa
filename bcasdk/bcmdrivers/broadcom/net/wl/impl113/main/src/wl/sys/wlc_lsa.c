/*
 * This file implements the WL driver infrastructure for the LSA
 * (Latency Sensitive Application) module.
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
 * $Id: wlc_lsa.c 880251 2026-10-08 18:41:25Z $
 */
/* LSA Module: Detect and Prioritize the LSA (Latency Sensitive APP) flows,
 * when LIA (Latency In-Sensitive APP) or elephant flows present.
 */

#include <wlc_lsa.h>

#include <typedefs.h>
#include <bcmdefs.h>
#include <osl.h>
#include <bcmutils.h>
#include <bcmendian.h>
#include <d11.h>
#include <wlc_pub.h>
#include <wlc.h>
#include <wlc_bsscfg.h>
#include <wlc_scb.h>
#include <wl_dbg.h>
#include <wlc_bmac.h>
#include <wlc_ulmu.h>
#if defined(SCB_TRAFFIC_MONITOR)
#include <wlc_perf_utils.h>
#endif /* SCB_TRAFFIC_MONITOR */
#if defined(WLTAF)
#include <wlc_taf.h>
#endif /* WLTAF */
#include <wlc_iocv.h>
#include <bcmiov.h>
#include <wlc_dump.h>
#ifdef WL_QOSMGMT
#include <wlc_qosmgmt.h>
#endif /* WL_QOSMGMT */
#include <wlc_ratelinkmem.h>

#if defined(BCMDBG)
#define WLC_LSA_DUMP_CLR
#endif

#ifdef WLCNT
#include <wlc_macdbg.h>
#endif
#include <wlc_apps.h>
#include <wlc_mlo.h>
#include <wlc_mutx.h>

#ifdef WDS_FREXP
#include <wlc_wds.h>
#endif /* WDS_FREXP */
#ifdef WLTAF
#define TAF(lsa_info)				(lsa_info)->wlc->taf_handle
#else
/* Dummy macro for TAF_TAB_ENABLED when WLTAF is not defined */
#define TAF_TAB_ENABLED(pub)	FALSE
#endif /* WLTAF */
#include <wlc_bts.h>
#include <wlc_ampdu.h>
#include <wlc_txc.h>

/* LSA scheduling mode - local enum, not dependent on TAF */
typedef enum {
	LSA_MODE_PERF = 0,
	LSA_MODE_LAT = 1
} lsa_mode_t;

static watchdog_result_t wlc_lsa_watchdog(void *ctx);
static int wlc_lsa_up(void *ctx);

static int wlc_lsa_iov_set_enable(const bcm_iov_cmd_digest_t *dig, const uint8 *ibuf,
		size_t ilen, uint8 *obuf, size_t *olen);
static int wlc_lsa_iov_get_enable(const bcm_iov_cmd_digest_t *dig, const uint8 *ibuf,
		size_t ilen, uint8 *obuf, size_t *olen);
static int wlc_lsa_iov_set_opt(const bcm_iov_cmd_digest_t *dig, const uint8 *ibuf,
		size_t ilen, uint8 *obuf, size_t *olen);
static int wlc_lsa_iov_get_opt(const bcm_iov_cmd_digest_t *dig, const uint8 *ibuf,
		size_t ilen, uint8 *obuf, size_t *olen);
static int wlc_lsa_iov_set_lsa_thresh(const bcm_iov_cmd_digest_t *dig, const uint8 *ibuf,
		size_t ilen, uint8 *obuf, size_t *olen);
static int wlc_lsa_iov_get_lsa_thresh(const bcm_iov_cmd_digest_t *dig, const uint8 *ibuf,
		size_t ilen, uint8 *obuf, size_t *olen);
static int wlc_lsa_iov_set_lsad_throttle_limits(const bcm_iov_cmd_digest_t *dig,
		const uint8 *ibuf, size_t ilen, uint8 *obuf, size_t *olen);
static int wlc_lsa_iov_get_lsad_throttle_limits(const bcm_iov_cmd_digest_t *dig,
		const uint8 *ibuf, size_t ilen, uint8 *obuf, size_t *olen);
static int wlc_lsa_iov_get_lsa_dump(const bcm_iov_cmd_digest_t *dig,
		const uint8 *ibuf, size_t ilen, uint8 *obuf, size_t *olen);
static int wlc_lsa_iov_set_lsa_dump(const bcm_iov_cmd_digest_t *dig,
	const uint8 *ibuf, size_t ilen, uint8 *obuf, size_t *olen);
static int wlc_lsa_iov_set_lsa_add(const bcm_iov_cmd_digest_t *dig,
		const uint8 *ibuf, size_t ilen, uint8 *obuf, size_t *olen);
static int wlc_lsa_iov_set_lsa_del(const bcm_iov_cmd_digest_t *dig,
		const uint8 *ibuf, size_t ilen, uint8 *obuf, size_t *olen);
static int wlc_lsa_iov_get_sta_list(const bcm_iov_cmd_digest_t *dig,
		const uint8 *ibuf, size_t ilen, uint8 *obuf, size_t *olen);
static int wlc_lsa_iov_set_prio(const bcm_iov_cmd_digest_t *dig,
		const uint8 *ibuf, size_t ilen, uint8 *obuf, size_t *olen);
static int wlc_lsa_iov_get_prio(const bcm_iov_cmd_digest_t *dig,
		const uint8 *ibuf, size_t ilen, uint8 *obuf, size_t *olen);
static int wlc_lsa_iov_get_lsa_stats(const bcm_iov_cmd_digest_t *dig,
		const uint8 *ibuf, size_t ilen, uint8 *obuf, size_t *olen);
static int wlc_lsa_iov_set_txthrtle_ampdu_dur(const bcm_iov_cmd_digest_t *dig,
	const uint8 *ibuf, size_t ilen, uint8 *obuf, size_t *olen);
static int wlc_lsa_iov_get_txthrtle_ampdu_dur(const bcm_iov_cmd_digest_t *dig,
	const uint8 *ibuf, size_t ilen, uint8 *obuf, size_t *olen);
static int wlc_lsa_iov_set_sta_admit_cnt_trsh(const bcm_iov_cmd_digest_t *dig,
	const uint8 *ibuf, size_t ilen, uint8 *obuf, size_t *olen);
static int wlc_lsa_iov_get_sta_admit_cnt_trsh(const bcm_iov_cmd_digest_t *dig,
	const uint8 *ibuf, size_t ilen, uint8 *obuf, size_t *olen);
static int wlc_lsa_iov_get_loglevel(const bcm_iov_cmd_digest_t *dig,
	const uint8 *ibuf, size_t ilen, uint8 *obuf, size_t *olen);
static int wlc_lsa_iov_set_loglevel(const bcm_iov_cmd_digest_t *dig,
	const uint8 *ibuf, size_t ilen, uint8 *obuf, size_t *olen);

typedef uint8	lsa_traffic_map_t;

typedef struct ll_api_params {
	struct ether_addr ea;		/* STA MAC */
	ll_api_dir_t    dir;		/* direction: DL */
	uint8		tid;		/* TID: 0 - 7 */
	uint16		max_msdu_size;	/* Maximum MSDU or AMSDU size (bytes) */
	uint16		msdu_lifetime;	/* MSDU lifetime in msec */
	uint32		min_servintrvl;	/* minimum service interval (msec) */
	uint32		max_servintrvl;	/* maximum service interval (msec) */
	uint32		mean_datarate;	/* mean datarate in kbps */
	uint32		burst_size;	/* max msdu per servintrvl (count) */
	ll_api_srcid_t	src_id;		/* Low Latency trigger source */
} ll_api_params_t;

typedef struct ll_api_del_params {
	struct ether_addr ea;		/* STA MAC */
	ll_api_dir_t dir;		/* direction: DL */
	uint8 tid;			/* TID: 0 - 7 */
	ll_api_srcid_t src_id;		/* Low Latency trigger source */
} llapi_del_params_t;

uint16 lsa_loglevel = 0;
#define LSA_INFO_VAL    0x0001
#define LSA_TRACE_VAL   0x0002
#define LSA_INFO(args)  if (lsa_loglevel & LSA_INFO_VAL) WL_PRINT(args);
#define LSA_TRACE(args) if (lsa_loglevel & LSA_TRACE_VAL) WL_PRINT(args);

#define LSA_MTID_CONFIG		1	/* Multi-TID config support - allow muti tid add */
#define LSA_MTID_ACTIVE		1	/* Multi-TID active support - allow all tid low latency */

/* If Multi-tid flag disabled, enable per scb and direction(DL/UL) allowed only
 * single TID storage
 */
#define LL_API_PER_TID          ((LSA_MTID_CONFIG) ? NUMPRIO : 1)

/* LSA opt flags */
typedef enum {
	LSA_OPT_LSA_DETECT,            /* LSA detect only, display DL and UL parameters */
	LSA_OPT_LSA_METHOD_HPP,        /* LSA detected & mark high priority pkts */
	LSA_OPT_LSA_METHOD_TXTHRTL,    /* LSA detected & enable uCode TX throttle */
	LSA_OPT_LSA_METHOD_MINULOVR,   /* LSA detected, override minulusers for ULMU Admission */
	LSA_OPT_LSA_METHOD_LOWLAT,     /* Enable low latency mode for LSA flows */
	LSA_OPT_LSA_DETECT_AC_VO,      /* Any VO flow treated as LSA flow */
	LSA_OPT_LSA_DETECT_AC_VI,      /* Any VI flow treated as LSA flow */
	LSA_OPT_LSA_DETECT_AC_BE,      /* LSA-D threshold params are restricted to BE flows only */
	LSA_OPT_METHOD_ULMU_TIMEDTRIG, /* Enable ULMU Timedtrigger Support for UL LSA LLAPI */
	/* Enable PPS override for ASR STAs (for channel high busy state only) */
	LSA_OPT_ASR_PPS_OVERRIDE,
	/* Enable PPS override for AC_VO flows (for channel high busy state only)
	 */
	LSA_OPT_AC_VO_PPS_OVERRIDE,
	/* Enable PPS override for LLAPI flows (for channel high busy state only)
	 */
	LSA_OPT_LLAPI_PPS_OVERRIDE,
	LSA_OPT_ULMU_TIMEDTRIG_BE,      /* Enable ulmu Timedtrigger for BE */
	LSA_OPT_FLAGS_END,              /* Add the opt flags, before this */
} lsa_opt_flags;

const char* const lsa_opt_flags_names[LSA_OPT_FLAGS_END] = {
	"LSA_DETECT",
	"LSA_METHOD_HPP",
	"LSA_METHOD_TXTHRTL",
	"LSA_METHOD_MINULOVR",
	"LSA_METHOD_LOWLAT",
	"LSA_DETECT_AC_VO",
	"LSA_DETECT_AC_VI",
	"LSA_DETECT_AC_BE",
	"METHOD_ULMU_TIMEDTRIG",
	"ASR_PPS_OVERRIDE",
	"AC_VO_PPS_OVERRIDE",
	"LLAPI_PPS_OVERRIDE",
	"LSA_ULMU_TIMEDTRIG_BE",
};

static const char * const lsa_type_str[] = {
	"-",
	"LL_API",
	"LL_ASR",
	"LL_AC",
	"LL_PKT"
};

static lsa_type_t lsa_priority[] = {
	LL_API,
	LL_ASR,
	LL_AC,
	LL_PKT
};

/* Minimal stats structure for LSA when WLTAF is not defined */
#ifndef WLTAF
typedef enum {
	LSA_TRAFFIC_STATS_NULL = 0,
	LSA_TRAFFIC_STATS_DL,
	LSA_TRAFFIC_STATS_TX,
	LSA_TRAFFIC_STATS_UL,
	LSA_TRAFFIC_STATS_RX,
	LSA_TRAFFIC_STATS_HP
} lsa_traffic_stats_kind_t;

typedef struct {
	lsa_traffic_stats_kind_t kind;
	bool active;
	bool inc_rsb_stats;
	uint8 instance;
	struct {
		struct {
			uint32 npkts;
			uint32 Kbits;
		} per_second;
		struct {
			uint16 npacket_len;
		} release;
	} dl;
	struct {
		struct {
			uint32 ppkts;
			uint32 Kbits;
		} mon;
		struct {
			uint16 used;
		} pktlen;
	} rx;
	struct {
		struct {
			uint32 duration;
		} agg;
	} tx;
	struct {
		uint32 txthrtl_cnt;
		uint32 only_cnt;
	} hp;
} lsa_traffic_stats_t;

#define TAF_TRAFFIC_STATS_TX	LSA_TRAFFIC_STATS_TX
#endif /* !WLTAF */

typedef struct {
	struct scb		*scb;
	lsa_type_t		src_type;
#ifdef WLTAF
	taf_traffic_stats_t	dl_stats[NUMPRIO];
	taf_traffic_stats_t	ul_stats[NUMPRIO];
#else
	lsa_traffic_stats_t	dl_stats[NUMPRIO];
	lsa_traffic_stats_t	ul_stats[NUMPRIO];
#endif /* WLTAF */
	uint8			tid_active_dl;
	uint8			tid_active_ul;
	uint8			ullsasta_pps_admitcheck;
} lsa_trf_stats_t;

/* Stats accessed in the data path are defined in the SCB rx_flow_data */
typedef struct {
	uint32		rxpps;	/* Calculated pps, stored before clearing rxmpdu in WD */
} lsa_rx_stats_t;

/* RX stats - previous rx WD stats storage */
typedef struct {
	uint32 lsa_rxmpdu_prev[NUMPRIO];
	uint32 lsa_rxbyte_prev[NUMPRIO];
} lsa_rxstore_stats_t;

/* TX stats - previous tx WD stats storage */
typedef struct {
	uint32 lsa_txmpdu_prev[NUMPRIO];
	uint32 lsa_txbyte_prev[NUMPRIO];
} lsa_txstore_stats_t;

typedef struct lsa_scb_cubby {
	struct scb           *scb;	/* Back pointer */
#ifdef WDS_FREXP
	wds_rsb_t            *rsb;  /* Back pointer */
#endif /* WDS_FREXP */
	lsa_traffic_map_t    dllsa;	/* dllsa tid level bitmap */
	lsa_traffic_map_t    ullsa;	/* ullsa tid level bitmap */
	bool                 low_pps_admit;	/* lowpps sta admit */
	lsa_traffic_map_t    ulmu;	/* ulmu tid level bitmap */
	lsa_traffic_map_t    txthrtle_lsa;	/* DL & UL tid level bitmap */
	lsa_traffic_map_t    config_tid_dl[LL_NUM];
	lsa_traffic_map_t    config_tid_ul[LL_NUM];
	ll_api_params_t      *ll_add_dl[LL_API_PER_TID];  /* Adding DL LSA API configuration */
	ll_api_params_t      *ll_add_ul[LL_API_PER_TID];  /* Adding UL LSA API configuration */
	ll_api_params_t      *ll_asr_dl[LL_API_PER_TID];  /* Adding DL LSA ASR configuration */
	ll_api_params_t      *ll_asr_ul[LL_API_PER_TID];  /* Adding UL LSA ASR configuration */
	lsa_type_t           src_type;
	lsa_type_t           src_llparms[NUMPRIO];  /* Store src_id for llparms display */
#ifndef TAF_UL_TID_SUPPORTED
	lsa_rx_stats_t       rx_stats[NUMPRIO]; /* Non-dp stats; dp stats are in rxflow */
#endif /* TAF_UL_TID_SUPPORTED */
	uint32               lsa_toggle_count; /* LSA toggle count for lessthan PPSthresh-per TID */
	lsa_rxstore_stats_t  *rxstore;         /* Store rxmpdu & rxbyte of prev WD stats */
	lsa_txstore_stats_t  *txstore;         /* Store txmpdu & txbyte of prev WD stats */
} lsa_scb_cubby_t;

typedef struct lsa_detect_info {
	uint32		tput_threshold;	/* avg throughput in kbps */
	uint32		pps_threshold;	/* packets per sec */
	uint32		pktlen_threshold;	/* avg pkt len */
} lsa_detect_info_t;

typedef struct lsad_txthrottle_info {
	uint16		txop;		/* txop duration in usec */
	uint16		thrtle_to;	/* tx throttle timeout in usec */
} lsad_txthrtle_info_t;

typedef struct lsa_sta_admit_info_t {
	uint16          dllia_stacnt_trsh;
	uint16          ullsa_stacnt_trsh;
} lsa_sta_admit_info_t;

typedef struct lsa_debug {
	uint8   lsa_tafmode_cnt;  /* cnt: LSA entered in taf mode in & out */
	uint8   lsa_minul_cnt;   /* cnt: LSA entered in minulover in & out */
} lsa_debug_t;

/* LIA Flow direction enum */
typedef enum flow_dir {
	DL,
	UL,
	NUM_DIR
} flow_t;

/* Saving LIA flow info */
typedef struct flow_info {
	struct ether_addr ea;  /* Saving LIA STA MAC */
	uint8  tid;
} flow_info_t;

struct wlc_lsa_info {
	wlc_info_t		*wlc;  /* wlc handler */
	int			cfgh;  /* bsscfg cubby handler */
	uint16			scb_sec_handle;  /* Offset for scb cubby */
	uint32			options;  /* Flags for LSAD/TX Throttle */
	lsa_detect_info_t	lsad_thresholds;  /* LSA Detection params */
	lsad_txthrtle_info_t	txthrtle_limits;  /* TX Throttle params */
	uint16                  dl_lsa_cnt;  /* Count of Active DL LLPKT/LLAPI */
	uint16                  ul_lsa_cnt;  /* Count of Active UL LLPKT/LLAPI */
	uint16                  dllia_stacnt;  /* Count of STAs with active dl lias */
	uint16                  ullsa_stacnt;  /* Count of STAs with active UL lsas  */
	uint16                  mlo_ullsa_stacnt;  /* Count of MLO STAs with active UL lsas  */
	bool                    minulovr_active;  /* MINULUsers OVR state */
	lsa_mode_t              cur_mode;  /* Current LSA scheduling mode */
	bcm_iov_parse_context_t *iov_parse_ctx;
	lsa_trf_stats_t         *trf_stats;
	lsa_debug_t             debug;  /* LSA Tafmode & MinULOver count */
	bool                    in_watchdog; /* Flag to mark watchdog processing */
	uint16                  txthrtle_ampdu_dur;
	flow_info_t             lia_active[NUM_DIR];
	lsa_sta_admit_info_t    sta_admit_trsh;
	uint16                  llapi_configured_cnt;  /* Is LLAPI/LLASR configured! */
	bool                    he_associated;
	bool                    eht_associated;
	uint16                  ext_boff;  /* Extended backoff slots for untriggered UL LSA */
	uint16                  ext_boff_shm;  /* Save last written ext_boff shm value */
};

/* Min PPS threshold for LSA classification.
 * This is to prevent falsely classifying intermittent stray pkts as LSA.
 */
#define LSA_PPS_LOWTHRESH           5
/* Min PPS required to ADMT UL LSA STA, when > DLLIA/ULLSA count match */
#define LSA_ULLSA_ADMT_PPS_TRSH     40

#define LSA_OPT(lsa, f)             ((lsa->options & (1 << LSA_OPT_##f)) != 0)
#define LSA_OPT_DISPLAY(lsa, idx)   ((lsa->options & (1 << idx)) != 0)

#define LSA_DUMP_STRING_LEN		16	/* String dump len */

/* Default - TxThrottle active ampdu duration in usec */
#define LSA_ENABLE_DEF_TXTHROTTLE_AMPDU_DUR   500
#define LSA_DLLIA_NUM_STAS_TRSH   7
#define LSA_ULLSA_NUM_STAS_TRSH   7

/* Use average backoff slots of BE CWmin as extra backoff slots */
#define LSA_EXTRA_BACKOFF_SLOTS   8

/* LSAD thresholds params */
#define LSAD_TPUT_THRESHOLD     11000 /* In kbps */
#define LSAD_PPS_THRESHOLD      120   /* In packets per sec */
#define LSAD_PKT_LEN_THRESHOLD  300   /* pkt len threshold in bytes */
#define LSAD_TXOP_DURATION	2000	/* Duration in usec */
#define LSAD_TXTHROTLE_TIMEOUT	5000	/* tx throttle timeout in usec */

#define LSA_LLAPI_MIN_SERVINTRVL	5	/* min service interval in ms */
#define LSA_LLAPI_MAX_SERVINTRVL	50	/* max service interval in ms */

/* datarate in Kbps, 1unit = 16Kbps (8000*16 = 128000Kbps = 128Mbps) */
#define LSA_LLAPI_MAX_DATARATE		8000

#define SCB_LSA_CUBBY(info, scb) ((lsa_scb_cubby_t *)SCB_SECCUBBY(scb, (info)->scb_sec_handle))

#ifdef WDS_FREXP
#define RSB_LSA_CUBBY(rsb)                ((lsa_scb_cubby_t *)rsb->lsa_sec_cubby)
#define LSA_RSB(_cubby)                   (_cubby)->rsb
#define LSA_CUBBY(_lsa_info, _scb, _rsb)  ((_rsb) ? RSB_LSA_CUBBY(_rsb) : \
		SCB_LSA_CUBBY(_lsa_info, scb))
#define LSA_FLOWID(_cubby)                ((_cubby)->rsb ? RSB_FLOWID((_cubby)->rsb) : \
		SCB_FLOWID((_cubby)->scb))
#define LSA_RSBH(_rsbh)                   (_rsbh)
#else
#define LSA_RSB(_cubby)                   NULL
#define LSA_CUBBY(_lsa_info, _scb, _rsb)  SCB_LSA_CUBBY(lsa_info, scb)
#define LSA_FLOWID(_cubby)                SCB_FLOWID((_cubby)->scb)
#define LSA_RSBH(_rsbh)                   NULL
#endif /* WDS_FREXP */

#if LSA_MTID_CONFIG
#define MTID_CHECK(llparam_tid, input_tid)	0
#else
#define MTID_CHECK(llparam_tid, input_tid)	(llparam_tid != input_tid)
#endif
#define USE_TID(tid)			((LSA_MTID_CONFIG == 1) ? tid : 0)
#define INVALID_TID			0xFF

#define LSA_FLOW_OPTIONS	((1 << LSA_OPT_LSA_METHOD_HPP) | (1 << LSA_OPT_LSA_METHOD_TXTHRTL))
#define LSA_SYS_OPTIONS		((1 << LSA_OPT_LSA_METHOD_LOWLAT) | \
	(1 << LSA_OPT_LSA_METHOD_MINULOVR) | (1 << LSA_OPT_METHOD_ULMU_TIMEDTRIG))
#define LSA_PPS_OVR_OPTIONS     ((1 << LSA_OPT_AC_VO_PPS_OVERRIDE) | \
	(1 << LSA_OPT_ASR_PPS_OVERRIDE))
#define LSA_OPT_DEFAULTS	(LSA_FLOW_OPTIONS | LSA_SYS_OPTIONS | \
	(1 << LSA_OPT_LSA_DETECT_AC_VO) | LSA_PPS_OVR_OPTIONS)

/* Minimum he features requirement for lsa module */
#define HE_FEATURES_MIN_REQ(features)	((features & (WL_HE_FEATURES_DLOMU)) && \
	(features & (WL_HE_FEATURES_ULOMU)))

#define LSA_TPUT_THRESH(lsa)		lsa->lsad_thresholds.tput_threshold
#define LSA_PPS_THRESH(lsa)		lsa->lsad_thresholds.pps_threshold
#define LSA_PKT_LEN_THRESH(lsa)		lsa->lsad_thresholds.pktlen_threshold
#define LSA_TXOP_DURATION(lsa)		lsa->txthrtle_limits.txop
#define LSA_TXTHROTLE_TIMEOUT(lsa)	lsa->txthrtle_limits.thrtle_to

#define LSA_SET_DLLSA_TID(lsa_info, scb_lsa, tid)   lsa_set_dllsa(lsa_info, scb_lsa, tid)
#define LSA_SET_ULLSA_TID(lsa_info, scb_lsa, tid)   lsa_set_ullsa(lsa_info, scb_lsa, tid)
#define LSA_CLEAR_DLLSA_TID(lsa_info, scb_lsa, tid) lsa_clear_dllsa(lsa_info, scb_lsa, tid)
#define LSA_CLEAR_ULLSA_TID(lsa_info, scb_lsa, tid) lsa_clear_ullsa(lsa_info, scb_lsa, tid)
#define LSA_GET_DLLSA_TID(scb_lsa, tid)             (((scb_lsa)->dllsa & (1 << tid)) >> tid)
#define LSA_GET_ULLSA_TID(scb_lsa, tid)             (((scb_lsa)->ullsa & (1 << tid)) >> tid)
#define LSA_SET_ULMU_TID(scb_lsa, tid)              ((scb_lsa)->ulmu |= (1 << tid))
#define LSA_GET_ULMU_TID(scb_lsa, tid)              (((scb_lsa)->ulmu & (1 << tid)) >> tid)
#define LSA_CLEAR_ULMU_TID(scb_lsa, tid)            ((scb_lsa)->ulmu &= ~(1 << tid))
#define LSA_SET_TXTHRTLELSA_TID(scb_lsa, tid)       ((scb_lsa)->txthrtle_lsa |= (1 << tid))
#define LSA_GET_TXTHRTLELSA_TID(scb_lsa, tid)       (((scb_lsa)->txthrtle_lsa & (1 << tid)) >> tid)
#define LSA_CLEAR_TXTHRTLELSA_TID(scb_lsa, tid)     ((scb_lsa)->txthrtle_lsa &= ~(1 << tid))
#define LSA_GET_ULLSA_PPS_ADMIT_CHECK(trf_stats, tid) \
	(((trf_stats)->ullsasta_pps_admitcheck & (1 << tid)) >> tid)

/* Each tid has two bit maps */
#define LSA_TOGGLE_MASK        0x3
#define LSA_ASSIGN_BITS        2
#define LSA_CNT_DN_THRESHOLD   2
#define LSA_MOVE_BITS(tid)     (tid * LSA_ASSIGN_BITS)
/* First 16 bits(0-15) for DL, 16-31 bits for UL */
#define LSA_TID_BIT_MAP_START(dir) ((dir == LSA_DL) ? 0 : 16)

/* GET DL/UL PER TID LSA LOWPPS THRESH count stats  */
#define LSA_GET_TID_LOWPPS_THRESH_COUNT(toggle_cnt, tid, dir)  (toggle_cnt & \
	(LSA_TOGGLE_MASK << (LSA_TID_BIT_MAP_START(dir) + LSA_MOVE_BITS(tid)))) >> \
	(LSA_TID_BIT_MAP_START(dir) + LSA_MOVE_BITS(tid))
#define LSA_CLEAR_TID_LOWPPS_THRESH_COUNT(scb_lsa, tid, dir) \
    scb_lsa->lsa_toggle_count &= ~(LSA_TOGGLE_MASK << (LSA_TID_BIT_MAP_START(dir) + \
    LSA_MOVE_BITS(tid)));
#define LSA_SET_TID_LOWPPS_THRESH_COUNT(scb_lsa, tid, mod, dir) \
    scb_lsa->lsa_toggle_count |= (mod << (LSA_TID_BIT_MAP_START(dir) + LSA_MOVE_BITS(tid)));

/* When pps falls to low pps(<5) and dllsa set. Need to hold for 2secs.
 * To avoid toggling for DL/UL LSA set/unset.
 */
#define LSA_GET_LOWPPS_CHECK_COND(scb_lsa, tid, npkts, dir)     (npkts < LSA_PPS_LOWTHRESH && \
	LSA_GET_DLLSA_TID(scb_lsa, tid) && \
	(LSA_GET_TID_LOWPPS_THRESH_COUNT(scb_lsa->lsa_toggle_count, \
	tid, dir) < LSA_CNT_DN_THRESHOLD))
#define LSA_INC_LOWPPS_THRESH_COUNT(scb_lsa, tid, dir) \
	lsa_inc_lowpps_thresh_count(scb_lsa, tid, dir)

/* TRUE for highest active tid */
#define IS_DL_LSA_ALLOWED(scb_lsa, type, stats, tid) \
	_is_lsa_flow_allowed(scb_lsa, type, LSA_DL, stats, tid)

/* TRUE for highest active tid */
#define IS_UL_LSA_ALLOWED(scb_lsa, type, stats, tid) \
	_is_lsa_flow_allowed(scb_lsa, type, LSA_UL, stats, tid)

#define DL_TRAFFIC_ACTIVE(scb_lsa, type, stats) \
	(stats->tid_active_dl & scb_lsa->config_tid_dl[type])
#define UL_TRAFFIC_ACTIVE(scb_lsa, type, stats) \
	(stats->tid_active_ul & scb_lsa->config_tid_ul[type])

/* TRUE for any configured tid active(DL & UL) */
#define IS_TRAFFIC_ACTIVE(scb_lsa, type, stats) \
	(DL_TRAFFIC_ACTIVE(scb_lsa, type, stats) || UL_TRAFFIC_ACTIVE(scb_lsa, type, stats))

/* TRUE for any LL_AC configured tid active */
#define IS_LLAC_TRAFFIC_ACTIVE(scb_lsa, stats) \
	lsa_llac_traffic_active(scb_lsa, stats)

#define LIA_ACTIVE(lsa, dir) (!ETHER_ISNULLADDR(&lsa->lia_active[dir].ea))
#define MINULOVR_ACTIVE(lsa) lsa->minulovr_active

/* MINULOveride lowbusy/highbusy enable checks */
#define MINULOVR_LOWBUSY_CHECK(state, lsa)	  ((state == ULMU_CHANIM_LOW_BUSY) && \
	LIA_ACTIVE(lsa, DL) && (lsa->ul_lsa_cnt > 0))
#define MINULOVR_VHIGHBUSY_CHECK(state, lsa)	  ((state == ULMU_CHANIM_VHIGH_BUSY) && \
	LIA_ACTIVE(lsa, DL) && (lsa->ul_lsa_cnt > 0))
#define MINULOVR_OVERALL_BUSYNESS_ENAB_CHECKS(busy_state, rxstate, lsa) \
	(rxstate == ULMU_CHANIM_HIGH_BUSY || MINULOVR_LOWBUSY_CHECK(rxstate, lsa) || \
	MINULOVR_VHIGHBUSY_CHECK(busy_state, lsa))

/* PPSOVR rx busy checks */
#define PPSOVR_RXBUSY_CHECK(lsa, state)       ((state == ULMU_CHANIM_HIGH_BUSY) || \
	((state == ULMU_CHANIM_LOW_BUSY) && LIA_ACTIVE(lsa, DL)))

#define LIA_SET_ACTIVE(lsa, dir, ea, tid) \
do { \
	lsa->lia_active[dir].ea = ea; \
	lsa->lia_active[dir].tid = tid; \
} while (0);

#define LIA_CLR_ACTIVE(lsa, dir) \
do { \
	lsa->lia_active[dir].ea = ether_null; \
	lsa->lia_active[dir].tid = INVALID_TID; \
} while (0);

#define LL_PARAMS(scb_lsa, dir, src_id)  lsa_get_llparams(scb_lsa, dir, src_id)

#define LL_SET_TID(scb_lsa, dir, type, tid)	lsa_config_tid(scb_lsa, dir, type, tid, TRUE, TRUE)
#define LL_CLEAR_TID(scb_lsa, dir, type, tid)	lsa_config_tid(scb_lsa, dir, type, tid, FALSE, TRUE)

/* AC BE Traffic TID's: 0 and 3 */
#define LSA_AC_BE_TID_MATCHED(tid)   (AC_BE == WME_PRIO2AC(tid))
#define LSA_AC_BE_ENABLED(lsa, tid)  ((LSA_OPT(lsa, LSA_DETECT_AC_BE)) && \
	(LSA_AC_BE_TID_MATCHED(tid)))

/* AC VI Traffic TID's: 4 and 5 */
#define LSA_AC_VI_TID_MATCHED(tid)   (AC_VI == WME_PRIO2AC(tid))

/* AC VO Traffic TID's: 6 and 7 */
#define LSA_AC_VO_TID_MATCHED(tid)   (AC_VO == WME_PRIO2AC(tid))

/* AC BK Traffic TID's: 1 and 2 */
#define LSA_AC_BK_TID_MATCHED(tid)  (AC_BK == WME_PRIO2AC(tid))

#ifdef MACF_DONOT_USE_PERCENT_S
#ifdef WDS_FREXP
#define LSA_FIND_EAC(cub)		((cub)->rsb) ? ((cub)->rsb->ea) : ((cub)->scb->ea)
#else
#define LSA_FIND_EAC(cub)		(cub)->scb->ea
#endif /* WDS_FREXP */
#define LSA_ETHERC(cub)			ETHER_TO_MACF(LSA_FIND_EAC(cub))
#else /* !MACF_DONOT_USE_PERCENT_S */
#ifdef WDS_FREXP
#ifdef DONGLEBUILD
#define LSA_ETHERC(cub)  ((cub)->rsb) ? ETHER_TO_MACF((cub)->rsb->ea) : \
	                     ETHER_TO_MACF((cub)->scb->ea)
#else /* DONGLEBUILD */
#define LSA_ETHERC(cub)  ((cub)->rsb) ? \
	                     ((cub)->rsb->ea.octet[0]) : ((cub)->scb->ea.octet[0]), \
	                     ((cub)->rsb) ? ((cub)->rsb->ea.octet[1]) : ((cub)->scb->ea.octet[1]), \
	                     ((cub)->rsb) ? ((cub)->rsb->ea.octet[2]) : ((cub)->scb->ea.octet[2]), \
	                     ((cub)->rsb) ? ((cub)->rsb->ea.octet[3]) : ((cub)->scb->ea.octet[3]), \
	                     ((cub)->rsb) ? ((cub)->rsb->ea.octet[4]) : ((cub)->scb->ea.octet[4]), \
	                     ((cub)->rsb) ? ((cub)->rsb->ea.octet[5]) : ((cub)->scb->ea.octet[5])
#endif /* DONGLEBUILD */
#else /* WDS_FREXP */
#define LSA_ETHERC(cub)  ETHER_TO_MACF((cub)->scb->ea)
#endif /* WDS_FREXP */
#endif /* MACF_DONOT_USE_PERCENT_S */

/* len desc:
 * uint8/16/32: (Actual_len+align=4) + (4 (heardersz)) = 8 (one variable)
 * Ether_adder: (6+2(align)=8) + (4 (heardersz)) = 12 (per ether addr)
 */
#define MAX_SET_ENABLE_LEN        8
#define MIN_SET_ENABLE_LEN       MAX_SET_ENABLE_LEN
#define MAX_SET_LSA_THRESH_LEN    24	/* 3 variables(8*3=24) */
#define MAX_SET_LSAD_THROTTLE_LEN 16	/* 2 variables(8*2=16) */
#define MIN_SET_LSA_ADD_LEN       28	/* 2 variables(8*2=16) + 1 EA(12) = 28 */
#define MAX_SET_LSA_ADD_LEN       84	/* 9 variables(8*9=72) + 1 EA(12) = 84 */
#define MIN_SET_LSA_DEL_LEN       12	/* 1 EA(12) */
#define MAX_SET_LSA_DEL_LEN       36	/* 3 variables(8*3=24) + 1 EA(12) = 36 */
#define MAX_SET_LSA_PRIO_LEN      16    /* 4 variables (4*4 = 16) */
#define MIN_GET_LSA_STATS_LEN     12    /* 1 EA (12) */
#define MAX_GET_LSA_STATS_LEN     100   /* 1 EA(12) + 11 variables (8*11=88) */
#define MAX_SET_LSA_STA_ADM_TRSH  16
#define MAX_SET_LSA_LOGLEVEL_LEN  8
#define MIN_SET_LSA_LOGLEVEL_LEN  MAX_SET_LSA_LOGLEVEL_LEN

static void lsa_update_stats_source(wlc_lsa_info_t *lsa_info, lsa_scb_cubby_t *scb_lsa,
	lsa_trf_stats_t *trf_stats);
static void lsa_evaluate_flows(wlc_lsa_info_t *lsa_info);
static void lsa_llac_config_tid(wlc_lsa_info_t *lsa_info, lsa_scb_cubby_t *scb_lsa);
static void lsa_apply_dl_feature_flags(wlc_lsa_info_t *lsa_info, lsa_scb_cubby_t *scb_lsa,
	uint8 tid, bool setlsa);
#if defined(WL_ULMU) && defined(WL_MU_TX)
static void lsa_apply_ul_feature_flags(wlc_lsa_info_t *lsa_info, lsa_scb_cubby_t *scb_lsa,
	uint8 tid, bool setlsa);
static void lsa_update_ullsa_timedtrig_params(wlc_lsa_info_t *lsa_info,
	lsa_scb_cubby_t *scb_lsa, uint8 tid, bool set_ulmu);
static void lsa_add_ullsa_timedtrig_params(wlc_lsa_info_t *lsa_info, lsa_scb_cubby_t *scb_lsa,
	wl_musched_cmd_params_t *mu_params, uint8 tid);
#endif /* WL_ULMU && WL_MU_TX */
static void lsa_clear_lsad(wlc_lsa_info_t *lsa_info, lsa_scb_cubby_t *scb_lsa, bool inform_taf);
static void lsa_reset_flow(wlc_lsa_info_t *lsa_info, lsa_scb_cubby_t *scb_lsa);
#ifdef WLTAF
static int wlc_lsa_get_txstats(wlc_lsa_info_t *lsa_info, lsa_scb_cubby_t *scb_lsa,
	uint8 prio, taf_traffic_stats_t *stats);
#else
static int wlc_lsa_get_txstats(wlc_lsa_info_t *lsa_info, lsa_scb_cubby_t *scb_lsa,
	uint8 prio, lsa_traffic_stats_t *stats);
#endif /* WLTAF */

#ifndef TAF_UL_TID_SUPPORTED
#ifdef WLTAF
static int wlc_lsa_get_rxstats(wlc_lsa_info_t *lsa_info, struct scb *scb, uint8 prio,
	taf_traffic_stats_t *stats);
#else
static int wlc_lsa_get_rxstats(wlc_lsa_info_t *lsa_info, struct scb *scb, uint8 prio,
	lsa_traffic_stats_t *stats);
#endif /* WLTAF */
#endif /* TAF_UL_TID_SUPPORTED */

#ifdef WL_PS_STATS_MIN
static void wlc_lsa_scb_pstime_stats(wlc_lsa_info_t *lsa_info, struct ether_addr ea,
	bool get_psstats);
#endif /* WL_PS_STATS_MIN */

#if defined(WL_ULMU)
static void lsa_apply_llapi_pps_ovr(wlc_lsa_info_t *lsa_info, lsa_scb_cubby_t *scb_lsa,
	struct scb *scb);
#endif /*  WL_ULMU */

/* Arrays to find lower tid/ higher tid in same AC */
static const uint8 is_lowtid[]   = {1, 1, 0, 0, 1, 0, 1, 0};
static const uint8 hightid[]     = {3, 2, 2, 3, 5, 5, 7, 7};

/* Array to get other tid of same AC */
static const uint8 othertid[]     = {3, 2, 1, 0, 5, 4, 7, 6};

/*
 * Module iovar handling.
 */
enum {
	IOV_LSA_DEFINE,    /* universal configuration */
	IOV_LSA_EXT_BOFF
};

static const bcm_iovar_t lsa_iovars[] = {
	{"lsa", IOV_LSA_DEFINE, 0, 0, IOVT_BUFFER, 0},
	{"lsa_ext_boff", IOV_LSA_EXT_BOFF, 0, 0, IOVT_UINT16, 0},
	{NULL, 0, 0, 0, 0, 0}
};

static const bcm_iov_cmd_info_t lsa_sub_cmds[] = {
	{WL_LSA_CMD_ENABLE, BCM_IOV_CMD_FLAG_NONE,
	0, BCM_XTLV_OPTION_ALIGN32, NULL,
	wlc_lsa_iov_get_enable, wlc_lsa_iov_set_enable,
	0, MIN_SET_ENABLE_LEN, MAX_SET_ENABLE_LEN, 0, 0
	},
	{WL_LSA_CMD_OPT, BCM_IOV_CMD_FLAG_NONE,
	0, BCM_XTLV_OPTION_ALIGN32, NULL,
	wlc_lsa_iov_get_opt, wlc_lsa_iov_set_opt,
	0, MIN_SET_ENABLE_LEN, MAX_SET_ENABLE_LEN, 0, 0
	},
	{WL_LSA_CMD_LSA_THRESH, BCM_IOV_CMD_FLAG_NONE,
	0, BCM_XTLV_OPTION_ALIGN32, NULL,
	wlc_lsa_iov_get_lsa_thresh, wlc_lsa_iov_set_lsa_thresh,
	0, MAX_SET_LSA_THRESH_LEN, MAX_SET_LSA_THRESH_LEN, 0, 0
	},
	{WL_LSA_CMD_LSAD_THROTTLE_LIMITS, BCM_IOV_CMD_FLAG_NONE,
	0, BCM_XTLV_OPTION_ALIGN32, NULL,
	wlc_lsa_iov_get_lsad_throttle_limits, wlc_lsa_iov_set_lsad_throttle_limits,
	0, MAX_SET_LSAD_THROTTLE_LEN, MAX_SET_LSAD_THROTTLE_LEN, 0, 0
	},
	{WL_LSA_CMD_DUMP, BCM_IOV_CMD_FLAG_NONE,
	0, BCM_XTLV_OPTION_ALIGN32, NULL,
	wlc_lsa_iov_get_lsa_dump, wlc_lsa_iov_set_lsa_dump,
	0, MIN_SET_ENABLE_LEN, MAX_SET_ENABLE_LEN, 0, 0
	},
	{WL_LSA_CMD_LSA_ADD, BCM_IOV_CMD_FLAG_NONE,
	0, BCM_XTLV_OPTION_ALIGN32, NULL,
	NULL, wlc_lsa_iov_set_lsa_add,
	0, MIN_SET_LSA_ADD_LEN, MAX_SET_LSA_ADD_LEN, 0, 0
	},
	{WL_LSA_CMD_LSA_DEL, BCM_IOV_CMD_FLAG_NONE,
	0, BCM_XTLV_OPTION_ALIGN32, NULL,
	NULL, wlc_lsa_iov_set_lsa_del,
	0, MIN_SET_LSA_DEL_LEN, MAX_SET_LSA_DEL_LEN, 0, 0
	},
	{WL_LSA_CMD_STA_LIST, BCM_IOV_CMD_FLAG_NONE,
	0, BCM_XTLV_OPTION_ALIGN32, NULL,
	wlc_lsa_iov_get_sta_list, NULL,
	0, MIN_SET_ENABLE_LEN, MAX_SET_ENABLE_LEN, 0, 0
	},
	{WL_LSA_CMD_PRIORITY, BCM_IOV_CMD_FLAG_NONE,
	0, BCM_XTLV_OPTION_ALIGN32, NULL,
	wlc_lsa_iov_get_prio, wlc_lsa_iov_set_prio,
	0, MAX_SET_LSA_PRIO_LEN, MAX_SET_LSA_PRIO_LEN, 0, 0
	},
	{WL_LSA_CMD_STATS, BCM_IOV_CMD_FLAG_NONE,
	0, BCM_XTLV_OPTION_ALIGN32, NULL,
	wlc_lsa_iov_get_lsa_stats, NULL,
	0, 0, 0, MIN_GET_LSA_STATS_LEN, MAX_GET_LSA_STATS_LEN
	},
	{WL_LSA_CMD_TXTHRTLE_AMPDU_DUR, BCM_IOV_CMD_FLAG_NONE,
	0, BCM_XTLV_OPTION_ALIGN32, NULL,
	wlc_lsa_iov_get_txthrtle_ampdu_dur, wlc_lsa_iov_set_txthrtle_ampdu_dur,
	0, MIN_SET_ENABLE_LEN, MAX_SET_ENABLE_LEN, 0, 0
	},
	{WL_LSA_CMD_STA_ADMIT_CNT_TRSH, BCM_IOV_CMD_FLAG_NONE,
	0, BCM_XTLV_OPTION_ALIGN32, NULL,
	wlc_lsa_iov_get_sta_admit_cnt_trsh, wlc_lsa_iov_set_sta_admit_cnt_trsh,
	0, MAX_SET_LSA_STA_ADM_TRSH, MAX_SET_LSA_STA_ADM_TRSH, 0, 0
	},
	{WL_LSA_CMD_LOGLEVEL, BCM_IOV_CMD_FLAG_NONE,
	0, BCM_XTLV_OPTION_ALIGN32, NULL,
	wlc_lsa_iov_get_loglevel, wlc_lsa_iov_set_loglevel,
	0, MIN_SET_LSA_LOGLEVEL_LEN, MAX_SET_LSA_LOGLEVEL_LEN, 0, 0
	}
};

#define SUBCMD_TBL_SZ(_cmd_tbl)  (sizeof(_cmd_tbl)/sizeof(*_cmd_tbl))

static void
lsa_update_bmac_txthrottle(wlc_lsa_info_t *lsa_info)
{
	uint32 txop;
	uint32 thrtle_to;

	/* Read TXthrottle params from bmac */
	wlc_bmac_read_txthrottle(lsa_info->wlc->hw, &txop, &thrtle_to);

	/* TXthrottle params was not updated to bmac, update it */
	if (!(txop && thrtle_to)) {
		wlc_bmac_txthrottle_update(lsa_info->wlc->hw,
			LSA_TXOP_DURATION(lsa_info), LSA_TXTHROTLE_TIMEOUT(lsa_info));
	}
}

static void
lsa_set_default_params_config(wlc_lsa_info_t *lsa_info)
{
	ulmu_chanim_opt_t default_chanim_opt;

	/* Setting TPUT, PPS, and PKTLEN threshold params  */
	LSA_TPUT_THRESH(lsa_info) = LSAD_TPUT_THRESHOLD;
	LSA_PPS_THRESH(lsa_info) = LSAD_PPS_THRESHOLD;
	LSA_PKT_LEN_THRESH(lsa_info) = LSAD_PKT_LEN_THRESHOLD;

	/* Setting TX Throttle params */
	LSA_TXOP_DURATION(lsa_info) = LSAD_TXOP_DURATION;
	LSA_TXTHROTLE_TIMEOUT(lsa_info) = LSAD_TXTHROTLE_TIMEOUT;

	lsa_info->cur_mode = LSA_MODE_PERF;

	lsa_info->minulovr_active = FALSE;
	lsa_info->txthrtle_ampdu_dur = LSA_ENABLE_DEF_TXTHROTTLE_AMPDU_DUR;
	lsa_info->sta_admit_trsh.dllia_stacnt_trsh = LSA_DLLIA_NUM_STAS_TRSH;
	lsa_info->sta_admit_trsh.ullsa_stacnt_trsh = LSA_ULLSA_NUM_STAS_TRSH;
	lsa_info->llapi_configured_cnt = 0;
	lsa_info->ext_boff = LSA_EXTRA_BACKOFF_SLOTS;
	/* Default - Initialize to null */
	LIA_CLR_ACTIVE(lsa_info, DL);

	default_chanim_opt.data = 0;
	default_chanim_opt.config.enable = ULMU_CHANIM_ENABLE;
	default_chanim_opt.config.chanim_admit = 1;
	default_chanim_opt.config.busy_control_high = ULMU_CHANIM_BUSY_TOTAL;
	default_chanim_opt.config.busy_control_low = ULMU_CHANIM_BUSY_TOTAL;
	default_chanim_opt.config.allow_ppsovr = 1;
	wlc_ulmu_chanim_config(lsa_info->wlc->ulmu, &default_chanim_opt);

	/* Update timedtrig config */
	wlc_ulmu_timedtrig_set(lsa_info->wlc->ulmu, (1 << AC_VI), (1 << AC_VI));
	wlc_ulmu_timedtrig_set(lsa_info->wlc->ulmu, (1 << AC_VO), (1 << AC_VO));

	return;
}

/* Convert the tput rate from Kbps to Mbps */
static char *lsa_dump_tput_rate(char *s, uint32 kbits, int size)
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

static void
lsa_set_dllsa(wlc_lsa_info_t *lsa_info, lsa_scb_cubby_t *scb_lsa, uint8 tid)
{
	/* Set DLLSA TID and count, if not set */
	if (LSA_GET_DLLSA_TID(scb_lsa, tid)) {
		return;
	}

	/* Increment DLLSA count */
	lsa_info->dl_lsa_cnt++;

	/* set DLLSA TID */
	scb_lsa->dllsa |= (1 << tid);
}

#if defined(WL_MU_TX)
static void
lsa_set_ullsa(wlc_lsa_info_t *lsa_info, lsa_scb_cubby_t *scb_lsa, uint8 tid)
{
#ifdef WL_MLO
	bool mlo_sta = FALSE;

	if (SCB_MLO_CAP(scb_lsa->scb)) {
		mlo_sta = TRUE;
	}
#endif /* WL_MLO */

	/* Set ULLSA TID and count, if not set */
	if (LSA_GET_ULLSA_TID(scb_lsa, tid)) {
		return;
	}

	/* Increment ULLSA count */
	lsa_info->ul_lsa_cnt++;

	/* set ULLSA TID */
	scb_lsa->ullsa |= (1 << tid);
	/* Based on STA capable, Increment UL LSA STA count only if tid bits set count is 1 */
	if (WLC_BITSCNT(scb_lsa->ullsa) == 1) {
#ifdef WL_MLO
		if (mlo_sta) {
			lsa_info->mlo_ullsa_stacnt++;
		} else
#endif /* WL_MLO */
		{
			lsa_info->ullsa_stacnt++;
		}
	}

	return;
}
#endif /* WL_MU_TX */

static void
lsa_clear_dllsa(wlc_lsa_info_t *lsa_info, lsa_scb_cubby_t *scb_lsa, uint8 tid)
{

	/* Clear DLLSA TID and count, if set */
	if (!LSA_GET_DLLSA_TID(scb_lsa, tid)) {
		return;
	}

	/* Decrement DLLSA count */
	if (lsa_info->dl_lsa_cnt) {
		lsa_info->dl_lsa_cnt--;
	} else {
		WL_ERROR(("wl%d: %s: invalid dllsa count:%d, assert\n",
			lsa_info->wlc->pub->unit, __FUNCTION__, lsa_info->dl_lsa_cnt));
		ASSERT(0);
	}

	/* clear DLLSA TID */
	scb_lsa->dllsa &= ~(1 << tid);

	return;
}

static void
lsa_clear_ullsa(wlc_lsa_info_t *lsa_info, lsa_scb_cubby_t *scb_lsa, uint8 tid)
{
#ifdef WL_MLO
	bool mlo_sta = FALSE;

	if (SCB_MLO_CAP(scb_lsa->scb)) {
		mlo_sta = TRUE;
	}
#endif /* WL_MLO */

	/* Clear ULLSA TID and count, if set */
	if (!LSA_GET_ULLSA_TID(scb_lsa, tid)) {
		return;
	}

	/* Decrement ULLSA count */
	if (lsa_info->ul_lsa_cnt) {
		lsa_info->ul_lsa_cnt--;
	} else {
		WL_ERROR(("wl%d: %s: invalid ullsa count:%d, assert\n",
			lsa_info->wlc->pub->unit, __FUNCTION__, lsa_info->ul_lsa_cnt));
		ASSERT(0);
	}

	/* clear ULLSA TID */
	scb_lsa->ullsa &= ~(1 << tid);
	/* Based on STA capable, Decrement ullsa sta count if bits set in tid bitmap is 0 */
	if (!WLC_BITSCNT(scb_lsa->ullsa)) {
#ifdef WL_MLO
		if (mlo_sta) {
			lsa_info->mlo_ullsa_stacnt--;
		} else
#endif /* WL_MLO */
		{
			lsa_info->ullsa_stacnt--;
		}
	}

	return;
}

static ll_api_params_t **
lsa_get_llparams(lsa_scb_cubby_t *scb_lsa, ll_api_dir_t dir, ll_api_srcid_t src_id)
{
	ll_api_params_t **ll_params = NULL;

	ASSERT((dir == LSA_DL) || (dir == LSA_UL));
	ASSERT((src_id == LL_API_HOST) || (src_id == LL_API_ASR));

	if (dir == LSA_DL) {
		if (src_id == LL_API_HOST) {
			ll_params = &scb_lsa->ll_add_dl[0];
		} else if (src_id == LL_API_ASR) {
			ll_params = &scb_lsa->ll_asr_dl[0];
		}
	} else if (dir == LSA_UL) {
		if (src_id == LL_API_HOST) {
			ll_params = &scb_lsa->ll_add_ul[0];
		} else if (src_id == LL_API_ASR) {
			ll_params = &scb_lsa->ll_asr_ul[0];
		}
	}

	ASSERT(ll_params != NULL);

	return ll_params;
}

static void
lsa_config_tid(lsa_scb_cubby_t *scb_lsa, ll_api_dir_t dir, lsa_type_t type,
	uint8 tid, bool set, bool setpair)
{
	uint8 tid_pair[] = {0, 0, 0, 0, 5, 4, 7, 6};

	if (type == LL_AC && setpair) {
		lsa_config_tid(scb_lsa, dir, type, tid_pair[tid], set, FALSE);
	}

	if ((dir == LSA_DL) || (dir == LSA_NO_DIR)) {
		if (set) {
			scb_lsa->config_tid_dl[type] |= (1 << tid);
		} else {
			scb_lsa->config_tid_dl[type] &= ~(1 << tid);
		}
	}
	if ((dir == LSA_UL) || (dir == LSA_NO_DIR)) {
		if (set) {
			scb_lsa->config_tid_ul[type] |= (1 << tid);
		} else {
			scb_lsa->config_tid_ul[type] &= ~(1 << tid);
		}
	}
}

static bool
_is_lsa_flow_allowed(lsa_scb_cubby_t *scb_lsa, lsa_type_t type, ll_api_dir_t dir,
	lsa_trf_stats_t *stats, uint8 tid)
{
	lsa_traffic_map_t active_tid; /* active tid for this type */
	bool ret = FALSE;

	if ((type != LL_API) && (type != LL_ASR) && (type != LL_AC)) {
		return FALSE;
	}

	if (dir == LSA_DL) {
		active_tid = DL_TRAFFIC_ACTIVE(scb_lsa, type, stats);
	} else {
		active_tid = UL_TRAFFIC_ACTIVE(scb_lsa, type, stats);
	}

#if (LSA_MTID_ACTIVE == 0)
	if (active_tid & (1 << tid)) {
		lsa_traffic_map_t msb_tid = active_tid & ~((1 << tid) - 1);
		ret = (WLC_BITSCNT(msb_tid) == 1);
	}
#else
	if (active_tid & (1 << tid)) {
		ret = TRUE;
	}
#endif /* LSA_MTID_ACTIVE */

	return ret;
}

/* Check and display which feature flag as got admitted */
static char *lsa_dump_feature_admission(char *s, struct scb *scb, ll_api_dir_t dir, int size)
{
	if (dir == LSA_DL) {
		snprintf(s, size, "%s%s%s%s",
			SCB_VHT_DLMIMO_ADM(scb) ? " vhtmu" : "",
			SCB_HE_DLMIMO_ADM(scb) ? " hemmu" : "",
			SCB_DLOFDMA_ADM(scb) ? " ofdma" : "",
			SCB_EHT_DLMIMO_ADM(scb) ? " ehtmmu" : "");
	} else {
		/* For UL case */
		snprintf(s, size, "%s%s%s%s",
			SCB_HE_ULOFDMA_ADM(scb) ? " ofdma(he)" : "",
			SCB_HE_ULMMU_ADM(scb) ? " mmu(he)" : "",
			SCB_EHT_ULOFDMA_ADM(scb) ? " ofdma(eht)" : "",
			SCB_EHT_ULMMU_ADM(scb) ? " mmu(eht)" : "");
	}

	return s;
}

/* Returns TRUE if at least one LLAPI/LLASR flow is currently configured. */
bool
wlc_lsa_is_llapi_configured(wlc_lsa_info_t *lsa_info)
{
	return (lsa_info->llapi_configured_cnt > 0);
}

/* Check DL & UL LSA flow TID's are active! */
bool
wlc_lsa_flow_active_tids(wlc_lsa_info_t *lsa_info, struct scb *scb, ll_api_dir_t dir)
{
	bool ret = FALSE;
	lsa_scb_cubby_t *scb_lsa;

	if (!SCB_ASSOCIATED(scb)) {
		return ret;
	}

	scb_lsa = SCB_LSA_CUBBY(lsa_info, scb);

	/* Based on the direction(DL/UL), return TID flow is active or not */
	if (dir == LSA_DL) {
		ret = ((scb_lsa)->dllsa);
	} else if (dir == LSA_UL) {
		ret = ((scb_lsa)->ullsa);
	} else {
		ret = (((scb_lsa)->dllsa) | ((scb_lsa)->ullsa));
	}

	return ret;
}

static int
lsa_dump_ex(wlc_lsa_info_t *lsa_info, lsa_scb_cubby_t *scb_lsa, struct bcmstrbuf *dl_buf,
	struct bcmstrbuf *ul_buf, bool *display_dl_header, bool *display_ul_header)
{
	wlc_info_t *wlc = lsa_info->wlc;
	struct scb *scb;
	lsa_trf_stats_t *trf_stats = lsa_info->trf_stats;
	uint8 tid;
#ifdef WLTAF
	taf_traffic_stats_t *dl_stats, *ul_stats;
#else
	lsa_traffic_stats_t *dl_stats, *ul_stats;
#endif /* WLTAF */
	char tput[LSA_DUMP_STRING_LEN];
	char feature[30];
	lsa_type_t type;
	bool aap_allow = FALSE;

	scb = scb_lsa->scb;

	if (!SCB_ASSOCIATED(scb)) {
		return BCME_OK;
	}

	/* Allocate the memory for txstore stats struct- only once per scb */
	if (scb_lsa->txstore == NULL) {
		scb_lsa->txstore = (lsa_txstore_stats_t *) MALLOCZ(wlc->pub->osh,
			sizeof(lsa_txstore_stats_t));
		if (scb_lsa->txstore == NULL) {
			WL_ERROR(("wl%d: %s: MALLOC failed, malloced %d bytes\n",
				wlc->pub->unit, __FUNCTION__, MALLOCED(wlc->osh)));
			return BCME_ERROR;
		}
	}

	/* Allocate the memory for rxstore stats struct- only once per scb */
	if (scb_lsa->rxstore == NULL) {
		scb_lsa->rxstore = (lsa_rxstore_stats_t *) MALLOCZ(wlc->pub->osh,
			sizeof(lsa_rxstore_stats_t));
		if (scb_lsa->rxstore == NULL) {
			WL_ERROR(("wl%d: %s: MALLOC failed, malloced %d bytes\n",
				wlc->pub->unit, __FUNCTION__, MALLOCED(wlc->osh)));
			return BCME_OK;
		}
	}

	lsa_update_stats_source(lsa_info, scb_lsa, trf_stats);
#ifdef WL_MLO
	if (SCB_MLO_CAP(scb) && !WLC_IS_MLC_MAIN(wlc)) {
		aap_allow = TRUE;
	}
#endif /* WL_MLO */

	/* Based on the active traffic stats update the DL TID, if avaialble */
	for (tid = 0; tid < NUMPRIO; tid++) {
		if (!(trf_stats->tid_active_dl & (1 << tid))) {
			continue;
		}

		/* Ignore AC_BK TID's traffic flow */
		if (LSA_AC_BK_TID_MATCHED(tid)) {
			continue;
		}

		dl_stats = &trf_stats->dl_stats[tid];

		type = LSA_GET_DLLSA_TID(scb_lsa, tid) ? trf_stats->src_type : LL_NA;

		if (*display_dl_header) {
			bcm_bprintf(dl_buf, "--------------\n");
			bcm_bprintf(dl_buf, "STA_MAC:(DL STATS)             TID,"
				"   rel npkts/s,   rel tput/s,  dllsa, ll_src_id, "
				"txthrtl: count (hpp_only),  PS_AVG(ms),  "
				"PS_MAX(ms),  ADMITTED\n");
			*display_dl_header = FALSE;
		}

		bcm_bprintf(dl_buf, MACF "%s [%s", LSA_ETHERC(scb_lsa),
			LSA_RSB(scb_lsa) ? "-R" : "  ",
			(SCB_IS_MLO(scb) ? (aap_allow ? "A" : "M") : "L"));

		bcm_bprintf(dl_buf, "(");

		if (SCB_MLO_CAP(scb)) {
#ifdef WL_MLO
			uint8 linkid;
			for (linkid = 0; linkid < WLC_MAX_MLO_LINKS; linkid++) {
				bcm_bprintf(dl_buf, "%s%d", linkid ? " ": "",
				wlc_mlo_is_link_supported_by_scb(wlc, scb, linkid));
			}
#endif /* WL_MLO */
		} else {
			bcm_bprintf(dl_buf, "- - -");
		}
		bcm_bprintf(dl_buf, ")]");

		bcm_bprintf(dl_buf, "%6u %11u(%1u) %13s", tid, dl_stats->dl.per_second.npkts,
			LSA_GET_TID_LOWPPS_THRESH_COUNT(scb_lsa->lsa_toggle_count, tid,
			LSA_DL), lsa_dump_tput_rate(tput,
			dl_stats->dl.per_second.Kbits, sizeof(tput)));

		bcm_bprintf(dl_buf, "%8s %10s %8s: ",
			(LSA_GET_DLLSA_TID(scb_lsa, tid) ? "set" : "unset"),
			lsa_type_str[type + 1], (LSA_GET_TXTHRTLELSA_TID(scb_lsa, tid) ?
			"set" : "unset"));

		bzero(dl_stats, sizeof(*dl_stats));
		/* Get the HPP and TXThrottle counters */
#ifdef WLTAF
		dl_stats->kind = TAF_TRAFFIC_STATS_HP;
		dl_stats->instance = 0;
		dl_stats->inc_rsb_stats = FALSE;
		wlc_taf_traffic_stats(wlc->taf_handle, SCB_FLOWID(scb_lsa->scb),
			tid, dl_stats);
#else
		dl_stats->hp.txthrtl_cnt = 0;
		dl_stats->hp.only_cnt = 0;
#endif /* WLTAF */

		bcm_bprintf(dl_buf, "%5u (%8u)",
			dl_stats->hp.txthrtl_cnt, dl_stats->hp.only_cnt);

#ifdef WL_PS_STATS_MIN
		if (SCB_PS_STATS(scb)) {
			bcm_bprintf(dl_buf, "%13u %12u", ((SCB_PS_STATS(scb))->ps_on_cnt ?
				((SCB_PS_STATS(scb))->ps_tottime /
				(SCB_PS_STATS(scb))->ps_on_cnt) : 0),
				(SCB_PS_STATS(scb))->ps_maxtime);
		} else {
			if (LSA_GET_DLLSA_TID(scb_lsa, tid)) {
				/* LSA STA, First time allocate the memory */
				wlc_lsa_scb_pstime_stats(lsa_info, scb->ea, TRUE);
			}
			bcm_bprintf(dl_buf, "%13s %12s", "-", "-");
		}
#else
		bcm_bprintf(dl_buf, "%13s %12s", "-", "-");
#endif /* WL_PS_STATS_MIN */

		bcm_bprintf(dl_buf, " %10s\n",
			lsa_dump_feature_admission(feature, scb, LSA_DL, sizeof(feature)));
	}

	/* Based on the active traffic stats update the UL TID, if avaialble */
	for (tid = 0; tid < NUMPRIO; tid++) {
		lsa_type_t src_param = LL_NA;

		if (!(trf_stats->tid_active_ul & (1 << tid))) {
			continue;
		}

		/* Ignore AC_BK TID's traffic flow */
		if (LSA_AC_BK_TID_MATCHED(tid)) {
			continue;
		}

		ul_stats = &trf_stats->ul_stats[tid];

		type = LSA_GET_ULLSA_TID(scb_lsa, tid) ? trf_stats->src_type : LL_NA;

		if (LSA_GET_ULMU_TID(scb_lsa, tid)) {
			src_param = scb_lsa->src_llparms[tid];
		}

		if (*display_ul_header) {
			bcm_bprintf(ul_buf, "--------------\n");
			bcm_bprintf(ul_buf, "STA_MAC:(UL STATS)             TID, "
			"  rx pkts/s,    rx tput/s,    ullsa, ll_src_id,   ulmu,"
			"  PPSOVR,  ll_params,  PS_AVG(ms),  PS_MAX(ms),  ADMITTED\n");
			*display_ul_header = FALSE;
		}

		bcm_bprintf(ul_buf, MACF " [%s",
			LSA_ETHERC(scb_lsa),
			(SCB_IS_MLO(scb) ? (aap_allow ? "A" : "M") : "L"));

		bcm_bprintf(ul_buf, "(");

		if (SCB_MLO_CAP(scb)) {
#ifdef WL_MLO
			uint8 linkid;
			for (linkid = 0; linkid < WLC_MAX_MLO_LINKS; linkid++) {
				bcm_bprintf(ul_buf, "%s%d", linkid ? " " : "",
				wlc_mlo_is_link_supported_by_scb(wlc, scb, linkid));
			}
#endif /* WL_MLO */
		} else {
			bcm_bprintf(ul_buf, "- - -");
		}
		bcm_bprintf(ul_buf, ")]");
		bcm_bprintf(ul_buf, "%6u %9u(%1u) %13s %9s %10s %7s %8s %11s",
			tid, ul_stats->rx.mon.ppkts,
			LSA_GET_TID_LOWPPS_THRESH_COUNT(scb_lsa->lsa_toggle_count, tid,
			LSA_UL), lsa_dump_tput_rate(tput, ul_stats->rx.mon.Kbits,
			sizeof(tput)), (LSA_GET_ULLSA_TID(scb_lsa, tid) ? "set" : "unset"),
			lsa_type_str[type + 1],
			(LSA_GET_ULMU_TID(scb_lsa, tid) ? "set" : "unset"),
			wlc_ulmu_get_pps_override(wlc->ulmu, scb) ? "ON" : "OFF",
			lsa_type_str[src_param + 1]);

#ifdef WL_PS_STATS_MIN
		if (SCB_PS_STATS(scb)) {
			bcm_bprintf(ul_buf, " %12u %12u", ((SCB_PS_STATS(scb))->ps_on_cnt ?
				((SCB_PS_STATS(scb))->ps_tottime /
				(SCB_PS_STATS(scb))->ps_on_cnt) : 0),
				(SCB_PS_STATS(scb))->ps_maxtime);
		} else {
			if (LSA_GET_ULLSA_TID(scb_lsa, tid)) {
				/* LSA STA, First time allocate the memory */
				wlc_lsa_scb_pstime_stats(lsa_info, scb->ea, TRUE);
			}
			bcm_bprintf(ul_buf, " %12s %12s", "-", "-");
		}
#else
		bcm_bprintf(ul_buf, " %12s %12s", "-", "-");
#endif /* WL_PS_STATS_MIN */

		bcm_bprintf(ul_buf, " %10s\n",
			lsa_dump_feature_admission(feature, scb, LSA_UL, sizeof(feature)));
	}

	return BCME_OK;
}

static void
lsa_dump(wlc_lsa_info_t *lsa_info, struct bcmstrbuf *b)
{
	wlc_info_t *wlc = lsa_info->wlc;
	lsa_scb_cubby_t *scb_lsa = NULL;
	struct scb_iter scbiter;
	wl_chanim_stats_t *ch_stats;
	struct scb *scb;
	uint8 busy_state, rxbusy_state, rxbusy_inbss_state;
	struct bcmstrbuf dl_buf;
	struct bcmstrbuf ul_buf;
	char chanspec_string[CHANSPEC_STR_LEN];
	bool display_dl_header = TRUE, display_ul_header = TRUE;
	int buf_size;
	int i;

	/* LSA OPT flag zero - return */
	if (!lsa_info->options)	{
		bcm_bprintf(b, "LSA Opt flag DISABLED - options: 0x%x\n", lsa_info->options);
		return;
	}

	bcm_binit(&dl_buf, NULL, 0);
	bcm_binit(&ul_buf, NULL, 0);

	bcm_bprintf(b, "LSA Opt ENABLED options: 0x%x\n", lsa_info->options);

	for (i = 0; i < LSA_OPT_FLAGS_END; i++) {
		if (LSA_OPT_DISPLAY(lsa_info, i)) {
			bcm_bprintf(b, "  %10s => Enabled\n", lsa_opt_flags_names[i]);
		}
	}

	bcm_bprintf(b, "\n");
	if (LSA_OPT(lsa_info, LSA_DETECT)) {
		if (LSA_OPT(lsa_info, LSA_METHOD_HPP)) {
			bcm_bprintf(b, "tput kbps: \t%u,  pps: \t%u,  pkt length:  \t%u\n",
				LSA_TPUT_THRESH(lsa_info), LSA_PPS_THRESH(lsa_info),
				LSA_PKT_LEN_THRESH(lsa_info));
		}

		if (LSA_OPT(lsa_info, LSA_METHOD_TXTHRTL)) {
			uint32 txop;
			uint32 thrtle_to;

			wlc_bmac_read_txthrottle(wlc->hw, &txop, &thrtle_to);

			bcm_bprintf(b, "txop           %8u,  thrtle_to      %8u\n"
				"shm txop       %8u,  shm thrtle_to  %8u\n\n",
				LSA_TXOP_DURATION(lsa_info), LSA_TXTHROTLE_TIMEOUT(lsa_info),
				txop, thrtle_to);
		}
	}

	bcm_bprintf(b, "MINULOVR: %stive\n", lsa_info->minulovr_active ? "Ac" : "Inac");
	bcm_bprintf(b, "DL LIA: %stive, STA-MAC:"MACF"\n\n", ((LIA_ACTIVE(lsa_info, DL)) ?
		"Ac" : "Inac"), ETHER_TO_MACF(lsa_info->lia_active[DL].ea));

	if (LSA_OPT(lsa_info, LSA_METHOD_LOWLAT)) {
		bcm_bprintf(b, "Current TAF mode: %s mode\n",
			lsa_info->cur_mode ? "low latency": "perf");
	}

	bcm_bprintf(b, "LSA DETECT AC_VO FLOW: %s\n",
		(LSA_OPT(lsa_info, LSA_DETECT_AC_VO) ? "Any Flow": (LSA_OPT(lsa_info, LSA_DETECT) ?
		"Use Threshold" : "Disabled")));
	bcm_bprintf(b, "LSA DETECT AC_VI FLOW: %s\n",
		(LSA_OPT(lsa_info, LSA_DETECT_AC_VI) ? "Any Flow": (LSA_OPT(lsa_info, LSA_DETECT) ?
		"Use Threshold" : "Disabled")));
	bcm_bprintf(b, "LSA DETECT AC_BE FLOW: %s\n",
		(LSA_OPT(lsa_info, LSA_DETECT) ? (LSA_OPT(lsa_info, LSA_DETECT_AC_BE) ?
		"Use Threshold": "Disabled") : "Disabled"));
	bcm_bprintf(b, "\nActive LSA counts: (DL: %d, UL: %d)", lsa_info->dl_lsa_cnt,
		lsa_info->ul_lsa_cnt);
	bcm_bprintf(b, "\nActive DL LIA STA cnts: %u, UL LSA STA cnts: Total:%u(L:%u, M:%u)\n",
		lsa_info->dllia_stacnt, (lsa_info->ullsa_stacnt + lsa_info->mlo_ullsa_stacnt),
		lsa_info->ullsa_stacnt, lsa_info->mlo_ullsa_stacnt);
	bcm_bprintf(b, "LLAPI/LLASR configured count:%u\n", lsa_info->llapi_configured_cnt);

#ifdef WL_MLO
	if (wlc->primary_bsscfg) {
		bcm_bprintf(b, "\nPrimary cfg linkid: %d  ", WLC_LINKID(wlc));
	}
	if (wlc->main_ap_bsscfg) {
		bcm_bprintf(b, "AP cfg linkid: %d\n", WLC_LINKID(wlc));
	}
#endif

	bcm_bprintf(b, "LSA Tafmode count:%u\n", lsa_info->debug.lsa_tafmode_cnt);
	bcm_bprintf(b, "LSA MinULOver count:%u\n", lsa_info->debug.lsa_minul_cnt);
	bcm_bprintf(b, "LSA ext_boff_shm:%u\n", lsa_info->ext_boff_shm);

	wlc_ulmu_chanim_query(lsa_info->wlc->ulmu, &busy_state, &rxbusy_state,
		&rxbusy_inbss_state, &ch_stats);
	bcm_bprintf(b, "\nCHANIM STATS:\n");
	bcm_bprintf(b, "  chspec:%s tx:%d inbss:%d obss:%d nocat:%d nopkt:%d busy_state:%d "
		"rxbusy_state:%d rxbusy_inbss_state:%d\n",
		wf_chspec_ntoa(ltoh16(ch_stats->stats[0].chanspec), chanspec_string),
		ch_stats->stats[0].ccastats[CCASTATS_TXDUR],
		ch_stats->stats[0].ccastats[CCASTATS_INBSS],
		ch_stats->stats[0].ccastats[CCASTATS_OBSS],
		ch_stats->stats[0].ccastats[CCASTATS_NOCTG],
		ch_stats->stats[0].ccastats[CCASTATS_NOPKT],
		busy_state, rxbusy_state, rxbusy_inbss_state);

	buf_size = b->size / 2;

	/* Allocate the memory for DL and UL display stats */
	dl_buf.buf = MALLOCZ(wlc->pub->osh, buf_size);
	if (!dl_buf.buf) {
		WL_ERROR(("wl%d: %s: MALLOC failed, malloced %d bytes\n",
			wlc->pub->unit, __FUNCTION__, MALLOCED(wlc->osh)));
		goto fail;
	}
	bcm_binit(&dl_buf, dl_buf.buf, buf_size);

	ul_buf.buf = MALLOCZ(wlc->pub->osh, buf_size);
	if (!ul_buf.buf) {
		WL_ERROR(("wl%d: %s: MALLOC failed, malloced %d bytes\n",
			wlc->pub->unit, __FUNCTION__, MALLOCED(wlc->osh)));
		goto fail;
	}
	bcm_binit(&ul_buf, ul_buf.buf, buf_size);

	FOREACHSCB(wlc->scbstate, &scbiter, scb) {
		scb_lsa = SCB_LSA_CUBBY(lsa_info, scb);
		if (lsa_dump_ex(lsa_info, scb_lsa, &dl_buf, &ul_buf, &display_dl_header,
			&display_ul_header) != BCME_OK) {
			goto fail;
		}
#ifdef WDS_FREXP
		if (SCB_WDS(scb)) {
			wds_rsb_t* rsb = NULL;
			rsb = wlc_wds_rsb_lkp(scb);
			while (rsb) {
				scb_lsa = RSB_LSA_CUBBY(rsb);
				if (scb_lsa && lsa_dump_ex(lsa_info, scb_lsa, &dl_buf, &ul_buf,
					&display_dl_header, &display_ul_header) != BCME_OK) {
					goto fail;
				}
				rsb = rsb->next;
			}
		}
#endif /* WDS_FREXP */
	}

	/* DL stats prints */
	bcm_bprintf(b, "%s", dl_buf.origbuf);

	/* UL stats prints */
	bcm_bprintf(b, "%s", ul_buf.origbuf);
	bcm_bprintf(b, "--------------\n");

fail:
	if (dl_buf.buf) {
		MFREE(wlc->pub->osh, dl_buf.origbuf, buf_size);
	}
	if (ul_buf.buf) {
		MFREE(wlc->pub->osh, ul_buf.origbuf, buf_size);
	}
}

#ifdef WL_MLO
static int
wlc_lsa_fwd_iovar_to_aux(wlc_info_t *wlc, void *params, uint plen, struct wlc_if *wlcif)
{
	wlc_bsscfg_t *bsscfg = wlc_bsscfg_find_by_wlcif(wlc, wlcif);
	int ret = BCME_OK;

	ASSERT(WLC_IS_MLC_MAIN(wlc));

	ret = wlc_mlo_fwd_iovar_to_aux(wlc, bsscfg, "lsa", params, plen, -1);
	if (ret != BCME_OK) {
		WL_ERROR(("%s: MAP to AAP iovar MAPPING failed err:%d\n",
			__FUNCTION__, ret));
	}

	return ret;
}

static int
wlc_lsa_mlo_sync(wlc_info_t *wlc, void *params, uint plen, struct wlc_if *wlcif)
{
	bcm_iov_buf_t *iov_buf = params;
	const struct ether_addr *mac = NULL;
	struct scb *scb = NULL;
	wlc_bsscfg_t *bsscfg;

	/* mlo sync required only in MAP */
	if (WLC_IS_MLC_MAIN(wlc) == FALSE) {
		return BCME_OK;
	}

	/* version check */
	if (iov_buf->version != WL_LSA_IOV_VERSION) {
		WL_ERROR(("wl%d: %s: LSA iovar version mismatch. expected: %d received: %d\n",
			wlc->pub->unit, __FUNCTION__, WL_LSA_IOV_VERSION, iov_buf->version));
		return BCME_ERROR;
	}

	if ((iov_buf->id != WL_LSA_CMD_LSA_ADD) &&
		(iov_buf->id != WL_LSA_CMD_LSA_DEL)) {
		/* sync all lsa commands except ADD and DEL */
		return wlc_lsa_fwd_iovar_to_aux(wlc, params, plen, wlcif);
	}

	/* MAC address is mandatory in lsa ADD and DEL */
	mac = (const struct ether_addr *)
		bcm_get_data_from_xtlv_buf((const uint8*)iov_buf->data,
		iov_buf->len, WL_LSA_XTLV_STA_MAC, NULL, BCM_XTLV_OPTION_ALIGN32);
	if (mac == NULL) {
		WL_ERROR(("wl%d: %s: unpacking xtlv failed for mac addr\n", wlc->pub->unit,
			__FUNCTION__));
		return BCME_ERROR;
	}

	if (ETHER_ISMULTI(mac)) {
		if (ETHER_ISBCAST(mac) &&
			(iov_buf->id == WL_LSA_CMD_LSA_DEL)) {
			return wlc_lsa_fwd_iovar_to_aux(wlc, params, plen, wlcif);
		}
		/* bcmc address not supported for WL_LSA_CMD_LSA_ADD */
		return BCME_ERROR;
	}

	LSA_INFO(("wl%d: %s: Find SCB for mac addr: "MACF"\n", wlc->pub->unit,
		__FUNCTION__, CONST_ETHERP_TO_MACF(mac)));
	scb = wlc_scbapfind(wlc, mac);

#ifdef WDS_FREXP
	if (!scb) {
		wds_rsb_t *rsb = NULL;

		rsb = wlc_wds_rsb_lkup_by_mac(wlc, mac);
		if (rsb) {
			scb = rsb->d_scb;
#ifdef WLTAB
			/* lsa iovar dup is required for RSBs when TAB enabled and SCB MLO cap */
			/* WLTAB implies WLTAF, so TAF_TAB_ENABLED is available */
			if (!SCB_MLO_CAP(scb) || !TAF_TAB_ENABLED(wlc->pub))
#else
			if (TRUE)
#endif /* WLTAB */
			{
				return BCME_OK;

			}
		}
	}
#endif /* WDS_FREXP */

	if (!scb) {
		WL_ERROR(("wl%d: %s: SCB not found for mac addr: "MACF"\n", wlc->pub->unit,
		__FUNCTION__, CONST_ETHERP_TO_MACF(mac)));
		return BCME_ERROR;
	}

	if (!SCB_MLO_CAP(scb))
		return BCME_OK;

	bsscfg = wlc_bsscfg_find_by_wlcif(wlc, wlcif);
	return wlc_mlo_scb_dup_iovar(wlc, bsscfg, scb, "lsa", params, plen);
}
#endif /* WL_MLO */

static int
wlc_lsa_doiovar(void *handle, uint32 actionid, void *params, uint plen, void *arg,
	uint alen, uint vsize, struct wlc_if *wlcif)
{
	wlc_lsa_info_t *lsa_info = (wlc_lsa_info_t *)handle;
#ifdef WL_MLO
	wlc_info_t *wlc = lsa_info->wlc;
#endif /* WL_MLO */
	int err = BCME_OK;
	int32 int_val = 0;

	if (plen >= (int)sizeof(int_val)) {
		bcopy(params, &int_val, sizeof(int_val));
	}

	switch (actionid) {
		case IOV_GVAL(IOV_LSA_DEFINE):
		case IOV_SVAL(IOV_LSA_DEFINE):
		{
#ifdef WL_MLO
			/* In set iovar case, MAP should update to all AAPs.
			 * lsa iovar is synced to AAP before applying localy because
			 * lsa_add_ullsa_timedtrig_params() on AAP will fail -
			 * if llapi is not synced to AAP
			 */
			if (IOV_ISSET(actionid)) {
				err = wlc_lsa_mlo_sync(wlc, params, plen, wlcif);
				if (err != BCME_OK) {
					WL_ERROR(("%s: LSA IOVAR failed :%d\n", __FUNCTION__, err));
					return err;
				}
			}
#endif /* WL_MLO */
			err = bcm_iov_doiovar(lsa_info->iov_parse_ctx, actionid,
				params, plen, arg, alen, vsize, wlcif);
			break;
		}
		case IOV_GVAL(IOV_LSA_EXT_BOFF):
			*((int32 *)arg) = (int32)lsa_info->ext_boff;
			break;
		case IOV_SVAL(IOV_LSA_EXT_BOFF):
			lsa_info->ext_boff = (uint16)int_val;
			break;
		default:
			err = BCME_UNSUPPORTED;
			break;
	}
	return err;
}

/* "wl lsa enable" handler */
static int
wlc_lsa_iov_get_enable(const bcm_iov_cmd_digest_t *dig, const uint8 *ibuf,
	size_t ilen, uint8 *obuf, size_t *olen)
{
	int ret = BCME_OK;
	uint16 xtlv_size = 0;
	wlc_lsa_info_t *lsa_info = (wlc_lsa_info_t *)dig->cmd_ctx;
	uint16 buflen = 0;
	uint8 enable;

	if (!obuf || !*olen) {
		ret = BCME_BADARG;
		goto fail;
	}

	xtlv_size = bcm_xtlv_size_for_data(sizeof(enable),
		BCM_XTLV_OPTION_ALIGN32);
	if (xtlv_size > *olen) {
		WL_ERROR(("wl%d: %s: short buffer length %d expected %u\n",
			lsa_info->wlc->pub->unit, __FUNCTION__, (int)*olen, xtlv_size));
		*olen = 0;
		ret = BCME_BUFTOOSHORT;
		goto fail;
	}
	buflen = *olen;

	enable = (lsa_info->options) ? TRUE : FALSE;
	ret = bcm_pack_xtlv_entry(&obuf, &buflen, WL_LSA_XTLV_ENABLE,
			sizeof(enable), &enable, BCM_XTLV_OPTION_ALIGN32);
	if (ret != BCME_OK) {
		WL_ERROR(("wl%d: %s: packing xtlv failed\n",
			lsa_info->wlc->pub->unit, __FUNCTION__));
		goto fail;
	}
	*olen = *olen - buflen;

fail:
	return ret;
}

/* "wl lsa enable <>" handler */
static int
wlc_lsa_iov_set_enable(const bcm_iov_cmd_digest_t *dig, const uint8 *ibuf,
	size_t ilen, uint8 *obuf, size_t *olen)
{
	int ret = BCME_OK;
	uint16 len;
	uint16 type;
	wlc_lsa_info_t *lsa_info = (wlc_lsa_info_t *)dig->cmd_ctx;
	const bcm_xtlv_t *ptlv = (const bcm_xtlv_t *)ibuf;
	const uint8 *data;
	lsa_scb_cubby_t *scb_lsa;
	struct scb_iter scbiter;
	struct scb *scb;
	uint8 enable;

	if (!ibuf || !ilen) {
		ret = BCME_BADARG;
		goto fail;
	}
	bcm_xtlv_unpack_xtlv(ptlv, &type, &len, &data, BCM_XTLV_OPTION_ALIGN32);

	if (type != WL_LSA_XTLV_ENABLE || !len) {
		WL_ERROR(("wl%d: %s: wrong xtlv: id %d len %d\n",
			lsa_info->wlc->pub->unit, __FUNCTION__, type, len));
		ret = BCME_BADARG;
		goto fail;
	}

	enable = *data;
	if (enable) {
		/* Set the default lsa opt flags */
		lsa_info->options = LSA_OPT_DEFAULTS;
		if (LSA_OPT(lsa_info, LSA_METHOD_TXTHRTL)) {
			lsa_update_bmac_txthrottle(lsa_info);
		}
	} else {
		/* Clear all lsa opt flags in disable case */
		lsa_info->options = 0;
		FOREACHSCB(lsa_info->wlc->scbstate, &scbiter, scb) {
			scb_lsa = SCB_LSA_CUBBY(lsa_info, scb);
			lsa_clear_lsad(lsa_info, scb_lsa, TRUE);
#ifdef WDS_FREXP
			if (SCB_WDS(scb)) {
				wds_rsb_t* rsb = NULL;
				rsb = wlc_wds_rsb_lkp(scb);
				while (rsb) {
					scb_lsa = RSB_LSA_CUBBY(rsb);
					if (scb_lsa) {
						lsa_clear_lsad(lsa_info, scb_lsa, TRUE);
					}
					rsb = rsb->next;
				}
			}
#endif /* WDS_FREXP */
		}
	}

	/* config tid on all stas based on llac options */
	FOREACHSCB(lsa_info->wlc->scbstate, &scbiter, scb) {
		if (!SCB_ASSOCIATED(scb)) {
			continue;
		}
		scb_lsa = SCB_LSA_CUBBY(lsa_info, scb);
		lsa_llac_config_tid(lsa_info, scb_lsa);
#ifdef WDS_FREXP
		if (SCB_WDS(scb)) {
			wds_rsb_t* rsb = NULL;
			rsb = wlc_wds_rsb_lkp(scb);
			while (rsb) {
				scb_lsa = RSB_LSA_CUBBY(rsb);
				if (scb_lsa) {
					lsa_llac_config_tid(lsa_info, scb_lsa);
				}
				rsb = rsb->next;
			}
		}
#endif /* WDS_FREXP */
	}

	/* evaluate the flows based on new config */
	lsa_evaluate_flows(lsa_info);

fail:
	return ret;
}

static int
wlc_lsa_sta_admit_cnt_trsh_cbfn(void *ctx, const uint8 *data, uint16 type, uint16 len)
{
	lsa_sta_admit_info_t *sta_admit_trsh = (lsa_sta_admit_info_t *)ctx;
	if (ctx == NULL || data == NULL) {
		return BCME_BADARG;
	}
	switch (type) {
		case WL_LSA_XTLV_STA_ADM_CNT_DLLIA_TRSH:
			sta_admit_trsh->dllia_stacnt_trsh = *((const uint16 *)data);
			break;
		case WL_LSA_XTLV_STA_ADM_CNT_ULLSA_TRSH:
			sta_admit_trsh->ullsa_stacnt_trsh = *((const uint16 *)data);
			break;
		default:
			WL_ERROR(("%s: Unknown tlv type %u\n", __FUNCTION__, type));
			break;
	}
	return BCME_OK;
}

static int wlc_lsa_iov_set_sta_admit_cnt_trsh(const bcm_iov_cmd_digest_t *dig,
	const uint8 *ibuf, size_t ilen, uint8 *obuf, size_t *olen)
{
	int ret = BCME_OK;
	wlc_lsa_info_t *lsa_info = (wlc_lsa_info_t *)dig->cmd_ctx;

	if (!ibuf || !ilen) {
		ret = BCME_BADARG;
		goto fail;
	}

	memset(&lsa_info->sta_admit_trsh, 0, sizeof(lsa_info->sta_admit_trsh));
	ret = bcm_unpack_xtlv_buf(&lsa_info->sta_admit_trsh, ibuf, ilen,
			BCM_XTLV_OPTION_ALIGN32, wlc_lsa_sta_admit_cnt_trsh_cbfn);
	if (ret != BCME_OK) {
		WL_ERROR(("wl%d: %s: unpacking xtlv buf failed %d\n",
			lsa_info->wlc->pub->unit, __FUNCTION__, ret));
		goto fail;
	}

fail:
	return ret;
}

/* unpack callback for lsa sta cnt admit thresh params */

static int wlc_lsa_iov_get_sta_admit_cnt_trsh(const bcm_iov_cmd_digest_t *dig,
	const uint8 *ibuf, size_t ilen, uint8 *obuf, size_t *olen)
{
	int ret = BCME_OK;
	uint16 xtlv_size = 0;
	wlc_lsa_info_t *lsa_info = (wlc_lsa_info_t *)dig->cmd_ctx;
	uint16 buflen = 0;
	uint16 dllia_stacnt_trsh, ullsa_stacnt_trsh;

	if (!obuf || !*olen) {
		ret = BCME_BADARG;
		goto fail;
	}

	xtlv_size = bcm_xtlv_size_for_data(sizeof(lsa_info->sta_admit_trsh),
		BCM_XTLV_OPTION_ALIGN32);
	if (xtlv_size > *olen) {
		WL_ERROR(("wl%d: %s: short buffer length %d expected %u\n",
			lsa_info->wlc->pub->unit, __FUNCTION__, (int)*olen, xtlv_size));
		*olen = 0;
		ret = BCME_BUFTOOSHORT;
		goto fail;
	}
	buflen = *olen;

	dllia_stacnt_trsh = lsa_info->sta_admit_trsh.dllia_stacnt_trsh;
	ret = bcm_pack_xtlv_entry(&obuf, &buflen,
		WL_LSA_XTLV_STA_ADM_CNT_DLLIA_TRSH, sizeof(dllia_stacnt_trsh),
		(const uint8 *)&dllia_stacnt_trsh, BCM_XTLV_OPTION_ALIGN32);
	if (ret != BCME_OK) {
		WL_ERROR(("wl%d: %s: packing xtlv failed\n",
			lsa_info->wlc->pub->unit, __FUNCTION__));
		goto fail;
	}

	ullsa_stacnt_trsh = lsa_info->sta_admit_trsh.ullsa_stacnt_trsh;
	ret = bcm_pack_xtlv_entry(&obuf, &buflen, WL_LSA_XTLV_STA_ADM_CNT_ULLSA_TRSH,
		sizeof(ullsa_stacnt_trsh), (const uint8 *)&ullsa_stacnt_trsh,
		BCM_XTLV_OPTION_ALIGN32);
	if (ret != BCME_OK) {
		WL_ERROR(("wl%d: %s: packing txthrottle xtlv failed\n",
			lsa_info->wlc->pub->unit, __FUNCTION__));
		goto fail;
	}

	*olen = *olen - buflen;

fail:
	return ret;
}

/* "wl lsa opt" handler */
static int
wlc_lsa_iov_get_opt(const bcm_iov_cmd_digest_t *dig, const uint8 *ibuf,
	size_t ilen, uint8 *obuf, size_t *olen)
{
	int ret = BCME_OK;
	uint16 xtlv_size = 0;
	wlc_lsa_info_t *lsa_info = (wlc_lsa_info_t *)dig->cmd_ctx;
	uint16 buflen = 0;
	uint32 opt;

	if (!obuf || !*olen) {
		ret = BCME_BADARG;
		goto fail;
	}

	xtlv_size = bcm_xtlv_size_for_data(sizeof(lsa_info->options),
		BCM_XTLV_OPTION_ALIGN32);
	if (xtlv_size > *olen) {
		WL_ERROR(("wl%d: %s: short buffer length %d expected %u\n",
			lsa_info->wlc->pub->unit, __FUNCTION__, (int)*olen, xtlv_size));
		*olen = 0;
		ret = BCME_BUFTOOSHORT;
		goto fail;
	}
	buflen = *olen;

	opt = lsa_info->options;
	ret = bcm_pack_xtlv_entry(&obuf, &buflen, WL_LSA_XTLV_OPT, sizeof(opt),
			(const uint8 *)&opt, BCM_XTLV_OPTION_ALIGN32);
	if (ret != BCME_OK) {
		WL_ERROR(("wl%d: %s: packing xtlv failed\n",
			lsa_info->wlc->pub->unit, __FUNCTION__));
		goto fail;
	}
	*olen = *olen - buflen;

fail:
	return ret;
}

/* Clear all TID flows on active SCB and TID */
static void
lsa_opt_clear_config(wlc_lsa_info_t *lsa_info)
{
	lsa_scb_cubby_t *scb_lsa;
	struct scb_iter scbiter;
	struct scb *scb;

	FOREACHSCB(lsa_info->wlc->scbstate, &scbiter, scb) {
		if (!SCB_ASSOCIATED(scb)) {
			continue;
		}
		scb_lsa = SCB_LSA_CUBBY(lsa_info, scb);
		lsa_reset_flow(lsa_info, scb_lsa);
#ifdef WDS_FREXP
		if (SCB_WDS(scb)) {
			wds_rsb_t* rsb = NULL;
			rsb = wlc_wds_rsb_lkp(scb);
			while (rsb) {
				scb_lsa = RSB_LSA_CUBBY(rsb);
				if (scb_lsa) {
					lsa_reset_flow(lsa_info, scb_lsa);
				}
				rsb = rsb->next;
			}
		}
#endif /* WDS_FREXP */
	}
}

/* "wl lsa opt <>" handler */
static int
wlc_lsa_iov_set_opt(const bcm_iov_cmd_digest_t *dig, const uint8 *ibuf,
	size_t ilen, uint8 *obuf, size_t *olen)
{
	wlc_lsa_info_t *lsa_info = (wlc_lsa_info_t *)dig->cmd_ctx;
	wlc_info_t *wlc = lsa_info->wlc;
	lsa_scb_cubby_t *scb_lsa;
	struct scb_iter scbiter;
	struct scb *scb;
	const bcm_xtlv_t *ptlv = (const bcm_xtlv_t *)ibuf;
	int ret = BCME_OK;
	const uint8 *data;
	uint16 len;
	uint16 type;

	if (!ibuf || !ilen) {
		ret = BCME_BADARG;
		goto fail;
	}
	bcm_xtlv_unpack_xtlv(ptlv, &type, &len, &data, BCM_XTLV_OPTION_ALIGN32);

	if (type != WL_LSA_XTLV_OPT || !len) {
		WL_ERROR(("wl%d: %s: wrong xtlv: id %d len %d\n",
			wlc->pub->unit, __FUNCTION__, type, len));
		ret = BCME_BADARG;
		goto fail;
	}

	/* Prev and Current opt is same, do nothing */
	if (lsa_info->options == *((const uint32*)data)) {
		goto fail;
	}

	/* Clear the lsa opt flags */
	lsa_opt_clear_config(lsa_info);

	lsa_info->options = *((const uint32*)data);

	/* config tid on all stas based on llac options */
	FOREACHSCB(wlc->scbstate, &scbiter, scb) {
		if (!SCB_ASSOCIATED(scb)) {
			continue;
		}

		scb_lsa = SCB_LSA_CUBBY(lsa_info, scb);
		lsa_llac_config_tid(lsa_info, scb_lsa);
#ifdef WDS_FREXP
		if (SCB_WDS(scb)) {
			wds_rsb_t* rsb = wlc_wds_rsb_lkp(scb);
			while (rsb) {
				scb_lsa = RSB_LSA_CUBBY(rsb);
				if (scb_lsa) {
					lsa_llac_config_tid(lsa_info, scb_lsa);
				}
				rsb = rsb->next;
			}
		}
#endif /* WDS_FREXP */
	}

	/* Update the TX Throttle params to bmac when TXTHROTTLE opt flag
	 * is enabled.
	 */
	if (LSA_OPT(lsa_info, LSA_METHOD_TXTHRTL)) {
		lsa_update_bmac_txthrottle(lsa_info);
	}

	/* Update timedtrig config */
	if (LSA_OPT(lsa_info, ULMU_TIMEDTRIG_BE)) {
		wlc_ulmu_timedtrig_set(lsa_info->wlc->ulmu, (1 << AC_BE), (1 << AC_BE));
	} else {
		wlc_ulmu_timedtrig_set(lsa_info->wlc->ulmu, (1 << AC_BE), 0);
	}

	/* evaluate the flows based on new opt config */
	lsa_evaluate_flows(lsa_info);
fail:
	return ret;
}

/* "wl lsa lsa_thresh" handler */
static int
wlc_lsa_iov_get_lsa_thresh(const bcm_iov_cmd_digest_t *dig, const uint8 *ibuf,
	size_t ilen, uint8 *obuf, size_t *olen)
{
	int ret = BCME_OK;
	uint16 xtlv_size = 0;
	wlc_lsa_info_t *lsa_info = (wlc_lsa_info_t *)dig->cmd_ctx;
	uint16 buflen = 0;
	uint32 tput;
	uint32 pps;
	uint32 pktlen;

	if (!obuf || !*olen) {
		ret = BCME_BADARG;
		goto fail;
	}

	xtlv_size = bcm_xtlv_size_for_data(0, BCM_XTLV_OPTION_ALIGN32);
	if (xtlv_size > *olen) {
		WL_ERROR(("wl%d: %s: short buffer length %d expected %u\n",
			lsa_info->wlc->pub->unit, __FUNCTION__, (int)*olen, xtlv_size));
		*olen = 0;
		ret = BCME_BUFTOOSHORT;
		goto fail;
	}
	buflen = *olen;

	tput = lsa_info->lsad_thresholds.tput_threshold;
	ret = bcm_pack_xtlv_entry(&obuf, &buflen, WL_LSA_XTLV_TPUT_THRESH,
			sizeof(tput), (const uint8 *)&tput, BCM_XTLV_OPTION_ALIGN32);
	if (ret != BCME_OK) {
		WL_ERROR(("wl%d: %s: packing tput xtlv failed\n",
			lsa_info->wlc->pub->unit, __FUNCTION__));
		goto fail;
	}

	pps = lsa_info->lsad_thresholds.pps_threshold;
	ret = bcm_pack_xtlv_entry(&obuf, &buflen, WL_LSA_XTLV_PPS_THRESH,
			sizeof(pps), (const uint8 *)&pps, BCM_XTLV_OPTION_ALIGN32);
	if (ret != BCME_OK) {
		WL_ERROR(("wl%d: %s: packing pps xtlv failed\n",
			lsa_info->wlc->pub->unit, __FUNCTION__));
		goto fail;
	}

	pktlen = lsa_info->lsad_thresholds.pktlen_threshold;
	ret = bcm_pack_xtlv_entry(&obuf, &buflen, WL_LSA_XTLV_PKTLEN_THRESH,
			sizeof(pktlen), (const uint8 *)&pktlen, BCM_XTLV_OPTION_ALIGN32);
	if (ret != BCME_OK) {
		WL_ERROR(("wl%d: %s: packing pktlen xtlv failed\n",
			lsa_info->wlc->pub->unit, __FUNCTION__));
		goto fail;
	}
	*olen = *olen - buflen;

fail:
	return ret;
}

/* unpack callback for lsa thresh params */
static int
wlc_lsa_thresh_cbfn(void *ctx, const uint8 *data, uint16 type, uint16 len)
{
	lsa_detect_info_t *lsa_thresh = (lsa_detect_info_t *)ctx;
	if (ctx == NULL || data == NULL) {
		return BCME_BADARG;
	}
	switch (type) {
		case WL_LSA_XTLV_TPUT_THRESH:
			lsa_thresh->tput_threshold = *((const uint32 *)data);
			break;
		case WL_LSA_XTLV_PPS_THRESH:
			lsa_thresh->pps_threshold = *((const uint32 *)data);
			break;
		case WL_LSA_XTLV_PKTLEN_THRESH:
			lsa_thresh->pktlen_threshold = *((const uint32 *)data);
			break;
		default:
			WL_ERROR(("%s: Unknown tlv type %u\n", __FUNCTION__, type));
			break;
	}
	return BCME_OK;
}

/* "wl lsa lsa_thresh <>" handler */
static int
wlc_lsa_iov_set_lsa_thresh(const bcm_iov_cmd_digest_t *dig, const uint8 *ibuf,
	size_t ilen, uint8 *obuf, size_t *olen)
{
	int ret = BCME_OK;
	wlc_lsa_info_t *lsa_info = (wlc_lsa_info_t *)dig->cmd_ctx;

	if (!ibuf || !ilen) {
		ret = BCME_BADARG;
		goto fail;
	}

	memset(&lsa_info->lsad_thresholds, 0, sizeof(lsa_info->lsad_thresholds));
	ret = bcm_unpack_xtlv_buf(&lsa_info->lsad_thresholds, ibuf, ilen, BCM_XTLV_OPTION_ALIGN32,
		wlc_lsa_thresh_cbfn);
	if (ret != BCME_OK) {
		WL_ERROR(("wl%d: %s: unpacking xtlv buf failed %d\n",
			lsa_info->wlc->pub->unit, __FUNCTION__, ret));
		goto fail;
	}

fail:
	return ret;
}

/* "wl lsa lsad_throttle_limits" handler */
static int
wlc_lsa_iov_get_lsad_throttle_limits(const bcm_iov_cmd_digest_t *dig, const uint8 *ibuf,
	size_t ilen, uint8 *obuf, size_t *olen)
{
	int ret = BCME_OK;
	uint16 xtlv_size = 0;
	wlc_lsa_info_t *lsa_info = (wlc_lsa_info_t *)dig->cmd_ctx;
	uint16 buflen = 0;
	uint32 txop;
	uint32 txthrottle;

	if (!obuf || !*olen) {
		ret = BCME_BADARG;
		goto fail;
	}

	xtlv_size = bcm_xtlv_size_for_data(0, BCM_XTLV_OPTION_ALIGN32);
	if (xtlv_size > *olen) {
		WL_ERROR(("wl%d: %s: short buffer length %d expected %u\n",
			lsa_info->wlc->pub->unit, __FUNCTION__, (int)*olen, xtlv_size));
		*olen = 0;
		ret = BCME_BUFTOOSHORT;
		goto fail;
	}
	buflen = *olen;

	txop = LSA_TXOP_DURATION(lsa_info);
	ret = bcm_pack_xtlv_entry(&obuf, &buflen, WL_LSA_XTLV_TXOP_LIMITS,
			sizeof(txop), (const uint8 *)&txop, BCM_XTLV_OPTION_ALIGN32);
	if (ret != BCME_OK) {
		WL_ERROR(("wl%d: %s: packing txop xtlv failed\n",
			lsa_info->wlc->pub->unit, __FUNCTION__));
		goto fail;
	}

	txthrottle = LSA_TXTHROTLE_TIMEOUT(lsa_info);
	ret = bcm_pack_xtlv_entry(&obuf, &buflen, WL_LSA_XTLV_TXTHROTTLE_LIMITS,
			sizeof(txthrottle), (const uint8 *)&txthrottle, BCM_XTLV_OPTION_ALIGN32);
	if (ret != BCME_OK) {
		WL_ERROR(("wl%d: %s: packing txthrottle xtlv failed\n",
			lsa_info->wlc->pub->unit, __FUNCTION__));
		goto fail;
	}

	*olen = *olen - buflen;

fail:
	return ret;
}

/* unpack callback for lsa throttle limits params */
static int
wlc_lsa_throttle_limits_cbfn(void *ctx, const uint8 *data, uint16 type, uint16 len)
{
	lsad_txthrtle_info_t *lsad_thrtle = (lsad_txthrtle_info_t *)ctx;
	if (ctx == NULL || data == NULL) {
		return BCME_BADARG;
	}
	switch (type) {
		case WL_LSA_XTLV_TXOP_LIMITS:
			lsad_thrtle->txop = *((const uint32 *)data);
			break;
		case WL_LSA_XTLV_TXTHROTTLE_LIMITS:
			lsad_thrtle->thrtle_to = *((const uint32 *)data);
			break;
		default:
			WL_ERROR(("%s: Unknown tlv type %u\n", __FUNCTION__, type));
			break;
	}
	return BCME_OK;
}

/* "wl lsa lsad_throttle_limits <>" handler */
static int
wlc_lsa_iov_set_lsad_throttle_limits(const bcm_iov_cmd_digest_t *dig, const uint8 *ibuf,
	size_t ilen, uint8 *obuf, size_t *olen)
{
	int ret = BCME_OK;
	wlc_lsa_info_t *lsa_info = (wlc_lsa_info_t *)dig->cmd_ctx;

	if (!ibuf || !ilen) {
		ret = BCME_BADARG;
		goto fail;
	}

	memset(&lsa_info->txthrtle_limits, 0, sizeof(lsa_info->txthrtle_limits));
	ret = bcm_unpack_xtlv_buf(&lsa_info->txthrtle_limits, ibuf, ilen, BCM_XTLV_OPTION_ALIGN32,
		wlc_lsa_throttle_limits_cbfn);
	if (ret != BCME_OK) {
		WL_ERROR(("wl%d: %s: unpacking xtlv buf failed %d\n",
			lsa_info->wlc->pub->unit, __FUNCTION__, ret));
		goto fail;
	}

fail:
	return ret;
}

/* "wl lsa dump" handler */
static int
wlc_lsa_iov_get_lsa_dump(const bcm_iov_cmd_digest_t *dig, const uint8 *ibuf,
	size_t ilen, uint8 *obuf, size_t *olen)
{
	int ret = BCME_OK;
	uint16 xtlv_size = 0;
	wlc_lsa_info_t *lsa_info = (wlc_lsa_info_t *)dig->cmd_ctx;
	uint16 buflen = 0;
	bcm_iov_buf_t *buf_data = (bcm_iov_buf_t *)obuf;
	struct bcmstrbuf b;

	if (!obuf || !*olen) {
		ret = BCME_BADARG;
		goto fail;
	}

	xtlv_size = bcm_xtlv_size_for_data(0, BCM_XTLV_OPTION_ALIGN32);
	if (xtlv_size > *olen) {
		WL_ERROR(("wl%d: %s: short buffer length %d expected %u\n",
			lsa_info->wlc->pub->unit, __FUNCTION__, (int)*olen, xtlv_size));
		*olen = 0;
		ret = BCME_BUFTOOSHORT;
		goto fail;
	}
	buflen = *olen;

	b.origsize = b.size = (*olen > 0 ? *olen : 0);
	b.origbuf = b.buf = (char *)&buf_data->data[0];

	/* Min HE Features support is required for lsa module */
	if (!HE_FEATURES_MIN_REQ(lsa_info->wlc->pub->he_features)) {
		ret = BCME_UNSUPPORTED;
		goto fail;
	}

	/* Update the lsa dump to buf */
	lsa_dump(lsa_info, &b);

	ret = bcm_pack_xtlv_entry(&obuf, &buflen, WL_LSA_XTLV_DUMP,
			b.size, (uint8 *)b.origbuf, BCM_XTLV_OPTION_ALIGN32);
	if (ret != BCME_OK) {
		WL_ERROR(("wl%d: %s: packing dump xtlv failed buflen:%d size:%d\n",
			lsa_info->wlc->pub->unit, __FUNCTION__, buflen, b.size));
		goto fail;
	}

	*olen = *olen - buflen;

fail:
	return ret;
}

#ifdef WL_PS_STATS_MIN
/* Get/Clear PS stats - per STA */
static void
wlc_lsa_scb_pstime_stats(wlc_lsa_info_t *lsa_info, struct ether_addr ea,
	bool get_psstats)
{
	wlc_info_t *wlc = lsa_info->wlc;
	wl_ps_stats_param_t *params = NULL;

	/* Allocate the memory */
	params = (wl_ps_stats_param_t *) MALLOCZ(wlc->pub->osh,
		sizeof(wl_ps_stats_param_t));
	if (!params) {
		WL_ERROR(("wl%d: %s: MALLOC failed, malloced %d bytes\n",
			wlc->pub->unit, __FUNCTION__, MALLOCED(wlc->osh)));
		return;
	}

	if (get_psstats) {
		params->mode = WL_PS_STATS_MODE_GET_STA;
		eacopy((char *)&ea, &params->ea);
	} else {
		params->mode = WL_PS_STATS_MODE_CLEAR;
		eacopy((char *)&ea, &params->ea);
	}

	wlc_apps_ps_stats_proc(wlc, NULL, params, 0);

	/* Clear Params */
	MFREE(wlc->pub->osh, params, sizeof(wl_ps_stats_param_t));

	return;
}
#endif /* WL_PS_STATS_MIN */

static void
wlc_lsa_clear_lsa_stats(wlc_lsa_info_t *lsa_info)
{
	/* Clear debug stats */
	bzero(&lsa_info->debug, sizeof(lsa_debug_t));
}

/* "wl lsa dump_clear <>" handler */
static int
wlc_lsa_iov_set_lsa_dump(const bcm_iov_cmd_digest_t *dig,
	const uint8 *ibuf, size_t ilen, uint8 *obuf, size_t *olen)
{
	int ret = BCME_OK;
	uint16 len;
	uint16 type;
	wlc_lsa_info_t *lsa_info = (wlc_lsa_info_t *)dig->cmd_ctx;
	const bcm_xtlv_t *ptlv = (const bcm_xtlv_t *)ibuf;
	const uint8 *data;

	if (!ibuf || !ilen) {
		ret = BCME_BADARG;
		goto fail;
	}
	bcm_xtlv_unpack_xtlv(ptlv, &type, &len, &data, BCM_XTLV_OPTION_ALIGN32);

	if (type != WL_LSA_XTLV_DUMP || !len) {
		WL_ERROR(("wl%d: %s: wrong xtlv: id %d len %d\n",
			lsa_info->wlc->pub->unit, __FUNCTION__, type, len));
		ret = BCME_BADARG;
		goto fail;
	}

#ifdef WL_PS_STATS_MIN
	/* Clear PS STATS */
	wlc_lsa_scb_pstime_stats(lsa_info, ether_null, FALSE);
#endif /* WL_PS_STATS_MIN */

	/* Clear general counters */
	wlc_lsa_clear_lsa_stats(lsa_info);
fail:
	return ret;
}

/* unpack callback for lsa add config params */
static int
wlc_lsa_add_config_cbfn(void *ctx, const uint8 *data, uint16 type, uint16 len)
{
	int ret = BCME_OK;
	ll_api_params_t *ll_params = (ll_api_params_t *)ctx;

	if (ctx == NULL || data == NULL) {
		ret = BCME_BADARG;
		goto fail;
	}

	switch (type) {
		case WL_LSA_XTLV_DIR:
			ll_params->dir = *((const ll_api_dir_t *)data);
			break;
		case WL_LSA_XTLV_STA_MAC:
			memcpy(&ll_params->ea, (const char *)data, ETHER_ADDR_LEN);
			break;
		case WL_LSA_XTLV_TID:
			ll_params->tid = *data;
			break;
		case WL_LSA_XTLV_MIN_SERVINTRVL:
			ll_params->min_servintrvl = *((const uint32 *)data);
			if ((ll_params->min_servintrvl < LSA_LLAPI_MIN_SERVINTRVL) ||
				(ll_params->min_servintrvl > LSA_LLAPI_MAX_SERVINTRVL)) {
				ret = BCME_UNSUPPORTED;
				goto fail;
			}
			break;
		case WL_LSA_XTLV_MAX_SERVINTRVL:
			ll_params->max_servintrvl = *((const uint32 *)data);
			if ((ll_params->max_servintrvl < LSA_LLAPI_MIN_SERVINTRVL) ||
				(ll_params->max_servintrvl > LSA_LLAPI_MAX_SERVINTRVL)) {
				ret = BCME_UNSUPPORTED;
				goto fail;
			}
			break;
		case WL_LSA_XTLV_MAX_MSDU_SIZE:
			ll_params->max_msdu_size = *((const uint16 *)data);
			break;
		case WL_LSA_XTLV_MEAN_DATARATE:
			ll_params->mean_datarate = *((const uint32 *)data);

			/* mean data rate convert to 16kbps units */
			if ((ll_params->mean_datarate / 16u) > LSA_LLAPI_MAX_DATARATE) {
				ret = BCME_UNSUPPORTED;
				goto fail;
			}
			break;
		case WL_LSA_XTLV_BURST_SIZE:
			ll_params->burst_size = *((const uint32 *)data);
			break;
		case WL_LSA_XTLV_MSDU_LIFETIME:
			ll_params->msdu_lifetime = *((const uint16 *)data);
			break;
		case WL_LSA_XTLV_SRCID:
			ll_params->src_id = *((const ll_api_srcid_t *)data);
			break;
		default:
			WL_ERROR(("%s: Unknown tlv type %u\n", __FUNCTION__, type));
			break;
	}

fail:
	if (ret != BCME_OK) {
		WL_ERROR(("%s: LLAPI Input Params are mismatched to the required"
			" criteria\n", __FUNCTION__));
	}
	return ret;
}

/* Reseting all flows on that STA */
static void
lsa_reset_flow(wlc_lsa_info_t *lsa_info, lsa_scb_cubby_t *scb_lsa)
{
#ifdef WLTAF
	wlc_info_t *wlc = lsa_info->wlc;
#endif /* WLTAF */
	uint8 tid;

	/* If TID set, clear DLLSA/ULLSA TID and inform to taf module */
	for (tid = 0; tid < NUMPRIO; tid++) {
		if (LSA_GET_DLLSA_TID(scb_lsa, tid)) {
			lsa_apply_dl_feature_flags(lsa_info, scb_lsa, tid, FALSE);
		}

		if (LSA_GET_ULLSA_TID(scb_lsa, tid)) {
#if defined(WL_ULMU) && defined(WL_MU_TX)
			lsa_apply_ul_feature_flags(lsa_info, scb_lsa, tid, FALSE);
#endif /* WL_ULMU && WL_MU_TX */
			if (LSA_GET_TXTHRTLELSA_TID(scb_lsa, tid)) {
#ifdef WLTAF
				wlc_taf_sched_state(wlc->taf_handle, LSA_FLOWID(scb_lsa), tid,
					TAF_HIGHPRIO_CLR, TAF_NO_SOURCE, TAF_SCHED_STATE_DL_THRTLE);
#endif /* WLTAF */
				LSA_CLEAR_TXTHRTLELSA_TID(scb_lsa, tid);
			}
		}
	}
}

/* "wl lsa add <>" handler */
static int
wlc_lsa_iov_set_lsa_add(const bcm_iov_cmd_digest_t *dig, const uint8 *ibuf,
	size_t ilen, uint8 *obuf, size_t *olen)
{
	wlc_lsa_info_t *lsa_info = (wlc_lsa_info_t *)dig->cmd_ctx;
	wlc_info_t *wlc = lsa_info->wlc;
	int ret = BCME_OK;
	ll_api_params_t *ll_params = NULL;
	ll_api_params_t **ll_params_dl = NULL;
	ll_api_params_t **ll_params_ul = NULL;
	bool lsa_entry_new = FALSE;

	if (!ibuf || !ilen) {
		ret = BCME_BADARG;
		goto fail;
	}

	/* Min HE Features support is required for lsa add */
	if (!HE_FEATURES_MIN_REQ(lsa_info->wlc->pub->he_features)) {
		ret = BCME_UNSUPPORTED;
		goto fail;
	}

	/* Allocate the memory */
	ll_params = (ll_api_params_t *) MALLOCZ(wlc->pub->osh,
		sizeof(ll_api_params_t));
	if (!ll_params) {
		WL_ERROR(("wl%d: %s: MALLOC failed, malloced %d bytes\n",
			wlc->pub->unit, __FUNCTION__, MALLOCED(wlc->osh)));
		ret = BCME_NOMEM;
		goto fail;
	}

	/* Initialized TID to -1, mandatory input from user */
	ll_params->tid = INVALID_TID;
	ll_params->dir = LSA_NO_DIR;
	ll_params->src_id = LL_API_HOST;

	/* unpack xtlv */
	ret = bcm_unpack_xtlv_buf(ll_params, ibuf, ilen, BCM_XTLV_OPTION_ALIGN32,
		wlc_lsa_add_config_cbfn);
	if (ret != BCME_OK) {
		WL_ERROR(("wl%d: %s: unpacking xtlv buf failed %d\n",
			wlc->pub->unit, __FUNCTION__, ret));
		goto fail;
	}

	if ((ll_params->min_servintrvl > ll_params->max_servintrvl) ||
		(ll_params->min_servintrvl == 0 && ll_params->max_servintrvl != 0)) {
		WL_ERROR(("wl%d: %s: invalid service interval (min:%d, max:%d)\n",
			wlc->pub->unit, __FUNCTION__, ll_params->min_servintrvl,
			ll_params->max_servintrvl));
		ret = BCME_BADARG;
		goto fail;
	}

	/* Check Mandatory fields are enabled for DL and UL case! */
	if (ll_params->tid != INVALID_TID) {
		lsa_scb_cubby_t *scb_lsa;
		struct scb *scb;
#ifdef WDS_FREXP
		wds_rsb_t *rsb = NULL;
#endif /* WDS_FREXP */
		lsa_type_t type;
		uint8 use_tid;

		/* Return AC_BK tid's find in LLAPI Iovar input */
		if (LSA_AC_BK_TID_MATCHED(ll_params->tid)) {
			WL_ERROR(("wl%d: %s: AC BK TID's are unsupported\n",
				wlc->pub->unit, __FUNCTION__));
			ret = BCME_UNSUPPORTED;
			goto fail;
		}

		/* Find the given input EA address in the list */
		scb = wlc_scbapfind(wlc, &ll_params->ea);
		if (!scb) {
#ifdef WDS_FREXP
			rsb = wlc_wds_rsb_lkup_by_mac(wlc, &ll_params->ea);
			if (!rsb)
#endif /* WDS_FREXP */
			{
				WL_ERROR(("wl%d: %s: Given Input EA:"MACF
					" address is not found in the association list\n",
					wlc->pub->unit, __FUNCTION__,
					ETHER_TO_MACF(ll_params->ea)));
				ret = BCME_NOTASSOCIATED;
				goto fail;
			}
		}

		scb_lsa = LSA_CUBBY(lsa_info, scb, LSA_RSBH(rsb));

		if (!scb_lsa || !SCB_ASSOCIATED(scb_lsa->scb)) {
			WL_ERROR(("%s %s: LSA SCB VALIDATION FAILED\n",
				SCB_PFX(scb), __FUNCTION__));
			ret = BCME_ERROR;
			goto fail;
		}

		/* If multi-tid enabled, use ll_params tid else 0 */
		use_tid = USE_TID(ll_params->tid);
		type = (ll_params->src_id == LL_API_HOST) ? LL_API : LL_ASR;

		if ((type == LL_ASR) && !ASR_CAP(wlc->pub)) {
			WL_ERROR(("wl%d: %s: device is not ASR capable\n",
				wlc->pub->unit, __FUNCTION__));
			ret = BCME_UNSUPPORTED;
			goto fail;
		}

		/* DL case */
		if (ll_params->dir == LSA_DL) {
			ll_params_dl = LL_PARAMS(scb_lsa, LSA_DL, ll_params->src_id);
			lsa_entry_new = (ll_params_dl[use_tid] == NULL);

			if (ll_params_dl[use_tid] != NULL) {
				if (MTID_CHECK(ll_params_dl[use_tid]->tid, ll_params->tid)) {
					WL_ERROR(("wl%d: %s: Supports only one TID, delete existing"
						" tid and add new tid\n", wlc->pub->unit,
						__FUNCTION__));
					ret = BCME_UNSUPPORTED;
					goto fail;
				}
				/* Re-add: free old params, replace in-place, counter stays */
				MFREE(wlc->pub->osh, ll_params_dl[use_tid],
					sizeof(ll_api_params_t));
			}
			ll_params_dl[use_tid] = ll_params;
			LL_SET_TID(scb_lsa, LSA_DL, type, ll_params->tid);
		} else if (ll_params->dir == LSA_UL) {
			ll_params_ul = LL_PARAMS(scb_lsa, LSA_UL, ll_params->src_id);
			lsa_entry_new = (ll_params_ul[use_tid] == NULL);

			if (ll_params_ul[use_tid] != NULL) {
				if (MTID_CHECK(scb_lsa->ll_add_ul[use_tid]->tid, ll_params->tid)) {
					WL_ERROR(("wl%d: %s: Supports only one TID, delete"
						" existing tid and add new tid\n",
						wlc->pub->unit, __FUNCTION__));
					ret = BCME_UNSUPPORTED;
					goto fail;
				}
				/* Re-add: free old params, replace in-place, counter stays */
				MFREE(wlc->pub->osh, ll_params_ul[use_tid],
					sizeof(ll_api_params_t));
			}
			if (ll_params->src_id == LL_API_ASR) {
				/* Check the mandatory params for LL_ASR */
				if (!(ll_params->mean_datarate && ll_params->min_servintrvl)) {
					WL_ERROR(("wl%d: %s: For LL_ASR Iovar, mean datarate and"
						" min servinterval input params are missing\n",
								wlc->pub->unit, __FUNCTION__));
					ret = BCME_UNSUPPORTED;
					goto fail;
				}
			}
			ll_params_ul[use_tid] = ll_params;
			LL_SET_TID(scb_lsa, LSA_UL, type, ll_params->tid);

		} else {
			ret = BCME_BADARG;
			WL_ERROR(("wl%d: %s: DL/UL param not parsed from LL API"
				"Iovar -  %d\n", wlc->pub->unit, __FUNCTION__, ret));
			goto fail;
		}

		/* New entry: increment counter only after all validation passes */
		if (lsa_entry_new) {
			lsa_info->llapi_configured_cnt++;
		}

		/* Disable txtrig_burst_lmt when first LLAPI is configured */
		if (lsa_info->llapi_configured_cnt == 1 && wlc->mutx) {
			wlc_mutx_config_txtrig_burst_lmt(wlc->mutx, TRUE);
		}

		/* Reset earlier configured tid flows */
		lsa_reset_flow(lsa_info, scb_lsa);

		lsa_evaluate_flows(lsa_info);

		return ret;
	} else {
		ret = BCME_BADARG;
		WL_ERROR(("wl%d: %s: TID param not parsed from LL API Iovar %d\n",
			wlc->pub->unit, __FUNCTION__, ret));
		goto fail;
	}

fail:
	if (ll_params) {
		MFREE(wlc->pub->osh, ll_params, sizeof(ll_api_params_t));
	}
	return ret;
}

static int
wlc_lsa_iov_get_prio(const bcm_iov_cmd_digest_t *dig, const uint8 *ibuf,
	size_t ilen, uint8 *obuf, size_t *olen)
{
	int ret = BCME_OK;
	uint16 xtlv_size = 0, buflen = 0;
	wlc_lsa_info_t *lsa_info = (wlc_lsa_info_t *)dig->cmd_ctx;
	BCM_REFERENCE(lsa_info);

	if (!obuf || !*olen) {
		ret = BCME_BADARG;
		goto fail;
	}

	xtlv_size = bcm_xtlv_size_for_data(sizeof(lsa_priority), BCM_XTLV_OPTION_ALIGN32);
	if (xtlv_size > *olen) {
		WL_ERROR(("wl%d:%s: short buffer length %d expected %u\n",
			lsa_info->wlc->pub->unit, __FUNCTION__, (int)*olen, xtlv_size));
		*olen = 0;
		ret = BCME_BUFTOOSHORT;
		goto fail;
	}

	buflen = *olen;
	ret = bcm_pack_xtlv_entry(&obuf, &buflen, WL_LSA_XTLV_PRIORITY,
			sizeof(lsa_priority), (const uint8 *)lsa_priority, BCM_XTLV_OPTION_ALIGN32);
	*olen = *olen - buflen;
	if (ret != BCME_OK) {
		WL_ERROR(("wl%d: %s: packing xtlv failed\n",
			lsa_info->wlc->pub->unit, __FUNCTION__));
		goto fail;
	}

fail:
	return ret;
}

void
wlc_lsa_link_state_upd(wlc_lsa_info_t *lsa_info, struct scb *scb, uint8 tid,
	lsa_flow_state_t linkstate)
{
	lsa_scb_cubby_t *scb_lsa;

	if (linkstate != LSA_FLOW_CLEAR) {
		return;
	}

	scb_lsa = SCB_LSA_CUBBY(lsa_info, scb);
	LSA_INFO(("%s:"MACF" tid:%d linkstate:%d caller:0x%p\n",
		__FUNCTION__, LSA_ETHERC(scb_lsa), tid,
		linkstate, CALL_SITE));
	LSA_CLEAR_DLLSA_TID(lsa_info, scb_lsa, tid);

#ifdef WDS_FREXP
	if (SCB_WDS(scb)) {
		wds_rsb_t* rsb = NULL;
		rsb = wlc_wds_rsb_lkp(scb);
		while (rsb) {
			scb_lsa = RSB_LSA_CUBBY(rsb);
			if (scb_lsa) {
				LSA_INFO(("%s:"MACF" tid:%d linkstate:%d caller:0x%p\n",
					__FUNCTION__, LSA_ETHERC(scb_lsa), tid,
					linkstate, CALL_SITE));
				LSA_CLEAR_DLLSA_TID(lsa_info, scb_lsa, tid);
			}
			rsb = rsb->next;
		}
	}
#endif /* WDS_FREXP */
}

static void
lsa_stats_global_counter_dump(wlc_lsa_info_t *lsa_info, lsa_stats_t *lsa_stats)
{
#if defined(BCMDBG_DUMP_D11CNTS) && defined(WLCNT)
	uint16 cnt_txth = 0, cnt_schp = 0;
#endif /* BCMDBG_DUMP_D11CNTS && WLCNT */

	/* Later: Add rxbusy state to lsa_stats */
	wlc_ulmu_chanim_query(lsa_info->wlc->ulmu, &lsa_stats->ch_busy_status, NULL, NULL, NULL);

	/* Taf mode:- 1-LOW LATECNCY, 0-PERF Mode */
	lsa_stats->sched_mode = (sched_mode_t)lsa_info->cur_mode;
	lsa_stats->dl_lsa_cnt = lsa_info->dl_lsa_cnt;
	lsa_stats->ul_lsa_cnt = lsa_info->ul_lsa_cnt;

#if defined(BCMDBG_DUMP_D11CNTS) && defined(WLCNT)
	/* Get the MAC counters */
	if (wlc_get_lsa_mac_cnts(lsa_info->wlc, &cnt_txth, &cnt_schp) != BCME_OK) {
		/* clk is not on */
		return;
	}
	lsa_stats->mac_cnt.txthrottle = cnt_txth;
	lsa_stats->mac_cnt.schedprio = cnt_schp;
#endif /* BCMDBG_DUMP_D11CNTS && WLCNT */
}

static void
lsa_stats_dump(wlc_lsa_info_t *lsa_info, lsa_scb_cubby_t *scb_lsa,
	lsa_flow_stat_t *flow_stat)
{
#ifdef WLTAF
	wlc_info_t *wlc = lsa_info->wlc;
#endif /* WLTAF */
	lsa_trf_stats_t *trf_stats = lsa_info->trf_stats;
#ifdef WLTAF
	taf_traffic_stats_t *dl_stats, *ul_stats;
#else
	lsa_traffic_stats_t *dl_stats, *ul_stats;
#endif /* WLTAF */
	lsa_type_t type = LL_NA;
	uint8 tid;
	uint8 i = 0;

	lsa_update_stats_source(lsa_info, scb_lsa, trf_stats);

	/* Based on the active traffic stats update the DL TID, if avaialble */
	for (tid = 0; tid < NUMPRIO; tid++) {
		if (!(trf_stats->tid_active_dl & (1 << tid))) {
			continue;
		}

		/* Ignore AC_BK TID's traffic flow */
		if (LSA_AC_BK_TID_MATCHED(tid)) {
			continue;
		}

		dl_stats = &trf_stats->dl_stats[tid];

		type = LSA_GET_DLLSA_TID(scb_lsa, tid) ? trf_stats->src_type : LL_NA;

		/* Ether Address */
		memcpy(&flow_stat[i].sta_mac, &scb_lsa->scb->ea, ETHER_ADDR_LEN);
		flow_stat[i].tid = tid;
		flow_stat[i].pps = dl_stats->dl.per_second.npkts;
		flow_stat[i].tput = dl_stats->dl.per_second.Kbits;
		flow_stat[i].src_id = type + 1;

		flow_stat[i].flag_set.dir = LSA_DL;
		flow_stat[i].flag_set.lsa = LSA_GET_DLLSA_TID(scb_lsa, tid) ? 1 : 0;
		flow_stat[i].flag_set.ulmu = 0;

		bzero(dl_stats, sizeof(*dl_stats));
		/* Get the HPP and TXThrottle counters */
#ifdef WLTAF
		dl_stats->kind = TAF_TRAFFIC_STATS_HP;
		dl_stats->instance = 0;
		dl_stats->inc_rsb_stats = FALSE;
		wlc_taf_traffic_stats(wlc->taf_handle,
			SCB_FLOWID(scb_lsa->scb), tid, dl_stats);
		flow_stat[i].hp_stats.hpp_cnt = dl_stats->hp.only_cnt;
		flow_stat[i].hp_stats.txthrtl_cnt = dl_stats->hp.txthrtl_cnt;
#else
		flow_stat[i].hp_stats.hpp_cnt = 0;
		flow_stat[i].hp_stats.txthrtl_cnt = 0;
#endif /* WLTAF */
		i++;
	}

	/* Based on the active traffic stats update the UL TID, if avaialble */
	for (tid = 0; tid < NUMPRIO; tid++) {
		lsa_type_t src_param = LL_NA;

		if (!(trf_stats->tid_active_ul & (1 << tid))) {
			continue;
		}

		/* Ignore AC_BK TID's traffic flow */
		if (LSA_AC_BK_TID_MATCHED(tid)) {
			continue;
		}

		ul_stats = &trf_stats->ul_stats[tid];

		type = LSA_GET_ULLSA_TID(scb_lsa, tid) ? trf_stats->src_type : LL_NA;

		if (LSA_GET_ULMU_TID(scb_lsa, tid)) {
			src_param = scb_lsa->src_llparms[tid];
		}

		/* Ether Address */
		memcpy(&flow_stat[i].sta_mac, &scb_lsa->scb->ea, ETHER_ADDR_LEN);
		flow_stat[i].tid = tid;
		flow_stat[i].pps = ul_stats->rx.mon.ppkts;
		flow_stat[i].tput = ul_stats->rx.mon.Kbits;

		flow_stat[i].flag_set.dir = LSA_UL;
		flow_stat[i].flag_set.lsa = LSA_GET_ULLSA_TID(scb_lsa, tid) ? 1 : 0;
		flow_stat[i].hp_stats.hpp_cnt = 0;
		flow_stat[i].hp_stats.txthrtl_cnt = 0;
		flow_stat[i].flag_set.ulmu = LSA_GET_ULMU_TID(scb_lsa, tid) ? 1 : 0;

		flow_stat[i].src_id = type + 1;
		flow_stat[i].ll_params = src_param + 1;
		i++;
	}

	return;
}

/* "wl lsa stats" handler */
static int
wlc_lsa_iov_get_lsa_stats(const bcm_iov_cmd_digest_t *dig, const uint8 *ibuf,
	size_t ilen, uint8 *obuf, size_t *olen)
{
	int ret = BCME_OK;
	uint16 xtlv_size = 0;
	wlc_lsa_info_t *lsa_info = (wlc_lsa_info_t *)dig->cmd_ctx;
	wlc_info_t *wlc = lsa_info->wlc;
	struct ether_addr ea;
	struct scb *scb = NULL;
#ifdef WDS_FREXP
	wds_rsb_t *rsb = NULL;
#endif /* WDS_FREXP */
	lsa_scb_cubby_t *scb_lsa = NULL;
	lsa_stats_t *lsa_stats = NULL;
	lsa_flow_stat_t *flow_stat[16] = {};
	uint8 *pibuf = NULL;
	uint8 *ptr = NULL;
	uint16 buflen = 0;
	uint16 in_buflen = 0;
	uint macaddr_xtlv_sz = bcm_xtlv_size_for_data(ETHER_ADDR_LEN, BCM_XTLV_OPTION_ALIGN32);
	bool global_counter = FALSE;

	/* Return when wlc is not up */
	if (!wlc->pub->up) {
		ret = BCME_NOTUP;
		goto fail;
	}

	if (!obuf || !*olen) {
		ret = BCME_BADARG;
		goto fail;
	}

	/* Min HE Features support is required for lsa module */
	if (!HE_FEATURES_MIN_REQ(wlc->pub->he_features)) {
		ret = BCME_UNSUPPORTED;
		goto fail;
	}

	xtlv_size = bcm_xtlv_size_for_data(0, BCM_XTLV_OPTION_ALIGN32);
	if (xtlv_size > *olen) {
		WL_ERROR(("wl%d: %s: short buffer length %d expected %u\n",
			wlc->pub->unit, __FUNCTION__, (int)*olen, xtlv_size));
		*olen = 0;
		ret = BCME_BUFTOOSHORT;
		goto fail;
	}

	macaddr_xtlv_sz = bcm_xtlv_size_for_data(ETHER_ADDR_LEN, BCM_XTLV_OPTION_ALIGN32);
	if (ilen < macaddr_xtlv_sz || ilen > BCM_UINT16_MAX) {
		ret = BCME_BUFTOOSHORT;
		goto fail;
	}
	in_buflen = (uint16)ilen;

	pibuf = (uint8*)MALLOCZ(wlc->osh, ilen);
	if (pibuf == NULL) {
		WL_ERROR(("wl%d: %s: out of mem, malloced %d bytes\n",
				wlc->pub->unit, __FUNCTION__, MALLOCED(wlc->osh)));
		ret = BCME_NOMEM;
		goto fail;
	}

	ptr = pibuf;
	memcpy(pibuf, ibuf, ilen);

	/* unpack STA_MAC xtlv */
	ret = bcm_unpack_xtlv_entry((uint8 **)&pibuf, &in_buflen, WL_LSA_XTLV_STA_MAC,
			ETHER_ADDR_LEN, (uint8 *)&ea, BCM_XTLV_OPTION_ALIGN32);
	if (ret != BCME_OK) {
		WL_ERROR(("wl%d: %s: unpacking xtlv mac failed1\n",
				wlc->pub->unit, __FUNCTION__));
		goto fail;
	}

	/* Return - if EA address is BC/MC */
	if (ETHER_ISMULTI(&ea)) {
		WL_ERROR(("wl%d: %s: BAD: "MACF" address\n",
			wlc->pub->unit, __FUNCTION__, ETHER_TO_MACF(ea)));
		ret = BCME_BADADDR;
		goto fail;
	}

	/* ETHER is NULL, print global counters else STA MAC stats */
	if (bcmp(&ether_null, &ea, ETHER_ADDR_LEN) == 0) {
		global_counter = TRUE;
	}

	if (global_counter) {
		/* Allocate the memory */
		lsa_stats = (lsa_stats_t *) MALLOCZ(wlc->pub->osh,
			sizeof(lsa_stats_t));
		if (!lsa_stats) {
			WL_ERROR(("wl%d: %s: MALLOC failed, malloced %d bytes\n",
				wlc->pub->unit, __FUNCTION__, MALLOCED(wlc->osh)));
			ret = BCME_NOMEM;
			goto fail;
		}
		/* Update the lsa counters */
		lsa_stats_global_counter_dump(lsa_info, lsa_stats);

		buflen = *olen;
		ret = bcm_pack_xtlv_entry(&obuf, &buflen, WL_LSA_XTLV_STATS,
			sizeof(lsa_stats_t), (uint8 *)lsa_stats, BCM_XTLV_OPTION_ALIGN32);
		if (ret != BCME_OK) {
			WL_ERROR(("wl%d: %s: packing dump xtlv failed\n",
				wlc->pub->unit, __FUNCTION__));
			goto fail;
		}
	} else {
		/* Find the given input EA address in the list */
		scb = wlc_scbapfind(wlc, &ea);
		if (!scb) {
#ifdef WDS_FREXP
			rsb = wlc_wds_rsb_lkup_by_mac(wlc, &ea);
			if (!rsb)
#endif /* WDS_FREXP */
			{
				WL_ERROR(("wl%d: %s: Given Input EA:" MACF
					" address is not found in the association list\n",
					wlc->pub->unit, __FUNCTION__, ETHER_TO_MACF(ea)));
				ret = BCME_NOTASSOCIATED;
				goto fail;
			}
		}

		scb_lsa = LSA_CUBBY(lsa_info, scb, LSA_RSBH(rsb));

		if (!scb_lsa || !SCB_ASSOCIATED(scb_lsa->scb)) {
			ret = BCME_ERROR;
			goto fail;
		}
		/* Allocate the memory */
		*flow_stat = MALLOCZ(wlc->pub->osh,
			LSA_MAX_TID_PER_STA * sizeof(lsa_flow_stat_t));
		if (*flow_stat == NULL) {
			WL_ERROR(("wl%d: %s: MALLOC failed, malloced %d bytes\n",
				wlc->pub->unit, __FUNCTION__, MALLOCED(wlc->osh)));
			ret = BCME_NOMEM;
			goto fail;
		}

		/* Allocate the memory for txstore stats struct- only once per scb */
		if (scb_lsa->txstore == NULL) {
			scb_lsa->txstore = (lsa_txstore_stats_t *) MALLOCZ(wlc->pub->osh,
				sizeof(lsa_txstore_stats_t));
			if (scb_lsa->txstore == NULL) {
				WL_ERROR(("wl%d: %s: MALLOC failed, malloced %d bytes\n",
					wlc->pub->unit, __FUNCTION__, MALLOCED(wlc->osh)));
				goto fail;
			}
		}

		/* Allocate the memory for rxstore stats struct- only once per scb */
		if (scb_lsa->rxstore == NULL) {
			scb_lsa->rxstore = (lsa_rxstore_stats_t *) MALLOCZ(wlc->pub->osh,
				sizeof(lsa_rxstore_stats_t));
			if (scb_lsa->rxstore == NULL) {
				WL_ERROR(("wl%d: %s: MALLOC failed, malloced %d bytes\n",
					wlc->pub->unit, __FUNCTION__, MALLOCED(wlc->osh)));
				ret = BCME_NOMEM;
				goto fail;
			}
		}

		/* Update the lsa dump */
		lsa_stats_dump(lsa_info, scb_lsa, *flow_stat);

		buflen = *olen;
		ret = bcm_pack_xtlv_entry(&obuf, &buflen, WL_LSA_XTLV_STATS,
			(LSA_MAX_TID_PER_STA * sizeof(lsa_flow_stat_t)),
			(uint8 *)*flow_stat, BCM_XTLV_OPTION_ALIGN32);
		if (ret != BCME_OK) {
			WL_ERROR(("wl%d: %s: packing dump xtlv failed\n",
				wlc->pub->unit, __FUNCTION__));
			goto fail;
		}
	}

	*olen = *olen - buflen;
fail:
	if (ptr) {
		MFREE(wlc->osh, ptr, ilen);
	}
	if (lsa_stats) {
		MFREE(wlc->pub->osh, lsa_stats, sizeof(lsa_stats_t));
	}
	if (*flow_stat) {
		MFREE(wlc->pub->osh, *flow_stat,
			(LSA_MAX_TID_PER_STA * sizeof(lsa_flow_stat_t)));
	}
	return ret;
}

/* "wl lsa txthrtle_ampdu_dur" handler */
static int
wlc_lsa_iov_get_txthrtle_ampdu_dur(const bcm_iov_cmd_digest_t *dig,
	const uint8 *ibuf, size_t ilen, uint8 *obuf, size_t *olen)
{
	int ret = BCME_OK;
	uint16 xtlv_size = 0;
	wlc_lsa_info_t *lsa_info = (wlc_lsa_info_t *)dig->cmd_ctx;
	uint16 buflen = 0;
	uint16 timetrig;

	if (!obuf || !*olen) {
		ret = BCME_BADARG;
		goto fail;
	}

	xtlv_size = bcm_xtlv_size_for_data(sizeof(timetrig),
		BCM_XTLV_OPTION_ALIGN32);
	if (xtlv_size > *olen) {
		WL_ERROR(("wl%d: %s: short buffer length %d expected %u\n",
			lsa_info->wlc->pub->unit, __FUNCTION__, (int)*olen, xtlv_size));
		*olen = 0;
		ret = BCME_BUFTOOSHORT;
		goto fail;
	}
	buflen = *olen;

	timetrig = lsa_info->txthrtle_ampdu_dur;
	ret = bcm_pack_xtlv_entry(&obuf, &buflen,
		WL_LSA_XTLV_TXTHRTLE_AMPDU_DUR, sizeof(timetrig),
		(const uint8 *)&timetrig, BCM_XTLV_OPTION_ALIGN32);
	if (ret != BCME_OK) {
		WL_ERROR(("wl%d: %s: packing xtlv failed\n",
			lsa_info->wlc->pub->unit, __FUNCTION__));
		goto fail;
	}
	*olen = *olen - buflen;

fail:
	return ret;
}

/* "wl lsa txthrtle_ampdu_dur <>" handler */
static int
wlc_lsa_iov_set_txthrtle_ampdu_dur(const bcm_iov_cmd_digest_t *dig,
	const uint8 *ibuf, size_t ilen, uint8 *obuf, size_t *olen)
{
	int ret = BCME_OK;
	uint16 len;
	uint16 type;
	wlc_lsa_info_t *lsa_info = (wlc_lsa_info_t *)dig->cmd_ctx;
	const bcm_xtlv_t *ptlv = (const bcm_xtlv_t *)ibuf;
	const uint8 *data;

	if (!ibuf || !ilen) {
		ret = BCME_BADARG;
		goto fail;
	}
	bcm_xtlv_unpack_xtlv(ptlv, &type, &len, &data, BCM_XTLV_OPTION_ALIGN32);

	if (type != WL_LSA_XTLV_TXTHRTLE_AMPDU_DUR || !len) {
		WL_ERROR(("wl%d: %s: wrong xtlv: id %d len %d\n",
			lsa_info->wlc->pub->unit, __FUNCTION__, type, len));
		ret = BCME_BADARG;
		goto fail;
	}

	lsa_info->txthrtle_ampdu_dur = *((const uint16*)data);
fail:
	return ret;
}

/* "wl lsa loglevel" */
static int
wlc_lsa_iov_get_loglevel(const bcm_iov_cmd_digest_t *dig,
	const uint8 *ibuf, size_t ilen, uint8 *obuf, size_t *olen)
{
	int ret = BCME_OK;
	uint16 xtlv_size = 0;
	wlc_lsa_info_t *lsa_info = (wlc_lsa_info_t *)dig->cmd_ctx;
	uint16 buflen = 0;

	BCM_REFERENCE(lsa_info);

	if (!obuf || !*olen) {
		ret = BCME_BADARG;
		goto fail;
	}

	xtlv_size = bcm_xtlv_size_for_data(sizeof(lsa_loglevel),
		BCM_XTLV_OPTION_ALIGN32);

	if (xtlv_size > *olen) {
		WL_ERROR(("wl%d: %s: short buffer length %d expected %u\n",
			lsa_info->wlc->pub->unit, __FUNCTION__, (int)*olen, xtlv_size));
		*olen = 0;
		ret = BCME_BUFTOOSHORT;
		goto fail;
	}
	buflen = *olen;

	ret = bcm_pack_xtlv_entry(&obuf, &buflen, WL_LSA_XTLV_LOGLEVEL, sizeof(lsa_loglevel),
			(const uint8 *)&lsa_loglevel, BCM_XTLV_OPTION_ALIGN32);
	if (ret != BCME_OK) {
		WL_ERROR(("wl%d: %s: packing xtlv failed\n",
			lsa_info->wlc->pub->unit, __FUNCTION__));
		goto fail;
	}
	*olen = *olen - buflen;

fail:
	return ret;
}

/* "wl lsa txthrtle_ampdu_dur <>" handler */
static int
wlc_lsa_iov_set_loglevel(const bcm_iov_cmd_digest_t *dig,
	const uint8 *ibuf, size_t ilen, uint8 *obuf, size_t *olen)
{
	int ret = BCME_OK;
	uint16 len;
	uint16 type;
	wlc_lsa_info_t *lsa_info = (wlc_lsa_info_t *)dig->cmd_ctx;
	const bcm_xtlv_t *ptlv = (const bcm_xtlv_t *)ibuf;
	const uint8 *data;

	BCM_REFERENCE(lsa_info);

	if (!ibuf || !ilen) {
		ret = BCME_BADARG;
		goto fail;
	}
	bcm_xtlv_unpack_xtlv(ptlv, &type, &len, &data, BCM_XTLV_OPTION_ALIGN32);

	if (type != WL_LSA_XTLV_LOGLEVEL || !len) {
		WL_ERROR(("wl%d: %s: wrong xtlv: id %d len %d\n",
			lsa_info->wlc->pub->unit, __FUNCTION__, type, len));
		ret = BCME_BADARG;
		goto fail;
	}

	lsa_loglevel = *((const uint16*)data);
fail:
	return ret;
}

static int
wlc_lsa_prio_validate_input(wlc_info_t *wlc, const uint8 *data)
{
	lsa_type_t tmp[LL_NUM];
	int i = 0, j;

	while (data && i < LL_NUM) {
		tmp[i] =  *((const lsa_type_t  *)data);
		if (!((tmp[i] > LL_NA) && (tmp[i] < LL_NUM))) {
			WL_ERROR(("wl%d:%s:Invalid params\n",
				wlc->pub->unit, __FUNCTION__));
			return BCME_BADARG;
		}
		data = data + sizeof(lsa_type_t);
		i++;
	}

	if (i < LL_NUM) {
		WL_ERROR(("wl%d:%s:Insufficient params\n", wlc->pub->unit, __FUNCTION__));
		return BCME_BADARG;
	}

	for (i = 0; i < LL_NUM; i++) {
		for (j = i + 1; (j < LL_NUM); j++) {
			if (tmp[i] == tmp[j]) {
				WL_ERROR(("wl%d:%s:duplicate params tmp[%d] is %d\n",
					wlc->pub->unit, __FUNCTION__, i, tmp[i]));
				return BCME_BADARG;
			}
		}
	}

	return BCME_OK;
}

/* "wl lsa prio <>" handler */
static int
wlc_lsa_iov_set_prio(const bcm_iov_cmd_digest_t *dig, const uint8 *ibuf,
	size_t ilen, uint8 *obuf, size_t *olen)
{
	wlc_lsa_info_t *lsa_info = (wlc_lsa_info_t *)dig->cmd_ctx;
	wlc_info_t *wlc = lsa_info->wlc;
	int ret = BCME_OK;
	uint16 len;
	uint16 type;
	const bcm_xtlv_t *ptlv = (const bcm_xtlv_t *)ibuf;
	const uint8 *data;
	int i = 0;

	if (wlc->pub->up) {
		return BCME_NOTDOWN;
	}
	/* unpack xtlv */
	bcm_xtlv_unpack_xtlv(ptlv, &type, &len, &data, BCM_XTLV_OPTION_ALIGN32);
	if (ret != BCME_OK) {
		WL_ERROR(("wl%d: %s: unpacking xtlv buf failed %d\n",
			wlc->pub->unit, __FUNCTION__, ret));
	}

	ret = wlc_lsa_prio_validate_input(lsa_info->wlc, data);
	if (ret != BCME_OK) {
		return ret;
	}
	i = 0;
	while (data && i < LL_NUM) {
		lsa_priority[i] = *((const lsa_type_t  *)data);
		data = data + sizeof(lsa_type_t);
		i++;
	}
	return ret;
}

#ifdef WLC_LSA_DUMP_CLR
static int
wlc_lsa_clear_counters(void *ctx)
{
	wlc_info_t *wlc = ctx;
	wlc_lsa_info_t *lsa_info = (wlc_lsa_info_t *)wlc->lsa;

	/* Reset counters */
	bzero(&lsa_info->debug, sizeof(lsa_info->debug));

	return BCME_OK;
}
#else
#define wlc_lsa_clear_counters NULL
#endif /* WLC_LSA_DUMP_CLR */

/* unpack callback for lsa del config params */
static int
wlc_lsa_del_config_cbfn(void *ctx, const uint8 *data, uint16 type, uint16 len)
{
	llapi_del_params_t *ll_api_del = (llapi_del_params_t *)ctx;

	if (ctx == NULL || data == NULL) {
		return BCME_BADARG;
	}

	switch (type) {
		case WL_LSA_XTLV_STA_MAC:
			memcpy(&ll_api_del->ea, (const char *)data, ETHER_ADDR_LEN);
			break;
		case WL_LSA_XTLV_DIR:
			ll_api_del->dir = *((const ll_api_dir_t *)data);
			break;
		case WL_LSA_XTLV_TID:
			ll_api_del->tid = *data;
			break;
		case WL_LSA_XTLV_SRCID:
			ll_api_del->src_id = *((const ll_api_srcid_t *)data);
			break;
		default:
			WL_ERROR(("%s: Unknown tlv type %u\n", __FUNCTION__, type));
			break;
	}
	return BCME_OK;
}

static void
lsa_llac_config_tid(wlc_lsa_info_t *lsa_info, lsa_scb_cubby_t *scb_lsa)
{
	if (LSA_OPT(lsa_info, LSA_DETECT_AC_VO)) {
		LL_SET_TID(scb_lsa, LSA_NO_DIR, LL_AC, PRIO_8021D_VO);
	} else {
		LL_CLEAR_TID(scb_lsa, LSA_NO_DIR, LL_AC, PRIO_8021D_VO);
	}

	if (LSA_OPT(lsa_info, LSA_DETECT_AC_VI)) {
		LL_SET_TID(scb_lsa, LSA_NO_DIR, LL_AC, PRIO_8021D_VI);
	} else {
		LL_CLEAR_TID(scb_lsa, LSA_NO_DIR, LL_AC, PRIO_8021D_VI);
	}
}

static void
_lsa_clear_llapi(wlc_lsa_info_t *lsa_info, lsa_scb_cubby_t *scb_lsa,
	ll_api_dir_t dir, uint8 tid, ll_api_srcid_t src_id, bool inform_taf)
{
	wlc_info_t *wlc = lsa_info->wlc;
	ll_api_params_t **ll_params_dl = NULL;
	ll_api_params_t **ll_params_ul = NULL;
	uint8 use_tid = 0;

	/* If multi-tid enabled, use user input tid, else 0 */
	use_tid = USE_TID(tid);

	if (dir == LSA_DL || dir == LSA_NO_DIR) {
		ll_params_dl = LL_PARAMS(scb_lsa, LSA_DL, src_id);

		if (ll_params_dl[use_tid]) {
			tid = ll_params_dl[use_tid]->tid;

			/* Clear DLLSA TID and count, if set */
			LSA_CLEAR_DLLSA_TID(lsa_info, scb_lsa, tid);

			/* Free DL llapi params struct */
			MFREE(wlc->pub->osh, ll_params_dl[use_tid], sizeof(ll_api_params_t));
			ll_params_dl[use_tid] = NULL;

			LL_CLEAR_TID(scb_lsa, dir, (lsa_type_t)src_id, tid);

			/* Inform to taf module */
#ifdef WLTAF
			if (inform_taf) {
				wlc_taf_sched_state(wlc->taf_handle, LSA_FLOWID(scb_lsa),
					tid, TAF_HIGHPRIO_CLR, TAF_NO_SOURCE,
					TAF_SCHED_STATE_DL_HIGHPRIO);
			}
#endif /* WLTAF */

			/* decrement only one by one - Based on configured DL TID */
			lsa_info->llapi_configured_cnt--;
		}
	}

	if (dir == LSA_UL || dir == LSA_NO_DIR) {
		ll_params_ul = LL_PARAMS(scb_lsa, LSA_UL, src_id);

		if (ll_params_ul[use_tid]) {
			tid = ll_params_ul[use_tid]->tid;

#if defined(WL_ULMU) && defined(WL_MU_TX)
			/* clear ULMU TID and update to ulmu module */
			lsa_update_ullsa_timedtrig_params(lsa_info, scb_lsa, tid, FALSE);
#endif /* WL_ULMU && WL_MU_TX */

			/* Clear ULLSA TID and count, if set */
			LSA_CLEAR_ULLSA_TID(lsa_info, scb_lsa, tid);

			/* Free UL llapi params struct */
			MFREE(wlc->pub->osh, ll_params_ul[use_tid], sizeof(ll_api_params_t));
			ll_params_ul[use_tid] = NULL;

			LL_CLEAR_TID(scb_lsa, dir, (lsa_type_t)src_id, tid);

			/* Inform to taf module */
#ifdef WLTAF
			if (inform_taf) {
				wlc_taf_sched_state(wlc->taf_handle, LSA_FLOWID(scb_lsa),
					tid, TAF_HIGHPRIO_CLR, TAF_NO_SOURCE,
					TAF_SCHED_STATE_DL_THRTLE);
			}
#endif /* WLTAF */

			/* decrement only one by one - Based on configured UL TID */
			lsa_info->llapi_configured_cnt--;
		}
	}

	/* Restore txtrig_burst_lmt when last LLAPI is cleared */
	if (lsa_info->llapi_configured_cnt == 0 && wlc->mutx) {
		wlc_mutx_config_txtrig_burst_lmt(wlc->mutx, FALSE);
	}

	return;
}

/* Clear llapi DL/UL struct params, based on user input.
 * Clear LSA tid and inform to taf module, if enabled.
 */
static void
lsa_clear_llapi(wlc_lsa_info_t *lsa_info, lsa_scb_cubby_t *scb_lsa, ll_api_dir_t dir,
	uint8 tid, ll_api_srcid_t src_id, bool inform_taf)
{
	ll_api_srcid_t src_idx;

	src_idx = (src_id == LL_API_ALL) ? LL_API_FIRST : src_id;
	while (src_idx != LL_API_LAST) {
		ASSERT((src_idx == LL_API_HOST) || (src_idx == LL_API_ASR));
		/* Clear based on TID */
		if (tid != INVALID_TID) {
			_lsa_clear_llapi(lsa_info, scb_lsa, dir, tid, src_idx, inform_taf);
		} else {
			/* Clear all TID's, based on LSA_MTID_CONFIG flag */
			for (tid = 0; tid < LL_API_PER_TID; tid++) {
				_lsa_clear_llapi(lsa_info, scb_lsa, dir, tid, src_idx,
					inform_taf);
			}
			/* be sure next while entry is with invalid tid again */
			tid = INVALID_TID;
		}
		src_idx = (src_id == LL_API_ALL) ? src_idx + 1 : LL_API_LAST;
	}

	return;
}

/* Feature disable and deinit path:
 * Disable: Clear LSA tid and inform to taf module, if enabled.
 */
static void
lsa_clear_lsad(wlc_lsa_info_t *lsa_info, lsa_scb_cubby_t *scb_lsa, bool inform_taf)
{
	uint8 tid;

	for (tid = 0; tid < NUMPRIO; tid++) {
		/* If DLLSA tid is set, clear tid. */
		if (LSA_GET_DLLSA_TID(scb_lsa, tid)) {
			LSA_CLEAR_DLLSA_TID(lsa_info, scb_lsa, tid);
#ifdef WLTAF
			if (inform_taf) {
				wlc_taf_sched_state(lsa_info->wlc->taf_handle,
					LSA_FLOWID(scb_lsa), tid, TAF_HIGHPRIO_CLR,
					TAF_NO_SOURCE, TAF_SCHED_STATE_DL_HIGHPRIO);
			}
#endif /* WLTAF */
			/* decrement only one by one - Based on configured DL TID */
			lsa_info->llapi_configured_cnt--;
		}

		/* If ULLSA tid is set, clear tid. */
		if (LSA_GET_ULLSA_TID(scb_lsa, tid)) {
			LSA_CLEAR_ULLSA_TID(lsa_info, scb_lsa, tid);
#ifdef WLTAF
			if (inform_taf) {
				wlc_taf_sched_state(lsa_info->wlc->taf_handle,
					LSA_FLOWID(scb_lsa), tid, TAF_HIGHPRIO_CLR,
					TAF_NO_SOURCE, TAF_SCHED_STATE_DL_THRTLE);
			}
#endif /* WLTAF */
			/* decrement only one by one - Based on configured UL TID */
			lsa_info->llapi_configured_cnt--;
		}
	}

	/* Restore txtrig_burst_lmt when last LLAPI is cleared */
	if (lsa_info->llapi_configured_cnt == 0 && lsa_info->wlc->mutx) {
		wlc_mutx_config_txtrig_burst_lmt(lsa_info->wlc->mutx, FALSE);
	}

	return;
}

/* Clear All STA llapi configured params */
static void
lsa_clearall_llapi_config_params(wlc_lsa_info_t *lsa_info, ll_api_srcid_t src_id)
{
	lsa_scb_cubby_t *scb_lsa;
	struct scb_iter scbiter;
	struct scb *scb;

	FOREACHSCB(lsa_info->wlc->scbstate, &scbiter, scb) {
		if (!SCB_ASSOCIATED(scb)) {
			continue;
		}
		scb_lsa = SCB_LSA_CUBBY(lsa_info, scb);
		lsa_clear_llapi(lsa_info, scb_lsa, LSA_NO_DIR, INVALID_TID, src_id, TRUE);
#ifdef WDS_FREXP
		if (SCB_WDS(scb)) {
			wds_rsb_t* rsb = NULL;
			rsb = wlc_wds_rsb_lkp(scb);
			while (rsb) {
				scb_lsa = RSB_LSA_CUBBY(rsb);
				if (scb_lsa) {
					lsa_clear_llapi(lsa_info, scb_lsa, LSA_NO_DIR, INVALID_TID,
						LL_API_ALL, TRUE);
				}
				rsb = rsb->next;
			}
		}
#endif /* WDS_FREXP */
	}
}

/* "wl lsa del <>" handler */
static int
wlc_lsa_iov_set_lsa_del(const bcm_iov_cmd_digest_t *dig, const uint8 *ibuf,
	size_t ilen, uint8 *obuf, size_t *olen)
{
	int ret = BCME_OK;
	wlc_lsa_info_t *lsa_info = (wlc_lsa_info_t *)dig->cmd_ctx;
	llapi_del_params_t *ll_api_del = NULL;
	lsa_scb_cubby_t *scb_lsa;
	struct scb *scb;
#ifdef WDS_FREXP
	wds_rsb_t *rsb = NULL;
#endif /* WDS_FREXP */

	if (!ibuf || !ilen) {
		ret = BCME_BADARG;
		goto fail;
	}

	/* Allocate the memory */
	ll_api_del = (llapi_del_params_t *) MALLOCZ(lsa_info->wlc->pub->osh,
		sizeof(llapi_del_params_t));
	if (!ll_api_del) {
		WL_ERROR(("wl%d: %s: MALLOC failed, malloced %d bytes\n",
			lsa_info->wlc->pub->unit, __FUNCTION__,
			MALLOCED(lsa_info->wlc->osh)));
		ret = BCME_NOMEM;
		goto fail;
	}

	/* Initialized TID to -1 and DIR to 0, based on user input will clear the params */
	ll_api_del->tid = INVALID_TID;
	ll_api_del->dir = LSA_NO_DIR;
	ll_api_del->src_id = LL_API_ALL;

	/* unpack xtlv */
	ret = bcm_unpack_xtlv_buf(ll_api_del, ibuf, ilen, BCM_XTLV_OPTION_ALIGN32,
		wlc_lsa_del_config_cbfn);
	if (ret != BCME_OK) {
		WL_ERROR(("wl%d: %s: unpacking xtlv buf failed %d\n",
			lsa_info->wlc->pub->unit, __FUNCTION__, ret));
		goto fail;
	}

	/* Input ether address is BCAST, delete all STA MAC LLAPI config params */
	if (ETHER_ISBCAST(&ll_api_del->ea)) {
		lsa_clearall_llapi_config_params(lsa_info, ll_api_del->src_id);
		goto fail;
	}

	/* Find the given input EA address in the list */
	scb = wlc_scbapfind(lsa_info->wlc, &ll_api_del->ea);
	if (!scb) {
#ifdef WDS_FREXP
		rsb = wlc_wds_rsb_lkup_by_mac(lsa_info->wlc, &ll_api_del->ea);
		if (!rsb)
#endif /* WDS_FREXP */
		{
			WL_ERROR(("wl%d: %s: Given Input EA:"MACF
				" address is not found in the association list\n",
				lsa_info->wlc->pub->unit, __FUNCTION__,
				ETHER_TO_MACF(ll_api_del->ea)));
			ret = BCME_NOTASSOCIATED;
			goto fail;
		}
	}

	scb_lsa = LSA_CUBBY(lsa_info, scb, rsb);

	if (!scb_lsa || !SCB_ASSOCIATED(scb_lsa->scb)) {
		WL_ERROR(("%s %s: LSA SCB VALIDATION FAILED\n", SCB_PFX(scb), __FUNCTION__));
		ret = BCME_ERROR;
		goto fail;
	}

	/* Free DL/UL llapi param struct, based on user input */
	lsa_clear_llapi(lsa_info, scb_lsa, ll_api_del->dir, ll_api_del->tid,
		ll_api_del->src_id, TRUE);

fail:
	if (ll_api_del) {
		MFREE(lsa_info->wlc->pub->osh, ll_api_del, sizeof(llapi_del_params_t));
	}
	return ret;
}

/* If llapi params is available, then only pack else ignore */
static int
lsa_llapi_pack_sta_list_info(wlc_lsa_info_t *lsa_info, uint8 *obuf, uint16 *buflen,
	ll_api_params_t *ll_params)
{
	int ret = BCME_OK;
	uint err = 0;

	/* sta mac param */
	ret = bcm_pack_xtlv_entry(&obuf, buflen, WL_LSA_XTLV_STA_MAC,
		ETHER_ADDR_LEN, (uint8 *)&ll_params->ea, BCM_XTLV_OPTION_ALIGN32);
	if (ret != BCME_OK) {
		err = 1;
		goto fail;
	}

	/* dir param */
	ret = bcm_pack_xtlv_entry(&obuf, buflen, WL_LSA_XTLV_DIR,
		sizeof(ll_params->dir), (uint8 *)&ll_params->dir, BCM_XTLV_OPTION_ALIGN32);
	if (ret != BCME_OK) {
		err = 2;
		goto fail;
	}

	/* tid param */
	ret = bcm_pack_xtlv_entry(&obuf, buflen, WL_LSA_XTLV_TID,
		sizeof(ll_params->tid), (uint8 *)&ll_params->tid, BCM_XTLV_OPTION_ALIGN32);
	if (ret != BCME_OK) {
		err = 3;
		goto fail;
	}

	/* minimum service interval param */
	ret = bcm_pack_xtlv_entry(&obuf, buflen, WL_LSA_XTLV_MIN_SERVINTRVL,
		sizeof(ll_params->min_servintrvl), (uint8 *)&ll_params->min_servintrvl,
		BCM_XTLV_OPTION_ALIGN32);
	if (ret != BCME_OK) {
		err = 4;
		goto fail;
	}

	/* maximum service interval param */
	ret = bcm_pack_xtlv_entry(&obuf, buflen, WL_LSA_XTLV_MAX_SERVINTRVL,
		sizeof(ll_params->max_servintrvl), (uint8 *)&ll_params->max_servintrvl,
		BCM_XTLV_OPTION_ALIGN32);
	if (ret != BCME_OK) {
		err = 5;
		goto fail;
	}

	/* maximum msdu size param */
	ret = bcm_pack_xtlv_entry(&obuf, buflen, WL_LSA_XTLV_MAX_MSDU_SIZE,
		sizeof(ll_params->max_msdu_size), (uint8 *)&ll_params->max_msdu_size,
		BCM_XTLV_OPTION_ALIGN32);
	if (ret != BCME_OK) {
		err = 6;
		goto fail;
	}

	/* mean data rate param */
	ret = bcm_pack_xtlv_entry(&obuf, buflen, WL_LSA_XTLV_MEAN_DATARATE,
		sizeof(ll_params->mean_datarate), (uint8 *)&ll_params->mean_datarate,
		BCM_XTLV_OPTION_ALIGN32);
	if (ret != BCME_OK) {
		err = 7;
		goto fail;
	}

	/* burst size param */
	ret = bcm_pack_xtlv_entry(&obuf, buflen, WL_LSA_XTLV_BURST_SIZE,
		sizeof(ll_params->burst_size), (uint8 *)&ll_params->burst_size,
		BCM_XTLV_OPTION_ALIGN32);
	if (ret != BCME_OK) {
		err = 8;
		goto fail;
	}

	/* msdu lifetime param */
	ret = bcm_pack_xtlv_entry(&obuf, buflen, WL_LSA_XTLV_MSDU_LIFETIME,
		sizeof(ll_params->msdu_lifetime), (uint8 *)&ll_params->msdu_lifetime,
		BCM_XTLV_OPTION_ALIGN32);
	if (ret != BCME_OK) {
		err = 9;
		goto fail;
	}

	/* source id param */
	ret = bcm_pack_xtlv_entry(&obuf, buflen, WL_LSA_XTLV_SRCID,
		sizeof(ll_params->src_id), (uint8 *)&ll_params->src_id,
		BCM_XTLV_OPTION_ALIGN32);
	if (ret != BCME_OK) {
		err = 10;
		goto fail;
	}

fail:
	if (err != 0) {
		WL_ERROR(("wl%d: %s: packing xtlv failed at err:%u, ret:%d\n",
			lsa_info->wlc->pub->unit, __FUNCTION__, err, ret));
	}
	return ret;
}

static int
wlc_lsa_iov_get_sta_list_ex(wlc_lsa_info_t *lsa_info, lsa_scb_cubby_t *scb_lsa, const uint8 *ibuf,
	size_t ilen, uint8 *obuf, size_t *olen, uint16 *buflen)
{
	int ret = BCME_OK;
	uint8 use_tid = 0;
	uint16 update_len = 0;
	ll_api_params_t *ll_params;

	if (!scb_lsa || !SCB_ASSOCIATED(scb_lsa->scb)) {
		return ret;
	}

	/* loop based on LSA_MTID_CONFIG flag check */
	for (use_tid = 0; use_tid < LL_API_PER_TID; use_tid++) {
		if (scb_lsa->ll_add_dl[use_tid]) {
			ll_params = scb_lsa->ll_add_dl[use_tid];
			if ((ll_params->dir == LSA_DL)) {
				update_len = (*olen - *buflen);
				ret = lsa_llapi_pack_sta_list_info(lsa_info, obuf,
					buflen, ll_params);
				if (ret != BCME_OK) {
					goto fail;
				}
				/* Update len, based on packing params */
				update_len = (*olen - *buflen) - update_len;
				obuf += update_len;
			}
		}
		if (scb_lsa->ll_add_ul[use_tid]) {
			ll_params = scb_lsa->ll_add_ul[use_tid];
			if ((ll_params->dir == LSA_UL)) {
				update_len = (*olen - *buflen);
				ret = lsa_llapi_pack_sta_list_info(lsa_info, obuf,
					buflen, ll_params);
				if (ret != BCME_OK) {
					goto fail;
				}
				/* Update len, based on packing params */
				update_len = (*olen - *buflen) - update_len;
				obuf += update_len;
			}
		}

		if (scb_lsa->ll_asr_dl[use_tid]) {
			ll_params = scb_lsa->ll_asr_dl[use_tid];
			if ((ll_params->dir == LSA_DL)) {
				update_len = (*olen - *buflen);
				ret = lsa_llapi_pack_sta_list_info(lsa_info, obuf,
						buflen, ll_params);
				if (ret != BCME_OK) {
					goto fail;
				}
				/* Update len, based on packing params */
				update_len = (*olen - *buflen) - update_len;
				obuf += update_len;
			}
		}
		if (scb_lsa->ll_asr_ul[use_tid]) {
			ll_params = scb_lsa->ll_asr_ul[use_tid];
			if ((ll_params->dir == LSA_UL)) {
				update_len = (*olen - *buflen);
				ret = lsa_llapi_pack_sta_list_info(lsa_info, obuf,
						buflen, ll_params);
				if (ret != BCME_OK) {
					goto fail;
				}
				/* Update len, based on packing params */
				update_len = (*olen - *buflen) - update_len;
				obuf += update_len;
			}
		}
	}

fail:
	return ret;
}

/* "wl lsa list" handler */
static int
wlc_lsa_iov_get_sta_list(const bcm_iov_cmd_digest_t *dig, const uint8 *ibuf,
	size_t ilen, uint8 *obuf, size_t *olen)
{
	int ret = BCME_OK;
	uint16 xtlv_size = 0;
	wlc_lsa_info_t *lsa_info = (wlc_lsa_info_t *)dig->cmd_ctx;
	uint16 buflen = 0;
	lsa_scb_cubby_t *scb_lsa;
	struct scb_iter scbiter;
	struct scb *scb;
	uint16 update_len = 0;

	if (!obuf || !*olen) {
		ret = BCME_BADARG;
		goto fail;
	}

	xtlv_size = bcm_xtlv_size_for_data(0, BCM_XTLV_OPTION_ALIGN32);
	if (xtlv_size > *olen) {
		WL_ERROR(("wl%d: %s: short buffer length %d expected %u\n",
			lsa_info->wlc->pub->unit, __FUNCTION__, (int)*olen, xtlv_size));
		*olen = 0;
		ret = BCME_BUFTOOSHORT;
		goto fail;
	}
	buflen = *olen;

	FOREACHSCB(lsa_info->wlc->scbstate, &scbiter, scb) {
		scb_lsa = SCB_LSA_CUBBY(lsa_info, scb);
		update_len = (*olen - buflen);
		if ((ret = wlc_lsa_iov_get_sta_list_ex(lsa_info, scb_lsa, ibuf, ilen, obuf, olen,
			&buflen)) != BCME_OK) {
			goto fail;
		}
		update_len = (*olen - buflen) - update_len;
		obuf += update_len;

#ifdef WDS_FREXP
		if (SCB_WDS(scb)) {
			wds_rsb_t* rsb = NULL;
			rsb = wlc_wds_rsb_lkp(scb);
			while (rsb) {
				scb_lsa = RSB_LSA_CUBBY(rsb);
				update_len = (*olen - buflen);
				if ((ret = wlc_lsa_iov_get_sta_list_ex(lsa_info, scb_lsa, ibuf,
					ilen, obuf, olen, &buflen)) != BCME_OK) {
					goto fail;
				}
				update_len = (*olen - buflen) - update_len;
				obuf += update_len;
				rsb = rsb->next;
			}
		}
#endif /* WDS_FREXP */
	}

	*olen = *olen - buflen;
fail:
	if (ret != BCME_OK) {
		WL_ERROR(("wl%d: %s: packing sta list info xtlv failed\n",
			lsa_info->wlc->pub->unit, __FUNCTION__));
	}
	return ret;
}

static int
wlc_lsa_scbcubby_init(void *handle, struct scb *scb)
{
	wlc_lsa_info_t *lsa_info = (wlc_lsa_info_t *) handle;
	lsa_scb_cubby_t *scb_lsa;

	ASSERT(lsa_info != NULL);

	scb_lsa = SCB_LSA_CUBBY(lsa_info, scb);

	scb_lsa->scb = scb;

	/* config tid based on llac options */
	lsa_llac_config_tid(lsa_info, scb_lsa);

	return BCME_OK;
}

static void
wlc_lsa_scbcubby_deinit(void *handle, struct scb *scb)
{
	wlc_lsa_info_t *lsa_info = (wlc_lsa_info_t *) handle;
	lsa_scb_cubby_t *scb_lsa;
	wlc_info_t *wlc;

	ASSERT(lsa_info != NULL);

	wlc = lsa_info->wlc;
	scb_lsa = SCB_LSA_CUBBY(lsa_info, scb);

	/* Free DL and UL llapi params struct */
	lsa_clear_lsad(lsa_info, scb_lsa, FALSE);
	lsa_clear_llapi(lsa_info, scb_lsa, LSA_NO_DIR, INVALID_TID, LL_API_ALL, FALSE);

	/* Free tx stored stats - if allocated */
	if (scb_lsa->txstore) {
		MFREE(wlc->pub->osh, scb_lsa->txstore, sizeof(lsa_txstore_stats_t));
	}

	/* Free rx stored stats - if allocated */
	if (scb_lsa->rxstore) {
		MFREE(wlc->pub->osh, scb_lsa->rxstore, sizeof(lsa_rxstore_stats_t));
	}
}

#ifdef WDS_FREXP
void*
wlc_lsa_rsbcubby_init(wlc_info_t *wlc, struct scb *scb, void *prsb)
{
	wlc_lsa_info_t *lsa_info = wlc->lsa;
	lsa_scb_cubby_t *scb_lsa;
	wds_rsb_t *rsb = (wds_rsb_t*) prsb;

	ASSERT(lsa_info != NULL);
	ASSERT(rsb != NULL);
	ASSERT(scb != NULL);

	scb_lsa = (lsa_scb_cubby_t *)MALLOCZ(wlc->osh, sizeof(lsa_scb_cubby_t));

	if (scb_lsa != NULL) {
		scb_lsa->scb = scb;
		scb_lsa->rsb = rsb;
		rsb->lsa_sec_cubby = scb_lsa;

		/* config tid based on llac options */
		lsa_llac_config_tid(lsa_info, scb_lsa);
	}

	return scb_lsa;
}

void
wlc_lsa_rsbcubby_deinit(wlc_info_t *wlc, void *prsb)
{
	wlc_lsa_info_t *lsa_info = wlc->lsa;
	wds_rsb_t *rsb = (wds_rsb_t*) prsb;
	lsa_scb_cubby_t *scb_lsa = NULL;

	ASSERT(lsa_info != NULL);

	wlc = lsa_info->wlc;
	scb_lsa = RSB_LSA_CUBBY(rsb);

	/* If we do have a cubby, clean up. */
	if (scb_lsa) {
		/* Free DL and UL llapi params struct */
		lsa_clear_lsad(lsa_info, scb_lsa, FALSE);
		lsa_clear_llapi(lsa_info, scb_lsa, LSA_NO_DIR, INVALID_TID, LL_API_ALL, FALSE);

		/* Free tx stored stats - if allocated */
		if (scb_lsa->txstore) {
			MFREE(wlc->pub->osh, scb_lsa->txstore, sizeof(lsa_txstore_stats_t));
		}

		/* Free rx stored stats - if allocated */
		if (scb_lsa->rxstore) {
			MFREE(wlc->pub->osh, scb_lsa->rxstore, sizeof(lsa_rxstore_stats_t));
		}

		MFREE(wlc->osh, scb_lsa, sizeof(lsa_scb_cubby_t));
	}

	return;
}
#endif /* WDS_FREXP */

static int
wlc_lsa_up(void *ctx)
{
	wlc_lsa_info_t *lsa_info = ctx;

	if (lsa_info == NULL) {
		WL_ERROR(("wlc_lsa_up: lsa_info struct is NULL\n"));
		return BCME_ERROR;
	}

	/* Set the default lsa opt flags */
	lsa_info->options = LSA_OPT_DEFAULTS;
	if (LSA_OPT(lsa_info, LSA_METHOD_TXTHRTL)) {
		lsa_update_bmac_txthrottle(lsa_info);
	}

	return BCME_OK;
}

#if defined(WL_ULMU)
/* decide to set or clear the minulusers override of ULMU module based on
 * channel is busy or not based on chanim_stats.
 */
static void
lsa_update_minulusersovr(wlc_lsa_info_t *lsa_info, bool setlsa)
{
	wlc_ulmu_info_t * ulmu = lsa_info->wlc->ulmu;
	uint8 busy_state, rxbusy_state;
	bool stas_not_admitted = FALSE, set_minulovr =  FALSE;
	uint16 he_admitted_users = 0, eht_admitted_users = 0;
	uint16 admittable_cnt = 0;
#ifdef WL_MLO
	wlc_info_t *wlc = lsa_info->wlc;
	struct scb_iter scbiter;
	struct scb *scb;
#endif /* WL_MLO */
	bool check1_set_minulovr = FALSE, minulovr_enab_checks = FALSE;

	ASSERT(ulmu != NULL);

	wlc_ulmu_chanim_query(ulmu, &busy_state, &rxbusy_state, NULL, NULL);
	wlc_ulmu_get_sta_cnt(ulmu, &he_admitted_users, &eht_admitted_users, &admittable_cnt);

	/* Check STA's are admitted in EHT/HE feature */
	if ((lsa_info->he_associated && !he_admitted_users) ||
		(lsa_info->eht_associated && !eht_admitted_users)) {
		stas_not_admitted = TRUE;
	}

	/* Legacy non ML case - minulover enab consider in below scenarios:
	 * 1. RX High busy.
	 * 2. RX LOW busy + DL LIA active + ullsa count > 0.
	 * 3. Total very high busy + DL LIA active + ullsa count > 0.
	 */
	minulovr_enab_checks = MINULOVR_OVERALL_BUSYNESS_ENAB_CHECKS(busy_state,
		rxbusy_state, lsa_info);

	if (stas_not_admitted && (admittable_cnt > 0) && minulovr_enab_checks) {
		check1_set_minulovr = TRUE;
	}

	/* If at least 1 non ML UL LSA SCB is present, then take legacy path.
	 * else if role is MAP and it is participating, apply MINULOVR based on
	 * check1_set_minulovr.
	 * else if role is AAP, apply MINULOVR based on check1_set_minulovr
	 * else set set_minulovr to FALSE.
	 */
	set_minulovr = check1_set_minulovr;
#ifdef WL_MLO
	FOREACHSCB(wlc->scbstate, &scbiter, scb) {
		bool ml_participate_map_check = FALSE;
		bool ml_aap_check, nonml_check;
		lsa_scb_cubby_t *scb_lsa;

		if (!SCB_ASSOCIATED(scb)) {
			continue;
		}

		nonml_check = !SCB_MLO_CAP(scb); /* Can be MAP or AAP */

		if (WLC_IS_MLC_MAIN(wlc) && SCB_MLO_CAP(scb)) {
			ml_participate_map_check = wlc_mlo_is_link_supported_by_scb(wlc,
				scb, MLO_MAP_LINKID);
		}
		ml_aap_check = SCB_MLO_CAP(scb) && WLC_IS_MLC_AAP(wlc);

		BCM_REFERENCE(scb_lsa);
		scb_lsa = SCB_LSA_CUBBY(lsa_info, scb);
		LSA_TRACE(("%s:"MACF" set_minulovr:%d, nonml:%d, ml_participate_map:%d, ml_aap:%d "
			"scb_lsa->ullsa:%d\n", __FUNCTION__, ETHER_TO_MACF(scb->ea), set_minulovr,
			nonml_check, ml_participate_map_check, ml_aap_check, scb_lsa->ullsa));

		/* TODO: Need to also check if TID is mapped &
		 * link is in use (not in Powersave etc)
		 */

		if ((nonml_check || ml_participate_map_check || ml_aap_check)) {
			/* break and use default set_minulovr value */
			set_minulovr = check1_set_minulovr;
			break;
		} else {
			/* Rest of the case, set set_minulovr to FALSE */
			set_minulovr = FALSE;
		}
	}
#endif /* WL_MLO */

	/* setting minuluser_override=1, to admit UL LIA/LSA */
	if (setlsa && set_minulovr && !lsa_info->minulovr_active) {
		wlc_ulmu_minulusrsovr_set(ulmu, TRUE);
		lsa_info->minulovr_active = TRUE;
		lsa_info->debug.lsa_minul_cnt++;
	} else if ((!setlsa || !minulovr_enab_checks) && lsa_info->minulovr_active) {
	 /* clearing minuluser_override=1 criteria, falls to default mode */
		wlc_ulmu_minulusrsovr_set(ulmu, FALSE);
		lsa_info->minulovr_active = FALSE;
		lsa_info->debug.lsa_minul_cnt++;
	}
}
#endif /* WL_ULMU */

static bool
lsad_dl_check_traffic_stats(wlc_lsa_info_t *lsa_info,
#ifdef WLTAF
	taf_traffic_stats_t *stats,
#else
	lsa_traffic_stats_t *stats,
#endif /* WLTAF */
	lsa_scb_cubby_t *scb_lsa, uint8 tid)
{
	bool ret = FALSE;

	/* Return, if lsa detection flag disabled */
	if (!LSA_OPT(lsa_info, LSA_DETECT)) {
		return ret;
	}

	/* LSA-D Access Category: (Set TID only when below criteria as matched)
	 * AC_BE Enabled, & thresh limits and traffic stats are matched.
	 * AC_VI Disabled, & thresh limits and traffic stats are matched.
	 * AC_VO Disabled, & thresh limits and traffic stats are matched.
	 */
	if ((LSA_AC_BE_ENABLED(lsa_info, tid)) ||
		(!(LSA_OPT(lsa_info, LSA_DETECT_AC_VI)) && (LSA_AC_VI_TID_MATCHED(tid))) ||
		(!(LSA_OPT(lsa_info, LSA_DETECT_AC_VO)) && (LSA_AC_VO_TID_MATCHED(tid)))) {
		if ((stats->dl.per_second.npkts > LSA_PPS_LOWTHRESH) ||
			(LSA_GET_LOWPPS_CHECK_COND(scb_lsa, tid, stats->dl.per_second.npkts,
			LSA_DL))) {
			if ((stats->dl.per_second.Kbits < LSA_TPUT_THRESH(lsa_info)) ||
				((stats->dl.per_second.npkts < LSA_PPS_THRESH(lsa_info)) &&
				(stats->dl.release.npacket_len < LSA_PKT_LEN_THRESH(lsa_info)))) {
				ret = TRUE;
			}
		}
	}

	return ret;
}

#if defined(WL_ULMU) && defined(WL_MU_TX)
static bool
lsad_ul_check_traffic_stats(wlc_lsa_info_t *lsa_info,
#ifdef WLTAF
	taf_traffic_stats_t *stats,
#else
	lsa_traffic_stats_t *stats,
#endif /* WLTAF */
	lsa_scb_cubby_t *scb_lsa, uint8 tid)
{
	bool ret = FALSE;

	/* Return, if lsa detection flag disabled */
	if (!LSA_OPT(lsa_info, LSA_DETECT)) {
		return ret;
	}

	/* LSA-D Access Category: (Set TID only when below criteria as matched)
	 * AC_BE Enabled, & thresh limits and traffic stats are matched.
	 * AC_VI Disabled, & thresh limits and traffic stats are matched.
	 * AC_VO Disabled, & thresh limits and traffic stats are matched.
	 */
	if ((LSA_AC_BE_ENABLED(lsa_info, tid)) ||
		(!(LSA_OPT(lsa_info, LSA_DETECT_AC_VI)) && (LSA_AC_VI_TID_MATCHED(tid))) ||
		(!(LSA_OPT(lsa_info, LSA_DETECT_AC_VO)) && (LSA_AC_VO_TID_MATCHED(tid)))) {
		if (stats->rx.mon.Kbits && ((stats->rx.mon.ppkts > LSA_PPS_LOWTHRESH) ||
			(LSA_GET_LOWPPS_CHECK_COND(scb_lsa, tid, stats->rx.mon.ppkts, LSA_UL)))) {
			if ((stats->rx.mon.Kbits < LSA_TPUT_THRESH(lsa_info)) ||
				((stats->rx.mon.ppkts < LSA_PPS_THRESH(lsa_info)) &&
				(stats->rx.pktlen.used < LSA_PKT_LEN_THRESH(lsa_info)))) {
				ret = TRUE;
			}
		}
	}

	return ret;
}
#endif /* WL_ULMU && WL_MU_TX */

static bool
lsa_llac_traffic_active(lsa_scb_cubby_t *scb_lsa, lsa_trf_stats_t *stats)
{
	bool ret = FALSE;
	uint8 dl_tid = 0;
	uint8 ul_tid = 0;
	int i;

	dl_tid = DL_TRAFFIC_ACTIVE(scb_lsa, LL_AC, stats);
	ul_tid = UL_TRAFFIC_ACTIVE(scb_lsa, LL_AC, stats);

	/* Check for VI and VO case, TID starts from 4-7 */
	for (i = 4; i < NUMPRIO; i++) {
		if (dl_tid && (dl_tid & (1 << i))) {
			if (stats->dl_stats[i].dl.per_second.npkts > LSA_PPS_LOWTHRESH) {
				ret = TRUE;
				break;
			}
		}

		if (ul_tid && (ul_tid & (1 << i))) {
			if (stats->ul_stats[i].rx.mon.ppkts > LSA_PPS_LOWTHRESH) {
				ret = TRUE;
				break;
			}
		}
	}

	return ret;
}

static lsa_type_t
lsa_get_cur_ll_source(wlc_lsa_info_t *lsa_info, lsa_scb_cubby_t *scb_lsa,
	lsa_trf_stats_t *trf_stats)
{
	wlc_info_t *wlc = lsa_info->wlc;
	struct scb *scb = scb_lsa->scb;
	lsa_type_t source = LL_NA;
	uint8 lsa_idx;

	BCM_REFERENCE(wlc);
	BCM_REFERENCE(scb);

	for (lsa_idx = 0; lsa_idx < ARRAYSIZE(lsa_priority); lsa_idx++) {
		switch (lsa_priority[lsa_idx]) {
			case LL_API:
				if (IS_TRAFFIC_ACTIVE(scb_lsa, LL_API, trf_stats)) {
					source = LL_API;
				}
				break;

			case LL_ASR:
#ifdef WL_QOSMGMT
				if ((wlc_qosmgmt_asr_enabled(wlc->qosmgmt, scb->bsscfg) ||
					wlc_qosmgmt_scs_qoschar_enabled(wlc->qosmgmt,
					scb->bsscfg)) &&
					IS_TRAFFIC_ACTIVE(scb_lsa, LL_ASR, trf_stats)) {
					source = LL_ASR;
				}
#endif /* WL_QOSMGMT */
				break;

			case LL_AC:
				if (((LSA_OPT(lsa_info, LSA_DETECT_AC_VI)) ||
					(LSA_OPT(lsa_info, LSA_DETECT_AC_VO))) &&
					IS_LLAC_TRAFFIC_ACTIVE(scb_lsa, trf_stats)) {
					source = LL_AC;
				}
				break;

			case LL_PKT:
				if (LSA_OPT(lsa_info, LSA_DETECT)) {
					source = LL_PKT;
				}
				break;

			default:
				ASSERT(0);
				break;
		}

		if (source != LL_NA) {
			break;
		}
	}

	return source;
}

/* DL/UL: Per TID - bit map low PPS counter increment */
static void
lsa_inc_lowpps_thresh_count(lsa_scb_cubby_t *scb_lsa, uint8 tid, ll_api_dir_t dir)
{
	uint32 mod;

	/* GET TID map bit info */
	mod = LSA_GET_TID_LOWPPS_THRESH_COUNT(scb_lsa->lsa_toggle_count, tid, dir);

	/* Count Increment */
	if (mod <= LSA_ASSIGN_BITS) {
		mod = (mod + 1) & (LSA_TOGGLE_MASK);
	}

	/* clear only TID specified bit map */
	LSA_CLEAR_TID_LOWPPS_THRESH_COUNT(scb_lsa, tid, dir);

	/* update lsa TID specified toggle count */
	LSA_SET_TID_LOWPPS_THRESH_COUNT(scb_lsa, tid, mod, dir);
}

/* 1. update dl and ul stats
 * 2. generate active tid bitmap for dl and ul
 * 3. return lsa source for scb, based on traffic
 */
static void
lsa_update_stats_source(wlc_lsa_info_t *lsa_info, lsa_scb_cubby_t *scb_lsa,
	lsa_trf_stats_t *trf_stats)
{
	wlc_info_t *wlc = lsa_info->wlc;
	struct scb *scb = scb_lsa->scb;
#ifdef WLTAF
	taf_traffic_stats_t *stats;
#else
	lsa_traffic_stats_t *stats;
#endif /* WLTAF */
	uint8 tid;
	bool low_pps_check;

	bzero(trf_stats, sizeof(*trf_stats));

#ifdef WL_MLO
	/* Non-MLO role(AAP case), no need to get taf traffic stats for ML SCBs - return */
	if (SCB_MLO_CAP(scb) && !WLC_IS_MLC_MAIN(wlc)) {
		trf_stats->tid_active_dl = scb_lsa->dllsa;
		trf_stats->tid_active_ul = scb_lsa->ullsa;
		trf_stats->src_type = scb_lsa->src_type;
		return;
	}
#endif /* WL_MLO */

	/* From here onwards, execution continuous for
	 * 1) MAP with ML or non ML SCBs or 2) non MLO build AP 3) AAP for non ML SCBs
	 */

	for (tid = 0; tid < NUMPRIO; tid++) {

		/* Ignore AC_BK TID's traffic flow */
		if (LSA_AC_BK_TID_MATCHED(tid)) {
			continue;
		}

		if (LSA_OPT(wlc->lsa, LLAPI_PPS_OVERRIDE)) {
			if ((scb_lsa->config_tid_dl[LL_API] & (1 << tid)) ||
				(scb_lsa->config_tid_dl[LL_ASR]) & (1 << tid)) {
				trf_stats->tid_active_dl |= (1 << tid);
			}
			if ((scb_lsa->config_tid_ul[LL_API] & (1 << tid)) ||
				(scb_lsa->config_tid_ul[LL_ASR]) & (1 << tid)) {
				trf_stats->tid_active_ul |= (1 << tid);
			}
		}

		/* update dl stats and active tid bitmap */
		stats = &trf_stats->dl_stats[tid];
		if (wlc_lsa_get_txstats(lsa_info, scb_lsa, tid, stats) == BCME_OK) {
			low_pps_check = LSA_GET_LOWPPS_CHECK_COND(scb_lsa, tid,
				stats->dl.per_second.npkts, LSA_DL);
			if ((stats->active == TRUE) && ((stats->dl.per_second.npkts >
				LSA_PPS_LOWTHRESH) || low_pps_check)) {
				trf_stats->tid_active_dl |= (1 << tid);

				/* Check will be applicable only for lessthan PPS THRESH
				 * in WD path
				 */
				if (lsa_info->in_watchdog) {
					if (low_pps_check) {
						LSA_INC_LOWPPS_THRESH_COUNT(scb_lsa, tid, LSA_DL);
					} else {
						LSA_CLEAR_TID_LOWPPS_THRESH_COUNT(scb_lsa, tid,
							LSA_DL);
					}
				}
			}
		}

		/* update ul stats and active tid bitmap */
		stats = &trf_stats->ul_stats[tid];
		if (wlc_lsa_get_rxstats(lsa_info, scb, tid, stats) == BCME_OK) {
			low_pps_check = LSA_GET_LOWPPS_CHECK_COND(scb_lsa, tid,
				stats->rx.mon.ppkts, LSA_UL);
			if (stats->active == TRUE &&
				((stats->rx.mon.ppkts > LSA_PPS_LOWTHRESH) || low_pps_check)) {
				trf_stats->tid_active_ul |= (1 << tid);

				/* Check will be applicable only for lessthan PPS THRESH
				 * in WD path
				 */
				if (lsa_info->in_watchdog) {
					if (low_pps_check) {
						LSA_INC_LOWPPS_THRESH_COUNT(scb_lsa, tid, LSA_UL);
					} else {
						LSA_CLEAR_TID_LOWPPS_THRESH_COUNT(scb_lsa, tid,
							LSA_UL);
					}
				}

				/* UL LSA STA ADMIT check for low PPS */
				if (stats->rx.mon.ppkts > LSA_ULLSA_ADMT_PPS_TRSH) {
					trf_stats->ullsasta_pps_admitcheck |= (1 << tid);
				}
			}
		}
	}

	/* update lsa source for scb */
	if (HE_FEATURES_MIN_REQ(wlc->pub->he_features)) {
		trf_stats->src_type = lsa_get_cur_ll_source(lsa_info, scb_lsa, trf_stats);
	}

	return;
}

static bool
lsa_txthrtle_enab_check_tid(wlc_lsa_info_t *lsa, lsa_scb_cubby_t *scb_lsa, flow_t dir, uint8 tid)
{
	bool check1 = FALSE, check2 = FALSE, enable = FALSE;
	uint8 rxbusy_state_inbss;

	check1 = LSA_GET_DLLSA_TID(scb_lsa, tid) && LSA_GET_ULLSA_TID(scb_lsa, tid);

	/* Check if STA is ADMTD to HE or EHT.
	 * If ADMTD return, else apply Txthrottle technique (if criteria matches)
	 */
	if (check1 && (SCB_HE_ULMU_ADM(scb_lsa->scb) || SCB_EHT_ULMU_ADM(scb_lsa->scb))) {
		return FALSE;
	}

	/* If check1 is true, then only verify check2 cond. */
	if (check1) {
		wlc_ulmu_chanim_query(lsa->wlc->ulmu, NULL, NULL, &rxbusy_state_inbss, NULL);
		check2 = (LIA_ACTIVE(lsa, dir) || MINULOVR_ACTIVE(lsa) ||
			(rxbusy_state_inbss == ULMU_CHANIM_HIGH_BUSY));
	}

	enable = (check1 && check2) ? TRUE : FALSE;

	return enable;
}

static void
lsa_apply_txthrtle_enab_field(wlc_lsa_info_t *lsa_info, lsa_scb_cubby_t *scb_lsa, uint8 tid)
{
	if (lsa_txthrtle_enab_check_tid(lsa_info, scb_lsa, DL, tid) &&
			!LSA_GET_TXTHRTLELSA_TID(scb_lsa, tid)) {
#ifdef WLTAF
		wlc_taf_sched_state(lsa_info->wlc->taf_handle, LSA_FLOWID(scb_lsa), tid,
				TAF_HIGHPRIO_SET, TAF_NO_SOURCE, TAF_SCHED_STATE_DL_THRTLE);
#endif /* WLTAF */
		LSA_SET_TXTHRTLELSA_TID(scb_lsa, tid);
	} else if (!lsa_txthrtle_enab_check_tid(lsa_info, scb_lsa, DL, tid) &&
		LSA_GET_TXTHRTLELSA_TID(scb_lsa, tid)) {
#ifdef WLTAF
		wlc_taf_sched_state(lsa_info->wlc->taf_handle, LSA_FLOWID(scb_lsa), tid,
				TAF_HIGHPRIO_CLR, TAF_NO_SOURCE, TAF_SCHED_STATE_DL_THRTLE);
#endif /* WLTAF */
		LSA_CLEAR_TXTHRTLELSA_TID(scb_lsa, tid);
	}
}

static void
lsa_update_flow(wlc_lsa_info_t *lsa_info, lsa_scb_cubby_t *scb_lsa, uint8 tid,
	ll_api_dir_t dir, bool force_ll)
{
	bool changed = FALSE;
	bool setlsa = FALSE;

	if (force_ll) {
		if ((dir == LSA_DL && !LSA_GET_DLLSA_TID(scb_lsa, tid)) ||
			(dir == LSA_UL && !LSA_GET_ULLSA_TID(scb_lsa, tid))) {
			/* set happens once for this tid */
			changed = TRUE;
			setlsa = TRUE;
		}
	} else {
		if ((dir == LSA_DL && LSA_GET_DLLSA_TID(scb_lsa, tid)) ||
			(dir == LSA_UL && LSA_GET_ULLSA_TID(scb_lsa, tid))) {
			/* reset happens once for this tid */
			changed = TRUE;
			setlsa = FALSE;
		}
	}

	if (changed) {
		LSA_INFO(("%s: "MACF" force_ll:%d, tid:%d, setlsa:%d, dir:%d\n",
			__FUNCTION__, LSA_ETHERC(scb_lsa), force_ll, tid, setlsa, dir));
	}

	if ((dir == LSA_DL) && changed) {
		lsa_apply_dl_feature_flags(lsa_info, scb_lsa, tid, setlsa);
	}

#if defined(WL_ULMU) && defined(WL_MU_TX)
	if ((dir == LSA_UL) && changed) {
		lsa_apply_ul_feature_flags(lsa_info, scb_lsa, tid, setlsa);
	}
#endif /* WL_ULMU && WL_MU_TX */

	/* TxThrottle flag enabled after DL & UL LSA flag is set */
	if (LSA_OPT(lsa_info, LSA_METHOD_TXTHRTL)) {
		lsa_apply_txthrtle_enab_field(lsa_info, scb_lsa, tid);
	}

	return;
}

static void
lsa_llpkt_update_flow(wlc_lsa_info_t *lsa_info, lsa_scb_cubby_t *scb_lsa, uint8 tid,
	ll_api_dir_t dir, lsa_trf_stats_t *trf_stats)
{
#ifdef WLTAF
	taf_traffic_stats_t *stats = NULL;
#else
	lsa_traffic_stats_t *stats = NULL;
#endif /* WLTAF */
	bool changed = FALSE;
	bool setlsa = FALSE;

	if (dir == LSA_DL) {
		stats = &trf_stats->dl_stats[tid];

		if (lsad_dl_check_traffic_stats(lsa_info, stats, scb_lsa, tid)) {
			if (!LSA_GET_DLLSA_TID(scb_lsa, tid)) {
				changed = TRUE;
				setlsa = TRUE;
			}
		} else {
			if (LSA_GET_DLLSA_TID(scb_lsa, tid)) {
				changed = TRUE;
				setlsa = FALSE;
			}
		}
	}
#if defined(WL_ULMU) && defined(WL_MU_TX)
	else {
		stats = &trf_stats->ul_stats[tid];

		/* Get the RX stats data */
		if (lsad_ul_check_traffic_stats(lsa_info, stats, scb_lsa, tid)) {
			if (!LSA_GET_ULLSA_TID(scb_lsa, tid)) {
				changed = TRUE;
				setlsa = TRUE;
			}
		} else {
			if (LSA_GET_ULLSA_TID(scb_lsa, tid)) {
				changed = TRUE;
				setlsa = FALSE;
			}
		}
	}
#endif /* WL_ULMU && WL_MU_TX */

	if ((dir == LSA_DL) && changed) {
		lsa_apply_dl_feature_flags(lsa_info, scb_lsa, tid, setlsa);
	}

#if defined(WL_ULMU) && defined(WL_MU_TX)
	if ((dir == LSA_UL) && changed) {
		lsa_apply_ul_feature_flags(lsa_info, scb_lsa, tid, setlsa);
	}
#endif /* WL_ULMU && WL_MU_TX */

	/* TxThrottle flag enabled after DL & UL LSA flag is set */
	if (LSA_OPT(lsa_info, LSA_METHOD_TXTHRTL)) {
		lsa_apply_txthrtle_enab_field(lsa_info, scb_lsa, tid);
	}

	return;
}

/* Handling set and clear in the same API based on setlsa */
static void
lsa_apply_dl_feature_flags(wlc_lsa_info_t *lsa_info, lsa_scb_cubby_t *scb_lsa,
	uint8 tid, bool setlsa)
{
	/* Change state and keep count of DLLSA */
	if (setlsa) {
		LSA_SET_DLLSA_TID(lsa_info, scb_lsa, tid);
	} else {
		LSA_CLEAR_DLLSA_TID(lsa_info, scb_lsa, tid);
	}

	if (LSA_OPT(lsa_info, LSA_METHOD_HPP)) {
#ifdef WLTAF
		wlc_taf_sched_state(lsa_info->wlc->taf_handle, LSA_FLOWID(scb_lsa), tid,
			(setlsa ? TAF_HIGHPRIO_SET: TAF_HIGHPRIO_CLR),
			TAF_NO_SOURCE, TAF_SCHED_STATE_DL_HIGHPRIO);
#endif /* WLTAF */
		wlc_ratelinkmem_update_link_entry(lsa_info->wlc, scb_lsa->scb);
#ifdef WL_MLO
		(void)wlc_mlo_puq_upd_act_str2g(lsa_info->wlc, scb_lsa->scb, FALSE, NULL);
#endif /* WL_MLO */
	}

	return;
}

#if defined(WL_ULMU) && defined(WL_MU_TX)
static bool
lsa_copy_llparams_to_ulmuparams(ll_api_params_t *ll_params, lsa_scb_cubby_t *scb_lsa,
	wl_musched_cmd_params_t *mu_params, uint8 tid, bool set_ulmu)
{
	bool ret = FALSE;
	uint32 mean_datarate;

	/* set musched flag, to avoid input validation failure in ulmu timedtrig API */
	WL_MUSCHED_FLAGS_MACADDR_SET(mu_params);

	/* Ether Address */
	memcpy(&mu_params->ea, &scb_lsa->scb->ea, ETHER_ADDR_LEN);

	if (ll_params && set_ulmu) {
		/* 1: Add case */
		mu_params->vals[ULMU_TT_CMD] = ULMU_TT_CMD_UPDATE;
		mu_params->vals[ULMU_TT_AC] = WME_PRIO2AC(tid);

		/* 1M is 1048576 (2^6). also 10% more to cover overhead like mac_header */
		mean_datarate = ll_params->mean_datarate * (1049 * 11) / 10000;
		/* mean data rate  convert to 16kbps units */
		mu_params->vals[ULMU_TT_DATARATE] = ((mean_datarate + 16u - 1) / 16u);

		/* min service interval */
		mu_params->vals[ULMU_TT_MIN_INTVL] = ll_params->min_servintrvl;

		/* max service interval */
		if (ll_params->max_servintrvl) {
			if (ll_params->max_servintrvl >= ll_params->min_servintrvl) {
				mu_params->vals[ULMU_TT_MAX_INTVL] = ll_params->max_servintrvl;
			} else {
				goto fail;
			}
		} else {
			mu_params->vals[ULMU_TT_MAX_INTVL] = ll_params->min_servintrvl;
		}
	} else { /* Delete case */
		/* 0: delete case */
		mu_params->vals[ULMU_TT_CMD] = ULMU_TT_CMD_DELETE;
		mu_params->vals[ULMU_TT_AC] = WME_PRIO2AC(tid);

		/* mean data rate */
		mu_params->vals[ULMU_TT_DATARATE] = 0;
		/* min service interval */
		mu_params->vals[ULMU_TT_MIN_INTVL] = 0;
		/* max service interval */
		mu_params->vals[ULMU_TT_MAX_INTVL] = 0;
	}

	ret = TRUE;
fail:
	return ret;
}

/* get ULLSA Params which are stored when LLAPI/ASR was given */
static ll_api_params_t *
lsa_ullsa_get_llparams(lsa_scb_cubby_t *scb_lsa, uint8 tid, uint8 *lsa_idx)
{

	uint8 i;
	ll_api_params_t *ll_params = NULL;
	uint8 use_tid;

	/* If multi-tid enabled, use ll_params tid else 0 */
	use_tid = USE_TID(tid);

	/* Loop to API/ASR based on lsa_priority */
	for (i = 0; i < ARRAYSIZE(lsa_priority); i++) {
		switch (lsa_priority[i]) {
			case LL_API:
				ll_params = scb_lsa->ll_add_ul[use_tid];
				break;
			case LL_ASR:
				ll_params = scb_lsa->ll_asr_ul[use_tid];
				break;
			default:
				break;
		}

		if (ll_params && ll_params->mean_datarate && ll_params->min_servintrvl) {
			if (lsa_idx) {
				*lsa_idx = i;
			}
			break;
		}
	}

	return ll_params;
}

static bool
lsa_ullsa_tt_params_apply_needed(lsa_scb_cubby_t *scb_lsa, uint8 tid)
{
	/* if tid configured and active and ULLSA applied */
	return (LSA_GET_ULLSA_TID(scb_lsa, tid) && lsa_ullsa_get_llparams(scb_lsa, tid, NULL));
}

static void
lsa_del_ullsa_timedtrig_params(wlc_lsa_info_t *lsa_info, lsa_scb_cubby_t *scb_lsa,
	wl_musched_cmd_params_t *mu_params, uint8 tid)
{
	bool ret = FALSE;

	/* Clear and update to ulmu params, if TID is set */
	if (!LSA_GET_ULMU_TID(scb_lsa, tid)) {
		return;
	}

	/* Clear the ULMU bmap before sending ULMU cmd */
	LSA_CLEAR_ULMU_TID(scb_lsa, tid);
	scb_lsa->src_llparms[tid] = LL_NA;

	/* if other tid needs reapply (configured and active bitmap is set for other tid)
	 * do add of other tid without doing del of current tid
	 */
	if (lsa_ullsa_tt_params_apply_needed(scb_lsa, othertid[tid])) {
		lsa_add_ullsa_timedtrig_params(lsa_info, scb_lsa, mu_params, othertid[tid]);
		return;
	}

	/* copy zero to mu_params */
	lsa_copy_llparams_to_ulmuparams(NULL, scb_lsa, mu_params, tid, FALSE);

	/* Cleared params and update to ulmu timetriggered API */
	ret = wlc_ulmu_timedtrig_update(lsa_info->wlc->ulmu, mu_params);
	if (ret == FALSE) {
		WL_ERROR(("wl%d: %s: timed trigger update failed\n",
			lsa_info->wlc->pub->unit, __FUNCTION__));
		return;
	}

	return;
}

static bool
lsa_ac_highest_tid_enabled(lsa_scb_cubby_t *scb_lsa, uint8 tid)
{
	if (is_lowtid[tid]) {
		return (LSA_GET_ULMU_TID(scb_lsa, hightid[tid]));
	}
	/* return false if passed tid itself is an high tid */
	return FALSE;
}

/* get ULLSA Params which are applied to ULMU for this tid */
static ll_api_params_t *
lsa_get_ulmu_applied_llparams(lsa_scb_cubby_t *scb_lsa, uint8 tid)
{
	uint8 lsa_idx;
	ll_api_params_t *ll_params = NULL;
	/* If multi-tid enabled, use ll_params tid else 0 */
	uint8 use_tid = USE_TID(tid);

	if (!LSA_GET_ULMU_TID(scb_lsa, tid)) {
		return NULL;
	}

	lsa_idx = scb_lsa->src_llparms[tid];
	switch (lsa_idx) {
		case LL_API:
			ll_params = scb_lsa->ll_add_ul[use_tid];
			break;
		case LL_ASR:
			ll_params = scb_lsa->ll_asr_ul[use_tid];
			break;
		default:
			break;
	}

	return ll_params;
}

static bool
lsa_compare_tt_llparams(ll_api_params_t *applied_p, ll_api_params_t *incoming_p)
{
	/* Use memcmp for now */
	if (memcmp(applied_p, incoming_p, sizeof(ll_api_params_t)) == 0) {
		return TRUE;
	}
	return FALSE;
}

/* Checks if previously applied llparams to ULMU are matching to incoming params */
static bool
lsa_tt_params_applied_for_ac(lsa_scb_cubby_t *scb_lsa, ll_api_params_t *incoming_p, uint8 tid)
{
	uint8 other_tid = othertid[tid];
	bool ret = FALSE;
	ll_api_params_t *ll_params_applied = lsa_get_ulmu_applied_llparams(scb_lsa, tid);
	ll_api_params_t *ll_params_applied_otid = lsa_get_ulmu_applied_llparams(scb_lsa, other_tid);

	if (ll_params_applied && lsa_compare_tt_llparams(ll_params_applied, incoming_p)) {
		ret = TRUE;
	} else if (ll_params_applied_otid) {
		incoming_p->tid = other_tid;
		if (lsa_compare_tt_llparams(ll_params_applied_otid, incoming_p)) {
			ret = TRUE;
		}
		incoming_p->tid = tid;
	}

	return ret;
}

static void
lsa_add_ullsa_timedtrig_params(wlc_lsa_info_t *lsa_info, lsa_scb_cubby_t *scb_lsa,
	wl_musched_cmd_params_t *mu_params, uint8 tid)
{
	ll_api_params_t *ll_params = NULL;
	bool params_copied = FALSE;
	bool ret = FALSE;
	uint8 lsa_idx = 0;

	/* Is Highest TID per AC is enabled! */
	if (lsa_ac_highest_tid_enabled(scb_lsa, tid)) {
		return;
	}

	/* Loop to API/ASR based on lsa_priority */
	ll_params = lsa_ullsa_get_llparams(scb_lsa, tid, &lsa_idx);
	if (ll_params) {
		/*
		 * if already applied SAME ll params of current tid or other tid
		 * dont send ulmu add just set ULMU tid bmap
		 */
		if (lsa_tt_params_applied_for_ac(scb_lsa, ll_params, tid)) {
			/* Set ULMU TID */
			LSA_SET_ULMU_TID(scb_lsa, tid);

			/* Store the src_id, to know which llparms has updated to ulmu */
			scb_lsa->src_llparms[tid] = lsa_priority[lsa_idx];
			return;
		}
		params_copied = lsa_copy_llparams_to_ulmuparams(ll_params, scb_lsa, mu_params,
				tid, TRUE);

		/* Update to ulmu timetriggered API */
		if (params_copied) {
			ret = wlc_ulmu_timedtrig_update(lsa_info->wlc->ulmu, mu_params);
			if (ret == FALSE) {
				WL_ERROR(("%s: timed trigger update failed\n", __FUNCTION__));
				return;
			}

			/* Set ULMU TID */
			LSA_SET_ULMU_TID(scb_lsa, tid);

			/* Store the src_id, to know which llparms has updated to ulmu */
			scb_lsa->src_llparms[tid] = lsa_priority[lsa_idx];
		}
	}

	return;
}

static void
lsa_update_ullsa_timedtrig_params(wlc_lsa_info_t *lsa_info, lsa_scb_cubby_t *scb_lsa,
	uint8 tid, bool set_ulmu)
{
	wlc_info_t *wlc = lsa_info->wlc;
	wl_musched_cmd_params_t *mu_params = NULL;

	/* Allocate the memory */
	mu_params = (wl_musched_cmd_params_t *) MALLOCZ(wlc->pub->osh,
		sizeof(wl_musched_cmd_params_t));
	if (!mu_params) {
		WL_ERROR(("wl%d: %s: MALLOC failed, malloced %d bytes\n",
			wlc->pub->unit, __FUNCTION__, MALLOCED(wlc->osh)));
		goto fail;
	}

	if (LSA_AC_VO_TID_MATCHED(tid) || LSA_AC_VI_TID_MATCHED(tid)) {
		LSA_INFO(("%s: "MACF" tid:%d, set_ulmu:%d, caller:0x%p\n", __FUNCTION__,
			LSA_ETHERC(scb_lsa), tid, set_ulmu, CALL_SITE));
	}

	if (set_ulmu) {
		lsa_add_ullsa_timedtrig_params(lsa_info, scb_lsa, mu_params, tid);
	} else {
		lsa_del_ullsa_timedtrig_params(lsa_info, scb_lsa, mu_params, tid);
	}

fail:
	if (mu_params) {
		MFREE(wlc->pub->osh, mu_params, sizeof(wl_musched_cmd_params_t));
	}
	return;
}

static void
lsa_config_ulmu_pps_ovr(wlc_lsa_info_t *lsa_info, lsa_scb_cubby_t *scb_lsa, uint tid,
	bool *ulmu_pps_ovr)
{
		/* PPS_OVR enabling on per STA based on Flag base:
		 * 1. LL_ASR + ASR_PPS_OVR Flag
		 * 2. LL_AC + VO-TID_Match + VO_PPS_OVR
		 * 3. LL_API + LLAPI_PPS_OVR flag
		 */
		if ((scb_lsa->src_type == LL_ASR) && LSA_OPT(lsa_info, ASR_PPS_OVERRIDE)) {
			*ulmu_pps_ovr = TRUE;
		} else if (((scb_lsa->src_type == LL_AC) || LSA_AC_VO_TID_MATCHED(tid)) &&
				LSA_OPT(lsa_info, AC_VO_PPS_OVERRIDE)) {
			*ulmu_pps_ovr = TRUE;
		} else if ((scb_lsa->src_type == LL_API) && LSA_OPT(lsa_info, LLAPI_PPS_OVERRIDE)) {
			*ulmu_pps_ovr = TRUE;
		}
}

static void
lsa_ul_evaluate_pps_override(wlc_lsa_info_t *lsa_info, lsa_scb_cubby_t *scb_lsa)
{
	if ((lsa_info->ul_lsa_cnt > 0) &&
		(scb_lsa->src_type == LL_API) &&
		(lsa_info->sta_admit_trsh.ullsa_stacnt_trsh) &&
		scb_lsa->low_pps_admit) {
		lsa_apply_llapi_pps_ovr(lsa_info, scb_lsa, scb_lsa->scb);
	} else {
		if (!scb_lsa->ullsa &&
			wlc_ulmu_get_pps_override(lsa_info->wlc->ulmu, scb_lsa->scb)) {
			wlc_ulmu_set_pps_override(lsa_info->wlc->ulmu, scb_lsa->scb, FALSE);
		}
	}
}

#ifdef WL_MLO
static void
lsa_apply_ml_dl_feature_flags(wlc_lsa_info_t *lsa_info, lsa_scb_cubby_t *scb_lsa,
	uint8 active_tid_dl)
{
	uint8 tid, prev_dllsa_tid, cur_active_dllsa_tid;
	FOR_EACH_PRIO_BY_SERVICE_ORDER(tid) {
		prev_dllsa_tid = LSA_GET_DLLSA_TID(scb_lsa, tid);
		cur_active_dllsa_tid = ((active_tid_dl & (1 << tid)) >> tid);
		if (prev_dllsa_tid != cur_active_dllsa_tid) {
			LSA_INFO(("%s:"MACF" prev_dllsa_tid:%d, cur_active_dllsa_tid:%d\n",
				__FUNCTION__, LSA_ETHERC(scb_lsa), prev_dllsa_tid,
				cur_active_dllsa_tid));
			if (prev_dllsa_tid) {
				LSA_CLEAR_DLLSA_TID(lsa_info, scb_lsa, tid);
			} else if (!prev_dllsa_tid) {
				LSA_SET_DLLSA_TID(lsa_info, scb_lsa, tid);
			}
			if (LSA_OPT(lsa_info, LSA_METHOD_HPP)) {
#ifdef WLTAF
				bool setlsa = (!prev_dllsa_tid);
				wlc_taf_sched_state(lsa_info->wlc->taf_handle, LSA_FLOWID(scb_lsa),
					tid, (setlsa ? TAF_HIGHPRIO_SET: TAF_HIGHPRIO_CLR),
					TAF_NO_SOURCE, TAF_SCHED_STATE_DL_HIGHPRIO);
#endif /* WLTAF */
			}
		}
	}

}

static void
lsa_ml_ul_evaluate_ppsovr(wlc_lsa_info_t *lsa_info)
{
	wlc_info_t *wlc = lsa_info->wlc;
	lsa_scb_cubby_t *scb_lsa = NULL;
	struct scb_iter scbiter;
	struct scb *scb;

	FOREACHSCB(wlc->scbstate, &scbiter, scb) {
		if (!SCB_MLO_CAP(scb)) {
			continue;
		}

		scb_lsa = SCB_LSA_CUBBY(lsa_info, scb);
		lsa_ul_evaluate_pps_override(lsa_info, scb_lsa);
	}
}

static void
lsa_apply_ml_ul_feature_flags(wlc_lsa_info_t *lsa_info, lsa_scb_cubby_t *scb_lsa,
	uint8 active_tid_ul, bool low_pps_admit)
{
	bool setlsa = FALSE;
	bool ulmu_pps_ovr = FALSE;
	uint8 tid, prev_ullsa_tid, cur_active_ullsa_tid;

	scb_lsa->low_pps_admit = low_pps_admit;
	FOR_EACH_PRIO_BY_SERVICE_ORDER(tid) {
		prev_ullsa_tid = LSA_GET_ULLSA_TID(scb_lsa, tid);
		cur_active_ullsa_tid = ((active_tid_ul & (1 << tid)) >> tid);
		setlsa = FALSE;

		if (prev_ullsa_tid != cur_active_ullsa_tid) {
			LSA_INFO(("%s:"MACF" prev_ullsa_tid:%d, cur_active_ullsa_tid:%d\n",
				__FUNCTION__, LSA_ETHERC(scb_lsa), prev_ullsa_tid,
				cur_active_ullsa_tid));
			if (prev_ullsa_tid && lsa_info->ul_lsa_cnt) {
				LSA_CLEAR_ULLSA_TID(lsa_info, scb_lsa, tid);
				setlsa =  FALSE;
			} else if (!prev_ullsa_tid) {
				LSA_SET_ULLSA_TID(lsa_info, scb_lsa, tid);
				setlsa =  TRUE;
			}
		} else {
			continue;
		}

		/* Ignore AC_BK TID's traffic flow */
		if (LSA_AC_BK_TID_MATCHED(tid)) {
			continue;
		}

		if (setlsa) {
			lsa_config_ulmu_pps_ovr(lsa_info, scb_lsa, tid, &ulmu_pps_ovr);
		}

		wlc_ulmu_set_pps_override(lsa_info->wlc->ulmu, scb_lsa->scb, ulmu_pps_ovr);

		if (LSA_OPT(lsa_info, METHOD_ULMU_TIMEDTRIG)) {
			/* add/del ulmu params and inform to ulmu module */
				lsa_update_ullsa_timedtrig_params(lsa_info, scb_lsa, tid, setlsa);
		}
	}
}

static void
lsa_apply_ml_txthrtle_enab(wlc_lsa_info_t *lsa_info, lsa_scb_cubby_t *scb_lsa)
{
	uint8 tid;

	if (!LSA_OPT(lsa_info, LSA_METHOD_TXTHRTL)) {
		return;
	}

	FOR_EACH_PRIO_BY_SERVICE_ORDER(tid) {
		lsa_apply_txthrtle_enab_field(lsa_info, scb_lsa, tid);
	}
}
#endif /* WL_MLO */

static void
lsa_config_ulmu_apply_pps_ovr(wlc_lsa_info_t *lsa_info, lsa_scb_cubby_t * scb_lsa,
	bool ulmu_pps_ovr)
{
	wlc_info_t *wlc = lsa_info->wlc;
	bool get_pps_ovr;

	get_pps_ovr = wlc_ulmu_get_pps_override(wlc->ulmu, scb_lsa->scb);

	/* PER-SCB: PPS_OVERIDE FLAG set/clear only once */
	if (ulmu_pps_ovr && !get_pps_ovr) {
		/* set case */
		wlc_ulmu_set_pps_override(wlc->ulmu, scb_lsa->scb, ulmu_pps_ovr);
	} else if (!ulmu_pps_ovr && !scb_lsa->ullsa && get_pps_ovr) {
		/* Clear case */
		wlc_ulmu_set_pps_override(wlc->ulmu, scb_lsa->scb, ulmu_pps_ovr);
	}
}

/* Handling set and clear in the same API based on setlsa */
static void
lsa_apply_ul_feature_flags(wlc_lsa_info_t *lsa_info, lsa_scb_cubby_t *scb_lsa,
	uint8 tid, bool setlsa)
{
	bool ulmu_pps_ovr = FALSE;

	/* Change state and keep count of ULLSA */
	if (setlsa) {
		LSA_SET_ULLSA_TID(lsa_info, scb_lsa, tid);
		lsa_config_ulmu_pps_ovr(lsa_info, scb_lsa, tid, &ulmu_pps_ovr);
	} else {
		LSA_CLEAR_ULLSA_TID(lsa_info, scb_lsa, tid);
	}

	lsa_config_ulmu_apply_pps_ovr(lsa_info, scb_lsa, ulmu_pps_ovr);

	if (LSA_OPT(lsa_info, METHOD_ULMU_TIMEDTRIG)) {
		/* add/del ulmu params and inform to ulmu module */
		if (setlsa) {
			lsa_update_ullsa_timedtrig_params(lsa_info, scb_lsa, tid, TRUE);
		} else {
			lsa_update_ullsa_timedtrig_params(lsa_info, scb_lsa, tid, FALSE);
		}
	}

	return;
}
#endif /* WL_ULMU && WL_MU_TX */

/* check and update DLLSA and ULLSA params and inform to taf module */
static void
lsa_apply_ll_for_tid(wlc_lsa_info_t *lsa_info, lsa_scb_cubby_t *scb_lsa,
	lsa_trf_stats_t *trf_stats, uint8 tid)
{
	bool force_ll_dl = FALSE, force_ll_ul = FALSE;

	switch (trf_stats->src_type) {
		case LL_API:
			/* fall through */
		case LL_ASR:
			/* fall through */
		case LL_AC:
			/* In LL, dl tid enabled! */
			if (IS_DL_LSA_ALLOWED(scb_lsa, trf_stats->src_type, trf_stats, tid)) {
				force_ll_dl = TRUE;
			}

			/* In LL, ul tid enabled! */
			if (IS_UL_LSA_ALLOWED(scb_lsa, trf_stats->src_type, trf_stats, tid)) {
				force_ll_ul = TRUE;
			}

			lsa_update_flow(lsa_info, scb_lsa, tid, LSA_DL, force_ll_dl);
			lsa_update_flow(lsa_info, scb_lsa, tid, LSA_UL, force_ll_ul);
			break;

		case LL_PKT:
			ASSERT(LSA_OPT(lsa_info, LSA_DETECT));

			lsa_llpkt_update_flow(lsa_info, scb_lsa, tid, LSA_DL, trf_stats);
			lsa_llpkt_update_flow(lsa_info, scb_lsa, tid, LSA_UL, trf_stats);
			break;

		case LL_NA:
			/* clear dl/up ll */
			if (LSA_GET_DLLSA_TID(scb_lsa, tid)) {
				lsa_apply_dl_feature_flags(lsa_info, scb_lsa, tid, FALSE);
			}
#if defined(WL_ULMU) && defined(WL_MU_TX)
			if (LSA_GET_ULLSA_TID(scb_lsa, tid)) {
				lsa_apply_ul_feature_flags(lsa_info, scb_lsa, tid, FALSE);
			}
#endif /* WL_ULMU && WL_MU_TX */
			break;

		default:
			break;
	}

	return;
}

/* Check the DL-LIA flow is active! */
static void
lsa_dl_lia_flow_active(wlc_lsa_info_t *lsa_info, lsa_trf_stats_t *trf_stats)
{
	wlc_info_t *wlc = lsa_info->wlc;
	struct scb_iter scbiter;
	struct scb *scb;
	uint8 tid;

	bzero(trf_stats, sizeof(*trf_stats));

	/* Is LIA Active - Clear saved lia flow info */
	if (LIA_ACTIVE(lsa_info, DL)) {
		LIA_CLR_ACTIVE(lsa_info, DL);
	}

	lsa_info->dllia_stacnt = 0;
	FOREACHSCB(wlc->scbstate, &scbiter, scb) {
#ifdef WL_MLO
		/* Non-MLO role(AAP case), no need to get taf traffic stats - skip */
		if (SCB_MLO_CAP(scb) && !WLC_IS_MLC_MAIN(wlc)) {
			continue;
		}
#endif /* WL_MLO */

		for (tid = 0; tid < NUMPRIO; tid++) {
			/* Get dl-st stats for ampdu duration to detect LIA flow is active */
#if defined(SCB_TRAFFIC_MONITOR)
			{
				traffic_mon_flow_t tmon;

				bzero(&tmon, sizeof(tmon));
				tmon.kind = TRAFFIC_MON_FLOW_TX;
				tmon.inc_rsb_stats = TRUE;
				if (wlc_traffic_mon_flow(wlc, SCB_FLOWID(scb), tid, &tmon, NULL)
					== BCME_OK) {
					if ((tmon.active == TRUE) && (tmon.tx.agg.duration >=
						lsa_info->txthrtle_ampdu_dur)) {
						struct ether_addr ea = scb->ea;

						/* LIA active-update one LIA is fine */
						if (!LIA_ACTIVE(lsa_info, DL)) {
							LIA_SET_ACTIVE(lsa_info, DL, ea, tid);
						}
						lsa_info->dllia_stacnt++;
						break;
					}
				}
			}
#elif defined(WLTAF)
			{
				taf_traffic_stats_t *stats = &trf_stats->dl_stats[tid];

				stats->kind = TAF_TRAFFIC_STATS_TX;
				stats->instance = 0;
				stats->inc_rsb_stats = TRUE;
				if (wlc_taf_traffic_stats(wlc->taf_handle, SCB_FLOWID(scb),
					tid, stats) == BCME_OK) {
					if ((stats->active) == TRUE && (stats->tx.agg.duration >=
						lsa_info->txthrtle_ampdu_dur)) {
						struct ether_addr ea = scb->ea;

						/* LIA active-update one LIA is fine */
						if (!LIA_ACTIVE(lsa_info, DL)) {
							LIA_SET_ACTIVE(lsa_info, DL, ea, tid);
						}
						lsa_info->dllia_stacnt++;
						break;
					}
				}
			}
#endif /* SCB_TRAFFIC_MONITOR or WLTAF */
		}
	}
	return;
}

/* Update Active tid maps & src_type to all AAP's */
#ifdef WL_MLO
void
wlc_lsa_mlo_update_flows(wlc_info_t *wlc, scb_t *scb, uint8 active_tid_dl,
	uint8 active_tid_ul, bool low_pps_admit, lsa_type_t src_type)
{
	wlc_lsa_info_t *lsa_info = (wlc_lsa_info_t *)wlc->lsa;
	lsa_scb_cubby_t *scb_lsa;

	ASSERT(lsa_info);
	if (!SCB_ASSOCIATED(scb)) {
		return;
	}

	scb_lsa = SCB_LSA_CUBBY(lsa_info, scb);
	scb_lsa->src_type = src_type;

	lsa_apply_ml_ul_feature_flags(lsa_info, scb_lsa, active_tid_ul, low_pps_admit);
	lsa_apply_ml_dl_feature_flags(lsa_info, scb_lsa, active_tid_dl);
	lsa_apply_ml_txthrtle_enab(lsa_info, scb_lsa);
	LSA_INFO(("wl%d: %s: dllsa:%d ullsa:%d type:%d low_pps_admit:%d "MACF"\n", wlc->pub->unit,
		__FUNCTION__, scb_lsa->dllsa, scb_lsa->ullsa, scb_lsa->src_type,
		low_pps_admit, LSA_ETHERC(scb_lsa)));
}
#endif /* WL_MLO */

#if defined(WL_ULMU)
static void
lsa_apply_llapi_pps_ovr(wlc_lsa_info_t *lsa_info, lsa_scb_cubby_t *scb_lsa, struct scb *scb)
{
	uint8 busy_state, rxbusy_state;
	uint16 dllia_stacnt = lsa_info->dllia_stacnt;
	uint16 ullsa_stacnt = lsa_info->ullsa_stacnt + lsa_info->mlo_ullsa_stacnt;
	uint16 dllia_stacnt_trsh = lsa_info->sta_admit_trsh.dllia_stacnt_trsh;
	uint16 ullsa_stacnt_trsh = lsa_info->sta_admit_trsh.ullsa_stacnt_trsh;

#ifdef WL_MLO
	bool multilink_support = FALSE;

	if (SCB_MLO_CAP(scb) && (SCB_MLD_MLINK(scb))) {
		multilink_support = TRUE;
	}
#endif /* WL_MLO */

	/* Get the chanim stats */
	wlc_ulmu_chanim_query(lsa_info->wlc->ulmu, &busy_state, &rxbusy_state, NULL, NULL);

	/* Per SCB - PPS_OVR enabled in below scenarios:
	 * 1. Total busy is high busy:
	 *	a. dllia sta count >= 7 + ullsa sta count > 0.
	 *	b. ullsa sta count >= 7 +
	 *		((rxbusy == high busy) || ((rxbusy == low busy) + DL_LIA active)).
	 *	c. scb_lsa->ullsa > 0 + !scb_lsa->dllsa + rxbusy >= low busy.
	 *	d. MLO-MULTILINK: ullsa sta count > 7.
	 * 2. Total busy is very high busy:
	 *	a. ullsa sta count >= 7 + (rxbusy >= low busy || DL_LIA active).
	 *	b. rxbusy == high busy + ullsa sta count > 0.
	 *	c. scb_lsa->ullsa > 0 + !scb_lsa->dllsa.
	 */
	if (((busy_state >= ULMU_CHANIM_HIGH_BUSY) &&
		((dllia_stacnt >= dllia_stacnt_trsh && ullsa_stacnt > 0) ||
		(ullsa_stacnt >= ullsa_stacnt_trsh &&
		PPSOVR_RXBUSY_CHECK(lsa_info, rxbusy_state)) ||
#ifdef WL_MLO
		(multilink_support && ullsa_stacnt >= ullsa_stacnt_trsh) ||
#endif /* WL_MLO */
		(scb_lsa->ullsa && !scb_lsa->dllsa && (rxbusy_state >= ULMU_CHANIM_LOW_BUSY)))) ||
		((busy_state == ULMU_CHANIM_VHIGH_BUSY) &&
		((ullsa_stacnt >= ullsa_stacnt_trsh && ((rxbusy_state >= ULMU_CHANIM_LOW_BUSY) ||
		LIA_ACTIVE(lsa_info, DL))) ||
		((rxbusy_state == ULMU_CHANIM_HIGH_BUSY) && ullsa_stacnt > 0) ||
		(scb_lsa->ullsa && !scb_lsa->dllsa)))) {
		wlc_ulmu_set_pps_override(lsa_info->wlc->ulmu, scb, TRUE);
	} else {
		wlc_ulmu_set_pps_override(lsa_info->wlc->ulmu, scb, FALSE);
	}
}
#endif /* WL_ULMU */

static void
lsa_evaluate_flows_ex(wlc_lsa_info_t *lsa_info, lsa_scb_cubby_t *scb_lsa)
{
	wlc_info_t *wlc = lsa_info->wlc;
	lsa_trf_stats_t *trf_stats = lsa_info->trf_stats;
	struct scb *scb;
#ifdef WL_MLO
	uint8 tmp_dllsa = 0;
	uint8 tmp_ullsa = 0;
#endif /* WL_MLO */
	uint8 tid;
	bool tmp_low_pps_admit;

	BCM_REFERENCE(wlc);
	BCM_REFERENCE(tmp_low_pps_admit);

	scb = scb_lsa->scb;

#ifdef WL_MLO
	/* backup prev wd dllsa, prev wd ullsa before updating
	 * current wd stats in lsa_update_stats_source()
	 */
	tmp_dllsa = scb_lsa->dllsa;
	tmp_ullsa = scb_lsa->ullsa;
	tmp_low_pps_admit = scb_lsa->low_pps_admit;
	scb_lsa->low_pps_admit = FALSE;
#endif /* WL_MLO */

	/* Get the source type (LL_API/LL_ASR/LL_AC/LL_PKT) and update Active
	 * trf stats TID bit Maps for DL & UL traffic flow.
	 */
	lsa_update_stats_source(lsa_info, scb_lsa, trf_stats);

	/* If source changed, Reset earlier configured tid flows */
	if (scb_lsa->src_type != trf_stats->src_type) {
		LSA_INFO(("%s:"MACF" scb_lsa->src_type:%d, trf_stats->src_type:%d\n",
			__FUNCTION__, ETHER_TO_MACF(scb->ea),
			scb_lsa->src_type, trf_stats->src_type));
		scb_lsa->src_type = trf_stats->src_type;
		lsa_reset_flow(lsa_info, scb_lsa);
	}

	FOR_EACH_PRIO_BY_SERVICE_ORDER(tid) {
		/* Ignore AC_BK TID's traffic flow */
		if (LSA_AC_BK_TID_MATCHED(tid)) {
			continue;
		}

		/* Get the lsa stats data:
		 * If DLLSA and ULLSA is enabled update to taf module
		 */
		lsa_apply_ll_for_tid(lsa_info, scb_lsa, trf_stats, tid);

		if (!scb_lsa->low_pps_admit) {
			scb_lsa->low_pps_admit = LSA_GET_ULLSA_PPS_ADMIT_CHECK(trf_stats, tid);
		}
	}

#if defined(WL_ULMU)
	LSA_TRACE(("%s:"MACF" ul_lsa_cnt:%d ulmu_get_pps_override:%d"
		"src_type:%d low_pps_admit:%d\n", __FUNCTION__, ETHER_TO_MACF(scb->ea),
		lsa_info->ul_lsa_cnt, wlc_ulmu_get_pps_override(wlc->ulmu, scb),
		scb_lsa->src_type, scb_lsa->low_pps_admit));
	lsa_ul_evaluate_pps_override(lsa_info, scb_lsa);
#endif /* WL_ULMU */
#ifdef WL_MLO
	/* MLO sync b/w MAP to AAP's */
	if (SCB_MLO_CAP(scb) && WLC_IS_MLC_MAIN(wlc)) {
		uint8 tid_active_dl = 0, tid_active_ul = 0;

		ASSERT((trf_stats->src_type >= LL_NA) && (trf_stats->src_type < LL_NUM));
		if (trf_stats->src_type != LL_NA) {
			tid_active_dl = DL_TRAFFIC_ACTIVE(scb_lsa, trf_stats->src_type,
					trf_stats);
			tid_active_ul = UL_TRAFFIC_ACTIVE(scb_lsa, trf_stats->src_type,
					trf_stats);
		}

		LSA_TRACE(("%s:"MACF" tid_active_dl:0x%x,tid_active_ul:0x%x,"
			"tmp_dllsa:0x%x,tmp_ullsa:0x%x, tmp_low_pps_admit:%d\n", __FUNCTION__,
			ETHER_TO_MACF(scb->ea), tid_active_dl, tid_active_ul,
			tmp_dllsa, tmp_ullsa, tmp_low_pps_admit));

		/* Do MLO sync to AAPs only when there is a change in
		 * tid active bitmap for UL or DL
		 */
		if ((tid_active_dl != tmp_dllsa) || (tid_active_ul != tmp_ullsa) ||
			(scb_lsa->low_pps_admit != tmp_low_pps_admit)) {
			wlc_mlo_sync_lsa_flowactive_data_map(wlc, scb, tid_active_dl,
				tid_active_ul, scb_lsa->low_pps_admit, trf_stats->src_type);
		}
	}
#endif /* WL_MLO */
}

/*
 * Set frameburst override and extended backoff slot for UL LSA users
 * that are not admitted to UL trigger (OFDMA/MUMIMO).
 * flag:
 * Set    TRUE  - LSA flow detected
 * Clear  FALSE - No LSA flows
 */
#ifdef WLBTS
static void
wlc_lsa_latency_enable(wlc_lsa_info_t *lsa_info, bool flag)
{
	wlc_info_t *wlc = lsa_info->wlc;
	uint16 ext_boff = 0;

	/* Set/clear frameburst override */
	wlc_ampdu_tx_frameburst_override(wlc, SOURCE_LSA, flag);

	if (lsa_info->ul_lsa_cnt > 0) {
		struct scb_iter scbiter;
		struct scb *scb;
		lsa_scb_cubby_t *scb_lsa;

		FOREACHSCB(wlc->scbstate, &scbiter, scb) {
			if (!SCB_ASSOCIATED(scb)) {
				continue;
			}
			scb_lsa = SCB_LSA_CUBBY(lsa_info, scb);
			if (!scb_lsa || !scb_lsa->ullsa) {
				continue;
			}
			/* UL LSA user not admitted to UL trigger */
			if (!SCB_ULOFDMA_ADM(scb) && !SCB_ULMMU_ADM(scb)) {
				ext_boff = lsa_info->ext_boff;
				break;
			}
		}
	}

	/* Write SHM only if the value changed to avoid repeated writes */
	if (wlc->clk && (lsa_info->ext_boff_shm != ext_boff)) {
		wlc_write_shm(wlc, M_EXT_BOFF_SLOT(wlc), ext_boff);
		lsa_info->ext_boff_shm = ext_boff;
	}
}
#endif /* WLBTS */

static void
lsa_evaluate_flows(wlc_lsa_info_t *lsa_info)
{
	wlc_info_t *wlc = lsa_info->wlc;
	lsa_trf_stats_t *trf_stats = lsa_info->trf_stats;
	lsa_scb_cubby_t *scb_lsa = NULL;
	struct scb_iter scbiter;
	struct scb *scb;
	uint16 count_scb = 0;

	/* Min HE Features support is required for lsa module! */
	if (!HE_FEATURES_MIN_REQ(wlc->pub->he_features)) {
		return;
	}

	/* LSA opt feature flag disabled - No need to execute LSA module code path */
	if (!lsa_info->options)	{
		return;
	}

	/* Reset EHT&HE associated STA info */
	lsa_info->he_associated = FALSE;
	lsa_info->eht_associated = FALSE;

	/* Every WD, check LIA flow is active! */
	lsa_dl_lia_flow_active(lsa_info, trf_stats);

	FOREACHSCB(wlc->scbstate, &scbiter, scb) {

		if (!SCB_ASSOCIATED(scb)) {
			continue;
		}
		scb_lsa = SCB_LSA_CUBBY(lsa_info, scb);

		count_scb++;
#ifdef WL_MLO
		if (SCB_MLO_CAP(scb) && !WLC_IS_MLC_MAIN(wlc)) {
			/* Re-evaluate txthrtl checks in AAP every WD */
			lsa_apply_ml_txthrtle_enab(lsa_info, scb_lsa);
			/* Skip loop for ML SCBs on AAP */
			continue;
		}
#endif /* WL_MLO */
		lsa_evaluate_flows_ex(lsa_info, scb_lsa);

		/* Update EHT/HE STA's associated capability info */
		if (SCB_EHT_CAP(scb)) {
			lsa_info->eht_associated = TRUE;
		} else if (SCB_HE_CAP(scb)) {
			lsa_info->he_associated = TRUE;
		}

#ifdef WDS_FREXP
		if (SCB_WDS(scb)) {
			wds_rsb_t* rsb = NULL;
			rsb = wlc_wds_rsb_lkp(scb);
			while (rsb) {
				scb_lsa = RSB_LSA_CUBBY(rsb);
				if (scb_lsa) {
					lsa_evaluate_flows_ex(lsa_info, scb_lsa);
				}
				rsb = rsb->next;
			}
		}
#endif /* WDS_FREXP */
	}

#ifdef WL_MLO
	if (!WLC_IS_MLC_MAIN(wlc)) {
		/* Evaluate PPS overide feature only on AAP case, MAP case it's already takencare */
		lsa_ml_ul_evaluate_ppsovr(lsa_info);
	}
#endif /* WL_MLO */

	if ((lsa_info->dl_lsa_cnt > 0) || (lsa_info->ul_lsa_cnt > 0)) {
		/* Disable frameburst when LSA flows are detected */
#ifdef WLBTS
		wlc_lsa_latency_enable(lsa_info, TRUE);
#endif /* WLBTS */
		if (LSA_OPT(lsa_info, LSA_METHOD_LOWLAT) &&
			(lsa_info->cur_mode != LSA_MODE_LAT)) {
#ifdef WLTAF
			wlc_taf_sched_state(TAF(lsa_info), SCB_FLOWID_INVALID, -1, TAF_PUBMODE_LAT,
				TAF_NO_SOURCE, TAF_SCHED_STATE_SET_MODE);
#endif /* WLTAF */
			wlc_ulmu_lsa_mode_upd(wlc->ulmu, TRUE);
			lsa_info->cur_mode = LSA_MODE_LAT;
			lsa_info->debug.lsa_tafmode_cnt++;
		}

#if defined(WL_ULMU)
		if (LSA_OPT(lsa_info, LSA_METHOD_MINULOVR)) {
			if (count_scb > 1) {
				lsa_update_minulusersovr(lsa_info, TRUE);
			} else {
				lsa_update_minulusersovr(lsa_info, FALSE);
			}
		}
#endif /* WL_ULMU */
	} else {
		/* Enable frameburst when no LSA flows are present */
#ifdef WLBTS
		wlc_lsa_latency_enable(lsa_info, FALSE);
#endif /* WLBTS */
		if (LSA_OPT(lsa_info, LSA_METHOD_LOWLAT) &&
			(lsa_info->cur_mode != LSA_MODE_PERF)) {
#ifdef WLTAF
			wlc_taf_sched_state(TAF(lsa_info), SCB_FLOWID_INVALID, -1, TAF_PUBMODE_PERF,
				TAF_NO_SOURCE, TAF_SCHED_STATE_SET_MODE);
#endif /* WLTAF */
			wlc_ulmu_lsa_mode_upd(wlc->ulmu, FALSE);
			lsa_info->cur_mode = LSA_MODE_PERF;
			lsa_info->debug.lsa_tafmode_cnt++;
		}
#if defined(WL_ULMU)
		if (LSA_OPT(lsa_info, LSA_METHOD_MINULOVR)) {
			lsa_update_minulusersovr(lsa_info, FALSE);
		}
#endif /* WL_ULMU */
	}

	return;
}

static watchdog_result_t
wlc_lsa_watchdog(void *handle)
{
	wlc_lsa_info_t *lsa_info = handle;

	ASSERT(lsa_info != NULL);

	lsa_info->in_watchdog = TRUE;
	lsa_evaluate_flows(lsa_info);
	lsa_info->in_watchdog = FALSE;

	return WATCHDOG_RESULT_OK;
}

/* iovar context alloc */
static void *
lsa_iov_context_alloc(void *ctx, size_t size)
{
	uint8 *iov_ctx = NULL;
	wlc_lsa_info_t *lsa_info = (wlc_lsa_info_t *)ctx;

	ASSERT(lsa_info != NULL);

	iov_ctx = MALLOCZ(lsa_info->wlc->osh, size);
	if (iov_ctx == NULL) {
		WL_ERROR(("wl%d: %s: MALLOC failed, malloced %d bytes\n",
				lsa_info->wlc->pub->unit, __FUNCTION__,
				MALLOCED(lsa_info->wlc->osh)));
	}

	return iov_ctx;
}

/* iovar context free */
static void
lsa_iov_context_free(void *ctx, void *iov_ctx, size_t size)
{
	wlc_lsa_info_t *lsa_info = (wlc_lsa_info_t *)ctx;

	ASSERT(lsa_info != NULL);
	if (iov_ctx) {
		MFREE(lsa_info->wlc->osh, iov_ctx, size);
	}
}

/* command digest alloc function */
static int
BCMATTACHFN(lsa_iov_get_digest_cb)(void *ctx, bcm_iov_cmd_digest_t **dig)
{
	wlc_lsa_info_t *lsa_info = (wlc_lsa_info_t *)ctx;
	int ret = BCME_OK;
	uint8 *iov_cmd_dig = NULL;

	ASSERT(lsa_info != NULL);
	iov_cmd_dig = MALLOCZ(lsa_info->wlc->osh, sizeof(bcm_iov_cmd_digest_t));
	if (iov_cmd_dig == NULL) {
		WL_ERROR(("wl%d: %s: MALLOC failed, malloced %d bytes\n",
				lsa_info->wlc->pub->unit, __FUNCTION__,
				MALLOCED(lsa_info->wlc->osh)));
		ret = BCME_NOMEM;
		goto fail;
	}
	*dig = (bcm_iov_cmd_digest_t *)iov_cmd_dig;
fail:
	return ret;
}

wlc_lsa_info_t *
BCMATTACHFN(wlc_lsa_attach)(wlc_info_t *wlc)
{
	int ret;
	wlc_lsa_info_t *lsa_info;
	bcm_iov_parse_context_t *parse_ctx = NULL;
	bcm_iov_parse_config_t parse_cfg;

	/* Allocate and initialise our main structure. */
	lsa_info = MALLOCZ(wlc->pub->osh, sizeof(*lsa_info));
	if (!lsa_info) {
		WL_ERROR(("wl%d: %s: out of mem, malloced %d bytes\n",
			wlc->pub->unit, __FUNCTION__, MALLOCED(wlc->osh)));
		goto fail;
	}

	lsa_info->trf_stats = MALLOCZ(wlc->pub->osh, sizeof(*lsa_info->trf_stats));
	if (lsa_info->trf_stats == NULL) {
		WL_ERROR(("wl%d: %s: out of mem, malloced %d bytes\n",
			wlc->pub->unit, __FUNCTION__, MALLOCED(wlc->osh)));
		goto fail;
	}

	/* Save backlink to wlc */
	lsa_info->wlc = wlc;

	/* parse config */
	memset(&parse_cfg, 0, sizeof(parse_cfg));
	parse_cfg.alloc_fn = lsa_iov_context_alloc;
	parse_cfg.free_fn = lsa_iov_context_free;
	parse_cfg.dig_fn = lsa_iov_get_digest_cb;
	parse_cfg.max_regs = 1;
	parse_cfg.alloc_ctx = (void *)lsa_info;

	/* parse context */
	ret = bcm_iov_create_parse_context((const bcm_iov_parse_config_t *)&parse_cfg,
			&parse_ctx);
	if (ret != BCME_OK) {
		WL_ERROR(("wl%d: %s parse context creation failed\n",
				wlc->pub->unit, __FUNCTION__));
		goto fail;
	}
	lsa_info->iov_parse_ctx = parse_ctx;

#ifdef WLC_LSA_DUMP_CLR
	/* Clear the counters */
	wlc_dump_add_fns(wlc, "lsa", NULL, wlc_lsa_clear_counters, wlc);
#endif /* WLC_LSA_DUMP_CLR */

	ret = wlc_module_register(wlc->pub, lsa_iovars, "lsa", lsa_info,
			wlc_lsa_doiovar, NULL, wlc_lsa_up, NULL);
	if (ret != BCME_OK) {
		WL_ERROR(("wl%d: %s wlc_module_register() failed\n",
		          wlc->pub->unit, __FUNCTION__));
		goto fail;
	}
	wlc_watchdog_add(wlc, wlc_lsa_watchdog, lsa_info);

	/* set up an scb cubby - this returns 0, or negative on failure. */
	if (wlc_scb_cubby_reserve(wlc, 0, sizeof(lsa_scb_cubby_t), NULL, &lsa_info->scb_sec_handle,
		wlc_lsa_scbcubby_init, wlc_lsa_scbcubby_deinit, NULL, lsa_info)) {
		WL_ERROR(("wl%d: %s: wlc_scb_cubby_reserve failed\n",
			wlc->pub->unit, __FUNCTION__));
		goto fail;
	}

	/* register lsa subcommands */
	ret = bcm_iov_register_commands(lsa_info->iov_parse_ctx, (void *)lsa_info,
			&lsa_sub_cmds[0], (size_t)SUBCMD_TBL_SZ(lsa_sub_cmds), NULL, 0);
	if (ret != BCME_OK) {
		WL_ERROR(("wl%d: %s bcm_iov_register_commands failed\n",
			wlc->pub->unit, __FUNCTION__));
		goto fail;
	}

	/* set the default lsa threshold params */
	lsa_set_default_params_config(lsa_info);

	/* Set default sched mode */
	wlc->pub->sched_mode = PERF_MODE;

	return lsa_info;
fail:
	MODULE_DETACH(lsa_info, wlc_lsa_detach);
	return NULL;
}

void
BCMATTACHFN(wlc_lsa_detach)(wlc_lsa_info_t *lsa_info)
{
	wlc_info_t *wlc = NULL;

	if (lsa_info == NULL) {
		return;
	}

	wlc = lsa_info->wlc;

	(void)bcm_iov_free_parse_context(&lsa_info->iov_parse_ctx,
		(bcm_iov_free_t)lsa_iov_context_free);

	(void)wlc_module_unregister(wlc->pub, "lsa", lsa_info);

	if (lsa_info->trf_stats) {
		MFREE(wlc->osh, lsa_info->trf_stats, sizeof(*lsa_info->trf_stats));
	}

	MFREE(wlc->osh, lsa_info, sizeof(*lsa_info));
}

uint8
wlc_lsa_get_dl_hpp_tid_bitmap(wlc_info_t *wlc, struct scb *scb)
{
	wlc_lsa_info_t *lsa_info = (wlc_lsa_info_t *)wlc->lsa;
	uint8 dl_hpp_tid_bitmap = 0;

	if (SCB_ASSOCIATED(scb) && LSA_OPT(lsa_info, LSA_METHOD_HPP)) {
		lsa_scb_cubby_t *scb_lsa = SCB_LSA_CUBBY(lsa_info, scb);
		uint8 tid;
		for (tid = 0; tid < NUMPRIO; tid++) {
			if (LSA_GET_DLLSA_TID(scb_lsa, tid)) {
				dl_hpp_tid_bitmap |= (1 << tid);
			}
		}
	}

	return dl_hpp_tid_bitmap;
}

uint8
wlc_lsa_get_dl_configured_tid_bitmap(wlc_info_t *wlc, struct scb *scb)
{
	wlc_lsa_info_t *lsa_info = (wlc_lsa_info_t *)wlc->lsa;
	lsa_scb_cubby_t *scb_lsa;

	if (lsa_info == NULL) {
		return 0;
	}
	if (!scb || !SCB_ASSOCIATED(scb)) {
		return 0;
	}
	scb_lsa = SCB_LSA_CUBBY(lsa_info, scb);
	return (uint8)scb_lsa->config_tid_dl[LL_API];
}

#ifdef WDS_FREXP
static void
wlc_lsa_update_rsb_tx(wds_rsb_t* rsb, uint8 prio, uint16 aggn, uint32 agglen)
{
	wds_rsb_txflow_t* txflow = RSB_TXFLOW(rsb, prio);
	ASSERT(txflow);
	if (txflow->lsa_txmpdu != UINT32_MAX) {
		txflow->lsa_txmpdu += aggn;
		if (txflow->lsa_txmpdu < aggn) {
			txflow->lsa_txmpdu = UINT32_MAX;
		}
	}

	if (txflow->lsa_txbyte != UINT32_MAX) {
		txflow->lsa_txbyte += agglen;
		if (txflow->lsa_txbyte < agglen) {
			txflow->lsa_txbyte = UINT32_MAX;
		}
	}
}
#endif /* WDS_FREXP */

static void
wlc_lsa_update_scb_tx(wlc_info_t* wlc, struct scb *scb, uint8 prio, uint16 aggn, uint32 agglen)
{
	tx_flow_data_t *txflow = SCB_TXFLOW(wlc, scb, prio);
	ASSERT(txflow);
	if (txflow->lsa_txmpdu != UINT32_MAX) {
		txflow->lsa_txmpdu += aggn;
		if (txflow->lsa_txmpdu < aggn) {
			txflow->lsa_txmpdu = UINT32_MAX;
		}
	}

	if (txflow->lsa_txbyte != UINT32_MAX) {
		txflow->lsa_txbyte += agglen;
		if (txflow->lsa_txbyte < agglen) {
			txflow->lsa_txbyte = UINT32_MAX;
		}
	}
}

void
wlc_lsa_update_tx(wlc_info_t* wlc, uint16 flowid, uint8 prio, uint16 aggn, uint32 agglen)
{
	struct scb* scb = NULL;
#ifdef WDS_FREXP
	wds_rsb_t* rsb = NULL;
#endif /* WDS_FREXP */

	ASSERT(prio < NUMPRIO);

	/* extract SCB & RSB from a given flowid */
#ifdef WDS_FREXP
	rsb = wlc_rsb_flowid_lookup(wlc, flowid);
	if (rsb) {
		scb = RSB_TO_SCB(rsb);
	}
#endif /* WDS_FREXP */
	if (!scb) {
		scb = wlc_scb_flowid_lookup(wlc, flowid);
	}

#ifdef WDS_FREXP
	if (rsb) {
		wlc_lsa_update_rsb_tx(rsb, prio, aggn, agglen);
	} else
#endif /* WDS_FREXP */
	{
		wlc_lsa_update_scb_tx(wlc, scb, prio, aggn, agglen);
	}
}

#ifdef WDS_FREXP
static void wlc_lsa_get_rsb_txstats(wlc_lsa_info_t *lsa_info, wds_rsb_t *rsb,
	uint8 prio, lsa_txstore_stats_t *txstore,
#ifdef WLTAF
	taf_traffic_stats_t *stats)
#else
	lsa_traffic_stats_t *stats)
#endif /* WLTAF */
{
	bool check = FALSE;
	wds_rsb_txflow_t* txflow = RSB_TXFLOW(rsb, prio);

	/* Below check falls in two conditions:
	 * 1. WD-path: checking current pps.
	 * 2. Dump path: checking previous WD-path stored pps.
	 */
	if (lsa_info->in_watchdog && txflow && txflow->lsa_txmpdu) {
		/* pps = txmpdu */
		if (txflow->lsa_txmpdu == UINT32_MAX) {
			stats->dl.per_second.npkts = UINT32_MAX;
		} else {
			stats->dl.per_second.npkts = txflow->lsa_txmpdu;
		}

		/* Kbits = txbyte * 8 / 1000. (bytes to bit convertion in kbits) */
		if (txflow->lsa_txbyte == UINT32_MAX) {
			stats->dl.per_second.Kbits = UINT32_MAX;
		} else {
			stats->dl.per_second.Kbits = (txflow->lsa_txbyte * 8 / 1000);
		}
		check = TRUE;
	} else if (!lsa_info->in_watchdog && txstore &&
		txstore->lsa_txmpdu_prev[prio]) {
		/* pps = txmpdu */
		if (txstore->lsa_txmpdu_prev[prio] == UINT32_MAX) {
			stats->dl.per_second.npkts = UINT32_MAX;
		} else {
			stats->dl.per_second.npkts = txstore->lsa_txmpdu_prev[prio];
		}

		/* Kbits = txbyte * 8 / 1000. (bytes to bit convertion in kbits) */
		if (txstore->lsa_txbyte_prev[prio] == UINT32_MAX) {
			stats->dl.per_second.Kbits = UINT32_MAX;
		} else {
			stats->dl.per_second.Kbits =
				(txstore->lsa_txbyte_prev[prio] * 8 / 1000);
		}
		check = TRUE;
	}

	if (check) {
		stats->active = TRUE;
	}

	if (lsa_info->in_watchdog) {
		if (txflow) {
			if (txstore) {
				txstore->lsa_txmpdu_prev[prio] = txflow->lsa_txmpdu;
				txstore->lsa_txbyte_prev[prio] = txflow->lsa_txbyte;
			}

			/* Zero for every watchdog */
			txflow->lsa_txmpdu = 0;
			txflow->lsa_txbyte = 0;
		}
	}
}
#endif /* WDS_FREXP */

static void wlc_lsa_get_scb_txstats(wlc_lsa_info_t *lsa_info, struct scb *scb,
	uint8 prio, lsa_txstore_stats_t *txstore,
#ifdef WLTAF
	taf_traffic_stats_t *stats)
#else
	lsa_traffic_stats_t *stats)
#endif /* WLTAF */
{
	bool check = FALSE;
	wlc_info_t *wlc = lsa_info->wlc;
	tx_flow_data_t *txflow = SCB_TXFLOW(wlc, scb, prio);

	/* Below check falls in two conditions:
	 * 1. WD-path: checking current pps.
	 * 2. Dump path: checking previous WD-path stored pps.
	 */
	if (lsa_info->in_watchdog && txflow && txflow->lsa_txmpdu) {
		/* pps = txmpdu */
		if (txflow->lsa_txmpdu == UINT32_MAX) {
			stats->dl.per_second.npkts = UINT32_MAX;
		} else {
			stats->dl.per_second.npkts = txflow->lsa_txmpdu;
		}

		/* Kbits = txbyte * 8 / 1000. (bytes to bit convertion in kbits) */
		if (txflow->lsa_txbyte == UINT32_MAX) {
			stats->dl.per_second.Kbits = UINT32_MAX;
		} else {
			stats->dl.per_second.Kbits = (txflow->lsa_txbyte * 8 / 1000);
		}
		check = TRUE;
	} else if (!lsa_info->in_watchdog && txstore &&
		txstore->lsa_txmpdu_prev[prio]) {
		/* pps = txmpdu */
		if (txstore->lsa_txmpdu_prev[prio] == UINT32_MAX) {
			stats->dl.per_second.npkts = UINT32_MAX;
		} else {
			stats->dl.per_second.npkts = txstore->lsa_txmpdu_prev[prio];
		}

		/* Kbits = txbyte * 8 / 1000. (bytes to bit convertion in kbits) */
		if (txstore->lsa_txbyte_prev[prio] == UINT32_MAX) {
			stats->dl.per_second.Kbits = UINT32_MAX;
		} else {
			stats->dl.per_second.Kbits =
				(txstore->lsa_txbyte_prev[prio] * 8 / 1000);
		}
		check = TRUE;
	}

	if (check) {
		stats->active = TRUE;
	}

	if (lsa_info->in_watchdog) {
		if (txflow) {
			if (txstore) {
				txstore->lsa_txmpdu_prev[prio] = txflow->lsa_txmpdu;
				txstore->lsa_txbyte_prev[prio] = txflow->lsa_txbyte;
			}

			/* Zero for every watchdog */
			txflow->lsa_txmpdu = 0;
			txflow->lsa_txbyte = 0;
		}
	}
}

#ifdef WLTAF
static int
wlc_lsa_get_txstats(wlc_lsa_info_t *lsa_info, lsa_scb_cubby_t *scb_lsa,
	uint8 prio, taf_traffic_stats_t *stats)
#else
static int
wlc_lsa_get_txstats(wlc_lsa_info_t *lsa_info, lsa_scb_cubby_t *scb_lsa,
	uint8 prio, lsa_traffic_stats_t *stats)
#endif /* WLTAF */
{
	lsa_txstore_stats_t *txstore;
	struct scb *scb;

	ASSERT(scb_lsa);

	scb = scb_lsa->scb;
	if (!SCB_ASSOCIATED(scb)) {
		WL_ERROR(("%s %s: LSA SCB VALIDATION FAILED\n", SCB_PFX(scb), __FUNCTION__));
		return BCME_ERROR;
	}

#ifdef WDS_FREXP
	wds_rsb_t *rsb = scb_lsa->rsb;
#endif /* WDS_FREXP */

	ASSERT(prio < NUMPRIO);
	txstore = scb_lsa->txstore;

#ifdef WDS_FREXP
	if (rsb) {
		wlc_lsa_get_rsb_txstats(lsa_info, rsb, prio, txstore, stats);
	} else
#endif /* WDS_FREXP */
	{
		wlc_lsa_get_scb_txstats(lsa_info, scb, prio, txstore, stats);
	}

	return BCME_OK;
}

#ifndef TAF_UL_TID_SUPPORTED
void
wlc_lsa_update_rx(rx_flow_data_t *rxflow, uint8 prio, uint16 aggn, uint32 agglen)
{
	ASSERT(prio < NUMPRIO);

	if (rxflow->lsa_rxmpdu != UINT32_MAX) {
		rxflow->lsa_rxmpdu += aggn;
		if (rxflow->lsa_rxmpdu < aggn) {
			rxflow->lsa_rxmpdu = UINT32_MAX;
		}
	}

	if (rxflow->lsa_rxbyte != UINT32_MAX) {
		rxflow->lsa_rxbyte += agglen;
		if (rxflow->lsa_rxbyte < agglen) {
			rxflow->lsa_rxbyte = UINT32_MAX;
		}
	}
}

/*
 * Input: scb  and prio bitmap
 * Returns total pps for all prio's requested in  prio bitmap
 */
uint32
wlc_lsa_get_rxpps(wlc_info_t *wlc, struct scb *scb, uint8 priobmap)
{
	int tid;
	uint32 totpps = 0;
	lsa_rx_stats_t *rx_stats;
	wlc_lsa_info_t *lsa_info = (wlc_lsa_info_t *)wlc->lsa;
	lsa_scb_cubby_t *scb_lsa;

	if (!SCB_ASSOCIATED(scb)) {
		WL_ERROR(("%s %s: LSA SCB VALIDATION FAILED\n", SCB_PFX(scb), __FUNCTION__));
		return 0;
	}

	scb_lsa = SCB_LSA_CUBBY(lsa_info, scb);
	for (tid = 0; tid < NUMPRIO; tid++) {
		if (priobmap & (1u << tid)) {
			rx_stats = &scb_lsa->rx_stats[tid];
			totpps += rx_stats->rxpps;
		}
	}
	return totpps;
}
#endif /* TAF_UL_TID_SUPPORTED */

#ifndef TAF_UL_TID_SUPPORTED
static int
wlc_lsa_get_rxstats(wlc_lsa_info_t *lsa_info, struct scb *scb, uint8 prio,
#ifdef WLTAF
	taf_traffic_stats_t *stats)
#else
	lsa_traffic_stats_t *stats)
#endif /* WLTAF */
{
	lsa_scb_cubby_t *scb_lsa;
	lsa_rx_stats_t *rx_stats;
	rx_flow_data_t *rxflow;
	lsa_rxstore_stats_t *rxstore;
	bool check = FALSE;

	if (!SCB_ASSOCIATED(scb)) {
		WL_ERROR(("%s %s: LSA SCB VALIDATION FAILED\n", SCB_PFX(scb), __FUNCTION__));
		return BCME_ERROR;
	}

	scb_lsa = SCB_LSA_CUBBY(lsa_info, scb);
	ASSERT(prio < NUMPRIO);
	rx_stats = &scb_lsa->rx_stats[prio];
	rxstore = scb_lsa->rxstore;
	rxflow = SCB_RXFLOW(lsa_info->wlc, scb, prio);

	/* Below check falls in two conditions:
	 * 1. WD-path: checking current pps.
	 * 2. Dump path: checking previous WD-path stored pps.
	 */
	if (lsa_info->in_watchdog && rxflow && rxflow->lsa_rxmpdu) {
		/* pps = rxmpdu */
		if (rxflow->lsa_rxmpdu == UINT32_MAX) {
			stats->rx.mon.ppkts = UINT32_MAX;
		} else {
			stats->rx.mon.ppkts = rxflow->lsa_rxmpdu;
		}

		/* Kbits = rxbyte * 8 / 1000. (bytes to bit convertion in kbits) */
		if (rxflow->lsa_rxbyte == UINT32_MAX) {
			stats->rx.mon.Kbits = UINT32_MAX;
		} else {
			stats->rx.mon.Kbits = rxflow->lsa_rxbyte * 8 / 1000;
		}

		check = TRUE;
	} else if (!lsa_info->in_watchdog && rxstore &&
		rxstore->lsa_rxmpdu_prev[prio]) {
		/* pps = rxmpdu */
		if (rxstore->lsa_rxmpdu_prev[prio] == UINT32_MAX) {
			stats->rx.mon.ppkts = UINT32_MAX;
		} else {
			stats->rx.mon.ppkts = rxstore->lsa_rxmpdu_prev[prio];
		}

		/* Kbits = rxbyte * 8 / 1000. (bytes to bit convertion in kbits) */
		if (rxstore->lsa_rxbyte_prev[prio] == UINT32_MAX) {
			stats->rx.mon.Kbits = UINT32_MAX;
		} else {
			stats->rx.mon.Kbits = rxstore->lsa_rxbyte_prev[prio] * 8 / 1000;
		}

		check = TRUE;
	}

	if (check) {
		stats->rx.pktlen.used = LSA_PKT_LEN_THRESH(lsa_info) - 1;

		stats->active = TRUE;
	}

	if (lsa_info->in_watchdog) {
		rx_stats->rxpps = stats->rx.mon.ppkts;
		if (rxflow) {
			if (rxstore) {
				rxstore->lsa_rxmpdu_prev[prio] = rxflow->lsa_rxmpdu;
				rxstore->lsa_rxbyte_prev[prio] = rxflow->lsa_rxbyte;
			}

			/* Zero for every watchdog */
			rxflow->lsa_rxmpdu = 0;
			rxflow->lsa_rxbyte = 0;
		}
	}
	return BCME_OK;
}
#endif /* TAF_UL_TID_SUPPORTED */
