/** \file bcm_intr_common.c
 *
 * Common interrupt management.
 *
 * See https://confluence.broadcom.net/display/BCAWLAN/Interrupt+services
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
 * $Id: bcm_intr_common.c 878689 2026-09-08 18:05:57Z $
 */

#include <typedefs.h>
#include <bcm_context.h>
#include <bcm_btrace.h>
#include <bcm_intr_mgmt_priv.h>

#define STATE_INVALID			0xdeaddead
#define STATE_UNKNOWN			0xffffffff

// #region Internal functions

/**
 * Calculate the current interrupt mask and write it to the hardware interrupt mask register.
 *
 * Writes the mask register based on the IRQ enable flag (@ref intr_irq_enable),
 * individual interrupt enable bits (@ref intr_enable), and individual interrupt mask
 * bits (@ref intr_mask).
 *
 * @note This is a template function for building concrete APIs.
 * @note Assumes caller holds interrupt management module lock, see @ref intr_module_lock().
 * @note This should be the only function writing to the hardware interrupt mask registers.
 *
 * @param core			Pointer to core interrupt context.
 * @param group_index		Core interrupt group index.
 */
static void
intr_sync_intmask(intr_core_t *core, uint group_index)
{
	intr_state_t *state = intr_get_state(core, group_index);
	uint32 intmask, intmask_current UNUSED_VAR;

	ASSERT_STATE_VALID(state);
	ASSERT(core->hal != NULL);

	intmask = state->irq_enabled & state->enabled & ~state->masked;

	INTR_TRACE_GROUP(core, group_index,
		("irq=%08x enabled=%08x masked=%08x intmask=%08x last=%08x\n",
		state->irq_enabled, state->enabled, state->masked, intmask, state->mask_last));

	if (intmask != state->mask_last) {

		btrace(core->osh, BTRACE_EVT_CAT_INTR_GROUPS, BTRACE_EVT_TYPE_INTR_SYNC,
			btrace_get_id(intr_get_group(core, group_index)),
			intmask, state->mask_last);

		/* Write hardware register and update software cached state. */
		(*core->hal->intmask_write)(core->hal_info, group_index, intmask);
		state->mask_last = intmask;
	}
}

/**
 * Reset interrupt status for the specified group.
 *
 * Clears pending state of all interrupts to have them ignored by any pending handler functions,
 * clears (acknowledges) hardware interrupt status, and unmasks (enables) interrupts.
 *
 * @note This is a template function for building concrete APIs.
 * @note Assumes caller holds interrupt management module lock, see @ref intr_module_lock().
 *
 * @param core			Pointer to core interrupt context.
 * @param group_index		Core interrupt group index.
 */
static void
intr_reset_internal(intr_core_t *core, uint group_index)
{
	intr_state_t *state = intr_get_state(core, group_index);

	ASSERT_STATE_VALID(state);

	/* Reset cached software state in case the core resets interrupt status or mask registers */
	state->status_last = STATE_UNKNOWN;	/* Not available */
	state->mask_last   = STATE_INVALID;	/* Force initial write */

	/* Instruct any pending handlers to ignore */
	intr_clear_pending(core, group_index, INTR_INTMASK_ALL);

	/* Reset hardware status and mask registers */
	intr_clear_status(core, group_index, INTR_INTMASK_ALL);
	intr_unmask(core, group_index, INTR_INTMASK_ALL);
}

// #endregion

// #region External functions

/**
 * Initialize interrupt group state.
 *
 * This function should be called before any other intr_* functions in this file.
 *
 * @param state			Pointer to software interrupt context.
 */
void
intr_state_init(intr_state_t *state)
{
	ASSERT(state != NULL);

	memset(state, 0, sizeof(intr_state_t));
	state->status_last  = STATE_UNKNOWN;		/* Not available */
	state->mask_last    = STATE_INVALID;		/* Force initial write */

#if defined(DONGLEBUILD)
	state->status_fatal = STATE_UNKNOWN;		/* Not available */
	state->mask_fatal   = STATE_UNKNOWN;		/* Not available */
#endif /* DONGLEBUILD */
}

/**
 * Set the IRQ enable flag.
 *
 * @note This is a template function for building concrete APIs.
 * @note The IRQ enable flag is clear upon system start, so needs to be explicitly set to
 *	 enable interrupts.
 * @note When the IRQ enable flag is set, interrupt generation is still subject to
 *	 individual interrupt enable bits (@ref intr_enable) and individual interrupt
 *	 mask bits (@ref intr_mask).
 *
 * @param core			Pointer to core interrupt context.
 * @param group_index		Core interrupt group index.
 * @return			TRUE if IRQs were previously enabled.
 */
