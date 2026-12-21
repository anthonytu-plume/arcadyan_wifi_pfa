/*
 * PCIEDEV iomsg handling and operations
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
#include <bcmstdlib_s.h>
#include <hnd_cplt.h>
#include <d11_cfg.h>
#include <sbtopcie.h>
#include <pciedev_dmaindices.h>
#include <pciedev_priv.h>
#include <pciedev_ctrlflow.h>
#include <pciedev_txflow.h>
#include <pciedev.h>
#include <pciedev_dbg.h>
#include <pciedev_pcap.h>
#include <bcm_buzzz.h>
#include <bcmutils.h>
#include <msgtrace.h>
#include <dngl_msgtrace.h>
#include <sbchipc.h>
#ifdef WLCFP
#include <802.3.h>
#endif

#include <hwa_lib.h>
#include <wlc_cfg.h>

#ifdef HNDPQP
#include <hnd_pqp.h>
#endif
#ifdef BCM_PCAP
#include <wlc_pcap.h>
#endif /* BCM_PCAP */

static void pciedev_init_inuse_lclbuf_pool_t(struct dngl_bus *pciedev, msgring_t *ring);
static void pciedev_free_inuse_bufpool(struct dngl_bus *pciedev, lcl_buf_pool_t * bufpool);

#ifdef PCIE_DUMP_COMMON_RING_DEBUG
static void /* Only for common rings ! */
BCMATTACHFN(pciedev_dump_common_ring)(msgring_t *ring)
{
	uint8 i;
	uint16 ringid = ring->cmn.ringid;
	lcl_buf_pool_t *pool = ring->buf_pool;

	PCI_TRACE(("ring%u %s: phase %d, (ptr,val) rd (%p,%u) wr (%p,%u)\n",
		ringid, pciedev_ring_name(ring), MSGBUF_CURPHASE(ring),
		MSGBUF_RD_PTR(ring), MSGBUF_RD(ring), MSGBUF_WR_PTR(ring), MSGBUF_WR(ring)));
	PCI_TRACE(("\tring%u pcie_ipc_ring_mem 0x%08" HADDR64_FMT "\n", ringid,
		MSGBUF_IPC_RING_MEM(ring), HADDR64_VAL(MSGBUF_HADDR64(ring))));
	PCI_TRACE(("\tring%u pool buf_cnt %d availcnt %d\n",
		ringid, pool->buf_cnt, pool->availcnt));
	for (i = 0; i < pool->buf_cnt; i++) {
		PCI_TRACE(("\tring%u buf%d:  %x\n", ringid, i, pool->buf[i].p));
	}
}
#endif /* PCIE_DUMP_COMMON_RING_DEBUG */

/** Section for PCIE IPC Dongle Host Training Phases */
/* Common ring names */
static char *msgring_name[] =
{
	"htod_ctrl",
	"htod_rx",
	"dtoh_ctrlcpl",
	"dtoh_txcpl",
	"dtoh_rxcpl",
	"dtoh_rxcpl1",
	"dtoh_rxcpl2",
	"dtoh_rxcpl3"
};

char *pciedev_ring_name(msgring_t *ring)
{
	uint16 ringid = ring->cmn.ringid;

	if (ringid < BCMPCIE_COMMON_MSGRINGS) {
		return msgring_name[ringid];
	}
	return "unknown";
}

/**
 * Invoked in attach phase to setup a table of msgbuf_ring for the common rings.
 * Setup each common ring and furnish it with a lcl_buf_pool.
 */
int
BCMATTACHFN(pciedev_setup_common_rings)(struct dngl_bus *pciedev)
{
	int ret;
	uint16 ringid;
	msgring_t *ring;

	if (pciedev->cmn_msgrings != NULL) {
		PCI_ERROR(("Setup common rings: cmn_msgrings non NULL\n"));
		return BCME_OK;
	}

	/* Allocate msgbuf_ring objesct for all common rings */
	if (!(pciedev->cmn_msgrings = (msgring_t*) MALLOCZ(pciedev->osh,
	        (BCMPCIE_COMMON_MSGRINGS * sizeof(msgring_t)))))
	{
		PCI_ERROR(("Setup common rings: malloc cmn_msgrings failure\n"));
		ret = BCME_NOMEM;
		PCIEDEV_MALLOC_ERR_INCR(pciedev);
		goto fail_cleanup;
	}

	/* Setup each common ring and attach a lcl_buf_pool */

	/* #0. H2D control submission */
	ringid = BCMPCIE_H2D_MSGRING_CONTROL_SUBMIT;
	ring = &pciedev->cmn_msgrings[ringid];
	if ((ret = pciedev_setup_msgbuf_lpool(pciedev, ring, ringid,
	        CTRL_SUB_BUFCNT, 1, PCIEDEV_WORK_ITEM_FETCH_LIMIT_CTRL,
		FALSE)) != BCME_OK) {
		PCI_ERROR(("Setup common rings: setup htod_ctrl failure %d\n", ret));
		goto fail_cleanup;
	}
	pciedev->htod_ctrl = ring;

	/* #1. H2D Rx post */
	ringid = BCMPCIE_H2D_MSGRING_RXPOST_SUBMIT;
	ring = &pciedev->cmn_msgrings[ringid];
	if ((ret = pciedev_setup_msgbuf_lpool(pciedev, ring, ringid,
		pciedev->tunables[H2DRXPOST], 32, PCIEDEV_WORK_ITEM_FETCH_NO_LIMIT,
		TRUE)) != BCME_OK) {
		PCI_ERROR(("Setup common rings: setup htod_rx failure %d\n", ret));
		goto fail_cleanup;
	}
	pciedev->htod_rx = ring;

	/* #2. D2H control completion */
	ringid = BCMPCIE_D2H_MSGRING_CONTROL_COMPLETE;
	ring = &pciedev->cmn_msgrings[ringid];
	if ((ret = pciedev_setup_msgbuf_lpool(pciedev, ring, ringid,
		8, 1, PCIEDEV_WORK_ITEM_FETCH_LIMIT_UNDEF,
		FALSE)) != BCME_OK) {
		PCI_ERROR(("Setup common rings: setup dtoh_ctrlcpl failure %d\n", ret));
		goto fail_cleanup;
	}
	pciedev->dtoh_ctrlcpl = ring;

	/* #3. D2H tx complete */
	ringid = BCMPCIE_D2H_MSGRING_TX_COMPLETE;
	ring = &pciedev->cmn_msgrings[ringid];
	if ((ret = pciedev_setup_msgbuf_lpool(pciedev, ring, ringid,
		pciedev->tunables[D2HTXCPL], pciedev->tunables[MAXTXSTATUS],
		PCIEDEV_WORK_ITEM_FETCH_LIMIT_UNDEF,
		FALSE)) != BCME_OK) {
		PCI_ERROR(("Setup common rings: setup dtoh_txcpl failure %d\n", ret));
		goto fail_cleanup;
	}
	pciedev->dtoh_txcpl = ring;

	/* #4. D2H rx complete */
	ringid = BCMPCIE_D2H_MSGRING_RX_COMPLETE;
	ring = &pciedev->cmn_msgrings[ringid];
	if ((ret = pciedev_setup_msgbuf_lpool(pciedev, ring, ringid,
		pciedev->tunables[D2HRXCPL], 32,
		PCIEDEV_WORK_ITEM_FETCH_LIMIT_UNDEF,
		FALSE)) != BCME_OK) {
		PCI_ERROR(("Setup common rings: setup dtoh_rxcpl failure %d\n", ret));
		goto fail_cleanup;
	}
	pciedev->dtoh_rxcpl = ring;

#ifdef PCIE_DEBUG_DUMP_COMMON_RING
	pciedev_dump_common_ring(pciedev->htod_ctrl);
	pciedev_dump_common_ring(pciedev->htod_rx);
	pciedev_dump_common_ring(pciedev->htod_ctrl);
	pciedev_dump_common_ring(pciedev->dtoh_ctrlcpl);
	pciedev_dump_common_ring(pciedev->dtoh_txcpl);
	pciedev_dump_common_ring(pciedev->dtoh_rxcpl);
#endif /* PCIE_DEBUG_DUMP_COMMON_RING */

	return BCME_OK;

fail_cleanup:

	pciedev_cleanup_common_rings(pciedev);

	return ret;

} /* pciedev_setup_common_rings */

/** Free common_ring resources allocated by pciedev_setup_common_rings() */
void
BCMATTACHFN(pciedev_cleanup_common_rings)(struct dngl_bus *pciedev)
{
	if (pciedev->cmn_msgrings != NULL)
	{
		/* Free up per common ring lcl_buf_pool resources, if allocated */
		pciedev_cleanup_msgbuf_lpool(pciedev, pciedev->dtoh_rxcpl);
		pciedev_cleanup_msgbuf_lpool(pciedev, pciedev->dtoh_txcpl);
		pciedev_cleanup_msgbuf_lpool(pciedev, pciedev->dtoh_ctrlcpl);
		pciedev_cleanup_msgbuf_lpool(pciedev, pciedev->htod_rx);
		pciedev_cleanup_msgbuf_lpool(pciedev, pciedev->htod_ctrl);

		/* Free up the table of common msgbuf_rings */
		MFREE(pciedev->osh, pciedev->cmn_msgrings,
			(BCMPCIE_COMMON_MSGRINGS * sizeof(msgring_t)));

		pciedev->htod_ctrl       = NULL;
		pciedev->htod_rx         = NULL;
		pciedev->dtoh_ctrlcpl    = NULL;
		pciedev->dtoh_txcpl      = NULL;
		pciedev->dtoh_rxcpl      = NULL;

		pciedev->cmn_msgrings = NULL;
	}

} /* pciedev_cleanup_common_rings */

/**
 * Process D2H dynamic ring creation - common handler for all D2H dynamic rings
 * This is a helper function used by ring-specific creation handlers
 */
int
BCMPAGEABLEFN(pciedev_process_d2h_ring_create)(struct dngl_bus *pciedev, d2h_ring_create_req_t *req,
	msgring_t *d2h_ring)
{
	uint32 status = BCMPCIE_SUCCESS;
	int err;

	if (d2h_ring == NULL) {
		PCI_ERROR(("error: d2h dyn ring id %u type %u failed: ring is null\n",
			ltoh16(req->ring_id), ltoh16(req->ring_type)));
		status = BCMPCIE_RING_TYPE_INVALID;
		ASSERT(0);
		goto done;
	}
	if ((ltoh16(req->max_items) == 0) || (ltoh16(req->item_size) == 0)) {
		PCI_ERROR(("error: d2h dyn ring id %u type %u: bad max_items %u item_size %u\n",
			ltoh16(req->ring_id), ltoh16(req->ring_type),
			ltoh16(req->max_items), ltoh16(req->item_size)));
		status = BCMPCIE_BADOPTION;
		goto done;
	}
	d2h_ring->cmn.ringid = ltoh16(req->ring_id) + BCMPCIE_H2D_COMMON_MSGRINGS;

	err = pciedev_d2h_msgbuf_bind_pcie_ipc(pciedev,
		d2h_ring->cmn.ringid - BCMPCIE_H2D_COMMON_MSGRINGS, &d2h_ring->cmn);

	if (err != BCME_OK) {
		PCI_ERROR(("error: d2h dyn ring ipc bind fail: ring id %u type %u err %d\n",
			ltoh16(req->ring_id), ltoh16(req->ring_type), err));
		status = BCMPCIE_RING_TYPE_INVALID;
		ASSERT(0);
		goto done;
	}

	bzero(MSGBUF_WR_PTR(d2h_ring), sizeof(pcie_rw_index_t));
	bzero(MSGBUF_RD_PTR(d2h_ring), sizeof(pcie_rw_index_t));
	MSGBUF_IPC_RING_ID(d2h_ring) = d2h_ring->cmn.ringid;
	MSGBUF_MAX(d2h_ring) = ltoh16(req->max_items);
	MSGBUF_LEN(d2h_ring) = ltoh16(req->item_size);
	HADDR64_SET(MSGBUF_HADDR64(d2h_ring), req->haddr64);

	if ((err = pciedev_msgbuf_link_pcie_ipc(pciedev, d2h_ring)) != BCME_OK) {
		PCI_ERROR(("error: d2h dyn ring id %u type %u: link PCIE IPC failure: %d\n",
			ltoh16(req->ring_id), ltoh16(req->ring_type), err));
		/* failure paths due to out of memory */
		return BCMPCIE_NOMEM;
	}

	d2h_ring->status = DYNAMIC_RING_ACTIVE;

done:
	return status;
}

