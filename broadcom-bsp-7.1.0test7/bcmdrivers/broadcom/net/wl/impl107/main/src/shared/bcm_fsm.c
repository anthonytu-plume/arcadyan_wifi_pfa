/*
 * Generic finite state machine (fsm) support
 * Broadcom 802.11 firmware/driver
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
 * $Id: bcm_fsm.c 850315 2025-01-11 15:55:00Z $
 */

#include <typedefs.h>
#include <bcmdefs.h>

#ifndef BCMDRIVER
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#endif /* !BCMDRIVER */

#include <bcmutils.h>
#include <bcm_fsm.h>

#ifdef BCMDRIVER
#include <bcm_timers.h>
#endif /* BCMDRIVER */
#include <wlc_utils.h>

#define FSM_FLAG_NONE		0x00000000u
#define FSM_FLAG_VALID		0x00000001u /* fsm is valid */
#define FSM_FLAG_ASYNC_CTX	0x00000002u /* in async ctx */
#define FSM_FLAG_EVQCB_ENT	0x00000004u /* queue entry is callback only */
#define FSM_FLAG_IN_EVH		0x00000008u /* in event handler or callback */
#define FSM_FLAG_TIMER_ACTIVE	0x00000010u /* timer is active */
#define FSM_FLAG_ST_CH_ENT	0x00000020u /* evq ent has st change cb */
#define FSM_FLAG_ALLOC_DATA	0x00000040u /* post/async data allocated here */
#define FSM_FLAG_NO_TRANSITION	0x00000080u /* pause q@evt that causes a transition */
typedef uint32 fsm_flags_t;

/* time resolution support */
#ifdef BCMDRIVER
#define FSM_TIMER_RES_NS	1u	/* nano sec */
#define FSM_DELAY_TO_TICKS(x)	x	/* 1:1 */
#ifdef BCM_FSM_USE_OSL
typedef bcm_timer_t bcm_fsm_timer_t;
#endif /* BCM_FSM_USE_OSL */
#else
#define FSM_TIMER_RES_NS	1000000u	/* milli sec */
#define FSM_DELAY_TO_TICKS(x)	((x) / FSM_TIMER_RES_NS)
#endif /* BCMDRIVER */

#define FSM_MAX_DELAY		0xffffffffffffffffull
#define FSM_VALID(fsm) (fsm && (fsm->flags & FSM_FLAG_VALID))

/* convenience typedefs/macros */
typedef bcm_fsm_event_handler_info_t fsm_evh_info_t;
typedef bcm_fsm_state_handler_info_t fsm_sth_info_t;

/* event queue callback entry (not an event) */
struct fsm_evq_cb_info {
	bcm_fsm_async_callback_t cb;
	bcm_fsm_options_t options;
	void *arg;
	uint arg_len;
};
typedef struct fsm_evq_cb_info fsm_evq_cb_info_t;

/* event queue entry - both for posting events and callbacks */
struct fsm_evq_ent {
	struct fsm_evq_ent	*next;		/* next event */
	bcm_fsm_time_t		t_disp;		/* dispatch time */
	fsm_flags_t		flags;		/* internal flags */
	bcm_fsm_counter_t	n_st_ch;	/* state change epoch */
	union {
		bcm_fsm_event_post_info_t *pi;	/* posted info */
		fsm_evq_cb_info_t *cbi;		/* callback info */
	} u;
};
typedef struct fsm_evq_ent fsm_evq_ent_t;

/* private fsm data */
struct bcm_fsm {
	bcm_fsm_ctx_t		*ctx;	/* user context */
	fsm_flags_t		flags;	/* internal flags */
	bcm_fsm_state_t		state;	/* current state */
	uint16			id;	/* id for fsm */
	const char		*name;	/* a name for fsm */
	bcm_fsm_counters_t	*cnt;	/* fsm counters */
	bcm_fsm_timer_t		*timer;	/* timer for async processing */
	fsm_evq_ent_t		*evq_head;	/* event queue */
	const fsm_evh_info_t	*cur_evhi;	/* current event handler */
	bcm_fsm_time_t		create_time;	/* fsm creation time */

	/* configuration */
	bcm_fsm_params_t	*params;	/* fsm parameters */
	const fsm_evh_info_t	*evhi;		/* event handlers */
	uint16			n_evhi;		/* number of event handlers */
	uint16			n_sthi;		/* number of state handlers */
	const fsm_sth_info_t	*sthi;		/* state handler info       */
	bcm_fsm_t		*child;		/* child fsm, if any */
};

/* struct allows single alloc of fsm data - used for creation only */
struct fsm_block_alloc {
	bcm_fsm_t		fsm;		/* top level fsm structure */
	bcm_fsm_params_t	params;		/* fsm params */
	bcm_fsm_counters_t	cnt;		/* counters */
#if !defined(BCM_FSM_USE_OSL)
	bcm_fsm_alloc_info_t	alloc_info;	/* allocation info */
	bcm_fsm_timer_info_t	timer_info;	/* timer info */
#endif /* BCM_FSM_USE_OSL */
};
typedef struct fsm_block_alloc fsm_block_alloc_t;

/* internal prototypes */
static int fsm_validate_state(bcm_fsm_t *fsm, bcm_fsm_state_t state);

#ifdef BCM_FSM_USE_OSL
#define fsm_alloc(_fsm, _sz) MALLOCZ((_fsm)->params->osh, _sz)
#else
static void* fsm_alloc(bcm_fsm_t *fsm, uint sz);
#endif /* BCM_FSM_USE_OSL */

static void fsm_free(bcm_fsm_t *fsm, void **p, uint sz);
static int fsm_alloc_evq_ent(bcm_fsm_t *fsm, fsm_flags_t flags, uint data_len,
	bcm_fsm_time_t t_disp, fsm_evq_ent_t **out_evq_ent);
static void fsm_free_evq_ent(bcm_fsm_t *fsm, fsm_evq_ent_t **in_evq_ent);
static void fsm_free_evq(bcm_fsm_t *fsm, fsm_evq_ent_t **head);
static int fsm_find_evhi(bcm_fsm_t *fsm, bcm_fsm_state_t s,
	bcm_fsm_event_t e, const fsm_evh_info_t **evhi);
static void fsm_insert_evq_ent(bcm_fsm_t *fsm, fsm_evq_ent_t *evq_ent);
static int fsm_insert_event(bcm_fsm_t *fsm, const bcm_fsm_event_post_info_t *pi,
	uint64 delay, bcm_fsm_time_t *now);
static int fsm_dispatch_event(bcm_fsm_t *fsm,
	const bcm_fsm_event_post_info_t *pi, const fsm_evh_info_t *evhi);
static const fsm_sth_info_t* fsm_find_sthi(bcm_fsm_t *fsm);
static int fsm_set_timer(bcm_fsm_t *fsm, uint64 delay);

static uint64 fsm_get_min_delay(bcm_fsm_t *fsm, bcm_fsm_time_t now);
static void fsm_async_proc(bcm_fsm_t *fsm);
static int fsm_async(bcm_fsm_t *fsm, fsm_flags_t flags,
	bcm_fsm_options_t options, bcm_fsm_async_callback_t cb,
	void *arg, uint arg_len, uint64 delay);

#ifdef BCM_FSM_USE_OSL
#define fsm_get_time(_fsm) (OSL_SYSUPTIME_US() * 1000) //OSL_TIME_NS()
static void fsm_async_timer_cb(bcm_timer_t *timer);
#else
static bcm_fsm_time_t fsm_get_time(bcm_fsm_t *fsm);
#endif /* BCM_FSM_USE_OSL */

