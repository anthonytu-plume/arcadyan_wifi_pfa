/** \file threadx.c
 *
 * Initialization and support routines for threadX.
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
 * $Id: threadx.c 879385 2026-09-22 07:47:18Z $
 */

#include <typedefs.h>
#include <bcmdefs.h>
#include <osl.h>
#include <osl_ext.h>
#include <bcmutils.h>
#include <bcm_globals.h>
#include <bcm_context.h>
#include <bcm_btrace.h>
#include <bcm_cmd.h>
#include <bcm_uma.h>
#include <bcm_intr_mgmt.h>
#include <sbchipc.h>
#include <hndsoc.h>
#include <bcm_intstats_priv.h>
#include <bcm_scheduler_s3.h>
#include "rte_pmu_priv.h"
#include <rte.h>
#include "rte_priv.h"
#include <rte_mem.h>
#include <rte_mmu.h>
#include <rte_cons.h>
#include <rte_heap.h>
#include <bcm_timers.h>
#include <bcmstdlib_ext.h>
#include <hndcpu.h>
#include <hndarm_gt.h>
#include <rte_trap.h>

#include <tx_api.h>
#include <tx_initialize.h>

#include <tx_thread.h>
#include "threadx_priv.h"
#include <threadx_low_power.h>
#include "threadx_low_power_priv.h"

#include <bcm_buzzz.h>
#ifdef BCM_MEM_HEALTH_CHK
#include <rte_memhc.h>
#endif /* BCM_MEM_HEALTH_CHK */

#if !(defined(__ARM_ARCH_7A__) || defined(__ARM_ARCH_8A__))
#error "ARM Generic Timer not supported on this platform"
#endif /* !(__ARM_ARCH_7A__ || __ARM_ARCH_8A__) */

#if defined(THREADX_STACK_CHECKING) && !defined(__ARM_ARCH_7A__) && \
	!defined(__ARM_ARCH_8A__)
#error "SVC/IRQ stack checking not supported on this platform"
#endif /* THREADX_STACK_CHECKING && !__ARM_ARCH_7A__ && !__ARM_ARCH_8A__ */

#if defined(THREADX_STACK_CHECKING) && (SVC_STACK_GUARD_SIZE == 0)
#error "SVC/IRQ stack checking needs a guard area"
#endif /* THREADX_STACK_CHECKING && !SVC_STACK_GUARD_SIZE */

static void threadx_hw_timer_isr(void);

static bool is_initialized = FALSE;
static TX_THREAD *current_thread = NULL;

#if defined(BCM_INTSTATS)
static intstats_t *stats_threadx_hw_timer_isr = NULL;
static intstats_t *stats_threadx_isr = NULL;
#endif /* BCM_INTSTATS */

#ifdef THREADX_WATCHDOG

/* Watchdog logging */
/* #define WDDBG_INFORM */

#define WATCHDOG_MIN_TIMEOUT_MS		100
#define WATCHDOG_MIN_INTERVAL_MS	100
#define WATCHDOG_RESET_DELAY_MS		2000	/* Time between ARM WD and system WD firing */
#define WATCHDOG_REBOOT_DELAY_MS	1000	/* Time to allow for console flushing */
#define WATCHDOG_REBOOT_NOW		10

#define WD_ERROR(args)			do { printf args; } while (0)
#if defined(BCMDBG) && defined(WDDBG_INFORM)
#define WD_INFORM(args)			do { printf args; } while (0)
#else
#define WD_INFORM(args)
#endif /* BCMDBG || WDDBG_INFORM */

static osl_ext_task_t *watchdog_thread = NULL;	/* Main watchdog thread handle */
static osl_ext_task_t *watchdog_reason = NULL;	/* Watchdog reason thread handle */

#ifdef WATCHDOG_DISABLE_FOR_MFGTEST
static bool watchdog_enabled = FALSE;
#else
static bool watchdog_enabled = TRUE;
#endif /* WATCHDOG_DISABLE_FOR_MFGTEST */

#endif /* THREADX_WATCHDOG */

/* External variables */
extern uint32 _stackbottom, _stacktop, _stackguard;
extern uint32 fiq_stack, fiq_stack_end;
extern uint32 fiq_timestamp;
extern uint32 abrt_stack, abrt_stack_end;
extern uint32 trap_stack, trap_stack_end;
extern uint32 irq_stack, irq_stack_end;
uint32 watchdog_upd_cnt = 0;

/**
 * Check integrity of the SVC mode stack, which used for ThreadX and IRQs.
 *
 * At startup, the stack guard area (_stackguard to _stacktop), as well as the stack area
 * (_stacktop to _stackbottom) is filled with a known pattern. The guard area is checked
 * for this pattern to detect it being overwritten.
 */

void
hnd_thread_check_os_stack(void)
{
#if defined(THREADX_STACK_CHECKING) && !defined(MMU_STACK_PROT)
	uint32* guard = (uint32*)_stackguard;

	ASSERT(_stackguard != _stacktop);	/* No guard area (@see SVC_STACK_GUARD_SIZE) */

	while (guard < (uint32*)_stacktop) {
		if (*guard != TX_STACK_FILL) {
			printf("ThreadX stack guard was overwritten at %p with value %08x\n",
				guard, *guard);
			HND_DIE();
		}
		guard++;
	}
#endif /* THREADX_STACK_CHECKING && !MMU_STACK_PROT */
}

#ifdef THREADX_STATS

static uint32*
BCMPAGEABLEFN(find_stack_end)(uint32 *start, uint32 *end, uint32 fill_value)
{
	ASSERT(start < end);

	while (*start == fill_value && start < end) {
		start++;
	}
	return start;
}

/**
 * Handle threads command.
 *
 * @param context		Context as specified to @see bcm_cmd_add_handler.
 * @param argc			Argument count.
 * @param argv			Pointer to argument strings.
 * @param buf			Pointer to response buffer.
 * @return			BCME_OK to indicate success.
 */

