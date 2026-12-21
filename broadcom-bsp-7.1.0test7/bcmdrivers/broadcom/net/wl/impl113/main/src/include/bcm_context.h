/** \file bcm_context.h
 *
 * Helper functions for checking execution context (ISR, locks, stacks).
 *
 * See https://confluence.broadcom.net/display/WLAN/Context+checking
 *
 * Copyright (C) 2026, Broadcom. All Rights Reserved.
 *
 * Permission to use, copy, modify, and/or distribute this software for any
 * purpose with or without fee is hereby granted, provided that the above
 * copyright notice and this permission notice appear in all copies.
 *
 * THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
 * WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF
 * MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR ANY
 * SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
 * WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN ACTION
 * OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF OR IN
 * CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.
 *
 *
 * <<Broadcom-WL-IPTag/Open:>>
 *
 * $Id: bcm_context.h 877473 2026-08-17 11:03:11Z $
 */

#ifndef _bcm_context_h_
#define _bcm_context_h_

#include <typedefs.h>
#include <osl_decl.h>

#if defined(DONGLEBUILD)
#include <hndarm.h>
#endif /* DONGLEBUILD */

/* ARM Cortex-A  CPSR/SPSR modes */
typedef enum {
	ARM_MODE_USR = 0x10,
	ARM_MODE_FIQ = 0x11,
	ARM_MODE_IRQ = 0x12,
	ARM_MODE_SVC = 0x13,
	ARM_MODE_MON = 0x16,
	ARM_MODE_ABT = 0x17,
	ARM_MODE_HYP = 0x1a,
	ARM_MODE_UND = 0x1b,
	ARM_MODE_SYS = 0x1f
} arm_mode_t;

#define ARM_MODE_THUMB 0x20

/* The string 'ERROR:' is detected by our CI infrastructure */
#define CI_ERROR_INDICATOR		"ERROR:"

/* Add some color to make errors stand out */
#define CI_ERROR_PREFIX			"\e[0;31m" CI_ERROR_INDICATOR " "
#define CI_ERROR_POSTFIX		"\e[0m"

extern bool get_arm_irq_disabled(void);
extern arm_mode_t get_arm_mode(void);
extern arm_mode_t get_arm_mode_saved(void);

bool in_isr(osl_t *osh);
bool in_panic(osl_t *osh);
void assert_in_isr(osl_t *osh, const char *function, const char *id);
void assert_not_isr(osl_t *osh, const char *function, const char *id);
void assert_not_isr_or_panic(osl_t *osh, const char *function, const char *id);
bool in_abt(void);
bool no_interrupts(osl_t *osh);
void assert_no_interrupts(osl_t *osh, const char *function, const char *id);
bool not_interruptable(osl_t *osh);
void assert_not_interruptable(osl_t *osh, const char *function, const char *id, uint32 data);
void assert_locked(bool locked, const char *function, const char *id, uint32 data);
void reentrancy_check_start(int *count, const char *function);
void reentrancy_check_end(int *count, const char *function);
bool in_scheduler(osl_t *osh);

/* Debugging helpers */

#if defined(DONGLEBUILD)
#define THREAD_NAMEPTR(t)		((t) ? ((TX_THREAD*)(t))->tx_thread_name : NULL)
#define CURRENT_THREAD_NAMEPTR		THREAD_NAMEPTR(osl_ext_task_current())
#define THREAD_ID(t)			((t) ? ((TX_THREAD*)(t))->tx_thread_id : NULL)
#define THREAD_PRIO(t)			((t) ? ((TX_THREAD*)(t))->tx_thread_priority : NULL)
#define CURRENT_THREAD_ID		THREAD_ID(osl_ext_task_current())
#define THREAD_WORKLET(t)		((t) ? ((TX_THREAD*)(t))->current_worklet : NULL)
#define CURRENT_THREAD_WORKLET()	THREAD_WORKLET(osl_ext_task_current())
#else /* DONGLEBUILD */
#define THREAD_NAMEPTR(t)		""
#define CURRENT_THREAD_NAMEPTR		""
#define THREAD_ID(t)			0
#define THREAD_PRIO(t)			0
#define CURRENT_THREAD_ID		0
#define THREAD_WORKLET(t)		NULL /* TODO */
#define CURRENT_THREAD_WORKLET()	NULL /* TODO */
#endif /* DONGLEBUILD */

/* Interrupt context state checking */

