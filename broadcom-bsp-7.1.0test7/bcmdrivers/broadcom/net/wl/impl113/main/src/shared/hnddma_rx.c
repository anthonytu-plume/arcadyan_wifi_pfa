/*
 * Generic Broadcom Home Networking Division (HND) DMA receive routines.
 * This supports the following chips: BCM42xx, 44xx, 47xx .
 *
 * Copyright (C) 2026, Broadcom. All Rights Reserved.
 *
 * Permission to use, copy, modify, and/or distribute this software for any
 * purpose with or without fee is hereby granted, provided that the above
 * copyright notice and this permission notice appear in all copies.
 *
 * THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
 * WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF
 * MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR ANY
 * SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
 * WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN ACTION
 * OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF OR IN
 * CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.
 *
 *
 * <<Broadcom-WL-IPTag/Open:>>
 *
 * $Id: hnddma_rx.c 877874 2026-08-24 17:20:35Z $
 */

/**
 * @file
 * @brief
 * Source file for HNDDMA module. This file contains the functionality for the RX data path.
 */

#include <bcm_cfg.h>
#include <typedefs.h>
#include <bcmdefs.h>
#include <bcmdevs.h>
#include <bcmstdlib_s.h>
#include <bcmpcie.h>
#include <osl.h>
#if defined(BCM_NBUFF)
#include <linux/nbuff.h>
#endif
#include <bcmendian.h>
#include <hndsoc.h>
#include <bcmutils.h>
#include <siutils.h>

#include <sbhnddma.h>
#include <hnddma.h>
#include "hnddma_priv.h"
#ifdef BCM_HWALITE
#include "mlc_export.h"
#endif /* BCM_HWALITE */
#include <hndd11.h>

#ifdef BCM_PCAP
#include <wlc_pcap.h>
#include <bcm_pcap.h>
#endif /* BCM_PCAP */
#include <wlc_pub.h>

#if defined(BCM_TX_MAC_LLC_OFFLOAD_NIC)
#include <wlc_pub.h>
#endif

#if !defined(OSL_CACHE_COHERENT)
#if defined(STB) || defined(BCM_ROUTER)
#define OSL_CACHE_INV_RX
#endif
#endif  /* ! OSL_CACHE_COHERENT */

/* Packets allocated from BPM have their data buffers pre-cache-invalidated */
#if defined(BCM_NBUFF_PKT) && (defined(CONFIG_BCM_BPM) || \
	defined(CONFIG_BCM_BPM_MODULE))
#define NBUFF_PKT_BPM /* Packet data buffers, are from BPM pool */
#endif /* BCM_NBUFF_PKT && CONFIG_BCM_BPM */

#if defined(D11_SPLIT_RX) && defined(DONGLEBUILD)
static bool dma_splitrxfill(dma_info_t *di);
#endif /* D11_SPLIT_RX */

#ifdef BULKRX_PKTLIST
static void *_dma_getnext_rxlist(dma_info_t *di, uint nbound, uint *rxfifocnt,
	bool forceall, uint32 fifo);
static void _dma_rx_prepare_rxlist(dma_info_t *di, void *head, rx_list_t *rx_list,
	uint32 fifo);
static void _dma_get_rx_proc_params(dma_info_t *di, uint nbound, bool forceall,
	uint32 fifo, uint32 *nrxd_p, uint16 *rxin_p, uint16 *rxout_p,
	uint16 *curr_p, uint16 *nproc_p, dma64dd_t **_rxd64_p,
	dma_rxfill_buf_ctx_t **buf_ctx_arr_p, dma_rxfill_buf_ctx_t **linked_buf_ctx_arr_p);
#endif /* BULKRX_PKTLIST */

#ifdef BCM_PCAP
static bool BCMFASTPATH dma_pcap_rxfill(hnddma_t *dmah);
static void BCMFASTPATH dma_pcap_rxreclaim(hnddma_t *dmah);
static uint16 BCMFASTPATH dma_pcap_rx_rs0cd_fixup(dma_info_t *di, uint16 rs0cd_hw);
#endif /* BCM_PCAP */

static void
_dma_update_num_dd(dma_info_t *di, int *num_dd)
{
#if defined(D11_SPLIT_RX)
	/* Descriptors will be jumped by 2 in
	 * case of sep_rxhdr and 1 otherwise.
	 */
	if (di->sep_rxhdr) {
		*num_dd -= 2;
	} else
#endif /* D11_SPLIT_RX */
	{
		*num_dd -= 1;
	}
}

#ifdef BULKRX_PKTLIST

#if defined(STS_XFER_PHYRXS_PKT)
/* For 6726/6765, PhyRx Status is transferred in headroom for Management frames but
 * dma_flags in HW RxStatus (d11rxhdr_t::dma_flags) is not set accordingly.
 * SW WAR to reset PhyRx Status length and read for non-zero
 */
void
dma_set_phyrxs_dma_flags_war(hnddma_t *dmah, bool phyrxs_dma_flags_war)
{
	dma_info_t *di = DI_INFO(dmah);
	ASSERT(di);

	di->phyrxs_dma_flags_war = phyrxs_dma_flags_war;
}
#endif /* STS_XFER_PHYRXS_PKT */

#ifdef PP_XPM
/* Calculate pull offset based on the extraheadroom, alignment requirement for
 * a rxpost buffer
 *
 * This offset will be used for PKTPULL
 */
static void
dma_datapull_offset_len(dma_info_t *di, uintptr addr, uint *pull_offset, uint *pktlen)
{
	uint alignment_req = BCM_DMA_RX_ALIGN_8BYTE_COUNT;
	uint extra_offset = 0;
	uint extra_pad = 0;
	uint len;

	extra_offset = di->rxextrahdrroom;
	len = di->rxbufsize + extra_offset;

#if defined(D11_SPLIT_RX)
	if (di->split_fifo) {
		/* With SplitRxMode, rxextrahdrroom already includes the alignment bytes */
		ASSERT(ISALIGNED((addr + extra_offset), alignment_req));
		BCM_REFERENCE(alignment_req);
	} else
#endif /* D11_SPLIT_RX */
	{
		len += alignment_req - 1;

		/* Calculate padding if addr or extra_offset is not aligned */
		if (!ISALIGNED((addr + extra_offset), alignment_req)) {
			extra_pad = (alignment_req - ((addr + extra_offset) % alignment_req));

			DMA_TRACE(("[%s:%d] %s Computing headroom/len rxbufsize %d extrahdroom %d "
				"rxbufsize %d extra_pad %d extra_offset %d addr %p\n",
				__FUNCTION__, __LINE__, di->name, di->rxbufsize, di->rxextrahdrroom,
				di->rxbufsize, extra_pad, extra_offset, (void *)addr));
		}

		/* Adjust extra_offset based on padding requirement */
		if (extra_pad) {
			extra_offset += extra_pad;
			len = len & ~(alignment_req - 1);

			DMA_TRACE(("[%s:%d] %s Computing headroom/len rxbufsize %d extrahdroom %d "
				"rxbufsize %d extra_pad %d extra_offset %d addr %p\n",
				__FUNCTION__, __LINE__, di->name, di->rxbufsize, di->rxextrahdrroom,
				di->rxbufsize, extra_pad, extra_offset, (void *)addr));
		}
	}

	*pktlen = len;
	*pull_offset = extra_offset;

	DMA_TRACE(("[%s:%d] %s Computing headroom/len rxbufsize %d extrahdroom %d "
		"rxbufsize %d BCMEXTRAHDROOM %d extra_pad %d extra_offset %d addr %p\n",
		__FUNCTION__, __LINE__, di->name, di->rxbufsize, di->rxextrahdrroom,
		di->rxbufsize, BCMEXTRAHDROOM, extra_pad, extra_offset, (void *)addr));

	return;
} /* dma_datapull_offset_len */

#if defined(D11_SPLIT_RX)
static bool BCMFASTPATH
dma_pp_xpm_splitrxfill(hnddma_t *dmah, uint16 *di_rxin, uint16 *di_rxout,
	dma64dd_t *_rxd64, uint32 rcvptrbase, uint32 nrxd, uint32 nrxpost,
	dma_rxfill_buf_ctx_t *buf_ctx_arr, uint32 fifo)
{
	dma_info_t *di = DI_INFO(dmah);
#if defined(BCM_HWALITE)
	dma_mlo_aux_info_t *linked_aux_info = NULL;
#endif
	dma64dd_t *_rxd640;
	dma_rxfill_buf_ctx_t *linked_buf_ctx_arr = NULL;
	dma_rxfill_buf_ctx_t *buf_ctx = NULL;
	osl_pkt_ctx_t pkt_ctx;
	void *pHead, *data;
	uint32 len, pull_offset;
	uint32 rcvptrbase0;
	uint16 rxin1, rxout1;
	uint16 rxin0, rxout0;
	uint16 rxactive1, rxactive0;
	uint32 flags = 0;
	uint n;
	uint i;
	dmaaddr_t pa;
	bool ring_empty = FALSE;

	/*
	 * Determine how many receive buffers we're lacking
	 * from the full complement, allocate, initialize,
	 * and post them, then update the chip rx lastdscr.
	 * Both DMA engines may not have same no. of lacking descrs
	 * Take MIN of both
	 */

	/* For split fifo fill, this function expects fifo-1 di to proceed further. */
	/* fifo-0 requests can be discarded since fifo-1 request will fill up both fifos */
	ASSERT(di->split_fifo == SPLIT_FIFO_1);
	ASSERT(fifo <= RX_FIFOS_MAX);

	rxin1 = *di_rxin;
	rxout1 = *di_rxout;
	rxactive1 = NRXDACTIVE_MLO(rxin1, rxout1, nrxd);

#if defined(BCM_HWALITE)
	if (IS_MLO_RXFIFO_AAP(fifo)) {
		uint64	fifo_addr_va;
		uint32 aap_nrxd, aap_nrxpost;

		/* When called for fifo6/8, retrieve fifo5/7
		 * details from linked_di->aux_info
		 */
		ASSERT(di->linked_di);
		ASSERT(di == di->linked_di->linked_di);
		linked_aux_info = DMA_MLO_AUX_INFO(di->linked_di, MLO_RXFIFO_TO_MLOUNIT(fifo));
		ASSERT(linked_aux_info);
		rxin0 = linked_aux_info->rxin;
		rxout0 = linked_aux_info->rxout;
		linked_buf_ctx_arr = linked_aux_info->buf_ctx_arr;

		mlc_hwalite_get_aux_rxdma_info(DMA_MLC_DEV(di->linked_di), fifo - 1,
			&aap_nrxd, &aap_nrxpost, &fifo_addr_va, &rcvptrbase0);
		_rxd640	= (dma64dd_t*)((uintptr)fifo_addr_va);
		rxactive0 = NRXDACTIVE_MLO(rxin0, rxout0, aap_nrxd);

		/* Always post same no of descriptors to fifo-0 & fifo-1 */
		/* While reposting , consider the fifo which has consumed least no of descriptors */
		n = MIN(di->nrxpost - rxactive1, aap_nrxpost - rxactive0);
	} else
#endif /* BCM_HWALITE */
	{
		rxin0 = di->linked_di->rxin;
		rxout0 = di->linked_di->rxout;
		_rxd640 = di->linked_di->rxd64;
		rcvptrbase0 = di->linked_di->rcvptrbase;
		rxactive0 = NRXDACTIVE_MLO(rxin0, rxout0, di->linked_di->nrxd);
		ASSERT(nrxd == di->linked_di->nrxd);
		/* Always post same no of descriptors to fifo-0 & fifo-1 */
		/* While reposting , consider the fifo which has consumed least no of descriptors */
		n = MIN(di->nrxpost - rxactive1, di->linked_di->nrxpost - rxactive0);
		linked_buf_ctx_arr = di->linked_di->buf_ctx_arr;
	}

	/* Assert that both DMA engines have same pktpools */
	ASSERT(di->pktpool == di->linked_di->pktpool);

	for (i = 0; i < n; i++) {
		/*
		 * PP_XPM data buffer:
		 * data:
		 * - Points to Headroom region and is posted to fifo1.
		 * - Contains 802.11 hdr + copy_count
		 * frag_data:
		 * - Points to Payload region and is posted to fifo0.
		 * - Contains 802.3 hdr + full payload
		 */
		OSL_PKT_CTX_INIT(&pkt_ctx);
		pkt_ctx.flags		= NBUFF_PKT_CTX_FLAGS_SPLITRX_MODE;
		pkt_ctx.fifo		= fifo;
		pkt_ctx.len		= di->rxbufsize;	/* RxFIFO-1 buffer length */
		pkt_ctx.frag_len	= di->linked_di->rxbufsize; /* RxFIFO-0 buffer length */

		DMA_RX_BUF_ALLOC(di, &pkt_ctx);
		if (pkt_ctx.pdata == NULL) {
			DMA_TRACE(("%s: %s: out of rxbufs\n",
				__FUNCTION__, di->name));
			if (i == 0) {
				if (dma_rxidle(dmah)) {
					DMA_TRACE(("%s: rxfill64: ring is empty !\n",
						di->name));
					ring_empty = TRUE;
				}
			}
			DMA_RXNOBUF(di) += (n - i);
#ifdef BPM_BULK_FREE
			linux_commit_pkt_free_list(DMA_OSH(di));
#endif /* BPM_BULK_FREE */
			break;
		}

		pHead = BCM_PDATA_TO_PHEAD(pkt_ctx.pdata);
		data = pkt_ctx.data;
		dma_datapull_offset_len(di, (uintptr)data, &pull_offset, &len);

		/* Move data pointer as per offset and alignment requirement
		 * This needs to be done before resetting the fist 4 bytes
		 */
		data = (void*)((uintptr)(data) + pull_offset);
		ASSERT(ISALIGNED((uintptr)data, 8));

		/* Save buffer context (RxFIFO-1) received from MPM/BPM */
		buf_ctx = &buf_ctx_arr[rxout1];
		buf_ctx->pHead = pHead;
		buf_ctx->pktid = pkt_ctx.frag_db_id;
		buf_ctx->data_offset = data - pHead;

		if (!di->rx_waitcomplete_enabled) {
			*(uint32 *)(data) = 0;
#if !defined(OSL_CACHE_COHERENT) && defined(linux) && defined(BCM_ROUTER)
			DMA_MAP(DMA_OSH(di), data, sizeof(uint32), DMA_TX, NULL, NULL);
#endif
		}

		OSL_VIRT_TO_PHYSADDR(DMA_OSH(di), data, pa);
		ASSERT(ISALIGNED(PHYSADDRLO(pa), 8));

		/* reset flags for each descriptor */
		flags = D64_CTRL1_SOF;
		if (rxout1 == (nrxd - 1)) {
			flags |= D64_CTRL1_EOT;
		}

		dma64_dd_upd(di, _rxd64, pa, rxout1, &flags, di->rxbufsize);
		rxout1 = NEXTRXD_MLO(rxout1, nrxd);

		/* Programming fifo0. This will hold converted 802.3 hdr.
		 * offset requirement is just 8 bytes here
		 */
		data = pkt_ctx.frag_data;
		dma_datapull_offset_len(di->linked_di, (uintptr)data,
				&pull_offset, &len);

		data = (void*)((uintptr)(data) + pull_offset);
		OSL_VIRT_TO_PHYSADDR(DMA_OSH(di->linked_di), data, pa);
		ASSERT(ISALIGNED(PHYSADDRLO(pa), 8));

		/* Save buffer context (RxFIFO-0) received from MPM/BPM */
		buf_ctx = &linked_buf_ctx_arr[rxout0];
		buf_ctx->pHead = pHead;
		buf_ctx->pktid = pkt_ctx.frag_db_id;
		buf_ctx->data_offset = data - pHead;

		/* reset flags for each descriptor */
		flags = D64_CTRL1_SOF;
		if (rxout0 == (nrxd - 1))
			flags |= D64_CTRL1_EOT;

		dma64_dd_upd(di->linked_di, _rxd640, pa,
			rxout0, &flags, di->linked_di->rxbufsize);
		rxout0 = NEXTRXD_MLO(rxout0, nrxd);
	}

	*di_rxout = rxout1;
#if defined(BCM_HWALITE)
	if (IS_MLO_RXFIFO_AAP(fifo)) {
		linked_aux_info->rxout = rxout0;
	} else
#endif /* BCM_HWALITE */
	{
		di->linked_di->rxout = rxout0;
	}

#ifdef BCM_HWALITE
	/* update the chip lastdscr pointer */
	if (mlc_hwalite_is_enable(DMA_MLC_DEV(di))) {
		/* MLO LD UPDATE is index based only */
		mlc_hwalite_rxfifo_ld_upd(DMA_MLC_DEV(di), fifo,
			(uint16)(B2I(rcvptrbase, sizeof(dma64dd_t)) + rxout1));
		mlc_hwalite_rxfifo_ld_upd(DMA_MLC_DEV(di), fifo - 1,
			(uint16)(B2I(rcvptrbase0, sizeof(dma64dd_t)) + rxout0));
	} else
#endif /* BCM_HWALITE */
	{
		/* update the chip lastdscr pointer */
		DMA64_RX_LD_UPD(di, rxout1);
		DMA64_RX_LD_UPD(di->linked_di, rxout0);
	}

	return !ring_empty;
}
#endif /* D11_SPLIT_RX */

/* Fetch a databuf from BPM/MPM pool and post to the descriptor ring.
 * Packet Context Structure is not attached to the data buffer at this stage. This is to
 * reduce the cache misses in the system. If we access both SKB and
 * databuf, both of them are pulled into cache evicting others which
 * is not desirable
 */
