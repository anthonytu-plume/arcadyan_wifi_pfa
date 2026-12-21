/** \file m2m_intr.c
 *
 * M2M interrupt management.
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
 * $Id: m2m_intr.c 874934 2026-06-23 15:34:26Z $
 */

/*
 * This file was generated from the template components/codegen/IMM/m2m_intr.template.c
 *
 * Changes should ideally be made to the template, after which this file should be regenerated
 * by running the components/codegen/IMM/generate_all.sh script. Alternatively, changes made to
 * this file should be merged back to the template to avoid them being lost when this file is
 * generated again. For more information, see
 * https://confluence.broadcom.net/display/BCAWLAN/Code+generation+tool
 */

#include <m2m_intr.h>
#include <bcm_globals.h>
#include <m2mdma_core.h>

#if defined(BCMDBG)

/* Core instance identifiers */
static const char* m2m_intr_instance_identifiers[] = {
	"M2M_0",
	"M2M_1",
};

/* Interrupt group identifiers */
static const char* m2m_intr_group_identifiers[] = {
	"M2M_MAIN",
	"M2M_DMA_0",
	"M2M_DMA_1",
	"M2M_DMA_2",
	"M2M_DMA_3",
	"M2M_DMA_4",
	"M2M_DMA_5",
	"M2M_DMA_6",
	"M2M_DMA_7",
};

#endif /* BCMDBG */

static intr_hal_t m2m_intr_hal;

/**
 * Get a pointer to the per-driver m2m core interrupt context.
 *
 * @param osh			Pointer to OS handle. This value is only used in NIC driver model.
 * @param instance		Core instance index.
 * @return			Core interrupt context.
 */

INLINE intr_core_t*
m2m_intr_get_core(osl_t *osh, m2m_intr_instance_idx_t instance)
{
	ASSERT(instance < M2M_INTR_CORE_COUNT);

	if (instance >= M2M_INTR_CORE_COUNT) {
		return NULL;
	}

	/* Read handle from per-driver storage */
	return globals(osh)->m2m_intr_core[instance];
}

/**
 * Store a pointer to the per-driver m2m core interrupt context.
 *
 * @param osh			Pointer to OS handle. This value is only used in NIC driver model.
 * @param instance		Core instance index.
 * @param core			Core interrupt context.
 */

static void
BCMATTACHFN(m2m_intr_set_core)(osl_t *osh, m2m_intr_instance_idx_t instance, intr_core_t *core)
{
	ASSERT(instance < M2M_INTR_CORE_COUNT);

	/* Store handle in per-driver storage */
	globals(osh)->m2m_intr_core[instance] = core;
}

/**
 * Create and initialize a m2m core interrupt context with any data required by the
 * interrupt register access functions in the @see m2m_intr_hal abstraction layer.
 *
 * The context is stored in per-driver storage for retrieval through @see m2m_intr_get_core.
 *
 * @param osh			Pointer to OS handle.
 * @param instance		Core instance index.
 * @param window		Pointer to UMA window.
 * @param flags			Operating mode flags.
 * @return			TRUE on success.
 */

bool
BCMATTACHFN(m2m_intr_core_init)(osl_t *osh, m2m_intr_instance_idx_t instance, uma_window_t *window,
	intr_core_flag_t flags)
{
	intr_core_t *core;

	ASSERT(m2m_intr_get_core(osh, instance) == NULL);
	ASSERT(window != NULL);

	core = intr_core_init(intr_get_inst(osh), M2M_INTR_GROUP_COUNT, &m2m_intr_hal,
		sizeof(m2m_intr_hal_info_t), m2m_intr_get_instance_id(osh, instance), flags);
	if (core != NULL) {
		/* Do any core-specific initialization */
		m2m_intr_hal_info_t* info = (m2m_intr_hal_info_t*)core->hal_info;
		info->osh     = osh;
		info->window  = window;
		info->regs_va = (m2m_core_regs_t*)uma_window_get_va_for_direct(window, 0);

		/* Store context in per-driver storage */
		m2m_intr_set_core(osh, instance, core);
	}

	ASSERT(core != NULL);
	return core != NULL;
}

/**
 * Destroy a m2m core interrupt context.
 *
 * The context is removed from per-driver storage (@see m2m_intr_get_core).
 *
 * @param osh			Pointer to OS handle.
 * @param instance		Core instance index.
 */

void
BCMATTACHFN(m2m_intr_core_deinit)(osl_t *osh, m2m_intr_instance_idx_t instance)
{
	intr_core_t *core = m2m_intr_get_core(osh, instance);
	if (core != NULL) {
		/* Remove context from per-driver storage */
		m2m_intr_set_core(osh, instance, NULL);

		intr_core_deinit(core);
	}
}

