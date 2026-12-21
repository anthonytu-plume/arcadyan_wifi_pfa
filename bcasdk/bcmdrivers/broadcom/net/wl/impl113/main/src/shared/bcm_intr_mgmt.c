/** \file bcm_intr_mgmt.c
 *
 * Interrupt management module.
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
 * $Id: bcm_intr_mgmt.c 878689 2026-09-08 18:05:57Z $
 */

#include <typedefs.h>
#include <bcmutils.h>
#include <bcm_globals.h>
#include <bcm_context.h>
#include <bcm_cmd.h>
#include <bcm_intr_mgmt_priv.h>
#include <bcm_intstats_priv.h>
#include <bcm_btrace.h>
#include <hndsoc.h>

#if defined(BCM_BUZZZ)
#include <bcm_buzzz.h>
#endif

#define ASSERT_GROUP_VALID(group)	ASSERT((group) != NULL && (group)->initialized)

static uint32 intr_hal_null_intmask_read(void *hal_info, uint group_index) { return 0; }
static void   intr_hal_null_intmask_write(void *hal_info, uint group_index, uint32 value) { }
static uint32 intr_hal_null_intstatus_read(void *hal_info, uint group_index) { return 0; }
static void   intr_hal_null_intstatus_write(void *hal_info, uint group_index, uint32 value) { }

/* NULL HAL instance */
intr_hal_t intr_hal_null = {
	intr_hal_null_intmask_read,
	intr_hal_null_intmask_write,
	intr_hal_null_intstatus_read,
	intr_hal_null_intstatus_write
};

// #region Command handlers

#if defined(BCM_INTR_CMDS)

/**
 * Handle 'intr status' sub-command.
 *
 * @note Assumes caller holds interrupt management module lock, see @ref intr_module_lock().
 *
 * @param instance	Pointer to interrupt management module instance.
 * @param buf		Pointer to response buffer for command output.
 */
static void
BCMPAGEABLEFN(intr_status_cmd)(intr_instance_t *instance, struct bcmstrbuf *buf)
{
	intr_core_t *core;
	intr_state_t *state;
	intr_group_t *group;
	uint group_index;
	uint32 intstatus, intmask, active;

	ASSERT(instance != NULL);

	bcm_bprintf(buf,
		"%-12s %-20s %4s %3s %8s %8s %8s %8s %8s %8s | "
		"%8s %8s %8s\n",
		"CORE", "GROUP", "FLAG", "IRQ", "ENABLED", "UNHNDLED",
		"MASKED", "PENDING", "INTSTAT", "INTMASK",
		"INTSTAT", "INTMASK", "ACTIVE");

	core = instance->cores;
	while (core != NULL) {
		for (group_index = 0; group_index < core->group_count; group_index++) {
			state = intr_get_state(core, group_index);
			group = intr_get_group(core, group_index);
			if (group->initialized == FALSE) {
				continue;
			}

			intstatus = (*core->hal->intstatus_read)(core->hal_info, group_index);
			intmask   = (*core->hal->intmask_read)(core->hal_info, group_index);
			active    = intstatus & intmask;

			bcm_bprintf(buf,
				"%-12s %-20s 0x%02x %3u %08x %08x %08x %08x %08x %08x | "
				"%08x %08x %08x%s%s\n",
				intr_get_core_id(core), intr_get_group_id(core, group_index),
				group->flags, state->irq_enabled != 0, state->enabled,
				state->enabled & ~group->intmask,
				state->masked, state->pending, state->status_last, state->mask_last,
				intstatus, intmask, active,
				active ? " ACTIVE" : "",
				state->mask_last != intmask ? " MISMATCH" : "");
		}
		core = core->next;
	}
}

/**
 * Handle 'intr handlers' sub-command.
 *
 * @note Assumes caller holds interrupt management module lock, see @ref intr_module_lock().
 *
 * @param instance	Pointer to interrupt management module instance.
 * @param buf		Pointer to response buffer for command output.
 */
static void
BCMPAGEABLEFN(intr_handlers_cmd)(intr_instance_t *instance, struct bcmstrbuf *buf)
{
	intr_core_t *core;
	intr_group_t *intr_group;
	intr_handler_pri_t *primary;
	intr_handler_t *secondary;
	uint group_index;

	ASSERT(instance != NULL);

	bcm_bprintf(buf, "%-10s %-14s %-20s %4s %8s %s\n",
		"CORE", "TYPE", "GROUP", "FLAG", "INTMASK", "TARGET");

	core = instance->cores;
	while (core != NULL) {
		if (core->primary_handler.core != NULL) {
			primary = &core->primary_handler;
			if (primary->isr.fn != NULL) {
				bcm_bprintf(buf, "%-10s %-14s %20s %4s %08x [%p] %s\n",
					intr_get_core_id(core), "PRI_ISR", "", "",
					primary->intmask,
					primary->isr.fn,
					primary->isr.id);
			}
			if (primary->worklet != NULL) {
				bcm_bprintf(buf, "%-10s %-14s %20s %4s %08x [%p] %s%s\n",
					intr_get_core_id(core), "PRI_HANDLER", "", "",
					primary->intmask,
					worklet_get_fn(primary->worklet),
					primary->isr.fn != NULL ? " " : "",
					worklet_get_id(primary->worklet));
			}
		}

		for (group_index = 0; group_index < core->group_count; group_index++) {
			intr_group = &core->group[group_index];
			secondary = intr_group->handlers;
			while (secondary != NULL) {
				if (secondary->isr.fn != NULL) {
					bcm_bprintf(buf, "%-10s %-14s %-20s %4s %08x [%p]  %s\n",
						intr_get_core_id(core), "SEC_ISR",
						intr_get_group_id(core, group_index), "",
						secondary->intmask,
						secondary->isr.fn,
						secondary->isr.id);
				}
				if (secondary->worklet != NULL) {
					bcm_bprintf(buf,
						"%-10s %-14s %-20s 0x%02x %08x [%p]  %s%s\n",
						intr_get_core_id(core), "SEC_HANDLER",
						intr_get_group_id(core, group_index),
						secondary->flags,
						secondary->intmask,
						secondary->handler.fn,
						secondary->isr.fn != NULL ? " " : "",
						worklet_get_id(secondary->worklet));
				}
				secondary = secondary->next;
			}
		}

		core = core->next;
	}
}

#if defined(BCM_BTRACE)

/**
 * Get trace metadata for the interrupt management module.
 *
 * @param instance	Pointer to interrupt management module instance.
 * @param buf		Pointer to response buffer for command output.
 */
