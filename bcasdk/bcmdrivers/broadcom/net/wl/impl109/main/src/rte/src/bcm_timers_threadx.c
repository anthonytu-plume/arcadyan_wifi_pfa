/** \file bcm_timers_threadx.c
 *
 * ThreadX timer services.
 *
 * See https://confluence.broadcom.net/display/BCAWLAN/Timer+services
 * See https://confluence.broadcom.net/display/WLAN/WLAN+DataPathDispatcher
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
 * $Id: bcm_timers_threadx.c 852895 2025-03-03 10:54:56Z $
 */

#include <rte.h>
#include "rte_priv.h"
#include <bcm_globals.h>
#include <bcm_btrace.h>
#include <bcm_context.h>
#include <bcm_cmd.h>
#include <bcm_timers.h>
#include <bcm_scheduler_s3.h>
#include <bcm_intr_mgmt.h>
#include <bcm_intstats_priv.h>
#include <tx_api.h>
#include <tx_timer.h>
#include <threadx_low_power.h>
#include "threadx_low_power_priv.h"
#include <bcm_buzzz.h>

#if !defined(DONGLEBUILD)
#error "Timer services only supported on ThreadX"
#endif /* !DONGLEBUILD */

#if !defined(TX_TIMER_PROCESS_IN_ISR)
#error "ThreadX timer expiration processing should be done in interrupt context"
#endif /* !TX_TIMER_PROCESS_IN_ISR */

// #region Private definitions

/* Timer services context */
struct timer_instance
{
	osl_t			*osh;
	bcm_timer_t		*timers;	/* All timers */
};

/* Timer context */
struct timer
{
	timer_instance_t	*instance;	/* Backreference to timer services context */
	TX_TIMER		handle;		/* OS timer */
	timer_fn_t		fn;		/* Callback function */
	void			*context;	/* Callback function context */
	time_us_t		timeout;	/* Timeout value or interval */
	timer_mode_t		mode;		/* Mode flags */
	bool			active;		/* Timer is running */
	bool			destroyed;	/* Timer is destroyed */
	bool			periodic;	/* Reschedule on timeout */
	worklet_t		*worklet;	/* Callback function worklet */
	bcm_timer_t		*next_all;	/* All timers list */
	time_us_t		expires;	/* Expiration time */
	void			*cpuutil;	/* CPU Util context */

#if defined(BCM_TIMERS_STATS)
	struct {
		uint32		start_count;	/* Start count */
		uint32		invoke_count;	/* Invoke count */
		time_us_t	timeout_time;	/* OS timer expiration timestamp */
		intstats_val_t	expire_delay;	/* OS timer expiration delay */
		time_us_t	schedule_time;	/* Callback funciton scheduling timestamp */
		intstats_val_t	schedule_delay;	/* Scheduling delay */
	} s;
#endif /* BCM_TIMERS_STATS */
};

static timer_state_t timer_get_state_internal(bcm_timer_t *timer);

/* Locking */
typedef int_lock_state_t			timers_lock_state_t;
#define timers_lock(instance, state)		int_lock((instance)->osh, (state))
#define timers_unlock(instance, state)		int_unlock((instance)->osh, (state))

// #endregion

// #region Command handlers

#if defined(BCM_TIMERS_CMDS)

static void
timer_cmd_reset(timer_instance_t *instance)
{
#if defined(BCM_TIMERS_STATS)
	bcm_timer_t *timer = instance->timers;

	while (timer != NULL) {
		memset(&timer->s, 0, sizeof(timer->s));
		timer = timer->next_all;
	}
#endif /* BCM_TIMERS_STATS */
}

