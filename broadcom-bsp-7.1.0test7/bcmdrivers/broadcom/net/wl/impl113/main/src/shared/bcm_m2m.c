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
 * $Id: bcm_m2m.c 876341 2026-07-19 09:08:17Z $
 */

#include <typedefs.h>
#include <bcmutils.h>
#include <hndsoc.h>
#include <bcm_m2m.h>
#include <bcm_globals.h>
#include <m2m_intr.h>
#include <bcm_pcie_bar.h>
#include <bcm_uma.h>
#include <m2mdma_core.h>

#define M2MDMA_PREFIX				"[M2MDMA%u] "
#define M2M_CORE_WINDOW_SIZE_STANDARD		0x400	/* 1KB - standard engines only */
#define M2M_CORE_WINDOW_SIZE_EXTENDED		0x1000	/* 4KB - with special engines */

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
	m2m_core_info_t cores[M2M_CORE_COUNT];	/* M2M cores information */
};

// #endregion

// #region Internal functions

/**
 * Get safe UMA window size for M2M core based on available engines.
 *
 * Special-purpose engines (TXS, PhyRxS, CPUDbg, UCLS, TAB, RngCSI) are only present on
 * Core 1 for multi-core chips (M2M rev >= 134). Core 0 only has standard DMA engines
 * and BME.
 *
 * @param core_index	M2M core index.
 * @param core_rev	M2M core revision.
 * @return		Window size in bytes.
 */
static uint32
m2m_get_window_size(uint32 core_index, uint32 core_rev)
{
	/* Core 0 never has special engines */
	if (core_index == 0) {
		return M2M_CORE_WINDOW_SIZE_STANDARD;
	}

	/* Core 1 may have special engines based on revision */
	return core_rev >= 134 ? M2M_CORE_WINDOW_SIZE_EXTENDED :
		/* */		 M2M_CORE_WINDOW_SIZE_STANDARD;
}

/**
 * Initialize M2M core UMA window and interrupts.
 *
 * @param osh		Pointer to OS handle.
 * @param sih		Pointer to SI handle.
 * @param addr_pa	Core registers physical address.
 * @param core_info	Pointer to M2M core information.
 */
static void
BCMATTACHFN(m2m_module_init_core)(osl_t *osh, si_t *sih, uint32 addr_pa, m2m_core_info_t *core_info)
{
	uint32 capabilities, window_size;

	/* Determine safe window size based on core architecture.
	 * Core 0: 1KB - covers core control/status and standard DMA engines (0x0-0x3ff)
	 * Core 1: 4KB - includes special-purpose engines (0x800+) on rev >= 134
	 */
	window_size = m2m_get_window_size(core_info->index, core_info->rev);

	/* Create a fixed UMA window for accessing the M2MDMA core registers. The window needs to
	 * be fixed as it is accessed from interrupt context. Window size is limited based on
	 * available engines to prevent access to non-existent hardware.
	 */
	core_info->core_window = uma_window_create_ex(osh, addr_pa, window_size, sizeof(uint32),
		UMA_CHANNEL(0), UMA_SUBCHANNEL_ANY, UMA_WINDOW_FLAG_NONE, m2m_core_regs_t,
		core_info->index == 0 ? "M2MDMA_0" : "M2MDMA_1");
	ASSERT(core_info->core_window);

	/* Read M2M core capabilities */
	capabilities = uma_read32_na(core_info->core_window, m2m_core_regs_t, capabilities);
	core_info->capabilities.channel_cnt =
		BCM_GBF(capabilities, M2M_CORE_CAPABILITIES_CHANNELCNT) + 1;
	core_info->capabilities.max_burst_len =
		BCM_GBF(capabilities, M2M_CORE_CAPABILITIES_MAXBURSTLEN);
	core_info->capabilities.max_read_outstanding =
		BCM_GBF(capabilities, M2M_CORE_CAPABILITIES_MAXREADSOUTSTANDING);
	core_info->capabilities.sm2m_cnt =
		BCM_GBF(capabilities, M2M_CORE_CAPABILITIES_SM2MCNT);

	ASSERT(core_info->capabilities.sm2m_cnt <= M2M_CORE_CHANNELS);

	/* Initialize M2MDMA interrupt core context */
	m2m_intr_core_init(osh, core_info->index, core_info->core_window, INTR_CORE_FLAG_NONE);

	/* Register M2MDMA primary IRQ handler (@see m2m_isr_primary) */
	m2m_intr_register_primary(osh, core_info->index,
		intr_intmask_for_core(sih, M2MDMA_CORE_ID, core_info->index),
		m2m_isr_primary, core_info, NULL, NULL);

	/* Initialize M2MDMA main and DMA interrupt group contexts */
	m2m_intr_group_init(osh, core_info->index, M2M_INTR_MAIN,  INTR_GROUP_FLAG_NONE);
	m2m_intr_group_init(osh, core_info->index, M2M_INTR_DMA_0, INTR_GROUP_FLAG_CLEAR_EARLY);
	m2m_intr_group_init(osh, core_info->index, M2M_INTR_DMA_1, INTR_GROUP_FLAG_CLEAR_EARLY);
}