static void
BCMPAGEABLEFN(intr_tracedata_cmd)(intr_instance_t *instance, struct bcmstrbuf *buf)
{
	intr_core_t *core;
	uint group_index;

	ASSERT(instance != NULL);

	btrace_tracedata_header(instance->osh, "intr", buf);

	core = instance->cores;
	while (core != NULL) {
		bcm_bprintf(buf, "%08x intr_core %s\n",
			btrace_get_id(core), intr_get_core_id(core));
		for (group_index = 0; group_index < core->group_count; group_index++) {
			if (intr_get_group(core, group_index)->initialized) {
				bcm_bprintf(buf, "%08x intr_group %s\n",
					btrace_get_id(intr_get_group(core, group_index)),
					intr_get_group_id(core, group_index));
			}
		}
		core = core->next;
	}
}

#endif /* BCM_BTRACE */

#if defined(BCM_INTR_TRACING)

/**
 * Handle 'intr trace' sub-command.
 *
 * @note Assumes caller holds interrupt management module lock, see @ref intr_module_lock().
 *
 * @param instance	Pointer to interrupt management module instance.
 * @param argc		Argument count passed to the command.
 * @param argv		Pointer to array of argument strings.
 * @param buf		Pointer to response buffer for command output.
 */
static void
BCMPAGEABLEFN(intr_cmd_trace)(intr_instance_t *instance, uint argc, char **argv,
	struct bcmstrbuf *buf)
{
	intr_core_t *core;
	intr_group_t *group;
	bool enable;
	const char *id = NULL;

	ASSERT(instance != NULL);

	if (bcm_cmd_is_cry_for_help(argc-1, argv+1, TRUE, TRUE)) {
		bcm_bprintf(buf, "usage: %s %s {module|core:<name>|group:<name>} [off]\n",
			argv[0], argv[1]);
		return;
	}

	if (argc <= 2) {
		bcm_bprintf(buf, "trace target parameter is required\n");
		return;
	}

	argc -= 2;
	argv += 2;

	enable = !bcm_cmd_has_option(argc, argv, "off", NULL);

	if (bcm_cmd_has_option(argc, argv, "module", NULL)) {
		intr_module_trace(instance, enable);
		bcm_bprintf(buf, "module trace %s\n", enable ? "ON" : "OFF");
	} else if (bcm_cmd_has_option_str(argc, argv, "core", &id) && id != NULL) {
		core = intr_find_core(instance, id);
		if (core != NULL) {
			intr_core_trace(core, enable);
			bcm_bprintf(buf, "core %s trace %s\n", id, enable ? "ON" : "OFF");
		} else {
			bcm_bprintf(buf, "core %s not found\n", id);
		}
	} else if (bcm_cmd_has_option_str(argc, argv, "group", &id) && id != NULL) {
		group = intr_find_group(instance, id);
		if (group != NULL) {
			intr_group_trace(group->core, group->group_index, enable);
			bcm_bprintf(buf, "group %s trace %s\n", id, enable ? "ON" : "OFF");
		} else {
			bcm_bprintf(buf, "group %s not found\n", id);
		}
	} else {
		bcm_bprintf(buf, "no instance, core, or group specified\n");
	}
}

#endif /* BCM_INTR_TRACING */

/**
 * Handle 'intr' command.
 *
 * intr status
 *	Show interrupt management module status including interrupt counts,
 *	enabled/disabled state, and pending interrupts for all cores and groups.
 *
 * intr handlers
 *	Display registered interrupt handlers showing core, group, type,
 *	interrupt mask, and target function for each handler.
 *
 * intr trace {module|core:<name>|group:<name>} [off]
 *	Enable or disable interrupt tracing for the specified module, core,
 *	or interrupt group. Use 'off' to disable tracing.
 *
 * intr tracedata
 *	Display current interrupt trace data and statistics.
 *
 * intr sim set group:<name> value:<hex_value>
 *	Set simulated interrupt bits for the specified group. The value
 *	is a hexadecimal bitmask of interrupts to simulate.
 *
 * intr sim go
 *	Trigger interrupt simulation using previously set interrupt bits.
 *
 * intr sim clear
 *	Clear all previously set interrupt simulation bits.
 *
 * @param context	Pointer to context as specified when registering with @ref
 *			bcm_cmd_add_handler.
 * @param argc		Argument count passed to the command.
 * @param argv		Pointer to array of argument strings.
 * @param buf		Pointer to response buffer for command output.
 * @return		BCME_OK on success.
 */
static int
BCMPAGEABLEFN(intr_cmd)(void *context, uint argc, char **argv, struct bcmstrbuf *buf)
{
	intr_instance_t *instance = (intr_instance_t*)context;
	intr_module_lock_state_t saved;

	intr_module_lock(instance, saved);

	if (!bcm_cmd_is_cry_for_help(argc, argv, FALSE, TRUE)) {
		if (bcm_cmd_is_arg(argc, argv, 1, "status")) {
			intr_status_cmd(instance, buf);
		} else if (bcm_cmd_is_arg(argc, argv, 1, "handlers")) {
			intr_handlers_cmd(instance, buf);
#if defined(BCM_INTR_TRACING)
		} else if (bcm_cmd_is_arg(argc, argv, 1, "trace")) {
			intr_cmd_trace(instance, argc, argv, buf);
#endif /* BCM_INTR_TRACING */
#if defined(BCM_BTRACE)
		} else if (bcm_cmd_is_arg(argc, argv, 1, "tracedata")) {
			intr_tracedata_cmd(instance, buf);
#endif /* BCM_BTRACE */
		} else {
			bcm_bprintf(buf, "unknown command\n");
		}
	} else {
		bcm_bprintf(buf, "usage: %s {status|handlers|trace|tracedata}\n", argv[0]);
	}

	intr_module_unlock(instance, saved);

	return BCME_OK;
}

#endif /* BCM_INTR_CMDS */

// #endregion

// #region Internal functions

/**
 * Handle the worklet for an interrupt.
 *
 * This function will be called in the context of the worklet target thread.
 *
 * @param cbdata	Pointer to interrupt handler.
 * @return		TRUE to reschedule.
 */
