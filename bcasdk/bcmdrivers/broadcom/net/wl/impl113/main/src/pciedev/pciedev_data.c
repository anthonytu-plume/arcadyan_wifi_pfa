/*
 * PCIEDEV timing critical datapath functions
 * compiled for performance rather than size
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
 * $Id: pciedev_data.c 880652 2026-10-15 10:04:48Z $
 */

/**
 * @file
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
#include <pciedev.h>
#include <pciedev_sqs.h>
#include <pciedev_dbg.h>
#include <pciedev_pcap.h>
#ifdef BCM_HMO_EVENT_RING
#include <pciedev_hmo_event.h>
#endif
#include <bcm_buzzz.h>
#include <bcmutils.h>
#include <msgtrace.h>
#if defined(LOGTRACE)
#include <dngl_logtrace.h>
#endif /* LOGTRACE */
#include <dngl_msgtrace.h>
#include <sbchipc.h>
#include <sbtopcie.h>
#if defined(WL_MONITOR) && !defined(WL_MONITOR_DISABLED)
#include <monitor.h>
#endif /* WL_MONITOR && WL_MONITOR_DISABLED */

#ifdef WLCFP
#include <802.3.h>
#endif

#include <hwa_lib.h>
#include <wlc_cfg.h>

#ifdef HNDPQP
#include <hnd_pqp.h>
#endif

#if defined(BCM_HMO_EVENT)
#include <rte.h>
#endif
/* Static definitions */
typedef int (*d2h_msg_handler)(struct dngl_bus *pciedev, void *p);
/* Static functions */
static bool pciedev_check_process_d2h_message(struct dngl_bus *pciedev, void *p,
	d2h_msg_handler *rtn);
static int pciedev_process_d2h_txmetadata(struct dngl_bus *pciedev, void *p);

static void pciedev_chained_rxpkt(struct dngl_bus *pciedev, void *p);

const uint8 tid_prio_map[] = {2, 0, 1, 3, 4, 5, 6, 7};
const uint8 AC_prio_map[] = {1, 0, 2, 3};
const uint8 tid2AC_map[] = {0, 1, 1, 0, 2, 2, 3, 3};
/** AC priority map for lossless roaming */
const uint8 AC_prio_llr_map[] = {1, 0, 2, 3, 4, 4, 4, 4};
const uint8 tid2AC_llr_map[] = {0, 1, 2, 3, 3, 3, 3, 3};

static void pciedev_chained_rxpkt(struct dngl_bus *pciedev, void *p);

uint16 pciedev_unsched_v2r_request(struct dngl_bus * pciedev, flowring_t *flow_ring);

/**
 * Host can request device to 'flush' a flow ring, by issuing either a 'flush' or a 'delete'
 * message. When the ring is flushed, firmware has to send a 'flush complete' message to the host.
 *
 * If we have pending flush and need to drain more, fetch those; otherwise if there are pending
 * flush/delete response then send them now.
 */
void
pciedev_process_pending_flring_resp(struct dngl_bus * pciedev, flowring_t *flow_ring)
{
	ASSERT(flow_ring != NULL);

	PCI_TRACE(("pciedev_process_pending_flring_resp: ringid=%d; flow_ring->status:0x%x\n",
		flow_ring->cmn.ringid, flow_ring->status));

	/* Read ptrs are not sycned up in txpost sendup path
	 * Wait till the block is removed
	 */
	if (pciedev->txpost_sendup_block)
		return;

	if ((flow_ring->pktinflight == 0) && (MSGBUF_V2R_PKTS(flow_ring) == 0) &&
		(flow_ring->d2h_q_txs_pending == 0) && (MSGBUF_SPP_PKTS(flow_ring) == 0) &&
		((MSGBUF_WR(flow_ring) == MSGBUF_RD(flow_ring)) ||
		FLOW_RING_FAST_DELETE_ISSET(flow_ring))) {
		flow_ring->status &= ~FLOW_RING_FLUSH_PENDING;
		if (flow_ring->status & FLOW_RING_FLUSH_RESP_PENDING) {
			pciedev_send_flow_ring_flush_resp(pciedev, flow_ring->cmn.ringid,
			BCMPCIE_SUCCESS, NULL);
		} else if (flow_ring->status & FLOW_RING_DELETE_RESP_PENDING) {
			PCIEDEV_TXCPL_COMMIT_PEND_ITEMS(pciedev);
			pciedev_send_flow_ring_delete_resp(pciedev, flow_ring->cmn.ringid,
			BCMPCIE_SUCCESS, NULL);
		}
	} else {
		/* Forcefully fetch packets outside of scheduler */
		sqs_fetch_packets_force(pciedev, flow_ring);
	}
}

/** Temp PULL model/partial push : Check for write pointer updates from all data flow rings */
void
pciedev_schedule_flow_ring_read_buffer(struct dngl_bus *pciedev, bool ring_update)
{
	flowring_t *flow_ring;
	struct dll *cur, *last_fetch_node_bkp;
	int v2r_request = 0;
	bool sqs_fetch_allowed = TRUE;
	uint8 tid_ac;
	uint16 new_v_pkts = 0;
#ifdef WLTAF
	bool taf_schedule = FALSE;
#endif /* WLTAF */
	bool flr_update = FALSE;
	bool bts_enable = FALSE;

	BCM_REFERENCE(flr_update);
	if (pciedev_ds_in_host_sleep(pciedev)) {
		return;
	}

	/* To avoid recursive strides if any pktfree happens */
	if (pciedev->sqs_stride_in_progress) {
		PCI_ERROR(("%s: SQS stride in progress\n", __FUNCTION__));
		return;
	}
	pciedev->sqs_stride_in_progress = TRUE;

	/* start from the last fetch node to be fair to all rings */
	cur = dll_next_p(pciedev->last_fetch_node);
	last_fetch_node_bkp = pciedev->last_fetch_node;

	/* loop through all active flow rings */
	while (1) {
		/* skip the head node which does not hold any info */
		if (dll_end(cur, &pciedev->active_flowring_list))
			goto nextnode;

		flow_ring = CONTAINEROF(cur, flowring_t, node);

		/* Remap the flowring priority */
		tid_ac = MSGBUF_TID(flow_ring);

		/* Force to fetch flow ring work items. */
		if (flow_ring->status & FLOW_RING_FLUSH_PENDING) {
			sqs_fetch_packets_force(pciedev, flow_ring);
			goto nextnode;
		}

		/* Give a chance to do relink if it's just roaming. */
		if ((flow_ring->scb_flowid == PCIEDEV_SCB_FLOWID_INVALID(pciedev)) &&
			(flow_ring->status & FLOW_RING_ROAM_CHECK)) {
			int response_cfp;
			response_cfp = dngl_flowring_update(pciedev->dngl,
				flow_ring->ifindex,
				flow_ring->cmn.ringid, tid_ac,
				flow_ring->da, FLOW_RING_CREATE,
				&flow_ring->scb_flowid,
				&MSGBUF_FLOW_TYPE(flow_ring));

			if (response_cfp == BCME_OK) {
				PCI_PRINT(("CFP relink succeeded for ringid<%d>"
					" RD<%u> WR<%u> fetch_ptr<%u> wr_peeked<%u>\n",
					flow_ring->cmn.ringid,
					MSGBUF_RD(flow_ring), MSGBUF_WR(flow_ring),
					flow_ring->cmn.fetch_ptr,
					MSGBUF_WR_IDX_PEEKED(flow_ring)));
				/* Sync the wr_peeked pointer */
				MSGBUF_WR_IDX_PEEKED(flow_ring) = flow_ring->cmn.fetch_ptr;
#ifdef PCIE_HBQD
				/* Reset peeked queue depth to 0 */
				MSGBUF_WR_QD_PEEKED(flow_ring) = 0;
#endif

				ASSERT(MSGBUF_V_PKTS(flow_ring) == 0);
				ASSERT(MSGBUF_SPP_PKTS(flow_ring) == 0);
			}
			flow_ring->status &= ~FLOW_RING_ROAM_CHECK;
		}

		if (!PCIEDEV_SCB_FLOWID_VALID(pciedev, flow_ring->scb_flowid)) {
			PCI_TRACE(("%s: SQS flow is not ready\n", __FUNCTION__));
			goto nextnode;
		}

		if (FLOW_RING_FAST_DELETE_ISSET(flow_ring) ||
			!MSGBUF_READ_AVAIL_SPACE(flow_ring)) {
			goto nextnode;

		}

		if (FLOW_RING_SUP_PEND_RESET_READY(flow_ring)) {
			FLOW_RING_SUP_PEND_RESET(flow_ring);
		}

		/* New packets available in flow ring */
		flr_update |= (MSGBUF_WR_IDX_PEEKED(flow_ring) != MSGBUF_WR(flow_ring));

		/* Update virtual packets */
		new_v_pkts = msgbuf_vpkts_enq(pciedev, flow_ring);

		if (FLOW_RING_SUP_PEND_ISSET(flow_ring)) {
			goto nextnode;
		}

#ifdef WLTAF
		/* Trigger TAF scheduler under following conditions.
		 *
		 * If caller is msgbuf_ring interrupt,
		 *	TAF sched to be invoked only if new virtual packets are added.
		 * If caller is a timer call,
		 *	TAF sched to be invoked if any virtual packet exist.
		 */
		if (pciedev->taf_scheduler && !MSGBUF_BCMC(flow_ring)) {
			if (ring_update) {
				if (new_v_pkts) {
					taf_schedule = TRUE;
				}
			} else {
				if (MSGBUF_V_PKTS(flow_ring)) {
					taf_schedule = TRUE;
				}
			}
			v2r_request = 0;
		} else
#endif /* WLTAF */
		{
			if (!pciedev->bts_enable || MSGBUF_BCMC(flow_ring)) {
				v2r_request = pciedev_unsched_v2r_request(pciedev, flow_ring);
			} else {
				v2r_request = 0;
				if ((ring_update && new_v_pkts) || MSGBUF_V_PKTS(flow_ring)) {
					bts_enable = TRUE;
				}
			}
		}

		if (sqs_fetch_allowed && (v2r_request > 0)) {
			/* Forward v2r_request to sqs_v2r subsystem, to allocate
			 * lfrags, convert virtual to real, and pass up real on
			 * completion of DMA.
			 */
			int ret;

			ret = sqs_v2r_request(pciedev, flow_ring->cmn.ringid,
				v2r_request, SQS_CLIENT_UNSCHEDULED, FALSE);

			if (ret) {
				pciedev->last_fetch_node = cur;
			} else {
				/* Block the v2r fetch on the very first failure */
				sqs_fetch_allowed =  FALSE;
			}
		}

nextnode:
		if (cur == last_fetch_node_bkp)
			break;

		/* get next flow ring node */
		cur = dll_next_p(cur);
	} /* while(): loop through all active flow rings */

	pciedev->sqs_stride_in_progress = FALSE;

#ifdef WLTAF
	/* Trigger TAF release algorithm */
	if (taf_schedule) {
		wlc_sqs_taf_txeval_trigger(pciedev->wlc_ctx);
	}
#endif /* WLTAF */

	if (bts_enable) {
		wlc_sqs_bts_txeval_trigger(pciedev->wlc_ctx);
	}

#ifdef WLSPP
	/* Trigger SPP scheduler */
	if (flr_update) {
		wlc_spp_schedule(pciedev->wlc_ctx);
	}
#endif

} /* pciedev_schedule_flow_ring_read_buffer */

