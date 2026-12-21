/*
 * Trace messages sent over HBUS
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
#include <bcmendian.h>
#include <bcmutils.h>
#include <msgtrace.h>
#include <event_log.h>
#include <rte.h>
#include <bcm_timers.h>
#include <rte_dev.h>
#include <dngl_logtrace.h>
#include <dngl_bus.h>
#include <dngl_dbg.h>

#if defined(ETD)
#include <etd.h>
#endif

#if defined(EVENT_LOG_COMPILE) && defined(LOGTRACE_PCIE)
#include <dngl_init.h>
#include <bcmmsgbuf.h>
#endif

/* Retry timeout value to handle the retry of lost message */
#define RETRY_TIMEOUT_VALUE	500

/* Send timeout value to trigger immmediately the sending by leaving the context of caller */
#define SEND_TIMEOUT_VALUE	0

#if defined(ETD) && !defined(ETD_DISABLED) && defined(EVENTLOG_BUF_PUSHTOHOST)
static uint8 *logtrace_etrap_data(void *arg, trap_t *tr, uint8 *dst, uint *dst_maxlen);
#endif

/* Definition of trace buffer for sending trace over host bus */
typedef struct logtrace {
	uint32	seqnum;			/* Sequence number of event sent */
	bcm_timer_t *timer;		/* Timer used to trigger the sending  of trace buffer and
					 * used to handle the retry of lost event
					 */
	bool	pending;		/* Msg sent but not ackd */
	bool	event_trace_enabled;	/* EVENT_TRACE enabled/disabled flag */
	uint8  padding;		/* for futute purpose */
	logtrace_sendup_trace_fn_t func_send; /* Function pointer to send trace event */
	void	*ctx;			/* ctx : Context used to send trace event */
	uint8	*last_trace;		/* Pointer to last trace sent */
	osl_t	*osh;
	pktpool_t *evtlog_pool;		/* pool to send eventlog to host. */
} logtrace_t;

#if defined(EVT_LOG_PKTPOOL) && defined(LOGTRACE_PCIE)
static void logtrace_evtpool_avail_callback(struct pktpool *pool, void *ctxt);
#endif /* EVT_LOG_PKTPOOL */

/* Anytime, if more than 20K heap is available, use heap also to send eventlog messages. */
#define LOGTRACE_EVENT_HEAP_THRESHOLD	(1024 * 20)

/* Anytime, if pktidavail is more than 16 + poolheap, use heap also to send eventlog messages. */
#define LOGTRACE_MIN_PKTID_COUNT	(16u + PKTPOOLHEAPCOUNT())

static logtrace_t *logtrace = NULL;

static void
logtrace_start(void *ctx, bool start)
{
	if (!logtrace || logtrace->event_trace_enabled == start) {
		goto exit;
	}
	if (start == TRUE) {
		logtrace->event_trace_enabled = TRUE;
	} else {
		timer_stop(logtrace->timer);
		logtrace->event_trace_enabled = FALSE;
	}
exit:
	return;
}

int logtrace_sent_call = 0;
int sent_call_cancel = 0;

static void logtrace_trigger(void *ctx);

/* Called when the trace has been sent over the HBUS. */
int
logtrace_sent(void)
{
	if (!logtrace)
		return 0;
	logtrace_sent_call++;
	if (timer_stop(logtrace->timer)) {
		sent_call_cancel++;
	}

	/* Clear indicators */
	logtrace->pending = FALSE;

	if (!logtrace->event_trace_enabled) {
		return 0;
	}

	/* Trigger again to see if thre is more to send */
	logtrace_trigger(logtrace);

	return 1;
}

static void
logtrace_trigger(void *ctx)
{
	logtrace_t *l_logtrace = (logtrace_t *)ctx;

	if (l_logtrace->event_trace_enabled) {
		/* Restart timer if the message is lost due to lack of resources */
		timer_start_ms_if_inactive(l_logtrace->timer, SEND_TIMEOUT_VALUE, FALSE);
	}
}

#ifdef EVT_LOG_PKTPOOL

