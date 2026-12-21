/*
 * HWA library routines that are not specific to PCIE or MAC facing blocks.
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
 * $Id: hwa_lib.c 880313 2026-10-09 10:28:24Z $
 *
 * vim: set ts=4 noet sw=4 tw=80:
 * -*- Mode: C; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*-
 */

/*
 * HWA library routines that are not specific to PCIE or MAC facing blocks.
 *
 * This file implements the core HWA (Hardware Accelerator) library that provides
 * common functionality shared across all HWA blocks. It serves as the central
 * coordination layer for HWA initialization, configuration, and runtime management.
 *
 * Main Responsibilities:
 * ---------------------
 * 1. Device Lifecycle Management:
 *    - hwa_attach() / hwa_detach(): Initialize/destroy HWA device context
 *    - hwa_config(): Configure HWA based on host capabilities (32/64-bit addressing,
 *      coherency, split header mode, etc.)
 *    - hwa_init() / hwa_deinit(): Initialize/deinitialize all HWA blocks
 *    - hwa_enable() / hwa_disable(): Enable/disable HWA blocks for operation
 *
 * 2. Ring Interface Management:
 *    - hwa_ring_init() / hwa_ring_fini(): Initialize/cleanup HWA ring interfaces
 *    - Manages S2H (Software-to-Hardware) and H2S (Hardware-to-Software) rings
 *    - Extends bcm_ring abstraction with HWA register-based WR/RD index management
 *
 * 3. DMA Engine Management:
 *    - hwa_dma_attach(): Initialize and enable DMA channels
 *    - hwa_dma_rx_burstlen_adjust(): Adjust DMA burst lengths for optimal performance
 *    - Manages multiple DMA channels (CH0, CH1) with configurable burst lengths
 *
 * 4. Fast DMA Engine (Packet Pager):
 *    - hwa_fastdma_attach(): Initialize fast DMA for packet paging operations
 *    - Supports high-speed memory transfers for host memory offload scenarios
 *
 * 5. Buffer Manager Operations:
 *    - hwa_bm_config(): Configure Rx/Tx Buffer Managers
 *    - hwa_bm_enable() / hwa_bm_disable(): Enable/disable buffer managers
 *    - hwa_bm_swpkt_alloc() / hwa_bm_swpkt_free(): Allocate/free software packet buffers
 *
 * 6. Interrupt Handling:
 *    - hwa_isr_primary(): Primary interrupt service routine dispatcher
 *    - hwa_isr_pktpgr(): Packet Pager interrupt handler
 *    - hwa_isr_pairrx(): Paired RX interrupt handler
 *    - hwa_isr_mlo(): Multi-Link Operation interrupt handler
 *    - hwa_handler_txpost() / hwa_handler_txstat(): TX path interrupt handlers
 *    - hwa_handler_rxfill(): RX fill interrupt handler
 *
 * 7. Callback Registration System:
 *    - hwa_register(): Register upstream callback handlers for HWA events
 *    - Supports multiple callback types (RX, TX, status, completion, etc.)
 *    - Enables WLC and other subsystems to receive HWA notifications
 *
 * 8. Statistics Collection:
 *    - hwa_stats_fetch(): Fetch HWA hardware statistics
 *    - Supports asynchronous statistics collection with callback on completion
 *
 * 9. AXI Memory Management:
 *    - hwa_init_axi_addr(): Initialize AXI memory base address
 *    - hwa_axi_addr(): Convert HWA memory offsets to AXI addresses
 *    - Manages access to HWA internal memory regions
 *
 * 10. Module Control:
 *     - hwa_module_request(): Control individual HWA modules (clock, reset, enable)
 *     - Supports per-module control for HWA1a, HWA1b, HWA2a, HWA2b, HWA3a, HWA3b,
 *       HWA4a, HWA4b, and supporting blocks (DMA, Packet Pager, Statistics)
 *
 * 11. Multi-Link Operation (MLO) Support:
 *     - hwa_mlo_preconfig() / hwa_mlo_config(): MLO-specific configuration
 *     - hwa_mlo_start() / hwa_mlo_stop(): Start/stop MLO peer blocks
 *     - Manages MLO-specific memory and register setup
 *
 * 12. Host Memory Extension (HME) Integration:
 *     - hwa_bind_hme(): Bind HME memory managers for MACIFS and PKTPGR
 *     - Supports host memory offload for buffer management
 *
 * 13. Error Handling and Debugging:
 *     - hwa_wl_dump() / hwa_wl_dump_ext(): Debug dump functions
 *     - Comprehensive register and state dumping capabilities
 *
 * 14. Clock Control:
 *     - hwa_clkctl_request(): Request HWA clock control operations
 *     - Manages clock gating and availability
 *
 * 15. Software Doorbell:
 *     - hwa_swdb_register(): Register software doorbell for host notifications
 *
 * Architecture:
 * ------------
 * The file implements a layered architecture:
 * - Core layer: Device lifecycle, ring management, DMA, callbacks
 * - Block coordination: Attaches and coordinates all HWA blocks (1a, 1b, 2a, 2b, 3a, 3b, 4a, 4b)
 * - Integration layer: Interfaces with WLC, PCIe, MLC, and other subsystems
 *
 * Build-time Configuration:
 * ------------------------
 * The file supports conditional compilation based on:
 * - HWA_MLO_BUILD: Multi-Link Operation support
 * - HWA_PRX_BUILD: Paired RX support
 *
 * Global State:
 * ------------
 * Uses a global hwa_dev_t instance (hwa_dev_g) accessible via HWA_DEVP() macro.
 * This single device instance manages all HWA blocks for a given WLAN unit.
 */

#include <typedefs.h>
#include <osl.h>
#include <bcmutils.h>
#include <bcm_context.h>
#include <bcm_globals.h>
#include <siutils.h>
#include <bcmdevs.h>
#include <rte.h>
#include <rte_cfg.h>
#include <pciedev.h>
#include <bcmmsgbuf.h>
#include <hwa_lib.h>
#include <hndsoc.h>
#ifdef HNDBME
#include <hndbme.h>
#endif
#include <bcmhme.h>
#include <wlc.h>
#include <wlc_tx.h>
#include <wlc_dump.h>
#include <wlc_spp.h>
#ifdef HNDPQP
#include <hnd_pqp.h>
#endif
#ifdef BCMMLC
#include <mlc_lib.h>
#endif
#ifdef HWA_MLO_BUILD
#include <wlc_mlo.h>
#endif
#include <sbtopcie.h>

static bool hwa_isr_primary(void *cbdata);
static bool hwa_isr_pktpgr(uint32 intstatus, void *cbdata);
static uint32 hwa_handler_pktpgr_all(uint32 intstatus, void *cbdata);
#if defined(HWA_PRX_BUILD)
static bool hwa_isr_pairrx(uint32 intstatus, void *cbdata);
static uint32 hwa_handler_pairrx_all(uint32 intstatus, void *cbdata);
#endif /* HWA_PRX_BUILD */
static uint32 hwa_handler_rxfill(uint32 intstatus, void *cbdata);
#if defined(HWA_MLO_BUILD)
static bool hwa_isr_mlo(uint32 intstatus, void *cbdata);
static uint32 hwa_handler_mlo_all(uint32 intstatus, void *cbdata);
#endif /* HWA_MLO_BUILD */

extern void *wlc_mlc_dev(void *wlc);

/* Disable and reset a HWA module block */
static void hwa_module_block_disable_reset(hwa_dev_t *dev, hwa_module_block_t blk);

/*
 * -----------------------------------------------------------------------------
 * Section: hwa_ring_t
 * -----------------------------------------------------------------------------
 *
 * Uses the bcm_ring abstraction to implement a HWA S2H or H2S ring interface.
 * Extends the bcm_ring library with the capability to fetch and update WR or RD
 * indices from HWA registers.Addresses of these WR and RD registers are saved
 * in the hwa_ring_t abstraction.
 *
 * -----------------------------------------------------------------------------
 */
void // Initialize a HWA circular ring
hwa_ring_init(hwa_ring_t *ring, const char *name,
	uint8 block_id, uint8 ring_dir, uint8 ring_num,
	uint16 depth, void *memory, hwa_reg_addr_t reg_wr, hwa_reg_addr_t reg_rd)
{
	HWA_TRACE(("%s %s <%p>[%x::%u:%u] memory[%p:%u] wr[%p] rd[%p]\n",
		name, __FUNCTION__, ring, block_id, ring_dir, ring_num,
		memory, depth, reg_wr, reg_rd));

	HWA_RING_ASSERT(ring != HWA_RING_NULL);
	HWA_RING_ASSERT((ring_dir == HWA_RING_S2H) ||
		(ring_dir == HWA_RING_H2S) ||
		(ring_dir == HWA_RING_H2H));
	HWA_RING_ASSERT(depth != 0);
	HWA_RING_ASSERT(memory != (void*)NULL);

	bcm_ring_init(HWA_RING_STATE(ring));

	ring->reg_wr = reg_wr; // "address" of HWA WR register
	ring->reg_rd = reg_rd; // "address" of HWA RD register
	ring->memory = memory; // ring memory
	ring->depth  = depth;  // number of elements in the ring

	// Construct a unique ring identifier - used for debug only
	ring->id.u16 = HWA_RING_ID(block_id, ring_dir, ring_num);
	snprintf(ring->name, HWA_RING_NAME_SIZE, "%s", name);

	// Reset HW registers and SW state
	if (ring_dir == HWA_RING_S2H)
		HWA_WR_REG16_ADDR(ring->name, ring->reg_wr, 0U);
	else if (ring_dir == HWA_RING_H2S)
		HWA_WR_REG16_ADDR(ring->name, ring->reg_rd, 0U);
	HWA_RING_STATE(ring)->write = 0;
	HWA_RING_STATE(ring)->read = 0;
} // hwa_ring_init

void // Finish using a ring, Reset HW registers to prevent accidental use
hwa_ring_fini(hwa_ring_t *ring)
{
	if (ring == NULL)
		return;

	// Reset HW registers and SW state
	HWA_WR_REG_ADDR(ring->name, ring->reg_wr, 0U);
	HWA_WR_REG_ADDR(ring->name, ring->reg_rd, 0U);
	memset(ring, 0, sizeof(*ring));
} // hwa_ring_fini

void // Debug dump a hwa_ring_t
BCMPAGEABLEFN(hwa_ring_dump)(hwa_ring_t *ring, struct bcmstrbuf *b, const char *prefix)
{
	if (ring == HWA_RING_NULL || ring->memory == NULL)
		return;

	HWA_BPRINT(b, "%-13s ring<%s,%p>[%x::%u:%u] memory<%p:%u>"
		" wr[%p::%4u][%4u] rd[%p:%4u][%4u]\n", prefix,
		ring->name, ring,
		ring->id.block_id, ring->id.ring_dir, ring->id.ring_num,
		ring->memory, ring->depth,
		ring->reg_wr, HWA_RD_REG_ADDR(ring->name, ring->reg_wr),
		HWA_RING_STATE(ring)->write,
		ring->reg_rd, HWA_RD_REG_ADDR(ring->name, ring->reg_rd),
		HWA_RING_STATE(ring)->read);

} // hwa_ring_dump

/*
 * -----------------------------------------------------------------------------
 * Section: HWA Internal DMA Engines
 * -----------------------------------------------------------------------------
 */
void
BCMATTACHFN(hwa_dma_attach)(hwa_dev_t *dev)
{
	uint32 v32, tx32, rx32, i;
	hwa_regs_t *regs;

	HWA_FTRACE(HWAde);

	HWA_ASSERT(dev != (hwa_dev_t*)NULL);

	regs = dev->regs;

	v32 = HWA_RD_REG_NAME(HWAde, regs, dma, corecontrol);
	dev->dma.arbitration = BCM_GBF(v32, HWA_DMA_CORECONTROL_ARBTYPE);
	HWA_TRACE(("%s HWA[%d] DMA arbitration<%s>\n",
		HWAde, dev->unit, (dev->dma.arbitration == 0) ? "RR" : "FXD"));

	v32 = HWA_RD_REG_NAME(HWAde, regs, dma, corecapabilities);
	dev->dma.channels_max =
		BCM_GBF(v32, HWA_DMA_CORECAPABILITIES_CHANNELCNT);
	dev->dma.burst_length_max =
		BCM_GBF(v32, HWA_DMA_CORECAPABILITIES_MAXBURSTLEN);
	dev->dma.outstanding_rds_max =
		BCM_GBF(v32, HWA_DMA_CORECAPABILITIES_MAXRDOUTSTANDING);

	/* HWA_DMA_CHANNEL1 burst length is adjustable */
	dev->dma.channels = HWA_DMA_CHANNELS_MAX;
	dev->dma.burst_length[HWA_DMA_CHANNEL0].tx = DMA_BL_64;
	dev->dma.burst_length[HWA_DMA_CHANNEL0].rx = DMA_BL_64;
	dev->dma.burst_length[HWA_DMA_CHANNEL1].tx = DMA_BL_64;
	dev->dma.burst_length[HWA_DMA_CHANNEL1].rx = DMA_BL_64;
	dev->dma.outstanding_rds = DMA_MR_1;
	dev->dma.burst_length[HWA_DMA_CHANNEL1].tx = pcie_h2ddma_tx_get_burstlen(dev->pciedev);
	dev->dma.burst_length[HWA_DMA_CHANNEL1].rx = pcie_h2ddma_rx_get_burstlen(dev->pciedev);
	/* HWA_DMA_CHANNEL0 has same as HWA_DMA_CHANNEL1 */
	dev->dma.burst_length[HWA_DMA_CHANNEL0].tx = dev->dma.burst_length[HWA_DMA_CHANNEL1].tx;
	dev->dma.burst_length[HWA_DMA_CHANNEL0].rx = dev->dma.burst_length[HWA_DMA_CHANNEL1].rx;
	dev->dma.outstanding_rds = DMA_MR_2;

	/* channelCnt contains one less than the number of DMA channel
	 * pairs supported by this device
	 */
	HWA_ASSERT(dev->dma.channels <= (dev->dma.channels_max + 1));
	HWA_ASSERT(dev->dma.outstanding_rds <= dev->dma.outstanding_rds_max);

	HWA_PRINT("%s HWA[%d] channels[%u:%u] burstlen[%u:%u:%u:%u:%u] outst_rds[%u:%u]\n",
		HWAde, dev->unit, dev->dma.channels, dev->dma.channels_max,
		dev->dma.burst_length[HWA_DMA_CHANNEL0].tx,
		dev->dma.burst_length[HWA_DMA_CHANNEL0].rx,
		dev->dma.burst_length[HWA_DMA_CHANNEL1].tx,
		dev->dma.burst_length[HWA_DMA_CHANNEL1].rx,
		dev->dma.burst_length_max,
		dev->dma.outstanding_rds, dev->dma.outstanding_rds_max);

	/*
	 * HWA DMA engines are not programmed by SW, and no INTs are expected
	 * other than errors. Likewise the HWA DMA engines are not truly descriptor
	 * rings with base address etc. HWA cores directly program these DMA engines
	 * bypassing the prefetch logic and wait upon DMA dones.
	 *
	 * Per channel, descErr, dataErr, descProtoErr and rcvDescUf? may be enabled
	 * for HWA debug. SW may enable this and monitor interrupt status for DBG.
	 */
	v32 = 0;
	HWA_WR_REG_NAME(HWAde, regs, dma, intcontrol, v32);

	/*
	 * SW has no control on which DMA channel is used for transfers to/from
	 * host DDR (i.e over PCIE) and for transfers to/from Device SysMem.
	 * As such, settings like: Coherency, BurstAlignEn, AddrExt on XmtCtrl and
	 * RcvCtrl are not useful.
	 *
	 * Likewise, DMA engines' descriptor prefetch does not apply.
	 */
	for (i = 0; i < dev->dma.channels; i++) {

		tx32 = (0U
			| D64_XC_XE // DMA channels need to be enabled all the time
			// | D64_XC_SE "SuspEn"
			// | D64_XC_LE "LoopbackEn"
			// | D64_XC_FL "Flush"
			// | D64_XC_BE // "BurstAlignEn"
			| BCM_SBF(dev->dma.outstanding_rds, D64_XC_MR)
			// | D64_XC_CS "ChannelSwitchEn"
			// | D64_XC_PD "PtyChkDisable"
			// | D64_XC_SA "SelectActive"
			// | D64_XC_AE "AddrExt" ... NIC Mode impacts???
			| BCM_SBF(dev->dma.burst_length[i].tx, D64_XC_BL)
			| BCM_SBF(DMA_PC_0, D64_XC_PC) // "PrefetchCtl" = 0
			| BCM_SBF(DMA_PT_1, D64_XC_PT) // "PrefetchThresh" = 0
			| BCM_SBIT(D64_XC_CO) // Coherent
			| 0U);
		HWA_WR_REG_NAME(HWAde, regs, dma, channels[i].tx.control, tx32);

		// Enabling WaitForComplete is only required for specififc DMA transfers
		// to Host DDR over PCIE, to avoid readback traffic.
		rx32 = (0U
			| D64_RC_RE // DMA channels need to be enabled all the time
			| BCM_SBF(0, D64_RC_RO) // "RcvOffset" = 0
			// | D64_RC_FM "FIFOMode"
			// | D64_RC_SH "SepRxHdrDescrEn"
			// | D64_RC_OC "OverflowCont"
			// | D64_RC_PD "PtyChkDisable"
			// | BCM_SBIT(D64_RC_WAITCMP) // WaitForComplete
			// | D64_RC_SA "SelectActive"
			// | D64_RC_GE "GlomEn"
			// | D64_RC_AE "AddrExt" ... NIC Mode impacts???
			| BCM_SBF(dev->dma.burst_length[i].rx, D64_RC_BL)
			| BCM_SBF(DMA_PC_0, D64_RC_PC) // "PrefetchCtl" = 0
			| BCM_SBF(DMA_PT_1, D64_RC_PT) // "PrefetchThresh" = 0
			| BCM_SBIT(D64_RC_CO) // Coherent
			| BCM_SBIT(D64_RC_WCPD) // WaitForComplete per Descriptor
			| 0U);
		HWA_WR_REG_NAME(HWAde, regs, dma, channels[i].rx.control, rx32);
	} // for dma.channels

	dev->dma.enabled = TRUE;
} // hwa_dma_attach

void // Adjust HWA DMA Rx burst length
hwa_dma_rx_burstlen_adjust(hwa_dma_t *dma)
{
	hwa_dev_t *dev;
	hwa_regs_t *regs;
	uint32 rx32;
	uint8 rx_bl;
	hwa_fastdma_t *fastdma;

	HWA_FTRACE(HWAde);

	dev = HWA_DEV(dma);
	regs = dev->regs;
	fastdma = &dev->fastdma;

	rx_bl = dma->burst_length[HWA_DMA_CHANNEL1].rx;
	rx_bl = MIN(rx_bl, DMA_BL_128);
	dma->burst_length[HWA_DMA_CHANNEL1].rx = rx_bl;

	rx32 = HWA_RD_REG_NAME(HWAde, regs, dma, channels[HWA_DMA_CHANNEL1].rx.control);
	rx32 = BCM_CBF(rx32, D64_RC_BL);
	rx32 |= BCM_SBF(rx_bl, D64_RC_BL);
	HWA_WR_REG_NAME(HWAde, regs, dma, channels[HWA_DMA_CHANNEL1].rx.control, rx32);
	HWA_PRINT("%s adjust channels[1] rx burstlen[%u]\n", HWAde, rx_bl);

	/* HWA_DMA_CHANNEL0 has same as HWA_DMA_CHANNEL1 */
	dma->burst_length[HWA_DMA_CHANNEL0].rx = rx_bl;

	rx32 = HWA_RD_REG_NAME(HWAde, regs, dma, channels[HWA_DMA_CHANNEL0].rx.control);
	rx32 = BCM_CBF(rx32, D64_RC_BL);
	rx32 |= BCM_SBF(rx_bl, D64_RC_BL);
	HWA_WR_REG_NAME(HWAde, regs, dma, channels[HWA_DMA_CHANNEL0].rx.control, rx32);
	HWA_PRINT("%s adjust channels[0] rx burstlen[%u]\n", HWAde, rx_bl);

	/* Adjust fastdma */
	// HWA_FASTDMA_CHANNEL0/1
	rx_bl = fastdma->burst_length[HWA_FASTDMA_CHANNEL0].rx;
	rx_bl = MIN(rx_bl, DMA_BL_128);
	fastdma->burst_length[HWA_FASTDMA_CHANNEL0].rx = rx_bl;
	rx32 = BCM_SBF(rx_bl, HWA_COMMON_DMARX0CTRL_DMARX0BL);
	HWA_UPD_REG_ADDR(HWA00, &regs->common.dmarx0ctrl, rx32,
		HWA_COMMON_DMARX0CTRL_DMARX0BL);
	fastdma->burst_length[HWA_FASTDMA_CHANNEL1].rx = rx_bl;
	rx32 = BCM_SBF(rx_bl, HWA_COMMON_DMARX0CTRL_DMARX0BL);
	HWA_UPD_REG_ADDR(HWA00, &regs->common.dmarx1ctrl, rx32,
		HWA_COMMON_DMARX1CTRL_DMARX1BL);
	HWA_PRINT("%s adjust fastdma channels[0/1] rx burstlen[%u]\n", HWAde, rx_bl);

	// HWA_FASTDMA_CHANNEL2 is for HWA internal to sysmem,
	// keep original 256 bytes setting.
} // hwa_dma_rx_burstlen_adjust