/**
 * This worklet was scheduled for Data Flow rings.
 * Pull the packets from the host and send up as required
 */
bool
pciedev_flow_schedule_worklet_fn(void *cbdata)
{
	struct dngl_bus *pciedev = (struct dngl_bus*)cbdata;

	pciedev_schedule_flow_ring_read_buffer(pciedev, FALSE);

	/* Don't reschedule */
	return FALSE;
}

/**
 * Called when eg the wl layer reported status back on the transmission of a packet.
 *
 * Update the flow ring (in device memory) designated by (flowid) with the caller supplied
 * parameters, so the host can react to the new status of the flow ring. Does not generate an
 * interrupt towards the host.
 */
int
pciedev_update_txstatus(struct dngl_bus *pciedev, uint16 flowid, bool hold, uint16 pkt_cnt)
{
	flowring_t *flow_ring;

	flow_ring = pciedev->h2d_submitring_ptr[flowid];

	if (flow_ring == NULL) {
		PCI_ERROR(("update txstatus called with invalid flowid %d\n", flowid));
		OSL_SYS_HALT();
	}

	ASSERT(flow_ring->pktinflight >= pkt_cnt);
	flow_ring->pktinflight -= pkt_cnt;
	pciedev->pend_user_tx_pkts -= pkt_cnt;

	if (flow_ring->pktinflight == 0) {
#ifdef HWA_PKTPGR_PACKING_N_WI
		MSGBUF_AGGSF(flow_ring) = 1;
#endif
		if (MSGBUF_SPP_PKTS(flow_ring) == 0 &&
			MSGBUF_V2R_PKTS(flow_ring) == 0 &&
			MSGBUF_V_PKTS(flow_ring) == 0) {
			wlc_sqs_flow_empty(pciedev->wlc_ctx,
				flow_ring->scb_flowid, MSGBUF_TID(flow_ring));
		}
	}

	if (FLOW_RING_SUP_PEND_RESET_READY(flow_ring)) {
		FLOW_RING_SUP_PEND_RESET(flow_ring);
	}

	if (!hold) {
		pciedev_schedule_sqs_timer(pciedev);
	}

	return BCME_OK;
} /* pciedev_update_txstatus */

void
pciedev_lfrag_suppress_to_host(void* ctx, uint16 flowid, void* lfrag)
{
	struct dngl_bus * pciedev = (struct dngl_bus *)ctx;
#if defined(HWA_PKTPGR_PACKING_N_WI)
	void* p;
#endif

	/* Rewind the fetch pointer */
#if defined(BCMHWA) && !defined(HWA_PKTPGR_PACKING_N_WI)
	ASSERT(PKTFRAGTOTNUM(pciedev->osh, lfrag) <= 1);
#endif

#if defined(HWA_PKTPGR_PACKING_N_WI)
	pciedev_update_txstatus(pciedev, flowid, FALSE, PKTWICNT(pciedev->osh, lfrag));
#else
	pciedev_update_txstatus(pciedev, flowid, FALSE, 1);
#endif

	/* Host pktid audit */
	BCMPCIE_IPC_HPA_TEST(pciedev, PKTFRAGPKTID(pciedev->osh, lfrag),
		BCMPCIE_IPC_PATH_TRANSMIT, BCMPCIE_IPC_TRANS_RESPONSE);
	BUZZZ_KPI_PKT3(KPI_PKT_BUS_TXSUPP, 2,
		PKTFRAGPKTID(pciedev->osh, lfrag), flowid);

	/* Dont trigger tx completion on this packet */
#if defined(HWA_PKTPGR_PACKING_N_WI)
	FOREACH_PP_PKT(pciedev->osh, p, lfrag) {
		PKTCLRHASMETADATA(pciedev->osh, (struct lbuf *)p);
	}
#else
	PKTCLRHASMETADATA(pciedev->osh, (struct lbuf *)lfrag);
#endif

	PKTFREE(pciedev->osh, lfrag, TRUE);
}

/**
 * Called when a 'dongle->host' message is drained from a firmware internal queue, with the purpose
 * of sending it to the host. This function schedules a transfer.
 */
static bool
pciedev_check_process_d2h_message(struct dngl_bus *pciedev, void *p, d2h_msg_handler *msg_handler)
{
	cmn_msg_hdr_t *msg;

#if defined(BCM_DHDHDR) || defined(BCM_TX_MAC_LLC_OFFLOAD)
	/* When BCM_DHDHDR is defined for txfrag packet we save the txstatus in LFRAG_META
	 * we don't leverage the PKTDATA to carry the cmn_msg_hdr_t because we may not have PKTDATA.
	 * for example the second msdu which has free the D3 buffer.
	 * Here if the p is txfrag means it wants to do txmetadata/txstatus
	 */
	if (PKTISTXFRAG(pciedev->osh, p)) {
		/* Check if there are resources to queue txstatus */
		if (!hwa_txcple_resources_avail_check(hwa_dev, p)) {
			return FALSE;
		}

		*msg_handler = pciedev_process_d2h_txmetadata;

		return TRUE;
	}
#endif /* BCM_DHDHDR || BCM_TX_MAC_LLC_OFFLOAD */

	msg = (cmn_msg_hdr_t *)PKTDATA(pciedev->osh, p);

	PCI_TRACE(("pciedev_check_process_d2h_message: MSG_TYPE=%d\n", msg->msg_type));

	/**
	 * - Check if dma resources are available to send payload
	 * - Check if dma resources are available to dma msgbuf
	 * - Check if local buffer slot is available
	 */
	switch (msg->msg_type) {
		case MSG_TYPE_WL_EVENT: /* notify host of dongle event */
			if (HOST_DMA_BUF_POOL_EMPTY(pciedev->event_pool)) {
				PCI_TRACE(("not sending it because no host buffer avail\n"));
				pciedev->event_delivery_pend = TRUE;
				return FALSE;
			}
			pciedev->event_delivery_pend = FALSE;

			*msg_handler = pciedev_process_d2h_wlevent;
			break;
		case MSG_TYPE_FIRMWARE_TIMESTAMP:
			PCI_ERROR(("not sending FW Timestamp, "
				"host does not support timesync\n"));
			return FALSE;

		case MSG_TYPE_TXMETADATA_PYLD: /* notify host of transmit status */
			/* Check if there are resources to queue txstatus */
			if (!hwa_txcple_resources_avail_check(hwa_dev, p)) {
				return FALSE;
			}
#if defined(BCM_DHDHDR) || defined(BCM_TX_MAC_LLC_OFFLOAD)
			/* Should not be here when BCM_DHDHDR is enabled */
			ASSERT(0);
#else
			/* skip common message header before pciedev_process_d2h_txmetadata */
			PKTPULL(pciedev->osh, p, sizeof(cmn_msg_hdr_t));
#endif
			*msg_handler = pciedev_process_d2h_txmetadata;
			break;

		case MSG_TYPE_RX_PYLD:
			/* Check if there are resources to queue rxcpl */
			if (!hwa_rxcple_resource_avail_check(hwa_dev)) {
				return FALSE;
			}

			/* Pre-request a reserved RPH from HWA before we do msg_handler */
			if ((!PKTISHDRCONVTD(pciedev->osh, p) ||
				!PKTISRXFRAG(pciedev->osh, p)) &&
				(hwa_rph_allocate(NULL, NULL, NULL, TRUE) == HWA_FAILURE)) {
				return FALSE;
			}
			*msg_handler = pciedev_process_d2h_rxpyld;
			break;

		default:
			PCI_ERROR(("unknown message on D2H Rxq %d\n", msg->msg_type));
			PKTFREE(pciedev->osh, p, TRUE);
			*msg_handler = NULL;
			return TRUE;
	}

	return TRUE;
} /* pciedev_check_process_d2h_message */

/**
 * When transmit packets have been processed by firmware (eg because they have been transmitted
 * to a wireless remote party, or because they have been suppressed by a channel switch), the host
 * may have to be notified, and suppressed packets may have to be refetched from the host for
 * retransmission.
 *
 * @param pciedev
 * @param p         Buffer containing txstatus of *one* packet
 */