/**
 * Process H2D dynamic ring creation - common handler for all H2D dynamic rings
 * This is a helper function used by ring-specific creation handlers
 */
int
BCMPAGEABLEFN(pciedev_process_h2d_ring_create)(struct dngl_bus *pciedev, h2d_ring_create_req_t *req,
	msgring_t *h2d_ring)
{
	uint32 status = BCMPCIE_SUCCESS;
	int err;

	if (h2d_ring == NULL) {
		PCI_ERROR(("error: h2d dyn ring id %u type %u failed: ring is null\n",
			ltoh16(req->ring_id), ltoh16(req->ring_type)));
		status = BCMPCIE_RING_TYPE_INVALID;
		ASSERT(0);
		goto done;
	}
	if ((ltoh16(req->max_items) == 0) || (ltoh16(req->item_size) == 0)) {
		PCI_ERROR(("error: h2d dyn ring id %u type %u: bad max_items %u item_size %u\n",
			ltoh16(req->ring_id), ltoh16(req->ring_type),
			ltoh16(req->max_items), ltoh16(req->item_size)));
		status = BCMPCIE_BADOPTION;
		goto done;
	}

	h2d_ring->cmn.ringid = ltoh16(req->ring_id);
	err = pciedev_h2d_msgbuf_bind_pcie_ipc(pciedev, h2d_ring->cmn.ringid, &h2d_ring->cmn);

	if (err != BCME_OK) {
		PCI_ERROR(("error: h2d dyn ring ipc bind fail: ring id %u type %u err %d\n",
			ltoh16(req->ring_id), ltoh16(req->ring_type), err));
		status = BCMPCIE_RING_TYPE_INVALID;
		ASSERT(0);
		goto done;
	}
	bzero(MSGBUF_WR_PTR(h2d_ring), sizeof(pcie_rw_index_t));
	bzero(MSGBUF_RD_PTR(h2d_ring), sizeof(pcie_rw_index_t));

	MSGBUF_IPC_RING_ID(h2d_ring) = h2d_ring->cmn.ringid;
	MSGBUF_MAX(h2d_ring) = ltoh16(req->max_items);
	MSGBUF_LEN(h2d_ring) = ltoh16(req->item_size);
	HADDR64_SET(MSGBUF_HADDR64(h2d_ring), req->haddr64);

	err = pciedev_msgbuf_link_pcie_ipc(pciedev, h2d_ring);

	if (err != BCME_OK) {
		PCI_ERROR(("error: h2d dyn ring id %u type %u: link PCIE IPC failure: %d\n",
			ltoh16(req->ring_id), ltoh16(req->ring_type), err));
		/* failure paths due to out of memory */
		status = BCMPCIE_NOMEM;
		goto done;
	}

	h2d_ring->status = DYNAMIC_RING_ACTIVE;

done:
	return status;
}

/**
 * Process D2H ring create request from host
 * Routes to specific handlers based on ring type
 */
void
BCMPAGEABLEFN(pciedev_process_d2h_ring_create_request)(struct dngl_bus *pciedev, void *p)
{
	d2h_ring_create_req_t *req = (d2h_ring_create_req_t *)p;
	d2h_ring_create_response_t *resp;
	ctrl_completion_item_t ctrl_cmplt; /* To send the response */
	uint32 ring_id;
	uint32 status = 0;

	if (req == NULL) {
		/* FATAL ERROR should trap  */
		PCI_ERROR(("%s: req is NULL\n", __FUNCTION__));
		return;
	}
	ring_id = ltoh16(req->ring_id);

	/* validate ring id (dma offset) */
	if (! D2H_DYNAMIC_RINGID_VALID(pciedev, ring_id)) {
		PCI_ERROR(("%s: invalid ring id %u > %u\n", __FUNCTION__, ring_id,
			pciedev->max_d2h_rings));
		status = BCMPCIE_RING_ID_INVALID;
		goto send_resp;
	}
	PCI_ERROR(("Create d2h ringid %d ring_type %d, maxitems %d, len item %d\n",
		ltoh16(req->ring_id), ltoh16(req->ring_type),
		ltoh16(req->max_items), ltoh16(req->item_size)));
	PCI_ERROR(("Create d2h flags 0x%04x req_id 0x%04x, addrlow 0x%08x, addrhigh 0x%08x\n",
		ltoh32(req->flags), req->msg.request_id,
		req->haddr64.low_addr, req->haddr64.high_addr));

	switch (ltoh16(req->ring_type)) {
#ifdef BCM_PCAP
		case BCMPCIE_D2H_RING_TYPE_PCAP_CPL:
			status = pciedev_process_d2h_ring_create(pciedev,
				req, pciedev->pcap_cpl_ring);
			if (status != BCMPCIE_SUCCESS) {
				PCI_ERROR(("d2h_pcap_ring not allocated: %u\n", status));
				ASSERT(0);
			}
			pciedev->pcap_seqnum = D2H_EPOCH_INIT_VAL;
			pciedev->pcap_create_request_id = req->msg.request_id;
			PCI_ERROR(("*** d2h_pcap_ring create req successfully processed\n"));
			break;
#endif /* BCM_PCAP */
#ifdef BCM_HMO_EVENT_RING
		case BCMPCIE_D2H_RING_TYPE_HMO_EVENT_CPL:
			status = pciedev_process_d2h_ring_create(pciedev,
				req, pciedev->dtoh_hmoeventcpl);
			if (status != BCMPCIE_SUCCESS) {
				PCI_ERROR(("d2h_hmo_event_ring not allocated: %u\n", status));
				ASSERT(0);
			} else {
				/* HMO event specific: mark msgbuf_ring as initialized */
				MSGBUF_SET_INITED(pciedev->dtoh_hmoeventcpl, RING_INITED);
			}
			break;
#endif /* BCM_HMO_EVENT_RING */
		default:
			status = BCMPCIE_RING_TYPE_INVALID;
			break;
	}

send_resp:
	/* Prepare the response */
	bzero(&ctrl_cmplt, sizeof(ctrl_completion_item_t));
	resp = &ctrl_cmplt.d2h_ring_create_resp;

	resp->cmplt.status       = status;
	resp->cmplt.ring_id      = ring_id;
	resp->cmn_hdr.msg_type   = MSG_TYPE_D2H_RING_CREATE_CMPLT;
	resp->cmn_hdr.if_id      = req->msg.if_id;
	resp->cmn_hdr.request_id = req->msg.request_id;
	/* Add response to the local queue */
	pciedev_schedule_ctrl_cmplt(pciedev, &ctrl_cmplt);
}

/**
 * Process H2D ring create request from host
 * Routes to specific handlers based on ring type
 */
void
BCMPAGEABLEFN(pciedev_process_h2d_ring_create_request)(struct dngl_bus *pciedev, void *p)
{
	h2d_ring_create_req_t *req = (h2d_ring_create_req_t *)p;
	h2d_ring_create_response_t *resp;
	ctrl_completion_item_t ctrl_cmplt; /* To send the response */
	uint16 ring_id;
	uint32 status = 0;

	if (req == NULL) {
		/* FATAL ERROR should trap  */
		PCI_ERROR(("%s: req is NULL\n", __FUNCTION__));
		ASSERT(0);
		return;
	}

	ring_id = ltoh16(req->ring_id);

	/* validate the ring ID (actually, dma index) */
	if (! H2D_DYNAMIC_RINGID_VALID(pciedev, ring_id)) {
		status = BCMPCIE_RING_ID_INVALID;
		goto send_resp;
	}

	PCI_ERROR(("Create h2d ringid %d ring_type %d, maxitems %d, len item %d, flags 0x%04x\n",
		req->ring_id, req->ring_type, ltoh16(req->max_items), ltoh16(req->item_size),
		ltoh32(req->flags)));
	PCI_ERROR(("Create h2d addrlow 0x%08x, addrhigh 0x%08x, req_id 0x%04x\n",
		req->haddr64.low_addr, req->haddr64.high_addr, req->msg.request_id));

	switch (req->ring_type) {
#ifdef BCM_PCAP
		case BCMPCIE_H2D_RING_TYPE_PCAP_SUBMIT:
			status = pciedev_process_h2d_ring_create(pciedev, req,
				pciedev->pcap_submit_ring);
			if (status != BCMPCIE_SUCCESS) {
				PCI_ERROR(("error creating pcap submit ring\n"));
				ASSERT(0);
				break;
			}
			break;
#endif /* BCM_PCAP */
		default:
			status = BCMPCIE_RING_TYPE_INVALID;
			break;
	}

send_resp:
	/* Prepare the response */
	bzero(&ctrl_cmplt, sizeof(ctrl_completion_item_t));
	resp = &ctrl_cmplt.h2d_ring_create_resp;

	resp->cmplt.status       = status;
	resp->cmplt.flow_ring_id = ring_id;
	resp->cmn_hdr.msg_type   = MSG_TYPE_H2D_RING_CREATE_CMPLT;
	resp->cmn_hdr.if_id      = req->msg.if_id;
	resp->cmn_hdr.request_id = req->msg.request_id;
	/* Add response to the local queue */
	pciedev_schedule_ctrl_cmplt(pciedev, &ctrl_cmplt);
}

/**
 * Helper to setup a msgbuf_ring and attach a lcl_buf_pool. Used for common
 * rings and support info/debug rings, too.
 *
 * Individual buffers for the pool will be allocated during link phase, as the
 * work item size will be known then. see pciedev_msgbuf_link_pcie_ipc()
 */
int
BCMATTACHFN(pciedev_setup_msgbuf_lpool)(struct dngl_bus *pciedev,
	msgring_t *ring, uint16 ringid,
	uint8 bufcnt, uint8 item_cnt, uint16 fetch_limit,
	bool inusepool)
{
	uint16 size = 0;
	uint8 i = 0;
	lcl_buf_pool_t *buf_pool;

	if (ring == NULL)
		return BCME_ERROR;

	/* ringid is invalid (0) for dynamic rings: setup when the dyn ring is created later */
	ring->cmn.ringid = ringid;

#ifdef H2D_CHECK_SEQNUM
	ring->h2d_seqnum = H2D_EPOCH_INIT_VAL; /* Init epoch value */
#endif /* H2D_CHECK_SEQNUM */

	ring->work_item_fetch_limit = fetch_limit;

	/* allocate memory for a lcl_buf_pool and a list of lcl_buf */
	if (bufcnt) {
		size = sizeof(lcl_buf_pool_t) + (bufcnt * sizeof(lcl_buf_t));

		if (!(buf_pool = (lcl_buf_pool_t*) MALLOCZ(pciedev->osh, size))) {
			PCI_ERROR(("malloc msgbuf ring lcl_buf_pool failure\n"));
			PCIEDEV_MALLOC_ERR_INCR(pciedev);
			return BCME_NOMEM;
		}

		/* Initialize head/tail/free pointers */
		buf_pool->head = &(buf_pool->buf[0]);
		buf_pool->free = &(buf_pool->buf[0]);
		buf_pool->tail = &(buf_pool->buf[bufcnt - 1]);

		buf_pool->buf_cnt = bufcnt;
		buf_pool->item_cnt = item_cnt;

		/* Link up nodes */
		buf_pool->head->prv = NULL;
		buf_pool->tail->nxt = NULL;

		for (i = 1; i < bufcnt; i++) {
			buf_pool->buf[i - 1].nxt = &(buf_pool->buf[i]);
			buf_pool->buf[i].prv     = &(buf_pool->buf[i - 1]);
		}

		ring->buf_pool = buf_pool; /* common and info/dbg rings use lcl_buf */

		/* Initialize inuse pool */
		if (inusepool)
			pciedev_init_inuse_lclbuf_pool_t(pciedev, ring);
	}

	return BCME_OK;

} /* pciedev_setup_msgbuf_lpool */