static int
BCMPAGEABLEFN(threads_cmd)(void *context, uint argc, char **argv, struct bcmstrbuf *buf)
{
	TX_THREAD *thread = _tx_thread_created_ptr;
	uint32 *stack_wm, *stack_start, *stack_end, *stack_cur;
#ifdef MMU_STACK_PROT
	uint8 idx = 0;
	char *name = NULL;
	uint32 stack_size, stack_pat;
	mmu_stack_prot_entry_t *stack_info;
#endif /* MMU_STACK_PROT */

	/* This function assumes 32-bit aligned stacks */

	ASSERT(thread != NULL);

	bcm_bprintf(buf, "STATE PRIO  STACK   USED   HIGH    START      END   TX_PTR NAME\n");

#ifdef MMU_STACK_PROT
	if (hnd_mmu_get_stack_info(idx) == NULL) {
		bcm_bprintf(buf, "   mmu stack info has not been configured yet\n");
	} else {
		while ((stack_info = hnd_mmu_get_stack_info(idx++)) != NULL) {
			stack_end = (uint32*)stack_info->stack_end;
			stack_size = stack_info->stack_size;
			stack_pat = stack_info->stack_pat;
			name = stack_info->name;

			stack_start = (uint32*)((uint32)stack_end - stack_size);
			stack_wm = find_stack_end(stack_start, stack_end, stack_pat);

			bcm_bprintf(buf, "   %2u %4u %6u %6s %6u %p %p %p %s\n",
				0, 0, stack_size, "",
				(stack_end - stack_wm) * sizeof(uint32),
				stack_start, stack_end, (void*)0, name);
		}
	}
#else
	stack_wm = find_stack_end((uint32*)_stacktop, (uint32*)_stackbottom, TX_STACK_FILL);
	bcm_bprintf(buf, "   %2u %4u %6u %6s %6u %p %p %p %s\n",
		0, 0, _stackbottom - _stacktop, "",
		((uint32*)_stackbottom - stack_wm) * sizeof(uint32),
		(uint32*)_stacktop, (uint32*)_stackbottom, (void*)0, "ThreadX/IRQ");

#if defined(__ARM_ARCH_7A__) || defined(__ARM_ARCH_8A__)
#if defined(FIQMODE)
	stack_wm = find_stack_end((uint32*)&fiq_stack, (uint32*)&fiq_stack_end, 0xfcfcfcfc);
	bcm_bprintf(buf, "   %2u %4u %6u %6s %6u %p %p %p %s\n",
		0, 0, (&fiq_stack_end - &fiq_stack) * sizeof(uint32), "",
		(&fiq_stack_end - stack_wm) * sizeof(uint32),
		&fiq_stack, &fiq_stack_end, (void*)0, "FIQ");
#endif /* FIQMODE */

#if defined(SW_PAGING)
	stack_wm = find_stack_end((uint32*)&abrt_stack, (uint32*)&abrt_stack_end, 0xfafafafa);
	bcm_bprintf(buf, "   %2u %4u %6u %6s %6u %p %p %p %s\n",
		0, 0, (&abrt_stack_end - &abrt_stack) * sizeof(uint32), "",
		(&abrt_stack_end - stack_wm) * sizeof(uint32),
		&abrt_stack, &abrt_stack_end, (void*)0, "ABRT");
#endif /* SW_PAGING */
	stack_wm = find_stack_end((uint32*)&trap_stack, (uint32*)&trap_stack_end,
		STACK_FILL_TRAP_32);
	bcm_bprintf(buf, "   %2u %4u %6u %6s %6u %p %p %p %s\n",
		0, 0, (&trap_stack_end - &trap_stack) * sizeof(uint32), "",
		(&trap_stack_end - stack_wm) * sizeof(uint32),
		&trap_stack, &trap_stack_end, (void*)0, "TRAP");
#if defined(IRQMODE)
	stack_wm = find_stack_end((uint32*)&irq_stack, (uint32*)&irq_stack_end, 0xfbfbfbfb);
	bcm_bprintf(buf, "   %2u %4u %6u %6s %6u %p %p %p %s\n",
		0, 0, (&irq_stack_end - irq_stack) * sizeof(uint32), "",
		(&rq_stack_end - stack_wm) * sizeof(uint32),
		irq_stack, irq_stack_end, (void*)0, "IRQ");
#endif /* IRQMODE */
#endif /* __ARM_ARCH_7A__ || __ARM_ARCH_8A__ */
#endif /* MMU_STACK_PROT */
	do {
		stack_start = (uint32*)thread->tx_thread_stack_start;
		stack_end = (uint32*)((uint32)thread->tx_thread_stack_end + 1);
		stack_cur = (uint32*)thread->tx_thread_stack_ptr;
		stack_wm = find_stack_end(stack_start, stack_end, TX_STACK_FILL);
		bcm_bprintf(buf, "   %2u %4u %6u %6u %6u %p %p %p %s\n",
			thread->tx_thread_state, thread->tx_thread_priority,
			(uint)thread->tx_thread_stack_size,
			((uint)(stack_end - stack_cur)) * sizeof(uint32),
			((uint)(stack_end - stack_wm)) * sizeof(uint32),
			stack_start, stack_end, thread, thread->tx_thread_name);

		thread = thread->tx_thread_created_next;
	} while (thread != _tx_thread_created_ptr);

	hnd_thread_check_os_stack();

	return BCME_OK;
}

#endif /* THREADX_STATS */

#ifdef MMU_STACK_PROT
uint32
hnd_thread_update_stacks()
{
	TX_THREAD *thread = _tx_thread_created_ptr;
	uint32 *stack_start, *stack_end, *stack_cur;
	uint32 stack_size, stack_diff, current_stack_diff = 0;
	do {
		stack_start = (uint32*)thread->tx_thread_stack_start;
		stack_end = (uint32*)((uint32)thread->tx_thread_stack_end + 1);
		stack_size = (stack_end - stack_start) * 4;

		thread->tx_thread_stack_end = (void*)hnd_mmu_protect_stack((uint32)stack_start,
			stack_size);
		stack_diff = (uint32)thread->tx_thread_stack_end - (uint32)stack_end;
		if (thread == current_thread) {
			current_stack_diff = stack_diff;
		} else {
			stack_cur = (uint32*)thread->tx_thread_stack_ptr;
			thread->tx_thread_stack_ptr = (void*)((uint32)stack_cur + stack_diff);
		}

		thread->tx_thread_stack_start = (uint8*)thread->tx_thread_stack_end - stack_size;
		thread->tx_thread_stack_end = (void*)((uint32)thread->tx_thread_stack_end - 1);

		thread = thread->tx_thread_created_next;
	} while (thread != _tx_thread_created_ptr);
	return current_stack_diff;
}
#endif /* MMU_STACK_PROT */

#if defined(THREADX_WATCHDOG)
#if defined(BCMDBG) || defined(BCMDBG_ASSERT) || defined(WLTEST)

