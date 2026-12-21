/** \file bcm_scheduler_s3.h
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
 * $Id: bcm_scheduler_s3.h 878689 2026-09-08 18:05:57Z $
 */

#ifndef	_bcm_scheduler_s3_h_
#define	_bcm_scheduler_s3_h_

#include <typedefs.h>
#include <osl_ext.h>
#include <bcm_intstats.h>

#define SCHEDULER_PRIORITY_HIGHEST		0	/* Highest allowed priority value */
#define SCHEDULER_PRIORITY_LOWEST		3	/* Lowest allowed priority value */
#define SCHEDULER_QUOTA_MIN			1	/* Minimum quota in microseconds */
#define SCHEDULER_QUOTA_MAX			65535	/* Maximum quota in microseconds */

#define SCHEDULER_DEFAULT_PRIORITY		2
#define SCHEDULER_DEFAULT_QUOTA			SCHEDULER_QUOTA_MAX

#define SCHEDULER_DEFAULT_TIMER_PRIORITY	SCHEDULER_DEFAULT_PRIORITY
#define SCHEDULER_DEFAULT_TIMER_QUOTA		SCHEDULER_DEFAULT_QUOTA

#define SCHEDULER_DEFAULT_INT_PRIORITY		SCHEDULER_DEFAULT_PRIORITY
#define SCHEDULER_DEFAULT_INT_QUOTA		SCHEDULER_DEFAULT_QUOTA

/**
 * Unofficial priority guidelines:
 *
 * 0 - HIGHEST - fatal errors: MLO FAULT, PWMWD
 * 1           - time-critical tasks: TAF scheduler
 * 2           - normal tasks: everything else (default value)
 * 3 - LOWEST  - best-effort tasks: watchdogs, maintenance
 *
 * Worklet priorities can be displayed with 'wl cmd scheduler status all page:1'.
 */

typedef uint8 priority_t;
typedef uint16 quota_t;

typedef struct scheduler scheduler_t;
typedef struct worklet worklet_t;

typedef bool (*worklet_fn_t)(void *cbdata);		/* Worklet function */
typedef void (*signal_fn_t)(void *context);		/* Scheduler run request function */

/* Worklet stop reasons */
typedef enum {
	STOP_REASON_NONE			= 0,	/* Normal completion of worklet */
	STOP_REASON_QUOTA			= 1,	/* Quota exceeded */
	STOP_REASON_PRIORITY			= 2,	/* Higher priority worklet available */
	STOP_REASON_CANCELLED			= 3,	/* Cancelled through API */
	STOP_REASON_LAST
} stop_reason_t;

/* Scheduler creation and destruction */
#if defined(DONGLEBUILD)
#define scheduler_create(osh, thread)								\
	scheduler_create_internal((osh), (thread), NULL, NULL, OBJECT_ID(thread))
#else /* DONGLEBUILD */
#define scheduler_create(osh, signal_fn, signal_context)					\
	scheduler_create_internal((osh), NULL, (signal_fn), (signal_context), OBJECT_ID(thread))
#endif /* DONGLEBUILD */

scheduler_t*	scheduler_create_internal(osl_t *osh, osl_ext_task_t *thread,
	/* */		signal_fn_t signal_fn, void *signal_context, const char *id);
void		scheduler_destroy(scheduler_t *scheduler);
void		scheduler_run(scheduler_t *scheduler);
bool		scheduler_run_available(scheduler_t *scheduler);

/* Worklet creation and destruction */
#define worklet_create(osh, worklet_fn, cbdata)							\
	worklet_create_internal((worklet_fn), (cbdata),	SCHEDULER_DEFAULT_PRIORITY,		\
		SCHEDULER_DEFAULT_QUOTA, scheduler_get_inst(osh, NULL), OBJECT_ID(worklet_fn))
#define	worklet_create_ex(worklet_fn, cbdata, priority, quota, scheduler)			\
	worklet_create_internal((worklet_fn), (cbdata), (priority), (quota),			\
		(scheduler), OBJECT_ID(worklet_fn))