/**
 * Cleanup resources allocated by pciedev_setup_msgbuf_lpool.
 *
 * If a msgbuf went through a link phase, then the buffers allocated to the pool
 * also need to be freed.
 */
void
pciedev_cleanup_msgbuf_lpool(struct dngl_bus *pciedev, msgring_t *ring)
{
	uint8 i = 0;
	lcl_buf_pool_t *buf_pool;

	if (ring == NULL) {
		PCI_TRACE(("pciedev_cleanup_msgbuf_lpool: ring is NULL\n"));
		return;
	}

	PCI_TRACE(("Cleanup msgbuf %s lcl_buf_pool\n", pciedev_ring_name(ring)));

	buf_pool = ring->buf_pool;

	if (buf_pool) {

		/* msgbuf_ring went through a link phase, free individual buffers */
		if (MSGBUF_INITED(ring)) {
			int buf_sz = buf_pool->item_cnt * MSGBUF_LEN(ring);

			for (i = 0; i < buf_pool->buf_cnt; i++) {
				if (buf_pool->buf[i].p) {
					MFREE(pciedev->osh, buf_pool->buf[i].p, buf_sz);
				}
			}
		}

		/* free up inuse buf buf_pool */
		pciedev_free_inuse_bufpool(pciedev, buf_pool);

		/* free up the buf_pool structure */
		MFREE(pciedev->osh, buf_pool,
			sizeof(lcl_buf_pool_t) + (buf_pool->buf_cnt * sizeof(lcl_buf_t)));
	}

	bzero(ring, sizeof(msgring_t));

} /* pciedev_cleanup_msgbuf_lpool */

/**
 * Once the host has datafilled the pcie_ipc_rings info for a ring, link the bus
 * layer msgbuf_ring to it. Since a msgring_t in dongle is directly
 * referencing the pcie_ipc_rings_mem, the linking is mostly in place.
 *
 * Here we only need to allocate the lcl buffers for the lcl_buf_pool.
 */
int
pciedev_msgbuf_link_pcie_ipc(struct dngl_bus *pciedev, msgring_t *ring)
{
	uint8 i = 0;
	lcl_buf_pool_t * pool;

	if ((MSGBUF_INITED(ring) == TRUE) || (ring->buf_pool == NULL)) {
		return BCME_OK;
	}

	if (HADDR64_IS_ZERO(MSGBUF_HADDR64(ring)))
	{
		PCI_ERROR(("ring: %s msgbuf_ring host base not inited\n",
			pciedev_ring_name(ring)));
		return BCME_BADARG;
	}

	pool = ring->buf_pool;
	for (i = 0; i < pool->buf_cnt; i++) {
		/* only freed in detach */
		pool->buf[i].p = /* uses the host provided work item_size */
			MALLOC_NOPERSIST(pciedev->osh, pool->item_cnt * MSGBUF_LEN(ring));
		if (pool->buf[i].p == NULL)
			goto err_out;
	}
	pool->availcnt = pool->buf_cnt;
	MSGBUF_SET_INITED(ring, RING_INITED);

	return BCME_OK;
err_out:
	for (i = 0; i < pool->buf_cnt; i++) {
		if (pool->buf[i].p)
		{
			MFREE(pciedev->osh, pool->buf[i].p, pool->item_cnt * MSGBUF_LEN(ring));
			pool->buf[i].p = NULL;
		}
	}
	return BCME_NOMEM;
} /* pciedev_msgbuf_link_pcie_ipc */

uint8
pciedev_dump_lclbuf_pool(msgring_t * ring)
{
	uint8 i = 0;
	lcl_buf_pool_t * pool = ring->buf_pool;

	PCI_ERROR(("Ring id: %s  ", pciedev_ring_name(ring)));

	if (pool) {
		PCI_ERROR(("Head %x tail %x free %x\n",
			(uint32)pool->head, (uint32)pool->tail, (uint32)pool->free));

		for (i = 0; i < pool->buf_cnt; i++) {
			PCI_ERROR(("buf %x, buf pkt %x, Nxt %x Prv %x\n",
				(uint32)&(pool->buf[i]), (uint32)pool->buf[i].p,
				(uint32)pool->buf[i].nxt, (uint32)pool->buf[i].prv));
		}
	} else {
		PCI_ERROR(("buf_pool is not used\n"));
	}
	return 0;

}

#ifdef PCIEDEV_DBG_LOCAL_POOL
void
pciedev_check_free_p(msgring_t * ring, lcl_buf_t *lcl_free, void *p, const char *caller)
{
	while (lcl_free != NULL) {
		if (lcl_free->p == p) {
			PCI_TRACE(("caller: %c%c%c%c: freeing",
				"up the same p again, %p\n",
				caller[0], caller[1], caller[2], caller[3], p));
			pciedev_dump_lclbuf_pool(ring);
		}
		lcl_free = lcl_free->nxt;
	}
}
#endif /* PCIEDEV_DBG_LOCAL_POOL */

/** Initialise inuse pool */
static void
BCMATTACHFN(pciedev_init_inuse_lclbuf_pool_t)(struct dngl_bus *pciedev, msgring_t *ring)
{
	inuse_lclbuf_pool_t * pool = NULL;
	uint16 size = 0;

	/* read/write pointer requires to allocate one element extra */
	/* read/write pointer mechanism has lower mem requirement than a linked list */
	uint8 bufcnt = ring->buf_pool->buf_cnt + 1;

	size = sizeof(inuse_lclbuf_pool_t) + bufcnt * sizeof(inuse_lcl_buf_t);
	pool = MALLOCZ(pciedev->osh, size);
	if (pool == NULL) {
		PCI_ERROR(("Could not allocate pool\n"));
		PCIEDEV_MALLOC_ERR_INCR(pciedev);
		return;
	}
	PCI_TRACE(("ring %s : bufcnt %d size %d\n",
		pciedev_ring_name(ring), bufcnt, size));

	/* initialise depth */
	pool->depth = bufcnt;

	/* pool inited */
	pool->inited = 1;

	ring->buf_pool->inuse_pool = pool;
}

/** Free up inuse pool info */
static void
BCMATTACHFN(pciedev_free_inuse_bufpool)(struct dngl_bus *pciedev, lcl_buf_pool_t * bufpool)
{
	inuse_lclbuf_pool_t * inuse = bufpool->inuse_pool;
	uint16 size = 0;
	uint8 bufcnt = bufpool->buf_cnt + 1;

	size = sizeof(inuse_lclbuf_pool_t) + bufcnt * sizeof(inuse_lcl_buf_t);
	if (inuse)
		MFREE(pciedev->osh, inuse, size);
}

/**
 * called when a new control message from the host (in parameter 'p') is available in device memory
 * External function declarations add here temporarily. Will handle them in the next steps.
 */
void pciedev_h2d_mb_data_process(struct dngl_bus *pciedev, uint32 mb_data);

/**
 * H2D direction. The 'pciedev' device contains multiple (local) message rings. When a message from
 * the host needs to be (DMA) transferred into local memory, local memory first has to be reserved,
 * after which the host address on which the message resides needs to be determined, so the caller
 * can subsequently program DMA with that address.
 *
 * Returns lower 32 bits of host address of msgbuf to be read from (why is it not a 64 bit
 *     address?)
 *
 * @param[in/out] ring          local ring
 * @param[out]    available_len length in [bytes]
 * @param[in]     max_len       length in [bytes], ignored if '0', suppress related.
 */
void*
pciedev_get_msgbuf_host_addr(struct dngl_bus *pciedev, msgring_cmn_t *cmn,
	uint16 *available_len, uint16 max_len, uint16 availcnt)
{
	uint16 depth;
	uint16 msglen;
	void *ret_addr = NULL;	/**< host address, not dongle address */
	msgring_t *ring = (msgring_t *)cmn;

	/* If buffer is available, restrict to the limit (if the limit is set).
	* This should ensure that we fetch only one item at a time for control
	*/
	if (availcnt && !max_len) {
		if (ring == pciedev->htod_ctrl ||
#ifdef BCM_PCAP
			ring == pciedev->pcap_submit_ring ||
#endif
			FALSE) {
			/*
			 * Only the H2D non-flowring msgbuf rings need to be checked
			 */
			if (ring->work_item_fetch_limit != PCIEDEV_WORK_ITEM_FETCH_NO_LIMIT) {
				availcnt = ring->work_item_fetch_limit;
				ring->work_item_fetch_limit = PCIEDEV_WORK_ITEM_FETCH_HOLD;
			}
		}
	}

	depth = MSGBUF_MAX(ring);
	msglen = MSGBUF_LEN(ring);

	/* First check if there is any (message) space available in the local message ring */
#ifdef PCIE_HBQD
	*available_len = READ_AVAIL_SPACE(cmn->wr_ptr->idx, cmn->fetch_ptr, depth);
#else
	*available_len = READ_AVAIL_SPACE(*cmn->wr_ptr, cmn->fetch_ptr, depth);
#endif
	if (*available_len == 0) {
		PCI_TRACE(("pciedev_get_msgbuf_host_addr: no space in local ring\n"));
		return NULL;
	}

	if (max_len) {
		max_len = max_len / msglen;
		*available_len = MIN(MIN(*available_len, availcnt), max_len);
	} else {
		/* both message ring and buffer pool must have space available */
		*available_len = MIN(*available_len, availcnt);
	}
	ASSERT(*available_len <= depth);

	/*
	 * We don't do dma on wrapped around space. Instead do it in two steps where you read end
	 * region first followed by top region.
	 *
	 * Structure 'ring' contains a host address, which for the common rings was written by the
	 * host directly into device memory, and for flow rings by the 'flow ring create' message.
	 */
	ret_addr = (uint8*)(MSGBUF_BASE(ring)) + (cmn->fetch_ptr * msglen);

	/*
	 * Please note that we do not update the read pointer here. Only read pending pointer is
	 * updated, so that next reader knows where to read data from. Read pointer can only be
	 * updated when the read is complete.
	 */
	if ((cmn->fetch_ptr + *available_len) >= depth)
		cmn->fetch_ptr = 0;
	else
		cmn->fetch_ptr += *available_len;

	ASSERT(cmn->fetch_ptr < depth);

	/* Make it byte count rather than index count */
	*available_len = *available_len * msglen;

	return ret_addr; /* return *host* address */
} /* pciedev_get_msgbuf_host_addr */

/**
 * Called on receiving 'rx buf post' message from the host. Takes one buffer from the pool and
 * assigns it to pool->ready.
 */
static int
pciedev_host_dma_buf_pool_add(struct dngl_bus *pciedev, host_dma_buf_pool_t *pool,
	haddr64_t *addr, uint32 pktid, uint16 len)
{
	host_dma_buf_t *hdma_free;

	if (pool->free == NULL) {
		PCI_ERROR(("Error adding a host buffer to pool\n"));
		return BCME_NOMEM;
	}

	/* Check if host has posted more than FW can handle */
	if (pool->ready_cnt >= pool->max) {
		PCI_ERROR(("Error: Host posted more than max. buffers\n"));
		return BCME_ERROR;
	}

	hdma_free = pool->free;
	pool->free = hdma_free->next;

	hdma_free->buf_addr.low_addr = addr->low_addr;
	hdma_free->buf_addr.high_addr = addr->high_addr;

	BCMPCIE_IPC_HPA_TEST(pciedev, pktid,
		BCMPCIE_IPC_PATH_CONTROL, BCMPCIE_IPC_TRANS_REQUEST);

	hdma_free->pktid = pktid;
	hdma_free->len = len;
	hdma_free->next = pool->ready;

	pool->ready = hdma_free;
	pool->ready_cnt++;

	PCI_INFORM(("pktid 0x%08x, len %d, buffer (0x%08x:0x%08x)\n", pktid,
		len, hdma_free->buf_addr.high_addr, hdma_free->buf_addr.low_addr));
	return BCME_OK;
}

/**
 * Called on sending 'iotcl complete' or 'event' message to the host. Is the inverse operation of
 * pciedev_host_dma_buf_pool_add().
 *
 * @param[in]  ready  DMA buffer that was received. Its properties are copied.
 */