/* logging support */
#ifdef BCM_FSM_DEBUG
static bcm_fsm_time_t fsm_get_log_time(bcm_fsm_t *fsm, uint32 *hi, uint32 *lo);
static char fsm_ll2c(bcm_fsm_log_level_t ll);

#define FSM_LOG_BUF_SZ 128
static void
fsm_log(bcm_fsm_t *fsm, bcm_fsm_log_level_t ll,
	const char *fmt, ...)
{
	va_list args;
	bcm_fsm_log_func_t log_func;
	uint32 now_sec = 0;
	uint32 now_usec = 0;
	bcm_fsm_log_level_t fsm_ll;
	char buf[FSM_LOG_BUF_SZ];
	uint len = 0;
	bool log_enab;

	if (!FSM_VALID(fsm)) {
		goto done;
	}

	fsm_ll = fsm->params->log_level;
	log_func = fsm->params->log_func;

	log_enab = ((fsm->params->options & BCM_FSM_LOG_ENAB) != 0) &&
		(fsm_ll != BCM_FSM_LOG_NONE) && (ll != BCM_FSM_LOG_NONE) &&
		(log_func != NULL) && (fsm_ll >= ll);
	if (!log_enab) {
		goto done;
	}
	if (fsm->params->options & BCM_FSM_LOG_FSM_TIME) {
		(void)fsm_get_log_time(fsm, &now_sec, &now_usec);
		len = snprintf(buf, sizeof(buf),  "%u.%10u %c %s:%u - ", now_sec, now_usec,
		        fsm_ll2c(ll), fsm->name ? fsm->name : "", fsm->id);
	} else {
		len = snprintf(buf, sizeof(buf),  "%c %s:%u - ", fsm_ll2c(ll),
		        fsm->name ? fsm->name : "", fsm->id);
	}

	va_start(args, fmt);
	vsnprintf(&buf[len], sizeof(buf) - len, fmt, args);
	va_end(args);
	buf[FSM_LOG_BUF_SZ - 1] = 0;

	log_func(fsm->params->ctx, "%s", buf);
done:;
}

static const char fsm_name_na[] = "NA";			/* user name table not registered */
static const char fsm_name_unknown[] = "Unknown";	/* unable to find name from id */

static const char*
fsm_lookup_name(const bcm_fsm_name_t *entry, uint16 num_entry, uint16 id)
{
	int i;

	for (i = 0; i < num_entry; i++) {
		if (entry[i].id == id) {
			return entry[i].name;
		}
	}
	return fsm_name_unknown;
}

const char*
fsm_event_name(bcm_fsm_t *fsm, bcm_fsm_event_t event)
{
	if (FSM_VALID(fsm) && fsm->params->event_names) {
		return fsm_lookup_name(fsm->params->event_names,
			fsm->params->num_events, event);
	}
	return fsm_name_na;
}

const char*
fsm_state_name(bcm_fsm_t *fsm, bcm_fsm_state_t state)
{
	if (FSM_VALID(fsm) && fsm->params->state_names) {
		return fsm_lookup_name(fsm->params->state_names,
			fsm->params->num_states, state);
	}
	return fsm_name_na;
}

#define FSM_LOG(fsm, level, fmt, ...) fsm_log(fsm, \
	BCM_FSM_LOG_ ## level, fmt,  ## __VA_ARGS__)
#else
#define FSM_LOG(fsm, level, fmt, ...)
#endif /* BCM_FSM_DEBUG */

#if !defined(BCM_FSM_USE_OSL)
/* allocate memory using callbacks w/o osl */
static void*
fsm_alloc(bcm_fsm_t *fsm, uint sz)
{
	bcm_fsm_alloc_fn_t alloc = fsm->params->alloc_info->alloc;
	void *ctx = fsm->params->alloc_info->ctx;
	void *p =  alloc(ctx, sz);

	/* clear memory if allocator doesn't */
	if ((p != NULL) &&
		!(fsm->params->options & BCM_FSM_ZERO_ALLOC)) {
		bzero(p, sz);
	}

	FSM_LOG(fsm, TRC2, "alloc: exit %p\n", p);
	return p;
}
#endif /* !BCM_FSM_USE_OSL */

/* free memory */
static void
fsm_free(bcm_fsm_t *fsm, void **p, uint sz)
{
	FSM_LOG(fsm, TRC2, "free: enter %p\n", p);
	if (p && *p) {
#ifdef BCM_FSM_USE_OSL
		MFREE(fsm->params->osh, *p, sz);
#else
		bcm_fsm_free_fn_t free_fn = fsm->params->alloc_info->free;
		void *ctx = fsm->params->alloc_info->ctx;
		free_fn(ctx, *p, sz);
		*p = NULL;
#endif /* BCM_FSM_USE_OSL */
	}
}

/* find event handler info */
static int
fsm_find_evhi(bcm_fsm_t *fsm, bcm_fsm_state_t s, bcm_fsm_event_t e,
	const fsm_evh_info_t **evhi)
{
	const fsm_evh_info_t *cur_hi = fsm->evhi;
	const fsm_evh_info_t *hi = NULL;
	bool s_found = FALSE;
	bool e_found = FALSE;
	int err = BCME_OK;
	uint i;

	*evhi = NULL;
	for (i = 0; i < fsm->n_evhi; ++i, ++cur_hi) {
		if (
#ifdef BCMFUZZ /* ignore state and force event processing */
			TRUE &&
#else
			((cur_hi->options & BCM_FSM_ANY_STATE) || (cur_hi->state == s)) &&
#endif /* BCMFUZZ */
			(cur_hi->event == e)) {
			hi = cur_hi;
			s_found = e_found = TRUE;
			break;
		} else {
			s_found = s_found || (cur_hi->state == s);
			e_found = e_found || (cur_hi->event == e);
		}
	}

	if (hi != NULL) {
		*evhi = hi;
	} else if (!s_found && !e_found) {
		err = BCM_FSM_E_NO_HANDLER;
	} else if (!e_found) {
		err = BCM_FSM_E_INVALID_EVENT;
	} else if (!s_found) {
		err = BCM_FSM_E_INVALID_STATE;
	} else {
		err = BCM_FSM_E_BAD_TRANSITION; /* found both, but no match */
	}

	FSM_LOG(fsm, TRC2, "find handler: handler %p[s:%u, e:%u], exit status %d\n",
		*evhi, s, e, err);
	return err;
}

/* find the state handler info for current fsm state */
static const fsm_sth_info_t*
fsm_find_sthi(bcm_fsm_t *fsm)
{
	const fsm_sth_info_t *sthi = NULL;
	const fsm_sth_info_t *cur_sthi = fsm->sthi;
	uint i;

	for (i = 0; i < fsm->n_sthi; ++i, ++cur_sthi) {
		if (cur_sthi->state == fsm->state) {
			sthi = cur_sthi;
			break;
		}
	}

	return sthi;
}

/* compute delay to first entry in evt q */
static uint64
fsm_get_min_delay(bcm_fsm_t *fsm, bcm_fsm_time_t now)
{
	fsm_evq_ent_t *evq_ent = fsm->evq_head;
	uint64 delay = 0;

	if (!evq_ent) {
		delay = FSM_MAX_DELAY;
	} else if (evq_ent->t_disp > now) {
		delay = evq_ent->t_disp - now;
	}

	FSM_LOG(fsm, TRC, "get min delay@%p: exit status %u.%u\n", evq_ent,
		(uint32)(delay >> 32u), (uint32)(delay & 0xffffffffu));
	return delay;
}