#if defined(BCMDBG) || defined(HWA_DUMP)
void // Dump the dma channels state
BCMPAGEABLEFN(hwa_dma_dump)(hwa_dma_t *dma, struct bcmstrbuf *b, bool verbose, bool dump_regs)
{
	if (dma == (hwa_dma_t*)NULL)
		return;

	HWA_BPRINT(b, "%s channels[%u:%u] burstlen[%u:%u:%u:%u:%u] outst_rds[%u:%u] %s\n",
		HWAde, dma->channels, dma->channels_max,
		dma->burst_length[HWA_DMA_CHANNEL0].tx,
		dma->burst_length[HWA_DMA_CHANNEL0].rx,
		dma->burst_length[HWA_DMA_CHANNEL1].tx,
		dma->burst_length[HWA_DMA_CHANNEL1].rx,
		dma->burst_length_max,
		dma->outstanding_rds, dma->outstanding_rds_max,
		dma->enabled ? "ENABLED" : "DISABLED");
#if defined(WLTEST) || defined(HWA_DUMP)
	if (dump_regs)
		hwa_dma_regs_dump(dma, b);
#endif
} // hwa_dma_dump

#if defined(WLTEST) || defined(HWA_DUMP)
void // Dump the dma block registers
BCMPAGEABLEFN(hwa_dma_regs_dump)(hwa_dma_t *dma, struct bcmstrbuf *b)
{
	uint32 i;
	hwa_dev_t *dev;
	hwa_regs_t *regs;
	int channels = HWA_DMA_CHANNELS_MAX;

	if (dma == (hwa_dma_t *)NULL) {
		dev = hwa_dev;
	} else {
		dev = HWA_DEV(dma);
	}

	if (!dev || !dev->regs) {
		return;
	}

	regs = dev->regs;

	if (dma && dma->channels > 0) {
		channels = dma->channels;
	}

	HWA_BPRINT(b, "%s HWA[%d] registers[%p] offset[0x%04x] channels[%d]\n",
		HWAde, dev->unit, &regs->dma, (uint32)OFFSETOF(hwa_regs_t, dma), channels);
	HWA_BPR_REG(b, dma, corecontrol);
	HWA_BPR_REG(b, dma, corecapabilities);
	HWA_BPR_REG(b, dma, intcontrol);
	HWA_BPR_REG(b, dma, intstatus);
	for (i = 0; i < channels; i++) {
		HWA_BPR_REG_IDX(b, dma, chint, i, status);
		HWA_BPR_REG_IDX(b, dma, chint, i, mask);
	}
	for (i = 0; i < channels; i++) {
		HWA_BPR_REG_IDX(b, dma, chintrcvlazy, i);
	}
	HWA_BPR_REG(b, dma, clockctlstatus);
	HWA_BPR_REG(b, dma, workaround);
	HWA_BPR_REG(b, dma, powercontrol);
	HWA_BPR_REG(b, dma, gpioselect);
	HWA_BPR_REG(b, dma, gpiooutout);
	HWA_BPR_REG(b, dma, gpiooe);
	for (i = 0; i < channels; i++) {
		HWA_BPR_REG_IDX(b, dma, channels, i, tx, control);
		HWA_BPR_REG_IDX(b, dma, channels, i, tx, ptr);
		HWA_BPR_REG_IDX(b, dma, channels, i, tx, addrlow);
		HWA_BPR_REG_IDX(b, dma, channels, i, tx, addrhigh);
		HWA_BPR_REG_IDX(b, dma, channels, i, tx, status0);
		HWA_BPR_REG_IDX(b, dma, channels, i, tx, status1);
		HWA_BPR_REG_IDX(b, dma, channels, i, rx, control);
		HWA_BPR_REG_IDX(b, dma, channels, i, rx, ptr);
		HWA_BPR_REG_IDX(b, dma, channels, i, rx, addrlow);
		HWA_BPR_REG_IDX(b, dma, channels, i, rx, addrhigh);
		HWA_BPR_REG_IDX(b, dma, channels, i, rx, status0);
		HWA_BPR_REG_IDX(b, dma, channels, i, rx, status1);
	}

} // hwa_dma_regs_dump

#endif
#endif /* BCMDBG */

/* Although HWA can use fastdma in PktPgr off mode but it still have 8 bytes
 * alignment limitation.  We never verify it in PktPgr off mode yet.
 * So restrict fastdma only for PktPgr mode.
*/
void // HWA Internal Fast DMA Engines
BCMATTACHFN(hwa_fastdma_attach)(hwa_dev_t *dev)
{
	uint32 i, v32, txbl, rxbl;
	hwa_regs_t *regs;
	hwa_fastdma_t *fastdma;

	HWA_FTRACE(HWAde);

	HWA_ASSERT(dev != (hwa_dev_t*)NULL);

	// Setup locals
	regs = dev->regs;
	fastdma = &dev->fastdma;

	fastdma->channels_max = HWA_FASTDMA_CHANNELS_MAX;
	fastdma->burst_length_max = DMA_BL_512;

	// Has arbitration optino: 0:priority; 1:round ronbin.
	v32 = HWA_RD_REG_NAME(HWAde, regs, common, dmaarbcfg);
	fastdma->arbitration.tx = BCM_GBIT(v32, HWA_COMMON_DMAARBCFG_TXDMAARBCFG);
	fastdma->arbitration.rx = BCM_GBF_REV(v32,
		HWA_COMMON_DMAARBCFG_RXDMAARBCFG, dev->corerev);

	// update DMA arbitration to support Round Robin.
	if (HWA_PP_SLAB_ON()) {
		// Use priority on fast dma channel 6 for 6726B0 when enable slab.
		// Use priority on fast dma channel 0 RX for pageout request.
		fastdma->arbitration.tx = 0xfbf;
		fastdma->arbitration.rx = 0xfbe;
	} else {
		// Use priority on fast dma channel 0 RX for pageout request.
		fastdma->arbitration.tx = 0xfff;
		fastdma->arbitration.rx = 0xffe;
	}

	HWA_PRINT("%s HWA[%d] FASTDMA arbitration<T:0x%x / R:0x%x>\n",
		HWA00, dev->unit, fastdma->arbitration.tx, fastdma->arbitration.rx);

	// Read PCIe configuration
	txbl = pcie_h2ddma_tx_get_burstlen(dev->pciedev);
	rxbl = pcie_h2ddma_rx_get_burstlen(dev->pciedev);
	txbl = MIN(txbl, fastdma->burst_length_max);
	rxbl = MIN(rxbl, fastdma->burst_length_max);
	for (i = 0; i < HWA_FASTDMA_CHANNELS_MAX; i++) {
		fastdma->burst_length[i].tx = txbl;
		fastdma->burst_length[i].rx = rxbl;
	}

	// Print it out
	HWA_PRINT("%s HWA[%d] fastdma channels[%u] max burstlen[%u]\n",
		HWA00, dev->unit, fastdma->channels_max, fastdma->burst_length_max);
	for (i = 0; i < HWA_FASTDMA_CHANNELS_MAX; i++) {
		HWA_PRINT("Ch%02u[T:%u R:%u] ", i,
			fastdma->burst_length[i].tx,
			fastdma->burst_length[i].rx);
		if (i == 5) {
			HWA_PRINT("\n");
		}
	}
	HWA_PRINT("\n");

	// Configure burst length
	// CH-0
	v32 = BCM_SBF(fastdma->burst_length[HWA_FASTDMA_CHANNEL0].tx,
		HWA_COMMON_DMATX0CTRL_DMATX0BL);
	HWA_UPD_REG_ADDR(HWA00, &regs->common.dmatx0ctrl, v32,
		HWA_COMMON_DMATX0CTRL_DMATX0BL);
	v32 = BCM_SBF(fastdma->burst_length[HWA_FASTDMA_CHANNEL0].rx,
		HWA_COMMON_DMARX0CTRL_DMARX0BL);
	HWA_UPD_REG_ADDR(HWA00, &regs->common.dmarx0ctrl, v32,
		HWA_COMMON_DMARX0CTRL_DMARX0BL);
	// CH-1
	v32 = BCM_SBF(fastdma->burst_length[HWA_FASTDMA_CHANNEL1].tx,
		HWA_COMMON_DMATX1CTRL_DMATX1BL);
	HWA_UPD_REG_ADDR(HWA00, &regs->common.dmatx1ctrl, v32,
		HWA_COMMON_DMATX1CTRL_DMATX1BL);
	v32 = BCM_SBF(fastdma->burst_length[HWA_FASTDMA_CHANNEL1].rx,
		HWA_COMMON_DMARX1CTRL_DMARX1BL);
	HWA_UPD_REG_ADDR(HWA00, &regs->common.dmarx1ctrl, v32,
		HWA_COMMON_DMARX1CTRL_DMARX1BL);

	// CH-2
	v32 = BCM_SBF(fastdma->burst_length[HWA_FASTDMA_CHANNEL2].tx,
		HWA_COMMON_DMATX2CTRL_DMATX2BL);
	HWA_UPD_REG_ADDR(HWA00, &regs->common.dmatx2ctrl, v32,
		HWA_COMMON_DMATX2CTRL_DMATX2BL);
	v32 = BCM_SBF(fastdma->burst_length[HWA_FASTDMA_CHANNEL2].rx,
		HWA_COMMON_DMARX2CTRL_DMARX2BL);
	HWA_UPD_REG_ADDR(HWA00, &regs->common.dmarx2ctrl, v32,
		HWA_COMMON_DMARX2CTRL_DMARX2BL);

	// CH-3
	v32 = BCM_SBF(fastdma->burst_length[HWA_FASTDMA_CHANNEL3].tx,
		HWA_COMMON_DMATX3CTRL_DMATX3BL);
	HWA_UPD_REG_ADDR(HWA00, &regs->common.dmatx3ctrl, v32,
		HWA_COMMON_DMATX3CTRL_DMATX3BL);
	v32 = BCM_SBF(fastdma->burst_length[HWA_FASTDMA_CHANNEL3].rx,
		HWA_COMMON_DMARX3CTRL_DMARX3BL);
	HWA_UPD_REG_ADDR(HWA00, &regs->common.dmarx3ctrl, v32,
		HWA_COMMON_DMARX3CTRL_DMARX3BL);

	// CH-4
	v32 = BCM_SBF(fastdma->burst_length[HWA_FASTDMA_CHANNEL4].tx,
		HWA_COMMON_DMATX4CTRL_DMATX4BL);
	HWA_UPD_REG_ADDR(HWA00, &regs->common.dmatx4ctrl, v32,
		HWA_COMMON_DMATX4CTRL_DMATX4BL);
	v32 = BCM_SBF(fastdma->burst_length[HWA_FASTDMA_CHANNEL4].rx,
		HWA_COMMON_DMARX4CTRL_DMARX4BL);
	HWA_UPD_REG_ADDR(HWA00, &regs->common.dmarx4ctrl, v32,
		HWA_COMMON_DMARX4CTRL_DMARX4BL);

	// CH-5
	v32 = BCM_SBF(fastdma->burst_length[HWA_FASTDMA_CHANNEL5].tx,
		HWA_COMMON_DMATX5CTRL_DMATX5BL);
	HWA_UPD_REG_ADDR(HWA00, &regs->common.dmatx5ctrl, v32,
		HWA_COMMON_DMATX5CTRL_DMATX5BL);
	v32 = BCM_SBF(fastdma->burst_length[HWA_FASTDMA_CHANNEL5].rx,
		HWA_COMMON_DMARX5CTRL_DMARX5BL);
	HWA_UPD_REG_ADDR(HWA00, &regs->common.dmarx5ctrl, v32,
		HWA_COMMON_DMARX5CTRL_DMARX5BL);

	// CH-6
	v32 = BCM_SBF(fastdma->burst_length[HWA_FASTDMA_CHANNEL6].tx,
		HWA_COMMON_DMATX6CTRL_DMATX6BL);
	HWA_UPD_REG_ADDR(HWA00, &regs->common.dmatx6ctrl, v32,
		HWA_COMMON_DMATX6CTRL_DMATX6BL);
	v32 = BCM_SBF(fastdma->burst_length[HWA_FASTDMA_CHANNEL6].rx,
		HWA_COMMON_DMARX6CTRL_DMARX6BL);
	HWA_UPD_REG_ADDR(HWA00, &regs->common.dmarx6ctrl, v32,
		HWA_COMMON_DMARX6CTRL_DMARX6BL);

	// CH-7
	v32 = BCM_SBF(fastdma->burst_length[HWA_FASTDMA_CHANNEL7].tx,
		HWA_COMMON_DMATX7CTRL_DMATX7BL);
	HWA_UPD_REG_ADDR(HWA00, &regs->common.dmatx7ctrl, v32,
		HWA_COMMON_DMATX7CTRL_DMATX7BL);
	v32 = BCM_SBF(fastdma->burst_length[HWA_FASTDMA_CHANNEL7].rx,
		HWA_COMMON_DMARX7CTRL_DMARX7BL);
	HWA_UPD_REG_ADDR(HWA00, &regs->common.dmarx7ctrl, v32,
		HWA_COMMON_DMARX7CTRL_DMARX7BL);

	// CH-8
	v32 = BCM_SBF(fastdma->burst_length[HWA_FASTDMA_CHANNEL8].tx,
		HWA_COMMON_DMATX8CTRL_DMATX8BL);
	HWA_UPD_REG_ADDR(HWA00, &regs->common.dmatx8ctrl, v32,
		HWA_COMMON_DMATX8CTRL_DMATX8BL);
	v32 = BCM_SBF(fastdma->burst_length[HWA_FASTDMA_CHANNEL8].rx,
		HWA_COMMON_DMARX8CTRL_DMARX8BL);
	HWA_UPD_REG_ADDR(HWA00, &regs->common.dmarx8ctrl, v32,
		HWA_COMMON_DMARX8CTRL_DMARX8BL);

	// CH-9
	v32 = BCM_SBF(fastdma->burst_length[HWA_FASTDMA_CHANNEL9].tx,
		HWA_COMMON_DMATX9CTRL_DMATX9BL);
	HWA_UPD_REG_ADDR(HWA00, &regs->common.dmatx9ctrl, v32,
		HWA_COMMON_DMATX9CTRL_DMATX9BL);
	v32 = BCM_SBF(fastdma->burst_length[HWA_FASTDMA_CHANNEL9].rx,
		HWA_COMMON_DMARX9CTRL_DMARX9BL);
	HWA_UPD_REG_ADDR(HWA00, &regs->common.dmarx9ctrl, v32,
		HWA_COMMON_DMARX9CTRL_DMARX9BL);

	// CH-10
	v32 = BCM_SBF(fastdma->burst_length[HWA_FASTDMA_CHANNEL10].tx,
		HWA_COMMON_DMATX10CTRL_DMATX10BL);
	HWA_UPD_REG_ADDR(HWA00, &regs->common.dmatx10ctrl, v32,
		HWA_COMMON_DMATX10CTRL_DMATX10BL);
	v32 = BCM_SBF(fastdma->burst_length[HWA_FASTDMA_CHANNEL10].rx,
		HWA_COMMON_DMARX10CTRL_DMARX10BL);
	HWA_UPD_REG_ADDR(HWA00, &regs->common.dmarx10ctrl, v32,
		HWA_COMMON_DMARX10CTRL_DMARX10BL);

	// CH-11
	v32 = BCM_SBF(fastdma->burst_length[HWA_FASTDMA_CHANNEL11].tx,
		HWA_COMMON_DMATX11CTRL_DMATX11BL);
	HWA_UPD_REG_ADDR(HWA00, &regs->common.dmatx11ctrl, v32,
		HWA_COMMON_DMATX11CTRL_DMATX11BL);
	v32 = BCM_SBF(fastdma->burst_length[HWA_FASTDMA_CHANNEL11].rx,
		HWA_COMMON_DMARX11CTRL_DMARX11BL);
	HWA_UPD_REG_ADDR(HWA00, &regs->common.dmarx11ctrl, v32,
		HWA_COMMON_DMARX11CTRL_DMARX11BL);

	if (HWAREV_GE(dev->corerev, 136)) {
		// CH-12: Rx only, added in HWA rev136 (6718A0).
		v32 = BCM_SBF(fastdma->burst_length[HWA_FASTDMA_CHANNEL12].rx,
			HWA_COMMON_DMARX12CTRL_DMARX12BL);
		HWA_UPD_REG_ADDR(HWA00, &regs->common.dmarx12ctrl, v32,
			HWA_COMMON_DMARX12CTRL_DMARX12BL);
	}

	// Config arbitration options.
	v32 = 0U
		| BCM_SBF(fastdma->arbitration.tx, HWA_COMMON_DMAARBCFG_TXDMAARBCFG)
		| BCM_SBF_REV(fastdma->arbitration.rx,
			HWA_COMMON_DMAARBCFG_RXDMAARBCFG, dev->corerev)
		| 0U;
	HWA_WR_REG_NAME(HWA00, regs, common, dmaarbcfg, v32);

	/* Legacy HWA DMA : DMA src to HWA-DMA internal then to dest.
	 * DMA TX/RX SEL: DMA src to dest directly.
	 */
	if (dev->fastdma_en) {
		// dma tx
		v32 = 0U
		| BCM_SBIT(HWA_COMMON_DMATXSEL_FETCH_SWPKTC_WDMATX)
		| BCM_SBIT(HWA_COMMON_DMATXSEL_FETCH_SWPKT_WDMATX)
		| BCM_SBIT(HWA_COMMON_DMATXSEL_FETCH_SCMDQ_WDMATX)
		| BCM_SBIT(HWA_COMMON_DMATXSEL_FETCH_PAGEIN_REQCMD_WDMATX)
		| BCM_SBIT(HWA_COMMON_DMATXSEL_FETCH_PAGEOUT_REQCMD_WDMATX)
		| BCM_SBIT(HWA_COMMON_DMATXSEL_FETCH_PAGEMGR_ALLOC_REQCMD_WDMATX)
		| BCM_SBIT(HWA_COMMON_DMATXSEL_FETCH_PAGEMGR_FREE_REQCMD_WDMATX)
		| BCM_SBIT(HWA_COMMON_DMATXSEL_FETCH_PAGEMGR_FREE_RPH_REQCMD_WDMATX)
		| BCM_SBIT(HWA_COMMON_DMATXSEL_FETCH_FREEP_PACKET_WDMATX)
		| BCM_SBIT(HWA_COMMON_DMATXSEL_FETCH_PHPL_PACKET_WDMATX)
		| BCM_SBIT(HWA_COMMON_DMATXSEL_FETCH_FRC_WITEM_WDMATX)
		| BCM_SBIT(HWA_COMMON_DMATXSEL_FETCH_FRC_FMTTRANS_WDMATX)
		| BCM_SBIT(HWA_COMMON_DMATXSEL_FETCH_WI_MOVE_WDMATX)
		| BCM_SBIT(HWA_COMMON_DMATXSEL_FETCH_CED_MOVE_WDMATX)
		| BCM_SBIT(HWA_COMMON_DMATXSEL_FETCH_RXWI_MOVE_WDMATX)
		| BCM_SBIT(HWA_COMMON_DMATXSEL_FETCH_PAGEINRXPROCESS_WDMATX)
		| 0U;
#ifdef HWA_PKTPGR_PACKING_N_WI
		if (HWAREV_LE(dev->corerev, 137)) {
			// Use round ronbin on fast dma channel 1 TX.
			v32 |= BCM_SBF(2, HWA_COMMON_DMATXSEL_TXDMACFG_RR);
		}
#endif
		HWA_WR_REG_NAME(HWApp, regs, common, dmatxsel, v32);

		// dma rx
		v32 = 0U
		| BCM_SBIT(HWA_COMMON_DMARXSEL_TXD_MAC_WDMARX)
		| BCM_SBIT(HWA_COMMON_DMARXSEL_TXS_MOVE_WDMARX)
		| BCM_SBIT(HWA_COMMON_DMARXSEL_TXP_SWPKT_WDMARX)
		| BCM_SBIT(HWA_COMMON_DMARXSEL_TXP_PKTCHQ_WDMARX)
		| BCM_SBIT(HWA_COMMON_DMARXSEL_PAGEIN_L2D_WDMARX)
		| BCM_SBIT(HWA_COMMON_DMARXSEL_PAGEOUT_L2H_WDMARX)
		| BCM_SBIT(HWA_COMMON_DMARXSEL_UPDATE_PAGEIN_RSPCMD_WDMARX)
		| BCM_SBIT(HWA_COMMON_DMARXSEL_UPDATE_PAGEOUT_RSPCMD_WDMARX)
		| BCM_SBIT(HWA_COMMON_DMARXSEL_UPDATE_PAGEMGR_ALLOC_RSPCMD_WDMARX)
		| BCM_SBIT(HWA_COMMON_DMARXSEL_UPDATE_APKT_PACKET_WDMARX)
		| BCM_SBIT(HWA_COMMON_DMARXSEL_UPDATE_RXAPKT_PACKET_WDMARX)
		| BCM_SBIT(HWA_COMMON_DMARXSEL_UPDATE_STAT_ENG_WDMARX)
		| BCM_SBIT(HWA_COMMON_DMARXSEL_MOVE_D0MGR_WDMARX)
		| BCM_SBIT(HWA_COMMON_DMARXSEL_MOVE_D1MGR_WDMARX)
		| BCM_SBIT(HWA_COMMON_DMARXSEL_MOVE_D11B_WDMARX)
		| BCM_SBIT(HWA_COMMON_DMARXSEL_MOVE_PAGEINRXPROCESS_WDMARX)
		| 0U;
#ifdef HWA_PKTPGR_PACKING_N_WI
		if (HWAREV_LE(dev->corerev, 137)) {
			// Use round ronbin on fast dma channel 1 RX
			v32 |= BCM_SBF_REV(2, HWA_COMMON_DMARXSEL_RXDMACFG_RR, dev->corerev);
		}
#endif
		HWA_WR_REG_NAME(HWApp, regs, common, dmarxsel, v32);
	} else {
		// legacy HWA DMA
		v32 = 0U;
		HWA_WR_REG_NAME(HWApp, regs, common, dmatxsel, v32);
		HWA_WR_REG_NAME(HWApp, regs, common, dmarxsel, v32);
	}

	// FASTDMA channels enabled by default.
	fastdma->enabled = TRUE;
} // hwa_fastdma_attach

