/*
 * PCIEDEV flow ring data structures and macro definitions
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

#ifndef _pciedev_txflow_h_
#define _pciedev_txflow_h_

#include <typedefs.h>
#include <osl.h>
#include <d11_cfg.h>
#include <pciedev_rings.h>

/* Flow ring status */

/** set when creating a flow ring. is never reset. */
#define FLOW_RING_ACTIVE		(1 << 0)
/**
 * 0: either no packet needs to be fetched, or a single packet fetch is in progress.
 * 1: one or more packets need to be fetched from the host.
 */
#define FLOW_RING_PKT_PENDING		(1 << 1)
/** flow control related, set eg when WL is in power save mode */
#define FLOW_RING_PORT_CLOSED		(1 << 2)
/** flow control related, set eg when WL IF is closed to for example scan */
#define FLOW_RING_IF_CLOSED		(1 << 3)
/** Combination flag to check if flow ring is closed */
#define FLOW_RING_CLOSED		(FLOW_RING_PORT_CLOSED | FLOW_RING_IF_CLOSED)
/**
 * set when host requested to delete a ring but the applicable ring still contains packets, ring
 * will be deleted once packets are flushed by the dongle.
 */
#define FLOW_RING_DELETE_RESP_PENDING	(1 << 4)
/** set when the ring is starting to flush (but has not completed the flush yet) */
#define FLOW_RING_FLUSH_RESP_PENDING	(1 << 5)
/** set while the ring is being flushed */
#define FLOW_RING_FLUSH_PENDING		(1 << 6)
/** set when one or more packets on the ring need to be retransmitted */
#define FLOW_RING_SUP_PENDING		(1 << 7)
#define FLOW_RING_DELETE_RESP_RETRY	(1 << 9)
#define FLOW_RING_FLUSH_RESP_RETRY	(1 << 10)
/** set when txstatus and fetch is to be suppressed for fast delete ring */
#define FLOW_RING_FAST_DELETE_ACTIVE	(1 << 13)
/** relink flowring in case it was delinked due to roaming */
#define FLOW_RING_ROAM_CHECK		(1 << 14)

#define FLOW_RING_SUP_PEND_SET(msgbuf) \
	((msgbuf)->status |= FLOW_RING_SUP_PENDING)
#define FLOW_RING_SUP_PEND_ISSET(msgbuf) \
	((msgbuf)->status & FLOW_RING_SUP_PENDING)
#define FLOW_RING_SUP_PEND_RESET(msgbuf) \
	((msgbuf)->status &= ~FLOW_RING_SUP_PENDING)

#define FLOW_RING_FLUSH_PEND_SET(msgbuf) \
	((msgbuf)->status |= FLOW_RING_FLUSH_PENDING)
#define FLOW_RING_FLUSH_PEND_ISSET(msgbuf) \
	((msgbuf)->status & FLOW_RING_FLUSH_PENDING)
#define FLOW_RING_FLUSH_PEND_RESET(msgbuf) \
	((msgbuf)->status &= ~FLOW_RING_FLUSH_PENDING)

#define FLOW_RING_FAST_DELETE_SET(msgbuf) \
	((msgbuf)->status |= FLOW_RING_FAST_DELETE_ACTIVE)
#define FLOW_RING_FAST_DELETE_ISSET(msgbuf) \
	((msgbuf)->status & FLOW_RING_FAST_DELETE_ACTIVE)
#define FLOW_RING_FAST_DELETE_RESET(msgbuf) \
	((msgbuf)->status &= ~FLOW_RING_FAST_DELETE_ACTIVE)

/** timeout to delete suppression related info from flow */
#define PCIEDEV_FLOW_RING_SUPP_TIMEOUT	5000

#define FLOW_RING_SUP_PEND_RESET_READY(flow_ring) \
	(FLOW_RING_SUP_PEND_ISSET(flow_ring) && (MSGBUF_V2R_PKTS(flow_ring) == 0))

/* Datastructure filled by BUS layer for HWA to handle CFP enqueue */
typedef struct hwa_cfp_tx_info {
	bool cfp_capable;	/* CFP Capable List */
	uint8 pktlist_prio;	/* Packet list priority */
	uint16 scb_flowid;	/* Packet list SCB Flow ID */
	uint32 expiry_time;	/* Expiry time read from TSF */
	uint16 ringid;		/* Packet list ring id */
	uint16 ring_state;	/* Packet list ring state */
} hwa_cfp_tx_info_t;

#ifdef WLCFP
extern void pciedev_hwa_cfp_tx_enabled(struct dngl_bus *pciedev, uint32 flowid,
	uint16 eth_type, uint8 prio, uint32 pktlist_count, hwa_cfp_tx_info_t *hwa_cfp_tx_info);
#endif /* WLCFP */
uint16 pciedev_flowring_state_get(struct dngl_bus *pciedev, uint16 flowid);
void pciedev_hwa_process_pending_flring_resp(struct dngl_bus *pciedev, uint16 ringid);
extern int pciedev_queue_multiple_txstatus(struct dngl_bus *pciedev, uint32 pktid,
	uint8 ifindx, uint16 ringid, uint16 txstatus, void *p);
extern int pciedev_update_multiple_txstatus(struct dngl_bus *pciedev, uint16 flowid,
	bool hold, void *p);

void hwa_upd_last_queued_flowring(struct dngl_bus * pciedev, uint16 ringid);
void hwa_sync_flowring_read_ptrs(struct dngl_bus *pciedev);
void pciedev_hwa_d2h_req_q_send(struct dngl_bus *pciedev);
#ifdef HWA_PKTPGR_PCIEDEV_D2H_TXS_USE_PSPL
void pciedev_d2h_txs_push_to_host(struct dngl_bus *pciedev);
#endif /* HWA_PKTPGR_PCIEDEV_D2H_TXS_USE_PSPL */

