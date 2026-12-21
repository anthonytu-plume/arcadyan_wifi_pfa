/*
 * PCIEDEV rx path handling and operations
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
 * $Id:$
 */

#include <typedefs.h>
#include <osl.h>
#include <hnd_cplt.h>
#include <d11_cfg.h>
#include <pciedev_dmaindices.h>
#include <pciedev_priv.h>
#include <pciedev_ctrlflow.h>
#include <pciedev_txflow.h>
#include <pciedev.h>
#include <pciedev_dbg.h>
#include <pciedev_pcap.h>
#include <bcm_buzzz.h>
#include <hwa_lib.h>

static dma64addr_t pciedev_get_haddr_from_lfrag(struct dngl_bus *pciedev, void *p, uint32 *bufid,
	uint16 *dataoffset);

/**
 * Called when host needs to be notified of received payload available in host memory. Because of
 * AMPDU reordering, the sequence in which rxcpl messages are send to the host is important.
 */
void
pciedev_queue_rxcomplete_local(struct dngl_bus *pciedev, rxcpl_info_t *rxcpl_info,
	msgring_t *ring)
{
	rxcpl_info_list_t * list = &pciedev->rxcpl_info_list;
	rxcpl_info_t *rxcpl_info_next;

	while (rxcpl_info != NULL) {

		if (RXCPL_INFO_FLAGS_IS_IN_TRANSIT(rxcpl_info)) {
			/* AMPDU release flushed out the RxCpl infos from the Reorder queue but
			 * the correponding packet (PktFetch or non-HW HDR conv) is waiting in
			 * pciedev->d2h_req_q so mark the list (With this RxCpl as head) as
			 * flush pending (FIRST_IN_FLUSHLIST).
			 * pciedev_process_d2h_rxpyld() after filling the host info will
			 * queue the pending RxCpl info to PCIDEV list
			 */
			RXCPL_INFO_FLAGS_SET_FIRST_IN_FLUSHLIST(rxcpl_info);
			ASSERT((list->tail == NULL) || (RXCPL_INFO_NEXT(list->tail) == NULL));

			/* Packets with RCH should not be hold in PCI bus layer */
			ASSERT(RXCPL_INFO_TYPE(rxcpl_info) != RXCPL_INFO_TYPE_RCH);
			rxcpl_info = NULL;
			break;
		}

		rxcpl_info_next = RXCPL_INFO_NEXT(rxcpl_info);
		RXCPL_INFO_SET_NEXT(rxcpl_info, NULL);

		if (RXCPL_INFO_FLAGS_IS_VALID(rxcpl_info)) {
			bcm_rxcpl_info_list_enqueue(list, rxcpl_info);
		} else {
			bcm_rxcpl_info_free(rxcpl_info);
		}

		rxcpl_info = rxcpl_info_next;
	}

	/* need to check if this need to be queued or not */
	pciedev_hwa_queue_rxcomplete_msgring(pciedev, ring);
} /* pciedev_queue_rxcomplete_local */

void
pciedev_hwa_queue_rxcomplete_msgring(struct dngl_bus *pciedev, msgring_t *ring)
{
	rxcpl_info_list_t * rxcpl_info_list;
	rxcpl_info_t * rxcpl_info;
	uint32	pktid;

	rxcpl_info_list = &pciedev->rxcpl_info_list;
	rxcpl_info = bcm_rxcpl_info_list_dequeue(rxcpl_info_list);
	BCM_REFERENCE(pktid);

#ifdef BCM_BUZZZ_LAT_CHAIN
	if (rxcpl_info != NULL) {
		ASSERT(RXCPL_INFO_TYPE(rxcpl_info) == RXCPL_INFO_TYPE_SDU);
		pktid = RXCPL_INFO_SDU_GET_HOST_PKTID(rxcpl_info);
		BUZZZ_KPI_LAT(KPI_PKTC_FWR2, 2, pktid, rxcpl_info_list->count);
	}
#endif /* BCM_BUZZZ_LAT_CHAIN */

	while (rxcpl_info != NULL) {

		if (hwa_rxcple_wi_add(hwa_dev, (void *)rxcpl_info)) {
			PCI_INFORM(("Queue_rxcomplete: alloc wi space failed for HWA2b RxCPLE\n"));
			bcm_rxcpl_info_list_enqueue_head(rxcpl_info_list, rxcpl_info);
			return;
		}

		ASSERT(RXCPL_INFO_TYPE(rxcpl_info) == RXCPL_INFO_TYPE_SDU);
		pktid = RXCPL_INFO_SDU_GET_HOST_PKTID(rxcpl_info);
		BCMPCIE_IPC_HPA_TEST(pciedev, pktid,
			BCMPCIE_IPC_PATH_RECEIVE, BCMPCIE_IPC_TRANS_RESPONSE);
		BUZZZ_KPI_PKT1(KPI_PKT_BUS_RXCMPL, 1, pktid);

#ifdef BCM_BUZZZ_LAT_PPKT
		BUZZZ_KPI_LAT(KPI_PKT_FWR2, 1, hton32(pktid));
#endif /* BCM_BUZZZ_LAT_PPKT */

		bcm_rxcpl_info_free(rxcpl_info);
		rxcpl_info = bcm_rxcpl_info_list_dequeue(rxcpl_info_list);

	} /* while loop */

#ifdef HWA_PKTPGR_RXCPLE_CWI_USE_PSPL
	hwa_rxcple_wi_add_from_host(hwa_dev);
#endif
}

