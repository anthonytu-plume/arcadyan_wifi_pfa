/*
 * This module contains the external definitions for the taf transmit module.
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
 * $Id: wlc_taf.h 879746 2026-09-30 03:49:49Z $
 *
 */
#if !defined(__wlc_taf_h__)
#define __wlc_taf_h__

#ifdef WLTAF

#include <wlc_pub.h>
#include <wlc.h>
#include <wl_dbg.h>

#if defined(EVENT_LOG_COMPILE) && defined(TAF_USE_EVENT_LOG)
#include <event_log.h>
#include <event_log_payload.h>
#endif /* EVENT_LOG_COMPILE && TAF_USE_EVENT_LOG */

/*
 * Module attach and detach functions. This is the tip of the iceberg, visible from the outside.
 * All the rest is hidden under the surface.
 */
extern wlc_taf_info_t *wlc_taf_attach(wlc_info_t *);
extern int wlc_taf_detach(wlc_taf_info_t *);

extern uint32 taf_dbg_idx(wlc_info_t* wlc);

#define _taf_stringify(x...)    #x
#define taf_stringify(x...)     _taf_stringify(x)

#define TAF_LINE                "("taf_stringify(__LINE__)")"

extern const char* taf_assert_fail;
extern const char* taf_assert_fail_carry_on;
extern const char* taf_warn_fail;

#if defined(TAF_DEBUG_VERBOSE) || defined(TAF_USE_EVENT_LOG)

#ifdef WLTAF_DELEGATE
#define DGATE_IDXF               "/%c"
#define DGATE_IDX(w)             ((w) ? ((char)(WLC_LINKID(w) + '0')) : 'X')
#define DGATE_COMMA              /* comma */,
#endif

#ifdef TAF_DBG_TIMING
#define  DELTAF   "(%6u)"
BCMFASTPATH uint32 wlc_taf_log_delta_t(wlc_info_t* wlc);
#else
#define  DELTAF   "%s"
#define wlc_taf_log_delta_t(w)   ""
#endif /* TAF_DBG_TIMING */

#endif /* TAF_DEBUG_VERBOSE || TAF_USE_EVENT_LOG */

#ifdef TAF_DEBUG_VERBOSE

#ifndef TAF_MEMTRACE_USE_EVENT_LOG
extern void wlc_taf_mem_log(wlc_info_t* wlc, const char* func, const char* format, ...);
extern bool wlc_taf_do_mem_log(wlc_info_t *wlc);

#define TAF_LOG_CONSOLE_CAPABLE        FALSE
#define TAF_LOG_TRACE_CAPABLE          TRUE

#define TAF_LOG_CAPABLE                (TAF_LOG_CONSOLE_CAPABLE || TAF_LOG_TRACE_CAPABLE)

#ifdef BCMDBG
#define wlc_taf_do_console_log(w)       (wl_msg_level & WL_TAF_VAL)
#else
extern bool wlc_taf_do_console_log(wlc_info_t *wlc);
#endif /* BCMDBG */

#if TAF_LOG_CONSOLE_CAPABLE
#define TAF_LOG_CONSOLE_DO(w, fmat, ...)	\
					do { \
						if (wlc_taf_do_console_log(w)) { \
							uint32 _sched_idx = \
								taf_dbg_idx((wlc_info_t*)(w)); \
							WL_PRINT(("wl%d:%03x"DGATE_IDXF" " \
								DELTAF" " \
								"%21s: "fmat, \
								WLCWLUNIT(((wlc_info_t*)(w))), \
								_sched_idx & 0xFFF, \
								DGATE_IDX(w) DGATE_COMMA \
								wlc_taf_log_delta_t((w)), \
								__FUNCTION__, ##__VA_ARGS__)); \
						} \
					} while (0)
#else
#define TAF_LOG_CONSOLE_DO(w, fmat, ...)	do {} while (0)
#endif /* TAF_LOG_CONSOLE_CAPABLE */

#if TAF_LOG_TRACE_CAPABLE
#define WL_TAFLOG(_w, _f, ...)          wlc_taf_mem_log(_w, __FUNCTION__, _f, ##__VA_ARGS__)

#define TAF_LOG_TRACE_DO(w, fmat, ...)	do { \
						if (!wlc_taf_do_console_log(w) && \
							wlc_taf_do_mem_log(w)) { \
							WL_TAFLOG((w), (fmat), ##__VA_ARGS__); \
						} \
					} while (0)
#else
#define TAF_LOG_TRACE_DO(w, fmat, ...)	do {} while (0)
#endif
#endif /* !TAF_MEMTRACE_USE_EVENT_LOG */

#if defined(DONGLEBUILD) && !defined(TAF_ACTIVE_DEBUG)
#define TAF_DBG_DELAY(n, d)		if (d) { OSL_DELAY(n); }
#else
#define TAF_DBG_DELAY(n, d)		do {} while (0)
#endif

#define WL_TAFU(...)			WL_TAFF(__VA_ARGS__)
#define WL_TAFN(w, format, ...)		do {} while (0)

#ifdef DONGLEBUILD
extern bool taf_attach_complete;
#else
#define taf_attach_complete     TRUE
#endif

#ifdef TAF_USE_EVENT_LOG
wlc_info_t *wlc_taf_get_wlc(void);
#endif
#endif /* TAF_DEBUG_VERBOSE */

/* redirect WL_TAF() to event log macro */
#ifdef TAF_USE_EVENT_LOG
#define TAF_EVTLOG(tag, args)		EVENT_LOG_COMPACT_CAST_PAREN_ARGS(tag, args)

#define TAF_SEQ_MASK		0x1FFFFFFFu
#ifdef DONGLEBUILD
#define TAF_EL_CNT		1u
#define TAF_EL_CNT_IDX(w)	0u
#else
#define TAF_EL_CNT		4u
#define TAF_EL_CNT_IDX(w)	WLCWLUNIT((wlc_info_t*)(w))
#endif /* DONGLEBUILD */

extern uint32 taf_el_count[TAF_EL_CNT];
#define TAF_SEQ(w)		(taf_el_count[TAF_EL_CNT_IDX(w)]++ & TAF_SEQ_MASK)

#define WL_TAFF(w, format, ...)	do { \
					uint32 _sched_idx = \
						taf_dbg_idx((wlc_info_t*)(w)); \
					TAF_EVTLOG(EVENT_LOG_TAG_TAF_LOG, \
						("(%d) wl%d:%03x" \
						DGATE_IDXF" " \
						DELTAF \
						" %21s: "format, \
						TAF_SEQ(w), \
						WLCWLUNIT(((wlc_info_t*)(w))),	\
					        _sched_idx & 0xFFF, \
					        DGATE_IDX(w) DGATE_COMMA \
					        wlc_taf_log_delta_t((w)), \
						__FUNCTION__, ##__VA_ARGS__));	\
				} while (0)

#if defined(BCMDBG)

/* if BCMDBG, the log will be printed to host console and it is same as before */
#define TAF_ASSERT(exp)		if (!(exp)) { \
					wlc_taf_memtrace_dump(NULL); \
					WL_PRINT(("%s '"taf_stringify(exp)"' %s"TAF_LINE"\n", \
						taf_assert_fail, __FUNCTION__)); \
					TAF_DBG_DELAY(400000, TRUE); \
				} \
				if (taf_attach_complete) { ASSERT(exp); }

#define TAF_WARN(_t, exp)	if (!(exp)) { \
					if (_t) { (_t)->trace.do_trace_dump = TRUE; } \
					WL_PRINT(("%s '"taf_stringify(exp)"' %s"TAF_LINE"\n", \
						taf_warn_fail, __FUNCTION__)); \
				}

#else /* BCMDBG */

/* if even log framework w/o BCMDBG, add a log via event log and do memtrace dump w/o delay */
#define TAF_ASSERT(exp)		if (!(exp)) { \
					wlc_info_t *w = wlc_taf_get_wlc(); \
					if (w) { \
					TAF_EVTLOG(EVENT_LOG_TAG_TAF_LOG, ("wl%d:(%d) " \
						"%s '"taf_stringify(exp)"' %s"TAF_LINE"\n", \
						WLCWLUNIT(((wlc_info_t*)(w))), TAF_SEQ(w), \
						taf_assert_fail, __FUNCTION__));	\
					wlc_taf_memtrace_dump(NULL); \
					} \
				}