/**
 * Read hardware interrupt mask register.
 *
 * Hardware reports the occurrence of events by writing 1 to fields in the intstatus register. The
 * intmask register selectively enables the delivery of interrupts to the driver, but does not
 * influence the recording of interrupt conditions in the intstatus register. Except where noted
 * in the hardware register docs, the driver clears (acknowledges) an interrupt by writing 1 to
 * the related intstatus field.
 *
 * @param hal_info		Interrupt hardware abstraction layer context.
 * @param group_index		Core interrupt group index.
 * @return			Interrupt mask.
 */

static INLINE uint32
m2m_intr_intmask_read(void *hal_info, m2m_intr_group_idx_t group_index)
{
#if defined(BCMDBG)
	m2m_intr_hal_info_t *info = (m2m_intr_hal_info_t*)hal_info;
	if (group_index == M2M_INTR_MAIN) {
		return uma_read32_fast_va(info->window, &info->regs_va->intcontrol);
	} else if (group_index <= M2M_INTR_DMA_7) {
		ASSERT(group_index >= M2M_INTR_DMA_0);
		return uma_read32_fast_va(info->window, &info->regs_va->int_regs[group_index -
			M2M_INTR_DMA_0].intmask);
	} else {
		ASSERT(0); return 0;
	}
#else /* BCMDBG */
	return 0;
#endif /* BCMDBG */
}

/**
 * Write hardware interrupt mask register.
 *
 * Hardware reports the occurrence of events by writing 1 to fields in the intstatus register. The
 * intmask register selectively enables the delivery of interrupts to the driver, but does not
 * influence the recording of interrupt conditions in the intstatus register. Except where noted
 * in the hardware register docs, the driver clears (acknowledges) an interrupt by writing 1 to
 * the related intstatus field.
 *
 * @param hal_info		Interrupt hardware abstraction layer context.
 * @param group_index		Core interrupt group index.
 * @param value			Value to write.
 */

static INLINE void
m2m_intr_intmask_write(void *hal_info, m2m_intr_group_idx_t group_index, uint32 value)
{
	m2m_intr_hal_info_t *info = (m2m_intr_hal_info_t*)hal_info;
	const uint32 channel_mask = (1 << (M2M_CORE_CHANNELS * 2)) - 1;	/* Two bits per channel */
	uint32 v32;

	if (group_index == M2M_INTR_MAIN) {
		/* Special handling is needed here because the core does not have an IntMask
		 * register and, starting from Rev 128, repurposes the upper bits of the
		 * IntControl register to mask interrupts for events like PHY RX status,
		 * MAC TX status, and CPU DBG WrIdx updates.
		 *
		 * Other bits of the IntControl register are used to control interrupt routing
		 * to other cores. Need to avoid overwriting the routing bits.
		 */
		v32 = uma_read32_fast_va(info->window, &info->regs_va->intcontrol) & channel_mask;
		v32 |= (value & ~channel_mask);
		uma_write32_fast_va(info->window, &info->regs_va->intcontrol, v32);
	} else if (group_index <= M2M_INTR_DMA_7) {
		ASSERT(group_index >= M2M_INTR_DMA_0);
		uma_write32_fast_va(info->window, &info->regs_va->int_regs[group_index -
			M2M_INTR_DMA_0].intmask, value);
	} else {
		ASSERT(0);
	}
}

/**
 * Read hardware interrupt status register.
 *
 * Hardware reports the occurrence of events by writing 1 to fields in the intstatus register. The
 * intmask register selectively enables the delivery of interrupts to the driver, but does not
 * influence the recording of interrupt conditions in the intstatus register. Except where noted
 * in the hardware register docs, the driver clears (acknowledges) an interrupt by writing 1 to
 * the related intstatus field.
 *
 * @param hal_info		Interrupt hardware abstraction layer context.
 * @param group_index		Core interrupt group index.
 * @return			Interrupt status.
 */

static INLINE uint32
m2m_intr_intstatus_read(void *hal_info, m2m_intr_group_idx_t group_index)
{
	m2m_intr_hal_info_t *info = (m2m_intr_hal_info_t*)hal_info;
	if (group_index == M2M_INTR_MAIN) {
		return uma_read32_fast_va(info->window, &info->regs_va->intstatus);
	} else if (group_index <= M2M_INTR_DMA_7) {
		ASSERT(group_index >= M2M_INTR_DMA_0);
		return uma_read32_fast_va(info->window, &info->regs_va->int_regs[group_index -
			M2M_INTR_DMA_0].intstatus);
	} else {
		ASSERT(0); return 0;
	}
}