static int
pciedev_process_d2h_txmetadata(struct dngl_bus *pciedev, void *p)
{
	uint16 txstatus = 0;
	uint8 ifindx;
	uint32 pktid;
	uint16 ringid;
	flowring_t *flow_ring;
	bool update_txstatus = TRUE;

	/* assert that the packet has metadata on it */
	/* assert that the packet has big enough metadata len to carry it */
	ASSERT(PKTISTXFRAG(pciedev->osh, p));
	ASSERT(PKTHASMETADATA(pciedev->osh, p));

	/* When BCM_DHDHDR is defined for txfrag packet we save the txstatus in LFRAG_META,
	 * we don't leverage the PKTDATA to carry the txstatus because we may not have
	 * PKTDATA. For example the second msdu which has free the D3 buffer.
	 * Here use the saved txstatus from LFRAG_META.
	 */
	/* Now no matter DHDHDR is enable or not we can get txstatus from generic txstatus field */
	txstatus = PKTFRAGTXSTATUS(pciedev->osh, p);

	PKTCLRHASMETADATA(pciedev->osh, (struct lbuf *)p);
	ifindx = PKTIFINDEX(pciedev->osh, p);
	pktid = PKTFRAGPKTID(pciedev->osh, p);
	ringid = PKTFRAGFLOWRINGID(pciedev->osh, p);

	/* Transfer RX complete message with orig len */
	/* Host shouldn't see the pad bytes. so data offset should cover pad too */
	PCI_TRACE(("generating the txstatus for pktid 0x%04x, ringid %d, ifindx %d\n",
		pktid, ringid, ifindx));
	flow_ring = pciedev->h2d_submitring_ptr[ringid];

	/* Flowring might have been freed already from h2d path */
	if (!flow_ring) {
		PCI_ERROR(("Flow ring [%d] has been freed already from h2d path\n", ringid));
		/* no need for the callback now */
		PKTFREE(pciedev->osh, p, FALSE);
		return 0;
	}

	ASSERT(flow_ring->d2h_q_txs_pending != 0);
	flow_ring->d2h_q_txs_pending--;

	if (update_txstatus)
		pciedev_queue_multiple_txstatus(pciedev, pktid, ifindx, ringid, txstatus, p);

	if (flow_ring->status & (FLOW_RING_FLUSH_PENDING | FLOW_RING_DELETE_RESP_PENDING))
		pciedev_process_pending_flring_resp(pciedev, flow_ring);

	/* no need for the callback now */
	PKTFREE(pciedev->osh, p, FALSE);

	return 0;
} /* pciedev_process_d2h_txmetadata */

/** @param[in] p  A packet, starting with cmn_msg_hdr_t */
int
pciedev_create_d2h_messages_tx(struct dngl_bus *pciedev, void *p)
{
#ifdef PCIE_PWRMGMT_CHECK
	if (pciedev_ds_in_host_sleep(pciedev) && (pciedev->no_device_inited_d3_exit)) {
		PKTFREE(pciedev->osh, p, TRUE);
		return 0;
	}
#endif /* PCIE_PWRMGMT_CHECK */

	if (pciedev->common_rings_attached == FALSE) {
		PCI_TRACE(("pciedev_create_d2h_messages_tx:Host is not ready\n"));
		pciedev->dropped_txpkts++;
		PKTFREE(pciedev->osh, p, TRUE);
		return 0;
	}

	return (pciedev_create_d2h_messages(pciedev, p, pciedev->dtoh_rxcpl));
}

/**
 * Prepare the Messages for D2H message transfers
 * Add header info according to message type and trigger actual dma
 *
 * @param[in] p  A packet, starting with cmn_msg_hdr_t
 */
int
pciedev_create_d2h_messages(struct dngl_bus *pciedev, void *p, msgring_t *unused)
{
	int ret = TRUE;
	uint16  msglen;
	uint8 msgtype, prio = D2H_REQ_PRIO_0;
	cmn_msg_hdr_t * msg;
	bool schedule_q = TRUE;

#ifdef PCIE_PWRMGMT_CHECK
	/* check to do host_wake if in real D3 */
	if (pciedev->real_d3) {
		pciedev_check_host_wake(pciedev, p);
	}
#endif /* PCIE_PWRMGMT_CHECK */

	msg = (cmn_msg_hdr_t *)PKTDATA(pciedev->osh, p);
	msgtype = msg->msg_type;
	PCI_TRACE(("pciedev_create_d2h_messages: MSG_TYPE=%d\n", msgtype));

	switch (msgtype) {
		case MSG_TYPE_LOOPBACK:
			PCI_TRACE(("MSG_TYPE_LOOPBACK:\n"));
			msglen = MSGBUF_LEN(pciedev->dtoh_ctrlcpl);
			if (!pciedev_bme_xmit_msgbuf_packet(pciedev, msg,
				msgtype, msglen, pciedev->dtoh_ctrlcpl)) {
				PCI_ERROR(("MSG_TYPE_LOOPBACK failed\n"));
			}
			PKTFREE(pciedev->osh, p, TRUE);
			return TRUE;
		case MSG_TYPE_WL_EVENT:
			{
			bcm_event_t *evtmsg = (bcm_event_t *)&msg[1];
			uint32 event_type = ntoh32_ua(&evtmsg->event.event_type);
			PCI_TRACE(("MSG_TYPE_WL_EVENT:\n"));

			 /* Handle d3 pkt count seperately since UART_TRANSPORT is
			  * compile time option.
			  */
			if (pciedev_ds_in_host_sleep(pciedev) &&
				TRUE) {
				++pciedev->in_d3_pktcount_evnt;
			}
			if (pciedev_ds_in_host_sleep(pciedev) &&
				pciedev->in_d3_pktcount_evnt > PCIE_IN_D3_SUSP_EVNTMAX) {
				PCI_PRINT(("D3 DropEvent. evnt cnt %d  type %d\n",
					pciedev->in_d3_pktcount_evnt, event_type));

				pciedev->d3_drop_cnt_evnt++;
				PKTFREE(pciedev->osh, p, TRUE);
				return FALSE;
			}
#if defined(BCM_HMO_EVENT_RING) || defined(BCM_HMO_EVENT)
			/* Use HMO event path if not bypassed */
			if (!pciedev->hmoevent_bypass) {
				int val;
#if defined(BCM_HMO_EVENT_RING)
				val = pciedev_hmo_event_xfer(pciedev->osh, pciedev, p, event_type);
#else
				val = hnd_hmo_event_xfer(pciedev->osh, p, event_type);
#endif
				if (val == BCME_OK) {
					PKTFREE(pciedev->osh, p, TRUE);
					return TRUE;
				} else if (val == BCME_NORESOURCE) {
					PCI_INFORM(("%s:No resource, drop event (type %d)!\n",
						__FUNCTION__, event_type));
					PKTFREE(pciedev->osh, p, TRUE);
					return TRUE;
				} else {
					PCI_INFORM(("%s:bypass hmo event xfer (len %d)\n",
						__FUNCTION__, PKTLEN(pciedev->osh, p)));
				}
			}
#endif /* BCM_HMO_EVENT_RING || BCM_HMO_EVENT */
			prio = D2H_REQ_PRIO_1;
			break;
			}
		case MSG_TYPE_RX_PYLD:
			PCI_TRACE(("MSG_TYPE_RX_PYLD\n"));
			if (pciedev_ds_in_host_sleep(pciedev) &&
				++pciedev->in_d3_pktcount_rx > PCIE_IN_D3_SUSP_PKTMAX) {
				PCI_PRINT(("In D3 Suspend. Dropping data packet..\n"));
				pciedev->d3_drop_cnt_rx++;
				PKTFREE(pciedev->osh, p, TRUE);
				return FALSE;
			}
#if defined(BCM_HMO_EVENT_RING) || defined(BCM_HMO_EVENT)
			/* Use HMO event path if not bypassed */
			if (!pciedev->hmoevent_bypass) {
				int val;
#if defined(BCM_HMO_EVENT_RING)
				val = pciedev_hmo_event_xfer(pciedev->osh, pciedev, p, 0);
#else
				val = hnd_hmo_event_xfer(pciedev->osh, p, 0);
#endif
				if (val == BCME_OK) {
					PKTFREE(pciedev->osh, p, TRUE);
					return TRUE;
				} else {
					PCI_INFORM(("%s:bypass hmo event xfer (len %d)\n",
						__FUNCTION__, PKTLEN(pciedev->osh, p)));
				}
			}
#endif /* BCM_HMO_EVENT_RING || BCM_HMO_EVENT */
			/* Chained rx packets should not come to this layer */
			if (PKTNEXT(pciedev->osh, p) != NULL) {
				PCI_TRACE(("pciedev_create_d2h_messages: "
					"Chained rx packets should not come here\n"));
				pciedev_chained_rxpkt(pciedev, p);
				return FALSE;
			}
			schedule_q = FALSE;
			break;
		case MSG_TYPE_FIRMWARE_TIMESTAMP:
			PCI_TRACE(("MSG_TYPE_FIRMWARE_TIMESTAMP\n"));
			if (pciedev_ds_in_host_sleep(pciedev) &&
				++pciedev->in_d3_pktcount_rx > PCIE_IN_D3_SUSP_PKTMAX) {
				PCI_TRACE(("In D3 Suspend. Dropping data packet..\n"));
				pciedev->d3_drop_cnt_fw_ts++;
				PKTFREE(pciedev->osh, p, TRUE);
				return FALSE;
			}
			prio = D2H_REQ_PRIO_2;
			break;
		default:
			PCI_TRACE(("pciedev_create_d2h_messages: Unknown msgtype %d\n", msgtype));
			break;
	}

#if defined(HNDRCH)
	if (PKTISRCH(pciedev->osh, p)) {
		/* Packets with RCH doesn't has an RxCpl info attached and no state machine
		 * (RXCPL_INFO_FLAGS_IN_TRANSIT, RXCPL_INFO_FLAGS_FIRST_IN_FLUSHLIST) to sync
		 * PCIE processing (Payload stitch) and AMPDU release paths.
		 * So, don't hold packets with RCH in PCI bus layer and process them
		 * immediately.
		 */
		pciedev_process_d2h_rxpyld(pciedev, p);
	} else
#endif /* HNDRCH */
	{
		(void)pciedev_queue_d2h_req(pciedev, p, prio);

		if (schedule_q && !IS_IOCTLREQ_PENDING(pciedev))
			pciedev_queue_d2h_req_send(pciedev);
	}

	return ret;
} /* pciedev_create_d2h_messages */

