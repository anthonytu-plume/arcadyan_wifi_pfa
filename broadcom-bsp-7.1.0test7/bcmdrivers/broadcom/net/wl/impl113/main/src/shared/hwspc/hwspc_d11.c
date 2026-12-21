/*
 * HWSPC library routines that are specific to MAC/D11 facing blocks.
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
#include <bcmstdlib_s.h>
#include <bcmpcie.h>
#include <bcmmsgbuf.h>
#include <d11_cfg.h>
#include <wl_export.h>
#include <wlc.h>
#include <wlc_hw.h>
#include <wlc_hw_priv.h>
#include <wlc_bmac.h>
#include <hwspc_lib.h>
#include <hwspc_audit.h>
#include <wlc_event_utils.h>
#include <wlc_macdbg.h>
#include <wlc_tx.h>
#include <wlc_rx.h>
#include <wlc_ampdu_rx.h>
#include <wlc_amsdu.h>
#ifdef WLCFP
#include <wlc_cfp.h>
#endif /* WLCFP */
#ifdef WLSQS
#include <wlc_sqs.h>
#endif /* WLSQS */
#ifdef WLSPP
#include <wlc_spp.h>
#endif /* WLSPP */
#if defined(HWSPC_SOUP_BUILD)
#include <hwspc_soup.h>
#endif /* HWSPC_SOUP_BUILD */
#if defined(WL_FWSPC)
#include <fwspc.h>
#endif /* WL_FWSPC */

#if defined(WL_MSGBUF)
#include <wl_msgbuf_priv.h>
#endif /* WL_MSGBUF */

// HWSPC debug/trace message verbose level
uint32 hwspc_msg_level =
#if defined(BCMDBG) || defined(HWSPC_DUMP)
	HWSPC_ERROR_VAL;
#else
	0;
#endif /* BCMDBG */

uint32 hwspc_dbg =
#if defined(BCMDBG) || defined(HWSPC_DUMP)
	(HWSPC_DBG_2A | HWSPC_DBG_3A | HWSPC_DBG_3B |
	HWSPC_DBG_4B);
#else
	0;
#endif /* BCMDBG || HWSPC_DUMP */

uint32 hwspc_pktdump_level = 0;

#ifdef HWSPC_RXPATH_BUILD
hwspc_rxfill_t *
BCMATTACHFN(hwspc_rxfill_attach)(hwspc_dev_t *dev)
{
	hwspc_rxfill_t *rxfill;

	HWSPC_ASSERT(dev != (hwspc_dev_t*)NULL);

	// Setup locals
	rxfill = &dev->rxfill;

	// Reset PageIn Rx recv histogram
	HWSPC_BCMDBG_EXPR(memset(rxfill->rx_recv_histogram, 0,
		sizeof(rxfill->rx_recv_histogram)));

	HWSPC_MLO_EXPR({
		HWSPC_BCMDBG_EXPR(memset(rxfill->mlo_recv_count, 0,
			sizeof(rxfill->mlo_recv_count)));
		/* Native default copycount */
		rxfill->mlo_rxmode.copycount = COPY_CNT_BYTES;
	});

#if defined(BCM_WKB_LITE)
	if (HWSPCREV_GE(dev->corerev, 142) &&
		HWSPC_BLK_IS_PHYS(dev, HWSPC_RXPOST_ID)) {
		dma64addr_t db_haddr64;
		uint32 val = 0; // 0xDADABABA;

		rxfill->rxpost_host_mem = MALLOCZ(dev->osh, sizeof(uint32));
		ASSERT(rxfill->rxpost_host_mem);

		OSL_VIRT_TO_PHYSADDR(dev->osh, rxfill->rxpost_host_mem, db_haddr64);
		db_haddr64.hi += dev->pcie_dma_h32;

		hwspc_sw_doorbell_request(dev, HWSPC_RX_DOORBELL, 0, db_haddr64, val);
	}
#endif /* BCM_WKB_LITE */

	return rxfill;
}

void
BCMATTACHFN(hwspc_rxfill_detach)(hwspc_rxfill_t *rxfill)
{
	return;
}

/*
 * -----------------------------------------------------------------------------
 * Section: HWSPC1b RxFill block ... may be used in Dongle and NIC mode
 * -----------------------------------------------------------------------------
 *
 * CONFIG:
 * -------
 * - hwspc_rxfill_fifo_attach() may be invoked by WL layer, after allocating the
 *   MAC FIFO0 and/or FIFO1 DMA descriptor rings. FIFO DMA descriptor rings will
 *   continue to be allocated by WL layer using hnddma library dma_ringalloc().
 *   WL layer will pass the MD descriptor ring parameters to HWSPC1b RxFill block
 *   at attach time using hwspc_rxfill_fifo_attach(). No registers are configured
 *   in this HWSPC1b RxFill library function, as hwspc_attach() may not yet be
 *   invoked.
 *
 * - hwspc_rxfill_init() may be invoked AFTER hwspc_rxfill_fifo_attach() is invoked.
 *   H2S and S2H interfaces are allocated and the HWSPC1b RxFill block is
 *   configured. RxFill relies on Rx Buffer Manager.
 *
 * RUNTIME:
 * --------
 * - hwspc_rxfill_free() handles rxBuffer free requests from upper layer.
 *   An RxBuffer may be paired with a host side buffer context saved in the RPH.
 *
 * - hwspc_rxfill_process() is invoked by the H2S WR index update
 *   interrupt path. The WR index will be updated when the D11 MAC completes
 *   packet reception into the Rx FIFO0 and FIFO1. This function processes the
 *   received packet from RD to WR index, by invoking the bound upper layer
 *   handler. The RPH and the rxBuffer pointer are handed to the upper layer
 *   handler, which may chose to convert to the native network stack packet
 *   context, e.g. mbuf, skbuff, fkbuf, lbuf. In Full Dongle, with .11 to .3
 *   conversion offloaded to the D11 MAC, the excplicit conversion to RxLbufFrag
 *   may be skipped and directly RxRordering using RxCpls may be performed.
 *
 * DEBUG:
 * ------
 * hwspc_rxfill_dump() debug support for HWSPC1b RxFill block
 *
 * -----------------------------------------------------------------------------
 */
/* Not a callback function, only a forward declaration */
static int do_hwspc_rxfill_bmac_recv(hwspc_dev_t *dev, wlc_info_t *wlc, void *rx_pkt,
	uint32 core, uint16 *ret_page_count);

static int hwspc_rxfill_bmac_done(void *context, uintptr arg1, uintptr arg2,
	uint32 core, uint32 rxfifo_cnt);

void // WL layer may directly configure HWSPC MAC FIFOs
hwspc_rxfill_fifo_attach(hwspc_dev_t *dev, uint32 core, uint32 fifo,
	uint32 depth, dma_addr64_t fifo_addr, uintptr dmarcv_ptr, uint32 rcvptrbase)
{
	hwspc_rxfill_t *rxfill; // HWSPC1b RxFill SW state

	HWSPC_TRACE(("%s PHASE MAC FIFO ATTACH wlc<%p> core<%u> fifo<%u>"
		" depth<%u> addr<0x%08x,0x%08x> dmarecv_ptr<0x%llx>\n",
		HWSPC1b, dev->wlc, core, fifo,
		depth, fifo_addr.loaddr, fifo_addr.hiaddr, dmarcv_ptr));

	// Audit parameters and pre-conditions
	HWSPC_ASSERT(core < HWSPC_RX_CORES_MAX);
	HWSPC_ASSERT(fifo < HWSPC_RXFIFO_MAX);
	HWSPC_ASSERT(depth != 0U);
	HWSPC_ASSERT((fifo_addr.loaddr | fifo_addr.hiaddr) != 0U);

	// Setup locals
	rxfill = &dev->rxfill;

	/* Save settings in local state
	 * Original Host address is carried in the rxfill i.e., without SI_PCIE_DMA_H32
	 * bit is applied at register write time in hwspc_rxfill_init
	 * Similar to dma_info_t::rxddoffsethigh
	 */
	rxfill->fifo_depth[core][fifo] = depth;
	rxfill->dmarcv_ptr[core][fifo] = dmarcv_ptr;
	rxfill->fifo_addr[core][fifo] = fifo_addr;
	rxfill->rcvptrbase[core][fifo] = rcvptrbase;

	// Mark FIFO as initialized. Used in construction of H2S RxFIFO interface
	rxfill->inited[core][fifo] = TRUE;

} // hwspc_rxfill_fifo_attach

int // HWSPC1b: Allocate resources configuration for HWSPC1b block
hwspc_rxfill_preinit(hwspc_rxfill_t *rxfill)
{
	hwspc_dev_t *dev;
	void *memory;
	uint32 core, depth, mem_sz;
	hwspc_rx_regs_t *rx_regs;
	dmaaddr_t pa;
	dma_addr64_t pa64;
	uint32 alloced;

	// Audit pre-conditions
	dev = HWSPC_DEV(rxfill);

	rxfill->config.rph_size = sizeof(hwspc_rxfill_rxfifo_t);
	/* Reserve space for SW RxStatus (WLC_RXHDR_LEN) */
	rxfill->config.d11_offset = ROUNDUP(WLC_RXHDR_LEN, 8);
	rxfill->config.d11b_offset = WKB_DB_HDRM_OFFSET + rxfill->config.d11_offset;
	rxfill->config.rx_size = PKTRXFRAGSZ;
	HWSPC_ASSERT(rxfill->config.rx_size <= WKB_DB_HDRM_BYTES);
	rxfill->config.d11b_length = rxfill->config.rx_size - rxfill->config.d11_offset;

	// Verify HWSPC1b block's structures
	HWSPC_ASSERT(sizeof(hwspc_rxfill_rxfifo_t) == HWSPC_RXFILL_RXFIFO_BYTES);

	// Only configure Core 0 for non-MLO. Core 1 ~ Core 4 will be configured after MLC_BIND.
	core = 0;
	rx_regs = HWSPC_DEV_RX_REGS(dev, core);

	depth = rxfill->fifo_depth[core][0];
	mem_sz = depth * sizeof(hwspc_rxfill_rxfifo_t);
	if (mem_sz == 0) {
		HWSPC_ERROR(("%s rxfifo core %u depth<%u> mem_sz<%u>\n",
			HWSPC1b, core, depth, mem_sz));
		goto failure;
	}

	// Allocate and initialize H2S "D11BDEST" interface
	// Let's force to 8B alignment in case the fastdma is set.
	if ((memory = DMA_ALLOC_CONSISTENT(dev->osh, mem_sz, 3, &alloced, &pa, 0)) == NULL) {
		HWSPC_ERROR(("%s rxfifo malloc size<%u> failure\n", HWSPC1b, mem_sz));
		HWSPC_ASSERT(memory != (void*)NULL);
		goto failure;
	}
	PHYSADDR64LOSET(pa64, PHYSADDRLO(pa));
	PHYSADDR64HISET(pa64, PHYSADDRHI(pa));
	ASSERT(ISALIGNED(memory, 8));
	bzero(memory, mem_sz);
	HWSPC_INFO(("%s rxfifo_ring +memory[%p,%u]\n", HWSPC1b, memory, mem_sz));

	hwspc_ring_init(dev, &rxfill->rxfifo_ring[core], "D11", HWSPC_RXFILL_ID,
		HWSPC_RING_H2S, HWSPC_RXFIFO_H2S_RING_NUM, depth,
		memory, pa64, alloced,
		&rx_regs->d11bdest_ring_wrindex,
		&rx_regs->d11bdest_ring_rdindex);

#ifdef HWSPC_MLO_BUILD
	if (dev->mlo_role == MLC_ROLE_MAP) {
		// Configure MAP MLO RX core 1 D11B memory
		hwspc_mlo_rxfill_preinit(&dev->rxfill, HWSPC_MLO_RX_CORE);
	}
#endif
	return HWSPC_SUCCESS;

failure:

	hwspc_rxfill_free(rxfill);

	return HWSPC_FAILURE;

}

void // HWSPC1b: Free resources for HWSPC1b block
hwspc_rxfill_free(hwspc_rxfill_t *rxfill)
{
	void *memory;
	uint32 core;
	hwspc_dev_t *dev;
	bool d11b_dgl = TRUE;
	uint32 alloced;
	dmaaddr_t pa;

	HWSPC_FTRACE(HWSPC1b);

	if (rxfill == (hwspc_rxfill_t*)NULL)
		return; // nothing to release done

	// Audit pre-conditions
	dev = HWSPC_DEV(rxfill);

	for (core = 0; core < HWSPC_RX_CORES_MAX; core++) {
		// Release resources used by HWSPC1b RxFill "D11BDEST" interface
		if (rxfill->rxfifo_ring[core].memory != (void *)NULL) {
			memory = rxfill->rxfifo_ring[core].memory;
			alloced = rxfill->rxfifo_ring[core].alloced;
			HWSPC_TRACE(("%s rxfifo_ring -memory[%p,%u]\n",
			       HWSPC1b, memory, alloced));
			if (d11b_dgl) {
				PHYSADDRLOSET(pa, PHYSADDR64LO(rxfill->rxfifo_ring[core].paddr64));
				PHYSADDRHISET(pa, PHYSADDR64HI(rxfill->rxfifo_ring[core].paddr64));
				DMA_FREE_CONSISTENT(dev->osh, memory, alloced, pa, 0);
			}
			hwspc_ring_fini(dev, &rxfill->rxfifo_ring[core]);
			rxfill->rxfifo_ring[core].memory = (void *)NULL;
		}
	}
}

#if defined(HNDRCH_HW)
/* Configure how much RCH (Rx Completion in Headroom) headroom D11 must
 * generate for the RX path. Always uses dev->regs: RXPATH (RXPOST/RXFILL/
 * RXDATA) must keep RCH support even on chips with no physical D3 HW for
 * the RXCPLE/TXCPLE/TXPOST (2b/4b/3a) blocks, since dev->has_d3_iface only
 * reflects those blocks, not RXPATH.
 */
static void
hwspc_rxfill_rch_config(hwspc_dev_t *dev)
{
	hwspc_regs_t *regs = dev->regs;
	uint32 val32;
	uint16 data_offset;
	bool cpl_max8;
	uint8 hdrm_offset;
	uint16 max_rch_sdu_cnt = 8;
	uint16 bcmpcie_rxcple_rch_size;

	if (!dev->rch_enab) {
		return;
	}

	data_offset = wl_rxcpl_get_data_offset((void *)dev->wlc);

	/* RCH preparation and DMA to RX buffer headroom */
	bcmpcie_rxcple_rch_size = BCMPCIE_RXCPLE_RCH_SIZE(max_rch_sdu_cnt);

	/* starting offset of RCH in host buffer headroom */
	hdrm_offset = bcmpcie_rxcple_rch_size / 4;

	/* Max's SDU's in an RCH. Supports only 4 or 8. */
	if (max_rch_sdu_cnt == 8) {
		cpl_max8 = TRUE;
	} else {
		ASSERT(max_rch_sdu_cnt == 4);
		cpl_max8 = FALSE;
	}

	val32 = (0U
		| BCM_SBF(data_offset, HWSPC_COMMON_RCH_CONFIG_RCH_DATA_OFFSET)
		| BCM_SBF(cpl_max8 ? 1 : 0, HWSPC_COMMON_RCH_CONFIG_RCH_CPL_MAX8)
		| BCM_SBF(0x1, HWSPC_COMMON_RCH_CONFIG_RCH_CPL_COMMONBIT64)
		| BCM_SBF(hdrm_offset, HWSPC_COMMON_RCH_CONFIG_RCH_HDRM_OFFSET)
		| 0U);
	HWSPC_WR_REG_NAME(dev, HWSPCce, regs, common, rch_config, val32);

	/* Set Host coherency for RCH DMA */
	val32 = HWSPC_RD_REG_NAME(dev, HWSPCce, regs, common, rch_dma_ctrl);
	val32 = BCM_CBF(val32, HWSPC_COMMON_RCH_DMA_CTRL_TEMPLATE_COHERENT)
		| BCM_SBF(dev->host_coherency,
				HWSPC_COMMON_RCH_DMA_CTRL_TEMPLATE_COHERENT);
	HWSPC_WR_REG_NAME(dev, HWSPCce, regs, common, rch_dma_ctrl, val32);

	/* Enable RCH generation in HWSPC per core will be done
	 * at hwspc_spc_init().
	 */
} /* hwspc_rxfill_rch_config */
#endif /* HNDRCH_HW */

int // HWSPC1b RxFill: Init RxFill interfaces AFTER MAC FIFOs are attached.
hwspc_rxfill_init(hwspc_rxfill_t *rxfill)
{
	//void *memory;
	uint32 val32, core, rxfill_min;
	uint32 ring_cfg, ring_intraggr; // S2H and H2S ring interfaces
	uint32 fifo0_cfg, fifo1_cfg, fifo_intraggr; // MAC RX FIFO0 and FIFO1
	hwspc_dev_t *dev;
	hwspc_rx_regs_t *rx_regs;
	uint16 val16;
	uint32 pp_desc_burst;
	uint32 burst_len;
	uint32 burst_len1;

	// Setup locals
	dev = HWSPC_DEV(rxfill);

	// Make a copy
	rxfill->rxp_data_buf_len = hwspc_rxpost_data_buf_len();

	// Compute values common to HWSPC1b RxFill FREEIDXSRC and D11BDEST interfaces

	// D0DEST and D1DEST use same SHIFT MASK values
	fifo_intraggr = (0U
		| BCM_SBF(HWSPC_RXFILL_FIFO_INTRAGGR_COUNT,
		        HWSPC_RX_D0DEST_INTRAGGR_SEQNUM_CFG_AGGR_COUNT)
		| BCM_SBF(HWSPC_RXFILL_FIFO_INTRAGGR_TMOUT,
		        HWSPC_RX_D0DEST_INTRAGGR_SEQNUM_CFG_AGGR_TIMER)
		| 0U);

	// Descritprs of D0 and D1 are aggregated and transferred to memory in burst.
	burst_len = 0;
	burst_len1 = (0U
		| BCM_SBIT(HWSPC_RX_D1DEST_INTRAGGR_SEQNUM_CFG_PP_DESC_BURST_LEN1)
		| 0U);

	pp_desc_burst = (0U
		/* If set, descritprs of D0 and D1 are aggregated and transferred
		 * to memory in burst.
		 */
		| BCM_SBIT(HWSPC_RX_D0DEST_INTRAGGR_SEQNUM_CFG_PP_DESC_BURST)
		/* If set, 4 descritprs of D0 and D1 are aggregated. Otherwise,
		 * 2 descriptors are aggregated.
		 */
		| BCM_SBF(burst_len, HWSPC_RX_D0DEST_INTRAGGR_SEQNUM_CFG_PP_DESC_BURST_LEN)
		/* Time out value to be used to force the descriptors transferred out.
		 * This is specified in 64 microseconds.
		 */
		| BCM_SBF(16, HWSPC_RX_D0DEST_INTRAGGR_SEQNUM_CFG_PP_DESC_TIMER)
		| 0U);

	// Same reg layout for both S2H FREEIDXSRC and H2S D11BDEST ring interfaces.
	// Using D11BDEST based SHIFT and MASK macros for programming registers

	// FREEIDXSRC and D11BDEST use same SHIFT and MASK values
	ring_cfg = (0U
		| BCM_SBF(0 /* dev->macif_placement */,
			HWSPC_RX_D11BDEST_RING_CFG_TEMPLATE_NOTPCIE)
		| BCM_SBF(0 /* dev->macif_coherency */,
			HWSPC_RX_D11BDEST_RING_CFG_TEMPLATE_COHERENT)
		| BCM_SBF(0, HWSPC_RX_D11BDEST_RING_CFG_TEMPLATE_ADDREXT)
		| 0U);

	// ring_intraggr configuration is applied FREEIDXSRC, D11BDEST,

	// FREEIDXSRC and D11BDEST use same SHIFT and MASK values
	ring_intraggr = (0U
		| BCM_SBF(HWSPC_RXFILL_RING_INTRAGGR_COUNT,
		        HWSPC_RX_D11BDEST_INTRAGGR_SEQNUM_CFG_AGGR_COUNT)
		| BCM_SBF(HWSPC_RXFILL_RING_INTRAGGR_TMOUT,
		        HWSPC_RX_D11BDEST_INTRAGGR_SEQNUM_CFG_AGGR_TIMER)
		| 0U);

	// Configure HWSPC1b "FREEIDXSRC" and "D11BDEST" interfaces for inited cores
	for (core = 0; core < HWSPC_RX_CORES_MAX; core++)
	{
		uint32 notpcie = 0, coherent = 0;

		if (rxfill->inited[core][0] == FALSE) {
			continue;
		}

#if defined(BCMMLC) && defined(HWSPC_MLO_BUILD)
		if (HWSPC_RX_CORE_IS_MLO(core) && !MLO_UNIT_IS_ACTIVE(dev->mlc_dev, core - 1)) {
			continue;
		}
#endif /* BCMMLC && HWSPC_MLO_BUILD */

		rx_regs = HWSPC_DEV_RX_REGS(dev, core);

#ifdef HWSPC_MLO_BUILD
		// AAP don't need to configure RX fifo register setting for core 1 ~ core 4
		if ((dev->mlo_role == MLC_ROLE_AAP) && (core >= HWSPC_MLO_RX_CORE)) {
			goto rxfill_init_skip;
		}
#endif

		// Decide the fifo notpcie and coherent values

		// Same register layout for both "D0DEST" and "D1DEST"
		// Using D0DEST SHIFT and MASK macros for depth and coherency settings
		fifo0_cfg = (
			BCM_SBF(coherent, HWSPC_RX_D0DEST_RING_CFG_TEMPLATE_COHERENT) |
			BCM_SBF(rxfill->fifo_depth[core][0], HWSPC_RX_D0DEST_RING_CFG_DEPTH));

#if defined(HWSPC_MLO_BUILD)
		// Turn on WFC to avoid racing condition.
		// Symptom: "Descriptor protocol error" on Aux link in Veloce.
		// The core 0 and 1 are local.
		if (core >= 2) {
			fifo0_cfg |= BCM_SBIT(HWSPC_RX_D0DEST_RING_CFG_TEMPLATE_WRITE_COMP);
		}
#endif
		fifo1_cfg = fifo0_cfg;

		ASSERT((WKB_DB_PYLD_OFFSET % 8) == 0);
		/* Fifo0 offset should be offset of wkbuff_t::data */
		fifo0_cfg |= BCM_SBF((WKB_DB_PYLD_OFFSET / 8), HWSPC_RX_D0DEST_RING_CFG_D0_OFFSET);

		// Configure HWSPC MAC FIFO0
		HWSPC_WR_REG_ADDR(dev, HWSPC1b, &rx_regs->d0dest_ring_addr_lo,
			rxfill->fifo_addr[core][0].loaddr);
		HWSPC_WR_REG_ADDR(dev, HWSPC1b, &rx_regs->d0dest_ring_addr_hi,
			rxfill->fifo_addr[core][0].hiaddr | dev->pcie_dma_h32);
		HWSPC_WR_REG_ADDR(dev, HWSPC1b, &rx_regs->d0dest_ring_cfg, fifo0_cfg);
		HWSPC_WR_REG_ADDR(dev, HWSPC1b, &rx_regs->d0dest_intraggr_seqnum_cfg,
			(fifo_intraggr | pp_desc_burst));

		// Assert FIFO0 and FIFO1 are both present and depths are equal
		HWSPC_ASSERT(rxfill->inited[core][1] == TRUE);
		HWSPC_ASSERT(rxfill->fifo_depth[core][1] == rxfill->fifo_depth[core][0]);

		// Configure HWSPC MAC FIFO1 for FullDongle mode HWSPC1b RxFill block
		HWSPC_WR_REG_ADDR(dev, HWSPC1b, &rx_regs->d1dest_ring_addr_lo,
			rxfill->fifo_addr[core][1].loaddr);
		HWSPC_WR_REG_ADDR(dev, HWSPC1b, &rx_regs->d1dest_ring_addr_hi,
			rxfill->fifo_addr[core][1].hiaddr | dev->pcie_dma_h32);
		HWSPC_WR_REG_ADDR(dev, HWSPC1b, &rx_regs->d1dest_ring_cfg, fifo1_cfg);
		HWSPC_WR_REG_ADDR(dev, HWSPC1b, &rx_regs->d1dest_intraggr_seqnum_cfg,
			(fifo_intraggr | burst_len1));

		// Initialize H2S "D11BDEST" interface
		//memory = rxfill->rxfifo_ring[core].memory;
		val32 = PHYSADDR64LO(rxfill->rxfifo_ring[core].paddr64);
		HWSPC_WR_REG_ADDR(dev, HWSPC1b, &rx_regs->d11bdest_ring_addr_lo, val32);
		val32 = PHYSADDR64HI(rxfill->rxfifo_ring[core].paddr64) | dev->pcie_dma_h32;
		HWSPC_WR_REG_ADDR(dev, HWSPC1b, &rx_regs->d11bdest_ring_addr_hi, val32);
		val32 = (0U
			| ring_cfg
			| BCM_SBF(rxfill->rxfifo_ring[core].depth, HWSPC_RX_D11BDEST_RING_CFG_DEPTH)
			| BCM_SBIT(HWSPC_RX_D11BDEST_RING_CFG_SEQ_NO_CHK)
			| BCM_SBIT(HWSPC_RX_D11BDEST_RING_CFG_SEQ_NO_INSERT))
			| BCM_SBIT(HWSPC_RX_D11BDEST_RING_CFG_INDEX_AFTER_MAC);
		HWSPC_WR_REG_ADDR(dev, HWSPC1b, &rx_regs->d11bdest_ring_cfg, val32);
		// Enable burst write to DDR for HWSPC2.4
		ring_intraggr |= (0U
			| BCM_SBIT(HWSPC_RX_D11BDEST_INTRAGGR_SEQNUM_CFG_D11B_DESC_BURST)
			| BCM_SBF(2,
			        HWSPC_RX_D11BDEST_INTRAGGR_SEQNUM_CFG_D11B_DESC_BURST_LEN)
			| 0U);
		HWSPC_WR_REG_ADDR(dev, HWSPC1b, &rx_regs->d11bdest_intraggr_seqnum_cfg,
			ring_intraggr);

		// Configure d11b read fifo max items
		{
			uint8 max_items;

			max_items = HWSPC_D11B_LOCAL_MEM_SIZE(dev->corerev) /
				sizeof(hwspc_rxpost_wi_t);
			val32 = HWSPC_RD_REG_ADDR(dev, HWSPC1b,
				&rx_regs->d11bread_localfifo_cfg_status);
			val32 = BCM_CBF(val32,
				HWSPC_RX_D11BREAD_LOCALFIFO_CFG_STATUS_D11BREADFIFO_MAX_ITEMS);
			val32 |= BCM_SBF(max_items,
				HWSPC_RX_D11BREAD_LOCALFIFO_CFG_STATUS_D11BREADFIFO_MAX_ITEMS);
			HWSPC_WR_REG_ADDR(dev, HWSPC1b,
				&rx_regs->d11bread_localfifo_cfg_status, val32);
		}

		if (core == 0) {
			// HWSPC1b RxFill bypass is disabled by default ... unless HWSPC1b is broken
			val32 = BCM_SBF(0, HWSPC_RX_RXPMGR_CFG_BYPASS);
			// Res_maxitem was the depth of 1a prefetch fifo. Reset value was 1.
			val32 |= BCM_SBF(1, HWSPC_RX_RXPMGR_CFG_RES_MAXITEM);
			HWSPC_WR_REG_ADDR(dev, HWSPC1b, &rx_regs->rxpmgr_cfg, val32);
		}

		if (HWSPCREV_GE(dev->corerev, 139)) {
			val32 = HWSPC_RD_REG_ADDR(dev, HWSPC1b, &rx_regs->in_pre_cfg);

			// multiple outstanding reading of MSDU configuration
			if (HWSPCREV_GE(dev->corerev, 142)) {
				// 6721C0
				val32 |= (0U
					| BCM_SBF(9, HWSPC_RX_IN_PRE_CFG_PRE_SUB_CNT)
					| 0U);
			} else {
				// 6775
				val32 |= (0U
					| BCM_SBF(3, HWSPC_RX_IN_PRE_CFG_PRE_SUB_CNT)
					| 0U);
			}
			HWSPC_WR_REG_ADDR(dev, HWSPC1b, &rx_regs->in_pre_cfg, val32);
		}

		// Setup the minimum number of descriptors threshold for FIFO refilling
		rxfill_min = rxfill->fifo_depth[core][0] / 2;

		val32 = BCM_SBF(rxfill_min, HWSPC_RX_MAC_COUNTER_CTRL_POSTCNT);
		HWSPC_WR_REG_ADDR(dev, HWSPC1b, &rx_regs->mac_counter_ctrl, val32);

		val32 = BCM_SBF(rxfill_min, HWSPC_RX_MAC_COUNTER_CTRL1_POSTCNT);
		HWSPC_WR_REG_ADDR(dev, HWSPC1b, &rx_regs->mac_counter_ctrl1, val32);

		// Setup SW alert threshold and duration for FIFO starvation
		val32 = (0U
			| BCM_SBF(HWSPC_RXFILL_FIFO_ALERT_THRESHOLD,
			        HWSPC_RX_FW_ALERT_CFG_ALERT_THRESH)
			| BCM_SBF(HWSPC_RXFILL_FIFO_ALERT_DURATION,
			        HWSPC_RX_FW_ALERT_CFG_ALERT_TIMER)
			| 0U);
		HWSPC_WR_REG_ADDR(dev, HWSPC1b, &rx_regs->fw_alert_cfg, val32);

		// fw_rxcompensate ... not required

		// Setup RxFILL Ctrl0
		val32 = (0U
			// | BCM_SBIT(HWSPC_RX_RXFILL_CTRL0_RPH_COMPRESS_ENABLE) NA in HWSPC2.0
			| BCM_SBIT(HWSPC_RX_RXFILL_CTRL0_WAIT_FOR_D11B_DONE)
			// RX Descr1 buffers based on MAC IF placement in dongle SysMem
			| BCM_SBF(notpcie, HWSPC_RX_RXFILL_CTRL0_TEMPLATE_NOTPCIE)
			| BCM_SBF(coherent, HWSPC_RX_RXFILL_CTRL0_TEMPLATE_COHERENT)
			| BCM_SBF(0, HWSPC_RX_RXFILL_CTRL0_TEMPLATE_ADDREXT)
			// Core1 shares RXP from Core0
			| BCM_SBIT(HWSPC_RX_RXFILL_CTRL0_USE_CORE0_RXP)
			// rph_size is padded to 16 bytes
			| BCM_SBF(rxfill->config.rph_size, HWSPC_RX_RXFILL_CTRL0_RPHSIZE)
			| 0U);

		HWSPC_WR_REG_ADDR(dev, HWSPC1b, &rx_regs->rxfill_ctrl0, val32);

		/* d11b_offset should be multiple of 8 */
		ASSERT((rxfill->config.d11b_offset % 8) == 0);
		// Setup RxFILL Ctrl1
		val32 = (0U
			| BCM_SBF(rxfill->config.d11b_length,
				HWSPC_RX_RXFILL_CTRL1_D1_LEN)
			| BCM_SBF((rxfill->config.d11b_offset / 8),
				HWSPC_RX_RXFILL_CTRL1_D1_OFFSET)
			| BCM_SBF(HWSPC_RXFILL_MIN_FETCH_THRESH_RXP,
				HWSPC_RX_RXFILL_CTRL1_MIN_FETCH_THRESH_RXP)
			| BCM_SBF(0 /* dev->macif_coherency */,
				HWSPC_RX_RXFILL_CTRL1_TEMPLATE_COHERENT_NONDMA)
			| 0U);
		HWSPC_WR_REG_ADDR(dev, HWSPC1b, &rx_regs->rxfill_ctrl1, val32);

		// Setup RxPost to RPH Compression
		val32 = 0U; // No compression in HWSPC-2.0
		HWSPC_WR_REG_ADDR(dev, HWSPC1b, &rx_regs->rxfill_compresslo, val32);
		HWSPC_WR_REG_ADDR(dev, HWSPC1b, &rx_regs->rxfill_compresshi, val32);

		// Reference sbhnddma.h descriptor control flags 1
		// NotPcie bit#18: This field must be zero for receive descriptors
		val32 = (0U
			// bits 15:00 - reserved, will cause protocol error if not set to 0
			// | D64_CTRL1_FIXEDBURST
			| D64_CTRL1_COHERENT
			// | D64_CTRL1_NOTPCIE
			// | D64_CTRL1_DS
			//   bits 27:20 - core specific flags
			//   bit  28    - D64_CTRL1_EOT will be set by HWSPC1b
			//   bit  29    - D64_CTRL1_IOC will be set by HWSPC1b
			//   bit  30    - D64_CTRL1_EOF will be set by HWSPC1b
			//   bit  31    - D64_CTRL1_SOF will be set by HWSPC1b
			| 0U);
		HWSPC_WR_REG_ADDR(dev, HWSPC1b, &rx_regs->rxfill_desc0_templ_lo, val32);
		HWSPC_WR_REG_ADDR(dev, HWSPC1b, &rx_regs->rxfill_desc1_templ_lo, val32);

		// Reference sbhnddma.h descriptor control flags 2
		val32 = (0U
			// bits 47:32 - buffer byte count will be set by HWSPC1b
			// bits 49:48 - address extension is 0
			// bit  50    - D64_CTRL2_PARITY parity always calculated internally
			// bits 63:51 - reserved, will cause protocol error if not set to 0
			| 0U);
		HWSPC_WR_REG_ADDR(dev, HWSPC1b, &rx_regs->rxfill_desc0_templ_hi, val32);
		HWSPC_WR_REG_ADDR(dev, HWSPC1b, &rx_regs->rxfill_desc1_templ_hi, val32);

#ifdef HWSPC_MLO_BUILD
rxfill_init_skip:
#endif

		{
			uint32 d0dest_ring_r2m, mac_counter_r2m;
			uint32 dstmac = 0;
			uint32 dstid = 0;

			if (core > 0) {
				dstmac = 1;
				dstid = core - 1;
			}

			// CRBCAD11MAC-6058:Direct path to RX DMA Last index update for FIFO0/FIFO1
			d0dest_ring_r2m = (0U
				| BCM_SBIT(HWSPC_RX_D0DEST_RING_R2M_UPD_R2M)
				| BCM_SBF(dev->dma_idx_unit_mode,
					HWSPC_RX_D0DEST_RING_R2M_UPD_R2M_DESC)
				| BCM_SBIT(HWSPC_RX_D0DEST_RING_R2M_UPD_RX2MLC)
				| BCM_SBF(4, HWSPC_RX_D0DEST_RING_R2M_UPD_MLC_AGGR_TIMER)
				| BCM_SBF(dstid, HWSPC_RX_D0DEST_RING_R2M_UPD_MLC_DSTID)
				| BCM_SBF(dstmac, HWSPC_RX_D0DEST_RING_R2M_UPD_MLC_DSTMAC)
				| 0U);

			mac_counter_r2m = (0U
				| BCM_SBIT(HWSPC_RX_MAC_COUNTER_R2M_MAC_CNT_MLC2RX)
				|0U);

			/* Set RX2MLC_SPC_MPDU_BUS bit in MAC_COUNTER_R2M for MPDU mode */
			if (dev->mpdu_mode) {
				mac_counter_r2m |=
					BCM_SBIT(HWSPC_RX_MAC_COUNTER_R2M_RX2MLC_SPC_MPDU_BUS);
			}
#ifdef HWSPC_MLO_BUILD
			// Configuration for MAP
			// Set upd_mlc in RX1/D0DEST_RING_R2M as 1.
			// Set upd_mlc_dstid in RX2/D0DEST_RING_R2M as 1(id of AAP1).
			// Set upd_mlc_dstmac in RX2/D0DEST_RING_R2M as 1(MAC1 of AAP1).
			// Set mac_cnt_mlc in RX2/MAC_COUNTER_R2M as 1.
			if ((dev->mlo_role == MLC_ROLE_MAP) && (core >= 2)) {
				d0dest_ring_r2m |=
					BCM_SBIT(HWSPC_RX_D0DEST_RING_R2M_UPD_RX2MLC);

				d0dest_ring_r2m |=
					BCM_SBF((core - 1),
						HWSPC_RX_D0DEST_RING_R2M_UPD_MLC_DSTID)
					| BCM_SBF(HWSPC_MLO_RX_CORE,
						HWSPC_RX_D0DEST_RING_R2M_UPD_MLC_DSTMAC);

				mac_counter_r2m |=
					BCM_SBIT(HWSPC_RX_MAC_COUNTER_R2M_MAC_CNT_MLC2RX);
			}

			// Configuration for AAP1
			// Set upd_mlc in RX1/D0DEST_RING_R2M as 1.
			// Set mac_cnt_mlc in RX1/MAC_COUNTER_R2M as 1.
			// Set mac_cnt_mlc_dstid in RX1/MAC_COUNTER_R2M as 0(id of MAP)
			// Set mac_cnt_mlc_dstrx in RX1/MAC_COUNTER_R2M as 2(RX2 of MAP)
			if ((dev->mlo_role == MLC_ROLE_AAP) && (core == 1)) {
				d0dest_ring_r2m = BCM_CBF(d0dest_ring_r2m,
					HWSPC_RX_D0DEST_RING_R2M_UPD_R2M_DESC);

				d0dest_ring_r2m |=
					BCM_SBIT(HWSPC_RX_D0DEST_RING_R2M_UPD_MLC2RX);

				mac_counter_r2m |=
					BCM_SBIT(HWSPC_RX_MAC_COUNTER_R2M_MAC_CNT_RX2MLC);

			}
#endif /* HWSPC_MLO_BUILD */
			HWSPC_WR_REG_ADDR(dev, HWSPC1b, &rx_regs->d0dest_ring_r2m, d0dest_ring_r2m);
			HWSPC_WR_REG_ADDR(dev, HWSPC1b, &rx_regs->mac_counter_r2m, mac_counter_r2m);
		}

	} // for core

	if (HWSPC_BLK_IS_PHYS(dev, HWSPC_RXFILL_ID)) {
		if (hwspc_rxpath_get_mpdu_mode(dev)) {
			// MPDU mode configuration for RXDMA_HWIF_CTRL
			val32 = HWSPC_RD_REG_ADDR(dev, HWSPC1b,
				&dev->mlo_mac_regs->rxdma_hwif_ctrl);
			val32 = BCM_CBIT(val32, _RXDMA_HWIF_CTRL_RXDMA_MSDU_UPD_EN);
			val32 |= BCM_SBIT(_RXDMA_HWIF_CTRL_RXDMA_MPDU_UPD_EN);
			HWSPC_MLO_EXPR({
				val32 = BCM_CBIT(val32, _RXDMA_HWIF_CTRL_MLO_RXDMA_MSDU_UPD_EN);
				val32 |= BCM_SBIT(_RXDMA_HWIF_CTRL_MLO_RXDMA_MPDU_UPD_EN);
			});
			HWSPC_WR_REG_ADDR(dev, HWSPC1b,
				&dev->mlo_mac_regs->rxdma_hwif_ctrl, val32);

			// Enable MAC2HWA msducnt output
			val16 = wlc_read_ihr(dev->wlc, D11_MAC2HWA_CTRL0(dev->wlc));
			val16 |= BCM_SBIT(D11_RXE_MAC2HWA_CTRL0_MSDUCNT_EN);
			HWSPC_MLO_EXPR({
				val16 |= BCM_SBIT(D11_RXE_MAC2HWA_CTRL0_MLO_MSDUCNT_EN);
			});
			wlc_write_ihr(dev->wlc, D11_MAC2HWA_CTRL0(dev->wlc), val16);
		}

		// Enable Req-Ack based interface between MAC-HWSPC on rx DMA is enabled.
		val16 = BCM_SBIT(_HWA_MACIF_CTL_RXDMAEN);
		HWSPC_UPD_REG16_ADDR(HWSPC1b, &dev->mac_regs->hwa_macif_ctl,
			val16, _HWA_MACIF_CTL_RXDMAEN);
	}

#if defined(HNDRCH_HW)
	if (!dev->inited) {
		hwspc_rxfill_rch_config(dev);
	}
#endif /* HNDRCH_HW */

	return HWSPC_SUCCESS;

} // hwspc_rxfill_init

