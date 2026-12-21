
/*
 * EVENT_LOG system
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
 * $Id$
 */

#include <typedefs.h>
#include <bcmdefs.h>
#include <osl.h>
#include <bcmlimits.h>
#include <bcmutils.h>
#include <event_log.h>
#ifdef EWP_HW
#include <rte_ewp.h>
#endif /* EWP_HW */
#ifdef DONGLEBUILD
#ifdef LOGTRACE
#include <dngl_logtrace.h>
#endif
#include <hnd_debug.h>
#endif /* DONGLEBUILD */

#include <wl_dbg.h>
#ifdef EVENT_LOG_NIC
#include <wl_linux.h>
#include <linux_dbg.h>
#include <eldbg_ring.h>
#endif /* EVENT_LOG_NIC */
#include <bcmstdlib_s.h>

#ifdef EVENT_LOG_COMPILE

/* Use PTM based timestamping of event log records if PTM is available. */
#if defined(GTIMER_PTM) && !defined(GTIMER_PTM_DISABLED)
#define EVENTLOG_PTM_TIMESTAMP
#endif

/* Event log set configuration */
static event_log_set_init_config_entry_t BCMATTACHDATA(event_log_set_base_config_table)[] = {
#if !defined(ATE_BUILD)
	/* String log SET buffer & dest config */
	/* level 0: store logs to /proc/el_string_x */
	{EVENT_LOG_SET_STR_LOG_LVL_0, SET_DESTINATION_HOST, SET_SUB_DESTINATION_DEFAULT,
	EVENT_LOG_SET_STR_LOG_LVL_0_NUM_BLOCKS, EVENT_LOG_SET_STR_LOG_LVL_0_BLOCK_SIZE},

#ifdef EVENT_LOG_USE_STR_LEVEL1
	/* level 1: store logs to /proc/el_string_x */
	{EVENT_LOG_SET_STR_LOG_LVL_1, SET_DESTINATION_HOST, SET_SUB_DESTINATION_DEFAULT,
	EVENT_LOG_SET_STR_LOG_LVL_1_NUM_BLOCKS, EVENT_LOG_SET_STR_LOG_LVL_1_BLOCK_SIZE},
#endif /* EVENT_LOG_USE_STR_LEVEL1 */

	/* level 2: store logs to /proc/el_string_chatty_x */
	{EVENT_LOG_SET_STR_LOG_LVL_2, SET_DESTINATION_HOST, SET_SUB_DESTINATION_DEFAULT,
	EVENT_LOG_SET_STR_LOG_LVL_2_NUM_BLOCKS, EVENT_LOG_SET_STR_LOG_LVL_2_BLOCK_SIZE},

#ifdef EVENT_LOG_USE_STR_LEVEL3
	/* level 3: it does not send up to host */
	{EVENT_LOG_SET_STR_LOG_LVL_3, SET_DESTINATION_HOST, SET_SUB_DESTINATION_DEFAULT,
	EVENT_LOG_SET_STR_LOG_LVL_3_NUM_BLOCKS, EVENT_LOG_SET_STR_LOG_LVL_3_BLOCK_SIZE},
#endif /* EVENT_LOG_USE_STR_LEVEL3 */

#if defined(WL_ECOUNTERS) || (defined(ECOUNTERS_COMPACT) && \
	!defined(ECOUNTERS_COMPACT_DISABLED))
	/* Ecounter SET buffer & dest config */
	{EVENT_LOG_SET_ECOUNTERS, SET_DESTINATION_HOST, SET_SUB_DESTINATION_0,
	EVENT_LOG_SET_ECOUNTERS_NUM_BLOCKS, EVENT_LOG_SET_ECOUNTERS_BLOCK_SIZE},
#endif /* WL_ECOUNTERS || (ECOUNTERS_COMPACT && ECOUNTERS_COMPACT_DISABLED) */
#endif /* !ATE_BUILD */

	/* PHY Periodic log SET buffer & dest config */
	{EVENT_LOG_SET_PHY_PERIODIC, SET_DESTINATION_HOST, SET_SUB_DESTINATION_0,
	EVENT_LOG_SET_PHY_PERIODIC_NUM_BLOCKS, EVENT_LOG_SET_PHY_PERIODIC_BLOCK_SIZE},

	/* PHY Calibration log SET buffer & dest config */
	{EVENT_LOG_SET_PHY_CAL, SET_DESTINATION_HOST, SET_SUB_DESTINATION_0,
	EVENT_LOG_SET_PHY_CAL_NUM_BLOCKS, EVENT_LOG_SET_PHY_CAL_BLOCK_SIZE},
#if !defined(ATE_BUILD)
#if defined(GENERAL_DBG_EVENT_LOG)
	/* DBG purpose SET can be configured later */
#endif /* GENERAL_DBG_EVENT_LOG */
#endif /* !ATE_BUILD */
};

/* Advanced configuration for sets */
/* Rate check for some event log sets */
#ifdef EVENT_LOG_RATE_HC
static  uint8 BCMATTACHDATA(event_log_set_hc_config_table)[] = {
	EVENT_LOG_SET_BUS, EVENT_LOG_SET_ERROR, EVENT_LOG_SET_WL,
};
#endif /* EVENT_LOG_RATE_HC */

/* Event log tag attributes and mapping to sets */
static wl_el_tag_params_t BCMATTACHDATA(evt_defaults)[] = {
	/*
	 * add string log attributes and mapping to sets below
	 */

	/* string log level 0: TAG & SET mapping */
	/* wl_dbg.h */
	{EVENT_LOG_TAG_WL_ERROR, EVENT_LOG_SET_STR_LOG_LVL_0, EVENT_LOG_TAG_FLAG_LOG},
	{EVENT_LOG_TAG_IE_ERROR, EVENT_LOG_SET_STR_LOG_LVL_0, EVENT_LOG_TAG_FLAG_LOG},
	{EVENT_LOG_TAG_IE_ERROR, EVENT_LOG_SET_STR_LOG_LVL_0, EVENT_LOG_TAG_FLAG_LOG},
	{EVENT_LOG_TAG_ASSOC_ERROR, EVENT_LOG_SET_STR_LOG_LVL_0, EVENT_LOG_TAG_FLAG_LOG},
	{EVENT_LOG_TAG_SCAN_ERR, EVENT_LOG_SET_STR_LOG_LVL_0, EVENT_LOG_TAG_FLAG_LOG},
	{EVENT_LOG_TAG_KM_ERROR, EVENT_LOG_SET_STR_LOG_LVL_0, EVENT_LOG_TAG_FLAG_LOG},
	{EVENT_LOG_TAG_MBO_ERR, EVENT_LOG_SET_STR_LOG_LVL_0, EVENT_LOG_TAG_FLAG_LOG},
	{EVENT_LOG_TAG_RANDMAC_ERR, EVENT_LOG_SET_STR_LOG_LVL_0, EVENT_LOG_TAG_FLAG_LOG},
	/* phy_dbg.h */
	{EVENT_LOG_TAG_PHY_ERROR, EVENT_LOG_SET_STR_LOG_LVL_0, EVENT_LOG_TAG_FLAG_LOG},
	/* pciedev_dbg.h */
	{EVENT_LOG_TAG_PCI_ERROR, EVENT_LOG_SET_STR_LOG_LVL_0,
	(EVENT_LOG_TAG_FLAG_LOG | EVENT_LOG_TAG_FLAG_PRINT)},
	/* wlc_ecounters.h */
	{EVENT_LOG_TAG_ECOUNTERS_ERROR, EVENT_LOG_SET_STR_LOG_LVL_0, EVENT_LOG_TAG_FLAG_LOG},

#ifdef EVENT_LOG_USE_STR_LEVEL1
	/* string log level 1: TAG & SET mapping */
#endif /* EVENT_LOG_USE_STR_LEVEL1 */

	/* string log level 2 for chatty logs: TAG & SET mapping */
	/* wlc_taf.h */
	{EVENT_LOG_TAG_TAF_LOG, EVENT_LOG_SET_STR_LOG_LVL_2, EVENT_LOG_TAG_FLAG_LOG},

#ifdef EVENT_LOG_USE_STR_LEVEL3
	/* string log level 3: TAG & SET mapping */
#endif /* EVENT_LOG_USE_STR_LEVEL3 */

	/*
	 * add binary data attributes and mapping to sets below
	 */

	/* PHY Periodic log TAG & SET mapping */
	{EVENT_LOG_TAG_PHY_PERIODIC_SEC, EVENT_LOG_SET_PHY_PERIODIC, EVENT_LOG_TAG_FLAG_LOG},
	/* PHY Calibration log TAG & SET mapping */
	{EVENT_LOG_TAG_PHY_CAL_INFO, EVENT_LOG_SET_PHY_CAL, EVENT_LOG_TAG_FLAG_LOG},

#if defined(WL_ECOUNTERS) || (defined(ECOUNTERS_COMPACT) && \
	!defined(ECOUNTERS_COMPACT_DISABLED))
	/* Ecounter log TAG & SET mapping */
#ifdef DEF_ENABLE_ECOUNTERS
	{EVENT_LOG_TAG_STATS, EVENT_LOG_SET_ECOUNTERS, EVENT_LOG_TAG_FLAG_LOG},
	{EVENT_LOG_TAG_ECOUNTERS_TIME_DATA, EVENT_LOG_SET_ECOUNTERS, EVENT_LOG_TAG_FLAG_LOG},
#endif /* DEF_ENABLE_ECOUNTERS */
#endif /* WL_ECOUNTERS || (ECOUNTERS_COMPACT && ECOUNTERS_COMPACT_DISABLED) */
};

#ifdef EVENT_LOG_NIC
extern int instance_base;

event_log_top_t *g_event_log_top[EL_DEF_UNIT + 1] = {NULL};
osl_t *g_osh[EL_DEF_UNIT + 1] = {NULL};
uint8 *g_event_log_tag_sets[EL_DEF_UNIT + 1] = {NULL};

/* if unit >=  OSL_DEV_TO_IFID_INVALID, it is the case by wl_found + instance_base.
 * in this case, the unit is handled after removing the offset by instance_base
 * and make not to exceed alloacted pointer
 * then def unit pointer will be same as new alloced TOP by this unit.
 * Do not consider wl_found > OSL_DEV_TO_IFID_INVALID
 */
#define VALID_UNIT(x)	\
	((x < OSL_DEV_TO_IFID_INVALID) ? x : \
		(((x - instance_base) < OSL_DEV_TO_IFID_INVALID) ? (x - instance_base) : \
		EL_DEF_UNIT))
#define GET_ELTOP(x)		(g_event_log_top[VALID_UNIT(x)])
#define GET_ELTOP_DEF		(g_event_log_top[EL_DEF_UNIT])
#define EL_TOP_DEF_CNT		(g_event_log_top[EL_DEF_UNIT]->alloc_cnt)

#define GET_OSH(x)		(g_osh[VALID_UNIT(x)])
#define GET_OSH_DEF		(g_osh[EL_DEF_UNIT])

#define GET_ELTOP_TAG_SET(x)	(g_event_log_tag_sets[VALID_UNIT(x)])
#else
event_log_top_t *g_event_log_top = NULL;
osl_t *g_osh = NULL;
uint8 *g_event_log_tag_sets = NULL;

#define GET_ELTOP(x)		(g_event_log_top)
#define GET_ELTOP_DEF		(g_event_log_top)

#define GET_OSH(x)		(g_osh)
#define GET_OSH_DEF		(g_osh)

#define GET_ELTOP_TAG_SET(x)	(g_event_log_tag_sets)
#endif /* EVENT_LOG_NIC */

static uint8 *g_event_log_tag_sets_ext = NULL;
#define EVENT_LOG_PRINT_PREFIX		"EL"

#if !defined(ASSERT_FP)
#define ASSERT_FP(exp)  ASSERT(exp)
#endif

#define EVENT_LOG_TAG_SETS_SIZE		(sizeof(uint8) * (EVENT_LOG_TAG_MAX + 1))
#define EVENT_LOG_TAG_SETS_EXT_SIZE	EVENT_LOG_TAG_SETS_SIZE

#ifdef LOGTRACE
/* Host access state change notification */
#define EVENT_LOG_MAX_STATE_CHANGE_CBS	1u

/**
 * @brief Event log host state change notification callback info.
 */
static struct event_log_state_change_notify_cb_info {
	event_log_state_change_cb_t fn;		/**< Callback function pointer */
	void *ctx;				/**< Pointer of context to be passed back */
} logtrace_state_change_cbs[EVENT_LOG_MAX_STATE_CHANGE_CBS];
#endif /* LOGTRACE */

/* Timestamp should be synced every 1-sec or more */
#define EL_SYNC_TIME 1000
/* Lengths of some mandatory fields in words in event log record */
#define EVENT_LOG_RECORD_HDR_LEN		(1u)
#define EVENT_LOG_RECORD_TIMESTAMP_LEN		(1u)

/*
 * The overhead of every event log message:
 * 1 word for header, 1 word for time (ARM CC)
 */
#define EVENT_LOG_MESSAGE_OVERHEAD		EVENT_LOG_RECORD_HDR_LEN + \
	EVENT_LOG_RECORD_TIMESTAMP_LEN

/* Event log internal types */
#if !defined(EVENTLOG_PTM_TIMESTAMP)
typedef ets_msg_v1_t ets_msg_data_t;
#define EVENT_LOG_ENHANCED_TIMESTAMP_VERSION	ENHANCED_TS_MSG_VERSION_1
/*
 * Length of TS message in 32-bit words is 1 for header + 1 for time +
 * sizeof(ets_msg_vX_t)/sizeof(uint32), where X is the version number.
 */
#define EVENT_LOG_ENHANCED_TIMESTAMP_LEN	EVENT_LOG_MESSAGE_OVERHEAD + \
	(sizeof(ets_msg_data_t)/sizeof(uint32))
#else
typedef ets_msg_v2_t ets_msg_data_t;
#define EVENT_LOG_ENHANCED_TIMESTAMP_VERSION	ENHANCED_TS_MSG_VERSION_2
/*
 * Length of TS message in 32-bit words is 1 for header + 1 for time +
 * sizeof(ets_msg_vX_t)/sizeof(uint32), where X is the version number.
 */
#define EVENT_LOG_ENHANCED_TIMESTAMP_LEN	EVENT_LOG_MESSAGE_OVERHEAD + \
	((sizeof(ets_msg_t) + sizeof(ets_msg_data_t))/sizeof(uint32))
#endif /* !defined(EVENTLOG_PTM_TIMESTAMP) */

#define EVENT_LOG_EXTENDED_HDR_LEN		(1u)
/* minimum timestamp plus overhead for one log message */
#define EVENT_LOG_MIN_BLOCK_SIZE	((EVENT_LOG_ENHANCED_TIMESTAMP_LEN + \
					EVENT_LOG_MESSAGE_OVERHEAD) * sizeof(uint32))

/* Periodic marker always enabled with PTM based timestamping */
#if !defined(EVENTLOG_PTM_TIMESTAMP)
#ifdef EVENT_LOG_TS
static bool enable_ts = TRUE;
#else
static bool enable_ts = FALSE;
#endif /* EVENT_LOG_TS */
#endif /* !defined(EVENTLOG_PTM_TIMESTAMP) */

#ifndef EVENT_LOG_NIC

extern uint32 logstrs_size;

static bool event_log_send_partial_block_enabled(int set_num);
static uint8* event_log_send_partial(event_log_set_t *ts, int set_num, int first_half);
static int event_log_flush_on_tag(const int tag);
static bool event_log_is_set_configured(int set_num);
#ifdef EVENTLOG_D3_PRESERVE
static int event_log_preserve_set_expand(osl_t *osh, int set_num, int blocks);
uint32 event_log_get_used_space(int set, bool percentage);
#endif /* EVENTLOG_D3_PRESERVE */
#if defined(EVENTLOG_D3_PRESERVE) && !defined(EVENTLOG_D3_PRESERVE_DISABLED)
bool d3_preserve_enab = TRUE;
#else
bool d3_preserve_enab = FALSE;
#endif

#if defined(EVENTLOG_PRSV_PERIODIC) && !defined(EVENTLOG_PRSV_PERIODIC_DISABLED)
bool prsv_periodic_enab = TRUE;
#else
bool prsv_periodic_enab = FALSE;
#endif /* EVENTLOG_PRSV_PERIODIC && !EVENTLOG_PRSV_PERIODIC_DISABLED */

#ifdef EVENT_LOG_RATE_HC
#define EVENT_LOG_RATE_HC_TIMEOUT	1000U	/* 1sec timeout */
static void event_log_health_check(int set);
#endif /* EVENT_LOG_RATE_HC */

static int event_log_update_log_delivery_state(void);
static bool event_log_is_logtrace_suspended(void);

#if defined(EVENTLOG_PTM_TIMESTAMP)
static uint32 event_log_record_ptm_time_calc(void);
static bool event_log_check_ptm_ets_insert(uint64 *ptm_time, event_log_set_t* const ts);
#endif
#endif /* EVENT_LOG_NIC */

#define EL_PTR_SIZE			(4u)
#define EL_MAX_LEN_PRE_PROCESS		(ROUNDUP(sizeof(ets_msg_data_t), EL_PTR_SIZE) + 8u)
#define EL_MAX_LEN_POST_PROCESS		(12u)
#define EL_NIC_STR_HEADER_LEN		(12u)		/* header (11) + LF(1) */
#define EL_NIC_STR_LEN_MULTIPLIER	(3u)
#define EL_NIC_MAX_PAYLOAD_SIZE		(EVENT_LOG_MAX_RECORD_PAYLOAD_SIZE * EL_PTR_SIZE)

#ifdef EVENT_LOG_NIC
#define EVENT_LOG_STRBUF_LEN		((EL_NIC_STR_LEN_MULTIPLIER * EL_NIC_MAX_PAYLOAD_SIZE) \
						+ EL_NIC_STR_HEADER_LEN)
#elif EVENT_LOG_FD_STR_VSNPRINTF
#define EVENT_LOG_STRBUF_LEN		(400u)
#endif

#ifdef EVENT_LOG_NIC
extern uint8 control_logtrace;