/*
 * -----------------------------------------------------------------------------
 * Section: Statistics Register Set Management
 * -----------------------------------------------------------------------------
 */
#define HWA_STATS_BUSY_WAIT_BUSY_BURNLOOP  1024 // burnloop until DMA finishes
static void _hwa_stats_busy_wait(hwa_dev_t *dev);

static void
_hwa_stats_busy_wait(hwa_dev_t *dev)
{
	uint32 v32;
	uint32 is_busy;
	uint32 loop_count = HWA_STATS_BUSY_WAIT_BUSY_BURNLOOP;

	/* Add loop count in case we try to get stats when HWA DMA is dead alreay. */
	v32 = HWA_RD_REG_NAME(HWA00, dev->regs, common, statscontrolreg);
	is_busy = BCM_GBF(v32, HWA_COMMON_STATSCONTROLREG_STARTBUSY);

	while (is_busy && --loop_count) {
		OSL_DELAY(1);
		v32 = HWA_RD_REG_NAME(HWA00, dev->regs, common, statscontrolreg);
		is_busy = BCM_GBF(v32, HWA_COMMON_STATSCONTROLREG_STARTBUSY);
	}

	if (is_busy && loop_count == 0) {
		HWA_ERROR(("%s():HWA[%d] stats is not ready, HWA DMA could be error!\n",
			__FUNCTION__, dev->unit));
	}
} // _hwa_stats_busy_wait

void
hwa_stats_clear(hwa_dev_t *dev, hwa_stats_set_index_t set_idx)
{
	uint32 v32;

	HWA_ASSERT(dev != (hwa_dev_t*)NULL);
	HWA_ASSERT(set_idx < HWA_STATS_SET_INDEX_MAX);
	HWA_FTRACE(HWA00);

	v32 =
		BCM_SBF(set_idx, HWA_COMMON_STATSCONTROLREG_STATSSETIDX) |
		BCM_SBF(1, HWA_COMMON_STATSCONTROLREG_CLEARSTATSSET) |
		BCM_SBF(0, HWA_COMMON_STATSCONTROLREG_COPYSTATSSET) |
		BCM_SBF(0, HWA_COMMON_STATSCONTROLREG_NUMSETS) |
		BCM_SBF(1, HWA_COMMON_STATSCONTROLREG_DMAPCIEDESCTEMPLATENOTPCIE) |
		BCM_SBF(dev->host_coherency,
			HWA_COMMON_STATSCONTROLREG_DMAPCIEDESCTEMPLATECOHERENT) |
		BCM_SBF(0, HWA_COMMON_STATSCONTROLREG_DMAPCIEDESCTEMPLATEADDREXT) |
		BCM_SBF(1, HWA_COMMON_STATSCONTROLREG_DMAHWADESCTEMPLATENOTPCIE);
	HWA_WR_REG_NAME(HWA00, dev->regs, common, statscontrolreg, v32);

	_hwa_stats_busy_wait(dev);
} // hwa_stats_clear

void // Fetch HWA statistics and invoke the callback handler on completion
hwa_stats_copy(hwa_dev_t *dev, hwa_stats_set_index_t set_idx,
	uint32 loaddr, uint32 hiaddr, uint32 num_sets, uint8 clear_on_copy,
	hwa_stats_cb_t hwa_stats_cb, uintptr arg1, uint32 arg2)
{
	uint32 v32;

	HWA_ASSERT(dev != (hwa_dev_t*)NULL);
	HWA_ASSERT(set_idx < HWA_STATS_SET_INDEX_MAX);
	HWA_FTRACE(HWA00);

	HWA_WR_REG_NAME(HWA00, dev->regs, common, statdonglreaddressreg, loaddr);
	HWA_WR_REG_NAME(HWA00, dev->regs, common, statdonglreaddresshireg, hiaddr);

	//        in the Common::StatsControlReg?
	//        By placing dma template in this reg we need to repeatedly set them
	v32 =
		BCM_SBF(set_idx, HWA_COMMON_STATSCONTROLREG_STATSSETIDX) |
		BCM_SBF(clear_on_copy, HWA_COMMON_STATSCONTROLREG_CLEARSTATSSET) |
		BCM_SBF(1, HWA_COMMON_STATSCONTROLREG_COPYSTATSSET) |
		BCM_SBF(num_sets, HWA_COMMON_STATSCONTROLREG_NUMSETS) |
		BCM_SBF(1, HWA_COMMON_STATSCONTROLREG_DMAPCIEDESCTEMPLATENOTPCIE) |
		BCM_SBF(dev->host_coherency,
			HWA_COMMON_STATSCONTROLREG_DMAPCIEDESCTEMPLATECOHERENT) |
		BCM_SBF(0, HWA_COMMON_STATSCONTROLREG_DMAPCIEDESCTEMPLATEADDREXT) |
		BCM_SBF(1, HWA_COMMON_STATSCONTROLREG_DMAHWADESCTEMPLATENOTPCIE);
	HWA_WR_REG_NAME(HWA00, dev->regs, common, statscontrolreg, v32);

	_hwa_stats_busy_wait(dev); // loop until DMA done ... synchronous

	(*hwa_stats_cb)(dev, arg1, arg2);
} // hwa_stats_copy

/*
 * -----------------------------------------------------------------------------
 * Section: Upstream callback handlers
 * -----------------------------------------------------------------------------
 */
// Default HWA noop handler
static int
hwa_callback_noop(void *context, hwa_dev_t *dev, /* const */ hwa_pp_cmd_t *pp_cmd)
{
	HWA_TRACE(("%s(dev<%p>,cmd<%p)\n", __FUNCTION__, dev, pp_cmd));
	return HWA_FAILURE;
} // hwa_callback_noop

void // Register an upper layer upstream callback handler
hwa_register(hwa_dev_t *dev,
	hwa_callback_t cb, void *cb_ctx, hwa_callback_fn_t cb_fn)
{
	dev->handlers[cb].context  = cb_ctx;
	dev->handlers[cb].callback = cb_fn;
} // hwa_register

#if defined(BCMDBG) || defined(HWA_DUMP)
void
BCMPAGEABLEFN(hwa_store_fifoctx)(hwa_dev_t *dev, uint8 *p_hwa_fifoctx_buf, uint16 hwa_fifoctx_size)
{
	uint32 ret;

	// Enable TXFIFO module to avoid invalid access for dump hwa_fifoctx when trap happens.
	ret = hwa_module_request(dev, HWA_MODULE_TXFIFO, HWA_MODULE_ENABLE, TRUE);
	if (ret == (uint32)(-1)) {
		HWA_ERROR(("%s: Failed to enable TXFIFO module during trap handling\n",
			__FUNCTION__));
		return;
	}

	hwa_txfifo_store_fifoctx_dbg(dev, p_hwa_fifoctx_buf, hwa_fifoctx_size);
}
#endif

/*
 * -----------------------------------------------------------------------------
 * Section: HWA Device carrying SW driver state of all HWA blocks.
 * -----------------------------------------------------------------------------
 */
// Global instance of HWA device
hwa_dev_t hwa_dev_g = { .coreid = 0, .corerev = 0 };
hwa_dev_t *hwa_dev = &hwa_dev_g;

struct hwa_dev * // HWA attach, uses global hwa_dev
BCMATTACHFN(hwa_attach)(void *wlc, uint device, osl_t *osh,
	volatile void *regs, si_t *sih, uint unit, enum bustype_e bustype)
{
	int i;
	uint32 v32;
	char *val;
	hwa_dev_t *hwa_dev_local = NULL;
	bool reset_modules = FALSE;

	HWA_TRACE(("\n\n+++++ HWA[%d] ATTACH PHASE BEGIN +++++\n\n", unit));
	HWA_TRACE(("%s HWA[%d]:  attach device<%x> regs<%p> bustype<%u>\n",
		HWA00, unit, device, regs, bustype));

	// Use global hwa_dev
	if (hwa_dev->coreid != 0)
		return hwa_dev;

	hwa_dev_local = hwa_dev;

	memset(hwa_dev_local, 0, sizeof(hwa_dev_t));

	HWA_ASSERT(regs != NULL); // pointer to HWA registers

	// Attach to backplane
	hwa_dev_local->sih = sih;
	if (!hwa_dev_local->sih) {
		goto fail_attach;
	}

	// The slice1 HWA dmp reset is fake on 6719b0, only slice0 HWA dmp reset is valid.
	// Do slice0 HWA dmp reset if it is not done.
	if (HWAREV_IS(hwa_dev_local->corerev, 137) && (OSL_SLICE(osh) == 1)) {
		uint s0_core_idx;

		s0_core_idx = si_findcoreidx_global(hwa_dev_local->sih, HWA_CORE_ID, 0);
		ASSERT(s0_core_idx != BADIDX);

		// Set to slice0 hwa core
		(void) si_setcoreidx(hwa_dev_local->sih, s0_core_idx);
		if (!si_iscoreup(hwa_dev_local->sih)) {
			si_core_reset(hwa_dev_local->sih, 0, 0);
			HWA_PRINT("%s Reset slice0 HWA\n", HWA00);
		}
	}

	// compatibility with B0/DSPS behavior where s0 and s1 DMP resets are
	// coupled.  Clear the bit on C0 (rev141) to decouple the dual-slice DMP
	// persists through DMP reset; must be written before si_core_reset().
	// Slice 0 only.
	if (HWAREV_IS(hwa_dev_local->corerev, 141) && (OSL_SLICE(osh) == 0)) {
		v32 = HWA_RD_REG_NAME(HWA00, (hwa_regs_t *)regs, top, workaround);
		v32 = BCM_CBIT(v32, HWA_TOP_WORKAROUND_WORKAROUNDHI_DMP_CTRL_PWRSEQ);
		HWA_WR_REG_NAME(HWA00, (hwa_regs_t *)regs, top, workaround, v32);
		HWA_PRINT("%s CRBCAHWA-1404 top.workaround<0x%08x>"
			" DMP_CTRL_PWRSEQ[7]<%u>\n", HWA00, v32,
			BCM_GBIT(v32, HWA_TOP_WORKAROUND_WORKAROUNDHI_DMP_CTRL_PWRSEQ));
	}

	// Set back to HWA core
	si_setcore(hwa_dev_local->sih, HWA_CORE_ID, 0);

	if (!si_iscoreup(hwa_dev_local->sih)) {
		si_core_reset(hwa_dev_local->sih, 0, 0);
	}

	// Setup the HWA platform contexts and regs
	hwa_dev_local->wlc = wlc;
	hwa_dev_local->osh = osh;
	hwa_dev_local->regs = regs;
	hwa_dev_local->device = device;
	hwa_dev_local->bustype = bustype;
	hwa_dev_local->unit = unit;

	// Setup the HWA core id and revision
	hwa_dev_local->coreid = si_coreid(hwa_dev_local->sih);
	hwa_dev_local->corerev = si_corerev(hwa_dev_local->sih);

#ifdef HWA_MLO_BUILD
	// Setup mlc_dev
	hwa_dev_local->mlc_dev = (mlc_dev_t*)wlc_mlc_dev(wlc);
#endif /* HWA_MLO_BUILD */

	// For B0 verification.
	// Default values
#ifdef RXCPL4
	hwa_dev_local->rxcpl_inuse = 0;
#endif
	hwa_dev_local->txfifo_apb = 0;
	hwa_dev_local->txstat_apb = 1;
	hwa_dev_local->txfifo_hwupdnext = 0;

	// 0: use legacy HWA dma, 1: use dma tx/rx.
	hwa_dev_local->fastdma_en = 0;
	// A0-TX: needs partial fastdma to WAR BCAFWUCODE-6451
	// A0-RX: needs partial fastdma for Rx throughput turning.
	hwa_dev_local->fastdma_en = 1;  // force enable for PP

	// 0: Read AQM descriptor back, 1: use sotptr and numdec from mac.
	hwa_dev_local->txd_cal_mode = 0;
	hwa_dev_local->txd_cal_mode = 1; // force enable for PP

	// Compile time default D11B ring memory mode; may be overridden at
	// runtime in hwa_config() once host addressing is known.
	hwa_dev_local->d11b_mem = HWA_D11B_MEM;

	// Update from nvram if any.
#ifdef RXCPL4
	if ((val = getvar(NULL, "rxcpl_inuse")) != NULL)
		hwa_dev_local->rxcpl_inuse = bcm_strtoul(val, NULL, 0);
	HWA_ASSERT(hwa_dev_local->rxcpl_inuse < 4);
#endif
	if ((val = getvar(NULL, "txfifo_apb")) != NULL)
		hwa_dev_local->txfifo_apb = bcm_strtoul(val, NULL, 0);
	if ((val = getvar(NULL, "txstat_apb")) != NULL)
		hwa_dev_local->txstat_apb = bcm_strtoul(val, NULL, 0);
	if ((val = getvar(NULL, "txfifo_hwupdnext")) != NULL)
		hwa_dev_local->txfifo_hwupdnext = bcm_strtoul(val, NULL, 0);
#ifndef HWA_TXFIFO_SWUPDNEXT
	// Must to use HW update next for PP
	hwa_dev_local->txfifo_hwupdnext = 1;
#endif

#if defined(BCMHME)
	// MAC DMA FIFO description table location.
	hwa_dev_local->hme_macifs_modes = HWA_HME_MACIFS_NONE;
	hwa_dev_local->hme_macifs_modes |= HWA_HME_MACIFS_RX;
	hwa_dev_local->hme_macifs_modes |= HWA_HME_MACIFS_TX;
	if ((val = getvar(NULL, "hme_macifs_modes")) != NULL)
		hwa_dev_local->hme_macifs_modes = bcm_strtoul(val, NULL, 0);
	// Must to use HME MACIFS offload memory for PP
	hwa_dev_local->hme_macifs_modes = HWA_HME_MACIFS_RX_TX;
#endif /* BCMHME */

	// Use direct interface or APB to update RX DMA
	// 0: direct interface
	// 1: APB
	// RX DMA descriptor base index update must use direct interface
	hwa_dev_local->rxfifo_apb = 0;

	// New DMA Descriptor ring format control.
	hwa_dev_local->dma_idx_unit_mode = HWA_DMA_DESC_BASE_IDX_UPD;
#if defined(HWA_PRX_BUILD)
	if (g_prx_en) {
		HWA_ASSERT(HWA_D11B_USE_SPLIT(hwa_dev_local));
	}
#endif
	// Queue Remap feature need descriptor basis programing.
	HWA_ASSERT(hwa_dev_local->dma_idx_unit_mode == HWA_DMA_DESC_BASE_IDX_UPD);
	HWA_PRINT("%s slab<%d> d11b0_compact<%d>\n",
		HWA00, HWA_PP_SLAB_MODE, HWA_D11B_USE_CMP(hwa_dev_local));

	ASSERT(!((hwa_dev_local->dma_idx_unit_mode == HWA_DMA_DESC_BASE_IDX_UPD) &&
		(hwa_dev_local->rxfifo_apb == 1)));

	HWA_MLO_EXPR({
		if (is_mlo_capable(unit)) {
			hwa_dev_local->mlo_enab = TRUE;
			hwa_dev_local->mlo_unit = mlo_unit(hwa_dev_local->mlc_dev);
			hwa_dev_local->mlo_role = mlo_role(hwa_dev_local->mlc_dev);
			hwa_dev_local->mlo_total = mlo_total(hwa_dev_local->mlc_dev);
		} else {
			hwa_dev_local->mlo_enab = FALSE;
			hwa_dev_local->mlo_unit = MLC_UNIT_INV;
			hwa_dev_local->mlo_role = MLC_ROLE_UNK;
			hwa_dev_local->mlo_total = 0;
		}
	});

	/* Enable HWA VA2PA in Slice 1 so that HWA can get correct DDBM location */
	if (HWAREV_GE(hwa_dev_local->corerev, 137) && (OSL_SLICE(osh) == 1)) {
		/*
		 * Since the slice 1 HWA dmp reset is fake, HWA modules are not reset
		 * after leaving DSPS. Perform reset for each HWA module.
		 */
		if (HWAREV_IS(hwa_dev_local->corerev, 137)) {
			reset_modules = TRUE;
		}

		v32 = 0;
		HWA_WR_REG_NAME(HWA00, hwa_dev_local->regs, top, va_config, v32);
		v32 = SI_SLICE1_ADDR_OFFSET;
		HWA_WR_REG_NAME(HWA00, hwa_dev_local->regs, top, pa_config, v32);
		v32 = (BCM_SBF(4, HWA_TOP_SIZE_BAR_CONFIGL_BARSIZE) |
			BCM_SBIT(HWA_TOP_SIZE_BAR_CONFIGL_VA2PAEN));
		HWA_WR_REG_NAME(HWA00, hwa_dev_local->regs, top, size_bar_configl, v32);
	}

	HWA_PRINT("%s "
#ifdef RXCPL4
		"rxcpl_inuse<%u> "
#endif
		"txfifo_apb<%u> txstat_apb<%u> "
		"txfifo_hwupdnext<%u> txfree<%s>\n",
		HWA00,
#ifdef RXCPL4
		hwa_dev_local->rxcpl_inuse,
#endif
		hwa_dev_local->txfifo_apb, hwa_dev_local->txstat_apb,
		hwa_dev_local->txfifo_hwupdnext,
#ifdef HWA_TXPOST_FREEIDXTX
		"ring");
#else
		"reg");
#endif
	HWA_PRINT("hme_macifs_modes<%d> "
		"d11b_mem<%d> flexible_txlfrag<%d> "
		"fastdma<%d> txd_cal_mode<%d>\n",
		hwa_dev_local->hme_macifs_modes,
		hwa_dev_local->d11b_mem, HWA_PP_FLEXIBLE_TXLFRAG(),
		hwa_dev_local->fastdma_en, hwa_dev_local->txd_cal_mode);

	// Fetch the pcie_ipc object
	hwa_dev_local->pcie_ipc = hnd_get_pcie_ipc();
	// Fetch the pciedev object
	hwa_dev_local->pciedev = pciedev_get_handle();
	hwa_dev_local->dngl = pciedev_dngl(hwa_dev_local->pciedev);

	// Global object is safe for use
	hwa_dev_local->self = hwa_dev_local;

	HWA_TRACE(("%s hwa_dev<%p> size<%d> core id<%x> rev<%u>"
		" device<%x> bustype<%u>\n",
		HWA00, hwa_dev_local,
		(int)sizeof(hwa_dev_t), hwa_dev_local->coreid, hwa_dev_local->corerev,
		hwa_dev_local->device, hwa_dev_local->bustype));

	HWA_ASSERT(hwa_dev_local->coreid  == HWA_CORE_ID); // hnd_soc.h

	v32 = HWA_RD_REG_NAME(HWA00, hwa_dev_local->regs, top, hwahwcap2);
	BCM_REFERENCE(v32);
	HWA_ASSERT(BCM_GBF(v32, HWA_TOP_HWAHWCAP2_HWABLKSPRESENT) ==
		HWA_BLKS_PRESENT);

	// Attach HWA DMA engines/channels
	hwa_dma_attach(hwa_dev_local);

	for (i = 0; i < HWA_CALLBACK_MAX; i++) {
		hwa_register(hwa_dev_local, i, NULL, hwa_callback_noop);
	}

	// Init axi memory base address
	hwa_init_axi_addr(hwa_dev_local);

	// Setup rx register address for each core
	hwa_dev_local->rx_regs[0] = &hwa_dev_local->regs->rx;
#if defined(HWA_MLO_BUILD)
	hwa_dev_local->rx_regs[1] = &hwa_dev_local->regs->mlo_rx;
	hwa_dev_local->rx_regs[2] = &hwa_dev_local->regs->mlo_rx_aap1;
	hwa_dev_local->rx_regs[3] = &hwa_dev_local->regs->mlo_rx_aap2;
#endif /* HWA_MLO_BUILD */

	// Allocate all HWA blocks state

	// HWA1a HWA1b
	if (reset_modules) {
		hwa_module_block_disable_reset(hwa_dev_local, HWA_MODULE_RXCORE0);
		hwa_module_block_disable_reset(hwa_dev_local, HWA_MODULE_RXCORE1);
	}
	hwa_rxpath_attach(hwa_dev_local);

	// HWA3a
	if (reset_modules) {
		hwa_module_block_disable_reset(hwa_dev_local, HWA_MODULE_TXPOST);
	}
	hwa_txpost_attach(hwa_dev_local);

	// HWA3b
	if (reset_modules) {
		hwa_module_block_disable_reset(hwa_dev_local, HWA_MODULE_TXFIFO);
	}
	hwa_txfifo_attach(hwa_dev_local);

	// HWA2b HWA4b
	if (reset_modules) {
		hwa_module_block_disable_reset(hwa_dev_local, HWA_MODULE_CPLENG);
	}
	hwa_cpleng_attach(hwa_dev_local);

	hwa_fastdma_attach(hwa_dev_local); //HWA fast dma

	// HWApp
	if (reset_modules) {
		hwa_module_block_disable_reset(hwa_dev_local, HWA_MODULE_PAGER);
	}
	hwa_pktpgr_attach(hwa_dev_local);

	/* Initialize HWA interrupt core context */
	hwa_intr_core_init(osh, hwa_dev_local->regs, INTR_CORE_FLAG_NONE);

	/* Register HWA primary IRQ handler (@see hwa_isr_primary) */
	hwa_intr_register_primary(osh,
		intr_intmask_for_core(sih, HWA_CORE_ID, 0),
		hwa_isr_primary, hwa_dev_local, NULL, NULL);

	/* Initialize main interrupt group context */
	hwa_intr_group_init(osh, HWA_INTR_MAIN, INTR_GROUP_FLAG_NONE);

	/* Register HWA PktPgr main interrupt handler */
	hwa_intr_register(osh,
		HWA_INTR_MAIN, HWA_COMMON_INTSTATUS_PACKET_PAGER_INTR_MASK,
		hwa_isr_pktpgr, hwa_dev_local, NULL, NULL);

	/* Initialize HWA PktPgr interrupt group context */
	hwa_intr_group_init(osh, HWA_INTR_PAGE, INTR_GROUP_FLAG_SYNC | INTR_GROUP_FLAG_IRQ);

	/* Register HWA PktPgr page interrupt handlers */
	hwa_intr_register_ex(osh, HWA_INTR_PAGE, HWA_PKTPGR_INT_MASK,
		NULL, NULL, hwa_handler_pktpgr_all, hwa_dev_local, SCHEDULER_DEFAULT_INT_PRIORITY,
		SCHEDULER_DEFAULT_INT_QUOTA, NULL, INTR_HANDLER_FLAG_UPDATE);