int // HWSPC1b RxFill: Deinit RxFill interfaces
hwspc_rxfill_deinit(hwspc_rxfill_t *rxfill)
{
	hwspc_dev_t *dev;
	void *pkt, *ldr_next;

	// Setup locals
	dev = HWSPC_DEV(rxfill);

	// Free any accumulated packets in rx_head/rx_tail
	if (rxfill->rx_head) {
		pkt = rxfill->rx_head;
		while (pkt) {
			ldr_next = PKTLINK(pkt);
			PKTSETLINK(pkt, NULL);
			PKTFREE(dev->osh, pkt, FALSE);
			pkt = ldr_next;
		}
		rxfill->rx_head = rxfill->rx_tail = NULL;
	}

	// Clear trans_id
	rxfill->trans_id = 0;

	if (HWSPC_BLK_IS_PHYS(dev, HWSPC_RXFILL_ID)) {
		// Disable Req-Ack based interface between MAC-HWSPC on rx DMA.
		HWSPC_UPD_REG16_ADDR(HWSPC1b, &dev->mac_regs->hwa_macif_ctl,
			0, _HWA_MACIF_CTL_RXDMAEN);
	}

	return HWSPC_SUCCESS;
}

int // Fetch all RxBuffers
hwspc_rxfill_d11b_fetch_all(hwspc_dev_t *dev, uint32 core)
{
	hwspc_rxfill_t *rxfill; // SW rxfill state
	hwspc_ring_t *rxfifo_ring; // D11BDEST RxFIFO ring
	hwspc_rxfill_rxfifo_t *d11b_elem; // element in D11BDEST RxFIFO ring
	uint16 depth;
	uint32 val32, wr_idx, rd22_idx, wr_idx_dir;
	hwspc_rx_regs_t *rx_regs;
	bool rxcpl_pend;

	// Audit parameters and pre-conditions
	HWSPC_DEV_AUDIT(dev);
	HWSPC_ASSERT(core < HWSPC_RX_CORES_MAX);

	// Setup locals
	rxfill = &dev->rxfill;
	rxfifo_ring = &rxfill->rxfifo_ring[core];
	rx_regs = HWSPC_DEV_RX_REGS(dev, core);
	rxcpl_pend = FALSE;

	// Read D11B ring RD, WR index
	val32 = HWSPC_RD_REG_ADDR(dev, HWSPC1b, &rx_regs->d11bdest_ring_wrindex);
	wr_idx = BCM_GBF(val32, HWSPC_RX_D11BDEST_RING_WRINDEX_WR_INDEX);
	HWSPC_INFO(("d11bdest_ring_wrindex<0x%x,%d>\n", val32, wr_idx));
	val32 = HWSPC_RD_REG_ADDR(dev, HWSPC1b, &rx_regs->d11bdest_ring_rdindex);
	rd22_idx = BCM_GBF(val32, HWSPC_RX_D11BDEST_RING_RDINDEX_RD22_INDEX);
	HWSPC_INFO(("d11bdest_ring_rdindex<0x%x,%d>\n", val32, rd22_idx));
	val32 = HWSPC_RD_REG_ADDR(dev, HWSPC1b, &rx_regs->d11bdest_ring_wrindex_dir);
	wr_idx_dir = BCM_GBF(val32, HWSPC_RX_D11BDEST_RING_WRINDEX_DIR_WR_INDEX_DIRECT);
	HWSPC_INFO(("d11bdest_ring_wrindex_dir<0x%x,%d>\n", val32, wr_idx_dir));
	depth = rxfifo_ring->depth;

	BCM_REFERENCE(wr_idx);

	if (rxfifo_ring->memory == NULL)
		return BCME_ERROR;

	HWSPC_INFO(("%s reclaim core<%u> rxbuffers RD<%u> WR<%u> WRDIR<%u> dirty <%u>\n",
		HWSPC1b, core, rd22_idx, wr_idx, wr_idx_dir, NTXPACTIVE(rd22_idx, wr_idx, depth)));

	while (rd22_idx != wr_idx_dir) {

		d11b_elem = HWSPC_RING_ELEM(hwspc_rxfill_rxfifo_t, rxfifo_ring, rd22_idx);

		{
			hwspc_rxpath_queue_rxcomplete_fast(dev, d11b_elem);
			rxcpl_pend = TRUE;
		}

		// Next
		rd22_idx = (rd22_idx + 1) % depth;
	}

	// Commit
	if (rxcpl_pend) {
		hwspc_rxpath_xmit_rxcomplete_fast(dev);
	}

	return BCME_OK;
}

#if defined(HWSPC_DUMP)
void
hwspc_rxdata_dump_pkt(void *pkt, struct bcmstrbuf *b,
	const char *title, bool one_shot, bool force)
{
	/* Raw dump if need. */
	if (!force && !(hwspc_pktdump_level & HWSPC_PKTDUMP_RXDATA)) {
		return;
	}

	hwspc_pkt_dump(HWSPC_RXDATA_ID, pkt, b, title, 0, one_shot, FALSE);
}
#endif /* HWSPC_DUMP */

#if defined(BCMDBG) || defined(HWSPC_DUMP)
void // Debug support for HWSPC1b RxFill block
hwspc_rxfill_dump(hwspc_rxfill_t *rxfill, struct bcmstrbuf *b, bool verbose, uint32 core)
{
	hwspc_dev_t *dev;
	uint32 fifo;

	// Setup locals
	dev = HWSPC_DEV(rxfill);

	HWSPC_BPRINT(b, "%s dump<%p>\n", HWSPC1b, rxfill);

	if (rxfill == (hwspc_rxfill_t*)NULL)
		return;

	if (rxfill->inited[core][0] == FALSE)
		return;

	HWSPC_BPRINT(b, "+ core%u\n", core);

	HWSPC_STATS_EXPR(
		HWSPC_BPRINT(b, "+ rxfree_cnt<%u> rxfifo_cnt<%u>\n",
			rxfill->rxfree_cnt[core], rxfill->rxfifo_cnt[core]));
	HWSPC_BPRINT(b, "+ rxgiants<%u>\n", rxfill->rxgiants[core]);

	hwspc_ring_dump(dev, &rxfill->rxfifo_ring[core], b, "+ rxfifo_ring");
	for (fifo = 0; fifo < HWSPC_RXFIFO_MAX; fifo++) { // per inited fifo
		if (rxfill->inited[core][fifo] == TRUE) {
			HWSPC_BPRINT(b, "+ core%u fifo%u<0x%08x,0x%08x>"
				" depth<%u> dmarcv_ptr<0x%llx> rcvptrbase<0x%08x>\n",
				core, fifo,
				rxfill->fifo_addr[core][fifo].loaddr,
				rxfill->fifo_addr[core][fifo].hiaddr,
				rxfill->fifo_depth[core][fifo],
				(unsigned long long)rxfill->dmarcv_ptr[core][fifo],
				rxfill->rcvptrbase[core][fifo]);
		}
	} // for fifo

} // hwspc_rxfill_dump

#if defined(WLTEST) || defined(HWSPC_DUMP)

// Debug dump of various Transfer Status, using RXPMGR TRFSTATUS layout
#define HWSPC_RXFILL_TFRSTATUS_DECLARE(mgr) \
void hwspc_rxfill_##mgr##_tfrstatus(hwspc_rxfill_t *rxfill, uint32 core) { \
	hwspc_dev_t *dev = HWSPC_DEV(rxfill); \
	hwspc_rx_regs_t *rx_regs = HWSPC_DEV_RX_REGS(dev, core); \
	uint32 _val32; \
	_val32 = HWSPC_RD_REG_ADDR(dev, HWSPC1b, &rx_regs->mgr##_tfrstatus); \
	HWSPC_PRINT("%s core<%u> %s_tfrstatus<%u> sz<%u> occup<%u> avail<%u>\n", \
		HWSPC1b, core, #mgr, \
		BCM_GBF(_val32, HWSPC_RX_RXPMGR_TFRSTATUS_STATE), \
		BCM_GBF(_val32, HWSPC_RX_RXPMGR_TFRSTATUS_TRANSFER_SIZE), \
		BCM_GBF(_val32, HWSPC_RX_RXPMGR_TFRSTATUS_SRC_OCCUPIED_EL), \
		BCM_GBF(_val32, HWSPC_RX_RXPMGR_TFRSTATUS_DEST_SPACE_AVAIL_EL)); \
}
HWSPC_RXFILL_TFRSTATUS_DECLARE(rxpmgr);     // hwspc_rxfill_rxpmgr_tfrstatus
HWSPC_RXFILL_TFRSTATUS_DECLARE(d0mgr);      // hwspc_rxfill_d0mgr_tfrstatus
HWSPC_RXFILL_TFRSTATUS_DECLARE(d1mgr);      // hwspc_rxfill_d1mgr_tfrstatus
HWSPC_RXFILL_TFRSTATUS_DECLARE(d11bmgr);    // hwspc_rxfill_d11bmgr_tfrstatus

// Debug dump of various localfifo configuration, using RXP LOCALFIFO CFG STATUS
#define HWSPC_RXFILL_LOCALFIFO_STATUS_DECLARE(mgr) \
void hwspc_rxfill_##mgr##_localfifo_status(hwspc_rxfill_t *rxfill, uint32 core) { \
	hwspc_dev_t *dev = HWSPC_DEV(rxfill); \
	hwspc_rx_regs_t *rx_regs = HWSPC_DEV_RX_REGS(dev, core); \
	uint32 _val32; \
	_val32 = HWSPC_RD_REG_ADDR(dev, HWSPC1b, &rx_regs->mgr##_localfifo_cfg_status); \
	HWSPC_PRINT("%s core<%u> %s_localfifo_cfg_status " \
		"max_items<%u> wrptr<%u> rdptr<%u> notempty<%u> isfull<%u>\n", \
		HWSPC1b, core, #mgr, \
		BCM_GBF(_val32, \
			HWSPC_RX_RXP_LOCALFIFO_CFG_STATUS_RXPDESTFIFO_MAX_ITEMS), \
		BCM_GBF(_val32, \
			HWSPC_RX_RXP_LOCALFIFO_CFG_STATUS_RXPDESTFIFO_WRPTR), \
		BCM_GBF(_val32, \
			HWSPC_RX_RXP_LOCALFIFO_CFG_STATUS_RXPDESTFIFO_RDPTR), \
		BCM_GBF(_val32, \
			HWSPC_RX_RXP_LOCALFIFO_CFG_STATUS_RXPDESTFIFO_NOTEMPTY), \
		BCM_GBF(_val32, \
			HWSPC_RX_RXP_LOCALFIFO_CFG_STATUS_RXPDESTFIFO_FULL)); \
}
HWSPC_RXFILL_LOCALFIFO_STATUS_DECLARE(rxp);  // hwspc_rxfill_rxp_localfifo_status
HWSPC_RXFILL_LOCALFIFO_STATUS_DECLARE(d0);   // hwspc_rxfill_d0_localfifo_status
HWSPC_RXFILL_LOCALFIFO_STATUS_DECLARE(d1);   // hwspc_rxfill_d1_localfifo_status
HWSPC_RXFILL_LOCALFIFO_STATUS_DECLARE(d11b); // hwspc_rxfill_d11b_localfifo_status

void // Dump the HWSPC1b RxFill status
hwspc_rxfill_status(hwspc_rxfill_t *rxfill, uint32 core)
{
	uint32 val32;
	hwspc_dev_t *dev;
	hwspc_rx_regs_t *rx_regs;

	dev = HWSPC_DEV(rxfill);
	rx_regs = HWSPC_DEV_RX_REGS(dev, core);

	val32 = HWSPC_RD_REG_ADDR(dev, HWSPC1b, &rx_regs->rxfill_status0);

	HWSPC_PRINT("%s status<%u> fih_buf_valid<%u> "
		"rxpf[empty<%u> mac<%u>] full[d0<%u> d1<%u> d11b<%u>] d11b_avail<%u> "
		"buf_index<%u>\n",
		HWSPC1b, BCM_GBF(val32, HWSPC_RX_RXFILL_STATUS0_STATE),
		BCM_GBIT(val32, HWSPC_RX_RXFILL_STATUS0_FIH_BUF_VALID),
		BCM_GBIT(val32, HWSPC_RX_RXFILL_STATUS0_RXPF_EMPTY),
		BCM_GBIT(val32, HWSPC_RX_RXFILL_STATUS0_RXPF_EMPTY_FOR_MAC),
		BCM_GBIT(val32, HWSPC_RX_RXFILL_STATUS0_D0_FULL),
		BCM_GBIT(val32, HWSPC_RX_RXFILL_STATUS0_D1_FULL),
		BCM_GBIT(val32, HWSPC_RX_RXFILL_STATUS0_D11B_FULL),
		BCM_GBIT(val32, HWSPC_RX_RXFILL_STATUS0_POPPED_BUF_AVAIL),
		BCM_GBIT(val32, HWSPC_RX_RXFILL_STATUS0_BUF_INDEX));

} // hwspc_rxfill_status

#endif

#endif

#if defined(HWSPC_SOUP_BUILD)
/** SOUP to HWSPC notifier to update RxFIFOs LD index for the given core */
int
hwspc_rxfill_ld_upd(hwspc_dev_t *dev, uint8 core, uint16 fifo_ld)
{
	hnddma_t *di;
	wlc_info_t *wlc;
	uint32 fifo;

	wlc = (wlc_info_t *)dev->wlc;

	HWSPC_ASSERT(BCMSPLITRX_ENAB(wlc));

#if defined(HWSPC_MLO_BUILD)
	if (core >= HWSPC_MLO_RX_CORE) {
		di = WLC_HW_MLO_RX_DI(wlc, RX_MLO_FIFO4);
		fifo = (uint8)(RX_FIFO2 + (core * SPLIT_RX_FIFO_NUM));
	} else
#endif /* HWSPC_MLO_BUILD */
	{
		di = WLC_HW_DI(wlc, RX_FIFO1);
		fifo = RX_FIFO1;
	}

	dma_rx_ld_upd(di, fifo, fifo_ld);

	return HWSPC_SUCCESS;
} // hwspc_rxfill_ld_upd

/** hwspc_rxfill_get_cd - Get the Latest CD for the SplitRx pair FIFO for the given core */
int
hwspc_rxfill_get_cd(hwspc_dev_t *dev, uint32 core, uint16 *d0_fifo_cd, uint16 *d1_fifo_cd)
{
	hnddma_t *di_f0, *di_f1;
	uint32 fifo;

#if defined(WL_MLO)
	if (core > 0) {
		fifo = (uint32)(RX_FIFO2 + (core * SPLIT_RX_FIFO_NUM)) - 1;
		di_f0 = WLC_HW_MLO_RX_DI(dev->wlc, fifo);
		di_f1 = WLC_HW_MLO_RX_DI(dev->wlc, fifo + 1);

	} else
#endif /* WL_MLO */
	{
		fifo = RX_FIFO;
		di_f0 = WLC_HW_DI(dev->wlc, fifo);
		di_f1 = WLC_HW_DI(dev->wlc, fifo + 1);
	}

	*d0_fifo_cd = dma_rx_cd_get(di_f0, fifo);
	*d1_fifo_cd = dma_rx_cd_get(di_f1, fifo + 1);

	return HWSPC_SUCCESS;
} // hwspc_rxfill_get_cd
#endif /* HWSPC_SOUP_BUILD */

/**
 * Trigger Autonomous RxFill
 * - API will
 *    - Refresh RxPost Write index in HWSPC registers
 *    - Send dummy RxCple SW doorbell to Host to trigger RxPost ring refill
 *    - RxFill RPC event to the model as it doesn't has "wake on write" HW signals
 * - Invoked
 *    - during RxPath state events
 *    - In WLAN watchdog, used as a recovery if stalled due to out-of-resources
 */
void
hwspc_rxfill_rqst(hwspc_dev_t *dev, uint32 fifo)
{
	uint16 core = 0;

	HWSPC_ASSERT(fifo <= RX_FIFOS_MAX);
	BCM_REFERENCE(core);

	// Refresh the RxPost write index
	hwspc_rxpost_wridx_update(dev);

#if defined(HWSPC_SOUP_BUILD)
	if ((fifo < RX_FIFOS_MAX) && HWSPC_BLK_IS_VIRT(dev, HWSPC_RXFILL_ID)) {
		bool soup_rxfill = TRUE;

#if defined(HWSPC_MLO_BUILD)
		if (IS_MLO_RXFIFO(fifo)) {
			if (dev->mlo_role == MLC_ROLE_MAP) {
				core = MLO_RXFIFO_TO_MLOUNIT(fifo) + 1;
			} else {
				soup_rxfill = FALSE;
			}
		}
#endif /* HWSPC_MLO_BUILD */

		// Trigger RxFill request to the SOUP MODEL
		if (soup_rxfill) {
			soup_rpc_invoke(dev, SOUP_RPC_CMD_H2S_RXFILL_CORE_RQST, &core);
		}
	}
#endif /* HWSPC_SOUP_BUILD */

#ifdef HWSPC_RXCPLE_BUILD
	/* Notify Host process to refresh RxPost Ring */
	hwspc_xxcple_doorbell_intr(dev, HWSPC_RXCPL_DOORBELL);
#endif /* HWSPC_RXCPLE_BUILD */

} // hwspc_rxfill_rqst

// SPP RXP SPC-In Rqst function
uint16
hwspc_rxp_in(void* ctx, uint8 trans, uint16 core, uint16 pkt_count, uint32 flags)
{
	wlc_info_t *wlc;
	hwspc_dev_t *dev;
	hwspc_rxfill_t *rxfill;
	hwspc_in_rqst_d11_rxfifo_t rqst;
	uint16 splitidx = 1; // D11 RxFIFO (RxFIFO 1/4/6/8)
	int trans_id = HWSPC_FAILURE;

	dev = (hwspc_dev_t *)ctx;
	rxfill = &dev->rxfill;
	wlc = (wlc_info_t *)dev->wlc;

	rqst.trans_cmd          = trans;
	rqst.need_resp          = HWSPC_RESP_REQD;
	rqst.tagged             = HWSPC_CMD_NOT_TAGGED;
	rqst.assist_enables     = HWSPC_ASSIST_EN_AUDIT |
		HWSPC_ASSIST_EN_AGGR |
		(dev->pvmap_enab ? HWSPC_ASSIST_EN_PVMAP : 0);
	rqst.pdu_bound          = MIN(pkt_count, HWSPC_RXFILL_SPC_RQST_PDU_THRESHOLD);
	rqst.sdu_threshold      = pkt_count; // SPP RXP will operate only on SDUs
	rqst.fifo_id            = core;
	rqst.fifo_depth         = rxfill->fifo_depth[core][splitidx];
	PHYSADDR64LOSET(rqst.fifo_base_paddr64,
		PHYSADDR64LO(rxfill->fifo_addr[core][splitidx]));
	PHYSADDR64HISET(rqst.fifo_base_paddr64,
		PHYSADDR64HI(rxfill->fifo_addr[core][splitidx]) | dev->pcie_dma_h32);
	rqst.trans_arg16        = core;

	trans_id = hwspc_spc_request(dev, hwspc_in_rqst_ring, &rqst);
	if (trans_id == HWSPC_FAILURE) {
		HWSPC_TRACE(("%s IN::RQST RXPROCESS[%d] failure pkt<%u> bound<%u>\n",
			HWSPC2a, core, pkt_count, rqst.pdu_bound));
		return 0;
	}

	HWSPC_SPC_DBG(HWSPC_DBG_RXDATA, ">>> IN::RQST RXPROCESS[%d] trans_id<%d> pdu_bound<%u>\n",
		core, trans_id, rqst.pdu_bound);

	// Increase the in rx pkt request counter.
	HWSPC_COUNT_INC(dev->spc.in_rxpkt_tot.rqst, 1);
	HWSPC_COUNT_HWM(dev->spc.in_rxpkt_tot.rqst, dev->spc.in_rxpkt_tot.rqst_hwm);
	HWSPC_MLO_EXPR({
		HWSPC_ASSERT(core < HWSPC_RX_CORES_MAX);
		HWSPC_COUNT_INC(dev->spc.in_rxpkt[core].rqst, 1);
		HWSPC_COUNT_HWM(dev->spc.in_rxpkt[core].rqst, dev->spc.in_rxpkt[core].rqst_hwm);
	});

	return pkt_count;

}   // hwspc_rxp_in();