static void
timer_cmd_status(timer_instance_t *instance, int argc, char **argv, struct bcmstrbuf *buf)
{
	bcm_timer_t *timer = instance->timers;
	bool dump_all, reset;
	uint start_count = 1;
	timer_state_t state;

	if (argc < 2 || bcm_has_option_str("?", argc-2, argv+2, NULL)) {
		bcm_bprintf(buf, "['all'] ['reset']\n");
		return;
	}

	dump_all = bcm_has_option("all",   argc-2, argv+2, NULL);
	reset    = bcm_has_option("reset", argc-2, argv+2, NULL);

	bcm_bprintf(buf, "time: %10u\n", (time_us_t)timer_module_get_time(TIME_SOURCE_DRT));
	bcm_bprintf(buf, "\n");

	bcm_bprintf(buf, "%5s %10s %3s %4s %10s %10s %10s %10s %10s %10s %10s %10s %-10s %s\n",
		"STATE", "TIMEOUT", "PER", "MODE", "START_CNT", "INVOKE_CNT",
		"XDELAY_MIN", "XDELAY_AVG", "XDELAY_MAX", "SDELAY_MIN", "SDELAY_AVG", "SDELAY_MAX",
		"WORKLET", "TARGET");

	while (timer != NULL) {
#if defined(BCM_TIMERS_STATS)
		start_count = timer->s.start_count;
#endif /* BCM_TIMERS_STATS */
		if (dump_all || start_count != 0) {
			state = timer_get_state_internal(timer);

			bcm_bprintf(buf,
				" %c%c%c%c %10u %3u 0x%02x %10u %10u "
				"%10u %10u %10u %10u %10u %10u [%p] [%p] %s\n",
				(state & TIMER_STATE_ACTIVE)    ? 'A' : '.',
				(state & TIMER_STATE_PENDING)   ? 'P' : '.',
				(state & TIMER_STATE_EXECUTING) ? 'X' : '.',
				(state & TIMER_STATE_INVALID)   ? 'I' : '.',
				timer->timeout, timer->periodic, timer->mode,
#if defined(BCM_TIMERS_STATS)
				timer->s.start_count, timer->s.invoke_count,
				intstats_value_min(&timer->s.expire_delay),
				intstats_value_avg(&timer->s.expire_delay),
				intstats_value_max(&timer->s.expire_delay),
				intstats_value_min(&timer->s.schedule_delay),
				intstats_value_avg(&timer->s.schedule_delay),
				intstats_value_max(&timer->s.schedule_delay),
#else /* BCM_TIMERS_STATS */
				0, 0, 0, 0, 0, 0, 0, 0,
#endif /* BCM_TIMERS_STATS */
				timer->worklet, timer->fn,
				timer_get_id(timer));
		}
		timer = timer->next_all;
	}

	if (reset) {
		timer_cmd_reset(instance);
	}
}

#if defined(ENABLE_TEST_TIMERS)

static void
test_timer_cb(bcm_timer_t *timer)
{
	printf("%s time:%u\n", timer_get_id(timer),
		(time_us_t)timer_module_get_time(TIME_SOURCE_SYS));
}

#endif /* ENABLE_TEST_TIMERS */

/**
 * Handle timer module command
 *
 * timers status ['all'] ['reset']
 *	Show current statistics for timers.
 *	Show status of the specified scheduler. By default will show only active timers,
 *	unless 'all' option is specified. Option 'reset' will reset statistics.
 *
 * timers reset
 *	Reset statistics.
 *
 * @param context	Context as specified to @see bcm_cmd_add_handler.
 * @param argc		Argument count.
 * @param argv		Pointer to argument strings.
 * @param buf		Pointer to response buffer.
 * @return		BCME_OK to indicate success.
 */

static int
BCMPAGEABLEFN(timer_cmd)(void *context, uint argc, char **argv, struct bcmstrbuf *buf)
{
	timer_instance_t *instance = (timer_instance_t*)context;
	timers_lock_state_t saved;

	timers_lock(instance, saved);

	if (argc > 1) {
		if (!strcmp(argv[1], "status")) {
			timer_cmd_status(instance, argc, argv, buf);
		} else if (!strcmp(argv[1], "reset")) {
			timer_cmd_reset(instance);
#if defined(ENABLE_TEST_TIMERS)
		} else if (!strcmp(argv[1], "test")) {
			bcm_timer_t *test;
			test = timer_create(instance->osh, test_timer_cb, NULL);
			timer_start(test, 1000000, TRUE);
#endif /* ENABLE_TEST_TIMERS */
		} else {
			bcm_bprintf(buf, "unknown command\n");
		}
	} else {
		bcm_bprintf(buf, "usage: %s ['status'|'reset']\n", argv[0]);
	}

	timers_unlock(instance, saved);

	return BCME_OK;
}