#if defined(HWA_PRX_BUILD)
	if (g_prx_en) {
		/* Register HWA MPDU RX main interrupt handler */
		hwa_intr_register(osh, HWA_INTR_MAIN, HWA_COMMON_INTSTATUS_RXMPDU_INT_MASK,
			hwa_isr_pairrx, hwa_dev_local, NULL, NULL);

		/* Initialize HWA MPDU RX interrupt group context */
		hwa_intr_group_init(osh, HWA_INTR_RXMPDU,
			INTR_GROUP_FLAG_SYNC | INTR_GROUP_FLAG_IRQ);

		/* Register HWA MPDU RX interrupt handlers. RX[0~3] MPDU mode */
		hwa_intr_register_ex(osh, HWA_INTR_RXMPDU, HWA_RXMPDU_INT_MASK,
			NULL, NULL, hwa_handler_pairrx_all, hwa_dev_local,
			SCHEDULER_DEFAULT_INT_PRIORITY, SCHEDULER_DEFAULT_INT_QUOTA,
			NULL, INTR_HANDLER_FLAG_UPDATE);

		/* Register HWA RxFill interrupt handler. RX[0] MSDU mode */
		hwa_intr_register(osh, HWA_INTR_MAIN, HWA_COMMON_INTSTATUS_D11BDEST0_INT_MASK,
			NULL, NULL, hwa_handler_rxfill, hwa_dev_local);
#if defined(HWA_MLO_BUILD)
		/* Register HWA MLO RX main interrupt handler */
		hwa_intr_register(osh, HWA_INTR_MAIN, HWA_COMMON_INTSTATUS_RX_MLO_INT_MASK,
			hwa_isr_mlo, hwa_dev_local, NULL, NULL);

		/* Initialize HWA MLO RX interrupt group context */
		hwa_intr_group_init(osh, HWA_INTR_RXMLO,
			INTR_GROUP_FLAG_SYNC | INTR_GROUP_FLAG_IRQ);

		/* Register HWA MLO RX interrupt handlers. RX[1~3] MSDU mode  */
		hwa_intr_register_ex(osh, HWA_INTR_RXMLO,
			HWA_COMMON_RXMLOINTMASK_D11BDEST1_INTMASK_MASK,
			NULL, NULL, hwa_handler_mlo_all, hwa_dev_local,
			SCHEDULER_DEFAULT_INT_PRIORITY, SCHEDULER_DEFAULT_INT_QUOTA,
			NULL, INTR_HANDLER_FLAG_UPDATE);
#endif /* HWA_MLO_BUILD */
	} else
#endif /* HWA_PRX_BUILD */
	{
		/* Register HWA RxFill interrupt handler. RX[0] MSDU mode */
		hwa_intr_register(osh, HWA_INTR_MAIN, HWA_COMMON_INTSTATUS_D11BDEST0_INT_MASK,
			NULL, NULL, hwa_handler_rxfill, hwa_dev_local);

#if defined(HWA_MLO_BUILD)
		/* Register HWA MLO RX main interrupt handler */
		hwa_intr_register(osh, HWA_INTR_MAIN, HWA_COMMON_INTSTATUS_RX_MLO_INT_MASK,
			hwa_isr_mlo, hwa_dev_local, NULL, NULL);

		/* Initialize HWA MLO RX interrupt group context */
		hwa_intr_group_init(osh, HWA_INTR_RXMLO,
			INTR_GROUP_FLAG_SYNC | INTR_GROUP_FLAG_IRQ);

		/* Register HWA MLO RX interrupt handlers. RX[1~3] MSDU mode  */
		hwa_intr_register_ex(osh, HWA_INTR_RXMLO,
			HWA_COMMON_RXMLOINTMASK_D11BDEST1_INTMASK_MASK,
			NULL, NULL, hwa_handler_mlo_all, hwa_dev_local,
			SCHEDULER_DEFAULT_INT_PRIORITY, SCHEDULER_DEFAULT_INT_QUOTA,
			NULL, INTR_HANDLER_FLAG_UPDATE);
#endif /* HWA_MLO_BUILD */
	}

#ifdef HWA_FATAL_REINIT_BUILD
	/* Create the deferred-fatal-error worklet.  It is scheduled by
	 * hwa_pktpgr_fatal_error() and calls hwa_wlc_fatal_reinit() once
	 * the current call stack has fully unwound.
	 */
	hwa_dev_local->fatal_worklet = worklet_create(hwa_dev_local->osh,
		hwa_fatal_worklet_fn, hwa_dev_local);
	if (hwa_dev_local->fatal_worklet == NULL) {
		HWA_ERROR(("%s HWA[%d] fatal_worklet creation failed\n", HWA00,
			hwa_dev_local->unit));
		goto fail_attach;
	}
#endif /* HWA_FATAL_REINIT_BUILD */

	HWA_TRACE(("\n\n----- HWA ATTACH PHASE DONE -----\n\n"));

	((wlc_info_t *)wlc)->pub->hwarev = hwa_dev_local->corerev;
	((wlc_info_t *)wlc)->pub->_hwa = TRUE;

#if defined(BCMDBG)
	wlc_dump_add_fns(wlc, "hwa", hwa_wl_dump, NULL, hwa_dev_local);
#else
	wlc_dump_add_fns(wlc, "hwa", hwa_wl_dump_ext, NULL, hwa_dev_local);
#endif
	return HWA_DEVP(TRUE);

fail_attach:

	hwa_detach(hwa_dev_local);
	HWA_WARN(("HWA[%d] Attach failure\n", unit));
	HWA_ASSERT(0);

	return HWA_DEV_NULL;
} // hwa_attach

void
BCMATTACHFN(hwa_detach)(struct hwa_dev *dev)
{
	if (dev == HWA_DEV_NULL) {
		return;
	}

	HWA_TRACE(("\n\n+++++ HWA[%d] DETACH PHASE BEGIN +++++\n\n", dev->unit));

	/* Deinitialize interrupt core context */
	hwa_intr_core_deinit(dev->osh);

	hwa_rxpath_detach(&dev->rxpath); // HWA1a HWA1b

	hwa_txpost_detach(&dev->txpost); // HWA3a
	hwa_txfifo_detach(&dev->txfifo); // HWA3b

	hwa_cpleng_detach(&dev->cpleng); // HWA2b HWA4b

	hwa_pktpgr_detach(&dev->pktpgr); // HWApp

#ifdef HWA_FATAL_REINIT_BUILD
	if (dev->fatal_worklet != NULL) {
		worklet_destroy(dev->fatal_worklet);
		dev->fatal_worklet = NULL;
	}
#endif /* HWA_FATAL_REINIT_BUILD */

	hwa_osl_detach(dev);

	((wlc_info_t *)dev->wlc)->pub->_hwa = FALSE;

	HWA_TRACE(("\n\n----- HWA[%d] DETACH PHASE DONE -----\n\n", dev->unit));

	/* Reset coreid so hwa_attach() does not mistake the stale global for a live device */
	dev->coreid = 0;
} // hwa_detach

/*
 * Based on MLO role and PUQ support, configuring HME size for
 * HWA HME users MACIFS, PKTPGR
 *
 * Implementation Caveat: For MLO role, Query MLO IPC TLV (mlo_role_peek())
 * instead of mlc_dev::mlo_unit as mlc device may not be attached
 */
void
BCMATTACHFN(hwa_bind_hme)(void)
{
	uint32 pages, item_size, items_max, align_bits, bound_bits, flags;

	// Setup HME attributes for MACIF user
	item_size  = 0U;
	items_max  = 0U;
	align_bits = PCIE_IPC_HME_ALIGN_BITS;
	/* No dedicated S2P user registered and
	 * generic S2P services doesn't need boundary limits.
	 */
	bound_bits = 0;
	flags      = PCIE_IPC_HME_FLAG_PRIVATE
			| PCIE_IPC_HME_FLAG_ALIGNED | PCIE_IPC_HME_FLAG_SBTOPCIE
			| PCIE_IPC_HME_FLAG_DMA_XFER | PCIE_IPC_HME_FLAG_SGMT;

	pages      = PCIE_IPC_HME_PAGES(HME_USER_MACIFS_BYTES);

	HWA_MLO_EXPR({
		/* MLO MAP/AAP allocate additional memory for MLO PUQs */
		if (hme_cap(HME_USER_MAPIFS)) {
			if ((mlo_role_peek() == MLC_ROLE_MAP) ||
				(bhm_map_enab() && (mlo_role_peek() == MLC_ROLE_AAP))) {
				hme_attach_mgr(HME_USER_MAPIFS,
					PCIE_IPC_HME_PAGES(HME_USER_MACIFS_BYTES_MAP -
						HME_USER_MACIFS_BYTES), item_size, items_max,
					HME_MGR_SGMT, align_bits, bound_bits, flags,
					HME_CLASS_HWC, SBTOPCIE_USR_SYS);
			}
		} else {
			/* allocate MLO PUQs for MAP from MACIFS if MAPIFS is not supported */
			if (mlo_role_peek() == MLC_ROLE_MAP) {
				pages = PCIE_IPC_HME_PAGES(HME_USER_MACIFS_BYTES_MAP);
			}
		}
	});

	hme_attach_mgr(HME_USER_MACIFS, pages, item_size, items_max,
	               HME_MGR_SGMT, align_bits, bound_bits, flags,
	               HME_CLASS_HWC, SBTOPCIE_USR_SYS);

	// Setup HME attributes for PKTPGR user
	flags      = PCIE_IPC_HME_FLAG_PRIVATE
			| PCIE_IPC_HME_FLAG_ALIGNED | PCIE_IPC_HME_FLAG_SBTOPCIE
			| PCIE_IPC_HME_FLAG_DMA_XFER;

	pages	   = PCIE_IPC_HME_PAGES(HWA_PKTPGR_HME_SIZE);

	HWA_MLO_EXPR({
		/* default MLO MAP requires more memory */
		if (mlo_is_default_map()) {
			pages = PCIE_IPC_HME_PAGES(HWA_PKTPGR_HME_SIZE_MAP);
		}
	});

	hme_attach_mgr(HME_USER_PKTPGR, pages, item_size, items_max,
		HME_MGR_SGMT, align_bits, bound_bits, flags,
		HME_CLASS_HWC, SBTOPCIE_USR_SYS);

} // hwa_bind_hme

uint8
hwa_hme_macifs_modes(struct hwa_dev *dev)
{
#ifdef BCMHME
	if (hme_cap(HME_USER_MACIFS)) {
		return dev->hme_macifs_modes;
	}
#endif

	return HWA_HME_MACIFS_NONE;
}

void
hwa_dma_idx_unit_mode_init(struct hwa_dev *dev)
{
	uint32 v32;

	// New DMA Descriptor ring format control.
	// 1: descriptor basis on Index programmed for the Decriptor ring.
	// 0: byte basis on Index programmed for the Decriptor ring.
	v32 = BCM_SBF(dev->dma_idx_unit_mode, _MLO_CTL_DMA_IDX_UNIT_MODE);
	HWA_UPD_REG_ADDR(HWA1b, &dev->mac_regs->mlo_ctl, v32,
		_MLO_CTL_DMA_IDX_UNIT_MODE);

	// Queue Remap feature need descriptor basis programing.
	// mlo_ctl:qremap_mode_en, the Queue Remap feature enable.
	v32 = BCM_SBIT(_MLO_CTL_QREMAP_MODE_EN);
	HWA_UPD_REG_ADDR(HWA1b, &dev->mac_regs->mlo_ctl, v32,
		_MLO_CTL_QREMAP_MODE_EN);
}

void // HWA CONFIG PHASE
BCMPAGEABLEFN(hwa_config)(struct hwa_dev *dev)
{
	uint32 v32, sw_pkt32_cap;
	/*
	 * use an 'int' for splithdr since it's a constant local for dongle
	 * builds. coverity only allows ints to be used as constant locals.
	 */
	int splithdr;
	hwa_regs_t *regs;

	HWA_TRACE(("\n\n+++++ HWA[%d] CONFIG PHASE BEGIN +++++\n\n", dev->unit));
	HWA_FTRACE(HWA00);

	HWA_ASSERT(dev != (hwa_dev_t*)NULL);
	regs = dev->regs;

#if defined(BCMHME)
	// Update HMExtension info to WL.
	if (HWA_HME_MACIFS_EN(dev)) {
		int freesz;
		uint16 sgmt_avail;
		pcie_ipc_hme_sgmt_t hme_sgmt, *hme_sgmt_p;
		haddr64_t sgmt_addr64;

		// Get all HME MACIFS memory
		freesz = hme_free(HME_USER_MACIFS);
		if (freesz <= 0) {
			HWA_ERROR(("%s Invalid HME MACIFS free size %d\n", HWA00, freesz));
			HWA_ASSERT(0);
			return;
		}

		sgmt_avail = hme_sgmt_avail(HME_USER_MACIFS);
		if (sgmt_avail) {
			hme_sgmt_p = hme_sgmts(HME_USER_MACIFS);
		} else {
			hme_sgmt_p = &hme_sgmt;
			hme_sgmt_p->bytes = freesz;
			sgmt_addr64 = hme_get(HME_USER_MACIFS, freesz);
			HADDR64_SET(hme_sgmt_p->haddr64, sgmt_addr64);
			sgmt_avail = 1;
		}
		if (hwa_wl_hme_macifs_upd(dev, hme_sgmt_p, sgmt_avail) != BCME_OK) {
			HWA_ERROR(("%s HWA WL HME update failure\n", HWA00));
			HWA_ASSERT(0);
			return;
		}

#if defined(HWA_MLO_BUILD)
		if (!hme_cap(HME_USER_MAPIFS)) {
			hwa_wl_hme_map_macifs_upd(dev, NULL, 0);
		} else if ((mlo_role_peek() == MLC_ROLE_MAP) ||
			(bhm_map_enab() && (mlo_role_peek() == MLC_ROLE_AAP))) {
			// Get all HME MAPIFS memory
			freesz = hme_free(HME_USER_MAPIFS);
			if (freesz <= 0) {
				HWA_ERROR(("%s Invalid HME MACIFS free size %d\n", HWA00, freesz));
				HWA_ASSERT(0);
				return;
			}

			sgmt_avail = hme_sgmt_avail(HME_USER_MAPIFS);
			if (sgmt_avail) {
				hme_sgmt_p = hme_sgmts(HME_USER_MAPIFS);
			} else {
				hme_sgmt_p = &hme_sgmt;
				hme_sgmt_p->bytes = freesz;
				sgmt_addr64 = hme_get(HME_USER_MAPIFS, freesz);
				HADDR64_SET(hme_sgmt_p->haddr64, sgmt_addr64);
				sgmt_avail = 1;
			}
			if (hwa_wl_hme_map_macifs_upd(dev, hme_sgmt_p, sgmt_avail) != BCME_OK) {
				HWA_ERROR(("%s HWA WL HME MAP update failure\n", HWA00));
				HWA_ASSERT(0);
				return;
			}
		}
#endif /* HWA_MLO_BUILD */
	}
#endif /* BCMHME */

	// Ensure Host has advertised capability in pcie_ipc structure
	HWA_ASSERT(dev->pcie_ipc != (struct pcie_ipc *)NULL);

	HWA_ERROR(("%s Host advertized capabilities<0x%08x>\n", HWA00, dev->pcie_ipc->hcap1));

	dev->macif_placement = HWA_MACIF_IN_DNGLMEM; // Always in device memory
	dev->macif_coherency = HWA_HW_COHERENCY;	 // Always HW coherent

	// Determine Host coherency model using host advertised capability
	dev->host_coherency =
		(dev->pcie_ipc->hcap1 & PCIE_IPC_HCAP1_HW_COHERENCY) ?
		HWA_HW_COHERENCY : HWA_SW_COHERENCY;
	// Note: Dongle CPU complex is always assumed to be HW coherent.

	if (dev->pcie_ipc->hcap1 & PCIE_IPC_HCAP1_ADDR64) {
		dev->host_addressing = HWA_64BIT_ADDRESSING;
		dev->host_physaddrhi = HWA_INVALID_HIADDR;
	} else {
		dev->host_addressing = HWA_32BIT_ADDRESSING;
		dev->host_physaddrhi = // Use fixed HI address provided by Host
			HWA_HOSTADDR64_HI32(dev->pcie_ipc->host_physaddrhi);
	}

	// Compact32 D11B0 ring mode assumes every host packet buffer's physical
	// address hi bits equal the d11bdest ring's hi address. That assumption
	// only holds when the host uses 32bit addressing. Only upgrade chips
	// that are already compiled for SPLIT mode; leave DGL/AXI/HME untouched.
	if ((dev->d11b_mem == HWA_D11B_SPLIT) &&
		(dev->host_addressing == HWA_32BIT_ADDRESSING)) {
		dev->d11b_mem = HWA_D11B_CMP;
	}

	dev->pcie_ipc_rings = // fetch the ring info passed via the pcie_ipc
		HWA_UINT2PTR(pcie_ipc_rings_t, dev->pcie_ipc->rings_daddr32);
	HWA_ASSERT(dev->pcie_ipc_rings != (pcie_ipc_rings_t*)NULL);

	HWA_ASSERT((dev->pcie_ipc->hcap1 & PCIE_IPC_HCAP1_ACWI) != 0);
	dev->wi_aggr_cnt = HWA_PCIEIPC_WI_AGGR_CNT; // WI format aggregation cnt
	HWA_TRACE(("%s wi_aggr_cnt<%u>\n", HWA00, dev->wi_aggr_cnt));

	HWA_ASSERT((dev->pcie_ipc->flags & PCIE_IPC_FLAGS_DMA_INDEX) != 0);
	v32 = HWA_RD_REG_NAME(HWA00, regs, common, intr_control);
#ifndef PCIE_HBQD /* 16bit dmaindex firmware target build */
	HWA_ASSERT((dev->pcie_ipc->flags & PCIE_IPC_FLAGS_2BYTE_INDICES) != 0);
	v32 |= BCM_SBIT(HWA_COMMON_INTR_CONTROL_HOST_2BYTE_INDEX);
#endif /* !PCIE_HBQD */
	v32 |= BCM_SBF(dev->host_coherency, HWA_COMMON_INTR_CONTROL_TEMPLATE_COHERENT);
	HWA_WR_REG_NAME(HWA00, regs, common, intr_control, v32);

	splithdr = 1U; // PCIE FD uses split header and data, later in host memory.
	sw_pkt32_cap = 0U;  // Must be 64bit mode in PKTPGR

	if (dev->pcie_ipc->hcap1 & PCIE_IPC_HCAP1_LIMIT_BL) {
		hwa_dma_rx_burstlen_adjust(&dev->dma);
	}

	HWA_TRACE(("%s macif<%s:%s> coh<%s> haddr<%s> hi32<0x%08x>\n",
		HWA00,
		(dev->macif_placement == HWA_MACIF_IN_DNGLMEM) ? "DNGL" : "HOST",
		(dev->macif_coherency == HWA_HW_COHERENCY) ? "HW" : "SW",
		(dev->host_coherency == HWA_HW_COHERENCY) ? "HW" : "SW",
		(dev->host_addressing == HWA_64BIT_ADDRESSING) ? "64b" : "32b",
		dev->host_physaddrhi));

	// Configure the min threshold beyond which stalls are counted
	v32 = BCM_SBF(HWA_STATISTICS_MIN_BUSY,
	              HWA_COMMON_STATMINBUSYTIMEREG_STATSMINBUSYTIME);
	HWA_WR_REG_NAME(HWA00, regs, common, statminbusytimereg, v32);

	/*
	 * Configure whether 32bit or 64bit addresses will be specified
	 * The below complexity is intentionally introduced to significantly reduce
	 * the latency for HWA3b to promptly flush from Overflow queues to TxFIFO.
	 * This operation is deadline driven and address compression to reduce the
	 * size of a SW Tx packet (3b) is required. Memory savings is secondary.
	 *
	 *      -------------------------------------------------------------
	 *      |    capabilities    |      |  HWA3b SW Pkt Address fields  |
	 *      |sw_pkt32 | data_buf | MODE | pkt_next | hdr_buf | data_buf |
	 *      |---------|----------|------|----------|---------|----------|
	 *      |  0~     |     1*   |  FD* |    32b~  |   64b   |   64b    |
	 *      |  1      |     1*   |  FD* |    32b   |   32b   |   64b    |
	 *      |  0~     |     0    |  NIC |    64b~  |   64b   |    -     |
	 *      |  1      |     0    |  NIC |    32b   |   32b   |    -     |
	 *      -------------------------------------------------------------
	 *
	 * FD Mode:
	 * - data_buf_cap is always 1, implying a 64b data_buf_addr resides in host.
	 * - pkt_next is always 32b as dongle always uses 32bit addressing.
	 * - sw_pkt32_cap controls only hdr_buf_addr
	 *
	 * NIC Mode:
	 * - data_buf_cap is always 0 and SW Pkt does not have a data_buf_addr field
	 * - sw_pkt32_cap setting controls size of pkt_next and hdr_buf_addr
	 *
	 * When 32bit host addressing is enabled, a fixed hiaddr will be used to
	 * configure various descriptors.
	 */
	v32 = (0U
		| BCM_SBIT(HWA_COMMON_HWA2HWCAP_HWPPSUPPORT)
		| BCM_SBF((HWA_D11B_USE_CMP(dev) ? 1 : 0),
			HWA_COMMON_HWA2HWCAP_PCIE_IPC_PKT_ADDR32_D11B)
		| BCM_SBF(splithdr, HWA_COMMON_HWA2HWCAP_DATA_BUF_CAP)
		| BCM_SBF(dev->host_addressing,
		          HWA_COMMON_HWA2HWCAP_PCIE_IPC_PKT_ADDR32_CAP)
		| BCM_SBF(sw_pkt32_cap, HWA_COMMON_HWA2HWCAP_SWPKT_ADDR32_CAP));
	HWA_WR_REG_NAME(HWA00, regs, common, hwa2hwcap, v32);

	// In NIC mode, setting pcieipc pkt high32 has no effect.

	// For TxFifo
	if (splithdr)
		v32 = 0;
	else
		v32 = dev->host_physaddrhi;
	HWA_WR_REG_NAME(HWA00, regs, common, hwa2swpkt_high32_pa, v32);

	// For RxFill
	v32 = dev->host_physaddrhi;
	HWA_WR_REG_NAME(HWA00, regs, common, hwa2pciepc_pkt_high32_pa, v32);

	hwa_rxpost_preinit(&dev->rxpost);
	hwa_rxfill_preinit(&dev->rxfill);
	hwa_txpost_preinit(&dev->txpost);

	// PKTPGR: preinit (HDBM/DDBM memory + baseline HW registers)
	hwa_pktpgr_preinit(&dev->pktpgr);

	HWA_TRACE(("\n\n----- HWA[%d] CONFIG PHASE DONE -----\n\n", dev->unit));
} // hwa_config

