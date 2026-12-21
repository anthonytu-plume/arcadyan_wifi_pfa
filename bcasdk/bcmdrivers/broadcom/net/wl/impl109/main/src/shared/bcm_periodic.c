/** \file bcm_periodic.c
 *
 * Periodic services support.
 *
 * See https://confluence.broadcom.net/display/BCAWLAN/Periodic+services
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
 * $Id: bcm_periodic.c 849680 2024-12-20 15:00:58Z $
 */

#include <bcm_periodic.h>
#include <bcm_timers.h>
#include <bcm_globals.h>
#include <bcm_btrace.h>
#include <bcm_intstats_priv.h>

// #region Private definitions

typedef struct periodic_entry periodic_entry_t;

/* Periodic callback entry */
struct periodic_entry {
	periodic_entry_t	*next;		/* Linked list of callback entries */
	const char		*id;		/* Callback function identifier */
	periodic_fn_t		fn;		/* Pointer to callback function */
	void			*context;	/* Pointer to callback function context */

#if defined(BCM_INTSTATS)
	intstats_t		*stats;		/* Statistics context */
#endif /* BCM_INTSTATS */
};

/* Periodic services instance info */
struct periodic_info {
	osl_t			*osh;
	bcm_timer_t		*timer;		/* Main periodic timer */
	worklet_t		*worklet;	/* Worklet for executing registered callbacks */
	periodic_entry_t	*head;		/* Linked list of entries */
	periodic_can_run_fn_t	can_run_fn;		/* Run eligibility check function */
	void			*can_run_context;	/* Run eligibility check function context */
	periodic_interval_fn_t	interval_fn;		/* Interval elasped function */
	void			*interval_context;	/* Interval elasped function context */
	time_ms_t		interval;	/* Processing interval */
	bool			disabled;	/* Disabled flag */
	periodic_entry_t	*entry;		/* Current entry, or NULL if inactive */
	periodic_entry_t	*head_last;	/* For initialization only */
	periodic_entry_t	*middle_last;	/* For initialization only */
};

// #endregion

// #region Command handlers

// #endregion

// #region Internal functions

/**
 * Timer callback function.
 *
 * @param timer		Pointer to timer.
 */

static void
periodic_timer_fn(bcm_timer_t *timer)
{
	periodic_info_t *pi = (periodic_info_t*)timer_get_context(timer);

	if (pi->interval_fn) {
		(*pi->interval_fn)(pi->interval_context);
	}

	worklet_schedule(pi->worklet);
}

/**
 * Worklet callback function.
 *
 * @param cbdata	Context as specified during registration.
 * @return		TRUE to reschedule.
 */

static bool
periodic_worklet_fn(void *cbdata)
{
	periodic_info_t *pi = (periodic_info_t*)cbdata;
	periodic_result_t result = PERIODIC_RESULT_OK;
	bool can_run = FALSE, reschedule = FALSE;

	btrace(pi->osh, BTRACE_EVT_CAT_MAINTENANCE, BTRACE_EVT_TYPE_PERIODIC_START_FN,
		btrace_get_id(periodic_worklet_fn));

	/* Check run eligibility conditions each time the worklet executes. This assumes these
	 * conditions don't change during worklet execution.
	 */
	if (!pi->disabled) {
		can_run = TRUE;
		if (pi->can_run_fn) {
			can_run = (*pi->can_run_fn)(pi->can_run_context);
		}
	}

	if (can_run) {
		/* Get the next callback function to be executed */
		if (pi->entry == NULL) {
			pi->entry = pi->head;
		}

		while (pi->entry) {
			/* Execute the callback function */
			intstats_notify_execute_start(pi->entry->stats);

			btrace(pi->osh, BTRACE_EVT_CAT_MAINTENANCE,
				BTRACE_EVT_TYPE_PERIODIC_START_FN, btrace_get_id(pi->entry->fn));
			result = (*pi->entry->fn)(pi->entry->context);
			btrace(pi->osh, BTRACE_EVT_CAT_MAINTENANCE,
				BTRACE_EVT_TYPE_PERIODIC_STOP_FN, result);

			intstats_notify_execute_end(pi->entry->stats);

			/* Check if something went wrong and processing must stop */
			switch (result) {
			case PERIODIC_RESULT_OK:
				/* Success, continue with next callback function */
				pi->entry = pi->entry->next;
				break;
			case PERIODIC_RESULT_ABORT:
				/* Abort processing, rewind to the first callback function and
				 * wait for the next interval.
				 */
				pi->entry = NULL;
				break;
			case PERIODIC_RESULT_RESCHEDULE:
				/* Request immediate rescheduling of this callback function */
				reschedule = TRUE;
				break;
			default:
				ASSERT(0);
				break;
			}

			/* Stop executing callback functions after the last one or when
			 * requested to yield by the scheduler.
			 */
			if (!pi->entry || reschedule || worklet_should_stop(pi->osh, NULL)) {
				break;
			}
		}
	}

	btrace(pi->osh, BTRACE_EVT_CAT_MAINTENANCE, BTRACE_EVT_TYPE_PERIODIC_STOP_FN, result);

	/* Reschedule this worklet if more callback functions need to be executed. If the run
	 * eligibility conditions are no longer met, don't reschedule the worklet but wait
	 * until the timer expires again.
	 */
	return can_run && pi->entry != NULL;
}

