/*
 * PCIEDEV PCAP handling and operations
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
 * $Id: pciedev_pcap.c  $
 */

#ifdef BCM_PCAP
#include <typedefs.h>
#include <osl.h>
#include <hnd_cplt.h>
#include <d11_cfg.h>
#include <sbtopcie.h>
#include <pciedev_dmaindices.h>
#include <pciedev_priv.h>
#include <pciedev_ctrlflow.h>
#include <pciedev_txflow.h>
#include <pciedev_sqs.h>
#include <pciedev.h>
#include <pciedev_dbg.h>
#include <pciedev_pcap.h>
#include <bcmutils.h>
#include <sbchipc.h>
#include <wlc_cfg.h>
#include <wlc_pcap.h>

/* Process DHD's d11 packet send request (used for mgmt pkts for PCAP) */
void
pciedev_process_pcap_d11pkt_request(struct dngl_bus *pciedev, void *p)
{
	pcap_d11pkt_req_t *req = (pcap_d11pkt_req_t *)p;
	uint64 haddr_u64;
	void *pkt;
	uint16 pktlen;
	int16 status;
	uint32 before, after;

	BCM_REFERENCE(before);
	BCM_REFERENCE(after);

	ASSERT(req);

	before = OSL_SYSUPTIME_US();

	pktlen = (uint16)req->pktlen;
	HADDR64_HI(req->data_buf_haddr64) &= ~PCIE_ADDR_OFFSET;
	HADDR64_TO_U64(req->data_buf_haddr64, haddr_u64);

	/* Fetch/transfer the host ddr packet to dongle sysmem */
	pkt = wlc_bme_pktfetch_wrapper(pciedev->wlc_ctx, haddr_u64, pktlen);
	//bcm_print_bytes("pkt_contents", (const uchar*)PKTDATA(pciedev->osh, pkt), 32);

	if (pkt) {
		/* Now handle the local mgmt packet */
		wlc_recv_mgmt_wrapper(pciedev->wlc_ctx, pkt);
		pciedev->pcap_mgmt_pkts++;
		status = BCMPCIE_SUCCESS;
	}
	else {
	    /* Either no memory, or lagging packet after the interface has gone down */
	    status = BCMPCIE_NOMEM;
	    pciedev->pcap_drop_nopktbuf++;
	}

	/* Update the host to release the packet from host DDR */
	pciedev_send_pcap_d11pkt_response(pciedev, req->host_pktid, status);

	after = OSL_SYSUPTIME_US();
	PCI_INFORM(("%s: before: %u after: %u request processing time: %u\n", __FUNCTION__,
	            before, after, (after - before)));

} /* pciedev_process_pcap_d11pkt_rqst() */

/* Send response about the d11 pkt processing by dongle to DHD */
void
pciedev_send_pcap_d11pkt_response(struct dngl_bus *pciedev, uint32 host_pktid, int16 status)
{
	pciedev_ctrl_resp_q_t *resp_q = pciedev->ctrl_resp_q;
	ctrl_completion_item_t ctrl_cmplt;
	pcap_d11pkt_resp_t *resp;
	uint8 wr_space_avail;

	wr_space_avail = WRITE_SPACE_AVAIL(resp_q->r_indx, resp_q->w_indx, resp_q->depth);
	if (wr_space_avail <= (PCIEDEV_CNTRL_CMPLT_Q_IOCTL_ENTRY +
		PCIEDEV_CNTRL_CMPLT_Q_STATUS_ENTRY)) {
		pciedev->ctrl_resp_q->ctrl_resp_q_full++;
		pciedev->pcap_drop_noringspace++;
		PCI_ERROR(("Cannot send msg type %d: completion ring full\n",
		    MSG_TYPE_PCAP_D11PKT_RESP));
		return;
	}

	/* Prepare the response */
	bzero(&ctrl_cmplt, sizeof(ctrl_completion_item_t));
	resp = &ctrl_cmplt.pcap_d11pkt_resp;

	resp->cmplt.status = status;
	resp->msg.msg_type = MSG_TYPE_PCAP_D11PKT_RESP;
	resp->host_pktid = host_pktid;

	/* Add response to the local queue */
	/* With the wr_space_avail check above, this call should not fail */
	pciedev_schedule_ctrl_cmplt(pciedev, &ctrl_cmplt);

} /* pciedev_send_pcap_d11pkt_response() */

