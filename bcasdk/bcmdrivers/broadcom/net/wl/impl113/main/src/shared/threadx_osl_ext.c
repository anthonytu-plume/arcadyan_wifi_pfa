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
 * $Id: threadx_osl_ext.c 877481 2026-08-17 17:16:39Z $
 */

/* ---- Include Files ---------------------------------------------------- */

#include "typedefs.h"
#include "bcmdefs.h"
#include "bcmendian.h"
#include "bcmutils.h"
#include <bcm_context.h>
#include <bcm_btrace.h>
#include "osl_ext.h"
#include "tx_api.h"
#include <tx_thread.h>
#include <threadx_low_power.h>
#include <stdlib.h>
#include <rte.h>
#include <rte_trap.h>

extern osl_t *hnd_osh;		/* Chip backplane osh */

/* ---- Public Variables ------------------------------------------------- */
/* ---- Private Constants and Types -------------------------------------- */

/* Threadx specific task priorities. */
#ifndef THREADX_TASK_IDLE_PRIORITY
#define THREADX_TASK_IDLE_PRIORITY		(TX_MAX_PRIORITIES - 1)
#endif

#ifndef THREADX_TASK_CPUUTIL_PRIORITY
#define THREADX_TASK_CPUUTIL_PRIORITY		(THREADX_TASK_IDLE_PRIORITY - 1)
#endif

#ifndef THREADX_TASK_LOW_PRIORITY
#define THREADX_TASK_LOW_PRIORITY		25
#endif

#ifndef THREADX_TASK_LOW_NORMAL_PRIORITY
#define THREADX_TASK_LOW_NORMAL_PRIORITY	20
#endif

#ifndef THREADX_TASK_NORMAL_PRIORITY
#define THREADX_TASK_NORMAL_PRIORITY		16
#endif

#ifndef THREADX_TASK_HIGH_NORMAL_PRIORITY
#define THREADX_TASK_HIGH_NORMAL_PRIORITY	10
#endif

#ifndef THREADX_TASK_HIGHEST_PRIORITY
#define THREADX_TASK_HIGHEST_PRIORITY		5
#endif

#ifndef THREADX_TASK_TIME_CRITICAL_PRIORITY
#define THREADX_TASK_TIME_CRITICAL_PRIORITY	0
#endif

#define OSL_LOG(a)	printf a

typedef void (*threadx_func_t)(ULONG);

/* ---- Private Variables ------------------------------------------------ */
/* ---- Private Function Prototypes -------------------------------------- */

static osl_ext_status_t osl_ext_error_check_threadx(UINT threadx_status);

/* ---- Functions -------------------------------------------------------- */

/****************************************************************************
* Function:   osl_ext_error_check_threadx
*
* Purpose:    Maps from Threadx specific error code to OSL generic error code.
*
* Parameters: threadx_status (in) Threadx specific error code.
*
* Returns:    OSL_EXT_SUCCESS on success, else error code.
*****************************************************************************
*/
static osl_ext_status_t
osl_ext_error_check_threadx(UINT threadx_status)
{
	osl_ext_status_t osl_ext_status;

	if (threadx_status == TX_SUCCESS)
		osl_ext_status = OSL_EXT_SUCCESS;
	else if (threadx_status == TX_WAIT_ABORTED)
		osl_ext_status = OSL_EXT_TIMEOUT;
	else
		osl_ext_status = OSL_EXT_ERROR;

	return (osl_ext_status);
}

/* --------------------------------------------------------------------------
** Semaphores
*/

/* ----------------------------------------------------------------------- */
osl_ext_status_t
osl_ext_sem_create(char *name, int init_cnt, osl_ext_sem_t *sem)
{
	UINT status;

	memset(sem, 0, sizeof(osl_ext_sem_t));
	status = tx_semaphore_create(sem, name, init_cnt);

	return (osl_ext_error_check_threadx(status));
}

/* ----------------------------------------------------------------------- */
osl_ext_status_t
osl_ext_sem_delete(osl_ext_sem_t *sem)
{
	UINT status;

	status = tx_semaphore_delete(sem);

	return (osl_ext_error_check_threadx(status));
}

/* ----------------------------------------------------------------------- */
osl_ext_status_t
osl_ext_sem_give(osl_ext_sem_t *sem)
{
	UINT status;

	status = tx_semaphore_put(sem);

	return (osl_ext_error_check_threadx(status));
}