// #endregion

// #region  External functions

/**
 * Initialize a periodic services instance.
 *
 * The optional run eligibility check function will be called each time the worklet for executing
 * the callback functions executes. If this function returns FALSE, further executing of callback
 * functions is paused until the timer expires again.
 *
 * The specified priority value is used for scheduling the worklet that will actually call
 * all registered callback functions (@see periodic_add). That worklet can be preempted by the
 * S3 scheduler when higher priority worklets become available for execution.
 *
 * @param osh			Pointer to OS handle.
 * @param can_run_fn		Pointer to run eligibility check function, can be NULL.
 * @param can_run_context	Pointer to run eligibility check function context.
 * @param interval		Run interval in milliseconds.
 * @param priority		Worklet priority value, @see priority_t.
 * @param quota			Worklet time quota in microseconds.
 * @return			Pointer to periodic services info, or NULL on error.
 */

periodic_info_t*
BCMATTACHFN(periodic_attach)(osl_t *osh, periodic_can_run_fn_t can_run_fn,
	void *can_run_context, time_ms_t interval, priority_t priority, time_us_t quota)
{
	periodic_info_t *pi;

	ASSERT(osh != NULL);
	ASSERT(interval != 0);

	pi = (periodic_info_t*)MALLOCZ(osh, sizeof(periodic_info_t));
	if (pi != NULL) {
		pi->osh             = osh;
		pi->can_run_fn      = can_run_fn;
		pi->can_run_context = can_run_context;
		pi->interval        = interval;

		/* Create a periodic timer. Since this timer is only used for scheduling a
		 * worklet for actually calling the registered callback functions, we give
		 * it high priority.
		 */
		pi->timer = timer_create_ex(osh, periodic_timer_fn, (void*)pi,
			TIMER_PRIORITY_HIGHEST + 1, TIMER_MODE_NONE, NULL);
		ASSERT(pi->timer != NULL);

		if (pi->timer != NULL) {
			/* Create a worklet for actually calling all the registered callback
			 * functions.
			 */
			pi->worklet = worklet_create_ex(periodic_worklet_fn, (void*)pi,
				priority, quota, scheduler_get_inst(osh, NULL));
			ASSERT(pi->worklet != NULL);

			if (pi->worklet != NULL) {
				return pi;
			}
		}
	}

	periodic_detach(pi);
	return NULL;
}

/**
 * Deinitialize a periodic services instance.
 *
 * @param pi		Pointer to periodic services info, can be NULL.
 */

void
BCMATTACHFN(periodic_detach)(periodic_info_t *pi)
{
	periodic_entry_t *next;

	if (pi != NULL) {
		periodic_stop(pi);

		/* Free timer */
		if (pi->timer != NULL) {
			timer_destroy(pi->timer);
			pi->timer = NULL;
		}

		/* Free worklet */
		if (pi->worklet != NULL) {
			worklet_destroy(pi->worklet);
			pi->worklet = NULL;
		}

		/* Free all registered callbacks */
		while (pi->head != NULL) {
			next = pi->head->next;
			intstats_destroy(pi->head->stats);
			MFREE(pi->osh, pi->head, sizeof(periodic_entry_t));
			pi->head = next;
		}

		pi->head = NULL;
		MFREE(pi->osh, pi, sizeof(periodic_info_t));
	}
}

/**
 * Set interval elapsed callback function.
 *
 * The specified function is guaranteed to be scheduled for execution every periodic services
 * instance run interval, and is not dependent on whether we were able to execute all registered
 * callbacks within the run interval.
 *
 * @note Execution of the callback function is still subject to scheduling delays. However, the
 *       worklet for executing the callback function has high priority.
 * @note Execution of the callback function is not subject to run eligibility checking.
 *
 * @param pi		Pointer to periodic services info.
 * @param fn		Pointer to interval elapsed callback function, can be NULL.
 * @param context	Pointer to interval elapsed callback function context.
 */

void
BCMATTACHFN(periodic_set_interval_fn)(periodic_info_t *pi, periodic_interval_fn_t fn, void *context)
{
	ASSERT(pi);

	pi->interval_fn      = fn;
	pi->interval_context = context;
}