#define TAF_WARN(_t, exp)	if (!(exp)) { \
					if (_t) { \
					TAF_EVTLOG(EVENT_LOG_TAG_TAF_LOG, ("wl%d:(%d) " \
						"%s '"taf_stringify(exp)"' %s"TAF_LINE"\n", \
						WLCWLUNIT((_t)->wlc), TAF_SEQ((_t)->wlc), \
						taf_warn_fail, __FUNCTION__));	\
					(_t)->trace.do_trace_dump = TRUE; \
					} else { \
					TAF_EVTLOG(EVENT_LOG_TAG_TAF_LOG, ("wl%d(unknown unit) " \
						"%s '"taf_stringify(exp)"' %s"TAF_LINE"\n", \
						EL_DEF_UNIT, taf_warn_fail, __FUNCTION__)); \
					} \
				}

#endif /* BCMDBG */

#define WL_TAFN(w, format, ...)		do {} while (0)

#else /* TAF_USE_EVENT_LOG */

#ifdef TAF_DEBUG_VERBOSE

#define WL_TAFF(w, fmat, ...)		do { \
						TAF_LOG_CONSOLE_DO((w), fmat, ##__VA_ARGS__); \
						TAF_LOG_TRACE_DO((w), fmat, ##__VA_ARGS__); \
					} while (0)

#define TAF_ASSERT(exp)         if (!(exp)) { \
					wlc_taf_memtrace_dump(NULL); \
					WL_PRINT(("%s '"taf_stringify(exp)"' %s"TAF_LINE"\n", \
						taf_assert_fail, __FUNCTION__)); \
					TAF_DBG_DELAY(400000, TRUE); \
				} \
				if (taf_attach_complete) { ASSERT(exp); }

#define TAF_WARN(_t, exp)       if (!(exp)) { \
					if (_t) { (_t)->trace.do_trace_dump = TRUE; } \
					WL_PRINT(("%s '"taf_stringify(exp)"' %s"TAF_LINE"\n", \
						taf_warn_fail, __FUNCTION__)); \
				}

#else /* TAF_DEBUG_VERBOSE */
#define WL_TAFF(w, format, ...)		WL_TAF_LOGMSG(("wl%d: %21s: "format, \
						WLCWLUNIT(((wlc_info_t*)(w))), \
						__FUNCTION__, ##__VA_ARGS__))

#define TAF_ASSERT(exp)         if (!(exp)) { \
					WL_ERROR(("%s '"taf_stringify(exp)"' %s"TAF_LINE"\n", \
						taf_assert_fail, __FUNCTION__)); \
				} \
				ASSERT(exp)

#define TAF_WARN(_t, exp)		do {} while (0)
#define WL_TAFN(w, format, ...)		do {} while (0)
#define WL_TAFLOG(w, format, ...)	do {} while (0)
#define wlc_taf_do_mem_log(w)		FALSE
#endif /* TAF_DEBUG_VERBOSE */
#endif /* TAF_USE_EVENT_LOG */

#ifndef DGATE_IDXF
#define DGATE_IDXF               ""
#define DGATE_IDX(w)             /* nothing */
#define DGATE_COMMA              /* nothing */
#endif /* DGATE_IDXF */

#ifndef TAF_LOG_CAPABLE
#define TAF_LOG_CAPABLE          FALSE
#endif

#define TAF_MAX_PKT_INDEX            ((1 << TAF_INDEX_BITS) - 1)
#define TAF_MAX_NUM_WINDOWS          (TAF_MAX_PKT_INDEX + 1)
#define TAF_MAKE_WINDOW_INDEX(idx)   ((idx) & TAF_MAX_PKT_INDEX)
#define TAF_NEXT_WINDOW_INDEX(idx)   TAF_MAKE_WINDOW_INDEX(idx + 1)

#define TAF_PKT_SIZE_DEFAULT_DL      1520  /* used in case there is no previous packet known */
#define TAF_PKT_SIZE_DEFAULT_UL_SF   10
#define TAF_PKT_SIZE_DEFAULT_UL      (1 << TAF_PKT_SIZE_DEFAULT_UL_SF)  /* UL rel quantum  */

#define TAF_PKTTAG_NUM_BITS          16
#define TAF_PKTTAG_MAX               ((1 << TAF_PKTTAG_NUM_BITS) - 1)

#define TAF_PKTTAG_RESERVED          (TAF_PKTTAG_MAX - 5)
#define TAF_PKTTAG_DEFAULT           (TAF_PKTTAG_RESERVED + 1)
#define TAF_PKTTAG_PS                (TAF_PKTTAG_RESERVED + 2)
#define TAF_PKTTAG_PROCESSED         (TAF_PKTTAG_RESERVED + 3)
#define TAF_PKTTAG_TAB               (TAF_PKTTAG_RESERVED + 4)
#define TAF_PKTTAG_DELEGATE          (TAF_PKTTAG_RESERVED + 5)