/**
 * Write hardware interrupt status register.
 *
 * Hardware reports the occurrence of events by writing 1 to fields in the intstatus register. The
 * intmask register selectively enables the delivery of interrupts to the driver, but does not
 * influence the recording of interrupt conditions in the intstatus register. Except where noted
 * in the hardware register docs, the driver clears (acknowledges) an interrupt by writing 1 to
 * the related intstatus field.
 *
 * @param hal_info		Interrupt hardware abstraction layer context.
 * @param group_index		Core interrupt group index.
 * @param value			Value to write.
 */

static INLINE void
m2m_intr_intstatus_write(void *hal_info, m2m_intr_group_idx_t group_index, uint32 value)
{
	m2m_intr_hal_info_t *info = (m2m_intr_hal_info_t*)hal_info;

	ASSERT(value != 0);

	if (group_index == M2M_INTR_MAIN) {
		uma_write32_fast_va(info->window, &info->regs_va->intstatus, value);
	} else if (group_index <= M2M_INTR_DMA_7) {
		ASSERT(group_index >= M2M_INTR_DMA_0);
		uma_write32_fast_va(info->window, &info->regs_va->int_regs[group_index -
			M2M_INTR_DMA_0].intstatus, value);
	} else {
		ASSERT(0);
	}
}

/* Abstraction layer for accessing interrupt mask and status registers */
static intr_hal_t m2m_intr_hal = {
	m2m_intr_intmask_read,
	m2m_intr_intmask_write,
	m2m_intr_intstatus_read,
	m2m_intr_intstatus_write
};

/*
 * The following functions implement a thin wrapper around a common implementation
 * in @see bcm_intr_mgmt.[c|h] and bcm_intr_common.[c|h]
 */

// #region Default API

/**
 * Initialize interrupt group state and reset hardware.
 *
 * This function should be called before any other m2m_intr_* functions in this file.
 *
 * @note When using the INTR_GROUP_FLAG_IRQ operating mode flag while also enabling interrupts in
 *       the interrupt group as well, make sure the underlying hardware doesn't generate interrupts
 *       while the driver is still initializing.
 *
 * @param osh			Pointer to OS handle.
 * @param instance		Core instance index.
 * @param group_index		Core interrupt group index.
 * @param flags			Operating mode flags.
 */

INLINE void
BCMINITFN(m2m_intr_group_init)(osl_t *osh, m2m_intr_instance_idx_t instance, m2m_intr_group_idx_t
	group_index, intr_group_flag_t flags)
{
	intr_group_init(m2m_intr_get_core(osh, instance), group_index, m2m_intr_get_group_id(osh,
		group_index), flags);
}

/**
 * Deinitialize interrupt group context and reset hardware.
 *
 * This function should be called before system deinitialisation to make sure no more interrupts
 * are generated.
 *
 * @param osh			Pointer to OS handle.
 * @param instance		Core instance index.
 * @param group_index		Core interrupt group index.
 */

INLINE void
BCMINITFN(m2m_intr_group_deinit)(osl_t *osh, m2m_intr_instance_idx_t instance, m2m_intr_group_idx_t
	group_index)
{
	intr_group_deinit(m2m_intr_get_core(osh, instance), group_index);
}

/**
 * Register a primary interrupt (IRQ) handler.
 *
 * Primary handlers consist of an ISR and/or handler function and are registered for a core IRQ.
 *
 * When an IRQ is received, the registered ISR (if any) is called in interrupt context. If the
 * ISR returns true or if no ISR is registered, a worklet is scheduled for executing the registered
 * handler function (if any).
 *
 * @param osh			Pointer to OS handle.
 * @param instance		Core instance index.
 * @param intmask		Interrupt mask, see @intr_intmask_for_irq
 *				or @intr_intmask_for_core.
 * @param isr_fn		Pointer to interrupt service routine, or NULL.
 * @param isr_cbdata		Interrupt service routine context data.
 * @param handler_fn		Pointer to handler function, or NULL.
 * @param handler_cbdata	Handler function context data.
 * @param priority		Handler function priority.
 * @param quota			Handler function time quota in microseconds.
 * @param thread		Handler function target thread, or NULL for current thread.
 * @param isr_id		ISR id.
 * @param handler_id		Handler function id.
 * @return			Pointer to interrupt handler, or NULL on error.
 */