bool
intr_irq_enable(intr_core_t *core, uint group_index)
{
	intr_state_t *state = intr_get_state(core, group_index);
	intr_module_lock_state_t saved;
	uint32 previous;

	ASSERT_STATE_VALID(state);

	intr_module_lock(core->instance, saved);

	previous = state->irq_enabled;

	INTR_TRACE_GROUP(core, group_index, ("previous=%08x\n", previous));

	btrace(core->osh, BTRACE_EVT_CAT_INTR_GROUPS, BTRACE_EVT_TYPE_INTR_IRQ_ENABLE,
		btrace_get_id(intr_get_group(core, group_index)));

	/* Update IRQ enable flag */
	state->irq_enabled = INTR_INTMASK_ALL;
	intr_sync_intmask(core, group_index);

	intr_module_unlock(core->instance, saved);

	return previous != 0;
}

/**
 * Clear the IRQ enable flag.
 *
 * @note This is a template function for building concrete APIs.
 * @note The IRQ enable flag is clear upon system start, so needs to be explicitly set to
 *	 enable interrupts.
 *
 * @param core			Pointer to core interrupt context.
 * @param group_index		Core interrupt group index.
 * @param cancel		TRUE to cancel pending handler functions.
 * @return			TRUE if IRQs were previously enabled.
 */
bool
intr_irq_disable(intr_core_t *core, uint group_index, bool cancel)
{
	intr_state_t *state = intr_get_state(core, group_index);
	intr_module_lock_state_t saved;
	uint32 previous;

	ASSERT_STATE_VALID(state);

	intr_module_lock(core->instance, saved);

	previous = state->irq_enabled;

	INTR_TRACE_GROUP(core, group_index, ("previous=%08x\n", previous));

	btrace(core->osh, BTRACE_EVT_CAT_INTR_GROUPS, BTRACE_EVT_TYPE_INTR_IRQ_DISABLE,
		btrace_get_id(intr_get_group(core, group_index)));

	/* Update IRQ enable flag */
	state->irq_enabled = 0;
	intr_sync_intmask(core, group_index);

#if defined(DONGLEBUILD)
	if (cancel) {
		/* Clear pending state to tell any scheduled handler functions to ignore */
		intr_clear_pending(core, group_index, INTR_INTMASK_ALL);
	}
#endif /* DONGLEBUILD */

	intr_module_unlock(core->instance, saved);

	return previous != 0;
}

/**
 * Get the IRQ enable flag.
 *
 * @note This is a template function for building concrete APIs.
 * @note Performs an unlocked read of group IRQ state. The return value is a momentary snapshot
 *	 and subject to concurrency races if changed asynchronously.
 * @note Querying IRQ enable state to conditionally enable or disable interrupts without holding
 *	 the lock is subject to race conditions. Call @ref intr_irq_enable() or
 *	 @ref intr_irq_disable() directly and unconditionally, as both functions are atomic,
 *	 idempotent, and safe NOPs if the IRQ group is already in the requested state. For atomic
 *	 check-and-act sequences, acquire the module lock (see @ref intr_module_lock()).
 *
 * @param core			Pointer to core interrupt context.
 * @param group_index		Core interrupt group index.
 * @return			IRQ enable flag.
 */
bool
intr_get_irq_enabled(intr_core_t *core, uint group_index)
{
	intr_state_t *state = intr_get_state(core, group_index);

	ASSERT_STATE_VALID(state);

	return state->irq_enabled != 0;
}

/**
 * Enable handling of individual interrupts.
 *
 * Enabling an interrupt makes it visible to the rest of the interrupt management layer.
 *
 * @note This is a template function for building concrete APIs.
 * @note Individual interrupt enable bits are clear upon system start.
 * @note When enabled, interrupt generation is still subject to the IRQ enable flag
 *	 (@ref intr_irq_enable) and individual interrupt mask bits
 *	 (@ref intr_mask).
 *
 * @param core			Pointer to core interrupt context.
 * @param group_index		Core interrupt group index.
 * @param interrupts		Interrupts to enable.
 * @return			Previously enabled interrupts.
 */
uint32
intr_enable(intr_core_t *core, uint group_index, uint32 interrupts)
{
	intr_state_t *state = intr_get_state(core, group_index);
	intr_module_lock_state_t saved;
	uint32 previous;

	ASSERT_STATE_VALID(state);
	ASSERT(interrupts != 0);

	intr_module_lock(core->instance, saved);

	previous = state->enabled;

	INTR_TRACE_GROUP(core, group_index, ("interrupts=%08x prev=%08x\n",
		interrupts, state->enabled));

	btrace(core->osh, BTRACE_EVT_CAT_INTR_GROUPS, BTRACE_EVT_TYPE_INTR_ENABLE,
		btrace_get_id(intr_get_group(core, group_index)), interrupts);

	/* Update enabled interrupts */
	state->enabled |= interrupts;
	intr_sync_intmask(core, group_index);

	intr_module_unlock(core->instance, saved);

	return previous;
}

