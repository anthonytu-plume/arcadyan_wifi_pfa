/** \file bcm_scheduler_s3.c
 *
 * S3 worklet scheduler.
 *
 * See https://confluence.broadcom.net/display/BCAWLAN/Worklet+scheduler+services
 * See https://confluence.broadcom.net/display/WLAN/WLAN+DataPathDispatcher
 * See https://confluence.broadcom.net/display/WLAN/WLAN+DataPathDispatcher+-+S3+scheduler+design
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
 * $Id: bcm_scheduler_s3.c 878763 2026-09-09 14:48:43Z $
 */

#if defined(DONGLEBUILD)

#include <rte.h>
#if defined(BCM_BUZZZ)
#include <bcm_buzzz.h>
#endif
#ifdef ATE_BUILD
#include <wl_ate.h>
#endif /* ATE_BUILD */

#else /* DONGLEBUILD */

#include <wl_linux.h>

#endif /* DONGLEBUILD */
#include <wl_dbg.h>

#include <bcmutils.h>
#include <bcm_globals.h>
#include <bcm_context.h>
#include <bcm_btrace.h>
#include <bcm_cmd.h>
#include <bcm_intr_mgmt.h>
#include <bcm_intstats_priv.h>
#include <bcm_scheduler_s3.h>

#if defined(DONGLEBUILD) && !defined(BCM_ENABLE_THREAD_CHANGE_NOTIFY)
#error "BCM_ENABLE_THREAD_CHANGE_NOTIFY not defined"
#endif /* DONGLEBUILD && !BCM_ENABLE_THREAD_CHANGE_NOTIFY */

// #region Tracing

#define SCHED_PREFIX	IN_BLUE"[S3]"IN_NORMAL

#if defined(BCMDBG)

#define SCHED_ERROR(args)									\
		do {										\
			printf(SCHED_PREFIX CI_ERROR_PREFIX "%s: ", __FUNCTION__);		\
			printf args;								\
			printf(CI_ERROR_POSTFIX);						\
		 } while (0)
#define SCHED_ERROR_IF(cond, args)								\
		do { if (cond) SCHED_ERROR(args); } while (0)

#else /* BCMDBG */

#define SCHED_ERROR(args)
#define SCHED_ERROR_IF(cond, args)

#endif /* BCMDBG */

// #endregion

// #region Private definitions

#define SCHEDULER_QUOTA_MIN_PER_EXEC_US	10	/* Minimum quota used per worklet execution (us) */
#define SCHEDULER_YIELD_INTERVAL_US	2000	/* Default yield interval time (us) */
#define SCHEDULER_SIGNAL_RUN		0x01	/* Event group bit for checking for worklets */

/* Worklet state mask */
#define WORKLET_STATE_MASK		0x0F
#define WORKLET_STATE_NONE		0x00
#define WORKLET_STATE_SCHEDULED		0x01	/* Enqueued on scheduled or expired queue */
#define WORKLET_STATE_DELETED		0x02	/* Marked for deletion */
#define WORKLET_STATE_CANCELLED		0x04	/* Marked for cancellation */
#define WORKLET_STATE_EXECUTING		0x08	/* Currently executing */

/* Worklet stop reason mask */
#define STOP_REASON_MASK		0x70
#define STOP_REASON_SHIFT		4
#define STOP_REASON_COUNT		STOP_REASON_LAST

/* Worklet flags */
#define WORKLET_RESCHEDULED_FLAG	0x80	/* Worklet requested to be rescheduled */

struct worklet
{
	uint8		state;			/* Internal state, last stop reason, flags */
	priority_t	priority;		/* Assigned priority */
	quota_t		quota;			/* Assigned time quota */
	quota_t		quota_used;		/* Used time quota */
	scheduler_t	*scheduler;		/* Target scheduler */
	worklet_fn_t	fn;			/* Pointer to target function */
	void		*cbdata;		/* Target function opaque data */
	void		*user_state;		/* Worklet user state */
	worklet_t	*next_scheduled;	/* Scheduled or expired queue link */
	worklet_t	*next_all;		/* All worklets link */
	time_us_t	start_virt;		/* Last execution start virtual timestamp */
	const char	*id;			/* Worklet ID */

#if defined(BCM_INTSTATS)
	intstats_t	*stats;			/* Statistics context */
#endif /* BCM_INTSTATS */

#if defined(BCM_SCHEDULER_STATS)
	struct {
		time_us_t	end_virt;		/* Last execution end virtual ts */
		time_us_t	start_real;		/* Last execution start real ts */
		time_us_t	end_real;		/* Last execution end real ts */
		time_us_t	scheduled_real;		/* Last initial scheduling real ts */
		time_us_t	busy_start_virt;	/* Busy period start virtual ts */
		intstats_val_t	busy_duration;		/* Busy (unstoppable) duration */
		time_us_t	expired_start_virt;	/* Expired period start virtual ts */
		intstats_val_t	expired_duration;	/* Expired duration */
		uint32		start_count;		/* Start or restart count */
		uint32		cancelled_count;	/* Cancellation count */
		uint32		no_quota_count;		/* No quota when scheduling count */
		uint32		quota_exceeded_count;	/* Quota exceeded while running count */
		uint32		self_reschedule_count;	/* Self reschedule request count */
		uint32		stop_reason_count[STOP_REASON_COUNT];	/* Stop reason counts */
	} s;
#endif /* BCM_SCHEDULER_STATS */
};

struct queue
{
	worklet_t	*head;
	worklet_t	*indexer[SCHEDULER_PRIORITY_LOWEST + 1];
};
typedef struct queue queue_t;

struct scheduler
{
	osl_t		*osh;
	worklet_t	*worklets;		/* List of all worklets */
	queue_t		queues[2];		/* Scheduled and expired queues */
	queue_t		*scheduled_queue;	/* Pointer to current scheduled queue */
	queue_t		*expired_queue;		/* Pointer to current expired queue */
	worklet_t	*executing;		/* Currently executing worklet, or NULL */
	stop_reason_t	stop_reason;		/* Executing worklet stop request flag */
	time_us_t	period_start;		/* Scheduler period virtual start time */
	uint		period_count;		/* Scheduler period number */
#if defined(DONGLEBUILD)
	osl_ext_task_t	*thread;		/* Target thread context */
	event_group_t	events;			/* Scheduler trigger event */
#else /* DONGLEBUILD */
	time_us_t	yield_interval_us;	/* Yield interval time (us) */
	spinlock_t	lock;			/* Scheduler lock */
	signal_fn_t	signal_fn;		/* Scheduler run request function */
	void		*signal_context;	/* Scheduler run request data */
#endif /* DONGLEBUILD */
	time_us_t	virtual_time;		/* Virtual time value */
	time_us_t	virtual_time_start;	/* Start of last active period */

#if defined(BCM_SCHEDULER_STATS)
	struct {
		time_us_t	wait_time_start;
		intstats_val_t	wait_time;		/* Waiting time due to external delays */
		intstats_val_t	run_time;		/* Scheduler run time */
		time_us_t	max_busy_time;		/* Maximum busy time seen */
		worklet_t	*max_busy_worklet;	/* Worklet with maximum busy time */
	} s;
	time_us_t	busy_warn_threshold;	/* Busy time warn threshold (us) */
#endif /* BCM_SCHEDULER_STATS */
};

static time_us_t scheduler_get_time(void);
static time_us_t scheduler_get_virtual_time(scheduler_t *scheduler);
static void      scheduler_signal(scheduler_t *scheduler);

// #endregion

// #region Command handlers

#if defined(BCM_SCHEDULER_CMDS)

/**
 * Reset scheduler internal statistics.
 *
 * @note Assumes caller holds scheduler lock, see @ref scheduler_lock().
 *
 * @param scheduler	Pointer to scheduler instance.
 */
static void
BCMPAGEABLEFN(scheduler_intstats_reset)(scheduler_t *scheduler)
{
#if defined(BCM_SCHEDULER_STATS)
	worklet_t *worklet;

	worklet = scheduler->worklets;
	while (worklet != NULL) {
		memset(&worklet->s, 0, sizeof(worklet->s));
		worklet = worklet->next_all;
	}

	memset(&scheduler->s, 0, sizeof(scheduler->s));
#endif /* BCM_SCHEDULER_STATS */
}

/**
 * Find a worklet by id.
 *
 * @note Assumes caller holds scheduler lock, see @ref scheduler_lock().
 *
 * @param scheduler	Pointer to scheduler instance.
 * @param id		Pointer to worklet id.
 * @return		Worklet, or NULL if no worklet found.
 */
static worklet_t*
BCMPAGEABLEFN(worklet_find_by_id)(scheduler_t *scheduler, const char *id)
{
	worklet_t *worklet;

	ASSERT(scheduler != NULL);

	worklet = scheduler->worklets;
	while (worklet != NULL) {
		if (!strcmp(worklet_get_id(worklet), id)) {
			break;
		}
		worklet = worklet->next_all;
	}

	return worklet;
}

#if defined(DONGLEBUILD)

/**
 * Find a scheduler instance by associated thread name.
 *
 * @note Assumes task context (must not be called from ISR).
 *
 * @param osh		Pointer to OS handle.
 * @param thread_name	Pointer to thread name, can be NULL to get "main_thread".
 * @return		Pointer to scheduler, or NULL.
 */
static scheduler_t*
BCMPAGEABLEFN(scheduler_find_by_name)(osl_t *osh, const char *thread_name)
{
	osl_ext_task_t *thread = hnd_thread_find_by_name(thread_name ? thread_name : "main_thread");
	if (thread != NULL) {
		return scheduler_get_inst(osh, thread);
	}

	return NULL;
}

#endif /* DONGLEBUILD */

/**
 * Helper function to check if a worklet id matches the filter.
 *
 * @param worklet	Pointer to worklet entry to check.
 * @param id		Pointer to worklet id, or NULL to match all.
 * @return		TRUE if entry matches filter.
 */
static bool
BCMPAGEABLEFN(worklet_matches_filter)(worklet_t *worklet, const char *id)
{
	/* No filter means match all */
	if (!id || !*id) {
		return TRUE;
	}

	const char *worklet_id = worklet_get_id(worklet);
	if (worklet_id) {
		if (bcmstrstr(worklet_id, id) != NULL) {
			return TRUE;
		}
	}

	return FALSE;
}

/**
 * Handle 'scheduler status' sub-command.
 *
 * @note Assumes caller holds scheduler lock, see @ref scheduler_lock().
 *
 * @param scheduler	Pointer to scheduler instance.
 * @param argc		Argument count passed to the command.
 * @param argv		Pointer to array of argument strings.
 * @param buf		Pointer to response buffer for command output.
 */
static void
BCMPAGEABLEFN(scheduler_cmd_status)(scheduler_t *scheduler, uint argc, char **argv,
	struct bcmstrbuf *buf)
{
	worklet_t *worklet;
	uint page = 0;
	bool dump_all, reset;
	const char *worklet_filter = NULL;

	const uint page_count = 3;
	static const char *page_descriptions[] = {
		"unknown", "basic", "counters", "timing"
	};