#define TAF_WINDOW_MAX               65535
#define TAF_MICROSEC_MAX             TAF_WINDOW_MAX

#define TAF_MICROSEC_TO_PKTTAG(a)    TAF_UNITS_TO_PKTTAG(TAF_MICROSEC_TO_UNITS(a))
#define TAF_PKTTAG_TO_MICROSEC(a)    TAF_UNITS_TO_MICROSEC(TAF_PKTTAG_TO_UNITS((a)))

#define TAF_PKTTAG_TO_UNITS(a)       (a)
#define TAF_UNITS_TO_PKTTAG(a)       (MIN((a), TAF_PKTTAG_RESERVED))

#define TAF_PKTBYTES_COEFF_BITS      15
#define TAF_PKTBYTES_COEFF           (1 << TAF_PKTBYTES_COEFF_BITS)

#define TAF_RETRIG_TIME_NORM	     502000

static INLINE uint32 taf_pktbytes_to_units(uint16 len, uint32 pktrate, uint32 byterate, uint32 min)
{
	uint32 pkt_units = ((len * byterate) + (1 << (TAF_PKTBYTES_COEFF_BITS - 1))) >>
		TAF_PKTBYTES_COEFF_BITS;

	if (pkt_units < min) {
		pkt_units = min;
	}

	pkt_units += pktrate >> TAF_PKTBYTES_COEFF_BITS;

	if (pkt_units == 0) {
		pkt_units = 1;
	}
	return pkt_units;
}

#define TAF_PKTBYTES_TO_UNITS(len, p, b, min)      taf_pktbytes_to_units(len, p, b, min)

#define TAF_UNITS_TO_PKTBYTES(units, p, b)  ((((units) << TAF_PKTBYTES_COEFF_BITS) - (p)) / (b))

#define TAF_EFF_RATE_KBPS(p, b)      \
	TAF_UNITS_TO_PKTBYTES(TAF_MICROSEC_TO_UNITS((uint32)8000), (p), (b))

/* TAF mode */
typedef enum {
	TAF_PUBMODE_PERF,
	TAF_PUBMODE_LAT,
	TAF_NUM_PUBMODE_TYPES
} taf_pubmode_t;

typedef enum {
	TAF_RELEASE_LIKE_IAS = 0x1A5,
	TAF_RELEASE_LIKE_IAS_TAB = 0x1A57AB,
	TAF_RELEASE_LIKE_IAS_DELEGATE = 0x1A5D6A7E,
	TAF_RELEASE_LIKE_DEFAULT = 0xDEF
} taf_release_like_t;

#ifdef WLTAB
#define TAF_IS_IAS(like)     ((like) == TAF_RELEASE_LIKE_IAS || \
				(like) == TAF_RELEASE_LIKE_IAS_TAB || \
				(like) == TAF_RELEASE_LIKE_IAS_DELEGATE)

#define TAF_IS_TAB(like)     ((like) == TAF_RELEASE_LIKE_IAS_TAB)

#define TAF_IS_DELEGATE(like)     ((like) == TAF_RELEASE_LIKE_IAS_DELEGATE)
#else
#define TAF_IS_IAS(like)          ((like) == TAF_RELEASE_LIKE_IAS)
#define TAF_IS_TAB(like)          FALSE
#define TAF_IS_DELEGATE(like)     FALSE
#endif

typedef enum {
	TAF_RELEASE_MODE_REAL,
#ifdef WLCFP
	TAF_RELEASE_MODE_REAL_FAST,
#endif
	TAF_RELEASE_MODE_VIRTUAL
} taf_release_mode_t;

typedef enum {
	TAF_REL_COMPLETE_NULL,

	TAF_REL_COMPLETE_EMPTIED,
	TAF_REL_COMPLETE_EMPTIED_PS,
	TAF_REL_COMPLETE_TIME_LIMIT,
	TAF_REL_COMPLETE_REL_LIMIT,
#ifdef WLTAB
	TAF_REL_COMPLETE_TAB_LIMIT,
	TAF_REL_COMPLETE_L2_UNAVAIL,
	TAF_REL_COMPLETE_L2_PENDING,
	TAF_REL_COMPLETE_AGG_TAB,
#endif
	TAF_REL_COMPLETE_FULFILLED,
	TAF_REL_COMPLETE_FULFILLED_PS,

	TAF_REL_COMPLETE_NOTHING,
	TAF_REL_COMPLETE_NOTHING_AGG,
#ifdef WLSQS
	TAF_REL_COMPLETE_WAITING_V2R,
#endif
	TAF_REL_COMPLETE_PARTIAL,
	TAF_REL_COMPLETE_CFP_START,
#ifdef HNDPQP
	TAF_REL_COMPLETE_PQP_WAIT,
#endif

	TAF_REL_COMPLETE_ERR,
	TAF_REL_COMPLETE_CFP_ERR,
	TAF_REL_COMPLETE_CFP_INV,
	TAF_REL_COMPLETE_NO_BUF,
	/*
	 * Various 'BLOCKED' completion codes are subdivided here. To avoid having to update
	 * the TAF_REL_COMPLETE_IS_BLOCKED() macro when adding a new status, we group them
	 * between TAF_REL_COMPLETE_BLOCKED_FIRST and TAF_REL_COMPLETE_BLOCKED_LAST. We still
	 * need to add them to all switch/case statements as the ' ... ' case is not allowed.
	 *
	 * Remember to update the enum to name mapping, taf_rel_complete_text[] in wlc_taf.c !
	 */
	TAF_REL_COMPLETE_BLOCKED_FIRST,
	TAF_REL_COMPLETE_BLOCKED_DATAFIFO = TAF_REL_COMPLETE_BLOCKED_FIRST,
	TAF_REL_COMPLETE_BLOCKED_SUSP_FIFOS,
	TAF_REL_COMPLETE_BLOCKED_ACTIVE_QUEUE,
	TAF_REL_COMPLETE_BLOCKED_SCB_TXEVAL,
	TAF_REL_COMPLETE_BLOCKED_TX_PENDING,
	TAF_REL_COMPLETE_BLOCKED_NO_ROOM,
#ifdef WLTAB
	TAF_REL_COMPLETE_BLOCKED_REMOTE,
#endif
	TAF_REL_COMPLETE_BLOCKED_DROPBLOCK,
	TAF_REL_COMPLETE_BLOCKED_LAST = TAF_REL_COMPLETE_BLOCKED_DROPBLOCK,

	TAF_REL_COMPLETE_FULL,
	TAF_REL_COMPLETE_BOUNCED,

	TAF_REL_COMPLETE_PS,
	TAF_REL_COMPLETE_RESTRICTED,
	TAF_REL_COMPLETE_RESTRICTED_UL,
	TAF_NUM_REL_COMPLETE_TYPES
} taf_release_complete_t;

