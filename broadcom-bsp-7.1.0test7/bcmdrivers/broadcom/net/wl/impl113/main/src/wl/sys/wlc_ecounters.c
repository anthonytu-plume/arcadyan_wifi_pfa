/*
 * Ecounters system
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
 * $Id: wlc_ecounters.c 879191 2026-09-17 04:42:37Z $
 */

#include <typedefs.h>
#include <bcmdefs.h>
#include <osl.h>
#include <bcmendian.h>
#include <bcmutils.h>
#include <siutils.h>
#include <wlioctl.h>
#include <wlc_iocv.h>
#include <bcmwpa.h>
#include <wlc_types.h>
#include <wl_export.h>
#include <wl_dbg.h>
#include <wlc.h>
#include <wlc_ecounters.h>
#include <wlc_event.h>
#include <wlc_event_utils.h>
#include <wl_export.h>
#include <wlc_dump.h>
#if defined(EVENT_LOG_COMPILE)
#include <event_log.h>
#ifdef EVENT_LOG_NIC
#include <wl_linux.h>
#endif /* EVENT_LOG_NIC */
#endif /* EVENT_LOG_COMPILE */
#ifndef MSECS_PER_SEC
#define MSECS_PER_SEC 1000
#endif /* MSECS_PER_SEC */

#ifndef EVENT_LOG_MAX_BLOCK_SIZE
/* event_log.h already defined this
 * incase if compiled without eventlog
 */
#define EVENT_LOG_MAX_BLOCK_SIZE     1648
#endif

#define BCM_FUNC_PTR(func)     (func)

/* The design is split into 2 parts:
 * 1. General ecounter framework comprising of a bunch of APIs and
 * some global structures
 * 2. Timer based and events based ecounters.
 * These are the users of the ecounters framework APIs.
 * Timer based and events based ecounters are supposed to work independently
 * without conflict.
 */

typedef struct ecounters_user_job ecounters_user_job_t;
typedef int (*ecounters_suspend_fn)(uint8 *flag, uint8 set, void *context);
typedef int (*ecounters_user_job_completion_fn)(void *context, ecounters_user_job_t *job);

/* iovar table */
enum {
	IOV_ECOUNTERS,
	IOV_ECOUNTERS_SUSPEND,
	IOV_ECOUNTERS_FLUSH,
	IOV_LAST             /* In case of a need to check max ID number */
};

static const bcm_iovar_t wlc_ecounters_iovars[] = {
	{"ecounters", IOV_ECOUNTERS,
	0, 0, IOVT_BUFFER, sizeof(ecounters_config_request_v2_t)},
	{"ecounters_suspend", IOV_ECOUNTERS_SUSPEND,
	0, 0, IOVT_BUFFER, sizeof(ecounters_suspend_t)},
	{"ecounters_flush", IOV_ECOUNTERS_FLUSH, 0, 0, IOVT_BOOL, 0},
	{NULL, 0, 0, 0, 0, 0}
};

typedef uint8 ecounters_user_job_status_t;
enum ecounters_job_status {
	/* work item status */
	ECOUNTERS_USER_JOB_STATUS_INVALID = 0,
	ECOUNTERS_USER_JOB_STATUS_NEW = 1,
	ECOUNTERS_USER_JOB_STATUS_PENDING = 2,
	ECOUNTERS_USER_JOB_STATUS_COMPLETED = 3,
	ECOUNTERS_USER_JOB_STATUS_ABORTED = 4
};

typedef uint16 ecounters_trigger_type_t;
enum ecounters_trigger_type {
	ECOUNTERS_TRIGGER_TYPE_INVALID = 0,
	ECOUNTERS_TRIGGER_TYPE_TIMER = 1,
	ECOUNTERS_TRIGGER_TYPE_WL_EVENTS = 2,
	ECOUNTERS_TRIGGER_TYPE_MAX
};

/* Ecounters suspend resume */
typedef struct ecounters_suspend_info {
	ecounters_suspend_fn suspend_fn;
	void *context;
	uint16 trigger_reason;
} ecounters_suspend_info_t;

/* Ecounters job filled by timer based or events based ecounters. */
struct ecounters_user_job {
	/* Information to be filled in by users of ecounters framework */
	/* Destination event log set */
	uint16 logset;
	/* Trigger reason for the job. This is also job type */
	ecounters_trigger_type_t reason;
	/* Any other subreason for the reason above */
	uint32 sub_reason_code;

	/* Status of job. When scheduling a job, this is
	 * always set to ECOUNTERS_JOB_NEW
	 */
	ecounters_user_job_status_t job_status;
	uint8 flags;         /* flags supplied by user job scheduler. */
	/* run to completion, one shot. stop on error, etc. */
	uint16 options_mask;

	/* A callback to call once job is completed. Optional */
	ecounters_user_job_completion_fn completion_fn;
	/* Any arguments to above callback */
	void *completion_arg;       /* Any arguments to above callback */

	/* active configuration. The configuration on which this job is active */
	uint8 *active_config;
	uint16 active_config_len;
};

/* Client object store used by ecounters framework */
typedef struct ecounters_client_info {
	uint16 top_level_entity;
	uint16 stats_type;
	uint16 flags;
	void *context;
	ecounters_stats_get_fn statsfn;
	ecounters_stats_get_fn periodicfn;
} ecounters_client_info_t;

/* Ecounters job structure. The user (timer triggered or event triggered)
 * fills in ecounters_user_job_t
 * The rest is for ecounters framework to use.
 */
typedef struct ecounters_job {
	/* Information to be filled in by users of ecounters framework */
	ecounters_user_job_t euj;	/* user job */
	/* Used by ecounters framework */
	uint32 schedule_time;	/* OSL_SYSUPTIME at the time of job scheduling */
	/* operating context */
	bcm_xtlv_t *container_context;
	bcm_xtlv_t *types_context;
	int container_context_len;
	int types_context_len;
	uint32 cookie;	/* Client's state cookie */
	struct ecounters_job *next;
} ecounters_job_t;

#define ECOUNTERS_LOG_BUFFER_LOW_WATER_MARK	100u
#define ECOUNTERS_JOB_QUEUE_MAX_DEPTH	3u

#define ECOUNTERS_STATS_TYPES_SLICE_MASK_ALL_SLICES	\
	(ECOUNTERS_STATS_TYPES_SLICE_MASK_SLICE0 |	\
	ECOUNTERS_STATS_TYPES_SLICE_MASK_SLICE1)

#ifndef DELAY_TIMEOUT
#define DELAY_TIMEOUT	1	/* msec */
#endif

/* control structure for timer based ecounters */
/* Store the entire timer based configuration. The storing of
 * configuration is not maintained by the ecounters framework
 * itself but delegated to the ecounters trigger mechanisms.
 * For eample, events based ecounters will be required to store
 * its own configuration. Tools will be provided to process
 * the configuration
 */

typedef struct ecounters_timer_triggered_info {
	uint16 trigger_type; /* For identification purposes */
	uint16 num_reports_sent;	/* Number of events sent. */
	bcm_timer_t *timer_desc;
	ecounters_timer_based_config_t *config;
	uint32 last_ec_execute_ts;
	bool ecounter_active;
} ecounters_timer_triggered_info_t;

/* Data used by ecounters framework. */
struct wlc_ecounters_info {
	osl_t *osh;
	uint8 *buffer; /* Scratch buffer where XTLVs are updated */
	bcm_timer_t  *zero_delay_timer;
	struct wl_info *wl;
	struct wlc_info *wlc;
	uint16 scrtchBufLen;
	uint16 job_queue_len;
	bool ecounters_compact;
	ecounters_job_t *head;	/* head pointer to list of jobs */
	ecounters_job_t *tail;	/* tail pointer to list of jobs */
	ecounters_client_info_t *client_info;
	ecounters_timer_triggered_info_t *ecounters_timer_triggered;
	ecounters_entity_entry_point
	entry_point[ECOUNTERS_TOP_LEVEL_SW_ENTITY_MAX];

	/* Only handful of ecounters users. */
	ecounters_suspend_info_t *suspend_info;
	uint32 ecounters_job_schedule_failures;
	uint32 ecounters_job_schedule_fail_time;
	int ecounters_job_schedule_fail_rc;
	uint32 ecounters_job_schedule_time;
	uint32 ecounters_execute_last_time;
};

static int wlc_ecounters_doiovar(void *ctx, uint32 actionid,
	void *params, uint p_len, void *arg, uint len, uint val_size, struct wlc_if *wlcif);
static watchdog_result_t wlc_ecounters_watchdog(void *arg);
static int wlc_ecounters_entry_point(uint16 stats_type, ecounters_stats_get_fn fn, void *context,
	const ecounters_stats_types_report_req_t *req, struct bcm_xtlvbuf *xtlvbuf,
	uint32 *cookie, const bcm_xtlv_t *tlv, uint16 *attempted_write_len);
/* Ecounters framework static functions */
/* Get client info index using statsw_type as key.
 * this function will be used when configuration comes to FW
 */
static int ecounters_client_info_index_get(wlc_info_t *wlc, uint16 stats_type, uint16 *idx);
static int ecounters_buffer_fill(wlc_info_t *wlc, ecounters_job_t *job, uint8 *ptr,
	uint16 usable_size, uint16 *bytes_written, uint16 *attempted_write_len);
static void ecounters_execute(bcm_timer_t *timer);
static int ecounters_report_req_process(void *ctx,
	const uint8 *data, uint16 type, uint16 len);
static bcm_xtlv_t* ecounters_valid_container_get(ecounters_job_t *job);

/* timer based ecounters functions */
static int ecounters_timer_periodic_event(void  *arg);
static void  ecounters_timer_triggered_event(bcm_timer_t *timer);
static int ecounters_timer_triggered_stop(wlc_info_t *wlc);
static int ecounters_timer_triggered_completion_fn(void *arg, ecounters_user_job_t *job);
#ifndef AP
static int ecounters_timer_suspend_fn(uint8 *flag, uint8 set, void *context);
#endif