/**
 * Disable handling of individual interrupts.
 *
 * Disabling an interrupt makes it invisible to the rest of the interrupt management layer.
 *
 * @note This is a template function for building concrete APIs.
 * @note Individual interrupt enable bits are clear upon system start.
 *
 * @param core			Pointer to core interrupt context.
 * @param group_index		Core interrupt group index.
 * @param interrupts		Interrupts to disable.
 * @return			Previously enabled interrupts.
 */
uint32
intr_disable(intr_core_t *core, uint group_index, uint32 interrupts)
{
	intr_state_t *state = intr_get_state(core, group_index);
	intr_module_lock_state_t saved;
	uint32 previous;

	ASSERT_STATE_VALID(state);
	ASSERT(interrupts != 0);

	intr_module_lock(core->instance, saved);

	previous = state->enabled;

	INTR_TRACE_GROUP(core, group_index, ("interrupts=%08x\n", interrupts));

	btrace(core->osh, BTRACE_EVT_CAT_INTR_GROUPS, BTRACE_EVT_TYPE_INTR_DISABLE,
		btrace_get_id(intr_get_group(core, group_index)), interrupts);

	/* Update enabled interrupts */
	state->enabled &= ~interrupts;
	intr_sync_intmask(core, group_index);

	/* Clear pending state to tell any scheduled handler functions to ignore */
	intr_clear_pending(core, group_index, interrupts);

	intr_module_unlock(core->instance, saved);

	return previous;
}

/**
 * Get the currently handled interrupts.
 *
 * @note This is a template function for building concrete APIs.
 * @note Performs an unlocked read of enabled interrupts. The return value is a momentary snapshot
 *	 and subject to concurrency races if interrupts are modified asynchronously.
 * @note Querying enabled interrupts to conditionally enable or disable handling without holding
 *	 the lock is subject to race conditions. Call @ref intr_enable() or @ref intr_disable()
 *	 directly and unconditionally, as both functions are atomic, idempotent, and safe NOPs if
 *	 interrupts are already in the requested state. For atomic check-and-act sequences, acquire
 *	 the module lock (see @ref intr_module_lock()).
 *
 * @param core			Pointer to core interrupt context.
 * @param group_index		Core interrupt group index.
 * @return			Enabled interrupts.
 */
uint32
intr_get_enabled(intr_core_t *core, uint group_index)
{
	intr_state_t *state = intr_get_state(core, group_index);

	ASSERT_STATE_VALID(state);

	return state->enabled;
}

/**
 * Process pending interrupts.
 *
 * This function retrieves pending interrupts and looks up the associated handlers that were
 * registered during startup (@ref intr_register), and then invokes any ISRs
 * and/or schedules execution of any handler functions.
 *
 * @note This is a template function for building concrete APIs.
 * @note Assumes caller holds interrupt management module lock, see @ref intr_module_lock().
 * @note Assumes interrupt context (must be called from ISR).
 *
 * @param core			Pointer to core interrupt context.
 * @param group_index		Core interrupt group index.
 * @return			Interrupts for which a handler function was scheduled.
 */
