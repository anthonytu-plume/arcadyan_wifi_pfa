/** \file wlc_intr.c
 *
 * MAC interrupt configuration and handling.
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
 * $Id: wlc_intr.c 879475 2026-09-23 17:15:14Z $
 */

#include <wlc_cfg.h>
#include <typedefs.h>
#include <bcmdefs.h>
#include <osl.h>
#include <bcmutils.h>
#include <d11_cfg.h>
#include <wlc_pub.h>
#include <wlc.h>
#include <wlc_txs.h>
#include <wlc_hw_priv.h>
#include <wlc_bmac.h>
#include <wlc_tx.h>
#include <wlc_mbss.h>
#include <wlc_macdbg.h>
#include <wl_export.h>
#include <wlc_ap.h>
#include <wlc_hw.h>
#include <wlc_ltecx.h>
#include <wlc_rx.h>
#include <phy_noise_api.h>
#include <wlc_pmq.h>
#include <wlc_twt.h>
#include <wlc_apps.h>
#include <bcm_globals.h>
#include <bcm_cmd.h>
#include <bcm_context.h>
#include <bcm_btrace.h>
#include <mac_intr.h>
#include <phy_intr.h>
#include <wlc_mlo.h>
#include <phy_hc.h>

#if defined(BCM_WCM)
#include <wlc_wcm.h>
#endif /* BCM_WCM */

#if defined(WLDIAG)
#include <wlc_diag.h>
#endif /* WLDIAG */

#ifdef WL_AIR_IQ
#include <wlc_airiq.h>
#endif /*  WL_AIR_IQ */

#ifdef PHY_MDPD
#include <phy_ac_papdcal.h>
#endif /* PHY_MDPD */

#if defined(BCM_CSIMON)
#include <wlc_csimon.h>
#endif /* BCM_CSIMON */

#if defined(STS_XFER)
#include <wlc_sts_xfer.h>
#endif /* STS_XFER */

#if defined(HNDM2M)
#include <hndm2m.h>
#endif /* HNDM2M */

#if defined(BCMHWA)
#include <hwa_lib.h>
#endif /* BCMHWA */

#if defined(WL_HWSPC)
#include <hwspc_lib.h>
#endif /* WL_HWSPC */

#ifdef WLSPP
#include <wlc_spp.h>
#endif /* WLSPP */

#ifdef BCM_PCAP
#include <wlc_pcap.h>
#endif /* BCM_PCAP */

#if defined(FTM_11AZ)
#include <wlc_ftm_hw.h>
#endif /* FTM_11AZ */

#if defined(WL_FIS_DUMP) && !defined(DONGLEBUILD)
#include <wlc_fis.h>
#endif /* WL_FIS_DUMP && !DONGLEBUILD */

// #region Internal functions

#if !defined(DONGLEBUILD)

/**
 * Set the timeout of the high resolution hardware timer.
 *
 * This is a callback function that will be used by the Linux timer services implementation.
 *
 * @param context	Context as specified during registration,
 *			@see timer_module_set_hrt_callback.
 * @param timeout	Timeout value in microseconds, or 0 to disable timer.
 */

static void
hrt_set_timeout(void *context, time_us_t timeout)
{
	wlc_info_t *wlc = (wlc_info_t*)context;

	/* Don't update timeout if MAC is not up, which can happen in the down path */
	if (wlc->pub->up) {
		/* Set MAC GPTimer timeout value */
		W_REG(wlc->osh, D11_gptimer(wlc), timeout);
	}
}

#endif /* !DONGLEBUILD */

/**
 * Determine which MAC RX FIFOs require processing.
 *
 * Arrival of packets in RX FIFOs is indicated by either:
 * - MAC DMA channels 0/1/2 indicating transfer completion (I_RI) of packets/headers.
 * - STS_XFER module indicating a PhyRxStatus packet (one per PPDU) was received.
 *
 * For larger AMPDU's, Lazy interrupt will be generated first due to either framecount or timeout,
 * which allows the longer chain of packets. For Smaller AMPDU's (like ping packets), PhyRxStatus
 * interrupt will be generated first, reducing latency.
 *
 * The caller must hold the intr_module_lock
 *
 * @param wlc		Handle to wlc context.
 * @return		Bitmap of RX FIFOs requiring processing.
 */

static uint32
mac_get_pending_rx_fifos(wlc_info_t *wlc)
{
	osl_t *osh = wlc->osh;
	bool phyrxs_received = FALSE;
	uint32 rx_fifos_bitmap = 0;

#if defined(STS_XFER_PHYRXS_PKT)
	phyrxs_received = wlc_sts_xfer_phyrxs_received(wlc);
#endif /* STS_XFER_PHYRXS_PKT */

	if (BCMSPLITRX_ENAB(wlc) || BCMRX_PCN_ENAB(wlc->pub)) {

#if defined(BCMHWA)
		/* HWA will handle RX-FIFO 0/1 */
		if (phyrxs_received) {
			rx_fifos_bitmap |= (RX_INTR_FIFO_0 | RX_INTR_FIFO_1);
		}
#else /* !BCMHWA */
#if defined(WL_HWSPC) && defined(HWSPC_RXPATH_BUILD)
		/* SOUP MODEL uses D11 MAC interrupts */
		if (HWSPC_RXPATH_ENAB(wlc->pub) &&
			!HWSPC_RXPATH_IS_VIRT(WL_HWSPC_DEVP(wlc)))
		{
			if (phyrxs_received) {
				rx_fifos_bitmap |= (RX_INTR_FIFO_0 | RX_INTR_FIFO_1);
			}
		} else
#endif /* WL_HWSPC && HWSPC_RXPATH_BUILD */
		{
			/* Check and clear RX-FIFO 0 interrupt status */
			if (mac_intr_get_status(osh, MAC_INTR_DMA_0, TRUE) ||
				phyrxs_received) {
				rx_fifos_bitmap |= RX_INTR_FIFO_0;
			}

			/* Check and clear RX-FIFO 1 interrupt status */
			if (PKT_CLASSIFY_EN(wlc, RX_FIFO1) || RXFIFO_SPLIT(wlc)) {
				if (mac_intr_get_status(osh, MAC_INTR_DMA_1, TRUE) ||
					phyrxs_received) {
					rx_fifos_bitmap |= RX_INTR_FIFO_1;
				}
			}
		}
#endif /* !BCMHWA */

		/* Check and clear RX-FIFO 2 interrupt status */
		if (PKT_CLASSIFY_EN(wlc, RX_FIFO2)) {
			if (mac_intr_get_status(osh, MAC_INTR_DMA_2, TRUE)) {
				rx_fifos_bitmap |= RX_INTR_FIFO_2;
			}
		}

	} else {

		/* Check and clear RX-FIFO 0 interrupt status */
		if (mac_intr_get_status(osh, MAC_INTR_DMA_0, TRUE) || phyrxs_received) {
			rx_fifos_bitmap |= RX_INTR_FIFO_0;
		}
	}

	wlc->hw->valid_rx_fifos |= rx_fifos_bitmap;

	return rx_fifos_bitmap;
}

/**
 * Process packets in MAC RX FIFOs.
 *
 * If HWA is supported then HWA is triggered for processing RX-FIFOs 0/1 (Data).
 *
 * @param wlc		Handle to wlc context.
 * @param fifos		Bitmap of RX FIFOs requiring processing.
 * @return		Bitmap of RX FIFOs requiring additional processing.
 */