/**
 * Register a periodic callback function.
 *
 * The PERIOD_FLAG_HEAD and PERIODIC_FLAG_TAIL flags can be used to determine where in the
 * current list of callback entries the new intry is to be inserted.
 * - PERIODIC_FLAG_HEAD will insert after the last entry added using the PERIODIC_FLAG_HEAD flag
 * - PERIODIC_FLAG_TAIL will insert after the last entry added using the PERIODIC_FLAG_TAIL flag
 * - Other entries will be inserted, in order, between the entries added using the
 *   PERIODIC_FLAG_HEAD and PERIODIC_FLAG_TAIL flags
 *
 *
 * @param pi		Pointer to periodic services info.
 * @param fn		Pointer to callback function.
 * @param context	Pointer to callback function context.
 * @param flags		Optional flags, @see periodic_callback_flag_t.
 * @param id		Pointer to identifier string.
 * @return		BCME_OK on success.
 */

int
BCMATTACHFN(periodic_add_internal)(periodic_info_t *pi, periodic_fn_t fn, void *context,
	periodic_callback_flag_t flags, const char *id)
{
	periodic_entry_t *entry, *tail;

	ASSERT(fn != NULL);
	ASSERT(pi != NULL);

	entry = MALLOCZ(pi->osh, sizeof(periodic_entry_t));
	if (entry) {
		entry->id      = id;
		entry->fn      = fn;
		entry->context = context;

#if defined(BCM_INTSTATS)
		entry->stats = intstats_create(pi->osh, OBJ_TYPE_CALLBACK,
			id, (void*)fn, worklet_get_stats(pi->worklet));
#endif /* BCM_INTSTATS */

		/* Insert the callback entry in the correct position */
		if (flags & PERIODIC_FLAG_HEAD) {
			ASSERT(!(flags & PERIODIC_FLAG_TAIL));

			if (pi->head_last) {
				entry->next = pi->head_last->next;
				pi->head_last->next = entry;
			} else {
				entry->next = pi->head;
				pi->head = entry;
			}
			pi->head_last = entry;
		} else if (flags & PERIODIC_FLAG_TAIL) {
			ASSERT(!(flags & PERIODIC_FLAG_HEAD));

			for (tail = pi->head; tail && tail->next; tail = tail->next) {}
			if (tail) {
				tail->next = entry;
			} else {
				pi->head = entry;
			}
		} else {
			if (pi->middle_last) {
				entry->next = pi->middle_last->next;
				pi->middle_last->next = entry;
			} else {
				if (pi->head_last) {
					entry->next = pi->head_last->next;
					pi->head_last->next = entry;
				} else {
					entry->next = pi->head;
					pi->head = entry;
				}
			}
			pi->middle_last = entry;
		}

		return BCME_OK;
	}

	ASSERT(0);
	return BCME_NORESOURCE;
}

/**
 * Query periodic services active state.
 *
 * Active state means the periodic timer has expired and a callback function is executing
 * or scheduled to be executed. Active state is reset after the last callback function has
 * executed.
 *
 * @param pi		Pointer to periodic services info.
 * @return		TRUE if active, FALSE if inactive.
 */

bool
periodic_is_active(periodic_info_t *pi)
{
	ASSERT(pi != NULL);

	return pi->entry != NULL;
}

/**
 * Start the periodic services instance if not already running.
 *
 * @param pi		Pointer to periodic services info.
 */

void
periodic_start(periodic_info_t *pi)
{
	if (pi && pi->head && !timer_is_active(pi->timer)) {
		timer_start_ms(pi->timer, pi->interval, TRUE);

		/* Rewind to the first callback */
		worklet_set_user_state_ex(pi->worklet, NULL);
	}
}

/**
 * Stop the periodic services instance.
 *
 * @param pi		Pointer to periodic services info.
 */

void
periodic_stop(periodic_info_t *pi)
{
	if (pi) {
		timer_stop(pi->timer);
		worklet_cancel(pi->worklet);
	}
}

/**
 * Disable periodic services callback function processing.
 *
 * This function is for temporarily disabling execution of registred callbacks. The underlying
 * timer will continue to run. When periodic callback processing is re-enabled, callback processing
 * will continue where it left of.
 *
 * @param pi		Pointer to periodic services info.
 * @param disable	TRUE to disable, FALSE to enable.
 * @return		TRUE if previously disabled, FALSE if previously enabled.
 */

bool
periodic_disable(periodic_info_t *pi, bool disable)
{
	bool previous;

	ASSERT(pi != NULL);

	previous = pi->disabled;
	pi->disabled = disable;
	return previous;
}

/**
 * Query periodic services callback function processing disabled state. @see periodic_disable.
 *
 * @param pi		Pointer to periodic services info.
 * @return		TRUE if disabled, FALSE if enabled.
 */

bool
periodic_is_disabled(periodic_info_t *pi)
{
	ASSERT(pi != NULL);

	return pi->disabled;
}

// #endregion