#endif /* BCM_TIMERS_CMDS */

// #endregion

// #region Internal functions

/**
 * Statistics helper function for timer start event.
 *
 * @param timer		Pointer to timer.
 */

static void
stats_notify_start(bcm_timer_t *timer)
{
#if defined(BCM_TIMERS_STATS)
	timer->s.start_count++;
	timer->s.timeout_time = timer_module_get_time(TIME_SOURCE_SYS) + timer->timeout;
#endif /* BCM_TIMERS_STATS */
}

/**
 * Statistics helper function for timer expire event.
 *
 * @param timer		Pointer to timer.
 */

static void
stats_notify_expire(bcm_timer_t *timer)
{
#if defined(BCM_TIMERS_STATS)
	time_us_t now = timer_module_get_time(TIME_SOURCE_SYS);
	if (timer->s.timeout_time != 0) {
		int32 delta = (int32)now - timer->s.timeout_time;
		intstats_value_update(&timer->s.expire_delay, MAX(delta, 0));
	}
	timer->s.schedule_time = now;
#endif /* BCM_TIMERS_STATS */
}

/**
 * Statistics helper function for callback function execute event.
 *
 * @param timer		Pointer to timer.
 */

static void
stats_notify_invoke(bcm_timer_t *timer)
{
#if defined(BCM_TIMERS_STATS)
	timer->s.invoke_count++;
	if (timer->s.schedule_time != 0) {
		intstats_value_update(&timer->s.schedule_delay,
			timer_module_get_time(TIME_SOURCE_SYS) - timer->s.schedule_time);
	}
#endif /* BCM_TIMERS_STATS */
}

/**
 * Add a timer to the global timers list.
 *
 * @param timer		Pointer to timer.
 */

static void
timer_register(bcm_timer_t *timer)
{
	timer_instance_t *instance;
	timers_lock_state_t saved;

	ASSERT(timer != NULL);
	ASSERT(timer->instance != NULL);
	ASSERT(timer->next_all == NULL);

	instance = timer->instance;

	timers_lock(instance, saved);

	timer->next_all =  instance->timers;
	instance->timers = timer;

	timers_unlock(instance, saved);
}

/**
 * Remove a timer from the global timers list.
 *
 * @param timer		Pointer to timer.
 */

static void
timer_unregister(bcm_timer_t *timer)
{
	timer_instance_t *instance;
	timers_lock_state_t saved;
	bcm_timer_t *it;

	ASSERT(timer != NULL);
	ASSERT(timer->instance != NULL);

	instance = timer->instance;

	timers_lock(instance, saved);

	if (instance->timers == timer) {
		instance->timers = timer->next_all;
	} else {
		for (it = instance->timers; it != NULL; it = it->next_all) {
			if (it->next_all == timer) {
				it->next_all = timer->next_all;
				break;
			}
		}
	}
	timer->next_all = NULL;

	timers_unlock(instance, saved);
}

/**
 * Delete the specified timer.
 *
 * @param timer		Pointer to timer.
 */

static void
timer_destroy_internal(bcm_timer_t *timer)
{
	ASSERT(timer != NULL);
	ASSERT(timer->instance != NULL);
	ASSERT_NOT_ISR(timer->instance->osh);

	timer->cpuutil = /* Unbind Timer from CPU Util context */
		HND_CPUUTIL_CONTEXT_PUT(HND_CPUUTIL_CONTEXT_TMR, timer->cpuutil);

	timer_unregister(timer);

	MFREE(timer->instance->osh, timer, sizeof(bcm_timer_t));
}

/**
 * Start the specified timer.
 *
 * @param timer		Pointer to timer.
 */