static int
pciedev_pcap_bufpost_msg(struct dngl_bus *pciedev, pcap_post_awi64_t *post)
{
	int i;
	int ret_val;

	/* Check the case where the host could be posting more than we could hold */
	/* This check is in pciedev_host_dma_buf_pool_add */
	for (i = 0; i < PCAP_AWI_AGGR; i++) {
		if (HADDR64_LO(post->data_buf_haddr64[i]) != 0) {
			ret_val = wlc_pcap_bufpost(pciedev->wlc_ctx,
				&post->data_buf_haddr64[i], post->host_pktid[i]);
		} else {
			ret_val = BCME_OK;
			break;
		}
	}

	return (ret_val == BCME_OK) ? TRUE : FALSE;
}

uint16
pciedev_handle_h2d_pcap_submit(struct dngl_bus *pciedev, void *p, uint16 pktlen,
	msgring_t *pcap_submit_ring)
{
	pcap_post_awi64_t * msg = (pcap_post_awi64_t *)p;
	uint16 msglen = MSGBUF_LEN(pcap_submit_ring);
#ifdef H2D_CHECK_SEQNUM
	uint8 ring_seqnum = 0;
	uint8 msg_seqnum = 0;
#endif /* H2D_CHECK_SEQNUM */

	if (pcap_submit_ring != pciedev->pcap_submit_ring) {
		PCI_ERROR(("Message Posted to Wrong Ring:0x%p\n", pcap_submit_ring));
		ASSERT(0);
		return 0;
	}

	if ((pktlen % msglen) != 0) {
		/* pktlen is the size of total number of work items. Each work item has size
		 * msglen. So pktlen = N * msglen, where N is an integer. Something is wrong
		 * if there are not integral number of messages.
		 */
		PCI_ERROR(("pcap_submit_ring H2D  BAD: pktlen %d item multiple %d\n",
			pktlen, msglen));
		return 0;
	}

	while (pktlen) {
#ifdef H2D_CHECK_SEQNUM
		/* Check for sequence number sanity */
		ring_seqnum = pcap_submit_ring->h2d_seqnum % H2D_EPOCH_MODULO;
		msg_seqnum = msg->epoch;

		if (msg_seqnum == ring_seqnum) {
			ring->h2d_seqnum++;
		} else {
			PCI_ERROR(("PCAP: error in seqnum : got %d exp %d\n",
				msg_seqnum, ring_seqnum));
			ASSERT(0);
		}
#endif /* H2D_CHECK_SEQNUM */
		if (msg->msg.msg_type != MSG_TYPE_PCAP_POST) {
			PCI_ERROR(("error: (PCAP) Bad message type: %u\n", msg->msg.msg_type));
			/* send a ring status bad message type to Host  */
			ASSERT(0);
			return 0;
		}

		if (!pciedev_pcap_bufpost_msg(pciedev, msg)) {
			/* If RX FIFO is full, fill the local buffer pool */
			PCI_ERROR(("PCIEDEV: could not fill\n"));
			ASSERT(0);
			return 0;
		}

		pktlen -= msglen;

		msg++;
	}

	/* increment counter */
	return pktlen;
}

uint16
pciedev_pcap_ring_info(void *pciedev_hdl)
{
	struct dngl_bus *pciedev = (struct dngl_bus *)pciedev_hdl;
	msgring_t *ring = pciedev->pcap_submit_ring;
	uint16 ring_max_items = 0;

	if (ring && MSGBUF_INITED(ring)) {
		ring_max_items = MSGBUF_MAX(ring);
	}

	return ring_max_items;
}