static bool BCMFASTPATH
_dma_pp_xpm_rxfill(hnddma_t *dmah, uint16 *di_rxin, uint16 *di_rxout,
	dma64dd_t *_rxd64, uint32 rcvptrbase, uint32 nrxd, uint32 nrxpost,
	dma_rxfill_buf_ctx_t *buf_ctx_arr, uint fifo)
{
	dma_info_t *di = DI_INFO(dmah);
	dma_rxfill_buf_ctx_t *buf_ctx = NULL;
	osl_pkt_ctx_t pkt_ctx;
	void *pHead, *data;
	uint32 len, pull_offset;
	uint16 rxin, rxout;
	uint16 rxactive;
	uint32 flags = 0;
	uint n = 0, i = 0;
	dmaaddr_t pa;
	bool ring_empty;

	/* PP_XPM APIs are not matured enough to handle
	 * all these combinations and legacy chips
	 */
	ASSERT(!DMA_HWA_RX(di));
	ASSERT(!di->sep_rxhdr);
	ASSERT((di->split_fifo == SPLIT_FIFO_1) ||
		(di->hnddma.dmactrlflags & DMA_CTRL_RX_ALIGN_8BYTE));
	ASSERT(!di->d11rx_war);
	ASSERT(!di->d11rx_war);
	ASSERT(!di->phyrxs_dma_flags_war);
	ASSERT(DMA_BULKRX_PATH(di));
	ASSERT(!DMA_PCAP_EN(di));
	ASSERT(di->pp_xpm_enab);
	ASSERT(fifo <= RX_FIFOS_MAX);

	ring_empty = FALSE;

#if defined(D11_SPLIT_RX)
	if (di->split_fifo) {
		return dma_pp_xpm_splitrxfill(dmah, di_rxin, di_rxout, _rxd64, rcvptrbase,
			nrxd, nrxpost, buf_ctx_arr, fifo);
	}
#endif /* D11_SPLIT_RX */

	/*
	 * Determine how many receive buffers we're lacking
	 * from the full complement, allocate, initialize,
	 * and post them, then update the chip rx lastdscr.
	 */

	rxin = *di_rxin;
	rxout = *di_rxout;
	rxactive = NRXDACTIVE_MLO(rxin, rxout, nrxd);

	/* if currently posted is more than requested, no need to do anything */
	if (MIN((nrxd), nrxpost) <= rxactive) {
		goto done;
	}

	/* No. of packets to post is : n = MIN(nrxd, nrxpost) - NRXDACTIVE;
	 */
	n = MIN(nrxd, nrxpost) - rxactive;

	DMA_TRACE(("%s: %s: post %d\n", __FUNCTION__, di->name, n));

	DMA_TRACE(("[%s:%d] %s fifo %d Start filling %d bufs rxin %d rxout %d\n",
		__FUNCTION__, __LINE__, di->name, fifo, n, *di_rxin, *di_rxout));

	for (i = 0; i < n; i++) {
		/*
		 * PP_XPM data buffer:
		 * Non-SplitRX mode uses both Headroom and Payload regions for
		 * 802.11hdr + Full payload.
		 * data - Is not guaranteed to be points to Start of Payload region (pData).
		 *
		 * Doesn't use frag_data
		 */
		OSL_PKT_CTX_INIT(&pkt_ctx);
		pkt_ctx.fifo	= fifo;
		pkt_ctx.len	= di->rxbufsize; /* RxFIFO-0 buffer length */

		DMA_RX_BUF_ALLOC(di, &pkt_ctx);
		if (pkt_ctx.pdata == NULL) {
			DMA_TRACE(("%s: %s: out of rxbufs\n",
				__FUNCTION__, di->name));

			if (i == 0) {
				if (dma_rxidle(dmah)) {
					DMA_TRACE(("%s: rxfill64: ring is empty !\n",
						di->name));
					ring_empty = TRUE;
				}
			}
			DMA_RXNOBUF(di) += (n - i);
#ifdef BPM_BULK_FREE
			linux_commit_pkt_free_list(DMA_OSH(di));
#endif /* BPM_BULK_FREE */
			break;
		}

		pHead = BCM_PDATA_TO_PHEAD(pkt_ctx.pdata);
		data = pkt_ctx.data;
		dma_datapull_offset_len(di, (uintptr)data, &pull_offset, &len);

		/* Move data pointer as per offset and alignment requirement
		 * This needs to be done before resetting the fist 4 bytes
		 */
		data = (void*)((uintptr)(data) + pull_offset);
		ASSERT(ISALIGNED((uintptr)data, 8));

		/* Save buffer context received from MPM/BPM */
		buf_ctx = &buf_ctx_arr[rxout];
		buf_ctx->pHead = pHead;
		buf_ctx->pktid = pkt_ctx.frag_db_id;
		buf_ctx->data_offset = data - pHead;

		DMA_TRACE(("[%s:%d] %s fifo %d filling idx %d with databuf %p rxin %d "
			"rxout %d pull_offset %d len %d aligned %d\n",
			__FUNCTION__, __LINE__, di->name, fifo, i, data,
			rxin, rxout, pull_offset, len, ISALIGNED((uintptr)data, 8)));

		if (!di->rx_waitcomplete_enabled) {
			*(uint32 *)(data) = 0;

#if !defined(OSL_CACHE_COHERENT) && defined(linux) && defined(BCM_ROUTER)
			DMA_MAP(DMA_OSH(di), data, sizeof(uint32), DMA_TX, NULL, NULL);
#endif
		}

		OSL_VIRT_TO_PHYSADDR(DMA_OSH(di), data, pa);
		ASSERT(ISALIGNED(PHYSADDRLO(pa), 8));

		/* reset flags for each descriptor */
		flags = D64_CTRL1_SOF;

		if (rxout == (nrxd - 1))
			flags |= D64_CTRL1_EOT;

		dma64_dd_upd(di, _rxd64, pa, rxout, &flags, di->rxbufsize);

		rxout = NEXTRXD_MLO(rxout, nrxd);
	} /* for n */

#if !defined(BULK_DESCR_FLUSH)
	*di_rxout = rxout;
#endif

#if !defined(OSL_CACHE_COHERENT)
#if defined(BULK_DESCR_FLUSH)
	{
		uint32 flush_cnt = NRXDACTIVE_MLO(*di_rxout, rxout, nrxd);

		if (rxout < *di_rxout) {
			DMA_MAP(DMA_OSH(di), &_rxd64[0], (sizeof(dma64dd_t) * rxout),
				DMA_TX, NULL, NULL);

			flush_cnt -= rxout;
		}

		DMA_MAP(DMA_OSH(di), &_rxd64[*di_rxout], (sizeof(dma64dd_t) * flush_cnt),
			DMA_TX, NULL, NULL);
	}
#endif /* BULK_DESCR_FLUSH */
#endif /* ! OSL_CACHE_COHERENT */

#if defined(BULK_DESCR_FLUSH)
	*di_rxout = rxout;
#endif

	ASSERT(rxin == *di_rxin);

#ifdef BCM_HWALITE
	/* update the chip lastdscr pointer */
	if (mlc_hwalite_is_enable(DMA_MLC_DEV(di))) {
		/* MLO LD UPDATE is index based only */
		mlc_hwalite_rxfifo_ld_upd(DMA_MLC_DEV(di), fifo,
			(uint16)(B2I(rcvptrbase, sizeof(dma64dd_t)) + rxout));
	} else
#endif /* BCM_HWALITE */
	{
		DMA64_RX_LD_UPD(di, rxout);
	}

	DMA_TRACE(("[%s:%d] %s fifo %d Filled %d databufs rxin %d rxout %d\n",
		__FUNCTION__, __LINE__, di->name, fifo, n, rxin, rxout));

done:
	return !ring_empty;
} /* _dma_pp_xpm_rxfill */

#ifdef BCM_HWALITE
static bool BCMFASTPATH
_dma_pp_xpm_mlo_aux_rxfill(hnddma_t *dmah, uint32 fifo)
{
	dma_info_t *di = DI_INFO(dmah);
	dma_mlo_aux_info_t *aux_info = NULL;
	uint64	fifo_addr_va;
	uint32	nrxd, nrxpost, rcvptrbase;
	dma64dd_t *_rxd64;
	bool ret = FALSE;
	uint32	mlo_unit = MLO_RXFIFO_TO_MLOUNIT(fifo);

	/* caller verified */
	ASSERT(IS_MLO_RXFIFO(fifo));
	/* fifo3 aux_info is holding info for fifo 5 and 7
	 * fifo4 aux_info is holding info for fifo 6 and 8
	 */
	aux_info = DMA_MLO_AUX_INFO(di, mlo_unit);

	ASSERT(aux_info);
	ASSERT(aux_info->buf_ctx_arr);

	mlc_hwalite_get_aux_rxdma_info(DMA_MLC_DEV(di),
		fifo, &nrxd, &nrxpost, &fifo_addr_va, &rcvptrbase);
	_rxd64 = (dma64dd_t*)((uintptr)fifo_addr_va);

	ret = _dma_pp_xpm_rxfill(dmah, &aux_info->rxin, &aux_info->rxout,
		_rxd64, rcvptrbase, nrxd, nrxpost, aux_info->buf_ctx_arr, fifo);

	return ret;
} /* _dma_pp_xpm_mlo_aux_rxfill */
#endif /* BCM_HWALITE */

static bool BCMFASTPATH
dma_pp_xpm_rxfill(hnddma_t *dmah)
{
	dma_info_t *di = DI_INFO(dmah);
	bool ret = FALSE;
	uint fifo;

	fifo = di->fifo;

	ret = _dma_pp_xpm_rxfill(dmah, &di->rxin, &di->rxout, di->rxd64,
		di->rcvptrbase, di->nrxd, di->nrxpost, di->buf_ctx_arr, fifo);

#ifdef BCM_HWALITE
	if (IS_MLO_RXFIFO(di->fifo) && (mlo_role(DMA_MLC_DEV(di)) == MLC_ROLE_MAP)) {
		uint32 mlo_unit;

		ASSERT(di->hnddma.dmactrlflags & DMA_CTRL_MLO_RXFIFO);

		/* Post buffers to Aux Fifo */
		FOREACH_MLO_AAP(DMA_MLC_DEV(di), mlo_unit) {
			ret = _dma_pp_xpm_mlo_aux_rxfill(dmah,
				MLO_MLOUNIT_TO_RXFIFO(mlo_unit, MLO_RXFIFO_TO_SPLITIDX(di->fifo)));
		}
	}
#endif /* BCM_HWALITE */

	return ret;
} /* dma_pp_xpm_rxfill */

/* Reclaim databuffers posted to RxDescriptors
 *
 * No XKBs are attached to databuffers and buffers are directly recycled to XPM pool.
 */
static void BCMFASTPATH
_dma_pp_xpm_rxreclaim(dma_info_t *di, uint32 fifo)
{
	dma_rxfill_buf_ctx_t *buf_ctx_arr = NULL;
	osl_pkt_ctx_t pkt_ctx;
	uint32	nrxd;
	uint16	rxin, rxout;
	uint16	nproc, curr;

	ASSERT(fifo <= RX_FIFOS_MAX);

	_dma_get_rx_proc_params(di, 0, TRUE, fifo, &nrxd, &rxin,
		&rxout, &curr, &nproc, NULL, &buf_ctx_arr, NULL);

	/* Free up data buffers */
	OSL_PKT_CTX_INIT(&pkt_ctx);

	while (rxin != curr) {

		pkt_ctx.pdata = BCM_PHEAD_TO_PDATA(buf_ctx_arr[rxin].pHead);
		pkt_ctx.frag_db_id = buf_ctx_arr[rxin].pktid;

#if defined(D11_SPLIT_RX)
		ASSERT(!di->split_fifo || (di->split_fifo == SPLIT_FIFO_1));
#endif /* D11_SPLIT_RX */

		DMA_RX_BUF_FREE(di, &pkt_ctx);

		rxin = NEXTRXD_MLO(rxin, nrxd);
		nproc--;
	}

	ASSERT(nproc == 0);
	ASSERT(rxin == rxout);
	ASSERT(curr == rxout);

#ifdef BCM_HWALITE
	if (IS_MLO_RXFIFO_AAP(fifo)) {
		dma_mlo_aux_info_t *aux_info = NULL;
		uint32 mlo_unit = MLO_RXFIFO_TO_MLOUNIT(fifo);

		ASSERT(mlo_unit <= DMA_MAX_MLO_AUX_LINKS);
		aux_info = DMA_MLO_AUX_INFO(di, mlo_unit);
		aux_info->rs0cd	= curr;
		aux_info->rxin	= rxin;
		DMA_CD_PEEK_SET(aux_info, curr);

#if defined(D11_SPLIT_RX)
		if (di->split_fifo) {
			dma_mlo_aux_info_t *linked_aux_info = NULL;
			linked_aux_info = DMA_MLO_AUX_INFO(di->linked_di, mlo_unit);
			linked_aux_info->rs0cd	= curr;
			linked_aux_info->rxin	= rxin;
			DMA_CD_PEEK_SET(linked_aux_info, curr);
		}
#endif /* D11_SPLIT_RX */
	} else
#endif /* BCM_HWALITE */
	{
		di->rs0cd	= curr;
		di->rxin	= rxin;
		di->rxavail	= nrxd - NRXDACTIVE_MLO(rxin, rxout, nrxd) - 1;
		DMA_CD_PEEK_SET(di, curr);

#if defined(D11_SPLIT_RX)
		if (di->split_fifo) {
			di->linked_di->rs0cd = curr;
			di->linked_di->rxin = di->rxin;
			di->linked_di->rxavail = di->rxavail;
			DMA_CD_PEEK_SET(di->linked_di, curr);
		}
#endif /* D11_SPLIT_RX */
	}
} /* _dma_pp_xpm_rxreclaim */

/* Fills di->trans_buf_ctx_arr[] with the packets from the ring. Packets are stored in the order
 * in which they were placed on the ring.
 * PP_XPM equivalent of _dma_getnext_rxlist()
 */
static void BCMFASTPATH
_dma_pp_xpm_getnext_rxpkts(dma_info_t *di, uint nbound, uint *rxfifocnt, bool forceall, uint32 fifo)
{
	dma_rxfill_buf_ctx_t *buf_ctx_arr = NULL;
	dma_rxfill_buf_ctx_t *linked_buf_ctx_arr = NULL;
#ifdef BCM_HWALITE
	dma_mlo_aux_info_t *aux_info = NULL;
#ifdef D11_SPLIT_RX
	dma_mlo_aux_info_t *linked_aux_info = NULL;
#endif /* D11_SPLIT_RX */
#endif /* BCM_HWALITE */
	void * data = NULL;
	uint32	nrxd;
	uint16	rxin, rxout;
	uint16	nproc, curr;

	/* PP_XPM APIs are not matured enough to handle
	 * all these combinations and legacy chips
	 */
	ASSERT(!DMA_HWA_RX(di));
	ASSERT(!di->sep_rxhdr);
	ASSERT((di->split_fifo == SPLIT_FIFO_1) ||
		(di->hnddma.dmactrlflags & DMA_CTRL_RX_ALIGN_8BYTE));
	ASSERT(!di->d11rx_war);
	ASSERT(!di->phyrxs_dma_flags_war);
	ASSERT(DMA_BULKRX_PATH(di));
	ASSERT(!DMA_PCAP_EN(di));
	ASSERT(fifo <= RX_FIFOS_MAX);

	ASSERT(forceall == FALSE);

	_dma_get_rx_proc_params(di, nbound, forceall, fifo,
		&nrxd, &rxin, &rxout, &curr, &nproc,
		NULL, &buf_ctx_arr, &linked_buf_ctx_arr);

	if ((nrxd == 0) || (nproc == 0)) {
		return;
	}

	/* Update actual number of buffers retrieved from RxFIFO decriptors */
	if (rxfifocnt != NULL) {
		*rxfifocnt += nproc;
	}

	/* - Collect data buffers in the transient array and update the DMA ring indices.
	 * - Issue CACHE prefill for RxStatus and 802.11 headers
	 * - WKB (SPC) preparation will be done after the error validations in
	 *   _dma_pp_xpm_rx_prepare_rxlist()
	 */
	{
		dma_rxfill_buf_ctx_t *buf_ctx = NULL;
		int i = 0;

		ASSERT(di->trans_buf_cnt == 0);
		ASSERT(nproc <= DMA_TRANS_BUF_CNT_MAX);

		for (i = 0; i < nproc; i++) {

#if defined(D11_SPLIT_RX)
			if (di->split_fifo) {
				/* Store buffer context for both RxFIFO-0 and RxFIFO-1 */
				buf_ctx = &buf_ctx_arr[rxin];
				di->trans_buf_ctx_arr[di->trans_buf_cnt] = *buf_ctx;
				di->trans_buf_cnt++;

				buf_ctx = &linked_buf_ctx_arr[rxin];
				di->linked_di->trans_buf_ctx_arr[di->linked_di->trans_buf_cnt] =
					*buf_ctx;
				di->linked_di->trans_buf_cnt++;

				/* Get the data pointer of 802.11 Header region (RxFIFO-1) */
				if (di->split_fifo == SPLIT_FIFO_1) {
					buf_ctx = &buf_ctx_arr[rxin];
				} else {
					buf_ctx = &linked_buf_ctx_arr[rxin];
				}

				data = buf_ctx->pHead + buf_ctx->data_offset;
			} else
#endif /* D11_SPLIT_RX */
			{
				buf_ctx = &buf_ctx_arr[rxin];
				di->trans_buf_ctx_arr[di->trans_buf_cnt] = *buf_ctx;
				di->trans_buf_cnt++;

				/* Get the data pointer of 802.11 Header region (RxFIFO-0) */
				data = buf_ctx->pHead + buf_ctx->data_offset;
			}

			/* Prefetch RxStatus and 802.11 header */
			OSL_PREFETCH(data);
			OSL_PREFETCH(data + 64);

			rxin = NEXTRXD_MLO(rxin, nrxd);
		}
	}

#ifdef BCM_HWALITE
	if (IS_MLO_RXFIFO_AAP(fifo)) {
		uint32	mlo_unit = MLO_RXFIFO_TO_MLOUNIT(fifo);

		ASSERT(mlo_unit <= DMA_MAX_MLO_AUX_LINKS);

		aux_info = DMA_MLO_AUX_INFO(di, mlo_unit);

		if (!SPP_NIC_ENAB(di)) {
			aux_info->rs0cd	= curr;
		}
		aux_info->rxin	= rxin;
#if defined(D11_SPLIT_RX)
		if (di->split_fifo) {
			linked_aux_info = DMA_MLO_AUX_INFO(di->linked_di, mlo_unit);
			linked_aux_info->rxin	    = rxin;
		}
#endif /* D11_SPLIT_RX */
	} else
#endif /* BCM_HWALITE */
	{

		if (!SPP_NIC_ENAB(di)) {
			di->rs0cd	= curr;
		}

		di->rxin	= rxin;
		di->rxavail	= nrxd - NRXDACTIVE_MLO(rxin, rxout, nrxd) - 1;

#if defined(D11_SPLIT_RX)
		if (di->split_fifo) {
			di->linked_di->rxin = di->rxin;
			di->linked_di->rxavail = di->rxavail;
		}
#endif /* D11_SPLIT_RX */
	}

	return;
} /* _dma_pp_xpm_getnext_rxpkts */
#endif /* PP_XPM */

/**
 * BULKRX_PKTLIST specific function
 * @param[inout] rx_list  Linked list of mpdus that were received
 */
/**
 * !! rx entry routine
 * returns a pointer to the list of next frame/frames received, or NULL if there are no more
 * DMA_CTRL_RXMULTI and DMA scattering(multiple buffers) is not supported yet
 */
