/** \file bcm_context.c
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
 * $Id: bcm_context.c 859784 2025-08-15 16:55:54Z $
 */

#include <typedefs.h>
#include <bcm_globals.h>
#include <bcm_btrace.h>
#include <bcm_context.h>

#if defined(DONGLEBUILD)
#include <rte.h>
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
 * Consider using @see ASSERT_IN_ISR and @see ASSERT_NOT_ISR instead.
 *
 * @param osh		Pointer to OS handle. This value is currently unused.
 * @return		TRUE if in interrupt context.
 */

INLINE bool BTRACE_NOINSTR_FUNC
in_isr(osl_t *osh)
{
#if defined(DONGLEBUILD)
	return get_arm_mode() == ARM_MODE_IRQ;
#else /* DONGLEBUILD */
	return in_irq() != 0;
#endif /* DONGLEBUILD */
}

/**
 * Query whether the caller runs in abort (ABT) context.
 *
 * Consider using @see ASSERT_IN_ABT and @see ASSERT_NOT_ABT instead.
 *
 * @return		TRUE if in abort context.
 */

INLINE bool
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
 * WL interupts are disabled at the core level.
 *
 * Consider using @see ASSERT_NO_INTERRUPTS.
 *
 * @param osh		Pointer to OS handle. This value is only used in NIC driver model.
 * @return		TRUE if interrupts are disabled.
 */

INLINE bool
no_interrupts(osl_t *osh)
{
	ASSERT(osh != NULL);

	return int_is_locked(osh) || !(intr_source_get_enabled(osh) & INTR_SOURCE_MAC);
}

/**
 * Query whether the caller runs in a non-interruptable (safe) context.
 *
 * For FD, non-interruptable context means the caller either executes in interrupt context,
 * that ARM interrupts are disabled, or global core interrupts are disabled.
 *
 * For NIC, non-interruptable context means the caller either executes in interrupt context,
 * the perimeter lock (@see WL_LOCK) is taken, or global core interrupts are disabled.
 *
 * Consider using @see ASSERT_NOT_INTERRUPTABLE.
 *
 * @param osh		Pointer to OS handle. This value is only used in NIC driver model.
 * @return		TRUE if the caller runs in a non-interruptable context.
 */

INLINE bool
not_interruptable(osl_t *osh)
{
	return in_isr(osh) || no_interrupts(osh);
}

/**
 * Check stack integrity.
 *
 * @note Only supported on FD.
 *
 * @param osh		Pointer to OS handle.
 */

INLINE void
assert_stack_state(osl_t *osh)
{
#if defined(DONGLEBUILD)
	hnd_thread_check_os_stack();
#endif /* DONGLEBUILD */
}

/**
 * Query whether the caller runs in S3 scheduler context.
 *
 * @param osh		Pointer to OS handle.
 * @return		TRUE if in S3 context.
 */
INLINE bool
in_scheduler(osl_t *osh)
{
#if defined(DONGLEBUILD)
	/* Assume all threads run an S3 instance */
	return !in_isr(osh);
#else
	return !in_isr(osh) && globals(osh)->scheduler_thread == current;
#endif
}
