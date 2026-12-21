/*
 * PCIEDEV flow ring handling and operations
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
#include <sbtopcie.h>
#include <pciedev_dmaindices.h>
#include <pciedev_priv.h>
#include <pciedev_ctrlflow.h>
#include <pciedev_txflow.h>
#include <pciedev_sqs.h>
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
#if defined(WL_MONITOR) && !defined(WL_MONITOR_DISABLED)
#include <monitor.h>
#endif /* WL_MONITOR && WL_MONITOR_DISABLED */
#ifdef BCM_PCAP
#include <bcm_pcap.h>
#endif

static flowring_t *pciedev_allocate_flowring(struct dngl_bus *pciedev);
/* Sync the host side pcie_ipc_ring_mem with host side configuration received
 * in a flowring create message.
 */
static int pciedev_flowrings_sync_pcie_ipc(struct dngl_bus *pciedev,
	flowring_t *flow_ring, uint16 flow_ring_id,
	haddr64_t haddr64, uint16 max_items, uint8 item_type, uint16 item_size);
static void pciedev_free_flowring_allocated_info(struct dngl_bus *pciedev,
	flowring_t *flow_ring);
static int pciedev_flush_flow_ring(struct dngl_bus * pciedev, uint16 flowid);
static void pciedev_free_msgbuf_flowring(struct dngl_bus *pciedev, flowring_t *flow_ring);

pcie_ipc_ring_mem_t *g_flowring_ipc_ring_mem;

/**
 * Invoked by pciedev_attach to allocate various objects for TxPost Flowrings.
 */
int
BCMATTACHFN(pciedev_setup_flowrings)(struct dngl_bus *pciedev)
{
	int i;
	int malloc_size;
	int maxscb;
#ifdef MEM_ALLOC_STATS
	memuse_info_t mu;
#endif /* MEM_ALLOC_STATS */

	PCI_TRACE(("Setup flowrings: max_flowrings is %d\n",
		pciedev->max_flowrings));

	if (pciedev->h2d_submitring_ptr != NULL) {
		PCI_ERROR(("Setup flowrings: h2d_submitring_ptr is not NULL\n"));
		return BCME_OK;
	}

	/* Allocate flowring indirection table.
	 * h2d_submitring_ptr is indexed by flowid and provides a pointer to a
	 * flowring_t allocated from the flowrings_table
	 * h2d_submitring_ptr includes slots for the two H2D common rings (unused)
	 */
	malloc_size = pciedev->max_submitrings * sizeof(flowring_t *);
	if (!(pciedev->h2d_submitring_ptr = (flowring_t **)
	        MALLOCZ(pciedev->osh, malloc_size)))
	{
		PCI_ERROR(("Setup flowrings: malloc %d h2d_submitring_ptr failure\n",
			malloc_size));
		goto fail_cleanup;
	}

	/* Allocate pool of msgbuf_flowring for flowrings */
	malloc_size = pciedev->max_flowrings * sizeof(flowring_t);
	if (!(pciedev->flowrings_table = (flowring_t *)
	        MALLOCZ(pciedev->osh, malloc_size)))
	{
		PCI_ERROR(("Setup flowrings: malloc %u flowrings_table[%u] failure\n",
			malloc_size, pciedev->max_flowrings));
		goto fail_cleanup;
	}

#ifdef MEM_ALLOC_STATS
	hnd_get_heapuse(&mu);
	mu.max_flowring_alloc += malloc_size;
	hnd_update_mem_alloc_stats(&mu);
#endif /* MEM_ALLOC_STATS */

	maxscb = getintvar(NULL, "maxscb");
	if (maxscb == 0)
	{
#ifdef MAXSCB_CAP
		maxscb = DEFMAXSCB;
#else
		maxscb = MAXSCB;
#endif
	}
	pciedev->scb_max_flows = SCB_MAX_FLOWS(maxscb);

	/* Pre-initialize each flowring msgbuf_flowring */
	for (i = 0; i < pciedev->max_flowrings; i++) {
		flowring_t *flow_ring = &pciedev->flowrings_table[i];
		/*
		 * Following flowring_t::fields  will be setup post LINK phase
		 * cbuf_pool : based on host defined txpost work item item_size
		 * dmaindex_h2d_supported: based on successful dmaindex link PCIE IPC
		 * dmaindex_d2h_supported: based on successful dmaindex link PCIE IPC
		 */
		MSGBUF_SET_INITED(flow_ring, FALSE);

		/* Reset sqs q counters */
		pciedev_sqs_msgbuf_q_reset(pciedev, flow_ring);

#ifdef H2D_CHECK_SEQNUM
		flow_ring->h2d_seqnum		= H2D_EPOCH_INIT_VAL;
#endif /* H2D_CHECK_SEQNUM */
		flow_ring->d2h_q_txs_pending	= 0;
		flow_ring->scb_flowid		= PCIEDEV_SCB_FLOWID_INVALID(pciedev);

		dll_init(&flow_ring->node);
	}

	return BCME_OK;

fail_cleanup:
	PCIEDEV_MALLOC_ERR_INCR(pciedev);

	pciedev_cleanup_flowrings(pciedev);

	return BCME_NOMEM;

} /* pciedev_setup_flowrings */

/** Cleanup resources allocated by pciedev_setup_flowrings */
void
BCMATTACHFN(pciedev_cleanup_flowrings)(struct dngl_bus *pciedev)
{
	int i;

	/* Free the table of msgbuf_flowring for flowrings */
	if (pciedev->flowrings_table) {
		for (i = 0; i < pciedev->max_flowrings; i++) {
			pciedev_free_msgbuf_flowring(pciedev, &pciedev->flowrings_table[i]);
		}

		MFREE(pciedev->osh, pciedev->flowrings_table,
			pciedev->max_flowrings * sizeof(flowring_t));
		pciedev->flowrings_table = NULL;
	}

	/* Free the flowring indirection table */
	if (pciedev->h2d_submitring_ptr) {
		MFREE(pciedev->osh, pciedev->h2d_submitring_ptr,
			(pciedev->max_submitrings * sizeof(flowring_t *)));
		pciedev->h2d_submitring_ptr = NULL;
	}

} /* pciedev_cleanup_flowrings */

static flowring_t *
pciedev_allocate_flowring(struct dngl_bus *pciedev)
{
	uint32 i;

	for (i = 0; i < pciedev->max_flowrings; i++) {
		if (MSGBUF_INITED(&pciedev->flowrings_table[i]) == FALSE)
			return &pciedev->flowrings_table[i];
	}
	return NULL;
} /* pciedev_allocate_flowring */

/** Populate the pcie_ipc_ring_mem with host side configuration received in a
 * H2D flow ring create control message.
 * NOTE: Flowrings use fields in pcie_ipc_ring_mem in native host order.
 */
static int
pciedev_flowrings_sync_pcie_ipc(struct dngl_bus *pciedev,
	flowring_t *flow_ring, uint16 flow_ring_id,
	haddr64_t haddr64, uint16 max_items, uint8 item_type, uint16 item_size)
{
	ASSERT(MSGBUF_IPC_RING_MEM(flow_ring) != NULL);

	MSGBUF_IPC_RING_ID(flow_ring) = flow_ring_id;

	HADDR64_SET(MSGBUF_HADDR64(flow_ring), haddr64);

	MSGBUF_ITEM_TYPE(flow_ring) = item_type;
	MSGBUF_MAX(flow_ring) = max_items;
	MSGBUF_LEN(flow_ring) = item_size;

	PCI_INFORM(("flow_ring %u sync " HADDR64_FMT " type %u max %u size %u\n",
		flow_ring_id, HADDR64_VAL(haddr64), item_type, max_items, item_size));

	return BCME_OK;

} /* pciedev_flowrings_sync_pcie_ipc */