static void
logtrace_evtpool_avail_callback(struct pktpool *pool, void *ctxt)
{
	BCM_REFERENCE(pool);
	logtrace_trigger((logtrace_t *)ctxt);
	pktpool_emptycb_disable(pool, TRUE);
}
#endif /* #ifdef EVT_LOG_PKTPOOL */

#ifdef EVENT_LOG_COMPILE
#if !defined(LOGTRACE_PCIE)
static void
logtrace_timeout(bcm_timer_t *t)
{
	int set_num;
	void *trace = NULL;
	msgtrace_hdr_t hdr;

	if (!logtrace)
		return;

	if (!logtrace->event_trace_enabled) {
		return;
	}

	/* Look for a set with something to send. */
	for (set_num = 0; set_num < event_log_get_num_sets(); set_num++) {
		int set_destination = event_log_set_destination_get(set_num);
		uint32 logtrace_buf_count = 0;
		uint32 max_logtrace_buf_count = event_log_logtrace_max_buf_count(set_num);

		/* Only looking for destination "HOST" log sets. */
		if (set_destination == SET_DESTINATION_NONE ||
			set_destination == SET_DESTINATION_LOCAL ||
			!event_log_set_watermark_reached(set_num)) {
			continue;
		}

		/* if TAF dump trigger, pause TAF until sending stored data to avoid overwrites */
		if ((set_destination == SET_DESTINATION_FORCE_FLUSH_TO_HOST) &&
			(set_num == EVENT_LOG_SET_TAF_LOGGING)) {
			event_log_tag_pause(EVENT_LOG_TAG_TAF_LOG, 0);
		}

		while ((logtrace_buf_count < max_logtrace_buf_count) &&
			(trace = event_log_next_logtrace(set_num)) != NULL) {
			/* Fill the trace header */
			uint16 len	= *((uint16 *) trace);

			logtrace->seqnum++;

			hdr.version	= MSGTRACE_VERSION;
			hdr.trace_type	= MSGTRACE_HDR_TYPE_LOG;
			hdr.len		= hton16(len);
			hdr.seqnum	= hton32(logtrace->seqnum);

			/* Just to make debugging/skipping these unused fields easier */
			hdr.discarded_bytes = 0xffffffff;
			hdr.discarded_printf = 0xffffffff;

			logtrace_buf_count++;

			/* Just before sending lbuf to bus device, check if the set is as expected
			 * if not, trap.
			 */
			if (event_log_get_set_for_buffer(trace) != set_num) {
				OSL_SYS_HALT();
			}

			logtrace->func_send(logtrace->ctx,
				(uint8*)&hdr, sizeof(msgtrace_hdr_t),
				trace, len);
		}

		if ((set_destination == SET_DESTINATION_FORCE_FLUSH_TO_HOST) &&
			(set_num == EVENT_LOG_SET_TAF_LOGGING)) {
			event_log_tag_resume(EVENT_LOG_TAG_TAF_LOG, 0);
		}

		/*
		 * If all the existing blocks are send make trace to NULL
		 * This is to handle the case where log is added by logtrace
		 * send functions in pcie layer
		 */
		if (logtrace_buf_count >= max_logtrace_buf_count) {
			trace = NULL;
		}

		/* If more to send and bailout maybe due to no memory, don't set it back to NONE. */
		if (trace == NULL &&
			set_destination == SET_DESTINATION_FORCE_FLUSH_TO_HOST) {
			event_log_set_destination_set(set_num, SET_DESTINATION_NONE);
		}
	}
}
#else /* !LOGTRACE_PCIE */
#if !defined(BCMPCIEDEV_ENABLED)
#if !defined(ATE_BUILD)
#error "LOGTRACE_PCIE in non PCIE target"
#endif
#endif /* ATE_BUILD */

typedef struct log_trace_hdr {
	uint32			version; /* info buffer version */
	info_buf_payload_hdr_t	payload_hdr; /* info buffer payload & length */
	msgtrace_hdr_t		hdr; /* trace header */
} log_trace_hdr_t;