static void
pciedev_chained_rxpkt(struct dngl_bus *pciedev, void *p)
{

	PCI_TRACE(("%s: Drop chained Pkt! PktId:0x%d, NextPkt:%p\n",
		__FUNCTION__, PKTID(p), PKTNEXT(pciedev->osh, p)));

	pciedev->dropped_chained_rxpkts++;
	PKTFREE(pciedev->osh, p, TRUE);

}

static int
pciedev_rxcpl_free_sdu(struct dngl_bus *pciedev, uint32 host_pktid)
{
	rxcpl_info_t * rxcpl_info;

	rxcpl_info = bcm_rxcpl_info_alloc(RXCPL_INFO_TYPE_SDU);
	if (rxcpl_info == NULL) {
		PCI_ERROR(("%s: RxCpl info for SDU alloc failure\n", __FUNCTION__));
		ASSERT(rxcpl_info != NULL);
		return BCME_ERROR;
	}

	/* Set datalen to 0 so that Host will drop it */
	bcm_rxcpl_info_sdu_data_fill(rxcpl_info, 0, 0, 0, 0, 0, host_pktid);
	RXCPL_INFO_FLAGS_CLR_IN_TRANSIT(rxcpl_info);
	RXCPL_INFO_FLAGS_SET_VALID(rxcpl_info);
	pciedev_queue_rxcomplete_local(pciedev, rxcpl_info, pciedev->dtoh_rxcpl);

	return BCME_OK;
}

/**
 * Called back by the 'lbuf' subsystem for every pkt free
 * for tx frag, send out tx status.
 * for rx frags with host addr valid, reclaim host addresses
 */
bool
pciedev_lbuf_callback(void *arg, void *p)
{
	struct dngl_bus *pciedev = (struct dngl_bus *) arg;
	uint32 status = 0;

	if (PKTISTXFRAG(pciedev->osh, p)) {
		uint16 ringid;
		flowring_t *flow_ring;
#if defined(BCM_PCAP)
		if (PKTMON(p)) {
			uint32 pkt_hdl = PKTPCAPPKTHDL(pciedev->osh, p);
			/* This packet is freed w/o transmission (error path, no txs)
			 * host pktid has to be reclaimed (flush to DHD)
			 */
			if (pkt_hdl) {
				uint32 host_pktid;
				host_pktid = wlc_pcap_log_clr_pktid(pciedev->wlc_ctx, pkt_hdl);
				if (host_pktid != 0) {
					pciedev_pcap_flush_pktid(pciedev, host_pktid);
				}
				PKTCLRPCAPPKTHDL(pciedev->osh, p);
			}
		}
#endif
		if (!PKTHASMETADATA(pciedev->osh, (struct lbuf *)p))
			return FALSE;

		ringid = PKTFRAGFLOWRINGID(pciedev->osh, p);

		if (pciedev_update_multiple_txstatus(pciedev, ringid,
			PKTISTXSHOLD(pciedev->osh, p), p)) {
			BCMPCIE_IPC_HPA_TEST(pciedev, PKTFRAGPKTID(pciedev->osh, p),
				BCMPCIE_IPC_PATH_TRANSMIT, BCMPCIE_IPC_TRANS_RESPONSE);
			BUZZZ_KPI_PKT1(KPI_PKT_BUS_TXCMPL, 2,
				PKTFRAGPKTID(pciedev->osh, p), ringid);
			return FALSE;
		}

		PKTCLRTXSHOLD(pciedev->osh, p);

		flow_ring = pciedev->h2d_submitring_ptr[ringid];
		ASSERT(flow_ring);

		/* Enqueue tx status quickly if its a success packet */
		if (status == 0 && !pciedev_ds_in_host_sleep(pciedev) &&
			!IS_IOCTLREQ_PENDING(pciedev) &&
			hwa_txcple_resources_avail_check(hwa_dev, p)) {
			/* pciedev_queue_multiple_txstatus must be successful because of
			 * hwa_txcple_resources_avail_check
			 */
			if (pciedev_queue_multiple_txstatus(pciedev, PKTFRAGPKTID(pciedev->osh, p),
				PKTIFINDEX(pciedev->osh, p), ringid, status, p) == BCME_OK) {
				if (flow_ring->status & (FLOW_RING_FLUSH_PENDING |
					FLOW_RING_DELETE_RESP_PENDING)) {
					pciedev_process_pending_flring_resp(pciedev, flow_ring);
				}
				return FALSE;
			}
		}
#if !defined(BCM_DHDHDR) && !defined(BCM_TX_MAC_LLC_OFFLOAD)
		/* check for tx frag */
		if (PKTHEADROOM(pciedev->osh, p) < 8) {
			PCI_ERROR(("PKTHEADROOM is less than needed 8, %d\n",
				PKTHEADROOM(pciedev->osh, p)));
			ASSERT(0);
		}

		PKTPUSH(pciedev->osh, p, sizeof(cmn_msg_hdr_t));
		{
			cmn_msg_hdr_t *cmn_msg;

			cmn_msg = (cmn_msg_hdr_t *)PKTDATA(pciedev->osh, p);
			cmn_msg->msg_type = MSG_TYPE_TXMETADATA_PYLD;
			/* Passing tx status on request_id as it is unused internally */
			cmn_msg->request_id = status;
		}
#endif /* !BCM_DHDHDR && !BCM_TX_MAC_LLC_OFFLOAD */

		/* Now no matter DHDHDR is enable or not we can use generic txstats field
		 * to save it.
		 */
		PKTFRAGSETTXSTATUS(pciedev->osh, p, status);

		/* Keeping count of how many host tx lfrags are freed while in D3 */
		if (pciedev_ds_in_host_sleep(pciedev))
			pciedev->num_tx_status_in_d3 ++;

		/* Why do we need this check */
		/* if (pktid != DMA_XFER_PKTID) */
		/* if the txstatus is pending for a packet should we reduce the count here */
#ifdef HWA_PKTPGR_PCIEDEV_D2H_TXS_USE_PSPL
		if (pciedev_queue_d2h_txs_req(pciedev, p) == BCME_OK)
			flow_ring->d2h_q_txs_pending++;
#else /* !HWA_PKTPGR_PCIEDEV_D2H_TXS_USE_PSPL */
		if (pciedev_queue_d2h_req(pciedev, p, D2H_REQ_PRIO_0) == BCME_OK)
			flow_ring->d2h_q_txs_pending++;
#endif /* !HWA_PKTPGR_PCIEDEV_D2H_TXS_USE_PSPL */

		if (dll_empty(&pciedev->active_flowring_list)) {
			PCIEDEV_TXCPL_COMMIT_PEND_ITEMS(pciedev);
		}
		return TRUE;
	} else {
		rxcpl_info_t * rxcpl_info;
		uint16	rxcpl_id;

		/* Reset converted flag */
		if (PKTISRXFRAG(pciedev->osh, p)) {
			PKTCLRHDRCONVTD(pciedev->osh, p);
			if (PKTFRAGTOTNUM(pciedev->osh, p)) {
				if (!g_prx_en) {
					/* PKTFRAGTOTNUM field is used in PairRxLfrag mode */
					OSL_SYS_HALT();
				}
			}
		}

		/* The rxcpl_id filed of local packet is programmed as num_desc
		 * in txfifo stage.	Clear it and return.
		 */
		if (PKTISMGMTTXPKT(pciedev->osh, p)) {
			PKTCLRRXCPLID(pciedev->osh, p);
			return FALSE;
		}

		rxcpl_id = PKTRXCPLID(pciedev->osh, p);
		PKTCLRRXCPLID(pciedev->osh, p);

#if defined(HNDRCH)
		if (PKTISRCH(pciedev->osh, p)) {
			haddr64_t rch_haddr64;
			uint8	rch_sdu_idx;

			ASSERT(rxcpl_id == 0);
			ASSERT(PKTISRXFRAG(pciedev->osh, p));
			ASSERT(PKTNEEDRXCPL(pciedev->osh, p) == FALSE);

#if defined(PAIRRXLFRAG)
			if (g_prx_en) {
				/* Drop all MSDUs in the MPDU
				 * The rch sdu count has been updated at wlc_ampdu_rxq_setpkt
				 */
				/* PRX */
				HADDR64_HI_SET(rch_haddr64,
					PKTFRAGDATA_HI(pciedev->osh, p, LB_FRAG1));
				HADDR64_LO_SET(rch_haddr64,
					(PKTFRAGDATA_LO(pciedev->osh, p, LB_FRAG1) -
					bcmpcie_rxcple_get_rch_size()));
				FOREACH_FRAGTOTNUM(p, rch_sdu_idx) {
					/* Set datalen to 0 so that Host will drop it */
					bcmpcie_rxcple_rch_update_sdu_data(&rch_haddr64,
						rch_sdu_idx, 0, 0, PKTHOSTPKTID(p, rch_sdu_idx));
				}

				/* MRX */
				PCIEDEV_MRX_EXPR({
				void *mpduext = PKTMPDUEXT(p);

				while (mpduext) {
					/* MPDURxLfrag */
					HADDR64_HI_SET(rch_haddr64,
						PKTMPDUEXT_FRAGDATA_HI(mpduext, LB_FRAG1));
					HADDR64_LO_SET(rch_haddr64,
						(PKTMPDUEXT_FRAGDATA_LO(mpduext, LB_FRAG1) -
						bcmpcie_rxcple_get_rch_size()));
					FOREACH_MPDUEXT_FRAGTOTNUM(mpduext, rch_sdu_idx) {
						/* Set datalen to 0 so that Host will drop it */
						bcmpcie_rxcple_rch_update_sdu_data(&rch_haddr64,
							rch_sdu_idx, 0, 0,
							PKTMPDUEXT_HOSTPKTID(mpduext,
							rch_sdu_idx));
					}
					mpduext = PKTMPDUEXT_NEXT(mpduext);
				}
				});
			} else
#endif /* PAIRRXLFRAG */
			{
				rch_sdu_idx = PKTRCHSDUIDX(pciedev->osh, p);
				HADDR64_SET(rch_haddr64, PKTRCHHOSTADDR64(pciedev->osh, p));
				/* Set datalen to 0 so that Host will drop it */
				bcmpcie_rxcple_rch_update_sdu_data(&rch_haddr64, rch_sdu_idx,
					0, 0, PKTFRAGPKTID(pciedev->osh, p));
			}

			PKTCLRRCH(pciedev->osh, p);
			/* Clear RXFLAG so that HWA free rxbuffer in simple type */
			PKTCLRRXFRAG(pciedev->osh, p);
			return FALSE;
		}
#endif /* HNDRCH */

		if (PKTNEEDRXCPL(pciedev->osh, p)) {
			ASSERT(rxcpl_id == 0);

			if (PKTISRXFRAG(pciedev->osh, p)) {
#if defined(PAIRRXLFRAG)
				if (g_prx_en) {
					/* PRX */
					int idx;

					FOREACH_FRAGTOTNUM(p, idx) {
						if (pciedev_rxcpl_free_sdu(pciedev,
							PKTHOSTPKTID(p, idx)) != BCME_OK) {
							continue;
						}
					}

					/* MRX */
					PCIEDEV_MRX_EXPR({
					void *mpduext = PKTMPDUEXT(p);

					while (mpduext) {
						FOREACH_MPDUEXT_FRAGTOTNUM(mpduext, idx) {
							if (pciedev_rxcpl_free_sdu(pciedev,
								PKTMPDUEXT_HOSTPKTID(mpduext, idx))
								!= BCME_OK) {
								continue;
							}
						}
						mpduext = PKTMPDUEXT_NEXT(mpduext);
					}
					});
				} else
#endif /* PAIRRXLFRAG */
				{
					if (pciedev_rxcpl_free_sdu(pciedev,
						PKTFRAGPKTID(pciedev->osh, p)) != BCME_OK) {
						return FALSE;
					}
				}

				/* Clear RXFLAG so that HWA free rxbuffer in simple type */
				PKTCLRRXFRAG(pciedev->osh, p);
			}
		} else if (rxcpl_id != 0) {
			rxcpl_info = bcm_rxcpl_id_2_info(rxcpl_id);
			ASSERT(rxcpl_info != NULL);
			/* see if this is carrying a chain of rxcplids  */
			ASSERT(RXCPL_INFO_FLAGS_IS_IN_TRANSIT(rxcpl_info));
			RXCPL_INFO_FLAGS_CLR_IN_TRANSIT(rxcpl_info);

			/* Free a packet which is in AMPDU_IS_PKT_PENDING bitmap. */
			if (PKTISHWAHOSTREORDER(pciedev->osh, p) && PKTISRXFRAG(pciedev->osh, p)) {
				/* Set datalen to 0 so that Host will drop it */
				bcm_rxcpl_info_sdu_data_fill(rxcpl_info, 0, 0, 0, 0, 0,
					PKTFRAGPKTID(pciedev->osh, p));

				/* Clear RXFLAG so that HWA free rxbuffer in simple type */
				/* Set it as valid info to send the pktid to host */
				RXCPL_INFO_FLAGS_SET_VALID(rxcpl_info);
				PKTCLRRXFRAG(pciedev->osh, p);
				PKTCLRHWAHOSTREORDER(pciedev->osh, p);
			} else {
				/* Free a packet which is in AMPDU_IS_PKT_PENDING bitmap. */
				/* Mark the RxCpl info as invalid so when the RxCpl info is flushed
				 * from Reorder queue to PCIe bus layer, pciedev doesn't send
				 * RxCompletion to host and drop the RxCpl info.
				 */
				RXCPL_INFO_FLAGS_CLR_VALID(rxcpl_info);
			}

			if (RXCPL_INFO_FLAGS_IS_FIRST_IN_FLUSHLIST(rxcpl_info)) {
				pciedev_queue_rxcomplete_local(pciedev,
					rxcpl_info, pciedev->dtoh_rxcpl);
			}
		}
	}
#if defined(BCMDBG) && defined(BCM_PCAP)
	/* don't leak pcap packets */
	if (PKTMON(p) && PKTPCAPPKTHDL(pciedev->osh, p)) {
		PCI_ERROR(("%s: PCAP local tx must be reclaimed\n", __FUNCTION__));
		ASSERT(0);
	}
#endif /* BCMDBG && BCM_PCAP */

	return FALSE;
} /* pciedev_lbuf_callback */