	ASSERT(scheduler != NULL);

	if (bcm_cmd_is_cry_for_help(argc-1, argv+1, TRUE, FALSE)) {
		bcm_bprintf(buf,
			"usage: %s %s [thread:<name>] [all] [reset] [page:<n>] [id:<name>]\n",
			argv[0], argv[1]);
		return;
	}

	argc -= 2;
	argv += 2;

	dump_all = bcm_cmd_has_option(argc, argv, "all", NULL);
	reset    = bcm_cmd_has_option(argc, argv, "reset", NULL);
	(void)     bcm_cmd_has_option(argc, argv, "page", &page);
	(void)     bcm_cmd_has_option_str(argc, argv, "id", &worklet_filter);

	page = MAX(1, page);
	if (page > page_count) {
		bcm_bprintf(buf, "invalid page %u\n", page);
		return;
	}

	bcm_bprintf(buf, "\n");
	bcm_bprintf(buf, "real_time:      %u\n", scheduler_get_time());
#if !defined(DONGLEBUILD)
	bcm_bprintf(buf, "yield_interval: %u us\n", scheduler->yield_interval_us);
#endif /* !DONGLEBUILD */
#if defined(BCM_SCHEDULER_STATS)
	bcm_bprintf(buf, "max_busy:       %u us\n", scheduler->s.max_busy_time);
	bcm_bprintf(buf, "busy_threshold: %u us\n", scheduler->busy_warn_threshold);
#endif /* BCM_SCHEDULER_STATS */
	bcm_bprintf(buf, "\n");

	if (page == 1) {
		/* Page 1: Show just the basic info */
		bcm_bprintf(buf,
			"%5s %4s %5s %10s ",
			"STATE", "PRIO", "QUOTA", "USER_STATE");
	} else if (page == 2) {
		/* Page 2: Show ONLY counters */
		bcm_bprintf(buf,
			"%10s %10s %10s %10s %10s %10s %10s %10s %10s ",
			"CANCELLED", "NO_QUOTA", "STARTED", "STOP_DONE", "STOP_QUOTA",
			"STOP_PRIO", "STOP_CANCL", "QUOTA_EXC", "RESCHED");
	} else if (page == 3) {
		/* Page 3: Show ONLY timing info */
		bcm_bprintf(buf,
			"%10s %10s %10s %10s %10s %10s %10s %10s ",
			"EXP_MIN", "EXP_AVG", "EXP_MAX", "BUSY_MIN", "BUSY_AVG",
			"BUSY_MAX", "START_RT", "DUR_RT");
	}
	bcm_bprintf(buf,
		HEADER_PTR " " HEADER_PTR " WORKLET_ID\n",
		"WORKLET_PT", "WORKLET_FN");

	worklet = scheduler->worklets;
	while (worklet != NULL) {
		if ((dump_all || worklet->start_virt != 0) &&
		    worklet_matches_filter(worklet, worklet_filter)) {
			if (page == 1) {
				/* Page 1: Show just the basic data */
				bcm_bprintf(buf,
					" %c%c%c%c %4u %5u 0x%08x ",
					worklet->state & WORKLET_STATE_SCHEDULED ? 'S' : '.',
					worklet->state & WORKLET_STATE_DELETED   ? 'D' : '.',
					worklet->state & WORKLET_STATE_CANCELLED ? 'C' : '.',
					worklet->state & WORKLET_STATE_EXECUTING ? 'E' : '.',
					worklet->priority,
					worklet->quota,
					(uint32)(uintptr)worklet->user_state);
			} else if (page == 2) {
				/* Page 2: Show ONLY counters */
				bcm_bprintf(buf,
					"%10u %10u %10u %10u %10u %10u %10u %10u %10u ",
#if defined(BCM_SCHEDULER_STATS)
					worklet->s.cancelled_count,
					worklet->s.no_quota_count,
					worklet->s.start_count,
					worklet->s.stop_reason_count[STOP_REASON_NONE],
					worklet->s.stop_reason_count[STOP_REASON_QUOTA],
					worklet->s.stop_reason_count[STOP_REASON_PRIORITY],
					worklet->s.stop_reason_count[STOP_REASON_CANCELLED],
					worklet->s.quota_exceeded_count,
					worklet->s.self_reschedule_count);
#else
					0, 0, 0, 0, 0, 0, 0, 0, 0);
#endif /* BCM_SCHEDULER_STATS */
			} else if (page == 3) {
				/* Page 3: Show ONLY timing info */
				bcm_bprintf(buf,
					"%10u %10u %10u %10u %10u %10u %10u %10u ",
#if defined(BCM_SCHEDULER_STATS)
					intstats_value_min(&worklet->s.expired_duration),
					intstats_value_avg(&worklet->s.expired_duration),
					intstats_value_max(&worklet->s.expired_duration),
					intstats_value_min(&worklet->s.busy_duration),
					intstats_value_avg(&worklet->s.busy_duration),
					intstats_value_max(&worklet->s.busy_duration),
					worklet->s.start_real,
					((worklet->s.end_real == 0) ? 0 :
					(worklet->s.end_real - worklet->s.start_real)));
#else
					0, 0, 0, 0, 0, 0, 0, 0);
#endif /* BCM_SCHEDULER_STATS */
			}
			bcm_bprintf(buf,
				FORMAT_PTR " " FORMAT_PTR " %s\n",
				worklet,
				worklet_get_fn(worklet),
				worklet_get_id(worklet));
		}
		worklet = worklet->next_all;
	}

	bcm_cmd_paging_footer(page, page_count,
		page <= page_count ? page_descriptions[page] : "unknown", buf);

	if (reset) {
		scheduler_intstats_reset(scheduler);
	}
}

/**
 * Dump single worklet details.
 *
 * @note Assumes caller holds scheduler lock, see @ref scheduler_lock().
 *
 * @param worklet	Pointer to worklet.
 * @param buf		Pointer to response buffer for command output.
 */
static void
BCMPAGEABLEFN(scheduler_dump_worklet)(worklet_t *worklet, struct bcmstrbuf *buf)
{
	bcm_bprintf(buf, "%5s %5s %10s %s\n", "PRIO", "QUOTA", "START_RT", "TARGET");
	bcm_bprintf(buf, "%5u %5u %10u [%p] %s\n",
		worklet->priority,
		worklet->quota,
#if defined(BCM_SCHEDULER_STATS)
		worklet->s.start_real,
#else /* BCM_SCHEDULER_STATS */
		0,
#endif /* BCM_SCHEDULER_STATS */
		worklet_get_fn(worklet),
		worklet_get_id(worklet));
}

/**
 * Dump worklet queue details.
 *
 * @note Assumes caller holds scheduler lock, see @ref scheduler_lock().
 *
 * @param queue		Pointer to queue.
 * @param buf		Pointer to response buffer for command output.
 */
static void
BCMPAGEABLEFN(scheduler_dump_queue)(queue_t *queue, struct bcmstrbuf *buf)
{
	worklet_t *worklet = queue->head;

	if (worklet != NULL) {
		bcm_bprintf(buf, "%3s %5s %5s %10s %10s %s\n",
			"IDX", "PRIO", "QUOTA", "SCHED_RT", "SCHED_AGE", "TARGET");
		while (worklet != NULL) {
			bcm_bprintf(buf, "%c   %5u %5u %10u %10u [%p] %s\n",
				queue->indexer[worklet->priority] == worklet ?
					'0' + worklet->priority : ' ',
				worklet->priority,
				worklet->quota,
#if defined(BCM_SCHEDULER_STATS)
				worklet->s.scheduled_real,
				worklet->s.scheduled_real ?
					scheduler_get_time() - worklet->s.scheduled_real : 0,
#else /* BCM_SCHEDULER_STATS */
				0, 0,
#endif /* BCM_SCHEDULER_STATS */
				worklet_get_fn(worklet),
				worklet_get_id(worklet));
			worklet = worklet->next_scheduled;
		}
	}
}

/**
 * Handle 'scheduler queues' sub-command.
 *
 * @note Assumes caller holds scheduler lock, see @ref scheduler_lock().
 *
 * @param scheduler	Pointer to scheduler instance.
 * @param buf		Pointer to response buffer for command output.
 */
static void
BCMPAGEABLEFN(scheduler_cmd_queues)(scheduler_t *scheduler, struct bcmstrbuf *buf)
{
	ASSERT(scheduler != NULL);

	bcm_bprintf(buf, "real_time:      %u\n\n", scheduler_get_time());

	if (scheduler->executing != NULL) {
		bcm_bprintf(buf, "executing worklet:\n");
		scheduler_dump_worklet(scheduler->executing, buf);
	}

	bcm_bprintf(buf, "scheduled queue:\n");
	scheduler_dump_queue(scheduler->scheduled_queue, buf);

	bcm_bprintf(buf, "expired queue:\n");
	scheduler_dump_queue(scheduler->expired_queue, buf);
}

#if defined(BCM_SCHEDULER_STATS)

/**
 * Handle 'scheduler busy_threshold' sub-command.
 *
 * @note Assumes caller holds scheduler lock, see @ref scheduler_lock().
 *
 * @param scheduler	Pointer to scheduler instance.
 * @param argc		Argument count passed to the command.
 * @param argv		Pointer to array of argument strings.
 * @param buf		Pointer to response buffer for command output.
 */
static void
BCMPAGEABLEFN(scheduler_cmd_busy_threshold)(scheduler_t *scheduler, uint argc, char **argv,
	struct bcmstrbuf *buf)
{
	ASSERT(scheduler != NULL);

	if (bcm_cmd_is_cry_for_help(argc-1, argv+1, TRUE, TRUE)) {
		bcm_bprintf(buf, "usage: %s %s <threshold_us>\n", argv[0], argv[1]);
		return;
	}

	ASSERT(argc > 2);

	scheduler->busy_warn_threshold = (uint)bcm_atoi(argv[2]);
	bcm_bprintf(buf, "busy_warn_threshold set to %u us\n", scheduler->busy_warn_threshold);
}

#endif /* BCM_SCHEDULER_STATS */

#if !defined(DONGLEBUILD) && defined(BCMDBG)
/**
 * Handle 'scheduler yield_interval' sub-command.
 *
 * @note Assumes caller holds scheduler lock, see @ref scheduler_lock().
 *
 * @param scheduler	Pointer to scheduler instance.
 * @param argc		Argument count passed to the command.
 * @param argv		Pointer to array of argument strings.
 * @param buf		Pointer to response buffer for command output.
 */
static void
BCMPAGEABLEFN(scheduler_cmd_yield_interval)(scheduler_t *scheduler, uint argc, char **argv,
	struct bcmstrbuf *buf)
{
	ASSERT(scheduler != NULL);

	if (bcm_cmd_is_cry_for_help(argc-1, argv+1, TRUE, TRUE)) {
		bcm_bprintf(buf, "usage: %s %s <interval_us>\n", argv[0], argv[1]);
		return;
	}

	ASSERT(argc > 2);

	scheduler->yield_interval_us = MIN((uint)bcm_atoi(argv[2]), 100000);
	bcm_bprintf(buf, "yield_interval set to %u us\n", scheduler->yield_interval_us);
}
#endif /* !DONGLEBUILD && BCMDBG */