uint32
intr_process(intr_core_t *core, uint group_index)
{
	intr_state_t *state = intr_get_state(core, group_index);
	uint32 intstatus = 0, scheduled = 0, pending = 0, clear;

	if (core->instance == NULL) {
		/* No need to process interrupts if group is not in use */
		INTR_TRACE_GROUP(core, group_index, ("not initialized\n"));
		return 0;
	}

	ASSERT(core->primary_handler.core != NULL);	/* No primary handler registered */
	ASSERT_INTR_MODULE_LOCKED_EX(core->instance, core, group_index, 0);
	ASSERT_STATE_VALID(state);
#if !defined(CM3390)
	ASSERT_IN_ISR(core->osh);
#endif /* !CM3390 */

	if (state->enabled == 0) {
		/* No need to process interrupts if none are enabled */
		INTR_TRACE_GROUP(core, group_index, ("not enabled\n"));
		return 0;
	}

	if (state->irq_enabled == FALSE) {
		/* Don't process interrupts if not irq_enabled */
		INTR_TRACE_GROUP(core, group_index, ("not irq_enabled\n"));
		return 0;
	}

	INTR_TRACE_GROUP(core, group_index, ("processing\n"));

	/* Verify state is valid */
	INTR_ERROR_GROUP_IF(core, group_index, !IS_SUBSET_OF(state->pending, state->enabled),
		("invalid state, pending=%08x enabled=%08x\n", state->pending, state->enabled));
	INTR_ERROR_GROUP_IF(core, group_index, !IS_SUBSET_OF(state->pending, state->masked),
		("invalid state, pending=%08x masked=%08x\n", state->pending, state->masked));

	ASSERT(IS_SUBSET_OF(state->pending, state->enabled));	/* Pending is subset of enabled */
	ASSERT(IS_SUBSET_OF(state->pending, state->masked));	/* Pending is subset of masked */

	intstatus = intr_get_status(core, group_index, FALSE);
	if (intstatus != 0) {

		INTR_TRACE_GROUP(core, group_index,
			("raw=%08x enabled=%08x masked=%08x pending=%08x intstatus=%08x\n",
			intstatus, state->enabled, state->masked, state->pending,
			intstatus & ~state->masked));

		btrace(core->osh, BTRACE_EVT_CAT_INTR_GROUPS, BTRACE_EVT_TYPE_INTR_PROCESS,
			btrace_get_id(intr_get_group(core, group_index)),
			intstatus, state->enabled, state->masked, state->pending,
			intstatus & ~state->masked);

		/* Ignore masked interrupts */
		intstatus &= ~state->masked;

		if (intstatus == 0) {
			/* No interrupts to process */
			return 0;
		}

		/* Claim this interrupt */
		intr_claim_interrupt(core->osh);

		/* Verify new interrupts are not already pending */
		ASSERT(!OVERLAPS(intstatus, state->pending));

		/* Invoke secondary ISRs and schedule secondary worklets */
		intr_process_sec_interrupts(core, group_index, intstatus, &scheduled, &pending);

		/* We normally can't find pending interrupts here because all pending
		 * interrupts are masked and should therefore not be indicated in the
		 * current interrupt status.
		 *
		 * However, resetting an interrupt group through @ref intr_reset or
		 * @ref intr_reset_all will clear masked and pending interrupt state but will
		 * not cancel execution of any secondary worklets. Once the secondary worklet
		 * is executed, it will find pending state being zero and suppress the
		 * calling of the registered handler function.
		 *
		 * Handle this case by treating interrupts for which handlers are pending
		 * as newly scheduled interrupts.
		 */
		scheduled |= pending;

		if (scheduled != 0) {
			/* Update pending interrupts for newly scheduled worklets */
			intr_set_pending(core, group_index, intstatus & scheduled);

			/* Mask interrupts for which a new worklet was scheduled */
			intr_mask(core, group_index, scheduled);
		}

		if (intr_get_group(core, group_index)->flags & INTR_GROUP_FLAG_CLEAR_EARLY) {
			/* The interrupt group has the CLEAR_EARLY flag set, clear all interrupts
			 * now instead of at the start of execution of the associated worklets.
			 */
			intr_clear_status(core, group_index, intstatus);
		} else {
			/* Only clear interrupts for which no worklets were scheduled. Other
			 * interrupts will be cleared at the start of execution of the associated
			 * worklets (@ref handle_worklet_for_intr).
			 */
			clear = (intstatus & ~scheduled);
			if (clear != 0) {
				intr_clear_status(core, group_index, clear);
			}
		}
	}

	return scheduled;
}

/**
 * Manually trigger interrupt processing for specified interrupts, without taking the
 * interrupt management module lock.
 *
 * This function looks up the handlers that were registered during startup
 * (@ref intr_register) and then schedules execution of any handler functions.
 *
 * @note This is a template function for building concrete APIs.
 * @note Assumes caller holds interrupt management module lock, see @ref intr_module_lock().
 * @note Registered ISRs are NOT invoked.
 * @note Will schedule handler functions irrespective of whether corresponding
 *	 interrupts are enabled.
 *
 * @see intr_trigger()
 *
 * @param core			Pointer to core interrupt context.
 * @param group_index		Core interrupt group index.
 * @param interrupts		Interrupts for which to schedule handler functions.
 * @return			Interrupts for which a handler function was scheduled.
 */