#ifdef BCMDBG
static int wlc_dump_ecounters(void *ctx, struct bcmstrbuf *b);
#endif
/* functions moved from ecounters.h... as no external modules are using these
 */

uint32 ecounters_get_wd_interval(void);
uint8 ecounters_flush(wlc_info_t *wlc);
int ecounters_get_slice_index(uint16 slice_mask);
ecounters_user_job_t* ecounters_user_job_create(wlc_info_t *wlc);
void ecounters_user_job_free(wlc_info_t *wlc, ecounters_user_job_t* euj);
int ecounters_user_job_schedule(wlc_info_t *wlc, ecounters_user_job_t* euj);
int ecounters_user_job_type_terminate(wlc_info_t *wlc, uint16 type, uint32 sub_reason);
int ecounters_suspend_register(wlc_info_t *wlc, uint16 trigger_reason,
		ecounters_suspend_fn fn, void *context);
int ecounters_suspend_unregister(wlc_info_t *wlc, uint16 trigger_reason);
int ecounters_suspend_handle(wlc_info_t *wlc, void *params, uint32 p_len,
		void *arg, uint32 alen, bool set);
int ecounters_config_process(wlc_info_t *wlc, uint8 *tlv_buf, uint16 len);
int ecounters_timer_triggered_config(wlc_info_t *wlc, void *params, uint32 p_len);
void wlc_ecounters_event(wlc_info_t* wlc, uint msg, const struct ether_addr* addr,
		uint result, uint status, uint auth_type, void *data, int datalen);

void
wlc_ecounters_event(wlc_info_t* wlc, uint msg, const struct ether_addr* addr,
	uint result, uint status, uint auth_type, void *data, int datalen)
{
/* this function is called when event_log flag is not enabled
 * using macdbg file for timebeing, as this only for testing
 * The final product will use event_log mmodule ... writing data
 * to file onloy for debugging... not as a final product. Data can't
 * be parsed
 */
#if defined(DONGLEBUILD)
	ECOUNTER_INFORM(("posting ecounters data- event id:%d, buflength:%d", msg, datalen));
	wlc_bss_mac_event(wlc, NULL, msg, addr, result, status, auth_type, data, datalen);
#elif defined(linux) && defined(BCMDBG)
	/* will replace this with event logging API */
	wl_sched_dtrace(wlc->wl, data, datalen);
#endif /* DONGLEBUILD */
}

static int
ecounters_client_info_index_get(wlc_info_t *wlc, uint16 stats_type, uint16 *idx)
{
	int i = 0;
	int rc = BCME_OK;
	wlc_ecounters_info_t *ecounters_data = wlc->ecounters;
	ASSERT(ecounters_data);

	for (i = 0; i < ECOUNTERS_CLIENT_MAX; i++) {
		/* If no function is registered, this entry is blank and
		 * can be populated.
		 */
		if (ecounters_data->client_info[i].stats_type == stats_type) {
			*idx = i;
			break;
		}
	}

	if (i == ECOUNTERS_CLIENT_MAX) {
		/* can't proceed as there is no space to add new client. */
		rc = BCME_NOTFOUND;
	}

	return rc;
}

wlc_ecounters_info_t*
BCMATTACHFN(wlc_ecounters_attach)(wlc_info_t *wlc)
{
	wlc_ecounters_info_t* ecounters_data = (wlc_ecounters_info_t*)
		MALLOCZ(wlc->osh, sizeof(wlc_ecounters_info_t));

	if (!ecounters_data) {
		goto fail;
	}

	ecounters_data->wl = wlc->wl;
	ecounters_data->wlc = wlc;
	ecounters_data->osh = wlc->osh;
	ecounters_data->client_info = (ecounters_client_info_t *)
		MALLOCZ(wlc->osh, ECOUNTERS_CLIENT_MAX * sizeof(ecounters_client_info_t));

	/* a scratch buffer for populating XTLVs. Can be used by both events
	 * based and timer based.
	 */
	ecounters_data->buffer = (uint8*)MALLOCZ(wlc->osh, EVENT_LOG_MAX_BLOCK_SIZE);
	ecounters_data->suspend_info = (ecounters_suspend_info_t *)MALLOCZ(wlc->osh,
		ECOUNTERS_TRIGGER_REASON_MAX * sizeof(ecounters_suspend_info_t));
	ecounters_data->ecounters_compact = FALSE;
	ecounters_data->scrtchBufLen = 0;
	ecounters_data->ecounters_timer_triggered = NULL;
	if (!(ecounters_data->client_info && ecounters_data->buffer &&
		ecounters_data->suspend_info)) {
		goto fail;
	}

	if (wlc_module_register(wlc->pub, wlc_ecounters_iovars, "ecounters", ecounters_data,
		wlc_ecounters_doiovar, NULL, NULL, NULL) != BCME_OK) {
		WL_ERROR(("wl%d: %s: wlc_module_register() failed\n",
		          wlc->pub->unit, __FUNCTION__));
		goto fail;
	};
	wlc_watchdog_add(wlc, wlc_ecounters_watchdog, ecounters_data);

#ifdef BCMDBG
	wlc_dump_add_fns(wlc, "ecounters", wlc_dump_ecounters, NULL, ecounters_data);
#endif
	ecounters_register_entity_entry_point(ecounters_data, ECOUNTERS_TOP_LEVEL_SW_ENTITY_WL,
			wlc_ecounters_entry_point);
	return ecounters_data;

fail:
	wlc_ecounters_detach(ecounters_data);
	return NULL;
}

void
BCMATTACHFN(wlc_ecounters_detach)(wlc_ecounters_info_t *ecounters_data)
{

	if (ecounters_data) {
		wlc_info_t *wlc = ecounters_data->wlc;
		if (ecounters_data->client_info) {
			MFREE(wlc->osh, ecounters_data->client_info,
					ECOUNTERS_CLIENT_MAX *
					sizeof(ecounters_client_info_t));
		}
		if (ecounters_data->buffer) {
			MFREE(wlc->osh, ecounters_data->buffer,
					EVENT_LOG_MAX_BLOCK_SIZE);
		}
		if (ecounters_data->suspend_info) {
			MFREE(wlc->osh, ecounters_data->suspend_info,
					ECOUNTERS_TRIGGER_REASON_MAX *
					sizeof(ecounters_suspend_info_t));
		}

		wlc_module_unregister(wlc->pub, "ecounters", ecounters_data);
		(void)wlc_module_remove_ioctl_fn(wlc->pub, (void *)ecounters_data);
		MFREE(wlc->osh, ecounters_data, sizeof(wlc_ecounters_info_t));
	}

}

static int
wlc_ecounters_doiovar(void *ctx, uint32 actionid,
		void *params, uint p_len, void *arg, uint len, uint val_size, struct wlc_if *wlcif)
{

	wlc_ecounters_info_t* ecounters_data = (wlc_ecounters_info_t*)ctx;
	wlc_info_t *wlc = ecounters_data->wlc;
	wlc_bsscfg_t *bsscfg;
	int err = 0;
	int32 int_val = 0;
	int32 *ret_int_ptr;
	bool bool_val;

	/* update bsscfg w/provided interface context */
	bsscfg = wlc_bsscfg_find_by_wlcif(wlc, wlcif);
	ASSERT(bsscfg != NULL);

	/* convenience int and bool vals for first 8 bytes of buffer */
	if (p_len >= (int)sizeof(int_val))
		bcopy(params, &int_val, sizeof(int_val));

	/* convenience int ptr for 4-byte gets (requires int aligned arg) */
	ret_int_ptr = (int32 *)arg;

	bool_val = (int_val != 0);
	BCM_REFERENCE(bool_val);
	BCM_REFERENCE(ret_int_ptr);
	BCM_REFERENCE(err);
	BCM_REFERENCE(bsscfg);
	switch (actionid) {

		/* Ecounters set routine */
		case IOV_SVAL(IOV_ECOUNTERS):
			if (ECOUNTERS_ENAB(wlc)) {
				/* params = parameters */
				/* p_len = parameter length in bytes? */
				/* arg = destination buffer where some info could be put. */
				/* len = length of destination buffer. */
				err = ecounters_timer_triggered_config(wlc, params, p_len);
			} else {
				err = BCME_UNSUPPORTED;
			}
			break;

		case IOV_SVAL(IOV_ECOUNTERS_SUSPEND):
#ifdef AP
			err = BCME_UNSUPPORTED;
			break;
#else
			if (ECOUNTERS_ENAB(wlc)) {
				/* params = parameters */
				/* p_len = parameter length in bytes? */
				/* arg = destination buffer where some info could be put. */
				/* len = length of destination buffer. */
				err = ecounters_suspend_handle(wlc, params, p_len, arg, len, TRUE);
			} else {
				err = BCME_UNSUPPORTED;
			}
			break;
#endif
		case IOV_GVAL(IOV_ECOUNTERS_SUSPEND):

#ifdef AP
			err = BCME_UNSUPPORTED;
			break;
#else
			if (ECOUNTERS_ENAB(wlc)) {
				/* params = parameters */
				/* p_len = parameter length in bytes? */
				/* arg = destination buffer where some info could be put. */
				/* len = length of destination buffer. */
				err = ecounters_suspend_handle(wlc, params, p_len, arg, len, FALSE);
			} else {
				err = BCME_UNSUPPORTED;
			}
			break;
#endif
		case IOV_SVAL(IOV_ECOUNTERS_FLUSH):
			if (ECOUNTERS_ENAB(wlc)) {
				err = ecounters_flush(wlc);
			} else {
				err = BCME_UNSUPPORTED;
			}
			break;
		case IOV_GVAL(IOV_ECOUNTERS_FLUSH):
			if (ECOUNTERS_ENAB(wlc)) {
				err = ecounters_flush(wlc);
			} else {
				err = BCME_UNSUPPORTED;
			}
			break;
	}
return err;

}