/**
 * Handle 'scheduler set' sub-command.
 *
 * @note Assumes caller holds scheduler lock, see @ref scheduler_lock().
 *
 * @param scheduler	Pointer to scheduler instance.
 * @param argc		Argument count passed to the command.
 * @param argv		Pointer to array of argument strings.
 * @param buf		Pointer to response buffer for command output.
 */
static void
BCMPAGEABLEFN(scheduler_cmd_set)(scheduler_t *scheduler, uint argc, char **argv,
	struct bcmstrbuf *buf)
{
	worklet_t *worklet;
	const char *id = NULL;
	uint priority = SCHEDULER_DEFAULT_PRIORITY;
	uint quota    = SCHEDULER_DEFAULT_QUOTA;

	ASSERT(scheduler != NULL);

	if (bcm_cmd_is_cry_for_help(argc-1, argv+1, TRUE, TRUE)) {
		bcm_bprintf(buf,
			"usage: %s %s [thread:<name>] worklet:<name> "
			"[priority:<priority>] [quota:<quota_us>]\n",
			argv[0], argv[1]);
		return;
	}

	argc -= 2;
	argv += 2;

	(void) bcm_cmd_has_option_str(argc, argv, "worklet", &id);

	if (!id) {
		bcm_bprintf(buf, "worklet parameter is required\n");
		return;
	}

	worklet = worklet_find_by_id(scheduler, id);
	if (worklet != NULL) {
		if (bcm_cmd_has_option(argc, argv, "priority", &priority)) {
			worklet_set_priority(worklet, priority);
		}
		if (bcm_cmd_has_option(argc, argv, "quota", &quota)) {
			worklet_set_quota(worklet, quota);
		}
		bcm_bprintf(buf, "worklet %s set to prio=%u quota=%uus\n",
			id, worklet->priority, worklet->quota);
	} else {
		bcm_bprintf(buf, "worklet %s not found\n", id);
	}
}

/**
 * Handle 'scheduler' command.
 *
 * In FD builds, all commands accept a [thread:<name>] option to select the scheduler
 * instance. If omitted, the default will be 'main_thread'.
 *
 * scheduler status [thread:<name>] [all] [reset] [page:<page>] [id:<name>]
 *	Show status of the specified scheduler. By default will show only active worklets,
 *	unless 'all' option is specified.
 *	- Option 'reset' will reset statistics.
 *	- Option 'page' can be used to limit which columns are shown. If omitted, all
 *	  columns are shown.
 *	- Option 'id' filters output to worklets whose ID contains the specified name.
 *
 * scheduler reset [thread:<name>]
 *	Reset statistics of the specified scheduler.
 *
 * scheduler queues [thread:<name>]
 *	Show queues status of the specified scheduler.
 *
 * scheduler set [thread:<name>] worklet:<name> [priority:<prio>] [quota:<quota>]
 *	Set priority and quota of the specified worklet.
 *
 * scheduler yield_interval <interval_us>
 *	Set the scheduler yield interval, in the range 0-100000 (us).
 *	- 0 disables interval-based batching: the scheduler yields after every worklet.
 *	- 1-100000 yields once the specified interval has elapsed.
 *
 * scheduler busy_threshold <threshold_us>
 *	Set the busy threshold. Busy times exceeding the threshold will be reported.
 *
 * @param context	Pointer to context as specified when registering with @ref
 *			bcm_cmd_add_handler.
 * @param argc		Argument count passed to the command.
 * @param argv		Pointer to array of argument strings.
 * @param buf		Pointer to response buffer for command output.
 * @return		BCME_OK on success.
 */
static int
BCMPAGEABLEFN(scheduler_cmd)(void *context, uint argc, char **argv, struct bcmstrbuf *buf)
{
	osl_t *osh = (osl_t*)context;
	scheduler_lock_state_t saved;
	scheduler_t *scheduler = NULL;
	const char *thread_name UNUSED_VAR = NULL;

	if (!bcm_cmd_is_cry_for_help(argc, argv, FALSE, TRUE)) {
#if defined(DONGLEBUILD)
		(void)bcm_cmd_has_option_str(argc-2, argv+2, "thread", &thread_name);
		scheduler = scheduler_find_by_name(osh, thread_name);
		if (scheduler == NULL) {
			bcm_bprintf(buf, "no scheduler found\n");
			return BCME_OK;
		}
#else /* DONGLEBUILD */
		scheduler = scheduler_get_inst(osh, NULL);
#endif /* !DONGLEBUILD */

		scheduler_lock(scheduler, saved);

		if (bcm_cmd_is_arg(argc, argv, 1, "status")) {
			scheduler_cmd_status(scheduler, argc, argv, buf);
		} else if (bcm_cmd_is_arg(argc, argv, 1, "reset")) {
			scheduler_intstats_reset(scheduler);
		} else if (bcm_cmd_is_arg(argc, argv, 1, "queues")) {
			scheduler_cmd_queues(scheduler, buf);
		} else if (bcm_cmd_is_arg(argc, argv, 1, "set")) {
			scheduler_cmd_set(scheduler, argc, argv, buf);
#if defined(BCM_SCHEDULER_STATS)
		} else if (bcm_cmd_is_arg(argc, argv, 1, "busy_threshold")) {
			scheduler_cmd_busy_threshold(scheduler, argc, argv, buf);
#endif /* BCM_SCHEDULER_STATS */
#if !defined(DONGLEBUILD) && defined(BCMDBG)
		} else if (bcm_cmd_is_arg(argc, argv, 1, "yield_interval")) {
			scheduler_cmd_yield_interval(scheduler, argc, argv, buf);
#endif /* !DONGLEBUILD && BCMDBG */
		} else {
			bcm_bprintf(buf, "unknown command\n");
		}

		scheduler_unlock(scheduler, saved);
	} else {
		bcm_bprintf(buf,
			"usage: %s {status|queues|reset|set|yield_interval|busy_threshold}\n",
			argv[0]);
	}

	return BCME_OK;
}

#endif /* BCM_SCHEDULER_CMDS */

// #endregion

// #region Internal functions

/**
 * Simple helper for range limiting of unsigned integers.
 *
 * @param value		Input value.
 * @param min		Minimum value.
 * @param max		Maximum value.
 * @return		Limited input value.
 */
static uint
limit(uint value, uint min, uint max)
{
	return MIN(MAX(value, min), max);
}

#if defined(BCM_SCHEDULER_STATS)

/**
 * Update worklet busy time.
 *
 * @note Assumes caller holds scheduler lock, see @ref scheduler_lock().
 *
 * @param scheduler	Pointer to scheduler instance.
 * @param worklet	Pointer to worklet.
 * @param busy		Last busy time.
 */
static void
update_busy_time(scheduler_t *scheduler, worklet_t *worklet, time_us_t busy)
{
	if (busy > scheduler->s.max_busy_time) {
		scheduler->s.max_busy_time    = busy;
		scheduler->s.max_busy_worklet = worklet;
	}

	if (scheduler->busy_warn_threshold != 0 && busy >= scheduler->busy_warn_threshold) {
		printf(SCHED_PREFIX " warning: worklet %s had busy time of %u us\n",
			worklet_get_id(worklet), busy);
	}
}

#endif /* BCM_SCHEDULER_STATS */

/**
 * Check if a worklet is on either the scheduled or expired queues.
 *
 * @note Assumes caller holds scheduler lock, see @ref scheduler_lock().
 *
 * @param worklet	Pointer to worklet.
 * @return		TRUE if on one of both queues.
 */
static bool
worklet_is_scheduled(worklet_t *worklet)
{
	ASSERT(worklet_is_valid(worklet));

	return (worklet->state & WORKLET_STATE_SCHEDULED) != 0;
}

/**
 * Check if a worklet is marked for deletion.
 *
 * @note Assumes caller holds scheduler lock, see @ref scheduler_lock().
 *
 * @param worklet	Pointer to worklet.
 * @return		TRUE if marked for deletion.
 */
static bool
worklet_is_deleted(worklet_t *worklet)
{
	ASSERT(worklet_is_valid(worklet));

	return (worklet->state & WORKLET_STATE_DELETED) != 0;
}

/**
 * Check if a worklet is cancelled.
 *
 * @note Assumes caller holds scheduler lock, see @ref scheduler_lock().
 *
 * @param worklet	Pointer to worklet.
 * @return		TRUE if cancelled.
 */
static bool
worklet_is_cancelled(worklet_t *worklet)
{
	ASSERT(worklet_is_valid(worklet));

	return (worklet->state & WORKLET_STATE_CANCELLED) != 0;
}

/**
 * Free a worklet.
 *
 * @note Assumes caller holds scheduler lock, see @ref scheduler_lock(). Must not be
 *	 called from ISR.
 *
 * @param worklet	Pointer to worklet.
 */
static void
worklet_free_internal(worklet_t *worklet)
{
	scheduler_t *scheduler = worklet->scheduler;

	ASSERT(scheduler != NULL);
	ASSERT_NOT_ISR(scheduler->osh);
	ASSERT(!worklet_is_pending_or_executing(worklet));

	if (scheduler->worklets == worklet) {
		scheduler->worklets = worklet->next_all;
	} else {
		worklet_t *cur = scheduler->worklets;
		while (cur != NULL) {
			if (cur->next_all == worklet) {
				cur->next_all = worklet->next_all;
				break;
			}
			cur = cur->next_all;
		}
	}

#if defined(BCM_SCHEDULER_STATS)
	if (worklet == scheduler->s.max_busy_worklet) {
		scheduler->s.max_busy_worklet = NULL;
	}
#endif /* BCM_SCHEDULER_STATS */

	intstats_destroy(worklet->stats);

	MFREE(scheduler->osh, worklet, sizeof(worklet_t));
}

/**
 * Query whether the scheduler is currently idle (internal).
 *
 * Idle means no worklets are scheduled and no worklet is being executed.
 *
 * @note Assumes caller holds scheduler lock, see @ref scheduler_lock().
 *
 * @see scheduler_is_idle()
 *
 * @param scheduler	Pointer to scheduler instance.
 * @return		TRUE if scheduler is idle.
 */
static bool
scheduler_is_idle_internal(scheduler_t *scheduler)
{
	ASSERT(scheduler != NULL);

	return (scheduler->executing == NULL &&
		scheduler->scheduled_queue->head == NULL &&
		scheduler->expired_queue->head == NULL);
}

/**
 * Get the current time.
 *
 * @return		Current time as indicated by scheduler timebase.
 */
static time_us_t
scheduler_get_time(void)
{
	return (time_us_t)OSL_SYSUPTIME_US();
}

/**
 * Get the current virtual time of the specified scheduler. Virtual time is expressed in
 * microseconds and increases monotonically only when the scheduler thread is active.
 *
 * @note Assumes caller holds scheduler lock, see @ref scheduler_lock().
 *
 * @param scheduler	Pointer to scheduler instance.
 * @return		Current virtual time.
 */