int
event_log_attach(void *hdl)
{
	int ret = BCME_OK;
	eldbg_cmn_t *dbg = (eldbg_cmn_t *)hdl;

	if (dbg == NULL) {
		ASSERT(dbg);
		return BCME_ERROR;
	}

	if ((ret = event_log_init(dbg->osh, dbg->unit)) != BCME_OK) {
		goto exit;
	}

	event_log_config(dbg->osh, dbg->unit);

	GET_ELTOP(dbg->unit)->dbg = dbg;

	return ret;

exit:
	event_log_deinit(dbg->osh, dbg->unit);

	return ret;
}

void event_log_detach(void *hdl)
{
	eldbg_cmn_t *dbg = (eldbg_cmn_t *)hdl;

	if (dbg == NULL) {
		ASSERT(dbg);
		return;
	}

	event_log_deinit(dbg->osh, dbg->unit);

	return;
}

#ifdef EVENTLOG_PTM_TIMESTAMP
#error "NIC Mode does not support EVENTLOG_PTM_TIMESTAMP yet"
#else
/*
 * Before an event log message is written, we must figure out whether
 * there is space in the current buffer, switch buffers if necessary, and
 * optionally, put a timestamp message in the buffers if it's needed.
 * return added length sizeof(uint8)
 *
 * REQUIRED: ts and ts->cur_block are non NULL.
 */
static int32
event_log_pre_process(uint32 *   cur_ptr,
	event_log_hdr_t* const th_ptr, event_log_extended_hdr_t* const the_ptr,
	const uint num_args, uint unit)
{
	int32 count = 0;
	event_log_top_t *el_top = GET_ELTOP(unit);

	BCM_REFERENCE(th_ptr);

	/* This condition must be checked before calling this function */
	ASSERT_FP((cur_ptr != NULL) && (the_ptr != NULL));

	/* Add timestamp, if necessary */
	if (enable_ts) {
		/*
		 * Event log size is one less than the timestamp message length,
		 * because the count field does not include the header.
		 */
		event_log_hdr_t tsh = {{EVENT_LOG_TAG_ENHANCED_TS,
			EVENT_LOG_ENHANCED_TIMESTAMP_LEN - 1, 0}};
		ets_msg_data_t *ets_msg_data_ptr = (ets_msg_data_t *)cur_ptr;

		ets_msg_data_ptr->version = EVENT_LOG_ENHANCED_TIMESTAMP_VERSION;
		ets_msg_data_ptr->timestamp = el_top->timestamp;
		ets_msg_data_ptr->cyclecount = el_top->cyclecount;
		ets_msg_data_ptr->cpu_freq = HZ;

		/*
		 * We wrote sizeof(ets_msg_v1_t)/sizeof(ts->cur_ptr)
		 * elements above, so move the pointer up this far.
		 */
		count += CEIL(sizeof(*ets_msg_data_ptr), EL_PTR_SIZE);
		cur_ptr += count;

		/*
		 * NOTE: GET_CUR_TIME MUST go immediately
		 * before event_log_hdr_t
		 */
		*cur_ptr++ = GET_CUR_TIME;
		count++;

		/* DO NOT add anything here */
		*cur_ptr++ = tsh.t;
		count++;
	}

	return (count);
}

#endif /* defined(EVENTLOG_PTM_TIMESTAMP) */

/*
 * After the event log payload is written, this function adds the
 * "headers" (which are actually trailers).
 *
 * REQUIRED: ts and ts->cur_block are non NULL.
 */
static int32
event_log_post_process(uint32 *cur_ptr,
	event_log_hdr_t* const th_ptr, event_log_extended_hdr_t* const the_ptr)
{
	int32 count = 0;

	/* This condition must be checked before calling this function */
	ASSERT((cur_ptr != NULL) && (th_ptr != NULL));

	*cur_ptr++ = GET_CUR_TIME;

	count++;

	/*
	 * If any fields in the extended header are populated
	 * stick in the new header.
	 */
	if (the_ptr->t) {
		/* Mark presence of extended header */
		th_ptr->fmt_num |= EVENT_LOG_EXT_HDR_IND;
		/* Copy extended header first */
		*cur_ptr++ = the_ptr->t;
		count++;
	}
	/* Copy header */
	*cur_ptr++ = th_ptr->t;
	count++;

	return count;
}

/*
 * Write event log message from a buffer. Number of elements to be
 * written is given in "size".
 */
static uint16
event_log_write_buffer(event_log_top_t *top, const uint8* const buf,
	const int tag, const int fmt, const int size, uint8 flag, uint unit)
{
	uint num_args = CEIL(size, EL_PTR_SIZE);
	int32 datalen, maxlen, add_cnt, dstlen;
	struct tracelog_header *tracelog_hdr;
	event_log_block_header_t *el_block_hdr;
	/*
	 * Note we are not increasing max event log record size
	 * for now. So the extended_count field = 0.
	 */
	event_log_hdr_t th = {{tag, (num_args + 1), fmt}};
	event_log_extended_hdr_t the = {{
		.extended_tag = ((tag >> 8) & 0x0F)
	}};
	uint32 *cur_ptr = (uint32 *)top->strbuf;
	uint32 setnum = (flag & EVENT_LOG_TAG_FLAG_SET_MASK);
	uint16 totallen = 0;

	/* verify required buf size = size + len of all meta data */
	maxlen = (ROUNDUP(sizeof(*tracelog_hdr), EL_PTR_SIZE) +
			ROUNDUP(sizeof(*el_block_hdr), EL_PTR_SIZE) +
			EL_MAX_LEN_PRE_PROCESS + ROUNDUP(size, EL_PTR_SIZE) +
			EL_MAX_LEN_POST_PROCESS + (EL_PTR_SIZE * EL_PTR_SIZE));
	if (top->strbuf_size < maxlen) {
		return totallen;
	}

	/* clear dest buffer */
	bzero(top->strbuf, top->strbuf_size);

	/* add tracelog_header which is added in dhd same as FD
	 * buf_size of hdr will be added after adding pre & post process.
	 * do not add length of tracelog_header to  total datalen
	 */
	tracelog_hdr = (struct tracelog_header *)cur_ptr;
	tracelog_hdr->magic_num = TRACE_LOG_MAGIC_NUMBER;
	tracelog_hdr->seq_num = top->seqnum++;
	cur_ptr += CEIL(sizeof(*tracelog_hdr), EL_PTR_SIZE);

	/* add dngl_logtrace header in dongle */
	el_block_hdr = (event_log_block_header_t *)cur_ptr;
	el_block_hdr->count = top->seqnum;
	el_block_hdr->extra_hdr_info = (uint32)setnum;
	datalen = ROUNDUP(sizeof(*el_block_hdr), EL_PTR_SIZE);
	cur_ptr += CEIL(sizeof(*el_block_hdr), EL_PTR_SIZE);

	/* add pre process header in dongle */
	add_cnt = event_log_pre_process(cur_ptr, &th, &the, num_args, unit);
	datalen += (add_cnt * EL_PTR_SIZE);
	cur_ptr += add_cnt;

	/* copy data to the buffer. verify dest buf length via memcpy_s */
	dstlen = (top->strbuf_size - (datalen + ROUNDUP(sizeof(*tracelog_hdr), EL_PTR_SIZE)));
	if (BCME_OK != memcpy_s(cur_ptr, dstlen, buf, size)) {
		return totallen;
	}
	cur_ptr += num_args;
	datalen += (num_args * EL_PTR_SIZE);

	/* add post process header */
	add_cnt = event_log_post_process(cur_ptr, &th, &the);
	datalen += (add_cnt * EL_PTR_SIZE);

	/* add dummy 16 bytes at the end of buffer */
	datalen += (EL_PTR_SIZE * EL_PTR_SIZE);

	/* set total buf size to be added to the ring excluding tracelog_header size */
	tracelog_hdr->buf_size = datalen;
	el_block_hdr->pktlen = datalen;

	/* return total length including tracelog_hdr */
	totallen = (sizeof(*tracelog_hdr) + datalen);

	return totallen;
}

void
event_log_buf_nic(uint unit, int tag, const uint8 *buf, int size)
{
	uint8 flag = 0;
	int i, fmt = 0xFFFF;
	event_log_top_t *el_top = GET_ELTOP(unit);

	/* do not allow this function before dbg module initialization */
	if ((el_top == NULL) || (GET_ELTOP_TAG_SET(unit) == NULL)) {
		return;
	}

	el_top = GET_ELTOP(unit);
	flag = *(GET_ELTOP_TAG_SET(unit) + tag);

	if (((size * EL_NIC_STR_LEN_MULTIPLIER) + EL_NIC_STR_HEADER_LEN) > el_top->strbuf_size) {
		return;
	}

	if (!(flag & ~EVENT_LOG_TAG_FLAG_SET_MASK)) {
		/* nothing to do if flag is none */
		return;
	}

	/* below fmt may need for parser */
	/* Stick in new format number if extended header is desired due to
	 * tag > 255
	 */
	if (tag > EVENT_LOG_TAG_MAX_LEGACY_FORMAT) {
		/* Indicate binary data indication by using format number 0x3FFE
		 * (top 14 bits of format number field) to avoid collision with
		 * the legacy value of 0xFFFF after shifting.
		 * Note that format number is a 16-bit word aligned pointer
		 * This means 2 least significant bits = 0
		 * Indicate presence of binary data using bit 1
		 * Extended header indication put later in
		 * the _EVENT_LOG_END macro
		 */
		fmt = (EVENT_LOG_EXT_HDR_BIN_FMT_NUM) |
			EVENT_LOG_EXT_HDR_BIN_DATA_IND;
	}

	if (CTL_LT_BIN_IS_ON(control_logtrace) || (flag & EVENT_LOG_TAG_FLAG_PRINT)) {
		struct bcmstrbuf *b = NULL;
		struct bcmstrbuf bstrbuf;
		int msg_len = 0;
		uint32 timestamp;

		/* clear & init buffer */
		bzero(el_top->strbuf, el_top->strbuf_size);
		bcm_binit(&bstrbuf, el_top->strbuf, el_top->strbuf_size);
		b = &bstrbuf;

		/* add timestamp and tag info to NIC string logs */
		timestamp = GET_CUR_TIME;
		/* same format as event_log_buffer of EVENT_LOG_TAG_FLAG_PRINT of FW */
		msg_len = bcm_bprintf(b, "%06d.%03d "EVENT_LOG_PRINT_PREFIX": %d 0x%x",
			timestamp/1000, timestamp%1000, tag, fmt);
		for (i = 0; i < size; i++) {
			msg_len += bcm_bprintf(b,  " %08x", *(buf + i));
		}
		msg_len += bcm_bprintf(b, "\n");
		WL_PRINT(("%s", el_top->strbuf));
	}

	if (flag & EVENT_LOG_TAG_FLAG_LOG) {
		eldbg_ring_entry_t ring_hdr;

		/* make  ring header */
		bzero(&ring_hdr, sizeof(ring_hdr));
		/* flgas will be added when timestamp is required
		 * ring_hdr.flags |= DBG_RING_ENTRY_FLAGS_HAS_TIMESTAMP;
		 */
		ring_hdr.flags = DBG_RING_ENTRY_FLAGS_HAS_BINARY;
		ring_hdr.type = DBG_RING_ENTRY_DATA_TYPE;

		/* write buf to strbuf as FD format and set total length of data */
		ring_hdr.len = event_log_write_buffer(el_top, buf, tag, fmt, size, flag, unit);

		/* push log to ring */
		if (ring_hdr.len != 0) {
			/* push binary data logs to buffer log ring */
			dbg_push_to_ring(el_top->dbg, EVENT_LOG_BIN_RING_ID,
				&ring_hdr, el_top->strbuf);
		}
	}
}
#endif /* EVENT_LOG_NIC */

/* Define the macros used to generate event log entries */
#if defined(LOGTRACE)
static event_log_logtrace_trigger_fn_t logtrace_trigger_fn = NULL;
static void *logtrace_trigger_ctx = NULL;
#define LOGTRACE_TRIGGER() do { \
		if (logtrace_trigger_fn != NULL) { \
			logtrace_trigger_fn(logtrace_trigger_ctx); \
		} \
	} while (FALSE)
#else
#define LOGTRACE_TRIGGER() do {} while (FALSE)
#endif /* LOGTRACE */

#ifndef EVENT_LOG_NIC
#define EVENT_LOG_UINT8_END_PTR(cb)	\
	((uint8 *)cb->end_ptr + ((sizeof(*cb->end_ptr) == EL_PTR_SIZE) ? 0 : (EL_PTR_SIZE - 1)))

static void
BCMPOSTTRAPFN(event_log_advance_to_nextblock)(event_log_set_t* const ts)
{
	event_log_block_t* cb = ts->cur_block;

	/* Advance to the next block */
	cb = cb->next_block;
	ts->cur_block = cb;
	ts->cur_ptr = &cb->event_logs;
	ts->cur_uint8_ptr = (_EL_UINT8_PTR)ts->cur_ptr;
	cb->count = ts->blockfill_count++;

	/* clear switched buffer */
	bzero((uint8 *)ts->cur_ptr, ts->size);

	if (ts->destination != SET_DESTINATION_NONE) {
		LOGTRACE_TRIGGER();
	}
}
#endif /* !EVENT_LOG_NIC */

#if defined(EVENT_LOG_NIC) || defined(EVENT_LOG_FD_STR_VSNPRINTF)
void
event_log_string(int tag, const char *fmt, ...)
{
	uint8 flag = 0;
#ifdef EVENT_LOG_NIC
	eldbg_ring_entry_t ring_hdr;
	int set_num, ring_id;
#else
	event_log_set_t *ts = NULL;
#endif /* EVENT_LOG_NIC */
	va_list args;
	int msg_len;
	uint32 timestamp;

	/* use default: string will be stored to one proc fs regardless of multiple devices */
	event_log_top_t *el_top = GET_ELTOP_DEF;
	uint8 *el_top_tag_sets = GET_ELTOP_TAG_SET_DEF;

#ifdef EVENT_LOG_NIC
	/* if it is called before dbg module initialization, there is no possible system
	 * so just do printf without any verification
	 */
	if ((el_top == NULL) || (el_top_tag_sets == NULL)) {
		gfp_t flags;
		uint8 *buf = NULL;

		flags = CAN_SLEEP() ? GFP_KERNEL: GFP_ATOMIC;
		if ((buf = kmalloc(EVENT_LOG_STRBUF_LEN, flags)) == NULL) {
			return;
		}
		va_start(args, fmt);
		msg_len = vsnprintf(buf, EVENT_LOG_STRBUF_LEN, fmt, args);
		va_end(args);
		printf("%s", buf);
		return;
	}
#endif /* EVENT_LOG_NIC */

	flag = *(el_top_tag_sets + tag);
	if (!(flag & ~EVENT_LOG_TAG_FLAG_SET_MASK)) {
		/* nothing to do if flag is none */
		return;
	}

#ifdef EVENT_LOG_NIC
	/* get ring_id */
	set_num = (flag & EVENT_LOG_TAG_FLAG_SET_MASK);
	ring_id = dbg_get_str_ring_id_from_set_num(set_num);
	if (ring_id == DEBUG_RING_ID_INVALID) {
		WL_ERROR(("event_log_str: invalid ring id set_num %d, ring_id %d\n",
			set_num, ring_id));
		return;
	}
#endif /* EVENT_LOG_NIC */

	/* clear & init buffer */
	bzero(el_top->strbuf, el_top->strbuf_size);

	/* add timestamp and tag info to NIC string logs */
	timestamp = GET_CUR_TIME;
	msg_len = snprintf(el_top->strbuf, el_top->strbuf_size, "%06d.%03d tag:%d ",
		timestamp/1000, timestamp%1000, tag);

	/* add string logs */
	va_start(args, fmt);
	msg_len += vsnprintf((el_top->strbuf + msg_len), (el_top->strbuf_size - msg_len),
		fmt, args);
	va_end(args);

	/* print the message if option is enabled */
	if ((flag & EVENT_LOG_TAG_FLAG_PRINT) ||
#ifdef EVENT_LOG_NIC
		(CTL_LT_STR_IS_ON(control_logtrace) && ((ring_id == EVENT_LOG_STR_RING_ID) ||
		(CTL_LT_STR_CHATTY_IS_ON(control_logtrace) &&
		(ring_id == EVENT_LOG_STR_CHATTY_RING_ID)))) ||
#endif
		FALSE) {
		/* do not add "EL" prefix because it is just stirng */
		WL_PRINT(("%s", el_top->strbuf));
	}

#ifdef EVENT_LOG_NIC
	if (flag & EVENT_LOG_TAG_FLAG_LOG) {
		/* add ring header */
		bzero(&ring_hdr, sizeof(ring_hdr));
		ring_hdr.len = msg_len;
		/* flgas will be added when timestamp is required
		 * msg_hdr.flags |= DBG_RING_ENTRY_FLAGS_HAS_TIMESTAMP;
		 */
		/* type may need new one to inidcate NIC */
		ring_hdr.type = DBG_RING_ENTRY_DATA_TYPE;

		/* push string logs to ring */
		dbg_push_to_ring(el_top->dbg, ring_id, &ring_hdr, el_top->strbuf);
	}
#else
	ts = *(el_top->sets + (flag & EVENT_LOG_TAG_FLAG_SET_MASK));
	if ((flag & EVENT_LOG_TAG_FLAG_LOG) && (ts != NULL) && (ts->cur_block != NULL)) {
		event_log_block_t* cb = ts->cur_block;
		uint32 avail_uint8_len = EVENT_LOG_UINT8_END_PTR(cb) - ts->cur_uint8_ptr;

		/* check avail space and switch block if necessary */
		if (msg_len > avail_uint8_len) {
			/* advance to the next block */
			event_log_advance_to_nextblock(ts);

			/* update cb & available len from switched block */
			cb = ts->cur_block;
			avail_uint8_len = EVENT_LOG_UINT8_END_PTR(cb) - ts->cur_uint8_ptr;
			if (msg_len > avail_uint8_len) {
				WL_ERROR(("event_log_str: msg_len is too long %d, avail len %d\n",
					msg_len, avail_uint8_len));
				return;
			}
		}

		/* copy formatted strings to SET buffer */
		if (BCME_OK != memcpy_s(ts->cur_uint8_ptr, avail_uint8_len,
			el_top->strbuf, msg_len)) {
			WL_ERROR(("event_log_str:memcpy_s msg_len is too long %d, avail len %d\n",
				msg_len, avail_uint8_len));
			return;
		}

		ts->cur_uint8_ptr += msg_len;
		/* cur_ptr EL_PTR_SIZE alignment */
		ts->cur_ptr = ALIGN_ADDR(ts->cur_uint8_ptr, EL_PTR_SIZE);
	}
#endif /* EVENT_LOG_NIC */

#ifdef EVENT_LOG_RATE_HC
	if ((flag & EVENT_LOG_TAG_FLAG_LOG) && (!hnd_debug_info_in_trap_context())) {
		event_log_health_check(flag & EVENT_LOG_TAG_FLAG_SET_MASK);
	}
#endif /* EVENT_LOG_RATE_HC */
}
#endif /* EVENT_LOG_NIC || EVENT_LOG_FD_STR_VSNPRINTF */

