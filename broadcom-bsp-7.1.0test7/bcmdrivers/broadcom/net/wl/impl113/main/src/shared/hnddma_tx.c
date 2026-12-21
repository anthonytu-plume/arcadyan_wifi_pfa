/*
 * Generic Broadcom Home Networking Division (HND) DMA transmit routines.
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
 * $Id: hnddma_tx.c 877811 2026-08-23 21:37:16Z $
 */

/**
 * @file
 * @brief
 * Source file for HNDDMA module. This file contains the functionality for the TX data path.
 */

#include <bcm_cfg.h>
#include <typedefs.h>
#include <bcmdefs.h>
#include <bcmdevs.h>
#include <osl.h>
#include <bcmendian.h>
#include <hndsoc.h>
#include <bcmutils.h>
#include <siutils.h>

#include <sbhnddma.h>
#include <hnddma.h>
#include "hnddma_priv.h"

#ifdef BCM_HWALITE
#include <mlc_export.h>
#endif

#if defined(HWSPC_SOUP_BUILD)
#include <hwspc_export.h>
#endif /* HWSPC_SOUP_BUILD */

/* Packets allocated from BPM and have dirty set, can avail of smart cache-op */
#if defined(BCM_NBUFF_PKT) && (defined(CONFIG_BCM_BPM) || \
	defined(CONFIG_BCM_BPM_MODULE))
#define NBUFF_PKT_BPM_COHERENCY /* Smart cache-flush of dirty lines */
#endif /* BCM_NBUFF_PKT && CONFIG_BCM_BPM */

#ifdef BCMLFRAG
static int dma64_txfast_lfrag(dma_info_t *di, void *p0, bool commit);
#endif /* BCMLFRAG */

#if defined(BULK_DESCR_FLUSH)
static void BCMFASTPATH
dma_bulk_descr_tx_map(hnddma_t *dmah, uint16 start, bool is_txout)
{
#if !defined(OSL_CACHE_COHERENT)
	dma_info_t *di = DI_INFO(dmah);
	uint16 flush_cnt;

	// di->txout is the next available descriptor.
	flush_cnt = dma_get_txd_count(dmah, start, is_txout);

	if (flush_cnt) {
		// di can be TX or AQM
		if (start > di->txout) {
			DMA_MAP(DMA_OSH(di),
				DMA_AQM_DESC_SHORT(di) ? dma64_txd64_short(di, 0) :
				dma64_txd64(di, 0), DMA64_FLUSH_LEN(di, di->txout),
				DMA_TX, NULL, NULL);
			flush_cnt -= di->txout;
		}
		DMA_MAP(DMA_OSH(di), DMA_AQM_DESC_SHORT(di) ? dma64_txd64_short(di, start) :
			dma64_txd64(di, start), DMA64_FLUSH_LEN(di, flush_cnt),
			DMA_TX, NULL, NULL);
	}
#endif /* ! OSL_CACHE_COHERENT */
}

bool BCMFASTPATH
dma_bulk_descr_tx_is_active(hnddma_t *dmah)
{
	return (DMA_BULK_DESCR_TX_IS_VALID(DI_INFO(dmah)));
}

/* This API must be called by any user to mark start of user bulk dma tx
 */
void BCMFASTPATH
dma_bulk_descr_tx_start(hnddma_t *dmah)
{
	dma_info_t *di = DI_INFO(dmah);
	/* save the current txout */
	di->bulk_descr_tx_start_txout = di->txout;
}

/* This API must be called by any user to cancel user bulk dma tx in case of errors */
void BCMFASTPATH
dma_bulk_descr_tx_cancel(hnddma_t *dmah)
{
	/* save the current txout */
	DMA_BULK_DESCR_TX_SET_INVALID(DI_INFO(dmah));
}

/* If an user is performing bulk dma tx, this api must be called (instead of dma_comit)
 * at the end of bulk dma tx.
 * A dma_bulk_map is done here.
 */
void BCMFASTPATH
dma_bulk_descr_tx_commit(hnddma_t *dmah, bool aqm_fifo)
{
	dma_info_t *di = DI_INFO(dmah);

	/* Make sure first user dma bulk tx is indeed active */
	ASSERT(DMA_BULK_DESCR_TX_IS_VALID(di));

	if (DMA_BULK_DESCR_TX_IS_VALID(di)) {
		dma_bulk_descr_tx_map(dmah, di->bulk_descr_tx_start_txout, TRUE);
		/* reset the bulk dma dd idx */
		DMA_BULK_DESCR_TX_SET_INVALID(di);
	}

	/* issue the commit */
	dma_txcommit_ext(dmah, aqm_fifo);
}
#endif  /* BULK_DESCR_FLUSH */

int BCMFASTPATH
dma_txreclaim(hnddma_t *dmah, txd_range_t range)
{
	dma_info_t *di = DI_INFO(dmah);
	void *p;
	int pktcnt = 0;

	DMA_TRACE(("%s: dma_txreclaim %s\n", di->name,
	           (range == HNDDMA_RANGE_ALL) ? "all" :
	           ((range == HNDDMA_RANGE_TRANSMITTED) ? "transmitted" : "transfered")));

	if (di->txin == di->txout)
		return 0;

	/* if this is decriptor only DMA then just reset the txin. No data packets to free */
	if (DMA_AQM_DESC(di)) {
		DMA_TRACE(("%s: DESC only DMA. Seting txin=txout=%d\n", di->name, di->txout));
		di->txin = di->txout;
		di->hnddma.txavail = di->ntxd - 1;
		return 0;
	}

	/* count the number of txp pointers that are non-null */
#ifdef BULK_PKTLIST
	if (DMA_BULK_PATH(di)) {
		void *link;

		p = DMA_GET_LISTHEAD(di);
		while (p) {
			/* Set list head to the next packet in the list */
			DMA_SET_LISTHEAD(di, DMA_GET_NEXTPKT(p));
			link = DMA_GET_NEXTPKT(p);

			/* Zero the link of the packet */
			PKTSETLINK(p, NULL);

			/* lbuf/sk_buff field used for dma index has to be zeroed out
			 * before sending packet back to WLAN layer to
			 * prevent unexpected crashes.
			 */
			DMA_SET_INDEX(DMA_OSH(di), p, 0);

			PKTFREE(DMA_OSH(di), p, TRUE);
			pktcnt++;
			p = link;
		}
		ASSERT(DMA_GET_LISTHEAD(di) == NULL);
		DMA_SET_LISTTAIL(di, NULL);
#ifdef BULK_PKTLIST_DEBUG
		di->dma_pkt_list.last_pkt = NULL;
		di->dma_pkt_list.last_bulk_pkt = NULL;
		di->dma_pkt_list.last_txin = 0;
		di->dma_pkt_list.last_bulk_txin = 0;
		di->dma_pkt_list.last_bulk_ncons = 0;
		di->dma_pkt_list.last_bulk_npkt = 0;
		di->dma_pkt_list.npkt = 0;
#endif /* BULK_PKTLIST_DEBUG */
	} else
#endif /* BULK_PKTLIST */
	if (di->txp != NULL) {
		while ((p = dma_getnexttxp(dmah, range))) {
			PKTFREE(DMA_OSH(di), p, TRUE);
			pktcnt++;
		}
	}

	di->txin = di->txout;
	di->hnddma.txavail = di->ntxd - 1;

	return pktcnt;
}

#if defined(WL_SPC) || defined(BCM_WKB)
static bool BCMFASTPATH
is_last_frag(uint8 index, uint8 nfrags)
{
	return (index + 1) == nfrags;
}

/*
 * This procedure takes a single data buffer and its length for DMA. It is
 * actually agnostic to WL_SPC and _dma_txfast's pkt->next loop can be replaced
 * with this later, if we decide to drop support for DMASGLIST_ENAB for good.
 * *flags is returned as well because of "if last txd eof not set, fix it" code
 * which probably can be done in this routine too.
 */