static watchdog_result_t
wlc_ecounters_watchdog(void *arg)
{
	wlc_ecounters_info_t* ecounters_data = (wlc_ecounters_info_t*)arg;

	if (ecounters_data->ecounters_timer_triggered != NULL) {
		ecounters_timer_periodic_event(ecounters_data->wlc);
	}

	return WATCHDOG_RESULT_OK;
}

int
BCMATTACHFN(wlc_ecounters_register_source)(wlc_info_t *wlc, uint16 stats_type,
		wlc_ecounters_stats_get some_fn)
{
	return  ecounters_register_source(stats_type, ECOUNTERS_TOP_LEVEL_SW_ENTITY_WL,
			(ecounters_stats_get_fn) some_fn, wlc);
}

int
BCMATTACHFN(wlc_ecounters_register_source_periodic)(wlc_info_t *wlc, uint16 stats_type,
		wlc_ecounters_stats_get periodic_fn, wlc_ecounters_stats_get some_fn)
{
	return  ecounters_register_source_periodic(stats_type, ECOUNTERS_TOP_LEVEL_SW_ENTITY_WL,
		(ecounters_stats_get_fn) periodic_fn, (ecounters_stats_get_fn) some_fn, wlc);
}

/* The wl_ecounters code know that fn is actually pointer to a
 * funciton of one of its modules.
 * So cast it to ecounters_get_stats fn and run it.
 */
static int
wlc_ecounters_entry_point(uint16 stats_type, ecounters_stats_get_fn fn, void *context,
		const ecounters_stats_types_report_req_t *req, struct bcm_xtlvbuf *xtlvbuf,
		uint32 *cookie, const bcm_xtlv_t *tlv, uint16 *attempted_write_len)
{
	wlc_ecounters_stats_get wfn = (wlc_ecounters_stats_get) fn;
	wlc_info_t *wlc = context;

	return (wfn) ? wfn(stats_type, wlc, req, xtlvbuf, cookie, tlv, attempted_write_len) :
		BCME_ERROR;
}

/* Some entities such as WL need an entry point to call functions within WL.
 * Such modules need to expose their entry points so their clients
 * can register with ecounters.
 */
int
BCMATTACHFN(ecounters_register_entity_entry_point)(wlc_ecounters_info_t *ecounters_data, uint16 id,
	ecounters_entity_entry_point fn)
{
	ASSERT(ecounters_data != NULL);

	if (id >= ECOUNTERS_TOP_LEVEL_SW_ENTITY_MAX) {
		ECOUNTER_ERROR(("entry point id=%d > %d(Max top level entities)\n",
			id, ECOUNTERS_TOP_LEVEL_SW_ENTITY_MAX));
		return BCME_BADARG;
	}
	ecounters_data->entry_point[id] = fn;
	return BCME_OK;
}

int
BCMATTACHFN(ecounters_register_source_periodic)(uint16 stats_type, uint16 top_level_entity,
	ecounters_stats_get_fn periodic_fn, ecounters_stats_get_fn fn, void* context)
{
	int i = 0;
	int rc = BCME_OK;
	ecounters_client_info_t *client = NULL;
	wlc_info_t *wlc = (wlc_info_t*)context;
	wlc_ecounters_info_t *ecounters_data = wlc->ecounters;

	if (!ecounters_data) {
		return BCME_ERROR;
	}

	for (i = 0; i < ECOUNTERS_CLIENT_MAX; i++) {
		/* If no function is registered, this entry is blank and
		 * can be populated.
		 */
		if (ecounters_data->client_info[i].statsfn == NULL) {
			break;
		}
	}
	if (i == ECOUNTERS_CLIENT_MAX) {
		/* can't proceed as there is no space to add new client. */
		rc = BCME_ERROR;
		goto fail;
	}

	client = &ecounters_data->client_info[i];

	client->top_level_entity = top_level_entity;
	client->periodicfn = periodic_fn;
	client->statsfn = fn;
	client->context = context;
	client->stats_type = stats_type;

fail:
	return rc;
}

int
BCMATTACHFN(ecounters_register_source)(uint16 stats_type, uint16 top_level_entity,
	ecounters_stats_get_fn fn, void* context)
{
	return ecounters_register_source_periodic(stats_type, top_level_entity,
		NULL, fn, context);
}

wlc_ecounters_info_t *
ecounters_enabled(wlc_info_t *wlc)
{
	return wlc->ecounters;
}

int
ecounters_suspend_register(wlc_info_t *wlc, uint16 trigger_reason,
	ecounters_suspend_fn fn, void *context)
{
	ecounters_suspend_info_t *sr_info;
	wlc_ecounters_info_t *ecounters_data = wlc->ecounters;

	ASSERT(ecounters_data);
	ASSERT(trigger_reason < ECOUNTERS_TRIGGER_REASON_MAX);

	sr_info = &ecounters_data->suspend_info[trigger_reason];

	sr_info->suspend_fn = fn;
	sr_info->trigger_reason = trigger_reason;
	sr_info->context = context;
	return BCME_OK;
}

int
ecounters_suspend_unregister(wlc_info_t *wlc, uint16 trigger_reason)
{
	ecounters_suspend_info_t *sr_info;
	wlc_ecounters_info_t *ecounters_data = wlc->ecounters;

	ASSERT(ecounters_data);
	ASSERT(trigger_reason < ECOUNTERS_TRIGGER_REASON_MAX);

	sr_info = &ecounters_data->suspend_info[trigger_reason];

	bzero(sr_info, sizeof(ecounters_suspend_info_t));
	return BCME_OK;
}

int
ecounters_suspend_handle(wlc_info_t *wlc, void *params, uint32 p_len,
	void *arg, uint32 alen, bool set)
{
	ecounters_suspend_info_t *sr_handler;
	int i;
	uint8 flag;
	ecounters_suspend_t *suspend_status = NULL;
	ecounters_suspend_t sr_req;
	int err = BCME_OK;
	int first_err = BCME_OK;

	wlc_ecounters_info_t *ecounters_data = wlc->ecounters;

	/* Mandatory checks on incoming structure */
	if (p_len < sizeof(ecounters_suspend_t)) {
		return BCME_BADARG;
	}

	memcpy(&sr_req, params, sizeof(ecounters_suspend_t));

	if (sr_req.version != ECOUNTERS_SUSPEND_VERSION) {
		return BCME_VERSION;
	}

	if (sr_req.len != sizeof(ecounters_suspend_t)) {
		return BCME_BADLEN;
	}

	/* Get operation. Prepare response */
	if (set == FALSE) {
		/* if set = false => this is a get operation. Make sure there is
		 * enough space to write the output in the first place.
		 */
		if (arg == NULL) {
			return BCME_BADARG;
		}
		if (alen < sizeof(ecounters_suspend_t)) {
			return BCME_BUFTOOSHORT;
		}
		suspend_status = (ecounters_suspend_t *)arg;
		suspend_status->version = ECOUNTERS_SUSPEND_VERSION;
		suspend_status->len = sizeof(ecounters_suspend_t);
		suspend_status->suspend_bitmap = 0;
		suspend_status->suspend_mask = 0;
	}

	ASSERT(ecounters_data != NULL);

	for (i = 0; i < ECOUNTERS_TRIGGER_REASON_MAX; i++) {
		/* Only respond to valid mask */
		if (((sr_req.suspend_mask >> i) & 0x1) == 0) {
			continue;
		}

		sr_handler = &ecounters_data->suspend_info[i];

		/* Every user of ecounters framework must have suspend resume
		* functionality.
		*/
		if (sr_handler == NULL || sr_handler->suspend_fn == NULL) {
			ECOUNTER_ERROR(("Ecounter suspend: No handler set for sub-feature"
				" corresponding to: %d bit\n", i));

			/* Continue with the operation even if this iteration
			 * could not be completed due to error.
			 */
			if (first_err == BCME_OK) {
				first_err = BCME_DISABLED;
			}
			continue;
		}

		/* In case of set = true => this is a set operation. So pass the
		* corresponding set flag to the caller
		* For get operation, flag will have suspend resume status that
		* will be packed in a bitmap and returned.
		*/
		flag = (set == TRUE) ?
			((uint8)((sr_req.suspend_bitmap >> i) & 0x1)) : FALSE;

		err = sr_handler->suspend_fn(&flag, set, sr_handler->context);

		/* COntinue even if there are errors */
		if (err != BCME_OK) {
			ECOUNTER_ERROR(("Ecounter suspend failed "
				"at : %d bit, operation: %d\n", i, set));
			if (first_err == BCME_OK) {
				first_err = err;
			}
			continue;
		}

		/* Get operation. fill the suspend/resume bit appropriately */
		if (set == FALSE) {
			suspend_status->suspend_bitmap |= ((uint32)flag) << i;
			suspend_status->suspend_mask |= 0x1u << i;
		}
	}

	/* We are done. For GET operation return BCME_OK along with return
	 * data. FOr SET operation, return the first error encountered.
	 */

	if (set == FALSE) {
		first_err = BCME_OK;
	}

	return first_err;
}

