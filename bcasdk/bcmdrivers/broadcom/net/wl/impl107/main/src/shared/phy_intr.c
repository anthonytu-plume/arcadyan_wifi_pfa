/** \file phy_intr.c
 *
 * PHY interrupt management.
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
 * $Id: phy_intr.c 841201 2024-06-12 12:01:58Z $
 */

/*
 * This file was generated from the template components/codegen/IMM/phy_intr.template.c
 *
 * Changes should ideally be made to the template, after which this file should be regenerated
 * by running the components/codegen/IMM/generate_all.sh script. Alternatively, changes made to
 * this file should be merged back to the template to avoid them being lost when this file is
 * generated again. For more information, see
 * https://confluence.broadcom.net/display/BCAWLAN/Code+generation+tool
 */

#include <phy_intr.h>
#include <bcm_globals.h>
#include <wlc_hw_priv.h>
#include <wlc_phy_hal.h>
#include <wlc_phyreg_ac.h>
#include <phy_ac.h>
#include <phy_ac_info.h>
#include <phy_utils_reg.h>
#ifndef DONGLEBUILD
#include <pcicfg.h>
#endif

#define PHY_IHRP_SPACE_OFFSET		0xe0000 /* currently all chips use the same offset */
#define PHY_IHRP_IRQ_CTRL_SHIFT		0x02000 /* IRQ ctrl reg is @0x2268 byte offset from space */