/**
 * @brief Initialize event log top and tag_sets context on a given buffer.
 *
 * Subroutine of @ref event_log_init that only performs context initialization.
 * User may call this function directly in order to use static memory for
 * event log context.
 *
 * @param[in] top              Pointer to event_log_top_t structure.
 * @param[in] tag_sets         Pointer to g_event_log_tag_sets buffer
 * @param[in] tag_sets_len     Length of g_event_log_tag_sets buffer
 * @param[in] tag_sets_ext     Pointer to g_event_log_tag_sets_ext buffer
 * @param[in] tag_sets_ext_len Length of g_event_log_tag_sets_ext buffer
 *
 * @return BCME_BUFTOOSHORT if tag_sets or tag_sets_ext is too short, otherwise BCME_OK
 */
int
BCMATTACHFN(event_log_init_context)(event_log_top_t *top, uint8 *tag_sets, uint16 tag_sets_len,
		uint8 *tag_sets_ext, uint16 tag_sets_ext_len, uint unit)
{
	uint i;
#ifndef EVENT_LOG_NIC
	event_log_set_t **setpp;
#endif /* EVENT_LOG_NIC */
	event_log_top_t *el_top = GET_ELTOP(unit);

	int ret = BCME_OK;

	if (tag_sets_len < EVENT_LOG_TAG_SETS_SIZE) {
		ret = BCME_BUFTOOSHORT;
		goto exit;
	}

#ifdef PRESERVE_LOG
	if (tag_sets_ext_len < EVENT_LOG_TAG_SETS_EXT_SIZE) {
		ret = BCME_BUFTOOSHORT;
		goto exit;
	}
#endif

	el_top = GET_ELTOP(unit) = top;
	GET_ELTOP_TAG_SET(unit) = tag_sets;

#ifdef EVENT_LOG_NIC
	/* assign first allocated top to the default */
	if (GET_ELTOP_DEF == NULL) {
		GET_ELTOP_DEF = el_top;
	}
	/* assign first allocated tag_sets to the default */
	if (GET_ELTOP_TAG_SET_DEF == NULL) {
		GET_ELTOP_TAG_SET_DEF = GET_ELTOP_TAG_SET(unit);
	}
#endif /* EVENT_LOG_NIC */

	g_event_log_tag_sets_ext = tag_sets_ext;

	el_top->magic = EVENT_LOG_TOP_MAGIC;
	el_top->version = EVENT_LOG_VERSION;

	/* Init the tag flags */
	for (i = 0; i <= EVENT_LOG_TAG_MAX; i++) {
		*(GET_ELTOP_TAG_SET(unit) + i) = EVENT_LOG_TAG_FLAG_NONE;
	}

#ifndef EVENT_LOG_NIC
	/* Init the sets */
	el_top->num_sets = NUM_EVENT_LOG_SETS;
	setpp = el_top->sets;
	for (i = 0; i < NUM_EVENT_LOG_SETS; i++) {
		*setpp++ = NULL;
	}
	el_top->logstrs_size = (uint32) &logstrs_size;

	/* Put a dummy in the logstrs so that it isn't empty */
	EVENT_LOG(EVENT_LOG_TAG_MAX, " ");

	el_top->log_count = 0;
	el_top->hc_timestamp = OSL_SYSUPTIME();
	el_top->rate_hc = 0;

	el_top->cpu_freq_changed = FALSE;
	el_top->hostmem_access_enabled = TRUE;
	el_top->event_trace_enabled = TRUE;
#endif /* EVENT_LOG_NIC */

#if defined(EVENTLOG_PTM_TIMESTAMP)
	el_top->t0_time = OSL_TIME_NS_T0();
	el_top->cur_log_write_ptm_time = 0;
#else
	/* Init the timestamp */
	el_top->timestamp = OSL_SYSUPTIME();
#ifdef EVENT_LOG_NIC
	el_top->cyclecount = jiffies;
#else
	el_top->cyclecount = get_arm_cyclecount();
#endif /* EVENT_LOG_NIC */
#endif /* EVENTLOG_PTM_TIMESTAMP */

exit:
	return ret;
}

int
BCMATTACHFN(event_log_init)(osl_t *osh, uint unit)
{
	event_log_top_t *top;
	uint8 *tag_sets = NULL;
	uint8 *tag_sets_ext = NULL;
	uint16 tag_sets_ext_len = 0;
	int ret;
#if defined(EVENT_LOG_NIC) || defined(EVENT_LOG_FD_STR_VSNPRINTF)
	char *strbuf = NULL;
#endif /* EVENT_LOG_NIC || EVENT_LOG_FD_STR_VSNPRINTF */

	GET_OSH(unit) = osh;
	/* assign first allocated osh to the default */
	if (GET_OSH_DEF == NULL) {
		GET_OSH_DEF = GET_OSH(unit);
	}

	if ((top = MALLOCZ(osh, sizeof(event_log_top_t))) == NULL) {
		ret = BCME_NOMEM;
		goto exit;
	}

#ifndef EVENT_LOG_NIC
	if ((top->sets = MALLOCZ(osh, sizeof(uint32) * NUM_EVENT_LOG_SETS)) == NULL) {
		ret = BCME_NOMEM;
		goto exit;
	}
#else
	top->sets = NULL;
#endif /* EVENT_LOG_NIC */

	if ((tag_sets = MALLOCZ(osh, EVENT_LOG_TAG_SETS_SIZE)) == NULL) {
		ret = BCME_NOMEM;
		goto exit;
	}

#if defined(EVENT_LOG_NIC) || defined(EVENT_LOG_FD_STR_VSNPRINTF)
	/* alloc & init buffer for string converting */
	if ((strbuf = MALLOCZ(osh, EVENT_LOG_STRBUF_LEN)) == NULL) {
		ret = BCME_NOMEM;
		goto exit;
	}

	top->strbuf = strbuf;
	top->strbuf_size = EVENT_LOG_STRBUF_LEN;
#ifdef EVENT_LOG_NIC
	top->seqnum = 0;
#endif /* EVENT_LOG_NIC */
#endif /* EVENT_LOG_NIC || EVENT_LOG_FD_STR_VSNPRINTF */

#if defined(PRESERVE_LOG) && !defined(EVENT_LOG_NIC)
	tag_sets_ext_len = EVENT_LOG_TAG_SETS_EXT_SIZE;
	if ((tag_sets_ext = MALLOCZ(osh, tag_sets_ext_len)) == NULL) {
		ret = BCME_NOMEM;
		goto exit;
	}
#endif /* PRESERVE_LOG && !EVENT_LOG_NIC */

	ret = event_log_init_context(top, tag_sets, EVENT_LOG_TAG_SETS_SIZE,
		tag_sets_ext, tag_sets_ext_len, unit);

#ifdef EVENT_LOG_NIC
	if (ret == BCME_OK) {
		EL_TOP_DEF_CNT++;
	}
#endif /* EVENT_LOG_NIC */

exit:
	if (ret != BCME_OK) {
#if defined(PRESERVE_LOG) && !defined(EVENT_LOG_NIC)
		MFREE(osh, tag_sets_ext, tag_sets_ext_len);
#endif /* PRESERVE_LOG && !EVENT_LOG_NIC */
		MFREE(osh, tag_sets, EVENT_LOG_TAG_SETS_SIZE);
#ifndef EVENT_LOG_NIC
		MFREE(osh, top->sets, sizeof(uint32) * NUM_EVENT_LOG_SETS);
#endif /* EVENT_LOG_NIC */
#if defined(EVENT_LOG_NIC) || defined(EVENT_LOG_FD_STR_VSNPRINTF)
		MFREE(osh, strbuf, EVENT_LOG_STRBUF_LEN);
#endif /* EVENT_LOG_NIC || EVENT_LOG_FD_STR_VSNPRINTF */

		MFREE(osh, top, sizeof(event_log_top_t));
	}

	return ret;
}

#ifdef EVENT_LOG_NIC
void
BCMATTACHFN(event_log_deinit)(osl_t *osh, uint unit)
{
	event_log_top_t *el_top = GET_ELTOP(unit);

	if ((osh == NULL) || (osh != GET_OSH(unit))) {
		return;
	}

#if defined(PRESERVE_LOG) && !defined(EVENT_LOG_NIC)
	if (g_event_log_tag_sets_ext) {
		MFREE(osh, g_event_log_tag_sets_ext, EVENT_LOG_TAG_SETS_EXT_SIZE);
	}
#endif /* PRESERVE_LOG && !EVENT_LOG_NIC */

	if (GET_ELTOP_TAG_SET(unit)) {
		if (GET_ELTOP_TAG_SET(unit) == GET_ELTOP_TAG_SET_DEF) {
			GET_ELTOP_TAG_SET_DEF = NULL;
		}
		MFREE(osh, GET_ELTOP_TAG_SET(unit), EVENT_LOG_TAG_SETS_SIZE);
		GET_ELTOP_TAG_SET(unit) = NULL;
	}

	if (GET_OSH(unit) == GET_OSH_DEF) {
		GET_OSH_DEF = NULL;
	}
	GET_OSH(unit) = NULL;

	if (el_top) {
#ifndef EVENT_LOG_NIC
		if (el_top->sets) {
			MFREE(osh, el_top->sets, sizeof(uint32) * NUM_EVENT_LOG_SETS);
		}
#endif /* EVENT_LOG_NIC */

#ifdef EVENT_LOG_NIC
		/* if deinit TOP is default TOP and there is still alive TOP,
		 * then move  to a proper lowest & valid TOP
		 */
		if ((el_top == GET_ELTOP_DEF) && (EL_TOP_DEF_CNT > 1)) {
			int i;
			for (i = 0; i < EL_DEF_UNIT; i++) {
				if ((g_event_log_top[i] != el_top) &&
					(g_event_log_top[i] != NULL)) {
					g_event_log_top[i]->alloc_cnt = EL_TOP_DEF_CNT;
					GET_ELTOP_DEF = g_event_log_top[i];
					GET_OSH_DEF = g_osh[i];
					GET_ELTOP_TAG_SET_DEF = g_event_log_tag_sets[i];
					break;
				}
			}
		}

		if (el_top->strbuf) {
			MFREE(osh, el_top->strbuf, el_top->strbuf_size);
		}
		EL_TOP_DEF_CNT--;
#endif /* EVENT_LOG_NIC */

		MFREE(osh, el_top, sizeof(event_log_top_t));

		/* it is last top, set NULL to default top */
		if (el_top == GET_ELTOP_DEF) {
			GET_ELTOP_DEF = NULL;
		}
		GET_ELTOP(unit) = NULL;
	}
}
#endif /* EVENT_LOG_NIC */

int
BCMPOSTTRAPFN(event_log_tag_start)(int tag, int set_num, int flags, uint unit)
{
	event_log_top_t *el_top = GET_ELTOP(unit);
	uint8 *el_top_tag_sets = GET_ELTOP_TAG_SET(unit);

	if ((el_top == NULL) ||
#ifndef EVENT_LOG_NIC
		(el_top->sets == NULL) ||
		(set_num >= (int) el_top->num_sets) ||
#endif /* EVENT_LOG_NIC */
		(tag > EVENT_LOG_TAG_MAX)) {
		return BCME_ERROR;
	}

	*(el_top_tag_sets + tag) = flags | set_num;

	return 0;
}

int
event_log_tag_stop(int tag, uint unit)
{
	event_log_top_t *el_top = GET_ELTOP(unit);
	uint8 *el_top_tag_sets = GET_ELTOP_TAG_SET(unit);

	if ((el_top == NULL) ||
	    (tag > EVENT_LOG_TAG_MAX)) {
		return -1;
	}

	*(el_top_tag_sets + tag) = EVENT_LOG_TAG_FLAG_NONE;

	return 0;
}

/*
 * This function should only be used by dongle services that need to log very early in the
 * boot sequence where the event_log API has not been initialised.
 */
bool event_log_is_ready(uint unit)
{
	return GET_ELTOP(unit) != NULL;
}

event_log_top_t *
BCMRAMFN(event_log_get_top)(uint unit)
{
	return GET_ELTOP(unit);
}

bool
event_log_is_tag_valid(int tag)
{
	return (tag != EVENT_LOG_TAG_NULL) &&
		(tag != EVENT_LOG_TAG_TS) &&
		(tag <= EVENT_LOG_TAG_MAX);
}

#ifndef EVENT_LOG_NIC
/**
 * @brief Initialize event log set context on a given buffer
 *
 * Subroutine of @ref event_log_set_init that only performs context initialization.
 * User may call this function directly in order to use static memory for
 * event_log_set
 *
 * @param[in] ts      Pointer to event_log_set_t to be initialized
 * @param[in] size    Block size
 * @param[in] set_num Log set number
 */
int
event_log_set_init_context(event_log_set_t *ts, int size, int set_num)
{
	event_log_set_t **setpp;
	int ret = BCME_OK;

	/* minimum timestamp plus overhead for one log message */
	ASSERT(size >= (int)EVENT_LOG_MIN_BLOCK_SIZE);

	if ((g_event_log_top == NULL) || (g_event_log_top->sets == NULL) ||
			(set_num >= (int) g_event_log_top->num_sets) ||
			size > (int)EVENT_LOG_MAX_SIZE) {
		ret = BCME_ERROR;
		goto exit;
	}

	ts->first_block = NULL;
	ts->last_block = NULL;
	ts->cur_block = NULL;
	ts->logtrace_block = NULL;
	ts->blockcount = 0;
	ts->size = MIN(size, EVENT_LOG_MAX_BLOCK_SIZE);
	ts->size = ALIGN_SIZE(ts->size, sizeof(uint32));
	ts->destination = SET_DESTINATION_HOST;
	ts->sub_destination = SET_SUB_DESTINATION_DEFAULT;
#if defined(EVENTLOG_PTM_TIMESTAMP)
	ts->ets_write_ptm_time = 0;
#else
	ts->timestamp = g_event_log_top->timestamp;
	ts->cyclecount = g_event_log_top->cyclecount;
#endif

	/* Store set context to g_event_log_top. Assuming caller has done the necessary check */
	setpp = g_event_log_top->sets + set_num;
	*setpp = ts;

exit:
	return ret;
}
#endif /* EVENT_LOG_NIC */

int
event_log_set_init(osl_t *osh, int set_num, int size)
{
#ifdef EVENT_LOG_NIC
	/* do not allow to configure "set"
	 * it will be supported if "set" configuration is supported for NIC
	 */
	BCM_REFERENCE(osh);
	BCM_REFERENCE(set_num);
	BCM_REFERENCE(size);
	return BCME_OK;
#else
	event_log_set_t *ts;
	event_log_set_t **setpp;
	int ret;

	/* minimum timestamp plus overhead for one log message */
	if (size < (int)EVENT_LOG_MIN_BLOCK_SIZE) {
		ret = BCME_BUFTOOSHORT;
		goto exit;
	}

	if ((g_event_log_top == NULL) || (g_event_log_top->sets == NULL) ||
			(set_num >= (int) g_event_log_top->num_sets) ||
			size > (int)EVENT_LOG_MAX_SIZE) {
		ret = BCME_ERROR;
		goto exit;
	}

	/* See if the set has already been initialized (will re-initialize if it exists) */
	setpp = g_event_log_top->sets + set_num;
	if ((ts = *setpp) != NULL) {
		event_log_set_shrink(osh, set_num, ts->size * ts->blockcount);
		ASSERT(ts->blockcount == 0);
	} else if ((ts = MALLOC(osh, sizeof(event_log_set_t))) == NULL) {
		ret = BCME_NOMEM;
		goto exit;
	}

	/* Ignore return since the check has already been performed so should not fail */
	(void) event_log_set_init_context(ts, size, set_num);
	/* Expand the empty set */
	ret = event_log_set_expand(osh, set_num, size);

exit:
	return ret;
#endif /* EVENT_LOG_NIC */
}

#ifdef BOOTMEM_ALLOCATOR
/* Use this function if the memory for this logset is from bootmem and the logset
 * contains a single block.
 */