static int BCMFASTPATH
_dma_txfast_buff(dma_info_t *di, void *p0, bool commit, uchar *data, uint len,
		uint32 *flags, bool first, bool last, uint16 txout, bool isfrag, uint8 frag_idx)
{
	dmaaddr_t pa;

#if defined(BCM_WKB)
	if ((data == NULL) || (len == 0)) {
		return BCME_BADLEN;
	}
#endif /* BCM_WKB */

	/* return nonzero if out of tx descriptors */
	if (NEXTTXD(txout) == di->txin)
		return BCME_NORESOURCE;

	if (len == 0)
		return BCME_BADLEN;

	/* get physical address of buffer start */
	OSL_VIRT_TO_PHYSADDR(DMA_OSH(di), data, pa);

	*flags = 0;

	if (first) {
		*flags |= D64_CTRL1_SOF;
	}

	if (last) {
		/* Set "interrupt on completion" bit only on last commit packet
		 * to reduce the Tx completion event
		 */
		*flags |= D64_CTRL1_EOF;
		if (commit)
			*flags |= D64_CTRL1_IOC;
	}

	if (txout == (di->ntxd - 1))
		*flags |= D64_CTRL1_EOT;

	if (di->burstsize_ctrl)
		*flags |= D64_CTRL1_NOTPCIE;

#if defined(BCM_TX_MAC_LLC_OFFLOAD_NIC)
	dma64_dd_upd_llc_fixup(di, di->txd64, pa, txout, flags, len, p0, isfrag, frag_idx);
#else
	dma64_dd_upd(di, di->txd64, pa, txout, flags, len);
#endif
#ifdef BULK_PKTLIST_DEBUG
	ASSERT(di->txp[txout] == NULL);
#else
	if (!DMA_BULK_PATH(di)) {
		/* bump the tx descriptor index */
		ASSERT(di->txp[txout] == NULL);
	}
#endif
	return BCME_OK;
}

#if defined(WL_SPC)
/**
 * !! tx entry routine
 * WARNING: call must check the return value for error.
 *   the error(toss frames) could be fatal and cause many subsequent hard to debug problems
 */
static int BCMFASTPATH
dma_txfast_spc(dma_info_t *di, void *p0, bool commit)
{
	uint16 txout = di->txout;
	uint32 flags = 0;
	uint8 nfrags, i = 0;
	int ret;
	bool war, is_last;

	DMA_TRACE(("%s: %s\n", di->name, __FUNCTION__));

	txout = di->txout;
	war = (di->hnddma.dmactrlflags & DMA_CTRL_DMA_AVOIDANCE_WAR) ? TRUE : FALSE;

	nfrags = PKTFRAGCNT(DMA_OSH(di), p0);

	/* the very first subframe is the last if there are no fragments */
	is_last = !nfrags;
	/*
	 * The first segment is the 'data' field of the PKT, so we just DMA it.
	 * Note that the PKTLEN is the length of *just this segment*
	 */
	ret = _dma_txfast_buff(di, p0, commit,
			PKTDATA(DMA_OSH(di), p0), PKTLEN(DMA_OSH(di), p0),
			&flags, TRUE, is_last, txout, FALSE, 0);

	if (ret == BCME_NORESOURCE) {
		goto spc_outoftxd;
	}
	if (ret == BCME_OK) {
		txout = NEXTTXD(txout);
	}

	for (i = 0; i < nfrags; i++) {
		is_last = is_last_frag(i, nfrags);
		/*
		 * this is the part that differs from the base _dma_txfast()
		 * implementation. Instead of walking through subframes with
		 * PKTNEXT, we walk through the segments attached to this one
		 * PKT.
		 */
		ret = _dma_txfast_buff(di, p0, commit,
				(uchar *) PKTFRAGDATA(DMA_OSH(di), p0, i),
				PKTFRAGLEN(DMA_OSH(di), p0, i),
				&flags, FALSE, is_last, txout, TRUE, i);

		if (ret == BCME_NORESOURCE) {
			goto spc_outoftxd;
		}
		if (ret == BCME_OK) {
			txout = NEXTTXD(txout);
		}
	}

	/* if last txd eof not set, fix it */
	if (!(flags & D64_CTRL1_EOF))
		W_SM(&di->txd64[PREVTXD(txout)].ctrl1,
		     BUS_SWAP32(flags | D64_CTRL1_IOC | D64_CTRL1_EOF));

#ifdef BULK_PKTLIST_DEBUG
	/* save the packet */
	di->txp[PREVTXD(txout)] = p0;
#else
	if (!DMA_BULK_PATH(di)) {
		/* save the packet */
		di->txp[PREVTXD(txout)] = p0;
	}
#endif

	/* bump the tx descriptor index */
	di->txout = txout;

	/* kick the chip */
	if (commit) {
		dma64_txcommit_local(di, di->txout, FALSE);
	}

	/* tx flow control */
	di->hnddma.txavail = di->ntxd - NTXDACTIVE(di->txin, di->txout) - 1;

	return 0;

spc_outoftxd:
	DMA_ERROR(("%s: %s: out of txds !!!\n", di->name, __FUNCTION__));
	di->hnddma.txavail = 0;
	DMA_TXNOBUF(di)++;
	return -1;
}
#endif /* WL_SPC */
#endif /* WL_SPC || BCM_WKB */

#if defined(BCM_WKB)
/**
 * !! tx entry routine (WKB variant)
 * WARNING: call must check the return value for error.
 *   the error(toss frames) could be fatal and cause many subsequent hard to debug problems
 *
 * Note:
 * - Doesn't suport segmentation
 */
static int BCMFASTPATH
_dma_txfast(dma_info_t *di, void *p0, bool commit)
{
	void *next;
	uint16 txout;
	uint32 flags = 0;
	uint8 nfrags, i = 0;
	int ret;
	bool is_last, is_first;
#if defined(BCMDBG)
	int numd = 0;
#endif /* BCMDBG */

	DMA_TRACE(("%s: %s\n", di->name, __FUNCTION__));

	ASSERT(DMA_BULK_PATH(di));
	ASSERT(!DMASGLIST_ENAB);

	txout = di->txout;
	is_first = TRUE;

	for (; p0; p0 = next) {

		next = PKTNEXT(DMA_OSH(di), p0);

		nfrags = PKTFRAGCNT(DMA_OSH(di), p0);
		/* the very first subframe is the last if there are no fragments */
		is_last = (next == NULL) ? !nfrags : FALSE;

#if defined(BCMDBG)
		if (numd > di->aqm_max) {
			DMA_ERROR(("%s %d: numd %d > %d (out of numd), flags 0x%08x\n",
				__FUNCTION__, __LINE__, numd, di->aqm_max, flags));
			ASSERT(0);
		}
#endif /* BCMDBG */

		/*
		 * The first segment is the 'data' field of the PKT, so we just DMA it.
		 * Note that the PKTLEN is the length of *just this segment*
		 */
		ret = _dma_txfast_buff(di, p0, commit,
				PKTDATA(DMA_OSH(di), p0), PKTLEN(DMA_OSH(di), p0),
				&flags, is_first, is_last, txout, FALSE, 0);

		is_first = FALSE;

		if (ret == BCME_NORESOURCE) {
			goto outoftxd;
		}
		if (ret == BCME_OK) {
			txout = NEXTTXD(txout);
#if defined(BCMDBG)
			numd++;
#endif /* BCMDBG */
		}

		ASSERT(PKTFRAGDATA(DMA_OSH(di), p0, LB_FRAG1) == NULL);

		for (i = 0; i < nfrags; i++) {

			is_last = (next == NULL) ? is_last_frag(i, nfrags) : FALSE;

			/*
			 * this is the part that differs from the base _dma_txfast()
			 * implementation. Instead of walking through subframes with
			 * PKTNEXT, we walk through the segments attached to this one
			 * PKT.
			 */
			ret = _dma_txfast_buff(di, p0, commit,
					(uchar *) PKTFRAGDATA(DMA_OSH(di), p0, i),
					PKTFRAGLEN(DMA_OSH(di), p0, i),
					&flags, FALSE, is_last, txout, TRUE, i);

			if (ret == BCME_NORESOURCE) {
				goto outoftxd;
			}
			if (ret == BCME_OK) {
				txout = NEXTTXD(txout);
#if defined(BCMDBG)
				numd++;
#endif /* BCMDBG */
			}
		}

	}

	/* if last txd eof not set, fix it */
	if (!(flags & D64_CTRL1_EOF)) {
		W_SM(&di->txd64[PREVTXD(txout)].ctrl1,
		     BUS_SWAP32(flags | D64_CTRL1_IOC | D64_CTRL1_EOF));
	}

#ifdef BULK_PKTLIST_DEBUG
	/* save the packet */
	di->txp[PREVTXD(txout)] = p0;
#endif /* BULK_PKTLIST_DEBUG */

	/* bump the tx descriptor index */
	di->txout = txout;

	/* kick the chip */
	if (commit) {
		dma64_txcommit_local(di, di->txout, FALSE);
	}

	/* tx flow control */
	di->hnddma.txavail = di->ntxd - NTXDACTIVE(di->txin, di->txout) - 1;

	return 0;

outoftxd:

	/* bump the tx descriptor index */
	di->txout = txout;

	DMA_ERROR(("%s: %s: out of txds !!!\n", di->name, __FUNCTION__));
	di->hnddma.txavail = 0;
	DMA_TXNOBUF(di)++;
	return -1;
}