static bool
pciedev_host_dma_buf_pool_get(host_dma_buf_pool_t *pool, host_dma_buf_t *ready)
{
	host_dma_buf_t *local;

	PCI_TRACE(("pciedev_host_dma_buf_pool_get:"));
	PCI_TRACE(("pool %x, ready is %x\n", (uint32)pool, (uint32)pool->ready));
	if (pool->ready == NULL) {
		return FALSE;
	}

	local = pool->ready;
	pool->ready = local->next;

	bcopy(local, ready, sizeof(host_dma_buf_t));

	local->next = pool->free;
	pool->free = local;
	pool->ready_cnt--;

	return TRUE;
}

/**
 * @param[in] max   Max number of buffers
 */
static host_dma_buf_pool_t *
BCMATTACHFN(pciedev_init_host_dma_buf_pool)(struct dngl_bus *pciedev, uint16 max)
{
	host_dma_buf_pool_t *pool;
	host_dma_buf_t *hdma_free;
	uint32 alloc_size = 0;
	uint i;

	if (max == 0) {
		PCI_TRACE(("%s (no. of pool:%d)\n", __FUNCTION__, max));
		return NULL;
	}

	alloc_size = sizeof(host_dma_buf_pool_t) + (max * sizeof(host_dma_buf_t));

	pool = (host_dma_buf_pool_t *)MALLOCZ(pciedev->osh, alloc_size);
	if (pool == NULL) {
		PCI_ERROR(("%s: malloc failed\n", __FUNCTION__));
		PCIEDEV_MALLOC_ERR_INCR(pciedev);
		return NULL;
	}

	pool->max = max;
	/* set up descs */
	hdma_free = (host_dma_buf_t *)&pool->pool_array[0];

	pool->ready = NULL;
	pool->free = hdma_free;

	for (i = 0; i < (pool->max - 1); i++) {
		hdma_free->next = (hdma_free + 1);
		hdma_free = hdma_free+1;
	}

	hdma_free->next = NULL;

	return pool;
}

/* Dump the dma host buf in the attach time */
static const char BCMATTACHDATA(rstr_eventpool)[]     = "eventpool";
static const char BCMATTACHDATA(rstr_ioctlresp)[]     = "ioctlresp";

static void
BCMATTACHFN(pciedev_dump_hostbuf_pool)(const char *name, host_dma_buf_pool_t *pool)
{
	uint32 i = 0;
	host_dma_buf_t *hdma_free;

	PCI_TRACE(("Pool name %c%c%c%c pool max: %d,  free 0x%x, ready %x\n",
		name[0], name[1], name[2], name[3], pool->max,
		(uint32)pool->free, (uint32)pool->ready));
	hdma_free = pool->free;
	while (hdma_free) {
		i++;
		PCI_TRACE(("free[%d] cur:%x\n", i, (uint32) hdma_free));
		hdma_free = hdma_free->next;
	}
	hdma_free = pool->ready;
	i = 0;
	while (hdma_free) {
		i++;
		PCI_TRACE(("ready[%d] cur: %x\n", i, (uint32) hdma_free));
		hdma_free = hdma_free->next;
	}
}

/* Setup host_dma_buf_pool for pciedev->event_pool and pciedev->ioctl_resp_pool */
static const char BCMATTACHDATA(rstr_event_pool_max)[] = "event_pool_max";

void
BCMATTACHFN(pciedev_cleanup_host_dma_buf_pool)(struct dngl_bus *pciedev)
{
	uint32 alloc_size;

	if (pciedev->event_pool) {
		alloc_size = sizeof(host_dma_buf_pool_t) +
			(pciedev->event_pool_max * sizeof(host_dma_buf_t));
		MFREE(pciedev->osh, pciedev->event_pool, alloc_size);
		pciedev->event_pool = NULL;
	}

	if (pciedev->ioctl_resp_pool) {
		alloc_size = sizeof(host_dma_buf_pool_t) +
			(PCIEDEV_IOCTRESP_BUFPOOL_MAX * sizeof(host_dma_buf_t));
		MFREE(pciedev->osh, pciedev->ioctl_resp_pool, alloc_size);
		pciedev->ioctl_resp_pool = NULL;
	}
}

int
BCMATTACHFN(pciedev_setup_host_dma_buf_pool)(struct dngl_bus *pciedev)
{
	int ret = 0;

	pciedev->event_pool_max = PCIEDEV_EVENT_BUFPOOL_MAX;

	if (getvar(NULL, rstr_event_pool_max) != NULL) {
		pciedev->event_pool_max =  getintvar(NULL, rstr_event_pool_max);
	}
	/* setup event and IOCTL resp buffer pools */
	pciedev->event_pool = pciedev_init_host_dma_buf_pool(pciedev,
		pciedev->event_pool_max);
	if (pciedev->event_pool == NULL) {
		ret = PCIE_ERROR3;
		goto fail;
	}
	pciedev->ioctl_resp_pool = pciedev_init_host_dma_buf_pool(pciedev,
		PCIEDEV_IOCTRESP_BUFPOOL_MAX);
	if (pciedev->ioctl_resp_pool == NULL) {
		ret = PCIE_ERROR4;
		goto fail;
	}

	pciedev_dump_hostbuf_pool(rstr_eventpool, pciedev->event_pool);
	pciedev_dump_hostbuf_pool(rstr_ioctlresp, pciedev->ioctl_resp_pool);

	return BCME_OK;
fail:
	pciedev_setup_host_dma_buf_pool(pciedev);
	return ret;
}

/** Called on receiving a 'buffer post' message from the host for IOCTL or event */
static int
pciedev_rxbufpost_msg(struct dngl_bus *pciedev, void *p, host_dma_buf_pool_t *pool)
{
	ioctl_resp_evt_buf_post_msg_t *post;
	int ret_val;

	post = (ioctl_resp_evt_buf_post_msg_t *)p;

	/* Check the case where the host could be posting more than we could hold */
	/* This check is in pciedev_host_dma_buf_pool_add */
	ret_val = pciedev_host_dma_buf_pool_add(pciedev, pool, &post->host_buf_addr,
		post->cmn_hdr.request_id, post->host_buf_len);

	return (ret_val == BCME_OK) ? TRUE : FALSE;
}

/* htod_ctrl and dtoh_ctrlresp functions */
static void
pciedev_ctrl_resp_q_idx_upd(struct dngl_bus *pciedev, uint8 idx_type)
{
	pciedev_ctrl_resp_q_t *resp_q = pciedev->ctrl_resp_q;

	if (idx_type == PCIEDEV_CTRL_RESP_Q_WR_IDX) {
		resp_q->w_indx = (resp_q->w_indx + 1) % pciedev->tunables[MAXCTRLCPL];
	}
	else {
		resp_q->r_indx = (resp_q->r_indx + 1) % pciedev->tunables[MAXCTRLCPL];
	}
	if (resp_q->w_indx != resp_q->r_indx)
		SET_RXCTLRESP_PENDING(pciedev);
	else
		CLR_RXCTLRESP_PENDING(pciedev);
}

pciedev_ctrl_resp_q_t *
BCMATTACHFN(pciedev_setup_ctrl_resp_q)(struct dngl_bus *pciedev, uint8 item_cnt)
{
	pciedev_ctrl_resp_q_t * ctrl_resp_q;
	if (!(ctrl_resp_q =
		MALLOCZ(pciedev->osh, sizeof(pciedev_ctrl_resp_q_t)))) {
		PCI_ERROR(("Cmplt queue failed\n"));
		return NULL;
	}

	if (!(ctrl_resp_q->response = (ctrl_completion_item_t *) MALLOCZ(pciedev->osh,
		(sizeof(ctrl_completion_item_t) * item_cnt)))) {
		PCI_ERROR(("response information of cmplt queue failed\n"));
		MFREE(pciedev->osh, ctrl_resp_q, sizeof(pciedev_ctrl_resp_q_t));
		return NULL;
	}
	ctrl_resp_q->depth = item_cnt;
	return ctrl_resp_q;
}

bool
pciedev_sched_msgbuf_intr_process_worklet_fn(void *cbdata)
{
	struct dngl_bus *pciedev = (struct dngl_bus*)cbdata;

	pciedev_msgbuf_intr_process(pciedev);

	/* Don't reschedule */
	return FALSE;
}

void
pciedev_process_ioctl_done(struct dngl_bus *pciedev)
{
	if (pciedev->ioctl_lock) {
		pciedev->ioctl_lock = FALSE;
		CLR_IOCTL_LOCK(pciedev);
		PCI_TRACE(("pciedev_process_ioctl_done: Ioctl Lock Released!\n"));
	} else {
		PCI_ERROR(("pciedev_process_ioctl_done:"
			"Somehow ioctl lock is already released here?!\n"));
	}

	if (pciedev->ioctl_pktptr) {
		PKTFREE(pciedev->osh, pciedev->ioctl_pktptr, FALSE);
	}
	pciedev->ioctl_pktptr = NULL;
	CLR_IOCTLREQ_PENDING(pciedev);
	/* There might be msgs waiting in the msgbufs.
	 * Trigger processing.
	 */
	worklet_schedule(pciedev->delayed_msgbuf_intr_worklet);
}

/** D2H transfers for message packets */
uint8
pciedev_bme_xmit_msgbuf_packet(struct dngl_bus *pciedev, void *buf,
	uint8 msg_type, uint16 msglen, msgring_t *ring)
{
	ret_buf_t ret_buf = { .low_addr = 0, .high_addr = 0};
	uint8 current_phase = MSGBUF_CURPHASE(ring);
	void *p;

#if defined(SBTOPCIE_INDICES)
	/* Update host read pointer before trying to post */
	if (MSGBUF_CHECK_NOWRITE_SPACE(ring) && pciedev->dmaindex_d2h_rd.inited) {
		pciedev_sync_dmaindex_d2h_rd(pciedev, ring);
	}
#endif

	/* get ring space from d2h ring */
	ret_buf.low_addr = (uint32)pciedev_get_ring_space(pciedev, ring, msglen);

	if (ret_buf.low_addr == NULL) {
		PCI_ERROR(("%s::ring name: %s: DTOH ring not available\n",
			__FUNCTION__, pciedev_ring_name(ring)));
		return FALSE;
	}
	ret_buf.high_addr = HADDR64_HI(MSGBUF_HADDR64(ring));

	/* Allocate lcl buf for dtoh_ctrlcpl ring */
	if (ring == pciedev->dtoh_ctrlcpl ||
#if defined(BCM_PCAP)
		ring == pciedev->pcap_cpl_ring ||
#endif
		FALSE) {
		if ((p = pciedev_lclpool_alloc_lclbuf(ring)) == NULL) {
			PCI_ERROR(("%s::%s: lclbuf alloc failed\n",
				__FUNCTION__, pciedev_ring_name(ring)));
			return FALSE;
		}
		/* Cannot be failed */
		(void)memcpy_s(p, msglen, buf, msglen);
	}
	else {
		PCI_ERROR(("%s::ring name: %s should not reach here!\n",
			__FUNCTION__, pciedev_ring_name(ring)));
		ASSERT(0);
		return FALSE;
	}

	/* Only D2H rings supporting Legacy message formats have a cmn_msg_hdr_t */
	if (MSGBUF_ITEM_TYPE(ring) == MSGBUF_WI_LEGACY)
	{
		cmn_msg_hdr_t *msg = (cmn_msg_hdr_t *)p;

		/* Inject the phase bit into flags in cmn_msg_hdr_t
		 * queued MSG_TYPE_RX_CMPLT and MSG_TYPE_TX_STATUS
		 * have the phase bit set already
		 */
		msg->flags &= ~BCMPCIE_CMNHDR_FLAGS_PHASE_BIT;
		if (current_phase) {
			msg->flags |= BCMPCIE_CMNHDR_FLAGS_PHASE_BIT;
		}

#if defined(PCIE_M2M_D2H_SYNC)
		if (msg_type == MSG_TYPE_TX_STATUS) {
			PCIE_M2M_D2H_SYNC_MARKER_REPLACE((host_txbuf_cmpl_t *)p,
				MSGBUF_LEN(ring));
		} else if (msg_type == MSG_TYPE_RX_CMPLT) {
			PCIE_M2M_D2H_SYNC_MARKER_REPLACE((host_rxbuf_cmpl_t *)p,
				MSGBUF_LEN(ring));
		} else if (msg_type == MSG_TYPE_INFO_BUF_CMPLT) {
			PCIE_M2M_D2H_SYNC_MARKER_INSERT((info_buf_resp_t *)p,
				MSGBUF_LEN(ring), pciedev->info_buf_compl_epoch);
		} else if (msg_type == MSG_TYPE_PCAP_CMPLT) {
			PCIE_M2M_D2H_SYNC_MARKER_REPLACE((pcap_cpl_awi64_t *)p,
				MSGBUF_LEN(ring));
		} else {
			PCIE_M2M_D2H_SYNC_MARKER_INSERT((ctrl_compl_msg_t *)p,
				MSGBUF_LEN(ring), pciedev->ctrl_compl_epoch);
		}
#endif /* PCIE_M2M_D2H_SYNC */
	}

	pciedev_d2h_cpl_bme_xfer(pciedev, &ret_buf, p, msglen);
	pciedev_ring_bme_update_writeptr(pciedev, ring, msglen);

	/* free local message space */
	pciedev_lclpool_free_lclbuf(ring, p);

	if (ring == pciedev->dtoh_ctrlcpl &&
		msg_type == MSG_TYPE_IOCTL_CMPLT) {
		pciedev_process_ioctl_done(pciedev);
	}

	/*
	 * Update IPC Data
	 */
	pciedev->metrics->num_completions++;

	/* Change the phase bit here... */
	if (ring->cmn.wr_pending == 0) {
		MSGBUF_SET_CURPHASE(ring, ~current_phase);
		PCI_TRACE(("ring name:  DtoH flipping the phase from 0x%02x to 0x%02x\n",
			current_phase, MSGBUF_CURPHASE(ring)));
	}

	return TRUE;
} /* pciedev_bme_xmit_msgbuf_packet */