void
pciedev_queue_d2h_req_send(struct dngl_bus *pciedev)
{
	d2h_msg_handler msg_handler;
	uint prio_bmap;
	int prio;
	void *p;

	if (pciedev_ds_in_host_sleep(pciedev)) {
		/* Do not service the queue if the device is in D3 suspend */
		PCI_TRACE(("pciedev_queue_d2h_req_send:In D3 Suspend\n"));
		return;
	}

	if (pciedev->active_pending) {
		if (IS_IOCTLREQ_PENDING(pciedev)) {
			/* ioctl is pending waiting for resources to be avilable */
			/* so check it the IOCTL could be processed now */
			/* all the needed from the IOCTL request is already in dongle memory */
			pciedev_process_ioctl_pend(pciedev);
			if (IS_IOCTLREQ_PENDING(pciedev)) {
				PCI_ERROR(("not enough resources to process ioctl request\n"));
				return;
			}
		}
		if (IS_IOCTLRESP_PENDING(pciedev)) {
			pciedev_send_ioctl_completion(pciedev);
		}

		/* If local pciedev_ring_cmplt_queue_t is NOT empty, process it */
		if (IS_RXCTLRESP_PENDING(pciedev)) {
			pciedev_process_ctrl_cmplt(pciedev);
		}
		if (IS_MBDATA_PENDING(pciedev)) {
			pciedev_send_d2h_mb_data_ctrlmsg(pciedev);
		}
	}

	/* check if there are any pending rxcompletes waiting for space on local buf */
	pciedev_hwa_queue_rxcomplete_msgring(pciedev, pciedev->dtoh_rxcpl);

#ifdef HWA_PKTPGR_PCIEDEV_D2H_TXS_USE_PSPL
	pciedev_queue_d2h_txs_req_send(pciedev);
#endif /* HWA_PKTPGR_PCIEDEV_D2H_TXS_USE_PSPL */

	if (!pktq_empty(&pciedev->d2h_req_q)) {
		prio_bmap = D2H_REQ_PRIO_BMAP;

		while ((p = pktq_mdeq(&pciedev->d2h_req_q, prio_bmap, &prio))) {
			msg_handler = NULL;
			if (!pciedev_check_process_d2h_message(pciedev, p, &msg_handler)) {
				PCI_TRACE(("not enough resources to send event to Host\n"));
				pktqprio_penq_head(&pciedev->d2h_req_q, prio, p);
				prio_bmap &= ~(1 << prio);
				continue;
			}
			if (msg_handler) {
				(msg_handler)(pciedev, p);
			}
			/* Make this part of the ring data structure */
			if (pciedev->active_pending) {
				PCI_TRACE(("pendstatus 0x%04x\n", pciedev->active_pending));
				break;
			}
		} /* while(p) */
	}

	/* Send rx completes */
	PCIEDEV_RXCPL_COMMIT_PEND_ITEMS(pciedev, TRUE);

	/* Check TXCPL PENDING */
	PCIEDEV_TXCPL_COMMIT_PEND_ITEMS(pciedev);

} /* pciedev_queue_d2h_req_send */

int
pciedev_queue_d2h_req(struct dngl_bus *pciedev, void *p, uint8 prio)
{
	if (pktq_full(&pciedev->d2h_req_q)) {
		PCI_ERROR(("PANIC: pciedev_queue_d2h_req full\n"));

		/* Clear the Metadata flag to avoid recursion of PKTFREE */
		PKTCLRHASMETADATA(pciedev->osh, (struct lbuf *) p);
		/* Callbacks should not be invoked again */
		PKTFREE(pciedev->osh, p, FALSE);
		return BCME_ERROR;
	}
	/* Chained packet should not comne.
	* If the packet is chained, it's a FATAL condition.
	*/
	if (PKTLINK(p) != NULL) {
		PCI_ERROR(("%s:%p:Chained Packet:%p!!\n",
			__FUNCTION__, __builtin_return_address(0), p));
		OSL_SYS_HALT();
	}
	pktqprio_penq(&pciedev->d2h_req_q, prio, p);
	return BCME_OK;
}

#ifdef HWA_PKTPGR_PCIEDEV_D2H_TXS_USE_PSPL
static int
pciedev_send_d2h_txs(struct dngl_bus *pciedev, struct spktq *d2h_txs_q)
{
	d2h_msg_handler msg_handler;
	void *p;

	while ((p = spktq_deq(d2h_txs_q))) {
		if (!pciedev_check_process_d2h_message(pciedev, p, &msg_handler)) {
			PCI_TRACE(("not enough resources to send event to Host\n"));
			spktq_enq_head(d2h_txs_q, p);
			/* Send signal to host to consume the TXCPL ring. */
			pciedev_d2h_txcpl_doorbell_toggle(pciedev);
			return BCME_NORESOURCE;
		}
		if (msg_handler) {
			(msg_handler)(pciedev, p);
		}
	} /* while(p) */

	return BCME_OK;
}