static void
pciedev_process_insert_flowring(struct dngl_bus * pciedev,
	flowring_t * flow_ring, uint8 ac_tid)
{
	/* insert flow ring after last_fetch_node */
	dll_insert(&flow_ring->node, pciedev->last_fetch_node);
	pciedev->last_fetch_node = &flow_ring->node;
}

static void
pciedev_process_remove_flowring(struct dngl_bus * pciedev, flowring_t * flow_ring)
{
	/* set new fetch node */
	if (pciedev->last_fetch_node == &flow_ring->node)
	{
		pciedev->last_fetch_node = dll_prev_p(&flow_ring->node);
	}

	/* delete from active flowring list */
	dll_delete(&flow_ring->node);

	/* reset last fetch node if the active flowring list is empty */
	if (dll_empty(&pciedev->active_flowring_list)) {
		pciedev->last_fetch_node = &pciedev->active_flowring_list;
	}
}

/** Handle 'flow create' request (in 'p') from host */
int
pciedev_process_flow_ring_create_rqst(struct dngl_bus * pciedev, void *p)
{
	int status = BCMPCIE_SUCCESS;
	flowring_t *flow_ring = NULL;
	tx_flowring_create_request_t *flow_ring_create_req;
	ctrl_completion_item_t ctrl_cmplt;	/**< to send the response to the host */
	uint16 flowid, max_items, item_size;
	uint8 item_type;
	dma64addr_t haddr64;

#ifdef MEM_ALLOC_STATS
	memuse_info_t mu;
	uint32 freemem_before, bytes_allocated;
	static uint32 max_mem_alloc = 0;

	hnd_get_heapuse(&mu);
	freemem_before = mu.arena_free;
#endif /* MEM_ALLOC_STATS */

	flow_ring_create_req = (tx_flowring_create_request_t *)p;

	flowid = ltoh16(flow_ring_create_req->flow_ring_id);
	max_items = ltoh16(flow_ring_create_req->max_items);
	item_size = ltoh16(flow_ring_create_req->len_item);
	item_type = flow_ring_create_req->item_type;

	PCI_TRACE(("Create flowid %d for "MACF"  prio %d"
		"max_items %d item len item %d type %d %p\n",
		flowid, ETHERP_TO_MACF((struct ether_addr *)&flow_ring_create_req->da),
		flow_ring_create_req->tid, max_items, item_size, item_type, pciedev));

	/* Validate mapping index, which should be less than max flows and
	 * flowid, which should be >= flow id start value
	 */
	if (!FLOWRING_ID_VALID(pciedev, flowid)) {
		PCI_ERROR(("%d: flow create error invalid flowid\n", flowid));
		status = BCMPCIE_RING_ID_INVALID;
		goto send_resp;
	}

	/* Ensure that the request uses the the correct item type and item size
	 * that was established during PCIE IPC Training phase.
	 */
	if (item_type != pciedev->txpost_item_type) {
		PCI_ERROR(("Create flowring: flowid %u item type %u, expected %u\n",
			flowid, item_type, pciedev->txpost_item_type));
		status = BCMPCIE_BADOPTION;
		goto send_resp;
	}

	if (item_size != pciedev->txpost_item_size) {
		PCI_ERROR(("Create flowring: flowid %u item size %u, expected %u\n",
			flowid, item_size, pciedev->txpost_item_size));
		status = BCMPCIE_BADOPTION;
		goto send_resp;
	}

	if (flow_ring_create_req->tid >= NUMPRIO) {
		PCI_ERROR(("Create flowring: flowid %u invalid tid %u\n",
			flowid, flow_ring_create_req->tid));
		status = BCMPCIE_BADOPTION;
		goto send_resp;
	}

	if (pciedev->h2d_submitring_ptr[flowid] != NULL) {
		PCI_ERROR(("Ring in use %d\n", flowid));
		status = BCMPCIE_RING_IN_USE;
		goto send_resp;
	}

	flow_ring = pciedev_allocate_flowring(pciedev);
	if (flow_ring == NULL) {
		PCI_ERROR(("Malloc failed for flowid %d\n", flowid));
		status = BCMPCIE_NOMEM;
		goto send_resp;
	}

	if (MSGBUF_INITED(flow_ring)) {
		PCI_ERROR(("Ring in use %d\n", flowid));
		status = BCMPCIE_RING_IN_USE;
		goto send_resp;
	}

	flow_ring->cmn.ringid = flowid;
	MSGBUF_TID(flow_ring) = flow_ring_create_req->tid;

	/* Now msgbuf_flowring::pcie_ipc_ring_mem, wr_ptr and rd_ptr will be assigned */
	if (pciedev_h2d_msgbuf_bind_pcie_ipc(pciedev, flowid, &flow_ring->cmn) != BCME_OK)
	{
		ASSERT(0);
	}

	/* MSGBUF_IPC_RING_MEM(flow_ring) will be set now, so lets sync host info */
	pciedev_flowrings_sync_pcie_ipc(pciedev, flow_ring,
		flowid, flow_ring_create_req->haddr64, max_items, item_type, item_size);

	/**
	 * Link a flow ring with SCB flowid.
	 * Store CFP TCB state ptr in BUS layer for easy access.
	 */
	{
		int response;

		ASSERT(flow_ring->scb_flowid == PCIEDEV_SCB_FLOWID_INVALID(pciedev));

		response = dngl_flowring_update(pciedev->dngl, flow_ring_create_req->msg.if_id,
				flowid, flow_ring_create_req->tid,
				flow_ring_create_req->da, FLOW_RING_CREATE,
				&flow_ring->scb_flowid,	&MSGBUF_FLOW_TYPE(flow_ring));

		if (response != BCME_OK) {
			PCI_ERROR(("SCB link failed for flowid %d response code  %d\n",
				flowid, response));
			status = BCMPCIE_NOTFOUND;
			goto send_resp;
		}

		PCI_TRACE(("%s: Ringid %d tid %d scb flowid %d\n",
			__FUNCTION__, flowid, flow_ring_create_req->tid,
			flow_ring->scb_flowid));
		ASSERT(MSGBUF_V_PKTS(flow_ring) == 0);
		ASSERT(MSGBUF_SPP_PKTS(flow_ring) == 0);
	}

	/* insert to active flowring list */
	pciedev_process_insert_flowring(pciedev, flow_ring, flow_ring_create_req->tid);

	flow_ring->status = FLOW_RING_ACTIVE;

	memcpy(flow_ring->sa, flow_ring_create_req->sa, ETHER_ADDR_LEN);
	memcpy(flow_ring->da, flow_ring_create_req->da, ETHER_ADDR_LEN);

	flow_ring->ifindex = flow_ring_create_req->msg.if_id;

	/* BCMC flows are not supported by TAF scheduler currently */
	if ((MSGBUF_FLOW_TYPE(flow_ring) == FLOWRING_TYPE_AP) && ETHER_ISMULTI(flow_ring->da)) {
		MSGBUF_BCMC(flow_ring) = TRUE;
	} else {
		MSGBUF_BCMC(flow_ring) = FALSE;
	}

	flow_ring->pktinflight = 0;

	MSGBUF_SET_INITED(flow_ring, RING_INITED);

	/* setup indirection */
	pciedev->h2d_submitring_ptr[flowid] = flow_ring;

	/* informs HWA subsystem about the FLOW_RING_CREATE operation */
	haddr64.loaddr = HADDR64_LO_LTOH(flow_ring_create_req->haddr64);
	haddr64.hiaddr = HADDR64_HI_LTOH(flow_ring_create_req->haddr64);

	/* Disable ether type audit for wds and repeater */
	hwa_txpost_frc_table_config(hwa_dev, flowid,
		flow_ring_create_req->msg.if_id,
		flow_ring_create_req->max_items /* number of WI in ring */,
		&haddr64, (MSGBUF_FLOW_TYPE(flow_ring) > FLOWRING_TYPE_AP) ? 0 : 1);

#ifdef HWA_PKTPGR_PACKING_N_WI
	MSGBUF_AGGSF(flow_ring) = 1;
	hwa_txpost_frc_table_config_pack_n_wi(hwa_dev, flowid,
		flow_ring_create_req->tid, flow_ring->scb_flowid);
#endif /* HWA_PKTPGR_PACKING_N_WI */

send_resp:
	if (flow_ring && (status != BCMPCIE_SUCCESS)) {
		/* De-Link the flowring and SCB flow */
		dngl_flowring_update(pciedev->dngl, flow_ring_create_req->msg.if_id,
			flowid, flow_ring_create_req->tid,
			flow_ring_create_req->da,
			FLOW_RING_DELETE, &(flow_ring->scb_flowid),
			&MSGBUF_FLOW_TYPE(flow_ring));
		/* coverity[var_deref_model] */
		pciedev_free_msgbuf_flowring(pciedev, flow_ring);
	}

	/* Prepare the response */
	memset(&ctrl_cmplt, 0, sizeof(ctrl_completion_item_t));
	ctrl_cmplt.txfl_create_resp.cmplt.status = status;
	ctrl_cmplt.txfl_create_resp.cmplt.flow_ring_id = flow_ring_create_req->flow_ring_id;
	ctrl_cmplt.txfl_create_resp.cmn_hdr.msg_type = MSG_TYPE_FLOW_RING_CREATE_CMPLT;
	ctrl_cmplt.txfl_create_resp.cmn_hdr.if_id = flow_ring_create_req->msg.if_id;
	ctrl_cmplt.txfl_create_resp.cmn_hdr.request_id = flow_ring_create_req->msg.request_id;
	/* Add response to the local queue */
	if (pciedev_schedule_ctrl_cmplt(pciedev, &ctrl_cmplt) != BCME_OK)
		return BCME_ERROR;

#ifdef MEM_ALLOC_STATS
	hnd_get_heapuse(&mu);
	bytes_allocated = freemem_before - mu.arena_free;
	if (bytes_allocated > max_mem_alloc) {
		mu.max_flowring_alloc =
			mu.max_flowring_alloc - max_mem_alloc + bytes_allocated;
		max_mem_alloc = bytes_allocated;
	}
	mu.total_flowring_alloc += bytes_allocated;
	hnd_update_mem_alloc_stats(&mu);
#endif /* MEM_ALLOC_STATS */

	return BCME_OK;
} /* pciedev_process_flow_ring_create_rqst */