/* Bus layer is responsible for certain aspects of packet marking for copy,
 * requiring the config. So PCAP driver pushes the config to pciedev layer
 * when the configuration changes.
 * Returns true if PCAP bus layer code is ready and initialized for operation.
 */
int
pciedev_pcap_push_config(void *pciedev_hdl, uint32 pcap_config)
{
	struct dngl_bus *pciedev = (struct dngl_bus *)pciedev_hdl;

	if (MSGBUF_INITED(pciedev->pcap_submit_ring) &&
	    MSGBUF_INITED(pciedev->pcap_cpl_ring)) {
		pciedev->pcap_config = pcap_config;
		return BCME_OK;
	}

	return BCME_NOTREADY;
}

/* Helper fn to send a PCAP completion work item */
int
pciedev_pcap_complete(struct dngl_bus *pciedev, uint32 host_pktid, uint8 flags, int8 noise)
{
	pcap_cpl_awi64_t *awi = &pciedev->pcap_awi;
	msgring_t *pcap_cpl_ring = pciedev->pcap_cpl_ring;

	ASSERT(pcap_cpl_ring);
	ASSERT(host_pktid);

	/* Check for space on the PCAP CPL Ring */
	if (MSGBUF_WRITE_SPACE_AVAIL(pcap_cpl_ring) < 1) {
		/* no available output completion ring buffers
		 * leaks a host pktid
		 */
		PCI_ERROR(("%s: CPL ring full - pktid leak\n", __FUNCTION__));
		ASSERT(0);
		return BCME_NORESOURCE;
	}

	bzero(awi, sizeof(*awi));
	awi->host_pkt_info[0].host_pktid = host_pktid;
	awi->host_pkt_info[0].noise = noise;
	awi->msg.msg_type = MSG_TYPE_PCAP_CMPLT;
	awi->msg.epoch = (uint8)(pciedev->pcap_seqnum++ % D2H_EPOCH_MODULO);
	awi->msg.flags = flags;

	/* Send the AWI */
	if (!pciedev_bme_xmit_msgbuf_packet(pciedev, awi, awi->msg.msg_type,
		MSGBUF_LEN(pcap_cpl_ring), pcap_cpl_ring)) {
		/* find a way to submit local ring buffer back to pool */
		PCI_ERROR(("PCAP: d2h xmit message failed: Not handled now\n"));
		return BCME_ERROR;
	}
	return BCME_OK;
}

/* handles two cases: non-zero host_pktid and 0/NULL host pktid
 * non-zero host pktid: add a host pktid for the completion aggregate work item
 * NULL host pktid: terminate the list (if there are accumulated host pktid's)
 * and send-up. In this case, 'final' must be TRUE.
 */
