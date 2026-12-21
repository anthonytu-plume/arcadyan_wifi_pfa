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
 * $Id: bcm_timers_threadx.c 879561 2026-09-24 20:13:51Z $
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
		time_us_t	schedule_time;	/* Callback function scheduling timestamp */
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

/**
 * Reset timer statistics.
 *
 * @param instance	Pointer to timer module instance.
 */
static void
BCMPAGEABLEFN(timer_cmd_reset)(timer_instance_t *instance)
{
#if defined(BCM_TIMERS_STATS)
	bcm_timer_t *timer = instance->timers;

	while (timer != NULL) {
		memset(&timer->s, 0, sizeof(timer->s));
		timer = timer->next_all;
	}
#endif /* BCM_TIMERS_STATS */
}

/**
 * Helper function to check if a timer id matches the filter.
 *
 * @param timer		Pointer to timer.
 * @param id		Pointer to timer id, or NULL to match all.
 * @return		TRUE if entry matches filter.
 */
static bool
BCMPAGEABLEFN(timer_matches_filter)(bcm_timer_t *timer, const char *id)
{
	/* No filter means match all */
	if (!id || !*id) {
		return TRUE;
	}

	const char *timer_id = timer_get_id(timer);
	if (timer_id) {
		if (bcmstrstr(timer_id, id) != NULL) {
			return TRUE;
		}
	}

	return FALSE;
}

/**
 * Handle 'timers status' sub-command.
 *
 * @param instance	Pointer to timer module instance.
 * @param argc		Argument count passed to the command.
 * @param argv		Pointer to array of argument strings.
 * @param buf		Pointer to response buffer for command output.
 */
static void
BCMPAGEABLEFN(timer_cmd_status)(timer_instance_t *instance, int argc, char **argv,
	struct bcmstrbuf *buf)
{
	bcm_timer_t *timer = instance->timers;
	bool dump_all, reset;
	uint start_count = 1;
	timer_state_t state;
	const char *timer_filter = NULL;
	uint page = 1;

	const uint page_count = 2;
	static const char *page_descriptions[] = {
		"unknown", "basic", "timing"
	};

	if (bcm_cmd_is_cry_for_help(argc-1, argv+1, TRUE, FALSE)) {
		bcm_bprintf(buf,
			"usage: %s %s [all] [reset] [id:<name>] [page:<n>]\n", argv[0], argv[1]);
		return;
	}

	argc -= 2;
	argv += 2;

	dump_all = bcm_cmd_has_option(argc, argv, "all", NULL);
	reset    = bcm_cmd_has_option(argc, argv, "reset", NULL);
	(void)     bcm_cmd_has_option_str(argc, argv, "id", &timer_filter);
	(void)     bcm_cmd_has_option(argc, argv, "page", &page);

	page = MAX(1, page);
	if (page > page_count) {
		bcm_bprintf(buf, "invalid page %u\n", page);
		return;
	}

	bcm_bprintf(buf, "time: %10u\n", (time_us_t)timer_module_get_time(TIME_SOURCE_DRT));
	bcm_bprintf(buf, "\n");

	if (page == 1) {
		/* Page 1: Show basic info and counters */
		bcm_bprintf(buf, "%5s %10s %3s %4s %10s %10s %-10s %s\n",
			"STATE", "TIMEOUT", "PER", "MODE", "START_CNT", "INVOKE_CNT",
			"WORKLET", "TARGET");
	} else if (page == 2) {
		/* Page 2: Show timing info */
		bcm_bprintf(buf, "%10s %10s %10s %10s %10s %10s %-10s %s\n",
			"XDELAY_MIN", "XDELAY_AVG", "XDELAY_MAX",
			"SDELAY_MIN", "SDELAY_AVG", "SDELAY_MAX",
			"WORKLET", "TARGET");
	}