int
pciedev_process_ctrl_cmplt(struct dngl_bus *pciedev)
{
	pciedev_ctrl_resp_q_t *resp_q = pciedev->ctrl_resp_q;
	msgring_t *ring = pciedev->dtoh_ctrlcpl;
	void *resp;
	uint8 r_indx = resp_q->r_indx;

	if (IS_RING_SPACE_EMPTY(resp_q->r_indx, resp_q->w_indx, resp_q->depth)) {
		/* Should not come here */
		PCI_PRINT(("ctrl resp queue empty..so return\n"));
		resp_q->scheduled_empty++;
		return BCME_OK;
	}

	/* Check for available entries in D2H Ctrl Cmplt */
	if (MSGBUF_WRITE_SPACE_AVAIL(ring) < 1) {
		resp_q->ring_space_lack_cnt++;
		PCI_TRACE(("Ring: d2hc space not available\n"));
		return BCME_ERROR;
	}

	resp = &(resp_q->response[r_indx].ctrl_response);

	/* submit it to d2h contrl submission ring */
	if (!pciedev_bme_xmit_msgbuf_packet(pciedev, resp,
	        ((cmn_msg_hdr_t*)resp)->msg_type, MSGBUF_LEN(ring), ring))
	{
		/* find a way to submit local ring buffer back to pool */
		resp_q->dma_problem_cnt++;
		PCI_ERROR(("Ring: d2hc xmit message failed: Not handled now\n"));
		return BCME_ERROR;
	}

	pciedev_ctrl_resp_q_idx_upd(pciedev, PCIEDEV_CTRL_RESP_Q_RD_IDX);

	/* Now that we one space in ctrl_resp_q
	 * clear out pending flring responses (delete or flush)
	 * It's a biggy back bonus
	 */
	if ((resp_q->num_flow_ring_delete_resp_pend) ||
		(resp_q->num_flow_ring_flush_resp_pend)) {
			pciedev_flush_flowrings_pend_resp(pciedev);
	}

	/* If we have more than (PCIEDEV_CNTRL_CMPLT_Q_IOCTL_ENTRY +
	 * PCIEDEV_CNTRL_CMPLT_Q_STATUS_ENTRY) entries available,
	 * then we can accept new ctrl messages
	 */
	if (WRITE_SPACE_AVAIL(resp_q->r_indx, resp_q->w_indx, resp_q->depth) >
		(PCIEDEV_CNTRL_CMPLT_Q_IOCTL_ENTRY + PCIEDEV_CNTRL_CMPLT_Q_STATUS_ENTRY)) {
			pciedev->ctrl_resp_q->status &= ~CTRL_RESP_Q_FULL;
	}

	return BCME_OK;
}

bool
pciedev_sched_ctrl_resp_process_worklet_fn(void *cbdata)
{
	struct dngl_bus *pciedev = (struct dngl_bus*)cbdata;

	while (IS_RXCTLRESP_PENDING(pciedev)) {
		if (pciedev_process_ctrl_cmplt(pciedev) != BCME_OK) {
			/* D2H ctrl ring stalled / xmit failed: reschedule, don't spin */
			return TRUE;
		}
	}

	/* Don't reschedule */
	return FALSE;
}

static int
pciedev_tx_ioctl_pyld(struct dngl_bus *pciedev, void *p, ret_buf_t *ret_buf,
	uint16 data_len, uint8 msgtype)
{
	void *buf;

	buf = pciedev->ioct_resp_buf ? pciedev->ioct_resp_buf : PKTDATA(pciedev->osh, p);
	pciedev_d2h_cpl_bme_xfer(pciedev, ret_buf, buf, data_len);
	/* IOCTL Payload free is handled in pciedev_process_ioctl_done */

	return TRUE;
}

/**
 * Sends an 'ioctl completion' message to the host. At this point all the resources needed should be
 * available, this call can't fail..
 */
void
pciedev_send_ioctl_completion(struct dngl_bus *pciedev)
{
	host_dma_buf_t hostbuf;
	ioctl_comp_resp_msg_t *ioct_resp;
	uint16  msglen;
	ret_buf_t haddr;

	void *p = pciedev->ioctl_cmplt_p;
	pciedev_ctrl_resp_q_t *resp_q = pciedev->ctrl_resp_q;
	uint8 w_indx = resp_q->w_indx;

	if ((p == NULL) || !IS_IOCTLRESP_PENDING(pciedev)) {
		PCI_INFORM(("pciedev_send_ioctl_completion: p is 0x%p, pending 0x%04x\n",
			p, pciedev->active_pending));
		return;
	}

	/* If IOCTL Completion needs payload to be DMA'ed
	 * Check for DMA Descriptors for the payload
	 */
	msglen = ((ioctl_comp_resp_msg_t *)PKTDATA(pciedev->osh, p))->resp_len;

	if (!WRITE_SPACE_AVAIL(resp_q->r_indx, resp_q->w_indx, resp_q->depth)) {
		/* This should NOT happen for IOCTL COMPLETIONs
		 * For IOCTL ACK and COMPLETION there is
		 * space reserved
		 */
		pciedev->ctrl_resp_q->ctrl_resp_q_full++;
		TRAP_DUE_DMA_RESOURCES(("Cannot send ioctl cmplt: Ring cmplt q full\n"));
		return;
	}

	ioct_resp = (ioctl_comp_resp_msg_t *)&(resp_q->response[w_indx].ioctl_resp);
	bzero(ioct_resp, sizeof(ctrl_completion_item_t));

	/* Separate out cmplt message and ioct response
	 * and copy the work-item into local queue
	 */
	bcopy(PKTDATA(pciedev->osh, p), (void *)ioct_resp, sizeof(ioctl_comp_resp_msg_t));
	PKTPULL(pciedev->osh, p, sizeof(ioctl_comp_resp_msg_t));

	ioct_resp->cmn_hdr.msg_type = MSG_TYPE_IOCTL_CMPLT;
	/* ioctl complete msgbuf is ready to be sent. But, we cannot send */
	/* it out till the ioctl payload has been scheduled for DMA. */
	if (pciedev_host_dma_buf_pool_get(pciedev->ioctl_resp_pool, &hostbuf) == FALSE) {
		TRAP_DUE_DMA_RESOURCES(("IOCTL resp pool not available\n"));
		return;
	}
	BCMPCIE_IPC_HPA_TEST(pciedev, hostbuf.pktid,
		BCMPCIE_IPC_PATH_CONTROL, BCMPCIE_IPC_TRANS_RESPONSE);
	ioct_resp->cmn_hdr.request_id = hostbuf.pktid;
	pciedev_ctrl_resp_q_idx_upd(pciedev, PCIEDEV_CTRL_RESP_Q_WR_IDX);
	if (msglen != 0) {
		haddr.low_addr = hostbuf.buf_addr.low_addr;
		haddr.high_addr = hostbuf.buf_addr.high_addr;
		msglen = MIN(msglen, hostbuf.len);
		if (ioct_resp->resp_len > msglen) {
			PCI_ERROR(("resp len %d, host buffer size %d\n",
				ioct_resp->resp_len, msglen));
			ioct_resp->resp_len = msglen;
		}
		pciedev_tx_ioctl_pyld(pciedev, p, &haddr, msglen, MSG_TYPE_IOCT_PYLD);
	}
	/* Payload and completion are guaranteed to be sent */
	pciedev->last_trans_id = ltoh16(ioct_resp->trans_id);
	pciedev->ioctl_cmplt_p = NULL;
	CLR_IOCTLRESP_PENDING(pciedev);

	/* Call pciedev_sched_ctrl_resp_process_worklet_fn in another worklet */
	worklet_schedule(pciedev->ctrl_resp_worklet);

	if (pciedev->ipc_data_supported)
		pciedev->ipc_data->last_ioctl_compl_time = OSL_SYSUPTIME();

	return;
} /* pciedev_send_ioctl_completion */

/**
 * dngl_ctrldispatch
 *     dngl_proto_ops::proto_ctrldispatch_fn (msgbuf_proto_ctrldispatch)
 *         msgbuf_ioctl_resp_fwd_to_host
 *             bus_ops::sendctl (pciedev_send_ioctl_completion)
 */
void
pciedev_bus_sendctl(struct dngl_bus *pciedev, void *p)
{
	/* only thing goes this way are the IOCTL completions */
	if (IS_IOCTLRESP_PENDING(pciedev)) {
		PCI_PRINT(("something is seriously wrong, ioctl ptr is %p\n",
			pciedev->ioctl_cmplt_p));
	}
	pciedev->ioctl_cmplt_p = p;
	SET_IOCTLRESP_PENDING(pciedev);
	pciedev_send_ioctl_completion(pciedev);
}