int
pciedev_pcap_rxcomplete(struct dngl_bus *pciedev, uint32 host_pktid, bool final, bool test,
	bool flush, int8 noise)
{
	pcap_cpl_awi64_t *awi = &pciedev->pcap_rx_awi;
	msgring_t *pcap_cpl_ring = pciedev->pcap_cpl_ring;
	uint8 ctr = pciedev->pcap_rx_awi_ctr;

	ASSERT(ctr < PCAP_AWI_AGGR);

	/* Non-zero pktid or final flush */
	ASSERT(host_pktid || final);

	/* Check for space on the PCAP CPL Ring */
	if (MSGBUF_WRITE_SPACE_AVAIL(pcap_cpl_ring) < 1) {
		/* no available output completion ring buffers */
		PCI_ERROR(("%s: CPL ring full\n", __FUNCTION__));
		ASSERT(0);
		return BCME_NORESOURCE;
	}

	if (ctr == 0) {
		bzero(awi, sizeof(*awi));
	}

	awi->host_pkt_info[ctr].host_pktid = host_pktid;
	awi->host_pkt_info[ctr].noise = noise;

	pciedev->pcap_rx_awi_ctr++;

	if (final || pciedev->pcap_rx_awi_ctr >= PCAP_AWI_AGGR) {
		pciedev->pcap_rx_awi_ctr = 0;
		awi->msg.msg_type = MSG_TYPE_PCAP_CMPLT;
		awi->msg.epoch = (uint8)(pciedev->pcap_seqnum++ % D2H_EPOCH_MODULO);
		awi->msg.flags = CMN_MSG_HDR_FLAG_PROMISC_RX;
		awi->msg.flags |= flush ? CMN_MSG_HDR_FLAG_FLUSH : 0;
		/* request id matching ring creation request id indicates a test message */
		awi->msg.request_id = test ? pciedev->pcap_create_request_id : 0;
		/* Send the AWI */
		if (!pciedev_bme_xmit_msgbuf_packet(pciedev, awi, awi->msg.msg_type,
			MSGBUF_LEN(pcap_cpl_ring), pcap_cpl_ring)) {
			/* find a way to submit local ring buffer back to pool */
			PCI_ERROR(("PCAP: d2h xmit message failed: Not handled now\n"));
			return BCME_ERROR;
		}
	}
	return BCME_OK;
}

int
BCMATTACHFN(pciedev_setup_pcap)(struct dngl_bus *pciedev)
{
	int ret;
	uint16 ringid;

	uint8 buf_cnt = 16;
	uint8 item_cnt = 1;

	ASSERT(pciedev->pcap_submit_ring == NULL);

	if (!(pciedev->pcap_submit_ring = (msgring_t*) MALLOCZ(pciedev->osh,
		sizeof(msgring_t)))) {
		PCI_ERROR(("Setup PCAP rings: malloc failure\n"));
		ret = BCME_NOMEM;
		PCIEDEV_MALLOC_ERR_INCR(pciedev);
		goto fail_cleanup;
	}

	ringid = 0; /* actual ring id not known yet */
	if ((ret = pciedev_setup_msgbuf_lpool(pciedev, pciedev->pcap_submit_ring,
		ringid, buf_cnt, item_cnt, PCIEDEV_WORK_ITEM_FETCH_NO_LIMIT,
		FALSE)) != BCME_OK) {
		PCI_ERROR(("Setup PCAP submit lpool failure %d\n", ret));
		goto fail_cleanup;
	}

	ASSERT(pciedev->pcap_cpl_ring == NULL);

	if (!(pciedev->pcap_cpl_ring = (msgring_t*) MALLOCZ(pciedev->osh,
		sizeof(msgring_t)))) {
		PCI_ERROR(("Setup common rings: malloc cmn_msgbuf_ring failure\n"));
		ret = BCME_NOMEM;
		PCIEDEV_MALLOC_ERR_INCR(pciedev);
		goto fail_cleanup;
	}

	ringid = 0; /* actual ring id not known yet */
	if ((ret = pciedev_setup_msgbuf_lpool(pciedev, pciedev->pcap_cpl_ring,
		ringid, buf_cnt, item_cnt, PCIEDEV_WORK_ITEM_FETCH_NO_LIMIT,
		FALSE)) != BCME_OK) {
		PCI_ERROR(("Setup PCAP submit ring failure %d\n", ret));
		goto fail_cleanup;
	}
	return BCME_OK;

fail_cleanup:
	pciedev_cleanup_pcap_rings(pciedev);
	return ret;
}

void
BCMATTACHFN(pciedev_cleanup_pcap_rings)(struct dngl_bus *pciedev)
{
	if (pciedev->pcap_submit_ring != NULL) {
		pciedev_cleanup_msgbuf_lpool(pciedev, pciedev->pcap_submit_ring);
		MFREE(pciedev->osh, pciedev->pcap_submit_ring, sizeof(msgring_t));
	}
	if (pciedev->pcap_cpl_ring != NULL) {
		pciedev_cleanup_msgbuf_lpool(pciedev, pciedev->pcap_cpl_ring);
		MFREE(pciedev->osh, pciedev->pcap_cpl_ring, sizeof(msgring_t));
	}

	pciedev->pcap_submit_ring = NULL;
	pciedev->pcap_cpl_ring = NULL;

}