int
BCMATTACHFN(event_log_set_init_bootmem)(osl_t *osh, int set_num, uint bootmem_id)
{
#ifdef EVENT_LOG_NIC
	/* do not allow to configure "set"
	 * it will be supported if "set" configuration is supported for NIC
	 */
	BCM_REFERENCE(osh);
	BCM_REFERENCE(set_num);
	BCM_REFERENCE(bootmem_id);
	return BCME_OK;
#else
	event_log_set_t *ts;
	event_log_set_t **setpp;
	event_log_block_t *tb;
	int err = BCME_OK;

	if ((g_event_log_top == NULL) || (g_event_log_top->sets == NULL) ||
		(set_num >= (int) g_event_log_top->num_sets)) {
		OSL_SYS_HALT();
	}

	/* See if the set has already been initialized */
	setpp = g_event_log_top->sets + set_num;
	if ((ts = *setpp) != NULL) {
		ASSERT(0);
	} else if ((ts = MALLOC_NOPERSIST(osh, sizeof(event_log_set_t))) == NULL) {
		err = BCME_NOMEM;
		goto exit;
	}

	/* Init to empty */
	ts->first_block = NULL;
	ts->last_block = NULL;
	ts->cur_block = NULL;
	ts->logtrace_block = NULL;
	ts->blockcount = 0;
	ts->timestamp = g_event_log_top->timestamp;
	ts->cyclecount = g_event_log_top->cyclecount;
	ts->size = hnd_bootmem_blk_size(bootmem_id);
	ts->destination = SET_DESTINATION_NONE;
	ts->sub_destination = SET_SUB_DESTINATION_DEFAULT;

	/* Once the set is instantiated, partial send capability can be set here */
	*setpp = ts;

	/* Allocate and the clear the block + logs in one chunk */
	tb = hnd_bootmem_alloc(bootmem_id);
	if (tb == NULL) {
		OSL_SYS_HALT();
	}

	/* Set the end ptr saving one slot for the end count */
	tb->end_ptr = (&tb->event_logs) + (ts->size >> 2) - 1;
	tb->pktlen = (uint32) tb->end_ptr - (uint32) &tb->pktlen;

	/* This is the first one */
	ts->first_block = tb;
	tb->next_block = tb;
	EVENT_LOG_BLOCK_SET_PREV_BLOCK(tb, tb);
	ts->last_block = tb;

	ts->blockcount++;

	/* Reset the set logging to the first block */
	ts->cur_block = ts->first_block;

	/* Reset the counts for logtrace */
	ts->blockfill_count = 0;
	ts->logtrace_block = ts->first_block;
	ts->cur_ptr = &(ts->first_block->event_logs);
	ts->cur_uint8_ptr = (_EL_UINT8_PTR)ts->cur_ptr;
	ts->logtrace_block->count = ts->blockfill_count++;
	ts->logtrace_count = ts->logtrace_block->count;

#ifdef EWP_HW
	/* Populate ewp_hw init log buf addr and size in shared ewp_hw_info structure, so that
	 * host can get to know about this info.
	 */
	if (bootmem_id == BOOTMEM_MID(GENERIC, EWP_HW_INIT_LOG, 0)) {
		ewp_hw_info_set(EWP_HW_INFO_INIT_LOG_BUF, (uint32)(tb), ts->size);
	}
#endif /* EWP_HW */
exit:
	return err;
#endif /* EVENT_LOG_NIC */

}

/* Use this function if the memory for this logset is from bootmem and
 * this function frees the memory to the bootmem.
 */
void
event_log_set_deinit_bootmem(osl_t *osh, int set_num, uint bootmem_id)
{
#ifdef EVENT_LOG_NIC
	/* do not allow to configure "set"
	 * it will be supported if "set" configuration is supported for NIC
	 */
	BCM_REFERENCE(osh);
	BCM_REFERENCE(set_num);
	BCM_REFERENCE(bootmem_id);
	return BCME_OK;
#else

	event_log_set_t *ts;
	event_log_set_t **setpp;

	if ((g_event_log_top == NULL) || (g_event_log_top->sets == NULL) ||
		(set_num >= (int) g_event_log_top->num_sets)) {
		OSL_SYS_HALT();
	}

	/* See if the set has already been initialized */
	setpp = g_event_log_top->sets + set_num;
	ts = *setpp;

	ASSERT(ts);

	MFREE(osh, ts, sizeof(*ts));

	*setpp = NULL;

	/* Free the bootmem corresponding to this event log set */
	hnd_bootmem_free(bootmem_id);
#endif /* EVENT_LOG_NIC */
}
#endif /* BOOTMEM_ALLOCATOR */

int
BCMPOSTTRAPFN(event_log_set_destination_set)(int set, event_log_set_destination_t dest)
{
#ifdef EVENT_LOG_NIC
	BCM_REFERENCE(set);
	BCM_REFERENCE(dest);
	return BCME_OK;
#else
	event_log_set_t **setpp;
	int ret = BCME_ERROR;

	if ((g_event_log_top == NULL) || (g_event_log_top->sets == NULL) ||
		(set >= (int) g_event_log_top->num_sets)) {
		return BCME_ERROR;
	}

	/* See if the set has already been initialized */
	setpp = g_event_log_top->sets + set;
	if (*setpp != NULL) {
		(*setpp)->destination = dest;
		ret = BCME_OK;
	}
	return ret;
#endif /* EVENT_LOG_NIC */
}

void
event_log_set_config(int set, uint32 period, uint16 watermark, uint32 config_flags)
{
#ifdef EVENT_LOG_NIC
	/* do not allow to configure "set"
	 * it will be supported if "set" configuration is supported for NIC
	 */
	BCM_REFERENCE(set);
	BCM_REFERENCE(period);
	BCM_REFERENCE(watermark);
	BCM_REFERENCE(config_flags);
	return;
#else

	event_log_set_t *ts;

	if (!event_log_is_set_configured(set)) {
		return;
	}

	ts = *(g_event_log_top->sets + set);

#if defined(EVENTLOG_PRSV_PERIODIC)
	if (PRSV_PRD_ENAB() && period != 0) {
		ts->flags |= EVENT_LOG_SET_PERIODIC;
		ts->period = period;
		ts->last_rpt_ts = OSL_SYSUPTIME();
	} else
#endif /* EVENTLOG_PRSV_PERIODIC */
	{
		ts->flags &= ~EVENT_LOG_SET_PERIODIC;
	}

#if defined(EVENTLOG_D3_PRESERVE)
	if (D3_PRESERVE_ENAB() && (config_flags & EVENT_LOG_SET_D3PRSV)) {
		ts->flags |= EVENT_LOG_SET_D3PRSV;
	} else
#endif /* D3_PRESERVE_ENAB */
	{
		ts->flags &= ~EVENT_LOG_SET_D3PRSV;
	}

	/* watermark is not used yet */
	BCM_REFERENCE(watermark);
	return;
#endif /* EVENT_LOG_NIC */
}

event_log_set_destination_t
BCMPOSTTRAPFN(event_log_set_destination_get)(int set)
{
#ifdef EVENT_LOG_NIC
	/* do not allow to configure "set"
	 * it will be supported if "set" configuration is supported for NIC
	 */
	BCM_REFERENCE(set);
	return SET_DESTINATION_INVALID;
#else

	event_log_set_t **setpp;
	event_log_set_destination_t ret = SET_DESTINATION_INVALID;
	if ((g_event_log_top == NULL) || (g_event_log_top->sets == NULL) ||
	    (set >= (int) g_event_log_top->num_sets)) {
		ret = SET_DESTINATION_INVALID;
	} else {
		/* See if the set has already been initialized */
		setpp = g_event_log_top->sets + set;
		if (*setpp != NULL) {
			ret = (*setpp)->destination;
		}
	}
	return ret;
#endif /* EVENT_LOG_NIC */
}

int
event_log_set_sub_destination_set(uint set, event_log_set_sub_destination_t sub_dest)
{
#ifdef EVENT_LOG_NIC
	BCM_REFERENCE(set);
	BCM_REFERENCE(sub_dest);
	return BCME_ERROR;
#else
	event_log_set_t **setpp;
	int ret = BCME_ERROR;

	if ((g_event_log_top == NULL) ||
	    (set >= event_log_get_maxsets()) ||
	    (g_event_log_top->sets == NULL)) {
		ret = BCME_ERROR;
	} else {

		/* See if the set has already been initialized */
		setpp = g_event_log_top->sets + set;
		if (*setpp != NULL) {
			(*setpp)->sub_destination = sub_dest;
			ret = BCME_OK;
		}
	}
	return ret;
#endif /* EVENT_LOG_NIC */
}

event_log_set_sub_destination_t
event_log_set_sub_destination_get(uint set)
{
#ifdef EVENT_LOG_NIC
	BCM_REFERENCE(set);
	return SET_SUB_DESTINATION_DEFAULT;
#else

	event_log_set_t **setpp;
	event_log_set_sub_destination_t ret = SET_SUB_DESTINATION_DEFAULT;

	if ((g_event_log_top == NULL) ||
	    (set >= event_log_get_maxsets()) ||
	    (g_event_log_top->sets == NULL)) {
		ret = SET_SUB_DESTINATION_DEFAULT;
	} else {
		/* See if the set has already been initialized */
		setpp = g_event_log_top->sets + set;
		if (*setpp != NULL) {
			ret = (*setpp)->sub_destination;
		}
	}
	return ret;
#endif /* EVENT_LOG_NIC */
}

/**
 * @brief Add a newly allocated block to a specific set
 *
 * @param[in] ts The pointer of set that the block is added to
 * @param[in] tb The pointer of block to be added
 */
void
event_log_set_add_block(event_log_set_t *ts, event_log_block_t *tb)
{
#ifdef EVENT_LOG_NIC
	BCM_REFERENCE(ts);
	BCM_REFERENCE(tb);
#else
	/* Set the end ptr for alignment */
	tb->end_ptr = (&tb->event_logs) + (ts->size >> 2);

	tb->pktlen = (uint32) tb->end_ptr - (uint32) &tb->pktlen;

	/* This becomes the last block */
	if (ts->first_block == NULL) {
		/* This is the first one */
		ts->first_block = tb;
		tb->next_block = tb;
		EVENT_LOG_BLOCK_SET_PREV_BLOCK(tb, tb);
	} else {
		EVENT_LOG_BLOCK_SET_PREV_BLOCK(ts->first_block, tb);
		ts->last_block->next_block = tb;
		tb->next_block = ts->first_block;
		EVENT_LOG_BLOCK_SET_PREV_BLOCK(tb, ts->last_block);
	}
	ts->last_block = tb;
	ts->blockcount++;
#endif /* EVENT_LOG_NIC */
}

/* event log system init */
void
BCMATTACHFN(event_log_config)(osl_t *osh, uint unit)
{
	uint32 config_flags = 0;
	uint32 j;
	event_log_set_init_config_entry_t *base_config_entry;

	BCM_REFERENCE(config_flags);

	for (j = 0; j < ARRAYSIZE(event_log_set_base_config_table); j++) {
		base_config_entry = &event_log_set_base_config_table[j];
		if (base_config_entry->num_blocks < EVENT_LOG_MIN_BLOCKS ||
			base_config_entry->block_size > EVENT_LOG_MAX_BLOCK_SIZE) {
			continue;
		}
		event_log_set_init(osh, base_config_entry->set, base_config_entry->block_size);
		if (base_config_entry->num_blocks > 1) {
			event_log_set_expand(osh, base_config_entry->set,
				(base_config_entry->num_blocks - 1) *
				base_config_entry->block_size);
		}
		event_log_set_destination_set(base_config_entry->set,
			base_config_entry->destination);
	}

	/* Set up tag to set mappings */
	for (j = 0; j < ARRAYSIZE(evt_defaults); j++) {
		event_log_tag_start(evt_defaults[j].tag, evt_defaults[j].set,
			evt_defaults[j].flags, unit);
	}

#ifdef EVENT_LOG_RATE_HC
	for (j = 0; j < ARRAYSIZE(event_log_set_hc_config_table); j++) {
		event_log_enable_hc_for_set(event_log_set_hc_config_table[j], TRUE);
	}
#endif

#if !defined(ATE_BUILD)
#if defined(ECOUNTERS_COMPACT) && !defined(ECOUNTERS_COMPACT_DISABLED)
	/* Ecounters */
	event_log_set_config(EVENT_LOG_SET_ECOUNTERS, 0, 0, config_flags);
#endif /* ECOUNTERS_COMPACT && !ECOUNTERS_COMPACT_DISABLED */

#if defined(BCMPCIEDEV)
#ifdef PRESERVE_LOG
	/* flush all set for any pcie error tag */
	{
		wl_el_set_flush_prsrv_t flush;
		flush.tag = EVENT_LOG_TAG_PCI_ERROR;
		flush.set_num = 0xffu;
		flush.flush_type = EL_TAG_PRSRV_FLUSH_ALL;
		event_log_flush_set(&flush, TRUE);
	}
#endif /* PRESERVE_LOG */
#endif /* BCMPCIEDEV */

#endif /* !ATE_BUILD */

}

#ifndef EVENT_LOG_NIC
/**
 * @brief Reset a set after adding new blocks
 *
 * @param[in] ts The pointer of block to be reset
 */
void
event_log_set_reset(event_log_set_t *ts)
{
	/* Reset the set logging to the first block */
	ts->cur_block = ts->first_block;

	/* Reset the counts for logtrace */
	ts->blockfill_count = 0;
	ts->logtrace_block = ts->first_block;
	if (ts->first_block) {
		ts->cur_ptr = &(ts->first_block->event_logs);
		ts->cur_uint8_ptr = (_EL_UINT8_PTR)ts->cur_ptr;
		ts->logtrace_count = ts->blockfill_count++;
		if (!(ts->flags & EVENT_LOG_SET_SHADOW)) {
			ts->logtrace_block->count = ts->logtrace_count;
		}
		ts->logtrace_count = ts->logtrace_block->count;
	}
}

/**
 * @brief Reset a set with a specific set_num
 *
 * @param[in] set_num The number of set to be reset
 *
 * @return BCME_OK if set is reset otherwise an error code is return
 */
int
event_log_set_reset_by_num(int set_num)
{
	int err = BCME_OK;
	event_log_set_t *ts;

	if ((g_event_log_top == NULL) || (g_event_log_top->sets == NULL) ||
	    (set_num >= (int) g_event_log_top->num_sets)) {
		err = BCME_UNSUPPORTED;
		goto exit;
	}

	ts = *(g_event_log_top->sets + set_num);
	if (ts == NULL) {
		err = BCME_NOTREADY;
		goto exit;
	}

	event_log_set_reset(ts);

exit:
	return err;
}

int
event_log_set_expand_align(osl_t *osh, int set_num, int size, uint align_bits)
{
	/* Add a event_log block before the first one */
	event_log_set_t *ts;
	event_log_block_t *tb;
	int err = BCME_OK;

	if ((g_event_log_top == NULL) || (g_event_log_top->sets == NULL) ||
	    (set_num >= (int) g_event_log_top->num_sets)) {
		err = BCME_ERROR;
		goto exit;
	}

	ts = *(g_event_log_top->sets + set_num);
	if (ts == NULL) {
		err = BCME_ERROR;
		goto exit;
	}

	/* Allocate multiple blocks if greater than max blocksize */
	while (size > 0) {
		uint16 this_size = ts->size;

		/* Allocate and the clear the block + logs in one chunk */
		tb = MALLOC_ALIGN(osh, sizeof(event_log_block_t) + this_size, align_bits);
		if (tb == NULL) {
			err = BCME_NOMEM;
			break;
		}

		event_log_set_add_block(ts, tb);

		size -= this_size;
	}

	event_log_set_reset(ts);

exit:
	return err;
}
#endif /* EVENT_LOG_NIC */

int
event_log_set_expand(osl_t *osh, int set_num, int size)
{
#ifdef EVENT_LOG_NIC
	return BCME_OK;
#else
	return event_log_set_expand_align(osh, set_num, size, 0);
#endif /* EVENT_LOG_NIC */
}

int
event_log_set_shrink(osl_t *osh, int set_num, int size)
{
#ifdef EVENT_LOG_NIC
	BCM_REFERENCE(osh);
	BCM_REFERENCE(set_num);
	BCM_REFERENCE(size);
	return BCME_OK;
#else
	/* Delete the last block(s) - even if it is the only one */
	event_log_set_t *ts;
	event_log_block_t *lb;

	if ((g_event_log_top == NULL) || (g_event_log_top->sets == NULL) ||
	    (set_num >= (int) g_event_log_top->num_sets)) {
		return BCME_ERROR;
	}

	ts = *(g_event_log_top->sets + set_num);
	if (ts == NULL) {
		return BCME_ERROR;
	}

	while (size > 0) {
		uint16 this_size = ts->size;

		lb = ts->last_block;
		if (lb == NULL) {           /* Check for all empty */
			ASSERT(ts->blockcount == 0);
			break;
		}

		size -= this_size;

		if (lb == ts->first_block) {  /* Deleting last block */
			ts->cur_block = NULL;
			ts->last_block = NULL;
			ts->first_block = NULL;
			ts->cur_ptr = NULL;
			ts->cur_uint8_ptr = NULL;

		} else {
			/* Set up the circular list of sets */
			ts->last_block = EVENT_LOG_BLOCK_GET_PREV_BLOCK(lb);
			EVENT_LOG_BLOCK_SET_PREV_BLOCK(ts->first_block, ts->last_block);
			ts->last_block->next_block = ts->first_block;

			/* Start event_log over */
			ts->cur_block = ts->first_block;
			ts->cur_ptr = &ts->first_block->event_logs;
			ts->cur_uint8_ptr = (_EL_UINT8_PTR)ts->cur_ptr;
		}

		/* Release the block */
		MFREE(osh, lb, sizeof(event_log_block_t) + this_size);
		ts->blockcount--;
	}

	event_log_set_reset(ts);

	return 0;
#endif /* EVENT_LOG_NIC */
}

/* Configure a set with ability to send partial log blocks */
int
event_log_send_partial_block_set(int set_num)
{
#ifdef EVENT_LOG_NIC
	BCM_REFERENCE(set_num);
	return BCME_OK;
#else

	if (g_event_log_top == NULL ||
		g_event_log_top->sets == NULL ||
		(set_num >= (int) g_event_log_top->num_sets) ||
		(g_event_log_top->sets[set_num] == NULL)) {
		return BCME_ERROR;
	}
	/* Partial log block send support */
	g_event_log_top->sets[set_num]->flags |=
		EVENT_LOG_SET_CONFIG_PARTIAL_BLK_SEND;

	return BCME_OK;
#endif /* EVENT_LOG_NIC */
}

void event_log_caller_return_address(int tag)
{
#ifdef EVENT_LOG_NIC
	EVENT_LOG(tag, "Error occurred. Logged return address = 0x%p",
		__builtin_return_address(0));
#else
	EVENT_LOG(tag, "Error occurred. Logged return address = 0x%x",
		(uint32)__builtin_return_address(0));
#endif /* EVENT_LOG_NIC */
}