static bool
timer_start_internal(bcm_timer_t *timer)
{
	time_us_t timeout;

	ASSERT(timer != NULL);
	ASSERT(timer->instance != NULL);
	ASSERT(timer->timeout != 0);
	ASSERT(timer->active == FALSE);
	ASSERT(timer->destroyed == FALSE);
	ASSERT_NO_INTERRUPTS(timer->instance->osh);

	/* Compensate for time last updated */
	timeout = timer->timeout + threadx_low_power_time_since_update();

	if (tx_timer_change(&timer->handle, timeout, 0) == TX_SUCCESS) {
		if (tx_timer_activate(&timer->handle) == TX_SUCCESS) {
			timer->active = TRUE;

			btrace(timer->instance->osh,
				BTRACE_EVT_CAT_TIMERS, BTRACE_EVT_TYPE_TIMER_START,
				btrace_get_id(timer->fn), timer->timeout);

			/* Determine next timer expiry and update the hardware timer */
			threadx_schedule_timer();
			return TRUE;
		}
	}

	ASSERT(FALSE);
	return FALSE;
}

/**
 * Handle the worklet for a timer.
 *
 * This function will be called in the context of the worklet target thread.
 *
 * @param cbdata	Pointer to timer.
 * @return		TRUE to reschedule.
 */

static bool
handle_worklet_for_timer(void *cbdata)
{
	bcm_timer_t *timer = (bcm_timer_t*)cbdata;

	ASSERT(timer != NULL);
	ASSERT(timer->instance != NULL);
	ASSERT(timer->fn != NULL);
	ASSERT_NOT_ISR(timer->instance->osh);

	if (timer->destroyed == FALSE) {
		btrace(timer->instance->osh, BTRACE_EVT_CAT_TIMERS, BTRACE_EVT_TYPE_TIMER_CB_START,
			btrace_get_id(timer->fn), btrace_get_id(timer));

		stats_notify_invoke(timer);

		HND_CPUUTIL_NOTIFY(HND_CPUUTIL_TRANS_TMR_ENT, timer->cpuutil);
		BUZZZ_LVL3(HND_TMR_ENT, 1, (uint32)timer->fn);

		/* Invoke timer callback */
		(timer->fn)(timer);

		BUZZZ_LVL3(HND_TMR_RTN, 0);
		HND_CPUUTIL_NOTIFY(HND_CPUUTIL_TRANS_TMR_EXT, timer->cpuutil);

		btrace(timer->instance->osh, BTRACE_EVT_CAT_TIMERS, BTRACE_EVT_TYPE_TIMER_CB_END,
			btrace_get_id(timer->fn));
	}

	if (timer->destroyed == TRUE) {
		/* Timer worklet is not in use, free the timer and worklet now. */
		worklet_destroy(timer->worklet);
		timer_destroy_internal(timer);
	}

	/* Don't reschedule worklet */
	return FALSE;
}

/**
 * ThreadX timer callback function.
 *
 * @note Assumes TX_TIMER_PROCESS_IN_ISR is defined.
 *
 * @param arg		Pointer to timer.
 */

static void
timer_callback(ULONG arg)
{
	bcm_timer_t *timer = (bcm_timer_t*)arg;

	ASSERT(timer != NULL);
	ASSERT(timer->instance != NULL);
	ASSERT_IN_ISR(timer->instance->osh);

	if (timer->destroyed == FALSE && timer->active == TRUE) {
		timer->active = FALSE;

		btrace(timer->instance->osh, BTRACE_EVT_CAT_TIMERS, BTRACE_EVT_TYPE_TIMER_EXPIRE,
			btrace_get_id(timer->fn));

		stats_notify_expire(timer);

		if (timer->periodic) {
			stats_notify_start(timer);
			timer_start_internal(timer);
		}

		/* Schedule worklet for executing the timer callback function */
		(void)worklet_schedule(timer->worklet);
	}
}

/**
 * Get timer state.
 *
 * @note Assumes timer module lock is held.
 *
 * @param timer		Pointer to timer.
 * @return		Timer state, @see timer_state_t.
 */

static timer_state_t
timer_get_state_internal(bcm_timer_t *timer)
{
	timer_state_t state = TIMER_STATE_IDLE;

	ASSERT(timer != NULL);

	if (!timer->destroyed) {
		if (timer->active) {
			state |= TIMER_STATE_ACTIVE;
		}

		if (worklet_is_pending(timer->worklet)) {
			state |= TIMER_STATE_PENDING;
		}
		if (worklet_is_executing(timer->worklet)) {
			state |= TIMER_STATE_EXECUTING;
		}
	} else {
		state = TIMER_STATE_INVALID;
	}

	return state;
}

