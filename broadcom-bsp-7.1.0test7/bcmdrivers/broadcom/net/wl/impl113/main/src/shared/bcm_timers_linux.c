/** \file bcm_timers_linux.c
 *
 * Linux timer services.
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
 * $Id: bcm_timers_linux.c 879385 2026-09-22 07:47:18Z $
 */

#include <bcm_globals.h>
#include <bcm_context.h>
#include <bcm_btrace.h>
#include <bcm_timers.h>
#include <bcm_intstats_priv.h>
#include <bcm_cmd.h>

#if defined(DONGLEBUILD)
#error "Timer services only supported on Linux"
#endif /* DONGLEBUILD */

// #region Private definitions

#if defined(BCMSLTGT)
extern uint htclkratio;				/* Time scaling factor for slow targets */
#endif /* BCMSLTGT */

/* Timer services context */
struct timer_instance
{
	osl_t			*osh;
	spinlock_t		lock;		/* Timer module locking */
	bcm_timer_t		*timers;	/* All timers */

	/* High resolution timers */
	struct {
		bcm_timer_t		*scheduled_list;	/* Scheduled timers list */
		set_timeout_fn_t	set_timeout_fn;		/* Timer programming callback fn */
		void			*context;		/* Callback context */
	} hrt;
};

/* Timer context */
struct timer
{
	timer_instance_t	*instance;	/* Backreference to timer services context */
	timer_fn_t		fn;		/* Callback function */
	void			*context;	/* Callback function context */
	time_us_t		timeout;	/* Timeout value or interval */
	timer_mode_t		mode;		/* Mode flags */
	bool			active;		/* Timer is running */
	bool			destroyed;	/* Timer is destroyed */
	bool			periodic;	/* Reschedule on timeout */
	worklet_t		*worklet;	/* Callback function worklet */
	bcm_timer_t		*next_all;	/* All timers list */

	union {
		/* Default resolution timers */
		struct {
			struct timer_list	handle;		/* OS timer */
		} drt;