void
pciedev_queue_d2h_txs_req_send(struct dngl_bus *pciedev)
{
	struct spktq *d2h_txs_q;
	hwa_pp_pqc_t *d2h_txs_pqc;
	bool empty;

	d2h_txs_q = &pciedev->d2h_txs_q;
	d2h_txs_pqc = &pciedev->d2h_txs_pqc;

#if defined(HWA_TXPOST_CORRUPTED_WAR)
	if (!spktq_empty(&pciedev->d2h_txs_hdbm0_q)) {
		if (pciedev_send_d2h_txs(pciedev, &pciedev->d2h_txs_hdbm0_q)) {
			return;
		}
	}
#endif /* HWA_TXPOST_CORRUPTED_WAR */

	if (!spktq_empty(d2h_txs_q)) {
		if (pciedev_send_d2h_txs(pciedev, d2h_txs_q)) {
			return;
		}
	}

	if (d2h_txs_pqc->hbm_mpdu_count == 0) {
		return;
	}

	/* Check resource before pull d2h txs from HDBM */
	if (!hwa_txcple_d2h_txs_pull_resources_avail_check(hwa_dev) ||
		!hwa_pktpgr_pagemgr_pull_ddbm_avail_check(hwa_dev,
		d2h_txs_pqc->hbm_mpdu_count)) {
		return;
	}

	do {
		empty = hwa_pktpgr_pciedev_d2h_txs_pull_from_host(hwa_dev,
			d2h_txs_q, d2h_txs_pqc);
		if (spktq_n_pkts(d2h_txs_q) > 0) {
			if (pciedev_send_d2h_txs(pciedev, d2h_txs_q)) {
				break;
			}
		}
	} while (!empty);

	if (spktq_n_pkts(d2h_txs_q) > 0) {
		hwa_pktpgr_pciedev_d2h_txs_push_to_host(hwa_dev,
			d2h_txs_q, d2h_txs_pqc);
	}
}

int
pciedev_queue_d2h_txs_req(struct dngl_bus *pciedev, void *p)
{
	if (spktq_full(&pciedev->d2h_txs_q)) {
		PCI_ERROR(("PANIC: pciedev_queue_d2h_txs_req full\n"));

		/* Clear the Metadata flag to avoid recursion of PKTFREE */
		PKTCLRHASMETADATA(pciedev->osh, (struct lbuf *) p);
		/* Callbacks should not be invoked again */
		PKTFREE(pciedev->osh, p, FALSE);
		return BCME_ERROR;
	}
	/* Chained packet should not comne.
	* If the packet is chained, it's a FATAL condition.
	*/
	if (PKTLINK(p) != NULL) {
		PCI_ERROR(("%s:%p:Chained Packet:%p!!\n",
			__FUNCTION__, __builtin_return_address(0), p));
		OSL_SYS_HALT();
	}

	/* Reset PKTFLAGS before enquing into d2h_txs_q */
	hwa_pktpgr_pciedev_d2h_txs_pktflag_reset(hwa_dev, p);

#if defined(HWA_TXPOST_CORRUPTED_WAR)
	if (PKTISTXCORRUPTED(pciedev->osh, p)) {
		spktq_enq(&pciedev->d2h_txs_hdbm0_q, p);
	} else
#endif /* HWA_TXPOST_CORRUPTED_WAR */
	{
		spktq_enq(&pciedev->d2h_txs_q, p);
	}

	return BCME_OK;
}

void
pciedev_d2h_txs_push_to_host(struct dngl_bus *pciedev)
{
	if (!spktq_empty(&pciedev->d2h_txs_q)) {
		hwa_pktpgr_pciedev_d2h_txs_push_to_host(hwa_dev,
			&pciedev->d2h_txs_q, &pciedev->d2h_txs_pqc);
	}
}
#endif /* HWA_PKTPGR_PCIEDEV_D2H_TXS_USE_PSPL */

void
pciedev_ts_logging_min(dma_item_info_t *item)
{
	if (!item) {
		PCI_ERROR(("NULL item\n"));
		return;
	}

	item->timestamp = 0;
	if (item->msg_type == MSG_TYPE_RX_PYLD) {
		return;
	}
	if (item->msg_type == MSG_TYPE_IOCTLPTR_REQ_ACK ||
		item->msg_type == MSG_TYPE_IOCT_PYLD ||
		item->msg_type == MSG_TYPE_D2H_MAILBOX_DATA ||
		item->msg_type == MSG_TYPE_RING_CREATE_CMPLT ||
		item->msg_type == MSG_TYPE_RING_DELETE_CMPLT ||
		item->msg_type == MSG_TYPE_FLOW_RING_FLUSH_CMPLT ||
		item->msg_type == MSG_TYPE_WL_EVENT ||
		item->msg_type == MSG_TYPE_INFO_BUF_CMPLT ||
		item->msg_type == MSG_TYPE_HOSTTIMSTAMP_CMPLT ||
		item->msg_type == MSG_TYPE_FIRMWARE_TIMESTAMP ||
		item->msg_type == MSG_TYPE_SNAPSHOT_CMPLT ||
		item->msg_type == MSG_TYPE_H2D_RING_DELETE_CMPLT ||
		item->msg_type == MSG_TYPE_D2H_RING_DELETE_CMPLT ||
		item->msg_type == MSG_TYPE_IOCTL_CMPLT) {
		item->timestamp = OSL_SYSUPTIME();
	}
}

#ifdef WLCFP

/** CFP Flow Classification and Sendup integration into PCIe Bus Layer */

#if defined(CFP_FLOWS_STATS)
void
cfp_flows_dump(void *arg)
{
	int i;
	cfp_flows_t *cfp_flows = (cfp_flows_t*)arg;
	cfp_pktlist_t *pktlist;

	printf("CFP Flow dispatch<%u>: pend<%u> prio<%u> dngl<%u>\n"
		"\t#\tEnqueues  \tDispatches\tEnq/Disp\n",
		(cfp_flows->pend_dispatch_stats + cfp_flows->prio_dispatch_stats +
		 cfp_flows->dngl_dispatch_stats),
		cfp_flows->pend_dispatch_stats, cfp_flows->prio_dispatch_stats,
		cfp_flows->dngl_dispatch_stats);

	for (i = 0; i < CFP_PKTLISTS_TOTAL; i++) {
		pktlist = &cfp_flows->pktlists[i];
		printf("\t%d\t%10u\t%10u\t%u\n",
			i, pktlist->enqueue_stats, pktlist->dispatch_stats,
			pktlist->enqueue_stats / pktlist->dispatch_stats);
	}
}
#endif /* CFP_FLOWS_STATS */

#endif /* WLCFP */

/* Returns TRUE if pkt da (last params) doesn't match with flowring da */
bool
pciedev_flow_mismatch(struct dngl_bus *pciedev, flowring_t *flow_ring, uchar *da)
{
	if ((MSGBUF_FLOW_TYPE(flow_ring) == FLOWRING_TYPE_AP) &&
		(!(ETHER_ISNULLDEST(da) || ETHER_ISMULTI(da))) &&
		(eacmp(da, flow_ring->da))) {
	    return TRUE;
	}

	return FALSE;
}

/** Called on wl dpc. Send out chained pkt completions */
void
pciedev_flush_chained_pkts(struct dngl_bus *pciedev)
{
	/* dequeue and send out rx payloads and rx completes */
	if (!IS_IOCTLREQ_PENDING(pciedev)) {
		pciedev_queue_d2h_req_send(pciedev);
	}

	/* Send out tx completes */
	PCIEDEV_TXCPL_COMMIT_PEND_ITEMS(pciedev);
}

#if defined(SBTOPCIE_INDICES)

/* If multiple flow rings gets queued up, sync up read pointers
 * on every flow ring change.
 * Maintain a head of line ring info;
 * if ring changes sync up read pointer for the saved HOL ring
 */
void
pciedev_upd_last_queued_flowring(struct dngl_bus * pciedev, uint16 ringid)
{
	/* Get flow ring info from ringid */
	flowring_t *flow_ring = pciedev->h2d_submitring_ptr[ringid];

	ASSERT(flow_ring);

	if (flow_ring != pciedev->txcpl_last_queued_ring) {
		/* Change of Flow rings. flush read pointer for prev ring */
		if (pciedev->txcpl_last_queued_ring) {
			pciedev_sync_dmaindex_h2d_rd(pciedev,
				&pciedev->txcpl_last_queued_ring->cmn);
		}

		/* Update last queued ring
		 * Read index for this flow ring would be synced
		 * along with txstatus xmit.
		 */
		pciedev->txcpl_last_queued_ring = flow_ring;
	}
}

/* To optimize the sbtopcie access, flow ring read pointer
 * updates are batched together and sent as lazy updates.
 * A good place to do that would be along with txstatus xmit.
 */
void
pciedev_sync_flowring_read_ptrs(struct dngl_bus *pciedev)
{
	if (pciedev->dmaindex_h2d_rd.inited) {

		/* Update flow ring read pointers before sending txstatus */
		if (pciedev->txcpl_last_queued_ring) {
			pciedev_sync_dmaindex_h2d_rd(pciedev,
				&pciedev->txcpl_last_queued_ring->cmn);
		}
		/* reset the last queue info */
		pciedev->txcpl_last_queued_ring = NULL;

	}
}
#endif /* SBTOPCIE_INDICES */

/**
 * Invoke when a bundle of packets in spktq is freed.
 * Similar to pciedev_lbuf_callback (invoked when pkt is freed).
 * The spq holds a list of packets chained through PKTLINK() pointers.
 *   Each the packet may have one or more lbufs chained through the PKTNEXT()
 *   pointers.
 * This routine flattens the spq into the new list of lbufs chained through
 *   PKTLINK() pointers (newspq) to append to d2h_req_q before invoking
 *   pciedev_xmit_txstatus.
 * @param spq : single priority packet queue
 */