#else /* ! BCM_WKB */
/**
 * !! tx entry routine
 * WARNING: call must check the return value for error.
 *   the error(toss frames) could be fatal and cause many subsequent hard to debug problems
 */
static int BCMFASTPATH
_dma_txfast(dma_info_t *di, void *p0, bool commit)
{
	void *p, *next;
	uchar *data;
	uint len;
	uint16 txout;
	uint32 flags = 0;
	dmaaddr_t pa;
	bool war;
#if defined(BCMDBG)
	int numd = 0;
#endif /* BCMDBG */

	DMA_TRACE(("%s: dma_txfast\n", di->name));

	if (DMA_HWA_TX(di)) {
		DMA_ERROR(("%s: Why go through SW txfast when HWA TX is enabled?\n",
			__FUNCTION__));
		ASSERT(0);
	}

	/* new DMA routine for LFRAGS */
#ifdef BCMLFRAG
	if (BCMLFRAG_ENAB()) {
		if (PKTISTXFRAG(DMA_OSH(di), p0)) {
			return dma64_txfast_lfrag(di, p0, commit);
		}
	}
#endif

#ifdef WL_SPC
	if (PKTISSPC(DMA_OSH(di), p0)) {
		return dma_txfast_spc(di, p0, commit);
	}
#endif /* WL_SPC */

	txout = di->txout;
	war = (di->hnddma.dmactrlflags & DMA_CTRL_DMA_AVOIDANCE_WAR) ? TRUE : FALSE;

	/*
	 * Walk the chain of packet buffers
	 * allocating and initializing transmit descriptor entries.
	 */
	for (p = p0; p; p = next) {
		uint nsegs, j, segsadd;
		hnddma_seg_map_t *map = NULL;

		data = PKTDATA(DMA_OSH(di), p);
		len = PKTLEN(DMA_OSH(di), p);
		next = PKTNEXT(DMA_OSH(di), p);

		/* return nonzero if out of tx descriptors */
		if (NEXTTXD(txout) == di->txin)
			goto outoftxd;

		if (len == 0)
			continue;

		/* get physical address of buffer start */
		if (DMASGLIST_ENAB)
			bzero(&di->txp_dmah[txout], sizeof(hnddma_seg_map_t));

#if defined(OSL_CACHE_COHERENT)
		OSL_VIRT_TO_PHYSADDR(DMA_OSH(di), data, pa);
#else /* ! OSL_CACHE_COHERENT */
		{
#if defined(NBUFF_PKT_BPM_COHERENCY)
			uchar *dirty = PKTDIRTYP(DMA_OSH(di), p);
			if (dirty && ((dirty - data) > 0) && ((dirty - data) <= len))
				pa = DMA_MAP(DMA_OSH(di), data, (dirty - data), DMA_TX, p,
					&di->txp_dmah[txout]);
			else
#endif /* NBUFF_PKT_BPM_COHERENCY */
			{
				pa = DMA_MAP(DMA_OSH(di), data, len,
					DMA_TX, p, &di->txp_dmah[txout]);
			}
		}
#endif /* ! OSL_CACHE_COHERENT */

		if (DMASGLIST_ENAB) {
			map = &di->txp_dmah[txout];

			/* See if all the segments can be accounted for */
			if (map->nsegs > (uint)(di->ntxd - NTXDACTIVE(di->txin, di->txout) - 1))
				goto outoftxd;

			nsegs = map->nsegs;
		} else
			nsegs = 1;

		segsadd = 0;
		for (j = 1; j <= nsegs; j++) {
			flags = 0;

			if (p == p0 && j == 1) {
				flags |= D64_CTRL1_SOF;
#if defined(BCMDBG)
				numd = 1;
#endif /* BCMDBG */
			}

			/* With a DMA segment list, Descriptor table is filled
			 * using the segment list instead of looping over
			 * buffers in multi-chain DMA. Therefore, EOF for SGLIST is when
			 * end of segment list is reached.
			 */
			if ((!DMASGLIST_ENAB && next == NULL) ||
			    (DMASGLIST_ENAB && j == nsegs)) {
				/* Set "interrupt on completion" bit only on last commit packet
				 * to reduce the Tx completion event
				 */
				flags |= D64_CTRL1_EOF;
				if (commit)
					flags |= D64_CTRL1_IOC;
			}

			if (txout == (di->ntxd - 1))
				flags |= D64_CTRL1_EOT;

			if (di->burstsize_ctrl)
				flags |= D64_CTRL1_NOTPCIE;

			if (DMASGLIST_ENAB) {
				len = map->segs[j - 1].length;
				pa = map->segs[j - 1].addr;
				if (len > 128 && war) {
					uint remain, new_len, align64;
					/* check for 64B aligned of pa */
					align64 = (uint)(PHYSADDRLO(pa) & 0x3f);
					align64 = (64 - align64) & 0x3f;
					new_len = len - align64;
					remain = new_len % 128;
					if (remain > 0 && remain <= 4) {
						uint32 buf_addr_lo;
						uint32 tmp_flags =
							flags & (~(D64_CTRL1_EOF | D64_CTRL1_IOC));
						flags &= ~(D64_CTRL1_SOF | D64_CTRL1_EOT);
						remain += 64;
						dma64_dd_upd(di, di->txd64, pa, txout,
							&tmp_flags, len-remain);
#ifdef BULK_PKTLIST_DEBUG
						ASSERT(di->txp[txout] == NULL);
#else
						if (!DMA_BULK_PATH(di)) {
							ASSERT(di->txp[txout] == NULL);
						}
#endif
						txout = NEXTTXD(txout);
						/* return nonzero if out of tx descriptors */
						if (txout == di->txin) {
							DMA_ERROR(("%s: dma_txfast: Out-of-DMA"
								" descriptors (txin %d txout %d"
								" nsegs %d)\n", __FUNCTION__,
								di->txin, di->txout, nsegs));
							goto outoftxd;
						}
						if (txout == (di->ntxd - 1))
							flags |= D64_CTRL1_EOT;
						buf_addr_lo = PHYSADDRLO(pa);
						PHYSADDRLOSET(pa, (PHYSADDRLO(pa) + (len-remain)));
						if (PHYSADDRLO(pa) < buf_addr_lo) {
							PHYSADDRHISET(pa, (PHYSADDRHI(pa) + 1));
						}
						len = remain;
						segsadd++;
						di->dma_avoidance_cnt++;
					}
				}
			}
#if defined(BCMDBG)
			if (numd > di->aqm_max) {
				DMA_ERROR(("%s %d: numd %d > %d (out of numd), flags 0x%08x\n",
				__func__, __LINE__, numd, di->aqm_max, flags));
				ASSERT(0);
			}
#endif /* BCMDBG */
#if defined(BCM_TX_MAC_LLC_OFFLOAD_NIC)
			dma64_dd_upd_llc_fixup(di, di->txd64, pa, txout, &flags, len, p, FALSE, 0);
#else
			dma64_dd_upd(di, di->txd64, pa, txout, &flags, len);
#endif
#ifdef BULK_PKTLIST_DEBUG
			ASSERT(di->txp[txout] == NULL);
#else
			if (!DMA_BULK_PATH(di)) {
				/* bump the tx descriptor index */
				ASSERT(di->txp[txout] == NULL);
			}
#endif
			txout = NEXTTXD(txout);
#if defined(BCMDBG)
			numd++;
#endif /* BCMDBG */
			/* return nonzero if out of tx descriptors */
			if (txout == di->txin) {
				DMA_ERROR(("%s: dma_txfast: Out-of-DMA descriptors"
					   " (txin %d txout %d nsegs %d)\n", __FUNCTION__,
					   di->txin, di->txout, nsegs));
				goto outoftxd;
			}
		}
		if (segsadd && DMASGLIST_ENAB)
			map->nsegs += segsadd;

		/* See above. No need to loop over individual buffers */
		if (DMASGLIST_ENAB)
			break;
	}

	/* if last txd eof not set, fix it */
	if (!(flags & D64_CTRL1_EOF))
		W_SM(&di->txd64[PREVTXD(txout)].ctrl1,
		     BUS_SWAP32(flags | D64_CTRL1_IOC | D64_CTRL1_EOF));

#ifdef BULK_PKTLIST_DEBUG
	/* save the packet */
	di->txp[PREVTXD(txout)] = p0;
#else
	if (!DMA_BULK_PATH(di)) {
		/* save the packet */
		di->txp[PREVTXD(txout)] = p0;
	}
#endif

#if !defined(OSL_CACHE_COHERENT)
#if defined(BULK_DESCR_FLUSH)
	if (!DMA_BULK_DESCR_TX_IS_VALID(di)) {
		uint32 flush_cnt = NTXDACTIVE(di->txout, txout);
		/* Should not be AQM */
		ASSERT(!DMA_AQM_DESC_SHORT(di));
		if (txout < di->txout) {
			DMA_MAP(DMA_OSH(di), dma64_txd64(di, 0), DMA64_FLUSH_LEN(di, txout),
				DMA_TX, NULL, NULL);
			flush_cnt -= txout;
		}
		DMA_MAP(DMA_OSH(di), dma64_txd64(di, di->txout),
				DMA64_FLUSH_LEN(di, flush_cnt),
		        DMA_TX, NULL, NULL);
	}
#endif  /* BULK_DESCR_FLUSH */
#endif  /* !OSL_CACHE_COHERENT */

	/* bump the tx descriptor index */
	di->txout = txout;

	/* kick the chip */
	if (commit) {
		dma64_txcommit_local(di, di->txout, FALSE);
	}

	/* tx flow control */
	di->hnddma.txavail = di->ntxd - NTXDACTIVE(di->txin, di->txout) - 1;

	return (0);

outoftxd:
	DMA_ERROR(("%s: dma_txfast: out of txds !!!\n", di->name));
	di->hnddma.txavail = 0;
	DMA_TXNOBUF(di)++;
	return (-1);
}
#endif /* ! BCM_WKB */

