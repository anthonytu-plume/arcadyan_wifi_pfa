/** \file bcm_m2m.c
 *
 * M2MDMA core management module.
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
 * $Id: bcm_m2m.c 850133 2025-01-07 13:07:02Z $
 */

#include <typedefs.h>
#include <hndsoc.h>
#include <pcicfg.h>
#include <bcm_m2m.h>
#include <bcm_globals.h>
#include <m2m_intr.h>

#if !defined(DONGLEBUILD) && defined(BCMHWA)
/**
 * Both HWA and M2M modules are using sixth 4KB region of PCIE BAR 0 space (0x78) to map
 * corresponding core register space.
 * Need two spare "mappable" 4K regions in BAR0 to enable both HWA & M2M interrupts
 */
#error "Both HNDM2M && BCMHWA features are enabled"
#endif /* !DONGLEBUILD && BCMHWA */

static bool m2m_isr_primary(void *cbdata);

// #region Private definitions

struct m2m_module_instance {
	osl_t		*osh;			/* Pointer to OS handle */
	si_t		*sih;			/* Pointer to SI handle */
	m2m_core_info_t cores[M2M_CORE_COUNT];	/* M2M cores information */
};

// #endregion

// #region Internal functions

/**
 * Initialize M2M core.
 *
 * @param sih		Pointer to SI handle.
 * @param core_index	M2M core index.
 * @param core_rev	Output pointer for storing M2M core revision.
 * @param core_flag	Output pointer for storing M2M core SI flag.
 * @return		Pointer to M2M core registers, or NULL if the core is not available.
 */

static volatile void*
BCMATTACHFN(m2m_module_init_core)(si_t *sih, uint core_index, uint *core_rev, uint *core_flag)
{
	uint origidx;
	volatile uint8 *base_addr;

	ASSERT(core_rev != NULL);
	ASSERT(core_flag != NULL);

	/* Switch to core */
	origidx = si_coreidx(sih);
	base_addr = (volatile uint8*)si_setcore(sih, M2MDMA_CORE_ID, core_index);
	if (base_addr == NULL) {
		return NULL;	/* Core not available */
	}

	/* Take core out of reset if it's not up */
	if (!si_iscoreup(sih)) {
		si_core_reset(sih, 0, 0);
	}

	*core_rev  = si_corerev(sih);
	*core_flag = 0;

#if !defined(DONGLEBUILD)
	if (BUSTYPE(sih->bustype) == PCI_BUS) {
		if (core_index == 0) {
			/* Map PCIE PCIE2_BAR0_CORE2_WIN2 to M2M core register space,
			 * and adjust the M2M registers base address.
			 */
			si_backplane_pci_config_bar0_core2_win2(sih,
				si_addrspace(sih, CORE_SLAVE_PORT_0, CORE_BASE_ADDR_0));
			base_addr += PCIE2_BAR0_CORE2_WIN2_OFFSET;
		} else if (core_index == 1) {
			/* Map PCIE PCIE2_BAR0_EXT6_WIN to M2M core register space,
			 * and adjust the M2M registers base address.
			 */
			si_backplane_pci_config_bar0_ext_win(sih,
				si_addrspace(sih, CORE_SLAVE_PORT_0, CORE_BASE_ADDR_0), 6);
			base_addr += PCIE2_BAR0_EXT6_WIN_OFFSET;
		} else {
			/* No BAR mapping is available for this core */
			base_addr = NULL;
		}

		/* Get M2M core flag in DMP wrapper's oob_select_a_in register (oobselouta30). */
		*core_flag = si_flag(sih);
	}
#endif /* ! DONGLEBUILD */

	si_setcoreidx(sih, origidx);

	return base_addr;
}

/**
 * Initialize M2M core interrupts.
 *
 * @param osh		Pointer to OS handle.
 * @param sih		Pointer to SI handle.
 * @param core		Pointer to M2M core information.
 */

static void
BCMATTACHFN(m2m_module_init_interrupts)(osl_t *osh, si_t *sih, m2m_core_info_t *core)
{
	/* Initialize M2MDMA interrupt core context */
	m2m_intr_core_init(osh, core->index, core->regs, INTR_CORE_FLAG_NONE);

	/* Register M2MDMA primary IRQ handler (@see m2m_isr_primary) */
	m2m_intr_register_primary(osh, core->index,
		intr_intmask_for_core(sih, M2MDMA_CORE_ID, core->index),
		m2m_isr_primary, core, NULL, NULL);

	/* Initialize M2MDMA main and DMA interrupt group contexts */
	m2m_intr_group_init(osh, core->index, M2M_INTR_MAIN,  INTR_GROUP_FLAG_NONE);
	m2m_intr_group_init(osh, core->index, M2M_INTR_DMA_0, INTR_GROUP_FLAG_CLEAR_EARLY);
	m2m_intr_group_init(osh, core->index, M2M_INTR_DMA_1, INTR_GROUP_FLAG_CLEAR_EARLY);
}

/**
 * Deinitialize M2M core interrupts.
 *
 * @param core		Pointer to M2M core information.
 */