static void
BCMPAGEABLEFN(watchdog_status_cmd)(struct bcmstrbuf *buf)
{
	TX_INTERRUPT_SAVE_AREA

	TX_THREAD *thread = _tx_thread_created_ptr;
	time_ms_t now = OSL_SYSUPTIME();

	if (watchdog_thread == NULL) {
		bcm_bprintf(buf, "watchdog inactive\n");
		return;
	}

	if (watchdog_enabled == FALSE) {
		bcm_bprintf(buf, "watchdog disabled\n");
	}

#ifdef THREADX_WATCHDOG_HW_DISABLE
	bcm_bprintf(buf, "HW watchdog disabled\n");
#endif /* THREADX_WATCHDOG_HW_DISABLE */

	TX_DISABLE

	do {
		if (thread == watchdog_thread) {
			bcm_bprintf(buf, "[%s] interval=%ums timeout=%ums last=%ums max=%ums WD\n",
				THREAD_NAMEPTR(thread),
				thread->watchdog_interval,
				thread->watchdog_timeout,
				thread->watchdog_last_ts ? now - thread->watchdog_last_ts : 0,
				thread->watchdog_max);
		} else if (thread->watchdog_timeout != 0) {
			bcm_bprintf(buf, "[%s] interval=%ums remain=%ums last=%ums max=%ums\n",
				THREAD_NAMEPTR(thread),
				thread->watchdog_interval,
				thread->watchdog_timeout * watchdog_thread->watchdog_interval,
				thread->watchdog_last_ts ? now - thread->watchdog_last_ts : 0,
				thread->watchdog_max);
		} else {
			bcm_bprintf(buf, "[%s] not protected\n", THREAD_NAMEPTR(thread));
		}
		thread = thread->tx_thread_created_next;
	} while (thread != _tx_thread_created_ptr);

	TX_RESTORE
}

static void
BCMPAGEABLEFN(watchdog_suspend_cmd)(char *thread_name, struct bcmstrbuf *buf)
{
	TX_THREAD *thread = _tx_thread_created_ptr;

	do {
		if (strcmp(THREAD_NAMEPTR(thread), thread_name) == 0) {
			bcm_bprintf(buf, "suspending [%s]\n", THREAD_NAMEPTR(thread));
			tx_thread_suspend(thread);
			return;
		}
		thread = thread->tx_thread_created_next;
	} while (thread != _tx_thread_created_ptr);

	bcm_bprintf(buf, "unknown thread [%s]\n", thread_name);
}

/**
 * Handle ThreadX watchdog command.
 *
 * wd status
 *	Show current watchdog status for all threads.
 *
 * wd suspend <name>
 *	Test the watchdog by suspending the thread with the specified name.
 *
 * wd loop
 *	Test the watchdog by entering an infinite loop on the main thread.
 *
 * wd trap
 *	Test the watchdog by executing a null pointer dereference on the main thread.
 *
 * wd pmu
 *	Test the PMU hardware watchdog.
 *
 * wd cc
 *	Test the chipcommon hardware watchdog.
 *
 * wd enable
 *	Enable watchdog
 *
 * wd disable
 *	Disable watchdog
 *
 * wd assert
 *	Trigger an ASSERT.
 *
 * @param context		Context as specified to @see bcm_cmd_add_handler.
 * @param argc			Argument count.
 * @param argv			Pointer to argument strings.
 * @param buf			Pointer to response buffer.
 * @return			BCME_OK to indicate success.
 */

static int
BCMPAGEABLEFN(watchdog_cmd)(void *context, uint argc, char *argv[], struct bcmstrbuf *buf)
{
	if (!bcm_cmd_is_cry_for_help(argc, argv, FALSE, TRUE)) {
		if (bcm_cmd_is_arg(argc, argv, 1, "status")) {
			watchdog_status_cmd(buf);
		} else if (bcm_cmd_is_arg(argc, argv, 1, "suspend") && argc > 2) {
			watchdog_suspend_cmd(argv[2], buf);
		} else if (bcm_cmd_is_arg(argc, argv, 1, "loop")) {
			while (1) {};
		} else if (bcm_cmd_is_arg(argc, argv, 1, "trap")) {
			char* null = 0;
			/* coverity[FORWARD_NULL] */
			*null = 1;
		} else if (bcm_cmd_is_arg(argc, argv, 1, "pmu")) {
			uma_write32_na(si_pmu_window(hnd_sih), pmuregs_t, pmuwatchdog, 100);
		} else if (bcm_cmd_is_arg(argc, argv, 1, "cc")) {
			uma_write32_na(si_cc_window(hnd_sih), chipcregs_t, watchdog, 100);
		} else if (bcm_cmd_is_arg(argc, argv, 1, "enable")) {
			hnd_thread_watchdog_enable(argc > 2 ? *argv[2] == '1' : TRUE);
		} else if (bcm_cmd_is_arg(argc, argv, 1, "disable")) {
			hnd_thread_watchdog_enable(FALSE);
		} else if (bcm_cmd_is_arg(argc, argv, 1, "assert")) {
			ASSERT(FALSE);
		} else {
			bcm_bprintf(buf, "unknown command\n");
		}
	} else {
		bcm_bprintf(buf,
			"usage: %s {status|suspend|loop|trap|pmu|cc|enable|disable|assert}\n",
			argv[0]);
	}

	return BCME_OK;
}

#endif /* BCMDBG || BCMDBG_ASSERT || WLTEST */

/**
 * Check watchdog timeouts on non-main watchdog threads.
 *
 * @return	Pointer to thread for which timeout was detected, or NULL.
 */

static osl_ext_task_t *
watchdog_check_threads(void)
{
	TX_INTERRUPT_SAVE_AREA

	TX_THREAD *thread = _tx_thread_created_ptr;
	TX_THREAD *timeout_thread = NULL;

	TX_DISABLE

	/* Check all threads in the system for timeouts */
	do {
		if (thread != watchdog_thread) {
			/* Update thread timeout counter and signal a timeout if it drops to zero */
			if (thread->watchdog_timeout != 0) {
				thread->watchdog_timeout--;

				WD_INFORM(("[%s] checking watchdog, timeout=%ums\n",
					THREAD_NAMEPTR(thread),
					thread->watchdog_timeout *
						watchdog_thread->watchdog_interval));

				if (thread->watchdog_timeout == 0) {
					timeout_thread = thread;
					break;
				}
			}
		}
		thread = thread->tx_thread_created_next;
	} while (thread != _tx_thread_created_ptr);

	TX_RESTORE

	return (osl_ext_task_t*)timeout_thread;
}