static int
ecounters_report_req_process(void *ctx, const uint8 *data, uint16 type, uint16 len)
{
	bcm_xtlv_t *elt;
	uint8 *tlv_buf;
	uint16 local_type, idx;
	int buflen;
	int rc = BCME_OK;
	wlc_info_t *wlc = (wlc_info_t*)ctx;
	const ecounters_stats_types_report_req_t *req =
		(const ecounters_stats_types_report_req_t *)data;
	bcm_xtlv_opts_t opts = BCM_XTLV_OPTION_ALIGN32;
	idx = 255;
	/* the type must be WL_ECOUNTERS_REPORT_REQ for us to continue
	 * Don't support both slices in the slice mask at the same time in this
	 * implementation at this time.
	 */
	if ((type != WL_ECOUNTERS_XTLV_REPORT_REQ) ||
		(len < OFFSETOF(ecounters_stats_types_report_req_t, stats_types_req)) ||
		((req->flags & ECOUNTERS_STATS_TYPES_FLAG_SLICE) &&
		(req->slice_mask & ECOUNTERS_STATS_TYPES_SLICE_MASK_ALL_SLICES) ==
			ECOUNTERS_STATS_TYPES_SLICE_MASK_ALL_SLICES)) {
		return BCME_BADARG;
	}

	tlv_buf = (uint8*)&req->stats_types_req;

	/* Length of the requested types XTLVs within this container */
	buflen = len -
		OFFSETOF(ecounters_stats_types_report_req_t, stats_types_req);

	/* check if the first XTLV is valid */
	elt = bcm_valid_xtlv((bcm_xtlv_t *)tlv_buf, buflen, opts) ?
		(bcm_xtlv_t *)tlv_buf : NULL;
	if (!elt) {
		return BCME_BADARG;
	}

	/* elt should already point to the first XTLV in the tlv_buf */
	for (; elt != NULL && rc == BCME_OK;
		elt = bcm_next_xtlv(elt, &buflen, opts)) {

		/* Within this XTLV element, look for ecounters
		 * subtypes
		 */
		/* Get the type */
		local_type = (uint16)bcm_xtlv_id(elt, opts);
		/* Lookup for the type to see if there exists a corresponding
		 * registration.
		 */
		rc = ecounters_client_info_index_get(wlc, local_type, &idx);

		/* Replace the type by the index that we received
		 * after the lookup was performed.
		 * The ecounters framework will directly refer to the index
		 * to call necessary callback function.
		 */
		if (rc == BCME_OK) {
			htol16_ua_store(idx, &elt->id);
		} else {
			break;
		}
	}

	return rc;
}

/* Go through the TLVs and change the types to indices where
 * more type related information can be found
 * This eliminates the need to perform a lookup at the time
 * of calling callbacks to report stats.
 * This is to avoid time spent in lookups to seek types related
 * callback function
 */
int
ecounters_config_process(wlc_info_t* wlc, uint8 *tlv_buf, uint16 len)
{
	int rc = BCME_OK;

	if ((rc = bcm_unpack_xtlv_buf((void*)wlc, tlv_buf, len,
		BCM_XTLV_OPTION_ALIGN32, BCM_FUNC_PTR(ecounters_report_req_process)))) {
		goto fail;
	}

fail:
	return rc;
}

static bool
BCMRAMFN(ecounters_get_user_job_option_one_shot)(ecounters_user_job_t *euj)
{
		return FALSE;
}

/* Schedule job in ecounters job queue. If job cannot be scheduled, do not put job in
 * queue for execution.
 */
int
ecounters_user_job_schedule(wlc_info_t *wlc, ecounters_user_job_t *euj)
{
	int rc = BCME_OK;
	ecounters_job_t *job = (ecounters_job_t *) euj;
	bool ecntr_one_shot = FALSE;
	uint32 time;
	wlc_ecounters_info_t *ecounters_data = wlc->ecounters;
#ifdef EVENT_LOG_COMPILE
#ifdef EVENT_LOG_NIC
	uint unit = wlc->wl->unit;
#else
	uint unit = EL_DEF_UNIT;
#endif /* EVENT_LOG_NIC */
#endif /* EVENT_LOG_COMPILE */

	ASSERT(ecounters_data != NULL);

	time = OSL_SYSUPTIME();
	if (euj == NULL) {
		rc = BCME_BADARG;
		goto fail;
	}

	/* Is there space in the job queue */
	if (ecounters_data->job_queue_len >= ECOUNTERS_JOB_QUEUE_MAX_DEPTH) {
		/* Reject work item. We don't want to spend too much time in
		 * collecting stats.
		 */
		rc = BCME_BUSY;
		goto fail;
	}

#ifdef EVENT_LOG_COMPILE
	/* Map the log tag to configured log set */
	if ((rc = event_log_tag_start(EVENT_LOG_TAG_ECOUNTERS_TIME_DATA, euj->logset,
		EVENT_LOG_TAG_FLAG_LOG, unit)) != BCME_OK) {
		ECOUNTER_ERROR(("Time: %u, Failed configuring tag: %d rc: %d\n",
			time, (uint32)EVENT_LOG_TAG_ECOUNTERS_TIME_DATA, rc));
		goto fail;
	}
	if ((rc = event_log_tag_start(EVENT_LOG_TAG_STATS, euj->logset,
		EVENT_LOG_TAG_FLAG_LOG, unit)) != BCME_OK) {
		ECOUNTER_ERROR(("Time: %u, Failed configuring tag: %d rc: %d\n",
			time, (uint32)EVENT_LOG_TAG_STATS, rc));
		goto fail;
	}

#ifndef EVENT_LOG_NIC
	/* route ecounters to another sub destination at host */
	if ((rc = event_log_set_sub_destination_set(euj->logset, SET_SUB_DESTINATION_1))
		!= BCME_OK) {
		ECOUNTER_ERROR(("Time: %u, Failed event log sub destination set: %d rc: %d\n",
			time, (uint32)euj->logset, rc));
		goto fail;
	}
#endif /* EVENT_LOG_NIC */
#endif /* EVENT_LOG_COMPILE */
	ecntr_one_shot = ecounters_get_user_job_option_one_shot(euj);

	/* Create zero delay timer only when job is about to be scheduled */
	if ((ecounters_data->zero_delay_timer == NULL) && (!ecntr_one_shot)) {
		ecounters_data->zero_delay_timer =
			timer_create(wlc->osh, ecounters_execute, wlc);
		if (ecounters_data->zero_delay_timer == NULL) {
			rc = BCME_NORESOURCE;
			goto fail;
		}
	}

	/* Set the outer container XTLV context */
	if (euj->job_status == ECOUNTERS_USER_JOB_STATUS_NEW) {
		job->container_context = (bcm_xtlv_t *)euj->active_config;
		job->container_context_len = euj->active_config_len;
		job->types_context = NULL;
		job->types_context_len = 0;
		euj->job_status = ECOUNTERS_USER_JOB_STATUS_PENDING;
	}

	/* Put job in queue once all necessary checks are done above */
	if (ecntr_one_shot) {
		/* Make the one-shot ecounter as the highest priority counter */
		job->next = ecounters_data->head;
		if (ecounters_data->head == NULL)
			ecounters_data->tail = job;
		ecounters_data->head = job;
	} else {
		/* List operations. Add job to the list */
		if (ecounters_data->head == NULL) {
			ecounters_data->head = job;
			ecounters_data->tail = job;
			ecounters_data->tail->next = NULL;
			/* Schedule ecounters reporting */

			timer_start_ms(ecounters_data->zero_delay_timer,
				DELAY_TIMEOUT, FALSE);
		} else {
			ecounters_data->tail->next = job;
			job->next = NULL;
			ecounters_data->tail = job;
		}
	}

	ecounters_data->job_queue_len++;

	job->schedule_time = OSL_SYSUPTIME();

	if (ecntr_one_shot) {
		ecounters_execute(ecounters_data->zero_delay_timer);
	}
	ecounters_data->ecounters_job_schedule_time = time;
fail:
	if (rc != BCME_OK) {
		ecounters_data->ecounters_job_schedule_fail_time = time;
		ecounters_data->ecounters_job_schedule_failures++;
		ecounters_data->ecounters_job_schedule_fail_rc = rc;

		ECOUNTER_ERROR(("Time: %u, Ecounters job queue failed.  rc: %d, "
			"failures: %u\n", time, rc,
			(uint32)ecounters_data->ecounters_job_schedule_failures));

	}
	ECOUNTER_INFORM(("Time: %u, Ecounters job queue. Caller: 0x%x, rc: %d, "
		"head: 0x%x, tail: 0x%x, job: 0x%x job_queue_len: %d\n", time, (uint32)CALL_SITE,
		rc, (uint32)ecounters_data->head, (uint32)ecounters_data->tail, (uint32)job,
		(uint32)ecounters_data->job_queue_len));
	return rc;
}

#ifdef EVENT_LOG_COMPILE
static int
ecounters_trig_reason_log(ecounters_job_t *job, uint unit)
{
	ecounters_user_job_t *euj;
	ecounters_trigger_reason_t trig_reason;

	ASSERT(job);
	euj = &job->euj;

	trig_reason.version = ECOUNTERS_TRIGGER_REASON_VERSION_1;
	trig_reason.trigger_time_now = job->schedule_time;
	trig_reason.host_ref_time = GET_CUR_TIME;
	trig_reason.trigger_reason = euj->reason;
	trig_reason.sub_reason_code = euj->sub_reason_code;

	/* Note that event log timesync record could also get stuck in */
	EVENT_LOG_BUF(unit, EVENT_LOG_TAG_ECOUNTERS_TIME_DATA, (uint8 *)&trig_reason,
		sizeof(trig_reason));

	return BCME_OK;

}
#endif /* EVENT_LOG_COMPILE */

/* Get a valid container depending on filtering rules
 * If there are no more valid containers, return NULL
 */
/* Note: This function may likely change
 */
static bcm_xtlv_t *
ecounters_valid_container_get(ecounters_job_t *job)
{
	ecounters_stats_types_report_req_t *req;
	bcm_xtlv_t *elt;
	bcm_xtlv_opts_t opts = BCM_XTLV_OPTION_ALIGN32;

	ASSERT(job);

	elt = job->container_context;
	while (elt != NULL) {
		/* Break if bit 12 is not set */
		req = (ecounters_stats_types_report_req_t *)elt->data;

		/* If bit 12 is set => skip the container, else process */
		if (!(req->flags & ECOUNTERS_JOB_CONTAINER_FILTER)) {
			break;
		}
		elt = bcm_next_xtlv(elt, &job->container_context_len, opts);
	}

	/* Move the job context to the next container if the loop above
	 * changed the containers due to filtering
	 * Moving to next container context means the types
	 * context needs to be reset
	 */
	if (elt != job->container_context) {
		job->container_context = elt;
		job->types_context = NULL;
	}

	return elt;
}

/* the framework does not know and care about the format of data created by its clients
 * It is responsibility of client to put their data in the format that host will understand
 * the framework will not create any containers.
 * that responsibility is delegated to top level entity entry points.
 */