/**
 * Called when data received on the wireless medium has completed DMA into host memory, so host
 * needs to be notified of that event by sending it an 'rx complete' message.
 */
int
pciedev_process_d2h_rxpyld(struct dngl_bus *pciedev, void *p)
{
	uint8 ifidx = 0;
	uint8 prio;
	uint16 pktlen_new;
	uint16 pktlen;
	uint32 bufid = 0;
	uint16 dataoffset = 0;
	dma64addr_t haddr = { .loaddr = 0, .hiaddr = 0 };
	uint16 len = 0;
	uint16 rxcpl_id;
	rxcpl_info_t *rxcpl_info = NULL;
#if defined(HNDRCH)
	haddr64_t rch_haddr64;
	uint8	rch_sdu_idx;
	bool	is_rch = FALSE;
#endif /* HNDRCH */
	bool	queue_rxcpl;
	bool	dot11 = TRUE;

#ifdef TEST_DROP_PCIEDEV_RX_FRAMES
	pciedev_test_drop_rxframe++;
	if (!PKTNEEDRXCPL(pciedev->osh, p)) {
		pciedev_test_drop_norxcpl++;
		if (pciedev_test_drop_norxcpl == pciedev_test_drop_norxcpl_max) {
			pciedev_test_drop_norxcpl = 0;
			pciedev_test_dropped_norxcpls++;
			PKTFREE(pciedev->osh, p, TRUE);
			return 0;
		}
	} else if (pciedev_test_drop_rxframe > pciedev_test_drop_rxframe_max) {
		pciedev_test_drop_rxframe = 0;
		pciedev_test_dropped_rxframes++;
		PKTFREE(pciedev->osh, p, TRUE);
		return 0;
	}
#endif /* TEST_DROP_PCIEDEV_RX_FRAMES */

	ifidx = PKTIFINDEX(pciedev->osh, p);
	prio = PKTPRIO(p);
	dot11 = (PKT80211(p)) ? 1 : 0;
	queue_rxcpl = PKTNEEDRXCPL(pciedev->osh, p);
	rxcpl_id = PKTRXCPLID(pciedev->osh, p);
	PKTCLRRXCPLID(pciedev->osh, p);

#if defined(HNDRCH)
	if (PKTISRCH(pciedev->osh, p)) {
		ASSERT(rxcpl_id == 0);
		ASSERT(PKTISRXFRAG(pciedev->osh, p));

		is_rch = TRUE;
#if defined(PAIRRXLFRAG)
		if (g_prx_en) {
			ASSERT(PKTFRAGTOTNUM(pciedev->osh, p) == 1);
			rch_sdu_idx = 0;
			HADDR64_HI_SET(rch_haddr64, PKTFRAGDATA_HI(pciedev->osh, p, LB_FRAG1));
			HADDR64_LO_SET(rch_haddr64, (PKTFRAGDATA_LO(pciedev->osh, p, LB_FRAG1) -
					bcmpcie_rxcple_get_rch_size()));
		} else
#endif /* PAIRRXLFRAG */
		{
			rch_sdu_idx = PKTRCHSDUIDX(pciedev->osh, p);
			HADDR64_SET(rch_haddr64, PKTRCHHOSTADDR64(pciedev->osh, p));
		}

		PKTCLRRCH(pciedev->osh, p);

	}
#endif /* HNDRCH */

	/* remove cmn_msg_hdr_t added from proto_push */
	PKTPULL(pciedev->osh, p, sizeof(cmn_msg_hdr_t));

	/* pull the metadata from the packet */
	/* no rx meta data support */
	if (PKTDATAOFFSET(p)) {
		PKTPULL(pciedev->osh, p, PKTDATAOFFSET(p) * 4);
	}

	/* need to look for metadata if present */
	/* if metadata then setup the right length where the info needs to be sent to */
	if (!PKTISHDRCONVTD(pciedev->osh, p) ||!(PKTISRXFRAG(pciedev->osh, p))) {
#if defined(WL_MONITOR) && !defined(WL_MONITOR_DISABLED)
		if (RXFIFO_SPLIT(pciedev->wlc_ctx) && PKTISRXFRAG(pciedev->osh, p) && PKTMON(p)) {
			dataoffset = 0;
			pktlen = PKTFRAGUSEDLEN(pciedev->osh, p) + pciedev->d11rxoffset;
			bufid = PKTFRAGPKTID(pciedev->osh, p);
			PKTCLRRXFRAG(pciedev->osh, p);
			PKTFREE(pciedev->osh, p, FALSE);
			/* crash any invalid refs after FREE */
			p = NULL;
		} else
#endif /* WL_MONITOR && !WL_MONITOR_DISABLED */
		{
			pktlen = PKTLEN(pciedev->osh, p);
			if (PKTISRXFRAG(pciedev->osh, p)) {
				pktlen += PKTFRAGUSEDLEN(pciedev->osh, p);
				haddr = pciedev_get_haddr_from_lfrag(pciedev, p, &bufid,
					&dataoffset);
			} else { /* PKTISHDRCONVTD() is FALSE */
				/* Account for the data offset coming from pcie dma here */
				dataoffset = 0;

#if defined(HNDRCH)
				ASSERT(is_rch == FALSE);
#endif /* HNDRCH */
				/* host addr not valid, so obtain the host adress from an earlier
				 * rxbuf post message from the host
				 */
				pciedev_process_rxpost_msg(pciedev, &bufid, &len, &haddr);
			}

			if (haddr.loaddr == NULL) {
				PCI_ERROR(("HOST RX BUF: ret buf not available\n"));
				/* try to send an error to host */
				PKTFREE(pciedev->osh, p, TRUE);
				return 0;
			}

			PCI_TRACE(("PKTDATAOFFSET is %d, pktlen %d, pktlen_new %d,"
				" ifdx %d\n", PKTDATAOFFSET(p), pktlen,
				PKTLEN(pciedev->osh, p), ifidx));

			pktlen_new = PKTLEN(pciedev->osh, p);
			/* pktlen could change due to pad bytes in return_haddr_pool */
			PCI_TRACE(("PKTDATAOFFSET is %d, metadata_len is %d, pktlen %d, "
				"pktlen_new %d, "
				"ifdx %d\n", PKTDATAOFFSET(p), 0, pktlen,
				PKTLEN(pciedev->osh, p), ifidx));

#if defined(HNDBME) && defined(BCMHME)
			pciedev_pageout_d2h_rxpyld(pciedev, &haddr, p, pktlen_new);
			PKTFREE(pciedev->osh, p, FALSE);
#endif /* HNDBME && BCMHME */
		}
	} else { /* header converted  */

#if defined(HNDRCH)
		if (is_rch) {
			PCI_ERROR(("%s: HDRCONV pkt %p with RCH shouldn't reach here\n",
				__FUNCTION__, p));
			ASSERT(is_rch == FALSE);
			return 0;
		}
#endif /* HNDRCH */

		/* remove HW rxstats of 4bytes and padding of 2 bytes */
		dataoffset = pciedev->d11rxoffset + HW_HDR_CONV_PAD;
		pktlen = PKTFRAGUSEDLEN(pciedev->osh, p);
		bufid = PKTFRAGPKTID(pciedev->osh, p);
		/* HDRCONV path we are done ! So, free up the packet */
		PKTCLRRXFRAG(pciedev->osh, p);
		PKTCLRHDRCONVTD(pciedev->osh, p);
		PKTFREE(pciedev->osh, p, FALSE);
		/* crash any invalid refs after FREE */
		p = NULL;

	}

#if defined(HNDRCH)
	if (is_rch) {

		PCI_INFORM(("%s: Update SDU data offset[%d] len[%d] in RCH\n", __FUNCTION__,
			dataoffset, pktlen));
		bcmpcie_rxcple_rch_update_sdu_data(&rch_haddr64, rch_sdu_idx,
			dataoffset, pktlen, bufid);
		/* RCH is supported only for AMPDU packets queued in Reorder queue */
		ASSERT(queue_rxcpl == FALSE);
		return 0;
	}
#endif /* HNDRCH */

	if (rxcpl_id) {
		rxcpl_info = bcm_rxcpl_id_2_info(rxcpl_id);
	} else {
		rxcpl_info = bcm_rxcpl_info_alloc(RXCPL_INFO_TYPE_SDU);
	}

	if (rxcpl_info == NULL) {
		PCI_ERROR(("%s: rxcpl_id is %x, and rxcpl_info is NULL\n", __FUNCTION__, rxcpl_id));
		ASSERT(rxcpl_info != NULL);
		return 0;
	}

	RXCPL_INFO_FLAGS_CLR_IN_TRANSIT(rxcpl_info);
	RXCPL_INFO_FLAGS_SET_VALID(rxcpl_info);

	bcm_rxcpl_info_sdu_data_fill(rxcpl_info, ifidx, dot11, prio, dataoffset, pktlen, bufid);
	PCI_TRACE(("bufid: 0x%04x, datalen %d, offset %d\n", bufid, pktlen, dataoffset));

	if (queue_rxcpl || RXCPL_INFO_FLAGS_IS_FIRST_IN_FLUSHLIST(rxcpl_info)) {
		/* Transfer RX complete message with orig len */
		/* Host shouldn't see the pad bytes, so data offset should cover pad too */
		pciedev_queue_rxcomplete_local(pciedev, rxcpl_info, pciedev->dtoh_rxcpl);
	}

	return 0;
} /* pciedev_process_d2h_rxpyld */