/* assumes 16-bit register */
#define PHY_DIRECT_R_REG(info, reg)								   \
	R_REG((info)->osh, ((volatile uint16 *)(((volatile uint16*) (info)->phy_direct_base) +	   \
		ACPHY_##reg((info)->pi->pubpi->phy_rev))))
#define PHY_DIRECT_W_REG(info, reg, val)							   \
	W_REG((info)->osh, ((volatile uint16 *)(((volatile uint16*) (info)->phy_direct_base) +	   \
		ACPHY_##reg((info)->pi->pubpi->phy_rev))), (uint16) (val))
#define PHY_DIRECT_R_REGFLD(info, reg, field)							   \
	((PHY_DIRECT_R_REG(info, reg)								   \
	 & ACPHY_##reg##_##field##_##MASK(info->pi->pubpi->phy_rev)) >>				   \
	 ACPHY_##reg##_##field##_##SHIFT(info->pi->pubpi->phy_rev))
#define PHY_DIRECT_MOD_REGFLD(info, reg, field, val)						   \
	PHY_DIRECT_W_REG(info, reg,								   \
	(PHY_DIRECT_R_REG(info, reg)								   \
	 & (~(ACPHY_##reg##_##field##_##MASK(info->pi->pubpi->phy_rev)) |			   \
	 ((val << ACPHY_##reg##_##field##_##SHIFT(info->pi->pubpi->phy_rev)) &			   \
	 (ACPHY_##reg##_##field##_##MASK(info->pi->pubpi->phy_rev))))))

static intr_hal_t phy_intr_hal;

/**
 * Get a pointer to the per-driver phy core interrupt context.
 *
 * @param osh			Pointer to OS handle. This value is only used in NIC driver model.
 * @return			Pointer to phy interrupt context.
 */

INLINE intr_core_t*
phy_intr_get_core(osl_t *osh)
{
	/* Read handle from per-driver storage */
	return globals(osh)->phy_intr_core;
}

/**
 * Store a pointer to the per-driver phy core interrupt context.
 *
 * @param osh			Pointer to OS handle. This value is only used in NIC driver model.
 * @param info			Pointer to phy interrupt context.
 */

static void
BCMATTACHFN(phy_intr_set_core)(osl_t *osh, intr_core_t *core)
{
	/* Store handle in per-driver storage */
	globals(osh)->phy_intr_core = core;
}

/**
 * Create and initialize a phy core interrupt context with any data required by the
 * interrupt register access functions in the @see phy_intr_hal abstraction layer.
 *
 * The context is stored in per-driver storage for retrieval through @see phy_intr_get_core.
 *
 * @note Core context will be deinitialized as part of a call to @see intr_module_deinit.
 *
 * @param osh			Pointer to OS handle.
 * @param wlc_hw		Pointer to MAC context.
 * @param pi			Pointer to PHY context.
 * @param flags			Operating mode flags.
 * @return			TRUE on success.
 */

bool
BCMATTACHFN(phy_intr_core_init)(osl_t *osh, wlc_hw_info_t *wlc_hw, phy_info_t *pi, intr_core_flag_t
	flags)
{
	intr_core_t *core;
	bool ret = FALSE;

	ASSERT(phy_intr_get_core(osh) == NULL);
	ASSERT(wlc_hw != NULL);
	ASSERT(pi != NULL);

	core = intr_core_init(intr_get_inst(osh), PHY_INTR_GROUP_COUNT, &phy_intr_hal,
		sizeof(phy_intr_hal_info_t), phy_intr_get_instance_id(osh), flags);
	if (core != NULL) {
		/* Do any core-specific initialization */
		phy_intr_hal_info_t* info = (phy_intr_hal_info_t*)core->hal_info;
		volatile char* bar0_addr;
		volatile char* base_addr;
		uint32 phy_pa_addr;
		int idx;

		info->osh    = osh;
		info->wlc_hw = wlc_hw;
		info->pi     = pi;

		/* Store context in per-driver storage */
		phy_intr_set_core(osh, core);

		ASSERT(D11REV_GE(wlc_hw->wlc->pub->corerev, 133));

		/* set up access to PHY IRQ control register */
		idx = si_coreidx(wlc_hw->sih);
		base_addr = bar0_addr = si_setcore(wlc_hw->sih, ACPHY_CORE_ID, 0);
		BCM_REFERENCE(base_addr);
		phy_pa_addr = si_addrspace(wlc_hw->sih, CORE_SLAVE_PORT_0, CORE_BASE_ADDR_0);
		(void)si_setcoreidx(wlc_hw->sih, idx);
		phy_pa_addr += PHY_IHRP_SPACE_OFFSET; /* skip ahead to IHRP space */

#if !defined(DONGLEBUILD)
		if (BUSTYPE(wlc_hw->sih->bustype) == PCI_BUS) {
			uintptr checkval;

			/* Use phy_irq_ctrl register, which is high in range
			 * and size of BAR window is only 4K so need to apply shift
			 */
			phy_pa_addr += PHY_IHRP_IRQ_CTRL_SHIFT;
			base_addr -= PHY_IHRP_IRQ_CTRL_SHIFT;
			checkval = 2 /* uint16* */ * ACPHY_phy_irq_ctrl(pi->pubpi->phy_rev);

			si_backplane_pci_config_bar0_ext_win(wlc_hw->sih, phy_pa_addr, 5);
			info->phy_direct_base = base_addr + PCIE2_BAR0_EXT5_WIN_OFFSET;

			/* finally sanity check */
			checkval += (uintptr) info->phy_direct_base;
			ASSERT(checkval >= (uintptr)bar0_addr + PCIE2_BAR0_EXT5_WIN_OFFSET);
			ASSERT(checkval < (uintptr)bar0_addr + PCIE2_BAR0_EXT5_WIN_OFFSET +
				SI_CORE_SIZE);
		} else
#endif /* DONGLEBUILD */
		{
			/* map direct-access PHY register space, large enough to cover registers */
			info->phy_direct_base = (uchar *)REG_MAP(phy_pa_addr, 4 * SI_CORE_SIZE);
		}
		if (info->phy_direct_base != NULL) {
			ret = TRUE;
		}
	}

	ASSERT(ret);
	return ret;
}

/**
 * Destroy a phy core interrupt context.
 *
 * The context is removed from per-driver storage (@see phy_intr_get_core).
 *
 * @param osh			Pointer to OS handle.
 */

void
BCMATTACHFN(phy_intr_core_deinit)(osl_t *osh)
{
	intr_core_t *core = phy_intr_get_core(osh);
	if (core != NULL) {
		/* unmap direct-access PHY register space */
		phy_intr_hal_info_t* info = (phy_intr_hal_info_t*)core->hal_info;
#if !defined(DONGLEBUILD)
		if (BUSTYPE(info->wlc_hw->sih->bustype) == PCI_BUS) {
			/* nothing to be done */
		} else
#endif /* DONGLEBUILD */
		if (info->phy_direct_base != NULL) {
			REG_UNMAP(info->phy_direct_base);
		}
		/* Remove context from per-driver storage */
		phy_intr_set_core(osh, NULL);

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
phy_intr_intmask_read(void *hal_info, phy_intr_group_idx_t group_index)
{
	return 0;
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
phy_intr_intmask_write(void *hal_info, phy_intr_group_idx_t group_index, uint32 value)
{
	phy_intr_hal_info_t *info = (phy_intr_hal_info_t*)hal_info;

	if (info->wlc_hw->clk == FALSE) {
		return;
	}
	/* Ascertain MACPHY clock availability */
	ASSERT((R_REG(info->wlc_hw->osh, D11_PSM_PHY_CTL(info->wlc_hw)) & PHYCTL_PHYCLKEN_GE128) ==
		PHYCTL_PHYCLKEN_GE128);

	PHY_DIRECT_W_REG(info, phy_irq_ctrl, value & 0xff);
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
phy_intr_intstatus_read(void *hal_info, phy_intr_group_idx_t group_index)
{
	phy_intr_hal_info_t *info = (phy_intr_hal_info_t*)hal_info;

	if (info->wlc_hw->clk == FALSE) {
		return 0;
	}
	/* Ascertain MACPHY clock availability */
	ASSERT((R_REG(info->wlc_hw->osh, D11_PSM_PHY_CTL(info->wlc_hw)) & PHYCTL_PHYCLKEN_GE128) ==
		PHYCTL_PHYCLKEN_GE128);

	return (PHY_DIRECT_R_REG(info, phy_irq_ctrl) >> 8) & 0xff;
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
phy_intr_intstatus_write(void *hal_info, phy_intr_group_idx_t group_index, uint32 value)
{
	phy_intr_hal_info_t *info = (phy_intr_hal_info_t*)hal_info;
	uint16 intmask;

	ASSERT(value != 0);

	if (info->wlc_hw->clk == FALSE) {
		return;
	}
	/* Ascertain MACPHY clock availability */
	ASSERT((R_REG(info->wlc_hw->osh, D11_PSM_PHY_CTL(info->wlc_hw)) & PHYCTL_PHYCLKEN_GE128) ==
		PHYCTL_PHYCLKEN_GE128);

	intmask = PHY_DIRECT_R_REG(info, phy_irq_ctrl) & 0xff;
	PHY_DIRECT_W_REG(info, phy_irq_ctrl, ((value & 0xff) << 8) | intmask);
}

/* Abstraction layer for accessing interrupt mask and status registers */
static intr_hal_t phy_intr_hal = {
	phy_intr_intmask_read,
	phy_intr_intmask_write,
	phy_intr_intstatus_read,
	phy_intr_intstatus_write
};

/*
 * The following functions implement a thin wrapper around a common implementation
 * in @see bcm_intr_mgmt.[c|h] and bcm_intr_common.[c|h]
 */

// #region Default API

/**
 * Initialize interrupt group state and reset hardware.
 *
 * This function should be called before any other phy_intr_* functions in this file.
 *
 * @note When using the INTR_GROUP_FLAG_IRQ operating mode flag while also enabling interrupts in
 *       the interrupt group as well, make sure the underlying hardware doesn't generate interrupts
 *       while the driver is still initializing.
 *
 * @param osh			Pointer to OS handle.
 * @param flags			Operating mode flags.
 */

INLINE void
BCMINITFN(phy_intr_group_init)(osl_t *osh, intr_group_flag_t flags)
{
	intr_group_init(phy_intr_get_core(osh), INTR_GROUP_DEFAULT, phy_intr_get_group_id(osh),
		flags);
}

/**
 * Deinitialize interrupt group context and reset hardware.
 *
 * This function should be called before system deinitialisation to make sure no more interrupts
 * are generated.
 *
 * @param osh			Pointer to OS handle.
 */

INLINE void
BCMINITFN(phy_intr_group_deinit)(osl_t *osh)
{
	intr_group_deinit(phy_intr_get_core(osh), INTR_GROUP_DEFAULT);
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
BCMATTACHFN(phy_intr_register_primary_internal)(osl_t *osh, uint32 intmask, pri_isr_fn_t isr_fn,
	void *isr_cbdata, pri_handler_fn_t handler_fn, void *handler_cbdata, priority_t priority,
	time_us_t quota, osl_ext_task_t *thread, const char *isr_id, const char *handler_id)
{
	return intr_register_primary_internal(phy_intr_get_core(osh), intmask, isr_fn, isr_cbdata,
		handler_fn, handler_cbdata, priority, quota, thread, isr_id, handler_id);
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
BCMATTACHFN(phy_intr_register_internal)(osl_t *osh, uint32 intmask, isr_fn_t isr_fn, void
	*isr_cbdata, handler_fn_t handler_fn, void *handler_cbdata, priority_t priority, time_us_t
	quota, osl_ext_task_t *thread, intr_handler_flag_t flags, const char *isr_id, const char
	*handler_id)
{
	return intr_register_internal(phy_intr_get_core(osh), INTR_GROUP_DEFAULT, intmask, isr_fn,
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
BCMATTACHFN(phy_intr_register_and_enable_internal)(osl_t *osh, uint32 intmask, isr_fn_t isr_fn,
	void *isr_cbdata, handler_fn_t handler_fn, void *handler_cbdata, priority_t priority,
	time_us_t quota, osl_ext_task_t *thread, intr_handler_flag_t flags, const char *isr_id,
	const char *handler_id)
{
	intr_handler_t *handler;

	handler = phy_intr_register_internal(osh, intmask, isr_fn, isr_cbdata, handler_fn,
		handler_cbdata, priority, quota, thread, flags, isr_id, handler_id);
	if (handler != NULL) {
		phy_intr_enable(osh, intmask);
	}
	return handler;
}

/**
 * Set the IRQ enable flag.
 *
 * @note The IRQ enable flag is clear upon system start, so needs to be explicitly set to
 *       enable interrupts.
 * @note When the IRQ interrupt enable flag is set, interrupt generation is still subject to
 *       individual interrupt enable bits (@see phy_intr_enable) and individual interrupt
 *       mask bits (@see phy_intr_mask).
 *
 * @param osh			Pointer to OS handle.
 * @return			TRUE if IRQs were previously enabled.
 */

INLINE bool
phy_intr_irq_enable(osl_t *osh)
{
	return intr_irq_enable(phy_intr_get_core(osh), INTR_GROUP_DEFAULT);
}

/**
 * Clear the IRQ enable flag.
 *
 * @note The IRQ enable flag is clear upon system start, so needs to be explicitly set to
 *       enable interrupts.
 *
 * @param osh			Pointer to OS handle.
 * @param cancel		TRUE to cancel pending handler functions.
 * @return			TRUE if IRQs were previously enabled.
 */

INLINE bool
phy_intr_irq_disable(osl_t *osh, bool cancel)
{
	return intr_irq_disable(phy_intr_get_core(osh), INTR_GROUP_DEFAULT, cancel);
}

/**
 * Control the IRQ enable flag.
 *
 * @note The IRQ enable flag is clear upon system start, so needs to be explicitly set to
 *       enable interrupts.
 *
 * @param osh			Pointer to OS handle.
 * @param enable		TRUE to enable IRQs.
 * @param cancel		TRUE to cancel pending handler functions, only used when disabling.
 * @return			TRUE if IRQs were previously enabled.
 */

INLINE bool
phy_intr_irq_control(osl_t *osh, bool enable, bool cancel)
{
	if (enable) {
		return intr_irq_enable(phy_intr_get_core(osh), INTR_GROUP_DEFAULT);
	} else {
		return intr_irq_disable(phy_intr_get_core(osh), INTR_GROUP_DEFAULT, cancel);
	}
}

/**
 * Get the IRQ enable flag.
 *
 * @param osh			Pointer to OS handle.
 * @return			IRQ enable flag.
 */

INLINE bool
phy_intr_get_irq_enabled(osl_t *osh)
{
	return intr_get_irq_enabled(phy_intr_get_core(osh), INTR_GROUP_DEFAULT);
}

/**
 * Enable handling of individual interrupts.
 *
 * Enabling an interrupt makes it visible to the rest of the interrupt management layer.
 *
 * @note Individual interrupt enable bits are clear upon system start.
 * @note When enabled, interrupt generation is still subject to the IRQ enable flag
 *       (@see phy_intr_irq_enable) and individual interrupt mask bits
 *       (@see phy_intr_mask).
 *
 * @param osh			Pointer to OS handle.
 * @param interrupts		Interrupts to enable.
 * @return			Previously enabled interrupts.
 */

INLINE uint32
phy_intr_enable(osl_t *osh, uint32 interrupts)
{
	return intr_enable(phy_intr_get_core(osh), INTR_GROUP_DEFAULT, interrupts);
}

/**
 * Disable handling of individual interrupts.
 *
 * Disabling an interrupt makes it invisible to the rest of the interrupt management layer.
 *
 * @note Individual interrupt enable bits are clear upon system start.
 *
 * @param osh			Pointer to OS handle.
 * @param interrupts		Interrupts to disable.
 * @return			Previously enabled interrupts.
 */

INLINE uint32
phy_intr_disable(osl_t *osh, uint32 interrupts)
{
	return intr_disable(phy_intr_get_core(osh), INTR_GROUP_DEFAULT, interrupts);
}

/**
 * Get the currently handled interrupts.
 *
 * @param osh			Pointer to OS handle.
 * @return			Enabled interrupts.
 */

INLINE uint32
phy_intr_get_enabled(osl_t *osh)
{
	return intr_get_enabled(phy_intr_get_core(osh), INTR_GROUP_DEFAULT);
}

/**
 * Process pending interrupts.
 *
 * This function retrieves pending interrupts and looks up the associated handlers that were
 * registered during startup (@see phy_intr_register_sec), and then invokes any ISRs
 * and/or schedules execution of any handler functions.
 *
 * @note Assumes interrupt management module lock is held.
 *
 * @param osh			Pointer to OS handle.
 * @return			Interrupts for which a handler function was scheduled.
 */

INLINE uint32
phy_intr_process(osl_t *osh)
{
	return intr_process(phy_intr_get_core(osh), INTR_GROUP_DEFAULT);
}

/**
 * Manually trigger interrupt processing for specified interrupts, without taking the
 * interrupt management module lock.
 *
 * This function looks up the handlers that were registered during startup
 * (@see phy_intr_register_sec) and then schedules execution of any handler functions.
 *
 * @note Assumes interrupt management module lock is held.
 * @note Registered ISRs are NOT invoked.
 * @note Will schedule handler functions irrespective of whether corresponding
 *       interrupts are enabled.
 *
 * @param osh			Pointer to OS handle.
 * @param interrupts		Interrupts for which to schedule handler functions.
 * @return			Interrupts for which a handler function was scheduled.
 */

INLINE uint32
phy_intr_trigger_nolock(osl_t *osh, uint32 interrupts)
{
	return intr_trigger_nolock(phy_intr_get_core(osh), INTR_GROUP_DEFAULT, interrupts);
}

/**
 * Manually trigger interrupt processing for specified interrupts.
 *
 * This function looks up the handlers that were registered during startup
 * (@see phy_intr_register_sec) and then schedules execution of any handler functions.
 *
 * @note Registered ISRs are NOT invoked.
 * @note Will schedule handler functions irrespective of whether corresponding
 *       interrupts are enabled.
 *
 * @param osh			Pointer to OS handle.
 * @param interrupts		Interrupts for which to schedule handler functions.
 * @return			Interrupts for which a handler function was scheduled.
 */

INLINE uint32
phy_intr_trigger(osl_t *osh, uint32 interrupts)
{
	return intr_trigger(phy_intr_get_core(osh), INTR_GROUP_DEFAULT, interrupts);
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
 * @param interrupts		Interrupts for which to cancel handler functions.
 * @return			Cancelled interrupts.
 */

INLINE uint32
phy_intr_cancel(osl_t *osh, uint32 interrupts)
{
	return intr_cancel(phy_intr_get_core(osh), INTR_GROUP_DEFAULT, interrupts);
}

/**
 * Cancel the primary handler function.
 *
 * @param osh			Pointer to OS handle.
 * @return			FALSE if the handler was being executed at the time of the call.
 */

INLINE bool
phy_intr_cancel_primary(osl_t *osh)
{
	return intr_cancel_primary(phy_intr_get_core(osh));
}

/**
 * Ensure a previous bus operation has completed.
 *
 * Due to bus level write buffering, on systems based on AHB or AHB Lite bus a dummy read through
 * the bus bridge may be needed to ensure the bus bridge has completed the previous operation.
 *
 * @param osh			Pointer to OS handle.
 */

INLINE void
phy_intr_sync(osl_t *osh)
{
	intr_sync(phy_intr_get_core(osh), INTR_GROUP_DEFAULT);
}

/**
 * Enable tracing for the specified core.
 *
 * @param osh			Pointer to OS handle.
 * @param enable		TRUE to enable tracing.
 */

INLINE void
phy_intr_core_trace(osl_t *osh, bool enable)
{
	intr_core_trace(phy_intr_get_core(osh), enable);
}

/**
 * Enable tracing for the specified interrupt context.
 *
 * @param osh			Pointer to OS handle.
 * @param enable		TRUE to enable tracing.
 */

INLINE void
phy_intr_group_trace(osl_t *osh, bool enable)
{
	intr_group_trace(phy_intr_get_core(osh), INTR_GROUP_DEFAULT, enable);
}

/**
 * Get core instance identifier.
 *
 * @param osh			Pointer to OS handle.
 * @return			Pointer to core instance identifier string.
 */

INLINE const char*
phy_intr_get_instance_id(osl_t *osh)
{
	return "";
}

/**
 * Get interrupt group identifier.
 *
 * @param osh			Pointer to OS handle.
 * @return			Pointer to interrupt group identifier string.
 */

INLINE const char*
phy_intr_get_group_id(osl_t *osh)
{
	return "";
}

// #endregion

// #region Extended API

/**
 * Get interrupt group state.
 *
 * @param osh			Pointer to OS handle.
 * @return			Interrupt group state.
 */

INLINE intr_state_t*
phy_intr_get_state(osl_t *osh)
{
	return intr_get_state(phy_intr_get_core(osh), INTR_GROUP_DEFAULT);
}

/**
 * Get the current hardware interrupt status, ignoring disabled interrupts.
 *
 * @note Assumes interrupt management module lock is held.
 *
 * @param osh			Pointer to OS handle.
 * @param clear			TRUE to also clear active interrupts.
 * @return			Active interrupt status.
 */

INLINE uint32
phy_intr_get_status(osl_t *osh, bool clear)
{
	return intr_get_status(phy_intr_get_core(osh), INTR_GROUP_DEFAULT, clear);
}

/**
 * Clear (acknowledge) hardware interrupt status.
 *
 * @note Assumes interrupt management module lock is held.
 * @note This should be the only function writting to the hardware interrupt status registers.
 *
 * @param osh			Pointer to OS handle.
 * @param interrupts		Interrupts to clear.
 */

INLINE void
phy_intr_clear_status(osl_t *osh, uint32 interrupts)
{
	intr_clear_status(phy_intr_get_core(osh), INTR_GROUP_DEFAULT, interrupts);
}

/**
 * Mask (disable) individual interrupts.
 *
 * @note Assumes interrupt management module lock is held.
 * @note Individual interrupt mask bits are clear upon system start, allowing interrupts to
 *       be generated.
 *
 * @param osh			Pointer to OS handle.
 * @param interrupts		Interrupts to mask.
 */

INLINE void
phy_intr_mask(osl_t *osh, uint32 interrupts)
{
	intr_mask(phy_intr_get_core(osh), INTR_GROUP_DEFAULT, interrupts);
}

/**
 * Unmask (enable) individual interrupts.
 *
 * @note Assumes interrupt management module lock is held.
 * @note Individual interrupt mask bits are clear upon system start.
 * @note When unmasked, interrupt generation is still subject to the IRQ enable flag
 *       (@see phy_intr_irq_enable) and individual interrupt enable bits
 *       (@see phy_intr_enable).
 *
 * @param osh			Pointer to OS handle.
 * @param interrupts		Interrupts to unmask.
 */

INLINE void
phy_intr_unmask(osl_t *osh, uint32 interrupts)
{
	intr_unmask(phy_intr_get_core(osh), INTR_GROUP_DEFAULT, interrupts);
}

/**
 * Get the currently masked (disabled) interrupts.
 *
 * @param osh			Pointer to OS handle.
 * @return			Masked interrupts.
 */

INLINE uint32
phy_intr_get_masked(osl_t *osh)
{
	return intr_get_masked(phy_intr_get_core(osh), INTR_GROUP_DEFAULT);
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
 * @param interrupts		Interrupts to mark as pending.
 */

INLINE void
phy_intr_set_pending(osl_t *osh, uint32 interrupts)
{
	intr_set_pending(phy_intr_get_core(osh), INTR_GROUP_DEFAULT, interrupts);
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
 * @param interrupts		Interrupts to mark as non-pending.
 */

INLINE void
phy_intr_clear_pending(osl_t *osh, uint32 interrupts)
{
	intr_clear_pending(phy_intr_get_core(osh), INTR_GROUP_DEFAULT, interrupts);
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
 * @return			Pending interrupts.
 */

INLINE uint32
phy_intr_get_pending(osl_t *osh)
{
	return intr_get_pending(phy_intr_get_core(osh), INTR_GROUP_DEFAULT);
}

/**
 * Reset interrupt status for the specified group.
 *
 * Clears pending state of all interrupts to have them ignored by any pending handler functions,
 * clears (acknowledges) hardware interrupt status, and unmasks (enables) interrupts.
 *
 * @param osh			Pointer to OS handle.
 */

INLINE void
phy_intr_reset(osl_t *osh)
{
	intr_reset(phy_intr_get_core(osh), INTR_GROUP_DEFAULT);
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
phy_intr_reset_all(osl_t *osh)
{
	intr_reset_all(phy_intr_get_core(osh));
}

// #endregion