/**
 * Decode and print a ThreadX thread suspension frame.
 *
 * ThreadX pushes thread state onto the stack during a context switch, so we can decode and
 * print it when the main watchdog thread detects a timeout on any of the other threads.
 *
 * @param thread	Thread pointer.
 */

static void
watchdog_dump_thread_state(osl_ext_task_t *thread)
{
	uint32 *stack;
	int i;

	ASSERT(thread);
	ASSERT(thread != watchdog_thread);
	ASSERT(thread != osl_ext_task_current());

	stack = thread->tx_thread_stack_ptr;
	if (stack != NULL && thread != osl_ext_task_current()) {
		/* Check if a synchronous task suspension frame is present on the stack */
		if (*stack == 0) {
			printf("found non-interrupt stack frame of [%s], state=%u:\n",
				THREAD_NAMEPTR(thread), thread->tx_thread_state);
			printf("cpsr 0x%x, lr 0x%x, sp 0x%x\n",
				stack[1], stack[10], (uint32)stack);
			for (i = 0; i < 8; i++) {
				printf("%sr%u 0x%x", i ? ", " : "", i+4, stack[2 + i]);
			}
			printf("\n");
			stack += 10;
		} else {
			printf("found interrupted stack frame of [%s], state=%u:\n",
				THREAD_NAMEPTR(thread), thread->tx_thread_state);
			printf("spsr 0x%x, lr 0x%x, pc 0x%x, sp 0x%x\n",
				stack[1], stack[13], stack[14], (uint32)stack);
			for (i = 0; i < 13; i++) {
				printf("%sr%u 0x%x", i ? ", " : "", i, stack[2+  i]);
			}
			printf("\n");
			stack += 14;
		}
		hnd_print_stack((uint32)stack);
	} else {
		printf("found no stack frame for [%s]\n", THREAD_NAMEPTR(thread));
	}
}

/**
 * Helper function for programming hardware watchdog.
 *
 * @param timeout	Timeout value (ms), or WATCHDOG_DISABLE (0).
 */

static void
watchdog_set_timeout(time_ms_t timeout)
{
	/* We are using two hardware watchdogs, one to generate a FIQ/NMI to trigger system state
	 * collection and reporting to the host, and one to reset the system. The second watchdog
	 * is scheduled slightly after the first to give the host enough time to retrieve system
	 * state.
	 */

#if defined(__ARM_ARCH_7A__) || defined(__ARM_ARCH_8A__)
	/* Configure the ARM CA7 Generic Timer to generate a hardware interrupt to the GIC. The GIC
	 * is configured to generate a FIQ (@see threadx_fiq_isr).
	 */
	if (timeout != WATCHDOG_DISABLE) {
		*((volatile uint32 *)&watchdog_upd_cnt) += 1;
		hnd_arm_gt_set_timer(ARM_GT_PHYSICAL_TIMER, (time_us_t)(timeout * 1000));
	} else {
		hnd_arm_gt_ack_timer(ARM_GT_PHYSICAL_TIMER);
	}
#endif /* __ARM_ARCH_7A__ || __ARM_ARCH_8A__ */

#ifndef THREADX_WATCHDOG_HW_DISABLE
	/* Schedule the hardware watchdog to reset the system slightly later */
	if (timeout != WATCHDOG_DISABLE) {
		timeout += WATCHDOG_RESET_DELAY_MS;
	}

	si_watchdog_ms(hnd_sih, timeout);
#endif /* THREADX_WATCHDOG_HW_DISABLE */
}

/**
 * Internal function for feeding the watchdog.
 *
 * @param thread	Pointer to target thread.
 * @param timeout	Timeout value (ms), or WATCHDOG_DISABLE (0).
 * @return		OSL_EXT_SUCCESS
 */

static osl_ext_status_t
watchdog_feed_internal(osl_ext_task_t *thread, time_ms_t timeout)
{
	TX_INTERRUPT_SAVE_AREA

	time_ms_t interval, now = OSL_SYSUPTIME();
	osl_ext_task_t *dead_thread;

	ASSERT(thread != NULL);
	ASSERT(thread->watchdog_timer == NULL || timeout != WATCHDOG_DISABLE);

	if (thread == watchdog_thread) {

		/* The main watchdog thread is the only thread that may access
		 * the watchdog hardware registers, all other threads are checked
		 * by the main watchdog thread.
		 */
		watchdog_set_timeout(watchdog_enabled ? timeout : WATCHDOG_DISABLE);

		WD_INFORM(("[%s] feeding watchdog, timeout=%ums\n",
			THREAD_NAMEPTR(thread), timeout));

		/* Fire the WD if a timeout is detected on any of the other threads */
		dead_thread = watchdog_check_threads();
		if (dead_thread != NULL) {
			watchdog_reason = dead_thread;

			printf(CI_ERROR_PREFIX "watchdog timeout detected in %s, "
				"last alive %ums ago\n" CI_ERROR_POSTFIX,
				THREAD_NAMEPTR(dead_thread), now - dead_thread->watchdog_last_ts);
			/* check for backplane errors */
			si_clear_backplane_to(hnd_sih);
			watchdog_dump_thread_state(dead_thread);

			if (watchdog_enabled) {
#ifdef RTE_CONS
				watchdog_set_timeout(WATCHDOG_REBOOT_DELAY_MS);
				hnd_cons_flush();
#else
				watchdog_set_timeout(WATCHDOG_REBOOT_NOW);
#endif /* RTE_CONS */
				hnd_infinite_loop();
			}
		}

		if (thread->watchdog_last_ts != 0) {
			interval = now - thread->watchdog_last_ts;
			thread->watchdog_max = MAX(thread->watchdog_max, interval);
		}
		thread->watchdog_last_ts = now;
	} else if (watchdog_thread != NULL) {
		if (timeout != WATCHDOG_DISABLE) {

			/* Calculate thread timeout in periods for easier checking
			 * by the main watchdog thread.
			 */

			TX_DISABLE

			ASSERT(watchdog_thread->watchdog_interval != 0);
			thread->watchdog_timeout = 1 +
				(timeout + watchdog_thread->watchdog_interval - 1) /
				watchdog_thread->watchdog_interval;

			TX_RESTORE

			WD_INFORM(("[%s] feeding watchdog, timeout=%ums\n",
				THREAD_NAMEPTR(thread),
				thread->watchdog_timeout * watchdog_thread->watchdog_interval));

			if (thread->watchdog_last_ts != 0) {
				interval = now - thread->watchdog_last_ts;
				thread->watchdog_max = MAX(thread->watchdog_max, interval);
			}
			thread->watchdog_last_ts = now;
		} else {
			thread->watchdog_timeout = 0;
			thread->watchdog_last_ts = 0;
		}
	}

	return OSL_EXT_SUCCESS;
}

