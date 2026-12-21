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
 * $Id: bcm_timers_linux.c 862996 2025-10-24 11:07:05Z $
 */

#include <bcm_globals.h>
#include <bcm_context.h>
#include <bcm_btrace.h>
#include <bcm_timers.h>
#include <bcm_intstats_priv.h>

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
		time_us_t	schedule_time;	/* Callback funciton scheduling timestamp */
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
timer_cmd_status(timer_instance_t *instance, uint argc, char **argv, struct bcmstrbuf *buf)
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

	bcm_bprintf(buf, "drt time: %10u (resolution %ums)\n",
		(time_us_t)timer_module_get_time(TIME_SOURCE_DRT), 1000/HZ);
	bcm_bprintf(buf, "hrt time: %10u\n",
		(time_us_t)timer_module_get_time(TIME_SOURCE_HRT));
#if defined(BCMSLTGT)
	bcm_bprintf(buf, "scaling : %u\n", htclkratio);
#endif /* BCMSLTGT */
	bcm_bprintf(buf, "\n");

	bcm_bprintf(buf, "%5s %10s %3s %4s %10s %10s %10s %10s %10s %10s %10s %10s %18s %s\n",
		"STATE", "TIMEOUT", "PER", "MODE", "START_CNT", "INVOKE_CNT",
		"XDELAY_MIN", "XDELAY_AVG", "XDELAY_MAX", "SDELAY_MIN", "SDELAY_AVG", "SDELAY_MAX",
		"WORKLET", "TARGET");

	while (timer != NULL) {
#if defined(BCM_TIMERS_STATS)
		start_count = timer->s.start_count;
#endif /* BCM_TIMERS_STATS */
		if (dump_all || start_count) {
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
test_timer_hrt_cb(bcm_timer_t *timer)
{
	printf("%s sys_time:%u hrt_time:%u\n", timer_get_id(timer),
		(time_us_t)timer_module_get_time(TIME_SOURCE_SYS),
		(time_us_t)timer_module_get_time(TIME_SOURCE_HRT));
}

static void
test_timer_drt_cb(bcm_timer_t *timer)
{
	printf("%s sys_time:%u drt_time:%u\n", timer_get_id(timer),
		(time_us_t)timer_module_get_time(TIME_SOURCE_SYS),
		(time_us_t)timer_module_get_time(TIME_SOURCE_DRT));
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
timer_cmd(void *context, uint argc, char **argv, struct bcmstrbuf *buf)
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
		} else if (!strcmp(argv[1], "test_hrt")) {
			bcm_timer_t *test;
			timers_unlock(instance, saved);
			test = timer_create_ex(instance->osh, test_timer_hrt_cb, NULL,
				TIMER_PRIORITY_DEFAULT, TIMER_MODE_HIGH_RES, NULL);
			timer_start(test, 1000000, TRUE);
			return BCME_OK;
		} else if (!strcmp(argv[1], "test_drt")) {
			bcm_timer_t *test;
			timers_unlock(instance, saved);
			test = timer_create_ex(instance->osh, test_timer_drt_cb, NULL,
				TIMER_PRIORITY_DEFAULT, TIMER_MODE_NONE, NULL);
			timer_start(test, 1000000, TRUE);
			return BCME_OK;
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
 * Check timer mode flags.
 *
 * @param timer		Pointer to timer.
 * @param mode		Mode flags to test, @see timer_mode_t.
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
 * @note Assumes non-interruptible context.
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
 * @note Assumes non-interruptible context.
 *
 * @param timer		Pointer to timer.
 */

static void
drt_timer_stop(bcm_timer_t *timer)
{
	OSL_TIMER_DELETE(&timer->drt.handle);
}

/**
 * Stop a default resolution timer (synchronous).
 *
 * @note Must be called WITHOUT holding timers_lock to avoid deadlock.
 *
 * @param timer		Pointer to timer.
 */

static void
drt_timer_stop_sync(bcm_timer_t *timer)
{
	OSL_TIMER_DELETE_SYNC(&timer->drt.handle);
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
	 * timer used for generating the hardware timer interrupt (@see hrt_set_timeout). The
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
 * @note Assumes non-interruptible context.
 *
 * @param instance	Timer module instance.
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
 * @note Assumes non-interruptible context.
 *
 * @param instance	Timer module instance.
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
 * @note Assumes non-interruptible context.
 *
 * @param timer		Pointer to timer.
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
		 * expired timers (@see hrt_run_expired) and as an optimization will hold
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
 * @note Assumes non-interruptible context.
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
 * @note Assumes non-interruptible context.
 *
 * @param instance	Timer module instance.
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
 * @note Assumes non-interruptible context.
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
 * @note Assumes non-interruptible context.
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
 * Start the specified timer.
 *
 * @note Assumes non-interruptible context.
 *
 * @param timer		Pointer to timer.
 */

static bool
timer_start_internal(bcm_timer_t *timer, bool reschedule)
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
 * @note Assumes non-interruptible context.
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
 * @note Assumes non-interruptible context.
 *
 * @param arg		Pointer to timer.
 */

static void
timer_callback_internal(bcm_timer_t *timer)
{
	if (timer->destroyed == FALSE && timer->active == TRUE) {
		timer->active = FALSE;

		btrace(timer->instance->osh, BTRACE_EVT_CAT_TIMERS, BTRACE_EVT_TYPE_TIMER_EXPIRE,
			btrace_get_id(timer->fn));

		stats_notify_expire(timer);

		if (timer->periodic) {
			stats_notify_start(timer);
			timer_start_internal(timer, TRUE);
		}

		/* Schedule worklet for executing the timer callback function */
		(void)worklet_schedule(timer->worklet);
	}
}

/**
 * Linux timer callback function.
 *
 * @param arg		Pointer to timer.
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
 *       alternative time sources used internally by Timer services. You should probably use
 *       OSL_SYSUPTIME_US to get the current system time.
 *
 * @param source	Time source, @see time_source_t.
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
 * The @see TIMER_MODE_HIGH_RES mode flag indicates that a high resolution timer (HRT) is
 * requested. If support for HRT is not available or enabled, a default resolution timer (DRT)
 * is created instead.
 *
 * - HRTs provide better accuracy and microsecond timer resolution at the cost of additional
 *   PCIe bus overhead.
 * - DRTs are more lightweight but only support a timer resolution in the 1ms-100ms range
 *   depending on OS configuration and hardware support.
 *
 * @param osh		Pointer to OS handle.
 * @param fn		Pointer to target function.
 * @param context	Pointer to target function context.
 * @param priority	Priority of the worklet for invoking the target function (unused).
 * @param mode		Timer mode, @see timer_mode_t.
 * @param thread	Pointer to target thread (unused).
 * @param id		Timer id.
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
 * @note For short-lived timers, consider reusing the timer instead.
 *
 * @param timer		Pointer to timer.
 */

void
timer_destroy(bcm_timer_t *timer)
{
	timer_instance_t *instance;
	timers_lock_state_t saved;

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

		timers_unlock(instance, saved);
	}
}

/**
 * Start a timer.
 *
 * @note When using timers with 0 millisecond timeouts just for deferring work, consider
 *	 creating and scheduling a dedicated worklet (@see worklet_create,
 *	 @see worklet_schedule) instead, as this doesn't incur the overhead of a timer.
 *
 * @param timer		Pointer to timer.
 * @param timeout	Timer timeout value in microseconds, can be 0 for non-periodic timers.
 * @param periodic	TRUE to restart the timer after expiration.
 * @return		TRUE on success.
 */

bool
timer_start(bcm_timer_t *timer, time_us_t timeout, bool periodic)
{
	bool success = FALSE;
	timers_lock_state_t saved;

	ASSERT(timer != NULL);
	ASSERT(timeout > 0 || periodic == FALSE);
	ASSERT(timeout < ((time_us_t)~0) / 2);	/* Required for wrap detection */

	timers_lock(timer->instance, saved);

	ASSERT(timer->destroyed == FALSE);
	if (timer->destroyed == FALSE) {
		timer_stop_internal(timer);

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
			success = TRUE;
		} else {
			/* Both single-shot and periodic timers are started as single-shot
			 * so we are able to reprogram the hardware timer on expiration
			 */
			success = timer_start_internal(timer, FALSE);
		}
	}

	timers_unlock(timer->instance, saved);

	return success;
}

/**
 * Stop a timer.
 *
 * @param timer		Pointer to timer.
 * @return		TRUE if the timer callback worklet was not being executed at the
 *			time of the call.
 */

bool
timer_stop(bcm_timer_t *timer)
{
	bool cancelled = TRUE;
	timers_lock_state_t saved;

	ASSERT(timer != NULL);

	timers_lock(timer->instance, saved);

	if (timer != NULL && timer->destroyed == FALSE) {
		cancelled = timer_stop_internal(timer);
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
