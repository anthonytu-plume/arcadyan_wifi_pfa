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
 * $Id: bcm_fsm.h 850315 2025-01-11 15:55:00Z $
 */

#ifndef _BCM_FSM_H_
#define _BCM_FSM_H_

#include <typedefs.h>
#include <osl.h>

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/* the fsm */
typedef struct bcm_fsm bcm_fsm_t;

/* user context  */
typedef struct bcm_fsm_ctx bcm_fsm_ctx_t;

/* creation parameters */
typedef struct bcm_fsm_params bcm_fsm_params_t;

/* fsm state */
typedef uint16 bcm_fsm_state_t;

/* fsm event */
typedef uint16 bcm_fsm_event_t;

/* fsm options */
#define BCM_FSM_NONE		0x00000000u /* none */
#ifdef BCMFUZZ	/* fuzzer doesn't support async, use synchronous mode */
#define BCM_FSM_ASYNC		BCM_FSM_NONE
#else
#define BCM_FSM_ASYNC		0x00000001u /* operation is asynchronous */
#endif /* BCMFUZZ */
#define BCM_FSM_PRE_ST_CH	0x00000002u /* callback before state change  */
#define BCM_FSM_POST_ST_CH	0x00000004u /* callback after state change  */
#define BCM_FSM_NO_ASYNC	0x00000008u /* override during event post */
#define BCM_FSM_ZERO_ALLOC	0x00000010u /* allocator zeros on alloc */
#define BCM_FSM_ANY_STATE	0x00000020u /* match any state */
#define BCM_FSM_NO_TRANSITION	0x00000040u /* no transition for this event */
#define BCM_FSM_COPY_DATA	0x00000080u /* copy data for ev post and async cb */
#define BCM_FSM_IN_EVH		0x00000100u /* in event handler */
#define BCM_FSM_IN_ASYNC	0x00000200u /* in async context */
#define BCM_FSM_STATE_TMO	0x00000400u /* execute callback in same state */
#define BCM_FSM_LOG_FSM_TIME	0x00000800u /* enable logging */
/* add fsm additional options here */
#define BCM_FSM_LOG_ENAB	0x80000000u /* enable logging */

typedef uint32 bcm_fsm_options_t;

#define BCM_FSM_POST_OPTIONS (\
		BCM_FSM_ASYNC | \
		BCM_FSM_NO_ASYNC | \
		BCM_FSM_COPY_DATA | \
		0u)

#define BCM_FSM_HANDLER_OPTIONS (\
		BCM_FSM_ANY_STATE | \
		BCM_FSM_ASYNC | \
		BCM_FSM_NO_TRANSITION | \
		0u)

#define BCM_FSM_ST_CH_OPTIONS (\
		BCM_FSM_PRE_ST_CH | \
		BCM_FSM_POST_ST_CH | \
		0u)

#define BCM_FSM_PARAM_OPTIONS (\
		BCM_FSM_ZERO_ALLOC | \
		BCM_FSM_LOG_ENAB | \
		BCM_FSM_PRE_ST_CH | \
		BCM_FSM_POST_ST_CH | \
		BCM_FSM_LOG_FSM_TIME | \
		0u)

#define BCM_FSM_INFO_OPTIONS (\
		BCM_FSM_IN_EVH | \
		BCM_FSM_IN_ASYNC | \
		0u)

#define BCM_FSM_EVI_OPTIONS (\
		BCM_FSM_PARAM_OPTIONS | \
		BCM_FSM_HANDLER_OPTIONS | \
		BCM_FSM_INFO_OPTIONS | \
		0u)

#define BCM_FSM_ASYNC_OPTIONS (\
		BCM_FSM_STATE_TMO | \
		0u)

/* event info  - from fsm to handlers */
typedef struct bcm_fsm_event_info bcm_fsm_event_info_t;

/* bcm fsm status codes. [-9216, -10239] */
enum {
	BCM_FSM_E_INVALID_STATE		= -9216,
	BCM_FSM_E_INVALID_EVENT		= -9217,
	BCM_FSM_E_BAD_TRANSITION	= -9218,
	BCM_FSM_E_NO_ALLOC		= -9219,
	BCM_FSM_E_NO_TIMER		= -9220,
	BCM_FSM_E_EXISTS		= -9221,
	BCM_FSM_E_NO_HANDLER		= -9222,
	BCM_FSM_E_NO_TIMER_INFO		= -9223,
	BCM_FSM_E_TIME_NON_MONOTONIC	= -9224,
	BCM_FSM_E_IN_EVH_ALREADY	= -9225,
	BCM_FSM_E_NOT_IN_EVH		= -9226,
	BCM_FSM_E_NO_ERR_HANDLER	= -9227,
	BCM_FSM_E_FATAL_ERROR		= -9228,
	BCM_FSM_E_NO_TRANSITION		= -9229,
	BCM_FSM_E_DESTROY_FSM		= -9230,	/* fsm needs to be destroyed */
	BCM_FSM_E_ASYNC_REQUIRED	= -9231,
	BCM_FSM_E_INVALID_FSM		= -9232,
	BCM_FSM_E_CHILD_EXISTS		= -9233,
	BCM_FSM_E_BAD_POST_OPTIONS	= -9234,
	BCM_FSM_E_NO_OSH		= -9235,
	BCM_FSM_E_FSM_DESTROYED		= -9236,	/* fsm is destroyed */
	/* add additional errors above this line */
	BCM_FSM_E_MAX			= -10239
};

