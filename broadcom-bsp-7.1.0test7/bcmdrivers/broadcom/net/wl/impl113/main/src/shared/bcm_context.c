/** \file bcm_context.c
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
 * $Id: bcm_context.c 878763 2026-09-09 14:48:43Z $
 */

#if !defined(DONGLEBUILD)
#include <linux/version.h>
#include <linuxver.h>
#if LINUX_VERSION_CODE >= KERNEL_VERSION(6, 18, 0)
#include <linux/panic.h>
#endif /* LINUX_VERSION_CODE >= KERNEL_VERSION(6, 18, 0) */
extern int oops_in_progress;
#endif /* !DONGLEBUILD */
#include <typedefs.h>
#include <bcm_globals.h>
#include <bcm_btrace.h>
#include <bcm_context.h>

#if defined(DONGLEBUILD)
#include <rte.h>
#include <rte_trap.h>
#endif /* DONGLEBUILD */

/* Enable to generate TRAP on errors */
// #define TRAP_ON_ERRORS

#if defined(TRAP_ON_ERRORS)
#define CONDITIONAL_ASSERT(x)		ASSERT(x)
#else
#define CONDITIONAL_ASSERT(x)
#endif

#if defined(DONGLEBUILD)
#if !(defined(__ARM_ARCH_7A__) || defined(__ARM_ARCH_8A__))
#error "ARM context checking not supported on this platform"
#endif /* !(__ARM_ARCH_7A__ || __ARM_ARCH_8A__) */
#endif /* DONGLEBUILD */

/*
 *
 * External functions
 *
 */

/**
 * Query whether the caller runs in interrupt (IRQ) context.
 *
 * Consider using @ref ASSERT_IN_ISR and @ref ASSERT_NOT_ISR instead.
 *
 * @param osh		Pointer to OS handle. This value is currently unused.
 * @return		TRUE if in interrupt context.
 */
bool BTRACE_NOINSTR_FUNC
in_isr(osl_t *osh)
{
#if defined(DONGLEBUILD)
	return get_arm_mode() == ARM_MODE_IRQ;
#else /* DONGLEBUILD */
	return in_irq() != 0;
#endif /* DONGLEBUILD */
}

/**
 * Query whether the caller runs in crash/oops/panic context.
 *
 * @note When this function returns TRUE, the system is in an unstable, inconsistent
 *	 state and is in the process of halting or generating a crash dump. Normal
 *	 execution rules and safety guarantees do not apply.
 *
 * Critical considerations for accessing hardware (e.g., PCIe config) in this context:
 * - Serialization: Avoid acquiring spinlocks or mutexes. The lock owner may be the
 *   thread that just crashed, which will lead to a deadlock during the panic handler.
 * - Hardware State: The crash may have been caused by a hardware failure (e.g., PCIe
 *   link-down or TLP error). Read operations may return 0xFFFFFFFF (Master Abort).
 *   Code must be defensive and not assume valid register contents.
 * - IOMMU/DMA Context: Memory translation layers may be disabled or in flux. PCIe
 *   access relying on IOMMU translation may fail or cause secondary oopses.
 * - Interrupt Latency & Deadlocks: The system may be in NMI context or have interrupts
 *   entirely disabled. If it is an oops (rather than a full panic), other cores might
 *   still be active. Operations triggering secondary interrupts (like timeouts) could
 *   lead to secondary crashes.
 *
 * @param osh		Pointer to OS handle. This value is currently unused.
 * @return		TRUE if in crash/oops/panic context.
 */
bool BTRACE_NOINSTR_FUNC
in_panic(osl_t *osh)
{
#if defined(DONGLEBUILD)
	return hnd_trap_in_progress();
#else /* !DONGLEBUILD */
#if LINUX_VERSION_CODE >= KERNEL_VERSION(6, 18, 0)
	/* panic_on_this_cpu() is exported in v6.18+ and provides a precise, CPU-local
	 * check for whether the current CPU is executing the panic handler. READ_ONCE on
	 * the global oops_in_progress adds best-effort coverage for non-fatal oops events
	 * that do not escalate to a full panic (e.g. CONFIG_PANIC_ON_OOPS not set).
	 * READ_ONCE is required because oops_in_progress is written by another CPU without
	 * any lock this function observes, so a plain read would be a data race.
	 */
	return panic_on_this_cpu() || READ_ONCE(oops_in_progress) != 0;
#else /* LINUX_VERSION_CODE >= KERNEL_VERSION(6, 18, 0) */
	/* On kernels older than v6.18, oops_in_progress is the best-effort catch-all
	 * because it is set by both the oops and panic paths and is universally available.
	 * this_cpu_in_panic() was introduced in v6.8 and is more precise, but it was never
	 * exported and therefore cannot be used in a kernel module.
	 * READ_ONCE is required because oops_in_progress is written by another CPU without
	 * any lock this function observes, so a plain read would be a data race.
	 */
	return READ_ONCE(oops_in_progress) != 0;
#endif /* LINUX_VERSION_CODE >= KERNEL_VERSION(6, 18, 0) */
#endif /* !DONGLEBUILD */
}

