/** \file pciedev_intr.c
 *
 * PCIEDEV interrupt management.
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
 * $Id: pciedev_intr.c 854293 2025-04-08 07:47:32Z $
 */

/*
 * This file was generated from the template components/codegen/IMM/pciedev_intr.template.c
 *
 * Changes should ideally be made to the template, after which this file should be regenerated
 * by running the components/codegen/IMM/generate_all.sh script. Alternatively, changes made to
 * this file should be merged back to the template to avoid them being lost when this file is
 * generated again. For more information, see
 * https://confluence.broadcom.net/display/BCAWLAN/Code+generation+tool
 */

#include <pciedev_intr.h>
#include <bcm_globals.h>
#include <pciedev_dmaindices.h>
#include <pciedev_priv.h>
#include <pcie_core.h>

#if defined(BCMDBG)

/* Core instance identifiers */
static const char* pciedev_intr_instance_identifiers[] = {
	"PCIEDEV"
};

/* Interrupt group identifiers */
static const char* pciedev_intr_group_identifiers[] = {
	"PCIEDEV_MAIN",
	"PCIEDEV_DMA_H2D_0",
	"PCIEDEV_DMA_H2D_1",
	"PCIEDEV_DMA_H2D_2",
	"PCIEDEV_DMA_D2H_0",
	"PCIEDEV_DMA_D2H_1",
	"PCIEDEV_DMA_D2H_2",
	"PCIEDEV_DMA_H2D_FRG",
	"PCIEDEV_DMA_H2D_FRG1",
};

#endif /* BCMDBG */

static intr_hal_t pciedev_intr_hal;

/**
 * Get a pointer to the per-driver pciedev core interrupt context.
 *
 * @param osh			Pointer to OS handle. This value is only used in NIC driver model.
 * @return			Pointer to pciedev interrupt context.
 */

INLINE intr_core_t*
pciedev_intr_get_core(osl_t *osh)
{
	/* Read handle from per-driver storage */
	return globals(osh)->pciedev_intr_core;
}

/**
 * Store a pointer to the per-driver pciedev core interrupt context.
 *
 * @param osh			Pointer to OS handle. This value is only used in NIC driver model.
 * @param info			Pointer to pciedev interrupt context.
 */

static void
BCMATTACHFN(pciedev_intr_set_core)(osl_t *osh, intr_core_t *core)
{
	/* Store handle in per-driver storage */
	globals(osh)->pciedev_intr_core = core;
}

/**
 * Create and initialize a pciedev core interrupt context with any data required by the
 * interrupt register access functions in the @see pciedev_intr_hal abstraction layer.
 *
 * The context is stored in per-driver storage for retrieval through @see pciedev_intr_get_core.
 *
 * @param osh			Pointer to OS handle.
 * @param regs			Pointer to SBPCIE registers.
 * @param autoregs		Pointer to PCIE registers.
 * @param flags			Operating mode flags.
 * @return			TRUE on success.
 */

bool
BCMATTACHFN(pciedev_intr_core_init)(osl_t *osh, sbpcieregs_t *regs, struct _autoreg *autoregs,
	intr_core_flag_t flags)
{
	intr_core_t *core;

	ASSERT(pciedev_intr_get_core(osh) == NULL);
	ASSERT(regs != NULL);
	ASSERT(autoregs != NULL);

	core = intr_core_init(intr_get_inst(osh), PCIEDEV_INTR_GROUP_COUNT, &pciedev_intr_hal,
		sizeof(pciedev_intr_hal_info_t), pciedev_intr_get_instance_id(osh), flags);
	if (core != NULL) {
		/* Do any core-specific initialization */
		pciedev_intr_hal_info_t* info = (pciedev_intr_hal_info_t*)core->hal_info;
		info->osh      = osh;
		info->regs     = regs;
		info->autoregs = autoregs;

		/* Store context in per-driver storage */
		pciedev_intr_set_core(osh, core);
	}

	ASSERT(core != NULL);
	return core != NULL;
}

/**
 * Destroy a pciedev core interrupt context.
 *
 * The context is removed from per-driver storage (@see pciedev_intr_get_core).
 *
 * @param osh			Pointer to OS handle.
 */

