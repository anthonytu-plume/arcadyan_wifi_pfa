/*
 * HWSPC library routines that are specific to BUS/D3 facing blocks.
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
#include <bcmendian.h>
#include <bcmstdlib_s.h>
#include <bcmmsgbuf.h>
#include <hwspc_lib.h>
#include <hwspc_audit.h>
// Bus layer header files
#include <bcmpcie.h>
#include <wl_linux.h>
#include <802.3.h>
#include <wlc.h>
#include <wlc_amsdu.h>
#include <d11_cfg.h>
#include <wlc_cfp.h>
#ifdef WLSPP
#include <wlc_spp.h>
#endif
#ifdef WLSQS
#include <wlc_sqs.h>
#endif
#ifdef WLTAF
#include <wlc_taf.h>
#endif

#if defined(WL_MSGBUF)
#include <wl_msgbuf_priv.h>
#include <wl_flowring.h>
#endif /* WL_MSGBUF */

#if defined(BCM_WL_NPO)
#include <npo_ipc.h>
#endif /* BCM_WL_NPO */
#if defined(HWSPC_SOUP_BUILD)
#include <hwspc_soup.h>
#endif /* HWSPC_SOUP_BUILD */
#if defined(WL_FWSPC)
/* Two reasons: the teardown flush fork in hwspc_rxcple_flush_rxcomplete() (the
 * accumulator is shared with FWSPC, so the owner has to do the flushing), and
 * hwspc_cple_fwspc_request() below, which submits SPC_OUT cple requests
 * through the NPO abstraction instead of hwspc_spc_request().
 */
#include <fwspc.h>
#include <wl_npo_ipc.h>
#endif /* WL_FWSPC */

#ifdef HWSPC_RXPATH_BUILD
/*
 * -----------------------------------------------------------------------------
 * Section: HWSPC1a RxPost Block
 * -----------------------------------------------------------------------------
 */

int // HWSPC1a: Allocate resources configuration for HWSPC1a block
hwspc_rxpost_preinit(hwspc_rxpost_t *rxpost)
{
	hwspc_dev_t *dev;

	// Audit pre-conditions
	dev = HWSPC_DEV(rxpost);

	// Setup locals

	rxpost->wi_size = sizeof(hwspc_rxpost_wi_t);
	rxpost->wi_addr_offset = 8;

	// Configure RxPost
	HWSPC_TRACE(("%s workitem size<%u>\n",
		HWSPC1a, rxpost->wi_size));

	// Initialize the RxPost memory AXI memory address
	rxpost->rxpost_addr = hwspc_axi_addr(dev, HWSPC_RXPOST_ID, HWSPC_AXI_RXPOST_MEMORY);

	return HWSPC_SUCCESS;

}

void // HWSPC1a: Free resources for HWSPC1a block
hwspc_rxpost_free(hwspc_rxpost_t *rxpost)
{
	/* Nothing to free with RxPost */
}

int // HWSPC1a initialization, supports only 1 core
hwspc_rxpost_init(hwspc_rxpost_t *rxpost)
{
	uint32 val32, core;
	hwspc_dev_t *dev;
	hwspc_regs_t *regs;
	//pcie_ipc_rings_t *pcie_ipc_rings;
	//pcie_ipc_ring_mem_t *pcie_ipc_ring_mem;
	hwspc_rx_regs_t *rx_regs;
	wl_msgbuf_ring_t *ring;
	wl_dma_buf_t *dma_buf;
	dmaaddr_t pa;
	uint32 alloc_rph_low_th;

	// Audit pre-conditions
	dev = HWSPC_DEV(rxpost);

	// Setup locals
	regs = dev->rxpath.blk_regs;

	ring = wl_msgbuf_cmnring_get(dev->wl, WL_MSGBUF_H2D_COMMON_RXPOST);

	// Configure Host2Dongle RxPost common ring in HWSPC1a
	HWSPC_ERROR(("%s H2D RxPost wi_size %u ring: id<%u> item_type<%u> "
		"max_items<%u> len_item<%u>\n",
		HWSPC1a, rxpost->wi_size, ring->ringid, ring->item_type,
		ring->max_items, ring->item_size));

	HWSPC_ASSERT(ring->item_size == rxpost->wi_size);
	dma_buf = &ring->dma_buf;

	// Configure H2D Rxpost ring base address in host memory
	val32 = PHYSADDRLO(dma_buf->pa);
	HWSPC_WR_REG_NAME(dev, HWSPC1a, regs, rx, rxpsrc_ring_addr_lo, val32);
	val32 = PHYSADDRHI(dma_buf->pa) | dev->pcie_dma_h32;
	HWSPC_WR_REG_NAME(dev, HWSPC1a, regs, rx, rxpsrc_ring_addr_hi, val32);

	/* The item_size/4 is dangerous, when I get CWI/ACWI, the item_size will
	 * be length of a _cwi32_t or _cwi64_t or _acwi32_t or _acwi64_t and no
	 * need for a /4
	 * NOTE: We do need a/4 because HWSPC_RX_RXPSRC_RING_CFG_ELSIZE is in 4 byte unit.
	 */
	val32 = (0U
		// | BCM_SBIT(HWSPC_RX_RXPSRC_RING_CFG_SEQNUMENABLE)
		// | BCM_SBIT(HWSPC_RX_RXPSRC_RING_CFG_SEQNUM_OR_POLARITY)
		// | BCM_SBIT(HWSPC_RX_RXPSRC_RING_CFG_SEQNUM_WIDTH)
		| BCM_SBIT(HWSPC_RX_RXPSRC_RING_CFG_UPDATE_RDIDX)
		| BCM_SBIT(HWSPC_RX_RXPSRC_RING_CFG_UPDATE_RDIDX_RD_AFTER_WR)
		// | BCM_SBIT(HWSPC_RX_RXPSRC_RING_CFG_TEMPLATE_NOTPCIE) always FALSE!
		| BCM_SBF(dev->host_coherency, HWSPC_RX_RXPSRC_RING_CFG_TEMPLATE_COHERENT)
		| BCM_SBF(0, HWSPC_RX_RXPSRC_RING_CFG_TEMPLATE_ADDREXT)
		| BCM_SBF(ring->item_size/4, HWSPC_RX_RXPSRC_RING_CFG_ELSIZE)
		| BCM_SBF(ring->max_items, HWSPC_RX_RXPSRC_RING_CFG_DEPTH)
		| 0U);
	HWSPC_WR_REG_NAME(dev, HWSPC1a, regs, rx, rxpsrc_ring_cfg, val32);

	val32 = (0U
		| BCM_SBF(HWSPC_RXPSRC_INTRAGGR_COUNT,
		        HWSPC_RX_RXPSRC_INTRAGGR_SEQNUM_CFG_AGGR_COUNT)
		// | BCM_SBF(0, HWSPC_RX_RXPSRC_INTRAGGR_SEQNUM_CFG_SEQNUM_MODULO_HI)
		| BCM_SBF(HWSPC_RXPSRC_INTRAGGR_TMOUT,
		        HWSPC_RX_RXPSRC_INTRAGGR_SEQNUM_CFG_AGGR_TIMER)
		| 0U);
	HWSPC_WR_REG_NAME(dev, HWSPC1a, regs, rx, rxpsrc_intraggr_seqnum_cfg, val32);

	// H2D RxPost Seqnum not supported
	val32 = (0U
		// | BCM_SBF(0, HWSPC_RX_RXPSRC_SEQNUM_CFG_START_SEQNUMPOL)
		// | BCM_SBF(0, HWSPC_RX_RXPSRC_SEQNUM_CFG_SEQNUM_POS)
		// | BCM_SBF(0, HWSPC_RX_RXPSRC_SEQNUM_CFG_SEQNUM_MODULO_LO
		| 0U);
	HWSPC_WR_REG_NAME(dev, HWSPC1a, regs, rx, rxpsrc_seqnum_cfg, val32);

	// Configure H2D RxPost Ring RD Index
	wl_msgbuf_dma_indx_buf_get(dev->wl, H2D_DMA_INDX_RD_UPD, WL_MSGBUF_H2D_COMMON_RXPOST, &pa);
	val32 = PHYSADDRLO(pa);
	HWSPC_WR_REG_NAME(dev, HWSPC1a, regs, rx, rxpsrc_rdindexupd_addr_lo, val32);
	val32 = PHYSADDRHI(pa) | dev->pcie_dma_h32;
	HWSPC_WR_REG_NAME(dev, HWSPC1a, regs, rx, rxpsrc_rdindexupd_addr_hi, val32);

	HWSPC_ERROR(("%s rxpost_data_buf_len<%u>\n", HWSPC1a, hwspc_rxpost_data_buf_len()));

	/* rxpdestfifo_max_items FW programmed max items that will fit in the
	 * hwspc internal rxpdest fifo. This should be programmed by FW based on
	 * the rxp memory size available (see capability) and the size of rxp
	 * workitem entry.
	 */
	val32 = HWSPC_RXPOST_LOCAL_MEM_SIZE / ring->item_size;

	/* In hwspc_rxpost_reclaim we use 8bits width rxpdestfifo_wrptr and rxpdestfifo_rdptr
	 * indices to reclaim RxPost localfifo so the rxpdestfifo_max_items cannot bigger
	 * then 256, otherwise RPH leakage will be happen during DPD.
	 */
	val32 = MIN(val32, 256);

	HWSPC_WR_REG_NAME(dev, HWSPC1a, regs, rx, rxp_localfifo_cfg_status, val32);

	/* When enable alloc_rph_wait, HWSPC1a will wait for resource and then
	 * generate the response.
	 * Disable this option to generate response immediately.
	 */
	val32 = HWSPC_RD_REG_NAME(dev, HWSPC1a, regs, rx, alloc_rph_cfg);
	val32 = BCM_CBIT(val32, HWSPC_RX_ALLOC_RPH_CFG_ALLOC_RPH_WAIT);

	alloc_rph_low_th = HWSPC_ALLOC_RPH_LOW_TH;

	/* Set alloc_rph_rsv_en (bit 29) as 1.
	 * Then alloc_rph will check if avail rph count is larger than
	 * rph_reserve before processing alloc_rph.
	 */
	val32 |= BCM_SBIT(HWSPC_RX_ALLOC_RPH_CFG_ALLOC_RPH_RSV_EN);
	val32 |= BCM_SBIT(HWSPC_RX_ALLOC_RPH_CFG_ALLOC_NBUFF_EN);
	val32 |= BCM_SBIT(HWSPC_RX_ALLOC_RPH_CFG_ALLOC_NBUFF_EN_HT);
	val32 |= BCM_SBIT(HWSPC_RX_ALLOC_RPH_CFG_ALLOC_P2V_EN_HT);
#ifdef HWSPC_MLO_BUILD
	/* alloc_rph_low_threshold was checked before requesting next RPH
	 * during alloc_rph processing. Set it as 4 (map) or 2 (aap) to
	 * avoid contention among alloc_rph and 1b.
	 */
	if (dev->mlo_role == MLC_ROLE_MAP) {
		alloc_rph_low_th = HWSPC_ALLOC_RPH_LOW_TH_MLO;
	}
#endif /* HWSPC_MLO_BUILD */
	val32 |= BCM_SBF(alloc_rph_low_th,
		HWSPC_RX_ALLOC_RPH_CFG_ALLOC_RPH_LOW_THRESHOLD);
	HWSPC_WR_REG_NAME(dev, HWSPC1a, regs, rx, alloc_rph_cfg, val32);

	if (dev->pvmap_enab) {
		val32 = (0U
			| BCM_SBIT(HWSPC_RX_PA2VA_CTRL_PA2VA_ASSIST_EN)
			//| BCM_SBIT(HWSPC_RX_PA2VA_CTRL_PA2VA_EN_WO_ASSIST)
			| 0U);
		HWSPC_WR_REG_NAME(dev, HWSPC1a, regs, rx, pa2va_ctrl, val32);
	}

	// Below register is configured per core for MLO
	FOREACH_ACTIVE_HWSPC_RX_CORE(dev, core) {
		uint8 d11b_axi = 0; // Use DDR
		uint8 int_d11b_wr = d11b_axi;
		rx_regs = HWSPC_DEV_RX_REGS(dev, core);

		// Configure the H2D Compact RxPost fields
		val32 = (0U
			| BCM_SBF(hwspc_rxpost_data_buf_len(),
				HWSPC_RX_RXPSRC_RING_OPT_RXP_DATA_BUF_LEN)
			| BCM_SBF(dev->wi_aggr_cnt/2,
				HWSPC_RX_RXPSRC_RING_OPT_PKTS_PER_AGGR)
			| BCM_SBF((dev->wi_aggr_cnt > 0),
				HWSPC_RX_RXPSRC_RING_OPT_RXP_AGGR_MODE)
			| 0U);

		// Setup Rx Block with RxLfrag databuffer offset in words and to
		// use ext/internal D11Bdest and default Rxblock to PAGER mode
		// If pp_alloc_freerph is set, the alloc_rph request may
		// be fulfilled by taking the rph from free_rph request.
		val32 |= BCM_SBIT(HWSPC_RX_RXPSRC_RING_OPT_PP_ALLOC_FREERPH)
			| BCM_SBF(int_d11b_wr,
				HWSPC_RX_RXPSRC_RING_OPT_PP_INT_D11B_WR);
		val32 |= BCM_SBF((WKB_CTXT_BYTES / 64),
			HWSPC_RX_RXPSRC_RING_OPT_PP_PAGE_SIZE);
		val32 |= BCM_SBF(d11b_axi, HWSPC_RX_RXPSRC_RING_OPT_PP_INT_D11B);

		HWSPC_WR_REG_ADDR(dev, HWSPC1b, &rx_regs->rxpsrc_ring_opt, val32);

		// Software may reserve RPH when HWSPC1a and HWSPC1b are built.
		// Rx pktfetch needs to use RPH.

		// Single RxPost serving both cores, presently.
		// HWSPC_RPH_RESERVE_COUNT can be 0 in PKTPGR mode.
		// RxFill(1b) only take RxPost workitem when RxPost available count
		// was larger than reserve_count.
		// When reserve_count was set to 255, RxFill(1b) stopped consuming RxPost workitem.
		// So it only consumed free_rph.
		val32 = HWSPC_RPH_RESERVE_COUNT(dev->corerev);
		HWSPC_WR_REG_ADDR(dev, HWSPC1b, &rx_regs->rph_reserve_cfg, val32);

		/* wkbuf_cfg */
		val32 = (0U
			| BCM_SBF((WKB_DB_CTXT_OFFSET / 4), HWSPC_RX_WKBUF_CFG_WK_OFFSET)
			| BCM_SBF(WKBUFF_PTR, HWSPC_RX_WKBUF_CFG_WK_NBUFF_TYPE)
			| BCM_SBF(WKB_DB_SPM, HWSPC_RX_WKBUF_CFG_WK_DB_POOL)
			| BCM_SBIT(HWSPC_RX_WKBUF_CFG_WK_MSDU_OVER_INS)
			| BCM_SBIT(HWSPC_RX_WKBUF_CFG_WK_FRAG_FLAG)
			| BCM_SBIT(HWSPC_RX_WKBUF_CFG_WK_PA2VA_EN_HT)
			| BCM_SBIT(HWSPC_RX_WKBUF_CFG_WK_NBUFF_EN_HT)
			| BCM_SBIT(HWSPC_RX_WKBUF_CFG_WK_NBUFF_EN_VA)
			| BCM_SBIT(HWSPC_RX_WKBUF_CFG_WK_NBUFF_EN)
			// | BCM_SBIT(HWSPC_RX_WKBUF_CFG_WK_LEN_EN)
			| BCM_SBIT(HWSPC_RX_WKBUF_CFG_WK_NBUFF_EN_HT_VA)
			| 0U);

		HWSPC_WR_REG_ADDR(dev, HWSPC1b, &rx_regs->wkbuf_cfg, val32);
	}

	/* Enable HWSPC RxFill interrupt handler */
	hwspc_intr_enable(dev->osh, HWSPC_COMMON_INTSTATUS_D11BDEST0_MASK);

#ifdef HWSPC_MLO_BUILD
	if (dev->mlo_enab) {
		hwspc_intr_enable(dev->osh, HWSPC_COMMON_INTSTATUS_D11BDEST1_MASK);
		hwspc_intr_enable(dev->osh, HWSPC_COMMON_INTSTATUS_D11BDEST2_MASK);
		hwspc_intr_enable(dev->osh, HWSPC_COMMON_INTSTATUS_D11BDEST3_MASK);
	}
#endif /* HWSPC_MLO_BUILD */

	return HWSPC_SUCCESS;
} // hwspc_rxpost_init

int // HWSPC1a deinitialization, supports only 1 core
hwspc_rxpost_deinit(hwspc_rxpost_t *rxpost)
{
	return HWSPC_SUCCESS;
}

static INLINE void
hwspc_rxpost_reclaim(hwspc_rxpost_t *rxpost, uint32 core)
{
	hwspc_dev_t *dev;
	hwspc_regs_t *regs;
	uint32 *mem;
	hwspc_mem_addr_t axi_mem_addr;
	uint32 val32, dest_space_avail, max_items;
	int32 wi_cnt;
	uint8 rdptr, wrptr;

	// Audit pre-conditions
	dev = HWSPC_DEV(rxpost);

	// Setup locals
	regs = dev->rxpath.blk_regs;

	// When reset hwspc 1a and 1b, driver also need to reclaim the workitems in
	// HWSPC internal memory.
	// Then return those data_buf_id to host memory.
	// The occupied space = rxpdestfifo_max_items - dest_space_avail_el.
	val32 = HWSPC_RD_REG_NAME(dev, HWSPC1a, regs, rx, rxpmgr_tfrstatus);
	dest_space_avail = BCM_GBF(val32, HWSPC_RX_RXPMGR_TFRSTATUS_DEST_SPACE_AVAIL_EL);

	val32 = HWSPC_RD_REG_NAME(dev, HWSPC1a, regs, rx, rxp_localfifo_cfg_status);
	max_items = BCM_GBF(val32,
		HWSPC_RX_RXP_LOCALFIFO_CFG_STATUS_RXPDESTFIFO_MAX_ITEMS);
	rdptr = BCM_GBF(val32,
		HWSPC_RX_RXP_LOCALFIFO_CFG_STATUS_RXPDESTFIFO_RDPTR);
	wrptr = BCM_GBF(val32,
		HWSPC_RX_RXP_LOCALFIFO_CFG_STATUS_RXPDESTFIFO_WRPTR);

	wi_cnt = max_items - dest_space_avail;

	HWSPC_ERROR(("%s wi_cnt<%u> in hwspc internal memory<RD:%u WR:%u>\n",
		HWSPC1a, wi_cnt, rdptr, wrptr));

	if (wi_cnt == 0)
		return;

	do {
		// Always assuming CWI64 format
		hwspc_rxpost_wi_t	rxpost_wi;
		hwspc_rxfill_rxfifo_t	rxfill_wi;

		mem = &rxpost_wi.u32[0];
		axi_mem_addr = HWSPC_TABLE_ADDR(hwspc_rxpost_wi_t,
			rxpost->rxpost_addr, rdptr);
		HWSPC_RD_MEM32(HWSPC1a, hwspc_rxpost_wi_t, axi_mem_addr, mem);

		ASSERT(rxpost_wi.data_buf_id);

		rxfill_wi.data_buf_paddr64 = rxpost_wi.data_buf_paddr64;
		rxfill_wi.host_pktid = rxpost_wi.data_buf_id;

		hwspc_rxpath_queue_rxcomplete_fast(dev, &rxfill_wi);

		rdptr = (rdptr + 1) % max_items;
		wi_cnt--;
	} while (rdptr != wrptr);

	if (wi_cnt) {
		HWSPC_ERROR(("%s wi_cnt<%u> remains!\n", HWSPC1a, wi_cnt));
	}

	hwspc_rxpath_xmit_rxcomplete_fast(dev);
}

uint16
hwspc_rxpost_data_buf_len(void)
{
	/* MPM/BPM payload is always aligned so no need to reserve
	 * alignment bytes (DHD_RX_PKT_ALIGN)
	 */
	return WKB_DB_PYLD_BYTES;
}

static void
hwspc_rxpost_flush_arbiter(hwspc_rxpost_t *rxpost, uint32 core)
{
	hwspc_dev_t *dev;
	hwspc_regs_t *regs;
	hwspc_rx_regs_t *rx_regs;
	uint32 loop_count;
	uint32 res_count;
	uint32 val32, rx0_en;

	// Audit pre-conditions
	dev = HWSPC_DEV(rxpost);

#if defined(HWSPC_SOUP_BUILD)
	if (HWSPC_RXPATH_IS_VIRT(dev)) {
		/* SOUP MODEL doesn't support flush arbiter and instead Model will
		 * always reclaim RxPost buffers (hwspc_rxpost_reclaim())
		 * and reset the RXP LOCALFIFO indices
		 */
		return;
	}
#endif /* HWSPC_SOUP_BUILD */

	// When need_rxpost_reclaim is TRUE, do flush arbiter.
	if (!dev->need_rxpost_reclaim) {
		return;
	}

	// Setup locals
	regs = dev->rxpath.blk_regs;
	rx_regs = HWSPC_DEV_RX_REGS(dev, core);

	/* Host RXP Ring --> 1A:RxPost localfifo --> 1:ARB --> 1B: D11B
	 * We can choose 0-3 RxCore to drain the localfifo+arbitor.
	 * localfifo and arbitor is single instance in 1A, not per Rx Core.
	 */

	// 1. Disable RxPost fetching from RxPost module in arbiter.
	val32 = BCM_SBIT(HWSPC_COMMON_RECYCLE_CTRL_RECYCLE_RXPOST_ARB_DIS);
	HWSPC_UPD_REG_ADDR(dev, HWSPC1a, &regs->common.recycle_ctrl, val32,
		HWSPC_COMMON_RECYCLE_CTRL_RECYCLE_RXPOST_ARB_DIS);

	// 2a. Set RECYCLE_STATUS/recycle_d0d1_core_dis to 0 to disable LD update to MAC.
	val32 = BCM_SBIT(HWSPC_RX_RECYCLE_STATUS_RECYCLE_D0D1_CORE_DIS);
	HWSPC_UPD_REG_ADDR(dev, HWSPC1a, &rx_regs->recycle_status, val32,
		HWSPC_RX_RECYCLE_STATUS_RECYCLE_D0D1_CORE_DIS);

	// 2b. Enable RxCore0 for Arbiter drain process if need.
	val32 = HWSPC_RD_REG_NAME(dev, HWSPC00, dev->regs, common, module_enable);
	rx0_en = BCM_GBIT(val32, HWSPC_COMMON_MODULE_ENABLE_BLOCKRXCORE0_ENABLE);
	if (!rx0_en) {
		// Enable RxCore0
		val32 |= BCM_SBIT(HWSPC_COMMON_MODULE_ENABLE_BLOCKRXCORE0_ENABLE);
		HWSPC_WR_REG_NAME(dev, HWSPC00, dev->regs, common, module_enable, val32);
#if defined(HWSPC_SOUP_BUILD)
		if (HWSPC_RXPATH_IS_VIRT(dev)) {
			uint32 offset = OFFSETOF(hwspc_regs_t, common.module_enable);
			soup_vreg_refresh(dev, offset);
		}
#endif /* HWSPC_SOUP_BUILD */
	}

	// 2c. Set RECYCLE_CFG/recycle_fill_core_drain to
	// pull out the RxPost workitem from local FIFO to D11B
	val32 = BCM_SBIT(HWSPC_RX_RECYCLE_CFG_RECYCLE_FILL_CORE_DRAIN);
	HWSPC_UPD_REG_ADDR(dev, HWSPC1a, &rx_regs->recycle_cfg, val32,
		HWSPC_RX_RECYCLE_CFG_RECYCLE_FILL_CORE_DRAIN);

	// 3. Check if Rx0/RXP_LOCALFIFO_CFG_STATUS/rxpdestfifo_notempty is 0.
	loop_count = 0;
	do {
		if (loop_count)
			OSL_DELAY(1);
		val32 = HWSPC_RD_REG_NAME(dev, HWSPC1a, regs, rx, rxpmgr_cfg);
		res_count = BCM_GBF(val32, HWSPC_RX_RXPMGR_CFG_RES_COUNT);
		HWSPC_INFO(("%s Polling res_count <0x%x:%u>\n", __FUNCTION__,
			val32, res_count));
	} while (res_count && ++loop_count != HWSPC_FSM_IDLE_POLLLOOP);

	if (loop_count == HWSPC_FSM_IDLE_POLLLOOP) {
		HWSPC_ERROR(("%s res_count is not 0 "
			" <0x%x:%u>\n", __FUNCTION__, val32, res_count));
	} else {
		HWSPC_INFO(("%s res_count is empty\n", __FUNCTION__));
	}

	// Wait for a while for Arbiter to drain the RPH to D11B
	// before we disable the RxCore0
	OSL_DELAY(HWSPC_RXFILL_FIFO_INTRAGGR_TMOUT * 2);

	// 4b. Clear  RECYCLE_CFG/recycle_fill_core_drain to 0.
	HWSPC_UPD_REG_ADDR(dev, HWSPC1x, &rx_regs->recycle_cfg, 0,
		HWSPC_RX_RECYCLE_CFG_RECYCLE_FILL_CORE_DRAIN);

	// 4b. Clear RECYCLE_STATUS/recycle_d0d1_core_dis to 0 to enable LD update.
	// Defer 4b to hwspc_rxpath_dma_reclaim otherwise RxCore0 cannot be idle.

	// 5. Disable RxCore0 if need
	if (!rx0_en) {
		uint32 idle, blocks;

		val32 = HWSPC_RD_REG_NAME(dev, HWSPC00, dev->regs, common, module_enable);
		blocks = HWSPC_COMMON_MODULE_ENABLE_BLOCKRXCORE0_ENABLE_MASK;
		val32 &= ~blocks;
		HWSPC_WR_REG_NAME(dev, HWSPC00, dev->regs, common, module_enable, val32);
#if defined(HWSPC_SOUP_BUILD)
		if (HWSPC_RXPATH_IS_VIRT(dev)) {
			uint32 offset = OFFSETOF(hwspc_regs_t, common.module_enable);
			soup_vreg_refresh(dev, offset);
		}
#endif /* HWSPC_SOUP_BUILD */

		loop_count = HWSPC_MODULE_IDLE_BURNLOOP;
		do { // Burnloop: allowing HWSPC1b to complete a previous RdIdx DMA
			val32 = HWSPC_RD_REG_NAME(dev, HWSPC00, regs, common, module_idle);
			idle = BCM_GBIT(val32, HWSPC_COMMON_MODULE_IDLE_BLOCKRXCORE0_IDLE);
		} while (!idle && --loop_count);

		if (!idle) {
			HWSPC_ERROR(("%s %s: Rx block idle<%u> loop<%u>\n",
				HWSPC1b, __FUNCTION__, idle, HWSPC_MODULE_IDLE_BURNLOOP));
		}
	}
}