void // HWA INIT PHASE
hwa_init(hwa_dev_t *dev)
{
	uint32 v32;

	HWA_TRACE(("\n\n+++++ HWA[%d] INIT PHASE BEGIN +++++\n\n", dev->unit));
	HWA_FTRACE(HWA00);

	HWA_ASSERT(dev != (hwa_dev_t*)NULL);
	HWA_ASSERT(dev->regs != (hwa_regs_t*)NULL);

	v32 = 0U; // Disable module clk gating

	HWA_WR_REG_NAME(HWA00, dev->regs, common, module_clkgating_enable, v32);

	v32 = HWA_RD_REG_NAME(HWA00, dev->regs, common, module_clkext);
	HWA_ASSERT(v32 >= 3);

	// Enable clk to all blocks - not using hwa_module_request()
	v32 = 0U
		| BCM_SBF(1, HWA_COMMON_MODULE_CLK_ENABLE_BLOCKRXCORE0_CLKENABLE)
		| BCM_SBF(1, HWA_COMMON_MODULE_CLK_ENABLE_BLOCKRXBM_CLKENABLE)
		| BCM_SBF(1, HWA_COMMON_MODULE_CLK_ENABLE_BLOCKCPL_CLKENABLE)
		| BCM_SBF(1, HWA_COMMON_MODULE_CLK_ENABLE_BLOCK3A_CLKENABLE)
		| BCM_SBF(1, HWA_COMMON_MODULE_CLK_ENABLE_BLOCK3B_CLKENABLE)
		| BCM_SBF(1, HWA_COMMON_MODULE_CLK_ENABLE_PAGER_CLKENABLE)
		HWA_MLO_EXPR(
			| BCM_SBF(1, HWA_COMMON_MODULE_CLK_ENABLE_BLOCKRXCORE1_CLKENABLE)
			| BCM_SBF(1, HWA_COMMON_MODULE_CLK_ENABLE_BLOCKRXCORE2_CLKENABLE)
			| BCM_SBF(1, HWA_COMMON_MODULE_CLK_ENABLE_BLOCKRXCORE3_CLKENABLE)
			| BCM_SBF(1, HWA_COMMON_MODULE_CLK_ENABLE_BLOCKRXCORE4_CLKENABLE))
		| BCM_SBF(1, HWA_COMMON_MODULE_CLK_ENABLE_BLOCKSTATISTICS_CLKENABLE);

	// MAP set share_req to own the Rx Core1~Core3.
	HWA_MLO_EXPR({
		if ((HWACOMBO(dev->corerev) && (dev->mlo_role == MLC_ROLE_MAP)) ||
			(HWAREV_IS(dev->corerev, 137) &&
			(mlc_dualcore_mode(dev->mlc_dev) == DUALCORE_B))) {
			v32 |= BCM_SBF(1, HWA_COMMON_MODULE_CLK_ENABLE_SHARE_REQ);
		}
	});

	HWA_WR_REG_NAME(HWA00, dev->regs, common, module_clk_enable, v32);

	// MAP spinwait for share_grant
	HWA_MLO_EXPR({
		if ((HWACOMBO(dev->corerev) && (dev->mlo_role == MLC_ROLE_MAP)) ||
			(HWAREV_IS(dev->corerev, 137) &&
			(mlc_dualcore_mode(dev->mlc_dev) == DUALCORE_B))) {
			SPINWAIT(!BCM_GBIT(HWA_RD_REG_NAME(HWA00, dev->regs, common,
				module_clkavail), HWA_COMMON_MODULE_CLKAVAIL_SHARE_GRANT),
				HWA_MODULE_SHARE_GRANT_WAIT_US);

			v32 = HWA_RD_REG_NAME(HWA00, dev->regs, common, module_clkavail);
			if (!BCM_GBIT(v32, HWA_COMMON_MODULE_CLKAVAIL_SHARE_GRANT)) {
				HWA_ERROR(("HWA[%d]:%s: Cannot grant share mlo rxcores\n",
					dev->unit, __FUNCTION__));
				hwa_macdbg_dump(dev);
				OSL_SYS_HALT();
			}
		}
	});

	// PKTPGR use HDBM and DDBM configured in hwa_pktpgr.c

	// Initialize all blocks
	hwa_rxpost_init(&dev->rxpost);
	hwa_rxfill_init(&dev->rxfill);

	hwa_txpost_init(&dev->txpost);
	hwa_txfifo_init(&dev->txfifo);

	hwa_cpleng_init(&dev->cpleng);

	hwa_pktpgr_init(&dev->pktpgr);

	dev->inited = TRUE;

	HWA_TRACE(("\n\n----- HWA[%d] INIT PHASE DONE -----\n\n", dev->unit));
} // hwa_init

void // HWA DEINIT PHASE
hwa_deinit(hwa_dev_t *dev)
{

	HWA_TRACE(("\n\n+++++ HWA DEINIT PHASE BEGIN +++++\n\n"));
	HWA_FTRACE(HWA00);

	HWA_ASSERT(dev != (hwa_dev_t*)NULL);

	hwa_rxfill_deinit(&dev->rxfill);
	hwa_rxpost_deinit(&dev->rxpost);

	/* Make sure all rxstatus are updated */
	hwa_rxpath_flush_rxcomplete(dev);
	hwa_txfifo_deinit(&dev->txfifo);
	hwa_txpost_deinit(&dev->txpost);

	hwa_cpleng_deinit(&dev->cpleng);

	hwa_pktpgr_deinit(&dev->pktpgr);

	HWA_TRACE(("\n\n----- HWA[%d] DEINIT PHASE DONE -----\n\n", dev->unit));
}

#ifdef HWA_FATAL_REINIT_BUILD
/**
 * hwa_resource_reclaim() - drain SW queues and PKTPGR lbuf pools before deinit
 *
 * Must be called BEFORE hwa_deinit() in hwa_reinit() so that the pager and
 * completion engine are still active when the drain functions run.
 * hwa_txpost_resource_drain() and the DDBM queue drain helpers all require the
 * pageout ring / cpleng to be alive.
 *
 * By the time this function is entered, wlc_flushqueues() has already called
 * hwa_txfifo_disable_prep() to stop the pageout ring and
 * hwa_txfifo_dma_reclaim() to drain it via
 * hwa_pktpgr_pageout_ring_shadow_reclaim().  This is true for both the fatal
 * and non-fatal reinit paths, so hwa_pktpgr_pageout_wait_to_finish() is not
 * needed here.
 *
 * RX/TX HWA FIFO DMA resources are reclaimed separately by
 * hwa_rxpath_dma_reclaim() and hwa_txfifo_dma_reclaim() on the WLC bmac path.
 *
 * Does not disable HWA blocks, issue block_reset, or reconfigure registers;
 * callers handle module reset and subsequent hwa_pktpgr_hw_config() / hwa_init().
 */
static void
hwa_resource_reclaim(hwa_dev_t *dev)
{
	HWA_FTRACE(HWA00);
	HWA_ASSERT(dev != (hwa_dev_t*)NULL);

	HWA_TRACE(("\n\n+++++ HWA[%d] RESOURCE RECLAIM BEGIN +++++\n\n", dev->unit));

	/*
	 * NOTE: No HWA module_disable / block_reset here; caller calls hwa_deinit()
	 * then hwa_datapath_module_reset() after this function returns.
	 */

	/*
	 * Pre-condition: the PageOutReq ring must be stopped and all in-flight
	 * pageout entries drained before hwa_resource_reclaim().
	 *   - Normal reinit: guaranteed by hwa_txfifo_disable_prep() +
	 *     hwa_txfifo_dma_reclaim() called from the WLC flush path.
	 *   - Fatal reinit: guaranteed by hwa_pktpgr_fatal_error(), which stops
	 *     both rings and resets pgo_req to 0 before scheduling the worklet.
	 */
	HWA_ASSERT(isset(&dev->pktpgr.req_ring_stop_bmp, hwa_pktpgr_pageout_req_ring));
	HWA_ASSERT(dev->pktpgr.pgo_req <= 0);

	/* Reclaim or wait for TxPost in-flight V2R work items before flushing
	 * WLC TX queues.  On fatal reinit, hwa_txpost_v2r_reclaim() sends TXCPL
	 * for all stuck WIs and restores the hbm_avail_sw credit.  On normal
	 * reinit, waits for any in-flight page-in to complete.
	 */
	hwa_txpost_resource_drain(dev);

	/*
	 * WLC TX: drain primary queue first, then per-SCB AMPDU / NAR / PS paths so
	 * in-flight TX does not keep pager-backed lbufs after PKTPGR pool reclaim below.
	 * HWA RX/TX FIFO DMA reclaim (rings, posted buffers) is not done here; it runs in
	 * hwa_rxpath_dma_reclaim() and hwa_txfifo_dma_reclaim() from the WLC HWA DMA path.
	 */
	wlc_tx_flush_primary_queue(dev->wlc);
	wlc_tx_flush_all_scbs_ampdu_nar_ps(dev->wlc);

	/* PKTPGR: recycle rxlbufpool / txlbufpool (and pqplbufpool when applicable).
	 * This calls hwa_pktpgr_free_tx / hwa_pktpgr_free_rx via PageMgr commands,
	 * which generates new d2h TX status and rxcomplete entries.  The flush and
	 * drain calls below must run afterwards to process those completions.
	 */
	hwa_pktpgr_lbufpools_reclaim(dev);

	/* Flush all queues populated by the reclaim above.  Leaving any d2h or
	 * rxcple entry generated by the pool reclaim above unprocessed causes
	 * duplicate-DDBM errors.
	 *
	 * TX: hwa_wl_flush_all() drains the d2h TX status queue through
	 *   wl_flush_queues -> pciedev_flush_chained_pkts ->
	 *   pciedev_send_d2h_txs, freeing all TX DDBMs held by queued TXS
	 *   packets.  hwa_txcple_d2h_txs_drain() then polls until the PSPL
	 *   d2h_txs_pqc HBM queue is fully drained.
	 *
	 * RX: hwa_wl_reclaim_rx_packets() flushes AMSDU and AMPDU-Rx reorder
	 *   queues.  hwa_rxpath_flush_rxcomplete() then flushes pciedev rxcpl
	 *   and makes one pass of hwa_rxcple_wi_add_from_host().
	 *   hwa_rxcple_cwi_drain() polls until the PSPL rxcple_cwi_pqc HBM
	 *   queue is fully drained.
	 */
	hwa_wl_flush_all(dev);
#ifdef HWA_PKTPGR_PCIEDEV_D2H_TXS_USE_PSPL
	hwa_txcple_d2h_txs_pre_reinit(dev);
#endif /* HWA_PKTPGR_PCIEDEV_D2H_TXS_USE_PSPL */
	hwa_wl_reclaim_rx_packets(dev);
	hwa_rxpath_flush_rxcomplete(dev);
#ifdef HWA_PKTPGR_RXCPLE_CWI_USE_PSPL
	/* Flush the pending CWI DBMs to HDBM and skip the drain.  Waiting for
	 * the host to consume the RXCPL ring in hwa_rxcple_cwi_drain() times out
	 * after ~10 s (HWA_FSM_IDLE_POLLLOOP * 10 us) when the host is slow.
	 * The stale HDBM chain in rxcple_cwi_pqc is recovered by
	 * hwa_rxcple_cwi_pqc_recover() after hwa_enable() in hwa_reinit().
	 */
	hwa_rxcple_cwi_pre_reinit(dev);
#endif /* HWA_PKTPGR_RXCPLE_CWI_USE_PSPL */

	/* SPP TXP/TXS/RXP and HWA-internal RX pagein inflight counters are reset
	 * on fatal reinit in hwa_pktpgr_deinit(), which the caller invokes (via
	 * hwa_deinit()) right after this function returns -- see the comment
	 * there for why the reset must wait until after this full drain.
	 */

	HWA_TRACE(("\n\n----- HWA[%d] RESOURCE RECLAIM DONE -----\n\n", dev->unit));
}

/**
 * hwa_datapath_module_reset() - Clear module_enable then per-block module reset
 *
 * Targets HWA3a (txpost), HWA3b (txfifo), and HWAPP (pager). Re-enable is left
 * to the caller (e.g. hwa_enable()).
 */
static void
hwa_datapath_module_reset(hwa_dev_t *dev)
{
	HWA_FTRACE(HWA00);
	HWA_ASSERT(dev != (hwa_dev_t *)NULL);

	HWA_TRACE(("HWA[%d] datapath module disable / reset\n", dev->unit));

	hwa_module_block_disable_reset(dev, HWA_MODULE_TXPOST);
	hwa_module_block_disable_reset(dev, HWA_MODULE_TXFIFO);
	hwa_module_block_disable_reset(dev, HWA_MODULE_PAGER);
}

/**
 * hwa_reinit_reset() - full reinit sequence for platforms that can reset the pager module
 *
 * Only called when HWA_FATAL_REINIT_BUILD is defined (rev > 136).
 * Rev 135 (6726) cannot properly reset the pager module and uses the
 * legacy hwa_deinit() / hwa_init() / hwa_enable() path in hwa_reinit().
 */
static void
hwa_reinit_reset(hwa_dev_t *dev)
{
	/* 1. WLC TX flush + PKTPGR lbuf pool drain while HW blocks are still
	 *    alive.  hwa_pktpgr_pageout_wait_to_finish(), hwa_txpost_resource_drain()
	 *    and the DDBM queue drain functions all require the pager / completion
	 *    engine to be running; doing this before hwa_deinit() ensures they
	 *    are not racing against a stopped ring.
	 */
	hwa_resource_reclaim(dev);

	/* 2. Deinit: disable datapath, drain block software state */
	hwa_deinit(dev);

	/* 3. HWA3a / HWA3b / HWAPP: disable modules, then per-block reset.
	 * Only supported on rev > 136; rev 135 (6726) cannot properly reset
	 * the pager module.
	 */
	hwa_datapath_module_reset(dev);

	/* 3b. PKTPGR: reprogram general pager HW registers (DMA templates, pool
	 * bases, thresholds, PQP); host/dongle pool memory is unchanged since
	 * attach / hwa_pktpgr_preinit().
	 */
	hwa_pktpgr_hw_config(&dev->pktpgr);

	/* 3c. PKTPGR: restore ring indices, trans_id, and audit maps after module reset */
	hwa_pktpgr_reinit(dev);

	/* 3d. PKTPGR: reprogram Host Packet Pool registers and re-reserve
	 * HDBM<0> for debug, now that hwa_pktpgr_reinit() has cleared the audit
	 * bitmaps.
	 */
	hwa_pktpgr_host_pool_config(&dev->pktpgr);

	/* HW pager registers have been reprogrammed; clear fatal_reinit now so
	 * that hwa_init() and hwa_enable() below can perform normal ring-start
	 * operations (hwa_pktpgr_req_ring_start gates on fatal_reinit).
	 * req_ring_stop_bmp was already cleared inside
	 * hwa_pktpgr_reinit().
	 */
	dev->fatal_reinit = FALSE;

	/* 5. Init all HWA blocks (clocks, rings, block state) */
	hwa_init(dev);

	/* 6. Enable datapath for operation */
	hwa_enable(dev);

#ifdef HWA_PKTPGR_PCIEDEV_D2H_TXS_USE_PSPL
	/* 6a. Migrate d2h_txs DDBMs left in HDBM by hwa_resource_reclaim() to
	 *     fresh DDBMs; normal processing delivers them to the host TXS ring.
	 *     Must run after hwa_enable() (allocates DDBMs, uses PageMgr push).
	 */
	hwa_txcple_d2h_txs_pqc_recover(dev);
#endif /* HWA_PKTPGR_PCIEDEV_D2H_TXS_USE_PSPL */
#ifdef HWA_PKTPGR_RXCPLE_CWI_USE_PSPL
	/* 6b. Migrate any CWI DBMs left in HDBM by hwa_resource_reclaim() to
	 *     fresh DDBMs so the completion engine can resume normal operation.
	 *     Must run after hwa_enable() because it allocates DDBMs and uses the
	 *     PageMgr push path to rebuild rxcple_cwi_pqc.
	 */
	hwa_rxcple_cwi_pqc_recover(dev);
#endif /* HWA_PKTPGR_RXCPLE_CWI_USE_PSPL */
}
#endif /* HWA_FATAL_REINIT_BUILD */

void
hwa_set_reinit(struct hwa_dev *dev)
{
	if (dev == HWA_DEV_NULL) {
		return;
	}

	dev->reinit = TRUE;
}

void
hwa_reinit(hwa_dev_t *dev)
{
	HWA_FTRACE(HWA00);

	HWA_ASSERT(dev != (hwa_dev_t*)NULL);

#ifdef HWA_FATAL_REINIT_BUILD
	hwa_reinit_reset(dev);
#else
	hwa_deinit(dev);

	hwa_init(dev);

	hwa_enable(dev);
#endif /* HWA_FATAL_REINIT_BUILD */

	hwa_wlc_mac_event(dev, WLC_E_HWA_RX_REINIT);

	dev->reinit = FALSE;
}

void // Enable 1a 1b blocks.
hwa_rx_enable(hwa_dev_t *dev)
{
	HWA_FTRACE(HWA00);

	HWA_ASSERT(dev != (hwa_dev_t*)NULL);

	// Skip the rx enable if dev is not up
	if (dev->up == FALSE) {
		HWA_TRACE(("%s: dev is not up, skip rx enable\n", __FUNCTION__));
		return;
	}

} // hwa_rx_enable

#ifdef HWA_MLO_BUILD
// MAP refill AAP MLO_RX FIFO and start the test.
void // Start peer MLO a 1b blocks.
hwa_mlo_start(hwa_dev_t *dev)
{
	uint32 u32;

	HWA_ASSERT(dev != (hwa_dev_t*)NULL);
	HWA_ASSERT(dev->mlo_role == MLC_ROLE_MAP);

	// Configure MAP TXFIFO Producer/Consumer table again
	// when each APs nfifo_mlo attribute is ready after link state.
	hwa_mlo_txfifo_queue_mapping(&dev->txfifo);

	// Enable MLO RX COREs
	ASSERT(dev->rxfill.inited[HWA_MLO_RX_CORE][0] == TRUE);

	u32 = HWA_RD_REG_NAME(HWA00, dev->regs, common, module_enable);
	u32 |= HWA_COMMON_MODULE_ENABLE_BLOCKRXCORE1_ENABLE_MASK;

	if ((dev->rxfill.inited[2][0] == TRUE) &&
		MLO_UNIT_IS_ACTIVE(dev->mlc_dev, 1)) {
		u32 |= HWA_COMMON_MODULE_ENABLE_BLOCKRXCORE2_ENABLE_MASK;
	}

	if ((dev->rxfill.inited[3][0] == TRUE) &&
		MLO_UNIT_IS_ACTIVE(dev->mlc_dev, 2)) {
		u32 |= HWA_COMMON_MODULE_ENABLE_BLOCKRXCORE3_ENABLE_MASK;
	}

	HWA_WR_REG_NAME(HWA00, dev->regs, common, module_enable, u32);
#ifdef PCIE_D2H_DOORBELL_RINGER
	OSL_DELAY(100);
	pciedev_d2h_rxcpl_doorbell_toggle(dev->pciedev);
#endif
	HWA_ERROR((HWA_PREFIX "HWA[%d] Start AAP MLO COREs" HWA_POSTFIX, dev->unit));

} // hwa_mlo_start