uint32
intr_trigger_nolock(intr_core_t *core, uint group_index, uint32 interrupts)
{
	intr_state_t *state = intr_get_state(core, group_index);
	uint32 scheduled = 0, pending = 0;

	ASSERT_INTR_MODULE_LOCKED_EX(core->instance, core, group_index, interrupts);
	ASSERT_STATE_VALID(state);
	ASSERT(interrupts != 0);

	INTR_TRACE_GROUP(core, group_index, ("interrupts=%08x\n", interrupts));

	btrace(core->osh, BTRACE_EVT_CAT_INTRS_EXT, BTRACE_EVT_TYPE_INTR_TRIGGER_START,
		interrupts, btrace_get_id(intr_get_group(core, group_index)), state->pending);

	/* Only trigger interrupt processing if not already pending */
	if (!IS_SUBSET_OF(interrupts, state->pending)) {

		/* Schedule secondary worklets */
		intr_schedule_sec_handlers(core, group_index, interrupts, &scheduled, &pending);

		/* Resetting an interrupt group through @ref intr_reset or @ref intr_reset_all will
		 * clear masked and pending interrupt state but will not cancel execution of any
		 * secondary worklets. Once the secondary worklet is executed, it will find pending
		 * interrupt state being zero and suppress the calling of the registered handler
		 * function.
		 *
		 * Handle this case by treating interrupts for which handlers are pending as newly
		 * scheduled interrupts.
		 */
		scheduled |= pending;

		if (scheduled != 0) {
			/* Update pending interrupts for newly scheduled worklets */
			intr_set_pending(core, group_index, interrupts & scheduled);

			/* Mask interrupts for which a new worklet was scheduled */
			intr_mask(core, group_index, scheduled);
		}

		/* Verify pending interrupts are masked */
		ASSERT(IS_SUBSET_OF(state->pending, state->masked));
	}

	btrace(core->osh, BTRACE_EVT_CAT_INTRS_EXT, BTRACE_EVT_TYPE_INTR_TRIGGER_END,
		scheduled, pending);

	return scheduled & interrupts;
}

/**
 * Manually trigger interrupt processing for specified interrupts.
 *
 * This function looks up the handlers that were registered during startup
 * (@ref intr_register) and then schedules execution of any handler functions.
 *
 * @note This is a template function for building concrete APIs.
 * @note Registered ISRs are NOT invoked.
 * @note Will schedule handler functions irrespective of whether corresponding
 *	 interrupts are enabled.
 *
 * @see intr_trigger_nolock()
 *
 * @param core			Pointer to core interrupt context.
 * @param group_index		Core interrupt group index.
 * @param interrupts		Interrupts for which to schedule handler functions.
 * @return			Interrupts for which a handler function was scheduled.
 */
uint32
intr_trigger(intr_core_t *core, uint group_index, uint32 interrupts)
{
	intr_module_lock_state_t saved;
	uint32 scheduled;

	ASSERT(core != NULL);

	intr_module_lock(core->instance, saved);

	scheduled = intr_trigger_nolock(core, group_index, interrupts);

	intr_module_unlock(core->instance, saved);

	return scheduled;
}

/**
 * Cancel any pending handler functions scheduled for processing the specified interrupts.
 *
 * This function will only clear pending state of the specified interrupts, and not
 * clear (acknowledge) hardware interrupt status or unmask (enable) interrupts.
 *
 * - If the group was configured with INTR_GROUP_FLAG_RAW, interrupt handlers for cancelled
 *   interrupts are still invoked.
 * - In all other cases, the interrupt handler will unmask (enable) interrupts.
 *
 * @note This is a template function for building concrete APIs.
 *
 * @param core			Pointer to core interrupt context.
 * @param group_index		Core interrupt group index.
 * @param interrupts		Interrupts for which to cancel handler functions.
 * @return			Cancelled interrupts.
 */
uint32
intr_cancel(intr_core_t *core, uint group_index, uint32 interrupts)
{
	uint32 pending;
	intr_module_lock_state_t saved;

	ASSERT(core != NULL);
	ASSERT(interrupts != 0);

	INTR_TRACE_GROUP(core, group_index, ("cancelling, interrupts=%08x\n", interrupts));

	btrace(core->osh, BTRACE_EVT_CAT_INTR_GROUPS, BTRACE_EVT_TYPE_INTR_CANCEL,
		btrace_get_id(intr_get_group(core, group_index)), interrupts);

	intr_module_lock(core->instance, saved);

	pending = intr_get_pending(core, group_index);
	if (pending != 0) {
		/* Instruct any pending handlers to ignore */
		intr_clear_pending(core, group_index, interrupts);
	}

	intr_module_unlock(core->instance, saved);

	return pending & interrupts;
}

/**
 * Cancel the primary handler function.
 *
 * @note This is a template function for building concrete APIs.
 *
 * @param core			Pointer to core interrupt context.
 * @return			FALSE if the handler was being executed at the time of the call.
 */
bool
intr_cancel_primary(intr_core_t *core)
{
	ASSERT(core != NULL);

	if (core->primary_handler.worklet != NULL) {
		INTR_TRACE_CORE(core, ("cancelling primary\n"));
		return worklet_cancel(core->primary_handler.worklet);
	}

	return TRUE;
}

/**
 * Ensure a previous bus operation has completed.
 *
 * Due to bus level write buffering, on systems based on AHB or AHB Lite bus a dummy read through
 * the bus bridge may be needed to ensure the bus bridge has completed the previous operation.
 *
 * @note This is a template function for building concrete APIs.
 *
 * @param core			Pointer to core interrupt context.
 * @param group_index		Core interrupt group index.
 */