static void
ecounters_execute(bcm_timer_t *timer)
{
	ecounters_job_t *job;
	ecounters_user_job_t *euj;
	bcm_xtlv_t *elt;
	uint16 usable_size = 0;
	uint16 bytes_written = 0, attempted_write_len = 0;
	int rc = BCME_OK;
	bcm_xtlv_opts_t opts = BCM_XTLV_OPTION_ALIGN32;
	ecounters_timer_triggered_info_t *ecounters_timer_triggered;
#ifdef EVENT_LOG_COMPILE
	bool time_stamp_sent = FALSE;
#ifndef EVENT_LOG_NIC
	bool preserve_active = FALSE;
	bool watermark_reached;
#endif /* EVENT_LOG_NIC */
#endif /* EVENT_LOG_COMPILE */
	wlc_info_t *wlc = (wlc_info_t *)timer_get_context(timer);

	wlc_ecounters_info_t *ecounters_data = wlc->ecounters;
	ASSERT(ecounters_data != NULL);

	ecounters_timer_triggered =	ecounters_data->ecounters_timer_triggered;
	if (!ecounters_timer_triggered) {
		ECOUNTER_ERROR(("Ecounters stop without valid configuration\n"));
		return;
	}
	/* Pick up a job from the head of the queue. The fact that we came here means that
	 * there is al teast one job pending.
	 */
	job = ecounters_data->head;
	ASSERT(job);
	euj = &job->euj;

	ecounters_data->ecounters_execute_last_time = OSL_SYSUPTIME();

#ifdef EVENT_LOG_COMPILE
#if defined(EVENTLOG_D3_PRESERVE) && !defined(ECOUNTERS_NO_D3PSRV_EL_SET_EXPAND)
	/* Skip calls to event_log_is_preserve_active() as ecounters log set is not expanded at the
	 * time of going to D3. This is because d3 preserve log will not act on ecounters when
	 * ECOUNTERS_NO_D3PSRV_EL_SET_EXPAND is defined.
	 * Skipping this call will save extra CPU cycles as this function will return FALSE
	 * if d3 preserve log does not act on this set
	 */
	if (D3_PRESERVE_ENAB())
		preserve_active = event_log_is_preserve_active(euj->logset);
#endif /* EVENTLOG_D3_PRESERVE */

#ifndef EVENT_LOG_NIC
	watermark_reached = event_log_set_watermark_reached(euj->logset);
	if (!preserve_active && watermark_reached) {
		/* In addition to the following check, we should also check here if
		 * the job is taking too long to execute i.e. more than 500ms.
		 * If so, kill it.
		 */
		if (event_log_free_blocks_get(euj->logset) == 0) {
			/* There is no buffer available, restart the timer */
			timer_start_ms(ecounters_data->zero_delay_timer,
				DELAY_TIMEOUT, FALSE);
			return;
		}
	}
#endif /* EVENT_LOG_NIC */
	if (!ECOUNTERS_COMPACT_ENAB(wlc)) {
		/* We have an empty log buffer. So start filling in data */
		/* Start the work. Stamp the log block with time
		 * and reason data
		 */
		ecounters_trig_reason_log(job, wlc->pub->unit);
	}

	/* Execute at least once
	 * Note that the maximum size the following function will return is
	 * 1024 as thats the max event log payload size. In the loop below
	 * we will try to write one event log record in one iteration
	 * of the loop.
	 */
#ifdef EVENT_LOG_NIC
	usable_size = EVENT_LOG_MAX_RECORD_PAYLOAD_SIZE * 4;
#else
	usable_size = event_log_get_available_space(euj->logset);
#endif /* EVENT_LOG_NIC */
#else
	usable_size = EVENT_LOG_MAX_BLOCK_SIZE - ecounters_data->scrtchBufLen;

#endif /* EVENT_LOG_COMPILE */

	do {
		/* usable_size is the max amount of data that can be
		 * written in a event log buffer based on available space
		 * in the buffer. Data from two containers do not share
		 * an event log record.
		 */
		elt = ecounters_valid_container_get(job);

		/* We are done */
		if (elt == NULL) {
			/* Really there is nothing to do here. */
			break;
		}
#ifdef EVENT_LOG_COMPILE
		/* usable size is <= EVENT_LOG_MAX_RECORD_PAYLOAD_SIZE in words */
		rc = ecounters_buffer_fill(wlc, job, ecounters_data->buffer,
			usable_size, &bytes_written, &attempted_write_len);
#else
		/* usable size is <= EVENT_LOG_MAX_RECORD_PAYLOAD_SIZE in words */
		rc = ecounters_buffer_fill(wlc, job,
				ecounters_data->buffer+ecounters_data->scrtchBufLen,
				usable_size, &bytes_written, &attempted_write_len);
#endif /* EVENT_LOG_COMPILE */

#ifdef EVENT_LOG_COMPILE
		/* Now copy data into event log buffer.
		 * Event log does not expose its underlying
		 * buffers to manipulate XTLVs so create the XTLVs elsewhere
		 * and copy them manually.
		 */
		if (bytes_written) {
			if (ECOUNTERS_COMPACT_ENAB(wlc)) {
				/* update the time stamp only if there is any ec data to send */
				if (!time_stamp_sent) {
					time_stamp_sent = TRUE;
					/* We have an empty log buffer. So start filling in data */
					/* Start the work. Stamp the log block with time
					 * and reason data
					 */
					ecounters_trig_reason_log(job, wlc->pub->unit);
				}
			}
			EVENT_LOG_BUF(wlc->pub->unit, EVENT_LOG_TAG_STATS,
				ecounters_data->buffer, bytes_written);
		}
#endif /* EVENT_LOG_COMPILE */
		/* We are done with this container. Go to the next */
		if (rc == BCME_OK) {
#ifndef EVENT_LOG_COMPILE
			ecounters_data->scrtchBufLen += bytes_written;
			// low water mark reached .. .post teh event and buffer
			if ((EVENT_LOG_MAX_BLOCK_SIZE - ecounters_data->scrtchBufLen) <
					EVENT_LOW_WATER_MARK)
			{

				wlc_ecounters_event(ecounters_data->wlc, WLC_E_MACDBG, NULL,
						WLC_E_STATUS_SUCCESS, WLC_E_MACDBG_DTRACE, 0,
						ecounters_data->buffer,
						ecounters_data->scrtchBufLen);
				memset(ecounters_data->buffer, 0,
						sizeof(ecounters_data->scrtchBufLen));
				ecounters_data->scrtchBufLen = 0;
				usable_size = EVENT_LOG_MAX_BLOCK_SIZE;
			}
#endif /* EVENT_LOG_COMPILE */
			/* Go to the next container */
			job->container_context = bcm_next_xtlv(elt,
					&job->container_context_len, opts);
			/* Reset types context as it is really applicable within
			 * a container.
			 */
			job->types_context = NULL;
		} else {
			/* Job is one shot and the buffer is full */
			if (euj->options_mask & ECOUNTERS_USER_JOB_OPTION_ONE_SHOT) {
				/* We are done */
				break;
			}
		}

		/* We are done with all containers so break. This terminates
		 * the loop early.
		 */
		if (job->container_context == NULL) {
			break;
		}

#ifdef EVENT_LOG_COMPILE
		/* Get usable event log buffer size. Note that this is different from
		 * bytes_written above as event log could add its overhead.
		 * ecounters should not know about the overhead. Instead,
		 * it should query the event log to get max usable space
		 * for the next event log record.
		 */

#ifdef EVENT_LOG_NIC
		usable_size = EVENT_LOG_MAX_RECORD_PAYLOAD_SIZE * 4;
#else
		usable_size = event_log_get_available_space(euj->logset);
		/* If available space is less than low water mark break.
		 * The space may be too low to fit any stats.
		 * This is to avoid unnecessary loops
		 * when we are really low on size.
		 */
		if (usable_size <= ECOUNTERS_LOG_BUFFER_LOW_WATER_MARK) {
			break;
		}
#endif /* EVENT_LOG_NIC */
#endif /* EVENT_LOG_COMPILE */

		/* continue while data is still being written to
		 * Note that attempted_write_len is valid only when
		 * rc != BCME_OK. Clients will populate attempted_write_len
		 * that can be checked here
		 */
	} while (rc == BCME_OK || ((rc != BCME_NOMEM) && (attempted_write_len < usable_size)));

#if defined(EVENT_LOG_COMPILE) && !defined(EVENT_LOG_NIC)
	/* There is data in the buffer. So flush it */
	if (!preserve_active) {
		event_log_flush_log_buffer(euj->logset);
	}
#endif /* EVENT_LOG_COMPILE */ /* EVENT_LOG_NIC */

	if (ecounters_timer_triggered && (euj->reason == ECOUNTERS_TRIGGER_REASON_TIMER)) {
		/* update the timestamp only for the periodic ecounters execution */
		ecounters_timer_triggered->last_ec_execute_ts = OSL_SYSUPTIME();
	}

	/* Current job is done, do the list management */
	/* If we have gone through all containers, then container_context
	 * = NULL.
	 */
	if ((job->container_context == NULL) ||
		(euj->options_mask & ECOUNTERS_USER_JOB_OPTION_ONE_SHOT)) {

		/* The job was picked up from head of the queue so move to
		 * the next job.
		 */
		ecounters_data->head = ecounters_data->head->next;
		/* More jobs lined up? */
		if (ecounters_data->head) {

			timer_start_ms(ecounters_data->zero_delay_timer,
				DELAY_TIMEOUT, FALSE);
		} else {
			ecounters_data->head = NULL;
			ecounters_data->tail = NULL;
			/* there is no job now. Stop the zero delay timer. */
			timer_stop(ecounters_data->zero_delay_timer);
		}

		euj->job_status = ECOUNTERS_USER_JOB_STATUS_COMPLETED;

		ASSERT(ecounters_data->job_queue_len);
		ecounters_data->job_queue_len--;

		/* Job has finished. Then call the callback */
		if (euj->completion_fn) {
			euj->completion_fn(euj->completion_arg,
				(ecounters_user_job_t *)job);
		}

		/* Free the job that just executed */
		ecounters_user_job_free(wlc, (ecounters_user_job_t *)job);
	} else {
		/* Start the timer again as we are not done yet
		 * with the existing job.
		 */

		timer_start_ms(ecounters_data->zero_delay_timer,
			DELAY_TIMEOUT, FALSE);
	}
	return;
}