static void
logtrace_txpkt(void *lb)
{
	if (bus_dev->ops->xmit(NULL, bus_dev, lb) != 0) {
		lb_free(lb);
	}
}

static int
BCMRAMFN(logtrace_event_pkt_avail)(void)
{
	if ((logtrace->evtlog_pool && pktpool_avail(logtrace->evtlog_pool)) ||
			((OSL_MEM_AVAIL() >= LOGTRACE_EVENT_HEAP_THRESHOLD) &&
			(PKTIDAVAIL() > LOGTRACE_MIN_PKTID_COUNT))) {
		return TRUE;
	}
	/* No memory to send eventlog. */
	return FALSE;
}

static void
logtrace_timeout(bcm_timer_t *t)
{
	int set_num;
	void *trace = NULL;

	if (!logtrace)
		return;

	if (!logtrace->event_trace_enabled) {
		return;
	}

	/* Look for a set with something to send. */
	for (set_num = 0; set_num < event_log_get_num_sets(); set_num++) {
		int set_destination = event_log_set_destination_get(set_num);
		uint32 logtrace_buf_count = 0;
		uint32 max_logtrace_buf_count = event_log_logtrace_max_buf_count(set_num);

		/* Only looking for destination "HOST" log sets. */
		if (set_destination == SET_DESTINATION_NONE ||
			set_destination == SET_DESTINATION_LOCAL ||
			!event_log_set_watermark_reached(set_num)) {
			continue;
		}

		while (logtrace_event_pkt_avail() &&
			(logtrace_buf_count < max_logtrace_buf_count) &&
			(trace = event_log_next_logtrace(set_num)) != NULL) {
			uint16 trace_len;
			void *p;
			log_trace_hdr_t *databuf;
			struct lbuf *lb;
			uint32 pktlen;

			logtrace_buf_count++;

			logtrace->seqnum++;

			trace_len = *((uint16 *)trace);
			/* cmn_msg_hdr_t + log_trace_hdr_t + trace_len + cmn_msg_hdr_t */
			pktlen = (2u * sizeof(cmn_msg_hdr_t)) + sizeof(log_trace_hdr_t) + trace_len;

			ASSERT(trace_len >= EVENT_LOG_BLOCK_LEN);

			/* If special pool is present for eventlog, use it. */
			if (logtrace->evtlog_pool != NULL) {

				/* tracelen should never go beyond MAX_BLOCK_SIZE. Handle error. */
				if (trace_len > (EVENT_LOG_MAX_BLOCK_SIZE + sizeof(uint32))) {
					dbg("Dropping event of tracelen %d\n", trace_len);
					continue;
				}
				/* Always try to use from pool first. */
				if ((p = pktpool_get(logtrace->evtlog_pool)) == NULL) {

					/* No pkts in pool, get it from heap */
					if ((p = PKTGET(logtrace->osh, pktlen, FALSE)) == NULL) {
						return;
					}
				}
			} else {
				if ((p = PKTGET(logtrace->osh, pktlen, FALSE)) == NULL) {
					return;
				}
			}

			/* set sub destination in pkttag */
			((uint8 *)PKTTAG(p))[0] =
				(uint8)event_log_set_sub_destination_get(set_num);

			PKTPULL(logtrace->osh, p, sizeof(cmn_msg_hdr_t));

			databuf = (log_trace_hdr_t *)PKTDATA(logtrace->osh, p);

			/* Fill info buffer version */
			databuf->version = PCIE_INFOBUF_V1;

			/* Fill info buffer payload type and length */
			databuf->payload_hdr.type = PCIE_INFOBUF_V1_TYPE_LOGTRACE;
			databuf->payload_hdr.length = MSGTRACE_HDRLEN + trace_len;

			/* Fill the trace header */
			databuf->hdr.version	     = MSGTRACE_VERSION;
			databuf->hdr.trace_type	     = MSGTRACE_HDR_TYPE_LOG;
			databuf->hdr.len             = hton16(trace_len);
			databuf->hdr.seqnum          = hton32(logtrace->seqnum);

			/* Just to make debugging/skipping these unused fields easier */
			databuf->hdr.discarded_bytes = 0xffffffff;
			databuf->hdr.discarded_printf = 0xffffffff;

			databuf = (log_trace_hdr_t *)((uint8 *)databuf + sizeof(log_trace_hdr_t));

			bcopy(trace, databuf, trace_len);

			/* PCIE INFO BUF packets are being "flagged" as an ALTINTF packet.  We are
			 * out of packet flag bits on this branch so I need to hijack a bit.  The
			 * ALTINTF feature was never deployed and isn't expected to return any time
			 * soon ... if ever.  Technically the right thing to do would be to
			 * redefine the flag bit but the whole packet flag bit is over-abstracted.
			 * It would requiring creating new named functions/abstractions through both
			 * the lbuf and OSL.  In trunk, first there are more flag bits, and second
			 * the abstraction should probably be changed to be actual packet flag
			 * bits/mask, not named functions.  Bottom line: I am just going to hijack
			 * the bit as opposed to doing a bunch of thrash on this branch that what
			 * we would not port to trunk regardless.  Instead I am making a nice
			 * comment. :-)
			 */
			PKTSETALTINTF(p, TRUE);

			lb = PKTTONATIVE(logtrace->osh, p);

			/* Just before sending lbuf to bus device, check if the set is as expected
			 * if not, trap.
			 */
			if (event_log_get_set_for_buffer(trace) != set_num) {
				OSL_SYS_HALT();
			}

			logtrace_txpkt(lb);
		}

		/*
		 * If all the existing blocks are send make trace to NULL
		 * This is to handle the case where log is added by logtrace
		 * send functions in pcie layer
		 */
		if (logtrace_buf_count >= max_logtrace_buf_count) {
			trace = NULL;
		}

		/* If more to send and bailout maybe due to no memory, don't set it back to NONE. */
		if (trace == NULL &&
			set_destination == SET_DESTINATION_FORCE_FLUSH_TO_HOST) {
			event_log_set_destination_set(set_num, SET_DESTINATION_NONE);
		}
#ifdef EVENTLOG_D3_PRESERVE
		if (D3_PRESERVE_ENAB())
			event_log_preserve_set_shrink(logtrace->osh, set_num);
#endif
	}
}