intr_handler_pri_t*
BCMATTACHFN(m2m_intr_register_primary_internal)(osl_t *osh, m2m_intr_instance_idx_t instance,
	uint32 intmask, pri_isr_fn_t isr_fn, void *isr_cbdata, pri_handler_fn_t handler_fn, void
	*handler_cbdata, priority_t priority, time_us_t quota, osl_ext_task_t *thread, const char
	*isr_id, const char *handler_id)
{
	return intr_register_primary_internal(m2m_intr_get_core(osh, instance), intmask, isr_fn,
		isr_cbdata, handler_fn, handler_cbdata, priority, quota, thread, isr_id,
		handler_id);
}

/**
 * Register a secondary interrupt handler.
 *
 * Secondary handlers consist of an ISR and/or botton-half function and are registered for
 * a (set of) bits in one of the interrupt status registers of a specific core.
 *
 * When the handler interrupt mask (partially) matches the contents of the interrupt status
 * register for which the handler was registered, the registered ISR (if any) is called in
 * interrupt context. If the ISR returns true or if no ISR is registered, a worklet is
 * scheduled for executing the registered handler function (if any).
 *
 * @param osh			Pointer to OS handle.
 * @param instance		Core instance index.
 * @param group_index		Core interrupt group index.
 * @param intmask		Interrupt mask.
 * @param isr_fn		Pointer to interrupt service routine, or NULL.
 * @param isr_cbdata		Interrupt service routine context data.
 * @param handler_fn		Pointer to handler function, or NULL.
 * @param handler_cbdata	Handler function context data.
 * @param priority		Handler function priority.
 * @param quota			Handler function time quota in microseconds.
 * @param thread		Handler function target thread, or NULL for current thread.
 * @param flags			Operating mode flags.
 * @param isr_id		ISR id.
 * @param handler_id		Handler function id.
 * @return			Pointer to interrupt handler, or NULL on error.
 */

intr_handler_t*
BCMATTACHFN(m2m_intr_register_internal)(osl_t *osh, m2m_intr_instance_idx_t instance,
	m2m_intr_group_idx_t group_index, uint32 intmask, isr_fn_t isr_fn, void *isr_cbdata,
	handler_fn_t handler_fn, void *handler_cbdata, priority_t priority, time_us_t quota,
	osl_ext_task_t *thread, intr_handler_flag_t flags, const char *isr_id, const char
	*handler_id)
{
	return intr_register_internal(m2m_intr_get_core(osh, instance), group_index, intmask,
		isr_fn, isr_cbdata, handler_fn, handler_cbdata, priority, quota, thread, flags,
		isr_id, handler_id);
}

/**
 * Register a secondary interrupt handler and enable the associated interrupts.
 *
 * Secondary handlers consist of an ISR and/or botton-half function and are registered for
 * a (set of) bits in one of the interrupt status registers of a specific core.
 *
 * When the handler interrupt mask (partially) matches the contents of the interrupt status
 * register for which the handler was registered, the registered ISR (if any) is called in
 * interrupt context. If the ISR returns true or if no ISR is registered, a worklet is
 * scheduled for executing the registered handler function (if any).
 *
 * @param osh			Pointer to OS handle.
 * @param instance		Core instance index.
 * @param group_index		Core interrupt group index.
 * @param intmask		Interrupt mask.
 * @param isr_fn		Pointer to interrupt service routine, or NULL.
 * @param isr_cbdata		Interrupt service routine context data.
 * @param handler_fn		Pointer to handler function, or NULL.
 * @param handler_cbdata	Handler function context data.
 * @param priority		Handler function priority.
 * @param quota			Handler function time quota in microseconds.
 * @param thread		Handler function target thread, or NULL for current thread.
 * @param flags			Operating mode flags.
 * @param isr_id		ISR id.
 * @param handler_id		Handler function id.
 * @return			Pointer to interrupt handler, or NULL on error.
 */

intr_handler_t*
BCMATTACHFN(m2m_intr_register_and_enable_internal)(osl_t *osh, m2m_intr_instance_idx_t instance,
	m2m_intr_group_idx_t group_index, uint32 intmask, isr_fn_t isr_fn, void *isr_cbdata,
	handler_fn_t handler_fn, void *handler_cbdata, priority_t priority, time_us_t quota,
	osl_ext_task_t *thread, intr_handler_flag_t flags, const char *isr_id, const char
	*handler_id)
{
	intr_handler_t *handler;

	handler = m2m_intr_register_internal(osh, instance, group_index, intmask, isr_fn,
		isr_cbdata, handler_fn, handler_cbdata, priority, quota, thread, flags, isr_id,
		handler_id);
	if (handler != NULL) {
		m2m_intr_enable(osh, instance, group_index, intmask);
	}
	return handler;
}