int
pciedev_schedule_ctrl_cmplt(struct dngl_bus *pciedev, ctrl_completion_item_t *ctrl_cmplt)
{
	pciedev_ctrl_resp_q_t *resp_q = pciedev->ctrl_resp_q;
	cmn_msg_hdr_t *msg_hdr = (cmn_msg_hdr_t *)(ctrl_cmplt->ctrl_response);

	uint8 w_indx = resp_q->w_indx;
	uint8 wr_space_avail;

	if (IS_RING_SPACE_FULL(resp_q->r_indx, resp_q->w_indx, resp_q->depth)) {
		/* Should NOT come here! */
		TRAP_DUE_DMA_RESOURCES(("Ctrl cmplt q full\n"));
	}

	/* PCIEDEV_CNTRL_CMPLT_Q_IOCTL_ENTRY (2) entries reserved for IOCTLs
	 * PCIEDEV_CNTRL_CMPLT_Q_STATUS_ENTRY (1) is reserved for general status
	 * messages
	 * If not enough space in the local queue:
	 * MSG_TYPE_FLOW_RING_CREATE_CMPLT and MSG_TYPE_RING_STATUS are not retried.
	 * Hence Trap.
	 * MSG_TYPE_FLOW_RING_DELETE_CMPLT and MSG_TYPE_FLOW_RING_FLUSH_CMPLT are retried
	 * Hence return BCME_ERROR
	 * MSG_TYPE_GEN_STATUS is not retried but has one space reserved
	 * Hence Trap
	 */
	wr_space_avail = WRITE_SPACE_AVAIL(resp_q->r_indx, resp_q->w_indx, resp_q->depth);
	switch (msg_hdr->msg_type) {
		case MSG_TYPE_FLOW_RING_CREATE_CMPLT:
		case MSG_TYPE_D2H_RING_CREATE_CMPLT:
		case MSG_TYPE_H2D_RING_CREATE_CMPLT:
		case MSG_TYPE_D2H_RING_DELETE_CMPLT:
		case MSG_TYPE_H2D_RING_DELETE_CMPLT:
		case MSG_TYPE_RING_STATUS:
			if (wr_space_avail <= (PCIEDEV_CNTRL_CMPLT_Q_IOCTL_ENTRY +
				PCIEDEV_CNTRL_CMPLT_Q_STATUS_ENTRY)) {
					pciedev->ctrl_resp_q->ctrl_resp_q_full++;
					TRAP_DUE_DMA_RESOURCES(("Cannot send msg type %d:"
						" Ring cmplt q full\n", msg_hdr->msg_type));
			}
			break;
		case MSG_TYPE_FLOW_RING_DELETE_CMPLT:
		case MSG_TYPE_FLOW_RING_FLUSH_CMPLT:
		case MSG_TYPE_D2H_MAILBOX_DATA:
		case MSG_TYPE_PCAP_D11PKT_RESP:
		case MSG_TYPE_WCM_META:
			if (wr_space_avail <= (PCIEDEV_CNTRL_CMPLT_Q_IOCTL_ENTRY +
				PCIEDEV_CNTRL_CMPLT_Q_STATUS_ENTRY)) {
					pciedev->ctrl_resp_q->ctrl_resp_q_full++;
					PCI_ERROR(("Cannot send msg type %d: Ring cmplt q full\n",
						msg_hdr->msg_type));
					return BCME_ERROR;
				}
			break;
		case MSG_TYPE_GEN_STATUS:
			if (wr_space_avail <= PCIEDEV_CNTRL_CMPLT_Q_IOCTL_ENTRY) {
				pciedev->ctrl_resp_q->ctrl_resp_q_full++;
				TRAP_DUE_DMA_RESOURCES(("Cannot send msg type %d:"
					" Ring cmplt q full\n", msg_hdr->msg_type));
			}
			break;
		default:
			PCI_ERROR(("Wrong message type\n"));
			ASSERT(0);
			break;
	}
	/* Copy the info into a local queue */
	memcpy(&(resp_q->response[w_indx].ctrl_response),
		(void *)(ctrl_cmplt->ctrl_response), sizeof(ctrl_completion_item_t));
	pciedev_ctrl_resp_q_idx_upd(pciedev, PCIEDEV_CTRL_RESP_Q_WR_IDX);

	/* Call pciedev_sched_ctrl_resp_process_worklet_fn in another worklet */
	worklet_schedule(pciedev->ctrl_resp_worklet);

	return BCME_OK;
}

/** notify the host of a problem (generally on the 'control submit' message ring) */
static void
pciedev_send_general_status(struct dngl_bus *pciedev, uint16 ring_id, uint32 status, uint32 req_id)
{
	ctrl_completion_item_t ctrl_cmplt;

	/* Copy the message into the local queue
	 * and send after making sure resources are available
	 */
	memset(&ctrl_cmplt, 0, sizeof(ctrl_completion_item_t));
	ctrl_cmplt.pcie_gen_status.compl_hdr.status = status;
	ctrl_cmplt.pcie_gen_status.compl_hdr.flow_ring_id = ring_id;
	ctrl_cmplt.pcie_gen_status.cmn_hdr.msg_type = MSG_TYPE_GEN_STATUS;
	ctrl_cmplt.pcie_gen_status.cmn_hdr.request_id = req_id;

	/* If this fails due to lack of space in the queue,
	 * FW traps in pciedev_schedule_ctrl_cmplt.
	 */
	(void)pciedev_schedule_ctrl_cmplt(pciedev, &ctrl_cmplt);
}

/** notify the host of a problem (generally when host message could not be parsed) */
static void
pciedev_send_ring_status(struct dngl_bus *pciedev, uint16 w_idx, uint32 req_id, uint32 status,
	uint16 ring_id)
{
	ctrl_completion_item_t ctrl_cmplt;

	/* Copy the message into the local queue
	 * and send after making sure resources are available
	 */
	memset(&ctrl_cmplt, 0, sizeof(ctrl_completion_item_t));
	ctrl_cmplt.pcie_ring_status.write_idx = w_idx;
	ctrl_cmplt.pcie_ring_status.compl_hdr.status = status;
	ctrl_cmplt.pcie_ring_status.compl_hdr.flow_ring_id = ring_id;
	ctrl_cmplt.pcie_ring_status.cmn_hdr.msg_type = MSG_TYPE_RING_STATUS;
	ctrl_cmplt.pcie_ring_status.cmn_hdr.request_id = req_id;

	/* If this fails due to lack of space in the queue,
	 * FW traps in pciedev_schedule_ctrl_cmplt.
	 */
	(void)pciedev_schedule_ctrl_cmplt(pciedev, &ctrl_cmplt);
}

/** notify host that an IOTCL has been received in device memory */
static void
pciedev_send_ioctlack(struct dngl_bus *pciedev, uint16 status)
{
	ioctl_req_msg_t *ioct_rqst;
	ioctl_req_ack_msg_t *ioctl_ack;
	pciedev_ctrl_resp_q_t *resp_q = pciedev->ctrl_resp_q;
	uint8 w_indx = resp_q->w_indx;

	if (IS_RING_SPACE_FULL(resp_q->r_indx, resp_q->w_indx, resp_q->depth)) {
		/* This should NOT happen for IOCTL ACK
		 * for IOCTL ACK and Completion there is
		 * space reserved
		 */
		pciedev->ctrl_resp_q->ctrl_resp_q_full++;
		TRAP_DUE_DMA_RESOURCES(("Cannot send ioctl_ack: Ring cmplt q full\n"));
	}

	ioct_rqst = (ioctl_req_msg_t*)PKTDATA(pciedev->osh, pciedev->ioctl_pktptr);
	/* Copy IOCTL ACK into the local ctrl_resp_q */
	ioctl_ack = (ioctl_req_ack_msg_t *)&(resp_q->response[w_indx].ioct_ack);
	memset(ioctl_ack, 0, sizeof(ctrl_completion_item_t));

	/* Populate the content */
	ioctl_ack->cmn_hdr.msg_type = MSG_TYPE_IOCTLPTR_REQ_ACK;
	ioctl_ack->cmn_hdr.request_id = ioct_rqst->cmn_hdr.request_id;
	ioctl_ack->compl_hdr.flow_ring_id = BCMPCIE_H2D_MSGRING_CONTROL_SUBMIT;
	ioctl_ack->compl_hdr.status = status;
	ioctl_ack->cmd = ioct_rqst->cmd;
	pciedev_ctrl_resp_q_idx_upd(pciedev, PCIEDEV_CTRL_RESP_Q_WR_IDX);

	/* Call pciedev_sched_ctrl_resp_process_worklet_fn in another worklet */
	worklet_schedule(pciedev->ctrl_resp_worklet);

	if (pciedev->ipc_data_supported) {
		/* Record time for the ioctl_ack - Not necessarily true anymore */
		pciedev->ipc_data->last_ioctl_ack_time = OSL_SYSUPTIME();
	}

	return;
}

void
pciedev_process_ioctl_pend(struct dngl_bus *pciedev)
{
	pciedev_ctrl_resp_q_t *resp_q = pciedev->ctrl_resp_q;

	/* resources needed are allocated host buffer for response,
	 * local buffer to send ack, local buffer to send ioctl response msg,
	 * work slots on host ctrl completion ring
	*/
	if (HOST_DMA_BUF_POOL_EMPTY(pciedev->ioctl_resp_pool)) {
		PCI_ERROR(("no host buffers for ioctl resp processing\n"));
		return;
	}

	/* if previous IOCTL completion waiting for resources, don't send ACK again */
	if (WRITE_SPACE_AVAIL(resp_q->r_indx, resp_q->w_indx, resp_q->depth) < 2) {
		PCI_ERROR(("should not happen\n"));
		return;
	}
	CLR_IOCTLREQ_PENDING(pciedev);
	pciedev_send_ioctlack(pciedev, BCMPCIE_SUCCESS);

	dngl_ctrldispatch(pciedev->dngl, pciedev->ioctl_pktptr, pciedev->ioct_resp_buf);
} /* pciedev_process_ioctl_pend */

/** Schedule dma to pull down non inline ioctl request */
static void
pciedev_process_ioctlptr_rqst(struct dngl_bus *pciedev, void *p)
{
	ioctl_req_msg_t *ioct_rqst;
	uint16 buflen;
	void  *lclpkt;
	uint16 lclbuflen;
	uint8 *payloadptr;
	uint32 out_buf_len;
	uint32 max_ioctl_resp_len;

	/* ioct request info */
	ioct_rqst = (ioctl_req_msg_t*)p;

	/* Store the ioctl_work item of the last ioctl and time */
	if (pciedev->ipc_data_supported) {
		/* coverity[checked_return] the length of p has been checked by the caller */
		(void)memcpy(&pciedev->ipc_data->last_ioctl_work_item, p, sizeof(ioctl_req_msg_t));
		pciedev->ipc_data->last_ioctl_proc_time = OSL_SYSUPTIME();
	}

	/* host buf info */
	buflen = ltoh16(ioct_rqst->input_buf_len);
	out_buf_len = ltoh16(ioct_rqst->output_buf_len);

	if (HOST_DMA_BUF_POOL_EMPTY(pciedev->ioctl_resp_pool)) {
		PCI_ERROR(("no host response IOCTL buffer available..so fail the request\n"));
		pciedev_send_general_status(pciedev, BCMPCIE_H2D_MSGRING_CONTROL_SUBMIT,
			BCMPCIE_NO_IOCTLRESP_BUF, ioct_rqst->cmn_hdr.request_id);
		return;
	}
	if (buflen > (pktpool_max_pkt_bytes(pciedev->ioctl_req_pool) - H2DRING_CTRL_SUB_ITEMSIZE)) {
		PCI_ERROR(("no host response IOCTL buffer available..so fail the request\n"));
		pciedev_send_general_status(pciedev, BCMPCIE_H2D_MSGRING_CONTROL_SUBMIT,
			BCMPCIE_BADOPTION, ioct_rqst->cmn_hdr.request_id);
		return;
	}

	lclpkt = pktpool_get(pciedev->ioctl_req_pool);
	if (lclpkt == NULL) {
		PCI_ERROR(("panic: Should never happen\n"));
		pciedev_send_general_status(pciedev, BCMPCIE_H2D_MSGRING_CONTROL_SUBMIT,
			BCMPCIE_NOMEM, ioct_rqst->cmn_hdr.request_id);
		return;
	}
	lclbuflen = pktpool_max_pkt_bytes(pciedev->ioctl_req_pool);
	lclbuflen -= H2DRING_CTRL_SUB_ITEMSIZE;

	if (!pciedev->ioct_resp_buf) {
		/*
		 * If external buffer is not available for ioctl response, we will be using
		 * the lclpkt for response as well. In case requested response is more than
		 * what can be accommodated in lclpkt, trim down the request
		 */
		if (out_buf_len > lclbuflen) {
			PCI_INFORM(("host is asking for %d resp bytes,"
						"but buffer is only %d bytes\n",
						out_buf_len, pciedev->ioctl_resp_pool->ready->len));
			out_buf_len = lclbuflen;
			ioct_rqst->output_buf_len = htol16(out_buf_len);
		}
	}

	/*
	 * The requested buffer size must fit into the malloced ioct_resp_buf,
	 * otherwise we'll overflow the buffer.
	 */
	if (out_buf_len > PCIEDEV_MAX_IOCTLRSP_BUF_SIZE) {
		out_buf_len = PCIEDEV_MAX_IOCTLRSP_BUF_SIZE;
		ioct_rqst->output_buf_len = htol16(out_buf_len);
	}

	/* Checking the first on the list, if not big enough truncate the result */
	max_ioctl_resp_len = pciedev->ioctl_resp_pool->ready->len;
	if (pciedev->ioct_resp_buf)
		max_ioctl_resp_len =
			MIN(pciedev->ioctl_resp_pool->ready->len, pciedev->ioct_resp_buf_len);

	if (out_buf_len > max_ioctl_resp_len) {
		PCI_ERROR(("host is asking for %d resp bytes, but buffer is only %d bytes\n",
			out_buf_len, max_ioctl_resp_len));
		out_buf_len = max_ioctl_resp_len;
		ioct_rqst->output_buf_len = htol16(out_buf_len);
	}

	if (pciedev->ioctl_pktptr != NULL) {
		PCI_ERROR(("pciedev->ioctl_pktptr is already non NULL 0x%08x\n",
			(uint32)pciedev->ioctl_pktptr));
		PCI_ERROR(("pciedev->ioctl_pktptr != NULL\n"));
		pciedev_send_general_status(pciedev, BCMPCIE_H2D_MSGRING_CONTROL_SUBMIT,
			BCMPCIE_BADOPTION, ioct_rqst->cmn_hdr.request_id);
		ASSERT(0);
		return;
	}
	pciedev->ioctl_pktptr = lclpkt;

	PKTSETLEN(pciedev->osh, lclpkt, lclbuflen + H2DRING_CTRL_SUB_ITEMSIZE);

	/* copy message header into the packet */
	/* coverity[checked_return] H2DRING_CTRL_SUB_ITEMSIZE = sizeof(ioctl_req_msg_t) */
	(void)memcpy(PKTDATA(pciedev->osh, lclpkt), p, H2DRING_CTRL_SUB_ITEMSIZE);

	pciedev->ioctl_lock = TRUE;
	SET_IOCTL_LOCK(pciedev);

	if (buflen == 0) {
		PCI_TRACE(("pciedev_process_ioctlptr_rqst: No payload to DMA for ioctl!\n"));
		SET_IOCTLREQ_PENDING(pciedev);
		pciedev_process_ioctl_pend(pciedev);
		return;
	}
	/* Offset ioctl payload pointer by msglen */
	payloadptr = (uint8*)PKTDATA(pciedev->osh, lclpkt) + H2DRING_CTRL_SUB_ITEMSIZE;

	PHYSADDR64HISET(pciedev->ioctptr_fetch_rqst->haddr,
		(uint32)ltoh32(ioct_rqst->host_input_buf_addr.high));
	PHYSADDR64LOSET(pciedev->ioctptr_fetch_rqst->haddr,
		(uint32) ltoh32(ioct_rqst->host_input_buf_addr.low));

	/* Copy payload from host address in p->host_input_buf_addr to
	 * lclpkt::H2DRING_CTRL_SUB_ITEMSIZE, lclptk is saved in pciedev->ioctl_pktptr
	 */
	pciedev_h2d_submit_bme_xfer(pciedev, &pciedev->ioctptr_fetch_rqst->haddr,
		payloadptr, buflen);

	SET_IOCTLREQ_PENDING(pciedev);

	pciedev_process_ioctl_pend(pciedev);

} /* pciedev_process_ioctlptr_rqst */