/**
 * Watchdog timer callback.
 *
 * @param t	Pointer to timer
 */

static void
watchdog_timer_cb(bcm_timer_t *timer)
{
	osl_ext_task_t *thread = osl_ext_task_current();

	watchdog_feed_internal(thread, thread->watchdog_timeout);

	/* Run additional periodic checks */
	hnd_thread_check_os_stack();

	hnd_heap_healthcheck(OSL_SYSUPTIME());

#ifdef BCM_MEM_HEALTH_CHK
	rte_mem_healthcheck();
#endif /* BCM_MEM_HEALTH_CHK */
}

/**
 * Set or disable the watchdog timeout for the specified thread. Can't be used
 * for threads for with a timer-based watchdog is enabled.
 *
 * The specified thread must call this function before the timeout specified in the previous call
 * expires, or the watchdog will reset the system.
 *
 * @param thread	Pointer to target thread, or NULL for current thread.
 * @param timeout	Timeout value (ms), or WATCHDOG_DISABLE (0).
 * @return		OSL_EXT_SUCCESS on success, or OSL_EXT_ERROR if a
 *			timer-based watchdog is enabled for the specified thread.
 */

osl_ext_status_t
hnd_thread_watchdog_feed(osl_ext_task_t *thread, time_ms_t timeout)
{
	ASSERT_NOT_ISR(hnd_osh);

	if (thread == NULL) {
		thread = osl_ext_task_current();
	}

	/* Don't allow manual feeding of a timer-based watchdog */
	if (thread->watchdog_timer != NULL) {
		ASSERT(FALSE);
		return OSL_EXT_ERROR;
	}

	if (timeout != WATCHDOG_DISABLE) {
		timeout = MAX(timeout, WATCHDOG_MIN_TIMEOUT_MS);
	}

	return watchdog_feed_internal(thread, timeout);
}

/**
 * Initialize and start the system watchdog.
 *
 * This creates a timer-based watchdog that periodically feeds the hardware watchdog
 * checks the status of all other watchdog-enabled threads in the system.
 *
 * The specified @see interval determines the minimum timeout unit that will be used for
 * other threads.
 *
 * @param thread	Pointer to target thread.
 * @param interval	Watchdog feeding interval (ms).
 * @param timeout	Watchdog timeout (ms).
 * @return		OSL_EXT_SUCCESS on success.
 */

osl_ext_status_t
hnd_thread_watchdog_init(osl_ext_task_t *thread, time_ms_t interval, time_ms_t timeout)
{
	osl_ext_status_t status;

	ASSERT(thread != NULL);
	ASSERT(watchdog_thread == NULL);

	/* Initialization of the ARM CA7 Generic Timer for generating watchdog interrupts is
	 * done in @see hnd_thread_initialize.
	 */

	/* Mark the specified thread as the main watchdog thread */
	watchdog_thread = thread;

	/* Start timer-based watchdog */
	status = hnd_thread_watchdog_start(thread, interval, timeout);
	if (status == OSL_EXT_SUCCESS) {
		WD_INFORM(("[%s] set to watchdog thread\n", THREAD_NAMEPTR(thread)));
		watchdog_reason = thread;
	} else {
		watchdog_thread = NULL;
	}

	return status;
}

/**
 * Enable timer-driven watchdog feeding for the specified thread.
 *
 * A timer is created to call @see hnd_thread_watchdog_feed with the specified timeout value at
 * the specified interval. The timer is created using @see timer_create_ex and thus
 * @see hnd_thread_watchdog_feed is only called when the hardware watchdog timer, timer interrupt,
 * ThreadX timers, and the scheduler associated to the target thread are functioning correctly.
 *
 * @param thread	Pointer to target thread, or NULL for current thread.
 * @param interval	Watchdog feeding interval (ms).
 * @param timeout	Watchdog timeout (ms).
 * @return		OSL_EXT_SUCCESS on success.
 *
 * @note The specified thread must have been initialized for handling
 *	 events (@see hnd_thread_init_event_handling)
 */

osl_ext_status_t
hnd_thread_watchdog_start(osl_ext_task_t *thread, time_ms_t interval, time_ms_t timeout)
{
	ASSERT(interval != 0);
	ASSERT(timeout != 0);
	ASSERT(watchdog_thread != NULL);

	ASSERT_NOT_ISR(hnd_osh);

	if (thread == NULL) {
		thread = osl_ext_task_current();
	}

	/* Don't support calling this function multiple times for the same thread */
	if (thread->watchdog_timer != NULL) {
		ASSERT(FALSE);
		return OSL_EXT_ERROR;
	}

	/* Create a watchdog timer targetting the specified thread */
	thread->watchdog_timer = timer_create_ex(NULL, watchdog_timer_cb, NULL,
		TIMER_PRIORITY_DEFAULT, TIMER_MODE_NONE, thread);
	if (thread->watchdog_timer != NULL) {
		thread->watchdog_interval = MAX(interval, WATCHDOG_MIN_INTERVAL_MS);
		thread->watchdog_timeout  = MAX(timeout, WATCHDOG_MIN_TIMEOUT_MS) +
			/* */		    thread->watchdog_interval;

		WD_INFORM(("[%s] enable watchdog, interval=%u timeout=%u\n", THREAD_NAMEPTR(thread),
			thread->watchdog_interval, thread->watchdog_timeout));

		timer_start_ms(thread->watchdog_timer, thread->watchdog_interval, TRUE);
		watchdog_feed_internal(thread, thread->watchdog_timeout);
		printf("[%s] watchdog timeout set to %d ms\n", THREAD_NAMEPTR(thread),
			thread->watchdog_timeout);
		return OSL_EXT_SUCCESS;
	}

	return OSL_EXT_ERROR;
}

#if defined(BCMDBG) || defined(BCMDBG_ASSERT) || defined(WLTEST)

/**
 * System watchdog control.
 *
 * New watchdog state will become effective when the main watchdog timer fires, this
 * call should therefore not be used to disable the watchdog just before a blocking operation.
 *
 * @param enable	New state
 */