void
intr_sync(intr_core_t *core, uint group_index)
{
	ASSERT(core != NULL);
	ASSERT(core->hal != NULL);

	DMB();
	(void)(*core->hal->intstatus_read)(core->hal_info, group_index);
}

/**
 * Enable tracing for the interrupt management module.
 *
 * @note This is a template function for building concrete APIs.
 *
 * @param instance		Pointer to interrupt management module instance.
 * @param enable		TRUE to enable tracing.
 */
void
intr_module_trace(intr_instance_t *instance, bool enable)
{
#if defined(BCM_INTR_TRACING)
	ASSERT(instance != NULL);
	instance->flags = enable ?
		(instance->flags | INTR_MODULE_FLAG_TRACE) :
		(instance->flags & ~INTR_MODULE_FLAG_TRACE);
#endif /* BCM_INTR_TRACING */
}

/**
 * Enable tracing for the specified core.
 *
 * @note This is a template function for building concrete APIs.
 *
 * @param core			Pointer to core interrupt context.
 * @param enable		TRUE to enable tracing.
 */
void
intr_core_trace(intr_core_t *core, bool enable)
{
#if defined(BCM_INTR_TRACING)
	ASSERT(core != NULL);
	core->flags = enable ?
		(core->flags | INTR_CORE_FLAG_TRACE) :
		(core->flags & ~INTR_CORE_FLAG_TRACE);
#endif /* BCM_INTR_TRACING */
}

/**
 * Enable tracing for the specified interrupt context.
 *
 * @note This is a template function for building concrete APIs.
 *
 * @param core			Pointer to core interrupt context.
 * @param group_index		Core interrupt group index.
 * @param enable		TRUE to enable tracing.
 */
void
intr_group_trace(intr_core_t *core, uint group_index, bool enable)
{
#if defined(BCM_INTR_TRACING)
	intr_group_t *group = intr_get_group(core, group_index);

	ASSERT(group != NULL);
	group->flags = enable ?
		(group->flags | INTR_GROUP_FLAG_TRACE) :
		(group->flags & ~INTR_GROUP_FLAG_TRACE);
#endif /* BCM_INTR_TRACING */
}

// #endregion

// #region Extended API, use with care

/**
 * Get the current hardware interrupt status, ignoring disabled interrupts.
 *
 * @note This is a template function for building concrete APIs.
 * @note Assumes caller holds interrupt management module lock, see @ref intr_module_lock().
 *
 * @param core			Pointer to core interrupt context.
 * @param group_index		Core interrupt group index.
 * @param clear			TRUE to also clear active interrupts.
 * @return			Active interrupt status.
 */
uint32
intr_get_status(intr_core_t *core, uint group_index, bool clear)
{
	intr_state_t *state = intr_get_state(core, group_index);
	uint32 intstatus;

	ASSERT_INTR_MODULE_LOCKED_EX(core->instance, core, group_index, 0);
	ASSERT_STATE_VALID(state);
	ASSERT(core->hal != NULL);

	/* Read current interrupt status */
	intstatus = (*core->hal->intstatus_read)(core->hal_info, group_index);

	INTR_TRACE_GROUP(core, group_index, ("raw=%08x enabled=%08x intstatus=%08x\n",
		intstatus, state->enabled, intstatus & state->enabled));

	btrace(core->osh, BTRACE_EVT_CAT_INTR_GROUPS, BTRACE_EVT_TYPE_INTR_GET_INTSTATUS,
		btrace_get_id(intr_get_group(core, group_index)),
		intstatus, state->enabled, intstatus & state->enabled);

	/* Ignore disabled interrupts */
	intstatus &= state->enabled;

	if (intstatus != 0 && clear == TRUE) {
		intr_clear_status(core, group_index, intstatus);
	}

	state->status_last = intstatus;

	return intstatus;
}

/**
 * Clear (acknowledge) hardware interrupt status.
 *
 * @note This is a template function for building concrete APIs.
 * @note Assumes caller holds interrupt management module lock, see @ref intr_module_lock().
 * @note This should be the only function writing to the hardware interrupt status registers.
 *
 * @param core			Pointer to core interrupt context.
 * @param group_index		Core interrupt group index.
 * @param interrupts		Interrupts to clear.
 */