uint32
wlc_mac_process_rx_fifos(wlc_info_t *wlc, uint32 rx_fifos_bitmap)
{
	uint32 reschedule = 0;

	WL_ASSERT((rx_fifos_bitmap & ~RX_INTR_FIFO_MASK) == 0, wlc->osh);

#if defined(BTRACE_TEMPORARY_DISABLE)
	btrace(wlc->osh, BTRACE_EVT_CAT_MAC, BTRACE_EVT_TYPE_MAC_RXFIFO_START, rx_fifos_bitmap);
#endif /* BTRACE_TEMPORARY_DISABLE */

	/* RxFIFO-2 is always processed by WLAN SW even with HWA/HWSPC enabled */
	if (rx_fifos_bitmap & RX_INTR_FIFO_2) {
		WL_ASSERT(PKT_CLASSIFY_EN(wlc, RX_FIFO2), wlc->osh);
		if (wlc_bmac_classify_fifo_suspended(wlc->hw)) {
			/* Defer processing of RX-FIFO 2 if packet fetch is in progress */
			reschedule |= RX_INTR_FIFO_2;
		} else {
			/* Process RX-FIFO 2 */
#ifdef BCM_PCAP
			if (PCAP_PROMISC_ENAB(wlc->pub)) {
				wlc_bmac_pcap_recv(wlc->hw);
			} else
#endif /* BCM_PCAP */
				if (wlc_bmac_recv(wlc->hw, RX_FIFO2, TRUE)) {
					reschedule |= RX_INTR_FIFO_2;
				}
		}

		rx_fifos_bitmap &= ~RX_INTR_FIFO_2;
	}

#if defined(BCMHWA)
	if (rx_fifos_bitmap & (RX_INTR_FIFO_0 | RX_INTR_FIFO_1)) {
		/* Trigger HWA to process RX-FIFO 0/1 */
		hwa_schedule_rxfill(HWA_DEVP(FALSE));
	}
#else /* !BCMHWA */

#if defined(WL_HWSPC) && defined(HWSPC_RXPATH_BUILD)
	if (HWSPC_RXPATH_ENAB(wlc->pub)) {
		reschedule |= hwspc_schedule_rxfill(WL_HWSPC_DEVP(wlc), rx_fifos_bitmap);
	} else
#endif /* WL_HWSPC && HWSPC_RXPATH_BUILD */
	{
		uint32 fifo;
		uint32 rx_fifos_max = RX_FIFOS_LEGACY_MAX;
		bool (*bmac_recv_fn)(wlc_hw_info_t *wlc_hw, uint fifo, bool bound);

#if defined(WLSPP_NIC)
		if (wlc_spp_src_is_enabled(wlc, SPP_SCHED_SRC_RXP)) {
			bmac_recv_fn = wlc_bmac_spp_recv;
		} else
#endif /* WLSPP_NIC */
		{
			bmac_recv_fn = wlc_bmac_recv;
		}

#if defined(WL_MLO)
		if (wlc_mlo_is_operable(wlc)) {
			rx_fifos_max = RX_FIFOS_MAX;
		}
#endif /* WL_MLO */

		for (fifo = RX_FIFO; fifo < rx_fifos_max; fifo++) {
			if (isbitset(rx_fifos_bitmap, fifo)) {
				if (bmac_recv_fn(wlc->hw, fifo, TRUE)) {
					reschedule |= (1 << fifo);
				}
			}
		}
	}
#endif /* !BCMHWA */

#if defined(WLSPP) && !defined(DONGLEBUILD)
	/* Kick start SPP scheduler */
	wlc_spp_schedule(wlc);
#endif /* WLSPP && !DONGLEBUILD */

#if defined(BTRACE_TEMPORARY_DISABLE)
	btrace(wlc->osh, BTRACE_EVT_CAT_MAC, BTRACE_EVT_TYPE_MAC_RXFIFO_END, reschedule);
#endif /* BTRACE_TEMPORARY_DISABLE */

	WL_ASSERT((reschedule & ~RX_INTR_FIFO_MASK) == 0, wlc->osh);

	return reschedule;
}

#if defined(WL_AIR_IQ) || (defined(PHY_MDPD) && !defined(BCMQT_PHYLESS))

/**
 * Control PHY interrupts.
 *
 * @param wlc		Handle to wlc context.
 * @param enable	TRUE to enable interrupts.
 *
 * @note Assumes caller holds interrupt lock, see @ref int_lock().
 */

static void
phy_intr_control(wlc_info_t *wlc, bool enable)
{
	ASSERT_LOCKED(int_is_locked(wlc->osh));

	WL_ASSERT(!enable || wlc->hw->clk, wlc->osh);

	if (wlc->hw->clk) {
		phy_intr_irq_control(wlc->osh, enable, TRUE);
	}
}

#endif /* WL_AIR_IQ || (PHY_MDPD && !BCMQT_PHYLESS) */

/**
 * Control device-side interrupt posture across MAC and satellite peripheral cores.
 *
 * Manages device-side interrupt posture by synchronizing centralized state in
 * globals(osh)->intr_posture and updating physical hardware intmask registers across
 * associated peripheral subsystem cores (eg., MAC, M2M DMA, HWA, HWSPC, CSIMON, AIRIQ, PHY,
 * CPUDBG, and MLC DP).
 *
 * The driver implements two distinct interrupt disabling mechanisms:
 * 1. Device-side posture management (this function): selectively clears intmask registers
 *    via MMIO writes. Requires all target cores to be powered, clocked, and MMIO-accessible.
 *    Used for normal driver lifecycle events (attach, detach, band transitions, channel hops,
 *    and clean MAC/PHY core resets). For disabling all device interrupts during fatal error dump
 *    preparation, see @ref intr_control().
 * 2. Host-side global interrupt disabling (@ref wl_irq_panic_disable): masks physical IRQ
 *    lines at the host OS interrupt controller level (Linux GIC/APIC, PCIe MSI) using
 *    disable_irq_nosync(), performing zero device MMIO accesses. Used exclusively for
 *    emergency terminal events (OS kernel panic) where hardware cores may be dead or unclocked.
 *
 * @note For emergency host-side interrupt disabling during panic, see @ref wl_irq_panic_disable().
 * @note For the unlocked variant, see @ref mac_intr_control_nolock().
 *
 * @param wlc		Handle to wlc context.
 * @param enable	TRUE to enable interrupts, FALSE to disable.
 * @return		Previous MAC interrupt posture.
 */
bool
mac_intr_control(wlc_info_t *wlc, bool enable)
{
	bool previous;
	int_lock_state_t saved;

	int_lock(wlc->osh, saved);

	previous = mac_intr_control_nolock(wlc, enable);

	int_unlock(wlc->osh, saved);

	return previous;
}

/**
 * Control MAC core interrupts without taking internal lock.
 *
 * Manages device-side interrupt posture across MAC and associated peripheral cores
 * (MAC, M2M DMA, HWA, HWSPC, CSIMON, AIRIQ, PHY, CPUDBG, and MLC DP) by updating
 * globals(osh)->intr_posture and physical hardware intmask registers.
 *
 * @note Assumes caller holds interrupt lock, see @ref int_lock().
 * @note For emergency host-side interrupt disabling during panic, see @ref wl_irq_panic_disable().
 * @note For the locked variant, see @ref mac_intr_control().
 *
 * @param wlc		Handle to wlc context.
 * @param enable	TRUE to enable interrupts, FALSE to disable.
 * @return		Previous MAC interrupt posture.
 */