void BCMFASTPATH
dma_rx(hnddma_t *dmah, rx_list_t *rx_list, uint nbound, uint fifo)
{
	dma_info_t *di = DI_INFO(dmah);
	void	*head;

#ifdef BCM_HWALITE
	/* dma_xx for MLO-NIC is supported only with HWALite */
	ASSERT(!IS_MLO_RXFIFO(fifo) || mlc_hwalite_is_enable(DMA_MLC_DEV(di)));
#endif /* BCM_HWALITE */

	rx_list->rxfifocnt = 0;
	head = _dma_getnext_rxlist(di, nbound, &rx_list->rxfifocnt,
		FALSE, fifo);

	_dma_rx_prepare_rxlist(di, head, rx_list, fifo);
}

/* Preparing packets received in multiple descriptors - PKTLINK has to be broken
 * and the fragments has to be linked using PKTNEXT.
 *
 * However, driver does not support such format, we free up these packets down the line
 */
static void
dma_rx_multi_buf_prepare_rxlist(dma_info_t *di, uint *rxfifocnt, void *head, int *_resid,
	uint8 tcm_maxsize, uint32 fifo)
{
	void *tail = NULL, *p = NULL;
	uint pkt_len;
	int resid = *_resid;
	uint32 rx_frm_sts;
	int num_dd; /* Number of DMA descriptors used for this packet. */

	rx_frm_sts = ltoh32(*(uint32 *)PKTDATA(DMA_OSH(di), head));
	num_dd = ((rx_frm_sts & D64_RX_FRM_STS_DSCRCNT) >> D64_RX_FRM_STS_DSCRCNT_SHIFT);

	/* Receive Frame Status Header DscrCntr (27:24) Contains one less
	 * than the number of DMA descriptors used to transfer this frame
	 * into memory. So incrementing it by 1 will give the actual number
	 * of DMA descriptors used for this transfer.
	 */
	num_dd++;
	_dma_update_num_dd(di, &num_dd);

	tail = head;

	while (num_dd > 0) {
		if (PKTLINK(tail) != NULL) {
			p = PKTLINK(tail);
		} else {
			/* DMA Rx need more packets than the budget
			 * Trigger SPP to advance cd_peek and feed new packets
			 * to SPP scheduler
			 */
			if (SPP_NIC_ENAB(di)) {
				DMA_SPP_CB(di)(DMA_WLC_CTX(di), di->fifo);
			}

			p = _dma_getnext_rxlist(di, 1, rxfifocnt, FALSE, fifo);
		}

		PKTSETNEXT(DMA_OSH(di), tail, p);
		if (p == NULL)
			break;

		pkt_len = MIN(resid, (int)di->rxbufsize);
#if defined(D11_SPLIT_RX)
		if (di->sep_rxhdr) {
			PKTSETLEN(DMA_OSH(di), p, MIN(pkt_len, tcm_maxsize));
		} else
#endif /* D11_SPLIT_RX */
		{
			PKTSETLEN(DMA_OSH(di), p, pkt_len);
		}

		PKTSETLINK(tail, NULL);
		tail = p;
		resid -= di->rxbufsize;
		/* Descriptors will be jumped by 2 in
		 * case of sep_rxhdr and 1 otherwise.
		 */
		_dma_update_num_dd(di, &num_dd);
	}

	if (head != tail) {
		PKTSETLINK(head, PKTLINK(tail));
		/* Terminate the link of the last fragments which is linked using PKTNEXT */
		PKTSETLINK(tail, NULL);
	}

#ifdef BCMDBG
	if (resid > 0) {
		DMA_ERROR(("%s: %s: fifo %d rxin %d rxout %d, hw_curr %d\n",
			di->name, __FUNCTION__, fifo,
			di->rxin, di->rxout, DMA64_RX_CD(di)));
		if (p != NULL) {
			DMA_ERROR(("%s: %s: all descriptors processed but only"
				" partial frame received (missing %d bytes)\n",
				di->name, __FUNCTION__, resid));
		}
	}
#endif /* BCMDBG */

	*_resid = resid;
} /* dma_rx_multi_buf_prepare_rxlist */

/* Free up giant packets received in multiple buffers - PKTLINK is adjusted
 * to point to next normal Rx buffers
 */
static void
dma_rx_multi_buf_free_rxlist(dma_info_t *di, void **head, void **head0, void *prev)
{
	void *free_p;

	free_p = *head;

	if (prev != NULL) {
		*head = PKTLINK(free_p);
		PKTSETLINK(prev, *head);
	} else {
		*head0 = *head = PKTLINK(free_p);
	}

	PKTSETLINK(free_p, NULL);
	PKTFREE(DMA_OSH(di), free_p, FALSE);
} /* dma_rx_multi_buf_free_rxlist */

#if defined(PP_XPM)
/* WKB variant API to handle packets received in multiple descriptors.
 *
 * Driver does not support such format, we just free up these buffers.
 */
static void
dma_pp_xpm_rx_multi_buf_prepare(dma_info_t *di, uint *rxfifocnt, dma_rxfill_buf_ctx_t *buf_ctx,
	int *_resid, uint32 fifo, int *pkt_idx_p)
{
	osl_pkt_ctx_t pkt_ctx;
	void	*data;
	uint	pkt_len;
	int	num_dd; /* Number of DMA descriptors used for this packet. */
	int	resid = *_resid;
	int	pkt_idx = *pkt_idx_p;
	uint32	rx_frm_sts;

#if defined(D11_SPLIT_RX)
	/* SplitRx frame should not recieve in multiple buffers */
	ASSERT(!di->split_fifo);
#endif /* D11_SPLIT_RX */
	/* WKB doesn't support multibuffer Rx processing (DMA_CTRL_RXMULTI)
	 * and the correspoding packet (multip buffers) will be dropped
	 */
	ASSERT((di->hnddma.dmactrlflags & DMA_CTRL_RXMULTI) == 0);

	data = buf_ctx->pHead + buf_ctx->data_offset;

	rx_frm_sts = ltoh32(*(uint32 *)data);
	num_dd = ((rx_frm_sts & D64_RX_FRM_STS_DSCRCNT) >> D64_RX_FRM_STS_DSCRCNT_SHIFT);

	DMA_RXGIANTS(di)++;

	OSL_PKT_CTX_INIT(&pkt_ctx);
	pkt_ctx.frag_db_id = buf_ctx->pktid;
	pkt_ctx.pdata = BCM_PHEAD_TO_PDATA(buf_ctx->pHead);
	DMA_RX_BUF_FREE(di, &pkt_ctx);

	/* Receive Frame Status Header DscrCntr (27:24) Contains one less
	 * than the number of DMA descriptors used to transfer this frame
	 * into memory. So incrementing it by 1 will give the actual number
	 * of DMA descriptors used for this transfer.
	 */
	num_dd++;
	_dma_update_num_dd(di, &num_dd);

	while (num_dd > 0) {

		if (pkt_idx == di->trans_buf_cnt) {
			/* Data buffers are not available in Transient pData array.
			 * Get one buffer from RxFIFO to process multibuffer frame
			 */
			di->trans_buf_cnt = 0;
			pkt_idx = 0;

			/* DMA Rx need more packets than the SPP budget
			 * So trigger SPP to advance cd_peek and feed new packets
			 * to SPP scheduler to adjust the SPP accounting.
			 */
			if (SPP_NIC_ENAB(di)) {
				DMA_SPP_CB(di)(DMA_WLC_CTX(di), di->fifo);
			}
			_dma_getnext_rxlist(di, 1, rxfifocnt, FALSE, fifo);
			ASSERT(di->trans_buf_cnt <= 1);
		}

		if (pkt_idx < di->trans_buf_cnt) {
			buf_ctx = &di->trans_buf_ctx_arr[pkt_idx];
			pkt_idx++;
		} else {
			buf_ctx = NULL;
			break;
		}

		data = buf_ctx->pHead + buf_ctx->data_offset;
		pkt_len = MIN(resid, (int)di->rxbufsize);

		pkt_ctx.frag_db_id = buf_ctx->pktid;
		pkt_ctx.pdata = BCM_PHEAD_TO_PDATA(buf_ctx->pHead);
		DMA_RX_BUF_FREE(di, &pkt_ctx);

		resid -= di->rxbufsize;
		/* Descriptors will be jumped by 2 in
		 * case of sep_rxhdr and 1 otherwise.
		 */
		_dma_update_num_dd(di, &num_dd);
	}

#ifdef BCMDBG
	if (resid > 0) {
		DMA_ERROR(("%s: %s: fifo %d rxin %d rxout %d, hw_curr %d\n",
			di->name, __FUNCTION__, fifo,
			di->rxin, di->rxout, DMA64_RX_CD(di)));
		if (buf_ctx != NULL) {
			DMA_ERROR(("%s: %s: all descriptors processed but only"
				" partial frame received (missing %d bytes)\n",
				di->name, __FUNCTION__, resid));
		}
	}
#endif /* BCMDBG */

	*_resid = resid;
	*pkt_idx_p = pkt_idx;

} /* dma_pp_xpm_rx_multi_buf_prepare */

/* WKB equivalent of _dma_rx_prepare_rxlist()
 * Performs the following activities
 * - Validates the received data buffer
 * - SPC prepartion
 * - Prepare list of packets (SPC) to handoff to WLAN
 */
static void
_dma_pp_xpm_rx_prepare_rxlist(dma_info_t *di, rx_list_t *rx_list, uint32 fifo)
{
	dma_rxfill_buf_ctx_t *buf_ctx = NULL;
	osl_pkt_ctx_t	pkt_ctx;
	void	*pdata, *data, *pkt;
	void	*head = NULL;
	void	*tail = NULL;
	uint	len, pkt_len;
#if defined(D11_SPLIT_RX)
	dma_rxfill_buf_ctx_t *frag_buf_ctx = NULL;
	void	*frag_data = NULL;
	uint	frag_len = 0;
#endif /* D11_SPLIT_RX */
	int	resid = 0;
	int	pkt_idx;
	uint	rxoffset;
	uint32	pktid = 0;

	BCM_REFERENCE(pktid);

#ifdef HW_HDR_CONVERSION
	/* Even with splitmode-4, dongle receives DMA done interrupt for both
	 * fifo-0 & fifo-1. So depending upon which DMA finishes first dongle
	 * firmware may pick up either di[0] or di[1] to start procssing the
	 * local packet. Always force fifo-1 rxoffset since fifo-0 rxoffset
	 * is invalid for local data section.
	 */
	if (di->split_fifo == SPLIT_FIFO_0) {
		rxoffset = di->linked_di->rxoffset;
	} else
#endif /* HW_HDR_CONVERSION */
	{
		rxoffset = di->rxoffset;
	}

	ASSERT(di->trans_buf_cnt <= DMA_TRANS_BUF_CNT_MAX);

	pkt_idx = 0;
	while (pkt_idx < di->trans_buf_cnt) {

		OSL_PKT_CTX_INIT(&pkt_ctx);

#if defined(D11_SPLIT_RX)
		if (di->split_fifo) {
			/* Prepare WKB for the RxFIFO-1 (802.11 HDR) buffer and
			 * Fill RxFIFO-0 (802.3) into WKB frag[0].
			 */
			if (di->split_fifo == SPLIT_FIFO_1) {
				buf_ctx = &di->trans_buf_ctx_arr[pkt_idx];
				frag_buf_ctx = &di->linked_di->trans_buf_ctx_arr[pkt_idx];
				frag_len = di->linked_di->rxbufsize;
			} else {
				buf_ctx = &di->linked_di->trans_buf_ctx_arr[pkt_idx];
				frag_buf_ctx = &di->trans_buf_ctx_arr[pkt_idx];
				frag_len = di->rxbufsize;
			}

			ASSERT(buf_ctx->pHead == frag_buf_ctx->pHead);
			ASSERT(buf_ctx->pktid == frag_buf_ctx->pktid);

			pktid = buf_ctx->pktid;
			pdata = BCM_PHEAD_TO_PDATA(buf_ctx->pHead);
			data = buf_ctx->pHead + buf_ctx->data_offset;
			frag_data = frag_buf_ctx->pHead + frag_buf_ctx->data_offset;
			pkt_idx++;
		} else
#endif /* D11_SPLIT_RX */
		{
			/* Prepare WKB for the RxFIFO-0 (802.11) buffer */
			buf_ctx = &di->trans_buf_ctx_arr[pkt_idx];
			pdata = BCM_PHEAD_TO_PDATA(buf_ctx->pHead);
			data = buf_ctx->pHead + buf_ctx->data_offset;
			pktid = buf_ctx->pktid;
			pkt_idx++;
		}

#if !(defined(STB) || defined(BCM_ROUTER))
		len = ltoh16(*(uint16 *)(data));
#else  /* !(STB || BCM_ROUTER) */

		if (di->rx_waitcomplete_enabled) {
			len = ltoh16(*(uint16 *)(data));
		} else {
			int read_count = 0;
			for (read_count = 200; read_count; read_count--) {
				len = ltoh16(*(uint16 *)(data));
				if (len != 0)
					break;
#if !defined(OSL_CACHE_COHERENT)
				DMA_MAP(DMA_OSH(di), data, sizeof(uint16),
					DMA_RX, NULL, NULL);
#endif
				OSL_DELAY(1);
			}

			if (!len) {
				DMA_ERROR(("%s: %s: fifo %d frame length (%d)."
					"Packet is not ready, Big Hammer\n",
					di->name, __FUNCTION__, fifo, len));

				pkt_ctx.frag_db_id = pktid;
				pkt_ctx.pdata = pdata;
				DMA_RX_BUF_FREE(di, &pkt_ctx);
				DMA_RXGIANTS(di)++;
				continue;
			}
		}
#endif /* !(STB || BCM_ROUTER) */

		DMA_TRACE(("%s: %s: fifo %d len %d\n", di->name, __FUNCTION__, fifo, len));

		/* set actual length */
		pkt_len = MIN((rxoffset + len), di->rxbufsize);

		resid = len - (di->rxbufsize - rxoffset);

		if (resid <= 0) {
			/* Single frame, all good */
		} else if (di->hnddma.dmactrlflags & DMA_CTRL_RXSINGLE) {
			DMA_ERROR(("%s: %s: fifo %d corrupted length (%d). "
				"Frame received in multiple buffers\n",
				di->name, __FUNCTION__, fifo, len));

			pkt_ctx.frag_db_id = pktid;
			pkt_ctx.pdata = pdata;
			DMA_RX_BUF_FREE(di, &pkt_ctx);
			DMA_RXGIANTS(di)++;
			continue;
		} else {
			/* multi-buffer rx */
			DMA_ERROR(("%s: %s: fifo %d Frame received in multiple buffers\n"
				"\tlen %d resid %d rxbufsize %d rxoffset %d\n",
				di->name, __FUNCTION__, fifo, len, resid, di->rxbufsize, rxoffset));

			dma_pp_xpm_rx_multi_buf_prepare(di, &rx_list->rxfifocnt,
				buf_ctx, &resid, fifo, &pkt_idx);

			continue;
		}

		pkt_ctx.pdata	= pdata;
		pkt_ctx.data	= data;
		pkt_ctx.len	= pkt_len;
		pkt_ctx.fifo	= fifo;
		pkt_ctx.flags	= 0;
		pkt_ctx.frag_db_id = pktid;

#if defined(D11_SPLIT_RX)
		if (di->split_fifo) {
			/* SplitRxMode */
			pkt_ctx.flags	|= NBUFF_PKT_CTX_FLAGS_SPLITRX_MODE;
			pkt_ctx.frag_data = frag_data;
			pkt_ctx.frag_len = frag_len;
		}
#endif /* D11_SPLIT_RX */

		pkt = DMA_RX_PKT_PREP(di, &pkt_ctx);
		if (pkt == NULL) {
			/* Appended to SPC */
			continue;
		}

		ASSERT(PKTLINK(pkt) == NULL);
		if (tail) {
			PKTSETLINK(tail, pkt);
			tail = pkt;
		} else {
			ASSERT(head == NULL);
			head = tail = pkt;
		}

	} /* End While() */

	/* All buffers from Transient array should be consumed */
	ASSERT(pkt_idx == di->trans_buf_cnt);
	di->trans_buf_cnt = 0;
#if defined(D11_SPLIT_RX)
	if (di->split_fifo) {
		ASSERT(pkt_idx == di->linked_di->trans_buf_cnt);
		di->linked_di->trans_buf_cnt = 0;
	}
#endif /* D11_SPLIT_RX */

	rx_list->rx_head = head;
	rx_list->rx_tail = tail;
} /* _dma_pp_xpm_rx_prepare_rxlist */
#endif /* PP_XPM */

