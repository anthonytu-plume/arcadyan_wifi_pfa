/*
 * RTE support code for chipcommon & misc. subcores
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
* $Id: rte_chipc.c 821234 2023-02-06 14:16:52Z $
 */

#include <typedefs.h>
#include <bcmdefs.h>
#include <bcmdevs.h>
#include <hndsoc.h>
#include <rte_chipc.h>
#include "rte_chipc_priv.h"
#include "rte_priv.h"
#include <cc_intr.h>
#include <bcm_context.h>

cc_info_t cc_info = { 0 };	/* Static ChipCommon context */

/**
 * Get ChipCommon context.
 *
 * @return		Pointer to ChipCommon context.
 */

INLINE cc_info_t*
cc_get_inst(void)
{
	return &cc_info;
}

/**
 * Primary ChipCommon ISR.
 *
 * @param cbdata	Context as specified during registration.
 * @return		TRUE to request scheduling of the associated handler function.
 */

static bool
cc_isr_primary(void *cbdata)
{
	/* Read interrupt status and call any registered handlers */
	cc_intr_process(hnd_osh);

	/* Don't request primary worklet */
	return FALSE;
}

/**
 * Initialize ChipCommon module.
 *
 * @param sih		SI handle.
 */

void
BCMATTACHFN(hnd_chipc_init)(si_t *sih)
{
	ASSERT(cc_info.regs == NULL);

	/* Initialize CC context */
	cc_info.sih  = sih;
	cc_info.regs = intr_regs_for_core(sih, CC_CORE_ID, 0);

	/* Only support chips that have chipcommon */
	ASSERT(cc_info.regs != NULL);

	/* Initialize CC interrupt core context */
	cc_intr_core_init(hnd_osh, sih, cc_info.regs, INTR_CORE_FLAG_NONE);

	/* Initialize CC interrupt group context */
	cc_intr_group_init(hnd_osh, INTR_GROUP_FLAG_NONE);

	/* Register CC primary IRQ handler (@see cc_isr_primary) */
	cc_intr_register_primary(hnd_osh,
		intr_intmask_for_core(sih, CC_CORE_ID, 0),
		cc_isr_primary, &cc_info, NULL, NULL);

	/* Enable CC interrupts */
	cc_intr_irq_enable(hnd_osh);
}

/**
 * Interrupt handler for processing CC ECI interrupts (Intstatus.EciGciInt).
 *
 * @param intstatus	Interrupt status.
 * @param cbdata	Context as specified during registration.
 * @return		Interrupts for which to reschedule the interrupt handler.
 */

static uint32
cc_handler_eci(uint32 intstatus, void *cbdata)
{
	cc_info_t *cc = (cc_info_t*)cbdata;

	si_gci_handler_process(cc->sih);

	/* Don't reschedule */
	return 0;
}

/**
 * Initialize GCI ECI.
 *
 * @param sih		SI handle.
 */

void
BCMATTACHFN(rte_gci_init)(si_t *sih)
{
	cc_info_t *cc = cc_get_inst();

	if (sih->cccaps_ext & CC_CAP_EXT_GCI_PRESENT) {
		/* Register CC ECI interrupt handler (@see cc_handler_eci) */
		cc_intr_register(hnd_osh, CI_ECI, NULL, NULL, cc_handler_eci, cc);
	}
}

#ifdef BCMECICOEX
void
BCMATTACHFN(hnd_eci_init)(si_t *sih)
{
	si_eci_init(sih);
}
#endif	/* BCMECICOEX */