#ifndef EVENT_LOG_NIC
int
event_log_tag_set_retrieve(int tag)
{
	if ((g_event_log_top == NULL) ||
	    (tag > EVENT_LOG_TAG_MAX) ||
	    /* if there is no tag atribute defined. */
	    (!(g_event_log_tag_sets[tag] & ~EVENT_LOG_TAG_FLAG_SET_MASK))) {
		return -1;
	}

	return (g_event_log_tag_sets[tag] & EVENT_LOG_TAG_FLAG_SET_MASK);
}

int
event_log_tag_flags_retrieve(int tag)
{
	if ((g_event_log_top == NULL) ||
	    (tag > EVENT_LOG_TAG_MAX) ||
	    /* if there is no tag atribute defined. */
	    (!(g_event_log_tag_sets[tag] & ~EVENT_LOG_TAG_FLAG_SET_MASK))) {
		return 0;
	}

	return (g_event_log_tag_sets[tag] & (EVENT_LOG_TAG_FLAG_LOG | EVENT_LOG_TAG_FLAG_PRINT));
}

int
event_log_get(int set_num, uint buflen, void *buf)
{
	uint size;
	uint8 *pkt = event_log_next_logtrace(set_num);
	if (pkt == NULL) {
		*((uint32 *) buf) = 0;
		return -1;
	}

	/* Compute how much to move in */
	size = *((uint16 *) pkt);

	/* Copy as much as possible */
	bcopy(pkt, buf, (buflen < size) ? buflen : size);

	return 0;
}

#define EVENT_LOG_BASE_HEADER_SIZE		8 /* pktlen 2 + count 2 + extra_hdr_info 4 */

/* Configure a desired set as capable of sending partial log block.
 * Making this capability on per set basis to give flexibility to dictate which
 * sets can send partial data. Some apps running on host side could desire full
 * log blocks
 */
static bool
BCMPOSTTRAPFN(event_log_send_partial_block_enabled)(int set_num)
{
	/* Partial log block send support */
	return (g_event_log_top && g_event_log_top->sets &&
		(set_num < (int) g_event_log_top->num_sets) &&
		g_event_log_top->sets[set_num] &&
		(g_event_log_top->sets[set_num]->flags &
		EVENT_LOG_SET_CONFIG_PARTIAL_BLK_SEND));
}

static uint8*
BCMPOSTTRAPFN(event_log_send_partial)(event_log_set_t *ts, int set_num, int first_half)
{
	if (first_half == FALSE) {
		/* Send second half of overlapped partial old buffer. */
		uint32 *log_start = ts->cur_ptr;
		uint32 *log_end = (((event_log_block_t*)ts->cur_block)->end_ptr);
		event_log_hdr_t *hdr;
		uint32 *parse_end;
		event_log_block_t *tb;

		/* Ignore leading ZERO's in the buffer if any to parse. */
		while (*log_end == 0 && log_end >= log_start) {
			log_end--;
		}

		/* Reserve Space for eventlog header. */
		log_start = (uint32*)((uint32)log_start + EVENT_LOG_BASE_HEADER_SIZE);

		/* Minimum one header should be present at the end starting from data. */
		if ((log_end < log_start) ||
			(uint32)(log_end - log_start) < sizeof(event_log_hdr_t)) {
			return NULL;
		}

		parse_end = log_end;
		hdr = (event_log_hdr_t *)parse_end;

		/* if last hdr count has crossed beyond log_start, ignore it */
		if ((parse_end - (1 + hdr->count)) < log_start) {
			return NULL;
		}

		/* Parse thru each eventlog to find the first fully valid eventlog block. */
		while ((parse_end - (1 + hdr->count)) >= log_start) {
			parse_end -= (1 + hdr->count);
			hdr = (event_log_hdr_t *)parse_end;
		};

		log_start = (uint32*)((uint8*)parse_end - EVENT_LOG_BASE_HEADER_SIZE);
		tb = (event_log_block_t *)((uint32)log_start - OFFSETOF(event_log_block_t, pktlen));

		tb->pktlen = (uint32)log_end - (uint32)log_start;
		tb->count = ts->cur_block->next_block->count - 1;
		tb->extra_hdr_info = 0; /* Clear this variable as it holds some flags + set id */
		EVENT_LOG_BLOCK_SET_SETNUM(tb, set_num);

		return (uint8*)&tb->pktlen;
	} else {
		/* Latest log buffer. First part of it. */
		event_log_block_t *tb = ts->cur_block;
		if (ts->cur_ptr > &tb->event_logs) {
			tb->pktlen = (uint32)ts->cur_ptr - (uint32)&tb->pktlen;
			EVENT_LOG_BLOCK_SET_SETNUM(tb, set_num);
			ts->cur_ptr = &tb->event_logs;
			ts->cur_uint8_ptr = (_EL_UINT8_PTR)ts->cur_ptr;
			return (uint8*)&tb->pktlen;
		} else {
			return NULL;
		}
	}

	return NULL;
}

int
event_log_set_type(int set_num, uint8 *type, int is_get)
{
	const event_log_set_t *ts;
	event_log_set_destination_t dest;

	/* Check if active, valid set */
	if ((g_event_log_top == NULL) ||
	    (set_num >= ((int) g_event_log_top->num_sets))) {
		return BCME_UNSUPPORTED;
	}

	/* See if this set has been initialized and has blocks */
	ts = *(g_event_log_top->sets + set_num);
	if ((ts == NULL) || (ts->logtrace_block == NULL)) {
		return BCME_UNSUPPORTED;
	}

	if (is_get == TRUE) {
		dest = event_log_set_destination_get(set_num);

		switch (dest) {
			case SET_DESTINATION_HOST:
				*type = EVENT_LOG_SET_TYPE_DEFAULT;
				break;

			case SET_DESTINATION_FORCE_FLUSH_TO_HOST:
			case SET_DESTINATION_NONE:
				*type = EVENT_LOG_SET_TYPE_PRSRV;
				break;
			case SET_DESTINATION_FLUSH_ON_WATERMARK:
				*type = EVENT_LOG_SET_TYPE_DFLUSH;
				break;
			default:
				return BCME_BADARG;
		}
		return BCME_OK;
	} /* else.. */

	switch (*type) {
		case EVENT_LOG_SET_TYPE_DEFAULT:
			dest = SET_DESTINATION_HOST;
			break;

		case EVENT_LOG_SET_TYPE_PRSRV:
			dest = SET_DESTINATION_NONE;
			break;

		case EVENT_LOG_SET_TYPE_DFLUSH:
			dest = SET_DESTINATION_FLUSH_ON_WATERMARK;
			break;

		default:
			return BCME_BADARG;
	}

	return event_log_set_destination_set(set_num, dest);

}

int
event_log_flush_set(wl_el_set_flush_prsrv_t *flush, int is_set)
{
	uint8 *tagp;

	if (event_log_tag_set_retrieve(flush->tag) == -1) {
		return BCME_NOTFOUND;
	}

	if (g_event_log_tag_sets_ext == NULL) {
		return BCME_UNSUPPORTED;
	}

	tagp = (g_event_log_tag_sets_ext + flush->tag);

	if (!is_set) { /* IOVAR GET */
		/* Convert bitmask to to wl_el_flush_type_t */
		switch (*tagp & ~EVENT_LOG_TAG_FLUSH_MASK) {

			case EVENT_LOG_TAG_FLUSH_NONE:
				flush->flush_type = EL_TAG_PRSRV_FLUSH_NONE;
				flush->set_num = 0;
				break;

			case EVENT_LOG_TAG_FLUSH_SETNUM:
				flush->flush_type = EL_TAG_PRSRV_FLUSH_SETNUM;
				flush->set_num = (*tagp & EVENT_LOG_TAG_FLUSH_MASK);
				break;

			case EVENT_LOG_TAG_FLUSH_ALL:
				flush->flush_type = EL_TAG_PRSRV_FLUSH_ALL;
				flush->set_num = 0;
				break;
			default:
				return BCME_ERROR;

		}
	} else { /* IOVAR SET */
		switch (flush->flush_type) {
			case EL_TAG_PRSRV_FLUSH_NONE:
				*tagp = EVENT_LOG_TAG_FLUSH_NONE;
				break;

			case EL_TAG_PRSRV_FLUSH_SETNUM:
				*tagp = EVENT_LOG_TAG_FLUSH_SETNUM |
					(flush->set_num & EVENT_LOG_TAG_FLUSH_MASK);
				break;

			case EL_TAG_PRSRV_FLUSH_ALL:
				*tagp = EVENT_LOG_TAG_FLUSH_ALL;
				break;
			default:
				return BCME_UNSUPPORTED;
		}
	}

	return BCME_OK;
}

uint32
event_log_logtrace_max_buf_count(int set_num)
{
	const event_log_set_t *ts;
	uint32 max_buf_count;

	/* Check if active, valid set */
	if ((g_event_log_top == NULL) || (g_event_log_top->sets == NULL) ||
	    (set_num >= (int) g_event_log_top->num_sets)) {
		return 0;
	}

	/* See if this set has been initialized and has blocks */
	ts = *(g_event_log_top->sets + set_num);
	if ((ts == NULL) || (ts->logtrace_block == NULL)) {
		return 0;
	}

	max_buf_count = ts->blockcount;

	if (event_log_send_partial_block_enabled(set_num))
		max_buf_count++;

	return max_buf_count;
}

uint8 *
BCMPOSTTRAPFN(event_log_next_logtrace)(int set_num)
{
	event_log_set_t *ts;
	event_log_block_t *lb;
	bool send_partial_block_enabled;

	/* Check if active, valid set */
	if ((g_event_log_top == NULL) || (g_event_log_top->sets == NULL) ||
	    (set_num >= (int) g_event_log_top->num_sets)) {
		return NULL;
	}

	/* See if this set has been initialized and has blocks */
	ts = *(g_event_log_top->sets + set_num);
	if ((ts == NULL) || (ts->logtrace_block == NULL)) {
		return NULL;
	}

	send_partial_block_enabled = event_log_send_partial_block_enabled(set_num);

	/* Still send the block because event log asked it in the first place.
	 * Asking to send first and then reverting decision not to send just because
	 * we have one block doesn't look correct.
	 * There could be cases where a log set has only 1 buffer (ecounters).
	 * The buffer needs to be sent when there is a trigger.
	 * The application using the log set needs to be aware that if its set uses only
	 * 1 buffer, then it may overwrite its own buffer while the underlying transport
	 * mechanism is performing a copy operation.
	 */
	lb = ts->logtrace_block;
	if ((lb == ts->cur_block) &&
	    (ts->blockfill_count - 1 == ts->logtrace_count)) {
		/* Block still in use */
		return (send_partial_block_enabled ?
			event_log_send_partial(ts, set_num, TRUE) : NULL);
	}

	/* If number of blocks < 2, this may make logtrace_count == blockfillcount
	 * logtrace_count and blockfillcount need to be 1 away from each other
	 * with blockfillcount leading.
	 */
	if ((ts->logtrace_count < lb->count) && (ts->blockcount > 1)) {
		if (send_partial_block_enabled) {
			uint8 *buf;
			/* Overran the block so things wrapped all the way
			* around.  Start over with the first clean block
			* which is the one after the current block.
			*/
			buf = event_log_send_partial(ts, set_num, FALSE);
			lb = ts->cur_block->next_block;
			ts->logtrace_block = lb;
			ts->logtrace_count = lb->count;

			/* No data to send in second half of partial buffer?
			 * proceed for next block
			 */
			if (buf) {
				return buf;
			}
		} else {
			/* Overran the block so things wrapped all the way
			* around.  Start over with the first clean block
			* which is the one after the current block.
			*/
			lb = ts->cur_block->next_block;
			ts->logtrace_block = lb;
			ts->logtrace_count = lb->count;
		}
	}

	/* if blockcount == 1  logtrace is lagging by more than one block,
	 * correct the logcount and return NULL.
	 * This means that single block wrapped around too fast causing
	 * older entries to be overwritten. They are lost anyway, so simply
	 * adjust logtrace_count and move ahead. Mark the current block as
	 * in use.
	 * If the write pointer wrapped around, check if log block is really
	 * not being written to. We cannot send an incomplete block.
	 * Since block count == 1, lb = ts->logtrace_block = ts->cur_block
	 */
	if ((ts->blockcount == 1) &&
		/* did we wrap around more than once? */
		((lb->count != (ts->logtrace_count+1)) ||
		 /* Is this block being written?  */
		(ts->cur_ptr != &lb->event_logs))) {
		ts->logtrace_count = lb->count;
		return NULL;
	}

	/* On to the next block */
	ts->logtrace_count++;
	ts->logtrace_block = lb->next_block;

	/* Reuse the timestamp field. Put new information in this field
	 * We want to put set_num to indicate which set generated this block
	 * We don't have many sets. SO just use last 6 bits of the timestamp.
	 */
	EVENT_LOG_BLOCK_SET_SETNUM(lb, set_num);
	/* pktlen should be fixed if not sending partial blocks */
	if (send_partial_block_enabled) {
		lb->pktlen = (uint32) lb->end_ptr - (uint32) &lb->pktlen;
	}

	return (uint8 *) &(lb->pktlen);
}

/*
 * Checks to see whether there is enough space in the buffer.
 * If there is not, switches to the next buffer.
 */
static bool
BCMPOSTTRAPFN(event_log_buffer_end_check)(event_log_set_t* const ts,
	const uint32 space_required)
{
	event_log_block_t* cb = ts->cur_block;
	if ((ts->cur_ptr + (space_required)) >= cb->end_ptr) {
		/* don't need clear because it was cleared when block switch */
		/* do not mark the end for matching because it was not used now */

		/* advance to the next block */
		event_log_advance_to_nextblock(ts);

		return TRUE;
	}

	return FALSE;
}

#if defined(EVENTLOG_PTM_TIMESTAMP)
/*
 * Before an event log message is written, we must figure out whether
 * there is space in the current buffer, switch buffers if necessary, and
 * optionally, put a timestamp message in the buffers if it's needed.
 *
 * REQUIRED: ts and ts->cur_block are non NULL.
 */
static void
BCMPOSTTRAPFN(event_log_pre_process)(event_log_set_t* const ts,
	event_log_hdr_t* const th_ptr, event_log_extended_hdr_t* const the_ptr,
	const uint num_args)
{
	uint32 space_required = num_args + EVENT_LOG_MESSAGE_OVERHEAD;
	uint64 ptm_time;
	bool require_ts = FALSE;

	ASSERT_FP((ts != NULL) && (ts->cur_block != NULL));

	/* This condition must be checked before calling this function */
	if (the_ptr->t) {
		space_required += EVENT_LOG_EXTENDED_HDR_LEN;
	}

	/* Note log record write time as this is used later in places to reduce
	 * reading time again and again.
	 */
	ptm_time = OSL_TIME_NS();
	g_event_log_top->cur_log_write_ptm_time = ptm_time;
	/* ETS messages are put if: write pointer is at the start of the log block OR
	 * A buffer needs to be switched OR it has been more than 549 seconds since
	 * last ETS in this set
	 */
	if ((ts->cur_ptr == &ts->cur_block->event_logs) ||
		event_log_check_ptm_ets_insert(&ptm_time, ts)) {
		require_ts = TRUE;
		space_required += EVENT_LOG_ENHANCED_TIMESTAMP_LEN;
	}

	/*
	 * Check if buffer has enough space. If not, switch to next
	 * buffer.
	 */
	if (event_log_buffer_end_check(ts, space_required)) {
		/*
		 * We switched buffers. Put a timestamp in the log.
		 * NOTE: We DO NOT need to call event_log_buffer_end_check
		 * again because all buffers are big enough to hold
		 * an event log message + timestamp message
		 */
		require_ts = TRUE;
	}

	/* Add timestamp, if necessary */
	if (require_ts) {
		/*
		 * Event log size is one less than the timestamp message length,
		 * because the count field does not include the header.
		 */
		event_log_hdr_t tsh = {{EVENT_LOG_TAG_ENHANCED_TS,
			EVENT_LOG_ENHANCED_TIMESTAMP_LEN - 1, 0}};
		ets_msg_t *ets_msg = (ets_msg_t *)ts->cur_ptr;
		ets_msg_data_t *ets_msg_data_ptr = (ets_msg_data_t *)ets_msg->data;
		ets_msg->version = EVENT_LOG_ENHANCED_TIMESTAMP_VERSION;
		ts->ets_write_ptm_time = ptm_time;
		ets_msg_data_ptr->sysuptime_ns = OSL_TIME_NS_DURATION(ptm_time);
		ets_msg_data_ptr->ets_write_ptm_time = ptm_time;
		/*
		 * We wrote sizeof(ets_msg_t) + sizeof(ets_msg_data_t)/sizeof(ts->cur_ptr)
		 * elements above, so move the pointer up this far.
		 */
		ts->cur_ptr +=
			(sizeof(*ets_msg) + sizeof(*ets_msg_data_ptr))/sizeof(ts->cur_ptr);
		/*
		 * NOTE: Current time MUST go immediately
		 * before event_log_hdr_t
		 */
		*ts->cur_ptr++ = GET_CUR_TIME;
		/* DO NOT add anything here */
		*ts->cur_ptr++ = tsh.t;
	}
}

#else /* defined(EVENTLOG_PTM_TIMESTAMP) */

/*
 * Before an event log message is written, we must figure out whether
 * there is space in the current buffer, switch buffers if necessary, and
 * optionally, put a timestamp message in the buffers if it's needed.
 *
 * REQUIRED: ts and ts->cur_block are non NULL.
 */