static void
pciedev_free_flowring_allocated_info(struct dngl_bus *pciedev, flowring_t *flow_ring)
{
#ifdef MEM_ALLOC_STATS
	memuse_info_t mu;
	uint32 freemem_before;

	hnd_get_heapuse(&mu);
	freemem_before = mu.arena_free;
#endif /* MEM_ALLOC_STATS */

#ifdef MEM_ALLOC_STATS
	hnd_get_heapuse(&mu);
	mu.total_flowring_alloc -= mu.arena_free - freemem_before;
	hnd_update_mem_alloc_stats(&mu);
#endif /* MEM_ALLOC_STATS */

}

static int
pciedev_flush_flow_ring(struct dngl_bus * pciedev, uint16 flowid)
{
	flowring_t	*flow_ring;

	if (!FLOWRING_ID_VALID(pciedev, flowid)) {
		PCI_ERROR(("flowid=%d: flush flow error : invalid flowid\n", flowid));
		return pciedev_send_flow_ring_delete_resp(pciedev, flowid,
			BCMPCIE_RING_ID_INVALID, NULL);
	}

	if (pciedev->h2d_submitring_ptr[flowid] == NULL) {
		PCI_ERROR(("flowid=%d: flush flow error : flow ring is NULL\n", flowid));
		return pciedev_send_flow_ring_delete_resp(pciedev, flowid,
				BCMPCIE_NOTFOUND, NULL);
	}

	flow_ring = pciedev->h2d_submitring_ptr[flowid];
	/* If flush is in process ignore this */

	if (flow_ring->status & FLOW_RING_FLUSH_PENDING)
		return BCME_OK;

	flow_ring->status |= FLOW_RING_FLUSH_PENDING;
#ifdef WLSPP
	if (MSGBUF_SPP_PKTS(flow_ring) > 0) {
		wlc_spp_txp_delete(pciedev->wlc_ctx, flow_ring->cmn.ringid,
			flow_ring->scb_flowid, MSGBUF_TID(flow_ring), -1, FALSE);
		ASSERT(MSGBUF_SPP_PKTS(flow_ring) == 0);
	}
#endif
	/* Forcefully fetch packets outside of scheduler */
	sqs_fetch_packets_force(pciedev, flow_ring);

	if (flow_ring->pktinflight) {
		/* Calls WL subsystem, flushes any software q and TXFIFO q packets */
		dngl_flowring_update(pciedev->dngl, flow_ring->ifindex,
			flow_ring->cmn.ringid, MSGBUF_TID(flow_ring),
			(uint8 *)flow_ring->da,
			FLOW_RING_FLUSH, &(flow_ring->scb_flowid),
			&MSGBUF_FLOW_TYPE(flow_ring));

		/* We should have cleared all pkts in WL Software txq pkts for the ring */
		/* If any remaining pkts for ring are in TXFIFO, call txfifo flush now */
		if (flow_ring->pktinflight) {
			dngl_flowring_update(pciedev->dngl, flow_ring->ifindex,
				flow_ring->cmn.ringid, MSGBUF_TID(flow_ring),
				(uint8 *)flow_ring->da, FLOW_RING_FLUSH_TXFIFO,
				&(flow_ring->scb_flowid), &MSGBUF_FLOW_TYPE(flow_ring));
		}
	}

	return BCME_OK;
}