#if !defined(BCM_FSM_USE_OSL)
/* get the time using callbacks */
static bcm_fsm_time_t
fsm_get_time(bcm_fsm_t *fsm)
{
	bcm_fsm_timer_info_t *ti;
	int err = BCME_OK;
	bcm_fsm_time_t now = 0u;

	ti = fsm->params->timer_info;
	if (!ti || !ti->get_time) {
		err = BCM_FSM_E_NO_TIMER_INFO;
		goto done;
	}

	/* get time adjust based on creation time so there is no  rollover */
	now = ti->get_time(ti->ctx) - fsm->create_time;

#ifdef FSM_CHECK_TIME_MONOTONIC
	{
		bcm_fsm_time_t last;
		last = (bcm_fsm_time_t)fsm->cnt->t_last_low |
			((bcm_fsm_time_t)fsm->cnt->t_last_hi << 32u);
		if (now < last) {
			/* possible rollover by over 1/2 the space */
			if (!((last - now) & 0x8000000000000000ull)) {
				err = BCM_FSM_E_TIME_NON_MONOTONIC;
				goto done;
			}
		}
		fsm->cnt->t_last_low = now & 0xffffffffull;
		fsm->cnt->t_last_hi = now >> 32u;
	}
#endif /* FSM_CHECK_TIME_MONOTONIC */

done:
	FSM_LOG(fsm, TRC2, "get time: exit status %d time %u.%u\n",
		err, now >> 32u, (uint32)(now & 0xffffffffull));
	return now;
}
#endif /* BCM_FSM_USE_OSL */

static int
fsm_async_dispatch_evqcb(bcm_fsm_t *fsm, fsm_evq_ent_t *ent,
	bcm_fsm_time_t now)
{
	int err = BCME_OK;

	/* state may change while cb is queued, but optionally it mustn't */
	if (ent->u.cbi->options & BCM_FSM_STATE_TMO) {
		if (fsm->cnt->n_st_ch != ent->n_st_ch) {
			++(fsm->cnt->n_async_discards);
			goto done;
		}
	}

	++(fsm->cnt->n_async_cb);

	FSM_LOG(fsm, INFO, "[ENTRY] dispatch evqcb %u(%s): state %u(%s) options 0x%08x \n",
			ent->u.pi->event, fsm_event_name(fsm,
			ent->u.pi ? ent->u.pi->event : 0xffffu),
			fsm->state, fsm_state_name(fsm, fsm->state), ent->u.pi->options);
	err = ent->u.cbi->cb(fsm->ctx, ent->u.cbi->arg);
	FSM_LOG(fsm, INFO, "[EXIT] dispatch evqcb %u(%s): state %u(%s) options 0x%08x \n",
		ent->u.pi->event, fsm_event_name(fsm, ent->u.pi ? ent->u.pi->event : 0xffffu),
		fsm->state, fsm_state_name(fsm, fsm->state), ent->u.pi->options);

	if (err != BCME_OK) {
		++(fsm->cnt->n_err);
		FSM_LOG(fsm, DBG, "async proc: error from callback %d\n", err);
	}

	/* okay to ignore error from async callback - we will call the
	 * state entry handler regardless, since state has already changed.
	 */
	if (ent->flags & FSM_FLAG_ST_CH_ENT) {
		const fsm_sth_info_t *sthi = fsm_find_sthi(fsm);
		if (sthi && sthi->on_entry) {
			err = sthi->on_entry(fsm->ctx, fsm->state);
			if (err != BCME_OK) {
				FSM_LOG(fsm, DBG, "async proc: "
					"error %d from state %u(%s) on entry\n",
					err, fsm->state, fsm_state_name(fsm, fsm->state));
				goto done;
			}
		}
	}

done:
	FSM_LOG(fsm, TRC, "async dispatch callback %p flags 0x%08x options 0x%08x\n",
		ent, ent->flags, ent->u.cbi->options);
	return err;
}

static int
fsm_async_dispatch_event(bcm_fsm_t *fsm, fsm_evq_ent_t *ent,
	bcm_fsm_time_t now, uint64 *delay)
{

	const fsm_evh_info_t *evhi;
	int err = BCME_OK;

	/* event must be valid for state at time of dispatch */
	err = fsm_find_evhi(fsm, fsm->state, ent->u.pi->event, &evhi);
	if (err != BCME_OK) {
		FSM_LOG(fsm, ERR, "async proc: no event %u(%s) handler "
			"in state %u(%s), status %d\n", ent->u.pi->event,
			fsm_event_name(fsm, ent->u.pi->event),
			fsm->state, fsm_state_name(fsm, fsm->state), err);
		++(fsm->cnt->n_err);
		++(fsm->cnt->n_async_discards);
		goto done;
	}

	/* if transitions are blocked, re-queue the evt w/ transition */
	if (fsm->flags & FSM_FLAG_NO_TRANSITION) {
		if (!(evhi->options & BCM_FSM_NO_TRANSITION)) {
			ent->next = fsm->evq_head;
			fsm->evq_head = ent;
			*delay = FSM_MAX_DELAY;
			goto done;
		}
	}

	FSM_LOG(fsm, INFO, "[ENTRY] dispatch event %u(%s): state %u(%s) options 0x%08x \n",
		ent->u.pi->event, fsm_event_name(fsm, ent->u.pi ? ent->u.pi->event : 0xffffu),
		fsm->state, fsm_state_name(fsm, fsm->state), ent->u.pi->options);
	err = fsm_dispatch_event(fsm, ent->u.pi, evhi);

	ASSERT((err != BCM_FSM_E_FSM_DESTROYED));

	FSM_LOG(fsm, INFO, "[EXIT] dispatch event %u(%s): state %u(%s) options 0x%08x \n",
		ent->u.pi->event, fsm_event_name(fsm, ent->u.pi ? ent->u.pi->event : 0xffffu),
		fsm->state, fsm_state_name(fsm, fsm->state), ent->u.pi->options);

	if (err != BCME_OK) {
		++(fsm->cnt->n_err);
		FSM_LOG(fsm, ERR, "async proc: dispatch status %d\n", err);
		/* special handling of destruction from event handler */
		if (err == BCM_FSM_E_DESTROY_FSM) {
			fsm_free_evq_ent(fsm, &ent);
			bcm_fsm_destroy(&fsm);
			err = BCM_FSM_E_FSM_DESTROYED;
			goto done;
		}
	}
done:
	FSM_LOG(fsm, TRC, "exit async dispatch event %p\n", ent);
	return err;
}

#ifdef BCM_FSM_USE_OSL
static void
/* callback registered with hnd timer */
fsm_async_timer_cb(bcm_timer_t *timer)
{
	bcm_fsm_t *fsm = (bcm_fsm_t*)timer_get_context(timer);
	fsm_async_proc(fsm);
}
#endif /* BCM_FSM_USE_OSL */

/* process events asynchronously - invoked from a timer */
static void
fsm_async_proc(bcm_fsm_t *fsm)
{
	int err = BCME_OK;
	bcm_fsm_time_t now;
	uint64 delay = FSM_MAX_DELAY;
	fsm_evq_ent_t *ent;

	if (!FSM_VALID(fsm) || !(fsm->flags & FSM_FLAG_TIMER_ACTIVE) ||
		!fsm->evq_head) {
		err = BCM_FSM_E_FATAL_ERROR;
		goto done;
	}

	FSM_LOG(fsm, DBG, "async proc: now active\n");

	fsm->flags &= ~FSM_FLAG_TIMER_ACTIVE;	/* called from timer */
	fsm->flags |= FSM_FLAG_ASYNC_CTX;	/* in async proc */

	for (;;) {
		/* get time for every iteration, as handlers may take time */
		now = fsm_get_time(fsm);
		if ((delay = fsm_get_min_delay(fsm, now))) {
			break;
		}

		/* dequeue the first evtq entry */
		ent = fsm->evq_head;
		fsm->evq_head = ent->next;
		ent->next = NULL;
		if (ent->flags & FSM_FLAG_EVQCB_ENT) {
			err = fsm_async_dispatch_evqcb(fsm, ent, now);
		} else {
			err = fsm_async_dispatch_event(fsm, ent, now, &delay);
			if (err == BCM_FSM_E_FSM_DESTROYED) {
				return; /* fsm destroyed */
			}

			if (delay == FSM_MAX_DELAY) {
				break; /* event requeued - do not free */
			}
		}

		--(fsm->cnt->n_evq_ent);
		fsm_free_evq_ent(fsm, &ent);
	}

	if (delay != FSM_MAX_DELAY) {
		err = fsm_set_timer(fsm, delay);
		if (err != BCME_OK) {
			goto done;
		}
	}

done:
	if (err != BCME_OK) {
		if (err == BCM_FSM_E_FATAL_ERROR) {
#ifndef BCMFUZZ /* async not support by fuzzer so ignore fatal error */
			fsm->params->unhandled_error(fsm->ctx, err);
#endif /* BCMFUZZ */
			return;
		}
	}

	fsm->flags &= ~FSM_FLAG_ASYNC_CTX;	/* not in async proc */

	FSM_LOG(fsm, DBG, "async proc: now inactive - status %d\n", err);
}