#endif /* !defined(LOGTRACE_PCIE) */

int
BCMATTACHFN(logtrace_init)(osl_t* osh)
{
#ifdef EVT_LOG_PKTPOOL
	int n;
#endif
	if (logtrace != NULL) {
		return BCME_OK;
	}

	if ((logtrace = (logtrace_t*)MALLOCZ(osh, sizeof(logtrace_t))) == NULL) {
		goto err;
	}

	logtrace->pending = FALSE;
	logtrace->last_trace = NULL;
	logtrace->osh = osh;

	logtrace->timer = timer_create(osh, logtrace_timeout, NULL);

	event_log_set_logtrace_trigger_fn(logtrace_trigger, logtrace);
	event_log_state_change_register_cb(logtrace_start, NULL);

#ifdef EVT_LOG_PKTPOOL
	/* Pool with 1 packet to send the eventlog. The same pkt will be recycled using callback */
	n = 1;

	if ((logtrace->evtlog_pool = MALLOCZ(osh, sizeof(*logtrace->evtlog_pool))) == NULL) {
		goto err;
	}
	/* event_log_block_t header contain uint16 pktlen, uint16 count; &
	 * uint32 extra_hdr_info; hence, adding  sizeof(uint32) * 2 to allocation.
	*/
	if (pktpool_init(osh, logtrace->evtlog_pool,
		&n, (EVENT_LOG_MAX_BLOCK_SIZE + (2u * sizeof(cmn_msg_hdr_t)) + sizeof(uint32) * 2u +
			sizeof(log_trace_hdr_t)), FALSE,
			lbuf_basic, FALSE, 0, 0) != BCME_OK || (n < 1)) {
		goto err;
	}

	if (pktpool_avail_register(logtrace->evtlog_pool, logtrace_evtpool_avail_callback,
			logtrace) != BCME_OK) {
		pktpool_deinit(logtrace->osh, logtrace->evtlog_pool);
		goto err;
	}
#endif /* EVT_LOG_PKTPOOL */

#if defined(ETD) && !defined(ETD_DISABLED) && defined(EVENTLOG_BUF_PUSHTOHOST)
	/* attach extended trap handler */
	etd_register_trap_ext_callback_late(logtrace_etrap_data, NULL);
#endif /* ETD */

	return BCME_OK;

err:
#ifdef EVT_LOG_PKTPOOL
	if (logtrace->evtlog_pool) {
		MFREE(osh, logtrace->evtlog_pool, sizeof(*logtrace->evtlog_pool));
	}
#endif
	if (logtrace) {
		MFREE(osh, logtrace, sizeof(logtrace_t));
	}
	return BCME_NOMEM;
}