/*
 * Is the completion a "blocked" status ?
 */
#define TAF_REL_COMPLETE_IS_BLOCKED(status) \
	((status >= TAF_REL_COMPLETE_BLOCKED_FIRST) && \
	 (status <= TAF_REL_COMPLETE_BLOCKED_LAST))

typedef struct taf_ias_public {
	bool    force;
	bool    was_emptied;
	bool    is_ps_mode;
	bool    important;
	bool    hpp_only;
	bool    txthrottle;
	bool    nss_flag;			/* NSS recommendation */
#ifdef WLTAF_DELEGATE
	bool    mlo_inactive;
#endif
	volatile bool bounced;
#ifdef BCMHWA
	bool    max_npkt_limit_check;
#endif
	uint8   index;
	uint8   aggsf;
	uint8   mu_pair_count;
	uint8   opt_aggs;
	uint8   opt_aggp;
	uint16  opt_aggp_limit;
	uint16  npkts_for_release;
	uint16  estimated_pkt_size_mean;
	uint16  pairing_id;
	uint16  min_mpdu_dur_units;
	uint16  traffic_count_available;
	uint16  future_traffic;
	uint16  min_rel_count;
	uint32  time_limit_units;
	uint32  released_units_limit;
	uint32  max_npkt_limit;
#ifdef WLTAB
	uint32  tab_release_limit;
	uint32  overrelease_target;
	struct {
		uint32  byte_rate;
		uint32  pkt_rate;
	} alternate;
#endif
	uint32  byte_rate;
	uint32  pkt_rate;
	uint32  kbps;
	uint32  eff_phy_kbps;
	uint32  timestamp;
#ifdef WLSQS
	uint8   margin;
	struct {
		uint32 release;
		uint32 released_units;
	} virtual;
	struct {
		uint32 release;
		uint32 released_units;
	} pending;
#endif /* WLSQS */
	struct {
		uint32 units;
	} extend;
	struct {
		uint32 release;
		uint32 npkts;
		uint32 released_units;
		uint32 released_bytes;
#ifdef WLTAB
		uint32 tab_release;
#endif
	} actual;
#ifdef WLTAB
	struct {
		uint32 release;
		uint32 released_units;
	} remote;
#endif
	struct {
		int32 units_to_fill;
		uint32 release;
		uint32 released_units;
		uint32 released_bytes;
	} total;
} taf_ias_public_t;

typedef struct taf_def_public {
	bool    was_emptied;
	bool    is_ps_mode;
	struct {
		uint32 release;
		uint32 release_limit;
		uint32 released_bytes;
	} actual;
} taf_def_public_t;

/* extended 'mutype' used by TAF to notify release traffic technology */
typedef enum {
#ifdef WL11BE
	TAF_REL_TYPE_EHTULOFDMA   = -TX_STATUS_MUTP_EHTOM, /* -6 */
	TAF_REL_TYPE_EHTULMUMIMO  = -TX_STATUS_MUTP_EHTMM, /* -5 */
#endif /* WL11BE */
	TAF_REL_TYPE_NOT_ASSIGNED = -4,                    /* -4 */
	TAF_REL_TYPE_SU           = -3,                    /* -3 */
	TAF_REL_TYPE_HEULOFDMA    = -TX_STATUS_MUTP_HEOM,  /* -2 */
	TAF_REL_TYPE_HEULMUMIMO   = -TX_STATUS_MUTP_HEMM,  /* -1 */
	TAF_REL_TYPE_VHMUMIMO     = TX_STATUS_MUTP_VHTMU,  /* 0 */
	TAF_REL_TYPE_HEMUMIMO     = TX_STATUS_MUTP_HEMM,   /* 1 */
	TAF_REL_TYPE_HEOFDMA      = TX_STATUS_MUTP_HEOM,   /* 2 */
#ifdef WL11BE
	TAF_REL_TYPE_EHTMUMIMO    = TX_STATUS_MUTP_EHTMM,  /* 5 */
	TAF_REL_TYPE_EHTOFDMA     = TX_STATUS_MUTP_EHTOM,  /* 6 */
#endif /* WL11BE */
} taf_release_type_t;

typedef struct  taf_scheduler_public {
	taf_release_like_t  how;
	taf_release_mode_t  mode;
	taf_release_type_t  type;
	taf_release_complete_t complete;
	union {
		taf_ias_public_t  ias;
		taf_def_public_t  def;
	};
} taf_scheduler_public_t;

typedef enum {
	TAF_NO_SOURCE,
	TAF_UL,
	TAF_PUQ,
	TAF_PSQ,
	TAF_NAR,
	TAF_AMPDU,
	TAF_DELEGATE2,	/* AAP side L2 data source */
	TAF_SQSHOST,
	TAF_DELEGATE1,	/* AAP side L1 data source */

	TAF_NUM_PUBLIC_SOURCES
} taf_source_index_public_t;

#define TAF_SQS_TRIGGER_TID       -2
#define TAF_SQS_V2R_COMPLETE_TID  -3

#define TAF_SET_TAG(tag)            (tag)->flags3 |= WLF3_TAF_TAGGED
#define TAF_UNSET_TAG(tag)          (tag)->flags3 &= ~WLF3_TAF_TAGGED
#define TAF_SET_TAG_UNITS(tag, u)   (tag)->pktinfo.taf.ias.units = u
#define TAF_SET_TAG_IDX(tag, idx)   (tag)->taf.ias.index = idx
#define TAF_GET_TAG_IDX(tag)        (tag)->taf.ias.index
#define TAF_GET_TAG_UNITS(tag)      (tag)->pktinfo.taf.ias.units
#define TAF_IS_TAGGED(tag)          (((tag)->flags3 & WLF3_TAF_TAGGED) ? TRUE : FALSE)
#ifdef WLTAB
#define TAF_SET_TAG_TAB(tag, v)     do { (tag)->taf.ias.tab = (v) ? 1 : 0; } while (0)
#define TAF_GET_TAG_TAB(tag)        (tag)->taf.ias.tab
#else
#define TAF_SET_TAG_TAB(tag, v)     do { } while (0)
#define TAF_GET_TAG_TAB(tag)        0
#endif