	while (timer != NULL) {
#if defined(BCM_TIMERS_STATS)
		start_count = timer->s.start_count;
#endif /* BCM_TIMERS_STATS */
		if ((dump_all || start_count != 0) &&
		    timer_matches_filter(timer, timer_filter)) {
			state = timer_get_state_internal(timer);

			if (page == 1) {
				/* Page 1: Show basic info and counters */
				bcm_bprintf(buf,
					" %c%c%c%c %10u %3u 0x%02x %10u %10u [%p] [%p] %s\n",
					(state & TIMER_STATE_HW_ACTIVE) ? 'A' : '.',
					(state & TIMER_STATE_PENDING)   ? 'P' : '.',
					(state & TIMER_STATE_EXECUTING) ? 'X' : '.',
					(state & TIMER_STATE_INVALID)   ? 'I' : '.',
					timer->timeout, timer->periodic, timer->mode,
#if defined(BCM_TIMERS_STATS)
					timer->s.start_count, timer->s.invoke_count,
#else /* BCM_TIMERS_STATS */
					0, 0,
#endif /* BCM_TIMERS_STATS */
					timer->worklet, timer->fn,
					timer_get_id(timer));
			} else if (page == 2) {
				/* Page 2: Show timing info */
				bcm_bprintf(buf,
					"%10u %10u %10u %10u %10u %10u [%p] [%p] %s\n",
#if defined(BCM_TIMERS_STATS)
					intstats_value_min(&timer->s.expire_delay),
					intstats_value_avg(&timer->s.expire_delay),
					intstats_value_max(&timer->s.expire_delay),
					intstats_value_min(&timer->s.schedule_delay),
					intstats_value_avg(&timer->s.schedule_delay),
					intstats_value_max(&timer->s.schedule_delay),
#else /* BCM_TIMERS_STATS */
					0, 0, 0, 0, 0, 0,
#endif /* BCM_TIMERS_STATS */
					timer->worklet, timer->fn,
					timer_get_id(timer));
			}
		}
		timer = timer->next_all;
	}

	bcm_cmd_paging_footer(page, page_count,
		page <= page_count ? page_descriptions[page] : "unknown", buf);

	if (reset) {
		timer_cmd_reset(instance);
	}
}

/**
 * Handle 'timers' command.
 *
 * timers status [all] [reset]
 *	Show current statistics for timers. By default will show only active timers,
 *	unless 'all' option is specified. Option 'reset' will reset statistics.
 *
 * timers reset
 *	Reset statistics.
 *
 * @param context	Pointer to context as specified when registering with @ref
 *			bcm_cmd_add_handler.
 * @param argc		Argument count passed to the command.
 * @param argv		Pointer to array of argument strings.
 * @param buf		Pointer to response buffer for command output.
 * @return		BCME_OK on success.
 */
