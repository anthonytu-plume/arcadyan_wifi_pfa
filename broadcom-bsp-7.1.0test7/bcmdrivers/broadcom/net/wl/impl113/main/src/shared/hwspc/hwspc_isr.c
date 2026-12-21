/*
 * HWSPC interrupt service and handler routines.
 *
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
 * $Id: $
 *
 * vim: set ts=4 noet sw=4 tw=80:
 * -*- Mode: C; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*-
 */

#include <typedefs.h>
#include <osl.h>
#include <bcmutils.h>
#include <bcm_context.h>
#include <bcm_globals.h>
#include <hwspc_lib.h>

/**
 * Control HWSPC interrupts.
 *
 * @param dev		Handle to HWSPC context.
 * @param enable	TRUE to enable interrupts.
 *
 * @note Assumes caller holds interrupt lock, see @ref int_lock().
 */
void
hwspc_intr_control(hwspc_dev_t *dev, bool enable)
{
	HWSPC_ASSERT(dev != NULL);
	ASSERT_LOCKED(int_is_locked(dev->osh));

	HWSPC_DPC_EXPR(hwspc_intr_irq_control(dev->osh, enable, TRUE));
}

/*
 * Primary HWSPC ISR.
 *
 * @param cbdata	Context as specified during registration.
 * @return		TRUE to request scheduling of the associated handler function.
 */
bool
hwspc_isr_primary(void *cbdata)
{
	hwspc_dev_t *dev = (hwspc_dev_t*)cbdata;

	/* Read interrupt status and call any registered handlers */
	hwspc_intr_process(dev->osh);

	/* Don't request handler function */
	return FALSE;
}

#if defined(HWSPC_RXPATH_BUILD)
/*
 * Interrupt handler for processing D11BDEST interrupts (intstatus.d11bdestX)
 *
 * @param intstatus	Interrupt status.
 * @param cbdata	Context as specified during registration.
 * @return		Interrupts for which to reschedule the interrupt handler.
 */

uint32
hwspc_handler_rxfill_d11bdest0(uint32 intstatus, void *cbdata)
{
	hwspc_dev_t *dev = (hwspc_dev_t*)cbdata;
	bool reschedule = FALSE;

	(void)hwspc_rxfill_in_rx_req(dev, 0, HWSPC_PROCESS_BOUND, &reschedule);
	return reschedule ? intstatus : 0;
}

#if defined(HWSPC_MLO_BUILD)
uint32
hwspc_handler_rxfill_d11bdest1(uint32 intstatus, void *cbdata)
{
	hwspc_dev_t *dev = (hwspc_dev_t*)cbdata;
	bool reschedule = FALSE;

	(void)hwspc_rxfill_in_rx_req(dev, 1, HWSPC_PROCESS_BOUND, &reschedule);
	return reschedule ? intstatus : 0;
}

uint32
hwspc_handler_rxfill_d11bdest2(uint32 intstatus, void *cbdata)
{
	hwspc_dev_t *dev = (hwspc_dev_t*)cbdata;
	bool reschedule = FALSE;

	(void)hwspc_rxfill_in_rx_req(dev, 2, HWSPC_PROCESS_BOUND, &reschedule);
	return reschedule ? intstatus : 0;
}

uint32
hwspc_handler_rxfill_d11bdest3(uint32 intstatus, void *cbdata)
{
	hwspc_dev_t *dev = (hwspc_dev_t*)cbdata;
	bool reschedule = FALSE;

	(void)hwspc_rxfill_in_rx_req(dev, 3, HWSPC_PROCESS_BOUND, &reschedule);
	return reschedule ? intstatus : 0;
}
#endif /* HWSPC_MLO_BUILD */