static void
_dma_rx_prepare_rxlist(dma_info_t *di, void *head, rx_list_t *rx_list, uint32 fifo)
{
	void *head0, *prev = NULL;
	uint len;
	uint pkt_len;
	int resid = 0;
	uint tcm_maxsize = 0;		/* max size of tcm descriptor */
	void *data, *free_p;
	uint rxoffset;

#if defined(PP_XPM)
	if (di->pp_xpm_enab) {
		ASSERT(head == NULL);
		_dma_pp_xpm_rx_prepare_rxlist(di, rx_list, fifo);
		return;
	}
#endif /* PP_XPM */

	head0 = head;

#ifdef HW_HDR_CONVERSION
	/* Even with splitmode-4, dongle receives DMA done interrupt for both
	 * fifo-0 & fifo-1. So depending upon which DMA finishes first dongle
	 * firmware may pick up either di[0] or di[1] to start procssing the
	 * local packet. Always force fifo-1 rxoffset since fifo-0 rxoffset
	 * is invalid for local data section.
	 */
	if (di->split_fifo == SPLIT_FIFO_0) {
		rxoffset = di->linked_di->rxoffset;
	} else
#endif /* HW_HDR_CONVERSION */
	{
		rxoffset = di->rxoffset;
	}

	while (head != NULL) {
		data = PKTDATA(DMA_OSH(di), head);

#if !(defined(STB) || defined(BCM_ROUTER))
		len = ltoh16(*(uint16 *)(data));
#else  /* !(STB || BCM_ROUTER) */
		if (di->rx_waitcomplete_enabled) {
			len = ltoh16(*(uint16 *)(data));
		} else {
			int read_count = 0;
			for (read_count = 200; read_count; read_count--) {
				len = ltoh16(*(uint16 *)(data));
				if (len != 0)
					break;
#if !defined(OSL_CACHE_COHERENT)
				DMA_MAP(DMA_OSH(di), data, sizeof(uint16),
					DMA_RX, NULL, NULL);
#endif
				OSL_DELAY(1);
			}

			if (!len) {
				DMA_ERROR(("%s: %s: fifo %d frame length (%d)."
					"Packet is not ready, Big Hammer\n",
					di->name, __FUNCTION__, fifo, len));
				free_p = head;

				if (prev != NULL) {
					head = PKTLINK(free_p);
					PKTSETLINK(prev, head);
				} else {
					head0 = head = PKTLINK(free_p);
				}
				PKTSETLINK(free_p, NULL);

				PKTFREE(DMA_OSH(di), free_p, FALSE);
				DMA_RXGIANTS(di)++;
				continue;
			}
		}
#endif /* !(STB || BCM_ROUTER) */
		DMA_TRACE(("%s: %s: fifo %d len %d\n", di->name, __FUNCTION__, fifo, len));

		/* set actual length */
		pkt_len = MIN((rxoffset + len), di->rxbufsize);

#if defined(D11_SPLIT_RX)
		if (di->sep_rxhdr) {
			/* If separate desc feature is enabled, set length for lcl & host pkt */
			tcm_maxsize = PKTLEN(DMA_OSH(di), head);
			/* Dont support multi buffer pkt for now */
			if (pkt_len <= tcm_maxsize) {
				/* Full pkt sitting in TCM */
				PKTSETLEN(DMA_OSH(di), head, pkt_len);	/* LCL pkt length */
				PKTSETFRAGUSEDLEN(DMA_OSH(di),
					head, 0);	/* Host segment length */
			} else {
				/* Pkt got split between TCM and host */
				PKTSETLEN(DMA_OSH(di), head,
					tcm_maxsize);	/* LCL pkt length */
				/* use PKTFRAGUSEDLEN to indicate actual length dma ed  by d11 */
				/* Cant use PKTFRAGLEN since if need to reclaim this */
				/* we need fraglen intact */
				PKTSETFRAGUSEDLEN(DMA_OSH(di), head,
					(pkt_len - tcm_maxsize)); /* Host segment length */
			}
		} else
#endif /* D11_SPLIT_RX */
		{
			PKTSETLEN(DMA_OSH(di), head, pkt_len);
		}

		resid = len - (di->rxbufsize - rxoffset);

		if (resid <= 0) {
			/* Single frame, all good */
		} else if (di->hnddma.dmactrlflags & DMA_CTRL_RXSINGLE) {
			DMA_ERROR(("%s: %s: fifo %d corrupted length (%d). "
				"Frame received in multiple buffers\n",
				di->name, __FUNCTION__, fifo, len));
			DMA_RXGIANTS(di)++;

			free_p = head;
			if (prev != NULL) {
				head = PKTLINK(free_p);
				PKTSETLINK(prev, head);
			} else {
				head0 = head = PKTLINK(free_p);
			}

			PKTSETLINK(free_p, NULL);

			PKTFREE(DMA_OSH(di), free_p, FALSE);
			continue;
		} else {
			/* multi-buffer rx */
			dma_rx_multi_buf_prepare_rxlist(di, &rx_list->rxfifocnt,
				head, &resid, tcm_maxsize, fifo);

			if ((di->hnddma.dmactrlflags & DMA_CTRL_RXMULTI) == 0) {
#ifdef WL_EAP_REKEY_WAR
				if (!di->dis_msgs)
#endif
				{
					DMA_ERROR(("%s: %s: fifo %d bad frame length (%d), "
						"Frame received in "
						"multiple buffers\n", di->name, __FUNCTION__,
						fifo, len));
				}
				DMA_RXGIANTS(di)++;
				dma_rx_multi_buf_free_rxlist(di, &head,
					&head0, prev);
				continue;
			}
		}

		prev = head;
		head = PKTLINK(head);
	} /* End While() */

	rx_list->rx_head = head0;
	rx_list->rx_tail = prev;
} /* _dma_rx_prepare_rxlist */

#else /* ! BULKRX_PKTLIST */

/**
 * !! rx entry routine
 * returns a pointer to the next frame received, or NULL if there are no more
 *   if DMA_CTRL_RXMULTI is defined, DMA scattering(multiple buffers) is supported
 *	  with pkts chain
 *   otherwise, it's treated as giant pkt and will be tossed.
 *   The DMA scattering starts with normal DMA header, followed by first buffer data.
 *   After it reaches the max size of buffer, the data continues in next DMA descriptor
 *   buffer WITHOUT DMA header
 *
 * !BULKRX_PKTLIST specific function.
 */
void * BCMFASTPATH
dma_rx(hnddma_t *dmah)
{
	dma_info_t *di = DI_INFO(dmah);

	void *p, *head, *tail;
	uint len = 0;
	uint pkt_len = 0;
	int resid = 0;
#if defined(D11_SPLIT_RX)
	uint tcm_maxsize = 0;		/* max size of tcm descriptor */
#endif /* D11_SPLIT_RX */
	void *data;

next_frame:
	head = dma_getnextrxp(dmah, FALSE);
	if (head == NULL)
		return (NULL);

#if defined(D11_SPLIT_RX)
	if (di->split_fifo == SPLIT_FIFO_0) {
		/* Fifo-0 handles all host address */
		/* Below PKT ops are not valid for host pkts */
		goto ret;
	}
#endif /* D11_SPLIT_RX */

	data = PKTDATA(DMA_OSH(di), head);

#if !(defined(STB) || defined(BCM_ROUTER))
	len = ltoh16(*(uint16 *)(data));
#else  /* !(STB || BCM_ROUTER) */
	if (di->rx_waitcomplete_enabled) {
		len = ltoh16(*(uint16 *)(data));
	} else {
		int read_count = 0;
		for (read_count = 200; read_count; read_count--) {
			len = ltoh16(*(uint16 *)(data));
			if (len != 0)
				break;
#if !defined(OSL_CACHE_COHERENT)
			DMA_MAP(DMA_OSH(di), data, sizeof(uint16), DMA_RX, NULL, NULL);
#endif
			OSL_DELAY(1);
		}

		if (!len) {
			DMA_ERROR(("%s: dma_rx: frame length (%d) packet not ready, Big Hammer\n",
				di->name, len));
			PKTFREE(DMA_OSH(di), head, FALSE);
			goto next_frame;
		}
	}
#endif /* !(STB || BCM_ROUTER) */
	DMA_TRACE(("%s: dma_rx len %d\n", di->name, len));

	/* set actual length */
	pkt_len = MIN((di->rxoffset + len), di->rxbufsize);

#if defined(D11_SPLIT_RX)
	if (di->sep_rxhdr) {
		/* If separate desc feature is enabled, set length for lcl & host pkt */
		tcm_maxsize = PKTLEN(DMA_OSH(di), head);
		/* Dont support multi buffer pkt for now */
		if (pkt_len <= tcm_maxsize) {
			/* Full pkt sitting in TCM */
			PKTSETLEN(DMA_OSH(di), head, pkt_len);	/* LCL pkt length */
			PKTSETFRAGUSEDLEN(DMA_OSH(di), head, 0);	/* Host segment length */
		} else {
			/* Pkt got split between TCM and host */
			PKTSETLEN(DMA_OSH(di), head, tcm_maxsize);	/* LCL pkt length */
			/* use PKTFRAGUSEDLEN to indicate actual length dma ed  by d11 */
			/* Cant use PKTFRAGLEN since if need to reclaim this */
			/* we need fraglen intact */
			PKTSETFRAGUSEDLEN(DMA_OSH(di), head,
				(pkt_len - tcm_maxsize)); /* Host segment length */
		}
	} else
#endif /* D11_SPLIT_RX */
	{
		PKTSETLEN(DMA_OSH(di), head, pkt_len);
	}

	resid = len - (di->rxbufsize - di->rxoffset);

	if (resid <= 0) {
		/* Single frame, all good */
	} else if (di->hnddma.dmactrlflags & DMA_CTRL_RXSINGLE) {
		DMA_ERROR(("%s: dma_rx: corrupted length (%d). "
			"Frame received in multiple buffers\n", di->name, len));
		PKTFREE(DMA_OSH(di), head, FALSE);
		DMA_RXGIANTS(di)++;
		goto next_frame;
	} else {
		/* multi-buffer rx */
		uint32 rx_frm_sts;
		int num_dd; /* Number of DMA descriptors used for this packet. */
#ifdef BCMDBG
		/* get rid of compiler warning */
		p = NULL;
#endif /* BCMDBG */
		tail = head;

#if defined(PP_XPM)
		ASSERT(!di->pp_xpm_enab);
#endif /* PP_XPM */

		rx_frm_sts = ltoh32(*(uint32 *)(PKTDATA(DMA_OSH(di), head)));
		num_dd = ((rx_frm_sts & D64_RX_FRM_STS_DSCRCNT) >>
			D64_RX_FRM_STS_DSCRCNT_SHIFT);

		/* Receive Frame Status Header DscrCntr (27:24) Contains one less
		 * than the number of DMA descriptors used to transfer this frame
		 * into memory. So incrementing it by 1 will give the actual number
		 * of DMA descriptors used for this transfer.
		 */
		num_dd++;
		_dma_update_num_dd(di, &num_dd);
		while (num_dd > 0 && (p = dma_getnextrxp(dmah, FALSE))) {
			PKTSETNEXT(DMA_OSH(di), tail, p);
			pkt_len = MIN(resid, (int)di->rxbufsize);
#if defined(D11_SPLIT_RX)
			if (di->sep_rxhdr)
				PKTSETLEN(DMA_OSH(di), p, MIN(pkt_len, tcm_maxsize));
			else
#endif /* D11_SPLIT_RX */
				PKTSETLEN(DMA_OSH(di), p, pkt_len);

			tail = p;
			resid -= di->rxbufsize;
			/* Descriptors will be jumped by 2 in
			 * case of sep_rxhdr and 1 otherwise.
			 */
			_dma_update_num_dd(di, &num_dd);
		}

#ifdef BCMDBG
		if (resid > 0) {
			DMA_ERROR(("%s: dma_rx: rxin %d rxout %d, hw_curr %d\n",
				di->name, di->rxin, di->rxout, DMA64_RX_CD(di)));
			ASSERT(p == NULL);
		}
#endif /* BCMDBG */

		if ((di->hnddma.dmactrlflags & DMA_CTRL_RXMULTI) == 0) {
#ifdef WL_EAP_REKEY_WAR
			if (!di->dis_msgs)
#endif /* WL_EAP_REKEY_WAR */
			{
				DMA_ERROR(("%s: dma_rx: bad frame length (%d), frmsts (0x%08x). "
					"Frame received in multiple buffers\n",
					di->name, len, rx_frm_sts));
			}
			PKTFREE(DMA_OSH(di), head, FALSE);
			DMA_RXGIANTS(di)++;
			goto next_frame;
		}
	}

ret:
	return (head);
}
#endif /* ! BULKRX_PKTLIST */

#ifdef BCM_HWALITE
/* Refill buffers in descriptor rings of MLO AUX links */
static void BCMFASTPATH
_dma_mlo_aux_rxfill(hnddma_t *dmah, uint32 fifo)
{
	dma_info_t	*di = DI_INFO(dmah);
	dma_mlo_aux_info_t *aux_info;
	dma64dd_t	*_rxd64;	/* pointer to dma64 rx descriptor ring */
	void		*p, *tail = NULL;
	dmaaddr_t	pa;
	uint64	fifo_addr_va;
	uint	alignment_req = BCM_DMA_RX_ALIGN_8BYTE_COUNT;
	uint	n, i;
	uint	extra_offset = 0, extra_pad = 0;
	uint32	nrxd, nrxpost, rcvptrbase;
	uint32	flags = 0;
	uint16	rxin, rxout;
	uint16	rxactive;
	uint32	mlo_unit = MLO_RXFIFO_TO_MLOUNIT(fifo);

	/* caller verified */
	ASSERT(IS_MLO_RXFIFO(fifo));
	/* This flag will only be enabled if MLO is enabled and configured */
	ASSERT(di->hnddma.dmactrlflags & DMA_CTRL_MLO_RXFIFO);
	ASSERT((mlo_role(DMA_MLC_DEV(di)) == MLC_ROLE_MAP));
	ASSERT(di->hnddma.dmactrlflags & DMA_CTRL_DESC_BASE_IDX_UPD);

	/* Aux fifo fill on MAP MLO Fifos */
	/* We already have skipped rxfill for aux. So this
	 * block should be executed only for main with the di
	 * of main. And in the same context we need to post
	 * buffers for all the participating aux
	 */
	ASSERT(!DMA_HWA_RX(di));
	ASSERT(!di->sep_rxhdr);
	ASSERT((di->split_fifo == SPLIT_FIFO_1) ||
		(di->hnddma.dmactrlflags & DMA_CTRL_RX_ALIGN_8BYTE));
	ASSERT(!di->d11rx_war);
	ASSERT(DMA_BULKRX_PATH(di));
	/* for D11rev >=128, BCM_DMA_RX_ALIGN_8BYTE will be set */
	/* d11rx_war will not be set */

	/*
	 * Determine how many receive buffers we're lacking
	 * from the full complement, allocate, initialize,
	 * and post them, then update the chip rx lastdscr.
	 */

	/* get parames for aux */
	ASSERT(mlo_unit <= DMA_MAX_MLO_AUX_LINKS);
	aux_info = DMA_MLO_AUX_INFO(di, mlo_unit);
	rxin  = aux_info->rxin;
	rxout = aux_info->rxout;
	mlc_hwalite_get_aux_rxdma_info(DMA_MLC_DEV(di),
		fifo, &nrxd, &nrxpost, &fifo_addr_va, &rcvptrbase);
	_rxd64 = (dma64dd_t*)((uintptr)fifo_addr_va);

	rxactive = NRXDACTIVE_MLO(rxin, rxout, nrxd);

	/* if currently posted is more than requested, no need to do anything */
	if (nrxpost <= rxactive) {
		return;
	}

	/* No. of packets to post is : n = MIN(nrxd, nrxpost) - NRXDACTIVE;
	 * But, if (dpp/descriptors per packet > 1), we need this adjustment.
	 */
	n = MIN((nrxd), nrxpost) - rxactive;

	/* Assuming rxbufsize will be same for both the links so we can derive
	 * it from main's di. Same with extra_offset computation
	 */

	DMA_TRACE(("%s: %s: post %d mlo_unit %d\n", di->name, __FUNCTION__, n, mlo_unit));

	if (di->rxbufsize > BCMEXTRAHDROOM)
		extra_offset = di->rxextrahdrroom;

	/* Using Main's pool */
	tail = aux_info->dma_rx_pkt_list.tail_pkt;

	for (i = 0; i < n; i++) {
		/* the di->rxbufsize doesn't include the extra headroom, we need to add it to the
		   size to be allocated
		*/
		/* BCMPKTPOOL Not enabled for NIC */
		uint32 len = di->rxbufsize + extra_offset + alignment_req - 1;

#if defined(NBUFF_PKT_BPM)
		p = PKTPOOLGET(DMA_OSH(di), len); /* Use BPM packets and data buffers */
#else
		p = PKTGET(DMA_OSH(di), len, FALSE);
#endif /* NBUFF_PKT_BPM */

		if (p == NULL) {
			DMA_TRACE(("%s: %s: mlo_unit %d out of rxbufs\n",
				di->name, __FUNCTION__, mlo_unit));
			DMA_RXNOBUF(di) += (n - i);
			break;
		}

		if (extra_offset)
			PKTPULL(DMA_OSH(di), p, extra_offset);

		/* Adjust the address of p for address alignment */
		if (alignment_req > 1) {
			extra_pad = (alignment_req - (uintptr)PKTDATA(DMA_OSH(di), p)) &
				(alignment_req - 1);

			if (extra_pad) {
				PKTPULL(DMA_OSH(di), p, extra_pad);
			}

			PKTSETLEN(DMA_OSH(di), p,
				PKTLEN(DMA_OSH(di), p) & ~(alignment_req - 1));
		}

		if (!di->rx_waitcomplete_enabled) {
			*(uint32 *)(PKTDATA(DMA_OSH(di), p)) = 0;
		}

		ASSERT(!di->phyrxs_dma_flags_war);

#if !defined(OSL_CACHE_COHERENT)

#if defined(linux) && (defined(BCM47XX_CA9) || defined(BCA_HNDROUTER))
		DMA_MAP(DMA_OSH(di),
			PKTDATA(DMA_OSH(di), p), sizeof(uint32), DMA_TX, NULL, NULL);
#endif
		ASSERT(!DMASGLIST_ENAB);

#if defined(NBUFF_PKT_BPM)
		OSL_VIRT_TO_PHYSADDR(DMA_OSH(di), PKTDATA(DMA_OSH(di), p), pa);
#else
		pa = DMA_MAP(DMA_OSH(di), PKTDATA(DMA_OSH(di), p),
			di->rxbufsize, DMA_RX, p, NULL);
#endif /* ! NBUFF_PKT_BPM */

#else  /* OSL_CACHE_COHERENT */
		/* Do not cache flush or invalidate on HW cache coherent systems */
		OSL_VIRT_TO_PHYSADDR(DMA_OSH(di), PKTDATA(DMA_OSH(di), p), pa);
#endif /* ! OSL_CACHE_COHERENT */

		ASSERT(ISALIGNED(PHYSADDRLO(pa), 8));
		ASSERT(DMA_BULKRX_PATH(di));

		PKTSETLINK(p, NULL);
		if (tail) {
			PKTSETLINK(tail, p);
			aux_info->dma_rx_pkt_list.tail_pkt = tail = p;
		} else {
			ASSERT((aux_info->dma_rx_pkt_list.head_pkt == NULL));
			aux_info->dma_rx_pkt_list.head_pkt = tail = p;
			aux_info->dma_rx_pkt_list.tail_pkt = tail;
		}

		/* reset flags for each descriptor */
		flags = D64_CTRL1_SOF;

		if (rxout == (nrxd - 1))
			flags |= D64_CTRL1_EOT;

		dma64_dd_upd(di, _rxd64, pa, rxout, &flags, di->rxbufsize);

		rxout = NEXTRXD_MLO(rxout, nrxd);
	} /* for n */

#if !defined(BULK_DESCR_FLUSH)
	aux_info->rxout = rxout;
#endif
	/* update the chip lastdscr pointer */

#if !defined(OSL_CACHE_COHERENT)
#if defined(BULK_DESCR_FLUSH)
	{
		uint32 flush_cnt = NRXDACTIVE_MLO(aux_info->rxout, rxout, nrxd);
		if (rxout < aux_info->rxout) {
			/* For RxFiFo dd64_size should be same as sizeof(dma64dd_t)
			 * as BCM_DMA_DESC_ONLY_FLAG will not be set
			 */
			ASSERT(di->dd64_size == sizeof(dma64dd_t));
			DMA_MAP(DMA_OSH(di), (void *)&_rxd64[0], (sizeof(dma64dd_t) * rxout),
				DMA_TX, NULL, NULL);
			flush_cnt -= rxout;
		}
		DMA_MAP(DMA_OSH(di), (void *)&_rxd64[aux_info->rxout],
			(sizeof(dma64dd_t) * flush_cnt),
			DMA_TX, NULL, NULL);
	}
#endif /* BULK_DESCR_FLUSH */
#endif /* ! OSL_CACHE_COHERENT */

	/* MLO LD UPDATE is index based only */
	mlc_hwalite_rxfifo_ld_upd(DMA_MLC_DEV(di), fifo,
		(uint16)(B2I(rcvptrbase, sizeof(dma64dd_t)) + rxout));
#if defined(BULK_DESCR_FLUSH)
	aux_info->rxout = rxout;
#endif

}