static time_us_t
scheduler_get_virtual_time(scheduler_t *scheduler)
{
	time_us_t time;

	ASSERT(scheduler != NULL);

	time = scheduler->virtual_time;
	if (scheduler->virtual_time_start != 0) {
		time += (scheduler_get_time() - scheduler->virtual_time_start);
	}

	return time;
}

#if defined(DONGLEBUILD)

/**
 * Handle the scheduler thread being preempted by a higher priority thread or interrupt.
 *
 * @note Assumes caller holds scheduler lock, see @ref scheduler_lock().
 *
 * @param scheduler	Pointer to scheduler instance.
 */
static void
scheduler_preempt_start(scheduler_t *scheduler)
{
	if (scheduler != NULL && scheduler->virtual_time_start != 0) {
		scheduler->virtual_time += (scheduler_get_time() - scheduler->virtual_time_start);
		scheduler->virtual_time_start = 0;
	}
}

#endif /* DONGLEBUILD */

/**
 * Handle the scheduler thread being scheduled again after being preempted.
 *
 * @note Assumes caller holds scheduler lock, see @ref scheduler_lock().
 *
 * @param scheduler	Pointer to scheduler instance.
 */
static void
scheduler_preempt_end(scheduler_t *scheduler)
{
	if (scheduler != NULL) {
		scheduler->virtual_time_start = scheduler_get_time();
	}
}

/**
 * Start a new scheduler period.
 *
 * During a scheduler period all scheduler worklets get a chance to execute. When all worklets
 * have consumed their respective time quota, they all receive a new time quota and the next
 * scheduler period is started. This mechanism ensures no starvation can occur.
 *
 * @note Assumes caller holds scheduler lock, see @ref scheduler_lock().
 *
 * @param scheduler	Pointer to scheduler instance.
 */
static void
scheduler_start_period(scheduler_t *scheduler)
{
	ASSERT(scheduler != NULL);

	scheduler->period_count++;
	scheduler->period_start = scheduler_get_virtual_time(scheduler);
}

/**
 * Put a worklet on the scheduled queue.
 *
 * This inserts the specified worklet into the scheduled queue in order of descending
 * priority. If other worklets with the same priority are already on the queue, the new worklet
 * is inserted after the last existing worklet of the same priority.
 *
 * @note Assumes caller holds scheduler lock, see @ref scheduler_lock().
 *
 * @param worklet	Pointer to worklet.
 * @return		TRUE if the worklet is the new scheduled queue HEAD element.
 */
static bool
scheduler_push_scheduled(worklet_t *worklet)
{
	priority_t priority;
	worklet_t *insert_after;
	scheduler_t *scheduler = worklet->scheduler;
	queue_t *queue = scheduler->scheduled_queue;

	ASSERT(worklet->priority <= SCHEDULER_PRIORITY_LOWEST);
	ASSERT(!worklet_is_scheduled(worklet));

	/* Search the queue indexer array for the insertion point of the worklet
	 * in the scheduled queue.
	 */
	priority = worklet->priority;
	do {
		insert_after = queue->indexer[priority];
	} while (insert_after == NULL && priority-- > 0);

	/* Update the queue indexer array */
	queue->indexer[worklet->priority] = worklet;

	/* Update worklet state */
	worklet->state |= WORKLET_STATE_SCHEDULED;

	intstats_notify_delay_start(worklet_get_stats(worklet));

	/* Insert worklet into the scheduled queue */
	if (insert_after != NULL) {
		/* Insert into the scheduled queue after the last worklet of the same priority */
		worklet->next_scheduled = insert_after->next_scheduled;
		insert_after->next_scheduled = worklet;
		return FALSE;
	} else {
		/* Insert into the scheduled queue as the new head element */
		worklet->next_scheduled = queue->head;
		queue->head = worklet;
		return TRUE;
	}
}

/**
 * Get the next worklet from the scheduled queue.
 *
 * This removes the head element of the scheduled queue.
 *
 * @note Assumes caller holds scheduler lock, see @ref scheduler_lock().
 *
 * @param scheduler	Pointer to scheduler instance.
 * @return		Pointer to worklet, or NULL if none available.
 */
static worklet_t*
scheduler_pop_scheduled(scheduler_t *scheduler)
{
	queue_t *queue;
	worklet_t *next;

	ASSERT(scheduler != NULL);

	queue = scheduler->scheduled_queue;
	next  = queue->head;

	if (next != NULL) {
		/* Update the queue indexer array if this was the last worklet with this priority */
		if (queue->indexer[next->priority] == next) {
			queue->indexer[next->priority] = NULL;
		}

		/* Make sure queue is sorted by priority */
		ASSERT(next->next_scheduled == NULL ||
			next->next_scheduled->priority >= next->priority);

		/* Remove worklet from scheduled queue */
		queue->head = next->next_scheduled;

		/* Update worklet state */
		next->next_scheduled = NULL;
		next->state &= ~WORKLET_STATE_SCHEDULED;
	}

	return next;
}

/**
 * Put a worklet on the expired queue and reset quota.
 *
 * This inserts the specified worklet into the expired queue in order of descending
 * priority. If other worklets with the same priority are already on the queue, the new worklet
 * is inserted after the last existing worklet of the same priority.
 *
 * @note Assumes caller holds scheduler lock, see @ref scheduler_lock().
 *
 * @param worklet	Pointer to worklet.
 */
static void
scheduler_push_expired(worklet_t *worklet)
{
	priority_t priority;
	worklet_t *insert_after;
	scheduler_t *scheduler = worklet->scheduler;
	queue_t *queue = scheduler->expired_queue;

	ASSERT(worklet->priority <= SCHEDULER_PRIORITY_LOWEST);
	ASSERT(!worklet_is_scheduled(worklet));

	/* Search the queue indexer array for the insertion point of the worklet
	 * in the expired queue.
	 */
	priority = worklet->priority;
	do {
		insert_after = queue->indexer[priority];
	} while (insert_after == NULL && priority-- > 0);

	/* Update the queue indexer array */
	queue->indexer[worklet->priority] = worklet;

	/* Update worklet state */
	worklet->state |= WORKLET_STATE_SCHEDULED;

	intstats_notify_delay_start(worklet_get_stats(worklet));

	/* Insert worklet into the expired queue */
	if (insert_after != NULL) {
		/* Insert into the expired queue after the last worklet of the same priority */
		worklet->next_scheduled = insert_after->next_scheduled;
		insert_after->next_scheduled = worklet;
	} else {
		/* Insert into the expired queue as the new head element */
		worklet->next_scheduled = queue->head;
		queue->head = worklet;
	}

	/* Give the worklet a full quota */
	worklet->quota_used = 0;

#if defined(BCM_SCHEDULER_STATS)
	worklet->s.expired_start_virt = scheduler_get_virtual_time(scheduler);
#endif /* BCM_SCHEDULER_STATS */
}

/**
 * Select the next worklet and execute it if not cancelled, deleted, or out of quota.
 *
 * @param scheduler	Pointer to scheduler instance.
 * @return		TRUE if a worklet was available for execution.
 */