int
pciedev_process_flow_ring_delete_rqst(struct dngl_bus * pciedev, void *p)
{
	flowring_t	*flow_ring;
	tx_flowring_delete_request_t *flow_ring_delete_req = (tx_flowring_delete_request_t *)p;
	uint16 flowid;

	flowid = ltoh16(flow_ring_delete_req->flow_ring_id);
	PCI_TRACE(("pciedev_process_flow_ring_delete_rqst: flowid=%d\n", flowid));

	if (!FLOWRING_ID_VALID(pciedev, flowid)) {
		PCI_ERROR(("%d: flow delete error: invalid flowid\n", flowid));
		return pciedev_send_flow_ring_delete_resp(pciedev, flowid,
			BCMPCIE_RING_ID_INVALID, p);
	}

	/* get flow ring on device data base */
	flow_ring = pciedev->h2d_submitring_ptr[flowid];
	if ((flow_ring == NULL) || (!MSGBUF_INITED(flow_ring))) {
		return pciedev_send_flow_ring_delete_resp(pciedev,
			flowid, BCMPCIE_NOTFOUND, p);
	}
	flow_ring->request_id = flow_ring_delete_req->msg.request_id;

#ifdef WLSPP
	if (MSGBUF_SPP_PKTS(flow_ring) > 0) {
		wlc_spp_txp_delete(pciedev->wlc_ctx, flow_ring->cmn.ringid,
			flow_ring->scb_flowid, MSGBUF_TID(flow_ring), -1, FALSE);
		ASSERT(MSGBUF_SPP_PKTS(flow_ring) == 0);
	}
#endif

	/* Suspend pending fetches at flow ring delete request */
	pciedev_flow_ring_data_cancel(pciedev, flowid, FALSE, 0);

#ifdef WLCFP
	/* Clear the ROAM_CHECK flag before deletion */
	flow_ring->status &= ~FLOW_RING_ROAM_CHECK;
#endif /* WLCFP */

	/* Check if any packets are pending if nothing is pending send response now */
	if (MSGBUF_WR(flow_ring) == MSGBUF_RD(flow_ring)) {
		if (pciedev->fastdeletering) {
			flow_ring->delete_idx = MSGBUF_WR(flow_ring);
			FLOW_RING_FAST_DELETE_SET(flow_ring);
		}
		if ((flow_ring->d2h_q_txs_pending == 0) &&
			(flow_ring->pktinflight == 0)) {
			return pciedev_send_flow_ring_delete_resp(pciedev, flowid,
				BCMPCIE_SUCCESS, p);
		}
		flow_ring->status |= FLOW_RING_DELETE_RESP_PENDING;
		return BCME_OK;
	}

	if (pciedev->fastdeletering) {
		FLOW_RING_FAST_DELETE_SET(flow_ring);
		flow_ring->delete_idx = MSGBUF_RD(flow_ring);
	}

	if (FLOW_RING_FAST_DELETE_ISSET(flow_ring) &&
		(flow_ring->pktinflight == 0) && (MSGBUF_V2R_PKTS(flow_ring) == 0) &&
		(MSGBUF_SPP_PKTS(flow_ring)  == 0)) {
		if (flow_ring->d2h_q_txs_pending == 0) {
			return pciedev_send_flow_ring_delete_resp(pciedev, flowid,
				BCMPCIE_SUCCESS, p);
		}
		flow_ring->status |= FLOW_RING_DELETE_RESP_PENDING;
		return BCME_OK;
	}
	/* Delete Resp will come after all packets are drained */
	flow_ring->status |= FLOW_RING_DELETE_RESP_PENDING;
	return pciedev_flush_flow_ring(pciedev, flowid);
}

int
pciedev_send_flow_ring_delete_resp(struct dngl_bus * pciedev, uint16 flowid,
	uint32 status, void *del_req_p)
{
	flowring_t	*flow_ring;
	ctrl_completion_item_t ctrl_cmplt;
	tx_flowring_delete_request_t *del_req = (tx_flowring_delete_request_t *)del_req_p;

	PCI_TRACE(("pciedev_send_flow_ring_delete_resp: flowid=%d\n", flowid));

	if (!FLOWRING_ID_VALID(pciedev, flowid)) {
		flow_ring = NULL;
	} else {
		/* get flow ring on device data base TBD */
		flow_ring = pciedev->h2d_submitring_ptr[flowid];
	}
	if (!(flow_ring || del_req)) {
		TRAP_DUE_NULL_POINTER(("Trapping for NULL at flowring=0x%x  del_req=0x%x\n",
			(uint32)flow_ring, (uint32)del_req));
		ASSERT(0);
		/* ASSERT compiles out in production; without this, the else branch below
		 * would dereference del_req while it is NULL.
		 */
		return BCME_ERROR;
	}

	/* Before sending response, make sure pktinflight is zero */
	if ((flow_ring != NULL) && (flow_ring->pktinflight != 0)) {
		TRAP_IN_PCIEDRV(("TRAP: flowid: %d pktinflight is non-zero %d !!!\n", flowid,
			flow_ring->pktinflight));
	}

	/* Prepare the response */
	memset(&ctrl_cmplt, 0, sizeof(ctrl_completion_item_t));
	ctrl_cmplt.txfl_delete_resp.cmplt.status = status;
	ctrl_cmplt.txfl_delete_resp.msg.msg_type = MSG_TYPE_FLOW_RING_DELETE_CMPLT;
	if (flow_ring) {
		ctrl_cmplt.txfl_delete_resp.cmplt.flow_ring_id = flow_ring->cmn.ringid;
		ctrl_cmplt.txfl_delete_resp.msg.if_id = flow_ring->ifindex;
		ctrl_cmplt.txfl_delete_resp.msg.request_id = flow_ring->request_id;
		if (pciedev->fastdeletering && FLOW_RING_FAST_DELETE_ISSET(flow_ring)) {
			/* transfer the read_idx for which the deletering started. */
			ASSERT(flow_ring->delete_idx == MSGBUF_RD(flow_ring));
			ctrl_cmplt.txfl_delete_resp.read_idx = flow_ring->delete_idx;
		}
	} else {
		ctrl_cmplt.txfl_delete_resp.cmplt.flow_ring_id = del_req->flow_ring_id;
		ctrl_cmplt.txfl_delete_resp.msg.if_id = del_req->msg.if_id;
		ctrl_cmplt.txfl_delete_resp.msg.request_id = del_req->msg.request_id;
	}

	/* Sanity check for flow ring states before sending delete response */
	if (flow_ring) {
		ASSERT(MSGBUF_SPP_PKTS(flow_ring) == 0);
		ASSERT(MSGBUF_V2R_PKTS(flow_ring) == 0);
		ASSERT(flow_ring->pktinflight == 0);
		ASSERT(flow_ring->d2h_q_txs_pending == 0);
		ASSERT(!FLOW_RING_SUP_PEND_ISSET(flow_ring));
		ASSERT(!pciedev->txpost_sendup_block);
	}

	/* Add the response to the local queue */
	if (pciedev_schedule_ctrl_cmplt(pciedev, &ctrl_cmplt) != BCME_OK) {
		if (!flow_ring) {
			PCI_ERROR(("%d: Send delete response error: can't send ctrl compl\n",
				flowid));
			return BCME_ERROR;
		}
		flow_ring->status |= FLOW_RING_DELETE_RESP_RETRY;
		pciedev->ctrl_resp_q->num_flow_ring_delete_resp_pend++;
		return BCME_ERROR;
	}
	/* flow_ring null means we got non-active ringid from host, we should
	 * have taken care as del_req(valid pointer), and should have all data
	 * needed to send the response as done above, Lets return from here as we are done
	 */
	if (!flow_ring) {
		PCI_TRACE(("pciedev_send_flow_ring_delete_resp: non-active ringid from host\n"));
		return BCME_OK;
	}

	/* If flow is not inited yet, it implies lcl_pool is not allocated as well.
	 * Just return the deletion err to host and not to remove flowring.
	 */
	if (!MSGBUF_INITED(flow_ring)) {
		PCI_ERROR(("%s: del a non-inited flow!\n", __FUNCTION__));
		pciedev->h2d_submitring_ptr[flowid] = NULL;
		return BCME_NOTREADY;
	}

	if (flow_ring->pktinflight) {
		/* Calls WL subsystem, flushes any software q and TXFIFO q packets */
		dngl_flowring_update(pciedev->dngl, flow_ring->ifindex,
			flowid, MSGBUF_TID(flow_ring), (uint8 *)flow_ring->da,
			FLOW_RING_FLUSH, &(flow_ring->scb_flowid),
			&MSGBUF_FLOW_TYPE(flow_ring));
	}

	/* Reset SQS layer pkt counts at flow ring delete */
	pciedev_sqs_msgbuf_deinit(pciedev, flow_ring);

	/* De-Link the flowring and SCB flow */
	dngl_flowring_update(pciedev->dngl, flow_ring->ifindex,
		flowid, MSGBUF_TID(flow_ring), (uint8 *)flow_ring->da,
		FLOW_RING_DELETE, &(flow_ring->scb_flowid),
		&MSGBUF_FLOW_TYPE(flow_ring));

	/* If the work item made it to the queue, it will be sent
	 * when resources are available so continue with the delete
	 */

	/* Remove flow ring from active flowring list */
	pciedev_process_remove_flowring(pciedev, flow_ring);

	pciedev_free_msgbuf_flowring(pciedev, flow_ring);

	pciedev->h2d_submitring_ptr[flowid] = NULL;
	flow_ring->status &= ~FLOW_RING_DELETE_RESP_PENDING;

	if (dll_empty(&pciedev->active_flowring_list)) {
		PCIEDEV_TXCPL_COMMIT_PEND_ITEMS(pciedev);
	}

	PCI_TRACE(("%s: wr %d rd %d pktinflight %d wr_pend %d fetch_pending %d id %d\n",
		__FUNCTION__, MSGBUF_WR(flow_ring), MSGBUF_RD(flow_ring),
		flow_ring->pktinflight, MSGBUF_WR_PEND(flow_ring),
		MSGBUF_V2R_PKTS(flow_ring), flow_ring->cmn.ringid));

	/* If this is for a previous response that could not be sent
	 * decrement the counter and clear the status bit
	 */
	if ((pciedev->ctrl_resp_q->num_flow_ring_delete_resp_pend) &&
		(flow_ring->status & FLOW_RING_DELETE_RESP_RETRY)) {
		pciedev->ctrl_resp_q->num_flow_ring_delete_resp_pend--;
		flow_ring->status &= ~FLOW_RING_DELETE_RESP_RETRY;
	}

	/* informs HWA subsystem about the FLOW_RING_DELETE operation */
	hwa_txpost_frc_table_reset(hwa_dev, flowid);

	return BCME_OK;
} /* pciedev_send_flow_ring_delete_resp */