bool
mac_intr_control_nolock(wlc_info_t *wlc, bool enable)
{
	bool previous = intr_source_is_enabled(wlc->osh, INTR_SOURCE_MAC);
	intstats_interval_t *interval UNUSED_VAR;

	ASSERT_LOCKED(int_is_locked(wlc->osh));

	if (previous != enable) {
		intr_source_enable(wlc->osh, INTR_SOURCE_MAC, enable);

		btrace(wlc->osh, BTRACE_EVT_CAT_INTRS_POSTURE, BTRACE_EVT_TYPE_INTR_POSTURE_START,
			intr_source_get_enabled(wlc->osh));

#if defined(BCMDBG)
		/* Measure MAC interrupt lockout duration */
		interval = &globals(wlc->osh)->mac_intr_lockout;
		if (enable) {
			intstats_interval_start(interval, intstats_get_time());
		} else {
			intstats_interval_end(interval, intstats_get_time());
		}
#endif /* BCMDBG */

#if defined(STS_XFER_M2M_INTR)
		if (STS_XFER_TXS_ENAB(wlc->pub) || STS_XFER_PHYRXS_PKT_ENAB(wlc->pub)) {
			wlc_sts_xfer_intr_control(wlc, enable);
		}
#endif /* STS_XFER_M2M_INTR */

#if defined(BCMHWA)
		if (HWA_ENAB(wlc->pub)) {
			hwa_intr_control(WL_HWA_DEVP(wlc), enable);
		}
#endif /* BCMHWA */

#ifdef WL_HWSPC
		if (HWSPC_ENAB(wlc->pub)) {
			hwspc_intr_control(WL_HWSPC_DEVP(wlc), enable);
		}
#endif /* WL_HWSPC */

#if defined(BCM_CSIMON)
		if (CSIMON_ENAB(wlc->pub)) {
			wlc_csimon_intr_control(wlc, enable);
		}
#endif /* BCM_CSIMON */

#if defined(WL_AIR_IQ) || (defined(PHY_MDPD) && !defined(BCMQT_PHYLESS))
#if defined(WL_AIR_IQ)
		if (AIRIQ_ENAB(wlc->pub)) {
			wlc_airiq_intr_control(wlc, enable);
		}
#endif /* WL_AIR_IQ */
		phy_intr_control(wlc, enable);
#endif /* WL_AIR_IQ || (PHY_MDPD && !BCMQT_PHYLESS) */

#if defined(CPUDBG_XFER)
		/* 6719 cpudbg handling is done by slice 0 - MAC rev 142/151 */
		if (!(IS_CPU_DBG_6719_NODMA_MACREV(wlc->hw->corerev))) {
			wlc_macdbg_cpudbg_xfer_intr_control(wlc, enable);
		}
#endif /* CPUDBG_XFER */

#if defined(FTM_11AZ) && defined(RNGCSI_INTR)
		if (FTM_11AZ_ENAB(wlc->pub)) {
			wlc_rngcsi_xfer_intr_control(wlc, enable);
		}
#endif /* FTM_11AZ && RNGCSI_INTR */

#if defined(BCMMLC) && !defined(DONGLEBUILD)
		if (MLC_ENAB(wlc->pub)) {
			mlc_intr_control_nolock(wlc->mlc_dev, INTR_SOURCE_MLC_DP, enable);
		}
#endif /* BCMMLC && !DONGLEBUILD */

		WL_ASSERT(!enable || wlc->hw->clk, wlc->osh);

		if (wlc->hw->clk) {
			mac_intr_irq_control(wlc->osh, MAC_INTR_MAIN, enable, TRUE);
		}

		btrace(wlc->osh, BTRACE_EVT_CAT_INTRS_POSTURE, BTRACE_EVT_TYPE_INTR_POSTURE_END);
	}

	return previous;
}

/**
 * Get MAC core interrupt posture.
 *
 * @param wlc		Handle to common state.
 * @return		MAC core interrupt posture.
 */
bool
mac_intr_is_enabled(wlc_info_t *wlc)
{
	return intr_source_is_enabled(wlc->osh, INTR_SOURCE_MAC);
}

/**
 * Control all device-side interrupt sources across all subsystems.
 *
 * Disables or enables interrupt posture across all subsystems in unison, including MAC,
 * satellite accelerators (M2M DMA, HWA, HWSPC, CSIMON, AIRIQ, PHY, CPUDBG, RNGCSI), and all
 * MLC interrupt sources (both Datapath and Inter-Radio Communication).
 *
 * Used during driver fatal error handling and diagnostic dump preparation (such as MAC watchdog,
 * PSM hang, MLO fault, or TX/RX DMA stalls) to guarantee that all device interrupt generation is
 * disabled before halting co-processors or hardware engines.
 *
 * @note For emergency host-side interrupt disabling during panic, see @ref wl_irq_panic_disable().
 *
 * @param wlc		Handle to wlc context.
 * @param enable	TRUE to enable all interrupts, FALSE to disable all interrupts.
 */

void
intr_control(wlc_info_t *wlc, bool enable)
{
	int_lock_state_t saved;

	int_lock(wlc->osh, saved);

	(void)mac_intr_control_nolock(wlc, enable);

#if defined(BCMMLC) && !defined(DONGLEBUILD)
	if (MLC_ENAB(wlc->pub) && wlc->mlc_dev != NULL) {
		mlc_intr_control_nolock(wlc->mlc_dev, INTR_SOURCE_MLC_IRC, enable);
	}
#endif /* BCMMLC && !DONGLEBUILD */

	int_unlock(wlc->osh, saved);
}

/**
 * Primary MAC ISR.
 *
 * @param cbdata	Context as specified during registration.
 * @return		TRUE to request scheduling of associated handler function
 *			(@see mac_handler_primary).
 */

static bool
mac_isr_primary(void *cbdata)
{
	wlc_info_t *wlc = (wlc_info_t*)cbdata;
	uint32 scheduled;

	ASSERT_NOT_INTERRUPTABLE(wlc->osh);

	scheduled = mac_intr_process(wlc->osh, MAC_INTR_MAIN);

	/* Request worklet if needed */
	return scheduled != 0;
}

/**
 * Primary MAC interrupt handler.
 *
 * @param cbdata	Context as specified during registration.
 * @return		TRUE to request worklet to be rescheduled.
 */

static bool BCMFASTPATH
mac_handler_primary(void *cbdata)
{
	wlc_info_t *wlc = (wlc_info_t*)cbdata;

	if (wlc->hw->up) {
		/* Send any enqueued packets */
		wlc_send_q(wlc);
#if defined(WLSPP)
		/* Kick start SPP scheduler */
		wlc_spp_schedule(wlc);
#endif /* WLSPP */

		wl_flush_queues(wlc->wl);
	}

	/* Don't reschedule */
	return FALSE;
}

#if !defined(DONGLEBUILD)

/**
 * ISR for processing MAC GPT timeout interrupts (MacIntStatus.GPTimeOut).
 *
 * @param intstatus	Interrupt status.
 * @param cbdata	Context as specified during registration.
 * @return		TRUE to request scheduling of the associated handler function.
 */

static INLINE bool
mac_isr_gpt_to(uint32 intstatus, void *cbdata)
{
	wlc_info_t *wlc = (wlc_info_t*)cbdata;

	WL_ASSERT(intstatus & MI_TO, wlc->osh);

	timer_module_hrt_timeout_isr(wlc->osh);

	/* Don't request worklet */
	return FALSE;
}

#endif /* !DONGLEBUILD */

#if !defined(WL_SMAC)

/**
 * Interrupt handler for processing bus error interrupts (MacIntStatus.bit30).
 *
 * @param intstatus	Interrupt status.
 * @param cbdata	Context as specified during registration.
 * @return		Interrupts for which to reschedule the interrupt handler.
 */

static uint32
mac_handler_bus_error(uint32 intstatus, void *cbdata)
{
	wlc_info_t *wlc = (wlc_info_t*)cbdata;

	if (wlc->hw->up) {
		WL_ERROR(("%s: MI_BUS_ERROR\n", __FUNCTION__));

		/* uCode reported bus error. Clear pending errors */
		si_clear_backplane_to(wlc->pub->sih);

		/* Initiate recovery */
		(void)wlc_bmac_report_fatal_errors(wlc->hw, WL_REINIT_RC_AXI_BUS_ERROR);
	}

	/* Don't reschedule */
	return 0;
}

#endif /* !WL_SMAC */

/**
 * ISR for processing PSM GP0 interrupt.
 *
 * @param intstatus	Interrupt status.
 * @param cbdata	Context as specified during registration.
 * @return		TRUE to request scheduling of the associated handler function.
 */

static bool
mac_isr_gp0(uint32 intstatus, void *cbdata)
{
	wlc_info_t UNUSED_VAR *wlc = (wlc_info_t*)cbdata;

	btrace(wlc->osh, BTRACE_EVT_CAT_ALL, BTRACE_EVT_TYPE_FAULT_PSMWD_ISR);
	btrace_flush(wlc->osh, 0);

#if defined(BCMDBG)
	globals(wlc->osh)->faults.psmwd_isr = OSL_SYSUPTIME_US();
#endif /* BCMDBG */

	/* Request handler function (mac_handler_gp0) */
	return TRUE;
}