extern uint8
ecounters_flush(wlc_info_t *wlc)
{
	wlc_ecounters_info_t *ecounters_data = wlc->ecounters;
	ASSERT(ecounters_data != NULL);
	wlc_ecounters_event(wlc, WLC_E_MACDBG, NULL, WLC_E_STATUS_SUCCESS,
		WLC_E_MACDBG_DTRACE, 0, ecounters_data->buffer, ecounters_data->scrtchBufLen);
	memset(ecounters_data->buffer, 0, sizeof(ecounters_data->scrtchBufLen));
	ecounters_data->scrtchBufLen = 0;
	return BCME_OK;
}

/* input paramter = how much buffer is available.
 * output parameter = how much is used. Creates one event log record
 * packed with XTLV information from clients. Contains data from only
 * one container config.
 */
static int
ecounters_buffer_fill(wlc_info_t *wlc, ecounters_job_t *job, uint8 *ptr, uint16 usable_size,
	uint16 *bytes_written, uint16 *attempted_write_len)
{
	bcm_xtlv_t *elt, *i_elt;
	ecounters_stats_types_report_req_t *req;
	struct bcm_xtlvbuf xtlvbuf, local_xtlvbuf;
	uint16 type_idx;
	ecounters_client_info_t *client_info;
	uint16 top_level_entity;

	int rc = BCME_OK;
	ecounters_entity_entry_point fn = NULL;
	bcm_xtlv_opts_t opts = BCM_XTLV_OPTION_ALIGN32;
	uint8 first_time_in_loop = TRUE;
	uint16 container_len = 0;
	wlc_ecounters_info_t *ecounters_data = wlc->ecounters;
	ASSERT(ecounters_data);

	/* job->container_context is already pointing to the start of the config
	 * when this executes for the first time. Start from where we left off.
	 */
	elt = job->container_context;

	/* Should not happen */
	if (elt == NULL) {
		/* Really there is nothing to do here. */
		return BCME_OK;
	}

	/* The data portion of this TLV is configuration request of types.
	 */
	req = (ecounters_stats_types_report_req_t *) elt->data;

	/* fill any data prior to actual stats collection. If none, return
	 * bytes_consumed = 0
	 */

	/* Reserve space for the top level container if any */
	/* use container_len variable for not so good purpose for now */
	if (req->flags & (ECOUNTERS_STATS_TYPES_FLAG_SLICE |
		ECOUNTERS_STATS_TYPES_FLAG_IFACE)) {
		container_len += BCM_XTLV_HDR_SIZE;

		/* So create a local xtlv buffer context to fill in data */
		bcm_xtlv_buf_init(&local_xtlvbuf,
			(uint8 *) ptr, usable_size,
			BCM_XTLV_OPTION_ALIGN32);
	}

	/* The following case should not be hit as the low water mark is about 100
	 * bytes. but just incase...
	 */
	if (usable_size <= container_len) {
		ECOUNTER_ERROR(("Incorrect buffer length, usable_size: %d"
			" Reserved length: %d\n", usable_size, container_len));
		*bytes_written = 0;
		ASSERT(0);
		return BCME_BADLEN;
	}

	/* Generate the XTLV context to pass to clients */
	bcm_xtlv_buf_init(&xtlvbuf, (uint8*) (ptr + container_len),
		usable_size - container_len, BCM_XTLV_OPTION_ALIGN32);

	/* Note that if_index and slice_index are 1 byte payloads */
	if (req->flags & ECOUNTERS_STATS_TYPES_FLAG_IFACE) {
		rc = bcm_xtlv_put_data(&xtlvbuf,
			WL_IFSTATS_XTLV_IF_INDEX,
			(const uint8 *) &req->if_index, 1);

	} else if (req->flags & ECOUNTERS_STATS_TYPES_FLAG_SLICE) {
		uint8 slice_idx;

		/* At this time slice mask contains only one slice at a time. */
		slice_idx = ecounters_get_slice_index(req->slice_mask);
		rc = bcm_xtlv_put_data(&xtlvbuf,
			WL_IFSTATS_XTLV_SLICE_INDEX,
			(const uint8 *) &slice_idx, 1);
	}

	/* Things did not go right, rollback whatever we did and return */
	if (rc) {
		*bytes_written = 0;
		return rc;
	}

	/* Prepare to go in the types */
	/* First time here. Types context not already set. */
	if (job->types_context == NULL) {
		job->types_context = (bcm_xtlv_t *)req->stats_types_req;
		job->types_context_len =
			elt->len -
			OFFSETOF(ecounters_stats_types_report_req_t,
			stats_types_req);
		job->cookie = ECOUNTERS_CLIENT_PARAM_COOKIE_INVALID;
	}

	/* Reuse the i_elt variable for going through the type
	 * The types_context really points to types XTLVs
	 */
	i_elt = job->types_context;
	/* real use of container_len is to see how much data is written
	 * in the container we are forming
	 */
	container_len = bcm_xtlv_buf_len(&xtlvbuf);

	/* Iterate over types mentioned in types context above */
	for (; i_elt != NULL;
		i_elt = bcm_next_xtlv(i_elt,
			&job->types_context_len, opts)) {

		/* call the callback */
		type_idx = (uint16)bcm_xtlv_id(i_elt, opts);
		client_info = &ecounters_data->client_info[type_idx];
		top_level_entity = client_info->top_level_entity;
		fn = ecounters_data->entry_point[top_level_entity];

		/* Call the entry point of the associated entity */
		rc = fn(client_info->stats_type, client_info->statsfn,
			client_info->context, req, &xtlvbuf, &job->cookie,
			i_elt, attempted_write_len);

		if (rc == BCME_BUFTOOSHORT) {
			/* We are going to return from this function now. So
			 * add lengths of all reserved items prior
			 * to entering the for loop. This is how much we need
			 * when we are called the next time
			 */
			*attempted_write_len += container_len;

			/* also include space for top level containers */
			if (req->flags & (ECOUNTERS_STATS_TYPES_FLAG_SLICE |
				ECOUNTERS_STATS_TYPES_FLAG_IFACE)) {
				/* Length of header reserved for slice container
				 * interface container.
				 */
				*attempted_write_len += BCM_XTLV_HDR_SIZE;
			}

			if (first_time_in_loop == TRUE &&
				/* there was nothing in the buffer? */
				(bcm_xtlv_buf_len(&xtlvbuf) == container_len)) {

				/* Roll back everything we attempted to write */
				*bytes_written = 0;

				return rc;
			}
			else {
				/* Its time to save the context so the callback
				 * can be called again.
				 */
				break;
			}
		} else if (rc == BCME_NOMEM) {
			job->cookie = ECOUNTERS_CLIENT_PARAM_COOKIE_INVALID;
			rc = BCME_OK;
			continue;
		}
		/* The framework understands BCME_TOOSHORT, BCME_NOMEM, and BCME_OK
		 * If the client returns BCME_ERROR or any other error values, there nothing
		 * the framework can do. Any error logging is delegated to the client function
		 * Treat rc != (BCME_TOOSHORT, BCME_NOMEM, BCME_OK) as BCME_OK
		 * This means that the framework gave a chance to collect stats but the client
		 * reported some other error values. Something went wrong in the client but
		 * its time to move on.
		 */

		/* The previous call succeeded with BCME_OK return value.
		 * So the cookie can be safely reinited.
		 */
		job->cookie = ECOUNTERS_CLIENT_PARAM_COOKIE_INVALID;
		first_time_in_loop = FALSE;
	}

	/* We are done. Always note where we left off
	 * i_elt could be NULL if all request types are processed.
	 * i_elt could also point to the last type that was unsuccessfully
	 * processed.
	 */
	job->types_context = i_elt;
	/* Advancement to the next container is done in the caller function */

	/* Complete the container. Report how much data is written */
	container_len = bcm_xtlv_buf_len(&xtlvbuf);
	if (req->flags & (ECOUNTERS_STATS_TYPES_FLAG_SLICE |
		ECOUNTERS_STATS_TYPES_FLAG_IFACE)) {

		uint16 type;

		type = (req->flags & ECOUNTERS_STATS_TYPES_FLAG_IFACE) ?
			WL_IFSTATS_XTLV_IF : WL_IFSTATS_XTLV_WL_SLICE;

		/* Simply fill in type and length in the container.
		 * This will succeed.
		 */
		(void) bcm_xtlv_put_data(&local_xtlvbuf, type, NULL, container_len);

		/* total amount of data written */
		container_len += BCM_XTLV_HDR_SIZE;
	}
	*bytes_written = container_len;

	return rc;
}

/* Terminate all jobs of certain reason type. */
int
ecounters_user_job_type_terminate(wlc_info_t *wlc, uint16 type, uint32 sub_reason)
{
	ecounters_job_t *job, *free_job, *prev;
	ecounters_user_job_t *euj;
	wlc_ecounters_info_t *ecounters_data = wlc->ecounters;
	ASSERT(ecounters_data != NULL);
	job = ecounters_data->head;
	prev = NULL;

	if (job == NULL) {
		return BCME_NOTFOUND;
	}

	ECOUNTER_INFORM(("Time: %u, Ecounters job terminate. head: 0x%x, tail: 0x%x, "
		"job_queue_len: %d\n", (uint32)OSL_SYSUPTIME(),
		(uint32)ecounters_data->head, (uint32)ecounters_data->tail,
		(uint32)ecounters_data->job_queue_len));

	while (job) {
		if (((type == ECOUNTERS_WILDCARD_REASON) || (job->euj.reason == type)) &&
			((sub_reason == ECOUNTERS_WILDCARD_SUB_REASON) ||
				(job->euj.sub_reason_code == sub_reason))) {
				ASSERT(ecounters_data->job_queue_len);
				ecounters_data->job_queue_len--;
				free_job = job;

				if (job == ecounters_data->head) {
					ecounters_data->head = job->next;
				} else if (prev) {
					prev->next = job->next;
				} else {
					ASSERT(0);
				}

				job = job->next;
				euj = &free_job->euj;
				euj->job_status = ECOUNTERS_USER_JOB_STATUS_ABORTED;

				/* Job has finished. Then call the callback */
				if (euj->completion_fn) {
					euj->completion_fn(euj->completion_arg, euj);
				}
				ecounters_user_job_free(wlc,
					(ecounters_user_job_t *)free_job);
				continue;
			}

		/* Fetch next job */
		prev = job;
		job = job->next;
	}

	ecounters_data->tail = prev;

	/* if there are no jobs, stop the zero delay timer */
	if (ecounters_data->head == NULL) {
		timer_stop(ecounters_data->zero_delay_timer);
	}

	return BCME_OK;
}

