/** \file bcm_timers.h
 *
 * Common timer services.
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
 * $Id: bcm_timers.h 827142 2023-07-05 11:02:51Z $
 */

#ifndef _bcm_timers_h_
#define _bcm_timers_h_

#include <typedefs.h>
#include <bcm_scheduler_s3.h>

typedef struct timer bcm_timer_t;
typedef struct timer_instance timer_instance_t;

/* Timer callback function */
typedef void (*timer_fn_t)(bcm_timer_t *timer);

/* Priority for invoking timer callback function */
#define TIMER_PRIORITY_HIGHEST		SCHEDULER_PRIORITY_HIGHEST
#define TIMER_PRIORITY_LOWEST		SCHEDULER_PRIORITY_LOWEST
#define TIMER_PRIORITY_DEFAULT		SCHEDULER_DEFAULT_TIMER_PRIORITY

/* Timer mode flags */
typedef enum
{
	TIMER_MODE_NONE		= 0x00,		/* Default mode */
	TIMER_MODE_HIGH_RES	= 0x01		/* High resolution mode */
} timer_mode_t;

/* Time sources */
typedef enum
{
	TIME_SOURCE_SYS		= 0,		/* System uptime */
	TIME_SOURCE_DRT		= 1,		/* Default resolution timer */
	TIME_SOURCE_HRT		= 2		/* High resolution timer */
} time_source_t;

/* Timer state
 *
 * Timers have two separate states associated to them:
 *   - Timer state (active, inactive) refers to the state of the timer itself, where 'active'
 *     means the timer will expire at some time in the future. When expiring, the timer worklet for
 *     executing the timer callback function is scheduled for execution.
 *   - Timer worklet state (pending, executing) refers to the state of the worklet for executing
 *     the timer callback function, where 'pending' means the worklet is scheduled for execution,
 *     and 'executing' means the worklet is currently executing.
*/
typedef enum
{
	TIMER_STATE_IDLE	= 0x00,		/* Timer not active, no worklet pending/executing */
	TIMER_STATE_ACTIVE	= 0x01,		/* Timer is active (running) */
	TIMER_STATE_PENDING	= 0x10,		/* Timer worklet is pending (scheduled) */
	TIMER_STATE_EXECUTING	= 0x20,		/* Timer worklet is executing */
	TIMER_STATE_INVALID     = 0x80		/* Timer is destroyed or invalid */
} timer_state_t;

/* Timer services initialization */
bool		  timer_module_init(osl_t *osh);
void		  timer_module_deinit(osl_t *osh);
timer_instance_t* timer_get_inst(osl_t *osh);
void		  timer_module_control(osl_t *osh, bool enable);
time64_us_t	  timer_module_get_time(time_source_t source);

#if !defined(DONGLEBUILD)
/* NIC HRT timer support */
typedef	void (*set_timeout_fn_t)(void *cbdata, time_us_t timeout);
void timer_module_set_hrt_callback(osl_t *osh, set_timeout_fn_t set_timeout, void *context);
void timer_module_hrt_timeout_isr(osl_t *osh);
void timer_module_hrt_restart(osl_t *osh);
#endif /* !DONGLEBUILD */

/* Helper for creating a default resolution timer (DRT) without specifying advanced options */
#define timer_create(osh, fn, context)								\
	timer_create_internal((osh), (fn), (context),						\
	TIMER_PRIORITY_DEFAULT, TIMER_MODE_NONE, NULL, OBJECT_ID(fn))

/* Helper for creating a high resolution timer (HRT) without specifying advanced options */
#define timer_create_hrt(osh, fn, context)							\
	timer_create_internal((osh), (fn), (context),						\
	TIMER_PRIORITY_DEFAULT, TIMER_MODE_HIGH_RES, NULL, OBJECT_ID(fn))

/* Helper for creating a timer, specifying advanced options */
#define timer_create_ex(osh, fn, context, priority, mode, thread)				\
	timer_create_internal((osh), (fn), (context), (priority), (mode), (thread), OBJECT_ID(fn))

/* Helper for starting a timer, with timeout specified in milliseconds */
#define timer_start_ms(timer, timeout_ms, periodic)						\
	timer_start((timer), (timeout_ms) * 1000U, (periodic))

/* Helper for starting a timer, with timeout specified in microseconds */
#define timer_start_us(timer, timeout_us, periodic)						\
	timer_start((timer), (timeout_us), (periodic))

/* Timer functions */
bcm_timer_t* timer_create_internal(osl_t *osh, timer_fn_t fn, void *context, priority_t priority,
	timer_mode_t mode, osl_ext_task_t *thread, const char *id);
void	timer_destroy(bcm_timer_t *timer);
bool	timer_start(bcm_timer_t *timer, time_us_t timeout, bool periodic);
bool	timer_stop(bcm_timer_t *timer);

/* Timer accessors */
const char*   timer_get_id(bcm_timer_t *timer);
void*	      timer_get_context(bcm_timer_t *timer);
time_us_t     timer_get_timeout(bcm_timer_t *timer);
bool	      timer_is_active(bcm_timer_t *timer);
bool	      timer_is_periodic(bcm_timer_t *timer);
intstats_t*   timer_get_stats(bcm_timer_t *timer);
timer_state_t timer_get_state(bcm_timer_t *timer);

#endif /* _bcm_timers_h_ */