#if defined(WLSPP)
/* Aggregate resp_sdu_backlog[] across all RX cores, for SPP WAR telemetry
 * (see wlc_spp_rxp_war_backlog_upd()).
 */
static uint32
hwspc_rxfill_resp_sdu_backlog_tot(hwspc_rxfill_t *rxfill)
{
	uint32 core, tot;

	tot = 0;
	for (core = 0; core < HWSPC_RX_CORES_MAX; core++) {
		tot += rxfill->resp_sdu_backlog[core];
	}

	return tot;
}
#endif /* WLSPP */

int
hwspc_rxfill_in_rx_req(hwspc_dev_t *dev, uint32 core, bool bound, bool *reschedule)
{
	wlc_info_t *wlc;
	uint8 trans;
	uint16 rxpkt_ready;
	uint32 val32, write_peeked, write;
	hwspc_rxfill_t *rxfill;
	hwspc_ring_t *ring;
	hwspc_rx_regs_t *rx_regs;
#if !defined(WLSPP)
	hwspc_in_rqst_d11_rxfifo_t rqst;
	uint16 splitidx = 1; // D11 RxFIFO (RxFIFO 1/4/6/8)
	int trans_id = HWSPC_FAILURE;
#endif
	HWSPC_SPC_DBG_EXPR(uint32 read);
	HWSPC_SPC_DBG_EXPR(uint32 read22);

	// Audit parameters and pre-conditions
	HWSPC_DEV_AUDIT(dev);
	HWSPC_ASSERT(core < HWSPC_RX_CORES_MAX);
	HWSPC_ASSERT(dev->rxpath_enab);

	//Setup locals
	wlc = (wlc_info_t *)dev->wlc;
	rxfill = &(dev)->rxfill;
	BCM_REFERENCE(wlc);
	BCM_REFERENCE(trans);

	ring = &rxfill->rxfifo_ring[core];
	rx_regs = HWSPC_DEV_RX_REGS(dev, core);

	HWSPC_SPC_DBG_EXPR({
		val32 = HWSPC_RD_REG_ADDR(dev, HWSPC1b, &rx_regs->d11bdest_ring_rdindex);
		read = BCM_GBF(val32, HWSPC_RX_D11BDEST_RING_RDINDEX_RD_INDEX);
		read22 = BCM_GBF(val32, HWSPC_RX_D11BDEST_RING_RDINDEX_RD22_INDEX);
	});

	val32 = HWSPC_RD_REG_ADDR(dev, HWSPC1b, &rx_regs->d11bdest_ring_wrindex);
	write = BCM_GBF(val32, HWSPC_RX_D11BDEST_RING_WRINDEX_WR_INDEX);

	write_peeked = HWSPC_RING_STATE(ring)->write;

	/* New rx packets to be paged in */
	rxpkt_ready = NTXPACTIVE(write_peeked, write, ring->depth);

	if (rxfill->resp_sdu_backlog[core]) {
		uint16 rollback_cnt = MIN(rxpkt_ready, rxfill->resp_sdu_backlog[core]);

		rxfill->resp_sdu_backlog[core] -= rollback_cnt;
#if defined(WLSPP)
		wlc_spp_rxp_war_backlog_upd(dev->wlc,
			hwspc_rxfill_resp_sdu_backlog_tot(rxfill));
#endif /* WLSPP */
		write_peeked = (HWSPC_RING_STATE(ring)->write +
				(ring->depth - rollback_cnt)) % ring->depth;

		/* Update SW write and recalculate new rx packets to be paged in */
		HWSPC_RING_STATE(ring)->write = write_peeked;

		rxpkt_ready = NTXPACTIVE(write_peeked, write, ring->depth);
	}

	if (rxpkt_ready >= ring->depth) {
		HWSPC_ERROR(("%s: RX[%d] rxpkt_ready %u >= depth %u; "
			"write_peeked %u ahead of hw_write %u -- resyncing\n",
			__FUNCTION__, core, rxpkt_ready, ring->depth,
			write_peeked, write));
		HWSPC_RING_STATE(ring)->write = write;
		HWSPC_ASSERT(rxpkt_ready < ring->depth);
		return HWSPC_SUCCESS;
	}

	HWSPC_SPC_DBG(HWSPC_DBG_RXDATA, "  RX[%d]: write<%d>  write_peeked <%d>"
		"read<%d/%d> rxpkt_ready<%d>\n", core, write, write_peeked,
		read, read22, rxpkt_ready);

	if (rxpkt_ready == 0) {
		return HWSPC_SUCCESS;
	}

#if defined(HWSPC_6721B0_WAR)
	if (HWSPCREV_LT(dev->corerev, 139) &&
		HWSPC_BLK_IS_PHYS(dev, HWSPC_RXDATA_ID)) {
		uint32 spp_pending = wlc_spp_rxp_req_pend_cnt(dev->wlc, core);
		if ((spp_pending + rxpkt_ready) > ring->depth) {
			/* Too many pending with SPP, lets not request more */
			return HWSPC_SUCCESS;
		}
	}
#endif /* HWSPC_6721B0_WAR */

	trans = HWSPC_CALLBACK_RXDATA;

#if defined(WLSPP)
	/* Submit SPP RXP request */
	wlc_spp_rxp_req(wlc, trans, core, rxpkt_ready, 0);
#else /* !WLSPP */

#if defined(HWSPC_AUDIT)
	{
		wl_msgbuf_ring_t *ring;
		uint16 count, ringid, rd_idx;

		ring = wl_msgbuf_cmnring_get(dev->wl, WL_MSGBUF_H2D_COMMON_RXPOST);
		ASSERT(ring);
		ringid = WL_MSGBUF_RINGID(ring);
		rd_idx = wl_msgbuf_dma_indx_get(wl, H2D_DMA_INDX_RD_UPD, ringid);

		hwspc_audit_rxpost_wi_dump(dev, WL_MSGBUF_DMABUF_VA(ring),
			rd_idx, rxpkt_ready, WL_MSGBUF_MAX(ring), "RXPOST");
	}
#endif /* HWSPC_AUDIT */

	rqst.trans_cmd          = trans;
	rqst.need_resp          = HWSPC_RESP_REQD;
	rqst.tagged             = HWSPC_CMD_NOT_TAGGED;
	rqst.assist_enables     = HWSPC_ASSIST_EN_AUDIT |
		HWSPC_ASSIST_EN_AGGR |
		(dev->pvmap_enab ? HWSPC_ASSIST_EN_PVMAP : 0);
	rqst.pdu_bound          = MIN(rxpkt_ready, HWSPC_RXFILL_SPC_RQST_PDU_THRESHOLD);
	rqst.sdu_threshold      = rxpkt_ready;
	rqst.fifo_id            = core;
	rqst.fifo_depth         = rxfill->fifo_depth[core][splitidx];
	PHYSADDR64LOSET(rqst.fifo_base_paddr64,
		PHYSADDR64LO(rxfill->fifo_addr[core][splitidx]));
	PHYSADDR64HISET(rqst.fifo_base_paddr64,
		PHYSADDR64HI(rxfill->fifo_addr[core][splitidx]) | dev->pcie_dma_h32);
	rqst.trans_arg16        = core;

	trans_id = hwspc_spc_request(dev, hwspc_in_rqst_ring, &rqst);
	if (trans_id == HWSPC_FAILURE) {
		HWSPC_ERROR(("%s IN::RQST RXPROCESS[%d] failure pkt<%u> bound<%u>\n",
			HWSPC2a, core, rxpkt_ready, rqst.pdu_bound));
		return HWSPC_FAILURE;
	}

	// Increase the in rx pkt request counter.
	HWSPC_COUNT_INC(dev->spc.in_rxpkt_tot.rqst, 1);
	HWSPC_COUNT_HWM(dev->spc.in_rxpkt_tot.rqst, dev->spc.in_rxpkt_tot.rqst_hwm);
	HWSPC_MLO_EXPR({
		HWSPC_ASSERT(core < HWSPC_RX_CORES_MAX);
		HWSPC_COUNT_INC(dev->spc.in_rxpkt[core].rqst, 1);
		HWSPC_COUNT_HWM(dev->spc.in_rxpkt[core].rqst, dev->spc.in_rxpkt[core].rqst_hwm);
	});
#endif /* !WLSPP */

	/* Update write peeked index */
	HWSPC_RING_STATE(ring)->write = ((HWSPC_RING_STATE(ring)->write + rxpkt_ready) %
		ring->depth);

	return HWSPC_SUCCESS;
}   // hwspc_rxfill_in_rx_req()

#if defined(HWSPC_6721B0_WAR)
static void
hwspc_rxdata_fixup_sob_lo14(hwspc_dev_t *dev, wkbuff_t *ldr)
{
	uint16 frag_idx;

	if (dev->pvmap_enab || HWSPCREV_GE(dev->corerev, 142)) {
		return;
	}

	for (frag_idx = 0; frag_idx < ldr->frag_num; frag_idx++) {
		void *frag_data = wkb_frag_data(ldr, frag_idx);
		uint16 expect_lo14;

		HWSPC_ASSERT(frag_data != NULL);

		expect_lo14 = WKB_DB_ADDR_TO_KEY_SOB_LO14(
			(uintptr)BCM_PDATA_TO_PSTART(frag_data));
		if (ldr->frag_key[frag_idx].db_sob_lo14 != expect_lo14) {
			HWSPC_TRACE(("%s: RXDATA fixed sob_lo14 frag_ix<%d>/<%d> "
				"stored<0x%x> expect<0x%x> frag_data<0x%llx>\n",
				__FUNCTION__, frag_idx, ldr->frag_num,
				ldr->frag_key[frag_idx].db_sob_lo14, expect_lo14,
				(unsigned long long)(uintptr)frag_data));
			ldr->frag_key[frag_idx].db_sob_lo14 = expect_lo14;
		}
	}
}
#endif /* HWSPC_6721B0_WAR */

static void
hwspc_rxpath_pktlist_free(hwspc_dev_t *dev, uint16 pkt_count, uint16 sdu_count,
	void *pktlist_head, void *pktlist_tail)
{
	void *pkt, *link, *iter_tail;
	uint16 pdu_count, frag_count;

	HWSPC_DEV_AUDIT(dev);

	HWSPC_ASSERT(pktlist_head);
	HWSPC_ASSERT(pktlist_tail);
	HWSPC_ASSERT(PKTLINK(pktlist_tail) == NULL);

	HWSPC_ASSERT(pkt_count > 0);
	HWSPC_ASSERT(sdu_count > 0);

	pdu_count = 0;
	frag_count = 0;
	pkt = pktlist_head;
	iter_tail = NULL;

	while (pkt) {
		link = PKTLINK(pkt);
		PKTSETLINK(pkt, NULL);

		iter_tail = pkt;

		frag_count += pkttotsegcnt(dev->osh, pkt);
		pdu_count++;

#ifdef HWSPC_RXCPLE_BUILD
#if defined(HWSPC_6721B0_WAR)
		hwspc_rxdata_fixup_sob_lo14(dev, PNBUFF_2_WKBUFF(pkt));
#endif /* HWSPC_6721B0_WAR */
		hwspc_rxcple_queue_rxcomplete_fast(dev, pkt);
#else /* ! HWSPC_RXCPLE_BUILD */
		PKTFREE(dev->osh, pkt, FALSE);
#endif /* ! HWSPC_RXCPLE_BUILD */

		pkt = link;

	}

	HWSPC_ASSERT(pdu_count == pkt_count);
	HWSPC_ASSERT(iter_tail == pktlist_tail);
	HWSPC_ASSERT(frag_count == sdu_count);

	// Commit.
	hwspc_rxpath_xmit_rxcomplete_fast(dev);
}

int
hwspc_rxfill_in_rx_rsp(hwspc_dev_t *dev, uint32 core, hwspc_in_resp_d11_rxfifo_t *resp,
	uint16 rqst_sdu_count)
{
	hwspc_rxfill_t *rxfill;
	hwspc_spc_t *spc;
	hwspc_ring_t *ring;
	wlc_info_t *wlc;
	int32 pending_sdu_count;
	uint16 sdu_count;
	uint8 trans_id;

	HWSPC_DEV_AUDIT(dev);
	HWSPC_ASSERT(resp != NULL);

	// Setup locals from response
	sdu_count   = resp->sdu_count;
	trans_id    = resp->trans_id;

	// Setup locals
	rxfill      = &dev->rxfill;
	ring	    = &rxfill->rxfifo_ring[core];
	spc         = &dev->spc;
	wlc         = (wlc_info_t *)dev->wlc;

	// Adjust write_peeked index if HW does not response all requested page_count
	pending_sdu_count = rqst_sdu_count - sdu_count;
	if (pending_sdu_count) {
		uint32 write_peeked;
		bool adjust_spp_pend = FALSE;
		uint32 val32;
		uint32 write;
		hwspc_rx_regs_t *rx_regs = HWSPC_DEV_RX_REGS(dev, core);

#if defined(BCMDBG) || defined(HWSPC_DUMP)
		uint32 read22;
		val32 = HWSPC_RD_REG_ADDR(dev, HWSPC1b, &rx_regs->d11bdest_ring_rdindex);
		read22 = BCM_GBF(val32, HWSPC_RX_D11BDEST_RING_RDINDEX_RD22_INDEX);
#endif
		val32 = HWSPC_RD_REG_ADDR(dev, HWSPC1b, &rx_regs->d11bdest_ring_wrindex);
		write = BCM_GBF(val32, HWSPC_RX_D11BDEST_RING_WRINDEX_WR_INDEX);

		BCM_REFERENCE(adjust_spp_pend);

		if (pending_sdu_count < 0) {
			uint32 over = (uint32)ABS(pending_sdu_count);
			uint32 avail, adv;

			avail = NTXPACTIVE(HWSPC_RING_STATE(ring)->write, write,
				ring->depth);

			adv = over;
			if (adv > avail) {
				HWSPC_TRACE(("%s: RX[%d] over-deliver %u exceeds ring avail "
					"%u; clamping (wp %u hw_wr %u)\n", __FUNCTION__, core,
					over, avail, HWSPC_RING_STATE(ring)->write, write));
				HWSPC_ASSERT(HWSPCREV_LE(dev->corerev, 139));
				rxfill->resp_sdu_backlog[core] += (adv - avail);
#if defined(WLSPP)
				wlc_spp_rxp_war_backlog_upd(dev->wlc,
					hwspc_rxfill_resp_sdu_backlog_tot(rxfill));
#endif /* WLSPP */
				adv = avail;
			}

			/* Advance write peeked index (clamped to available ring slots) */
			write_peeked = (HWSPC_RING_STATE(ring)->write + adv) % ring->depth;

			// Add over counting delta (diagnostic; use the true over-count)
			HWSPC_COUNT_INC(spc->in_rxpkt_tot.in_transit, over);
			HWSPC_MLO_EXPR({
				HWSPC_COUNT_INC(spc->in_rxpkt[core].in_transit, over);
			})

			/* Only the clamped count maps to real ring slots / SPP pending. */
			pending_sdu_count = (int32)adv;

			adjust_spp_pend = (adv > 0);
		} else {
			HWSPC_ASSERT(pending_sdu_count > 0);

			if (rxfill->resp_sdu_backlog[core]) {
				uint16 rollback_cnt =
					MIN(pending_sdu_count, rxfill->resp_sdu_backlog[core]);
				rxfill->resp_sdu_backlog[core] -= rollback_cnt;
#if defined(WLSPP)
				wlc_spp_rxp_war_backlog_upd(dev->wlc,
					hwspc_rxfill_resp_sdu_backlog_tot(rxfill));
#endif /* WLSPP */
				pending_sdu_count -= rollback_cnt;
			}

			/* Roll back write peeked index */
			HWSPC_ASSERT(pending_sdu_count < ring->depth);
			write_peeked = (HWSPC_RING_STATE(ring)->write +
				(ring->depth - pending_sdu_count)) % ring->depth;

			// Add over counting delta
			HWSPC_COUNT_DEC(spc->in_rxpkt_tot.in_transit, pending_sdu_count);
			HWSPC_MLO_EXPR({
				HWSPC_COUNT_DEC(spc->in_rxpkt[core].in_transit, pending_sdu_count);
			})
		}

		HWSPC_RING_STATE(ring)->write = write_peeked;

		HWSPC_INFO(("ROLLBACK: rqst_sdu_count %u sdu_count %u, "
			"wr:%u rd:%u wp:%u/%u\n", rqst_sdu_count, sdu_count,
			write, read22, HWSPC_RING_STATE(ring)->write, write_peeked));

#if defined(WLSPP)
		if (adjust_spp_pend) {
			uint16 unconsumed;

			/* Check if more rx packets are ready */
			(void)hwspc_rxfill_in_rx_req(dev, core, HWSPC_PROCESS_BOUND, NULL);

			/* Adjust the SPP counters if we have received more than
			 * what SPP accounted already. SPP may have already scheduled
			 * (and drained its own pend count for) some of this excess on
			 * its own; carry forward whatever wlc_spp_rxp_decr_pend_cnt()
			 * could not apply instead of dropping it or forcing an
			 * underflow of the SPP counters.
			 */
			unconsumed = wlc_spp_rxp_decr_pend_cnt(dev->wlc, core, pending_sdu_count);
			if (unconsumed) {
				rxfill->resp_sdu_backlog[core] += unconsumed;
				wlc_spp_rxp_war_backlog_upd(dev->wlc,
					hwspc_rxfill_resp_sdu_backlog_tot(rxfill));
			}
		}
#endif /* WLSPP */
	}

	// Might not be accurate; Use it only for debug logging/validation
	HWSPC_RING_STATE(ring)->read =
		(HWSPC_RING_STATE(ring)->read + sdu_count) % ring->depth;

	/* Check if more rx packets are ready */
	(void)hwspc_rxfill_in_rx_req(dev, core, HWSPC_PROCESS_BOUND, NULL);

	if (resp->pdu_count == 0) {
		HWSPC_INFO(("%s: pkt_count is 0\n", __FUNCTION__));
		return BCME_NOTREADY; // For PHYRXS
	}

	HWSPC_BCMDBG_EXPR({
		uint index;
		index = ((resp->pdu_count - 1) >> HWSPC_IN_RX_RECV_HISTOGRAM_UNIT_SHIFT);
		if (index >= HWSPC_IN_RX_RECV_HISTOGRAM_MAX)
			rxfill->rx_recv_histogram[HWSPC_IN_RX_RECV_HISTOGRAM_MAX-1]++;
		else
			rxfill->rx_recv_histogram[index]++;
	});

	HWSPC_MLO_EXPR(HWSPC_BCMDBG_EXPR({
		HWSPC_ASSERT(core < HWSPC_RX_CORES_MAX);
		rxfill->mlo_recv_count[core] += resp->pdu_count;
	}));

	// Track transaction ID for accumulation
	if (rxfill->rx_head == NULL) {
		/* First pktlist for this transaction */
		rxfill->trans_id = trans_id;
		/* Read and save TSF register once */
		rxfill->tsf_l = wlc_bmac_get_tsf_fast(wlc->hw);
	} else {
		/* Audit: verify transaction ID matches */
		HWSPC_ASSERT(rxfill->trans_id == trans_id);
	}

	return BCME_OK;
}   // hwspc_rxfill_in_rx_rsp()

static INLINE int
do_hwspc_rxfill_bmac_recv(hwspc_dev_t *dev, wlc_info_t *wlc, void *rx_pkt,
		uint32 core, uint16 *frag_count)
{
	int ret;
	uint16 pktlen;
	uint8 fifo;
	hwspc_rxfill_t *rxfill;
	wlc_d11rxhdr_t *wrxh = NULL;
	d11rxhdr_t *rxh = NULL;
	uint16 ldr_seg_cnt = 0;
	uint16 frag_num;
	void *pkt;
	int i;

	HWSPC_DEV_AUDIT(dev);
	HWSPC_ASSERT(rx_pkt);

	// Setup locals
	ret = BCME_OK;
	rxfill = &dev->rxfill;

#if defined(HWSPC_MLO_BUILD)
	if (core >= HWSPC_MLO_RX_CORE) {
		fifo = (uint8)(RX_FIFO2 + (core * SPLIT_RX_FIFO_NUM));
	} else
#endif /* HWSPC_MLO_BUILD */
	{
		fifo = RX_FIFO1;
	}

	/* Audit before pass to WL */
	pktlen = PKTLEN(dev->osh, rx_pkt);

	if (pktlen == 0) {
		HWSPC_ERROR(("%s: Runt frame length %d, drop it @ %p\n",
			__FUNCTION__, pktlen, rx_pkt));
		ret = BCME_RXFAIL;
		goto toss;
	}

	// Frame length checking.
	pktlen += wlc->hwrxoff;
	if (pktlen == wlc->hwrxoff ||
		pktlen > rxfill->config.rx_size) {
		HWSPC_ERROR(("%s: Invalid rx frame length %d, drop it @ %p\n",
			__FUNCTION__, pktlen, rx_pkt));
		rxfill->rxgiants[core]++;
		ret = BCME_RXFAIL;
		goto toss;
	}

	pkt = rx_pkt;

	while (pkt) {
		frag_num = PKTFRAGCNT(dev->osh, pkt);
		ldr_seg_cnt += (frag_num + 1);

		// Reset correct len, include hwrxoff
		PKTSETLEN(dev->osh, pkt, PKTLEN(dev->osh, pkt) + wlc->hwrxoff);
		PKTSETRXFRAG(dev->osh, pkt);
		// Mark it as a MSGBUF packet; Used for recycling in PKTFREE
		PKTSETMSGBUF(dev->osh, pkt);

		HWSPC_ASSERT(PKTFLOWID(pkt) == 0);
		HWSPC_ASSERT(PKTHOSTPKTID(pkt, LB_FRAG1) > 0);
		HWSPC_ASSERT(PKTFRAGLEN(dev->osh, pkt, LB_FRAG1) > 0);
		HWSPC_ASSERT(PKTFRAGDATA(dev->osh, pkt, LB_FRAG1) != NULL);

		// HW sets data pointer to D11 RX Status, push WLC_RXHDR_LEN bytes to SW RXHDR
		rxh = (d11rxhdr_t *)PKTDATA(dev->osh, pkt);
		wrxh = (wlc_d11rxhdr_t *)PKTPUSH(dev->osh, pkt, WLC_RXHDR_LEN);

		wlc_bmac_init_sw_rxsts(wlc, wrxh, rxfill->tsf_l);

		HWSPC_ASSERT(D11RXHDR_GE129_ACCESS_VAL(rxh, fifo) != RX_FIFO2);
		/* fixup the "fifo" field in d11rxhdr_t */
		*(D11RXHDR_GE129_ACCESS_REF(rxh, fifo)) = (uint8)fifo;

		for (i = 0; i < frag_num; i++) {
			HWSPC_ASSERT(PKTHOSTPKTID(pkt, i) > 0);
			HWSPC_ASSERT(PKTFRAGLEN(dev->osh, pkt, i) > 0);
			HWSPC_ASSERT(PKTFRAGDATA(dev->osh, pkt, i) != NULL);

			rxh = (d11rxhdr_t *)(wlc->splitrx_extraheadroom +
				PKTFRAGHEAD(dev->osh, pkt, i));
			wrxh = CONTAINEROF(rxh, wlc_d11rxhdr_t, rxhdr);

			wlc_bmac_init_sw_rxsts(wlc, wrxh, rxfill->tsf_l);

			HWSPC_ASSERT(D11RXHDR_GE129_ACCESS_VAL(rxh, fifo) != RX_FIFO2);
			/* fixup the "fifo" field in d11rxhdr_t */
			*(D11RXHDR_GE129_ACCESS_REF(rxh, fifo)) = (uint8)fifo;
		}

		pkt = PKTNEXT(dev->osh, pkt);
	}

	HWSPC_ASSERT(ldr_seg_cnt <= MAX_SPCRX_SUBFRAMES);
	// Return frag_count to caller.
	*frag_count += ldr_seg_cnt;

	if (ldr_seg_cnt > 1) {
		PKTSETSPC(dev->osh, rx_pkt);
#if defined(HNDRCH_HW)
		if (dev->rch_enab) {
			PKTSETRCH(dev->osh, rx_pkt);
		}
#endif /* HNDRCH_HW */
	}

	wlc_bmac_process_split_fifo_pkt(wlc->hw, fifo, rx_pkt, wrxh, rxh);

	HWSPC_TRACE(("%s frag<%p> data<%p> len <%d> head<%p> "
		"wlc_d11rxhdr_t<%d> used_len<%d>\n", __FUNCTION__,
		rx_pkt, PKTDATA(dev->osh, rx_pkt),
		PKTLEN(dev->osh, rx_pkt), PKTHEAD(dev->osh, rx_pkt),
		wlc->hwrxoff, PKTFRAGUSEDLEN(dev->osh, rx_pkt)));

	HWSPC_PKTDUMP_EXPR(hwspc_rxdata_dump_pkt(rx_pkt, NULL,
		"IN_RXPKT_RCEVD", TRUE, FALSE));

	if (rxfill->rx_tail == NULL) {
		rxfill->rx_head = rxfill->rx_tail = rx_pkt;
	} else {
		PKTSETLINK(rxfill->rx_tail, rx_pkt);
		rxfill->rx_tail = rx_pkt;
	}

	/* Pkt processing Done */
	return HWSPC_SUCCESS;

toss:
	pkt = rx_pkt;
	// Return frag_count to caller.
	*frag_count += pkttotsegcnt(dev->osh, pkt);

	PKTFREE(dev->osh, rx_pkt, FALSE);
	return ret;
}

/*
 * Process all accumulated pktlists for the same transaction ID.
 * Called when EOT is received in the SPC response.
 */
void
hwspc_rxfill_process(hwspc_dev_t *dev, uint32 core)
{
	hwspc_rxfill_t *rxfill = &dev->rxfill;

	HWSPC_DEV_AUDIT(dev);
	HWSPC_ASSERT(core < HWSPC_RX_CORES_MAX);
	HWSPC_ASSERT(dev->rxpath_enab);

	// Process all accumulated pktlists
	hwspc_rxfill_bmac_done(dev, (uintptr)dev->wlc, 0, core, 0);

	// Clear trans_id after processing
	rxfill->trans_id = 0;
}

static INLINE int
hwspc_rxfill_bmac_done(void *context, uintptr arg1, uintptr arg2, uint32 core, uint32 rxfifo_cnt)
{
	hwspc_dev_t *dev = (hwspc_dev_t *)context;
	wlc_info_t *wlc = (wlc_info_t *)arg1;
	hwspc_rxfill_t *rxfill;
	void *p;
	rx_list_t rx_list = {NULL};

	HWSPC_ASSERT(context != (void *)NULL);
	HWSPC_ASSERT(arg1 != 0);

	rxfill = &dev->rxfill;

	/* Terminate PKTLINK */
	if (rxfill->rx_tail) {
		PKTSETLINK(rxfill->rx_tail, NULL);
	}

	rx_list.rx_head = rxfill->rx_head;
	rx_list.rx_tail = rxfill->rx_tail;

	/* Clear the head and tail before processing to avoid rx_list corrupted. */
	rxfill->rx_head = rxfill->rx_tail = NULL;

	/* Observe DDBM double free issue from the below call path:
	 * 1. hwspc_rxfill_bmac_done().
	 * 2. wlc_cfp_rxframe().
	 * 3. Rx process related function.
	 * 4. hwspc_pktpgr_response_for_trans_cmd().
	 * 5. hwspc_rxfill_bmac_done().
	 * rxfill->rx_head and rxfill->rx_tail will be clear after the loop.
	 * So in the middle of the loop, rxfill->rx_head and rxfill->rx_tail are not yet cleared.
	 * If another hwspc_rxfill_bmac_done() call happen in the loop,
	 * We will link the freed packets in the rx list.
	 * This will cause the double free issue.
	 * Use rx_pend_head and rx_pend_tail to record the pending rx list.
	 * Then link the unprocessed rx list to the rx_pend_tail.
	 */
	if (rxfill->rx_pend_head == NULL) {
		rxfill->rx_pend_head = rx_list.rx_head;
		rxfill->rx_pend_tail = rx_list.rx_tail;
	} else {
		PKTSETLINK(rxfill->rx_pend_tail, rx_list.rx_head);
		rxfill->rx_pend_tail = rx_list.rx_tail;
	}

	while (rxfill->rx_pend_head != NULL) {
		p = rxfill->rx_pend_head;
		rxfill->rx_pend_head = PKTLINK(p);
		PKTSETLINK(p, NULL);

#ifdef BULKRX_PKTLIST
		if (PKTISRXCORRUPTED(dev->osh, p)) {
			PKTFREE(dev->osh, p, FALSE);
			continue;
		}
#endif /* BULKRX_PKTLIST */

#if defined(WLCFP)
		if (CFP_RCB_ENAB(wlc->cfp)) {
			/* Classify the packets based on per packet info. On the very first
			 * unchained packet, release all chained packets and continue.
			 */
			wlc_cfp_rxframe(wlc, p);
		} else
#endif /* WLCFP */
		{
			/* WLAN slow path doesn't SPC yet, covert to PKTNEXT based chain */
			if (PKTISSPC(wlc->osh, p)) {
				p = wlc_cfp_spc_rx_detransform(wlc, p);
				ASSERT(!PKTISRXCORRUPTED(wlc->osh, p));
			}

			/* Legacy RX processing */
			wlc_recv(wlc, p);
		}
	}

	/* Clear the pending head and tail after processing done. */
	rxfill->rx_pend_head = rxfill->rx_pend_tail = NULL;

#if defined(WLCFP)
	if (CFP_RCB_ENAB(wlc->cfp)) {
		/* Sendup chained CFP packets */
		wlc_cfp_rx_sendup(wlc, NULL);
	}
#endif /* WLCFP */

	wl_flush_queues(wlc->wl);

	HWSPC_TRACE(("%s %s(): core<%u> rxfifo_cnt<%u>\n", HWSPC00, __FUNCTION__,
		core, rxfifo_cnt));
	return HWSPC_SUCCESS;
}