/* constructor and destructor for a work item
 * Allocate a full ecounters_job_t structure but return pointer to
 * work item only.
 */
ecounters_user_job_t *
ecounters_user_job_create(wlc_info_t *wlc)
{
	ecounters_user_job_t * euj;
	euj = (ecounters_user_job_t *) MALLOC(wlc->osh,
			sizeof(ecounters_job_t));

	if (euj == NULL) {
		ECOUNTER_ERROR(("Ecounters user job could not be created."
					"Out of heap space\n"));
	}

	return euj;
}

void
ecounters_user_job_free(wlc_info_t *wlc, ecounters_user_job_t *euj)
{

	wlc_ecounters_info_t *ecounters_data = wlc->ecounters;
		ASSERT(ecounters_data != NULL);
	MFREE(ecounters_data->osh, euj, sizeof(ecounters_job_t));
}

/* Timer based ecounters */
/* No graceful stopping. Stop immediately. */
static
int ecounters_timer_triggered_stop(wlc_info_t *wlc)
{

	ecounters_timer_triggered_info_t *ecounters_timer_triggered;
	wlc_ecounters_info_t *ecounters_data = wlc->ecounters;
	ASSERT(ecounters_data);

	ecounters_timer_triggered =	wlc->ecounters->ecounters_timer_triggered;
	if (!ecounters_timer_triggered) {
		ECOUNTER_ERROR(("Ecounters stop without valid configuration\n"));
		return BCME_ERROR;
	}

	/* We are done or told to stop. Free all associated memories
	 * stay quiet.
	 * Check timer_desc since immediate stats reporting can cause ecounters_stop()
	 * when a timer was never even started. True for immediate stats reporting with
	 * timeout = 0 config.
	 */
	if (ecounters_timer_triggered->timer_desc != NULL) {
		timer_destroy(ecounters_timer_triggered->timer_desc);
		ecounters_timer_triggered->timer_desc = NULL;
	}

	ecounters_timer_triggered->ecounter_active = FALSE;
#ifndef AP
	/* ecounters timer triggered is stopped. unregister suspend resume */
	ecounters_suspend_unregister(wlc, ECOUNTERS_TRIGGER_REASON_TIMER);
#endif
	/* Free all associated memories */
	if (wlc->ecounters->ecounters_timer_triggered->config != NULL)
	{
		MFREE(ecounters_data->osh, wlc->ecounters->ecounters_timer_triggered->config,
				ecounters_timer_triggered->config->len);
	}
	if (wlc->ecounters->ecounters_timer_triggered != NULL)
	{
		MFREE(ecounters_data->osh, wlc->ecounters->ecounters_timer_triggered,
				sizeof(ecounters_timer_triggered_info_t));
		wlc->ecounters->ecounters_timer_triggered = NULL;
	}
	return BCME_OK;
}

bool
ecounters_compact_enabled(wlc_info_t* wlc)
{
	return ECOUNTERS_ENAB(wlc) ? wlc->ecounters->ecounters_compact : FALSE;
}

/* Called by config reporting timer ( typically 5 seconds) */
static void
ecounters_timer_triggered_event(bcm_timer_t *timer)
{
	ecounters_user_job_t *euj;
	ecounters_timer_based_config_t *config;
	ecounters_timer_triggered_info_t *ecounters_timer_config;
	wlc_info_t *wlc = (wlc_info_t*)timer_get_context(timer);
	wlc_ecounters_info_t *ecounters_data = wlc->ecounters;
	ASSERT(ecounters_data);

	ecounters_timer_config =
		(ecounters_timer_triggered_info_t *)ecounters_data->ecounters_timer_triggered;

	/* Reuse config variable from above */
	config = ecounters_timer_config->config;

	/* Trigger reporting of stats */
	/* Jobs are short lived so malloc them on the heap */
	euj = ecounters_user_job_create(wlc);

	if (euj == NULL) {
		goto fail;
	}
	euj->logset = config->logset;
	euj->reason = ECOUNTERS_TRIGGER_REASON_TIMER;
	euj->options_mask = ECOUNTERS_USER_JOB_OPTION_BE;
	euj->job_status = ECOUNTERS_USER_JOB_STATUS_NEW;
	euj->active_config = config->ecounters_xtlvs;
	euj->active_config_len =
		config->len - OFFSETOF(ecounters_timer_based_config_t, ecounters_xtlvs);

	euj->completion_fn = BCM_FUNC_PTR(ecounters_timer_triggered_completion_fn);
	euj->completion_arg = timer_get_context(timer);

	/* Issues in scheduling a job, bail out */
	if (ecounters_user_job_schedule(wlc, euj)) {
		goto fail;
	}

	return;
fail:
	if (euj) {
		ecounters_user_job_free(wlc, euj);
	}

}

static int
ecounters_timer_periodic_event(void  *arg)
{
	uint i;
	wlc_info_t *wlc = (wlc_info_t*) arg;
	wlc_ecounters_info_t *ecounters_data = wlc->ecounters;

	if (!ecounters_data) {

		return BCME_ERROR;
	}

	/* invoke all registered periodic callbacks */
	for (i = 0; i < ECOUNTERS_CLIENT_MAX; i++) {
		ecounters_client_info_t *client = &ecounters_data->client_info[i];

		if (client->periodicfn != NULL) {
			ecounters_entity_entry_point fn =
				ecounters_data->entry_point[client->top_level_entity];
			uint32 cookie = ECOUNTERS_CLIENT_PARAM_COOKIE_INVALID;
			uint32 *cookiep;

			/* NULL cookie implies timer stopped callback */
			cookiep = ecounters_data->ecounters_timer_triggered->ecounter_active
				== FALSE ? NULL : &cookie;

			fn(client->stats_type, client->periodicfn, client->context,
					NULL, NULL, cookiep, NULL, NULL);
		}
	}

	return BCME_OK;
}

static int
ecounters_timer_triggered_completion_fn(void *arg, ecounters_user_job_t *euj)
{
	ecounters_timer_triggered_info_t *timer_ecounters;
	ecounters_timer_based_config_t *config;

	wlc_info_t *wlc = (wlc_info_t *)arg;
	wlc_ecounters_info_t *ecounters_data = wlc->ecounters;
	ASSERT(ecounters_data != NULL);

	timer_ecounters = ecounters_data->ecounters_timer_triggered;

	/* Original configuration that came from the host */
	config = timer_ecounters->config;

	/* this is job completion notification for timer based ecounters.
	 * Do ending rituals.
	 */
	if ((euj->job_status == ECOUNTERS_USER_JOB_STATUS_COMPLETED) &&
		(config->num_reports) &&
		(++timer_ecounters->num_reports_sent >= config->num_reports)) {
		/* We are done. Now free timer based ecounters data structures */
		ecounters_timer_triggered_stop(wlc);
	}

	return BCME_OK;
}

/* With timer based ecounters, if a new configuration is pushed by the host,
 * the old configuration must be disabled first.
 */