void
BCMATTACHFN(pciedev_intr_core_deinit)(osl_t *osh)
{
	intr_core_t *core = pciedev_intr_get_core(osh);
	if (core != NULL) {
		/* Remove context from per-driver storage */
		pciedev_intr_set_core(osh, NULL);

		intr_core_deinit(core);
	}
}

#define PCIEREG(regs, name)		(&((regs)->u.pcie2.name))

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
pciedev_intr_intmask_read(void *hal_info, pciedev_intr_group_idx_t group_index)
{
#if defined(BCMDBG)
	pciedev_intr_hal_info_t *info = (pciedev_intr_hal_info_t*)hal_info;
	sbpcieregs_t *regs = info->regs;
	osl_t *osh = info->osh;

	switch (group_index) {
	case PCIEDEV_INTR_MAIN:		return R_REG(osh, PCIE_intmask(info->autoregs));
	case PCIEDEV_INTR_DMA_H2D_0:	return R_REG(osh, PCIEREG(regs, h2d_intmask_0));
	case PCIEDEV_INTR_DMA_H2D_1:	return R_REG(osh, PCIEREG(regs, h2d_intmask_1));
	case PCIEDEV_INTR_DMA_H2D_2:	return R_REG(osh, PCIEREG(regs, h2d_intmask_2));
	case PCIEDEV_INTR_DMA_D2H_0:	return R_REG(osh, PCIEREG(regs, d2h_intmask_0));
	case PCIEDEV_INTR_DMA_D2H_1:	return R_REG(osh, PCIEREG(regs, d2h_intmask_1));
	case PCIEDEV_INTR_DMA_D2H_2:	return R_REG(osh, PCIEREG(regs, d2h_intmask_2));
	case PCIEDEV_INTR_DMA_H2D_FRG:	return R_REG(osh, PCIEREG(regs, h2d_frg_intmask_2));
	case PCIEDEV_INTR_DMA_H2D_FRG1: return R_REG(osh, PCIEREG(regs, h2d_frg_intmask1_2));
	default:			ASSERT(0); return 0;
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
pciedev_intr_intmask_write(void *hal_info, pciedev_intr_group_idx_t group_index, uint32 value)
{
	pciedev_intr_hal_info_t *info = (pciedev_intr_hal_info_t*)hal_info;
	sbpcieregs_t *regs = info->regs;
	osl_t *osh = info->osh;

	switch (group_index) {
	case PCIEDEV_INTR_MAIN:		W_REG(osh, PCIE_intmask(info->autoregs), value); break;
	case PCIEDEV_INTR_DMA_H2D_0:	W_REG(osh, PCIEREG(regs, h2d_intmask_0), value); break;
	case PCIEDEV_INTR_DMA_H2D_1:	W_REG(osh, PCIEREG(regs, h2d_intmask_1), value); break;
	case PCIEDEV_INTR_DMA_H2D_2:	W_REG(osh, PCIEREG(regs, h2d_intmask_2), value); break;
	case PCIEDEV_INTR_DMA_D2H_0:	W_REG(osh, PCIEREG(regs, d2h_intmask_0), value); break;
	case PCIEDEV_INTR_DMA_D2H_1:	W_REG(osh, PCIEREG(regs, d2h_intmask_1), value); break;
	case PCIEDEV_INTR_DMA_D2H_2:	W_REG(osh, PCIEREG(regs, d2h_intmask_2), value); break;
	case PCIEDEV_INTR_DMA_H2D_FRG:	W_REG(osh, PCIEREG(regs, h2d_frg_intmask_2), value); break;
	case PCIEDEV_INTR_DMA_H2D_FRG1: W_REG(osh, PCIEREG(regs, h2d_frg_intmask1_2), value); break;
	default:			ASSERT(0); break;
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
pciedev_intr_intstatus_read(void *hal_info, pciedev_intr_group_idx_t group_index)
{
	pciedev_intr_hal_info_t *info = (pciedev_intr_hal_info_t*)hal_info;
	sbpcieregs_t *regs = info->regs;
	osl_t *osh = info->osh;

	switch (group_index) {
	case PCIEDEV_INTR_MAIN:		return R_REG(osh, PCIE_intstatus(info->autoregs));
	case PCIEDEV_INTR_DMA_H2D_0:	return R_REG(osh, PCIEREG(regs, h2d_intstat_0));
	case PCIEDEV_INTR_DMA_H2D_1:	return R_REG(osh, PCIEREG(regs, h2d_intstat_1));
	case PCIEDEV_INTR_DMA_H2D_2:	return R_REG(osh, PCIEREG(regs, h2d_intstat_2));
	case PCIEDEV_INTR_DMA_D2H_0:	return R_REG(osh, PCIEREG(regs, d2h_intstat_0));
	case PCIEDEV_INTR_DMA_D2H_1:	return R_REG(osh, PCIEREG(regs, d2h_intstat_1));
	case PCIEDEV_INTR_DMA_D2H_2:	return R_REG(osh, PCIEREG(regs, d2h_intstat_2));
	case PCIEDEV_INTR_DMA_H2D_FRG:	return R_REG(osh, PCIEREG(regs, h2d_frg_intstat_2));
	case PCIEDEV_INTR_DMA_H2D_FRG1:	return R_REG(osh, PCIEREG(regs, h2d_frg_intstat1_2));
	default:			ASSERT(0); return 0;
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
pciedev_intr_intstatus_write(void *hal_info, pciedev_intr_group_idx_t group_index, uint32 value)
{
	pciedev_intr_hal_info_t *info = (pciedev_intr_hal_info_t*)hal_info;
	sbpcieregs_t *regs = info->regs;
	osl_t *osh = info->osh;

	ASSERT(value != 0);

	switch (group_index) {
	case PCIEDEV_INTR_MAIN:		W_REG(osh, PCIE_intstatus(info->autoregs), value); break;
	case PCIEDEV_INTR_DMA_H2D_0:	W_REG(osh, PCIEREG(regs, h2d_intstat_0), value); break;
	case PCIEDEV_INTR_DMA_H2D_1:	W_REG(osh, PCIEREG(regs, h2d_intstat_1), value); break;
	case PCIEDEV_INTR_DMA_H2D_2:	W_REG(osh, PCIEREG(regs, h2d_intstat_2), value); break;
	case PCIEDEV_INTR_DMA_D2H_0:	W_REG(osh, PCIEREG(regs, d2h_intstat_0), value); break;
	case PCIEDEV_INTR_DMA_D2H_1:	W_REG(osh, PCIEREG(regs, d2h_intstat_1), value); break;
	case PCIEDEV_INTR_DMA_D2H_2:	W_REG(osh, PCIEREG(regs, d2h_intstat_2), value); break;
	case PCIEDEV_INTR_DMA_H2D_FRG:	W_REG(osh, PCIEREG(regs, h2d_frg_intstat_2), value); break;
	case PCIEDEV_INTR_DMA_H2D_FRG1: W_REG(osh, PCIEREG(regs, h2d_frg_intstat1_2), value); break;
	default:			ASSERT(0); break;
	}
}

/* Abstraction layer for accessing interrupt mask and status registers */
static intr_hal_t pciedev_intr_hal = {
	pciedev_intr_intmask_read,
	pciedev_intr_intmask_write,
	pciedev_intr_intstatus_read,
	pciedev_intr_intstatus_write
};

/*
 * The following functions implement a thin wrapper around a common implementation
 * in @see bcm_intr_mgmt.[c|h] and bcm_intr_common.[c|h]
 */

// #region Default API

/**
 * Initialize interrupt group state and reset hardware.
 *
 * This function should be called before any other pciedev_intr_* functions in this file.
 *
 * @note When using the INTR_GROUP_FLAG_IRQ operating mode flag while also enabling interrupts in
 *       the interrupt group as well, make sure the underlying hardware doesn't generate interrupts
 *       while the driver is still initializing.
 *
 * @param osh			Pointer to OS handle.
 * @param group_index		Core interrupt group index.
 * @param flags			Operating mode flags.
 */

INLINE void
BCMINITFN(pciedev_intr_group_init)(osl_t *osh, pciedev_intr_group_idx_t group_index,
	intr_group_flag_t flags)
{
	intr_group_init(pciedev_intr_get_core(osh), group_index, pciedev_intr_get_group_id(osh,
		group_index), flags);
}

/**
 * Deinitialize interrupt group context and reset hardware.
 *
 * This function should be called before system deinitialisation to make sure no more interrupts
 * are generated.
 *
 * @param osh			Pointer to OS handle.
 * @param group_index		Core interrupt group index.
 */

INLINE void
BCMINITFN(pciedev_intr_group_deinit)(osl_t *osh, pciedev_intr_group_idx_t group_index)
{
	intr_group_deinit(pciedev_intr_get_core(osh), group_index);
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
BCMATTACHFN(pciedev_intr_register_primary_internal)(osl_t *osh, uint32 intmask, pri_isr_fn_t
	isr_fn, void *isr_cbdata, pri_handler_fn_t handler_fn, void *handler_cbdata, priority_t
	priority, time_us_t quota, osl_ext_task_t *thread, const char *isr_id, const char
	*handler_id)
{
	return intr_register_primary_internal(pciedev_intr_get_core(osh), intmask, isr_fn,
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
BCMATTACHFN(pciedev_intr_register_internal)(osl_t *osh, pciedev_intr_group_idx_t group_index,
	uint32 intmask, isr_fn_t isr_fn, void *isr_cbdata, handler_fn_t handler_fn, void
	*handler_cbdata, priority_t priority, time_us_t quota, osl_ext_task_t *thread,
	intr_handler_flag_t flags, const char *isr_id, const char *handler_id)
{
	return intr_register_internal(pciedev_intr_get_core(osh), group_index, intmask, isr_fn,
		isr_cbdata, handler_fn, handler_cbdata, priority, quota, thread, flags, isr_id,
		handler_id);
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
BCMATTACHFN(pciedev_intr_register_and_enable_internal)(osl_t *osh, pciedev_intr_group_idx_t
	group_index, uint32 intmask, isr_fn_t isr_fn, void *isr_cbdata, handler_fn_t handler_fn,
	void *handler_cbdata, priority_t priority, time_us_t quota, osl_ext_task_t *thread,
	intr_handler_flag_t flags, const char *isr_id, const char *handler_id)
{
	intr_handler_t *handler;

	handler = pciedev_intr_register_internal(osh, group_index, intmask, isr_fn, isr_cbdata,
		handler_fn, handler_cbdata, priority, quota, thread, flags, isr_id, handler_id);
	if (handler != NULL) {
		pciedev_intr_enable(osh, group_index, intmask);
	}
	return handler;
}

/**
 * Set the IRQ enable flag.
 *
 * @note The IRQ enable flag is clear upon system start, so needs to be explicitly set to
 *       enable interrupts.
 * @note When the IRQ interrupt enable flag is set, interrupt generation is still subject to
 *       individual interrupt enable bits (@see pciedev_intr_enable) and individual interrupt
 *       mask bits (@see pciedev_intr_mask).
 *
 * @param osh			Pointer to OS handle.
 * @param group_index		Core interrupt group index.
 * @return			TRUE if IRQs were previously enabled.
 */

INLINE bool
pciedev_intr_irq_enable(osl_t *osh, pciedev_intr_group_idx_t group_index)
{
	return intr_irq_enable(pciedev_intr_get_core(osh), group_index);
}

/**
 * Clear the IRQ enable flag.
 *
 * @note The IRQ enable flag is clear upon system start, so needs to be explicitly set to
 *       enable interrupts.
 *
 * @param osh			Pointer to OS handle.
 * @param group_index		Core interrupt group index.
 * @param cancel		TRUE to cancel pending handler functions.
 * @return			TRUE if IRQs were previously enabled.
 */

INLINE bool
pciedev_intr_irq_disable(osl_t *osh, pciedev_intr_group_idx_t group_index, bool cancel)
{
	return intr_irq_disable(pciedev_intr_get_core(osh), group_index, cancel);
}

/**
 * Control the IRQ enable flag.
 *
 * @note The IRQ enable flag is clear upon system start, so needs to be explicitly set to
 *       enable interrupts.
 *
 * @param osh			Pointer to OS handle.
 * @param group_index		Core interrupt group index.
 * @param enable		TRUE to enable IRQs.
 * @param cancel		TRUE to cancel pending handler functions, only used when disabling.
 * @return			TRUE if IRQs were previously enabled.
 */

INLINE bool
pciedev_intr_irq_control(osl_t *osh, pciedev_intr_group_idx_t group_index, bool enable, bool cancel)
{
	if (enable) {
		return intr_irq_enable(pciedev_intr_get_core(osh), group_index);
	} else {
		return intr_irq_disable(pciedev_intr_get_core(osh), group_index, cancel);
	}
}

/**
 * Get the IRQ enable flag.
 *
 * @param osh			Pointer to OS handle.
 * @param group_index		Core interrupt group index.
 * @return			IRQ enable flag.
 */

INLINE bool
pciedev_intr_get_irq_enabled(osl_t *osh, pciedev_intr_group_idx_t group_index)
{
	return intr_get_irq_enabled(pciedev_intr_get_core(osh), group_index);
}

/**
 * Enable handling of individual interrupts.
 *
 * Enabling an interrupt makes it visible to the rest of the interrupt management layer.
 *
 * @note Individual interrupt enable bits are clear upon system start.
 * @note When enabled, interrupt generation is still subject to the IRQ enable flag
 *       (@see pciedev_intr_irq_enable) and individual interrupt mask bits
 *       (@see pciedev_intr_mask).
 *
 * @param osh			Pointer to OS handle.
 * @param group_index		Core interrupt group index.
 * @param interrupts		Interrupts to enable.
 * @return			Previously enabled interrupts.
 */

INLINE uint32
pciedev_intr_enable(osl_t *osh, pciedev_intr_group_idx_t group_index, uint32 interrupts)
{
	return intr_enable(pciedev_intr_get_core(osh), group_index, interrupts);
}

/**
 * Disable handling of individual interrupts.
 *
 * Disabling an interrupt makes it invisible to the rest of the interrupt management layer.
 *
 * @note Individual interrupt enable bits are clear upon system start.
 *
 * @param osh			Pointer to OS handle.
 * @param group_index		Core interrupt group index.
 * @param interrupts		Interrupts to disable.
 * @return			Previously enabled interrupts.
 */

INLINE uint32
pciedev_intr_disable(osl_t *osh, pciedev_intr_group_idx_t group_index, uint32 interrupts)
{
	return intr_disable(pciedev_intr_get_core(osh), group_index, interrupts);
}

/**
 * Get the currently handled interrupts.
 *
 * @param osh			Pointer to OS handle.
 * @param group_index		Core interrupt group index.
 * @return			Enabled interrupts.
 */

INLINE uint32
pciedev_intr_get_enabled(osl_t *osh, pciedev_intr_group_idx_t group_index)
{
	return intr_get_enabled(pciedev_intr_get_core(osh), group_index);
}

/**
 * Process pending interrupts.
 *
 * This function retrieves pending interrupts and looks up the associated handlers that were
 * registered during startup (@see pciedev_intr_register_sec), and then invokes any ISRs
 * and/or schedules execution of any handler functions.
 *
 * @note Assumes interrupt management module lock is held.
 *
 * @param osh			Pointer to OS handle.
 * @param group_index		Core interrupt group index.
 * @return			Interrupts for which a handler function was scheduled.
 */

INLINE uint32
pciedev_intr_process(osl_t *osh, pciedev_intr_group_idx_t group_index)
{
	return intr_process(pciedev_intr_get_core(osh), group_index);
}

/**
 * Manually trigger interrupt processing for specified interrupts, without taking the
 * interrupt management module lock.
 *
 * This function looks up the handlers that were registered during startup
 * (@see pciedev_intr_register_sec) and then schedules execution of any handler functions.
 *
 * @note Assumes interrupt management module lock is held.
 * @note Registered ISRs are NOT invoked.
 * @note Will schedule handler functions irrespective of whether corresponding
 *       interrupts are enabled.
 *
 * @param osh			Pointer to OS handle.
 * @param group_index		Core interrupt group index.
 * @param interrupts		Interrupts for which to schedule handler functions.
 * @return			Interrupts for which a handler function was scheduled.
 */

INLINE uint32
pciedev_intr_trigger_nolock(osl_t *osh, pciedev_intr_group_idx_t group_index, uint32 interrupts)
{
	return intr_trigger_nolock(pciedev_intr_get_core(osh), group_index, interrupts);
}

/**
 * Manually trigger interrupt processing for specified interrupts.
 *
 * This function looks up the handlers that were registered during startup
 * (@see pciedev_intr_register_sec) and then schedules execution of any handler functions.
 *
 * @note Registered ISRs are NOT invoked.
 * @note Will schedule handler functions irrespective of whether corresponding
 *       interrupts are enabled.
 *
 * @param osh			Pointer to OS handle.
 * @param group_index		Core interrupt group index.
 * @param interrupts		Interrupts for which to schedule handler functions.
 * @return			Interrupts for which a handler function was scheduled.
 */

INLINE uint32
pciedev_intr_trigger(osl_t *osh, pciedev_intr_group_idx_t group_index, uint32 interrupts)
{
	return intr_trigger(pciedev_intr_get_core(osh), group_index, interrupts);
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
 * @param group_index		Core interrupt group index.
 * @param interrupts		Interrupts for which to cancel handler functions.
 * @return			Cancelled interrupts.
 */

INLINE uint32
pciedev_intr_cancel(osl_t *osh, pciedev_intr_group_idx_t group_index, uint32 interrupts)
{
	return intr_cancel(pciedev_intr_get_core(osh), group_index, interrupts);
}

/**
 * Cancel the primary handler function.
 *
 * @param osh			Pointer to OS handle.
 * @return			FALSE if the handler was being executed at the time of the call.
 */

INLINE bool
pciedev_intr_cancel_primary(osl_t *osh)
{
	return intr_cancel_primary(pciedev_intr_get_core(osh));
}

/**
 * Ensure a previous bus operation has completed.
 *
 * Due to bus level write buffering, on systems based on AHB or AHB Lite bus a dummy read through
 * the bus bridge may be needed to ensure the bus bridge has completed the previous operation.
 *
 * @param osh			Pointer to OS handle.
 * @param group_index		Core interrupt group index.
 */

INLINE void
pciedev_intr_sync(osl_t *osh, pciedev_intr_group_idx_t group_index)
{
	intr_sync(pciedev_intr_get_core(osh), group_index);
}

/**
 * Enable tracing for the specified core.
 *
 * @param osh			Pointer to OS handle.
 * @param enable		TRUE to enable tracing.
 */

INLINE void
pciedev_intr_core_trace(osl_t *osh, bool enable)
{
	intr_core_trace(pciedev_intr_get_core(osh), enable);
}

/**
 * Enable tracing for the specified interrupt context.
 *
 * @param osh			Pointer to OS handle.
 * @param group_index		Core interrupt group index.
 * @param enable		TRUE to enable tracing.
 */

INLINE void
pciedev_intr_group_trace(osl_t *osh, pciedev_intr_group_idx_t group_index, bool enable)
{
	intr_group_trace(pciedev_intr_get_core(osh), group_index, enable);
}

/**
 * Get core instance identifier.
 *
 * @param osh			Pointer to OS handle.
 * @return			Pointer to core instance identifier string.
 */

INLINE const char*
pciedev_intr_get_instance_id(osl_t *osh)
{
#if defined(BCMDBG)
	return pciedev_intr_instance_identifiers[0];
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
pciedev_intr_get_group_id(osl_t *osh, pciedev_intr_group_idx_t group_index)
{
#if defined(BCMDBG)
	ASSERT(group_index < PCIEDEV_INTR_GROUP_COUNT);
	return pciedev_intr_group_identifiers[group_index];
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
 * @param group_index		Core interrupt group index.
 * @return			Interrupt group state.
 */

INLINE intr_state_t*
pciedev_intr_get_state(osl_t *osh, pciedev_intr_group_idx_t group_index)
{
	return intr_get_state(pciedev_intr_get_core(osh), group_index);
}

/**
 * Get the current hardware interrupt status, ignoring disabled interrupts.
 *
 * @note Assumes interrupt management module lock is held.
 *
 * @param osh			Pointer to OS handle.
 * @param group_index		Core interrupt group index.
 * @param clear			TRUE to also clear active interrupts.
 * @return			Active interrupt status.
 */

INLINE uint32
pciedev_intr_get_status(osl_t *osh, pciedev_intr_group_idx_t group_index, bool clear)
{
	return intr_get_status(pciedev_intr_get_core(osh), group_index, clear);
}

/**
 * Clear (acknowledge) hardware interrupt status.
 *
 * @note Assumes interrupt management module lock is held.
 * @note This should be the only function writting to the hardware interrupt status registers.
 *
 * @param osh			Pointer to OS handle.
 * @param group_index		Core interrupt group index.
 * @param interrupts		Interrupts to clear.
 */

INLINE void
pciedev_intr_clear_status(osl_t *osh, pciedev_intr_group_idx_t group_index, uint32 interrupts)
{
	intr_clear_status(pciedev_intr_get_core(osh), group_index, interrupts);
}

/**
 * Mask (disable) individual interrupts.
 *
 * @note Assumes interrupt management module lock is held.
 * @note Individual interrupt mask bits are clear upon system start, allowing interrupts to
 *       be generated.
 *
 * @param osh			Pointer to OS handle.
 * @param group_index		Core interrupt group index.
 * @param interrupts		Interrupts to mask.
 */

INLINE void
pciedev_intr_mask(osl_t *osh, pciedev_intr_group_idx_t group_index, uint32 interrupts)
{
	intr_mask(pciedev_intr_get_core(osh), group_index, interrupts);
}

/**
 * Unmask (enable) individual interrupts.
 *
 * @note Assumes interrupt management module lock is held.
 * @note Individual interrupt mask bits are clear upon system start.
 * @note When unmasked, interrupt generation is still subject to the IRQ enable flag
 *       (@see pciedev_intr_irq_enable) and individual interrupt enable bits
 *       (@see pciedev_intr_enable).
 *
 * @param osh			Pointer to OS handle.
 * @param group_index		Core interrupt group index.
 * @param interrupts		Interrupts to unmask.
 */

INLINE void
pciedev_intr_unmask(osl_t *osh, pciedev_intr_group_idx_t group_index, uint32 interrupts)
{
	intr_unmask(pciedev_intr_get_core(osh), group_index, interrupts);
}

/**
 * Get the currently masked (disabled) interrupts.
 *
 * @param osh			Pointer to OS handle.
 * @param group_index		Core interrupt group index.
 * @return			Masked interrupts.
 */

INLINE uint32
pciedev_intr_get_masked(osl_t *osh, pciedev_intr_group_idx_t group_index)
{
	return intr_get_masked(pciedev_intr_get_core(osh), group_index);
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
 * @param group_index		Core interrupt group index.
 * @param interrupts		Interrupts to mark as pending.
 */

INLINE void
pciedev_intr_set_pending(osl_t *osh, pciedev_intr_group_idx_t group_index, uint32 interrupts)
{
	intr_set_pending(pciedev_intr_get_core(osh), group_index, interrupts);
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
 * @param group_index		Core interrupt group index.
 * @param interrupts		Interrupts to mark as non-pending.
 */

INLINE void
pciedev_intr_clear_pending(osl_t *osh, pciedev_intr_group_idx_t group_index, uint32 interrupts)
{
	intr_clear_pending(pciedev_intr_get_core(osh), group_index, interrupts);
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
 * @param group_index		Core interrupt group index.
 * @return			Pending interrupts.
 */

INLINE uint32
pciedev_intr_get_pending(osl_t *osh, pciedev_intr_group_idx_t group_index)
{
	return intr_get_pending(pciedev_intr_get_core(osh), group_index);
}

/**
 * Reset interrupt status for the specified group.
 *
 * Clears pending state of all interrupts to have them ignored by any pending handler functions,
 * clears (acknowledges) hardware interrupt status, and unmasks (enables) interrupts.
 *
 * @param osh			Pointer to OS handle.
 * @param group_index		Core interrupt group index.
 */

INLINE void
pciedev_intr_reset(osl_t *osh, pciedev_intr_group_idx_t group_index)
{
	intr_reset(pciedev_intr_get_core(osh), group_index);
}

/**
 * Reset interrupt status for all groups associated with the specified core.
 *
 * Clears pending state of all interrupts to have them ignored by any pending handler functions,
 * cancels any pending primary handlers, clears (acknowledges) hardware interrupt status, and
 * unmasks (enables) interrupts.
 *
 * @param osh			Pointer to OS handle.
 */

INLINE void
pciedev_intr_reset_all(osl_t *osh)
{
	intr_reset_all(pciedev_intr_get_core(osh));
}

// #endregion