static uint16
pciedev_handle_h2d_msg_ctrlsubmit(struct dngl_bus *pciedev, void *p, uint16 pktlen,
	msgring_t *ring)
{
	cmn_msg_hdr_t * msg;
	uint8 msgtype;
	uint16 msglen = MSGBUF_LEN(pciedev->htod_ctrl);
	bool evnt_ctrl = 0;
	uint32	work_item = 0;
#ifdef H2D_CHECK_SEQNUM
	uint8 ring_seqnum = 0;
	uint8 msg_seqnum = 0;
#endif /* H2D_CHECK_SEQNUM */

	if (pktlen % msglen) {
			PCI_TRACE(("htod_ctrl ring BAD: pktlen %d is not times of %d\n",
				pktlen, msglen));
		return BCME_ERROR;
	}
	/* reset the fetch limit for control work item fetch */
	pciedev->htod_ctrl->work_item_fetch_limit = PCIEDEV_WORK_ITEM_FETCH_LIMIT_CTRL;
	/* Check if msgtype is IOCT PYLD. This needs to be processed
	 *  irrespective of the state of ioctl lock
	 */
	if (pciedev->ioctl_lock == TRUE) {
		msg = (cmn_msg_hdr_t *)p;
		msgtype = msg->msg_type;
		if (msgtype == MSG_TYPE_IOCTLPTR_REQ) {
			PCI_ERROR(("something wrong Ioctl Lock on...still gettng "
				"ioctl request to process %d!\n", msgtype));
			return BCME_ERROR;
		}
	}
#if defined(SBTOPCIE_INDICES)
	if (pciedev->dmaindex_d2h_rd.inited) {
		pciedev_sync_dmaindex_d2h_rd(pciedev, pciedev->dtoh_ctrlcpl);
	}
#endif /* SBTOPCIE_INDICES */

	while (pktlen) {
		/* extract out message type and length */
		msg = (cmn_msg_hdr_t *)p;
		msgtype = msg->msg_type;

#ifdef H2D_CHECK_SEQNUM
		/* Check for sequence number sanity */
		ring_seqnum = ring->h2d_seqnum % H2D_EPOCH_MODULO;
		msg_seqnum = msg->epoch;

		if (msg_seqnum == ring_seqnum) {
			ring->h2d_seqnum++;
		} else {
			PCI_ERROR(("CONTROLPOST :error in seqnum : got %d exp %d\n",
				msg_seqnum, ring_seqnum));
			ASSERT(0);
		}
#endif /* H2D_CHECK_SEQNUM */

		switch (msgtype) {
			case MSG_TYPE_IOCTLPTR_REQ:
				if (pciedev->ioctl_lock == TRUE) {
					PCI_TRACE(("Ioctl Lock on...got ioctl req %d!\n", msgtype));
					ASSERT(0);
					break;
				}
				PCI_TRACE(("MSG_TYPE_IOCTLPTR_REQ\n"));
				pciedev_process_ioctlptr_rqst(pciedev, p);
				break;
			case MSG_TYPE_IOCTLRESP_BUF_POST:
				PCI_TRACE(("MSG_TYPE_IOCTLRESP_BUF_POST\n"));
				if (!pciedev_rxbufpost_msg(pciedev, p, pciedev->ioctl_resp_pool)) {
					evnt_ctrl = PCIE_ERROR1;
					pciedev_send_ring_status(pciedev, 0,
						msg->request_id, BCMPCIE_MAX_IOCTLRESP_BUF,
						BCMPCIE_H2D_MSGRING_CONTROL_SUBMIT);
				}
				break;

			case MSG_TYPE_EVENT_BUF_POST:
				PCI_TRACE(("MSG_TYPE_EVENT_BUF_POST\n"));
				if (!pciedev_rxbufpost_msg(pciedev, p, pciedev->event_pool)) {
					evnt_ctrl = PCIE_ERROR2;
					pciedev_send_ring_status(pciedev, 0,
						msg->request_id, BCMPCIE_MAX_EVENT_BUF,
						BCMPCIE_H2D_MSGRING_CONTROL_SUBMIT);
				}
				break;

			case MSG_TYPE_FLOW_RING_CREATE :
				PCI_TRACE(("MSG_TYPE_FLOW_RING_CREATE\n"));
				pciedev_process_flow_ring_create_rqst(pciedev, p);
				break;

			case MSG_TYPE_FLOW_RING_DELETE:
				PCI_TRACE(("MSG_TYPE_FLOW_RING_DELETE\n"));
				pciedev_process_flow_ring_delete_rqst(pciedev, p);
				break;

			case MSG_TYPE_FLOW_RING_FLUSH:
				PCI_TRACE(("MSG_TYPE_FLOW_RING_FLUSH\n"));
				pciedev_process_flow_ring_flush_rqst(pciedev, p);
				break;

			case MSG_TYPE_D2H_RING_CONFIG:
				PCI_TRACE(("MSG_TYPE_D2H_RING_CONFIG\n"));
				pciedev_process_d2h_ring_config(pciedev, p);
				break;

			case MSG_TYPE_H2D_MAILBOX_DATA:
			{
				h2d_mailbox_data_t *h2d_mb_data;
				PCI_TRACE(("MSG_TYPE_H2D_MAILBOX_DATA\n"));
				h2d_mb_data = (h2d_mailbox_data_t *)p;
				pciedev_h2d_mb_data_process(pciedev, h2d_mb_data->mail_box_data);
			}
				break;

#if defined(BCM_PCAP) || defined(BCM_HMO_EVENT_RING)
			case MSG_TYPE_D2H_RING_CREATE:
				PCI_TRACE(("MSG_TYPE_D2H_RING_CREATE\n"));
				pciedev_process_d2h_ring_create_request(pciedev, p);
				break;

			case MSG_TYPE_H2D_RING_CREATE:
				PCI_TRACE(("MSG_TYPE_H2D_RING_CREATE\n"));
				pciedev_process_h2d_ring_create_request(pciedev, p);
				break;
#endif /* BCM_PCAP || BCM_HMO_EVENT_RING */

#ifdef BCM_PCAP
			case MSG_TYPE_PCAP_D11PKT_REQ:
				PCI_TRACE(("MSG_TYPE_PCAP_D11PKT_REQ\n"));
				pciedev_process_pcap_d11pkt_request(pciedev, p);
				break;
#endif /* BCM_PCAP */

			case MSG_TYPE_HOSTTIMSTAMP:
				/* no more supported */

			case MSG_TYPE_TIMSTAMP_BUFPOST:
				/* no more supported */

			default:
				pciedev_send_ring_status(pciedev, 0,
					msg->request_id, BCMPCIE_BADOPTION,
					BCMPCIE_H2D_MSGRING_CONTROL_SUBMIT);
				PCI_ERROR(("Unknown MSGTYPE ctrl submit ring: %d %d %d\n",
					msgtype, msglen, pktlen));
				bcm_print_bytes("unknown message", p, 8);
				break;
		}

		if (evnt_ctrl) {
				PCI_ERROR(("max limit of event %d\n", msgtype));
		}

		pktlen = pktlen - msglen;
		p = (uint8 *)p + msglen;
		work_item++;
	}

	/* Increment corresponding IPC Stat */
	pciedev->metrics->num_submissions += work_item;
	PCI_INFORM(("new ctrlsubmit:%d, num_submissions:%d\n",
		pktlen / msglen, pciedev->metrics->num_submissions));

	return pktlen;
} /* pciedev_handle_h2d_msg_ctrlsubmit */

/**
 * After the host notified the device that new message(s) are available in host memory, the device
 * needs to pull these message(s) into local memory. This function kicks off the m2m DMA transfer
 * for that. When this function returns, DMA can still be in progress.
 *
 * ring: a ring of local buffers. The 'pciedev' device contains multiple message rings.
 */