void
intr_clear_status(intr_core_t *core, uint group_index, uint32 interrupts)
{
	intr_state_t *state = intr_get_state(core, group_index);
	intr_group_t *group = intr_get_group(core, group_index);

	ASSERT_INTR_MODULE_LOCKED_EX(core->instance, core, group_index, interrupts);
	ASSERT_STATE_VALID(state);
	ASSERT(interrupts != 0);
	ASSERT(core->hal != NULL);

	INTR_TRACE_GROUP(core, group_index, ("interrupts=%08x raw=%08x\n",
		interrupts & state->enabled, interrupts));

	btrace(core->osh, BTRACE_EVT_CAT_INTR_GROUPS, BTRACE_EVT_TYPE_INTR_CLEAR_INTSTATUS,
		btrace_get_id(intr_get_group(core, group_index)), interrupts);

	interrupts &= state->enabled;
	if (interrupts != 0) {
		/* Clear interrupt status register */
		(*core->hal->intstatus_write)(core->hal_info, group_index, interrupts);

		if (group->flags & INTR_GROUP_FLAG_SYNC) {
			/* Ensure bus operation has completed */
			intr_sync(core, group_index);
		}
	}
}

/**
 * Mask (disable) individual interrupts.
 *
 * @note This is a template function for building concrete APIs.
 * @note Assumes caller holds interrupt management module lock, see @ref intr_module_lock().
 * @note Individual interrupt mask bits are clear upon system start, allowing interrupts to
 *	 be generated.
 *
 * @param core			Pointer to core interrupt context.
 * @param group_index		Core interrupt group index.
 * @param interrupts		Interrupts to mask.
 */
void
intr_mask(intr_core_t *core, uint group_index, uint32 interrupts)
{
	intr_state_t *state = intr_get_state(core, group_index);

	ASSERT_INTR_MODULE_LOCKED_EX(core->instance, core, group_index, interrupts);
	ASSERT_STATE_VALID(state);
	ASSERT(interrupts != 0);

	INTR_TRACE_GROUP(core, group_index, ("interrupts=%08x\n", interrupts));

	btrace(core->osh, BTRACE_EVT_CAT_INTR_GROUPS, BTRACE_EVT_TYPE_INTR_MASK,
		btrace_get_id(intr_get_group(core, group_index)),
		interrupts, state->masked | interrupts);

	/* Update masked interrupts */
	state->masked |= interrupts;
	intr_sync_intmask(core, group_index);
}

/**
 * Unmask (enable) individual interrupts.
 *
 * @note This is a template function for building concrete APIs.
 * @note Assumes caller holds interrupt management module lock, see @ref intr_module_lock().
 * @note Individual interrupt mask bits are clear upon system start.
 * @note When unmasked, interrupt generation is still subject to the IRQ enable flag
 *	 (@ref intr_irq_enable) and individual interrupt enable bits
 *	 (@ref intr_enable).
 *
 * @param core			Pointer to core interrupt context.
 * @param group_index		Core interrupt group index.
 * @param interrupts		Interrupts to unmask.
 */
void
intr_unmask(intr_core_t *core, uint group_index, uint32 interrupts)
{
	intr_state_t *state = intr_get_state(core, group_index);

	ASSERT_INTR_MODULE_LOCKED_EX(core->instance, core, group_index, interrupts);
	ASSERT_STATE_VALID(state);
	ASSERT(interrupts != 0);

	INTR_TRACE_GROUP(core, group_index, ("interrupts=%08x\n", interrupts));

	btrace(core->osh, BTRACE_EVT_CAT_INTR_GROUPS, BTRACE_EVT_TYPE_INTR_UNMASK,
		btrace_get_id(intr_get_group(core, group_index)),
		interrupts, state->masked & ~interrupts);

	/* Update masked interrupts */
	state->masked &= ~interrupts;
	intr_sync_intmask(core, group_index);
}

/**
 * Get the currently masked (disabled) interrupts.
 *
 * @note This is a template function for building concrete APIs.
 * @note Performs an unlocked read of masked interrupts. The return value is a momentary snapshot
 *	 and subject to concurrency races if masks change asynchronously.
 * @note Querying masked interrupts to conditionally mask or unmask without holding the lock is
 *	 subject to race conditions. Call @ref intr_mask() or @ref intr_unmask() directly under the
 *	 module lock (see @ref intr_module_lock()), as both functions are atomic, idempotent, and
 *	 safe NOPs if masks are already in the requested state.
 *
 * @param core			Pointer to core interrupt context.
 * @param group_index		Core interrupt group index.
 * @return			Masked interrupts.
 */
uint32
intr_get_masked(intr_core_t *core, uint group_index)
{
	intr_state_t *state = intr_get_state(core, group_index);

	ASSERT_STATE_VALID(state);

	return state->masked;
}

/**
 * Mark individual interrupts as pending.
 *
 * Pending state indicates which interrupts are to be handled by their associated
 * handler functions.
 *
 * @note This is a template function for building concrete APIs.
 * @note Assumes caller holds interrupt management module lock, see @ref intr_module_lock().
 *
 * @param core			Pointer to core interrupt context.
 * @param group_index		Core interrupt group index.
 * @param interrupts		Interrupts to mark as pending.
 */