/**
 * Set the IRQ enable flag.
 *
 * @note The IRQ enable flag is clear upon system start, so needs to be explicitly set to
 *       enable interrupts.
 * @note When the IRQ interrupt enable flag is set, interrupt generation is still subject to
 *       individual interrupt enable bits (@see m2m_intr_enable) and individual interrupt
 *       mask bits (@see m2m_intr_mask).
 *
 * @param osh			Pointer to OS handle.
 * @param instance		Core instance index.
 * @param group_index		Core interrupt group index.
 * @return			TRUE if IRQs were previously enabled.
 */

INLINE bool
m2m_intr_irq_enable(osl_t *osh, m2m_intr_instance_idx_t instance, m2m_intr_group_idx_t group_index)
{
	return intr_irq_enable(m2m_intr_get_core(osh, instance), group_index);
}

/**
 * Clear the IRQ enable flag.
 *
 * @note The IRQ enable flag is clear upon system start, so needs to be explicitly set to
 *       enable interrupts.
 *
 * @param osh			Pointer to OS handle.
 * @param instance		Core instance index.
 * @param group_index		Core interrupt group index.
 * @param cancel		TRUE to cancel pending handler functions.
 * @return			TRUE if IRQs were previously enabled.
 */

INLINE bool
m2m_intr_irq_disable(osl_t *osh, m2m_intr_instance_idx_t instance, m2m_intr_group_idx_t
	group_index, bool cancel)
{
	return intr_irq_disable(m2m_intr_get_core(osh, instance), group_index, cancel);
}

/**
 * Control the IRQ enable flag.
 *
 * @note The IRQ enable flag is clear upon system start, so needs to be explicitly set to
 *       enable interrupts.
 *
 * @param osh			Pointer to OS handle.
 * @param instance		Core instance index.
 * @param group_index		Core interrupt group index.
 * @param enable		TRUE to enable IRQs.
 * @param cancel		TRUE to cancel pending handler functions, only used when disabling.
 * @return			TRUE if IRQs were previously enabled.
 */

INLINE bool
m2m_intr_irq_control(osl_t *osh, m2m_intr_instance_idx_t instance, m2m_intr_group_idx_t
	group_index, bool enable, bool cancel)
{
	if (enable) {
		return intr_irq_enable(m2m_intr_get_core(osh, instance), group_index);
	} else {
		return intr_irq_disable(m2m_intr_get_core(osh, instance), group_index, cancel);
	}
}

/**
 * Get the IRQ enable flag.
 *
 * @param osh			Pointer to OS handle.
 * @param instance		Core instance index.
 * @param group_index		Core interrupt group index.
 * @return			IRQ enable flag.
 */

INLINE bool
m2m_intr_get_irq_enabled(osl_t *osh, m2m_intr_instance_idx_t instance, m2m_intr_group_idx_t
	group_index)
{
	return intr_get_irq_enabled(m2m_intr_get_core(osh, instance), group_index);
}

/**
 * Enable handling of individual interrupts.
 *
 * Enabling an interrupt makes it visible to the rest of the interrupt management layer.
 *
 * @note Individual interrupt enable bits are clear upon system start.
 * @note When enabled, interrupt generation is still subject to the IRQ enable flag
 *       (@see m2m_intr_irq_enable) and individual interrupt mask bits
 *       (@see m2m_intr_mask).
 *
 * @param osh			Pointer to OS handle.
 * @param instance		Core instance index.
 * @param group_index		Core interrupt group index.
 * @param interrupts		Interrupts to enable.
 * @return			Previously enabled interrupts.
 */

INLINE uint32
m2m_intr_enable(osl_t *osh, m2m_intr_instance_idx_t instance, m2m_intr_group_idx_t group_index,
	uint32 interrupts)
{
	return intr_enable(m2m_intr_get_core(osh, instance), group_index, interrupts);
}

/**
 * Disable handling of individual interrupts.
 *
 * Disabling an interrupt makes it invisible to the rest of the interrupt management layer.
 *
 * @note Individual interrupt enable bits are clear upon system start.
 *
 * @param osh			Pointer to OS handle.
 * @param instance		Core instance index.
 * @param group_index		Core interrupt group index.
 * @param interrupts		Interrupts to disable.
 * @return			Previously enabled interrupts.
 */

INLINE uint32
m2m_intr_disable(osl_t *osh, m2m_intr_instance_idx_t instance, m2m_intr_group_idx_t group_index,
	uint32 interrupts)
{
	return intr_disable(m2m_intr_get_core(osh, instance), group_index, interrupts);
}

/**
 * Get the currently handled interrupts.
 *
 * @param osh			Pointer to OS handle.
 * @param instance		Core instance index.
 * @param group_index		Core interrupt group index.
 * @return			Enabled interrupts.
 */