int
ecounters_timer_triggered_config(wlc_info_t *wlc, void *params, uint32 p_len)
{
	int rc = BCME_OK;
	ecounters_timer_based_config_t *config;
	ecounters_user_job_t *euj = NULL;
	ecounters_timer_triggered_info_t *ecounters_timer_triggered = NULL;
	wlc_ecounters_info_t *ecounters_data = wlc->ecounters;
	ASSERT(ecounters_data != NULL);

	/* Param is at word boundary. Do some sanity checks on the parameters passed
	 * in before copying.
	 */
	config = (ecounters_timer_based_config_t *)params;

	/* length check, config->len is entire length of fixed and variable fields */
	if (p_len < OFFSETOF(ecounters_timer_based_config_t, ecounters_xtlvs) ||
		p_len < config->len) {
		rc = BCME_BUFTOOSHORT;
		goto fail;
	}

	/* check if there is version mismatch or struct len is too short */
	if (config->version != ECOUNTERS_VERSION) {
		rc = BCME_VERSION;
		goto fail;
	}

	if (config->len < OFFSETOF(ecounters_timer_based_config_t, ecounters_xtlvs)) {
		rc = BCME_BADARG;
		goto fail;
	}

	/* Is a request to disable config */
	if (config->logset == 0 && config->reporting_period == 0 && config->num_reports == 0) {

		/* This is a stop command to stop timer based ecounters. All jobs
		 * of type timer triggered need to be stopped.
		 */
		/* Ask the framework to kill a job of this type if there is one already
		 * scheduled. Killing a job should not matter. All state information
		 * stored in jobs will be gone.
		 * No graceful stopping. Stop immediately.
		 */
		ecounters_user_job_type_terminate(wlc, ECOUNTERS_TRIGGER_REASON_TIMER,
			ECOUNTERS_WILDCARD_SUB_REASON);
		return ecounters_timer_triggered_stop(wlc);
	}

	/* If we came here, check if logset and reporting are non-zero */
	if (config->logset == 0) {
		rc = BCME_BADARG;
		goto fail;
	}

	/* If reporting period is 0, then ecounters are executed form watchdog context */
	if ((ecounters_get_wd_interval() == 0) && (config->reporting_period == 0)) {
		rc = BCME_BADARG;
		goto fail;
	}

	/* There is already a config? */
	if (wlc->ecounters->ecounters_timer_triggered) {
		rc = BCME_BUSY;
		goto fail;
	}

#if defined(EVENT_LOG_COMPILE) & !defined(EVENT_LOG_NIC)
	if ((rc = event_log_set_is_valid(config->logset)) != BCME_OK) {
		goto fail;
	}
#endif /* EVENT_LOG_COMPILE */ /* EVENT_LOG_NIC */

	/* Allocate memories when a new configuration is received */
	wlc->ecounters->ecounters_timer_triggered = (ecounters_timer_triggered_info_t*)
		MALLOCZ(ecounters_data->osh, sizeof(ecounters_timer_triggered_info_t));

	if (wlc->ecounters->ecounters_timer_triggered == NULL) {
		rc = BCME_NOMEM;
		goto fail;
	}

	/* copy to local variable to make accessing easy */

	ecounters_timer_triggered = ecounters_data->ecounters_timer_triggered;

	ecounters_timer_triggered->config = (ecounters_timer_based_config_t *)
		MALLOCZ(ecounters_data->osh, config->len);

	if (ecounters_timer_triggered->config == NULL) {
		rc = BCME_NOMEM;
		goto fail_config;
	}

	/* copy the params */
	memcpy((uint8*)ecounters_timer_triggered->config, params, config->len);

	/* For identification purposes */
	ecounters_timer_triggered->trigger_type = ECOUNTERS_TRIGGER_TYPE_TIMER;

	/* Reuse config variable from above */
	config = ecounters_timer_triggered->config;

	/* process ecounters config */
	rc = ecounters_config_process(wlc, config->ecounters_xtlvs,
		config->len - OFFSETOF(ecounters_timer_based_config_t, ecounters_xtlvs));

	if (rc) {

		goto fail_config;
	}

	/* Trigger reporting of stats */
	/* work items are short lived so malloc them on the heap */
	euj = ecounters_user_job_create(wlc);

	if (euj == NULL) {
		rc = BCME_ERROR;
		goto fail_config;
	}
	euj->logset = config->logset;
	euj->reason = ECOUNTERS_TRIGGER_REASON_TIMER;
	euj->options_mask = ECOUNTERS_USER_JOB_OPTION_BE; /* Best effort */
	euj->job_status = ECOUNTERS_USER_JOB_STATUS_NEW;
	euj->active_config = config->ecounters_xtlvs;
	euj->active_config_len =
		config->len - OFFSETOF(ecounters_timer_based_config_t, ecounters_xtlvs);

	euj->completion_fn = BCM_FUNC_PTR(ecounters_timer_triggered_completion_fn);
	euj->completion_arg = wlc;

	/* Trigger reporting of first set of stats */
	/* Issues in scheduling a job, bail out */
	rc = ecounters_user_job_schedule(wlc, euj);
	if (rc != BCME_OK) {
		goto fail_config;
	}

	/* Get the timer descriptor for periodic reporting if num_reports != 1 as
	 * the first report is already scheduled above.
	 */
	if ((config->num_reports != 1) && (config->reporting_period != 0)) {

		if (ecounters_timer_triggered->timer_desc == NULL)
		{
			ecounters_timer_triggered->timer_desc =
			timer_create(wlc->osh, ecounters_timer_triggered_event, wlc);
			if (ecounters_timer_triggered->timer_desc == NULL)
			{
				rc = BCME_ERROR;
				goto fail_config;
			}
		}
		timer_start_ms(ecounters_timer_triggered->timer_desc,
				config->reporting_period*MSECS_PER_SEC, TRUE);

		/* invoke callback to notify ecounters starting */
		ecounters_timer_periodic_event(wlc);
	}

	ecounters_timer_triggered->ecounter_active = TRUE;
#ifndef AP
	/* Job scheduling succeeded. Register suspend resume */
	ecounters_suspend_register(wlc, ECOUNTERS_TRIGGER_REASON_TIMER,
		BCM_FUNC_PTR(ecounters_timer_suspend_fn), wlc);
#endif
	return BCME_OK;

fail_config:
	if (wlc->ecounters->ecounters_timer_triggered->config) {
		MFREE(ecounters_data->osh, wlc->ecounters->ecounters_timer_triggered->config,
				p_len);
	}
	if (wlc->ecounters->ecounters_timer_triggered) {
		MFREE(ecounters_data->osh, wlc->ecounters->ecounters_timer_triggered,
		sizeof(ecounters_timer_triggered_info_t));
	}
	if (euj) {
		ecounters_user_job_free(wlc, euj);
	}

fail:
	return rc;
}

#ifndef AP
static int ecounters_timer_suspend_fn(uint8 *flag, uint8 set, void *context)
{
	int rc = BCME_OK;
	wlc_info_t *wlc = (wlc_info_t *)context;

	ecounters_timer_triggered_info_t *ctx;
	wlc_ecounters_info_t *ecounters_data = wlc->ecounters;
	ASSERT(ecounters_data);

	ctx = ecounters_data->ecounters_timer_triggered;

	/* Actually, ecounters_timer_triggered->timer_desc == NULL
	 * and ecounters_timer_triggered->config != NULL => timer based
	 * ecounters suspended. If both are non-NULL, timer based
	 * ecounters is active.
	 * if ecounters_timer_triggered->config == NULL, ecounters is
	 * stopped
	 * Also, there is clear distinction between ecounters stopped
	 * and ecounters suspended. Suspension => configuration
	 * parameters are retained. stopped => all configuration memories
	 * are released. All control data structures are also released.
	 */

	if ((ctx == NULL) ||
		(ctx->config == NULL)) {
		ECOUNTER_ERROR(("Timer ecounters already stopped."
			" suspend operation failed\n"));
		return BCME_DISABLED;
	}

	/* If config is null, we are truely suspended */
	/* set == false => this is a get operation */
	if (set == FALSE) {
		*flag = !ctx->ecounter_active;
		return BCME_OK;
	}

	/* Set operation */
	/* suspend */
	if (*flag) {
		if (!ctx->ecounter_active) {
			/* Already suspended */
			ECOUNTER_ERROR(("Timer ecounters already suspended\n"));
			return BCME_OK;
		}

		/* Terminate any outstanding job of this type */
		ecounters_user_job_type_terminate(wlc, ECOUNTERS_TRIGGER_REASON_TIMER,
			ECOUNTERS_WILDCARD_SUB_REASON);

		/* Detach from the one second timer */
		if (ctx->timer_desc != NULL) {
			timer_destroy(ctx->timer_desc);
			ctx->timer_desc = NULL;
		}
		ctx->ecounter_active = FALSE;
	} else {
		/* Already resumed */
		if (ctx->ecounter_active) {
			ECOUNTER_ERROR(("Timer ecounters already resumed\n"));
			return BCME_OK;
		}

		if (ctx->config->reporting_period != 0) {
			if ((ctx->timer_desc == NULL))
				ctx->timer_desc =
					wl_init_timer(ecounters_data->wl,
						ecounters_timer_triggered_event,
						wlc, "ecntr_config");

			if (ctx->timer_desc == NULL)
			{
				rc = BCME_ERROR;
				goto fail_resume;
			}

		}

		timer_start_ms(ctx->timer_desc,
				ctx->config->reporting_period*MSECS_PER_SEC, TRUE);

		ecounters_timer_periodic_event(wlc);
		ecounters_timer_triggered_event(wlc);

		ctx->ecounter_active = TRUE;
	}

	return BCME_OK;

fail_resume:
	ECOUNTER_ERROR(("Failed to attach/resume timer based ecounters\n"));

	/* Detach from the one second timer */
	if (ctx->timer_desc != NULL) {
		timer_stop(ctx->timer_desc);
	}
	return rc;
}
#endif /* AP */

uint32 BCMRAMFN(ecounters_get_wd_interval)(void)
{
	return ECOUNTERS_WATCHDOG_INTERVAL;
}

/* Mapping done which is implied as below
* ECMASK --> CORE UNIT
* ECOUNTERS_STATS_TYPES_SLICE_MASK_SLICE0 [0x01]	 --> MAC_CORE_UNIT_0 [0]
* ECOUNTERS_STATS_TYPES_SLICE_MASK_SLICE1 [0x02]	 --> MAC_CORE_UNIT_1 [1]
* ECOUNTERS_STATS_TYPES_SLICE_MASK_SLICE_SC [0x04]	 --> SCAN_CORE_UNIT [2]
* so using a general loop below for to get slice_index.
* By default ECOUNTERS_STATS_TYPES_SLICE_MASK_SLICE0 will be passed.
*/
int
ecounters_get_slice_index(uint16 slice_mask)
{
	uint16 i = 1;
	uint8 slice_index = 0;

	if (slice_mask != 0) {
		/* slice index to report
		 * A uint16 mask has at most 16 bit positions. We cap slice_index at 16
		 * to guarantee loop termination in case of malformed or unexpected input.
		 */
		while (!(i & slice_mask) && (slice_index < 16)) {
			i = i << 1;
			++slice_index;
		}
	} else {
		ECOUNTER_ERROR(("ecounters_get_slice_index: slice_mask is 0, defaulting to "
			"SLICE0\n"));
	}

	return slice_index;
}

#ifdef BCMDBG
static int
BCMPAGEABLEFN(wlc_dump_ecounters)(void *ctx, struct bcmstrbuf *b)
{
	uint8 i;
	wlc_ecounters_info_t *ecounters_data = ctx;
	BCM_REFERENCE(ecounters_data);
	bcm_bprintf(b, "\n");

	for (i = 0; i < ECOUNTERS_CLIENT_MAX; i++) {
		bcm_bprintf(b, "%d:%d   ", i, ecounters_data->client_info[i].stats_type);
		if (i%10 == 0) bcm_bprintf(b, "\n");
	}
	bcm_bprintf(b, "last exec time:%d\n", ecounters_data->ecounters_execute_last_time);

return BCME_OK;
}
#endif /* BCMDBG */