static bool
scheduler_execute_next_worklet(scheduler_t *scheduler)
{
#ifdef SCHEDULER_NO_CONTEXT_SWITCH
	preempt_state_t preempt_saved;
#endif /* SCHEDULER_NO_CONTEXT_SWITCH */
	scheduler_lock_state_t lock_saved;
	bool available = TRUE, reschedule;
	uint32 quota_used;
	worklet_t *worklet;
	time_us_t now;
	queue_t *queue;

	ASSERT(scheduler != NULL);
	ASSERT_NOT_ISR(scheduler->osh);

	scheduler_lock(scheduler, lock_saved);

	ASSERT(scheduler->executing == NULL);

	/* When all active worklets have been moved to the expired queue, swap the
	 * scheduled and expired queues and associated queue indexers, and start a new
	 * scheduler period.
	 */
	if (scheduler->scheduled_queue->head == NULL && scheduler->expired_queue->head) {
		queue = scheduler->scheduled_queue;
		scheduler->scheduled_queue = scheduler->expired_queue;
		scheduler->expired_queue   = queue;
		scheduler_start_period(scheduler);
	}

	/* Get the next worklet from the head of the scheduled queue */
	worklet = scheduler_pop_scheduled(scheduler);
	if (worklet == NULL) {
		/* No more worklets */
		available = FALSE;
		goto exit;
	}

	/* Double check worklet state */
	ASSERT(worklet_is_valid(worklet));
	ASSERT(worklet->scheduler == scheduler);

	/* Check if the worklet is marked for deletion */
	if (worklet_is_deleted(worklet)) {
		/* Free the worklet if we can */
		if (!worklet_is_scheduled(worklet)) {
			worklet_free_internal(worklet);
		}
		goto exit;
	}

	/* Check if the worklet was cancelled */
	if (worklet_is_cancelled(worklet)) {
		goto exit;
	}

	/* Check if the worklet still has some quota left. if not, push it to the expired queue
	 * instead of executing it.
	 */
	ASSERT(worklet->quota != 0);
	if (worklet->quota_used >= worklet->quota) {
		scheduler_push_expired(worklet);
#if defined(BCM_SCHEDULER_STATS)
		worklet->s.no_quota_count++;
#endif /* BCM_SCHEDULER_STATS */
		goto exit;
	}

	/* Triple check worklet state */
	ASSERT((worklet->state &
		(WORKLET_STATE_SCHEDULED | WORKLET_STATE_DELETED |
		WORKLET_STATE_CANCELLED | WORKLET_STATE_EXECUTING)) == 0);

	now = scheduler_get_virtual_time(scheduler);

#if defined(BCM_SCHEDULER_STATS)
	worklet->s.start_count++;
	worklet->s.busy_start_virt = now;
	worklet->s.start_real      = scheduler_get_time();
	worklet->s.end_real        = 0;
	worklet->s.end_virt        = 0;

	if (worklet->s.expired_start_virt != 0) {
		intstats_value_update(&worklet->s.expired_duration,
			now - worklet->s.expired_start_virt);
		worklet->s.expired_start_virt = 0;
	}
#endif /* BCM_SCHEDULER_STATS */

	worklet->start_virt  = now;
	scheduler->executing = worklet;
#if defined(DONGLEBUILD)
	/* Update return value for @ref THREAD_WORKLET and @ref CURRENT_THREAD_WORKLET */
	scheduler->thread->current_worklet = worklet;
#endif /* DONGLEBUILD */

	scheduler->stop_reason = STOP_REASON_NONE;
	worklet->state |= WORKLET_STATE_EXECUTING;

#ifdef SCHEDULER_NO_CONTEXT_SWITCH
	/* Don't allow context switches during worklet execution */
	preempt_disable(preempt_saved);
#endif /* SCHEDULER_NO_CONTEXT_SWITCH */

	intstats_notify_delay_end(worklet_get_stats(worklet));
	intstats_notify_execute_start(worklet_get_stats(worklet));

	scheduler_unlock(scheduler, lock_saved);

#if defined(BCM_BUZZZ)
	BUZZZ_LVL3(HND_WORKLET_ENT, 1, (uint32)(uintptr)(worklet->fn));
#endif /* BCM_BUZZZ */

	btrace(scheduler->osh, BTRACE_EVT_CAT_SCHEDULER, BTRACE_EVT_TYPE_WORKLET_CB_START,
		btrace_get_id(worklet->fn), btrace_get_id(worklet->cbdata),
		(uint32)(uintptr)worklet->user_state);

	/* Execute the worklet */
	reschedule = (*worklet->fn)(worklet->cbdata);

	btrace(scheduler->osh, BTRACE_EVT_CAT_SCHEDULER, BTRACE_EVT_TYPE_WORKLET_CB_END,
		(uint32)(uintptr)worklet->user_state, (scheduler->stop_reason << 8) | reschedule);

#if defined(BCM_BUZZZ)
	BUZZZ_LVL3(HND_WORKLET_RTN, 1, reschedule != 0);
#endif /* BCM_BUZZZ */

	intstats_notify_execute_end(worklet_get_stats(worklet));

	scheduler_lock(scheduler, lock_saved);

	now = scheduler_get_virtual_time(scheduler);

	/* Calculate and update used quota  */
	quota_used = (uint32)(now - worklet->start_virt);
	quota_used = MAX(quota_used, SCHEDULER_QUOTA_MIN_PER_EXEC_US);
	worklet->quota_used = MIN(quota_used + worklet->quota_used, SCHEDULER_QUOTA_MAX);
#if defined(BCM_SCHEDULER_STATS)
	if (worklet->quota_used >= worklet->quota) {
		worklet->s.quota_exceeded_count++;
	}
#endif /* BCM_SCHEDULER_STATS */

	scheduler->executing = NULL;
#if defined(DONGLEBUILD)
	/* Update return value for @ref THREAD_WORKLET and @ref CURRENT_THREAD_WORKLET */
	scheduler->thread->current_worklet = NULL;
#endif /* DONGLEBUILD */

	if (scheduler->stop_reason != STOP_REASON_NONE && reschedule == FALSE) {
		/* Worklet was requested to stop but did not ask for being rescheduled */
		scheduler->stop_reason = STOP_REASON_NONE;
	}

	/* Update worklet state and store the last stop request reason in the worklet */
	worklet->state &=
		~(WORKLET_STATE_EXECUTING | STOP_REASON_MASK | WORKLET_RESCHEDULED_FLAG);
	worklet->state |= (scheduler->stop_reason << STOP_REASON_SHIFT);

#if defined(BCM_SCHEDULER_STATS)
	worklet->s.self_reschedule_count += reschedule;
	worklet->s.end_real = scheduler_get_time();
	worklet->s.end_virt = now;

	if (worklet->s.busy_start_virt != 0) {
		time_us_t busy = now - worklet->s.busy_start_virt;
		intstats_value_update(&worklet->s.busy_duration, busy);
		update_busy_time(scheduler, worklet, busy);
	}
#endif /* BCM_SCHEDULER_STATS */

	switch (scheduler->stop_reason) {
	case STOP_REASON_NONE:
		/* Worklet completed normally. If it requested to be rescheduled, move it
		 * to the expired queue to allow it to run again during the next scheduler
		 * period.
		 */
		if (reschedule == TRUE) {
			worklet->state |= WORKLET_RESCHEDULED_FLAG;
			if (!worklet_is_scheduled(worklet)) {
				scheduler_push_expired(worklet);
				scheduler_signal(scheduler);
			}
		}
		break;
	case STOP_REASON_QUOTA:
		/* Worklet consumed its time quota, move it to expired queue to allow it
		 * to run again during the next scheduler period.
		 */
		if (!worklet_is_scheduled(worklet)) {
			scheduler_push_expired(worklet);
			scheduler_signal(scheduler);
		}
		break;
	case STOP_REASON_PRIORITY:
		/* Worklet was requested to stop due to availability of a worklet of higher
		 * priority. Move it back to the scheduled queue if not already pending.
		 */
		if (!worklet_is_scheduled(worklet)) {
			scheduler_push_scheduled(worklet);
			scheduler_signal(scheduler);
		}
		break;
	case STOP_REASON_CANCELLED:
		/* Worklet was cancelled or deleted */
		break;
	default:
		/* Unknown reason */
		ASSERT(0);
		break;
	}

#if defined(BCM_SCHEDULER_STATS)
	worklet->s.stop_reason_count[scheduler->stop_reason]++;
#endif /* BCM_SCHEDULER_STATS */

#if defined(BCM_BUZZZ)
	BUZZZ_LVL5(HND_WORKLET_REASON, 1, scheduler->stop_reason);
#endif /* BCM_BUZZZ */

#ifdef SCHEDULER_NO_CONTEXT_SWITCH
	/* Allow context switches again */
	preempt_restore(preempt_saved);
#endif /* SCHEDULER_NO_CONTEXT_SWITCH */

exit:
	scheduler_unlock(scheduler, lock_saved);

	return available;
}

/**
 * Trigger the scheduler to check for pending worklets.
 *
 * @note Assumes caller holds scheduler lock, see @ref scheduler_lock().
 *
 * @param scheduler	Pointer to scheduler instance.
 */
static void
scheduler_signal(scheduler_t *scheduler)
{
	ASSERT(scheduler != NULL);

	/* Suppress scheduler signalling when in panic to avoid waking the scheduler thread */
	if (in_panic(scheduler->osh)) {
		return;
	}

#if defined(BCM_SCHEDULER_STATS)
	if (scheduler->s.wait_time_start == 0) {
		scheduler->s.wait_time_start = scheduler_get_time();
	}
#endif /* BCM_SCHEDULER_STATS */

#if defined(DONGLEBUILD)
	tx_event_flags_set(&scheduler->events, SCHEDULER_SIGNAL_RUN, TX_OR);
#else /* DONGLEBUILD */
	ASSERT(scheduler->signal_fn != NULL);
	(*scheduler->signal_fn)(scheduler->signal_context);
#endif /* DONGLEBUILD */
}

// #endregion

// #region External functions - worklets

/**
 * Create a worklet.
 *
 * A scheduler must have been created and associated to the specified target thread,
 * @ref scheduler_create, @ref hnd_thread_set_scheduler.
 *
 * @param worklet_fn	Pointer to worklet target function.
 * @param cbdata	Pointer to worklet target function data.
 * @param priority	Worklet priority value.
 * @param quota		Worklet time quota in microseconds.
 * @param scheduler	Pointer to scheduler instance.
 * @param id		Pointer to worklet identifier, or NULL.
 * @return		Pointer to the new worklet, or NULL on error.
 */
worklet_t*
worklet_create_internal(worklet_fn_t worklet_fn, void *cbdata, priority_t priority,
	time_us_t quota, scheduler_t *scheduler, const char *id)
{
	scheduler_lock_state_t saved;
	worklet_t *worklet;

	ASSERT(worklet_fn != NULL);
	ASSERT(scheduler != NULL);
	ASSERT(scheduler->osh != NULL);
	ASSERT_NOT_ISR(scheduler->osh);

	/* Create a new worklet */
	worklet = (worklet_t*)MALLOCZ(scheduler->osh, sizeof(worklet_t));
	if (worklet != NULL) {
		worklet->state     = WORKLET_STATE_NONE | STOP_REASON_NONE;
		worklet->scheduler = scheduler;
		worklet->fn        = worklet_fn;
		worklet->cbdata    = cbdata;
		worklet->id        = id;

#if defined(BCM_INTSTATS)
		worklet->stats = intstats_create(scheduler->osh,
			OBJ_TYPE_WORKLET, id, (void*)worklet_fn,
			scheduler_get_stats(scheduler));
#endif /* BCM_INTSTATS */

		worklet_set_priority(worklet, priority);
		worklet_set_quota(worklet, quota);

		scheduler_lock(scheduler, saved);

		worklet->next_all   = scheduler->worklets;
		scheduler->worklets = worklet;

		scheduler_unlock(scheduler, saved);
	}

	return worklet;
}

/**
 * Get the currently executing worklet.
 *
 * @param osh		Pointer to OS handle.
 * @return		Pointer to current worklet, or NULL if no worklet is executing or no
 *			scheduler is associated with the current thread (@ref scheduler_create).
 */
worklet_t*
worklet_get_current(osl_t *osh)
{
	ASSERT(osh != NULL);
	ASSERT_NOT_ISR(osh);

	return scheduler_get_current_worklet(scheduler_get_inst(osh, NULL));
}

/**
 * Check if a worklet pointer and internal state are valid.
 *
 * @param worklet	Pointer to worklet.
 * @return		TRUE if valid.
 */
bool
worklet_is_valid(worklet_t *worklet)
{
	return worklet != NULL && worklet->fn != NULL && worklet->scheduler != NULL;
}

/**
 * Check if a worklet is being executed.
 *
 * @note Performs an unlocked read of worklet state without holding the scheduler lock. The return
 *	 value is a point-in-time snapshot and subject to concurrency races unless the caller holds
 *	 the scheduler lock (see @ref scheduler_lock() or @ref scheduler_lock_for_worklet()).
 * @note Querying execution state without holding the scheduler lock is subject to race conditions.
 *	 For atomic check-and-act sequences based on worklet execution state, acquire the scheduler
 *	 lock before calling this function.
 * @note Tracking worklet execution state with external boolean flags in client structures creates
 *	 state drift and synchronization hazards.
 *
 * @param worklet	Pointer to worklet.
 * @return		TRUE if being executed.
 */
bool
worklet_is_executing(worklet_t *worklet)
{
	ASSERT(worklet_is_valid(worklet));

	return (worklet->state & WORKLET_STATE_EXECUTING) != 0;
}

/**
 * Check if a worklet is pending.
 *
 * Pending worklets are guaranteed to be executed unless cancelled or deleted beforehand.
 *
 * @note Performs an unlocked read of worklet state without holding the scheduler lock. The return
 *	 value is a momentary snapshot and subject to concurrency races unless the caller holds the
 *	 scheduler lock (see @ref scheduler_lock() or @ref scheduler_lock_for_worklet()).
 * @note Querying pending state to conditionally schedule or cancel a worklet without holding the
 *	 lock is subject to race conditions. Call @ref worklet_schedule() directly and
 *	 unconditionally, as scheduling is atomic, idempotent, and safe. For atomic check-and-act
 *	 sequences, acquire the scheduler lock (see @ref scheduler_lock() or
 *	 @ref scheduler_lock_for_worklet()).
 * @note Tracking scheduled state with external boolean flags (e.g. work_pending,
 *	 worklet_scheduled) in client structures introduces race conditions and state drift.
 *
 * @param worklet	Pointer to worklet.
 * @return		TRUE if pending.
 */
bool
worklet_is_pending(worklet_t *worklet)
{
	uint state = worklet->state;

	ASSERT(worklet_is_valid(worklet));

	state &= (WORKLET_STATE_SCHEDULED | WORKLET_STATE_CANCELLED | WORKLET_STATE_DELETED);
	return state == WORKLET_STATE_SCHEDULED;
}