uint16
hwspc_rxpost_localfifo_avail_rph(hwspc_dev_t *dev)
{
	uint32 val32;
	uint8 rdptr, wrptr, notempty;
	uint16 avail_rph, max_items;
	hwspc_regs_t *regs;

	regs = dev->rxpath.blk_regs;

	// The rxp_localfifo_cfg_status only existed in core 0
	val32 = HWSPC_RD_REG_ADDR(dev, HWSPC1a, &regs->rx.rxp_localfifo_cfg_status);
	max_items = BCM_GBF(val32,
		HWSPC_RX_RXP_LOCALFIFO_CFG_STATUS_RXPDESTFIFO_MAX_ITEMS);
	notempty = BCM_GBIT(val32,
		HWSPC_RX_RXP_LOCALFIFO_CFG_STATUS_RXPDESTFIFO_NOTEMPTY);
	rdptr = BCM_GBF(val32,
		HWSPC_RX_RXP_LOCALFIFO_CFG_STATUS_RXPDESTFIFO_RDPTR);
	wrptr = BCM_GBF(val32,
		HWSPC_RX_RXP_LOCALFIFO_CFG_STATUS_RXPDESTFIFO_WRPTR);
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

void // RxPost Write index update
hwspc_rxpost_wridx_update(hwspc_dev_t *dev)
{
	uint32 val32;

	/* Using RxPost ring 0 by default */

	/* Update write index for RxPost host ring */
	val32 = wl_msgbuf_dma_indx_get(dev->wl, H2D_DMA_INDX_WR_UPD, WL_MSGBUF_H2D_COMMON_RXPOST);
	HWSPC_WR_REG_NAME(dev, HWSPC00, dev->rxpath.blk_regs, common, rxpost_wridx_r0, val32);
}

#if defined(BCMDBG) || defined(HWSPC_DUMP)

void // Debug support for HWSPC1a RxPost block
hwspc_rxpost_dump(hwspc_rxpost_t *rxpost, struct bcmstrbuf *b, bool verbose)
{
	hwspc_dev_t *dev;

	HWSPC_BPRINT(b, "%s dump<%p>\n", HWSPC1a, rxpost);

	if (rxpost == (hwspc_rxpost_t*)NULL)
		return;

	HWSPC_BPRINT(b, "+ Config: CWI64 size<%u> "
		" addr offset<%u>\n",
		rxpost->wi_size,
		rxpost->wi_addr_offset);

	HWSPC_STATS_EXPR(HWSPC_BPRINT(b, "+ rph_alloc_cnt<%u> rph_fails_cnt<%u>\n",
			rxpost->rph_alloc_cnt, rxpost->rph_fails_cnt));

	dev = HWSPC_DEV(rxpost);
	if (verbose && HWSPCREV_GE(dev->corerev, 139)) {
		hwspc_regs_t *regs, *rx_regs;
		uint32 val32, dest_space_avail, max_items, dtsel, dtsel_save;
		uint8 rdptr, wrptr;
		uint32 idx, mem[HWSPC_RXPOST_WI_WORDS];
		hwspc_mem_addr_t axi_mem_addr;
		hwspc_rxpost_wi_t *wi = (hwspc_rxpost_wi_t*)mem;

		regs = dev->regs;
		rx_regs = dev->rxpath.blk_regs;

		val32 = HWSPC_RD_REG_NAME(dev, HWSPC1a, rx_regs, rx, rxpmgr_tfrstatus);
		dest_space_avail = BCM_GBF(val32, HWSPC_RX_RXPMGR_TFRSTATUS_DEST_SPACE_AVAIL_EL);

		val32 = HWSPC_RD_REG_NAME(dev, HWSPC1a, rx_regs, rx, rxp_localfifo_cfg_status);
		max_items = BCM_GBF(val32,
			HWSPC_RX_RXP_LOCALFIFO_CFG_STATUS_RXPDESTFIFO_MAX_ITEMS);
		rdptr = BCM_GBF(val32,
			HWSPC_RX_RXP_LOCALFIFO_CFG_STATUS_RXPDESTFIFO_RDPTR);
		wrptr = BCM_GBF(val32,
			HWSPC_RX_RXP_LOCALFIFO_CFG_STATUS_RXPDESTFIFO_WRPTR);

		HWSPC_BPRINT(b, "+ RxPost local mem<0x%08x> workitems<%u> max_items<%u> "
			"rdptr<%u> wrptr<%u> dest_space_avail<%u>\n",
			(uint32)rxpost->rxpost_addr, HWSPC_RXPOST_LOCAL_WORKITEMS,
			max_items, rdptr, wrptr, dest_space_avail);

		dtsel_save = HWSPC_RD_REG_NAME(dev, HWSPC00, regs, common, dmatxsel);
		dtsel = dtsel_save & ~BCM_SBIT(HWSPC_COMMON_DMATXSEL_FETCH_RXWI);
		HWSPC_WR_REG_NAME(dev, HWSPC00, regs, common, dmatxsel, dtsel);

		HWSPC_BPRINT(b, "+ RxPost WorkItems (fetch_rxwi_move_wdmatx parked,"
			" reading AXI mem to verify buffer is readable):\n");
		HWSPC_BPRINT(b, "+   idx  db_id       buf=[hi:lo]\n");

		for (idx = 0; idx < HWSPC_RXPOST_LOCAL_WORKITEMS; idx++) {
			axi_mem_addr = HWSPC_TABLE_ADDR(hwspc_rxpost_wi_t,
				rxpost->rxpost_addr, idx);
			HWSPC_RD_MEM32(HWSPC1a, hwspc_rxpost_wi_t, axi_mem_addr, mem);

			HWSPC_BPRINT(b, "+   %3u%s 0x%08x  [0x%08x:0x%08x]\n",
				idx, (idx == rdptr) ? "*" : (idx == wrptr) ? "^" : " ",
				wi->data_buf_id,
				wi->data_buf_paddr64.hi, wi->data_buf_paddr64.lo);
		}

		HWSPC_WR_REG_NAME(dev, HWSPC00, regs, common, dmatxsel, dtsel_save);
	}

} // hwspc_rxpost_dump

#endif

/* Per LDR pvmap callback for RPH processing */
static int
hwspc_rph_ldr_proc_cb(hwspc_dev_t *dev, void *pkt, void *arg)
{
	BCM_REFERENCE(arg);

	PKTSETLINK(pkt, NULL);

	/* Set MSGBUF flag so that PKTFREE callback invokes RxCPLE req */
	PKTSETMSGBUF(dev->osh, pkt);

#ifdef BCMQT
	/* TEST: Call RPHPUT with the same WKB */
	hwspc_rphput_req(dev, pkt, pkt, 1);
#else
	PKTFREE(dev->osh, pkt, FALSE);
#endif

	return BCME_OK;
} /* hwspc_rph_ldr_proc_cb */

/*
 * -----------------------------------------------------------------------------
 * Section: HWSPC1a RxPost RPHGET response handler
 *
 * hwspc_in_rphget() is the HWSPC_CALLBACK_RPHGET response handler invoked by
 * hwspc_resp_handler() when HWSPC returns a HWSPC_IN_RESP for a
 * HWSPC_TRANS_CMD_RPHGET (blk1a) request.
 *
 * HWSPC has consumed rqst->rph_alloc_count RxPost WIs, initialized one LDR-wkb
 * per WI (bzero + frag[0] + frag_db_id[0] = RPH info), linked them via
 * wkb::link, and returned the PktLIST <head, tail> physical addresses.
 *
 * This handler:
 *  1. Validates response fields against the original request.
 *  2. Converts PktLIST physical addresses to virtual (PVMAP P2V).
 *  3. Hands the PktLIST off to hwspc_rxfill_process() for RxFIFO programming.
 * -----------------------------------------------------------------------------
 */
int
hwspc_in_rphget(void *ctx, hwspc_dev_t *dev,
	hwspc_message_t *rqst_msg, hwspc_message_t *resp_msg)
{
	hwspc_in_rqst_pktlist_alloc_t *rqst = (hwspc_in_rqst_pktlist_alloc_t *)rqst_msg;
	hwspc_in_resp_pktlist_alloc_t *resp = (hwspc_in_resp_pktlist_alloc_t *)resp_msg;
	pv64_t pktlist_head, pktlist_tail;

	BCM_REFERENCE(ctx);

	HWSPC_ASSERT(dev->rxpath_enab);
	HWSPC_ASSERT(resp->trans_cmd == HWSPC_TRANS_CMD_RPHGET);
	HWSPC_ASSERT(resp->trans_cmd == rqst->trans_cmd);
	HWSPC_ASSERT(resp->trans_id  == rqst->trans_id);

	/* Trigger RxFILL */
	hwspc_rxfill_rqst(dev, RX_FIFOS_MAX);

	if (resp->rph_count == 0) {
		HWSPC_ERROR(("%s RPHGET: zero RPHs returned for alloc_count<%u>\n",
			HWSPC1a, rqst->rph_alloc_count));
		HWSPC_STATS_EXPR(dev->rxpost.rph_fails_cnt++);
		HWSPC_ASSERT(0);
		return HWSPC_FAILURE;
	}

	if (resp->rph_count != rqst->rph_alloc_count) {
		HWSPC_TRACE(("%s RPHGET: partial alloc resp<%u> rqst<%u>\n",
			HWSPC1a, resp->rph_count, rqst->rph_alloc_count));
	}

	HWSPC_STATS_EXPR(dev->rxpost.rph_alloc_cnt += resp->rph_count);

#if defined(HWSPC_AUDIT)
	/* Audit HWSPC-compliant WKB list in HW-facing PVMAP state.
	 * Pass the same PA from the response (before __pv64_pa2va + pvmap_to_cpu).
	 */
	hwspc_audit_wkblist(dev,
		(pv64_t *)&resp->pktlist_head_paddr64,
		(pv64_t *)&resp->pktlist_tail_paddr64,
		resp->rph_count, resp->rph_count,
		HWSPC_AUDIT_BLK_1AB, "Audit-RPH", __FUNCTION__);
#endif /* HWSPC_AUDIT */

	/* Convert head and tail to VA if its outside MPM window */
	__hwspc_wkb_to_cpu(dev, (pv64_t *)&resp->pktlist_head_paddr64,
			&pktlist_head);
	__hwspc_wkb_to_cpu(dev, (pv64_t *)&resp->pktlist_tail_paddr64,
			&pktlist_tail);

	HWSPC_ASSERT(pktlist_head.vptr != NULL);
	HWSPC_ASSERT(pktlist_tail.vptr != NULL);

	/*
	 * Production path: translate the PA list to VA and hand off to the
	 * RxFill layer for RxFIFO programming.  The RxFIFO core is encoded
	 * in rqst->trans_arg16 by the request issuer.
	 */
	HWSPC_ASSERT(HWSPC_PVMAP_CONFIGURED(dev));

	hwspc_pktlist_pvmap_to_cpu_ldr_proc(dev, pktlist_head.vptr,
		hwspc_rph_ldr_proc_cb, NULL, NULL);

	return resp->trans_id;
}   // hwspc_in_rphget()

/*
 * -----------------------------------------------------------------------------
 * Section: HWSPC1a RxPost + HWSPC1b RxFill + HWSPC2a RxPath Common functionality
 * -----------------------------------------------------------------------------
 */

void // HWSPC1x: Release resources used by RxPath HWSPC1x blocks 1a + 1b + 2a
BCMATTACHFN(hwspc_rxpath_detach)(hwspc_rxpath_t *rxpath) // rxpath may be NULL
{
	hwspc_dev_t *dev;

	HWSPC_FTRACE(HWSPC1x);

	dev = HWSPC_DEV(rxpath);
	BCM_REFERENCE(dev);

	HWSPC_ASSERT(dev->rxpath_enab);

	HWSPC_RXPOST_EXPR(hwspc_rxpost_free(&dev->rxpost));
	HWSPC_RXFILL_EXPR(hwspc_rxfill_free(&dev->rxfill));
	HWSPC_RXFILL_EXPR(hwspc_rxfill_detach(&dev->rxfill));
} // hwspc_rxpath_detach

hwspc_rxpath_t * // HWSPC1x: Allocate resources for RxPath HWSPC1x blocks 1a + 1b + 2a
BCMATTACHFN(hwspc_rxpath_attach)(hwspc_dev_t *dev)
{
	hwspc_rxpath_t *rxpath; // HWSPC1x state

	// Audit pre-conditions
	HWSPC_DEV_AUDIT(dev);

	// Select physical or virtual register base depending on config
	dev->rxpath.blk_regs = HWSPC_RXPATH_IS_VIRT(dev) ? dev->vregs : dev->regs;

	if (HWSPC_RXPATH_IS_VIRT(dev)) {
		dev->rx_vregs[0] = &dev->vregs->rx;
		HWSPC_MLO_EXPR({
			dev->rx_vregs[1] = &dev->vregs->rx_map;
			dev->rx_vregs[2] = &dev->vregs->rx_aap1;
			dev->rx_vregs[3] = &dev->vregs->rx_aap2;
		});
	}

	// Rxfill attach.
	HWSPC_RXFILL_EXPR(hwspc_rxfill_attach(dev));

	// Complete attaching HWSPC1x objects to master object
	rxpath = &dev->rxpath;

#if defined(HWSPC_SOUP_BUILD)
	if (HWSPC_RXPATH_IS_VIRT(dev)) {
		dev->need_rxpost_reclaim = TRUE;
	}
#endif /* HWSPC_SOUP_BUILD */

	return rxpath; // HWSPC1x object

} // hwspc_rxpath_attach

/* Handle MAC DMA reset */
/* Note: Same procedure for Rx core 0 and 1 which is communicating to local MAC */
int
hwspc_rxpath_dma_reset(struct hwspc_dev *dev)
{
	uint32 val32, idle, loop_count, blocks;
	hwspc_regs_t *regs;

	HWSPC_TRACE(("%s %s: Disable Rx block.\n", HWSPC1b, __FUNCTION__));

	// Setup locals
	regs = dev->rxpath.blk_regs;

	// Process all rxfifo responses before disable Rx block.
	hwspc_rxdata_wait_to_finish(dev);

	// Check Rx0/RXPMGR_CFG/res_count for fifo count in 1a-arbiter.
	// This operation could only be done when core is enabled.
	HWSPC_RXPOST_EXPR(hwspc_rxpost_flush_arbiter(&dev->rxpost, 0));

	// Disable Rx block
	val32 = HWSPC_RD_REG_NAME(dev, HWSPC00, dev->regs, common, module_enable);
	blocks = HWSPC_COMMON_MODULE_ENABLE_BLOCKRXCORE0_ENABLE_MASK;
	val32 &= ~blocks;
	HWSPC_WR_REG_NAME(dev, HWSPC00, dev->regs, common, module_enable, val32);

	loop_count = HWSPC_MODULE_IDLE_BURNLOOP;

	do { // Burnloop: allowing HWSPC1b to complete a previous RdIdx DMA
		val32 = HWSPC_RD_REG_NAME(dev, HWSPC00, regs, common, module_idle);
		idle = BCM_GBIT(val32, HWSPC_COMMON_MODULE_IDLE_BLOCKRXCORE0_IDLE);
	} while (!idle && --loop_count);

	if (!idle) {
		HWSPC_ERROR(("%s %s: Rx block idle %u val32 %x loop %u cnt %u\n", HWSPC1b,
			__FUNCTION__, idle, val32, HWSPC_MODULE_IDLE_BURNLOOP, loop_count));
	}

	return BCME_OK;
}

#ifdef HWSPC_MLO_BUILD
int
hwspc_rxpath_mlo_dma_reset(struct hwspc_dev *dev)
{
	uint32 val32, idle, state, empty, loop_count, blocks, core;
	hwspc_rx_regs_t *rx_regs;
	hwspc_regs_t *regs;

	if (dev->mlo_role != MLC_ROLE_MAP)  {
		return BCME_OK;
	}

	HWSPC_TRACE(("%s %s: Disable MLO Rx block.\n", HWSPC1b, __FUNCTION__));

	// Setup locals
	regs = dev->rxpath.blk_regs;

	// Process all rxfifo responses before disable Rx block.
	hwspc_rxdata_wait_to_finish(dev);

	// Disable MLO Rx block
	val32 = HWSPC_RD_REG_NAME(dev, HWSPC00, dev->regs, common, module_enable);
	// HWSPC_MLO_RX_CORE
	blocks = HWSPC_COMMON_MODULE_ENABLE_BLOCKRXCORE1_ENABLE_MASK
		| HWSPC_COMMON_MODULE_ENABLE_BLOCKRXCORE2_ENABLE_MASK
		| HWSPC_COMMON_MODULE_ENABLE_BLOCKRXCORE3_ENABLE_MASK;
	val32 &= ~blocks;
	HWSPC_WR_REG_NAME(dev, HWSPC00, dev->regs, common, module_enable, val32);

	loop_count = HWSPC_MODULE_IDLE_BURNLOOP;
	// Check MLO Rx block.
	blocks = (HWSPC_COMMON_MODULE_IDLE_BLOCKRXCORE1_IDLE_MASK
		| HWSPC_COMMON_MODULE_IDLE_BLOCKRXCORE2_IDLE_MASK
		| HWSPC_COMMON_MODULE_IDLE_BLOCKRXCORE3_IDLE_MASK
		| 0);

	do { // Burnloop: allowing HWSPC1b to complete a previous RdIdx DMA
		val32 = HWSPC_RD_REG_NAME(dev, HWSPC00, regs, common, module_idle);
		idle = ((val32 & blocks) == blocks);
	} while (!idle && --loop_count);

	if (!loop_count) {
		HWSPC_ERROR(("%s %s: Rx block idle<%u> loop<%u>\n", HWSPC1b, __FUNCTION__,
			idle, HWSPC_MODULE_IDLE_BURNLOOP));
	}

	// Check state of MLO RX core for AAP.
	FOREACH_ACTIVE_MLO_AAP_HWSPC_RX_CORE(dev, core) {
		rx_regs = HWSPC_DEV_RX_REGS(dev, core);

		/* Check Rx/MAC_COUNTER_R2M/mac_cnt_mlc_state is 0 (idle)
		 * Check COMMON/MLC_CTRL/r2m_framereq_state is 0 (idle)
		 */
		loop_count = HWSPC_MODULE_IDLE_BURNLOOP;
		do { // Burnloop: allowing MLC to complete index update
			OSL_DELAY(1);

			val32 = HWSPC_RD_REG_ADDR(dev, HWSPC00, &rx_regs->r2m_framereq_cnt);
			empty = BCM_GBF(val32, HWSPC_RX_R2M_FRAMEREQ_CNT_MAC_CNT_MLC_STATE);

			val32 = HWSPC_RD_REG_NAME(dev, HWSPC00, regs, common, mlc_ctrl);
			state = BCM_GBF(val32, HWSPC_COMMON_MLC_CTRL_R2M_FRAMEREQ_STATE);
		} while (empty && state && --loop_count);

		if (!loop_count) {
			HWSPC_ERROR(("%s %s: Rx%d mac_cnt_mlc_state <%u> and "
				"rx2MLC state <%u> is not idle\n",
				HWSPC1b, __FUNCTION__, core, empty, state));
		}
	}

	return BCME_OK;
}
#endif /* HWSPC_MLO_BUILD */

// Reclaim D11B dest ring for given HWSPC RX core
static void
hwspc_rxpath_core_reclaim(struct hwspc_dev *dev, uint32 core)
{
	uint32 val32;
	uint32 wr_idx, rd22_idx, wr_idx_dir;
	hwspc_rxfill_t *rxfill;
	hwspc_ring_t *ring;
	hwspc_regs_t *regs;
	hwspc_rx_regs_t *rx_regs;

	// Fetch all [dirty, clean] resources in D11B, for audit or SW recycle
	if (hwspc_rxfill_d11b_fetch_all(dev, core) == BCME_ERROR) {
		return;
	}

	// Setup locals
	rxfill = &dev->rxfill;
	regs = dev->rxpath.blk_regs;
	rx_regs = HWSPC_DEV_RX_REGS(dev, core);

	// Set restart_req in recycle_status true
	val32 = BCM_SBIT(HWSPC_RX_RECYCLE_STATUS_RESTART_REQ)
		| BCM_SBF(core, HWSPC_RX_RECYCLE_STATUS_RECYCLE_CORE_NO);
	HWSPC_WR_REG_NAME(dev, HWSPC1x, regs, rx, recycle_status, val32);

#if defined(HWSPC_SOUP_BUILD)
	if (HWSPC_BLK_IS_VIRT(dev, HWSPC_RXFILL_ID)) {
		soup_rpc_invoke(dev, SOUP_RPC_CMD_H2S_RXFILL_CORE_RESTART, &core);
	}
#endif /* HWSPC_SOUP_BUILD */

	// Read D11B ring RD, WR index and check the value after reset.
	val32 = HWSPC_RD_REG_ADDR(dev, HWSPC1b, &rx_regs->d11bdest_ring_wrindex);
	wr_idx = BCM_GBF(val32, HWSPC_RX_D11BDEST_RING_WRINDEX_WR_INDEX);
	val32 = HWSPC_RD_REG_ADDR(dev, HWSPC1b, &rx_regs->d11bdest_ring_rdindex);
	rd22_idx = BCM_GBF(val32, HWSPC_RX_D11BDEST_RING_RDINDEX_RD22_INDEX);
	val32 = HWSPC_RD_REG_ADDR(dev, HWSPC1b,
			&rx_regs->d11bdest_ring_wrindex_dir);
	wr_idx_dir = BCM_GBF(val32, HWSPC_RX_D11BDEST_RING_WRINDEX_DIR_WR_INDEX_DIRECT);

	if ((wr_idx != 0) || (rd22_idx != 0) || (wr_idx_dir != 0)) {
		HWSPC_PRINT("wl%d: %s: d11bdest_ring restart fail, "
			"wrindex<%d> ring_rdindex<%d> wrindex_dir<%d>\n",
			dev->unit, __FUNCTION__, wr_idx, rd22_idx, wr_idx_dir);
		ASSERT(0);
	}

	/* Sync up write_peeked index with HW read/write indices at the end of reclaim */
	ring = &rxfill->rxfifo_ring[core];
	HWSPC_RING_STATE(ring)->write = 0;
} /* hwspc_rxpath_core_reclaim() */

// Reclaim MAC Rx DMA posted buffer from non-MLO RxFIFOs and Shared RxPost rings
void
hwspc_rxpath_dma_reclaim(struct hwspc_dev *dev)
{
	uint32 val32;
	uint32 blocks;
	hwspc_regs_t *regs;

	// Setup locals
	regs = dev->rxpath.blk_regs;

	// 1. Sanity check that non-MLO Rx block must be disabled
	val32 = HWSPC_RD_REG_NAME(dev, HWSPC00, dev->regs, common, module_enable);
	blocks =  HWSPC_COMMON_MODULE_ENABLE_BLOCKRXCORE0_ENABLE_MASK;
	val32 &= blocks;
	HWSPC_ASSERT(val32 == 0);

	// 2. Invalid all RXDATA rqsts in hwspc_in_rqst_ring
	hwspc_rxdata_rqst_invalidate(dev, 0);

	// 3. Reclaim RX packets in resp ring since PhyRx Status reclaim is done
	hwspc_rxdata_wait_to_finish(dev);

	// 4. Reclaim posted packets
	hwspc_rxpath_core_reclaim(dev, 0);

	// 5. Flush all SW Rx packets.
	// in hwspc_rxfill_rxbuffer_reclaim for free dirty case.
	hwspc_wl_reclaim_rx_packets(dev);

	// 6. Reclaim RxPost ring
	HWSPC_INFO(("%s: dev->need_rxpost_reclaim <0x%d>\n", __FUNCTION__,
		dev->need_rxpost_reclaim));
	if (dev->need_rxpost_reclaim) {
		hwspc_rxpost_reclaim(&dev->rxpost, 0);

		// Enable RxPost fetching from RxPost module in arbiter.
		HWSPC_UPD_REG_ADDR(dev, HWSPC1x, &regs->common.recycle_ctrl, 0,
			HWSPC_COMMON_RECYCLE_CTRL_RECYCLE_RXPOST_ARB_DIS);
		// Clear RECYCLE_STATUS/recycle_d0d1_core_dis to 0 to enable LD update to MAC.
		HWSPC_UPD_REG_ADDR(dev, HWSPC1x, &regs->rx.recycle_status, 0,
			HWSPC_RX_RECYCLE_STATUS_RECYCLE_D0D1_CORE_DIS);

#if defined(HWSPC_SOUP_BUILD)
		if (HWSPC_RXPATH_IS_VIRT(dev)) {
			soup_rpc_invoke(dev, SOUP_RPC_CMD_H2S_RXFILL_RXPDEST_RESTART, NULL);
		} else
#endif /* HWSPC_SOUP_BUILD */
		{
			dev->need_rxpost_reclaim = FALSE;
		}
	}
} /* hwspc_rxpath_dma_reclaim() */

#if defined(HWSPC_MLO_BUILD)
void // Reclaim MAC Rx DMA posted buffers from MLO Core(s)
hwspc_rxpath_mlo_dma_reclaim(struct hwspc_dev *dev)
{
	uint32 val32;
	uint32 core;
	uint32 blocks;

	if (dev->mlo_role != MLC_ROLE_MAP)  {
		return;
	}

	// 1. Sanity check that MLO Rx blocks must be disabled
	val32 = HWSPC_RD_REG_NAME(dev, HWSPC00, dev->regs, common, module_enable);
	blocks = HWSPC_COMMON_MODULE_ENABLE_BLOCKRXCORE1_ENABLE_MASK
		| HWSPC_COMMON_MODULE_ENABLE_BLOCKRXCORE2_ENABLE_MASK
		| HWSPC_COMMON_MODULE_ENABLE_BLOCKRXCORE3_ENABLE_MASK;
	val32 &= blocks;
	HWSPC_ASSERT(val32 == 0);

	// 2. Invalid all RXDATA rqsts in hwspc_in_rqst_ring
	FOREACH_ACTIVE_MLO_AP_HWSPC_RX_CORE(dev, core) {
		hwspc_rxdata_rqst_invalidate(dev, core);
	}

	// 3. Reclaim RX packets in resp ring since PhyRx Status reclaim is done
	hwspc_rxdata_wait_to_finish(dev);

	// 4. Reclaim posted packets
	// HWSPC use recycle_status and recycle_cfg registers in core 0 to do HW recycle
	// for core 1 ~ core 4.
	FOREACH_ACTIVE_MLO_AP_HWSPC_RX_CORE(dev, core) {
		hwspc_rxpath_core_reclaim(dev, core);
	}

	// 5. Flush all SW Rx packets.
	hwspc_wl_reclaim_rx_packets(dev);
} /* hwspc_rxpath_mlo_dma_reclaim() */
#endif /* HWSPC_MLO_BUILD */

int // Add rxcple workitems to pciedev directly.
hwspc_rxpath_queue_rxcomplete_fast(hwspc_dev_t *dev, hwspc_rxfill_rxfifo_t *wi)
{
#ifdef HWSPC_RXCPLE_BUILD
	osl_pkt_ctx_t pkt_ctx;
	dmaaddr_t pa;
	uintptr paddr;
	void *pStart;
	void *pkt;

	PHYSADDRLOSET(pa, PHYSADDR64LO(wi->data_buf_paddr64));
	PHYSADDRHISET(pa, (PHYSADDR64HI(wi->data_buf_paddr64) & ~dev->pcie_dma_h32));

	PHYSADDRTOULONG(pa, paddr);

	pStart = PHYS_TO_VIRT((void *)paddr);

	/* Initialize the WKB context for a data buffer and recycle it through RxCpl ring
	 * NPO will use pktid to recycle the packet
	 */
	OSL_PKT_CTX_INIT(&pkt_ctx);
	pkt_ctx.pdata = BCM_PSTART_TO_PDATA(pStart);
	pkt_ctx.data = pkt_ctx.pdata;
	pkt_ctx.len = BCM_PKT_PYLD_BYTES;
	pkt_ctx.frag_db_id = wi->host_pktid;

	pkt = wl_attach_pnbuff(dev->wlc->wl, &pkt_ctx);

	return hwspc_rxcple_queue_rxcomplete_fast(dev, pkt);
#else /* ! HWSPC_RXCPLE_BUILD */
	ASSERT(0);
	return BCME_ERROR;
#endif /* ! HWSPC_RXCPLE_BUILD */

}

void // Xmit rxcple workitems from pciedev to host
hwspc_rxpath_xmit_rxcomplete_fast(hwspc_dev_t *dev)
{
#ifdef HWSPC_RXCPLE_BUILD
	hwspc_rxcple_pktlist_flush(dev);
#endif /* HWSPC_RXCPLE_BUILD */
}

int // Determine if any Rx path block HWSPC1a or HWSPC1b has an error
hwspc_rxpath_error(hwspc_dev_t *dev, uint32 core)
{
	uint32 val32;
	hwspc_rx_regs_t *rx_regs;

	HWSPC_ASSERT(core < HWSPC_RX_CORES_MAX);

	HWSPC_DEV_AUDIT(dev);
	rx_regs = HWSPC_DEV_RX_REGS(dev, core);

	val32 = HWSPC_RD_REG_ADDR(dev, HWSPC1x, &rx_regs->debug_errorstatus);
	if (val32) {
		HWSPC_TRACE(("%s errorstatus<0x%08x>\n", HWSPC1x, val32));
		return HWSPC_FAILURE;
	}

	val32 = HWSPC_RD_REG_ADDR(dev, HWSPC1x, &rx_regs->debug_status);
	if (val32) {
		HWSPC_TRACE(("%s error pktid<%u> pktaddr<%u>\n", HWSPC1x,
			BCM_GBIT(val32, HWSPC_RX_DEBUG_STATUS_PKTID_ERR),
			BCM_GBIT(val32, HWSPC_RX_DEBUG_STATUS_PKTADDR_ERR)));
		HWSPC_ERROR(("%s spc-in error rx2reg<0x%x> alloc<0x%x> pagein<0x%x>\n",
			HWSPC1x, (val32 & HWSPC_RX_DEBUG_STATUS_RX2REGS_ERRORS_MASK),
			(val32 & HWSPC_RX_DEBUG_STATUS_ALLOC_ERRORS_MASK),
			(val32 & HWSPC_RX_DEBUG_STATUS_PAGEIN_ERRORS_MASK)));
		return HWSPC_FAILURE;
	}
	val32 = HWSPC_RD_REG_ADDR(dev, HWSPC1x, &rx_regs->debug_errorslog);
	if (val32) {
		HWSPC_TRACE(("%s errorslog<0x%08x>\n", HWSPC1x, val32));
		return HWSPC_FAILURE;
	}

	return HWSPC_SUCCESS;
} // hwspc_rxpath_error

#define _HWSPC_PR_RX_REG(BUF, CORE, MEMBER) \
({ \
	hwspc_rx_regs_t *_rx_regs = HWSPC_DEV_RX_REGS(dev, CORE); \
	uint32 val32 = HWSPC_RD_REG(dev, &_rx_regs->MEMBER); \
	uintptr off = OFFSETOF(hwspc_rx_regs_t, MEMBER); \
	HWSPC_BPRINT(BUF, "\t0x%04x [0x%08x, %10u] %s\n", \
		 (int)off, val32, val32, #MEMBER); \
	val32; \
})
#define HWSPC_BPR_RX_REG(b, c, m)	_HWSPC_PR_RX_REG(b, c, m)

#define HWSPC_BPR_RING_REG(b, CORE, NAME) \
({ \
	HWSPC_BPR_RX_REG(b, CORE, NAME##_ring_addr_lo); \
	HWSPC_BPR_RX_REG(b, CORE, NAME##_ring_addr_hi); \
	HWSPC_BPR_RX_REG(b, CORE, NAME##_ring_wrindex); \
	HWSPC_BPR_RX_REG(b, CORE, NAME##_ring_rdindex); \
	HWSPC_BPR_RX_REG(b, CORE, NAME##_ring_cfg); \
	HWSPC_BPR_RX_REG(b, CORE, NAME##_intraggr_seqnum_cfg); \
})

#define HWSPC_BPR_FIFO_REG(b, CORE, NAME) \
({ \
	HWSPC_BPR_RING_REG(b, CORE, NAME); \
})

#if defined(BCMDBG) || defined(HWSPC_DUMP)

void // Dump software state for HWSPC1x blocks 1a + 1b
hwspc_rxpath_dump(hwspc_rxpath_t *rxpath, struct bcmstrbuf *b, bool verbose,
	bool dump_regs,	uint32 core)
{
	hwspc_dev_t *dev;

	if (rxpath == (hwspc_rxpath_t*)NULL)
		return;

	dev = HWSPC_DEV(rxpath);

	HWSPC_BPRINT(b, "%s dump<%p> rxpath_is_virt<%u>\n",
		HWSPC1x, rxpath, HWSPC_RXPATH_IS_VIRT(dev));

#if defined(WLTEST) || defined(HWSPC_DUMP)
	if (dump_regs)
		hwspc_rxpath_regs_dump(rxpath, b, core);
#endif
} // hwspc_rxpath_dump

#if defined(WLTEST) || defined(HWSPC_DUMP)
void // Dump HWSPC registers for HWSPC1x blocks 1a + 1b
hwspc_rxpath_regs_dump(hwspc_rxpath_t *rxpath, struct bcmstrbuf *b, uint32 core)
{
	hwspc_dev_t *dev;
	hwspc_rx_regs_t *rx_regs;

	dev = HWSPC_DEV(rxpath);

	// Check supported core number.
	ASSERT(core < HWSPC_RX_CORES_MAX);
	if (core >= HWSPC_RX_CORES_MAX) {
		return;
	}

	rx_regs = HWSPC_DEV_RX_REGS(dev, core);

	HWSPC_BPRINT(b, "%s core[%d] registers[%p] offset[0x%x]\n",
		HWSPC1x, core, rx_regs,
		(uint32)((uintptr)(rx_regs) - (uintptr)(dev->rxpath.blk_regs)));

	// HWSPC revision 138 support 4 RX core.
	// Core 0: non-MLO, Core 1: MLO MAP, Core 2~3: MLO AAP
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
	// 0x02c rxpsrc_ring_opt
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
		HWSPC_BPR_RING_REG(b, core, rxpsrc);
		HWSPC_BPR_RX_REG(b, core, rxpsrc_seqnum_cfg);
		HWSPC_BPR_RX_REG(b, core, rxpsrc_seqnum_status);
		HWSPC_BPR_RX_REG(b, core, rxpsrc_rdindexupd_addr_lo);
		HWSPC_BPR_RX_REG(b, core, rxpsrc_rdindexupd_addr_hi);
		HWSPC_BPR_RX_REG(b, core, rxpsrc_status);
	}
	HWSPC_BPR_RX_REG(b, core, rxpsrc_ring_opt);
	HWSPC_BPR_RX_REG(b, core, wkbuf_cfg);
	HWSPC_BPR_RX_REG(b, core, mac_counter_rpt);
	HWSPC_BPR_RX_REG(b, core, debug_in_cnt);
	HWSPC_BPR_RX_REG(b, core, debug_in_time);
	HWSPC_BPR_RX_REG(b, core, wkbuf_status);

	HWSPC_BPR_FIFO_REG(b, core, d0dest);
	HWSPC_BPR_RX_REG(b, core, d0dest_ring_r2m);

	if (HWSPCREV_GE(dev->corerev, 142)) {
		HWSPC_BPR_RX_REG(b, core, in_resp_cfg);
		HWSPC_BPR_RX_REG(b, core, in_pre_err1);
		HWSPC_BPR_RX_REG(b, core, in_pre_err_fix);
	}

	HWSPC_BPR_RX_REG(b, core, d0dest_status);
	HWSPC_BPR_FIFO_REG(b, core, d1dest);
	HWSPC_BPR_RX_REG(b, core, d11bread_status);
	HWSPC_BPR_RX_REG(b, core, d11bread_ring_rdindex);
	HWSPC_BPR_RX_REG(b, core, d11bread_localfifo_cfg_status);
	HWSPC_BPR_RX_REG(b, core, d1dest_status);
	HWSPC_BPR_RX_REG(b, core, d11breadmgr_tfrstatus);
	HWSPC_BPR_RING_REG(b, core, d11bdest);

	HWSPC_BPR_RX_REG(b, core, d11bdest_threshold_l1l0);
	HWSPC_BPR_RX_REG(b, core, d11bdest_threshold_l2);
	HWSPC_BPR_RX_REG(b, core, d11bdest_ring_wrindex_dir);
	HWSPC_BPR_RX_REG(b, core, spc_in_status);
	HWSPC_BPR_RX_REG(b, core, recycle_status);
	HWSPC_BPR_RX_REG(b, core, recycle_cfg);
	HWSPC_BPR_RX_REG(b, core, debug_d11bdest_err);
	HWSPC_BPR_RX_REG(b, core, debug_d11bdest_seq);
	HWSPC_BPR_RX_REG(b, core, debug_tail_err);
	HWSPC_BPR_RX_REG(b, core, debug_link_err);
	HWSPC_BPR_RX_REG(b, core, in_cfg);
	HWSPC_BPR_RX_REG(b, core, in_sub);

	if (core == 0) {
		HWSPC_BPR_RX_REG(b, core, rxpmgr_cfg);
		HWSPC_BPR_RX_REG(b, core, alloc_rph_cfg);
	}
	HWSPC_BPR_RX_REG(b, core, pa2va_ctrl);
	HWSPC_BPR_RX_REG(b, core, mac_counter_mpdu);
	HWSPC_BPR_RX_REG(b, core, in_th);
	if (core == 0) {
		HWSPC_BPR_RX_REG(b, core, rxpmgr_tfrstatus);
	}
	HWSPC_BPR_RX_REG(b, core, d0mgr_tfrstatus);
	HWSPC_BPR_RX_REG(b, core, d1mgr_tfrstatus);
	HWSPC_BPR_RX_REG(b, core, d11bmgr_tfrstatus);
	if (core == 0) {
		HWSPC_BPR_RX_REG(b, core, rxp_localfifo_cfg_status);
	}
	HWSPC_BPR_RX_REG(b, core, mac_counter_r2m);
	HWSPC_BPR_RX_REG(b, core, d0_localfifo_cfg_status);
	HWSPC_BPR_RX_REG(b, core, d1_localfifo_cfg_status);
	HWSPC_BPR_RX_REG(b, core, d11b_localfifo_cfg_status);
	HWSPC_BPR_RX_REG(b, core, mac_counter_ctrl);
	HWSPC_BPR_RX_REG(b, core, mac_counter_status);
	HWSPC_BPR_RX_REG(b, core, fw_alert_cfg);
	HWSPC_BPR_RX_REG(b, core, fw_rxcompensate);
	HWSPC_BPR_RX_REG(b, core, rxfill_ctrl0);
	HWSPC_BPR_RX_REG(b, core, rxfill_ctrl1);
	HWSPC_BPR_RX_REG(b, core, rxfill_compresslo);
	HWSPC_BPR_RX_REG(b, core, rxfill_compresshi);
	HWSPC_BPR_RX_REG(b, core, rxfill_desc0_templ_lo);
	HWSPC_BPR_RX_REG(b, core, rxfill_desc0_templ_hi);
	HWSPC_BPR_RX_REG(b, core, rxfill_desc1_templ_lo);
	HWSPC_BPR_RX_REG(b, core, rxfill_desc1_templ_hi);
	HWSPC_BPR_RX_REG(b, core, rxfill_status0);
	HWSPC_BPR_RX_REG(b, core, rph_reserve_cfg);
	//HWSPC_BPR_RX_REG(b, core, rph_sw_buffer_addr);
	HWSPC_BPR_RX_REG(b, core, rph_reserve_req);
	HWSPC_BPR_RX_REG(b, core, rph_reserve_resp);

	HWSPC_BPR_RX_REG(b, core, debug_intstatus);
	HWSPC_BPR_RX_REG(b, core, debug_errorstatus);
	HWSPC_BPR_RX_REG(b, core, debug_status);
	HWSPC_BPR_RX_REG(b, core, debug_errorslog);
	if (HWSPCREV_GE(dev->corerev, 139)) {
		HWSPC_BPR_RX_REG(b, core, in_pre_cfg);
	}
	HWSPC_BPR_RX_REG(b, core, mac_counter_ctrl1);
	HWSPC_BPR_RX_REG(b, core, mac_counter_status1);
	HWSPC_BPR_RX_REG(b, core, in_ext_cfg);
	HWSPC_BPR_RX_REG(b, core, in_sub_status);
	HWSPC_BPR_RX_REG(b, core, in_pre_status);
	HWSPC_BPR_RX_REG(b, core, in_alloc_status);
	HWSPC_BPR_RX_REG(b, core, r2m_fifoidx_cnt);
	HWSPC_BPR_RX_REG(b, core, r2m_framereq_cnt);
	HWSPC_BPR_RX_REG(b, core, recycle_status1);
	HWSPC_BPR_RX_REG(b, core, mac2rx_err_mpdu);

} // hwspc_rxpath_regs_dump

#endif

#else /* BCMDBG || BCMDBG_DUMP || HWSPC_DUMP */

void // Dump HWSPC RX state for release driver
hwspc_rxpath_dump_ext(hwspc_rxpath_t *rxpath, struct bcmstrbuf *b)
{
	hwspc_dev_t *dev;
	uint32 core;

	dev = HWSPC_DEV(rxpath);

	HWSPC_BPRINT(b, "rx debug register:\n");
	for (core = 0; core < HWSPC_RX_CORES_MAX; core++) {
		// HWSPC_BPR_RX_REG(b, core, pagein_status);
		if (core == 0) {
			HWSPC_BPR_RING_REG(b, core, rxpsrc);
			HWSPC_BPR_RX_REG(b, core, rxpmgr_tfrstatus);
			HWSPC_BPR_RX_REG(b, core, rxp_localfifo_cfg_status);
		}
		HWSPC_BPR_RX_REG(b, core, rxfill_status0);
		HWSPC_BPR_RX_REG(b, core, debug_errorstatus);
		//HWSPC_BPR_RX_REG(b, core, debug_hwspc2status);
		//HWSPC_BPR_RX_REG(b, core, debug_hwspc2errorstatus);
	}
}

#endif

#endif /* HWSPC_RXPATH_BUILD */

#ifdef HWSPC_TXPOST_BUILD
/*
 * -----------------------------------------------------------------------------
 * Section: HWSPC3a TxPost Block
 * -----------------------------------------------------------------------------
 */
int hwspc_txpost_sendup(void *context,
	hwspc_in_rqst_d3_txpost_t *rqst, hwspc_in_resp_d3_txpost_t *resp);

void // HWSPC3a: Cleanup/Free resources used by TxPost block
BCMATTACHFN(hwspc_txpost_detach)(hwspc_txpost_t *txpost)
{
	void *memory;
	uint32 mem_sz;
	hwspc_dev_t *dev;

	if (txpost == (hwspc_txpost_t *)NULL)
		return;

	// Audit pre-conditions
	dev = HWSPC_DEV(txpost);

	// HWSPC3a TxPost FlowRingConfig FRC: free memory
	if (txpost->frc_table != (hwspc_txpost_frc_t*)NULL) {
		memory = txpost->frc_table;
		mem_sz = HWSPC_TXPOST_FLOWRINGS_MAX * sizeof(hwspc_txpost_frc_t);
		HWSPC_TRACE(("%s frc_table -memory[%p:%u]\n", HWSPC3a, memory, mem_sz));
		MFREE(dev->osh, memory, mem_sz);
		txpost->frc_table = (hwspc_txpost_frc_t*)NULL;
	}

#ifdef HWSPC_TXPOST_PKTLIST_ACC
	// Free pre-allocated pool array
	if (txpost->pktlist_pool_array != NULL) {
		memory = txpost->pktlist_pool_array;
		mem_sz = sizeof(hwspc_txpost_pktlist_t) * HWSPC_TXPOST_PKTLIST_POOL_SIZE;
		HWSPC_TRACE(("%s pktlist_pool_array -memory[%p:%u]\n", HWSPC3a, memory, mem_sz));
		MFREE(dev->osh, memory, mem_sz);
		txpost->pktlist_pool_array = NULL;
	}
#endif /* HWSPC_TXPOST_PKTLIST_ACC */

}

hwspc_txpost_t * // HWSPC3a: Allocate resources for HWSPC3a txpost block
BCMATTACHFN(hwspc_txpost_attach)(hwspc_dev_t *dev)
{
	void *memory;
	uint32 mem_sz;
	hwspc_txpost_t *txpost;

	// Audit pre-conditions
	HWSPC_DEV_AUDIT(dev);

	// Setup locals
	txpost = &dev->txpost;

	// Verify HWSPC3a block's structures
	HWSPC_ASSERT(sizeof(hwspc_txpost_frc_t) == HWSPC_TXPOST_FRC_BYTES);

	// Allocate and initialize FRC table
	mem_sz = HWSPC_TXPOST_FLOWRINGS_MAX * sizeof(hwspc_txpost_frc_t);
	if ((memory = MALLOCZ(dev->osh, mem_sz)) == NULL) {
		HWSPC_ERROR(("%s frc table malloc size<%u> failure\n",
			HWSPC3a, mem_sz));
		HWSPC_ASSERT(memory != (void*)NULL);
		goto failure;
	}
	HWSPC_TRACE(("%s frc_table +memory[%p,%u]\n", HWSPC3a, memory, mem_sz));
	txpost->frc_table = (hwspc_txpost_frc_t*)memory;

	if (!HWSPC_BLK_IS_PHYS(dev, HWSPC_TXPOST_ID) &&
		!HWSPC_BLK_IS_VIRT(dev, HWSPC_TXPOST_ID)) {
		txpost->blk_regs = NULL;
	} else {
		txpost->blk_regs = HWSPC_DEV_BLK_REGS(dev, HWSPC_TXPOST_ID);
		HWSPC_ASSERT(txpost->blk_regs != NULL);
	}

#ifdef HWSPC_TXPOST_PKTLIST_ACC
	// Allocate pre-allocated pool array
	mem_sz = sizeof(hwspc_txpost_pktlist_t) * HWSPC_TXPOST_PKTLIST_POOL_SIZE;
	if ((memory = MALLOCZ(dev->osh, mem_sz)) == NULL) {
		HWSPC_ERROR(("%s pktlist_pool_array malloc size<%u> failure\n",
			HWSPC3a, mem_sz));
		HWSPC_ASSERT(memory != (void*)NULL);
		goto failure;
	}
	HWSPC_TRACE(("%s pktlist_pool_array +memory[%p,%u]\n", HWSPC3a, memory, mem_sz));
	txpost->pktlist_pool_array = (hwspc_txpost_pktlist_t *)memory;
#endif /* HWSPC_TXPOST_PKTLIST_ACC */

	return txpost;

failure:
	hwspc_txpost_detach(txpost);
	HWSPC_WARN(("%s attach failure\n", HWSPC3a));

	return (hwspc_txpost_t *)NULL;
}

int // HWSPC3a: Preinit TxPost block - configure registers before init
hwspc_txpost_preinit(hwspc_txpost_t *txpost)
{
	uint32 val32;
	hwspc_dev_t *dev;
	hwspc_regs_t *regs;

	// Audit pre-conditions
	dev = HWSPC_DEV(txpost);
	regs = txpost->blk_regs;
	if (regs == NULL) {
		return HWSPC_SUCCESS;
	}

	// Setup IPv4 and Ipv6 EtherType
	val32 = (0U
		| BCM_SBF(HTON16(HWSPC_TXPOST_ETHTYPE_IPV4),
			HWSPC_TXPOST_ASSIST_ETYPE_MATCH1_ETHERNETTYPE1)
		| BCM_SBF(HTON16(HWSPC_TXPOST_ETHTYPE_IPV6),
			HWSPC_TXPOST_ASSIST_ETPYE_MATCH1_ETHERNETTYPE2)
		| 0U);
	HWSPC_ASSERT(val32 == 0xdd860008);
	HWSPC_WR_REG_NAME(dev, HWSPC3a, regs, txpost, assist_etype_match1, val32);

	val32 = 0;
	HWSPC_WR_REG_NAME(dev, HWSPC3a, regs, txpost, pyld_min_len_reg, val32);

	return HWSPC_SUCCESS;
}

void // HWSPC3a: Init TxPost block AFTER DHD handshake pcie_ipc initialized.
hwspc_txpost_init(hwspc_txpost_t *txpost)
{
	uint32 val32;
	hwspc_dev_t *dev;
	hwspc_regs_t *regs;
	//pcie_ipc_rings_t *pcie_ipc_rings;

	// Audit pre-conditions
	dev = HWSPC_DEV(txpost);
	//HWSPC_ASSERT(dev->pcie_ipc_rings != (pcie_ipc_rings_t*)NULL);

	// Check initialization.
	if (dev->inited)
		return;

	// Setup locals
	regs = txpost->blk_regs;
	//pcie_ipc_rings = dev->pcie_ipc_rings;
	txpost->wi_size = HWSPC_TXPOST_WI_BYTES;

	HWSPC_TRACE(("%s init wi_size<%u>\n", HWSPC3a, txpost->wi_size));

	if (regs) {   // Update txpost_config::TxPostLocalMemDepth to be multiple of WI size
		uint32 num_wi; // number of work items
		uint32 local_mem_depth; // HWSPC3a local memory to save DMAed work items
		uint32 dma_max_th;

		// Read HW default value
		val32 = HWSPC_RD_REG_NAME(dev, HWSPC3a, regs, txpost, txpost_config);
		local_mem_depth =
			BCM_GBF(val32, HWSPC_TXPOST_TXPOST_CONFIG_TXPOSTLOCALMEMDEPTH);
		dma_max_th =
			BCM_GBF(val32, HWSPC_TXPOST_TXPOST_CONFIG_DMAMAXTH);
#if defined(HWSPC_6721B0_WAR)
		if (HWSPCREV_LT(dev->corerev, 139) &&
			HWSPC_BLK_IS_PHYS(dev, HWSPC_TXPOST_ID)) {
			dma_max_th = HWSPC_TXPOST_DMA_MAX_TH;
		}
#endif	/* HWSPC_6721B0_WAR */

		// HW default value is out of sync. 3A can support maximum to
		// 256 WI [24B, 3 64-bit words].
		if (local_mem_depth < HWSPC_TXPOST_LOCAL_MEM_DEPTH) {
			HWSPC_TRACE(("Adjust local_mem_depth <%u> to <%u>\n",
				local_mem_depth, HWSPC_TXPOST_LOCAL_MEM_DEPTH));
			local_mem_depth = HWSPC_TXPOST_LOCAL_MEM_DEPTH;
		}
		// 768 x 8 is a multiple of 256 hwspc_txpost_wi_t workitems
		num_wi = (local_mem_depth * HWSPC_TXPOST_MEM_ADDR_W)
			/ HWSPC_TXPOST_WI_BYTES;
		// NOTE: The # of WI in HWSPC local memory cannot > 256
		// Override the local_mem_depth to meet maximum 256 workitems.
		if (num_wi > HWSPC_TXPOST_LOCAL_WORKITEMS) {
			HWSPC_TRACE(("Adjust num_wi <%u> to <%u>\n",
				num_wi, HWSPC_TXPOST_LOCAL_WORKITEMS));
			num_wi = HWSPC_TXPOST_LOCAL_WORKITEMS;
		}

		local_mem_depth = (num_wi * HWSPC_TXPOST_WI_BYTES)
			/ HWSPC_TXPOST_MEM_ADDR_W;

		HWSPC_PRINT("%s(%d): HWSPC_TXPOST_WI_BYTES, num_wi<%u> local_mem_depth<%u>"
			" wi_size<%u> local_mem_depth 0x%x dma_max_th 0x%x\n",
			__FUNCTION__, __LINE__, num_wi, local_mem_depth,
			txpost->wi_size, local_mem_depth, dma_max_th);

		val32 = (0U
			| BCM_SBF(dma_max_th, HWSPC_TXPOST_TXPOST_CONFIG_DMAMAXTH)
			| BCM_SBF(local_mem_depth, HWSPC_TXPOST_TXPOST_CONFIG_TXPOSTLOCALMEMDEPTH)
			| 0U);

		if (HWSPCREV_GE(dev->corerev, 142)) {
			val32 |= BCM_SBIT(HWSPC_TXPOST_TXPOST_CONFIG_P2V);
		}

		HWSPC_WR_REG_NAME(dev, HWSPC3a, regs, txpost, txpost_config, val32);

		if (HWSPCREV_GE(dev->corerev, 142)) {
			val32 = HWSPC_RD_REG_NAME(dev, HWSPC3a, regs, txpost, txpost_config2);

			val32 |= (0U
				| BCM_SBF(2, HWSPC_TXPOST_TXPOST_CONFIG2_AGGR_WKB_COND)
				| 0U);
			HWSPC_WR_REG_NAME(dev, HWSPC3a, regs, txpost, txpost_config2, val32);
		}

		val32 = (0U
			| BCM_SBF(txpost->wi_size, HWSPC_TXPOST_TXPOST_WI_CTRL_WORKITEMSIZE)
			| 0U);
		HWSPC_WR_REG_NAME(dev, HWSPC3a, regs, txpost, txpost_wi_ctrl, val32);

		// Settings "NotPCIE, Coherent and AddrExt" for misc HW DMA transactions
		val32 = (0U
			// | BCM_SBIT(HWSPC_TXPOST_DMA_DESC_TEMPLATE_DMAPCIEDESCTEMPLATENOTPCIE)
			| BCM_SBF(dev->host_coherency,
				HWSPC_TXPOST_DMA_DESC_TEMPLATE_DMAPCIEDESCTEMPLATECOHERENT)
			| BCM_SBF(0, HWSPC_TXPOST_DMA_DESC_TEMPLATE_DMAPCIEDESCTEMPLATEADDREXT)
			// | BCM_SBIT(HWSPC_TXPOST_DMA_DESC_TEMPLATE_DMATXPKTDESCTEMPLATENOTPCIE)
			| BCM_SBF(dev->host_coherency,
				HWSPC_TXPOST_DMA_DESC_TEMPLATE_DMATXPKTDESCTEMPLATECOHERENT)
			| BCM_SBF(0, HWSPC_TXPOST_DMA_DESC_TEMPLATE_DMATXPKTDESCTEMPLATEADDREXT)
			| BCM_SBIT(HWSPC_TXPOST_DMA_DESC_TEMPLATE_DMATXPKTDESCTEMPLATEWC)
			| 0U);
		HWSPC_WR_REG_NAME(dev, HWSPC3a, regs, txpost, dma_desc_template, val32);
	}

	hwspc_txpost_frc_table_init(txpost);

#ifdef HWSPC_TXPOST_PKTLIST_ACC
	// Initialize pktlist list
	dll_init(&txpost->pktlist_list);
	// Initialize pktlist pool free list
	dll_init(&txpost->pktlist_pool);

	// Initialize each entry and add to free list
	{
		uint32 i;
		for (i = 0; i < HWSPC_TXPOST_PKTLIST_POOL_SIZE; i++) {
			dll_init(&txpost->pktlist_pool_array[i].node);
			dll_append(&txpost->pktlist_pool, &txpost->pktlist_pool_array[i].node);
		}
	}
#endif /* HWSPC_TXPOST_PKTLIST_ACC */

	txpost->assist_enables = HWSPC_ASSIST_EN_AGGR |
		(dev->pvmap_enab ? HWSPC_ASSIST_EN_PVMAP : 0) |
		(dev->d3_cpu_format_enab ? HWSPC_ASSIST_EN_CPU_FORMAT : 0);

	if (HWSPCREV_GE(dev->corerev, 142)) {
		txpost->assist_enables |= HWSPC_ASSIST_EN_ETYPE;
	}
}

void // HWSPC3a: Deinit TxPost block
hwspc_txpost_deinit(hwspc_txpost_t *txpost)
{
	hwspc_dev_t *dev;

	// Audit pre-conditions
	dev = HWSPC_DEV(txpost);

#ifdef HWSPC_TXPOST_PKTLIST_ACC
	HWSPC_ASSERT(dll_empty(&txpost->pktlist_list));
	// Clear lists (memory freed in detach)
	dll_init(&txpost->pktlist_list);
#else /* ! HWSPC_TXPOST_PKTLIST_ACC */
	HWSPC_ASSERT(txpost->pktlist_tail == NULL);
#endif /* ! HWSPC_TXPOST_PKTLIST_ACC */
}

int // PAGEIN TXPOST
hwspc_txpost_schedcmd_request(struct hwspc_dev *dev, uint32 flowring_id,
	uint16 rd_idx, uint32 transfer_count, uint8 sched_flags)
{
	uint8 trans;
	int trans_id = HWSPC_FAILURE;
	uint32 frc_id;
	hwspc_txpost_frc_t *frc;
	hwspc_txpost_t *txpost;
	hwspc_in_rqst_d3_txpost_t rqst = {0};

	// Setup locals
	txpost = &dev->txpost;

	HWSPC_ASSERT(transfer_count);

	// Construct rqst
	frc_id = HWSPC_TXPOST_FLOWRINGID_2_FRCID(flowring_id);
	frc = txpost->frc_table + frc_id;
	trans = HWSPC_TRANS_CMD_TXPOST;

	rqst.trans_cmd                  = trans;
	rqst.need_resp                  = HWSPC_RESP_REQD;
	rqst.tagged                     = HWSPC_CMD_NOT_TAGGED;
	rqst.trans_arg16                = sched_flags;      // sqs_client
	rqst.assist_enables             = txpost->assist_enables;
	rqst.pdu_bound                  = transfer_count;
	rqst.sdu_threshold              = transfer_count;
	rqst.max_pdu_length             = frc->max_pdu_length;
	rqst.max_sdu_num                = frc->max_sdu_num;
	rqst.ifid                       = frc->ifid;
	rqst.flow_id                    = frc->flow_id;
	rqst.fifo_id                    = frc->fifo_id;
	rqst.fifo_wi_index              = rd_idx;
	frc->fifo_wi_index              = rd_idx;
#if defined(HWSPC_6721B0_WAR)
	/* 4096 - 24x9 = 4096 - 216 = 3880 = 0xf28 */
	if (HWSPCREV_LT(dev->corerev, 139) && HWSPC_BLK_IS_PHYS(dev, HWSPC_TXPOST_ID) &&
		(((rd_idx * 24) & 0xfff) >= 0xf28)) {
		rqst.max_sdu_num = MIN(rqst.max_sdu_num, 7);
	}
#endif /* HWSPC_6721B0_WAR */
	rqst.fifo_depth                 = frc->fifo_depth;
	rqst.fifo_base_paddr64.loaddr   = frc->fifo_base_paddr64.loaddr;
	rqst.fifo_base_paddr64.hiaddr   = frc->fifo_base_paddr64.hiaddr;

	/* PDU should have minimum 1 MSDU */
	HWSPC_ASSERT(rqst.max_sdu_num && rqst.max_pdu_length);
	HWSPC_ASSERT(AMSDU_TX_ENAB(dev->wlc->pub) || (rqst.max_sdu_num == 1));

#if defined(HWSPC_AUDIT) && defined(BCMQT)
	{
		void *flowring = wl_msgbuf_flowrings_pool_fetch_inited(
			dev->wl, flowring_id);

		ASSERT(flowring);

		hwspc_audit_txpost_wi_dump(dev, WL_MSGBUF_DMABUF_VA(flowring),
				rd_idx, transfer_count, frc->fifo_depth, "TxPOST");
	}
#endif /* HWSPC_AUDIT && BCMQT */

	trans_id = hwspc_spc_request(dev, hwspc_in_rqst_ring, &rqst);
	if (trans_id == HWSPC_FAILURE) {
		HWSPC_TRACE(("%s schedcmd failure ring<%u> frc<%u> <rd<%u> count<%u> trans<%u>\n",
			HWSPC3a, flowring_id, frc_id, rd_idx, transfer_count, rqst.trans_cmd));
		goto done;
	}

	txpost->wi_count_tot            += transfer_count;

	HWSPC_SPC_DBG(HWSPC_DBG_3A, "  >>IN::RQST %s: pkts %3u "
		"flowing %3u frc %3u trans %3u "
		"==TXPOST-RQST(%d)==>\n\n", "TXPOST_WITEMS", transfer_count,
		flowring_id, rqst.fifo_id, rqst.trans_id, trans);

done:

	return trans_id;
}

/* Cancel queued SPC-IN TXPOST fetch requests for a specific TxFlowring.
 * Walks hwspc_in_rqst_ring, and filters on fifo_id.
 * Param: rqst->flow_id is the SCB flow_id, shared by all 8 TID TxFlowrings
 * of the same station (hwspc_txpost_frc_table_config() sets
 * frc->flow_id = scb_flowid) - not unique enough to identify a single
 * TxFlowring being deleted. rqst->fifo_id (== ring_id, per FRC table) is
 * unique per TxFlowring, so filter on that instead.
 */
void
hwspc_txpost_spc_rqst_invalidate(hwspc_dev_t *dev, uint16 ring_id)
{
	uint8 trans_cmd;
	uint16 depth;
	int wr_idx;
	int rd_idx;
	uint32 frc_id;
	uint16 fifo_id = 0;
	uint32 txpost_found = 0;
	uint32 txpost_invalidated = 0;
	bool invalidate_all = (ring_id == HWSPC_TXPOST_FLOWID_INVALID);
	hwspc_msg_ring_t ring;
	hwspc_ring_t *rqst_ring;
	hwspc_message_t *rqst_msg;

	HWSPC_ASSERT(dev != HWSPC_DEV_NULL);
	HWSPC_ASSERT(((1 << HWSPC_TRANS_CMD_TXPOST) & HWSPC_BLOCK_ID_ALL_MASK) != 0);

	if (ring_id != HWSPC_TXPOST_FLOWID_INVALID) {
		frc_id = HWSPC_TXPOST_FLOWRINGID_2_FRCID(ring_id);
		fifo_id = dev->txpost.frc_table[frc_id].fifo_id;
	}

	ring = hwspc_in_rqst_ring;

	rqst_ring = hwspc_spc_blk_ring_obj(dev, ring, HWSPC_TRANS_CMD_TXPOST, TRUE);

	// Is empty? hwspc_ring_is_cons_all will sync read.
	if (hwspc_ring_is_cons_all(dev, rqst_ring)) {
		HWSPC_TRACE(("%s %s: ring_id<%u> fifo_id<%u> spc-in req ring empty, "
			"nothing to invalidate\n",
			HWSPC3a, __FUNCTION__, ring_id, fifo_id));
		return;
	}

	// Stop req ring
	hwspc_spc_rqst_ring_stop(dev, rqst_ring->name, ring);

	// sync read again.
	hwspc_ring_prod_get(dev, rqst_ring);

	wr_idx = HWSPC_RING_STATE(rqst_ring)->write;
	// We should use read_hw instead of read for invalidations.
	rd_idx = rqst_ring->read_hw;
	depth = rqst_ring->depth;

	HWSPC_INFO(("Cancel TxPOST rqsts in \"%s\" ring for fifo_id %u\n",
		rqst_ring->name, fifo_id));

	while (rd_idx != wr_idx) {
		// Fetch req cmd
		rqst_msg = HWSPC_RING_ELEM(hwspc_message_t, rqst_ring, rd_idx);
		trans_cmd = rqst_msg->trans_cmd;

		if ((trans_cmd == HWSPC_TRANS_CMD_TXPOST) &&
				(rqst_msg->invalid != HWSPC_CMD_INVALID)) {

			hwspc_in_rqst_d3_txpost_t *rqst =
				(hwspc_in_rqst_d3_txpost_t *)rqst_msg;

			txpost_found++;

			if (invalidate_all || (rqst->fifo_id == fifo_id)) {
				HWSPC_INFO(("  Invalid + @ rd_idx<%d>\n", rd_idx));
				rqst_msg->invalid = HWSPC_CMD_INVALID;
				txpost_invalidated++;
			}
		}

		// Next.
		rd_idx = (rd_idx + 1) % depth;
	}

	hwspc_spc_rqst_ring_start(dev, rqst_ring->name, ring);

	if (txpost_invalidated > 0) {
		if (invalidate_all) {
			HWSPC_INFO(("Invalidated %u TxPOST requests across all flows\n",
				txpost_invalidated));
		} else {
			HWSPC_INFO(("Invalidated %u TxPOST requests for flow %u\n",
				txpost_invalidated, ring_id));
		}
	}

	HWSPC_TRACE(("%s %s: ring_id<%u> fifo_id<%u> spc-in req txpost "
		"found<%u> invalidated<%u>\n",
		HWSPC3a, __FUNCTION__, ring_id, fifo_id, txpost_found,
		txpost_invalidated));
}

/* Safely tear down a flow's outstanding SPC-IN TXPOST work before its
 * flowring resources are freed by the caller.
 *
 * 1. Disable TxPOST and wait for it to go idle, so no new/in-flight fetch
 *    for ANY flow can race the invalidate below.
 * 2. Invalidate this flow's own queued fetch requests so they are silently
 *    skipped (not processed) whenever the ring is next consumed.
 * 3. Drain whatever else is queued on resp ring
 * 4. Re-enable TxPOST for the remaining flows.
 */
void
hwspc_txpost_flowid_spc_cleanup(hwspc_dev_t *dev, uint16 ring_id)
{
	if (!HWSPC_BLK_IS_PHYS(dev, HWSPC_TXPOST_ID) &&
		!HWSPC_BLK_IS_VIRT(dev, HWSPC_TXPOST_ID)) {
		return;
	}

	hwspc_module_request(dev, HWSPC_MODULE_TXPOST, HWSPC_MODULE_ENABLE, FALSE);

	if (HWSPC_BLK_IS_PHYS(dev, HWSPC_TXPOST_ID)) {
		uint32 idle;
		uint32 loop_count;

		loop_count = HWSPC_MODULE_IDLE_BURNLOOP;
		do {
			idle = hwspc_module_request(dev, HWSPC_MODULE_TXPOST, HWSPC_MODULE_IDLE, 0);
		} while (!idle && --loop_count);

		if (!loop_count) {
			HWSPC_ERROR(("%s %s: TxPOST not idle after disable, ring_id<%u>\n",
				HWSPC3a, __FUNCTION__, ring_id));
		}
	}

	hwspc_txpost_spc_rqst_invalidate(dev, ring_id);

	/* Wait for hwspc_in_resp_ring unwind */
	hwspc_spc_in_resp_wait_to_finish(dev);

	hwspc_module_request(dev, HWSPC_MODULE_TXPOST, HWSPC_MODULE_ENABLE, TRUE);
}

//static void
//hwspc_txpost_wi_dump(hwspc_dev_t *dev, void *txlbuf, bool stop) {}

// Free the pktlist
static int
hwspc_txpost_pktlist_free(hwspc_dev_t *dev, void *pktlist_head)
{
	void *pkt, *ldr_next;
	int pdu_count = 0;

	// Free the pktlist
	pkt = pktlist_head;
	while (pkt) {
		ldr_next = PKTLINK(pkt);
		PKTSETLINK(pkt, NULL);
		PKTFREE(dev->osh, pkt, TRUE);
		pkt = ldr_next;
		pdu_count++;
	}

	return pdu_count;
}

/* Recycle a PDU pktlist directly to the NP via TxCple, instead of
 * PKTFREE(). Caller must ensure the pktlist is destined for the NP.
 */
static int
hwspc_txpost_pktlist_txcple_recycle(hwspc_dev_t *dev, hwspc_in_rqst_d3_txpost_t *rqst,
	void *pktlist_head)
{
	void *ldr, *ldr_next, *fte;
	int pdu_count = 0;

	ldr = pktlist_head;
	while (ldr) {
		ldr_next = PKTLINK(ldr);
		PKTSETLINK(ldr, NULL);

		// TxCple reads flow_ring_id from PKTFLOWID() per fragment
		for (fte = ldr; fte != NULL; fte = PKTNEXT(dev->osh, fte)) {
			PKTSETFLOWID(fte, rqst->fifo_id);
		}

		hwspc_txcple_pkt_add(dev, ldr);

		ldr = ldr_next;
		pdu_count++;
	}

	return pdu_count;
}

void
hwspc_txpost_in_rsp(hwspc_dev_t *dev, hwspc_in_rqst_d3_txpost_t *rqst,
	hwspc_in_resp_d3_txpost_t *resp,
	void *pktlist_head, void *pktlist_tail)
{
	hwspc_txpost_t *txpost; // SW txpost state
#ifdef HWSPC_TXPOST_PKTLIST_ACC
	hwspc_txpost_pktlist_t *pktlist_entry = NULL;
#endif /* HWSPC_TXPOST_PKTLIST_ACC */
	int pdu_count;

	// Audit pre-conditions
	HWSPC_DEV_AUDIT(dev);

	// Setup locals
	txpost = &dev->txpost;

	// Check the reason_code
	if (resp->reason_code & HWSPC_ASSIST_RC_ERR) {
		// Error handling
		HWSPC_ERROR(("%s: txpost resp error, reason_code<0x%x>, pdu_count<%u>\n",
			__FUNCTION__, resp->reason_code, resp->pdu_count));

		/* Reclaim the flow ring WI slots for this transaction, same as
		 * the success path does.
		 */
		txpost->wi_count_tot -= resp->sdu_count;
		wl_msgbuf_flowring_update_rdptr((wl_info_t *)dev->wl, rqst->fifo_id,
			resp->sdu_count);

		if (resp->pdu_count != 0) {
			/* Recycle the pktlist to the NP instead of freeing it */
			pdu_count = hwspc_txpost_pktlist_txcple_recycle(dev, rqst, pktlist_head);
			HWSPC_ASSERT(pdu_count == resp->pdu_count);
		}
		return;
	}

	if (resp->pdu_count == 0) {
		HWSPC_ERROR(("%s: pdu_count is 0\n", __FUNCTION__));
		return;
	}

	// Sanity check
	HWSPC_ASSERT(PKTLINK(pktlist_tail) == NULL);

	txpost->wi_count_tot -= resp->sdu_count;

#ifdef HWSPC_TXPOST_PKTLIST_ACC
	if (dll_empty(&txpost->pktlist_list)) {
		/* Create new entry and store trans_id for auditing */
		txpost->trans_id = resp->trans_id;
	} else {
		/* Audit: verify transaction ID matches */
		HWSPC_ASSERT(txpost->trans_id == resp->trans_id);
	}

	// Get pktlist entry from pre-allocated pool
	HWSPC_ASSERT(!dll_empty(&txpost->pktlist_pool));
	pktlist_entry = (hwspc_txpost_pktlist_t *)dll_head_p(&txpost->pktlist_pool);
	dll_delete(&pktlist_entry->node);
	// Initialize entry
	pktlist_entry->head = pktlist_head;
	pktlist_entry->tail = pktlist_tail;
	pktlist_entry->pdu_count = resp->pdu_count;
	pktlist_entry->sdu_count = resp->sdu_count;
	dll_append(&txpost->pktlist_list, &pktlist_entry->node);
#else /* ! HWSPC_TXPOST_PKTLIST_ACC */
	/* Store pktlist from response in txpost structure */
	HWSPC_ASSERT(txpost->pktlist_tail == NULL);
	txpost->trans_id = resp->trans_id;
	txpost->pktlist_head = pktlist_head;
	txpost->pktlist_tail = pktlist_tail;
	txpost->pktlist_pdu_count = resp->pdu_count;
	txpost->pktlist_sdu_count = resp->sdu_count;
#endif /* ! HWSPC_TXPOST_PKTLIST_ACC */

	if (resp->reason_code & HWSPC_ASSIST_RC_EOT) {
		HWSPC_ASSERT(resp->sdu_count <= rqst->sdu_threshold + rqst->max_sdu_num - 1);
		rqst->sdu_threshold -= MIN(rqst->sdu_threshold, resp->sdu_count);
		HWSPC_ASSERT(rqst->sdu_threshold == 0);
	} else {
		HWSPC_ASSERT(rqst->sdu_threshold > resp->sdu_count);
		rqst->sdu_threshold -= resp->sdu_count;
	}

	/* Process the pktlist stored in txpost */
	/* When SOUP is enabled, hwspc_txpost_sendup() is called by UMAC plane EOT handler.
	 * FWSPC bypasses SOUP worklet entirely for blk3a, so sendup must fire immediately.
	 */
	if (!HWSPC_EOT_D3_ENAB(dev)) {
		hwspc_txpost_sendup(dev, rqst, resp);
	}
}

/*
 * -----------------------------------------------------------------------------
 * Section: Flow Ring Configuration [FRC] management
 * -----------------------------------------------------------------------------
 */

void // Initialize FRC table: each FRC initiaized to default RESET values
hwspc_txpost_frc_table_init(hwspc_txpost_t *txpost)
{
	int frc_id;
	hwspc_txpost_frc_t *frc;

	HWSPC_ASSERT(txpost != (hwspc_txpost_t *)NULL);

	frc = txpost->frc_table;

	for (frc_id = 0; frc_id < HWSPC_TXPOST_FLOWRINGS_MAX; frc_id++) {
		frc->max_pdu_length = AMSDU_ETHER_MAX_LEN;
		frc->max_sdu_num = 1;
		frc->ifid = HWSPC_IFID_INVALID; // --- RUNTIME
		frc->flow_id = HWSPC_TXPOST_FLOWID_INVALID; // CFP mode: from prio lut
		frc->fifo_id = BCMPCIE_H2D_MSGRING_TXFLOW_IDX_START + frc_id;
		frc->fifo_wi_index = 0;
		frc->fifo_depth = 0; // --- RUNTIME
		frc->fifo_base_paddr64.loaddr = 0; // --- RUNTIME
		frc->fifo_base_paddr64.hiaddr = 0; // --- RUNTIME
		//frc->pyld_min_length = 21; // The second packet of "ping -s 1473" is 21

		frc++;
	}
} // hwspc_txpost_frc_table_init

int // Configure a FRC - also used to restore a FRC to default RESET values
hwspc_txpost_frc_table_config(struct hwspc_dev *dev, uint16 scb_flowid, uint8 tid,
	uint16 ring_id, uint8 ifid, uint16 ring_size, dma_addr64_t *paddr64)
{
	uint32 frc_id;
	hwspc_txpost_frc_t *frc;
	hwspc_txpost_t *txpost;
	uint16 max_pdu_length;
	uint8 max_sdu_num;

	HWSPC_ASSERT(dev != HWSPC_DEV_NULL);

	txpost = &dev->txpost;
	HWSPC_ASSERT((ifid < HWSPC_INTERFACES_TOT) || (ifid == HWSPC_IFID_INVALID));
	HWSPC_ASSERT(txpost->wi_size != 0);

	HWSPC_TRACE(("%s frc config"
		" ring<%u> frc<%u> ifid<%u> size<%u> haddr<0x%08x,0x%08x>\n",
		HWSPC3a, ring_id, HWSPC_TXPOST_FLOWRINGID_2_FRCID(ring_id), ifid, ring_size,
		paddr64->loaddr, paddr64->hiaddr));

	// Convert PCIe IPC ring_id to a flowring id
	frc_id = HWSPC_TXPOST_FLOWRINGID_2_FRCID(ring_id); // convert ring_id to FRCid

	frc = txpost->frc_table + frc_id; // locate FRC

	// Apply RUNTIME values
	frc->ifid = ifid;
	frc->fifo_depth = ring_size;
	frc->fifo_base_paddr64.loaddr = paddr64->loaddr;
	frc->fifo_base_paddr64.hiaddr = paddr64->hiaddr | dev->pcie_dma_h32;

	//frc->flow_id = ring_id;
	frc->flow_id = scb_flowid;

	if (scb_flowid == HWSPC_TXPOST_FLOWID_INVALID) {
		max_sdu_num = 1;
		max_pdu_length = AMSDU_ETHER_MAX_LEN;
	} else {
		wlc_amsdu_scb_flowid_agg_params(dev->wlc, scb_flowid, tid,
			&max_sdu_num, &max_pdu_length);
	}

	HWSPC_ASSERT(max_sdu_num && max_pdu_length);

	frc->max_sdu_num = max_sdu_num;
	frc->max_pdu_length = max_pdu_length;

	// Set dirty
	//setbit(txpost->frc_bitmap, frc_id);

	return ring_id;
}

void // Update a FRC configuration if aggsf or max aggregation length changed.
hwspc_txpost_frc_table_config_update(struct hwspc_dev *dev, uint16 scb_flowid, uint8 tid,
	uint16 ring_id)
{
	uint32 frc_id;
	hwspc_txpost_frc_t *frc;
	hwspc_txpost_t *txpost;
	uint16 max_pdu_length;
	uint8 max_sdu_num;

	HWSPC_ASSERT(dev != HWSPC_DEV_NULL);

	txpost = &dev->txpost;

	// Convert PCIe IPC ring_id to a flowring id
	frc_id = HWSPC_TXPOST_FLOWRINGID_2_FRCID(ring_id); // convert ring_id to FRCid

	frc = txpost->frc_table + frc_id; // locate FRC

	wlc_amsdu_scb_flowid_agg_params(dev->wlc, scb_flowid, tid,
		&max_sdu_num, &max_pdu_length);

	HWSPC_ASSERT(max_sdu_num && max_pdu_length);

	frc->max_sdu_num = max_sdu_num;
	frc->max_pdu_length = max_pdu_length;
}

#if defined(BCMDBG) || defined(HWSPC_DUMP)
/*
 * -----------------------------------------------------------------------------
 * Section: Support for debug - SW state and HWSPC3a registers
 * -----------------------------------------------------------------------------
 */

void // HWSPC3a FRC Table dump
BCMPAGEABLEFN(hwspc_txpost_frc_table_dump)(hwspc_txpost_t *txpost, struct bcmstrbuf *b,
	bool verbose)
{
	int frc_id;
	hwspc_txpost_frc_t *frc;

	HWSPC_ASSERT(txpost != (hwspc_txpost_t *)NULL);

	frc = txpost->frc_table;

	HWSPC_BPRINT(b, "%s frc table<%p>\n", HWSPC3a, frc);
	for (frc_id = 0; frc_id < HWSPC_TXPOST_FLOWRINGS_MAX; frc_id++, frc++) {
		if (frc->ifid == HWSPC_IFID_INVALID)
			continue;

		HWSPC_BPRINT(b, "+ %3u. frc<%p> paddr<0x%08x,0x%08x> wr_idx<%u> fifo_depth<%u>"
			" flow<%u:0x%3x> ifid<%u> max sdu<%u> pdu_length<%u>\n", frc_id, frc,
			frc->fifo_base_paddr64.loaddr, frc->fifo_base_paddr64.hiaddr,
			frc->fifo_wi_index, frc->fifo_depth,
			frc->flow_id, frc->flow_id,
			frc->ifid, frc->max_sdu_num, frc->max_pdu_length);
	}
} // hwspc_txpost_frc_table_dump

void // HWSPC3a TxPOST: debug dump
hwspc_txpost_dump(hwspc_txpost_t *txpost, struct bcmstrbuf *b, bool verbose, bool dump_regs)
{
	HWSPC_BPRINT(b, "%s dump<%p>\n", HWSPC3a, txpost);

	if (txpost == (hwspc_txpost_t *)NULL)
		return;

#if defined(BCMDBG) || defined(HWSPC_DUMP)
	if (verbose == TRUE) {
		hwspc_txpost_frc_table_dump(txpost, b, verbose);
	}
#endif

#if defined(WLTEST) || defined(HWSPC_DUMP)
	if (dump_regs == TRUE) {
		hwspc_txpost_regs_dump(txpost, b);
	}
#endif
}

#if defined(WLTEST) || defined(HWSPC_DUMP)
void // Dump HWSPC3a block registers
hwspc_txpost_regs_dump(hwspc_txpost_t *txpost, struct bcmstrbuf *b)
{
	hwspc_dev_t *dev;
	hwspc_regs_t *regs;

	if (txpost == (hwspc_txpost_t *)NULL)
		return;

	// Audit pre-conditions
	dev = HWSPC_DEV(txpost);

	// Setup locals
	regs = txpost->blk_regs;
	if (regs == NULL)
		return;

	HWSPC_BPRINT(b, "%s registers[%p] offset[0x%04x]\n",
		HWSPC3a, &regs->txpost, (uint32)OFFSETOF(hwspc_regs_t, txpost));

	HWSPC_BPR_BLK_REG(b, regs, txpost, txpost_config);

	if (HWSPCREV_GE(dev->corerev, 142)) {
		HWSPC_BPR_BLK_REG(b, regs, txpost, txpost_config2);
	}

	HWSPC_BPR_BLK_REG(b, regs, txpost, txpost_wi_ctrl);
	HWSPC_BPR_BLK_REG(b, regs, txpost, txpost_status_reg1);
	HWSPC_BPR_BLK_REG(b, regs, txpost, txpost_status_reg2);
	HWSPC_BPR_BLK_REG(b, regs, txpost, assist_etype_match1);
	HWSPC_BPR_BLK_REG(b, regs, txpost, assist_etype_match2);
	HWSPC_BPR_BLK_REG(b, regs, txpost, pyld_min_len_reg);
	HWSPC_BPR_BLK_REG(b, regs, txpost, dma_desc_template);
} // hwspc_txpost_regs_dump
#endif
#endif

#if defined(HWSPC_DUMP)
/* HWSPC3a TxPOST packet dump */
void
hwspc_txpost_dump_pkt(void *pkt, struct bcmstrbuf *b,
	const char *title, uint32 pkt_index, bool one_shot)
{
	bool raw;

	/* Ignore dump */
	if (!(hwspc_pktdump_level & HWSPC_PKTDUMP_TXPOST)) {
		return;
	}

	raw = (hwspc_pktdump_level & HWSPC_PKTDUMP_TXPOST_RAW) ? TRUE : FALSE;
	hwspc_pkt_dump(HWSPC_TXPOST_ID, pkt, b, title, pkt_index, one_shot, raw);
}
#endif /* HWSPC_DUMP */

/* Data structure filled by BUS layer for HWSPC to handle CFP enqueue */
typedef struct hwspc_cfp_tx_info {
	bool cfp_capable;	/* CFP Capable List */
	uint8 pktlist_prio;	/* Packet list priority */
	uint16 scb_flowid;	/* Packet list SCB Flow ID */
	//uint32 expiry_time;	/* Expiry time read from TSF */
	uint16 ringid;		/* Packet list ring id */
} hwspc_cfp_tx_info_t;

#ifdef WLCFP
static const union {
	uint32_t u32;
	uint16_t u16[2];
	uint8_t u8[4];
} __ctl_oui3 = {
	.u8 = {
0x00, 0x00, 0x00, 0x03}};

/** LLCSNAP: OUI[2] setting for Bridge Tunnel (Apple ARP and Novell IPX) */
#define ETHER_TYPE_APPLE_ARP    (0x80f3)        /* Apple Address Resolution Protocol */
#define ETHER_TYPE_NOVELL_IPX   (0x8137)        /* Novel IPX Protocol */
#define BRIDGE_TUNNEL_OUI2      (0xf8)          /* OUI[2] value for Bridge Tunnel */
#define IS_BRIDGE_TUNNEL(etype) \
	(((etype) == ETHER_TYPE_APPLE_ARP) || ((etype) == ETHER_TYPE_NOVELL_IPX))

/**
 * Copy Ethernet header alongwith LLCSNAP.
 * Handcoded construction of dot3_mac_llc_snap_header.
 *    6B 802.3 MacDA
 *    6B 802.3 MacSA
 *    2B Ethernet Data Length (includes 8B LLCSNAP header length)
 *    2B LLC DSAP SSAP
 *    1B LLC CTL
 *    3B SNAP OUI
 *    2B EtherType
 */
static void hwspc_txpost_llc_snap_insert(struct hwspc_dev *dev, void *pdu)
{
	int i;
	uint8_t *src_eth, *dst_eth;
	uint16_t ether_type, ether_payload_len;

	for (i = LB_FRAG1; i < PKTFRAGCNT(dev->osh, pdu); i++) {
		src_eth = (uint8_t *)PKTFRAGDATA(dev->osh, pdu, i);
		ether_type = ntohs(((struct ether_header *)src_eth)->ether_type);
		if (ether_type < ETHER_TYPE_MIN)
			continue;

		dst_eth = PKTFRAGPUSH(dev->osh, pdu, i, DOT11_LLC_SNAP_HDR_LEN);
		ether_payload_len = PKTFRAGLEN(dev->osh, pdu, i) - ETHER_HDR_LEN;

		/* Copy 12B ethernet header: 32bit aligned source and destination. */
		((uint32_t *) (dst_eth))[0] = ((const uint32_t *)(src_eth))[0];
		((uint32_t *) (dst_eth))[1] = ((const uint32_t *)(src_eth))[1];
		((uint32_t *) (dst_eth))[2] = ((const uint32_t *)(src_eth))[2];
		/* ethernet payload length: 2B */
		((uint16_t *) (dst_eth))[6] = htons(ether_payload_len);
		/* Reference bcm_proto.h: static const uint8 llc_snap_hdr[] */
		/* dsap = 0xaa ssap = 0xaa: 2B copy */
		((uint16_t *) (dst_eth))[7] = (uint16_t) 0xAAAA;	/* no need for htons */
		/* LLC ctl = 0x03, out[3] = { 0x00 0x00 0x00}: 32b aligned 4B copy */
		((uint32_t *) (dst_eth))[4] = HTON32(__ctl_oui3.u32);
		if (IS_BRIDGE_TUNNEL(ether_type)) {	/* Set OUI[2] for Bridge Tunnel */
			((struct dot3_mac_llc_snap_header *)(dst_eth))->oui[2] =
				BRIDGE_TUNNEL_OUI2;
		}
		/* Original EtherType is already in place */
	}
} // hwspc_txpost_llc_snap_insert
#endif /* WLCFP */

static INLINE void
hwspc_txpost_xmit_single_pkt(hwspc_dev_t *dev, struct wlc_if *wlcif,
	void *head, void *tail, uint32 pkt_count)
{
	wlc_info_t *wlc = (wlc_info_t *)dev->wlc;
	void *pkt, *pkt_sll;
#if defined(WLCFP)
	wl_info_t *wl = (wl_info_t *)dev->wl;
#endif

	HWSPC_ASSERT(head != (void *)NULL);
	HWSPC_ASSERT(tail != (void *)NULL);
	HWSPC_ASSERT(pkt_count != 0);

	pkt = head;
	while (pkt != NULL) {
		ASSERT(PKTLEN(dev->osh, pkt) >= ETHER_HDR_LEN);
#if defined(WLCFP)
		if (PKTISSPC(wl->osh, pkt)) {
			void *next, *p = pkt;
			void *sll = PKTLINK(p);

			wlc_cfp_spc_tx_detransform_ex(wlc, p, TRUE);
			WLPKTTAG(p)->flags &= ~WLF_AMSDU;

			next = PKTNEXT(wl->osh, p);
			while (next) {
				PKTSETLINK(p, next);
				PKTSETNEXT(wl->osh, p, NULL);

				p = next;
				next = PKTNEXT(wl->osh, p);
			}

			PKTSETLINK(p, sll);
		}
#endif /* WLCFP */

		pkt_sll = PKTLINK(pkt);
		PKTSETLINK(pkt, NULL);

		WLPKTTAG(pkt)->flags |= WLF_NON8023;

		ASSERT(!ETHER_ISMULTI(PKTDATA(dev->osh, pkt)));
		wlc_sendpkt(wlc, pkt, wlcif);

		pkt = pkt_sll;
	}
} // hwspc_txpost_xmit_single_pkt

void
hwspc_txpost_wl_sendup(hwspc_dev_t *dev, void *info, uint32 type, void* head, void* tail,
	uint32 pkt_count, uint32 wi_count, uint8 sqs_client)
{
	hwspc_cfp_tx_info_t *hwspc_cfp_tx_info = (hwspc_cfp_tx_info_t *)info;
	bool sqs_unsched;
	bool taf_release;
	bool flow_suppressed;
	bool del_pending;
	wlc_info_t *wlc = (wlc_info_t *)dev->wlc;
	wl_msgbuf_flowring_t *flowring;
	wl_info_t *wl = (wl_info_t *)dev->wl;
	wl_if_t *wlif;
	int pdu_count = 0;

	HWSPC_DEV_AUDIT(dev);
	HWSPC_ASSERT(hwspc_cfp_tx_info != (hwspc_cfp_tx_info_t *)NULL);

	HWSPC_ASSERT(head != (void *)NULL);
	HWSPC_ASSERT(tail != (void *)NULL);
	HWSPC_ASSERT(pkt_count != 0);
	HWSPC_ASSERT(wi_count != 0);

	HWSPC_TRACE(("%s sendup"
		" type<%u> head<%p> tail<%p> pkt_count<%u> wi_count<%u> sqs_client<%u>\n",
		HWSPC3a, type, head, tail, pkt_count, wi_count, sqs_client));

	flowring = wl_msgbuf_flowrings_pool_fetch_inited(wl, hwspc_cfp_tx_info->ringid);
	HWSPC_ASSERT(flowring);
	sqs_unsched = SQS_CLIENT_IS_UNSCHED(sqs_client);

	taf_release = (!sqs_unsched && (WL_MSGBUF_FLOWRING_ACTIVE_ISSET(flowring)));
	flow_suppressed = (WL_MSGBUF_FLOWRING_SUP_PEND_ISSET(flowring));

	/* Flowring mid-teardown: wl_msgbuf_flowring_delete() sets DEL_PEND
	 * synchronously before the async drain that this completion could be
	 * racing against, so it's a safe/early signal to drop on - unlike
	 * scb_flowid, which SPP/TAF/BQ bookkeeping still needs valid during
	 * that same drain.
	 */
	del_pending = WL_MSGBUF_FLOWRING_DEL_PEND_ISSET(flowring);

	// Adding the inflight count for this flowring.
	WL_MSGBUF_FLOWRING_PKT_INFLT(flowring) += wi_count;

	/* Dequeue the TAF counters here where pkts are finally released/freed.
	 * SQS counters decremented at hwspc_txpost_sendup
	 */
	wlc_sqs_v2r_dequeue(wlc, hwspc_cfp_tx_info->scb_flowid,
		hwspc_cfp_tx_info->pktlist_prio, wi_count,
		sqs_client, taf_release);

	/* Drop the packets */
	if (!dev->up || (type == HWSPC_PKTLIST_TYPE_FLOW_MISMATCH) ||
		!(WL_MSGBUF_FLOWRING_ACTIVE_ISSET(flowring)) ||
		del_pending) {
			/* Suppress the packet based on flow ring state */
			if (flow_suppressed || del_pending) {
				HWSPC_ERROR(("%s: flowid<%u> %s %s pkt_count<%u>\n",
					__FUNCTION__, WL_MSGBUF_FLOWRING_FLOWID(flowring),
					flow_suppressed ? "flow_suppressed" : "",
					del_pending ? "del_pending" : "", pkt_count));
				pdu_count = hwspc_txpost_pktlist_free(dev, head);
				HWSPC_ASSERT(pdu_count == pkt_count);
			} else {
				ASSERT(pkt_count == 1);
				PKTFREE(dev->osh, head, TRUE);
			}
	}
	else {
		/* At this point CFP flowid should be valid */
		ASSERT_SCB_FLOWID(hwspc_cfp_tx_info->scb_flowid, SCB_MAX_FLOWS(wlc->maxscb));

		if (wlc_sqs_v2r_release_blocked(dev->wlc, hwspc_cfp_tx_info->scb_flowid,
			hwspc_cfp_tx_info->pktlist_prio, sqs_client, TRUE)) {
			HWSPC_ERROR(("%s  : ERR : Data sendup blocked for"
				"scb flow %d prio %d pkts %d\n",
				__FUNCTION__, hwspc_cfp_tx_info->scb_flowid,
				hwspc_cfp_tx_info->pktlist_prio, pkt_count));
			ASSERT(0);
		}
		/* Forward the tx packets to the wireless subsystem */
#ifdef WLCFP
		if (type == HWSPC_PKTLIST_TYPE_UNICAST) {
			/* CFP Path Sendup */
			wlc_cfp_tx_sendup(wlc->pub->unit, hwspc_cfp_tx_info->scb_flowid,
				hwspc_cfp_tx_info->pktlist_prio, head, tail, pkt_count);
		} else
#endif /* WLCFP */
		{
			/* Legacy path Dongle Sendup:
			 * Break the PktLIST and send up the packets in the slow path.
			 * pkt type can be BCMC or UNICAST_LEGACY.
			 */
			wlif = wl_idx2wlif(wl, wl_flowring_ifindex_get(wl,
				hwspc_cfp_tx_info->ringid));
			HWSPC_ASSERT(wlif);
			hwspc_txpost_xmit_single_pkt(dev, wlif->wlcif, head, tail, pkt_count);
		}
	}

	return;
} // hwspc_txpost_wl_sendup

static void hwspc_txpost_pkt2native(hwspc_dev_t *dev, void *head, void *tail, uint32 pkt_count,
	uint32 wi_count, hwspc_cfp_tx_info_t *hwspc_cfp_tx_info, uint8 sqs_client, bool cpu_format)
{
	uint8 pktlist_type = HWSPC_PKTLIST_TYPE_FLOW_MISMATCH;
	uchar *da;
	void *ldr = (void *)head;
	void *fte;
	uint16 ringid = hwspc_cfp_tx_info->ringid;
#ifdef WLCFP
	wlc_pkttag_t pkttag = { 0 };
	uint16 flowid = hwspc_cfp_tx_info->scb_flowid;
	uint8 prio = hwspc_cfp_tx_info->pktlist_prio;
	struct wlan_ext wlanext = { 0 };
#endif /* WLCFP */
	uint32 pdu_count = 0;

	HWSPC_ASSERT(pkt_count >= 1);
	HWSPC_ASSERT(head != (void *)NULL);

	if (hwspc_cfp_tx_info->cfp_capable &&
		(HWSPC_WKB_CTRLHW(ldr)->txpost.etype_match_bmap32 == 0)) {
		/* ETYPE filter match: either an IPv4 or IPv6 packet.
		 * The destination address sits at the start of the first SDU.
		 * This DA fetch runs BEFORE hwspc_pkt_dev_to_cpu(): in DEVICE format
		 * SF0 is at frag[0] == PKTFRAGDATA(LB_FRAG1); when the producer
		 * (FWSPC) already emitted CPU format, SF0 is at PKTDATA.
		 */
		da = cpu_format ? (uchar *)PKTDATA(dev->osh, ldr)
		                : (uchar *)PKTFRAGDATA(dev->osh, ldr, LB_FRAG1);
		if (ETHER_ISMULTI(da) || ETHER_ISNULLDEST(da)) {
			pktlist_type = HWSPC_PKTLIST_TYPE_BCMC;
		} else {
			pktlist_type = HWSPC_PKTLIST_TYPE_UNICAST;
		}
	} else {
		/* ETYPE filter mismatch: either an ARP or EAPOL packet */
		pktlist_type = HWSPC_PKTLIST_TYPE_UNICAST_LEGACY;
	}

	//pktlist_type = HWSPC_PKTLIST_TYPE_UNICAST_LEGACY;

#ifdef WLCFP
	if (pktlist_type == HWSPC_PKTLIST_TYPE_UNICAST) {
		// Initialize the on-stack pkttag and wlanext to be copied for all packets
		wlc_cfp_pkttag_ext_prepare(dev->wlc, flowid, prio, &pkttag, &wlanext);
	}
#endif /* WLCFP */

	do {
		ASSERT(ldr != NULL);
		if (ldr == NULL) {
			HWSPC_ERROR(("%s: ERROR: ldr is NULL, pdu_count<%u> pkt_count<%u>\n",
				__FUNCTION__, pdu_count, pkt_count));
			break;
		}

		fte = ldr;
		while (fte != NULL) {
			HWSPC_ASSERT(PKTHOSTPKTID(fte, LB_FRAG1) != HWA_HOST_PKTID_NULL);

#ifdef WLCFP
			if (!WLHDR_SUPPORT(dev->wl)) {
				/* CPU-format WKBs (FWSPC) have SF0 in wkb::data, not
				 * frag[0]; LLC SNAP is inserted by Crossbow before SPC_IN,
				 * so this host-side pass must not run for them.
				 */
				ASSERT(!cpu_format);
				// Insert LLC SNAP for each fragment.
				hwspc_txpost_llc_snap_insert(dev, fte);
			}
#endif /* WLCFP */

			memset(HWSPC_WKB_CTRLHW(fte), 0, WKB_CTRLHW_BYTES);

			/* Skip the DEVICE->CPU conversion when the producer (FWSPC)
			 * already emitted CPU-format WKBs (SF0 in wkb::data, frag[0]
			 * empty); see HWSPC_ASSIST_RC_CPU_FORMAT.
			 */
			if (!cpu_format)
				hwspc_pkt_dev_to_cpu(dev, fte);

			ASSERT(PKTDATA(dev->osh, fte) != NULL);
			ASSERT(PKTLEN(dev->osh, fte) >= ETHER_HDR_LEN);

			// Save flowring id into the packet
			PKTSETFLOWID(fte, ringid);

#ifdef WLCFP
			if (pktlist_type == HWSPC_PKTLIST_TYPE_UNICAST) {
				// Copy pkttag, wlanext into pkt
				*WLPKTTAG(fte) = pkttag;
				// Save CFP Flowid into the packet
				PKTSETCFPFLOWID(fte, flowid);
			} else {
				// Save CFP Flowid into the packet
				PKTSETCFPFLOWID(fte, SCB_FLOWID_INVALID);
				WLPKTTAG(fte)->flags |= WLF_NON8023;
			}
#endif /* WLCFP */
			// Move to the next FTE.
			fte = PKTNEXT(dev->osh, fte);
		}

		PKTSETMSGBUF(dev->osh, ldr);

		if (pkttotsegcnt(dev->osh, ldr) > 1) {
			PKTSETSPC(dev->osh, ldr);
		}

		pdu_count++;

		// Move to the next PDU.
		ldr = PKTLINK(ldr);
	} while (pdu_count < pkt_count);

	ASSERT(ldr == NULL);

	PKTACCOUNT(dev->osh, pdu_count, TRUE);

	// Forward the tx packets to the wireless subsystem
	hwspc_txpost_wl_sendup(dev, hwspc_cfp_tx_info, pktlist_type,
		head, tail, pkt_count, wi_count, sqs_client);
} // hwspc_txpost_pkt2native

/*
 * HWSPC3a: TxPOST: Sendup packets to WL..
 * Forward pktlist to WL..
 * Go through HW provided pktlist and initialize wkbuff's for each pkt.
 */
#ifdef HWSPC_TXPOST_PKTLIST_ACC
/*
 * hwspc_txpost_sendup(dev, rqst, resp);
 * Process all accumulated pktlists from multiple responses
 */
int hwspc_txpost_sendup(void *context,
	hwspc_in_rqst_d3_txpost_t *rqst, hwspc_in_resp_d3_txpost_t *resp)
{
	hwspc_dev_t *dev = (hwspc_dev_t *)context;
	hwspc_txpost_t *txpost = &dev->txpost;
	wlc_info_t *wlc = (wlc_info_t *)dev->wlc;
	wl_info_t *wl = (wl_info_t *)dev->wl;
	dll_t *item_p, *next_p;
	void *head, *tail;
	uint16 ringid;
	uint8 prio;
#ifdef WLSQS
	uint8 sqs_client;
#ifdef WLTAF
	bool sqs_unsched;
	BCM_REFERENCE(sqs_unsched);
#endif /* WLTAF */
#endif /* WLSQS */
	bool read_ptr_upd = TRUE;
	bool flow_suppressed = FALSE;
	wl_msgbuf_flowring_t *flowring;
	uint32 pkt_count, wi_count;

	/* Storage space to move data across hwspc-cfp-pciedev */
	hwspc_cfp_tx_info_t hwspc_cfp_tx_info = {0};

	HWSPC_ASSERT(context != (void *)NULL);

	// Common setup for all pktlists (same for entire transaction)
	ringid = rqst->fifo_id;
	//ASSERT(PKTFLOWID(head) == ringid); // Not supported by 6721B0
	flowring = wl_msgbuf_flowrings_pool_fetch_inited(wl, ringid);
	ASSERT(flowring);

#ifdef WLSQS
	sqs_client = (uint8)rqst->trans_arg16;
#ifdef WLTAF
	sqs_unsched = SQS_CLIENT_IS_UNSCHED(sqs_client);
#endif /* WLTAF */
#endif /* WLSQS */

	/* Mark the flow as txpost sendup active.
	 * Used to block any more new V2R fetch while in the middle of sendup
	 */
	wl_sqs_msgbuf_txpost_sendup_block(wl, TRUE);

	/* Snapshot suppress-pending state once for the entire response.
	 * In NIC mode the TxPost buffers are the same flow-ring-owned buffers
	 * (fetch_ptr was rewound by data_cancel); they must not be converted,
	 * handed off, or freed here - a later TxPost re-fetch will deliver them.
	 * Also do not update Rd ptr while draining suppressed chunks.
	 */
	if (WL_MSGBUF_FLOWRING_SUP_PEND_ISSET(flowring)) {
		flow_suppressed = TRUE;
		read_ptr_upd = FALSE;
	}

	/* Loop through all linked pktlists and process them */
	for (item_p = dll_head_p(&txpost->pktlist_list);
		!dll_end(&txpost->pktlist_list, item_p);
		item_p = next_p) {
		hwspc_txpost_pktlist_t *pktlist_entry = (hwspc_txpost_pktlist_t *)item_p;
		next_p = dll_next_p(item_p);

		HWSPC_ASSERT(pktlist_entry->head != (void *)NULL);

		// Setup locals from pktlist entry
		head = pktlist_entry->head;
		tail = pktlist_entry->tail;
		pkt_count = pktlist_entry->pdu_count;
		wi_count = pktlist_entry->sdu_count;
		prio = PKTPRIO(head);

		HWSPC_SPC_EXPR(HWSPC_PKTDUMP_EXPR(hwspc_txpost_dump_pkt(
			head, NULL, "TXPOST_SENDUP", 1, TRUE)));

		hwspc_cfp_tx_info.cfp_capable = wlc_cfp_tx_enabled_int(wlc->pub->unit,
			rqst->flow_id, prio);
		hwspc_cfp_tx_info.scb_flowid = rqst->flow_id;
		hwspc_cfp_tx_info.pktlist_prio = prio;
		hwspc_cfp_tx_info.ringid = ringid;

#ifdef WLSQS
#ifdef WLTAF_DELEGATE
		if (!sqs_unsched) {
			/* Set TAF delegate instance before staring the markup phase */
			wlc_sqs_taf_instance_set(dev->wlc, sqs_client);
		}
#endif /* WLTAF_DELEGATE */
		/* Decrement SQS V2R counters (drains V2R_SUPPRESS when suppressed) */
		wl_sqs_v2r_dequeue(wl, ringid, wi_count, FALSE, sqs_client);
#endif /* WLSQS */

		if (!flow_suppressed) {
			// pciedev_hwa_txpost_pkt2native()
			hwspc_txpost_pkt2native(dev, head, tail, pkt_count, wi_count,
				&hwspc_cfp_tx_info, sqs_client,
				!!(resp->reason_code & HWSPC_ASSIST_RC_CPU_FORMAT));

#if defined(WLSPP) && defined(WLTAF)
			/* Check for excess packets at the end of TAF window
			 * Relinquish only under below conditions
			 * 1. current chain requested by TAF
			 * 2. flow ring is active [ not in suppress pending, flush pending state]
			 * 3. hwspc pktchain is in order.
			 * 4. SW delivery to WL layer is in order
			 */
			if (!sqs_unsched && sqs_flowring_active(wl, ringid)) {
				(void)wlc_sqs_scb_taf_state(wlc, ringid, rqst->flow_id,
					prio, wi_count,
					TAF_SCHED_STATE_DL_RELINQUISH, &read_ptr_upd);
			}
#endif /* WLSPP && WLTAF */

			/* Update Read ptr
			 * If there were excess pkts, read ptr update is handled
			 * inside taf excess handler
			 */
			if (read_ptr_upd) {
				wl_msgbuf_flowring_update_rdptr(wl, ringid, wi_count);
			}
		} else {
			/* SUP_PEND: silently ignore this chunk. Buffers are owned by
			 * the flow ring and will be re-delivered by the next TxPost.
			 */
			HWSPC_TRACE(("wl%d: %s: suppressed chunk ignored, ringid %u "
				"pkt_count %u wi_count %u v2r_pkts %u\n",
				wl->unit, __FUNCTION__, ringid, pkt_count, wi_count,
				WL_MSGBUF_FLOWRING_V2R_PKTS(flowring)));
		}

		/* Remove pktlist entry and return to free pool */
		dll_delete(&pktlist_entry->node);
		// Return to free list
		dll_append(&txpost->pktlist_pool, &pktlist_entry->node);
	}

	/* Once all suppressed V2R chunks have been drained, clear SUP_PEND so
	 * sqs_v2r_request() can resume issuing new fetches.
	 */
	if (flow_suppressed && (WL_MSGBUF_FLOWRING_V2R_PKTS(flowring) == 0)) {
		WL_MSGBUF_FLOWRING_SUP_PEND_RESET(flowring);
		HWSPC_TRACE(("wl%d: %s: SUP_PEND cleared, ringid %u suppress drained\n",
			wl->unit, __FUNCTION__, ringid));
	}

	/* Remove txpost sendup block after all pktlists are processed */
	wl_sqs_msgbuf_txpost_sendup_block(wl, FALSE);

	/* Clear trans_id after all pktlists are processed */
	txpost->trans_id = 0;

	/* refer pciedev_flush_flowrings_pend_resp: now that flowring is no
	 * longer in use by this function, check if a flush/delete completed
	 * (pktinflight may have hit 0 via a synchronous drop above, but that
	 * drop's own process_pending_status() call always early-returned
	 * while sendup_block was still set).
	 */
	wl_msgbuf_flowring_process_pending_status(wl, flowring);

#if defined(WLSQS) && defined(WLTAF)
	/* Send EOPS response if ready */
	wlc_sqs_client_eops_response(wlc, sqs_client, FALSE);
#endif /* WLSQS && WLTAF */

	return 0;
}
#else /* ! HWSPC_TXPOST_PKTLIST_ACC */
/*
 * hwspc_txpost_sendup(dev, rqst, resp);
 * Process single pktlist from response
 */
int hwspc_txpost_sendup(void *context,
	hwspc_in_rqst_d3_txpost_t *rqst, hwspc_in_resp_d3_txpost_t *resp)
{
	hwspc_dev_t *dev = (hwspc_dev_t *)context;
	hwspc_txpost_t *txpost = &dev->txpost;
	wlc_info_t *wlc = (wlc_info_t *)dev->wlc;
	wl_info_t *wl = (wl_info_t *)dev->wl;
	void *head, *tail;
	uint16 ringid;
	uint8 prio;
#ifdef WLSQS
	uint8 sqs_client;
#ifdef WLTAF
	bool sqs_unsched;
	BCM_REFERENCE(sqs_unsched);
#endif /* WLTAF */
#endif /* WLSQS */
	bool read_ptr_upd = TRUE;
	bool flow_suppressed = FALSE;
	wl_msgbuf_flowring_t *flowring;
	uint32 pkt_count, wi_count;
	/* Storage space to move data across hwspc-cfp-pciedev */
	hwspc_cfp_tx_info_t hwspc_cfp_tx_info = {0};

	HWSPC_ASSERT(context != (void *)NULL);
	HWSPC_ASSERT(txpost->pktlist_head != (void *)NULL);

	// Audit: verify transaction ID matches
	HWSPC_ASSERT(txpost->trans_id == resp->trans_id);

	// Setup locals
	head = txpost->pktlist_head;
	tail = txpost->pktlist_tail;

	// Reset the pktchain pktlist
	txpost->pktlist_tail = NULL;

	pkt_count = txpost->pktlist_pdu_count;
	wi_count = txpost->pktlist_sdu_count;
	ringid = rqst->fifo_id;
	//ASSERT(PKTFLOWID(head) == ringid); // Not supported by 6721B0
	flowring = wl_msgbuf_flowrings_pool_fetch_inited(wl, ringid);
	ASSERT(flowring);

#ifdef WLSQS
	sqs_client = (uint8)rqst->trans_arg16;
#ifdef WLTAF
	sqs_unsched = SQS_CLIENT_IS_UNSCHED(sqs_client);
#endif /* WLTAF */
#endif /* WLSQS */

	HWSPC_SPC_EXPR(HWSPC_PKTDUMP_EXPR(hwspc_txpost_dump_pkt(
		head, NULL, "TXPOST_SENDUP", 1, TRUE)));

	/* Mark the flow as txpost sendup active.
	 * Used to block any more new V2R fetch while in the middle of sendup
	 */
	wl_sqs_msgbuf_txpost_sendup_block(wl, TRUE);

	/* Snapshot suppress-pending state once for the entire response.
	 * In NIC mode the TxPost buffers are the same flow-ring-owned buffers
	 * (fetch_ptr was rewound by data_cancel); they must not be converted,
	 * handed off, or freed here - a later TxPost re-fetch will deliver them.
	 * Also do not update Rd ptr while draining suppressed chunks.
	 */
	if (WL_MSGBUF_FLOWRING_SUP_PEND_ISSET(flowring)) {
		flow_suppressed = TRUE;
		read_ptr_upd = FALSE;
	}

	prio = PKTPRIO(head);
#ifdef WLCFP
	hwspc_cfp_tx_info.cfp_capable = wlc_cfp_tx_enabled_int(wlc->pub->unit,
			rqst->flow_id, prio);
#else
	hwspc_cfp_tx_info.cfp_capable = FALSE;
#endif
	hwspc_cfp_tx_info.scb_flowid = rqst->flow_id;
	hwspc_cfp_tx_info.pktlist_prio = prio;
	hwspc_cfp_tx_info.ringid = ringid;

#ifdef WLSQS
#ifdef WLTAF_DELEGATE
	if (!sqs_unsched) {
		/* Set TAF delegate instance before staring the markup phase */
		wlc_sqs_taf_instance_set(dev->wlc, sqs_client);
	}
#endif /* WLTAF_DELEGATE */
	/* Decrement SQS V2R counters (drains V2R_SUPPRESS when suppressed) */
	wl_sqs_v2r_dequeue(wl, ringid, wi_count, FALSE, sqs_client);
#endif /* WLSQS */

	if (!flow_suppressed) {
		// pciedev_hwa_txpost_pkt2native()
		hwspc_txpost_pkt2native(dev, head, tail, pkt_count, wi_count,
				&hwspc_cfp_tx_info, sqs_client,
				!!(resp->reason_code & HWSPC_ASSIST_RC_CPU_FORMAT));

#if defined(WLSPP) && defined(WLTAF)
		/* Check for excess packets at the end of TAF window
		 * Relinquish only under below conditions
		 * 1. current chain requested by TAF
		 * 2. flow ring is active [ not in suppress pending, flush pending state]
		 * 3. hwspc pktchain is in order.
		 * 4. SW delivery to WL layer is in order
		 */
		if (!sqs_unsched && sqs_flowring_active(wl, ringid)) {
			(void)wlc_sqs_scb_taf_state(wlc, ringid, rqst->flow_id,
					prio, wi_count,
					TAF_SCHED_STATE_DL_RELINQUISH, &read_ptr_upd);
		}
#endif /* WLSPP && WLTAF */

		/* Update Read ptr
		 * If there were excess pkts, read ptr update is handled
		 * inside taf excess handler
		 */
		if (read_ptr_upd) {
			wl_msgbuf_flowring_update_rdptr(wl, ringid, wi_count);
		}
	} else {
		/* SUP_PEND: silently ignore this chunk. Buffers are owned by
		 * the flow ring and will be re-delivered by the next TxPost.
		 */
		HWSPC_TRACE(("wl%d: %s: suppressed chunk ignored, ringid %u "
			"pkt_count %u wi_count %u v2r_pkts %u\n",
			wl->unit, __FUNCTION__, ringid, pkt_count, wi_count,
			WL_MSGBUF_FLOWRING_V2R_PKTS(flowring)));
	}

	/* Once all suppressed V2R chunks have been drained, clear SUP_PEND so
	 * sqs_v2r_request() can resume issuing new fetches.
	 */
	if (flow_suppressed && (WL_MSGBUF_FLOWRING_V2R_PKTS(flowring) == 0)) {
		WL_MSGBUF_FLOWRING_SUP_PEND_RESET(flowring);
		HWSPC_TRACE(("wl%d: %s: SUP_PEND cleared, ringid %u suppress drained\n",
			wl->unit, __FUNCTION__, ringid));
	}

	/* Remove txpost sendup block */
	wl_sqs_msgbuf_txpost_sendup_block(wl, FALSE);

	/* refer pciedev_flush_flowrings_pend_resp: now that flowring is no
	 * longer in use by this function, check if a flush/delete completed
	 * (pktinflight may have hit 0 via a synchronous drop above, but that
	 * drop's own process_pending_status() call always early-returned
	 * while sendup_block was still set).
	 */
	wl_msgbuf_flowring_process_pending_status(wl, flowring);

#if defined(WLSQS) && defined(WLTAF)
	/* Send EOPS response if ready */
	wlc_sqs_client_eops_response(wlc, sqs_client, FALSE);
#endif /* WLSQS && WLTAF */

#if defined(WLSQS) && defined(WLTAF_DELEGATE)
	/* reset TAF delegate to local instance at the end of markup phase */
	if (!sqs_sched_taf) {
		wlc_sqs_taf_instance_set(wlc, SQS_CLIENT_TAF_LOCAL);
	}
#endif /* WLSQS && WLTAF_DELEGATE */

	return HWSPC_SUCCESS;
}
#endif /* ! HWSPC_TXPOST_PKTLIST_ACC */

#if defined(HWSPC_6721B0_WAR)
/*
 * 6721 RxCPLE Request WAR
 * This WAR is to set wkb:frag_num to 1 for RCH WKB
 *
 * For SW processing we need the right frag_num value,
 * so this needs to be called after all the sw processing
 * including audit is done
 */
static void
hwspc_rxcple_war(hwspc_dev_t *dev, pv64_t *head)
{
	pv64_t wkb_dev, wkb_cpu;
	wkbuff_t *wkb;

	wkb_dev.vptr = PNBUFF_2_WKBUFF(head->vptr);

	while (wkb_dev.vptr) {
		__hwspc_buf_to_cpu(dev, &wkb_dev, &wkb_cpu);
		wkb = wkb_cpu.vptr;

		if (PKTISRCH(dev->osh, WKBUFF_2_PNBUFF(wkb)))
			wkb->frag_num = 1;

		wkb_dev.vptr = PNBUFF_2_WKBUFF(wkb_link(wkb));
	}
}

#if defined(HWSPC_AUDIT)
/*
 * 6721 TxPost Response WAR
 * This WAR is to
 *  - apply NbuffType correctly before further processing
 *  - set sdu_count properly in txpost response
 */
static void
hwspc_txpost_war_dump_debug(hwspc_dev_t *dev,
	hwspc_in_rqst_d3_txpost_t *rqst,
	hwspc_in_resp_d3_txpost_t *resp,
	pv64_t *head,
	hwspc_txpost_wi_t *wi_base,
	uint16 rd_idx,
	uint16 fifo_depth)
{
	int i;
	hwspc_txpost_wi_t *wi;

	/* 1. Dump txpost request */
	HWSPC_ERROR(("WAR_DUMP RQST: trans_cmd=%u trans_id=%u fifo_id=%u "
		"flow_id=%u fifo_wi_index=%u fifo_depth=%u "
		"fifo_base=0x%016llx sdu_threshold=%u pdu_bound=%u\n",
		rqst->trans_cmd, rqst->trans_id, rqst->fifo_id,
		rqst->flow_id, rqst->fifo_wi_index, rqst->fifo_depth,
		(unsigned long long)((pv64_t *)&rqst->fifo_base_paddr64)->u64,
		rqst->sdu_threshold, rqst->pdu_bound));

	/* 2. Dump txpost response */
	HWSPC_ERROR(("WAR_DUMP RESP: trans_cmd=%u trans_id=%u "
		"pdu_count=%u sdu_count=%u octet_count=%u reason_code=%u "
		"head=0x%016llx tail=0x%016llx\n",
		resp->trans_cmd, resp->trans_id,
		resp->pdu_count, resp->sdu_count, resp->octet_count, resp->reason_code,
		(unsigned long long)((pv64_t *)&resp->pktlist_head_paddr64)->u64,
		(unsigned long long)((pv64_t *)&resp->pktlist_tail_paddr64)->u64));

	/* 3. Dump WKB list - head is still PA at point of first mismatch */
	hwspc_audit_wkblist_dump(dev, head, HWSPC_AUDIT_BLK_3A, __func__);

	/* 4. Dump all workitems in the flowring */
	HWSPC_ERROR(("WAR_DUMP WI ring: rd_idx=%u depth=%u\n", rd_idx, fifo_depth));
	HWSPC_ERROR(("  idx  db_id       ifid prio spc flags  pyld_len "
		"buf=[hi:lo]              etype  pyld_off meta\n"));
	for (i = 0; i < fifo_depth; i++) {
		wi = &wi_base[i];
		HWSPC_ERROR(("  %3u  0x%08x  %2u   %u    %u   0x%02x  %5u    "
			"[0x%x:0x%x]  0x%04x %5u    0x%04x\n",
			i, wi->data_buf_id, wi->ifid, wi->prio,
			wi->special, wi->flags, wi->data_pyld_len,
			wi->data_buf_paddr64.hi, wi->data_buf_paddr64.lo,
			wi->eth_type, wi->data_buf_pyld_offset, wi->meta_data));
	}
#if defined(BCMDBG) || defined(HWSPC_DUMP)
	/* 5. Dump spc request and response rings */
	hwspc_spc_rings_workitems_dump(dev, NULL, TRUE);
#endif
}
#endif /* HWSPC_AUDIT */
#endif /* HWSPC_6721B0_WAR */

typedef struct {
	hwspc_in_rqst_d3_txpost_t *rqst;
	hwspc_in_resp_d3_txpost_t *resp;
	hwspc_txpost_wi_t *wi_base;
	uint16 rd_idx;
	uint16 fifo_depth;
	uint32 sdu_cnt;
} hwspc_txpost_ldr_proc_cb_arg_t;

/* Per LDR callback invoked from hwspc_pvmap.c */
static int
hwspc_txpost_ldr_proc_cb(hwspc_dev_t *dev, void *p, void *cb_arg)
{
#if defined(HWSPC_6721B0_WAR)
	hwspc_txpost_ldr_proc_cb_arg_t *arg = (hwspc_txpost_ldr_proc_cb_arg_t*)cb_arg;
	wkbuff_t *ldr = PNBUFF_2_WKBUFF(p);
	wkbuff_t *fte, *fte_next;
	int i;
	uint32 frag_cnt = 0, frag_totlen = 0;
#endif /* HWSPC_6721B0_WAR */

	/* Prefetch pData region to prepare WLAN headers */
	wkb_pref_pyld(PNBUFF_2_WKBUFF(p), 1);

	/* HWSPC_6721B0_WAR
	 * actual processing is done on the accumulated list in hwspc_txpost_in_rsp,
	 * purpose of this per ldr callback is to apply the WAR for 6721B0
	 */
	if (HWSPC_BLK_IS_VIRT(dev, HWSPC_TXPOST_ID) || HWSPCREV_GE(dev->corerev, 139)) {
		return 0;
	}

#if defined(HWSPC_6721B0_WAR)
	/* Fix LDR frag num, frag_flags, totlen, db_pool */
	for (i = 0; i < WKB_FRAGCNT_MAX; i++) {
		if (wkb_frag_len(ldr, i) == 0) {
			continue;
		}

		if (!wkb_db_is_hpm(wkb_frag_data(ldr, i))) {
			ldr->frag_flags |= 1 << i;
		} else {
			ldr->frag_flags &= ~(1 << i);
		}

		wkb_set_frag_db_pool(ldr, i,
			wkb_db_is_hpm(wkb_frag_data(ldr, i)) ? WKB_DB_HPM : WKB_DB_SPM);
		ldr->frag_key[i].db_is_pa = 0;

		if (ldr->frag_db_id[i]) {
			uint16 idx = (arg->rd_idx + arg->sdu_cnt) % arg->fifo_depth;
			hwspc_txpost_wi_t *wi = &arg->wi_base[idx];

			if (wi->data_buf_id != ldr->frag_db_id[i]) {
				if (!dev->txpost_error_cnt) {
					HWSPC_ERROR(("frag_db mismatch: wi_index %u "
						"rd_idx %u idx %u frag_i %u "
						"expecting 0x%08x but receive 0x%08x\n",
						arg->rqst->fifo_wi_index,
						arg->rd_idx, idx, i,
						wi->data_buf_id, ldr->frag_db_id[i]));
				}
				dev->txpost_error_cnt++;
			}
			ldr->frag_key[i].db_sob_lo14 =
				WKB_DB_ADDR_TO_KEY_SOB_LO14(
				(void *)(uintptr)wi->data_buf_paddr64.lo);
		}

		frag_cnt++;
		frag_totlen += wkb_frag_len(ldr, i);
		arg->sdu_cnt++;
	}

	/* Fix Tx data and len, fragdata is already carrying the same */
	wkb_set_data(ldr, NULL);
	wkb_set_len(ldr, 0);

	/* Fix nbufftype for next and link pointer */
	fte = ldr;
	fte_next = wkb_next(ldr);
	while (fte_next) {
		wkb_set_next(fte, WKBUFF_2_PNBUFF(fte_next));
		fte = wkb_next(fte);
		fte_next = wkb_next(fte);
	}

	if (wkb_link(ldr)) {
		wkb_set_link(ldr, WKBUFF_2_PNBUFF(wkb_link(ldr)));
	}
#endif /* HWSPC_6721B0_WAR */

	return 0;
} /* hwspc_txpost_ldr_proc_cb */

int // HWSPC_CALLBACK_TXPOST handler
hwspc_in_txpost(void *ctx, hwspc_dev_t *dev,
	hwspc_message_t *rqst_msg, hwspc_message_t *resp_msg)
{
	hwspc_spc_t *spc;
	hwspc_in_rqst_d3_txpost_t *rqst = (hwspc_in_rqst_d3_txpost_t *)rqst_msg;
	hwspc_in_resp_d3_txpost_t *resp = (hwspc_in_resp_d3_txpost_t *)resp_msg;
	pv64_t pktlist_head = {{0}}, pktlist_tail = {{0}};
	wl_info_t *wl = (wl_info_t *)dev->wl;
	uint16 ringid;
	wl_msgbuf_flowring_t *flowring;
	hwspc_txpost_ldr_proc_cb_arg_t cb_arg;
	pv64_t tmp_pv, va;
	bool audit_failed = FALSE;

	// Setup locals
	spc = &dev->spc;
	HWSPC_ASSERT(resp->trans_cmd == HWSPC_CALLBACK_TXPOST);
	HWSPC_ASSERT(resp->trans_cmd == rqst->trans_cmd);
	HWSPC_ASSERT(resp->trans_id == rqst->trans_id);

	ringid = rqst->fifo_id;
	flowring = wl_msgbuf_flowrings_pool_fetch_inited(wl, ringid);
	ASSERT(flowring);
	if (WL_MSGBUF_FLOWRING_SUP_PEND_ISSET(flowring)) {
		HWSPC_TRACE(("wl%d: %s: SUP_PEND set on TxPOST resp, ringid %u "
			"v2r_suppress %u v2r_pkts %u - entering suppress drain\n",
			wl->unit, __FUNCTION__, ringid,
			WL_MSGBUF_FLOWRING_V2R_SUPPRESS(flowring),
			WL_MSGBUF_FLOWRING_V2R_PKTS(flowring)));
		/* fall through: hwspc_txpost_sendup() silently drains the
		 * suppressed chunks without converting, handing off, or freeing
		 * the NIC flow-ring-owned buffers.
		 */
	}

	BCM_REFERENCE(audit_failed);
#if defined(HWSPC_AUDIT)
	/* Audit HWSPC-compliant WKB list in HW-facing PVMAP state.
	 * Pass the same PA from the response (before __pv64_pa2va + pvmap_to_cpu).
	 */
	audit_failed = !hwspc_audit_wkblist(dev,
		(pv64_t *)&resp->pktlist_head_paddr64,
		(pv64_t *)&resp->pktlist_tail_paddr64,
		resp->pdu_count, resp->sdu_count,
		HWSPC_AUDIT_BLK_3A, "Audit-TxPOST", __FUNCTION__);

#if defined(HWSPC_6721B0_WAR)
	if (audit_failed && HWSPCREV_LT(dev->corerev, 139)) {
		pv64_t *head = (pv64_t *)&resp->pktlist_head_paddr64;
		uint16 rd_idx, fifo_depth;
		hwspc_txpost_wi_t *wi_base;

		tmp_pv.u64 = ((pv64_t *)&rqst->fifo_base_paddr64)->u64;
		tmp_pv.pa64.lo &= PV64_CLR_LO2_MASK_U32;
		__hwspc_pv64_pa2va(dev, &tmp_pv, &va);
		wi_base = (hwspc_txpost_wi_t *)va.vptr;
		rd_idx = rqst->fifo_wi_index;
		fifo_depth = rqst->fifo_depth;

		HWSPC_ERROR(("Audit-TxPOST failed\n"));
		hwspc_txpost_war_dump_debug(dev, rqst, resp, head,
			wi_base, rd_idx, fifo_depth);
		return resp->trans_id;
	}
#endif /* HWSPC_6721B0_WAR */
#endif /* HWSPC_AUDIT */

	/* Convert head and tail to VA if its outside MPM window */
#if defined(HWSPC_6721B0_WAR)
	/* 6721B0 will always carry PA for head and tail. Inside pvmap xlate we
	 * check for va range and that range will never be true for 6721B0, so
	 * we convert to VA, no extra WAR required here
	 *
	 * Additionally 3A does not set Nbuffttpe for head and tail, so calling
	 * __hwspc_buf_to_cpu instead of __hwspc_wkb_to_cpu
	 */
	if (HWSPC_BLK_IS_PHYS(dev, HWSPC_TXPOST_ID) &&
		HWSPCREV_LT(dev->corerev, 139))	{
		__hwspc_buf_to_cpu(dev, (pv64_t *)(&resp->pktlist_head_paddr64),
				&pktlist_head);
		__hwspc_buf_to_cpu(dev, (pv64_t *)(&resp->pktlist_tail_paddr64),
				&pktlist_tail);
		pktlist_head.vptr = WKBUFF_2_PNBUFF(pktlist_head.vptr);
		pktlist_tail.vptr = WKBUFF_2_PNBUFF(pktlist_tail.vptr);
	} else
#endif /* HWSPC_6721B0_WAR */
	{
		__hwspc_wkb_to_cpu(dev, (pv64_t *)&resp->pktlist_head_paddr64,
			&pktlist_head);
		__hwspc_wkb_to_cpu(dev, (pv64_t *)&resp->pktlist_tail_paddr64,
			&pktlist_tail);
	}

	/* Prefetch head WKB before further preocessing */
	wkb_pref(PNBUFF_2_WKBUFF(pktlist_head.vptr), WKB_PREF_ALL_WKBUFF);

	cb_arg.rqst = rqst;
	cb_arg.resp = resp;
	cb_arg.rd_idx = rqst->fifo_wi_index;
	cb_arg.fifo_depth = rqst->fifo_depth;
	cb_arg.sdu_cnt = 0;

	tmp_pv.u64 = ((pv64_t *)&rqst->fifo_base_paddr64)->u64;
	tmp_pv.pa64.lo &= PV64_CLR_LO2_MASK_U32;
	__hwspc_pv64_pa2va(dev, &tmp_pv, &va);
	cb_arg.wi_base = (hwspc_txpost_wi_t *)va.vptr;

	hwspc_pktlist_pvmap_to_cpu_ldr_proc(dev, pktlist_head.vptr,
		hwspc_txpost_ldr_proc_cb, &cb_arg, NULL);

	// process pktlist
	hwspc_txpost_in_rsp(dev, rqst, resp, pktlist_head.vptr, pktlist_tail.vptr);

	return resp->trans_id;
} // hwspc_in_txpost()
#endif /* HWSPC_TXPOST_BUILD */

#ifdef HWSPC_CPLENG_BUILD
// Detach a completion engine
static void
BCMATTACHFN(_hwspc_cple_detach)(hwspc_dev_t *dev, hwspc_cpleng_idx_t cple_idx)
{
	hwspc_cple_t *cple;
	const char *name;

	if (cple_idx == HWSPC_CPLENG_TX) {
		cple = &dev->cpleng.txcple;
		name = "TXC";
	} else {
		cple = &dev->cpleng.rxcple;
		name = "RXC";
	}

	HWSPC_TRACE(("%s %s detach\n", HWSPCce, name));

	// all sublists should have been flushed (e.g. by hwspc_rxcple_flush_rxcomplete)
	if (cple->active_sublist != NULL) {
		HWSPC_ASSERT(cple->active_sublist->pdu_count == 0);
		HWSPC_ASSERT(cple->active_sublist->sdu_count == 0);
		HWSPC_ASSERT(cple->active_sublist->head == NULL);
		HWSPC_ASSERT(cple->active_sublist->tail == NULL);
		HWSPC_STATS_EXPR(HWSPC_ASSERT(cple->sublist_inuse == 1));
	} else {
		HWSPC_ASSERT(dll_empty(&cple->sublist_list));
	}

	// Free the pre-allocated pool array
	if (cple->sublist_array) {
		MFREE(dev->osh, cple->sublist_array,
			HWSPC_CPLE_SUBLIST_POOL_SIZE * sizeof(hwspc_cple_sublist_t));
		cple->sublist_array = NULL;
	}

	memset(cple, 0, sizeof(*cple));
} // _hwspc_cple_detach

// Attach a completion engine
static hwspc_cple_t *
BCMATTACHFN(_hwspc_cple_attach)(hwspc_dev_t *dev, const char *name,
	hwspc_cple_t *cple, hwspc_cpleng_idx_t cple_idx,
	uint32 cple_ring_id, uint16 wi_size,
	uint32 d2h_ring_idx)
{
	uint32 cpl_ring_idx = d2h_ring_idx - WL_MSGBUF_D2H_MSGRING_TX_COMPLETE_IDX;
	uint32 block_id = (cple_idx == HWSPC_CPLENG_TX) ? HWSPC_TXCPLE_ID : HWSPC_RXCPLE_ID;

	BCM_REFERENCE(block_id);
	HWSPC_TRACE(("%s %s ring_idx<%u>\n",
		HWSPCce, name, cpl_ring_idx));

	HWSPC_ASSERT(cpl_ring_idx < HWSPC_CPLENG_TOT);
	HWSPC_ASSERT(cple_idx == cpl_ring_idx);

	// Select physical or virtual register base depending on config
	if (dev->has_d3_iface || HWSPC_BLK_IS_VIRT(dev, block_id)) {
		cple->blk_regs = HWSPC_DEV_BLK_REGS(dev, block_id);
		HWSPC_ASSERT(cple->blk_regs != NULL);
	}

	// Complete initializing CplE SW context
	cple->cpl_ring_idx = cpl_ring_idx;
	cple->wi_size = wi_size;

	// Allocate sublist pool array
	cple->sublist_array = (hwspc_cple_sublist_t *)MALLOCZ(dev->osh,
		HWSPC_CPLE_SUBLIST_POOL_SIZE * sizeof(hwspc_cple_sublist_t));
	if (cple->sublist_array == NULL) {
		HWSPC_ERROR(("%s %s failed to allocate sublist array\n",
			HWSPCce, name));
		return cple;
	}

	dll_init(&cple->sublist_list);
	dll_init(&cple->free_sublist);

	return cple;

} // _hwspc_cple_attach

static void
_hwspc_cple_sublists_reset_all(hwspc_cple_t *cple)
{
	int sublist_idx;
	hwspc_cple_sublist_t *sublist;

	dll_init(&cple->sublist_list);
	dll_init(&cple->free_sublist);

	for (sublist_idx = 0; sublist_idx < HWSPC_CPLE_SUBLIST_POOL_SIZE; sublist_idx++) {
		sublist = &cple->sublist_array[sublist_idx];
		sublist->head = NULL;
		sublist->tail = NULL;
		sublist->pdu_count = 0;
		sublist->sdu_count = 0;
		sublist->resp_wi_cnt = 0;
		dll_init(&sublist->node);
		dll_append(&cple->free_sublist, &sublist->node);
	}
	cple->active_sublist = NULL;

#if defined(HWSPC_DUMP)
	cple->tot_pending_pdu_cnt = 0;
	cple->tot_pending_sdu_cnt = 0;
	cple->tot_pending_pdu_hwm = 0;
	cple->tot_pending_sdu_hwm = 0;
#endif
}

/*
 * -----------------------------------------------------------------------------
 * Section: HWSPC2b RxCplE and HWSPC4b TxCplE completion engines
 * -----------------------------------------------------------------------------
 */
void // HWSPCce: Cleanup/Free resources used by HWSPC2b and HWSPC4b CpleEng blocks
BCMATTACHFN(hwspc_cpleng_detach)(hwspc_cpleng_t *cpleng)
{
	hwspc_dev_t *dev;

	if (cpleng == (hwspc_cpleng_t *)NULL)
		return;

	// Audit pre-conditions
	dev = HWSPC_DEV(cpleng);

	HWSPC_TXCPLE_EXPR(_hwspc_cple_detach(dev, HWSPC_CPLENG_TX));
	HWSPC_RXCPLE_EXPR(_hwspc_cple_detach(dev, HWSPC_CPLENG_RX));

	if (cpleng->cplintr) {
		MFREE(dev->osh, cpleng->cplintr,
			HWSPC_CPLENG_QUEUES_MAX * sizeof(hwspc_cplintr_t));
		cpleng->cplintr = NULL;
	}
} // hwspc_cpleng_detach

hwspc_cpleng_t * // HWSPCce: Allocate resources for HWSPC2b and HWSPC4b cpleng blocks
BCMATTACHFN(hwspc_cpleng_attach)(hwspc_dev_t *dev)
{
	hwspc_cple_t *cple;
	hwspc_cpleng_t *cpleng;
	hwspc_cplintr_t *cplintr = NULL;

	// Audit pre-conditions
	HWSPC_DEV_AUDIT(dev);

	cpleng = &dev->cpleng;

#ifdef HWSPC_TXCPLE_BUILD
	{
		int txcpl_wi_size = HWSPC_TXCPLE_CWI_BYTES;

		HWSPC_ASSERT(sizeof(hwspc_txcple_cwi_t) == HWSPC_TXCPLE_CWI_BYTES);

		cple = _hwspc_cple_attach(dev, "TXC", &cpleng->txcple, HWSPC_CPLENG_TX,
				WL_MSGBUF_D2H_COMMON_TXCMPL, txcpl_wi_size,
				WL_MSGBUF_D2H_RING_IDX(WL_MSGBUF_D2H_COMMON_TXCMPL));
		if (cple == (NULL)) {
			HWSPC_ERROR(("%s TXCPLE attach failure\n", HWSPC4b));
			goto failure;
		}
	}
#endif /* HWSPC_TXCPLE_BUILD */

#ifdef HWSPC_RXCPLE_BUILD
	{
		int rxcpl_wi_size = HWSPC_RXCPLE_CWI_BYTES;

		HWSPC_ASSERT(sizeof(hwspc_rxcple_cwi_t) == HWSPC_RXCPLE_CWI_BYTES);

		cple = _hwspc_cple_attach(dev, "RXC", &cpleng->rxcple, HWSPC_CPLENG_RX,
				WL_MSGBUF_D2H_COMMON_RXCMPL, rxcpl_wi_size,
				WL_MSGBUF_D2H_RING_IDX(WL_MSGBUF_D2H_COMMON_RXCMPL));
		if (cple == (NULL)) {
			HWSPC_ERROR(("%s RXCPLE attach failure\n", HWSPC2b));
			goto failure;
		}
	}
#endif /* HWSPC_RXCPLE_BUILD */

	if (cpleng->txcple.blk_regs || cpleng->rxcple.blk_regs) {
		cplintr = MALLOCZ(dev->osh,
			HWSPC_CPLENG_QUEUES_MAX * sizeof(hwspc_cplintr_t));
		if (cplintr == NULL) {
			HWSPC_ERROR(("%s cplintr alloc failure\n", HWSPCce));
			goto failure;
		}
		// Store per-cple CPLE interrupt register addresses for hwa_sw_doorbell_request()
		// Use each cple's blk_regs so HYBR_MODEL routes to vregs when the block is in SOUP
#ifdef HWSPC_TXCPLE_BUILD
		if (cpleng->txcple.blk_regs) {
			cplintr[0].addrlo = &cpleng->txcple.blk_regs->common.cplr0intraddrlo;
			cplintr[0].addrhi = &cpleng->txcple.blk_regs->common.cplr0intraddrhi;
			cplintr[0].val    = &cpleng->txcple.blk_regs->common.cplr0intrval;
		}
#endif /* HWSPC_TXCPLE_BUILD */
#ifdef HWSPC_RXCPLE_BUILD
		if (cpleng->rxcple.blk_regs) {
			cplintr[1].addrlo = &cpleng->rxcple.blk_regs->common.cplr1intraddrlo;
			cplintr[1].addrhi = &cpleng->rxcple.blk_regs->common.cplr1intraddrhi;
			cplintr[1].val    = &cpleng->rxcple.blk_regs->common.cplr1intrval;
		}
#endif /* HWSPC_RXCPLE_BUILD */
	}

	cpleng->cplintr = cplintr;

	return cpleng;

failure:
	hwspc_cpleng_detach(cpleng);
	HWSPC_WARN(("%s attach failure\n", HWSPCce));

	return ((hwspc_cpleng_t *)NULL);

} // hwspc_cpleng_attach

int // HWSPC2b and HWSPC4b: Allocate resources configuration
hwspc_cpleng_preinit(hwspc_cpleng_t *cpleng)
{
	uint32 val32;
	uint32 cple_ring_id;
	hwspc_dev_t *dev;
	hwspc_cple_t *cple;
	wl_msgbuf_ring_t *ring;
	wl_dma_buf_t *dma_buf;
	dmaaddr_t pa;
	hwspc_regs_t *regs;

	// Audit pre-conditions
	dev = HWSPC_DEV(cpleng);

	// setup locals
	// program common regs for cpleng with the priority:
	// 1. phys regs if HW D3 exists, SOUP sync config from phys regs
	// 2. virt regs if no HW D3, SOUP uses virt regs directly
	// 3. Otherwise don't program common regs for cpleng
	regs = dev->has_d3_iface ? dev->regs : HWSPC_CPLENG_ANY_VIRT(dev) ? dev->vregs : NULL;

#ifdef HWSPC_TXCPLE_BUILD
	ASSERT(cpleng->txcple.cpl_ring_idx == HWSPC_CPLENG_TX);
	cple = &cpleng->txcple;
	cple_ring_id = WL_MSGBUF_D2H_COMMON_TXCMPL;

	/* Get the dma ring buffer */
	ring = wl_msgbuf_cmnring_get(dev->wl, cple_ring_id);
	cple->ring_depth = ring->max_items;
	dma_buf = &ring->dma_buf;
	PHYSADDR64LOSET(cple->ring_addr, PHYSADDRLO(dma_buf->pa));
	PHYSADDR64HISET(cple->ring_addr, PHYSADDRHI(dma_buf->pa));

	/* Config TxCple ring (Ring0) base addresses and depth via per-block regs */
	if (cple->blk_regs) {
		val32 = PHYSADDR64LO(cple->ring_addr);
		HWSPC_WR_REG_NAME(dev, HWSPCce, cple->blk_regs, cpl, cpl_ring0_base_lo, val32);
		val32 = PHYSADDR64HI(cple->ring_addr) | dev->pcie_dma_h32;
		HWSPC_WR_REG_NAME(dev, HWSPCce, cple->blk_regs, cpl, cpl_ring0_base_hi, val32);
		val32 = cple->ring_depth;
		HWSPC_WR_REG_NAME(dev, HWSPCce, cple->blk_regs, cpl, cpl_ring0_depth, val32);
	}

	wl_msgbuf_dma_indx_buf_get(dev->wl, D2H_DMA_INDX_WR_UPD,
		cple_ring_id, &pa);
	PHYSADDR64LOSET(cple->dma_index_wr, PHYSADDRLO(pa));
	PHYSADDR64HISET(cple->dma_index_wr, PHYSADDRHI(pa));

	_hwspc_cple_sublists_reset_all(cple);
#endif /* HWSPC_TXCPLE_BUILD */

#ifdef HWSPC_RXCPLE_BUILD
	cple = &cpleng->rxcple;
	cple_ring_id = WL_MSGBUF_D2H_COMMON_RXCMPL;

	/* Get the dma ring buffer */
	ring = wl_msgbuf_cmnring_get(dev->wl, cple_ring_id);
	cple->ring_depth = ring->max_items;
	dma_buf = &ring->dma_buf;
	PHYSADDR64LOSET(cple->ring_addr, PHYSADDRLO(dma_buf->pa));
	PHYSADDR64HISET(cple->ring_addr, PHYSADDRHI(dma_buf->pa));

	/* Config RxCple ring (Ring1) base addresses and depth via per-block regs */
	if (cple->blk_regs) {
		val32 = PHYSADDR64LO(cple->ring_addr);
		HWSPC_WR_REG_NAME(dev, HWSPCce, cple->blk_regs, cpl, cpl_ring1_base_lo, val32);
		val32 = PHYSADDR64HI(cple->ring_addr) | dev->pcie_dma_h32;
		HWSPC_WR_REG_NAME(dev, HWSPCce, cple->blk_regs, cpl, cpl_ring1_base_hi, val32);
		val32 = cple->ring_depth;
		HWSPC_WR_REG_NAME(dev, HWSPCce, cple->blk_regs, cpl, cpl_ring1_depth, val32);
	}

	/* Get write index buffer address */
	wl_msgbuf_dma_indx_buf_get(dev->wl, D2H_DMA_INDX_WR_UPD,
		cple_ring_id, &pa);
	PHYSADDR64LOSET(cple->dma_index_wr, PHYSADDRLO(pa));
	PHYSADDR64HISET(cple->dma_index_wr, PHYSADDRHI(pa));

	_hwspc_cple_sublists_reset_all(cple);
#endif /* HWSPC_RXCPLE_BUILD */

	/* Contiguous dma index buffers are assumed, so we only need to configure
	 * the dma index buffer for TxCple.
	 */
	wl_msgbuf_dma_indx_buf_get(dev->wl, D2H_DMA_INDX_WR_UPD,
		WL_MSGBUF_D2H_COMMON_TXCMPL, &pa);
	if (regs) {
		val32 = PHYSADDRLO(pa);
		HWSPC_WR_REG_NAME(dev, HWSPCce, regs, cpl, host_wridx_addr_lo, val32);
		val32 = PHYSADDRHI(pa) | dev->pcie_dma_h32;
		HWSPC_WR_REG_NAME(dev, HWSPCce, regs, cpl, host_wridx_addr_hi, val32);
	}

#if defined(HWSPC_RXCPLE_BUILD)
	HWSPC_ASSERT((PHYSADDRLO(pa) + wl_msgbuf_dma_indx_size(dev->wl)) ==
		PHYSADDR64LO(cpleng->rxcple.dma_index_wr));
#endif /* HWSPC_RXCPLE_BUILD */

	return HWSPC_SUCCESS;

} // hwspc_cpleng_preinit

int // HWSPC2b and HWSPC4b configuration and initialization
hwspc_cpleng_init(hwspc_cpleng_t *cpleng)
{
	uint32 val32;
	uint32 cpl_cfg_val32 = 0U;
	hwspc_dev_t *dev;
	hwspc_regs_t *regs;
	uint32 rw_index_size;
#ifdef HWSPC_RXCPLE_BUILD
	uint8 data_offset;
#endif

	// Audit pre-conditions
	dev = HWSPC_DEV(cpleng);

	/* Sync cached_rd_idx from indices array */
#ifdef HWSPC_TXCPLE_BUILD
	cpleng->txcple.cached_rd_idx = wl_msgbuf_dma_indx_get(dev->wl,
		D2H_DMA_INDX_RD_UPD, WL_MSGBUF_D2H_COMMON_TXCMPL);
#endif /* HWSPC_TXCPLE_BUILD */
#ifdef HWSPC_RXCPLE_BUILD
	cpleng->rxcple.cached_rd_idx = wl_msgbuf_dma_indx_get(dev->wl,
		D2H_DMA_INDX_RD_UPD, WL_MSGBUF_D2H_COMMON_RXCMPL);
#endif /* HWSPC_RXCPLE_BUILD */

	// Check initialization.
	if (dev->inited)
		return HWSPC_SUCCESS;

#ifdef HWSPC_TXCPLE_BUILD
	ASSERT(cpleng->txcple.cpl_ring_idx == HWSPC_CPLENG_TX);

	cpleng->txcple.assist_enables = HWSPC_ASSIST_EN_AGGR;
	if (dev->pvmap_enab) {
		cpleng->txcple.assist_enables |= HWSPC_ASSIST_EN_PVMAP;
	}
	if (dev->d3_cpu_format_enab) {
		cpleng->txcple.assist_enables |= HWSPC_ASSIST_EN_CPU_FORMAT;
	}
	//cpleng->txcple.assist_enables |= HWSPC_ASSIST_STATS.
#endif /* HWSPC_TXCPLE_BUILD */

#ifdef HWSPC_RXCPLE_BUILD
	ASSERT(cpleng->rxcple.cpl_ring_idx == HWSPC_CPLENG_RX);

	cpleng->rxcple.assist_enables = HWSPC_ASSIST_EN_AGGR | HWSPC_ASSIST_EN_PVMAP;

	if (dev->d3_cpu_format_enab) {
		cpleng->rxcple.assist_enables |= HWSPC_ASSIST_EN_CPU_FORMAT;
	}
	//cpleng->rxcple.assist_enables |= HWSPC_ASSIST_STATS.
#endif /* HWSPC_RXCPLE_BUILD */

	// Setup locals
	// 1. phys regs if HW D3 exists, SOUP sync config from phys regs
	// 2. virt regs if no HW D3, SOUP uses virt regs directly
	// 3. Otherwise don't program common regs for cpleng
	regs = dev->has_d3_iface ? dev->regs : HWSPC_CPLENG_ANY_VIRT(dev) ? dev->vregs : NULL;
	if (regs == NULL) {
		return HWSPC_SUCCESS;
	}

	val32 = (0U
		// PCIE as Src/Dest: NotPcie = 0, Coh = host, AddrExt = 0
		// | BCM_SBIT(HWSPC_CPL_DMA_DESC_TEMPLATE_CPL_DMAWKBDESCTEMPLATENOTPCIE)
		| BCM_SBF(dev->host_coherency,
		          HWSPC_CPL_DMA_DESC_TEMPLATE_CPL_DMAWKBDESCTEMPLATECOHERENT)
		| BCM_SBF(0U, HWSPC_CPL_DMA_DESC_TEMPLATE_CPL_DMAWKBDESCTEMPLATEADDREXT)
		// | BCM_SBIT(HWSPC_CPL_DMA_DESC_TEMPLATE_CPL_DMAWIDESCTEMPLATENOTPCIE)
		| BCM_SBF(dev->host_coherency,
		          HWSPC_CPL_DMA_DESC_TEMPLATE_CPL_DMAWIDESCTEMPLATECOHERENT)
		| BCM_SBF(0U,
		          HWSPC_CPL_DMA_DESC_TEMPLATE_CPL_DMAWIPCIEDESCTEMPLATEADDREXT)
		| BCM_SBF(0U,
		          HWSPC_CPL_DMA_DESC_TEMPLATE_CPL_DMAWKBDESCTEMPLATEWAITCOMP)
		| BCM_SBF(0U,
		          HWSPC_CPL_DMA_DESC_TEMPLATE_CPL_DMAWIDESCTEMPLATEWAITCOMP)
		| 0U);
	HWSPC_WR_REG_NAME(dev, HWSPCce, regs, cpl, dma_desc_template_cpl, val32);

#ifdef HWSPC_RXCPLE_BUILD
	data_offset = wl_rxcpl_get_data_offset((void *)dev->wlc);

	cpl_cfg_val32 = (0U
		// | BCM_SBIT(HWSPC_CPL_CPL_CFG_RXDATAOFFSETCTL)
		| BCM_SBF(data_offset, HWSPC_CPL_CPL_CFG_RXCWIDATAOFFSET)
		| 0U);

	if (dev->rxcmpl_v2_enab) {
		cpl_cfg_val32 |= BCM_SBIT(HWSPC_CPL_CPL_CFG_RXCMPLV2);
	}
#endif /* HWSPC_RXCPLE_BUILD */

	rw_index_size = wl_msgbuf_dma_indx_size(dev->wl);
	if (rw_index_size != sizeof(uint32)) {
		HWSPC_ASSERT(rw_index_size == sizeof(uint16));

		cpl_cfg_val32 |= BCM_SBIT(HWSPC_CPL_CPL_CFG_WRITEINDEXSIZE);
	}
	HWSPC_WR_REG_NAME(dev, HWSPCce, regs, cpl, cpl_cfg, cpl_cfg_val32);

	return HWSPC_SUCCESS;

} // hwspc_cpleng_init

#if defined(HWSPC_DUMP)
/* Decrement pending PDU/SDU counters.
 * Uses HWSPC_ASSERT to catch tracking mismatches in development/lab testing,
 * while retaining defensive clamping to prevent counter wrap-around in production.
 */
static INLINE void
hwspc_cple_pending_cnt_dec(hwspc_cple_t *cple, uint32 pdu_count, uint32 sdu_count)
{
	HWSPC_ASSERT(cple->tot_pending_pdu_cnt >= pdu_count);
	HWSPC_ASSERT(cple->tot_pending_sdu_cnt >= sdu_count);

	if (cple->tot_pending_pdu_cnt >= pdu_count) {
		cple->tot_pending_pdu_cnt -= pdu_count;
	} else {
		cple->tot_pending_pdu_cnt = 0;
	}

	if (cple->tot_pending_sdu_cnt >= sdu_count) {
		cple->tot_pending_sdu_cnt -= sdu_count;
	} else {
		cple->tot_pending_sdu_cnt = 0;
	}
}
#endif /* HWSPC_DUMP */

static uint32
_hwspc_cple_sublist_list_pdu_cnt(hwspc_cple_t *cple)
{
	dll_t *node_p;
	hwspc_cple_sublist_t *sublist;
	uint32 total = 0;

	for (node_p = dll_head_p(&cple->sublist_list); !dll_end(&cple->sublist_list, node_p);
			node_p = dll_next_p(node_p)) {
		sublist = CONTAINEROF(node_p, hwspc_cple_sublist_t, node);
		total += sublist->pdu_count;
	}
	return total;
}

static void
hwspc_cple_sublists_check_empty(hwspc_cple_t *cple, bool is_tx)
{
	uint32 pdu_found = _hwspc_cple_sublist_list_pdu_cnt(cple);

	if (pdu_found) {
		HWSPC_ERROR(("%s %s teardown: pdu<%u> unexpectedly still in sublist_list\n",
			HWSPCce, is_tx ? "Tx" : "Rx", pdu_found));
		HWSPC_ASSERT(0);
	}

#if defined(HWSPC_DUMP)
	if (cple->tot_pending_pdu_cnt || cple->tot_pending_sdu_cnt) {
		HWSPC_ERROR(("%s %s teardown: pdu<%u> sdu<%u> still in flight, "
			"awaiting completion notify\n",
			HWSPCce, is_tx ? "Tx" : "Rx",
			cple->tot_pending_pdu_cnt, cple->tot_pending_sdu_cnt));
	}
#endif
}

void
hwspc_cpleng_deinit(hwspc_cpleng_t *cpleng)
{
	hwspc_cple_sublists_check_empty(&cpleng->txcple, TRUE);
	hwspc_cple_sublists_check_empty(&cpleng->rxcple, FALSE);
}

#if defined(BCMDBG) || defined(HWSPC_DUMP)
static void
hwspc_cple_sublist_dump(hwspc_cple_t *cple, struct bcmstrbuf *b)
{
	hwspc_cple_sublist_t *first_sublist, *active_sublist;

	first_sublist = NULL;
	active_sublist = cple->active_sublist;

	if (!dll_empty(&cple->sublist_list)) {
		first_sublist = CONTAINEROF(dll_head_p(&cple->sublist_list),
			hwspc_cple_sublist_t, node);
	}

	HWSPC_STATS_EXPR({
		HWSPC_BPRINT(b, "%s   sublist_pdu_hwm=%u sublist_sdu_hwm=%u\n",
			HWSPCce, cple->sublist_pdu_hwm, cple->sublist_sdu_hwm);
		HWSPC_BPRINT(b, "%s   sublist: inuse=%u, max_inuse=%u, rqst_fail=%u\n",
			HWSPCce, cple->sublist_inuse, cple->sublist_inuse_hwm, cple->rqst_fail);
	});

#if defined(HWSPC_DUMP)
	HWSPC_BPRINT(b, "%s  In all sublists, pending: Tot pdus=%u, Total sdu=%u "
			"(HWM: pdu=%u, sdu=%u)\n",
			HWSPCce, cple->tot_pending_pdu_cnt, cple->tot_pending_sdu_cnt,
			cple->tot_pending_pdu_hwm, cple->tot_pending_sdu_hwm);
#endif

	if (first_sublist != NULL) {
		HWSPC_BPRINT(b, "%s   first sublist: ptr=%p, pdu=%u, sdu=%u\n",
			HWSPCce, first_sublist, first_sublist->pdu_count,
			first_sublist->sdu_count);
	}

	if (active_sublist != NULL) {
		HWSPC_BPRINT(b, "%s   active sublist: ptr=%p, pdu=%u, sdu=%u\n",
			HWSPCce, active_sublist, active_sublist->pdu_count,
			active_sublist->sdu_count);
	}
}

void // Dump software state for HWSPC2b and HWSPC4b blocks
hwspc_cpleng_dump(hwspc_cpleng_t *cpleng, struct bcmstrbuf *b, bool verbose,
	bool dump_regs)
{
	hwspc_dev_t *dev;

	dev = HWSPC_DEV(cpleng);

#ifdef HWSPC_TXCPLE_BUILD
	HWSPC_BPRINT(b, "%s TxCple: fifo_wr_idx=%u cached_rd_idx=%u\n",
		HWSPCce, cpleng->txcple.fifo_wr_idx, cpleng->txcple.cached_rd_idx);
	hwspc_cple_sublist_dump(&cpleng->txcple, b);
#endif /* HWSPC_TXCPLE_BUILD */

#ifdef HWSPC_RXCPLE_BUILD
	HWSPC_BPRINT(b, "%s RxCple: fifo_wr_idx=%u cached_rd_idx=%u RCH %u\n",
		HWSPCce, cpleng->rxcple.fifo_wr_idx, cpleng->rxcple.cached_rd_idx,
		dev->rch_enab);
	hwspc_cple_sublist_dump(&cpleng->rxcple, b);
#endif /* HWSPC_RXCPLE_BUILD */

#if defined(WLTEST) || defined(HWSPC_DUMP)
	if (dump_regs == TRUE) {
		hwspc_cpleng_regs_dump(cpleng, b);
	}
#endif
} // hwspc_cpleng_dump

#if defined(WLTEST) || defined(HWSPC_DUMP)
void // Dump HWSPC registers for HWSPC2b and HWSPC4b blocks
hwspc_cpleng_regs_dump(hwspc_cpleng_t *cpleng, struct bcmstrbuf *b)
{
	hwspc_dev_t *dev;
	hwspc_regs_t *regs;

	dev = HWSPC_DEV(cpleng);

	if (!dev->has_d3_iface && !HWSPC_CPLENG_ANY_VIRT(dev)) {
		return;
	}

#ifdef HWSPC_TXCPLE_BUILD
	regs = cpleng->txcple.blk_regs;
	if (regs != NULL) {
		HWSPC_BPRINT(b, "%s registers[%p] offset[0x%04x] (%s)\n",
			HWSPC4b, &regs->cpl, (uint32)OFFSETOF(hwspc_regs_t, cpl),
			HWSPC_BLK_IS_VIRT(dev, HWSPC_TXCPLE_ID) ? "vregs" : "regs");

		HWSPC_BPR_BLK_REG(b, regs, cpl, cpl_ring0_base_lo);
		HWSPC_BPR_BLK_REG(b, regs, cpl, cpl_ring0_base_hi);
		HWSPC_BPR_BLK_REG(b, regs, cpl, cpl_ring0_depth);
		HWSPC_BPR_BLK_REG(b, regs, cpl, cpl_ring0_wridx);

		HWSPC_BPR_BLK_REG(b, regs, common, cplr0intraddr_lo);
		HWSPC_BPR_BLK_REG(b, regs, common, cplr0intraddr_hi);
		HWSPC_BPR_BLK_REG(b, regs, common, cplr0intrval);
	}
#endif /* HWSPC_TXCPLE_BUILD */

#ifdef HWSPC_RXCPLE_BUILD
	regs = cpleng->rxcple.blk_regs;
	if (regs != NULL) {
		HWSPC_BPRINT(b, "%s registers[%p] offset[0x%04x] (%s)\n",
			HWSPC2b, &regs->cpl, (uint32)OFFSETOF(hwspc_regs_t, cpl),
			HWSPC_BLK_IS_VIRT(dev, HWSPC_RXCPLE_ID) ? "vregs" : "regs");

		HWSPC_BPR_BLK_REG(b, regs, cpl, cpl_ring1_base_lo);
		HWSPC_BPR_BLK_REG(b, regs, cpl, cpl_ring1_base_hi);
		HWSPC_BPR_BLK_REG(b, regs, cpl, cpl_ring1_depth);
		HWSPC_BPR_BLK_REG(b, regs, cpl, cpl_ring1_wridx);

		HWSPC_BPR_BLK_REG(b, regs, common, cplr1intraddr_lo);
		HWSPC_BPR_BLK_REG(b, regs, common, cplr1intraddr_hi);
		HWSPC_BPR_BLK_REG(b, regs, common, cplr1intrval);
	}
#endif /* HWSPC_RXCPLE_BUILD */

	/* Some common registers are shared by TXCPLE and RXCPLE, not routed via a
	 * per-block blk_regs. On a chip with no physical D3 interface HW at all
	 * (e.g. 6775), dev->regs must never be touched - dump vregs instead.
	 */
	regs = dev->has_d3_iface ? dev->regs : dev->vregs;
	HWSPC_ASSERT(regs != NULL);

	HWSPC_BPRINT(b, "%s shared registers[%p] (%s)\n", HWSPCce, &regs->cpl,
		dev->has_d3_iface ? "regs" : "vregs");

	HWSPC_BPR_BLK_REG(b, regs, cpl, cpl_cfg);
	HWSPC_BPR_BLK_REG(b, regs, cpl, dma_desc_template_cpl);
	HWSPC_BPR_BLK_REG(b, regs, cpl, ce_sts);
	HWSPC_BPR_BLK_REG(b, regs, cpl, host_wridx_addr_lo);
	HWSPC_BPR_BLK_REG(b, regs, cpl, host_wridx_addr_hi);

	HWSPC_BPR_BLK_REG(b, regs, common, rch_dma_dbg);
	HWSPC_BPR_BLK_REG(b, regs, common, rch_config);
	HWSPC_BPR_BLK_REG(b, regs, common, rch_dma_ctrl);
	HWSPC_BPR_BLK_REG(b, regs, common, rch_dbg_code10);
	HWSPC_BPR_BLK_REG(b, regs, common, rch_dbg_code32);
	HWSPC_BPR_BLK_REG(b, regs, common, rch_dma_ctrl1);

	HWSPC_BPR_BLK_REG(b, regs, common, intr_control);
	HWSPC_BPR_BLK_REG(b, regs, common, intr_status);
} // hwspc_cpleng_regs_dump

#endif
#endif /* BCMDBG */

// Get a sublist from the free pool
static INLINE hwspc_cple_sublist_t *
hwspc_cple_sublist_alloc(hwspc_cple_t *cple)
{
	hwspc_cple_sublist_t *sublist;
	dll_t *node;

	if (dll_empty(&cple->free_sublist)) {
		HWSPC_TRACE(("%s %s free sublist pool exhausted\n",
			HWSPCce, cple->cpl_ring_idx == HWSPC_CPLENG_TX ? "Tx" : "Rx"));
		return NULL;
	}

	node = dll_head_p(&cple->free_sublist);
	sublist = CONTAINEROF(node, hwspc_cple_sublist_t, node);
	dll_delete(node);

	HWSPC_STATS_EXPR({
		cple->sublist_inuse++;
		if (cple->sublist_inuse > cple->sublist_inuse_hwm) {
			cple->sublist_inuse_hwm = cple->sublist_inuse;
		}
	});

	return sublist;
}

// Return a sublist to the free pool
static INLINE void
hwspc_cple_sublist_free(hwspc_cple_t *cple, hwspc_cple_sublist_t *sublist)
{
	sublist->head = sublist->tail = NULL;
	sublist->pdu_count = 0;
	sublist->sdu_count = 0;
	sublist->resp_wi_cnt = 0;

	dll_append(&cple->free_sublist, &sublist->node);

	HWSPC_STATS_EXPR({
		HWSPC_ASSERT(cple->sublist_inuse > 0);
		cple->sublist_inuse--;
	});
}

// Get or create active sublist for adding packets
static INLINE hwspc_cple_sublist_t *
hwspc_cple_get_active_sublist(hwspc_dev_t *dev, hwspc_cple_t *cple,
	uint16 new_segments)
{
	hwspc_cple_sublist_t *sublist;
	uint16 max_sdu_per_sublist = (cple->ring_depth >> 1) - 1;

	// Get current active sublist or create new one
	sublist = cple->active_sublist;
	if ((sublist == NULL) ||
		(sublist->sdu_count + new_segments > max_sdu_per_sublist)) {
		// Allocate new sublist from pool
		sublist = hwspc_cple_sublist_alloc(cple);
		if (sublist == NULL) {
			HWSPC_TRACE(("%s %s failed to allocate sublist from pool\n",
				HWSPCce, (cple->cpl_ring_idx == HWSPC_CPLENG_TX) ? "Tx" : "Rx"));
			return NULL;
		}
		dll_append(&cple->sublist_list, &sublist->node);
		cple->active_sublist = sublist;
	}

	return sublist;
}

static INLINE void // Add a PDU to the PktLIST
hwspc_cple_pkt_add(hwspc_dev_t *dev, hwspc_cpleng_idx_t cple_idx, void *pkt)
{
	hwspc_cpleng_t *cpleng = &dev->cpleng;
	hwspc_cple_t *cple;
	hwspc_cple_sublist_t *sublist;
	uint16 new_segments;
	uint32 resp_wi_cnt = 0;

	// Setup locals
	new_segments = pkttotsegcnt(dev->osh, pkt);

	if (cple_idx == HWSPC_CPLENG_TX) {
		cple = &cpleng->txcple;
		/* Generate WI for each frags */
		resp_wi_cnt = new_segments;
	} else {
		cple = &cpleng->rxcple;
		/* HW should generate only one WI if RCH WKB,
		 * otherwise generate for each frags
		 */
		if (PKTISRCH(dev->osh, pkt)) {
			resp_wi_cnt++;
		} else {
			resp_wi_cnt = new_segments;
		}
	}
	if (dev->cpleng_teardown) {
		/* Not expected to hit in practice now that hwspc_cple_flush() drains
		 * everything before this flag is set.
		 */
		HWSPC_ERROR(("%s unit<%d>: %s cple not ready, pkt leaked\n",
			HWSPCce, dev->unit, (cple_idx == HWSPC_CPLENG_TX) ? "TX" : "RX"));
		HWSPC_ASSERT(0);
		return;
	}
	if (new_segments > cple->ring_depth) {
		HWSPC_ERROR(("%s %s packet too large: new_segments %u > ring_depth %u\n",
			HWSPCce, (cple_idx == HWSPC_CPLENG_TX) ? "Tx" : "Rx",
			new_segments, cple->ring_depth));
		HWSPC_ASSERT(0);
		return;
	}

#if defined(HWSPC_DUMP)
	cple->tot_pending_pdu_cnt++;
	cple->tot_pending_sdu_cnt += new_segments;
	if (cple->tot_pending_pdu_cnt > cple->tot_pending_pdu_hwm) {
		cple->tot_pending_pdu_hwm = cple->tot_pending_pdu_cnt;
	}
	if (cple->tot_pending_sdu_cnt > cple->tot_pending_sdu_hwm) {
		cple->tot_pending_sdu_hwm = cple->tot_pending_sdu_cnt;
	}
#endif

	// Get or create active sublist; if pool exhausted use current active_sublist
	// (may exceed ring_depth-1; hwspc_cple_request will send in chunks that fit)
	sublist = hwspc_cple_get_active_sublist(dev, cple, new_segments);
	if (sublist == NULL) {
		sublist = cple->active_sublist;
		HWSPC_ASSERT(sublist != NULL);
	}

	// Add packet to the active sublist
	if (sublist->pdu_count == 0) {
		HWSPC_ASSERT(sublist->head == NULL);
		HWSPC_ASSERT(sublist->tail == NULL);
		sublist->head = sublist->tail = pkt;
	} else {
		HWSPC_ASSERT(sublist->head != NULL);
		PKTSETLINK(sublist->tail, pkt);
		sublist->tail = pkt;
	}
	sublist->pdu_count++;
	sublist->sdu_count += new_segments;

	sublist->resp_wi_cnt += resp_wi_cnt;

	HWSPC_STATS_EXPR({
		if (sublist->pdu_count > cple->sublist_pdu_hwm) {
			cple->sublist_pdu_hwm = sublist->pdu_count;
		}
		if (sublist->sdu_count > cple->sublist_sdu_hwm) {
			cple->sublist_sdu_hwm = sublist->sdu_count;
		}
	});
}

// Remove and free the sublist
static INLINE void
hwspc_cple_sublist_remove_and_free(hwspc_dev_t *dev, hwspc_cple_t *cple,
	hwspc_cple_sublist_t *sublist)
{
	HWSPC_ASSERT(!dll_empty(&cple->sublist_list));

	// If this was the active sublist, keep it as active_sublist (reuse it)
	if (cple->active_sublist == sublist) {
		sublist->head = sublist->tail = NULL;
		sublist->pdu_count = 0;
		sublist->sdu_count = 0;
		sublist->resp_wi_cnt = 0;
		// Keep it as active_sublist
		return;
	}

	dll_delete(&sublist->node);
	// Return to free pool instead of freeing
	hwspc_cple_sublist_free(cple, sublist);
}

static INLINE int // SPC-OUT TXCPLE/RXCPLE
hwspc_cple_request(struct hwspc_dev *dev, hwspc_cple_t *cple,
	hwspc_cpleng_idx_t cple_idx)
{
	uint8	trans;
	uint16	fifo_id;
	int	trans_id = HWSPC_FAILURE;
	pv64_t	pktlist_head;
	pv64_t	pktlist_tail;
	hwspc_out_rqst_d3_cple_t rqst;
	uint16  rd_idx, ring_avail, real_ring_avail;
	hwspc_cple_sublist_t *sublist;
	bool    spc_ring_full = FALSE;
	pv64_t  req_head, req_tail;
	uint16  req_pdu_count, req_sdu_count, req_wi_cnt;
	bool    partial_send = FALSE;
	void    *remainder_head = NULL;
	uint32  block_id = 0;
	bool	is_virt_blk;
#if defined(HWSPC_6721B0_WAR)
	bool    wrap_war = FALSE;
#endif /* HWSPC_6721B0_WAR */

	HWSPC_ASSERT(!dll_empty(&cple->sublist_list));

	// Get first sublist to flush
	sublist = CONTAINEROF(dll_head_p(&cple->sublist_list),
		hwspc_cple_sublist_t, node);
	if (sublist->pdu_count == 0) {
		trans_id = HWSPC_SUCCESS;
		goto done;
	}

	// Setup locals
	if (cple_idx == HWSPC_CPLENG_TX) {
		HWSPC_ASSERT(cple == &dev->cpleng.txcple);
		fifo_id = HWSPC_CPLENG_TX;
		trans = HWSPC_TRANS_CMD_TXCPLE;
		block_id = HWSPC_TXCPLE_ID;
	} else {
		HWSPC_ASSERT(cple == &dev->cpleng.rxcple);
		fifo_id = HWSPC_CPLENG_RX;
		trans = HWSPC_TRANS_CMD_RXCPLE;
		block_id = HWSPC_RXCPLE_ID;
	}

	is_virt_blk = HWSPC_BLK_IS_VIRT(dev, block_id);
#if defined(HWSPC_6721B0_WAR)
	wrap_war = HWSPCREV_LT(dev->corerev, 139) && !is_virt_blk;
#endif /* HWSPC_6721B0_WAR */

	/* Use cached rd_idx first; sync from indices array only when room is insufficient */
	rd_idx = cple->cached_rd_idx;
	real_ring_avail = WRITE_SPACE_AVAIL(rd_idx, cple->fifo_wr_idx, cple->ring_depth);
	if (real_ring_avail < sublist->sdu_count) {
		if (cple_idx == HWSPC_CPLENG_TX) {
			rd_idx = wl_msgbuf_dma_indx_get(dev->wl,
				D2H_DMA_INDX_RD_UPD, WL_MSGBUF_D2H_COMMON_TXCMPL);
		} else {
			rd_idx = wl_msgbuf_dma_indx_get(dev->wl,
				D2H_DMA_INDX_RD_UPD, WL_MSGBUF_D2H_COMMON_RXCMPL);
		}
		cple->cached_rd_idx = rd_idx;
		real_ring_avail = WRITE_SPACE_AVAIL(rd_idx, cple->fifo_wr_idx, cple->ring_depth);
	}

	/* Cap to ring_avail when sublist exceeds it (e.g. active_sublist overflow path) */
	if (real_ring_avail == 0) {
		HWSPC_TRACE(("%s %s ring full\n",
			HWSPCce, (cple_idx == HWSPC_CPLENG_TX) ? "Tx" : "Rx"));
		HWSPC_STATS_EXPR(cple->rqst_fail++);
		goto done;
	}

	ring_avail = real_ring_avail;

#if defined(HWSPC_6721B0_WAR)
	if (wrap_war) {
		ring_avail = MIN(real_ring_avail, cple->ring_depth - cple->fifo_wr_idx);
	}
#endif /* HWSPC_6721B0_WAR */

	if (ring_avail >= sublist->sdu_count) {
		req_head.vptr = sublist->head;
		req_tail.vptr = sublist->tail;
		req_pdu_count = sublist->pdu_count;
		req_sdu_count = sublist->sdu_count;
		req_wi_cnt = sublist->resp_wi_cnt;
	} else {
		/* Send only the first portion that fits (whole PDUs) */
		void *p;
		uint16 acc_sdu = 0, acc_pdu = 0, acc_wi = 0;

		req_head.vptr = sublist->head;
		req_tail.vptr = sublist->head;
		p = sublist->head;
		while (p != NULL) {
			uint16 segs = pkttotsegcnt(dev->osh, p);
			if (acc_sdu + segs > ring_avail) {
				break;
			}
			acc_sdu += segs;
			acc_pdu++;
			if (cple_idx == HWSPC_CPLENG_TX) {
				acc_wi += segs;
			} else {
				acc_wi += PKTISRCH(dev->osh, p) ? 1 : segs;
			}
			req_tail.vptr = p;
			p = PKTLINK(p);
		}
		req_pdu_count = acc_pdu;
		req_sdu_count = acc_sdu;
		req_wi_cnt = acc_wi;
		if (acc_pdu == 0) {
			void *first = sublist->head;
			uint16 first_segs = pkttotsegcnt(dev->osh, first);

#if defined(HWSPC_6721B0_WAR)
			if (wrap_war && (first_segs <= real_ring_avail)) {
				/* First PDU alone doesn't fit before the wrap boundary, but
				 * real_ring_avail (wraparound-inclusive) confirms there's
				 * genuinely enough room for it -- force it through as-is
				 */
				req_tail.vptr = first;
				req_pdu_count = 1;
				req_sdu_count = first_segs;
				if (cple_idx == HWSPC_CPLENG_TX) {
					req_wi_cnt = first_segs;
				} else {
					req_wi_cnt = PKTISRCH(dev->osh, first) ? 1 : first_segs;
				}
				HWSPC_TRACE(("%s %s wrap avoidance: fifo_wr_idx %u ring_avail %u "
					"real_ring_avail %u forcing single pdu (sdu %u) through "
					"the wrap\n",
					HWSPCce, (cple_idx == HWSPC_CPLENG_TX) ? "Tx" : "Rx",
					cple->fifo_wr_idx, ring_avail, real_ring_avail,
					req_sdu_count));
			} else
#endif /* HWSPC_6721B0_WAR */
			{
				/* First PDU alone exceeds ring_avail (and, under wrap_war,
				 * even real_ring_avail) -- cannot send partial PDU
				 */
				HWSPC_TRACE(("%s %s ring_avail %u real_ring_avail %u too small "
					"for first pdu (sdu %u)\n",
					HWSPCce, (cple_idx == HWSPC_CPLENG_TX) ? "Tx" : "Rx",
					ring_avail, real_ring_avail, first_segs));
				HWSPC_STATS_EXPR(cple->rqst_fail++);
				goto done;
			}
		}
		remainder_head = PKTLINK(req_tail.vptr);
		PKTSETLINK(req_tail.vptr, NULL);
		partial_send = (remainder_head != NULL);
		HWSPC_TRACE(("%s %s partial send: sdu_count %u -> req_sdu %u (ring_avail %u)\n",
			HWSPCce, (cple_idx == HWSPC_CPLENG_TX) ? "Tx" : "Rx",
			sublist->sdu_count, req_sdu_count, ring_avail));
	}

	/* Check SPC request ring availability before converting addresses */
	{
		hwspc_ring_t *rqst_ring;
		rqst_ring = hwspc_spc_blk_ring_obj(dev, hwspc_out_rqst_ring, block_id, TRUE);

		if (hwspc_ring_is_full(dev, rqst_ring)) {
			if (!is_virt_blk) {
				/* Sync sw rd index of SPC_OUT req ring */
				hwspc_spc_rqst_ring_rd_upd(dev, hwspc_out_rqst_ring);
				if (hwspc_ring_is_full(dev, rqst_ring)) {
					spc_ring_full = TRUE;
				}
			} else {
				spc_ring_full = TRUE;
			}
		}
	}

	if (spc_ring_full) {
		HWSPC_TRACE(("%s %s SPC request ring full\n",
			HWSPCce, (cple_idx == HWSPC_CPLENG_TX) ? "Tx" : "Rx"));
		HWSPC_STATS_EXPR(cple->rqst_fail++);
		if (partial_send) {
			/* Restore linkage broken by the partial-send split above */
			PKTSETLINK(req_tail.vptr, remainder_head);
		}
		goto done;
	}

	/* Translate all BPM virtual addresses to physical addresses */
	hwspc_pktlist_pvmap_to_dev(dev, req_head.vptr);

	/* Translate Head and Tail if applicable */
	__hwspc_wkb_to_dev(dev, &req_head, &pktlist_head);
	__hwspc_wkb_to_dev(dev, &req_tail, &pktlist_tail);

#if defined(HWSPC_AUDIT)
	if (cple_idx == HWSPC_CPLENG_TX) {
		hwspc_audit_wkblist(dev, &pktlist_head, &pktlist_tail,
			req_pdu_count, req_sdu_count,
			HWSPC_AUDIT_BLK_4B, "Audit-TxCPLE", __FUNCTION__);
	} else {
		hwspc_audit_wkblist(dev, &pktlist_head, &pktlist_tail,
			req_pdu_count, req_sdu_count,
			HWSPC_AUDIT_BLK_2B, "Audit-RxCPLE", __FUNCTION__);
	}
#endif /* HWSPC_AUDIT */

	/* WAR for corerev < 139 (e.g. 6721B0): 2B/4B blocks do not accept VA for
	 * MPM buffer in head/tail.
	 */
	if (HWSPCREV_LT(dev->corerev, 139))	{
		hwspc_head_tail_war_to_dev(dev, &req_head, &req_tail,
			&pktlist_head, &pktlist_tail,
			(cple_idx == HWSPC_CPLENG_TX) ? HWSPC4b : HWSPC2b);
	}

	// Construct rqst
	rqst.trans_cmd                  = trans;
	// Set need_resp to get the fifo_wr_idx for commit or audit
	rqst.need_resp                  = HWSPC_RESP_REQD;
	rqst.tagged                     = HWSPC_CMD_NOT_TAGGED;
	rqst.trans_arg16                = 0;
	rqst.assist_enables             = cple->assist_enables;
	rqst.pdu_count                  = req_pdu_count;
	rqst.sdu_count                  = req_sdu_count;
	rqst.fifo_id                    = fifo_id;
	rqst.fifo_wr_idx                = cple->fifo_wr_idx;

	if (is_virt_blk) {
		/* SOUP Model has notifiers to update the write index so
		 * no need of response message
		 */
		rqst.need_resp                  = HWSPC_RESP_NOT_REQD;
	}

	rqst.pktlist_head_paddr64 = *(dma_addr64_t *)&pktlist_head;
	rqst.pktlist_tail_paddr64 = *(dma_addr64_t *)&pktlist_tail;

#if defined(HWSPC_6721B0_WAR)
	if (HWSPCREV_LT(dev->corerev, 139) && !is_virt_blk &&
		(cple_idx == HWSPC_CPLENG_RX)) {
		hwspc_rxcple_war(dev, &pktlist_head);
	}
#endif /* HWSPC_6721B0_WAR */

	trans_id = hwspc_spc_request(dev, hwspc_out_rqst_ring, &rqst);
	if (trans_id == HWSPC_FAILURE) {
		HWSPC_TRACE(("%s spc request failure fifo_id<%u> <wr<%u> "
			"pdu_count<%u> sdu_count<%u> trans<%u>\n",
			(cple_idx == HWSPC_CPLENG_TX) ? HWSPC4b : HWSPC2b,
			rqst.fifo_id, rqst.fifo_wr_idx,
			rqst.pdu_count, rqst.sdu_count, rqst.trans_cmd));
		HWSPC_STATS_EXPR(cple->rqst_fail++);

		/* Rollback address translation since request failed */
		hwspc_pktlist_pvmap_to_cpu(dev, req_head.vptr);

		if (partial_send) {
			/* Restore linkage that was broken by hwspc_pktlist_pvmap_to_dev */
			PKTSETLINK(req_tail.vptr, remainder_head);
		}

		goto done;
	}

	if (cple_idx == HWSPC_CPLENG_TX) {
		HWSPC_SPC_DBG(HWSPC_DBG_4B, "  >>OUT::RQST %s: pdu_count %3u "
			"sdu_count %3u fifo_id %3u trans %3u "
			"<==TXCPLE-RQST(%d)==\n\n", "TXCPLE PktLIST", rqst.pdu_count,
			rqst.sdu_count, rqst.fifo_id, rqst.trans_id, trans);
	} else {
		HWSPC_SPC_DBG(HWSPC_DBG_2B, "  >>OUT::RQST %s: pdu_count %3u "
			"sdu_count %3u fifo_id %3u trans %3u "
			"<==RXCPLE-RQST(%d)==\n\n", "RXCPLE PktLIST", rqst.pdu_count,
			rqst.sdu_count, rqst.fifo_id, rqst.trans_id, trans);
	}

	/* Advance fifo_wr_idx by the number of WIs this request actually
	 * consumes: 1 WI per RCH pkt, per-fragment (sdu) count otherwise
	 * (TX always uses per-fragment count). req_wi_cnt mirrors
	 * hwspc_cple_pkt_add's resp_wi_cnt accounting, scaled down to the
	 * portion of the sublist sent on a partial request -- this is what
	 * lets a single sublist/request mix RCH and non-RCH pkts (corerev142)
	 * while still tracking the ring position HW will actually consume.
	 */
	cple->fifo_wr_idx =
		BCM_RING_ADD_INDEX(cple->ring_depth, cple->fifo_wr_idx, req_wi_cnt);
	sublist->resp_wi_cnt -= req_wi_cnt;

	PKTACCOUNT(dev->osh, req_pdu_count, FALSE);

	if (partial_send) {
		/* Update sublist with remainder; next commit will send the rest */
		sublist->head = remainder_head;
		sublist->pdu_count -= req_pdu_count;
		sublist->sdu_count -= req_sdu_count;
		/* tail unchanged: last packet of sublist is still the same */
	} else {
		// Remove the flushed sublist
		hwspc_cple_sublist_remove_and_free(dev, cple, sublist);
	}
done:

	return trans_id;
}

/* Issue an SPC-OUT request with the PktLIST. Returns TRUE if a request
 * failed (e.g. ring full) and the caller should retry after giving the
 * runner a chance to catch up - see hwspc_txcple_flush_txcomplete()/
 * hwspc_rxcple_flush_rxcomplete(), the only callers that act on this.
 */
static INLINE bool
hwspc_cple_commit(hwspc_dev_t *dev, hwspc_cpleng_idx_t cple_idx)
{
	hwspc_cpleng_t *cpleng = &dev->cpleng;
	hwspc_cple_t *cple;
	int trans_id = HWSPC_FAILURE;
	bool reschedule = FALSE;

	// Setup locals
	if (cple_idx == HWSPC_CPLENG_TX) {
		cple = &cpleng->txcple;
	} else {
		cple = &cpleng->rxcple;
	}

	if (dev->cpleng_teardown) {
		/* hwspc_cple_flush() already drained this while the sublists were
		 * still live, so nothing should remain pending by this point.
		 */
		HWSPC_ASSERT(dll_empty(&cple->sublist_list));
		return FALSE;
	}

	// Flush sublists one at a time until no more or flush fails
	while (!dll_empty(&cple->sublist_list)) {
		trans_id = hwspc_cple_request(dev, cple, cple_idx);

		if (trans_id == HWSPC_FAILURE) {
			// Mark that commit failed and needs retry
			reschedule = TRUE;
		}

		if (trans_id <= 0) {
			break; // Stop if flush failed
		}
		// Continue to flush next sublist if available
	}

	return reschedule;
}

#if defined(WL_FWSPC)
/*
 * FWSPC SPC_OUT request (blocks 4b TxCple / 2b RxCple).
 *
 * Structural mirror of hwspc_cple_request() above, and deliberately so: peek
 * the head sublist, verify the D2H completion ring has room, partial-send
 * whatever whole PDUs fit, build the wire request, submit it, and only THEN
 * mutate ring/sublist state. Nothing is consumed unless the submit was
 * accepted, so a backpressured request needs no "pending" holding slot in the
 * caller and cannot leave the shadow write index advanced past work that was
 * never actually posted.
 *
 * Differences from hwspc_cple_request(), all backend-driven:
 *  - head/tail address form: Crossbow (dormant) needs a converted DEVICE/PA;
 *    Runner takes the host-domain VA unconverted - its firmware subtracts its
 *    own per-radio p2v offset before DMA'ing. See wkb_get_ptr_dma() in
 *    rdp/firmware/dhd_offload/fw/c/fwspc_common.h.
 *  - submit target: the NPO/RDPA SPC_OUT ring instead of hwspc_spc_request().
 *  - need_resp is always NOT_REQD: the backend publishes the D2H write index
 *    and wakes the completion path itself.
 *  - assist_enables is always CPU_FORMAT: FWSPC WKBs are handed over already
 *    in CPU format (SF0 in wkb::data/len, frag[0] empty).
 *  - the physical-HWSPC corerev WARs and the HWSPC_AUDIT hook do not apply.
 *  - fifo_wr_idx always advances by sdu_count. The RCH (pdu_count) variant
 *    does not apply here: the backend emits one WI per fragment.
 *
 * Partial send is not an optimisation, it is required for correctness. When
 * the free-sublist pool is exhausted hwspc_cple_pkt_add() keeps appending to
 * the current active_sublist uncapped, so sdu_count can exceed ring_depth-1 -
 * and WRITE_SPACE_AVAIL() can never report more than ring_depth-1. Without the
 * ability to send a prefix, such a sublist could never be drained at all.
 *
 * Returns 1 when a (full or partial) request was accepted - the caller should
 * call again; 0 when the accumulator is drained; -1 when blocked, and the
 * caller should reschedule.
 */
int
hwspc_cple_fwspc_request(hwspc_dev_t *dev, hwspc_cpleng_idx_t cple_idx)
{
	hwspc_cple_t *cple;
	hwspc_cple_sublist_t *sublist;
	hwspc_out_rqst_d3_cple_t rqst;
	pv64_t req_head = {{0}}, req_tail = {{0}};
	uint16 req_pdu_count, req_sdu_count;
	uint16 ring_avail, max_pdu;
	bool partial_send = FALSE;
	void *remainder_head = NULL;
	uint32 dbg_bit;
	int rc;
#if IS_ENABLED(CONFIG_BCM_DHD_CROSSBOW)
	pv64_t pktlist_head, pktlist_tail;
#endif /* CONFIG_BCM_DHD_CROSSBOW */

	cple = (cple_idx == HWSPC_CPLENG_TX) ?
		&dev->cpleng.txcple : &dev->cpleng.rxcple;
	dbg_bit = (cple_idx == HWSPC_CPLENG_TX) ?
		FWSPC_DBG_TXCPL_REQ : FWSPC_DBG_RXCPL_REQ;

	if (dll_empty(&cple->sublist_list)) {
		return 0;
	}

	sublist = CONTAINEROF(dll_head_p(&cple->sublist_list),
		hwspc_cple_sublist_t, node);
	if (sublist->pdu_count == 0) {
		return 0;
	}

	/* Per-request bounds.
	 *
	 * Runner unfolds the PktLIST into the D2H completion ring itself, so
	 * the host must reserve room there and keep each request inside the
	 * chain length fwspc_debug_mode's validator will walk.
	 *
	 * Crossbow's blk2b/blk4b consume the PktLIST directly out of memory -
	 * there is no completion ring for the host to reserve space in and no
	 * bound on the chain length it accepts - so both budgets are infinite
	 * and the whole sublist always goes out in a single request. Setting
	 * the budgets that way makes the availability check, the partial send
	 * and the PDU cap below all collapse to no-ops on Crossbow, instead of
	 * each needing its own guard.
	 */
#if IS_ENABLED(CONFIG_BCM_DHD_CROSSBOW)
	ring_avail = (uint16)~0;
	max_pdu    = (uint16)~0;
#else
	/* Use the cached read index first and resync from the host-published
	 * one only when it looks short - same policy (and same source of
	 * truth) as hwspc_cple_request().
	 */
	ring_avail = WRITE_SPACE_AVAIL(cple->cached_rd_idx, cple->fifo_wr_idx,
		cple->ring_depth);
	if (ring_avail < sublist->sdu_count) {
		cple->cached_rd_idx = wl_msgbuf_dma_indx_get(dev->wl,
			D2H_DMA_INDX_RD_UPD, (cple_idx == HWSPC_CPLENG_TX) ?
			WL_MSGBUF_D2H_COMMON_TXCMPL : WL_MSGBUF_D2H_COMMON_RXCMPL);
		ring_avail = WRITE_SPACE_AVAIL(cple->cached_rd_idx,
			cple->fifo_wr_idx, cple->ring_depth);
	}

	if (ring_avail == 0) {
		FWSPC_DBG_PR(dbg_bit,
			"wl%u: %scple: cmpl ring full (rd %u wr %u depth %u) - "
			"reschedule", dev->unit,
			(cple_idx == HWSPC_CPLENG_TX) ? "tx" : "rx",
			cple->cached_rd_idx, cple->fifo_wr_idx,
			cple->ring_depth);
		return -1;
	}

	max_pdu = FWSPC_MAX_PDU_PER_REQ;
#endif /* CONFIG_BCM_DHD_CROSSBOW */

	/* Whole sublist only when it fits BOTH bounds: the completion ring's
	 * free space (SDUs) and the per-request PDU cap. '<=' not '<' - a
	 * sublist of exactly FWSPC_MAX_PDU_PER_REQ PDUs is legal and must go
	 * whole rather than be split into (cap + 0).
	 */
	if (ring_avail >= sublist->sdu_count &&
		sublist->pdu_count <= max_pdu) {
		req_head.vptr  = sublist->head;
		req_tail.vptr  = sublist->tail;
		req_pdu_count  = sublist->pdu_count;
		req_sdu_count  = sublist->sdu_count;
	} else {
		/* Send only the leading whole PDUs that fit; the rest stays in
		 * the sublist for the next commit. Stops on whichever bound
		 * binds first - ring space or the PDU cap.
		 */
		void *p;
		uint16 acc_sdu = 0, acc_pdu = 0;

		req_head.vptr = sublist->head;
		req_tail.vptr = sublist->head;
		p = sublist->head;
		while (p != NULL) {
			uint16 segs = pkttotsegcnt(dev->osh, p);

			if (acc_sdu + segs > ring_avail ||
				acc_pdu >= max_pdu) {
				break;
			}
			acc_sdu += segs;
			acc_pdu++;
			req_tail.vptr = p;
			p = PKTLINK(p);
		}
		req_pdu_count = acc_pdu;
		req_sdu_count = acc_sdu;

		if (acc_pdu == 0) {
			/* Not even the first PDU fits right now; a PDU cannot
			 * be split, so wait for the ring to drain further.
			 */
			FWSPC_DBG_PR(dbg_bit,
				"wl%u: %scple: ring_avail %u too small for first "
				"pdu - reschedule", dev->unit,
				(cple_idx == HWSPC_CPLENG_TX) ? "tx" : "rx",
				ring_avail);
			return -1;
		}

		partial_send   = TRUE;
		remainder_head = PKTLINK(req_tail.vptr);
		PKTSETLINK(req_tail.vptr, NULL);
	}

	memset(&rqst, 0, sizeof(rqst));
	rqst.trans_cmd = (cple_idx == HWSPC_CPLENG_TX) ?
		HWSPC_TRANS_CMD_TXCPLE : HWSPC_TRANS_CMD_RXCPLE;
	/* The backend publishes the D2H write index and wakes the completion
	 * path itself, so a confirmation would carry accounting only.
	 */
	rqst.need_resp      = HWSPC_RESP_NOT_REQD;
	rqst.tagged         = HWSPC_CMD_NOT_TAGGED;
	rqst.assist_enables = HWSPC_ASSIST_EN_CPU_FORMAT;
	rqst.pdu_count      = req_pdu_count;
	rqst.sdu_count      = req_sdu_count;
	rqst.fifo_id        = (cple_idx == HWSPC_CPLENG_TX) ?
		HWSPC_CPLENG_TX : HWSPC_CPLENG_RX;
	rqst.fifo_wr_idx    = cple->fifo_wr_idx;

#if IS_ENABLED(CONFIG_BCM_DHD_CROSSBOW)
	/* Crossbow: convert the MPM virtual addresses (incl. the wkb->link
	 * chain) to the device/physical format its blk2b/blk4b walk expects.
	 */
	wkb_pktlist_pvmap_to_dev(&dev->pvmap, PNBUFF_2_WKBUFF(req_head.vptr),
		dev->pcie_dma_h32);

	__hwspc_wkb_to_dev(dev, &req_head, &pktlist_head);
	__hwspc_wkb_to_dev(dev, &req_tail, &pktlist_tail);

	if (HWSPCREV_LT(dev->corerev, 139)) {
		hwspc_head_tail_war_to_dev(dev, &req_head, &req_tail,
			&pktlist_head, &pktlist_tail,
			(cple_idx == HWSPC_CPLENG_TX) ? HWSPC4b : HWSPC2b);
	}

	rqst.pktlist_head_paddr64 = *(dma_addr64_t *)&pktlist_head;
	rqst.pktlist_tail_paddr64 = *(dma_addr64_t *)&pktlist_tail;
#else
	/* Runner: host-domain VA straight through, no conversion. */
	rqst.pktlist_head_paddr64 = *(dma_addr64_t *)&req_head;
	rqst.pktlist_tail_paddr64 = *(dma_addr64_t *)&req_tail;
#endif /* CONFIG_BCM_DHD_CROSSBOW */

	{
		/* head/tail flow_ring_id are read straight from the leader
		 * WKBs' ctrlhw (cple.tx), not from rqst - the wire struct has
		 * no such field, since one request can carry a whole chain of
		 * PDUs and flow_ring_id is per-PDU. These two are only
		 * representative samples; see the per-PDU walk above for the
		 * full chain. RX has no cple.rx.flow_ring_id, so both read 0.
		 */
		uint16 head_flow_ring_id = 0, tail_flow_ring_id = 0;

		if (cple_idx == HWSPC_CPLENG_TX) {
			head_flow_ring_id =
				HWSPC_WKB_CTRLHW(req_head.vptr)->cple.tx.flow_ring_id;
			tail_flow_ring_id =
				HWSPC_WKB_CTRLHW(req_tail.vptr)->cple.tx.flow_ring_id;
		}

		FWSPC_DBG_PR(dbg_bit,
			"wl%u: %scple req trans_cmd %u need_resp %u invalid %u "
			"trans_id %u tagged %u trans_arg16 %u",
			dev->unit, (cple_idx == HWSPC_CPLENG_TX) ? "tx" : "rx",
			rqst.trans_cmd, rqst.need_resp, rqst.invalid, rqst.trans_id,
			rqst.tagged, rqst.trans_arg16);

		FWSPC_DBG_PR(dbg_bit,
			"wl%u: %scple req assist_enables 0x%x acpe_assist %u "
			"fifo_id %u wr_idx %u pdu %u sdu %u%s",
			dev->unit, (cple_idx == HWSPC_CPLENG_TX) ? "tx" : "rx",
			rqst.assist_enables, rqst.acpe_assist, rqst.fifo_id,
			rqst.fifo_wr_idx, req_pdu_count, req_sdu_count,
			partial_send ? " (partial)" : "");

		FWSPC_DBG_PR(dbg_bit,
			"wl%u: %scple req head 0x%llx tail 0x%llx",
			dev->unit, (cple_idx == HWSPC_CPLENG_TX) ? "tx" : "rx",
			(unsigned long long)LOHI32_TO_U64(
				PHYSADDR64LO(rqst.pktlist_head_paddr64),
				PHYSADDR64HI(rqst.pktlist_head_paddr64)),
			(unsigned long long)LOHI32_TO_U64(
				PHYSADDR64LO(rqst.pktlist_tail_paddr64),
				PHYSADDR64HI(rqst.pktlist_tail_paddr64)));

		FWSPC_DBG_PR(dbg_bit,
			"wl%u: %scple req head_flow_ring_id %u tail_flow_ring_id %u",
			dev->unit, (cple_idx == HWSPC_CPLENG_TX) ? "tx" : "rx",
			head_flow_ring_id, tail_flow_ring_id);
	}

	rc = wl_npo_fwspc_cple_request(dev->wl, &rqst);
	if (rc != BCME_OK) {
		/* Nothing was consumed. Re-link the chain if it was split, so
		 * the sublist is byte-for-byte what it was before this attempt
		 * and the retry sees a consistent list.
		 */
		if (partial_send) {
			PKTSETLINK(req_tail.vptr, remainder_head);
		}
		return -1;
	}

	/* Accepted - only now consume. */
	cple->fifo_wr_idx = BCM_RING_ADD_INDEX(cple->ring_depth,
		cple->fifo_wr_idx, req_sdu_count);

	PKTACCOUNT(dev->osh, req_pdu_count, FALSE);

#if defined(HWSPC_DUMP)
	/* Decrement pending SDU/PDU counters for FWSPC offloaded completions */
	hwspc_cple_pending_cnt_dec(cple, req_pdu_count, req_sdu_count);
#endif

	if (partial_send) {
		/* Keep the remainder for the next commit; tail is unchanged,
		 * the last packet of the sublist is still the same one.
		 */
		sublist->head       = remainder_head;
		sublist->pdu_count -= req_pdu_count;
		sublist->sdu_count -= req_sdu_count;
	} else {
		hwspc_cple_sublist_remove_and_free(dev, cple, sublist);
	}

	return 1;
}
#endif /* WL_FWSPC */

#ifdef HWSPC_RXCPLE_BUILD
/* Return total pending PDU count in rxcple (sublist_list + active_sublist).
 * Include active_sublist when not in list (orphan) so flush does not exit early.
 */
static uint32
hwspc_rxcple_pend_pdu_cnt(hwspc_dev_t *dev)
{
	return _hwspc_cple_sublist_list_pdu_cnt(&dev->cpleng.rxcple);
}

/* Flush all rxcpl workitems to host, retrying hwspc_cple_commit() until
 * pend hits 0. On reschedule (ring was full), notify the runner directly
 * via soup_spc_ring_drain() and give it a brief moment before retrying.
 * HWSPC_CPLE_FLUSH_LOOP_MAX (shared with the TX side) caps the total wait
 * so a stuck ring cannot starve wlc_bmac_lmac_wd_chk() into a kernel panic.
 */
#define HWSPC_CPLE_FLUSH_LOOP_MAX  1000  /* ~100ms at 100us delay */
static void
hwspc_rxcple_flush_rxcomplete(hwspc_dev_t *dev)
{
	uint32 pend;
	uint32 initial_pend;
	uint32 loop_count = 0;
	bool reschedule;

	initial_pend = hwspc_rxcple_pend_pdu_cnt(dev);
	/* Drain spc ring even if cple does not hold any pkts currently */
	SOUP_EXPR({
		if (HWSPC_OUT_RESP_RING_HAS_VIRT(dev)) {
			soup_rc_t rc = soup_spc_ring_drain(dev,
				hwspc_out_resp_ring, HWSPC_CMD_CONS_ALL);
			BCM_REFERENCE(rc);
		}
	});

	while ((pend = hwspc_rxcple_pend_pdu_cnt(dev)) != 0) {
#if defined(WL_FWSPC)
		if (FWSPC_RXCPLE_ENAB(dev->wlc->pub)) {
			(void)fwspc_rxcple_commit(WL_FWSPC_DEVP(dev->wlc));
		} else
#endif /* WL_FWSPC */
		{
			reschedule = hwspc_cple_commit(dev, HWSPC_CPLENG_RX);
			SOUP_EXPR({
				if (HWSPC_OUT_RESP_RING_HAS_VIRT(dev)) {
					soup_rc_t rc = soup_spc_ring_drain(dev,
						hwspc_out_resp_ring, HWSPC_CMD_CONS_ALL);
					BCM_REFERENCE(rc);
				}
			});
			if (HWSPC_OUT_RESP_RING_HAS_PHYS(dev)) {
				OSL_DELAY(100);
			}
		}

		if (++loop_count >= HWSPC_CPLE_FLUSH_LOOP_MAX) {
			HWSPC_ERROR(("%s RXC flush_rxcomplete unit<%d> timeout, pend<%u> "
				"after %u loops\n",
				HWSPCce, dev->unit, pend, loop_count));
			break;
		}
	}

	HWSPC_ERROR(("%s RXC flush_rxcomplete unit<%d> flushed<%u> pdus\n",
		HWSPCce, dev->unit, initial_pend - pend));
}
#endif /* HWSPC_RXCPLE_BUILD */

#if defined(HWSPC_SOUP_BUILD)
void // HWSPC_SOUP notification to issue a soft doorbell to host
hwspc_out_xxcple_notif(hwspc_dev_t *dev, hwspc_message_t *rqst_msg, uint32 fifo_wr_idx)
{
	switch (rqst_msg->trans_cmd) {
	case HWSPC_TRANS_CMD_RXCPLE_NOCOMMIT:
		// Update the write index in D2H DMA index array
		wl_msgbuf_dma_indx_set(dev->wl, fifo_wr_idx,
			D2H_DMA_INDX_WR_UPD, WL_MSGBUF_D2H_COMMON_RXCMPL);

		/* fall through */
	case HWSPC_TRANS_CMD_RXCPLE:
#if defined(BCM_WL_NPO)
		if (WL_NPO_ENAB(dev->wl)) {
			/* Direct NPO wakeup - bypass npo_notify() */
			wl_msgbuf_npo_wakeup(dev->wl,
				BCMPCIE_D2H_MSGRING_RX_COMPLETE_IDX);
		} else
#endif /* BCM_WL_NPO */
		{
			/* Legacy mode: Trigger host MSGBUF RxCpl processing */
			wl_msgbuf_cmnring_schedule_work(dev->wl, WL_MSGBUF_D2H_COMMON_RXCMPL);
		}

#if defined(HWSPC_DUMP)
		{
			hwspc_out_rqst_d3_cple_t *cple_rqst = (hwspc_out_rqst_d3_cple_t *)rqst_msg;
			hwspc_cpleng_t *cpleng = &dev->cpleng;
			hwspc_cple_pending_cnt_dec(&cpleng->rxcple,
				cple_rqst->pdu_count, cple_rqst->sdu_count);
		}
#endif
		break;

	case HWSPC_TRANS_CMD_TXCPLE_NOCOMMIT:
		// Update the write index in D2H DMA index array
		wl_msgbuf_dma_indx_set(dev->wl, fifo_wr_idx,
			D2H_DMA_INDX_WR_UPD, WL_MSGBUF_D2H_COMMON_TXCMPL);

		/* fall through */
	case HWSPC_TRANS_CMD_TXCPLE:
#if defined(BCM_WL_NPO)
		if (WL_NPO_ENAB(dev->wl)) {
			/* Direct NPO wakeup - bypass npo_notify() */
			wl_msgbuf_npo_wakeup(dev->wl,
				BCMPCIE_D2H_MSGRING_TX_COMPLETE_IDX);
		} else
#endif /* BCM_WL_NPO */
		{
			/* Legacy mode: Trigger host MSGBUF TxCpl processing */
			wl_msgbuf_cmnring_schedule_work(dev->wl, WL_MSGBUF_D2H_COMMON_TXCMPL);
		}

#if defined(HWSPC_DUMP)
		{
			hwspc_out_rqst_d3_cple_t *cple_rqst = (hwspc_out_rqst_d3_cple_t *)rqst_msg;
			hwspc_cpleng_t *cpleng = &dev->cpleng;
			hwspc_cple_pending_cnt_dec(&cpleng->txcple,
				cple_rqst->pdu_count, cple_rqst->sdu_count);
		}
#endif
		break;

	default:
		HWSPC_ERROR(("%s: Unsupported trans_cmd %d\n", __FUNCTION__, rqst_msg->trans_cmd));
		HWSPC_ASSERT(0);
	}
} /* hwspc_out_xxcple_notif */
#endif /* HWSPC_SOUP_BUILD */

void // HWSPC_SOUP doorbell interrupt from MODEL
hwspc_xxcple_doorbell_intr(hwspc_dev_t *dev, uint16 index)
{
	/* Currently, doorbell is used for RxFILL */
	ASSERT(index == 1);

#if defined(BCM_WL_NPO)
	if (WL_NPO_ENAB(dev->wl)) {
		/* Direct NPO wakeup - bypass npo_notify() */
		wl_msgbuf_npo_wakeup(dev->wl,
			BCMPCIE_D2H_MSGRING_RX_COMPLETE_IDX);
	} else
#endif /* BCM_WL_NPO */
	{
		/* Legacy mode: Trigger host MSGBUF RxCpl processing */
		wl_msgbuf_cmnring_schedule_work(dev->wl, WL_MSGBUF_D2H_COMMON_RXCMPL);
	}

} /* hwspc_xxcple_doorbell_intr */

#endif /* HWSPC_CPLENG_BUILD */

#ifdef HWSPC_RXCPLE_BUILD
/*
 * -----------------------------------------------------------------------------
 * Section: HWSPC2b RxCple Block
 * -----------------------------------------------------------------------------
 */

/**
 * Prepare a packet for HWSPC 2B RxCple block and it RxCpl list
 */
void
hwspc_rxcple_pkt_add(hwspc_dev_t *dev, void *pkt)
{
	hwspc_wkb_ctrlhw_t * wkb_ctrlhw;
	void	* ldr_pkt = pkt;
	uint8	rxcple_flags = 0;
	int	frag_idx;
	bool	drop_pkt = (PKTLEN(dev->osh, pkt) == 0 ? TRUE : FALSE);
#if defined(HWSPC_6721B0_WAR)
	hwspc_rxcpl_wi_format_t curr_wi_format = HWSPC_RXCPLE_CWI;
#endif /* HWSPC_6721B0_WAR */

	HWSPC_DEV_AUDIT(dev);

	if (dev->cpleng_teardown) {
		HWSPC_ASSERT(0);
		return;
	}

	/* HWSPC doesn't support 802.11 frames to host */
	ASSERT(!PKT80211(pkt));

	// Prepare HWSPC RxCPLE misc data
	if (HWSPCREV_GE(dev->corerev, 139)) {
		/* 6721B0 Does not consider flags as bitfeld,
		 * it compares the value
		 */
		rxcple_flags = HWSPC_RXCPLE_FLAGS_FRAME_802_3;
	}

#if defined(HNDRCH_HW)
	if (PKTISRCH(dev->osh, ldr_pkt)) {
		ASSERT(dev->rch_enab);
		rxcple_flags |= HWSPC_RXCPLE_FLAGS_RCH;
#if defined(HWSPC_6721B0_WAR)
		curr_wi_format = HWSPC_RXCPLE_WI_RCH;
#endif /* HWSPC_6721B0_WAR */
	} else
#endif /* HNDRCH_HW */
	{
		/* Non-RCH LDR should carry only one databufer
		 * or else RxCPLE ring wrindex (cple->fifo_wr_idx)
		 * computation will go for a toss
		 */
		ASSERT(!dev->rch_enab || PKTSEGCNT(dev->osh, ldr_pkt) == 1);
	}

#if defined(HWSPC_6721B0_WAR)
	if (HWSPCREV_LT(dev->corerev, 139) && HWSPC_BLK_IS_PHYS(dev, HWSPC_RXCPLE_ID) &&
		(dev->rxcpl_wi_format != curr_wi_format)) {
		hwspc_rxcple_pktlist_flush(dev);
	}

	dev->rxcpl_wi_format = curr_wi_format;
#endif /* HWSPC_6721B0_WAR */

	while (pkt) {
		wkb_ctrlhw = HWSPC_WKB_CTRLHW(pkt);

		/* HWSPC doesn't support 802.11 frames to host */
		ASSERT(!PKT80211(pkt));

		for (frag_idx = 0; frag_idx < PKTSEGCNT(dev->osh, pkt); frag_idx++) {
			wkb_ctrlhw->cple.rx.flags[frag_idx] = rxcple_flags;
			if (drop_pkt) {
				PKTSETFRAGLEN(dev->osh, pkt, WKBIDX2WLIDX(frag_idx), 0);
			}
		}

		if (drop_pkt) {
			PKTSETLEN(dev->osh, pkt, 0);
			/* If an Rx packet is dropped before 802.3 conversion, data points
			 * to the 802.11 header in headroom, resulting in a negative frag_offset.
			 * - If both data and frag_data are present, convert to CPU format so
			 *   data points to the payload (802.3) region.
			 * - Single-buffer packets (e.g. PKTFETCHED) have only data set;
			 *   reset data to pData so frag_offset is 0.
			 */
			if (PKTFRAGDATA(dev->osh, pkt, LB_FRAG1) != NULL) {
				hwspc_pkt_dev_to_cpu(dev, pkt);
			} else {
				void * pdata = BCM_PWKBUFF_TO_PDATA(PNBUFF_2_WKBUFF(pkt));
				PKTSETDATA(dev->osh, pkt, pdata);
			}
		}

		/* Convert SW packet to HWSPC 2B compatible format */
		if (!dev->d3_cpu_format_enab) {
			hwspc_pkt_cpu_to_dev(dev, pkt);
		}

		pkt = PKTNEXT(dev->osh, pkt);
	}

	hwspc_cple_pkt_add(dev, HWSPC_CPLENG_RX, ldr_pkt);

#if defined(WL_FWSPC)
	if (FWSPC_RXCPLE_ENAB(dev->wlc->pub)) {
		fwspc_dev_t *fwspc_dev = WL_FWSPC_DEVP(dev->wlc);
		fwspc_dev->rx_cple_pkt++;
		FWSPC_DBG_PR(FWSPC_DBG_RXCPL_REQ,
			"wl%u: rxcple_pkt_add: pkt %p accumulated (rx_cple_pkt %u)",
			fwspc_dev->radio_idx, ldr_pkt, fwspc_dev->rx_cple_pkt);
	}
#endif /* WL_FWSPC */
}

/**
 * Flush the RxCple pktlist and return TRUE if reschedule is needed.
 *
 * @param dev HWSPC device context
 * @return TRUE if reschedule is needed, FALSE otherwise
 */
bool
hwspc_rxcple_pktlist_flush(hwspc_dev_t *dev)
{
	bool reschedule;

#if defined(WL_FWSPC)
	/* Consumer side of the block-2b ownership fork in
	 * hwspc_rxcple_pkt_add(). Every RxCple consumer funnels through here
	 * (wl_flush_queues, hwspc_rxpath_xmit_rxcomplete_fast, the teardown
	 * drain in hwspc_rxcple_flush_rxcomplete), so this is the one place
	 * that has to pick the owner's commit routine. Same bool
	 * "reschedule on backpressure" contract either way.
	 */
	if (FWSPC_RXCPLE_ENAB(dev->wlc->pub)) {
		return fwspc_rxcple_commit(WL_FWSPC_DEVP(dev->wlc));
	}
#endif /* WL_FWSPC */

	HWSPC_DEV_AUDIT(dev);

	reschedule = hwspc_cple_commit(dev, HWSPC_CPLENG_RX);

	return reschedule;
}

/* Report a dropped Rx packet, do rxcpl directly. */
int
hwspc_rxcple_queue_rxcomplete_fast(hwspc_dev_t *dev, void *pkt)
{
	/* During teardown, reject adds so flush->detach does not see new PDUs
	 * (e.g. from wl_msgbuf_pkt_recycle_fn when RX packets are freed after flush).
	 */
	if (dev->cpleng_teardown) {
		HWSPC_ASSERT(0);
		return 0;
	}

	PKTSETLEN(dev->osh, pkt, 0);

	// Adding pkt to a rxcple pktlist
	hwspc_rxcple_pkt_add(dev, pkt);

	return 0;
}

int // HWSPC_CALLBACK_RXCPLE/HWSPC_CALLBACK_RXCPLE_NOCOMMIT SPC_OUT response handler
hwspc_out_rxcple(void *ctx, hwspc_dev_t *dev,
	hwspc_message_t *rqst_msg, hwspc_message_t *resp_msg)
{
	hwspc_out_resp_d3_rxcple_t *resp_rxcple;
	hwspc_cpleng_t *cpleng;
	hwspc_cple_t *rxcple;
	hwspc_out_rqst_d3_rxcple_t *rqst_rxcple;

	// Init locals
	cpleng = &dev->cpleng;
	rxcple = &cpleng->rxcple;
	rqst_rxcple = (hwspc_out_rqst_d3_rxcple_t *)rqst_msg;
	resp_rxcple = (hwspc_out_resp_d3_rxcple_t *)resp_msg;

	/* Check non-RCH only as pdu/sdu count cannot reflect the req_wi_cnt when RCH is enabled */
	if (!dev->rch_enab) {
		uint16 expect_wr_idx;

		expect_wr_idx = BCM_RING_ADD_INDEX(rxcple->ring_depth, rqst_rxcple->fifo_wr_idx,
			resp_rxcple->sdu_count);
		if (expect_wr_idx != resp_rxcple->fifo_wr_idx) {
			HWSPC_ERROR(("%s: fifo_wr_idx mismatch: rqst fifo_wr_idx=%u pdu_count=%u "
				"sdu_count=%u (expect resp fifo_wr_idx=%u), "
				"resp fifo_wr_idx=%u pdu_count=%u sdu_count=%u "
				"rc=0x%x rc_parm=0x%x\n",
				HWSPC2b, rqst_rxcple->fifo_wr_idx, rqst_rxcple->pdu_count,
				rqst_rxcple->sdu_count, expect_wr_idx,
				resp_rxcple->fifo_wr_idx, resp_rxcple->pdu_count,
				resp_rxcple->sdu_count, resp_rxcple->reason_code,
				resp_rxcple->rc_parm));
			HWSPC_ASSERT(0);
		}
	}

#if defined(HWSPC_AUDIT)
	{
		wl_msgbuf_ring_t *ring = wl_msgbuf_cmnring_get(dev->wl,
			WL_MSGBUF_D2H_COMMON_RXCMPL);
		uint16 rd_idx, wr_idx, ringid;

		ringid = WL_MSGBUF_RINGID(ring);
		rd_idx = wl_msgbuf_dma_indx_get(dev->wl,
				D2H_DMA_INDX_RD_UPD, ringid);
		wr_idx = wl_msgbuf_dma_indx_get(dev->wl,
				D2H_DMA_INDX_WR_UPD, ringid);
		hwspc_audit_rxcple_cwi_dump(dev, ring->dma_buf.va,
			rd_idx, wr_idx, WL_MSGBUF_MAX(ring), "RxCPLE");
	}
#endif /* HWSPC_AUDIT */

	HWSPC_ASSERT(resp_rxcple->fifo_id == HWSPC_CPLENG_RX);

	if (resp_rxcple->trans_cmd == HWSPC_TRANS_CMD_RXCPLE_NOCOMMIT) {
		// Update the write index in D2H DMA index array
		wl_msgbuf_dma_indx_set(dev->wl, resp_rxcple->fifo_wr_idx,
			D2H_DMA_INDX_WR_UPD, resp_rxcple->fifo_id);
	}

#if defined(BCM_WL_NPO)
	if (WL_NPO_ENAB(dev->wl)) {
		/* TODO: In actual HWSPC hardware the HW CPL interrupt registers
		 * (Mode 1 doorbell) should autonomously wake network processor
		 * after completion - this SW wakeup may be redundant.  Remove
		 * this once HWSPC team confirms HW doorbell fires on this path. */
		wl_msgbuf_npo_wakeup(dev->wl,
			BCMPCIE_D2H_MSGRING_RX_COMPLETE_IDX);
	} else
#endif /* BCM_WL_NPO */
	{
		// Trigger MSGBUF RxCpl process.
		wl_msgbuf_cmnring_schedule_work(dev->wl, WL_MSGBUF_D2H_COMMON_RXCMPL);
	}

	// Retry cple commit for pending sublists
	hwspc_rxcple_pktlist_flush(dev);

	return resp_rxcple->trans_id;
}

bool
hwspc_rxcmpl_v2_cap(hwspc_dev_t *dev)
{
	/* Feature is supported in Phys-HWSPC from 6721C0 */
	if (HWSPC_BLK_IS_PHYS(dev, HWSPC_RXCPLE_ID) &&
		HWSPCREV_LT(dev->corerev, 142)) {
		HWSPC_ASSERT(HWSPC_BLK_IS_PHYS(dev, HWSPC_RCNCMT_ID));

		return FALSE;
	}

	return TRUE;
}
#endif /* HWSPC_RXCPLE_BUILD */

#ifdef HWSPC_TXCPLE_BUILD
/*
 * -----------------------------------------------------------------------------
 * Section: HWSPC4b TxCple Block
 * -----------------------------------------------------------------------------
 */
void
hwspc_txcple_pkt_add(hwspc_dev_t *dev, void *pkt)
{
	hwspc_wkb_ctrlhw_t * wkb_ctrlhw;
	void	* ldr_pkt = pkt;
	uint8	frag_idx;

	HWSPC_DEV_AUDIT(dev);

	// Prepare HWSPC TxCPLE misc data
	while (pkt) {
		wkb_ctrlhw = HWSPC_WKB_CTRLHW(pkt);

		wkb_ctrlhw->cple.tx.flow_ring_id =  PKTFLOWID(pkt);

		for (frag_idx = 0; frag_idx < PKTSEGCNT(dev->osh, pkt); frag_idx++) {
			wkb_ctrlhw->cple.tx.flags[frag_idx] = 0;
		}

		/* Convert SW packet to HWSPC 4B compatible format */
		if (!dev->d3_cpu_format_enab) {
			hwspc_pkt_cpu_to_dev(dev, pkt);
		}

		pkt = PKTNEXT(dev->osh, pkt);
	}

	hwspc_cple_pkt_add(dev, HWSPC_CPLENG_TX, ldr_pkt);

#if defined(WL_FWSPC)
	if (FWSPC_TXCPLE_ENAB(dev->wlc->pub)) {
		fwspc_dev_t *fwspc_dev = WL_FWSPC_DEVP(dev->wlc);
		fwspc_dev->tx_cple_pkt++;
		FWSPC_DBG_PR(FWSPC_DBG_TXCPL_REQ,
			"wl%u: txcple_pkt_add: pkt %p accumulated (tx_cple_pkt %u)",
			fwspc_dev->radio_idx, ldr_pkt, fwspc_dev->tx_cple_pkt);
	}
#endif /* WL_FWSPC */
}

bool // Issue an SPC-OUT request with the TxCple PktLIST
hwspc_txcple_commit(hwspc_dev_t *dev)
{
	bool reschedule;

	HWSPC_DEV_AUDIT(dev);

	reschedule = hwspc_cple_commit(dev, HWSPC_CPLENG_TX);

	return reschedule;
}

/* Return total pending PDU count in txcple (sublist_list + active_sublist).
 * Mirrors hwspc_rxcple_pend_pdu_cnt().
 */
static uint32
hwspc_txcple_pend_pdu_cnt(hwspc_dev_t *dev)
{
	return _hwspc_cple_sublist_list_pdu_cnt(&dev->cpleng.txcple);
}

/* Flush all txcpl workitems to host, mirroring hwspc_rxcple_flush_rxcomplete()
 * above: retry hwspc_cple_commit() until pend hits 0, notifying the runner
 * via soup_spc_ring_drain() on reschedule (ring was full) before retrying.
 * HWSPC_CPLE_FLUSH_LOOP_MAX caps the total wait so a stuck ring cannot
 * starve wlc_bmac_lmac_wd_chk() into a kernel panic.
 */
static void
hwspc_txcple_flush_txcomplete(hwspc_dev_t *dev)
{
	uint32 pend;
	uint32 initial_pend;
	uint32 loop_count = 0;
	bool reschedule;

	initial_pend = hwspc_txcple_pend_pdu_cnt(dev);

	/* Drain spc ring even if cple does not hold any pkts currently */
	SOUP_EXPR({
		if (HWSPC_OUT_RESP_RING_HAS_VIRT(dev)) {
			soup_rc_t rc = soup_spc_ring_drain(dev, hwspc_out_resp_ring,
				HWSPC_CMD_CONS_ALL);
			BCM_REFERENCE(rc);
		}
	});

	while ((pend = hwspc_txcple_pend_pdu_cnt(dev)) != 0) {
#if defined(WL_FWSPC)
		if (FWSPC_TXCPLE_ENAB(dev->wlc->pub)) {
			(void)fwspc_txcple_commit(WL_FWSPC_DEVP(dev->wlc));
		} else
#endif /* WL_FWSPC */
		{
			reschedule = hwspc_cple_commit(dev, HWSPC_CPLENG_TX);
			SOUP_EXPR({
				if (HWSPC_OUT_RESP_RING_HAS_VIRT(dev)) {
					soup_rc_t rc = soup_spc_ring_drain(dev, hwspc_out_resp_ring,
						HWSPC_CMD_CONS_ALL);
					BCM_REFERENCE(rc);
				}
			});
			if (HWSPC_OUT_RESP_RING_HAS_PHYS(dev)) {
				OSL_DELAY(100);
			}
		}

		if (++loop_count >= HWSPC_CPLE_FLUSH_LOOP_MAX) {
			HWSPC_ERROR(("%s TXC flush_txcomplete unit<%d> timeout, pend<%u> "
				"after %u loops\n",
				HWSPCce, dev->unit, pend, loop_count));
			break;
		}
	}

	HWSPC_ERROR(("%s TXC flush_txcomplete unit<%d> flushed<%u> pdus\n",
		HWSPCce, dev->unit, initial_pend - pend));
}

int // HWSPC_CALLBACK_TXCPLE/HWSPC_CALLBACK_TXCPLE_NOCOMMIT SPC_OUT response handler
hwspc_out_txcple(void *ctx, hwspc_dev_t *dev,
	hwspc_message_t *rqst_msg, hwspc_message_t *resp_msg)
{
	hwspc_out_rqst_d3_txcple_t *rqst_txcple;
	hwspc_out_resp_d3_txcple_t *resp_txcple;
	hwspc_cpleng_t *cpleng;
	hwspc_cple_t *txcple;
	uint16 expect_wr_idx;

	// Init locals
	cpleng = &dev->cpleng;
	txcple = &cpleng->txcple;
	rqst_txcple = (hwspc_out_rqst_d3_txcple_t *)rqst_msg;
	resp_txcple = (hwspc_out_resp_d3_txcple_t *)resp_msg;

	/* rqst fifo_wr_idx is where HW was told to start writing; advancing
	 * it by resp sdu_count WIs (mod ring_depth) should land exactly on
	 * resp fifo_wr_idx, where HW says it actually ended up.
	 */
	expect_wr_idx = BCM_RING_ADD_INDEX(txcple->ring_depth,
		rqst_txcple->fifo_wr_idx, resp_txcple->sdu_count);

	if (expect_wr_idx != resp_txcple->fifo_wr_idx) {
		HWSPC_ERROR(("%s: fifo_wr_idx mismatch: rqst fifo_wr_idx=%u pdu_count=%u "
			"sdu_count=%u (expect resp fifo_wr_idx=%u), "
			"resp fifo_wr_idx=%u pdu_count=%u sdu_count=%u rc=0x%x rc_parm=0x%x\n",
			HWSPC4b, rqst_txcple->fifo_wr_idx, rqst_txcple->pdu_count,
			rqst_txcple->sdu_count, expect_wr_idx,
			resp_txcple->fifo_wr_idx, resp_txcple->pdu_count,
			resp_txcple->sdu_count, resp_txcple->reason_code,
			resp_txcple->rc_parm));
		HWSPC_ASSERT(0);
	}

#if defined(HWSPC_AUDIT)
	{
		wl_msgbuf_ring_t *ring = wl_msgbuf_cmnring_get(dev->wl,
			WL_MSGBUF_D2H_COMMON_TXCMPL);
		uint16 rd_idx, wr_idx, ringid;

		ringid = WL_MSGBUF_RINGID(ring);
		rd_idx = wl_msgbuf_dma_indx_get(dev->wl,
				D2H_DMA_INDX_RD_UPD, ringid);
		wr_idx = wl_msgbuf_dma_indx_get(dev->wl,
				D2H_DMA_INDX_WR_UPD, ringid);
		hwspc_audit_txcple_cwi_dump(dev, ring->dma_buf.va,
			rd_idx, wr_idx, WL_MSGBUF_MAX(ring), "TxCPLE");
	}
#endif /* HWSPC_AUDIT */

	HWSPC_ASSERT(resp_txcple->fifo_id == HWSPC_CPLENG_TX);

	if (resp_txcple->trans_cmd == HWSPC_TRANS_CMD_TXCPLE_NOCOMMIT) {
		// Update the write index in D2H DMA index array
		wl_msgbuf_dma_indx_set(dev->wl, resp_txcple->fifo_wr_idx,
			D2H_DMA_INDX_WR_UPD, resp_txcple->fifo_id);
	}

#if defined(BCM_WL_NPO)
	if (WL_NPO_ENAB(dev->wl)) {
		/* TODO: In actual HWSPC hardware the HW CPL interrupt registers
		 * (Mode 1 doorbell) should autonomously wake network processor
		 * after completion - this SW wakeup may be redundant.  Remove
		 * this once HWSPC team confirms HW doorbell fires on this path. */
		wl_msgbuf_npo_wakeup(dev->wl,
			BCMPCIE_D2H_MSGRING_TX_COMPLETE_IDX);
	} else
#endif /* BCM_WL_NPO */
	{
		// Trigger MSGBUF TxCpl process.
		wl_msgbuf_cmnring_schedule_work(dev->wl, WL_MSGBUF_D2H_COMMON_TXCMPL);
	}

	// Retry cple commit for pending sublists
	hwspc_txcple_commit(dev);

	return resp_txcple->trans_id;
}

#endif /* HWSPC_TXCPLE_BUILD */

/* Flush both TX and RX completion engines to the host/runner, blocking until
 * each is drained (or gives up on stall/timeout - see
 * hwspc_txcple_flush_txcomplete()/hwspc_rxcple_flush_rxcomplete()).
 *
 * Called from exactly two places: hwspc_down() (before dev->up goes FALSE)
 * and hwspc_reinit() (before any teardown step runs) - i.e. while the
 * hardware and state machine are still up, so the sublists being flushed
 * here have not yet been reset/freed by hwspc_cpleng_deinit()'s teardown
 * sweep.
 */
void
hwspc_cple_flush(hwspc_dev_t *dev)
{
	HWSPC_RXCPLE_EXPR(hwspc_rxcple_flush_rxcomplete(dev));
	HWSPC_TXCPLE_EXPR(hwspc_txcple_flush_txcomplete(dev));
}