void
pciedev_spktq_callback(void *arg, struct spktq *spq)
{
	uint16 nframes;
	void *p;
	uint16 flowid, expect_flowid;
	flowring_t *flow_ring;
	struct dngl_bus *pciedev = (struct dngl_bus *) arg;
	uint8 frag_num;

	BCM_REFERENCE(flowid);

	p = spktq_peek(spq);
	if (p == NULL) {
		return;
	}

	expect_flowid = PKTFRAGFLOWRINGID(pciedev->osh, p);
	flow_ring = pciedev->h2d_submitring_ptr[expect_flowid];
	if (flow_ring == NULL) {
		PCI_ERROR(("pciedev_spktq_callback with invalid flowid %d\n", expect_flowid));
		goto slow_mode;
	}

	if (flow_ring->status & FLOW_RING_DELETE_RESP_PENDING) {
		goto slow_mode;
	}

	nframes = 0;

	/* The outer loop walks the list of packets chained through the PKTLINK() */
	while ((p = spktq_deq(spq))) {
		/* The inner loop walks the lbufs in a packet chained through PKTNEXT() */
		while (p) { /* while (p) */
			void *nextlb, *_lb;
			uint32 status = 0;

			if (!PKTHASMETADATA(pciedev->osh, (struct lbuf *)p)) {
				PCI_PRINT(("%s: %p pktid 0x%08x no metadata!\n", __FUNCTION__,
					p, PKTFRAGPKTID(pciedev->osh, p)));
				spktq_enq_head(spq, p);
				goto bailout;
			}

			flowid = PKTFRAGFLOWRINGID(pciedev->osh, p);

			if (flowid != expect_flowid) {
				PCI_PRINT(("%s: expect_flowid<%d> pkt flowid<%d>\n",
					__FUNCTION__, expect_flowid, flowid));
				spktq_enq_head(spq, p);
				goto bailout;
			}

			/* Clear TXstatus processed state */
			PKTCLRTXSPROCESSED(pciedev->osh, p);
			PKTCLRTXSHOLD(pciedev->osh, p);
			nframes++;

			frag_num = PKTFRAGTOTNUM(pciedev->osh, p);
			/* frag_num could be 0 (pkt fetch) */
			ASSERT(frag_num <= HWA_PP_PKT_FRAGINFO_MAX);

			if (frag_num > 1) {
				--frag_num;
				nframes += frag_num;
			}

			nextlb = PKTNEXT(OSH_NULL, p);
			PKTSETNEXT(OSH_NULL, p, NULL);

			/* Skip non-txfrag, as we shall not send Tx completion for it */
			while (nextlb && !PKTISTXFRAG(pciedev->osh, nextlb)) {
				_lb = nextlb;
				PKTCLRTXSHOLD(pciedev->osh, _lb);
				nextlb = PKTNEXT(OSH_NULL, _lb);
				PKTSETNEXT(OSH_NULL, _lb, NULL);
				PKTFREE(pciedev->osh, _lb, TRUE);
			}
			/* Enqueue tx status quickly if its a success packet */
			if (status == 0 && !pciedev_ds_in_host_sleep(pciedev) &&
				!IS_IOCTLREQ_PENDING(pciedev) &&
				hwa_txcple_resources_avail_check(hwa_dev, p)) {
				int ret;

				ret = pciedev_queue_multiple_txstatus(pciedev,
					PKTFRAGPKTID(pciedev->osh, p),
					PKTIFINDEX(pciedev->osh, p),
					PKTFRAGFLOWRINGID(pciedev->osh, p),
					status, p);

				if (ret == BCME_OK) {
					PKTCLRHASMETADATA(pciedev->osh, (struct lbuf *) p);
					PKTFREE(pciedev->osh, p, FALSE);
					p = nextlb;
					continue;
				}
			}

#if !defined(BCM_DHDHDR) && !defined(BCM_TX_MAC_LLC_OFFLOAD)
			/* check for tx frag */
			if (PKTHEADROOM(pciedev->osh, p) < 8) {
				PCI_ERROR(("PKTHEADROOM is less than needed 8, %d\n",
					PKTHEADROOM(pciedev->osh, p)));
				ASSERT(0);
			}

			PKTPUSH(pciedev->osh, p, sizeof(cmn_msg_hdr_t));
			{
				cmn_msg_hdr_t *cmn_msg;

				cmn_msg = (cmn_msg_hdr_t *)PKTDATA(pciedev->osh, p);
				cmn_msg->msg_type = MSG_TYPE_TXMETADATA_PYLD;
				/* Passing tx status on request_id as it is unused internally */
				cmn_msg->request_id = status;
			}
#endif /* !BCM_DHDHDR && !BCM_TX_MAC_LLC_OFFLOAD */

			/* Now no matter DHDHDR is enable or not we can
			 * use generic txstats field  to save it.
			 */
			PKTFRAGSETTXSTATUS(pciedev->osh, p, status);

			/* Tx status couldnt be queued. Add packet to d2h req Q */
#ifdef HWA_PKTPGR_PCIEDEV_D2H_TXS_USE_PSPL
			if (pciedev_queue_d2h_txs_req(pciedev, p) == BCME_OK)
				flow_ring->d2h_q_txs_pending++;
#else /* !HWA_PKTPGR_PCIEDEV_D2H_TXS_USE_PSPL */
			if (pciedev_queue_d2h_req(pciedev, p, D2H_REQ_PRIO_0) == BCME_OK)
				flow_ring->d2h_q_txs_pending++;
#endif /* !HWA_PKTPGR_PCIEDEV_D2H_TXS_USE_PSPL */

			p = nextlb;

		} /* while (lb) */
	} /* while (p) */

bailout:
	if (nframes == 0) {
		goto slow_mode;
	}

	ASSERT(flow_ring->pktinflight >= nframes);
	flow_ring->pktinflight -= nframes;
	pciedev->pend_user_tx_pkts -= nframes;

	if (flow_ring->pktinflight == 0 && MSGBUF_SPP_PKTS(flow_ring) == 0 &&
		MSGBUF_V2R_PKTS(flow_ring) == 0 && MSGBUF_V_PKTS(flow_ring) == 0) {
		wlc_sqs_flow_empty(pciedev->wlc_ctx,
			flow_ring->scb_flowid, MSGBUF_TID(flow_ring));
	}

	if (FLOW_RING_SUP_PEND_RESET_READY(flow_ring)) {
		FLOW_RING_SUP_PEND_RESET(flow_ring);
	}

	if (flow_ring->status & (FLOW_RING_FLUSH_PENDING | FLOW_RING_DELETE_RESP_PENDING)) {
		pciedev_process_pending_flring_resp(pciedev, flow_ring);
	}
	pciedev_schedule_sqs_timer(pciedev);

	/* pciedev_update_txstatus FASTPATH */

	/* Keeping count of how many host tx lfrags are freed while in D3 */
	if (pciedev_ds_in_host_sleep(pciedev)) {
		pciedev->num_tx_status_in_d3 += nframes;
	}

	if (dll_empty(&pciedev->active_flowring_list)) {
		PCIEDEV_TXCPL_COMMIT_PEND_ITEMS(pciedev);
	}

slow_mode:
	while ((p = spktq_deq(spq))) {
		PKTFREE(pciedev->osh, p, TRUE);
	}
} /* pciedev_spktq_callback */

/* Rollback the flowring fetch ptr back to last read ptr
 *	Resets all pending fetch requests.
 *	Maintain a rollback pending state if fetch pending
 *	Called during
 *	1. PS mode transition
 *	2. TAF suspend from MU transitions
 */
uint16
pciedev_flow_ring_data_cancel(void* ctx, uint16 ringid, bool relinquish, uint32 rewind_cnt)
{
	struct dngl_bus * pciedev = (struct dngl_bus *)ctx;
	flowring_t *flow_ring;
	uint16 count = 0;

	flow_ring = pciedev->h2d_submitring_ptr[ringid];
	ASSERT(flow_ring);

	if (FLOW_RING_SUP_PEND_ISSET(flow_ring)) {
		return count;
	}

	if (!PCIEDEV_SCB_FLOWID_VALID(pciedev, flow_ring->scb_flowid))
		return count;

	/* Skip the suspend if flow is pending delete */
	if (flow_ring->status & (FLOW_RING_FAST_DELETE_ACTIVE | FLOW_RING_FLUSH_PENDING |
		FLOW_RING_DELETE_RESP_PENDING)) {
		return count;
	}

	/* Ignore data suspend while in the middle of txpost processing
	 * Rd ptrs are not yet synchronized to do a flow ring suspend
	 */
	if (pciedev->txpost_sendup_block && !relinquish) {
		return count;
	}

#if defined(WLSPP) && defined(BCMDBG)
	/* Make sure no pending SPP req at this point */
	ASSERT(MSGBUF_SPP_PKTS(flow_ring) == 0);
#endif /* WLSPP */

	count = FETCH_PEND_CNT(flow_ring);
#ifdef BCMDBG
	if (pciedev_flowring_state_get(pciedev, ringid) != FLOW_RING_STATE_ACTIVE) {
		PCI_ERROR(("flow not active while trying to rewind : ringid %d rwind cnt %d\n",
			ringid, rewind_cnt));
		FLRING_DUMP(pciedev, flow_ring);
		ASSERT(0);
	}

	if (count != (rewind_cnt + MSGBUF_V2R_PKTS(flow_ring))) {
		PCI_ERROR(("rewind cnt mismatch ERR  ringid %d lcl cnt %d  rewind cnt %d",
			ringid, count, rewind_cnt));
		FLRING_DUMP(pciedev, flow_ring);
		ASSERT(0);
	}
#endif
	/* Rewind the fetch pointer */
	flow_ring->cmn.fetch_ptr = MSGBUF_RD(flow_ring);

	/* Mark the flow ring as suppression pending.
	 * Reusing the alreading exisitng FLOW_RING_SUP_PENDING flag.
	 * Reset on fetch_pending and inflight ==0
	 */

	/* pciedev layer fetch pend is reset to 0 here so that
	 * a eops response could be immediately sent.
	 * flow ring fetch pending is decremented only when
	 * pkts arrive from hwa fetch - pciedev_hwa_txpost_pkt2native
	 */
	if (MSGBUF_V2R_PKTS(flow_ring)) {
		uint8 sqs_client;
		/* Move fetch pending pkt count to suppress_fetch_pend */
		ASSERT(MSGBUF_V2R_SUPPRESS(flow_ring) == 0);
		MSGBUF_V2R_SUPPRESS(flow_ring) = MSGBUF_V2R_SCHED(flow_ring) +
			MSGBUF_V2R_UNSCHED(flow_ring);
		PCIEDEV_SQS_V2R_SUPPRESS(pciedev) += MSGBUF_V2R_SUPPRESS(flow_ring);

		/* SQS layer dequeue of scheduled fetch pending pkts */
		FOREACH_SQS_CLIENT(sqs_client) {
			pciedev_sqs_v2r_dequeue(pciedev, ringid,
				MSGBUF_CLIENT_V2R_PKTS(flow_ring, sqs_client), FALSE, sqs_client);
		}
		FLOW_RING_SUP_PEND_SET(flow_ring);
	}

	if (count) {
		/* Increment Virtual packets */
		sqs_vpkts_rewind(pciedev, flow_ring, count);
	}

#if defined(PCIE_HBQD) && defined(BCMDBG)
	pciedev_vpkts_audit(pciedev, __FUNCTION__,  flow_ring->cmn.ringid);
#endif
	return count;
}