static bool
handle_worklet_for_intr(void *cbdata)
{
	intr_handler_t *handler = (intr_handler_t*)cbdata;
	intr_module_lock_state_t saved;
	intr_group_t *group;
	intr_core_t *core;
	uint group_index;
	uint32 pending = 0, intstatus = 0, reschedule = 0;
	bool reschedule_worklet = FALSE;

	ASSERT(handler != NULL);
	ASSERT(handler->group != NULL);
	ASSERT(handler->group->core != NULL);

	group       = handler->group;
	group_index = group->group_index;
	core        = handler->group->core;

	/* If the handler has the RAW flag set, directly call the registered callback function
	 * without doing any interrupt state management.
	 */
	if (handler->flags & INTR_HANDLER_FLAG_RAW) {
		return (*handler->handler.fn)(INTR_INTSTATUS_INVALID, handler->handler.cbdata) != 0;
	}

	intr_module_lock(core->instance, saved);

#if defined(BCM_BUZZZ)
	BUZZZ_LVL3(HND_WORKLET_ENT, 1, (uint32)(uintptr)(handler->handler.fn));
#endif

	/* Get pending interrupts for this handler */
	pending = intr_get_pending(core, group_index) & handler->intmask;

	/* If the handler has the UPDATE flag set, update the pending interrupt state for
	 * this handler to catch any interrupts that arrived late. Note that this only
	 * has any effect for handlers that handle multiple interrupts.
	 */
	if (handler->flags & INTR_HANDLER_FLAG_UPDATE) {
		intstatus = intr_get_status(core, group_index, FALSE);
		intstatus &= handler->intmask;
		intstatus &= ~pending;
		if (intstatus != 0) {
			intr_set_pending(core, group_index, intstatus);
			pending |= intstatus;
		}
	}

	btrace(core->osh, BTRACE_EVT_CAT_INTR_GROUPS, BTRACE_EVT_TYPE_INTR_WORKLET_START,
		btrace_get_id(group), pending);

	INTR_TRACE_GROUP(core, group_index,
		("intmask=%08x updated=%08x pending=%08x\n", handler->intmask, intstatus, pending));
	INTR_TRACE_GROUP_IF(core, group_index, (pending == 0), ("no pending interrupts\n"));

	if (pending != 0) {
		/* Verify all interrupts associated with this worklet are masked */
		ASSERT(IS_SUBSET_OF(handler->intmask, intr_get_state(core, group_index)->masked));

		if (group->flags & INTR_GROUP_FLAG_CLEAR_EARLY) {
			/* The interrupt group has the CLEAR_EARLY flag set, and interrupts
			 * have already been cleared in interrupt context.
			 */
		} else {
			/* Clear the interrupts to be handled */
			intr_clear_status(core, group_index, pending);
		}

		/* Clear pending state */
		intr_clear_pending(core, group_index, pending);

		btrace(core->osh, BTRACE_EVT_CAT_INTRS | BTRACE_EVT_CAT_SCHEDULER,
			BTRACE_EVT_TYPE_INTR_CB_START, pending, btrace_get_id(group),
			btrace_get_id(handler->handler.fn), btrace_get_id(handler));

		intr_module_unlock(core->instance, saved);

		/* Call handler function */
		reschedule = (*handler->handler.fn)(pending, handler->handler.cbdata);

		intr_module_lock(core->instance, saved);

		btrace(core->osh, BTRACE_EVT_CAT_INTRS | BTRACE_EVT_CAT_SCHEDULER,
			BTRACE_EVT_TYPE_INTR_CB_END, reschedule);

		if (reschedule != 0) {
			/* Set interrupts to reschedule as pending */
			intr_set_pending(core, group_index, reschedule);

			/* Can't reschedule interrupts for other handlers */
			ASSERT(IS_SUBSET_OF(reschedule, handler->intmask));
		}
	}

	/* Get all pending interrupts. This will include any new interrupts that were
	 * explicitly triggered (@ref intr_trigger) while the worklet was being executed
	 */
	pending = intr_get_pending(core, group_index) & handler->intmask;

	INTR_TRACE_GROUP(core, group_index,
		("intmask=%08x reschedule=%08x pending=%08x worklet=%u\n",
		handler->intmask, reschedule, pending,
		worklet_is_pending(worklet_get_current(core->osh))));

	if (pending == 0) {
		/* Handle the corner case where pending state is cleared (either by the interrupt
		 * being cancelled or because an explicitly triggered interrupt could be handled
		 * immediately by the currently executing worklet) but the currently executing
		 * worklet is in scheduled state. In this case we need to delay unmasking the
		 * relevant interrupts until execution of the scheduled worklet completes.
		 * Unmasking is protected directly under the scheduler lock.
		 */
		worklet_t *worklet = worklet_get_current(core->osh);
		scheduler_lock_state_t scheduler_saved;

		/* We need to lock the scheduler to ensure checking pending state and unmasking
		 * interrupts are atomic.
		 */
		scheduler_lock_for_worklet(worklet, scheduler_saved);
		if (worklet_is_pending(worklet) == FALSE) {
			/* Nothing pending, unmask associated interrupts */
			intr_unmask(core, group_index, handler->intmask);
		}
		scheduler_unlock_for_worklet(worklet, scheduler_saved);
	} else {
		/* Reschedule worklet */
		INTR_TRACE_GROUP(core, group_index, ("rescheduling for pending=%08x\n", pending));
		reschedule_worklet = TRUE;

		/* Verify pending interrupts are masked */
		ASSERT(IS_SUBSET_OF(intr_get_state(core, group_index)->pending,
			intr_get_state(core, group_index)->masked));
	}

	btrace(core->osh, BTRACE_EVT_CAT_INTR_GROUPS, BTRACE_EVT_TYPE_INTR_WORKLET_END,
		btrace_get_id(group), reschedule);

#if defined(BCM_BUZZZ)
	BUZZZ_LVL3(HND_WORKLET_RTN, 1, reschedule_worklet);
#endif

	intr_module_unlock(core->instance, saved);

	/* Reschedule worklet if needed */
	return reschedule_worklet;
}

// #endregion

// #region External functions

/**
 * Get core id.
 *
 * @param core			Pointer to core interrupt context.
 * @return			Core id.
 */
const char*
intr_get_core_id(intr_core_t *core)
{
	return core != NULL && core->id != NULL ? core->id : "";
}

/**
 * Get interrupt group context.
 *
 * @param core			Pointer to core interrupt context.
 * @param group_index		Core interrupt group index.
 * @return			Interrupt group context.
 */
intr_group_t*
intr_get_group(intr_core_t *core, uint group_index)
{
	ASSERT(core != NULL);
	ASSERT(group_index < core->group_count);

	return &core->group[group_index];
}

/**
 * Get interrupt group id.
 *
 * @param core			Pointer to core interrupt context.
 * @param group_index		Core interrupt group index.
 * @return			Group id.
 */
const char*
intr_get_group_id(intr_core_t *core, uint group_index)
{
	intr_group_t *intr_group = intr_get_group(core, group_index);
	return intr_group != NULL && intr_group->id != NULL ? intr_group->id : "";
}

/**
 * Get interrupt group state.
 *
 * @param core			Pointer to core interrupt context.
 * @param group_index		Core interrupt group index.
 * @return			Interrupt group state.
 */