void
hnd_thread_watchdog_enable(bool enable)
{
	if (enable != watchdog_enabled) {
		WD_INFORM(("[%s] watchdog %sabled\n",
			CURRENT_THREAD_NAMEPTR, enable ? "en" : "dis"));
		watchdog_enabled = enable;
	}
}

#endif /* BCMDBG || BCMDBG_ASSERT WLTEST */

#else /* THREADX_WATCHDOG */

INLINE osl_ext_status_t
hnd_thread_watchdog_init(osl_ext_task_t *thread, time_ms_t interval, time_ms_t timeout)
{
	return OSL_EXT_SUCCESS;
}

INLINE osl_ext_status_t
hnd_thread_watchdog_start(osl_ext_task_t *thread, time_ms_t interval, time_ms_t timeout)
{
	return OSL_EXT_SUCCESS;
}

INLINE osl_ext_status_t
hnd_thread_watchdog_feed(osl_ext_task_t *thread, time_ms_t timeout)
{
	return OSL_EXT_SUCCESS;
}

INLINE void
hnd_thread_watchdog_enable(bool enable) {}

#endif /* THREADX_WATCHDOG */

/**
 * Get hardware timer value.
 *
 * @note For internal use by the ThreadX port. You should probably use OSL_SYSUPTIME_US to get
 *       the current system time.
 *
 * @return		Timer value in microseconds.
 */

time64_us_t
hnd_thread_get_hw_timer_us(void)
{
	return hnd_arm_gt_get_count();
}

/**
 * Set hardware timer timeout value.
 *
 * @param us		Timeout value in microseconds.
 */

void
hnd_thread_set_hw_timer(time_us_t us)
{
	/* Configure the EL1 virtual timer of the ARM Generic Timer to generate an interrupt
	 * at the specified time. This assumes the GT timer runs at 1MHz. The interrupt is
	 * handled in @see threadx_isr.
	 */
	hnd_arm_gt_set_timer(ARM_GT_VIRTUAL_TIMER, us);
}

/**
 * Acknowledge hardware timer.
 */

void
hnd_thread_ack_hw_timer(void)
{
	/* Acknowledge the EL1 virtual timer of the ARM Generic Timer */
	hnd_arm_gt_ack_timer(ARM_GT_VIRTUAL_TIMER);
}

/**
 * Get hardware timer interrupt status.
 *
 * @return		TRUE if an interrupt is pending.
 */

static bool
hnd_thread_get_hw_timer_status(void)
{
	return hnd_arm_gt_get_status(ARM_GT_VIRTUAL_TIMER);
}

#ifndef BCM_BUZZZ

/**
 * Entering idle
 *
 * @param sih		SI handle.
 */

static void
threadx_idle_enter(si_t *sih)
{
	BUZZZ_LVL3(THREADX_IDLE, 0);

#ifdef BCMDBG_CPU
	hnd_update_cpu_debug();
#endif

	threadx_low_power_enter();
}

#endif /* BCM_BUZZZ */

void
hnd_idle(si_t *sih)
{
#if defined(BCM_BUZZZ)

	/* idle_thread executes a busy burn loop without WFI.
	 * WFI may not be used with BUZZZ, as ARM-PMU counters stop counting
	 */
	while (TRUE); /* busy burn loop */

#else /* BCM_BUZZZ */

	TX_INTERRUPT_SAVE_AREA

	ASSERT(is_initialized == TRUE);

	while (TRUE) {
		if (!intstats_get_enabled(intstats_get_inst(NULL)) && !hnd_cpuutil_get_enabled()) {

			/* To avoid a race condition, interrupts are disabled while
			 * prepararing for low power mode and during WFI. The WFI
			 * instruction does not require interrupts to be enabled to
			 * wake the processor.
			 */

			TX_DISABLE
			threadx_idle_enter(sih);
			hnd_wait_irq(sih);
			TX_RESTORE

			/* Any pending interrupts will be handled here, and any worklets
			 * will be processed by other threads.
			 */
		}
	}
#endif /* BCM_BUZZZ */
}

/**
 * Do final ThreadX initialisation just before enabling interrupts.
 */

void
hnd_thread_initialize(void)
{
	ASSERT(is_initialized == FALSE);

#if defined(BCM_INTSTATS)
	/* Create some statistics objects for ThreadX */
	stats_threadx_isr = intstats_create(NULL, OBJ_TYPE_PRI_ISR,
		"threadx_isr", threadx_isr, NULL);
	stats_threadx_hw_timer_isr = intstats_create(NULL, OBJ_TYPE_FUNCTION,
		"threadx_hw_timer_isr", threadx_hw_timer_isr, stats_threadx_isr);
#endif /* BCM_INTSTATS */

#if defined(__ARM_ARCH_7A__) || defined(__ARM_ARCH_8A__)
	/* Initialize the ARM CA7 Generic Timer for driving the ThreadX software timers as well
	 * as generating the ThreadX watchdog interrupt. This assumes the microsecond timer in
	 * the PMU, which drives the GT, is configured to 1MHz.
	 */
	hnd_arm_gt_init(hnd_sih);
#endif /* __ARM_ARCH_7A__ || __ARM_ARCH_8A__ */

	is_initialized = TRUE;
}

/**
 * Associate a scheduler to a thread.
 *
 * @param thread	Thread pointer, or NULL to use current thread.
 * @param scheduler	Scheduler pointer.
 * @return		OSL_EXT_SUCCESS on success.
 */

osl_ext_status_t
hnd_thread_set_scheduler(osl_ext_task_t *thread, void *scheduler)
{
	/* Associate the scheduler to the current thread if none is specified */
	if (thread == NULL) {
		thread = osl_ext_task_current();
		ASSERT(thread != NULL);
	}

	ASSERT(scheduler != NULL);
	ASSERT(thread->scheduler == NULL);

	/* Associated scheduler can only be set once */
	if (scheduler != NULL && thread->scheduler == NULL) {
		thread->scheduler = scheduler;
		return OSL_EXT_SUCCESS;
	}

	return OSL_EXT_ERROR;
}

/**
 * Get the scheduler associated to the specified thread.
 *
 * @param thread	Thread pointer, or NULL to use current thread.
 * @return		Scheduler pointer, or NULLn if none associated.
 */

void*
hnd_thread_get_scheduler(osl_ext_task_t *thread)
{
	ASSERT(!(thread == NULL && in_isr(hnd_osh)));

	/* Get the scheduler associated to the current thread if none is specified */
	if (thread == NULL && !in_isr(hnd_osh)) {
		thread = osl_ext_task_current();
		ASSERT(thread != NULL);
	}

	return thread ? thread->scheduler : NULL;
}