#define TAF_SET_TAG_IMPORTANT(tag, v)    do { (tag)->taf.ias.important = (v) ? 1 : 0; } while (0)
#define TAF_GET_TAG_IMPORTANT(tag)       (tag)->taf.ias.important
#define TAF_SET_TAG_TXTHROTTLE(tag, v)   do { (tag)->taf.ias.txthrtl = (v) ? 1 : 0; } while (0)
#define TAF_GET_TAG_TXTHROTTLE(tag)      (tag)->taf.ias.txthrtl
#define TAF_SET_TAG_HPPONLY(tag, v)      do { (tag)->taf.ias.hpp_only = (v) ? 1 : 0; } while (0)
#define TAF_GET_TAG_HPPONLY(tag)         (tag)->taf.ias.hpp_only
#define TAF_SET_TAG_NSS_FLAG(tag, v)      do { (tag)->taf.ias.nss_flag = (v) ? 1 : 0; } while (0)
#define TAF_GET_TAG_NSS_FLAG(tag)         (tag)->taf.ias.nss_flag
#define TAF_GET_TAG_MTHD(tag)            (tag)->taf.raw
#define TAF_GET_TAG_PKTINFO(tag)         (tag)->pktinfo.taf.raw

#define TAF_PKT_IS_TAGGED(p)      TAF_IS_TAGGED(WLPKTTAG(p))
#define TAF_PKT_IS_UL(p)          ((WLPKTTAG(p)->flags & WLF_UTXD) ? TRUE : FALSE)

#define TAF_PARAM(p)              (void*)((size_t)(p))

#define TAF_TAB_ENABLED(pub)	(pub)->ucode_tab_en

typedef enum {
	TAF_LINKSTATE_NONE,
	TAF_LINKSTATE_INIT,
	TAF_LINKSTATE_ACTIVE,
	TAF_LINKSTATE_NOT_ACTIVE,
	TAF_LINKSTATE_HARD_RESET,
	TAF_LINKSTATE_SOFT_RESET,
	TAF_LINKSTATE_REMOVE,
#ifdef WLTAB
	TAF_LINKSTATE_INFLIGHT_INCR,
	TAF_LINKSTATE_INFLIGHT_DECR,
	TAF_LINKSTATE_DONTQ,
#endif

	TAF_NUM_LINKSTATE_TYPES
} taf_link_state_t;

typedef enum {
	TAF_BSS_STATE_NONE,
	TAF_BSS_STATE_AMPDU_AGGREGATE_OVR,
	TAF_BSS_STATE_AMPDU_AGGREGATE_TID,
#ifdef WL_MLO
	TAF_BSS_STATE_MLO_LINK_INFO,
#endif
	TAF_NUM_BSS_STATE_TYPES
} taf_bss_state_t;

typedef enum {
	TAF_SCBSTATE_NONE,
	TAF_SCBSTATE_INIT,
	TAF_SCBSTATE_EXIT,
	TAF_SCBSTATE_RESET,
	TAF_SCBSTATE_CLOSE,
	TAF_SCBSTATE_SOURCE_ENABLE,
	TAF_SCBSTATE_SOURCE_DISABLE,
	TAF_SCBSTATE_WDS,
	TAF_SCBSTATE_DWDS,
	TAF_SCBSTATE_SOURCE_UPDATE,
	TAF_SCBSTATE_UPDATE_BSSCFG,
	TAF_SCBSTATE_POWER_SAVE,
	TAF_SCBSTATE_OFF_CHANNEL,
	TAF_SCBSTATE_DATA_BLOCK_OTHER,
	TAF_SCBSTATE_MU_DL_VHMIMO,
	TAF_SCBSTATE_MU_DL_HEMIMO,
	TAF_SCBSTATE_MU_DL_HEOFDMA,
#ifdef WL11BE
	TAF_SCBSTATE_MU_DL_EHTMIMO,
	TAF_SCBSTATE_MU_DL_EHTOFDMA,
#endif
	TAF_SCBSTATE_MU_UL_HEOFDMA,
	TAF_SCBSTATE_MU_UL_HEMIMO,
#ifdef WL11BE
	TAF_SCBSTATE_MU_UL_EHTOFDMA,
	TAF_SCBSTATE_MU_UL_EHTMIMO,
#endif
	TAF_SCBSTATE_TWT_SP_ENTER,
	TAF_SCBSTATE_TWT_SP_EXIT,

	TAF_SCBSTATE_GET_TRAFFIC_ACTIVE,
#ifdef WLTAB
	TAF_SCBSTATE_GET_TRAFFIC_LEVELS,
#endif
#ifdef WLTAF_DELEGATE
	TAF_SCBSTATE_GET_DELEGATE_TRAFFIC,
#endif
#if defined(WL_MLO)
	TAF_SCBSTATE_MLO_LINK_INFO,
	TAF_SCBSTATE_MLO_UPDATE_TID_MAP,
#endif /* WL_MLO */
	TAF_NUM_SCBSTATE_TYPES
} taf_scb_state_t;

typedef enum {
	TAF_TXPKT_STATUS_NONE,
	TAF_TXPKT_STATUS_REGMPDU,
	TAF_TXPKT_STATUS_PKTFREE,
	TAF_TXPKT_STATUS_PKTFREE_RESET,
	TAF_TXPKT_STATUS_PKTFREE_DROP,
	TAF_TXPKT_STATUS_UPDATE_TXSTATS,
	TAF_TXPKT_STATUS_UPDATE_RATE,
	TAF_TXPKT_STATUS_SUPPRESSED,
	TAF_TXPKT_STATUS_UL_SUPPRESSED,
	TAF_TXPKT_STATUS_SUPPRESSED_FREE,
	TAF_TXPKT_STATUS_PS_QUEUED,
	TAF_TXPKT_STATUS_REQUEUED,
	TAF_TXPKT_STATUS_TRIGGER_COMPLETE, /* ULMU trigger completion */
#ifdef WLTAB
	TAF_TXPKT_STATUS_TAB_COMPLETE,
	TAF_TXPKT_STATUS_TAB_INTERMEDIATE,
	TAF_TXPKT_STATUS_INTERMEDIATE,
#endif
	TAF_NUM_TXPKT_STATUS_TYPES
} taf_txpkt_state_t;