intr_state_t*
intr_get_state(intr_core_t *core, uint group_index)
{
	return &intr_get_group(core, group_index)->state;
}

#if defined(BCM_INTR_TRACING)

/**
 * Look up core context by name.
 *
 * @param instance		Pointer to interrupt management module instance.
 * @param id			Pointer to core context identifier as specified to
 *				@ref intr_core_init.
 * @return			Pointer to context, or NULL if not found.
 */
intr_core_t*
intr_find_core(intr_instance_t *instance, const char *id)
{
	intr_core_t *core;

	ASSERT(instance != NULL);

	core = instance->cores;
	while (core != NULL) {
		if (!strcmp(core->id, id)) {
			return core;
		}
		core = core->next;
	}
	return NULL;
}

/**
 * Look up interrupt group context by name.
 *
 * @param instance		Pointer to interrupt management module instance.
 * @param id			Pointer to interrupt context identifier as specified to
 *				@ref intr_group_init.
 * @return			Pointer to context, or NULL if not found.
 */
intr_group_t*
intr_find_group(intr_instance_t *instance, const char *id)
{
	intr_core_t *core;
	intr_group_t *group;
	uint group_index;

	ASSERT(instance != NULL);

	core = instance->cores;
	while (core != NULL) {
		for (group_index = 0; group_index < core->group_count; group_index++) {
			group = &(core->group[group_index]);
			if (group->initialized && !strcmp(group->id, id)) {
				return group;
			}
		}
		core = core->next;
	}
	return NULL;
}

#endif /* BCM_INTR_TRACING */

/**
 * Initialize interrupt management module.
 *
 * @param osh			Pointer to OS handle.
 * @param flags			Operating mode flags.
 * @return			TRUE on success.
 */
bool
BCMATTACHFN(intr_module_init)(osl_t *osh, intr_module_flag_t flags)
{
	intr_instance_t *instance;

	ASSERT(osh != NULL);
	ASSERT(globals(osh)->intr_instance == NULL);	/* Only one instance allowed */

#if defined(BCM_INTR_TRACING_MODULE)
	flags |= INTR_MODULE_FLAG_TRACE;
#endif /* BCM_INTR_TRACING_MODULE */

	instance = (intr_instance_t*)MALLOCZ(osh, sizeof(intr_instance_t));
	if (instance != NULL) {
		instance->osh   = osh;
		instance->flags = flags;

#if !defined(DONGLEBUILD)
		spin_lock_init(&instance->lock);
#endif /* !DONGLEBUILD */

		/* Store handle in per-driver storage */
		globals(osh)->intr_instance = instance;
	}

	ASSERT(instance != NULL);
	return instance != NULL;
}

/**
 * Deinitialize interrupt management module.
 *
 * @param instance		Pointer to interrupt management module instance.
 */
void
BCMATTACHFN(intr_module_deinit)(intr_instance_t *instance)
{
	if (instance != NULL) {
		osl_t *osh = instance->osh;

		/* Clear instance handle in per-driver storage */
		globals(osh)->intr_instance = NULL;

		MFREE(osh, instance, sizeof(intr_instance_t));
	}
}

/**
 * Get interrupt management module instance.
 *
 * @param osh			Pointer to OS handle. This value is only used in NIC driver model.
 * @return			Pointer to interrupt management module instance.
 */
intr_instance_t*
intr_get_inst(osl_t *osh)
{
	/* Get handle from per-driver storage */
	return globals(osh)->intr_instance;
}

/**
 * Register interrupt management module command handler.
 *
 * @param osh			Pointer to OS handle.
 */
void
BCMATTACHFN(intr_module_command_register)(osl_t *osh)
{
#if defined(BCM_INTR_CMDS)
	bcm_cmd_add_handler(osh, "intr", intr_cmd, intr_get_inst(osh));
#endif /* BCM_INTR_CMDS */
}

#if defined(DONGLEBUILD)

/**
 * Register a handler for unhandled primary interrupts.
 *
 * This is not supported for NIC builds because interrupts can be shared and we need to ignore
 * unhandled interrupts.
 *
 * @param osh			Pointer to OS handle.
 * @param fn			Pointer to target function.
 * @param context		Pointer to target function context.
 */
void
BCMATTACHFN(intr_module_pri_unhandled_register)(osl_t *osh, pri_unhandled_fn_t fn, void *context)
{
	intr_instance_t *instance = intr_get_inst(osh);

	ASSERT(instance != NULL);
	ASSERT(instance->unhandled_pri_fn == NULL);
	instance->unhandled_pri_fn      = fn;
	instance->unhandled_pri_context = context;
}

#endif /* DONGLEBUILD */

/**
 * Initialize a core interrupt context.
 *
 * @note Core context needs to be explicitly deinitialized, see @ref intr_core_deinit.
 * @note This is a template function for building concrete APIs.
 *
 * @param instance		Pointer to interrupt management module instance.
 * @param group_count		Number of interrupt groups for this core.
 * @param hal			Pointer to core hardware abstraction layer.
 * @param hal_info_size		Size of core HAL context, in bytes.
 * @param id			Pointer to core interrupt context identifier.
 * @param flags			Operating mode flags.
 * @return			Pointer to core interrupt context.
 */
intr_core_t*
BCMATTACHFN(intr_core_init)(intr_instance_t *instance, uint group_count,
	intr_hal_t *hal, uint hal_info_size, const char *id, intr_core_flag_t flags)
{
	intr_core_t *core;
	uint size;

	ASSERT(instance != NULL);
	ASSERT(group_count != 0);
	ASSERT(hal != NULL);

#if defined(BCM_INTR_TRACING_CORES)
	flags |= INTR_CORE_FLAG_TRACE;
#endif /* BCM_INTR_TRACING_CORES */

	size = sizeof(intr_core_t) + group_count * sizeof(intr_group_t);

	core = (intr_core_t*)MALLOCZ(instance->osh, size + hal_info_size);
	if (core != NULL) {
		core->osh           = instance->osh;
		core->instance      = instance;
		core->flags         = flags;
		core->group_count   = group_count;
		core->hal           = hal;
		core->hal_info      = (void*)(((uint8*)core) + size);
		core->hal_info_size = hal_info_size;
		core->id            = id;

		core->next      = instance->cores;
		instance->cores = core;
	}

	ASSERT(core != NULL);
	return core;
}

/**
 * Deinitialize a core interrupt context.
 *
 * Automatically deinitializes all associated interrupt groups before cleaning up
 * the core context. This eliminates the need for explicit group cleanup calls.
 *
 * @param core			Pointer to core interrupt context, can be NULL.
 */