static void
BCMPOSTTRAPFN(event_log_pre_process)(event_log_set_t* const ts,
	event_log_hdr_t* const th_ptr, event_log_extended_hdr_t* const the_ptr,
	const uint num_args)
{
	bool requires_ts = FALSE;
	bool switched_buffers;

	uint32 space_required = num_args + EVENT_LOG_MESSAGE_OVERHEAD;

	/* This condition must be checked before calling this function */
	ASSERT_FP((ts != NULL) && (ts->cur_block != NULL));

	if (the_ptr->t) {
		space_required += EVENT_LOG_EXTENDED_HDR_LEN;
	}

	if (enable_ts && (g_event_log_top->timestamp != ts->timestamp)) {
		/* Timestamp was updated. Put a timestamp in the log */
		requires_ts = TRUE;
		space_required += EVENT_LOG_ENHANCED_TIMESTAMP_LEN;
	}

	/*
	 * Check if buffer has enough space. If not, switch to next
	 * buffer.
	 */
	switched_buffers =
		event_log_buffer_end_check(ts, space_required);

	if (enable_ts && switched_buffers) {
		/*
		 * We switched buffers. Put a timestamp in the log.
		 * NOTE: We DO NOT need to call event_log_buffer_end_check
		 * again because all buffers are big enough to hold
		 * an event log message + timestamp message
		 */
		requires_ts = TRUE;
	}

	if (ts->cur_ptr == &ts->cur_block->event_logs) {
		/* add empty slots for tracelog_header to remove memcpy_s() in host */
		ts->cur_ptr += (sizeof(struct tracelog_header) / EL_PTR_SIZE);
	}

	/* Add timestamp, if necessary */
	if (enable_ts && requires_ts) {
		/*
		 * Event log size is one less than the timestamp message length,
		 * because the count field does not include the header.
		 */
		event_log_hdr_t tsh = {{EVENT_LOG_TAG_ENHANCED_TS,
			EVENT_LOG_ENHANCED_TIMESTAMP_LEN - 1, 0}};
		ets_msg_data_t *ets_msg_data_ptr = (ets_msg_data_t *)ts->cur_ptr;
		ts->timestamp = g_event_log_top->timestamp;
		ts->cyclecount = g_event_log_top->cyclecount;
		ets_msg_data_ptr->version = EVENT_LOG_ENHANCED_TIMESTAMP_VERSION;
		ets_msg_data_ptr->timestamp = ts->timestamp;
		ets_msg_data_ptr->cyclecount = ts->cyclecount;
		ets_msg_data_ptr->cpu_freq = OSL_CPU_COUNTS_PER_US();
		/*
		 * We wrote sizeof(ets_msg_v1_t)/sizeof(ts->cur_ptr)
		 * elements above, so move the pointer up this far.
		 */
		ts->cur_ptr += sizeof(*ets_msg_data_ptr)/sizeof(ts->cur_ptr);
		/*
		 * NOTE: GET_CUR_TIME MUST go immediately
		 * before event_log_hdr_t
		 */
		*ts->cur_ptr++ = GET_CUR_TIME;
		/* DO NOT add anything here */
		*ts->cur_ptr++ = tsh.t;
	}
}

#endif /* defined(EVENTLOG_PTM_TIMESTAMP) */

/*
 * After the event log payload is written, this function adds the
 * "headers" (which are actually trailers).
 *
 * REQUIRED: ts and ts->cur_block are non NULL.
 */
static void
BCMPOSTTRAPFN(event_log_post_process)(event_log_set_t* const ts,
	event_log_hdr_t* const th_ptr, event_log_extended_hdr_t* const the_ptr)
{
	/* This condition must be checked before calling this function */
	ASSERT((ts != NULL) && (ts->cur_block != NULL));

	*ts->cur_ptr++ = GET_CUR_TIME;

	/*
	 * If any fields in the extended header are populated
	 * stick in the new header.
	 */
	if (the_ptr->t) {
		/* Mark presence of extended header */
		th_ptr->fmt_num |= EVENT_LOG_EXT_HDR_IND;
		/* Copy extended header first */
		*ts->cur_ptr++ = the_ptr->t;
	}
	/* Copy header */
	*ts->cur_ptr++ = th_ptr->t;
}

/*
 * Write event log message with a fixed number of arguments. Number
 * of arguments is given in num_args, and the arguments themselves
 * are given in *args.
 */
static void
BCMPOSTTRAPFN(event_log_write_message)(const int tag, const int fmt_num,
	const int num_args, const uint32* args)
{
	uint8 flag = *(g_event_log_tag_sets + tag);
	event_log_set_t *ts = *(g_event_log_top->sets +
			(flag & EVENT_LOG_TAG_FLAG_SET_MASK));

	if ((ts != NULL) && (ts->cur_block != NULL)) {
		/*
		 * Note we are not increasing max event log record size
		 * for now. So the extended_count field = 0.
		 */
		event_log_hdr_t th = {{tag, (num_args + 1), fmt_num}};
		event_log_extended_hdr_t the = {{
			.extended_tag = ((tag >> 8) & 0x0F)
		}};

		/* Sanity check arguments */
		if ((num_args > 0) && (args == NULL)) {
			OSL_SYS_HALT();
		}

		event_log_pre_process(ts, &th, &the, num_args);

		{
			/* Now we actually write the arguments of the message */
			int i;
			for (i = 0; i < num_args; i++) {
				*ts->cur_ptr++ = args[i];
			}
		}

		event_log_post_process(ts, &th, &the);
	}
}

/*
 * Write event log message from a buffer. Number of elements to be
 * written is given in "size".
 */
static void
event_log_write_buffer(const uint8* const buf,
	event_log_set_t* const ts1, const int tag, const int fmt_num,
	const int size)
{
	if ((ts1 != NULL) && (ts1->cur_block != NULL)) {
		uint num_args = (size + 3) / 4;

		/*
		 * Note we are not increasing max event log record size
		 * for now. So the extended_count field = 0.
		 */
		event_log_hdr_t th = {{tag, (num_args + 1), fmt_num}};
		event_log_extended_hdr_t the = {{
			.extended_tag = ((tag >> 8) & 0x0F)
		}};

		event_log_pre_process(ts1, &th, &the, num_args);

		/* Now we actually write the arguments of the message */
		memcpy((uint8* const)ts1->cur_ptr, (const uint8* const)buf, size);
		ts1->cur_ptr += num_args;

		event_log_post_process(ts1, &th, &the);
	}
}

/*
 * The first 5 event log variants have explicit variables.  This is
 * slightly more efficient than using va_args because it removes the
 * requirement that the parameters get saved in memory.  The tradeoff
 * is the size of the generated code.  Since only the first few
 * parameters get passed in registers anyways there isn't much point
 * beyond 4 parameters so we use a loop for 5 or more params
 */

void
event_log0(int tag, int fmt_num)
{
	uint8 flag = *(g_event_log_tag_sets + tag);
	if (flag & EVENT_LOG_TAG_FLAG_PRINT) {
		printf(EVENT_LOG_PRINT_PREFIX":%x %x\n", tag, fmt_num);
	}

	if (flag & EVENT_LOG_TAG_FLAG_LOG) {
		event_log_write_message(tag, fmt_num, 0, NULL);
	}
	event_log_flush_on_tag(tag);
#ifdef EVENT_LOG_RATE_HC
	if ((flag & EVENT_LOG_TAG_FLAG_LOG) && (!hnd_debug_info_in_trap_context())) {
		event_log_health_check(flag & EVENT_LOG_TAG_FLAG_SET_MASK);
	}
#endif /* EVENT_LOG_RATE_HC */
}

void
event_log1(int tag, int fmt_num, uint32 t1)
{
	uint8 flag = *(g_event_log_tag_sets + tag);
	if (flag & EVENT_LOG_TAG_FLAG_PRINT) {
		printf(EVENT_LOG_PRINT_PREFIX": %x %x %x\n", tag,
		       fmt_num, t1);
	}

	if (flag & EVENT_LOG_TAG_FLAG_LOG) {
		uint32 event_log_args[] = {t1};
		event_log_write_message(tag, fmt_num, 1, event_log_args);
	}
	event_log_flush_on_tag(tag);
#ifdef EVENT_LOG_RATE_HC
	if ((flag & EVENT_LOG_TAG_FLAG_LOG) && (!hnd_debug_info_in_trap_context())) {
		event_log_health_check(flag & EVENT_LOG_TAG_FLAG_SET_MASK);
	}
#endif /* EVENT_LOG_RATE_HC */
}

void
BCMPOSTTRAPFN(event_log2)(int tag, int fmt_num, uint32 t1, uint32 t2)
{
	uint8 flag = *(g_event_log_tag_sets + tag);
	if (flag & EVENT_LOG_TAG_FLAG_PRINT) {
		printf(EVENT_LOG_PRINT_PREFIX": %x %x %x %x\n", tag,
		       fmt_num, t1, t2);
	}

	if (flag & EVENT_LOG_TAG_FLAG_LOG) {
		uint32 event_log_args[] = {t1, t2};
		event_log_write_message(tag, fmt_num, 2, event_log_args);
	}
	event_log_flush_on_tag(tag);
#ifdef EVENT_LOG_RATE_HC
	if ((flag & EVENT_LOG_TAG_FLAG_LOG) && (!hnd_debug_info_in_trap_context())) {
		event_log_health_check(flag & EVENT_LOG_TAG_FLAG_SET_MASK);
	}
#endif /* EVENT_LOG_RATE_HC */
}

void
BCMPOSTTRAPFN(event_log3)(int tag, int fmt_num, uint32 t1, uint32 t2, uint32 t3)
{
	uint8 flag = *(g_event_log_tag_sets + tag);

	if (flag & EVENT_LOG_TAG_FLAG_PRINT) {
		printf(EVENT_LOG_PRINT_PREFIX": %x %x %x %x %x\n", tag,
		       fmt_num, t1, t2, t3);
	}

	if (flag & EVENT_LOG_TAG_FLAG_LOG) {
		uint32 event_log_args[] = {t1, t2, t3};
		event_log_write_message(tag, fmt_num, 3, event_log_args);
	}
	event_log_flush_on_tag(tag);
#ifdef EVENT_LOG_RATE_HC
	if ((flag & EVENT_LOG_TAG_FLAG_LOG) && (!hnd_debug_info_in_trap_context())) {
		event_log_health_check(flag & EVENT_LOG_TAG_FLAG_SET_MASK);
	}
#endif /* EVENT_LOG_RATE_HC */
}

void
BCMPOSTTRAPFN(event_log4)(int tag, int fmt_num, uint32 t1, uint32 t2, uint32 t3, uint32 t4)
{
	uint8 flag = *(g_event_log_tag_sets + tag);
	if (flag & EVENT_LOG_TAG_FLAG_PRINT) {
		printf(EVENT_LOG_PRINT_PREFIX": %x %x %x %x %x %x\n", tag,
		       fmt_num, t1, t2, t3, t4);
	}

	if (flag & EVENT_LOG_TAG_FLAG_LOG) {
		uint32 event_log_args[] = {t1, t2, t3, t4};
		event_log_write_message(tag, fmt_num, 4, event_log_args);
	}
	event_log_flush_on_tag(tag);
#ifdef EVENT_LOG_RATE_HC
	if ((flag & EVENT_LOG_TAG_FLAG_LOG) && (!hnd_debug_info_in_trap_context())) {
		event_log_health_check(flag & EVENT_LOG_TAG_FLAG_SET_MASK);
	}
#endif /* EVENT_LOG_RATE_HC */
}

void
BCMPOSTTRAPFN(event_logn)(int num_args, int tag, int fmt_num, ...)
{
	uint8 flag = *(g_event_log_tag_sets + tag);
	va_list ap;
	int i;

	if (flag & EVENT_LOG_TAG_FLAG_PRINT) {

		printf(EVENT_LOG_PRINT_PREFIX": %x %x", tag, fmt_num);
		va_start(ap, fmt_num);
		for (i = num_args; i != 0; i--) {
			printf(" %x", va_arg(ap, uint32));
		}
		printf("\n");
		va_end(ap);
	}
	if (flag & EVENT_LOG_TAG_FLAG_LOG) {
		uint32 event_log_args[num_args];
		va_start(ap, fmt_num);
		for (i = 0; i < num_args; i++) {
			event_log_args[i] = va_arg(ap, uint32);
		}
		va_end(ap);
		event_log_write_message(tag, fmt_num, num_args, event_log_args);
	}
	event_log_flush_on_tag(tag);
#ifdef EVENT_LOG_RATE_HC
	if ((flag & EVENT_LOG_TAG_FLAG_LOG) && (!hnd_debug_info_in_trap_context())) {
		event_log_health_check(flag & EVENT_LOG_TAG_FLAG_SET_MASK);
	}
#endif /* EVENT_LOG_RATE_HC */
}

#ifdef ROM_COMPAT_MSCH_PROFILER
/* For compatibility with ROM, for old msch event log function to pass parameters in stack */
void
event_logv(uint num_args, int tag, int fmt_num, va_list ap)
{
	uint8 flag = *(g_event_log_tag_sets + tag);
	int i;

	if (flag & EVENT_LOG_TAG_FLAG_PRINT) {
		va_list ap_print = ap;
		printf("EL: %x %x", tag, fmt_num);
		for (i = num_args; i != 0; i--) {
			printf(" %x", va_arg(ap_print, uint32));
		}
		printf("\n");
		va_end(ap_print);
	}

	if (flag & EVENT_LOG_TAG_FLAG_LOG) {
		event_log_set_t *ts = *(g_event_log_top->sets +
				(flag & EVENT_LOG_TAG_FLAG_SET_MASK));

		if ((ts != NULL) && (ts->cur_block != NULL)) {
			/*
			 * Note we are not increasing max event log record size
			 * for now. So the extended_count field = 0.
			 */
			event_log_hdr_t th = {{tag, (num_args + 1), fmt_num}};
			event_log_extended_hdr_t the = {{
				.extended_tag = ((tag >> 8) & 0x0F)
			}};

			event_log_pre_process(ts, &th, &the, num_args);

			for (i = num_args; i != 0; i--) {
				*ts->cur_ptr++ = va_arg(ap, uint32);
			}

			event_log_post_process(ts, &th, &the);
		}
	}
	event_log_flush_on_tag(tag);
}
#endif /* ROM_COMPAT_MSCH_PROFILER */

#if !defined(EVENTLOG_PTM_TIMESTAMP)
/* Sync the timestamp with the PMU timer. On platforms that have PTM, the following function
 * is skipped. See event_log.h for details.
 */
void
event_log_time_sync(uint32 ms)
{
	g_event_log_top->timestamp = ms;
	g_event_log_top->cyclecount = get_arm_cyclecount();
}
#endif

/* This is equal to 0x7FFFFFFF */
#define EVENT_LOG_HALF_UINT32_MAX BCM_UINT32_MAX/2U

/**
 * If more than half of the ARM cyclecount has elapsed since the last
 * timesync, then we need to generate a new timesync message
 */
bool
event_log_time_sync_required(void)
{
	/* time sync required if the cpu frequency has changed */
	if (g_event_log_top->cpu_freq_changed == TRUE) {
		g_event_log_top->cpu_freq_changed = FALSE;
		return TRUE;
	}

	/*
	 * time sync required if cyclecount has advanced more than half
	 * its capacity
	 *
	 * 2's compliment arithmetic so no need to check for overflow
	 */
	uint32 cur_cyclecount = get_arm_cyclecount();
	if ((cur_cyclecount - g_event_log_top->cyclecount) > EVENT_LOG_HALF_UINT32_MAX) {
		return TRUE;
	}

	return FALSE;
}

void
event_log_cpu_freq_changed(void)
{
	g_event_log_top->cpu_freq_changed = TRUE;
}

void
BCMATTACHFN(event_log_set_logtrace_trigger_fn)(event_log_logtrace_trigger_fn_t fn, void *ctx)
{
#if defined(LOGTRACE)
	logtrace_trigger_fn = fn;
	logtrace_trigger_ctx = ctx;
#endif /* LOGTRACE */
}

#if defined(LOGTRACE)
/**
 * @brief Register host access state change notification callback
 *
 * @param[in] fn  Pointer to the callback function
 * @param[in] ctx Pointer to the context to be passed back while invoking the callback
 */
void
BCMATTACHFN(event_log_state_change_register_cb)(event_log_state_change_cb_t fn, void *ctx)
{
	uint8 i;

	for (i = 0; i < ARRAYSIZE(logtrace_state_change_cbs); i++) {
		if (logtrace_state_change_cbs[i].fn != NULL) {
			continue;
		}

		logtrace_state_change_cbs[i].fn = fn;
		logtrace_state_change_cbs[i].ctx = ctx;
		break;
	}

	ASSERT((i < ARRAYSIZE(logtrace_state_change_cbs)));
}

/**
 * @brief Invoke all registered logging state change notification callbacks
 *
 * @param[in] start The new state, TRUE for start and FALSE for stop
 */
static void
BCMRAMFN(event_log_state_change_notify)(bool start)
{
	uint8 i;

	for (i = 0; i < ARRAYSIZE(logtrace_state_change_cbs); i++) {
		if (logtrace_state_change_cbs[i].fn == NULL) {
			break;
		}
		logtrace_state_change_cbs[i].fn(logtrace_state_change_cbs[i].ctx, start);
	}
}
#else
static INLINE void event_log_state_change_notify(bool start) {BCM_REFERENCE(start);};
#endif /* LOGTRACE */

void
event_log_buf(uint unit, int tag, const uint8 *buf, int size)
{
	uint8 flag = *(g_event_log_tag_sets + tag);
	int i, num_args, fmt = 0xFFFF;
	event_log_set_t *ts1;

	BCM_REFERENCE(unit);

	/* Size should be smaller than log block size. */
	ts1 = *(g_event_log_top->sets + (flag & EVENT_LOG_TAG_FLAG_SET_MASK));
	if ((ts1 == NULL) || (size > ts1->size)) {
		return;
	}

	num_args = (size + 3) / 4;

	/* max count=255 in event_log_hdr_t */
	if (num_args > EVENT_LOG_MAX_RECORD_PAYLOAD_SIZE) {
		return;
	}

	/* Stick in new format number if extended header is desired due to
	 * tag > 255
	 */
	if (tag > EVENT_LOG_TAG_MAX_LEGACY_FORMAT) {
		/* Indicate binary data indication by using format number 0x3FFE
		 * (top 14 bits of format number field) to avoid collision with
		 * the legacy value of 0xFFFF after shifting.
		 * Note that format number is a 16-bit word aligned pointer
		 * This means 2 least significant bits = 0
		 * Indicate presence of binary data using bit 1
		 * Extended header indication put later in
		 * the _EVENT_LOG_END macro
		 */
		fmt = (EVENT_LOG_EXT_HDR_BIN_FMT_NUM) |
			EVENT_LOG_EXT_HDR_BIN_DATA_IND;
	}

	if (flag & EVENT_LOG_TAG_FLAG_PRINT) {
		printf(EVENT_LOG_PRINT_PREFIX": %d 0x%x", tag, fmt);
		for (i = 0; i < num_args; i++) {
			printf(" %08x", *((const uint32*)buf + i));
		}
		printf("\n");
	}

	if (flag & EVENT_LOG_TAG_FLAG_LOG) {
		event_log_write_buffer(buf, ts1, tag, fmt, size);
	}
}