// #endregion

// #region External functions

/**
 * Initialize timer services module.
 *
 * @param osh		Pointer to OS handle.
 * @return		TRUE on success.
 */

bool
BCMATTACHFN(timer_module_init)(osl_t *osh)
{
	timer_instance_t *instance;

	ASSERT(timer_get_inst(osh) == NULL);	/* Only one instance allowed */

	instance = (timer_instance_t*)MALLOCZ(osh, sizeof(timer_instance_t));
	if (instance != NULL) {
		instance->osh = osh;

		/* Store handle in per-driver storage */
		globals(osh)->timer_instance = instance;

		/* Initialize low power mode */
		threadx_low_power_init();

#if defined(BCM_TIMERS_CMDS)
		bcm_cmd_add_handler(osh, "timers", timer_cmd, instance);
#endif /* BCM_TIMERS_CMDS */
	}

	ASSERT(instance != NULL);
	return instance != NULL;
}

/**
 * Deinitialize timer services module.
 *
 * @param osh		Pointer to OS handle.
 */

void
BCMATTACHFN(timer_module_deinit)(osl_t *osh)
{
	timer_instance_t *instance;

	instance = timer_get_inst(osh);
	if (instance != NULL) {
		/* Clear instance handle in per-driver storage */
		globals(osh)->timer_instance = NULL;

		MFREE(osh, instance, sizeof(timer_instance_t));
	}
}

/**
 * Get timer module instance.
 *
 * @param osh		Pointer to OS handle. This value is only used in NIC driver model.
 * @return		Pointer to timers module instance.
 */

timer_instance_t*
timer_get_inst(osl_t *osh)
{
	/* Get handle from per-driver storage */
	return globals(osh)->timer_instance;
}

/**
 * Enable or disable processing of timers.
 *
 * @param osh		Pointer to OS handle.
 * @param enable	TRUE to enable timer processing.
 */

void
timer_module_control(osl_t *osh, bool enable)
{
}

/**
 * Get the current time.
 *
 * @note For internal use by Timer services, or by clients that need access to one of the
 *       alternative time sources used internally by Timer services. You should probably use
 *       OSL_SYSUPTIME_US to get the current system time.
 *
 * @param source	Time source, @see time_source_t.
 * @return		Current time.
 */

time64_us_t
timer_module_get_time(time_source_t source)
{
	BCM_REFERENCE(source);

	/* We only support system uptime as the time source */
	return OSL_SYSUPTIME_US();
}

/**
 * Create a timer.
 *
 * The @see TIMER_MODE_HIGH_RES mode flag is ignored as on FD the timer services natively
 * support microsecond timer resolution.
 *
 * A scheduler must have been created for the specified target thread, @see scheduler_create.
 *
 * @param osh		Pointer to OS handle.
 * @param fn		Pointer to target function.
 * @param context	Pointer to target function context.
 * @param priority	Priority of the worklet for invoking the target function.
 * @param mode		Timer mode, @see timer_mode_t.
 * @param thread	Pointer to target thread, or NULL to specify the current thread.
 * @param id		Timer id.
 * @return		Pointer to timer, or NULL on error.
 */