typedef enum {
	TAF_RXPKT_STATUS_NONE,
	TAF_RXPKT_STATUS_UPDATE_BYTE_PKT_RATE,
	TAF_RXPKT_STATUS_UPDATE_QOS_NULL,
	TAF_RXPKT_STATUS_UPDATE_BYTE_PKT_RATE_TRIG_STATUS,
	TAF_RXPKT_STATUS_UPDATE_STATS_TRIG_STATUS,
	TAF_RXPKT_STATUS_UPDATE_SCHED_BYTES,
	TAF_RXPKT_STATUS_GET_BYTE_RATE,
	TAF_RXPKT_STATUS_GET_PHY_RATE,
	TAF_RXPKT_STATUS_GET_PKT_INFO,
	TAF_RXPKT_STATUS_GET_RX_PKT_RATE,
	TAF_RXPKT_STATUS_GET_SCHED_RATE,
	TAF_RXPKT_STATUS_GET_RX_AGG_PKT_RATE,
	TAF_RXPKT_STATUS_GET_RX_AGGREGATION,
	TAF_RXPKT_STATUS_GET_MAX_RX_AGGREGATION,
	TAF_RXPKT_STATUS_GET_SCHED_DPKT_OVER,
	TAF_RXPKT_STATUS_GET_QNULL_DECI_RATE,
	TAF_RXPKT_STATUS_GET_QNULL_ELAPSED,

	TAF_NUM_RXPKT_STATUS_TYPES
} taf_rxpkt_state_t;

typedef struct {
	struct {
		uint16 average;
		uint16 peak;
	} size;
	struct {
		uint16 average;
		uint16 peak;
	} aggn;
} taf_rxpkt_info_t;

typedef struct {
	struct {
		uint32 total_agglen;
		uint16 aggn;
		uint16 rxstat_aggn;
		uint16 max_agglen;
		uint16 min_agglen;
		uint32 rate;
	} rx;
#ifdef WL_ULMU
	struct {
		uint32 total_agglen;
		uint16 aggn;
		uint16 qos_nulls;
		uint16 qos_null_only;
		uint8  trig_count;
		uint8  nusrs;
		uint32 duration;
		uint32 total_qos_null_len;
		uint32 rate;
	} tgsts;
#endif
} taf_rxpkt_stats_t;

struct taf_txpkt_stats {
	struct {
		uint8 nssidx;
		uint8 tt; /* mapped on type ampdu_ppdu_tt_e */
		uint16 succ_count;
		uint16 tx_count;
		uint32 airtime;
		uint32 rate;
	} txsts;
};

typedef enum {
	TAF_SCHED_STATE_NONE,
	TAF_SCHED_STATE_DATA_BLOCK_FIFO,
	TAF_SCHED_STATE_REWIND,
	TAF_SCHED_STATE_RESET,
	TAF_SCHED_STATE_RESYNC,
	TAF_SCHED_STATE_RESYNC_UL,
	TAF_SCHED_STATE_MU_DL_VHMIMO,
	TAF_SCHED_STATE_MU_DL_HEMIMO,
	TAF_SCHED_STATE_MU_DL_HEOFDMA,
	TAF_SCHED_STATE_MU_UL_HEOFDMA,
	TAF_SCHED_STATE_MU_UL_HEMIMO,
#ifdef WL11BE
	TAF_SCHED_STATE_MU_DL_EHTOFDMA,
	TAF_SCHED_STATE_MU_DL_EHTMIMO,
	TAF_SCHED_STATE_MU_UL_EHTOFDMA,
	TAF_SCHED_STATE_MU_UL_EHTMIMO,
#endif
	TAF_SCHED_STATE_TX_MPDU_DENSITY,
	TAF_SCHED_STATE_RX_MPDU_DENSITY,
	TAF_SCHED_STATE_DL_SUSPEND,
	TAF_SCHED_STATE_DL_RESUME,
#ifdef WLTAB
	TAF_SCHED_STATE_DL_L1_SUSPEND,
	TAF_SCHED_STATE_DL_L1_RESUME,
#endif
	TAF_SCHED_STATE_UL_SUSPEND,
	TAF_SCHED_STATE_UL_RESUME,
	TAF_SCHED_STATE_DL_SUSPEND_STATUS,
	TAF_SCHED_STATE_UL_SUSPEND_STATUS,
	TAF_SCHED_STATE_DL_HIGHPRIO,
	TAF_SCHED_STATE_DL_THRTLE,
	TAF_SCHED_STATE_DL_REL_STATUS,
	TAF_SCHED_STATE_DL_RELINQUISH,
	TAF_SCHED_STATE_SET_MODE,
	TAF_SCHED_STATE_PROTECTED,
#ifdef WLTAB
	TAF_SCHED_STATE_TAB_MODE,
	TAF_SCHED_STATE_REMOTE_BLOCK,
	TAF_SCHED_STATE_REMOTE_IS_BLOCKED,
#endif
#ifdef WLTAF_DELEGATE
	TAF_SCHED_STATE_BA_UPDATE,
	TAF_SCHED_STATE_DATA_BLOCK_REMOTE,
	TAF_SCHED_STATE_L2_ENABLE,
	TAF_SCHED_STATE_INSTANCE,
#endif
#ifdef WL_MLO
	TAF_SCHED_STATE_MLO_UPD,
	TAF_SCHED_STATE_TID_LINK_MAP,
#endif /* WL_MLO */
	TAF_NUM_SCHED_STATE_TYPES
} taf_sched_state_t;

typedef enum {
	TAF_SCHED_TRIG_RETRIG_OTHER,
	TAF_SCHED_TRIG_RETRIG_TIMER,
	TAF_SCHED_TRIG_TXS,
	TAF_SCHED_TRIG_SQS,
	TAF_SCHED_TRIG_NAR,
#if !defined(DONGLEBUILD) && !defined(WL_SPC) && !defined(BCM_WKB)
	TAF_SCHED_TRIG_AMPDU,
#endif
	TAF_NUM_SCHED_TRIG_TYPES
} taf_sched_trig_type_t;

typedef struct {
	uint16 avg;
	uint16 max;
	uint16 used;
	uint16 min;
} taf_traffic_plen_stats_t;

typedef struct {
	struct {
		uint8  max;
		uint8  achvd;
	} aggsf;

	struct {
		uint16 npacket_len;
		uint32 bytes;
		uint32 units;
		uint32 npkts;    /* sdu pkts (ethernet pkts) */
		uint32 ppkts;    /* mpdu pkts (amsdu agg) */
		uint32 nusrs_dcount;
	} release;

	struct {
		uint32 interval;
		uint32 count;
		uint16 airtime;
		uint16 Mbits;
		uint32 Kbits;
		uint32 npkts;    /* sdu pkts (ethernet pkts) */
		uint32 ppkts;    /* mpdu pkts (amsdu agg) */
		uint32 bytes;
		uint32 units;
	} per_second;
} taf_traffic_dl_stats_t;