#ifdef BULK_PKTLIST
/* General description
 * ===================
 * The Bulk DMA enqueue maintains a linked list of packets enqueued for transmission
 * by the DMA hardware.
 * Previously this was stored in a parallel ring of buffers (txp) to the actual DMA descriptor ring
 *
 * In this method, the enqueued packets are held in a linked list and the head of the list is
 * maintained by the DMA di control structure.
 *
 * A new packet is appended to the end of this pending list,
 * the mapping proceeds as before as does the
 * special per-packet handling of SDF and LFRAG packets.
 *
 * Optionally this can be bulk mapped at the end if there is a chain of packets but this determines
 * on the specific implementation and features such as Secure DMA or the SGLIST processing.
 *
 * dma_txfast() is a default case of routine with a list containing 1 packet
 *
 * Detailed description
 * ====================
 *
 * Bulk DMA Enqueue accepts di and list of packets - txlist.
 *
 * List of packets are a 2 way linked list.
 *  Pkt heads joined to the next packet via  PKTLINK(). NULL terminates pkt list
 *  Pkt buffers joined via PKTNEXT(). NULL terminated buffer list
 *
 * di structure contains a list_head and list_tail pointer.
 *
 * Accessor macros handle the packet manipulations using PKTLINK() and PKTNEXT()
 *
 * Extract initial packet from tx_list.
 *
 * Save current dma index into map_start
 *
 * Iterate over list of packets  in txlist{
 *	for each buffer p in packet  {
 *		map and save buffer dma index (last_dma_index)
 *		program DMA information for the buffer p
 *		increment dma index (di->txout)
 *		get next buffer in packet
 *	}
 *	Note:Last dma index stored in first buffer of p0, to prevent iterating down buffer list.
 *	Set lb->dma_index of p0 to last_dma_index
 *	get next packet in chain
 * }
 *
 * append txlist to pending dma chain.
 * set di->list_tail pointer to last processed packet
 *
 * save dma index of last buffer map_end
 *
 * map_start and map_end is optionally used when bulk descriptor mapping is needed.
 *
 * Map descriptors if needed
 *
 * Commit DMA if needed.
 */
static int BCMFASTPATH
_dma_bulk_tx(dma_info_t *di, void *tx_list, bool do_commit)
{
	uint16 start;
	uint16 last_dma_index;
	void *current_pkt, *previous_pkt;
	int rc = BCME_OK;

#ifdef BULK_PKTLIST_DEBUG
	volatile uint npkt = 0;
#endif
	DMA_TRACE(("%s: dma_bulk_tx\n", di->name));

	if (!DMA_BULK_PATH(di)) {
		return _dma_txfast(di, tx_list, do_commit);
	}

	/* get first packet of the tx packet list */
	current_pkt = tx_list;
	previous_pkt = NULL;
	start = di->txout;

	while (current_pkt) {
#ifdef BULK_PKTLIST_DEBUG
		di->dma_pkt_list.npkt++;
		npkt++;
#endif
		rc = _dma_txfast(di, current_pkt, FALSE);
		if (rc != BCME_OK) {
			goto dma_txerr;
		}
		last_dma_index = PREVTXD(di->txout);

#ifdef BULK_PKTLIST_DEBUG
		DMA_TRACE(("dma64_txbulk:di:0x%p npkt:%d txin:%d txout:(%d->%d) "
			"index:%d p0:0x%p p1:0x%p\n",
			di, npkt, di->txin, map_start, di->txout,
			last_dma_index, p0, PKTLINK(p0)));
#endif

		DMA_SET_INDEX(DMA_OSH(di), current_pkt, last_dma_index);
		previous_pkt = current_pkt;
		/* Packets are nodes in a linked list, get the next node */
		current_pkt = DMA_GET_NEXTPKT(current_pkt);
	}

	/* Do bulk map here using map-start and map_end as limits */
	BULK_DMA_MAP(DMA_OSH(di), di, start, last_dma_index);

	/* Append list of new packets to the pending DMA list */
	if (DMA_GET_LISTHEAD(di)) {
		DMA_APPEND_LIST(DMA_GET_LISTTAIL(di), tx_list);
	} else {
		DMA_SET_LISTHEAD(di, tx_list);
	}

	DMA_SET_LISTTAIL(di, previous_pkt);

	if (do_commit) {
		dma64_txcommit_local(di, di->txout, FALSE);
	}
	return (0);

dma_txerr:
	DMA_ERROR(("%s: dma64_txbulk: dma_error !!!\n", di->name));
	return (rc);
}
#endif /* BULK_PKTLIST */

int
dma_txfast(hnddma_t *dmah, void *p0, bool commit)
{
#ifdef BULK_PKTLIST
	return _dma_bulk_tx(DI_INFO(dmah), p0, commit);
#else
	return _dma_txfast(DI_INFO(dmah), p0, commit);
#endif
}

/** get the address of the var in order to change later */
uintptr
dma_getvar(hnddma_t *dmah, const char *name)
{
	dma_info_t *di = DI_INFO(dmah);

	if (!strcmp(name, "&txavail"))
		return ((uintptr) &(di->hnddma.txavail));
	else if (!strcmp(name, "&rxavail"))
		return ((uintptr) &(di->rxavail));
	else {
		ASSERT(0);
	}
	return (0);
}

/**
 * Helper routine to do commit only operation on descriptors
 * Externally txcommit visible call
 */
void
dma_txcommit(hnddma_t *dmah)
{
	dma_info_t *di = DI_INFO(dmah);

	dma64_txcommit_local(di, di->txout, FALSE);
}

void
dma_txcommit_ext(hnddma_t *dmah, bool aqm_fifo)
{
	dma_info_t *di = DI_INFO(dmah);

	dma64_txcommit_local(di, di->txout, aqm_fifo);
}