/**
 * Interrupt handler for processing PSM GP0 interrupt.
 *
 * @param intstatus	Interrupt status.
 * @param cbdata	Context as specified during registration.
 * @return		Interrupts for which to reschedule the interrupt handler.
 */

static uint32
mac_handler_gp0(uint32 intstatus, void *cbdata)
{
	wlc_info_t *wlc = (wlc_info_t*)cbdata;
	uint16 reason;

#if defined(WL_FIS_DUMP) && !defined(DONGLEBUILD)
	/*
	 * If fis is triggered, mac (ucode) is in floating state (not normal state).
	 * It's not a real ucode crash. We need to avoid PSM WD.
	 */
	if (wlc_fis_is_triggered(wlc->hw)) {
		return 0;
	}
#endif /* WL_FIS_DUMP && !DONGLEBUILD */

	btrace(wlc->osh, BTRACE_EVT_CAT_ALL, BTRACE_EVT_TYPE_FAULT_PSMWD_HANDLER);
	btrace_flush(wlc->osh, 100);

#if defined(BCMDBG)
	globals(wlc->osh)->faults.psmwd_handler = OSL_SYSUPTIME_US();
#endif /* BCMDBG */

	if (wlc->psm_watchdog_debug) {
		WL_ERROR(("wl%d: %s skip MLO Fault as LMAC WD triggered\n",
			wlc->pub->unit, __FUNCTION__));
		return 0;
	}

#if defined(WL_MLO)
	if (MLO_ENAB(wlc->pub) && (wlc->hw->mlo_need_reinit != WL_REINIT_RC_NONE)) {
		WL_ERROR(("wl%d: %s skip PSM WD as MLO is under reinit\n",
			wlc->pub->unit, __FUNCTION__));
		return 0;
	}
#endif /* WL_MLO */

#if defined(CPUDBG_XFER) && !defined(DONGLEBUILD)
	if (!IS_CPU_DBG_6719_NODMA_MACREV(wlc->hw->corerev)) {
		/* Flush any remaining entries to the host DMA */
		wlc_macdbg_cpudbg_xfer_wridx_update(wlc->cpudbg_xfer, TRUE);
	}
#endif /* CPUDBG_XFER && !(DONGLEBUILD) */

	if ((M_ASSERT_REASON(wlc) != 0xFFFF /* INVALID */) &&
		((reason = wlc_bmac_read_shm(wlc->hw, M_ASSERT_REASON(wlc))) != 0))
	{
		WL_PRINT(("\nUcode asserted with reason code %u\n", reason));
			wlc_dump_ucode_fatal(wlc, PSM_FATAL_PSMWD, NULL);
			ROMMABLE_ASSERT(0);
	} else {
		WL_PRINT(("wl%d: PSM microcode watchdog fired at %d (seconds). Resetting.\n",
			wlc->pub->unit, wlc->pub->now));
		wlc_dump_ucode_fatal(wlc, PSM_FATAL_PSMWD, NULL);

		WLCNTINCR(wlc->pub->_cnt->psmwds);
#if !defined(DONGLEBUILD)
#if defined(BCMDBG_ASSERT)
		if (g_assert_type == ASSERT_T2_PROC_DIE) {
			/* We needs dump files when PSM watchdog happened */
			g_assert_type = ASSERT_T5_DMP_AND_HANG;
		}
#endif
#endif /* !DONGLEBUILD */

		WL_ERROR(("wl%d:%s PSM Watchdog!\n", wlc->pub->unit, __FUNCTION__));

#if (defined(RADIO_HEALTH_CHECK) || defined(RADIO_HEALTH_CHECK_P1))
		/* Check for DAC clk / LO failures due to 1V05-AVS level shifters BCAWLAN-270053 */
#ifndef BCMQT_PHYLESS
		phy_hc_lo_check(WLC_PI(wlc));
#endif
#endif	/* RADIO_HEALTH_CHECK || RADIO_HEALTH_CHECK_P1 */

		WL_ASSERT(0, wlc->osh);
		(void)wlc_check_assert_type(wlc, WL_REINIT_RC_PSM_WD);
	}

	/* Don't reschedule */
	return 0;
}

#if defined(PHYTXERR_DUMP)

/**
 * Interrupt handler for processing PHY transmit error interrupts (MacIntStatus.PhyTxErr).
 *
 * @param intstatus	Interrupt status.
 * @param cbdata	Context as specified during registration.
 * @return		Interrupts for which to reschedule the interrupt handler.
 */

static uint32
mac_handler_phytxerr(uint32 intstatus, void *cbdata)
{
	wlc_info_t *wlc = (wlc_info_t*)cbdata;

	if (wlc->hw->up) {
		WLCNTINCR(wlc->pub->_cnt->txphyerr);
		WL_PRINT(("wl%d: PHYTX error\n", wlc->hw->unit));
		wlc_dump_phytxerr(wlc, 0);
	}

	/* Don't reschedule */
	return 0;
}

#endif /* PHYTXERR_DUMP */

/**
 * Interrupt handler for processing PSM background noise collected interrupts
 * (MacIntStatus.BGNoise).
 *
 * @param intstatus	Interrupt status.
 * @param cbdata	Context as specified during registration.
 * @return		Interrupts for which to reschedule the interrupt handler.
 */

static uint32
mac_handler_bgnoise(uint32 intstatus, void *cbdata)
{
	wlc_info_t *wlc = (wlc_info_t*)cbdata;

	if (wlc->hw->up) {
		WL_NONE(("wl%d: got background noise samples\n", wlc->hw->unit));
		phy_noise_sample_intr(wlc->hw->band->pi);
	}

	/* Don't reschedule */
	return 0;
}

#if defined(AP)

/**
 * Interrupt handler for processing PSM PMQ entry addition interrupts (MacIntStatus.PMQAdd).
 *
 * @param intstatus	Interrupt status.
 * @param cbdata	Context as specified during registration.
 * @return		Interrupts for which to reschedule the interrupt handler.
 */

static uint32
mac_handler_pmqadd(uint32 intstatus, void *cbdata)
{
	wlc_info_t *wlc = (wlc_info_t*)cbdata;

	if (wlc->hw->up) {
		if (wlc_pmq_processpmq(wlc->hw, TRUE)) {
			return intstatus;
		}
	}

	/* Don't reschedule */
	return 0;
}

#endif /* AP */

#if defined(STA)

/**
 * Interrupt handler for processing RF disable input change interrupts (MacIntStatus.RFDisable).
 *
 * @param intstatus	Interrupt status.
 * @param cbdata	Context as specified during registration.
 * @return		Interrupts for which to reschedule the interrupt handler.
 */

static uint32
mac_handler_rfdisable(uint32 intstatus, void *cbdata)
{
	wlc_info_t *wlc = (wlc_info_t*)cbdata;

	if (wlc->hw->up) {
		wlc_rfd_intr(wlc);
	}

	/* Don't reschedule */
	return 0;
}

#endif /* STA */

#if defined(STA) || defined(GPIO_TXINHIBIT)

/**
 * Interrupt handler for processing BTCX predictor calculation request interrupts
 * (MacIntStatus.BtCxCalc).
 *
 * @param intstatus	Interrupt status.
 * @param cbdata	Context as specified during registration.
 * @return		Interrupts for which to reschedule the interrupt handler.
 */

static uint32
mac_handler_bt_pred_req(uint32 intstatus, void *cbdata)
{
	wlc_info_t *wlc = (wlc_info_t*)cbdata;

	if (wlc->hw->up) {
#if defined(STA)
		wlc_bmac_btc_update_predictor(wlc->hw);
#endif /* STA */
#if defined(GPIO_TXINHIBIT)
		wlc_bmac_notify_gpio_tx_inhibit(wlc);
#endif /* GPIO_TXINHIBIT */
	}

	/* Don't reschedule */
	return 0;
}

#endif /* STA || GPIO_TXINHIBIT */

/**
 * Interrupt handler for processing PSM TX-FIFO suspend/flush completion interrupts
 * (MacIntStatus.TxStopQ).
 *
 * @param intstatus	Interrupt status.
 * @param cbdata	Context as specified during registration.
 * @return		Interrupts for which to reschedule the interrupt handler.
 */