void
pciedev_process_flow_ring_flush_rqst(struct dngl_bus * pciedev, void *p)
{
	flowring_t	*flow_ring;
	tx_flowring_flush_request_t *flow_ring_flush_req = (tx_flowring_flush_request_t *)p;
	uint16 flowid;

	flowid = ltoh16(flow_ring_flush_req->flow_ring_id);

	if (!FLOWRING_ID_VALID(pciedev, flowid)) {
		PCI_ERROR(("%d: flow flush error: invalid flowid\n",
			flowid));
		return pciedev_send_flow_ring_flush_resp(pciedev,
			flowid, BCMPCIE_RING_ID_INVALID, p);
	}

	/* get flow ring on device data base TBD */
	flow_ring = pciedev->h2d_submitring_ptr[flowid];
	if (flow_ring == NULL) {
		PCI_ERROR(("%d: flow flush error: invalid ringptr\n",
			flowid));
		return pciedev_send_flow_ring_flush_resp(pciedev,
			flowid, BCMPCIE_RING_ID_INVALID, p);
	}
	flow_ring->request_id = flow_ring_flush_req->msg.request_id;
	/* Check if any packets are pending if nothing is pending send response now */
	if (MSGBUF_WR(flow_ring) == MSGBUF_RD(flow_ring)) {
		pciedev_send_flow_ring_flush_resp(pciedev, flowid,
			BCMPCIE_SUCCESS, p);
		return;
	}
	flow_ring->status |= FLOW_RING_FLUSH_RESP_PENDING;
	pciedev_flush_flow_ring(pciedev, flowid);
}

void
pciedev_send_flow_ring_flush_resp(struct dngl_bus * pciedev, uint16 flowid,
	uint32 status, void *p)
{
	flowring_t	*flow_ring;
	ctrl_completion_item_t ctrl_cmplt;
	tx_flowring_flush_request_t *flush_req = (tx_flowring_flush_request_t *)p;

	PCI_TRACE(("pciedev_send_flow_ring_flush_resp: flowid=%d\n", flowid));

	if (!FLOWRING_ID_VALID(pciedev, flowid)) {
		flow_ring = NULL;
	} else {
		/* get flow ring on device data base TBD */
		flow_ring = pciedev->h2d_submitring_ptr[flowid];
		if (!(flow_ring || flush_req)) {
			TRAP_DUE_NULL_POINTER(("Trap for NULL at flowring=0x%x flush_req=0x%x\n",
				(uint32)flow_ring, (uint32)flush_req));
			ASSERT(0);
		}
	}

	memset(&ctrl_cmplt, 0, sizeof(ctrl_completion_item_t));
	ctrl_cmplt.txfl_flush_resp.msg.msg_type = MSG_TYPE_FLOW_RING_FLUSH_CMPLT;
	ctrl_cmplt.txfl_flush_resp.cmplt.status = status;
	if (flow_ring) {
		ctrl_cmplt.txfl_flush_resp.msg.if_id = flow_ring->ifindex;
		ctrl_cmplt.txfl_flush_resp.msg.request_id = flow_ring->request_id;
		ctrl_cmplt.txfl_flush_resp.cmplt.flow_ring_id = flow_ring->cmn.ringid;
	} else {
		ctrl_cmplt.txfl_flush_resp.cmplt.flow_ring_id = flush_req->flow_ring_id;
		ctrl_cmplt.txfl_flush_resp.msg.if_id = flush_req->msg.if_id;
		ctrl_cmplt.txfl_flush_resp.msg.request_id = flush_req->msg.request_id;
	}

	if (pciedev_schedule_ctrl_cmplt(pciedev, &ctrl_cmplt) != BCME_OK) {
		if (!flow_ring) {
			PCI_ERROR(("%d: Send flush response error: can't send ctrl compl\n",
				flowid));
			return;
		}
		flow_ring->status |= FLOW_RING_FLUSH_RESP_RETRY;
		pciedev->ctrl_resp_q->num_flow_ring_flush_resp_pend++;
		return;
	}
	/* flow_ring null means we got non-active ringid from host, we should
	 * have taken care as flush_req(valid pointer), and should have all data
	 * needed to send the response as done above, Lets return from here as we are done
	 */
	if (!flow_ring) {
		PCI_TRACE(("pciedev_send_flow_ring_flush_resp: non-active ringid from host\n"));
		return;
	}

	/* If the work item made it to the queue, it will be sent
	 * when resources are available
	 */
	flow_ring->status &= ~FLOW_RING_FLUSH_RESP_PENDING;

	/* If this is for a previous response that could not be sent
	 * decrement the counter and clear the status bit
	 */
	if ((pciedev->ctrl_resp_q->num_flow_ring_flush_resp_pend) &&
		(flow_ring->status & FLOW_RING_FLUSH_RESP_RETRY)) {
		pciedev->ctrl_resp_q->num_flow_ring_flush_resp_pend--;
		flow_ring->status &= ~FLOW_RING_FLUSH_RESP_RETRY;
	}
}