/* Per WKB pvmmap callback for cache-ops */
static void
hwspc_rxdata_wkb_ops_cb(hwspc_dev_t *dev, void *pkt)
{
	int frag_idx;

	HWSPC_ASSERT(pkt != NULL);

	/* Prefetch RxStatus + WLAN headers */
	wkb_pref_hdrm(PNBUFF_2_WKBUFF(pkt), 2);

	for (frag_idx = 0; frag_idx < PKTFRAGCNT(dev->osh, pkt); frag_idx++) {
		uint8 *frag_head = PKTFRAGHEAD(dev->osh, pkt, frag_idx);
		/* Prefetch RxStatus of SPC frags */
		ASSERT(frag_head != NULL);
		OSL_PREFETCH(frag_head);
	}
}

/* Per LDR pvmap callback for Rx processing */
static int
hwspc_rxdata_ldr_proc_cb(hwspc_dev_t *dev, void *pkt, void *arg)
{
	uint32 core = *((uint32 *)arg);
	uint16 sdu_count = 0;

	PKTSETLINK(pkt, NULL);

#if defined(HWSPC_6721B0_WAR)
	if (HWSPCREV_LT(dev->corerev, 139) && HWSPC_BLK_IS_PHYS(dev, HWSPC_RXDATA_ID)) {
		hwspc_rxdata_fixup_sob_lo14(dev, PNBUFF_2_WKBUFF(pkt));
	}
#endif /* HWSPC_6721B0_WAR */

	do_hwspc_rxfill_bmac_recv(dev, dev->wlc, pkt, core, &sdu_count);

	return sdu_count;
}

int // HWSPC_CALLBACK_RXDATA handler
hwspc_in_rxdata(void *ctx, hwspc_dev_t *dev,
	hwspc_message_t *rqst_msg, hwspc_message_t *resp_msg)
{
	hwspc_spc_t *spc;
	hwspc_in_rqst_d11_rxfifo_t *rqst = (hwspc_in_rqst_d11_rxfifo_t *)rqst_msg;
	hwspc_in_resp_d11_rxfifo_t *resp = (hwspc_in_resp_d11_rxfifo_t *)resp_msg;
	uint32 core;
	pv64_t pktlist_head, pktlist_tail;
	int ret;
	uint16 reason_code;

	// Setup locals
	pktlist_head.vptr = NULL;
	pktlist_tail.vptr = NULL;
	spc = &dev->spc;
	reason_code = resp->reason_code;

	HWSPC_ASSERT(dev->rxpath_enab);
	HWSPC_ASSERT(resp->trans_cmd == HWSPC_CALLBACK_RXDATA);
	HWSPC_ASSERT(resp->trans_cmd == rqst->trans_cmd);
	HWSPC_ASSERT(resp->trans_id == rqst->trans_id);

	core = rqst->fifo_id;
	/* If we don't have the rqst_msg as the argument, we can use
	 * trangs_arg16 for carrying the core id.
	 */
	HWSPC_ASSERT(core == resp->trans_arg16);

	// Accounting
	HWSPC_COUNT_DEC(spc->in_rxpkt_tot.rqst, 1);
	HWSPC_COUNT_DEC(spc->in_rxpkt_tot.in_transit, resp->sdu_count);
	HWSPC_MLO_EXPR({
		HWSPC_COUNT_DEC(spc->in_rxpkt[core].rqst, 1);
		HWSPC_COUNT_DEC(spc->in_rxpkt[core].in_transit, resp->sdu_count);
	});

	ASSERT(!dev->pvmap_enab || HWSPC_PVMAP_CONFIGURED(dev));

	/* Trigger RxFILL */
	hwspc_rxfill_rqst(dev, RX_FIFOS_MAX);

	if (resp->sdu_count) {
#if defined(HWSPC_AUDIT)
		/* Audit HWSPC-compliant WKB list in HW-facing PVMAP state.
		 * Pass the same PA from the response (before __pv64_pa2va + pvmap_to_cpu).
		 */
		hwspc_audit_wkblist(dev,
			(pv64_t *)&resp->pktlist_head_paddr64,
			(pv64_t *)&resp->pktlist_tail_paddr64,
			resp->pdu_count, resp->sdu_count,
			HWSPC_AUDIT_BLK_2A, "Audit-Rx", __FUNCTION__);
#endif /* HWSPC_AUDIT */

		/* Convert head and tail to VA if its outside MPM window */
		__hwspc_wkb_to_cpu(dev, (pv64_t *)&resp->pktlist_head_paddr64,
				&pktlist_head);
		__hwspc_wkb_to_cpu(dev, (pv64_t *)&resp->pktlist_tail_paddr64,
				&pktlist_tail);

		/* Prefetch head WKB before further preocessing */
		wkb_pref(PNBUFF_2_WKBUFF(pktlist_head.vptr), WKB_PREF_ALL_WKBUFF);
	}

	ret = hwspc_rxfill_in_rx_rsp(dev, core, resp, rqst->sdu_threshold);

	if (ret == BCME_OK) {
		if (dev->reinit || !dev->up) {
			// Drop them since PhyRx Status reclaim is done.
			hwspc_pktlist_pvmap_to_cpu(dev, pktlist_head.vptr);

			hwspc_rxpath_pktlist_free(dev, resp->pdu_count, resp->sdu_count,
					pktlist_head.vptr, pktlist_tail.vptr);
		} else {
			hwspc_pktlist_pvmap_to_cpu_ldr_proc(dev, pktlist_head.vptr,
				hwspc_rxdata_ldr_proc_cb, &core,
				hwspc_rxdata_wkb_ops_cb);
		}

		PKTACCOUNT(dev->osh, resp->pdu_count, TRUE);

		// If not EOT, just accumulate and return
		if (!(reason_code & HWSPC_ASSIST_RC_EOT)) {
			if (HWSPCREV_GT(dev->corerev, 139)) {
				return BCME_OK;
			}
		}
	}

	if (!HWSPC_EOTD11_ENAB(dev)) {
		hwspc_rxfill_process(dev, core);
	}

	return resp->trans_id;
}   // hwspc_in_rxdata()

// Wait for all rxdata rqsts are responded.
void
hwspc_rxdata_wait_to_finish(hwspc_dev_t *dev)
{
	hwspc_spc_t *spc;
	hwspc_msg_ring_t ring;
	uint8 cmdtype;

	HWSPC_DEV_AUDIT(dev);

	// Setup locals
	spc = &dev->spc;

	if (spc->in_rxpkt_tot.rqst <= 0)
		return;

	ring = hwspc_in_resp_ring;
	cmdtype = HWSPC_TRANS_CMD_RXDATA;

	// Poll until PageIn RxProcess are processed.
	hwspc_spc_req_wait_to_finish(dev, &spc->in_rxpkt_tot.rqst,
		ring, "RxProcess", cmdtype,
		HWSPC_BLK_IS_PHYS(dev, HWSPC_RXDATA_ID),
		HWSPC_BLK_IS_VIRT(dev, HWSPC_RXDATA_ID));
}

// Invalid RXDATA SPC_IN requests for a given core
void
hwspc_rxdata_rqst_invalidate(hwspc_dev_t *dev, uint32 core)
{
	uint8           trans_cmd;
	uint16          depth;
	int             wr_idx;
	int             rd_idx;
	hwspc_msg_ring_t ring;
	hwspc_ring_t    *rqst_ring;
	hwspc_message_t *rqst_msg;
	hwspc_spc_t     *spc;

	HWSPC_ASSERT(dev != HWSPC_DEV_NULL);
	HWSPC_ASSERT(((1 << HWSPC_TRANS_CMD_RXDATA) & HWSPC_BLOCK_ID_ALL_MASK) != 0);

	// Setup locals
	spc = &dev->spc;
	ring = hwspc_in_rqst_ring;

	rqst_ring = hwspc_spc_blk_ring_obj(dev, ring, HWSPC_TRANS_CMD_RXDATA, TRUE);

	// Is empty? hwspc_ring_is_cons_all will sync read.
	if (hwspc_ring_is_cons_all(dev, rqst_ring))
		return;

	// Stop req ring
	hwspc_spc_rqst_ring_stop(dev, rqst_ring->name, ring);

	// sync read again.
	hwspc_ring_prod_get(dev, rqst_ring);

	wr_idx = HWSPC_RING_STATE(rqst_ring)->write;
	// We should use read_hw instead of read for invalidations.
	rd_idx = rqst_ring->read_hw;
	depth = rqst_ring->depth;

	HWSPC_INFO(("Cancel RxDATA rqsts in \"%s\" ring for RxCore %d\n",
		rqst_ring->name, core));

	while (rd_idx != wr_idx) {
		// Fetch req cmd
		rqst_msg = HWSPC_RING_ELEM(hwspc_message_t, rqst_ring, rd_idx);
		trans_cmd = rqst_msg->trans_cmd;

		if ((trans_cmd == HWSPC_TRANS_CMD_RXDATA) &&
			(rqst_msg->invalid != HWSPC_CMD_INVALID)) {
			hwspc_in_rqst_d11_rxfifo_t *rqst =
				(hwspc_in_rqst_d11_rxfifo_t *)rqst_msg;

			if (core == rqst->fifo_id) {

				rqst_msg->invalid = HWSPC_CMD_INVALID;
				HWSPC_INFO(("  Invalid + @ rd_idx<%d>\n", rd_idx));

				// Accounting
				HWSPC_COUNT_DEC(spc->in_rxpkt_tot.rqst, 1);
				HWSPC_COUNT_DEC(spc->in_rxpkt_tot.in_transit, rqst->sdu_threshold);
				HWSPC_MLO_EXPR({
					HWSPC_COUNT_DEC(spc->in_rxpkt[core].rqst, 1);
					HWSPC_COUNT_DEC(spc->in_rxpkt[core].in_transit,
						rqst->sdu_threshold);
				});
			}
		}

		// Next.
		rd_idx = (rd_idx + 1) % depth;
	}

	hwspc_spc_rqst_ring_start(dev, rqst_ring->name, ring);
}

bool
hwspc_rxdata_reclaim_audit(hwspc_dev_t *dev, uint32 flag)
{
	hwspc_spc_t *spc = &dev->spc;

	switch (flag) {
	case RX_RECLAIM_AUDIT_ON:
		HWSPC_PRINT("RX_RECLAIM_AUDIT_ON\n");
		spc->rx_reclaim_audit_en = TRUE;
		break;

	case RX_RECLAIM_AUDIT_OFF:
		HWSPC_PRINT("RX_RECLAIM_AUDIT_OFF\n");
		spc->rx_reclaim_audit_en = FALSE;
		break;

	case RX_RECLAIM_AUDIT_PGI_REQ:
		if (spc->rx_reclaim_audit_en) {
			HWSPC_PRINT("RX_RECLAIM_AUDIT_PGI_REQ\n");
			return TRUE;
		}
		break;

	case RX_RECLAIM_AUDIT_MUST_ON:
		if (!spc->rx_reclaim_audit_en) {
			HWSPC_PRINT("RX_RECLAIM_AUDIT_MUST_ON\n");
			ASSERT(0);
		}
		break;

	case RX_RECLAIM_AUDIT_MUST_PGI_DONE:
		if (spc->in_rxpkt_tot.rqst != 0) {
			HWSPC_PRINT("RX_RECLAIM_AUDIT_MUST_PGI_DONE\n");
			ASSERT(0);
		}
		break;
	default:
		ASSERT(0);
		break;
	}

	return FALSE;
}

#ifdef HWSPC_MLO_BUILD
static int // HWA1b: enable RX MLO interrupt.
hwspc_mlo_rxfill_preinit_done(hwspc_rxfill_t *rxfill)
{
	hwspc_dev_t *dev;
	uint32 core, rx_cores;
	uint8 active_bitmap;

	HWSPC_FTRACE(HWSPC1b);

	// Audit pre-conditions
	dev = HWSPC_DEV(rxfill);

	// Setup locals
	rx_cores = (dev->mlo_total + 1);

	ASSERT(rx_cores <= HWSPC_RX_CORES_MAX);

	// mlo_total is 0 means MAP is not hwspc_mlo_config,
	// later hwspc_mlo_config call will do freerph and audit ring reinit
	if (dev->mlo_total == 0) {
		return HWSPC_SUCCESS;
	}

	/*
	 * rxfill preinit done can be invoked after masking mlo_active_bm
	 * with mlo_down status, peek the mlo_active_bm again to know current MLO
	 * participating APs
	 */
	active_bitmap = mlo_active_bm_peek();

	// Just return if MAP does not receive all AAP fifo setting.
	for (core = 1; core < rx_cores; core++) {
		if (!(active_bitmap & NBITVAL(core - 1))) {
			HWSPC_ERROR(("%s skip waiting rxfifo_ring setting from core %d "
				"active_bitmap 0x%x\n", HWSPC00, core, active_bitmap));
			return HWSPC_SUCCESS;
		}
		if (!rxfill->rxfifo_ring[core].memory) {
			return HWSPC_SUCCESS;
		}
	}

	// == All MLO RX setting are ready ==

	// Enable HWSPC MLO RX interrupt handlers
	hwspc_intr_enable(dev->osh,
		HWSPC_COMMON_INTSTATUS_D11BDEST1_MASK |
		HWSPC_COMMON_INTSTATUS_D11BDEST2_MASK |
		HWSPC_COMMON_INTSTATUS_D11BDEST3_MASK);

	return HWSPC_SUCCESS;
}

int
hwspc_mlo_rxfill_preinit(hwspc_rxfill_t *rxfill, uint32 core)
{
	hwspc_dev_t *dev;
	void *memory;
	uint32 depth, mem_sz;
	hwspc_rx_regs_t *rx_regs;
	dmaaddr_t pa;
	dma_addr64_t pa64;
	uint32 alloced;

	if (rxfill->rxfifo_ring[core].memory != NULL) {
		HWSPC_ERROR(("%s rxfifo_ring[%d] already allocated memory %p\n",
			HWSPC1b, core, rxfill->rxfifo_ring[core].memory));
		return HWSPC_SUCCESS;
	}

	// Audit pre-conditions
	dev = HWSPC_DEV(rxfill);

	ASSERT(core < HWSPC_RX_CORES_MAX);

	// Setup locals
	rx_regs = HWSPC_DEV_RX_REGS(dev, core);

	depth = rxfill->fifo_depth[core][0];
	mem_sz = depth * sizeof(hwspc_rxfill_rxfifo_t);

	if (mem_sz == 0) {
		HWSPC_ERROR(("%s rxfifo core %u depth<%u> mem_sz<%u>\n",
			HWSPC1b, core, depth, mem_sz));
		return HWSPC_FAILURE;
	}

	// Allocate and initialize H2S "D11BDEST" interface
	// Let's force to 8B alignment in case the fastdma is set.
	if ((memory = DMA_ALLOC_CONSISTENT(dev->osh, mem_sz, 3, &alloced, &pa, 0)) == NULL) {
		HWSPC_ERROR(("%s rxfifo malloc size<%u> failure\n", HWSPC1b, mem_sz));
		HWSPC_ASSERT(memory != (void*)NULL);
		return HWSPC_FAILURE;
	}
	PHYSADDR64LOSET(pa64, PHYSADDRLO(pa));
	PHYSADDR64HISET(pa64, PHYSADDRHI(pa));
	ASSERT(ISALIGNED(memory, 8));
	bzero(memory, mem_sz);
	HWSPC_INFO(("%s rxfifo_ring +memory[%p,%u]\n", HWSPC1b, memory, mem_sz));

	hwspc_ring_init(dev, &rxfill->rxfifo_ring[core], "D11", HWSPC_RXFILL_ID,
		HWSPC_RING_H2S, HWSPC_RXFIFO_H2S_RING_NUM, depth,
		memory, pa64, alloced,
		&rx_regs->d11bdest_ring_wrindex,
		&rx_regs->d11bdest_ring_rdindex);

	// Enable HWSPC MLO RX interrupt handlers
	hwspc_mlo_rxfill_preinit_done(rxfill);

	return HWSPC_SUCCESS;
}

void // HWA1b: Send MLO rxfifo context to AAP
hwspc_mlo_rxmode_config(hwspc_rxfill_t *rxfill)
{
	hwspc_dev_t *dev;
	hwspc_mlo_rxmode_ctx_t mlo_rxmode;	// MLO RX mode
	uint32 peer_unit;

	// Audit pre-conditions
	dev = HWSPC_DEV(rxfill);

	ASSERT(dev->mlo_role == MLC_ROLE_MAP);
	HWSPC_ASSERT(dev->rxpath_enab);

	/* Reset previous MLO RxDMA configuration as MLO role might have changed */
	wlc_bmac_mlo_reset_dmarx_config(dev->wlc);

	/* init MAP mlo_rxmode again as it could be reconfigured in MAP role migration */
	bzero(&mlo_rxmode, sizeof(hwspc_mlo_rxmode_ctx_t));
	wlc_bmac_get_mlo_rxmode(dev->wlc, &mlo_rxmode);

	if (mlo_rxmode.mpdu_mode) {
		mlc_mlo_mpdu_mode_configure(WL_MLC_DEVP(dev->wlc));
	}

	for (peer_unit = 1; peer_unit < dev->mlo_total; peer_unit++) {
		if (dev->mlc_dev->state < mlc_state_sync_e) {
			/* send MAP MLO rxmode config to all active AAPs */
			if (!MLO_UNIT_IS_ACTIVE(dev->mlc_dev, peer_unit)) {
				continue;
			}
		}
#if defined(MLC_REBIND)
		else {
			/* send MAP MLO rxmode config to the pending active AAP */
			if (!MLO_UNIT_IS_PEND_ACTIVE(dev->mlc_dev, peer_unit)) {
				continue;
			}
		}
#endif /* MLC_REBIND */
		hwspc_mlc_s2s_cmd_send(dev, peer_unit, HWA_MLC_S2S_RXMODE_CTX,
			(uint8 *)&mlo_rxmode, sizeof(hwspc_mlo_rxmode_ctx_t));
	}
}

void // HWSPC1b: Process MLO rxfifo context from AAP
hwspc_mlo_rxmode_process(hwspc_rxfill_t *rxfill, uint8 *param, uint16 param_len)
{
	hwspc_dev_t *dev;
	wlc_info_t *wlc;
	hwspc_mlo_rxmode_ctx_t *mlo_rxmode;

	// Audit pre-conditions
	dev = HWSPC_DEV(rxfill);
	wlc = (wlc_info_t *)dev->wlc;

	if (!dev->mlo_enab)
		return;

	HWSPC_ASSERT(dev->rxpath_enab);

	mlo_rxmode = (hwspc_mlo_rxmode_ctx_t *)param;
	ASSERT(param_len == sizeof(hwspc_mlo_rxmode_ctx_t));

	rxfill->mlo_rxmode = *mlo_rxmode;

	/* Sync the MAP MLO RX mode */
	wlc_bmac_set_mlo_rxmode(dev->wlc, mlo_rxmode);
}

void // HWA1b: Send MLO rxfifo context to MAP
hwspc_mlo_rxfill_config(hwspc_rxfill_t *rxfill)
{
	hwspc_dev_t *dev;
	hwspc_mlo_rxfifo_ctx_t mlo_rxfifo_ctx;
	uint32 fifo;

	// Audit pre-conditions
	dev = HWSPC_DEV(rxfill);

	if (!rxfill->inited[HWSPC_MLO_RX_CORE][0]) {
		return;
	}

	bzero(&mlo_rxfifo_ctx, sizeof(hwspc_mlo_rxfifo_ctx_t));

	for (fifo = 0; fifo < HWSPC_RXFIFO_MAX; fifo++) {
		bcopy(&rxfill->fifo_addr[HWSPC_MLO_RX_CORE][fifo],
			&mlo_rxfifo_ctx.fifo_addr[fifo], sizeof(dma64addr_t));
		mlo_rxfifo_ctx.fifo_depth[fifo] =
			rxfill->fifo_depth[HWSPC_MLO_RX_CORE][fifo];
		mlo_rxfifo_ctx.dmarcv_ptr[fifo] =
			rxfill->dmarcv_ptr[HWSPC_MLO_RX_CORE][fifo];
		mlo_rxfifo_ctx.rcvptrbase[fifo] =
			rxfill->rcvptrbase[HWSPC_MLO_RX_CORE][fifo];
	}

	hwspc_mlc_s2s_cmd_send(dev, PCIE_IPC_MLO_UNIT_MAP, HWA_MLC_S2S_RXFIFO_CTX,
		(uint8 *)&mlo_rxfifo_ctx, sizeof(hwspc_mlo_rxfifo_ctx_t));
}

void // HWA1b: Process MLO rxfifo context from AAP
hwspc_mlo_rxfill_process_fifo_ctx(hwspc_rxfill_t *rxfill, uint32 peer_unit,
	uint8 *param, uint16 param_len)
{
	hwspc_dev_t *dev;
	hwspc_mlo_rxfifo_ctx_t *mlo_rxfifo_ctx;
	uint32 fifo, core;

	// Audit pre-conditions
	dev = HWSPC_DEV(rxfill);

	if (!dev->mlo_enab)
		return;

	HWSPC_ASSERT(dev->rxpath_enab);

	core = peer_unit + 1;
	ASSERT(core < HWSPC_RX_CORES_MAX);
	mlo_rxfifo_ctx = (hwspc_mlo_rxfifo_ctx_t *)param;
	ASSERT(param_len == sizeof(hwspc_mlo_rxfifo_ctx_t));

	for (fifo = 0; fifo < HWSPC_RXFIFO_MAX; fifo++) {
		hwspc_rxfill_fifo_attach(dev, core, fifo,
			mlo_rxfifo_ctx->fifo_depth[fifo],
			mlo_rxfifo_ctx->fifo_addr[fifo],
			mlo_rxfifo_ctx->dmarcv_ptr[fifo],
			mlo_rxfifo_ctx->rcvptrbase[fifo]);
	}

	/* Configure D11B memory for AAP */
	hwspc_mlo_rxfill_preinit(rxfill, core);
}

uint16 // HWSPC1b: MLO rxfifo copy count from MAP
hwspc_mlo_rxmode_copycount(hwspc_dev_t *dev)
{
	hwspc_rxfill_t *rxfill;

	// Setup locals
	rxfill = &dev->rxfill;

	return rxfill->mlo_rxmode.copycount;
}
#endif /* HWSPC_MLO_BUILD */
#endif /* HWSPC_RXPATH_BUILD */

#ifdef HWSPC_D11_BUILD
/*
 * -----------------------------------------------------------------------------
 * Section: Configure HWSPC Common registers required per MAC Core
 * -----------------------------------------------------------------------------
 */

void // Invoked by MAC to configure the HWSPC Common block registers
hwspc_mac_config(hwspc_dev_t *dev, hwspc_mac_config_t config,
	uint32 core, volatile void *ptr, uint32 val)
{
	HWSPC_TRACE(("%s PHASE MAC config<%u> core<%u> ptr<%p> val<0x%08x,%u>\n",
		HWSPC00, config, core, ptr, val, val));

	// Audit parameters and pre-conditions
	HWSPC_ASSERT(core < HWSPC_RX_CORES_MAX);

	switch (config) {
		case HWSPC_HC_HIN_REGS: // carries RxFilterEn and RxHwaCtrl registers
			HWSPC_ASSERT(ptr != (volatile void *)NULL);
			dev->mac_regs = (volatile hc_hin_regs_t *)ptr;
			HWSPC_ERROR(("%s HWSPC[%d] mac config<%u> ptr %p\n", HWSPC00, dev->unit,
				config, ptr));
			break;

		case HWSPC_HC_HIN_MLO_REGS:
			HWSPC_ASSERT(ptr != (volatile void *)NULL);
			dev->mlo_mac_regs = (volatile hc_mlo_hin_regs_t*)ptr;
			break;

		default:
			HWSPC_ERROR(("%s HWSPC[%d] mac config<%u> invalid\n", HWSPC00, dev->unit,
				config));
			break;
	}
} // hwspc_mac_config

#endif /* HWSPC_D11_BUILD */

#ifdef HWSPC_TXFIFO_BUILD
/*
 * -----------------------------------------------------------------------------
 * Section: HWSPC3b TxFifo block bringup: attach, detach, and init phases
 * -----------------------------------------------------------------------------
 */

// Free pkts of TxFIFOs shadow context
static void hwspc_txfifo_shadow_reclaim(hwspc_dev_t *dev, uint32 core, uint32 fifo_idx);

// Initialize TxFIFO shadow's available PKT/AQM descriptors from the ring depths
static void hwspc_txfifo_shadow_avail_init(hwspc_txfifo_t *txfifo, uint32 fifo_idx);

void // HWSPC3b: Cleanup/Free resources used by TxFifo block
BCMATTACHFN(hwspc_txfifo_detach)(hwspc_txfifo_t *txfifo)
{
	void *memory;
	uint32 mem_sz;
	hwspc_dev_t *dev;
	wlc_info_t *wlc;

	if (txfifo == (hwspc_txfifo_t *)NULL)
		return;

	// Audit pre-conditions
	dev = HWSPC_DEV(txfifo);

	wlc = (wlc_info_t *)dev->wlc;

	// HWSPC3b TxFifo shadow context: free memory
	if (txfifo->txfifo_shadow != (void *)NULL) {
		memory = txfifo->txfifo_shadow;
		// NIC 64bit
		mem_sz = HWSPC_TX_FIFOS * sizeof(hwspc_txfifo_shadow64_t);
		HWSPC_TRACE(("%s txfifos shadow context -memory[%p:%u]\n", HWSPC3b,
			memory, mem_sz));
		MFREE(dev->osh, memory, mem_sz);
		txfifo->txfifo_shadow = (void*)NULL;
	}

	if (txfifo->pktlist) {
		MFREE(dev->osh, txfifo->pktlist, sizeof(*txfifo->pktlist));
		txfifo->pktlist = NULL;
	}

} // hwspc_txfifo_detach

hwspc_txfifo_t * // HWSPC3b: Allocate resources for TxFifo block
BCMATTACHFN(hwspc_txfifo_attach)(hwspc_dev_t *dev)
{
	void *memory;
	hwspc_txfifo_t *txfifo;
	wlc_info_t *wlc;
	uint32 mem_sz;

	HWSPC_FTRACE(HWSPC3b);

	// Audit pre-conditions
	HWSPC_DEV_AUDIT(dev);

	// Setup locals
	txfifo = &dev->txfifo;
	wlc = (wlc_info_t *)dev->wlc;

	// Verify HWSPC3b block's structures
	HWSPC_ASSERT(HWSPC_TX_CORES == 1);
	HWSPC_ASSERT(sizeof(hwspc_txfifo_fifoctx_t) == HWSPC_TXFIFO_FIFOCTX_BYTES);

	// Select physical or virtual register base depending on config
	txfifo->blk_regs = HWSPC_DEV_BLK_REGS(dev, HWSPC_TXFIFO_ID);
	HWSPC_ASSERT(txfifo->blk_regs != NULL);

	// Initialize the TxFIFO and AQM FIFO AXI memory address
	txfifo->txfifo_addr = hwspc_axi_addr(dev, HWSPC_TXFIFO_ID, HWSPC_AXI_TXFIFO_TXFIFOS);
	txfifo->fifo_total = HWSPC_TX_FIFOS;

	// Allocate and initialize TxFIFOs shadow context
	// NIC 64bit
	mem_sz = HWSPC_TX_FIFOS * sizeof(hwspc_txfifo_shadow64_t);
	if ((memory = MALLOCZ(dev->osh, mem_sz)) == NULL) {
		HWSPC_ERROR(("%s txfifos shadow context malloc size<%u> failure\n",
			HWSPC3b, mem_sz));
		HWSPC_ASSERT(memory != (void*)NULL);
		goto failure;
	}
	txfifo->txfifo_shadow = memory;
	HWSPC_TRACE(("%s txfifos shadow +memory[%p,%u]\n", HWSPC3b, memory, mem_sz));

	txfifo->pktlist = (hwspc_txfifo_pktlist_t *)MALLOCZ(dev->osh, sizeof(*txfifo->pktlist));
	if (txfifo->pktlist == NULL) {
		HWSPC_ERROR(("%s pktlist alloc failed.\n", HWSPC3b));
		goto failure;
	}

	//txfifo->pktlist->mpdus_per_req = HWSPC_TXFIFO_AQM_DESC_FREE_SPACE;

	return txfifo;

failure:
	hwspc_txfifo_detach(txfifo);
	HWSPC_WARN(("%s attach failure\n", HWSPC3b));

	return ((hwspc_txfifo_t*)NULL);

} // hwspc_txfifo_attach