/**
 * Return host address & bufid stored in the rx frag
 * Returned address is used by PCIe dma to transfer pending portions of payload + .3 hdr
 * returned address should account for local pktlength + pad + dma offset
 * Returned dataoffset specifies the start-addr of the payload in the host buffer
 */
static dma64addr_t
pciedev_get_haddr_from_lfrag(struct dngl_bus *pciedev, void *p, uint32 *bufid,
	uint16 *dataoffset)
{
	dma64addr_t haddr;
	uint32 addr_offset;
	uint32 pktlen = PKTLEN(pciedev->osh, p);

	/* Packet structure in host
	 * Unused area
	 * alignment for 4 bytes(pad)
	 * pending pkt from TCM + .3 hdr(pktlen)
	 * pkt dma'ed by d11 dma(start addr at addr_offset)
	 * -----------------
	*/
	if (PKTFRAGUSEDLEN(pciedev->osh, p)) {
		/* Some part of host buffer already contains partial payload. So, we */
		/* need to stitch the packet up from the start of the existing payload. */

		/* We had reserved PKTRXFRAGSZ to be stitched back by mem2mem dma */
		/* But after hdr conversion, if length is less than that */
		/* account for unused area in data offset */
		/* Retrieve host address stored in rx frag */
		addr_offset = PKTFRAGDATA_LO(pciedev->osh, p, LB_FRAG1);
		if (RXFIFO_SPLIT(pciedev->wlc_ctx) && pciedev->copycount) {
			/* Copy count bytes come from dongle */
			addr_offset = addr_offset + pciedev->copycount;

		} else if (pciedev->tcmsegsz) {
			*dataoffset = pciedev->tcmsegsz - pktlen;
		} else {
			PCI_ERROR(("Both segsize & copycount not programmed\n"));
		}
		haddr.hiaddr = PKTFRAGDATA_HI(pciedev->osh, p, LB_FRAG1);
		/* account for data offset coming from pcie dma here */
		haddr.loaddr = (addr_offset - pktlen);
	} else {
		/* No part of host buffer has been used yet. */
		/* account for data offset coming from pcie dma here */
		*dataoffset = 0;
		haddr.hiaddr = PKTFRAGDATA_HI(pciedev->osh, p, LB_FRAG1);
		haddr.loaddr = PKTFRAGDATA_LO(pciedev->osh, p, LB_FRAG1) - pciedev->tcmsegsz;
	}

	/* Buffer id */
	*bufid = PKTFRAGPKTID(pciedev->osh, p);

	/* host address for this frag was used by d11 dma */
	/* reset host addr avail flag */
	PKTCLRRXFRAG(pciedev->osh, p);

	/* Return dest addr for PCIe dma */
	return haddr;
} /* pciedev_get_haddr_from_lfrag */