/**
 * Check if a worklet is pending or being executed.
 *
 * Pending worklets are guaranteed to be executed unless cancelled or deleted beforehand.
 *
 * @note Performs an unlocked read of worklet state without holding the scheduler lock. The return
 *	 value is a momentary snapshot and subject to concurrency races unless the caller holds the
 *	 scheduler lock (see @ref scheduler_lock() or @ref scheduler_lock_for_worklet()).
 * @note Querying worklet state to conditionally schedule, cancel, or destroy a worklet without
 *	 holding the lock is subject to race conditions. For atomic check-and-act sequences,
 *	 acquire the scheduler lock (see @ref scheduler_lock() or
 *	 @ref scheduler_lock_for_worklet()).
 * @note Tracking worklet state with external boolean flags in client structures introduces race
 *	 conditions and state drift.
 *
 * @param worklet	Pointer to worklet.
 * @return		TRUE if pending or being executed.
 */
bool
worklet_is_pending_or_executing(worklet_t *worklet)
{
	uint state = worklet->state;

	ASSERT(worklet_is_valid(worklet));

	return (state & WORKLET_STATE_EXECUTING) != 0 ||
	       (state & WORKLET_STATE_MASK) == WORKLET_STATE_SCHEDULED;
}

/**
 * Get the scheduler associated to the worklet target thread.
 *
 * A worklet can only be scheduled on its associated target thread through the scheduler associated
 * to the same.
 *
 * @param worklet	Pointer to worklet.
 * @return		Pointer to associated scheduler.
 */
scheduler_t*
worklet_get_scheduler(worklet_t *worklet)
{
	ASSERT(worklet_is_valid(worklet));

	return worklet->scheduler;
}

/**
 * Get the worklet target thread.
 *
 * @param worklet	Pointer to worklet.
 * @return		Pointer to target thread.
 */
osl_ext_task_t*
worklet_get_thread(worklet_t *worklet)
{
#if defined(DONGLEBUILD)
	return worklet_get_scheduler(worklet)->thread;
#else /* DONGLEBUILD */
	return NULL;
#endif /* DONGLEBUILD */
}

/**
 * Get the worklet target function.
 *
 * @param worklet	Pointer to worklet.
 * @return		Pointer to target function.
 */
worklet_fn_t
worklet_get_fn(worklet_t *worklet)
{
	ASSERT(worklet_is_valid(worklet));

	return worklet->fn;
}

/**
 * Get the worklet target function callback data.
 *
 * @param worklet	Pointer to worklet.
 * @return		Pointer to target function callback data.
 */
void*
worklet_get_data(worklet_t *worklet)
{
	ASSERT(worklet_is_valid(worklet));

	return worklet->cbdata;
}

/**
 * Get the worklet statistics info.
 *
 * This function depends on the BCM_INTSTATS feature being enabled.
 *
 * @param worklet	Pointer to worklet.
 * @return		Statistics context, or NULL if not available.
 */
intstats_t*
worklet_get_stats(worklet_t *worklet)
{
#if defined(BCM_INTSTATS)
	return worklet != NULL ? worklet->stats : NULL;
#else
	return NULL;
#endif /* BCM_INTSTATS */
}

/**
 * Get the worklet id.
 *
 * @param worklet	Pointer to worklet.
 * @return		Id, or an empty string if not available.
 */
const char*
worklet_get_id(worklet_t *worklet)
{
	return worklet != NULL && worklet->id != NULL ? worklet->id : "";
}

/**
 * Get the identifier of the currently executing worklet.
 *
 * @note Must only be called from within the execution context of the active worklet.
 *
 * @param osh		Pointer to OS handle.
 * @return		Pointer to the worklet identifier string, or empty string.
 */
const char*
worklet_get_self_id(osl_t *osh)
{
	worklet_t *worklet = worklet_get_current(osh);

	ASSERT(worklet != NULL);

	return worklet_get_id(worklet);
}

/**
 * Get the worklet virtual time.
 *
 * Virtual time is expressed in microseconds since start of execution of the worklet, and increases
 * monotonically only when the worklet thread is active.
 *
 * @param worklet	Pointer to worklet.
 * @return		Current virtual time.
 */
time_us_t
worklet_get_virtual_time(worklet_t *worklet)
{
	time_us_t time = 0;
	scheduler_lock_state_t saved;

	ASSERT(worklet_is_valid(worklet));

	scheduler_lock(worklet->scheduler, saved);

	if (worklet->start_virt != 0) {
		time = (int)(scheduler_get_virtual_time(worklet->scheduler) - worklet->start_virt);
	}

	scheduler_unlock(worklet->scheduler, saved);

	return time;
}

/**
 * Set the priority value of a worklet.
 *
 * Effective values are clamped between 0 and SCHEDULER_PRIORITY_LOWEST. Changes take effect the
 * next time the worklet is scheduled or stopped.
 *
 * @note Must not be called while the worklet is currently in the scheduled or expired queue.
 *
 * @param worklet	Pointer to worklet.
 * @param priority	Worklet priority value.
 */
void
worklet_set_priority(worklet_t *worklet, priority_t priority)
{
	ASSERT(worklet_is_valid(worklet));
	ASSERT(!worklet_is_scheduled(worklet));

	worklet->priority = limit(priority, 0, SCHEDULER_PRIORITY_LOWEST);
}

/**
 * Set the time quota of a worklet.
 *
 * Effective values are clamped to SCHEDULER_QUOTA_MIN and SCHEDULER_QUOTA_MAX.
 * Changes take effect the next time the worklet is scheduled or stopped.
 *
 * @param worklet	Pointer to worklet.
 * @param quota		Worklet time quota in microseconds.
 */
void
worklet_set_quota(worklet_t *worklet, time_us_t quota)
{
	ASSERT(worklet_is_valid(worklet));

	worklet->quota = limit(quota, SCHEDULER_QUOTA_MIN, SCHEDULER_QUOTA_MAX);
}

/**
 * Schedule a worklet for execution (without acquiring lock).
 *
 * Guarantees the scheduler will start execution of the worklet in the future, unless cancelled
 * or deleted beforehand. The return value does not indicate success or failure (scheduling
 * always succeeds); it indicates whether the worklet was newly added to the scheduled queue
 * (TRUE) or was already pending execution (FALSE).
 *
 * @note Assumes caller holds scheduler lock, see @ref scheduler_lock().
 * @note Safe to call from interrupt context.
 *
 * @see worklet_schedule()
 *
 * @param worklet	Pointer to worklet.
 * @return		TRUE if newly scheduled, FALSE if already pending execution.
 */
bool
worklet_schedule_nolock(worklet_t *worklet)
{
	scheduler_t *scheduler;
	bool pending, was_idle = FALSE;

	ASSERT(worklet_is_valid(worklet));
	ASSERT(!worklet_is_deleted(worklet));

	scheduler = worklet->scheduler;
	ASSERT(scheduler != NULL);

	/* Ignore scheduling of pending worklets */
	pending = worklet_is_pending(worklet);
	if (pending == TRUE) {
		goto exit;
	}

	was_idle = scheduler_is_idle_internal(scheduler);
	if (was_idle) {
		/* Coming out of idle, start a new scheduler period */
		scheduler_start_period(scheduler);
	}

	/* If a new scheduler period has started since this worklet was last
	 * executed, reset its quota.
	 */
	if ((int)(scheduler->period_start - worklet->start_virt) > 0) {
		ASSERT(!worklet_is_executing(worklet));
		worklet->quota_used = 0;
	}

	/* Clear worklet cancelled flag to allow it to be executed if already scheduled */
	worklet->state &= ~WORKLET_STATE_CANCELLED;

	/* Only schedule the worklet if needed. */
	if (!worklet_is_scheduled(worklet)) {
#if defined(BCM_SCHEDULER_STATS)
		worklet->s.scheduled_real = scheduler_get_time();
#endif /* BCM_SCHEDULER_STATS */

		/* Check if the worklet still has some quota left. If not, we can push it to
		 * the expired queue immediately instead of doing so when the worklet is
		 * being executed.
		 */
		ASSERT(worklet->quota != 0);
		if (worklet->quota_used >= worklet->quota) {
			scheduler_push_expired(worklet);
#if defined(BCM_SCHEDULER_STATS)
			worklet->s.no_quota_count++;
#endif /* BCM_SCHEDULER_STATS */
			goto exit;
		}

		btrace(scheduler->osh, BTRACE_EVT_CAT_SCHEDULER, BTRACE_EVT_TYPE_WORKLET_SCHEDULE,
			btrace_get_id(worklet->fn), btrace_get_id(worklet->cbdata));

		/* Insert the worklet into the scheduled queue. */
		if (scheduler_push_scheduled(worklet)) {
			/* Worklet was inserted at the head of the scheduled queue, check
			 * if it has a higher priority than the currently executing worklet.
			 */
			if (scheduler->executing != NULL) {
				if (scheduler->executing->priority > worklet->priority) {
					/* Need to request the executing worklet to yield if
					 * not requested already for a different reason.
					 */
					if (scheduler->stop_reason == STOP_REASON_NONE) {
						scheduler->stop_reason = STOP_REASON_PRIORITY;
					}
				}
			}
		}
	}
exit:
	if (was_idle) {
		scheduler_signal(scheduler);
	}

	return pending == FALSE;
}

/**
 * Schedule a worklet for execution.
 *
 * Guarantees the scheduler will start execution of the worklet in the future, unless cancelled
 * or deleted beforehand. The return value does not indicate success or failure (scheduling
 * always succeeds); it indicates whether the worklet was newly added to the scheduled queue
 * (TRUE) or was already pending execution (FALSE).
 *
 * @note Safe to call from interrupt context.
 *
 * @see worklet_schedule_nolock()
 *
 * @param worklet	Pointer to worklet.
 * @return		TRUE if newly scheduled, FALSE if already pending execution.
 */
bool
worklet_schedule(worklet_t *worklet)
{
	scheduler_lock_state_t saved;
	bool ret;

	ASSERT(worklet_is_valid(worklet));

	scheduler_lock(worklet->scheduler, saved);
	ret = worklet_schedule_nolock(worklet);
	scheduler_unlock(worklet->scheduler, saved);

	return ret;
}

/**
 * Reschedule the currently executing worklet from within its own callback function.
 *
 * @note Must only be called from within the execution context of the active worklet.
 *
 * @param osh		Pointer to OS handle.
 */
void
worklet_reschedule(osl_t *osh)
{
	worklet_t *worklet = worklet_get_current(osh);

	ASSERT(worklet != NULL);

	worklet_schedule(worklet);
}

/**
 * Destroy a worklet and release its resources (without acquiring lock).
 *
 * Memory is freed immediately if the worklet is idle. If the worklet is currently scheduled or
 * executing, memory deallocation is deferred until the scheduler selects the worklet for
 * execution. Execution is skipped and the memory is freed at that time.
 *
 * @note Assumes caller holds scheduler lock, see @ref scheduler_lock().
 *
 * @warning Task context only (must not be called from ISR).
 * @warning If this function returns FALSE, the worklet is actively executing on another thread.
 *	 The caller must ensure that any callback data (cbdata) referenced by the worklet
 *	 remains valid and is not freed until the worklet execution finishes.
 * @warning The worklet pointer becomes invalid immediately upon calling this function, even
 *	 when destruction is deferred. The caller must not access, reschedule, or pass the
 *	 worklet pointer to any other API after calling worklet_destroy().
 *
 * @see worklet_destroy()
 *
 * @param worklet	Pointer to worklet.
 * @return		TRUE if freed immediately, FALSE if execution is in progress.
 */