void
BCMATTACHFN(intr_core_deinit)(intr_core_t *core)
{
	if (core != NULL) {
		intr_handler_t *handler, *handler_next;
		uint size, group_index;
		osl_t *osh;

		ASSERT(core->instance != NULL);
		osh = core->instance->osh;

		for (group_index = 0; group_index < core->group_count; group_index++) {
			/* Deinitialize group */
			intr_group_deinit(core, group_index);

			/* Cleanup secondary handlers */
			handler = core->group[group_index].handlers;
			while (handler != NULL) {
				handler_next = handler->next;

				intstats_destroy(handler->isr.stats);

				MFREE(osh, handler, sizeof(intr_handler_t));
				handler = handler_next;
			}
		}

		intstats_destroy(core->primary_handler.isr.stats);

		/* Cleanup core context */
		size = sizeof(intr_core_t) + core->group_count * sizeof(intr_group_t) +
			core->hal_info_size;

		MFREE(osh, core, size);
	}
}

/**
 * Initialize an interrupt group context and reset hardware.
 *
 * @note Group contexts are automatically deinitialized by intr_core_deinit(),
 *	 see @ref intr_core_deinit.
 * @note This is a template function for building concrete APIs.
 * @note When using the INTR_GROUP_FLAG_IRQ operating mode flag while also enabling interrupts in
 *	 the interrupt group as well, make sure the underlying hardware doesn't generate interrupts
 *	 while the driver is still initializing.
 *
 * @param core			Pointer to core interrupt context.
 * @param group_index		Core interrupt group index.
 * @param id			Pointer to interrupt group identifier.
 * @param flags			Operating mode flags.
 */
void
BCMATTACHFN(intr_group_init)(intr_core_t *core, uint group_index, const char *id,
	intr_group_flag_t flags)
{
	intr_group_t *group;

	ASSERT(core != NULL);
	ASSERT(core->hal != NULL);

#if defined(BCM_INTR_TRACING_GROUPS)
	flags |= INTR_GROUP_FLAG_TRACE;
#endif /* BCM_INTR_TRACING_GROUPS */

	group = intr_get_group(core, group_index);
	ASSERT(group->initialized == FALSE);

	group->initialized = TRUE;
	group->core        = core;
	group->group_index = group_index;
	group->flags       = flags;
	group->id          = id;

	intr_state_init(&group->state);

	if ((flags & INTR_GROUP_FLAG_NORESET) == 0) {
		/* Reset interrupt status and mask registers */
		(*core->hal->intmask_write)(core->hal_info, group_index, 0x0);
		(*core->hal->intstatus_write)(core->hal_info, group_index, 0xffffffff);
	}

	if (flags & INTR_GROUP_FLAG_IRQ) {
		intr_irq_enable(core, group_index);
	}
}

/**
 * Deinitialize an interrupt group context and reset hardware.
 *
 * @note Group contexts are automatically deinitialized when deinitializing a core
 *	 context, see @ref intr_core_deinit.
 *
 * @param core			Pointer to core interrupt context, can be NULL.
 * @param group_index		Core interrupt group index.
 */
void
BCMATTACHFN(intr_group_deinit)(intr_core_t *core, uint group_index)
{
	intr_module_lock_state_t saved;
	intr_group_t *group;

	if (core != NULL) {
		ASSERT(core->hal != NULL);
		ASSERT(group_index < core->group_count);

		group = intr_get_group(core, group_index);
		ASSERT(group != NULL);

		intr_module_lock(core->instance, saved);

		if (group->initialized && (group->flags & INTR_GROUP_FLAG_NORESET) == 0) {
			/* Reset interrupt status and mask registers */
			(*core->hal->intmask_write)(core->hal_info, group_index, 0x0);
			(*core->hal->intstatus_write)(core->hal_info, group_index, 0xffffffff);
		}

		group->initialized = FALSE;

		intr_module_unlock(core->instance, saved);
	}
}

/**
 * Return a pointer to core register space.
 *
 * @param sih			Pointer to SI handle.
 * @param coreid		Core ID.
 * @param coreunit		Instance number of the core specified by coreid argument.
 * @return			Pointer to register space, or NULL on error.
 */
volatile void*
BCMATTACHFN(intr_regs_for_core)(si_t *sih, uint coreid, uint coreunit)
{
	uint origidx;
	volatile void* regs;

	origidx = si_coreidx(sih);
	regs = si_setcore(sih, coreid, coreunit);
	si_setcoreidx(sih, origidx);

	return regs;
}

/**
 * Return the SI flag for a core.
 *
 * @param sih			Pointer to SI handle.
 * @param coreid		Core ID.
 * @param coreunit		Instance number of the core specified by coreid argument.
 * @return			SI flag, or (uint)-1 on error.
 */
uint
BCMATTACHFN(intr_siflag_for_core)(si_t *sih, uint coreid, uint coreunit)
{
	uint origidx, flag = -1;

	origidx = si_coreidx(sih);
	if (si_setcore(sih, coreid, coreunit) != NULL) {
		flag = si_flag(sih);
		si_setcoreidx(sih, origidx);
	}

	ASSERT(flag != -1);
	return flag;
}

/**
 * Return the interrupt mask for a core.
 *
 * @param sih			Pointer to SI handle.
 * @param coreid		Core ID.
 * @param coreunit		Instance number of the core specified by coreid argument.
 * @return			Interrupt mask, or 0 on error.
 */
uint32
BCMATTACHFN(intr_intmask_for_core)(si_t *sih, uint coreid, uint coreunit)
{
	uint flag = intr_siflag_for_core(sih, coreid, coreunit);
	uint32 intmask = (flag < 32) ? 1U << flag : 0;

	ASSERT(intmask != 0);
	return intmask;
}

/**
 * Register a primary interrupt handler.
 *
 * Primary handlers consist of an ISR and/or handler function and are registered for a core IRQ.
 *
 * When an IRQ is received, the registered ISR (if any) is called in interrupt context. If the
 * ISR returns true or if no ISR is registered, a worklet is scheduled for executing the registered
 * handler function (if any).
 *
 * @param core			Pointer to core interrupt context.
 * @param intmask		Interrupt mask, see @ref intr_intmask_for_core.
 * @param isr_fn		Pointer to interrupt service routine, or NULL.
 * @param isr_cbdata		Pointer to interrupt service routine context data.
 * @param handler_fn		Pointer to handler function, or NULL.
 * @param handler_cbdata	Pointer to handler function context data.
 * @param priority		Handler function priority.
 * @param quota			Handler function time quota in microseconds.
 * @param thread		Pointer to handler function target thread, or NULL for current
 *				thread.
 * @param isr_id		Pointer to ISR id.
 * @param handler_id		Pointer to handler function id.
 * @return			Pointer to interrupt handler, or NULL on error.
 */