/* time - nano second (ns) resolution */
typedef uint64 bcm_fsm_time_t;

#if !defined(BCM_FSM_USE_OSL)
/* allocator info */
typedef struct bcm_fsm_alloc_info bcm_fsm_alloc_info_t;

/* allocation support */
typedef void* (*bcm_fsm_alloc_fn_t)(void *ctx, uint sz);
typedef void (*bcm_fsm_free_fn_t)(void *ctx, void *p, uint sz);
struct bcm_fsm_alloc_info {
	bcm_fsm_alloc_fn_t	alloc;
	bcm_fsm_free_fn_t	free;
	void			*ctx; /* allocator context */
};
/* end allocation support */

/* timer support  - timers are used to dispatch handlers that require async
 * processing. timers are also used to queue events if an event handler posts
 * an event
 */

/* timer */
typedef struct bcm_fsm_timer bcm_fsm_timer_t;
typedef struct bcm_fsm_timer_info bcm_fsm_timer_info_t;

/* timer's context */
typedef struct bcm_fsm_timer_ctx bcm_fsm_timer_ctx_t;

/* timer callback to fsm */
typedef void (*bcm_fsm_timer_func_t)(bcm_fsm_t *fsm);

/* create a timer w/ specified resolution. res_ns = 0 for milli sec timer */
typedef bcm_fsm_timer_t* (*bcm_fsm_create_timer_t)(
	bcm_fsm_timer_ctx_t *timer_ctx,
	uint res_ns, bcm_fsm_timer_func_t callback, bcm_fsm_t *fsm);

/* set timer - used by fsm to schedule a callback. note: when delay=0,
 * timer is still set and the timer fires (almost) immediately. this is
 * unlike some timer semantics that clears the timer when delay = 0
 * delay is specified in units of res_ns requested in create_timer
 * callback.
 */
typedef int (*bcm_fsm_set_timer_t)(bcm_fsm_timer_t *timer, uint64 delay);

/* clear the timer created by add timer */
typedef void (*bcm_fsm_clear_timer_t)(bcm_fsm_timer_t *timer);

/* destroy the timer */
typedef void (*bcm_fsm_destroy_timer_t)(bcm_fsm_timer_t **timer);

/* callback to get the time; time resolution is in nano seconds  */
typedef bcm_fsm_time_t (*bcm_fsm_get_time_t)(bcm_fsm_timer_ctx_t *timer_ctx);

/* timer context and callbacks - see above for member type description */
struct bcm_fsm_timer_info {
	bcm_fsm_timer_ctx_t		*ctx;		/* callback context */
	bcm_fsm_create_timer_t		create;		/* create a timer */
	bcm_fsm_destroy_timer_t		destroy;	/* destroy a timer */
	bcm_fsm_set_timer_t		set;		/* set the timer */
	bcm_fsm_clear_timer_t		clear;		/* clear the timer */
	bcm_fsm_get_time_t		get_time;	/* get current time */
};
/* end timer support */
#endif /* !BCM_FSM_USE_OSL */

/* state change notifier */

struct bcm_fsm_state_change_info {
	bcm_fsm_t		*fsm;
	bcm_fsm_options_t	options;
	bcm_fsm_state_t		cur_state;
	bcm_fsm_event_t		event;
	union {
		bcm_fsm_state_t next_state; /* for pre st ch callback */
		bcm_fsm_state_t prev_state; /* for post st ch callback */
	} u;
	uint8			pad[2];
};
typedef struct bcm_fsm_state_change_info bcm_fsm_state_change_info_t;

/* callback to notify of state change called before and after the state is updated.
 * this can be used to prevent illegal transitions and also to notify higher layers
 * creation options select which of these callbacks occur. the callback may be omitted
 * in creation parameters, in which case neither occurs. pre state change callback is
 * synchronous and post state change callback is asynchronous when not in fsm's
 * async processing context or otherwise.
 */