bcm_timer_t*
timer_create_internal(osl_t *osh, timer_fn_t fn, void *context, priority_t priority,
	timer_mode_t mode, osl_ext_task_t *thread, const char *id)
{
	bcm_timer_t *timer;

	osh = hnd_osh;

	ASSERT(fn != NULL);
	ASSERT_NOT_ISR(osh);

	BUZZZ_LVL4(HND_TMR_CRT, 1, (uint32)CALL_SITE);

	/* Clear unused flag, as timers are high resolution always */
	mode &= ~TIMER_MODE_HIGH_RES;

	timer = (bcm_timer_t*)MALLOCZ_NOPERSIST(osh, sizeof(bcm_timer_t));
	if (timer != NULL) {
		timer->instance = timer_get_inst(osh);
		timer->fn	= fn;
		timer->context	= context;
		timer->mode	= mode;

		timer->cpuutil = /* Bind Timer execution context to CPU Util context */
			HND_CPUUTIL_CONTEXT_GET(HND_CPUUTIL_CONTEXT_TMR, (uint32)fn);

		/* Create a worklet for handling the timer callback */
		timer->worklet = worklet_create_internal(handle_worklet_for_timer, timer,
			priority, SCHEDULER_DEFAULT_TIMER_QUOTA,
			scheduler_get_inst(osh, thread), id);
		if (timer->worklet != NULL) {
#if defined(BCM_INTSTATS)
			/* Update worklet stats identifiers */
			intstats_t *stats = worklet_get_stats(timer->worklet);
			if (stats != NULL) {
				stats->target = fn;
				stats->type   = OBJ_TYPE_TMR_FN;
			}
#endif /* BCM_INTSTATS */

			/* Create underlying OS timer */
			if (tx_timer_create(&timer->handle, (char*)(uintptr)id,
				timer_callback, (ULONG)timer,
				0xffffffff, 0, TX_NO_ACTIVATE) == TX_SUCCESS)
			{
				timer_register(timer);
				return timer;
			}

			worklet_destroy(timer->worklet);
		}

		timer_destroy_internal(timer);
	}

	return NULL;
}

/**
 * Destroy a timer.
 *
 * @note If the timer callback function is executing at the time of the call, it will run to
 *	 completion. The timer callback function and any functions that manipulate the timer
 *	 should be able to handle this situation.
 * @note For short-lived timers, consider reusing the timer instead.
 *
 * @param timer		Pointer to timer.
 */

void
timer_destroy(bcm_timer_t *timer)
{
	timers_lock_state_t saved;

	ASSERT(timer != NULL);
	ASSERT(timer->instance != NULL);
	ASSERT_NOT_ISR(timer->instance->osh);

	BUZZZ_LVL4(HND_TMR_DEL, 1, (uint32)CALL_SITE);

	timers_lock(timer->instance, saved);

	if (timer != NULL && timer->destroyed == FALSE) {

		timer_stop(timer);
		tx_timer_delete(&timer->handle);

		timer->destroyed = TRUE;

		if (worklet_is_pending_or_executing(timer->worklet) == FALSE) {
			/* Timer worklet is not in use, free the timer and worklet now. */
			worklet_destroy(timer->worklet);
			timer_destroy_internal(timer);
		} else {
			/* Timer worklet is in use. Mark the timer as destroyed and schedule
			 * the worklet to have the target thread do the cleanup of the
			 * timer and worklet.
			 */
			worklet_schedule(timer->worklet);
		}
	}

	timers_unlock(timer->instance, saved);
}

/**
 * Start a timer.
 *
 * When the specified time interval elapses, a worklet for executing the timer callback function
 * is scheduled. This worklet can experience an additional delay before it is being executed by
 * the scheduler. For periodic timers, the timer is restarted as soon as it elapses, so this
 * additional scheduling delay does not add to the timer interval.
 *
 * @note When using timers with 0 millisecond timeouts just for deferring work, consider
 *	 creating and scheduling a dedicated worklet (@see worklet_create,
 *	 @see worklet_schedule) instead, as this doesn't incur the overhead of a timer.
 * @note If the timer callback function is executing at the time of the call, it will run to
 *	 completion. The timer callback function and any functions that manipulate the timer
 *	 should be able to handle this situation.
 *
 * @param timer		Pointer to timer.
 * @param timeout	Timer timeout value in microseconds, can be 0 for non-periodic timers.
 * @param periodic	TRUE to restart the timer after expiration.
 * @return		TRUE on success.
 */