INLINE uint32
m2m_intr_get_enabled(osl_t *osh, m2m_intr_instance_idx_t instance, m2m_intr_group_idx_t group_index)
{
	return intr_get_enabled(m2m_intr_get_core(osh, instance), group_index);
}

/**
 * Process pending interrupts.
 *
 * This function retrieves pending interrupts and looks up the associated handlers that were
 * registered during startup (@see m2m_intr_register_sec), and then invokes any ISRs
 * and/or schedules execution of any handler functions.
 *
 * @note Assumes interrupt management module lock is held.
 *
 * @param osh			Pointer to OS handle.
 * @param instance		Core instance index.
 * @param group_index		Core interrupt group index.
 * @return			Interrupts for which a handler function was scheduled.
 */

INLINE uint32
m2m_intr_process(osl_t *osh, m2m_intr_instance_idx_t instance, m2m_intr_group_idx_t group_index)
{
	return intr_process(m2m_intr_get_core(osh, instance), group_index);
}

/**
 * Manually trigger interrupt processing for specified interrupts, without taking the
 * interrupt management module lock.
 *
 * This function looks up the handlers that were registered during startup
 * (@see m2m_intr_register_sec) and then schedules execution of any handler functions.
 *
 * @note Assumes interrupt management module lock is held.
 * @note Registered ISRs are NOT invoked.
 * @note Will schedule handler functions irrespective of whether corresponding
 *       interrupts are enabled.
 *
 * @param osh			Pointer to OS handle.
 * @param instance		Core instance index.
 * @param group_index		Core interrupt group index.
 * @param interrupts		Interrupts for which to schedule handler functions.
 * @return			Interrupts for which a handler function was scheduled.
 */

INLINE uint32
m2m_intr_trigger_nolock(osl_t *osh, m2m_intr_instance_idx_t instance, m2m_intr_group_idx_t
	group_index, uint32 interrupts)
{
	return intr_trigger_nolock(m2m_intr_get_core(osh, instance), group_index, interrupts);
}

/**
 * Manually trigger interrupt processing for specified interrupts.
 *
 * This function looks up the handlers that were registered during startup
 * (@see m2m_intr_register_sec) and then schedules execution of any handler functions.
 *
 * @note Registered ISRs are NOT invoked.
 * @note Will schedule handler functions irrespective of whether corresponding
 *       interrupts are enabled.
 *
 * @param osh			Pointer to OS handle.
 * @param instance		Core instance index.
 * @param group_index		Core interrupt group index.
 * @param interrupts		Interrupts for which to schedule handler functions.
 * @return			Interrupts for which a handler function was scheduled.
 */

INLINE uint32
m2m_intr_trigger(osl_t *osh, m2m_intr_instance_idx_t instance, m2m_intr_group_idx_t group_index,
	uint32 interrupts)
{
	return intr_trigger(m2m_intr_get_core(osh, instance), group_index, interrupts);
}

/**
 * Cancel any pending handler functions scheduled for processing the specified interrupts.
 *
 * This function will only clear pending state of the specified interrupts, and not
 * clear (acknowledge) hardware interrupt status or unmask (enable) interrupts.
 *
 * Interrupt handlers for cancelled interrupts are still invoked but the intstatus parameter
 * will not include the cancelled interrupts, and may even be zero.
 *
 * @param osh			Pointer to OS handle.
 * @param instance		Core instance index.
 * @param group_index		Core interrupt group index.
 * @param interrupts		Interrupts for which to cancel handler functions.
 * @return			Cancelled interrupts.
 */

INLINE uint32
m2m_intr_cancel(osl_t *osh, m2m_intr_instance_idx_t instance, m2m_intr_group_idx_t group_index,
	uint32 interrupts)
{
	return intr_cancel(m2m_intr_get_core(osh, instance), group_index, interrupts);
}

/**
 * Cancel the primary handler function.
 *
 * @param osh			Pointer to OS handle.
 * @param instance		Core instance index.
 * @return			FALSE if the handler was being executed at the time of the call.
 */

INLINE bool
m2m_intr_cancel_primary(osl_t *osh, m2m_intr_instance_idx_t instance)
{
	return intr_cancel_primary(m2m_intr_get_core(osh, instance));
}

/**
 * Ensure a previous bus operation has completed.
 *
 * Due to bus level write buffering, on systems based on AHB or AHB Lite bus a dummy read through
 * the bus bridge may be needed to ensure the bus bridge has completed the previous operation.
 *
 * @param osh			Pointer to OS handle.
 * @param instance		Core instance index.
 * @param group_index		Core interrupt group index.
 */