typedef int (*bcm_fsm_state_change_t)(bcm_fsm_ctx_t *ctx,
	bcm_fsm_state_change_info_t *info);

/* end state change notifier support */

/* event post info - used to post events - the caller or the event handler
 * is responsible for freeing the event_data after the event is handled.
 */
struct bcm_fsm_event_post_info {
	bcm_fsm_event_t		event;
	uint16			data_len;
	int32			status;
	bcm_fsm_options_t	options;
	void			*data;
};
typedef struct bcm_fsm_event_post_info bcm_fsm_event_post_info_t;

/* event info - in callback to event handlers */
struct bcm_fsm_event_info {
	const bcm_fsm_event_post_info_t *post_info;
	bcm_fsm_t		*fsm;
	bcm_fsm_ctx_t		*ctx;	 /* ctx registered at fsm creation */
	bcm_fsm_options_t	options; /* options from fsm */
	bcm_fsm_state_t		state;	 /* current state of fsm */
	uint8			pad[2];
};

/* event handler */
typedef int (*bcm_fsm_event_handler_t)(bcm_fsm_event_info_t *event_info);

/* event handler info registered with fsm */
struct bcm_fsm_event_handler_info {
	bcm_fsm_state_t		state;	/* in this state */
	bcm_fsm_event_t		event;	/* for this event */
	bcm_fsm_options_t	options; /* using these options */
	bcm_fsm_event_handler_t handler; /* post to this handler */
	bcm_fsm_state_t		next_state; /* and enter next state */
	uint8			pad[2];
};
typedef struct bcm_fsm_event_handler_info bcm_fsm_event_handler_info_t;

/* state entry handler */
typedef int (*bcm_fsm_on_state_entry_t)(bcm_fsm_ctx_t *ctx, bcm_fsm_state_t state);
/* state handler info */
struct bcm_fsm_state_handler_info {
	bcm_fsm_state_t			state;
	bcm_fsm_on_state_entry_t	on_entry;
};
typedef struct bcm_fsm_state_handler_info bcm_fsm_state_handler_info_t;

/* debug support */
enum {
	BCM_FSM_LOG_NONE	= 0,	/* disabled */
	BCM_FSM_LOG_ERR		= 1,	/* errors */
	BCM_FSM_LOG_WARN	= 2,	/* warning */
	BCM_FSM_LOG_INFO	= 3,	/* informational */
	BCM_FSM_LOG_DBG		= 4,	/* debug */
	BCM_FSM_LOG_TRC		= 5,	/* trace */
	BCM_FSM_LOG_TRC2	= 6	/* more trace */
};
typedef uint8 bcm_fsm_log_level_t;
typedef void (*bcm_fsm_log_func_t)(bcm_fsm_ctx_t *ctx, const char *fmt, ...);

/* unhandled error reporting */
typedef void (*bcm_fsm_unhandled_t)(bcm_fsm_ctx_t *ctx, int status);

/* fsm event/state name entry */
struct bcm_fsm_name {
	uint16 id;
	const char *name;
};
typedef struct bcm_fsm_name bcm_fsm_name_t;

/* creation parameters */
struct bcm_fsm_params {
	bcm_fsm_ctx_t			*ctx;
	const char			*name;		/* fsm name */
	uint16				id;		/* fsm id */
	bcm_fsm_state_t			initial_state;	/* init state */
	osl_t				*osh;		/* osl handle */
	bcm_fsm_state_change_t		st_ch;		/* state change callback */
	bcm_fsm_options_t		options;	/* fsm options */
	bcm_fsm_unhandled_t		unhandled_error;	/* error callback */
	bcm_fsm_t			*parent;	/* parent fsm - can be 0 */

	/* add additional fields above */
#ifndef BCM_FSM_USE_OSL
	/* non osl variant, for unit test */
	bcm_fsm_timer_info_t		*timer_info;	/* timer support */
	bcm_fsm_alloc_info_t		*alloc_info;	/* allocation support */
#endif /* !BCM_FSM_USE_OSL */

#ifdef BCM_FSM_DEBUG
	/* debug support  */
	bcm_fsm_log_level_t		log_level; /* <= level will be logged if not 0 */
	uint8				pad[3];
	bcm_fsm_log_func_t		log_func;
	const bcm_fsm_name_t		*event_names;	/* fsm user event name table */
	uint16				num_events;	/* num of user event names */
	uint16				num_states;	/* num of user state names */
	const bcm_fsm_name_t		*state_names;	/* fsm user state name table */
#endif /* BCM_FSM_DEBUG */
};

/* async callback */
typedef int (*bcm_fsm_async_callback_t)(bcm_fsm_ctx_t *ctx, void *arg);