static int
BCMPAGEABLEFN(timer_cmd)(void *context, uint argc, char **argv, struct bcmstrbuf *buf)
{
	timer_instance_t *instance = (timer_instance_t*)context;
	timers_lock_state_t saved;

	timers_lock(instance, saved);

	if (!bcm_cmd_is_cry_for_help(argc, argv, FALSE, TRUE)) {
		if (bcm_cmd_is_arg(argc, argv, 1, "status")) {
			timer_cmd_status(instance, argc, argv, buf);
		} else if (bcm_cmd_is_arg(argc, argv, 1, "reset")) {
			timer_cmd_reset(instance);
		} else {
			bcm_bprintf(buf, "unknown command\n");
		}
	} else {
		bcm_bprintf(buf, "usage: %s {status|reset}\n", argv[0]);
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
 * Start the underlying hardware or OS timer.
 *
 * @note Assumes caller holds timer module lock, see @ref timers_lock(), or runs in ISR
 *	 context, since either condition disables interrupts.
 *
 * @param timer		Pointer to timer.
 * @return		TRUE on success.
 */
static bool
timer_start_hw(bcm_timer_t *timer)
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
 * Stop a timer.
 *
 * @note Assumes caller holds timer module lock, see @ref timers_lock().
 *
 * @param timer		Pointer to timer.
 * @return		TRUE if the timer callback worklet was not being executed at the
 *			time of the call.
 */
static bool
timer_stop_internal(bcm_timer_t *timer)
{
	ASSERT(timer != NULL);
	ASSERT(timer->destroyed == FALSE);

	if (timer->active == TRUE) {
		timer->periodic = FALSE;
		timer->active   = FALSE;
		tx_timer_deactivate(&timer->handle);

		btrace(timer->instance->osh, BTRACE_EVT_CAT_TIMERS,
			BTRACE_EVT_TYPE_TIMER_STOP, btrace_get_id(timer->fn));
	}
	return worklet_cancel(timer->worklet);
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

		/* Invoke timer callback */
		(timer->fn)(timer);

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

	/* Suppress timer expiry when in panic to avoid scheduling worklets */
	if (in_panic(timer->instance->osh)) {
		return;
	}

	if (timer->destroyed == FALSE && timer->active == TRUE) {
		timer->active = FALSE;

		btrace(timer->instance->osh, BTRACE_EVT_CAT_TIMERS, BTRACE_EVT_TYPE_TIMER_EXPIRE,
			btrace_get_id(timer->fn));

		stats_notify_expire(timer);

		if (timer->periodic) {
			stats_notify_start(timer);
			timer_start_hw(timer);
		}

		/* Schedule worklet for executing the timer callback function */
		(void)worklet_schedule(timer->worklet);
	}
}

/**
 * Get timer state.
 *
 * @note Assumes caller holds timer module lock, see @ref timers_lock().
 *
 * @param timer		Pointer to timer.
 * @return		Timer state, @ref timer_state_t.
 */
static timer_state_t
timer_get_state_internal(bcm_timer_t *timer)
{
	scheduler_lock_state_t saved;
	timer_state_t state = TIMER_STATE_IDLE;

	ASSERT(timer != NULL);

	if (!timer->destroyed) {
		if (timer->active) {
			state |= TIMER_STATE_HW_ACTIVE;
		}

		/* We need to lock the scheduler to ensure an atomic read */
		scheduler_lock_for_worklet(timer->worklet, saved);
		if (worklet_is_pending(timer->worklet)) {
			state |= TIMER_STATE_PENDING;
		}
		if (worklet_is_executing(timer->worklet)) {
			state |= TIMER_STATE_EXECUTING;
		}
		scheduler_unlock_for_worklet(timer->worklet, saved);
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
 *	 alternative time sources used internally by Timer services. You should probably use
 *	 OSL_SYSUPTIME_US to get the current system time.
 *
 * @param source	Time source, @ref time_source_t.
 * @return		Current time in microseconds.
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
 * The @ref TIMER_MODE_HIGH_RES mode flag is ignored as on FD the timer services natively
 * support microsecond timer resolution.
 *
 * A scheduler must have been created for the specified target thread, @ref scheduler_create.
 *
 * @note Backend implementation for @ref timer_create().
 *
 * @param osh		Pointer to OS handle.
 * @param fn		Pointer to target function.
 * @param context	Pointer to target function context.
 * @param priority	Priority of the worklet for invoking the target function.
 * @param mode		Timer mode, @ref timer_mode_t.
 * @param thread	Pointer to target thread, or NULL to specify the current thread.
 * @param id		Pointer to timer id string.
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
	timer_instance_t *instance;
	timers_lock_state_t saved;
	scheduler_lock_state_t scheduler_saved;
	scheduler_t *scheduler;
	worklet_t *worklet;

	ASSERT(timer != NULL);
	ASSERT(timer->instance != NULL);
	ASSERT_NOT_ISR(timer->instance->osh);

	/* coverity[REVERSE_INULL] */
	if (timer != NULL) {
		/* Need to store a copy since we may be freeing the timer storage */
		instance = timer->instance;

		timers_lock(instance, saved);

		if (timer->destroyed == FALSE) {
			timer_stop_internal(timer);
			tx_timer_delete(&timer->handle);

			timer->destroyed = TRUE;

			worklet = timer->worklet;
			scheduler = worklet_get_scheduler(worklet);

			/* We need to lock the scheduler to ensure worklet state check and
			 * worklet management are atomic.
			 */
			scheduler_lock(scheduler, scheduler_saved);
			if (!worklet_is_pending_or_executing(worklet)) {
				/* Timer worklet is not in use, free the timer and worklet now. */
				worklet_destroy_nolock(worklet);
				timer_destroy_internal(timer);
			} else {
				/* Timer worklet is in use. Mark the timer as destroyed and schedule
				 * the worklet to have the target thread do the cleanup of the
				 * timer and worklet.
				 */
				worklet_schedule_nolock(worklet);
			}
			scheduler_unlock(scheduler, scheduler_saved);
		}

		timers_unlock(instance, saved);
	}
}

/**
 * Backend implementation for @ref timer_start() and @ref timer_start_if_inactive().
 *
 * Performs atomic state check and timer configuration under timer instance and scheduler locks.
 *
 * @param timer		Pointer to timer.
 * @param timeout	Timer timeout value in microseconds, can be 0 for non-periodic timers.
 * @param periodic	TRUE to restart the timer after expiration.
 * @param force		TRUE to unconditionally restart an active timer,
 *			FALSE to start only if currently inactive.
 * @return		TRUE if timer was previously inactive, FALSE if already active.
 */
static bool
timer_start_internal(bcm_timer_t *timer, time_us_t timeout, bool periodic, bool force)
{
	timers_lock_state_t saved;
	bool was_active = FALSE;

	ASSERT(timer != NULL);
	ASSERT(timeout > 0 || periodic == FALSE);
	ASSERT(timeout < ((time_us_t)~0) / 2);	/* Required for wrap detection */

	timers_lock(timer->instance, saved);

	ASSERT(timer->destroyed == FALSE);
	if (timer->destroyed == FALSE) {
		was_active = timer_is_active(timer);

		if (force || !was_active) {
			if (was_active) {
				timer_stop_internal(timer);
			}

			timer->timeout  = timeout;
			timer->periodic = periodic;

			stats_notify_start(timer);

			/* Shortcut for 0ms timers */
			if (timeout == 0) {
				/* Schedule worklet for executing timer callback function */
				if (worklet_schedule(timer->worklet) == TRUE) {
					stats_notify_expire(timer);
				}
			} else {
				/* Both single-shot and periodic timers are started as single-shot
				 * so we are able to reprogram the hardware timer on expiration
				 */
				timer_start_hw(timer);
			}
		}
	}

	timers_unlock(timer->instance, saved);

	return !was_active;
}

/**
 * Start a timer.
 *
 * When the specified time interval elapses, a worklet for executing the timer callback function
 * is scheduled. This worklet can experience an additional delay before it is being executed by
 * the scheduler. For periodic timers, the timer is restarted as soon as it elapses, so this
 * additional scheduling delay does not add to the timer interval.
 *
 * If the timer is already active (the hardware timer is active or the callback function worklet
 * is pending), it is stopped and restarted with the new timeout and periodic configuration.
 *
 * @note To start the timer only when it is not already active, use
 *	 @ref timer_start_if_inactive().
 * @note When using timers with 0 millisecond timeouts just for deferring work, consider
 *	 creating and scheduling a dedicated worklet (@ref worklet_create,
 *	 @ref worklet_schedule) instead, as this doesn't incur the overhead of a timer.
 * @note If the timer callback function is executing at the time of the call, it will run to
 *	 completion. The timer callback function and any functions that manipulate the timer
 *	 should be able to handle this situation.
 * @note Maximum timeout value is 0x7ffffffe microseconds or ~35 minutes.
 *
 * @param timer		Pointer to timer.
 * @param timeout	Timer timeout value in microseconds, can be 0 for non-periodic timers.
 * @param periodic	TRUE to restart the timer after expiration.
 * @return		TRUE if timer was previously inactive, FALSE if already active.
 */
bool
timer_start(bcm_timer_t *timer, time_us_t timeout, bool periodic)
{
	return timer_start_internal(timer, timeout, periodic, TRUE);
}

/**
 * Start a timer if it is not currently active.
 *
 * Atomically checks if the timer is inactive (neither the hardware timer is active nor the
 * callback function worklet is pending). If inactive, the timer is armed and started. If already
 * active, this function is a no-op and returns FALSE without altering the running timer or
 * pending callback.
 *
 * When the specified time interval elapses, a worklet for executing the timer callback function
 * is scheduled. This worklet can experience an additional delay before it is being executed by
 * the scheduler. For periodic timers, the timer is restarted as soon as it elapses, so this
 * additional scheduling delay does not add to the timer interval.
 *
 * @note Unlike @ref timer_start(), which unconditionally stops and restarts an active timer,
 *	 this function preserves any running timer and pending callback.
 * @note When using timers with 0 millisecond timeouts just for deferring work, consider
 *	 creating and scheduling a dedicated worklet (@ref worklet_create,
 *	 @ref worklet_schedule) instead, as this doesn't incur the overhead of a timer.
 * @note If the timer callback function is executing at the time of the call, it will run to
 *	 completion. The timer callback function and any functions that manipulate the timer
 *	 should be able to handle this situation.
 * @note Maximum timeout value is 0x7ffffffe microseconds or ~35 minutes.
 *
 * @param timer		Pointer to timer.
 * @param timeout	Timer timeout value in microseconds, can be 0 for non-periodic timers.
 * @param periodic	TRUE to restart the timer after expiration.
 * @return		TRUE if timer was inactive and successfully started,
 *			FALSE if already active.
 */
bool
timer_start_if_inactive(bcm_timer_t *timer, time_us_t timeout, bool periodic)
{
	return timer_start_internal(timer, timeout, periodic, FALSE);
}

/**
 * Start a timer with a timeout value in milliseconds.
 *
 * Converts the timeout in milliseconds to microseconds and starts the timer.
 *
 * @note To start the timer only when it is not already active, use
 *	 @ref timer_start_ms_if_inactive().
 * @note See @ref timer_start() for complete lifecycle and scheduling details.
 * @note Maximum timeout value is 2147483 milliseconds (~35 minutes) due to microsecond
 *	 conversion.
 *
 * @param timer		Pointer to timer.
 * @param timeout	Timer timeout value in milliseconds, can be 0 for non-periodic timers.
 * @param periodic	TRUE to restart the timer after expiration.
 * @return		TRUE if timer was previously inactive, FALSE if already active.
 */
bool
timer_start_ms(bcm_timer_t *timer, time_ms_t timeout, bool periodic)
{
	ASSERT(timeout <= ((time_ms_t)~0) / 1000);	/* Wrap detection */
	return timer_start(timer, timeout * 1000, periodic);
}

/**
 * Start a timer if inactive, with a timeout value in milliseconds.
 *
 * Atomically checks if the timer is inactive (neither the hardware timer is active nor the
 * callback function worklet is pending). If inactive, converts the timeout in milliseconds to
 * microseconds and starts the timer. If already active, this function is a no-op and returns
 * FALSE without altering the running timer or pending callback.
 *
 * @note Unlike @ref timer_start_ms(), which unconditionally stops and restarts an active timer,
 *	 this function preserves any running timer and pending callback.
 * @note See @ref timer_start_if_inactive() for complete lifecycle and scheduling details.
 * @note Maximum timeout value is 2147483 milliseconds (~35 minutes) due to microsecond
 *	 conversion.
 *
 * @param timer		Pointer to timer.
 * @param timeout	Timer timeout value in milliseconds, can be 0 for non-periodic timers.
 * @param periodic	TRUE to restart the timer after expiration.
 * @return		TRUE if timer was inactive and successfully started,
 *			FALSE if already active.
 */
bool
timer_start_ms_if_inactive(bcm_timer_t *timer, time_ms_t timeout, bool periodic)
{
	ASSERT(timeout <= ((time_ms_t)~0) / 1000);	/* Wrap detection */
	return timer_start_if_inactive(timer, timeout * 1000, periodic);
}

/**
 * Stop a timer.
 *
 * @note If the timer callback function is executing at the time of the call, it will run to
 *	 completion. The timer callback function and any functions that manipulate the timer
 *	 should be able to handle this situation.
 * @note In internal debug builds, an assertion enforces that timer is non-NULL. In release
 *	 builds, a NULL timer is handled gracefully as a safe no-op for defense-in-depth.
 *
 * @param timer		Pointer to timer.
 * @return		TRUE if the timer callback worklet was not being executed at the
 *			time of the call.
 */
bool
timer_stop(bcm_timer_t *timer)
{
	timer_instance_t *instance;
	timers_lock_state_t saved;
	bool cancelled = TRUE;

	ASSERT(timer != NULL);

	/* coverity[REVERSE_INULL] */
	if (timer != NULL) {
		ASSERT(timer->destroyed == FALSE);

		instance = timer->instance;

		timers_lock(instance, saved);

		if (timer->destroyed == FALSE) {
			cancelled = timer_stop_internal(timer);
		}

		timers_unlock(instance, saved);
	}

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
 * Check if timer is active.
 *
 * Returns TRUE if the timer is active, meaning either the hardware or OS timer is active
 * or the callback function worklet is pending (scheduled for execution).
 *
 * @note Performs an unlocked snapshot read of timer active state and pending worklet state.
 *	 The return value is a point-in-time snapshot and subject to concurrency races if the
 *	 timer expires or is manipulated asynchronously from an ISR or another thread.
 * @note To start a timer only when inactive without race conditions, use
 *	 @ref timer_start_if_inactive() or @ref timer_start_ms_if_inactive().
 * @note Tracking timer state in external boolean flags (e.g. timer_active, timer_on) within client
 *	 structures creates state drift and synchronization hazards.
 * @note Polling whether a timer has expired can be replaced with timestamp deltas
 *	 (e.g. @ref OSL_SYSUPTIME()) to minimize overhead.
 *
 * @param timer		Pointer to timer.
 * @return		TRUE if active (hardware timer active or callback worklet pending),
 *			FALSE if inactive.
 */
bool
timer_is_active(bcm_timer_t *timer)
{
	ASSERT(timer != NULL);
	return timer->active || worklet_is_pending(timer->worklet);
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
	ASSERT(timer != NULL);
	return worklet_get_stats(timer->worklet);
}

/**
 * Get timer state.
 *
 * @note The returned state is a momentary snapshot captured under the timer module lock. State
 *	 may transition asynchronously after this function returns.
 * @note Querying timer state to conditionally alter timer execution without holding the lock is
 *	 subject to race conditions. For atomic check-and-act sequences, acquire the timer module
 *	 lock (see @ref timers_lock()).
 *
 * @param timer		Pointer to timer.
 * @return		Timer state, @ref timer_state_t.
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