void
intr_set_pending(intr_core_t *core, uint group_index, uint32 interrupts)
{
	intr_state_t *state = intr_get_state(core, group_index);

	ASSERT_INTR_MODULE_LOCKED_EX(core->instance, core, group_index, interrupts);
	ASSERT_STATE_VALID(state);
	ASSERT(interrupts != 0);

	INTR_TRACE_GROUP(core, group_index, ("interrupts=%08x\n", interrupts));

	btrace(core->osh, BTRACE_EVT_CAT_INTR_GROUPS, BTRACE_EVT_TYPE_INTR_SET_PENDING,
		btrace_get_id(intr_get_group(core, group_index)),
		interrupts, state->pending | interrupts);

	/* Update pending interrupt status */
	state->pending |= interrupts;
}

/**
 * Mark individual interrupts as non-pending.
 *
 * Pending state indicates which interrupts are to be handled by their associated
 * handler functions.
 *
 * @note This is a template function for building concrete APIs.
 * @note Assumes caller holds interrupt management module lock, see @ref intr_module_lock().
 *
 * @param core			Pointer to core interrupt context.
 * @param group_index		Core interrupt group index.
 * @param interrupts		Interrupts to mark as non-pending.
 */
void
intr_clear_pending(intr_core_t *core, uint group_index, uint32 interrupts)
{
	intr_state_t *state = intr_get_state(core, group_index);

	ASSERT_INTR_MODULE_LOCKED_EX(core->instance, core, group_index, interrupts);
	ASSERT_STATE_VALID(state);
	ASSERT(interrupts != 0);

	INTR_TRACE_GROUP(core, group_index, ("interrupts=%08x\n", interrupts));

	btrace(core->osh, BTRACE_EVT_CAT_INTR_GROUPS, BTRACE_EVT_TYPE_INTR_CLEAR_PENDING,
		btrace_get_id(intr_get_group(core, group_index)),
		interrupts, state->pending & ~interrupts);

	/* Update pending interrupt status */
	state->pending &= ~interrupts;
}

/**
 * Get the currently pending interrupts.
 *
 * Pending state indicates which interrupts are to be handled by their associated handler
 * functions. Note that interrupts are marked as pending after any associated ISRs have been
 * executed, so this function cannot be used to get the current status in an ISR. Instead, the
 * intstatus argument should be used.
 *
 * @note This is a template function for building concrete APIs.
 * @note Performs an unlocked read of pending interrupts. The return value is a momentary snapshot
 *	 and subject to concurrency races.
 * @note Tracking pending interrupts in external flags within client structures creates state drift
 *	 and synchronization hazards as hardware and ISR activity update asynchronously.
 *
 * @param core			Pointer to core interrupt context.
 * @param group_index		Core interrupt group index.
 * @return			Pending interrupts.
 */
uint32
intr_get_pending(intr_core_t *core, uint group_index)
{
	intr_state_t *state = intr_get_state(core, group_index);

	ASSERT_STATE_VALID(state);

	return state->pending;
}

/**
 * Reset interrupt status for the specified group.
 *
 * Clears pending state of all interrupts to have them ignored by any pending handler functions,
 * clears (acknowledges) hardware interrupt status, and unmasks (enables) interrupts.
 *
 * @note This is a template function for building concrete APIs.
 *
 * @param core			Pointer to core interrupt context.
 * @param group_index		Core interrupt group index.
 */
void
intr_reset(intr_core_t *core, uint group_index)
{
	intr_module_lock_state_t saved;

	INTR_TRACE_GROUP(core, group_index, ("resetting\n"));

	intr_module_lock(core->instance, saved);

	intr_reset_internal(core, group_index);

	intr_module_unlock(core->instance, saved);
}

/**
 * Reset interrupt status for all groups associated with the specified core.
 *
 * Clears pending state of all interrupts to have them ignored by any pending handler functions,
 * cancels any pending primary handlers, clears (acknowledges) hardware interrupt status, and
 * unmasks (enables) interrupts.
 *
 * @note This is a template function for building concrete APIs.
 *
 * @param core			Pointer to core interrupt context.
 */
void
intr_reset_all(intr_core_t *core)
{
	intr_module_lock_state_t saved;
	uint group_index;

	INTR_TRACE_CORE(core, ("resetting\n"));

	intr_module_lock(core->instance, saved);

	for (group_index = 0; group_index < core->group_count; group_index++) {
		if (intr_get_group(core, group_index)->initialized) {
			INTR_TRACE_GROUP(core, group_index, ("resetting\n"));
			intr_reset_internal(core, group_index);
		}
	}

	intr_cancel_primary(core);

	intr_module_unlock(core->instance, saved);
}

// #endregion