intr_handler_pri_t*
BCMATTACHFN(intr_register_primary_internal)(intr_core_t *core, uint32 intmask,
	pri_isr_fn_t isr_fn, void *isr_cbdata, pri_handler_fn_t handler_fn, void *handler_cbdata,
	priority_t priority, time_us_t quota, osl_ext_task_t *thread,
	const char *isr_id, const char *handler_id)
{
	intr_instance_t *instance;
	intr_handler_pri_t *handler;
	intstats_t *stats UNUSED_VAR;

	ASSERT(core != NULL);
	ASSERT(intmask != 0);
	ASSERT(isr_fn != NULL || handler_fn != NULL);

	instance = core->instance;
	ASSERT(instance);

	handler = &core->primary_handler;
	ASSERT(handler->core == NULL);			/* Only one primary handler allowed */

	INTR_ERROR_CORE_IF(core, instance->intmask & intmask,
		("duplicate primary handler, intmask=%08x\n", intmask));
	ASSERT((instance->intmask & intmask) == 0);

	handler->core       = core;
	handler->intmask    = intmask;
	handler->isr.fn     = isr_fn;
	handler->isr.cbdata = isr_cbdata;
	handler->isr.id     = isr_id;

	if (handler_fn != NULL) {
		handler->worklet = worklet_create_internal(
			handler_fn, handler_cbdata, priority, quota,
			scheduler_get_inst(instance->osh, thread), handler_id);
		ASSERT(handler->worklet);
	}

#if defined(BCM_INTSTATS)
	if (isr_fn != NULL) {
		handler->isr.stats = intstats_create(
			instance->osh, OBJ_TYPE_PRI_ISR, isr_id, (void*)isr_fn,
			scheduler_get_stats(scheduler_get_inst(instance->osh, thread)));
	}

	/* Update worklet stats identifiers */
	stats = worklet_get_stats(handler->worklet);
	if (stats != NULL) {
		stats->type   = OBJ_TYPE_PRI_HANDLER;
		stats->parent = handler->isr.stats;
		if (stats->id == NULL) {
			stats->id = isr_id;
		}
	}
#endif /* BCM_INTSTATS */

	/* Add to primary handlers list */
	handler->next      = instance->handlers;
	instance->handlers = handler;

	instance->intmask |= intmask;

	return handler;
}

/**
 * Register a secondary interrupt handler.
 *
 * Secondary handlers consist of an ISR and/or bottom-half function and are registered for
 * a (set of) bits in one of the interrupt status registers of a specific core.
 *
 * When the handler interrupt mask (partially) matches the contents of the interrupt status
 * register for which the handler was registered, the registered ISR (if any) is called in
 * interrupt context. If the ISR returns true or if no ISR is registered, a worklet is
 * scheduled for executing the registered handler function (if any).
 *
 * @param core			Pointer to core interrupt context.
 * @param group_index		Core interrupt group index.
 * @param intmask		Interrupt mask.
 * @param isr_fn		Pointer to interrupt service routine, or NULL.
 * @param isr_cbdata		Pointer to interrupt service routine context data.
 * @param handler_fn		Pointer to handler function, or NULL.
 * @param handler_cbdata	Pointer to handler function context data.
 * @param priority		Handler function priority.
 * @param quota			Handler function time quota in microseconds.
 * @param thread		Pointer to handler function target thread, or NULL for current
 *				thread.
 * @param flags			Operating mode flags.
 * @param isr_id		Pointer to ISR id.
 * @param handler_id		Pointer to handler function id.
 * @return			Pointer to interrupt handler, or NULL on error.
 */
intr_handler_t*
BCMATTACHFN(intr_register_internal)(intr_core_t *core, uint group_index, uint32 intmask,
	isr_fn_t isr_fn, void *isr_cbdata, handler_fn_t handler_fn, void *handler_cbdata,
	priority_t priority, time_us_t quota, osl_ext_task_t *thread, intr_handler_flag_t flags,
	const char *isr_id, const char *handler_id)
{
	intr_instance_t	*instance;
	intr_handler_t *handler;
	intr_group_t *group;
	intstats_t *stats UNUSED_VAR;

	ASSERT(core != NULL);
	ASSERT(intmask != 0);
	ASSERT(isr_fn != NULL || handler_fn != NULL);

	instance = core->instance;
	ASSERT(instance != NULL);

	group = intr_get_group(core, group_index);
	ASSERT_GROUP_VALID(group);

	INTR_ERROR_GROUP_IF(core, group_index, group->intmask & intmask,
		("duplicate secondary handler, intmask=%08x\n", intmask));
	ASSERT((group->intmask & intmask) == 0);

	handler = (intr_handler_t*)MALLOCZ(instance->osh, sizeof(intr_handler_t));
	if (handler != NULL) {
		handler->group          = group;
		handler->intmask        = intmask;
		handler->isr.fn         = isr_fn;
		handler->isr.cbdata     = isr_cbdata;
		handler->isr.id         = isr_id;
		handler->handler.fn     = handler_fn;
		handler->handler.cbdata = handler_cbdata;
		handler->flags		= flags;

		if (handler_fn != NULL) {
			handler->worklet = worklet_create_internal(
				handle_worklet_for_intr, handler, priority, quota,
				scheduler_get_inst(instance->osh, thread), handler_id);
			ASSERT(handler->worklet);
		}

#if defined(BCM_INTSTATS)
		if (isr_fn != NULL) {
			handler->isr.stats = intstats_create(
				core->osh, OBJ_TYPE_SEC_ISR, isr_id, (void*)isr_fn,
				core->primary_handler.isr.stats);
		}

		/* Update worklet stats identifiers */
		stats = worklet_get_stats(handler->worklet);
		if (stats != NULL) {
			stats->type   = OBJ_TYPE_SEC_HANDLER;
			stats->parent = (handler->isr.stats ?
				handler->isr.stats : core->primary_handler.isr.stats);
		}
#endif /* BCM_INTSTATS */

		/* Add to group handler list */
		handler->next   = group->handlers;
		group->handlers = handler;

		group->intmask |= intmask;
	}

	return handler;
}

/**
 * Process primary interrupts.
 *
 * Looks up all primary handlers registered for the specified interrupts, and then invokes any
 * ISRs and/or schedules execution of any handler functions.
 *
 * @param instance		Pointer to interrupt management module instance.
 * @param interrupts		Interrupts to process.
 * @return			TRUE if the interrupt was claimed.
 */