static uint32
mac_handler_txstop(uint32 intstatus, void *cbdata)
{
	wlc_info_t *wlc = (wlc_info_t*)cbdata;

	if (wlc->hw->up) {
		if (wlc_bmac_tx_fifo_suspended(wlc->hw, TX_AC_BE_BK_FIFO)) {
			wlc_txstop_intr(wlc);
		}
	}

	/* Don't reschedule */
	return 0;
}

#if BAND6G || defined(WL_OCE_AP) || defined(WL_SCAN_BEACON_DELAY)

/**
 * Interrupt handler for processing PSM beacon transmitted interrupts (MacIntStatus.BeaconSuccess).
 *
 * @param intstatus	Interrupt status.
 * @param cbdata	Context as specified during registration.
 * @return		Interrupts for which to reschedule the interrupt handler.
 */

static uint32
mac_handler_bcnsuccess(uint32 intstatus, void *cbdata)
{
	wlc_info_t *wlc = (wlc_info_t*)cbdata;

	if (wlc->hw->up) {
#if defined(WL_SCAN_BEACON_DELAY)
		if (wlc->scan_bd_requested) {
			int val = wlc_bmac_read_scr(wlc->hw, S_MBS_NBCN);
			if (val != 0xFFFF) {
				WL_EAP_TRC_INTR(("wl%d: %s: 0x%x\n",
					wlc->hw->unit, __FUNCTION__, val));
			} else {
				/* Scan module expects one MI_BCNSUCCESS per BI */
				wlc_schedule_bd_scan(wlc, (uint8)val);
			}
		}
#endif /* WL_SCAN_BEACON_DELAY */

#if BAND6G || defined(WL_OCE_AP)
		/* start timer for upr or fd in 6G */
		wlc_ap_start_upr_fd_timer(wlc);
#endif /* BAND6G || WL_OCE_AP */
	}

	/* Don't reschedule */
	return 0;
}

#endif /* BAND6G || WL_OCE_AP || WL_SCAN_BEACON_DELAY */

/**
 * Interrupt handler for PSM ATIM window end indication interrupts (MacIntStatus.ATIMWinEnd).
 *
 * @param intstatus	Interrupt status.
 * @param cbdata	Context as specified during registration.
 * @return		Interrupts for which to reschedule the interrupt handler.
 */

static uint32
mac_handler_atimwinend(uint32 intstatus, void *cbdata)
{
	wlc_info_t *wlc = (wlc_info_t*)cbdata;

	if (wlc->hw->up) {
		W_REG(wlc->osh, D11_MACCOMMAND(wlc), wlc->qvalid);
		wlc->qvalid = 0;
	}

	/* Don't reschedule */
	return 0;
}

/**
 * Interrupt handler for PSM pre-TWT indication interrupts (MacIntStatus.bit27).
 *
 * @param intstatus	Interrupt status.
 * @param cbdata	Context as specified during registration.
 * @return		Interrupts for which to reschedule the interrupt handler.
 */

static uint32
mac_handler_pretwt(uint32 intstatus, void *cbdata)
{
	wlc_info_t *wlc = (wlc_info_t*)cbdata;

	if (wlc->hw->up) {
		wlc_twt_intr(wlc->twti);
	}

	/* Don't reschedule */
	return 0;
}

/**
 * Interrupt handler for PSM pre-TBTT indication and MBSS DTIM TBTT indication interrupts
 * (MacIntStatus.TBTTInd and MacIntStatus.DtimTBTT).
 *
 * @param intstatus	Interrupt status.
 * @param cbdata	Context as specified during registration.
 * @return		Interrupts for which to reschedule the interrupt handler.
 */

static uint32
mac_handler_tbtt(uint32 intstatus, void *cbdata)
{
	wlc_info_t *wlc = (wlc_info_t*)cbdata;

	if (wlc->hw->up) {
		wlc_tbtt(wlc, intstatus);
	}

	/* Don't reschedule */
	return 0;
}

static bool
mac_isr_dmaint(uint32 intstatus, void *cbdata)
{
	wlc_info_t *wlc = (wlc_info_t*)cbdata;
	wlc_hw_info_t *wlc_hw = wlc->hw;

	WL_ASSERT(intstatus & MI_DMAINT, wlc->osh);

	if (wlc_hw->up) {
		wlc_hw->pending_rx_fifos |= mac_get_pending_rx_fifos(wlc);
	}

	/* Request worklet */
	return TRUE;
}

/**
 * Interrupt handler for processing DMA pending interrupts (MacIntStatus.DMA).
 *
 * @param intstatus	Interrupt status.
 * @param cbdata	Context as specified during registration.
 * @return		Interrupts for which to reschedule the interrupt handler.
 */

static uint32
mac_handler_dmaint(uint32 intstatus, void *cbdata)
{
	wlc_info_t *wlc = (wlc_info_t*)cbdata;
	wlc_hw_info_t *wlc_hw = wlc->hw;
	int_lock_state_t saved;
	uint32 pending_rx_fifos, reschedule_rx_fifos;

	if (wlc_hw->up) {
		if ((BUSTYPE(wlc_hw->sih->bustype) == PCI_BUS) && wlc_hw->dma_lpbk) {
			wlc_bmac_recover_pkts(wlc, TX_AC_BE_BK_FIFO);
			wlc_bmac_dma_rxfill(wlc_hw, RX_FIFO);
		} else {
#if defined(WLDIAG) /* ucode in loopback mode does not generate txstatus, thus no \
	MI_TFS irq */
			if (wlc->ucode_loopback_test) {
				wlc_diag_lb_ucode_fake_txstatus(wlc);
			}
#endif /* WLDIAG */

			int_lock(wlc->osh, saved);
			pending_rx_fifos = wlc_hw->pending_rx_fifos;

			if (!wlc_hw->early_ack_rxint) {
				intr_module_lock_state_t state;

				intr_module_lock(globals(wlc->osh)->intr_instance, state);
				pending_rx_fifos |= mac_get_pending_rx_fifos(wlc);
				intr_module_unlock(globals(wlc->osh)->intr_instance, state);
			}

			wlc_hw->pending_rx_fifos = 0;
			int_unlock(wlc->osh, saved);

			reschedule_rx_fifos = wlc_mac_process_rx_fifos(wlc, pending_rx_fifos);
			if (reschedule_rx_fifos != 0) {
				int_lock(wlc->osh, saved);
				wlc_hw->pending_rx_fifos |= reschedule_rx_fifos;
				int_unlock(wlc->osh, saved);

				/* Reschedule */
				return MI_DMAINT;
			}
		}
	}

	/* Don't reschedule */
	return 0;
}

#ifdef BCM_WCM
/**
 * Interrupt handler for processing WCM interrupts (MacIntStatus.Wcm).
 *
 * @param intstatus	Interrupt status.
 * @param cbdata	Context as specified during registration.
 * @return		Interrupts for which to reschedule the interrupt handler.
 */
static uint32
mac_handler_wcm(uint32 intstatus, void *cbdata)
{
	wlc_info_t *wlc = (wlc_info_t*)cbdata;

	wlc_wcm_intr_handler(wlc);

	/* Don't reschedule */

	return 0;
}
#else /* BCM_WCM */
/**
 * Interrupt handler for processing TxFrameStatus interrupts (MacIntStatus.TxFrameStatus).
 *
 * @param intstatus	Interrupt status.
 * @param cbdata	Context as specified during registration.
 * @return		Interrupts for which to reschedule the interrupt handler.
 */

static uint32
mac_handler_tfs(uint32 intstatus, void *cbdata)
{
	wlc_info_t *wlc = (wlc_info_t*)cbdata;
	bool reschedule = FALSE, fatal = FALSE;

	WL_ASSERT(!STS_XFER_TXS_ENAB(wlc->pub), wlc->osh);

	if (wlc->hw->up) {
		reschedule = wlc_bmac_txstatus(wlc->hw, TRUE, &fatal, TX_STATUS_LEGACY);

		if (fatal || REINIT_FORCED(wlc, INV_TX_STATUS)) {
			WL_ERROR(("wl%d: %s HAMMERING fatal txs err\n",
				wlc->hw->unit, __FUNCTION__));
			wlc_check_assert_type(wlc, WL_REINIT_RC_INV_TX_STATUS);
		}
	}

	/* Reschedule if needed */
	return reschedule ? MI_TFS : 0;
}
#endif /* BCM_WCM */