#define PCIEDEV_HWA_QUEUE_RXCPL_FAST_LOOP	1000

/* Report a dropped Rx packet, do rxcpl directly. */
int
pciedev_hwa_queue_rxcomplete_fast(struct dngl_bus *pciedev, uint32 pktid)
{
	rxcpl_info_t * rxcpl_info;
	rxcpl_info_sdu_t rxcpl_info_sdu;
	uint32 loop_count;

	loop_count = PCIEDEV_HWA_QUEUE_RXCPL_FAST_LOOP;

	bzero(&rxcpl_info_sdu, sizeof(rxcpl_info_sdu_t));
	rxcpl_info = (rxcpl_info_t *)&rxcpl_info_sdu;

	/* Set datalen to 0 so that Host will drop it */
	bcm_rxcpl_info_sdu_data_fill(rxcpl_info, 0, 0, 0, 0, 0, pktid);

	while (hwa_rxcple_wi_add(hwa_dev, (void *)rxcpl_info)) {
		OSL_DELAY(RXCPL_INFO_DRAIN_POLL_TIME);  // 10 us
		if (((loop_count - 1) % 100) == 0) {
			pciedev_d2h_rxcpl_doorbell_toggle(pciedev);
		}
		if (--loop_count == 0) {
			PCI_ERROR(("Queue_rxcomplete: alloc wi space failed "
				"for HWA2b RxCPLE fast\n"));
			OSL_SYS_HALT();
			break;
		}
		hwa_rxcple_commit(hwa_dev);
	}

	BCMPCIE_IPC_HPA_TEST(pciedev, pktid,
		BCMPCIE_IPC_PATH_RECEIVE, BCMPCIE_IPC_TRANS_RESPONSE);
	BUZZZ_KPI_PKT1(KPI_PKT_BUS_RXCMPL, 1, pktid);

#ifdef HWA_PKTPGR_RXCPLE_CWI_USE_PSPL
	hwa_rxcple_wi_add_from_host(hwa_dev);
#endif

	return 0;
}