typedef struct {
	struct {
		uint32 apkts;    /* agg pkts (ampdus) */
		uint32 dmpdus;   /* deci mpdus ie mpdusperampdu x 10 */
		uint32 dsdus;    /* deci sdus x 10 */
		uint32 bytes;    /* ampdu len */
		uint32 duration; /* microseconds */
	} agg;

	struct {
		uint16 airtime;
		uint16 nss100;
	} mon;
} taf_traffic_tx_stats_t;

typedef struct {
	taf_traffic_plen_stats_t pktlen;

	struct {
		uint16 nusrs_dcount;
		uint32 bytes;
		uint32 units;
		int32  deci_pkts;
	} release;

	struct {
		uint32 interval;
		uint32 count;
		uint16 airtime;
		uint16 Mbits;
		int32  Kbits_adj;
		uint32 Kbits;
		uint32 units;
		uint32 ppkts;
		uint32 update_interval;
		uint32 update_dcount;
	} per_second;

	uint32	ul_txdur;
} taf_traffic_ul_stats_t;

typedef struct {
	taf_traffic_plen_stats_t pktlen;

	struct {
		uint16 aggn;
		uint16 aggn_max;
		uint16 sudur;
		uint16 nusrs_dcount;
		uint16 airtime;
		uint32 rate_Kbits;
		uint16 Mbits;
		uint32 Kbits;
		uint32 bytes;
		uint32 ppkts;
		uint32 apkts;
		uint32 trignull_dcount;
		uint32 triggers_dcount;
		uint32 triggers_sched_dcount;
	} mon;
} taf_traffic_rx_stats_t;

typedef struct {
	uint32 txthrtl_cnt;	/* HPP and TXthrottle cnt */
	uint32 only_cnt;	/* HPP only cnt */
} taf_traffic_hp_stats_t;

typedef struct {
	uint32 min_l2;   /* tracks the low watermark of level 2 (puq queued) traffic */

	struct {
		uint32 units;
		uint32 nusrs_dcount;
		uint32 hpp_count;
		uint32 l2_count;
	} release;

	struct {
		uint32 count;
		struct {
			uint32 reason_empty;
			uint32 reason_emlsr;
			uint32 reason_noconsume;
			uint32 reason_other;
		} pcent;
		struct {
			uint32 reason_empty;
			uint32 reason_emlsr;
			uint32 reason_noconsume;
			uint32 reason_other;
		} rate10;
		uint32 units_consumed;
		uint32 airtime_consumed;
		uint32 nusrs_dcount;
		uint32 aggp_per_tab;
		uint32 aggp_dur;
	} status;

	struct {
		uint32 interval;
		uint32 count;
		uint32 l2_count;
		uint32 mufirst;
		uint32 status;
		uint16 airtime;
		uint32 units;
	} per_second;
} taf_traffic_tb_stats_t;

typedef enum {
	TAF_TRAFFIC_STATS_NULL = 0,
	TAF_TRAFFIC_STATS_DL,		/* Downlink: what TAF is trying to do */
	TAF_TRAFFIC_STATS_TX,		/* Transmitted, what happened in the Downlink */
	TAF_TRAFFIC_STATS_UL,		/* Uplink, what TAF is trying to do */
	TAF_TRAFFIC_STATS_RX,		/* Received, what happened in the receive side */
	TAF_TRAFFIC_STATS_HP,		/* high priority stats, private for LSA module */
	TAF_TRAFFIC_STATS_TB,		/* tab release */
	TAF_TRAFFIC_STATS_TC		/* tab completion */
} taf_traffic_stats_kind_t;

typedef struct {
	taf_traffic_stats_kind_t kind;
	bool active;
	bool inc_rsb_stats;
	uint8 instance;
	union {
		taf_traffic_dl_stats_t dl;	/* Downlink: what TAF is trying to do */
		taf_traffic_tx_stats_t tx;	/* Transmitted, what happened in the Downlink */
		taf_traffic_ul_stats_t ul;	/* Uplink, what TAF is trying to do */
		taf_traffic_rx_stats_t rx;	/* Received, what happened in the receive side */
		taf_traffic_hp_stats_t hp;	/* high priority stats, private for LSA module */
		taf_traffic_tb_stats_t tb;	/* tab release */
	};
} taf_traffic_stats_t;

typedef union {
	struct {
		bool update_pending;		/* TAF internal use: deferred update */
		uint8 active_link_map;		/* MLO_V1: active link map */
		uint8 client_mode;		/* MLO_V1: client mode (STR, EMLSR, ...) */
		uint8 unused;
	};
	uint32 u32;
} taf_mlo_link_info_param_t; /* wlc_taf_scb_state_update(TAF_SCBSTATE_MLO_LINK_INFO) parameter */
STATIC_ASSERT(sizeof(taf_mlo_link_info_param_t) == sizeof(uint32));

/* DL/UL SET/GET/CLEAR HIGHPRIO macros */
typedef enum {
	TAF_HIGHPRIO_SET,
	TAF_HIGHPRIO_CLR,
	TAF_HIGHPRIO_GET
} taf_highprio_t;

#define TAF_UL_PRIO          PRIO_8021D_BE

static INLINE uint16 taf_ul_pktsize(uint16 mean, uint16 max)
{
	int32 diff = max - mean;

	if (diff < 0) {
		return max;
	} else if (diff < (max >> 3)) {
		/* mean and max are close (within ~12%), so use max */
		return max;
	} else {
		return mean;
	}
}

extern int  wlc_taf_bypass_enable(wlc_taf_info_t *taf_info, bool enable);
extern bool wlc_taf_enabled(wlc_taf_info_t* taf_info);
extern bool wlc_taf_in_use(wlc_taf_info_t* taf_info);
extern bool wlc_taf_tab_enabled(wlc_taf_info_t* taf_info);
extern bool wlc_taf_in_reset(wlc_taf_info_t *taf_info);
extern bool wlc_taf_ul_enabled(wlc_taf_info_t* taf_info);
extern bool wlc_taf_scheduler_running(wlc_taf_info_t* taf_info);
extern bool wlc_taf_nar_in_use(wlc_taf_info_t* taf_info, bool * enabled);
extern bool wlc_taf_psq_in_use(wlc_taf_info_t* taf_info, bool * enabled);
extern bool wlc_taf_scheduler_blocked(wlc_taf_info_t* taf_info);
#ifndef SCB_TRAFFIC_MONITOR
extern bool wlc_taf_scb_active(wlc_info_t *wlc, struct scb* scb);
#endif
extern void wlc_taf_inhibit_next_relinquish(wlc_info_t *wlc);
extern int32 wlc_taf_get_max_flow_size(wlc_taf_info_t* taf_info);
extern int32 wlc_taf_get_max_possible_flow_size(wlc_taf_info_t* taf_info);