/**
 * Query whether the caller runs in abort (ABT) context.
 *
 * Consider using @ref ASSERT_IN_ABT and @ref ASSERT_NOT_ABT instead.
 *
 * @return		TRUE if in abort context.
 */
bool
in_abt(void)
{
#if defined(DONGLEBUILD)
	return get_arm_mode() == ARM_MODE_ABT;
#else /* DONGLEBUILD */
	return FALSE;
#endif /* DONGLEBUILD */
}

/**
 * Query whether interrupts are disabled.
 *
 * This means the internal lock is taken (FD: ARM IRQs masked, NIC: spin_lock_irq) or
 * WL interrupts are disabled at the core level.
 *
 * Consider using @ref ASSERT_NO_INTERRUPTS.
 *
 * @param osh		Pointer to OS handle. This value is only used in NIC driver model.
 * @return		TRUE if interrupts are disabled.
 */
bool
no_interrupts(osl_t *osh)
{
	ASSERT(osh != NULL);

	return int_is_locked(osh) || !(intr_source_get_enabled(osh) & INTR_SOURCE_MAC);
}

/**
 * Query whether the caller runs in a non-interruptable (safe) context.
 *
 * For FD, non-interruptable context means the caller either executes in interrupt context,
 * ARM interrupts are disabled, or global core interrupts are disabled.
 *
 * For NIC, non-interruptable context means the caller either executes in interrupt context,
 * the perimeter lock (see @ref WL_LOCK) is taken, or global core interrupts are disabled.
 *
 * Consider using @ref ASSERT_NOT_INTERRUPTABLE.
 *
 * @param osh		Pointer to OS handle. This value is only used in NIC driver model.
 * @return		TRUE if the caller runs in a non-interruptable context.
 */
bool
not_interruptable(osl_t *osh)
{
	return in_isr(osh) || no_interrupts(osh);
}

#if defined(BCMDBG)

/**
 * Verify that the caller runs in interrupt (IRQ) context.
 *
 * Consider using @ref ASSERT_IN_ISR instead.
 *
 * @param osh		Pointer to OS handle. This value is currently unused.
 * @param function	Pointer to calling function name.
 * @param id		Pointer to calling context.
 */
void
assert_in_isr(osl_t *osh, const char *function, const char *id)
{
	if (in_isr(osh) == FALSE) {
		printf(CI_ERROR_PREFIX "ISR context check failed in %s, "
			"thread=%s id=%s" CI_ERROR_POSTFIX "\n",
			function, CURRENT_THREAD_NAMEPTR, id);
		CONDITIONAL_ASSERT(0);
	}
}

/**
 * Verify that the caller runs in process context.
 *
 * Consider using @ref ASSERT_NOT_ISR instead.
 *
 * @param osh		Pointer to OS handle. This value is currently unused.
 * @param function	Pointer to calling function name.
 * @param id		Pointer to calling context.
 */
void
assert_not_isr(osl_t *osh, const char *function, const char *id)
{
	if (in_isr(osh) == TRUE) {
		printf(CI_ERROR_PREFIX "process context check failed in %s, "
			"thread=%s id=%s" CI_ERROR_POSTFIX "\n",
			function, CURRENT_THREAD_NAMEPTR, id);
		CONDITIONAL_ASSERT(0);
	}
}

/**
 * Verify that the caller does not run in interrupt (IRQ) context, unless in panic.
 *
 * Consider using @ref ASSERT_NOT_ISR_OR_PANIC.
 *
 * @param osh		Pointer to OS handle. This value is only used in NIC driver model.
 * @param function	Pointer to calling function name.
 * @param id		Pointer to calling context.
 */
void
assert_not_isr_or_panic(osl_t *osh, const char *function, const char *id)
{
	if (in_isr(osh) == TRUE && in_panic(osh) == FALSE) {
		printf(CI_ERROR_PREFIX "process context check failed in %s, "
			"thread=%s id=%s" CI_ERROR_POSTFIX "\n",
			function, CURRENT_THREAD_NAMEPTR, id);
		CONDITIONAL_ASSERT(0);
	}
}