/* ----------------------------------------------------------------------- */
osl_ext_status_t
osl_ext_sem_take(osl_ext_sem_t *sem, osl_ext_time_ms_t timeout_msec)
{
	UINT status;
	ULONG wait_option = TX_NO_WAIT;

	if (timeout_msec == OSL_EXT_TIME_FOREVER)
		wait_option = TX_WAIT_FOREVER;
	else if (timeout_msec != 0) {
		wait_option = OSL_MSEC_TO_TICKS(timeout_msec);
		ASSERT(wait_option != TX_NO_WAIT);
		ASSERT(wait_option != TX_WAIT_FOREVER);
	}

	status = tx_semaphore_get(sem, wait_option);

	return (osl_ext_error_check_threadx(status));
}

/* --------------------------------------------------------------------------
** Mutex
*/

/* ----------------------------------------------------------------------- */
osl_ext_status_t
osl_ext_mutex_create(char *name, osl_ext_mutex_t *mutex)
{
	UINT status;

	memset(mutex, 0, sizeof(osl_ext_mutex_t));
	status = tx_mutex_create(mutex, name, TX_INHERIT);

	return (osl_ext_error_check_threadx(status));
}

/* ----------------------------------------------------------------------- */
osl_ext_status_t
osl_ext_mutex_delete(osl_ext_mutex_t *mutex)
{
	UINT status;

	status = tx_mutex_delete(mutex);

	return (osl_ext_error_check_threadx(status));
}

/* ----------------------------------------------------------------------- */
osl_ext_status_t
osl_ext_mutex_acquire(osl_ext_mutex_t *mutex, osl_ext_time_ms_t timeout_msec)
{
	UINT status;
	ULONG wait_option = TX_NO_WAIT;

	if (timeout_msec == OSL_EXT_TIME_FOREVER)
		wait_option = TX_WAIT_FOREVER;
	else if (timeout_msec != 0) {
		wait_option = OSL_MSEC_TO_TICKS(timeout_msec);
		ASSERT(wait_option != TX_NO_WAIT);
		ASSERT(wait_option != TX_WAIT_FOREVER);
	}

	status = tx_mutex_get(mutex, wait_option);

	return (osl_ext_error_check_threadx(status));
}

/* ----------------------------------------------------------------------- */
osl_ext_status_t
osl_ext_mutex_release(osl_ext_mutex_t *mutex)
{
	UINT status;

	status = tx_mutex_put(mutex);

	return (osl_ext_error_check_threadx(status));
}

/* --------------------------------------------------------------------------
** Tasks
*/

/* Map generic task priorities to threadx specific priorities. */
static const UINT g_task_priority_table[OSL_EXT_TASK_NUM_PRIORITES] =
{
	THREADX_TASK_IDLE_PRIORITY,
	THREADX_TASK_CPUUTIL_PRIORITY,
	THREADX_TASK_LOW_PRIORITY,
	THREADX_TASK_LOW_NORMAL_PRIORITY,
	THREADX_TASK_NORMAL_PRIORITY,
	THREADX_TASK_HIGH_NORMAL_PRIORITY,
	THREADX_TASK_HIGHEST_PRIORITY,
	THREADX_TASK_TIME_CRITICAL_PRIORITY
};

/* ----------------------------------------------------------------------- */
osl_ext_status_t osl_ext_task_create_ex(char* name,
	void *stack, unsigned int stack_size,
	osl_ext_task_priority_t priority,
	osl_ext_time_ms_t timeslice_msec,
	osl_ext_task_entry func, osl_ext_task_arg_t arg,
	bool autostart,
	osl_ext_task_t *task)
{
	UINT status;
	UINT threadx_priority;
	ULONG timeslice_ticks;

	/* stack must be provided, dynamically allocated is not supported */
	if (stack == NULL || task == NULL)
		return (OSL_EXT_ERROR);

	if (timeslice_msec == 0)
		timeslice_ticks = TX_NO_TIME_SLICE;
	else {
		/* not supported */
		return (OSL_EXT_ERROR);
	}

	memset(task, 0, sizeof(osl_ext_task_t));

	/* Map from the generic OSL priority to a threadx specific priority. */
	threadx_priority = g_task_priority_table[priority];

	/* Create the task... */
	status = tx_thread_create(task, name,
		(threadx_func_t)func, (ULONG)arg, stack, stack_size,
		threadx_priority, threadx_priority,
		timeslice_ticks, autostart ? TX_AUTO_START : TX_DONT_START);

	/* Bind to HND CPU Util tool: TX_THREAD_USER_EXTENSION rte_tx_user_ext.h */
	task->cpuutil = hnd_thread_cpuutil_bind((unsigned int)func);

	return (osl_ext_error_check_threadx(status));
}