void
BCMATTACHFN(logtrace_deinit)(osl_t* osh)
{
	event_log_set_logtrace_trigger_fn(NULL, NULL);

#ifdef EVT_LOG_PKTPOOL
	pktpool_deinit(osh, logtrace->evtlog_pool);
#endif /* EVT_LOG_PKTPOOL */

	if (logtrace != NULL) {
		MFREE(osh, logtrace, sizeof(logtrace_t));
	}
}
#endif /* EVENT_LOG_COMPILE */

void
BCMATTACHFN(logtrace_set_sendup_trace_fn)(logtrace_sendup_trace_fn_t fn, void *ctx)
{
	if (!logtrace) {
		return;
	}

	ASSERT(fn != NULL);

	logtrace->func_send = fn;
	logtrace->ctx = ctx;
}

#if defined(ETD) && !defined(ETD_DISABLED) && defined(EVENTLOG_BUF_PUSHTOHOST)
static uint8 *
BCMPOSTTRAPFN(logtrace_etrap_data)(void *arg, trap_t *tr, uint8 *dst, uint *dst_maxlen)
{
	uint8 *new_dst = dst;
	eventlog_trapdata_info_t eventlog_trapdata;
	uint8 num_elements = 0;
	uint8 *log_trace;
	eventlog_trap_buf_info_t *buf_addr_arr;
	uint32 allocated_size = 0;
	int i;

	if (*dst_maxlen >= sizeof(eventlog_trapdata_info_t) + BCM_TLV_HDR_SIZE) {
		buf_addr_arr = (eventlog_trap_buf_info_t *)OSL_GET_FATAL_LOGBUF(OSH_NULL,
			sizeof(eventlog_trap_buf_info_t) * MAX_EVENTLOG_BUFFERS,
			&allocated_size);

		if ((buf_addr_arr != NULL) &&
			(allocated_size >=
			(sizeof(eventlog_trap_buf_info_t) * MAX_EVENTLOG_BUFFERS))) {
			/*
			 * Go through all teh sets and Read out the address of
			 * all the filled buffers and store it in an array
			 */
			for (i = 0; i < event_log_get_num_sets(); i++) {
				while (((log_trace = event_log_next_logtrace(i)) != NULL)) {
					buf_addr_arr[num_elements].buf_addr = (uint32)log_trace;
					buf_addr_arr[num_elements].len = *(uint16 *)log_trace;
					num_elements++;
				}
			}
			eventlog_trapdata.log_arr_addr = (uint32)buf_addr_arr;
			eventlog_trapdata.num_elements = num_elements;
			eventlog_trapdata.seq_num = hton32(logtrace->seqnum + 1);
			if (eventlog_trapdata.num_elements != 0) {
				new_dst = bcm_write_tlv_safe(TAG_TRAP_LOG_DATA,
					(uint8 *)&eventlog_trapdata,
					sizeof(eventlog_trapdata_info_t),
					dst, *dst_maxlen);
				if (new_dst != dst) {
					*dst_maxlen -= (sizeof(eventlog_trapdata_info_t) +
						BCM_TLV_HDR_SIZE);
				}
			}
		}
	}

	return new_dst;
}
#endif /* definded(ETD) && defined(EVENTLOG_BUF_PUSHTOHOST) */