/**
 * Verify that interrupts are disabled.
 *
 * Consider using @ref ASSERT_NO_INTERRUPTS.
 *
 * @param osh		Pointer to OS handle. This value is only used in NIC driver model.
 * @param function	Pointer to calling function name.
 * @param id		Pointer to calling context.
 */
void
assert_no_interrupts(osl_t *osh, const char *function, const char *id)
{
	if (no_interrupts(osh) == FALSE) {
		printf(CI_ERROR_PREFIX "no-interrupts check failed in %s, "
			"thread=%s id=%s" CI_ERROR_POSTFIX "\n",
			function, CURRENT_THREAD_NAMEPTR, id);
		CONDITIONAL_ASSERT(0);
	}
}

/**
 * Verify that the caller runs in a non-interruptable (safe) context.
 *
 * Consider using @ref ASSERT_NOT_INTERRUPTABLE.
 *
 * @param osh		Pointer to OS handle. This value is only used in NIC driver model.
 * @param function	Pointer to calling function name.
 * @param id		Pointer to calling context.
 * @param data		Optional debug data.
 */
void
assert_not_interruptable(osl_t *osh, const char *function, const char *id, uint32 data)
{
	if (not_interruptable(osh) == FALSE) {
#if !defined(BCMQT)
		printf(CI_ERROR_PREFIX "non-interruptable check failed in %s, "
			"thread=%s, id=%s data=%08x" CI_ERROR_POSTFIX "\n",
			function, CURRENT_THREAD_NAMEPTR, id, data);
#endif
		CONDITIONAL_ASSERT(0);
	}
}

/**
 * Verify that the caller holds a lock.
 *
 * Consider using @ref ASSERT_LOCKED.
 *
 * @param locked	TRUE if lock is held.
 * @param function	Pointer to calling function name.
 * @param id		Pointer to calling context.
 * @param data		Optional debug data.
 */
void
assert_locked(bool locked, const char *function, const char *id, uint32 data)
{
	if (!locked) {
		printf(CI_ERROR_PREFIX "lock check failed in %s, thread=%s id=%s data=%08x"
			CI_ERROR_POSTFIX "\n",
			function, CURRENT_THREAD_NAMEPTR, id, data);
		CONDITIONAL_ASSERT(0);
	}
}

/**
 * Start reentrancy check.
 *
 * An ASSERT will be generated if code between @ref reentrancy_check_start and
 * @ref reentrancy_check_end is re-entered by the same thread, another thread, or an ISR.
 *
 * Consider using @ref OSL_REENTRANCY_CHECK_START instead.
 *
 * @param count		Pointer to counter variable, see @ref OSL_REENTRANCY_CHECK_SAVE_AREA.
 * @param function	Pointer to calling function name.
 */
void
reentrancy_check_start(int *count, const char *function)
{
	ASSERT(count != NULL);

	if (*count != 0) {
		printf(CI_ERROR_PREFIX "reentrancy check failed in %s, "
			"thread=%s count=%d" CI_ERROR_POSTFIX "\n",
			function, CURRENT_THREAD_NAMEPTR, *count);
		CONDITIONAL_ASSERT(0);
	}

	(*count)++;
}

/**
 * End reentrancy check.
 *
 * Consider using @ref OSL_REENTRANCY_CHECK_END instead.
 *
 * @param count		Pointer to counter variable, see @ref OSL_REENTRANCY_CHECK_SAVE_AREA.
 * @param function	Pointer to calling function name.
 */
void
reentrancy_check_end(int *count, const char *function)
{
	ASSERT(count != NULL);

	if (*count < 1) {
		printf(CI_ERROR_PREFIX "reentrancy check failed in %s, "
			"thread=%s count=%d" CI_ERROR_POSTFIX "\n",
			function, CURRENT_THREAD_NAMEPTR, *count);
		CONDITIONAL_ASSERT(0);
	}

	(*count)--;
}

#endif /* BCMDBG */

/**
 * Query whether the caller runs in S3 scheduler context.
 *
 * @param osh		Pointer to OS handle.
 * @return		TRUE if in S3 context.
 */
bool
in_scheduler(osl_t *osh)
{
#if defined(DONGLEBUILD)
	/* Assume all threads run an S3 instance */
	return !in_isr(osh);
#else
	return !in_isr(osh) && globals(osh)->scheduler_thread == current;
#endif
}