#if defined(WL_SMAC)

/**
 * ISR for processing PSMX interrupt pending indication (MacIntStatus.PhyChange).
 *
 * @param intstatus	Interrupt status.
 * @param cbdata	Context as specified during registration.
 * @return		TRUE to request scheduling of the associated handler function.
 */

static bool
mac_isr_psmx(uint32 intstatus, void *cbdata)
{
	wlc_info_t *wlc = (wlc_info_t*)cbdata;

	WL_ASSERT(intstatus & MI_PSMX, wlc->osh);

	mac_intr_process(wlc->osh, MAC_INTR_PSMX);

	/* Don't request worklet */
	return FALSE;
}

/**
 * Interrupt handler for processing PSMX GP0 (fault) interrupt.
 *
 * @param intstatus	Interrupt status.
 * @param cbdata	Context as specified during registration.
 * @return		Interrupts for which to reschedule the interrupt handler.
 */

static uint32
mac_handler_psmx_gp0(uint32 intstatus, void *cbdata)
{
	wlc_info_t *wlc = (wlc_info_t*)cbdata;

#if defined(WL_FIS_DUMP) && !defined(DONGLEBUILD)
	/*
	 * If fis is triggered, mac (ucode) is in floating state (not normal state).
	 * It's not a real ucode crash. We need to avoid PSM WD.
	 */
	if (wlc_fis_is_triggered(wlc->hw)) {
		return 0;
	}
#endif /* WL_FIS_DUMP && !DONGLEBUILD */

	if (wlc->psm_watchdog_debug) {
		WL_ERROR(("wl%d: %s skip PSMX WD as LMAC WD triggered\n",
			wlc->pub->unit, __FUNCTION__));
		return 0;
	}

#if defined(WL_MLO)
	if (MLO_ENAB(wlc->pub) && (wlc->hw->mlo_need_reinit != WL_REINIT_RC_NONE)) {
		WL_ERROR(("wl%d: %s skip PSMX WD as MLO is under reinit\n",
			wlc->pub->unit, __FUNCTION__));
		return 0;
	}
#endif /* WL_MLO */

#if defined(CPUDBG_XFER) && !defined(DONGLEBUILD)
	/* Flush any remaining entries to the host DMA */
	wlc_macdbg_cpudbg_xfer_wridx_update(wlc->cpudbg_xfer, TRUE);
#endif /* CPUDBG_XFER && !(DONGLEBUILD) */

	WL_PRINT(("wl%d: PSMx Fault at %d (seconds). instatus 0x%x Resetting.\n",
		wlc->pub->unit, wlc->pub->now, intstatus));

	wlc_dump_psmx_fatal(wlc, PSMX_FATAL_PSMWD);

	WLCNTINCR(wlc->pub->_cnt->psmxwds);
#if !defined(DONGLEBUILD)
#if defined(BCMDBG_ASSERT)
	if (g_assert_type == ASSERT_T2_PROC_DIE) {
		/* We needs dump files when PSM watchdog happened */
		g_assert_type = ASSERT_T5_DMP_AND_HANG;
	}
#endif
#endif /* !DONGLEBUILD */

	WL_ERROR(("wl%d:%s PSMX Watchdog!\n", wlc->pub->unit, __FUNCTION__));
	WL_ASSERT(0, wlc->osh);
	(void)wlc_check_assert_type(wlc, WL_REINIT_RC_PSM_WD);

	/* Don't reschedule */
	return 0;
} /* mac_handler_psmx_gp0 */

#endif /* WL_SMAC */

#if defined(WL_MLO)

/**
 * ISR for processing MLO interrupt pending indication (IntStatus.bit4).
 *
 * @param intstatus	Interrupt status.
 * @param cbdata	Context as specified during registration.
 * @return		TRUE to request scheduling of associated worklet.
 */

static bool
mac_isr_mlo(uint32 intstatus, void *cbdata)
{
	wlc_info_t *wlc = (wlc_info_t*)cbdata;

	mac_intr_process(wlc->osh, MAC_INTR_CM4);

	/* Don't request worklet */
	return FALSE;
}

/**
 * ISR for processing MLO fault interrupt.
 *
 * @param intstatus	Interrupt status.
 * @param cbdata	Context as specified during registration.
 * @return		TRUE to request scheduling of the associated handler function.
 */

static bool
mac_isr_mlo_fault(uint32 intstatus, void *cbdata)
{
	wlc_info_t UNUSED_VAR *wlc = (wlc_info_t*)cbdata;

	btrace(wlc->osh, BTRACE_EVT_CAT_ALL, BTRACE_EVT_TYPE_FAULT_MLO_ISR);
	btrace_flush(wlc->osh, 0);

#if defined(BCMDBG)
	globals(wlc->osh)->faults.mlo_fault_isr = OSL_SYSUPTIME_US();
#endif /* BCMDBG */

	/* Request handler function (mac_handler_mlo_fault) */
	return TRUE;
}

/**
 * Interrupt handler for processing MLO fault interrupt.
 *
 * @param intstatus	Interrupt status.
 * @param cbdata	Context as specified during registration.
 * @return		Interrupts for which to reschedule the interrupt handler.
 */

static uint32
mac_handler_mlo_fault(uint32 intstatus, void *cbdata)
{
	wlc_info_t *wlc = (wlc_info_t*)cbdata;
	enum mlo_err_reason_e err_reason;
	char *str_err_reason;

#if defined(WL_FIS_DUMP) && !defined(DONGLEBUILD)
	/*
	 * If fis is triggered, mac (ucode) is in floating state (not normal state).
	 * It's not a real ucode crash. We need to avoid PSM WD.
	 */
	if (wlc_fis_is_triggered(wlc->hw)) {
		return 0;
	}
#endif /* WL_FIS_DUMP && !DONGLEBUILD */

	btrace(wlc->osh, BTRACE_EVT_CAT_ALL, BTRACE_EVT_TYPE_FAULT_MLO_HANDLER);
	btrace_flush(wlc->osh, 100);

#if defined(BCMDBG)
	globals(wlc->osh)->faults.mlo_fault_handler = OSL_SYSUPTIME_US();
#endif /* BCMDBG */

	if (wlc->psm_watchdog_debug) {
		WL_ERROR(("wl%d: %s skip MLO Fault as LMAC WD triggered\n",
			wlc->pub->unit, __FUNCTION__));
		return 0;
	}

	if (MLO_ENAB(wlc->pub) && (wlc->hw->mlo_need_reinit != WL_REINIT_RC_NONE)) {
		WL_ERROR(("wl%d: %s skip MLO Fault as MLO is under reinit\n",
			wlc->pub->unit, __FUNCTION__));
		return 0;
	}

#if defined(CPUDBG_XFER) && !defined(DONGLEBUILD)
	/* Flush any remaining entries to the host DMA */
	wlc_macdbg_cpudbg_xfer_wridx_update(wlc->cpudbg_xfer, TRUE);
#endif /* CPUDBG_XFER && !(DONGLEBUILD) */

	err_reason = wlc_macdbg_pmsx_mlo_err_reason(wlc, &str_err_reason);
	WL_PRINT(("wl%d: MLO Fault (%d:%s) at %d (seconds). instatus 0x%x Resetting.\n",
		wlc->pub->unit,
		err_reason, str_err_reason, wlc->pub->now, intstatus));

	wlc_dump_ucode_fatal(wlc, PSM_FATAL_MLOWD, NULL);
#if !defined(DONGLEBUILD)
#if defined(BCMDBG_ASSERT)
	if (g_assert_type == ASSERT_T2_PROC_DIE) {
		/* We needs dump files when PSM watchdog happened */
		g_assert_type = ASSERT_T5_DMP_AND_HANG;
	}
#endif
#endif /* !DONGLEBUILD */

	WL_ASSERT(0, wlc->osh);
	(void)wlc_check_assert_type(wlc, WL_REINIT_RC_PSM_WD);

	/* Don't reschedule */
	return 0;
}