/* ----------------------------------------------------------------------- */
osl_ext_status_t osl_ext_task_delete(osl_ext_task_t *task)
{
	/* deleting a task is complicated as a task cannot delete itself */
	/* not supported */
	return (OSL_EXT_ERROR);
}

/* ----------------------------------------------------------------------- */
osl_ext_task_t *osl_ext_task_current(void)
{
	return tx_thread_identify();
}

/* ----------------------------------------------------------------------- */
osl_ext_status_t osl_ext_task_yield(void)
{
	tx_thread_relinquish();

	return (OSL_EXT_SUCCESS);
}

/* ----------------------------------------------------------------------- */
osl_ext_status_t osl_ext_task_resume(osl_ext_task_t *task)
{
	tx_thread_resume(task);

	return (OSL_EXT_SUCCESS);
}

/* ----------------------------------------------------------------------- */
#ifdef TX_ENABLE_STACK_CHECKING
static void stack_error_handler(TX_THREAD *thread_ptr)
{
	printf("!!! stack error !!!\n");
	printf("thread name: %s\n", thread_ptr->tx_thread_name);
	printf("stack pointer: %p\n", thread_ptr->tx_thread_stack_ptr);
	printf("stack start: %p\n", thread_ptr->tx_thread_stack_start);
	printf("stack end: %p\n", thread_ptr->tx_thread_stack_end);
	printf("stack size: %ld\n", thread_ptr->tx_thread_stack_size);

	HND_DIE();
}
#endif	/* TX_ENABLE_STACK_CHECKING */

/* ----------------------------------------------------------------------- */
osl_ext_status_t osl_ext_task_enable_stack_check(void)
{
#ifdef TX_ENABLE_STACK_CHECKING
	UINT status;

	status = tx_thread_stack_error_notify(stack_error_handler);

	return (osl_ext_error_check_threadx(status));
#else
	return (OSL_EXT_ERROR);
#endif	/* TX_ENABLE_STACK_CHECKING */
}

/* ----------------------------------------------------------------------- */
osl_ext_status_t osl_ext_task_priority_change(osl_ext_task_t *task,
	osl_ext_task_priority_t new_priority,
	osl_ext_task_priority_t *old_priority)
{
	UINT old = 0;
	UINT threadx_priority;
	UINT status = TX_PRIORITY_ERROR;

	if (new_priority < OSL_EXT_TASK_NUM_PRIORITES) {

		/* Map from the generic OSL priority to a threadx specific priority. */
		threadx_priority = g_task_priority_table[new_priority];

		status = tx_thread_priority_change(task, threadx_priority, &old);
		if (status == TX_SUCCESS && old_priority != NULL) {
			*old_priority = old;
		}
	}

	return (osl_ext_error_check_threadx(status));
}

/* --------------------------------------------------------------------------
** Queue
*/

/* ----------------------------------------------------------------------- */
osl_ext_status_t
osl_ext_queue_create(char *name,
	void *queue_buffer, unsigned int size, osl_ext_queue_t *queue)
{
	UINT status;
	UINT msg_size = 1; /* Number of 32-bit words in message. */

	/* The OSL extension API uses 'void *' messages for queues; whereas,
	 * threadx uses 32-bit words. For simplification, the
	 * implementation relies upon the fact that these types are
	 * the same size.
	 */
	ASSERT(sizeof(void *) == 4);

	/* queue buffer must be provided, dynamically allocated is not supported */
	if (queue_buffer == NULL || queue == NULL)
		return (OSL_EXT_ERROR);

	memset(queue, 0, sizeof(osl_ext_queue_t));

	/* Create queue. */
	status = tx_queue_create(queue, name,
		msg_size, queue_buffer, sizeof(void *) * size);

	return (osl_ext_error_check_threadx(status));
}