void // hwspc_txfifo_init
hwspc_txfifo_init(hwspc_txfifo_t *txfifo)
{
	uint32 val32, i;
	hwspc_dev_t *dev;
	hwspc_regs_t *regs;
	uint16 val16;
	uint8 new_aqmdscr_fmt;
	uint32 txd_desc_size, aqm_desc_size;
	uint32 aqm_ld_cd_sw, txd_ld_cd_sw;

	// Audit pre-conditions
	dev = HWSPC_DEV(txfifo);

	// Setup locals
	regs = txfifo->blk_regs;
	new_aqmdscr_fmt = 0;

	if (((wlc_info_t *)dev->wlc)->short_aqmdd) {
		new_aqmdscr_fmt = 1;
		HWSPC_ERROR(("%s: Use short aqm descriptor format\n", HWSPC3b));
	}

	// If using descriptor basis on index programmed for the descriptor ring.
	// Adjust curr_ptr and last_ptr based on descriptor size.
	// Descriptor size is 16 unless aqm use short descriptor size which is 8.
	if (dev->dma_idx_unit_mode) {
		txd_desc_size = sizeof(dma64dd_t);
		if (new_aqmdscr_fmt) {
			aqm_desc_size = sizeof(dma64dd_short_t);
		} else {
			aqm_desc_size = sizeof(dma64dd_t);
		}
		ASSERT(ISPOWEROF2(txd_desc_size));
		ASSERT(ISPOWEROF2(aqm_desc_size));
	} else {
		txd_desc_size = 1;
		aqm_desc_size = 1;
	}

	BCM_REFERENCE(txd_desc_size);
	BCM_REFERENCE(aqm_desc_size);

	HWSPC_ASSERT((dev->dma_idx_unit_mode == HWSPC_DMA_DESC_BASE_IDX_UPD) &&
		(new_aqmdscr_fmt == 0));

	// Consume all OUT resp ring
	hwspc_spc_out_resp_wait_to_finish(dev);

	for (i = 0; i < HWSPC_TX_FIFOS; i++) {
		if (isset(txfifo->fifo_enab, i)) {
			// Use register interface to program hwspc_txfifo_fifoctx_t in AXI memory
			HWSPC_WR_REG_NAME(dev, HWSPC3b, regs, txdma, fifo_index, i);
			// Delay 1 us before update context.
			OSL_DELAY(1);

			// PKT FIFO context: hwspc_txfifo_fifoctx::pkt_fifo
			// hwspc_txfifo_fifoctx::pkt_fifo.base.loaddr
			val32 = txfifo->fifo_base[i].loaddr;
			HWSPC_WR_REG_NAME(dev, HWSPC3b, regs, txdma, fifo_base_addrlo, val32);
			// hwspc_txfifo_fifoctx::pkt_fifo.base.hiaddr
			val32 = txfifo->fifo_base[i].hiaddr | dev->pcie_dma_h32;
			HWSPC_WR_REG_NAME(dev, HWSPC3b, regs, txdma, fifo_base_addrhi, val32);
			// hwspc_txfifo_fifoctx::pkt_fifo.curr_ptr
			txd_ld_cd_sw = (txfifo->fifo_base[i].loaddr / txd_desc_size) &
				HWSPC_DMA_DESC_PKT_FIFO_IDX_MASK;
			HWSPC_WR_REG_NAME(dev, HWSPC3b, regs, txdma, fifo_rd_index, txd_ld_cd_sw);
			// hwspc_txfifo_fifoctx::pkt_fifo.last_ptr
			HWSPC_WR_REG_NAME(dev, HWSPC3b, regs, txdma, fifo_wr_index, txd_ld_cd_sw);
			// hwspc_txfifo_fifoctx::pkt_fifo.attrib
			val32 = (0U
				| BCM_SBIT(HWSPC_TXFIFO_FIFO_COHERENCY)
				| 0U);
			// The coherency, notpcie in fifo_attrib is used by HWSPC3B to
			// generate the control filed of Tx descriptor(16 bytes) for MAC.
			// The DD for head in SysMem is from txdma_flags in
			// wlc_bmac_hwspc_convert_to_3bswpkt
			HWSPC_WR_REG_NAME(dev, HWSPC3b, regs, txdma, fifo_attrib, val32);
			// hwspc_txfifo_fifoctx::pkt_fifo.depth
			val32 = txfifo->fifo_depth[i];
			HWSPC_WR_REG_NAME(dev, HWSPC3b, regs, txdma, fifo_depth, val32);

			// Delay 1 us after update context.
			OSL_DELAY(1);

			// AQM FIFO context: hwspc_txfifo_fifoctx::aqm_fifo
			// hwspc_txfifo_fifoctx::aqm_fifo.base.loaddr
			val32 = txfifo->aqm_fifo_base[i].loaddr;
			HWSPC_WR_REG_NAME(dev, HWSPC3b, regs, txdma, aqm_base_addrlo, val32);
			// hwspc_txfifo_fifoctx::aqm_fifo.base.hiaddr
			val32 = txfifo->aqm_fifo_base[i].hiaddr | dev->pcie_dma_h32;
			HWSPC_WR_REG_NAME(dev, HWSPC3b, regs, txdma, aqm_base_addrhi, val32);

			// hwspc_txfifo_fifoctx::aqm_fifo.curr_ptr
			aqm_ld_cd_sw = (txfifo->aqm_fifo_base[i].loaddr / aqm_desc_size) &
				HWSPC_DMA_DESC_AQM_FIFO_IDX_MASK;
			HWSPC_WR_REG_NAME(dev, HWSPC3b, regs, txdma, aqm_rd_index, aqm_ld_cd_sw);
			// hwspc_txfifo_fifoctx::aqm_fifo.last_ptr
			HWSPC_WR_REG_NAME(dev, HWSPC3b, regs, txdma, aqm_wr_index, aqm_ld_cd_sw);

			// hwspc_txfifo_fifoctx::aqm_fifo.attrib
			val32 = (0U
				//| BCM_SBIT(HWSPC_TXFIFO_FIFO_COHERENCY)
				//| BCM_SBIT(HWSPC_TXFIFO_FIFO_NOTPCIE)
				| 0U);
			HWSPC_WR_REG_NAME(dev, HWSPC3b, regs, txdma, aqm_attrib, val32);
			// hwspc_txfifo_fifoctx::aqm_fifo.depth
			val32 = txfifo->aqm_fifo_depth[i];
			HWSPC_WR_REG_NAME(dev, HWSPC3b, regs, txdma, aqm_depth, val32);

			// Delay 1 us after update context.
			OSL_DELAY(1);

#if defined(HWSPC_SOUP_BUILD)
			if (HWSPC_BLK_IS_VIRT(dev, HWSPC_TXFIFO_ID)) {
				uint32 axi_mem_offset = HWSPC_AXI_TXFIFO_TXFIFOS;
				/* Notify SOUP to update virtual AXI memory */
				soup_rpc_invoke(dev, SOUP_RPC_CMD_H2S_AXI_MEM_UPD, &axi_mem_offset);
			}
#endif /* HWSPC_SOUP_BUILD */

			if (!isset(txfifo->shadow_inited, i)) {
				hwspc_txfifo_shadow_avail_init(txfifo, i);
			}
		}
	}

	// Settings "NotPCIE, Coherent and AddrExt" for misc HW DMA transactions
	val32 = (0U
		| BCM_SBF(0 /* dev->macif_placement */,
			HWSPC_TXDMA_DMA_DESC_TEMPLATE_TXDMA_DMASADESCTEMPLATENOTPCIE)
		| BCM_SBF(0 /* dev->macif_coherency */,
			HWSPC_TXDMA_DMA_DESC_TEMPLATE_TXDMA_DMASADESCTEMPLATECOHERENT)
		| BCM_SBF(0U, HWSPC_TXDMA_DMA_DESC_TEMPLATE_TXDMA_DMASADESCTEMPLATEADDREXT)
		| BCM_SBF(0, HWSPC_TXDMA_DMA_DESC_TEMPLATE_TXDMA_DMADADESCTEMPLATENOTPCIE)
		| BCM_SBF(0, HWSPC_TXDMA_DMA_DESC_TEMPLATE_TXDMA_DMADADESCTEMPLATECOHERENT)
		| BCM_SBF(0U, HWSPC_TXDMA_DMA_DESC_TEMPLATE_TXDMA_DMADADESCTEMPLATEADDREXT)
		| BCM_SBF(0, HWSPC_TXDMA_DMA_DESC_TEMPLATE_TXDMA_DMASPCDESCTEMPLATENOTPCIE)
		| BCM_SBIT(HWSPC_TXDMA_DMA_DESC_TEMPLATE_TXDMA_DMADADESCTEMPLATEWCAQM)
		//| BCM_SBIT(HWSPC_TXDMA_DMA_DESC_TEMPLATE_TXDMA_DMADADESCTEMPLATEWCTXD)
		| 0U);
	HWSPC_WR_REG_NAME(dev, HWSPC3b, regs, txdma, dma_desc_template_txdma, val32);

	// Setup HWSPC_TXDMA_CFG1
	val32 = (0U
		| BCM_SBIT(HWSPC_TXDMA_TXDMA_CFG1_TXDMA_SUPPORT_INVALID_FRAG_EN)
		//| BCM_CBIT(HWSPC_TXDMA_TXDMA_CFG1_TXDMA_NON_AQM_CTDMA_MODE)
		//| BCM_SBF(0, HWSPC_TXDMA_TXDMA_CFG1_TXDMA_CHECK_SWPKT_FORMAT)
		//| BCM_SBF(0, HWSPC_TXDMA_TXDMA_CFG1_TXDMA_CHECK_LENGTH_IN_SWPKT)
		//| BCM_SBF(0, HWSPC_TXDMA_TXDMA_CFG1_TXDMA_CHECK_NUMDES_HWSW)
		| BCM_SBIT(HWSPC_TXDMA_TXDMA_CFG1_TXDMA_CHECK_TXFIFO_CONTEXT)
		// use sotptr and numdec from mac
		| BCM_SBF(1, HWSPC_TXDMA_TXDMA_CFG1_TXDMA_CURRENTIDX_CALCULATION)
		// wait for delay to do TXDMA currentIdx calculation
		| BCM_SBF(4, HWSPC_TXDMA_TXDMA_CFG1_TXDMA_CURRENTIDX_CAL_WTIME)
		// DMA64DD_SHORT is not enabled
		| BCM_SBF(0, HWSPC_TXDMA_TXDMA_CFG1_TXDMA_AQM_8B_SUPPORT)
		| BCM_SBIT(HWSPC_TXDMA_TXDMA_CFG1_TXDMA_AQM_AGG_UPDATE_PER_POUT_EN)
		| BCM_SBF(dev->dma_idx_unit_mode, HWSPC_TXDMA_TXDMA_CFG1_TXDMA_DESCR_BASED_EN)
		| BCM_SBIT(HWSPC_TXDMA_TXDMA_CFG1_TXDMA_SUPPORT_INVALID_FRAG_EN)
		| 0U);

	// txdma_cd_record_en - Only Reord CD value for debug from MAC.
	// txdma_cd_report_dis - Disable CD report from MAC if the bit set.
	// Disable the check/record.
	val32 |= BCM_SBIT(HWSPC_TXDMA_TXDMA_CFG1_TXDMA_CD_REPORT_DIS);
	//val32 |= BCM_SBIT(HWSPC_TXDMA_TXDMA_CFG1_TXDMA_CD_RECORD_EN);
	val32 |= BCM_SBIT(HWSPC_TXDMA_TXDMA_CFG1_TXDMA_LD_WRAPPER_AROUND_EN);
	HWSPC_WR_REG_NAME(dev, HWSPC3b, regs, txdma, txdma_cfg1, val32);

	// Setup HWSPC_TXDMA_CFG2
	// We must to set txdma_aggr_aqm_descriptor_enable when txfifo_apb is 0,
	// otherwise we will hit frameid mismatch type3.
	val32 = (0U
		| BCM_SBF(HWSPC_TXFIFO_AGGR_AQM_DESC_THRESHOLD,
			HWSPC_TXDMA_TXDMA_CFG2_TXDMA_AGGR_AQM_DESCRIPTOR_THRESHOLD)
		| BCM_SBF(HWSPC_TXFIFO_AGGR_AQM_DESC_THRESHOLD2,
			HWSPC_TXDMA_TXDMA_CFG2_TXDMA_AGGR_AQM_DESCRIPTOR_THRESHOLD2)
		| BCM_SBIT(HWSPC_TXDMA_TXDMA_CFG2_TXDMA_AGGR_AQM_DESCRIPTOR_ENABLE)
		| 0U);
	HWSPC_WR_REG_NAME(dev, HWSPC3b, regs, txdma, txdma_cfg2, val32);

	// Setup HWSPC_TXDMA_CFG3
	val32 = HWSPC_TXFIFO_LIMIT_THRESHOLD;
	HWSPC_WR_REG_NAME(dev, HWSPC3b, regs, txdma, txdma_cfg3, val32);

	if (HWSPC_BLK_IS_PHYS(dev, HWSPC_TXFIFO_ID)) {
		// Enable Req-Ack based MAC_HWA i/f for tx Dma last index update.
		val16 = BCM_SBIT(_HWA_MACIF_CTL_TXDMAEN);
		HWSPC_UPD_REG16_ADDR(HWSPC3b, &dev->mac_regs->hwa_macif_ctl, val16,
			_HWA_MACIF_CTL_TXDMAEN);
	}

	return;

} // hwspc_txfifo_init

void // HWSPC3b: Deinit TxFifo block
hwspc_txfifo_deinit(hwspc_txfifo_t *txfifo)
{
	hwspc_dev_t *dev;

	HWSPC_FTRACE(HWSPC3b);

	// Audit pre-conditions
	dev = HWSPC_DEV(txfifo);

	if (HWSPC_BLK_IS_PHYS(dev, HWSPC_TXFIFO_ID)) {
		// Disable Req-Ack based MAC_HWSPC i/f is enabled for tx dma last index update.
		HWSPC_UPD_REG16_ADDR(HWSPC3b, &dev->mac_regs->hwa_macif_ctl,
			0, _HWA_MACIF_CTL_TXDMAEN);
	}
}

int // Configure a TxFIFO's pkt and aqm ring context in HWSPC AXI memory
hwspc_txfifo_config(struct hwspc_dev *dev, uint32 core, uint32 fifo_idx,
	dma_addr64_t fifo_base, uint32 fifo_depth, dma_addr64_t aqm_fifo_base,
	uint32 aqm_fifo_depth)
{
	hwspc_txfifo_t *txfifo;

	HWSPC_TRACE(("%s config core<%u> FIFO %u base<0x%08x,0x%08x> depth<%u>"
		" AQM base<0x%08x,0x%08x> depth<%u>\n",
		HWSPC3b, core, fifo_idx, fifo_base.hiaddr, fifo_base.loaddr, fifo_depth,
		aqm_fifo_base.hiaddr, aqm_fifo_base.loaddr, aqm_fifo_depth));

	// Audit pre-conditions
	HWSPC_DEV_AUDIT(dev);
	HWSPC_ASSERT(core < HWSPC_TX_CORES);
	HWSPC_ASSERT(fifo_idx < HWSPC_TX_FIFOS);

	// Setup locals
	txfifo = &dev->txfifo;

	/* Save settings in local state
	 * Original Host address is carried in the txfifo i.e., without SI_PCIE_DMA_H32
	 * bit is applied at register write time in hwspc_txfifo_init
	 * Similar to dma_info_t::txddoffsethigh
	 */
	txfifo->fifo_base[fifo_idx] = fifo_base;
	txfifo->fifo_depth[fifo_idx] = fifo_depth;
	txfifo->aqm_fifo_base[fifo_idx] = aqm_fifo_base;
	txfifo->aqm_fifo_depth[fifo_idx] = aqm_fifo_depth;
	//txfifo->hme_macifs[fifo_idx] = hme_macifs;

	setbit(txfifo->fifo_enab, fifo_idx);

	/* Re-initialize the shadow fifo to match the new depths */
	hwspc_txfifo_shadow_avail_init(txfifo, fifo_idx);

	return HWSPC_SUCCESS;
} // hwspc_txfifo_config

uint8
hwspc_txfifo_max_aggsf(struct hwspc_dev *dev)
{
	if (HWSPCREV_GT(dev->corerev, 138)) {
		return 16;
	} else {
		return 8;
	}
}

#ifdef HWSPC_MLO_BUILD
void
hwspc_mlo_txfifo_queue_mapping(hwspc_txfifo_t *txfifo)
{
	hwspc_dev_t *dev;
	wlc_info_t *wlc;
	hwspc_regs_t *regs;
	uint32 val32;

	HWSPC_FTRACE(HWSPC3b);

	// Audit pre-conditions
	dev = HWSPC_DEV(txfifo);
	regs = txfifo->blk_regs;
	wlc = (wlc_info_t *)dev->wlc;

	// Default setting is used for MAP.
	// Set TXDMAPIDLIDX and TXDMAPIDCIDX to MAP ID(0) for AAP.
	// As this will be used in Consumer table ID field to update the current index.
	if (dev->mlo_role == MLC_ROLE_AAP) {
		val32 = HWSPC_RD_REG_NAME(dev, HWSPC3b, regs, txdma, txdma_mlo_cfg);
		val32 = BCM_CBF(val32, HWSPC_TXDMA_TXDMA_MLO_CFG_TXDMAPIDLIDX);
		HWSPC_WR_REG_NAME(dev, HWSPC3b, regs, txdma, txdma_mlo_cfg, val32);
	}

	// Only configure producer table and consumer table on MAP
	if (dev->mlo_role == MLC_ROLE_MAP) {
		uint8 j;
		int iter;
		uint32 fifo_map, hw_fifo_aap;
		uint32 wdata, wdata_ext;

		if (mlc_state(wlc->mlc_dev) < mlc_state_link_e)
			return;

		fifo_map = WLC_HW_TX_FIFO_MLO_START(wlc);
		for (iter = 0; iter < WLC_HW_NFIFO_MLO(wlc); iter++, fifo_map++) {

			// Producer Queue Mapping Table Format:
			// |Valid bits|   AAP3	 |   AAP2   |	AAP1   |   MAP	  |
			// |1  1  1  1|8-bit qID |8-bit qID |8-bit qID |8-bit qID |
			wdata = BCM_SBF(fifo_map, HWSPC_MLO_PQMT_MAP_QID);
			wdata_ext = BCM_SBIT(HWSPC_MLO_PQMT_EXT_MAP_VALID);
			FOREACH_MLO_AAP(dev->mlc_dev, j) {
				if (iter < mlo_nfifo(dev->mlc_dev, j)) {
					hw_fifo_aap = mlo_hw_fifo_start(dev->mlc_dev, j);
					hw_fifo_aap += iter;
					wdata |= ((hw_fifo_aap << (HWSPC_MLO_PQMT_QID_WIDTH * j)) &
						(HWSPC_MLO_PQMT_QID_MASK <<
						(HWSPC_MLO_PQMT_QID_WIDTH * j)));
					wdata_ext |= BCM_BIT(HWSPC_MLO_PQMT_EXT_VALID_WIDTH * j);
				}
			}
			HWSPC_WR_REG_NAME(dev, HWSPC3b, regs, txdma, txq_map_tbl_wdata, wdata);
			// CTRL register. bit0/1/2 are "1"
			val32 = BCM_SBIT(HWSPC_TXDMA_TXQ_MAP_TBL_CTRL_TXQMAPTABLEEN) |
				BCM_SBIT(HWSPC_TXDMA_TXQ_MAP_TBL_CTRL_TXQMAPTABLEWR) |
				BCM_SBIT(HWSPC_TXDMA_TXQ_MAP_TBL_CTRL_TXQPRODUCERTABLEWR) |
				BCM_SBF(wdata_ext, HWSPC_TXDMA_TXQ_MAP_TBL_CTRL_TXQMAPTBLEXTWDATA) |
				BCM_SBF(fifo_map, HWSPC_TXDMA_TXQ_MAP_TBL_CTRL_TXQMAPTBLADDR);
			HWSPC_WR_REG_NAME(dev, HWSPC3b, regs, txdma, txq_map_tbl_ctrl, val32);
			// all of configuration are done. CTRL register bit0/1/2 set to 3'b000.
			HWSPC_WR_REG_NAME(dev, HWSPC3b, regs, txdma, txq_map_tbl_ctrl, 0);

			// Consumer Queue Mapping table Format:
			// |Valid |ID  |TxShadowQ|
			// |1bit  |2bit|8-bit	 |
			wdata = BCM_SBIT(HWSPC_MLO_CQMT_VALID) |
				BCM_SBF(HWSPC_MLO_CQMT_ID_CAP, HWSPC_MLO_CQMT_ID)|
				fifo_map;
			HWSPC_WR_REG_NAME(dev, HWSPC3b, regs, txdma, txq_map_tbl_wdata, wdata);
			// CTRL register. bit0/1/3 are "1"
			val32 = BCM_SBIT(HWSPC_TXDMA_TXQ_MAP_TBL_CTRL_TXQMAPTABLEEN) |
				BCM_SBIT(HWSPC_TXDMA_TXQ_MAP_TBL_CTRL_TXQMAPTABLEWR) |
				BCM_SBIT(HWSPC_TXDMA_TXQ_MAP_TBL_CTRL_TXQCONSUMERTABLEWR) |
				BCM_SBF(fifo_map, HWSPC_TXDMA_TXQ_MAP_TBL_CTRL_TXQMAPTBLADDR);
			HWSPC_WR_REG_NAME(dev, HWSPC3b, regs, txdma, txq_map_tbl_ctrl, val32);
			// all of configuration are done. CTRL register bit0/1/3 set to 3'b000.
			HWSPC_WR_REG_NAME(dev, HWSPC3b, regs, txdma, txq_map_tbl_ctrl, 0);
		}
	}
}

void
hwspc_mlo_txfifo_config(hwspc_txfifo_t *txfifo, uint32 fifo_map,
	uint32 peer_unit, uint32 fifo_aap)
{
	hwspc_dev_t *dev;
	hwspc_mlo_txfifo_ctx_t mlo_txfifo_ctx;

	HWSPC_FTRACE(HWSPC3b);

	// Audit pre-conditions
	dev = HWSPC_DEV(txfifo);
	ASSERT(dev->mlo_role == MLC_ROLE_MAP);

	bzero(&mlo_txfifo_ctx, sizeof(hwspc_mlo_txfifo_ctx_t));

	mlo_txfifo_ctx.fifo_base      = txfifo->fifo_base[fifo_map];
	mlo_txfifo_ctx.fifo_depth     = txfifo->fifo_depth[fifo_map];
	mlo_txfifo_ctx.aqm_fifo_base  = txfifo->aqm_fifo_base[fifo_map];
	mlo_txfifo_ctx.aqm_fifo_depth = txfifo->aqm_fifo_depth[fifo_map];
	mlo_txfifo_ctx.fifo_idx       = (uint8)fifo_aap;

	hwspc_mlc_s2s_cmd_send(dev, peer_unit, HWA_MLC_S2S_TXFIFO_CTX,
		(uint8 *)&mlo_txfifo_ctx, sizeof(hwspc_mlo_txfifo_ctx_t));
}

void // HWSPC1b: Process MLO txfifo context to AAP
hwspc_mlo_txfifo_process_fifo_ctx(hwspc_txfifo_t *txfifo, uint8 *param, uint16 param_len)
{
	hwspc_dev_t *dev;
	hwspc_mlo_txfifo_ctx_t *mlo_txfifo_ctx;
	wlc_info_t *wlc;
	dma64addr_t     fifo_base;
	hnddma_t *di;

	HWSPC_FTRACE(HWSPC3b);

	// Audit pre-conditions
	dev = HWSPC_DEV(txfifo);
	mlo_txfifo_ctx = (hwspc_mlo_txfifo_ctx_t *)param;
	ASSERT(param_len == sizeof(hwspc_mlo_txfifo_ctx_t));
	wlc = (wlc_info_t *)dev->wlc;

	hwspc_txfifo_config(dev, 0, mlo_txfifo_ctx->fifo_idx,
		mlo_txfifo_ctx->fifo_base, mlo_txfifo_ctx->fifo_depth,
		mlo_txfifo_ctx->aqm_fifo_base, mlo_txfifo_ctx->aqm_fifo_depth);

	PHYSADDR64LOSET(fifo_base, PHYSADDR64LO(mlo_txfifo_ctx->fifo_base));
	PHYSADDR64HISET(fifo_base, PHYSADDR64HI(mlo_txfifo_ctx->fifo_base));

	// Update base address for TXD and AQM.
	di = WLC_HW_DI(wlc, mlo_txfifo_ctx->fifo_idx);
	if (di) {
		dma64_mlo_hme_tx_update(di, fifo_base, mlo_txfifo_ctx->fifo_depth);
	}

	PHYSADDR64LOSET(fifo_base, PHYSADDR64LO(mlo_txfifo_ctx->aqm_fifo_base));
	PHYSADDR64HISET(fifo_base, PHYSADDR64HI(mlo_txfifo_ctx->aqm_fifo_base));

	di = WLC_HW_AQM_DI(wlc, mlo_txfifo_ctx->fifo_idx);

	if (di) {
		dma64_mlo_hme_tx_update(di, fifo_base, mlo_txfifo_ctx->aqm_fifo_depth);
	}
}
#endif /* HWSPC_MLO_BUILD */

void // Prepare to stop 3b generate new Tx AQM before MAC suspend.
hwspc_txfifo_disable_prep(struct hwspc_dev *dev, uint32 core)
{
	if (dev == HWSPC_DEV_NULL)
		return;

	// Audit pre-conditions
	HWSPC_DEV_AUDIT(dev);
	HWSPC_ASSERT(core < HWSPC_TX_CORES);

	// Stop OutRqst
	hwspc_spc_rqst_ring_stop(dev, "OutRqst", hwspc_out_rqst_ring);

	// Wait LD FIFO empty.
	hwspc_txfifo_ld_upd_wait_to_finish(dev);
}

void // Enable or Disable 3b block
hwspc_txfifo_enable(struct hwspc_dev *dev, uint32 core, bool enable)
{
	if (dev == HWSPC_DEV_NULL)
		return;

	// Audit pre-conditions
	HWSPC_DEV_AUDIT(dev);
	HWSPC_ASSERT(core < HWSPC_TX_CORES);

	if (enable) {
		// Clear OutRqst ring stop bit
		hwspc_spc_rqst_ring_start(dev, "OutRqst", hwspc_out_rqst_ring);
	} else {
		// Set OutRqst ring stop bit
		hwspc_spc_rqst_ring_stop(dev, "OutRqst", hwspc_out_rqst_ring);
	}
}

// Wait LD FIFO empty in HWSPC3b.
void
hwspc_txfifo_ld_upd_wait_to_finish(struct hwspc_dev *dev)
{
	hwspc_regs_t *regs;
	uint32 val32, loop_count;
	uint32 idle = 0, ld_cnt = 0;

	if (dev == HWSPC_DEV_NULL)
		return;

	if (HWSPC_BLK_IS_VIRT(dev, HWSPC_TXFIFO_ID)) {
		/* SOUP Model has no HWSPC core and uses HWALite to update LD.
		 * Nothing to poll
		 */
		return;
	}

	// Audit pre-conditions
	HWSPC_DEV_AUDIT(dev);
	regs = dev->txfifo.blk_regs;

	// Wait HWSPC3b ld update finish.
	loop_count = HWSPC_FSM_IDLE_POLLLOOP;
	do {
		if (loop_count < HWSPC_FSM_IDLE_POLLLOOP) {
			OSL_DELAY(1);
		}

		loop_count--;

		val32 = HWSPC_RD_REG_NAME(dev, HWSPC3b, regs, txdma, txq_ld_fifo_dbg);
		idle = (val32 >> 20) & 0xf;
		ld_cnt = (val32 >> 28) & 0xf;
		HWSPC_TRACE(("%s: Polling idle<%d> ld_cnt<%d>\n", __FUNCTION__,
			idle, ld_cnt));

		if ((idle == 0) && (ld_cnt == 0)) {
			break;
		}
	} while (loop_count);

	if (loop_count == 0) {
		HWSPC_WARN(("%s: idle<%d> ld_cnt<%d>\n", __FUNCTION__, idle, ld_cnt));
		//hwspc_dump_and_halt(dev, hwspc_out_rqst_ring, TRUE, FALSE);
	} else {
		HWSPC_INFO(("%s: HWSPC3b ld update finish\n", __FUNCTION__));
	}
}