/**
 * Deinitialize M2M core UMA window and interrupts.
 *
 * @param core_info	Pointer to M2M core information.
 */
static void
BCMATTACHFN(m2m_module_deinit_core)(m2m_core_info_t *core_info)
{
	uint origidx;

	/* Deinitialize M2MDMA interrupt core context */
	m2m_intr_core_deinit(core_info->osh, core_info->index);

	origidx = si_coreidx(core_info->sih);
	if (si_setcore(core_info->sih, M2MDMA_CORE_ID, core_info->index) != NULL) {
		si_core_disable(core_info->sih, 0);
	}
	si_setcoreidx(core_info->sih, origidx);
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
	m2m_core_info_t *core_info = (m2m_core_info_t*)cbdata;

	/* Read interrupt status and call any registered handlers */
	m2m_intr_process(core_info->osh, core_info->index, M2M_INTR_MAIN);
	m2m_intr_process(core_info->osh, core_info->index, M2M_INTR_DMA_0);
	m2m_intr_process(core_info->osh, core_info->index, M2M_INTR_DMA_1);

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
 *   - Create UMA window for accessing core registers
 *   - Initialize the M2M core interrupt management module
 *   - Register a primary M2M interrupt handler
 *
 * @param osh		Pointer to OS handle.
 * @param sih		Pointer to SI handle.
 * @return		TRUE on success.
 */
bool
BCMATTACHFN(m2m_module_init)(osl_t *osh, si_t *sih)
{
	m2m_module_instance_t *m2m;
	m2m_core_info_t *core_info;
	uint32 addr_pa = 0;
	uint origidx;
	int core_index;

	if (m2m_module_get_inst(osh) != NULL) {
		/* Only one instance allowed */
		return TRUE;
	}

	m2m = (m2m_module_instance_t*)MALLOCZ(osh, sizeof(m2m_module_instance_t));
	if (m2m != NULL) {
		globals(osh)->m2m_instance = m2m;

		for (core_index = 0; core_index < M2M_CORE_COUNT; core_index++) {
			core_info = &m2m->cores[core_index];
			core_info->osh   = osh;
			core_info->sih   = sih;
			core_info->index = core_index;

			/* Switch to core */
			origidx = si_coreidx(sih);
			if (si_setcore(sih, M2MDMA_CORE_ID, core_index) != NULL) {
				/* Take core out of reset if it's not up */
				if (!si_iscoreup(sih)) {
					si_core_reset(sih, 0, 0);
				}

				core_info->rev     = si_corerev(sih);
				core_info->si_flag = si_flag(sih);

				addr_pa = si_addrspace(sih, CORE_SLAVE_PORT_0, CORE_BASE_ADDR_0);
				ASSERT(addr_pa);

				si_setcoreidx(sih, origidx);

				m2m_module_init_core(osh, sih, addr_pa, core_info);

				printf(M2MDMA_PREFIX " core %u (rev%u) initialized\n",
					OSL_UNIT(osh), core_index, core_info->rev);
			} else {
				printf(M2MDMA_PREFIX " core %u not available\n",
					OSL_UNIT(osh), core_index);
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
			if (m2m->cores[i].core_window != NULL) {
				m2m_module_deinit_core(&m2m->cores[i]);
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
m2m_module_get_inst(osl_t *osh)
{
	globals_t *g = globals(osh);

	/* coverity[deadcode] */
	return g ? g->m2m_instance : NULL;
}

/**
 * Get M2M core information.
 *
 * @param osh		Pointer to OS handle.
 * @param core_index	M2M core index.
 * @return		Pointer to M2M core info, or NULL if the core is not available.
 */
m2m_core_info_t*
m2m_module_get_core_info(osl_t *osh, uint core_index)
{
	m2m_module_instance_t *m2m = m2m_module_get_inst(osh);

	if (m2m != NULL && core_index < M2M_CORE_COUNT) {
		if (m2m->cores[core_index].core_window != NULL) {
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
	m2m_core_info_t *core_info = m2m_module_get_core_info(osh, core_index);

	return (core_info != NULL) ? core_info->si_flag : 0;
}

#endif /* !DONGLEBUILD */

/**
 * Dump M2M core registers.
 *
 * @param osh		Pointer to OS handle.
 * @param core_index	M2M core index.
 * @param buf		Pointer to output buffer, or NULL to print directly to console.
 */
void
m2m_module_dump_core_regs(osl_t *osh, uint core_index, struct bcmstrbuf *buf)
{
	m2m_core_info_t *core_info = m2m_module_get_core_info(osh, core_index);

	if (core_info != NULL) {
		bcm_bprintf_ex(buf, "M2M core %u (rev%u) registers:\n", core_index, core_info->rev);

		static const uma_register_set_t core_regs_set[] = {
			{ "control",		.addr.wa = OFFSETOF(m2m_core_regs_t, control) },
			{ "capabilities",	.addr.wa = UMA_REG_ADDR_NEXT },
			{ "intcontrol",		.addr.wa = UMA_REG_ADDR_NEXT },
			{ "intstatus",		.addr.wa = OFFSETOF(m2m_core_regs_t, intstatus) },
			{ "clockctlstatus",	.addr.wa = OFFSETOF(m2m_core_regs_t,
								clockctlstatus) },
			{ "workaround",		.addr.wa = UMA_REG_ADDR_NEXT },
			{ "powercontrol",	.addr.wa = UMA_REG_ADDR_NEXT },
			{ NULL, {0} }
		};
		uma_dump_registers_wa(core_info->core_window, core_regs_set, NULL, buf);
	}
}

/**
 * Dump M2M core engine registers.
 *
 * @param osh		Pointer to OS handle.
 * @param core_index	M2M core index.
 * @param eng_index	M2M engine index.
 * @param buf		Pointer to output buffer, or NULL to print directly to console.
 */
void
m2m_module_dump_eng_regs(osl_t *osh, uint core_index, uint eng_index, struct bcmstrbuf *buf)
{
	m2m_core_info_t *core_info = m2m_module_get_core_info(osh, core_index);

	if (core_info != NULL && eng_index < core_info->capabilities.channel_cnt) {
		bcm_bprintf_ex(buf, "M2M core %u engine %u registers:\n", core_index, eng_index);

		uma_register_set_t eng_regs_tx_set[] = {
			{ "control",	.addr.wa = OFFSETOF(m2m_core_regs_t,
							eng_regs[eng_index].tx.control) },
			{ "ptr",	.addr.wa = UMA_REG_ADDR_NEXT },
			{ "addrlow",	.addr.wa = UMA_REG_ADDR_NEXT },
			{ "addrhigh",	.addr.wa = UMA_REG_ADDR_NEXT },
			{ "status0",	.addr.wa = UMA_REG_ADDR_NEXT },
			{ "status1",	.addr.wa = UMA_REG_ADDR_NEXT },
			{ NULL, {0} }
		};
		bcm_bprintf_ex(buf, "TXD:\n");
		uma_dump_registers_wa(core_info->core_window, eng_regs_tx_set, NULL, buf);

		uma_register_set_t eng_regs_rx_set[] = {
			{ "control",	.addr.wa = OFFSETOF(m2m_core_regs_t,
							eng_regs[eng_index].rx.control) },
			{ "ptr",	.addr.wa = UMA_REG_ADDR_NEXT },
			{ "addrlow",	.addr.wa = UMA_REG_ADDR_NEXT },
			{ "addrhigh",	.addr.wa = UMA_REG_ADDR_NEXT },
			{ "status0",	.addr.wa = UMA_REG_ADDR_NEXT },
			{ "status1",	.addr.wa = UMA_REG_ADDR_NEXT },
			{ NULL, {0} }
		};
		bcm_bprintf_ex(buf, "RXD:\n");
		uma_dump_registers_wa(core_info->core_window, eng_regs_rx_set, NULL, buf);

		uma_register_set_t int_regs_set[] = {
			{ "intstatus",	.addr.wa = OFFSETOF(m2m_core_regs_t,
							int_regs[eng_index].intstatus) },
			{ "intmask",	.addr.wa = UMA_REG_ADDR_NEXT },
			{ "intrcvlazy",	.addr.wa = OFFSETOF(m2m_core_regs_t,
							intrcvlazy[eng_index]) },
			{ NULL, {0} }
		};
		bcm_bprintf_ex(buf, "INT status:\n");
		uma_dump_registers_wa(core_info->core_window, int_regs_set, NULL, buf);
	}
}

/**
 * Configure transmit channel on M2M engine.
 *
 * @param osh			Pointer to OS handle.
 * @param core_index		M2M core index.
 * @param eng_index		M2M engine index.
 * @param mr_value		MultipleOutstandingReads (0-7, @ref DMA_MR_1 to @ref DMA_MR_32).
 * @param burstlen_value	BurstLength value (0-7, @ref DMA_BL_16 to @ref DMA_BL_2048).
 * @param enable		TRUE to enable TX channel, FALSE to disable.
 * @param coherent		TRUE to enable coherent mode, FALSE to disable.
 */
void
m2m_module_config_tx_channel(osl_t *osh, uint core_index, uint eng_index,
	uint32 mr_value, uint32 burstlen_value, bool enable, bool coherent)
{
	m2m_core_info_t *core_info = m2m_module_get_core_info(osh, core_index);
	uint32 value = 0;
	uint32 mask = 0;

	ASSERT(core_info != NULL);
	ASSERT(eng_index < core_info->capabilities.channel_cnt);
	ASSERT(mr_value <= 7);
	ASSERT(burstlen_value <= 7);

	mask |= D64_XC_MR_MASK;		/* MultipleOutstandingReads */
	mask |= D64_XC_BL_MASK;		/* BurstLength */
	mask |= D64_XC_XE;		/* Transmit Enable */
	mask |= D64_XC_CO_MASK;		/* Coherent */
	mask |= D64_XC_PD;		/* Parity Disabled */
	mask |= D64_XC_PC_MASK;		/* Prefetch Control */
	mask |= D64_XC_PT_MASK;		/* Prefetch Threshold */

	value |= BCM_SBF(mr_value, D64_XC_MR);		/* MultipleOutstandingReads */
	value |= BCM_SBF(burstlen_value, D64_XC_BL);	/* Transmit Burst Length */
	value |= enable ? D64_XC_XE : 0;		/* Transmit Enable */
	value |= coherent ? D64_XC_CO_MASK : 0;		/* Coherent */
	value |= D64_XC_PD;				/* Parity Disabled */
	value |= BCM_SBF(DMA_PC_4, D64_XC_PC);		/* Prefetch Control */
	value |= BCM_SBF(DMA_PT_2, D64_XC_PT);		/* Prefetch Threshold */

	uma_mod32_na(core_info->core_window, m2m_core_regs_t, eng_regs[eng_index].tx.control,
		mask, value);
}

/**
 * Configure receive channel on M2M engine.
 *
 * @param osh			Pointer to OS handle.
 * @param core_index		M2M core index.
 * @param eng_index		M2M engine index.
 * @param rcv_offset		Receive frame offset in bytes (0-127).
 * @param burstlen_value	BurstLength value (0-7, @ref DMA_BL_16 to @ref DMA_BL_2048).
 * @param enable		TRUE to enable RX channel, FALSE to disable.
 * @param coherent		TRUE to enable coherent mode, FALSE to disable.
 * @param wcpd			TRUE to enable write complete per descriptor, FALSE to disable.
 * @param wait_complete		TRUE to enable wait for complete (D64_RC_WC) for DMA Done interrupt.
 */
void
m2m_module_config_rx_channel(osl_t *osh, uint core_index, uint eng_index,
	uint32 rcv_offset, uint32 burstlen_value, bool enable, bool coherent, bool wcpd,
	bool wait_complete)
{
	m2m_core_info_t *core_info = m2m_module_get_core_info(osh, core_index);
	uint32 value = 0;
	uint32 mask = 0;

	ASSERT(core_info != NULL);
	ASSERT(eng_index < core_info->capabilities.channel_cnt);
	ASSERT(rcv_offset <= 127);
	ASSERT(burstlen_value <= 7);

	mask |= D64_RC_RO_MASK;		/* Receive Offset */
	mask |= D64_RC_BL_MASK;		/* BurstLength */
	mask |= D64_RC_RE;		/* Receive Enable */
	mask |= D64_RC_CO_MASK;		/* Coherent */
	mask |= D64_RC_WCPD;		/* Write Complete Per Descriptor */
	mask |= D64_RC_WC;		/* Wait Complete (DMA Done interrupt) */
	mask |= D64_RC_PD;		/* Parity Disabled */
	mask |= D64_RC_PC_MASK;		/* Prefetch Control */
	mask |= D64_RC_PT_MASK;		/* Prefetch Threshold */

	value |= BCM_SBF(rcv_offset, D64_RC_RO);	/* Receive Offset */
	value |= BCM_SBF(burstlen_value, D64_RC_BL);	/* Receive Burst Length */
	value |= enable ? D64_RC_RE : 0;		/* Receive Enable */
	value |= coherent ? D64_RC_CO_MASK : 0;		/* Coherent */
	value |= wcpd ? D64_RC_WCPD : 0;		/* Write Complete Per Descriptor */
	value |= wait_complete ? D64_RC_WC : 0;		/* Wait Complete (DMA Done interrupt) */
	value |= D64_RC_PD;				/* Parity Disabled */
	value |= BCM_SBF(DMA_PC_4, D64_RC_PC);		/* Prefetch Control */
	value |= BCM_SBF(DMA_PT_2, D64_RC_PT);		/* Prefetch Threshold */

	uma_mod32_na(core_info->core_window, m2m_core_regs_t, eng_regs[eng_index].rx.control,
		mask, value);
}

/**
 * Enable or disable transmit channel on M2M engine.
 *
 * @param osh		Pointer to OS handle.
 * @param core_index	M2M core index.
 * @param eng_index	M2M engine index.
 * @param enable	TRUE to enable, FALSE to disable.
 */
void
m2m_module_enable_tx_channel(osl_t *osh, uint core_index, uint eng_index, bool enable)
{
	m2m_core_info_t *core_info = m2m_module_get_core_info(osh, core_index);

	ASSERT(core_info != NULL);
	ASSERT(eng_index < core_info->capabilities.channel_cnt);

	/* coverity[result_independent_of_operands] : false positive from macro expansion */
	uma_mod32_na(core_info->core_window, m2m_core_regs_t, eng_regs[eng_index].tx.control,
		D64_XC_XE, enable ? D64_XC_XE : 0);
}

/**
 * Enable or disable receive channel on M2M engine.
 *
 * @param osh		Pointer to OS handle.
 * @param core_index	M2M core index.
 * @param eng_index	M2M engine index.
 * @param enable	TRUE to enable, FALSE to disable.
 */
void
m2m_module_enable_rx_channel(osl_t *osh, uint core_index, uint eng_index, bool enable)
{
	m2m_core_info_t *core_info = m2m_module_get_core_info(osh, core_index);

	ASSERT(core_info != NULL);
	ASSERT(eng_index < core_info->capabilities.channel_cnt);

	/* coverity[result_independent_of_operands] : false positive from macro expansion */
	uma_mod32_na(core_info->core_window, m2m_core_regs_t, eng_regs[eng_index].rx.control,
		D64_RC_RE, enable ? D64_RC_RE : 0);
}

/**
 * Wait for TX channel to reach disabled state.
 *
 * @param osh		Pointer to OS handle.
 * @param core_index	M2M core index.
 * @param eng_index	M2M engine index.
 * @param timeout	Timeout in microseconds (must be nonzero).
 * @return		TRUE if channel reached disabled state, FALSE on timeout.
 */
bool
m2m_module_wait_tx_channel_disabled(osl_t *osh, uint core_index, uint eng_index, time_us_t timeout)
{
	m2m_core_info_t *core_info = m2m_module_get_core_info(osh, core_index);

	ASSERT(core_info != NULL);
	ASSERT(eng_index < core_info->capabilities.channel_cnt);
	ASSERT(timeout != 0);

	return uma_spinwait32_eq_na(core_info->core_window, m2m_core_regs_t,
		eng_regs[eng_index].tx.status0, D64_XS0_XS_MASK, D64_XS0_XS_DISABLED,
		timeout, NULL);
}

/**
 * Wait for RX channel to reach disabled state.
 *
 * @param osh		Pointer to OS handle.
 * @param core_index	M2M core index.
 * @param eng_index	M2M engine index.
 * @param timeout	Timeout in microseconds (must be nonzero).
 * @return		TRUE if channel reached disabled state, FALSE on timeout.
 */
bool
m2m_module_wait_rx_channel_disabled(osl_t *osh, uint core_index, uint eng_index, time_us_t timeout)
{
	m2m_core_info_t *core_info = m2m_module_get_core_info(osh, core_index);

	ASSERT(core_info != NULL);
	ASSERT(eng_index < core_info->capabilities.channel_cnt);
	ASSERT(timeout != 0);

	return uma_spinwait32_eq_na(core_info->core_window, m2m_core_regs_t,
		eng_regs[eng_index].rx.status0, D64_RS0_RS_MASK, D64_RS0_RS_DISABLED,
		timeout, NULL);
}

/**
 * Reset M2M core. This helper encapsulates core switching, checking if the core
 * is up, and resetting it if necessary. If 'force' is true, the si_iscoreup
 * check is bypassed, and the core is always reset.
 *
 * @param osh		Pointer to OS handle.
 * @param core_index	M2M core index.
 * @param force		If true, bypass si_iscoreup check and always reset.
 */
void
m2m_module_reset_core(osl_t *osh, uint core_index, bool force)
{
	m2m_core_info_t *core_info = m2m_module_get_core_info(osh, core_index);
	uint origidx;

	ASSERT(core_info != NULL);

	origidx = si_coreidx(core_info->sih);
	if (si_setcore(core_info->sih, M2MDMA_CORE_ID, core_index) != NULL) {
		if (force || !si_iscoreup(core_info->sih)) {
			si_core_reset(core_info->sih, 0, 0);
		}
		si_setcoreidx(core_info->sih, origidx);
	}
}

// #endregion