#endif /* WL_MLO */

#if defined(BCMDBG)

/**
 * Handle 'intr_lockout' module command.
 *
 * @param context		Context as specified to @see bcm_cmd_add_handler.
 * @param argc			Argument count.
 * @param argv			Pointer to argument strings.
 * @param buf			Pointer to response buffer.
 * @return			BCME_OK to indicate success.
 */

static int
BCMPAGEABLEFN(lockout_cmd)(void *context, uint argc, char **argv, struct bcmstrbuf *buf)
{
	osl_t *osh = (osl_t*)context;

	if (!bcm_cmd_is_cry_for_help(argc, argv, FALSE, TRUE)) {
		if (bcm_cmd_is_arg(argc, argv, 1, "status")) {
			intstats_interval_t *interval = &globals(osh)->mac_intr_lockout;
			intstats_val_t *value = intstats_interval_get_stats(interval);

			bcm_bprintf(buf, "MAC lockout min=%uus avg=%uus max=%uus\n",
				intstats_value_min(value),
				intstats_value_avg(value),
				intstats_value_max(value));
			if (bcm_cmd_has_option(argc-1, argv+1, "reset", NULL)) {
				intstats_interval_reset(interval);
			}
		} else {
			bcm_bprintf(buf, "unknown command\n");
		}
	} else {
		bcm_bprintf(buf, "usage: %s {status [reset]}\n", argv[0]);
	}

	return BCME_OK;
}

/**
 * Handle 'faults' module command.
 *
 * @param context		Context as specified to @see bcm_cmd_add_handler.
 * @param argc			Argument count.
 * @param argv			Pointer to argument strings.
 * @param buf			Pointer to response buffer.
 * @return			BCME_OK to indicate success.
 */

static int
BCMPAGEABLEFN(faults_cmd)(void *context, uint argc, char **argv, struct bcmstrbuf *buf)
{
	osl_t *osh = (osl_t*)context;

	bcm_bprintf(buf, "time=%u\n\n", (time_us_t)OSL_SYSUPTIME_US());
	bcm_bprintf(buf, "%-10s %10s %10s\n", "CATEGORY", "ISR_TS", "HANDLER_TS");
	bcm_bprintf(buf, "%-10s %10u %10u\n",
		"PSM WD",
		globals(osh)->faults.psmwd_isr,
		globals(osh)->faults.psmwd_handler);
	bcm_bprintf(buf, "%-10s %10u %10u\n",
		"MLO fault",
		globals(osh)->faults.mlo_fault_isr,
		globals(osh)->faults.mlo_fault_handler);

	return BCME_OK;
}

#endif /* BCMDBG */

// #endregion

// #region External functions

/**
 * Configure MAC and MAC DMA interrupts
 *
 * Registers a primary interrupt handler tied to the MAC core, and registers secondary handlers
 * for MAC and MAC DMA interrupts.
 *
 * @param wlc			Handle to common state.
 * @return			BCME_OK on success.
 */