bool
intr_process_pri_interrupts(intr_instance_t *instance, uint32 interrupts)
{
	intr_handler_pri_t *handler;
	intr_module_lock_state_t saved;
	bool request_worklet;

	ASSERT(instance != NULL);
	ASSERT(interrupts != 0);

	intr_module_lock(instance, saved);

	instance->claimed = FALSE;

	handler = instance->handlers;
	ASSERT(handler != NULL);

	btrace(instance->osh, BTRACE_EVT_CAT_INTRS_EXT, BTRACE_EVT_TYPE_INTR_PRI_START, interrupts);

	INTR_TRACE_MODULE(instance, ("processing primary, interrupts=%08x\n", interrupts));

	do {
		if (interrupts & handler->intmask) {
			/* Invoke primary ISR */
			if (handler->isr.fn != NULL) {

				INTR_TRACE_CORE(handler->core,
					("invoking %s, intmask=%08x interrupts=%08x\n",
					intstats_get_id(handler->isr.stats),
					handler->intmask, interrupts & handler->intmask));

				intstats_notify_execute_start(handler->isr.stats);
#if defined(BCM_BUZZZ)
				BUZZZ_LVL3(THREADX_PRI_ISR_ENT, 1,
					(uint32)(uintptr)(handler->isr.fn));
#endif
				btrace(instance->osh, BTRACE_EVT_CAT_INTRS,
					BTRACE_EVT_TYPE_INTR_PRI_ISR_START,
					interrupts & handler->intmask,
					btrace_get_id(handler->isr.fn));

				request_worklet = (*handler->isr.fn)(handler->isr.cbdata);

				btrace(instance->osh, BTRACE_EVT_CAT_INTRS,
					BTRACE_EVT_TYPE_INTR_PRI_ISR_END);
#if defined(BCM_BUZZZ)
				BUZZZ_LVL3(THREADX_PRI_ISR_RTN, 0);
#endif
				intstats_notify_execute_end(handler->isr.stats);
			} else {
				request_worklet = TRUE;
			}

			/* Schedule primary worklet if requested */
			if (request_worklet == TRUE) {
				if (handler->worklet != NULL) {

					INTR_TRACE_CORE(handler->core,
						("scheduling %s, intmask=%08x interrupts=%08x\n",
						worklet_get_id(handler->worklet),
						handler->intmask, interrupts & handler->intmask));

					worklet_schedule(handler->worklet);
				} else {
					/* Worklet requested but none registered */
					INTR_ERROR_CORE(handler->core,
						("no worklet, intmask=%08x interrupts=%08x\n",
						handler->intmask, interrupts & handler->intmask));
				}
			}
			interrupts &= ~handler->intmask;
		}
		handler = handler->next;
	} while (interrupts != 0 && handler != NULL);

#if defined(DONGLEBUILD)
	/* Make sure all primary interrupts were handled */
	if (interrupts != 0) {
		INTR_ERROR(("no handler, interrupts=%08x\n", interrupts));

		btrace(instance->osh, BTRACE_EVT_CAT_INTRS_EXT,
			BTRACE_EVT_TYPE_INTR_PRI_UNHANDLED, interrupts);
		btrace_flush(instance->osh, 100);

		ASSERT(instance->unhandled_pri_fn != NULL);
		(*instance->unhandled_pri_fn)(interrupts, instance->unhandled_pri_context);
	}
#endif /* DONGLEBUILD */

	INTR_TRACE_MODULE_IF(instance, !instance->claimed, ("unclaimed interrupt\n"));

	btrace(instance->osh, BTRACE_EVT_CAT_INTRS_EXT, BTRACE_EVT_TYPE_INTR_PRI_END);

	intr_module_unlock(instance, saved);

	return instance->claimed;
}

/**
 * Process secondary interrupts.
 *
 * Looks up all secondary handlers registered for the specified interrupts, and then invokes any
 * ISRs and/or schedules execution of any handler functions.
 *
 * @note Assumes caller holds interrupt management module lock, see @ref intr_module_lock().
 *
 * @param core			Pointer to core interrupt context.
 * @param group_index		Core interrupt group index.
 * @param interrupts		Interrupts to process.
 * @param scheduled		Pointer to variable for storing combined interrupt mask of handlers
 *				for which a worklet was scheduled.
 * @param pending		Pointer to variable for storing combined interrupt mask of handlers
 *				for which a worklet was already pending.
 * @return			Combined interrupt mask of all matching handlers.
 */
uint32
intr_process_sec_interrupts(intr_core_t *core, uint group_index, uint32 interrupts,
	uint32 *scheduled, uint32 *pending)
{
	intr_group_t *group;
	intr_handler_t *handler;
	bool request_worklet;
	uint32 found = 0;

	ASSERT(core != NULL);
	ASSERT(group_index < core->group_count);
	ASSERT(interrupts != 0);
	ASSERT(scheduled != NULL);
	ASSERT(pending != NULL);
	ASSERT_INTR_MODULE_LOCKED_EX(core->instance, core, group_index, interrupts);

	*scheduled = *pending = 0;

	group = &core->group[group_index];
	ASSERT_GROUP_VALID(group);

	btrace(core->osh, BTRACE_EVT_CAT_INTRS_EXT, BTRACE_EVT_TYPE_INTR_SEC_START,
		interrupts, btrace_get_id(group));

	INTR_TRACE_GROUP(core, group_index,
		("processing secondary, interrupts=%08x\n", interrupts));

	if (group->intmask & interrupts) {
		handler = group->handlers;
		do {
			if (interrupts & handler->intmask) {
				found |= handler->intmask;

				/* Invoke secondary ISR if configured */
				if (handler->isr.fn != NULL) {
					INTR_TRACE_GROUP(core, group_index,
						("invoking %s, intmask=%08x interrupts=%08x\n",
						intstats_get_id(handler->isr.stats),
						handler->intmask, interrupts & handler->intmask));

					intstats_notify_execute_start(handler->isr.stats);
#if defined(BCM_BUZZZ)
					BUZZZ_LVL3(THREADX_SEC_ISR_ENT, 2,
						(uint32)(uintptr)(handler->isr.fn), group_index);
#endif
					btrace(core->osh, BTRACE_EVT_CAT_INTRS,
						BTRACE_EVT_TYPE_INTR_SEC_ISR_START,
						interrupts & handler->intmask,
						btrace_get_id(group),
						btrace_get_id(handler->isr.fn));

					request_worklet = (*handler->isr.fn)(
						interrupts & handler->intmask,
						handler->isr.cbdata);

					btrace(core->osh, BTRACE_EVT_CAT_INTRS,
						BTRACE_EVT_TYPE_INTR_SEC_ISR_END);
#if defined(BCM_BUZZZ)
					BUZZZ_LVL3(THREADX_SEC_ISR_RTN, 0);
#endif
					intstats_notify_execute_end(handler->isr.stats);
				} else {
					request_worklet = TRUE;
				}

				/* Schedule secondary worklet if requested */
				if (request_worklet == TRUE) {
					if (handler->worklet != NULL) {
						INTR_TRACE_GROUP(core, group_index,
							("scheduling %s, "
							"intmask=%08x interrupts=%08x\n",
							worklet_get_id(handler->worklet),
							handler->intmask,
							interrupts & handler->intmask));

						if (worklet_schedule(handler->worklet) == TRUE) {
							/* New worklet was scheduled */
							*scheduled |= handler->intmask;
						} else {
							/* Worklet was already pending */
							*pending |= handler->intmask;

							INTR_TRACE_GROUP(core, group_index,
								("already pending\n"));
						}
					} else {
						/* Worklet requested but none registered */
						INTR_ERROR_GROUP(core, group_index,
							("no worklet, "
							"intmask=%08x interrupts=%08x\n",
							handler->intmask,
							interrupts & handler->intmask));
					}
				}
				interrupts &= ~handler->intmask;
			}
			handler = handler->next;
		} while (interrupts != 0 && handler != NULL);
	}

	INTR_ERROR_GROUP_IF(core, group_index, interrupts != 0,
		("unhandled interrupt, interrupts=%08x\n", interrupts));

	btrace(core->osh, BTRACE_EVT_CAT_INTRS_EXT, BTRACE_EVT_TYPE_INTR_SEC_END,
		*scheduled, *pending);

	return found;
}