static void
fsm_free_evq(bcm_fsm_t *fsm, fsm_evq_ent_t **head)
{
	fsm_evq_ent_t *cur;
	fsm_evq_ent_t *next;

	if (!head || !*head) {
		goto done;
	}

	FSM_LOG(fsm, DBG, "free evq: freeing %p\n", *head);

	cur = *head;
	*head = NULL;

	while  ((next = cur->next) != NULL) {
		fsm_free_evq_ent(fsm, &cur);
		cur = next;
	}

	fsm_free_evq_ent(fsm, &cur);
done:;
}

/* free an evt q entry */
static void
fsm_free_evq_ent(bcm_fsm_t *fsm, fsm_evq_ent_t **in_evq_ent)
{
	fsm_evq_ent_t *evq_ent;

	if (!in_evq_ent || !*in_evq_ent) {
		goto done;
	}

	evq_ent = *in_evq_ent;
	*in_evq_ent = NULL;

	FSM_LOG(fsm, TRC2, "free evq ent: %p\n", evq_ent);

	if (!(evq_ent->flags & FSM_FLAG_EVQCB_ENT)) {
		bcm_fsm_event_post_info_t *pi = evq_ent->u.pi;

		if (evq_ent->flags & FSM_FLAG_ALLOC_DATA) {
			fsm_free(fsm, &pi->data, pi->data_len);
		}
		fsm_free(fsm, (void **)&evq_ent->u.pi, sizeof(*evq_ent->u.pi));
	} else {
		if (evq_ent->u.cbi) {
			if (evq_ent->flags & (FSM_FLAG_ST_CH_ENT | FSM_FLAG_ALLOC_DATA)) {
				fsm_free(fsm, &evq_ent->u.cbi->arg, evq_ent->u.cbi->arg_len);
			}
		}
		fsm_free(fsm, (void **)&evq_ent->u.cbi, sizeof(*evq_ent->u.cbi));
	}

	fsm_free(fsm, (void **)&evq_ent, sizeof(*evq_ent));
done:;
}

/* allocate an evt q entry */
static int
fsm_alloc_evq_ent(bcm_fsm_t *fsm, fsm_flags_t flags, uint data_len,
	bcm_fsm_time_t t_disp, fsm_evq_ent_t **out_evq_ent)
{
	fsm_evq_ent_t *evq_ent;
	int err = BCME_OK;
	void **a_ptr = NULL;

	evq_ent = fsm_alloc(fsm, sizeof(*evq_ent));
	if (!evq_ent) {
		err = BCME_NOMEM;
		goto done;
	}

	evq_ent->flags = FSM_FLAG_VALID | flags;
	evq_ent->n_st_ch = fsm->cnt->n_st_ch;
	evq_ent->t_disp = t_disp;

	if (!(flags & FSM_FLAG_EVQCB_ENT)) {
		evq_ent->u.pi = fsm_alloc(fsm, sizeof(*evq_ent->u.pi));
		if (!evq_ent->u.pi) {
			err = BCME_NOMEM;
			goto done;
		}

		if (flags & FSM_FLAG_ALLOC_DATA) {
			a_ptr = &evq_ent->u.pi->data;
		}

		evq_ent->u.pi->data_len = data_len;
	} else {
		evq_ent->u.cbi = fsm_alloc(fsm, sizeof(*evq_ent->u.cbi));
		if (!evq_ent->u.cbi) {
			err = BCME_NOMEM;
			goto done;
		}

		if (flags & FSM_FLAG_ALLOC_DATA) {
			a_ptr = &evq_ent->u.cbi->arg;
		}

		evq_ent->u.cbi->arg_len = data_len;
	}

	if (a_ptr && (!(*a_ptr = fsm_alloc(fsm, data_len)))) {
		err = BCME_NOMEM;
		goto done;
	}

	*out_evq_ent = evq_ent;
done:
	if (err != BCME_OK) {
		fsm_free_evq_ent(fsm, &evq_ent);
	}

	FSM_LOG(fsm, TRC2, "alloc evq ent %p: exit status %d\n", evq_ent, err);
	return err;
}

/* insert evq entry in disp time order - prefer earlier queued ones */
static void
fsm_insert_evq_ent(bcm_fsm_t *fsm, fsm_evq_ent_t *evq_ent)
{
	fsm_evq_ent_t *cur_ent;

	cur_ent = fsm->evq_head;
	if (!cur_ent) { /* q empty */
		fsm->evq_head = evq_ent;
		goto done;
	}

	if (evq_ent->t_disp < cur_ent->t_disp) { /* disp time < head */
		evq_ent->next = fsm->evq_head;
		fsm->evq_head = evq_ent;
		goto done;
	}

	/* somewhere in-between or at end */
	while (cur_ent->next != NULL) {
		fsm_evq_ent_t *next_ent = cur_ent->next;
		if (evq_ent->t_disp < next_ent->t_disp) {
			break;
		}
		cur_ent = next_ent;
	}

	evq_ent->next = cur_ent->next;
	cur_ent->next = evq_ent;

done:
	if (++fsm->cnt->n_evq_ent > fsm->cnt->n_evq_max) {
		fsm->cnt->n_evq_max = fsm->cnt->n_evq_ent;
	}
	FSM_LOG(fsm, TRC2, "insert evq ent: exit entry %p\n", evq_ent);
}

/* insert a posted event into q  */
static int
fsm_insert_event(bcm_fsm_t *fsm, const bcm_fsm_event_post_info_t *pi,
	uint64 delay, bcm_fsm_time_t *now)
{
	int err = BCME_OK;
	fsm_evq_ent_t *evq_ent;
	uint8 *data = NULL;
	fsm_flags_t flags = FSM_FLAG_NONE;

	*now = fsm_get_time(fsm);

	/* optionally allocate post data */
	if (pi->options & BCM_FSM_COPY_DATA) {
		if (pi->data && pi->data_len) {
			flags |= FSM_FLAG_ALLOC_DATA;
		}
	}

	err = fsm_alloc_evq_ent(fsm, flags, pi->data_len, (*now + delay), &evq_ent);
	if (err != BCME_OK) {
		goto done;
	}

	/* optionally copy the data */
	if (flags & FSM_FLAG_ALLOC_DATA) {
		uint data_len = pi->data_len;
		data = evq_ent->u.pi->data;
		(void)memcpy(data, pi->data, data_len);
	}

	*evq_ent->u.pi = *pi;
	if (data != NULL) {
		evq_ent->u.pi->data = data;
	}

	fsm_insert_evq_ent(fsm, evq_ent);
done:
	if (err != BCME_OK) {
		fsm_free_evq_ent(fsm, &evq_ent);
	}

	FSM_LOG(fsm, TRC, "insert event %u(%s): exit status %d\n",
		pi->event, fsm_event_name(fsm, pi->event), err);
	return err;
}