INLINE void
m2m_intr_sync(osl_t *osh, m2m_intr_instance_idx_t instance, m2m_intr_group_idx_t group_index)
{
	intr_sync(m2m_intr_get_core(osh, instance), group_index);
}

/**
 * Enable tracing for the specified core.
 *
 * @param osh			Pointer to OS handle.
 * @param instance		Core instance index.
 * @param enable		TRUE to enable tracing.
 */

INLINE void
m2m_intr_core_trace(osl_t *osh, m2m_intr_instance_idx_t instance, bool enable)
{
	intr_core_trace(m2m_intr_get_core(osh, instance), enable);
}

/**
 * Enable tracing for the specified interrupt context.
 *
 * @param osh			Pointer to OS handle.
 * @param instance		Core instance index.
 * @param group_index		Core interrupt group index.
 * @param enable		TRUE to enable tracing.
 */

INLINE void
m2m_intr_group_trace(osl_t *osh, m2m_intr_instance_idx_t instance, m2m_intr_group_idx_t
	group_index, bool enable)
{
	intr_group_trace(m2m_intr_get_core(osh, instance), group_index, enable);
}

/**
 * Get core instance identifier.
 *
 * @param osh			Pointer to OS handle.
 * @param instance		Core instance index.
 * @return			Pointer to core instance identifier string.
 */

INLINE const char*
m2m_intr_get_instance_id(osl_t *osh, m2m_intr_instance_idx_t instance)
{
#if defined(BCMDBG)
	ASSERT(instance < M2M_INTR_CORE_COUNT);
	return m2m_intr_instance_identifiers[instance];
#else /* BCMDBG */
	return "";
#endif /* BCMDBG */
}

/**
 * Get interrupt group identifier.
 *
 * @param osh			Pointer to OS handle.
 * @param group_index		Core interrupt group index.
 * @return			Pointer to interrupt group identifier string.
 */

INLINE const char*
m2m_intr_get_group_id(osl_t *osh, m2m_intr_group_idx_t group_index)
{
#if defined(BCMDBG)
	ASSERT(group_index < M2M_INTR_GROUP_COUNT);
	return m2m_intr_group_identifiers[group_index];
#else /* BCMDBG */
	return "";
#endif /* BCMDBG */
}

// #endregion

// #region Extended API

/**
 * Get interrupt group state.
 *
 * @param osh			Pointer to OS handle.
 * @param instance		Core instance index.
 * @param group_index		Core interrupt group index.
 * @return			Interrupt group state.
 */

INLINE intr_state_t*
m2m_intr_get_state(osl_t *osh, m2m_intr_instance_idx_t instance, m2m_intr_group_idx_t group_index)
{
	return intr_get_state(m2m_intr_get_core(osh, instance), group_index);
}

/**
 * Get the current hardware interrupt status, ignoring disabled interrupts.
 *
 * @note Assumes interrupt management module lock is held.
 *
 * @param osh			Pointer to OS handle.
 * @param instance		Core instance index.
 * @param group_index		Core interrupt group index.
 * @param clear			TRUE to also clear active interrupts.
 * @return			Active interrupt status.
 */

INLINE uint32
m2m_intr_get_status(osl_t *osh, m2m_intr_instance_idx_t instance, m2m_intr_group_idx_t group_index,
	bool clear)
{
	return intr_get_status(m2m_intr_get_core(osh, instance), group_index, clear);
}

/**
 * Clear (acknowledge) hardware interrupt status.
 *
 * @note Assumes interrupt management module lock is held.
 * @note This should be the only function writting to the hardware interrupt status registers.
 *
 * @param osh			Pointer to OS handle.
 * @param instance		Core instance index.
 * @param group_index		Core interrupt group index.
 * @param interrupts		Interrupts to clear.
 */

INLINE void
m2m_intr_clear_status(osl_t *osh, m2m_intr_instance_idx_t instance, m2m_intr_group_idx_t
	group_index, uint32 interrupts)
{
	intr_clear_status(m2m_intr_get_core(osh, instance), group_index, interrupts);
}

/**
 * Mask (disable) individual interrupts.
 *
 * @note Assumes interrupt management module lock is held.
 * @note Individual interrupt mask bits are clear upon system start, allowing interrupts to
 *       be generated.
 *
 * @param osh			Pointer to OS handle.
 * @param instance		Core instance index.
 * @param group_index		Core interrupt group index.
 * @param interrupts		Interrupts to mask.
 */

INLINE void
m2m_intr_mask(osl_t *osh, m2m_intr_instance_idx_t instance, m2m_intr_group_idx_t group_index,
	uint32 interrupts)
{
	intr_mask(m2m_intr_get_core(osh, instance), group_index, interrupts);
}