#if defined(__ARM_ARCH_7A__) || defined(__ARM_ARCH_8A__)

/**
 * Fast interrupt handler.
 *
 * FIQ is generated from ARM CA7 Generic Timer. This handler runs in FIQ context with limited stack.
 *
 * @return	Nonzero to generate a trap.
 */

bool
BCMRAMFN(threadx_fiq_isr)(uint32 pc, uint32 spsr)
{
	worklet_t UNUSED_VAR *worklet = NULL;
	uint32 UNUSED_VAR fn_addr = 0;

	/* Store FIQ timestamp */
	fiq_timestamp = (uint32)OSL_SYSUPTIME_US();

#if defined(THREADX_WATCHDOG)
	watchdog_set_timeout(WATCHDOG_DISABLE);
#endif /* THREADX_WATCHDOG */

	/* PC contains address of instruction following the exception entry instruction, adjust */
	pc -= (spsr & ARM_MODE_THUMB) ? 2 : 4;

	printf(CI_ERROR_PREFIX "FIQ exception, ts=%u spsr=%08x pc=%08x" CI_ERROR_POSTFIX "\n",
		fiq_timestamp, spsr, pc);

#ifdef THREADX_WATCHDOG
	if (watchdog_reason != NULL) {
		printf(CI_ERROR_PREFIX "Watchdog timeout detected in %s",
			THREAD_NAMEPTR(watchdog_reason));

		worklet = THREAD_WORKLET(watchdog_reason);
		if (worklet != NULL) {
			fn_addr = (uint32)(uintptr)worklet_get_fn(worklet);
			printf(", worklet_id=%s worklet_ptr=" FORMAT_PTR " worklet_fn=" FORMAT_PTR,
				worklet_get_id(worklet), worklet, worklet_get_fn(worklet));
		}

		printf(CI_ERROR_POSTFIX "\n");
	}
#endif /* THREADX_WATCHDOG */

	btrace(NULL, BTRACE_EVT_CAT_ALL, BTRACE_EVT_TYPE_FAULT_FIQ,
		pc, spsr, btrace_get_id(worklet), btrace_get_id(fn_addr));
	btrace_flush(NULL, 100);

	/* Check for backplane errors */
	g_axi_timeout_status = si_clear_backplane_to(hnd_sih);

	/* Dump and store current interrupt status/mask register contents and disable interrupts */
	intr_handle_fatal(intr_get_inst(hnd_osh), TRUE);

	/* Generate trap */
	printf(CI_ERROR_PREFIX "Generating TRAP 7..." CI_ERROR_POSTFIX "\n");
	return TRUE;
}

#endif /* __ARM_ARCH_7A__ || __ARM_ARCH_8A__ */

/**
 * Hardware timer interrupt handler.
 */

static void
BCMRAMFN(threadx_hw_timer_isr)(void)
{
	intstats_notify_execute_start(stats_threadx_hw_timer_isr);

	btrace(NULL, BTRACE_EVT_CAT_INTRS_EXT, BTRACE_EVT_TYPE_INTR_TIMER_ISR_START);

	/* Update the software timers, run any timeouts, and schedule the next
	 * hardware interrupt.
	 */
	threadx_advance_time();
	threadx_schedule_timer();

	btrace(NULL, BTRACE_EVT_CAT_INTRS_EXT, BTRACE_EVT_TYPE_INTR_TIMER_ISR_END);

	intstats_notify_execute_end(stats_threadx_hw_timer_isr);
}

/**
 * Interrupt handler.
 *
 * This handler runs in IRQ context with limited stack.
 */

void
BCMRAMFN(threadx_isr)(void)
{
	uint32 sbflagst;
	osl_ext_task_t *thread = osl_ext_task_current();

	btrace(NULL, BTRACE_EVT_CAT_THREADS, BTRACE_EVT_TYPE_THREAD_SWITCH, BTRACE_THREAD_ISR);

	btrace(NULL, BTRACE_EVT_CAT_INTRS_EXT | BTRACE_EVT_CAT_THREADS,
		BTRACE_EVT_TYPE_INTR_MAIN_ISR_START);

	/* Leave low power mode. This function does nothing if we were not in low power mode */
	threadx_low_power_exit();

	intstats_notify_execute_start(stats_threadx_isr);
	intstats_notify_isr_enter(intstats_get_inst(NULL), thread);
	scheduler_notify_isr_enter(thread);

	/* Check if an interrupt from the ARM GT has occured. */
	if (hnd_thread_get_hw_timer_status()) {
		threadx_hw_timer_isr();
	}

	/* Read interrupt flags */
	sbflagst = si_intflag(hnd_sih);
	if (sbflagst != 0) {
		BUZZZ_LVL4(THREADX_CPU_ISR_ENT, 1, (uint32)sbflagst);

		/* For each active interrupt, run the registered ISR callback in interrupt context.
		 * If the ISR has a worklet registered for it, schedule it for execution by
		 * the target thread.
		 */
		intr_process_pri_interrupts(intr_get_inst(NULL), sbflagst);
	}

	scheduler_notify_isr_exit(thread);
	intstats_notify_isr_exit(intstats_get_inst(NULL), thread);
	intstats_notify_execute_end(stats_threadx_isr);

	btrace(NULL, BTRACE_EVT_CAT_INTRS_EXT | BTRACE_EVT_CAT_THREADS,
		BTRACE_EVT_TYPE_INTR_MAIN_ISR_END, 1);

	btrace(NULL, BTRACE_EVT_CAT_THREADS, BTRACE_EVT_TYPE_THREAD_SWITCH,
		btrace_get_thread_id(NULL, thread));

	BUZZZ_LVL4(THREADX_CPU_ISR_RTN, 0);
}

/**
 * Low-level initialization to handle all processor specific initialization issues.
 *
 * This function is called as part of ThreadX initialization. It runs with all interrupts
 * disabled, before the system is initialized and before the OS scheduler is started.
 */

void _tx_initialize_low_level(void)
{
}

/**
 * Create a thread.
 *
 * @param name		Pointer to thread string descriptor.
 * @param stack		Pointer to stack.
 * @param stack_size	Stack size in bytes.
 * @param priority	Abstract thread priority.
 * @param func		A pointer to the thread entry point function.
 * @param arg		Value passed into thread entry point function.
 * @param task		Pointer to location for storing thread handle.
 * @return		OSL_EXT_SUCCESS if the thread was created successfully.
 *
 * @note The specified thread function should call @see scheduler_run to start scheduling
 * worklets. A default thread function @see hnd_thread_default_implementation is available.
 */