/* disaptch an event to event handler */
static int
fsm_dispatch_event(bcm_fsm_t *fsm,
	const bcm_fsm_event_post_info_t *pi, const fsm_evh_info_t *evhi)
{
	int err = BCME_OK;
	bcm_fsm_event_info_t evi;
	const fsm_evh_info_t *prev_evhi;

	prev_evhi = fsm->cur_evhi;

	/* note: bcm_fsm_post_event already checked that either
	 * dispatching events is not recursive or the current handler
	 * does not transition state and the posting is synchronous.
	 */
	bzero(&evi, sizeof(evi));
	evi.post_info = pi;
	evi.fsm = fsm;
	evi.ctx = fsm->ctx;
	evi.state = fsm->state;
	evi.options = fsm->params->options | evhi->options;
	if (fsm->flags & FSM_FLAG_ASYNC_CTX) {
		evi.options |= BCM_FSM_IN_ASYNC;
	}

	++(fsm->cnt->n_events);

	fsm->flags |= FSM_FLAG_IN_EVH;
	fsm->cur_evhi = evhi;
	err = evhi->handler(&evi);

	ASSERT((err != BCM_FSM_E_FSM_DESTROYED));

	if ((err != BCME_OK) && (err != BCM_FSM_E_NO_TRANSITION)) {
		FSM_LOG(fsm, INFO, "dispatch event: handler status %d\n", err);
		++(fsm->cnt->n_handler_err);
		goto done;
	}

	/* even if the transition did not happen, the event was dispatched,
	 * and the handler took appropriate action - i.e. update its state.
	 * since events may be dispatched asynchronously, this  special status
	 * is only used between handlers and the framework and must not be
	 * delivered to the poster.
	 */
	if (err == BCM_FSM_E_NO_TRANSITION) {
		err = BCME_OK;
		goto done;
	}

	/* if state machine definition forbids, don't change state. otherwise
	 * callee hand errors since we are done with this event regardless
	 */
	if (!(evhi->options & BCM_FSM_NO_TRANSITION)) {
		(void)bcm_fsm_change_state(fsm, evhi->next_state);
	}

done:
	/* clear the in evh if previous we weren't in a handler. note that this
	 * needsbe cleared *after* state change handling that enforces that
	 * state changes only happen in event handlers.
	 */
	fsm->cur_evhi = prev_evhi;
	if (!prev_evhi) {
		fsm->flags &= ~FSM_FLAG_IN_EVH;
	}

	FSM_LOG(fsm, TRC, "dispatch event %u(%s) status %d: exit status %d\n",
		pi->event, fsm_event_name(fsm, pi->event), pi->status, err);
	return err;
}