/*
 * Some applications using event log may keep on writing data. If these filled buffers are
 * not flushed, they may overwrite their own data due to buffer pointer wraparound. The following
 * API can provide maximum size one shot write that can be done in the next write after calling
 * this API.
 */
uint16
event_log_get_available_space(int set)
{
	int available_space;
	const event_log_block_t *cb;
	const event_log_set_t *ts;
	const uint32* cur_ptr;

	if ((g_event_log_top == NULL) || (g_event_log_top->sets == NULL) ||
		(set >= (int) g_event_log_top->num_sets)) {
		return 0;
	}

	ts = *(g_event_log_top->sets + set);

	if ((ts == NULL) || ((cb = ts->cur_block) == NULL)) {
		return 0;
	}

	/* Counter mismatch, the buffer is yet to be flushed. So return 0. */
	if (!event_log_is_preserve_active(set) &&
		((uint32)(cb->count - ts->logtrace_count) >= ts->blockcount)) {
		return 0;
	}

	/* The end_ptr points to the last word of an event log buffer. cur_ptr always points
	 * to the next empty word that needs to be written. The _EVENT_LOG_END_CHECK()
	 * checks if cur_ptr + (X number of words) >= end_ptr and makes a decision on moving to
	 * the next buffer. SO if this function give exactly X number of words as available space
	 * in current buffer, the check above may kick in and cause the current pointer to
	 * move to the buffer. In single buffer case, it will overwrite any counters that are
	 * already logged. To prevent this, this function returns smaller size
	 * so the caller of this funciton can decide what to do.
	 * the correct way would be to remove >= with > but doing that would cause
	 * 1K of ROM invalidation.
	 * if advertized size = X+1, and X words are to be written, cur_ptr would point to
	 * end_ptr after write is complete. The above macro will trigger a decision to move to
	 * next buffer.
	 * If advertized size = X and X words are to be written, cur_ptr would still point to
	 * end_ptr after write is complete. The above macro will still trigger a decision to
	 * move to next buffer.
	 * Advertize size smaller by 2 words to get past the above problem.
	 */
	available_space = cb->end_ptr - ts->cur_ptr - 1;

	/* Check if next block is free. logtrace points to the first log buffer ready
	 * for sending or being written to.
	 * Note: Assume all blocks in a log set are of the same size until a scheme to
	 * managing buffer sizes is properly decided.
	 */
	if ((cb->next_block != ts->logtrace_block) || event_log_is_preserve_active(set))
	{
		cb = cb->next_block;
		cur_ptr = &cb->event_logs;
		/* Next buffer is completely empty. The maximum size is the size of buffer. */
		available_space = (cb->end_ptr - cur_ptr - 1);
	}

	/*
	 * Take out space required for time sync. time sync size =
	 * EVENT_LOG_ENHANCED_TIMESTAMP_LEN words
	 */
	if (g_event_log_top->timestamp != ts->timestamp) {
		available_space -= EVENT_LOG_ENHANCED_TIMESTAMP_LEN;
	}

	/* The length field in event log record = 8 bits = 256 words.
	 * The length field = number of words ( 4 bytes each). If payload = 1024 bytes
	 * length = 256 words = 0 in the header. This is a problem.
	 * So valid length range = 1..255 words. 1 word is reserved for timestamp
	 * that brings valid range = 1..254 words. Note that min length of an event log
	 * record = 1 due to timestamp
	 * So 254 words of payload + 1 word for timestamp + 1 word for header = 256 words
	 * event log record size.
	 * length = 0 is not allowed.
	 */
	if (available_space >
		(int)(EVENT_LOG_MAX_RECORD_PAYLOAD_SIZE + EVENT_LOG_RECORD_HDR_LEN +
		EVENT_LOG_RECORD_TIMESTAMP_LEN)) {
		available_space = EVENT_LOG_MAX_RECORD_PAYLOAD_SIZE;
	} else {
		/* event log record header size = 2 words. This includes 4 bytes of timestamp */
		available_space -= (EVENT_LOG_RECORD_HDR_LEN + EVENT_LOG_RECORD_TIMESTAMP_LEN);
	}

	/* Convert words to number of bytes */
	return (uint16)((available_space < 0) ? 0 : (available_space << 2));
}

int
BCMRAMFN(event_log_force_flush_all)(void)
{
#ifdef PRESERVE_LOG
	return event_log_flush_multiple_sets(NULL, NUM_EVENT_LOG_SETS);
#else
	return BCME_OK;
#endif
}

/*
 * This function will be deprecated by event_log_flush_multiple_sets() to provide more flexibility
 */
int
BCMPOSTTRAPRAMFN(event_log_force_flush)(int set)
{
	const int *local_sets;
	uint16 num_sets;

	if (set == -1) {
		local_sets = NULL;
		num_sets = NUM_EVENT_LOG_SETS;
	} else if (set < (int) g_event_log_top->num_sets) {
		local_sets = &set;
		num_sets = 1;
	} else {
		return BCME_UNSUPPORTED;
	}

	return event_log_flush_multiple_sets(local_sets, num_sets);
}

/* Request to force flush a specific number of sets from 0 ( with sets == NULL) OR
 * request to force flush specified sets in sets argument.
 * Specificed number of sets can be 1 if only a specific set needs to be flushed
 */
int
BCMPOSTTRAPFN(event_log_flush_multiple_sets)(const int *sets, uint16 num_sets)
{
	int ret = BCME_OK;
	int i = 0, local_set;
	event_log_set_destination_t dest;

	/* Bail out if:
	 * event log top is not present OR
	 * there is a request to flush all sets but num_sets >= g_event_log_top->num_sets
	 */
	if (g_event_log_top == NULL ||
		((sets == NULL) && (num_sets > g_event_log_top->num_sets))) {
		return BCME_ERROR;
	}

	if (event_log_is_logtrace_suspended()) {
		/* Not permitted to send as log delivery scheme is suspended */
		return BCME_EPERM;
	}

	for (i = 0; i < num_sets; i++) {
		local_set = (sets) ? sets[i] : i;
		if (local_set >= 0 && local_set < (int) g_event_log_top->num_sets) {
			dest = event_log_set_destination_get(local_set);

			if (dest == SET_DESTINATION_LOCAL || dest == SET_DESTINATION_INVALID) {
				continue; /* Leave local sets untouched */
			}

			ret = event_log_flush_log_buffer(local_set);
			if (ret == BCME_OK && dest == SET_DESTINATION_NONE) {
				(void) event_log_set_destination_set(local_set,
					SET_DESTINATION_FORCE_FLUSH_TO_HOST);
				/* buffer is marked full now. Trigger its delivery
				 * Helpful when only preserve log sets have data to send
				 */
				LOGTRACE_TRIGGER();
			}
		} else {
			/* Break if invalid set is detected */
			return BCME_UNSUPPORTED;
		}
	}

	return ret;
}

/* Flush preserve log sets only + error log set + FSM set */
int
event_log_force_flush_preserve_all(void)
{
	const int sets[] = {EVENT_LOG_SET_STR_LOG_LVL_0, EVENT_LOG_SET_STR_LOG_LVL_1,
		EVENT_LOG_SET_STR_LOG_LVL_2, EVENT_LOG_SET_STR_LOG_LVL_3};
	return event_log_flush_multiple_sets(sets, ARRAYSIZE(sets));
}

int
event_log_get_iovar_handler(int set)
{
	int *local_set = NULL;
	uint16 num_sets;

	/* check special sets first */
	if (set >= (int) g_event_log_top->num_sets) {
		if ((set & EVENT_LOG_GET_IOV_CMD_MASK)) {
			switch (set & EVENT_LOG_GET_IOV_CMD_ID_MASK) {
				case EVENT_LOG_GET_IOV_CMD_ID_FORCE_FLUSH_PRSRV:
					return event_log_force_flush_preserve_all();
					break;

				case EVENT_LOG_GET_IOV_CMD_ID_FORCE_FLUSH_ALL:
					local_set = NULL;
					num_sets = g_event_log_top->num_sets;
					break;

				default:
					return BCME_UNSUPPORTED;
			}
		} else {
			return BCME_BADARG;
		}
	} else {
		local_set = &set;
		num_sets = 1;
	}
	return event_log_flush_multiple_sets(local_set, num_sets);
}

int
BCMPOSTTRAPFN(event_log_flush_log_buffer)(int set)
{
	int rc = BCME_OK;
	event_log_set_t *ts;

	if ((g_event_log_top == NULL) || (g_event_log_top->sets == NULL) ||
		(set >= (int) g_event_log_top->num_sets))
		return BCME_ERROR;

	ts = *(g_event_log_top->sets + set);
	if (ts == NULL) {
		return BCME_BADARG;
	}

	/* Make sure that the block is not empty.
	 * Currently flush non empty buffers only.
	 * In case of single buffer, it is possible that log buffer may get full and cur_ptr
	 * may wrap around and point to the beginning. That may give an impression
	 * that the buffer is empty. Sure it is empty for the condition below but
	 * the wrap around action should have trigerred logtrace to pick this buffer.
	 */
	if ((ts->cur_block != NULL) && (ts->cur_ptr != &(ts->cur_block->event_logs))) {
		/* send only filled bytes. do not append remaining space with 0's */
		if (event_log_send_partial_block_enabled(set)) {
			LOGTRACE_TRIGGER();
		} else {
			event_log_buffer_end_check(ts, EVENT_LOG_MAX_BLOCK_SIZE);
		}
	}
	else {
		/* Corner case: there are full buffers but current buffer cannot be flushed due
		 * to above condition
		 */
		if ((ts->blockcount > 1) && (ts->logtrace_count != ts->blockfill_count - 1)) {
			LOGTRACE_TRIGGER();
		} else {
			/* Block cannot be flushed as it is not ready due to conditions above */
			rc = BCME_NOTREADY;
		}
	}

	/* return status to the caller */
	return rc;
}

static bool
BCMPOSTTRAPFN(event_log_is_set_configured)(int set_num)
{
	const event_log_set_t *ts;

	if ((g_event_log_top == NULL) || (g_event_log_top->sets == NULL) ||
	    (set_num >= (int) g_event_log_top->num_sets)) {
		return FALSE;
	}

	/* See if this set has been initialized and has blocks */
	ts = *(g_event_log_top->sets + set_num);
	if ((ts == NULL) || (ts->first_block == NULL)) {
		return FALSE;
	}

	return TRUE;
}

/* Returns percentage of available space across all blocks. If only one block present in set,
 * it will return  0.
 */
uint
event_log_get_percentage_available_space(uint set)
{
	uint free_block_size, block_size, cur_block_size, perc_block_size;
	const event_log_block_t *cb;
	const event_log_set_t *ts;

	ASSERT(g_event_log_top->sets);

	if (set >= event_log_get_maxsets())
		return 0;
	ts = *(g_event_log_top->sets + set);

	if ((ts == NULL) || ((cb = ts->cur_block) == NULL) || ts->blockcount <= 1)
		return 0;

	block_size = (uint)(cb->end_ptr - &cb->event_logs) << 2;

	/* less than one block size bytes are free. */
	if ((cur_block_size = event_log_get_available_space(set)) < block_size &&
		(cb->next_block == ts->logtrace_block)) {
		return 0;
	}

	/* More than one block is present for the set and free space available is minimum one blk */
	free_block_size = (ts->blockcount - (cb->count - ts->logtrace_block->count + 1)) *
		block_size + cur_block_size;

	perc_block_size = (free_block_size * 100) / (ts->blockcount * block_size);
	return perc_block_size;
}

int
event_log_free_blocks_get(int set)
{
	const event_log_block_t *cb;
	const event_log_set_t *ts;

	if ((g_event_log_top == NULL) || (g_event_log_top->sets == NULL) ||
		(set >= (int) g_event_log_top->num_sets))
		return 0;

	ts = *(g_event_log_top->sets + set);

	if ((ts == NULL) || ((cb = ts->cur_block) == NULL))
		return 0;

	/* Block is partially filled. Then there is no completely
	 * empty block available.
	 */
	if ((ts != NULL) && ((cb = ts->cur_block) != NULL) &&
		(ts->cur_ptr != &cb->event_logs)) {
		return 0;
	}

	/* Counter mismatch, the buffer is yet to be flushed. So return 0. */
	/* Logtrace count is lagging more than available number of blocks
	 * associated with this set => no buffer has been taken out yet.
	 * So return 0.
	 */

	return ((uint32)(cb->count - ts->logtrace_count) >= ts->blockcount) ? 0 :
		(ts->blockcount - (cb->count - ts->logtrace_count));
}

/* Returns whether the set is of preserve type or not */
bool
event_log_is_preserve_active(uint set)
{
	event_log_set_t **setpp;
	bool ret = FALSE;
	if ((g_event_log_top == NULL) ||
	    (set >= g_event_log_top->num_sets) ||
	    (g_event_log_top->sets == NULL)) {
		ret = FALSE;
	} else {
		/* See if the set has already been initialized */
		setpp = g_event_log_top->sets + set;
		if (*setpp != NULL) {
			uint8 type;
			if (event_log_set_type(set, &type, TRUE) == BCME_OK) {
				ret = (type == EVENT_LOG_SET_TYPE_PRSRV)? TRUE: FALSE;
			}
		}
	}
	return ret;
}

#ifdef EVENTLOG_D3_PRESERVE
void
event_log_d3_preserve_active_set(osl_t *osh, int set, bool active)
{
	event_log_set_t **setpp;
	if (!((g_event_log_top == NULL) ||
	    (set >= ((int) g_event_log_top->num_sets)) ||
	    (g_event_log_top->sets == NULL))) {
		/* See if the set has already been initialized */
		setpp = g_event_log_top->sets + set;
		if (*setpp != NULL) {
			uint8 type;
			if (active) {
				type = EVENT_LOG_SET_TYPE_PRSRV;
				if (event_log_set_type(set, &type, FALSE) != BCME_OK) {
					OSL_SYS_HALT();
				}
				(*setpp)->flags &= ~(EVENT_LOG_SET_SHRINK_ACTIVE);
				/* Add memory for the set now */
				event_log_preserve_set_expand(osh, set,
					EVENT_LOG_PRESERVE_EXPAND_SIZE);
			} else {
				uint32 used_size = 0u;
				event_log_set_t *ts = *setpp;
				type = EVENT_LOG_SET_TYPE_DEFAULT;
				if (event_log_set_type(set, &type, FALSE) != BCME_OK) {
					OSL_SYS_HALT();
				}
				(*setpp)->flags |= EVENT_LOG_SET_SHRINK_ACTIVE;
				used_size = event_log_get_used_space(set, FALSE);
				if (used_size > 0u) {
					/* Send packets to host */
					event_log_buffer_end_check(ts, EVENT_LOG_MAX_BLOCK_SIZE);
				}
				/* Release extra added memory from heap */
				event_log_preserve_set_shrink(osh, set);
			}
		}
	}
}

void
event_log_d3_prsv_set_all(osl_t *osh, bool active)
{
	uint i;

	const event_log_set_t *ts;
	for (i = 0; i < NUM_EVENT_LOG_SETS; i++) {
		if (event_log_is_set_configured(i) == FALSE) {
			continue;
		}
		ts = *(g_event_log_top->sets + i);
		if ((ts->flags & EVENT_LOG_SET_D3PRSV) == 0) {
			continue;
		}
		/* flush regardless watermark or period */
		event_log_d3_preserve_active_set(osh, i, active);
	}
}

/*
 * Event log set expand for preserved log
 * Currently this removes all existing logs.
 * This need to be modified.
 */
static int
event_log_preserve_set_expand(osl_t *osh, int set_num, int blocks)
{
	/* Add a event_log block before the first one */
	event_log_set_t *ts;
	event_log_block_t *tb;
	int err = 0;

	if ((g_event_log_top == NULL) ||
	    (set_num >= ((int) g_event_log_top->num_sets)) ||
	    (g_event_log_top->sets == NULL)) {
		return -1;
	}

	ts = *(g_event_log_top->sets + set_num);
	if (ts == NULL) {
		return -1;
	}

	/* Allocate multiple blocks if greater than max blocksize */
	while (blocks > ts->num_preserve_blocks) {
		uint16 this_size = ts->size;

		/* Allocate and the clear the block + logs in one chunk */
		/* tb = rte_freelist_mgr_alloc(sizeof(event_log_block_t) + this_size, 0, 1); */
		tb = hnd_pktpool_freelist_alloc(sizeof(event_log_block_t) +
			this_size, 0, POOL_HEAP_FLAG_D3);
		if (tb == NULL) {
			printf("Error in free list manager alloc\n");
			err = -1;
			break;
		}
		EVENT_LOG_BLOCK_OR_FLAG(tb, EVENT_LOG_PRESERVE_BLOCK);
		/* Set the end ptr saving one slot for the end count */
		tb->end_ptr = (&tb->event_logs) + (this_size >> 2) - 1;
		tb->pktlen = (uint32) tb->end_ptr - (uint32) &tb->pktlen;

		/* This becomes the last block */
		if (ts->first_block == NULL) {
			/* This is the first one */
			ts->first_block = tb;
			tb->next_block = tb;
			EVENT_LOG_BLOCK_SET_PREV_BLOCK(tb, tb);
			ts->last_block = tb;
		} else {
			EVENT_LOG_BLOCK_SET_PREV_BLOCK(ts->first_block, tb);
			ts->last_block->next_block = tb;
			tb->next_block = ts->first_block;
			EVENT_LOG_BLOCK_SET_PREV_BLOCK(tb, ts->last_block);
			ts->last_block = tb;
		}

		ts->blockcount++;
		ts->num_preserve_blocks++;
	}

	event_log_set_reset(ts);

	return err;
}