/* Reclaim Rx buffers posted to MLO AUX link decriptor ring */
static void BCMFASTPATH
_dma_mlo_aux_rxreclaim(hnddma_t *dmah, uint32 fifo)
{
	dma_info_t *di = DI_INFO(dmah);
	void *p, *next = NULL;

	DMA_TRACE(("%s: %s: of fifo[%d]\n", di->name, __FUNCTION__, fifo));

	ASSERT(!(di->bcmrx_pcn_fifo));

#ifdef PP_XPM
	if (di->pp_xpm_enab) {
		return _dma_pp_xpm_rxreclaim(di, fifo);
	}
#endif /* PP_XPM */

	p = _dma_getnext_rxlist(di, 0, NULL, TRUE, fifo);

	while (p != NULL) {
		next = PKTLINK(p);
		PKTSETLINK(p, NULL);
		PKTFREE(DMA_OSH(di), p, FALSE);

		p = next;
	}
} /* _dma_mlo_aux_rxreclaim() */
#endif /* BCM_HWALITE */

/**
 * A 'receive' DMA engine must be fed with buffers to write received data into. This function
 * 'posts' receive buffers. If the 'packet pool' feature is enabled, the buffers are drawn from the
 * packet pool. Otherwise, the buffers are retrieved using the OSL 'PKTGET' macro.
 *
 *  return FALSE is refill failed completely and ring is empty
 *  this will stall the rx dma and user might want to call rxfill again asap
 *  This unlikely happens on memory-rich NIC, but often on memory-constrained dongle
 */
bool BCMFASTPATH
dma_rxfill(hnddma_t *dmah)
{
	dma_info_t *di = DI_INFO(dmah);

	void *p;
	uint16 rxin, rxout;
	uint16 rxactive;
	uint32 flags = 0;
	uint n;
	uint i;
	dmaaddr_t pa;
	uint extra_offset = 0, extra_pad = 0;
	bool ring_empty;
#ifdef BULKRX_PKTLIST
	void *tail = NULL;
#endif
#if defined(D11_SPLIT_RX) && defined(DONGLEBUILD)
	uint pktlen;
	dma64addr_t pa64 = { .low_addr = 0, .high_addr = 0 };
#endif /* D11_SPLIT_RX */
	uint alignment_req = (di->hnddma.dmactrlflags & DMA_CTRL_USB_BOUNDRY4KB_WAR) ?
				16 : 1;	/* MUST BE POWER of 2 */

	/* if sep_rxhdr is enabled, for every pkt, two descriptors are programmed */
	/* NRXDACTIVE(rxin, rxout) would show 2 times no of actual full pkts */
	uint dpp = (di->sep_rxhdr) ? 2 : 1; /* dpp - descriptors per packet */

	if (DMA_HWA_RX(di))
		return FALSE;

#ifdef BCM_HWALITE
	/* dma_xx for MLO-NIC is supported only with HWALite */
	ASSERT(!IS_MLO_RXFIFO(di->fifo) || mlc_hwalite_is_enable(DMA_MLC_DEV(di)));
#endif /* BCM_HWALITE */

	if (di->hnddma.dmactrlflags & DMA_CTRL_RX_ALIGN_8BYTE) {
		alignment_req = BCM_DMA_RX_ALIGN_8BYTE_COUNT;
	}

	if (di->rxfill_suspended) {
		return FALSE;
	}

#ifdef PP_XPM
	if (di->pp_xpm_enab) {
#ifdef D11_SPLIT_RX
		if (di->split_fifo == SPLIT_FIFO_0) {
			return TRUE;
		}
#endif /* D11_SPLIT_RX */
		return dma_pp_xpm_rxfill(dmah);
	}
#endif /* PP_XPM */

#if defined(D11_SPLIT_RX) && defined(DONGLEBUILD)
	if (di->split_fifo) {
		/* SPLIFIFO rxfill is handled separately */
		return dma_splitrxfill(di);
	}
#endif /* D11_SPLIT_RX && DONGLEBUILD */

#if defined(BCM_PCAP)
	if (DMA_PCAP_EN(di)) {
		return dma_pcap_rxfill(dmah);
	}
#endif /* BCM_PCAP */

	if (di->d11rx_war) {
		int plen = 0;
		dpp = 0; /* Recompute descriptors per pkt, for D11 RX WAR */
#ifdef BCMPKTPOOL
		if (POOL_ENAB(di->pktpool)) {
			plen = pktpool_max_pkt_bytes(di->pktpool);
		}
		else
#endif /* BCMPKTPOOL */
		{
			plen = di->rxbufsize;
		}

		if (di->sep_rxhdr) {
			dpp = 1; /* TCM + (HOST breakup) */
			plen = MAXRXBUFSZ - plen;
		}

		dpp += CEIL(plen, D11RX_WAR_MAX_BUF_SIZE);
	}

	ring_empty = FALSE;

	/*
	 * Determine how many receive buffers we're lacking
	 * from the full complement, allocate, initialize,
	 * and post them, then update the chip rx lastdscr.
	 */

	rxin = di->rxin;
	rxout = di->rxout;
	rxactive = NRXDACTIVE(rxin, rxout);

	/* if currently posted is more than requested, no need to do anything */
	if (MIN((di->nrxd/dpp), di->nrxpost) <= CEIL(rxactive, dpp)) {
		goto done;
	}

	/* No. of packets to post is : n = MIN(nrxd, nrxpost) - NRXDACTIVE;
	 * But, if (dpp/descriptors per packet > 1), we need this adjustment.
	 */
	n = MIN((di->nrxd/dpp), di->nrxpost) - CEIL(rxactive, dpp);

	if (di->rxbufsize > BCMEXTRAHDROOM)
		extra_offset = di->rxextrahdrroom;

	DMA_TRACE(("%s: dma_rxfill: post %d\n", di->name, n));

#ifdef BCM_PCAP
	if (di->rs0cd_reset) {
		/* After RX DMA reset, RS0CD is stuck until next rxd is
		 * consumed. Ensure that rxout +n != the RS0CD at reset,
		 * to avoid ambiguity and correctly detect when RS0CD
		 * has truly advanced.
		 */
		if (n > 0 && RXD(rxout + n) == di->rs0cd_last) {
			n--;
		}
	}
#endif /* BCM_PCAP */
#ifdef BULKRX_PKTLIST
	if (DMA_BULKRX_PATH(di))
		tail = di->dma_rx_pkt_list.tail_pkt;
#endif
	for (i = 0; i < n; i++) {
		int dlen = 0;
		int ds_len = 0;
		/* the di->rxbufsize doesn't include the extra headroom, we need to add it to the
		   size to be allocated
		*/
#ifdef BCMPKTPOOL
		if (POOL_ENAB(di->pktpool)) {
			ASSERT(di->pktpool);
			p = pktpool_get(di->pktpool);
#ifdef BCMDBG_POOL
			if (p)
				PKTPOOLSETSTATE(p, POOL_RXFILL);
#endif /* BCMDBG_POOL */
		} else
#endif /* BCMPKTPOOL */
		{
			uint32 len = di->rxbufsize + extra_offset + alignment_req - 1;
#if defined(BCMRX_PCN)
			if (di->bcmrx_pcn_fifo) {
#if defined(BCMRX_PCN_PKTPOOL)
				p = pktpool_get((pktpool_t *)
					OSH_GET_PCNPKTPOOL(DMA_OSH(di)));
				if (p) {
					WLF2_PCB3_REG(p, WLF2_PCB3_PCN);
				}
#else
				p = PKTGET(DMA_OSH(di), len, FALSE);
#endif /* BCMRX_PCN_PKTPOOL */
			}
			else
#endif /* BCMRX_PCN */
			{
#if defined(NBUFF_PKT_BPM)
				/* Use BPM packets and data buffers */
				p = PKTPOOLGET(DMA_OSH(di), len);
#else
				p = PKTGET(DMA_OSH(di), len, FALSE);
#endif /* NBUFF_PKT_BPM */
			}
		}

		if (p == NULL) {
			DMA_TRACE(("%s: dma_rxfill: out of rxbufs\n", di->name));
			if (i == 0) {
				if (dma_rxidle(dmah)) {
					DMA_TRACE(("%s: rxfill64: ring is empty !\n",
						di->name));
					ring_empty = TRUE;
				}
			}
			DMA_RXNOBUF(di) += (n - i);
#ifdef BPM_BULK_FREE
			linux_commit_pkt_free_list(DMA_OSH(di));
#endif /* BPM_BULK_FREE */
			break;
		}

		if (extra_offset)
			PKTPULL(DMA_OSH(di), p, extra_offset);

		/* Adjust the address of p for address alignment */
		if (alignment_req > 1) {
			extra_pad = (alignment_req - (uintptr)PKTDATA(DMA_OSH(di), p)) &
				(alignment_req - 1);

			if (extra_pad) {
				PKTPULL(DMA_OSH(di), p, extra_pad);
			}

			PKTSETLEN(DMA_OSH(di), p,
				PKTLEN(DMA_OSH(di), p) & ~(alignment_req - 1));
		}

		if (!di->rx_waitcomplete_enabled) {
			*(uint32 *)(PKTDATA(DMA_OSH(di), p)) = 0;
		}

#if defined(STS_XFER_PHYRXS_PKT)
		if (di->phyrxs_dma_flags_war) {
			/* Reset PhyRx Sts length. 6726/6765 SW WAR to fix d11rxhdr_t::dma_flags */
			*(uint32 *)(PKTDATA(DMA_OSH(di), p) +
				D11_RXHDR_PHYRXPKT_WAR_PHYRXS_OFFSET) = 0;
		}
#endif /* STS_XFER_PHYRXS_PKT */

#if !defined(OSL_CACHE_COHERENT)

#if defined(linux) && defined(BCM_ROUTER)
		DMA_MAP(DMA_OSH(di), PKTDATA(DMA_OSH(di), p),
			sizeof(uint32), DMA_TX, NULL, NULL);
#endif

#if defined(SGLIST_RX_SUPPORT)
		if (DMASGLIST_ENAB)
			bzero(&di->rxp_dmah[rxout], sizeof(hnddma_seg_map_t));

		pa = DMA_MAP(DMA_OSH(di), PKTDATA(DMA_OSH(di), p),
				di->rxbufsize, DMA_RX, p,
				&di->rxp_dmah[rxout]);

#else  /* ! SGLIST_RX_SUPPORT */

#if defined(BCMRX_PCN)
		if (di->bcmrx_pcn_fifo) {
			pa = DMA_MAP(DMA_OSH(di), PKTDATA(DMA_OSH(di), p),
				di->rxbufsize, DMA_RX, p, NULL);
		}
		else
#endif /* BCMRX_PCN */
		{
#if defined(NBUFF_PKT_BPM)
			OSL_VIRT_TO_PHYSADDR(DMA_OSH(di),
				PKTDATA(DMA_OSH(di), p), pa);
#else
			pa = DMA_MAP(DMA_OSH(di),
					PKTDATA(DMA_OSH(di), p),
					di->rxbufsize, DMA_RX, p, NULL);
#endif /* ! NBUFF_PKT_BPM */
		}

#endif /* ! SGLIST_RX_SUPPORT */

#else  /* OSL_CACHE_COHERENT */
		/* Do not cache flush or invalidate on HW cache coherent systems */
		OSL_VIRT_TO_PHYSADDR(DMA_OSH(di), PKTDATA(DMA_OSH(di), p), pa);
#endif /* ! OSL_CACHE_COHERENT */

		if (di->hnddma.dmactrlflags & DMA_CTRL_RX_ALIGN_8BYTE) {
			ASSERT(ISALIGNED(PHYSADDRLO(pa), 8));
		}
		else {
			ASSERT(ISALIGNED(PHYSADDRLO(pa), 4));
		}
#ifdef BULKRX_PKTLIST
		if (DMA_BULKRX_PATH(di)) {
			PKTSETLINK(p, NULL);
			if (tail) {
				PKTSETLINK(tail, p);
				di->dma_rx_pkt_list.tail_pkt = tail = p;
			} else {
				ASSERT((di->dma_rx_pkt_list.head_pkt == NULL));
				di->dma_rx_pkt_list.head_pkt = tail = p;
				di->dma_rx_pkt_list.tail_pkt = tail;
			}
		} else
#endif
		{
			/* save the free packet pointer */
			ASSERT(di->rxp[rxout] == NULL);
			di->rxp[rxout] = p;
		}

#if defined(D11_SPLIT_RX) && defined(DONGLEBUILD)
		if (!di->sep_rxhdr)
#endif /* D11_SPLIT_RX && DONGLEBUILD */
		{
			/* reset flags for each descriptor */
			flags = D64_CTRL1_SOF;
			dlen = di->rxbufsize;
			ds_len = (di->d11rx_war) ? D11RX_WAR_MAX_BUF_SIZE : dlen;
			do {
				uint64 addr;

				if (di->hnddma.dmactrlflags & DMA_CTRL_RX_ALIGN_8BYTE) {
					ASSERT(ISALIGNED(PHYSADDRLO(pa), 8));
				}

				if (rxout == (di->nrxd - 1))
					flags |= D64_CTRL1_EOT;
				dma64_dd_upd(di, di->rxd64, pa, rxout, &flags,
					MIN(dlen, ds_len));

				rxout = NEXTRXD(rxout);
				dlen -= ds_len;
				if (dlen <= 0) {
					/* bail out if we are done */
					break;
				}
				di->rxp[rxout] = (void*)PCI64ADDR_HIGH;

				/* prep for next descriptor */
				addr = (((uint64)PHYSADDRHI(pa) << 32) | PHYSADDRLO(pa)) + ds_len;
				PHYSADDRHISET(pa, (uint32)(addr >> 32));
				PHYSADDRLOSET(pa, (uint32)(addr & 0xFFFFFFFF));
				flags = 0;
			} while (dlen > 0);
		}
#if defined(D11_SPLIT_RX) && defined(DONGLEBUILD)
		else {
			/* TCM Descriptor */
			flags = 0;
			pktlen = PKTLEN(DMA_OSH(di), p);

			if (rxout == (di->nrxd - 1))
				flags = D64_CTRL1_EOT;

			/* MAR SOF, so start frame will go to this descriptor */
			flags |= D64_CTRL1_SOF;

			if (di->hnddma.dmactrlflags & DMA_CTRL_RX_ALIGN_8BYTE) {
				ASSERT(ISALIGNED(PHYSADDRLO(pa), 8));
			}

			dma64_dd_upd(di, di->rxd64, pa, rxout, &flags, pktlen);
			rxout = NEXTRXD(rxout);		/* update rxout */

			/* Now program host descriptor(s) */

			/* Extract out host addresses */
			pa64.loaddr = PKTFRAGDATA_LO(DMA_OSH(di), p, LB_FRAG1);
			pa64.hiaddr = PKTFRAGDATA_HI(DMA_OSH(di), p, LB_FRAG1);

			/* Extract out host length */
			dlen = pktlen = PKTFRAGLEN(DMA_OSH(di), p, LB_FRAG1);
			ds_len = (di->d11rx_war) ? D11RX_WAR_MAX_BUF_SIZE : pktlen;

			do {
				uint64 addr = 0;
				/* Mark up this descriptor that its a host descriptor
				* store 0x80000000 so that dma_rx need'nt
				* process this descriptor
				*/
#ifndef BULKRX_PKTLIST
				di->rxp[rxout] = (void*)PCI64ADDR_HIGH;
#endif
				flags = 0;	/* Reset the flags */

				if (rxout == (di->nrxd - 1))
					flags = D64_CTRL1_EOT;

				if (di->hnddma.dmactrlflags & DMA_CTRL_RX_ALIGN_8BYTE) {
					ASSERT(ISALIGNED(PHYSADDRLO(pa64.loaddr), 8));
				}

				/* load the descriptor */
				dma64_dd_upd_64_from_params(di, di->rxd64, pa64, rxout,
					&flags,	MIN(ds_len, dlen));
				rxout = NEXTRXD(rxout);	/* update rxout */

				/* prep for next descriptor */
				dlen -= ds_len;
				if (dlen <= 0) break; /* bail out if we are done */
				addr = (((uint64)pa64.hiaddr << 32) | pa64.loaddr) + ds_len;
				pa64.hiaddr = (uint32)(addr >> 32);
				pa64.loaddr = (uint32)(addr & 0xFFFFFFFF);
			} while (dlen > 0);
		}
#endif /* D11_SPLIT_RX && DONGLEBUILD */
	} /* for n */

#if !defined(BULK_DESCR_FLUSH)
	di->rxout = rxout;
#endif

	/* update the chip lastdscr pointer */

#if !defined(OSL_CACHE_COHERENT)
#if defined(BULK_DESCR_FLUSH)
	{
		uint32 flush_cnt = NRXDACTIVE(di->rxout, rxout);
		if (rxout < di->rxout) {
			DMA_MAP(DMA_OSH(di), dma64_rxd64(di, 0), DMA64_FLUSH_LEN(di, rxout),
					DMA_TX, NULL, NULL);
			flush_cnt -= rxout;
		}
		DMA_MAP(DMA_OSH(di), dma64_rxd64(di, di->rxout),
				DMA64_FLUSH_LEN(di, flush_cnt),
				DMA_TX, NULL, NULL);
	}
#endif /* BULK_DESCR_FLUSH */
#endif /* ! OSL_CACHE_COHERENT */

#ifdef BCM_HWALITE
	if (mlc_hwalite_is_enable(DMA_MLC_DEV(di))) {
		/* MLO LD UPDATE is index based only */
		mlc_hwalite_rxfifo_ld_upd(DMA_MLC_DEV(di), di->fifo,
			(uint16)(B2I(di->rcvptrbase, sizeof(dma64dd_t)) + rxout));
	} else
#endif
	{
		DMA64_RX_LD_UPD(di, rxout);
	}

#if defined(BULK_DESCR_FLUSH)
	di->rxout = rxout;
#endif

done:

#ifdef BCM_HWALITE
	if (IS_MLO_RXFIFO(di->fifo) && (mlo_role(DMA_MLC_DEV(di)) == MLC_ROLE_MAP)) {
		uint32 mlo_unit;

		ASSERT(di->hnddma.dmactrlflags & DMA_CTRL_MLO_RXFIFO);

		/* Post buffers to Aux Fifo */
		FOREACH_MLO_AAP(DMA_MLC_DEV(di), mlo_unit) {
			_dma_mlo_aux_rxfill(dmah,
				MLO_MLOUNIT_TO_RXFIFO(mlo_unit, MLO_RXFIFO_TO_SPLITIDX(di->fifo)));
		}
	}
#endif /* BCM_HWALITE */

	return !ring_empty;
} /* _dma_rxfill */