void
pciedev_flow_ring_update_rdptr(void* ctx, uint32 ringid, uint16 pkt_cnt)
{
	struct dngl_bus *pciedev = (struct dngl_bus *)ctx;
	flowring_t *flow_ring;

	/* Retrieve Flow ring ptr */
	flow_ring = pciedev->h2d_submitring_ptr[ringid];
	ASSERT(flow_ring);
	ASSERT(!FLOW_RING_SUP_PEND_ISSET(flow_ring));

	if (pkt_cnt == 0)
		return;

	/* Advance the rd_ptr */
	MSGBUF_RD(flow_ring) = (MSGBUF_RD(flow_ring) + pkt_cnt) % MSGBUF_MAX(flow_ring);

	pciedev->txcpl_last_queued_ring = flow_ring;
	pciedev_sync_flowring_read_ptrs(pciedev);
}

uint16
pciedev_d2h_req_len(void* ctx)
{
	struct dngl_bus * pciedev = (struct dngl_bus *)ctx;

	ASSERT(pciedev);

	return (pktq_n_pkts_tot(&pciedev->d2h_req_q));
}

void
pciedev_txpost_sendup_block(void* ctx, bool block)
{
	struct dngl_bus * pciedev = (struct dngl_bus *)ctx;

	pciedev->txpost_sendup_block = block;
}

bool
pciedev_txpost_sendup_is_blocked(void* ctx)
{
	struct dngl_bus * pciedev = (struct dngl_bus *)ctx;

	return pciedev->txpost_sendup_block;
}

#if defined(PCIE_HBQD) && defined(BCMDBG)
void
pciedev_vpkts_audit(void* ctx, const char* fn, uint16 ringid)
{
	struct dngl_bus * pciedev = (struct dngl_bus *)ctx;
	flowring_t *flow_ring;
	uint16 total;

	/* Retrieve Flow ring ptr */
	flow_ring = pciedev->h2d_submitring_ptr[ringid];
	ASSERT(flow_ring);
	total =  MSGBUF_V_PKTS(flow_ring) + MSGBUF_SPP_PKTS(flow_ring);

	if (total != MSGBUF_HOST_PKTS(flow_ring)) {
		printf("Virtual packet audit fail from %s :  Vkpts total %d host cnt %d\n",
			fn, total, MSGBUF_HOST_PKTS(flow_ring));
		FLRING_DUMP(pciedev, flow_ring);
		OSL_SYS_HALT();
	}
}
#endif /* PCIE_HBQD && BCMDBG */

void
pciedev_inflight_cnt(struct dngl_bus * pciedev, uint16 *buf)
{
	flowring_t *flow_ring;
	uint16 ringid = *buf;
	flow_ring = pciedev->h2d_submitring_ptr[ringid];
	ASSERT(flow_ring);
	*buf = (flow_ring->pktinflight + MSGBUF_SPP_PKTS(flow_ring) +
		MSGBUF_V2R_PKTS(flow_ring));
}

/* Return V2R request count for unscheduled traffic.
 * 1. TAF disabled/compiled out/bypass mode
 * 2. Unscheduled flows -BCMC
 */
uint16
pciedev_unsched_v2r_request(struct dngl_bus * pciedev, flowring_t *flow_ring)
{
	uint16 inflight = 0;
	uint16 v2r_request = 0;
	uint16 inflight_max;

	/* Check for a valid flowid */
	ASSERT(PCIEDEV_SCB_FLOWID_VALID(pciedev, flow_ring->scb_flowid));

	v2r_request = MSGBUF_V_PKTS(flow_ring);
	inflight_max = MSGBUF_BCMC(flow_ring)  ? pciedev->bcmc_inflight_max : pciedev->inflight_max;

	/* Unscheduled traffic. Limit outstanding pkts in the system
	 * Pkts could be distributed among below stacks
	 * 1. SPP request queue
	 * 2. V2R pending in HWA 3a layer
	 * 3. inflight waiting for tx status in WL layer
	 */
	inflight = MSGBUF_SPP_PKTS(flow_ring) + MSGBUF_V2R_PKTS(flow_ring) +
		flow_ring->pktinflight;

	if (inflight >= inflight_max) {
		return 0;
	}

	v2r_request = MIN(v2r_request, (inflight_max - inflight));

	return v2r_request;
}

/* If WR index changes since last peek, then new pkts have arrived */
#ifdef PCIE_HBQD
static int16
msgbuf_vpkts_increment(struct dngl_bus *pciedev, flowring_t *msgbuf)
{
	pcie_rw_index_t new_wr = {.value = MSGBUF_QDWR(msgbuf)};
	pcie_rw_index_t old_wr = {.value = MSGBUF_WR_PEEKED(msgbuf)};
	int vpkts  = NTXPACTIVE(old_wr.idx, new_wr.idx, MSGBUF_MAX(msgbuf));
	PD_BUZZZ_LOG_BUS_WR(pciedev, msgbuf, vpkts);
	if (new_wr.idx >= MSGBUF_MAX(msgbuf)) {
		uint64 haddr_64 = 0;
		haddr64_t haddr = pciedev->dmaindex_h2d_wr.haddr64;
		HADDR64_TO_U64(haddr, haddr_64);
		printf("Invalid wr_idx: wr %d depth %d ringid %d\n", new_wr.idx,
			MSGBUF_MAX(msgbuf), msgbuf->cmn.ringid);
		sbtopcie_print(haddr_64 + msgbuf->cmn.ringid * PCIE_RW_INDEX_SZ, PCIE_RW_INDEX_SZ);
		printf("Below is for all WR indices\n");
		sbtopcie_print(haddr_64, BCMPCIE_GET_MAX_TX_FLOWS * PCIE_RW_INDEX_SZ);
		OSL_SYS_HALT();
	}
	vpkts += (new_wr.qd - old_wr.qd);
	if (vpkts < 0) {
		PCI_INFORM(("%s Negative Vpkts: ringid %d wr %d wr_peeked %d new_qd %d "
				"old qd %d v_pkts %d\n", __FUNCTION__, msgbuf->cmn.ringid,
				new_wr.idx, old_wr.idx, new_wr.qd, old_wr.qd, vpkts));
	}
	MSGBUF_WR_PEEKED(msgbuf) = new_wr.value;
	return (int16)vpkts;
}
#else /* !PCIE_HBQD */
static int16
msgbuf_vpkts_increment(struct dngl_bus *pciedev, flowring_t *msgbuf)
{
	int new_wr = MSGBUF_WR(msgbuf);
	int old_wr = MSGBUF_WR_IDX_PEEKED(msgbuf);
	int vpkts  = NTXPACTIVE(old_wr, new_wr, MSGBUF_MAX(msgbuf));
	MSGBUF_WR_IDX_PEEKED(msgbuf) = new_wr;
	PD_BUZZZ_LOG_BUS_WR(pciedev, msgbuf, vpkts);
	return (int16)vpkts;
}
#endif /* !PCIE_HBQD */

uint16
msgbuf_vpkts_enq(struct dngl_bus *pciedev, flowring_t *msgbuf)
{
	int16 vpkts;
	vpkts = msgbuf_vpkts_increment(pciedev, msgbuf);
	if (vpkts > 0) {
		/* Flow ring V pkt increment */
		pciedev_sqs_msgbuf_v_pkts_enqueue(pciedev, msgbuf->cmn.ringid, vpkts);
		/* Update TAF V pkt */
		wlc_sqs_vpkts_enqueue(pciedev->wlc_ctx, (msgbuf)->scb_flowid,
			MSGBUF_TID(msgbuf), vpkts);
	} else if (vpkts < 0) {
		/* V pkts removed. */
		wlc_sqs_bq_trim(pciedev->wlc_ctx, (msgbuf)->scb_flowid,
			MSGBUF_TID(msgbuf), ABS(vpkts));
#if defined(SQS_DBG) || defined(PCIEDEV_SQS_DBG)
		/* Increment trim count */
		MSGBUF_BQTRIM_CNT(msgbuf) += ABS(vpkts);
#endif /* SQS_DBG || PCIEDEV_SQS_DBG */
	}
	return vpkts;
};
/* Send dummy txcompletion with bq_drain bit set in the txcpl message.
 * This triggers host to move packets from BQ into flow ring
 */
void
pciedev_msgbuf_bq_drain(void* ctx, uint16 ringid)
{
	struct dngl_bus * pciedev = (struct dngl_bus *)ctx;
	flowring_t *flow_ring;

	if (!pciedev->txcpl_bq_drain_enab)
		return;

	/* Retrieve Flow ring ptr */
	flow_ring = pciedev->h2d_submitring_ptr[ringid];

	ASSERT(flow_ring);

	/* Send dummy txcpl everytime flow ring occupancy falls
	 * below half the size with BQ still occupied
	 */
	if ((MSGBUF_FLRNG_PKTS(flow_ring) < (MSGBUF_MAX(flow_ring) / 2)) &&
		MSGBUF_QD(flow_ring)) {
		if (PCIEDEV_QUEUE_TXSTATUS(pciedev, 0x3, flow_ring->ifindex, ringid, 0, 0, 1, 0) ==
			HWA_SUCCESS) {
			pciedev->txcpl_bq_drain_cnt++;
		}
	}
}