/* In case a flowring is flushed or deleted from host, all packets linked to the corresponding
 * flowid need to be freed as soon as possible. This function is called indirectly from
 * wl_send_cb in case packet fetching is used.
 * When this function is called, ioctl_buf should contain the flowid.
 * If flowring is not inited or flush is pending, the ioctl_buf will be set to 1.
 * In all other cases, ioctl_buf will be set to 0.
 */
uint32
pciedev_flow_ring_flush_pending(struct dngl_bus *pciedev, char *ioctl_buf,
	uint32 inlen, uint32 *outlen)
{
	flowring_t *flow_ring;
	uint16 flowid;

	/* Expecting uint16 flowid in ioctl_buf, so inlen should be 2 bytes */
	if (inlen != 2) {
		return BCME_BADARG;
	}

	flowid = *(uint16*)ioctl_buf;

	if (!FLOWRING_ID_VALID(pciedev, flowid)) {
		PCI_ERROR(("%s: %d invalid flowid\n",
			__FUNCTION__, flowid));
		return BCME_BADARG;
	}

	flow_ring = pciedev->h2d_submitring_ptr[flowid];
	ASSERT(flow_ring != NULL);

	if (!MSGBUF_INITED(flow_ring) || (flow_ring->status & FLOW_RING_FLUSH_PENDING)) {
		*(uint16*)ioctl_buf = 1;
	} else {
		*(uint16*)ioctl_buf = 0;
	}

	return BCME_OK;
}

static void
pciedev_free_msgbuf_flowring(struct dngl_bus *pciedev, flowring_t *flow_ring)
{
	PCI_TRACE(("pciedev_free_msgbuf_flowring\n"));

	if (flow_ring != NULL) {
		ASSERT(flow_ring->d2h_q_txs_pending == 0);
		MSGBUF_SET_INITED(flow_ring, FALSE);
		flow_ring->cmn.wr_pending = flow_ring->cmn.fetch_ptr = 0;
		pciedev_free_flowring_allocated_info(pciedev, flow_ring);

		/* reset sqs q counters */
		pciedev_sqs_msgbuf_q_reset(pciedev, flow_ring);

		MSGBUF_RD(flow_ring) = 0;

		MSGBUF_WR_PEEKED(flow_ring) = 0;

#if defined(SBTOPCIE_INDICES)
		/* Sync the read index with host mem */
		pciedev_sync_dmaindex_h2d_rd(pciedev, &flow_ring->cmn);
#endif /* SBTOPCIE_INDICES */

		flow_ring->scb_flowid = PCIEDEV_SCB_FLOWID_INVALID(pciedev);
		if (pciedev->fastdeletering) {
		    FLOW_RING_FAST_DELETE_RESET(flow_ring);
		}
	}
}

int
BCMPAGEABLEFN(pciedev_dump_flow_ring)(flowring_t *flow_ring)
{
	PCI_ERROR((
		"ring: txfl, ID %d, phase %d, rd_ptr 0x%08x, wr_ptr 0x%08x\n",
		flow_ring->cmn.ringid, MSGBUF_CURPHASE(flow_ring),
		(uint32)MSGBUF_RD_PTR(flow_ring), (uint32)MSGBUF_WR_PTR(flow_ring)));

	PCI_ERROR(("pcie_ipc_ring_mem 0x%08x" HADDR64_FMT "\n",
		(uint32)MSGBUF_IPC_RING_MEM(flow_ring), HADDR64_VAL(MSGBUF_HADDR64(flow_ring))));

	PCI_ERROR((
		"Flow Init %d Addr :"MACF" tid/ac=%d if=%d status=%d handle=%d\n",
		MSGBUF_INITED(flow_ring), ETHERP_TO_MACF(flow_ring->da),
		MSGBUF_TID(flow_ring), flow_ring->ifindex,
		flow_ring->status, flow_ring->scb_flowid));

	PCI_ERROR(("RP %d RDp %d WR %d WRp %d, Pktinflight %d\n",
		MSGBUF_RD(flow_ring), flow_ring->cmn.fetch_ptr,
		MSGBUF_WR(flow_ring), MSGBUF_WR_PEND(flow_ring), flow_ring->pktinflight));
	PCI_ERROR(("d2h_q_txs_pending %d\n", flow_ring->d2h_q_txs_pending));

	PCI_ERROR(("-----------------------------------------\n"));
	return 0;
}

int /* Dump the active prio rings in the flowring scheduler */
BCMPAGEABLEFN(pciedev_dump_prio_rings)(struct dngl_bus * pciedev)
{
	struct dll * cur;
	flowring_t *flow_ring;

	PCI_ERROR(("\n\n******************************************\n"));

	cur = dll_head_p(&pciedev->active_flowring_list);
	while (!dll_end(cur, &pciedev->active_flowring_list)) {
		flow_ring = CONTAINEROF(cur, flowring_t, node);
		BCM_REFERENCE(flow_ring);

		PCI_ERROR(("Ring: txfl, ID %d, tid_ac %d, ifidx %d\n",
			flow_ring->cmn.ringid, flow_ring->tid_ac, flow_ring->ifindex));

		PCI_ERROR(("\tMax fetch count %d Pktinflight %d Fetch pending (%d, %d, %d)"
			"spp pend %d\n", PCIEDEV_MAX_PACKETFETCH_COUNT,
			flow_ring->pktinflight, MSGBUF_V2R_SCHED(flow_ring),
			MSGBUF_V2R_UNSCHED(flow_ring), MSGBUF_V2R_SUPPRESS(flow_ring),
			MSGBUF_SPP_PKTS(flow_ring)));

		PCI_ERROR(("\tAddr :"MACF", RP %d RDp %d WR %d\n\n", ETHERP_TO_MACF(flow_ring->da),
			MSGBUF_RD(flow_ring), flow_ring->cmn.fetch_ptr,
			MSGBUF_WR(flow_ring)));

		cur = dll_next_p(cur);
	}
	PCI_ERROR(("+++++++++++++++++++++++++++++++++++++++++\n"));

	return BCME_OK;

} /* pciedev_dump_prio_rings */

/**
 * Delink a scb flowid from bus layer
 * Loop through all valid flowrings to check for any linked flows
 */
void
pciedev_scb_flow_delink(struct dngl_bus * pciedev, uint16 scb_flowid)
{
	flowring_t *flow_ring;	/* flow ring hdl */
	struct dll *cur;		/* d11 hdl */

	cur = dll_head_p(&pciedev->active_flowring_list);
	while (!dll_end(cur, &pciedev->active_flowring_list)) {
		/* List of flowrings in the given priority */
		flow_ring = CONTAINEROF(cur, flowring_t, node);

		/* Check for matching scb_flowid */
		if (flow_ring->scb_flowid != scb_flowid) {
			cur = dll_next_p(cur);
			continue;
		}

		flow_ring->scb_flowid = PCIEDEV_SCB_FLOWID_INVALID(pciedev);

		PCI_TRACE(("%s: Ringid %d  scb flowid %d tid %d\n",
			__FUNCTION__, flow_ring->cmn.ringid, scb_flowid,
			MSGBUF_TID(flow_ring)));

		/* Give a chance to do relink if it's just roaming in STA mode */
		if (MSGBUF_FLOW_TYPE(flow_ring) == FLOWRING_TYPE_STA)
			flow_ring->status |= FLOW_RING_ROAM_CHECK;

		/* next node */
		cur = dll_next_p(cur);
	}
}