/** Called when e.g. flushing d11 packets */
void BCMFASTPATH
dma_rxreclaim(hnddma_t *dmah)
{
	dma_info_t *di = DI_INFO(dmah);

	void *p;
#ifdef BCMPKTPOOL
	bool origcb = TRUE;
#endif /* BCMPKTPOOL */
#ifdef BULKRX_PKTLIST
	void *next = NULL;
#endif
	DMA_TRACE(("%s: dma_rxreclaim\n", di->name));

#ifdef BCM_PCAP
	if (DMA_PCAP_EN(di)) {
		return dma_pcap_rxreclaim(dmah);
	}
#endif /* BCM_PCAP */
#ifdef BCMPKTPOOL
	if (POOL_ENAB(di->pktpool) &&
		((origcb = pktpool_emptycb_disabled(di->pktpool)) == FALSE))
		pktpool_emptycb_disable(di->pktpool, TRUE);
#endif /* BCMPKTPOOL */

#ifdef BCM_HWALITE
	/* dma_xx for MLO-NIC is supported only with HWALite */
	ASSERT(!IS_MLO_RXFIFO(di->fifo) || mlc_hwalite_is_enable(DMA_MLC_DEV(di)));
#endif /* BCM_HWALITE */

#if defined(D11_SPLIT_RX)
	/* For split fifo, this function expects fifo-1 di to proceed further. */
	/* fifo-0 requests can be discarded since fifo-1 will reclaim both fifos */
	if (di->split_fifo == SPLIT_FIFO_0) {
		return;
	}
#endif /* D11_SPLIT_RX */

#ifdef PP_XPM
	if (di->pp_xpm_enab) {
		_dma_pp_xpm_rxreclaim(di, di->fifo);
		goto reclaim_aux;
	}
#endif /* PP_XPM */

#ifdef BULKRX_PKTLIST
	if (DMA_BULKRX_PATH(di)) {
		p = _dma_getnext_rxlist(di, 0, NULL, TRUE, di->fifo);
	} else
#endif /* BULKRX_PKTLIST */
	{
		p = dma_getnextrxp(dmah, TRUE);
	}

	while (p != NULL) {
#if defined(BCMSPLITRX) && defined(DONGLEBUILD) && defined(D11_SPLIT_RX)
		if (PKTISRXFRAG(DMA_OSH(di), p)) {
			PKTCLRFIFO0INT(DMA_OSH(di), p);
			PKTCLRFIFO1INT(DMA_OSH(di), p);
		}
#endif /* BCMSPLITRX && DONGLEBUILD && D11_SPLIT_RX */
#ifdef BULKRX_PKTLIST
		if (DMA_BULKRX_PATH(di)) {
			next = PKTLINK(p);
			PKTSETLINK(p, NULL);
		}
#endif

#if defined(BCMRX_PCN) && defined(BCMRX_PCN_PKTPOOL)
		if (di->bcmrx_pcn_fifo) {
			pktpool_free(DMA_OSH(di), OSH_GET_PCNPKTPOOL(DMA_OSH(di)), p);
		}
		else
#endif /* BCMRX_PCN && BCMRX_PCN_PKTPOOL */
		{
			PKTFREE(DMA_OSH(di), p, FALSE);
		}

#ifdef BULKRX_PKTLIST
		if (DMA_BULKRX_PATH(di)) {
			p = next;
		} else
#endif
		{
			p = dma_getnextrxp(dmah, TRUE);
		}
	}

#ifdef PP_XPM
reclaim_aux:
#endif /* PP_XPM */

#ifdef BCM_HWALITE
	if (IS_MLO_RXFIFO(di->fifo) && (mlo_role(DMA_MLC_DEV(di)) == MLC_ROLE_MAP)) {
		uint32 mlo_unit;

		ASSERT(di->hnddma.dmactrlflags & DMA_CTRL_MLO_RXFIFO);

		/* Reclaim buffers from Aux Fifo */
		FOREACH_MLO_AAP(DMA_MLC_DEV(di), mlo_unit) {
			_dma_mlo_aux_rxreclaim(dmah,
				MLO_MLOUNIT_TO_RXFIFO(mlo_unit, MLO_RXFIFO_TO_SPLITIDX(di->fifo)));
		}
	}
#endif /* BCM_HWALITE */

#ifdef BCMPKTPOOL
	if (POOL_ENAB(di->pktpool) && origcb == FALSE)
		pktpool_emptycb_disable(di->pktpool, FALSE);
#endif /* BCMPKTPOOL */

	return;
} /* dma_rxreclaim */

/**
 * Initializes one tx or rx descriptor with the caller provided arguments, notably a buffer.
 * Knows how to handle native 64-bit addressing AND bit64 extension.
 *	@param[in] di	    Handle
 *	@param[in] ddring   Pointer to properties of the descriptor ring
 *	@param[in] pa	    Physical address of rx or tx buffer that the descriptor should point at
 *	@param[in] outidx   Index of the targetted DMA descriptor within the descriptor ring
 *	@param[in] ctrl1    Value that is written into the descriptors 'ctrl1' field
 *	@param[in] ctrl2    Value that is written into the descriptors 'ctrl2' field
 *	@param[in] bufcount Buffer count value, written into the descriptors 'ctrl2' field
 */
static void BCMFASTPATH
__dma64_dd_upd(dma_info_t *di, dma64dd_t *ddring, dmaaddr_t pa, uint outidx, uint32 *ctrl1,
	uint32 ctrl2, uint32 bufcount)
{
	uint32 addrlow, addrhi;

	/* PCI bus with big(>1G) physical address, use address extension */
	if ((di->dataoffsetlow == 0) || !(PHYSADDRLO(pa) & PCI32ADDR_HIGH)) {
		/* This is where 64-bit addr ext will come into picture but most likely
		 * nobody will be around by the time we have full 64-bit memory addressing
		 * requirement
		 */
		ASSERT((PHYSADDRHI(pa) & PCI64ADDR_HIGH) == 0);

		addrlow = PHYSADDRLO(pa) + di->dataoffsetlow;
		addrhi = PHYSADDRHI(pa) + di->dataoffsethigh;
		W_SM(&ddring[outidx].addrlow,
			BUS_SWAP32(OSL_SLICE1_V2A(DMA_OSH(di), addrhi, addrlow)));
		W_SM(&ddring[outidx].addrhigh, BUS_SWAP32(addrhi));
		W_SM(&ddring[outidx].ctrl1, BUS_SWAP32(*ctrl1));
		W_SM(&ddring[outidx].ctrl2, BUS_SWAP32(ctrl2));
	} else {
		/* address extension for 32-bit PCI */
		uint32 ae;
		ASSERT(di->addrext);

		ae = (PHYSADDRLO(pa) & PCI32ADDR_HIGH) >> PCI32ADDR_HIGH_SHIFT;
		PHYSADDRLO(pa) &= ~PCI32ADDR_HIGH;
		ASSERT(PHYSADDRHI(pa) == 0);

		ctrl2 |= (ae << D64_CTRL2_AE_SHIFT) & D64_CTRL2_AE;
		W_SM(&ddring[outidx].addrlow, BUS_SWAP32(PHYSADDRLO(pa) + di->dataoffsetlow));
		W_SM(&ddring[outidx].addrhigh, BUS_SWAP32(0 + di->dataoffsethigh));
		W_SM(&ddring[outidx].ctrl1, BUS_SWAP32(*ctrl1));
		W_SM(&ddring[outidx].ctrl2, BUS_SWAP32(ctrl2));
	}

	if (di->hnddma.dmactrlflags & DMA_CTRL_PEN) {
		if (DMA64_DD_PARITY(&ddring[outidx])) {
			W_SM(&ddring[outidx].ctrl2, BUS_SWAP32(ctrl2 | D64_CTRL2_PARITY));
		}
	}

#if !defined(OSL_CACHE_COHERENT)
#if (((defined(STB) || defined(STBAP)) && !defined(DHD_USE_COHERENT_MEM_FOR_RING)) || \
	defined(BCM_ROUTER)) && !defined(BULK_DESCR_FLUSH)
	DMA_MAP(DMA_OSH(di), (void *)(((unsigned long long)(&ddring[outidx])) & ~0x1f), 32,
		DMA_TX, NULL, NULL);
#endif
#endif /* ! OSL_CACHE_COHERENT */

	/* memory barrier before posting the descriptor */
	DMB();
} /* dma64_dd_upd */

void BCMFASTPATH
dma64_dd_upd(dma_info_t *di, dma64dd_t *ddring, dmaaddr_t pa, uint outidx, uint32 *ctrl1,
	uint32 bufcount)
{
	uint32 ctrl2 = bufcount & D64_CTRL2_BC_MASK;
	__dma64_dd_upd(di, ddring, pa, outidx, ctrl1, ctrl2, bufcount);
}

#if defined(BCM_TX_MAC_LLC_OFFLOAD_NIC)
/**
 *  llcsnap offload fixup for tx descriptor, update [bit51:LLCSNAP_INS] [bit52:LLC_NONAMSDU]
 *
 *	@param[in] di	    Handle
 *	@param[in] ddring   Pointer to properties of the descriptor ring
 *	@param[in] pa	    Physical address of rx or tx buffer that the descriptor should point at
 *	@param[in] outidx   Index of the targetted DMA descriptor within the descriptor ring
 *	@param[in] ctrl1    Value that is written into the descriptors 'ctrl1' field
 *	@param[in] bufcount Buffer count value, written into the descriptors 'ctrl2' field
 *	@param[in] p        Pkt Pointer to check pkttag
 *	@param[in] isfrag   Is this buffer from frag
 *	@param[in] frag_idx Index of the frag buffer
 */
void BCMFASTPATH
dma64_dd_upd_llc_fixup(dma_info_t *di, dma64dd_t *ddring, dmaaddr_t pa, uint outidx, uint32 *ctrl1,
	uint32 bufcount, void *p, bool isfrag, uint8 frag_idx)
{
	uint32 ctrl2 = bufcount & D64_CTRL2_BC_MASK;

	if (p && MAC_LLC_OFFLOAD_IS_TAGGED(WLPKTTAG(p)) &&
#if defined(BCM_WKB)
		(isfrag && frag_idx == MAC_LLC_TAGGED_FRAG_IDX)) {
#else
		TRUE) {
#endif
		/* Adjust pktlen to actual MAC tx bytes after llcsnap offload
		 * later AQM dma will base on pkttotallen to set AQMDMA::bufcount
		 */
		if (!(WLPKTTAG(p)->flags & WLF_AMSDU) &&
			MAC_LLC_OFFLOAD_NONAMSDU_IS_TAGGED(WLPKTTAG(p))) {
			DMA_TRACE(("(non-amsdu )(len %d)", bufcount));
			ctrl2 |= D64_CTRL2_LLC_NONAMSDU;
		} else {
			uint32 pad = (uint)((-(int)bufcount) & 3);
			BCM_REFERENCE(pad);
			DMA_TRACE(("(    amsdu )(len %d hw_pad %d)", bufcount, pad));
		}
		ctrl2 |= D64_CTRL2_LLC_INS;
		DMA_TRACE(("%s:%p ctrl2 0x%x\n", __FUNCTION__, p, ctrl2));
	}

	__dma64_dd_upd(di, ddring, pa, outidx, ctrl1, ctrl2, bufcount);
}
#endif /* BCM_TX_MAC_LLC_OFFLOAD_NIC */

bool
dma_rxidle(hnddma_t *dmah)
{
	dma_info_t *di = DI_INFO(dmah);

	DMA_TRACE(("%s: dma_rxidle\n", di->name));

	if (di->nrxd == 0)
		return TRUE;

	return ((R_REG(DMA_OSH(di), &di->d64rxregs->status0) & D64_RS0_CD_MASK) ==
		(R_REG(DMA_OSH(di), &di->d64rxregs->ptr) & D64_RS0_CD_MASK));
}

/** returns entries on the ring, in the order in which they were placed on the ring */
void * BCMFASTPATH
dma_getnextrxp(hnddma_t *dmah, bool forceall)
{
	dma_info_t *di = DI_INFO(dmah);

	uint16 i, curr;
	void *rxp;

	if ((di->nrxd == 0) || DMA_HWA_RX(di))
		return (NULL);

nextframe:

	i = di->rxin;

	/* return if no packets posted */
	if (i == di->rxout)
		return (NULL);

	if (di->rxin == di->rs0cd) {
		curr = DMA64_RX_CD(di);
#ifdef BCM_PCAP
		if (di->rs0cd_reset) {
			curr = dma_pcap_rx_rs0cd_fixup(di, curr);
		}
#endif /* BCM_PCAP */
		di->rs0cd = curr;
	} else {
		curr = di->rs0cd;
	}

	/* ignore curr if forceall */
	if (!forceall && (i == curr))
		return (NULL);

	/* get the packet pointer that corresponds to the rx descriptor */
	rxp = di->rxp[i];
	ASSERT(rxp);

#if defined(STB)
	if (!DMA_PCAP_EN(di)) {
		/* Processor prefetch of 1 x 32B cacheline carrying HWRXOFF */
		uint8 * addr = PKTDATA(DMA_OSH(di), rxp);
		bcm_prefetch_32B(addr, 1);
	}
#endif /* STB */

	di->rxp[i] = NULL;

	/* We had marked up host/split descriptors as 0x80000000 */
	/* if we find that address, just skip that and go to next frame */
	if (di->sep_rxhdr || di->d11rx_war) {
		if ((uint32)(uintptr)rxp == PCI64ADDR_HIGH) {
			di->rxin = NEXTRXD(i);
			di->rxavail = di->nrxd - NRXDACTIVE(di->rxin, di->rxout) - 1;
			goto nextframe;
		}
	}

	/* PCAP DMA channel configuration uses host DMA buffers */
	if (! DMA_PCAP_EN(di)) {
#if defined(SGLIST_RX_SUPPORT) && !defined(OSL_CACHE_COHERENT)
		dmaaddr_t pa;
		uint32 addrlow, addrhi;

		addrlow = BUS_SWAP32(R_SM(&di->rxd64[i].addrlow)) - di->dataoffsetlow;
		addrhi = BUS_SWAP32(R_SM(&di->rxd64[i].addrhigh)) - di->dataoffsethigh;
		PHYSADDRLOSET(pa, OSL_SLICE1_A2V(DMA_OSH(di), addrhi, addrlow));
		PHYSADDRHISET(pa, addrhi);

		/* clear this packet from the descriptor ring */
		DMA_UNMAP(DMA_OSH(di), pa, di->rxbufsize, DMA_RX, rxp, &di->rxp_dmah[i]);
#endif /* SGLIST_RX_SUPPORT */
	}

#if (defined(DESCR_DEADBEEF) || defined(STB))
	W_SM(&di->rxd64[i].addrlow, 0xdeadbeef);
	W_SM(&di->rxd64[i].addrhigh, 0xdeadbeef);
#endif /* DESCR_DEADBEEF */

	di->rxin = NEXTRXD(i);

	di->rxavail = di->nrxd - NRXDACTIVE(di->rxin, di->rxout) - 1;

	return (rxp);
}