bool
worklet_destroy_nolock(worklet_t *worklet)
{
	scheduler_t *scheduler;
	bool is_not_executing;

	ASSERT(worklet_is_valid(worklet));
	ASSERT_NOT_ISR(worklet->scheduler->osh);

	/* Need to store a copy since we may be freeing the worklet storage */
	scheduler = worklet->scheduler;

	is_not_executing = !worklet_is_executing(worklet);

	if (!worklet_is_deleted(worklet)) {
		if (is_not_executing && !worklet_is_scheduled(worklet)) {
			/* Worklet is not in use, delete immediately */
			worklet_free_internal(worklet);
		} else {
			/* Worklet is in use, mark for deletion */
			worklet->state |= WORKLET_STATE_DELETED;

			/* Reschedule the worklet to force deletion the next time it is
			 * selected for execution.
			 */
			if (!worklet_is_scheduled(worklet)) {
				if (scheduler_push_scheduled(worklet)) {
					scheduler_signal(scheduler);
				}
			}
		}
	}

	return is_not_executing;
}

/**
 * Destroy a worklet and release its resources.
 *
 * Memory is freed immediately if the worklet is idle. If the worklet is currently scheduled or
 * executing, memory deallocation is deferred until the scheduler selects the worklet for
 * execution. Execution is skipped and the memory is freed at that time.
 *
 * @warning Task context only (must not be called from ISR).
 * @warning If this function returns FALSE, the worklet is actively executing on another thread.
 *	 The caller must ensure that any callback data (cbdata) referenced by the worklet
 *	 remains valid and is not freed until the worklet execution finishes.
 * @warning The worklet pointer becomes invalid immediately upon calling this function, even
 *	 when destruction is deferred. The caller must not access, reschedule, or pass the
 *	 worklet pointer to any other API after calling worklet_destroy().
 *
 * @see worklet_destroy_nolock()
 *
 * @param worklet	Pointer to worklet.
 * @return		TRUE if freed immediately, FALSE if execution is in progress.
 */
bool
worklet_destroy(worklet_t *worklet)
{
	scheduler_lock_state_t saved;
	scheduler_t *scheduler;
	bool is_not_executing;

	ASSERT(worklet_is_valid(worklet));
	ASSERT_NOT_ISR(worklet->scheduler->osh);

	/* Need to store a copy since we may be freeing the worklet storage */
	scheduler = worklet->scheduler;

	scheduler_lock(scheduler, saved);
	is_not_executing = worklet_destroy_nolock(worklet);
	scheduler_unlock(scheduler, saved);

	return is_not_executing;
}

/**
 * Cancel worklet execution.
 *
 * The worklet will be unscheduled if it is in scheduled state at the time of the request. If the
 * worklet is executing at the time of the request, it will be requested to stop.
 *
 * @note Safe to call from interrupt context.
 *
 * @param worklet	Pointer to worklet.
 * @return		FALSE if the worklet was being executed at the time of the call.
 */
bool
worklet_cancel(worklet_t *worklet)
{
	scheduler_lock_state_t saved;
	bool is_executing;

	ASSERT(worklet_is_valid(worklet));

	scheduler_lock(worklet->scheduler, saved);

	is_executing = worklet_is_executing(worklet);

	/* Mark the worklet for cancellation */
	if (is_executing || worklet_is_scheduled(worklet)) {

		btrace(worklet->scheduler->osh, BTRACE_EVT_CAT_SCHEDULER,
			BTRACE_EVT_TYPE_WORKLET_CANCEL, btrace_get_id(worklet->fn),
			btrace_get_id(worklet->cbdata));

		worklet->state |= WORKLET_STATE_CANCELLED;
#if defined(BCM_SCHEDULER_STATS)
		worklet->s.cancelled_count++;
#endif /* BCM_SCHEDULER_STATS */
	}

	scheduler_unlock(worklet->scheduler, saved);

	return is_executing == FALSE;
}

/**
 * Check whether the currently executing worklet should stop.
 *
 * @note Must only be called from within the execution context of the active worklet.
 *
 * @param osh		Pointer to OS handle.
 * @param reason	Pointer to location to store the reason for the stop, can be NULL.
 * @return		TRUE if the currently executing worklet should stop.
 */
bool
worklet_should_stop(osl_t *osh, stop_reason_t *reason)
{
	scheduler_lock_state_t saved;
	scheduler_t *scheduler;
	worklet_t *worklet;
	uint32 quota_used;
	bool stop;
	time_us_t now;

	ASSERT(osh != NULL);
	ASSERT_NOT_ISR(osh);

#if defined(DONGLEBUILD)
	/* Allow higher priority threads to run */
	osl_ext_task_yield();
#endif /* DONGLEBUILD */

	worklet = worklet_get_current(osh);
	ASSERT(worklet != NULL);

	scheduler = worklet->scheduler;
	ASSERT(scheduler != NULL);

	scheduler_lock(scheduler, saved);

	ASSERT(worklet_is_executing(worklet));

	now = scheduler_get_virtual_time(scheduler);

#if defined(BCM_SCHEDULER_STATS)
	if (worklet->s.busy_start_virt != 0) {
		time_us_t busy = now - worklet->s.busy_start_virt;
		intstats_value_update(&worklet->s.busy_duration, busy);
		update_busy_time(scheduler, worklet, busy);
	}
	worklet->s.busy_start_virt = now;
#endif /* BCM_SCHEDULER_STATS */

	if (scheduler->stop_reason == STOP_REASON_NONE) {
		/* Check if cancelled or deleted */
		if (worklet->state & (WORKLET_STATE_CANCELLED | WORKLET_STATE_DELETED)) {
			scheduler->stop_reason = STOP_REASON_CANCELLED;
		} else {
			/* Handle special case where we are the only worklet executing */
			if (scheduler->scheduled_queue->head != NULL ||
				scheduler->expired_queue->head != NULL)
			{
				/* Check used quota */
				quota_used = (uint32)(now - worklet->start_virt);
				if (quota_used + worklet->quota_used >= worklet->quota) {
					/* Quota exceeded */
					scheduler->stop_reason = STOP_REASON_QUOTA;
				}
			}
		}
	}

	if (reason != NULL) {
		*reason = scheduler->stop_reason;
	}

	stop = (scheduler->stop_reason != STOP_REASON_NONE);

	btrace(scheduler->osh, BTRACE_EVT_CAT_SCHEDULER_EXT, BTRACE_EVT_TYPE_WORKLET_QUERY_STOP,
		btrace_get_id(worklet->fn), worklet->quota_used,
		(uint32)(now - worklet->start_virt),
		scheduler->period_count, scheduler->stop_reason);

	scheduler_unlock(scheduler, saved);

	return stop;
}

/**
 * Get the reason the currently executing worklet was stopped during the previous execution.
 *
 * @note Must only be called from within the execution context of the active worklet.
 *
 * @param osh		Pointer to OS handle.
 * @return		Stop reason.
 */
stop_reason_t
worklet_get_stop_reason(osl_t *osh)
{
	worklet_t *worklet = worklet_get_current(osh);

	ASSERT(worklet != NULL);

	return (worklet->state & STOP_REASON_MASK) >> STOP_REASON_SHIFT;
}

/**
 * Query if the currently executing worklet was rescheduled by request during previous execution.
 *
 * @note Must only be called from within the execution context of the active worklet.
 * @note Result is only valid if worklet completed normally (@ref worklet_get_stop_reason).
 *
 * @param osh		Pointer to OS handle.
 * @return		TRUE if worklet requested rescheduling.
 */
bool
worklet_was_rescheduled(osl_t *osh)
{
	worklet_t *worklet = worklet_get_current(osh);

	ASSERT(worklet != NULL);

	return (worklet->state & WORKLET_RESCHEDULED_FLAG) != 0;
}

/**
 * Get the current worklet user state.
 *
 * @note Must only be called from within the execution context of the active worklet.
 *
 * @param osh		Pointer to OS handle.
 * @return		Pointer to user state.
 */
void*
worklet_get_user_state(osl_t *osh)
{
	worklet_t *worklet = worklet_get_current(osh);

	ASSERT(worklet != NULL);

	return worklet->user_state;
}

/**
 * Set the current worklet user state.
 *
 * @param worklet	Pointer to worklet.
 * @param state		Pointer to new user state.
 * @return		Pointer to previous user state.
 */
void*
worklet_set_user_state_ex(worklet_t *worklet, void* state)
{
	void* previous;

	ASSERT(worklet != NULL);

	previous = worklet->user_state;
	worklet->user_state = state;
	return previous;
}

/**
 * Set the current worklet user state.
 *
 * @note Must only be called from within the execution context of the active worklet.
 *
 * @param osh		Pointer to OS handle.
 * @param state		Pointer to new user state.
 * @return		Pointer to previous user state.
 */
void*
worklet_set_user_state(osl_t *osh, void* state)
{
	return worklet_set_user_state_ex(worklet_get_current(osh), state);
}

// #endregion

// #region External functions - scheduler

/**
 * Create a scheduler instance and associate it to a thread.
 *
 * @param osh			Pointer to OS handle.
 * @param thread		Pointer to scheduler target thread. Can be NULL to use the
 *				current thread as the target. (FD)
 * @param signal_fn		Callback function for signalling that scheduler should run. (NIC)
 * @param signal_context	Pointer to callback function context. (NIC)
 * @param id			Pointer to scheduler identifier, or NULL.
 * @return			Scheduler handle, or NULL on error.
 */