/* ----------------------------------------------------------------------- */
osl_ext_status_t
osl_ext_queue_delete(osl_ext_queue_t *queue)
{
	UINT status;

	status = tx_queue_delete(queue);

	return (osl_ext_error_check_threadx(status));
}

/* ----------------------------------------------------------------------- */
osl_ext_status_t
osl_ext_queue_send(osl_ext_queue_t *queue, void *data)
{
	UINT status;

	status = tx_queue_send(queue, &data, TX_NO_WAIT);

	return (osl_ext_error_check_threadx(status));
}

/* ----------------------------------------------------------------------- */
osl_ext_status_t
osl_ext_queue_send_synchronous(osl_ext_queue_t *queue, void *data)
{
	/* not supported */
	return OSL_EXT_ERROR;
}

/* ----------------------------------------------------------------------- */
osl_ext_status_t
osl_ext_queue_receive(osl_ext_queue_t *queue,
	osl_ext_time_ms_t timeout_msec, void **data)
{
	UINT status;
	ULONG wait_option;

	if (timeout_msec == 0)
		wait_option = TX_NO_WAIT;
	else if (timeout_msec == OSL_EXT_TIME_FOREVER)
		wait_option = TX_WAIT_FOREVER;
	else {
		/* not supported */
		return (OSL_EXT_ERROR);
	}

	status = tx_queue_receive(queue, data, wait_option);

	return (osl_ext_error_check_threadx(status));
}

/* ----------------------------------------------------------------------- */
osl_ext_status_t osl_ext_queue_count(osl_ext_queue_t *queue, int *count)
{
	UINT status;
	ULONG enqueued;

	status = tx_queue_info_get(queue, TX_NULL, &enqueued,
		TX_NULL, TX_NULL, TX_NULL, TX_NULL);

	if (status == TX_SUCCESS)
		*count = enqueued;

	return (osl_ext_error_check_threadx(status));
}

/**
 * Acquire internal lock.
 *
 * The internal lock can be manipulated in interrupt context, and locking can be nested.
 *
 * @param state		Pointer to lock state.
 */

INLINE void BTRACE_NOINSTR_FUNC
osl_ext_int_lock(osl_ext_int_lock_state_t *state)
{
	ASSERT(state != NULL);

	/* Disable IRQs, but leave FIQ enabled */
	state->posture = tx_interrupt_control(0x80);

	/* Disable preemption if not running in interrupt context */
	state->thread = tx_thread_identify();
	if (state->thread != NULL) {
		tx_thread_preemption_change(state->thread, 0, &state->threshold);
	}
}

/**
 * Release internal lock.
 *
 * The internal lock can be manipulated in interrupt context, and locking can be nested.
 *
 * @param state		Pointer to lock state.
 */

INLINE void BTRACE_NOINSTR_FUNC
osl_ext_int_unlock(osl_ext_int_lock_state_t *state)
{
	UINT previous_threshold;

	ASSERT(state != NULL);

	/* Restore preemption if not running in interrupt context */
	ASSERT(state->thread == tx_thread_identify());
	if (state->thread != NULL) {
		tx_thread_preemption_change(state->thread, state->threshold, &previous_threshold);
	}

	/* Restore IRQs */
	tx_interrupt_control(state->posture);
}

/**
 * Get internal lock state.
 *
 * @return		TRUE if locked.
*/

INLINE bool BTRACE_NOINSTR_FUNC
osl_ext_int_is_locked(void)
{
	/* Determine lock state from ARM IRQ mask flag */
	return get_arm_irq_disabled();
}

/**
 * Disable thread preemption.
 *
 * @note Can't be used in interrupt context.
 *
 * @return		Previous preemption state.
 */

INLINE osl_ext_preempt_state_t
osl_ext_preempt_disable(void)
{
	UINT state = 0;

	ASSERT_NOT_ISR(hnd_osh);

	tx_thread_preemption_change(tx_thread_identify(), 0, &state);
	return state;
}

/**
 * Restore thread preemption.
 *
 * @note Can't be used in interrupt context.
 *
 * @param state		Preempt state to restore.
 */

INLINE void
osl_ext_preempt_restore(osl_ext_preempt_state_t state)
{
	UINT previous_state = 0;

	ASSERT_NOT_ISR(hnd_osh);

	tx_thread_preemption_change(tx_thread_identify(), state, &previous_state);
}