void hwa_mlo_stop(struct hwa_dev *dev)
{
	uint32 u32;

	HWA_ASSERT(dev->mlo_role == MLC_ROLE_MAP);

	// Disable TX COREs

	// Disable MLO RX COREs
	u32 = HWA_RD_REG_NAME(HWA00, dev->regs, common, module_enable);
	u32 &= ~(HWA_COMMON_MODULE_ENABLE_BLOCKRXCORE1_ENABLE_MASK
		| HWA_COMMON_MODULE_ENABLE_BLOCKRXCORE2_ENABLE_MASK
		| HWA_COMMON_MODULE_ENABLE_BLOCKRXCORE3_ENABLE_MASK
		| HWA_COMMON_MODULE_ENABLE_BLOCKRXCORE4_ENABLE_MASK
		| 0);

	HWA_WR_REG_NAME(HWA00, dev->regs, common, module_enable, u32);

	HWA_ERROR((HWA_PREFIX "HWA[%d] Stop AAP MLO COREs" HWA_POSTFIX, dev->unit));
} // hwa_mlo_stop
#endif /* HWA_MLO_BUILD */

void // Enable all blocks. DMA engines and BMs are enabled in INIT Phase
hwa_enable(hwa_dev_t *dev)
{
	uint32 v32;

	HWA_TRACE(("\n\n+++++ HWA[%d] ENABLE PHASE BEGIN +++++\n\n", dev->unit));
	HWA_FTRACE(HWA00);

	HWA_ASSERT(dev != (hwa_dev_t*)NULL);

	// Enable all blocks except 1a 1b - not using hwa_module_request()
	v32 = HWA_RD_REG_NAME(HWA00, dev->regs, common, module_enable);
	v32 |= (0U
		// RXDATA FHR and PktComparison are enabled in hwa_rxdata_init()
		| BCM_SBIT(HWA_COMMON_MODULE_ENABLE_BLOCKCPL_ENABLE)
		| BCM_SBIT(HWA_COMMON_MODULE_ENABLE_BLOCK3A_ENABLE)
		| BCM_SBIT(HWA_COMMON_MODULE_ENABLE_BLOCK3B_ENABLE)
		// Driver don't need to reset rxpost ring in DHD when PacketPager is enabled.
		// So driver could enable all local RX blocks together with other blocks.
		| BCM_SBIT(HWA_COMMON_MODULE_ENABLE_PAGER_ENABLE)
		| BCM_SBIT(HWA_COMMON_MODULE_ENABLE_BLOCKRXCORE0_ENABLE)
		| BCM_SBIT(HWA_COMMON_MODULE_ENABLE_BLOCKRXBM_ENABLE)
		| BCM_SBIT(HWA_COMMON_MODULE_ENABLE_BLOCKSTATISTICS_ENABLE));

	HWA_WR_REG_NAME(HWA00, dev->regs, common, module_enable, v32);

	// Wait for HWA1b to do rx fifo refilling.
	hwa_pktpgr_rxfill_d11b_recycle_wait_to_finish(dev);

#ifdef PCIE_D2H_DOORBELL_RINGER
	OSL_DELAY(100);
	pciedev_d2h_rxcpl_doorbell_toggle(dev->pciedev);
#endif

	HWA_TRACE(("\n\n----- HWA[%d] ENABLE PHASE DONE -----\n\n", dev->unit));
} // hwa_enable

void // Disable all blocks. DMA engines.
hwa_disable(hwa_dev_t *dev)
{
	uint32 v32;

	HWA_TRACE(("\n\n+++++ HWA[%d] DISABLE PHASE BEGIN +++++\n\n", dev->unit));
	HWA_FTRACE(HWA00);

	HWA_ASSERT(dev != (hwa_dev_t*)NULL);

	// Disable all blocks except 3a, and cpl engine and pktpgr,
	// except 3b as well in packet pager mode.
	v32 = HWA_RD_REG_NAME(HWA00, dev->regs, common, module_enable);
	v32 &= (HWA_COMMON_MODULE_ENABLE_BLOCKCPL_ENABLE_MASK |
		HWA_COMMON_MODULE_ENABLE_PAGER_ENABLE_MASK |
		HWA_COMMON_MODULE_ENABLE_BLOCK3B_ENABLE_MASK |
		HWA_COMMON_MODULE_ENABLE_BLOCK3A_ENABLE_MASK);
	HWA_WR_REG_NAME(HWA00, dev->regs, common, module_enable, v32);

	HWA_TRACE(("\n\n----- HWA[%d] DISABLE PHASE DONE -----\n\n", dev->unit));
}

void // Initialize HWA axi memory base address
hwa_init_axi_addr(hwa_dev_t *dev)
{
	uint32 cur_core_idx;
	uint32 axi_mem_addr = 0U;

	cur_core_idx = si_coreidx(dev->sih); // save current core

	if (si_setcore(dev->sih, dev->coreid, /* unit = */ 0) != NULL) {

		axi_mem_addr = // Get the HWA axi memory base
			si_addrspace(dev->sih, CORE_SLAVE_PORT_1, CORE_BASE_ADDR_0);

		HWA_ASSERT(axi_mem_addr == HWA_AXI_BASE_ADDR(dev->osh));

	} else {
		HWA_ERROR(("HWA[%d]:%s: Failed to find HWA core<0x%08x> axi memory base\n",
			dev->unit, __FUNCTION__, dev->coreid));
		ASSERT(0);
	}

	(void) si_setcoreidx(dev->sih, cur_core_idx); // restore current core

	dev->axi_mem_base = axi_mem_addr;

	HWA_TRACE(("%s:HWA[%d]: axi memory base addr<0x%08x>\n",
		__FUNCTION__, dev->unit, (uint32)dev->axi_mem_base));
} // hwa_init_axi_addr

hwa_mem_addr_t // Fetch AXI address of an HWA object given its offset
hwa_axi_addr(hwa_dev_t *dev, const uint32 hwa_mem_offset)
{
	hwa_mem_addr_t axi_mem_addr;

	axi_mem_addr = dev->axi_mem_base + hwa_mem_offset;

	HWA_TRACE(("%s:HWA[%d]: hwa_mem_offset<0x%x> addr<0x%p>\n",
		__FUNCTION__, dev->unit, hwa_mem_offset,
		(void *)(axi_mem_addr)));

	return axi_mem_addr;
} // hwa_axi_addr

// Errors reported within hwa::common::intstatus
#define HWA_INTSTATUS_ERRORS \
	(HWA_COMMON_INTSTATUS_ERROR_INT_MASK | \
	HWA_COMMON_INTSTATUS_TXSQUEUEFULL_INT_CORE0_MASK | \
	HWA_COMMON_INTSTATUS_TXSQUEUEFULL_INT_CORE1_MASK | \
	HWA_COMMON_INTSTATUS_CE2REG_INVALID_IND_UPDATE_MASK)

// Error reported within DMA Engine
#define HWA_DMA_ERRORS \
	(HWA_DMA_CH0INTSTATUS_DESCERR_MASK | \
	 HWA_DMA_CH0INTSTATUS_DATAERR_MASK | \
	 HWA_DMA_CH0INTSTATUS_DESCPROTOERR_MASK | \
	 HWA_DMA_CH0INTSTATUS_RCVDESCUF_MASK)