/**
 * Schedule secondary handler functions.
 *
 * Looks up all secondary handlers registered for the specified interrupts, and then schedules
 * execution of any handler functions.
 *
 * @note Assumes caller holds interrupt management module lock, see @ref intr_module_lock().
 *
 * @param core			Pointer to core interrupt context.
 * @param group_index		Core interrupt group index.
 * @param interrupts		Interrupts to process.
 * @param scheduled		Pointer to variable for storing combined interrupt mask of handlers
 *				for which execution of a handler function was scheduled.
 * @param pending		Pointer to variable for storing combined interrupt mask of handlers
 *				for which execution of a handler function was already pending.
 * @return			Combined interrupt mask of all matching handlers.
 */
uint32
intr_schedule_sec_handlers(intr_core_t *core, uint group_index, uint32 interrupts,
	uint32 *scheduled, uint32 *pending)
{
	intr_group_t *group;
	intr_handler_t *handler;
	uint32 found = 0;

	ASSERT(core != NULL);
	ASSERT(group_index < core->group_count);
	ASSERT(interrupts != 0);
	ASSERT(scheduled != NULL);
	ASSERT(pending != NULL);
	ASSERT_INTR_MODULE_LOCKED_EX(core->instance, core, group_index, interrupts);

	*scheduled = *pending = 0;

	group = &core->group[group_index];
	ASSERT_GROUP_VALID(group);

	if (group->intmask & interrupts) {
		handler = group->handlers;
		do {
			if (interrupts & handler->intmask) {
				found |= handler->intmask;

				/* Schedule secondary worklet */
				if (handler->worklet != NULL) {
					INTR_TRACE_GROUP(core, group_index,
						("scheduling %s, intmask=%08x interrupts=%08x\n",
						worklet_get_id(handler->worklet),
						handler->intmask, interrupts & handler->intmask));

					if (worklet_schedule(handler->worklet) == TRUE) {
						/* New worklet was scheduled */
						*scheduled |= handler->intmask;
					} else {
						/* Worklet was already pending */
						*pending |= handler->intmask;

						INTR_TRACE_GROUP(core, group_index,
							("already pending\n"));
					}
				} else {
					/* Worklet requested but none registered */
					INTR_ERROR_GROUP(core, group_index,
						("no worklet, intmask=%08x interrupts=%08x\n",
						handler->intmask,
						interrupts & handler->intmask));
				}
				interrupts &= ~handler->intmask;
			}
			handler = handler->next;
		} while (interrupts != 0 && handler != NULL);
	}

	INTR_ERROR_GROUP_IF(core, group_index, interrupts != 0,
		("unhandled interrupt, interrupts=%08x\n", interrupts));

	return found;
}

/**
 * Claim the interrupt currently being executed.
 *
 * Claiming interrupts is relevant for NIC builds on systems where interrupts can be shared
 * between multiple devices. We need to indicate to the OS whether each interrupt was handled by
 * the driver. The OS may take corrective action if unhandled interrupts are detected.
 *
 * @param osh			Pointer to OS handle.
 */
void
intr_claim_interrupt(osl_t *osh)
{
	intr_instance_t *instance = intr_get_inst(osh);

	ASSERT(instance != NULL);
	instance->claimed = TRUE;
}

/**
 * Dump and store current interrupt status/mask register contents.
 *
 * To be called during fatal error handling. Dumps and stores current interrupt status/mask
 * register contents and optionally disables interrupts.
 *
 * @note Safe to call from FIQ context (limited stack).
 * @note Disabling interrupts is non-recoverable and the system should halt.
 *
 * @param instance		Pointer to interrupt management module instance.
 * @param disable		Disable interrupts for all initialized groups.
 */
void
intr_handle_fatal(intr_instance_t *instance, bool disable)
{
	intr_core_t *core;
	intr_state_t *state;
	intr_group_t *group;
	uint group_index;
	uint32 intstatus, intmask;

	ASSERT(instance != NULL);

#if defined(BCMDBG)
	printf("Interrupts:\n");
#endif /* BCMDBG */

	core = instance->cores;
	while (core != NULL) {
		for (group_index = 0; group_index < core->group_count; group_index++) {
			state = intr_get_state(core, group_index);
			group = intr_get_group(core, group_index);
			if (group->initialized == FALSE) {
				continue;
			}

			intstatus = (*core->hal->intstatus_read)(core->hal_info, group_index);
			intmask   = (*core->hal->intmask_read)(core->hal_info, group_index);

			/* Store status for debugging */
			state->status_fatal = intstatus;
			state->mask_fatal   = intmask;

			if (disable) {
				(*core->hal->intmask_write)(core->hal_info, group_index, 0);
			}
#if defined(BCMDBG)
			printf("[%p] %08x %08x %s%s\n",
				core, intstatus, intmask,
				intr_get_group_id(core, group_index),
				(intstatus & intmask) ? " ACTIVE" : "");
#endif /* BCMDBG */
		}
		core = core->next;
	}
}

// #endregion