#ifdef BULKRX_PKTLIST
static void
_dma_get_rx_proc_params(dma_info_t *di, uint nbound, bool forceall,
	uint32 fifo, uint32 *nrxd_p, uint16 *rxin_p, uint16 *rxout_p,
	uint16 *curr_p, uint16 *nproc_p, dma64dd_t **_rxd64_p,
	dma_rxfill_buf_ctx_t **buf_ctx_arr_p, dma_rxfill_buf_ctx_t **linked_buf_ctx_arr_p)
{
	dma64dd_t *_rxd64;	/* pointer to dma64 rx descriptor ring */
	dma_rxfill_buf_ctx_t *buf_ctx_arr = NULL;
	dma_rxfill_buf_ctx_t *linked_buf_ctx_arr = NULL;
#ifdef BCM_HWALITE
	dma_mlo_aux_info_t *aux_info = NULL;
	uint32	rcvptrbase;
	uint32 mlo_unit;
#endif /* BCM_HWALITE */
	uint32	nrxd;
	uint16	rxin, rxout;
	uint16	curr = 0, nproc = 0;
	uint16	* cd_peek_p;

#ifdef BCM_HWALITE
	ASSERT(fifo <= RX_FIFOS_MAX);
	rcvptrbase = di->rcvptrbase;

	if (IS_MLO_RXFIFO_AAP(fifo)) {
		mlo_unit = MLO_RXFIFO_TO_MLOUNIT(fifo);
		uint64	fifo_addr_va;

		/* When called for fifo5/7, di will be of MMLORX0. picking up rxin/out
		 * from di->aux_info. fifo6/8 details has to be picked up from
		 * di->linked_di->aux_info
		 */
		ASSERT(mlo_unit <= DMA_MAX_MLO_AUX_LINKS);
		aux_info = DMA_MLO_AUX_INFO(di, mlo_unit);
		mlc_hwalite_get_aux_rxdma_info(DMA_MLC_DEV(di), fifo, &nrxd,
			NULL, &fifo_addr_va, &rcvptrbase);

		rxin	= aux_info->rxin;
		rxout	= aux_info->rxout;
		_rxd64	= (dma64dd_t*)((uintptr)fifo_addr_va);
#ifdef PP_XPM
		buf_ctx_arr = aux_info->buf_ctx_arr;
#if defined(D11_SPLIT_RX)
		if (di->split_fifo) {
			linked_buf_ctx_arr =
				DMA_MLO_AUX_INFO(di->linked_di, mlo_unit)->buf_ctx_arr;
		}
#endif /* D11_SPLIT_RX */
#endif /* PP_XPM */
		cd_peek_p = DMA_CD_PEEK_PTR(aux_info);
	} else
#endif /* BCM_HWALITE */
	{
		/* When called for fifo4, di will be for MLORX1 */
		nrxd	= di->nrxd;
		rxin	= di->rxin;
		rxout	= di->rxout;
		_rxd64	= di->rxd64;
#ifdef PP_XPM
		buf_ctx_arr = di->buf_ctx_arr;
#if defined(D11_SPLIT_RX)
		if (di->split_fifo) {
			linked_buf_ctx_arr = di->linked_di->buf_ctx_arr;
		}
#endif /* D11_SPLIT_RX */
#endif /* PP_XPM */
		cd_peek_p = DMA_CD_PEEK_PTR(di);
	}

	if (forceall) {
		curr	= rxout;
		nproc	= NRXDACTIVE_MLO(rxin, curr, nrxd);
#if defined(D11_SPLIT_RX)
		ASSERT(!di->split_fifo || (di->split_fifo == SPLIT_FIFO_1));
#endif /* D11_SPLIT_RX */
		/* Reset SPP cd_peek during reclaim */
		*cd_peek_p = curr;
	} else {
		/* Number of DMA descr to process */

		/* If SPP-NIC is enabled, use the CD from peeked value.
		 * Actual CD will be read by SPP scheduler
		 */
		if (SPP_NIC_ENAB(di)) {
			curr = *cd_peek_p;
		} else

#ifdef BCM_HWALITE
		if (IS_MLO_RXFIFO(fifo)) {
			uint16 cd;
			cd	= mlc_hwalite_rxfifo_cd(DMA_MLC_DEV(di), fifo);
			curr	= (uint16)((cd - B2I(rcvptrbase, di->dd64_size)));
		} else
#endif /* BCM_HWALITE */
		{
#ifdef WL_MLO
			ASSERT(!IS_MLO_RXFIFO_AAP(fifo));
#endif /* WL_MLO */
			curr = DMA64_RX_CD(di);
#ifdef BCM_PCAP
			if (di->rs0cd_reset) {
				curr = dma_pcap_rx_rs0cd_fixup(di, curr);
			} else
#endif /* BCM_PCAP */
			{
#ifdef BCM_HWALITE
				if (curr > di->nrxd) {
					return;
				}
#endif
			}
		}

		nproc = NRXDACTIVE_MLO(rxin, curr, nrxd);

#if !defined(BCM_WKB)
		ASSERT((SPP_NIC_ENAB(di) == FALSE) || (nbound <= nproc));
#endif /* ! BCM_WKB */

#if defined(D11_SPLIT_RX)
		/* With NIC-SPP: dma_rx_spp_progressive_pktcnt() will account for minimum of
		 * RxFIFO-0 and RxFIFO-1
		 */
		if (di->split_fifo &&
			!SPP_NIC_ENAB(di) &&
			TRUE) {
			/* X: FIFO-0, Y:FIFO-1
			 * = X or Y for X == Y
			 * = X for X < Y
			 * = Y for X > Y
			 */
			uint16 nproc_linked_di;

			/* Ensure Linked_di is set correctly */
			ASSERT(di == di->linked_di->linked_di);

			nproc_linked_di = NRXDACTIVE(rxin, di->linked_di->rs0cd);
#ifdef BCM_HWALITE
			if (IS_MLO_RXFIFO_AAP(fifo)) {
				mlo_unit = MLO_RXFIFO_TO_MLOUNIT(fifo);
				/* When called for fifo5/7, di will be for MLORX0, Refer
				 * to di->linked_di to get parameters for fifo6/8.
				 */
				aux_info = DMA_MLO_AUX_INFO(di->linked_di, mlo_unit);
				nproc_linked_di = NRXDACTIVE(rxin, aux_info->rs0cd);
			}
#endif /* BCM_HWALITE */

			nproc = MIN(nproc, nproc_linked_di);
			nproc = MIN(nproc, nbound);

			di->rs0cd = curr;
		} else if (di->sep_rxhdr) {
			/* Process Two descr per packet */
			nproc = MIN((nbound << 1), nproc);
		} else
#endif /* D11_SPLIT_RX */
		{
			nproc = MIN(nproc, nbound);
		}
		curr =  RXD_MLO(rxin + nproc, nrxd);
	}

	*nrxd_p	  = nrxd;
	*rxin_p   = rxin;
	*rxout_p  = rxout;
	*curr_p   = curr;
	*nproc_p  = nproc;
	if (_rxd64_p) *_rxd64_p	  = _rxd64;
	if (buf_ctx_arr_p) *buf_ctx_arr_p = buf_ctx_arr;
	if (linked_buf_ctx_arr_p) *linked_buf_ctx_arr_p = linked_buf_ctx_arr;

} /* _dma_get_rx_proc_params */

/** returns list of entries on the ring, in the order in which they were placed on the ring */
static void * BCMFASTPATH
_dma_getnext_rxlist(dma_info_t *di, uint nbound, uint *rxfifocnt, bool forceall, uint32 fifo)
{
	void	**head = NULL, **tail = NULL, *head0 = NULL, *tail0 = NULL;
	dmaaddr_t pa;
	dma64dd_t *_rxd64;	/* pointer to dma64 rx descriptor ring */
#ifdef BCM_HWALITE
	dma_mlo_aux_info_t *aux_info = NULL;
#endif /* BCM_HWALITE */
	uint32	nrxd;
	uint16	rxin, rxout;
	uint16	curr = 0, nproc = 0;

	BCM_REFERENCE(pa);

	if ((di->nrxd == 0) || DMA_HWA_RX(di)) {
		return NULL;
	}

#ifdef PP_XPM
	if (di->pp_xpm_enab) {
		_dma_pp_xpm_getnext_rxpkts(di, nbound, rxfifocnt,
			forceall, fifo);
		/* Refer to di->trans_buf_ctx_arr[] for the available packets */
		return NULL;
	}
#endif /* PP_XPM */

	_dma_get_rx_proc_params(di, nbound, forceall, fifo,
		&nrxd, &rxin, &rxout, &curr, &nproc, &_rxd64, NULL, NULL);
	if ((nrxd == 0) || (nproc == 0)) {
		return NULL;
	}

#ifdef BCM_HWALITE
	if (IS_MLO_RXFIFO_AAP(fifo)) {
		uint32 mlo_unit = MLO_RXFIFO_TO_MLOUNIT(fifo);
		ASSERT(mlo_unit <= DMA_MAX_MLO_AUX_LINKS);
		aux_info = DMA_MLO_AUX_INFO(di, mlo_unit);
	}
#endif /* BCM_HWALITE */

#if defined(D11_SPLIT_RX)
	if ((di->split_fifo) && (di->split_fifo == SPLIT_FIFO_0)) {
		head = &di->linked_di->dma_rx_pkt_list.head_pkt;
		tail = &di->linked_di->dma_rx_pkt_list.tail_pkt;
	} else
#endif /* D11_SPLIT_RX */
	{
#ifdef BCM_HWALITE
		if (IS_MLO_RXFIFO_AAP(fifo)) {
			head = &aux_info->dma_rx_pkt_list.head_pkt;
			tail = &aux_info->dma_rx_pkt_list.tail_pkt;
		} else
#endif /* BCM_HWALITE */
		{
			head = &di->dma_rx_pkt_list.head_pkt;
			tail = &di->dma_rx_pkt_list.tail_pkt;
		}
	}

	/* Update actual number of buffers retrieved from RxFIFO decriptors */
	if (rxfifocnt != NULL) {
		*rxfifocnt += nproc;
	}

	if ((*head == NULL) || (*tail == NULL)) {
		DMA_PRINT(("%s: *head %p *tail %p nproc %d\n", di->name,
			*head, *tail, nproc));
		OSL_SYS_HALT();
	}

	head0 = *head;
	tail0 = NULL;

	while (rxin != curr) {
#if defined(D11_SPLIT_RX)
		if (di->sep_rxhdr) {
			dma64addr_t pa64 = { .low_addr = 0, .high_addr = 0 };
			PHYSADDR64HISET(pa64, (BUS_SWAP32(R_SM(&_rxd64[rxin].addrhigh)) -
				di->dataoffsethigh));
			if ((PHYSADDR64HI(pa64) & PCI64ADDR_HIGH) != 0) {
				rxin = NEXTRXD_MLO(rxin, nrxd);
				continue;
			}
		}
#endif /* D11_SPLIT_RX */

		tail0 = *head;
		*head = PKTLINK(*head);

#ifndef DONGLEBUILD
#if !defined(OSL_CACHE_COHERENT)
		PHYSADDRLOSET(pa, (BUS_SWAP32(R_SM(&_rxd64[rxin].addrlow)) -
			di->dataoffsetlow));
		PHYSADDRHISET(pa, (BUS_SWAP32(R_SM(&_rxd64[rxin].addrhigh)) -
			di->dataoffsethigh));
		/* clear this packet from the descriptor ring */
		DMA_UNMAP(DMA_OSH(di), pa, di->rxbufsize, DMA_RX, tail0, &di->rxp_dmah[rxin]);
#endif  /* ! OSL_CACHE_COHERENT */
#endif /* ! DONGLEBUILD */

		/* NEXTRXD */
		rxin = NEXTRXD_MLO(rxin, nrxd);
	}

#ifdef BCM_HWALITE
	if (IS_MLO_RXFIFO_AAP(fifo)) {
		aux_info->rs0cd	= curr;
		aux_info->rxin	= rxin;
	} else
#endif /* BCM_HWALITE */
	{
		di->rs0cd	= curr;
		di->rxin	= rxin;
		di->rxavail	= nrxd - NRXDACTIVE_MLO(rxin, rxout, nrxd) - 1;

#if defined(D11_SPLIT_RX)
		if (di->split_fifo) {
			di->linked_di->rxin = di->rxin;
			di->linked_di->rxavail = di->rxavail;
		}
#endif /* D11_SPLIT_RX */
	}

	if (tail0) {
		PKTSETLINK(tail0, NULL);
		if (*head == NULL) {
			*tail = NULL;
		}

		return head0;
	}

	return (NULL);
} /* _dma_getnext_rxlist */
#endif /* BULKRX_PKTLIST */

void BCMFASTPATH
dma64_dd_upd_64_from_params(dma_info_t *di, dma64dd_t *ddring, dma64addr_t pa, uint outidx,
	uint32 *flags, uint32 bufcount)
{
	uint32 addrlow, addrhi;
	uint32 ctrl2 = bufcount & D64_CTRL2_BC_MASK;

	/* bit 63 is arleady set for host addresses by the caller */
	addrlow = pa.loaddr + di->dataoffsetlow;
	addrhi = pa.hiaddr + di->dataoffsethigh;
	W_SM(&ddring[outidx].addrlow,
		BUS_SWAP32(OSL_SLICE1_V2A(DMA_OSH(di), addrhi, addrlow)));
	W_SM(&ddring[outidx].addrhigh, BUS_SWAP32(addrhi));
	W_SM(&ddring[outidx].ctrl1, BUS_SWAP32(*flags));
	W_SM(&ddring[outidx].ctrl2, BUS_SWAP32(ctrl2));

	if (di->hnddma.dmactrlflags & DMA_CTRL_PEN) {
		if (DMA64_DD_PARITY(&ddring[outidx])) {
			W_SM(&ddring[outidx].ctrl2, BUS_SWAP32(ctrl2 | D64_CTRL2_PARITY));
		}
	}

	/* memory barrier before posting the descriptor */
	DMB();

#if !defined(OSL_CACHE_COHERENT)
#if (defined(BCM_ROUTER) && !defined(BULK_DESCR_FLUSH))
	DMA_MAP(DMA_OSH(di),
		(void *)(((unsigned long)(&ddring[outidx])) & ~0x1f), 32, DMA_TX,
		NULL, NULL);
#endif
#endif  /* ! OSL_CACHE_COHERENT */
}

#if defined(D11_SPLIT_RX) && defined(DONGLEBUILD)
static bool BCMFASTPATH
dma_splitrxfill(dma_info_t *di)
{
	void *p = NULL;
#ifdef BULKRX_PKTLIST
	void *tail = NULL;
#endif
	uint16 rxin1, rxout1;
	uint16 rxin2, rxout2;
	uint32 flags = 0;
	uint n;
	uint i;
	dmaaddr_t pa;
	bool ring_empty;
	uint pktlen;
	uint extra_offset = 0, extra_pad = 0;
	dma64addr_t pa64 = { .low_addr = 0, .high_addr = 0 };
	uint alignment_req = (di->hnddma.dmactrlflags & DMA_CTRL_RX_ALIGN_8BYTE) ?
				BCM_DMA_RX_ALIGN_8BYTE_COUNT : 1;	/* MUST BE POWER of 2 */

	ring_empty = FALSE;
	/*
	 * Determine how many receive buffers we're lacking
	 * from the full complement, allocate, initialize,
	 * and post them, then update the chip rx lastdscr.
	 * Both DMA engines may not have same no. of lacking descrs
	 * Take MIN of both
	 */
	if (di->split_fifo == SPLIT_FIFO_0) {
		/* For split fifo fill, this function expects fifo-1 di to proceed further. */
		/* fifo-0 requests can be discarded since fifo-1 request will fill up both fifos */
		return TRUE;
	}
	rxin1 = di->rxin;
	rxout1 = di->rxout;
	rxin2 = di->linked_di->rxin;
	rxout2 = di->linked_di->rxout;

	/* Always post same no of descriptors to fifo-0 & fifo-1 */
	/* While reposting , consider the fifo which has consumed least no of descriptors */
	n = MIN(di->nrxpost - NRXDACTIVE(rxin1, rxout1),
		di->linked_di->nrxpost - NRXDACTIVEPERHANDLE(rxin2, rxout2, di->linked_di));

	if (di->rxbufsize > BCMEXTRAHDROOM)
		extra_offset = di->rxextrahdrroom;
	/* Assert that both DMA engines have same pktpools */
	ASSERT(di->pktpool == di->linked_di->pktpool);

#ifdef BULKRX_PKTLIST
	if (DMA_BULKRX_PATH(di))
		tail = di->dma_rx_pkt_list.tail_pkt;
#endif
	for (i = 0; i < n; i++) {
		/* the di->rxbufsize doesn't include the extra headroom, we need to add it to the
		   size to be allocated
		*/
		if (POOL_ENAB(di->pktpool)) {
			ASSERT(di->pktpool);
			p = pktpool_get(di->pktpool);
#ifdef BCMDBG_POOL
			if (p)
				PKTPOOLSETSTATE(p, POOL_RXFILL);
#endif /* BCMDBG_POOL */
		}

		if (p == NULL) {
			DMA_TRACE(("%s: dma_rxfill: out of rxbufs\n", di->name));
			if (i == 0) {
				if (dma_rxidle((hnddma_t *)di)) {
					DMA_TRACE(("%s: rxfill64: ring is empty !\n",
						di->name));
					ring_empty = TRUE;
				}
			}
			DMA_RXNOBUF(di)++;
			break;
		}

		if (extra_offset)
			PKTPULL(DMA_OSH(di), p, extra_offset);

		/* Adjust the address of p for address alignment */
		if (alignment_req > 1) {
			extra_pad = (alignment_req - (uintptr)PKTDATA(DMA_OSH(di), p)) &
				(alignment_req - 1);

		if (extra_pad) {
				PKTPULL(DMA_OSH(di), p, extra_pad);
			}

			PKTSETLEN(DMA_OSH(di), p,
				PKTLEN(DMA_OSH(di), p) & ~(alignment_req - 1));
		}

		/* Do a cached write instead of uncached write since DMA_MAP
		 * will flush the cache.
		*/
		*(uint16 *)(PKTDATA(DMA_OSH(di), p)) = 0;

#if !defined(OSL_CACHE_COHERENT)
#if defined(linux) && (defined(STB) || defined(BCM_ROUTER))
		DMA_MAP(DMA_OSH(di),
			PKTDATA(DMA_OSH(di), p), sizeof(uint16), DMA_TX, NULL, NULL);
#endif
#endif  /* ! OSL_CACHE_COHERENT */

		if (DMASGLIST_ENAB)
			bzero(&di->rxp_dmah[rxout1], sizeof(hnddma_seg_map_t));
#if !defined(OSL_CACHE_COHERENT)
		pa = DMA_MAP(DMA_OSH(di), PKTDATA(DMA_OSH(di), p),
			di->rxbufsize, DMA_RX, p,
			&di->rxp_dmah[rxout1]);
#else
		OSL_VIRT_TO_PHYSADDR(DMA_OSH(di), PKTDATA(DMA_OSH(di), p), pa);
#endif /* OSL_CACHE_COHERENT */
		if (di->hnddma.dmactrlflags & DMA_CTRL_RX_ALIGN_8BYTE) {
			ASSERT(ISALIGNED(PHYSADDRLO(pa), 8));
		}
		else {
			ASSERT(ISALIGNED(PHYSADDRLO(pa), 4));
		}

#ifdef BULKRX_PKTLIST
		if (DMA_BULKRX_PATH(di)) {
			PKTSETLINK(p, NULL);
			if (tail) {
				PKTSETLINK(tail, p);
				di->dma_rx_pkt_list.tail_pkt = tail = p;
			} else {
				ASSERT((di->dma_rx_pkt_list.head_pkt == NULL));
				di->dma_rx_pkt_list.head_pkt = tail = p;
				di->dma_rx_pkt_list.tail_pkt = tail;
			}
		} else
#endif
		{
			/* save the free packet pointer */
			ASSERT(di->rxp[rxout1] == NULL);
			di->rxp[rxout1] = p;
		}

		/* TCM Descriptor */
		flags = 0;
		pktlen = PKTLEN(DMA_OSH(di), p);
		if (rxout1 == (di->nrxd - 1))
			flags = D64_CTRL1_EOT;

		dma64_dd_upd(di, di->rxd64, pa, rxout1, &flags, pktlen);

		rxout1 = NEXTRXD(rxout1);		/* update rxout */

		/* Now program host descriptor */
		/* Store pointer to packet */

#ifdef BULKRX_PKTLIST
		if (!DMA_BULKRX_PATH(di))
#endif
		{
			di->linked_di->rxp[rxout2] = p;
		}

		flags = 0;	/* Reset the flags */
		if (rxout2 == (di->linked_di->nrxd - 1))
			flags = D64_CTRL1_EOT;

		/* Extract out host length */
		pktlen = PKTFRAGLEN(di->linked_DMA_OSH(di), p, LB_FRAG1);

		/* Extract out host addresses */
		pa64.loaddr = PKTFRAGDATA_LO(di->linked_DMA_OSH(di), p, LB_FRAG1);
		pa64.hiaddr = PKTFRAGDATA_HI(di->linked_DMA_OSH(di), p, LB_FRAG1);

		if (di->hnddma.dmactrlflags & DMA_CTRL_RX_ALIGN_8BYTE) {
			ASSERT(ISALIGNED(PHYSADDRLO(pa64.loaddr), 8));
		}

		/* load the descriptor */
		dma64_dd_upd_64_from_params(di->linked_di, di->linked_di->rxd64, pa64, rxout2,
			&flags, pktlen);

		rxout2 = NEXTRXD(rxout2);	/* update rxout */
	}

	di->rxout = rxout1;
	di->linked_di->rxout = rxout2;

	/* update the chip lastdscr pointer */
	DMA64_RX_LD_UPD(di, rxout1);
	DMA64_RX_LD_UPD(di->linked_di, rxout2);

	return !ring_empty;
}
#endif /* D11_SPLIT_RX && DONGLEBUILD */