worklet_t*	worklet_create_internal(worklet_fn_t worklet_fn, void *cbdata,
	/* */		priority_t priority, time_us_t quota,
	/* */		scheduler_t *scheduler, const char *id);
bool		worklet_destroy(worklet_t *worklet);
bool		worklet_destroy_nolock(worklet_t *worklet);

/* Worklet configuration */
void		worklet_set_priority(worklet_t *worklet, priority_t priority);
void		worklet_set_quota(worklet_t *worklet, time_us_t quota);

/* Worklet scheduling */
bool		worklet_schedule(worklet_t *worklet);
bool		worklet_schedule_nolock(worklet_t *worklet);
void		worklet_reschedule(osl_t *osh);
bool		worklet_cancel(worklet_t *worklet);

/* Worklet accessors */
scheduler_t*	worklet_get_scheduler(worklet_t *worklet);
osl_ext_task_t* worklet_get_thread(worklet_t *worklet);
worklet_fn_t	worklet_get_fn(worklet_t *worklet);
void*		worklet_get_data(worklet_t *worklet);
intstats_t*	worklet_get_stats(worklet_t *worklet);
const char*	worklet_get_id(worklet_t *worklet);
const char*	worklet_get_self_id(osl_t *osh);
time_us_t	worklet_get_virtual_time(worklet_t *worklet);

/* Worklet helper functions */
worklet_t*	worklet_get_current(osl_t *osh);
bool		worklet_is_valid(worklet_t *worklet);
bool		worklet_is_executing(worklet_t *worklet);
bool		worklet_is_pending(worklet_t *worklet);
bool		worklet_is_pending_or_executing(worklet_t *worklet);
bool		worklet_should_stop(osl_t *osh, stop_reason_t *reason)
	/* */		__attribute__ ((warn_unused_result));
stop_reason_t	worklet_get_stop_reason(osl_t *osh);
bool		worklet_was_rescheduled(osl_t *osh);
void*		worklet_get_user_state(osl_t *osh);
void*		worklet_set_user_state(osl_t *osh, void* state);
void*		worklet_set_user_state_ex(worklet_t *worklet, void* state);

/* Scheduler helper functions */
scheduler_t*	scheduler_get_inst(osl_t *osh, osl_ext_task_t *thread);
intstats_t*	scheduler_get_stats(scheduler_t *scheduler);
worklet_t*	scheduler_get_current_worklet(scheduler_t *scheduler);
bool		scheduler_is_idle(scheduler_t *scheduler);

/* Locking */
#if !defined(DONGLEBUILD)
typedef unsigned long		scheduler_lock_state_t;
#else /* !DONGLEBUILD */
typedef int_lock_state_t	scheduler_lock_state_t;
#endif /* !DONGLEBUILD */

#define scheduler_lock(scheduler, state)							\
	scheduler_lock_internal((scheduler), &(state))
#define scheduler_unlock(scheduler, state)							\
	scheduler_unlock_internal((scheduler), &(state))

#define scheduler_lock_for_worklet(worklet, state)						\
	scheduler_lock(worklet_get_scheduler(worklet), (state))
#define scheduler_unlock_for_worklet(worklet, state)						\
	scheduler_unlock(worklet_get_scheduler(worklet), (state))

void	scheduler_lock_internal(scheduler_t *scheduler, scheduler_lock_state_t *state);
void	scheduler_unlock_internal(scheduler_t *scheduler, scheduler_lock_state_t *state);

#if defined(DONGLEBUILD)
/* OS synchronization */
void scheduler_notify_thread(osl_ext_task_t *current, osl_ext_task_t *next);
void scheduler_notify_isr_enter(osl_ext_task_t *current);
void scheduler_notify_isr_exit(osl_ext_task_t *next);
#endif /* DONGLEBUILD */

#endif	/* _bcm_scheduler_s3_h_ */