void // Reset TxFIFO's curr_ptr and last_ptr of pkt and aqm ring context in HWSPC AXI memory
hwspc_txfifo_dma_init(struct hwspc_dev *dev, uint32 core, uint32 fifo_idx)
{
	hwspc_regs_t *regs;
	hwspc_txfifo_t *txfifo;
	uint32 val32;
	uint32 txd_desc_size, aqm_desc_size;
	uint32 aqm_ld_cd_sw, txd_ld_cd_sw;

	HWSPC_TRACE(("%s %s core<%u> FIFO %u\n", HWSPC3b, __FUNCTION__, core, fifo_idx));

	if (!dev || !dev->up) {
		return;
	}

	// Audit pre-conditions
	HWSPC_DEV_AUDIT(dev);
	HWSPC_ASSERT(core < HWSPC_TX_CORES);
	HWSPC_ASSERT(fifo_idx < HWSPC_TX_FIFOS);

	// Setup locals
	txfifo = &dev->txfifo;
	regs = txfifo->blk_regs;

	// If using descriptor basis on index programmed for the descriptor ring.
	// Adjust curr_ptr and last_ptr based on descriptor size.
	if (dev->dma_idx_unit_mode) {
		txd_desc_size = sizeof(dma64dd_t);
		if (((wlc_info_t *)dev->wlc)->short_aqmdd) {
			aqm_desc_size = sizeof(dma64dd_short_t);
		} else {
			aqm_desc_size = sizeof(dma64dd_t);
		}
		ASSERT(ISPOWEROF2(txd_desc_size));
		ASSERT(ISPOWEROF2(aqm_desc_size));
	} else {
		txd_desc_size = 1;
		aqm_desc_size = 1;
	}

	BCM_REFERENCE(txd_desc_size);
	BCM_REFERENCE(aqm_desc_size);

	// Consume all OUT resp ring
	hwspc_spc_out_resp_wait_to_finish(dev);

	if (isset(txfifo->fifo_enab, fifo_idx)) {
		// Use register interface to program hwspc_txfifo_fifoctx_t in AXI memory
		HWSPC_WR_REG_NAME(dev, HWSPC3b, regs, txdma, fifo_index, fifo_idx);
		// Delay 1 us before update context.
		OSL_DELAY(1);

		/* SOUP Model uses RPC (SOUP_RPC_CMD_H2S_AXI_MEM_UPD) framework
		 * to update AXI memory but RPC will update all TxFIFO parameters.
		 * So fill all TxFIFO fields in HWSPC virtual registers
		 */

		// PKT FIFO context: hwspc_txfifo_fifoctx::pkt_fifo
		if (HWSPC_BLK_IS_VIRT(dev, HWSPC_TXFIFO_ID)) {
			// hwspc_txfifo_fifoctx::pkt_fifo.base.loaddr
			val32 = txfifo->fifo_base[fifo_idx].loaddr;
			HWSPC_WR_REG_NAME(dev, HWSPC3b, regs, txdma, fifo_base_addrlo, val32);
			// hwspc_txfifo_fifoctx::pkt_fifo.base.hiaddr
			val32 = txfifo->fifo_base[fifo_idx].hiaddr | dev->pcie_dma_h32;
			HWSPC_WR_REG_NAME(dev, HWSPC3b, regs, txdma, fifo_base_addrhi, val32);
		}
		// hwspc_txfifo_fifoctx::pkt_fifo.curr_ptr
		txd_ld_cd_sw = (txfifo->fifo_base[fifo_idx].loaddr / txd_desc_size) &
			HWSPC_DMA_DESC_PKT_FIFO_IDX_MASK;
		HWSPC_WR_REG_NAME(dev, HWSPC3b, regs, txdma, fifo_rd_index, txd_ld_cd_sw);
		// hwspc_txfifo_fifoctx::pkt_fifo.last_ptr
		HWSPC_WR_REG_NAME(dev, HWSPC3b, regs, txdma, fifo_wr_index, txd_ld_cd_sw);
		// hwspc_txfifo_fifoctx::pkt_fifo.depth
		// We have to reconfig depth field to trigger HWSPC update
		val32 = txfifo->fifo_depth[fifo_idx];
		HWSPC_WR_REG_NAME(dev, HWSPC3b, regs, txdma, fifo_depth, val32);
		// Delay 1 us after update context.
		OSL_DELAY(1);

		// AQM FIFO context: hwspc_txfifo_fifoctx::aqm_fifo
		if (HWSPC_BLK_IS_VIRT(dev, HWSPC_TXFIFO_ID)) {
			// hwspc_txfifo_fifoctx::aqm_fifo.base.loaddr
			val32 = txfifo->aqm_fifo_base[fifo_idx].loaddr;
			HWSPC_WR_REG_NAME(dev, HWSPC3b, regs, txdma, aqm_base_addrlo, val32);
			// hwspc_txfifo_fifoctx::aqm_fifo.base.hiaddr
			val32 = txfifo->aqm_fifo_base[fifo_idx].hiaddr | dev->pcie_dma_h32;
			HWSPC_WR_REG_NAME(dev, HWSPC3b, regs, txdma, aqm_base_addrhi, val32);
		}
		// hwspc_txfifo_fifoctx::aqm_fifo.curr_ptr
		aqm_ld_cd_sw = (txfifo->aqm_fifo_base[fifo_idx].loaddr / aqm_desc_size) &
			HWSPC_DMA_DESC_AQM_FIFO_IDX_MASK;
		HWSPC_WR_REG_NAME(dev, HWSPC3b, regs, txdma, aqm_rd_index, aqm_ld_cd_sw);
		// hwspc_txfifo_fifoctx::aqm_fifo.last_ptr
		HWSPC_WR_REG_NAME(dev, HWSPC3b, regs, txdma, aqm_wr_index, aqm_ld_cd_sw);
		// hwspc_txfifo_fifoctx::aqm_fifo.depth
		val32 = txfifo->aqm_fifo_depth[fifo_idx];
		HWSPC_WR_REG_NAME(dev, HWSPC3b, regs, txdma, aqm_depth, val32);
		// Delay 1 us after update context.
		OSL_DELAY(1);

#if defined(HWSPC_SOUP_BUILD)
		if (HWSPC_BLK_IS_VIRT(dev, HWSPC_TXFIFO_ID)) {
			uint32 axi_mem_offset = HWSPC_AXI_TXFIFO_TXFIFOS;
			/* Notify SOUP to update virtual AXI memory */
			soup_rpc_invoke(dev, SOUP_RPC_CMD_H2S_AXI_MEM_UPD, &axi_mem_offset);
		}
#endif /* HWSPC_SOUP_BUILD */
	}

	return;

}

uint // Get TxFIFO's active descriptor count
hwspc_txfifo_dma_active(struct hwspc_dev *dev, uint32 core, uint32 fifo_idx)
{
	uint16 mpdu_count;
	hwspc_txfifo_shadow64_t *shadow64;

	if (!dev)
		return 0;

	// Audit pre-conditions
	HWSPC_DEV_AUDIT(dev);
	HWSPC_ASSERT(core < HWSPC_TX_CORES);
	HWSPC_ASSERT(fifo_idx < HWSPC_TX_FIFOS);

	// Read txfifo shadow packet count
	shadow64 = (hwspc_txfifo_shadow64_t *)dev->txfifo.txfifo_shadow;
	mpdu_count = shadow64[fifo_idx].mpdu_count;

	return mpdu_count;
}

void // Reclaim MAC Tx DMA posted packets
hwspc_txfifo_dma_reclaim(struct hwspc_dev *dev, uint32 core, bool is_mlo)
{
	uint iter, fifo;
	uint nfifo_start, nfifo_total;
	int16 pktcnt;
	wlc_info_t *wlc;
	hwspc_txfifo_t *txfifo;
	hwspc_txfifo_shadow64_t *shadow64;
	hwspc_txfifo_shadow64_t *myshadow64;

	// Audit pre-conditions
	HWSPC_DEV_AUDIT(dev);

	// Setup locals
	wlc = (wlc_info_t *)dev->wlc;
	txfifo = &dev->txfifo;
	shadow64 = (hwspc_txfifo_shadow64_t *)txfifo->txfifo_shadow;

	/* update spcout req ring sw rd index for the requests that
	 * does not need response, otherwise we may invalidate already
	 * processed requests
	 */
	hwspc_spc_rqst_ring_rd_upd(dev, hwspc_out_rqst_ring);

#ifdef HWSPC_MLO_BUILD
	if (is_mlo) {
		/* Only MAP should reclaim MLO TxFIFOs */
		ASSERT(dev->mlo_role == MLC_ROLE_MAP);
		nfifo_start = WLC_HW_TX_FIFO_MLO_START(wlc);
		nfifo_total = WLC_HW_NFIFO_MLO(wlc);
	} else if (dev->mlo_role == MLC_ROLE_AAP) {
		/* Don't sync MLO TxFIFO's on AUX links */
		nfifo_start = 0;
		nfifo_total = WLC_NFIFO_TX_HW(wlc) - WLC_HW_NFIFO_MLO(wlc);
	} else
#endif /* HWSPC_MLO_BUILD */
	{
		nfifo_start = 0;
		nfifo_total = WLC_NFIFO_TX_HW(wlc);
	}

	fifo = nfifo_start;
	for (iter = 0; iter < nfifo_total; iter++, fifo++) {
		if (!isset(txfifo->fifo_enab, fifo)) {
			continue;
		}

		// Cancel all posted SPC_OUT requests for this FIFO
		hwspc_txfifo_spc_rqst_invalidate(dev, fifo);

		myshadow64 = &shadow64[fifo];
		if (myshadow64->mpdu_count > 0) {
			/* free any posted tx packets */
			hwspc_txfifo_shadow_reclaim(dev, 0, fifo);
			HWSPC_ERROR(("%s fifo %d REMAINS %d pkts\n", HWSPC3b, fifo,
				myshadow64->mpdu_count));
		}

		pktcnt = TXPKTPENDGET(wlc, fifo);
		if (pktcnt > 0) {
			HWSPC_ERROR(("%s fifo %d REMAINS %d pkts\n", HWSPC3b, fifo, pktcnt));
		}
		HWSPC_TRACE(("%s pktpend fifo %d cleared\n", HWSPC3b, fifo));
	}

	// Don't disable/reset the 3b block with MLO reset
	if (!is_mlo) {
#if defined(HWSPC_6721B0_WAR)
		if (HWSPCREV_LE(dev->corerev, 139) && HWSPC_BLK_IS_PHYS(dev, HWSPC_TXFIFO_ID)) {
			HWSPC_WARN(("%s: Skip Disable and Reset for BLK 3b\n", __FUNCTION__));
		} else
#endif /* HWSPC_6721B0_WAR */
		{
			/* Disable 3b block, because we don't disable 3b for
			 * hwspc_txfifo_shadow_reclaim
			 */
			hwspc_module_request(dev, HWSPC_MODULE_TXFIFO, HWSPC_MODULE_ENABLE, FALSE);

			// Reset 3b block
			hwspc_module_request(dev, HWSPC_MODULE_TXFIFO, HWSPC_MODULE_RESET, TRUE);
			hwspc_module_request(dev, HWSPC_MODULE_TXFIFO, HWSPC_MODULE_RESET, FALSE);
			HWSPC_ERROR(("=== wl%d: %s Reset 3b block ===\n", wlc->pub->unit, HWSPC3b));
		}
	}
}

static void // Free pkts of TxFIFOs shadow context
hwspc_txfifo_shadow_reclaim(hwspc_dev_t *dev, uint32 core, uint32 fifo_idx)
{
	wlc_info_t *wlc;
	void *p;
	int16 cnt;

	HWSPC_FTRACE(HWSPC3b);

	// Audit pre-conditions
	HWSPC_DEV_AUDIT(dev);

	// Setup locals
	wlc = (wlc_info_t *)dev->wlc;
	cnt = 0;

	while ((p = hwspc_txfifo_getnexttxp(dev, fifo_idx, HNDDMA_RANGE_ALL))) {
#ifdef WLC_MACDBG_FRAMEID_TRACE
		wlc_macdbg_frameid_trace_sync(wlc->macdbg, p);
#endif
		PKTFREE(dev->osh, p, TRUE);
		cnt++;
	}

	if (cnt > 0) {
		if (TXPKTPENDGET(wlc, fifo_idx) < cnt) {
			HWSPC_ERROR(("%s fifo %d TXPKTPEND %d free_cnt %d\n", HWSPC3b,
				fifo_idx, TXPKTPENDGET(wlc, fifo_idx), cnt));
			cnt = TXPKTPENDGET(wlc, fifo_idx);
		}
		wlc_txfifo_complete(wlc, NULL, fifo_idx, cnt);
		HWSPC_INFO(("%s reclaim fifo %d pkts %d\n", HWSPC3b, fifo_idx, cnt));
	}
}

#if defined(HWSPC_DUMP)
void
hwspc_txfifo_dump_pkt(void *pkt, struct bcmstrbuf *b,
	const char *title, bool one_shot)
{
	/* Ignore dump */
	if (!(hwspc_pktdump_level & HWSPC_PKTDUMP_TXFIFO)) {
		return;
	}

	hwspc_pkt_dump(HWSPC_TXFIFO_ID, pkt, b, title, 0, one_shot,
		(hwspc_pktdump_level & HWSPC_PKTDUMP_TXFIFO_RAW) ? TRUE : FALSE);
}
#endif /* HWSPC_DUMP */

#if (HWSPC_DEBUG_BUILD >= 1) && (defined(BCMDBG) || 0 || defined(HWSPC_DUMP))
static INLINE void
_hwspc_txfifo_dump_shadow64(hwspc_txfifo_t *txfifo, struct bcmstrbuf *b,
	uint32 fifo_idx, bool dump_txfifo_shadow)
{
	hwspc_txfifo_shadow64_t *shadow64, *myshadow64;

	//HWSPC_ASSERT(fifo_idx < HWSPC_OVFLWQ_MAX);

	shadow64 = (hwspc_txfifo_shadow64_t *)txfifo->txfifo_shadow;
	myshadow64 = &shadow64[fifo_idx];

	HWSPC_BPRINT(b, "+ %2u txshadow64 head<"DADDR64_FMT"> tail<"DADDR64_FMT"> "
		"count<%u,%u> resp_mpdu<%u> hw.avail<%u,%u> stats.count<%u,%u> "
		"peekdefer<%u>\n", fifo_idx,
		DADDR64_VAL(myshadow64->pkt_head), DADDR64_VAL(myshadow64->pkt_tail),
		myshadow64->pkt_count, myshadow64->mpdu_count, myshadow64->resp_mpdu_count,
		myshadow64->hw.txd_avail, myshadow64->hw.aqm_avail,
		myshadow64->stats.pkt_count, myshadow64->stats.mpdu_count,
		myshadow64->stats.peek_defer);

	HWSPC_PKTDUMP_EXPR({
		if (dump_txfifo_shadow) {
			void *pkt;

			// Save in the shadow before update the write index.
			pkt = myshadow64->pkt_head_p;
			if (pkt == NULL)
				return;

			hwspc_pkt_dump(HWSPC_TXFIFO_ID, pkt, b, "shadow64", 0, FALSE, FALSE);
		}
	});
}
#endif /* HWSPC_DEBUG_BUILD >= 1 */

// Initialize TxFIFO shadow's available PKT/AQM descriptors from the ring depths
static void
hwspc_txfifo_shadow_avail_init(hwspc_txfifo_t *txfifo, uint32 fifo_idx)
{
	hwspc_txfifo_shadow64_t *shadow64;

	setbit(txfifo->shadow_inited, fifo_idx);
	// txd_avail needs bigger than HWSPC_MACFIFO_EMPTY_CNT.
	// HWSPC3b will stop working if available count is equal
	// to HWSPC_MACFIFO_EMPTY_CNT.
	// Reserve HWSPC_MACFIFO_EMPTY_CNT + 1 for txd_avail.
	// aqm_avail needs bigger than HWSPC_MACAQM_EMPTY_CNT.
	// HWSPC3b will stop working if available count is equal
	// to HWSPC_MACAQM_EMPTY_CNT.
	// Reserve HWSPC_MACAQM_EMPTY_CNT + 1 for aqm_avail.
	shadow64 = (hwspc_txfifo_shadow64_t *)txfifo->txfifo_shadow;
	shadow64 += fifo_idx; // Move to specific index

	HWSPC_ASSERT((shadow64->pkt_count == 0) && (shadow64->mpdu_count == 0));

	shadow64->hw.txd_avail = txfifo->fifo_depth[fifo_idx] -
		(HWSPC_MACFIFO_EMPTY_CNT + 1) - 1;
	shadow64->hw.aqm_avail = txfifo->aqm_fifo_depth[fifo_idx] -
		(HWSPC_MACAQM_EMPTY_CNT + 1) - 1;
}

void
hwspc_txfifo_descs_inc(hwspc_txfifo_t *txfifo, uint32 fifo_idx, uint16 txdescs,
	uint16 aqmdescs)
{
	hwspc_txfifo_shadow64_t *shadow64;

	shadow64 = (hwspc_txfifo_shadow64_t *)txfifo->txfifo_shadow;
	shadow64 += fifo_idx; // Move to specific index

	// Increase TX/AQM available descriptors
	shadow64->hw.txd_avail += txdescs;
	shadow64->hw.aqm_avail += aqmdescs;
}

void
hwspc_txfifo_descs_dec(hwspc_txfifo_t *txfifo, uint32 fifo_idx, uint16 txdescs,
	uint16 aqmdescs)
{
	hwspc_txfifo_shadow64_t *shadow64;

	shadow64 = (hwspc_txfifo_shadow64_t *)txfifo->txfifo_shadow;
	shadow64 += fifo_idx; // Move to specific index

	// Decrease TX/AQM available descriptors
	HWSPC_ASSERT(shadow64->hw.txd_avail >= txdescs);
	HWSPC_ASSERT(shadow64->hw.aqm_avail >= aqmdescs);
	shadow64->hw.txd_avail -= txdescs;
	shadow64->hw.aqm_avail -= aqmdescs;
}

uint16
hwspc_txfifo_txd_avail(struct hwspc_dev *dev, uint fifo)
{
	wlc_info_t *wlc;
	hwspc_txfifo_t *txfifo;
	hwspc_txfifo_shadow64_t *shadow64;

	wlc = (wlc_info_t *)dev->wlc;

	// Audit pre-conditions
	HWSPC_DEV_AUDIT(dev);
	HWSPC_ASSERT(fifo < HWSPC_TX_FIFOS);
	txfifo = &dev->txfifo;

	// Read txfifo shadow packet count
	shadow64 = (hwspc_txfifo_shadow64_t *)txfifo->txfifo_shadow;
	shadow64 += fifo; // Move to specific index

	return shadow64->hw.txd_avail;
}

uint16
hwspc_txfifo_aqm_avail(struct hwspc_dev *dev, uint fifo)
{
	wlc_info_t *wlc;
	hwspc_txfifo_t *txfifo;
	hwspc_txfifo_shadow64_t *shadow64;

	wlc = (wlc_info_t *)dev->wlc;

	// Audit pre-conditions
	HWSPC_DEV_AUDIT(dev);
	HWSPC_ASSERT(fifo < HWSPC_TX_FIFOS);
	txfifo = &dev->txfifo;

	// Read txfifo shadow packet count
	shadow64 = (hwspc_txfifo_shadow64_t *)txfifo->txfifo_shadow;
	shadow64 += fifo; // Move to specific index

	return shadow64->hw.aqm_avail;
}

bool
hwspc_txfifo_descs_isfull(struct hwspc_dev *dev, uint fifo, uint16 txdescs, uint16 aqmdescs)
{
	wlc_info_t *wlc;
	hwspc_txfifo_t *txfifo;
	hwspc_txfifo_pktlist_t *pktlist;
	hwspc_txfifo_shadow64_t *shadow64;

	// Audit pre-conditions
	HWSPC_DEV_AUDIT(dev);
	HWSPC_ASSERT(fifo < HWSPC_TX_FIFOS);
	txfifo = &dev->txfifo;
	wlc = (wlc_info_t *)dev->wlc;
	pktlist = txfifo->pktlist;
	BCM_REFERENCE(pktlist);

	// Read txfifo shadow packet count
	shadow64 = (hwspc_txfifo_shadow64_t *)txfifo->txfifo_shadow;
	shadow64 += fifo; // Move to specific index

	// For PKTPGR, both HW and SW mpdu_count
	if (aqmdescs > shadow64->hw.aqm_avail) {
		HWSPC_TRACE(("aqm-%d: request %d > avail %d\n", fifo, aqmdescs,
			shadow64->hw.aqm_avail));
		return TRUE;
	}

	if (txdescs > shadow64->hw.txd_avail) {
		HWSPC_TRACE(("fifo-%d: request %d > avail %d pktlist<%d,%d>\n",
			fifo, txdescs, shadow64->hw.txd_avail, pktlist->mpdu_count,
			pktlist->txdescs));
		return TRUE;
	}

	return FALSE;
}

/* Dequeue the packet from myshadow and do PVMAP */
static void *
hwspc_txfifo_shadow64_dequeue(struct hwspc_dev *dev, uint32 fifo_idx,
	bool peek, uint32 range)
{
	hwspc_txfifo_t *txfifo;
	hwspc_txfifo_shadow64_t *shadow64, *myshadow64;
	void *pkt, *fte;
	uint16 pkt_count;
	pv64_t addr_dev, addr_va;

	// Audit pre-conditions
	HWSPC_DEV_AUDIT(dev);
	HWSPC_ASSERT(fifo_idx < HWSPC_TX_FIFOS);

	txfifo = &dev->txfifo;
	shadow64 = (hwspc_txfifo_shadow64_t *)txfifo->txfifo_shadow;
	myshadow64 = &shadow64[fifo_idx];

	/* Return peeked packet if available */
	if (myshadow64->peeked_pkt) {
		pkt = myshadow64->peeked_pkt;
		goto done;
	}

	/* Dequeue only if the packet is translated by blk3b */
	if (myshadow64->resp_mpdu_count == 0) {
		if (peek) {
			myshadow64->stats.peek_defer++;
		}

		/* Reclaim path should always have resp_mpdu_count available */
		HWSPC_ASSERT((range != HNDDMA_RANGE_ALL) || (myshadow64->mpdu_count == 0));

		return NULL;
	}

	/* Shadow always holds device addresses (PA for BPM, VA for MPM).
	 * Translate pkt_head_p to a kernel VA before any dereference.
	 */
	addr_dev.pvptr = PNBUFF_2_WKBUFF(myshadow64->pkt_head_p);
	if (addr_dev.pvptr == NULL) {
		return NULL;
	}
	__hwspc_buf_to_cpu(dev, &addr_dev, &addr_va);
	pkt = WKBUFF_2_PNBUFF(addr_va.vptr);

	/* Advance head: the link field was also stored as device format */
	if (PKTLINK(pkt)) {
		addr_dev.pvptr = PNBUFF_2_WKBUFF(PKTLINK(pkt));
		PKTSETLINK(pkt, NULL);

		myshadow64->pkt_head_p = WKBUFF_2_PNBUFF(addr_dev.pvptr);
	} else {
		ASSERT(myshadow64->mpdu_count == 1);
		myshadow64->pkt_head_p = NULL;
		myshadow64->pkt_tail_p = NULL;
	}

	/* Translate all BPM physical addresses to virutal addresses */
	hwspc_pktlist_pvmap_to_cpu(dev, pkt);

	if (!dev->d11_cpu_format_enab) {
		for (fte = pkt; fte != NULL; fte = PKTNEXT(dev->osh, fte)) {
			/* Convert HWSPC (3B) packet to SW compatible format */
			hwspc_pkt_dev_to_cpu(dev, fte);
		}
	}

done:

	if (peek) {
		myshadow64->peeked_pkt = pkt;
	} else {
		myshadow64->peeked_pkt = NULL;

		// pkt_count
		pkt_count = pkttotsegcnt(dev->osh, pkt);
		// The frag_num in pkt should not be 0
		ASSERT(pkt_count > 0);

		HWSPC_ASSERT(myshadow64->pkt_count >= pkt_count);
		myshadow64->pkt_count -= pkt_count;
		myshadow64->mpdu_count--;
		HWSPC_ASSERT(myshadow64->resp_mpdu_count);
		myshadow64->resp_mpdu_count--;
	}

	return pkt;
}

void * // Provide the TXed packet
hwspc_txfifo_getnexttxp(struct hwspc_dev *dev, uint32 fifo_idx, uint32 range)
{
	void *pkt;
	uint16 txdescs;

	pkt = hwspc_txfifo_shadow64_dequeue(dev, fifo_idx, FALSE, range);

	if (pkt == NULL) {
		if (range != HNDDMA_RANGE_ALL) {
			HWSPC_ERROR(("%s TX FIFO-%d shadow is empty\n",
				HWSPC3b, fifo_idx));
		}

		return NULL;
	}

	HWSPC_TRACE(("%s Get a txp %p (%s) from TX FIFO-%d shadow\n", HWSPC3b, pkt,
		PKTISSPC(dev->osh, pkt) ? "SPC" : "non-SPC", fifo_idx));

	// Reclaim the TX descriptors
	txdescs = HWSPCPKTNDESC(pkt);

#if defined(HWSPC_SOUP_BUILD)
	if (HWSPC_BLK_IS_VIRT(dev, HWSPC_TXFIFO_ID)) {
		soup_rpc_cmd_h2s_txfifo_cd_upd_t txfifo_cd_upd;

		txfifo_cd_upd.rqst.fifo_idx	= fifo_idx;
		txfifo_cd_upd.rqst.pkt_fifo_cnt = txdescs;
		txfifo_cd_upd.rqst.aqm_fifo_cnt = 1;

		/* Update CD for PKT and AQM FIFO in AXI Memory */
		soup_rpc_invoke(dev, SOUP_RPC_CMD_H2S_TXFIFO_CD_UPD, &txfifo_cd_upd);
	}
#endif /* HWSPC_SOUP_BUILD */

	hwspc_txfifo_descs_inc(&dev->txfifo, fifo_idx, txdescs, 1);

	return pkt;
}

void * // Peek a TXed packet
hwspc_txfifo_peeknexttxp(struct hwspc_dev *dev, uint32 fifo_idx)
{
	return hwspc_txfifo_shadow64_dequeue(dev, fifo_idx, TRUE, HNDDMA_RANGE_TRANSFERED);
}

int // HWSPC txfifo map function.
hwspc_txfifo_map_pkts(struct hwspc_dev *dev, uint32 fifo_idx, void *cb, void *ctx)
{
	hwspc_txfifo_shadow64_t *shadow64, *myshadow64;
	void *pkt;
	map_pkts_cb_fn map_pkts_cb = (map_pkts_cb_fn)cb;
	pv64_t addr_dev, addr_va;

	shadow64 = (hwspc_txfifo_shadow64_t *)dev->txfifo.txfifo_shadow;
	myshadow64 = &shadow64[fifo_idx];

	pkt = myshadow64->peeked_pkt;
	if (pkt) {
		ASSERT(PKTSEGCNT(dev->osh, pkt) > 0);
		(void)map_pkts_cb(ctx, (void*)pkt);
	}

	/* Shadow holds device addresses; translate pkt_head_p to VA first. */
	addr_dev.pvptr = PNBUFF_2_WKBUFF(myshadow64->pkt_head_p);
	if (addr_dev.pvptr == NULL) {
		return BCME_OK;
	}
	__hwspc_buf_to_cpu(dev, &addr_dev, &addr_va);
	pkt = WKBUFF_2_PNBUFF(addr_va.vptr);

	while (pkt) {
		ASSERT(PKTSEGCNT(dev->osh, pkt) > 0);
		(void)map_pkts_cb(ctx, (void*)pkt);

		if (PKTLINK(pkt)) {
			addr_dev.pvptr = PNBUFF_2_WKBUFF(PKTLINK(pkt));
			__hwspc_buf_to_cpu(dev, &addr_dev, &addr_va);
			pkt = WKBUFF_2_PNBUFF(addr_va.vptr);
		} else {
			pkt = NULL;
		}
	}
	return BCME_OK;
}

static INLINE uint16
hwspc_txfifo_pktcnt_calc(hwspc_dev_t *dev, void *p, uint16 *pkt_count, uint16 *txdescs)
{
	uint16 seg_cnt;

	*txdescs += PKTLEN(dev->osh, p) ? 1 : 0;

	seg_cnt = pkttotsegcnt(dev->osh, p);
	*pkt_count += seg_cnt;
	*txdescs += seg_cnt;

	return *pkt_count;
} // hwspc_txfifo_pktcnt_calc

// Audit PUQID in a single PDU before SPC_OUT request
void
hwspc_txfifo_audit_puqid(struct hwspc_dev *dev, void *pdu, uint32 fifo_idx)
{
	uint8 *pkt_data;
	d11txh_rev128_t *txh;
	uint8 puqid;
	uint tsoHdrSize;

	if (pdu == NULL) {
		HWSPC_ERROR(("%s: %s PDU is NULL!\n", HWSPC3b, __FUNCTION__));
		return;
	}

	pkt_data = PKTDATA(dev->osh, pdu);
	if (pkt_data == NULL) {
		HWSPC_ERROR(("%s: %s PDU has NULL pkt_data!\n",
			HWSPC3b, __FUNCTION__));
		return;
	}

	/* Check if packet has TXHDR */
	if (!(WLPKTTAG(pdu)->flags & WLF_TXHDR)) {
		if (fifo_idx != TX_LMI_FIFO_PUQ) {
			HWSPC_ERROR(("%s: %s PDU missing WLF_TXHDR flag! flags=0x%x\n",
				HWSPC3b, __FUNCTION__, WLPKTTAG(pdu)->flags));
		}
		return;
	}

	tsoHdrSize = TSO_HEADER_PASSTHROUGH_LENGTH;

	/* Get TXH pointer (skip TSO header) */
	txh = (d11txh_rev128_t *)(pkt_data + tsoHdrSize);

	/* Extract PUQID from TXH */
	puqid = txh->PUQID;

	/* Audit PUQID value */
	if (puqid != (uint8)fifo_idx) {
		/* In PUQ mode, puqid should match fifo_idx */
		HWSPC_TRACE(("%s: %s PDU PUQID mismatch: puqid=%u fifo_idx=%u "
			"(may be valid for queue remapping)\n",
			HWSPC3b, __FUNCTION__, puqid, fifo_idx));
	}

	/* Additional debug info */
	HWSPC_TRACE(("%s: %s PDU PUQID=%u fifo_idx=%u FrameID=0x%04x Chanspec=0x%04x\n",
		HWSPC3b, __FUNCTION__, puqid, fifo_idx,
		ltoh16(txh->FrameID), ltoh16(txh->Chanspec)));
}