/* set the fsm timer */
static int
fsm_set_timer(bcm_fsm_t *fsm, uint64 delay)
{
	int err = BCME_OK;

#ifdef BCM_FSM_USE_OSL
	if (fsm->flags & FSM_FLAG_TIMER_ACTIVE) {
		(void)timer_stop(fsm->timer);
		fsm->flags &= ~FSM_FLAG_TIMER_ACTIVE;
	}

#if defined(DONGLEBUILD) || !defined(CONFIG_64BIT)
	if (timer_start(fsm->timer, (time_us_t)(wlc_uint64_div(delay, 1000U)), FALSE)) {
#else
	if (timer_start(fsm->timer, (time_us_t)(delay / 1000U), FALSE)) {
#endif /* DONGLEBUILD || !CONFIG_64BIT */
		fsm->flags |= FSM_FLAG_TIMER_ACTIVE;
	} else {
		err = BCM_FSM_E_NO_TIMER;
		goto done;
	}
#else
	bcm_fsm_timer_info_t *ti = fsm->params->timer_info;

	if (!ti || !ti->set) {
		err = BCM_FSM_E_NO_TIMER;
		goto done;
	}

	if (ti->clear && (fsm->flags & FSM_FLAG_TIMER_ACTIVE)) {
		ti->clear(fsm->timer);
		fsm->flags &= ~FSM_FLAG_TIMER_ACTIVE;
	}

	err = ti->set(fsm->timer, FSM_DELAY_TO_TICKS(delay));
	if (err == BCME_OK) {
		fsm->flags |= FSM_FLAG_TIMER_ACTIVE;
	}
#endif /* BCM_FSM_USE_OSL */
done:
	FSM_LOG(fsm, TRC2, "set timer: exit status %d\n", err);
	return err;
}

/* check if a state is valid */
static int
fsm_validate_state(bcm_fsm_t *fsm, bcm_fsm_state_t state)
{
	const fsm_evh_info_t *cur_hi = fsm->evhi;
	int err;
	uint i;

	/* state must match the state or next state of an evh entry */
	for (i = 0; i < fsm->n_evhi; ++i, ++cur_hi) {
		if (!(cur_hi->options & BCM_FSM_ANY_STATE)) {
			if (cur_hi->state == state) {
				break;
			}
		}

		if (cur_hi->next_state == state) {
			break;
		}
	}

	err =  (i < fsm->n_evhi) ? BCME_OK : BCM_FSM_E_INVALID_STATE;

	FSM_LOG(fsm, TRC, "validate state %u(%s): exit status %d\n",
		state, fsm_state_name(fsm, state), err);
	return err;
}

#ifdef BCM_FSM_DEBUG
/* get time for logging. note: no logging from here */
static bcm_fsm_time_t
fsm_get_log_time(bcm_fsm_t *fsm, uint32 *hi, uint32 *lo)
{
	bcm_fsm_time_t now;
#ifdef BCM_FSM_USE_OSL
	now = fsm_get_time(fsm);
#else
	bcm_fsm_timer_info_t *ti;

	now = 0;
	ti = fsm->params->timer_info;
	if (ti && ti->get_time) {
		now = ti->get_time(ti->ctx) - fsm->create_time;
	}
#endif /* BCM_FSM_USE_OSL */
	if (hi != NULL && lo != NULL) {
		*hi = (uint32)((now >> 32u) & 0xffffffffull);
		*lo = (uint32)(now & 0xffffffffull);
	}
	return now;
}

/* convert log level to a char for display */
struct fsm_ll_entry {
	bcm_fsm_log_level_t ll;
	char ll_char;
};
typedef struct fsm_ll_entry fsm_ll_entry_t;

static const fsm_ll_entry_t fsm_ll_ent[] = {
	{ BCM_FSM_LOG_NONE,	'N'},
	{ BCM_FSM_LOG_ERR,	'E'},
	{ BCM_FSM_LOG_WARN,	'W'},
	{ BCM_FSM_LOG_INFO,	'I'},
	{ BCM_FSM_LOG_DBG,	'D'},
	{ BCM_FSM_LOG_TRC,	'T'}
};

static char
fsm_ll2c(bcm_fsm_log_level_t ll)
{
	uint n = ARRAYSIZE(fsm_ll_ent);
	uint i;

	for (i = 0; i < n; ++i) {
		if (fsm_ll_ent[i].ll == ll) {
			return fsm_ll_ent[i].ll_char;
		}
	}

	return 'U'; /* unknown */
}
#endif /* BCM_FSM_DEBUG */

static int
fsm_validate_params(const bcm_fsm_params_t *params)
{
	int err = BCME_OK;
	bcm_fsm_t *parent = NULL;

	if (!params) {
		err = BCME_BADARG;
		goto done;
	}

#ifdef BCM_FSM_USE_OSL
	if (!params->osh) {
		err = BCM_FSM_E_NO_OSH;
		goto done;
	}
#else
	if (!params->alloc_info || !params->alloc_info->alloc ||
		!params->alloc_info->free) {
		err = BCM_FSM_E_NO_ALLOC;
		goto done;
	}
#endif /* BCM_FSM_USE_OSL */

	if (!params->unhandled_error) {
		err = BCM_FSM_E_NO_ERR_HANDLER;
		goto done;
	}

	if (params->options & ~BCM_FSM_PARAM_OPTIONS) {
		err = BCME_BADOPTION;
		goto done;
	}

	if (params->parent) {
		parent = params->parent;
		if (!FSM_VALID(parent)) {
			err = BCM_FSM_E_INVALID_FSM;
			goto done;
		}

		if (!(parent->flags & FSM_FLAG_IN_EVH)) {
			err = BCM_FSM_E_NOT_IN_EVH;
			goto done;
		}

		if (parent->child) {
			/* single child, for now */
			err = BCM_FSM_E_CHILD_EXISTS;
			goto done;
		}
	}
done:
	return err;
}

static int
fsm_init_params(bcm_fsm_t *fsm, const bcm_fsm_params_t *params)
{
	int err = BCME_OK;
	fsm_block_alloc_t *blk;

	blk = (fsm_block_alloc_t *)fsm;

	/*  set fsm params and commonly used params */
	fsm->params = &blk->params;
	*fsm->params = *params;
	fsm->ctx = params->ctx;
	fsm->name = params->name;
	fsm->id = params->id;
	fsm->state = params->initial_state;
	fsm->cnt = &blk->cnt;
#if !defined(BCM_FSM_USE_OSL)
	{
		bcm_fsm_timer_info_t *ti;

		fsm->params->alloc_info = &blk->alloc_info;
		*fsm->params->alloc_info = *params->alloc_info;

		fsm->params->timer_info = &blk->timer_info;
		ti = fsm->params->timer_info;
		*ti = *params->timer_info;
		if (!ti->create || !ti->set || !ti->clear ||
			!ti->destroy || !ti->get_time) {
			err = BCM_FSM_E_NO_TIMER_INFO;
		}
	}
#endif /* BCM_FSM_USE_OSL */
	return err;
}

/* public apis */

int
bcm_fsm_create(const bcm_fsm_params_t *params, bcm_fsm_t **in_fsm)
{
	int err = BCME_OK;
	bcm_fsm_t *fsm = NULL;
	bcm_fsm_time_t now;
	bcm_fsm_t *parent = NULL;

	if (!in_fsm) {
		err = BCME_BADARG;
		goto done;
	}

	err = fsm_validate_params(params);
	if (err != BCME_OK) {
		goto done;
	}

#ifdef BCM_FSM_USE_OSL
	fsm = MALLOCZ(params->osh, sizeof(fsm_block_alloc_t));
#else
	fsm = params->alloc_info->alloc(params->alloc_info->ctx,
		sizeof(fsm_block_alloc_t));
	if (fsm) {
		bzero(fsm, sizeof(fsm_block_alloc_t));
	}
#endif /* BCM_FSM_USE_OSL */

	if (!fsm) {
		err = BCME_NOMEM;
		goto done;
	}

	fsm->flags = FSM_FLAG_VALID;
	err = fsm_init_params(fsm, params);
	if (err != BCME_OK) {
		goto done;
	}

#ifdef BCM_FSM_USE_OSL
	fsm->timer = timer_create(params->osh, fsm_async_timer_cb, (void*)fsm);
#else
	{
		bcm_fsm_timer_info_t *ti = fsm->params->timer_info;
		fsm->timer = ti->create(ti->ctx, FSM_TIMER_RES_NS,
			(fsm_async_proc), fsm);
	}
#endif /* BCM_FSM_USE_OSL */

	if (!fsm->timer) {
		err = BCM_FSM_E_NO_TIMER;
		goto done;
	}

	/* set creation time */
	now = fsm_get_time(fsm);
	fsm->create_time = now;
	fsm->cnt->t_create_low = now & 0xffffffffull;
	fsm->cnt->t_create_hi = now >> 32u;
	fsm->cnt->t_last_low = fsm->cnt->t_create_low;
	fsm->cnt->t_last_hi = fsm->cnt->t_create_hi;

	parent = fsm->params->parent;
	if (parent) {
		parent->child = fsm;
	}

	*in_fsm = fsm;
done:
	if (err != BCME_OK) {
		bcm_fsm_destroy(&fsm);
	}

	FSM_LOG(fsm, TRC, "fsm create: %p, exit status %d\n", fsm, err);
	return err;
}

void
bcm_fsm_destroy(bcm_fsm_t **in_fsm)
{
	bcm_fsm_t *fsm = NULL;
	bcm_fsm_t *parent;

	if (!in_fsm || !*in_fsm) {
		goto done;
	}

	FSM_LOG(fsm, TRC, "bcm_fsm_destroy: %p, enter\n", fsm);
	fsm = *in_fsm;
	*in_fsm = NULL;

	if (!FSM_VALID(fsm)) {
		goto done;
	}

	FSM_LOG(fsm, TRC, "fsm destroy: destroying %p\n", fsm);

	parent = fsm->params->parent;
	if (parent) {
		parent->flags &= ~FSM_FLAG_NO_TRANSITION;
		parent->child = NULL;
		(void)fsm_set_timer(parent, 0u);
	}

#ifdef BCM_FSM_USE_OSL
	if (fsm->timer) {
		if (fsm->flags & FSM_FLAG_TIMER_ACTIVE) {
			timer_stop(fsm->timer);
		}
		timer_destroy(fsm->timer);
	}
#else
	{
		bcm_fsm_timer_info_t *ti = fsm->params->timer_info;
		if (ti && fsm->timer) {
			if ((ti->clear != NULL) &&
				(fsm->flags & FSM_FLAG_TIMER_ACTIVE)) {
				ti->clear(fsm->timer);
			}

			if (ti->destroy) {
				ti->destroy(&fsm->timer);
			}
		}
	}
#endif /* BCM_FSM_USE_OSL */

	fsm_free_evq(fsm, &fsm->evq_head);
	fsm->flags &= ~FSM_FLAG_VALID;

#ifdef BCM_FSM_USE_OSL
	fsm_free(fsm, (void **)&fsm, sizeof(fsm_block_alloc_t));
#else
	fsm->params->alloc_info->free(fsm->params->alloc_info->ctx,
		fsm, sizeof(fsm_block_alloc_t));
#endif /* BCM_FSM_USE_OSL */
done:;
}

int
bcm_fsm_register_handlers(bcm_fsm_t *fsm,
	const fsm_evh_info_t *in_evhi, uint16 n_evhi,
	const fsm_sth_info_t *in_sthi, uint16 n_sthi)
{
	int err = BCME_OK;
	const fsm_evh_info_t *evhi;

	if (!FSM_VALID(fsm)) {
		err = BCME_BADARG;
		goto done;
	}

	if (!in_evhi || !n_evhi) {
		err = BCM_FSM_E_NO_HANDLER;
		goto done;
	}

	/* can set this only once */
	if (fsm->evhi || fsm->n_evhi || fsm->sthi || fsm->n_sthi) {
		err = BCM_FSM_E_EXISTS;
		goto done;
	}

	/* ensure handler options are valid */
	for (evhi = in_evhi; evhi < &in_evhi[n_evhi]; ++evhi) {
		if (evhi->options & ~BCM_FSM_HANDLER_OPTIONS) {
			err = BCME_BADOPTION;
			goto done;
		}
	}

	fsm->evhi = in_evhi;
	fsm->n_evhi = n_evhi;

	if (in_sthi && n_sthi) {
		fsm->sthi = in_sthi;
		fsm->n_sthi = n_sthi;
	}

done:
	if ((err != BCME_OK) && (fsm != NULL)) {
		++(fsm->cnt->n_err);
	}

	FSM_LOG(fsm, TRC, "register handlers: status %d\n", err);
	return err;
}

int
bcm_fsm_post_event(bcm_fsm_t *fsm, const bcm_fsm_event_post_info_t *pi,
	uint64 delay_us)
{
	int err = BCME_OK;
	const fsm_evh_info_t *evhi;
	bool async = FALSE;
	bcm_fsm_time_t now;

	if (!FSM_VALID(fsm) || !pi) {
		err = BCME_BADARG;
		goto done;
	}

	/* event is posted, regardless of processing status */
	++(fsm->cnt->n_ev_post);

	/* check if async: it depends on options in post info, handlers and whether
	 * we are in the async context. In async context we simply queue the handler,
	 * and the context processing will process the event callback. In non
	 * async context, for async execution we queue the callback and start a timer
	 * that will run async processing. the no async option in post info overrides
	 * the async option from the handler registration
	 */
	/* caller wants async ? */
	async = (((pi->options & BCM_FSM_ASYNC) != 0) &&
			((pi->options & BCM_FSM_NO_ASYNC) == 0)) ||
			(delay_us != 0);

	/* are we in the async context already */
	async = async || ((fsm->flags & FSM_FLAG_ASYNC_CTX) != 0);

	/* are we in an event handler already */
	async = async || ((fsm->flags & FSM_FLAG_IN_EVH) != 0);

	/* in some cases, the caller may need to execute this synchronously by
	 * setting the BCM_FSM_NO_ASYNC flag - when set, we will allow it
	 * as long as the current event is also not transitioning the state
	 */
	if (async && (fsm->flags & FSM_FLAG_IN_EVH) &&
		(pi->options & BCM_FSM_NO_ASYNC)) {
		if (fsm->cur_evhi->options & BCM_FSM_NO_TRANSITION) {
			async = FALSE;
		} else {
			err = BCM_FSM_E_IN_EVH_ALREADY;
			goto done;
		}
	}

	/* after the above, if we cannot satisfy the no async request, bail */
	if (async && (pi->options & BCM_FSM_NO_ASYNC)) {
		err = BCM_FSM_E_ASYNC_REQUIRED;
		goto done;
	}

	FSM_LOG(fsm, INFO, "[ENTRY] post event %u(%s): state %u(%s) options 0x%08x post status %d,"
		" async = %d\n", pi ? pi->event : 0xffffu,
		fsm ? fsm_event_name(fsm, pi ? pi->event : 0xffffu) : "NA",
		fsm ? fsm->state : 0xffffu, fsm ? fsm_state_name(fsm, fsm->state) : "NA",
		pi ? pi->options: 0, pi ? pi->status : -1, async);

	if (!async) {
		err = fsm_find_evhi(fsm, fsm->state, pi->event, &evhi);
		if (err != BCME_OK) {
			goto done;
		}

		/* handler wants async? */
		async = async || ((evhi->options & BCM_FSM_ASYNC) != 0);
		if (!async) {
			err = fsm_dispatch_event(fsm, pi, evhi);
			goto done;
		}
	}

	/* setup async handling */
	err = fsm_insert_event(fsm, pi, delay_us * 1000u, &now); /* queue evt */
	if (err != BCME_OK) {
		goto done;
	}

	/* nothing else to do if in async context */
	if ((fsm->flags & FSM_FLAG_ASYNC_CTX) != 0) {
		goto done;
	}

	/* time is set, so event is handled in async context. there is only one timer
	 * so, we set it to the delay to the evq head - entry with earliest expiration.
	 */
	err = fsm_set_timer(fsm, fsm_get_min_delay(fsm, now));
	if (err != BCME_OK) {
		goto done;
	}

done:
	if (err != BCM_FSM_E_FSM_DESTROYED) {
		/* log first - fsm may be destroyed below */
		FSM_LOG(fsm, INFO, "[EXIT] post event %u(%s): state %u(%s) options 0x%08x post "
			"status %d, exit status %d\n", pi ? pi->event : 0xffffu,
			fsm ? fsm_event_name(fsm, pi ? pi->event : 0xffffu) : "NA",
			fsm ? fsm->state : 0xffffu, fsm ? fsm_state_name(fsm, fsm->state) : "NA",
			pi ? pi->options: 0, pi ? pi->status : -1, err);
		if  (err != BCME_OK) {
			if (err == BCM_FSM_E_DESTROY_FSM) {
				/* If fsm is in async context or in event handler,
				 * fsm will be destroyed as part of async event proc or after coming
				 * out of event handler processing.
				 */
				if (!(fsm->flags & (FSM_FLAG_ASYNC_CTX | FSM_FLAG_IN_EVH))) {
					bcm_fsm_destroy(&fsm);
					err = BCM_FSM_E_FSM_DESTROYED;
				}
			} else {
				if (fsm) {
					++(fsm->cnt->n_bad_post);
				}
			}
		}
	}

	return err;
}

int
bcm_fsm_change_state(bcm_fsm_t *fsm, bcm_fsm_state_t new_state)
{
	int err = BCME_OK;
	bcm_fsm_time_t now = 0;
	bcm_fsm_state_change_info_t st_ch_info;
	bool st_changed = FALSE;

	if (!FSM_VALID(fsm)) {
		err = BCME_BADARG;
		goto done;
	}

	FSM_LOG(fsm, TRC2, "enter change state %u(%s): new state %u(%s)\n",
		fsm->state, fsm_state_name(fsm, fsm->state),
		new_state, fsm_state_name(fsm, new_state));

	/* must be called from the event handler */
	if (!(fsm->flags & FSM_FLAG_IN_EVH)) {
		err = BCM_FSM_E_NOT_IN_EVH;
		goto done;
	}

	/* state must be valid */
	err = fsm_validate_state(fsm, new_state);
	if (err != BCME_OK) {
		goto done;
	}

	/* has state changed? */
	if (fsm->state == new_state) {
		FSM_LOG(fsm, INFO, "ignoring change state %d(%s) -> %d(%s)\n",
			fsm->state, fsm_state_name(fsm, fsm->state),
			new_state, fsm_state_name(fsm, new_state));
		goto done;
	}

	now = fsm_get_time(fsm);
	if (!fsm->params->st_ch) {
		const fsm_sth_info_t *sthi;
		st_changed = TRUE;
		fsm->state = new_state;
		++(fsm->cnt->n_st_ch);

		/* dispatch on entry callback */
		sthi = fsm_find_sthi(fsm);
		if (sthi && sthi->on_entry) {
			if (sthi->on_entry(fsm->ctx, new_state) != BCME_OK) {
				FSM_LOG(fsm, INFO,
					"error %d on entry for state %u(%s)\n",
					err, new_state, fsm_state_name(fsm, new_state));
			}
		}

		goto done;
	}

	st_ch_info.fsm = fsm;
	st_ch_info.event = fsm->cur_evhi->event;
	st_ch_info.cur_state = fsm->state;

	/* pre state change - synchronous callback */
	if (fsm->params->options & BCM_FSM_PRE_ST_CH) {
		st_ch_info.u.next_state = new_state;
		st_ch_info.options = BCM_FSM_PRE_ST_CH;

		err = fsm->params->st_ch(fsm->ctx, &st_ch_info);
		if (err != BCME_OK) {
			goto done; /* state change denied */
		}
	}

	FSM_LOG(fsm, INFO, "state change %d(%s) -> %d(%s)\n",
		fsm->state, fsm_state_name(fsm, fsm->state),
		new_state, fsm_state_name(fsm, new_state));
	st_changed = TRUE;
	fsm->state = new_state;
	++(fsm->cnt->n_st_ch);

	if (fsm->child) {
		/* block evt queue until child completes */
		fsm->flags |= FSM_FLAG_NO_TRANSITION;
	}

	/* post state change - async callback */
	if (fsm->params->options & BCM_FSM_POST_ST_CH) {
		st_ch_info.u.prev_state = st_ch_info.cur_state;
		st_ch_info.cur_state = fsm->state;
		st_ch_info.options = BCM_FSM_POST_ST_CH;

		err = fsm_async(fsm, FSM_FLAG_ST_CH_ENT,
			BCM_FSM_COPY_DATA | BCM_FSM_STATE_TMO,
			(bcm_fsm_async_callback_t)fsm->params->st_ch,
			&st_ch_info, sizeof(st_ch_info), 0u);
		if (err != BCME_OK) {
			goto done;
		}
	}
done:
	if (fsm) {
		if (err != BCME_OK) {
			++(fsm->cnt->n_err);
		} else if (st_changed) {
			fsm->cnt->t_st_ch_low = now & 0xffffffffull;
			fsm->cnt->t_st_ch_hi = now >> 32u;
		}
	}

	FSM_LOG(fsm, TRC, "change state: status %d\n", err);
	return err;
}

static int
fsm_async(bcm_fsm_t *fsm, fsm_flags_t flags, bcm_fsm_options_t options,
	bcm_fsm_async_callback_t cb, void *arg, uint arg_len, uint64 delay)
{
	int err = BCME_OK;
	bcm_fsm_time_t now;
	fsm_evq_ent_t *evq_ent = NULL;

	if (!FSM_VALID(fsm)) {
		err = BCME_BADARG;
		goto done;
	}

	now = fsm_get_time(fsm);
	flags |= FSM_FLAG_EVQCB_ENT;
	if (options & BCM_FSM_COPY_DATA) {
		if (arg && arg_len) {
			flags |= FSM_FLAG_ALLOC_DATA;
		}
	}

	err = fsm_alloc_evq_ent(fsm, flags, arg_len, now + delay, &evq_ent);
	if (err != BCME_OK) {
		goto done;
	}

	evq_ent->u.cbi->cb = cb;
	evq_ent->u.cbi->options = options;
	if (arg && (flags & FSM_FLAG_ALLOC_DATA)) {
		(void)memcpy(evq_ent->u.cbi->arg, arg, arg_len);
	} else {
		evq_ent->u.cbi->arg = arg;
	}

	fsm_insert_evq_ent(fsm, evq_ent);
	if ((fsm->flags & FSM_FLAG_ASYNC_CTX) != 0) {
		goto done; /* already async */
	}

	/* set timer for delay first evq entry */
	delay = fsm_get_min_delay(fsm, now);
	err = fsm_set_timer(fsm, delay);
done:
	if (fsm) {
		if (err != BCME_OK) {
			fsm_free_evq_ent(fsm, &evq_ent);
			++(fsm->cnt->n_err);
		} else {
			++(fsm->cnt->n_async_cb_post);
		}
	}

	FSM_LOG(fsm, TRC2, "async: evq ent %p status %d\n", evq_ent, err);
	return err;
}

int
bcm_fsm_async(bcm_fsm_t *fsm, bcm_fsm_options_t options,
	bcm_fsm_async_callback_t cb, void *arg, uint arg_len, uint64 delay_us)
{
	/* note: internal time ref. is in nano seconds */
	return fsm_async(fsm, 0u, options, cb, arg, arg_len, delay_us * 1000u);
}

int
bcm_fsm_get_info(bcm_fsm_t *fsm, bcm_fsm_info_t *info)
{
	int err = BCME_OK;

	if (!FSM_VALID(fsm) || !info) {
		err = BCME_BADARG;
		goto done;
	}

	info->options = BCM_FSM_NONE;
	if (fsm->flags & FSM_FLAG_IN_EVH) {
		info->options |= BCM_FSM_IN_EVH;
		info->event = fsm->cur_evhi->event;
	}
	if (fsm->flags & FSM_FLAG_ASYNC_CTX) {
		info->options |= BCM_FSM_IN_ASYNC;
	}

	info->state = fsm->state;
done:
	FSM_LOG(fsm, TRC, "get info: status %d\n", err);
	return err;
}

bcm_fsm_t*
bcm_fsm_get_parent(bcm_fsm_t *fsm)
{
	bcm_fsm_t *parent = NULL;

	if (!FSM_VALID(fsm)) {
		goto done;
	}

	if (fsm->flags & FSM_FLAG_IN_EVH) {
		parent = fsm->params->parent;
	}

done:
	return parent;
}

bcm_fsm_state_t
bcm_fsm_get_state(bcm_fsm_t *fsm)
{
	bcm_fsm_state_t state = 0u;
	if (FSM_VALID(fsm)) {
		state = fsm->state;
	}

	return state;
}

int
bcm_fsm_get_counters(bcm_fsm_t *fsm, const bcm_fsm_counters_t **cnt)
{
	int err = BCME_OK;

	if (!FSM_VALID(fsm) || !cnt) {
		err = BCME_BADARG;
		goto done;
	}

	*cnt = fsm->cnt;
done:
	FSM_LOG(fsm, TRC, "get counters: status %d\n", err);
	return err;
}

#ifdef BCM_FSM_DEBUG

#define FSM_DUMP_CNT(x) bcm_bprintf(buf, "%s%s:\t\t%u\n", pfx, #x, cnt->x)
#define FSM_DUMP_CNT_HEX(x) bcm_bprintf(buf, "%s%s:\t\t0x%08x\n", pfx, #x, cnt->x)

static void
bcm_fsm_dump_counters(bcm_fsm_t *fsm,
	struct bcmstrbuf *buf, const char *pfx)
{
	bcm_fsm_counters_t *cnt = fsm->cnt;

	FSM_DUMP_CNT_HEX(t_create_low);
	FSM_DUMP_CNT_HEX(t_create_hi);
	FSM_DUMP_CNT_HEX(t_last_low);
	FSM_DUMP_CNT_HEX(t_last_hi);
	FSM_DUMP_CNT_HEX(t_st_ch_low);
	FSM_DUMP_CNT_HEX(t_st_ch_hi);

	FSM_DUMP_CNT(n_err);
	FSM_DUMP_CNT(n_st_ch);
	FSM_DUMP_CNT(n_events);
	FSM_DUMP_CNT(n_async_cb);
	FSM_DUMP_CNT(n_async_cb_post);
	FSM_DUMP_CNT(n_ev_post);
	FSM_DUMP_CNT(n_bad_post);
	FSM_DUMP_CNT(n_async_discards);
	FSM_DUMP_CNT(n_handler_err);
	FSM_DUMP_CNT(n_evq_ent);
	FSM_DUMP_CNT(n_evq_max);
}

#undef FSM_DUMP_CNT

void
bcm_fsm_dump(bcm_fsm_t *fsm, struct bcmstrbuf *buf)
{
	if (!FSM_VALID(fsm)) {
		goto done;
	}

	bcm_bprintf(buf, "bcm fsm[%s:%u]: ctx %p, flags 0x%08x, state %u\n",
		fsm->name ? fsm->name : "", fsm->id, fsm->ctx, fsm->flags, fsm->state);
	bcm_bprintf(buf, "\tevq: %sempty\n", fsm->evq_head ? "not " : "");
	bcm_bprintf(buf, "\tcur event: %u\n", fsm->cur_evhi ?
		fsm->cur_evhi->event : 0u);
	bcm_bprintf(buf, "\tcounters: \n");
	bcm_fsm_dump_counters(fsm, buf, "\t\t");

done:;
}
#endif /* BCM_FSM_DEBUG */