static void
BCMATTACHFN(m2m_module_deinit_interrupts)(m2m_core_info_t *core)
{
	/* Deinitialize M2MDMA main and DMA interrupt group contexts */
	m2m_intr_group_deinit(core->osh, core->index, M2M_INTR_MAIN);
	m2m_intr_group_deinit(core->osh, core->index, M2M_INTR_DMA_0);
	m2m_intr_group_deinit(core->osh, core->index, M2M_INTR_DMA_1);

	/* Deinitialize M2MDMA interrupt core context */
	m2m_intr_core_deinit(core->osh, core->index);
}

/**
 * Primary M2M ISR.
 *
 * @param cbdata	Context as specified during registration.
 * @return		TRUE to request scheduling of the associated handler function.
 */

static bool
m2m_isr_primary(void *cbdata)
{
	m2m_core_info_t *core = (m2m_core_info_t*)cbdata;

	/* Read interrupt status and call any registered handlers */
	m2m_intr_process(core->osh, core->index, M2M_INTR_MAIN);
	m2m_intr_process(core->osh, core->index, M2M_INTR_DMA_0);
	m2m_intr_process(core->osh, core->index, M2M_INTR_DMA_1);

	/* Don't request handler function */
	return FALSE;
}

// #endregion

// #region External functions

/**
 * Initialize M2M module instance.
 *
 * During initialization, the M2MDMA management module will:
 *   - Perform a low-level reset and initialization of the available M2MDMA cores
 *   - Retrieve M2MDMA core information such as revision, SI flag, and register address space
 *   - On PCIe, initialize BAR window for register address space
 *   - Initialize the M2M core interrupt management module
 *   - Register a primary M2M interrupt handler
 *
 * @param osh		Pointer to OS handle.
 * @return		TRUE on success.
 */

bool
BCMATTACHFN(m2m_module_init)(osl_t *osh, si_t *sih)
{
	m2m_module_instance_t *m2m;
	m2m_core_info_t *core;
	int i;

	if (m2m_module_get_inst(osh) != NULL) {
		return TRUE;
	}

	m2m = (m2m_module_instance_t*)MALLOCZ(osh, sizeof(m2m_module_instance_t));
	if (m2m != NULL) {
		m2m->osh = osh;
		m2m->sih = sih;

		globals(osh)->m2m_instance = m2m;

		for (i = 0; i < M2M_CORE_COUNT; i++) {
			core = &m2m->cores[i];
			core->osh   = osh;
			core->index = i;
			core->regs  = m2m_module_init_core(sih, i, &core->rev, &core->si_flag);
			if (core->regs != NULL) {
				m2m_module_init_interrupts(osh, sih, core);
				printf("M2MDMA: core %u initialized, rev=%u si_flag=0x%x regs=%p\n",
					i, core->rev, core->si_flag, core->regs);
			} else {
				printf("M2MDMA: core %u not found\n", i);
			}
		}
	}

	return m2m != NULL;
}

/**
 * Deinitialize M2M module instance.
 *
 * @param osh		Pointer to OS handle.
 */

void
BCMATTACHFN(m2m_module_deinit)(osl_t *osh)
{
	m2m_module_instance_t *m2m = m2m_module_get_inst(osh);
	int i;

	if (m2m != NULL) {
		for (i = 0; i < M2M_CORE_COUNT; i++) {
			if (m2m->cores[i].regs != NULL) {
				printf("M2MDMA: core %u deinit\n", i);
				m2m_module_deinit_interrupts(&m2m->cores[i]);
			}
		}

		MFREE(osh, m2m, sizeof(m2m_module_instance_t));

		globals(osh)->m2m_instance = NULL;
	}
}

/**
 * Get M2M module instance.
 *
 * @param osh		Pointer to OS handle.
 * @return		Pointer to M2M module instance, or NULL if not initialized yet.
 */

m2m_module_instance_t*
BCMATTACHFN(m2m_module_get_inst)(osl_t *osh)
{
	globals_t *gls = globals(osh);

	/* coverity[dead_error_line] */
	return gls ? gls->m2m_instance : NULL;
}

/**
 * Get M2M core information.
 *
 * @param osh		Pointer to OS handle.
 * @param core_index	M2M core index.
 * @return		Pointer to M2M core info, or NULL if the core is not available.
 */

m2m_core_info_t*
BCMATTACHFN(m2m_module_get_core_info)(osl_t *osh, uint core_index)
{
	m2m_module_instance_t *m2m = m2m_module_get_inst(osh);

	if (m2m != NULL && core_index < M2M_CORE_COUNT) {
		if (m2m->cores[core_index].regs != NULL) {
			return &m2m->cores[core_index];
		}
	}
	return NULL;
}

#if !defined(DONGLEBUILD)

/**
 * Get M2M core SI flag.
 *
 * @param osh		Pointer to OS handle.
 * @param core_index	M2M core index.
 * @return		M2M core flag in DMP wrapper's oob_select_a_in register (oobselouta30),
 *			or 0 if the core is not available.
 */

uint
BCMATTACHFN(m2m_module_get_core_siflag)(osl_t *osh, uint core_index)
{
	m2m_core_info_t *core = m2m_module_get_core_info(osh, core_index);

	return (core != NULL) ? core->si_flag : 0;
}

#endif /* !DONGLEBUILD */

// #endregion