#if defined(OSL_CONFIG_SMP)

/**
 * Create a lock.
 *
 * On multiprocessor systems, critical sections are protected using ThreadX mutexes.
 *
 * @note Can't be used in interrupt context.
 *
 * @param lock		Pointer to lock variable.
 * @param name		Optional lock identifier.
 * @return		OSL_EXT_SUCCESS on success.
 */

INLINE osl_ext_status_t
osl_ext_lock_create(osl_ext_lock_t *lock, char *name)
{
	UINT status;

	ASSERT_NOT_ISR(hnd_osh);
	ASSERT(lock && lock->tx_mutex_id != TX_MUTEX_ID);

	status = tx_mutex_create(lock, name, TX_INHERIT);
	ASSERT(status == TX_SUCCESS);

	return status == TX_SUCCESS ? OSL_EXT_SUCCESS : OSL_EXT_ERROR;
}

/**
 * Acquire a lock.
 *
 * On multiprocessor systems, critical sections are protected using ThreadX mutexes.
 *
 * @note Can't be used in interrupt context.
 *
 * @param lock		Pointer to lock variable.
 * @return		OSL_EXT_SUCCESS on success.
 */

INLINE osl_ext_status_t
osl_ext_lock_acquire(osl_ext_lock_t *lock)
{
	UINT status;

	ASSERT_NOT_ISR(hnd_osh);

	status = tx_mutex_get(lock, TX_WAIT_FOREVER);
	ASSERT(status == TX_SUCCESS || status == TX_DELETED || status == TX_WAIT_ABORTED);

	return (status == TX_SUCCESS || status == TX_DELETED || status == TX_WAIT_ABORTED) ?
		OSL_EXT_SUCCESS : OSL_EXT_ERROR;
}

/**
 * Release a lock.
 *
 * On multiprocessor systems, critical sections are protected using ThreadX mutexes.
 *
 * @note Can't be used in interrupt context.
 *
 * @param lock		Pointer to lock variable.
 * @return		OSL_EXT_SUCCESS on success.
 */

INLINE osl_ext_status_t
osl_ext_lock_release(osl_ext_lock_t *lock)
{
	UINT status;

	ASSERT_NOT_ISR(hnd_osh);

	status = tx_mutex_put(lock);
	ASSERT(status == TX_SUCCESS);

	return status == TX_SUCCESS ? OSL_EXT_SUCCESS : OSL_EXT_ERROR;
}

#else /* OSL_CONFIG_SMP */

/**
 * Create a lock.
 *
 * On uniprocessor/multithreaded systems, critical sections are protected by controlling
 * ThreadX preemption.
 *
 * @note Can't be used in interrupt context.
 *
 * @param lock		Pointer to lock variable.
 * @param name		Optional lock identifier.
 * @return		OSL_EXT_SUCCESS on success.
 */

INLINE osl_ext_status_t
osl_ext_lock_create(osl_ext_lock_t *lock, char *name)
{
	ASSERT_NOT_ISR(hnd_osh);

	/* No explicit lock creation actions are needed. */
	return OSL_EXT_SUCCESS;
}

/**
 * Acquire a lock.
 *
 * On uniprocessor/multithreaded systems, critical sections are protected by controlling
 * ThreadX preemption.
 *
 * @note Can't be used in interrupt context.
 *
 * @param lock		Pointer to lock variable.
 * @return		OSL_EXT_SUCCESS on success.
 */

INLINE osl_ext_status_t
osl_ext_lock_acquire(osl_ext_lock_t *lock)
{
	*(osl_ext_preempt_state_t*)lock = osl_ext_preempt_disable();
	return OSL_EXT_SUCCESS;
}

/**
 * Release a lock.
 *
 * On uniprocessor/multithreaded systems, critical sections are protected by controlling
 * ThreadX preemption.
 *
 * @note Can't be used in interrupt context.
 *
 * @param lock		Pointer to lock variable.
 * @return		OSL_EXT_SUCCESS on success.
 */

INLINE osl_ext_status_t
osl_ext_lock_release(osl_ext_lock_t *lock)
{
	osl_ext_preempt_restore(*(osl_ext_preempt_state_t*)lock);
	return OSL_EXT_SUCCESS;
}

#endif /* OSL_CONFIG_SMP */