uint32
hwspc_schedule_rxfill(hwspc_dev_t *dev, uint32 rx_fifos_bitmap)
{
	uint32 intstatus = 0;

	HWSPC_ASSERT(dev != NULL);

	if (rx_fifos_bitmap & (BCM_BIT(RX_FIFO) | BCM_BIT(RX_FIFO1)))
		intstatus |= BCM_SBIT(HWSPC_COMMON_INTSTATUS_D11BDEST0); /* Core 0 NON_MLO */

#if defined(HWSPC_MLO_BUILD)
	if (rx_fifos_bitmap & (BCM_BIT(RX_MLO_FIFO3) | BCM_BIT(RX_MLO_FIFO4)))
		intstatus |= BCM_SBIT(HWSPC_COMMON_INTSTATUS_D11BDEST1); /* Core 1 MAP */

	if (rx_fifos_bitmap & (BCM_BIT(RX_MLO_FIFO5) | BCM_BIT(RX_MLO_FIFO6)))
		intstatus |= BCM_SBIT(HWSPC_COMMON_INTSTATUS_D11BDEST2); /* Core 2 AAP1 */

	if (rx_fifos_bitmap & (BCM_BIT(RX_MLO_FIFO7) | BCM_BIT(RX_MLO_FIFO8)))
		intstatus |= BCM_SBIT(HWSPC_COMMON_INTSTATUS_D11BDEST3); /* Core 3 AAP2 */
#endif /* HWSPC_MLO_BUILD */

	if (intstatus == 0) {
		return 0;
	}

#if defined(HWSPC_SOUP_BUILD)
	if (HWSPC_BLK_IS_VIRT(dev, HWSPC_RXFILL_ID)) {
		// Set intstatus in Virtual registers so SOUP can schedule rxfill for pending cores
		HWSPC_WR_REG_NAME(dev, HWSPC00, dev->rxpath.blk_regs,
			common, intstatus, intstatus);

		soup_invoke(dev, SOUP_PORTID_ISR, SOUP_PLANEID_MODEL);

		// Reset intstatus
		HWSPC_WR_REG_NAME(dev, HWSPC00, dev->rxpath.blk_regs,
			common, intstatus, 0);
	} else
#endif /* HWSPC_SOUP_BUILD */
	{
		hwspc_intr_trigger(dev->osh, intstatus);
	}

	return 0;
}
#endif /* HWSPC_RXPATH_BUILD */

/*
 * Interrupt handler for processing HWSPC IN_RQST_DONE interrupt (intstatus.in_rqst_done).
 * and intstatus.out_rqst_done).
 *
 * @param intstatus	Interrupt status.
 * @param cbdata	Context as specified during registration.
 * @return		Interrupts for which to reschedule the interrupt handler.
 */
uint32
hwspc_handler_spc_in_rqst_done(uint32 intstatus, void *cbdata)
{
	hwspc_dev_t *dev = (hwspc_dev_t *)cbdata;

	return hwspc_spc_response(dev, hwspc_in_resp_ring) ? intstatus : 0;
}

/*
 * Interrupt handler for processing HWSPC OUT_RQST_DONE interrupt (intstatus..out_rqst_done).
 *
 * @param intstatus	Interrupt status.
 * @param cbdata	Context as specified during registration.
 * @return		Interrupts for which to reschedule the interrupt handler.
 */
uint32
hwspc_handler_spc_out_rqst_done(uint32 intstatus, void *cbdata)
{
	hwspc_dev_t *dev = (hwspc_dev_t *)cbdata;

	return hwspc_spc_response(dev, hwspc_out_resp_ring) ? intstatus : 0;
}

/*
 * Interrupt handler for processing HWSPC Diagnostics interrupt
 * (intstatus.diagnostics).
 *
 * @param intstatus	Interrupt status.
 * @param cbdata	Context as specified during registration.
 * @return		Interrupts for which to reschedule the interrupt handler.
 */
uint32
hwspc_handler_diag(uint32 intstatus, void *cbdata)
{
	//hwspc_dev_t *dev = (hwspc_dev_t*)cbdata;
	uint32 reschedule = 0;

	/* Reschedule worklet if needed */
	return reschedule;
}