scheduler_t*
BCMATTACHFN(scheduler_create_internal)(osl_t *osh, osl_ext_task_t *thread,
	signal_fn_t signal_fn, void *signal_context, const char *id)
{
	scheduler_t *scheduler;

	ASSERT(osh != NULL);
	ASSERT_NOT_ISR(osh);

#if !defined(DONGLEBUILD)
	ASSERT(signal_fn != NULL && signal_context != NULL);
	ASSERT(scheduler_get_inst(osh, NULL) == NULL);	/* Only one instance allowed */
#endif /* !DONGLEBUILD */

#if defined(DONGLEBUILD)
	/* Use the current thread as the target thread if none is specified */
	if (thread == NULL) {
		thread = osl_ext_task_current();
		ASSERT(thread != NULL);
	}
#endif /* DONGLEBUILD */

	/* Create a new scheduler */
	scheduler = (scheduler_t*)MALLOCZ(osh, sizeof(scheduler_t));
	if (scheduler != NULL) {
		scheduler->osh    = osh;
#if defined(DONGLEBUILD)
		scheduler->thread = thread;
		tx_event_flags_create(&scheduler->events, NULL);
#else /* DONGLEBUILD */
		scheduler->yield_interval_us = SCHEDULER_YIELD_INTERVAL_US;
		scheduler->signal_fn         = signal_fn;
		scheduler->signal_context    = signal_context;
		spin_lock_init(&scheduler->lock);
#endif /* DONGLEBUILD */
#if defined(BCM_SCHEDULER_STATS)
		scheduler->busy_warn_threshold = BCM_SCHEDULER_BUSY_WARN_THRESHOLD_US;
#endif /* BCM_SCHEDULER_STATS */

#if defined(DONGLEBUILD)
		/* Store handle in thread context */
		hnd_thread_set_scheduler(thread, (void*)scheduler);
#else /* DONGLEBUILD */
		/* Store handle in per-driver storage */
		globals(osh)->scheduler_instance = scheduler;
#endif /* DONGLEBUILD */

		/* Setup queues */
		scheduler->scheduled_queue = &scheduler->queues[0];
		scheduler->expired_queue   = &scheduler->queues[1];

#if defined(BCM_SCHEDULER_CMDS)
		bcm_cmd_add_handler(osh, "scheduler", scheduler_cmd, osh);
#endif /* BCM_SCHEDULER_CMDS */

		/* Start virtual time */
		scheduler_preempt_end(scheduler);
	}

	ASSERT(scheduler != NULL);
	return scheduler;
}

/**
 * Destroy a scheduler instance.
 *
 * @warning Task context only (must not be called from ISR).
 *
 * @param scheduler	Pointer to scheduler instance.
 */
void
scheduler_destroy(scheduler_t *scheduler)
{
#if !defined(DONGLEBUILD)
	scheduler_lock_state_t saved;
	worklet_t *worklet;

	if (scheduler != NULL) {
		ASSERT_NOT_ISR(scheduler->osh);

		scheduler_lock(scheduler, saved);

#if defined(BCM_SCHEDULER_STATS)
		printf(SCHED_PREFIX " max_delay was %uus (%u/%u)\n",
		    MAX(intstats_value_max(&scheduler->s.wait_time), scheduler->s.max_busy_time),
		    intstats_value_max(&scheduler->s.wait_time), scheduler->s.max_busy_time);
#endif /* BCM_SCHEDULER_STATS */

		/* Free all worklets */
		while (scheduler->worklets != NULL) {
			worklet             = scheduler->worklets;
			scheduler->worklets = worklet->next_all;

			worklet->state = WORKLET_STATE_NONE;
			worklet_free_internal(worklet);
		}

		/* Clear handle in per-driver storage */
		globals(scheduler->osh)->scheduler_instance = NULL;

		scheduler_unlock(scheduler, saved);

		/* Free scheduler */
		MFREE(scheduler->osh, scheduler, sizeof(scheduler_t));
	}
#endif /* DONGLEBUILD */
}

/**
 * Get the scheduler instance associated to a thread.
 *
 * @param osh		Pointer to OS handle. This value is only used in NIC driver model.
 * @param thread	Pointer to scheduler thread, or NULL to get scheduler associated to
 *			the current thread.
 * @return		Pointer to scheduler, or NULL if no scheduler is associated with the
 *			current thread (@ref scheduler_create).
 */
scheduler_t*
scheduler_get_inst(osl_t *osh, osl_ext_task_t *thread)
{
#if defined(DONGLEBUILD)
	return (scheduler_t*)hnd_thread_get_scheduler(thread);
#else /* DONGLEBUILD */
/* Get handle from per-driver storage */
	return globals(osh)->scheduler_instance;
#endif /* DONGLEBUILD */
}

/**
 * Get the currently executing worklet.
 *
 * @param scheduler	Pointer to scheduler instance.
 * @return		Pointer to current worklet, or NULL if no worklet is executing.
 */
worklet_t*
scheduler_get_current_worklet(scheduler_t *scheduler)
{
	ASSERT(scheduler != NULL);

	return scheduler->executing;
}

/**
 * Get the scheduler statistics.
 *
 * @param scheduler	Pointer to scheduler instance.
 * @return		Pointer to scheduler statistics, or NULL if not supported.
 */
intstats_t*
scheduler_get_stats(scheduler_t *scheduler)
{
	ASSERT(scheduler != NULL);

#if defined(BCM_INTSTATS)
#if defined(DONGLEBUILD)
	return scheduler->thread->stats;
#else
	return globals(scheduler->osh)->scheduler_stats;
#endif /* DONGLEBUILD */
#else /* BCM_INTSTATS */
	return NULL;
#endif /* BCM_INTSTATS */
}

/**
 * Query whether the scheduler is currently idle.
 *
 * Idle means no worklets are scheduled and no worklet is being executed.
 *
 * @note The returned value is a point-in-time snapshot captured under the scheduler lock.
 *	 Scheduler state may transition to non-idle immediately after this function returns due to
 *	 asynchronous ISR or concurrent thread activity.
 * @note Callers requiring sustained idle state during an operation must acquire and hold the
 *	 scheduler lock (see @ref scheduler_lock()).
 *
 * @see scheduler_is_idle_internal()
 *
 * @param scheduler	Pointer to scheduler instance.
 * @return		TRUE if scheduler is idle.
 */
bool
scheduler_is_idle(scheduler_t *scheduler)
{
	scheduler_lock_state_t saved;
	bool idle;

	ASSERT(scheduler != NULL);

	scheduler_lock(scheduler, saved);

	idle = scheduler_is_idle_internal(scheduler);

	scheduler_unlock(scheduler, saved);

	return idle;
}

/**
 * Acquire the scheduler lock (internal).
 *
 * @see scheduler_lock()
 *
 * @param scheduler	Pointer to scheduler instance.
 * @param state		Pointer to lock state storage.
 */
void
scheduler_lock_internal(scheduler_t *scheduler, scheduler_lock_state_t *state)
{
	ASSERT(scheduler != NULL);
	ASSERT(state != NULL);

#if !defined(DONGLEBUILD)
	spin_lock_irqsave(&scheduler->lock, *state);
#else /* !DONGLEBUILD */
	int_lock(scheduler->osh, *state);
#endif /* !DONGLEBUILD */
}

/**
 * Release the scheduler lock (internal).
 *
 * @see scheduler_unlock()
 *
 * @param scheduler	Pointer to scheduler instance.
 * @param state		Pointer to lock state storage.
 */
void
scheduler_unlock_internal(scheduler_t *scheduler, scheduler_lock_state_t *state)
{
	ASSERT(scheduler != NULL);
	ASSERT(state != NULL);

#if !defined(DONGLEBUILD)
	spin_unlock_irqrestore(&scheduler->lock, *state);
#else /* !DONGLEBUILD */
	int_unlock(scheduler->osh, *state);
#endif /* !DONGLEBUILD */
}

#if defined(DONGLEBUILD)

/**
 * Start executing worklets for the current thread using the associated scheduler. This function
 * never returns.
 *
 * @note This function is used exclusively on dongle platforms (DONGLEBUILD).
 *
 * @param scheduler	Pointer to scheduler instance.
 */
void
scheduler_run(scheduler_t *scheduler)
{
	event_flags_t events;
	time_us_t runtime_start UNUSED_VAR;

	ASSERT(scheduler != NULL);
	ASSERT_NOT_ISR(scheduler->osh);

	scheduler_start_period(scheduler);
	scheduler_signal(scheduler);

	/* Execute all available worklets */
	while (1) {

#if defined(ATE_BUILD)
		wl_ate_cmd_proc();
#endif /* ATE_BUILD */

		tx_event_flags_get(&scheduler->events, SCHEDULER_SIGNAL_RUN,
			TX_OR_CLEAR, &events, TX_WAIT_FOREVER);

		if (!scheduler_is_idle(scheduler)) {
#if defined(BCM_SCHEDULER_STATS)
			runtime_start = scheduler_get_time();
#endif /* BCM_SCHEDULER_STATS */

			while (scheduler_execute_next_worklet(scheduler)) {
				/* Allow higher priority threads to run */
				osl_ext_task_yield();
			}

#if defined(BCM_SCHEDULER_STATS)
			intstats_value_update(&scheduler->s.run_time,
				scheduler_get_time() - runtime_start);
#endif /* BCM_SCHEDULER_STATS */
		}
	}
}

/**
 * Handle a thread switch notification.
 *
 * @param current	Pointer to thread being preempted.
 * @param next		Pointer to thread being activated.
 */
void
scheduler_notify_thread(osl_ext_task_t *current, osl_ext_task_t *next)
{
	if (current != NULL) {
		scheduler_preempt_start(current->scheduler);
	}

	ASSERT(next != NULL);
	scheduler_preempt_end(next->scheduler);
}

/**
 * Handle the start of a thread interruption notification.
 *
 * @param current	Pointer to thread being preempted.
 */
void
scheduler_notify_isr_enter(osl_ext_task_t *current)
{
	if (current != NULL) {
		scheduler_preempt_start(current->scheduler);
	}
}

/**
 * Handle the end of a thread interruption notification.
 *
 * @param next		Pointer to thread being activated.
 */
void
scheduler_notify_isr_exit(osl_ext_task_t *next)
{
	if (next != NULL) {
		scheduler_preempt_end(next->scheduler);
	}
}

#else /* DONGLEBUILD */

/**
 * Execute all currently scheduled worklets or until the yield interval has elapsed.
 *
 * @note This function is used exclusively on NIC platforms.
 *
 * @param scheduler	Pointer to scheduler instance.
 * @return		TRUE if more worklets are scheduled for execution. Caller should call
 *			this function again to execute the next batch of worklets.
 */
bool
scheduler_run_available(scheduler_t *scheduler)
{
	time_us_t runtime_start;
	bool idle;

	ASSERT(scheduler != NULL);
	ASSERT_NOT_ISR(scheduler->osh);

	/* Suppress worklet execution when in panic */
	if (in_panic(scheduler->osh)) {
		return FALSE;
	}

	runtime_start = scheduler_get_time();

#if defined(BCM_SCHEDULER_STATS)
	if (scheduler->s.wait_time_start != 0) {
		intstats_value_update(&scheduler->s.wait_time,
			runtime_start - scheduler->s.wait_time_start);
	}
#endif /* BCM_SCHEDULER_STATS */

	/* Execute available worklets until we exhaust our time interval or the queue is empty.
	 *
	 * @note Even with interval-based batching, a single worklet execution that overruns the
	 * interval will still determine the effective yield point. This is by design for now;
	 * the yield_interval only bounds time *between* worklet executions, not the execution
	 * time of an individual worklet.
	 */
	do {
		if (scheduler_execute_next_worklet(scheduler) == FALSE) {
			break;
		}
	} while ((scheduler_get_time() - runtime_start) < scheduler->yield_interval_us);

	idle = scheduler_is_idle(scheduler);

#if defined(BCM_SCHEDULER_STATS)
	intstats_value_update(&scheduler->s.run_time, scheduler_get_time() - runtime_start);
	scheduler->s.wait_time_start = idle ? 0 : scheduler_get_time();
#endif /* BCM_SCHEDULER_STATS */

	return idle == FALSE;
}

#endif /* DONGLEBUILD */

// #endregion