static void
event_log_preserve_set_lb_remove(osl_t *osh, event_log_set_t *ts, event_log_block_t *lb)
{
	EVENT_LOG_BLOCK_GET_PREV_BLOCK(lb)->next_block = lb->next_block;
	EVENT_LOG_BLOCK_SET_PREV_BLOCK(lb->next_block, lb->prev_block);

	if (lb == ts->last_block) {
		ts->last_block = EVENT_LOG_BLOCK_GET_PREV_BLOCK(lb);
	}

	if (lb == ts->first_block) {
		ts->first_block = lb->next_block;
	}

	ts->blockcount--;
	ts->num_preserve_blocks--;

	if (!ts->blockcount) {
		ts->cur_block = NULL;
		ts->last_block = NULL;
		ts->first_block = NULL;
		ts->cur_ptr = NULL;
		ts->cur_uint8_ptr = NULL;
	} else if (lb == ts->cur_block) {
		ts->cur_block = ts->logtrace_block = lb->next_block;
		ts->cur_block->count = lb->count;
		ts->cur_ptr = &ts->cur_block->event_logs;
		ts->cur_uint8_ptr = (_EL_UINT8_PTR)ts->cur_ptr;
	}

	if (ts->num_preserve_blocks == 0) {
		/* Reset the active flag if no preserve blocks are present */
		ts->flags &= ~(EVENT_LOG_SET_SHRINK_ACTIVE);
	}

	/* Free the buffer */
	MFREE(osh, lb, sizeof(event_log_block_t) + ts->size);
}

int
event_log_preserve_set_shrink(osl_t *osh, int set_num)
{
	event_log_set_t *ts;
	event_log_block_t *lb;

	if ((g_event_log_top == NULL) ||
	    (set_num >= ((int) g_event_log_top->num_sets))) {
		return -1;
	}

	ts = *(g_event_log_top->sets + set_num);
	if (ts == NULL) {
		return -1;
	}

	if (ts->num_preserve_blocks == 0)
		return 0;

	/* If wrap around not happened */
	if (ts->logtrace_count == ts->logtrace_block->count) {
		lb = ts->cur_block->next_block;
		while (lb != ts->logtrace_block) {
			event_log_block_t *lb_next = lb->next_block;

			if (EVENT_LOG_BLOCK_GET_FLAG(lb) & EVENT_LOG_PRESERVE_BLOCK) {
				event_log_preserve_set_lb_remove(osh, ts, lb);
			}
			lb = lb_next;
		}
		if ((ts->cur_block == ts->logtrace_block) &&
			(ts->cur_ptr == &ts->cur_block->event_logs) &&
			(EVENT_LOG_BLOCK_GET_FLAG(lb) & EVENT_LOG_PRESERVE_BLOCK)) {
			lb = ts->cur_block;
			event_log_preserve_set_lb_remove(osh, ts, lb);
		}
	}
	return 0;

}

/* return accurate used size in byte unit */
uint32
event_log_get_used_space(int set, bool percentage)
{
	event_log_block_t *cb;
	event_log_set_t *ts;
	uint32 used_size = EVENT_LOG_SET_SIZE_INVALID;
	uint32 tot_size = EVENT_LOG_SET_SIZE_INVALID;
	uint32 used_blk_cnt;
	uint32 cur_blk_available;

	ASSERT(g_event_log_top->sets);

	if ((uint32)set >= NUM_EVENT_LOG_SETS)
		goto formatting;
	ts = *(g_event_log_top->sets + set);

	if ((ts == NULL) || ((cb = ts->cur_block) == NULL) || ts->blockcount <= 1u)
		goto formatting;
	tot_size = ts->size * ts->blockcount;

	/* wrap around means that used 100% */
	if (cb->count >= ts->logtrace_count + ts->blockcount) {
		used_size = tot_size;
		goto formatting;
	}

	used_blk_cnt = cb->count - ts->logtrace_block->count;

	/* unit = word */
	cur_blk_available = (uint32)(cb->end_ptr - ts->cur_ptr +1);

	used_size = used_blk_cnt * ts->size + ts->size
		- (cur_blk_available << 2u);

formatting:
	if (percentage) {
		if (used_size == EVENT_LOG_SET_SIZE_INVALID) {
			return 100u;
		} else {
			return (used_size * 100u) / tot_size;
		}
	}
	return used_size;
}

#endif /* EVENTLOG_D3_PRESERVE */

#if defined(EVENTLOG_PRSV_PERIODIC)
void
event_log_prsv_periodic_wd_trigger(osl_t *osh)
{
	uint i;
	event_log_set_t *ts;
	uint32 time_since_rpt;
	uint32 now;
	for (i = 0; i < NUM_EVENT_LOG_SETS; i++) {
		if (event_log_is_set_configured(i) == FALSE) {
			continue;
		}
		ts = *(g_event_log_top->sets + i);
		if ((ts->flags & EVENT_LOG_SET_PERIODIC) == 0) {
			continue;
		}
#if defined(EVENTLOG_D3_PRESERVE)
		if (D3_PRESERVE_ENAB() &&
			(ts->flags & EVENT_LOG_SET_D3PRSV) != 0 &&
			event_log_is_preserve_active(i)) {
			continue;
		}
#endif /* EVENTLOG_D3_PRESERVE */

		now = OSL_SYSUPTIME();
		time_since_rpt = now - ts->last_rpt_ts;
		/* flush if time elapsed longer than period & watermark reached */
		if (time_since_rpt < ts->period) {
			continue;
		}
		event_log_force_flush(i);
		ts->last_rpt_ts = now;
	}
}
#endif /* EVENTLOG_PRSV_PERIODIC */

static int
BCMPOSTTRAPFN(event_log_flush_on_tag)(const int tag)
{
	if (g_event_log_tag_sets_ext) {
		uint8 flag_ext = *(g_event_log_tag_sets_ext + tag);
		if (flag_ext != EVENT_LOG_TAG_FLUSH_NONE) {
			int set;

			switch (flag_ext & ~EVENT_LOG_TAG_FLUSH_MASK) {

			case EVENT_LOG_TAG_FLUSH_ALL:
				set = -1;
				break;

			case EVENT_LOG_TAG_FLUSH_SETNUM:
				set = flag_ext & EVENT_LOG_TAG_FLUSH_MASK;
				break;
			default:
				return BCME_UNSUPPORTED;
			}

			return event_log_force_flush(set);
		}
	}
	return BCME_UNSUPPORTED;
}

/* Get number of blocks associated with a particular set */
int
BCMPOSTTRAPFN(event_log_num_blocks_get)(int set, uint32 *num_blocks)
{
	int rc = BCME_OK;
	const event_log_set_t *ts;

	if (event_log_is_set_configured(set) == FALSE) {
		rc = BCME_NOTFOUND;
		goto fail;
	}

	/* validity of this set is already confirmed in above function. no
	 * need to repeat validation here.
	 */
	ts = g_event_log_top->sets[set];
	*num_blocks = ts->blockcount;
fail:
	return rc;
}

/* This function should be called from external dump/log routines
 * this function will not do set validation. It is assumed that set is
 * already validated prior to this call.
 */
/* A log set contains multiple log blocks. A caller of this function
 * first passes *buf = NULL to get the first buffer. For subsequent buffers,
 * caller simply passes in last returned value in *buf to get the next buffer
 * In the SMD case, SMD loops over number of blocks in a log set calling the
 * function below in each iteration to retrieve a log block
 * that can be written to host memory.
 */
int
BCMPOSTTRAPFN(event_log_block_get)(int set, uint32 **buf, uint16 *len)
{
	int rc = BCME_OK;
	const event_log_set_t *ts;
	_EL_BLOCK_PTR cur_ptr = NULL;

	ts = g_event_log_top->sets[set];
	if (*buf == NULL) {
		/* Get the first block */
		*buf = (uint32 *) ts->first_block;
	} else {
		cur_ptr = (_EL_BLOCK_PTR) *buf;
		*buf = (uint32 *) cur_ptr->next_block;
	}
	/* Size of a log block including its control structure */
	*len = sizeof(event_log_block_t) + ts->size;

	return rc;
}

/**
 * @brief Get the cur_block pointer of the specific set
 *
 * @param[in] set The set number
 *
 * @return The pointer of current block of the specific set
 */
event_log_block_t *
event_log_block_get_cur(int set)
{
	ASSERT(set < (int)NUM_EVENT_LOG_SETS);

	return g_event_log_top->sets[set]->cur_block;
}

/**
 * @brief Callback API of new block posted event for shadow sets.
 *
 * Check if any new blocks have been posted to the specific shadow set. Advance the current
 * block pointer and update correspoinding context to the end of newly posted blocks if there
 * is any.
 *
 * @param[in] set Shadow set number
 */
void
event_log_shadow_set_post(int set)
{
	event_log_set_t *ts;
	event_log_block_t *cb;

	ASSERT(set < (int)NUM_EVENT_LOG_SETS);
	ts = *(g_event_log_top->sets + set);
	cb = ts->cur_block;

	/* If no new block posted, cb->count should be less thatn blockfill_count - 1 */
	if (cb->count < ts->blockfill_count - 1) {
		goto done;
	}

	/* The count in event_log_block_t of shadow sets is updated by producer.
	 * A smaller cur_block->cnt than blockfill_count -1 means there is no new block
	 */
	while (cb->count >= ts->blockfill_count - 1) {
		/* The updated cur_block->count should only be (blockfill_count - 1) or
		 * ((blockfill_count - 1) + n * block_count) for wrapped around case
		 */
		if ((cb->count + 1 < ts->blockfill_count) ||
				((cb->count + 1 - ts->blockfill_count) % ts->blockcount)) {
			OSL_SYS_HALT();
		}

		/* Advance to next block */
		ts->blockfill_count = cb->count + 2;
		cb = cb->next_block;
		ts->cur_block = cb;
		ts->cur_ptr = &cb->event_logs;
		ts->cur_uint8_ptr = (_EL_UINT8_PTR)ts->cur_ptr;
	}

	/* Trigger to see to send to host */
	if (ts->destination != SET_DESTINATION_NONE) {
		LOGTRACE_TRIGGER();
	}

done:
	return;
}

/* API to get the watermark. Tunable might change based on the chip/feature enabled */
static uint
BCMRAMFN(event_log_set_watermark_get)(int set_num)
{
	return ECOUNTERS_DELAYED_FLUSH_PERCENTAGE;
}

/* API checks if the filled content in the buffer has reached the watermark */
bool
event_log_set_watermark_reached(int set_num)
{
	if (!event_log_is_set_configured(set_num)) {
		return TRUE;
	}

	if (event_log_set_destination_get(set_num) != SET_DESTINATION_FLUSH_ON_WATERMARK) {
		return TRUE;
	}

	if (event_log_get_percentage_available_space(set_num) <
		event_log_set_watermark_get(set_num)) {
		return TRUE;
	}
	return FALSE;
}

int
event_log_set_is_valid(int set)
{
	return (g_event_log_top && (set < ((int) g_event_log_top->num_sets))) ? BCME_OK :
		BCME_RANGE;
}

int
BCMPOSTTRAPFN(event_log_get_num_sets)(void)
{
	return g_event_log_top ? g_event_log_top->num_sets : 0;
}

uint32
event_log_get_maxsets(void)
{
	return NUM_EVENT_LOG_SETS;
}

#ifdef EVENT_LOG_RATE_HC
static void
event_log_health_check(int set)
{
	event_log_set_t *ts;
	ts = g_event_log_top->sets[set];

	if (ts != NULL && ts->flags & EVENT_LOG_SET_CHECK_LOG_RATE &&
		(g_event_log_top->rate_hc != 0)) {
		uint32 cur_time = OSL_SYSUPTIME();
		if ((cur_time - g_event_log_top->hc_timestamp) >= EVENT_LOG_RATE_HC_TIMEOUT) {
			g_event_log_top->log_count = 1;
			g_event_log_top->hc_timestamp = cur_time;
		} else {
			g_event_log_top->log_count++;
			if (g_event_log_top->log_count >= g_event_log_top->rate_hc) {
				OSL_SYS_HALT();
			}
		}
	}
}

int
event_log_enable_hc_for_set(int set_num, bool enable)
{
	event_log_set_t *ts;
	int ret = BCME_OK;

	/* Check whether event_log and the set is initilized */
	if ((g_event_log_top == NULL) || (g_event_log_top->sets == NULL) ||
	    (set_num >= (int) g_event_log_top->num_sets)) {
		ret = BCME_NOTREADY;
	} else {
		ts = g_event_log_top->sets[set_num];
		if (ts != NULL) {
			/* Update the flag and current time */
			if (enable) {
				ts->flags |= EVENT_LOG_SET_CHECK_LOG_RATE;
			} else {
				ts->flags &= ~EVENT_LOG_SET_CHECK_LOG_RATE;
			}
		} else {
			ret = BCME_BADARG;
		}
	}
	return ret;
}

void
event_log_set_hc_rate(uint16 num_prints)
{
	g_event_log_top->rate_hc = num_prints;
	g_event_log_top->log_count = 0;
	g_event_log_top->hc_timestamp = OSL_SYSUPTIME();
}

uint16
event_log_get_hc_rate(void)
{
	return g_event_log_top->rate_hc;
}
#endif /* EVENT_LOG_RATE_HC */

/* Given a log buffer, return to which set it belongs to */
int
event_log_get_set_for_buffer(const void *buf)
{
	int set;
	/* buf points to pktlen field in event_log_block_t structure */
	const uint32 *extra_hdr_info = (const uint32 *)((const uint8 *)buf +
		EVENT_LOG_BUF_EXTRA_HDR_INFO_REL_PKTLEN_OFFSET);

	set = (int) (*extra_hdr_info & EVENT_LOG_SETID_MASK);

	return (event_log_is_set_configured(set) == FALSE) ? BCME_NOTFOUND : set;
}

int
event_log_enable_hostmem_access(bool hostmem_access_enabled)
{
	if (g_event_log_top == NULL) {
		return BCME_ERROR;
	}
	g_event_log_top->hostmem_access_enabled = hostmem_access_enabled;
	return event_log_update_log_delivery_state();
}

/* This function is called when WLC_E_TRACE is enabled/disabled. If logtrcae needs to be suspended
 * programatically, then caller should disable WLC_E_TRACE and then call this function
 */
int
event_log_enable_event_trace(bool event_trace_enabled)
{
	if (g_event_log_top == NULL) {
		return BCME_ERROR;
	}

	g_event_log_top->event_trace_enabled = event_trace_enabled;
	return event_log_update_log_delivery_state();
}

/* Check if logtrace can be suspended/started depending on states of
 * g_event_log_top->hostmem_access_enabled
 * g_event_log_top->event_trace_enabled
 */
static int
event_log_update_log_delivery_state(void)
{
	if (event_log_is_logtrace_suspended() == FALSE) {
		event_log_state_change_notify(TRUE);
		/* Send any preserve logs we have so far */
		EVENT_LOG_FORCE_FLUSH_PRSRV_LOG_ALL();
	} else {
		event_log_state_change_notify(FALSE);
	}

	return BCME_OK;
}

static bool
BCMPOSTTRAPFN(event_log_is_logtrace_suspended)(void)
{
	return !(g_event_log_top->event_trace_enabled && g_event_log_top->hostmem_access_enabled);
}

#if defined(EVENTLOG_PTM_TIMESTAMP)
static uint32
BCMPOSTTRAPFN(event_log_record_ptm_time_calc)(void)
{
	/* raw ptm timestamping in 256ns time units */
	return (uint32)(g_event_log_top->cur_log_write_ptm_time >> 8u);
}

/* Check if a ETS PTM message needs to be inserted */
static bool
BCMPOSTTRAPFN(event_log_check_ptm_ets_insert)(uint64 *ptm_time, event_log_set_t* const ts)
{
	uint64 result;
	uint32 msb_result;

	result = *ptm_time - ts->ets_write_ptm_time;
	msb_result = (uint32) (result >> 32u);
	/* IF delta time > 0x80 0000 0000 i.e. 549,755,813,888 ns => 549.755s, then insert
	 * ETS message.
	 */
	return (msb_result >= 0x80u) ? TRUE : FALSE;
}
#endif /* defined(EVENTLOG_PTM_TIMESTAMP) */

int event_log_dump(void *ctx, struct bcmstrbuf *b)
{
	event_log_set_t **setpp;
	uint8 set;

	bcm_bprintf(b, "\n  eventLog dump starts \n");
	if ((g_event_log_top == NULL) || (g_event_log_top->sets == NULL)) {
		return BCME_ERROR;
	};

	bcm_bprintf(b, "\n eventLog num_sets:%d logstrs_size:%d log_count:%d ",
			g_event_log_top->num_sets, g_event_log_top->logstrs_size,
			g_event_log_top->log_count);
	bcm_bprintf(b, "suspended:%d \n", event_log_is_logtrace_suspended());

	for (set = 0; set < NUM_EVENT_LOG_SETS; set++)
	{
		setpp = g_event_log_top->sets + set;
		if (*setpp != NULL) {
			bcm_bprintf(b, "\n set:%d size:%d desnt:%d sub_desnt:%d block_count:%d"
					"cur_ptr:%p flags:0x%x", set, (*setpp)->size,
					(*setpp)->destination, (*setpp)->sub_destination,
					(*setpp)->blockcount, (*setpp)->cur_ptr, (*setpp)->flags);
			event_log_block_t* cb = (*setpp)->cur_block;
			if (cb != NULL) {
				bcm_bprintf(b, "remain:%d\n", ((cb->end_ptr - (*setpp)->cur_ptr)));
			}
		}
	}
	return BCME_OK;
}
#endif /* EVENT_LOG_NIC */
#endif /* EVENT_LOG_COMPILE */