void
pciedev_pcap_resume_submit_ring(struct dngl_bus *pciedev)
{
	pciedev->pcap_submit_ring->paused = FALSE;
}

/**
 * After the host notified the device that new message(s) are available in host memory, the device
 * needs to pull these message(s) into local memory. This function kicks off the m2m DMA transfer
 * for that. When this function returns, DMA can still be in progress.
 */
bool
pciedev_pcap_process_submit_ring(struct dngl_bus *pciedev)
{
#ifdef PCIE_DEBUG_CYCLE_COUNT
	static uint32 cbuf_time = 0, tot_time = 0;
	static int iter = 0;
	uint32 start_time = osl_getcycles();
#endif /* PCIE_DEBUG_CYCLE_COUNT */

	uint8 *dest_addr;	/**< address on the device */
	uint8 *host_addr;	/**< lower 32 bits of an address on the host */
	uint16 src_len;
	dma64addr_t haddr;
	msgring_t *ring = pciedev->pcap_submit_ring;
	uint32 avail_space, avail_cnt;

	if (pciedev_ds_in_host_sleep(pciedev)) {
		return FALSE;
	}

	if (!MSGBUF_INITED(ring) || ring->paused) {
		/* increment counter */
		return FALSE;
	}

	while (1) {
		/* First check if there is any message space available in the circular buffer */
		if (MSGBUF_READ_AVAIL_SPACE(ring) == 0) {
			PCI_TRACE(("%s: no space in cir buf\n", __FUNCTION__));
			/* increment counter */
			return FALSE;
		}
		avail_cnt = wlc_pcap_pool_avail(pciedev->wlc_ctx) / PCAP_AWI_AGGR;
		avail_space = MSGBUF_LEN(ring) * avail_cnt;
		if (avail_cnt == 0) {
			/* PCAP pool is filled */
			ring->paused = TRUE;
			return FALSE;
		}

		if (!LCL_BUFPOOL_AVAILABLE(ring)) {
			PCI_TRACE(("Ring pcap_submit_ring: Local ring bufs not available,"
				"Dont read out from host ring\n"));
			return TRUE;
		}

		/* Allocs lcl buffers / lcl msg ring items that are going to contain host message,
		 * advances ring->fetch_ptr.
		 */
		host_addr = pciedev_get_msgbuf_host_addr(pciedev, &ring->cmn, &src_len,
			avail_space, ring->buf_pool->item_cnt);
		if (host_addr == NULL || src_len == 0) {
			return FALSE;
		}

		/* Gets one buffer from a pool of local buffers */
		dest_addr = pciedev_lclpool_alloc_lclbuf(ring);
		if (dest_addr == NULL) {
			return TRUE;
		}

		/* Now we have the src details as well the dest details to copy/dma the data
		 * from htod_msgbuf into the local_htod ring. Schedule the DMA now.
		 */
		PHYSADDR64HISET(haddr, HADDR64_HI(MSGBUF_HADDR64(ring)));
		PHYSADDR64LOSET(haddr, (uint32) host_addr);

		pciedev_h2d_submit_bme_xfer(pciedev, &haddr, dest_addr, src_len);
		/*
		 * Invokes message handler specific for the ring used:
		 */
		pciedev_handle_h2d_pcap_submit(pciedev, dest_addr, src_len, ring);

		/* Update read pointer */
		pciedev_ring_bme_update_readptr(pciedev, ring, src_len);

		pciedev_lclpool_free_lclbuf(ring, dest_addr);
	}

	return FALSE;
} /* pciedev_pcap_process_submit_ring */
#endif /* BCM_PCAP */
