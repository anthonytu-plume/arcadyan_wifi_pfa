/*
 * HWA library routines for PCIE facing blocks: HWA1a, HWA2b, HWA3a, and HWA4b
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
 * $Id: hwa_pcie.c 880313 2026-10-09 10:28:24Z $
 *
 * vim: set ts=4 noet sw=4 tw=80:
 * -*- Mode: C; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*-
 */

/*
 * This file implements the PCIe-facing HWA (Hardware Accelerator) blocks that
 * interface with the PCIe host (DHD driver in Full Dongle mode). These blocks
 * handle the data path between the host and HWA, managing RX work item posting,
 * RX completion notifications, TX work item posting, and TX completion notifications.
 *
 * Main Responsibilities:
 * ---------------------
 * 1. HWA1a (RxPost) - RX Post Block:
 *    - hwa_rxpost_preinit() / hwa_rxpost_free(): Pre-initialize/free RxPost resources
 *    - hwa_rxpost_init() / hwa_rxpost_deinit(): Initialize/deinitialize RxPost block
 *    - hwa_rph_allocate() / hwa_rph_reclaim(): Allocate/reclaim RX Post Host buffers
 *    - hwa_rxpost_dump(): Debug dump for RxPost block
 *    - Receives RX work items (WI) from PCIe host via H2D (Host-to-Dongle) ring
 *    - Supports multiple WI formats: CWI32, CWI64, ACWI32, ACWI64 (Compact/Aggregated)
 *    - Manages RPH (RX Post Host) buffer allocation and tracking
 *    - Configures PCIe IPC ring interface for RX posting
 *    - Handles work item aggregation (up to 4 items per aggregated WI)
 *
 * 2. HWA2b (RxCPLE) - RX Completion Block:
 *    - hwa_rxcple_wi_add() / hwa_rxcple_wi_add_rch(): Add RX completion work items
 *    - hwa_rxcple_commit() / hwa_rxcple_flush(): Commit/flush completion work items
 *    - hwa_rxcple_wi_push_to_host(): Push completion WIs to host
 *    - hwa_rxcple_wi_add_from_host(): Pull completion WIs from host (PSPL mode)
 *    - Processes RX completion information (SDU, RCH) from MAC layer
 *    - Posts RX completion notifications to PCIe host via D2H (Dongle-to-Host) ring
 *    - Manages aggregated completion work items (ACWI) for efficiency
 *    - Supports CED (Completion Entry Descriptor) queue for batch processing
 *    - Handles completion work item allocation and recycling
 *
 * 3. HWA3a (TxPost) - TX Post Block:
 *    - hwa_txpost_attach() / hwa_txpost_detach(): Initialize/cleanup TxPost block
 *    - hwa_txpost_init() / hwa_txpost_deinit(): Initialize/deinitialize TxPost
 *    - hwa_txpost_schedcmd(): Handle flowring schedule commands
 *    - hwa_txpost_pktchain_consume(): Consume packet chains from host
 *    - hwa_txpost_frc_config() / hwa_txpost_frc_restore(): Configure/restore FlowRingConfig
 *    - hwa_txpost_sada_add() / hwa_txpost_sada_delete(): Manage SADA (Source Address/DA) LUT
 *    - hwa_txpost_flow_add() / hwa_txpost_flow_delete(): Manage Flow ID LUT
 *    - Receives TX work items from PCIe host via H2D ring
 *    - Manages FlowRingConfig (FRC) table for TX flow control
 *    - Handles priority LUT, SADA LUT, and Flow ID LUT for packet routing
 *    - Processes schedule commands for flowring activation/deactivation
 *    - Manages TX buffer allocation from TxBM (TX Buffer Manager)
 *    - Supports packet chain posting to HWA3b (TxFIFO)
 *
 * 4. HWA4b (TxCPLE) - TX Completion Block:
 *    - hwa_txcple_wi_add(): Add TX completion work items
 *    - hwa_txcple_commit() / hwa_txcple_flush(): Commit/flush completion work items
 *    - Processes TX completion information from MAC layer (HWA4a)
 *    - Posts TX completion notifications to PCIe host via D2H ring
 *    - Manages aggregated completion work items (ACWI)
 *    - Handles completion work item allocation and recycling
 *    - Supports flowring read pointer synchronization
 *
 * 5. Completion Engine (CPLE) Common Infrastructure:
 *    - _hwa_cple_attach() / _hwa_cple_dettach(): Attach/detach completion engines
 *    - __hwa_cple_allocate() / __hwa_cple_prepare(): Allocate/prepare ACWI
 *    - __hwa_cple_refresh() / __hwa_cple_commit() / __hwa_cple_flush(): ACWI management
 *    - Manages CEDQ (Completion Entry Descriptor Queue) for batch processing
 *    - Handles AWI (Aggregated Work Item) ring management
 *    - Supports lazy and sync commit modes for optimal performance
 *
 * 6. FlowRing Management:
 *    - hwa_txpost_frc_init(): Initialize FlowRingConfig table
 *    - hwa_txpost_frc_config(): Configure individual flowrings
 *    - hwa_txpost_frc_customize(): Customize flowring parameters
 *    - hwa_txpost_frc_restore(): Restore flowring to default state
 *    - Manages flowring state (active, suspended, deleted)
 *    - Handles flowring priority and scheduling
 *
 * 7. Lookup Table (LUT) Management:
 *    - Priority LUT: Maps interface/priority to flowring IDs
 *    - SADA LUT: Maps source/destination addresses to flowring IDs
 *    - Flow ID LUT: Maps EA/IFID/priority to flowring IDs
 *    - Supports hardware-accelerated packet classification
 *
 * 8. PCIe IPC Integration:
 *    - Interfaces with PCIe IPC (Inter-Processor Communication) rings
 *    - Manages H2D and D2H ring interfaces
 *    - Handles ring memory allocation and configuration
 *    - Supports 32-bit and 64-bit host addressing
 *    - Manages host coherency and addressing modes
 *
 * 9. Packet Pager Integration:
 *    - hwa_txpost_pagein operations: Handle TX packet page-in from host
 *    - hwa_rxcple PSPL operations: Handle RX completion via Packet Pager
 *    - Supports host memory offload scenarios
 *    - Manages DBM (Data Buffer Manager) integration
 *
 * 10. Statistics and Debugging:
 *     - hwa_rxpath_stats_dump(): Dump RX path statistics
 *     - hwa_txpost_stats_dump(): Dump TX post statistics
 *     - hwa_cpleng_stats_dump(): Dump completion engine statistics
 *     - Comprehensive debug dump functions for all blocks
 *     - Register dumping capabilities
 *     - FlowRing and LUT state dumping
 *
 * 11. Buffer Management:
 *     - RX Post Host (RPH) buffer allocation and tracking
 *     - TX buffer allocation from TxBM
 *     - Completion work item buffer management
 *     - Supports buffer recycling and reuse
 *
 * Architecture:
 * ------------
 * The file implements PCIe-facing HWA blocks that sit between the PCIe host
 * (DHD driver) and the HWA core library (hwa_lib.c). These blocks provide
 * hardware acceleration for host-dongle communication:
 * - RX: Host posts RX buffers -> HWA1a -> HWA1b -> MAC -> HWA2b -> Host completion
 * - TX: Host posts TX packets -> HWA3a -> HWA3b -> MAC -> HWA4a -> HWA4b -> Host completion
 *
 * Data Flow:
 * ---------
 * RX Path: Host (RPH) -> HWA1a (RxPost) -> HWA1b (RxFill) -> MAC -> HWA2b (RxCPLE) -> Host
 * TX Path: Host (TX WI) -> HWA3a (TxPost) -> HWA3b (TxFIFO) -> MAC -> HWA4b (TxCPLE) -> Host
 *
 * Work Item Formats:
 * -----------------
 * - CWI32/CWI64: Compact Work Item (32/64-bit host addressing)
 * - ACWI32/ACWI64: Aggregated Compact Work Item (up to 4 items per WI)
 * - Supports work item aggregation for improved efficiency
 *
 * Build-time Configuration:
 * ------------------------
 * The file supports conditional compilation based on:
 * - HWA_TXPOST_FRC_OFFLOAD: FlowRingConfig offload support
 * - HWA_TXPOST_FREEIDXTX: TX free index ring support
 * - HWA_NO_LUT: Disable lookup table support
 *
 * Integration Points:
 * ------------------
 * - pciedev.c: PCIe device interface
 * - pciedev_txflow.c: TX flow management
 * - bcmmsgbuf.h: Message buffer protocol
 * - wlc_sqs.c: Station Queue Status
 * - wlc_taf.c: Traffic Analysis Framework
 * - wlc_cfp.c: CFP (Control Frame Processing)
 * - wlc_amsdu.c: AMSDU processing
 */

#include <typedefs.h>
#include <osl.h>
#include <bcmutils.h>
#include <bcmendian.h>
#include <bcmstdlib_s.h>
#include <dngl_api.h>
#include <pciedev.h>
#include <pciedev_txflow.h>
#include <bcmmsgbuf.h>
#include <bcmhme.h>
#include <hwa_lib.h>
#include <d11_cfg.h>
#include <bcm_buzzz.h> // BUZZZ for Full Dongle
#include <wlc_cfg.h>
#include <sbtopcie.h> // sbtopcie_cpy32()
#include <pciedev_dmaindices.h>
#include <pciedev_priv.h>
#include <pciedev_sqs.h>
#include <wlc_spp.h>
#ifdef WLSQS
#include <wlc_sqs.h>
#endif
#ifdef WLTAF
#include <wlc_taf.h>
#endif
#include <wlc_amsdu.h>
#ifdef WLCFP
#include <wlc_cfp.h>
#endif
#ifdef SW_PAGING
#include <swpaging.h>
#endif

//+ ----------------------------------------------------------------------------

/*
 * -----------------------------------------------------------------------------
 * Section: HWA1a RxPost Block
 * -----------------------------------------------------------------------------
 *
 * CONFIG:
 * -------
 * - hwa_rxpost_init() configures the HWA1a RxPost Host2Dongle Ring. Currently
 *   only a single RxPost ring is supported. May be extended to multiple RxPost
 *   rings, dedicated per MAC Core, by reserving multiple ring index in the PCIE
 *   Full Dongle IPC. HWA-2.0 does not support seqnum auditing.
 *   In the event that HWA1b RxFill block is not built, a h2s RxPost interface
 *   is instantiated to transfer RxPost work items to software.
 *
 * RUNTIME:
 * --------
 * - hwa_rph_allocate() - When HWA1b is also enabled, SW may allocated a RPH
 *   that was posted by the Host. This would allow SW to construct an 802.3
 *   packet in dongle for reception in the host. RPH may NOT be used for dongle
 *   originating events or ioctls. PCIE FD specifies explicit buffers for ioctls
 *   and events. There is no use case currently for dongle SW autonomously
 *   sourcing Rx packets to host.
 *
 * DEBUG:
 * ------
 * - hwa_rxpost_dump()
 *
 * -----------------------------------------------------------------------------
 */

#if (HWA_AGGR_MAX != 4)
#error "HWA-2.0 1a RxPost WI is bounded to a max aggregation of size 4"
#endif

// Format of RxPort work item. Aggregate forms default to HWA_RXPOST_AGGR_MAX
typedef enum hwa_rxpost_wi_format
{
	HWA_RXPOST_CWI32_FORMAT  = 0,       // !Aggregate Compact 32 bit haddr
	HWA_RXPOST_CWI64_FORMAT  = 1,       // !Aggregate Compact 64 bit haddr
	HWA_RXPOST_ACWI32_FORMAT = 2,       //  Aggregate Compact 32 bit haddr
	HWA_RXPOST_ACWI64_FORMAT = 3,       //  Aggregate Compact 64 bit haddr
	HWA_RXPOST_WI_FORMAT_MAX = 4
} hwa_rxpost_wi_format_t;

// No handlers required when RxFill is built
#define hwa_rxpost_cwi32_parser  ((hwa_rxpost_wi_parser_fn_t)NULL)
#define hwa_rxpost_cwi64_parser  ((hwa_rxpost_wi_parser_fn_t)NULL)
#define hwa_rxpost_acwi32_parser ((hwa_rxpost_wi_parser_fn_t)NULL)
#define hwa_rxpost_acwi64_parser ((hwa_rxpost_wi_parser_fn_t)NULL)

// HWA1a possible combinations of RxPost WorkItems and their sizes
// HWA-2.0: ~0 is used to indicate undefined offsets of length or address fields
const hwa_rxpost_config_t hwa_rxpost_config[HWA_RXPOST_WI_FORMAT_MAX] =
{
	{ hwa_rxpost_cwi32_parser, (uint8)HWA_RXPOST_CWI32_FORMAT,
		(uint8)sizeof(hwa_rxpost_cwi32_t),   ~0,  4, "CWI32" },
	{ hwa_rxpost_cwi64_parser, (uint8)HWA_RXPOST_CWI64_FORMAT,
		(uint8)sizeof(hwa_rxpost_cwi64_t),   ~0,  8, "CWI64" },
	{ hwa_rxpost_acwi32_parser, (uint8)HWA_RXPOST_ACWI32_FORMAT,
		(uint8)sizeof(hwa_rxpost_acwi32_t), ~0, ~0, "ACWI32" },
	{ hwa_rxpost_acwi64_parser, (uint8)HWA_RXPOST_ACWI64_FORMAT,
		(uint8)sizeof(hwa_rxpost_acwi64_t), ~0, ~0, "ACWI64" }
};

int // HWA1a: Allocate resources configuration for HWA1a block
hwa_rxpost_preinit(hwa_rxpost_t *rxpost)
{
	hwa_dev_t *dev;

	HWA_FTRACE(HWA1a);

	// Audit pre-conditions
	dev = HWA_DEV(rxpost);

	// Setup locals

	// PCIE IPC capability advertized by host: haddr and wi aggr
	if (dev->host_addressing == HWA_32BIT_ADDRESSING) { // 32bit host
		rxpost->config = (const hwa_rxpost_config_t*)
			((dev->wi_aggr_cnt == 0) ?
			 &hwa_rxpost_config[HWA_RXPOST_CWI32_FORMAT] :
			 &hwa_rxpost_config[HWA_RXPOST_ACWI32_FORMAT]);
	} else { // HWA_64BIT_ADDRESSING 64bit host
		rxpost->config = (const hwa_rxpost_config_t*)
			((dev->wi_aggr_cnt == 0) ?
			 &hwa_rxpost_config[HWA_RXPOST_CWI64_FORMAT] :
			 &hwa_rxpost_config[HWA_RXPOST_ACWI64_FORMAT]);
	}

	// Configure RxPost
	HWA_TRACE(("%s %s config parser<%p> format<%u> size<%u>\n",
		HWA1a, rxpost->config->wi_name, rxpost->config->wi_parser,
		rxpost->config->wi_format, rxpost->config->wi_size));

	// Initialize the RxPost memory AXI memory address
	rxpost->rxpost_addr = hwa_axi_addr(dev, HWA_AXI_RXPOST_MEMORY);

	return HWA_SUCCESS;

}

void // HWA1a: Free resources for HWA1a block
hwa_rxpost_free(hwa_rxpost_t *rxpost)
{
}

int // HWA1a initialization, supports only 1 core
hwa_rxpost_init(hwa_rxpost_t *rxpost)
{
	uint32 u32, core;
	hwa_dev_t *dev;
	hwa_regs_t *regs;
	pcie_ipc_rings_t *pcie_ipc_rings;
	pcie_ipc_ring_mem_t *pcie_ipc_ring_mem;
	hwa_rx_regs_t *rx_regs;
	uint32 alloc_rph_low_th = HWA_ALLOC_RPH_LOW_TH;
	uint8 d11b_axi;
	uint8 int_d11b_wr;

	HWA_FTRACE(HWA1a);

	// Audit pre-conditions
	dev = HWA_DEV(rxpost);
	HWA_ASSERT(dev->pcie_ipc_rings != (pcie_ipc_rings_t*)NULL);
	HWA_ASSERT((dev->pcie_ipc->hcap1 & PCIE_IPC_HCAP1_HWA_RXPOST_IDMA) != 0);

	// Setup locals
	regs = dev->regs;
	pcie_ipc_rings = dev->pcie_ipc_rings;
	d11b_axi = HWA_D11B_USE_AXI(dev) ? 1 : 0;
	int_d11b_wr = d11b_axi;

	// Allow hwa_rxpath_dma_reclaim() to run again on the next HWA down.
	dev->rxpath_dma_reclaimed = FALSE;

	// Single Host2Dongle RxPost common ring serves multiple MAC cores.
	pcie_ipc_ring_mem =
		HWA_UINT2PTR(pcie_ipc_ring_mem_t, pcie_ipc_rings->ring_mem_daddr32)
		+ BCMPCIE_H2D_MSGRING_RXPOST_SUBMIT;

	// There is only one RxPost ring shared by 5 cores.
	// So only core0 has RxPost ring related registers.
	// Only configure those register on core0

	// Configure Host2Dongle RxPost common ring in HWA1a
	HWA_ERROR(("%s H2D RxPost ring: id<%u> type<%u>"
		" item_type<%u> max_items<%u> len_item<%u>\n",
		HWA1a, pcie_ipc_ring_mem->id, pcie_ipc_ring_mem->type,
		pcie_ipc_ring_mem->item_type, pcie_ipc_ring_mem->max_items,
		pcie_ipc_ring_mem->item_size));

	HWA_ERROR(("%s item_size %u %s config parser<%p> format<%u> size<%u>\n", HWA1a,
		pcie_ipc_ring_mem->item_size, rxpost->config->wi_name, rxpost->config->wi_parser,
		rxpost->config->wi_format, rxpost->config->wi_size));

	HWA_ASSERT(pcie_ipc_ring_mem->item_size == rxpost->config->wi_size);

	// Configure H2D Rxpost ring base address in host memory
	HWA_WR_REG_NAME(HWA1a, regs, rx, rxpsrc_ring_addr_lo,
		HADDR64_LO(pcie_ipc_ring_mem->haddr64));
	u32 = HWA_HOSTADDR64_HI32(HADDR64_HI(pcie_ipc_ring_mem->haddr64));
	HWA_WR_REG_NAME(HWA1a, regs, rx, rxpsrc_ring_addr_hi, u32);

	/* The item_size/4 is dangerous, when I get CWI/ACWI, the item_size will
	 * be length of a _cwi32_t or _cwi64_t or _acwi32_t or _acwi64_t and no
	 * need for a /4
	 * NOTE: We do need a/4 because HWA_RX_RXPSRC_RING_CFG_ELSIZE is in 4 byte unit.
	 */
	u32 = (0U
		// | BCM_SBIT(HWA_RX_RXPSRC_RING_CFG_SEQNUMENABLE)
		// | BCM_SBIT(HWA_RX_RXPSRC_RING_CFG_SEQNUM_OR_POLARITY)
		// | BCM_SBIT(HWA_RX_RXPSRC_RING_CFG_SEQNUM_WIDTH)
		| BCM_SBIT(HWA_RX_RXPSRC_RING_CFG_UPDATE_RDIDX)
		| BCM_SBIT(HWA_RX_RXPSRC_RING_CFG_UPDATE_RDIDX_RD_AFTER_WR)
		// | BCM_SBIT(HWA_RX_RXPSRC_RING_CFG_TEMPLATE_NOTPCIE) always FALSE!
		| BCM_SBF(dev->host_coherency, HWA_RX_RXPSRC_RING_CFG_TEMPLATE_COHERENT)
		| BCM_SBF(0, HWA_RX_RXPSRC_RING_CFG_TEMPLATE_ADDREXT)
		| BCM_SBF(pcie_ipc_ring_mem->item_size/4, HWA_RX_RXPSRC_RING_CFG_ELSIZE)
		| BCM_SBF(pcie_ipc_ring_mem->max_items, HWA_RX_RXPSRC_RING_CFG_DEPTH)
		| 0U);
	HWA_WR_REG_NAME(HWA1a, regs, rx, rxpsrc_ring_cfg, u32);

	u32 = (0U
		| BCM_SBF(HWA_RXPOST_INTRAGGR_COUNT,
		        HWA_RX_RXPSRC_INTRAGGR_SEQNUM_CFG_AGGR_COUNT)
		// | BCM_SBF(0, HWA_RX_RXPSRC_INTRAGGR_SEQNUM_CFG_SEQNUM_MODULO_HI)
		| BCM_SBF(HWA_RXPOST_INTRAGGR_TMOUT,
		        HWA_RX_RXPSRC_INTRAGGR_SEQNUM_CFG_AGGR_TIMER)
		| 0U);
	HWA_WR_REG_NAME(HWA1a, regs, rx, rxpsrc_intraggr_seqnum_cfg, u32);

	// H2D RxPost Seqnum not supported
	u32 = (0U
		// | BCM_SBF(0, HWA_RX_RXPSRC_SEQNUM_CFG_START_SEQNUMPOL)
		// | BCM_SBF(0, HWA_RX_RXPSRC_SEQNUM_CFG_SEQNUM_POS)
		// | BCM_SBF(0, HWA_RX_RXPSRC_SEQNUM_CFG_SEQNUM_MODULO_LO
		| 0U);
	HWA_WR_REG_NAME(HWA1a, regs, rx, rxpsrc_seqnum_cfg, u32);

	// Configure H2D RxPost Ring RD Index
#if !defined(SBTOPCIE_INDICES)
	u32 = pcie_ipc_rings->h2d_rd_daddr32 +
		BCMPCIE_RW_INDEX_OFFSET(HWA_PCIE_RW_INDEX_SZ,
		BCMPCIE_H2D_MSGRING_RXPOST_SUBMIT_IDX);
	HWA_WR_REG_NAME(HWA1a, regs, rx, rxpsrc_rdindexupd_addr_lo, u32);
	HWA_WR_REG_NAME(HWA1a, regs, rx, rxpsrc_rdindexupd_addr_hi, 0);
#else
	u32 = HADDR64_LO(pcie_ipc_rings->h2d_rd_haddr64) +
		BCMPCIE_RW_INDEX_OFFSET(HWA_PCIE_RW_INDEX_SZ,
		BCMPCIE_H2D_MSGRING_RXPOST_SUBMIT_IDX);
	HWA_WR_REG_NAME(HWA1a, regs, rx, rxpsrc_rdindexupd_addr_lo, u32);
	HWA_WR_REG_NAME(HWA1a, regs, rx, rxpsrc_rdindexupd_addr_hi,
		HWA_HOSTADDR64_HI32(HADDR64_HI(pcie_ipc_rings->h2d_rd_haddr64)));
#endif /* !SBTOPCIE_INDICES */

	HWA_ERROR(("%s rxpost_data_buf_len<%u>\n", HWA1a, pcie_ipc_rings->rxpost_data_buf_len));

	/* rxpdestfifo_max_items FW programmed max items that will fit in the
	 * hwa internal rxpdest fifo. This should be programmed by FW based on
	 * the rxp memory size available (see capability) and the size of rxp
	 * workitem entry.
	 */
	u32 = HWA_RXPOST_LOCAL_MEM_SIZE / pcie_ipc_ring_mem->item_size;

	/* In hwa_rxpost_reclaim we use 8bits width rxpdestfifo_wrptr and rxpdestfifo_rdptr
	 * indices to reclaim RxPost localfifo so the rxpdestfifo_max_items cannot bigger
	 * then 256, otherwise RPH leakage will be happen during DPD.
	 */
	u32 = MIN(u32, 256);

	/* HWA2.4, driver could pull out the RxPost workitem from local FIFO to D11B.
	 * The max items in rxp_localfifo could be 512/256 depending on the item_size.
	 * If there is no enough space in d11b ring to hold those RPHs.
	 * The drain process will not finish due to rxp_localfifo is not empty.
	 * So reduce the max items to avoid this situation.
	 */
	if (u32 >= (NRXD / 2)) {
		/* Engineer may reduce the WL_NRXD compile flag for test */
		/* coverity[dead_error_line] : This condition is valid for test */
		u32 = (NRXD / 2) - 8;
	}
	HWA_WR_REG_NAME(HWA1a, regs, rx, rxp_localfifo_cfg_status, u32);

	/* When enable alloc_rph_wait, HWA1a will wait for resource and then
	 * generate the response.
	 * Disable this option to generate response immediately.
	 */
	u32 = HWA_RD_REG_NAME(HWA1a, regs, rx, alloc_rph_cfg);
	u32 = BCM_CBIT(u32, HWA_RX_ALLOC_RPH_CFG_ALLOC_RPH_WAIT);

	/* Set alloc_rph_rsv_en (bit 29) as 1.
	 * Then alloc_rph will check if avail rph count is larger than
	 * rph_reserve before processing alloc_rph.
	 */
	u32 |= BCM_SBIT(HWA_RX_ALLOC_RPH_CFG_ALLOC_RPH_RSV_EN);
#ifdef HWA_MLO_BUILD
	/* alloc_rph_low_threshold was checked before requesting next RPH
	 * during alloc_rph processing. Set it as 4 (map) or 2 (aap) to
	 * avoid contention among alloc_rph and 1b.
	 */
	if (dev->mlo_role == MLC_ROLE_MAP) {
		alloc_rph_low_th = HWA_ALLOC_RPH_LOW_TH_MLO;
	}
#endif /* HWA_MLO_BUILD */
	u32 |= BCM_SBF_REV(alloc_rph_low_th,
		HWA_RX_ALLOC_RPH_CFG_ALLOC_RPH_LOW_THRESHOLD,
		dev->corerev);
	HWA_WR_REG_NAME(HWA1a, regs, rx, alloc_rph_cfg, u32);

	// Below register is configured per core for MLO
	FOREACH_ACTIVE_HWA_RX_CORE(dev, core) {
		rx_regs = dev->rx_regs[core];

		// Configure the H2D Compact RxPost fields
		u32 = (0U
			| BCM_SBF(pcie_ipc_rings->rxpost_data_buf_len,
				HWA_RX_RXPSRC_RING_HWA2CFG_RXP_DATA_BUF_LEN)
			| BCM_SBF(dev->wi_aggr_cnt/2,
				HWA_RX_RXPSRC_RING_HWA2CFG_PKTS_PER_AGGR)
			| BCM_SBF((dev->wi_aggr_cnt > 0),
				HWA_RX_RXPSRC_RING_HWA2CFG_RXP_AGGR_MODE)
			| 0U);

		// Setup Rx Block with RxLfrag databuffer offset in words and to
		// use ext/internal D11Bdest and default Rxblock to PAGER mode
		// If pp_alloc_freerph is set, the alloc_rph request may
		// be fulfilled by taking the rph from free_rph request.
		u32 |= BCM_SBIT(HWA_RX_RXPSRC_RING_HWA2CFG_PP_ALLOC_FREERPH)
			| BCM_SBF(int_d11b_wr,
				HWA_RX_RXPSRC_RING_HWA2CFG_PP_INT_D11B_WR);
		// 6717, PP page size 256/320/384. unit in 64 bytes
		u32 |= BCM_SBF((sizeof(hwa_pp_lbuf_t) / 64),
			HWA_RX_RXPSRC_RING_HWA2CFG_PP_PAGE_SIZE);
		u32 |= BCM_SBF(d11b_axi, HWA_RX_RXPSRC_RING_HWA2CFG_PP_INT_D11B)
			| BCM_SBIT(HWA_RX_RXPSRC_RING_HWA2CFG_PP_PAGER_MODE);
		HWA_WR_REG_ADDR(HWA1b, &rx_regs->rxpsrc_ring_hwa2cfg, u32);

		// Software may reserve RPH when HWA1a and HWA1b are built.
		// Rx pktfetch needs to use RPH.

		// Single RxPost serving both cores, presently.
		// HWA_RPH_RESERVE_COUNT can be 0 in PKTPGR mode.
		// RxFill(1b) only take RxPost workitem when RxPost available count
		// was larger than reserve_count.
		// When reserve_count was set to 255, RxFill(1b) stopped consuming RxPost workitem.
		// So it only consumed free_rph.
		u32 = HWA_RPH_RESERVE_COUNT(dev->corerev);
		if (HWA_D11B_RECYCLE_HW_RPH()) {
			u32 = HWA_RPH_RESERVE_COUNT_MAX;
		}
		HWA_WR_REG_ADDR(HWA1b, &rx_regs->rph_reserve_cfg, u32);

		if (HWAREV_GE(dev->corerev, 136)) {
			// Disable HWA1b HDBM pre-allocation
			u32 = HWA_RD_REG_ADDR(HWA1x, &rx_regs->recycle_cfg);
			u32 |= BCM_SBIT(HWA_RX_RECYCLE_CFG_PRE_ALLOC_H_CORE_DIS);
			HWA_WR_REG_ADDR(HWA1b, &rx_regs->recycle_cfg, u32);
		}
	}

#if defined(HWA_PRX_BUILD)
	if (g_prx_en) {
		/* Enable HWA MPDU RX main interrupt handler */
		hwa_intr_enable(dev->osh, HWA_INTR_MAIN, HWA_COMMON_INTSTATUS_RXMPDU_INT_MASK);

		/* Enable HWA MPDU RX interrupt handlers */
		hwa_intr_enable(dev->osh, HWA_INTR_RXMPDU,
			HWA_COMMON_RXMPDUINTSTATUS_D11B1DEST0_INT_MASK);
	} else
#endif /* HWA_PRX_BUILD */
	{
		/* Enable HWA RxFill interrupt handler */
		hwa_intr_enable(dev->osh, HWA_INTR_MAIN, HWA_COMMON_INTSTATUS_D11BDEST0_INT_MASK);
	}

	return HWA_SUCCESS;

} // hwa_rxpost_init

int // HWA1a deinitialization, supports only 1 core
hwa_rxpost_deinit(hwa_rxpost_t *rxpost)
{
	return HWA_SUCCESS;
}

static void
hwa_rxpost_reclaim(hwa_rxpost_t *rxpost, uint32 core)
{
	hwa_dev_t *dev;
	hwa_regs_t *regs;
	uint32 *sys_mem;
	hwa_mem_addr_t axi_mem_addr;
	uint32 u32, max_items;
	int32 wi_cnt;
	uint8 rdptr, wrptr, notempty, idx;

	HWA_FTRACE(HWA1a);

	// Audit pre-conditions
	dev = HWA_DEV(rxpost);

	// Setup locals
	regs = dev->regs;

	// When reset hwa 1a and 1b, driver also need to reclaim the workitems in
	// HWA internal memory.
	// Then return those host_pktid to host memory.
	u32 = HWA_RD_REG_NAME(HWA1a, regs, rx, rxp_localfifo_cfg_status);
	max_items = BCM_GBIT(u32, HWA_RX_RXP_LOCALFIFO_CFG_STATUS_RXPDESTFIFO_MAX_ITEMS);
	notempty = BCM_GBIT(u32, HWA_RX_RXP_LOCALFIFO_CFG_STATUS_RXPDESTFIFO_NOTEMPTY);
	rdptr = BCM_GBIT(u32, HWA_RX_RXP_LOCALFIFO_CFG_STATUS_RXPDESTFIFO_RDPTR);
	wrptr = BCM_GBIT(u32, HWA_RX_RXP_LOCALFIFO_CFG_STATUS_RXPDESTFIFO_WRPTR);

	// rdptr == wrptr is ambiguous between empty and full, so wi_cnt must be
	// derived from notempty (see hwa_rxpost_localfifo_avail_rph()).
	if (!notempty) {
		wi_cnt = 0;
	} else if (wrptr > rdptr) {
		wi_cnt = wrptr - rdptr;
	} else {
		wi_cnt = max_items - rdptr + wrptr;
	}

	HWA_ERROR(("%s wi_cnt<%u> notempty<%u> in hwa internal memory<RD:%u WR:%u>\n",
		HWA1a, wi_cnt, notempty, rdptr, wrptr));

	if (wi_cnt == 0)
		return;

	u32 = HWA_RD_REG_NAME(HWApp, regs, common, dmatxsel);
	u32 = BCM_CBIT(u32, HWA_COMMON_DMATXSEL_FETCH_RXWI_MOVE_WDMATX);
	HWA_WR_REG_NAME(HWApp, regs, common, dmatxsel, u32);
	HWA_ERROR(("%s dmatxsel set to <0x%x>\n", HWA1a, u32));

	do {
		switch (rxpost->config->wi_format) {
		case HWA_RXPOST_CWI32_FORMAT: {
			hwa_rxpost_cwi32_t cwi32;
			sys_mem = &cwi32.u32[0];
			axi_mem_addr = HWA_TABLE_ADDR(hwa_rxpost_cwi32_t,
				rxpost->rxpost_addr, rdptr);
			HWA_RD_MEM32(HWA1a, hwa_rxpost_cwi32_t, axi_mem_addr, sys_mem);
			hwa_rxpath_queue_rxcomplete_fast(dev, cwi32.host_pktid);
			break;
		}
		case HWA_RXPOST_CWI64_FORMAT: {
			hwa_rxpost_cwi64_t cwi64;
			sys_mem = &cwi64.u32[0];
			axi_mem_addr = HWA_TABLE_ADDR(hwa_rxpost_cwi64_t,
				rxpost->rxpost_addr, rdptr);
			HWA_RD_MEM32(HWA1a, hwa_rxpost_cwi64_t, axi_mem_addr, sys_mem);
			hwa_rxpath_queue_rxcomplete_fast(dev, cwi64.host_pktid);
			break;
		}
		case HWA_RXPOST_ACWI32_FORMAT: {
			hwa_rxpost_acwi32_t acwi32;
			sys_mem = &acwi32.u32[0];
			axi_mem_addr = HWA_TABLE_ADDR(hwa_rxpost_acwi32_t,
				rxpost->rxpost_addr, rdptr);
			HWA_RD_MEM32(HWA1a, hwa_rxpost_acwi32_t, axi_mem_addr, sys_mem);
			for (idx = 0; idx < HWA_AGGR_MAX; idx++) {
				if (HWA_HOST_PKTID_ISVALID(acwi32.host_pktid[idx])) {
					hwa_rxpath_queue_rxcomplete_fast(dev,
						acwi32.host_pktid[idx]);
				}
			}
			break;
		}
		case HWA_RXPOST_ACWI64_FORMAT: {
			hwa_rxpost_acwi64_t acwi64;
			sys_mem = &acwi64.u32[0];
			axi_mem_addr = HWA_TABLE_ADDR(hwa_rxpost_acwi64_t,
				rxpost->rxpost_addr, rdptr);
			HWA_RD_MEM32(HWA1a, hwa_rxpost_acwi64_t, axi_mem_addr, sys_mem);
			for (idx = 0; idx < HWA_AGGR_MAX; idx++) {
				if (HWA_HOST_PKTID_ISVALID(acwi64.host_pktid[idx])) {
					hwa_rxpath_queue_rxcomplete_fast(dev,
						acwi64.host_pktid[idx]);
				}
			}
			break;
		}
		default:
			HWA_ASSERT(0);
			break;
		}

		rdptr = (rdptr + 1) % max_items;
		wi_cnt--;
	} while (rdptr != wrptr);

	if (wi_cnt) {
		HWA_ERROR(("%s wi_cnt<%u> remains!\n", HWA1a, wi_cnt));
	}

	hwa_rxpath_xmit_rxcomplete_fast(dev);

}

uint16
hwa_rxpost_data_buf_len(void)
{
	hwa_dev_t *dev;

	// Audit pre-conditions
	dev = HWA_DEVP(TRUE); // CAUTION: global access with audit

	return (dev->pcie_ipc_rings->rxpost_data_buf_len);
}

static void
hwa_rxpost_flush_arbiter(hwa_rxpost_t *rxpost)
{
	hwa_dev_t *dev;
	hwa_regs_t *regs;
	uint32 loop_count;
	uint32 res_count;
	uint32 u32, rx0_en, core;

	HWA_FTRACE(HWA1a);

	// Audit pre-conditions
	dev = HWA_DEV(rxpost);

	// When need_rxpost_reclaim is TRUE, do flush arbiter in PKTPGR mode as well.
	if (!dev->need_rxpost_reclaim) {
		return;
	}

	// Setup locals
	regs = dev->regs;

	/* Host RXP Ring --> 1A:RxPost localfifo --> 1:ARB --> 1B: D11B
	 * We can choose 0-3 RxCore to drain the localfifo+arbitor.
	 * localfifo and arbitor is single instance in 1A, not per Rx Core.
	 */

	// 1. Disable RxPost fetching from RxPost module in arbiter.
	u32 = BCM_SBIT(HWA_COMMON_C_RECYCLE_CTRL_RECYCLE_RXPOST_ARB_DIS);
	HWA_UPD_REG_ADDR(HWA1a, &regs->common.c_recycle_ctrl, u32,
		HWA_COMMON_C_RECYCLE_CTRL_RECYCLE_RXPOST_ARB_DIS);

	// 2a. Set RECYCLE_STATUS/recycle_d0d1_core_dis to 0 to disable LD update
	// to MAC, on each active Rx core (recycle_status is a per-core register).
	FOREACH_ACTIVE_HWA_RX_CORE(dev, core) {
		u32 = BCM_SBIT(HWA_RX_RECYCLE_STATUS_RECYCLE_D0D1_CORE_DIS);
		HWA_UPD_REG_ADDR(HWA1a, &dev->rx_regs[core]->recycle_status, u32,
			HWA_RX_RECYCLE_STATUS_RECYCLE_D0D1_CORE_DIS);
	}

	// 2b. Enable RxCore0 for Arbiter drain process if need. RxCore0 gates
	// the shared localfifo+arbiter, so only need to enable it once.
	u32 = HWA_RD_REG_NAME(HWA00, regs, common, module_enable);
	rx0_en = BCM_GBIT(u32, HWA_COMMON_MODULE_ENABLE_BLOCKRXCORE0_ENABLE);
	if (!rx0_en) {
		// Enable RxCore0
		u32 |= (BCM_SBIT(HWA_COMMON_MODULE_ENABLE_BLOCKRXBM_ENABLE) |
			BCM_SBIT(HWA_COMMON_MODULE_ENABLE_BLOCKRXCORE0_ENABLE));
		HWA_WR_REG_NAME(HWA00, dev->regs, common, module_enable, u32);
	}

	// 2c. Set RECYCLE_CFG/recycle_fill_core_drain to pull out the RxPost
	// workitem from local FIFO to D11B, on each active Rx core.  Must be
	// done after RxCore0 is enabled above (recycle_cfg is a per-core
	// register, but the drain itself needs RxCore0 to be active).
	FOREACH_ACTIVE_HWA_RX_CORE(dev, core) {
		u32 = BCM_SBIT(HWA_RX_RECYCLE_CFG_RECYCLE_FILL_CORE_DRAIN);
		HWA_UPD_REG_ADDR(HWA1a, &dev->rx_regs[core]->recycle_cfg, u32,
			HWA_RX_RECYCLE_CFG_RECYCLE_FILL_CORE_DRAIN);
	}

	// 3. Check if Rx0/RXP_LOCALFIFO_CFG_STATUS/rxpdestfifo_notempty is 0.
	loop_count = 0;
	do {
		if (loop_count)
			OSL_DELAY(1);
		u32 = HWA_RD_REG_NAME(HWA1a, regs, rx, rxpmgr_cfg);
		res_count = BCM_GBF(u32, HWA_RX_RXPMGR_CFG_RES_COUNT);
		HWA_INFO(("%s Polling res_count <0x%x:%u>\n", __FUNCTION__,
			u32, res_count));
	} while (res_count && ++loop_count != HWA_FSM_IDLE_POLLLOOP);
	if (loop_count == HWA_FSM_IDLE_POLLLOOP) {
		HWA_ERROR(("%s res_count is not 0 "
			" <0x%x:%u>\n", __FUNCTION__, u32, res_count));
	} else {
		HWA_INFO(("%s res_count is empty\n", __FUNCTION__));
	}

	// Wait for a while for Arbiter to drain the RPH to D11B
	// before we disable the RxCore0
	OSL_DELAY(HWA_RXFILL_FIFO_INTRAGGR_TMOUT * 2);

	// 4b. Clear RECYCLE_CFG/recycle_fill_core_drain to 0 on each active core.
	FOREACH_ACTIVE_HWA_RX_CORE(dev, core) {
		HWA_UPD_REG_ADDR(HWA1x, &dev->rx_regs[core]->recycle_cfg, 0,
			HWA_RX_RECYCLE_CFG_RECYCLE_FILL_CORE_DRAIN);
	}

	// 4b. Clear RECYCLE_STATUS/recycle_d0d1_core_dis to 0 to enable LD update.
	// Defer 4b to hwa_rxpath_dma_reclaim otherwise RxCore0 cannot be idle.

	// 5. Disable RxCore0 if need
	if (!rx0_en) {
		uint32 idle, blocks;

		u32 = HWA_RD_REG_NAME(HWA00, dev->regs, common, module_enable);
		blocks = HWA_COMMON_MODULE_ENABLE_BLOCKRXBM_ENABLE_MASK |
			HWA_COMMON_MODULE_ENABLE_BLOCKRXCORE0_ENABLE_MASK;
		u32 &= ~blocks;
		HWA_WR_REG_NAME(HWA00, dev->regs, common, module_enable, u32);

		loop_count = HWA_MODULE_IDLE_BURNLOOP;
		do { // Burnloop: allowing HWA1b to complete a previous RdIdx DMA
			u32 = HWA_RD_REG_NAME(HWA00, dev->regs, common, module_idle);
			idle = BCM_GBIT(u32, HWA_COMMON_MODULE_IDLE_BLOCKRXCORE0_IDLE);
		} while (!idle && --loop_count);

		if (!idle) {
			HWA_ERROR(("%s %s: Rx block idle<%u> loop<%u>\n",
				HWA1b, __FUNCTION__, idle, HWA_MODULE_IDLE_BURNLOOP));
		}
	}
}

void
hwa_rph_reclaim_pktpgr(hwa_rxpost_t *rxpost, uint32 core)
{
	hwa_dev_t *dev;
	hwa_pktpgr_t *pktpgr;
	hwa_pp_rxlbufpool_t *rxlbufpool;
	hwa_pp_lbuf_t *rxlbuf;
	uint32 bufid;

	HWA_FTRACE(HWApp);
	dev = HWA_DEVP(TRUE);

	// Setup locals
	pktpgr = &dev->pktpgr;
	rxlbufpool = &pktpgr->rxlbufpool;
	if (rxlbufpool->pkt_head == NULL)
		return;

	while (rxlbufpool->pkt_head != NULL)
	{
		rxlbuf = rxlbufpool->pkt_head;
		rxlbufpool->pkt_head = (hwa_pp_lbuf_t *)PKTLINK(rxlbuf);

		if (rxlbufpool->pkt_head == NULL) {
			rxlbufpool->pkt_tail = NULL;
		}
		// Terminate next
		HWAPKTSETLINK(rxlbuf, NULL);
		bufid = RPH_HOSTPKTID(rxlbuf);
		hwa_rxpath_queue_rxcomplete_fast(dev, bufid);
	}
	hwa_rxpath_xmit_rxcomplete_fast(dev);

	HWA_INFO(("%s Reclaim RPH max_pkts<%d> avail<%d> n_pkts<%d>\n",
		HWA1x, rxlbufpool->max_pkts, rxlbufpool->avail, rxlbufpool->n_pkts));
}

uint16
hwa_rxpost_localfifo_avail_rph(hwa_dev_t *dev)
{
	uint32 u32;
	uint8 rdptr, wrptr, notempty;
	uint16 avail_rph, max_items;

	// The rxp_localfifo_cfg_status only existed in core 0
	u32 = HWA_RD_REG_ADDR(HWA1a, &dev->regs->rx.rxp_localfifo_cfg_status);
	max_items = BCM_GBIT(u32, HWA_RX_RXP_LOCALFIFO_CFG_STATUS_RXPDESTFIFO_MAX_ITEMS);
	notempty = BCM_GBIT(u32, HWA_RX_RXP_LOCALFIFO_CFG_STATUS_RXPDESTFIFO_NOTEMPTY);
	rdptr = BCM_GBIT(u32, HWA_RX_RXP_LOCALFIFO_CFG_STATUS_RXPDESTFIFO_RDPTR);
	wrptr = BCM_GBIT(u32, HWA_RX_RXP_LOCALFIFO_CFG_STATUS_RXPDESTFIFO_WRPTR);
	if (notempty) {
		if (wrptr > rdptr) {
			avail_rph = wrptr - rdptr;
		} else {
			avail_rph = max_items - rdptr + wrptr;
		}
	} else {
		avail_rph = 0;
	}

	return avail_rph;
}

#if defined(BCMDBG) || defined(HWA_DUMP)

void // Debug support for HWA1a RxPost block
BCMPAGEABLEFN(hwa_rxpost_dump)(hwa_rxpost_t *rxpost, struct bcmstrbuf *b, bool verbose)
{
	HWA_BPRINT(b, "%s dump<%p>\n", HWA1a, rxpost);

	if (rxpost == (hwa_rxpost_t*)NULL)
		return;

	if (rxpost->config) {
		HWA_BPRINT(b, "+ Config: %s parser<%p> format<%u> size<%u> "
			" offset len<%u> addr<%u>\n",
			rxpost->config->wi_name, rxpost->config->wi_parser,
			rxpost->config->wi_format, rxpost->config->wi_size,
			rxpost->config->len_offset, rxpost->config->addr_offset);
	}

	HWA_STATS_EXPR(HWA_BPRINT(b, "+ rph_alloc_cnt<%u> rph_fails_cnt<%u>\n",
			rxpost->rph_alloc_cnt, rxpost->rph_fails_cnt));

	{
		hwa_dev_t *dev = HWA_DEV(rxpost);
		HWA_BPRINT(b, "+ free rph avail<%u>\n",
			hwa_rxpost_localfifo_avail_rph(dev));
	}

} // hwa_rxpost_dump

#endif /* BCMDBG */

/*
 * -----------------------------------------------------------------------------
 * Section: HWA1a RxPost + HWA1b RxFill + HWA2a RxPath Common functionality
 * -----------------------------------------------------------------------------
 */

void // HWA1x: Release resources used by RxPath HWA1x blocks 1a + 1b + 2a
BCMATTACHFN(hwa_rxpath_detach)(hwa_rxpath_t *rxpath) // rxpath may be NULL
{
	hwa_dev_t *dev;

	HWA_FTRACE(HWA1x);

	dev = HWA_DEV(rxpath);
	BCM_REFERENCE(dev);

	hwa_rxpost_free(&dev->rxpost);
	hwa_rxfill_free(&dev->rxfill);
	hwa_rxfill_detach(&dev->rxfill);
} // hwa_rxpath_detach

hwa_rxpath_t * // HWA1x: Allocate resources for RxPath HWA1x blocks 1a + 1b + 2a
BCMATTACHFN(hwa_rxpath_attach)(hwa_dev_t *dev)
{
	hwa_rxpath_t *rxpath; // HWA1x state

	HWA_FTRACE(HWA1x);

	// Audit pre-conditions
	HWA_AUDIT_DEV(dev);

	// Verify HWA 1x block's structures
	HWA_ASSERT(sizeof(hwa_rxpost_cwi32_t) == HWA_RXPOST_CWI32_BYTES);
	HWA_ASSERT(sizeof(hwa_rxpost_cwi64_t) == HWA_RXPOST_CWI64_BYTES);
	HWA_ASSERT(sizeof(hwa_rxpost_acwi32_t) == HWA_RXPOST_ACWI32_BYTES);
	HWA_ASSERT(sizeof(hwa_rxpost_acwi64_t) == HWA_RXPOST_ACWI64_BYTES);
	HWA_ASSERT(sizeof(hwa_rxpost_hostinfo32_t) == HWA_RXPOST_HOSTINFO32_BYTES);
	HWA_ASSERT(sizeof(hwa_rxpost_hostinfo64_t) == HWA_RXPOST_HOSTINFO64_BYTES);

	// Confirm HWA RxPath Capabilities against Generics
	{
		uint32 cap1, rxnumbuf, rxpfifosz;
		cap1 = HWA_RD_REG_NAME(HWA1a, dev->regs, top, hwahwcap1);
		rxnumbuf = BCM_GBF(cap1, HWA_TOP_HWAHWCAP1_RXNUMBUF);
		rxpfifosz = BCM_GBF(cap1, HWA_TOP_HWAHWCAP1_RXPFIFOSZ);
		BCM_REFERENCE(rxnumbuf);
		BCM_REFERENCE(rxpfifosz);

		HWA_ERROR(("rxnumbuf = %d, HWA_RXPATH_PKTS_MAX = %d\n",
			rxnumbuf, HWA_RXPATH_PKTS_MAX));
		HWA_ERROR(("rxpfifosz = %d, HWA_RXPOST_LOCAL_MEM_SIZE = %d\n",
			rxpfifosz, HWA_RXPOST_LOCAL_MEM_SIZE));

		HWA_ASSERT((rxnumbuf * 256) >= HWA_RXPATH_PKTS_MAX);
		HWA_ASSERT((rxpfifosz * HWA_HWCAP1_RXPFIFOSZ_UNIT) >= HWA_RXPOST_LOCAL_MEM_SIZE);
	}

	// Rxfill attach.
	hwa_rxfill_attach(dev);

	// Complete attaching HWA1x objects to master object
	rxpath = &dev->rxpath;

	return rxpath; // HWA1x object

} // hwa_rxpath_attach

/* Handle MAC DMA reset */
/* Note: Same procedure for Rx core 0 and 1 which is communicating to local MAC */
int
hwa_rxpath_dma_reset(struct hwa_dev *dev)
{
	uint32 u32, idle, loop_count, blocks;

	HWA_TRACE(("%s %s: Disable Rx block.\n", HWA1b, __FUNCTION__));

	// Process all PageIn RxProcess responde before disalbe Rx block.
	hwa_pktpgr_rxprocess_wait_to_finish(dev);

	// Check Rx0/RXPMGR_CFG/res_count for fifo count in 1a-arbiter.
	// This operation could only be done when core is enabled.
	hwa_rxpost_flush_arbiter(&dev->rxpost);

	// Disable Rx block
	u32 = HWA_RD_REG_NAME(HWA00, dev->regs, common, module_enable);
	blocks = HWA_COMMON_MODULE_ENABLE_BLOCKRXBM_ENABLE_MASK |
		HWA_COMMON_MODULE_ENABLE_BLOCKRXCORE0_ENABLE_MASK;
	u32 &= ~blocks;
	HWA_WR_REG_NAME(HWA00, dev->regs, common, module_enable, u32);

	loop_count = HWA_MODULE_IDLE_BURNLOOP;
	do { // Burnloop: allowing HWA1b to complete a previous RdIdx DMA
		u32 = HWA_RD_REG_NAME(HWA00, dev->regs, common, module_idle);
		idle = BCM_GBIT(u32, HWA_COMMON_MODULE_IDLE_BLOCKRXCORE0_IDLE);
	} while (!idle && --loop_count);

	if (!loop_count) {
		HWA_ERROR(("%s %s: Rx block idle<%u> loop<%u>\n", HWA1b, __FUNCTION__,
			idle, HWA_MODULE_IDLE_BURNLOOP));
	}

	return BCME_OK;
}

#ifdef HWA_MLO_BUILD
int
hwa_rxpath_mlo_dma_reset(struct hwa_dev *dev)
{
	uint32 u32, idle, state, empty, loop_count, blocks, core;
	hwa_rx_regs_t *rx_regs;

	if (dev->mlo_role != MLC_ROLE_MAP)  {
		return BCME_OK;
	}

	HWA_TRACE(("%s %s: Disable MLO Rx block.\n", HWA1b, __FUNCTION__));

	// Process all PageIn RxProcess responde before disalbe Rx block.
	hwa_pktpgr_rxprocess_wait_to_finish(dev);

	hwa_pktpgr_rxprocess_reclaim_audit(dev, RX_RECLAIM_AUDIT_MUST_PGI_DONE);

	// Check Rx0/RXPMGR_CFG/res_count for fifo count in 1a-arbiter.
	// This operation could only be done when core is enabled.
	// hwa_rxpost_flush_arbiter() internally flushes every active Rx core
	// (including MLO cores), not just core 0.
	hwa_rxpost_flush_arbiter(&dev->rxpost);

	// Disable MLO Rx block
	u32 = HWA_RD_REG_NAME(HWA00, dev->regs, common, module_enable);
	// HWA_MLO_RX_CORE
	blocks = (HWA_COMMON_MODULE_ENABLE_BLOCKRXCORE1_ENABLE_MASK
		| HWA_COMMON_MODULE_ENABLE_BLOCKRXCORE2_ENABLE_MASK
		| HWA_COMMON_MODULE_ENABLE_BLOCKRXCORE3_ENABLE_MASK
		| HWA_COMMON_MODULE_ENABLE_BLOCKRXCORE4_ENABLE_MASK
		| 0);
	// Disable non-MLO Rx block.
	// TODO: The hwa_rxpath_dma_reclaim() has to support to reclaim MLO or
	// non-MLO only.  Before it can support that do reclaim ALL Rx blocks.
	blocks |= (HWA_COMMON_MODULE_ENABLE_BLOCKRXBM_ENABLE_MASK
		| HWA_COMMON_MODULE_ENABLE_BLOCKRXCORE0_ENABLE_MASK);
	u32 &= ~blocks;
	HWA_WR_REG_NAME(HWA00, dev->regs, common, module_enable, u32);

	loop_count = HWA_MODULE_IDLE_BURNLOOP;
	// Check MLO Rx block.
	blocks = (HWA_COMMON_MODULE_IDLE_BLOCKRXCORE1_IDLE_MASK
		| HWA_COMMON_MODULE_IDLE_BLOCKRXCORE2_IDLE_MASK
		| HWA_COMMON_MODULE_IDLE_BLOCKRXCORE3_IDLE_MASK
		| 0);
	// Check non-MLO Rx block.
	// TODO: The hwa_rxpath_dma_reclaim() has to support to reclaim MLO or
	// non-MLO only.  Before it can support that do reclaim ALL Rx blocks.
	blocks |= HWA_COMMON_MODULE_IDLE_BLOCKRXCORE0_IDLE_MASK;
	do { // Burnloop: allowing HWA1b to complete a previous RdIdx DMA
		u32 = HWA_RD_REG_NAME(HWA00, dev->regs, common, module_idle);
		idle = u32 & blocks;
	} while (!idle && --loop_count);

	if (!loop_count) {
		HWA_ERROR(("%s %s: Rx block idle<%u> loop<%u>\n", HWA1b, __FUNCTION__,
			idle, HWA_MODULE_IDLE_BURNLOOP));
	}

	// Check state of MLO RX core for AAP.
	FOREACH_ACTIVE_MLO_AAP_HWA_RX_CORE(dev, core) {
		rx_regs = dev->rx_regs[core];

		/* Check Rx/MAC_COUNTER_R2M/mac_cnt_mlc_state is 0 (idle)
		 * Check COMMON/MLC_CTRL/r2m_framereq_state is 0 (idle)
		 */
		loop_count = HWA_MODULE_IDLE_BURNLOOP;
		do { // Burnloop: allowing MLC to complete index update
			OSL_DELAY(1);

			if (HWAREV_GE(dev->corerev, 136)) {
				u32 = HWA_RD_REG_ADDR(HWA00, &rx_regs->r2m_framereq_cnt);
				empty = BCM_GBF(u32, HWA_RX_R2M_FRAMEREQ_CNT_MAC_CNT_MLC_STATE);
			} else {
				u32 = HWA_RD_REG_ADDR(HWA00, &rx_regs->mac_counter_r2m);
				empty = BCM_GBF(u32, HWA_RX_MAC_COUNTER_R2M_MAC_CNT_MLC_STATE);
			}

			u32 = HWA_RD_REG_NAME(HWA00, dev->regs, common, mlc_ctrl);
			state = BCM_GBF_REV(u32, HWA_COMMON_MLC_CTRL_R2M_FRAMEREQ_STATE,
				dev->corerev);
		} while (empty && state && --loop_count);

		if (!loop_count) {
			HWA_ERROR(("%s %s: Rx%d mac_cnt_mlc_state <%u> and "
				"rx2MLC state <%u> is not idle\n",
				HWA1b, __FUNCTION__, core, empty, state));
		}
	}

	hwa_pktpgr_rxprocess_reclaim_audit(dev, RX_RECLAIM_AUDIT_ON);

	return BCME_OK;
}
#endif /* HWA_MLO_BUILD */

void // Reclaim MAC Rx DMA posted buffer
hwa_rxpath_dma_reclaim(struct hwa_dev *dev)
{
	uint32 u32;
	uint32 core;
	uint8 recycle_trans_id;
	uint16 recycle_wr_index;
	uint32 recycle_done;
	uint32 loop_count;
	uint32 blocks;
	uint32 wr_idx, rd22_idx, wr_idx_dir;
	hwa_rxfill_t *rxfill;
	hwa_ring_t *ring;

	// Setup locals
	rxfill = &dev->rxfill;

	// This reclaims ALL Rx blocks (MLO + non-MLO), but is called separately
	// from the non-MLO and MLO flush paths within the same flush sequence.
	// Only run the reclaim once per HWA down.
	if (dev->rxpath_dma_reclaimed) {
		return;
	}

	// TODO: Need to support to reclaim MLO or non-MLO only,
	// before it can support that do reclaim ALL Rx blocks.

	// 1. Sanity check that Rx block must be disabled
	u32 = HWA_RD_REG_NAME(HWA00, dev->regs, common, module_enable);
	// non-MLO Rx blocks
	blocks = (HWA_COMMON_MODULE_ENABLE_BLOCKRXBM_ENABLE_MASK
		| HWA_COMMON_MODULE_ENABLE_BLOCKRXCORE0_ENABLE_MASK);
	// MLO Rx blocks
	HWA_MLO_EXPR({
		blocks |= (HWA_COMMON_MODULE_ENABLE_BLOCKRXCORE1_ENABLE_MASK
			| HWA_COMMON_MODULE_ENABLE_BLOCKRXCORE2_ENABLE_MASK
			| HWA_COMMON_MODULE_ENABLE_BLOCKRXCORE3_ENABLE_MASK
			| HWA_COMMON_MODULE_ENABLE_BLOCKRXCORE4_ENABLE_MASK);
	});
	u32 &= blocks;
	HWA_ASSERT(u32 == 0);

	// 2. Invalid all PageIn Rx req  in hwa_pktpgr_pagein_req_ring
#if defined(HWA_PRX_BUILD)
	if (g_prx_en) {
		hwa_pktpgr_req_ring_invalid_req(dev, hwa_pktpgr_pagein_req_ring,
			HWA_PP_PAGEIN_PAIRRXP_CMD, "RX");
	} else
#endif
	{
		hwa_pktpgr_req_ring_invalid_req(dev, hwa_pktpgr_pagein_req_ring,
			HWA_PP_PAGEIN_RXP_CMD, "RX");
	}

#ifdef HWA_MLO_BUILD
	for (core = 1; core < HWA_RX_CORES_MAX; core++) {
		// MLO RX use different pagein cmd for core 1 ~ core 4
#if defined(HWA_PRX_BUILD)
		if (g_prx_en) {
			hwa_pktpgr_req_ring_invalid_req(dev, hwa_pktpgr_pagein_req_ring,
				HWA_PP_PAGEIN_MAP_PAIRRXP_CMD + (core - 1), "RX");
		} else
#endif
		{
			hwa_pktpgr_req_ring_invalid_req(dev, hwa_pktpgr_pagein_req_ring,
				HWA_PP_PAGEIN_MAP_RXP_CMD + (core - 1), "RX");
		}
	}
#endif /* HWA_MLO_BUILD */

	// 3. Reclaim RX packets in pagein resp ring since PhyRx Status reclaim is done
	hwa_pktpgr_rxprocess_wait_to_finish(dev);

	// Reclaim posted packets
	// HWA use recycle_status and recycle_cfg registers in core 0 to do HW recycle
	// for core 1 ~ core 4.
	FOREACH_ACTIVE_HWA_RX_CORE(dev, core) {
		// Each Rx core has its own PAGEIN_ALLOC_STATUS::pre_alloc_cnt
		u32 = HWA_RD_REG_ADDR(HWA1x, &dev->rx_regs[core]->pagein_alloc_status);
		HWA_INFO(("%s pre_alloc_cnt <%u>\n", __FUNCTION__,
			BCM_GBF(u32, HWA_RX_PAGEIN_ALLOC_STATUS_PRE_ALLOC_CNT)));

		// Trigger de-allocation for the pre-alloc buffer.
		// Set pre_alloc_core_dis and pre_alloc_core_flush two bits on
		// its own Rx core.
		u32 = HWA_RD_REG_ADDR(HWA1x, &dev->rx_regs[core]->recycle_cfg);
		u32 |= (BCM_SBIT(HWA_RX_RECYCLE_CFG_PRE_ALLOC_CORE_DIS)
			| BCM_SBIT(HWA_RX_RECYCLE_CFG_PRE_ALLOC_CORE_FLUSH));
		HWA_WR_REG_ADDR(HWA1b, &dev->rx_regs[core]->recycle_cfg, u32);

		// 4. Fetch all [dirty, clean] resources in D11B, for audit or SW recycle
		if (hwa_rxfill_d11b_fetch_all(dev, core) == BCME_ERROR)
			continue;

		if (HWA_D11B_RECYCLE_SW_ALL()) {
			goto rxfill_restart;
		}

		// 5. HW mode: Set recycle_trans_id in recycle_cfg register as the starting
		// transaction_id when generating PAGEMGR_FREE_D11B element from D11B element.
		// Use the hwa_pktpgr_freerph_req_ring's trans_id in SW as recycle_trans_id.
		// NOTE: Rev131 recycle D11B:wr to D11B:wr_dir.
		// NOTE: Rev133 have an option to recycle D11B:rd to D11B:wr_dir
		// NOTE: Rev135 have an option to recycle HDBM or RPH only
		recycle_trans_id = hwa_pktpgr_get_trans_id(dev, hwa_pktpgr_freerph_req_ring);
		u32 = (0U
			| BCM_SBF(recycle_trans_id, HWA_RX_RECYCLE_CFG_RECYCLE_TRANS_ID)
			| 0U);
		if (!HWA_D11B_RECYCLE_HW_ALL()) {
			if (HWA_D11B_RECYCLE_HW_HDBM()) {
				// HW recycle HDBM
				u32 |= BCM_SBIT(HWA_RX_RECYCLE_CFG_RECYCLE_D11B_DIS);
			} else if (HWA_D11B_RECYCLE_HW_RPH()) {
				// HW recycle RPH
				u32 |= BCM_SBIT(HWA_RX_RECYCLE_CFG_RECYCLE_D11B1_DIS);
			}
		}
		if (HWA_D11B_RECYCLE_HW_HDBM()) {
			// Enable error check if using HW recycle HDBM.
			u32 |= BCM_SBIT(HWA_RX_RECYCLE_CFG_HDEALLOC_ERR_ID);
		}
		// Keep the pre_alloc_core_dis bit during HW recycle
		// The pre_alloc_core_dis bit for core1~core3 is still in
		// its own rx_regs[core]->recycle_cfg.
		if (core == 0) {
			u32 |= BCM_SBIT(HWA_RX_RECYCLE_CFG_PRE_ALLOC_CORE_DIS);
		}
		// Keep the hdbm pre-allocation disabled.
		if (HWAREV_GE(dev->corerev, 136)) {
			u32 |= BCM_SBIT(HWA_RX_RECYCLE_CFG_PRE_ALLOC_H_CORE_DIS);
		}
		// Use Rx core 0 recycle_cfg to control all cores.
		HWA_WR_REG_NAME(HWA1x, dev->regs, rx, recycle_cfg, u32);

		// 6. Set recycle_req in recycle_status
		// Add recycle_from_pagein
		u32 = (0U
			| BCM_SBIT(HWA_RX_RECYCLE_STATUS_RECYCLE_FROM_PAGEIN)
			| BCM_SBIT(HWA_RX_RECYCLE_STATUS_RECYCLE_REQ)
			| 0U);
		u32 |= BCM_SBF(core, HWA_RX_RECYCLE_STATUS_RECYCLE_CORE_NO);
		// Use Rx core 0 recycle_status to control all cores.
		HWA_WR_REG_NAME(HWA1x, dev->regs, rx, recycle_status, u32);

		// 7. Read recycle_done in recycle_status until recycle_done is true.
		// Poll recycle_done to make sure it's done
		loop_count = 0;
		do {
			if (loop_count)
				OSL_DELAY(1);
			u32 = HWA_RD_REG_NAME(HWA1x, dev->regs, rx, recycle_status);
			recycle_done = BCM_GBIT(u32, HWA_RX_RECYCLE_STATUS_RECYCLE_DONE);
			HWA_TRACE(("%s Polling recycle_status <0x%x:%u>\n", __FUNCTION__,
				u32, recycle_done));
		} while (!recycle_done && ++loop_count != HWA_FSM_IDLE_POLLLOOP);
		if (loop_count == HWA_FSM_IDLE_POLLLOOP) {
			HWA_ERROR(("%s recycle_done is not done <0x%x:%u>\n", __FUNCTION__,
				u32, recycle_done));
		} else {
			u32 = HWA_RD_REG_NAME(HWA1x, dev->regs, rx, recycle_status);
			recycle_wr_index = BCM_GBF(u32, HWA_RX_RECYCLE_STATUS_RECYCLE_WR_INDEX);
			HWA_INFO(("%s recycle_done is done <0x%x:%u> recycle_wr_index<%u>\n",
				__FUNCTION__, u32, recycle_done, recycle_wr_index));
		}

		// 8. Audit or SW recycle RPH
		hwa_rxfill_rxbuffer_reclaim(dev, core);

		// resource(size of depth) and some RX packets in SW are flushed
		// in hwa_wl_reclaim_rx_packets(freed by PKTFREE) when we put
		// the RPH of these PKTFREE to freerph ring.  So, free rph to Host
		// in PKTFREE path.

		// 9. Update recycle_wr_index, recycle_trans_id if d11b_recycle
		// is HWA_D11B_RECYCLE_HW_RPH
		// If HW recycle has bug then apply SW recycle.
		if (HWA_D11B_RECYCLE_HW_RPH()) {
			// Update recycle_wr_index from recycle_status to
			// PP_FREE_RPH_REQ_RING_WR_INDEX register in Packet Pager
			// after recycle flow.
			u32 = HWA_RD_REG_NAME(HWA1x, dev->regs, rx, recycle_status);
			recycle_wr_index = BCM_GBF(u32, HWA_RX_RECYCLE_STATUS_RECYCLE_WR_INDEX);
			hwa_pktpgr_update_ring_wr_index(dev, hwa_pktpgr_freerph_req_ring,
				recycle_wr_index);

			// Update recycle_trans_id to hwa_pktpgr_freerph_req_ring
			u32 = HWA_RD_REG_NAME(HWA1x, dev->regs, rx, recycle_cfg);
			recycle_trans_id = BCM_GBF(u32, HWA_RX_RECYCLE_CFG_RECYCLE_TRANS_ID_DONE);
			hwa_pktpgr_update_trans_id(dev, hwa_pktpgr_freerph_req_ring,
				recycle_trans_id);
		}
rxfill_restart:
		// 10. Set restart_req in recycle_status true
		u32 = (0U
			| BCM_SBIT(HWA_RX_RECYCLE_STATUS_RESTART_REQ)
			| 0U);
		u32 |= BCM_SBF(core, HWA_RX_RECYCLE_STATUS_RECYCLE_CORE_NO);
		HWA_WR_REG_NAME(HWA1x, dev->regs, rx, recycle_status, u32);

		// 11. Clear pre_alloc_core_dis on its own core after HW recycle done
		HWA_UPD_REG_ADDR(HWA1x, &dev->rx_regs[core]->recycle_cfg, 0,
			HWA_RX_RECYCLE_CFG_PRE_ALLOC_CORE_DIS);

		// Read D11B ring RD, WR index and check the value after reset.
		u32 = HWA_RD_REG_ADDR(HWA1b, &dev->rx_regs[core]->d11bdest_ring_wrindex);
		wr_idx = BCM_GBF(u32, HWA_RX_D11BDEST_RING_WRINDEX_WR_INDEX);
		u32 = HWA_RD_REG_ADDR(HWA1b, &dev->rx_regs[core]->d11bdest_ring_rdindex);
		rd22_idx = BCM_GBF(u32, HWA_RX_D11BDEST_RING_RDINDEX_RD22_INDEX);
		u32 = HWA_RD_REG_ADDR(HWA1b, &dev->rx_regs[core]->d11bdest_ring_wrindex_dir);
		wr_idx_dir = BCM_GBF(u32, HWA_RX_D11BDEST_RING_WRINDEX_DIR_WR_INDEX_DIRECT);
		if ((wr_idx != 0) || (rd22_idx != 0) || (wr_idx_dir != 0)) {
			HWA_PRINT("d11bdest_ring restart fail, "
				"wrindex<%d> ring_rdindex<%d> wrindex_dir<%d>\n",
				wr_idx, rd22_idx, wr_idx_dir);
			ASSERT(0);
		}

#if defined(HWA_PRX_BUILD)
		if (g_prx_en) {
			ring = &rxfill->rxfifo_ring1[core];
		} else
#endif
		{
			ring = &rxfill->rxfifo_ring[core];
		}

		/* Sync up write_peeked index with HW read/write indices at the end of reclaim */
		HWA_RING_STATE(ring)->write = 0;
	}

	// 11. Flush all SW Rx packets.
	// in hwa_rxfill_rxbuffer_reclaim for free dirty case.
	hwa_wl_reclaim_rx_packets(dev);
	HWA_INFO(("%s: dev->need_rxpost_reclaim <0x%d>\n", __FUNCTION__,
			dev->need_rxpost_reclaim));
	if (dev->need_rxpost_reclaim) {
		hwa_rxpost_reclaim(&dev->rxpost, 0);
		hwa_rph_reclaim_pktpgr(&dev->rxpost, 0);
	}

#ifdef HWA_PKTPGR_RXCPLE_CWI_USE_PSPL
	hwa_rxcple_wi_add_from_host(dev);
#endif

	dev->need_rxpost_reclaim = FALSE;
	dev->rxpath_dma_reclaimed = TRUE;
}

int // Add rxcple workitems to pciedev directly.
hwa_rxpath_queue_rxcomplete_fast(hwa_dev_t *dev, uint32 pktid)
{
	BCMPCIE_IPC_HPA_TEST(dev->pciedev, pktid,
		BCMPCIE_IPC_PATH_RECEIVE, BCMPCIE_IPC_TRANS_REQUEST);
	BUZZZ_KPI_PKT3(KPI_PKT_BUS_RXBMRC, 1, pktid); /* RxBM Reclaim */

	return pciedev_hwa_queue_rxcomplete_fast(dev->pciedev, pktid);
}

void // Xmit rxcple workitems from pciedev to host
hwa_rxpath_xmit_rxcomplete_fast(hwa_dev_t *dev)
{
	hwa_rxcple_commit(dev);
}

#if defined(BCMPCIE_IPC_HPA)
void /* A HWA wrap function to Test a PktId on entry and exit from dongle */
hwa_rxpath_hpa_req_test(hwa_dev_t *dev, uint32 pktid)
{
	BCMPCIE_IPC_HPA_TEST(dev->pciedev, pktid,
		BCMPCIE_IPC_PATH_RECEIVE, BCMPCIE_IPC_TRANS_REQUEST);
}
#endif

void // Flush all rxcpl workitmes from pciedev to host
hwa_rxpath_flush_rxcomplete(hwa_dev_t *dev)
{
	pciedev_hwa_flush_rxcomplete(dev->pciedev);
#ifdef HWA_PKTPGR_RXCPLE_CWI_USE_PSPL
	hwa_rxcple_wi_add_from_host(dev);
#endif
}

// HWA1x blocks 1a + 1b + 2a statistics collection
static void _hwa_rxpath_stats_dump(hwa_dev_t *dev, uintptr buf, uint32 core);

// Lookup table to map core index to statistics set index
static const hwa_stats_set_index_t hwa_rxpost_core_to_stats_idx[] = {
	HWA_STATS_RXPOST_CORE0,  // core 0
	HWA_STATS_RXPOST_CORE1,  // core 1
	HWA_STATS_RXPOST_CORE2,  // core 2
	HWA_STATS_RXPOST_CORE3   // core 3
};

void // Print the common statistics for HWA1x blocks 1a + 1b
BCMPAGEABLEFN(_hwa_rxpath_stats_dump)(hwa_dev_t *dev, uintptr buf, uint32 core)
{
	hwa_rxpath_stats_t *rxpath_stats = &dev->rxpath.stats[core];
	struct bcmstrbuf *b = (struct bcmstrbuf *)buf;

	HWA_BPRINT(b, "%s statistics core[%u] [wi<%u> dma<%u>]\n"
		"+ fifo[desc<%u> empty<%u>] stalls[d11b<%u> bm<%u> dma<%u>]\n"
		"+ RD upd<%u> bm[alloc<%u> frees<%u>] duration[bm<%u> dma<%u>]\n",
		HWA1x, core,
		rxpath_stats->num_rxpost_wi, rxpath_stats->num_rxpost_dma,
		rxpath_stats->num_fifo_descr, rxpath_stats->num_fifo_empty,
		rxpath_stats->num_stalls_d11b, rxpath_stats->num_stalls_bm,
		rxpath_stats->num_stalls_dma, rxpath_stats->num_d2h_rd_upd,
		rxpath_stats->num_d11b_allocs, rxpath_stats->num_d11b_frees,
		rxpath_stats->dur_bm_empty, rxpath_stats->dur_dma_busy);

} // _hwa_rxpath_stats_dump

void // Query and dump common statistics for HWA1x blocks 1a + 1b
BCMPAGEABLEFN(hwa_rxpath_stats_dump)(hwa_rxpath_t *rxpath, struct bcmstrbuf *b,
	uint8 clear_on_copy, uint32 core)
{
	hwa_dev_t *dev;
	hwa_stats_set_index_t set_idx;
	hwa_rxpath_stats_t *rxpath_stats;

	dev = HWA_DEV(rxpath);

	// Validate core and get set_idx from lookup table
	if (core >= HWA_RX_CORES_MAX) {
		/* Set core to 0 to avoid out-of-bounds access. */
		core = 0;
	}
	set_idx = hwa_rxpost_core_to_stats_idx[core];
	rxpath_stats = &rxpath->stats[core];

	hwa_stats_copy(dev, set_idx,
		HWA_PTR2UINT(rxpath_stats), HWA_PTR2HIADDR(rxpath_stats),
		/* num_sets */ 1, clear_on_copy, &_hwa_rxpath_stats_dump,
		(uintptr)b, core);

	hwa_pktpgr_rx_pagein_stats_dump(&dev->pktpgr, b, clear_on_copy, core);

} // hwa_rxpath_stats_dump

#define _HWA_PR_RX_REG(BUF, CORE, MEMBER) \
({ \
	uint32 val32 = HWA_RD_REG(&dev->rx_regs[CORE]->MEMBER); \
	uintptr off = OFFSETOF(hwa_rx_regs_t, MEMBER); \
	HWA_BPRINT(BUF, "\t0x%04x [0x%08x, %10u] %s\n", \
		 (int)off, val32, val32, #MEMBER); \
	val32; \
})
#define HWA_BPR_RX_REG(b, c, m)	_HWA_PR_RX_REG(b, c, m)

#define HWA_BPR_RING_REG(b, CORE, NAME) \
({ \
	HWA_BPR_RX_REG(b, CORE, NAME##_ring_addr_lo); \
	HWA_BPR_RX_REG(b, CORE, NAME##_ring_addr_hi); \
	HWA_BPR_RX_REG(b, CORE, NAME##_ring_wrindex); \
	HWA_BPR_RX_REG(b, CORE, NAME##_ring_rdindex); \
	HWA_BPR_RX_REG(b, CORE, NAME##_ring_cfg); \
	HWA_BPR_RX_REG(b, CORE, NAME##_intraggr_seqnum_cfg); \
})

#define HWA_BPR_FIFO_REG(b, CORE, NAME) \
({ \
	HWA_BPR_RING_REG(b, CORE, NAME); \
	HWA_BPR_RX_REG(b, CORE, NAME##_wrindexupd_addrlo); \
	HWA_BPR_RX_REG(b, CORE, NAME##_status); \
})

#if defined(BCMDBG) || defined(HWA_DUMP)

void // Dump software state for HWA1x blocks 1a + 1b
BCMPAGEABLEFN(hwa_rxpath_dump)(hwa_rxpath_t *rxpath, struct bcmstrbuf *b, bool verbose,
	bool dump_regs,	uint32 core)
{
	if (rxpath == (hwa_rxpath_t*)NULL)
		return;

	HWA_BPRINT(b, "%s dump<%p>\n", HWA1x, rxpath);

	if (verbose)
		hwa_rxpath_stats_dump(rxpath, b, /* clear */ 0, core);

#if defined(WLTEST) || defined(HWA_DUMP)
	if (dump_regs)
		hwa_rxpath_regs_dump(rxpath, b, core);
#endif
} // hwa_rxpath_dump

#if defined(WLTEST) || defined(HWA_DUMP)
void // Dump HWA registers for HWA1x blocks 1a + 1b
BCMPAGEABLEFN(hwa_rxpath_regs_dump)(hwa_rxpath_t *rxpath, struct bcmstrbuf *b, uint32 core)
{
	hwa_dev_t *dev;
	hwa_rxfill_t *rxfill;

	// Check supported core number.
	ASSERT(core < HWA_RX_CORES_MAX);
	if (core >= HWA_RX_CORES_MAX) {
		return;
	}

	if (rxpath == (hwa_rxpath_t *)NULL) {
		dev = hwa_dev;
	} else {
		dev = HWA_DEV(rxpath);
	}

	if (!dev || !dev->regs || !dev->rx_regs[core]) {
		return;
	}

	rxfill = &dev->rxfill;
	if (rxfill && rxfill->inited[core][0] == FALSE) {
		return;
	}

#if defined(BCMMLC) && defined(HWA_MLO_BUILD)
	if (HWA_RX_CORE_IS_MLO(core) && !MLO_UNIT_IS_ACTIVE(dev->mlc_dev, core - 1)) {
		return;
	}
#endif /* BCMMLC && HWA_MLO_BUILD */

	HWA_BPRINT(b, "%s core[%d] registers[%p] offset[0x%04x]\n",
		HWA1x, core, dev->rx_regs[core],
		((uintptr)(dev->rx_regs[core]) - (uintptr)(dev->regs)));

	// HWA revision 134 support 5 RX core.
	// Core 0: non-MLO, Core 1: MLO MAP, Core 2~4: MLO AAP
	// There are only one RxPost ring and one free index ring
	// Some register could only be access by core 0.
	// Below is the register offset:
	// 0x000 rxpsrc_ring_addrlo
	// 0x004 rxpsrc_ring_addrhi
	// 0x008 rxpsrc_ring_wrindex
	// 0x00c rxpsrc_ring_rdindex
	// 0x010 rxpsrc_ring_cfg
	// 0x014 rxpsrc_intraggr_seqnum_cfg
	// 0x018 rxpsrc_seqnum_cfg
	// 0x01c rxpsrc_seqnum_status
	// 0x020 rxpsrc_rdindexupd_addrlo
	// 0x024 rxpsrc_rdindexupd_addrhi
	// 0x028 rxpsrc_status
	// 0x030 rxpdest_ring_addrlo
	// 0x034 rxpdest_ring_addrhi
	// 0x038 rxpdest_ring_wrindex
	// 0x03c rxpdest_ring_rdindex
	// 0x040 rxpdest_ring_cfg
	// 0x044 rxpdest_intraggr_seqnum_cfg
	// 0x058 rxpdest_status
	// 0x0f0 freeidxsrc_ring_addrlo
	// 0x0f4 freeidxsrc_ring_addrhi
	// 0x0f8 freeidxsrc_ring_wrindex
	// 0x0fc freeidxsrc_ring_rdindex
	// 0x100 freeidxsrc_ring_cfg
	// 0x104 freeidxsrc_intraggr_seqnum_cfg
	// 0x120 rxpmgr_cfg
	// 0x124 alloc_rph_cfg
	// 0x134 rxpmgr_tfrstatus
	// 0x144 freeidxmgr_tfrstatus
	// 0x148 rxp_localfifo_cfg_status
	// 0x15c freeidx_localfifo_cfg_status
	if (core == 0) {
		HWA_BPR_RING_REG(b, core, rxpsrc);
		HWA_BPR_RX_REG(b, core, rxpsrc_seqnum_cfg);
		HWA_BPR_RX_REG(b, core, rxpsrc_seqnum_status);
		HWA_BPR_RX_REG(b, core, rxpsrc_rdindexupd_addr_lo);
		HWA_BPR_RX_REG(b, core, rxpsrc_rdindexupd_addr_hi);
		HWA_BPR_RX_REG(b, core, rxpsrc_status);
	}
	HWA_BPR_RX_REG(b, core, rxpsrc_ring_hwa2cfg);
	HWA_BPR_RX_REG(b, core, d11b1mgr_tfrstatus);
	if (HWAREV_GE(dev->corerev, 136)) {
		HWA_BPR_RX_REG(b, core, mac_counter_rpt);
	} else {
		HWA_BPR_RX_REG(b, core, debug_freeidx_cnt);
	}
	HWA_BPR_RX_REG(b, core, debug_pagein_cnt);
	HWA_BPR_RX_REG(b, core, debug_pagein_time);

	HWA_BPR_RX_REG(b, core, d11b1_ring_addrlo);
	HWA_BPR_FIFO_REG(b, core, d0dest);
	HWA_BPR_RX_REG(b, core, d0dest_ring_r2m);
	HWA_BPR_RX_REG(b, core, d11b1_ring_cfg);
	HWA_BPR_RX_REG(b, core, d11b1_intraggr_seqnum_cfg);
	HWA_BPR_RX_REG(b, core, d11b1_ring_wrindex);
	HWA_BPR_FIFO_REG(b, core, d1dest);
	HWA_BPR_RX_REG(b, core, d11bread_status);
	HWA_BPR_RX_REG(b, core, d11bread_ring_rdindex);
	HWA_BPR_RX_REG(b, core, d11bread_localfifo_cfg_status);
	HWA_BPR_RX_REG(b, core, d11breadmgr_tfrstatus);
	HWA_BPR_RING_REG(b, core, d11bdest);
	HWA_BPR_RX_REG(b, core, d11bdest_threshold_l1l0);
	HWA_BPR_RX_REG(b, core, d11bdest_threshold_l2);
	HWA_BPR_RX_REG(b, core, d11bdest_ring_wrindex_dir);
	HWA_BPR_RX_REG(b, core, pagein_status);
	HWA_BPR_RX_REG(b, core, recycle_status);
	HWA_BPR_RX_REG(b, core, recycle_cfg);
	if (core == 0) {
		HWA_BPR_RING_REG(b, core, freeidxsrc);
	}
	HWA_BPR_RX_REG(b, core, debug_d11bdest_err);
	HWA_BPR_RX_REG(b, core, debug_d11bdest_seq);
	HWA_BPR_RX_REG(b, core, debug_tail_err);
	HWA_BPR_RX_REG(b, core, debug_link_err);
	HWA_BPR_RX_REG(b, core, pagein_cfg);
	HWA_BPR_RX_REG(b, core, pagein_sub);
	if (core == 0) {
		HWA_BPR_RX_REG(b, core, rxpmgr_cfg);
	}
	if (core == 0) {
		HWA_BPR_RX_REG(b, core, alloc_rph_cfg);
	}
	HWA_BPR_RX_REG(b, core, d11b1dest_ring_wrindex_dir);
	HWA_BPR_RX_REG(b, core, mac_counter_mpdu);
	HWA_BPR_RX_REG(b, core, pagein_th);
	if (core == 0) {
		HWA_BPR_RX_REG(b, core, rxpmgr_tfrstatus);
	}
	HWA_BPR_RX_REG(b, core, d0mgr_tfrstatus);
	HWA_BPR_RX_REG(b, core, d1mgr_tfrstatus);
	HWA_BPR_RX_REG(b, core, d11bmgr_tfrstatus);
	if (core == 0) {
		HWA_BPR_RX_REG(b, core, freeidxmgr_tfrstatus);
	}
	if (core == 0) {
		HWA_BPR_RX_REG(b, core, rxp_localfifo_cfg_status);
	}
	HWA_BPR_RX_REG(b, core, mac_counter_r2m);
	HWA_BPR_RX_REG(b, core, d0_localfifo_cfg_status);
	HWA_BPR_RX_REG(b, core, d1_localfifo_cfg_status);
	HWA_BPR_RX_REG(b, core, d11b_localfifo_cfg_status);
	if (core == 0) {
		HWA_BPR_RX_REG(b, core, freeidx_localfifo_cfg_status);
	}
	HWA_BPR_RX_REG(b, core, mac_counter_ctrl);
	HWA_BPR_RX_REG(b, core, mac_counter_status);
	HWA_BPR_RX_REG(b, core, fw_alert_cfg);
	HWA_BPR_RX_REG(b, core, fw_rxcompensate);
	HWA_BPR_RX_REG(b, core, rxfill_ctrl0);
	HWA_BPR_RX_REG(b, core, rxfill_ctrl1);
	HWA_BPR_RX_REG(b, core, rxfill_compresslo);
	HWA_BPR_RX_REG(b, core, rxfill_compresshi);
	HWA_BPR_RX_REG(b, core, rxfill_desc0_templ_lo);
	HWA_BPR_RX_REG(b, core, rxfill_desc0_templ_hi);
	HWA_BPR_RX_REG(b, core, rxfill_desc1_templ_lo);
	HWA_BPR_RX_REG(b, core, rxfill_desc1_templ_hi);
	HWA_BPR_RX_REG(b, core, rxfill_status0);
	HWA_BPR_RX_REG(b, core, rph_reserve_cfg);
	HWA_BPR_RX_REG(b, core, rph_sw_buffer_addr);
	HWA_BPR_RX_REG(b, core, rph_reserve_req);
	HWA_BPR_RX_REG(b, core, rph_reserve_resp);
	HWA_BPR_RX_REG(b, core, debug_intstatus);
	HWA_BPR_RX_REG(b, core, debug_errorstatus);
	HWA_BPR_RX_REG(b, core, debug_hwa2status);
	HWA_BPR_RX_REG(b, core, debug_hwa2errorstatus);
	HWA_BPR_RX_REG(b, core, d11b1_ring_rdindex);
	HWA_BPR_RX_REG(b, core, mac_counter_ctrl1);
	HWA_BPR_RX_REG(b, core, mac_counter_status1);
	HWA_BPR_RX_REG(b, core, pagein_ext_cfg);

	HWA_BPR_RX_REG(b, core, pagein_sub_status);
	HWA_BPR_RX_REG(b, core, pagein_pre_status);
	HWA_BPR_RX_REG(b, core, pagein_alloc_status);
	HWA_BPR_RX_REG(b, core, r2m_fifoidx_cnt);
	HWA_BPR_RX_REG(b, core, r2m_framereq_cnt);
	HWA_BPR_RX_REG(b, core, recycle_status1);
	HWA_BPR_RX_REG(b, core, mac2rx_err_mpdu);

} // hwa_rxpath_regs_dump

void // Dump HWAPP HDBM related registers for HWA1x blocks 1a + 1b
hwa_rxpath_pp_hdbm_regs_dump(hwa_rxpath_t *rxpath, struct bcmstrbuf *b)
{
	hwa_dev_t *dev;
	hwa_rxfill_t *rxfill;
	uint32 core;

	dev = HWA_DEV(rxpath);
	rxfill = &dev->rxfill;

	for (core = 0; core < HWA_RX_CORES_MAX; core++) {
		if (rxfill->inited[core][0] == FALSE) {
			continue;
		}

#if defined(BCMMLC) && defined(HWA_MLO_BUILD)
		if (HWA_RX_CORE_IS_MLO(core) && !MLO_UNIT_IS_ACTIVE(dev->mlc_dev, core - 1)) {
			continue;
		}
#endif /* BCMMLC && HWA_MLO_BUILD */

		HWA_BPRINT(b, "%s core[%d] registers[%p] offset[0x%04x]\n",
			HWA1x, core, dev->rx_regs[core],
			((uintptr)(dev->rx_regs[core]) - (uintptr)(dev->regs)));
		HWA_BPR_RX_REG(b, core, debug_pagein_time);
	}
} // hwa_rxpath_pp_hdbm_regs_dump

#endif

#else /* BCMDBG || BCMDBG_DUMP || HWA_DUMP */

void // Dump HWA RX state for release driver
hwa_rxpath_dump_ext(hwa_rxpath_t *rxpath, struct bcmstrbuf *b)
{
	hwa_dev_t *dev;
	hwa_rxfill_t *rxfill;
	uint32 core;

	dev = HWA_DEV(rxpath);
	rxfill = &dev->rxfill;

	HWA_BPRINT(b, "rx debug register:\n");
	for (core = 0; core < HWA_RX_CORES_MAX; core++) {
		if (rxfill->inited[core][0] == FALSE) {
			continue;
		}

#if defined(BCMMLC) && defined(HWA_MLO_BUILD)
		if (HWA_RX_CORE_IS_MLO(core) && !MLO_UNIT_IS_ACTIVE(dev->mlc_dev, core - 1)) {
			continue;
		}
#endif /* BCMMLC && HWA_MLO_BUILD */

		HWA_BPR_RX_REG(b, core, pagein_status);
		if (core == 0) {
			HWA_BPR_RING_REG(b, core, rxpsrc);
			HWA_BPR_RX_REG(b, core, rxpmgr_tfrstatus);
			HWA_BPR_RX_REG(b, core, rxp_localfifo_cfg_status);
		}
		HWA_BPR_RX_REG(b, core, rxfill_status0);
		HWA_BPR_RX_REG(b, core, debug_errorstatus);
		HWA_BPR_RX_REG(b, core, debug_hwa2status);
		HWA_BPR_RX_REG(b, core, debug_hwa2errorstatus);
	}
}

#endif

/*
 * -----------------------------------------------------------------------------
 * Section: HWA3a TxPost Block
 * -----------------------------------------------------------------------------
 */

/*
 * -----------------------------------------------------------------------------
 * Section: HWA3a block bringup: attach, detach, and init phases
 * -----------------------------------------------------------------------------
 */

void // HWA3a: Cleanup/Free resources used by TxPost block
BCMATTACHFN(hwa_txpost_detach)(hwa_txpost_t *txpost)
{
	void *memory;
	uint32 mem_sz;
	hwa_dev_t *dev;

	HWA_FTRACE(HWA3a);

	if (txpost == (hwa_txpost_t*)NULL)
		return;

	// Audit pre-conditions
	dev = HWA_DEV(txpost);

	// Free frc_bitmap
	if (txpost->frc_bitmap != NULL) {
		memory = txpost->frc_bitmap;
		mem_sz = ROUNDUP(HWA_TXPOST_FLOWRINGS_MAX, NBBY)/NBBY;
		HWA_TRACE(("%s frc_bitmap -memory[%p:%u]\n", HWA3a, memory, mem_sz));
		MFREE(dev->osh, memory, mem_sz);
		txpost->frc_bitmap = NULL;
	}

	// HWA3a TxPost FlowRingConfig FRC: free memory
	if (txpost->frc_table != (hwa_txpost_frc_t*)NULL) {
		memory = txpost->frc_table;
		mem_sz = HWA_TXPOST_FLOWRINGS_MAX * sizeof(hwa_txpost_frc_t);
		HWA_TRACE(("%s frc_table -memory[%p:%u]\n", HWA3a, memory, mem_sz));
#ifdef HWA_TXPOST_FRC_OFFLOAD
		DVMFREE(dev->osh, memory, mem_sz);
#else
		MFREE(dev->osh, memory, mem_sz);
#endif
		txpost->frc_table = (hwa_txpost_frc_t*)NULL;
	}
} // hwa_txpost_detach

hwa_txpost_t * // HWA3a: Allocate resources for HWA3a txpost block
BCMATTACHFN(hwa_txpost_attach)(hwa_dev_t *dev)
{
	void *memory;
	uint32 mem_sz;
	hwa_regs_t *regs;
	hwa_txpost_t *txpost;
	int i;

	HWA_FTRACE(HWA3a);

	// Audit pre-conditions
	HWA_AUDIT_DEV(dev);

	// Setup locals
	regs = dev->regs;
	txpost = &dev->txpost;

	// Verify HWA3a block's structures
	HWA_ASSERT(sizeof(hwa_txpost_frc_t) == HWA_TXPOST_FRC_BYTES);
	HWA_ASSERT(sizeof(hwa_txpost_schedcmd_t) == HWA_TXPOST_SCHEDCMD_BYTES);
	HWA_ASSERT(sizeof(hwa_txpost_pktchain_t) == HWA_TXPOST_PKTCHAIN_BYTES);
#if !defined(HWA_NO_LUT)
	HWA_ASSERT(sizeof(hwa_txpost_sada_lut_elem_t) == HWA_TXPOST_SADA_BYTES);
	HWA_ASSERT(sizeof(hwa_txpost_flow_lut_elem_t) == HWA_TXPOST_FLOW_LUT_BYTES);
#endif

	// Set all pktpgr_trans_id as HWA_TXPOST_PKTPGR_TRANS_ID_INVALID
	for (i = 0; i < HWA_TXPOST_SCHEDCMD_RING_DEPTH; i++) {
		txpost->pktpgr_trans_id[i] = HWA_TXPOST_PKTPGR_TRANS_ID_INVALID;
	}

	// Confirm HWA TxPost Capabilities against Generics
	{
		uint32 cap, numbuf3a;

		cap = HWA_RD_REG_NAME(HWA3a, regs, top, hwahwcap1);
		HWA_ASSERT(BCM_GBF(cap, HWA_TOP_HWAHWCAP1_MAXSEGCNT3A3B) ==
			HWA_TX_DATABUF_SEGCNT_MAX);
		numbuf3a = BCM_GBF(cap, HWA_TOP_HWAHWCAP1_NUMBUF3A);
		HWA_ASSERT((numbuf3a * 256) == HWA_TXPATH_PKTS_MAX_CAP);
		BCM_REFERENCE(numbuf3a);
	}

#ifndef HWA_TXPOST_FRC_OFFLOAD
	// Allocate and initialize FRC table; use 8-byte alignment for DMA access.
	mem_sz = HWA_TXPOST_FLOWRINGS_MAX * sizeof(hwa_txpost_frc_t);
	if ((memory = MALLOC_ALIGN(dev->osh, mem_sz, 3)) == NULL) {
		HWA_ERROR(("%s frc table malloc size<%u> failure\n",
			HWA3a, mem_sz));
		HWA_ASSERT(memory != (void*)NULL);
		goto failure;
	}
	ASSERT(ISALIGNED(memory, 8));
	bzero(memory, mem_sz);
	HWA_TRACE(("%s frc_table +memory[%p,%u]\n", HWA3a, memory, mem_sz));
	txpost->frc_table = (hwa_txpost_frc_t*)memory;
#endif /* !HWA_TXPOST_FRC_OFFLOAD */

	// Allocate frc_bitmap
	mem_sz = ROUNDUP(HWA_TXPOST_FLOWRINGS_MAX, NBBY)/NBBY;
	if ((memory = MALLOCZ(dev->osh, mem_sz)) == NULL) {
		HWA_ERROR(("%s frc bitmap malloc size<%u> failure\n",
			HWA3a, mem_sz));
		HWA_ASSERT(memory != (void*)NULL);
		goto failure;
	}
	HWA_TRACE(("%s frc_bitmap +memory[%p,%u]\n", HWA3a, memory, mem_sz));
	txpost->frc_bitmap = (uint8*)memory;

	/*
	 * Following registers are ONLY for debugging HWA
	 *  hwa_tx_pkt_ch_t tx_pkt_ch[HWA_TX_PKT_CH_MAX]
	 *  pkt_ch_valid
	 *  pkt_ch_flowid_reg[HWA_TX_PKT_CH_MAX / 2]
	 */

	// Octet Count based Schedule Commands NOT SUPPORTED txplavg_weights_reg

#if !defined(HWA_NO_LUT)
	// Initialize Per interface Priority LUT
	txpost->prio_addr = hwa_axi_addr(dev, HWA_AXI_TXPOST_PRIO_LUT);

	// Initialize Unique SADA LUT
	txpost->sada_addr = hwa_axi_addr(dev, HWA_AXI_TXPOST_SADA_LUT);

	// Inilialize Flow LUT
	// Auto find next free flowid feature not supported: reg txpost_config
	txpost->flow_addr = hwa_axi_addr(dev, HWA_AXI_TXPOST_FLOW_LUT);
#endif /* !HWA_NO_LUT */

	// Reset schedule command histogram
	HWA_BCMDBG_EXPR(memset(txpost->schecmd_histogram, 0,
		sizeof(txpost->schecmd_histogram)));

	return txpost;

failure:
	hwa_txpost_detach(txpost);
	HWA_WARN(("%s attach failure\n", HWA3a));

	return ((hwa_txpost_t*)NULL);

} // hwa_txpost_attach

void // HWA3a: Allocate resources configuration for HWA3a block
hwa_txpost_preinit(hwa_txpost_t *txpost)
{
	hwa_dev_t *dev;
	void *memory = NULL;
	uint32 mem_sz = 0;
#ifdef HWA_TXPOST_FRC_OFFLOAD
	uint64 frc_table_u64;
	haddr64_t frc_table_haddr64;
	uintptr frc_table_s2p;
#endif

	HWA_FTRACE(HWA3a);

	// Audit pre-conditions
	dev = HWA_DEV(txpost);

	BCM_REFERENCE(dev);
	BCM_REFERENCE(memory);
	BCM_REFERENCE(mem_sz);

#ifdef HWA_TXPOST_FRC_OFFLOAD
	// Allocate and initialize FRC table
	mem_sz = HWA_TXPOST_FLOWRINGS_MAX * sizeof(hwa_txpost_frc_t);
	if ((memory = DVMALLOC(dev->osh, mem_sz)) == NULL) {
		HWA_ERROR(("%s frc table malloc size<%u> failure\n",
			HWA3a, mem_sz));
		HWA_ASSERT(memory != (void*)NULL);
		OSL_SYS_HALT();
		return;
	}
	txpost->frc_table = (hwa_txpost_frc_t*)memory;

	frc_table_haddr64 = swp_swapper_va_to_hddr((uint32)memory);
	if (HADDR64_IS_ZERO(frc_table_haddr64)) {
		HWA_ERROR(("Preinit frc_table_haddr64 failed\n"));
		HWA_ASSERT(0);
		return;
	}

	HWA_TRACE(("%s frc_table +memory[va:0x%p,haddr:0x%x_%x,%u]\n", HWA3a, memory,
		HADDR64_HI(frc_table_haddr64), HADDR64_LO(frc_table_haddr64), mem_sz));

	HADDR64_TO_U64(frc_table_haddr64, frc_table_u64);

	if (hme_usr_is_bhm_alloc(HME_USER_RWSWAP)) {
		frc_table_s2p = sbtopcie_translate(hme_sbtopcie_usr(HME_USER_RWSWAP),
			frc_table_u64, mem_sz);
	} else {
		frc_table_s2p = sbtopcie_setup(SBTOPCIE_USR_FRC, frc_table_u64,
			mem_sz, SBTOPCIE_MODE_PRIVATE);
	}

	txpost->frc_table_s2p = (hwa_txpost_frc_t*)frc_table_s2p;
#endif /* HWA_TXPOST_FRC_OFFLOAD */

	/* One-time SW defaults (from attach FRC or offload alloc above); before init regs. */
	hwa_txpost_frc_table_init(txpost);
#if !defined(HWA_NO_LUT)
	hwa_txpost_prio_lut_init(txpost);
	hwa_txpost_sada_swt_init(txpost);
	hwa_txpost_flow_swt_init(txpost);
#endif /* !HWA_NO_LUT */
}

void // HWA3a: Init TxPost block AFTER DHD handshake pcie_ipc initialized.
hwa_txpost_init(hwa_txpost_t *txpost)
{
	uint32 u32;
	hwa_dev_t *dev;
	hwa_regs_t *regs;
	pcie_ipc_rings_t *pcie_ipc_rings;

	HWA_FTRACE(HWA3a);

	// Audit pre-conditions
	dev = HWA_DEV(txpost);
	HWA_ASSERT(dev->pcie_ipc_rings != (pcie_ipc_rings_t*)NULL);

	// Setup locals
	regs = dev->regs;
	pcie_ipc_rings = dev->pcie_ipc_rings;

	// Setup IPv4 and Ipv6 EtherType
	u32 = (0U
		| BCM_SBF(HTON16(ETHER_TYPE_IP),
			HWA_TX_TXPOST_ETHR_TYPE_ETHERNETTYPE1)
		| BCM_SBF(HTON16(ETHER_TYPE_IPV6),
			HWA_TX_TXPOST_ETHR_TYPE_ETHERNETTYPE2)
		| 0U);
	HWA_ASSERT(u32 == 0xdd860008);
	HWA_WR_REG_NAME(HWA3a, regs, tx, txpost_ethr_type, u32);

	// Setup 8021Q EtherType
	if (HWAREV_GE(dev->corerev, 140)) {
		u32 = (0U
			| BCM_SBF(HTON16(ETHER_TYPE_8021Q),
				HWA_TX_TXPOST_ETHR_TYPE3_ETHERNETTYPE3)
			| 0U);
		HWA_ASSERT(u32 == 0x0081);
		HWA_WR_REG_NAME(HWA3a, regs, tx, txpost_ethr_type3, u32);
	}

	// FRC table base address in dongle memory
#ifdef HWA_TXPOST_FRC_OFFLOAD
	u32 = HWA_PTR2UINT(txpost->frc_table_s2p);
#else
	u32 = HWA_PTR2UINT(txpost->frc_table);
#endif
	HWA_WR_REG_NAME(HWA3a, regs, tx, txpost_frc_base_addr, u32);

	{   // Update txpost_config::TxPostLocalMemDepth to be multiple of WI size
		uint8 wi_size; // size of a TxPost work item
		uint32 num_wi; // number of work items
		uint32 local_mem_depth; // HWA3a local memory to save DMAed work items

		// Read HW default value
		u32 = HWA_RD_REG_NAME(HWA3a, regs, tx, txpost_config);
		local_mem_depth =
			BCM_GBF(u32, HWA_TX_TXPOST_CONFIG_TXPOSTLOCALMEMDEPTH);

		// HW default value is out of sync. 3A can support maximum to
		// 128 WI in cwi64 format [32B, 8 words].
		if (local_mem_depth < HWA_TXPOST_LOCAL_MEM_DEPTH) {
			HWA_TRACE(("Adjust local_mem_depth <%u> to <%u>\n",
				local_mem_depth, HWA_TXPOST_LOCAL_MEM_DEPTH));
			local_mem_depth = HWA_TXPOST_LOCAL_MEM_DEPTH;
		}
		// 1024 x 4 is a multiple of 128 hwa_txpost_cwi64_t workitems
		num_wi = (local_mem_depth * HWA_TXPOST_MEM_ADDR_W)
			/ HWA_TXPOST_CWI64_BYTES;
		// NOTE: The # of WI in HWA local memory cannot > 128
		// Override the local_mem_depth to meet maximum 128 workitems.
		if (num_wi > HWA_TXPOST_LOCAL_WORKITEMS) {
			HWA_TRACE(("Adjust num_wi <%u> to <%u>\n",
				num_wi, HWA_TXPOST_LOCAL_WORKITEMS));
			num_wi = HWA_TXPOST_LOCAL_WORKITEMS;
		}

		local_mem_depth = (num_wi * HWA_TXPOST_CWI64_BYTES)
			/ HWA_TXPOST_MEM_ADDR_W;

		wi_size = HWA_TXPOST_CWI64_BYTES;
		HWA_PRINT("%s(%d): HWA_TXPOST_CWI64_BYTES, num_wi<%u> local_mem_depth<%u>"
			" wi_size<%u>\n", __FUNCTION__, __LINE__, num_wi, local_mem_depth,
			wi_size);

		u32 = (0U
			| BCM_SBF(hwa_txpost_sequence_fw_command,
				HWA_TX_TXPOST_CONFIG_TXPOSTLOCALMEMMODE)
			| BCM_SBF(local_mem_depth, HWA_TX_TXPOST_CONFIG_TXPOSTLOCALMEMDEPTH)
			| BCM_SBF(HWA_TXPOST_MIN_FETCH_THRESH_FREEIDX,
				HWA_TX_TXPOST_CONFIG_MIN_FETCH_THRESH_TXPPKTDEALLOC)
#ifdef HWA_TXPOST_FREEIDXTX
			| BCM_SBF(1, HWA_TX_TXPOST_CONFIG_SWTXPKTDEALLOCIFENABLE)
#else
			| BCM_SBF(0, HWA_TX_TXPOST_CONFIG_SWTXPKTDEALLOCIFENABLE)
#endif
			| BCM_SBIT(HWA_TX_TXPOST_CONFIG_AUTOSTARTNEXTEMPYLOCDISABLE)
			| BCM_SBIT(HWA_TX_TXPOST_CONFIG_TXPKTPKTNEXTDEALLOCHW)
			| 0U);
		HWA_WR_REG_NAME(HWA3a, regs, tx, txpost_config, u32);

		u32 = (0U
			| BCM_SBF(wi_size, HWA_TX_TXPOST_WI_CTRL_WORKITEMSIZE)
			| BCM_SBF(0U, HWA_TX_TXPOST_WI_CTRL_WORKITEMOFFSET)
			| BCM_SBF(wi_size, HWA_TX_TXPOST_WI_CTRL_WORKITEMSIZECOPY)
			| 0U);
		HWA_WR_REG_NAME(HWA3a, regs, tx, txpost_wi_ctrl, u32);

		txpost->wi_size = wi_size;

		u32 = (0U
			| BCM_SBF(0, HWA_TXPOST_FRC_AGGR_DEPTH)
			| BCM_SBF(HWA_TXPOST_FRC_COMPACT_MSG_FORMAT,
				HWA_TXPOST_FRC_AGGR_MODE)
			| 0U);

		// Ensure all FRC configuration use common aggr_spec
		txpost->aggr_spec =
			(uint8)(u32 >> HWA_TXPOST_FRC_AGGR_DEPTH_SHIFT);
		HWA_TRACE(("%s init wi_size<%u> aggr_spec<%x>\n",
			HWA3a, txpost->wi_size, txpost->aggr_spec));
	}

	// Enable HWA3a to BZERO the rest of the SW Packet
	u32 = (0U
#ifdef HWA_TXPOST_BZERO_PKTTAG
		| BCM_SBIT(HWA_TX_TXPOST_CFG1_BZERO_PKTTAG_SUPPORT)
#endif
		| BCM_SBIT(HWA_TX_TXPOST_CFG1_BIT63OFPAYLOADADDR)
		| BCM_SBIT(HWA_TX_TXPOST_CFG1_SETSOFEOF4WIF)
		| 0U);
	u32 |= BCM_SBF(32, HWA_TX_TXPOST_CFG1_TXP_MEMORY_TH);
#ifdef HWA_PKTPGR_PACKING_N_WI
	if (HWAREV_GE(dev->corerev, 136)) {
		u32 |= BCM_SBIT(HWA_TX_TXPOST_CFG1_AGGR16WI);
		/* Trigger WI threshold for packing NWI. Default value is 2. */
		u32 |= BCM_SBF(2, HWA_TX_TXPOST_CFG1_TRGWITH);
	}
	/* 6718B0(140)/6719C0(141): Enable DISSAFWI - WI fetch and packing N_WI in parallel */
	if (HWAREV_GE(dev->corerev, 140)) {
		u32 |= BCM_SBIT(HWA_TX_TXPOST_CFG1_DISSAFWI);
	}
#endif
	HWA_WR_REG_NAME(HWA3a, regs, tx, txpost_cfg1, u32);

	// Settings "NotPCIE, Coherent and AddrExt" for misc HW DMA transactions
	u32 = (0U /* 19b = 0x0007FF22 */
		// | BCM_SBIT(HWA_TX_DMA_DESC_TEMPLATE_DMAPCIEDESCTEMPLATENOTPCIE)
		| BCM_SBF(dev->host_coherency,
		          HWA_TX_DMA_DESC_TEMPLATE_DMAPCIEDESCTEMPLATECOHERENT)
		| BCM_SBF(0, HWA_TX_DMA_DESC_TEMPLATE_DMAPCIEDESCTEMPLATEADDREXT)
		// | BCM_SBIT(HWA_TX_DMA_DESC_TEMPLATE_ dmapcierdidxdesctemplatenotpcie)
		| BCM_SBF(dev->host_coherency,
		          HWA_TX_DMA_DESC_TEMPLATE_DMAPCIERDIDXDESCTEMPLATECOHERENT)
		| BCM_SBF(0, HWA_TX_DMA_DESC_TEMPLATE_DMAPCIERDIDXDESCTEMPLATEADDREXT)
		| BCM_SBIT(HWA_TX_DMA_DESC_TEMPLATE_DMARDIDXDESCTEMPLATENOTPCIE)
		| BCM_SBIT(HWA_TX_DMA_DESC_TEMPLATE_DMARDIDXDESCTEMPLATECOHERENT)
		| BCM_SBIT(HWA_TX_DMA_DESC_TEMPLATE_DMACMDQDESCTEMPLATENOTPCIE)
		| BCM_SBIT(HWA_TX_DMA_DESC_TEMPLATE_DMACMDQDESCTEMPLATECOHERENT)
		| BCM_SBIT(HWA_TX_DMA_DESC_TEMPLATE_DMAFRCDESCTEMPLATENOTPCIE)
		| BCM_SBIT(HWA_TX_DMA_DESC_TEMPLATE_DMAFRCDESCTEMPLATECOHERENT)
		| BCM_SBIT(HWA_TX_DMA_DESC_TEMPLATE_DMATXPKTDESCTEMPLATENOTPCIE)
		| BCM_SBIT(HWA_TX_DMA_DESC_TEMPLATE_DMATXPKTDESCTEMPLATECOHERENT)
		| BCM_SBIT(HWA_TX_DMA_DESC_TEMPLATE_DMAPKTCHQDESCTEMPLATENOTPCIE)
		| BCM_SBIT(HWA_TX_DMA_DESC_TEMPLATE_DMAPKTCHQDESCTEMPLATECOHERENT)
		| BCM_SBIT(HWA_TX_DMA_DESC_TEMPLATE_DMAHWADESCTEMPLATENOTPCIE)
		| BCM_SBIT(HWA_TX_DMA_DESC_TEMPLATE_NONDMAFRCREADTEMPLATECOHERENT)
		| BCM_SBIT(HWA_TX_DMA_DESC_TEMPLATE_NONDMAPLAVGFRCWRTEMPLATECOHERENT)
		| BCM_SBIT(HWA_TX_DMA_DESC_TEMPLATE_NONDMAPKTTAGWRTEMPLATECOHERENT)
		| 0U);
	HWA_WR_REG_NAME(HWA3a, regs, tx, dma_desc_template, u32);

	{   // Setup base addresses of indices arrays in dongle and host

		// Exclude the RD WR indices of H2D Common rings

		// WR indices base address in dongle memory
		u32 = pcie_ipc_rings->h2d_wr_daddr32 + HWA_TXPOST_FLOWRING_RDWR_BASE_OFFSET;
		HWA_WR_REG_NAME(HWA3a, regs, tx, h2d_wr_ind_array_base_addr, u32);

		// RD indices base address in dongle memory
		u32 = pcie_ipc_rings->h2d_rd_daddr32  + HWA_TXPOST_FLOWRING_RDWR_BASE_OFFSET;
		HWA_WR_REG_NAME(HWA3a, regs, tx, h2d_rd_ind_array_base_addr, u32);

		// RD indices base address in host memory
		u32 = HADDR64_LO(pcie_ipc_rings->h2d_rd_haddr64)
		      + HWA_TXPOST_FLOWRING_RDWR_BASE_OFFSET;
		HWA_WR_REG_NAME(HWA3a, regs, tx,
			h2d_rd_ind_array_host_base_addr_l, u32);
		HWA_WR_REG_NAME(HWA3a, regs, tx, h2d_rd_ind_array_host_base_addr_h,
			HWA_HOSTADDR64_HI32(HADDR64_HI(pcie_ipc_rings->h2d_rd_haddr64)));
	}

	/* Reserved headroom must be smaller than the max txfrag buffer size. */
	STATIC_ASSERT(PKTFRAGSZ <= HWA_PP_PKTDATABUF_TXFRAG_MAX_BYTES);

	// The register setting is used for headroom configuration whem
	// WI is translated TxLfrag in HWA2.2. shift unit is word(32-bit).
	u32 = HWA_RD_REG_NAME(HWA3a, regs, tx, hwapp_config);
	u32 = BCM_CBF(u32, HWA_TX_HWAPP_CONFIG_PP_HEADROOM_CFG);
#ifdef HWA_PKTPGR_PACKING_N_WI
	u32 |= BCM_SBIT(HWA_TX_HWAPP_CONFIG_PP_PACK_NWI);
#else
	u32 = BCM_CBIT(u32, HWA_TX_HWAPP_CONFIG_PP_PACK_NWI);
#endif
	u32 |= BCM_SBF(HWA_TXPOST_DATA_OFFSET_WORDS,
		HWA_TX_HWAPP_CONFIG_PP_HEADROOM_CFG);
	HWA_WR_REG_NAME(HWA3a, regs, tx, hwapp_config, u32);

	if (HWAREV_GE(dev->corerev, 140)) {
		u32 = HWA_RD_REG_NAME(HWA3a, regs, tx, hwapp_config2);
#ifdef HWA_PKTPGR_AMSDU_TOTLEN_HW
		// Enable the HW AMSDU accumulation for total length calculation.
		u32 |= BCM_SBIT(HWA_TX_HWAPP_CONFIG2_PP_ACC_EN) |
			BCM_SBIT(HWA_TX_HWAPP_CONFIG2_PP_PADDING_TOTLEN_EN);
		u32 = BCM_CBF(u32, HWA_TX_HWAPP_CONFIG2_PP_ACC_LENGTH);
		u32 |= BCM_SBF(DOT11_LLC_SNAP_HDR_LEN + ETHER_HDR_LEN,
			HWA_TX_HWAPP_CONFIG2_PP_ACC_LENGTH);
		u32 = BCM_CBF(u32, HWA_TX_HWAPP_CONFIG2_PP_ADJ_LEN);
		u32 = BCM_CBF(u32, HWA_TX_HWAPP_CONFIG2_PP_ADJ_ADDR);
#if defined(BCM_DHDHDR)
		u32 |= BCM_SBIT(HWA_TX_HWAPP_CONFIG2_PP_PADDING_LEN_EN) |
			BCM_SBF(DOT11_LLC_SNAP_HDR_LEN + ETHER_HDR_LEN,
			HWA_TX_HWAPP_CONFIG2_PP_ADJ_LEN) |
			BCM_SBF(DOT11_LLC_SNAP_HDR_LEN + ETHER_HDR_LEN,
			HWA_TX_HWAPP_CONFIG2_PP_ADJ_ADDR);
#else
		u32 |= BCM_SBF(ETHER_HDR_LEN, HWA_TX_HWAPP_CONFIG2_PP_ADJ_LEN) |
			BCM_SBF(ETHER_HDR_LEN, HWA_TX_HWAPP_CONFIG2_PP_ADJ_ADDR);
#endif
#endif /* HWA_PKTPGR_AMSDU_TOTLEN_HW */
#ifndef HWA_TXPOST_FRC_28BYTE
		// After 6718B0 and 6719C0, FRC size can be 24 bytes.
		// bit21 is for FRC size. 0 is 28 bytes by default. 1 is 24 bytes.
		u32 |= BCM_SBIT(HWA_TX_HWAPP_CONFIG2_PP_FRC_SIZE_CONFIG);
#endif /* !HWA_TXPOST_FRC_28BYTE */
		HWA_WR_REG_NAME(HWA3a, regs, tx, hwapp_config2, u32);
	}

	/* Invalidate last flowring hint so next TXPOST page-in uses correct FRC path
	 * (see hwa_txpost_schedcmd_request). Must run on every init, including reinit.
	 */
	 txpost->prev_flowring_id = (uint16)0xFFFF;
} // hwa_txpost_init

#ifdef HWA_FATAL_REINIT_BUILD
/* Reclaim V2R in-flight packets on fatal HWA page-in recovery.
 *
 * Instead of posting TXCPL (which can stall if the ring is full), clear the
 * flowid_override field in each stuck WI in host DDR -- this fixes the HW
 * corruption that caused the page-in stall.  V_PKTS are restored so the SQS
 * scheduler can re-fetch the packets after reinit.  rd is NOT advanced; WIs
 * remain in the ring and the host retransmits them when the flow ring is
 * reopened.
 */
static void
hwa_txpost_v2r_reclaim(hwa_txpost_t *txpost)
{
	hwa_dev_t		*dev;
	struct dngl_bus		*pciedev;
	flowring_t		*flow_ring;
	hwa_txpost_frc_t	*frc;
	hwa_txpost_cwi64_t	wi;
	uint16			frc_id, ringid;
	uint16			total_v2r, v2r;
	uint16			ring_size, start_idx, wi_idx;
	uint16			i;
	uint8			sqs_client;
	bool			sup_pend;
	dma64addr_t		haddr64;
	uint64			haddr_u64;

	HWA_ASSERT(txpost != (hwa_txpost_t*)NULL);

	dev     = HWA_DEV(txpost);
	pciedev = dev->pciedev;

	for (frc_id = 0; frc_id < HWA_TXPOST_FLOWRINGS_MAX; frc_id++) {
		ringid    = HWA_TXPOST_FRCID_2_FLOWRINGID(frc_id);
		flow_ring = pciedev->h2d_submitring_ptr[ringid];
		if (flow_ring == NULL)
			continue;

		frc       = &txpost->frc_table[frc_id];
		ring_size = MSGBUF_MAX(flow_ring);
		sup_pend  = FLOW_RING_SUP_PEND_ISSET(flow_ring);

		if (sup_pend) {
			/*
			 * V2R_SUPPRESS path: suppress fired before fatal reinit.
			 * fetch_ptr == rd (rewind by pciedev_flow_ring_data_cancel()).
			 * sqs_vpkts_rewind() already restored V_PKTS - keep them so
			 * the scheduler can re-fetch after reinit.
			 * Do NOT advance rd; WIs remain in ring for re-processing.
			 */
			total_v2r = MSGBUF_V2R_SUPPRESS(flow_ring);
			if (total_v2r == 0)
				continue;

			if (PCIEDEV_SQS_V2R_SUPPRESS(pciedev) >= total_v2r)
				PCIEDEV_SQS_V2R_SUPPRESS(pciedev) -= total_v2r;
			else
				PCIEDEV_SQS_V2R_SUPPRESS(pciedev) = 0;
			MSGBUF_V2R_SUPPRESS(flow_ring) = 0;

			/* fetch_ptr was rewound to rd: WIs start here */
			start_idx = flow_ring->cmn.fetch_ptr;

			/* Clear suppress flag for clean reinit */
			FLOW_RING_SUP_PEND_RESET(flow_ring);

			HWA_WARN(("%s: frc_id<%u> ringid<%u> fixing %u V2R_SUPPRESS WIs\n",
				__FUNCTION__, frc_id, ringid, total_v2r));

		} else {
			/*
			 * Normal V2R path: sqs_v2r_request_hwa() advanced fetch_ptr
			 * past the zone and decremented V_PKTS.  Restore V_PKTS and
			 * rewind fetch_ptr so these packets are re-fetchable after reinit.
			 */
			total_v2r = 0;
			FOREACH_SQS_CLIENT(sqs_client) {
				v2r = MSGBUF_CLIENT_V2R_PKTS(flow_ring, sqs_client);
				if (v2r == 0)
					continue;
				if (PCIEDEV_SQS_CLIENT_V2R_PKTS(pciedev, sqs_client) >= v2r)
					PCIEDEV_SQS_CLIENT_V2R_PKTS(pciedev, sqs_client) -= v2r;
				else
					PCIEDEV_SQS_CLIENT_V2R_PKTS(pciedev, sqs_client) = 0;
				MSGBUF_CLIENT_V2R_PKTS(flow_ring, sqs_client) = 0;
				total_v2r += v2r;
			}
			if (total_v2r == 0)
				continue;

			/* V2R in-flight zone is [rd .. rd+total_v2r-1]: start at rd */
			start_idx = MSGBUF_RD(flow_ring);

			/* Rewind fetch_ptr before sqs_vpkts_rewind(): HOST_PKTS is
			 * computed dynamically as NTXPACTIVE(fetch_ptr, WRp.idx, MAX) + qd;
			 * while fetch_ptr still points past the V2R zone, HOST_PKTS is
			 * too small and the audit (V_PKTS + SPP_PKTS == HOST_PKTS) fails.
			 */
			flow_ring->cmn.fetch_ptr = MSGBUF_RD(flow_ring);

			/* Restore V_PKTS so the scheduler sees them after reinit */
			sqs_vpkts_rewind(pciedev, flow_ring, total_v2r);

			HWA_WARN(("%s: frc_id<%u> ringid<%u> fixing %u V2R WIs\n",
				__FUNCTION__, frc_id, ringid, total_v2r));
		}

		/* PIO-read each stuck WI, clear flowid_override, write back to host DDR.
		 * This fixes the HW bug that left an invalid flowid_override in the WI,
		 * preventing it from being processed correctly on re-fetch after reinit.
		 */
		for (i = 0; i < total_v2r; i++) {
			wi_idx     = (start_idx + i) % ring_size;
			haddr64    = frc->haddr64;
			haddr64.hi &= ~SI_PCIE_DMA_H32;
			haddr64.lo += (wi_idx * HWA_TXPOST_CWI64_BYTES);
			HADDR64_TO_U64(haddr64, haddr_u64);

			sbtopcie_cpy32((uintptr)&wi, haddr_u64,
				HWA_TXPOST_CWI64_WORDS, SBTOPCIE_DIR_H2D);

			if (!HWA_HOST_PKTID_ISVALID(wi.host_pktid)) {
				HWA_WARN(("%s: frc_id<%u> wi_idx<%u> invalid pktid, skip\n",
					__FUNCTION__, frc_id, wi_idx));
				continue;
			}

			wi.flowid_override = 0;
			sbtopcie_cpy32((uintptr)&wi, haddr_u64,
				HWA_TXPOST_CWI64_WORDS, SBTOPCIE_DIR_D2H);
		}

		/* Restore HBM credit: sqs_v2r_request_hwa() decremented hbm_avail_sw
		 * when these WIs were fetched; since no TXCPL is sent, restore it
		 * explicitly so future V2R requests after reinit have sufficient credit.
		 */
		hwa_hbm_avail_add(dev, total_v2r);
	}

	/* hwa_txpost_wl_sendup() normally decrements wi_count_tot/wi_count[] on
	 * each response.  Since this path bypasses that handler, zero them here
	 * so hwa_txpost_deinit() and subsequent init start from a clean state.
	 */
	txpost->wi_count_tot = 0;
	for (i = 0; i < HWA_TXPOST_SCHEDCMD_RING_DEPTH; i++) {
		txpost->wi_count[i] = 0;
	}
}

/* Called from hwa_resource_reclaim() before WLC TX queues are flushed.
 * On fatal reinit: fix stuck V2R in-flight WIs (clear flowid_override, restore
 * V_PKTS) so the host can re-fetch them after reinit without stalling TXCPL.
 * On normal reinit: wait for any in-flight TxPost page-in to complete
 * before proceeding with datapath teardown.
 */
void
hwa_txpost_resource_drain(hwa_dev_t *dev)
{
	if (dev->fatal_reinit) {
		hwa_txpost_v2r_reclaim(&dev->txpost);
	} else {
		hwa_pktpgr_txpost_wait_to_finish(dev);
	}
}
#endif /* HWA_FATAL_REINIT_BUILD */

void // HWA3a: Deinit TxPost block
hwa_txpost_deinit(hwa_txpost_t *txpost)
{
	/* On reinit (rev > 136 only): reset SW counters so the next init starts
	 * from a clean slot 0.  Safe only after hwa_resource_reclaim() has called
	 * hwa_txpost_resource_drain() to flush all in-flight pagein_req/rsp
	 * transactions; without that explicit drain the pktpgr_trans_id[] mappings
	 * may still be live when this runs.  On rev 135 (no HWA_FATAL_REINIT_BUILD)
	 * hwa_resource_reclaim() is skipped so we must not touch these fields here.
	 *
	 * wi_count_tot/wi_count[] are zeroed by hwa_txpost_v2r_reclaim() on the
	 * fatal-reinit path and by hwa_txpost_wl_sendup() on the normal path.
	 */
#ifdef HWA_FATAL_REINIT_BUILD
	hwa_dev_t *dev = HWA_DEV(txpost);
	if (dev->reinit) {
		int i;

		txpost->schedcmd_id = 0;
		txpost->pktchain_id = 0;

		/* Invalidate all pktpgr_trans_id slots */
		for (i = 0; i < HWA_TXPOST_SCHEDCMD_RING_DEPTH; i++) {
			txpost->pktpgr_trans_id[i] = HWA_TXPOST_PKTPGR_TRANS_ID_INVALID;
		}
	}
#endif /* HWA_FATAL_REINIT_BUILD */
}

int // PAGEIN TXPOST
hwa_txpost_schedcmd_request(struct hwa_dev *dev, uint32 flowring_id,
	uint16 rd_idx, uint32 transfer_count, uint8 sched_flags)
{
	int pktpgr_trans_id;
	uint32 frc_id;
	hwa_txpost_t *txpost;
	hwa_pp_pagein_req_txpost_t req;
	uint8 next_schedcmd_id;
	uint8 cur_schedcmd_id;

	// Setup locals
	txpost = &dev->txpost;
	pktpgr_trans_id = HWA_FAILURE;
	cur_schedcmd_id = txpost->schedcmd_id;

	HWA_ASSERT(transfer_count);

#ifdef HWA_FATAL_REINIT_BUILD
	// Reject new TXP page-in requests during fatal error recovery or reinit.
	// fatal_reinit is set by hwa_pktpgr_fatal_error() and cleared after reinit.
	if (dev->fatal_reinit || dev->reinit) {
		HWA_TRACE(("%s fatal_reinit/reinit set, reject schedcmd\n", __FUNCTION__));
		goto done;
	}
#endif /* HWA_FATAL_REINIT_BUILD */

	// We need keep at least one slot is empty.
	next_schedcmd_id = NEXTTXP(cur_schedcmd_id, HWA_TXPOST_SCHEDCMD_RING_DEPTH);
	if (txpost->pktpgr_trans_id[next_schedcmd_id] !=
		HWA_TXPOST_PKTPGR_TRANS_ID_INVALID) {
		HWA_TRACE(("TxPost request full\n"));
		goto done;
	}

	// Entry should be cleared on pktchain processing
	HWA_ASSERT(TXPOST_SCHED_FLAGS(txpost, cur_schedcmd_id) == 0);

	// Construct req
	frc_id = HWA_TXPOST_FLOWRINGID_2_FRCID(flowring_id);
	if (isset(txpost->frc_bitmap, frc_id) ||
	    txpost->prev_flowring_id != flowring_id) {
		req.trans = HWA_PP_PAGEIN_TXPOST_WITEMS_FRC;
		clrbit(txpost->frc_bitmap, frc_id);
	} else {
		req.trans = HWA_PP_PAGEIN_TXPOST_WITEMS;
	}
	req.rd_idx           = rd_idx;          // flowring RD index
	req.transfer_count   = transfer_count;  // number of TxPosts witems
	req.flowring_id      = frc_id;          // flowring(FRC) index
	req.tagged           = HWA_PP_CMD_NOT_TAGGED; // not tagged req

	pktpgr_trans_id = hwa_pktpgr_request(dev, hwa_pktpgr_pagein_req_ring, &req);

	if (pktpgr_trans_id == HWA_FAILURE) {
		HWA_TRACE(("%s schedcmd failure ring<%u> frc<%u> <rd<%u> count<%u> trans<%u>\n",
			HWA3a, flowring_id, frc_id, rd_idx, transfer_count, req.trans));
		goto done;
	}

	// Remember transfer count for specific schedcmd id.
	txpost->wi_count[cur_schedcmd_id] = transfer_count;
	txpost->wi_count_tot             += transfer_count;

	HWA_BCMDBG_EXPR({
		uint index;
		index = ((transfer_count - 1) >> HWA_TXPOST_HISTOGRAM_UNIT_SHIFT);
		if (index >= HWA_TXPOST_HISTOGRAM_MAX) {
			txpost->schecmd_histogram[HWA_TXPOST_HISTOGRAM_MAX-1]++;
		}
		else
			txpost->schecmd_histogram[index]++;
	});

	// Save pktpgr request trans_id for this schedcmd_id
	txpost->pktpgr_trans_id[cur_schedcmd_id] = (uint16)pktpgr_trans_id;

	HWA_PP_DBG(HWA_PP_DBG_3A, "  >>PAGEIN::REQ %s: pkts %3u rd %3u "
		"flowing %3u frc %3u schedcmd_id %3u pktchain_id %3u trans %3u "
		"==TXPOST-REQ(%d)==>\n\n", (req.trans == HWA_PP_PAGEIN_TXPOST_WITEMS_FRC) ?
		"TXPOST_WITEMS_FRC" : "TXPOST_WITEMS", req.transfer_count, req.rd_idx,
		flowring_id, req.flowring_id, cur_schedcmd_id, txpost->pktchain_id,
		req.trans, pktpgr_trans_id);

	// Recoder the flowring_id per schedcmd_id for flowid
	// lookup when 3a audit failure.
	txpost->flowring_id[cur_schedcmd_id] = flowring_id;
	txpost->prev_flowring_id = flowring_id;

	// Schedule flags
	TXPOST_SCHED_FLAGS(txpost, cur_schedcmd_id) |= sched_flags;

	//Increase schedcmd_id
	txpost->schedcmd_id = next_schedcmd_id;

done:

	return pktpgr_trans_id;

}   // hwa_txpost_schedcmd_request()

HWA_BCMDBG_EXPR(uint32 g_txpost_mem_local[1024]);
HWA_BCMDBG_EXPR(hwa_pp_lbuf_t g_txlbuf);
HWA_BCMDBG_EXPR(hwa_txpost_cwi64_t g_txpost_wi);
static void
hwa_txpost_wi_dump(hwa_dev_t *dev, void *txlbuf, bool stop)
{
	HWA_BCMDBG_EXPR({
		hwa_txpost_t *txpost;
		hwa_txpost_frc_t *frc;
		dma64addr_t haddr64;
		uint64 haddr_u64;
		uint32 idx;
		uint32 axi_mem_addr;
		uint16 rd_idx;
		uint32 frc_id;

		txpost = &dev->txpost;
		rd_idx = PKTFRAGRINGINDEX(dev->osh, txlbuf);
		frc_id = PKTFLOWIDOVERRIDE(dev->osh, txlbuf);

		// Save the HWA internal memory for gdb
		axi_mem_addr = (uint32)hwa_axi_addr(dev, HWA_AXI_TXPOST_MEMORY);
		for (idx = 0; idx < 1024; idx++) {
			HWA_RD_MEM32("TxPostMem", uint32, axi_mem_addr,
				&g_txpost_mem_local[idx]);
			axi_mem_addr += 4;
		}

		// Save the txlbuf that HWA3A got.
		memcpy(&g_txlbuf, txlbuf, HWA_PP_LBUF_SZ);

		// Save the WI in DDR flowring that Host posted.
		frc = txpost->frc_table + frc_id;
		haddr64 = frc->haddr64;
		haddr64.hi &= ~SI_PCIE_DMA_H32;
		haddr64.lo += (rd_idx * HWA_TXPOST_CWI64_BYTES);
		HADDR64_TO_U64(haddr64, haddr_u64);
		sbtopcie_cpy32((uintptr)&g_txpost_wi, haddr_u64,
			HWA_TXPOST_CWI64_WORDS, SBTOPCIE_DIR_H2D);

		// ASSERT STOP
		if (stop) {
			HWA_PRINT("\tfrc_id<0x%x> @ txlbuf<0x%p> rd_idx<0x%x>\n",
				frc_id, txlbuf, rd_idx);

			// Show HWA internal memory for gdb
			for (idx = 0; idx < 1024; idx++) {
				// Check "info:4 and flowid_override:12"
				if ((((idx+1)%8) == 0) && ((g_txpost_mem_local[idx] &
					0xFFFF0000) != 0)) {
					HWA_PRINT("g_txpost_mem_local[%d]: 0x%08x\n",
						idx, g_txpost_mem_local[idx]);
				}
			}
			// Show what HWA3A got.
			prhex("txlbuf", (uint8 *)&g_txlbuf, HWA_PP_LBUF_SZ);
			// Show what flowring in DDR is.
			prhex("txpost_wi", (uint8 *)&g_txpost_wi, HWA_TXPOST_CWI64_BYTES);

			HWA_ASSERT(0);
		}
	});
}

#ifdef WLCFP
/* Helper function to initialize CFP TX info structure.
 * Initializes CFP TX info fields from the flow ring:
 * - Checks if CFP is enabled for the flow ring
 * - Sets packet priority based on flow ring TID
 * - Assigns SCB flowid, ringid, and ring state
 */
static void
hwa_txpost_init_cfp_tx_info(flowring_t *flow_ring, uint16 ringid, uint16 ring_state,
	hwa_cfp_tx_info_t *hwa_cfp_tx_info)
{
	HWA_ASSERT(flow_ring);

	/* Check if CFP enabled for the flow ring */
	hwa_cfp_tx_info->cfp_capable = wlc_cfp_tx_enabled(FD_CFP_UNIT, flow_ring->scb_flowid,
		MSGBUF_TID(flow_ring), &(hwa_cfp_tx_info->expiry_time));

	/* Assign the priority based on flow ring tid */
	hwa_cfp_tx_info->pktlist_prio = MSGBUF_TID(flow_ring);

	/* Return CFP Flowid */
	hwa_cfp_tx_info->scb_flowid = flow_ring->scb_flowid;

	/* Set ringid and ring state */
	hwa_cfp_tx_info->ringid = ringid;
	hwa_cfp_tx_info->ring_state = ring_state;
}
#endif /* WLCFP */

#ifdef HWA_PKTPGR_PACKING_N_WI
#ifdef HWA_PKTPGR_PACKING_N_WI_SW
/**
 * hwa_txpost_sw_amsdu_txlfrag_fixup - SW AMSDU aggregation and packing into txlfrag
 *
 * This function aggregates multiple packets into a single AMSDU when HW packing
 * N-WI is not available (for HWA revision 136 and 137). Supports up to 16-in-1
 * aggregation using two txlfrags chained via PKTNEXT.
 *
 * @dev:           HWA device pointer
 * @txlbuf:        Head packet (first subframe)
 * @txlbuf_link_p: Pointer to linked list of candidate packets, updated on return
 * @ringid:        Flow ring ID for FRC table lookup
 *
 * @return: Number of extra packets aggregated (0 if no aggregation)
 *
 * Aggregation limits from FRC table:
 *   - max_msdu_num: Maximum number of subframes
 *   - max_msdu_len: Maximum total AMSDU length
 *
 * AMSDU subframe structure:
 *   - Each subframe needs: ETHER_HDR_LEN (14) + payload + LLC/SNAP (8 if needed)
 *   - Non-last subframes are padded to 4-byte boundary
 *   - pad = (uint)((-(int)sf_len) & 3)
 *
 * Address adjustment:
 *   Without BCM_TX_MAC_LLC_OFFLOAD:
 *     addr = original_addr - ETHER_HDR_LEN - DOT11_LLC_SNAP_HDR_LEN
 *   With BCM_TX_MAC_LLC_OFFLOAD:
 *     addr = original_addr - ETHER_HDR_LEN
 *
 * Fragment length:
 *   Without BCM_TX_MAC_LLC_OFFLOAD:
 *     frag_len includes LLC/SNAP, pad added for non-last subframes
 *   With BCM_TX_MAC_LLC_OFFLOAD:
 *     frag_len excludes LLC/SNAP (MAC HW inserts it), no pad in frag_len
 *     llcsnap_ins_flags indicates which frags need LLC/SNAP insertion
 *
 * Note: Head packet's PKTFRAGTOTLEN already includes DOT11_LLC_SNAP_HDR_LEN
 * when MAC_LLC_OFFLOAD_IS_TAGGED.
 */
static uint8
hwa_txpost_sw_amsdu_txlfrag_fixup(hwa_dev_t *dev, hwa_pp_lbuf_t *txlbuf,
	hwa_pp_lbuf_t **txlbuf_link_p, uint16 ringid,
	bool cfp_adjusted)
{
	osl_t *osh;
	hwa_txpost_t *txpost;
	hwa_txpost_frc_t *frc;
	uint32 frc_id;
	uint16 max_msdu_num;
	uint16 max_msdu_len;
	uint8 fi;
	uint8 pkt_cnt;
	uint32 totlen;
	uint32 frag_totlen;
	uint32 sf_len;
	uint32 pad;
	uint16 eth_type;
	hwa_pp_lbuf_t *txlfrag;
	hwa_pp_lbuf_t *next_pkt;
	hwa_pp_lbuf_t *free_head;
	hwa_pp_lbuf_t *free_tail;
	uint8 free_pkt_cnt;
#if defined(BCM_TX_MAC_LLC_OFFLOAD)
	uint8 llcsnap_ins_flags;
#endif

	/* Setup locals */
	osh = dev->osh;
	txpost = &dev->txpost;
	frc_id = HWA_TXPOST_FLOWRINGID_2_FRCID(ringid);
	frc = txpost->frc_table + frc_id;

	/* Get max_msdu_num and max_msdu_len from FRC table */
	max_msdu_num = frc->max_msdu_num;
	max_msdu_len = frc->max_msdu_len;

	/* If max_msdu_num <= 1, no aggregation possible */
	if (max_msdu_num <= 1) {
		return 0;
	}

	/* Initialize aggregation state */
	fi = LB_FRAG1 + 1;	/* Next frag slot to fill (LB_FRAG1 is head packet) */
	pkt_cnt = 1;		/* Count includes head packet */
	txlfrag = txlbuf;	/* Current txlfrag being filled */
	next_pkt = *txlbuf_link_p;
	free_head = NULL;
	free_tail = NULL;
	free_pkt_cnt = 0;

	/* First subframe length: PKTFRAGTOTLEN includes LLC/SNAP when tagged */
	sf_len = PKTFRAGTOTLEN(osh, txlfrag) + ETHER_HDR_LEN;
#if defined(BCM_TX_MAC_LLC_OFFLOAD)
	/* Set LLC/SNAP insertion flag for head packet if tagged */
	if (MAC_LLC_OFFLOAD_IS_TAGGED(WLPKTTAG(txlfrag))) {
		llcsnap_ins_flags = (1 << LB_FRAG1);
	} else {
		llcsnap_ins_flags = 0;
	}
#endif
	pad = (uint)((-(int)sf_len) & 3);	/* Pad needed if this is not last */
	totlen = sf_len;	/* Running total AMSDU length */
	frag_totlen = sf_len;	/* Running total for current txlfrag */
#if defined(BCM_DHDHDR)
	/* When CFP didn't adjust head's LB_FRAG1 (non-CFP path),
	 * PKTFRAGTOTLEN doesn't include LLC SNAP yet. Add 8 bytes
	 * to totlen only for correct AMSDU total length.
	 * Don't add to frag_totlen - wlc_hdr_proc() will adjust
	 * frag addr/len and PKTFRAGTOTLEN later.
	 */
	if (!cfp_adjusted) {
		totlen += DOT11_LLC_SNAP_HDR_LEN;
	}
#endif /* BCM_DHDHDR */

	/* Aggregation loop: try to add more packets as subframes */
	while (next_pkt != NULL && pkt_cnt < max_msdu_num) {
		/* Only aggregate packets with compatible ether types */
		eth_type = HTON16(HWAPKTTXPOSTETHTYPE(next_pkt));
		if (!((eth_type == ETHER_TYPE_IP) || (eth_type == ETHER_TYPE_IPV6) ||
			(eth_type == ETHER_TYPE_8021Q) || (eth_type == ETHER_TYPE_PPP_SES) ||
			(eth_type <= ETHER_TYPE_MIN))) {
			break;
		}

		/* Calculate subframe length: payload + ETHER_HDR + LLC/SNAP */
		sf_len = PKTFRAGLEN(osh, next_pkt, LB_FRAG1) +
			ETHER_HDR_LEN + DOT11_LLC_SNAP_HDR_LEN;
#if defined(BCM_TX_MAC_LLC_OFFLOAD)
		/* 802.3 LLC frames (eth_type <= ETHER_TYPE_MIN) already have LLC/SNAP */
		if (eth_type <= ETHER_TYPE_MIN) {
			sf_len -= DOT11_LLC_SNAP_HDR_LEN;
		}
#endif

		/* Check if adding this subframe would exceed max AMSDU length */
		if ((totlen + pad + sf_len) > max_msdu_len) {
			break;
		}

		/* Previous subframe is confirmed not last - add its padding */
		totlen += pad;
		frag_totlen += pad;

#if !defined(BCM_TX_MAC_LLC_OFFLOAD)
		/* Without LLC offload: include pad in previous subframe's frag length */
		PKTSETFRAGLEN(osh, txlfrag, fi - 1,
			PKTFRAGLEN(osh, txlfrag, fi - 1) + pad);
#endif

		/* Calculate pad for current subframe (in case it's not last) */
		pad = (uint)((-(int)sf_len) & 3);

		/* Set TXFRAG/HWAPKT before audit and free path;
		 * PKT macros may reference them (same as TxPost normal case).
		 */
		PKTCLRFLAGS(osh, next_pkt);
		PKTSETTXPFRAG(osh, next_pkt);
		PKTSETHWAPKT(osh, next_pkt);
#ifdef HWA_PKTPGR_DBM_AUDIT_ENABLED
		/* Alloc: first place for DDBM from HWA3a
		 * (covers both second txlfrag and consumed subframe).
		 */
		hwa_pktpgr_dbm_audit(dev, next_pkt, DBM_AUDIT_TX, DBM_AUDIT_2DBM, DBM_AUDIT_ALLOC);
#endif

#ifndef HWA_PKTPGR_SINGLE_TXLFRAG
		/* 16-in-1 support: switch to second txlfrag when first is full */
		if (fi == HWA_PP_PKT_FRAGINFO_MAX) {
			/* Finalize first txlfrag */
			PKTSETFRAGTOTNUM(osh, txlfrag, HWA_PP_PKT_FRAGINFO_MAX);
			PKTSETFRAGTOTLEN(osh, txlfrag, frag_totlen);
#if defined(BCM_TX_MAC_LLC_OFFLOAD)
			HWAPKTSETMACLLCINSFLAGS(txlfrag, llcsnap_ins_flags);
			llcsnap_ins_flags = 0;
#endif

			PKTSETHASMETADATA(osh, next_pkt);
			PKTSETFRAGFLOWRINGID(osh, next_pkt, ringid);
			/* Set TX buffer range for second txlfrag */
			PKTSETTXBUFRANGE(osh, next_pkt, PKTPPBUFFERP(next_pkt),
				HWA_PP_PKTDATABUF_TXFRAG_MAX_BYTES);
			/* Pull Ethernet header, second txlfrag doesn't need it */
			PKTPULL(osh, next_pkt, ETHER_HDR_LEN);
			/* Clear num_desc and llcsnap_ins_flags for second txlfrag */
			HWAPKTSETNDESC(next_pkt, 0);
			if (HWAREV_GE(dev->corerev, 136)) {
				HWAPKTSETMACLLCINSFLAGS(next_pkt, 0);
			}
			/* Chain next_pkt as second txlfrag via PKTNEXT */
			PKTSETNEXT(osh, txlfrag, next_pkt);
			txlfrag = next_pkt;

			/* Reset for new txlfrag - this packet becomes LB_FRAG1 */
			fi = LB_FRAG1;
			frag_totlen = sf_len;

			/* Set LB_FRAG1 address and length for second txlfrag */
#if defined(BCM_TX_MAC_LLC_OFFLOAD)
			/* With LLC offload: adjust addr by ETHER_HDR_LEN only */
			PKTSETFRAGDATA_LO(osh, txlfrag, LB_FRAG1,
				PKTFRAGDATA_LO(osh, txlfrag, LB_FRAG1) - ETHER_HDR_LEN);
			if (eth_type > ETHER_TYPE_MIN) {
				/* Ethernet II: frag_len excludes LLC/SNAP, set insertion flag */
				PKTSETFRAGLEN(osh, txlfrag, LB_FRAG1,
					sf_len - DOT11_LLC_SNAP_HDR_LEN);
				llcsnap_ins_flags = (1 << LB_FRAG1);
			} else {
				/* 802.3 LLC: frag_len = sf_len */
				PKTSETFRAGLEN(osh, txlfrag, LB_FRAG1, sf_len);
			}
#else
			/* Without LLC offload: adjust addr by ETHER_HDR_LEN + LLC/SNAP */
			PKTSETFRAGDATA_LO(osh, txlfrag, LB_FRAG1,
				PKTFRAGDATA_LO(osh, txlfrag, LB_FRAG1) -
				(ETHER_HDR_LEN + DOT11_LLC_SNAP_HDR_LEN));
			PKTSETFRAGLEN(osh, txlfrag, LB_FRAG1, sf_len);
#endif /* BCM_TX_MAC_LLC_OFFLOAD */

			/* Advance to next candidate packet */
			next_pkt = (hwa_pp_lbuf_t *)PKTLINK(next_pkt);
			PKTSETLINK(txlfrag, NULL);

			/* This packet is kept as txlfrag, not freed */
			pkt_cnt++;
			totlen += sf_len;
			fi++;
			continue;
		}
#endif /* !HWA_PKTPGR_SINGLE_TXLFRAG */

		/* Copy subframe's host_pktid to txlfrag's frag slot */
		PKTSETHOSTPKTID(txlfrag, fi, PKTFRAGPKTID(osh, next_pkt));

		/* Copy host address and set frag length */
		PKTSETFRAGDATA_HI(osh, txlfrag, fi,
			PKTFRAGDATA_HI(osh, next_pkt, LB_FRAG1));
#if defined(BCM_TX_MAC_LLC_OFFLOAD)
		/* With LLC offload: adjust addr by ETHER_HDR_LEN only,
		 * frag_len excludes LLC/SNAP (MAC HW inserts it and handles pad)
		 */
		PKTSETFRAGDATA_LO(osh, txlfrag, fi,
			PKTFRAGDATA_LO(osh, next_pkt, LB_FRAG1) - ETHER_HDR_LEN);
		if (eth_type > ETHER_TYPE_MIN) {
			/* Ethernet II: frag_len excludes LLC/SNAP, set insertion flag */
			PKTSETFRAGLEN(osh, txlfrag, fi, sf_len - DOT11_LLC_SNAP_HDR_LEN);
			llcsnap_ins_flags |= (1 << fi);
		} else {
			/* 802.3 LLC: frag_len = sf_len (no LLC/SNAP subtraction needed) */
			PKTSETFRAGLEN(osh, txlfrag, fi, sf_len);
		}
#else
		/* Without LLC offload: adjust addr by ETHER_HDR_LEN + LLC/SNAP,
		 * frag_len = sf_len (pad will be added later if not last)
		 */
		PKTSETFRAGDATA_LO(osh, txlfrag, fi,
			PKTFRAGDATA_LO(osh, next_pkt, LB_FRAG1) -
			(ETHER_HDR_LEN + DOT11_LLC_SNAP_HDR_LEN));
		PKTSETFRAGLEN(osh, txlfrag, fi, sf_len);
#endif /* BCM_TX_MAC_LLC_OFFLOAD */

		/* Queue consumed packet for freeing (via PKTLINK chain) */
		if (free_head == NULL) {
			free_head = next_pkt;
		} else {
			PKTSETLINK(free_tail, next_pkt);
		}
		free_tail = next_pkt;
		free_pkt_cnt++;

		/* Update running totals */
		totlen += sf_len;
		frag_totlen += sf_len;

		/* Advance to next candidate (save link before clearing) */
		next_pkt = (hwa_pp_lbuf_t *)PKTLINK(next_pkt);
		PKTSETLINK(free_tail, NULL);

		pkt_cnt++;
		fi++;
	}

	/* Finalize aggregation if we aggregated any packets */
	if (pkt_cnt > 1) {
		/* Adjust head packet's address: subtract ETHER_HDR_LEN
		 * (LLC/SNAP adjustment already done by caller for head packet)
		 */
		PKTSETFRAGDATA_LO(osh, txlbuf, LB_FRAG1,
			PKTFRAGDATA_LO(osh, txlbuf, LB_FRAG1) - ETHER_HDR_LEN);

		/* Adjust head packet's frag length: add ETHER_HDR_LEN
		 * (pad for first subframe was added in loop when second subframe added)
		 */
		PKTSETFRAGLEN(osh, txlbuf, LB_FRAG1,
			PKTFRAGLEN(osh, txlbuf, LB_FRAG1) + ETHER_HDR_LEN);

		/* Mark as HWA pack N-WI and set total WI (packet) count */
		PKTSETHWAPACKNWI(osh, txlbuf);
		PKTSETWICNT(osh, txlbuf, pkt_cnt);

		/* Set frag count on last txlfrag (may be same as txlbuf or second) */
		PKTSETFRAGTOTNUM(osh, txlfrag, fi);

		/* Set total frag length on last txlfrag */
		PKTSETFRAGTOTLEN(osh, txlfrag, frag_totlen);

#if defined(BCM_TX_MAC_LLC_OFFLOAD)
		/* Set LLC/SNAP insertion flags on last txlfrag */
		HWAPKTSETMACLLCINSFLAGS(txlfrag, llcsnap_ins_flags);
#endif

		/* Set AMSDU total length (sum of all frag_totlen) */
		HWAPKTSETAMSDUTLEN(txlbuf, totlen);

		/* Update caller's link pointer to skip aggregated packets */
		*txlbuf_link_p = next_pkt;

		/* Free consumed packets (those merged into head packet's frag slots) */
		if (free_pkt_cnt) {
			hwa_pktpgr_free_tx_and_update_hbm_credit(dev, free_head, free_tail,
				free_pkt_cnt);
		}

		/* Return count of extra packets aggregated (excludes head) */
		return (pkt_cnt - 1);
	}

	/* No aggregation occurred */
	return 0;
}

#else /* !HWA_PKTPGR_PACKING_N_WI_SW */

#ifndef HWA_PKTPGR_SINGLE_TXLFRAG
/* HWA_TXPOST_HAS_2ND_TXLFRAG - determine whether a second txlfrag should be linked.
 *
 * Rev >= 140 (6718B0/6719C0+): HW writes continue_agg on the first txlfrag to
 *   signal that a second txlfrag is present.  Use that bit as the primary trigger
 *   and assert that the second txlfrag exists and carries the matching lfrags_ind.
 * Rev < 140: continue_agg is not written by HW; fall back to checking the second
 *   txlfrag's lfrags_ind flag directly (existence and tag guaranteed by the check).
 */
#if HWACONF_GE(140)
#define HWA_TXPOST_HAS_2ND_TXLFRAG(osh, fst, sec) \
	({ \
		int _has = PKTHWAPACKNWI1STLFRAG(osh, fst); \
		if (_has) { \
			HWA_ASSERT(!PKTHWAPACKNWI2NDLFRAG(osh, fst)); \
			HWA_ASSERT((sec) != NULL); \
			HWA_ASSERT(PKTHWAPACKNWI2NDLFRAG(osh, sec)); \
		} \
		_has; \
	})
#else /* !HWACONF_GE(140) */
#define HWA_TXPOST_HAS_2ND_TXLFRAG(osh, fst, sec) \
	(((sec) != NULL) && PKTHWAPACKNWI2NDLFRAG(osh, sec))
#endif /* HWACONF_GE(140) */

/**
 * hwa_txpost_link_second_txlfrag - Link second txlfrag for 16-in-1 HW aggregation
 *
 * Sets up flags, flowring ID, and links via PKTNEXT.
 * Updates WICNT on first txlfrag to include second's frag count.
 * Note: fragtotlen will be calculated later in hwa_txpost_hw_amsdu_txlfrag_fixup().
 *
 * @dev:           HWA device pointer
 * @txlbuf:        First txlfrag (head)
 * @txlbuf_link_p: Pointer to linked list of candidate packets, updated on return
 * @ringid:        Flow ring ID
 *
 * Returns: 1 if second txlfrag was linked (pkt_index should advance), 0 otherwise
 */
static INLINE uint8
hwa_txpost_link_second_txlfrag(hwa_dev_t *dev, hwa_pp_lbuf_t *txlbuf,
	hwa_pp_lbuf_t **txlbuf_link_p, uint16 ringid)
{
	osl_t *osh = dev->osh;
	hwa_pp_lbuf_t *sec_txlbuf = *txlbuf_link_p;

	if (HWA_TXPOST_HAS_2ND_TXLFRAG(osh, txlbuf, sec_txlbuf)) {
		/* Save next link and update caller's link pointer */
		*txlbuf_link_p = (hwa_pp_lbuf_t *)PKTLINK(sec_txlbuf);

		PKTCLRFLAGS(osh, sec_txlbuf);
		PKTSETTXPFRAG(osh, sec_txlbuf);
		PKTSETHWAPKT(osh, sec_txlbuf);
		PKTSETFRAGFLOWRINGID(osh, sec_txlbuf, ringid);
		PKTSETLINK(sec_txlbuf, NULL);

#ifdef HWA_PKTPGR_DBM_AUDIT_ENABLED
		hwa_pktpgr_dbm_audit(dev, sec_txlbuf, DBM_AUDIT_TX, DBM_AUDIT_2DBM,
			DBM_AUDIT_ALLOC);
#endif

		PKTSETHASMETADATA(osh, sec_txlbuf);
		/* Set TX buffer range for second txlfrag */
		PKTSETTXBUFRANGE(osh, sec_txlbuf, PKTPPBUFFERP(sec_txlbuf),
			HWA_PP_PKTDATABUF_TXFRAG_MAX_BYTES);
		/* Pull Ethernet header, second txlfrag doesn't need it */
		PKTPULL(osh, sec_txlbuf, ETHER_HDR_LEN);

		/* Initialize llcsnap_ins_flags and num_desc to 0 */
		HWAPKTSETMACLLCINSFLAGS(sec_txlbuf, 0);
		HWAPKTSETNDESC(sec_txlbuf, 0);

#if defined(BCM_DHDHDR) && !defined(HWA_PKTPGR_AMSDU_TOTLEN_HW)
		/* With BCM_DHDHDR, LLC SNAP (8 bytes) is inserted by host in DDR.
		 * Adjust host address & length for first frag of second txlfrag.
		 * Other frags (fi > LB_FRAG1) will be adjusted in fixup function.
		 */
		PKTFRAGPUSH(osh, sec_txlbuf, LB_FRAG1, DOT11_LLC_SNAP_HDR_LEN);
#endif /* BCM_DHDHDR && !HWA_PKTPGR_AMSDU_TOTLEN_HW */

		/* Update WICNT on first txlfrag to include second's frag count */
		PKTSETWICNT(osh, txlbuf, PKTWICNT(osh, txlbuf) +
			PKTFRAGTOTNUM(osh, sec_txlbuf));

		/* Link second txlfrag via PKTNEXT */
		PKTSETNEXT(osh, txlbuf, sec_txlbuf);

		/* Return 1 to indicate second txlfrag was linked (advance pkt_index) */
		return 1;
	}
	return 0;
}
#endif /* !HWA_PKTPGR_SINGLE_TXLFRAG */

#if defined(BCM_TX_MAC_LLC_OFFLOAD)
/* Check if LLC/SNAP offload is needed for a frag based on EtherType
 * Returns TRUE if LLC/SNAP offload is needed (Ethernet II frame, not 802.1X)
 */
#ifdef HWA_PKTPGR_LLCSNAP_PERFRAG
#define HWA_LLCSNAP_OFFLOAD_NEEDED(etype_ptr, fi) \
({ \
	uint16 _etype = HTON16(*((etype_ptr) + (fi))); \
	((_etype > ETHER_MAX_DATA) && (_etype != ETHER_TYPE_802_1X)); \
})
#else
#define HWA_LLCSNAP_OFFLOAD_NEEDED(etype_ptr, fi)	(TRUE)
#endif /* HWA_PKTPGR_LLCSNAP_PERFRAG */
#endif /* BCM_TX_MAC_LLC_OFFLOAD */

#ifdef HWA_PKTPGR_AMSDU_TOTLEN_HW
/**
 * hwa_txpost_hw_amsdu_txlfrag_fixup - Fixup AMSDU in TxLfrag when HW calculates total length
 *
 * When HW handles AMSDU total length calculation and frag length/address adjustment,
 * SW only needs to set the llcsnap_ins_flags based on EtherType per frag (if enabled).
 * HW already adjusted frag length and address to include ETHER_HDR_LEN and
 * DOT11_LLC_SNAP_HDR_LEN (for BCM_DHDHDR).
 *
 * @dev:           HWA device pointer
 * @txlfrag:       Head packet (may have second txlfrag linked via PKTNEXT for 16-in-1)
 * @cfp_adjusted:  TRUE if caller already did PKTFRAGPUSH for LLC SNAP on
 *                 head's LB_FRAG1 (CFP path). FALSE for legacy path where
 *                 wlc_hdr_proc() will adjust frag addr/len later.
 *
 * Note: This function sets PKTHWAPACKNWI flag but does NOT set WLF_AMSDU flag
 * or update statistics. The caller (wlc_ampdu.c/wlc_amsdu.c) should handle those.
 */
static void
hwa_txpost_hw_amsdu_txlfrag_fixup(hwa_dev_t *dev, void *txlfrag,
	bool cfp_adjusted)
{
	osl_t *osh;
	uint8 frag_num;
	uint32 totlen;
	void *pkt;
	uint8 fi;
#if defined(BCM_TX_MAC_LLC_OFFLOAD)
	uint8 llcsnap_ins_flags;
	bool pkt_next;
#endif
	uint32 exp_fragtotlen;
	uint32 subframe_len;

	HWA_FTRACE(HWA3a);

	osh = dev->osh;
	totlen = 0;

	/* AMSDU could use PKTNEXT to link MSDUs (16-in-1) */
	FOREACH_PP_PKT(osh, pkt, txlfrag) {
		frag_num = PKTFRAGTOTNUM(osh, pkt);

		/* Set fragtotlen from HW calculated AMSDU total length per TxLfrag */
		PKTSETFRAGTOTLEN(osh, pkt, HWAPKTAMSDUTLEN(pkt));

#if defined(BCM_TX_MAC_LLC_OFFLOAD)
		llcsnap_ins_flags = 0;
#ifndef HWA_PKTPGR_SINGLE_TXLFRAG
		pkt_next = (PKTNEXT(osh, pkt) != NULL);
#else
		pkt_next = FALSE;
#endif
		for (fi = LB_FRAG1; fi < frag_num; fi++) {
			/* Check LLC/SNAP offload per frag based on EtherType */
			if (HWA_LLCSNAP_OFFLOAD_NEEDED(&HWAPKTTXPOSTETHTYPE(pkt), fi)) {
				llcsnap_ins_flags |= (1 << fi);
			} else {
				/* When LLC/SNAP offload is NOT needed (e.g., 802.1X),
				 * HW calculated fragtotlen assuming LLC/SNAP offload
				 * for all frags. Subtract LLC/SNAP len since MAC HW
				 * won't add it for this frag.
				 */
				PKTSETFRAGTOTLEN(osh, pkt,
					PKTFRAGTOTLEN(osh, pkt) - DOT11_LLC_SNAP_HDR_LEN);

				/* For non-last frag without LLC/SNAP offload,
				 * MAC HW won't add padding. Round up fraglen to
				 * 4-byte alignment. totlen already includes pad.
				 */
				if (pkt_next || (fi < (frag_num - 1))) {
					PKTSETFRAGLEN(osh, pkt, fi,
						ROUNDUP(PKTFRAGLEN(osh, pkt, fi), 4));
				}
			}
		}
		HWAPKTSETMACLLCINSFLAGS(pkt, llcsnap_ins_flags);
#endif /* BCM_TX_MAC_LLC_OFFLOAD */

		/* Audit fragtotlen against an SW expectation: sum per-subframe lengths.
		 * With BCM_TX_MAC_LLC_OFFLOAD, include DOT11_LLC_SNAP_HDR_LEN and 4-byte
		 * alignment per llcsnap_ins_flags (after the adjustment loop above).
		 * MAC HW consumes this total on the LLC/SNAP offload path; it must match
		 * the actual subframe layout or AMSDU length can be mis-reported.
		 *
		 * If HW-reported PKTFRAGTOTLEN differs, use the recomputed value. This
		 * is defensive (regressions, corner cases, or unexpected HW divergence).
		 * BCM_TX_MAC_LLC_OFFLOAD and BCM_DHDHDR are mutually exclusive; on
		 * BCM_DHDHDR paths HWA adjusts per-frag length/address and fragtotlen
		 * is not consumed by MAC HW the same way.
		 *
		 * Note: HWA formerly could report an incorrect middle-Txlfrag fragtotlen
		 * when AMSDU subframes were split across multiple Txlfrags; that HW issue
		 * is fixed. This audit remains to validate HW length against SW expectation
		 * if an unexpected mismatch appears.
		 */
		exp_fragtotlen = 0;
		for (fi = LB_FRAG1; fi < frag_num; fi++) {
			subframe_len = PKTFRAGLEN(osh, pkt, fi);
#if defined(BCM_TX_MAC_LLC_OFFLOAD)
			if (llcsnap_ins_flags & (1 << fi)) {
				subframe_len += DOT11_LLC_SNAP_HDR_LEN;
				/* Non-last LLC/SNAP subframes need 4-byte padding; the
				 * first loop already rounds up non-LLC/SNAP fraglens.
				 */
				if (pkt_next || (fi < (frag_num - 1))) {
					subframe_len = ROUNDUP(subframe_len, 4);
				}
			}
#endif
			exp_fragtotlen += subframe_len;
		}

		if (exp_fragtotlen != PKTFRAGTOTLEN(osh, pkt)) {
			HWA_INFO(("%s: fragtotlen audit mismatch: pktid<0x%x> frag_num<%u>"
				" hw_amsdu_tlen<%u> fragtotlen<%u> -> exp_fragtotlen<%u>\n",
				__FUNCTION__, PKTFRAGPKTID(osh, pkt), frag_num,
				HWAPKTAMSDUTLEN(pkt), PKTFRAGTOTLEN(osh, pkt),
				exp_fragtotlen));
			PKTSETFRAGTOTLEN(osh, pkt, exp_fragtotlen);
		}

		totlen += PKTFRAGTOTLEN(osh, pkt);

		/* Mark stop index */
		if (frag_num != HWA_PP_PKT_FRAGINFO_MAX) {
			PKTSETHOSTPKTID(pkt, frag_num, 0);
		}
	}

	HWAPKTSETAMSDUTLEN(txlfrag, totlen);

	/* Mark as HWA pack N-WI */
	PKTSETHWAPACKNWI(osh, txlfrag);

	HWA_PKT_DUMP_EXPR(hwa_txpost_dump_pkt(txlfrag, NULL,
		"--hw_amsdu_txlfrag_fixup--", 0, FALSE));
}

#else /* !HWA_PKTPGR_AMSDU_TOTLEN_HW */

/**
 * hwa_txpost_hw_amsdu_txlfrag_fixup - Fixup AMSDU in TxLfrag for HW N-WI packing
 *
 * This function handles address/length adjustments for AMSDU subframes when HW
 * packing N-WI is enabled. It adjusts fragment addresses by ETHER_HDR_LEN and
 * LLC_SNAP, calculates padding for non-last subframes, and sets total length.
 *
 * @dev:           HWA device pointer
 * @txlfrag:       Head packet (may have second txlfrag linked via PKTNEXT for 16-in-1)
 * @cfp_adjusted:  TRUE if caller already did PKTFRAGPUSH for LLC SNAP on
 *                 head's LB_FRAG1 (CFP path). FALSE for legacy path where
 *                 wlc_hdr_proc() will adjust frag addr/len later.
 *
 * Note: This function sets PKTHWAPACKNWI flag but does NOT set WLF_AMSDU flag
 * or update statistics. The caller (wlc_ampdu.c/wlc_amsdu.c) should handle those.
 */
static void
hwa_txpost_hw_amsdu_txlfrag_fixup(hwa_dev_t *dev, void *txlfrag,
	bool cfp_adjusted)
{
	osl_t *osh;
	uint8 fi;
	uint8 frag_num;
	uint32 pad;
	uint32 totlen;
	void *pkt;
#if defined(BCM_TX_MAC_LLC_OFFLOAD)
	uint8 llcsnap_ins_flags;
#endif
	bool pkt_next;

	HWA_FTRACE(HWA3a);

	osh = dev->osh;
	pad = 0;
	totlen = 0;

#if defined(BCM_DHDHDR)
	/* When CFP didn't adjust head's LB_FRAG1 (non-CFP path),
	 * PKTFRAGLEN doesn't include LLC SNAP yet, so totlen will be
	 * short by 8 bytes. Add it upfront for correct AMSDU total.
	 * wlc_hdr_proc() will adjust frag addr/len later.
	 */
	if (!cfp_adjusted) {
		totlen += DOT11_LLC_SNAP_HDR_LEN;
	}
#endif /* BCM_DHDHDR */

	/* AMSDU could use PKTNEXT to link MSDUs (16-in-1) */
	FOREACH_PP_PKT(osh, pkt, txlfrag) {
		frag_num = PKTFRAGTOTNUM(osh, pkt);

#if defined(BCM_TX_MAC_LLC_OFFLOAD)
		llcsnap_ins_flags = 0;
#endif
#ifndef HWA_PKTPGR_SINGLE_TXLFRAG
		if (PKTNEXT(osh, pkt)) {
			pkt_next = TRUE;
			HWA_ASSERT(frag_num == HWA_PP_PKT_FRAGINFO_MAX);
		} else
#endif /* !HWA_PKTPGR_SINGLE_TXLFRAG */
		{
			pkt_next = FALSE;
		}

		/* Reset the fragtotlen to 0 for the later calculation. */
		PKTSETFRAGTOTLEN(osh, pkt, 0);

		for (fi = LB_FRAG1; fi < frag_num; fi++) {
#if defined(BCM_DHDHDR)
			/* LB_FRAG1 of head pkt was adjusted by CFP PKTFRAGPUSH
			 * or will be adjusted later in wlc_hdr_proc() for legacy.
			 * LB_FRAG1 of second txlfrag was adjusted in
			 * hwa_txpost_link_second_txlfrag().
			 * Only adjust fi > LB_FRAG1 here.
			 */
			if (fi > LB_FRAG1) {
				PKTFRAGPUSH(osh, pkt, fi, DOT11_LLC_SNAP_HDR_LEN);
			}
#endif /* BCM_DHDHDR */

			PKTFRAGPUSH(osh, pkt, fi, ETHER_HDR_LEN);

#if defined(BCM_TX_MAC_LLC_OFFLOAD)
			/* Check LLC/SNAP offload per frag based on EtherType */
			if (HWA_LLCSNAP_OFFLOAD_NEEDED(&HWAPKTTXPOSTETHTYPE(pkt), fi)) {
				llcsnap_ins_flags |= (1 << fi);
				/* fragtotlen includes llcsnap len added by MAC HW */
				PKTSETFRAGTOTLEN(osh, pkt,
					PKTFRAGTOTLEN(osh, pkt) + PKTFRAGLEN(osh, pkt, fi) +
					DOT11_LLC_SNAP_HDR_LEN);
				totlen += (PKTFRAGLEN(osh, pkt, fi) + DOT11_LLC_SNAP_HDR_LEN);
			} else
#endif /* BCM_TX_MAC_LLC_OFFLOAD */
			{
				PKTSETFRAGTOTLEN(osh, pkt,
					PKTFRAGTOTLEN(osh, pkt) + PKTFRAGLEN(osh, pkt, fi));
				totlen += PKTFRAGLEN(osh, pkt, fi);
			}

			if (pkt_next || (fi < (frag_num - 1))) {
				/* Padding of A-MSDU sub-frame to 4 bytes for non-last frame */
				pad = (uint)((-(int)totlen) & 3);
				if (pad) {
#if defined(BCM_TX_MAC_LLC_OFFLOAD)
					/* When LLC/SNAP offload is needed, MAC HW adds padding */
					if (!(llcsnap_ins_flags & (1 << fi)))
#endif
					{
						/* Add pad manually */
						PKTSETFRAGLEN(osh, pkt, fi,
							PKTFRAGLEN(osh, pkt, fi) + pad);
					}
					PKTSETFRAGTOTLEN(osh, pkt,
						PKTFRAGTOTLEN(osh, pkt) + pad);
					totlen += pad;
				}
			}
		}

#if defined(BCM_TX_MAC_LLC_OFFLOAD)
		HWAPKTSETMACLLCINSFLAGS(pkt, llcsnap_ins_flags);
#endif /* BCM_TX_MAC_LLC_OFFLOAD */

		/* Mark stop index */
		if (frag_num != HWA_PP_PKT_FRAGINFO_MAX) {
			PKTSETHOSTPKTID(pkt, frag_num, 0);
		}
	}

	HWAPKTSETAMSDUTLEN(txlfrag, totlen);

	/* Mark as HWA pack N-WI */
	PKTSETHWAPACKNWI(osh, txlfrag);

	HWA_PKT_DUMP_EXPR(hwa_txpost_dump_pkt(txlfrag, NULL,
		"--hw_amsdu_txlfrag_fixup--", 0, FALSE));
}
#endif /* !HWA_PKTPGR_AMSDU_TOTLEN_HW */
#endif /* !HWA_PKTPGR_PACKING_N_WI_SW */
#endif /* HWA_PKTPGR_PACKING_N_WI */

#ifdef HWA_TXPOST_CORRUPTED_WAR
/* Fixup function for corrupted packets
 * This function fixes up corrupted packet fields to avoid assertions
 * in the normal processing path. The packet will be dropped later
 * via HWA_PKTC_TYPE_FLOW_MISMATCH path due to TXCORRUPTED flag.
 * Fields fixed:
 * 1. data pointer - set to valid data buffer address
 * 2. next pointer - terminate to NULL
 * 3. len - set to minimum valid length (ETHER_HDR_LEN)
 * 4. frag_num - set to 1
 * 5. frag host hi/lo address - if invalid, set hi to SI_PCIE_DMA_H32 and pktid to 0
 * 6. flowring_id - set from txpost state
 * 7. txcorrupted flag - set to mark packet for drop
 */
static void
hwa_txpost_corrupted_pkt_fixup(hwa_dev_t *dev, hwa_pp_lbuf_t *txlbuf,
	uint16 flowring_id)
{
	HWA_ERROR(("Corrupted pkt: frag_num<%u> data<%p> len<%u> "
		"pktid<0x%x> next<%p>\n",
		PKTFRAGTOTNUM(dev->osh, txlbuf),
		PKTDATA(dev->osh, txlbuf),
		PKTLEN(dev->osh, txlbuf),
		PKTFRAGPKTID(dev->osh, txlbuf),
		PKTNEXT(dev->osh, txlbuf)));

	/* Fix data pointer if NULL */
	if (PKTDATA(dev->osh, txlbuf) == NULL) {
		txlbuf->context.control.data = txlbuf->data_buffer +
			HWA_TXPOST_DATA_OFFSET_BYTES;
	}

	/* Terminate next pointer */
	if (PKTNEXT(dev->osh, txlbuf) != NULL) {
		PKTSETNEXT(dev->osh, txlbuf, NULL);
	}

	/* Fix len if zero */
	if (PKTLEN(dev->osh, txlbuf) == 0) {
		PKTSETLEN(dev->osh, txlbuf, ETHER_HDR_LEN);
	}

	/* Fix frag_num if zero */
	if (PKTFRAGTOTNUM(dev->osh, txlbuf) == 0) {
		PKTSETFRAGTOTNUM(dev->osh, txlbuf, 1);
	}

	/* Fix frag host address and pktid if invalid */
	if ((PKTFRAGDATA_HI(dev->osh, txlbuf, LB_FRAG1) == 0) ||
	    (PKTFRAGDATA_LO(dev->osh, txlbuf, LB_FRAG1) == 0)) {
		PKTSETFRAGDATA_HI(dev->osh, txlbuf, 1, SI_PCIE_DMA_H32);
		PKTSETFRAGPKTID(dev->osh, txlbuf, 0);
	}

	/* Set flowring_id */
	PKTSETFRAGFLOWRINGID(dev->osh, txlbuf, flowring_id);

	/* Mark packet as corrupted for drop */
	PKTSETTXCORRUPTED(dev->osh, txlbuf);
}
#endif /* HWA_TXPOST_CORRUPTED_WAR */

/* Merged/optimized packet processing function
 * This function combines the packet loop from hwa_txpost_pagein_rsp and
 * pciedev_hwa_txpost_pkt2native to eliminate redundant packet traversal.
 * It does:
 * 1. Packet flag initialization (from hwa_txpost_pagein_rsp loop)
 * 2. Native conversion (from pciedev_hwa_txpost_pkt2native loop)
 * 3. Ethernet type checking and chain building
 * 4. Send packets upstream via hwa_txpost_wl_sendup
 */
static void
hwa_txpost_pkt_process_and_sendup(hwa_dev_t *dev, hwa_pp_lbuf_t *pktlist_head,
	hwa_pp_lbuf_t *pktlist_tail, uint32 pkt_count, uint32 wi_count,
	uint16 ringid, uint8 sqs_client)
{
	osl_t *osh;
	flowring_t *flow_ring;
	uint16 ring_state;
	uint16 eth_type;
#ifdef WLTAF
	bool sqs_unsched;
	BCM_REFERENCE(sqs_unsched);
#endif
	bool read_ptr_upd = TRUE;
	hwa_cfp_tx_info_t hwa_cfp_tx_info = {0};

	/* Packet processing variables */
	uint32 pkt_index;
	hwa_pp_lbuf_t *txlbuf, *txlbuf_link;
	bool unicast, tid_ac_matched;
	hwa_pktc_type_t pktc_type, pktc_type_prev;
	void *pktc_head, *pktc_tail;
	uint32 pktc_cnt;
	uint16 num_chains;
	uchar *da;
	uint32 wi_cnt;  /* Always track work item count for cleaner code */
	uint32 total_wi_cnt;  /* Total work items processed for validation */
#ifdef HWA_PKTPGR_AMSDU_TOTLEN_HW
	bool sw_frag_adjust;
#endif

	HWA_FTRACE(HWA3a);

	/* Setup locals */
	osh = dev->osh;
	txlbuf = pktlist_head;
	pktc_head = NULL;
	pktc_tail = NULL;
	pktc_cnt = 0;
	pktc_type_prev = HWA_PKTC_TYPE_UNICAST;
	num_chains = 0;
	wi_cnt = 0;
	total_wi_cnt = 0;
#ifdef HWA_PKTPGR_AMSDU_TOTLEN_HW
	sw_frag_adjust = HWA_FRC_SW_FRAG_ADJUST(dev, ringid, wi_count);
#endif

	/* Mark the flow as txpost sendup active.
	 * Used to block any more new V2R fetch while in the middle of sendup.
	 */
	pciedev_txpost_sendup_block(dev->pciedev, TRUE);

	/* Get flowring - single access instead of in loop */
	flow_ring = pciedev_hwa_get_flowring(dev->pciedev, ringid);

	/* Update flowring counters */
	flow_ring->pktinflight += wi_count;

#ifdef WLSPP
	/* Decrement inflight DBM counter */
	wlc_spp_sched_ctr_decr(dev->pciedev->wlc_ctx, sqs_client,
		SPP_CTR_INFLIGHT, wi_count);

	/* Increment active DBM counter */
	wlc_spp_sched_ctr_incr(dev->pciedev->wlc_ctx, SPP_SCHED_SRC_TXP_LOCAL,
		SPP_CTR_ACTIVE, pkt_count);
#endif /* WLSPP */

	/* Get ring state and setup CFP info */
	ring_state = pciedev_flowring_state_get(dev->pciedev, ringid);
#ifdef WLTAF
	sqs_unsched = SQS_CLIENT_IS_UNSCHED(sqs_client);
#endif /* WLTAF */

#ifdef WLCFP
	/* Initialize CFP TX info for the flow ring
	 * We check eth_type for each packet individually in the loop below
	 */
	hwa_txpost_init_cfp_tx_info(flow_ring, ringid, ring_state, &hwa_cfp_tx_info);
#endif /* WLCFP */

	if (ring_state == FLOW_RING_STATE_SUPPRESS_PEND) {
		read_ptr_upd = FALSE;
	}

#ifdef WLTAF_DELEGATE
	if (!sqs_unsched) {
		wlc_sqs_taf_instance_set(dev->wlc, sqs_client);
	}
#endif

	/* Decrement SQS V2R counters */
	pciedev_sqs_v2r_dequeue(dev->pciedev, ringid, wi_count, FALSE, sqs_client);

	/* Process each packet in the list */
	for (pkt_index = 1; pkt_index <= pkt_count; ++pkt_index) {
		// Clear and set TXFRAG and HWAPKT at first place
		// PKT macros may reference it.
		PKTCLRFLAGS(osh, txlbuf);
		PKTSETTXPFRAG(osh, txlbuf);
		PKTSETHWAPKT(osh, txlbuf);

		/* When flowring override in work item is not 0, HWA3a use the value to set
		 * flow id in the page-in response. Driver always sets the correct flow id here
		 * for safety.
		 */
		PKTSETFRAGFLOWRINGID(osh, txlbuf, ringid);

#ifdef HWA_PKTPGR_DBM_AUDIT_ENABLED
		// Alloc: TxPost normal case.
		hwa_pktpgr_dbm_audit(dev, txlbuf, DBM_AUDIT_TX, DBM_AUDIT_2DBM, DBM_AUDIT_ALLOC);
#endif

		// Validate packet list tail pointer
		if (pkt_index == pkt_count) {
			HWA_ASSERT(txlbuf == pktlist_tail);
		}

		// Validate packet data offset
		HWA_ASSERT(txlbuf->context.control.data == (txlbuf->data_buffer +
			HWA_TXPOST_DATA_OFFSET_BYTES));

		HWA_PKT_DUMP_EXPR(hwa_txpost_dump_pkt(txlbuf, NULL,
			"PAGEIN_RSP", pkt_index, TRUE));

		// Get the link of the current packet
		txlbuf_link = (hwa_pp_lbuf_t *)PKTLINK(txlbuf);

		/* 32B:control	Lbuf Control Header */
		// 2B:pkt_mapid	HW: slot index in HostPktPool
		// 2B:flowid		SW: CFP flowid. (will set it later)
		// 4B:next		HW: frame(MPDU) fragment list, should be NULL
		HWA_ASSERT(PKTNEXT(osh, txlbuf) == NULL);

		// 4B:link		HW: frame(MPDU) list.  SW need to terminate it here.
		PKTSETLINK(txlbuf, NULL);

		// 4B:flags		SW: lbuf flags.
		// Metadata is handled, doesn't matter if the host has given buffer or not
		PKTSETHASMETADATA(osh, txlbuf);
		// 4B:data		HW: start of data
		// SW doesn't need to do copy.
		HWA_ASSERT(PKTDATA(osh, txlbuf) != NULL);
		// Set head and end of the data buffer.
		PKTSETTXBUFRANGE(osh, txlbuf, PKTPPBUFFERP(txlbuf),
			HWA_PP_PKTDATABUF_TXFRAG_MAX_BYTES);
		// Clear poolid to make sure HDBM doesn't has garbage value remain.
		PKTSETPOOL_TX(osh, txlbuf, FALSE, NULL);
		// 2B:len		HW: length of data buffer
		HWA_ASSERT(PKTLEN(osh, txlbuf) > 0);
		// 1B:ifid		SW: interface
		// 1B:prio		SW: packet prio
		PKTSETPRIO(txlbuf, HWAPKTPRIO(txlbuf));
		// 4B:misc[2]	SW: RX and TxStatus path
		// Clear num_desc, we will fix it up later at first pkt of mpdu.
		HWAPKTSETNDESC(txlbuf, 0);

		/* 64B:fraginfo	Lbuf Host Fragment Info */
		// 1B:frag_num;	SW: total number of fragments, used by TX path.
		// Validate fragment number
#ifdef HWA_PKTPGR_PACKING_N_WI
		HWA_ASSERT((PKTFRAGTOTNUM(osh, txlbuf) >= 1) &&
			(PKTFRAGTOTNUM(osh, txlbuf) <= HWA_PP_PKT_FRAGINFO_MAX));
#else
		HWA_ASSERT(PKTFRAGTOTNUM(osh, txlbuf) == 1);
#endif
		// 1B:flags;		SW: lbuf flags extension
		PKTCLRFLAGSEXT(osh, txlbuf);

		eth_type = HTON16(HWAPKTTXPOSTETHTYPE(txlbuf));

		// Clear llcsnap offload bits for HWA rev >= 136
		if (HWAREV_GE(dev->corerev, 136)) {
			HWAPKTSETMACLLCINSFLAGS(txlbuf, 0);
		}

#if defined(BCM_TX_MAC_LLC_OFFLOAD)
		// Ether Type audit
		if ((eth_type > ETHER_MAX_DATA) && (eth_type != ETHER_TYPE_802_1X)) {
			MAC_LLC_OFFLOAD_SET_TAG(WLPKTTAG(txlbuf));
		} else {
			MAC_LLC_OFFLOAD_UNSET_TAG(WLPKTTAG(txlbuf));
		}
#endif /* BCM_TX_MAC_LLC_OFFLOAD */

		if (PKTISTXCORRUPTED(osh, txlbuf) ||
			(PKTFRAGPKTID(osh, txlbuf) == HWA_HOST_PKTID_NULL)) {
			/* Packet with Incorrect pkt_mapid or invalid host_pktid */
			unicast = TRUE;
			tid_ac_matched = FALSE;
			pktc_type = HWA_PKTC_TYPE_FLOW_MISMATCH;
		} else if ((eth_type == ETHER_TYPE_IP) || (eth_type == ETHER_TYPE_IPV6) ||
			(eth_type == ETHER_TYPE_8021Q) || (eth_type == ETHER_TYPE_PPP_SES) ||
			(eth_type <= ETHER_TYPE_MIN)) {
			/* For LFRAG packets, we have only the ethernet header. IP header + Payload
			* is sitting in the host. So, don't bother to look into the IP Prot field
			* There could be vlan configured on wds interface. Allow those packets
			* to be chained
			*/
			da = (uchar *)PKTDATA(osh, txlbuf);
			if (!FLOWRING_HAS_4ADDR(MSGBUF_FLOW_TYPE(flow_ring)) &&
				(ETHER_ISNULLDEST(da) || ETHER_ISMULTI(da))) {
				unicast = FALSE;
				tid_ac_matched = FALSE;
				pktc_type = HWA_PKTC_TYPE_BCMC;
			} else {
				unicast = TRUE;
				if (pciedev_flow_mismatch(dev->pciedev, flow_ring, da)) {
					/* Stale flowring packets */
					tid_ac_matched = FALSE;
					pktc_type = HWA_PKTC_TYPE_FLOW_MISMATCH;
				} else if (PKTPRIO(txlbuf) == hwa_cfp_tx_info.pktlist_prio) {
					/* Is prio same as flow ring? */
					tid_ac_matched = TRUE;
					pktc_type = HWA_PKTC_TYPE_UNICAST;
				} else {
					tid_ac_matched = FALSE;
					pktc_type = HWA_PKTC_TYPE_UNICAST_LEGACY;
				}
			}
		} else {
			/* non-IP packets including EAPOL, ARP, etc.
			 * The packet chain will be handled in wl_send().
			 */
			unicast = FALSE;
			tid_ac_matched = FALSE;
			pktc_type = HWA_PKTC_TYPE_UNICAST_LEGACY;
		}

		/* Send accumulated chain if packet type changed */
		if ((pktc_type != pktc_type_prev) && (pktc_tail != NULL)) {
			hwa_txpost_wl_sendup(&hwa_cfp_tx_info, pktc_type_prev,
				pktc_head, pktc_tail, pktc_cnt, wi_cnt, sqs_client);
			total_wi_cnt += wi_cnt;
			pktc_tail = NULL;
			pktc_cnt = 0;
			wi_cnt = 0;
			num_chains++;
		}

		/* Prepare CFP packet if applicable */
#ifdef WLCFP
		if (hwa_cfp_tx_info.cfp_capable && unicast && tid_ac_matched) {
#if defined(BCM_DHDHDR)
			/* With DHDHDR, LLC SNAP inserted by host;
			 * So adjust host address & length here.
			 * Legacy path adjust this later in WL layer.
			 */
			HWA_TXPOST_CFP_LLCSNAP_PUSH(osh, txlbuf, sw_frag_adjust);
#endif /* BCM_DHDHDR */
			HWA_TXPOST_SFRAG_PULL_CFP(osh, txlbuf, sw_frag_adjust);
			/* Prepare the packet for CFP Transmit */
			wlc_cfp_pkt_prepare(FD_CFP_UNIT, hwa_cfp_tx_info.scb_flowid,
				PKTPRIO(txlbuf), txlbuf, hwa_cfp_tx_info.expiry_time);
		} else {
			HWA_TXPOST_SFRAG_PULL_LEGACY(osh, txlbuf, sw_frag_adjust);
			// 2B:control::flowid		SW: CFP flowid
			PKTCLRCFPFLOWID(txlbuf, PCIEDEV_SCB_FLOWID_INVALID(dev->pciedev));
		}
#endif /* WLCFP */

		/* 64B:fraginfo	Lbuf Host Fragment Info */
		// 2B:frag_len;	SW: misc, use it as total length of fragments, TX/RX.
		//       (PKTSETFRAGTOTLEN will use 2B:frag_len)
		if (HWA_TXPOST_IS_SW_FRAGTOTLEN(osh, txlbuf)) {
			if (MAC_LLC_OFFLOAD_IS_TAGGED(WLPKTTAG(txlbuf))) {
				PKTSETFRAGTOTLEN(osh, txlbuf,
					PKTFRAGLEN(osh, txlbuf, LB_FRAG1) +
					DOT11_LLC_SNAP_HDR_LEN);
			} else {
				PKTSETFRAGTOTLEN(osh, txlbuf,
					PKTFRAGLEN(osh, txlbuf, LB_FRAG1));
			}
		}

		// struct {
		// 2B:flowring_id; HW
		// 2B:rd_idx;	 HW
		// } tx;
		// 4B*4:host_pktid[4]; HW
		// 2B*4:host_datalen[4]; HW
		// 8B*4:data_buf_haddr64[4]; HW

		// Mark/Check from PCIe: Verify PCI64 address high bit is set
		HWA_ASSERT(PKTFRAGDATA_HI(osh, txlbuf, LB_FRAG1) & SI_PCIE_DMA_H32);

#ifdef HWA_PKTPGR_PACKING_N_WI
		/* Set default WI count (SW aggregation function will update if needed) */
		PKTSETWICNT(osh, txlbuf, PKTFRAGTOTNUM(osh, txlbuf));
#ifdef HWA_PKTPGR_PACKING_N_WI_SW
		/* SW AMSDU aggregation for HWA packing N-WI when HW packing is not available.
		 * Only attempt aggregation for unicast CFP-capable packets with matching TID.
		 * Returns number of extra packets aggregated, updates txlbuf_link.
		 */
		if ((pktc_type == HWA_PKTC_TYPE_UNICAST) && (txlbuf_link != NULL) &&
			hwa_cfp_tx_info.cfp_capable) {
			pkt_index += hwa_txpost_sw_amsdu_txlfrag_fixup(dev, txlbuf,
				&txlbuf_link, ringid,
				hwa_cfp_tx_info.cfp_capable);
			HWA_ASSERT(pkt_index <= pkt_count);
		}
#else
		/* HW packing N-WI: link second txlfrag if present and do fixup */
		if (PKTFRAGTOTNUM(osh, txlbuf) > 1) {
#ifndef HWA_PKTPGR_SINGLE_TXLFRAG
			pkt_index += hwa_txpost_link_second_txlfrag(dev, txlbuf,
				&txlbuf_link, ringid);
			HWA_ASSERT(pkt_index <= pkt_count);
#endif /* !HWA_PKTPGR_SINGLE_TXLFRAG */
			hwa_txpost_hw_amsdu_txlfrag_fixup(dev, txlbuf,
				hwa_cfp_tx_info.cfp_capable);
		}
#endif /* HWA_PKTPGR_PACKING_N_WI_SW */
		/* Track work item count */
		wi_cnt += PKTWICNT(osh, txlbuf);
#else
		wi_cnt += PKTFRAGTOTNUM(osh, txlbuf);
#endif /* HWA_PKTPGR_PACKING_N_WI */

#ifdef BCM_BUZZZ
		BUZZZ_KPI_PKT1(KPI_PKT_BUS_TXPOST, 2, PKTFRAGPKTID(osh, txlbuf), ringid);
#endif

		/* Build packet chain */
		if (pktc_tail == NULL) {
			pktc_head = txlbuf;
		} else {
			PKTSETCLINK(pktc_tail, txlbuf);
		}
		pktc_tail = txlbuf;
		pktc_cnt++;
		pktc_type_prev = pktc_type;

		// Move to next packet
		txlbuf = txlbuf_link;
	}

	/* Send final chain if any packets were accumulated */
	if (pktc_tail != NULL) {
		// Update flow ring aggregation size
#ifdef HWA_PKTPGR_PACKING_N_WI
		MSGBUF_AGGSF(flow_ring) = MAX(MSGBUF_AGGSF(flow_ring), PKTWICNT(osh, pktc_head));
#endif
		hwa_txpost_wl_sendup(&hwa_cfp_tx_info, pktc_type_prev,
			pktc_head, pktc_tail, pktc_cnt, wi_cnt, sqs_client);
		total_wi_cnt += wi_cnt;
		num_chains++;
	}

	/* Validate total work items processed matches expected count */
	HWA_ASSERT(total_wi_cnt == wi_count);

	/* TAF relinquish check */
#if defined(WLSPP) && defined(WLTAF)
	if (!sqs_unsched && (ring_state == FLOW_RING_STATE_ACTIVE) && (num_chains == 1)) {
		(void)wlc_sqs_scb_taf_state(dev->wlc, ringid, hwa_cfp_tx_info.scb_flowid,
			hwa_cfp_tx_info.pktlist_prio, wi_count,
			TAF_SCHED_STATE_DL_RELINQUISH, &read_ptr_upd);
	}
#endif /* WLSPP && WLTAF */

	/* Update Read ptr
	 * If there were excess pkts, read ptr update is handled
	 * inside taf excess handler
	 */
	if (read_ptr_upd) {
		pciedev_flow_ring_update_rdptr(dev->pciedev, ringid, wi_count);
	}

	/* Remove txpost sendup block */
	pciedev_txpost_sendup_block(dev->pciedev, FALSE);

	/* Process pending flowring response */
	pciedev_hwa_process_pending_flring_resp(dev->pciedev, ringid);

#ifdef WLTAF
	/* Send EOPS response */
	wlc_sqs_client_eops_response(dev->wlc, sqs_client, FALSE);
#endif /* WLTAF */

#ifdef WLTAF_DELEGATE
	/* reset TAF delegate to local instance at the end of markup phase */
	if (!sqs_unsched) {
		wlc_sqs_taf_instance_set(dev->wlc, SQS_CLIENT_TAF_LOCAL);
	}
#endif
}

void // PAGEIN TXPOST RESP
hwa_txpost_pagein_rsp(hwa_dev_t *dev, uint8 pktpgr_trans_id, int pkt_count,
	uint32 wi_count, hwa_pp_lbuf_t * pktlist_head, hwa_pp_lbuf_t * pktlist_tail)
{
	hwa_txpost_t *txpost; // SW txpost state
	uint8 trans_id; // current trans_id
	uint16 pktchain_id_next;
	hwa_pp_lbuf_t *txlbuf;
#ifdef HWA_MLO_BUILD
	uchar *da;
#endif /* HWA_MLO_BUILD */

	HWA_FTRACE(HWA3a);

	// Audit pre-conditions
	HWA_AUDIT_DEV(dev);

	// Setup locals
	txpost = &dev->txpost;
	txlbuf = pktlist_head;
	trans_id = (HWA_TXPOST_SCHEDCMD_RING_DEPTH - 1);

#ifndef HWA_PKTPGR_PACKING_N_WI
	// For non-packing builds, wi_count equals pkt_count
	wi_count = pkt_count;
#endif

	HWA_PP_DBG(HWA_PP_DBG_3A, "  <<PAGEIN::RSP TXPOST_WITEMS: pkts %3u wi %3u "
		"list[%p(%d) .. %p(%d)] RD %u <==TXPOST-RSP(%d)==\n",
		pkt_count, wi_count, pktlist_head, PKTMAPID(pktlist_head),
		pktlist_tail, PKTMAPID(pktlist_tail), PKTFRAGRINGINDEX(dev->osh, pktlist_head),
		pktpgr_trans_id);

	if (pkt_count == 0) {
		HWA_ERROR(("%s: pkt_count is 0\n", __FUNCTION__));
		return;
	}

	// Sanity check
	HWA_ASSERT(PKTFRAGSZ <= HWA_PP_PKTDATABUF_TXFRAG_MAX_BYTES);

	if (PKTLINK(pktlist_tail) != NULL) {
		PKTSETLINK(pktlist_tail, NULL);
	}

	// Get txpost local trans_id from pktpgr_trans_id
	pktchain_id_next = NEXTTXP(txpost->pktchain_id, HWA_TXPOST_SCHEDCMD_RING_DEPTH);

	HWA_PP_DBG(HWA_PP_DBG_3A, "  schedcmd_id %3u pktchain_id %3u pktpgr_trans_id[%u]=%u "
		"pktpgr_trans_id[%u]=%u\n", txpost->schedcmd_id, txpost->pktchain_id,
		txpost->pktchain_id, txpost->pktpgr_trans_id[txpost->pktchain_id],
		pktchain_id_next, txpost->pktpgr_trans_id[pktchain_id_next]);

	if (txpost->pktpgr_trans_id[pktchain_id_next] == pktpgr_trans_id) {
		// New pktchain_id
		trans_id = pktchain_id_next;
	} else if (txpost->pktpgr_trans_id[txpost->pktchain_id] == pktpgr_trans_id) {
		// Same as current.
		trans_id = txpost->pktchain_id;
	} else {
		HWA_ASSERT(0);
	}

	HWA_STATS_EXPR(txpost->pkt_proc_cnt += pkt_count);
#ifdef HWA_PKTPGR_PACKING_N_WI
	HWA_STATS_EXPR(txpost->wi_proc_cnt += wi_count);
#endif

	// management wi_count
	txpost->wi_count[trans_id] -= wi_count;
	txpost->wi_count_tot       -= wi_count;

#if defined(HWA_PKTPGR_PACKING_N_WI) && !defined(HWA_PKTPGR_PACKING_N_WI_SW)
	// Update HBM credit
	hwa_hbm_avail_add(dev, (wi_count - pkt_count));
#endif /* HWA_PKTPGR_PACKING_N_WI && !HWA_PKTPGR_PACKING_N_WI_SW */

	// Update flowid_override if it's invalid
	if (pkt_count == 1) {
#ifdef HWA_TXPOST_CORRUPTED_WAR
		// Check for corrupted packet (PKTFRAGTOTNUM < 1)
		if ((PKTFRAGTOTNUM(dev->osh, txlbuf) == 0) ||
		    (PKTDATA(dev->osh, txlbuf) == NULL) ||
		    (PKTLEN(dev->osh, txlbuf) == 0) ||
		    (PKTFRAGPKTID(dev->osh, txlbuf) == HWA_HOST_PKTID_NULL) ||
		    (PKTNEXT(dev->osh, txlbuf) != NULL)) {
			/* Fixup corrupted fields to avoid assertions */
			hwa_txpost_corrupted_pkt_fixup(dev, txlbuf,
				txpost->flowring_id[trans_id]);
			txpost->corrupted_cnt++;
		} else
#endif /* HWA_TXPOST_CORRUPTED_WAR */
		if (PKTFRAGTOTNUM(dev->osh, txlbuf) == 1) {
			uint32 flowid;
#ifdef HWA_MLO_BUILD
			da = PKTDATA(dev->osh, txlbuf);
#endif /* HWA_MLO_BUILD */

			flowid = PKTFRAGFLOWRINGID(dev->osh, txlbuf);

			if (flowid == HWA_TXPOST_FLOWID_NULL ||
				flowid == HWA_TXPOST_FLOWID_INVALID) {
				PKTSETFRAGFLOWRINGID(dev->osh, txlbuf,
					txpost->flowring_id[trans_id]);
				HWA_INFO((" %s: flowid_override <%u> is invalid update to <%u>\n",
					HWA3a, flowid, PKTFRAGFLOWRINGID(dev->osh, txlbuf)));
#ifdef HWA_MLO_BUILD
			} else if (ETHER_ISMULTI(da) && (mlo_role(dev->mlc_dev) != MLC_ROLE_UNK)) {
				/* 1. The flowid_override in work item will be transferred to
				 * hwa_pp_lbuf_fraginfo.tx.flowring_id
				 * 2. The FlowringId in PAGE-IN TxPost request will be copied
				 * to hwa_pp_lbuf_control.txpost.flowid_override.
				 */
				if (MLO_BCMC_SEQNO_ISVALID(flowid)) {
					PKTSETMLOBCMCSEQNO(txlbuf, flowid);
					HWA_INFO(("MLO BCMC PKTID 0x%X seq 0x%X\n",
						PKTFRAGPKTID(dev->osh, txlbuf), flowid));
				}
				PKTSETFRAGFLOWRINGID(dev->osh, txlbuf,
					txpost->flowring_id[trans_id]);
#endif /* HWA_MLO_BUILD */
			} else {
				// Debug: Invalid flowid.
				uint32 frc_id = PKTFLOWIDOVERRIDE(dev->osh, txlbuf);

				if (flowid != HWA_TXPOST_FRCID_2_FLOWRINGID(frc_id)) {
					txpost->inv_flowid_cnt++;

					HWA_PRINT("Unexpected flowid<0x%x/0x%x>\n", flowid,
						HWA_TXPOST_FRCID_2_FLOWRINGID(frc_id));

					// Dump flow ring WI.
					hwa_txpost_wi_dump(dev, txlbuf, FALSE);

					// SW WAR, fix it up.
					PKTSETFRAGFLOWRINGID(dev->osh, txlbuf,
						HWA_TXPOST_FRCID_2_FLOWRINGID(frc_id));
				}
			}
		}
	}

	// schedcmd to pktchain transaction management
	if (trans_id != txpost->pktchain_id) {
		// Ensure that HWA3a indeed complete entire schedcmd
		HWA_ASSERT(txpost->wi_count[txpost->pktchain_id] == 0);
		// Ensure that HWA3a has not skipped a schedcmd
		HWA_DEBUG_EXPR(HWA_ASSERT(trans_id == pktchain_id_next));

		// Check if this entry was already processed in previous iteration
		if (txpost->pktpgr_trans_id[txpost->pktchain_id] !=
			HWA_TXPOST_PKTPGR_TRANS_ID_INVALID) {
			// Clear schedule flags
			TXPOST_SCHED_FLAGS(txpost, txpost->pktchain_id) = 0;

			// Clear pktpgr_trans_id
			txpost->pktpgr_trans_id[txpost->pktchain_id] =
				HWA_TXPOST_PKTPGR_TRANS_ID_INVALID;
		}

		txpost->pktchain_id = trans_id; // start next trans
	}

	/* Manually construct the pktchain pktlist to link multiple page-in responses */
	if (txpost->pktc_tail == NULL) {
		txpost->pktc_head = pktlist_head;
		txpost->pktc_tail = pktlist_tail;
		txpost->pktc_pkt_count = pkt_count;
		txpost->pktc_wi_count = wi_count;
	} else {
		PKTSETLINK(txpost->pktc_tail, pktlist_head);
		txpost->pktc_tail = pktlist_tail;
		txpost->pktc_pkt_count += pkt_count;
		txpost->pktc_wi_count += wi_count;
	}

	/* Processing the txpost page-in response after
	 * receiving all response with the same trans_id.
	 */
	if (txpost->wi_count[trans_id]) {
		return;
	}

	pktlist_head = txpost->pktc_head;
	pktlist_tail = txpost->pktc_tail;
	pkt_count = txpost->pktc_pkt_count;
	wi_count = txpost->pktc_wi_count;

	// Reset the pktchain pktlist
	txpost->pktc_tail = NULL;

	/* OPTIMIZED: Use merged function that combines packet processing and native conversion
	 * This eliminates the redundant loop that was previously in pciedev_hwa_txpost_pkt2native.
	 * The new function hwa_txpost_pkt_process_and_sendup does:
	 * - Packet flag initialization (previously done here)
	 * - Native conversion (previously in pkt2native)
	 * - Ethernet type checking and chain building
	 * - Packet sendup via hwa_txpost_wl_sendup
	 */
	hwa_txpost_pkt_process_and_sendup(dev, pktlist_head, pktlist_tail, pkt_count,
		wi_count, txpost->flowring_id[trans_id], TXPOST_SCHED_FLAGS(txpost, trans_id));

	// Look for ring empty condition if atleast 1 packet found
	if (pkt_count) {
		uint16 last_sched_cmd_id = PREVTXP(txpost->schedcmd_id,
			HWA_TXPOST_SCHEDCMD_RING_DEPTH);

		// do pktchain_id update if SchedCmd ring  & Pktchain ring are empty.
		//
		// on to pktchains which are still not visible in pktchain_ring.
		// In that case both the rings may look empty but pkts still being inside HW block.
		if ((last_sched_cmd_id == trans_id) && (txpost->wi_count[trans_id] == 0)) {
			//Clear schedule flags
			TXPOST_SCHED_FLAGS(txpost, txpost->pktchain_id) = 0;

			// Clear pktpgr_trans_id
			txpost->pktpgr_trans_id[txpost->pktchain_id] =
				HWA_TXPOST_PKTPGR_TRANS_ID_INVALID;

			// Clear flowring_id
			txpost->flowring_id[txpost->pktchain_id] = 0;

			txpost->pktchain_id = trans_id;
		}
	}

	return;

} // hwa_txpost_pagein_rsp

/*
 * -----------------------------------------------------------------------------
 * Section: Flow Ring Configuration [FRC] management
 * -----------------------------------------------------------------------------
 */

void // Initialize FRC table: each FRC initiaized to default RESET values
hwa_txpost_frc_table_init(hwa_txpost_t *txpost)
{
	hwa_dev_t *dev;
	int frc_id;
	hwa_txpost_frc_t *frc;

	HWA_ASSERT(txpost != (hwa_txpost_t*)NULL);
	HWA_FTRACE(HWA3a);

	dev = HWA_DEV(txpost);
	frc = txpost->frc_table;

	for (frc_id = 0; frc_id < HWA_TXPOST_FLOWRINGS_MAX; frc_id++) {

		frc->haddr64.loaddr = 0U; // --- RUNTIME

		frc->haddr64.hiaddr = SI_PCIE_DMA_H32; // --- RUNTIME

		// Compact format - NO Aggregation
		frc->aggr_depth = 0;
		frc->aggr_mode = HWA_TXPOST_FRC_COMPACT_MSG_FORMAT;

		// Base offset registered, excludes H2D common ring's indices.
		frc->wr_idx_offset = (HWA_PCIE_RW_INDEX_SZ * frc_id);

		frc->ring_size = 0; // --- RUNTIME
		frc->srs_idx = 0; // use SRS 0

		frc->flowid = HWA_TXPOST_FLOWID_INVALID; // CFP mode: from prio lut
		frc->lkup_override = HWA_TXPOST_FRC_LKUP_OVERRIDE_NONE;

		frc->pyld_min_length = 0;
		frc->ifid = HWA_IFID_INVALID; // --- RUNTIME

		frc->lkup_type = HWA_TXPOST_FRC_LKUP_TYPE_b11; // prio lut

#if defined(HWA_TXPOST_DISABLE_FRC_AUDIT) || defined(HWA_PKTPGR_PACKING_N_WI)
		frc->etype_ip_enable = 0; // Disable ether type audit, SW will audit it.
		frc->audit_enable = 0; // Disable audit (ifid mismatch, min length)
		if (HWAREV_GE(dev->corerev, 140)) {
			frc->flowid_ovd_dis = 1; // Disable flowid override
		}
#else
		frc->etype_ip_enable = HWA_ETHER_IP_ENAB_DEFAULT; // enable etype == IPv4|6 check
		frc->audit_enable = 1; // Enable audit (ifid mismatch, min length)
		if (HWAREV_GE(dev->corerev, 140)) {
			frc->flowid_ovd_dis = 0; // Enable flowid override
		}
#endif
		frc->avg_pkt_size = 0; // Octet scheduling not supported

#ifdef HWA_PKTPGR_PACKING_N_WI
		// Disable pack_n_wi_en by default.
		// This will be enabled when config amsdu aggsf.
		frc->pack_n_wi_en = 0;
		frc->pack_n_wi_algo = HWA_TXPOST_FRC_PACKING_N_WI_ALGO_MSDU_DEF;
		frc->max_msdu_num = 1;
		frc->max_msdu_len = AMSDU_ETHER_MAX_LEN;
#endif
#ifdef HWA_TXPOST_FRC_28BYTE
		frc->epoch = 0; // no epoch audit
#endif
		frc++;
	}

} // hwa_txpost_frc_table_init

int // Configure a FRC - also used to restore a FRC to default RESET values
hwa_txpost_frc_table_config(struct hwa_dev *dev, uint32 ring_id,
	uint8 ifid, uint16 ring_size, dma64addr_t *haddr64, uint8 etype_ip_enab)
{
	uint32 frc_id;
	hwa_txpost_frc_t *frc;
	hwa_txpost_t *txpost;

	HWA_ASSERT(dev != (struct hwa_dev*)NULL);

	txpost = &dev->txpost;
	HWA_ASSERT((ifid < HWA_INTERFACES_TOT) || (ifid == HWA_IFID_INVALID));
	HWA_ASSERT(txpost->wi_size != 0);

	/*
	 * Have not provided means to define aggr_mode, aggr_depth.
	 * This needs to be a system wide specification due to TxPostLocalMemDepth
	 */

	HWA_TRACE(("%s frc config"
		" ring<%u> frc<%u> ifid<%u> size<%u> haddr<0x%08x,0x%08x>\n",
		HWA3a, ring_id, HWA_TXPOST_FLOWRINGID_2_FRCID(ring_id), ifid, ring_size,
		haddr64->loaddr, haddr64->hiaddr));

	// Convert PCIe IPC ring_id to a flowring id
	frc_id = HWA_TXPOST_FLOWRINGID_2_FRCID(ring_id); // convert ring_id to FRCid

	frc = txpost->frc_table + frc_id; // locate FRC

	// Apply RUNTIME values
	frc->ifid = ifid;
	frc->ring_size = ring_size;
	frc->haddr64.loaddr = haddr64->loaddr;
	frc->haddr64.hiaddr = HWA_HOSTADDR64_HI32(haddr64->hiaddr);
#if defined(HWA_TXPOST_DISABLE_FRC_AUDIT) || defined(HWA_PKTPGR_PACKING_N_WI)
	frc->etype_ip_enable = 0; // Disable ether type audit, SW will audit it.
#else
	frc->etype_ip_enable = etype_ip_enab;
#endif

	// flowid lookup will use frc->flowid directly if it's valid.
	// So that we don't need to program prio, da/sa ... lookup tables.
	frc->flowid = ring_id;

	// Disable pack_n_wi_en by default.
	// This will be enabled when config amsdu aggsf.
#ifdef HWA_PKTPGR_PACKING_N_WI
	frc->pack_n_wi_en = 0;
#endif
#ifdef HWA_TXPOST_FRC_OFFLOAD
	swp_swapper_dtoh_flush((uint32)frc, NULL, sizeof(hwa_txpost_frc_t));
#endif
	// Set dirty
	setbit(txpost->frc_bitmap, frc_id);

	return ring_id;

} // hwa_txpost_frc_table_config

void // Configure a FRC pack_n_wi_en and amsdu limit
hwa_txpost_frc_table_config_pack_n_wi(struct hwa_dev *dev, uint32 ring_id,
	uint8 tid, uint16 scb_flowid)
{
	uint32 frc_id;
	hwa_txpost_frc_t *frc;
	hwa_txpost_t *txpost;
	uint16 max_msdu_len;
	uint8 max_msdu_num;
	bool frc_upd;

	HWA_ASSERT(dev != (struct hwa_dev*)NULL);

	txpost = &dev->txpost;
	frc_upd = FALSE;

	// Convert PCIe IPC ring_id to a flowring id
	frc_id = HWA_TXPOST_FLOWRINGID_2_FRCID(ring_id); // convert ring_id to FRCid

	frc = txpost->frc_table + frc_id; // locate FRC

	wlc_amsdu_scb_flowid_agg_params(dev->wlc, scb_flowid, tid, &max_msdu_num, &max_msdu_len);

#ifndef HWA_PKTPGR_PACKING_N_WI_SW
	if (HWAREV_LE(dev->corerev, 137) && (max_msdu_num <= 2)) {
		max_msdu_num = 1;
		max_msdu_len = AMSDU_ETHER_MAX_LEN;
	}

	// Check if FRC table needs updating (only for HW aggregation)
	if ((frc->max_msdu_num != max_msdu_num) || (frc->max_msdu_len != max_msdu_len)) {
		frc_upd = TRUE;
	}
#endif /* !HWA_PKTPGR_PACKING_N_WI_SW */

	// Always update FRC values to match current policy
	frc->max_msdu_num = max_msdu_num;
	frc->max_msdu_len = max_msdu_len;

	HWA_ASSERT(max_msdu_num && max_msdu_len);

#ifndef HWA_PKTPGR_PACKING_N_WI_SW
	// Configure HW packing based on aggregation capability
	if (max_msdu_num > 1) {
		// Check for HW packing state changes
		if ((frc->pack_n_wi_en == 0) || (frc->audit_enable == 0)) {
			frc_upd = TRUE;
		}
		// Rev < 140: pack_n_wi_en requires audit_enable.
		// Rev >= 140: audit_enable and etype_ip_enable are independent
		// of pack_n_wi_en, but still set them for HW packing audit.
		frc->audit_enable = 1;
		if (HWAREV_GE(dev->corerev, 140)) {
			// etype_ip_enable only works on rev >= 140.
			frc->etype_ip_enable = 1;
		}
		// Enable HW packing for aggregation when max_msdu_num > 1
		frc->pack_n_wi_en = 1;
	} else {
		// Check for HW packing state changes
		if (frc->pack_n_wi_en != 0) {
			frc_upd = TRUE;
		}
		// Disable pack_n_wi and clear audit/etype flags; SW will audit.
		frc->audit_enable = 0;
		frc->etype_ip_enable = 0;
		frc->pack_n_wi_en = 0;
	}
#endif /* !HWA_PKTPGR_PACKING_N_WI_SW */

	if (frc_upd) {
#ifdef HWA_TXPOST_FRC_OFFLOAD
		swp_swapper_dtoh_flush((uint32)frc, NULL, sizeof(hwa_txpost_frc_t));
#endif
		// Set dirty
		setbit(txpost->frc_bitmap, frc_id);
	}
}

int // Restore a FRC to default RESET values on a flowring delete
hwa_txpost_frc_table_reset(struct hwa_dev *dev, uint32 ring_id)
{
	dma64addr_t haddr64 = { .lo = 0U, .hi = 0U };

	HWA_ASSERT(dev != (struct hwa_dev*)NULL);
	HWA_FTRACE(HWA3a);

	return hwa_txpost_frc_table_config(dev, ring_id, ~0, 0,
		&haddr64, HWA_ETHER_IP_ENAB_DEFAULT);

} // hwa_txpost_frc_table_reset

#if !defined(HWA_NO_LUT)

/*
 * -----------------------------------------------------------------------------
 * Section: Per Interface Priority based FlowId Lookup Table management
 * -----------------------------------------------------------------------------
 */

void // Initialize the prio lut table
hwa_txpost_prio_lut_init(hwa_txpost_t *txpost)
{
	HWA_ASSERT(txpost != (hwa_txpost_t*)NULL);
	HWA_FTRACE(HWA3a);

	// SW limit on the max number of interfaces based prio lut
	HWA_ASSERT(HWA_INTERFACES_MAX <= HWA_TXPOST_PRIO_CFG_MAX);

} // hwa_txpost_prio_lut_init

/*
 * -----------------------------------------------------------------------------
 * Section: Unique SADA AXI LUT and SW table management
 * -----------------------------------------------------------------------------
 */
static const uint16 sada_null[3] = { 0x0000, 0x0000, 0x0000 };

void // Initialize SW table, by placing entries in free list, 0th in active list
hwa_txpost_sada_swt_init(hwa_txpost_t *txpost)
{
	int i;

	HWA_ASSERT(txpost != (hwa_txpost_t*)NULL);
	HWA_FTRACE(HWA3a);

	// SW limit on the max number of unique SADA for FLow LUT
	HWA_ASSERT(HWA_TXPOST_SADA_LUT_DEPTH <= HWA_TXPOST_SADA_CFG_MAX);

	// sada 0th table element is reserved as sada_null and placed in active list
	txpost->sada_swt.table[0].next = (hwa_txpost_sada_t*)NULL;
	txpost->sada_alist = &txpost->sada_swt.table[0];
	setbit(txpost->sada_cfg, 0);

	// all other entries are in free list
	for (i = HWA_TXPOST_SADA_LUT_DEPTH - 1; i; i--) {
		txpost->sada_swt.table[i].next = txpost->sada_flist;
		txpost->sada_flist = &txpost->sada_swt.table[i];
	}

} // hwa_txpost_sada_swt_init

void // Explicitly configure sada entry in HWA3a AXI SADA LUT
hwa_txpost_sada_lut_config(hwa_txpost_t *txpost, int sada_idx,
	bool insert)
{
	uint32 *sys_mem;
	hwa_mem_addr_t axi_mem_addr;

	HWA_ASSERT(txpost != (hwa_txpost_t*)NULL);
	HWA_ASSERT((sada_idx < HWA_TXPOST_SADA_LUT_DEPTH) && (sada_idx > 0U));

	HWA_TRACE(("%s sada config %d\n", HWA3a, sada_idx));

	// Flush SW state to HW, making states consistent
	if (insert == TRUE)
		setbit(txpost->sada_cfg, sada_idx);
	else
		clrbit(txpost->sada_cfg, sada_idx);

	sys_mem = txpost->sada_swt.table[sada_idx].elem.u32;
	axi_mem_addr = HWA_TABLE_ADDR(hwa_txpost_sada_lut_elem_t,
	                                  txpost->sada_addr, sada_idx);

	// Flush SW state to HWA AXI memory, even if redundant.
	HWA_WR_MEM32(HWA3a, hwa_txpost_sada_lut_elem_t, axi_mem_addr, sys_mem);

} // hwa_txpost_sada_lut_config

/*
 * -----------------------------------------------------------------------------
 * Section: FlowId Hash based AXI LUT and SW table management
 * -----------------------------------------------------------------------------
 */

void // Initialize the flowid software lookup table
hwa_txpost_flow_swt_init(hwa_txpost_t *txpost)
{
	int i;

	HWA_ASSERT(txpost != (hwa_txpost_t*)NULL);
	HWA_FTRACE(HWA3a);

	// First HWA_TXPOST_SADA_LUT_DEPTH are not placed in free list
	for (i = 0; i < HWA_TXPOST_SADA_LUT_DEPTH; i++) {
		txpost->flow_swt.table[i].next = NULL;
		txpost->flow_swt.table[i].u32  = 0U;
	}
	for (i = HWA_TXPOST_SADA_LUT_DEPTH; i < HWA_TXPOST_FLOW_LUT_DEPTH; i++) {
		txpost->flow_swt.table[i].next = txpost->flow_flist;
		txpost->flow_flist             = &txpost->flow_swt.table[i];
		txpost->flow_swt.table[i].u32  = 0U;
	}

} // hwa_txpost_flow_swt_init

#endif /* !HWA_NO_LUT */

/*
 * -----------------------------------------------------------------------------
 * Section: Support for HWA3a block common and FRC statistics registers
 * -----------------------------------------------------------------------------
 */

static void _hwa_txpost_stats_dump(hwa_dev_t *dev, uintptr buf, uint32 arg);
static void _hwa_txpost_stats_frc_srs_dump(hwa_txpost_t *txpost, struct bcmstrbuf *b,
	uint8 set_idx);
static void _hwa_txpost_stats_frc_srs_cb(hwa_dev_t *dev, uintptr buf, uint32 set_idx);

void // Print the HWA3a block common statistics
BCMPAGEABLEFN(_hwa_txpost_stats_dump)(hwa_dev_t *dev, uintptr buf, uint32 arg)
{
	hwa_txpost_t *txpost = &dev->txpost;
	struct bcmstrbuf *b = (struct bcmstrbuf *)buf;

	HWA_BPRINT(b, "%s statistics stalls[sw<%u> hw<%u>] duration[bm<%u> dma<%u>]\n",
		HWA3a, txpost->stats.num_stalls_sw,
		txpost->stats.num_stalls_hw,
		txpost->stats.dur_bm_empty,
		txpost->stats.dur_dma_busy);

} // _hwa_txpost_stats_dump

static void // Print out a FlowRing Statistics Register Set
BCMPAGEABLEFN(_hwa_txpost_stats_frc_srs_dump)(hwa_txpost_t *txpost, struct bcmstrbuf *b,
	uint8 set_idx)
{
	hwa_txpost_frc_srs_t *frc_srs = &txpost->frc_srs[set_idx];

	HWA_BPRINT(b, "+ %2u. sched<%u> pktchain<%u,%u> audits<%u>"
		" oct64<%u,%u> rdupd<%u> pkts<%u,%u>\n", set_idx,
		frc_srs->schedcmds, frc_srs->swpkts, frc_srs->max_pktch_size,
		frc_srs->max_pktch_size, frc_srs->octets_ls32, frc_srs->octets_ms32,
		frc_srs->rd_idx_updates, frc_srs->pkt_allocs, frc_srs->pkt_deallocs);

} // _hwa_txpost_stats_frc_srs_dump

void // Dump all|a FRC statistics register set
_hwa_txpost_stats_frc_srs_cb(hwa_dev_t *dev, uintptr buf, uint32 set_idx)
{
	struct bcmstrbuf *b = (struct bcmstrbuf *)buf;

	HWA_BPRINT(b, "%s statistics frc\n", HWA3a);

	if (set_idx == ~0U) {
		for (set_idx = 0; set_idx < HWA_TXPOST_FRC_SRS_MAX; set_idx++)
			_hwa_txpost_stats_frc_srs_dump(&dev->txpost, b, (uint8)set_idx);
	} else {
		_hwa_txpost_stats_frc_srs_dump(&dev->txpost, b, (uint8)set_idx);
	}

} // _hwa_txpost_stats_frc_srs_cb

void // Query and dump all|a FRC statistics Register Set, given set idx [0..16]
BCMPAGEABLEFN(hwa_txpost_stats_dump)(hwa_txpost_t *txpost, struct bcmstrbuf *b,
	uint32 set_idx, uint8 clear_on_copy)
{
	hwa_dev_t *dev;
	uint32 hiaddr = 0x00000000;

	HWA_ASSERT(txpost != (hwa_txpost_t*)NULL);

	// Audit pre-conditions
	dev = HWA_DEV(txpost);

	hwa_stats_copy(dev, HWA_STATS_TXPOST_COMMON,
		HWA_PTR2UINT(txpost->stats.u32), hiaddr, /* num_sets */ 1,
		clear_on_copy, &_hwa_txpost_stats_dump,
		(uintptr)b, HWA_STATS_TXPOST_COMMON);

	if (set_idx == ~0U) {
		hwa_stats_copy(dev, HWA_STATS_TXPOST_RING,
			HWA_PTR2UINT(txpost->frc_srs), hiaddr, HWA_TXPOST_FRC_SRS_MAX,
			clear_on_copy, &_hwa_txpost_stats_frc_srs_cb,
			(uintptr)b, set_idx);
	} else {
		void *ptr = &txpost->frc_srs[set_idx];

		HWA_ASSERT(set_idx < HWA_TXPOST_FRC_SRS_MAX);
		hwa_stats_copy(dev, HWA_STATS_TXPOST_RING + set_idx,
			HWA_PTR2UINT(ptr), hiaddr, /* num_sets */ 1,
			clear_on_copy, &_hwa_txpost_stats_frc_srs_cb,
			(uintptr)b, set_idx);
	}

} // hwa_txpost_stats_dump

/*
 * -----------------------------------------------------------------------------
 * Section: Support for debug - SW state and HWA3a registers
 * -----------------------------------------------------------------------------
 */

#if defined(BCMDBG) || defined(HWA_DUMP)

void // HWA3a FRC Table dump
BCMPAGEABLEFN(hwa_txpost_frc_table_dump)(hwa_txpost_t *txpost, struct bcmstrbuf *b, bool verbose)
{
	int frc_id;
	hwa_txpost_frc_t *frc;

	HWA_ASSERT(txpost != (hwa_txpost_t*)NULL);

	frc = txpost->frc_table;

	HWA_BPRINT(b, "%s frc table<%p>\n", HWA3a, frc);
	for (frc_id = 0; frc_id < HWA_TXPOST_FLOWRINGS_MAX; frc_id++, frc++) {

		if (frc->ifid == HWA_IFID_INVALID)
			continue;

		HWA_BPRINT(b, "+ %3u. frc<%p> haddr<0x%08x,0x%08x> wr_idx<%u> ring_sz<%u>"
			" srs<%u> flow<%u:0x%3x> ifid<%u>\n", frc_id, frc,
			frc->haddr64.loaddr, frc->haddr64.hiaddr,
			frc->wr_idx_offset, frc->ring_size,
			frc->srs_idx, frc->flowid, frc->flowid,
			frc->ifid);
		HWA_BPRINT(b, "       aggr_depth<%u> aggr_mode<%u> avg_pkt_size<%u>"
			" lkup_type<%u>\n", frc->aggr_depth, frc->aggr_mode,
			frc->avg_pkt_size, frc->lkup_type);
		HWA_BPRINT(b, "       pyld_min_length<%u> etype_ip_enable<%u>"
			" audit_en<%u> flowid_ovd_dis<%u>", frc->pyld_min_length,
			frc->etype_ip_enable, frc->audit_enable, frc->flowid_ovd_dis);
#ifdef HWA_TXPOST_FRC_28BYTE
		HWA_BPRINT(b, " epoch<%u>", frc->epoch);
#endif
		HWA_BPRINT(b, "\n");
		HWA_BPRINT(b, "       pack_n_wi_en<%u> pack_n_wi_algo<%u> max_msdu_num<%u>"
			" max_msdu_len<%u>\n", frc->pack_n_wi_en, frc->pack_n_wi_algo,
			frc->max_msdu_num, frc->max_msdu_len);
	}

} // hwa_txpost_frc_table_dump

#if !defined(HWA_NO_LUT)
void // HWA3a Priority LUT dump
hwa_txpost_prio_lut_dump(hwa_txpost_t *txpost, struct bcmstrbuf *b, bool verbose)
{
	uint8 ifid, prio, flowid;

	HWA_ASSERT(txpost != (hwa_txpost_t*)NULL);

	for (ifid = 0; ifid < HWA_INTERFACES_MAX; ifid++) {
		if (isset(txpost->prio_cfg_bmp, ifid)) {
			HWA_BPRINT(b, "%s prio_lut ifid<%2u>\n", HWA3a, ifid);
			if (verbose) {
				for (prio = 0; prio < HWA_PRIORITIES_MAX; prio++) {
					flowid =
					    txpost->prio_lut.if_table[ifid].flowid_table[prio] &
						HWA_TXPOST_FLOWID_MASK;
					HWA_BPRINT(b, "+ prio<%u> flowid<0x%03x, %4u>\n",
						prio, flowid, flowid);
				} // for prio
			} // if verbose
		} // if isset
	} // for ifid

} // hwa_txpost_prio_lut_dump

void // HWA3a Unique SADA LUT dump
hwa_txpost_sada_lut_dump(hwa_txpost_t *txpost, struct bcmstrbuf *b, bool verbose)
{
	const uint16 *ea;
	hwa_txpost_sada_t *sada;
	uint32 acnt = 0U, fcnt = 0U;

	HWA_ASSERT(txpost != (hwa_txpost_t*)NULL);

	HWA_BPRINT(b, "%s sada_lut:\n", HWA3a);

	sada = txpost->sada_alist;
	while (sada != NULL) {
		ea = sada->elem.u16;
		acnt++;
		if (verbose)
			HWA_BPRINT(b, "+ ea<%04x%04x%04x>\n", ea[0], ea[1], ea[2]);
		sada = sada->next;
	}
	sada = txpost->sada_flist;
	while (sada != NULL) { fcnt++; sada = sada->next; }

	HWA_BPRINT(b, "+ active<%u> free<%u>\n", acnt, fcnt);
	HWA_STATS_EXPR(
		HWA_BPRINT(b, "+ ins<%u> dels<%u> err<%u>\n", txpost->sada_ins_cnt,
			txpost->sada_del_cnt, txpost->sada_err_cnt));

} // hwa_txpost_sada_lut_dump

void // HWA3a Flow LUT dump
hwa_txpost_flow_lut_dump(hwa_txpost_t *txpost, struct bcmstrbuf *b, bool verbose)
{
	int sada_idx;
	uint32 acnt = 0U, fcnt = 0U, coll_sz;
	hwa_txpost_flow_t *flow;

	HWA_ASSERT(txpost != (hwa_txpost_t*)NULL);

	for (sada_idx = 0; sada_idx < HWA_TXPOST_SADA_LUT_DEPTH; sada_idx++) {
		flow = &txpost->flow_swt.table[sada_idx];
		if (flow->u32)
			HWA_BPRINT(b, "+ FLOW<%u> coll_sz<%u>: ",
				sada_idx, txpost->flow_collsz[sada_idx]);
		else {
			fcnt++;
			continue;
		}
		coll_sz = 0U;
		while (flow != (hwa_txpost_flow_t*)NULL) {
			acnt++;
			coll_sz++;
			HWA_BPRINT(b, "[0x%04x, %u, %u] ",
				flow->flowid, flow->ifid, flow->prio);
			flow = flow->next;
		}
		HWA_BPRINT(b, " %u\n", coll_sz);
		HWA_ASSERT(txpost->flow_collsz[sada_idx] == coll_sz);
	}

	flow = txpost->flow_flist;
	while (flow != NULL) { fcnt++; flow = flow->next; }

	HWA_BPRINT(b, "+ active<%u> free<%u>\n", acnt, fcnt);
	HWA_STATS_EXPR(
		HWA_BPRINT(b, "+ ins<%u> del<%u> err<%u>\n", txpost->flow_ins_cnt,
			txpost->flow_del_cnt, txpost->flow_err_cnt));

} // hwa_txpost_flow_lut_dump
#endif /* !HWA_NO_LUT */

void // HWA3a TxPOST: debug dump
BCMPAGEABLEFN(hwa_txpost_dump)(hwa_txpost_t *txpost, struct bcmstrbuf *b, bool verbose,
	bool dump_regs)
{
	HWA_BPRINT(b, "%s dump<%p>\n", HWA3a, txpost);

	if (txpost == (hwa_txpost_t*)NULL)
		return;

	HWA_BPRINT(b, "+ TransId: schedcmd<%u> pktchain<%u>\n",
		txpost->schedcmd_id, txpost->pktchain_id);
#ifdef HWA_PKTPGR_PACKING_N_WI
	HWA_STATS_EXPR(
		HWA_BPRINT(b, "+ pkt_post<%u> wi_proc<%u>\n",
			txpost->pkt_proc_cnt, txpost->wi_proc_cnt));
#else
	HWA_STATS_EXPR(
		HWA_BPRINT(b, "+ pkt_post<%u> oct_proc<%u>\n",
			txpost->pkt_proc_cnt, txpost->oct_proc_cnt));
#endif
	HWA_BPRINT(b, "+ inv_flowid<%u> corrupted<%u>\n",
		txpost->inv_flowid_cnt, txpost->corrupted_cnt);

	if (verbose == TRUE) {
		hwa_txpost_stats_dump(txpost, b, /* all sets */ ~0U, /* clear */ 0);
	}

#if defined(BCMDBG) || defined(HWA_DUMP)
	if (verbose == TRUE) {
		hwa_txpost_frc_table_dump(txpost, b, verbose);
#if !defined(HWA_NO_LUT)
		hwa_txpost_prio_lut_dump(txpost, b, verbose);
		hwa_txpost_sada_lut_dump(txpost, b, verbose);
		hwa_txpost_flow_lut_dump(txpost, b, verbose);
#endif /* !HWA_NO_LUT */
	}
#endif /* BCMDBG */

#if defined(WLTEST) || defined(HWA_DUMP)
	if (dump_regs == TRUE)
		hwa_txpost_regs_dump(txpost, b);
#endif

} // hwa_txpost_dump

#if defined(WLTEST) || defined(HWA_DUMP)

void // Dump HWA3a block registers
BCMPAGEABLEFN(hwa_txpost_regs_dump)(hwa_txpost_t *txpost, struct bcmstrbuf *b)
{
	hwa_dev_t *dev;
	hwa_regs_t *regs;
	int i;

	if (txpost == (hwa_txpost_t *)NULL) {
		dev = hwa_dev;
	} else {
		dev = HWA_DEV(txpost);
	}

	if (!dev || !dev->regs) {
		return;
	}

	// Setup locals
	regs = dev->regs;

	HWA_BPRINT(b, "%s registers[%p] offset[0x%04x]\n",
		HWA3a, &regs->tx, OFFSETOF(hwa_regs_t, tx));

	HWA_BPR_REG(b, tx, txpost_config);
	HWA_BPR_REG(b, tx, txpost_wi_ctrl);
	HWA_BPR_REG(b, tx, txpost_ethr_type);
	HWA_BPR_REG(b, tx, fw_cmdq_base_addr);
	HWA_BPR_REG(b, tx, fw_cmdq_wr_idx);
	HWA_BPR_REG(b, tx, fw_cmdq_rd_idx);
	HWA_BPR_REG(b, tx, fw_cmdq_ctrl);
	// HWA3a internal packet chain table state
	for (i = 0; i < HWA_TX_PKT_CH_MAX; i++) {
		HWA_BPR_REG_IDX(b, tx, tx_pkt_ch, i, head_ptr);
		HWA_BPR_REG_IDX(b, tx, tx_pkt_ch, i, tail_ptr);
		HWA_BPR_REG_IDX(b, tx, tx_pkt_ch, i, octet_count);
		HWA_BPR_REG_IDX(b, tx, tx_pkt_ch, i, ctrl);
		HWA_BPR_REG_IDX(b, tx, tx_pkt_ch, i, timestamp);
	}
	HWA_BPR_REG(b, tx, pkt_chq_base_addr);
	HWA_BPR_REG(b, tx, pkt_chq_wr_idx);
	HWA_BPR_REG(b, tx, pkt_chq_rd_idx);
	HWA_BPR_REG(b, tx, pkt_chq_ctrl);
	HWA_BPR_REG(b, tx, txpost_frc_base_addr);

	HWA_BPR_REG(b, tx, pktdealloc_ring_addr);
	HWA_BPR_REG(b, tx, pktdealloc_ring_wrindex);
	HWA_BPR_REG(b, tx, pktdealloc_ring_rdindex);
	HWA_BPR_REG(b, tx, pktdealloc_ring_depth);
	HWA_BPR_REG(b, tx, pktdealloc_ring_lazyintrconfig);

	HWA_BPR_REG(b, tx, pkt_ch_valid);
	for (i = 0; i < 4; i++) {
		HWA_BPR_REG_IDX(b, tx, pkt_ch_flowid_reg, i);
	}

	HWA_BPR_REG(b, tx, dma_desc_template);
	HWA_BPR_REG(b, tx, h2d_wr_ind_array_base_addr);
	HWA_BPR_REG(b, tx, h2d_rd_ind_array_base_addr);
	HWA_BPR_REG(b, tx, h2d_rd_ind_array_host_base_addr_lo);
	HWA_BPR_REG(b, tx, h2d_rd_ind_array_host_base_addr_hi);
	HWA_BPR_REG(b, tx, txplavg_weights_reg);
	HWA_BPR_REG(b, tx, txp_host_rdidx_update_reg);
	{
		hwa_txpost_status_reg_t reg;
		reg.u32 = HWA_BPR_REG(b, tx, txpost_status_reg);
		HWA_BPRINT(b, "+ audit[et<%u> pl<%u> pa<%u> ma<%u> if<%u> pb<%u> mt<%u>]"
			" lut[sa<%u> fl<%u>] full<%u> find[%u, %u]\n",
			reg.auditfail_ethtype, reg.auditfail_pyldlen,
			reg.auditfail_pyldaddr, reg.auditfail_md_addr,
			reg.auditfail_ifid, reg.auditfail_phasebit,
			reg.msgtype_unknown, reg.sada_lkup_miss, reg.flow_lkup_miss,
			reg.flow_lut_full, reg.flow_find_valid, reg.flow_find_loc);
	}
	{
		hwa_txpost_status_reg2_t reg;
		reg.u32 = HWA_BPR_REG(b, tx, txpost_status_reg2);
		HWA_BPRINT(b, "+ FSM[cmd<%u> dma<%u> pkt<%u>]"
			" xfer<%u> evallch<%u> chnint<%u> clk<%u> idle<%u> evlong<%u>"
			" cmdq_rd_intr<%u>"
			" pkt_dealloc_rd_intr<%u>"
			"\n",
			reg.cmd_frc_dma_fsm, reg.dma_fsm, reg.pkt_proc_fsm,
			reg.pkt_xfer_done, reg.evict_all_chains, reg.pktchn_interrupt,
			reg.clk_req, reg.txdata_idle, reg.evict_longest_chain,
			reg.cmdq_rd_intr, reg.pkt_dealloc_rd_intr);
	}

	HWA_BPR_REG(b, tx, txpost_cfg1);
	if (HWAREV_GE(dev->corerev, 140)) {
		HWA_BPR_REG(b, tx, txpost_ethr_type3);
	}
	HWA_BPR_REG(b, tx, pktdeallocmgr_tfrstatus);
	HWA_BPR_REG(b, tx, pktdealloc_localfifo_cfg_status);
	HWA_BPR_REG(b, tx, txpost_aggr_config);
	HWA_BPR_REG(b, tx, txpost_aggr_wi_ctrl);
	{
		hwa_txpost_debug_reg_t reg;
		reg.u32 = HWA_BPR_REG(b, tx, txpost_debug_reg);
		HWA_BPRINT(b, "+ cmd uflow<%u> oflow<%u> zero_wi<%u> mis mem0<%u> mem1<%u>"
			"Qin 0_wi<%u> 1k_wi<%u> zero pktid0<%u> pktid1<%u> order_err<%u>"
			"transid oflow<%u> uflow<%u> cmd_cnt<%u>\n",
			reg.fw_cmd_uflow, reg.fw_cmd_oflow, reg.fw_zero_wi,
			reg.fw_cmd_mem_0_mis, reg.fw_cmd_mem_1_mis,
			reg.fw_Q_in_zero_wi, reg.fw_Q_in_1k_wi,
			reg.pktid0_zero, reg.pktid1_zero, reg.pktid_order_err,
			reg.transid_oflow, reg.transid_uflow, reg.fw_cmd_cnt);
	}

	HWA_BPR_REG(b, tx, hwapp_config);
	if (HWAREV_GE(dev->corerev, 136)) {
		HWA_BPR_REG(b, tx, hwapp_config2);
	}

} // hwa_txpost_regs_dump

#endif

#endif /* BCMDBG */

#if defined(HWA_DUMP)
void
_hwa_txpost_dump_pkt(void *pkt, struct bcmstrbuf *b,
	const char *title, uint32 pkt_index, bool one_shot, bool raw)
{
	uint32 index;
	hwa_pp_lbuf_t *curr;
	uchar *da;
	char eabuf_da[ETHER_ADDR_STR_LEN];
	char eabuf_sa[ETHER_ADDR_STR_LEN];

	HWA_ASSERT(pkt);

	index = pkt_index;
	curr = (hwa_pp_lbuf_t *)pkt;

	while (curr) {
		index++;

		da = HWAPKTTXPOSTDATA(curr);
		bcm_ether_ntoa((struct ether_addr *)da, eabuf_da);
		bcm_ether_ntoa((struct ether_addr *)(da+ETHER_ADDR_LEN), eabuf_sa);

		HWA_PRINT("  [%s] 3a:txlbuf-%d at <%p>\n", title, index, curr);
		HWA_PRINT("    control:\n");
		HWA_PRINT("      pkt_mapid<%u>\n", curr->context.control.pkt_mapid);
		HWA_PRINT("      flowid<%u>\n", curr->context.control.flowid);
		HWA_PRINT("      next<%p>\n", curr->context.control.next);
		HWA_PRINT("      link<%p>\n", curr->context.control.link);
		HWA_PRINT("      flags<0x%x>\n", curr->context.control.flags);
		HWA_PRINT("      data<%p>\n", curr->context.control.data);
		HWA_PRINT("      len<%u>\n", curr->context.control.len);
		HWA_PRINT("      ifid<%u>\n", curr->context.control.ifid);
		HWA_PRINT("      prio<%u>\n", curr->context.control.prio);
		HWA_PRINT("      info<0x%x> flowid_override<%u> audit_fail<%u>\n",
			curr->context.control.txpost.info,
			curr->context.control.txpost.flowid_override,
			curr->context.control.txpost.audit_fail);
		HWA_PRINT("      head<%p>\n", PKTHEAD(OSH_NULL, curr));
		HWA_PRINT("      end<%p>\n", PKTEND(OSH_NULL, curr));
		HWA_PRINT("      hroom<%d>\n", PKTHEADROOM(OSH_NULL, curr));
		HWA_PRINT("      troom<%d>\n", PKTTAILROOM(OSH_NULL, curr));
		HWA_PRINT("    fraginfo:\n");
		HWA_PRINT("      frag_num<%u>\n", curr->context.fraginfo.frag_num);
		HWA_PRINT("      flags<%u>\n", curr->context.fraginfo.flags);
		HWA_PRINT("      flowring_id<%u>\n", curr->context.fraginfo.tx.flowring_id);
		HWA_PRINT("      rd_idx <%u>\n", curr->context.fraginfo.tx.rd_idx);
		HWA_PRINT("      host_pktid<0x%x>\n", curr->context.fraginfo.host_pktid[0]);
		HWA_PRINT("      host_datalen<0x%x>\n", curr->context.fraginfo.host_datalen[0]);
		HWA_PRINT("      data_buf_haddr64<0x%08x,0x%08x>\n",
			curr->context.fraginfo.data_buf_haddr64[0].loaddr,
			curr->context.fraginfo.data_buf_haddr64[0].hiaddr);
		HWA_PRINT("    databuffer:\n");
		HWA_PRINT("      dasa <%s,%s>\n", eabuf_da, eabuf_sa);
		HWA_PRINT("      etype <0x%04x>\n", HTON16(HWAPKTTXPOSTETHTYPE(curr)));
#ifdef HWA_PKTPGR_PACKING_N_WI
		/* HWA rev >= 140 (6718B0/6719C0+): HW stores (frag_num - 1) extra EtherTypes
		 * packed at data[ETHER_HDR_LEN + (i * 2)] for frags 1..frag_num-1.
		 * frag[0] etype is already in the standard ETHER_TYPE field (printed above).
		 * NOTE: dev is not passed to this function, so HWAREV_GE(dev->corerev, 140)
		 * cannot be checked at runtime; the dump is gated by HWA_PKTPGR_PACKING_N_WI
		 * at compile time only.
		 */
		if (curr->context.fraginfo.frag_num > 1) {
			uint8 frag_num = curr->context.fraginfo.frag_num;
			uint8 *data_ptr = (uint8 *)PKTDATA(OSH_NULL, curr);
			uint8 i;

			HWA_PRINT("      EtherTypes (frag 1..%u):\n", frag_num);
			if (data_ptr != NULL) {
				for (i = 1; i < frag_num; i++) {
					HWA_PRINT("        frag[%u] etype@%u <0x%04x>\n",
						i, ETHER_HDR_LEN + ((i - 1) * sizeof(uint16)),
						HTON16(*(uint16 *)(data_ptr + ETHER_HDR_LEN +
							((i - 1) * sizeof(uint16)))));
				}
			}
		}
#endif /* HWA_PKTPGR_PACKING_N_WI */
		/* Raw dump if need. */
		if (raw) {
			prhex(title, (uint8 *)curr, sizeof(hwa_pp_lbuf_t));
		}

		if (one_shot)
			break;
		curr = (hwa_pp_lbuf_t *)curr->context.control.link;
	}
}

void
hwa_txpost_dump_pkt(void *pkt, struct bcmstrbuf *b,
	const char *title, uint32 pkt_index, bool one_shot)
{
	bool raw;

	/* Ignore dump */
	if (!(hwa_pktdump_level & HWA_PKTDUMP_TXPOST)) {
		return;
	}

	raw = (hwa_pktdump_level & HWA_PKTDUMP_TXPOST_RAW) ? TRUE : FALSE;
	_hwa_txpost_dump_pkt(pkt, b, title, pkt_index, one_shot, raw);
}

#endif /* HWA_DUMP */

void
hwa_txpost_wl_sendup(void *info, uint32 type, void* head, void* tail,
	uint32 pkt_count, uint32 wi_count, uint8 sqs_client)
{
	hwa_dev_t *dev;
	hwa_cfp_tx_info_t *hwa_cfp_tx_info;
	bool sqs_unsched;
	bool taf_release;
	bool flow_suppressed;

	// Audit pre-conditions
	dev = HWA_DEVP(TRUE); // CAUTION: global access with audit

	hwa_cfp_tx_info = (hwa_cfp_tx_info_t *)info;
	sqs_unsched = SQS_CLIENT_IS_UNSCHED(sqs_client);

	taf_release = (!sqs_unsched && (hwa_cfp_tx_info->ring_state == FLOW_RING_STATE_ACTIVE));
	flow_suppressed = (hwa_cfp_tx_info->ring_state == FLOW_RING_STATE_SUPPRESS_PEND);

	/* Dequeue the TAF counters here where pkts are finally released/freed.
	 * SQS counters decremented at hwa_txpost_sendup
	 */
	wlc_sqs_v2r_dequeue(dev->wlc, hwa_cfp_tx_info->scb_flowid,
		hwa_cfp_tx_info->pktlist_prio, wi_count,
		sqs_client, taf_release);

	/* Drop the packets */
	if (!dev->up || (type == HWA_PKTC_TYPE_FLOW_MISMATCH) ||
		(hwa_cfp_tx_info->ring_state != FLOW_RING_STATE_ACTIVE)) {
		void *p, *n;

		p = head;
		FOREACH_CHAINED_PKT(p, n) {
			PKTCLRCHAINED(dev->osh, p);
			/* Suppress the packet based on flow ring state */
			if (flow_suppressed) {
				pciedev_lfrag_suppress_to_host(dev->pciedev,
					hwa_cfp_tx_info->ringid, p);
			} else {
				PKTFREE(dev->osh, p, FALSE);
			}
		}
	} else {
		/* At this point CFP flowid should be valid */
		ASSERT_SCB_FLOWID(hwa_cfp_tx_info->scb_flowid, dev->pciedev->scb_max_flows);

		if (wlc_sqs_v2r_release_blocked(dev->wlc, hwa_cfp_tx_info->scb_flowid,
			hwa_cfp_tx_info->pktlist_prio, sqs_client, TRUE)) {
			HWA_ERROR(("%s  : ERR : Data sendup blocked for"
				"scb flow %d prio %d pkts %d\n",
				__FUNCTION__, hwa_cfp_tx_info->scb_flowid,
				hwa_cfp_tx_info->pktlist_prio, pkt_count));
			ASSERT(0);
		}
		/* Forward the tx packets to the wireless subsystem */
#ifdef WLCFP
		if (hwa_cfp_tx_info->cfp_capable &&
			type == HWA_PKTC_TYPE_UNICAST) {
			/* CFP Path Dongle Sendup */
			HWA_PKT_DUMP_EXPR(hwa_txpost_dump_pkt(
				head, NULL,
				"hwa_txpost_sendup(CFP)", 0, TRUE));
			wlc_cfp_tx_sendup(0, hwa_cfp_tx_info->scb_flowid,
				hwa_cfp_tx_info->pktlist_prio,
				head, tail, pkt_count);
		} else
#endif /* WLCFP */
		{
			/* Legacy path Dongle Sendup */
			if (type != HWA_PKTC_TYPE_BCMC) {
				HWA_PKT_DUMP_EXPR(hwa_txpost_dump_pkt(
					head, NULL, "hwa_txpost_sendup(Legacy)",
					0, TRUE));
				dngl_sendup(dev->dngl, head);
			} else {
				void *p, *n;

				p = head;
				FOREACH_CHAINED_PKT(p, n) {
					PKTCLRCHAINED(dev->osh, p);
					HWA_PKT_DUMP_EXPR(
						hwa_txpost_dump_pkt(p, NULL,
						"hwa_txpost_sendup(BCMC)", 0, TRUE));
					dngl_sendup(dev->dngl, p);
				}
			}
		}
	}
}

uint32 *
hwa_txpost_histogram(struct hwa_dev *dev, bool clear)
{
	HWA_BCMDBG_EXPR({
		hwa_txpost_t *txpost;

		HWA_ASSERT(dev != (struct hwa_dev *)NULL);

		txpost = &dev->txpost;

		if (clear) {
			bzero(txpost->schecmd_histogram,
				sizeof(txpost->schecmd_histogram));
		}

		return txpost->schecmd_histogram;
	});

	return NULL;
}

/*
 * -----------------------------------------------------------------------------
 * Section: HWA2b RxCplE and HWA4b TxCplE completion engines
 * -----------------------------------------------------------------------------
 */

#define HWA_CPLE_AWI_NONE       ((void*)(NULL))

// Fetch the pointer to current AWI using the AWI index in the AWI array
#ifdef HWA_CPLE_USE_CED
#define HWA_CPLE_AWI_CURR(cple) \
	BCM_RING_ELEM((cple)->awi_base, (cple)->awi_entry, (cple)->awi_size)
#else
#define HWA_CPLE_AWI_CURR(cple) \
	BCM_RING_ELEM((cple)->awi_ring.memory, (cple)->awi_entry, (cple)->awi_size)
#endif

// Sync or Lazy WI refresh requests
typedef enum hwa_cple_refresh_req
{
	HWA_CPLE_REFRESH_SYNC = 0, // sync refresh due to depleted WI array
	HWA_CPLE_REFRESH_LAZY = 1  // skip refresh if WI are free
} hwa_cple_refresh_req_t;

// User or Lazy WI commit requests
typedef enum hwa_cple_commit_req
{
	HWA_CPLE_COMMIT_SYNC = 0, // sync commit request from user
	HWA_CPLE_COMMIT_LAZY = 1  // lazy commit on WI add
} hwa_cple_commit_req_t;

// Refresh free ACWI by recycling CEDs consumed by HWA
static INLINE void __hwa_cple_refresh(hwa_cple_t *cple);

// Allocate a ACWI with refresh if requested
static INLINE void * __hwa_cple_allocate(hwa_cple_t *cple,
	const hwa_cple_refresh_req_t refresh_req);

// Check if there is space for a WI in a ACWI.
static INLINE void * __hwa_cple_prepare(hwa_cple_t *cple);

// Post a CED to the CEDQ S2H Interface
static INLINE void __hwa_cple_flush(hwa_cple_t *cple);

// Commit a CED in the CEDQ to transfer all pending work items
static INLINE void __hwa_cple_commit(hwa_cple_t *cple,
	const hwa_cple_commit_req_t commit_req);

// Detach a completion engine
static void BCMATTACHFN(_hwa_cple_dettach)(
	hwa_dev_t *dev, const char *name, hwa_cple_t *cple);

// Attach a completion engine
static hwa_cple_t * BCMATTACHFN(_hwa_cple_attach)(
	hwa_dev_t *dev, const char *name,
	hwa_cple_t *cple, hwa_cpleng_idx_t cple_idx,
	uint16 cedq_ring_depth, uint32 cple_ring_id, uint32 cple_ring_num,
	uint16 awi_ring_depth, uint16 awi_size, uint32 awi_commit,
	uint32 d2h_ring_idx);

#ifdef HWA_CPLE_USE_CED

static INLINE void
__hwa_cple_refresh(hwa_cple_t *cple)
{
	int elem_ix, awi_recycle_count;
	bcm_ring_t ring;
	hwa_cpleng_ced_t *ced;

	HWA_FTRACE(HWAce);

	// Prepare locals
	awi_recycle_count = 0;
	bcm_ring_init(&ring);

	// Determine how HWAce progressed in processing posted CEDs
	ring.read = cple->cedq_ring.state.read;

	hwa_ring_prod_get(&cple->cedq_ring); // Sync SW state RD from HWA register
	ring.write = cple->cedq_ring.state.read;

	// Now determine how many AWI may be recycled
	while ((elem_ix = bcm_ring_cons(&ring, cple->cedq_ring.depth)) != BCM_RING_EMPTY)
	{
		ced = HWA_RING_ELEM(hwa_cpleng_ced_t, &cple->cedq_ring, elem_ix);

		HWA_TRACE(("%s CEDQ<%u> CED<%p:%u> AWI xfer<0x%08x> count<%u>\n",
			HWAce, cple->cedq_idx, ced, elem_ix,
			ced->wi_array_addr, ced->wi_count));

		awi_recycle_count += ced->wi_count;
	}

	cple->awi_free += awi_recycle_count;
	cple->awi_ring.read = (cple->awi_ring.read + awi_recycle_count) %
	                      cple->awi_depth;

	HWA_STATS_EXPR(cple->awi_sync_count += awi_recycle_count);
	HWA_STATS_EXPR(cple->cedq_upd_count++);

	HWA_TRACE(("%s CEDQ<%u> refresh<%u> free<%u>\n",
		HWAce, cple->cedq_idx, awi_recycle_count, cple->awi_free));

} // __hwa_cple_refresh

static INLINE void * // Allocate a ACWI
__hwa_cple_allocate(hwa_cple_t *cple, const hwa_cple_refresh_req_t refresh_req)
{
	int awi_entry;

	HWA_ASSERT(cple->awi_curr == HWA_CPLE_AWI_NONE);

	// Refresh free AWIs by recyling CEDs consumed by HWA
	if ((cple->awi_free == 0) | (refresh_req == HWA_CPLE_REFRESH_SYNC)) {
		__hwa_cple_refresh(cple);
	}

	// No free aggregate WI after an refresh
	if (cple->awi_free == 0) {
		HWA_TRACE(("%s CEDQ<%u> allocate failure\n", HWAce, cple->cedq_idx));
		HWA_STATS_EXPR(cple->awi_full_count++);
		return HWA_CPLE_AWI_NONE;
	}

	// Allocate a new AWI
	awi_entry = bcm_ring_prod(&cple->awi_ring, cple->awi_depth);
	HWA_ASSERT(awi_entry != BCM_RING_FULL);
	cple->awi_entry = awi_entry;
	cple->awi_curr = HWA_CPLE_AWI_CURR(cple);
	if (cple->awi_xfer == HWA_CPLE_AWI_NONE) {
		cple->awi_xfer = cple->awi_curr;
	}
	cple->awi_free--;

	HWA_ASSERT(cple->awi_entry < cple->awi_depth);
	HWA_ASSERT(cple->awi_free ==
		bcm_ring_prod_avail(&cple->awi_ring, cple->awi_depth));

	// Prepare the new AWI for WI addition
	cple->wi_entry = 0;

	HWA_TRACE(("%s CEDQ<%u> allocate AWI<%p:%u> free<%u>\n", HWAce,
		cple->cedq_idx, cple->awi_curr, cple->awi_entry, cple->awi_free));

	return cple->awi_curr;

} // __hwa_cple_allocate

static INLINE void * // Prepare space in an aggregate work item
__hwa_cple_prepare(hwa_cple_t *cple)
{
	if (cple->awi_curr == HWA_CPLE_AWI_NONE) {
		return __hwa_cple_allocate(cple, HWA_CPLE_REFRESH_SYNC);
	}

	return cple->awi_curr;

} // __hwa_cple_prepare

static INLINE void // Post a CED to the CEDQ S2H Interface
__hwa_cple_flush(hwa_cple_t *cple)
{
	hwa_ring_t *cedq_ring; // paired CEDQ
	hwa_cpleng_ced_t *ced; // current CED in CEDQ

	cedq_ring = &cple->cedq_ring; // paired CEDQ

	// CEDQ and AWI rings are of equal depth
	HWA_ASSERT(hwa_ring_is_full(cedq_ring) == FALSE);

	ced = HWA_RING_PROD_ELEM(hwa_cpleng_ced_t, cedq_ring);

	// Finalize the current CED with all pending AWI to be transferred
	ced->wi_count = cple->awi_pend;
	ced->wi_array_addr = HWA_PTR2UINT(cple->awi_xfer);

	HWA_STATS_EXPR(cple->awi_xfer_count += cple->awi_pend);

	cple->awi_pend = 0;
	cple->wi_added = 0;
	cple->awi_xfer = HWA_CPLE_AWI_NONE;

	HWA_TRACE(("%s CEDQ<%u> CED<%p:%u> AWI xfer<0x%08x> count<%u>\n",
		HWAce, cple->cedq_idx, ced, cedq_ring->state.write,
		ced->wi_array_addr, ced->wi_count));

	// Kickstart HWAce by updating the HWA S2H WR index register
	hwa_ring_prod_upd(cedq_ring, 1, TRUE);

	HWA_STATS_EXPR(cple->cedq_xfer_count++);

} // __hwa_cple_flush

static INLINE void // Check whether CED must be committed
__hwa_cple_commit(hwa_cple_t *cple, const hwa_cple_commit_req_t commit_req)
{
	HWA_TRACE(("%s commit<%u> CEDQ<%u> WI entry<%u> added<%u>"
		" AWI curr<%p:%u> free<%u> xfer<%p> pend<%u>\n",
		HWAce, commit_req, cple->cedq_idx, cple->wi_entry, cple->wi_added,
		cple->awi_curr, cple->awi_entry, cple->awi_free,
		cple->awi_xfer, cple->awi_pend));

	HWA_ASSERT(cple->wi_added != 0);
	HWA_ASSERT(cple->awi_xfer != HWA_CPLE_AWI_NONE);
	HWA_ASSERT(cple->awi_entry < cple->awi_depth);

	// Determine whether a lazy or forced commit is to be performed

	if (commit_req == HWA_CPLE_COMMIT_LAZY) {

		// Update wi_entry and lazy commit on WI add path
		cple->wi_entry++; // new wi added into an aggregate

		if (cple->wi_entry >= cple->aggr_max) { // current AWI is full

			cple->awi_pend++; // increment num AWI that are pending flush

			// Check whether we need to commit the current CED
			if ((cple->awi_pend >= cple->awi_comm) // over commit threshold
			    | (cple->awi_free == 0) // no more free AWIs
			    | ((cple->awi_entry + 1) >= cple->awi_depth)) // wrap around
			{
				cple->awi_curr = HWA_CPLE_AWI_NONE;
				goto commit_ced; // sync refresh
			}

			// Allocate a new AWI and prepare for next WI addition
			HWA_ASSERT(bcm_ring_is_full(&cple->awi_ring, cple->awi_depth)
			           == FALSE);

			cple->awi_entry = bcm_ring_prod(&cple->awi_ring, cple->awi_depth);
			cple->awi_curr = HWA_CPLE_AWI_CURR(cple);
			cple->awi_free--;

			HWA_ASSERT(cple->awi_entry < cple->awi_depth);
			HWA_ASSERT(cple->awi_free ==
				bcm_ring_prod_avail(&cple->awi_ring, cple->awi_depth));

			cple->wi_entry = 0; // prepare for next WI addition
		}

		return; // lazy path

	}

commit_ced: // Post CED due to threshold, wrap, no free AWI, or SYNC commit req

#if defined(SBTOPCIE_INDICES)
	if (cple->cpl_ring_idx == HWA_CPLENG_TX) {
		hwa_sync_flowring_read_ptrs(hwa_dev->pciedev);
	}
#endif /* SBTOPCIE_INDICES */

	__hwa_cple_flush(cple);

	// Lazily allocate a new AWI and prepare it for WI additions
	if (cple->awi_curr == HWA_CPLE_AWI_NONE) {
		cple->awi_xfer = __hwa_cple_allocate(cple, HWA_CPLE_REFRESH_LAZY);
	} else {
		cple->awi_xfer = cple->awi_curr;
	}

} // __hwa_cple_commit

static void
BCMATTACHFN(_hwa_cple_dettach)(hwa_dev_t *dev,
	const char *name, hwa_cple_t *cple)
{
	void *memory;
	uint32 mem_sz;

	HWA_TRACE(("%s %s detach\n", HWAce, name));

	// Free memory and reset HWAce CED Queue ring
	if (cple->cedq_ring.memory != (void*)NULL) {
		memory = cple->cedq_ring.memory;
		mem_sz = cple->cedq_ring.depth * sizeof(hwa_cpleng_ced_t);
		HWA_TRACE(("%s cedq_ring -memory[%p,%u]\n", HWAce, memory, mem_sz));
		MFREE(dev->osh, memory, mem_sz);
		hwa_ring_fini(&cple->cedq_ring);
	}

	// Free memory for local circular ring of CPL work items
	if (cple->awi_base != (void*)NULL) {
		memory = cple->awi_base;
		mem_sz = cple->awi_depth * cple->awi_size;
		HWA_TRACE(("%s wi array -memory[%p,%u]\n", HWAce, memory, mem_sz));
		MFREE(dev->osh, memory, mem_sz);
	}

	memset(cple, 0, sizeof(*cple));

} // _hwa_cple_dettach

static hwa_cple_t *
BCMATTACHFN(_hwa_cple_attach)(hwa_dev_t *dev, const char *name,
	hwa_cple_t *cple, hwa_cpleng_idx_t cple_idx,
	uint16 cedq_ring_depth, uint32 cple_ring_id, uint32 cple_ring_num,
	uint16 awi_ring_depth, uint16 awi_size, uint32 awi_commit,
	uint32 d2h_ring_idx)
{
	uint16 idx;
	void *memory;
	uint32 u32, mem_sz;
	hwa_regs_t *regs;
	hwa_cpl_regs_t *cpl_regs;
	hwa_cpleng_ced_t *ced;
	uint32 cpl_ring_idx = d2h_ring_idx - BCMPCIE_D2H_MSGRING_TX_COMPLETE_IDX;

	HWA_TRACE(("%s %s ring_idx<%u> cedq depth<%u> WIring[depth<%u> size<%u>]\n",
		HWAce, name, cpl_ring_idx, cedq_ring_depth, awi_ring_depth, awi_size));

	HWA_ASSERT(cpl_ring_idx < HWA_CPLENG_TOT);
	HWA_ASSERT(cple_idx == cpl_ring_idx);

	// Setup locals
	regs = dev->regs;
	cpl_regs = &regs->cpl;

	// CAUTION: One CEDQ per D2H Completion common Ring

	// Verify HWAce block's structures
	HWA_ASSERT(sizeof(hwa_cpleng_ced_t) == HWA_CPLENG_CED_BYTES);

	// Allocate and initialize S2H Rx CEDQ interface
	mem_sz = cedq_ring_depth * sizeof(hwa_cpleng_ced_t);
	// Let's force to 8B alignment in case the fastdma is set.
	if ((memory = MALLOC_ALIGN(dev->osh, mem_sz, 3)) == NULL) {
		HWA_ERROR(("%s %s cedq_ring malloc size<%u> failure\n",
			HWAce, name, mem_sz));
		HWA_ASSERT(memory != (void*)NULL);
		return (hwa_cple_t*)NULL;
	}
	ASSERT(ISALIGNED(memory, 8));
	bzero(memory, mem_sz);
	HWA_TRACE(("%s %s CEDQ ring +memory[%p,%u]\n",
		HWAce, name, memory, mem_sz));
	u32 = HWA_PTR2UINT(memory);
	HWA_WR_REG_NAME(HWAce, regs, cpl, cedq[cple_idx].base, u32);
	HWA_WR_REG_NAME(HWAce, regs, cpl, cedq[cple_idx].depth, (uint32)cedq_ring_depth);
	hwa_ring_init(&cple->cedq_ring, name, cple_ring_id,
		HWA_RING_S2H, cple_ring_num, cedq_ring_depth, memory,
		&cpl_regs->cedq[cple_idx].wridx, &cpl_regs->cedq[cple_idx].rdidx);

	// Pre-build CEDs in entire S2H CEDQ Interface
	for (idx = 0; idx < cedq_ring_depth; idx++) {

		ced = HWA_RING_ELEM(hwa_cpleng_ced_t, &cple->cedq_ring, idx);

		// Setup remote and local interrupt generation per CED
		ced->host_intr_valid = 1;
		ced->fw_intr_valid   = 0; //((idx % HWA_CPLENG_CEDQ_FW_WAKEUP) == 0);
		ced->cpl_ring_id     = cpl_ring_idx; // all CEDs to same D2H ring
		ced->md_count        = 0;
		ced->md_array_addr   = 0U;

		// Runtime: wi_count, wi_array_addr need only be filled
	}

	// Complete initializing CplE SW context
	cple->cpl_ring_idx = cpl_ring_idx;
	cple->cedq_base    = (hwa_cpleng_ced_t*)memory;
	cple->aggr_max     = (HWA_PCIEIPC_WI_AGGR_CNT == 0) ? 1 : HWA_PCIEIPC_WI_AGGR_CNT;

	// Allocate and initialize AWI array circular ring
	mem_sz = awi_ring_depth * awi_size;
	// Let's force to 8B alignment in case the fastdma is set.
	if ((memory = MALLOC_ALIGN(dev->osh, mem_sz, 3)) == NULL) {
		HWA_ERROR(("%s %s AWI array malloc size<%u> failure\n",
			HWAce, name, mem_sz));
		HWA_ASSERT(memory != (void*)NULL);
		return (hwa_cple_t*)NULL;
	}
	ASSERT(ISALIGNED(memory, 8));
	bzero(memory, mem_sz);
	HWA_TRACE(("%s %s AWI array +memory[%p,%u]>\n",
		HWAce, name, memory, mem_sz));

	bcm_ring_init(&cple->awi_ring);

	cple->awi_base  = memory;         // AWI array memory
	cple->awi_depth = awi_ring_depth; // AWI ring array depth
	cple->awi_size  = awi_size;       // size of an ACWI in the ring
	cple->awi_pend  = 0;              // number of pending AWI
	cple->awi_comm  = awi_commit;     // pending AWI flush threshold for commit

	// Setup one AWI for immediate use, with wi_entry identifying next entry

	cple->wi_added  = 0;
	cple->wi_entry  = 0; // next entry is the 0th position in AWI
	cple->awi_xfer  = memory; // base of list of AWI to be xfered using a CED

	// Pre-allocate an AWI entry and advance WR to AWI array index 1
	cple->awi_entry = bcm_ring_prod(&cple->awi_ring, cple->awi_depth);
	cple->awi_curr  = HWA_CPLE_AWI_CURR(cple);
	cple->awi_free  = bcm_ring_prod_avail(&cple->awi_ring, cple->awi_depth);
	// max available is awi_ring_depth - 1, and 1 in use
	HWA_ASSERT(cple->awi_free == (awi_ring_depth - 1 - 1));

	cple->cedq_idx = cple_idx; // pair the wi array buffer to cedq

	return cple;

} // _hwa_cple_attach

#else /* !HWA_CPLE_USE_CED */

static INLINE void
__hwa_cple_refresh(hwa_cple_t *cple)
{
	bcm_ring_t ring;

	HWA_FTRACE(HWAce);

	// Prepare locals
	bcm_ring_init(&ring);

	hwa_ring_prod_get(&cple->awi_ring); // Sync SW state RD from HWA register
	ring.read = cple->awi_ring.state.read;
	ring.write = cple->awi_entry + 1;

	cple->awi_free = bcm_ring_prod_avail(&ring, cple->awi_ring.depth);

	HWA_TRACE(("%s CPLE<%u> free<%u>\n",
		HWAce, cple->cpl_ring_idx, cple->awi_free));
} // __hwa_cple_refresh

static INLINE void * // Allocate a ACWI
__hwa_cple_allocate(hwa_cple_t *cple, const hwa_cple_refresh_req_t refresh_req)
{
	HWA_ASSERT(cple->awi_curr == HWA_CPLE_AWI_NONE);

	// Refresh free AWIs by recyling CEDs consumed by HWA
	if ((cple->awi_free == 0) | (refresh_req == HWA_CPLE_REFRESH_SYNC)) {
		__hwa_cple_refresh(cple);
	}

	// No free aggregate WI after an refresh
	if (cple->awi_free == 0) {
		HWA_TRACE(("%s CPLE<%u> allocate failure\n", HWAce, cple->cpl_ring_idx));
		HWA_STATS_EXPR(cple->awi_full_count++);
		return HWA_CPLE_AWI_NONE;
	}

	// Allocate a new AWI
	cple->awi_entry = (cple->awi_entry + 1) % cple->awi_ring.depth;
	cple->awi_curr = HWA_CPLE_AWI_CURR(cple);
	cple->awi_free--;

	HWA_ASSERT(cple->awi_entry < cple->awi_ring.depth);

	// Prepare the new AWI for WI addition
	cple->wi_entry = 0;

	HWA_TRACE(("%s CPLE<%u> allocate AWI<%p:%u> free<%u>\n", HWAce,
		cple->cpl_ring_idx, cple->awi_curr, cple->awi_entry, cple->awi_free));

	return cple->awi_curr;

} // __hwa_cple_allocate

static INLINE void * // Prepare space in an aggregate work item
__hwa_cple_prepare(hwa_cple_t *cple)
{
	if (cple->awi_curr == HWA_CPLE_AWI_NONE) {
		return __hwa_cple_allocate(cple, HWA_CPLE_REFRESH_SYNC);
	}

	return cple->awi_curr;

} // __hwa_cple_prepare

static INLINE void // Post a AWI to the AWI S2H Interface
__hwa_cple_flush(hwa_cple_t *cple)
{
	hwa_ring_t *awi_ring;

	awi_ring = &cple->awi_ring;

	HWA_ASSERT(hwa_ring_is_full(awi_ring) == FALSE);
	HWA_ASSERT(cple->wi_added);

	HWA_STATS_EXPR(cple->awi_xfer_count += cple->awi_pend);

	hwa_ring_prod_upd(awi_ring, cple->awi_pend, TRUE);

	HWA_TRACE(("%s CPLE<%u> AWI xfer count<%u>\n",
		HWAce, cple->cpl_ring_idx, cple->awi_pend));

	cple->awi_pend = 0;
	cple->wi_added = 0;

} // __hwa_cple_flush

static INLINE void // Check whether CED must be committed
__hwa_cple_commit(hwa_cple_t *cple, const hwa_cple_commit_req_t commit_req)
{
	HWA_TRACE(("%s commit<%u> CPLE<%u> WI entry<%u> added<%u>"
		" AWI curr<%p:%u> free<%u> pend<%u>\n",
		HWAce, commit_req, cple->cpl_ring_idx, cple->wi_entry, cple->wi_added,
		cple->awi_curr, cple->awi_entry, cple->awi_free,
		cple->awi_pend));

	HWA_ASSERT(cple->wi_added != 0);
	HWA_ASSERT(cple->awi_entry < cple->awi_ring.depth);

	// Determine whether a lazy or forced commit is to be performed

	if (commit_req == HWA_CPLE_COMMIT_LAZY) {

		// Update wi_entry and lazy commit on WI add path
		cple->wi_entry++; // new wi added into an aggregate

		if (cple->wi_entry >= cple->aggr_max) { // current AWI is full
			cple->awi_pend++; // increment num AWI that are pending flush
			cple->awi_curr = HWA_CPLE_AWI_NONE;

			// Check whether we need to commit the current CED
			if ((cple->awi_pend >= cple->awi_comm) // over commit threshold
			    | (cple->awi_free == 0) // no more free AWIs
			    | ((cple->awi_entry + 1) >= cple->awi_ring.depth)) // wrap around
			{
				goto commit_ced; // sync refresh
			}

			// Allocate a new AWI and prepare for next WI addition
			cple->awi_curr = __hwa_cple_allocate(cple, HWA_CPLE_REFRESH_SYNC);
		}

		return; // lazy path

	}

commit_ced: // Post CED due to threshold, wrap, no free AWI, or SYNC commit req

#if defined(SBTOPCIE_INDICES)
	if (cple->cpl_ring_idx == HWA_CPLENG_TX) {
		hwa_sync_flowring_read_ptrs(hwa_dev->pciedev);
	}
#endif /* SBTOPCIE_INDICES */

	__hwa_cple_flush(cple);

	// Lazily allocate a new AWI and prepare it for WI additions
	if (cple->awi_curr == HWA_CPLE_AWI_NONE) {
		(void *)__hwa_cple_allocate(cple, HWA_CPLE_REFRESH_LAZY);
	}

} // __hwa_cple_commit

static void
BCMATTACHFN(_hwa_cple_dettach)(hwa_dev_t *dev,
	const char *name, hwa_cple_t *cple)
{
	void *memory;
	uint32 mem_sz;

	HWA_TRACE(("%s %s detach\n", HWAce, name));

	// Free memory for local circular ring of CPL work items
	if (cple->awi_ring.memory != (void*)NULL) {
		memory = cple->awi_ring.memory;
		mem_sz = cple->awi_ring.depth * cple->awi_size;
		HWA_TRACE(("%s wi array -memory[%p,%u]\n", HWAce, memory, mem_sz));
		MFREE(dev->osh, memory, mem_sz);
		hwa_ring_fini(&cple->awi_ring);
	}

	memset(cple, 0, sizeof(*cple));

} // _hwa_cple_dettach

static hwa_cple_t *
BCMATTACHFN(_hwa_cple_attach)(hwa_dev_t *dev, const char *name,
	hwa_cple_t *cple, hwa_cpleng_idx_t cple_idx,
	uint16 cedq_ring_depth, uint32 cple_ring_id, uint32 cple_ring_num,
	uint16 awi_ring_depth, uint16 awi_size, uint32 awi_commit,
	uint32 d2h_ring_idx)
{
	void *memory;
	uint32 u32, mem_sz;
	hwa_regs_t *regs;
	hwa_cpl_regs_t *cpl_regs;
	uint32 cpl_ring_idx = d2h_ring_idx - BCMPCIE_D2H_MSGRING_TX_COMPLETE_IDX;

	HWA_TRACE(("%s %s ring_idx<%u> WIring[depth<%u> size<%u>]\n",
		HWAce, name, cpl_ring_idx, awi_ring_depth, awi_size));

	HWA_ASSERT(cpl_ring_idx < HWA_CPLENG_TOT);
	HWA_ASSERT(cple_idx == cpl_ring_idx);

	// Setup locals
	regs = dev->regs;
	cpl_regs = &regs->cpl;

	// Complete initializing CplE SW context
	cple->cpl_ring_idx = cpl_ring_idx;
	cple->aggr_max     = (HWA_PCIEIPC_WI_AGGR_CNT == 0) ? 1 : HWA_PCIEIPC_WI_AGGR_CNT;

	// Allocate and initialize AWI array circular ring
	mem_sz = awi_ring_depth * awi_size;
	// Let's force to 8B alignment in case the fastdma is set.
	if ((memory = MALLOC_ALIGN(dev->osh, mem_sz, 3)) == NULL) {
		HWA_ERROR(("%s %s AWI array malloc size<%u> failure\n",
			HWAce, name, mem_sz));
		HWA_ASSERT(memory != (void*)NULL);
		return (hwa_cple_t*)NULL;
	}
	ASSERT(ISALIGNED(memory, 8));
	bzero(memory, mem_sz);
	HWA_TRACE(("%s %s AWI array +memory[%p,%u]>\n",
		HWAce, name, memory, mem_sz));
	u32 = HWA_PTR2UINT(memory);
	HWA_WR_REG_NAME(HWAce, regs, cpl, cwiq[cple_idx].base, u32);
	HWA_WR_REG_NAME(HWAce, regs, cpl, cwiq[cple_idx].depth, (uint32)awi_ring_depth);
	hwa_ring_init(&cple->awi_ring, name, cple_ring_id,
		HWA_RING_S2H, cple_ring_num, awi_ring_depth, memory,
		&cpl_regs->cwiq[cple_idx].wridx, &cpl_regs->cwiq[cple_idx].rdidx);

	cple->awi_size  = awi_size;       // size of an ACWI in the ring
	cple->awi_pend  = 0;              // number of pending AWI
	cple->awi_comm  = awi_commit;     // pending AWI flush threshold for commit

	// Setup one AWI for immediate use, with wi_entry identifying next entry
	cple->wi_added  = 0;
	cple->wi_entry  = 0; // next entry is the 0th position in AWI

	// Pre-allocate an AWI entry
	cple->awi_entry = 0;
	cple->awi_curr  = HWA_CPLE_AWI_CURR(cple);
	// max available is awi_ring_depth - 1, and 1 in use
	cple->awi_free  = (awi_ring_depth - 1 - 1);

	return cple;

} // _hwa_cple_attach

#endif /* !HWA_CPLE_USE_CED */

void // HWAce: Cleanup/Free resources used by HWA2b and HWA4b CpleEng blocks
BCMATTACHFN(hwa_cpleng_detach)(hwa_cpleng_t *cpleng)
{
	hwa_dev_t *dev;
#ifdef RXCPL4
	uint32 i;
#endif

	HWA_FTRACE(HWAce);

	if (cpleng == (hwa_cpleng_t*)NULL)
		return;

	// Audit pre-conditions
	dev = HWA_DEV(cpleng);

	_hwa_cple_dettach(dev, "TXC", &cpleng->txcple);
#ifdef RXCPL4
	for (i = 0; i < 4; i++) {
		_hwa_cple_dettach(dev, "RXC", &cpleng->rxcple[i]);
	}
#else
	_hwa_cple_dettach(dev, "RXC", &cpleng->rxcple);
#endif

	if (cpleng->cplintr) {
		MFREE(dev->osh, cpleng->cplintr,
			HWA_CPLENG_QUEUES_MAX(dev->corerev) * sizeof(hwa_cplintr_t));
		cpleng->cplintr = NULL;
	}

} // hwa_cpleng_detach

hwa_cpleng_t * // HWAce: Allocate resources for HWA2b and HWA4b cpleng blocks
BCMATTACHFN(hwa_cpleng_attach)(hwa_dev_t *dev)
{
	hwa_cple_t *cple;
	hwa_cpleng_t *cpleng;
	hwa_cplintr_t *cplintr;
	hwa_regs_t *regs;
	uint32 cap1;
	int txcpl_wi_size;
#ifdef RXCPL4
	uint32 i;
#endif

	HWA_FTRACE(HWAce);

	// Audit pre-conditions
	HWA_AUDIT_DEV(dev);

	cpleng = &dev->cpleng;
	regs = dev->regs;

	// Verify HWA CplEngine block's structures

	HWA_ASSERT(sizeof(hwa_cpleng_ced_t) == HWA_CPLENG_CED_BYTES);

	// Confirm HWA Completion Engine Capabilities agains Generics
	cap1 = HWA_RD_REG_NAME(HWAce, regs, top, hwahwcap1);
	BCM_REFERENCE(cap1);

	// Allow upto 4 RxCpl rings, for per AccessCategory RxPath.
	// Currently, only one RxCompletion ring is instantiated in DHD.

	// DHD instantiates two D2H Completion rings, one for Tx and one for Rx
	HWA_TRACE(("%s HWA_CPLENG_QUEUES_MAX [H:%u S:%u]\n",
		HWAce, BCM_GBF(cap1, HWA_TOP_HWAHWCAP1_MAXHOSTRINGS2B4B),
		HWA_CPLENG_QUEUES_MAX(dev->corerev)));

	txcpl_wi_size = (HWA_PCIEIPC_WI_AGGR_CNT == 0) ?
		HWA_TXCPLE_CWI_BYTES : HWA_TXCPLE_ACWI_BYTES;

	dev->txcpln_type = HWA_TXCPLN_CWI;
#if defined(BCM_PCAP)
	extern char rstr_pcap_enable[];
	/* PCAP feature needs to use extended TXCPL work item */
	int pcap = 0;

	if (getvar(NULL, rstr_pcap_enable) != NULL) {
		pcap = getintvar(NULL, rstr_pcap_enable);
		printf("%s: PCAP enable in nvram = %d\n", __FUNCTION__,	pcap);
	} else {
#if defined(WL_EAP_AP)
		/* Enable PCAP for EAP FW by default */
		pcap = 1;
#endif /* WL_EAP_AP */
	}

	if (pcap != 0) {
		txcpl_wi_size = (HWA_PCIEIPC_WI_AGGR_CNT == 0) ?
			HWA_TXCPLE_EWI_BYTES : HWA_TXCPLE_AEWI_BYTES;
		dev->txcpln_type = HWA_TXCPLN_EWI;
	}
#endif /* BCM_PCAP */

	HWA_ASSERT(sizeof(hwa_txcple_acwi_t) == HWA_TXCPLE_ACWI_BYTES);
	HWA_ASSERT(sizeof(hwa_txcple_aewi_t) == HWA_TXCPLE_AEWI_BYTES);

	cple = _hwa_cple_attach(dev, "TXC", &cpleng->txcple,
			HWA_CPLENG_TX, HWA_TXCPLE_CEDQ_RING_DEPTH,
			HWA_TXCPLE_ID, HWA_TXCPLE_WI_S2H_RINGNUM,
			HWA_TXCPLE_ACWI_RING_DEPTH, txcpl_wi_size,
			((HWA_PCIEIPC_WI_AGGR_CNT == 0) ?
			(HWA_TXCPLE_FLUSH_THRESHOLD * 4) : HWA_TXCPLE_FLUSH_THRESHOLD),
			BCMPCIE_D2H_RING_IDX(BCMPCIE_D2H_MSGRING_TX_COMPLETE));
	if (cple == (NULL)) {
		HWA_ERROR(("%s TXCPLE attach failure\n", HWA2b));
		goto failure;
	}

	// Presently only one Rx Completion Ring is supported by DHD/Runner
	// HWA has the capability to support 4 RX CEDQ rings for Rx - one per AC
	HWA_ASSERT(sizeof(hwa_rxcple_acwi_t) == HWA_RXCPLE_ACWI_BYTES);
#ifdef RXCPL4
	for (i = 0; i < 4; i++) {
		cple = _hwa_cple_attach(dev, "RXC", &cpleng->rxcple[i],
			HWA_CPLENG_RX + i, HWA_RXCPLE_CEDQ_RING_DEPTH,
			HWA_RXCPLE_ID, HWA_RXCPLE_WI_S2H_RINGNUM,
			HWA_RXCPLE_ACWI_RING_DEPTH,
			((HWA_PCIEIPC_WI_AGGR_CNT == 0) ?
			HWA_RXCPLE_CWI_BYTES : HWA_RXCPLE_ACWI_BYTES),
			((HWA_PCIEIPC_WI_AGGR_CNT == 0) ?
			(HWA_RXCPLE_FLUSH_THRESHOLD * 4) : HWA_RXCPLE_FLUSH_THRESHOLD),
			BCMPCIE_D2H_RING_IDX(BCMPCIE_D2H_MSGRING_RX_COMPLETE) + i);
		if (cple == (NULL)) {
			HWA_ERROR(("%s RXCPLE attach failure\n", HWA2b));
			goto failure;
		}
	}
#else
	cple = _hwa_cple_attach(dev, "RXC", &cpleng->rxcple,
	           HWA_CPLENG_RX, HWA_RXCPLE_CEDQ_RING_DEPTH,
	           HWA_RXCPLE_ID, HWA_RXCPLE_WI_S2H_RINGNUM,
	           HWA_RXCPLE_ACWI_RING_DEPTH,
	           ((HWA_PCIEIPC_WI_AGGR_CNT == 0) ? HWA_RXCPLE_CWI_BYTES : HWA_RXCPLE_ACWI_BYTES),
	           ((HWA_PCIEIPC_WI_AGGR_CNT == 0) ?
	               (HWA_RXCPLE_FLUSH_THRESHOLD * 4) : HWA_RXCPLE_FLUSH_THRESHOLD),
	           BCMPCIE_D2H_RING_IDX(BCMPCIE_D2H_MSGRING_RX_COMPLETE));
	if (cple == (NULL)) {
		HWA_ERROR(("%s RXCPLE attach failure\n", HWA2b));
		goto failure;
	}
#endif /* RXCPL4 */

	cpleng->ring_addr = hwa_axi_addr(dev, HWA_AXI_CPLE_RING_CONTEXTS);

	HWA_TRACE(("%s axi ring_addr<0x%08x>\n", HWAce, cpleng->ring_addr));

	cplintr = MALLOCZ(dev->osh,
		HWA_CPLENG_QUEUES_MAX(dev->corerev) * sizeof(hwa_cplintr_t));
	if (cplintr == NULL) {
		HWA_ERROR(("%s cplintr alloc failure\n", HWAce));
		goto failure;
	}

	// Store the CPLE interrupt register address which is used in hwa_sw_doorbell_request()
	cplintr[0].addrlo = &regs->common.cplintraddrlo;
	cplintr[0].addrhi = &regs->common.cplintraddrhi;
	cplintr[0].val = &regs->common.cplintrval;

	cplintr[1].addrlo = &regs->common.cplintraddrlo1;
	cplintr[1].addrhi = &regs->common.cplintraddrhi1;
	cplintr[1].val = &regs->common.cplintrval1;

	cplintr[2].addrlo = &regs->common.cplintraddrlo2;
	cplintr[2].addrhi = &regs->common.cplintraddrhi2;
	cplintr[2].val = &regs->common.cplintrval2;

	cplintr[3].addrlo = &regs->common.cplintraddrlo3;
	cplintr[3].addrhi = &regs->common.cplintraddrhi3;
	cplintr[3].val = &regs->common.cplintrval3;

	cplintr[4].addrlo = &regs->common.cplintraddrlo4;
	cplintr[4].addrhi = &regs->common.cplintraddrhi4;
	cplintr[4].val = &regs->common.cplintrval4;

	if (HWAREV_IS(dev->corerev, 135)) {
		cplintr[5].addrlo = &regs->common.cplintraddrlo5;
		cplintr[5].addrhi = &regs->common.cplintraddrhi5;
		cplintr[5].val = &regs->common.cplintrval5;

		cplintr[6].addrlo = &regs->common.cplintraddrlo6;
		cplintr[6].addrhi = &regs->common.cplintraddrhi6;
		cplintr[6].val = &regs->common.cplintrval6;

		cplintr[7].addrlo = &regs->common.cplintraddrlo7;
		cplintr[7].addrhi = &regs->common.cplintraddrhi7;
		cplintr[7].val = &regs->common.cplintrval7;

		cplintr[8].addrlo = &regs->common.cplintraddrlo8;
		cplintr[8].addrhi = &regs->common.cplintraddrhi8;
		cplintr[8].val = &regs->common.cplintrval8;

		cplintr[9].addrlo = &regs->common.cplintraddrlo9;
		cplintr[9].addrhi = &regs->common.cplintraddrhi9;
		cplintr[9].val = &regs->common.cplintrval9;
	}

	cpleng->cplintr = cplintr;

#ifdef HWA_PKTPGR_RXCPLE_CWI_USE_PSPL
	spktq_init(&cpleng->rxcple_cwi_q, PKTQ_LEN_MAX);
#endif

	return cpleng;

failure:
	hwa_cpleng_detach(cpleng);
	HWA_WARN(("%s attach failure\n", HWAce));

	return ((hwa_cpleng_t*)NULL);

} // hwa_cpleng_attach

int // HWA2b and HWA4b configuration and initialization
hwa_cpleng_init(hwa_cpleng_t *cpleng)
{
	uint32 u32;
#ifdef RXCPL4
	uint32 idx;
#endif
	hwa_dev_t *dev;
	hwa_regs_t *regs;
	pcie_ipc_rings_t *pcie_ipc_rings;
	pcie_ipc_ring_mem_t *pcie_ipc_ring_mem;
	hwa_cpleng_ring_t cpleng_ring;
	uint32 *sys_mem;
	hwa_mem_addr_t axi_mem_addr;

	HWA_FTRACE(HWAce);

	// Audit pre-conditions
	dev = HWA_DEV(cpleng);
	HWA_ASSERT(dev->pcie_ipc_rings != (pcie_ipc_rings_t*)NULL);
	HWA_ASSERT((dev->pcie_ipc->hcap1 &
		(PCIE_IPC_HCAP1_HWA_TXCPL_IDMA | PCIE_IPC_HCAP1_HWA_RXCPL_IDMA)) != 0);

	// Check initialization.
	if (dev->inited)
		return HWA_SUCCESS;

	// Setup locals
	regs = dev->regs;
	pcie_ipc_rings = dev->pcie_ipc_rings;
	sys_mem = &cpleng_ring.u32[0];

	u32 = HWA_RD_REG_NAME(HWAce, regs, cpl, cpl_dma_config);
	HWA_TRACE(("%s cpl_dma_config numcompletionworkitem<%u>\n",
		HWAce, BCM_GBF(u32, HWA_CPL_CPL_DMA_CONFIG_NUMCOMPLETIONWORKITEM)));

	// Current D2H CPL Ring order:
	// D2H_TXCPL = 0, D2H_RXCPL = 1.
	// To make sure correct read index for TXCPL. Need to configured TxCpl offset to 0.
	u32 = BCM_CBF(u32, HWA_CPL_CPL_DMA_CONFIG_TXCPLRINGOFFSET);
	HWA_WR_REG_NAME(HWAce, regs, cpl, cpl_dma_config, u32);

	//        how WR index is updated in host RD index arrays.

	// Setup base addresses of indices arrays in host memory
	u32 = HADDR64_LO(pcie_ipc_rings->d2h_wr_haddr64)
		+ HWA_CPLENG_RING_RDWR_BASE_OFFSET;
	HWA_WR_REG_NAME(HWAce, regs, cpl, host_wridx_addr_l, u32);
	HWA_WR_REG_NAME(HWAce, regs, cpl, host_wridx_addr_h,
		HWA_HOSTADDR64_HI32(HADDR64_HI(pcie_ipc_rings->d2h_wr_haddr64)));

	// NotPCIE = TCM and HWA. Coherent = PCIE and TCM, AddrExt = None
	u32 = (0U
		// PCIE as Src/Dest: NotPcie = 0, Coh = host, AddrExt = 0
		// | BCM_SBIT(HWA_CPL_DMA_DESC_TEMPLATE_CPL_DMAPCIEDESCTEMPLATENOTPCIE)
		| BCM_SBF(dev->host_coherency,
		          HWA_CPL_DMA_DESC_TEMPLATE_CPL_DMAPCIEDESCTEMPLATECOHERENT)
		| BCM_SBF(0U, HWA_CPL_DMA_DESC_TEMPLATE_CPL_DMAPCIEDESCTEMPLATEADDREXT)
		// Dngl TCM as Src/Dst: NotPcie = 1, Coh = 1, AddrExt = 0
		| BCM_SBIT(HWA_CPL_DMA_DESC_TEMPLATE_CPL_DMATCMDESCTEMPLATENOTPCIE)
		| BCM_SBIT(HWA_CPL_DMA_DESC_TEMPLATE_CPL_DMATCMDESCTEMPLATECOHERENT)
		| BCM_SBF(0U,
		          HWA_CPL_DMA_DESC_TEMPLATE_CPL_DMATCMPCIEDESCTEMPLATEADDREXT)
		| BCM_SBIT(HWA_CPL_DMA_DESC_TEMPLATE_CPL_DMAHWADESCTEMPLATENOTPCIE)
		// non DMA direct AXI transfer of CPL WR index update to host memory
		| BCM_SBF(dev->host_coherency,
		          HWA_CPL_DMA_DESC_TEMPLATE_CPL_NONDMAHOSTWRIDTEMPLATECOHERENT)
		| 0U);
	HWA_WR_REG_NAME(HWAce, regs, cpl, dma_desc_template_cpl, u32);

	// Single D2H TxCpl common ring serves multiple MAC cores
	pcie_ipc_ring_mem =
		HWA_UINT2PTR(pcie_ipc_ring_mem_t, pcie_ipc_rings->ring_mem_daddr32)
		+ BCMPCIE_D2H_MSGRING_TX_COMPLETE;

	HWA_ASSERT(pcie_ipc_ring_mem->id == BCMPCIE_D2H_MSGRING_TX_COMPLETE);
	HWA_ASSERT(((pcie_ipc_ring_mem->item_type == MSGBUF_WI_CWI) &&
		(pcie_ipc_ring_mem->item_size == HWA_TXCPLE_CWI_BYTES)) ||
		((pcie_ipc_ring_mem->item_type == MSGBUF_WI_ACWI) &&
		(pcie_ipc_ring_mem->item_size == HWA_TXCPLE_ACWI_BYTES)) ||
		((pcie_ipc_ring_mem->item_type == MSGBUF_WI_EWI) &&
		(pcie_ipc_ring_mem->item_size == HWA_TXCPLE_EWI_BYTES)) ||
		((pcie_ipc_ring_mem->item_type == MSGBUF_WI_AEWI) &&
		(pcie_ipc_ring_mem->item_size == HWA_TXCPLE_AEWI_BYTES)));

	memset(&cpleng_ring, 0, sizeof(cpleng_ring));

	cpleng_ring.base_addr_hi   =
		HWA_HOSTADDR64_HI32(HADDR64_HI(pcie_ipc_ring_mem->haddr64));
	cpleng_ring.base_addr_lo   = HADDR64_LO(pcie_ipc_ring_mem->haddr64);
	cpleng_ring.wr_index       = 0;
	cpleng_ring.rd_index       = 0;
	cpleng_ring.element_sz     = pcie_ipc_ring_mem->item_size;
	cpleng_ring.depth          = pcie_ipc_ring_mem->max_items;
	cpleng_ring.seqnum_enable  = FALSE;
	cpleng_ring.aggr_mode	   = (dev->wi_aggr_cnt > 0);
	cpleng_ring.pkts_per_aggr  = dev->wi_aggr_cnt/2;
	cpleng_ring.intraggr_count = HWA_TXCPLE_INTRAGGR_COUNT;
	cpleng_ring.intraggr_tmout = HWA_TXCPLE_INTRAGGR_TMOUT;
	// Compact WI do not have seqnum: seqnum_start, seqnum_offset, seqnum_width

	// The M2M DMA burst length is 512, set max_aggr_num according to the item size
	if (HWAREV_GE(dev->corerev, 136)) {
		cpleng_ring.max_aggr_num = 512 / pcie_ipc_ring_mem->item_size;
	}

	// Flush Tx Completion ring configuration to HWA AXI memory
	axi_mem_addr = HWA_TABLE_ADDR(hwa_cpleng_ring_t, cpleng->ring_addr,
	                                  HWA_CPLENG_TX);
	HWA_WR_MEM32(HWA4b, hwa_cpleng_ring_t, axi_mem_addr, sys_mem);

	// Single D2H RxCpl common ring serves multiple MAC cores
	pcie_ipc_ring_mem =
		HWA_UINT2PTR(pcie_ipc_ring_mem_t, pcie_ipc_rings->ring_mem_daddr32)
		+ BCMPCIE_D2H_MSGRING_RX_COMPLETE;

	HWA_ASSERT(pcie_ipc_ring_mem->id == BCMPCIE_D2H_MSGRING_RX_COMPLETE);
	HWA_ASSERT(((pcie_ipc_ring_mem->item_type == MSGBUF_WI_CWI) &&
		(pcie_ipc_ring_mem->item_size == HWA_RXCPLE_CWI_BYTES)) ||
		((pcie_ipc_ring_mem->item_type == MSGBUF_WI_ACWI) &&
		(pcie_ipc_ring_mem->item_size == HWA_RXCPLE_ACWI_BYTES)));

#ifdef RXCPL4
	for (idx = 0; idx < 4; idx++, pcie_ipc_ring_mem++) {
		memset(&cpleng_ring, 0, sizeof(cpleng_ring));

		cpleng_ring.base_addr_hi   =
			HWA_HOSTADDR64_HI32(HADDR64_HI(pcie_ipc_ring_mem->haddr64));
		cpleng_ring.base_addr_lo   = HADDR64_LO(pcie_ipc_ring_mem->haddr64);
		cpleng_ring.wr_index	   = 0;
		cpleng_ring.rd_index	   = 0;
		cpleng_ring.element_sz	   = pcie_ipc_ring_mem->item_size;
		cpleng_ring.depth		   = pcie_ipc_ring_mem->max_items;
		cpleng_ring.seqnum_enable  = FALSE;
		cpleng_ring.aggr_mode	   = (dev->wi_aggr_cnt > 0);
		cpleng_ring.pkts_per_aggr  = dev->wi_aggr_cnt/2;
		cpleng_ring.intraggr_count = HWA_RXCPLE_INTRAGGR_COUNT;
		cpleng_ring.intraggr_tmout = HWA_RXCPLE_INTRAGGR_TMOUT;
		// Compact WI do not have seqnum: seqnum_start, seqnum_offset, seqnum_width

		// The M2M DMA burst length is 512, set max_aggr_num according to the item size
		if (HWAREV_GE(dev->corerev, 136)) {
			cpleng_ring.max_aggr_num = 512 / pcie_ipc_ring_mem->item_size;
		}

		// Flush Rx Completion ring configuration to HWA AXI memory
		axi_mem_addr = HWA_TABLE_ADDR(hwa_cpleng_ring_t, cpleng->ring_addr,
			(HWA_CPLENG_RX + idx));
		HWA_WR_MEM32(HWA2b, hwa_cpleng_ring_t, axi_mem_addr, sys_mem);
	}
#else
	memset(&cpleng_ring, 0, sizeof(cpleng_ring));

	cpleng_ring.base_addr_hi   =
		HWA_HOSTADDR64_HI32(HADDR64_HI(pcie_ipc_ring_mem->haddr64));
	cpleng_ring.base_addr_lo   = HADDR64_LO(pcie_ipc_ring_mem->haddr64);
	cpleng_ring.wr_index       = 0;
	cpleng_ring.rd_index       = 0;
	cpleng_ring.element_sz     = pcie_ipc_ring_mem->item_size;
	cpleng_ring.depth          = pcie_ipc_ring_mem->max_items;
	cpleng_ring.seqnum_enable  = FALSE;
	cpleng_ring.aggr_mode	   = (dev->wi_aggr_cnt > 0);
	cpleng_ring.pkts_per_aggr  = dev->wi_aggr_cnt/2;
	cpleng_ring.intraggr_count = HWA_RXCPLE_INTRAGGR_COUNT;
	cpleng_ring.intraggr_tmout = HWA_RXCPLE_INTRAGGR_TMOUT;
	// Compact WI do not have seqnum: seqnum_start, seqnum_offset, seqnum_width

	// Flush Rx Completion ring configuration to HWA AXI memory
	axi_mem_addr = HWA_TABLE_ADDR(hwa_cpleng_ring_t, cpleng->ring_addr,
	                                  HWA_CPLENG_RX);
	HWA_WR_MEM32(HWA2b, hwa_cpleng_ring_t, axi_mem_addr, sys_mem);
#endif /* RXCPL4 */

#if defined(HNDRCH)
	{
		/* RCH preparation and DMA to Host buffer headroom is offloaded to HWA */
		bool cpl_max8, rch_to_host;
		uint8 hdrm_offset;
		uint16 max_rch_sdu_cnt, bcmpcie_rxcple_rch_size;
		uint16 rxcpl_data_offset;

		rch_to_host = FALSE;

		/* Get RCH capabilities */
		bcm_rxcpl_info_get_rch_info(&rch_to_host, &max_rch_sdu_cnt,
			&bcmpcie_rxcple_rch_size, &rxcpl_data_offset);

		if (rch_to_host) {
#if defined(HNDRCH_HW)
			if (g_rch_hw_en) {
				/* starting offset of RCH in host buffer headroom */
				hdrm_offset = bcmpcie_rxcple_rch_size / 4;

				/* Max's SDU's in an RCH. Supports only 4 or 8. */
				if (max_rch_sdu_cnt == 8) {
					cpl_max8 = TRUE;
				} else {
					ASSERT(max_rch_sdu_cnt == 4);
					cpl_max8 = FALSE;
				}

				u32 = (0U
					| BCM_SBF(rxcpl_data_offset,
						HWA_CPL_RCH_CONFIG_RCH_DATA_OFFSET)
				        | BCM_SBF(cpl_max8, HWA_CPL_RCH_CONFIG_RCH_CPL_MAX8)
				        | BCM_SBF(0x1, HWA_CPL_RCH_CONFIG_RCH_CPL_COMMONBIT64)
					| BCM_SBF(hdrm_offset, HWA_CPL_RCH_CONFIG_RCH_HDRM_OFFSET)
					| 0U);
				HWA_WR_REG_NAME(HWAce, regs, cpl, rch_config, u32);

				/* Set Host coherency for RCH DMA */
				u32 = HWA_RD_REG_NAME(HWAce, regs, cpl, rch_dma_ctrl);
				u32 = BCM_CBF(u32, HWA_CPL_RCH_DMA_CTRL_TEMPLATE_COHERENT)
					| BCM_SBF(hwa_dev->host_coherency,
					HWA_CPL_RCH_DMA_CTRL_TEMPLATE_COHERENT);
				HWA_WR_REG_NAME(HWAce, regs, cpl, rch_dma_ctrl, u32);

				// found. Suspect 6718A0 (corerev 136+) core0 has a HW issue
				// with dma channel 13, used by buf4/buf5 DMA, causing
				// hwa_pktpgr_dump_and_halt. Disable rch buf4/buf5 DMA for Rx0
				// and instead capture dma channel 9 (Rx) errors for buf3 of
				// Rx0 via the data capture block.
				if (HWAREV_GE(dev->corerev, 136)) {
					HWA_WR_REG_NAME(HWAce, regs, cpl, rch_dma_ctrl1, 0);

					// DATACAPTURECTRL::DMAERRORMSG[31:27] = 1_1000b:
					// bit[31] = 1 (Rx), bit[30:27] = 8 (0-based idx of
					// DMA channel 9)
					HWA_WR_REG_NAME(HWAce, regs, common, datacapturectrl,
						0xc0000000);
				}

				/* Enable RCH generation in HWA per core will be done at
				 * hwa_pktpgr_init
				 */
			} else
#endif /* HNDRCH_HW */
			{
				BCM_REFERENCE(hdrm_offset);
				BCM_REFERENCE(cpl_max8);
#if defined(HWA_PRX_BUILD)
				if (g_prx_en) {
					HWA_ASSERT(max_rch_sdu_cnt == HWA_PP_PKT_FRAGINFO_MAX);
				}
#endif
			}
		}
	}
#endif /* HNDRCH */

	return HWA_SUCCESS;

} // hwa_cpleng_init

void // HWA2b and HWA4b deinitialization
hwa_cpleng_deinit(hwa_cpleng_t *cpleng)
{
}

void // HWA2b and HWA4b status
hwa_cpleng_status(hwa_cpleng_t *cpleng, struct bcmstrbuf *b)
{
	uint32 u32;
#ifdef RXCPL4
	uint32 idx;
#endif
	hwa_dev_t *dev;
	hwa_regs_t *regs;
	uint32 *sys_mem;
	hwa_mem_addr_t axi_mem_addr;
	hwa_cpleng_ring_t cpleng_ring;

	HWA_FTRACE(HWAce);

	// Audit pre-conditions
	dev = HWA_DEV(cpleng);

	// Setup locals
	regs = dev->regs;
	sys_mem = &cpleng_ring.u32[0];

	u32 = HWA_RD_REG_NAME(HWAce, regs, cpl, ce_sts);
	HWA_BPRINT(b, "%s ce_sts state<%u> stop<%u>\n", HWAce,
		BCM_GBF_REV(u32, HWA_CPL_CE_STS_ENGINESTATE, dev->corerev),
		BCM_GBF(u32, HWA_CPL_CE_STS_ENGINESTOPREASON));

	u32 = HWA_RD_REG_NAME(HWAce, regs, cpl, ce_bus_err);
	HWA_BPRINT(b, "%s ce_bus_err cedq<%u> md<%u> cw<%u> md_item<%u>\n", HWAce,
		BCM_GBF(u32, HWA_CPL_CE_BUS_ERR_CEDQNUM),
		BCM_GBF(u32, HWA_CPL_CE_BUS_ERR_MDERROR),
		BCM_GBF(u32, HWA_CPL_CE_BUS_ERR_CWERROR),
		BCM_GBF(u32, HWA_CPL_CE_BUS_ERR_ITEMNUM));

	// Fetch the WR and RD index of the D2H PCIE Tx Completion common ring
	axi_mem_addr = HWA_TABLE_ADDR(hwa_cpleng_ring_t, cpleng->ring_addr,
	                                  HWA_CPLENG_TX);
	HWA_RD_MEM32(HWA4b, hwa_cpleng_ring_t, axi_mem_addr, sys_mem);
	HWA_BPRINT(b, "%s cedq<%u> WR<%u> RD<%u>\n",
		HWA4b, HWA_CPLENG_TX, cpleng_ring.wr_index, cpleng_ring.rd_index);

	// Fetch the WR and RD index of the D2H PCIE Rx Completion common ring
#ifdef RXCPL4
	for (idx = 0; idx < 4; idx++) {
		axi_mem_addr = HWA_TABLE_ADDR(hwa_cpleng_ring_t, cpleng->ring_addr,
		                                  (HWA_CPLENG_RX + idx));
		HWA_RD_MEM32(HWA2b, hwa_cpleng_ring_t, axi_mem_addr, sys_mem);
		HWA_BPRINT(b, "%s cedq<%u> WR<%u> RD<%u>\n",
			HWA2b, HWA_CPLENG_RX + idx, cpleng_ring.wr_index,
			cpleng_ring.rd_index);
	}
#else
	axi_mem_addr = HWA_TABLE_ADDR(hwa_cpleng_ring_t, cpleng->ring_addr,
	                                  HWA_CPLENG_RX);
	HWA_RD_MEM32(HWA2b, hwa_cpleng_ring_t, axi_mem_addr, sys_mem);
	HWA_BPRINT(b, "%s cedq<%u> WR<%u> RD<%u>\n",
		HWA2b, HWA_CPLENG_RX, cpleng_ring.wr_index, cpleng_ring.rd_index);
#endif

} // hwa_cpleng_status

// HWA2b and HWA4b statistics collection
static void _hwa_cpleng_stats_dump(hwa_dev_t *dev, uintptr buf, uint32 cedq);

void // Print the common or queue statistics for HWA2b and 4b CplEngines
BCMPAGEABLEFN(_hwa_cpleng_stats_dump)(hwa_dev_t *dev, uintptr buf, uint32 cple_idx)
{
	hwa_cpleng_t *cpleng = &dev->cpleng;
	struct bcmstrbuf *b = (struct bcmstrbuf *)buf;

	if (cple_idx == ~0U) {
		// Dump statistics common across all CPLE rings
		hwa_cpleng_common_stats_t *common_stats = &cpleng->common_stats;
		HWA_BPRINT(b, "%s statistics stall dma<%u> duration dma<%u>\n",
			HWAce, common_stats->num_stalls_dma, common_stats->dur_dma_busy);
	} else {
		// Dump per CPLE ring statistics
		hwa_cpleng_ring_stats_t *ring_stats = &cpleng->ring_stats[cple_idx];
		HWA_BPRINT(b, "%s statistics queue<%u> completions<%u> interrupts<%u>\n"
			"+ aggr[cnt<%u> touts<%u>] explicit[fw<%u> host<%u>] stalls<%u>\n",
			HWAce, cple_idx,
			ring_stats->num_completions, ring_stats->num_interrupts,
			ring_stats->num_aggr_counts, ring_stats->num_aggr_tmouts,
			ring_stats->num_expl_fw_intr, ring_stats->num_expl_host_intr,
			ring_stats->num_host_ring_full);
	}

} //_hwa_cpleng_stats_dump

void // Query and dump block statistics for HWA2b and HWA4b CplEngines
BCMPAGEABLEFN(hwa_cpleng_stats_dump)(hwa_cpleng_t *cpleng, struct bcmstrbuf *b, uint8 clear_on_copy)
{
	uint32 cple_idx;
	hwa_dev_t *dev;
	hwa_cpleng_common_stats_t *common_stats;
	hwa_cpleng_ring_stats_t *ring_stats;

	dev = HWA_DEV(cpleng);

	common_stats = &cpleng->common_stats;
	hwa_stats_copy(dev, HWA_STATS_CPLENG_COMMON,
		HWA_PTR2UINT(common_stats), HWA_PTR2HIADDR(common_stats),
		/* num_sets */ 1, clear_on_copy, &_hwa_cpleng_stats_dump,
		(uintptr)b, ~0U);

	for (cple_idx = 0; cple_idx < HWA_CPLENG_TOT; cple_idx++) {
		ring_stats = &cpleng->ring_stats[cple_idx];
		hwa_stats_copy(dev, HWA_STATS_CPLENG_RING + cple_idx,
			HWA_PTR2UINT(ring_stats), HWA_PTR2HIADDR(ring_stats),
			/* num_sets */ 1, clear_on_copy, &_hwa_cpleng_stats_dump,
			(uintptr)b, cple_idx);
	}

} // hwa_cpleng_stats_dump

#if defined(BCMDBG) || defined(HWA_DUMP)

#ifdef HWA_CPLE_USE_CED
void // Dump software state of a completion engine
BCMPAGEABLEFN(hwa_cple_dump)(hwa_cple_t *cple, struct bcmstrbuf *b, const char *name, bool verbose)
{
	HWA_BPRINT(b, "%s dump cple<%p> cedq_idx<%u> cpl_ring_idx<%u>\n",
		name, cple, cple->cedq_idx, cple->cpl_ring_idx);

	hwa_ring_dump(&cple->cedq_ring, b, "+ cedq_ring");
	HWA_BPRINT(b, "+ CEDQ base<%p>\n", cple->cedq_base);
	HWA_BPRINT(b, "+ WI array[WR<%u> RD<%u>] xfer<%p> curr<%p> entry<%u> add<%u>\n"
		"+ AWI pend<%u> free<%u> comm<%u> array<%p> size<%u> depth<%u>\n",
		cple->awi_ring.write, cple->awi_ring.read,
		cple->awi_xfer, cple->awi_curr, cple->wi_entry, cple->wi_added,
		cple->awi_pend, cple->awi_free, cple->awi_comm,
		cple->awi_base, cple->awi_size, cple->awi_depth);

	HWA_STATS_EXPR(
		HWA_BPRINT(b, "+ ced upd<%u> xfer<%u>\n"
			"+ wi total<%u> awi xfer<%u> wi/xfer<%u> sync<%u> full<%u>\n",
			cple->cedq_upd_count, cple->cedq_xfer_count,
			cple->wi_total_count, cple->awi_xfer_count,
			(cple->awi_xfer_count == 0) ? 0 :
			cple->wi_total_count / cple->awi_xfer_count,
			cple->awi_sync_count, cple->awi_full_count));

} // hwa_cple_dump

#else /* !HWA_CPLE_USE_CED */

void // Dump software state of a completion engine
hwa_cple_dump(hwa_cple_t *cple, struct bcmstrbuf *b, const char *name, bool verbose)
{
	HWA_BPRINT(b, "%s dump cple<%p> cpl_ring_idx<%u>\n",
		name, cple, cple->cpl_ring_idx);

	hwa_ring_dump(&cple->awi_ring, b, "+ awi_ring");
	HWA_BPRINT(b, "+ WI array curr<%p> entry<%u> add<%u>\n"
		"+ AWI pend<%u> free<%u> comm<%u> size<%u>\n",
		cple->awi_curr, cple->wi_entry, cple->wi_added,
		cple->awi_pend, cple->awi_free, cple->awi_comm,
		cple->awi_size);

	HWA_STATS_EXPR(
		HWA_BPRINT(b, "+ wi total<%u> awi xfer<%u> wi/xfer<%u> sync<%u> full<%u>\n",
			cple->wi_total_count, cple->awi_xfer_count,
			(cple->awi_xfer_count == 0) ? 0 :
			cple->wi_total_count / cple->awi_xfer_count,
			cple->awi_sync_count, cple->awi_full_count));

} // hwa_cple_dump
#endif /* !HWA_CPLE_USE_CED */

void // Dump software state for HWA2b and HWA4b blocks
BCMPAGEABLEFN(hwa_cpleng_dump)(hwa_cpleng_t *cpleng, struct bcmstrbuf *b, bool verbose,
	bool dump_regs)
{
#ifdef RXCPL4
	uint i;
#endif
	if (cpleng == (hwa_cpleng_t*)NULL)
		return;

	HWA_BPRINT(b, "%s dump<%p> axi ring_addr<0x%08x>\n",
		HWAce, cpleng, cpleng->ring_addr);

	hwa_cple_dump(&cpleng->txcple, b, "TXCPLE", verbose);
#ifdef RXCPL4
	for (i = 0; i < 4; i++) {
		hwa_cple_dump(&cpleng->rxcple[i], b, "RXCPLE", verbose);
	}
#else
	hwa_cple_dump(&cpleng->rxcple, b, "RXCPLE", verbose);
#endif

	hwa_cpleng_status(cpleng, b);

	if (verbose)
		hwa_cpleng_stats_dump(cpleng, b, /* clear */ 0);

#if defined(WLTEST) || defined(HWA_DUMP)
	if (dump_regs)
		hwa_cpleng_regs_dump(cpleng, b);
#endif
} // hwa_cpleng_dump

#if defined(WLTEST) || defined(HWA_DUMP)
void // Dump HWA registers for HWA2b and HWA4b blocks
BCMPAGEABLEFN(hwa_cpleng_regs_dump)(hwa_cpleng_t *cpleng, struct bcmstrbuf *b)
{
	uint32 i;
	hwa_dev_t *dev;
	hwa_regs_t *regs;

	if (cpleng == (hwa_cpleng_t *)NULL) {
		dev = hwa_dev;
	} else {
		dev = HWA_DEV(cpleng);
	}

	if (!dev || !dev->regs) {
		return;
	}

	regs = dev->regs;

	HWA_BPRINT(b, "%s registers[%p] offset[0x%04x]\n",
		HWAce, &regs->cpl, OFFSETOF(hwa_regs_t, cpl));

	HWA_BPR_REG(b, cpl, ce_sts);
	HWA_BPR_REG(b, cpl, ce_bus_err);
	if (HWAREV_GE(dev->corerev, 136)) {
		HWA_BPR_REG(b, cpl, rch_dma_ctrl2);
		HWA_BPR_REG(b, cpl, rch_dma_dbg);
	}

	for (i = 0; i < HWA_CPLENG_TOT; i++) {
		if (HWAREV_GE(dev->corerev, 136)) {
			HWA_BPR_REG_IDX(b, cpl, cwiq, i, base);
			HWA_BPR_REG_IDX(b, cpl, cwiq, i, depth);
			HWA_BPR_REG_IDX(b, cpl, cwiq, i, wridx);
			HWA_BPR_REG_IDX(b, cpl, cwiq, i, rdidx);
		} else {
			HWA_BPR_REG_IDX(b, cpl, cedq, i, base);
			HWA_BPR_REG_IDX(b, cpl, cedq, i, depth);
			HWA_BPR_REG_IDX(b, cpl, cedq, i, wridx);
			HWA_BPR_REG_IDX(b, cpl, cedq, i, rdidx);
		}
	}

	HWA_BPR_REG(b, cpl, host_wridx_addr_h);
	HWA_BPR_REG(b, cpl, host_wridx_addr_l);
	HWA_BPR_REG(b, cpl, cpl_dma_config);
	HWA_BPR_REG(b, cpl, dma_desc_template_cpl);
	HWA_BPR_REG(b, cpl, rch_config);
	HWA_BPR_REG(b, cpl, rch_dma_ctrl);
	HWA_BPR_REG(b, cpl, rch_dbg_code10);
	HWA_BPR_REG(b, cpl, rch_dbg_code32);
	HWA_BPR_REG(b, cpl, rch_gen_status);
	HWA_BPR_REG(b, cpl, rch_dma_status);
	HWA_BPR_REG(b, cpl, rch_dma_cfg);
	HWA_BPR_REG(b, cpl, rch_dma_ctrl1);

	if (HWAREV_GE(dev->corerev, 136)) {
		HWA_BPR_REG(b, cpl, cpl_mrs_ctrl);
		HWA_BPR_REG(b, cpl, cpl_mrs_w1);
		HWA_BPR_REG(b, cpl, cpl_mrs_w2);
	}

} // hwa_cpleng_regs_dump

#endif

#endif /* BCMDBG */

#ifdef HWA_PKTPGR_RXCPLE_CWI_USE_PSPL

// Get the current available space for the RXCPL ring
static uint16
hwa_rxcple_wi_avail(hwa_cple_t *rxcple)
{
	uint16 wi_avail;

	// Refresh
	__hwa_cple_refresh(rxcple);

	wi_avail = rxcple->awi_free * rxcple->aggr_max;
	if (rxcple->awi_curr) {
		wi_avail += (rxcple->aggr_max - rxcple->wi_entry);
	}

	return wi_avail;
}

// Check if there is space to add workitem for the RCH
static bool
hwa_rxcple_wi_avail_check(hwa_cple_t *rxcple)
{
	uint16 wi_avail;

	// Refresh
	__hwa_cple_refresh(rxcple);

	wi_avail = hwa_rxcple_wi_avail(rxcple);

	return (wi_avail < HWA_PKTPGR_RXCPLE_MAX_CWI_PER_DBM) ? FALSE : TRUE;
}

static bool
hwa_rxcple_cwi_pqc_avail_check(struct hwa_dev *dev)
{
	hwa_cpleng_t *cpleng;
	hwa_pp_pqc_t *rxcple_cwi_pqc;

	// Setup locals
	cpleng = &dev->cpleng;
	rxcple_cwi_pqc = &cpleng->rxcple_cwi_pqc;

	// Try pull WI from host to release the resource.
	if (rxcple_cwi_pqc->hbm_mpdu_count >= HWA_PKTPGR_RXCPLE_CWI_HBM_THRESHOLD) {
		hwa_rxcple_wi_add_from_host(dev);
	}

	return (rxcple_cwi_pqc->hbm_mpdu_count < HWA_PKTPGR_RXCPLE_CWI_HBM_THRESHOLD);
}

// Push CWI DDBM to the HDBM due to RXCPL ring is out of resource.
static void
hwa_rxcple_wi_push_to_host(struct hwa_dev *dev, hwa_cpleng_t *cpleng)
{
	if (!spktq_empty(&cpleng->rxcple_cwi_q)) {
		hwa_pktpgr_rxcple_wi_push_to_host(dev, &cpleng->rxcple_cwi_q,
			&cpleng->rxcple_cwi_pqc);
	}
}

static void*
hwa_rxcple_alloc_cwi_in_dbm(hwa_dev_t *dev)
{
	hwa_cpleng_t *cpleng;
	hwa_rxcple_cwi_t *cwi;
	void *dbm;
	uint8 cwi_cnt;

	cpleng = &dev->cpleng;

	if (cpleng->rxcple_cwi_dbm) {
		dbm = cpleng->rxcple_cwi_dbm;
		cwi_cnt = PKTFRAGTOTNUM(dev->osh, dbm);
	} else {
		dbm = hwa_txpost_txbuffer_get(dev, TRUE, TRUE);
		cpleng->rxcple_cwi_dbm = dbm;
		cwi_cnt = 0;
		pciedev_d2h_rxcpl_doorbell_toggle(dev->pciedev);
	}

	if (dbm) {
		cwi = (hwa_rxcple_cwi_t *)PKTDATA(dev->osh, dbm);
		cwi += cwi_cnt;

		// Update the cwi_cnt of the current dbm
		cwi_cnt++;
		PKTSETFRAGTOTNUM(dev->osh, dbm, cwi_cnt);

		if (cwi_cnt == HWA_PKTPGR_RXCPLE_MAX_CWI_PER_DBM) {
			spktq_enq(&cpleng->rxcple_cwi_q, dbm);
			cpleng->rxcple_cwi_dbm = NULL;
		}
	} else {
		HWA_ERROR(("%s: alloc DBM failed for HWA2b CWI\n", HWA2b));
		bcm_rxcpl_info_dump();
		hwa_cpleng_status(cpleng, NULL);
		OSL_SYS_HALT();
		cwi = NULL;
	}

	ASSERT(((uchar *)cwi + HWA_RXCPLE_CWI_BYTES) < PKTEND(dev->osh, dbm));

	return cwi;
}

// Store the CWI into DBM data buffer
static void
hwa_rxcple_cwi_to_dbm(hwa_dev_t *dev, rxcpl_info_t *rxcpl_info)
{
	hwa_cpleng_t *cpleng;
	hwa_rxcple_cwi_t *cwi;

	cpleng = &dev->cpleng;

	cwi = (hwa_rxcple_cwi_t *)hwa_rxcple_alloc_cwi_in_dbm(dev);
	if (cwi == NULL) {
		return;
	}

	cwi->u8[0]        = RXCPL_INFO_GET_IFID_WI_FLAGS(rxcpl_info);
	cwi->data_offset  = RXCPL_INFO_SDU_GET_DATA_OFFSET(rxcpl_info);
	cwi->data_len     = RXCPL_INFO_SDU_GET_DATA_LEN(rxcpl_info);
	cwi->host_pktid	  = RXCPL_INFO_SDU_GET_HOST_PKTID(rxcpl_info);

	if (spktq_n_pkts(&cpleng->rxcple_cwi_q) >= HWA_PKTPGR_PAGEMGR_PSPL_ITER_LIMIT) {
		hwa_rxcple_wi_push_to_host(dev, cpleng);
	}
}

#if defined(HNDRCH)
// Store the RCH into DBM data buffer
static void
hwa_rxcple_rch_to_dbm(hwa_dev_t *dev, rxcpl_info_t * rxcpl_info, uint32 rch_host_pktid)
{
	hwa_cpleng_t *cpleng;
	hwa_rxcple_rch_t *rch;

	cpleng = &dev->cpleng;

	rch = (hwa_rxcple_rch_t *)hwa_rxcple_alloc_cwi_in_dbm(dev);
	if (rch == NULL) {
		return;
	}

	// Store the rch data
	rch->u8[0]	    = RXCPL_INFO_GET_IFID_WI_FLAGS(rxcpl_info);
	rch->u32[0]	    = BCM_CBF(rch->u32[0], HWA_RXCPLE_PRIO);
	rch->u32[0]	   |= BCM_SBF(RXCPL_INFO_RCH_GET_PRIO(rxcpl_info), HWA_RXCPLE_PRIO);
	rch->rch_host_pktid = rch_host_pktid;

	if (spktq_n_pkts(&cpleng->rxcple_cwi_q) >= HWA_PKTPGR_PAGEMGR_PSPL_ITER_LIMIT) {
		hwa_rxcple_wi_push_to_host(dev, cpleng);
	}
}

static void
hwa_rxcple_rch_resource_avail_check(struct hwa_dev *dev, hwa_cpleng_t *cpleng, hwa_cple_t *rxcple)
{
	uint32	loop_count;

	if (hwa_rxcple_cwi_pqc_avail_check(dev)) {
		return;
	}

	hwa_rxcple_commit(dev);

	loop_count = 0;
	// Allocate space for a WI in an ACWI; Can't fail
	while (!hwa_rxcple_wi_avail_check(rxcple)) {
		/* Dump debug info when reach to the half of polling time */
		if ((loop_count % 100) == 0) {
			pciedev_d2h_rxcpl_doorbell_toggle(dev->pciedev);
		}
		if (++loop_count == RXCPL_INFO_DRAIN_POLL_LOOP/2) {
			bcm_rxcpl_info_dump();
			hwa_cpleng_status(&dev->cpleng, NULL);
		}
		if (loop_count >= RXCPL_INFO_DRAIN_POLL_LOOP) {
			HWA_ERROR(("%s: alloc wi space failed for HWA2b RCH\n", HWA2b));
			bcm_rxcpl_info_dump();
			hwa_cpleng_status(&dev->cpleng, NULL);
			OSL_SYS_HALT();
			break;
		}
		OSL_DELAY(RXCPL_INFO_DRAIN_POLL_TIME);	// 10us
	}
}
#endif /* HNDRCH */

static int
hwa_rxcple_wi_add_from_dbm(struct hwa_dev *dev, hwa_cpleng_t *cpleng,
	hwa_cple_t *rxcple, struct spktq *rxcple_cwi_q)
{
	hwa_rxcple_acwi_t *rxcple_awi; // RxCompletion aggregated compact WI
	hwa_rxcple_cwi_t *cwi, *cwi_in_dbm;
	uint8 cwi_cnt, cwi_idx;
	uint16 wi_avail;
	void *p;

	wi_avail = hwa_rxcple_wi_avail(rxcple);

	while ((p = spktq_deq(rxcple_cwi_q))) {
		cwi_cnt = PKTFRAGTOTNUM(dev->osh, p);

		// Check if resource is available.
		if (wi_avail < cwi_cnt) {
			wi_avail = hwa_rxcple_wi_avail(rxcple);
			if (wi_avail < cwi_cnt) {
				spktq_enq_head(rxcple_cwi_q, p);
				return BCME_NORESOURCE;
			}
		}

		cwi_in_dbm = (hwa_rxcple_cwi_t *)PKTDATA(dev->osh, p);
		for (cwi_idx = 0; cwi_idx < cwi_cnt; cwi_idx++) {
			if (__hwa_cple_prepare(rxcple) != HWA_CPLE_AWI_NONE) {
				HWA_ASSERT(rxcple->awi_curr != HWA_CPLE_AWI_NONE);
				HWA_ASSERT(rxcple->wi_entry < rxcple->aggr_max);

				// Fetch the current aggregate work item
				rxcple_awi = (hwa_rxcple_acwi_t*)rxcple->awi_curr;

				cwi = (hwa_rxcple_cwi_t *)&(rxcple_awi->aggr[rxcple->wi_entry]);
				(void)memcpy_s(cwi, sizeof(hwa_rxcple_cwi_t), cwi_in_dbm,
					sizeof(hwa_rxcple_cwi_t));

				rxcple->wi_added++;

				HWA_TRACE(("%s +AWI<%p,%u,%u>\n", HWA2b, rxcple_awi,
					rxcple->awi_entry, rxcple->wi_entry));

				HWA_STATS_EXPR(rxcple->wi_total_count++);

				// Update wi_entry and lazy commit CED if required
				__hwa_cple_commit(rxcple, HWA_CPLE_COMMIT_LAZY);

				BCMPCIE_IPC_HPA_TEST(pciedev, cwi->host_pktid,
					BCMPCIE_IPC_PATH_RECEIVE, BCMPCIE_IPC_TRANS_RESPONSE);
				BUZZZ_KPI_PKT1(KPI_PKT_BUS_RXCMPL, 1, cwi->host_pktid);
#ifdef BCM_BUZZZ_LAT_PPKT
				BUZZZ_KPI_LAT(KPI_PKT_FWR2, 1, cwi->host_pktid);
#endif /* BCM_BUZZZ_LAT_PPKT */
			} else {
				HWA_ERROR(("%s: Allocate space for a WI failed\n", HWA2b));
				bcm_rxcpl_info_dump();
				hwa_cpleng_status(cpleng, NULL);
				OSL_SYS_HALT();
			}

			cwi_in_dbm++;
		}

		/* no need for the callback */
		PKTFREE(dev->osh, p, FALSE);

		wi_avail -= cwi_cnt;
	} /* while(p) */

	return BCME_OK;
}

// Pull CWI DDBM from HDBM for later adding WI to RXCPL ring
void
hwa_rxcple_wi_add_from_host(struct hwa_dev *dev)
{
	hwa_cpleng_t *cpleng;
	hwa_cple_t *rxcple;
	struct spktq *rxcple_cwi_q;
	hwa_pp_pqc_t *rxcple_cwi_pqc;
	bool empty;

	// Audit pre-conditions
	HWA_AUDIT_DEV(dev);

	// Setup locals

	cpleng = &dev->cpleng;
#ifdef RXCPL4
	rxcple = &cpleng->rxcple[dev->rxcpl_inuse];
#else
	rxcple = &cpleng->rxcple;
#endif
	rxcple_cwi_q = &cpleng->rxcple_cwi_q;
	rxcple_cwi_pqc = &cpleng->rxcple_cwi_pqc;

	/* Push the exist DBM in spktq to host to avoid out of order. */
	hwa_rxcple_wi_push_to_host(dev, cpleng);

	if (rxcple_cwi_pqc->hbm_mpdu_count == 0) {
		return;
	}

	/* Send signal to host to consume the RXCPL ring. */
	pciedev_d2h_rxcpl_doorbell_toggle(dev->pciedev);

	OSL_DELAY(RXCPL_INFO_DRAIN_POLL_TIME);	// 10us

	/* Check resource before pull CWI from HDBM */
	if (!hwa_rxcple_wi_avail_check(rxcple) ||
		!hwa_pktpgr_pagemgr_pull_ddbm_avail_check(dev, rxcple_cwi_pqc->hbm_mpdu_count)) {
		return;
	}

	do {
		empty = hwa_pktpgr_rxcple_wi_pull_from_host(dev,
			rxcple_cwi_q, rxcple_cwi_pqc);
		if (spktq_n_pkts(rxcple_cwi_q) > 0) {
			if (hwa_rxcple_wi_add_from_dbm(dev, cpleng, rxcple, rxcple_cwi_q)) {
				break;
			}
		}
	} while (!empty);

	if (spktq_n_pkts(rxcple_cwi_q) > 0) {
		hwa_pktpgr_rxcple_wi_free_pulled_pkts(dev, rxcple_cwi_q, rxcple_cwi_pqc);
	} else if ((rxcple_cwi_pqc->hbm_mpdu_count == 0) && (cpleng->rxcple_cwi_dbm != NULL)) {
		spktq_enq(rxcple_cwi_q, cpleng->rxcple_cwi_dbm);
		cpleng->rxcple_cwi_dbm = NULL;
		if (hwa_rxcple_wi_add_from_dbm(dev, cpleng, rxcple, rxcple_cwi_q)) {
			cpleng->rxcple_cwi_dbm = spktq_deq(rxcple_cwi_q);
			ASSERT(spktq_empty(rxcple_cwi_q));
		}
	}

	hwa_rxcple_commit(dev);
}

/* Prepare the CWI engine for reinit: flush any partial DBM and do a one-shot
 * push+doorbell+drain via hwa_rxcple_wi_add_from_host().
 *
 * hwa_rxcple_wi_add_from_host() handles rxcple_cwi_dbm only in its final
 * else-if branch, which requires hbm_mpdu_count to reach 0 after the pull
 * loop.  Two cases make that unreachable in the reinit path:
 *   1. rxcple_cwi_q is empty -> push is a no-op -> hbm_mpdu_count stays 0 ->
 *      early return before the else-if, rxcple_cwi_dbm is silently lost.
 *   2. Items are in HDBM but the host has not consumed them -> pull loop
 *      leaves hbm_mpdu_count > 0 -> else-if is never entered.
 * In both cases the partial DBM must be enqueued manually first so that it
 * is pushed to HDBM along with the rest and remains visible to
 * hwa_rxcple_cwi_pqc_recover() if the host has not yet drained the ring.
 */
void
hwa_rxcple_cwi_pre_reinit(hwa_dev_t *dev)
{
	hwa_cpleng_t *cpleng;

	HWA_AUDIT_DEV(dev);

	cpleng = &dev->cpleng;

	if (cpleng->rxcple_cwi_dbm != NULL) {
		spktq_enq(&cpleng->rxcple_cwi_q, cpleng->rxcple_cwi_dbm);
		cpleng->rxcple_cwi_dbm = NULL;
	}

	hwa_rxcple_wi_add_from_host(dev);
}

/* After hwa_reinit() re-enables the datapath, migrate the stale HDBM chain
 * that was preserved by hwa_rxcple_cwi_pre_reinit() to fresh DDBMs.
 *
 * For each old HDBM entry (indexed by hbm_pktid_head):
 *   - allocate a new DDBM (without updating HBM credit, already accounted)
 *   - DMA-copy the 320-byte lbuf content from the old HDBM slot to the new DDBM
 *   - restore the new DDBM's own pktmapid and data-buffer pointers
 *   - enqueue into the (empty) rxcple_cwi_q
 *   - advance to the next HDBM slot via PKTLINK (host LO address after D2H push)
 * Then push rxcple_cwi_q to HDBM, rebuilding rxcple_cwi_pqc with fresh pktmapids.
 */
void
hwa_rxcple_cwi_pqc_recover(hwa_dev_t *dev)
{
	hwa_cpleng_t *cpleng;
	hwa_pktpgr_t *pktpgr;
	hwa_pp_pqc_t *rxcple_cwi_pqc;
	uint16 hbm_mpdu_count, new_pktmapid;
	void *new_ddbm;
	struct lbuf *next_link;
	haddr64_t old_hdbm_haddr;

	HWA_AUDIT_DEV(dev);

	cpleng = &dev->cpleng;
	pktpgr = &dev->pktpgr;
	rxcple_cwi_pqc = &cpleng->rxcple_cwi_pqc;

	if (rxcple_cwi_pqc->hbm_mpdu_count == 0) {
		return;
	}

	hbm_mpdu_count = rxcple_cwi_pqc->hbm_mpdu_count;

	HWA_TRACE(("HWA[%d] %s: recovering %u CWI DBMs from stale HDBM chain\n",
		dev->unit, __FUNCTION__, hbm_mpdu_count));

	/* b. Pre-compute the HDBM address for the first slot before clearing pqc.
	 *    HI is constant for every slot in the same pool; clear SI_PCIE_DMA_H32
	 *    (bit 31) so the plain DMA address is passed to hme_h2d_xfer.
	 *    Initial LO is derived from hbm_pktid_head.  Subsequent iterations update
	 *    only LO using next_link, which the PageMgr converts to the host LO
	 *    address of the next HDBM slot during D2H push.
	 */
	old_hdbm_haddr = pktpgr->hostpktpool_haddr64;
	HADDR64_LO_SET(old_hdbm_haddr,
		HADDR64_LO(old_hdbm_haddr) +
		(uint32)rxcple_cwi_pqc->hbm_pktid_head * HWA_PP_LBUF_SZ);
	HADDR64_HI_SET(old_hdbm_haddr, HADDR64_HI(old_hdbm_haddr) & 0x7fffffff);

	/* Clear pqc; will be rebuilt by hwa_pktpgr_rxcple_wi_push_to_host below. */
	bzero(rxcple_cwi_pqc, sizeof(*rxcple_cwi_pqc));

	/* cpleng->rxcple_cwi_q is empty: pre_reinit pushed everything to HDBM.
	 * Reuse it directly so the final push can go through
	 * hwa_rxcple_wi_push_to_host() with no extra init/deinit overhead.
	 */
	ASSERT(spktq_empty(&cpleng->rxcple_cwi_q));

	while (hbm_mpdu_count-- > 0) {
		/* a. Allocate a fresh DDBM from the re-initialized txlbufpool.
		 *    Do NOT update HBM credit: it was already decremented during
		 *    the original hwa_rxcple_alloc_cwi_in_dbm() call.
		 */
		new_ddbm = hwa_txpost_txbuffer_get(dev, TRUE, FALSE);
		if (new_ddbm == NULL) {
			HWA_ERROR(("HWA[%d] %s: DDBM alloc failed\n",
				dev->unit, __FUNCTION__));
			OSL_SYS_HALT();
			break;
		}

		/* c. Save the new DDBM's own pktmapid before the DMA overwrites it. */
		new_pktmapid = PKTMAPID(new_ddbm);

		/* d. DMA-copy 320 bytes from old HDBM to new DDBM (H2D, synchronous). */
		if (hme_h2d_xfer(&old_hdbm_haddr, new_ddbm, HWA_PP_LBUF_SZ,
			TRUE, HME_USER_NOOP) < 0) {
			HWA_ERROR(("HWA[%d] %s: hme_h2d_xfer failed for haddr_lo=0x%x\n",
				dev->unit, __FUNCTION__, HADDR64_LO(old_hdbm_haddr)));
			OSL_SYS_HALT();
			break;
		}

		/* e. Save link: host LO address of the next HDBM slot.
		 *    Must be read before spktq_enq() overwrites the link field.
		 */
		next_link = (struct lbuf *)PKTLINK(new_ddbm);

		/* Restore fields overwritten by the full-lbuf DMA copy. */

		/* Restore new DDBM's own pktmapid (DMA wrote old HDBM's pktmapid). */
		PKTMAPID(new_ddbm) = new_pktmapid;

		/* Restore data-buffer pointer and head/end range.
		 * lb_set_txbuf only touches head/end/data/len, not fraginfo, so
		 * cwi_cnt (fraginfo.frag_num) is already correct from the DMA copy.
		 */
		PKTSETTXBUF(dev->osh, new_ddbm, PKTPPBUFFERP(new_ddbm),
			HWA_PP_PKTDATABUF_TXFRAG_MAX_BYTES);

		/* f. Enqueue and batch-push every HWA_PKTPGR_PAGEMGR_PSPL_ITER_LIMIT
		 *    items.  Pushing to HDBM causes HW to free the DDBM slots back
		 *    to the pool, making them available for hwa_txpost_txbuffer_get()
		 *    in later iterations.  Without batching, recovery would exhaust
		 *    the DDBM pool before completing the chain.
		 */
		spktq_enq(&cpleng->rxcple_cwi_q, new_ddbm);
		if (spktq_n_pkts(&cpleng->rxcple_cwi_q) >=
			HWA_PKTPGR_PAGEMGR_PSPL_ITER_LIMIT) {
			hwa_rxcple_wi_push_to_host(dev, cpleng);
		}

		/* g. Advance to the next HDBM slot.
		 *    The PageMgr converts the dongle link pointer to the host LO
		 *    address of the next HDBM slot during D2H push, so next_link
		 *    is already the host address.  Only LO changes; HI is constant.
		 */
		if (next_link != NULL) {
			HADDR64_LO_SET(old_hdbm_haddr, (uint32)(uintptr)next_link);
		}
	}

	/* h. Flush any remaining items (< HWA_PKTPGR_PAGEMGR_PSPL_ITER_LIMIT). */
	hwa_rxcple_wi_push_to_host(dev, cpleng);

	HWA_TRACE(("HWA[%d] %s: recovery done, new hbm_mpdu_count=%u\n",
		dev->unit, __FUNCTION__, rxcple_cwi_pqc->hbm_mpdu_count));
}
#endif /* HWA_PKTPGR_RXCPLE_CWI_USE_PSPL */

int // Add a RxCompletion WI to the circular WI array
hwa_rxcple_wi_add(struct hwa_dev *dev, void * rxcpl_info_s)
{
	hwa_cpleng_t *cpleng;
	hwa_cple_t *rxcple;
	hwa_rxcple_acwi_t *rxcple_awi; // RxCompletion aggregated compact WI
	hwa_rxcple_cwi_t * cwi;
	rxcpl_info_t *rxcpl_info = (rxcpl_info_t *)rxcpl_info_s;

	// Audit pre-conditions
	HWA_AUDIT_DEV(dev);

	// Setup locals
	cpleng = &dev->cpleng;
#ifdef RXCPL4
	rxcple = &cpleng->rxcple[dev->rxcpl_inuse];
#else
	rxcple = &cpleng->rxcple;
#endif

	ASSERT(RXCPL_INFO_TYPE(rxcpl_info) == RXCPL_INFO_TYPE_SDU);

#ifdef HWA_PKTPGR_RXCPLE_CWI_USE_PSPL
	// Stop push WI to host if reach the threshold
	if (!hwa_rxcple_cwi_pqc_avail_check(dev)) {
		return HWA_FAILURE;
	}

	// Push WI to host if rxcpl_cwi_pqc is not empty or out of space.
	if ((cpleng->rxcple_cwi_pqc.hbm_mpdu_count > 0) ||
		(cpleng->rxcple_cwi_dbm != NULL) ||
		(__hwa_cple_prepare(rxcple) == HWA_CPLE_AWI_NONE)) {
		hwa_rxcple_cwi_to_dbm(dev, rxcpl_info);
		return HWA_SUCCESS;
	}
#else /* !HWA_PKTPGR_RXCPLE_CWI_USE_PSPL */
	// Allocate space for a WI in an ACWI
	if (__hwa_cple_prepare(rxcple) == HWA_CPLE_AWI_NONE) {
		return HWA_FAILURE;
	}
#endif /* !HWA_PKTPGR_RXCPLE_CWI_USE_PSPL */

	HWA_ASSERT(rxcple->awi_curr != HWA_CPLE_AWI_NONE);
	HWA_ASSERT(rxcple->wi_entry < rxcple->aggr_max);

	// Fetch the current aggregate work item
	rxcple_awi = (hwa_rxcple_acwi_t*)rxcple->awi_curr;

	cwi = (hwa_rxcple_cwi_t *)&(rxcple_awi->aggr[rxcple->wi_entry]);
	cwi->u8[0]        = RXCPL_INFO_GET_IFID_WI_FLAGS(rxcpl_info);
	cwi->data_offset  = RXCPL_INFO_SDU_GET_DATA_OFFSET(rxcpl_info);
	cwi->data_len     = RXCPL_INFO_SDU_GET_DATA_LEN(rxcpl_info);
	cwi->host_pktid	  = RXCPL_INFO_SDU_GET_HOST_PKTID(rxcpl_info);

	HWA_TRACE(("%s dev<%p> rxcple_cwi: ifid,flags<%x> data_offset<%u> "
		"len<%x> pktid<0x%08x>\n", HWA2b, dev, cwi->u8[0],
		cwi->data_offset, cwi->data_len, cwi->host_pktid));
	HWA_ASSERT(cwi->host_pktid != HWA_HOST_PKTID_NULL);

	rxcple->wi_added++;

	HWA_TRACE(("%s +AWI<%p,%u,%u>\n",
		HWA2b, rxcple_awi, rxcple->awi_entry, rxcple->wi_entry));

	HWA_STATS_EXPR(rxcple->wi_total_count++);

	// Update wi_entry and lazy commit CED if required
	__hwa_cple_commit(rxcple, HWA_CPLE_COMMIT_LAZY);

	return HWA_SUCCESS;

} // hwa_rxcple_wi_add

#if defined(HNDRCH)
int // Add a RxCompletion RCH to the circular WI array
hwa_rxcple_rch_add(struct hwa_dev * dev, void * rxcpl_info_s)
{
	hwa_cpleng_t *cpleng;
	hwa_cple_t *rxcple;
	hwa_rxcple_acwi_t *rxcple_awi; // RxCompletion aggregated compact WI
	hwa_rxcple_rch_t * rch;
	rxcpl_info_t * rxcpl_info = (rxcpl_info_t *)rxcpl_info_s;
	uint32	rch_host_pktid, loop_count;
	uint16	rch_cnt = 0, rch_index = 0;
#ifdef HWA_PKTPGR_RXCPLE_CWI_USE_PSPL
	bool push_rch_to_host = FALSE;
#endif

	// Audit pre-conditions
	HWA_AUDIT_DEV(dev);

	// Setup locals
	cpleng = &dev->cpleng;
#ifdef RXCPL4
	rxcple = &cpleng->rxcple[dev->rxcpl_inuse];
#else
	rxcple = &cpleng->rxcple;
#endif

	BCM_REFERENCE(loop_count);

	ASSERT(RXCPL_INFO_TYPE(rxcpl_info) == RXCPL_INFO_TYPE_RCH);
	rch_cnt = RXCPL_INFO_RCH_GET_RCH_CNT(rxcpl_info);

#ifdef BCM_BUZZZ_LAT_CHAIN
	BUZZZ_KPI_LAT(KPI_PKTC_FWR2, 2,
		RXCPL_INFO_RCH_GET_HOST_PKTID(rxcpl_info, rch_index), rch_cnt);
#endif /* BCM_BUZZZ_LAT_CHAIN */

#ifdef HWA_PKTPGR_RXCPLE_CWI_USE_PSPL
	if ((cpleng->rxcple_cwi_pqc.hbm_mpdu_count > 0) ||
		(cpleng->rxcple_cwi_dbm != NULL)) {
		push_rch_to_host = TRUE;
	}
#endif

rxcple_wi_add_continue:

	if (rch_index == rch_cnt) {
#ifdef HWA_PKTPGR_RXCPLE_CWI_USE_PSPL
		/* HDBM resource could be exhausted when host process is very slow.
		 * If the hbm count reach the thresold, slow down the RX process
		 * and polling the RXCPL ring resource.
		 */
		if (push_rch_to_host) {
			hwa_rxcple_rch_resource_avail_check(dev, cpleng, rxcple);
		}
#endif
		return HWA_SUCCESS;
	}

	rch_host_pktid = RXCPL_INFO_RCH_GET_HOST_PKTID(rxcpl_info, rch_index);

	/* RxReordering queue might have holes; Ignore hole and continue with next RCH */
	if (rch_host_pktid == HWA_HOST_PKTID_NULL) {
		rch_index++;
		goto rxcple_wi_add_continue;
	}

#ifdef HWA_PKTPGR_RXCPLE_CWI_USE_PSPL
	if (push_rch_to_host) {
		hwa_rxcple_rch_to_dbm(dev, rxcpl_info, rch_host_pktid);
		rch_index++;
		goto rxcple_wi_add_continue;
	} else if (__hwa_cple_prepare(rxcple) == HWA_CPLE_AWI_NONE) {
		hwa_rxcple_rch_to_dbm(dev, rxcpl_info, rch_host_pktid);
		push_rch_to_host = TRUE;
		rch_index++;
		goto rxcple_wi_add_continue;
	}
#else /* !HWA_PKTPGR_RXCPLE_CWI_USE_PSPL */
	loop_count = 0;
	// Allocate space for a WI in an ACWI; Can't fail
	while (__hwa_cple_prepare(rxcple) == HWA_CPLE_AWI_NONE) {
		/* Dump debug info when reach to the half of polling time */
		if ((loop_count % 100) == 0) {
			pciedev_d2h_rxcpl_doorbell_toggle(hwa_dev->pciedev);
		}
		if (++loop_count == RXCPL_INFO_DRAIN_POLL_LOOP/2) {
			bcm_rxcpl_info_dump();
			hwa_cpleng_status(&dev->cpleng, NULL);
		}
		if (loop_count >= RXCPL_INFO_DRAIN_POLL_LOOP) {
			HWA_ERROR(("%s: alloc wi space failed for HWA2b RCH\n", HWA2b));
			bcm_rxcpl_info_dump();
			hwa_cpleng_status(&dev->cpleng, NULL);
			OSL_SYS_HALT();
			return HWA_FAILURE;
		}
		hwa_rxcple_commit(dev);
		OSL_DELAY(RXCPL_INFO_DRAIN_POLL_TIME);	// 10us
	}

	if (loop_count) {

		bcm_rxcpl_info_drain_stats_upd(loop_count * RXCPL_INFO_DRAIN_POLL_TIME);

#if defined(BCMDBG)
		if ((loop_count * RXCPL_INFO_DRAIN_POLL_TIME) >= 10000) {
			printf("%s: Allocate space for a WI, Waited for %dus\n",
				__FUNCTION__, (loop_count * RXCPL_INFO_DRAIN_POLL_TIME));
			hwa_cpleng_status(&dev->cpleng, NULL);
			bcm_rxcpl_info_dump();
		}
#endif
	}
#endif /* !HWA_PKTPGR_RXCPLE_CWI_USE_PSPL */

	HWA_ASSERT(rxcple->awi_curr != HWA_CPLE_AWI_NONE);
	HWA_ASSERT(rxcple->wi_entry < rxcple->aggr_max);

	// Fetch the current aggregate work item
	rxcple_awi = (hwa_rxcple_acwi_t*)rxcple->awi_curr;

	rch = (hwa_rxcple_rch_t *)&(rxcple_awi->aggr[rxcple->wi_entry]);
	rch->u8[0]          = RXCPL_INFO_GET_IFID_WI_FLAGS(rxcpl_info);
	rch->u32[0]         = BCM_CBF(rch->u32[0], HWA_RXCPLE_PRIO);
	rch->u32[0]         |= BCM_SBF(RXCPL_INFO_RCH_GET_PRIO(rxcpl_info), HWA_RXCPLE_PRIO);
	rch->rch_host_pktid = rch_host_pktid;

	HWA_TRACE(("%s dev<%p> rxcple_rch: ifid,flags<%x> prio<%d> pktid<0x%08x>\n",
		HWA2b, dev, rch->u8[0], RXCPL_INFO_RCH_GET_PRIO(rxcpl_info), rch->rch_host_pktid));

	rch_index++;
	rxcple->wi_added++;

	HWA_TRACE(("%s +AWI<%p,%u,%u>\n", HWA2b, rxcple_awi, rxcple->awi_entry, rxcple->wi_entry));

	HWA_STATS_EXPR(rxcple->wi_total_count++);

	// Update wi_entry and lazy commit CED if required
	__hwa_cple_commit(rxcple, HWA_CPLE_COMMIT_LAZY);

	BCMPCIE_IPC_HPA_TEST(pciedev, rch_host_pktid,
		BCMPCIE_IPC_PATH_RECEIVE, BCMPCIE_IPC_TRANS_RESPONSE);
	BUZZZ_KPI_PKT1(KPI_PKT_BUS_RXCMPL, 1, rch_host_pktid);
#ifdef BCM_BUZZZ_LAT_PPKT
	BUZZZ_KPI_LAT(KPI_PKT_FWR2, 1, rch_host_pktid);
#endif /* BCM_BUZZZ_LAT_PPKT */

	goto rxcple_wi_add_continue;

} // hwa_rxcple_rch_add
#endif /* HNDRCH */

void // Commit all added WI to the D2H RxCompletion common ring
hwa_rxcple_commit(struct hwa_dev *dev)
{
	hwa_cple_t *rxcple;

	HWA_FTRACE(HWA2b);

	// Audit pre-conditions
	HWA_AUDIT_DEV(dev);

	// Setup locals
#ifdef RXCPL4
	rxcple = &dev->cpleng.rxcple[dev->rxcpl_inuse];
#else
	rxcple = &dev->cpleng.rxcple;
#endif

	if (rxcple->wi_added) { // at least one pending WI to be committed

		// If an AWI is not fully populated, tag the last WI entry as INVALID
		if ((rxcple->wi_entry) & (rxcple->wi_entry < rxcple->aggr_max)) {
			hwa_rxcple_acwi_t *rxcple_awi;
			rxcple_awi = (hwa_rxcple_acwi_t*)rxcple->awi_curr;
			rxcple_awi->aggr[rxcple->wi_entry].host_pktid = HWA_HOST_PKTID_NULL;
			rxcple->awi_pend++;
			rxcple->awi_curr = HWA_CPLE_AWI_NONE;
		}

		// Commit all pending RxCpl WI to the D2H Completion common ring
		__hwa_cple_commit(rxcple, HWA_CPLE_COMMIT_SYNC);
	}
}

bool // Check if there is space to add workitem for the D2H RxCompletion common ring
hwa_rxcple_resource_avail_check(struct hwa_dev *dev)
{
	hwa_cple_t *rxcple;

	HWA_FTRACE(HWA2b);

	// Audit pre-conditions
	HWA_AUDIT_DEV(dev);

	// Setup locals
#ifdef RXCPL4
	rxcple = &dev->cpleng.rxcple[dev->rxcpl_inuse];
#else
	rxcple = &dev->cpleng.rxcple;
#endif
	// Allocate space for a WI in an ACWI
	if (__hwa_cple_prepare(rxcple) == HWA_CPLE_AWI_NONE) {
		return FALSE;
	}

#ifdef HWA_PKTPGR_RXCPLE_CWI_USE_PSPL
	// Stop push WI to host if reach the threshold
	if (!hwa_rxcple_cwi_pqc_avail_check(dev)) {
		return FALSE;
	}
#endif

	return TRUE;

}

uint16
hwa_rxcple_pend_item_cnt(struct hwa_dev *dev)
{
	hwa_cple_t *rxcple;

	HWA_FTRACE(HWA2b);

	// Audit pre-conditions
	HWA_AUDIT_DEV(dev);

	// Setup locals
#ifdef RXCPL4
	rxcple = &dev->cpleng.rxcple[dev->rxcpl_inuse];
#else
	rxcple = &dev->cpleng.rxcple;
#endif
	return (rxcple->wi_added);
}

int // Add a TxCompletion WI to the circular WI array
hwa_txcple_wi_add(struct hwa_dev *dev, uint32 pktid, uint16 ringid,
	uint8 ifindx, uint8 pcap, uint8 bq_drain, uint16 pktdata_lsb16)
{
	hwa_cple_t *txcple;
	hwa_txcple_acwi_t *txcple_awi = NULL; // TxCompletion aggregated compact WI
	hwa_txcple_aewi_t *txcple_aewi; // aggregated extended WI

	HWA_TRACE(("%s dev<%p> pktid<0x%08x,%u>\n", HWA4b, dev, pktid, pktid));

	// Audit pre-conditions
	HWA_AUDIT_DEV(dev);

	if (pktid == HWA_HOST_PKTID_NULL) {
		HWA_ERROR(("%s NULL PKTID! ringid<%d> ifindx<%d>\n", HWA4b, ringid, ifindx));
		return HWA_SUCCESS;
	}

#ifdef BCM_BUZZZ_LAT_PPKT
	BUZZZ_KPI_LAT(KPI_PKT_FWT4, 2, hton32(pktid), (ringid & 0xFFFFu));
#endif /* BCM_BUZZZ_LAT_PPKT */

	// Setup locals
	txcple = &dev->cpleng.txcple;

	// Allocate space for a WI in an ACWI
	if (__hwa_cple_prepare(txcple) == HWA_CPLE_AWI_NONE) {
		return HWA_FAILURE;
	}

	hwa_upd_last_queued_flowring(dev->pciedev, ringid);

	BCMPCIE_IPC_HPA_TEST(dev->pciedev, pktid,
		BCMPCIE_IPC_PATH_TRANSMIT, BCMPCIE_IPC_TRANS_RESPONSE);
	BUZZZ_KPI_PKT1(KPI_PKT_BUS_TXCMPL, 2, pktid, ringid);

	HWA_ASSERT(txcple->awi_curr != HWA_CPLE_AWI_NONE);
	HWA_ASSERT(txcple->wi_entry < txcple->aggr_max);

	if (dev->txcpln_type == HWA_TXCPLN_CWI) {
		// Fetch the current aggregate work item
		txcple_awi = (hwa_txcple_acwi_t*)txcple->awi_curr;

		// Populate the composite entry into the aggregate composite WI
		txcple_awi->aggr[txcple->wi_entry].host_pktid = htol32(pktid);
		txcple_awi->aggr[txcple->wi_entry].flow_ring_id = htol16(ringid);
		txcple_awi->aggr[txcple->wi_entry].if_id = ifindx;
		txcple_awi->aggr[txcple->wi_entry].pcap = pcap;
		txcple_awi->aggr[txcple->wi_entry].bq_drain = bq_drain;
	} else {
		HWA_ASSERT(dev->txcpln_type == HWA_TXCPLN_EWI);

		// Fetch the current aggregate work item
		txcple_aewi = (hwa_txcple_aewi_t*)txcple->awi_curr;

		// Populate the composite entry into the aggregate composite WI
		txcple_aewi->aggr[txcple->wi_entry].host_pktid = htol32(pktid);
		txcple_aewi->aggr[txcple->wi_entry].flow_ring_id = htol16(ringid);
		txcple_aewi->aggr[txcple->wi_entry].if_id = ifindx;
		txcple_aewi->aggr[txcple->wi_entry].pcap = pcap;
		txcple_aewi->aggr[txcple->wi_entry].bq_drain = bq_drain;
		txcple_aewi->aggr[txcple->wi_entry].pktdata_lsb16 = pktdata_lsb16;
	}

	txcple->wi_added++;

	HWA_TRACE(("%s +AWI<%p,%u,%u>\n",
		HWA4b, txcple_awi, txcple->awi_entry, txcple->wi_entry));

	HWA_STATS_EXPR(txcple->wi_total_count++);

	// Update wi_entry and lazy commit CED if required
	__hwa_cple_commit(txcple, HWA_CPLE_COMMIT_LAZY);

	return HWA_SUCCESS;

} // hwa_txcple_wi_add

void // Commit all added WI to the D2H TxCompletion common ring
hwa_txcple_commit(struct hwa_dev *dev)
{
	hwa_cple_t *txcple;

	HWA_FTRACE(HWA4b);

	// Audit pre-conditions
	HWA_AUDIT_DEV(dev);

	// Setup locals
	txcple = &dev->cpleng.txcple;

	if (txcple->wi_added) { // at least one pending WI to be committed

		// If an AWI is not fully populated, tag the last WI entry as INVALID
		if ((txcple->wi_entry > 0) & (txcple->wi_entry < txcple->aggr_max)) {
			if (dev->txcpln_type == HWA_TXCPLN_CWI) {
				hwa_txcple_acwi_t *txcple_awi;
				txcple_awi = (hwa_txcple_acwi_t*)txcple->awi_curr;
				txcple_awi->aggr[txcple->wi_entry].host_pktid = HWA_HOST_PKTID_NULL;
			} else { // EWI
				hwa_txcple_aewi_t *txcple_awi;
				txcple_awi = (hwa_txcple_aewi_t*)txcple->awi_curr;
				txcple_awi->aggr[txcple->wi_entry].host_pktid = HWA_HOST_PKTID_NULL;
			}
			txcple->awi_pend++;
			txcple->awi_curr = HWA_CPLE_AWI_NONE;
		}

		// Commit all pending TxCpl WI to the D2H Completion common ring
		__hwa_cple_commit(txcple, HWA_CPLE_COMMIT_SYNC);
	}
}

bool // Check if there is space to add workitem for the D2H TxCompletion common ring
hwa_txcple_resource_avail_check(struct hwa_dev *dev)
{
	hwa_cple_t *txcple;

	HWA_FTRACE(HWA4b);

	// Audit pre-conditions
	HWA_AUDIT_DEV(dev);

	// Setup locals
	txcple = &dev->cpleng.txcple;

	// Allocate space for a WI in an ACWI
	if (__hwa_cple_prepare(txcple) == HWA_CPLE_AWI_NONE) {
		return FALSE;
	}

	return TRUE;

}

uint16
hwa_txcple_pend_item_cnt(struct hwa_dev *dev)
{
	hwa_cple_t *txcple;

	HWA_FTRACE(HWA4b);

	// Audit pre-conditions
	HWA_AUDIT_DEV(dev);

	// Setup locals
	txcple = &dev->cpleng.txcple;

	return (txcple->wi_added);
}

#define TXCPL_STUCK_CNT_MAX	3
static uint16 g_txcpl_stuck_cnt = 0;
static uint16 g_saved_rd = 0;
static uint16 g_saved_wr = 0;

static bool
hwa_txcpl_is_stuck(hwa_dev_t *dev, uint16 *saved_rd, uint16 *saved_wr)
{
	hwa_cpleng_t *cpleng;
	uint32 *sys_mem;
	hwa_mem_addr_t axi_mem_addr;
	hwa_cpleng_ring_t cpleng_ring;

	// Audit pre-conditions
	HWA_AUDIT_DEV(dev);

	// Setup locals
	cpleng = &dev->cpleng;
	sys_mem = &cpleng_ring.u32[0];

	// Fetch the WR and RD index of the TxCpl ring
	axi_mem_addr = HWA_TABLE_ADDR(hwa_cpleng_ring_t, cpleng->ring_addr, HWA_CPLENG_TX);
	HWA_RD_MEM32(HWA2b, hwa_cpleng_ring_t, axi_mem_addr, sys_mem);

	// Check if RD, WR is stuck
	if ((cpleng_ring.rd_index == cpleng_ring.wr_index) ||
	    (*saved_rd != cpleng_ring.rd_index) ||
	    (*saved_wr != cpleng_ring.wr_index)) {
		*saved_rd = cpleng_ring.rd_index;
		*saved_wr = cpleng_ring.wr_index;
		HWA_TRACE(("%s: TxCpl: RD<%u> WR<%u>\n", __FUNCTION__,
			cpleng_ring.rd_index, cpleng_ring.wr_index));
		return FALSE;
	}

	HWA_ERROR(("%s: TxCpl: RD<%u> WR<%u>, stuck!!!\n", __FUNCTION__,
		cpleng_ring.rd_index, cpleng_ring.wr_index));

	return TRUE;
}

void
hwa_txcpl_monitor(hwa_dev_t *dev)
{
	HWA_ASSERT(dev != (hwa_dev_t*)NULL);

	if (hwa_txcpl_is_stuck(dev, &g_saved_rd, &g_saved_wr))
		g_txcpl_stuck_cnt++;
	else
		g_txcpl_stuck_cnt = 0; // Reset

	if (g_txcpl_stuck_cnt == TXCPL_STUCK_CNT_MAX) {
		g_txcpl_stuck_cnt = 0; // Reset
		//Trigger TxCpl doorbell
		PCIEDEV_D2H_TXCPL_DOORBELL_TOGGLE(dev->pciedev);
	}
} /* hwa_txcpl_monitor */

bool // Check if there is space to add workitem for the D2H TxCompletion common ring
hwa_txcple_resources_avail_check(struct hwa_dev *dev, void *p)
{
	uint8 frag_num;
	hwa_cple_t *txcple;

	HWA_FTRACE(HWA4b);

	// Audit pre-conditions
	HWA_AUDIT_DEV(dev);

	// Setup locals
	frag_num = 0;
	txcple = &dev->cpleng.txcple;

	ASSERT(PKTNEXT(dev->osh, p) == NULL);

	// frag_num could be 0 [pkt fetch]
	frag_num += PKTFRAGTOTNUM(dev->osh, p);

	if (frag_num > 1) {
		if (frag_num > txcple->awi_free) {
			__hwa_cple_refresh(txcple);
		}
		return (frag_num > txcple->awi_free) ? FALSE : TRUE;
	} else {
		if (__hwa_cple_prepare(txcple) == HWA_CPLE_AWI_NONE) {
			return FALSE;
		}
	}

	return TRUE;
}

// Reclaim more DBM hold by SW in TxCpl path.
void
hwa_txcple_sync(hwa_dev_t *dev)
{
	hwa_cple_t *txcple;

	// Audit pre-conditions
	HWA_AUDIT_DEV(dev);

	// Setup locals
	txcple = &dev->cpleng.txcple;

	// Always try to reclaim more DDBM hold by SW.
	// 1. Refresh TxCple to get room to avoid DDBM be queued in pciedev d2h_req_q.
	// 2. Drain DDBM in pciedev d2h_req_q.
	__hwa_cple_refresh(txcple);
	pciedev_hwa_d2h_req_q_send(dev->pciedev);
	__hwa_cple_refresh(txcple);
}

#ifdef HWA_PKTPGR_PCIEDEV_D2H_TXS_USE_PSPL
bool // Check if there is space to add workitem for the D2H txs packet
hwa_txcple_d2h_txs_pull_resources_avail_check(struct hwa_dev *dev)
{
	hwa_cple_t *txcple;

	// Audit pre-conditions
	HWA_AUDIT_DEV(dev);

	// Setup locals
	txcple = &dev->cpleng.txcple;

	// Refresh
	__hwa_cple_refresh(txcple);

	return (txcple->awi_free < HWA_PP_PKT_FRAGINFO_MAX) ? FALSE : TRUE;
}

void
hwa_txcple_pciedev_d2h_txs_push_to_host(hwa_dev_t *dev)
{
	pciedev_d2h_txs_push_to_host(dev->pciedev);
}

/* Push d2h_txs_q directly to HDBM before reinit, skipping the send-to-host ring.
 * pciedev_queue_d2h_txs_req_send() returns early (without pushing to HDBM) when
 * the host TXS ring is full, leaving items stuck in d2h_txs_q.  By using
 * pciedev_d2h_txs_push_to_host() we guarantee all items reach HDBM and are
 * tracked in d2h_txs_pqc for hwa_txcple_d2h_txs_pqc_recover() after hwa_enable().
 */
void
hwa_txcple_d2h_txs_pre_reinit(hwa_dev_t *dev)
{
	HWA_AUDIT_DEV(dev);

	/* pciedev_d2h_txs_push_to_host pushes d2h_txs_q -> HDBM without
	 * attempting to send to the host TXS ring.
	 */
	pciedev_d2h_txs_push_to_host(dev->pciedev);

	HWA_TRACE(("HWA[%d] %s: d2h_txs_pqc hbm_mpdu_count=%u pre-reinit\n",
		dev->unit, __FUNCTION__, dev->pciedev->d2h_txs_pqc.hbm_mpdu_count));
}

/* After hwa_reinit() re-enables the datapath, migrate the stale d2h_txs HDBM
 * chain (preserved by hwa_txcple_d2h_txs_pre_reinit()) to fresh DDBMs.
 *
 * Same algorithm as hwa_rxcple_cwi_pqc_recover():
 *   - allocate a new DDBM (no HBM credit: already counted at TX alloc time)
 *   - DMA-copy 320 bytes from old HDBM slot to new DDBM
 *   - restore pktmapid and data-buffer pointers
 *   - enqueue into the (empty) d2h_txs_q
 *   - advance via PKTLINK (host LO address after D2H push)
 * Then push d2h_txs_q back to HDBM; normal processing delivers them to the
 * host TXS ring via pciedev_queue_d2h_txs_req_send().
 */
void
hwa_txcple_d2h_txs_pqc_recover(hwa_dev_t *dev)
{
	hwa_pktpgr_t *pktpgr;
	struct dngl_bus *pciedev;
	hwa_pp_pqc_t *d2h_txs_pqc;
	uint16 hbm_mpdu_count, new_pktmapid;
	void *new_ddbm;
	struct lbuf *next_link;
	haddr64_t old_hdbm_haddr;

	HWA_AUDIT_DEV(dev);

	pktpgr = &dev->pktpgr;
	pciedev = dev->pciedev;
	d2h_txs_pqc = &pciedev->d2h_txs_pqc;

	if (d2h_txs_pqc->hbm_mpdu_count == 0) {
		return;
	}

	hbm_mpdu_count = d2h_txs_pqc->hbm_mpdu_count;

	HWA_TRACE(("HWA[%d] %s: recovering %u d2h_txs DDBMs from stale HDBM chain\n",
		dev->unit, __FUNCTION__, hbm_mpdu_count));

	/* Pre-compute HDBM address; HI is constant, MSB cleared for plain DMA. */
	old_hdbm_haddr = pktpgr->hostpktpool_haddr64;
	HADDR64_LO_SET(old_hdbm_haddr,
		HADDR64_LO(old_hdbm_haddr) +
		(uint32)d2h_txs_pqc->hbm_pktid_head * HWA_PP_LBUF_SZ);
	HADDR64_HI_SET(old_hdbm_haddr, HADDR64_HI(old_hdbm_haddr) & 0x7fffffff);

	/* Clear pqc; will be rebuilt by push below. */
	bzero(d2h_txs_pqc, sizeof(*d2h_txs_pqc));

	/* d2h_txs_q is empty after pre_reinit: reuse it directly. */
	ASSERT(spktq_empty(&pciedev->d2h_txs_q));

	while (hbm_mpdu_count-- > 0) {
		/* Allocate replacement DDBM without updating HBM credit:
		 * it was already decremented when the TX DDBM was first allocated.
		 */
		new_ddbm = hwa_txpost_txbuffer_get(dev, TRUE, FALSE);
		if (new_ddbm == NULL) {
			HWA_ERROR(("HWA[%d] %s: DDBM alloc failed\n",
				dev->unit, __FUNCTION__));
			OSL_SYS_HALT();
			break;
		}

		new_pktmapid = PKTMAPID(new_ddbm);

		if (hme_h2d_xfer(&old_hdbm_haddr, new_ddbm, HWA_PP_LBUF_SZ,
			TRUE, HME_USER_NOOP) < 0) {
			HWA_ERROR(("HWA[%d] %s: hme_h2d_xfer failed for haddr_lo=0x%x\n",
				dev->unit, __FUNCTION__, HADDR64_LO(old_hdbm_haddr)));
			OSL_SYS_HALT();
			break;
		}

		/* Save host LO of next HDBM slot before spktq_enq overwrites link. */
		next_link = (struct lbuf *)PKTLINK(new_ddbm);

		/* Restore fields overwritten by the DMA copy. */
		PKTMAPID(new_ddbm) = new_pktmapid;
		PKTSETTXBUF(dev->osh, new_ddbm, PKTPPBUFFERP(new_ddbm),
			HWA_PP_PKTDATABUF_TXFRAG_MAX_BYTES);

		/* Batch-push every HWA_PKTPGR_PAGEMGR_PSPL_ITER_LIMIT items.
		 * Pushing to HDBM causes HW to free DDBM slots back to the pool,
		 * making them available for hwa_txpost_txbuffer_get() in later
		 * iterations.  Without batching, recovery would exhaust the DDBM
		 * pool before completing the chain.
		 */
		spktq_enq(&pciedev->d2h_txs_q, new_ddbm);
		if (spktq_n_pkts(&pciedev->d2h_txs_q) >=
			HWA_PKTPGR_PAGEMGR_PSPL_ITER_LIMIT) {
			pciedev_d2h_txs_push_to_host(pciedev);
		}

		if (next_link != NULL) {
			HADDR64_LO_SET(old_hdbm_haddr, (uint32)(uintptr)next_link);
		}
	}

	/* Flush any remaining items (< HWA_PKTPGR_PAGEMGR_PSPL_ITER_LIMIT). */
	pciedev_d2h_txs_push_to_host(pciedev);

	HWA_TRACE(("HWA[%d] %s: recovery done, new hbm_mpdu_count=%u\n",
		dev->unit, __FUNCTION__, d2h_txs_pqc->hbm_mpdu_count));
}
#endif /* HWA_PKTPGR_PCIEDEV_D2H_TXS_USE_PSPL */

#if defined(PCIE_D2H_DOORBELL_RINGER)
void
hwa_rxcpl_pciedev_doorbell(struct hwa_dev *dev)
{
	pciedev_d2h_rxcpl_doorbell_toggle(dev->pciedev);
}
#endif