/* info about the fsm */
struct bcm_fsm_info {
	bcm_fsm_options_t	options;
	bcm_fsm_state_t state;
	bcm_fsm_event_t	event;	/* valid if in event handler */
	/* other fields here */
};
typedef struct bcm_fsm_info bcm_fsm_info_t;

/* fsm counters */
typedef uint32 bcm_fsm_counter_t;

struct bcm_fsm_counters {
	bcm_fsm_counter_t	t_create_low; /* creation time */
	bcm_fsm_counter_t	t_create_hi;
	bcm_fsm_counter_t	t_last_low;   /* last get time */
	bcm_fsm_counter_t	t_last_hi;
	bcm_fsm_counter_t	t_st_ch_low; /* time of last state change */
	bcm_fsm_counter_t	t_st_ch_hi;

	bcm_fsm_counter_t	n_err;			/* errors */
	bcm_fsm_counter_t	n_st_ch;		/* state changes */
	bcm_fsm_counter_t	n_events;		/* events handled */
	bcm_fsm_counter_t	n_async_cb;		/* async callbacks handled */
	bcm_fsm_counter_t	n_async_cb_post;	/* async callbacks posted */
	bcm_fsm_counter_t	n_ev_post;		/* events posted - incl. errors */
	bcm_fsm_counter_t	n_bad_post;		/* events posts w/ errors */
	bcm_fsm_counter_t	n_async_discards;	/* events/callbacks discarded */
	bcm_fsm_counter_t	n_handler_err;		/* errors from handlers */
	bcm_fsm_counter_t	n_evq_ent;		/* no of evq entries */
	bcm_fsm_counter_t	n_evq_max;		/* max no of evq entries */

};
typedef struct bcm_fsm_counters bcm_fsm_counters_t;

/* note: bcm_fsm error codes are defined in bcmerror.h */

/* prototypes */

/* create fsm using parameters */
int bcm_fsm_create(const bcm_fsm_params_t *params, bcm_fsm_t **fsm);

/* destroy the fsm */
void bcm_fsm_destroy(bcm_fsm_t **fsm);

/* register handlers - all handlers are registered together. for a
 * given state and event combination, there should be exactly one
 * handler for an event. we may support multiple handlers in the future
 * for an event using fsm options to dispatch to all the handlers for
 * a state. If specified, the entry handlers for a given state are
 * called when a state is entered i.e after the state change callback.
 */
int bcm_fsm_register_handlers(bcm_fsm_t *fsm,
	const bcm_fsm_event_handler_info_t *evhi, uint16 num_evhi,
	const bcm_fsm_state_handler_info_t *shi, uint16 num_shi);

/* post an event. recursion is allowed - if a handler posts events, it
 * is executed in an asynchronous context. if handler is registered with
 * async option, it is also executed asynchronously. The options specified
 * in the post info may override the handler registration options.
 * it also ensures that the event and the transition are valid.
 */
int bcm_fsm_post_event(bcm_fsm_t *fsm,
	const bcm_fsm_event_post_info_t *post_info, uint64 delay_us);

/* get the parent fsm. only available in event handlers */
bcm_fsm_t* bcm_fsm_get_parent(bcm_fsm_t *fsm);

/* change state of fsm - optionally called by event handlers where
 * the next state may be determined by the handler given the
 * current state and the event when there are multiple next states
 * for an event in a given state.
 *
 * Unless overridden in handler info or via handler return status,
 * state changes to the next state specified in the handler info table
 * when a handler returns and state change (pre/post) callbacks are
 * invoked.
 */
int bcm_fsm_change_state(bcm_fsm_t *fsm, bcm_fsm_state_t new_state);

/* execute callback asynchronously */
int bcm_fsm_async(bcm_fsm_t *fsm, bcm_fsm_options_t options,
	bcm_fsm_async_callback_t cb, void *arg, uint arg_len, uint64 delay_us);

/* get information about the fsm */
int bcm_fsm_get_info(bcm_fsm_t *fsm, bcm_fsm_info_t *info);
bcm_fsm_state_t bcm_fsm_get_state(bcm_fsm_t *fsm);

/* get fsm counters */
int bcm_fsm_get_counters(bcm_fsm_t *fsm, const bcm_fsm_counters_t **cnt);

/* dump */
void bcm_fsm_dump(bcm_fsm_t *fsm, struct bcmstrbuf *buf);

#ifdef BCM_FSM_DEBUG
const char* fsm_event_name(bcm_fsm_t *fsm, bcm_fsm_event_t event);
const char* fsm_state_name(bcm_fsm_t *fsm, bcm_fsm_state_t state);
#else
#define fsm_state_name(fsm, state) NULL
#define fsm_event_name(fsm, event) NULL
#endif /* BCM_FSM_DEBUG */

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* _BCM_FSM_H_ */