int pciedev_hwa_queue_rxcomplete_fast(struct dngl_bus *pciedev, uint32 pktid);
void pciedev_hwa_flush_rxcomplete(struct dngl_bus *pciedev);
void pciedev_hwa_queue_rxcomplete_msgring(struct dngl_bus *pciedev, msgring_t *ring);

#define PCIEDEV_QUEUE_TXSTATUS(pciedev, pktid, ifindx, ringid, txstatus, pcap, bq_drain, \
	                       pktdata_lsb16) \
	({BCM_REFERENCE(txstatus); \
	hwa_txcple_wi_add(hwa_dev, pktid, ringid, ifindx, pcap, bq_drain, pktdata_lsb16);})
#define PCIEDEV_TXCPL_COMMIT_PEND_ITEMS(pciedev) \
	if (hwa_txcple_pend_item_cnt(hwa_dev)) { \
		hwa_txcple_commit(hwa_dev); \
	}
#define PCIEDEV_RXCPL_COMMIT_PEND_ITEMS(pciedev, glom) \
	if (hwa_rxcple_pend_item_cnt(hwa_dev)) { \
		hwa_rxcple_commit(hwa_dev); \
	}

// PairRxLfrag for 8-in-2 RxLfrag
#if defined(PAIRRXLFRAG)
#define PCIEDEV_PRX_EXPR(expr)	expr
// MPDURxLfrag for 16-in-3 RxLfrag
#if defined(MPDURXLFRAG)
#define PCIEDEV_MRX_EXPR(expr)	expr
#else
#define PCIEDEV_MRX_EXPR(expr)
#endif /* MPDURXLFRAG */
#else
#define PCIEDEV_PRX_EXPR(expr)
#define PCIEDEV_MRX_EXPR(expr)
#endif /* PAIRRXLFRAG */

#ifdef WLCFP

/** --- Section: Cached Flow Processing in PCIe Bus Layer. ------------------ */
#define FD_CFP_UNIT 0  /* single radio, unit #0 */

#endif /* WLCFP */

/* Handlings and operations of flow ring
 */
/** TxPost flowrings setup/cleanup */
extern int BCMATTACHFN(pciedev_setup_flowrings)(struct dngl_bus *pciedev);
extern void BCMATTACHFN(pciedev_cleanup_flowrings)(struct dngl_bus *pciedev);

extern int pciedev_process_flow_ring_create_rqst(struct dngl_bus * pciedev, void *p);
extern int pciedev_process_flow_ring_delete_rqst(struct dngl_bus * pciedev, void *p);
extern void pciedev_process_flow_ring_flush_rqst(struct dngl_bus * pciedev, void *p);
extern int pciedev_send_flow_ring_delete_resp(struct dngl_bus *pciedev, uint16 flowid,
	uint32 status, void *p);
extern void pciedev_send_flow_ring_flush_resp(struct dngl_bus *pciedev, uint16 flowid,
	uint32 status, void *p);
extern uint32 pciedev_flow_ring_flush_pending(struct dngl_bus * pciedev, char* buf, uint32 inlen,
	uint32 *outlen);
extern int pciedev_dump_flow_ring(flowring_t *flow_ring);
extern int pciedev_dump_prio_rings(struct dngl_bus * pciedev);
extern int sqs_vpkts_dump(struct dngl_bus *pciedev, uint16 scb_flowid);
extern void sqs_vpkts_rewind(struct dngl_bus *pciedev, flowring_t *flow_ring,
	uint16 count);
extern bool sqs_flow_ring_active(void* arg, uint16 ringid);
/* Per flowring, a v2r_request from WL is sent to SQS V2R convertor, may fail */
extern uint16 sqs_v2r_request(void* arg, uint16 ringid, uint16 v2r_request,
	uint8 sched_flags, bool enq_head);
extern uint16 sqs_v2r_request_hwa(void* arg, uint8 trans, uint16 ringid, uint16 v2r_request,
	uint32 sched_flags);
extern int sqs_fetch_packets_force(struct dngl_bus *pciedev, flowring_t *flow_ring);
extern void pciedev_schedule_sqs_timer(struct dngl_bus *pciedev);
/* Resume the stride walk on txstatus */
extern void pciedev_sqs_stride_resume(struct dngl_bus *pciedev);
extern void pciedev_sqs_v2r_dequeue(struct dngl_bus *pciedev, uint16 ringid,
	uint16 pkt_count, bool taf_enqueue, uint8 sqs_client);
extern void pciedev_scb_flow_delink(struct dngl_bus *pciedev, uint16 cfp_flowid);
extern int pciedev_flush_flowrings_pend_resp(struct dngl_bus *pciedev);

extern uint16 msgbuf_vpkts_enq(struct dngl_bus *pciedev, flowring_t *flow_ring);

extern int pciedev_update_txstatus(struct dngl_bus *pciedev, uint16 flowid, bool hold,
	uint16 pkt_cnt);

extern bool pciedev_flow_mismatch(struct dngl_bus *pciedev, flowring_t *flow_ring,
	uchar *da);

extern flowring_t *pciedev_hwa_get_flowring(struct dngl_bus *pciedev, uint16 flowid);

#if defined(SBTOPCIE_INDICES)
extern void pciedev_upd_last_queued_flowring(struct dngl_bus * pciedev, uint16 ringid);
#endif /* SBTOPCIE_INDICES */

#endif /* _pciedev_txflow_h */