#if defined(HWSPC_SOUP_BUILD)
/* Give a LD offset, covert the LD offet to index and commit LD */
void
dma_txcommit_usr_bytes(hnddma_t *dmah, uint16 bytes, bool aqm_fifo)
{
	dma_info_t *di = DI_INFO(dmah);
	uint16 txout;

	ASSERT(di->hnddma.dmactrlflags & DMA_CTRL_DESC_BASE_IDX_UPD);

	// b12: HWSPC_DMA_DESC_AQM_FIFO_IDX_WRAP_IND
	if (aqm_fifo && ((bytes & HWSPC_DMA_DESC_AQM_FIFO_IDX_WRAP_IND) != 0)) {
		di->desc_wrap_ind++;
		bytes &= ~HWSPC_DMA_DESC_AQM_FIFO_IDX_WRAP_IND;
	}

	txout = (uint16)((bytes & D64_XS0_CD_MASK) -
		(B2I(di->xmtptrbase, di->dd64_size) & D64_XS0_CD_MASK));

	dma64_txcommit_local(di, txout, aqm_fifo);
}
#endif /* HWSPC_SOUP_BUILD */

static void BCMFASTPATH
dma64_dd_upd_64_from_struct(dma_info_t *di, dma64dd_t *ddring, dma64dd_t *dd, uint outidx)
{
	/* bit 63 is arleady set for host addresses by the caller */
	if (DMA_AQM_DESC_SHORT(di)) {
		dma64dd_short_t *ddring_short = (dma64dd_short_t *)ddring;
		W_SM(&ddring_short[outidx].ctrl1, BUS_SWAP32(dd->ctrl1));
		W_SM(&ddring_short[outidx].ctrl2, BUS_SWAP32(dd->ctrl2));
		if ((di->hnddma.dmactrlflags & DMA_CTRL_PEN) &&
			DMA64_DD_SHORT_PARITY(&ddring_short[outidx])) {
			W_SM(&ddring_short[outidx].ctrl2, BUS_SWAP32(dd->ctrl2 | D64_CTRL2_PARITY));
		}
#if (defined(__ARM_ARCH_7A__) && defined(CA7)) || (defined(__ARM_ARCH_8A__) && \
	defined(CA53))
		/* memory barrier before posting the descriptor */
		DMB();
#endif
#if !defined(OSL_CACHE_COHERENT)
#if (defined(BCM_ROUTER) && !defined(BULK_DESCR_FLUSH))
		DMA_MAP(DMA_OSH(di),
			(void *)(((unsigned long)(&ddring_short[outidx])) & ~0x1f),
			32, DMA_TX, NULL, NULL);
#endif
#endif /* ! OSL_CACHE_COHERENT */
	} else {
		W_SM(&ddring[outidx].addrlow,
			BUS_SWAP32(OSL_SLICE1_V2A(DMA_OSH(di), dd->addrhigh, dd->addrlow)));
		W_SM(&ddring[outidx].addrhigh, BUS_SWAP32(dd->addrhigh));
		W_SM(&ddring[outidx].ctrl1, BUS_SWAP32(dd->ctrl1));
		W_SM(&ddring[outidx].ctrl2, BUS_SWAP32(dd->ctrl2));
		if ((di->hnddma.dmactrlflags & DMA_CTRL_PEN) &&
			DMA64_DD_PARITY(&ddring[outidx])) {
			W_SM(&ddring[outidx].ctrl2, BUS_SWAP32(dd->ctrl2 | D64_CTRL2_PARITY));
		}
#if (defined(__ARM_ARCH_7A__) && defined(CA7)) || (defined(__ARM_ARCH_8A__) && \
	defined(CA53))
		/* memory barrier before posting the descriptor */
		DMB();
#endif
#if !defined(OSL_CACHE_COHERENT)
#if (defined(BCM_ROUTER) && !defined(BULK_DESCR_FLUSH))
		DMA_MAP(DMA_OSH(di),
			(void *)(((unsigned long)(&ddring[outidx])) & ~0x1f), 32, DMA_TX,
			NULL, NULL);
#endif
#endif /* ! OSL_CACHE_COHERENT */
	}
}

/* Routine to post a descriptor. It requires the caller to send in partially formatted
 * information for the descriptor.
 */
int
dma_txdesc(hnddma_t *dmah, dma64dd_t *dd, bool commit)
{
	uint16 txout;
	dma_info_t *di = DI_INFO(dmah);

	DMA_TRACE(("%s: dma_txdesc\n", di->name));
	txout = di->txout;

	/* return nonzero if out of tx descriptors */
	if (NEXTTXD(txout) == di->txin) {
		goto outoftxd;
	}

	/* fill in remaining bits in ctrl1 */
	if (di->burstsize_ctrl)
		dd->ctrl1 |= D64_CTRL1_NOTPCIE;

	/* dongle aqm desc need to have CO as the SOFD buffer comes from local
	 * memory.
	 */
	if (DMA_TRANSCOHERENT(di))
		dd->ctrl1 |= D64_CTRL1_COHERENT;
	if (txout == (di->ntxd - 1)) {
		dd->ctrl1 |= D64_CTRL1_EOT;
		if (DMA_PUQ_QREMAP(di)) {
			di->desc_wrap_ind++;
		}
	}

	DMA_TRACE(("%s: dma_txdesc Descriptor index = %d, dd->ctrl1 = 0x%x, dd->ctrl2 = 0x%x,"
		"dd->addrlow = 0x%x, dd->addrhigh = 0x%x\n", di->name, txout, dd->ctrl1,
		dd->ctrl2, dd->addrlow, dd->addrhigh));

	/* load the descriptor */
	dma64_dd_upd_64_from_struct(di, di->txd64, dd, txout);

	txout = NEXTTXD(txout);

#if !defined(OSL_CACHE_COHERENT)
#if defined(BULK_DESCR_FLUSH)
	if (!DMA_BULK_DESCR_TX_IS_VALID(di)) {
		DMA_MAP(DMA_OSH(di),
			DMA_AQM_DESC_SHORT(di) ? dma64_txd64_short(di, di->txout) :
			dma64_txd64(di, di->txout), DMA64_FLUSH_LEN(di, 1), DMA_TX, NULL, NULL);
	}
#endif /* BULK_DESCR_FLUSH */
#endif /* ! OSL_CACHE_COHERENT */

	/* bump the descriptor index */
	di->txout = txout;

	/* If commit is set, write the DMA register to inform the DMA of the new descriptor */
	if (commit) {
		dma64_txcommit_local(di, di->txout, TRUE);
	}

	di->hnddma.txavail = di->ntxd - NTXDACTIVE(di->txin, di->txout) - 1;

	return (0);

outoftxd:
	DMA_ERROR(("%s: dma_txdesc: out of txds !!!\n", di->name));
	di->hnddma.txavail = 0;
	DMA_TXNOBUF(di)++;
	return (-1);
}

/**
 * Reclaim next completed txd (txds if using chained buffers) in the range
 * specified and return associated packet.
 * If range is HNDDMA_RANGE_TRANSMITTED, reclaim descriptors that have be
 * transmitted as noted by the hardware "CurrDescr" pointer.
 * If range is HNDDMA_RANGE_TRANSFERED, reclaim descriptors that have be
 * transfered by the DMA as noted by the hardware "ActiveDescr" pointer.
 * If range is HNDDMA_RANGE_ALL, reclaim all txd(s) posted to the ring and
 * return associated packet regardless of the value of hardware pointers.
 */