void
pciedev_hwa_flush_rxcomplete(struct dngl_bus *pciedev)
{
	/* I need HWA 2b support to flush RxCpl */
	while (hwa_rxcple_pend_item_cnt(hwa_dev)) {
		PCI_ERROR(("%s(): RxCpl pend count <%u>\n", __FUNCTION__,
			hwa_rxcple_pend_item_cnt(hwa_dev)));
		hwa_rxcple_commit(hwa_dev);
	}
}

/**
 * Handles one 'rx buffer post' message from the host. This message is consumed from a queue,
 * which can contain multiple messages. One lclbuf can contain multiple host messages. If the lclbuf
 * containing the host message(s) was fully consumed, then it is freed at function exit.
 *
 * Output parameters:
 *     'bufid':     unique identifier, assigned by the host, for rx buffer posted by the host
 *     'haddr':     64 bit host address
 *     'len':       host addr len
 *     'meta_addr': 64 bit metadata addr
 *     'meta_len':  metadata len
 *
 * Return value: 0 on success, -1 on failure.
 */
int
pciedev_process_rxpost_msg(struct dngl_bus *pciedev, uint32 *bufid, uint16 *len,
	dma64addr_t *haddr)
{
	/* For rx pktfetch case we allocate reserved RPH from HWA */
	if (hwa_rph_allocate(bufid, len, haddr, FALSE) == HWA_FAILURE) {
		return -1;
	}

	BCMPCIE_IPC_HPA_TEST(pciedev, *bufid,
		BCMPCIE_IPC_PATH_RECEIVE, BCMPCIE_IPC_TRANS_REQUEST);
	BUZZZ_KPI_PKT1(KPI_PKT_MAC_RXFIFO, 1, *bufid);

	return 0;
}