bool
pciedev_read_ctrl_submit_host_buffer(struct dngl_bus *pciedev)
{
	uint8 *dest_addr;	/**< address on the device */
	uint8 *host_addr;	/**< lower 32 bits of an address on the host */
	uint16 src_len;
	dma64addr_t haddr;
	msgring_t *ring = pciedev->htod_ctrl;
	pciedev_ctrl_resp_q_t *resp_q = pciedev->ctrl_resp_q;

	PCI_TRACE(("pciedev_start_reading_host_buffer\n"));

	if (pciedev_ds_in_host_sleep(pciedev)) {
		return FALSE;
	}
	if (!MSGBUF_INITED(ring) || ring->paused) {
		return FALSE;
	}

	while (1) {
		/* First check if there is any message space available in the circular buffer */
		if (MSGBUF_READ_AVAIL_SPACE(ring) == 0) {
			PCI_TRACE(("pciedev_start_reading_host_buffer: no space in cir buf\n"));
			return FALSE;
		}

		if (!LCL_BUFPOOL_AVAILABLE(ring)) {
			PCI_TRACE(("Ring: %s Local ring bufs not available,"
				"Dont read out from host ring\n", pciedev_ring_name(ring)));
			return TRUE;
		}

		/* Allocs lcl buffers / lcl msg ring items that are going to contain host message,
		 * advances ring->fetch_ptr.
		 */
		host_addr = pciedev_get_msgbuf_host_addr(pciedev, &ring->cmn, &src_len, 0,
			ring->buf_pool->item_cnt);
		if (host_addr == NULL || src_len == 0) {
			return FALSE;
		}

		/* Gets one buffer from a pool of local buffers */
		dest_addr = pciedev_lclpool_alloc_lclbuf(ring);
		if (dest_addr == NULL) {
			PCI_TRACE(("pciedev_start_reading_host_buffer\n"));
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
		pciedev_handle_h2d_msg_ctrlsubmit(pciedev, dest_addr, src_len, ring);

		/* Update read pointer */
		pciedev_ring_bme_update_readptr(pciedev, ring, src_len);

		pciedev_lclpool_free_lclbuf(ring, dest_addr);

		if (WRITE_SPACE_AVAIL(resp_q->r_indx,
			resp_q->w_indx, resp_q->depth) <=
			(PCIEDEV_CNTRL_CMPLT_Q_IOCTL_ENTRY +
			PCIEDEV_CNTRL_CMPLT_Q_STATUS_ENTRY)) {

			/* If the pciedev->ctrl_resp_q cannot hold more responses
			 * Call pciedev_msgbuf_intr_process in another worklet to release
			 * the in queuing response messages
			 */
			worklet_schedule(pciedev->delayed_msgbuf_intr_worklet);
			return TRUE;
		}
	}

	return FALSE;
} /* pciedev_start_reading_host_buffer */

/**
 * Called when eg a mailbox 0 interrupt was generated by the host, indicating that the host has
 * added a new message in host memory. Firmware now has to decode host read/write pointers and
 * schedule DMA to pull messages into device memory (local circular buffers).
 */
bool
pciedev_msgbuf_intr_process(struct dngl_bus *pciedev)
{
	pciedev_ctrl_resp_q_t *resp_q = pciedev->ctrl_resp_q;

	/* Host->Dongle --> DoorBell Rang
	* Doorbell intr can be triggered either due to
	* data written to data ring or control ring on host side
	* Need to check both data ring and control ring on the host,
	* but give first preference to the control ring.

	 * MsgBuf is a generic implementation and does
	 * not get into how to read and where to read into. We need to provide the core_read
	 * routine (for eg. htod_msgbuf_read_handler) and ctx which is the pciedev in our case
	 */
	/* Local queue storing responses is full
	 * so process the items in the queue
	 * then read host buffer
	 */
	if (WRITE_SPACE_AVAIL(resp_q->r_indx, resp_q->w_indx, resp_q->depth) <
		(PCIEDEV_CNTRL_CMPLT_Q_IOCTL_ENTRY +
		PCIEDEV_CNTRL_CMPLT_Q_STATUS_ENTRY +
		CTRL_SUB_BUFCNT)) {
		pciedev->ctrl_resp_q->status |= CTRL_RESP_Q_FULL;
		pciedev_process_ctrl_cmplt(pciedev);
		return FALSE;
	}

	/* CHECK the read/write offsets and call the right routines */
	if (pciedev->ctrl_lock == FALSE) { /* block ioctls when a prior one is pending */
		pciedev_read_ctrl_submit_host_buffer(pciedev);
	}

	/* the above call could change the ioctl lock status */
	if (pciedev->ctrl_lock == FALSE) {
		pciedev_schedule_flow_ring_read_buffer(pciedev, TRUE);
	}
#ifdef BCM_PCAP
	if (pciedev->pcap_submit_ring) {
		pciedev_pcap_process_submit_ring(pciedev);
	}
#endif /* BCM_PCAP */

	return FALSE;
} /* pciedev_msgbuf_intr_process */

/** Send wl event completion message to host */
static int
pciedev_xmit_wlevnt_cmplt(struct dngl_bus *pciedev, uint32 pktid, uint16 buflen,
	uint8 ifidx, msgring_t *ring)
{
	char buf[sizeof(ctrl_completion_item_t)];
	wlevent_req_msg_t * evnt = (wlevent_req_msg_t *)buf;

	/* Cmn header */
	bzero(buf, sizeof(buf));
	evnt->cmn_hdr.msg_type = MSG_TYPE_WL_EVENT;
	evnt->cmn_hdr.request_id = htol32(pktid);
	BCMMSGBUF_SET_API_IFIDX(&evnt->cmn_hdr, ifidx);

	evnt->compl_hdr.status = 0;
	evnt->compl_hdr.flow_ring_id = BCMPCIE_D2H_MSGRING_CONTROL_COMPLETE;

	evnt->event_data_len = htol16(buflen);
	evnt->seqnum = htol16(pciedev->event_seqnum);
	++pciedev->event_seqnum;

	/* schedule wlevent complete message transfer */
	if (!pciedev_bme_xmit_msgbuf_packet(pciedev, evnt,
	        MSG_TYPE_WL_EVENT, MSGBUF_LEN(ring), ring))
	{
		PCI_ERROR(("pciedev_xmit_wlevnt_cmplt: "
			"failed to transmit  wlevent complete message"));
		return BCME_ERROR;
	} else {
		return BCME_OK;
	}
}

/** Create wl event message and schedule dma */
int
pciedev_process_d2h_wlevent(struct dngl_bus *pciedev, void *p)
{
	uint16 pktlen = 0;
	uint32 pktid = 0;
	uint8 ifidx = 0;
	ret_buf_t haddr;
	host_dma_buf_t hostbuf;
	msgring_t *ring = pciedev->dtoh_ctrlcpl;

	/* extract out ifidx first */
	ifidx = PKTIFINDEX(pciedev->osh, p);

	/* remove cmn header */
	PKTPULL(pciedev->osh, p, sizeof(cmn_msg_hdr_t));
	pktlen = PKTLEN(pciedev->osh, p);

	if (pciedev_host_dma_buf_pool_get(pciedev->event_pool, &hostbuf)) {
		haddr.low_addr = hostbuf.buf_addr.low_addr;
		haddr.high_addr = hostbuf.buf_addr.high_addr;
		pktid = hostbuf.pktid;
		BCMPCIE_IPC_HPA_TEST(pciedev, pktid,
			BCMPCIE_IPC_PATH_CONTROL, BCMPCIE_IPC_TRANS_RESPONSE);
	} else {
		PCI_ERROR(("packet not avialable in the event pool...BAD......\n"));
		pciedev_send_general_status(pciedev, BCMPCIE_H2D_MSGRING_CONTROL_SUBMIT,
			BCMPCIE_NO_EVENT_BUF, -1);
		/* this need to generate an error message to host saying no event buffers */
		PKTFREE(pciedev->osh, p, FALSE);
		return BCME_ERROR;
	}

	/* Make sure the pktlen fit into the host buffer; ASSERT alone compiles out in
	 * production, so clamp live to avoid DMA'ing past the host-posted event buffer.
	 */
	ASSERT(pktlen <= hostbuf.len);
	if (pktlen > hostbuf.len) {
		PCI_ERROR(("%s: wlevent pktlen %d exceeds host buf len %d, truncating\n",
			__FUNCTION__, pktlen, hostbuf.len));
		pktlen = hostbuf.len;
	}

	pciedev_d2h_cpl_bme_xfer(pciedev, &haddr, PKTDATA(pciedev->osh, p), pktlen);
	PKTFREE(pciedev->osh, p, FALSE);

	/* Form wl event complete message and transfer */
	return pciedev_xmit_wlevnt_cmplt(pciedev, pktid, pktlen, ifidx, ring);
}

/**
 * Allocates one 'local' buffer from the lclbuf pool. One lclbuf can be used to store multiple
 * messages from the host.
 */
void *
pciedev_lclpool_alloc_lclbuf(msgring_t *ring)
{
	void *ret;
	lcl_buf_pool_t * pool = ring->buf_pool;

	/* check for avail space */
	if (pool->free == NULL) {
		return NULL;
	}

	/* Retrieve back the buffer */
	ret = pool->free->p;
	if (ret) {

		/* Make pkt in cur node as NULL */
		pool->free->p = NULL;

		pool->free = pool->free->nxt;
#ifdef PCIEDEV_DBG_LOCAL_POOL
		pciedev_check_free_p(ring, pool->free, ret, __FUNCTION__);
#endif /* PCIEDEV_DBG_LOCAL_POOL */
		pool->availcnt--;
	} else {
		PCI_ERROR(("Failed to get lcl buf from free list! Ring Name: %s\n",
			pciedev_ring_name(ring)));
		ASSERT(ret != NULL);
	}
	return ret;
} /* pciedev_lclpool_alloc_lclbuf */

/** Return the 'local' buffer back to the lclbuf pool */
void
pciedev_lclpool_free_lclbuf(msgring_t *ring, void *p)
{
	lcl_buf_pool_t * pool = ring->buf_pool;
	lcl_buf_t * lcl_free = pool->free;

	if (lcl_free == pool->head) {
		PCI_ERROR(("pool allready full cant admit %x to ring name: %s\n",
			(uint32)p, pciedev_ring_name(ring)));
		ASSERT(0);
		return;
	}

	if (lcl_free == NULL) {
		/* If all items are exhausted, free will point to NULL */
		/* restore free to tail the moment we get atleast 1 pkt back */
		lcl_free = pool->tail;
		lcl_free->p = p;
		pool->free = lcl_free;
	} else {
#ifdef PCIEDEV_DBG_LOCAL_POOL
		/* Store pkt in previous node */
		pciedev_check_free_p(ring, lcl_free, p, __FUNCTION__);
#endif /* PCIEDEV_DBG_LOCAL_POOL */
		lcl_free->prv->p = p;
		/* Move free ptr to previous node */
		pool->free = lcl_free->prv;
	}
	/* Increment avail count */
	pool->availcnt++;
} /* pciedev_lclpool_free_lclbuf */

void
pciedev_ring_d2h_doorbell_ringer(struct dngl_bus *pciedev, msgring_t *ring)
{

#if defined(PCIE_D2H_DOORBELL_RINGER)
	uint32 ringer_index = ring->cmn.ringid - BCMPCIE_H2D_COMMON_MSGRINGS;
	d2h_doorbell_ringer_t *ringer = &pciedev->d2h_doorbell_ringer[ringer_index];
	ringer->db_fn(pciedev, ringer->db_info.value, ringer->db_info.haddr.low);
#else /* ! PCIE_D2H_DOORBELL_RINGER */
	pciedev_generate_host_db_intr(pciedev,
		PCIE_D2H_DB0_VAL, PCIE_DB_DEV2HOST_0);
#endif /* ! PCIE_D2H_DOORBELL_RINGER */
}

/** D2H direction: return ring ptr to put d2h messages. Update write pending pointers */
uint32
pciedev_get_ring_space(struct dngl_bus *pciedev, msgring_t *ring, uint16 msglen)
{
	uint16 wp_idx = ring->cmn.wr_pending;
	uint32 retaddr;
	uint16 index = msglen / MSGBUF_LEN(ring);

	uint16 avail_ring_entry = MSGBUF_CHECK_WRITE_SPACE(ring);

	ASSERT(index < MSGBUF_MAX(ring));

	if (avail_ring_entry < index) {
		PCI_ERROR(("ring name: In ring %s %d"
			"slots not available, cur avail space %d, msglen %d\n",
			pciedev_ring_name(ring), index, avail_ring_entry, msglen));
		return NULL;
	}

	/* Return space */
	retaddr = MSGBUF_BASE(ring) + (wp_idx * MSGBUF_LEN(ring));

	/* Update write pending */
	if ((ring->cmn.wr_pending + index) >= MSGBUF_MAX(ring)) {
		ASSERT((ring->cmn.wr_pending + index) <= MSGBUF_MAX(ring));
		ring->cmn.wr_pending = 0;
	} else {
		ring->cmn.wr_pending += index;
	}

	ASSERT(ring->cmn.wr_pending < MSGBUF_MAX(ring));

	return retaddr;
}