#ifdef BCM_PCAP
/**
 * A 'receive' DMA engine must be fed with buffers to write received data into. This function
 * 'posts' receive buffers. If the 'packet pool' feature is enabled, the buffers are drawn from the
 * packet pool. Otherwise, the buffers are retrieved using the OSL 'PKTGET' macro.
 *
 *  return FALSE is refill failed completely and ring is empty
 *  this will stall the rx dma and user might want to call rxfill again asap
 */
static bool BCMFASTPATH
dma_pcap_rxfill(hnddma_t *dmah)
{
	dma_info_t *di = DI_INFO(dmah);
	uint16 rxin, rxout;
	uint16 rxactive;
	uint32 flags = 0;
	uint n;
	uint i;
	bool ring_empty;
	int err;
	uint32 host_pktid;
	dma64addr_t pa64;
	void *pcap_hdl = di->dmacommon->pcap_hdl;

	if (DMA_HWA_RX(di)) {
		DMA_ERROR(("%s: HWA unsupported\n", __FUNCTION__));
		return FALSE;
	}

	if (di->rxfill_suspended) {
		DMA_TRACE(("%s: PCAP rx fill suspend\n", __FUNCTION__));
		return FALSE;
	}

	ring_empty = FALSE;

	/*
	 * Determine how many receive buffers we're lacking
	 * from the full complement, allocate, initialize,
	 * and post them, then update the chip rx lastdscr.
	 */

	rxin = di->rxin;
	rxout = di->rxout;
	rxactive = NRXDACTIVE(rxin, rxout);

	DMA_TRACE(("%s: PCAP in/out/activ %d/%d/%d\n", __FUNCTION__, rxin, rxout, rxactive));
	/* if currently posted is more than requested, no need to do anything */
	if (MIN(di->nrxd, di->nrxpost) <= rxactive) {
		goto done;
	}

	/* No. of packets to post is : n = MIN(nrxd, nrxpost) - NRXDACTIVE; */
	n = MIN(di->nrxd - 1, di->nrxpost) - rxactive;

#ifdef BCM_PCAP
	if (di->rs0cd_reset) {
		/* After RX DMA reset, RS0CD is stuck until next rxd is
		 * consumed. Ensure that rxout +n != the RS0CD at reset,
		 * to avoid ambiguity and correctly detect when RS0CD
		 * has truly advanced.
		 */
		if (n > 0 && RXD(rxout + n) == di->rs0cd_last) {
			n--;
		}
	}
#endif /* BCM_PCAP */

	DMA_TRACE(("%s: %s:  post %d\n", di->name, __FUNCTION__, n));

	for (i = 0; i < n; i++) {
		/* fill from the pcap host buffer pool */
		err = wlc_pcap_txrxfill(pcap_hdl, &pa64, &host_pktid);
		if (err != BCME_OK) {
			DMA_TRACE(("%s: dma_pcap_rxfill: out of rxbufs err=%d\n", di->name, err));
			if (i == 0) {
				if (dma_rxidle(dmah)) {
					DMA_ERROR(("%s: rxfill64: ring is empty !\n",
						di->name));
					ring_empty = TRUE;
				}
			}
			DMA_RXNOBUF(di) += (n - i);
			break;
		}

		/* save the free packet pointer */
		ASSERT(di->rxp[rxout] == NULL);
		di->rxp[rxout] = (void *)host_pktid;

		/* reset flags for each descriptor */
		flags = D64_CTRL1_SOF;

		if (di->hnddma.dmactrlflags & DMA_CTRL_RX_ALIGN_8BYTE) {
			ASSERT(ISALIGNED(PHYSADDR64LO(pa64), 8));
		}

		/* Set bit 63 to indicate PCIE addr */
		PHYSADDR64HISET(pa64, PHYSADDR64HI(pa64) | PCI64ADDR_HIGH);

		if (rxout == (di->nrxd - 1))
			flags |= D64_CTRL1_EOT;
		dma64_dd_upd_64_from_params(di, di->rxd64, pa64, rxout,	&flags, PCAP_PKT_BUFSZ);

		rxout = NEXTRXD(rxout);
	} /* for n */

	/* update the chip lastdscr pointer */
	DMA64_RX_LD_UPD(di, rxout);

	di->rxout = rxout;

done:
	return !ring_empty;
} /* dma_pcap_rxfill */

void
dma_pcap_rx(hnddma_t *dmah)
{
	dma_info_t *di = DI_INFO(dmah);
	uint16 rxin, rxin_next, rs0cd;
	void *p;
	uint32 host_pktid;
	void *pcap_hdl = di->dmacommon->pcap_hdl;
	bool final, full;

	if ((di->nrxd == 0) || DMA_HWA_RX(di)) {
		return;
	}

	if (di->rxin == di->rxout) {
		/* no posted descriptors */
		DMA_ERROR(("%s: PCAP rxin/rxout/rs0cd/RS0CD %d/%d/%d/%d\n", __FUNCTION__,
			di->rxin, di->rxout, di->rs0cd, DMA64_RX_CD(di)));
		return;

	}

	rs0cd = DMA64_RX_CD(di);

	if (di->rs0cd_reset) {
		rs0cd = dma_pcap_rx_rs0cd_fixup(di, rs0cd);
	}

	di->rs0cd = rs0cd;
	rxin = di->rxin;

	DMA_TRACE(("%s: PCAP rxin/rs0cd %d/%d\n", __FUNCTION__, rxin, di->rs0cd));
	/* iterate from rxin to rs0cd, advancing rxin */
	while (rxin != di->rs0cd) {
		/* get host dma buffer pointer */
		p = di->rxp[rxin];
		host_pktid = (uint32)p;

		/* advance */
		rxin_next = NEXTRXD(rxin);

		if (rxin_next == di->rs0cd) {
			final = TRUE;
		} else {
			final = FALSE;
		}

		/* dispatch to bus layer, indicate end of batch */
		full = wlc_pcap_rx(pcap_hdl, host_pktid, final);
		if (full) {
			/* couldn't send up -- work item starvation */
			DMA_ERROR(("%s: overflow\n", __FUNCTION__));
			break;
		}

		di->rxp[rxin] = NULL;

		rxin = rxin_next;
	}

	di->rxin = rxin;
	di->rxavail = di->nrxd - NRXDACTIVE(di->rxin, di->rxout) - 1;
}

/** Called when e.g. flushing d11 packets */
static void BCMFASTPATH
dma_pcap_rxreclaim(hnddma_t *dmah)
{
	dma_info_t *di = DI_INFO(dmah);
	void *pcap_hdl = di->dmacommon->pcap_hdl;
	void *p;
	uint32 host_pktid;
	int cnt = 0;

	DMA_TRACE(("%s: dma_pcap_rxreclaim\n", di->name));

	p = dma_getnextrxp(dmah, TRUE);
	while (p != NULL) {
		host_pktid = (uint32)p;
		/* completion to bus layer for the packet */
		wlc_pcap_reclaim_pkt(pcap_hdl, host_pktid);

		/* force=TRUE to get all descriptors */
		p = dma_getnextrxp(dmah, TRUE);

		cnt++;
	}
	if (cnt > 0) {
		/* flush the last items to bus layer */
		wlc_pcap_reclaim_pkts_done(pcap_hdl);
	}
} /* dma_pcap_rxreclaim */

/* After DMA channel resets for enable/disable of promisc pcap mode, HW register
 * RS0CD continues reporting the last completed descriptor index. Must wait until
 * the next transaction for a valid descriptor.
 */
static uint16
dma_pcap_rx_rs0cd_fixup(dma_info_t *di, uint16 rs0cd_hw)
{
	uint16 rs0cd_fixed = rs0cd_hw;

	if (rs0cd_hw == di->rs0cd_last && di->rxin == 0) {
		/* HW reports stale RS0CD: ring is actually empty */
		DMA_NONE(("%s: corrected rxin/rxout/rs0cd/rs0cd_hw %d/%d/%d/%d\n",
			__FUNCTION__, di->rxin, di->rxout, di->rs0cd_last, rs0cd_hw));
		rs0cd_fixed = di->rxin;
	} else {
		/* HW value (rs0cd_hw) is correct */
		di->rs0cd_reset = FALSE;
		DMA_NONE(("%s: active rxin/rxout %d/%d rs0cd= %d->%d\n",
			__FUNCTION__, di->rxin, di->rxout, di->rs0cd_last, rs0cd_hw));
	}

	return rs0cd_fixed;
}
#endif /* BCM_PCAP */

void *
dma_rx_head_pkt_entry_ptr(hnddma_t *dmah)
{
	dma_info_t *di = DI_INFO(dmah);
	void *p = NULL;
	BCM_REFERENCE(p);
#ifdef BULKRX_PKTLIST
	p = &di->dma_rx_pkt_list.head_pkt;
	DMA_NONE(("%s: dma_rx_head_pkt_entry_ptr head = %p tail = %p\n", di->name,
		di->dma_rx_pkt_list.head_pkt, di->dma_rx_pkt_list.tail_pkt));
#else
	p = &di->rxp[di->rxin];
	DMA_NONE(("%s: dma_rx_head_pkt_entry_ptr head = %p\n", di->name, p));
#endif
	return p;
}

/* PCN pktpool dump */
void
pcn_pktpool_dump(hnddma_t *dmah, int fifo, struct bcmstrbuf *b)
{
#if defined(BCMRX_PCN) && defined(BCMRX_PCN_PKTPOOL)
	dma_info_t *di = DI_INFO(dmah);
	pktpool_t *pktpool = (pktpool_t *)OSH_GET_PCNPKTPOOL(DMA_OSH(di));

	if (!di->bcmrx_pcn_fifo) {
		return;
	}

	bcm_bprintf(b, "fifo%d: rxin %d rxout %d nrxd %d avail %d rxact %d nrxpost %d rxnobuf %d ",
		fifo, di->rxin, di->rxout,
		di->nrxd, di->rxavail, (NRXDACTIVE(di->rxin, di->rxout)),
		di->nrxpost, di->dmacommon->rxnobuf);
	bcm_bprintf(b, "pool-tot %d pool-avail %d pool-max %d n_pkts %d\n",
		pktpool_tot_pkts(pktpool), pktpool_avail(pktpool),
		pktpool_max_pkts(pktpool), pktpool->n_pkts);
#else
	bcm_bprintf(b, "PCN pktpool is not available\n");
#endif /* BCMRX_PCN && BCMRX_PCN_PKTPOOL */
}

#if defined(WLSPP_NIC)
/* Peeks into the latest CD and returns newly arrived packet count
 * i.e., cd_peek to cd_latest
 */
uint16 BCMFASTPATH
dma_rx_spp_progressive_pktcnt(hnddma_t *dmah, uint32 fifo)
{
	dma_info_t *di = DI_INFO(dmah);
	uint16	* cd_peek_p;
#ifdef BCM_HWALITE
	dma_mlo_aux_info_t *aux_info = NULL;
	uint32	rcvptrbase;
#endif /* BCM_HWALITE */
	uint32	nrxd, curr;
	uint32	rxpkt_ready = 0;
#if defined(D11_SPLIT_RX)
	uint32	rxpkt_ready_link = 0;
	uint16	rs0cd_link = 0;
#endif /* D11_SPLIT_RX */

	ASSERT(fifo <= RX_FIFOS_MAX);

#ifdef BCM_HWALITE
	rcvptrbase = di->rcvptrbase;

	/* dma_xx for MLO-NIC is supported only with HWALite */
	ASSERT(!IS_MLO_RXFIFO(fifo) || mlc_hwalite_is_enable(DMA_MLC_DEV(di)));

	if (IS_MLO_RXFIFO_AAP(fifo)) {
		uint32	mlo_unit = MLO_RXFIFO_TO_MLOUNIT(fifo);

		ASSERT(mlo_role(DMA_MLC_DEV(di)) == MLC_ROLE_MAP);
		ASSERT(mlo_unit <= DMA_MAX_MLO_AUX_LINKS);
		aux_info = DMA_MLO_AUX_INFO(di, mlo_unit);

		mlc_hwalite_get_aux_rxdma_info(DMA_MLC_DEV(di), fifo, &nrxd,
			NULL, NULL, &rcvptrbase);
		cd_peek_p = DMA_CD_PEEK_PTR(aux_info);

#if defined(D11_SPLIT_RX)
		if (di->split_fifo) {
			dma_mlo_aux_info_t *aux_info_link;

			aux_info_link = DMA_MLO_AUX_INFO(di->linked_di, mlo_unit);

			rs0cd_link = aux_info_link->rs0cd;

			if (di->split_fifo == SPLIT_FIFO_0) {
				cd_peek_p = DMA_CD_PEEK_PTR(aux_info_link);
			}
		}
#endif /* D11_SPLIT_RX */
	} else
#endif /* BCM_HWALITE */
	{
		nrxd = di->nrxd;
		cd_peek_p = DMA_CD_PEEK_PTR(di);

#if defined(D11_SPLIT_RX)
		if (di->split_fifo) {
			rs0cd_link = di->linked_di->rs0cd;
			if (di->split_fifo == SPLIT_FIFO_0) {
				cd_peek_p = DMA_CD_PEEK_PTR(di->linked_di);
			}
		}
#endif /* D11_SPLIT_RX */
	}

#ifdef BCM_HWALITE
	/* Get the latest CD */
	if (IS_MLO_RXFIFO(fifo)) {
		uint16 cd;
		cd	= mlc_hwalite_rxfifo_cd(DMA_MLC_DEV(di), fifo);
		curr	= (uint16)((cd - B2I(rcvptrbase, di->dd64_size)));
	} else
#endif /* BCM_HWALITE */
	{
#ifdef BCM_PCAP
		ASSERT(di->rs0cd_reset == FALSE);
#endif /* BCM_PCAP */
		curr = DMA64_RX_CD(di);
	}

	/* Get the count of newly arrived packets */
	rxpkt_ready = NRXDACTIVE_MLO(*cd_peek_p, curr, nrxd);

#ifdef BCM_HWALITE
	if (IS_MLO_RXFIFO_AAP(fifo)) {
		aux_info->rs0cd = curr;
	} else
#endif /* BCM_HWALITE */
	{
		di->rs0cd = curr;
	}

#if defined(D11_SPLIT_RX)
	if (di->split_fifo) {
		/* Get the lowest CD of both RxFIFOs and re-compute newly arrived packets */
		rxpkt_ready_link = NRXDACTIVE_MLO(*cd_peek_p, rs0cd_link, nrxd);
		if (rxpkt_ready_link < rxpkt_ready) {
			rxpkt_ready = rxpkt_ready_link;
			curr = rs0cd_link;
		}
	}
#endif /* D11_SPLIT_RX */

	/* Update CD peek to latest */
	*cd_peek_p = curr;

	return rxpkt_ready;
} /* dma_rx_spp_progressive_pktcnt */
#endif /* WLSPP_NIC */

#if defined(HWSPC_SOUP_BUILD)
void
dma_rx_ld_upd(hnddma_t *dmah, uint32 fifo, uint16 rxout)
{
	dma_info_t *di = DI_INFO(dmah);

	/* Support only for Split RxFIFO */
	ASSERT(di->split_fifo == SPLIT_FIFO_1);

#ifdef BCM_HWALITE
	/* update the chip lastdscr pointer */
	if (mlc_hwalite_is_enable(DMA_MLC_DEV(di))) {
		uint32	f1_rcvptrbase;
		uint32	f0_rcvptrbase;

		if (IS_MLO_RXFIFO_AAP(fifo)) {
			mlc_hwalite_get_aux_rxdma_info(DMA_MLC_DEV(di), fifo, NULL,
				NULL, NULL, &f1_rcvptrbase);
			mlc_hwalite_get_aux_rxdma_info(DMA_MLC_DEV(di), fifo - 1, NULL,
				NULL, NULL, &f0_rcvptrbase);
		} else {
			f1_rcvptrbase = di->rcvptrbase;
			f0_rcvptrbase = di->linked_di->rcvptrbase;
		}

		/* MLO LD UPDATE for RXFIFO-1 */
		mlc_hwalite_rxfifo_ld_upd(DMA_MLC_DEV(di), fifo,
			(uint16)(B2I(f1_rcvptrbase, sizeof(dma64dd_t)) + rxout));
		mlc_hwalite_rxfifo_ld_upd(DMA_MLC_DEV(di), fifo - 1,
			(uint16)(B2I(f0_rcvptrbase, sizeof(dma64dd_t)) + rxout));
	} else
#endif /* BCM_HWALITE */
	{
		/* update the chip lastdscr pointer */
		DMA64_RX_LD_UPD(di, rxout);
		DMA64_RX_LD_UPD(di->linked_di, rxout);
	}
}

uint16
dma_rx_cd_get(hnddma_t *dmah, uint32 fifo)
{
	dma_info_t *di = DI_INFO(dmah);
	uint16 cd;

	/* Support only for Split RxFIFO */
	ASSERT(di->split_fifo);

#ifdef BCM_HWALITE
	/* update the chip lastdscr pointer */
	if (mlc_hwalite_is_enable(DMA_MLC_DEV(di))) {
		uint32	rcvptrbase;

		if (IS_MLO_RXFIFO_AAP(fifo)) {
			mlc_hwalite_get_aux_rxdma_info(DMA_MLC_DEV(di), fifo, NULL,
				NULL, NULL, &rcvptrbase);
		} else {
			rcvptrbase = di->rcvptrbase;
		}

		/* Get CD for RXFIFO */
		cd	= mlc_hwalite_rxfifo_cd(DMA_MLC_DEV(di), fifo);
		cd	= (uint16)((cd - B2I(rcvptrbase, di->dd64_size)));
	} else
#endif /* BCM_HWALITE */
	{
#ifdef BCM_PCAP
		ASSERT(di->rs0cd_reset == FALSE);
#endif /* BCM_PCAP */

		cd = DMA64_RX_CD(di);
	}

	return cd;
}
#endif /* HWSPC_SOUP_BUILD */