/**
 * Unmask (enable) individual interrupts.
 *
 * @note Assumes interrupt management module lock is held.
 * @note Individual interrupt mask bits are clear upon system start.
 * @note When unmasked, interrupt generation is still subject to the IRQ enable flag
 *       (@see m2m_intr_irq_enable) and individual interrupt enable bits
 *       (@see m2m_intr_enable).
 *
 * @param osh			Pointer to OS handle.
 * @param instance		Core instance index.
 * @param group_index		Core interrupt group index.
 * @param interrupts		Interrupts to unmask.
 */

INLINE void
m2m_intr_unmask(osl_t *osh, m2m_intr_instance_idx_t instance, m2m_intr_group_idx_t group_index,
	uint32 interrupts)
{
	intr_unmask(m2m_intr_get_core(osh, instance), group_index, interrupts);
}

/**
 * Get the currently masked (disabled) interrupts.
 *
 * @param osh			Pointer to OS handle.
 * @param instance		Core instance index.
 * @param group_index		Core interrupt group index.
 * @return			Masked interrupts.
 */

INLINE uint32
m2m_intr_get_masked(osl_t *osh, m2m_intr_instance_idx_t instance, m2m_intr_group_idx_t group_index)
{
	return intr_get_masked(m2m_intr_get_core(osh, instance), group_index);
}

/**
 * Mark individual interrupts as pending.
 *
 * Pending state indicates which interrupts are to be handled by their associated
 * handler functions.
 *
 * @note Assumes interrupt management module lock is held.
 *
 * @param osh			Pointer to OS handle.
 * @param instance		Core instance index.
 * @param group_index		Core interrupt group index.
 * @param interrupts		Interrupts to mark as pending.
 */

INLINE void
m2m_intr_set_pending(osl_t *osh, m2m_intr_instance_idx_t instance, m2m_intr_group_idx_t
	group_index, uint32 interrupts)
{
	intr_set_pending(m2m_intr_get_core(osh, instance), group_index, interrupts);
}

/**
 * Mark individual interrupts as non-pending.
 *
 * Pending state indicates which interrupts are to be handled by their associated
 * handler functions.
 *
 * @note Assumes interrupt management module lock is held.
 *
 * @param osh			Pointer to OS handle.
 * @param instance		Core instance index.
 * @param group_index		Core interrupt group index.
 * @param interrupts		Interrupts to mark as non-pending.
 */

INLINE void
m2m_intr_clear_pending(osl_t *osh, m2m_intr_instance_idx_t instance, m2m_intr_group_idx_t
	group_index, uint32 interrupts)
{
	intr_clear_pending(m2m_intr_get_core(osh, instance), group_index, interrupts);
}

/**
 * Get the currently pending interrupts.
 *
 * Pending state indicates which interrupts are to be handled by their associated handler
 * functions. Note that interrupts are marked as pending after any associated ISRs have been
 * executed, so this function cannot be used to get the current status in an ISR. Instead, the
 * intstatus argument should be used.
 *
 * @note Assumes interrupt management module lock is held.
 *
 * @param osh			Pointer to OS handle.
 * @param instance		Core instance index.
 * @param group_index		Core interrupt group index.
 * @return			Pending interrupts.
 */

INLINE uint32
m2m_intr_get_pending(osl_t *osh, m2m_intr_instance_idx_t instance, m2m_intr_group_idx_t group_index)
{
	return intr_get_pending(m2m_intr_get_core(osh, instance), group_index);
}

/**
 * Reset interrupt status for the specified group.
 *
 * Clears pending state of all interrupts to have them ignored by any pending handler functions,
 * clears (acknowledges) hardware interrupt status, and unmasks (enables) interrupts.
 *
 * @param osh			Pointer to OS handle.
 * @param instance		Core instance index.
 * @param group_index		Core interrupt group index.
 */

INLINE void
m2m_intr_reset(osl_t *osh, m2m_intr_instance_idx_t instance, m2m_intr_group_idx_t group_index)
{
	intr_reset(m2m_intr_get_core(osh, instance), group_index);
}

/**
 * Reset interrupt status for all groups associated with the specified core.
 *
 * Clears pending state of all interrupts to have them ignored by any pending handler functions,
 * cancels any pending primary handlers, clears (acknowledges) hardware interrupt status, and
 * unmasks (enables) interrupts.
 *
 * @param osh			Pointer to OS handle.
 * @param instance		Core instance index.
 */

INLINE void
m2m_intr_reset_all(osl_t *osh, m2m_intr_instance_idx_t instance)
{
	intr_reset_all(m2m_intr_get_core(osh, instance));
}

// #endregion