#ifdef BULK_PKTLIST
/*
 * General description
 * ===================
 * Bulk TX completion of the DMA linked list is determined by the number of packets to consume
 * This is specified by the caller via ncons
 * A packet consists of several data buffers, the start index is the current di->txout
 * and the end index is embedded in the lbuf of the first packet (for FD mode) or
 * sk_buff (for NIC Mode).
 * This routine extracts a sublist of ncons packets, removes this from the internal DMA list
 * and returns this to the caller, with an  optional pointer to the last packet in this sublist.
 *
 * dma_getnexttxp() is a subset of this with ncons=1
 *
 * Detail description
 * ==================
 * Routine accepts:
 *	data fifo (di)
 *	packet pointers to list head (list_head) and list tail (list_tail)
 *	max number of packets to consume (ncons)
 *	Actual implementation below calculated the DMA index range, this is not mentioned to
 *	simplify the description.
 *
 *  List of packets are a 2 way linked list.
 *   Pkt heads joined via  PKTLINK(). NULL terminates pkt list
 *   Pkt buffers joined via PKTNEXT(). NULL terminated buffer list
 *
 * Extract dma ring index, to be used for later bulk unmapping of descriptors.
 *
 * Set *list_head to point to this packet.
 * di->list_head is the internal pending list of packets.
 *
 * while (npkts < ncons) {
 *	 save current di->list_head into previous_p pointer
 *	 set di->list head to the next packet in chain
 *	 if di->list_head is NULL, all packets have been consumed
 *	 if the packets consumed is less than ncons, return error to caller
 * }
 *
 *
 * set *list_tail to previous_p
 *
 * Extract dma index of last buffer from previous_p.
 * Last dma index stored in first buffer of prev_p, to prevent iterating down buffer list.
 *
 * Perform bulk DMA unmap of descriptors if required.
 *
 * set di->txin = NEXTTXD(unmap_end)
 *
 * Return list head and list end pointers to caller
 *
 * return rc code.
 *
 * Note: In the case of error, return list of packets up to the point of error,
 * caller can decide on course of action.
 */

int BCMFASTPATH
dma_bulk_txcomplete(hnddma_t *dmah, uint16 ncons, uint16 *nproc,
		void **list_head, void **list_tail, txd_range_t range)
{
	dma_info_t *di = DI_INFO(dmah);
	int_lock_state_t lock_state;
	void *current_pkt;
	uint16 start, end;
	uint16 active_desc;
	uint16 npkt;

	DMA_TRACE(("%s: dma_bulk_txcomplete\n", di->name));

	if (di->ntxd == 0) {
		return (BCME_NOMEM);
	}

	if (ncons == 0) {
		return (BCME_BADARG);
	}

	current_pkt = NULL;

	start = di->txin;
	if (range == HNDDMA_RANGE_ALL)
	{
		end = di->txout;
	} else {
		if (di->txin == di->xs0cd) {
#ifdef BCM_HWALITE
			if (mlc_hwalite_is_enable(DMA_MLC_DEV(di))) {
				uint16 cd = mlc_hwalite_txfifo_cd(DMA_MLC_DEV(di),
					di->fifo, di->is_aqm, mlo_unit(DMA_MLC_DEV(di)));
				end = (uint16)((cd & D64_XS0_CD_MASK) -
					(B2I(di->xmtptrbase, di->dd64_size) & D64_XS0_CD_MASK));
			} else
#endif /* BCM_HWALITE */
			{
				/* Configure IndQSel to select channel */
				DMA_PUQCD_WAR_GET_SEM(di->dmacommon, &lock_state);
				dma_set_indqsel(dmah, FALSE);
				end = DMA64_TX_CD(di);
				DMA_PUQCD_WAR_REL_SEM(di->dmacommon, &lock_state);
			}
			di->xs0cd = end;
		} else {
			end = di->xs0cd;
		}

		if (range == HNDDMA_RANGE_TRANSFERED) {
			/* Configure IndQSel to select channel */
			DMA_PUQCD_WAR_GET_SEM(di->dmacommon, &lock_state);
			dma_set_indqsel(dmah, FALSE);
			active_desc = DMA64_TX_AD(di);
			DMA_PUQCD_WAR_REL_SEM(di->dmacommon, &lock_state);
			if (end != active_desc) {
				end = PREVTXD(active_desc);
			}
		}
	}

	if ((start == 0) && (end > di->txout))  {
		return BCME_RANGE;
	}

	if (start == end) {
		return BCME_RANGE;
	}

	*list_head = DMA_GET_LISTHEAD(di);
	ASSERT(*list_head);
	start = di->txin;
	end = di->txin;

	npkt = 0;
	/* Consume ncons packets from list */
	while (npkt != ncons) {
		current_pkt = DMA_GET_LISTHEAD(di);
		if (current_pkt) {
			/* Set list head to the next packet in the list */
			DMA_SET_LISTHEAD(di, DMA_GET_NEXTPKT(current_pkt));

			/* Required cleanup to lbuf dma_index field to
			 * avoid problems in pkt free and shared pool routines
			 * Save the next TXD in "end"
			 * and zero out the field in the lbuf
			 */
			end = DMA_GET_INDEX(DMA_OSH(di), current_pkt);
#ifdef BULK_PKTLIST_DEBUG
			ASSERT(current_pkt == di->txp[end]);
#endif
			/* lbuf/sk_buff field used for dma index has to be zeroed out
			 * before sending packet back to WLAN layer to
			 * prevent unexpected crashes.
			 */
			DMA_SET_INDEX(DMA_OSH(di), current_pkt, 0);
			npkt++;
		} else {
			/* npkt!=ncons and list head is NULL.
			 * Ran out of packets before consuming ncons pkts
			 * This is a hard error, return to caller.
			 */
			return BCME_BADARG;
		}
	}

	/* At the exit of the processing loop "end"
	 * points to the last buffer in the packet
	 * this is used for any subsequent unmap calls
	 */
	end = NEXTTXD(end);

	BULK_DMA_UNMAP(DMA_OSH(di), di, start, end);

	di->txin = end;

	{
		uint16 i;
		for (i = start; i != end; i = NEXTTXD(i))
		{
#ifdef BULK_PKTLIST_DEBUG
			di->txp[i] = NULL;
#endif
#ifdef DESCR_DEADBEEF
			W_SM(&di->txd64[i].addrlow, 0xdeadbeef);
			W_SM(&di->txd64[i].addrhigh, 0xdeadbeef);
#endif
		}
#ifdef BULK_PKTLIST_DEBUG
		ASSERT(di->dma_pkt_list.npkt >= ncons);

		di->dma_pkt_list.npkt -= ncons;
		di->dma_pkt_list.last_txin = di->txin;
		di->dma_pkt_list.last_pkt = current_pkt;
#endif
	}

	/* Zero the link of the last packet in the chain */
	PKTSETLINK(current_pkt, NULL);

	if (list_tail) {
		*list_tail = current_pkt;
	}

	if (nproc) {
		*nproc = npkt;
	}

	/* tx flow control */
	di->hnddma.txavail = di->ntxd - NTXDACTIVE(di->txin, di->txout) - 1;

	return BCME_OK;
} /* dma_bulk_txcomplete */

#endif /* BULK_PKTLIST */