#if defined(BCMDBG) || (defined(TAF_DBG) && defined(TAF_USE_EVENT_LOG) && \
	defined(USE_STR_TO_CHAR_FORMAT))
#define wlc_taf_inhibit(_w, _i)        wlc_taf_inhibit_fn((_w), (_i), __FUNCTION__)
extern bool wlc_taf_inhibit_fn(wlc_info_t *wlc, bool inhibit, const char * caller);
#else
extern bool wlc_taf_inhibit(wlc_info_t *wlc, bool inhibit);
#endif
extern bool wlc_taf_scheduler_config_locked(wlc_taf_info_t* taf_info);

extern void wlc_taf_pkts_enqueue(wlc_taf_info_t* taf_info, uint16 flowid, int tid,
	taf_source_index_public_t source, int pkts);

extern void wlc_taf_pkts_dequeue(wlc_taf_info_t* taf_info, sqs_client_e sqs_client,
	uint16 flowid, int tid, int pkts);

extern uint16 wlc_taf_traffic_active(wlc_taf_info_t* taf_info, struct scb* scb, int tid);

extern void wlc_taf_bss_state_update(wlc_taf_info_t* taf_info, wlc_bsscfg_t *bsscfg, void* update,
	taf_bss_state_t state);

extern void wlc_taf_link_state(wlc_taf_info_t* taf_info, struct scb* scb, int tid,
	taf_source_index_public_t source, taf_link_state_t state);

extern int wlc_taf_scb_state_update(wlc_taf_info_t* taf_info, uint16 flowid,
	taf_source_index_public_t source, void* update, taf_scb_state_t state);

extern bool wlc_taf_txpkt_status(wlc_taf_info_t* taf_info, struct scb* scb, int tid, void* p,
	taf_txpkt_state_t status);

extern bool wlc_taf_rxpkt_status(wlc_taf_info_t* taf_info, struct scb* scb, int tid, int count,
	void* data, taf_rxpkt_state_t status);

extern void wlc_taf_rate_override(wlc_taf_info_t* taf_info, ratespec_t rspec, wlcband_t *band);

extern int32 wlc_taf_sched_state(wlc_taf_info_t* taf_info, uint16 flowid, int tid,
	int arg, taf_source_index_public_t source, taf_sched_state_t state);

extern bool wlc_taf_schedule(wlc_taf_info_t* taf_info,  int tid,  uint16 flowid, bool force);

extern void wlc_taf_v2r_complete(wlc_taf_info_t* taf_info, sqs_client_e sqs_client);

extern bool wlc_taf_reset_scheduling(wlc_taf_info_t* taf_info, int tid, bool hardreset);

extern uint32 wlc_taf_uladmit_count(wlc_taf_info_t* taf_info, bool ps_exclude);

extern int wlc_taf_traffic_stats(wlc_taf_info_t* taf_info, uint16 flow_id, int tid,
	taf_traffic_stats_t * stat);

extern int wlc_taf_delayed_trig(wlc_taf_info_t * taf_info, uint32 us);

extern int wlc_taf_schedule_stats_upd(wlc_taf_info_t * taf_info,
	taf_sched_trig_type_t taf_sched_trig_type);
#if defined(WLTAB)
extern void wlc_taf_aux_trigger(wlc_taf_info_t *taf_info);
extern struct scb *
wlc_taf_get_scb_by_tab(wlc_taf_info_t *taf_info, d11tab_txd_t * tab_txd);
#endif

#ifdef PKTQ_LOG
extern int wlc_taf_dpstats_dump(wlc_info_t* wlc, struct scb* scb, wl_iov_pktq_log_t* iov_pktq,
	uint8 index, bool clear, uint64 systime, uint32 prec_mask, uint32 flags,
	const char** label, struct bcmstrbuf* b);
extern void wlc_taf_dpstats_free(wlc_info_t* wlc, struct scb* scb);
#endif /* PKTQ_LOG */

extern void wlc_taf_set_dlofdma_maxn(wlc_info_t *wlc, uint8 (*maxn)[D11_MAX_BW_ARRAY_SZ]);
extern void wlc_taf_set_dlofdma_aggx(wlc_info_t *wlc, bool aggx);
extern void wlc_taf_set_dlofdma_su_thresh(wlc_info_t *wlc, uint16 ofdma_aggx_thresh);
extern void BCMFASTPATH wlc_taf_pktfree_check(wlc_info_t* wlc, void *pkt);

extern uint32 wlc_taf_get_trace_buflen(wlc_info_t *wlc);
extern char* wlc_taf_get_trace_buf(wlc_info_t *wlc);
extern int wlc_taf_memtrace_dump(wlc_taf_info_t* taf_info);
#ifndef DONGLEBUILD
struct bcm_dump_context;
extern int wlc_taf_memtrace_collect(wlc_info_t *wlc, struct bcm_dump_context *dump);
#endif /* !DONGLEBUILD */
#ifdef WDS_FREXP
void* wlc_taf_rsbcubby_init(wlc_info_t *wlc, struct scb *scb, void *rsb);
void wlc_taf_rsbcubby_exit(wlc_info_t *wlc, void *rsb);
void wlc_taf_rsb_link_state(wlc_taf_info_t* taf_info, struct scb* scb, void* rsbh, int tid,
	taf_source_index_public_t source, taf_link_state_t state);
#endif /* WDS_FREXP */

#if defined(WL_MLO)
extern void wlc_taf_mlo_role_reconfig(wlc_taf_info_t *taf_info, uint8 new_linkid);
#endif /* WL_MLO */
#if defined(WLTAF_DELEGATE)
extern int wlc_taf_aap_update_scb_map_flowid(wlc_taf_info_t *taf_info,
	scb_t *scb, uint16 map_flowid, uint16 map_maxflows);
#endif /* WLTAF_DELEGATE */

#else /* !WLTAF */
#error "wlc_taf.h should not be included when WLTAF is not defined"
#endif /* WLTAF */
#endif /* __wlc_taf_h__ */