#if defined(BCM_BUZZZ) && defined(BCM_BUZZZ_STREAMING_BUILD)
#if defined(BCM_BUZZZ_HDR_BUILD)
extern struct dngl_bus *dongle_bus;

uintptr BCMFASTPATH /* Log active flowring info, in buzzz log preamble */
bcm_buzzz_hdr_bus(uintptr bcm_buzzz_cur, uintptr bcm_buzzz_end)
{
	uint32          free_space;
	flowring_t   * flow_ring;
	uint16          ring_idx;          // iter through h2d_submitring_ptr[]
	uint16          ring_cnt;          // number of flowrings logged
	const uint16    ring_max    = 256; // max flowrings that may be logged
	struct dngl_bus * pciedev   = dongle_bus;

	bcm_buzzz_hdr_log_t         * bcm_buzzz_hdr_log;
	bcm_buzzz_hdr_bus_ring_t    * bcm_buzzz_hdr_bus_ring;

	free_space  = (uint32)(bcm_buzzz_end - bcm_buzzz_cur);

	if ((pciedev == NULL) || (free_space <= sizeof(bcm_buzzz_hdr_log_t)))
		return bcm_buzzz_cur;

	bcm_buzzz_hdr_log       = (bcm_buzzz_hdr_log_t *)bcm_buzzz_cur;
	bcm_buzzz_hdr_bus_ring  = (bcm_buzzz_hdr_bus_ring_t *)
	                          (bcm_buzzz_hdr_log + 1);
	ring_cnt    = 0;
	free_space -= sizeof(bcm_buzzz_hdr_log_t);

	for (ring_idx = BCMPCIE_H2D_MSGRING_TXFLOW_IDX_START;
	     (FLOWRING_ID_VALID(pciedev, ring_idx) &&
	         (free_space >= sizeof(bcm_buzzz_hdr_bus_ring_t)) &&
	         (ring_cnt < ring_max));
	     ring_idx++)
	{
		flow_ring = (flowring_t *)pciedev->h2d_submitring_ptr[ring_idx];
		if ((flow_ring != NULL) && MSGBUF_INITED(flow_ring))
		{
			bcm_buzzz_hdr_bus_ring->idx         = flow_ring->cmn.ringid;
			bcopy(flow_ring->da, bcm_buzzz_hdr_bus_ring->ea,
			      ETHER_ADDR_LEN);
			bcm_buzzz_hdr_bus_ring->rd          = MSGBUF_RD(flow_ring);
			bcm_buzzz_hdr_bus_ring->rd_pend     = flow_ring->cmn.fetch_ptr;
			bcm_buzzz_hdr_bus_ring->wr          = MSGBUF_WR(flow_ring);
			bcm_buzzz_hdr_bus_ring->scb_flowid  = flow_ring->scb_flowid;
			bcm_buzzz_hdr_bus_ring->max512      = MSGBUF_MAX(flow_ring) / 512;
			bcm_buzzz_hdr_bus_ring->tid         = MSGBUF_TID(flow_ring);

			bcm_buzzz_hdr_bus_ring++;
			ring_cnt++;
			free_space -= sizeof(bcm_buzzz_hdr_bus_ring_t);
		}
	} // iterate to max_h2d_rings, or no free_space

	// Setup BUS sub-system's section header
	bcm_buzzz_hdr_log->id   = BCM_BUZZZ_HDR_BUS;
	bcm_buzzz_hdr_log->u8   = 1; /* TxPost flowring type = 1,  */
	bcm_buzzz_hdr_log->u16  = ring_cnt;

	return (uintptr)bcm_buzzz_hdr_bus_ring; // for use as bcm_buzzz_cur

}   /* bcm_buzzz_hdr_bus */
#endif /* BCM_BUZZZ_HDR_BUILD */
#endif /* BCM_BUZZZ && BCM_BUZZZ_STREAMING_BUILD */

int
pciedev_flush_flowrings_pend_resp(struct dngl_bus *pciedev)
{
	flowring_t *flow_ring;
	struct dll * cur;

	cur = dll_head_p(&pciedev->active_flowring_list);
	while (!dll_end(cur, &pciedev->active_flowring_list)) {
		flow_ring = CONTAINEROF(cur, flowring_t, node);
		if ((flow_ring->status & FLOW_RING_DELETE_RESP_RETRY) ||
			(flow_ring->status & FLOW_RING_FLUSH_RESP_RETRY)) {
			pciedev_process_pending_flring_resp(pciedev,
				flow_ring);
			return BCME_OK;
		}
		/* next node */
		cur = dll_next_p(cur);
	}

	return BCME_OK;
}

#ifdef WLCFP
/* Check for CFP capability given a HWA packet list.
 * Fill up hwa_cfp_tx_info for HWA to enquue packet to CFP layer.
 */
void
pciedev_hwa_cfp_tx_enabled(struct dngl_bus *pciedev, uint32 flowid,
	uint16 eth_type, uint8 prio, uint32 pktlist_count,
	hwa_cfp_tx_info_t *hwa_cfp_tx_info)
{
	flowring_t *flow_ring;
	union {
		uint32 not_capable;
		struct {
			uint8 disabled;
			uint8 reuse_seq;
			uint8 eapol_pkt;
			uint8 __pad;
		} flags;
	} cfp;		/* Aggregate all conditional checks to one uint32 */

	/* Local Initialization */
	cfp.not_capable = 0U;

	/* Retrieve Flow ring ptr */
	flow_ring = pciedev->h2d_submitring_ptr[flowid];
	ASSERT(flow_ring);

	/* Check if CFP enabled for the flow ring */
	cfp.flags.disabled = !wlc_cfp_tx_enabled(FD_CFP_UNIT, flow_ring->scb_flowid,
		MSGBUF_TID(flow_ring), &(hwa_cfp_tx_info->expiry_time));

	/* Check for 802.1X packet
	 *
	 * 802.1X packets are never chained, count would be always 1.
	 * So check for eth type only for pkt_cnt = 1
	 */
	cfp.flags.eapol_pkt = ((pktlist_count == 1) &&
		(eth_type == ETHER_TYPE_802_1X));

	/* Assign the priority base on flow ring tid or prio in first packet */
	hwa_cfp_tx_info->pktlist_prio = MSGBUF_TID(flow_ring);

	/* Return CFP Flowid */
	hwa_cfp_tx_info->scb_flowid = flow_ring->scb_flowid;

	/* Finally , Check for CFP capable */
	hwa_cfp_tx_info->cfp_capable = (cfp.not_capable == 0);
}
#endif /* WLCFP */

/* Return the current flow ring state.
 *	FLOW_RING_STATE_ACTIVE
 *	FLOW_RING_STATE_SUPPRESS_PEND
 *	FLOW_RING_STATE_FLUSH_PEND
 *
 * For flow ring suppressed and fast delete cases,
 * read ptr shouldnt be updated
 * tx complete shouldnt be sent to host
 */
