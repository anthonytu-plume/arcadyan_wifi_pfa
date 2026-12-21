/** \file bcm_context.h
 *
 * Helper functions for checking execution context (ISR, locks, stacks).
 *
 * See https://confluence.broadcom.net/display/WLAN/Context+checking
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
 * $Id: bcm_context.h 859784 2025-08-15 16:55:54Z $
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
void assert_in_isr(osl_t *osh, const char *function, const char *id);
void assert_not_isr(osl_t *osh, const char *function, const char *id);
bool in_abt(void);
bool no_interrupts(osl_t *osh);
void assert_no_interrupts(osl_t *osh, const char *function, const char *id);
bool not_interruptable(osl_t *osh);
void assert_not_interruptable(osl_t *osh, const char *function, const char *id, uint32 data);
void assert_locked(bool locked, const char *function, const char *id, uint32 data);
void reentrancy_check_start(int *count, const char *function);
void reentrancy_check_end(int *count, const char *function);
void assert_thread(const char *function, const char *name);
void assert_stack_state(osl_t *osh);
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

#define ASSERT_IN_ISR(osh)			ASSERT(in_isr(osh))
#define ASSERT_NOT_ISR(osh)			ASSERT(!in_isr(osh))
#define ASSERT_IN_ISR_EX(osh, id)		ASSERT(in_isr(osh))
#define ASSERT_NOT_ISR_EX(osh, id)		ASSERT(!in_isr(osh))

/* Abort (ABT) context state checking */

#if defined(DONGLEBUILD)
#define ASSERT_IN_ABT()				ASSERT(in_abt())
#define ASSERT_NOT_ABT()			ASSERT(!in_abt())
#else
#define ASSERT_IN_ABT()
#define ASSERT_NOT_ABT()
#endif /* DONGLEBUILD */

/* Interrupt posture checking */

#define ASSERT_NO_INTERRUPTS(osh)		ASSERT(no_interrupts(osh));
#define ASSERT_NO_INTERRUPTS_EX(osh, id)	ASSERT(no_interrupts(osh));

/* Interruptable state checking */

#define ASSERT_NOT_INTERRUPTABLE(osh)
#define ASSERT_NOT_INTERRUPTABLE_EX(osh, id, data)

/* Lock state checking */

#define ASSERT_LOCKED(locked)
#define ASSERT_LOCKED_EX(locked, id, data)

/**
 * Reentrancy checking.
 *
 * Usage:
 *   OSL_REENTRANCY_CHECK_SAVE_AREA
 *   OSL_REENTRANCY_CHECK_START
 *   ...critical section...
 *   OSL_REENTRANCY_CHECK_END
 */

#define OSL_REENTRANCY_CHECK_SAVE_AREA
#define OSL_REENTRANCY_CHECK_START
#define OSL_REENTRANCY_CHECK_END

/**
 * Thread checking.
 *
 * Usage:
 *   ASSERT_THREAD("main_thread");
 */

#define ASSERT_THREAD(name)

#endif /* _bcm_context_h_ */