static void * BCMFASTPATH
_dma_getnexttxp(dma_info_t *di, txd_range_t range)
{
	int_lock_state_t lock_state;
	uint16 start, end, i;
	uint16 active_desc;
	void *txp;

	DMA_TRACE(("%s: dma_getnexttxp %s\n", di->name,
			(range == HNDDMA_RANGE_ALL) ? "all" :
			((range == HNDDMA_RANGE_TRANSMITTED) ? "transmitted" : "transfered")));

	if (di->ntxd == 0)
		return (NULL);

	txp = NULL;

	start = di->txin;
	if (range == HNDDMA_RANGE_ALL) {
		end = di->txout;
	} else {
		if (di->txin == di->xs0cd) {
#ifdef BCM_HWALITE
			if (mlc_hwalite_is_enable(DMA_MLC_DEV(di))) {
				uint16 cd = mlc_hwalite_txfifo_cd(DMA_MLC_DEV(di),
					di->fifo, di->is_aqm, mlo_unit(DMA_MLC_DEV(di)));
				end = (uint16)((cd & D64_XS0_CD_MASK) -
					(B2I(di->xmtptrbase, di->dd64_size) & D64_XS0_CD_MASK));
			} else
#endif /* BCM_HWALITE */
			{
				/* Configure IndQSel to select channel */
				DMA_PUQCD_WAR_GET_SEM(di->dmacommon, &lock_state);
				dma_set_indqsel((hnddma_t *)di, FALSE);
				end = DMA64_TX_CD(di);
				DMA_PUQCD_WAR_REL_SEM(di->dmacommon, &lock_state);
			}
			di->xs0cd = end;
		} else {
			end = di->xs0cd;
		}

		if (range == HNDDMA_RANGE_TRANSFERED) {
			/* Configure IndQSel to select channel */
			DMA_PUQCD_WAR_GET_SEM(di->dmacommon, &lock_state);
			dma_set_indqsel((hnddma_t *)di, FALSE);
			active_desc = DMA64_TX_AD(di);
			DMA_PUQCD_WAR_REL_SEM(di->dmacommon, &lock_state);
			if (end != active_desc) {
				end = PREVTXD(active_desc);
			}
		}
	}

	if ((start == 0) && (end > di->txout))
		goto bogus;

	for (i = start; i != end && !txp; i = NEXTTXD(i)) {
		/* dma 64-bit */
		hnddma_seg_map_t *map = NULL;
		uint j, nsegs;

#if !(defined(STB) || defined(BCM_ROUTER))
		dmaaddr_t pa;
		uint size;
		PHYSADDRLOSET(pa, (BUS_SWAP32(R_SM(&di->txd64[i].addrlow)) -
				di->dataoffsetlow));
		PHYSADDRHISET(pa, (BUS_SWAP32(R_SM(&di->txd64[i].addrhigh)) -
				di->dataoffsethigh));
#endif /* !(defined(STB) || defined(BCM_ROUTER)) */

		if (DMASGLIST_ENAB) {
			map = &di->txp_dmah[i];
#if !(defined(STB) || defined(BCM_ROUTER))
			size = map->origsize;
#endif
			nsegs = map->nsegs;
			if (nsegs > (uint)NTXDACTIVE(i, end)) {
				di->xs0cd = i;
				break;
			}
		} else {
#if !(defined(STB) || defined(BCM_ROUTER))
			size = (BUS_SWAP32(R_SM(&di->txd64[i].ctrl2)) & D64_CTRL2_BC_MASK);
#endif
			nsegs = 1;
		}

		for (j = nsegs; j > 0; j--) {
#if defined(DESCR_DEADBEEF)
			W_SM(&di->txd64[i].addrlow, 0xdeadbeef);
			W_SM(&di->txd64[i].addrhigh, 0xdeadbeef);
#endif

#ifdef BULK_PKTLIST_DEBUG
			txp = di->txp[i];
			di->txp[i] = NULL;
#else
			if (!DMA_BULK_PATH(di)) {
				txp = di->txp[i];
				di->txp[i] = NULL;
			}
#endif
			if (j > 1) {
				i = NEXTTXD(i);
			}
		}
#if !defined(OSL_CACHE_COHERENT)
#if !(defined(STB) || defined(BCM_ROUTER))
			DMA_UNMAP(DMA_OSH(di), pa, size, DMA_TX, txp, map);
#endif
#endif /* ! OSL_CACHE_COHERENT */
	}

	di->txin = i;

	/* tx flow control */
	di->hnddma.txavail = di->ntxd - NTXDACTIVE(di->txin, di->txout) - 1;

	return (txp);

bogus:
	DMA_NONE(("dma_getnexttxp: bogus curr: start %d end %d txout %d range %d\n",
			start, end, di->txout, range));
	return (NULL);
}

void * BCMFASTPATH
dma_getnexttxp(hnddma_t *dmah, txd_range_t range)
{
#ifdef BULK_PKTLIST
	if (DMA_BULK_PATH(DI_INFO(dmah))) {
		void *txp = NULL;

		dma_bulk_txcomplete(dmah, 1, NULL, &txp, NULL, range);
		return txp;
	} else
#endif

	return (_dma_getnexttxp(DI_INFO(dmah), range));

}

/* Function to reclaim the next completed descriptors for DESCRIPTOR only DMA */
int
dma_getnexttxdd(hnddma_t *dmah, txd_range_t range, uint32 *flags)
{
	dma_info_t *di = DI_INFO(dmah);
	int_lock_state_t lock_state;
	uint16 end = 0;
	uint16 prev_txin = di->txin;

	DMA_TRACE(("  %s: dma_getnexttxdd %s\n", di->name,
	           (range == HNDDMA_RANGE_ALL) ? "all" :
	           ((range == HNDDMA_RANGE_TRANSMITTED) ? "transmitted" : "transfered")));

	/* The check below can be removed when/if new chips implement a DMA that does support
	 * use of the AD for Descriptor only DMAs, and that implementation to support the AD
	 * checking needs to be added below where the range is being set.
	 */
	if (range == HNDDMA_RANGE_TRANSFERED) {
		DMA_ERROR(("%s: dma_getnexttxdd: HNDDMA_RANGE_TRANSFERED is not valid range\n",
			di->name));
		ASSERT(range != HNDDMA_RANGE_TRANSFERED);
		return BCME_RANGE;
	}

	if (di->ntxd == 0) {
		DMA_ERROR(("%s: dma_getnexttxdd ntxd=0\n", di->name));
		return BCME_ERROR;
	}

	if (range == HNDDMA_RANGE_ALL)
		end = di->txout;
	else {
		if (di->txin == di->xs0cd) {
#ifdef BCM_HWALITE
			if (mlc_hwalite_is_enable(DMA_MLC_DEV(di)) &&
#if defined(CMWIFI)
			    (di->fifo != 0) &&
#endif /* CMWIFI */
#ifdef WL_HWSPC
			    !(di->dmacommon->flags & BCM_DMA_HWSPC_TX_CD_WAR) &&
#endif /* WL_HWSPC */
				TRUE) {
				uint16 cd = mlc_hwalite_txfifo_cd(DMA_MLC_DEV(di),
					di->fifo, di->is_aqm, mlo_unit(DMA_MLC_DEV(di)));
				end = (uint16)((cd & D64_XS0_CD_MASK) -
					(B2I(di->xmtptrbase, di->dd64_size) & D64_XS0_CD_MASK));
			} else
#endif /* BCM_HWALITE */
			{
				/* Configure IndQSel to select channel */
				DMA_PUQCD_WAR_GET_SEM(di->dmacommon, &lock_state);
				dma_set_indqsel(dmah, FALSE);
				end = DMA64_TX_CD(di);
				DMA_PUQCD_WAR_REL_SEM(di->dmacommon, &lock_state);
			}
			di->xs0cd = end;
		} else
			end = di->xs0cd;
	}

	if (prev_txin == end)
		return BCME_NOTFOUND;

	di->txin = NEXTTXD(prev_txin);
	di->hnddma.txavail = di->ntxd - NTXDACTIVE(di->txin, di->txout) - 1;

	DMA_TRACE(("%s: dma_getnexttxdd pre-txin=%d post-txin =%d, txavail = %d\n",
		di->name, prev_txin, di->txin, di->hnddma.txavail));
	return BCME_OK;
}

/* Function to get the next descriptor index to post */
uint16
dma_get_next_txd_idx(hnddma_t *di, bool txout)
{
	if (txout)
		return (DI_INFO(di))->txout;
	else
		return (DI_INFO(di))->txin;
}

/* Function to get the number of descriptors between start and txout/txin */
uint16
dma_get_txd_count(hnddma_t *dmah, uint16 start, bool txout)
{
	dma_info_t *di = DI_INFO(dmah);

	if (txout)
		return (NTXDACTIVE(start, di->txout));
	else
		return (NTXDACTIVE(start, di->txin));
}

/* Function to return the address of the descriptor with the given index */
uintptr
dma_get_txd_addr(hnddma_t *di, uint16 idx)
{
	dma_info_t *ddi = DI_INFO(di);

	if (ddi->hnddma.dmactrlflags & DMA_CTRL_DESC_BASE_IDX_UPD)
		return (uintptr)(B2I(PHYSADDRLO(ddi->txdpa), ddi->dd64_size) + idx);
	else
		return ((uintptr)(((dma64dd_t *)((uintptr)PHYSADDRLO(ddi->txdpa))) + idx));
}

/* Function to get the memory address of the buffer pointed to by the
 * descriptor #idx
 */
void
dma_get_txd_memaddr(hnddma_t *dmah, uint32 *addrlo, uint32 *addrhi, uint idx)
{
	dma_info_t *di = DI_INFO(dmah);
	/* get the memory address of the data buffer pointed by descriptor */
	*addrhi = BUS_SWAP32(R_SM(&di->txd64[idx].addrhigh));
	*addrlo = OSL_SLICE1_A2V(DMA_OSH(di),
		*addrhi, BUS_SWAP32(R_SM(&di->txd64[idx].addrlow)));
}

#ifdef BCMLFRAG
/*
 * Sequentially program the pktdata(lfrag) - from TCM, followed by the
 * individual fragments from the HOST.
 */
