/*
 * Threadx OS Support Extension Layer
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
 * $Id: threadx_osl_ext.h 878689 2026-09-08 18:05:57Z $
 */

#ifndef _threadx_osl_ext_h_
#define _threadx_osl_ext_h_

#ifdef __cplusplus
extern "C" {
#endif

#include <tx_api.h>
#include <typedefs.h>

/**
 * Internal locking.
 *
 * Usage:
 *   int_lock_state_t saved;
 *   int_lock(osh, saved);
 *   ...critical section...
 *   int_unlock(osh, saved);
 */

typedef struct {
	UINT		posture;	/* Interrupt lockout posture */
	UINT		threshold;	/* Preempt threshold */
	TX_THREAD	*thread;	/* Thread pointer, or NULL for interrupt context */
} osl_ext_int_lock_state_t;

void osl_ext_int_lock(osl_ext_int_lock_state_t *state);
void osl_ext_int_unlock(osl_ext_int_lock_state_t *state);
bool osl_ext_int_is_locked(void);

typedef osl_ext_int_lock_state_t	int_lock_state_t;
#define int_lock(osh, state)		({ BCM_REFERENCE(osh); osl_ext_int_lock(&(state)); })
#define int_unlock(osh, state)		({ BCM_REFERENCE(osh); osl_ext_int_unlock(&(state)); })
#define int_is_locked(osh)		({ BCM_REFERENCE(osh); osl_ext_int_is_locked(); })

/**
 * Preemption control.
 *
 * Usage:
 *
 *   preempt_state_t saved;
 *   preempt_disable(saved);
 *   ...critical section...
 *   preempt_restore(saved);
 */

typedef UINT osl_ext_preempt_state_t;
osl_ext_preempt_state_t osl_ext_preempt_disable(void);
void osl_ext_preempt_restore(osl_ext_preempt_state_t state);

typedef osl_ext_preempt_state_t		preempt_state_t;
#define preempt_disable(state)		(state) = osl_ext_preempt_disable()
#define preempt_restore(state)		osl_ext_preempt_restore(state)

/**
 * Critical sections.
 *
 * Protection of critical sections is done through an @see osl_ext_lock_t instance and the
 * osl_ext_lock_* API. The locking mechanism used depends on system setup:
 *
 * - In multiprocessor environments (OSL_CONFIG_SMP defined), critical sections are protected
 *   using ThreadX mutexes.
 * - In uniprocessor/multithreaded environments, critical sections are protected by
 *   controlling ThreadX preemption directly, which is faster than using mutexes.
 * - On uniprocessor/singlethreaded environments, even though no locking is required the same
 *   approach as for uniprocessor/multithreaded environments is used because of the low overhead
 *   of ThreadX preemption control.
 *
 * Locks may only be created and manipulated outside interrupt context.
 *
 * @see osl_ext_lock_create
 * @see osl_ext_lock_acquire
 * @see osl_ext_lock_release
 */
#if defined(OSL_CONFIG_SMP)
typedef TX_MUTEX osl_ext_lock_t;			/* Multiprocessor system */
#else
typedef osl_ext_preempt_state_t osl_ext_lock_t;		/* Uniprocessor system */
#endif /* OSL_CONFIG_SMP */

#define THREAD_CPUUTIL(t)		((t) ? ((TX_THREAD*)(t))->cpuutil : NULL)
#define CURRENT_THREAD_CPUUTIL		THREAD_CPUUTIL(osl_ext_task_current())

/* Tick conversion */
#define OSL_MSEC_TO_TICKS(msec)		((msec) * 1000)
#define OSL_TICKS_TO_MSEC(ticks)	((ticks) / 1000)
#define OSL_USEC_TO_TICKS(usec)		(usec)
#define OSL_TICKS_TO_USEC(ticks)	(ticks)

/* Semaphore. */
typedef TX_SEMAPHORE osl_ext_sem_t;
#define OSL_EXT_SEM_DECL(sem)		osl_ext_sem_t sem;

/* Mutex. */
typedef TX_MUTEX osl_ext_mutex_t;
#define OSL_EXT_MUTEX_DECL(mutex)	osl_ext_mutex_t mutex;

/* Task. */
typedef TX_THREAD osl_ext_task_t;
#define OSL_EXT_TASK_DECL(task)		osl_ext_task_t task;

/* Queue. */
typedef TX_QUEUE osl_ext_queue_t;
#define OSL_EXT_QUEUE_DECL(queue)	osl_ext_queue_t queue;

/* Event. */
typedef TX_EVENT_FLAGS_GROUP	event_group_t;
typedef ULONG			event_flags_t;

void *hnd_thread_cpuutil_bind(unsigned int thread_func);
void hnd_thread_cpuutil_set_idle_thread(osl_ext_task_t *thread);

#ifdef __cplusplus
	}
#endif

#endif  /* _threadx_osl_ext_h_  */