uint16
pciedev_flowring_state_get(struct dngl_bus *pciedev, uint16 flowid)
{
	flowring_t *flow_ring;

	flow_ring = pciedev->h2d_submitring_ptr[flowid];

	ASSERT(flow_ring);
	if (FLOW_RING_SUP_PEND_ISSET(flow_ring) ||
		FLOW_RING_FAST_DELETE_ISSET(flow_ring)) {
		return FLOW_RING_STATE_SUPPRESS_PEND;
	} else if (!PCIEDEV_SCB_FLOWID_VALID(pciedev, flow_ring->scb_flowid) ||
		(flow_ring->status & FLOW_RING_FLUSH_PENDING)) {
		return FLOW_RING_STATE_FLUSH_PEND;
	} else {
		return FLOW_RING_STATE_ACTIVE;
	}
}

/* Get flowring pointer for HWA processing */
flowring_t *
pciedev_hwa_get_flowring(struct dngl_bus *pciedev, uint16 flowid)
{
	flowring_t *flow_ring;

	flow_ring = pciedev->h2d_submitring_ptr[flowid];
	if (flow_ring == NULL) {
		OSL_SYS_HALT();
	}

	return flow_ring;
}

void
pciedev_hwa_process_pending_flring_resp(struct dngl_bus *pciedev, uint16 ringid)
{
	flowring_t *flow_ring = pciedev->h2d_submitring_ptr[ringid];

	if (flow_ring &&
		(flow_ring->status & (FLOW_RING_FLUSH_PENDING | FLOW_RING_DELETE_RESP_PENDING))) {
		pciedev_process_pending_flring_resp(pciedev, flow_ring);
	}
}

void
hwa_upd_last_queued_flowring(struct dngl_bus * pciedev, uint16 ringid)
{
#if defined(SBTOPCIE_INDICES)
	pciedev_upd_last_queued_flowring(pciedev, ringid);
#endif /* SBTOPCIE_INDICES */
}

void
hwa_sync_flowring_read_ptrs(struct dngl_bus *pciedev)
{
#if defined(SBTOPCIE_INDICES)
	pciedev_sync_flowring_read_ptrs(pciedev);
#endif /* SBTOPCIE_INDICES */
}

int
pciedev_update_multiple_txstatus(struct dngl_bus *pciedev, uint16 flowid, bool hold, void *p)
{
	uint8 frag_num;

	if (PKTNEXT(pciedev->osh, p)) {
		PCI_ERROR(("%s: p @ %p has next @ %p\n", __FUNCTION__, p,
			PKTNEXT(pciedev->osh, p)));
		ASSERT(0);
	}

	/* frag_num could be 0 (pkt fetch), always update first one */
	frag_num = PKTFRAGTOTNUM(pciedev->osh, p);
	ASSERT(frag_num <= HWA_PP_PKT_FRAGINFO_MAX);

	pciedev_update_txstatus(pciedev, flowid, hold, frag_num ? frag_num : 1);

	return BCME_OK;
} /* pciedev_update_multiple_txstatus */

int
pciedev_queue_multiple_txstatus(struct dngl_bus *pciedev, uint32 pktid, uint8 ifindx, uint16 ringid,
	uint16 txstatus, void *p)
{
	uint8 frag_num, idx;
#ifdef BCM_BUZZZ_LAT_CHAIN
	uint16 total = 0;
	void *p1 = p;
#endif /* BCM_BUZZZ_LAT_CHAIN */
#ifdef BCM_PCAP
	bool pcap_first_msdu;
	bool txcopy_msdus = FALSE;
#endif
	uint8 pcap_val = PCAP_TXCPL_NONE;
	uint16 pcap_pktdata_lsb16 = 0;

#ifdef BCM_PCAP
	pcap_first_msdu = pciedev->pcap_config & WLC_PCAP_TX_FIRST_MSDU ? TRUE : FALSE;
#endif /* BCM_PCAP */

	if (PKTNEXT(pciedev->osh, p)) {
		PCI_ERROR(("XXX: pciedev_queue_multiple_txstatus: p @ %p has next @ %p\n",
			p, PKTNEXT(pciedev->osh, p)));
		ASSERT(0);
	}

	/* frag_num could be 0 (pkt fetch) */
	frag_num = PKTFRAGTOTNUM(pciedev->osh, p);
	ASSERT(frag_num <= HWA_PP_PKT_FRAGINFO_MAX);
#ifdef BCM_BUZZZ_LAT_CHAIN
	total += frag_num;
#endif /* BCM_BUZZZ_LAT_CHAIN */

#ifdef BCM_PCAP
	/* MPDU is marked as copy, only copy when NOT configured for "first MSDU only" */
	txcopy_msdus = PKTMON(p) && !pcap_first_msdu;
	if (PKTMON(p)) {
		/* If EAPOL filter is enabled, mark MPDU as copy only on EAPOL frames */
		if (pciedev->pcap_config & WLC_PCAP_EAPOL) {
			if (wlc_pcap_pkt_8021x(p)) {
				ASSERT(frag_num == 1);
				pcap_val = PCAP_TXCPL_MPDU;
				pcap_pktdata_lsb16 = (uint16)PKTFRAGDATA_LO(pciedev->osh, p,
				                                            LB_FRAG1);
			} else {
				pcap_val = PCAP_TXCPL_NONE;
			}
		} else {
			if ((frag_num == 1) || (PKTISPKTFETCHED(pciedev->osh, p))) {
				pcap_val = PCAP_TXCPL_MPDU;
			} else {
				pcap_val = PCAP_TXCPL_AMSDU_FIRST;
			}
			pcap_pktdata_lsb16 = (uint16)PKTFRAGDATA_LO(pciedev->osh, p,
			                                            LB_FRAG1);
		}
	}
#endif /* BCM_PCAP */

	/* PCIEDEV_QUEUE_TXSTATUS must be successful because of
	 * hwa_txcple_resources_avail_check().
	 */
	/* First one */
	PCIEDEV_QUEUE_TXSTATUS(pciedev, pktid, ifindx, ringid, txstatus, pcap_val, 0,
	                       pcap_pktdata_lsb16);

	pcap_val = PCAP_TXCPL_NONE;

	for (idx = 1; idx < frag_num; idx++) {
#ifdef BCM_PCAP
		/* If PCAP_EAPOL is enabled, set PCAP_TXCPL_NONE for all MSDUs */
		if (((pciedev->pcap_config & WLC_PCAP_EAPOL) == 0) && txcopy_msdus) {
			pcap_val = (idx < (frag_num - 1)) ? PCAP_TXCPL_AMSDU_INTRM :
				PCAP_TXCPL_AMSDU_LAST;
			pcap_pktdata_lsb16 = (uint16)PKTFRAGDATA_LO(pciedev->osh, p,
			                                            idx);
		}
#endif /* BCM_PCAP */

		/* Others */
		PCIEDEV_QUEUE_TXSTATUS(pciedev, PKTHOSTPKTID(p, idx),
			ifindx, ringid, txstatus, pcap_val, 0, pcap_pktdata_lsb16);
	}

#ifdef BCM_BUZZZ_LAT_CHAIN
	if (PKTHOSTPKTID(p1, 0)) {
		BUZZZ_KPI_LAT(KPI_PKTC_FWT4, 2, hton32(PKTHOSTPKTID(p1, 0)),
			(PKTFRAGFLOWRINGID(pciedev->osh, p1) & 0xFFFFu) |
			(total & 0xFFFFu) << 16);
	}
#endif /* BCM_BUZZZ_LAT_CHAIN */

	return BCME_OK;
}

void
pciedev_hwa_d2h_req_q_send(struct dngl_bus *pciedev)
{
	pciedev_queue_d2h_req_send(pciedev);
}