#if defined(BCMDONGLEHOST)
#define ASSERT_IN_ISR(osh)
#define ASSERT_NOT_ISR(osh)
#define ASSERT_NOT_ISR_OR_PANIC(osh)
#define ASSERT_IN_ISR_EX(osh, id)
#define ASSERT_NOT_ISR_EX(osh, id)
#define ASSERT_NOT_ISR_OR_PANIC_EX(osh, id)
#elif defined(BCMDBG)
#define ASSERT_IN_ISR(osh)			assert_in_isr(osh, __FUNCTION__, "")
#define ASSERT_NOT_ISR(osh)			assert_not_isr(osh, __FUNCTION__, "")
#define ASSERT_NOT_ISR_OR_PANIC(osh)		assert_not_isr_or_panic(osh, __FUNCTION__, "")
#define ASSERT_IN_ISR_EX(osh, id)		assert_in_isr(osh, __FUNCTION__, (id))
#define ASSERT_NOT_ISR_EX(osh, id)		assert_not_isr(osh, __FUNCTION__, (id))
#define ASSERT_NOT_ISR_OR_PANIC_EX(osh, id)	assert_not_isr_or_panic(osh, __FUNCTION__, (id))
#else /* BCMDBG */
#define ASSERT_IN_ISR(osh)			ASSERT(in_isr(osh))
#define ASSERT_NOT_ISR(osh)			ASSERT(!in_isr(osh))
#define ASSERT_NOT_ISR_OR_PANIC(osh)		ASSERT(!in_isr(osh) || in_panic(osh))
#define ASSERT_IN_ISR_EX(osh, id)		ASSERT(in_isr(osh))
#define ASSERT_NOT_ISR_EX(osh, id)		ASSERT(!in_isr(osh))
#define ASSERT_NOT_ISR_OR_PANIC_EX(osh, id)	ASSERT(!in_isr(osh) || in_panic(osh))
#endif /* BCMDBG */

/* Abort (ABT) context state checking */

#if defined(DONGLEBUILD)
#define ASSERT_IN_ABT()				ASSERT(in_abt())
#define ASSERT_NOT_ABT()			ASSERT(!in_abt())
#else
#define ASSERT_IN_ABT()
#define ASSERT_NOT_ABT()
#endif /* DONGLEBUILD */

/* Interrupt posture checking */

#if defined(BCMDBG)
#define ASSERT_NO_INTERRUPTS(osh)		assert_no_interrupts(osh, __FUNCTION__, "")
#define ASSERT_NO_INTERRUPTS_EX(osh, id)	assert_no_interrupts(osh, __FUNCTION__, (id))
#else /* BCMDBG */
#define ASSERT_NO_INTERRUPTS(osh)		ASSERT(no_interrupts(osh));
#define ASSERT_NO_INTERRUPTS_EX(osh, id)	ASSERT(no_interrupts(osh));
#endif /* BCMDBG */

/* Interruptable state checking */

#if defined(BCMDBG)
#define ASSERT_NOT_INTERRUPTABLE(osh)		assert_not_interruptable(osh, __FUNCTION__, "", 0)
#define ASSERT_NOT_INTERRUPTABLE_EX(osh, id, data) \
						assert_not_interruptable(osh, __FUNCTION__, (id), \
							(data))
#else /* BCMDBG */
#define ASSERT_NOT_INTERRUPTABLE(osh)
#define ASSERT_NOT_INTERRUPTABLE_EX(osh, id, data)
#endif /* BCMDBG */

/* Lock state checking */

#if defined(BCMDBG)
#define ASSERT_LOCKED(locked)			assert_locked((locked), __FUNCTION__, "", 0)
#define ASSERT_LOCKED_EX(locked, id, data)	assert_locked((locked), __FUNCTION__, (id), (data))
#else /* BCMDBG */
#define ASSERT_LOCKED(locked)
#define ASSERT_LOCKED_EX(locked, id, data)
#endif /* BCMDBG */

/**
 * Reentrancy checking.
 *
 * Usage:
 *   OSL_REENTRANCY_CHECK_SAVE_AREA
 *   OSL_REENTRANCY_CHECK_START
 *   ...critical section...
 *   OSL_REENTRANCY_CHECK_END
 */

#if defined(BCMDBG)
#define OSL_REENTRANCY_CHECK_SAVE_AREA		static int __reentrancy_save = 0;
#define OSL_REENTRANCY_CHECK_START		reentrancy_check_start(&__reentrancy_save, \
							__FUNCTION__);
#define OSL_REENTRANCY_CHECK_END		reentrancy_check_end(&__reentrancy_save,   \
							__FUNCTION__);
#else /* BCMDBG */
#define OSL_REENTRANCY_CHECK_SAVE_AREA
#define OSL_REENTRANCY_CHECK_START
#define OSL_REENTRANCY_CHECK_END
#endif /* BCMDBG */

#endif /* _bcm_context_h_ */