bool
timer_start(bcm_timer_t *timer, time_us_t timeout, bool periodic)
{
	timers_lock_state_t saved;
	bool success = FALSE;

	ASSERT(timer != NULL);
	ASSERT(timeout > 0 || periodic == FALSE);

	BUZZZ_LVL5(HND_TMR_BGN, 1, (uint32)CALL_SITE);

	timers_lock(timer->instance, saved);

	ASSERT(timer->destroyed == FALSE);
	if (timer->destroyed == FALSE) {
		timer_stop(timer);

		timer->timeout  = timeout;
		timer->periodic = periodic;

		stats_notify_start(timer);

		/* Shortcut for 0ms timers */
		if (timeout == 0) {
			/* Schedule worklet for executing timer callback function */
			if (worklet_schedule(timer->worklet) == TRUE) {
				stats_notify_expire(timer);
			}
			success = TRUE;
		} else {
			/* Both single-shot and periodic timers are started as single-shot
			 * so we are able to reprogram the hardware timer on expiration
			 */
			success = timer_start_internal(timer);
		}
	}

	timers_unlock(timer->instance, saved);

	return success;
}

/**
 * Stop a timer.
 *
 * @note If the timer callback function is executing at the time of the call, it will run to
 *	 completion. The timer callback function and any functions that manipulate the timer
 *	 should be able to handle this situation.
 *
 * @param timer		Pointer to timer.
 * @return		TRUE if the timer callback worklet was not being executed at the
 *			time of the call.
 */

bool
timer_stop(bcm_timer_t *timer)
{
	timers_lock_state_t saved;
	bool cancelled = TRUE;

	ASSERT(timer != NULL);
	/* coverity[REVERSE_INULL] */
	ASSERT(timer->destroyed == FALSE);

	BUZZZ_LVL5(HND_TMR_END, 1, (uint32)CALL_SITE);

	timers_lock(timer->instance, saved);

	if (timer != NULL && timer->destroyed == FALSE) {
		if (timer->active == TRUE) {
			timer->periodic = FALSE;
			timer->active   = FALSE;
			tx_timer_deactivate(&timer->handle);

			btrace(timer->instance->osh, BTRACE_EVT_CAT_TIMERS,
				BTRACE_EVT_TYPE_TIMER_STOP, btrace_get_id(timer->fn));
		}
		cancelled = worklet_cancel(timer->worklet);
	}

	timers_unlock(timer->instance, saved);

	return cancelled;
}

/**
 * Get the timer identifier.
 *
 * @param timer		Pointer to timer.
 * @return		Timer identifier.
 */

const char*
timer_get_id(bcm_timer_t *timer)
{
	ASSERT(timer != NULL);
	ASSERT(timer->worklet != NULL);
	return worklet_get_id(timer->worklet);
}

/**
 * Get the timer target function context.
 *
 * @param timer		Pointer to timer.
 * @return		Target function context.
 */

void*
timer_get_context(bcm_timer_t *timer)
{
	ASSERT(timer != NULL);
	return timer->context;
}

/**
 * Get the timer timeout value.
 *
 * @param timer		Pointer to timer.
 * @return		Timeout value in microseconds.
 */

time_us_t
timer_get_timeout(bcm_timer_t *timer)
{
	ASSERT(timer != NULL);
	return timer->timeout;
}

/**
 * Check if timer is active.
 *
 * @param timer		Pointer to timer.
 * @return		TRUE if active
 */

bool
timer_is_active(bcm_timer_t *timer)
{
	ASSERT(timer != NULL);
	return timer->active;
}

/**
 * Check if timer is periodic.
 *
 * @param timer		Pointer to timer.
 * @return		TRUE if periodic
 */

bool
timer_is_periodic(bcm_timer_t *timer)
{
	ASSERT(timer != NULL);
	return timer->periodic;
}

/**
 * Get timer statistics info.
 *
 * This function depends on the BCM_INTSTATS feature being enabled.
 *
 * @param timer		Pointer to timer.
 * @return		Statistics context, or NULL if not available.
 */

intstats_t*
timer_get_stats(bcm_timer_t *timer)
{
	return timer ? worklet_get_stats(timer->worklet) : NULL;
}

/**
 * Get timer state.
 *
 * @param timer		Pointer to timer.
 * @return		Timer state, @see timer_state_t.
 */

timer_state_t
timer_get_state(bcm_timer_t *timer)
{
	timers_lock_state_t saved;
	timer_state_t state;

	ASSERT(timer != NULL);

	timers_lock(timer->instance, saved);

	state = timer_get_state_internal(timer);

	timers_unlock(timer->instance, saved);

	return state;
}

// #endregion