#define HWA_CHK_ERROR(blk, regname) \
({ \
	uint32 u32_val = HWA_RD_REG_NAME(HWA00, regs, blk, regname); \
	if (u32_val) HWA_WARN(("%s %s %s<0x%08x\n", HWA00, #blk, #regname, u32_val)); \
})

uint32 // Control a HWA module
hwa_module_request(hwa_dev_t *dev, hwa_module_block_t blk,
	hwa_module_cmd_t cmd, bool enable)
{
	uint32 v32;
	hwa_regs_t *regs;

	// Audit parameters and pre-conditions
	HWA_AUDIT_DEV(dev);

	// Setup locals
	regs = dev->regs;

	switch (cmd) {
		case HWA_MODULE_CLK_ENABLE:
			v32 = HWA_RD_REG_NAME(HWA00, regs, common, module_clk_enable);
			break;
		case HWA_MODULE_CLK_GATING:
			v32 = HWA_RD_REG_NAME(HWA00, regs, common, module_clkgating_enable);
			break;
		case HWA_MODULE_RESET:
			v32 = HWA_RD_REG_NAME(HWA00, regs, common, module_reset);
			break;
		case HWA_MODULE_CLK_AVAIL:
			v32 = HWA_RD_REG_NAME(HWA00, regs, common, module_clkavail);
			v32 = ((v32 & (1 << blk)) >> blk);
			goto done;
		case HWA_MODULE_ENABLE:
			v32 = HWA_RD_REG_NAME(HWA00, regs, common, module_enable);
			break;
		case HWA_MODULE_IDLE:
			v32 = HWA_RD_REG_NAME(HWA00, regs, common, module_idle);
			v32 = ((v32 & (1 << blk)) >> blk);
			goto done;
		default:
			HWA_WARN(("%s: HWA[%d] module blk<%u> cmd<%u> enable<%u> failure\n",
				HWA00, dev->unit, blk, cmd, enable));
			return -1;
	}

	if (enable == TRUE) {
		v32 |= (1 << blk); // enable bit for requested module block
	} else {
		v32 &= ~(1 << blk); // disable bit for requested module block
	}

	switch (cmd) {
		case HWA_MODULE_CLK_ENABLE:
			HWA_WR_REG_NAME(HWA00, regs, common, module_clk_enable, v32);
			break;
		case HWA_MODULE_CLK_GATING:
			HWA_WR_REG_NAME(HWA00, regs, common, module_clkgating_enable, v32);
			break;
		case HWA_MODULE_RESET:
			HWA_WR_REG_NAME(HWA00, regs, common, module_reset, v32);
			break;
		case HWA_MODULE_ENABLE:
			HWA_WR_REG_NAME(HWA00, regs, common, module_enable, v32);
			break;
		default:
			return -1;
	}

done:
	HWA_TRACE(("%s: HWA[%d]:  module blk<%u> cmd<%u> enable<%u> reg<0x%08x>\n",
		HWA00, dev->unit, blk, cmd, enable, v32));

	return v32;

} // hwa_module_request

static void // Disable and reset a HWA module block
hwa_module_block_disable_reset(hwa_dev_t *dev, hwa_module_block_t blk)
{
	hwa_module_request(dev, blk, HWA_MODULE_ENABLE, FALSE);
	OSL_DELAY(1);
	hwa_module_request(dev, blk, HWA_MODULE_RESET, TRUE);
	OSL_DELAY(1);
	hwa_module_request(dev, blk, HWA_MODULE_RESET, FALSE);
} // hwa_module_block_disable_reset

/**
 * HWA2.0 only provides a single Completion Ring interrupt. Runner requires
 * a unique TxCpl<addr,val> and RxCpl<addr,val> mechanism to allow TxCompletions
 * and RxCompletions to be redirected to explicit Runner Cores on which explicit
 * Runner HW threads will be kick started.
 *
 * For RxPost RD index update and TxPost RD index update, presently, dongle does
 * not issue a doorbell interrupt. DHD uses Lazy RD fetch for RxPost and TxPost
 * production. If dongle needs to explicitly deliver an interrupt on RD updates
 * for RxPost or TxPost, then the legact PCIE doorbell FN0 register's address
 * and a dummy value (0xdeadbeef) may be registered.
 */
void // Register a software doorbell
hwa_sw_doorbell_request(struct hwa_dev *dev, hwa_sw_doorbell_t request,
	uint32 index, dma64addr_t haddr64, uint32 value)
{
	uint32 v32;
	hwa_regs_t *regs;

	HWA_TRACE(("%s sw doorbell<%u> haddr64<0x%08x,0x%08x> value<0x%08x>\n",
		HWA00, request, haddr64.hiaddr, haddr64.loaddr, value));

	// Audit parameters and pre-conditions
	HWA_AUDIT_DEV(dev);

	// Setup locals
	regs = dev->regs;

	v32 = HWA_RD_REG_NAME(HWA00, regs, common, intr_control);

	switch (request) {
		case HWA_TX_DOORBELL:
			HWA_WR_REG_NAME(HWA00, regs, common, txintraddrlo, haddr64.loaddr);
			HWA_WR_REG_NAME(HWA00, regs, common, txintraddrhi, haddr64.hiaddr);
			HWA_WR_REG_NAME(HWA00, regs, common, txintrval, value);
			v32 |= (0U
				| BCM_SBIT(HWA_COMMON_INTR_CONTROL_TXHOSTINTR_EN)
				| BCM_SBIT(HWA_COMMON_INTR_CONTROL_USEVAL_TX)
				| 0U);
			break;

		case HWA_RX_DOORBELL:
			HWA_WR_REG_NAME(HWA00, regs, common, rxintraddrlo, haddr64.loaddr);
			HWA_WR_REG_NAME(HWA00, regs, common, rxintraddrhi, haddr64.hiaddr);
			HWA_WR_REG_NAME(HWA00, regs, common, rxintrval, value);
			v32 |= (0U
				| BCM_SBIT(HWA_COMMON_INTR_CONTROL_RXHOSTINTR_EN)
				| BCM_SBIT(HWA_COMMON_INTR_CONTROL_USEVAL_RX)
				| 0U);
			break;

		case HWA_TXCPL_DOORBELL:
		case HWA_RXCPL_DOORBELL: {
			hwa_reg_addr_t cplintraddrlo, cplintraddrhi, cplintrval;
			HWA_ASSERT(index < HWA_CPLENG_QUEUES_MAX(dev->corerev));
			// Each interval is 4 words
			cplintraddrlo = dev->cpleng.cplintr[index].addrlo;
			cplintraddrhi = dev->cpleng.cplintr[index].addrhi;
			cplintrval = dev->cpleng.cplintr[index].val;
			HWA_WR_REG_ADDR(HWA00, cplintraddrlo, haddr64.loaddr);
			HWA_WR_REG_ADDR(HWA00, cplintraddrhi, haddr64.hiaddr);
			HWA_WR_REG_ADDR(HWA00, cplintrval, value);
			v32 |= (0U
				| BCM_SBIT(HWA_COMMON_INTR_CONTROL_CPLHOSTINTR_EN)
				| BCM_SBF((1 << index), HWA_COMMON_INTR_CONTROL_USEVAL_CPL)
				| 0U);
			break;
		}
		default: HWA_WARN(("%s doorbell<%u> failure\n", HWA00, request));
			HWA_ASSERT(0);
	}

	v32 |= BCM_SBF(dev->host_coherency, HWA_COMMON_INTR_CONTROL_TEMPLATE_COHERENT);
	HWA_WR_REG_NAME(HWA00, regs, common, intr_control, v32);
} // hwa_sw_doorbell_request

void
hwa_print_pooluse(struct hwa_dev *dev)
{
	if (dev == (hwa_dev_t*)NULL)
		return;

	hwa_pktpgr_print_pooluse(dev);
}

#if defined(BCMDBG) || defined(HWA_DUMP)

void // Dump all HWA blocks
BCMPAGEABLEFN(hwa_dump)(struct hwa_dev *dev, struct bcmstrbuf *b, uint32 block_bitmap,
	bool verbose, bool dump_regs, bool dump_txfifo_shadow, uint8 *fifo_bitmap,
	uint32 rx_cores)
{
	uint32 core;

	if (dev == (hwa_dev_t*)NULL)
		return;

	HWA_BPRINT(b, "HWA[%d][%s] driver<%d> dev<%p> regs<%p> "
		"core id<%u> rev<%u>\n",
		dev->unit, HWA_FAMILY(dev->corerev), HWA_DRIVER_VERSION,
		dev, dev->regs,
		dev->coreid, dev->corerev);
	HWA_BPRINT(b, "HWA [ ");
	HWA_BPRINT(b, "1A "); HWA_BPRINT(b, "1B ");
	HWA_BPRINT(b, "2B ");
	HWA_BPRINT(b, "3A "); HWA_BPRINT(b, "3B ");
	HWA_BPRINT(b, "4B ");
	HWA_BPRINT(b, "PP ");
#if defined(HWA_PRX_BUILD)
	if (g_prx_en) {
		HWA_BPRINT(b, "PR ");
	}
#endif
	HWA_BPRINT(b, "] blocks are enabled\n");

	HWA_BPRINT(b, "+ osh<%p> sih<%p> pcie_sh<%p> pcie_ipc_rings<%p> wi_aggr<%u>\n",
		dev->osh, dev->sih, dev->pcie_ipc,
		dev->pcie_ipc_rings, dev->wi_aggr_cnt);

	HWA_BPRINT(b, "+ macif<%s, %s> host<%s, %s, 0x%08x> hwaconf<0x%08x>\n",
		(dev->macif_placement == HWA_MACIF_IN_DNGLMEM) ? "DNGL" : "HOST",
		(dev->macif_coherency == HWA_HW_COHERENCY) ? "HW" : "SW",
		(dev->host_coherency == HWA_HW_COHERENCY) ? "HW" : "SW",
		(dev->host_addressing == HWA_64BIT_ADDRESSING) ? "64b" : "32b",
		dev->host_physaddrhi, HWACONF);

#if defined(WLTEST) || defined(HWA_DUMP)
	if (dump_regs) {
		hwa_regs_dump(dev, b,
			(block_bitmap & (HWA_DUMP_TOP|HWA_DUMP_CMN))); // top and common only
	}
#endif
	if (block_bitmap & HWA_DUMP_PP) {
		hwa_pktpgr_dump(&dev->pktpgr, b, verbose, dump_regs, fifo_bitmap); // HWApp
	}

	if (block_bitmap & HWA_DUMP_DMA) {
		hwa_dma_dump(&dev->dma, b, verbose, dump_regs); // dump DMA channels
	}
	// PKTPGR use HDBM and DDBM configured in hwa_pktpgr.c
	if (block_bitmap & HWA_DUMP_1A) {
		hwa_rxpost_dump(&dev->rxpost, b, verbose); // HWA1a
	}

	// Rx Cores
	FOREACH_ACTIVE_HWA_RX_CORE(dev, core) {
		if (!isset(&rx_cores, core))
			continue;

		if (block_bitmap & HWA_DUMP_1B) {
			hwa_rxfill_dump(&dev->rxfill, b, verbose, core); // HWA1b
		}

		if (block_bitmap & (HWA_DUMP_1A|HWA_DUMP_1B)) {
			hwa_rxpath_dump(&dev->rxpath, b, verbose,
				dump_regs, core); // HWA1x
		}
	}

	if (block_bitmap & HWA_DUMP_3A) {
		hwa_txpost_dump(&dev->txpost, b, verbose, dump_regs); // HWA3a
	}
	if (block_bitmap & HWA_DUMP_3B) {
		hwa_txfifo_dump(&dev->txfifo, b, verbose, dump_regs,
			dump_txfifo_shadow, fifo_bitmap); // HWA3b
	}
	if (block_bitmap & (HWA_DUMP_2B|HWA_DUMP_4B)) {
		hwa_cpleng_dump(&dev->cpleng, b, verbose, dump_regs); // HWAce
	}
	HWA_BPRINT(b, "HWA HBM: avail %d, low watermark %d\n",
		hwa_hbm_avail(dev), hwa_hbm_low_wtrmrk(dev));
	hwa_hbm_low_wtrmrk_reset(dev);
} // hwa_dump

#if defined(WLTEST) || defined(HWA_DUMP)

void // Dump all HWA block registers or just top and common blocks
BCMPAGEABLEFN(hwa_regs_dump)(hwa_dev_t *dev, struct bcmstrbuf *b, uint32 block_bitmap)
{
	hwa_regs_t *regs;

	if (dev == (hwa_dev_t*)NULL)
		return;

	regs = dev->regs;

	HWA_BPRINT(b, "HWA[%d][%s] rev<%d> driver<%d> dev<%p> registers<%p>\n",
		dev->unit, HWA_FAMILY(dev->corerev), dev->corerev, HWA_DRIVER_VERSION, dev, regs);

	if (block_bitmap & HWA_DUMP_TOP) {
		// TOP block
		hwa_top_regs_t *top = &regs->top;
		HWA_BPRINT(b, "HWA Top: registers[%p] offset[0x%04x]\n",
			top, (uint32)OFFSETOF(hwa_regs_t, top));
		HWA_BPR_REG(b, top, debug_fifobase);
		HWA_BPR_REG(b, top, debug_fifodata_lo);
		HWA_BPR_REG(b, top, debug_fifodata_hi);
		HWA_BPR_REG(b, top, dmawrctrl);
		HWA_BPR_REG(b, top, dmardctrl);
		if (HWAREV_GE(dev->corerev, 136)) {
			HWA_BPR_REG(b, top, size_bar_configl);
			HWA_BPR_REG(b, top, va_config);
			HWA_BPR_REG(b, top, pa_config);
		}
		HWA_BPR_REG(b, top, clkctlstatus);
		HWA_BPR_REG(b, top, workaround);
		HWA_BPR_REG(b, top, powercontrol);
		HWA_BPR_REG(b, top, hwahwcap1);
		HWA_BPR_REG(b, top, hwahwcap2);
		if (HWAREV_GE(dev->corerev, 136)) {
			HWA_BPR_REG(b, top, addr_msb_ctrl);
		}
	}

	if (block_bitmap & HWA_DUMP_CMN) {
		// COMMON block
		hwa_common_regs_t *common = &regs->common;
		HWA_BPRINT(b, "%s registers[%p] offset[0x%04x]\n",
			HWA00, common, (uint32)OFFSETOF(hwa_regs_t, common));
		HWA_BPR_REG(b, common, rxpost_wridx_r0);
		HWA_BPR_REG(b, common, rxpost_wridx_r1);
		if (HWAREV_GE(dev->corerev, 136)) {
			HWA_BPR_REG(b, common, r2mlc_fifo1idx_log);
		} else {
			HWA_BPR_REG(b, common, c_freeidx_err);
		}
		HWA_BPR_REG(b, common, r2mlc_fifo1idx_cnt);
		HWA_BPR_REG(b, common, dma_desc_chk_ctrl);
		HWA_BPR_REG(b, common, dma_desc_chk_th);
		HWA_BPR_REG(b, common, cplintraddrlo8);
		HWA_BPR_REG(b, common, cplintrval8);
		HWA_BPR_REG(b, common, dma_desc_chk_sts0);
		HWA_BPR_REG(b, common, dma_desc_chk_sts1);
		HWA_BPR_REG(b, common, dma_desc_chk_sts2);
		HWA_BPR_REG(b, common, dma_dbg_msg_addr);
		HWA_BPR_REG(b, common, dma_dbg_msg_data);
		HWA_BPR_REG(b, common, cplintraddrlo9);
		HWA_BPR_REG(b, common, cplintrval9);
		HWA_BPR_REG(b, common, r2mlc1_status);
		HWA_BPR_REG(b, common, dmatx4ctrl);
		HWA_BPR_REG(b, common, dmarx4ctrl);
		HWA_BPR_REG(b, common, dmatx5ctrl);
		HWA_BPR_REG(b, common, dmarx5ctrl);
		HWA_BPR_REG(b, common, dmatx6ctrl);
		HWA_BPR_REG(b, common, dmarx6ctrl);
		HWA_BPR_REG(b, common, dmatx7ctrl);
		HWA_BPR_REG(b, common, dmarx7ctrl);
		HWA_BPR_REG(b, common, dmatx8ctrl);
		HWA_BPR_REG(b, common, dmarx8ctrl);
		HWA_BPR_REG(b, common, dmatx9ctrl);
		HWA_BPR_REG(b, common, dmarx9ctrl);
		HWA_BPR_REG(b, common, dmatx10ctrl);
		HWA_BPR_REG(b, common, dmarx10ctrl);
		HWA_BPR_REG(b, common, dmatx11ctrl);
		HWA_BPR_REG(b, common, dmarx11ctrl);
		HWA_BPR_REG(b, common, intstatus);
		HWA_BPR_REG(b, common, intmask);
		HWA_BPR_REG(b, common, statscontrolreg);
		HWA_BPR_REG(b, common, statdonglreaddressreg);
		HWA_BPR_REG(b, common, statminbusytimereg);
		HWA_BPR_REG(b, common, errorstatusreg);
		HWA_BPR_REG(b, common, directaxierrorstatus);
		HWA_BPR_REG(b, common, statdonglreaddresshireg);
		HWA_BPR_REG(b, common, txintraddr_lo);
		HWA_BPR_REG(b, common, txintraddr_hi);
		HWA_BPR_REG(b, common, rxintraddr_lo);
		HWA_BPR_REG(b, common, rxintraddr_hi);
		HWA_BPR_REG(b, common, cplintraddrlo);
		HWA_BPR_REG(b, common, cplintraddrhi);
		HWA_BPR_REG(b, common, cplintrval);
		HWA_BPR_REG(b, common, intr_control);
		HWA_BPR_REG(b, common, rxmpduintstatus);
		HWA_BPR_REG(b, common, rxmpduintmask);
		HWA_BPR_REG(b, common, module_clk_enable);
		HWA_BPR_REG(b, common, module_clkgating_enable);
		HWA_BPR_REG(b, common, module_reset);
		HWA_BPR_REG(b, common, module_clkavail);
		HWA_BPR_REG(b, common, module_clkext);
		HWA_BPR_REG(b, common, module_enable);
		HWA_BPR_REG(b, common, module_idle);
		HWA_BPR_REG(b, common, c_recycle_parity);
		HWA_BPR_REG(b, common, dmatxsel);
		HWA_BPR_REG(b, common, dmarxsel);
		HWA_BPR_REG(b, common, dmaarbcfg);
		HWA_BPR_REG(b, common, c_recycle_seq);
		HWA_BPR_REG(b, common, gpiomuxcfg);
		HWA_BPR_REG(b, common, gpioout);
		HWA_BPR_REG(b, common, gpiooe);
		HWA_BPR_REG(b, common, mac_base_addr_core0);
		HWA_BPR_REG(b, common, mac_base_addr_core1);
		HWA_BPR_REG(b, common, mac_frmtxstatus);
		HWA_BPR_REG(b, common, mac_dma_ptr);
		HWA_BPR_REG(b, common, mac_ind_xmtptr);
		HWA_BPR_REG(b, common, mac_ind_qsel);
		HWA_BPR_REG(b, common, r2mlc_fifoidx_cnt);
		HWA_BPR_REG(b, common, r2mlc_framereq_cnt);
		HWA_BPR_REG(b, common, mlc_ctrl);
		HWA_BPR_REG(b, common, hwa2hwcap);
		HWA_BPR_REG(b, common, hwa2swpkt_high32_pa);
		HWA_BPR_REG(b, common, hwa2pciepc_pkt_high32_pa);
		HWA_BPR_REG(b, common, r2mlc_d0d1_rdidx);
		HWA_BPR_REG(b, common, dma_sof_status);
		HWA_BPR_REG(b, common, dma_eof_status);
		HWA_BPR_REG(b, common, rxmlointstatus);
		HWA_BPR_REG(b, common, rxmlointmask);
		HWA_BPR_REG(b, common, r2mlc0_status);
		HWA_BPR_REG(b, common, cplintraddrlo5);
		HWA_BPR_REG(b, common, cplintraddrhi5);
		HWA_BPR_REG(b, common, cplintrval5);
		HWA_BPR_REG(b, common, cplintraddrlo1);
		HWA_BPR_REG(b, common, cplintraddrhi1);
		HWA_BPR_REG(b, common, cplintrval1);
		HWA_BPR_REG(b, common, cplintraddrhi6);
		HWA_BPR_REG(b, common, cplintraddrlo2);
		HWA_BPR_REG(b, common, cplintraddrhi2);
		HWA_BPR_REG(b, common, cplintrval2);
		HWA_BPR_REG(b, common, cplintraddrhi7);
		HWA_BPR_REG(b, common, cplintraddrlo3);
		HWA_BPR_REG(b, common, cplintraddrhi3);
		HWA_BPR_REG(b, common, cplintrval3);
		HWA_BPR_REG(b, common, cplintraddrhi8);
		HWA_BPR_REG(b, common, cplintraddrlo4);
		HWA_BPR_REG(b, common, cplintraddrhi4);
		HWA_BPR_REG(b, common, cplintrval4);
		HWA_BPR_REG(b, common, cplintraddrhi9);
		HWA_BPR_REG(b, common, pageintstatus);
		HWA_BPR_REG(b, common, pageintmask);
		HWA_BPR_REG(b, common, cplintraddrlo6);
		HWA_BPR_REG(b, common, cplintrval6);
		HWA_BPR_REG(b, common, datacaptureaddrlo);
		HWA_BPR_REG(b, common, datacaptureaddrhi);
		HWA_BPR_REG(b, common, datacapturecfg);
		HWA_BPR_REG(b, common, datacapturectrl);
		HWA_BPR_REG(b, common, datacapturewridx);
		HWA_BPR_REG(b, common, dcdataloading);
		HWA_BPR_REG(b, common, dcmaskbit);
		if (HWAREV_GE(dev->corerev, 136)) {
			HWA_BPR_REG(b, common, mlc2r_fifoidx);
		} else {
			HWA_BPR_REG(b, common, dctriggersig);
		}
		HWA_BPR_REG(b, common, c_recycle_ctrl);
		HWA_BPR_REG(b, common, cplintraddrlo7);
		HWA_BPR_REG(b, common, cplintrval7);
		HWA_BPR_REG(b, common, mlc2r_fifoidx);
		HWA_BPR_REG(b, common, dmatx0ctrl);
		HWA_BPR_REG(b, common, dmatx1ctrl);
		HWA_BPR_REG(b, common, dmarx0ctrl);
		HWA_BPR_REG(b, common, dmarx1ctrl);
		HWA_BPR_REG(b, common, dmatx2ctrl);
		HWA_BPR_REG(b, common, dmarx2ctrl);
		HWA_BPR_REG(b, common, dmatx3ctrl);
		HWA_BPR_REG(b, common, dmarx3ctrl);
	}

	// DMA
	if (block_bitmap & HWA_DUMP_DMA) {
		hwa_dma_regs_dump(&dev->dma, b);
	}

	// PKTPGR use HDBM and DDBM configured in hwa_pktpgr.c

	// RXPATH(RXPOST, RXFIFO)
	if (block_bitmap & (HWA_DUMP_1A|HWA_DUMP_1B)) {
		hwa_rxpath_regs_dump(&dev->rxpath, b, 0);
	}

	// TXPOST, TXFIFO and TXSTAT
	if (block_bitmap & HWA_DUMP_3A) {
		hwa_txpost_regs_dump(&dev->txpost, b);
	}
	if (block_bitmap & HWA_DUMP_3B) {
		hwa_txfifo_regs_dump(&dev->txfifo, b);
	}

	// TxCPLE and RxCPLE
	if (block_bitmap & (HWA_DUMP_2B|HWA_DUMP_4B)) {
		hwa_cpleng_regs_dump(&dev->cpleng, b);
	}

	// PKTPGR
	if (block_bitmap & HWA_DUMP_PP) {
		hwa_pktpgr_regs_dump(&dev->pktpgr, b);
	}
} // hwa_regs_dump

#endif

#else /* BCMDBG || BCMDBG_DUMP || HWA_DUMP */

void // Dump some HWA blocks on external builds
hwa_dump_ext(struct hwa_dev *dev, struct bcmstrbuf *b)
{
	hwa_wlc_mac_event(dev, WLC_E_HWA_DHD_DUMP);
	hwa_pktpgr_dump_ext(&dev->pktpgr, b);
	hwa_txfifo_dump_ext(&dev->txfifo, b);
	hwa_rxpath_dump_ext(&dev->rxpath, b);
	if (b) {
		HWA_BPRINT(b, "HWA HBM: avail %d, low watermark %d\n",
			hwa_hbm_avail(dev), hwa_hbm_low_wtrmrk(dev));
		hwa_hbm_low_wtrmrk_reset(dev);
	}
}

#endif

#if defined(WLTEST) || defined(HWA_DUMP) || defined(BCMDBG_ERR)
static int
hwa_dbg_get_regaddr(hwa_regs_t *regs, char *type, uintptr *reg_addr)
{
	*reg_addr = 0;

	if (!strcmp(type, "top")) {
		// From regs@(offset 0) instead of top@(offset 0x104)
		*reg_addr = HWA_PTR2UINT(regs);
	} else if (!strcmp(type, "cmn")) {
		*reg_addr = HWA_PTR2UINT(&regs->common);
	} else if (!strcmp(type, "dma")) {
		*reg_addr = HWA_PTR2UINT(&regs->dma);
	} else if (!strcmp(type, "rx")) {
		*reg_addr = HWA_PTR2UINT(&regs->rx); //RX core 0
	} else if (!strcmp(type, "rxbm")) {
		*reg_addr = HWA_PTR2UINT(&regs->rx_bm);
	} else if (!strcmp(type, "tx")) {
		*reg_addr = HWA_PTR2UINT(&regs->tx);
	} else if (!strcmp(type, "txbm")) {
		*reg_addr = HWA_PTR2UINT(&regs->tx_bm);
	} else if (!strcmp(type, "txdma")) {
		*reg_addr = HWA_PTR2UINT(&regs->txdma);
	} else if (!strcmp(type, "cpl")) {
		*reg_addr = HWA_PTR2UINT(&regs->cpl);
	} else if (!strcmp(type, "pp")) {
		*reg_addr = HWA_PTR2UINT(&regs->pager);
#ifdef HWA_MLO_BUILD
	} else if (!strcmp(type, "mrx")) {
		*reg_addr = HWA_PTR2UINT(&regs->mlo_rx); //RX core 1
	} else if (!strcmp(type, "mrxaap1")) {
		*reg_addr = HWA_PTR2UINT(&regs->mlo_rx_aap1); //RX core 2
	} else if (!strcmp(type, "mrxaap2")) {
		*reg_addr = HWA_PTR2UINT(&regs->mlo_rx_aap2); //RX core 3
	} else if (!strcmp(type, "mrxaap3")) {
		*reg_addr = HWA_PTR2UINT(&regs->mlo_rx_aap3); //RX core 4
#endif
	} else {
		return BCME_BADARG;
	}

	if (*reg_addr == 0)
		return BCME_BADARG;

	return BCME_OK;
}

int
hwa_dbg_regread(struct hwa_dev *dev, char *type, uint32 reg_offset, int32 *ret_int_ptr)
{
	int ret = BCME_OK;
	uintptr reg_addr;

	if (dev == (hwa_dev_t*)NULL)
		return BCME_ERROR;

	ret = hwa_dbg_get_regaddr(dev->regs, type, &reg_addr);
	if (ret != BCME_OK)
		return ret;

	*ret_int_ptr = HWA_RD_REG((uintptr)reg_addr + reg_offset);

	return ret;
}

#if defined(WLTEST)
int
hwa_dbg_regwrite(struct hwa_dev *dev, char *type, uint32 reg_offset, uint32 val)
{
	int ret = BCME_OK;
	uintptr reg_addr;

	if (dev == (hwa_dev_t*)NULL)
		return BCME_ERROR;

	ret = hwa_dbg_get_regaddr(dev->regs, type, &reg_addr);
	if (ret != BCME_OK)
		return ret;

	HWA_WR_REG(((uintptr)reg_addr + reg_offset), val);

	return BCME_OK;
}
#endif
#endif

/**
 * Control HWA interrupts.
 *
 * @param dev		Handle to HWA context.
 * @param enable	TRUE to enable interrupts.
 *
 * @note Assumes caller holds interrupt lock, see @ref int_lock().
 */

void
hwa_intr_control(hwa_dev_t *dev, bool enable)
{
	HWA_ASSERT(dev != NULL);
	ASSERT_LOCKED(int_is_locked(dev->osh));

	hwa_intr_irq_control(dev->osh, HWA_INTR_MAIN, enable, TRUE);
}

/**
 * Primary HWA ISR.
 *
 * @param cbdata	Context as specified during registration.
 * @return		TRUE to request scheduling of the associated handler function.
 */

static INLINE bool BCMFASTPATH
hwa_isr_primary(void *cbdata)
{
	hwa_dev_t *dev = (hwa_dev_t*)cbdata;

	/* Read interrupt status and call any registered handlers */
	hwa_intr_process(dev->osh, HWA_INTR_MAIN);

	/* Don't request handler function */
	return FALSE;
}

/**
 * ISR for processing HWA PktPgr interrupts (intstatus.packet_pager_intmask).
 *
 * @param intstatus	Interrupt status.
 * @param cbdata	Context as specified during registration.
 * @return		TRUE to request scheduling of the associated handler function.
 */

static bool
hwa_isr_pktpgr(uint32 intstatus, void *cbdata)
{
	hwa_dev_t *dev = (hwa_dev_t*)cbdata;

	/* Read interrupt status and call any registered handlers */
	hwa_intr_process(dev->osh, HWA_INTR_PAGE);

	/* Don't request handler function */
	return FALSE;
}

/**
 * Interrupt handler for processing HWA PktPgr interrupts (HWA_PKTPGR_INT_MASK).
 *
 * @param intstatus	Interrupt status.
 * @param cbdata	Context as specified during registration.
 * @return		Interrupts for which to reschedule the interrupt handler.
 */

static uint32
hwa_handler_pktpgr_all(uint32 intstatus, void *cbdata)
{
	hwa_dev_t *dev = (hwa_dev_t*)cbdata;
	uint32 reschedule = 0;

	// PAGEIN response
	// HWA_PKTPGR_PAGEIN_RXPROCESS
	// HWA_PKTPGR_PAGEIN_TXSTATUS
	// HWA_PKTPGR_PAGEIN_TXPOST
#ifdef HWA_PKTPGR_DISPATCH_MODE
	if (intstatus & HWA_COMMON_PAGEIN_RXPROCESS_INT_MASK) {
		if (hwa_pktpgr_response(dev, hwa_pktpgr_pagerxp_rsp_ring,
			HWA_PKTPGR_PAGEIN_CALLBACK))
		{
			reschedule |= HWA_COMMON_PAGEIN_RXPROCESS_INT_MASK;
		}
	}

	if (intstatus & HWA_COMMON_PAGEIN_TXSTATUS_INT_MASK) {
		if (hwa_pktpgr_response(dev, hwa_pktpgr_pagetxs_rsp_ring,
			HWA_PKTPGR_PAGEIN_CALLBACK))
		{
			reschedule |= HWA_COMMON_PAGEIN_TXSTATUS_INT_MASK;
		}
	}
#endif /* HWA_PKTPGR_DISPATCH_MODE */

	if (intstatus & HWA_COMMON_PAGEIN_INT_MASK) {
		if (hwa_pktpgr_response(dev, hwa_pktpgr_pagein_rsp_ring,
			HWA_PKTPGR_PAGEIN_CALLBACK))
		{
			reschedule |= HWA_COMMON_PAGEIN_INT_MASK;
		}
	}

	// PAGEOUT response
	//  HWA_PKTPGR_PAGEOUT_PKTLIST
	//  HWA_PKTPGR_PAGEOUT_LOCAL
	//  HWA_PKTPGR_PAGEOUT_HDBM_PKTLIST
	if (intstatus & HWA_COMMON_PAGEOUT_INT_MASK) {
		if (hwa_pktpgr_response(dev, hwa_pktpgr_pageout_rsp_ring,
			HWA_PKTPGR_PAGEOUT_CALLBACK))
		{
			reschedule |= HWA_COMMON_PAGEOUT_INT_MASK;
		}
	}

	// PAGEMGR response
	//  HWA_PKTPGR_PAGEMGR_ALLOC_RX
	//  HWA_PKTPGR_PAGEMGR_ALLOC_RX_RPH
	//  HWA_PKTPGR_PAGEMGR_ALLOC_TX
	//  HWA_PKTPGR_PAGEMGR_PUSH
	//  HWA_PKTPGR_PAGEMGR_PULL
	//  HWA_PKTPGR_PAGEMGR_PUSH_PKTTAG
	//  HWA_PKTPGR_PAGEMGR_PULL_KPFL_LINK
	//  HWA_PKTPGR_PAGEMGR_PUSH_MPDU
	//  HWA_PKTPGR_PAGEMGR_PULL_MPDU
	//  HWA_PKTPGR_PAGEMGR_PQC_PUSH
	//  HWA_PKTPGR_PAGEMGR_PQC_JOIN
	//  HWA_PKTPGR_PAGEMGR_PQC_PULL
	//  HWA_PKTPGR_PAGEMGR_PUQ2PQC
	//  HWA_PKTPGR_PAGEMGR_PUQ2MGR
	if (intstatus & HWA_COMMON_PAGEMGR_INT_MASK) {
		if (hwa_pktpgr_response(dev, hwa_pktpgr_pagemgr_rsp_ring,
			HWA_PKTPGR_PAGEMGR_CALLBACK))
		{
			reschedule |= HWA_COMMON_PAGEMGR_INT_MASK;
		}
	}

#if defined(HNDPQP)
	// Postpone pqp_pgi_wake() after all responses
	// in hwa_pktpgr_pagemgr_rsp_ring are processed.
	if (dev->pktpgr.pqp_pgi_wake) {
		dev->pktpgr.pqp_pgi_wake = FALSE;
		pqp_pgi_wake();
	}
#endif /* HNDPQP */

	// For debug notification
	if (intstatus & HWA_COMMON_PAGERBM_INT_MASK) {
		HWA_PRINT("%s%s\n", (intstatus &
			HWA_COMMON_PAGEINTSTATUS_PPHDBMTH1INT_MASK) ?
			"HDBM-TH1 " : "", (intstatus &
			HWA_COMMON_PAGEINTSTATUS_PPDDBMTH1INT_MASK) ?
			"DDBM-TH1 " : "");
		if (intstatus & HWA_COMMON_PAGEINTSTATUS_PPHDBMTH1INT_MASK) {
			HWA_PRINT("HDBM<0x%x_%x> max<%u> avail<%u>\n",
				HADDR64_HI(dev->pktpgr.hostpktpool_haddr64),
				HADDR64_LO(dev->pktpgr.hostpktpool_haddr64),
				dev->pktpgr.hostpktpool_max,
				hwa_pktpgr_hdbm_availcnt(dev));
		}
	}

	if (intstatus & HWA_COMMON_PAGEERR_INT_MASK) {
		HWA_PRINT("pageintstatus errors 0x%x\n",
			(intstatus & HWA_COMMON_PAGEERR_INT_MASK));
		if ((intstatus == HWA_COMMON_PAGEINTSTATUS_PPHDBMFREEERRINT_MASK) &&
			hwa_ring_is_cons_all(&dev->pktpgr.pagein_req_ring) &&
			hwa_ring_is_cons_all(&dev->pktpgr.pagemgr_req_ring) &&
			hwa_ring_is_cons_all(&dev->pktpgr.freepkt_req_ring)) {
			/* Just clear it */
		} else {
			hwa_pktpgr_dump_and_halt(&dev->pktpgr,
				hwa_pktpgr_pagemgr_req_ring, TRUE, FALSE);
		}
	}

	hwa_wl_flush_all(dev);

	/* Kick start SPP scheduler */
	wlc_spp_schedule(dev->wlc);

	/* Reschedule worklet if needed */
	return reschedule;
}

#if defined(HWA_PRX_BUILD)

/**
 * ISR for processing MPDU RX interrupts (intstatus.bit6).
 *
 * @param intstatus	Interrupt status.
 * @param cbdata	Context as specified during registration.
 * @return		TRUE to request scheduling of the associated handler function.
 */

static bool
hwa_isr_pairrx(uint32 intstatus, void *cbdata)
{
	hwa_dev_t *dev = (hwa_dev_t*)cbdata;

	/* Read interrupt status and call any registered handlers */
	hwa_intr_process(dev->osh, HWA_INTR_RXMPDU);

	/* Don't request handler function */
	return FALSE;
}

/**
 * Interrupt handler for processing MPDU RX interrupts.
 *
 * @param intstatus	Interrupt status.
 * @param cbdata	Context as specified during registration.
 * @return		Interrupts for which to reschedule the interrupt handler.
 */

static uint32
hwa_handler_pairrx_all(uint32 intstatus, void *cbdata)
{
	hwa_dev_t *dev = (hwa_dev_t*)cbdata;
	uint32 reschedule = 0;
	bool more;

	if (dev->up && !dev->reinit) {
		if (intstatus & HWA_RXMPDU_FIFO1_ERR_INT_MASK) {
#if defined(HWA_MLO_BUILD)
			if (intstatus & HWA_RXMPDU_AAP_FIFO1_ERR_INT_MASK) {
				hwa_macdbg_fatal_error(dev);
			}
#endif
			if (intstatus & HWA_RXMPDU_LOCAL_FIFO1_ERR_INT_MASK) {
				/* Dump registers to file */
				hwa_macdbg_dump(dev);
				OSL_SYS_HALT();
			}
		}
		if (intstatus & HWA_COMMON_RXMPDUINTSTATUS_D11B1DEST0_INT_MASK) {
			more = FALSE;
			(void)hwa_rxfill_pagein_rx_req(dev, 0, HWA_PROCESS_BOUND, &more); // core 0
			if (more) {
				reschedule |= HWA_COMMON_RXMPDUINTSTATUS_D11B1DEST0_INT_MASK;
			}
		}
#if defined(HWA_MLO_BUILD)
		if (intstatus & HWA_COMMON_RXMPDUINTSTATUS_D11B1DEST1_INT_MASK) {
			more = FALSE;
			(void)hwa_rxfill_pagein_rx_req(dev, 1, HWA_PROCESS_BOUND, &more); // core 1
			if (more) {
				reschedule |= HWA_COMMON_RXMPDUINTSTATUS_D11B1DEST1_INT_MASK;
			}
		}
		if (intstatus & HWA_COMMON_RXMPDUINTSTATUS_D11B1DEST2_INT_MASK) {
			more = FALSE;
			(void)hwa_rxfill_pagein_rx_req(dev, 2, HWA_PROCESS_BOUND, &more); // core 2
			if (more) {
				reschedule |= HWA_COMMON_RXMPDUINTSTATUS_D11B1DEST2_INT_MASK;
			}
		}
		if (intstatus & HWA_COMMON_RXMPDUINTSTATUS_D11B1DEST3_INT_MASK) {
			more = FALSE;
			(void)hwa_rxfill_pagein_rx_req(dev, 3, HWA_PROCESS_BOUND, &more); // core 3
			if (more) {
				reschedule |= HWA_COMMON_RXMPDUINTSTATUS_D11B1DEST3_INT_MASK;
			}
		}
#endif /* HWA_MLO_BUILD */
	}

	hwa_wl_flush_all(dev);

	/* Kick start SPP scheduler */
	wlc_spp_schedule(dev->wlc);

	/* Reschedule worklet if needed */
	return reschedule;
}
#endif /* HWA_PRX_BUILD */

/* !HWA_PRX_BUILD */
/**
 * Interrupt handler for processing HWA1b RxFill interrupts (intstatus.d11bdest0_int).
 *
 * Interrupt is generated when the d11bdest write index is updated in memory.
 *
 * @param intstatus	Interrupt status.
 * @param cbdata	Context as specified during registration.
 * @return		Interrupts for which to reschedule the interrupt handler.
 */

static uint32
hwa_handler_rxfill(uint32 intstatus, void *cbdata)
{
	hwa_dev_t *dev = (hwa_dev_t*)cbdata;
	bool more = FALSE;

	if (dev->up && !dev->reinit) {
		(void)hwa_rxfill_pagein_rx_req(dev, 0, HWA_PROCESS_BOUND, &more);    // core 0
	}

	hwa_wl_flush_all(dev);
#ifdef WLSPP
	/* Kick start SPP scheduler */
	wlc_spp_schedule(dev->wlc);
#endif
	/* Reschedule worklet if needed */
	return more ? intstatus : 0;
}

#if defined(HWA_MLO_BUILD)

/**
 * ISR for processing HWA MLO RX interrupts (intstatus.bit20).
 *
 * @param intstatus	Interrupt status.
 * @param cbdata	Context as specified during registration.
 * @return		TRUE to request scheduling of the associated handler function.
 */

static bool
hwa_isr_mlo(uint32 intstatus, void *cbdata)
{
	hwa_dev_t *dev = (hwa_dev_t*)cbdata;

	/* Read interrupt status and call any registered handlers */
	hwa_intr_process(dev->osh, HWA_INTR_RXMLO);

	/* Don't request handler function */
	return FALSE;
}

/**
 * Interrupt handler for processing MLO RX interrupts.
 *
 * @param intstatus	Interrupt status.
 * @param cbdata	Context as specified during registration.
 * @return		Interrupts for which to reschedule the interrupt handler.
 */

static uint32
hwa_handler_mlo_all(uint32 intstatus, void *cbdata)
{
	hwa_dev_t *dev = (hwa_dev_t*)cbdata;
	uint32 reschedule = 0;
	bool more;

	if (dev->up && !dev->reinit) {
		if (intstatus & HWA_COMMON_RXMLOINTSTATUS_D11BDEST1_INT_MASK) {
			more = FALSE;
			(void)hwa_rxfill_pagein_rx_req(dev, 1, HWA_PROCESS_BOUND, &more); // core 1
			if (more) {
				reschedule |= HWA_COMMON_RXMLOINTSTATUS_D11BDEST1_INT_MASK;
			}
		}
		if (intstatus & HWA_COMMON_RXMLOINTSTATUS_D11BDEST2_INT_MASK) {
			more = FALSE;
			(void)hwa_rxfill_pagein_rx_req(dev, 2, HWA_PROCESS_BOUND, &more); // core 2
			if (more) {
				reschedule |= HWA_COMMON_RXMLOINTSTATUS_D11BDEST2_INT_MASK;
			}
		}
		if (intstatus & HWA_COMMON_RXMLOINTSTATUS_D11BDEST3_INT_MASK) {
			more = FALSE;
			(void)hwa_rxfill_pagein_rx_req(dev, 3, HWA_PROCESS_BOUND, &more); // core 3
			if (more) {
				reschedule |= HWA_COMMON_RXMLOINTSTATUS_D11BDEST3_INT_MASK;
			}
		}
	}

	hwa_wl_flush_all(dev);

	/* Kick start SPP scheduler */
	wlc_spp_schedule(dev->wlc);

	/* Reschedule worklet if needed */
	return reschedule;
}
#endif /* HWA_MLO_BUILD */

/**
 * Schedule HWA1b RxFill worklet (@see hwa_handler_rxfill).
 *
 * @param dev		HWA device handle.
 */

void
hwa_schedule_rxfill(hwa_dev_t *dev)
{
	ASSERT(dev != NULL);

#if defined(HWA_PRX_BUILD)
	if (g_prx_en) {
		hwa_intr_trigger(dev->osh, HWA_INTR_RXMPDU,
			HWA_COMMON_RXMPDUINTSTATUS_D11B1DEST0_INT_MASK);
	} else
#endif
	{
		hwa_intr_trigger(dev->osh, HWA_INTR_MAIN,
			HWA_COMMON_INTSTATUS_D11BDEST0_INT_MASK);
	}
}

#ifdef HWA_MLO_BUILD
#if defined(BCMMLC)
int
hwa_mlc_s2s_cmd_send(hwa_dev_t *dev, uint32 peer_unit, uint32 cmd, uint8 *param, uint param_len)
{
	hwa_mlc_s2s_msg_t *s2s_msg;
	hwa_mlc_s2s_data_t *data;
	const enum mlc_s2s_svc_e svc_idx = MLC_S2S_SVC_HWA;
	uint32 s2s_prio;
	int avail, seq_num;

	// Setup locals
	s2s_prio = MLC_S2S_PRIO_LO;
	s2s_msg = &(dev->s2s_msg);

	ASSERT((peer_unit != mlo_unit(dev->mlc_dev)) && (peer_unit < PCIE_IPC_MLO_UNIT_MAX));
	ASSERT(s2s_msg);

	// Avail space in S2S ring
	avail = mlc_s2s_prod_avail(dev->mlc_dev, peer_unit, s2s_prio, FALSE);
	if (avail <= 0) { // No space, bail out
		HWA_PRINT("===> S2S_SVC_HWA: XMIT: NO RESOURCE peer %u prio %u\n",
			peer_unit, s2s_prio);
		return BCME_NORESOURCE;
	}

	s2s_msg->hdr.rtg.mlo_unit = peer_unit;
	s2s_msg->hdr.rtg.s2s_prio = s2s_prio;
	s2s_msg->hdr.bytes = sizeof(mlc_s2s_msg_t) + sizeof(hwa_mlc_s2s_data_t) + param_len;
	s2s_msg->hdr.context = dev->mlo_unit;

	data = (hwa_mlc_s2s_data_t *)s2s_msg->data;
	data->command = cmd;
	data->length = param_len;
	if (param) {
		memcpy(data->buffer, param, param_len);
	}

	HWA_INFO(("===> S2S_SVC_HWA: XMIT MESSAGE %s" MLC_S2S_MSG_RTG_FMT "\n",
		(cmd == HWA_MLC_S2S_TXFIFO_CTX) ? "TX" : "RX",
		MLC_S2S_MSG_VAL(&s2s_msg->hdr)));
	seq_num = mlc_s2s_msg_xfer(dev->mlc_dev, svc_idx, &s2s_msg->hdr); // cannot fail
	BCM_REFERENCE(seq_num);
	HWA_INFO(("===> S2S_SVC_HWA: SUCCESS: seq_num %d\n", seq_num));

	return BCME_OK;
}

static void
hwa_mlc_s2s_cmd_recv(enum mlc_s2s_svc_e svc_idx, void *svc_cbdata,
	mlc_s2s_msg_t *s2s_msg, S2S_CONSUME_E *consumed)
{
	hwa_dev_t *dev = (hwa_dev_t *)svc_cbdata;
	hwa_mlc_s2s_data_t *data = (hwa_mlc_s2s_data_t *)s2s_msg->data;
	uint8 cmd = data->command;
	uint8 *param = data->buffer;
	uint16 param_len = data->length;
	uint32 peer_unit;

	HWA_ASSERT(svc_idx == MLC_S2S_SVC_HWA);

	HWA_INFO(("<=== s2s_msg @ %p S2S_SVC_HWA: RECV MESSAGE %s" MLC_S2S_MSG_RTG_FMT "\n",
		s2s_msg, (cmd == HWA_MLC_S2S_TXFIFO_CTX) ? "TX" : "RX",
		MLC_S2S_MSG_VAL(s2s_msg)));

	peer_unit = s2s_msg->rtg.mlo_unit;

	switch (cmd) {
	case HWA_MLC_S2S_TXFIFO_CTX:
		hwa_mlo_txfifo_process_fifo_ctx(&dev->txfifo, param, param_len);
		break;
	case HWA_MLC_S2S_RXFIFO_CTX:
		ASSERT(dev->mlo_role == MLC_ROLE_MAP);
		hwa_mlo_rxfill_process_fifo_ctx(&dev->rxfill, peer_unit, param, param_len);
		break;
	case HWA_MLC_S2S_RXMODE_CTX:
		hwa_mlo_rxmode_process(&dev->rxfill, param, param_len);
		break;
	default:
		break;
	}
}

int // Register a callback function for MLC_S2S_SVC_HWA
hwa_mlc_s2s_cb_register(hwa_dev_t *dev)
{
	if (!dev->mlc_dev)
		return BCME_UNSUPPORTED;

	mlc_s2s_svc_config(dev->mlc_dev, MLC_S2S_SVC_HWA, hwa_mlc_s2s_cmd_recv, dev);

	return BCME_OK;
}
#endif /* BCMMLC */

bool
hwa_mlo_is_enable(struct hwa_dev *dev)
{
	return dev->mlo_enab;
}

void // HWA MLO PRECONFIG PHASE
BCMATTACHMLOFN(hwa_mlo_preconfig)(struct hwa_dev *dev)
{
	uint32 v32;

	HWA_FTRACE(HWA00);

	HWA_ASSERT(dev != (hwa_dev_t*)NULL);

	if ((dev->mlo_enab == FALSE) || (dev->mlo_role == MLC_ROLE_UNK) ||
		(dev->mlo_total == 0)) {
		return;
	}

	// Set mlc_src_id in common/MLC_CTRL
	v32 = BCM_SBF(dev->mlo_unit, HWA_COMMON_MLC_CTRL_MLC_SRC_ID);
	HWA_WR_REG_NAME(HWA00, dev->regs, common, mlc_ctrl, v32);

	// MAP set share_req to own the Rx Core1~Core3 before hwa_up because
	// MAP need to access RxCore2 registers in hwa_mlo_rxfill_preinit()
	if ((HWACOMBO(dev->corerev) && (dev->mlo_role == MLC_ROLE_MAP)) ||
		(HWAREV_IS(dev->corerev, 137) &&
		(mlc_dualcore_mode(dev->mlc_dev) == DUALCORE_B))) {
		v32 = HWA_RD_REG_NAME(HWA00, dev->regs, common, module_clk_enable);
		// Request to own the share mlo rxcores
		v32 |= BCM_SBF(1, HWA_COMMON_MODULE_CLK_ENABLE_SHARE_REQ);

		HWA_WR_REG_NAME(HWA00, dev->regs, common, module_clk_enable, v32);

		// MAP spinwait for share_grant
		SPINWAIT(!BCM_GBIT(HWA_RD_REG_NAME(HWA00, dev->regs, common,
			module_clkavail), HWA_COMMON_MODULE_CLKAVAIL_SHARE_GRANT),
			HWA_MODULE_SHARE_GRANT_WAIT_US);

		v32 = HWA_RD_REG_NAME(HWA00, dev->regs, common, module_clkavail);
		if (!BCM_GBIT(v32, HWA_COMMON_MODULE_CLKAVAIL_SHARE_GRANT)) {
			HWA_ERROR(("HWA[%d]:%s: Cannot grant share mlo rxcores\n",
				dev->unit, __FUNCTION__));
			hwa_macdbg_dump(dev);
			OSL_SYS_HALT();
		}
	}

#if defined(BCMMLC)
	/* At this stage dev->mlc_dev should be setup,
	 * so we are good to go for s2s service configuration
	 */
	// Register MLC S2S callback.
	hwa_mlc_s2s_cb_register(dev);
#endif
}

void // HWA MLO CONFIG PHASE
BCMATTACHMLOFN(hwa_mlo_config)(struct hwa_dev *dev)
{
	wlc_info_t *wlc;

	HWA_TRACE(("\n\n+++++ HWA[%d] MLO CONFIG PHASE BEGIN +++++\n\n", dev->unit));
	HWA_FTRACE(HWA00);

	HWA_ASSERT(dev != (hwa_dev_t*)NULL);
	wlc = (wlc_info_t *)dev->wlc;
	BCM_REFERENCE(wlc);

	if ((dev->mlo_enab == FALSE) || (dev->mlo_role == MLC_ROLE_UNK) ||
		(dev->mlo_total == 0)) {
		return;
	}

	HWA_PRINT("%s mlo_unit<%d> mlo_role<%s> mlo_total<%d>\n", HWApp, dev->mlo_unit,
		(dev->mlo_role == MLC_ROLE_MAP) ? "MAP" : "AAP", dev->mlo_total);

	if (dev->mlo_role == MLC_ROLE_MAP) {
		// Always use MAP's MLO txfifo content and use tid2linkmap to control the tx path.
		// Singlelink or dual link or triple link
		int fifo_map, hw_fifo_aap, iter;
		uint32 peer_unit;

		// Send MAP MLO RX mode to AAP
		hwa_mlo_rxmode_config(&dev->rxfill);

		fifo_map = WLC_HW_TX_FIFO_MLO_START(wlc);
		for (iter = 0; iter < WLC_HW_NFIFO_MLO(wlc); iter++, fifo_map++) {
			for (peer_unit = 1; peer_unit < dev->mlo_total; peer_unit++) {
				if (dev->mlc_dev->state < mlc_state_sync_e) {
					/* send MAP MLO txfifo config to all active AAPs */
					if (!MLO_UNIT_IS_ACTIVE(dev->mlc_dev, peer_unit)) {
						continue;
					}
				}
#if defined(MLC_REBIND)
				else {
					/* send MAP MLO txfifo config to the pending active AAP */
					if (!MLO_UNIT_IS_PEND_ACTIVE(dev->mlc_dev, peer_unit)) {
						continue;
					}
				}
#endif /* MLC_REBIND */
				if (iter < mlo_nfifo(dev->mlc_dev, peer_unit)) {
					hw_fifo_aap = mlo_hw_fifo_start(dev->mlc_dev, peer_unit);
					hw_fifo_aap += iter;
					hwa_mlo_txfifo_config(&dev->txfifo, fifo_map,
						peer_unit, hw_fifo_aap);
				}
			}
		}
	} else {
		// Send MLO rxfifo context from AAP to MAP
		hwa_mlo_rxfill_config(&dev->rxfill);
	}

	HWA_TRACE(("\n\n----- HWA[%d] MLO CONFIG PHASE DONE -----\n\n", dev->unit));
}

void *
hwa_mlo_rx_dma_regs(hwa_dev_t *dev, uint32 fifo)
{
	return (void *)(uintptr)((volatile uint8*)(&dev->mlo_mac_regs->rcv0) +
		(sizeof(fifo64_t) * fifo));
}

void
hwa_mlo_rcvlazy_update(hwa_dev_t *dev, uint32 intrcvlazy)
{
	HWA_WR_REG_ADDR(HWApp, &dev->mlo_mac_regs->intrcvlzy0, intrcvlazy);
	HWA_WR_REG_ADDR(HWApp, &dev->mlo_mac_regs->intrcvlzy1, intrcvlazy);
}

void
hwa_mlo_role_reconfig(struct hwa_dev *dev, uint8 new_mlo_unit)
{
	uint32 core;
	uint32 mlo_rx_depth;

	if (!dev->mlo_enab)
		return;

	dev->mlo_unit = new_mlo_unit;
	dev->mlo_role = (new_mlo_unit == MLC_UNIT_MAP) ? MLC_ROLE_MAP : MLC_ROLE_AAP;

	if (new_mlo_unit == MLC_UNIT_MAP) {
		if (HWACOMBO(dev->corerev)) {
			uint32 v32;
			v32 = HWA_RD_REG_NAME(HWA00, dev->regs, common, module_clk_enable);
			// Request to own the share mlo rxcores
			v32 |= BCM_SBF(1, HWA_COMMON_MODULE_CLK_ENABLE_SHARE_REQ);

			HWA_WR_REG_NAME(HWA00, dev->regs, common, module_clk_enable, v32);

			// MAP spinwait for share_grant
			SPINWAIT(!BCM_GBIT(HWA_RD_REG_NAME(HWA00, dev->regs, common,
				module_clkavail), HWA_COMMON_MODULE_CLKAVAIL_SHARE_GRANT),
				HWA_MODULE_SHARE_GRANT_WAIT_US);

			v32 = HWA_RD_REG_NAME(HWA00, dev->regs, common, module_clkavail);
			if (!BCM_GBIT(v32, HWA_COMMON_MODULE_CLKAVAIL_SHARE_GRANT)) {
				HWA_ERROR(("HWA[%d]:%s: Cannot grant share mlo rxcores\n",
					dev->unit, __FUNCTION__));
				hwa_macdbg_dump(dev);
				OSL_SYS_HALT();
			}
		}

		hwa_mlo_rxfill_preinit(&dev->rxfill, HWA_MLO_RX_CORE);

		// AAP -> MAP: Reserve HDBM packets for MAP's own MLO RX core 1
		mlo_rx_depth = hwa_rxfill_fifo_depth(dev, 1);
		dev->hbm_avail_sw -= mlo_rx_depth;
		dev->hbm_mlo_rxcore_reserved[1] = mlo_rx_depth;
		dev->hbm_avail_low_wtrmrk = dev->hbm_avail_sw;
	} else {
		// MAP -> AAP: Restore all MLO RX core reservations
		for (core = 1; core < HWA_RX_CORES_MAX; core++) {
			if (dev->hbm_mlo_rxcore_reserved[core] > 0) {
				dev->hbm_avail_sw += dev->hbm_mlo_rxcore_reserved[core];
				dev->hbm_mlo_rxcore_reserved[core] = 0;
			}
		}
		dev->hbm_avail_low_wtrmrk = dev->hbm_avail_sw;
	}
}
#endif /* HWA_MLO_BUILD */

#ifdef HWA_FATAL_REINIT_BUILD
bool
hwa_is_fatal_reinit(struct hwa_dev *dev)
{
	return dev->fatal_reinit;
}

/* Worklet callback: runs in the scheduler context after hwa_pktpgr_fatal_error()
 * returns.  Executes the recovery path from a safe top-level context so the
 * original deep callback chain (e.g. page-in polling) can fully unwind first.
 * Returns FALSE so the worklet is not automatically rescheduled.
 */
bool
hwa_fatal_worklet_fn(void *cbdata)
{
	hwa_dev_t *dev = (hwa_dev_t *)cbdata;

	HWA_PRINT("HWA[%d] %s: targeted MAC DMA + HWA reinit\n", dev->unit, __FUNCTION__);
	hwa_wlc_fatal_reinit(dev);

	return FALSE; /* do not reschedule */
}
#endif /* HWA_FATAL_REINIT_BUILD */