// Handle a request from WLAN driver for transmission of a pktlist
// SPC-Out Rqst PktLIST
// Return BCME_BUSY if we cannot post to the SPC_OUT ring. In that case,
// keep the pktlist intact (no translations).
int
hwspc_txfifo_pktlist_xmit_request(struct hwspc_dev *dev, uint32 core,
	uint32 fifo_idx, uint fifo_depth)
{
	hwspc_txfifo_t *txfifo;
	hwspc_txfifo_pktlist_t *pktlist;
	void *pktlist_head, *pktlist_tail;
	uint16 pkt_count, mpdu_count, txdescs;
	hwspc_txfifo_shadow64_t *shadow64;
	hwspc_out_rqst_d11_txfifo_t rqst = {0};
	int trans_id;
	pv64_t addr_va, addr_dev;
	pv64_t head, tail;

	HWSPC_DEV_AUDIT(dev);
	HWSPC_ASSERT(core < HWSPC_TX_CORES);
	HWSPC_ASSERT(fifo_idx < HWSPC_TX_FIFOS);
	txfifo = &dev->txfifo;

	pktlist = txfifo->pktlist;
	pktlist_head = pktlist->head;
	pktlist_tail = pktlist->tail;
	pkt_count = pktlist->pkt_count;
	mpdu_count = pktlist->mpdu_count;
	txdescs = pktlist->txdescs;

	HWSPC_TRACE(("%s: %s fifo=%d pkt_count=%u mpdu_count=%u txdescs=%u fifo_depth=%u\n",
		HWSPC3b, __FUNCTION__, fifo_idx, pkt_count, mpdu_count, txdescs, fifo_depth));

	HWSPC_ASSERT(!hwspc_ring_is_full(dev,
		hwspc_spc_blk_ring_obj(dev, hwspc_out_rqst_ring, HWSPC_TRANS_CMD_TXFIFO, TRUE)));
	HWSPC_ASSERT(pkt_count <= txdescs);
	HWSPC_ASSERT(mpdu_count <= fifo_depth);

	rqst.trans_cmd          = HWSPC_TRANS_CMD_TXFIFO;
	rqst.need_resp          = HWSPC_RESP_REQD;
	rqst.invalid		= HWSPC_CMD_NOT_INVALID;
	rqst.tagged             = HWSPC_CMD_NOT_TAGGED;
	rqst.assist_enables     = HWSPC_ASSIST_EN_AUDIT |
				  (dev->pvmap_enab ? HWSPC_ASSIST_EN_PVMAP : 0) |
				  (dev->d11_cpu_format_enab ? HWSPC_ASSIST_EN_CPU_FORMAT : 0);
	rqst.pdu_count          = mpdu_count;
	rqst.sdu_count          = pkt_count;
	rqst.fifo_id		= fifo_idx;
	rqst.fifo_depth		= fifo_depth;

	/* Translate all BPM virtual addresses to physical addresses.
	 * MPM pointers already carry VA and are passed through unchanged.
	 */
	hwspc_pktlist_pvmap_to_dev(dev, pktlist_head);
	head.vu64 = (uint64)(uintptr)pktlist_head;
	tail.vu64 = (uint64)(uintptr)pktlist_tail;

	/* head/tail carry pNBuff_t WKB_PTR encoding (lo2=0b01); use wkb variant. */
	__hwspc_wkb_to_dev(dev, &head, (pv64_t *)&rqst.pktlist_head_paddr64);
	__hwspc_wkb_to_dev(dev, &tail, (pv64_t *)&rqst.pktlist_tail_paddr64);

#if defined(HWSPC_AUDIT)
	/* Audit HWSPC-compliant WKB list in HW-facing PVMAP state.
	 * Pass the same PA that was handed to HW (after hwspc_pktlist_pvmap_to_dev). */
	hwspc_audit_wkblist(dev,
		(pv64_t *)&rqst.pktlist_head_paddr64,
		(pv64_t *)&rqst.pktlist_tail_paddr64,
		mpdu_count, pkt_count, HWSPC_AUDIT_BLK_3B,
		"Audit-TxFIFO", __FUNCTION__);
#endif /* HWSPC_AUDIT */

	/* WAR for corerev < 139 (e.g. 6721B0): 3B block does not accept VA for MPM
	 * buffer in head/tail.
	 */
	if (HWSPCREV_LT(dev->corerev, 139)) {
		hwspc_head_tail_war_to_dev(dev, &head, &tail,
				(pv64_t *)&rqst.pktlist_head_paddr64,
				(pv64_t *)&rqst.pktlist_tail_paddr64,
				HWSPC3b);
	}

	// Assert that the head WKB matches the format assist_enables requested above.
	HWSPC_ASSERT(dev->d11_cpu_format_enab ?
		(PKTLEN(dev->osh, pktlist_head) != 0) :
		(PKTLEN(dev->osh, pktlist_head) == 0));

	trans_id = hwspc_spc_request(dev, hwspc_out_rqst_ring, &rqst);
	if (trans_id == HWSPC_FAILURE) {
		HWSPC_TRACE(("%s OUT::RQST TXDMA failure\n", HWSPC3b));
		goto failure;
	}

	HWSPC_TRACE(("%s: %s hwspc_spc_request success fifo=%d pkt_count=%u mpdu_count=%u "
		"txdescs=%u fifo_depth=%u trans_id=%u head=%s\n",
		HWSPC3b, __FUNCTION__, fifo_idx, pkt_count, mpdu_count,
		txdescs, fifo_depth, trans_id,
		IS_WKBUFF_PTR(pktlist_head) ?
			"WKB" : (IS_SKBUFF_PTR(pktlist_head) ? "SKB" : "Unknown")));

	// Increase the out tx rqst counter.
	HWSPC_COUNT_INC(dev->spc.out_tx_rqst, 1);

	// Update the shadow list
	shadow64 = (hwspc_txfifo_shadow64_t *)txfifo->txfifo_shadow;
	shadow64 += fifo_idx; // Move to specific index

	/* After hwspc_pktlist_pvmap_to_dev(), the WKB link fields are already in
	 * device address form (PA for BPM, VA for MPM). Store pktlist_head
	 * in the same form so the shadow always holds device addresses, giving
	 * dequeue a single consistent PA2VA path.
	 */
	addr_va.pvptr = PNBUFF_2_WKBUFF(pktlist_head);
	__hwspc_buf_to_dev(dev, &addr_va, &addr_dev);
	if (shadow64->pkt_head_p == NULL) {
		ASSERT(shadow64->pkt_tail_p == NULL);
		shadow64->pkt_head_p = WKBUFF_2_PNBUFF(addr_dev.vptr);
	} else {
		pv64_t shadow_dev;

		/* Link previous tail to this batch using device address */
		shadow_dev.pvptr = shadow64->pkt_tail_p;
		__hwspc_buf_to_cpu(dev, &shadow_dev, &addr_va);
		PKTSETLINK(addr_va.vptr, WKBUFF_2_PNBUFF(addr_dev.vptr));
	}

	addr_va.pvptr = PNBUFF_2_WKBUFF(pktlist_tail);
	__hwspc_buf_to_dev(dev, &addr_va, &addr_dev);
	shadow64->pkt_tail_p = WKBUFF_2_PNBUFF(addr_dev.vptr);

	shadow64->pkt_count += pkt_count;
	shadow64->mpdu_count += mpdu_count;

	// Decrease TX/AQM available descriptors
	shadow64->hw.txd_avail -= txdescs;
	shadow64->hw.aqm_avail -= mpdu_count;

	// Clear the pktlist for the next request
	pktlist->head = pktlist->tail = NULL;
	pktlist->pkt_count = pktlist->mpdu_count = 0;
	pktlist->txdescs = 0;
	pktlist->fifo = (uint32)~0;

	return BCME_OK;

failure:
	hwspc_pktlist_pvmap_to_cpu(dev, pktlist_head);
	return BCME_BUSY;
} // hwspc_txfifo_pktlist_xmit_request

// Invoked by wlc_bmac_txfifo_commit() to start a SPC-Out RQST.
int hwspc_txfifo_commit(struct hwspc_dev *dev, uint32 fifo_idx)
{
	wlc_info_t *wlc;
	hwspc_txfifo_t *txfifo;
	hwspc_txfifo_pktlist_t *pktlist;
	uint fifo_depth = 0;
	dmaaddr_t pa;

	HWSPC_DEV_AUDIT(dev);
	HWSPC_ASSERT(fifo_idx < HWSPC_TX_FIFOS);
	wlc = dev->wlc;
	BCM_REFERENCE(wlc);
	txfifo = &dev->txfifo;
	pktlist = txfifo->pktlist;

	HWSPC_TRACE(("%s: %s fifo=%d\n", HWSPC3b, __FUNCTION__, fifo_idx));
	if (pktlist->head == NULL) {
		return BCME_OK;
	}

	dma_get_fifo_info(WLC_HW_DI((wlc_info_t *)(dev->wlc), fifo_idx), &pa, &fifo_depth, TRUE);
	HWSPC_ASSERT(fifo_depth > 0);

	/* Handles 'ring is full' (BCME_BUSY)  */
	return hwspc_txfifo_pktlist_xmit_request(dev, 0, fifo_idx, fifo_depth);
} // hwspc_txfifo_commit

//hwa_txfifo_pktchain_ring_isfull(struct hwa_dev *dev)
bool
hwspc_txfifo_rqst_ring_isfull(struct hwspc_dev *dev)
{
	hwspc_ring_t *rqst_ring;

	HWSPC_ASSERT(dev != HWSPC_DEV_NULL);

	/* TXFIFO (3B) block may be physical or virtual. Using hwspc_spc_blk_ring_obj
	 * to get the ring irrespective of block configuration
	 */
	rqst_ring = hwspc_spc_blk_ring_obj(dev, hwspc_out_rqst_ring, HWSPC_TRANS_CMD_TXFIFO, TRUE);

	return (hwspc_ring_is_full(dev, rqst_ring));
}

// Move specific TxFIFO packets in SPC_OUT Req Q to SW shadow.
void
hwspc_txfifo_spc_rqst_invalidate(struct hwspc_dev *dev, uint32 fifo_idx)
{
	uint8           trans_cmd;
	uint16          depth;
	int             wr_idx;
	int             rd_idx;
	hwspc_msg_ring_t ring;
	hwspc_ring_t    *rqst_ring;
	hwspc_message_t *rqst_msg;
	hwspc_spc_t     *spc;

	HWSPC_ASSERT(dev != HWSPC_DEV_NULL);
	HWSPC_ASSERT(((1 << HWSPC_TRANS_CMD_TXFIFO) & HWSPC_BLOCK_ID_ALL_MASK) != 0);

	// Setup locals
	spc = &dev->spc;
	ring = hwspc_out_rqst_ring;

	rqst_ring = hwspc_spc_blk_ring_obj(dev, ring, HWSPC_TRANS_CMD_TXFIFO, TRUE);

	// Is empty? hwspc_ring_is_cons_all will sync read.
	if (hwspc_ring_is_cons_all(dev, rqst_ring))
		return;

	// Stop req ring
	hwspc_spc_rqst_ring_stop(dev, rqst_ring->name, ring);

	// sync read again.
	hwspc_ring_prod_get(dev, rqst_ring);

	/* update spcout req ring sw rd index for the requests that
	 * does not need response, otherwise we may invalidate already
	 * processed requests
	 */
	hwspc_spc_rqst_ring_rd_upd(dev, hwspc_out_rqst_ring);

	wr_idx = HWSPC_RING_STATE(rqst_ring)->write;
	// We should use read_hw instead of read for invalidations.
	rd_idx = rqst_ring->read_hw;
	depth = rqst_ring->depth;

	HWSPC_INFO(("Cancel TxFIFO rqsts in \"%s\" ring for TxFIFO %d\n",
		rqst_ring->name, fifo_idx));

	while (rd_idx != wr_idx) {
		// Fetch req cmd
		rqst_msg = HWSPC_RING_ELEM(hwspc_message_t, rqst_ring, rd_idx);
		trans_cmd = rqst_msg->trans_cmd;

		if ((trans_cmd == HWSPC_TRANS_CMD_TXFIFO) &&
			(rqst_msg->invalid != HWSPC_CMD_INVALID)) {

			hwspc_out_rqst_d11_txfifo_t *rqst =
				(hwspc_out_rqst_d11_txfifo_t *)rqst_msg;

			if (rqst->fifo_id == fifo_idx) {

				HWSPC_INFO(("  Invalid + @ rd_idx<%d>\n", rd_idx));
				rqst_msg->invalid = HWSPC_CMD_INVALID;

				HWSPC_COUNT_DEC(spc->out_tx_rqst, 1);
				/* Cancelled and response will be delayed, increase resp_count
				 * here so reclaim path can dequeue packets from TxFIFO shadow
				 * list
				 */
				hwspc_txfifo_shadow_resp_count_inc(dev, rqst->fifo_id,
					rqst->pdu_count);
			}
		}

		// Next.
		rd_idx = (rd_idx + 1) % depth;
	}

	hwspc_spc_rqst_ring_start(dev, rqst_ring->name, ring);
}

/* Avaialable resp mpdu packets in the shadow list for a given fifo */
uint16
hwspc_txfifo_shadow_resp_count(hwspc_dev_t *dev, int fifo_idx)
{
	hwspc_txfifo_t *txfifo;
	hwspc_txfifo_shadow64_t *shadow64;

	HWSPC_DEV_AUDIT(dev);
	HWSPC_ASSERT(fifo_idx < HWSPC_TX_FIFOS);

	// Setup locals
	txfifo = &dev->txfifo;
	shadow64 = (hwspc_txfifo_shadow64_t *)txfifo->txfifo_shadow;
	shadow64 += fifo_idx; // Move to specific index

	return shadow64->resp_mpdu_count;
}

void // Increase TxFIFO SPC_OUT response mpdu count
hwspc_txfifo_shadow_resp_count_inc(hwspc_dev_t *dev, uint32 fifo_idx, uint16 mpdu_count)
{
	hwspc_txfifo_t *txfifo;
	hwspc_txfifo_shadow64_t *shadow64;

	HWSPC_DEV_AUDIT(dev);
	HWSPC_ASSERT(fifo_idx < HWSPC_TX_FIFOS);

	// Setup locals
	txfifo = &dev->txfifo;
	shadow64 = (hwspc_txfifo_shadow64_t *)txfifo->txfifo_shadow;
	shadow64 += fifo_idx; // Move to specific index

	shadow64->resp_mpdu_count += mpdu_count;
}

int // HWSPC_CALLBACK_TXFIFO handler
hwspc_out_txfifo(void *ctx, hwspc_dev_t *dev,
	hwspc_message_t *rqst_msg, hwspc_message_t *resp_msg)
{
	hwspc_out_rqst_d11_txfifo_t *txfifo_rqst = (hwspc_out_rqst_d11_txfifo_t *)rqst_msg;
	hwspc_out_resp_d11_txfifo_t *txfifo_resp = (hwspc_out_resp_d11_txfifo_t *)resp_msg;

	if (rqst_msg->invalid != HWSPC_CMD_INVALID) {
		// Decrease the out tx rqst counter.
		HWSPC_COUNT_DEC(dev->spc.out_tx_rqst, 1);

		hwspc_txfifo_shadow_resp_count_inc(dev, txfifo_rqst->fifo_id,
			txfifo_rqst->pdu_count);
	} else {
		/* Expected only for a request cancelled by hwspc_txfifo_spc_rqst_invalidate()
		 * during reclaim, which already decremented out_tx_rqst. If this is seen
		 * without a reclaim, the request/response pairing is wrong and out_tx_rqst
		 * will leak, making hwspc_spc_out_wait_to_finish() time out.
		 */
		HWSPC_ERROR(("%s: wl%d invalid=0x%x, trans_id=%u rqst_msg %p resp_msg %p%s "
			"fifo_id %u pdu_count %u out_tx_rqst %d\n",
			HWSPC3b, dev->unit, rqst_msg->invalid, rqst_msg->trans_id,
			rqst_msg, resp_msg, (rqst_msg == resp_msg) ? " (RQST ALIASES RESP)" : "",
			txfifo_rqst->fifo_id, txfifo_rqst->pdu_count, dev->spc.out_tx_rqst));
	}

	if (txfifo_resp->txdma_desc_count != txfifo_rqst->sdu_count) {
#if defined(BCMDBG)
		if (!dev->spc.txdma_desc_cnt_mismatch) {
			HWSPC_ERROR(("%s: Mismatch count, rqst_msg->trans_id=%u "
				"resp_msg->trans_id=%u\n",
				HWSPC3b, rqst_msg->trans_id, resp_msg->trans_id));
			HWSPC_ERROR(("%s: txdma_desc_count=%u sdu_count=%u "
				"aqm_desc_count=%u pdu_count=%u\n", HWSPC3b,
				txfifo_resp->txdma_desc_count, txfifo_rqst->sdu_count,
				txfifo_resp->aqm_desc_count, txfifo_rqst->pdu_count));
			HWSPC_ERROR(("%s: rqst_msg=%p resp_msg=%p\n", HWSPC3b, rqst_msg, resp_msg));
			HWSPC_ERROR(("%s: txfifo_rqst->fifo_id=%u txfifo_resp->aqm_fifo_id=%u\n",
				HWSPC3b, txfifo_rqst->fifo_id, txfifo_resp->aqm_fifo_id));
			HWSPC_ERROR(("%s: txfifo_rqst->fifo_depth=%u "
				"txfifo_resp->aqm_fifo_depth=%u\n",
				HWSPC3b, txfifo_rqst->fifo_depth, txfifo_resp->aqm_fifo_depth));
			HWSPC_ERROR(("%s: txfifo_resp->aqm_fifo_lastdesc=%u\n",
				HWSPC3b, txfifo_resp->aqm_fifo_lastdesc));
			HWSPC_ERROR(("%s: txfifo_resp->txdma_fifo_lastdesc=%u\n",
				HWSPC3b, txfifo_resp->txdma_fifo_lastdesc));
			HWSPC_ERROR(("%s: txfifo_resp->aqm_fifo_base_paddr64=0x%08x,0x%08x\n",
				HWSPC3b, txfifo_resp->aqm_fifo_base_paddr64.hiaddr,
				txfifo_resp->aqm_fifo_base_paddr64.loaddr));
		}
#endif /* BCMDBG */
		dev->spc.txdma_desc_cnt_mismatch++;
	}

	return txfifo_resp->trans_id;
}

#if defined(HWSPC_SOUP_BUILD)
void // HWSPC SOUP notification to update Egress FIFO DMA indexes
hwspc_out_txfifo_notif(hwspc_dev_t *dev, hwspc_message_t *rqst_msg,
	uint32 pkt_fifo_wr_idx)
{
	hwspc_txfifo_t	* txfifo;
	hwspc_txfifo_fifoctx_t * fifoctx;
	hwspc_out_rqst_d11_txfifo_t * rqst_d11_txfifo;
	wlc_info_t	* wlc;
	hnddma_t	* di = NULL;
	uint32		fifo_idx;

	HWSPC_ASSERT(rqst_msg->trans_cmd == HWSPC_TRANS_CMD_TXFIFO);

	txfifo		= &dev->txfifo;
	wlc		= (wlc_info_t *)dev->wlc;
	rqst_d11_txfifo   = (hwspc_out_rqst_d11_txfifo_t *)rqst_msg;
	fifo_idx	= rqst_d11_txfifo->fifo_id;

	fifoctx		= (hwspc_txfifo_fifoctx_t *)
		HWSPC_TABLE_ADDR(hwspc_txfifo_fifoctx_t, txfifo->txfifo_addr, fifo_idx);

	di = WLC_HW_DI(wlc, fifo_idx);
	dma_txcommit_usr_bytes(di, fifoctx->pkt_fifo.last_ptr, FALSE);

	di = WLC_HW_AQM_DI(wlc, fifo_idx);
	dma_txcommit_usr_bytes(di, fifoctx->aqm_fifo.last_ptr, TRUE);

}
#endif /* HWSPC_SOUP_BUILD */

#if defined(BCMDBG) || defined(HWSPC_DUMP)

void // Dump HWSPC3b state
hwspc_txfifo_state(hwspc_dev_t *dev)
{
	hwspc_regs_t *regs;
	uint32 sts1, sts2, sts3;

	HWSPC_DEV_AUDIT(dev);
	regs = dev->txfifo.blk_regs;

	sts1 = HWSPC_RD_REG_NAME(dev, HWSPC3b, regs, txdma, txdma_sts1);
	sts2 = HWSPC_RD_REG_NAME(dev, HWSPC3b, regs, txdma, txdma_sts2);
	sts3 = HWSPC_RD_REG_NAME(dev, HWSPC3b, regs, txdma, txdma_sts3);
	HWSPC_PRINT("%s state sts<0x%08x. sts2<0x%08x> sts3<0x%08x>\n", HWSPC3b,
		sts1, sts2, sts3);

} // hwspc_txfifo_state

void
hwspc_txfifo_dump_fifoctx(struct hwspc_dev *dev, struct bcmstrbuf *b, uint32 fifo_idx)
{
	hwspc_txfifo_t *txfifo;
	uint32 *sys_mem;
	hwspc_mem_addr_t axi_mem_addr;
	hwspc_txfifo_fifoctx_t fifoctx;

	txfifo = &dev->txfifo;
	sys_mem = &fifoctx.u32[0];
	HWSPC_ASSERT(fifo_idx < HWSPC_TX_FIFOS);

	/* The AXI memory can only be accessed after module is enabled */
	if (dev->reinit || !dev->up) {
		return;
	}

	if (fifo_idx >= txfifo->fifo_total || !isset(txfifo->fifo_enab, fifo_idx)) {
		HWSPC_BPRINT(b, "Wrong argument fifo_idx<%u:%u>\n",
			fifo_idx, txfifo->fifo_total);
		return;
	}

	axi_mem_addr = HWSPC_TABLE_ADDR(hwspc_txfifo_fifoctx_t,
		txfifo->txfifo_addr, fifo_idx);

	if ((dev->bustype == PCI_BUS) &&
		((fifo_idx * sizeof(hwspc_txfifo_fifoctx_t)) >= PCIE_BAR_WINDOW_4K)) {
		HWSPC_BPRINT(b, "FIFO context address is beyond 4K boundary, fifo_idx<%u>\n",
			fifo_idx);
		return;
	}

	HWSPC_RD_MEM32(HWSPC3b, hwspc_txfifo_fifoctx_t,
		axi_mem_addr, sys_mem);
	HWSPC_BPRINT(b, "+ %2u fifoctx-tx  base<0x%08x,0x%08x> "
		"curr_ptr<0x%04x> last_ptr<0x%04x> attrib<%u> depth<%u>\n", fifo_idx,
		fifoctx.pkt_fifo.base.hiaddr, fifoctx.pkt_fifo.base.loaddr,
		fifoctx.pkt_fifo.curr_ptr, fifoctx.pkt_fifo.last_ptr,
		fifoctx.pkt_fifo.attrib, fifoctx.pkt_fifo.depth);
	HWSPC_BPRINT(b, "+ %2u fifoctx-aqm base<0x%08x,0x%08x> "
		"curr_ptr<0x%04x> last_ptr<0x%04x> attrib<%u> depth<%u>\n", fifo_idx,
		fifoctx.aqm_fifo.base.hiaddr, fifoctx.aqm_fifo.base.loaddr,
		fifoctx.aqm_fifo.curr_ptr, fifoctx.aqm_fifo.last_ptr,
		fifoctx.aqm_fifo.attrib, fifoctx.aqm_fifo.depth);
}

void
hwspc_txfifo_dump_shadow(struct hwspc_dev *dev, struct bcmstrbuf *b, uint32 fifo_idx)
{
	hwspc_txfifo_t *txfifo = &dev->txfifo;

	if (fifo_idx >= txfifo->fifo_total || !isset(txfifo->fifo_enab, fifo_idx)) {
		HWSPC_BPRINT(b, "Wrong argument fifo_idx<%u:%u>\n",
			fifo_idx, txfifo->fifo_total);
		return;
	}

#if (HWSPC_DEBUG_BUILD >= 1) && (defined(BCMDBG) || 0 || defined(HWSPC_DUMP))
	_hwspc_txfifo_dump_shadow64(txfifo, b, fifo_idx, FALSE);
#endif
}

void // HWSPC3b TxFifo: debug dump
hwspc_txfifo_dump(hwspc_txfifo_t *txfifo, struct bcmstrbuf *b,
	bool verbose, bool dump_regs, bool dump_txfifo_shadow,
	uint8 *fifo_bitmap)
{
	hwspc_dev_t *dev;

	HWSPC_BPRINT(b, "%s dump<%p>\n", HWSPC3b, txfifo);

	if (txfifo == (hwspc_txfifo_t*)NULL)
		return;

	dev = HWSPC_DEV(txfifo);

	HWSPC_BPRINT(b, "+ TxFIFO config<%u> total<%u>\n+ TxFIFO Enabled:\n",
		txfifo->fifo_config, txfifo->fifo_total);

#if defined(WLTEST) || defined(HWSPC_DUMP)
	if (dump_regs == TRUE)
		hwspc_txfifo_regs_dump(txfifo, b);
#endif

	if (verbose) {
		uint32 idx;
		uint32 *sys_mem;
		hwspc_mem_addr_t axi_mem_addr;
		hwspc_txfifo_fifoctx_t fifoctx;

		// dump txfifo/aqm context
		HWSPC_BPRINT(b, "+ TxFIFO and AQM Context total<%u>\n", txfifo->fifo_total);

		sys_mem = &fifoctx.u32[0];

		if (!fifo_bitmap) {
			goto dump_shadow;
		}

		for (idx = 0; idx < txfifo->fifo_total; idx++) {
			if (!isset(fifo_bitmap, idx))
				continue;
			if ((dev->bustype == PCI_BUS) &&
				((idx * sizeof(hwspc_txfifo_fifoctx_t)) >= PCIE_BAR_WINDOW_4K)) {
				HWSPC_BPRINT(b, "FIFO context address is beyond 4K boundary,"
					" fifo_idx<%u>\n", idx);
				break;
			}

			if (isset(txfifo->fifo_enab, idx)) {
				axi_mem_addr = HWSPC_TABLE_ADDR(hwspc_txfifo_fifoctx_t,
					txfifo->txfifo_addr, idx);
				HWSPC_RD_MEM32(HWSPC3b, hwspc_txfifo_fifoctx_t,
					axi_mem_addr, sys_mem);
				HWSPC_BPRINT(b, "+  TX%2u fifoctx base<0x%08x,0x%08x> "
					"curr_ptr<0x%04x> last_ptr<0x%04x> attrib<%u> depth<%u>\n",
					idx,
					fifoctx.pkt_fifo.base.hiaddr, fifoctx.pkt_fifo.base.loaddr,
					fifoctx.pkt_fifo.curr_ptr, fifoctx.pkt_fifo.last_ptr,
					fifoctx.pkt_fifo.attrib, fifoctx.pkt_fifo.depth);
				HWSPC_BPRINT(b, "+ AQM%2u fifoctx base<0x%08x,0x%08x> "
					"curr_ptr<0x%04x> last_ptr<0x%04x> attrib<%u> depth<%u>\n",
					idx,
					fifoctx.aqm_fifo.base.hiaddr, fifoctx.aqm_fifo.base.loaddr,
					fifoctx.aqm_fifo.curr_ptr, fifoctx.aqm_fifo.last_ptr,
					fifoctx.aqm_fifo.attrib, fifoctx.aqm_fifo.depth);
			}
		}

dump_shadow:
		ASSERT(fifo_bitmap);
#if (HWSPC_DEBUG_BUILD >= 1) && (defined(BCMDBG) || 0 || defined(HWSPC_DUMP))
		// dump shadow
		HWSPC_BPRINT(b, "+ Tx Shadow total<%u>\n", txfifo->fifo_total);
		for (idx = 0; idx < txfifo->fifo_total; idx++) {
			if (!fifo_bitmap || !isset(fifo_bitmap, idx))
				continue;

			if (isset(txfifo->fifo_enab, idx)) {
				_hwspc_txfifo_dump_shadow64(txfifo, b, idx, dump_txfifo_shadow);
			}
		}
#endif
	}
} // hwspc_txfifo_dump

#if defined(WLTEST) || defined(HWSPC_DUMP)