static int BCMFASTPATH
dma64_txfast_lfrag(dma_info_t *di, void *p0, bool commit)
{
	void *p, *next;
	uchar *data;
	uint len;
	uint16 txout;
	uint32 flags = 0;
	dmaaddr_t pa;
	dma64addr_t pa64 = { .low_addr = 0, .high_addr = 0 };
	uint8 i = 0, j = 0;

	txout = di->txout;

	/*
	 * Lfrag - Program the descriptor for Lfrag data first before
	 * considering the individual fragments
	 */
	for (p = p0; p; p = next) {
		uint ftot = 0;
		uint nsegs = 1;

		next = PKTNEXT(DMA_OSH(di), p);
		data = PKTDATA(DMA_OSH(di), p);
		len  = PKTLEN(DMA_OSH(di), p);

		if (PKTISFRAG(DMA_OSH(di), p)) {
			ftot = PKTFRAGTOTNUM(DMA_OSH(di), p);
		}

		if (len == 0) {
			/* Should not happen ideally unless this is a chained lfrag */
			goto program_frags;
		}
#if defined(OSL_CACHE_COHERENT)
		OSL_VIRT_TO_PHYSADDR(DMA_OSH(di), data, pa);
#else
		pa = DMA_MAP(DMA_OSH(di), data, len, DMA_TX, p, &di->txp_dmah[txout]);
#endif /* ! OSL_CACHE_COHERENT */
		{
			if ((nsegs+ftot) > (uint)(di->ntxd - NTXDACTIVE(di->txin, di->txout) - 1))
				goto outoftxd;
		}

		for (j = 1; j <= nsegs; j++) {
			flags = 0;
			if ((p == p0) && (j == 1))
				flags |= D64_CTRL1_SOF;
			if (txout == (di->ntxd - 1))
				flags |= D64_CTRL1_EOT;
			if (di->burstsize_ctrl)
				flags |= D64_CTRL1_NOTPCIE;

			if ((j == nsegs) && (ftot == 0) && (next == NULL))
				flags |= (D64_CTRL1_IOC | D64_CTRL1_EOF);

			dma64_dd_upd(di, di->txd64, pa, txout,
				&flags, len);
#ifdef BULK_PKTLIST_DEBUG
			ASSERT(di->txp[txout] == NULL);
#else
			if (!DMA_BULK_PATH(di)) {
				ASSERT(di->txp[txout] == NULL);
			}
#endif
			txout = NEXTTXD(txout);
		}

program_frags:
		/*
		 * Now, walk the chain of fragments in this lfrag allocating
		 * and initializing transmit descriptor entries.
		 */
		for (i = LB_FRAG1, j = 1; j <= ftot; i++, j++) {
			flags = 0;
			if (PKTFRAGISCHAINED(DMA_OSH(di), i)) {
				 i = LB_FRAG1;
				 p = PKTNEXT(DMA_OSH(di), p);
				 ASSERT(p != NULL);
				 next = PKTNEXT(DMA_OSH(di), p);
			}

			len = PKTFRAGLEN(DMA_OSH(di), p, i);

			pa64.loaddr = PKTFRAGDATA_LO(DMA_OSH(di), p, i);
			pa64.hiaddr = PKTFRAGDATA_HI(DMA_OSH(di), p, i);

			if ((j == ftot) && (next == NULL))
				flags |= (D64_CTRL1_IOC | D64_CTRL1_EOF);
			if (txout == (di->ntxd - 1))
				flags |= D64_CTRL1_EOT;

			/* War to handle 64 bit dma address for now */
			dma64_dd_upd_64_from_params(di, di->txd64, pa64, txout, &flags, len);

#ifdef BULK_PKTLIST_DEBUG
			ASSERT(di->txp[txout] == NULL);
#else
			if (!DMA_BULK_PATH(di)) {
				ASSERT(di->txp[txout] == NULL);
			}
#endif
			txout = NEXTTXD(txout);
		}
	}

#ifdef BULK_PKTLIST_DEBUG
	di->txp[PREVTXD(txout)] = p0;
#else
	if (!DMA_BULK_PATH(di)) {
		/* save the packet */
		di->txp[PREVTXD(txout)] = p0;
	}
#endif

	/* bump the tx descriptor index */
	di->txout = txout;

	/* kick the chip */
	if (commit) {
		dma64_txcommit_local(di, di->txout, FALSE);
	}

	/* tx flow control */
	di->hnddma.txavail = di->ntxd - NTXDACTIVE(di->txin, di->txout) - 1;

	return (0);

outoftxd:
	DMA_ERROR(("%s: %s: out of txds !!!\n", di->name, __FUNCTION__));
	di->hnddma.txavail = 0;
	DMA_TXNOBUF(di)++;
	return (-1);
}
#endif /* BCMLFRAG */

int
dma_peeknexttxdd(hnddma_t *dmah, txd_range_t range)
{
	dma_info_t *di = DI_INFO(dmah);
	int_lock_state_t lock_state;
	uint16 end = 0;

	if (range == HNDDMA_RANGE_TRANSFERED) {
		DMA_ERROR(("%s: dma_peeknexttxdd: not valid range\n",
			di->name));
		ASSERT(range != HNDDMA_RANGE_TRANSFERED);
		return BCME_RANGE;
	}

	if (di->ntxd == 0) {
		DMA_ERROR(("%s: dma_peeknexttxdd ntxd=0\n", di->name));
		return BCME_ERROR;
	}

	if (range == HNDDMA_RANGE_ALL) {
		end = di->txout;
	} else {
		if (di->txin == di->xs0cd) {
#ifdef BCM_HWALITE
			if (mlc_hwalite_is_enable(DMA_MLC_DEV(di))) {
				uint16 cd = mlc_hwalite_txfifo_cd(DMA_MLC_DEV(di),
					di->fifo, di->is_aqm, mlo_unit(DMA_MLC_DEV(di)));
				end = (uint16)((cd & D64_XS0_CD_MASK) -
					(B2I(di->xmtptrbase, di->dd64_size) & D64_XS0_CD_MASK));
			} else
#endif /* BCM_HWALITE */
			{
				/* Configure IndQSel to select channel */
				DMA_PUQCD_WAR_GET_SEM(di->dmacommon, &lock_state);
				dma_set_indqsel(dmah, FALSE);
				end = DMA64_TX_CD(di);
				DMA_PUQCD_WAR_REL_SEM(di->dmacommon, &lock_state);
			}
			di->xs0cd = end;
		} else {
			end = di->xs0cd;
		}
	}

	if (di->txin == end)
		return BCME_NOTFOUND;

	return BCME_OK;
}

/** like getnexttxp but no reclaim */
void *
dma_peeknexttxp(hnddma_t *dmah, txd_range_t range)
{
	dma_info_t *di = DI_INFO(dmah);
	int_lock_state_t lock_state;
	uint16 end;

	if (di->ntxd == 0)
		return (NULL);

	if (range == HNDDMA_RANGE_ALL) {
		end = di->txout;
	} else {
		if (di->txin == di->xs0cd) {
#ifdef BCM_HWALITE
			if (mlc_hwalite_is_enable(DMA_MLC_DEV(di))) {
				uint16 cd = mlc_hwalite_txfifo_cd(DMA_MLC_DEV(di),
					di->fifo, di->is_aqm, mlo_unit(DMA_MLC_DEV(di)));
				end = (uint16)((cd & D64_XS0_CD_MASK) -
					(B2I(di->xmtptrbase, di->dd64_size) & D64_XS0_CD_MASK));
			} else
#endif /* BCM_HWALITE */
			{
				/* Configure IndQSel to select channel */
				DMA_PUQCD_WAR_GET_SEM(di->dmacommon, &lock_state);
				dma_set_indqsel(dmah, FALSE);
				end = DMA64_TX_CD(di);
				DMA_PUQCD_WAR_REL_SEM(di->dmacommon, &lock_state);
			}
			di->xs0cd = end;
		} else {
			end = di->xs0cd;
		}
	}

#ifdef BULK_PKTLIST
	if (DMA_BULK_PATH(di)) {
		return (di->dma_pkt_list.head_pkt);
	} else
#endif /* BULK_PKTLIST */
	{
		uint16 i;
		for (i = di->txin; i != end; i = NEXTTXD(i)) {
			if (di->txp[i]) {
				return (di->txp[i]);
			}
		}
	}

	return (NULL);
}