osl_ext_status_t
hnd_thread_create(char* name, void *stack, unsigned int stack_size,
	osl_ext_task_priority_t priority, osl_ext_task_entry func, osl_ext_task_arg_t arg,
	osl_ext_task_t *task)
{
	osl_ext_status_t status;

	/* Highest priority reserved for main task during system initialization */
	ASSERT(priority < OSL_EXT_TASK_TIME_CRITICAL_PRIORITY);

	/* Create a task but don't start it yet */
	status = osl_ext_task_create_ex(name, stack, stack_size, priority, 0, func, arg,
		FALSE, task);
	if (status == OSL_EXT_SUCCESS) {
		ASSERT(task != NULL);

#if defined(BCM_INTSTATS)
		task->stats = intstats_create(NULL, OBJ_TYPE_THREAD, name, (void*)func, NULL);
#endif /* BCM_INTSTATS */

		/* Create a scheduler for executing worklets in the context of the new thread */
		if (scheduler_create_internal(hnd_osh, task, NULL, NULL, name) != NULL) {
			/* Start the thread */
			status = osl_ext_task_resume(task);
		} else {
			osl_ext_task_delete(task);
			status = OSL_EXT_ERROR;
		}
	}

	return status;
}

void * /* used by threadx_osl_ext.c, as callers may not use hnd_thread_create */
hnd_thread_cpuutil_bind(unsigned int thread_func)
{
	return HND_CPUUTIL_CONTEXT_GET(HND_CPUUTIL_CONTEXT_THR, thread_func);
}

/**
 * Start the scheduler associated to the the current thread, to be used by external callers.
 */

INLINE void
hnd_thread_run_scheduler(void)
{
	scheduler_run(scheduler_get_inst(hnd_osh, NULL));
}

/**
 * Default thread entry function.
 *
 * @param arg		Thread argument as specified in the call to hnd_thread_create().
 */

INLINE void
hnd_thread_default_implementation(osl_ext_task_arg_t arg)
{
	hnd_thread_run_scheduler();
}

/**
 * Register ThreadX command functions.
 */

void
BCMATTACHFN(hnd_thread_command_register)(void)
{
#if defined(THREADX_STATS)
	bcm_cmd_add_handler(hnd_osh, "threads", threads_cmd, NULL);
#endif /* THREADX_STATS */

#if defined(THREADX_WATCHDOG)
#if defined(BCMDBG) || defined(BCMDBG_ASSERT) || defined(WLTEST)
	bcm_cmd_add_handler(hnd_osh, "wd", watchdog_cmd, NULL);
#endif /* BCMDBG || BCMDBG_ASSERT || WLTEST */
#endif /* THREADX_WATCHDOG */
}

/**
 * Suspend current thread for the specified time.
 *
 * A thread may only sleep once the system is fully initialized and global interrupts
 * are enabled, as the system may enter low power mode and needs an interrupt
 * to wake up. If this function is called before initialization is complete, we spinwait
 * instead.
 *
 * @param us		Suspend time in MICROSECONDS.
 *
 * @note Suspension may be aborted by another thread, timer, or ISR.
 */

void
hnd_thread_sleep(time_us_t us)
{
	ASSERT_NOT_ISR(hnd_osh);

	if (is_initialized == TRUE) {
		us += threadx_low_power_time_since_update();

		/* Temporary disable preemption to make sure the hardware timer is
		 * rescheduled before yielding.
		 */
		_tx_thread_preempt_disable++;
		tx_thread_sleep((ULONG)OSL_USEC_TO_TICKS(us));
		threadx_schedule_timer();
		_tx_thread_preempt_disable--;
		tx_thread_relinquish();
	} else {
		OSL_DELAY(us);
	}
}

/**
 * Find a thread by name.
 *
 * @param name		Pointer to name.
 * @return		Pointer to thread, or NULL if not found.
 */

osl_ext_task_t*
hnd_thread_find_by_name(const char *name)
{
	TX_THREAD *thread = _tx_thread_created_ptr;
	do {
		if (strcmp(name, THREAD_NAMEPTR(thread)) == 0) {
			return (osl_ext_task_t*)thread;
		}
		thread = thread->tx_thread_created_next;
	} while (thread != _tx_thread_created_ptr);

	return NULL;
}

/* Generic hook into tx_thread_schedule.S, invoked on a context switch.
 * Avoid changes to a threadx source, and use _tx_execution_thread_enter with
 * TX_ENABLE_EXECUTION_CHANGE_NOTIFY.
 */
extern void _bcm_execution_thread_enter(TX_THREAD *thread_to_exec);

void BCM_BUZZZ_NOINSTR_FUNC
_bcm_execution_thread_enter(TX_THREAD *thread_to_exec)
{
	ASSERT(thread_to_exec != NULL);

#if defined(BCM_BUZZZ_FUNC) && defined(BCM_BUZZZ_STREAMING_BUILD)
#else /* ! (BCM_BUZZZ_FUNC && BCM_BUZZZ_STREAMING_BUILD) */

	/* Notify CPU Utilization tool of a thread thread context switch */
	HND_CPUUTIL_NOTIFY(HND_CPUUTIL_TRANS_THR_ENT, thread_to_exec->cpuutil);
#if defined(BCM_BUZZZ_THREADX)
#if (BCM_BUZZZ_LOG_LEVEL >= 3)
	{
		char name = *(THREAD_NAMEPTR(thread_to_exec)); /* first char in name */
		BUZZZ_LVL3(THREADX_SCHED_THREAD, 2,
			(uint32)name, THREAD_PRIO(thread_to_exec));
	}
#endif
#endif /* BCM_BUZZZ_THREADX */

#endif /* ! (BCM_BUZZZ_FUNC && BCM_BUZZZ_STREAMING_BUILD) */

	scheduler_notify_thread(current_thread, (osl_ext_task_t*)thread_to_exec);
	intstats_notify_thread(intstats_get_inst(NULL),
		current_thread, (osl_ext_task_t*)thread_to_exec);

	btrace(NULL, BTRACE_EVT_CAT_THREADS, BTRACE_EVT_TYPE_THREAD_SWITCH,
		btrace_get_thread_id(NULL, thread_to_exec));

	current_thread = thread_to_exec;
}