		/* High resolution timers */
		struct {
			time_us_t	expires;		/* Expiration time */
			bcm_timer_t	*next_scheduled;	/* Scheduled timers list */
		} hrt;
	};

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

static bool timer_has_mode(bcm_timer_t *timer, uint32 mode);
static void timer_callback_internal(bcm_timer_t *timer);
static timer_state_t timer_get_state_internal(bcm_timer_t *timer);

/* Locking */
typedef unsigned long				timers_lock_state_t;
#define timers_lock(instance, state)		spin_lock_irqsave(&(instance)->lock, (state))
#define timers_unlock(instance, state)		spin_unlock_irqrestore(&(instance)->lock, (state))

// #endregion

// #region Command handlers

#if defined(BCM_TIMERS_CMDS)

/**
 * Reset timer statistics.
 *
 * @param instance	Pointer to timer module instance.
 */
static void
timer_cmd_reset(timer_instance_t *instance)
{
#if defined(BCM_TIMERS_STATS)
	bcm_timer_t *timer = instance->timers;

	while (timer != NULL) {
		bzero(&timer->s, sizeof(timer->s));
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
timer_matches_filter(bcm_timer_t *timer, const char *id)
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
timer_cmd_status(timer_instance_t *instance, uint argc, char **argv, struct bcmstrbuf *buf)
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

	bcm_bprintf(buf, "drt time: %10u (resolution %ums)\n",
		(time_us_t)timer_module_get_time(TIME_SOURCE_DRT), 1000/HZ);
	bcm_bprintf(buf, "hrt time: %10u\n",
		(time_us_t)timer_module_get_time(TIME_SOURCE_HRT));
#if defined(BCMSLTGT)
	bcm_bprintf(buf, "scaling : %u\n", htclkratio);
#endif /* BCMSLTGT */
	bcm_bprintf(buf, "\n");

	if (page == 1) {
		/* Page 1: Show basic info and counters */
		bcm_bprintf(buf, "%5s %10s %3s %4s %10s %10s %18s %s\n",
			"STATE", "TIMEOUT", "PER", "MODE", "START_CNT", "INVOKE_CNT",
			"WORKLET", "TARGET");
	} else if (page == 2) {
		/* Page 2: Show timing info */
		bcm_bprintf(buf, "%10s %10s %10s %10s %10s %10s %18s %s\n",
			"XDELAY_MIN", "XDELAY_AVG", "XDELAY_MAX",
			"SDELAY_MIN", "SDELAY_AVG", "SDELAY_MAX",
			"WORKLET", "TARGET");
	}

	while (timer != NULL) {
#if defined(BCM_TIMERS_STATS)
		start_count = timer->s.start_count;
#endif /* BCM_TIMERS_STATS */
		if ((dump_all || start_count) &&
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
 *	unless 'all' option is specified.
 *	- Option 'reset' will reset statistics.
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
timer_cmd(void *context, uint argc, char **argv, struct bcmstrbuf *buf)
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
 * Check timer mode flags.
 *
 * @param timer		Pointer to timer.
 * @param mode		Mode flags to test, @ref timer_mode_t.
 * @return		TRUE if flags set.
 */
static bool
timer_has_mode(bcm_timer_t *timer, uint32 mode)
{
	return !(timer->mode ^ mode);
}

/**
 * Get the current default resolution time.
 *
 * @return		Current time in jiffies.
 */
static unsigned long
drt_get_time(void)
{
	return jiffies;
}

/**
 * Start a default resolution timer.
 *
 * @note Assumes caller holds timers lock, see @ref timers_lock().
 *
 * @param timer		Pointer to timer.
 */
static void
drt_timer_start(bcm_timer_t *timer)
{
	time_ms_t timeout_ms;

	/* Round up to next millisecond */
	timeout_ms = (timer->timeout + 999) / 1000;

	/* In converting ms to HZ, round up. Example: with HZ=250 and thus a 4 ms jiffy/tick,
	 * round a 3 ms request to 1 jiffy, i.e. 4 ms. In addition because the timer tick might
	 * occur imminently, you must add an extra jiffy/tick to guarantee the 3 ms request.
	 */
	timer->drt.handle.expires = drt_get_time() + 1 + ((timeout_ms * HZ) + 999) / 1000;
	add_timer(&timer->drt.handle);
}

/**
 * Stop a default resolution timer (asynchronous).
 *
 * @note Assumes caller holds timers lock, see @ref timers_lock().
 *
 * @param timer		Pointer to timer.
 */
static void
drt_timer_stop(bcm_timer_t *timer)
{
	BCM_TIMER_DELETE(&timer->drt.handle);
}

/**
 * Stop a default resolution timer (synchronous).
 *
 * @note Must be called without holding timers lock, see @ref timers_lock(), to avoid deadlock.
 *
 * @param timer		Pointer to timer.
 */
static void
drt_timer_stop_sync(bcm_timer_t *timer)
{
	BCM_TIMER_DELETE_SYNC(&timer->drt.handle);
}

/**
 * Get the current high resolution time.
 *
 * @return		Current time in microseconds.
 */
static time64_us_t
hrt_get_time(void)
{
	/* Ideally the HRT timebase should be phase and frequency aligned with the hardware
	 * timer used for generating the hardware timer interrupt (@ref hrt_set_timeout). The
	 * previous HRT timer implementation used MAC TSF for this purpose, but this approach
	 * has a few drawbacks:
	 *
	 * - TSF is not a monotonically increasing timebase as it can be adjusted externally.
	 * - Accessing the MAC TSF register requires chip access and thus increases PCIe bus
	 *   overhead.
	 *
	 * So, we use a host-side timebase that can be accessed quickly, and accept that
	 * differences in phase and frequency will introduce a small error in timer expiration
	 * time.
	 */

	return (time64_us_t)OSL_SYSUPTIME_US();
}

/**
 * Set the timeout of the high resolution hardware timer.
 *
 * @note Assumes caller holds timers lock, see @ref timers_lock().
 *
 * @param instance	Pointer to timer module instance.
 * @param timeout	Timeout value in microseconds, or 0 to disable timer.
 */
static void
hrt_set_timeout(timer_instance_t *instance, time_us_t timeout)
{
	ASSERT(instance != NULL);
	ASSERT(instance->hrt.set_timeout_fn != NULL);

	btrace(instance->osh, BTRACE_EVT_CAT_TIMERS_EXT, BTRACE_EVT_TYPE_TIMER_HRT_SET, timeout);

	(*instance->hrt.set_timeout_fn)(instance->hrt.context, timeout);
}

/**
 * Set the timeout of the high resolution hardware timer to the expiration time of the
 * specified timer.
 *
 * @note Assumes caller holds timers lock, see @ref timers_lock().
 *
 * @param instance	Pointer to timer module instance.
 * @param timer		Pointer to timer, or NULL to disable hardware timer.
 */
static void
hrt_reprogram_for_timer(timer_instance_t *instance, bcm_timer_t *timer)
{
	int32 delta;

	if (timer != NULL) {
		delta = (int32)(timer->hrt.expires - (time_us_t)hrt_get_time());

		/* If the timer expiration time is in the past, program hardware timer
		 * to expire immediately.
		 */
		hrt_set_timeout(instance, MAX(delta, 1));
	} else {
		/* Disable hardware timer */
		hrt_set_timeout(instance, 0);
	}
}

/**
 * Start a high resolution timer.
 *
 * @note Assumes caller holds timers lock, see @ref timers_lock().
 *
 * @param timer		Pointer to timer.
 * @param reschedule	TRUE if restarting a periodic timer.
 */
static void
hrt_timer_start(bcm_timer_t *timer, bool reschedule)
{
	timer_instance_t *instance;
	bcm_timer_t *insert_after = NULL, *cur;
	time_us_t now;

	instance = timer->instance;
	cur = instance->hrt.scheduled_list;

	/* Calculate absolute expiration time */
	now = reschedule ? timer->hrt.expires : (time_us_t)hrt_get_time();
	timer->hrt.expires = now + timer->timeout;

	/* Search for the insertion point in the scheduled list */
	while (cur != NULL && (int32)(timer->hrt.expires - cur->hrt.expires) >= 0) {
		ASSERT(cur != timer);	/* Timer was already in the list */
		insert_after = cur;
		cur = cur->hrt.next_scheduled;
	}

	if (insert_after != NULL) {
		/* Insert at insertion point */
		timer->hrt.next_scheduled = insert_after->hrt.next_scheduled;
		insert_after->hrt.next_scheduled = timer;
	} else {
		/* Insert at list head */
		timer->hrt.next_scheduled = instance->hrt.scheduled_list;
		instance->hrt.scheduled_list = timer;

		/* The reschedule flag is set if this is a periodic timer that is being
		 * restarted. In this case we are currently in the process of running all
		 * expired timers (@ref hrt_run_expired) and as an optimization will hold
		 * off on reprogramming the hardware timer until that task has completed.
		 */
		if (reschedule == FALSE) {
			hrt_set_timeout(instance, MAX(timer->timeout, 1));
		}
	}
}

/**
 * Stop a high resolution timer.
 *
 * @note Assumes caller holds timers lock, see @ref timers_lock().
 *
 * @param timer		Pointer to timer.
 */
static void
hrt_timer_stop(bcm_timer_t *timer)
{
	timer_instance_t *instance;
	bcm_timer_t *previous = NULL, *cur;

	instance = timer->instance;
	cur = instance->hrt.scheduled_list;

	/* Search for the removal point in the scheduled list */
	while (cur != NULL && cur != timer) {
		previous = cur;
		cur = cur->hrt.next_scheduled;
	}

	ASSERT(cur == timer);	/* Timer was not in the list */

	if (previous != NULL) {
		/* Remove at removal point */
		previous->hrt.next_scheduled = timer->hrt.next_scheduled;
		timer->hrt.next_scheduled = NULL;
	} else {
		/* Remove at list head */
		instance->hrt.scheduled_list = timer->hrt.next_scheduled;
		timer->hrt.next_scheduled = NULL;

		hrt_reprogram_for_timer(instance, instance->hrt.scheduled_list);
	}
}

/**
 * Process all expired high resolution timers.
 *
 * @note Assumes caller holds timers lock, see @ref timers_lock().
 *
 * @param instance	Pointer to timer module instance.
 */
static void
hrt_run_expired(timer_instance_t *instance)
{
	bcm_timer_t *timer;
	time_us_t now;
	int32 delta = 0;
	uint expired UNUSED_VAR = 0;

	btrace(instance->osh, BTRACE_EVT_CAT_TIMERS_EXT, BTRACE_EVT_TYPE_TIMER_HRT_START);

	now = (time_us_t)hrt_get_time();

	timer = instance->hrt.scheduled_list;
	while (timer != NULL) {
		delta = (int32)(timer->hrt.expires - now);
		if (delta > 0) {
			break;
		}

		btrace(instance->osh, BTRACE_EVT_CAT_TIMERS_EXT, BTRACE_EVT_TYPE_TIMER_HRT_EXPIRED,
			btrace_get_id(timer->fn), -delta);

		instance->hrt.scheduled_list = timer->hrt.next_scheduled;
		timer->hrt.next_scheduled = NULL;

		timer_callback_internal(timer);
		timer = instance->hrt.scheduled_list;

		++expired;
	}

	btrace(instance->osh, BTRACE_EVT_CAT_TIMERS_EXT, BTRACE_EVT_TYPE_TIMER_HRT_END,
		expired, delta);

	hrt_reprogram_for_timer(instance, instance->hrt.scheduled_list);
}

/**
 * ISR for processing MAC GPTimer timeout interrupts (MAC.MI_TO).
 *
 * TODO: directly register this interrupt handler instead of explicitly calling from MAC worklet.
 *
 * @param osh		Pointer to OS handle.
 */
void
timer_module_hrt_timeout_isr(osl_t *osh)
{
	timer_instance_t *instance = timer_get_inst(osh);
	timers_lock_state_t saved;

	timers_lock(instance, saved);

	hrt_run_expired(instance);

	timers_unlock(instance, saved);
}

/**
 * Set the timeout of the high resolution hardware timer to the expiration time of the
 * first expiring timer.
 *
 * @param osh		Pointer to OS handle.
 */
void
timer_module_hrt_restart(osl_t *osh)
{
	timer_instance_t *instance = timer_get_inst(osh);
	timers_lock_state_t saved;

	timers_lock(instance, saved);

	hrt_reprogram_for_timer(instance, instance->hrt.scheduled_list);

	timers_unlock(instance, saved);
}

/**
 * Add a timer to the global timers list.
 *
 * @param timer		Pointer to timer.
 */
static void
timer_register(bcm_timer_t *timer)
{
	timers_lock_state_t saved;

	ASSERT(timer != NULL);
	ASSERT(timer->instance != NULL);
	ASSERT(timer->next_all == NULL);

	timers_lock(timer->instance, saved);

	timer->next_all =  timer->instance->timers;
	timer->instance->timers = timer;

	timers_unlock(timer->instance, saved);
}

/**
 * Remove a timer from the global timers list.
 *
 * @note Assumes caller holds timers lock, see @ref timers_lock().
 *
 * @param timer		Pointer to timer.
 */
static void
timer_unregister(bcm_timer_t *timer)
{
	bcm_timer_t *it;

	ASSERT(timer != NULL);
	ASSERT(timer->instance != NULL);

	if (timer->instance->timers == timer) {
		timer->instance->timers = timer->next_all;
	} else {
		for (it = timer->instance->timers; it != NULL; it = it->next_all) {
			if (it->next_all == timer) {
				it->next_all = timer->next_all;
				break;
			}
		}
	}
	timer->next_all = NULL;
}

/**
 * Delete the specified timer.
 *
 * @note Assumes caller holds timers lock, see @ref timers_lock().
 *
 * @param timer		Pointer to timer.
 */
static void
timer_destroy_internal(bcm_timer_t *timer)
{
	ASSERT(timer != NULL);
	ASSERT(timer->instance != NULL);

	timer_unregister(timer);

	MFREE(timer->instance->osh, timer, sizeof(bcm_timer_t));
}

/**
 * Start the underlying hardware or OS timer.
 *
 * @note Assumes caller holds timer module lock, see @ref timers_lock().
 *
 * @param timer		Pointer to timer.
 * @param reschedule	TRUE if restarting a periodic timer.
 * @return		TRUE on success.
 */
static bool
timer_start_hw(bcm_timer_t *timer, bool reschedule)
{
	ASSERT(timer != NULL);
	ASSERT(timer->timeout != 0);
	ASSERT(timer->active == FALSE);
	ASSERT(timer->destroyed == FALSE);

	timer->active = TRUE;

	if (timer_has_mode(timer, TIMER_MODE_HIGH_RES)) {
		hrt_timer_start(timer, reschedule);
	} else {
		drt_timer_start(timer);
	}

	btrace(timer->instance->osh, BTRACE_EVT_CAT_TIMERS, BTRACE_EVT_TYPE_TIMER_START,
		btrace_get_id(timer->fn), timer->timeout);

	return TRUE;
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

		if (timer_has_mode(timer, TIMER_MODE_HIGH_RES)) {
			hrt_timer_stop(timer);
		} else {
			drt_timer_stop(timer);
		}

		btrace(timer->instance->osh, BTRACE_EVT_CAT_TIMERS, BTRACE_EVT_TYPE_TIMER_STOP,
			btrace_get_id(timer->fn));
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
	timer_instance_t *instance;
	timers_lock_state_t saved;

	ASSERT(timer != NULL);
	ASSERT(timer->fn != NULL);
	ASSERT(timer->instance != NULL);

	instance = timer->instance;

	timers_lock(instance, saved);

	if (timer->destroyed == FALSE) {
		btrace(instance->osh, BTRACE_EVT_CAT_TIMERS, BTRACE_EVT_TYPE_TIMER_CB_START,
			btrace_get_id(timer->fn), btrace_get_id(timer));

		stats_notify_invoke(timer);

		timers_unlock(instance, saved);

		/* Invoke timer callback */
		timer->fn(timer);

		timers_lock(instance, saved);

		btrace(instance->osh, BTRACE_EVT_CAT_TIMERS, BTRACE_EVT_TYPE_TIMER_CB_END,
			btrace_get_id(timer->fn));
	}

	if (timer->destroyed == TRUE) {
		/* Timer worklet is not in use, free the timer and worklet now. */
		worklet_destroy(timer->worklet);
		timer_destroy_internal(timer);
	}

	timers_unlock(instance, saved);

	/* Don't reschedule worklet */
	return FALSE;
}

/**
 * Linux timer callback function.
 *
 * @note Assumes caller holds timers lock, see @ref timers_lock().
 *
 * @param timer		Pointer to timer.
 */
static void
timer_callback_internal(bcm_timer_t *timer)
{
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
			timer_start_hw(timer, TRUE);
		}

		/* Schedule worklet for executing the timer callback function */
		(void)worklet_schedule(timer->worklet);
	}
}

/**
 * Linux timer callback function.
 *
 * @param data		Timer address, cast from ulong (kernels older than 4.15).
 * @param t		Pointer to expired kernel timer (kernels 4.15 and newer).
 */

#if LINUX_VERSION_CODE < KERNEL_VERSION(4, 15, 0)
static void
timer_callback(ulong data)
{
	bcm_timer_t *timer = (bcm_timer_t*)data;
#elif (LINUX_VERSION_CODE >= KERNEL_VERSION(6, 16, 0))
static void
timer_callback(struct timer_list *t)
{
	bcm_timer_t *timer = timer_container_of(timer, t, drt.handle);
#else
static void
timer_callback(struct timer_list *t)
{
	bcm_timer_t *timer = from_timer(timer, t, drt.handle);
#endif /* KERNEL_VERSION < 4.15 */
	timers_lock_state_t saved;

	ASSERT(timer != NULL);
	ASSERT(timer->instance != NULL);
	ASSERT(timer_has_mode(timer, TIMER_MODE_NONE));

	timers_lock(timer->instance, saved);

	timer_callback_internal(timer);

	timers_unlock(timer->instance, saved);
}

/**
 * Get timer state without acquiring timer module lock.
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
timer_module_init(osl_t *osh)
{
	timer_instance_t *instance;

	ASSERT(timer_get_inst(osh) == NULL);	/* Only one instance allowed */

	instance = (timer_instance_t*)MALLOCZ(osh, sizeof(timer_instance_t));
	if (instance != NULL) {
		instance->osh = osh;
		spin_lock_init(&instance->lock);

		/* Store handle in per-driver storage */
		globals(osh)->timer_instance = instance;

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
timer_module_deinit(osl_t *osh)
{
	timer_instance_t *instance;
	bcm_timer_t *timer;
	timers_lock_state_t saved;

	instance = timer_get_inst(osh);
	if (instance != NULL) {

		/* Stop all OS timers atomically while holding lock. This prevents timer
		 * callbacks from rescheduling and ensures the timer list is stable.
		 */
		timers_lock(instance, saved);

		timer = instance->timers;
		while (timer != NULL) {
			timer->active = FALSE;

			/* Explicitly stop default resolution timers */
			if (!timer_has_mode(timer, TIMER_MODE_HIGH_RES)) {
				/* Async delete (safe with lock held) */
				drt_timer_stop(timer);
			}
			timer = timer->next_all;
		}

		/* Clear instance handle in per-driver storage to prevent new timers from
		 * being created during cleanup.
		 */
		globals(osh)->timer_instance = NULL;

		timers_unlock(instance, saved);

		/* Synchronize with callbacks and free all timers. Since the lock is
		 * released we can wait for any in-flight timer callbacks to complete without
		 * deadlock. Timer callbacks won't reschedule timers because active == FALSE.
		 */
		while (instance->timers != NULL) {
			timer = instance->timers;
			instance->timers = timer->next_all;

			/* Explicitly stop default resolution timers */
			if (!timer_has_mode(timer, TIMER_MODE_HIGH_RES)) {
				/* Sync delete (no lock) */
				drt_timer_stop_sync(timer);
			}
			timer_destroy_internal(timer);
		}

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
	switch (source) {
		case TIME_SOURCE_SYS:	return OSL_SYSUPTIME_US();
		case TIME_SOURCE_DRT:	return ((time64_us_t)drt_get_time()) * HZ;
		case TIME_SOURCE_HRT:	return hrt_get_time();
		default:		ASSERT(0); return 0;
	}
}

/**
 * Configure the callback function for setting the timeout of the high resolution hardware
 * timer.
 *
 * @param osh		Pointer to OS handle.
 * @param set_timeout	Pointer to target function for setting timeout.
 * @param context	Pointer to target function context.
 */
void
timer_module_set_hrt_callback(osl_t *osh, set_timeout_fn_t set_timeout, void *context)
{
	timer_instance_t *instance = timer_get_inst(osh);

	ASSERT(instance != NULL);
	instance->hrt.set_timeout_fn = set_timeout;
	instance->hrt.context	     = context;
}

/**
 * Create a timer.
 *
 * The @ref TIMER_MODE_HIGH_RES mode flag indicates that a high resolution timer (HRT) is
 * requested. If support for HRT is not available or enabled, a default resolution timer (DRT)
 * is created instead.
 *
 * - HRTs provide better accuracy and microsecond timer resolution at the cost of additional
 *   PCIe bus overhead.
 * - DRTs are more lightweight but only support a timer resolution in the 1ms-100ms range
 *   depending on OS configuration and hardware support.
 *
 * @note Backend implementation for @ref timer_create().
 *
 * @param osh		Pointer to OS handle.
 * @param fn		Pointer to target function.
 * @param context	Pointer to target function context.
 * @param priority	Priority of the worklet for invoking the target function (unused).
 * @param mode		Timer mode, @ref timer_mode_t.
 * @param thread	Pointer to target thread (unused).
 * @param id		Pointer to timer id string.
 * @return		Pointer to timer, or NULL on error.
 */
bcm_timer_t*
timer_create_internal(osl_t *osh, timer_fn_t fn, void *context, priority_t priority,
	timer_mode_t mode, osl_ext_task_t *thread, const char *id)
{
	bcm_timer_t *timer;

	ASSERT(osh != NULL);
	ASSERT(fn != NULL);

	timer = (bcm_timer_t*)MALLOCZ(osh, sizeof(bcm_timer_t));
	if (timer != NULL) {
		timer->instance	= timer_get_inst(osh);
		timer->fn	= fn;
		timer->context	= context;
		timer->mode	= mode;

		ASSERT(timer->instance);

		/* Create a worklet for handling the timer callback */
		timer->worklet = worklet_create_internal(handle_worklet_for_timer, (void*)timer,
			priority, SCHEDULER_DEFAULT_TIMER_QUOTA,
			scheduler_get_inst(osh, NULL), id);
		if (timer->worklet != NULL) {
#if defined(BCM_INTSTATS)
			/* Update worklet stats identifiers */
			intstats_t *stats = worklet_get_stats(timer->worklet);
			if (stats != NULL) {
				stats->target = fn;
				stats->type   = OBJ_TYPE_TMR_FN;
			}
#endif /* BCM_INTSTATS */

			if (timer_has_mode(timer, TIMER_MODE_NONE)) {
				/* Create underlying OS timer */
#if LINUX_VERSION_CODE < KERNEL_VERSION(4, 15, 0)
				init_timer(&timer->drt.handle);
				timer->drt.handle.data     = (ulong)timer;
				timer->drt.handle.function = timer_callback;
#else
				timer_setup(&timer->drt.handle, timer_callback, 0);
#endif /* KERNEL_VERSION < 4.15 */
			};

			timer_register(timer);
			return timer;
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

	/* coverity[REVERSE_INULL] */
	if (timer != NULL) {
		/* Need to store a copy since we may be freeing the timer storage */
		instance = timer->instance;

		timers_lock(instance, saved);

		if (timer->destroyed == FALSE) {
			timer_stop_internal(timer);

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

#if defined(BCMSLTGT)
			/* Extend timers for Veloce / QT testing */
			timeout *= MAX(htclkratio, 1);
			timeout  = MIN(timeout, ((time_us_t)~0) / 2);
#endif /* BCMSLTGT */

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
				timer_start_hw(timer, FALSE);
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