int
BCMATTACHFN(wlc_mac_intr_attach)(wlc_info_t *wlc)
{
	mac_intr_group_idx_t group;

	/* Initialize MAC interrupt core context */
	mac_intr_core_init(wlc->osh, wlc->hw, INTR_CORE_FLAG_NONE);

	/* Initialize MAC interrupt group contexts */
	mac_intr_group_init(wlc->osh, MAC_INTR_MAIN, INTR_GROUP_FLAG_NONE);
	for (group = MAC_INTR_DMA_0; group <= MAC_INTR_DMA_5; group++) {
		mac_intr_group_init(wlc->osh, group, INTR_GROUP_FLAG_IRQ);
	}

#if defined(WL_MLO)
	if (is_mlo_capable(wlc->pub->unit)) {
		mac_intr_group_init(wlc->osh, MAC_INTR_CM4, INTR_GROUP_FLAG_IRQ);
	}
#endif /* WL_MLO */
#if defined(WL_SMAC)
	if (MACX_ENAB(wlc->pub)) {
		mac_intr_group_init(wlc->osh, MAC_INTR_PSMX, INTR_GROUP_FLAG_IRQ);
	}
#endif /* WL_SMAC */

	/* Register MAC primary IRQ handler */
	mac_intr_register_primary(wlc->osh,
		intr_intmask_for_core(wlc->hw->sih, D11_CORE_ID, 0),
		mac_isr_primary, wlc, mac_handler_primary, wlc);

	/* Register PSM watchdog handler */
	mac_intr_register_and_enable_ex(wlc->osh, MAC_INTR_MAIN, MI_GP0,
		mac_isr_gp0, wlc, mac_handler_gp0, wlc, SCHEDULER_PRIORITY_HIGHEST,
		SCHEDULER_DEFAULT_INT_QUOTA, NULL, INTR_HANDLER_FLAG_NONE);

#if defined(PHYTXERR_DUMP)
	/* Register PHY TX error handler */
	mac_intr_register_and_enable_ex(wlc->osh, MAC_INTR_MAIN, MI_PHYTXERR,
		NULL, NULL, mac_handler_phytxerr, wlc, SCHEDULER_PRIORITY_HIGHEST,
		SCHEDULER_DEFAULT_INT_QUOTA, NULL, INTR_HANDLER_FLAG_NONE);
#endif /* PHYTXERR_DUMP */

	/* Register PSM background noise collected handler */
	mac_intr_register_and_enable(wlc->osh, MAC_INTR_MAIN, MI_BG_NOISE,
		NULL, NULL, mac_handler_bgnoise, wlc);

#if defined(AP)
	/* Register PSM PMQ entry addition handler */
	mac_intr_register_and_enable_ex(wlc->osh, MAC_INTR_MAIN, MI_PMQ,
		NULL, NULL, mac_handler_pmqadd, wlc,
		SCHEDULER_DEFAULT_INT_PRIORITY, MAX_PMQ_PROCESS_TIME,
		NULL, INTR_HANDLER_FLAG_NONE);
#endif /* AP */

#if defined(STA)
	/* Register RF disable input change handler */
	mac_intr_register_and_enable(wlc->osh, MAC_INTR_MAIN, MI_RFDISABLE,
		NULL, NULL, mac_handler_rfdisable, wlc);
#endif /* STA */

#if defined(STA) || defined(GPIO_TXINHIBIT)
	/* Register BTCX predictor calculation request handler */
	mac_intr_register_and_enable(wlc->osh, MAC_INTR_MAIN, MI_BT_PRED_REQ,
		NULL, NULL, mac_handler_bt_pred_req, wlc);
#endif /* STA || GPIO_TXINHIBIT */

	/* Register PSM TX-FIFO suspend/flush completion handler */
	mac_intr_register_and_enable(wlc->osh, MAC_INTR_MAIN, MI_TXSTOP,
		NULL, NULL, mac_handler_txstop, wlc);

#if BAND6G || defined(WL_OCE_AP) || defined(WL_SCAN_BEACON_DELAY)
	/* Register PSM beacon transmitted handler */
	mac_intr_register_and_enable(wlc->osh, MAC_INTR_MAIN, MI_BCNSUCCESS,
		NULL, NULL, mac_handler_bcnsuccess, wlc);
#endif /* BAND6G || WL_OCE_AP || WL_SCAN_BEACON_DELAY */

	/* Register PSM ATIM window end indication handler */
	mac_intr_register_and_enable(wlc->osh, MAC_INTR_MAIN, MI_ATIMWINEND,
		NULL, NULL, mac_handler_atimwinend, wlc);

	/* Register PSM pre-TWT indication handler */
	mac_intr_register_and_enable(wlc->osh, MAC_INTR_MAIN, MI_PRETWT,
		NULL, NULL, mac_handler_pretwt, wlc);

	/* Register PSM pre-TBTT indication and MBSS DTIM TBTT indication handler. Both
	 * interrupts will be enabled elsewhere.
	 */
	mac_intr_register(wlc->osh, MAC_INTR_MAIN, MI_TBTT | MI_DTIM_TBTT,
		NULL, NULL, mac_handler_tbtt, wlc);

#if !defined(DONGLEBUILD)
	/* Register MAC General Purpose Timer (GPT) timeout handler */
	mac_intr_register_and_enable(wlc->osh, MAC_INTR_MAIN, MI_TO,
		mac_isr_gpt_to, wlc, NULL, NULL);
#endif /* !DONGLEBUILD */

#ifdef BCM_WCM
	/* register for WCM mac interrupt */
	if (WCM_ENAB(wlc->pub)) {
		mac_intr_register(wlc->osh, MAC_INTR_MAIN, MI_WCM,
			NULL, NULL, mac_handler_wcm, wlc);
	}
#else /* BCM_WCM */
	/* Only enable MAC transmit status processing if not handled by STS_XFER */
	if (!STS_XFER_TXS_ENAB(wlc->pub)) {
		mac_intr_register_and_enable(wlc->osh, MAC_INTR_MAIN, MI_TFS,
			NULL, NULL, mac_handler_tfs, wlc);
	}
#endif /* BCM_WCM */

#ifdef BCM_HWALITE
	if (mlc_hwalite_is_enable(wlc->mlc_dev) == FALSE)
#endif /* BCM_HWALITE */
	{
		if (!wlc->hw->early_ack_rxint) {
			/* Register DMA interrupt pending handler */
			mac_intr_register_and_enable(wlc->osh, MAC_INTR_MAIN, MI_DMAINT,
				NULL, NULL, mac_handler_dmaint, wlc);
		} else {
			/* Register DMA interrupt pending handler */
			mac_intr_register_and_enable(wlc->osh, MAC_INTR_MAIN, MI_DMAINT,
				mac_isr_dmaint, wlc, mac_handler_dmaint, wlc);
		}
	}

#if defined(WL_MLO)
	if (is_mlo_capable(wlc->pub->unit)) {
		/* Register MLO interrupt pending handler */
		mac_intr_register_and_enable(wlc->osh, MAC_INTR_MAIN, MI_MLOINT,
			mac_isr_mlo, wlc, NULL, NULL);
		/* Register MLO fault interrupt handler */
		mac_intr_register_and_enable_ex(wlc->osh, MAC_INTR_CM4, MI_MLO_FAULT,
			mac_isr_mlo_fault, wlc, mac_handler_mlo_fault, wlc,
			SCHEDULER_PRIORITY_HIGHEST, SCHEDULER_DEFAULT_INT_QUOTA,
			NULL, INTR_HANDLER_FLAG_NONE);
	}
#endif /* WL_MLO */

#if defined(WL_SMAC)
	if (MACX_ENAB(wlc->pub)) {
		/* Register PSMX interrupt pending handler */
		mac_intr_register_and_enable(wlc->osh, MAC_INTR_MAIN, MI_PSMX,
			mac_isr_psmx, wlc, NULL, NULL);
		/* Register PSMX GP0 (fault) interrupt handler */
		mac_intr_register_and_enable_ex(wlc->osh, MAC_INTR_PSMX, MI_GP0,
			NULL, NULL, mac_handler_psmx_gp0, wlc,
			SCHEDULER_PRIORITY_HIGHEST, SCHEDULER_DEFAULT_INT_QUOTA,
			NULL, INTR_HANDLER_FLAG_NONE);
		/* Register PSMX pre-TWT interrupt handler */
		mac_intr_register_and_enable_ex(wlc->osh, MAC_INTR_PSMX, MIX_PRETWT,
			NULL, NULL, mac_handler_pretwt, wlc,
			SCHEDULER_PRIORITY_HIGHEST, SCHEDULER_DEFAULT_INT_QUOTA,
			NULL, INTR_HANDLER_FLAG_NONE);
	}
#else /* WL_SMAC */
	/* Register bus error interrupt handler */
	mac_intr_register_and_enable_ex(wlc->osh, MAC_INTR_MAIN, MI_BUS_ERROR,
		NULL, NULL, mac_handler_bus_error, wlc,
		SCHEDULER_PRIORITY_HIGHEST, SCHEDULER_DEFAULT_INT_QUOTA,
			NULL, INTR_HANDLER_FLAG_NONE);
#endif /* WL_SMAC */

#if !defined(DONGLEBUILD)
	/* Timer services require MAC services for implementing high resolution timers */
	timer_module_set_hrt_callback(wlc->osh, hrt_set_timeout, wlc);
#endif /* !DONGLEBUILD */

#if defined(BCMDBG)
	bcm_cmd_add_handler(wlc->osh, "intr_lockout", lockout_cmd, wlc->osh);
	bcm_cmd_add_handler(wlc->osh, "faults", faults_cmd, wlc->osh);
#endif /* BCMDBG */

	return BCME_OK;
}

/**
 * Deinitialize MAC and MAC DMA interrupts.
 *
 * @param wlc			Handle to common state.
 */

void
BCMATTACHFN(wlc_mac_intr_detach)(wlc_info_t *wlc)
{
	/* Deinitialize MAC interrupt core context */
	mac_intr_core_deinit(wlc->osh);
}

#if defined(WL_AIR_IQ) || (defined(PHY_MDPD) && !defined(BCMQT_PHYLESS))

/**
 * Primary PHY ISR.
 *
 * Dispatches to all registered secondary handlers (Air IQ, mDPD cal, etc.).
 *
 * @param cbdata	Context as specified during registration.
 * @return		TRUE to request scheduling of associated worklet.
 */

static INLINE bool
phy_isr_primary(void *cbdata)
{
	osl_t *osh = (osl_t*)cbdata;

	/* Read core interrupt status and call any registered handlers */
	phy_intr_process(osh);

	/* Don't request worklet */
	return FALSE;
}

#endif /* WL_AIR_IQ || (PHY_MDPD && !BCMQT_PHYLESS) */

/**
 * Configure PHY interrupts
 *
 * Registers a primary interrupt handler tied to the PHY core, and registers secondary handlers
 * for PHY interrupts.
 *
 * @param wlc			Handle to common state.
 * @return			BCME_OK on success.
 */

int
BCMATTACHFN(wlc_phy_intr_attach)(wlc_info_t *wlc)
{
#if defined(WL_AIR_IQ) || (defined(PHY_MDPD) && !defined(BCMQT_PHYLESS))
	/* Initialize PHY interrupt core context (creates UMA window for phy_irq_ctrl) */
	phy_intr_core_init(wlc->osh, wlc->hw, wlc->pi, INTR_CORE_FLAG_NONE);

	/* Register PHY primary IRQ handler - dispatches to all secondary handlers */
	phy_intr_register_primary(wlc->osh,
		intr_intmask_for_core(wlc->pub->sih, ACPHY_CORE_ID, 0),
		phy_isr_primary, wlc->osh, NULL, NULL);

	/* Initialize PHY interrupt group context */
	phy_intr_group_init(wlc->osh, INTR_GROUP_FLAG_NONE);
#endif /* WL_AIR_IQ || (PHY_MDPD && !BCMQT_PHYLESS) */

#if defined(PHY_MDPD) && !defined(BCMQT_PHYLESS)
	/* Register secondary handler for mDPD cal done (bit 3 of phy_irq_imr) */
	phy_ac_mdpd_intr_register(wlc->pi);
#endif /* PHY_MDPD && !BCMQT_PHYLESS */

	return BCME_OK;
}

/**
 * Deinitialize PHY interrupts.
 *
 * @param wlc			Handle to common state.
 */

void
BCMATTACHFN(wlc_phy_intr_detach)(wlc_info_t *wlc)
{
#if defined(WL_AIR_IQ) || (defined(PHY_MDPD) && !defined(BCMQT_PHYLESS))
	/* Deinitialize PHY interrupt core context */
	phy_intr_core_deinit(wlc->osh);
#endif /* WL_AIR_IQ || (PHY_MDPD && !BCMQT_PHYLESS) */
}

// #endregion