void // HWSPC3b TxFifo: dump block registers
hwspc_txfifo_regs_dump(hwspc_txfifo_t *txfifo, struct bcmstrbuf *b)
{
	hwspc_dev_t *dev;
	hwspc_regs_t *regs;

	if (txfifo == (hwspc_txfifo_t*)NULL)
		return;

	dev = HWSPC_DEV(txfifo);
	regs = txfifo->blk_regs;

	HWSPC_BPRINT(b, "%s registers[0x%p] offset[0x%04x]\n",
		HWSPC3b, &regs->txdma, (uint32)OFFSETOF(hwspc_regs_t, txdma));

	HWSPC_BPR_BLK_REG(b, regs, txdma, txdma_cfg1);
	HWSPC_BPR_BLK_REG(b, regs, txdma, txdma_cfg2);
	HWSPC_BPR_BLK_REG(b, regs, txdma, txdma_cfg3);
	HWSPC_BPR_BLK_REG(b, regs, txdma, dma_desc_template_txdma);
	HWSPC_BPR_BLK_REG(b, regs, txdma, txdma_sts1);
	HWSPC_BPR_BLK_REG(b, regs, txdma, txdma_sts2);
	HWSPC_BPR_BLK_REG(b, regs, txdma, txdma_sts3);

	HWSPC_BPR_BLK_REG(b, regs, txdma, txq_map_tbl_ctrl);
	HWSPC_BPR_BLK_REG(b, regs, txdma, txq_map_tbl_wdata);
	HWSPC_BPR_BLK_REG(b, regs, txdma, txq_map_tbl_rdata);
	HWSPC_BPR_BLK_REG(b, regs, txdma, txdma_mlo_cfg);
	HWSPC_BPR_BLK_REG(b, regs, txdma, txq_ld_fifo_dbg);

	HWSPC_BPR_BLK_REG(b, regs, txdma, fifo_index);
	HWSPC_BPR_BLK_REG(b, regs, txdma, fifo_base_addr_lo);
	HWSPC_BPR_BLK_REG(b, regs, txdma, fifo_base_addr_hi);
	HWSPC_BPR_BLK_REG(b, regs, txdma, fifo_wr_index);
	HWSPC_BPR_BLK_REG(b, regs, txdma, fifo_rd_index);
	HWSPC_BPR_BLK_REG(b, regs, txdma, fifo_depth);
	HWSPC_BPR_BLK_REG(b, regs, txdma, fifo_attrib);
	HWSPC_BPR_BLK_REG(b, regs, txdma, aqm_base_addr_lo);
	HWSPC_BPR_BLK_REG(b, regs, txdma, aqm_base_addr_hi);
	HWSPC_BPR_BLK_REG(b, regs, txdma, aqm_wr_index);
	HWSPC_BPR_BLK_REG(b, regs, txdma, aqm_rd_index);
	HWSPC_BPR_BLK_REG(b, regs, txdma, aqm_depth);
	HWSPC_BPR_BLK_REG(b, regs, txdma, aqm_attrib);

	/* Dump SPC registers */
	HWSPC_BPRINT(b, "+ SPC registers\n");
	HWSPC_BPR_BLK_REG(b, regs, spc, in_rqst.debug);
	HWSPC_BPR_BLK_REG(b, regs, spc, in_rqst_cfg);
	HWSPC_BPR_BLK_REG(b, regs, spc, in_resp.debug);
	if (HWSPCREV_GE(dev->corerev, 142)) {
		HWSPC_BPR_BLK_REG(b, regs, spc, in_dispatch_debug);
	}
	HWSPC_BPR_BLK_REG(b, regs, spc, out_rqst.debug);
	HWSPC_BPR_BLK_REG(b, regs, spc, out_rqst_cfg);
	HWSPC_BPR_BLK_REG(b, regs, spc, out_resp.debug);
} // hwspc_txfifo_regs_dump
#endif

#else /* BCMDBG || BCMDBG_DUMP || HWSPC_DUMP */

void // Dump HWSPC3b state for release driver
hwspc_txfifo_dump_ext(hwspc_txfifo_t *txfifo, struct bcmstrbuf *b)
{
	hwspc_dev_t *dev;
	hwspc_regs_t *regs;

	if (txfifo == (hwspc_txfifo_t*)NULL)
		return;

	dev = HWSPC_DEV(txfifo);
	regs = txfifo->blk_regs;

	HWSPC_BPRINT(b, "txdma debug register:\n");
	HWSPC_BPR_BLK_REG(b, regs, txdma, txdma_cfg1);
	HWSPC_BPR_BLK_REG(b, regs, txdma, txdma_cfg2);
	HWSPC_BPR_BLK_REG(b, regs, txdma, txdma_cfg3);
	HWSPC_BPR_BLK_REG(b, regs, txdma, dma_desc_template_txdma);
	HWSPC_BPR_BLK_REG(b, regs, txdma, txdma_sts1);
	HWSPC_BPR_BLK_REG(b, regs, txdma, txdma_sts2);
	HWSPC_BPR_BLK_REG(b, regs, txdma, txdma_sts3);

	// dump txfifo/aqm context
	HWSPC_BPRINT(b, "+ TxFIFO and AQM Context total<%u>\n", txfifo->fifo_total);
}

#endif
#endif /* HWSPC_TXFIFO_BUILD */

/*
 * -----------------------------------------------------------------------------
 * Section: WLAN Driver General Interface Functions
 * -----------------------------------------------------------------------------
 *
 * HWSPC D11 facing block can act as a WLC module, by registering the up, down,
 * and ioctl functions.
 *
 * Through the ioctl function and various iovars, we can configure or query the
 * HWSPC driver state through the wl command.
 *
 * The up/down functions can be invoked when a WL interface is being brought
 * up, down, or reinit'ed, such that the HWSPC driver state can get init'ed,
 * cleaned up, or reset accordingly.
 *
 * -----------------------------------------------------------------------------
 */

#if defined(HWSPC_RXPATH_BUILD)
void
hwspc_wl_reclaim_rx_packets(hwspc_dev_t *dev)
{
	wlc_info_t *wlc;

	// Setup locals
	wlc = dev->wlc;

	// Flush amsdu deagg, do PKTFREE
	wlc_amsdu_flush(wlc->ami, 0, TRUE);

	// Flush ampdu rx reordering queue to Host
	wlc_ampdu_rx_flush_all(wlc);
}
#endif /* HWSPC_RXPATH_BUILD */

// Sending HWSPC specific events to the WL driver
void
hwspc_wlc_mac_event(hwspc_dev_t *dev, uint reason)
{
	wlc_info_t *wlc = (wlc_info_t *)dev->wlc;
	wlc_mac_event(wlc, WLC_E_HWSPC_EVENT, NULL, WLC_E_STATUS_SUCCESS,
		reason, 0, 0, 0);
}

void
hwspc_caps(struct hwspc_dev *dev, struct bcmstrbuf *b)
{
	if (dev == HWSPC_DEV_NULL)
		return;

	HWSPC_BPRINT(b, "hwspc");
	HWSPC_RXPOST_EXPR(HWSPC_BPRINT(b, "-1a"));
	HWSPC_RXFILL_EXPR(HWSPC_BPRINT(b, "-1b"));
	HWSPC_RXCPLE_EXPR(HWSPC_BPRINT(b, "-2b"));
	HWSPC_TXPOST_EXPR(HWSPC_BPRINT(b, "-3a"));
	HWSPC_TXFIFO_EXPR(HWSPC_BPRINT(b, "-3b"));
	/* HWSPC_TXSTAT_EXPR is not supported in HWSPC */
	/* HWSPC_TXSTAT_EXPR(HWSPC_BPRINT(b, "-4a")); */
	HWSPC_TXCPLE_EXPR(HWSPC_BPRINT(b, "-4b"));
	HWSPC_BPRINT(b, " ");
}

// IOVAR table
enum {
	IOV_HWSPC_MSGLEVEL,
	IOV_HWSPC_PKTDUMP_LEVEL,
	IOV_HWSPC_DBG,
#if defined(WL_FWSPC)
	IOV_FWSPC_DBG,
#endif /* WL_FWSPC */
	IOV_HWSPC_RXPOST_RECLAIM_EN,
#ifdef HWSPC_AUDIT
	IOV_HWSPC_AUDIT_LEVEL,
#endif /* HWSPC_AUDIT */
#if defined(HWSPC_RXPATH_BUILD)
	IOV_HWSPC_RPHGET,
#if defined(BCM_WKB_LITE)
	IOV_HWSPC_RXPOST_DOORBELL,
#endif /* BCM_WKB_LITE */
#endif /* HWSPC_RXPATH_BUILD */
	IOV_HWSPC_LAST
};

static const bcm_iovar_t hwspc_iovars[] = {
	{"hwspc_msglevel", IOV_HWSPC_MSGLEVEL, (0), 0, IOVT_UINT32, 0},
	{"hwspc_pktdumplevel", IOV_HWSPC_PKTDUMP_LEVEL, (0), 0, IOVT_UINT32, 0},
	{"hwspc_dbg", IOV_HWSPC_DBG, (0), 0, IOVT_UINT32, 0},
#if defined(WL_FWSPC)
	{"fwspc_dbg", IOV_FWSPC_DBG, (0), 0, IOVT_UINT32, 0},
#endif /* WL_FWSPC */
	{"hwa_rxpost_reclaim_en", IOV_HWSPC_RXPOST_RECLAIM_EN, (0), 0, IOVT_BOOL, 0},
#ifdef HWSPC_AUDIT
	{"hwspc_audit_level", IOV_HWSPC_AUDIT_LEVEL, (0), 0, IOVT_UINT32, 0},
#endif /* HWSPC_AUDIT */
#if defined(HWSPC_RXPATH_BUILD)
	{"hwspc_rphget", IOV_HWSPC_RPHGET, (0), 0, IOVT_UINT32, 0},
#if defined(BCM_WKB_LITE)
	{"hwspc_rxpost_doorbell", IOV_HWSPC_RXPOST_DOORBELL, (0), 0, IOVT_UINT32, 0},
#endif /* BCM_WKB_LITE */
#endif /* HWSPC_RXPATH_BUILD */
	{NULL, 0, 0, 0, 0, 0}
};

static int hwspc_doiovar(void *ctx, uint32 actionid,
	void *p, uint plen, void *a, uint alen, uint vsize, struct wlc_if *wlcif);
static int hwspc_up(void *hdl);
static void hwspc_down(void *hdl);

int
hwspc_wlc_module_register(hwspc_dev_t *dev)
{
	wlc_info_t *wlc = (wlc_info_t *)dev->wlc;

	// register module
	if (wlc_module_register(wlc->pub, hwspc_iovars, "hwspc", dev,
		hwspc_doiovar, NULL, hwspc_up, hwspc_down) != BCME_OK) {
		HWSPC_ERROR(("%s HWSPC[%d] wlc_module_register() failed\n",
			HWSPC00, dev->unit));
		return BCME_ERROR;
	}

	return BCME_OK;
}

#if defined(HWSPC_RXPATH_BUILD)
// Send RPHGET requests for rph_alloc_count buffers
int
hwspc_rphget_req(hwspc_dev_t *dev, uint16 rph_alloc_count)
{
	hwspc_in_rqst_pktlist_alloc_t   rqst;
	int                             trans_id;
	int                             ret = BCME_OK;

	if (rph_alloc_count == 0) {
		HWSPC_ERROR(("[%s] RPHGET: invalid alloc_count<%u>\n",
			__FUNCTION__, rph_alloc_count));
		return BCME_BADARG;
	}

	/* Compose RPHGET SPC_IN request */
	bzero(&rqst, sizeof(rqst));
	rqst.trans_cmd          = HWSPC_TRANS_CMD_RPHGET;
	rqst.need_resp          = HWSPC_RESP_REQD;
	rqst.tagged             = HWSPC_CMD_NOT_TAGGED;
	rqst.assist_enables     = HWSPC_ASSIST_EN_PVMAP;
	rqst.rph_alloc_count    = rph_alloc_count;

	HWSPC_PRINT("[%s] Sending RPHGET rqst alloc_count<%u>\n",
		__FUNCTION__, rph_alloc_count);

	trans_id = hwspc_spc_request(dev, hwspc_in_rqst_ring, &rqst);
	if (trans_id == HWSPC_FAILURE) {
		HWSPC_ERROR(("[%s] RPHGET: hwspc_spc_request failed\n", __FUNCTION__));
		return BCME_ERROR;
	}

	HWSPC_PRINT("[%s] RPHGET test complete trans_id<%d>\n",
		__FUNCTION__, trans_id);

	return ret;
}   /* hwspc_rphget_req() */

// Send RPHPUT requests for rph_free_count buffers
int
hwspc_rphput_req(hwspc_dev_t *dev, void *head, void *tail, uint16 rph_free_count)
{
	hwspc_in_rqst_pktlist_free_t    rqst;
	int                             trans_id;
	int                             ret = BCME_OK;
	pv64_t				head_pv64, tail_pv64;

	/* Compose RPHGET SPC_IN request */
	bzero(&rqst, sizeof(rqst));
	rqst.trans_cmd          = HWSPC_TRANS_CMD_RPHPUT;
	rqst.need_resp          = HWSPC_RESP_NOT_REQD;
	rqst.tagged             = HWSPC_CMD_NOT_TAGGED;
	rqst.assist_enables     = HWSPC_ASSIST_EN_PVMAP;
	rqst.rph_free_count	= rph_free_count;

	hwspc_pktlist_pvmap_to_dev(dev, head);

	head_pv64.vu64 = (uint64)(uintptr)head;
	tail_pv64.vu64 = (uint64)(uintptr)tail;

	__hwspc_wkb_to_dev(dev, &head_pv64, (pv64_t *)&rqst.pktlist_head_paddr64);
	__hwspc_wkb_to_dev(dev, &tail_pv64, (pv64_t *)&rqst.pktlist_tail_paddr64);

#if defined(HWSPC_AUDIT)
	/* Audit HWSPC-compliant WKB list in HW-facing PVMAP state.
	 * Pass the same PA that was handed to HW (after hwspc_pktlist_pvmap_to_dev). */
	hwspc_audit_wkblist(dev,
		(pv64_t *)&rqst.pktlist_head_paddr64,
		(pv64_t *)&rqst.pktlist_tail_paddr64,
		1, 1, HWSPC_AUDIT_BLK_1AB,
		"Audit-RPHPUT", __FUNCTION__);
#endif /* HWSPC_AUDIT */

	HWSPC_PRINT("[%s] Sending RPHPUT rqst head <%p> tail <%p> count %d\n",
		__FUNCTION__, head, tail, rph_free_count);

	trans_id = hwspc_spc_request(dev, hwspc_out_rqst_ring, &rqst);
	if (trans_id == HWSPC_FAILURE) {
		HWSPC_ERROR(("[%s] RPHGET: hwspc_spc_request failed\n", __FUNCTION__));
		return BCME_ERROR;
	}

	HWSPC_PRINT("[%s] RPHGET test complete trans_id<%d>\n",
		__FUNCTION__, trans_id);

	return ret;
}   /* hwspc_rphput_req() */
#endif /* HWSPC_RXPATH_BUILD */

// HWSPC iovar handler
static int
hwspc_doiovar(void *ctx, uint32 actionid,
	void *p, uint plen, void *a, uint alen, uint vsize, struct wlc_if *wlcif)
{
	hwspc_dev_t *dev;
	wlc_info_t *wlc;

	int32 *ret_int_ptr;
	bool bool_val;
	int32 int_val = 0;
	int err = BCME_OK;

	ASSERT(ctx != NULL);
	dev = (hwspc_dev_t *)ctx;
	wlc = dev->wlc;

	BCM_REFERENCE(vsize);
	BCM_REFERENCE(alen);
	BCM_REFERENCE(wlcif);
	BCM_REFERENCE(ret_int_ptr);
	BCM_REFERENCE(bool_val);
	BCM_REFERENCE(wlc);

	/* convenience int ptr for 4-byte gets (requires int aligned arg) */
	ret_int_ptr = (int32 *)a;

	if (plen >= (int)sizeof(int_val))
		bcopy(p, &int_val, sizeof(int_val));

	bool_val = (int_val != 0) ? TRUE : FALSE;

	switch (actionid) {
	case IOV_GVAL(IOV_HWSPC_MSGLEVEL):
		*ret_int_ptr = hwspc_msg_level;
		break;
	case IOV_SVAL(IOV_HWSPC_MSGLEVEL):
		hwspc_msg_level = int_val;
		break;
	case IOV_GVAL(IOV_HWSPC_PKTDUMP_LEVEL):
		*ret_int_ptr = hwspc_pktdump_level;
		break;
	case IOV_SVAL(IOV_HWSPC_PKTDUMP_LEVEL):
		hwspc_pktdump_level = int_val;
		break;
	case IOV_GVAL(IOV_HWSPC_DBG):
		*ret_int_ptr = hwspc_dbg;
		break;
	case IOV_SVAL(IOV_HWSPC_DBG):
		hwspc_dbg = int_val;
		break;
#if defined(WL_FWSPC)
	case IOV_GVAL(IOV_FWSPC_DBG):
		*ret_int_ptr = fwspc_dbg;
		break;
	case IOV_SVAL(IOV_FWSPC_DBG):
		fwspc_dbg = int_val;
		break;
#endif /* WL_FWSPC */
	case IOV_GVAL(IOV_HWSPC_RXPOST_RECLAIM_EN):
		*ret_int_ptr = dev->need_rxpost_reclaim;
		break;
	case IOV_SVAL(IOV_HWSPC_RXPOST_RECLAIM_EN):
		dev->need_rxpost_reclaim = bool_val;
		break;
#ifdef HWSPC_AUDIT
	case IOV_GVAL(IOV_HWSPC_AUDIT_LEVEL):
		*ret_int_ptr = dev->audit_level;
		printf("HWSPC Audit Level Bits (current: 0x%x):\n", dev->audit_level);
		printf("  WKBLIST:           0x%x\n", HWSPC_AUDIT_WKBLIST);
		printf("  DBG_RXDATA:        0x%x\n", HWSPC_AUDIT_DBG_RXDATA);
		printf("  DBG_RXCPLE:        0x%x\n", HWSPC_AUDIT_DBG_RXCPLE);
		printf("  DBG_TXPOST:        0x%x\n", HWSPC_AUDIT_DBG_TXPOST);
		printf("  DBG_TXFIFO:        0x%x\n", HWSPC_AUDIT_DBG_TXFIFO);
		printf("  DBG_TXCPLE:        0x%x\n", HWSPC_AUDIT_DBG_TXCPLE);
		printf("  DBG_RXCPLE_NOCOMMIT: 0x%x\n", HWSPC_AUDIT_DBG_RXCPLE_NOCOMMIT);
		printf("  DBG_TXCPLE_NOCOMMIT: 0x%x\n", HWSPC_AUDIT_DBG_TXCPLE_NOCOMMIT);
		printf("  HWSPC_AUDIT_DBG_WKBLIST: 0x%x\n", HWSPC_AUDIT_DBG_WKBLIST);
		printf("  HWSPC_AUDIT_DBG_RPH: 0x%x\n", HWSPC_AUDIT_DBG_RPH);
		printf("  DBG_ALL:           0x%x\n", HWSPC_AUDIT_DBG_ALL);
		break;
	case IOV_SVAL(IOV_HWSPC_AUDIT_LEVEL):
		dev->audit_level = int_val;
		break;
#endif /* HWSPC_AUDIT */
#if defined(HWSPC_RXPATH_BUILD)
	case IOV_SVAL(IOV_HWSPC_RPHGET):
		err = hwspc_rphget_req(dev, (uint16)int_val);
		break;
#if defined(BCM_WKB_LITE)
	case IOV_GVAL(IOV_HWSPC_RXPOST_DOORBELL):
		if (HWSPCREV_GE(dev->corerev, 142) &&
			HWSPC_BLK_IS_PHYS(dev, HWSPC_RXPOST_ID)) {
			printf("wl%d RxPost Doorbell:0x%x\n",
				dev->unit, *((uint32*)dev->rxfill.rxpost_host_mem));
		} else {
			err = BCME_UNSUPPORTED;
		}
		break;
#endif /* BCM_WKB_LITE */
#endif /* HWSPC_RXPATH_BUILD */
	default:
		err = BCME_UNSUPPORTED;
		break;
	}

	if (!IOV_ISSET(actionid))
		return err;

	return err;
}

static int
hwspc_up(void *hdl)
{
	hwspc_dev_t *dev = (hwspc_dev_t *)hdl;

	HWSPC_ASSERT(dev != HWSPC_DEV_NULL);

	if (dev->reinit) {
		hwspc_reinit(dev);
	} else {
		/* Initialize HWSPC core */
		hwspc_init(dev);
#if defined(WL_MSGBUF)
		wl_msgbuf_rxpost_init(dev->wl);
#endif /* WL_MSGBUF */

		hwspc_enable(dev);

		dev->up = TRUE;
	}

#if defined(HWSPC_6721B0_WAR) && defined(BCMDBG)
	if (HWSPCREV_LT(dev->corerev, 139) && HWSPC_BLK_IS_PHYS(dev, HWSPC_TXFIFO_ID)) {
		int i;
		for (i = 0; i < 5; i++) {
			hwspc_txfifo_dump_fifoctx(dev, NULL, i);
		}
	}
#endif /* HWSPC_6721B0_WAR && BCMDBG */

	/* SOUP UP should be invoked after HWSPC and MSGBUF are initialized */
	SOUP_EXPR({
		soup_rc_t rc = soup_invoke(dev, SOUP_PORTID_UP, SOUP_PLANEID_SYSTEM);
		if (SOUP_RC_IS_KO(rc))
			return BCME_ERROR;
	})

	return BCME_OK;
}

void
hwspc_down_cleanup(struct hwspc_dev *dev)
{
	HWSPC_DEV_AUDIT(dev);

	/* wlc_bmac_down_finish->wlc_flushqueues's hwspc_txfifo_dma_reclaim/hwspc_rxpath_dma_reclaim
	 * can post new packets into the sublists. CPL is still enabled before hwspc_disable_cpl()
	 * The completions are flushed by wlc_flushqueues itself via hwspc_cple_flush.
	 */

	hwspc_disable_cpl(dev);

	hwspc_deinit_cpl(dev);

	/* SOUP DOWN should be invoked after updating module_enable register */
	SOUP_EXPR({
		soup_invoke(dev, SOUP_PORTID_DOWN, SOUP_PLANEID_SYSTEM);
	})
}

static void
hwspc_down(void *hdl)
{
	hwspc_dev_t *dev = (hwspc_dev_t *)hdl;

	HWSPC_DEV_AUDIT(dev);

	if (!dev->up)
		return;

	hwspc_disable(dev);
	/* cpleng/spc: hwspc_disable_cpl() and hwspc_deinit_cpl() in hwspc_down_cleanup()
	 * after WL flush/reclaim so completion workitems can be returned to the host.
	 */
	hwspc_deinit(dev);

	dev->up = FALSE;
}

#if defined(BCMDBG) || defined(HWSPC_DUMP)

#define HWSPC_DUMP_ARGV_MAX	64
#define HWSPC_DUMP_FIFO_MAX	256

static int
hwspc_dump_parse_args(wlc_info_t *wlc, char *args, uint32 *block_bitmap,
	bool *verbose, bool *dump_regs, bool *dump_txfifo_shadow, uint8 *fifo_bitmap,
	uint32 *rx_cores, bool *help)
{
	int i, err = BCME_OK;
	char *p, **argv = NULL;
	uint argc = 0;
	char opt, curr = '\0';
	uint32 val32;

	if (args == NULL || block_bitmap == NULL || verbose == NULL ||
		dump_regs == NULL || dump_txfifo_shadow == NULL) {
		err = BCME_BADARG;
		goto exit;
	}

	/* allocate argv */
	if ((argv = MALLOC(wlc->osh, sizeof(*argv) * HWSPC_DUMP_ARGV_MAX)) == NULL) {
		HWSPC_ERROR(("wl%d: %s: failed to allocate the argv buffer\n",
			wlc->pub->unit, __FUNCTION__));
		goto exit;
	}

	/* get each token */
	p = bcmstrtok(&args, " ", 0);
	while (p && argc < HWSPC_DUMP_ARGV_MAX-1) {
		argv[argc++] = p;
		p = bcmstrtok(&args, " ", 0);
	}
	argv[argc] = NULL;

	/* initial default */
	*block_bitmap = HWSPC_DUMP_ALL;
	*verbose = FALSE;
	*dump_regs = FALSE;
	*dump_txfifo_shadow = FALSE;
	*rx_cores = 1;
	*help = FALSE;

	/* parse argv */
	argc = 0;
	while ((p = argv[argc++])) {
		if (!strncmp(p, "-", 1)) {
			if (strlen(p) > 2) {
				err = BCME_BADARG;
				goto exit;
			}
			opt = p[1];

			switch (opt) {
				case 'b':
					curr = 'b';
					*block_bitmap = 0;
					break;
				case 'v':
					curr = 'v';
					*verbose = TRUE;
					break;
				case 'r':
					curr = 'r';
					*dump_regs = TRUE;
					break;
				case 's':
					curr = 's';
					*dump_txfifo_shadow = TRUE;
					break;
				case 'f':
					curr = 'f';
					for (i = 0; i < HWSPC_DUMP_FIFO_MAX; i++) {
						clrbit(fifo_bitmap, i);
					}
					break;
				case 'c':
					curr = 'c';
					*rx_cores = 0;
					break;
				case 'h':
					curr = 'h';
					*help = TRUE;
					break;
				default:
					err = BCME_BADARG;
					goto exit;
			}
		} else {
			switch (curr) {
				case 'b':
					if (!strcmp(p, "all")) {
						*block_bitmap = HWSPC_DUMP_ALL;
					} else if (!strcmp(p, "top")) {
						*block_bitmap |= HWSPC_DUMP_TOP;
					} else if (!strcmp(p, "cmn")) {
						*block_bitmap |= HWSPC_DUMP_CMN;
					} else if (!strcmp(p, "dma")) {
						*block_bitmap |= HWSPC_DUMP_DMA;
					} else if (!strcmp(p, "1a")) {
						*block_bitmap |= HWSPC_DUMP_1A;
					} else if (!strcmp(p, "1b")) {
						*block_bitmap |= HWSPC_DUMP_1B;
					} else if (!strcmp(p, "2a")) {
						*block_bitmap |= HWSPC_DUMP_2A;
					} else if (!strcmp(p, "2b")) {
						*block_bitmap |= HWSPC_DUMP_2B;
					} else if (!strcmp(p, "3a")) {
						*block_bitmap |= HWSPC_DUMP_3A;
					} else if (!strcmp(p, "3b")) {
						*block_bitmap |= HWSPC_DUMP_3B;
					} else if (!strcmp(p, "4b")) {
						*block_bitmap |= HWSPC_DUMP_4B;
					} else if (!strcmp(p, "spc")) {
						*block_bitmap |= HWSPC_DUMP_SPC;
					}
					break;
				case 'f':
					if (strcmp(p, "all") == 0) {
						for (i = 0; i < HWSPC_DUMP_FIFO_MAX; i++) {
							setbit(fifo_bitmap, i);
						}
					}
					else {
						val32 = (uint32)bcm_strtoul(p, NULL, 0);
						if (val32 < HWSPC_DUMP_FIFO_MAX) {
							setbit(fifo_bitmap, val32);
						}
					}
					break;
				case 'c':
					if (strcmp(p, "all") == 0) {
						for (i = 0; i < HWSPC_RX_CORES_MAX; i++) {
							setbit(rx_cores, i);
						}
					}
					else {
						val32 = (uint32)bcm_strtoul(p, NULL, 0);
						if (val32 < HWSPC_RX_CORES_MAX) {
							setbit(rx_cores, val32);
						}
					}
					break;
				default:
					err = BCME_BADARG;
					goto exit;
			}
		}
	}

exit:
	if (argv) {
		MFREE(wlc->osh, argv, sizeof(*argv) * HWSPC_DUMP_ARGV_MAX);
	}

	return err;
}

static int
_hwspc_dump(hwspc_dev_t *dev, char *dump_args, struct bcmstrbuf *b)
{
	int i, err = BCME_OK;
	uint32 block_bitmap = HWSPC_DUMP_ALL;
	bool verbose = FALSE;
	bool dump_regs = FALSE;
	bool dump_txfifo_shadow = FALSE;
	bool help = FALSE;
	uint8 fifo_bitmap[(HWSPC_DUMP_FIFO_MAX / NBBY) + 1] = { 0 };
	uint32 rx_cores = 1;

	/* Set default value for legacy dump */
	for (i = 0; i < HWSPC_DUMP_FIFO_MAX; i++) {
		setbit(fifo_bitmap, i);
	}

	/* Parse args if needed */
	if (dump_args) {
		err = hwspc_dump_parse_args(dev->wlc, dump_args, &block_bitmap,
			&verbose, &dump_regs, &dump_txfifo_shadow, fifo_bitmap,
			&rx_cores, &help);
		if (err != BCME_OK)
			return err;

		if (help) {
			char *help_str_wl = "Usage: wl dump hwspc [-b <blocks> "
				"-v -r -s -f <tx fifos> -c <rx cores> -h]\n";
			char *help_str_cmn =
				"       blocks: <top> <cmn> <dma> <1a> <1b> "
				"<2a> <2b> <3a> <3b> <4b> <spc>"
				"\n"
				"       v: verbose\n"
				"       r: dump registers\n"
				"       s: dump txfifo shadow\n"
				"       f: specific fifos\n"
				"	c: specific rx core\n";
			HWSPC_BPRINT(b, "%s%s", help_str_wl, help_str_cmn);
			return BCME_OK;
		}
	}

	hwspc_dump(dev, b, block_bitmap, verbose, dump_regs, dump_txfifo_shadow,
		fifo_bitmap, rx_cores);

	return BCME_OK;
}

/* wl dump hwspc [-b <blocks> -v -r -s -f <HWSPC fifos> -h] */
int
hwspc_wl_dump(void *ctx, struct bcmstrbuf *b)
{
	struct hwspc_dev *dev = ctx;
	wlc_info_t *wlc = (wlc_info_t *)dev->wlc;

	return _hwspc_dump(dev, wlc->dump_args, b);
}
#endif

void
hwspc_macdbg_dump(hwspc_dev_t *dev)
{
	wlc_info_t *wlc = (wlc_info_t *)dev->wlc;

	/* Dump registers to a file */
	wlc_macdbg_dump_misc(wlc, TRUE, NULL);
}
