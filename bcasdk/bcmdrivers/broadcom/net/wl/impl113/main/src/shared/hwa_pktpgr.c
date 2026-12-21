/*
 * HWA Packet Pager Library routines
 * - response ring handlers
 * - attach, config, preinit, init, status and debug dump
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
 * $Id: hwa_pktpgr.c 880324 2026-10-09 12:41:24Z $
 *
 * vim: set ts=4 noet sw=4 tw=80:
 * -*- Mode: C; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*-
 */

/**
 * ============================================================================
 * HWA Packet Pager - Hardware-Assisted Packet Paging System
 * ============================================================================
 *
 * Overview:
 * --------
 * The Packet Pager is a hardware-accelerated memory management system designed
 * to reduce embedded memory requirements in PCIe Full Dongle WLAN chipsets. It
 * implements an on-demand paging mechanism that maintains a small working set
 * of packets in dongle memory while storing the majority of packets in host DDR,
 * achieving memory savings of up to 2 MBytes.
 *
 * Motivation:
 * -----------
 * PCIe Full Dongle WLAN chipsets require significant embedded memory for:
 * - Software instruction space (text segment)
 * - Runtime state (BSS configs, SCB cubbies, flowring state)
 * - Packet storage pools (TxLfrag, RxLfrag, shared Lbuf)
 * - MAC interface descriptor rings (RxFIFOs, TxFIFOs)
 *
 * As feature sets expand (16MU, 64+ stations, BA256, MU37), memory requirements
 * grow exponentially, making chipsets cost-prohibitive. The Packet Pager addresses
 * this by moving packet storage and MAC descriptor rings to host DDR, reducing
 * dongle memory requirements while maintaining performance.
 *
 * Architecture - Cache-Like Paradigm:
 * -----------------------------------
 * The Packet Pager operates similar to a CPU cache:
 *
 *   HostPktPool (Host DDR)          DnglPktPool (Dongle Memory)
 *   ======================           ============================
 *   Large backing store              Small working set cache
 *   (up to 8192 packets)             (512-2048 packets)
 *        |                                   |
 *        |<-- PAGE-IN (cache fill)           |
 *        |                                   |
 *        |-- PAGE-OUT (write-back) -->       |
 *
 * Key Differences from CPU Cache:
 * - All operations are SW-directed (no autonomous prefetch/eviction)
 * - Operates in units of packets (256B: 128B context + 128B data_buffer)
 * - Requires pointer relocation during PAGE-OUT (packet lists must remain valid)
 * - No dirty bit tracking (PAGE-OUT command specifies if DMA is needed)
 *
 * Packet Types:
 * - RxLfrag: Receive packet with host fragment info (no HWA structure)
 * - TxLfrag: Transmit packet with HWA structure and host fragment info
 * - Shared Lbuf: Control packets (not managed by Packet Pager)
 *
 * PktMapId:
 * Each packet context includes a 2-byte PktMapId field that identifies the
 * slot index in HostPktPool where the packet is allocated. This ID is used
 * for pointer relocation during PAGE-OUT operations.
 *
 * Core Operations:
 * ----------------
 *
 * 1. PAGE-IN Operations (Host -> Dongle):
 *    ------------------------------------
 *    Fetches packets from HostPktPool to DnglPktPool for processing.
 *
 *    a) PAGE-IN RxProcess:
 *       - Triggered when MAC receives packets into RxFIFO
 *       - HWA-1b allocates DnglPktPool packet
 *       - Packet Pager DMAs 128B data_buffer from HostPktPool
 *       - HWA-1b constructs RxLfrag context from D11B interface (RPH + PktMapId)
 *       - Returns packet list to SW for RX processing
 *
 *    b) PAGE-IN TxPost:
 *       - Triggered when SW schedules flowring work items for transmission
 *       - HWA-3a allocates HostPktPool and DnglPktPool packets
 *       - HWA-3a constructs TxLfrag context (802.3 header + host fragment info)
 *       - Returns packet chain to SW for 802.11 protocol conversion
 *
 *    c) PAGE-IN TxStatus:
 *       - Triggered during TxStatus processing for callback execution
 *       - Fetches complete packet contexts and data_buffers from HostPktPool
 *       - Enables SW to access packet data for free callbacks
 *
 * 2. PAGE-OUT Operations (Dongle -> Host):
 *    -------------------------------------
 *    Writes packets from DnglPktPool to HostPktPool and programs MAC FIFOs.
 *
 *    a) PAGE-OUT Packet List:
 *       - Triggered when SW releases packets to MAC TxFIFO
 *       - Packet Pager relocates packet context pointers:
 *         * Internal pointers (Lbuf.CONTROL.data): offset-based relocation
 *         * External pointers (Lbuf.CONTROL.next/link): PktMapId-based relocation
 *       - DMAs packet contexts and data_buffers to HostPktPool
 *       - Programs MAC TxFIFO descriptors in host memory
 *       - Handles AMSDU aggregation and MPDU linking
 *
 * 3. PAGE-MGR Operations (Packet Manager):
 *    -------------------------------------
 *    Hardware Packet Manager manages packet pool allocation/deallocation.
 *
 *    a) ALLOC Operations:
 *       - ALLOC_RX: Allocate RxLfrag packets (context + data_buffer)
 *       - ALLOC_RX_RPH: Allocate RxLfrag with pre-initialized RPH (RxPost Host Info)
 *       - ALLOC_TX: Allocate TxLfrag packets (context only, data_buffer attached later)
 *
 *    b) FREE Operations:
 *       - FREE_RX: Free RxLfrag packets back to pools
 *       - FREE_TX: Free TxLfrag packets back to pools
 *       - FREE_RPH: Free RxPost Host Info entries (recycle RPH for dropped packets)
 *       - FREE_DDBM: Free Dongle Data Buffer Memory packets
 *
 *    c) PUSH/PULL Operations:
 *       - PUSH: Transfer packet context to HostPktPool (without data_buffer)
 *       - PULL: Retrieve packet context from HostPktPool to DnglPktPool
 *       - Used for PKTTAG extension and deferred packet processing
 *
 *    d) PQC (Packet Queue Context) Operations:
 *       - PQC_PUSH: Push MPDU list to Packet Queue Context for AMPDU aggregation
 *       - PQC_JOIN: Join two PQC queues for multi-queue aggregation
 *       - PQC_PULL: Pull aggregated MPDU list from PQC for transmission
 *
 * Pointer Relocation:
 * -------------------
 * When packets are paged out, packet context pointers must be relocated to
 * remain valid in host memory:
 *
 *   Internal Pointer (Lbuf.CONTROL.data):
 *   - Points to data_buffer within the same packet
 *   - Relocated using offset calculation:
 *     Host.data = Host.LbufAddr + (Dngl.data - Dngl.LbufAddr)
 *
 *   External Pointers (Lbuf.CONTROL.next, Lbuf.CONTROL.link):
 *   - Point to other packets in a packet list
 *   - Relocated using PktMapId lookup:
 *     Host.next = HostPktPool[Dngl.next->PktMapId]
 *
 * Packet Pager maintains a Packet Page Table (PktPageTbl) to track which host
 * packets are currently paged into dongle slots, enabling efficient pointer
 * relocation during PAGE-OUT operations.
 *
 * Integration with HWA Blocks:
 * ----------------------------
 * The Packet Pager integrates with HWA2.2 blocks:
 *
 *   HWA-1a (RxPost): Receives RxPost work items from PCIe host
 *                    -> Triggers Packet Manager ALLOC_RX_RPH
 *
 *   HWA-1b (RxFill): Autonomous Rx ReFill with Packet Pager
 *                    -> Services PAGE-IN RxProcess requests
 *                    -> Programs RxFIFO descriptors with paged packets
 *
 *   HWA-2a (RxDATA): Processes received packets
 *                    -> Issues PAGE-IN RxProcess requests
 *
 *   HWA-3a (TxPost): Constructs TxLfrag from flowring work items
 *                    -> Services PAGE-IN TxPost requests
 *                    -> Allocates HostPktPool and DnglPktPool packets
 *
 *   HWA-3b (TxFIFO): Programs MAC TxFIFO descriptors
 *                    -> Services PAGE-OUT requests
 *                    -> Relocates pointers and DMAs packets to host
 *
 *   HWA-4a (TxSTAT): Processes TxStatus
 *                    -> Issues PAGE-IN TxStatus requests for callback processing
 *
 * Request/Response Interface:
 * ---------------------------
 * Packet Pager uses circular ring interfaces for SW-HW communication:
 *
 *   S2H (SW to HW) Request Rings:
 *   - PAGE-IN Request Ring: RxProcess, TxPost, TxStatus requests
 *   - PAGE-OUT Request Ring: Packet list transmission requests
 *   - PAGE-MGR Request Rings: ALLOC, FREE, PUSH, PULL, PQC operations
 *
 *   H2S (HW to SW) Response Rings:
 *   - PAGE-IN Response Ring: Completed PAGE-IN operations
 *   - PAGE-OUT Response Ring: Completed PAGE-OUT operations
 *   - PAGE-MGR Response Ring: Completed PAGE-MGR operations (except FREE)
 *
 * Each interface element includes:
 * - Transaction ID (8-bit): Pairs requests with responses
 * - Command type: Identifies operation type
 * - Packet list pointers: Head/tail of packet chain
 * - Status/error information
 *
 * Free Request Batching:
 * ---------------------
 * To reduce PCIe transaction overhead, Packet Pager supports batched free
 * requests. SW accumulates multiple free requests and issues a single
 * PAGE-MGR FREE command with a packet list, rather than individual free
 * requests per packet.
 *
 * Memory Coherency:
 * -----------------
 * HostPktPool memory is treated as uncacheable with respect to the dongle CPU.
 * SW may directly access HostPktPool using:
 * - SBTOPCIE: Dongle Programmed IO mechanism
 * - BME (Byte Move Engine): Non-descriptor based mem2mem DMA
 *
 * Packet Pager issues PCIe DMA transactions directly to/from HostPktPool
 * without snooping the embedded ARM CPU complex via CCI.
 *
 * Performance Characteristics:
 * ----------------------------
 * - PAGE-IN latency: ~PCIe transaction time + DMA transfer time
 * - PAGE-OUT latency: Pointer relocation + DMA transfer + MAC FIFO programming
 * - Free request batching: Reduces PCIe overhead by 10-100x for bulk operations
 * - Response ring processing: Unbounded to minimize packet hold time
 * - Interrupt coalescing: Reduces CPU interrupt overhead
 *
 * Error Handling:
 * ---------------
 * - Request ring full: Retry with backoff, or assert if persistent
 * - Resource starvation: RPH starvation, DDBM exhaustion detection
 * - Transaction ID validation: Detects duplicate or invalid responses
 * - wl_reinit support: Soft reset recovery with packet reclamation
 *
 * Memory Savings:
 * --------------
 * Estimated savings:
 * - MAC TxFIFO interfaces: ~1 MByte (moved to host DDR)
 * - Packet storage: ~1 MByte (reduced from 1.4MB to 412KB working set)
 * - Total: ~2 MBytes reduction in dongle memory requirements
 *
 * Trade-offs:
 * -----------
 * Benefits:
 * - Significant memory reduction (up to 2 MBytes)
 * - Enables larger feature sets (more MUs, stations, BA256)
 * - Cost-effective solution for Full Dongle chipsets
 *
 * Costs:
 * - PCIe bandwidth overhead for PAGE-IN/PAGE-OUT operations
 * - Pointer relocation overhead during PAGE-OUT
 * - Increased complexity in packet management
 * - Potential latency impact for packet processing
 *
 * Usage Example:
 * --------------
 * // RX Path:
 * // 1. HWA-1a receives RxPost work item, allocates packet via Packet Manager
 * // 2. HWA-1b programs RxFIFO with paged packet
 * // 3. MAC receives packet, SW issues PAGE-IN RxProcess request
 * // 4. Packet Pager DMAs data_buffer, HWA-1b constructs context
 * // 5. SW processes packet, then frees via PAGE-MGR FREE_RX
 *
 * // TX Path:
 * // 1. SW issues PAGE-IN TxPost request for flowring work items
 * // 2. HWA-3a allocates packets, constructs TxLfrag context
 * // 3. SW performs 802.3->802.11 conversion, AMSDU/AMPDU aggregation
 * // 4. SW issues PAGE-OUT request to release to MAC TxFIFO
 * // 5. Packet Pager relocates pointers, DMAs to host, programs FIFO
 * // 6. After TxStatus, SW frees packets via PAGE-MGR FREE_TX
 */

#include <typedefs.h>
#include <osl.h>
#include <bcmendian.h>
#include <bcmutils.h>
#include <bcmstdlib_s.h>
#include <bcmpcie.h>
#include <bcmmsgbuf.h>
#include <hwa_lib.h>
#include <bcmhme.h>
#include <wlc_cfg.h>
#include <wlc_pub.h>
#ifdef HNDPQP
#include <hnd_pqp.h>
#include <wlc.h>
#endif
#include <sbtopcie.h> // sbtopcie_print()
#include <wlc_spp.h>
#include <d11_cfg.h>
#if defined(UTXD_POOL) || defined(TAB_POOL)
#include <hnd_pktpool.h>
#endif /* UTXD_POOL || TAB_POOL */
#ifdef SW_PAGING
#include <swpaging.h>
#endif

/**
 * +--------------------------------------------------------------------------+
 *  Section: Handlers invoked to process Packet Pager Responses
 *  Parameter "hwa_pp_cmd_t *" is treated as a const pointer.
 * +--------------------------------------------------------------------------+
 */
// Forward declarations of all response ring handlers
#define HWA_PKTPGR_HANDLER_DECLARE(resp) \
static int hwa_pktpgr_ ## resp(void *ctx, hwa_dev_t *dev, hwa_pp_cmd_t *pp_cmd)

	                                            // PAGEIN response handlers
HWA_PKTPGR_HANDLER_DECLARE(pagein_rxprocess);   //  HWA_PKTPGR_PAGEIN_RXPROCESS
HWA_PKTPGR_HANDLER_DECLARE(pagein_txstatus);    //  HWA_PKTPGR_PAGEIN_TXSTATUS
HWA_PKTPGR_HANDLER_DECLARE(pagein_txpost);      //  HWA_PKTPGR_PAGEIN_TXPOST
	                                            // PAGEOUT response handlers
HWA_PKTPGR_HANDLER_DECLARE(pageout_pktlist);    //  HWA_PKTPGR_PAGEOUT_PKTLIST
//HWA_PKTPGR_HANDLER_DECLARE(pageout_local);      //  HWA_PKTPGR_PAGEOUT_LOCAL
	                                            // PAGEMGR response handlers
HWA_PKTPGR_HANDLER_DECLARE(pagemgr_alloc_rx);   //  HWA_PKTPGR_PAGEMGR_ALLOC_RX
HWA_PKTPGR_HANDLER_DECLARE(pagemgr_alloc_rx_rph); //  HWA_PKTPGR_PAGEMGR_ALLOC_RX_RPH
HWA_PKTPGR_HANDLER_DECLARE(pagemgr_alloc_tx);   //  HWA_PKTPGR_PAGEMGR_ALLOC_TX
HWA_PKTPGR_HANDLER_DECLARE(pagemgr_push);       //  HWA_PKTPGR_PAGEMGR_PUSH
HWA_PKTPGR_HANDLER_DECLARE(pagemgr_pull);       //  HWA_PKTPGR_PAGEMGR_PULL
#ifdef HWA_PKTPGR_PQP
HWA_PKTPGR_HANDLER_DECLARE(pagemgr_pqc_push);   //  HWA_PKTPGR_PAGEMGR_PQC_PUSH
HWA_PKTPGR_HANDLER_DECLARE(pagemgr_pqc_join);   //  HWA_PKTPGR_PAGEMGR_PQC_JOIN
HWA_PKTPGR_HANDLER_DECLARE(pagemgr_pqc_pull);   //  HWA_PKTPGR_PAGEMGR_PQC_PULL
#ifdef HWA_PKTPGR_PUQ2PQC
HWA_PKTPGR_HANDLER_DECLARE(pagemgr_puq2pqc);   //  HWA_PKTPGR_PAGEMGR_PUQ2PQC
#endif /* HWA_PKTPGR_PUQ2PQC */
#endif /* HWA_PKTPGR_PQP */

#define HWA_PP_SPP_CTR_DECR(dev, p, count)	\
	({ \
		if (PKTISTXSFRAG(dev->osh, p)) { \
			wlc_spp_sched_ctr_decr(dev->wlc, SPP_SCHED_SRC_TXS, \
				SPP_CTR_ACTIVE, (count)); \
		} else { \
			wlc_spp_sched_ctr_decr(dev->wlc, SPP_SCHED_SRC_TXP_LOCAL, \
				SPP_CTR_ACTIVE, (count)); \
		} \
	})

#ifdef HWA_QT_TEST
static bool g_pktpgr_req_commit_delay = FALSE;

#if defined(HNDPQP) && defined(HWA_PKTPGR_PQP)
static void hwa_pktpgr_pqc_pull_test_rsp(hwa_dev_t *dev, uint16 pqc_id, uint16 mpdu_count,
	struct spktq *pull_q);
#endif /* HNDPQP && HWA_PKTPGR_PQP */
#endif /* HWA_QT_TEST */

static void _hwa_pktpgr_lbufpool_adjust_n_pkts(hwa_dev_t *dev, hwa_pp_lbufpool_t *lbufpool,
	uint8 pktpgr_trans_id);

#if defined(UTXD_POOL) || defined(TAB_POOL)
static void hwa_pktpgr_pktpool_empty_cb(pktpool_t *pool, void *arg);
#endif /* UTXD_POOL || TAB_POOL */

#ifdef BCM_PTEXTN
static void pkttag_extension_preinit(hwa_pktpgr_t *pktpgr);
#endif

/**
 * +--------------------------------------------------------------------------+
 *  HWAPP Common Function
 * +--------------------------------------------------------------------------+
 */

/**
 * +--------------------------------------------------------------------------+
 *  Generic Packet Pager consumer loop. Each element of the Response ring is
 *  processed by invoking the handler identified by the transaction command type
 *
 *  All elements from RD to WR index are processed, unbounded. Each response
 *  element is holding onto packets in dongle's packet storage, and needs to be
 *  promptly processed to completion.
 *  Bounding algorithms should be enforced during requests.
 *
 *  There are no response rings corresponding to Free pkt/rph/d11b requests.
 * +--------------------------------------------------------------------------+
 */
bool
hwa_pktpgr_response(hwa_dev_t *dev, hwa_pktpgr_ring_t pp_ring, hwa_callback_t callback)
{
	uint8          trans_cmd;
	uint32         elem_ix;         // location of next element to read
	hwa_pp_cmd_t  *rsp_cmd;         // pointer to command in h2s response ring
	hwa_handler_t *rsp_handler;     // response handler
	hwa_ring_t    *rsp_ring;        // hw to sw response ring
	hwa_pktpgr_t  *pktpgr;		// pktpgr local state

	HWA_FTRACE(HWApp);
	HWA_AUDIT_DEV(dev);

	pktpgr = &dev->pktpgr;
	rsp_ring = pktpgr->rsp_ring[pp_ring];

	// Skip it if the response ring is processing by another DPC.
	if (isset(&pktpgr->rsp_ring_in_process_bmp, pp_ring)) {
		goto done;
	}

	setbit(&pktpgr->rsp_ring_in_process_bmp, pp_ring);

	hwa_ring_cons_get(rsp_ring);    // fetch response ring's WR index once

	while ((elem_ix = hwa_ring_cons_upd(rsp_ring)) != BCM_RING_EMPTY) {
		rsp_cmd     = HWA_RING_ELEM(hwa_pp_cmd_t, rsp_ring, elem_ix);
		trans_cmd   = rsp_cmd->u8[HWA_PP_CMD_TRANS];
		if (!BCM_TBIT(trans_cmd, HWA_PP_CMD_INVALID)) {
			rsp_handler = &dev->handlers[callback + trans_cmd];

			// Mark this response as invalid to avoid processing again.
			rsp_cmd->u8[HWA_PP_CMD_TRANS] |= BCM_SBIT(HWA_PP_CMD_INVALID);

			(*rsp_handler->callback)(rsp_handler->context, dev, rsp_cmd);
		}
	}

	hwa_ring_cons_put(rsp_ring); // commit RD index now

	clrbit(&pktpgr->rsp_ring_in_process_bmp, pp_ring);
done:
	return !hwa_ring_is_empty(rsp_ring);

}    // hwa_pktpgr_response()

/**
 * +--------------------------------------------------------------------------+
 *  Generic API to post a Request command into one of the S2H interfaces
 *  to the Packet Pager. Caller must compose/marshall/pack a Packet Pager
 *  command, and pass to this requst API. This API copies the 16B command into
 *  a slot in the request interface. If the request ring is full a HWA_FAILURE
 *  is returned, otherwise a transaction id is returned.
 *
 *  Transaction ID is a 8bit incrementing unsigned char. As a request ring may
 *  be deeper than 256 elements, a transaction Id does not necessarily identify
 *  a unique RD index in the ring.
 * +--------------------------------------------------------------------------+
 */

int // HWApp: Post a request command
hwa_pktpgr_request(hwa_dev_t *dev, hwa_pktpgr_ring_t pp_ring, void *pp_cmd)
{
	uint8         trans_id;         // per s2h_ring incrementing transaction id
	hwa_ring_t   *req_ring;         // sw to hw request ring
	hwa_pp_cmd_t *req_cmd;          // location in s2h ring to place the cmd
	hwa_pktpgr_t *pktpgr;           // pktpgr local state

	HWA_FTRACE(HWApp);
	HWA_ASSERT(dev != (struct hwa_dev *)NULL);
	HWA_ASSERT(pp_ring < hwa_pktpgr_req_ring_max);

	pktpgr = &dev->pktpgr;
	req_ring = pktpgr->req_ring[pp_ring];

	if (hwa_ring_is_full(req_ring))
		goto failure;

	trans_id = pktpgr->trans_id[pp_ring]++; // increment transaction id
	req_cmd  = HWA_RING_PROD_ELEM(hwa_pp_cmd_t, req_ring);

	*req_cmd = *((hwa_pp_cmd_t*)pp_cmd);    // copy 16 byte command into ring
	// Clear invalid field for new request.
	req_cmd->u8[HWA_PP_CMD_TRANS] = BCM_CBIT(req_cmd->u8[HWA_PP_CMD_TRANS],
		HWA_PP_CMD_INVALID);

	// Take one bit from trans_id for special purpose in pagein req.
	// trans_id must keep 8 bits because of Rx reclaim and map_pkts_cb.
	if (pp_ring == hwa_pktpgr_pagein_req_ring ||
		pp_ring == hwa_pktpgr_pagemgr_req_ring) {
		pktpgr->trans_id[pp_ring] &= HWA_PP_CMD_TRANS_ID_MASK;
		req_cmd->pagein_req.trans_id = trans_id; // overwrite trans_id
		// tagged bit must be handled by caller.
	} else {
		req_cmd->u8[HWA_PP_CMD_TRANS_ID] = trans_id; // overwrite trans_id
	}

#ifdef HWA_QT_TEST
	if (g_pktpgr_req_commit_delay) {
		hwa_ring_prod_upd(req_ring, 1, FALSE);	// No update/commit WR
	} else
#endif
	{
		hwa_ring_prod_upd(req_ring, 1, TRUE);	// update/commit WR
	}

	return trans_id;

failure:
	HWA_TRACE(("%s req ring %u pp_cmd type 0x%x failure\n", HWApp,
		pp_ring, ((hwa_pp_cmd_t*)pp_cmd)->u8[HWA_PP_CMD_TRANS]));

	if (pp_ring == hwa_pktpgr_pagemgr_req_ring) {
		OSL_SYS_HALT();
	}

	return HWA_FAILURE;

}   // hwa_pktpgr_request()

/**
 * +--------------------------------------------------------------------------+
 *  Generic Packet Pager consumer loop. Each element of the Response ring is
 *  processed by invoking the handler identified by the transaction command type
 *
 *  Only process specific transaction command type. If the Response ring is in process in DPC,
 *  Don't commit the RD to break the origianl loop.
 *
 *  There are no response rings corresponding to Free pkt/rph/d11b requests.
 * +--------------------------------------------------------------------------+
 */
static bool
hwa_pktpgr_response_for_trans_cmd(hwa_dev_t *dev, hwa_pktpgr_ring_t pp_ring,
	hwa_callback_t callback, uint8 cmdtype)
{
	uint8          trans_cmd;
	hwa_pp_cmd_t  *rsp_cmd;         // pointer to command in h2s response ring
	hwa_handler_t *rsp_handler;     // response handler
	hwa_ring_t    *rsp_ring;        // hw to sw response ring
	hwa_pktpgr_t  *pktpgr;		// pktpgr local state
	uint16         depth;
	int            rd_idx;
	int            wr_idx;
	bool           commit_sw_rd;
	bool           commit_hw_rd;
	bool           rsp_ring_in_process;

	HWA_FTRACE(HWApp);
	HWA_AUDIT_DEV(dev);

	pktpgr = &dev->pktpgr;
	rsp_ring = pktpgr->rsp_ring[pp_ring];

	// commit RD index before processing to make sure HW/SW is in sync.
	hwa_ring_cons_put(rsp_ring);

	// Track whether THIS call set the in_process bit
	// This allows re-entrant calls to process responses, but only the original
	// caller will clear the bit and update ring state
	if (isset(&pktpgr->rsp_ring_in_process_bmp, pp_ring)) {
		// Ring is already being processed by another DPC
		// We can still process but won't be the owner
		rsp_ring_in_process = TRUE;
	} else {
		// We are the owner - set the bit to indicate processing
		rsp_ring_in_process = FALSE;
		setbit(&pktpgr->rsp_ring_in_process_bmp, pp_ring);
	}

	// Driver will mark the response as invalid before processing.
	// This could avoid re-entry to those processed response.
	// So if cmdtype == HWA_PP_CMD_CONS_ALL, we should update read index to inform HWA.
	// Then HWA could continue to generate pending response.
	// Only commit if we're the owner OR processing all commands
	if ((!rsp_ring_in_process) || (cmdtype == HWA_PP_CMD_CONS_ALL)) {
		commit_sw_rd = TRUE;
	} else {
		commit_sw_rd = FALSE;
	}
	commit_hw_rd = FALSE;

	hwa_ring_cons_get(rsp_ring);    // fetch response ring's WR index once

	wr_idx = HWA_RING_STATE(rsp_ring)->write;
	rd_idx = HWA_RING_STATE(rsp_ring)->read;
	depth = rsp_ring->depth;

	while (rd_idx != wr_idx) {
		rsp_cmd     = HWA_RING_ELEM(hwa_pp_cmd_t, rsp_ring, rd_idx);
		trans_cmd   = rsp_cmd->u8[HWA_PP_CMD_TRANS];
		if ((cmdtype == HWA_PP_CMD_CONS_ALL) || (trans_cmd == cmdtype)) {
			if (!BCM_TBIT(trans_cmd, HWA_PP_CMD_INVALID)) {
				rsp_handler = &dev->handlers[callback + trans_cmd];

				// Mark this response as invalid to avoid processing again.
				rsp_cmd->u8[HWA_PP_CMD_TRANS] |= BCM_SBIT(HWA_PP_CMD_INVALID);

				(*rsp_handler->callback)(rsp_handler->context, dev, rsp_cmd);
			}
		} else {
			// Don't commit the SW RD if there is unprocessed response.
			commit_sw_rd = FALSE;
		}

		// Next.
		rd_idx = (rd_idx + 1) % depth;

		if (commit_sw_rd) {
			// Commit pending SW read
			hwa_ring_cons_done(rsp_ring, rd_idx);
			commit_hw_rd = TRUE;
		}
	}

	if (commit_hw_rd) {
		// Commit HW RD index
		hwa_ring_cons_put(rsp_ring);
	}

	// Only the owner(who set the bit) should clear it
	if (!rsp_ring_in_process) {
		clrbit(&pktpgr->rsp_ring_in_process_bmp, pp_ring);
		return !hwa_ring_is_empty(rsp_ring);
	}

	// Re-entrant call - don't modify the bit
	return FALSE;

}    // hwa_pktpgr_response_for_trans_cmd()

uint8 // HWApp: Get trans_id from specific pktpgr ring
hwa_pktpgr_get_trans_id(hwa_dev_t *dev, hwa_pktpgr_ring_t pp_ring)
{
	hwa_pktpgr_t *pktpgr;

	HWA_FTRACE(HWApp);
	HWA_ASSERT(dev != (struct hwa_dev *)NULL);
	HWA_ASSERT(pp_ring < hwa_pktpgr_req_ring_max);

	pktpgr = &dev->pktpgr;

	HWA_INFO(("%s, trans_id %d\n", __FUNCTION__, pktpgr->trans_id[pp_ring]));

	return pktpgr->trans_id[pp_ring];
}   // hwa_pktpgr_get_trans_id()

void // HWApp: Update trans_id to specific pktpgr ring
hwa_pktpgr_update_trans_id(hwa_dev_t *dev, hwa_pktpgr_ring_t pp_ring, uint8 trans_id)
{
	hwa_pktpgr_t *pktpgr;

	HWA_FTRACE(HWApp);
	HWA_ASSERT(dev != (struct hwa_dev *)NULL);
	HWA_ASSERT(pp_ring < hwa_pktpgr_req_ring_max);

	pktpgr = &dev->pktpgr;
	pktpgr->trans_id[pp_ring] = trans_id;

	HWA_INFO(("%s, trans_id %d\n", __FUNCTION__, pktpgr->trans_id[pp_ring]));
}

void // HWApp: Update wr_index to specific pktpgr ring
hwa_pktpgr_update_ring_wr_index(hwa_dev_t *dev, hwa_pktpgr_ring_t pp_ring, uint16 wr_index)
{
	hwa_pktpgr_t *pktpgr;
	hwa_ring_t   *req_ring;

	HWA_INFO(("%s, wr_index <%d>\n", __FUNCTION__, wr_index));

	HWA_ASSERT(dev != (struct hwa_dev *)NULL);
	HWA_ASSERT(pp_ring < hwa_pktpgr_req_ring_max);

	pktpgr = &dev->pktpgr;
	req_ring = pktpgr->req_ring[pp_ring];

	hwa_ring_prod_replace(req_ring, wr_index, TRUE);
}

// Wait for number of "countes" empty slots is available for specific pktpgr request ring
bool
hwa_pktpgr_req_ring_wait_for_avail(hwa_dev_t *dev, hwa_pktpgr_ring_t pp_ring,
	uint32 counts, bool wait)
{
	hwa_pktpgr_t *pktpgr;
	hwa_ring_t   *req_ring;
	uint32 loop_count;
	int avail;

	HWA_ASSERT(dev != (struct hwa_dev *)NULL);
	HWA_ASSERT(pp_ring < hwa_pktpgr_req_ring_max);

	pktpgr = &dev->pktpgr;
	req_ring = pktpgr->req_ring[pp_ring];
	HWA_ASSERT(counts < req_ring->depth);
	loop_count = HWA_FSM_IDLE_POLLLOOP;

	// Flushes WR index to HWA
	hwa_ring_prod_put(req_ring);
	// Update HW RD index from HWA
	hwa_ring_prod_get(req_ring);
	// Available empty slots
	avail = hwa_ring_prod_avail(req_ring);

	HWA_INFO(("Does \"%s\" ring have %d empty slots?", req_ring->name, counts));

	// Enough empty slots.
	if (avail >= counts) {
		HWA_INFO((" [Y..%d]\n", avail));
		return TRUE;
	}

	// No,
	if (!wait) {
		HWA_INFO((" [N..%d]\n", avail));
		return FALSE;
	}

	// No but wait until requested pp ring can have number of counts available
	HWA_INFO(("  Wait...\n"));
	while (avail < counts) {
		HWA_TRACE(("%s HWA consuming pp ring<%d>\n", __FUNCTION__, pp_ring));
		OSL_DELAY(1);
		if (--loop_count == 0) {
			HWA_ERROR(("%s Cannot consume pp ring<%d> for avail counts<%d>\n",
				__FUNCTION__, pp_ring, counts));
			break;
		}
		// Update HW RD
		hwa_ring_prod_get(req_ring);
		avail = hwa_ring_prod_avail(req_ring);
	}

	HWA_INFO(("  [%s] I have %d empty slots\n", loop_count ? "Y" : "N", avail));

	return (loop_count != 0);
}

// Check if number of "counts" empty slots is available for specific pktpgr response ring
bool
hwa_pktpgr_rsp_ring_avail_for_reqcnt(hwa_dev_t *dev, hwa_pktpgr_ring_t pp_ring,
	uint32 counts)
{
	hwa_pktpgr_t *pktpgr;
	hwa_ring_t   *rsp_ring;
	int avail;

	HWA_ASSERT(dev != (struct hwa_dev *)NULL);
	HWA_ASSERT(pp_ring < hwa_pktpgr_rsp_ring_max);

	pktpgr = &dev->pktpgr;
	rsp_ring = pktpgr->rsp_ring[pp_ring];

	// fetch response ring's WR index once
	hwa_ring_cons_get(rsp_ring);

	// Available empty slots for HWA
	avail = hwa_ring_prod_avail(rsp_ring);

	HWA_INFO(("Does \"%s\" ring have %d empty slots?", rsp_ring->name, counts));

	// Check empty slots.
	if (avail >= counts) {
		HWA_INFO((" [Y..%d]\n", avail));
		return TRUE;
	} else {
		HWA_INFO((" [N..%d]\n", avail));
		return FALSE;
	}
}

#if defined(HWA_PRX_BUILD)
static void
BCMPAGEABLEFN(hwa_pktpgr_rx_d11b_dump)(hwa_dev_t *dev)
{
	int core;
	hwa_pktpgr_t *pktpgr;
	hwa_rx_regs_t *rx_regs;
	hwa_rxfill_t *rxfill;

	// Setup locals
	rxfill = &dev->rxfill;
	pktpgr = &dev->pktpgr;

	FOREACH_ACTIVE_HWA_RX_CORE(dev, core) {
		hwa_ring_t *ring;
		uint32 u32;
		uint32 wr0, rd0, ready0;
		uint32 wr1, rd1, ready1;
		uint32 wr0_dir, wr1_dir;

		rx_regs = dev->rx_regs[core];

		if (core == 0) {
			HWA_PRINT("+ rxpkt: tot req pending<%d,hwm:%d> "
				"tot in_transit<%d,hwm:%d>\n",
				pktpgr->pgi_rxpkt_tot.req,
				pktpgr->pgi_rxpkt_tot.req_hwm,
				pktpgr->pgi_rxpkt_tot.in_transit,
				pktpgr->pgi_rxpkt_tot.in_transit_hwm);
		}

		// D11B0
		ring = &rxfill->rxfifo_ring[core];
		u32 = HWA_RD_REG_ADDR(HWA1b, &rx_regs->d11bdest_ring_wrindex);
		wr0 = BCM_GBF(u32, HWA_RX_D11BDEST_RING_WRINDEX_WR_INDEX);
		u32 = HWA_RD_REG_ADDR(HWA1b, &rx_regs->d11bdest_ring_rdindex);
		rd0 = BCM_GBF(u32, HWA_RX_D11BDEST_RING_RDINDEX_RD22_INDEX);
		ready0 = NTXPACTIVE(rd0, wr0, ring->depth);
		u32 = HWA_RD_REG_ADDR(HWA1b, &rx_regs->d11bdest_ring_wrindex_dir);
		wr0_dir = BCM_GBF(u32, HWA_RX_D11BDEST_RING_WRINDEX_DIR_WR_INDEX_DIRECT);

		// D11B1
		// In PairRxLfrag mode, since there is no pagein_rdy in
		// the pagein_response, HW put the pagein_rdy in this
		// occupied_after_mac for debug purposes.
		// SW should get the pagein_rdy by calculating write_index
		//and read_index of d11b/d11b1 rings.
		ring = &rxfill->rxfifo_ring1[core];
		u32  = HWA_RD_REG_ADDR(HWA1b, &rx_regs->d11b1_ring_wrindex);
		wr1 = BCM_GBF(u32, HWA_RX_D11B1_RING_WRINDEX_WR_INDEX);
		u32  = HWA_RD_REG_ADDR(HWA1b, &rx_regs->d11b1_ring_rdindex);
		rd1 = BCM_GBF(u32, HWA_RX_D11B1_RING_RDINDEX_RD22_INDEX);
		ready1 = NTXPACTIVE(rd1, wr1, ring->depth);
		u32 = HWA_RD_REG_ADDR(HWA1b, &rx_regs->d11b1dest_ring_wrindex_dir);
		wr1_dir = BCM_GBF(u32, HWA_RX_D11B1DEST_RING_WRINDEX_DIR_WR_INDEX_DIRECT);
		HWA_PRINT("\trx[%d]: ready<%u/%u> "
			"indices<b0 wdir:%u,w:%u,r:%u / b1 wdir:%u,w:%u,r:%u,wp:%u> "
			"req pending<%d,hwm:%d> in_transit<%d,hwm:%d>\n",
			core, ready0, ready1, wr0_dir, wr0, rd0, wr1_dir, wr1, rd1,
			HWA_RING_STATE(ring)->write,
			PGI_RXPKT_REQ(pktpgr, core),
			PGI_RXPKT_REQ_HWM(pktpgr, core),
			PGI_RXPKT_IN_TRANSIT(pktpgr, core),
			PGI_RXPKT_IN_TRANSIT_HWM(pktpgr, core));
	}
}

static void
hwa_pktpgr_req_rx_stuck_fixup(hwa_dev_t *dev, hwa_pktpgr_ring_t pp_ring)
{
	uint8 trans;
	uint16 idx;
	uint16 fetch_cnt;
	int rd_idx;
	int wr_idx;
	hwa_ring_t *req_ring;
	hwa_pp_cmd_t *req_cmd;
	hwa_pktpgr_t *pktpgr;
#ifdef HWA_PKTPGR_DISPATCH_MODE
	hwa_ring_t *rsp_ring;
#endif
	bool rx_stuck;

	HWA_ASSERT(dev != (struct hwa_dev *)NULL);
	if (!HWAREV_IS(dev->corerev, 135)) {
		return;
	}

	HWA_ASSERT(pp_ring < hwa_pktpgr_rsp_ring_max);

	if ((pp_ring != hwa_pktpgr_pagein_rsp_ring) &&
#ifdef HWA_PKTPGR_DISPATCH_MODE
		(pp_ring != hwa_pktpgr_pagerxp_rsp_ring) &&
		(pp_ring != hwa_pktpgr_pagetxs_rsp_ring) &&
#endif
		TRUE) {
		return;
	}

	// Setup locals
	pktpgr = &dev->pktpgr;
	req_ring = pktpgr->req_ring[hwa_pktpgr_pagein_req_ring];
#ifdef HWA_PKTPGR_DISPATCH_MODE
	// In dispatch mode, HWA will fetch 4 requests at a time.
	// Need to check 4 request if there is pagein rx in it.
	fetch_cnt = 4;
#else
	fetch_cnt = 1;
#endif
	rx_stuck = FALSE;

	// Sync read index and check empty
	if (hwa_ring_is_cons_all(req_ring))
		return;

	// Does HWA stuck at pagein rx req?
	// Fetch current req cmd
	rd_idx = HWA_RING_STATE(req_ring)->read;
	wr_idx = HWA_RING_STATE(req_ring)->write;
	for (idx = 0; idx < fetch_cnt; idx++) {
		req_cmd = HWA_RING_ELEM(hwa_pp_cmd_t, req_ring, rd_idx);
		trans = req_cmd->u8[HWA_PP_CMD_TRANS] & HWA_PP_CMD_TRANS_MASK;
		if (HWA_PP_PAGEIN_IS_RX_CMD(trans)) {
			rx_stuck = TRUE;
			break;
		}

		rd_idx = MODINC_POW2(rd_idx, req_ring->depth);
		if (rd_idx == wr_idx) {
			break;
		}
	}

	if (rx_stuck) {
		uint32 u32, core;
		uint32 wr_idx_dir, rd22_idx;
		uint32 pagein_fsm;
		uint16 avail_rph;
		bool release_rsv_rph;
		hwa_rx_regs_t *rx_regs;

#ifdef HWA_PKTPGR_DISPATCH_MODE
		// Process the RXP rsponse to release more RPH if the ring is not empty.
		rsp_ring = pktpgr->rsp_ring[hwa_pktpgr_pagerxp_rsp_ring];
		hwa_ring_cons_get(rsp_ring);
		if (hwa_ring_cons_avail(rsp_ring)) {
			// Consume all PGI RXP resp ring.
			(void)hwa_pktpgr_response(dev, hwa_pktpgr_pagerxp_rsp_ring,
				HWA_PKTPGR_PAGEIN_CALLBACK);
			hwa_wl_flush_all(dev);
			// Flush all SW Rx packets
			hwa_wl_reclaim_rx_packets(dev);
			// Flush all rxcpl workitmes from pciedev to host
			hwa_rxpath_flush_rxcomplete(dev);
		}
#endif /* HWA_PKTPGR_DISPATCH_MODE */

		// Disable RxPost fetching in RxFill module on all Rx cores
		FOREACH_ACTIVE_HWA_RX_CORE(dev, core) {
			rx_regs = dev->rx_regs[core];
			u32 = BCM_SBIT(HWA_RX_RECYCLE_CFG_RECYCLE_FILL_CORE_DIS);
			HWA_UPD_REG_ADDR(HWA1x, &rx_regs->recycle_cfg, u32,
				HWA_RX_RECYCLE_CFG_RECYCLE_FILL_CORE_DIS);
		}

		// Current Req is at Page In a PairRxLfrag for RxProcess.
		// It could be any RX core.
		// Check the state of each RX core to unblock the stuck.
		FOREACH_ACTIVE_HWA_RX_CORE(dev, core) {
			rx_regs = dev->rx_regs[core];
			release_rsv_rph = FALSE;

			// Read State of the pagein fsm.
			u32 = HWA_RD_REG_ADDR(HWA1b, &rx_regs->pagein_status);
			pagein_fsm = BCM_GBIT(u32, HWA_RX_PAGEIN_STATUS_STATE);
			// 0x2a(waiting d11b available)
			if (pagein_fsm == 0x2a) {
				// Read D11B ring RD, WR index
				u32 = HWA_RD_REG_ADDR(HWA1b, &rx_regs->d11bdest_ring_rdindex);
				rd22_idx = BCM_GBF(u32, HWA_RX_D11BDEST_RING_RDINDEX_RD22_INDEX);
				u32 = HWA_RD_REG_ADDR(HWA1b, &rx_regs->d11bdest_ring_wrindex_dir);
				wr_idx_dir = BCM_GBF(u32,
					HWA_RX_D11BDEST_RING_WRINDEX_DIR_WR_INDEX_DIRECT);
				// D11B/D0DEST ring is empty
				if (wr_idx_dir == rd22_idx) {
					// Check if HWA has reserved RPH resources
					avail_rph = hwa_rxpost_localfifo_avail_rph(dev);
					if (avail_rph) {
						release_rsv_rph = TRUE;
					} else {
						HWA_PRINT("HWA[%d] %s, run out of reserved RPH "
							"for core[%d] to unblock stuck\n",
							dev->unit, __FUNCTION__, core);
					}
				}
			}

			if (release_rsv_rph) {
				// Enable fill on this Rx core
				HWA_UPD_REG_ADDR(HWA1x, &rx_regs->recycle_cfg, 0,
					HWA_RX_RECYCLE_CFG_RECYCLE_FILL_CORE_DIS);

				hwa_pktpgr_rx_d11b_dump(dev);

				// Release one reserved RPH to unblock it
				// from Rx0/RPH_RESERVE_CFG/reserve_count
				HWA_WR_REG_ADDR(HWA1b, &dev->regs->rx.rph_reserve_cfg,
					(avail_rph - 1));
				OSL_DELAY(30);

				// Restore original reserved RPH setting
				HWA_WR_REG_ADDR(HWA1b, &dev->regs->rx.rph_reserve_cfg,
					HWA_RPH_RESERVE_COUNT(dev->corerev));
				HWA_PRINT("HWA[%d] %s, release one reserved RPH to core[%d] "
					"avail_rph %d\n", dev->unit, __FUNCTION__,
					core, avail_rph);

				hwa_pktpgr_rx_d11b_dump(dev);

				// Set pgi_rx_stuck to avoid stuck again after release.
				pktpgr->pgi_rx_stuck = TRUE;

				// Disable fill on this Rx core
				u32 = BCM_SBIT(HWA_RX_RECYCLE_CFG_RECYCLE_FILL_CORE_DIS);
				HWA_UPD_REG_ADDR(HWA1x, &rx_regs->recycle_cfg, u32,
					HWA_RX_RECYCLE_CFG_RECYCLE_FILL_CORE_DIS);
			}
		}

		// Enable RxPost fetching in RxFill module on all Rx cores
		FOREACH_ACTIVE_HWA_RX_CORE(dev, core) {
			rx_regs = dev->rx_regs[core];
			HWA_UPD_REG_ADDR(HWA1x, &rx_regs->recycle_cfg, 0,
				HWA_RX_RECYCLE_CFG_RECYCLE_FILL_CORE_DIS);
		}
	}
}
#endif /* HWA_PRX_BUILD */

#if defined(HWA_PKTPGR_DISPATCH_MODE) && !defined(HWA_TXPOST_DISABLE_FRC_AUDIT)
static void
hwa_pktpgr_txstatus_stuck_fixup(struct hwa_dev *dev)
{
	hwa_txpost_t *txpost;

	HWA_FTRACE(HWApp);
	HWA_AUDIT_DEV(dev);

	// Setup locals
	txpost = &dev->txpost;

	// HW needs at least 8 slots for the packet chain break if audit fails happens.
	if (txpost->wi_count_tot &&
		!hwa_pktpgr_rsp_ring_avail_for_reqcnt(dev, hwa_pktpgr_pagein_rsp_ring,
		HWA_TXPOST_MAX_PKTCHAIN_NUM)) {
		(void)hwa_pktpgr_response_for_trans_cmd(dev, hwa_pktpgr_pagein_rsp_ring,
			HWA_PKTPGR_PAGEIN_CALLBACK, HWA_PP_CMD_CONS_ALL);
	}
}
#endif /* HWA_PKTPGR_DISPATCH_MODE && !HWA_TXPOST_DISABLE_FRC_AUDIT */

// Wait for specific request have responsed.
static void
hwa_pktpgr_req_wait_to_finish(hwa_dev_t *dev, int16 *req_cnt_p,
	hwa_pktpgr_ring_t pp_ring, const char *who, hwa_callback_t callback, uint8 cmdtype)
{
	hwa_pktpgr_t *pktpgr;
	int16 req_cnt, req_cnt_orig;
	uint32 loop = HWA_FSM_IDLE_POLLLOOP;
	HWA_PRX_EXPR(uint32 stuck_check_threshold);

	HWA_FTRACE(HWApp);
	HWA_ASSERT(dev);

	pktpgr = &dev->pktpgr;
	BCM_REFERENCE(pktpgr);

	// Polling until all request are processed.
	req_cnt_orig = req_cnt = *req_cnt_p;
	BCM_REFERENCE(req_cnt_orig);

	// Set stuck check threshold to 10ms (~10000 loops).
	// For rev 135, periodic checks every 10ms enable early stuck
	// detection and recovery, much earlier than the old 500ms threshold.
	HWA_PRX_EXPR(stuck_check_threshold = MIN(10000, HWA_FSM_IDLE_POLLLOOP / 100));

	do {
		// NOTE: here we may process mixed tran type
		// Only process specific cmdtype

		(void)hwa_pktpgr_response_for_trans_cmd(dev, pp_ring, callback, cmdtype);

		// Wait a moment if no progress.
		if (req_cnt == *req_cnt_p) {
			OSL_DELAY(1);
			loop--;

			// There is one corner case that polling will fail
			// when the pagein_rsp_ring is full.
			// Assume WR index is 0x160 and RD index is 0x161.
			// The pagein response in RD 0x161 is txpost response.
			// If driver only process txstatus in pagein_rsp_ring,
			// the txpost response will be skipped.
			// Then polling this ring may be fail due to
			// the RD index will not be advanced.
			// So if there is no enough space for txs page in req.
			// Driver should use HWA_PP_CMD_CONS_ALL to process all page in resp.
			if ((cmdtype != HWA_PP_CMD_CONS_ALL) &&
				!hwa_pktpgr_rsp_ring_avail_for_reqcnt(dev, pp_ring, req_cnt)) {
				cmdtype = HWA_PP_CMD_CONS_ALL;
			}

#if defined(HWA_PKTPGR_DISPATCH_MODE) && !defined(HWA_TXPOST_DISABLE_FRC_AUDIT)
			// HW willl break one transaction into multiple packet chains
			// when audit fail. If there is not enough space to process
			// the current txpost pagein request. It will not process
			// the next pagein request until current request are processed.
			if (pp_ring == hwa_pktpgr_pagetxs_rsp_ring) {
				hwa_pktpgr_txstatus_stuck_fixup(dev);
			}
#endif /* HWA_PKTPGR_DISPATCH_MODE && !HWA_TXPOST_DISABLE_FRC_AUDIT */

#if defined(HWA_PRX_BUILD)
			if (g_prx_en) {
				// Periodically check for RX stuck condition and apply
				// fixup. Check every stuck_check_threshold (10ms).
				if (HWAREV_IS(dev->corerev, 135) &&
					((loop % stuck_check_threshold) == 0)) {
#ifdef HWA_PKTPGR_DISPATCH_MODE
					// In dispatch mode, if pgi_rx_stuck flag is set,
					// first poll RXP responses to free up RPH resources
					// before calling fixup. This helps ongoing recovery.
					if (pktpgr->pgi_rx_stuck &&
						((pp_ring == hwa_pktpgr_pagerxp_rsp_ring) ||
						(pp_ring == hwa_pktpgr_pagetxs_rsp_ring))) {
						(void)hwa_pktpgr_response(dev,
							hwa_pktpgr_pagerxp_rsp_ring,
							HWA_PKTPGR_PAGEIN_CALLBACK);
					}
#endif /* HWA_PKTPGR_DISPATCH_MODE */

					// Check for RX stuck condition and apply fixup.
					// This may set pgi_rx_stuck flag for next iteration.
					hwa_pktpgr_req_rx_stuck_fixup(dev, pp_ring);
				}
			}
#endif /* HWA_PRX_BUILD */
		} else {
			loop = HWA_FSM_IDLE_POLLLOOP;
		}
		req_cnt = *req_cnt_p;
	} while (*req_cnt_p > 0 && loop);

	if (loop == 0) {
		HWA_PRINT("  HWA[%d] %s polling \"%s\" ring, pending<%d/%d>, try<%d>. Timeout\n",
			dev->unit, who, pktpgr->rsp_ring[pp_ring]->name, req_cnt_orig, *req_cnt_p,
			HWA_FSM_IDLE_POLLLOOP);

#if defined(HWA_PRX_BUILD)
		if (g_prx_en) {
			// If pgi_rx_stuck is set, give one last attempt to
			// process responses before asserting.
			if (HWAREV_IS(dev->corerev, 135) && pktpgr->pgi_rx_stuck) {
				// Process the available responses
				(void)hwa_pktpgr_response_for_trans_cmd(dev, pp_ring, callback,
					HWA_PP_CMD_CONS_ALL);

				// If request is resolved, return without asserting
				if (*req_cnt_p == 0) {
					HWA_PRINT("  HWA[%d] %s: requests resolved after "
						"extended wait. pending<%d/%d>\n",
						dev->unit, who, req_cnt_orig, *req_cnt_p);
					return;
				}
			}
		}
#endif /* HWA_PRX_BUILD */
		// Still stuck after final attempt, dump and halt
		hwa_pktpgr_dump_and_halt(pktpgr, pp_ring, FALSE, TRUE);
	} else {
		HWA_INFO(("  HWA[%d] %s polling \"%s\" ring, pending<%d/%d>, try<%d>. Done\n",
			dev->unit, who, pktpgr->rsp_ring[pp_ring]->name, req_cnt_orig, *req_cnt_p,
			(HWA_FSM_IDLE_POLLLOOP - loop)));
	}
}

// Wait for specific request to be processed
static void
hwa_pktpgr_req_ring_wait_empty(hwa_dev_t *dev, hwa_pktpgr_ring_t pp_ring)
{
	hwa_pktpgr_t *pktpgr;
	hwa_ring_t   *req_ring;
	uint32 loop_count;

	HWA_FTRACE(HWApp);
	HWA_ASSERT(dev);

	// Setup locals
	pktpgr = &dev->pktpgr;
	req_ring = pktpgr->req_ring[pp_ring];
	loop_count = HWA_FSM_IDLE_POLLLOOP;

	// Update HW RD
	hwa_ring_prod_get(req_ring);

	while (!hwa_ring_is_empty(req_ring)) {
		HWA_TRACE(("%s HWA consuming pp ring<%d>\n", __FUNCTION__, pp_ring));
		OSL_DELAY(1);
		if (--loop_count == 0) {
			HWA_ERROR(("%s Cannot consume pp ring<%d> to empty\n",
				__FUNCTION__, pp_ring));
			break;
		}
		// Update HW RD
		hwa_ring_prod_get(req_ring);
	}
}

// Invalid request
void
hwa_pktpgr_req_ring_invalid_req(hwa_dev_t *dev, hwa_pktpgr_ring_t pp_ring,
	uint8 cmdtype, const char *cmdstr)
{
	uint8 trans, invalid;
	uint16 depth;
	int wr_idx, rd_idx;
	hwa_ring_t *req_ring;
	hwa_pp_cmd_t *req_cmd;
	hwa_pktpgr_t *pktpgr;

	HWA_FTRACE(HWApp);
	HWA_ASSERT(dev != (struct hwa_dev *)NULL);
	HWA_ASSERT(pp_ring < hwa_pktpgr_req_ring_max);

#ifdef HWA_FATAL_REINIT_BUILD
	/* During fatal recovery the pagein req ring has already been
	 * force-stopped by hwa_pktpgr_fatal_error(), so HW cannot act on any
	 * of these entries in the meantime; the ring is then reprogrammed
	 * from scratch by hwa_pktpgr_hw_config() later in the reclaim
	 * sequence, so marking stale entries invalid here is pointless --
	 * that ring memory is discarded either way.  The RX accounting these
	 * entries would otherwise trigger is skipped for the same reason it
	 * would be wrong to run: a response for one of these entries may
	 * already have been processed normally by
	 * hwa_pktpgr_pagein_rxprocess() (see HWA_PKTPGR_DISPATCH_MODE
	 * batching), and the aggregate counters get bulk-reset once the whole
	 * reclaim completes anyway (see hwa_pktpgr_deinit()).
	 */
	if (dev->fatal_reinit && (pp_ring == hwa_pktpgr_pagein_req_ring)) {
		return;
	}
#endif /* HWA_FATAL_REINIT_BUILD */

	// Setup locals
	pktpgr = &dev->pktpgr;
	req_ring = pktpgr->req_ring[pp_ring];

	// Is empty? hwa_ring_is_cons_all will sync read.
	if (hwa_ring_is_cons_all(req_ring))
		return;

	// Stop req ring
	hwa_pktpgr_req_ring_stop(dev, req_ring->name, pp_ring, FALSE);

	// sync read again.
	hwa_ring_prod_get(req_ring);

	wr_idx = HWA_RING_STATE(req_ring)->write;
	rd_idx = HWA_RING_STATE(req_ring)->read;
	depth = req_ring->depth;

	HWA_INFO(("Cancel \"%s\" req in \"%s\" ring.\n", cmdstr, req_ring->name));

	while (rd_idx != wr_idx) {
		// Fetch req cmd
		req_cmd = HWA_RING_ELEM(hwa_pp_cmd_t, req_ring, rd_idx);
		trans   = req_cmd->u8[HWA_PP_CMD_TRANS] & HWA_PP_CMD_TRANS_MASK;
		invalid = req_cmd->u8[HWA_PP_CMD_TRANS] & HWA_PP_CMD_INVALID_MASK;

		if ((trans == cmdtype) && (invalid == 0)) {
			req_cmd->u8[HWA_PP_CMD_TRANS] |= BCM_SBIT(HWA_PP_CMD_INVALID);
			HWA_INFO(("  Invalid + @ rd_idx<%d>\n", rd_idx));

			// Reduce one req.
			if (HWA_PP_PAGEIN_IS_RX_CMD(cmdtype)) {
				hwa_pp_pagein_req_rxprocess_t *req;
#ifdef HWA_MLO_BUILD
				uint32 core = 0;
#if defined(HWA_PRX_BUILD)
				if (g_prx_en) {
				if (cmdtype >= HWA_PP_PAGEIN_MAP_PAIRRXP_CMD) {
					core = (cmdtype - HWA_PP_PAGEIN_MAP_PAIRRXP_CMD) + 1;
				}
				} else
#endif /* HWA_PRX_BUILD */
				{
				if (cmdtype >= HWA_PP_PAGEIN_MAP_RXP_CMD) {
					core = (cmdtype - HWA_PP_PAGEIN_MAP_RXP_CMD) + 1;
					if (core >= HWA_RX_CORES_MAX) {
						HWA_ERROR(("%s Invalid pagein RxP cmd %d\n",
							HWApp, cmdtype));
						OSL_SYS_HALT();
						return;
					}
				}
				}
#endif /* HWA_MLO_BUILD */

				req = (hwa_pp_pagein_req_rxprocess_t *)req_cmd;

				HWA_COUNT_DEC(pktpgr->pgi_rxpkt_tot.req, 1);
				HWA_COUNT_DEC(pktpgr->pgi_rxpkt_tot.in_transit, req->pkt_count);
				HWA_MLO_EXPR({
					HWA_COUNT_DEC(pktpgr->pgi_rxpkt[core].req, 1);
					HWA_COUNT_DEC(pktpgr->pgi_rxpkt[core].in_transit,
						req->pkt_count);
				});

				wlc_spp_sched_ctr_decr(dev->wlc, SPP_SCHED_SRC_RXP,
					SPP_CTR_INFLIGHT, req->pkt_count);
			}
		}

		// Next.
		rd_idx = (rd_idx + 1) % depth;
	}

	hwa_pktpgr_req_ring_start(dev, req_ring->name, pp_ring);
}

static bool
hwa_pktpgr_req_ring_is_stop(hwa_dev_t *dev, hwa_pktpgr_ring_t pp_ring)
{
	hwa_pktpgr_t *pktpgr;

	HWA_FTRACE(HWApp);
	HWA_ASSERT(dev != (struct hwa_dev *)NULL);
	HWA_ASSERT(pp_ring < hwa_pktpgr_req_ring_max);

	// Audit pre-conditions
	HWA_AUDIT_DEV(dev);

	// Setup locals
	pktpgr = &dev->pktpgr;

	return isset(&pktpgr->req_ring_stop_bmp, pp_ring);
}

void
hwa_pktpgr_req_ring_stop(hwa_dev_t *dev, const char *who, hwa_pktpgr_ring_t pp_ring,
	bool force)
{
	hwa_pktpgr_t *pktpgr;
	hwa_pp_ring_t *req_ring_reg;
	uint32 u32, state, loop_count;

	HWA_FTRACE(HWApp);
	HWA_ASSERT(dev != (struct hwa_dev *)NULL);
	HWA_ASSERT(pp_ring < hwa_pktpgr_req_ring_max);

	// Audit pre-conditions
	HWA_AUDIT_DEV(dev);

	// Setup locals
	pktpgr = &dev->pktpgr;
	req_ring_reg = pktpgr->req_ring_reg[pp_ring];

	if (isset(&pktpgr->req_ring_stop_bmp, pp_ring)) {
		HWA_TRACE(("%s: \"%s\" ring is stopped\n", __FUNCTION__, who));
		return;
	}

	// Stop req ring; optionally force-stop for stuck/fatal cases
	u32 = HWA_RD_REG_ADDR(HWApp, &req_ring_reg->cfg);
	u32 |= BCM_SBIT(HWA_PAGER_PP_REQ_RING_CFG_STOP);
	HWA_WR_REG_ADDR(HWApp, &req_ring_reg->cfg, u32);

	if (force) {
		/* HW designer recommended sequence for force-stopping a stuck ring:
		 *  1. Set STOP bit and write register.  (done above, shared with normal path)
		 *  2. Wait 500 us, then set FORCESTOP bit and write register.
		 *  3. Fall through to the existing FSM polling loop below.
		 */
		OSL_DELAY(500);
		u32 |= BCM_SBIT(HWA_PAGER_PP_REQ_RING_CFG_FORCESTOP);
		HWA_WR_REG_ADDR(HWApp, &req_ring_reg->cfg, u32);
	}

	loop_count = HWA_FSM_IDLE_POLLLOOP;
	do {
		if (loop_count < HWA_FSM_IDLE_POLLLOOP) {
			OSL_DELAY(1);
		}

		loop_count--;

#if defined(HWA_PKTPGR_DISPATCH_MODE) && !defined(HWA_TXPOST_DISABLE_FRC_AUDIT)
		// HW willl break one transaction into multiple packet chains when audit fail.
		// If there is not enough space to process the current txpost pagein request.
		// It will not process the next pagein request until current request are processed.
		if (pp_ring == hwa_pktpgr_pagein_req_ring) {
			hwa_pktpgr_txstatus_stuck_fixup(dev);
		}
#endif /* HWA_PKTPGR_DISPATCH_MODE && !HWA_TXPOST_DISABLE_FRC_AUDIT */

#if defined(HWA_PRX_BUILD)
		if (g_prx_en) {
			uint16 rph_reserve = HWA_RPH_RESERVE_COUNT(dev->corerev);
			/* coverity[dead_error_line] : rph_reserve != 0 is valid for 6726 chip */
			if (((loop_count == (HWA_FSM_IDLE_POLLLOOP/2)) ||
				(rph_reserve != 0 && loop_count < rph_reserve)) &&
				(pp_ring == hwa_pktpgr_pagein_req_ring)) {
				hwa_pktpgr_req_rx_stuck_fixup(dev, pp_ring);
			}
		}
#endif
		u32 = HWA_RD_REG_ADDR(HWApp, &req_ring_reg->debug);
		state = BCM_GBF(u32, HWA_PAGER_PP_REQ_RING_DEBUG_FSM);
		HWA_TRACE(("%s: Polling %s DEBUG::STATE <%d>\n", __FUNCTION__, who, state));
	} while (state != 0 && loop_count);

	if (loop_count == 0) {
		HWA_WARN(("%s: %s is not idle <%d>\n", __FUNCTION__, who, state));
		hwa_pktpgr_dump_and_halt(pktpgr, pp_ring, TRUE, FALSE);
	} else {
		HWA_INFO(("%s: Stop \"%s\" ring at loop_count %d\n", __FUNCTION__, who,
			(HWA_FSM_IDLE_POLLLOOP - loop_count)));
		// Set stop bit
		setbit(&pktpgr->req_ring_stop_bmp, pp_ring);
	}
}

void
hwa_pktpgr_req_ring_start(hwa_dev_t *dev, const char *who, hwa_pktpgr_ring_t pp_ring)
{
	hwa_pktpgr_t *pktpgr;
	hwa_pp_ring_t *req_ring_reg;
	uint32 u32;

	HWA_FTRACE(HWApp);
	HWA_ASSERT(dev != (struct hwa_dev *)NULL);
	HWA_ASSERT(pp_ring < hwa_pktpgr_req_ring_max);

	// Audit pre-conditions
	HWA_AUDIT_DEV(dev);

	// Setup locals
	pktpgr = &dev->pktpgr;
	req_ring_reg = pktpgr->req_ring_reg[pp_ring];

#ifdef HWA_FATAL_REINIT_BUILD
	/* During a fatal-error reinit the rings must remain stopped until
	 * hwa_pktpgr_host_pool_config() completes and the caller explicitly clears
	 * req_ring_stop_bmp alongside fatal_reinit.  Return without touching HW
	 * registers or the SW bitmap so that any poller sees the stopped state
	 * and skips the ring, preventing a second stuck-ring spiral.
	 */
	if (dev->fatal_reinit) {
		HWA_TRACE(("%s: \"%s\" fatal_reinit set, skip ring start\n",
			__FUNCTION__, who));
		return;
	}
#endif /* HWA_FATAL_REINIT_BUILD */

	// Clear stop and forcestop bits
	u32 = HWA_RD_REG_ADDR(HWApp, &req_ring_reg->cfg);
	u32 = BCM_CBIT(u32, HWA_PAGER_PP_REQ_RING_CFG_STOP);
	u32 = BCM_CBIT(u32, HWA_PAGER_PP_REQ_RING_CFG_FORCESTOP);
	HWA_WR_REG_ADDR(HWApp, &req_ring_reg->cfg, u32);
	HWA_INFO(("%s: Start \"%s\" ring\n", __FUNCTION__, who));

	// Clear stop bit
	clrbit(&pktpgr->req_ring_stop_bmp, pp_ring);
}

// Maxinum amsdu_aggsf supported on Packet-Pager.
uint8
hwa_pktpgr_max_aggsf(struct hwa_dev *dev)
{
#ifdef HWA_PP_PKT_320B
	uint8 aggsf = 8;
#else
	uint8 aggsf = 4;
#endif

	// Maxinum amsdu_aggsf supported on Packet-Pager.
	// 1. Slab on or flexible_txlfrag off
	//     a. Lfrag size 256: 4
	//     b. Lfrag size 320: 8
	// 2. Slab off and flexible_txlfrag on
	//     a. Lfrag size 256: 12
	//     b. Lfrag size 320: 16(HWA2.4) or 8(HWA2.3)
	// 3. Slab on and flexible_txlfrag on
	//     a. Lfrag size 256: 12
	//     b. Lfrag size 320: 16(HWA2.5)

	if (HWA_PP_FLEXIBLE_TXLFRAG()) {
#ifdef HWA_PP_PKT_320B
		aggsf = 16;
#else
		aggsf = 12;
#endif
	}

	return aggsf;
}

void
hwa_txs_pktflag_reset(hwa_dev_t *dev, void* pkt)
{
	if (PKTISTXSFRAG(dev->osh, pkt)) {
		void* pkt_next = NULL;
		uint16 lfrag_cnt = 0;

		FOREACH_PP_PKT(dev->osh, pkt_next, pkt) {
			PKTCLRTXFRAG(dev->osh, pkt_next);
			PKTSETTXPFRAG(dev->osh, pkt_next);
			lfrag_cnt++;
		}

		/* DBMs allocated through txstatus pagein are looped
		 * back into tx fifo for tx release retry.
		 * Adjust the packet accounting to reflect the same.
		 * Move active count from TXS source to TXP source
		 */
		wlc_spp_sched_ctr_decr(dev->wlc, SPP_SCHED_SRC_TXS,
			SPP_CTR_ACTIVE,  lfrag_cnt);
		wlc_spp_sched_ctr_incr(dev->wlc, SPP_SCHED_SRC_TXP_LOCAL,
			SPP_CTR_ACTIVE,  lfrag_cnt);
	}
}

// +--------------------------------------------------------------------------+

hwa_ring_t * // Initialize SW and HW ring contexts.
hwa_pktpgr_ring_init(hwa_dev_t *dev, hwa_ring_t *hwa_ring,
	const char *ring_name, uint8 ring_dir, uint8 ring_num,
	uint16 depth, void *memory,
	hwa_regs_t *regs, hwa_pp_ring_t *hwa_pp_ring)
{
	uint32 v32;
	hwa_ring_init(hwa_ring, ring_name, HWA_PKTPGR_ID, ring_dir, ring_num,
		depth, memory, &hwa_pp_ring->wr_index, &hwa_pp_ring->rd_index);

	v32 = HWA_PTR2UINT(memory);
	HWA_WR_REG_ADDR(ring_name, &hwa_pp_ring->addr, v32);

	// Depth will be different for free_rph ring if use all 4k d11b
	v32 = BCM_SBF(depth, HWA_PAGER_PP_RING_CFG_DEPTH);
	if (ring_dir == HWA_RING_S2H) {
		if (ring_num == HWA_PKTPGR_PAGEOUT_S2H_RINGNUM)
			v32 |= BCM_SBF(HWA_PKTPGR_PGO_REQ_WAITTIME,
			               HWA_PAGER_PP_REQ_RING_CFG_WAITTIME);
		else
			v32 |= BCM_SBF(HWA_PKTPGR_REQ_WAITTIME,
			               HWA_PAGER_PP_REQ_RING_CFG_WAITTIME);
		if (ring_num == HWA_PKTPGR_PAGEIN_S2H_RINGNUM) {
			v32 |= BCM_SBF(HWA_PKTPGR_RX_BESTEFFORT,
			               HWA_PAGER_PP_PAGEIN_REQ_RING_CFG_PPINRXPROCESSBE);
			v32 |= BCM_SBIT(HWA_PAGER_PP_PAGEIN_REQ_RING_CFG_PPINRXPROCESSMODE);
#ifdef HWA_PKTPGR_DISPATCH_MODE
			// Dispatch mode
			v32 |= BCM_SBIT(HWA_PAGER_PP_PAGEIN_REQ_RING_CFG_PPINDISPATCHEN);
			v32 |= BCM_SBF(HWA_PKTPGR_PGI_DISPATCH_TH,
				HWA_PAGER_PP_PAGEIN_REQ_RING_CFG_PPINDISPATCHTH);
#endif /* HWA_PKTPGR_DISPATCH_MODE */
		}
	}
	HWA_WR_REG_ADDR(ring_name, &hwa_pp_ring->cfg, v32);

	v32 = BCM_SBF(HWA_PKTPGR_INTRAGGR_COUNT,
	              HWA_PAGER_PP_RING_LAZYINT_CFG_AGGRCOUNT)
	    | BCM_SBF(HWA_PKTPGR_INTRAGGR_TMOUT,
	              HWA_PAGER_PP_RING_LAZYINT_CFG_AGGRTIMER);
	HWA_WR_REG_ADDR(ring_name, &hwa_pp_ring->lazyint_cfg, v32);

	return hwa_ring;

}   // hwa_pktpgr_ring_init()

/**
 * +--------------------------------------------------------------------------+
 *  HWAPP Initialization Function
 * +--------------------------------------------------------------------------+
 */
hwa_pktpgr_t * // HWApp: Allocate all required memory for PktPgr
BCMATTACHFN(hwa_pktpgr_attach)(hwa_dev_t *dev)
{
	int ring;
	uint32 mem_sz, depth;
	hwa_regs_t *regs;
	hwa_pager_regs_t *pager_regs;
	hwa_pktpgr_t *pktpgr;
	void *memory[hwa_pktpgr_ring_max], *ring_memory;
	char *val;

	HWA_FTRACE(HWApp);

	// Audit pre-conditions
	HWA_AUDIT_DEV(dev);

	// Setup locals
	regs = dev->regs;
	pager_regs = &regs->pager;
	pktpgr = &dev->pktpgr;

	// Verify PP block structures
	HWA_ASSERT(HWA_PKTPGR_LBUF_SZ ==
	           (HWA_PP_PKTCONTEXT_BYTES + HWA_PP_PKTDATABUF_BYTES));
	HWA_ASSERT(sizeof(hwa_pp_lbuf_fraginfo_t) == HWA_PP_FRAGINFO_BYTES);
	HWA_ASSERT(sizeof(hwa_pp_cmd_t) == HWA_PP_COMMAND_BYTES);

	pktpgr->dnglpktpool_max = HWA_PKTPGR_DDBM_MAX;
	pktpgr->hostpktpool_max = HWA_PKTPGR_HDBM_MAX;
#ifdef HWA_MLO_BUILD
	/* default MLO MAP requires more packets */
	if (mlo_is_default_map()) {
		pktpgr->hostpktpool_max = HWA_PKTPGR_HDBM_MAX_MAP;
	}
#endif /* HWA_MLO_BUILD */

	if ((val = getvar(NULL, "hwa_dbm_size")) != NULL) {
		pktpgr->dnglpktpool_max = bcm_strtoul(val, NULL, 0);
		HWA_ERROR(("%s set ddbm max <%u> from nvram\n", HWApp,
			pktpgr->dnglpktpool_max));
	}

	// Align dnglpktpool_mem to 256B
	mem_sz = HWA_PKTPGR_LBUF_SZ * pktpgr->dnglpktpool_max;
	pktpgr->dnglpktpool_mem = MALLOC_ALIGN(dev->osh, mem_sz, 8);
	if (pktpgr->dnglpktpool_mem == NULL) {
		HWA_ERROR(("%s lbuf pool items<%u> mem_size<%u> failure\n",
			HWApp, HWA_PKTPGR_DDBM_MAX, mem_sz));
		HWA_ASSERT(pktpgr->dnglpktpool_mem != ((hwa_pp_lbuf_t *)NULL));
		goto lbufpool_failure;
	}
	HWA_ERROR(("Allocated DDBM items<%u> mem_size<%u>\n", HWA_PKTPGR_DDBM_MAX, mem_sz));
	ASSERT(ISALIGNED(pktpgr->dnglpktpool_mem, 256));

#ifdef HWA_PKTPGR_PQP
	// Allocate PQC Table in Sysmem
	// PQC table usage example.
	// Assume PQP_REQ_MAX = 256, HWA_TX_FIFOS = 256.
	// 0 ~ 255: used by PQP
	// 256 ~ 511: tx fifo pull/push
	// 512: HPKTQ SYNC pull/push
	// 513: D2H TXS pull/push
	pktpgr->pqc_table_max = PQP_REQ_MAX;
#ifdef HWA_PKTPGR_PSPL_USE_PQP
	pktpgr->pqc_table_max += HWA_TX_FIFOS + 1;
#ifdef HWA_PKTPGR_PCIEDEV_D2H_TXS_USE_PSPL
	pktpgr->pqc_table_max += 1;
#endif /* HWA_PKTPGR_PCIEDEV_D2H_TXS_USE_PSPL */
#ifdef HWA_PKTPGR_RXCPL_RCH_USE_PSPL
	pktpgr->pqc_table_max += 1;
#endif /* HWA_PKTPGR_RXCPL_RCH_USE_PSPL */
#endif /* HWA_PKTPGR_PSPL_USE_PQP */
	ASSERT(pktpgr->pqc_table_max <= HWA_PP_PQC_TABLE_MAX);
	// d-cache line size is 64. round up the mem_sz to multiple of d-cache line size.
	mem_sz = ROUNDUP(sizeof(hwa_pp_pqc_t) * pktpgr->pqc_table_max, 64);
	// Align to d-cache line size.
	pktpgr->pqc_hw_table = MALLOC_ALIGN(dev->osh, mem_sz, 6);
	if (pktpgr->pqc_hw_table == NULL) {
		HWA_ERROR(("%s pqc_hw_table malloc size<%u> failure\n", HWApp, mem_sz));
		HWA_ASSERT(0);
		goto lbufpool_failure;
	}
#ifdef HWA_PKTPGR_PQP_PQC_USE_SW
	pktpgr->pqc_sw_table = MALLOC_ALIGN(dev->osh, mem_sz, 6);
	if (pktpgr->pqc_sw_table == NULL) {
		HWA_ERROR(("%s pqc_sw_table malloc size<%u> failure\n", HWApp, mem_sz));
		HWA_ASSERT(0);
		goto lbufpool_failure;
	}
#endif /* HWA_PKTPGR_PQP_PQC_USE_SW */
#ifdef HWA_PKTPGR_PQP_AUDIT
	pktpgr->pqc_hdbm_map = bcm_mwbmap_init(dev->osh, pktpgr->hostpktpool_max);
	if (pktpgr->pqc_hdbm_map == NULL) {
		HWA_ERROR(("pqc_hdbm_map for audit allocation failed\n"));
		goto lbufpool_failure;
	}
	bcm_mwbmap_force(pktpgr->pqc_hdbm_map, 0);
#endif /* HWA_PKTPGR_PQP_AUDIT */
#endif /* HWA_PKTPGR_PQP */

	// Initial SW lbufpools
	pktpgr->txlbufpool.max_pkts = HWA_PP_TXLBUFPOOL_LEN_MAX;
	pktpgr->rxlbufpool.max_pkts = HWA_PP_RXLBUFPOOL_LEN_MAX;
#if defined(HNDPQP) && !defined(HWA_PKTPGR_PQP)
	pktpgr->pqplbufpool.max_pkts = HWA_PP_PQPLBUFPOOL_LEN_MAX;
#endif

	// Allocate and initialize the S2H Request and H2S Response interfaces
	// here to allocate memory is not the same in hwa_pktpgr_ring_init.
	depth = HWA_PKTPGR_INTERFACE_DEPTH;
	mem_sz = depth * sizeof(hwa_pp_cmd_t);
	// Defer freerph_req_ring to hwa_rxfill_preinit
	for (ring = 0; ring < hwa_pktpgr_ring_max; ++ring) {
		// 4KB alignment can reduce transaction times.
		if ((memory[ring] = MALLOC_ALIGN(dev->osh, mem_sz, 12)) == NULL) {
			HWA_ERROR(("%s ring %u size<%u> failure\n", HWApp, ring, mem_sz));
			HWA_ASSERT(memory[ring] != (void*)NULL);
			goto ring_failure;
		}
		ASSERT(ISALIGNED(memory[ring], 4096));
	}

	pktpgr->pagemgr_req.thresh = HWA_PAGEMGR_REQ_THRESH;
	pktpgr->pagemgr_req.cmd    = HWA_PP_PAGEMGR_CMD_MAX;
	pktpgr->pagemgr_req.str    = NULL;

#ifdef HWA_PKTPGR_DBM_AUDIT_ENABLED
	// HDBM
	pktpgr->hdbm_map = bcm_mwbmap_init(dev->osh, pktpgr->hostpktpool_max);
	if (pktpgr->hdbm_map == NULL) {
		HWA_ERROR(("hdbm_map for audit allocation failed\n"));
		goto ring_failure;
	}
	if ((pktpgr->hdbm_func = MALLOCZ(dev->osh,
		pktpgr->hostpktpool_max * sizeof(const char *))) == NULL) {
		HWA_ERROR(("hdbm_func for audit allocation failed\n"));
		goto ring_failure;
	}
	if ((pktpgr->hdbm_line = MALLOCZ(dev->osh,
		pktpgr->hostpktpool_max * sizeof(uint16))) == NULL) {
		HWA_ERROR(("hdbm_line for audit allocation failed\n"));
		goto ring_failure;
	}

	// DDBM
	pktpgr->ddbm_map = bcm_mwbmap_init(dev->osh, pktpgr->dnglpktpool_max);
	if (pktpgr->ddbm_map == NULL) {
		HWA_ERROR(("ddbm_map for audit allocation failed\n"));
		goto ring_failure;
	}
#endif /* HWA_PKTPGR_DBM_AUDIT_ENABLED */

	// Initial tag_pull_q
	spktq_init(&pktpgr->tag_pull_q, PKTQ_LEN_MAX);

	hwa_pktpgr_hw_config(pktpgr);

	// Attach all Packet Pager Interfaces
	ring = 0;

	ring_memory = memory[ring++]; // pagein_req_ring + PPInRxProcessBE
	HWA_ERROR(("%s pagein_req +memory[%p,%u]\n", HWApp, ring_memory, mem_sz));
	pktpgr->req_ring[hwa_pktpgr_pagein_req_ring] =
		hwa_pktpgr_ring_init(dev, &pktpgr->pagein_req_ring, "PI>",
			HWA_RING_S2H, HWA_PKTPGR_PAGEIN_S2H_RINGNUM,
			depth, ring_memory, regs, &pager_regs->pagein_req_ring);
	pktpgr->req_ring_reg[hwa_pktpgr_pagein_req_ring] = &pager_regs->pagein_req_ring;

	ring_memory = memory[ring++]; // pagein_rsp_ring
	HWA_ERROR(("%s pagein_rsp +memory[%p,%u]\n", HWApp, ring_memory, mem_sz));
	pktpgr->rsp_ring[hwa_pktpgr_pagein_rsp_ring] =
		hwa_pktpgr_ring_init(dev, &pktpgr->pagein_rsp_ring, "PI<",
			HWA_RING_H2S, HWA_PKTPGR_PAGEIN_H2S_RINGNUM,
			depth, ring_memory, regs, &pager_regs->pagein_rsp_ring);
	pktpgr->rsp_ring_int_mask[hwa_pktpgr_pagein_rsp_ring] = HWA_COMMON_PAGEIN_INT_MASK;

	ring_memory = memory[ring++]; // pageout_req_ring
	HWA_ERROR(("%s pageout_req +memory[%p,%u]\n", HWApp, ring_memory, mem_sz));
	pktpgr->req_ring[hwa_pktpgr_pageout_req_ring] =
		hwa_pktpgr_ring_init(dev, &pktpgr->pageout_req_ring, "PO>",
			HWA_RING_S2H, HWA_PKTPGR_PAGEOUT_S2H_RINGNUM,
			depth, ring_memory, regs, &pager_regs->pageout_req_ring);
	pktpgr->req_ring_reg[hwa_pktpgr_pageout_req_ring] = &pager_regs->pageout_req_ring;

	ring_memory = memory[ring++]; // pageout_rsp_ring
	HWA_ERROR(("%s pageout_rsp +memory[%p,%u]\n", HWApp, ring_memory, mem_sz));
	pktpgr->rsp_ring[hwa_pktpgr_pageout_rsp_ring] =
		hwa_pktpgr_ring_init(dev, &pktpgr->pageout_rsp_ring, "PO<",
			HWA_RING_H2S, HWA_PKTPGR_PAGEOUT_H2S_RINGNUM,
			depth, ring_memory, regs, &pager_regs->pageout_rsp_ring);
	pktpgr->rsp_ring_int_mask[hwa_pktpgr_pageout_rsp_ring] = HWA_COMMON_PAGEOUT_INT_MASK;

	ring_memory = memory[ring++]; // pagemgr_req_ring
	HWA_ERROR(("%s pagemgr_req +memory[%p,%u]\n", HWApp, ring_memory, mem_sz));
	pktpgr->req_ring[hwa_pktpgr_pagemgr_req_ring] =
		hwa_pktpgr_ring_init(dev, &pktpgr->pagemgr_req_ring, "PM>",
			HWA_RING_S2H, HWA_PKTPGR_PAGEMGR_S2H_RINGNUM,
			depth, ring_memory, regs, &pager_regs->pagemgr_req_ring);
	pktpgr->req_ring_reg[hwa_pktpgr_pagemgr_req_ring] = &pager_regs->pagemgr_req_ring;

	ring_memory = memory[ring++]; // pagemgr_rsp_ring
	HWA_ERROR(("%s pagemgr_rsp +memory[%p,%u]\n", HWApp, ring_memory, mem_sz));
	pktpgr->rsp_ring[hwa_pktpgr_pagemgr_rsp_ring] =
		hwa_pktpgr_ring_init(dev, &pktpgr->pagemgr_rsp_ring, "PM<",
			HWA_RING_H2S, HWA_PKTPGR_PAGEMGR_H2S_RINGNUM,
			depth, ring_memory, regs, &pager_regs->pagemgr_rsp_ring);
	pktpgr->rsp_ring_int_mask[hwa_pktpgr_pagemgr_rsp_ring] = HWA_COMMON_PAGEMGR_INT_MASK;

	ring_memory = memory[ring++]; // freepkt_req_ring
	HWA_ERROR(("%s freepkt_req +memory[%p,%u]\n", HWApp, ring_memory, mem_sz));
	pktpgr->req_ring[hwa_pktpgr_freepkt_req_ring] =
		hwa_pktpgr_ring_init(dev, &pktpgr->freepkt_req_ring, "PKT",
			HWA_RING_S2H, HWA_PKTPGR_FREEPKT_S2H_RINGNUM,
			depth, ring_memory, regs, &pager_regs->freepkt_req_ring);
	pktpgr->req_ring_reg[hwa_pktpgr_freepkt_req_ring] = &pager_regs->freepkt_req_ring;

	ring_memory = memory[ring++]; // freerph_req_ring
	HWA_ERROR(("%s freerph_req +memory[%p,%u]\n", HWApp, ring_memory, mem_sz));
	pktpgr->req_ring[hwa_pktpgr_freerph_req_ring] =
		hwa_pktpgr_ring_init(dev, &pktpgr->freerph_req_ring, "RPH",
			HWA_RING_S2H, HWA_PKTPGR_FREERPH_S2H_RINGNUM,
			depth, ring_memory, regs, &pager_regs->freerph_req_ring);
	pktpgr->req_ring_reg[hwa_pktpgr_freerph_req_ring] = &pager_regs->freerph_req_ring;

#ifdef HWA_PKTPGR_DISPATCH_MODE
	ring_memory = memory[ring++]; // pagerxp_rsp_ring
	HWA_ERROR(("%s pagerxp_rsp +memory[%p,%u]\n", HWApp, ring_memory, mem_sz));
	pktpgr->rsp_ring[hwa_pktpgr_pagerxp_rsp_ring] =
		hwa_pktpgr_ring_init(dev, &pktpgr->pagerxp_rsp_ring, "PI<",
			HWA_RING_H2S, HWA_PKTPGR_PAGERXP_H2S_RINGNUM,
			depth, ring_memory, regs, &pager_regs->pagerxp_rsp_ring);
	pktpgr->rsp_ring_int_mask[hwa_pktpgr_pagerxp_rsp_ring] =
		HWA_COMMON_PAGEIN_RXPROCESS_INT_MASK;

	ring_memory = memory[ring++]; // pagetxs_rsp_ring
	HWA_ERROR(("%s pagetxs_rsp +memory[%p,%u]\n", HWApp, ring_memory, mem_sz));
	pktpgr->rsp_ring[hwa_pktpgr_pagetxs_rsp_ring] =
		hwa_pktpgr_ring_init(dev, &pktpgr->pagetxs_rsp_ring, "PI<",
			HWA_RING_H2S, HWA_PKTPGR_PAGETXS_H2S_RINGNUM,
			depth, ring_memory, regs, &pager_regs->pagetxs_rsp_ring);
	pktpgr->rsp_ring_int_mask[hwa_pktpgr_pagetxs_rsp_ring] =
		HWA_COMMON_PAGEIN_TXSTATUS_INT_MASK;
#endif /* HWA_PKTPGR_DISPATCH_MODE */

	HWA_ASSERT(ring == hwa_pktpgr_ring_max); // done all rings

	// Register process item callback for the PKTPGR H2S interfaces.
	hwa_register(dev, HWA_PKTPGR_PAGEIN_RXPROCESS, dev,
	             (hwa_callback_fn_t) hwa_pktpgr_pagein_rxprocess);
#if defined(HWA_PRX_BUILD)
	hwa_register(dev, HWA_PKTPGR_PAGEIN_PAIRRXPROCESS, dev,
	             (hwa_callback_fn_t) hwa_pktpgr_pagein_rxprocess);
#endif
#ifdef HWA_MLO_BUILD
	hwa_register(dev, HWA_PKTPGR_PAGEIN_MAP_RXP, dev,
	             (hwa_callback_fn_t) hwa_pktpgr_pagein_rxprocess);
	hwa_register(dev, HWA_PKTPGR_PAGEIN_AAP1_RXP, dev,
	             (hwa_callback_fn_t) hwa_pktpgr_pagein_rxprocess);
	hwa_register(dev, HWA_PKTPGR_PAGEIN_AAP2_RXP, dev,
	             (hwa_callback_fn_t) hwa_pktpgr_pagein_rxprocess);
#if defined(HWA_PRX_BUILD)
	hwa_register(dev, HWA_PKTPGR_PAGEIN_MAP_PAIRRXP, dev,
	             (hwa_callback_fn_t) hwa_pktpgr_pagein_rxprocess);
	hwa_register(dev, HWA_PKTPGR_PAGEIN_AAP1_PAIRRXP, dev,
	             (hwa_callback_fn_t) hwa_pktpgr_pagein_rxprocess);
	hwa_register(dev, HWA_PKTPGR_PAGEIN_AAP2_PAIRRXP, dev,
	             (hwa_callback_fn_t) hwa_pktpgr_pagein_rxprocess);
#endif
#endif /* HWA_MLO_BUILD */
	hwa_register(dev, HWA_PKTPGR_PAGEIN_TXSTATUS, dev,
	             (hwa_callback_fn_t) hwa_pktpgr_pagein_txstatus);
	hwa_register(dev, HWA_PKTPGR_PAGEIN_TXPOST, dev,
	             (hwa_callback_fn_t) hwa_pktpgr_pagein_txpost);
	hwa_register(dev, HWA_PKTPGR_PAGEIN_TXPOST_FRC, dev,
	             (hwa_callback_fn_t) hwa_pktpgr_pagein_txpost);
	hwa_register(dev, HWA_PKTPGR_PAGEOUT_PKTLIST, dev,
	             (hwa_callback_fn_t) hwa_pktpgr_pageout_pktlist);
	hwa_register(dev, HWA_PKTPGR_PAGEOUT_LOCAL, dev,
	             (hwa_callback_fn_t) hwa_pktpgr_pageout_pktlist);
	hwa_register(dev, HWA_PKTPGR_PAGEOUT_HDBM_PKTLIST, dev,
	             (hwa_callback_fn_t) hwa_pktpgr_pageout_pktlist);
	hwa_register(dev, HWA_PKTPGR_PAGEOUT_PKTLIST_DEFER, dev,
	             (hwa_callback_fn_t) hwa_pktpgr_pageout_pktlist);
	hwa_register(dev, HWA_PKTPGR_PAGEOUT_PKTLIST_COMMIT, dev,
	             (hwa_callback_fn_t) hwa_pktpgr_pageout_pktlist);
	hwa_register(dev, HWA_PKTPGR_PAGEOUT_PKTLIST_UPDATE, dev,
	             (hwa_callback_fn_t) hwa_pktpgr_pageout_pktlist);
	hwa_register(dev, HWA_PKTPGR_PAGEMGR_ALLOC_RX, dev,
	             (hwa_callback_fn_t) hwa_pktpgr_pagemgr_alloc_rx);
	hwa_register(dev, HWA_PKTPGR_PAGEMGR_ALLOC_RX_RPH, dev,
	             (hwa_callback_fn_t) hwa_pktpgr_pagemgr_alloc_rx_rph);
	hwa_register(dev, HWA_PKTPGR_PAGEMGR_ALLOC_TX, dev,
	             (hwa_callback_fn_t) hwa_pktpgr_pagemgr_alloc_tx);
	hwa_register(dev, HWA_PKTPGR_PAGEMGR_PUSH, dev,
	             (hwa_callback_fn_t) hwa_pktpgr_pagemgr_push);
	hwa_register(dev, HWA_PKTPGR_PAGEMGR_PULL, dev,
	             (hwa_callback_fn_t) hwa_pktpgr_pagemgr_pull);
	hwa_register(dev, HWA_PKTPGR_PAGEMGR_PUSH_PKTTAG, dev,
	             (hwa_callback_fn_t) hwa_pktpgr_pagemgr_push);
	hwa_register(dev, HWA_PKTPGR_PAGEMGR_PULL_KPFL_LINK, dev,
	             (hwa_callback_fn_t) hwa_pktpgr_pagemgr_pull);
	hwa_register(dev, HWA_PKTPGR_PAGEMGR_PUSH_MPDU, dev,
	             (hwa_callback_fn_t) hwa_pktpgr_pagemgr_push);
	hwa_register(dev, HWA_PKTPGR_PAGEMGR_PULL_MPDU, dev,
	             (hwa_callback_fn_t) hwa_pktpgr_pagemgr_pull);
#ifdef HWA_PKTPGR_PQP
	hwa_register(dev, HWA_PKTPGR_PAGEMGR_PQC_PUSH, dev,
	             (hwa_callback_fn_t) hwa_pktpgr_pagemgr_pqc_push);
	hwa_register(dev, HWA_PKTPGR_PAGEMGR_PQC_JOIN, dev,
	             (hwa_callback_fn_t) hwa_pktpgr_pagemgr_pqc_join);
	hwa_register(dev, HWA_PKTPGR_PAGEMGR_PQC_PULL, dev,
	             (hwa_callback_fn_t) hwa_pktpgr_pagemgr_pqc_pull);
#ifdef HWA_PKTPGR_PUQ2PQC
	hwa_register(dev, HWA_PKTPGR_PAGEMGR_PUQ2PQC, dev,
	             (hwa_callback_fn_t) hwa_pktpgr_pagemgr_puq2pqc);
	hwa_register(dev, HWA_PKTPGR_PAGEMGR_PUQ2MGR, dev,
	             (hwa_callback_fn_t) hwa_pktpgr_pagemgr_puq2pqc);
#endif /* HWA_PKTPGR_PUQ2PQC */
#endif /* HWA_PKTPGR_PQP */
#ifdef UTXD_POOL
	if (POOL_ENAB(SHARED_UTXD_POOL)) {
		pktpool_empty_register(SHARED_UTXD_POOL, hwa_pktpgr_pktpool_empty_cb, dev);
	}
#endif /* UTXD_POOL */
#ifdef TAB_POOL
	if (POOL_ENAB(SHARED_TAB_POOL)) {
		pktpool_empty_register(SHARED_TAB_POOL, hwa_pktpgr_pktpool_empty_cb, dev);
	}
#endif /* TAB_POOL */
	return pktpgr;

ring_failure:
	for (ring = 0; ring < hwa_pktpgr_ring_max; ++ring) {
		if (memory[ring] == NULL)
			break;
		MFREE(dev->osh, memory[ring], mem_sz);
	}

lbufpool_failure:
	hwa_pktpgr_detach(pktpgr);
	HWA_WARN(("%s attach failure\n", HWApp));

	return (hwa_pktpgr_t*) NULL;

}   // hwa_pktpgr_attach()

void // HWApp: Cleanup/Free resources used by PktPgr block
BCMATTACHFN(hwa_pktpgr_detach)(hwa_pktpgr_t *pktpgr)
{
	hwa_dev_t *dev;

	HWA_FTRACE(HWApp);

	if (pktpgr == (hwa_pktpgr_t*)NULL)
		return;

	// Audit pre-conditions
	dev = HWA_DEV(pktpgr);

	if (pktpgr->dnglpktpool_mem != (hwa_pp_lbuf_t*)NULL) {
		MFREE(dev->osh, (void*)pktpgr->dnglpktpool_mem,
			pktpgr->dnglpktpool_max * HWA_PKTPGR_LBUF_SZ);
		pktpgr->dnglpktpool_mem = (hwa_pp_lbuf_t*)NULL;
		pktpgr->dnglpktpool_max = 0;
	}

#ifdef HWA_PKTPGR_PQP
#ifdef HWA_PKTPGR_PQP_AUDIT
	if (pktpgr->pqc_hdbm_map != NULL) {
		bcm_mwbmap_fini(dev->osh, pktpgr->pqc_hdbm_map);
		pktpgr->pqc_hdbm_map = NULL;
	}
#endif
#ifdef HWA_PKTPGR_PQP_PQC_USE_SW
	if (pktpgr->pqc_sw_table) {
		MFREE(dev->osh, pktpgr->pqc_sw_table,
			ROUNDUP(sizeof(hwa_pp_pqc_t) * pktpgr->pqc_table_max, 64));
		pktpgr->pqc_sw_table = NULL;
	}
#endif
	if (pktpgr->pqc_hw_table) {
		MFREE(dev->osh, pktpgr->pqc_hw_table,
			ROUNDUP(sizeof(hwa_pp_pqc_t) * pktpgr->pqc_table_max, 64));
		pktpgr->pqc_hw_table = NULL;
		pktpgr->pqc_table_max = 0;
	}
#endif /* HWA_PKTPGR_PQP */

	if (HWA_PP_SLAB_USE_DGL() && HADDR64_LO(pktpgr->tx_slabpktpool_addr)) {
		MFREE(dev->osh, (void *)HADDR64_LO(pktpgr->tx_slabpktpool_addr),
			pktpgr->tx_slabpktpool_max * HWA_PKTPGR_SLAB_SIZE);
		HADDR64_LO_SET(pktpgr->tx_slabpktpool_addr, 0);
		pktpgr->tx_slabpktpool_max = 0;
	}

#ifdef HWA_PKTPGR_DBM_AUDIT_ENABLED
	if (pktpgr->hdbm_map != NULL) {
		bcm_mwbmap_fini(dev->osh, pktpgr->hdbm_map);
		pktpgr->hdbm_map = NULL;
	}
	if (pktpgr->hdbm_func != NULL) {
		MFREE(dev->osh, pktpgr->hdbm_func,
			pktpgr->hostpktpool_max * sizeof(const char *));
		pktpgr->hdbm_func = NULL;
	}
	if (pktpgr->hdbm_line != NULL) {
		MFREE(dev->osh, pktpgr->hdbm_line,
			pktpgr->hostpktpool_max * sizeof(uint16));
		pktpgr->hdbm_line = NULL;
	}
	if (pktpgr->ddbm_map != NULL) {
		bcm_mwbmap_fini(dev->osh, pktpgr->ddbm_map);
		pktpgr->ddbm_map = NULL;
	}
#endif /* HWA_PKTPGR_DBM_AUDIT_ENABLED */
}   // hwa_pktpgr_detach()

#ifdef BCM_PTEXTN
static void
pkttag_extension_preinit(hwa_pktpgr_t *pktpgr)
{
	uint64 ptextn_u64;

	pktpgr->ptextn_haddr64 = hme_get(HME_USER_PTEXTN, PTEXTN_IPC_HME_BYTES);
	if (HADDR64_IS_ZERO(pktpgr->ptextn_haddr64)) {
		HWA_ERROR(("Preinit PktTag extension failed\n"));
		HWA_ASSERT(0);
	}

	HADDR64_TO_U64(pktpgr->ptextn_haddr64, ptextn_u64);
	pktpgr->ptextn_sbtopcie_usr = hme_sbtopcie_usr(HME_USER_PTEXTN);

	if (pktpgr->ptextn_sbtopcie_usr == SBTOPCIE_USR_BHMRAC) {
		pktpgr->ptextn_base = sbtopcie_translate(pktpgr->ptextn_sbtopcie_usr, ptextn_u64,
			PTEXTN_IPC_HME_BYTES);
	} else if ((pktpgr->ptextn_sbtopcie_usr == SBTOPCIE_USR_BHM_1) ||
		(pktpgr->ptextn_sbtopcie_usr == SBTOPCIE_USR_BHM_2)) {
		pktpgr->ptextn_base = sbtopcie_setup(SBTOPCIE_USR_PTEXTN, ptextn_u64,
			PTEXTN_IPC_HME_BYTES, SBTOPCIE_MODE_SHARED);
	} else {
		pktpgr->ptextn_base = sbtopcie_setup(SBTOPCIE_USR_PTEXTN, ptextn_u64,
			PTEXTN_IPC_HME_BYTES, SBTOPCIE_MODE_PRIVATE);
	}

	if (pktpgr->ptextn_base == SBTOPCIE_ADDR_INV) {
		HWA_ERROR(("%s: SBTOPCIE translation failure\n", __FUNCTION__));
		HWA_ASSERT(0);
	}
}
#endif /* BCM_PTEXTN */

/**
 * hwa_pktpgr_reinit() - reinit pager ring SW state after module reset
 *
 * Called from hwa_reinit_reset() after hwa_datapath_module_reset() clears the
 * pager HW.  Re-runs the ring init sequence (same as attach) and clears the
 * optional DBM / PQP audit SW bitmaps so hwa_pktpgr_host_pool_config() does
 * not trip a duplicate HDBM<0> error when pktmap_id 0 is reserved again.
 * Cold boot does not call this function.
 */
void
hwa_pktpgr_reinit(hwa_dev_t *dev)
{
	hwa_pktpgr_t *pktpgr;
	hwa_regs_t *regs;
	hwa_pager_regs_t *pager_regs;
	hwa_pktpgr_ring_t pp_ring;

	pktpgr = &dev->pktpgr;
	regs = dev->regs;
	pager_regs = &regs->pager;

	/* Reset per-ring transaction IDs so req/rsp pairing restarts from 0. */
	for (pp_ring = 0; pp_ring < hwa_pktpgr_req_ring_max; pp_ring++) {
		pktpgr->trans_id[pp_ring] = 0;
	}

	hwa_pktpgr_ring_init(dev, &pktpgr->pagein_req_ring, "PI>",
		HWA_RING_S2H, HWA_PKTPGR_PAGEIN_S2H_RINGNUM,
		pktpgr->pagein_req_ring.depth, pktpgr->pagein_req_ring.memory, regs,
		&pager_regs->pagein_req_ring);

	hwa_pktpgr_ring_init(dev, &pktpgr->pagein_rsp_ring, "PI<",
		HWA_RING_H2S, HWA_PKTPGR_PAGEIN_H2S_RINGNUM,
		pktpgr->pagein_rsp_ring.depth, pktpgr->pagein_rsp_ring.memory, regs,
		&pager_regs->pagein_rsp_ring);

	hwa_pktpgr_ring_init(dev, &pktpgr->pageout_req_ring, "PO>",
		HWA_RING_S2H, HWA_PKTPGR_PAGEOUT_S2H_RINGNUM,
		pktpgr->pageout_req_ring.depth, pktpgr->pageout_req_ring.memory, regs,
		&pager_regs->pageout_req_ring);

	hwa_pktpgr_ring_init(dev, &pktpgr->pageout_rsp_ring, "PO<",
		HWA_RING_H2S, HWA_PKTPGR_PAGEOUT_H2S_RINGNUM,
		pktpgr->pageout_rsp_ring.depth, pktpgr->pageout_rsp_ring.memory, regs,
		&pager_regs->pageout_rsp_ring);

	hwa_pktpgr_ring_init(dev, &pktpgr->pagemgr_req_ring, "PM>",
		HWA_RING_S2H, HWA_PKTPGR_PAGEMGR_S2H_RINGNUM,
		pktpgr->pagemgr_req_ring.depth, pktpgr->pagemgr_req_ring.memory, regs,
		&pager_regs->pagemgr_req_ring);

	hwa_pktpgr_ring_init(dev, &pktpgr->pagemgr_rsp_ring, "PM<",
		HWA_RING_H2S, HWA_PKTPGR_PAGEMGR_H2S_RINGNUM,
		pktpgr->pagemgr_rsp_ring.depth, pktpgr->pagemgr_rsp_ring.memory, regs,
		&pager_regs->pagemgr_rsp_ring);

	hwa_pktpgr_ring_init(dev, &pktpgr->freepkt_req_ring, "PKT",
		HWA_RING_S2H, HWA_PKTPGR_FREEPKT_S2H_RINGNUM,
		pktpgr->freepkt_req_ring.depth, pktpgr->freepkt_req_ring.memory, regs,
		&pager_regs->freepkt_req_ring);

	hwa_pktpgr_ring_init(dev, &pktpgr->freerph_req_ring, "RPH",
		HWA_RING_S2H, HWA_PKTPGR_FREERPH_S2H_RINGNUM,
		pktpgr->freerph_req_ring.depth, pktpgr->freerph_req_ring.memory, regs,
		&pager_regs->freerph_req_ring);

#ifdef HWA_PKTPGR_DISPATCH_MODE
	hwa_pktpgr_ring_init(dev, &pktpgr->pagerxp_rsp_ring, "PI<",
		HWA_RING_H2S, HWA_PKTPGR_PAGERXP_H2S_RINGNUM,
		pktpgr->pagerxp_rsp_ring.depth, pktpgr->pagerxp_rsp_ring.memory, regs,
		&pager_regs->pagerxp_rsp_ring);

	hwa_pktpgr_ring_init(dev, &pktpgr->pagetxs_rsp_ring, "PI<",
		HWA_RING_H2S, HWA_PKTPGR_PAGETXS_H2S_RINGNUM,
		pktpgr->pagetxs_rsp_ring.depth, pktpgr->pagetxs_rsp_ring.memory, regs,
		&pager_regs->pagetxs_rsp_ring);
#endif /* HWA_PKTPGR_DISPATCH_MODE */

#if defined(HWA_PKTPGR_DBM_AUDIT_ENABLED)
	if (pktpgr->hdbm_map != NULL) {
		uint32 bitix;

		for (bitix = 0; bitix < pktpgr->hostpktpool_max; bitix++) {
			if (!bcm_mwbmap_isfree(pktpgr->hdbm_map, bitix))
				bcm_mwbmap_free(pktpgr->hdbm_map, bitix);
		}
	}
	if (pktpgr->ddbm_map != NULL) {
		uint32 bitix;

		for (bitix = 0; bitix < pktpgr->dnglpktpool_max; bitix++) {
			if (!bcm_mwbmap_isfree(pktpgr->ddbm_map, bitix))
				bcm_mwbmap_free(pktpgr->ddbm_map, bitix);
		}
	}
#endif /* HWA_PKTPGR_DBM_AUDIT_ENABLED */
#if defined(HNDPQP) && defined(HWA_PKTPGR_PQP) && defined(HWA_PKTPGR_PQP_AUDIT)
	if (pktpgr->pqc_hdbm_map != NULL) {
		uint32 bitix;

		for (bitix = 0; bitix < pktpgr->hostpktpool_max; bitix++) {
			if (!bcm_mwbmap_isfree(pktpgr->pqc_hdbm_map, bitix))
				bcm_mwbmap_free(pktpgr->pqc_hdbm_map, bitix);
		}
	}
#endif /* HNDPQP && HWA_PKTPGR_PQP && HWA_PKTPGR_PQP_AUDIT */

	/* Rings are fully reinitialised; clear the stop bitmap so normal
	 * ring_stop/start can resume.  fatal_reinit remains set until hwa_reinit()
	 * completes, preventing any premature ring start in the interim.
	 */
	pktpgr->req_ring_stop_bmp = 0;
	pktpgr->pagein_stuck_cnt  = 0;

}   // hwa_pktpgr_reinit()

/**
 * hwa_pktpgr_hw_config() - Configure general PKTPGR registers
 *
 * Programs the pager HW registers that do not depend on the Host Packet Pool
 * memory (DMA templates, DBM thresholds, Dongle Packet Pool, PQP).  Called at
 * cold boot from hwa_pktpgr_attach(), and on reinit from hwa_reinit_reset()
 * before hwa_pktpgr_reinit() re-initialises the ring SW state.
 *
 * See hwa_pktpgr_host_pool_config() for the Host Packet Pool registers and
 * HDBM<0> debug reservation, which require pcie_ipc / host pool memory that
 * are not yet available at attach time.
 */
void
hwa_pktpgr_hw_config(hwa_pktpgr_t *pktpgr)
{
	uint32 v32;
	hwa_dev_t *dev;
	hwa_regs_t *regs;
	hwa_pager_regs_t *pager_regs;

	HWA_FTRACE(HWApp);

	// Audit pre-conditions
	dev = HWA_DEV(pktpgr);
	regs = dev->regs;
	pager_regs = &regs->pager;

	// NOTE: HWA_COMMON_HWA2HWCAP_HWPPSUPPORT must be set before
	// Dongle packet pool configuration.

	// Enable PP support in HWA 2.2
	v32 = HWA_RD_REG_NAME(HWApp, regs, common, hwa2hwcap);
	v32 |= BCM_SBIT(HWA_COMMON_HWA2HWCAP_HWPPSUPPORT);
	HWA_WR_REG_NAME(HWApp, regs, common, hwa2hwcap, v32);

	// Describe Lbuf::Context and Lbuf::Databuffer size
	v32 = BCM_SBF(HWA_PP_PKTCONTEXT_BYTES,
	              HWA_PAGER_PP_PKTCTX_SIZE_PPPKTCTXSIZE);
	HWA_WR_REG_NAME(HWApp, regs, pager, pp_pktctx_size, v32);
	v32 = BCM_SBF(HWA_PP_PKTDATABUF_BYTES,
	              HWA_PAGER_PP_PKTBUF_SIZE_PPPKTBUFSIZE);
	HWA_WR_REG_NAME(HWApp, regs, pager, pp_pktbuf_size, v32);

	// Configure the DMA Descriptor template
	v32 = 0U
	    // All interface's ring memory is coherent and NotPCIe
	    | BCM_SBIT(HWA_PAGER_PP_DMA_DESCR_TEMPLATE_PPINREQNOTPCIE)
		| BCM_SBIT(HWA_PAGER_PP_DMA_DESCR_TEMPLATE_PPINREQCOHERENT)
		| BCM_SBIT(HWA_PAGER_PP_DMA_DESCR_TEMPLATE_PPINRSPNOTPCIE)
		| BCM_SBIT(HWA_PAGER_PP_DMA_DESCR_TEMPLATE_PPINRSPCOHERENT)
		| BCM_SBIT(HWA_PAGER_PP_DMA_DESCR_TEMPLATE_PPOUTREQNOTPCIE)
		| BCM_SBIT(HWA_PAGER_PP_DMA_DESCR_TEMPLATE_PPOUTREQCOHERENT)
		| BCM_SBIT(HWA_PAGER_PP_DMA_DESCR_TEMPLATE_PPOUTRSPNOTPCIE)
		| BCM_SBIT(HWA_PAGER_PP_DMA_DESCR_TEMPLATE_PPOUTRSPCOHERENT)
		| BCM_SBIT(HWA_PAGER_PP_DMA_DESCR_TEMPLATE_PPALLOCREQNOTPCIE)
		| BCM_SBIT(HWA_PAGER_PP_DMA_DESCR_TEMPLATE_PPALLOCREQCOHERENT)
		| BCM_SBIT(HWA_PAGER_PP_DMA_DESCR_TEMPLATE_PPALLOCRSPNOTPCIE)
		| BCM_SBIT(HWA_PAGER_PP_DMA_DESCR_TEMPLATE_PPALLOCRSPCOHERENT)
		| BCM_SBIT(HWA_PAGER_PP_DMA_DESCR_TEMPLATE_PPFREEREQNOTPCIE)
		| BCM_SBIT(HWA_PAGER_PP_DMA_DESCR_TEMPLATE_PPFREEREQCOHERENT)
		| BCM_SBIT(HWA_PAGER_PP_DMA_DESCR_TEMPLATE_PPFREERPHREQNOTPCIE)
		| BCM_SBIT(HWA_PAGER_PP_DMA_DESCR_TEMPLATE_PPFREERPHREQCOHERENT)
		// PPAPKTNOTPCIE: bit for PAGER to DMA data to donglepool address
		| BCM_SBIT(HWA_PAGER_PP_DMA_DESCR_TEMPLATE_PPAPKTNOTPCIE)
		| BCM_SBIT(HWA_PAGER_PP_DMA_DESCR_TEMPLATE_PPAPKTCOHERENT)
		// PPPUSHSANOTPCIE: bit for PAGER to DMA data from SA:Dongle to dest address
		| BCM_SBIT(HWA_PAGER_PP_DMA_DESCR_TEMPLATE_PPPUSHSANOTPCIE)
		| BCM_SBIT(HWA_PAGER_PP_DMA_DESCR_TEMPLATE_PPPUSHSACOHERENT)
		// PPPULLDANOTPCIE: bit for PAGER to DMA data from src to DA:Dongle address
		| BCM_SBIT(HWA_PAGER_PP_DMA_DESCR_TEMPLATE_PPPULLDANOTPCIE)
		| BCM_SBIT(HWA_PAGER_PP_DMA_DESCR_TEMPLATE_PPPULLDACOHERENT)
		| 0U;
	HWA_WR_REG_NAME(HWApp, regs, pager, pp_dma_descr_template, v32);

	// DMA Descriptor template2
	v32 = HWA_RD_REG_NAME(HWApp, regs, pager, pp_dma_descr_template_2);
	v32 = BCM_CBIT(v32, HWA_PAGER_PP_DMA_DESCR_TEMPLATE_2_PPINRSPWCPDESC);
	v32 = BCM_CBIT(v32, HWA_PAGER_PP_DMA_DESCR_TEMPLATE_2_PPOUTSPWCPDESC);
	v32 = BCM_CBIT(v32, HWA_PAGER_PP_DMA_DESCR_TEMPLATE_2_PPALLOCSPWCPDESC);
	v32 = BCM_CBIT(v32, HWA_PAGER_PP_DMA_DESCR_TEMPLATE_2_PPAPKTWCPDESC);
	v32 = BCM_CBF(v32, HWA_PAGER_PP_DMA_DESCR_TEMPLATE_2_PPPULLDAADDREXT);
	v32 = BCM_CBF(v32, HWA_PAGER_PP_DMA_DESCR_TEMPLATE_2_PPPUSHSAADDREXT);
	v32 = BCM_CBF(v32, HWA_PAGER_PP_DMA_DESCR_TEMPLATE_2_PPPUSHDAADDREXT);
	v32 |= BCM_SBIT(HWA_PAGER_PP_DMA_DESCR_TEMPLATE_2_PPFREENOTPCIE)
		| BCM_SBIT(HWA_PAGER_PP_DMA_DESCR_TEMPLATE_2_PPFREECOHERENT);
	v32 = BCM_CBF(v32, HWA_PAGER_PP_DMA_DESCR_TEMPLATE_2_PPFREEADDREXT);
	HWA_WR_REG_NAME(HWApp, regs, pager, pp_dma_descr_template_2, v32);

	// HWA 2.3 RC10
	// Enable single page mode of alloc_rph
	v32 = HWA_RD_REG_NAME(HWApp, regs, pager, pp_apkt_cfg);
	v32 = BCM_CBF(v32, HWA_PAGER_PP_APKT_CFG_PPAPKTRPHSNGPAGE);
	v32 |= BCM_SBIT(HWA_PAGER_PP_APKT_CFG_PPAPKTRPHSNGPAGE);
	HWA_WR_REG_NAME(HWApp, regs, pager, pp_apkt_cfg, v32);

	// DBM thresholds for stopping pagein req.
	// SW controls all pagein request based on DDBM availability.
	v32 = (0U
		| BCM_SBF(HWA_PKTPGR_PAGEIN_REQ_DDBMTH_HW,
		          HWA_PAGER_PP_PAGEIN_REQ_DDBMTH_PAGEIN_REQ_DDBMTH)
		| BCM_SBF(HWA_PKTPGR_PAGEIN_REQ_HDBMTH,
		          HWA_PAGER_PP_PAGEIN_REQ_DDBMTH_PAGEIN_REQ_HDBMTH));
	HWA_WR_REG_NAME(HWApp, regs, pager, pp_pagein_req_ddbmth, v32);

	// Configure Dongle Packet Pool
	v32 = HWA_PTR2UINT(pktpgr->dnglpktpool_mem);
	HWA_WR_REG_ADDR(HWApp, &pager_regs->dnglpktpool.addr.lo, v32);
	HWA_WR_REG_ADDR(HWApp, &pager_regs->dnglpktpool.addr.hi, 0U);
	HWA_WR_REG_ADDR(HWApp, &pager_regs->dnglpktpool.size,
		pktpgr->dnglpktpool_max);
	v32 = (0U
		| BCM_SBF(HWA_PKTPGR_DNGLPKTPOOL_TH1,
		          HWA_PAGER_PP_DNGLPKTPOOL_INTR_TH_PPDDTH1)
		| BCM_SBF(HWA_PKTPGR_DNGLPKTPOOL_TH2,
		          HWA_PAGER_PP_DNGLPKTPOOL_INTR_TH_PPDDTH2));
	HWA_WR_REG_ADDR(HWApp, &pager_regs->dnglpktpool.intr_th, v32);
	v32 = BCM_SBIT(HWA_PAGER_PP_DNGLPKTPOOL_CTRL_PPDDENABLE);
	HWA_WR_REG_ADDR(HWApp, &pager_regs->dnglpktpool.ctrl, v32);

#ifdef HWA_PKTPGR_PQP
	// PQP Related configuraiton
	// Enable HW PQP
	v32 = BCM_SBIT(HWA_PAGER_PP_PQP_CTRL_PP_PQP_EN);
#ifndef HWA_PKTPGR_SINGLE_TXLFRAG
	// Enable check numdesc field for the next pointer.
	v32 |= BCM_SBIT(HWA_PAGER_PP_PQP_CTRL_PQPNUMDESCCHK);
#endif
	if (HWAREV_GE(dev->corerev, 136)) {
		v32 |= BCM_SBIT(HWA_PAGER_PP_PQP_CTRL_PQCDMATEMPLATECOHERENT) |
			BCM_SBIT(HWA_PAGER_PP_PQP_CTRL_LFGDMATEMPLATECOHERENT);
	}
	HWA_WR_REG_NAME(HWApp, regs, pager, pp_pqp_ctrl, v32);

	// Configure PQC table
	v32 = HWA_PTR2UINT(pktpgr->pqc_hw_table);
	HWA_WR_REG_NAME(HWApp, regs, pager, pp_pqp_context_table_addr, v32);

	// Configure different PQC push/pull lbuf size
	HWA_WR_REG_NAME(HWApp, regs, pager, pqc_push_lbuf_size0, HWA_PP_LBUF_SZ);
	HWA_WR_REG_NAME(HWApp, regs, pager, pqc_push_lbuf_size1, HWA_PP_LBUF_SZ);
	HWA_WR_REG_NAME(HWApp, regs, pager, pqc_push_lbuf_size2, HWA_PP_LBUF_SZ);
	HWA_WR_REG_NAME(HWApp, regs, pager, pqc_push_lbuf_size3, HWA_PP_LBUF_SZ);
#endif /* HWA_PKTPGR_PQP */

	// NOTE: Additional configurations handled elsewhere:
	// - Host Packet Pool registers / Packet Pager enable: see hwa_pktpgr_host_pool_config()
	// - Turn on common::module_enable bit packet pager: see hwa_enable()
	// - Tx SLAB Pool configuration is at hwa_txfifo_init

	HWA_TRACE(("HWA[%d] PKTPGR general registers configured\n", dev->unit));

}   // hwa_pktpgr_hw_config()

/**
 * hwa_pktpgr_host_pool_config() - Configure Host Packet Pool registers
 *
 * Programs the pager's Host Packet Pool base/size/threshold/enable registers
 * using the host pool memory allocated by hwa_pktpgr_preinit(), enables the
 * Packet Pager, and reserves HDBM pktmap_id 0 for debug (to catch invalid
 * HDBM alloc/free operations).
 *
 * Called at cold boot from hwa_pktpgr_preinit() (after the DHD handshake has
 * initialised pcie_ipc), and on reinit from hwa_reinit_reset() after
 * hwa_pktpgr_hw_config() and hwa_pktpgr_reinit() have re-programmed the
 * general pager HW registers and ring SW state.  hwa_pktpgr_reinit() clears
 * the optional DBM / PQP audit SW bitmaps so this function does not trip a
 * duplicate HDBM<0> error when pktmap_id 0 is reserved again.
 */
void
hwa_pktpgr_host_pool_config(hwa_pktpgr_t *pktpgr)
{
	uint32 v32;
	hwa_dev_t *dev;
	hwa_regs_t *regs;
	hwa_pager_regs_t *pager_regs;
	int index;

	HWA_FTRACE(HWApp);

	dev = HWA_DEV(pktpgr);
	regs = dev->regs;
	pager_regs = &regs->pager;

	// Configure Host Packet Pool registers (memory from hwa_pktpgr_preinit)
	v32 = HADDR64_LO(pktpgr->hostpktpool_haddr64);
	HWA_WR_REG_ADDR(HWApp, &pager_regs->hostpktpool.addr.lo, v32);
	v32 = HWA_HOSTADDR64_HI32(HADDR64_HI(pktpgr->hostpktpool_haddr64));
	HWA_WR_REG_ADDR(HWApp, &pager_regs->hostpktpool.addr.hi, v32);
	HWA_WR_REG_ADDR(HWApp, &pager_regs->hostpktpool.size, pktpgr->hostpktpool_max);
	v32 = (0U
		| BCM_SBF(HWA_PKTPGR_HOSTPKTPOOL_TH1, HWA_PAGER_PP_HOSTPKTPOOL_INTR_TH_PPHDTH1)
		| BCM_SBF(HWA_PKTPGR_HOSTPKTPOOL_TH2, HWA_PAGER_PP_HOSTPKTPOOL_INTR_TH_PPHDTH2));
	HWA_WR_REG_ADDR(HWApp, &pager_regs->hostpktpool.intr_th, v32);
	v32 = BCM_SBIT(HWA_PAGER_PP_HOSTPKTPOOL_CTRL_PPHDENABLE);
	HWA_WR_REG_ADDR(HWApp, &pager_regs->hostpktpool.ctrl, v32);

	// Enable Packet Pager
	v32 = BCM_SBIT(HWA_PAGER_PP_PAGER_CFG_PAGER_EN);
	HWA_WR_REG_NAME(HWApp, regs, pager, pp_pager_cfg, v32);

	// NOTE: Additional configurations handled elsewhere:
	// - Turn on common::module_enable bit packet pager: see hwa_enable()
	// - Tx SLAB Pool configuration is at hwa_txfifo_init

	HWA_ASSERT(dev->pcie_ipc != (pcie_ipc_t*)NULL);

	// Observe HDBM double alloc/free for pktmap_id = 0.
	// Reserve pktmap_id = 0 to catch invalid HDBM alloc/free.
	index = hwa_pktpgr_hdbm_alloc(dev, TRUE);
	if (index != 0) {
	        HWA_ERROR(("Allocated HDBM0 failed, index<%d>\n", index));
		ASSERT(0);
	}

	HWA_TRACE(("HWA[%d] PKTPGR registers configured\n", dev->unit));

}   // hwa_pktpgr_host_pool_config()

void // HWApp: Init PktPgr block AFTER DHD handshake pcie_ipc initialized.
hwa_pktpgr_preinit(hwa_pktpgr_t *pktpgr)
{
	uint32 mem_sz;
	hwa_dev_t *dev;

	HWA_FTRACE(HWApp);

	dev = HWA_DEV(pktpgr);

	// Check allocated size
	if (hme_free(HME_USER_PKTPGR) < HWA_PKTPGR_HDBM_BYTES) {
		pktpgr->hostpktpool_max = HWA_PKTPGR_HDBM_NOBHM_MAX;
	}

	// Allocate Host Packet Pool
	mem_sz = HWA_PKTPGR_LBUF_SZ * pktpgr->hostpktpool_max;
	pktpgr->hostpktpool_haddr64 = hme_get(HME_USER_PKTPGR, mem_sz);

	if (HADDR64_IS_ZERO(pktpgr->hostpktpool_haddr64)) {
		HWA_ERROR(("Allocate Host Packet Pool size %d failed\n", mem_sz));
		HWA_ASSERT(0);
	}
	HWA_ERROR(("Allocated HDBM items<%u> mem_size<%u>\n", pktpgr->hostpktpool_max, mem_sz));

	// Allocate Tx SLAB Pool
	if (HWA_PP_SLAB_ON()) {
		pktpgr->tx_slabpktpool_max = (pktpgr->hostpktpool_max +
			HWA_PKTPGR_SLAB_PKTMAPID_NUM) / HWA_PKTPGR_SLAB_PKTMAPID_NUM;
		mem_sz = HWA_PKTPGR_SLAB_SIZE * pktpgr->tx_slabpktpool_max;

		if (HWA_PP_SLAB_USE_DGL()) {
			void *slab_mem;

			// Allocate Tx SLAB Pool in Sysmem
			// Force to 8B alignment.
			slab_mem = MALLOC_ALIGN(dev->osh, mem_sz, 3);
			if (slab_mem == NULL) {
				HWA_ERROR(("%s Tx slab pool items<%u> mem_size<%u> failure\n",
					HWApp, pktpgr->tx_slabpktpool_max, mem_sz));
				OSL_SYS_HALT();
				return;
			}
			ASSERT(ISALIGNED(slab_mem, 8));
			HADDR64_LO_SET(pktpgr->tx_slabpktpool_addr, (uintptr)slab_mem);
		} else if (HWA_PP_SLAB_USE_HME()) {
			// Allocate Tx SLAB Pool in DDR
			pktpgr->tx_slabpktpool_addr = hme_get(HME_USER_PKTPGR, mem_sz);
			if (HADDR64_IS_ZERO(pktpgr->tx_slabpktpool_addr)) {
				HWA_ERROR(("Allocate Tx Slab Pool size %d failed\n", mem_sz));
				OSL_SYS_HALT();
			}
			HWA_ERROR(("Allocated Tx Slab items<%u> mem_size<%u>\n",
				pktpgr->tx_slabpktpool_max, mem_sz));
		} else {
			HWA_ERROR(("HWA_PP_SLAB_ON() but slab mode is 0\n"));
			OSL_SYS_HALT();
		}
	}

	// Setup HDBM availability calculations and watermarks
	// Start with hostpktpool_max - 1 because pktmap_id = 0 is reserved
	// in hwa_pktpgr_host_pool_config() to catch invalid HDBM alloc/free operations
	dev->hbm_avail_sw  = (pktpgr->hostpktpool_max - 1);
#ifdef HWA_QT_TEST
	/* TODO: MAP may not have enough HDBM when RXFIFO is 4K depth in Veloce platform.
	 * Use fake 64K hbm_avail_sw initial value to avoid it be reduced to negative value.
	 */
	dev->hbm_avail_sw  = MAX(dev->hbm_avail_sw, 0xFFFF);
#endif
	// Reserve HDBM packets for the page-in request BM threshold.
	dev->hbm_avail_sw -= HWA_PKTPGR_PAGEIN_REQ_HDBMTH;
	// HDBM threshold for parallel HWA pagemgr / txpost (see HWA_PKTPGR_PARALLEL_HDBM_TH).
	dev->hbm_avail_sw -= HWA_PKTPGR_PARALLEL_HDBM_TH;
	// Reserve HDBM packets which are used for tx/rx/pqp lbufpool.
	dev->hbm_avail_sw -= hwa_pktpgr_lbufpool_hdbm_max_usage(dev);
	// Reserve HDBM packets which are used for non-MLO HWA RX core.
	dev->hbm_avail_sw -= hwa_rxfill_fifo_depth(dev, 0);
	// Reserve extra HDBM packets for HWA RX core rxpost prefetch.
	dev->hbm_avail_sw -= (hwa_rxfill_fifo_depth(dev, 0) >> 3);
#ifdef HWA_MLO_BUILD
	// Note: Core 0 reservation is NOT tracked in hbm_mlo_rxcore_reserved
	// because it's a base system requirement, not MLO-specific

	// Reserve HDBM packets which are used for MLO MAP HWA RX core.
	if ((dev->mlo_enab) && (dev->mlo_role == MLC_ROLE_MAP) &&
		(dev->mlo_total > 1)) {
		uint32 mlo_rx_depth = hwa_rxfill_fifo_depth(dev, 1);
		dev->hbm_avail_sw -= mlo_rx_depth;
		// Track MAP's own MLO RX core reservation for proper cleanup on reconfig
		dev->hbm_mlo_rxcore_reserved[1] = mlo_rx_depth;
	}
#endif

	dev->hbm_avail_low_wtrmrk = dev->hbm_avail_sw;
#ifdef BCM_PTEXTN
	pkttag_extension_preinit(pktpgr);
#endif

	hwa_pktpgr_host_pool_config(pktpgr);
}   // hwa_pktpgr_preinit()

void
hwa_pktpgr_init(hwa_pktpgr_t *pktpgr)
{
	uint32 v32, core;
	hwa_regs_t *regs;
	hwa_dev_t *dev;
	hwa_rx_regs_t *rx_regs;

	HWA_FTRACE(HWApp);

	// Audit pre-conditions
	dev = HWA_DEV(pktpgr);

	// Setup locals
	regs = dev->regs;

	// d11b_offset MUST 8 bytes aligned.
	HWA_ASSERT((ROUNDUP(dev->rxfill.config.d11b_offset, 8) ==
		dev->rxfill.config.d11b_offset));

	FOREACH_ACTIVE_HWA_RX_CORE(dev, core) {
		rx_regs = dev->rx_regs[core];
		// NOTE: These rx registers setting will be reset in rxpath, hwa_pcie.c
		// We need to reconfig it in hwa_pktpgr_init
		v32 = HWA_RD_REG_ADDR(HWApp, &rx_regs->pagein_status);
		// Lbuf Context includes 4 FragInfo's Haddr64. In RxPath, only one fraginfo
		// is needed, and the memory of the remaining three are repurposed for
		// databuffer, allowing larger a 152 Byte databuffer.
		// Set the length same as RXFILL_CTRL1.
		v32 = BCM_CBF(v32, HWA_RX_PAGEIN_STATUS_PP_RXLFRAG_DATA_BUF_LEN)
			| BCM_SBF((dev->rxfill.config.d11b_length / NBU32),
				HWA_RX_PAGEIN_STATUS_PP_RXLFRAG_DATA_BUF_LEN);
		// PP_RXLFRAG_DATA_BUF_OFFSET is used for HWA to DMA data from MAC.
		// rx::rxfill_ctrl1::d11b_offset is used to program MAC descriptor by HWA
		// Set the offset same as RXFILL_CTRL1.
		v32 = BCM_CBF(v32, HWA_RX_PAGEIN_STATUS_PP_RXLFRAG_DATA_BUF_OFFSET)
			| BCM_SBF((dev->rxfill.config.d11b_offset / NBU32),
				HWA_RX_PAGEIN_STATUS_PP_RXLFRAG_DATA_BUF_OFFSET);
		// DMA template. Dongle page and Host page.
		v32 = BCM_CBIT(v32, HWA_RX_PAGEIN_STATUS_TEMPLATE_ADDREXT_H);
		v32 = BCM_CBIT(v32, HWA_RX_PAGEIN_STATUS_TEMPLATE_NOTPCIE_H);
		v32 = BCM_CBIT(v32, HWA_RX_PAGEIN_STATUS_TEMPLATE_COHERENT_H);
		v32 = BCM_CBIT(v32, HWA_RX_PAGEIN_STATUS_TEMPLATE_ADDREXT_D);
		v32 = v32
			| BCM_SBIT(HWA_RX_PAGEIN_STATUS_TEMPLATE_NOTPCIE_D)
			| BCM_SBIT(HWA_RX_PAGEIN_STATUS_TEMPLATE_COHERENT_D)
			| 0U;
		// PairRxLfrag:
		// Control the Resp page_count should be less than the Req page_count
		// in mpdu mode if Req page_count cross PairRxLfrag two pages boundary.
#if defined(HWA_PRX_BUILD)
		if (g_prx_en) {
			v32 |= BCM_SBIT(HWA_RX_PAGEIN_STATUS_PP_MODE_PKT_LESS);
		}
#endif
		HWA_WR_REG_ADDR(HWApp, &rx_regs->pagein_status, v32);

		// pagein_cfg, use default value
		// rx_core::pagein_cfg
		v32 = HWA_RD_REG_ADDR(HWApp, &rx_regs->pagein_cfg);
		// Clear mem_pend_wait_halt.
		v32 = BCM_CBIT(v32, HWA_RX_PAGEIN_CFG_MEM_PEND_WAIT_HALT);
		// Wait dma timeout 15 us.
		v32 = BCM_CBF(v32, HWA_RX_PAGEIN_CFG_DMA_PEND_WAIT)
			| BCM_SBF(15, HWA_RX_PAGEIN_CFG_DMA_PEND_WAIT);
		// Disable the descriptor generation when host page count is low.
		v32 |= BCM_SBIT(HWA_RX_PAGEIN_CFG_PP_LOW_DESC_DIS);
		// Rx0/PAGEIN_CFG/pp_low_h_threshold was used in hdbm arbiter
		// Since the hdbm arbiter is the interface between Pager and all 4*Rx.
		// Only Rx0/PAGEIN_CFG/pp_low_h_threshold is valid.
		if (core == 0) {
			v32 |= BCM_SBF(HWA_PKTPGR_RX_HDBM_LOW_TH,
				HWA_RX_PAGEIN_CFG_PP_LOW_H_THRESHOLD)
				| BCM_SBF(HWA_PKTPGR_RX_DDBM_LOW_TH,
				HWA_RX_PAGEIN_CFG_PP_LOW_THRESHOLD);
		}
		if (HWA_D11B_USE_SPLIT(dev)) {
			// mpdu_mode and split_mode can be 00, 01, or 11
			// 01 is for msdu mode and 11 is for mpdu mode
			v32 |= BCM_SBIT(HWA_RX_PAGEIN_CFG_SPLIT_MODE);
#if defined(HWA_PRX_BUILD)
			if (g_prx_en) {
				v32 |= BCM_SBIT(HWA_RX_PAGEIN_CFG_MPDU_MODE)
					| BCM_SBIT(HWA_RX_PAGEIN_CFG_FRAGINFO_ZERO);
			}
#endif
		}

#if defined(HNDRCH) && defined(HNDRCH_HW)
		if (g_rch_hw_en) {
			/* Enable RCH generation in HWA */
			v32 |= BCM_SBIT(HWA_RX_PAGEIN_CFG_RCH_GEN_EN);
		}
#endif

		HWA_WR_REG_ADDR(HWApp, &rx_regs->pagein_cfg, v32);

		// DBM thresholds for RX descriptor generation and rxp pagein.
		v32 = BCM_SBF(HWA_PKTPGR_RX_HDBM_TH,
			HWA_RX_PAGEIN_TH_PP_HDBM_TH)
			| BCM_SBF(HWA_PKTPGR_RX_DDBM_TH,
			HWA_RX_PAGEIN_TH_PP_DDBM_TH);
		HWA_WR_REG_ADDR(HWApp, &rx_regs->pagein_th, v32);

		// DMA of Multiple pages. (sub-page mechanism)
		// rx::pagein_sub
		// sub-page: set pp_sub_cnt to 7(max), means "8 pages".
		// Enable HW to clear SW state(pkttag) during RX pagein to eliminate
		// manual bzero() calls in RX path.
		v32 = BCM_SBF(HWA_PKTPGR_PP_SUB_CNT_MAX, HWA_RX_PAGEIN_SUB_PP_SUB_CNT)
			| BCM_SBIT(HWA_RX_PAGEIN_SUB_PP_SUB_EN)
			| BCM_SBIT(HWA_RX_PAGEIN_SUB_SW_STATE_CLEAR);
		HWA_WR_REG_ADDR(HWApp, &rx_regs->pagein_sub, v32);

		// Only config once for core 0.
		if (core == 0) {
			// top::dmawrctrl
#ifdef HWA_MLO_BUILD
			v32 = BCM_SBF(11, HWA_TOP_DMAWRCTRL_DMAWRMAX);
#else
			v32 = BCM_SBF(7, HWA_TOP_DMAWRCTRL_DMAWRMAX);
#endif
			HWA_WR_REG_NAME(HWApp, regs, top, dmawrctrl, v32);
		}

		v32 = BCM_SBF(HWA_PKTPGR_D11BDEST_TH0,
		              HWA_RX_D11BDEST_THRESHOLD_L1L0_PP_D11THRESHOLD_L0)
		    | BCM_SBF(HWA_PKTPGR_D11BDEST_TH1,
		              HWA_RX_D11BDEST_THRESHOLD_L1L0_PP_D11THRESHOLD_L1);
		HWA_WR_REG_ADDR(HWApp, &rx_regs->d11bdest_threshold_l1l0, v32);
		v32 = BCM_SBF(HWA_PKTPGR_D11BDEST_TH2,
		              HWA_RX_D11BDEST_THRESHOLD_L2_PP_D11THRESHOLD_L2);
		HWA_WR_REG_ADDR(HWApp, &rx_regs->d11bdest_threshold_l2, v32);

		// The max depth of free_rph prefifo(pre_frph_max) is 4.
		v32 = HWA_RD_REG_ADDR(HWA1a, &rx_regs->pagein_alloc_status);
		v32 = BCM_CBF(v32, HWA_RX_PAGEIN_ALLOC_STATUS_PRE_FRPH_MAX);
		v32 |= BCM_SBF(HWA_PRE_FREE_RPH_MAX, HWA_RX_PAGEIN_ALLOC_STATUS_PRE_FRPH_MAX);
		HWA_WR_REG_ADDR(HWA1b, &rx_regs->pagein_alloc_status, v32);
	}

	if (HWAREV_IS(dev->corerev, 137)) {
		v32 = HWA_RD_REG_NAME(HWApp, regs, top, clkctlstatus);
		v32 |= BCM_SBIT(HWA_TOP_CLKCTLSTATUS_HWACLOCKREQ);
		HWA_WR_REG_NAME(HWApp, regs, top, clkctlstatus, v32);
	}

	// Clear PageOut req ring stop bit which may set in hwa_txfifo_disable_prep
	hwa_pktpgr_req_ring_start(dev, "PageOutReq", hwa_pktpgr_pageout_req_ring);
	HWA_INFO(("%s: Start PageOut Req\n", __FUNCTION__));

	/* Register tx status page in function */
	wlc_spp_pgi_register(dev->wlc, SPP_SCHED_SRC_TXS,
		hwa_txstat_pgi, dev);
	/* Register rx processing  page in function */
	wlc_spp_pgi_register(dev->wlc, SPP_SCHED_SRC_RXP,
		hwa_rxp_pgi, dev);
	/* Register page mgr pull  page in function */
	wlc_spp_pgi_register(dev->wlc, SPP_SCHED_SRC_PMP,
		hwa_pagemgr_pgi, dev);

	// pktpgr::pagein_intstatus are read only for
	// second level error handling.  The mask setting is
	// merged in HWA_PKTPGR_INT_MASK
	// NOTE: We don't turn on ERROR bits in common::pageintstatus

	/* Enable HWA PktPgr main interrupt handler */
	hwa_intr_enable(dev->osh, HWA_INTR_MAIN, HWA_COMMON_INTSTATUS_PACKET_PAGER_INTR_MASK);

	/* Enable and enable HWA PktPgr page interrupt handlers */
	hwa_intr_enable(dev->osh, HWA_INTR_PAGE, HWA_PKTPGR_INT_MASK);

}   // hwa_pktpgr_init()

void // HWApp: Deinit PktPgr block
hwa_pktpgr_deinit(hwa_pktpgr_t *pktpgr)
{
#ifdef HWA_FATAL_REINIT_BUILD
	hwa_dev_t *dev;

	dev = HWA_DEV(pktpgr);

	/* On fatal reinit, reset SPP TXP/TXS/RXP and HWA-internal RX pagein
	 * inflight counters now that hwa_resource_reclaim() has fully drained
	 * all queues.  Page-in responses will never arrive so the counters
	 * must be cleared before SPP is restarted.
	 *
	 * Any RX request whose request-ring slot never got individually
	 * invalidated or accounted for (see hwa_pktpgr_req_ring_invalid_req()
	 * and hwa_pktpgr_fatal_error()) is left with a stale non-zero residual
	 * at this point; reset it outright now that the whole reclaim
	 * sequence -- including any genuinely in-flight RX responses that
	 * arrived and were accounted for normally -- has completed.
	 */
	if (dev->fatal_reinit) {
		wlc_spp_fatal_reset_inflight(dev->wlc);

		pktpgr->pgi_rxpkt_tot.req = 0;
		pktpgr->pgi_rxpkt_tot.in_transit = 0;
#ifdef HWA_MLO_BUILD
		{
			uint32 _core;

			for (_core = 0; _core < HWA_RX_CORES_MAX; _core++) {
				pktpgr->pgi_rxpkt[_core].req = 0;
				pktpgr->pgi_rxpkt[_core].in_transit = 0;
			}
		}
#endif /* HWA_MLO_BUILD */
	}
#endif /* HWA_FATAL_REINIT_BUILD */
}   // hwa_pktpgr_deinit()

/**
 * +--------------------------------------------------------------------------+
 *  HWAPP DBM Management Function
 * +--------------------------------------------------------------------------+
 */
#ifdef HWA_PKTPGR_DBM_AUDIT_ENABLED

/* Audits DDBM */
static inline void
_hwa_ddbm_audit(hwa_pktpgr_t *pktpgr, uint32 bufidx, bool dir_tx, const bool alloc,
	const char *func, uint32 line)
{
	if (bufidx >= pktpgr->dnglpktpool_max) {
		HWA_ERROR(("%s(%d): Invalid DDBM bufidx<%d>, %s\n", func, line,
			bufidx, alloc ? "alloc" : "free"));
		return;
	}

	if (alloc) {
		if (!bcm_mwbmap_isfree(pktpgr->ddbm_map, bufidx)) {
			HWA_ERROR(("%s(%d): Get duplicate DDBM<%d>\n", func, line,
				bufidx));
			HWA_ERROR(("    Last access is %s(%d)\n",
				pktpgr->ddbm_func[bufidx], pktpgr->ddbm_line[bufidx]));
			pktpgr->ddbm_err_alloc++;
			hwa_pktpgr_dump_and_halt(pktpgr, hwa_pktpgr_pagemgr_req_ring,
				TRUE, FALSE);
			return;
		}
		bcm_mwbmap_force(pktpgr->ddbm_map, bufidx);
	} else {
		if (bcm_mwbmap_isfree(pktpgr->ddbm_map, bufidx)) {
			HWA_ERROR(("%s(%d): Double free DDBM<%d>\n", func, line,
				bufidx));
			HWA_ERROR(("    Last access is %s(%d)\n",
				pktpgr->ddbm_func[bufidx], pktpgr->ddbm_line[bufidx]));
			pktpgr->ddbm_err_free++;
			hwa_pktpgr_dump_and_halt(pktpgr, hwa_pktpgr_pagemgr_req_ring,
				TRUE, FALSE);
			return;
		}
		bcm_mwbmap_free(pktpgr->ddbm_map, bufidx);
	}

	// Save last access
	pktpgr->ddbm_func[bufidx] = func;
	pktpgr->ddbm_line[bufidx] = (uint16)line;
} // _hwa_ddbm_audit

/* Audit HDBM */
static inline void
_hwa_hdbm_audit(hwa_pktpgr_t *pktpgr, uint32 pkt_mapid, bool dir_tx, const bool alloc,
	const char *func, uint32 line)
{
	if (pkt_mapid >= pktpgr->hostpktpool_max) {
		HWA_ERROR(("%s(%d): Invalid HDBM bufidx<%d>, %s\n", func, line,
			pkt_mapid, alloc ? "alloc" : "free"));
		return;
	}

	if (alloc) {
		if (!bcm_mwbmap_isfree(pktpgr->hdbm_map, pkt_mapid)) {
			HWA_ERROR(("%s(%d): Get duplicate HDBM<%d>\n", func, line,
				pkt_mapid));
			HWA_ERROR(("    Last access is %s(%d)\n",
				pktpgr->hdbm_func[pkt_mapid], pktpgr->hdbm_line[pkt_mapid]));
			pktpgr->hdbm_err_alloc++;

			hwa_pktpgr_dump_and_halt(pktpgr, hwa_pktpgr_pagemgr_req_ring,
				TRUE, FALSE);

			return;
		}
		bcm_mwbmap_force(pktpgr->hdbm_map, pkt_mapid);
	} else {
		// pkt_mapid = 0 is reserved to detect invalid HDBM alloc/free,
		// so driver should not free it.
		ASSERT(pkt_mapid);

		if (bcm_mwbmap_isfree(pktpgr->hdbm_map, pkt_mapid)) {
			HWA_ERROR(("%s(%d): Double free HDBM<%d>\n", func, line,
				pkt_mapid));
			HWA_ERROR(("    Last access is %s(%d)\n",
				pktpgr->hdbm_func[pkt_mapid], pktpgr->hdbm_line[pkt_mapid]));
			pktpgr->hdbm_err_free++;
			hwa_pktpgr_dump_and_halt(pktpgr, hwa_pktpgr_pagemgr_req_ring,
				TRUE, FALSE);
			return;
		}
		bcm_mwbmap_free(pktpgr->hdbm_map, pkt_mapid);
	}

	//Save last access
	pktpgr->hdbm_func[pkt_mapid] = func;
	pktpgr->hdbm_line[pkt_mapid] = (uint16)line;
} // _hwa_hdbm_audit

void
_hwa_dbm_idx_audit(struct hwa_dev *dev, uint32 dbm_idx, bool dir_tx,
	uint32 type, const bool alloc, const char *func, uint32 line)
{
	if (type == DBM_AUDIT_DDBM) {
		// DDBM audit
		_hwa_ddbm_audit(&dev->pktpgr, dbm_idx, dir_tx, alloc, func, line);
	} else {
		// HDBM audit
		_hwa_hdbm_audit(&dev->pktpgr, dbm_idx, dir_tx, alloc, func, line);
	}
}

/* Audits the DBM buffer id between HWA and SW */
void
_hwa_pktpgr_dbm_audit(struct hwa_dev *dev, void *dbm, bool dir_tx,
	uint32 type, const bool alloc, const char *func, uint32 line)
{
	uint32 bufidx, pkt_mapid;
	hwa_pktpgr_t *pktpgr;

	// Setup locals
	pktpgr = &dev->pktpgr;

	// Audit parameters and pre-conditions
	HWA_ASSERT(dbm != NULL);
	pkt_mapid = PKTMAPID(dbm);
	bufidx = HWA_TABLE_INDX(hwa_pp_lbuf_t, pktpgr->dnglpktpool_mem, dbm);

	// DDBM: align at size of hwa_pp_lbuf_t
	HWA_ASSERT((((uintptr)dbm - HWA_PTR2UINT(
		pktpgr->dnglpktpool_mem)) % sizeof(hwa_pp_lbuf_t)) == 0);

	// DDBM audit
	if (type & DBM_AUDIT_DDBM) {
		_hwa_ddbm_audit(pktpgr, bufidx, dir_tx, alloc, func, line);
	}

	if (type & DBM_AUDIT_HDBM) {
		// HDBM audit
		_hwa_hdbm_audit(pktpgr, pkt_mapid, dir_tx, alloc, func, line);
	}
} // hwa_pktpgr_dbm_audit

void
hwa_pktpgr_dbm_audit_dump(hwa_pktpgr_t *pktpgr, uint32 type)
{
	uint32 i, count, total;
	uint32 err_alloc, err_free;
	struct bcm_mwbmap *dbm_map;
	char *who;

	if (type == DBM_AUDIT_DDBM) {
		who = "DDBM";
		dbm_map = pktpgr->ddbm_map;
		total = pktpgr->dnglpktpool_max;
		err_alloc = pktpgr->ddbm_err_alloc;
		err_free = pktpgr->ddbm_err_free;
	} else {
		who = "HDBM";
		dbm_map = pktpgr->hdbm_map;
		total = pktpgr->hostpktpool_max;
		err_alloc = pktpgr->hdbm_err_alloc;
		err_free = pktpgr->hdbm_err_free;
	}

	// Always -1, because the bufidx can be zero.
	count = 0;
	for (i = 1; i <= total; i++) {
		if (!bcm_mwbmap_isfree(dbm_map, i)) {
			if (type == DBM_AUDIT_DDBM) {
				HWA_PRINT("[%4d] by %s(%d)\n", i - 1, pktpgr->ddbm_func[i],
					pktpgr->ddbm_line[i]);
			} else {
				HWA_PRINT("[%4d] by %s(%d)\n", i - 1, pktpgr->hdbm_func[i],
					pktpgr->hdbm_line[i]);

			}
			count++;
		}
	}
	HWA_PRINT("Total %d %s in SW. err alloc<%d> free<%d>\n\n",
		count, who, err_alloc, err_free);
}
#endif /* HWA_PKTPGR_DBM_AUDIT_ENABLED */

void
hwa_hdbm_dump(hwa_dev_t *dev, uint32 pktmap_id, uint32 offset, uint32 size)
{
	hwa_pktpgr_t *pktpgr;
	uint64 haddr_u64;

	// Setup locals
	pktpgr = &dev->pktpgr;

	HADDR64_TO_U64(pktpgr->hostpktpool_haddr64, haddr_u64);
	haddr_u64 += (uint64)pktmap_id * sizeof(hwa_pp_lbuf_t);
	haddr_u64 += offset;

	/* Print Host contents using sbtopcie print service */
	sbtopcie_print(haddr_u64, size);
}

static INLINE int // Ring base, free a buffer to HDBM or DDBM base on its pkt_mapid/buf_idx
hwa_pktpgr_dbm_free_fast(hwa_dev_t *dev, hwa_dbm_instance_t dbm_instance,
	uint16 buf_idx, void* tx_pkt, const char *func, uint32 line)
{
	int trans_id, req_loop;
	hwa_pktpgr_t *pktpgr;
	hwa_pp_freedbm_req_t req;
	bool txp_frag, txs_frag;

	HWA_FTRACE(HWApp);

	// Setup locals
	pktpgr = &dev->pktpgr;
	txp_frag = (tx_pkt) ? (PKTISTXPFRAG(dev->osh, tx_pkt)) : FALSE;
	txs_frag = (tx_pkt) ? (PKTISTXSFRAG(dev->osh, tx_pkt)) : FALSE;

	// Audit pre-conditions
	HWA_AUDIT_DEV(dev);
	HWA_ASSERT(buf_idx < pktpgr->hostpktpool_max);
	BCM_REFERENCE(pktpgr);

	HWA_TRACE(("%s DBM<%d> free buf_idx<%u>\n", HWApp, dbm_instance, buf_idx));

	req.trans        = (dbm_instance == HWA_HDBM) ?
		HWA_PP_PAGEMGR_FREE_HDBM : HWA_PP_PAGEMGR_FREE_DDBM;
	req.pkt_count    = 1;
	// buf_idx is pkt_mapid for HDBM. buf_idx is dbm index for DDBM
	req.pkt_mapid[0] = buf_idx;

	req_loop = HWA_LOOPCNT;

#if defined(HWA_PKTPGR_DBM_AUDIT_ENABLED)
	if (dbm_instance == HWA_HDBM)
		_hwa_hdbm_audit(pktpgr, buf_idx, (tx_pkt != NULL), DBM_AUDIT_FREE, func, line);
	else
		_hwa_ddbm_audit(pktpgr, buf_idx, (tx_pkt != NULL), DBM_AUDIT_FREE, func, line);
#endif

req_again:
	trans_id = hwa_pktpgr_request(dev, hwa_pktpgr_freepkt_req_ring, &req);
	if (trans_id == HWA_FAILURE) {
		if (--req_loop > 0) {
			OSL_DELAY(10);
			goto req_again;
		}
		HWA_ERROR((">>PAGEMGR::REQ FREE_%s failure: buf_idx<%u>\n",
			(dbm_instance == HWA_HDBM) ? "HDBM" : "DDBM", buf_idx));
		HWA_ASSERT(0);
		return HWA_FAILURE;
	}

	if (dbm_instance == HWA_DDBM) {
		if (tx_pkt) {
			if (txp_frag) {
				wlc_spp_sched_ctr_decr(dev->wlc, SPP_SCHED_SRC_TXP_LOCAL,
					SPP_CTR_ACTIVE, 1);
			} else if (txs_frag) {
				wlc_spp_sched_ctr_decr(dev->wlc, SPP_SCHED_SRC_TXS,
					SPP_CTR_ACTIVE, 1);
			}
		} else {
			wlc_spp_sched_ctr_decr(dev->wlc, SPP_SCHED_SRC_RXP,
				SPP_CTR_ACTIVE, 1);
		}
	}

	HWA_PP_DBG(HWA_PP_DBG_MGR_TX, "  >>PAGEMGR::REQ FREE_%s      : buf_idx<%u> "
		"==FREE_%s-REQ(%d), no rsp ==>\n\n", (dbm_instance == HWA_HDBM) ? "HDBM" : "DDBM",
		buf_idx, (dbm_instance == HWA_HDBM) ? "HDBM" : "DDBM", trans_id);

	return HWA_SUCCESS;
} // hwa_pktpgr_dbm_free_fast

static INLINE int // Register base, allocate a buffer to HDBM or DDBM base on its buf_idx
__hwa_pktpgr_hdbm_alloc(hwa_dev_t *dev, bool tx,
	const char *func, uint32 line)
{
	int index;
	uint32 u32, status;
	hwa_pktpgr_t *pktpgr;
	hwa_pager_regs_t *pager_regs;

	HWA_FTRACE(HWApp);

	// Audit pre-conditions
	HWA_AUDIT_DEV(dev);

	// Setup locals
	pktpgr = &dev->pktpgr;
	pager_regs = &dev->regs->pager;

	BCM_REFERENCE(pktpgr);

	u32 = HWA_RD_REG_ADDR(HWApp, &pager_regs->hostpktpool.alloc_index);
	status = BCM_GBF(u32, HWA_PAGER_PP_HOSTPKTPOOL_ALLOC_INDEX_PPHDALLOCSTS);

	if (status == HWA_BM_SUCCESS_SW) {
		index = BCM_GBF(u32, HWA_PAGER_PP_HOSTPKTPOOL_ALLOC_INDEX_PPHDALLOCIDX);
		HWA_ASSERT(index < pktpgr->hostpktpool_max);
		HWA_TRACE(("HDBM alloc @ index<%u>\n", index));
#if defined(HWA_PKTPGR_DBM_AUDIT_ENABLED)
		_hwa_hdbm_audit(pktpgr, index, tx, DBM_AUDIT_ALLOC, func, line);
#endif

		return index;
	}

	HWA_WARN(("%s hostpktpool alloc failure\n", HWAbm));

	return HWA_FAILURE;
} // __hwa_pktpgr_hdbm_alloc

static INLINE int // Register base, free a buffer to HDBM or DDBM base on its buf_idx
__hwa_pktpgr_dbm_free(hwa_dev_t *dev, hwa_dbm_instance_t dbm_instance, uint16 buf_idx, void* tx_pkt,
	const char *func, uint32 line)
{
	uint32 u32, status, loopcnt;
	hwa_pktpgr_t *pktpgr;
	hwa_pager_regs_t *pager_regs;
	bool txp_frag, txs_frag;

	HWA_FTRACE(HWApp);

#ifndef HWA_QT_TEST
	// In order to catch the HDBM free error report by HWA,
	// disable register base dbm free.
	// Only QT platform has provided IOV_HWA_HDBM_DEL iovar to free
	// dbm through register base.
	HWA_ASSERT(0);
#endif

	// Audit pre-conditions
	HWA_AUDIT_DEV(dev);
	BCM_REFERENCE(pktpgr);

	// Setup locals
	pager_regs = &dev->regs->pager;
	pktpgr = &dev->pktpgr;
	txp_frag = (tx_pkt) ? (PKTISTXPFRAG(dev->osh, tx_pkt)) : FALSE;
	txs_frag = (tx_pkt) ? (PKTISTXSFRAG(dev->osh, tx_pkt)) : FALSE;

	HWA_TRACE(("%s DBM<%d> free buf_idx<%u>\n", HWApp, dbm_instance, buf_idx));

#if defined(HWA_PKTPGR_DBM_AUDIT_ENABLED)
	if (dbm_instance == HWA_HDBM)
		_hwa_hdbm_audit(pktpgr, buf_idx, (tx_pkt != NULL), DBM_AUDIT_FREE, func, line);
	else
		_hwa_ddbm_audit(pktpgr, buf_idx, (tx_pkt != NULL), DBM_AUDIT_FREE, func, line);
#endif

	if (dbm_instance == HWA_HDBM) {
		HWA_ASSERT(buf_idx < pktpgr->hostpktpool_max);
		u32 = BCM_SBF(buf_idx, HWA_PAGER_PP_HOSTPKTPOOL_DEALLOC_INDEX_PPHDDEALLOCIDX);
		HWA_WR_REG_ADDR(HWApp, &pager_regs->hostpktpool.dealloc_index, u32);
	} else { // DDBM
		HWA_ASSERT(buf_idx < pktpgr->dnglpktpool_max);
		u32 = BCM_SBF(buf_idx, HWA_PAGER_PP_DNGLPKTPOOL_DEALLOC_INDEX_PPDDDEALLOCIDX);
		HWA_WR_REG_ADDR(HWApp, &pager_regs->dnglpktpool.dealloc_index, u32);
	}

	for (loopcnt = 0; loopcnt < HWA_BM_LOOPCNT; loopcnt++) {
		if (dbm_instance == HWA_HDBM) {
			u32 = HWA_RD_REG_ADDR(HWApp, &pager_regs->hostpktpool.dealloc_status);
			status = BCM_GBF(u32,
				HWA_PAGER_PP_HOSTPKTPOOL_DEALLOC_STATUS_PPHDDEALLOCSTS);
		} else {
			u32 = HWA_RD_REG_ADDR(HWApp, &pager_regs->dnglpktpool.dealloc_status);
			status = BCM_GBF(u32,
				HWA_PAGER_PP_DNGLPKTPOOL_DEALLOC_STATUS_PPDDDEALLOCSTS);
		}

		// WAR for HWA2.x
		if (status == HWA_BM_SUCCESS_SW) {
			if (dbm_instance == HWA_DDBM) {
				if (tx_pkt) {
					if (txp_frag) {
						wlc_spp_sched_ctr_decr(dev->wlc,
							SPP_SCHED_SRC_TXP_LOCAL,
							SPP_CTR_ACTIVE, 1);
					} else if (txs_frag) {
						wlc_spp_sched_ctr_decr(dev->wlc, SPP_SCHED_SRC_TXS,
							SPP_CTR_ACTIVE, 1);
					}
				} else {
					wlc_spp_sched_ctr_decr(dev->wlc, SPP_SCHED_SRC_RXP,
						SPP_CTR_ACTIVE, 1);
				}
			}
			return HWA_SUCCESS;
		}

		if (status & HWA_BM_DONEBIT) {
			HWA_ASSERT(status == HWA_BM_SUCCESS);
			if (dbm_instance == HWA_DDBM) {
				if (tx_pkt) {
					if (txp_frag) {
						wlc_spp_sched_ctr_decr(dev->wlc,
							SPP_SCHED_SRC_TXP_LOCAL,
							SPP_CTR_ACTIVE, 1);
					} else if (txs_frag) {
						wlc_spp_sched_ctr_decr(dev->wlc, SPP_SCHED_SRC_TXS,
							SPP_CTR_ACTIVE, 1);
					}
				} else {
					wlc_spp_sched_ctr_decr(dev->wlc, SPP_SCHED_SRC_RXP,
						SPP_CTR_ACTIVE, 1);
				}
			}
			return HWA_SUCCESS;
		}
	}

	HWA_WARN(("%s DBM<%d> free failure\n", HWApp, dbm_instance));

	HWA_ASSERT(0);

	return HWA_FAILURE;
} // hwa_pktpgr_dbm_free

int // Free a buffer to HDBM or DDBM base on its pkt_mapid/buf_idx
_hwa_pktpgr_hdbm_alloc(hwa_dev_t *dev, bool tx, const char *func, uint32 line)
{
	int ret = HWA_SUCCESS;

	// Audit pre-conditions
	HWA_AUDIT_DEV(dev);

	ret = __hwa_pktpgr_hdbm_alloc(dev, tx, func, line);

	return ret;
}

int // Free a buffer to HDBM or DDBM base on its pkt_mapid/buf_idx
_hwa_pktpgr_hdbm_free(hwa_dev_t *dev, uint16 buf_idx, bool tx,
	const char *func, uint32 line)
{
	int ret = HWA_SUCCESS;

	// Audit pre-conditions
	HWA_AUDIT_DEV(dev);

	ret = __hwa_pktpgr_dbm_free(dev, HWA_HDBM, buf_idx, NULL, func, line);

	return ret;
}

int // Free a buffer to HDBM or DDBM base on its pkt_mapid/buf_idx
_hwa_pktpgr_dbm_free(hwa_dev_t *dev, hwa_dbm_instance_t dbm_instance, uint16 buf_idx, void* tx_pkt,
	const char *func, uint32 line)
{
	int ret = HWA_SUCCESS;

	// Audit pre-conditions
	HWA_AUDIT_DEV(dev);

	// buf_idx is pkt_mapid for HDBM. buf_idx is dbm index for DDBM
	ret = hwa_pktpgr_dbm_free_fast(dev, dbm_instance, buf_idx, tx_pkt, func, line);

	return ret;
}

static uint16 // Get available count of HDBM or DDBM
hwa_pktpgr_dbm_availcnt(hwa_dev_t *dev, hwa_dbm_instance_t dbm_instance)
{
	uint16 availcnt;
	uint32 u32;
	hwa_pager_regs_t *pager_regs;

	HWA_FTRACE(HWApp);

	// Audit pre-conditions
	HWA_AUDIT_DEV(dev);

	// Setup locals
	pager_regs = &dev->regs->pager;
	availcnt = 0;

	if (dbm_instance == HWA_DDBM) {
		u32 = HWA_RD_REG_ADDR(HWApp, &pager_regs->dnglpktpool.ctrl);
		availcnt = BCM_GBF(u32, HWA_PAGER_PP_DNGLPKTPOOL_CTRL_PPDDAVAILCNT);
		if (availcnt > HWA_PKTPGR_PAGEIN_REQ_DDBMTH)
			availcnt -= HWA_PKTPGR_PAGEIN_REQ_DDBMTH;
		else
			availcnt = 0;
	} else { // HDBM
		u32 = HWA_RD_REG_ADDR(HWApp, &pager_regs->hostpktpool.ctrl);
		availcnt = BCM_GBF(u32, HWA_PAGER_PP_HOSTPKTPOOL_CTRL_PPHDAVAILCNT);
		if (availcnt > HWA_PKTPGR_PAGEIN_REQ_HDBMTH)
			availcnt -= HWA_PKTPGR_PAGEIN_REQ_HDBMTH;
		else
			availcnt = 0;
	}

	return availcnt;
}

uint16
hwa_pktpgr_hdbm_availcnt(hwa_dev_t *dev)
{
	return hwa_pktpgr_dbm_availcnt(dev, HWA_HDBM);
}

void
hwa_pktpgr_print_pooluse(hwa_dev_t *dev)
{
	uint32 mem_sz;
	hwa_pktpgr_t *pktpgr = &dev->pktpgr;

	mem_sz = sizeof(hwa_pp_lbuf_t) * pktpgr->dnglpktpool_max;

	HWA_PRINT("\tIn use HDBM %d(%d) DDBM %d:(%d)(%dK)\n",
		pktpgr->hostpktpool_max, hwa_pktpgr_dbm_availcnt(dev, HWA_HDBM),
		pktpgr->dnglpktpool_max, hwa_pktpgr_dbm_availcnt(dev, HWA_DDBM),
		KB(mem_sz));
}

uint16 // Get DDBM max size
hwa_pktpgr_ddbm_max(struct hwa_dev *dev)
{
	hwa_pktpgr_t *pktpgr;

	HWA_FTRACE(HWApp);
	HWA_AUDIT_DEV(dev);

	// Setup locals
	pktpgr = &dev->pktpgr;

	return pktpgr->dnglpktpool_max;
}

uint16 // Get HDBM max size
hwa_pktpgr_hdbm_max(struct hwa_dev *dev)
{
	hwa_pktpgr_t *pktpgr;

	HWA_FTRACE(HWApp);
	HWA_AUDIT_DEV(dev);

	// Setup locals
	pktpgr = &dev->pktpgr;

	return pktpgr->hostpktpool_max;
}

uint16 // Calculate the HDBM max usage for lbufpool
hwa_pktpgr_lbufpool_hdbm_max_usage(struct hwa_dev *dev)
{
	hwa_pktpgr_t *pktpgr;
	uint16 lbufpool_hdbm_max;

	HWA_FTRACE(HWApp);
	HWA_AUDIT_DEV(dev);

	// Setup locals
	pktpgr = &dev->pktpgr;

	lbufpool_hdbm_max = pktpgr->txlbufpool.max_pkts + pktpgr->rxlbufpool.max_pkts;
#if defined(HNDPQP) && !defined(HWA_PKTPGR_PQP)
	lbufpool_hdbm_max += pktpgr->pqplbufpool.max_pkts;
#endif

	return lbufpool_hdbm_max;
}

/**
 * +--------------------------------------------------------------------------+
 *  HWAPP Debug Dump Function
 * +--------------------------------------------------------------------------+
 */

static const char *
BCMPAGEABLEFN(hwa_pktpgr_pagein_cmd_str)(uint8 cmd)
{
	switch (cmd) {
	case HWA_PP_PAGEIN_RXPROCESS:         return "RXPROCESS";
	case HWA_PP_PAGEIN_TXSTATUS:          return "TXSTATUS";
	case HWA_PP_PAGEIN_TXPOST_WITEMS:     return "TXPOST_WITEMS";
	case HWA_PP_PAGEIN_TXPOST_OCTETS:     return "TXPOST_OCTETS";
	case HWA_PP_PAGEIN_TXPOST_WITEMS_FRC: return "TXPOST_WITEMS_FRC";
	case HWA_PP_PAGEIN_TXPOST_OCTETS_FRC: return "TXPOST_OCTETS_FRC";
	case HWA_PP_PAGEIN_MAP_RXP:           return "MAP_RXP";
	case HWA_PP_PAGEIN_AAP1_RXP:          return "AAP1_RXP";
	case HWA_PP_PAGEIN_AAP2_RXP:          return "AAP2_RXP";
	case HWA_PP_PAGEIN_AAP3_RXP:          return "AAP3_RXP";
	case HWA_PP_PAGEIN_PAIRRXPROCESS:     return "PAIRRXPROCESS";
	case HWA_PP_PAGEIN_MAP_PAIRRXP:       return "MAP_PAIRRXP";
	case HWA_PP_PAGEIN_AAP1_PAIRRXP:      return "AAP1_PAIRRXP";
	case HWA_PP_PAGEIN_AAP2_PAIRRXP:      return "AAP2_PAIRRXP";
	default:                              return "UNKNOWN";
	}
}

#if defined(BCMDBG) || defined(HWA_DUMP)
void // Dump all SW and HWA Packet Pager state
BCMPAGEABLEFN(hwa_pktpgr_dump)(hwa_pktpgr_t *pktpgr, struct bcmstrbuf *b,
                bool verbose, bool dump_regs, uint8 *fifo_bitmap)
{
	hwa_dev_t *dev;
	hwa_fastdma_t *fastdma;

	HWA_BPRINT(b, "pktpgr dump\n");

	if (pktpgr == (hwa_pktpgr_t*)NULL)
		return;

	// Setup locals
	dev = HWA_DEV(pktpgr);
	fastdma = &dev->fastdma;

	// FastDMA
	HWA_BPRINT(b, "%s fastdma channels[%u] burstlen[%u:%u:%u:%u",
			HWA00, fastdma->channels_max,
			fastdma->burst_length[HWA_FASTDMA_CHANNEL0].tx,
			fastdma->burst_length[HWA_FASTDMA_CHANNEL0].rx,
			fastdma->burst_length[HWA_FASTDMA_CHANNEL1].tx,
			fastdma->burst_length[HWA_FASTDMA_CHANNEL1].rx);
	HWA_BPRINT(b, ":%u:%u",
			fastdma->burst_length[HWA_FASTDMA_CHANNEL2].tx,
			fastdma->burst_length[HWA_FASTDMA_CHANNEL2].rx);
	HWA_BPRINT(b, ":%u] %s", fastdma->burst_length_max,
		fastdma->enabled ? "ENABLED" : "DISABLED");

	// Module enable
	HWA_BPRINT(b, " module_enable<0x%x>\n",
		HWA_RD_REG_NAME(HWA00, dev->regs, common, module_enable));

	if (dev->up) {
		HWA_BPRINT(b, "%s hwa_macif_ctl<0x%x>\n", HWA00, dev->mac_regs ?
			HWA_RD_REG16_ADDR(HWA3b, &dev->mac_regs->hwa_macif_ctl) : 0);
	}

	// Rings
	hwa_ring_dump(&pktpgr->pagein_req_ring, b, "+ pagein_req");
	hwa_ring_dump(&pktpgr->pagein_rsp_ring, b, "+ pagein_rsp");
	hwa_ring_dump(&pktpgr->pageout_req_ring, b, "+ pageout_req");
	hwa_ring_dump(&pktpgr->pageout_rsp_ring, b, "+ pageout_rsp");
	hwa_ring_dump(&pktpgr->pagemgr_req_ring, b, "+ pagemgr_req");
	hwa_ring_dump(&pktpgr->pagemgr_rsp_ring, b, "+ pagemgr_rsp");
	hwa_ring_dump(&pktpgr->freepkt_req_ring, b, "+ freepkt_req");
	hwa_ring_dump(&pktpgr->freerph_req_ring, b, "+ freerph_req");
#ifdef HWA_PKTPGR_DISPATCH_MODE
	hwa_ring_dump(&pktpgr->pagerxp_rsp_ring, b, "+ pagerxp_rsp");
	hwa_ring_dump(&pktpgr->pagetxs_rsp_ring, b, "+ pagetxs_rsp");
#endif

	// Table of Host and Dongle Packet Pool context
	HWA_BPRINT(b, "+ HDBM<0x%x_%x> max<%u> avail<%u>\n",
		HADDR64_HI(pktpgr->hostpktpool_haddr64),
		HADDR64_LO(pktpgr->hostpktpool_haddr64),
		pktpgr->hostpktpool_max,
		hwa_pktpgr_dbm_availcnt(dev, HWA_HDBM));
	HWA_BPRINT(b, "+ DDBM<0x%p> max<%u> avail<H:%u S:%u> ",
		pktpgr->dnglpktpool_mem, pktpgr->dnglpktpool_max,
		hwa_pktpgr_dbm_availcnt(dev, HWA_DDBM),
		wlc_spp_ddbm_avail(dev->wlc));
	HWA_BPRINT(b, "inflight<%u T:%u R:%u> active<%u T:%u R:%u>\n",
		wlc_spp_ddbm_inflight(dev->wlc),
		(wlc_spp_src_inflight_cnt(dev->wlc, SPP_SCHED_SRC_TXP_LOCAL) +
		wlc_spp_src_inflight_cnt(dev->wlc, SPP_SCHED_SRC_TXS)),
		wlc_spp_src_inflight_cnt(dev->wlc, SPP_SCHED_SRC_RXP),
		wlc_spp_ddbm_active(dev->wlc),
		(wlc_spp_src_active_cnt(dev->wlc, SPP_SCHED_SRC_TXP_LOCAL) +
		wlc_spp_src_active_cnt(dev->wlc, SPP_SCHED_SRC_TXS)),
		wlc_spp_src_active_cnt(dev->wlc, SPP_SCHED_SRC_RXP));

#if defined(WLTEST) || defined(HWA_DUMP)
	if (dump_regs)
		hwa_pktpgr_regs_dump(pktpgr, b);
#endif

	if (verbose == TRUE) {
		int idx, count;
		uint32 u32;
		uint32 core;
		hwa_rxfill_t *rxfill;
		hwa_rx_regs_t *rx_regs;
		hwa_pp_rxlbufpool_t *lbufpool;

#ifdef HWA_QT_TEST
		lbufpool = &pktpgr->rxpktpool;
		HWA_BPRINT(b, "+ rxpktpool: head<0x%p> tail<0x%p> avail<%u> "
			"n_pkts<%u> trans_id<%u>\n", lbufpool->pkt_head,
			lbufpool->pkt_tail, lbufpool->avail, lbufpool->n_pkts,
			lbufpool->trans_id);
		lbufpool = &pktpgr->txpktpool;
		HWA_BPRINT(b, "+ txpktpool: head<0x%p> tail<0x%p> avail<%u> "
			"n_pkts<%u> trans_id<%u>\n", lbufpool->pkt_head,
			lbufpool->pkt_tail, lbufpool->avail, lbufpool->n_pkts,
			lbufpool->trans_id);
#endif

		// SW maintain variables.
		lbufpool = &pktpgr->rxlbufpool;
		HWA_BPRINT(b, "+ rxlbufpool: head<0x%p> tail<0x%p> avail<%u> "
			"n_pkts<%u> trans_id<%u>\n", lbufpool->pkt_head,
			lbufpool->pkt_tail, lbufpool->avail, lbufpool->n_pkts,
			lbufpool->trans_id);
		lbufpool = &pktpgr->txlbufpool;
		HWA_BPRINT(b, "+ txlbufpool: head<0x%p> tail<0x%p> avail<%u> "
			"n_pkts<%u> trans_id<%u>\n", lbufpool->pkt_head,
			lbufpool->pkt_tail, lbufpool->avail, lbufpool->n_pkts,
			lbufpool->trans_id);
#if defined(HNDPQP) && !defined(HWA_PKTPGR_PQP)
		lbufpool = &pktpgr->pqplbufpool;
		HWA_BPRINT(b, "+ pqplbufpool: head<0x%p> tail<0x%p> avail<%u> "
			"n_pkts<%u> trans_id<%u>\n", lbufpool->pkt_head,
			lbufpool->pkt_tail, lbufpool->avail, lbufpool->n_pkts,
			lbufpool->trans_id);
#endif /* HNDPQP  && !HWA_PKTPGR_PQP */
		HWA_BPRINT(b, "+ tag_pull: head<0x%p> tail<0x%p> req pending<%d> count<%u>\n",
			spktq_peek_head(&pktpgr->tag_pull_q), spktq_peek_tail(&pktpgr->tag_pull_q),
			pktpgr->tag_pull_req, spktq_n_pkts(&pktpgr->tag_pull_q));
		HWA_BPRINT(b, "+ tag_push: req pending<%d>\n", pktpgr->tag_push_req);

		// PGI rxpkt accounting
		rxfill = &dev->rxfill;

		FOREACH_ACTIVE_HWA_RX_CORE(dev, core) {
			hwa_ring_t *ring;
			uint32 wr0, rd0, ready0;
			HWA_PRX_EXPR(uint32 wr1);
			HWA_PRX_EXPR(uint32 rd1);
			HWA_PRX_EXPR(uint32 ready1);

#ifdef HWA_MLO_BUILD
			// AAP only use core 0
			if ((dev->mlo_role == MLC_ROLE_AAP) && (core > 0)) {
				break;
			}
#endif /* HWA_MLO_BUILD */

			rx_regs = dev->rx_regs[core];

			if (core == 0) {
				HWA_BPRINT(b, "+ rxpkt: tot req pending<%d,hwm:%d> "
					"tot in_transit<%d,hwm:%d>\n",
					pktpgr->pgi_rxpkt_tot.req,
					pktpgr->pgi_rxpkt_tot.req_hwm,
					pktpgr->pgi_rxpkt_tot.in_transit,
					pktpgr->pgi_rxpkt_tot.in_transit_hwm);
			}

			// D11B0
			ring = &rxfill->rxfifo_ring[core];
			u32 = HWA_RD_REG_ADDR(HWA1b, &rx_regs->d11bdest_ring_wrindex);
			wr0 = BCM_GBF(u32, HWA_RX_D11BDEST_RING_WRINDEX_WR_INDEX);
			u32 = HWA_RD_REG_ADDR(HWA1b, &rx_regs->d11bdest_ring_rdindex);
			rd0 = BCM_GBF(u32, HWA_RX_D11BDEST_RING_RDINDEX_RD22_INDEX);
			ready0 = NTXPACTIVE(rd0, wr0, ring->depth);
#if defined(HWA_PRX_BUILD)
			if (g_prx_en) {
				// D11B1
				// In PairRxLfrag mode, since there is no pagein_rdy in
				// the pagein_response, HW put the pagein_rdy in this
				// occupied_after_mac for debug purposes.
				// SW should get the pagein_rdy by calculating write_index
				//and read_index of d11b/d11b1 rings.
				ring = &rxfill->rxfifo_ring1[core];
				u32  = HWA_RD_REG_ADDR(HWA1b, &rx_regs->d11b1_ring_wrindex);
				wr1 = BCM_GBF(u32, HWA_RX_D11B1_RING_WRINDEX_WR_INDEX);
				u32  = HWA_RD_REG_ADDR(HWA1b, &rx_regs->d11b1_ring_rdindex);
				rd1 = BCM_GBF(u32, HWA_RX_D11B1_RING_RDINDEX_RD22_INDEX);
				ready1 = NTXPACTIVE(rd1, wr1, ring->depth);
				HWA_BPRINT(b, "\trx[%d]: ready<%u/%u> "
					"indices<b0 w:%u,r:%u / b1 w:%u,r:%u,wp:%u> "
					"req pending<%d,hwm:%d> in_transit<%d,hwm:%d>\n",
					core, ready0, ready1, wr0, rd0, wr1, rd1,
					HWA_RING_STATE(ring)->write,
					PGI_RXPKT_REQ(pktpgr, core),
					PGI_RXPKT_REQ_HWM(pktpgr, core),
					PGI_RXPKT_IN_TRANSIT(pktpgr, core),
					PGI_RXPKT_IN_TRANSIT_HWM(pktpgr, core));
			} else
#endif /* HWA_PRX_BUILD */
			{
				HWA_BPRINT(b, "\trx[%d]: ready<%u> index<b0 w:%u,r:%u,wp:%u> "
					"req pending<%d,hwm:%d> in_transit<%d,hwm:%d>\n",
					core, ready0, wr0, rd0,
					HWA_RING_STATE(ring)->write,
					PGI_RXPKT_REQ(pktpgr, core),
					PGI_RXPKT_REQ_HWM(pktpgr, core),
					PGI_RXPKT_IN_TRANSIT(pktpgr, core),
					PGI_RXPKT_IN_TRANSIT_HWM(pktpgr, core));
			}

			HWA_MLO_EXPR({
				pktpgr->pgi_rxpkt[core].req_hwm = 0; // Read clear
				pktpgr->pgi_rxpkt[core].in_transit_hwm = 0;
			});
		}
		pktpgr->pgi_rxpkt_tot.req_hwm = 0; // Read clear
		pktpgr->pgi_rxpkt_tot.in_transit_hwm = 0;

		HWA_BPRINT(b, "+ pgo_req: req pending<%d>\n", pktpgr->pgo_req);
		HWA_BPRINT(b, "+ pgi_txs: req_tot pending<%d,hwm:%d>\n", pktpgr->pgi_txs_req_tot,
			pktpgr->pgi_txs_req_tot_hwm);
		pktpgr->pgi_txs_req_tot_hwm = 0; // Read clear

		count = 0;
		if (fifo_bitmap) {
			for (idx = 0; idx < HWA_TX_FIFOS; idx++) {
				if (isset(fifo_bitmap, idx) &&
					isset(dev->txfifo.fifo_enab, idx) &&
					pktpgr->pgi_txs_req[idx] != 0) {
					if (count == 0)
						HWA_BPRINT(b, "         :");
					count++;
					HWA_BPRINT(b, " req%-2d<%d>", idx,
						pktpgr->pgi_txs_req[idx]);
					if ((count % 8) == 0)
						HWA_BPRINT(b, "\n         :");
				}
			}
		}
		HWA_BPRINT(b, "\n");
	}
}   // hwa_pktpgr_dump()

static void // Print the common statistics for HWAPP rx pagein
BCMPAGEABLEFN(_hwa_pktpgr_rx_pagein_stats_dump)(hwa_dev_t *dev, uintptr buf, uint32 core)
{
	hwa_rx_pagein_stats_t *rx_pagein_stats = &dev->pktpgr.rx_pagein_stats[core];
	struct bcmstrbuf *b = (struct bcmstrbuf *)buf;

	HWA_BPRINT(b, "%s statistics core[%u] pages[pagein<%u> alloc_rph<%u>]\n"
		"+ page requested[pagein<%u> alloc_rph<%u>] free rph<%u>\n"
		"+ host page alloc error<%u> stalls[host page alloc<%u> dma<%u>]\n"
		"+ ack[pagein<%u> alloc_rph<%u>] duration[host page alloc<%u> dma<%u>]\n",
		HWApp, core,
		rx_pagein_stats->num_pages_pagein, rx_pagein_stats->num_pages_alloc,
		rx_pagein_stats->num_pages_pagein_req, rx_pagein_stats->num_pages_alloc_req,
		rx_pagein_stats->num_free_rph, rx_pagein_stats->num_halloc_err,
		rx_pagein_stats->num_stalls_alloc_wait, rx_pagein_stats->num_stalls_dma_busy,
		rx_pagein_stats->num_pagein_ack, rx_pagein_stats->num_alloc_ack,
		rx_pagein_stats->stall_dur_alloc_wait, rx_pagein_stats->stall_dur_dma_busy);
} // _hwa_pktpgr_rx_pagein_stats_dump

void // Query and dump common statistics for HWAPP rx pagein
BCMPAGEABLEFN(hwa_pktpgr_rx_pagein_stats_dump)(hwa_pktpgr_t *pktpgr, struct bcmstrbuf *b,
	uint8 clear_on_copy, uint32 core)
{
	hwa_dev_t *dev;
	hwa_rx_pagein_stats_t *rx_pagein_stats = &pktpgr->rx_pagein_stats[core];

	dev = HWA_DEV(pktpgr);

	hwa_stats_copy(dev, HWA_STATS_RXPAGEIN_CORE0 + core,
		HWA_PTR2UINT(rx_pagein_stats), HWA_PTR2HIADDR(rx_pagein_stats),
		/* num_sets */ 1, clear_on_copy, &_hwa_pktpgr_rx_pagein_stats_dump,
		(uintptr)b, core);
} // hwa_pktpgr_rx_pagein_stats_dump

#if defined(WLTEST) || defined(HWA_DUMP)
// Dump HWA Packet Pager registers
void
BCMPAGEABLEFN(hwa_pktpgr_regs_dump)(hwa_pktpgr_t *pktpgr, struct bcmstrbuf *b)
{
	hwa_dev_t *dev;
	hwa_regs_t *regs;

	if (pktpgr == (hwa_pktpgr_t *)NULL) {
		dev = hwa_dev;
	} else {
		dev = HWA_DEV(pktpgr);
	}

	if (!dev || !dev->regs) {
		return;
	}

	regs = dev->regs;

#define HWA_BPR_PP_RING(b, SNAME) \
	({ \
		HWA_BPR_REG(b, pager, SNAME.addr); \
		HWA_BPR_REG(b, pager, SNAME.wr_index); \
		HWA_BPR_REG(b, pager, SNAME.rd_index); \
		HWA_BPR_REG(b, pager, SNAME.cfg); \
		HWA_BPR_REG(b, pager, SNAME.lazyint_cfg); \
		HWA_BPR_REG(b, pager, SNAME.debug); \
	})

// Skip: following registers as reading has side effect.
// alloc_index, dealloc_index, dealloc_status
#define HWA_BPR_PP_PKTPOOL(b, SNAME) \
	({ \
		HWA_BPR_REG(b, pager, SNAME.addr.lo); \
		HWA_BPR_REG(b, pager, SNAME.addr.hi); \
		HWA_BPR_REG(b, pager, SNAME.ctrl); \
		HWA_BPR_REG(b, pager, SNAME.size); \
		HWA_BPR_REG(b, pager, SNAME.intr_th); \
	})

#define HWA_BPR_PKT_INUSE(b, SNAME) \
	({ \
		HWA_BPR_REG(b, pager, SNAME.all); \
		HWA_BPR_REG(b, pager, SNAME.tx); \
		HWA_BPR_REG(b, pager, SNAME.rx); \
	})

#define HWA_BPR_PP_SLABPKTPOOL(b, SNAME) \
	({ \
		HWA_BPR_REG(b, pager, SNAME.addr.lo); \
		HWA_BPR_REG(b, pager, SNAME.addr.hi); \
		HWA_BPR_REG(b, pager, SNAME.ctrl); \
		HWA_BPR_REG(b, pager, SNAME.size); \
	})

	HWA_BPRINT(b, "%s registers[%p] offset[0x%04x]\n",
		HWApp, &regs->pager, (uint32)OFFSETOF(hwa_regs_t, pager));
	HWA_BPR_REG(b, pager, pp_pager_cfg);
	HWA_BPR_REG(b, pager, pp_pktctx_size);
	HWA_BPR_REG(b, pager, pp_pktbuf_size);
	HWA_BPR_PP_RING(b,    pagein_req_ring);
	HWA_BPR_REG(b, pager, pagein_dispatch_status);
	HWA_BPR_PP_RING(b,    pagein_rsp_ring);
	HWA_BPR_REG(b, pager, pagein_intstatus);
	HWA_BPR_PP_RING(b,    pageout_req_ring);
	HWA_BPR_PP_RING(b,    pageout_rsp_ring);
	HWA_BPR_REG(b, pager, pageout_intstatus);
	HWA_BPR_PP_RING(b,    pagemgr_req_ring);
	HWA_BPR_PP_RING(b,    pagemgr_rsp_ring);
	HWA_BPR_REG(b, pager, pagemgr_intstatus);
	HWA_BPR_PP_RING(b,    freepkt_req_ring);
	HWA_BPR_PP_RING(b,    freerph_req_ring);
	HWA_BPR_REG(b, pager, rx_alloc_transaction_id);
	HWA_BPR_REG(b, pager, rx_free_transaction_id);
	HWA_BPR_REG(b, pager, tx_alloc_transaction_id);
	HWA_BPR_REG(b, pager, tx_free_transaction_id);
	HWA_BPR_PP_PKTPOOL(b, hostpktpool);
	HWA_BPR_PP_PKTPOOL(b, dnglpktpool);
	HWA_BPR_REG(b, pager, pagerbm_intstatus);
	HWA_BPR_REG(b, pager, pp_dma_descr_template);
	HWA_BPR_REG(b, pager, pp_pagein_req_ddbmth);
	HWA_BPR_REG(b, pager, pp_dma_descr_template_2);
	HWA_BPR_REG(b, pager, pp_apkt_cfg);
	HWA_BPR_REG(b, pager, pp_fpkt_cfg);
	HWA_BPR_REG(b, pager, pp_phpl_cfg);
	HWA_BPR_REG(b, pager, pp_apkt_sts_dbg);
	HWA_BPR_REG(b, pager, pp_fpkt_sts_dbg);
	HWA_BPR_REG(b, pager, pp_tb_sts_dbg);
	HWA_BPR_REG(b, pager, pp_push_sts_dbg);
	HWA_BPR_REG(b, pager, pp_pull_sts_dbg);
	HWA_BPR_REG(b, pager, pp_fpkt_sts_dbg2);
	HWA_BPR_REG(b, pager, pp_fpkt_sts_dbg3);
	HWA_BPR_PKT_INUSE(b, hostpkt_cnt);
	HWA_BPR_PKT_INUSE(b, dngltpkt_cnt);
	HWA_BPR_PKT_INUSE(b, hostpkt_hwm);
	HWA_BPR_PKT_INUSE(b, dngltpkt_hwm);
	HWA_BPR_REG(b, pager, pp_pagein_req_stats);
	HWA_BPR_REG(b, pager, pp_pageout_req_stats);
	HWA_BPR_REG(b, pager, pp_pagealloc_req_stats);
	HWA_BPR_REG(b, pager, pp_pagefree_req_stats);
	HWA_BPR_REG(b, pager, pp_pagefreerph_req_stats);
	HWA_BPR_PP_SLABPKTPOOL(b, pp_tx_slabpktpool);
	HWA_BPR_REG(b, pager, pp_txslab_cfg);
	HWA_BPR_REG(b, pager, pp_tx_slab_status);
	if (HWAREV_GE(dev->corerev, 136)) {
		HWA_BPR_REG(b, pager, pp_tx_slab_flush_ctrl);
	}
	HWA_BPR_REG(b, pager, pqp_pqc_push_trans_cnt);
	HWA_BPR_REG(b, pager, pqp_pqc_pull_trans_cnt);
	HWA_BPR_REG(b, pager, pqp_pqc_join_trans_cnt);
	HWA_BPR_REG(b, pager, pqp_pqc_mpdu_push_cnt);
	HWA_BPR_REG(b, pager, pqp_pqc_mpdu_pull_cnt);
	HWA_BPR_REG(b, pager, pqp_pqc_lbuf_push_cnt);
	HWA_BPR_REG(b, pager, pqp_pqc_lbuf_pull_cnt);
	HWA_BPR_REG(b, pager, pp_pqp_ctrl);
	HWA_BPR_REG(b, pager, pp_pqp_context_table_addr);
	HWA_BPR_REG(b, pager, pp_pqp_sqc_table_hi);
	HWA_BPR_REG(b, pager, pp_pqp_sqc_table_lo);
	HWA_BPR_REG(b, pager, pqc_push_lbuf_size0);
	HWA_BPR_REG(b, pager, pqc_push_lbuf_size1);
	HWA_BPR_REG(b, pager, pqc_push_lbuf_size2);
	HWA_BPR_REG(b, pager, pqc_push_lbuf_size3);
	HWA_BPR_REG(b, pager, pp_hostpkt_inuse_pqp_cnt);
	HWA_BPR_REG(b, pager, pp_hostpkt_inuse_pqp_hwm);
	HWA_BPR_REG(b, pager, pqp_context_table_command);
	HWA_BPR_REG(b, pager, pqp_command_status);
	HWA_BPR_PP_RING(b,    pagerxp_rsp_ring);
	HWA_BPR_PP_RING(b,    pagetxs_rsp_ring);
}   // hwa_pktpgr_regs_dump()

#endif

#else /* BCMDBG || BCMDBG_DUMP || HWA_DUMP */

void // Dump all SW and HWA Packet Pager state for release driver
BCMPAGEABLEFN(hwa_pktpgr_dump_ext)(hwa_pktpgr_t *pktpgr, struct bcmstrbuf *b)
{
	hwa_dev_t *dev;
	uint32 debug_val;
	uint32 state;

	if (pktpgr == (hwa_pktpgr_t*)NULL)
		return;

	// Setup locals
	dev = HWA_DEV(pktpgr);

	HWA_BPRINT(b, "pktpgr dump external\n");

	// Rings
	hwa_ring_dump(&pktpgr->pagein_req_ring, b, "+ pagein_req");
	hwa_ring_dump(&pktpgr->pagein_rsp_ring, b, "+ pagein_rsp");
	hwa_ring_dump(&pktpgr->pageout_req_ring, b, "+ pageout_req");
	hwa_ring_dump(&pktpgr->pageout_rsp_ring, b, "+ pageout_rsp");
	hwa_ring_dump(&pktpgr->pagemgr_req_ring, b, "+ pagemgr_req");
	hwa_ring_dump(&pktpgr->pagemgr_rsp_ring, b, "+ pagemgr_rsp");
	hwa_ring_dump(&pktpgr->freepkt_req_ring, b, "+ freepkt_req");
	hwa_ring_dump(&pktpgr->freerph_req_ring, b, "+ freerph_req");
#ifdef HWA_PKTPGR_DISPATCH_MODE
	hwa_ring_dump(&pktpgr->pagerxp_rsp_ring, b, "+ pagerxp_rsp");
	hwa_ring_dump(&pktpgr->pagetxs_rsp_ring, b, "+ pagetxs_rsp");
#endif

	// Table of Host and Dongle Packet Pool context
	HWA_BPRINT(b, "+ HDBM<0x%x_%x> max<%u> avail<%u>\n",
		HADDR64_HI(pktpgr->hostpktpool_haddr64),
		HADDR64_LO(pktpgr->hostpktpool_haddr64),
		pktpgr->hostpktpool_max,
		hwa_pktpgr_dbm_availcnt(dev, HWA_HDBM));
	HWA_BPRINT(b, "+ DDBM<0x%p> max<%u> avail<H:%u S:%u>\n",
		pktpgr->dnglpktpool_mem, pktpgr->dnglpktpool_max,
		hwa_pktpgr_dbm_availcnt(dev, HWA_DDBM),
		wlc_spp_ddbm_avail(dev->wlc));

	HWA_BPRINT(b, "pager debug register:\n");
	HWA_BPR_REG(b, pager, pagein_req_ring.debug);
	HWA_BPR_REG(b, pager, pagein_rsp_ring.debug);
	HWA_BPR_REG(b, pager, pageout_req_ring.debug);
	HWA_BPR_REG(b, pager, pageout_rsp_ring.debug);
	HWA_BPR_REG(b, pager, pagemgr_req_ring.debug);
	HWA_BPR_REG(b, pager, pagemgr_rsp_ring.debug);
	HWA_BPR_REG(b, pager, freepkt_req_ring.debug);
	HWA_BPR_REG(b, pager, freerph_req_ring.debug);
	HWA_BPR_REG(b, pager, pp_apkt_sts_dbg);
	HWA_BPR_REG(b, pager, pp_fpkt_sts_dbg);
	HWA_BPR_REG(b, pager, pp_tb_sts_dbg);
	HWA_BPR_REG(b, pager, pp_push_sts_dbg);
	HWA_BPR_REG(b, pager, pp_pull_sts_dbg);
	HWA_BPR_REG(b, pager, pagerxp_rsp_ring.debug);
	HWA_BPR_REG(b, pager, pagetxs_rsp_ring.debug);

	debug_val = HWA_RD_REG(&dev->regs->pager.pagein_req_ring.debug);
	state = BCM_GBF(debug_val, HWA_PAGER_PP_REQ_RING_DEBUG_FSM);
	if (state != 0) {
		uint32 upper16 = debug_val >> 16;
		if (HWAREV_LT(dev->corerev, 140)) {
			upper16 >>= 1;
		}
		uint8 trans_id = (upper16 >> 8) & 0xFF;
		uint8 cmd = upper16 & 0xFF;
		HWA_BPRINT(b, "pagein_req_ring stuck: debug<0x%08x> state<%u>"
			" trans<%u> cmd<%u:%s>\n",
			debug_val, state, trans_id, cmd,
			hwa_pktpgr_pagein_cmd_str(cmd));
	}
}
#endif

#ifdef HWA_FATAL_REINIT_BUILD
static void
hwa_pktpgr_fatal_error(hwa_pktpgr_t *pktpgr)
{
	hwa_dev_t *dev;
	int _fi;

	if (pktpgr == (hwa_pktpgr_t*)NULL)
		return;

	dev = HWA_DEV(pktpgr);

	HWA_TRACE(("HWA[%d] %s: stopping pagein/pageout rings and triggering reinit\n",
		dev->unit, __FUNCTION__));

	/* Mark fatal stop so _done helpers (map_pkts_done, pull_done) know not
	 * to restart the rings after this point.
	 */
	 dev->fatal_reinit = TRUE;

	/* Stop both pagein and pageout request rings so any concurrent poller
	 * (e.g. wlc_sts_xfer PGI/PGO polling) sees req_ring_stop_bmp and
	 * returns without waiting for responses that will never arrive.
	 */
	hwa_pktpgr_req_ring_stop(dev, __FUNCTION__, hwa_pktpgr_pagein_req_ring, TRUE);
	hwa_pktpgr_req_ring_stop(dev, __FUNCTION__, hwa_pktpgr_pageout_req_ring, TRUE);

	/* The page-in ring is now stopped: no more page-in TxS responses will
	 * ever arrive.  Log any non-zero outstanding counters for diagnostics,
	 * then reset them so that callers polling on these values
	 * (e.g. wlc_sts_xfer_txs_mn_reclaim) can exit cleanly.
	 */
	for (_fi = 0; _fi < HWA_TX_FIFOS; _fi++) {
		pktpgr->pgi_txs_req[_fi] = 0;
	}
	pktpgr->pgi_txs_req_tot = 0;

	/* Note: the RX pagein request/in-transit counters (pgi_rxpkt) are NOT
	 * reset here.  hwa_pktpgr_pagein_rxprocess() decrements them
	 * unconditionally for any response that actually arrives -- resetting
	 * them to zero this early, before the reclaim sequence has finished
	 * giving genuinely in-flight (not stuck) requests a chance to complete,
	 * would make that normal decrement underflow instead.  Any RX entry that
	 * never gets a response is left with a stale non-zero residual, which
	 * hwa_resource_reclaim() cleans up (alongside SPP's RXP inflight
	 * counter, via wlc_spp_rxp_reset_inflight()) once the whole fatal-reinit
	 * reclaim sequence has completed.
	 */

	/* Schedule a worklet to call hwa_wlc_fatal_reinit() from a safe
	 * top-level scheduler context.  This lets the current callback chain
	 * (e.g. page-in polling loop) unwind cleanly before the targeted
	 * reinit tears down HWA state.  fatal_reinit is already set so no new
	 * page-in activity will start between now and the worklet execution.
	 */
	worklet_schedule(dev->fatal_worklet);
}

/* Check whether the pagein req ring FSM is stuck.
 *
 * Called from the HWA watchdog.  Reads the FSM state from the debug register.
 * If the FSM is not idle, saves the current rd_index, waits 10 us, then
 * re-samples both.  If rd_index advanced the ring is making progress; the
 * stuck counter is cleared and no action is taken.
 *
 * pagein_stuck_cnt is also reset to zero by hwa_pktpgr_pagein_rxprocess(),
 * hwa_pktpgr_pagein_txstatus(), and hwa_pktpgr_pagein_txpost() every time
 * the HW delivers a page-in response.  This means that on a busy system
 * where HW is responding (but slower than the 10 us sampling window),
 * the counter naturally stays at zero between watchdog ticks.  The counter
 * can only accumulate when no page-in response at all arrives for a full
 * watchdog interval, which is a much stronger signal of a genuine stall.
 *
 * Fatal recovery is triggered only after HWA_PAGEIN_STUCK_THRESHOLD
 * consecutive watchdog calls (roughly one per second) all show the same
 * non-progressing condition.  With a 1-second watchdog interval this means
 * ~2 seconds of confirmed stall before recovery fires.
 *
 * The check is skipped when a recovery is already in progress or the ring
 * has been stopped, preventing re-entrant fatal paths.
 */
#define HWA_PAGEIN_STUCK_THRESHOLD	2	/* hits before fatal recovery */

void
hwa_pktpgr_pagein_stuck_check(hwa_dev_t *dev)
{
	hwa_pktpgr_t  *pktpgr;
	hwa_pp_ring_t *req_ring_reg;
	uint32         u32, state, rd_before, rd_after;

	HWA_ASSERT(dev != (hwa_dev_t *)NULL);

	pktpgr       = &dev->pktpgr;
	req_ring_reg = pktpgr->req_ring_reg[hwa_pktpgr_pagein_req_ring];

	if (dev->fatal_reinit ||
	    isset(&pktpgr->req_ring_stop_bmp, hwa_pktpgr_pagein_req_ring)) {
		pktpgr->pagein_stuck_cnt = 0;
		return;
	}

	u32   = HWA_RD_REG_ADDR(HWApp, &req_ring_reg->debug);
	state = BCM_GBF(u32, HWA_PAGER_PP_REQ_RING_DEBUG_FSM);
	if (state == 0) {
		pktpgr->pagein_stuck_cnt = 0;
		return; /* FSM idle, not stuck */
	}

	/* FSM not idle - sample rd_index, wait 10 us, re-sample.
	 * If rd_index advanced the ring is progressing; clear counter.
	 * Otherwise increment the consecutive-hit counter and only trigger
	 * recovery once it reaches the threshold.
	 */
	rd_before = HWA_RD_REG_ADDR(HWApp, &req_ring_reg->rd_index);
	OSL_DELAY(10);
	u32      = HWA_RD_REG_ADDR(HWApp, &req_ring_reg->debug);
	state    = BCM_GBF(u32, HWA_PAGER_PP_REQ_RING_DEBUG_FSM);
	rd_after = HWA_RD_REG_ADDR(HWApp, &req_ring_reg->rd_index);

	if (state == 0 || rd_after != rd_before) {
		pktpgr->pagein_stuck_cnt = 0;
		return; /* FSM went idle or rd_index advanced - not stuck */
	}

	pktpgr->pagein_stuck_cnt++;

	if (pktpgr->pagein_stuck_cnt >= HWA_PAGEIN_STUCK_THRESHOLD) {
		HWA_ERROR(("%s: pagein req ring confirmed stuck after %u hits,"
			" triggering fatal recovery\n",
			__FUNCTION__, pktpgr->pagein_stuck_cnt));
		pktpgr->pagein_stuck_cnt = 0;
		hwa_pktpgr_fatal_error(pktpgr);
	}
}
#endif /* HWA_FATAL_REINIT_BUILD */

void // Dump all SW and HWA Packet Pager state
hwa_pktpgr_dump_and_halt(hwa_pktpgr_t *pktpgr, hwa_pktpgr_ring_t pp_ring,
	bool is_req_ring, bool dump_spp)
{
	hwa_dev_t *dev;

	if (pktpgr == (hwa_pktpgr_t*)NULL)
		return;

	// Setup locals
	dev = HWA_DEV(pktpgr);

#ifdef HWA_FATAL_REINIT_BUILD
	{
		bool is_pagein_ring = FALSE;

		if (is_req_ring) {
			is_pagein_ring = (pp_ring == hwa_pktpgr_pagein_req_ring);
		} else if (pp_ring == hwa_pktpgr_pagein_rsp_ring) {
			is_pagein_ring = TRUE;
#ifdef HWA_PKTPGR_DISPATCH_MODE
		} else if ((pp_ring == hwa_pktpgr_pagerxp_rsp_ring) ||
			(pp_ring == hwa_pktpgr_pagetxs_rsp_ring)) {
			is_pagein_ring = TRUE;
#endif /* HWA_PKTPGR_DISPATCH_MODE */
		}

		/* Only the pagein ring can be recovered via the fatal-reinit
		 * worklet -- the recovery sequence itself depends on the pagemgr
		 * ring staying alive (e.g. hwa_pktpgr_free_cmd() issues PageMgr
		 * FREE_RX/FREE_TX commands during hwa_pktpgr_lbufpools_reclaim()
		 * as part of hwa_resource_reclaim()), so a stuck pagemgr ring
		 * can't be recovered by this same mechanism.  Pageout has its
		 * own dedicated fix; pagemgr, freepkt, and freerph stalls all
		 * fall through to the original dump+halt below.
		 */
		if (is_pagein_ring) {
			/* stop pagein ring, targeted reinit */
			hwa_pktpgr_fatal_error(pktpgr);
			return;
		}
	}
#endif /* HWA_FATAL_REINIT_BUILD */

#if defined(BCMDBG) || defined(HWA_DUMP)
	hwa_txfifo_t *txfifo;
	uint8 fifo_bitmap[(HWA_TX_FIFOS/NBBY)+1] = {0};
	uint32 block_bitmap;
	uint32 rx_cores = 1; /* Always has core0 */

	txfifo = &dev->txfifo;
	block_bitmap = HWA_DUMP_PP;

	if (is_req_ring) {
		switch (pp_ring) {
		case hwa_pktpgr_pageout_req_ring:
			block_bitmap |= HWA_DUMP_3B;
			break;
		case hwa_pktpgr_pagein_req_ring:
			block_bitmap |= (HWA_DUMP_1A | HWA_DUMP_1B);
			/* fallthrough */
		case hwa_pktpgr_pagemgr_req_ring:
			block_bitmap |= (HWA_DUMP_3A | HWA_DUMP_3B);
#if defined(WLINTERNAL)
			hwa_rxpath_pp_hdbm_regs_dump(&dev->rxpath, NULL);
#endif /* WLINTERNAL */
			break;
		default:
			break;
		}
	} else {
		switch (pp_ring) {
		case hwa_pktpgr_pagein_rsp_ring:
#ifdef HWA_PKTPGR_DISPATCH_MODE
		case hwa_pktpgr_pagerxp_rsp_ring:
		case hwa_pktpgr_pagetxs_rsp_ring:
#endif
			block_bitmap |= HWA_DUMP_3B;
			if (pktpgr->pgi_rxpkt_tot.in_transit) {
				block_bitmap |= HWA_DUMP_1B;
#if defined(HWA_PRX_BUILD)
				if (g_prx_en) {
					block_bitmap |= HWA_DUMP_1A;
				}
#endif
			}
			break;
		case hwa_pktpgr_pagemgr_rsp_ring:
			if (pktpgr->alloc_rx_req) {
				block_bitmap |= HWA_DUMP_1A;
			}
			break;
		default:
			break;
		}
	}

	if (block_bitmap & HWA_DUMP_1A) {
		HWA_MLO_EXPR({
			int core;
			for (core = 1; core < HWA_RX_CORES_MAX; core++) {
				if (pktpgr->pgi_rxpkt[core].in_transit) {
					setbit(&rx_cores, core);
				}
			}
		});
	}

	if (block_bitmap & HWA_DUMP_3B) {
		hwa_txfifo_shadow32_t *shadow32, *myshadow32;
		uint16 idx;

		shadow32 = (hwa_txfifo_shadow32_t *)txfifo->txfifo_shadow;
		for (idx = 0; idx < txfifo->fifo_total; idx++) {
			if (!isset(txfifo->fifo_enab, idx)) {
				continue;
			}
			myshadow32 = &shadow32[idx];
			if (myshadow32->hw.mpdu_count) {
				setbit(fifo_bitmap, idx);
			}
		}
	}

	hwa_dump(dev, NULL, block_bitmap, TRUE, TRUE, FALSE,
		fifo_bitmap, rx_cores);

	if ((is_req_ring && (pp_ring == hwa_pktpgr_pagein_req_ring)) ||
	    (!is_req_ring && ((pp_ring == hwa_pktpgr_pagein_rsp_ring) ||
#ifdef HWA_PKTPGR_DISPATCH_MODE
	    (pp_ring == hwa_pktpgr_pagerxp_rsp_ring) ||
	    (pp_ring == hwa_pktpgr_pagetxs_rsp_ring) ||
#endif
	    FALSE))) {
		uint32 debug_val = HWA_RD_REG(&dev->regs->pager.pagein_req_ring.debug);
		uint32 state = BCM_GBF(debug_val, HWA_PAGER_PP_REQ_RING_DEBUG_FSM);
		if (state != 0) {
			uint32 upper16 = debug_val >> 16;
			if (HWAREV_LT(dev->corerev, 140)) {
				upper16 >>= 1;
			}
			uint8 trans_id = (upper16 >> 8) & 0xFF;
			uint8 cmd = upper16 & 0xFF;
			HWA_PRINT("pagein_req_ring stuck: debug<0x%08x> state<%u>"
				" trans<%u> cmd<%u:%s>\n",
				debug_val, state, trans_id, cmd,
				hwa_pktpgr_pagein_cmd_str(cmd));
		}
	}

	if (dump_spp) {
		wlc_spp_dump(dev->wlc, NULL);
	}

#else /* BCMDBG || BCMDBG_DUMP || HWA_DUMP */

	hwa_dump_ext(dev, NULL);

#endif

	/* Dump registers to file */
	hwa_macdbg_dump(dev);

	OSL_SYS_HALT();
}   // hwa_pktpgr_dump_and_halt()

/**
 * +--------------------------------------------------------------------------+
 *  HWAPP Page In Service Function
 * +--------------------------------------------------------------------------+
 */

static int // HWA_PKTPGR_PAGEIN_RXPROCESS handler
hwa_pktpgr_pagein_rxprocess(void *ctx, hwa_dev_t *dev, hwa_pp_cmd_t *pp_cmd)
{
	hwa_pktpgr_t *pktpgr;
	hwa_pp_pagein_rsp_rxprocess_t *rxprocess;
	uint32 core = 0;

	HWA_FTRACE(HWApp);

	// Setup locals
	pktpgr = &dev->pktpgr;
	rxprocess = &pp_cmd->pagein_rsp_rxprocess;

	/* HW returned a page-in response: req ring is progressing, not stuck. */
	pktpgr->pagein_stuck_cnt = 0;

	HWA_ASSERT(HWA_PP_PAGEIN_IS_RX_CMD(rxprocess->trans));

#ifdef HWA_QT_TEST
#if defined(HWA_PRX_BUILD)
	if (g_prx_en) {
		HWA_ASSERT((rxprocess->swar == rxprocess->req_page_count));
		if (rxprocess->swar != rxprocess->req_page_count) {
			HWA_PRINT(" --> ERR: %s: swar 0x%x req_page_count 0x%x\n",
				__FUNCTION__, rxprocess->swar, rxprocess->req_page_count);
		}
	} else
#endif /* HWA_PRX_BUILD */
	{
		if (rxprocess->swar != 0xBFBF) {
			HWA_PRINT(" --> ERR: %s(%d): swar 0x%x\n", __FUNCTION__,
				__LINE__, rxprocess->swar);
		}
	}
#endif /* HWA_QT_TEST */

#ifdef HWA_MLO_BUILD
#if defined(HWA_PRX_BUILD)
	if (g_prx_en) {
		if (rxprocess->trans >= HWA_PP_PAGEIN_MAP_PAIRRXP_CMD) {
			core = (rxprocess->trans - HWA_PP_PAGEIN_MAP_PAIRRXP_CMD) + 1;
		}
	} else
#endif /* HWA_PRX_BUILD */
	{
		if (rxprocess->trans >= HWA_PP_PAGEIN_MAP_RXP_CMD) {
			core = (rxprocess->trans - HWA_PP_PAGEIN_MAP_RXP_CMD) + 1;
		}
	}
#endif /* HWA_MLO_BUILD */

	// Accounting
	HWA_COUNT_DEC(pktpgr->pgi_rxpkt_tot.req, 1);
	HWA_COUNT_DEC(pktpgr->pgi_rxpkt_tot.in_transit, rxprocess->pkt_count);
	HWA_MLO_EXPR({
		HWA_COUNT_DEC(pktpgr->pgi_rxpkt[core].req, 1);
		HWA_COUNT_DEC(pktpgr->pgi_rxpkt[core].in_transit, rxprocess->pkt_count);
	});

	// Setup the PktPgr PageMgr Free packet request object
	hwa_pktpgr_free_set(dev, HWA_PAGEMGR_REQ_THRESH,
	                    HWA_PP_PAGEMGR_FREE_RX, "FREE_RX");

	// process pktlist
	hwa_rxfill_pagein_rx_rsp(dev, core, rxprocess->trans_id,
		rxprocess->pkt_count, rxprocess->req_page_count,
		(hwa_pp_lbuf_t*)rxprocess->pktlist_head,
		(hwa_pp_lbuf_t*)rxprocess->pktlist_tail);

	// Issue a single PageMgr free command to free all accumulated packets
	hwa_pktpgr_free_cmd(dev);

	return rxprocess->trans_id;

}   // hwa_pktpgr_pagein_rxprocess()

// Wait for all PageIn RxProcess have responsed.
void
hwa_pktpgr_rxprocess_wait_to_finish(hwa_dev_t *dev)
{
	hwa_pktpgr_t *pktpgr;
	hwa_pktpgr_ring_t pp_ring;
	uint8 cmdtype;

	HWA_FTRACE(HWApp);
	HWA_AUDIT_DEV(dev);

	// Setup locals
	pktpgr = &dev->pktpgr;

	if (pktpgr->pgi_rxpkt_tot.req <= 0)
		return;

#ifdef HWA_FATAL_REINIT_BUILD
	/* Skip polling if the pagein request ring has been stopped (e.g. dump_and_halt). */
	if (isset(&pktpgr->req_ring_stop_bmp, hwa_pktpgr_pagein_req_ring)) {
		HWA_TRACE(("HWA[%d] %s: pagein ring stopped, skip RxProcess polling\n",
			dev->unit, __FUNCTION__));
		return;
	}
#endif /* HWA_FATAL_REINIT_BUILD */

#ifdef HWA_PKTPGR_DISPATCH_MODE
	pp_ring = hwa_pktpgr_pagerxp_rsp_ring;
	// There is only RxP response in the ring, use HWA_PP_CMD_CONS_ALL
	cmdtype = HWA_PP_CMD_CONS_ALL;
#else
	pp_ring = hwa_pktpgr_pagein_rsp_ring;
#if defined(HWA_PRX_BUILD)
	if (g_prx_en) {
		cmdtype = HWA_PP_PAGEIN_PAIRRXP_CMD;
	} else
#endif /* HWA_PRX_BUILD */
	{
		cmdtype = HWA_PP_PAGEIN_RXP_CMD;
	}
#endif /* HWA_PKTPGR_DISPATCH_MODE */
	// Poll until PageIn RxProcess are processed.
	hwa_pktpgr_req_wait_to_finish(dev, &pktpgr->pgi_rxpkt_tot.req,
		pp_ring, "RxProcess", HWA_PKTPGR_PAGEIN_CALLBACK, cmdtype);
}

bool
hwa_pktpgr_rxprocess_reclaim_audit(hwa_dev_t *dev, uint32 flag)
{
	hwa_pktpgr_t *pktpgr = &dev->pktpgr;

	switch (flag) {
	case RX_RECLAIM_AUDIT_ON:
		HWA_TRACE(("RX_RECLAIM_AUDIT_ON\n"));
		pktpgr->rx_reclaim_audit_en = TRUE;
		break;

	case RX_RECLAIM_AUDIT_OFF:
		HWA_TRACE(("RX_RECLAIM_AUDIT_OFF\n"));
		pktpgr->rx_reclaim_audit_en = FALSE;
		break;

	case RX_RECLAIM_AUDIT_PGI_REQ:
		if (pktpgr->rx_reclaim_audit_en) {
			HWA_PRINT("RX_RECLAIM_AUDIT_PGI_REQ\n");
			return TRUE;
		}
		break;

	case RX_RECLAIM_AUDIT_MUST_ON:
		if (!pktpgr->rx_reclaim_audit_en) {
			HWA_PRINT("RX_RECLAIM_AUDIT_MUST_ON\n");
			ASSERT(0);
		}
		break;

	case RX_RECLAIM_AUDIT_MUST_PGI_DONE:
		/* If the pagein request ring is stopped, no page-in responses
		* will ever arrive so pgi_rxpkt_tot.req may legitimately be
		* non-zero.  Skip the audit in that case.
		*/
		if ((pktpgr->pgi_rxpkt_tot.req != 0) &&
			(!isset(&pktpgr->req_ring_stop_bmp, hwa_pktpgr_pagein_req_ring))) {
			HWA_PRINT("RX_RECLAIM_AUDIT_MUST_PGI_DONE\n");
			ASSERT(0);
		}
		break;
	default:
		ASSERT(0);
	}

	return FALSE;
}

static int // HWA_PKTPGR_PAGEIN_TXSTATUS handler
hwa_pktpgr_pagein_txstatus(void *ctx, hwa_dev_t *dev, hwa_pp_cmd_t *pp_cmd)
{
	hwa_pktpgr_t *pktpgr;
	hwa_pp_pagein_rsp_txstatus_t *txstatus;

	HWA_FTRACE(HWApp);

	// Setup locals
	pktpgr = &dev->pktpgr;
	txstatus = &pp_cmd->pagein_rsp_txstatus;

	/* HW returned a page-in response: req ring is progressing, not stuck. */
	pktpgr->pagein_stuck_cnt = 0;

	HWA_ASSERT(txstatus->trans == HWA_PP_PAGEIN_TXSTATUS);

	// Assume one pagein TxS req map to one pagein TxS rsp.
	HWA_COUNT_DEC(pktpgr->pgi_txs_req[txstatus->fifo_idx], 1);
	HWA_COUNT_DEC(pktpgr->pgi_txs_req_tot, 1);

#ifdef HWA_QT_TEST
	if (txstatus->swar == 0xFB) {
		HWA_PRINT(" --> INFO: %s(%d): mpdu_count %d pkt_count %d\n",
			__FUNCTION__, __LINE__, txstatus->mpdu_count, txstatus->pkt_count);
		goto done;
	}
#endif

	// Setup the PktPgr PageMgr Free packet request object
	hwa_pktpgr_free_set(dev, HWA_PAGEMGR_REQ_THRESH,
	                    HWA_PP_PAGEMGR_FREE_TX, "FREE_TX");

	// process pktlist
	hwa_txstat_pagein_rsp(dev, txstatus->trans_id,
		txstatus->tagged, txstatus->fifo_idx,
		txstatus->mpdu_count, txstatus->pkt_count,
		(hwa_pp_lbuf_t*)txstatus->pktlist_head,
		(hwa_pp_lbuf_t*)txstatus->pktlist_tail,
		txstatus->swar);

	// Issue a single PageMgr free command to free all accumulated packets
	hwa_pktpgr_free_cmd(dev);

#ifdef HWA_QT_TEST
done:
#endif

	return txstatus->trans_id;

}   // hwa_pktpgr_pagein_txstatus()

// Wait for all PageIn TxS have responsed.
void
hwa_pktpgr_txstatus_wait_to_finish(hwa_dev_t *dev, int fifo_idx)
{
	hwa_pktpgr_t *pktpgr;
	hwa_pktpgr_ring_t pp_ring;
	uint8 cmdtype;
	int16 counts;

	HWA_FTRACE(HWApp);
	HWA_AUDIT_DEV(dev);

	// The PageIn Req service three type of req [TxS, TxPost and Rx],
	// how can the TxS pagein be serviced at high priority in "wl reinit" condition?
	// For example in hwa_txstat_reclaim(reinit == TRUE), we need to process
	// all PageIn TxS Rsp so we use hwa_pktpgr_txstatus_wait_to_finish to polling.
	// But if PageIn Req Q has a lot of TxPost/Rx reqs before TxS then we may try
	// to swap TxPost, Rx PageIn Req to the end [hint: use invalid bit].
	// If the req in Q is few then we don't need to swap it.

	// Setup locals
	pktpgr = &dev->pktpgr;

	BCM_REFERENCE(counts);

	if (pktpgr->pgi_txs_req_tot == 0)
		return;

	if ((fifo_idx >= 0) && (pktpgr->pgi_txs_req[fifo_idx] == 0))
		return;

#ifdef HWA_FATAL_REINIT_BUILD
	/* Skip polling if the pagein request ring has been stopped (e.g. dump_and_halt). */
	if (isset(&pktpgr->req_ring_stop_bmp, hwa_pktpgr_pagein_req_ring)) {
		HWA_TRACE(("HWA[%d] %s: pagein ring stopped, skip TxStatus polling fifo %d\n",
			dev->unit, __FUNCTION__, fifo_idx));
		return;
	}
#endif /* HWA_FATAL_REINIT_BUILD */

#ifdef HWA_PKTPGR_DISPATCH_MODE
	pp_ring = hwa_pktpgr_pagetxs_rsp_ring;
	// There is only TxS response in the ring, use HWA_PP_CMD_CONS_ALL
	cmdtype = HWA_PP_CMD_CONS_ALL;
#else
	pp_ring = hwa_pktpgr_pagein_rsp_ring;
	cmdtype = HWA_PP_PAGEIN_TXSTATUS;

	if (fifo_idx >= 0) {
		counts = pktpgr->pgi_txs_req[fifo_idx];
	} else {
		counts = pktpgr->pgi_txs_req_tot;
	}
#endif /* HWA_PKTPGR_DISPATCH_MODE */

	// Poll until all PageIn TxS are processed.
	hwa_pktpgr_req_wait_to_finish(dev, (fifo_idx >= 0) ?
		&pktpgr->pgi_txs_req[fifo_idx] : &pktpgr->pgi_txs_req_tot,
		pp_ring, "TxStatus", HWA_PKTPGR_PAGEIN_CALLBACK, cmdtype);
}

void
hwa_pktpgr_txstatus_drain_ddbm(hwa_dev_t *dev)
{
	// Drain DBM in TxCpl(pciedev related).
	hwa_txcple_sync(dev);

	// Process pending PGI txstatus resp to drain more DBM.
	hwa_pktpgr_txstatus_wait_to_finish(dev, -1);
}

// Wait for all PageIn TxPost have responsed.
void
hwa_pktpgr_txpost_wait_to_finish(hwa_dev_t *dev)
{
	hwa_pktpgr_t *pktpgr;
	hwa_pktpgr_ring_t pp_ring;
	hwa_txpost_t *txpost;
	uint8 cmdtype;

	HWA_FTRACE(HWApp);
	HWA_AUDIT_DEV(dev);

	// Setup locals
	pktpgr = &dev->pktpgr;
	txpost = &dev->txpost;

	if (txpost->wi_count_tot == 0)
		return;

	BCM_REFERENCE(pktpgr);

#ifdef HWA_FATAL_REINIT_BUILD
	/* Skip polling if the pagein request ring has been stopped (e.g. dump_and_halt). */
	if (isset(&pktpgr->req_ring_stop_bmp, hwa_pktpgr_pagein_req_ring)) {
		HWA_TRACE(("HWA[%d] %s: pagein ring stopped, skip TxPost polling\n",
			dev->unit, __FUNCTION__));
		return;
	}
#endif /* HWA_FATAL_REINIT_BUILD */

#ifdef HWA_PKTPGR_DISPATCH_MODE
	pp_ring = hwa_pktpgr_pagein_rsp_ring;
	// There is only TxPost response in the ring, use HWA_PP_CMD_CONS_ALL
	cmdtype = HWA_PP_CMD_CONS_ALL;
#else
	pp_ring = hwa_pktpgr_pagein_rsp_ring;
	cmdtype = HWA_PP_PAGEIN_TXPOST_WITEMS;
#endif /* HWA_PKTPGR_DISPATCH_MODE */

	// Poll until all PageIn TxPost are processed.
	hwa_pktpgr_req_wait_to_finish(dev, &txpost->wi_count_tot,
		pp_ring, "TxPost", HWA_PKTPGR_PAGEIN_CALLBACK, cmdtype);
}

static int // HWA_PKTPGR_PAGEIN_TXPOST handler
hwa_pktpgr_pagein_txpost(void *ctx, hwa_dev_t *dev, hwa_pp_cmd_t *pp_cmd)
{
	hwa_pp_pagein_rsp_txpost_t *txpost = &pp_cmd->pagein_rsp_txpost;

	HWA_FTRACE(HWApp);

	/* HW returned a page-in response: req ring is progressing, not stuck. */
	dev->pktpgr.pagein_stuck_cnt = 0;

	HWA_ASSERT((txpost->trans == HWA_PP_PAGEIN_TXPOST_WITEMS) ||
	           (txpost->trans == HWA_PP_PAGEIN_TXPOST_WITEMS_FRC));

	// process pktlist
	hwa_txpost_pagein_rsp(dev, txpost->trans_id,
		txpost->pkt_count, txpost->oct_count,
		(hwa_pp_lbuf_t*)txpost->pktlist_head,
		(hwa_pp_lbuf_t*)txpost->pktlist_tail);

	return txpost->trans_id;

}   // hwa_pktpgr_pagein_txpost()

/**
 * +--------------------------------------------------------------------------+
 *  HWAPP Page Out Service Function
 * +--------------------------------------------------------------------------+
 */
int // HWA_PKTPGR_PAGEOUT_PKTLIST, HWA_PKTPGR_PAGEOUT_LOCAL handler
hwa_pktpgr_pageout_pktlist(void *ctx, hwa_dev_t *dev, hwa_pp_cmd_t *pp_cmd)
{
	uint16 pkt_count;
	hwa_pktpgr_t *pktpgr;
	hwa_pp_pageout_rsp_pktlist_t *pktlist;
	HWA_PP_DBG_EXPR(char *who);

	HWA_FTRACE(HWApp);

	// Setup locals
	pktpgr = &dev->pktpgr;
	pktlist = &pp_cmd->pageout_rsp_pktlist;

	HWA_ASSERT(pktlist->trans == HWA_PP_PAGEOUT_PKTLIST_WR ||
		pktlist->trans == HWA_PP_PAGEOUT_PKTLOCAL ||
		pktlist->trans == HWA_PP_PAGEOUT_HDBM_PKTLIST_WR ||
		pktlist->trans == HWA_PP_PAGEOUT_PKTLIST_DEFER_WR ||
		pktlist->trans == HWA_PP_PAGEOUT_PKTLIST_COMMIT_WR ||
		pktlist->trans == HWA_PP_PAGEOUT_PKTLIST_UPDATE_WR);

	pkt_count = pktlist->pkt_count; // pkt_count is 0 in HWA_PP_PAGEOUT_PKTLOCAL Resp

	HWA_ASSERT(pkt_count <= pktlist->total_txdma_desc);

	// Accounting
	HWA_COUNT_DEC(pktpgr->pgo_req, 1);

	// PKTLOCAL specific
	if (pktlist->trans == HWA_PP_PAGEOUT_PKTLOCAL) {
		hwa_pp_lbuf_t *txlbuf_local = (hwa_pp_lbuf_t *)pktlist->pkt_local;
		HWA_PP_DBG_EXPR(who = "TXLOCAL");
		// Free the local packet if flag is set.
		if (pktlist->swar == HWA_PP_PAGEOUT_SWAR_FREE_LOCAL) {
			MGMT_PKTFREE(dev->osh, txlbuf_local);
		}
	} else {

#ifdef HWA_QT_TEST
		if (pktlist->trans == HWA_PP_PAGEOUT_HDBM_PKTLIST_WR &&
			pktlist->mpdu_count >= 2) {
			hwa_kflag |= HWA_KFLAG_664;
		}
#endif

		HWA_PP_DBG_EXPR({
			if (pktlist->trans == HWA_PP_PAGEOUT_HDBM_PKTLIST_WR) {
				who = "HDBM_TXPKTLIST";
			} else {
				who = "TXPKTLIST";
			}
		});

		/* Decrement active counter */
		wlc_spp_sched_ctr_decr(dev->wlc, SPP_SCHED_SRC_TXP_LOCAL,
			SPP_CTR_ACTIVE, pkt_count);

#if defined(HNDPQP) && !defined(HWA_PKTPGR_PQP)
		// Try to refill pqp packet pool
		hwa_pktpgr_pqplbufpool_fill(dev);
#endif /* HNDPQP  && !HWA_PKTPGR_PQP */
	}

	// In normal traffic, this error message is not seen
	HWA_PP_DBG(HWA_PP_DBG_3B, "  <<PAGEOUT::RSP %s : mpdu %3u txdma_desc %3u "
		"pkt @ 0x%p fifo %3u <==%s-RSP(%d)==\n\n", who, pktlist->mpdu_count,
		pktlist->total_txdma_desc, (hwa_pp_lbuf_t*)pktlist->pkt_local,
		pktlist->fifo_idx, who, pktlist->trans_id);

#ifdef HWA_PKTPGR_PQP
	// Invoke pqp_pgi_wake when DDBM are released to HWA.
	pktpgr->pqp_pgi_wake = TRUE;
#endif /* HWA_PKTPGR_PQP */

	return pktlist->trans_id;

}   // hwa_pktpgr_pageout_pktlist()

// Wait for all PageOut pktlist response.
void
hwa_pktpgr_pageout_wait_to_finish(hwa_dev_t *dev)
{
	hwa_pktpgr_t *pktpgr;

	HWA_FTRACE(HWApp);
	HWA_AUDIT_DEV(dev);

	// Setup locals
	pktpgr = &dev->pktpgr;

	if (pktpgr->pgo_req <= 0)
		return;

	if (isset(&pktpgr->req_ring_stop_bmp, hwa_pktpgr_pageout_req_ring)) {
		return;
	}

	// Poll until PageOut local are processed.
	hwa_pktpgr_req_wait_to_finish(dev, &pktpgr->pgo_req,
		hwa_pktpgr_pageout_rsp_ring, "Tx(PGO)", HWA_PKTPGR_PAGEOUT_CALLBACK,
		HWA_PP_CMD_CONS_ALL);
}

/**
 * +--------------------------------------------------------------------------+
 *  HWAPP Page Manager Service Function
 * +--------------------------------------------------------------------------+
 */

#ifdef HWA_QT_TEST
void
hwa_pktpool_add(hwa_dev_t *dev, uint16 count, uint16 times, bool tx)
{
	int trans_id;
	hwa_pktpgr_t *pktpgr;
	hwa_pp_pagemgr_req_alloc_t req;
	hwa_pp_lbufpool_t *pktpool;

	HWA_FTRACE(HWApp);
	HWA_AUDIT_DEV(dev);

	if (times == 0)
		return;

	// Setup locals
	pktpgr = &dev->pktpgr;
	pktpool = (tx) ? &pktpgr->txpktpool : &pktpgr->rxpktpool;

	// Refill rxpktpool
	req.trans      = (tx) ? HWA_PP_PAGEMGR_ALLOC_TX: HWA_PP_PAGEMGR_ALLOC_RX;
	req.tagged     = HWA_PP_CMD_NOT_TAGGED;
	req.pkt_count  = count;
	req.swar       = (tx) ? HWA_PP_CMD_TAG_2 : 0xBFBFBFBF;

#ifdef PKTPGR_ALLOC_LOOP_TEST
	if (pktpgr->rx_alt_en) {
		int loop;
		// First times - 1 requests w/o WR commit
		g_pktpgr_req_commit_delay = TRUE;
		for (loop = 1; loop < times; loop++) {
			trans_id = hwa_pktpgr_request(dev, hwa_pktpgr_pagemgr_req_ring, &req);
			if (trans_id != HWA_FAILURE) {
				pktpool->n_pkts += req.pkt_count;
				pktpool->trans_id = trans_id;
				pktpgr->rx_alt_times_n++;
			} else {
				HWA_ASSERT(0);
			}
		}
		g_pktpgr_req_commit_delay = FALSE;
	}
#endif /* PKTPGR_ALLOC_LOOP_TEST */

	// Last one request w/ WR commit
	trans_id = hwa_pktpgr_request(dev, hwa_pktpgr_pagemgr_req_ring, &req);
	if (trans_id != HWA_FAILURE) {
		pktpool->n_pkts += req.pkt_count;
		pktpool->trans_id = trans_id;
#ifdef PKTPGR_ALLOC_LOOP_TEST
		if (pktpgr->rx_alt_en) {
			pktpgr->rx_alt_times_n++;
		}
#endif
	} else {
		HWA_ASSERT(0);
	}

	if (tx) {
		HWA_PP_DBG(HWA_PP_DBG_MGR, "  >>PAGEMGR::REQ ALLOC_TX     : "
			"pkt_count<%u> ==ALLOCTX-REQ(%d)==>\n\n", req.pkt_count, trans_id);
	} else {
		HWA_PP_DBG(HWA_PP_DBG_MGR, "  >>PAGEMGR::REQ ALLOC_RX     : "
			"pkt_count<%u> ==ALLOCRX-REQ(%d)==>\n\n", req.pkt_count, trans_id);
	}
}

int
hwa_pktpool_del(hwa_dev_t *dev, uint16 count, bool tx)
{
	int i;
	hwa_pktpgr_t *pktpgr;
	hwa_pp_lbuf_t *head, *tail, *curr;
	hwa_pp_lbufpool_t *pktpool;

	HWA_FTRACE(HWApp);

	// Setup locals
	pktpgr = &dev->pktpgr;
	pktpool = (tx) ? &pktpgr->txpktpool : &pktpgr->rxpktpool;

	// Check pre_req case.
	if (pktpool->avail < count)
		return HWA_FAILURE;

	// Take one rxlbuf;
	ASSERT(pktpool->pkt_head != NULL);
	head = curr = pktpool->pkt_head;
	for (i = 1; i < count; i++)
		curr = (hwa_pp_lbuf_t *)PKTLINK(curr);
	tail = curr;
	pktpool->pkt_head = (hwa_pp_lbuf_t *)PKTLINK(curr);

	HWA_PP_DBG(HWA_PP_DBG_MGR, "Free <%u> packet to DDBM\n", count);

	pktpool->avail -= count;
	pktpool->n_pkts -= count;

	// Free Lfrag which we don't use it.
	PKTSETLINK(tail, NULL);

	if (tx)
		hwa_pktpgr_free_tx(dev, head, tail, count);
	else
		hwa_pktpgr_free_rx(dev, head, tail, count);

	return HWA_SUCCESS;
}

static void
hwa_rxpath_pagemgr_alloc_rx_rsp(hwa_dev_t *dev, uint8 pktpgr_trans_id, int pkt_count,
	hwa_pp_lbuf_t * pktlist_head, hwa_pp_lbuf_t * pktlist_tail)
{
	uint16 pkt = 0;
	hwa_pktpgr_t *pktpgr;
	hwa_pp_rxlbufpool_t *rxpktpool;
	hwa_pp_lbuf_t *rxlbuf = pktlist_head;

	HWA_FTRACE(HWApp);
	HWA_AUDIT_DEV(dev);

	// Setup locals
	pktpgr = &dev->pktpgr;
	rxpktpool = &pktpgr->rxpktpool;

	HWA_COUNT_DEC(pktpgr->alloc_rx_req, 1);

	HWA_PP_DBG(HWA_PP_DBG_MGR, "  <<PAGEMGR::RSP PAGEMGR_ALLOC_RX : pkts %3u "
		"list[%p(%d) .. %p(%d)] id %u <==ALLOCRX-RSP(%d)==\n\n",
		pkt_count, pktlist_head, PKTMAPID(pktlist_head),
		pktlist_tail, PKTMAPID(pktlist_tail), pktpgr_trans_id, pktpgr_trans_id);

	if (pkt_count == 0) {
		HWA_ERROR(("%s: pkt_count is 0\n", __FUNCTION__));
		// Sync avail and n_pkts at last rsp.
		HWA_ASSERT(rxpktpool->avail < rxpktpool->n_pkts);
		_hwa_pktpgr_lbufpool_adjust_n_pkts(dev, rxpktpool, pktpgr_trans_id);
		return;
	}

	// Sanity check.
	HWA_ASSERT(PKTLINK(pktlist_tail) == NULL);
	for (pkt = 0; pkt < pkt_count - 1; ++pkt) {
		// No RPH, host_pktid field is garbage
#ifdef HWA_PKTPGR_DBM_AUDIT_ENABLED
		// Alloc: SW allocation case
		// RX allocation is not a PairRxLfrag
		hwa_pktpgr_dbm_audit(dev, rxlbuf, DBM_AUDIT_RX, DBM_AUDIT_2DBM, DBM_AUDIT_ALLOC);
#endif
		rxlbuf = (hwa_pp_lbuf_t *)PKTLINK(rxlbuf);
	}
	HWA_ASSERT(rxlbuf == pktlist_tail);
	// No RPH, host_pktid field is garbage
#ifdef HWA_PKTPGR_DBM_AUDIT_ENABLED
	// Alloc: SW allocation case
	// RX allocation is not a PairRxLfrag
	hwa_pktpgr_dbm_audit(dev, rxlbuf, DBM_AUDIT_RX, DBM_AUDIT_2DBM, DBM_AUDIT_ALLOC);
#endif

	// Add to rxpktpool
	if (rxpktpool->pkt_head == NULL) {
		rxpktpool->pkt_head = pktlist_head;
		rxpktpool->pkt_tail = pktlist_tail;
	} else {
		PKTSETLINK(rxpktpool->pkt_tail, pktlist_head);
		rxpktpool->pkt_tail = pktlist_tail;
	}
	rxpktpool->avail += pkt_count;

	/* SPP: Update counters */
	wlc_spp_sched_ctr_decr(dev->wlc, SPP_SCHED_SRC_PMP,
		SPP_CTR_INFLIGHT, pkt_count);
	wlc_spp_sched_ctr_incr(dev->wlc, SPP_SCHED_SRC_RXP,
		SPP_CTR_ACTIVE, pkt_count);

	// Sync avail and n_pkts at last rsp.
	HWA_ASSERT(rxpktpool->avail <= rxpktpool->n_pkts);
	_hwa_pktpgr_lbufpool_adjust_n_pkts(dev, rxpktpool, pktpgr_trans_id);

#ifdef PKTPGR_ALLOC_LOOP_TEST
	if (pktpgr->rx_alt_en) {
		pktpgr->rx_alt_times_n--;
		if (pktpgr->rx_alt_times_n == 0) {
			hwa_pktpool_del(dev, rxpktpool->n_pkts, FALSE);
			hwa_pktpool_add(dev, pktpgr->rx_alt_count, pktpgr->rx_alt_times, FALSE);
		}
	}
#endif

	return;
}
#endif /* HWA_QT_TEST */

static int // HWA_PKTPGR_PAGEMGR_ALLOC_RX handler
hwa_pktpgr_pagemgr_alloc_rx(void *ctx, hwa_dev_t *dev, hwa_pp_cmd_t *pp_cmd)
{
	hwa_pp_pagemgr_rsp_alloc_t *alloc_rx = &pp_cmd->pagemgr_rsp_alloc;

	HWA_FTRACE(HWApp);
	HWA_ASSERT(alloc_rx->trans == HWA_PP_PAGEMGR_ALLOC_RX);

#ifdef HWA_QT_TEST
	if (alloc_rx->swar != 0xBFBF) {
		HWA_PRINT(" --> ERR: %s(%d): swar 0x%x\n", __FUNCTION__,
			__LINE__, alloc_rx->swar);
	}

	// Use allocated rxlfrags
	hwa_rxpath_pagemgr_alloc_rx_rsp(dev,
		alloc_rx->trans_id, alloc_rx->pkt_count,
		(hwa_pp_lbuf_t*)alloc_rx->pktlist_head,
		(hwa_pp_lbuf_t*)alloc_rx->pktlist_tail);
#endif

	return alloc_rx->trans_id;

}   // hwa_pktpgr_pagemgr_alloc_rx()

HWA_PP_DBG_EXPR(static uint32 g_rph_starvation = 0);

static void
hwa_rxpath_pagemgr_alloc_rx_rph_rsp(hwa_dev_t *dev, uint8 pktpgr_trans_id, int pkt_count,
	hwa_pp_lbuf_t * pktlist_head, hwa_pp_lbuf_t * pktlist_tail)
{
	uint16 pkt = 0;
	hwa_pktpgr_t *pktpgr;
	hwa_pp_rxlbufpool_t *rxlbufpool;
	hwa_pp_lbuf_t *rxlbuf = pktlist_head;

	HWA_FTRACE(HWApp);
	HWA_AUDIT_DEV(dev);

	// Setup locals
	pktpgr = &dev->pktpgr;
	rxlbufpool = &pktpgr->rxlbufpool;

	HWA_COUNT_DEC(pktpgr->alloc_rx_req, 1);

	HWA_PP_DBG(HWA_PP_DBG_MGR_RX, "  <<PAGEMGR::RSP PAGEMGR_ALLOC_RX_RPH : pkts %3u "
		"list[%p(%d) .. %p(%d)] id %u <==ALLOCRXRPH-RSP(%d)==\n\n",
		pkt_count, pktlist_head, PKTMAPID(pktlist_head),
		pktlist_tail, PKTMAPID(pktlist_tail), pktpgr_trans_id, pktpgr_trans_id);

	if (pkt_count == 0) {
		HWA_ERROR(("%s: pkt_count is 0\n", __FUNCTION__));

		HWA_PP_DBG_EXPR({
			if (rxlbufpool->avail == 0) {
				g_rph_starvation++;
				HWA_ERROR(("  g_rph_starvation<%d>\n", g_rph_starvation));

#if defined(BCMDBG) || defined(HWA_DUMP)
				// Dump Dongle info
				hwa_dump(dev, NULL, (HWA_DUMP_CMN | HWA_DUMP_1A),
					FALSE, TRUE, FALSE, NULL, 1);
				hwa_cpleng_status(&dev->cpleng, NULL);
#endif

				// Dump Host info
				hwa_wlc_mac_event(dev, WLC_E_HWA_DHD_DUMP);

				//HWA_ASSERT(0);
			}
		});

		// Sync avail and n_pkts at last rsp.
		HWA_ASSERT(rxlbufpool->avail < rxlbufpool->n_pkts);
		_hwa_pktpgr_lbufpool_adjust_n_pkts(dev, rxlbufpool, pktpgr_trans_id);
		return;
	}

	// Reset g_rph_starvation
	HWA_PP_DBG_EXPR(g_rph_starvation = 0);

	// Sanity check.
	HWA_ASSERT(PKTLINK(pktlist_tail) == NULL);
	for (pkt = 0; pkt < pkt_count - 1; ++pkt) {
		HWA_ASSERT(RPH_HOSTPKTID(rxlbuf) != 0xFFFF);
#ifdef HWA_PKTPGR_DBM_AUDIT_ENABLED
		// Alloc: SW allocation case
		// RX RPH allocation is not a PairRxLfrag
		hwa_pktpgr_dbm_audit(dev, rxlbuf, DBM_AUDIT_RX, DBM_AUDIT_2DBM, DBM_AUDIT_ALLOC);
#endif
		rxlbuf = (hwa_pp_lbuf_t *)PKTLINK(rxlbuf);
	}
	HWA_ASSERT(rxlbuf == pktlist_tail);
	HWA_ASSERT(RPH_HOSTPKTID(rxlbuf) != 0xFFFF);
#ifdef HWA_PKTPGR_DBM_AUDIT_ENABLED
	// Alloc: SW allocation case
	// RX RPH allocation is not a PairRxLfrag
	hwa_pktpgr_dbm_audit(dev, rxlbuf, DBM_AUDIT_RX, DBM_AUDIT_2DBM, DBM_AUDIT_ALLOC);
#endif

	// Add to rxlbufpool
	if (rxlbufpool->pkt_head == NULL) {
		rxlbufpool->pkt_head = pktlist_head;
		rxlbufpool->pkt_tail = pktlist_tail;
	} else {
		PKTSETLINK(rxlbufpool->pkt_tail, pktlist_head);
		rxlbufpool->pkt_tail = pktlist_tail;
	}
	rxlbufpool->avail += pkt_count;
	HWA_ASSERT(rxlbufpool->avail <= rxlbufpool->n_pkts);

	/* SPP: Update counters */
	wlc_spp_sched_ctr_decr(dev->wlc, SPP_SCHED_SRC_PMP,
		SPP_CTR_INFLIGHT, pkt_count);
	wlc_spp_sched_ctr_incr(dev->wlc, SPP_SCHED_SRC_RXP,
		SPP_CTR_ACTIVE, pkt_count);

	// Sync avail and n_pkts at last rsp.
	_hwa_pktpgr_lbufpool_adjust_n_pkts(dev, rxlbufpool, pktpgr_trans_id);

	return;
}

static int // HWA_PKTPGR_PAGEMGR_ALLOC_RX_RPH handler
hwa_pktpgr_pagemgr_alloc_rx_rph(void *ctx, hwa_dev_t *dev, hwa_pp_cmd_t *pp_cmd)
{
	hwa_pp_pagemgr_rsp_alloc_t *alloc_rph = &pp_cmd->pagemgr_rsp_alloc;

	HWA_FTRACE(HWApp);
	HWA_ASSERT(alloc_rph->trans == HWA_PP_PAGEMGR_ALLOC_RX_RPH);

#ifdef HWA_QT_TEST
	if (alloc_rph->swar != 0xBFBF) {
		HWA_PRINT(" --> ERR: %s(%d): swar 0x%x\n", __FUNCTION__,
			__LINE__, alloc_rph->swar);
	}
#endif

	hwa_rxpath_pagemgr_alloc_rx_rph_rsp(dev,
		alloc_rph->trans_id, alloc_rph->pkt_count,
		(hwa_pp_lbuf_t*)alloc_rph->pktlist_head,
		(hwa_pp_lbuf_t*)alloc_rph->pktlist_tail);

	return alloc_rph->trans_id;

}   // hwa_pktpgr_pagemgr_alloc_rx_rph()

// Wait for all Rx Lbuf Pool allocation request responsed.
void
hwa_pktpgr_pagemgr_alloc_rx_wait_to_finish(struct hwa_dev *dev)
{
	hwa_pktpgr_t *pktpgr;

	HWA_FTRACE(HWApp);
	HWA_AUDIT_DEV(dev);

	// Setup locals
	pktpgr = &dev->pktpgr;

	if (pktpgr->alloc_rx_req <= 0)
		return;

	// Poll until ALLOCTX are processed.
	hwa_pktpgr_req_wait_to_finish(dev, &pktpgr->alloc_rx_req,
		hwa_pktpgr_pagemgr_rsp_ring, "ALLOCRX",
		HWA_PKTPGR_PAGEMGR_CALLBACK, HWA_PP_CMD_CONS_ALL);
}

static void // PAGEMGR ALLOC TX RESP for txlbufpool and pqplbufpool
hwa_txpost_pagemgr_alloc_tx_rsp(hwa_dev_t *dev,
	uint8 pktpgr_trans_id, uint8 pktpgr_trans_tagged, int pkt_count,
	hwa_pp_lbuf_t * pktlist_head, hwa_pp_lbuf_t * pktlist_tail)
{
	uint16 pkt = 0;
	hwa_pktpgr_t *pktpgr;
	hwa_pp_lbufpool_t *lbufpool;
	hwa_pp_lbuf_t *txlbuf;

	HWA_FTRACE(HWApp);
	HWA_AUDIT_DEV(dev);

	// Setup locals
	pktpgr = &dev->pktpgr;
	lbufpool = &pktpgr->txlbufpool;
#ifdef HWA_QT_TEST
	if (pktpgr_trans_tagged == HWA_PP_CMD_TAG_2)
		lbufpool = &pktpgr->txpktpool;
#endif
#if defined(HNDPQP) && !defined(HWA_PKTPGR_PQP)
	if (pktpgr_trans_tagged == HWA_PP_CMD_TAGGED) {
		lbufpool = &pktpgr->pqplbufpool;
	}
#endif /* HNDPQP && !HWA_PKTPGR_PQP */
	txlbuf = pktlist_head;

	HWA_COUNT_DEC(pktpgr->alloc_tx_req, 1);

	HWA_PP_DBG(HWA_PP_DBG_MGR_TX, "  <<PAGEMGR::RSP PAGEMGR_ALLOC_TX : pkts %3u "
		"list[%p(%d) .. %p(%d)] id %u <==ALLOCTX-RSP(%d)==\n\n",
		pkt_count, pktlist_head, PKTMAPID(pktlist_head),
		pktlist_tail, PKTMAPID(pktlist_tail), pktpgr_trans_id, pktpgr_trans_id);

	if (pkt_count == 0) {
		HWA_ERROR(("%s: pkt_count is 0\n", __FUNCTION__));
		// Sync avail and n_pkts at last rsp.
		HWA_ASSERT(lbufpool->avail < lbufpool->n_pkts);
		_hwa_pktpgr_lbufpool_adjust_n_pkts(dev, lbufpool, pktpgr_trans_id);
		return;
	}

	HWA_ASSERT(pktlist_tail->context.control.link == NULL);
	for (pkt = 0; pkt < pkt_count - 1; ++pkt) {
		// Only control::pkt_mapid and control::link have values, others are garbage
		// NOTE: Clear some fields of txlbuf in hwa_txpost_txbuffer_get
		HWA_TRACE(("pkt_mapid<%d> link 0x%p\n",
			txlbuf->context.control.pkt_mapid,
			txlbuf->context.control.link));
		HWA_PKT_DUMP_EXPR(hwa_txpost_dump_pkt(txlbuf, NULL, "alloc_tx", pkt, TRUE));

#ifdef HWA_PKTPGR_DBM_AUDIT_ENABLED
		// Alloc: SW allocation case
		hwa_pktpgr_dbm_audit(dev, txlbuf, DBM_AUDIT_TX, DBM_AUDIT_2DBM, DBM_AUDIT_ALLOC);
#endif

		txlbuf = (hwa_pp_lbuf_t*)txlbuf->context.control.link;
	}
	HWA_ASSERT(txlbuf == pktlist_tail);
	HWA_TRACE(("pkt_mapid<%d> link 0x%p\n",
		txlbuf->context.control.pkt_mapid,
		txlbuf->context.control.link));
	HWA_PKT_DUMP_EXPR(hwa_txpost_dump_pkt(txlbuf, NULL, "alloc_tx", pkt, TRUE));

#ifdef HWA_PKTPGR_DBM_AUDIT_ENABLED
	// Alloc: SW allocation case
	hwa_pktpgr_dbm_audit(dev, txlbuf, DBM_AUDIT_TX, DBM_AUDIT_2DBM, DBM_AUDIT_ALLOC);
#endif

	// add to lbufpool
	if (lbufpool->pkt_head == NULL) {
		lbufpool->pkt_head = pktlist_head;
		lbufpool->pkt_tail = pktlist_tail;
	} else {
		PKTSETLINK(lbufpool->pkt_tail, pktlist_head);
		lbufpool->pkt_tail = pktlist_tail;
	}
	lbufpool->avail += pkt_count;
	HWA_ASSERT(lbufpool->avail <= lbufpool->n_pkts);

	/* SPP: Update counters */
	wlc_spp_sched_ctr_decr(dev->wlc, SPP_SCHED_SRC_PMP,
		SPP_CTR_INFLIGHT, pkt_count);
	wlc_spp_sched_ctr_incr(dev->wlc,
		SPP_SCHED_SRC_TXP_LOCAL, SPP_CTR_ACTIVE, pkt_count);

	// Sync avail and n_pkts at last rsp.
	_hwa_pktpgr_lbufpool_adjust_n_pkts(dev, lbufpool, pktpgr_trans_id);

#if defined(HNDPQP) && !defined(HWA_PKTPGR_PQP)
	// Direct call pqp_pgi_wake() inside hwa_txpost_pagemgr_alloc_tx_rsp()
	// may have a chance to cause infinite loop in hwa_pktpgr_req_wait_to_finish()
	// because rd_idx will not be updated when rsp_ring_in_process is not set in
	// hwa_pktpgr_response_for_trans_cmd().
	// So postpone the PQP resume after all responses are processed.
	if (pktpgr_trans_tagged) {
		pktpgr->pqp_pgi_wake = TRUE;
	}
#endif /* HNDPQP && !HWA_PKTPGR_PQP */

	return;

} // hwa_txpost_pagemgr_alloc_tx_rsp

static int // HWA_PKTPGR_PAGEMGR_ALLOC_TX handler
hwa_pktpgr_pagemgr_alloc_tx(void *ctx, hwa_dev_t *dev, hwa_pp_cmd_t *pp_cmd)
{
	uint8 pp_cmd_tag;
	hwa_pp_pagemgr_rsp_alloc_t *alloc_tx = &pp_cmd->pagemgr_rsp_alloc;

	HWA_FTRACE(HWApp);
	HWA_ASSERT(alloc_tx->trans == HWA_PP_PAGEMGR_ALLOC_TX);

	pp_cmd_tag = alloc_tx->tagged;

#ifdef HWA_QT_TEST
	if (alloc_tx->swar != 0xBFBF) {
		if (alloc_tx->swar > HWA_PP_CMD_TAG_MAX) {
			HWA_PRINT(" --> ERR: %s(%d): swar 0x%x\n", __FUNCTION__,
				__LINE__, alloc_tx->swar);
		} else {
			pp_cmd_tag = (uint8)alloc_tx->swar;
		}
	}
#endif

	// process pktlist
	hwa_txpost_pagemgr_alloc_tx_rsp(dev,
		alloc_tx->trans_id, pp_cmd_tag, alloc_tx->pkt_count,
		(hwa_pp_lbuf_t*)alloc_tx->pktlist_head,
		(hwa_pp_lbuf_t*)alloc_tx->pktlist_tail);

	return alloc_tx->trans_id;

}   // hwa_pktpgr_pagemgr_alloc_tx()

// Wait for all Tx Lbuf Pool allocation request responsed.
void
hwa_pktpgr_pagemgr_alloc_tx_wait_to_finish(struct hwa_dev *dev)
{
	hwa_pktpgr_t *pktpgr;

	HWA_FTRACE(HWApp);
	HWA_AUDIT_DEV(dev);

	// Setup locals
	pktpgr = &dev->pktpgr;

	if (pktpgr->alloc_tx_req <= 0)
		return;

	// Poll until ALLOCTX are processed.
	hwa_pktpgr_req_wait_to_finish(dev, &pktpgr->alloc_tx_req,
		hwa_pktpgr_pagemgr_rsp_ring, "ALLOCTX",
		HWA_PKTPGR_PAGEMGR_CALLBACK, HWA_PP_CMD_CONS_ALL);
}

// NOTE: pktlist_head and pktlist_tail address space are in HDBM.
// In PUSH req the packet in DDBM will be freed by HW.
static void
hwa_pktpgr_pagemgr_push_rsp(hwa_dev_t *dev, uint8 trans, uint8 pktpgr_trans_id,
	uint8 tagged, uint16 pkt_count, uint16 pkt_mapid, uint16 mpdu_count,
	hwa_pp_lbuf_t *pktlist_head, hwa_pp_lbuf_t *pktlist_tail)
{
	// Audit pre-conditions
	HWA_AUDIT_DEV(dev);

	/* SPP: Decrement active buffer counter */
	wlc_spp_sched_ctr_decr(dev->wlc, SPP_SCHED_SRC_TXP_LOCAL,
		SPP_CTR_ACTIVE, pkt_count);

	// Special tagged request process
	HWA_ASSERT(tagged == HWA_PP_CMD_TAGGED);

	HWA_PP_DBG(HWA_PP_DBG_MGR_TX, "  <<PAGEMGR::RSP PUSH(tagged) : pkt %3u "
		"list[%p(%d) .. %p] <==PUSH-RSP(%d)==\n\n",
		pkt_count, pktlist_head, pkt_mapid, pktlist_tail, pktpgr_trans_id);

#ifdef HWA_PKTPGR_PQP
	// Invoke pqp_pgi_wake when DDBM are released to HWA.
	dev->pktpgr.pqp_pgi_wake = TRUE;
#endif /* HWA_PKTPGR_PQP */
}

static int // HWA_PKTPGR_PAGEMGR_PUSH handler
hwa_pktpgr_pagemgr_push(void *ctx, hwa_dev_t *dev, hwa_pp_cmd_t *pp_cmd)
{
	hwa_pp_pagemgr_rsp_push_t *push = &pp_cmd->pagemgr_rsp_push;

	HWA_FTRACE(HWApp);
	HWA_ASSERT((push->trans == HWA_PP_PAGEMGR_PUSH) ||
	           (push->trans == HWA_PP_PAGEMGR_PUSH_PKTTAG) ||
	           (push->trans == HWA_PP_PAGEMGR_PUSH_MPDU));

	if (push->tagged == HWA_PP_CMD_TAGGED) {
		HWA_COUNT_DEC(dev->pktpgr.tag_push_req, 1);
	}

#ifdef HWA_QT_TEST
	if (((push->trans == HWA_PP_PAGEMGR_PUSH) ||
	     (push->trans == HWA_PP_PAGEMGR_PUSH_PKTTAG)) &&
	    (push->swar != 0xBFBF)) {
		HWA_PRINT(" --> ERR: %s(%d): swar 0x%x\n", __FUNCTION__,
			__LINE__, push->swar);
	}
#endif

	if (push->trans < HWA_PP_PAGEMGR_PUSH_MPDU) {
		push->mpdu_count = push->pkt_count;
	}

	// NOTE: pktlist_head and pktlist_tail address space are in HDBM.
	hwa_pktpgr_pagemgr_push_rsp(dev, push->trans, push->trans_id, push->tagged,
		push->pkt_count, push->pkt_mapid, push->mpdu_count,
		(hwa_pp_lbuf_t*)push->pktlist_head, (hwa_pp_lbuf_t*)push->pktlist_tail);

	return push->trans_id;

}   // hwa_pktpgr_pagemgr_push()

// Wait for tagged PUSH have responsed.
static void
hwa_pktpgr_pagemgr_tag_push_wait_to_finish(hwa_dev_t *dev)
{
	hwa_pktpgr_t *pktpgr;

	HWA_FTRACE(HWApp);
	HWA_AUDIT_DEV(dev);

	// Setup locals
	pktpgr = &dev->pktpgr;

	if (pktpgr->tag_push_req <= 0)
		return;

	// Poll until tagged PUSH are processed.
	hwa_pktpgr_req_wait_to_finish(dev, &pktpgr->tag_push_req,
		hwa_pktpgr_pagemgr_rsp_ring, "Push(Tag)", HWA_PKTPGR_PAGEMGR_CALLBACK,
		HWA_PP_CMD_CONS_ALL);
}

static void
hwa_pktpgr_pagemgr_pull_rsp(hwa_dev_t *dev, uint8 trans, uint8 pktpgr_trans_id,
	uint8 tagged, uint16 pkt_count, uint16 mpdu_count,
	hwa_pp_lbuf_t *pktlist_head, hwa_pp_lbuf_t *pktlist_tail)
{
	hwa_pktpgr_t *pktpgr;
	uint16 mpdu;
	hwa_pp_lbuf_t *txlbuf;
	struct spktq temp_q;
	bool pull_mpdu;

	// Audit pre-conditions
	HWA_AUDIT_DEV(dev);

	if (pkt_count == 0) {
		HWA_ERROR(("%s: pkt_count is 0\n", __FUNCTION__));
		return;
	}

	// Special tagged request process
	HWA_ASSERT(tagged == HWA_PP_CMD_TAGGED);

	// Setup locals
	pktpgr = &dev->pktpgr;
	txlbuf = pktlist_head;
	mpdu = 0;

	HWA_INFO((" cmdtype %s\n", trans == HWA_PP_PAGEMGR_PULL? " PULL":
		trans == HWA_PP_PAGEMGR_PULL_KPFL_LINK? " KPFUl_LINK":
		trans == HWA_PP_PAGEMGR_PULL_MPDU? " MPDU": " known"));

	if (trans == HWA_PP_PAGEMGR_PULL_KPFL_LINK) {
		if (PKTLINK(pktlist_tail) == NULL) {
			// No next lbuf for load. Set mapid as invalid.
			pktpgr->tag_pull_next_mapid = HWA_PP_PKT_MAPID_INVALID;
			HWA_INFO((" pkt_count %d without next link\n", pkt_count));
		} else {
			// Still have pkts in HDBM but no valid lbuf to move in.
			// Convert it from link address to pktmapid for future use.
			pktpgr->tag_pull_next_mapid =
				hwa_pktpgr_hdbm_ptr2idx(pktpgr,
				HWA_PTR2UINT(PKTLINK(pktlist_tail)));
			HWA_INFO((" pkt_count %d, next link %d\n",
				pkt_count, pktpgr->tag_pull_next_mapid));

			PKTLINK(pktlist_tail) = NULL;
		}
	} else if (trans == HWA_PP_PAGEMGR_PULL_MPDU) {
#ifdef HWA_PKTPGR_SINGLE_TXLFRAG
		ASSERT(mpdu_count == pkt_count);
#endif /* HWA_PKTPGR_SINGLE_TXLFRAG */
	}

	// HWA_PP_PAGEMGR_PULL and HWA_PP_PAGEMGR_PULL_KPFL_LINK
	// will not pull PKTNEXT, skip the audit.
	if (trans == HWA_PP_PAGEMGR_PULL || trans == HWA_PP_PAGEMGR_PULL_KPFL_LINK) {
		pull_mpdu = FALSE;
	} else {
		pull_mpdu = TRUE;
	}

	while (txlbuf != NULL) {
		mpdu++;

		// Alloc: PULL case.
		HWA_PP_PKT_AUDIT(dev, txlbuf, pull_mpdu, DBM_AUDIT_TX, DBM_AUDIT_2DBM,
			DBM_AUDIT_ALLOC);

		if (pull_mpdu && (mpdu == mpdu_count)) {
			HWA_PP_PKTLIST_TAIL_FIXUP(dev, txlbuf, pktlist_tail);
		}

		if (pull_mpdu) {
			// num_desc will be non-zero if not 3b pkt when doing PGO.
			// Clear it before return to WL layer.
			if (!PKTISHWA3BPKT(dev->osh, txlbuf)) {
				HWA_INFO(("%s: Reset num_desc to 0 for DDBM(%d)\n",
					__FUNCTION__, PKTMAPID(txlbuf)));
				HWAPKTSETNDESC(txlbuf, 0);
			}
		}

		txlbuf = (hwa_pp_lbuf_t *)PKTLINK(txlbuf);
	}

	// Init the temporary q
	spktq_init_list(&temp_q, PKTQ_LEN_MAX, pktlist_head, pktlist_tail, mpdu_count);
	// Add to tag_pull_q
	spktq_enq_list(&pktpgr->tag_pull_q, &temp_q);
	// Deinit the temporary queue
	spktq_deinit(&temp_q);

	switch (trans) {
		case HWA_PP_PAGEMGR_PULL :
		case HWA_PP_PAGEMGR_PULL_KPFL_LINK :
		{
			HWA_PP_DBG(HWA_PP_DBG_MGR_TX, "  <<PAGEMGR::RSP PULL(tagged) :"
				" pkt %3u list[%p(%d) .. %p] <==PULL-RSP(%d)==\n\n",
				pkt_count, pktlist_head, PKTMAPID(pktlist_head),
				pktlist_tail, pktpgr_trans_id);

			/* SPP: Decrement inflight buffer counter */
			wlc_spp_sched_ctr_decr(dev->wlc, SPP_SCHED_SRC_PMP,
				SPP_CTR_INFLIGHT, mpdu_count);
			/* SPP: Increment active buffer counter
			 * ALl Page Mgr Pull requests are accounted under TXP source
			 */
			wlc_spp_sched_ctr_incr(dev->wlc, SPP_SCHED_SRC_TXP_LOCAL,
				SPP_CTR_ACTIVE, mpdu_count);
			break;
		}
		case HWA_PP_PAGEMGR_PULL_MPDU :
		{
			HWA_PP_DBG(HWA_PP_DBG_MGR_TX, "  <<PAGEMGR::RSP PULL_MPDU(tagged) :"
				" pkt %3u list[%p(%d) .. %p] <==PULL-RSP(%d)==\n\n",
				mpdu_count, pktlist_head, PKTMAPID(pktlist_head),
				pktlist_tail, pktpgr_trans_id);

			/* SPP: Decrement inflight buffer counter
			 * 8 in 1 AMSDU, 1 DBM required per mpdu for 320 bytes lfrag
			 */
			wlc_spp_sched_ctr_decr(dev->wlc, SPP_SCHED_SRC_PMP,
				SPP_CTR_INFLIGHT, NUM_TXLFRAG_PER_MPDU * mpdu_count);

			/* SPP: Increment active buffer counter
			 * ALl Page Mgr Pull requests are accounted under TXP source
			 */
			wlc_spp_sched_ctr_incr(dev->wlc, SPP_SCHED_SRC_TXP_LOCAL,
				SPP_CTR_ACTIVE, pkt_count);
			break;
		}
	}
}

static int // HWA_PKTPGR_PAGEMGR_PULL handler
hwa_pktpgr_pagemgr_pull(void *ctx, hwa_dev_t *dev, hwa_pp_cmd_t *pp_cmd)
{
	hwa_pp_pagemgr_rsp_pull_t *pull = &pp_cmd->pagemgr_rsp_pull;

	HWA_FTRACE(HWApp);
	HWA_ASSERT((pull->trans == HWA_PP_PAGEMGR_PULL) ||
	           (pull->trans == HWA_PP_PAGEMGR_PULL_KPFL_LINK) ||
	           (pull->trans == HWA_PP_PAGEMGR_PULL_MPDU));

	if (pull->tagged == HWA_PP_CMD_TAGGED) {
		HWA_COUNT_DEC(dev->pktpgr.tag_pull_req, 1);
	}

#ifdef HWA_QT_TEST
	if (((pull->trans == HWA_PP_PAGEMGR_PULL) ||
	     (pull->trans == HWA_PP_PAGEMGR_PULL_KPFL_LINK)) &&
	     (pull->swar != 0xBFBF)) {
		HWA_PRINT(" --> ERR: %s(%d): swar 0x%x\n", __FUNCTION__,
			__LINE__, pull->swar);
	}
#endif

	if (pull->trans < HWA_PP_PAGEMGR_PULL_MPDU) {
		pull->mpdu_count = pull->pkt_count;
	}

	// process pull
	hwa_pktpgr_pagemgr_pull_rsp(dev, pull->trans, pull->trans_id,
		pull->tagged, pull->pkt_count, pull->mpdu_count,
		(hwa_pp_lbuf_t*)pull->pktlist_head,
		(hwa_pp_lbuf_t*)pull->pktlist_tail);

	return pull->trans_id;

}   // hwa_pktpgr_pagemgr_pull()

// Wait for all PULL have responsed.
void
hwa_pktpgr_pagemgr_tag_pull_wait_to_finish(hwa_dev_t *dev)
{
	hwa_pktpgr_t *pktpgr;

	HWA_FTRACE(HWApp);
	HWA_AUDIT_DEV(dev);

	// Setup locals
	pktpgr = &dev->pktpgr;

	if (pktpgr->tag_pull_req <= 0)
		return;

	// Poll until tagged PULL are processed.
	hwa_pktpgr_req_wait_to_finish(dev, &pktpgr->tag_pull_req,
		hwa_pktpgr_pagemgr_rsp_ring, "Pull(Tag)", HWA_PKTPGR_PAGEMGR_CALLBACK,
		HWA_PP_CMD_CONS_ALL);

}

// PUSH packet from DDBM to HDBM, HW will free pkt in DDBM.
static void // Push request
_hwa_pktpgr_pagemgr_push_req(hwa_dev_t *dev, uint8 tagged,
	void *pktlist_head, void *pktlist_tail, uint16 pkt_count,
	uint16 mpdu_count, uint16 prev_pkt_mapid, hwa_pp_pagemgr_cmd_t pagemgr_cmd)
{
	hwa_pp_pagemgr_req_push_t req;
	int trans_id, req_loop;

	HWA_FTRACE(HWApp);
	HWA_ASSERT(dev != (struct hwa_dev *)NULL);
	HWA_ASSERT(pkt_count != 0);
	HWA_ASSERT((pagemgr_cmd == HWA_PP_PAGEMGR_PUSH) ||
	           (pagemgr_cmd == HWA_PP_PAGEMGR_PUSH_PKTTAG) ||
	           (pagemgr_cmd == HWA_PP_PAGEMGR_PUSH_MPDU));

	// PUSH Request
	req.trans        = pagemgr_cmd;
	req.pkt_count    = pkt_count;
	req.pktlist_head = (uint32)pktlist_head;
	req.pktlist_tail = (uint32)pktlist_tail;
	req.tagged       = tagged;
#ifdef HWA_QT_TEST
	if (((pagemgr_cmd == HWA_PP_PAGEMGR_PUSH) ||
	     (pagemgr_cmd == HWA_PP_PAGEMGR_PUSH_PKTTAG))) {
		req.swar = 0xBFBF;
	}
#endif
	if (pagemgr_cmd == HWA_PP_PAGEMGR_PUSH_MPDU) {
		req.mpdu_count = mpdu_count;
		req.prev_pkt_mapid = prev_pkt_mapid;
	}

	req_loop = HWA_LOOPCNT;

#ifdef HWA_PKTPGR_DBM_AUDIT_ENABLED
{
	uint16 mpdu;
	void *txlbuf;
	txlbuf = pktlist_head;
	bool pktnext;

	if (pagemgr_cmd == HWA_PP_PAGEMGR_PUSH_MPDU) {
		pktnext = TRUE;
	} else {
		pktnext = FALSE;
	}

	// Free: Push case.
	for (mpdu = 0; mpdu < mpdu_count; mpdu++) {
		HWA_PP_PKT_AUDIT(dev, txlbuf, pktnext, DBM_AUDIT_TX, DBM_AUDIT_2DBM,
			DBM_AUDIT_FREE);
		txlbuf = (hwa_pp_lbuf_t *)PKTLINK(txlbuf);
	}
}
#endif /* HWA_PKTPGR_DBM_AUDIT_ENABLED */

req_again:
	trans_id = hwa_pktpgr_request(dev, hwa_pktpgr_pagemgr_req_ring, &req);
	if (trans_id == HWA_FAILURE) {
		if (--req_loop > 0) {
			OSL_DELAY(10);
			goto req_again;
		}
		HWA_ERROR((">>PAGEMGR::REQ PUSH failure: pkts<%d> list[%p(%d) .. %p(%d)]\n",
			pkt_count, pktlist_head, PKTMAPID(pktlist_head), pktlist_tail,
			PKTMAPID(pktlist_tail)));
		HWA_ASSERT(0);
		return;
	}

	if (tagged == HWA_PP_CMD_NOT_TAGGED) {
	} else {
		HWA_COUNT_INC(dev->pktpgr.tag_push_req, 1);
	}

	HWA_PP_DBG(HWA_PP_DBG_MGR_TX, "  >>PAGEMGR::REQ%sPUSH%s(%s) : pkts %3u "
		"list[0x%p(%d) .. 0x%p(%d)] ==PUSH-REQ(%d)==>\n\n",
		(pagemgr_cmd == HWA_PP_PAGEMGR_PUSH_PKTTAG) ? " PKTTAG " : " ",
		(pagemgr_cmd == HWA_PP_PAGEMGR_PUSH_MPDU) ? "_MPDU" : "",
		(tagged == HWA_PP_CMD_TAGGED) ? "tagged" : "",
		pkt_count, pktlist_head, PKTMAPID(pktlist_head),
		pktlist_tail, PKTMAPID(pktlist_tail), trans_id);
}   // _hwa_pktpgr_pagemgr_push_req()

// PUSH packet from DDBM to HDBM, HW will free pkt in DDBM.
void // Push request
hwa_pktpgr_pagemgr_push_req(hwa_dev_t *dev, uint8 tagged,
	void *pktlist_head, void *pktlist_tail, uint16 pkt_count,
	uint16 mpdu_count)
{
	_hwa_pktpgr_pagemgr_push_req(dev, tagged, pktlist_head, pktlist_tail,
		pkt_count, mpdu_count, HWA_PP_PKT_MAPID_INVALID, HWA_PP_PAGEMGR_PUSH);
	// Wait for PUSH complete before return.
	hwa_pktpgr_pagemgr_tag_push_wait_to_finish(dev);
}

// PUSH pkttag part of packet from DDBM to HDBM, HW will free pkt in DDBM.
void // PUSH pkttag part
hwa_pktpgr_pagemgr_push_pkttag_req(hwa_dev_t *dev, uint8 tagged,
	void *pktlist_head, void *pktlist_tail, uint16 pkt_count,
	uint16 mpdu_count)
{
	_hwa_pktpgr_pagemgr_push_req(dev, tagged, pktlist_head, pktlist_tail,
		pkt_count, mpdu_count, HWA_PP_PKT_MAPID_INVALID, HWA_PP_PAGEMGR_PUSH_PKTTAG);
	// Wait for PUSH complete before return.
	hwa_pktpgr_pagemgr_tag_push_wait_to_finish(dev);
}

// PUSH packet from DDBM to HDBM, HW will free pkt in DDBM.
void // Push MPDU request
hwa_pktpgr_pagemgr_push_mpdu_req(hwa_dev_t *dev, uint8 tagged,
	void *pktlist_head, void *pktlist_tail, uint16 pkt_count,
	uint16 mpdu_count, uint16 prev_pkt_mapid)
{
	_hwa_pktpgr_pagemgr_push_req(dev, tagged, pktlist_head, pktlist_tail,
		pkt_count, mpdu_count, prev_pkt_mapid, HWA_PP_PAGEMGR_PUSH_MPDU);
	// Wait for PUSH complete before return.
	hwa_pktpgr_pagemgr_tag_push_wait_to_finish(dev);
}

// PULL packet from HDBM to DDBM.
static uint16
_hwa_pktpgr_pagemgr_pull_req(hwa_dev_t *dev, uint8 trans, uint8 tagged,
	uint16 pkt_mapid, uint16 ddbm_cons, uint16 swar)
{
	hwa_pktpgr_t *pktpgr;
	hwa_pp_pagemgr_req_pull_t req;
	int trans_id;
	uint16 mpdu_cnt;

	// Setup locals
	pktpgr = &dev->pktpgr;

	if (trans == HWA_PP_PAGEMGR_PULL_MPDU) {
		/* Round off to a lower even number. mpdu_cnt = ddbm_cons / NUM_TXLFRAG_PER_MPDU */
		mpdu_cnt = ddbm_cons / NUM_TXLFRAG_PER_MPDU;
		ddbm_cons = mpdu_cnt * NUM_TXLFRAG_PER_MPDU;
		if (mpdu_cnt == 0) {
			return 0;
		}
	} else {
		mpdu_cnt = ddbm_cons;
	}

	req.trans        = trans;
	req.tagged       = tagged;
	req.mpdu_count   = mpdu_cnt;
	req.pkt_mapid	 = pkt_mapid;
#ifdef HWA_QT_TEST
	req.swar	 = swar;
#endif

	ASSERT(pktpgr->tag_pull_req <= 1);
	if (pktpgr->tag_pull_req == 1) {
		return 0;
	}

	trans_id = hwa_pktpgr_request(dev, hwa_pktpgr_pagemgr_req_ring, &req);
	if (trans_id == HWA_FAILURE) {
		/* Failed request */
		return 0;
	}

	HWA_COUNT_INC(pktpgr->tag_pull_req, 1);

	switch (trans) {
		case HWA_PP_PAGEMGR_PULL:
		case HWA_PP_PAGEMGR_PULL_KPFL_LINK:
			HWA_PP_DBG(HWA_PP_DBG_MGR_TX, "  >>PAGEMGR::REQ PULL(tagged) :"
				" pkt_mapid 0x%x ==PULL-REQ(%d)==>\n\n",
				pkt_mapid, trans_id);
			break;
		case HWA_PP_PAGEMGR_PULL_MPDU:
			HWA_PP_DBG(HWA_PP_DBG_MGR_TX, "  >>PAGEMGR::REQ PULL_MPDU(tagged) :"
				" pkt_mapid 0x%x ==PULL-REQ(%d)==>\n\n",
				pkt_mapid, trans_id);
			break;
	}

	return ddbm_cons;
}

static int
hwa_pktpgr_pagemgr_pull_req(hwa_dev_t *dev, uint8 trans, uint8 tagged,
	uint16 pkt_mapid, uint16 mpdu_cnt, uint16 swar, bool use_resv_pool)
{
	hwa_pktpgr_t *pktpgr;
	uint16 ddbm_cons;
	uint16 num_lfrag_per_mpdu;

	HWA_FTRACE(HWApp);
	HWA_AUDIT_DEV(dev);

	// Setup locals
	pktpgr = &dev->pktpgr;

	if (trans == HWA_PP_PAGEMGR_PULL_MPDU) {
		num_lfrag_per_mpdu = NUM_TXLFRAG_PER_MPDU;
	} else {
		num_lfrag_per_mpdu = 1;
	}

	ddbm_cons = mpdu_cnt * num_lfrag_per_mpdu;

	/* Submit SPP Page Mgr Pull request */
	wlc_spp_pmp_req(dev->wlc, HWA_PP_TRANS(trans, tagged), pkt_mapid, ddbm_cons, swar);

	/* Force schedule PMP source */
	wlc_spp_schedule_ovr(dev->wlc, SPP_SCHED_SRC_PMP, use_resv_pool);

	/* Delete remaining SPP Page Mgr Pull request for PULL */
	wlc_spp_pmp_delete(dev->wlc);

	if (pktpgr->tag_pull_req) {
		// Let HWA process one pull request at a time. Wait for tag PULL resp.
		hwa_pktpgr_pagemgr_tag_pull_wait_to_finish(dev);
		return BCME_OK;
	} else {
		return BCME_NORESOURCE;
	}
}

#ifdef HWA_PKTPGR_PQP
#ifdef HWA_PKTPGR_PQP_PQC_USE_SW
static void
_hwa_pktpgr_pagemgr_pqc_audit(hwa_pktpgr_t *pktpgr, uint16 pqc_id, const char *who)
{
	hwa_pp_pqc_t  *pqc_sw = &pktpgr->pqc_sw_table[pqc_id];
	hwa_pp_pqc_t  *pqc_hw = &pktpgr->pqc_hw_table[pqc_id];
	hwa_dev_t *dev = CONTAINEROF(pktpgr, hwa_dev_t, pktpgr);

	OSL_CACHE_INV(dev->osh, pqc_hw, sizeof(hwa_pp_pqc_t));
	if (pqc_sw->hbm_mpdu_count != pqc_hw->hbm_mpdu_count) {
		// Delay 10 usec and read again.
		OSL_DELAY(10);
		OSL_CACHE_INV(dev->osh, pqc_hw, sizeof(hwa_pp_pqc_t));
	}

	if ((pqc_sw->hbm_pktid_head != pqc_hw->hbm_pktid_head) ||
		(pqc_sw->hbm_pktid_tail != pqc_hw->hbm_pktid_tail) ||
		(pqc_sw->hbm_mpdu_count != pqc_hw->hbm_mpdu_count) ||
		(pqc_sw->hbm_pkt_cnt != pqc_hw->hbm_pkt_cnt)) {
		// Remove it when HW fix it.
		if (pqc_sw->hbm_mpdu_count) {
			HWA_PRINT("PQC%d:%s context out of sync SW<0x%x:0x%x:%d>"
				" HW<0x%x:0x%x:%d>\n", pqc_id, who,
				pqc_sw->hbm_pktid_head, pqc_sw->hbm_pktid_tail,
				pqc_sw->hbm_mpdu_count, pqc_hw->hbm_pktid_head,
				pqc_hw->hbm_pktid_tail, pqc_hw->hbm_mpdu_count);
			bcopy(pqc_sw, pqc_hw, sizeof(hwa_pp_pqc_t));
			dsb();
			OSL_CACHE_FLUSH(dev->osh, pqc_hw, sizeof(hwa_pp_pqc_t));
		}
	}
}

static void
_hwa_pktpgr_pagemgr_pqc_push_upd_sw(hwa_pktpgr_t *pktpgr, uint16 pqc_id,
	uint16 pqc_mode, uint16 hbm_pktid_head, uint16 hbm_pktid_tail,
	uint16 hbm_mpdu_count, uint16 hbm_pkt_cnt)
{
	hwa_pp_pqc_t  *pqc_sw = &pktpgr->pqc_sw_table[pqc_id];

	if (pqc_sw->hbm_mpdu_count == 0) {
		pqc_sw->hbm_mpdu_count = hbm_mpdu_count;
		pqc_sw->hbm_pkt_cnt = hbm_pkt_cnt;
		pqc_sw->hbm_pktid_head = hbm_pktid_head;
		pqc_sw->hbm_pktid_tail = hbm_pktid_tail;
	} else {
		pqc_sw->hbm_mpdu_count += hbm_mpdu_count;
		pqc_sw->hbm_pkt_cnt += hbm_pkt_cnt;
		if (pqc_mode == HWA_PP_PQC_APPEND) {
			pqc_sw->hbm_pktid_tail = hbm_pktid_tail;
		} else {
			pqc_sw->hbm_pktid_head = hbm_pktid_head;
		}
	}
}

static void
_hwa_pktpgr_pagemgr_pqc_join_upd_sw(hwa_pktpgr_t *pktpgr, uint16 pqc_mode,
	uint16 pqc_A, uint16 pqc_B)
{
	hwa_pp_pqc_t  *pqc_sw_A = &pktpgr->pqc_sw_table[pqc_A];
	hwa_pp_pqc_t  *pqc_sw_B = &pktpgr->pqc_sw_table[pqc_B];

	pqc_sw_A->hbm_mpdu_count += pqc_sw_B->hbm_mpdu_count;
	pqc_sw_A->hbm_pkt_cnt += pqc_sw_B->hbm_pkt_cnt;
	if (pqc_mode == HWA_PP_PQC_APPEND) {
		pqc_sw_A->hbm_pktid_tail = pqc_sw_B->hbm_pktid_tail;
	} else {
		pqc_sw_A->hbm_pktid_head = pqc_sw_B->hbm_pktid_head;
	}
}

static void
_hwa_pktpgr_pagemgr_pqc_pull_upd_sw(hwa_pktpgr_t *pktpgr, uint16 pqc_id,
	uint16 hbm_mpdu_count)
{
	hwa_pp_pqc_t  *pqc_sw = &pktpgr->pqc_sw_table[pqc_id];
	ASSERT(pqc_sw->hbm_mpdu_count >= hbm_mpdu_count);
	pqc_sw->hbm_mpdu_count -= hbm_mpdu_count;
}

static void
_hwa_pktpgr_pagemgr_pqc_pull_rsp_upd_sw(hwa_pktpgr_t *pktpgr, uint16 pqc_id,
	uint16 pkt_count, uint16 pktlist_tail_mapid)
{
	hwa_pp_pqc_t *pqc_sw;
	uint64 haddr_u64;
	hwa_pp_lbuf_control_t lfrag_control;

	pqc_sw = &pktpgr->pqc_sw_table[pqc_id];

	ASSERT(pqc_sw->hbm_pkt_cnt >= pkt_count);
	pqc_sw->hbm_pkt_cnt -= pkt_count;

	// Use sbtopcie to read the correct link form HME.
	HADDR64_TO_U64(pktpgr->hostpktpool_haddr64, haddr_u64);
	haddr_u64 += (uint64)pktlist_tail_mapid * sizeof(hwa_pp_lbuf_t);
	sbtopcie_cpy((uintptr)&lfrag_control, haddr_u64, 12, SBTOPCIE_DIR_H2D);
	if (lfrag_control.link != NULL) {
		pqc_sw->hbm_pktid_head =
			hwa_pktpgr_hdbm_ptr2idx(pktpgr, (uint32)lfrag_control.link);
	}

	_hwa_pktpgr_pagemgr_pqc_audit(pktpgr, pqc_id, "PULL");
}
#endif /* HWA_PKTPGR_PQP_PQC_USE_SW */

#ifdef HWA_PKTPGR_PQP_AUDIT
/* Audit PQC HDBM */
static inline void
_hwa_pktpgr_pagemgr_pqc_hdbm_audit(hwa_pktpgr_t *pktpgr, uint32 pkt_mapid, const bool alloc)
{
	if ((pkt_mapid >= pktpgr->hostpktpool_max) || (pkt_mapid == 0)) {
		HWA_PRINT("PQC: Invalid HDBM bufidx<%d>, %s\n",
			pkt_mapid, alloc ? "alloc" : "free");
		goto audit_fail;
	}

	if (alloc) {
		if (!bcm_mwbmap_isfree(pktpgr->pqc_hdbm_map, pkt_mapid)) {
			HWA_PRINT("PQC_PUSH: Get duplicate HDBM<%d>\n", pkt_mapid);
			goto audit_fail;
		}
		bcm_mwbmap_force(pktpgr->pqc_hdbm_map, pkt_mapid);
	} else {
		if (bcm_mwbmap_isfree(pktpgr->pqc_hdbm_map, pkt_mapid)) {
			HWA_PRINT("PQC_PULL: Double free HDBM<%d>\n", pkt_mapid);
			goto audit_fail;
		}
		bcm_mwbmap_free(pktpgr->pqc_hdbm_map, pkt_mapid);
	}

	return;
audit_fail:
	hwa_pktpgr_dump_and_halt(pktpgr, hwa_pktpgr_pagemgr_req_ring, TRUE, FALSE);
}
#else
#define _hwa_pktpgr_pagemgr_pqc_hdbm_audit(pktpgr, pkt_mapid, alloc) do {} while (0)
#endif /* HWA_PKTPGR_PQP_AUDIT */

// NOTE: pktlist_head and pktlist_tail address space are in HDBM.
// In PUSH req the packet in DDBM will be freed by HW.
static void
hwa_pktpgr_pagemgr_pqc_push_rsp(hwa_dev_t *dev, uint8 trans, uint8 pktpgr_trans_id,
	uint8 tagged, uint16 pqc_id, uint8 mode, uint16 mpdu_count, uint16 pkt_count,
	uint16 pktlist_head_mapid, uint16 pktlist_tail_mapid)
{
	hwa_pktpgr_t *pktpgr;

	// Audit pre-conditions
	HWA_AUDIT_DEV(dev);

	// Setup locals
	pktpgr = &dev->pktpgr;

	HWA_COUNT_DEC(pktpgr->pqc_push_req, 1);

	/* Decrement active buffer counter */
	wlc_spp_sched_ctr_decr(dev->wlc, SPP_SCHED_SRC_TXP_LOCAL,
		SPP_CTR_ACTIVE, pkt_count);

	HWA_PP_DBG(HWA_PP_DBG_MGR_TX, "  <<PAGEMGR::RSP PQC_PUSH : mpdu %3u pkt %3u "
		"list[%d .. %d] pqc_id %3u mode %d <==PUSH-RSP(%d)==\n\n",
		mpdu_count, pkt_count, pktlist_head_mapid, pktlist_tail_mapid, pqc_id,
		mode, pktpgr_trans_id);

#ifdef HWA_PKTPGR_PQP_PQC_USE_SW
	_hwa_pktpgr_pagemgr_pqc_audit(pktpgr, pqc_id, "PUSH");
#endif

#ifdef HNDPQP
	// Invoke pqp_pgi_wake when DDBM are released to HWA.
	pktpgr->pqp_pgi_wake = TRUE;
#endif

#ifdef HWA_QT_TEST
	if (pktpgr->pqc_loopback) {
		hwa_pktpgr_pqc_loopback_test(dev);
	}
#endif
}

static int // HWA_PP_PAGEMGR_PQC_PUSH handler
hwa_pktpgr_pagemgr_pqc_push(void *ctx, hwa_dev_t *dev, hwa_pp_cmd_t *pp_cmd)
{
	hwa_pp_pagemgr_rsp_pqc_push_t *push = &pp_cmd->pagemgr_rsp_pqc_push;

	HWA_FTRACE(HWApp);
	HWA_ASSERT(push->trans == HWA_PP_PAGEMGR_PQC_PUSH);

	hwa_pktpgr_pagemgr_pqc_push_rsp(dev, push->trans, push->trans_id, push->tagged,
		push->pqc_id, push->mode, push->mpdu_count, push->pkt_count,
		push->pktlist_head_mapid, push->pktlist_tail_mapid);

	return push->trans_id;

}   // hwa_pktpgr_pagemgr_pqc_push()

static void
hwa_pktpgr_pagemgr_pqc_join_rsp(hwa_dev_t *dev, uint8 trans, uint8 pktpgr_trans_id,
	uint8 tagged, uint16 pqc_id, uint8 mode, uint16 mpdu_count, uint16 pkt_count)
{
	hwa_pktpgr_t *pktpgr;

	// Audit pre-conditions
	HWA_AUDIT_DEV(dev);

	// Setup locals
	pktpgr = &dev->pktpgr;

	HWA_COUNT_DEC(pktpgr->pqc_join_req, 1);

	HWA_PP_DBG(HWA_PP_DBG_MGR_TX, "  <<PAGEMGR::RSP PQC_JOIN : mpdu %3u "
		"pkt %3u pqc_id %3u mode %d <==JOIN-RSP(%d)==\n\n",
		mpdu_count, pkt_count, pqc_id, mode, pktpgr_trans_id);

#ifdef HWA_PKTPGR_PQP_PQC_USE_SW
	_hwa_pktpgr_pagemgr_pqc_audit(pktpgr, pqc_id, "JOIN");
#endif

#ifdef HWA_QT_TEST
	if (pktpgr->pqc_loopback) {
		hwa_pktpgr_pqc_loopback_test(dev);
	}
#endif
}

static int // HWA_PP_PAGEMGR_PQC_JOIN handler
hwa_pktpgr_pagemgr_pqc_join(void *ctx, hwa_dev_t *dev, hwa_pp_cmd_t *pp_cmd)
{
	hwa_pp_pagemgr_rsp_pqc_join_t *join = &pp_cmd->pagemgr_rsp_pqc_join;

	HWA_FTRACE(HWApp);
	HWA_ASSERT(join->trans == HWA_PP_PAGEMGR_PQC_JOIN);

	hwa_pktpgr_pagemgr_pqc_join_rsp(dev, join->trans, join->trans_id, join->tagged,
		join->pqc_A, join->mode, join->mpdu_count, join->pkt_count);

	return join->trans_id;

}   // hwa_pktpgr_pagemgr_pqc_join()

static void
hwa_pktpgr_pagemgr_pqc_pull_rsp(hwa_dev_t *dev, uint8 trans, uint8 pktpgr_trans_id,
	uint8 tagged, uint16 pqc_id, uint16 mpdu_count, uint16 pkt_count,
	hwa_pp_lbuf_t *pktlist_head, hwa_pp_lbuf_t *pktlist_tail)
{
	hwa_pktpgr_t *pktpgr;
	osl_t *osh;
	uint16 mpdu;
	void *txlbuf, *txlbuf_link;
	int16 ddbm_cons;
	struct spktq pull_q;
#ifdef HWA_PKTPGR_PQP_PQC_USE_SW
	uint16 pktlist_tail_mapid;
#endif

	// Audit pre-conditions
	HWA_AUDIT_DEV(dev);

	// Setup locals
	pktpgr = &dev->pktpgr;
	osh = dev->osh;
	mpdu = 0;
	txlbuf = pktlist_head;
#ifdef HWA_PKTPGR_PQP_PQC_USE_SW
	pktlist_tail_mapid = PKTMAPID(pktlist_tail);
#endif

	// Init the temporary q
	spktq_init(&pull_q, PKTQ_LEN_MAX);

	HWA_COUNT_DEC(pktpgr->pqc_pull_req, 1);

	if (pkt_count == 0) {
		HWA_PRINT("%s: pkt_count is 0\n", __FUNCTION__);
		OSL_SYS_HALT();
		return;
	}

	HWA_PP_DBG(HWA_PP_DBG_MGR_TX, "  <<PAGEMGR::RSP PQC_PULL : mpdu %3u pkt %3u "
		"list[%p(%d) .. %p(%d)] pqc_id %3u <==PULL-RSP(%d)==\n\n",
		mpdu_count, pkt_count, pktlist_head, PKTMAPID(pktlist_head),
		pktlist_tail, PKTMAPID(pktlist_tail), pqc_id, pktpgr_trans_id);

	// Sanity check and fixup head and end
	if (PKTLINK(pktlist_tail)) {
		HWA_ERROR(("  <<PAGEMGR::RSP PQC_PULL : mpdu %3u pkt %3u "
			"list[%p .. %p] pqc_id %3u <==PULL-RSP(%d)==\n\n",
			mpdu_count, pkt_count, pktlist_head, pktlist_tail,
			pqc_id, pktpgr_trans_id));
		HWA_PKT_DUMP_EXPR(hwa_txfifo_dump_pkt((void *)pktlist_head, NULL,
			"TXS: head-list", (PKTLINK(pktlist_tail) == (void*)pktlist_tail)));
		HWA_PKT_DUMP_EXPR(hwa_txfifo_dump_pkt((void *)pktlist_tail, NULL,
			"TXS: tail-only", TRUE));
	}
	HWA_ASSERT(PKTLINK(pktlist_tail) == NULL);

	BCM_REFERENCE(ddbm_cons);

#ifdef HWA_PKTPGR_SINGLE_TXLFRAG
	ASSERT(mpdu_count == pkt_count);
#endif /* HWA_PKTPGR_SINGLE_TXLFRAG */

	/* SPP: Decrement inflight buffer counter
	 * 8 in 1 AMSDU, 1 DBM required per mpdu for 320 bytes lfrag
	 */
	wlc_spp_sched_ctr_decr(dev->wlc, SPP_SCHED_SRC_PMP,
		SPP_CTR_INFLIGHT, NUM_TXLFRAG_PER_MPDU * mpdu_count);

	/* SPP: Increment active buffer counter
	 * ALl Page Mgr Pull requests are accounted under TXP source
	 */
	wlc_spp_sched_ctr_incr(dev->wlc, SPP_SCHED_SRC_TXP_LOCAL,
		SPP_CTR_ACTIVE, pkt_count);

	while (txlbuf != NULL) {
		mpdu++;

		// Walk through packet list for
		// 1. DBM audit, 2. packet fix up
		// Alloc: PULL case.
		HWA_PP_PQC_PULL_PKT_FIXUP(dev, pktpgr, txlbuf);

		txlbuf_link = PKTLINK(txlbuf);
		PKTSETLINK(txlbuf, NULL);

		if (mpdu == mpdu_count) {
			HWA_PP_PKTLIST_TAIL_FIXUP(dev, txlbuf, pktlist_tail);
		}

		// num_desc will be non-zero if not 3b pkt when doing PGO.
		// Clear it before return to WL layer.
		if (!PKTISHWA3BPKT(osh, txlbuf)) {
			HWA_INFO(("%s: Reset num_desc to 0 for DDBM(%d)\n",
				__FUNCTION__, PKTMAPID(txlbuf)));
			HWAPKTSETNDESC(txlbuf, 0);
		}

		hwa_txstat_pagein_rsp_fixup(dev, txlbuf);

		spktq_enq(&pull_q, txlbuf);

		txlbuf = txlbuf_link;
	}

#ifdef HWA_PKTPGR_PQP_AUDIT
	if (mpdu != mpdu_count) {
		HWA_PRINT("%s: mpdu(%d) != mpdu_count(%d)\n", __FUNCTION__,
			mpdu, mpdu_count);
		OSL_SYS_HALT();
	}
#endif /* HWA_PKTPGR_PQP_AUDIT */

	ASSERT(mpdu == mpdu_count);

#ifdef HWA_PKTPGR_PQP_PQC_USE_SW
	_hwa_pktpgr_pagemgr_pqc_pull_rsp_upd_sw(pktpgr, pqc_id, pkt_count, pktlist_tail_mapid);
#endif

	if (tagged == HWA_PP_CMD_TAGGED) {
		spktq_enq_list(&pktpgr->tag_pull_q, &pull_q);
	} else {
#ifdef HWA_QT_TEST
		if (pktpgr->pqc_loopback) {
			hwa_pktpgr_pqc_pull_test_rsp(dev, pqc_id, mpdu_count,
				&pull_q);
		} else
#endif
		{
			if (spktq_n_pkts(&pull_q)) {
#if defined(HNDPQP)
				pqp_pgi_pktq_enq_list(pqc_id, &pull_q);
#else
				// Untagged transactions should not happen when PQP is disabled
				OSL_SYS_HALT();
#endif
			}
		}
	}

	// Deinit the temporary q
	spktq_deinit(&pull_q);
}

static int // HWA_PP_PAGEMGR_PQC_PULL handler
hwa_pktpgr_pagemgr_pqc_pull(void *ctx, hwa_dev_t *dev, hwa_pp_cmd_t *pp_cmd)
{
	hwa_pp_pagemgr_rsp_pqc_pull_t *pull = &pp_cmd->pagemgr_rsp_pqc_pull;

	HWA_FTRACE(HWApp);
	HWA_ASSERT(pull->trans == HWA_PP_PAGEMGR_PQC_PULL);

	// process pull
	hwa_pktpgr_pagemgr_pqc_pull_rsp(dev, pull->trans, pull->trans_id,
		pull->tagged, pull->pqc_id, pull->mpdu_count, pull->pkt_count,
		(hwa_pp_lbuf_t*)pull->pktlist_head,
		(hwa_pp_lbuf_t*)pull->pktlist_tail);

	return pull->trans_id;

}   // hwa_pktpgr_pagemgr_pqc_pull()

void
hwa_pktpgr_pagemgr_pqc_reset(struct hwa_dev *dev, uint16 pqc_id)
{
	hwa_pktpgr_t *pktpgr;
	hwa_pp_pqc_t *pqc;

	HWA_FTRACE(HWApp);
	HWA_AUDIT_DEV(dev);

	// Setup locals
	pktpgr = &dev->pktpgr;
	pqc = &pktpgr->pqc_hw_table[pqc_id];

	OSL_CACHE_INV(dev->osh, pqc, sizeof(hwa_pp_pqc_t));
	bzero(pqc, sizeof(hwa_pp_pqc_t));
	dsb();
	OSL_CACHE_FLUSH(dev->osh, pqc, sizeof(hwa_pp_pqc_t));

#ifdef HWA_PKTPGR_PQP_PQC_USE_SW
	bzero(&pktpgr->pqc_sw_table[pqc_id], sizeof(hwa_pp_pqc_t));
#endif

#ifdef HWA_PKTPGR_PQP_AUDIT
	if (pqc->hbm_mpdu_count != 0) {
		HWA_PRINT("%s: reset fail for PQC%d: pkt<%d> mpdu<%d> head<0x%x> tail<0x%x>\n",
			__FUNCTION__, pqc_id, pqc->hbm_pkt_cnt, pqc->hbm_mpdu_count,
			pqc->hbm_pktid_head, pqc->hbm_pktid_tail);
		OSL_SYS_HALT();
	}
#endif /* HWA_PKTPGR_PQP_AUDIT */
}

#ifdef HWA_PKTPGR_PSPL_USE_PQP
static void
hwa_pktpgr_pagemgr_pqc_move(struct hwa_dev *dev, uint16 pqc_id_from, uint16 pqc_id_to)
{
	hwa_pktpgr_t *pktpgr;
	hwa_pp_pqc_t *pqc_from;
	hwa_pp_pqc_t *pqc_to;

	HWA_FTRACE(HWApp);
	HWA_AUDIT_DEV(dev);

	// Setup locals
	pktpgr = &dev->pktpgr;
	pqc_from = &pktpgr->pqc_hw_table[pqc_id_from];
	pqc_to = &pktpgr->pqc_hw_table[pqc_id_to];

	// Reset pqc_id_to content
	hwa_pktpgr_pagemgr_pqc_reset(dev, pqc_id_to);

	// Copy pqc_id_from content to  pqc_id_to content
	OSL_CACHE_INV(dev->osh, pqc_from, sizeof(hwa_pp_pqc_t));
	bcopy(pqc_from, pqc_to, sizeof(hwa_pp_pqc_t));
	dsb();
	OSL_CACHE_FLUSH(dev->osh, pqc_to, sizeof(hwa_pp_pqc_t));

	// Reset pqc_id_from content
	hwa_pktpgr_pagemgr_pqc_reset(dev, pqc_id_from);
}
#endif /* HWA_PKTPGR_PSPL_USE_PQP */

static void
_hwa_pktpgr_pagemgr_pqc_push_req(hwa_dev_t *dev, uint8 tagged,
	uint16 pqc_id, uint16 pqc_mode, uint16 mpdu_count, uint16 pkt_count,
	void *pktlist_head, void *pktlist_tail)
{
	hwa_pktpgr_t *pktpgr;
	hwa_pp_pagemgr_req_pqc_push_t req;
	int trans_id, req_loop;

	HWA_FTRACE(HWApp);
	HWA_AUDIT_DEV(dev);

	// Setup locals
	pktpgr = &dev->pktpgr;

#ifdef HWA_PKTPGR_PQP_AUDIT
	if ((mpdu_count == 0) || (pkt_count == 0) || (pktlist_head == NULL) ||
		(pktlist_tail == NULL) || (pqc_id >= pktpgr->pqc_table_max)) {
		HWA_PRINT(">>PAGEMGR::PQC_PUSH invalid parameter: mpdu %3u pkt %3u "
			"list[0x%p .. 0x%p] pqc_id %3u mode %d\n",
			mpdu_count, pkt_count, pktlist_head, pktlist_tail, pqc_id, pqc_mode);
		OSL_SYS_HALT();
	}
#endif /* HWA_PKTPGR_PQP_AUDIT */

#ifdef HWA_PKTPGR_PQP_PQC_USE_SW
	_hwa_pktpgr_pagemgr_pqc_push_upd_sw(pktpgr, pqc_id, pqc_mode,
		PKTMAPID(pktlist_head), PKTMAPID(pktlist_tail),
		mpdu_count, pkt_count);
#endif

	// PUSH Request
	req.trans        = HWA_PP_PAGEMGR_PQC_PUSH;
	req.tagged       = tagged;
	req.pqc_id       = pqc_id;
	req.mode         = pqc_mode;
	req.sz	         = HWA_PP_PQC_LBUF_SIZE0;
	req.mpdu_count   = mpdu_count;
	req.pkt_count    = pkt_count;
	req.pktlist_head = (uint32)pktlist_head;
	req.pktlist_tail = (uint32)pktlist_tail;

	req_loop = HWA_LOOPCNT;

#if defined(HWA_PKTPGR_DBM_AUDIT_ENABLED) || defined(HWA_PKTPGR_PQP_AUDIT)
{
	uint16 mpdu;
	void *txlbuf;
	txlbuf = pktlist_head;
	// Free: Push case.
	for (mpdu = 0; mpdu < mpdu_count; mpdu++) {
		HWA_PP_PQC_PUSH_PKT_AUDIT(dev, pktpgr, txlbuf);
		txlbuf = (hwa_pp_lbuf_t *)PKTLINK(txlbuf);
	}
}
#endif /* HWA_PKTPGR_DBM_AUDIT_ENABLED || HWA_PKTPGR_PQP_AUDIT */

req_again:
	trans_id = hwa_pktpgr_request(dev, hwa_pktpgr_pagemgr_req_ring, &req);
	if (trans_id == HWA_FAILURE) {
		if (--req_loop > 0) {
			OSL_DELAY(10);
			goto req_again;
		}
		HWA_ERROR((">>PAGEMGR::REQ PUSH failure: pkts<%d> list[%p(%d) .. %p(%d)]\n",
			mpdu_count, pktlist_head, PKTMAPID(pktlist_head), pktlist_tail,
			PKTMAPID(pktlist_tail)));
		HWA_ASSERT(0);
		return;
	}

	HWA_PP_DBG(HWA_PP_DBG_MGR_TX, "  >>PAGEMGR::PQC_PUSH : mpdu %3u pkt %3u "
		"list[0x%p(%d) .. 0x%p(%d)] pqc_id %3u mode %d ==PUSH-REQ(%d)==>\n\n",
		mpdu_count, pkt_count, pktlist_head, PKTMAPID(pktlist_head),
		pktlist_tail, PKTMAPID(pktlist_tail), pqc_id,
		pqc_mode, trans_id);

	HWA_COUNT_INC(pktpgr->pqc_push_req, 1);

#ifdef HWA_QT_TEST
	if (pktpgr->pqc_loopback) {
		HWA_COUNT_INC(pktpgr->pqc_mpdu_count, mpdu_count);
	}
#endif
}

static void
_hwa_pktpgr_pagemgr_pqc_join_req(struct hwa_dev *dev, uint8 tagged, uint16 pqc_mode,
	uint16 pqc_A, uint16 pqc_B)
{
	hwa_pktpgr_t *pktpgr;
	hwa_pp_pagemgr_req_pqc_join_t req;
	int trans_id, req_loop;

	HWA_FTRACE(HWApp);
	HWA_AUDIT_DEV(dev);

	// Setup locals
	pktpgr = &dev->pktpgr;

#ifdef HWA_PKTPGR_PQP_PQC_USE_SW
	_hwa_pktpgr_pagemgr_pqc_join_upd_sw(pktpgr, pqc_mode, pqc_A, pqc_B);
#endif

	// JOIN Request
	req.trans        = HWA_PP_PAGEMGR_PQC_JOIN;
	req.tagged	 = tagged;
	req.mode         = pqc_mode;
	req.pqc_A        = pqc_A;
	req.pqc_B        = pqc_B;

	req_loop = HWA_LOOPCNT;

req_again:
	trans_id = hwa_pktpgr_request(dev, hwa_pktpgr_pagemgr_req_ring, &req);
	if (trans_id == HWA_FAILURE) {
		if (--req_loop > 0) {
			OSL_DELAY(10);
			goto req_again;
		}
		HWA_ERROR((">>PAGEMGR::REQ JOIN failure: PQC_A<%3u> PQC_B<%3u>\n",
			pqc_A, pqc_B));
		HWA_ASSERT(0);
		return;
	}

	HWA_COUNT_INC(pktpgr->pqc_join_req, 1);

	HWA_PP_DBG(HWA_PP_DBG_MGR_TX, "  >>PAGEMGR::PQC_JOIN : PQC_A<%3u> "
		"PQC_B<%3u> mode %d ==JOIN-REQ(%d)==>\n\n", pqc_A, pqc_B, pqc_mode, trans_id);
}

static uint16
_hwa_pktpgr_pagemgr_pqc_pull_req(hwa_dev_t *dev, uint8 tagged,
	uint16 pqc_id_ctx, uint16 ddbm_cons)
{
	hwa_pktpgr_t *pktpgr;
	hwa_pp_pagemgr_req_pqc_pull_t req;
	int trans_id;
	uint16 mpdu_cnt;

	// Setup locals
	pktpgr = &dev->pktpgr;

	/* Round off to a lower even number. mpdu_cnt = ddbm_cons / NUM_TXLFRAG_PER_MPDU */
	mpdu_cnt = ddbm_cons / NUM_TXLFRAG_PER_MPDU;
	ddbm_cons = mpdu_cnt * NUM_TXLFRAG_PER_MPDU;
	if (mpdu_cnt == 0) {
		return 0;
	}

	req.trans        = HWA_PP_PAGEMGR_PQC_PULL;
	req.tagged       = tagged;
	req.pqc_id_ctx   = pqc_id_ctx;
	req.mpdu_count   = mpdu_cnt; // mpdu_count base actually.

	ASSERT(pktpgr->pqc_pull_req <= 1);
	if (pktpgr->pqc_pull_req == 1) {
		return 0;
	}

	trans_id = hwa_pktpgr_request(dev, hwa_pktpgr_pagemgr_req_ring, &req);
	if (trans_id == HWA_FAILURE) {
		/* Failed request */
		return 0;
	}

	HWA_COUNT_INC(pktpgr->pqc_pull_req, 1);

	HWA_PP_DBG(HWA_PP_DBG_MGR_TX, "  >>PAGEMGR::PQC_PULL : mpdu %3u "
		"pqc_id %3u ==PULL-REQ(%d)==>\n\n", mpdu_cnt,
		req.pqc_id, trans_id);

#ifdef HWA_PKTPGR_PQP_PQC_USE_SW
	_hwa_pktpgr_pagemgr_pqc_pull_upd_sw(pktpgr, req.pqc_id, mpdu_cnt);
#endif

	return ddbm_cons;
}

static void
hwa_pktpgr_pagemgr_pqc_push_req(struct hwa_dev *dev, uint8 tagged,
	uint16 pqc_id, uint16 pqc_mode, uint16 mpdu_count, uint16 pkt_count,
	void *pktlist_head, void *pktlist_tail)
{
	_hwa_pktpgr_pagemgr_pqc_push_req(dev, tagged, pqc_id, pqc_mode,
		mpdu_count, pkt_count, pktlist_head, pktlist_tail);
	// Make sure push request done.
	hwa_pktpgr_pagemgr_pqc_push_wait_to_finish(dev);
}

static int
hwa_pktpgr_pagemgr_pqc_pull_req(struct hwa_dev *dev, uint8 tagged,
	uint16 pqc_id, uint16 mpdu_count, bool use_resv_pool)
{
	hwa_pktpgr_t *pktpgr;
	uint16 ddbm_cons;
	uint16 pqc_id_ctx;

	HWA_FTRACE(HWApp);
	HWA_AUDIT_DEV(dev);

	// Setup locals
	pktpgr = &dev->pktpgr;

	pqc_id_ctx = pqc_id | (HWA_PP_PQC_LBUF_SIZE0 << 14);

	ddbm_cons = mpdu_count * NUM_TXLFRAG_PER_MPDU;

	/* Submit SPP Page Mgr Pull request */
	wlc_spp_pmp_req(dev->wlc, HWA_PP_TRANS(HWA_PP_PAGEMGR_PQC_PULL, tagged),
		pqc_id_ctx, ddbm_cons, 0);

	/* Force schedule PMP source */
	wlc_spp_schedule_ovr(dev->wlc, SPP_SCHED_SRC_PMP, use_resv_pool);

	/* Delete remaining SPP Page Mgr Pull request for PQC PULL */
	wlc_spp_pmp_delete(dev->wlc);

	if (pktpgr->pqc_pull_req > 0) {
		// Let HWA process one pull request at a time.
		hwa_pktpgr_pagemgr_pqc_pull_wait_to_finish(dev);
		return BCME_OK;
	} else {
		return BCME_NORESOURCE;
	}
}

// Wait for all PQC_PUSH request responsed.
void
hwa_pktpgr_pagemgr_pqc_push_wait_to_finish(struct hwa_dev *dev)
{
	hwa_pktpgr_t *pktpgr;

	HWA_FTRACE(HWApp);
	HWA_AUDIT_DEV(dev);

	// Setup locals
	pktpgr = &dev->pktpgr;

	if (pktpgr->pqc_push_req <= 0)
		return;

	// Poll until PQC PUSH are processed.
	hwa_pktpgr_req_wait_to_finish(dev, &pktpgr->pqc_push_req,
		hwa_pktpgr_pagemgr_rsp_ring, "PQCPUSH",
		HWA_PKTPGR_PAGEMGR_CALLBACK, HWA_PP_PAGEMGR_PQC_PUSH);
}

// Wait for all PQC_JOIN request responsed.
void
hwa_pktpgr_pagemgr_pqc_join_wait_to_finish(struct hwa_dev *dev)
{
	hwa_pktpgr_t *pktpgr;

	HWA_FTRACE(HWApp);
	HWA_AUDIT_DEV(dev);

	// Setup locals
	pktpgr = &dev->pktpgr;

	if (pktpgr->pqc_join_req <= 0)
		return;

	// Poll until PQC PULL are processed.
	hwa_pktpgr_req_wait_to_finish(dev, &pktpgr->pqc_join_req,
		hwa_pktpgr_pagemgr_rsp_ring, "PQCJOIN",
		HWA_PKTPGR_PAGEMGR_CALLBACK, HWA_PP_PAGEMGR_PQC_JOIN);
}

// Wait for all PQC_PULL request responsed.
void
hwa_pktpgr_pagemgr_pqc_pull_wait_to_finish(struct hwa_dev *dev)
{
	hwa_pktpgr_t *pktpgr;

	HWA_FTRACE(HWApp);
	HWA_AUDIT_DEV(dev);

	// Setup locals
	pktpgr = &dev->pktpgr;

	if (pktpgr->pqc_pull_req <= 0)
		return;

	// Poll until PQC PULL are processed.
	hwa_pktpgr_req_wait_to_finish(dev, &pktpgr->pqc_pull_req,
		hwa_pktpgr_pagemgr_rsp_ring, "PQCPULL",
		HWA_PKTPGR_PAGEMGR_CALLBACK, HWA_PP_PAGEMGR_PQC_PULL);
}

#ifdef HWA_PKTPGR_PUQ2PQC
static void
hwa_pktpgr_pagemgr_puq2pqc_rsp(hwa_dev_t *dev, uint8 trans, uint8 pktpgr_trans_id,
	uint8 tagged, uint16 pqc_id, uint8 mode, uint16 mpdu_count, uint16 pkt_count,
	uint16 pktlist_head_mapid, uint16 pktlist_tail_mapid)
{
	hwa_pktpgr_t *pktpgr;

	// Audit pre-conditions
	HWA_AUDIT_DEV(dev);

	// Setup locals
	pktpgr = &dev->pktpgr;

	HWA_COUNT_DEC(pktpgr->puq2pqc_req, 1);

	HWA_PP_DBG(HWA_PP_DBG_MGR_TX, "  <<PAGEMGR::RSP PUQ2PQC : mpdu %3u pkt %3u "
		"list[%d .. %d] pqc_id %3u mode %d <==PUSH-RSP(%d)==\n\n",
		mpdu_count, pkt_count, pktlist_head_mapid, pktlist_tail_mapid, pqc_id,
		mode, pktpgr_trans_id);

	if (tagged == HWA_PP_CMD_TAGGED) {
		pktpgr->tag_pqc.hbm_pktid_head = pktlist_head_mapid;
		pktpgr->tag_pqc.hbm_pktid_tail = pktlist_tail_mapid;
		pktpgr->tag_pqc.hbm_mpdu_count = mpdu_count;
		pktpgr->tag_pqc.hbm_pkt_cnt = pkt_count;
	}

#ifdef HWA_PKTPGR_PQP_PQC_USE_SW
	if (trans == HWA_PP_PAGEMGR_PUQ2PQC) {
		_hwa_pktpgr_pagemgr_pqc_push_upd_sw(pktpgr, pqc_id, mode,
			pktlist_head_mapid, pktlist_tail_mapid,
			mpdu_count, pkt_count);
		_hwa_pktpgr_pagemgr_pqc_audit(pktpgr, pqc_id, "PUQ2PQC");
	}
#endif

}

static int // HWA_PP_PAGEMGR_PUQ2PQC handler
hwa_pktpgr_pagemgr_puq2pqc(void *ctx, hwa_dev_t *dev, hwa_pp_cmd_t *pp_cmd)
{
	hwa_pp_pagemgr_rsp_puq2pqc_t *puq2pqc = &pp_cmd->pagemgr_rsp_puq2pqc;

	HWA_FTRACE(HWApp);
	HWA_ASSERT((puq2pqc->trans == HWA_PP_PAGEMGR_PUQ2PQC) ||
		(puq2pqc->trans == HWA_PP_PAGEMGR_PUQ2MGR));

	hwa_pktpgr_pagemgr_puq2pqc_rsp(dev, puq2pqc->trans, puq2pqc->trans_id, puq2pqc->tagged,
		puq2pqc->pqc_id, puq2pqc->mode, puq2pqc->mpdu_count, puq2pqc->pkt_count,
		puq2pqc->pktlist_head_mapid, puq2pqc->pktlist_tail_mapid);

	return puq2pqc->trans_id;
}   // hwa_pktpgr_pagemgr_puq2pqc()

static void
_hwa_pktpgr_pagemgr_puq2pqc_req(hwa_dev_t *dev, uint8 trans, uint8 tagged,
	uint16 pqc_id, uint16 pqc_mode, uint16 puq_num)
{
	hwa_pktpgr_t *pktpgr;
	hwa_pp_pagemgr_req_puq2pqc_t req;
	int trans_id, req_loop;

	HWA_FTRACE(HWApp);
	HWA_AUDIT_DEV(dev);

	// Setup locals
	pktpgr = &dev->pktpgr;

	// PUQ2PQC Request
	req.trans        = trans;
	req.tagged       = tagged;
	req.pqc_id       = pqc_id;
	req.mode         = pqc_mode;
	req.sz	         = HWA_PP_PQC_LBUF_SIZE0;
	req.puq_num      = puq_num;
	req.oper_para    = HWA_PP_PUQ2PQC_OPER_PARA_DEF;

	req_loop = HWA_LOOPCNT;

req_again:
	trans_id = hwa_pktpgr_request(dev, hwa_pktpgr_pagemgr_req_ring, &req);
	if (trans_id == HWA_FAILURE) {
		if (--req_loop > 0) {
			OSL_DELAY(10);
			goto req_again;
		}
		HWA_ERROR((">>PAGEMGR::REQ %s failure\n",
			(trans == HWA_PP_PAGEMGR_PUQ2PQC) ? "PUQ2PQC" : "PUQ2MGR"));
		HWA_ASSERT(0);
		return;
	}

	HWA_PP_DBG(HWA_PP_DBG_MGR_TX, "  >>PAGEMGR::%s : pqc_id %3u mode %d"
		" ==REQ(%d)==>\n\n",
		(trans == HWA_PP_PAGEMGR_PUQ2PQC) ? "PUQ2PQC" : "PUQ2MGR",
		pqc_id, pqc_mode, trans_id);

	HWA_COUNT_INC(pktpgr->puq2pqc_req, 1);
}

static void
hwa_pktpgr_pagemgr_puq2pqc_req(struct hwa_dev *dev, uint8 trans, uint8 tagged,
	uint16 pqc_id, uint16 puq_num)
{
	_hwa_pktpgr_pagemgr_puq2pqc_req(dev, trans, tagged, pqc_id, HWA_PP_PQC_APPEND, puq_num);
	// Make sure puq2pqc request done.
	hwa_pktpgr_pagemgr_puq2pqc_wait_to_finish(dev);
}

// Wait for all PUQ2PQC request responsed.
void
hwa_pktpgr_pagemgr_puq2pqc_wait_to_finish(struct hwa_dev *dev)
{
	hwa_pktpgr_t *pktpgr;

	HWA_FTRACE(HWApp);
	HWA_AUDIT_DEV(dev);

	// Setup locals
	pktpgr = &dev->pktpgr;

	if (pktpgr->puq2pqc_req <= 0)
		return;

	// Poll until PQC PULL are processed.
	hwa_pktpgr_req_wait_to_finish(dev, &pktpgr->puq2pqc_req,
		hwa_pktpgr_pagemgr_rsp_ring, "PUQ2PQC",
		HWA_PKTPGR_PAGEMGR_CALLBACK, HWA_PP_CMD_CONS_ALL);
}
#endif /* HWA_PKTPGR_PUQ2PQC */

#ifdef HWA_QT_TEST
void
hwa_pktpgr_pqc_push_test(struct hwa_dev *dev, uint8 pqc_id, uint8 pqc_mode, uint16 mpdu_count)
{
	osl_t *osh;
	hwa_pktpgr_t *pktpgr;
	void *pktlist_head, *pktlist_tail, *pkt, *pkt_next;
	uint16 i, mpdu_cnt, pkt_cnt;
	char data_pattern[] = "deadbeef";

	HWA_FTRACE(HWApp);
	HWA_AUDIT_DEV(dev);

	// Setup locals
	osh = dev->osh;
	pktpgr = &dev->pktpgr;
	pktlist_head = pktlist_tail = NULL;
	mpdu_cnt = pkt_cnt = 0;

	for (i = 0; i < mpdu_count; i++) {
retry:
		pkt = hwa_txpost_txbuffer_get(dev, TRUE, FALSE);
		if (pkt != NULL) {
			HWA_PP_DBG(HWA_PP_DBG_MGR_TX, "  >>PAGEMGR::PQC_PUSH : "
				"alloc pkt 0x%p(%d)\n", pkt, PKTMAPID(pkt));
			mpdu_cnt++;
			pkt_cnt++;
			HWAPKTSETNDESC(pkt, 1);
			memcpy(PKTDATA(osh, pkt), data_pattern, sizeof(data_pattern));
#ifdef HWA_PKTPGR_DBM_AUDIT_ENABLED
			hwa_pktpgr_dbm_audit(dev, pkt,
				DBM_AUDIT_TX, DBM_AUDIT_2DBM, DBM_AUDIT_FREE);
#endif

			if (pktpgr->pqc_amsdu) {
				pkt_next = hwa_txpost_txbuffer_get(dev, TRUE, FALSE);
				if (pkt_next != NULL) {
					HWA_PP_DBG(HWA_PP_DBG_MGR_TX, "  >>PAGEMGR::PQC_PUSH : "
						"alloc pkt_next 0x%p(%d)\n",
						pkt_next, PKTMAPID(pkt_next));
					pkt_cnt++;

					HWAPKTSETNDESC(pkt, HWAPKTNDESC(pkt) + 1);
					PKTSETNEXT(dev->osh, pkt, pkt_next);
#ifdef HWA_PKTPGR_DBM_AUDIT_ENABLED
					hwa_pktpgr_dbm_audit(dev, pkt_next,
						DBM_AUDIT_TX, DBM_AUDIT_2DBM, DBM_AUDIT_FREE);
#endif
				}
			}

			if (pktlist_head) {
				PKTSETLINK(pktlist_tail, pkt);
				pktlist_tail = pkt;
			} else {
				pktlist_head = pktlist_tail = pkt;
			}
		} else {
			if (pktpgr->txlbufpool.avail == 0) {
				break;
			}
			goto retry;
		}
	}

	if (mpdu_cnt == 0) {
		HWA_ERROR((">>PAGEMGR::REQ PUSH failure: out of resource\n"));
		return;
	}

	hwa_pktpgr_pagemgr_pqc_push_req(dev, HWA_PP_CMD_NOT_TAGGED, pqc_id, pqc_mode,
		mpdu_cnt, pkt_cnt, pktlist_head, pktlist_tail);
}

void
hwa_pktpgr_pqc_join_test(struct hwa_dev *dev, uint8 pqc_mode, uint8 pqc_join_id)
{
	hwa_pktpgr_t *pktpgr;

	HWA_FTRACE(HWApp);
	HWA_AUDIT_DEV(dev);

	// Setup locals
	pktpgr = &dev->pktpgr;

	_hwa_pktpgr_pagemgr_pqc_join_req(dev, HWA_PP_CMD_NOT_TAGGED, pqc_mode,
		pktpgr->pqc_test_id, pqc_join_id);
}

void
hwa_pktpgr_pqc_pull_test(struct hwa_dev *dev, uint16 mpdu_count)
{
	hwa_pktpgr_t *pktpgr;

	HWA_FTRACE(HWApp);
	HWA_AUDIT_DEV(dev);

	// Setup locals
	pktpgr = &dev->pktpgr;

	hwa_pktpgr_pagemgr_pqc_pull_req(dev, HWA_PP_CMD_NOT_TAGGED,
		pktpgr->pqc_test_id, mpdu_count, TRUE);
}

static void
hwa_pktpgr_pqc_pull_test_rsp(hwa_dev_t *dev, uint16 pqc_id, uint16 mpdu_count,
	struct spktq *pull_q)
{
	void *pkt, *pkt_next;
	char data_pattern[8];
	char valid_data_pattern[] = "deadbeef";

	// Audit pre-conditions
	HWA_AUDIT_DEV(dev);

	HWA_COUNT_DEC(dev->pktpgr.pqc_mpdu_count, mpdu_count);

	while ((pkt = spktq_deq(pull_q)) != NULL) {
		pkt_next = PKTNEXT(dev->osh, pkt);
		if (pkt_next) {
			memcpy(data_pattern, PKTDATA(dev->osh, pkt), 8);
			if (memcmp(data_pattern, valid_data_pattern, 8)) {
				printf("data_pattern %s\n", data_pattern);
				ASSERT(0);
			}

			HWA_PP_DBG(HWA_PP_DBG_MGR_TX, "  <<PAGEMGR::RSP PQC_PULL : "
				"free pkt_next 0x%p(%d)\n",
				pkt_next, PKTMAPID(pkt_next));
			hwa_pktpgr_free_tx(dev, PPLBUF(pkt_next), PPLBUF(pkt_next), 1);
			PKTSETNEXT(dev->osh, pkt, NULL);
		}
		memcpy(data_pattern, PKTDATA(dev->osh, pkt), 8);
		if (memcmp(data_pattern, valid_data_pattern, 8)) {
			printf("data_pattern %s\n", data_pattern);
			ASSERT(0);
		}

		HWA_PP_DBG(HWA_PP_DBG_MGR_TX, "  <<PAGEMGR::RSP PQC_PULL : "
			"free pkt 0x%p(%d) data 0x%p\n",
			pkt, PKTMAPID(pkt), PKTDATA(dev->osh, pkt));
		hwa_pktpgr_free_tx(dev, PPLBUF(pkt), PPLBUF(pkt), 1);
	}

	hwa_txpost_txlbufpool_fill(dev, TRUE);
}

void
hwa_pktpgr_pqc_loopback_test(struct hwa_dev *dev)
{
	hwa_pktpgr_t *pktpgr;
	uint16 mpdu;
	uint8 pqc_id, pqc_mode;

	HWA_FTRACE(HWApp);
	HWA_AUDIT_DEV(dev);

	// Setup locals
	pktpgr = &dev->pktpgr;

	if (!pktpgr->pqc_loopback) {
		return;
	}

	switch (pktpgr->pqc_loopback_state) {
	case 0:
	case 1:
	case 2:
	case 3:
		if (pktpgr->pqc_loopback_state == 0) {
			pqc_id = rand() & (pktpgr->pqc_table_max - 1);
			pktpgr->pqc_test_id = pqc_id;
		} else if (pktpgr->pqc_loopback_state == 1) {
			pqc_id = pktpgr->pqc_test_id;
		} else if (pktpgr->pqc_loopback_state == 2) {
			pqc_id = rand() & (pktpgr->pqc_table_max - 1);
			if (pqc_id == pktpgr->pqc_test_id) {
				if (pqc_id != 0) {
					pqc_id -= 1;
				} else {
					pqc_id += 1;
				}
			}
			pktpgr->pqc_join_id = pqc_id;
		} else {
			pqc_id = pktpgr->pqc_join_id;
		}

		pqc_mode = rand() & HWA_PP_PQC_APPEND;

		mpdu = rand() & (AMPDU_BA_WSIZE_64 - 1);
		if (mpdu == 0)
			mpdu = 1;

		HWA_PRINT("HWA PQC PUSH Test: pqc_id<%d> pqc_mode<%s> mpdu_cnt<%d>\n",
			pqc_id, (pqc_mode == HWA_PP_PQC_APPEND)? "APPEND" : "PREPEND",
			mpdu);

		hwa_pktpgr_pqc_push_test(dev, pqc_id, pqc_mode, mpdu);

		pktpgr->pqc_loopback_state++;
		break;
	case 4:
		pqc_mode = rand() & HWA_PP_PQC_APPEND;

		HWA_PRINT("HWA PQC JOIN Test: pqc_A<%d> pqc_B<%d> pqc_mode<%s>\n",
			pktpgr->pqc_test_id, pktpgr->pqc_join_id,
			(pqc_mode == HWA_PP_PQC_APPEND)? "APPEND" : "PREPEND");

		hwa_pktpgr_pqc_join_test(dev, pqc_mode, pktpgr->pqc_join_id);

		pktpgr->pqc_loopback_state++;
		break;
	case 5:
		HWA_PRINT("HWA PQC PULL Test: pqc_id<%d> mpdu_cnt<%d>\n",
			pktpgr->pqc_test_id, pktpgr->pqc_mpdu_count);

		while (pktpgr->pqc_mpdu_count) {
			hwa_pktpgr_pqc_pull_test(dev, pktpgr->pqc_mpdu_count);
		}

		pktpgr->pqc_loopback_state = 0;
		pktpgr->pqc_loopback = FALSE;
		break;
	default:
		break;
	}
}
#endif /* HWA_QT_TEST */
#endif /* HWA_PKTPGR_PQP */

static inline int
__hwa_pktpgr_freepkt(hwa_dev_t *dev, hwa_pp_lbuf_t *pktlist_head,
	hwa_pp_lbuf_t *pktlist_tail, int pkt_count, hwa_pp_pagemgr_cmd_t pagemgr_cmd,
	const char *pagemgr_cmd_str)
{
	int trans_id, req_loop;
	hwa_pp_freepkt_req_t req;

	HWA_ASSERT(pktlist_head != NULL);

	// Construct a request
	req.trans        = pagemgr_cmd;
	req.pkt_count    = pkt_count;
	req.pktlist_head = (uint32)pktlist_head;
	req.pktlist_tail = (uint32)pktlist_tail;

	req_loop = HWA_LOOPCNT;

req_again:
	trans_id = hwa_pktpgr_request(dev, hwa_pktpgr_freepkt_req_ring, &req);

	HWA_PP_DBG(HWA_PP_DBG_MGR_FREE, "  >>PAGEMGR::REQ %s      : pkts<%d> "
		"list[%p(%d) .. %p(%d)] ==%s-REQ(%d), no rsp ==>\n\n",
		pagemgr_cmd_str, pkt_count, pktlist_head, PKTMAPID(pktlist_head),
		pktlist_tail, PKTMAPID(pktlist_tail), pagemgr_cmd_str, trans_id);

	if (trans_id == HWA_FAILURE) {
		if (--req_loop > 0) {
			OSL_DELAY(10);
			goto req_again;
		}
		HWA_ERROR((">>PAGEMGR::REQ %s failure: pkts<%d> list[%p(%d) .. %p(%d)]\n",
			pagemgr_cmd_str, pkt_count, pktlist_head, PKTMAPID(pktlist_head),
			pktlist_tail, PKTMAPID(pktlist_tail)));

#if defined(BCMDBG) || defined(HWA_DUMP)
{
		uint8 fifo_bitmap[(128/NBBY)+1];
		memset(fifo_bitmap, 0, sizeof(fifo_bitmap));
		setbit(fifo_bitmap, 65);
		hwa_pktpgr_dump(&dev->pktpgr, NULL, TRUE, TRUE, fifo_bitmap);
}
#endif

		HWA_ASSERT(0);
	}

	return trans_id;
}

// Caller has to take case of PairRxLfrag.
static void
_hwa_pktpgr_freepkt(hwa_dev_t *dev, hwa_pp_lbuf_t *pktlist_head,
	hwa_pp_lbuf_t *pktlist_tail, int pkt_count, hwa_pp_pagemgr_cmd_t pagemgr_cmd,
	const char *pagemgr_cmd_str)
{
#if defined(HWA_PKTPGR_DBM_AUDIT_ENABLED)
	int i;
	hwa_pp_lbuf_t *pkt;
#endif

	HWA_AUDIT_DEV(dev);
	HWA_ASSERT(pkt_count != 0);
	HWA_ASSERT(pagemgr_cmd == HWA_PP_PAGEMGR_FREE_RX ||
		pagemgr_cmd == HWA_PP_PAGEMGR_FREE_TX ||
		pagemgr_cmd == HWA_PP_PAGEMGR_FREE_DDBM_LINK);
	HWA_ASSERT(pagemgr_cmd_str);

	if (pkt_count == 0) {
		HWA_ERROR(("%s: pkt_count is 0 from %s request\n",
			__FUNCTION__, pagemgr_cmd_str));
		return;
	}

	if (PKTLINK(pktlist_tail) != 0) {
		HWA_INFO(("%s: pktlist_tail @ %p is not NULL\n",
			__FUNCTION__, PKTLINK(pktlist_tail)));
	}

#if defined(HWA_PKTPGR_DBM_AUDIT_ENABLED)
	pkt = pktlist_head;
	for (i = 0; i < pkt_count; i++) {
		// Free: Normal case.
		hwa_pktpgr_dbm_audit(dev, pkt, (pagemgr_cmd == HWA_PP_PAGEMGR_FREE_TX),
			DBM_AUDIT_2DBM, DBM_AUDIT_FREE);
		pkt = (hwa_pp_lbuf_t *)PKTLINK(pkt);
	}
#endif /* HWA_PKTPGR_DBM_AUDIT_ENABLED */

	if (pagemgr_cmd == HWA_PP_PAGEMGR_FREE_RX) {
		wlc_spp_sched_ctr_decr(dev->wlc, SPP_SCHED_SRC_RXP,
			SPP_CTR_ACTIVE, pkt_count);
	} else {
		/* SPP: Decrement active buffer counter */
		HWA_PP_SPP_CTR_DECR(dev, pktlist_head, pkt_count);
	}

	// Queue up request, if the pagemgr free request object is setup
	if (hwa_pktpgr_free_add(dev, pktlist_head, pktlist_tail, pkt_count,
	                        pagemgr_cmd) != BCME_OK) {
		__hwa_pktpgr_freepkt(dev, pktlist_head, pktlist_tail,
				pkt_count, pagemgr_cmd, pagemgr_cmd_str);
	}
} // _hwa_pktpgr_freepkt

// Free RxLfrag. No RSP
// Caller has to take case of PairRxLfrag.
void
hwa_pktpgr_free_rx(struct hwa_dev *dev, hwa_pp_lbuf_t *pktlist_head,
	hwa_pp_lbuf_t * pktlist_tail, int pkt_count)
{
	_hwa_pktpgr_freepkt(dev, pktlist_head, pktlist_tail, pkt_count,
		HWA_PP_PAGEMGR_FREE_RX, "FREE_RX");
}

// Free RxPostHostInfo. No RSP
// Caller has to take case of PairRxLfrag.
void
hwa_pktpgr_free_rph(struct hwa_dev *dev, uint32 host_pktid,
	uint16 host_datalen, dma64addr_t data_buf_haddr64)
{
	int trans_id, req_loop;
	hwa_pp_freerph_req_t req;

	HWA_AUDIT_DEV(dev);

	req.trans            = HWA_PP_PAGEMGR_FREE_RPH;
	req.host_datalen     = host_datalen;
	req.host_pktid       = host_pktid;
	req.data_buf_haddr64 = data_buf_haddr64;

	req_loop = HWA_LOOPCNT;

req_again:
	trans_id = hwa_pktpgr_request(dev, hwa_pktpgr_freerph_req_ring, &req);
	if (trans_id == HWA_FAILURE) {
		if (--req_loop > 0) {
			OSL_DELAY(10);
			goto req_again;
		}
		HWA_ERROR((">>PAGEMGR::REQ FREE_RPH failure : pktid<%u> "
			"haddr<0x%08x:0x%08x> len<%u>\n",
			host_pktid, data_buf_haddr64.hiaddr,
			data_buf_haddr64.loaddr, host_datalen));
		HWA_ASSERT(0);
		return;
	}

	HWA_PP_DBG(HWA_PP_DBG_MGR_RX, "  >>PAGEMGR::REQ FREE_RPH     : pktid<%u> "
		"haddr<0x%08x:0x%08x> len<%u> ==FREERPH-REQ(%d), no rsp ==>\n\n",
		host_pktid, data_buf_haddr64.hiaddr,
		data_buf_haddr64.loaddr, host_datalen, trans_id);
}   // hwa_pktpgr_free_rph()

// Free TxLfrag. No RSP
void
hwa_pktpgr_free_tx(struct hwa_dev *dev, hwa_pp_lbuf_t *pktlist_head,
	hwa_pp_lbuf_t * pktlist_tail, int pkt_count)
{
	_hwa_pktpgr_freepkt(dev, pktlist_head, pktlist_tail, pkt_count,
		HWA_PP_PAGEMGR_FREE_TX, "FREE_TX");
}

void
hwa_pktpgr_free_tx_and_update_hbm_credit(struct hwa_dev *dev,
	hwa_pp_lbuf_t *pktlist_head, hwa_pp_lbuf_t * pktlist_tail, int pkt_count)
{
	_hwa_pktpgr_freepkt(dev, pktlist_head, pktlist_tail, pkt_count,
		HWA_PP_PAGEMGR_FREE_TX, "FREE_TX");
	// Update HBM credit
	hwa_hbm_avail_add(dev, pkt_count);
}

// Free DDBM in pktlist. No RSP
// Caller has to take case of PairRxLfrag.
void
hwa_pktpgr_free_ddbm_pkt(hwa_dev_t *dev, hwa_pp_lbuf_t *pktlist_head,
	hwa_pp_lbuf_t * pktlist_tail, int pkt_count)
{
	_hwa_pktpgr_freepkt(dev, pktlist_head, pktlist_tail, pkt_count,
		HWA_PP_PAGEMGR_FREE_DDBM_LINK, "FREE_DDBM");
}

// Free DDBM only. No RSP
void
hwa_pktpgr_free_ddbm_only(hwa_dev_t *dev, void *ddbm)
{
	hwa_pktpgr_t *pktpgr;
	uint16 buf_idx;

	HWA_AUDIT_DEV(dev);

	// Setup locals
	pktpgr = &dev->pktpgr;

	buf_idx = HWA_TABLE_INDX(hwa_pp_lbuf_t, pktpgr->dnglpktpool_mem, ddbm);
	hwa_pktpgr_dbm_free(dev, HWA_DDBM, buf_idx, ddbm);
}

/*
 * Avoid the cost to free one packet at a time via a S2H request to PktPgr's
 * PageMgr. Use a software construct to hold on to free packet(s) requests.
 * The HWA device driver's pktpgr object has-a pagemgr_req object.
 *
 * During a Tx processing, TxStatus or Rx processing, the pagemgr_req object
 * may be setup, and all subsequent pktpgr packet free requests are held, until
 * the end of the datapath, where the free command is issued. During setup, the
 * pagemgr_req object may be qualified with a max hold threshold, to
 * incrementally issue the free command, every threshold number of packets held.
 */

void // Setup the PktPgr's PageMgr free packet list request handler
hwa_pktpgr_free_set(hwa_dev_t *dev, uint16 thresh,
                    hwa_pp_pagemgr_cmd_t cmd, void * cmd_str)
{
	hwa_pagemgr_req_t * pagemgr_req = &dev->pktpgr.pagemgr_req;

	// If cmd is the same as previous, no need to setup again.
	if (pagemgr_req->cmd == cmd) {
		return;
	}

	// free previous accumulated packets if cmd is different.
	if (pagemgr_req->cmd != HWA_PP_PAGEMGR_CMD_MAX) {
		if (pagemgr_req->count) {
			hwa_pktpgr_free_cmd(dev);
		}
	}

	HWA_ASSERT(pagemgr_req->count == 0);
	pagemgr_req->thresh = thresh;
	pagemgr_req->cmd    = cmd;
	pagemgr_req->str    = cmd_str;
} // hwa_pktpgr_free_set

int // Add a list of packets into the PageMgr free packet list request handler
hwa_pktpgr_free_add(hwa_dev_t *dev, void *head, void *tail, int count,
                    hwa_pp_pagemgr_cmd_t cmd)
{
	hwa_pagemgr_req_t * pagemgr_req = &dev->pktpgr.pagemgr_req;

	// Check whether PageMgr free packet list request handler has been setup
	if (pagemgr_req->cmd != cmd)
		return BCME_NOTREADY; // Not setup, immediately free packet(s)

	HWA_ASSERT(count != 0);

	if (pagemgr_req->count) {			// Append list to pagemgr's list tail
		hwa_pp_lbuf_t * pp_lbuf = (hwa_pp_lbuf_t *)pagemgr_req->tail;
		PKTSETLINK(pp_lbuf, head);
		pagemgr_req->tail   = tail;
		pagemgr_req->count += count;
	} else {                            // Pagemgr's list is empty
		pagemgr_req->head   = head;
		pagemgr_req->tail   = tail;
		pagemgr_req->count  = count;
	}

	// Check whether too many packets accummulated into pagemgr's holding list
	if (pagemgr_req->count >= pagemgr_req->thresh)
	{
		__hwa_pktpgr_freepkt(dev, pagemgr_req->head, pagemgr_req->tail,
			pagemgr_req->count, pagemgr_req->cmd, pagemgr_req->str);

		pagemgr_req->head  = NULL;
		pagemgr_req->tail  = NULL;
		pagemgr_req->count = 0; // head, tail not cleared
	}

	return BCME_OK;

} // hwa_pktpgr_free_add

void // Issue the command and release the PageMgr free request handler object
hwa_pktpgr_free_cmd(hwa_dev_t *dev)
{
	hwa_pagemgr_req_t * pagemgr_req = &dev->pktpgr.pagemgr_req;

	if (pagemgr_req->count)
	{
		__hwa_pktpgr_freepkt(dev, pagemgr_req->head, pagemgr_req->tail,
			pagemgr_req->count, pagemgr_req->cmd, pagemgr_req->str);

		pagemgr_req->head  = NULL;
		pagemgr_req->tail  = NULL;
		pagemgr_req->count = 0;
	}

	// Disable the PageMgr free packet list request handler
	pagemgr_req->cmd = HWA_PP_PAGEMGR_CMD_MAX;
	pagemgr_req->str = NULL;
} // hwa_pktpgr_free_cmd

// Wait for all free rph request to processed
void
hwa_pktpgr_freerph_req_wait_to_finish(hwa_dev_t *dev)
{
	HWA_FTRACE(HWApp);
	HWA_AUDIT_DEV(dev);

	hwa_pktpgr_req_ring_wait_empty(dev, hwa_pktpgr_freerph_req_ring);
}

bool
hwa_pktpgr_pagemgr_pull_ddbm_avail_check(hwa_dev_t *dev, uint16 hbm_mpdu_count)
{
	uint16 ddbm_avail;

	// Calculate DDBM available count
	ddbm_avail = wlc_spp_ddbm_avail(dev->wlc);

	if (ddbm_avail >= MIN(HWA_PKTPGR_PAGEMGR_PSPL_ITER_LIMIT, hbm_mpdu_count)) {
		return TRUE;
	} else {
		return FALSE;
	}
}

/**
 * +--------------------------------------------------------------------------+
 *  HWAPP TX/RX/PQP Lbufpool Management Function
 * +--------------------------------------------------------------------------+
 */

void // Reclaim SW rxlbufpool / txlbufpool / pqplbufpool (e.g. resource reclaim / reinit)
hwa_pktpgr_lbufpools_reclaim(hwa_dev_t *dev)
{
	hwa_pktpgr_t *pktpgr;
	hwa_pp_rxlbufpool_t *rxpool;
	hwa_pp_txlbufpool_t *txpool;
	hwa_pp_lbuf_t *rxlbuf;
#if defined(HNDPQP) && !defined(HWA_PKTPGR_PQP)
	hwa_pp_pqplbufpool_t *pqpool;
#endif

	HWA_FTRACE(HWApp);
	HWA_AUDIT_DEV(dev);

	pktpgr = &dev->pktpgr;
	rxpool = &pktpgr->rxlbufpool;
	txpool = &pktpgr->txlbufpool;

	HWA_TRACE(("HWA[%d] PKTPGR lbufpool reclaim (rx/tx/pqp as built)\n", dev->unit));

	/* Flush any deferred PageMgr frees; leaves cmd MAX so FREE_RX/FREE_TX go immediate */
	hwa_pktpgr_free_cmd(dev);

	/* RX pool: host RPH (rxcomplete) then dongle rx lfrag / DDBM (FREE_RX);
	 * see hwa_rph_allocate */
	if (rxpool->pkt_head != NULL) {
		for (rxlbuf = rxpool->pkt_head; rxlbuf != NULL;
		     rxlbuf = (hwa_pp_lbuf_t *)PKTLINK(rxlbuf)) {
			hwa_rxpath_queue_rxcomplete_fast(dev, RPH_HOSTPKTID(rxlbuf));
		}
		hwa_rxpath_xmit_rxcomplete_fast(dev);

		hwa_pktpgr_free_rx(dev, rxpool->pkt_head, rxpool->pkt_tail, (int)rxpool->avail);
	}
	rxpool->pkt_head = NULL;
	rxpool->pkt_tail = NULL;
	rxpool->avail = 0;
	rxpool->n_pkts = 0;

	/* TX pool: PageMgr FREE_TX (pkt_head..pkt_tail list; avail == #pkts in list) */
	if (txpool->pkt_head != NULL) {
		hwa_pktpgr_free_tx(dev, txpool->pkt_head, txpool->pkt_tail, (int)txpool->avail);
	}
	txpool->pkt_head = NULL;
	txpool->pkt_tail = NULL;
	txpool->avail = 0;
	txpool->n_pkts = 0;

#if defined(HNDPQP) && !defined(HWA_PKTPGR_PQP)
	/* PQP pool: same FREE_TX path as txlbufpool (tagged PAGEMGR_ALLOC_TX) */
	pqpool = &pktpgr->pqplbufpool;
	if (pqpool->pkt_head != NULL) {
		hwa_pktpgr_free_tx(dev, pqpool->pkt_head, pqpool->pkt_tail, (int)pqpool->avail);
	}
	pqpool->pkt_head = NULL;
	pqpool->pkt_tail = NULL;
	pqpool->avail = 0;
	pqpool->n_pkts = 0;
#endif /* HNDPQP && !HWA_PKTPGR_PQP */
}   // hwa_pktpgr_lbufpools_reclaim()

static inline void
_hwa_pktpgr_lbufpool_adjust_n_pkts(hwa_dev_t *dev, hwa_pp_lbufpool_t *lbufpool,
	uint8 pktpgr_trans_id)
{
	if ((lbufpool->trans_id == pktpgr_trans_id) &&
		(lbufpool->n_pkts != lbufpool->avail)) {
		/* SPP: Adjust counters */
		wlc_spp_sched_ctr_decr(dev->wlc, SPP_SCHED_SRC_PMP,
			SPP_CTR_INFLIGHT, (lbufpool->n_pkts - lbufpool->avail));
		lbufpool->n_pkts = lbufpool->avail;
	}
}

static uint16
_hwa_pktpgr_lbufpool_check_avail(hwa_dev_t *dev, hwa_pp_lbufpool_t *lbufpool,
	uint8 trans, uint8 tagged, uint16 req_cnt)
{
	uint16 pkt_count;

	// Setup locals
	pkt_count = req_cnt;

	switch (trans) {
	case HWA_PP_PAGEMGR_ALLOC_TX :
	{
#if defined(HNDPQP) && !defined(HWA_PKTPGR_PQP)
		// If using reserved DDBM to fill pqplbufpool,
		// only use the minimal requirement to process.
		if ((tagged == HWA_PP_CMD_TAGGED) && lbufpool->use_resv_pool) {
			if (lbufpool->avail < (PQP_PGI_DBM_THRESH - 1)) {
				pkt_count = MIN(((PQP_PGI_DBM_THRESH - 1) -
					lbufpool->avail), pkt_count);
			} else {
				pkt_count = 0;
			}
			HWA_INFO(("%s: use resv ddbm, pkt_count<%u>\n",
				__FUNCTION__, pkt_count));
		}
#endif /* HNDPQP && !HWA_PKTPGR_PQP */
		break;
	}
	case HWA_PP_PAGEMGR_ALLOC_RX_RPH :
	{
		uint8 rdptr, wrptr, notempty;
		uint16 avail_rph, max_items;
		uint32 u32;

		// Check available RPH resource before issuing the request
		u32 = HWA_RD_REG_ADDR(HWA1a,
			&dev->regs->rx.rxp_localfifo_cfg_status);
		max_items = BCM_GBIT(u32, HWA_RX_RXP_LOCALFIFO_CFG_STATUS_RXPDESTFIFO_MAX_ITEMS);
		notempty = BCM_GBIT(u32, HWA_RX_RXP_LOCALFIFO_CFG_STATUS_RXPDESTFIFO_NOTEMPTY);
		rdptr = BCM_GBIT(u32, HWA_RX_RXP_LOCALFIFO_CFG_STATUS_RXPDESTFIFO_RDPTR);
		wrptr = BCM_GBIT(u32, HWA_RX_RXP_LOCALFIFO_CFG_STATUS_RXPDESTFIFO_WRPTR);
		if (notempty) {
			uint16 reserve_count = HWA_RPH_RESERVE_COUNT(dev->corerev);

			if (wrptr > rdptr) {
				avail_rph = wrptr - rdptr;
			} else if (wrptr < rdptr) {
				// Handle wraparound case
				avail_rph = max_items - rdptr + wrptr;
			} else {
				// wrptr == rdptr with notempty means FIFO is full
				avail_rph = max_items;
			}

			/* For 6726. If avail_rph is less than reserve count, HWA1a will not
			 * respond to UMAC driver immediately if there is no resource.
			 */
			if (avail_rph <= reserve_count) {
				avail_rph = 0;
			} else {
				avail_rph = avail_rph - reserve_count;
			}
		} else {
			avail_rph = 0;
		}

		// Only refill one packet at a time to reduce the fail chance.
		pkt_count = MIN(1, avail_rph);
		break;
	}
	default:
		break;
	}

	/*
	 * Cap by usable HDBM (hwa_pktpgr_hdbm_availcnt, same as dump "+ HDBM avail<>")
	 * so we never queue more page-ins than HW can supply.  DDBM is tracked
	 * elsewhere; lbuf pool HBM is reserved in preinit (lbufpool_hdbm_max_usage).
	 */
	if (pkt_count != 0) {
		uint16 hdbm_avail;

		hdbm_avail = hwa_pktpgr_hdbm_availcnt(dev);
		pkt_count = MIN(pkt_count, hdbm_avail);
	}

	return pkt_count;

}

static hwa_pp_lbufpool_t *
_hwa_pktpgr_lbufpool_get(hwa_pktpgr_t *pktpgr, uint8 trans, uint8 tagged)
{
	hwa_pp_lbufpool_t *lbufpool = NULL;

	switch (trans) {
		case HWA_PP_PAGEMGR_ALLOC_TX:
#if defined(HNDPQP) && !defined(HWA_PKTPGR_PQP)
			if (tagged) {
				lbufpool = &pktpgr->pqplbufpool;
			} else
#endif /* HNDPQP && !HWA_PKTPGR_PQP */
			{
				lbufpool = &pktpgr->txlbufpool;
			}
			break;
		case HWA_PP_PAGEMGR_ALLOC_RX_RPH:
			lbufpool = &pktpgr->rxlbufpool;
			break;
#ifdef HWA_QT_TEST
		case HWA_PP_PAGEMGR_ALLOC_RX:
			lbufpool = &pktpgr->rxpktpool;
			break;
#endif
	}

	return lbufpool;
}

static uint16
_hwa_pktpgr_lbufpool_alloc(hwa_dev_t *dev, uint8 trans, uint8 tagged,
	uint16 mpdu_cnt, uint32 swar)
{
	hwa_pktpgr_t *pktpgr;
	hwa_pp_pagemgr_req_alloc_t req;
	int trans_id;
	hwa_pp_lbufpool_t *lbufpool = NULL;

	// Setup locals
	pktpgr = &dev->pktpgr;

	req.trans        = trans;
	req.tagged       = tagged;
	req.pkt_count	 = mpdu_cnt;
#ifdef HWA_QT_TEST
	req.swar	 = swar;
#endif

	/* get lbufpool ptr if available */
	lbufpool = _hwa_pktpgr_lbufpool_get(pktpgr, trans, tagged);
	if (lbufpool) {
		/* Get actual available count for alloc tx or rx request */
		mpdu_cnt = _hwa_pktpgr_lbufpool_check_avail(dev, lbufpool, req.trans,
			req.tagged, req.pkt_count);
		if (mpdu_cnt == 0) {
			/* Failed request */
			return 0;
		}
		req.pkt_count = mpdu_cnt;
	}

	trans_id = hwa_pktpgr_request(dev, hwa_pktpgr_pagemgr_req_ring, &req);
	if (trans_id == HWA_FAILURE) {
		/* Failed request */
		return 0;
	}

	switch (req.trans) {
		case HWA_PP_PAGEMGR_ALLOC_TX:
			HWA_COUNT_INC(pktpgr->alloc_tx_req, 1);
			HWA_PP_DBG(HWA_PP_DBG_MGR_TX, "  >>PAGEMGR::REQ ALLOCTX tagged %u :"
				" pkts %3u ==ALLOCTX-REQ(%d)==>\n\n",
				tagged, mpdu_cnt, trans_id);
			break;
		case HWA_PP_PAGEMGR_ALLOC_RX:
		case HWA_PP_PAGEMGR_ALLOC_RX_RPH:
			HWA_COUNT_INC(pktpgr->alloc_rx_req, 1);
			HWA_PP_DBG(HWA_PP_DBG_MGR_RX, "  >>PAGEMGR::REQ ALLOCRX tagged %u :"
				" pkts %3u ==ALLOCRX-REQ(%d)==>\n\n",
				tagged, mpdu_cnt, trans_id);
			break;
	}

	/* Increment lbufpool->n_pkts */
	if (lbufpool) {
		lbufpool->n_pkts += mpdu_cnt;
		HWA_ASSERT(lbufpool->n_pkts <= lbufpool->max_pkts);
		lbufpool->trans_id = trans_id;
	}

	return mpdu_cnt;
}

static void
_hwa_pktpgr_lbufpool_fill(hwa_dev_t *dev, hwa_pp_lbufpool_t *lbufpool,
	hwa_pp_pagemgr_cmd_t pagemgr_cmd, uint8 tagged,
	bool use_resv_pool)
{
	uint8 trans = 0;
	uint32 swar = 0;
	uint16 pkt_count;

	HWA_FTRACE(HWApp);
	HWA_AUDIT_DEV(dev);
	HWA_ASSERT(pagemgr_cmd == HWA_PP_PAGEMGR_ALLOC_RX ||
		pagemgr_cmd == HWA_PP_PAGEMGR_ALLOC_RX_RPH ||
		pagemgr_cmd == HWA_PP_PAGEMGR_ALLOC_TX);

	HWA_ASSERT(lbufpool->n_pkts <= lbufpool->max_pkts);
	if (lbufpool->n_pkts >= lbufpool->max_pkts) {
		return;
	}

	trans |= BCM_SBF(pagemgr_cmd, PGI_REQ_TRANS_ID);
	trans |= BCM_SBF(tagged, PGI_REQ_TRANS_TAG);
#ifdef HWA_QT_TEST
	swar       = 0xBFBF;
#endif
	pkt_count = lbufpool->max_pkts - lbufpool->n_pkts;
	HWA_ASSERT((pkt_count + lbufpool->avail) <= lbufpool->max_pkts);
	lbufpool->use_resv_pool = use_resv_pool;

	/* Submit SPP Page Mgr Pull request */
	wlc_spp_pmp_req(dev->wlc, trans, 0, pkt_count, swar);

	/* Force schedule PMP source */
	wlc_spp_schedule_ovr(dev->wlc, SPP_SCHED_SRC_PMP, use_resv_pool);

	/* Delete remaining SPP Page Mgr request */
	wlc_spp_pmp_delete(dev->wlc);

	// Polling alloc tx/rx response done.
	switch (pagemgr_cmd) {
		case HWA_PP_PAGEMGR_ALLOC_TX:
			hwa_pktpgr_pagemgr_alloc_tx_wait_to_finish(dev);
			break;
		case HWA_PP_PAGEMGR_ALLOC_RX:
		case HWA_PP_PAGEMGR_ALLOC_RX_RPH:
			hwa_pktpgr_pagemgr_alloc_rx_wait_to_finish(dev);
			break;
		default:
			break;
	}
}

// ###############
// ## RX: hwa_pcie.c ##
// ###############
void
hwa_rxpath_rxlbufpool_fill(hwa_dev_t *dev)
{
	_hwa_pktpgr_lbufpool_fill(dev, &dev->pktpgr.rxlbufpool,
		HWA_PP_PAGEMGR_ALLOC_RX_RPH, HWA_PP_CMD_NOT_TAGGED, FALSE);
}

// PAGEMGR_ALLOC_RX_RPH give us both PP_LBUF and RPH.
// Free RxLfrag which we don't use it.
int
hwa_rph_allocate(uint32 *bufid, uint16 *len, dma64addr_t *haddr64, bool pre_req)
{
	hwa_dev_t *dev;
	hwa_pktpgr_t *pktpgr;
	hwa_pp_lbuf_t *rxlbuf;
	hwa_pp_rxlbufpool_t *rxlbufpool;

	HWA_FTRACE(HWApp);
	dev = HWA_DEVP(TRUE);

	// Setup locals
	pktpgr = &dev->pktpgr;
	rxlbufpool = &pktpgr->rxlbufpool;

	// Check pre_req case.
	if (pre_req) {
		if (rxlbufpool->avail == 0) {
			hwa_rxpath_rxlbufpool_fill(dev);
			return HWA_FAILURE;
		}

		return HWA_SUCCESS;
	}

	// Take one rxlbuf;
	ASSERT(rxlbufpool->pkt_head != NULL);
	rxlbuf = rxlbufpool->pkt_head;
	rxlbufpool->pkt_head = (hwa_pp_lbuf_t *)PKTLINK(rxlbuf);

	if (rxlbufpool->pkt_head == NULL) {
		rxlbufpool->pkt_tail = NULL;
	}

	// Terminate next
	HWAPKTSETLINK(rxlbuf, NULL);

	// Copy out the RPH
	*bufid = RPH_HOSTPKTID(rxlbuf);
	*len = RPH_HOSTDATALEN(rxlbuf);
	*haddr64 = RPH_HOSTADDR64(rxlbuf);
	if (dev->host_addressing & HWA_32BIT_ADDRESSING) {
		// 32bit host
		HWA_ASSERT(HADDR64_HI(*haddr64) == dev->host_physaddrhi);
	}

	HWA_TRACE(("%s rph alloc pktid<%u> len <%u> haddr<0x%08x:0x%08x>\n",
		HWA1x, *bufid, *len, HADDR64_HI(*haddr64), HADDR64_LO(*haddr64)));

	// Free RxLfrag which we don't use it.
	hwa_pktpgr_free_rx(dev, rxlbuf, rxlbuf, 1);

	rxlbufpool->avail--;
	rxlbufpool->n_pkts--;

	// Refill rxlbufpool
	hwa_rxpath_rxlbufpool_fill(dev);

	return HWA_SUCCESS;
}

// ###############
// ## TX: hwa_pcie.c ##
// ###############
void
hwa_txpost_txlbufpool_fill(hwa_dev_t *dev, bool use_resv_pool)
{
	_hwa_pktpgr_lbufpool_fill(dev, &dev->pktpgr.txlbufpool,
		HWA_PP_PAGEMGR_ALLOC_TX, HWA_PP_CMD_NOT_TAGGED, use_resv_pool);
}

void * // Handle SW allocate tx buffer from TxBM. Return txpost buffer || NULL
hwa_txpost_txbuffer_get(struct hwa_dev *dev, bool use_resv_pool,
	bool update_hbm_credit)
{
	uint16 pkt_mapid;
	hwa_pktpgr_t *pktpgr;
	hwa_pp_lbuf_t *txlbuf;
	hwa_pp_txlbufpool_t *txlbufpool;
	uint16 dbm_thresh;

	HWA_FTRACE(HWApp);
	HWA_AUDIT_DEV(dev);

	// Setup locals
	pktpgr = &dev->pktpgr;
	txlbufpool = &pktpgr->txlbufpool;

	if (use_resv_pool) {
		dbm_thresh = 0;
	} else {
		dbm_thresh = HWA_PP_TXLBUFPOOL_LEN_RSV;
	}

	if (txlbufpool->avail <= dbm_thresh) {
		hwa_txpost_txlbufpool_fill(dev, use_resv_pool);
		if (txlbufpool->avail <= dbm_thresh) {
			return NULL;
		}
	}

	ASSERT(txlbufpool->pkt_head != NULL);
	txlbuf = txlbufpool->pkt_head;
	txlbufpool->pkt_head = (hwa_pp_lbuf_t *)PKTLINK(txlbuf);

	if (txlbufpool->pkt_head == NULL) {
		txlbufpool->pkt_tail = NULL;
	}

	// Clear context 128B and repurposed 7 words of databuffer except pkt_mapid.
	pkt_mapid = PKTMAPID(txlbuf);
	bzero(txlbuf, (LBUFSZ + HWA_PP_PKTDATABUF_TXFRAG_RESV_BYTES));
	PKTMAPID(txlbuf) = pkt_mapid;

	/* Mark packet as TXFRAG and HWAPKT */
	PKTSETTXPFRAG(dev->osh, txlbuf);
	PKTSETHWAPKT(dev->osh, txlbuf);
	PKTCLRHWA3BPKT(dev->osh, txlbuf);

	/* Set data point */
	PKTSETTXBUF(dev->osh, txlbuf, PKTPPBUFFERP(txlbuf), HWA_PP_PKTDATABUF_TXFRAG_MAX_BYTES);

	txlbufpool->avail--;
	txlbufpool->n_pkts--;

	// Refill txlbufpool
	hwa_txpost_txlbufpool_fill(dev, FALSE);

	if (update_hbm_credit) {
		hwa_hbm_avail_sub(dev, 1);
	}

	return txlbuf;
}

/**
 * +--------------------------------------------------------------------------+
 *  HWAPP Unified PageMgr pagein request interface
 * +--------------------------------------------------------------------------+
 */
uint16
hwa_pagemgr_pgi(void* ctx, uint8 trans, uint16 pkt_mapid, uint16 ddbm_cons, uint32 swar)
{
	hwa_dev_t *dev = (hwa_dev_t *)ctx;
	uint8 pagemgr_cmd;
	uint8 tagged;
	uint16 ddbm_pgi;

	// Setup locals
	pagemgr_cmd = BCM_GBF(trans, PGI_REQ_TRANS_ID);
	tagged      = BCM_GBF(trans, PGI_REQ_TRANS_TAG);
	ddbm_pgi    = 0;

	switch (pagemgr_cmd) {
		case HWA_PP_PAGEMGR_ALLOC_TX:
		case HWA_PP_PAGEMGR_ALLOC_RX:
		case HWA_PP_PAGEMGR_ALLOC_RX_RPH:
			ddbm_pgi = _hwa_pktpgr_lbufpool_alloc(dev, pagemgr_cmd,
				tagged, ddbm_cons, swar);
			break;
		case HWA_PP_PAGEMGR_PULL:
		case HWA_PP_PAGEMGR_PULL_KPFL_LINK:
		case HWA_PP_PAGEMGR_PULL_MPDU:
			ddbm_pgi = _hwa_pktpgr_pagemgr_pull_req(dev, pagemgr_cmd,
				tagged, pkt_mapid, ddbm_cons, (uint16)swar);
			break;
#ifdef HWA_PKTPGR_PQP
		case HWA_PP_PAGEMGR_PQC_PULL:
			ddbm_pgi = _hwa_pktpgr_pagemgr_pqc_pull_req(dev,
				tagged, pkt_mapid, ddbm_cons);
			break;
#endif /* HWA_PKTPGR_PQP */
	}

	HWA_TRACE(("PMP PGI trans<0x%x> pktmapid<0x%x> ddbm_cons<%d> swar<0x%x>\n",
		trans, pkt_mapid, ddbm_cons, swar));

	return ddbm_pgi;
}

/**
 * +--------------------------------------------------------------------------+
 *  HWAPP Packet Data Address Conversion Routines for HWACOMBO Multi-Slice
 *
 *  In HWACOMBO configurations with multiple slices, packet data and fragment
 *  addresses need conversion between virtual and physical address spaces when
 *  crossing slice boundaries. These utilities handle bidirectional address
 *  translation for slice1 operations.
 * +--------------------------------------------------------------------------+
 */

void
hwa_pktpgr_pktdata_v2a_convert(struct hwa_dev *dev, void *p)
{
	int i;
	uint32 v2a;
	osl_t *osh = dev->osh;

	// Note: Caller should use HWA_PKTPGR_PKTDATA_V2A_CONVERT macro which checks
	// HWACOMBO condition to avoid function call overhead

	v2a = OSL_SLICE1_V2A(osh, 0, (uint32)PKTDATA(osh, p));
	PKTSETDATA(osh, p, (uchar *)v2a);

	for (i = 0; i < HWA_PP_PKT_FRAGINFO_MAX; i++) {
		if (PKTFRAGDATA_LO(osh, p, i)) {
			v2a = OSL_SLICE1_V2A(osh, 0, PKTFRAGDATA_LO(osh, p, i));
			PKTSETFRAGDATA_LO(osh, p, i, v2a);
		}
	}

	return;
}

void
hwa_pktpgr_pktdata_a2v_convert(struct hwa_dev *dev, void *p)
{
	int i;
	uint32 a2v;
	osl_t *osh = dev->osh;

	// Note: Caller should use HWA_PKTPGR_PKTDATA_A2V_CONVERT macro which checks
	// HWACOMBO condition to avoid function call overhead

	a2v = OSL_SLICE1_A2V(osh, 0, (uint32)PKTDATA(osh, p));
	PKTSETDATA(osh, p, (uchar *)a2v);

	for (i = 0; i < HWA_PP_PKT_FRAGINFO_MAX; i++) {
		if (PKTFRAGDATA_LO(osh, p, i)) {
			a2v = OSL_SLICE1_A2V(osh, 0, PKTFRAGDATA_LO(osh, p, i));
			PKTSETFRAGDATA_LO(osh, p, i, a2v);
		}
	}

	return;
}

/**
 * +--------------------------------------------------------------------------+
 *  HWAPP Transfer DDBM Data Buffer To Host Memory Routines
 * +--------------------------------------------------------------------------+
 */
void
hwa_pktpgr_txlfrag_ext_buf_fixup(hwa_dev_t *dev, void *txlbuf)
{
	osl_t *osh;
	uint16 headroom;
	uint16 buf_len;
	uint16 pkt_len;
	uint16 lfrag_len;
	uint16 remain_len;
	uchar *data_buf;
	haddr64_t hme64_frag;

	// Set local
	osh = dev->osh;
	headroom = PKTHEADROOM(osh, txlbuf);
	buf_len = PKTTXBUFSIZE(osh, txlbuf);
	pkt_len = PKTLEN(osh, txlbuf);
	data_buf = PKTDATA(dev->osh, txlbuf);

	// Sanity check.
	ASSERT(PKTEXTBUF(osh, txlbuf));

	if (pkt_len < HWA_PP_PKTDATABUF_TXFRAG_MAX_BYTES) {
		lfrag_len = pkt_len;
		remain_len = 0;
	} else {
		lfrag_len = (HWA_PP_PKTDATABUF_TXFRAG_MAX_BYTES - 4);
		remain_len = pkt_len - lfrag_len;
		// Save headroom.
		PKTSAVEHEADROOM(osh, txlbuf, headroom);
		// Save buffer length.
		PKTSETHMELEN(osh, txlbuf, buf_len);
	}

	// Copy partial Lbuf data buffer
	/* coverity[dont_call] */
	memcpy(PKTPPBUFFERP(txlbuf), data_buf, lfrag_len);

	// Adjust data, head, and end.
	PKTADJDATA(dev->osh, txlbuf, PKTPPBUFFERP(txlbuf),
		HWA_PP_PKTDATABUF_TXFRAG_MAX_BYTES, 0);

	if (remain_len) {
#if defined(SW_PAGING_SWAP)
		if (PKTISDVM(osh, txlbuf)) {
			haddr64_t hme64;

			/* Get the HME address from the virtual address
			 * and flush the data to host.
			 */
			swp_swapper_dtoh_flush((uint32)data_buf,
				&hme64, pkt_len);
			HADDR64_HI_SET(hme64_frag, HWA_HOSTADDR64_HI32(HADDR64_HI(hme64)));
			HADDR64_LO_SET(hme64_frag, HADDR64_LO(hme64));
		} else
#endif /* SW_PAGING_SWAP */
		{
			HADDR64_HI_SET(hme64_frag, 0);
			HADDR64_LO_SET(hme64_frag, (uint32)data_buf);
		}

		// Set the correct length.
		PKTSETLEN(dev->osh, txlbuf, lfrag_len);
		if (PKTISMGMTTXPKT(osh, txlbuf)) {
			// Set hostpktid set to 1(nonzero) for HWA to work
			PKTSETHOSTPKTID(txlbuf, LB_FRAG1, 1);
		}
		PKTSETFRAGLEN(dev->osh, txlbuf, LB_FRAG1, remain_len);
		PKTSETFRAGTOTLEN(dev->osh, txlbuf, remain_len);
		PKTSETFRAGTOTNUM(dev->osh, txlbuf, 1);
		// number of descriptor must be 2.
		ASSERT(HWAPKTNDESC(txlbuf) == 2);
		// Mark stop index
		PKTSETHOSTPKTID(txlbuf, LB_FRAG2, 0);

		if (PKTISPKTFETCHED(osh, txlbuf)) {
			// Store original host data address for the pktfetched packet.
			PKTSETHME_HI(osh, txlbuf, PKTFRAGDATA_HI(osh, txlbuf, LB_FRAG1));
			PKTSETHME_LO(osh, txlbuf, PKTFRAGDATA_LO(osh, txlbuf, LB_FRAG1));
		}

		PKTSETFRAGDATA_HI(dev->osh, txlbuf, LB_FRAG1,
			HADDR64_HI(hme64_frag));
		PKTSETFRAGDATA_LO(dev->osh, txlbuf, LB_FRAG1,
			HADDR64_LO(hme64_frag) + lfrag_len);

		// Convert packet data addresses for HWACOMBO slice1 (non-DVM packets)
		if (!PKTISDVM(osh, txlbuf)) {
			HWA_PKTPGR_PKTDATA_V2A_CONVERT(dev, txlbuf);
		}
	} else {
		// Free the heap buffer
		if (PKTISMGMTTXPKT(osh, txlbuf)) {
			MGMT_PKTFREE(osh, (void *)PKTEXTBUF(osh, txlbuf));
		} else {
			if (PKTISDVM(osh, txlbuf)) {
				DVMFREE(osh, (void *)PKTEXTBUF(osh, txlbuf),
					MAXPKTDATABUFSZ);
			} else {
				MFREE(osh, (void *)PKTEXTBUF(osh, txlbuf),
					MAXPKTDATABUFSZ);
			}
		}
		// Clear LBF_MGMT_TX_PKT
		PKTCLRMGMTTXPKT(osh, txlbuf);
		// Clear DVM flag
		PKTCLRDVM(osh, txlbuf);
		// Clear poolid
		PKTSETPOOL_TX(osh, txlbuf, FALSE, NULL);
		// Clear LBF_BUF_ALLOC
		PKTCLRBUFALLOC(dev->osh, txlbuf);
		// Clear LOCAL
		PKTCLREXTBUF(dev->osh, txlbuf);
	}
}

static void
_hwa_pktpgr_mgmt_pkt_to_ddbm(hwa_dev_t *dev, void *mgmt_pkt, void *txlbuf)
{
	bool has_txh;
	uint16 pkt_mapid;
	uint16 pktlen;
	uint16 buf_len;

	// Save DDBM PktMapID
	pkt_mapid = PKTMAPID(txlbuf);

	has_txh = WLPKTTAG(mgmt_pkt)->flags & WLF_TXHDR;
	pktlen = PKTLEN(dev->osh, mgmt_pkt);
	buf_len = PKTTXBUFSIZE(dev->osh, mgmt_pkt);

	/* Packet buffer length from pool cannot be larger than the ddbm max data buffer size
	 * because there is no HME_LCL buffer anymore.
	 */
	if (LB_POOL(mgmt_pkt) && (buf_len >= HWA_PP_PKTDATABUF_TXFRAG_MAX_BYTES)) {
		OSL_SYS_HALT();
	}

	// Copy Lbuf Context
	/* coverity[dont_call] */
	memcpy(txlbuf, mgmt_pkt, LBUFMGMTSZ);

	if ((has_txh && (pktlen < HWA_PP_PKTDATABUF_TXFRAG_MAX_BYTES)) ||
		(buf_len < HWA_PP_PKTDATABUF_TXFRAG_MAX_BYTES)) {
		// Copy Lbuf data buffer.
		if (buf_len < HWA_PP_PKTDATABUF_TXFRAG_MAX_BYTES) {
			/* coverity[dont_call] */
			memcpy(PKTPPBUFFERP(txlbuf), PKTHEAD(dev->osh, mgmt_pkt), buf_len);
			// Adjust data, head, and end.
			PKTADJDATA(dev->osh, txlbuf, PKTPPBUFFERP(txlbuf),
				HWA_PP_PKTDATABUF_TXFRAG_MAX_BYTES,
				PKTHEADROOM(dev->osh, mgmt_pkt));
		} else {
			/* coverity[dont_call] */
			memcpy(PKTPPBUFFERP(txlbuf), PKTDATA(dev->osh, mgmt_pkt), pktlen);
			// Adjust data, head, and end.
			PKTADJDATA(dev->osh, txlbuf, PKTPPBUFFERP(txlbuf),
				HWA_PP_PKTDATABUF_TXFRAG_MAX_BYTES, 0);
		}

		// Clear LBF_MGMT_TX_PKT
		PKTCLRMGMTTXPKT(dev->osh, txlbuf);
		// Clear DVM flag
		PKTCLRDVM(dev->osh, txlbuf);
		// Clear poolid
		PKTSETPOOL_TX(dev->osh, txlbuf, FALSE, NULL);
		// Free the allocated buffer
		MGMT_PKTFREE(dev->osh, mgmt_pkt);
	} else {
		// Store the external buffer address.
		PKTSETEXTBUF(dev->osh, txlbuf, mgmt_pkt);
		PKTSETBUFALLOC(dev->osh, txlbuf);
	}

	// Reset headroom
	PKTSAVEHEADROOM(dev->osh, txlbuf, 0);
	// Restore DDBM PktMapId
	PKTMAPID(txlbuf) = pkt_mapid;
	// Mark as DDBM PKT
	PKTSETHWADDMBPKT(dev->osh, txlbuf);
	// Mark packet as TXPFRAG
	PKTSETTXPFRAG(dev->osh, txlbuf);
}

void *
hwa_pktpgr_mgmt_pkt_to_ddbm(hwa_dev_t *dev, void *mgmt_pkt)
{
	hwa_pktpgr_t *pktpgr;
	void *txlbuf;

	// Setup locals
	pktpgr = &dev->pktpgr;

	// If out of resource, try to refill again and polling response.
	if (pktpgr->txlbufpool.avail < (HWA_PP_TXLBUFPOOL_LEN_RSV + 1)) {
		// Refill txlbufpool
		hwa_txpost_txlbufpool_fill(dev, TRUE);
	}

	txlbuf = hwa_txpost_txbuffer_get(dev, TRUE, FALSE);
	if (txlbuf) {
		HWA_INFO(("%s: Get DDBM (%d) to page-out MGMT frame(%p)!\n",
			__FUNCTION__, PKTMAPID(txlbuf), mgmt_pkt));
		_hwa_pktpgr_mgmt_pkt_to_ddbm(dev, mgmt_pkt, txlbuf);
	}

	return txlbuf;
}

/**
 * +--------------------------------------------------------------------------+
 *  HWAPP PQP Service Function
 * +--------------------------------------------------------------------------+
 */

#if defined(HNDPQP)
void // Force using emergency resv DDBM to fill pqplbufpool
hwa_pktpgr_pqp_pgi_spl_set(struct hwa_dev *dev, bool pqp_pgi_spl)
{
	hwa_pktpgr_t *pktpgr;

	HWA_FTRACE(HWApp);
	HWA_AUDIT_DEV(dev);

	// Setup locals
	pktpgr = &dev->pktpgr;

	pktpgr->pqp_pgi_spl = pqp_pgi_spl;
}

#ifndef HWA_PKTPGR_PQP
/**
 *  PQP Lbuf Pool management.
 *
 *  Each DBM packet in the pqplbufpool has a paired HBM packet.
 *  Packets allocated from pqplbufpool are NOT cleared as PQP will explicitly
 *  DMA into them, to overwrite the lbuf context and data buffer.
 *
 *  hwa_pktpgr_t::pqplbufpool is pre-filled in hwa_up(), see hwa_mac.c
 */

void // Schedule a HWA_PP_PAGEMGR_ALLOC_TX request to replenish pqplbufpool
hwa_pktpgr_pqplbufpool_fill(hwa_dev_t *dev)
{
	_hwa_pktpgr_lbufpool_fill(dev, &dev->pktpgr.pqplbufpool,
		HWA_PP_PAGEMGR_ALLOC_TX, HWA_PP_CMD_TAGGED,
		dev->pktpgr.pqp_pgi_spl);
}   // hwa_pktpgr_pqplbufpool_fill()

int  // Determine the number of packets readilly available in pqplbufpool
hwa_pqp_pkt_cnt(struct hwa_dev *dev)
{
	hwa_pktpgr_t *pktpgr;

	HWA_FTRACE(HWApp);
	HWA_AUDIT_DEV(dev);

	pktpgr = &dev->pktpgr;

	return pktpgr->pqplbufpool.avail;

}   // hwa_pqp_pkt_cnt()

void * // Allocate a packet from pqplbufpool, scheduling a refill if required
hwa_pqp_pkt_get(struct hwa_dev *dev)
{
	hwa_pktpgr_t *pktpgr;
	hwa_pp_lbuf_t *pqp_lbuf;
	hwa_pp_pqplbufpool_t *pqplbufpool;

	HWA_FTRACE(HWApp);
	HWA_AUDIT_DEV(dev);

	pktpgr = &dev->pktpgr;
	pqplbufpool = &pktpgr->pqplbufpool;

	if (pqplbufpool->n_pkts <= HWA_PP_PQPLBUFPOOL_THRESHOLD)
		hwa_pktpgr_pqplbufpool_fill(dev);

	if (pqplbufpool->avail == 0)
		return NULL;

	ASSERT(pqplbufpool->pkt_head != NULL);
	pqp_lbuf = pqplbufpool->pkt_head;
	pqplbufpool->pkt_head = (hwa_pp_lbuf_t *)PKTLINK(pqp_lbuf);

	if (pqplbufpool->pkt_head == NULL) {
		pqplbufpool->pkt_tail = NULL;
	}

	// No bzero, fixup. PQP will overwrite entire lbuf context + databuffer

	pqplbufpool->avail--;
	pqplbufpool->n_pkts--;

	return pqp_lbuf;
}   // hwa_pqp_pkt_get()

#else /* !HWA_PKTPGR_PQP */

void
hwa_pktpgr_pqp_pgo(struct hwa_dev *dev, uint16 pqc_id, uint16 pqc_mode,
	uint16 mpdu_count, void *pktlist_head, void *pktlist_tail)
{
	void *txlbuf, *txlbuf_link, *tx_head, *tx_tail;
	uint16 mpdu, pkt_count;
	osl_t *osh;

	// Audit pre-conditions
	HWA_AUDIT_DEV(dev);

	// Setup locals
	osh = dev->osh;
	txlbuf = pktlist_head;
	tx_head = tx_tail = NULL;
	mpdu = 0;
	pkt_count = 0;

	// Walk through packet list for
	// 1. DBM audit
	// 2. Allocate DDBM to store MGMT frame for pqc push
	// 3. Account the pkt_count for the packet list
	while (txlbuf != NULL) {
		txlbuf_link = PKTLINK(txlbuf);
		PKTSETLINK(txlbuf, NULL);

		if (PKTISLOCALMGMTTXPKT(osh, txlbuf)) {
			void *mgmt_ddbm;

			mgmt_ddbm = hwa_pktpgr_mgmt_pkt_to_ddbm(dev, txlbuf);
			if (mgmt_ddbm) {
				txlbuf = mgmt_ddbm;
			} else {
				// Relink the packet list
				PKTSETLINK(txlbuf, txlbuf_link);

				// page out current pktlist to release more DDBMs.
				if (tx_tail && mpdu) {
					hwa_pktpgr_pagemgr_pqc_push_req(dev,
						HWA_PP_CMD_NOT_TAGGED, pqc_id, pqc_mode,
						mpdu, pkt_count, tx_head, tx_tail);
					tx_head = tx_tail = NULL;
					mpdu = 0;
					pkt_count = 0;
				} else {
					HWA_PRINT("%s: No DDBM to page-out MGMT frame!\n",
						__FUNCTION__);
					OSL_SYS_HALT();
				}
				continue;
			}
			// MGMT frame should not have next pointer.
			ASSERT(PKTNEXT(dev->osh, txlbuf) == NULL);
		} else {
			if (PKTISBUFALLOC(dev->osh, txlbuf)) {
				ASSERT(PKTEXTBUF(dev->osh, txlbuf));
			} else {
				HWA_PP_PKTNEXT_COUNT(dev, txlbuf, pkt_count);
			}
		}

		// HWPQP will check num_desc to traverse the pktlist.
		// If num_desc is 0, set the correct value.
		if ((!PKTISHWA3BPKT(osh, txlbuf)) && (HWAPKTNDESC(txlbuf) == 0)) {
			uint16 num_desc = 0;
			if (PKTISMGMTTXPKT(osh, txlbuf)) {
				num_desc += 1;
			} else {
				void *next;
				/* AMSDU use PKTNEXT to link MSDUs when aggsf > 4 */
				FOREACH_PP_PKT(dev->osh, next, txlbuf) {
					num_desc += PKTLEN(osh, next) ? 1 : 0;
					num_desc += PKTFRAGTOTNUM(osh, next);
				}
			}
			ASSERT(num_desc > 0);
			HWAPKTSETNDESC(txlbuf, num_desc);
			HWA_INFO(("%s: Set Use num_desc to %d for DDBM(%d)\n",
				__FUNCTION__, num_desc, PKTMAPID(txlbuf)));
		}
		ASSERT(HWAPKTNDESC(txlbuf));

		mpdu++;
		pkt_count++;

		if (tx_tail == NULL) {
			tx_head = tx_tail = txlbuf;
		} else {
			PKTSETLINK(tx_tail, txlbuf);
			tx_tail = txlbuf;
		}

		txlbuf = txlbuf_link;
	}

	// If there is no packets in the pktlist, don't issue pqc_push request.
	if (tx_tail && mpdu) {
		hwa_pktpgr_pagemgr_pqc_push_req(dev, HWA_PP_CMD_NOT_TAGGED, pqc_id, pqc_mode,
			mpdu, pkt_count, tx_head, tx_tail);
	}
}

void
hwa_pktpgr_pqp_join(struct hwa_dev *dev, uint16 pqc_mode,
	uint16 pqc_A, uint16 pqc_B)
{
	_hwa_pktpgr_pagemgr_pqc_join_req(dev, HWA_PP_CMD_NOT_TAGGED, pqc_mode,
		pqc_A, pqc_B);
	hwa_pktpgr_pagemgr_pqc_join_wait_to_finish(dev);
}

int
hwa_pktpgr_pqp_pgi(struct hwa_dev *dev, uint16 pqc_id, uint16 mpdu_count)
{
	return hwa_pktpgr_pagemgr_pqc_pull_req(dev, HWA_PP_CMD_NOT_TAGGED,
		pqc_id, mpdu_count, dev->pktpgr.pqp_pgi_spl);
}
#endif /* !HWA_PKTPGR_PQP */
#endif /* HNDPQP */

/**
 * +--------------------------------------------------------------------------+
 *  HWAPP Host Packet Queue Pull/Push Function
 * +--------------------------------------------------------------------------+
 */

static uint16
hwa_pktpgr_push_pkts_process(struct hwa_dev *dev, struct spktq *pkt_list,
	struct spktq *push_q)
{
	uint16 pkt_count;
	void *pkt, *push_pkt;

	pkt_count = spktq_n_pkts(pkt_list);
	while ((pkt = spktq_deq(pkt_list))) {
		push_pkt = pkt;
		if (PKTISLOCALMGMTTXPKT(dev->osh, pkt)) {
			push_pkt = hwa_pktpgr_mgmt_pkt_to_ddbm(dev, pkt);
			if (push_pkt == NULL) {
				pkt_count--;
				// No DDBM to push, free the packet.
				PKTFREE(dev->osh, pkt, TRUE);
				continue;
			}
			// MGMT frame should not have next pointer.
			ASSERT(PKTNEXT(dev->osh, push_pkt) == NULL);
		} else {
			if (PKTISBUFALLOC(dev->osh, push_pkt)) {
				ASSERT(PKTEXTBUF(dev->osh, push_pkt));
			} else {
				HWA_PP_PKTNEXT_COUNT(dev, push_pkt, pkt_count);
			}
		}

		// HWA will check num_desc to traverse the pktlist.
		// If num_desc is 0, set the correct value.
		if ((!PKTISHWA3BPKT(dev->osh, push_pkt)) && (HWAPKTNDESC(push_pkt) == 0)) {
			uint16 num_desc = 0;
			if (PKTISMGMTTXPKT(dev->osh, push_pkt)) {
				num_desc += 1;
			} else {
				void *next;
				/* AMSDU use PKTNEXT to link MSDUs when aggsf > 4 */
				FOREACH_PP_PKT(dev->osh, next, push_pkt) {
					num_desc += PKTLEN(dev->osh, next) ? 1 : 0;
					num_desc += PKTFRAGTOTNUM(dev->osh, next);
				}
			}
			ASSERT(num_desc > 0);
			HWAPKTSETNDESC(push_pkt, num_desc);
			HWA_INFO(("%s: Set Use num_desc to %d for DDBM(%d)\n",
				__FUNCTION__, num_desc, PKTMAPID(push_pkt)));
		}
		ASSERT(HWAPKTNDESC(push_pkt));

		spktq_enq(push_q, push_pkt);
	}

	return pkt_count;
}

// Push pkts to the HDBM due to low DDBM resource
static void
hwa_pktpgr_push_pkts_to_host(struct hwa_dev *dev, uint16 pqc_id,
	struct spktq *pkt_list, hwa_pp_pqc_t *pqc)
{
	uint16 mpdu_count, pkt_count, pktmapid_head, pktmapid_tail;
	void *pktlist_head, *pktlist_tail;
	struct spktq push_q;

	// Audit pre-conditions
	HWA_AUDIT_DEV(dev);

	// Setup locals
	spktq_init(&push_q, PKTQ_LEN_MAX);

	pkt_count = hwa_pktpgr_push_pkts_process(dev, pkt_list, &push_q);
	mpdu_count = spktq_n_pkts(&push_q);

	// Push mpdu
	if (mpdu_count) {
		pktlist_head = spktq_peek_head(&push_q);
		pktlist_tail = spktq_peek_tail(&push_q);
		pktmapid_head = PKTMAPID(pktlist_head);
		pktmapid_tail = PKTMAPID(pktlist_tail);

#ifdef HWA_PKTPGR_PSPL_USE_PQP
		// Use PQC_PUSH and store the context in the pqc table.
		hwa_pktpgr_pagemgr_pqc_push_req(dev, HWA_PP_CMD_TAGGED,
			pqc_id, HWA_PP_PQC_APPEND,
			mpdu_count, pkt_count, pktlist_head, pktlist_tail);
#else /* !HWA_PKTPGR_PSPL_USE_PQP */
		// Use PUSH_MPDU
		hwa_pktpgr_pagemgr_push_mpdu_req(dev, HWA_PP_CMD_TAGGED,
			pktlist_head, pktlist_tail, pkt_count, mpdu_count,
			(pqc->hbm_mpdu_count > 0) ?
			pqc->hbm_pktid_tail : HWA_PP_PKT_MAPID_INVALID);
#endif /* !HWA_PKTPGR_PSPL_USE_PQP */

		// Save packets in the host before really page-out process
		if (pqc->hbm_mpdu_count == 0) {
			HWA_INFO(("  %s: Push-head %d packet [%d .. %d] to host\n",
				__FUNCTION__, mpdu_count, pktmapid_head,
				pktmapid_tail));

			pqc->hbm_pktid_head = pktmapid_head;
			pqc->hbm_pktid_tail = pktmapid_tail;
			pqc->hbm_mpdu_count = mpdu_count;
		} else {
			HWA_INFO(("  %s: Push-tail %d packet [%d .. %d] to host "
				"[%d .. %d] mpdu_cnt %d\n", __FUNCTION__, mpdu_count,
				pktmapid_head, pktmapid_tail,
				pqc->hbm_pktid_head, pqc->hbm_pktid_tail,
				pqc->hbm_mpdu_count));

			pqc->hbm_pktid_tail = pktmapid_tail;
			pqc->hbm_mpdu_count += mpdu_count;
		}
	}

	// Deinit the temporary q
	spktq_deinit(&push_q);

	HWA_INFO(("%s : mpdu cnt %d pkt cnt %d total host mpdu cnt %d\n",
		__FUNCTION__, mpdu_count, pkt_count, pqc->hbm_mpdu_count));
}

#ifdef HWA_PKTPGR_PSPL_USE_PQP
// Return count of processed mpdu
static uint16
hwa_pktpgr_pull_process(hwa_dev_t *dev, struct spktq *pkt_list,
	bool push_to_host)
{
	hwa_pktpgr_t *pktpgr;
	struct spktq *tag_pull_q;
	uint16 processed;
	hwa_pp_lbuf_t *txlbuf;
	void *pkt;

	// Audit pre-conditions
	HWA_AUDIT_DEV(dev);

	// Setup locals
	pktpgr = &dev->pktpgr;
	tag_pull_q = &pktpgr->tag_pull_q;
	processed = spktq_n_pkts(tag_pull_q);

	// Check.
	if (spktq_empty(tag_pull_q)) {
		HWA_INFO(("%s: Why, tag_pull_q is empty\n", __FUNCTION__));
		OSL_SYS_HALT();
		return 0;
	}

	spktq_enq_list(pkt_list, tag_pull_q);

	return processed;
}

// Pull pkts from HDBM for later page out process
static bool
hwa_pktpgr_pull_pkts_from_host(struct hwa_dev *dev, uint16 pqc_id,
	struct spktq *pkt_list, hwa_pp_pqc_t *pqc, bool push_to_host)
{
	hwa_pktpgr_t *pktpgr;
	uint16 processed;
	bool empty;

	// Audit pre-conditions
	HWA_AUDIT_DEV(dev);

	// Setup locals
	pktpgr = &dev->pktpgr;
	empty = TRUE;

	BCM_REFERENCE(pktpgr);

	ASSERT(spktq_n_pkts(&pktpgr->tag_pull_q) == 0);

	if (pqc->hbm_mpdu_count) {
		HWA_INFO(("%d MPDU in pqc <%d>\n",
			pqc->hbm_mpdu_count, pqc_id));

		if (hwa_pktpgr_pagemgr_pqc_pull_req(dev, HWA_PP_CMD_TAGGED,
			pqc_id, pqc->hbm_mpdu_count, TRUE)) {
			HWA_PRINT("%s: no pull request !\n", __FUNCTION__);
			OSL_SYS_HALT();
		}

		processed = hwa_pktpgr_pull_process(dev, pkt_list, push_to_host);

		HWA_INFO(("Processed <%d> packets on pqc <%d>\n",
			processed, pqc_id));

		ASSERT(pqc->hbm_mpdu_count >= processed);
		pqc->hbm_mpdu_count -= processed;

		if (pqc->hbm_mpdu_count == 0) {
			pqc->hbm_pktid_head = HWA_PP_PKT_MAPID_INVALID;
			pqc->hbm_pktid_tail = HWA_PP_PKT_MAPID_INVALID;
			if (!push_to_host) {
				hwa_pktpgr_pagemgr_pqc_reset(dev, pqc_id);
			}
		} else {
			empty = FALSE;
		}
	}

	return empty;
}

// Free pulled pkts to release DDBM resource
static void
hwa_pktpgr_free_pulled_pkts(hwa_dev_t *dev, uint16 pqc_id,
	struct spktq *pkt_list,	hwa_pp_pqc_t *pqc)
{
	uint16 mpdu_count, pkt_count, pktmapid_head, pktmapid_tail;
	void *pktlist_head, *pktlist_tail;
	struct spktq push_q;

	// Audit pre-conditions
	HWA_AUDIT_DEV(dev);

	// Setup locals
	spktq_init(&push_q, PKTQ_LEN_MAX);

	pkt_count = hwa_pktpgr_push_pkts_process(dev, pkt_list, &push_q);
	mpdu_count = spktq_n_pkts(&push_q);

	// Push mpdu
	if (mpdu_count) {
		pktlist_head = spktq_peek_head(&push_q);
		pktlist_tail = spktq_peek_tail(&push_q);
		pktmapid_head = PKTMAPID(pktlist_head);
		pktmapid_tail = PKTMAPID(pktlist_tail);

		// Use PQC_PUSH and store the context in the pqc table.
		hwa_pktpgr_pagemgr_pqc_push_req(dev, HWA_PP_CMD_TAGGED,
			pqc_id, HWA_PP_PQC_PREPEND,
			mpdu_count, pkt_count, pktlist_head, pktlist_tail);

		// Save packets in the host before really page-out process
		if (pqc->hbm_mpdu_count == 0) {
			HWA_INFO(("  %s: Push %d packet [%d .. %d] to host\n",
				__FUNCTION__, mpdu_count, pktmapid_head,
				pktmapid_tail));
			pqc->hbm_pktid_head = pktmapid_head;
			pqc->hbm_pktid_tail = pktmapid_tail;
			pqc->hbm_mpdu_count = mpdu_count;
		} else {
			HWA_INFO(("  %s: Push %d packet to head [%d .. %d] to host "
				"[%d .. %d] mpdu_cnt %d\n", __FUNCTION__, mpdu_count,
				pktmapid_head, pktmapid_tail,
				pqc->hbm_pktid_head, pqc->hbm_pktid_tail,
				pqc->hbm_mpdu_count));
			pqc->hbm_pktid_head = pktmapid_head;
			pqc->hbm_mpdu_count += mpdu_count;
		}
	}

	// Deinit the temporary q
	spktq_deinit(&push_q);

	HWA_INFO(("%s : mpdu cnt %d pkt cnt %d total host mpdu cnt %d\n",
		__FUNCTION__, mpdu_count, pkt_count, pqc->hbm_mpdu_count));

}

// Move PQC content of specific fifo to temparary sync PQC content
void
hwa_pktpgr_pqc_move_from_hpktq_to_hsyncq(hwa_dev_t *dev, int fifo_idx)
{
	hwa_pktpgr_pagemgr_pqc_move(dev, HWA_PP_FIFO2PQCID(fifo_idx), HWA_PP_HPKTQSYNC_PQCID);
}

#else /* !HWA_PKTPGR_PSPL_USE_PQP */

// Return count of processed mpdu
static uint16
hwa_pktpgr_pull_process(hwa_dev_t *dev, uint16 *pkt_mapid,
	bool last, struct spktq *pkt_list, bool push_to_host)
{
	hwa_pktpgr_t *pktpgr;
	struct spktq *tag_pull_q;
	struct spktq sync_free_q;
	uint16 processed;
	uint16 mpdu_cnt;
	hwa_pp_lbuf_t *txlbuf;
	void *pkt;
	bool drop_pkt;

	// Audit pre-conditions
	HWA_AUDIT_DEV(dev);

	// Setup locals
	pktpgr = &dev->pktpgr;
	tag_pull_q = &pktpgr->tag_pull_q;
	mpdu_cnt = spktq_n_pkts(tag_pull_q);
	drop_pkt = FALSE;

	// Init the temporary q
	spktq_init(&sync_free_q, PKTQ_LEN_MAX);

	// Check.
	if (spktq_empty(tag_pull_q)) {
		HWA_INFO(("%s: Why, tag_pull_q is empty\n", __FUNCTION__));
		return 0;
	}

	// Release tail pkt if last is FALSE, because I need to use tail
	// pkt_mapid as next PULL key.
	if (!last) {
		void *tail;

		pkt = spktq_deq_tail(tag_pull_q);
		*pkt_mapid = PKTMAPID(pkt);

		// HWA will pull next pointer of each pkt. So need to free it.
		while ((tail = pktchain_deq_tail(dev->osh, pkt)) != pkt) {
			spktq_enq(&sync_free_q, tail);
		}

		spktq_enq_head(&sync_free_q, pkt);

		hwa_pktpgr_free_ddbm_pkt(dev, spktq_peek_head(&sync_free_q),
			spktq_peek_tail(&sync_free_q), spktq_n_pkts(&sync_free_q));
	}

	while ((pkt = spktq_deq(tag_pull_q))) {
		txlbuf = (hwa_pp_lbuf_t *)pkt;

		hwa_txstat_pagein_rsp_fixup(dev, txlbuf);

		// for HWA_PP_PAGEMGR_PULL_MPDU. Manually do it to bypass the issue.
		if (HWA_PTR2UINT(PKTDATA(dev->osh, txlbuf)) >=
			HADDR64_LO(pktpgr->hostpktpool_haddr64)) {
			uint32 data_addr, hdbm_addr, data_offset;

			data_addr = HWA_PTR2UINT(PKTDATA(dev->osh, txlbuf));
			hdbm_addr = HWA_TABLE_ADDR(hwa_pp_lbuf_t,
				HADDR64_LO(pktpgr->hostpktpool_haddr64), PKTMAPID(txlbuf));
			data_offset = data_addr - hdbm_addr;

			if (data_offset < HWA_PP_LBUF_SZ) {
				PKTSETDATA(dev->osh, txlbuf,
					HWA_PTR2UINT(txlbuf) + data_offset);
			} else {
				drop_pkt = TRUE;
			}
		}

		if (drop_pkt) {
			HWA_WARN(("%s: drop pkt<0x%p> due to corrupted data pointer\n",
				__FUNCTION__, txlbuf));
#if defined(BCMDBG) || defined(HWA_DUMP)
			prhex("Corrupted packet", (void *)txlbuf, HWA_PP_LBUF_SZ);
#endif
			ASSERT(0);
			PKTFREE(dev->osh, txlbuf, TRUE);
			drop_pkt = FALSE;
		} else {
			spktq_enq(pkt_list, txlbuf);
		}
	}

	spktq_deinit(&sync_free_q);

	processed = last ? mpdu_cnt : (mpdu_cnt - 1);

	return processed;
}

// Pull pkts from HDBM for later page out process
static bool
hwa_pktpgr_pull_pkts_from_host(struct hwa_dev *dev, uint16 pqc_id,
	struct spktq *pkt_list, hwa_pp_pqc_t *pqc, bool push_to_host)
{
	hwa_pktpgr_t *pktpgr;
	uint16 processed;
	bool empty, last;
	uint32 swar = 0;

	// Audit pre-conditions
	HWA_AUDIT_DEV(dev);

	// Setup locals
	pktpgr = &dev->pktpgr;
	empty = TRUE;
#ifdef HWA_QT_TEST
	swar = 0xBFBF;
#endif

	ASSERT(spktq_n_pkts(&pktpgr->tag_pull_q) == 0);
	if (pqc->hbm_mpdu_count) {
		HWA_INFO(("%d MPDU in hdbm [%d .. %d]\n",
			pqc->hbm_mpdu_count,
			pqc->hbm_pktid_head, pqc->hbm_pktid_tail));

		if (hwa_pktpgr_pagemgr_pull_req(dev, HWA_PP_PAGEMGR_PULL_MPDU,
			HWA_PP_CMD_TAGGED, pqc->hbm_pktid_head, pqc->hbm_mpdu_count,
			swar, TRUE)) {
			HWA_PRINT("%s: no pull request !\n", __FUNCTION__);
			OSL_SYS_HALT();
		}

		/* Actual page in cnt */
		last = (spktq_n_pkts(&pktpgr->tag_pull_q) == pqc->hbm_mpdu_count);

		/* Process pulled packets */
		processed = hwa_pktpgr_pull_process(dev,
			&pqc->hbm_pktid_head, last, pkt_list, push_to_host);
		// Infinite loop happens if processed is 0.
		ASSERT(processed >= 1);
		pqc->hbm_mpdu_count -= processed;

		HWA_INFO(("Processed <%d> hdbm packets pending %d\n",
			processed, pqc->hbm_mpdu_count));

		if (pqc->hbm_mpdu_count == 0) {
			pqc->hbm_pktid_head = HWA_PP_PKT_MAPID_INVALID;
			pqc->hbm_pktid_tail = HWA_PP_PKT_MAPID_INVALID;
		} else {
			empty = FALSE;
		}
	}

	ASSERT(spktq_n_pkts(&pktpgr->tag_pull_q) == 0);

	return empty;
}

// Free pulled pkts to release DDBM resource
static void
hwa_pktpgr_free_pulled_pkts(hwa_dev_t *dev, uint16 pqc_id,
	struct spktq *pkt_list,	hwa_pp_pqc_t *pqc)
{
	struct spktq push_free_q;
	void *pkt, *pktlist_head, *pktlist_tail;
	uint16 mpdu_count, pktmapid_head, pktmapid_tail;

	// Audit pre-conditions
	HWA_AUDIT_DEV(dev);

	// Init the temporary q
	spktq_init(&push_free_q, PKTQ_LEN_MAX);

	if (spktq_n_pkts(pkt_list) == 0) {
		return;
	}

	pktlist_head = spktq_peek_head(pkt_list);
	pktlist_tail = spktq_peek_tail(pkt_list);
	mpdu_count = spktq_n_pkts(pkt_list);

	pktmapid_head = PKTMAPID(pktlist_head);
	ASSERT(pktmapid_head);
	pktmapid_tail = PKTMAPID(pktlist_tail);
	ASSERT(pktmapid_tail);

	HWA_INFO(("%s: free pulled %d pkts [%d .. %d]\n", __FUNCTION__, mpdu_count,
		pktmapid_head, pktmapid_tail));

	// Save packets in the host before really page-out process
	if (pqc->hbm_mpdu_count == 0) {
		HWA_INFO(("  %s: Push %d packet [%d .. %d] to host\n",
			__FUNCTION__, mpdu_count, pktmapid_head,
			pktmapid_tail));
		pqc->hbm_pktid_head = pktmapid_head;
		pqc->hbm_pktid_tail = pktmapid_tail;
		pqc->hbm_mpdu_count = mpdu_count;
	} else {
		HWA_INFO(("  %s: Push %d packet to head [%d .. %d] to host "
			"[%d .. %d] mpdu_cnt %d\n", __FUNCTION__, mpdu_count,
			pktmapid_head, pktmapid_tail,
			pqc->hbm_pktid_head, pqc->hbm_pktid_tail,
			pqc->hbm_mpdu_count));
		pqc->hbm_pktid_head = pktmapid_head;
		pqc->hbm_mpdu_count += mpdu_count;
	}

	while ((pkt = spktq_deq(pkt_list))) {
		void *tail;

		while ((tail = pktchain_deq_tail(dev->osh, pkt)) != pkt) {
			spktq_enq(&push_free_q, tail);
		}

		spktq_enq(&push_free_q, pkt);
	}

	hwa_pktpgr_free_ddbm_pkt(dev, spktq_peek_head(&push_free_q),
		spktq_peek_tail(&push_free_q), spktq_n_pkts(&push_free_q));

	spktq_deinit(&push_free_q);
}
#endif /* !HWA_PKTPGR_PSPL_USE_PQP */

// Push pkts to the HDBM due to low DDBM resource
void
hwa_pktpgr_txfifo_shadow_push_to_host(struct hwa_dev *dev, int fifo_idx,
	struct spktq *pkt_list, hwa_pp_pqc_t *pqc)
{
	hwa_pktpgr_push_pkts_to_host(dev, HWA_PP_FIFO2PQCID(fifo_idx), pkt_list, pqc);
}

// Pull pkts from HDBM for later page out process
bool
hwa_pktpgr_txfifo_shadow_pull_from_host(struct hwa_dev *dev, int fifo_idx,
	struct spktq *pkt_list, hwa_pp_pqc_t *pqc, bool push_to_host)
{
	// Consume all PGO resp ring
	(void)hwa_pktpgr_response(dev, hwa_pktpgr_pageout_rsp_ring,
		HWA_PKTPGR_PAGEOUT_CALLBACK);

	return hwa_pktpgr_pull_pkts_from_host(dev, HWA_PP_FIFO2PQCID(fifo_idx), pkt_list,
		pqc, push_to_host);
}

// Pull pkts from HDBM syncq for later page out process
bool
hwa_pktpgr_txfifo_shadow_pull_from_hsyncq(struct hwa_dev *dev,
	struct spktq *pkt_list, hwa_pp_pqc_t *pqc, bool push_to_host)
{
	// Consume all PGO resp ring
	(void)hwa_pktpgr_response(dev, hwa_pktpgr_pageout_rsp_ring,
		HWA_PKTPGR_PAGEOUT_CALLBACK);

	return hwa_pktpgr_pull_pkts_from_host(dev, HWA_PP_HPKTQSYNC_PQCID, pkt_list,
		pqc, push_to_host);
}

// Free pulled pkts to release DDBM resource
void
hwa_pktpgr_txfifo_shadow_free_pulled_pkts(hwa_dev_t *dev, int fifo_idx,
	struct spktq *pkt_list,	hwa_pp_pqc_t *pqc)
{
	hwa_pktpgr_free_pulled_pkts(dev, HWA_PP_FIFO2PQCID(fifo_idx), pkt_list, pqc);
}

#ifdef HWA_PKTPGR_PUQ2PQC
// Move Tx Shadow context to Packet Queue Context(PQC) directly.
void
hwa_pktpgr_txfifo_shadow_to_pqc(hwa_dev_t *dev, int fifo_idx, hwa_pp_pqc_t *pqc)
{
	hwa_pktpgr_t *pktpgr;
	uint8 trans;

	// Audit pre-conditions
	HWA_AUDIT_DEV(dev);

	// Setup locals
	pktpgr = &dev->pktpgr;

#ifdef HWA_PKTPGR_PSPL_USE_PQP
	trans = HWA_PP_PAGEMGR_PUQ2PQC;
#else
	trans = HWA_PP_PAGEMGR_PUQ2MGR;
#endif

	// Make sure page-in ring and pageout ring are stopped beofre issue the cmd.
	hwa_pktpgr_pagemgr_puq2pqc_req(dev, trans, HWA_PP_CMD_TAGGED,
		HWA_PP_FIFO2PQCID(fifo_idx), fifo_idx);
	(void)memcpy_s(pqc, sizeof(hwa_pp_pqc_t), &pktpgr->tag_pqc, sizeof(hwa_pp_pqc_t));
}
#endif /* HWA_PKTPGR_PUQ2PQC */

/**
 * +--------------------------------------------------------------------------+
 *  HWAPP DMA Reclaim/Map Callback Function
 * +--------------------------------------------------------------------------+
 */

#define RECLAIM_MPDU_CNT_MAX 64

// Pagein packets from HW shadow
//  - Caller hwa_txfifo_dma_reclaim free all reclaimed txlbuf.
//  - Caller wlc_tx_fifo_sync_complete may queue back to low q. (OMG)
bool
hwa_pktpgr_txfifo_shadow_reclaim(struct hwa_dev *dev, uint32 fifo_idx, bool fifo_sync)
{
	int mpdu_count;
	hwa_txfifo_ovflwqctx_t ovflwq;
	hwa_pktpgr_t *pktpgr;
	hwa_txfifo_t *txfifo;
	hwa_txfifo_shadow32_t *shadow32, *myshadow32;
	uint8 swar = 0;
	uint8 trans = 0;

	// Audit pre-conditions
	HWA_AUDIT_DEV(dev);

	// Setup locals
	pktpgr = &dev->pktpgr;
	txfifo = &dev->txfifo;

	// Make sure all previous pagein TxS req are responsed before reclaim it.
	hwa_pktpgr_txstatus_wait_to_finish(dev, fifo_idx);

	/* If there are pending TXS request in SPP,
	 * delete it before enqueuing tagged page-in request.
	 * Because these pending requests will ovelap with tagged page-in requests.
	 */
	if (wlc_spp_src_pend_cnt_tot(dev->wlc, SPP_SCHED_SRC_TXS) != 0) {
		/* Delete the TXS request */
		wlc_spp_txs_delete(dev->wlc, fifo_idx);
	}

	shadow32 = (hwa_txfifo_shadow32_t *)txfifo->txfifo_shadow;
	myshadow32 = &shadow32[fifo_idx];

	// Get packets count from HWA OvfQ.
	mpdu_count = hwa_txfifo_get_ovfq(dev, fifo_idx, &ovflwq);

	// Sanity check to make sure HW and SW mpdu_count is the same.
	// SW count should be larger than HW count due to unprocessed pageout req.
	if (mpdu_count > myshadow32->hw.mpdu_count) {
		HWA_PRINT("HW shadow%d mpdu_count<%d> is mismatch with SW mpdu_count<%d>\n",
			fifo_idx, mpdu_count, myshadow32->hw.mpdu_count);

		hwa_pktpgr_dump_and_halt(pktpgr, hwa_pktpgr_pagein_rsp_ring, FALSE, FALSE);
	}

	if (mpdu_count <= 0) {
		return FALSE;
	}

	if (fifo_sync) {
		swar |= BCM_SBF(HWA_PP_PAGEIN_TXSTATUS_SWAR_MGMT_DDBM,
			HWA_PP_PAGEIN_TXSTATUS_SWAR_FLAGS);
	}

	/* Assuming 8 in 1 AMSDU
	 * Every mpdu requires 2 lfrags to store 8 sdu info
	 * If lfrag size is 320 bytes, 8-in-1 only need 1 txlfrag.
	 */
	mpdu_count = NUM_TXLFRAG_PER_MPDU * mpdu_count;
	trans |= BCM_SBF(HWA_PP_PAGEIN_TXSTATUS, PGI_REQ_TRANS_ID);
	trans |= BCM_SBF(HWA_PP_CMD_TAGGED, PGI_REQ_TRANS_TAG);

	/* Enqueue the request into SPP */
	if (wlc_spp_txs_req(dev->wlc, trans, mpdu_count, (uint8)fifo_idx, swar) == 0) {
		/* Can not fail */
		HWA_WARN(("%s: No spp_txs_req!\n", __FUNCTION__));
#ifdef SPP_DBG
		wlc_spp_dump(dev->wlc, NULL);
#endif /* SPP_DBG */
		OSL_SYS_HALT();
	}

	/* TXS schedule override */
	wlc_spp_schedule_ovr(dev->wlc, SPP_SCHED_SRC_TXS, TRUE);

	// Wait for all packets in HW shadow pagein to SW shadow.
	hwa_pktpgr_txstatus_wait_to_finish(dev, fifo_idx);

	return FALSE;
}

void
hwa_pktpgr_txfifo_reset_pgi_itxs_bmp(struct hwa_dev *dev, uint32 fifo_idx)
{
	hwa_pktpgr_t *pktpgr;
	hwa_txfifo_shadow32_t *shadow32, *myshadow32;

	// Audit pre-conditions
	HWA_AUDIT_DEV(dev);

	// Setup locals
	pktpgr = &dev->pktpgr;
	shadow32 = (hwa_txfifo_shadow32_t *)(&dev->txfifo)->txfifo_shadow;
	myshadow32 = &shadow32[fifo_idx];

	// Reset pgi_itxs to avoid reuse it
	clrbit(pktpgr->pgi_itxs, fifo_idx);

	// Increase HW TXD/AQM count for intermediate txstatus.
	hwa_txfifo_descs_inc(&dev->txfifo, fifo_idx,
		myshadow32->itxs.txd_count, myshadow32->itxs.aqm_count);
	myshadow32->itxs.txd_count = 0;
	myshadow32->itxs.aqm_count = 0;

	// Inflight counter should be 0 after all reclaim operations
	HWA_ASSERT(myshadow32->hw.mpdu_inflight == 0);
}

// Remove specific packets in PageOut Req Q to SW shadow.
void
hwa_pktpgr_pageout_ring_shadow_reclaim(struct hwa_dev *dev, uint32 fifo_idx)
{
	int wr_idx, rd_idx;
	uint16 depth, mpdu, mpdu_count, pkt_count;
	uint16 txd_count;
	hwa_ring_t *req_ring;
	hwa_pktpgr_t *pktpgr;
	hwa_pp_cmd_t *req_cmd;
	hwa_pp_pageout_req_pktlist_t *pktlist;
	hwa_pp_pageout_req_pktlocal_t *pktlocal;
	hwa_pp_lbuf_t *txlbuf, *pktlist_head, *pktlist_tail;
	hwa_txfifo_shadow32_t *shadow32;

	HWA_FTRACE(HWApp);
	HWA_ASSERT(dev != (struct hwa_dev *)NULL);

	// Make sure PageOutReq ring is stopped.
	if (!hwa_pktpgr_req_ring_is_stop(dev, hwa_pktpgr_pageout_req_ring)) {
		HWA_ERROR(("PageOutReq ring is not stop!\n"));
		HWA_ASSERT(0);
	}

	// Setup locals
	pktpgr = &dev->pktpgr;
	req_ring = &pktpgr->pageout_req_ring;
	shadow32 = (hwa_txfifo_shadow32_t *)(&dev->txfifo)->txfifo_shadow;
	shadow32 += fifo_idx;

	// Is empty? hwa_ring_is_cons_all will sync read.
	if (hwa_ring_is_cons_all(req_ring))
		return;

	wr_idx = HWA_RING_STATE(req_ring)->write;
	rd_idx = HWA_RING_STATE(req_ring)->read;
	depth = req_ring->depth;

	HWA_INFO(("Walk \"PO>\" ring to remove fifo%d packets to SW shadow\n", fifo_idx));

	while (rd_idx != wr_idx) {
		// Fetch pageout req cmd
		req_cmd = HWA_RING_ELEM(hwa_pp_cmd_t, req_ring, rd_idx);
		pktlist = &req_cmd->pageout_req_pktlist;
		pktlocal = &req_cmd->pageout_req_pktlocal;

		if (pktlist->fifo_idx == fifo_idx &&
			pktlist->invalid == HWA_PP_CMD_NOT_INVALID) {
			HWA_ASSERT((pktlist->trans == HWA_PP_PAGEOUT_PKTLIST_NR) ||
				(pktlist->trans == HWA_PP_PAGEOUT_PKTLIST_WR) ||
				(pktlist->trans == HWA_PP_PAGEOUT_PKTLOCAL));

			if (pktlist->trans == HWA_PP_PAGEOUT_PKTLIST_NR ||
				pktlist->trans == HWA_PP_PAGEOUT_PKTLIST_WR) {
				pktlist_head = (hwa_pp_lbuf_t *)pktlist->pktlist_head;
				pktlist_tail = (hwa_pp_lbuf_t *)pktlist->pktlist_tail;
				txlbuf = pktlist_head;
				mpdu_count = pktlist->mpdu_count;
				pkt_count = pktlist->pkt_count;
				txd_count = 0;

				for (mpdu = 0; mpdu < mpdu_count; mpdu++) {
					// Alloc: Tx reclaim case.
					HWA_PP_PKT_AUDIT(dev, txlbuf, TRUE, DBM_AUDIT_TX,
						DBM_AUDIT_2DBM, DBM_AUDIT_ALLOC);
					txd_count += HWAPKTNDESC(txlbuf);
					hwa_txstat_pagein_rsp_fixup(dev, txlbuf);
					txlbuf = (hwa_pp_lbuf_t *)PKTLINK(txlbuf);
				}

				HWA_INFO(("  Remove %d packets to SW shadow%d\n",
					mpdu_count, fifo_idx));
			} else {
				txlbuf = (hwa_pp_lbuf_t *)pktlocal->pkt_local;
				pktlist_head = txlbuf;
				pktlist_tail = txlbuf;
				mpdu_count = 1;
				pkt_count = 1;
				txd_count = HWAPKTNDESC(txlbuf);
				HWA_ASSERT(txd_count == 1);
				/* In hwa_txfifo_pktchain_xmit_request(),
				 * only PKTENG packet will keep the local packet.
				 * PKTLOCAL() will be NULL for MGMT frame.
				 * In hwa_txstat_pagein_rsp_fixup_local(), it need PKTLOCAL()
				 * to restore the original local packet pointer.
				 * To avoid NULL pointer reference, set the local packet pointer
				 * before calling hwa_txstat_pagein_rsp_fixup_local().
				 */
				if (!PKTENG_IS_TAGGED(WLPKTTAG(txlbuf))) {
					// Store original local packet address
					PKTSETLOCAL(dev->osh, txlbuf, txlbuf);
				}
				txlbuf = hwa_txstat_pagein_rsp_fixup_local(dev, txlbuf);

				HWA_INFO(("  Remove 1 local packet to SW shadow%d\n", fifo_idx));
			}

			// Accounting
			HWA_COUNT_DEC(pktpgr->pgo_req, 1);

			// Increment inflight counter before calling hwa_txfifo_shadow_enq,
			// which will decrement it. This balances the accounting since
			// mpdu_inflight was never incremented for packets in pageout req ring.
			shadow32->hw.mpdu_inflight += mpdu_count;

			// Link the pktlist to shadow list.
			hwa_txfifo_shadow_enq(dev, fifo_idx, mpdu_count,
				pkt_count, txd_count, pktlist_head, pktlist_tail, 0);

			// Mark invalid Pageout Req.
			pktlist->invalid = HWA_PP_CMD_INVALID;
		}

		// Next.
		rd_idx = (rd_idx + 1) % depth;
	}
}

bool
hwa_pktpgr_pageout_ring_stopped(struct hwa_dev *dev)
{
	return hwa_pktpgr_req_ring_is_stop(dev, hwa_pktpgr_pageout_req_ring);
}

// It's really bad to handle hwa_txfifo_map_pkts by pull-map-bme/push.
// Think about this case, HW shadow has a lot of mpdu per FIFO and DDBM
// is low then the pull-map-push will take log time.
// 1. Stop PageOutReq, PageInReq rings in hwa_pktpgr_map_pkts_prep()
// 2. Shadow map, both SW and HW in hwa_txfifo_map_pkts() per FIFO.
// 3. PageInRsp, PageOutReq map in hwa_pktpgr_ring_map_pkts()
// 4. Start PageOutReq, PageInReq rings in hwa_pktpgr_map_pkts_done()
void
hwa_pktpgr_map_pkts_prep(struct hwa_dev *dev)
{
	// Stop PageOutReq and PageInReq rings because we are going
	// to pull-map-push HW shadow [OvfQ]

	// Stop PageInReq
	hwa_pktpgr_req_ring_stop(dev, "PageInReq", hwa_pktpgr_pagein_req_ring, FALSE);

	// Stop PageOutReq
	hwa_pktpgr_req_ring_stop(dev, "PageOutReq", hwa_pktpgr_pageout_req_ring, FALSE);
}

// Start PageOutReq and PageInReq rings
void
hwa_pktpgr_map_pkts_done(struct hwa_dev *dev)
{
	// Clear PageInReq ring stop bit
	hwa_pktpgr_req_ring_start(dev, "PageInReq", hwa_pktpgr_pagein_req_ring);

	// Clear PageOutReq ring stop bit
	hwa_pktpgr_req_ring_start(dev, "PageOutReq", hwa_pktpgr_pageout_req_ring);
}

// Return count of processed mpdu
static int
hwa_pktpgr_map_pkts_process(hwa_dev_t *dev, void *cb, void *ctx, uint16 *pkt_mapid)
{
	uint32 map_result;
	hwa_pktpgr_t *pktpgr;
	hwa_pp_lbuf_t *txlbuf;
	struct spktq *tag_pull_q;
	struct spktq dirty_q, clean_q;
	map_pkts_cb_fn map_pkts_cb;
	uint16 n_pkts;
	int mpdu_cnt;

	// Audit pre-conditions
	HWA_AUDIT_DEV(dev);

	// Setup locals
	map_pkts_cb = (map_pkts_cb_fn)cb;
	pktpgr = &dev->pktpgr;
	tag_pull_q = &pktpgr->tag_pull_q;
	mpdu_cnt = spktq_n_pkts(tag_pull_q);

	// Init the temporary q
	spktq_init(&dirty_q, PKTQ_LEN_MAX);
	spktq_init(&clean_q, PKTQ_LEN_MAX);

	// Check.
	if (spktq_empty(tag_pull_q)) {
		HWA_INFO(("Why, tag_pull_q is empty\n"));
		return 0;
	}

	HWA_INFO(("  Processing <%d> pulled packets, head<%p>\n",
		spktq_n_pkts(tag_pull_q), spktq_peek_head(tag_pull_q)));

	// get pkt_mapid saved when pull lbuf from HDBM
	// as next PULL key.
	*pkt_mapid = pktpgr->tag_pull_next_mapid;
	txlbuf = spktq_deq(tag_pull_q);

	while (txlbuf) {
		//HWA_INFO(("  [mpdu-%d]: txlbuf<0x%p> pkt_mapid<%d>\n",
		//	idx++, txlbuf, PKTMAPID(txlbuf)));

		// Do map cb
		map_result = map_pkts_cb(ctx, (void*)txlbuf);

		if (map_result & MAP_PKTS_CB_DIRTY) {
			// Dirty, push back
			//HWA_INFO(("  Map result is dirty, push pkttag pkt_mapid<%d>\n",
			//	PKTMAPID(txlbuf)));
			spktq_enq(&dirty_q, txlbuf);
		} else {
			// Clean, just free to DDBM
			//HWA_INFO(("  Map result is clean, free to DDBM pkt_mapid<%d>\n",
			//	PKTMAPID(txlbuf)));
			spktq_enq(&clean_q, txlbuf);
		}

		// next
		txlbuf = spktq_deq(tag_pull_q);

	}

	HWA_ASSERT(spktq_empty(tag_pull_q));

	// Push dirty pkttag
	n_pkts = spktq_n_pkts(&dirty_q);
	if (n_pkts) {
		hwa_pktpgr_pagemgr_push_pkttag_req(dev,
			HWA_PP_CMD_TAGGED, spktq_peek_head(&dirty_q),
			spktq_peek_tail(&dirty_q), n_pkts, n_pkts);
	}

	// Free clean
	n_pkts = spktq_n_pkts(&clean_q);
	if (n_pkts) {
		hwa_pktpgr_free_ddbm_pkt(dev, spktq_peek_head(&clean_q),
			spktq_peek_tail(&clean_q), n_pkts);
	}

	// Deinit the temporary q
	spktq_deinit(&dirty_q);
	spktq_deinit(&clean_q);

	return mpdu_cnt;
}

// HW shadow map
// PULL-MAP-PUSH OvfQ
// Need to consider the DDBM availability
void
hwa_pktpgr_map_pkts(hwa_dev_t *dev, uint32 fifo_idx, void *cb, void *ctx)
{
	hwa_pktpgr_t *pktpgr;
	hwa_txfifo_ovflwqctx_t ovflwq;
	int processed, ovfq_mpdu_cnt, req_loop;
	uint16 pkt_mapid;
	uint32 swar = 0;

	// Audit pre-conditions
	HWA_AUDIT_DEV(dev);
	HWA_ASSERT(fifo_idx < HWA_TX_FIFOS);

	// Setup locals
	pktpgr = &dev->pktpgr;
#ifdef HWA_QT_TEST
	swar = 0xBFBF;
#endif

	// Get OvfQ
	ovfq_mpdu_cnt = hwa_txfifo_get_ovfq(dev, fifo_idx, &ovflwq);
	if (ovfq_mpdu_cnt <= 0)
		return;

	// Consume all PGO resp ring to release more DDBMs.
	(void)hwa_pktpgr_response(dev, hwa_pktpgr_pageout_rsp_ring,
		HWA_PKTPGR_PAGEOUT_CALLBACK);

	HWA_INFO(("%s: <%d> MPDU in HW shadow.\n", __FUNCTION__, ovfq_mpdu_cnt));

	// Get first pkt_mapid, for HDBM buffer index is equal to pkt_mapid
	pkt_mapid = hwa_pktpgr_hdbm_ptr2idx(pktpgr, PHYSADDR64LO(ovflwq.pktq_head));

	ASSERT(spktq_n_pkts(&pktpgr->tag_pull_q) == 0);

	/* req_loop should be equal to ovfq_mpdu_cnt if there is only 1 DDBM left */
	req_loop = ovfq_mpdu_cnt;

	while (ovfq_mpdu_cnt && req_loop) {
		ASSERT(pkt_mapid != HWA_PP_PKT_MAPID_INVALID);

		if (hwa_pktpgr_pagemgr_pull_req(dev, HWA_PP_PAGEMGR_PULL_KPFL_LINK,
			HWA_PP_CMD_TAGGED, pkt_mapid, ovfq_mpdu_cnt,
			swar, TRUE)) {
			HWA_PRINT("%s: no pull request !\n", __FUNCTION__);
			OSL_SYS_HALT();
		}

		// Process tag PULL resp, PUSH dirty else free to DDBM
		processed = hwa_pktpgr_map_pkts_process(dev,
			cb, ctx, &pkt_mapid);

		req_loop--;

		// Next PULL
		ASSERT(ovfq_mpdu_cnt >= processed);
		ovfq_mpdu_cnt -= processed;

		HWA_INFO(("Processed <%d>  ofqmpdu cnt %d HW shadow packets on fifo_idx<%d>\n",
			processed, ovfq_mpdu_cnt, fifo_idx));
	}

	/* Make sure no more PMP request is pending */
	if (spktq_n_pkts(&pktpgr->tag_pull_q) || (ovfq_mpdu_cnt != 0)) {
		HWA_ERROR(("%s :failure: mpdu pending %d tag pullq len %d loop cnt %d",
			__FUNCTION__, ovfq_mpdu_cnt,
			spktq_n_pkts(&pktpgr->tag_pull_q), req_loop));
		wlc_spp_dump(dev->wlc, NULL);
		HWA_ASSERT(0);
	}
}

static void
hwa_pktpgr_pageout_req_ring_map_pkts(hwa_dev_t *dev, void *cb, void *ctx)
{
	uint16 depth;
	int i, wr_idx, rd_idx;
	hwa_ring_t *req_ring;
	hwa_pp_cmd_t *req_cmd;
	hwa_pp_lbuf_t *txlbuf;
	hwa_pp_pageout_req_pktlist_t *pktlist;
	hwa_pp_pageout_req_pktlocal_t *pktlocal;
	map_pkts_cb_fn map_pkts_cb = (map_pkts_cb_fn)cb;

	HWA_FTRACE(HWApp);
	HWA_ASSERT(dev != (struct hwa_dev *)NULL);

	// Setup locals
	req_ring = &dev->pktpgr.pageout_req_ring;

	// Is empty ? hwa_ring_is_cons_all will sync HW read.
	if (hwa_ring_is_cons_all(req_ring))
		return;

	wr_idx = HWA_RING_STATE(req_ring)->write;
	rd_idx = HWA_RING_STATE(req_ring)->read;
	depth = req_ring->depth;

	HWA_INFO(("Walk \"PO>\" ring for packet mapping. R:W[%d:%d]\n", rd_idx, wr_idx));

	while (rd_idx != wr_idx) {
		// Fetch req cmd
		req_cmd = HWA_RING_ELEM(hwa_pp_cmd_t, req_ring, rd_idx);
		pktlist = &req_cmd->pageout_req_pktlist;
		pktlocal = &req_cmd->pageout_req_pktlocal;
		// HWA_PP_PAGEOUT_PKTLOCAL ??
		if ((pktlist->invalid == HWA_PP_CMD_INVALID) ||
			(pktlist->trans != HWA_PP_PAGEOUT_PKTLIST_NR &&
			pktlist->trans != HWA_PP_PAGEOUT_PKTLIST_WR &&
			pktlist->trans != HWA_PP_PAGEOUT_PKTLOCAL)) {
			goto next;
		}

		if (pktlist->trans == HWA_PP_PAGEOUT_PKTLIST_NR ||
			pktlist->trans == HWA_PP_PAGEOUT_PKTLIST_WR) {
			// Sanity check
			HWA_ASSERT(pktlist->pkt_count);
			HWA_ASSERT(pktlist->mpdu_count);
			HWA_ASSERT(PKTLINK(pktlist->pktlist_tail) == NULL);
			HWA_ASSERT(pktlist->pktlist_head != NULL);

			// Walk through list.
			txlbuf = (hwa_pp_lbuf_t *)pktlist->pktlist_head;

			HWA_INFO(("%s: Found one pktlist<0x%p> pkt_mapid<%d> count<%d>\n",
				__FUNCTION__, txlbuf, PKTMAPID(txlbuf), pktlist->mpdu_count));
			for (i = 0; i < pktlist->mpdu_count; i++) {
				HWA_TRACE(("  mapped txlbuf<0x%p> pkt_mapid<%d>\n",
					txlbuf, PKTMAPID(txlbuf)));
				// Do map cb
				(void)map_pkts_cb(ctx, (void*)txlbuf);
				// Next one
				txlbuf = (hwa_pp_lbuf_t *)PKTLINK(txlbuf);
			}
		} else {
			// Sanity check
			HWA_ASSERT(pktlocal->pkt_local != 0U);
			// Walk through list.
			txlbuf = (hwa_pp_lbuf_t *)pktlocal->pkt_local;
			HWA_TRACE(("  mapped local txlbuf<0x%p> pkt_mapid<%d>\n",
				txlbuf, PKTMAPID(txlbuf)));
			(void)map_pkts_cb(ctx, (void*)txlbuf);
		}
next:
		// Next.
		rd_idx = (rd_idx + 1) % depth;
	}
}

static void
hwa_pktpgr_pagein_rsp_ring_map_pkts(hwa_dev_t *dev, void *cb, void *ctx)
{
	uint16 depth;
	int i, wr_idx, rd_idx;
	hwa_ring_t *rsp_ring;
	hwa_pp_cmd_t *rsp_cmd;
	hwa_pp_lbuf_t *txlbuf;
	hwa_pp_pagein_rsp_txstatus_t *txstatus;
	map_pkts_cb_fn map_pkts_cb = (map_pkts_cb_fn)cb;

	HWA_FTRACE(HWApp);
	HWA_ASSERT(dev != (struct hwa_dev *)NULL);

	// Setup locals
#ifdef HWA_PKTPGR_DISPATCH_MODE
	rsp_ring = &dev->pktpgr.pagetxs_rsp_ring;
#else
	rsp_ring = &dev->pktpgr.pagein_rsp_ring;
#endif

	// Is empty?
	hwa_ring_cons_get(rsp_ring); // Update H2S ring WR
	if (hwa_ring_is_empty(rsp_ring))
		return;

	wr_idx = HWA_RING_STATE(rsp_ring)->write;
	rd_idx = HWA_RING_STATE(rsp_ring)->read;
	depth = rsp_ring->depth;

	HWA_INFO(("Walk \"PI<\" ring for packet mapping\n"));

	while (rd_idx != wr_idx) {
		// Fetch rsp cmd
		rsp_cmd = HWA_RING_ELEM(hwa_pp_cmd_t, rsp_ring, rd_idx);
		txstatus = &rsp_cmd->pagein_rsp_txstatus;
		if (txstatus->invalid == HWA_PP_CMD_INVALID ||
			txstatus->trans != HWA_PP_PAGEIN_TXSTATUS) {
			HWA_TRACE(("%s: goto next trans<%d>\n", __FUNCTION__, txstatus->trans));
			goto next;
		}

#ifdef HWA_QT_TEST
		if (txstatus->swar != 0xBF) {
			HWA_PRINT(" --> ERR: %s(%d): swar 0x%x\n", __FUNCTION__,
				__LINE__, txstatus->swar);
		}
#endif

		if (txstatus->pkt_count == 0 || txstatus->mpdu_count == 0) {
			HWA_INFO(("%s: pkt_count<%d> mpdu_count<%d>\n", __FUNCTION__,
				txstatus->pkt_count, txstatus->mpdu_count));
			goto next;
		}

		// Sanity check
		HWA_ASSERT(PKTLINK(txstatus->pktlist_tail) == NULL);
		HWA_ASSERT(txstatus->pktlist_head != NULL);

		// Walk through list.
		txlbuf = (hwa_pp_lbuf_t *)txstatus->pktlist_head;

		HWA_INFO(("  Found one pktlist<0x%p> pkt_mapid<%d> count<%d>\n",
			txlbuf, PKTMAPID(txlbuf), txstatus->mpdu_count));
		for (i = 0; i < txstatus->mpdu_count; i++) {
			HWA_TRACE(("    mapped txlbuf<0x%p> pkt_mapid<%d>\n",
				txlbuf, PKTMAPID(txlbuf)));
			if (PKTISMGMTTXPKT(dev->osh, txlbuf) &&
				PKTENG_IS_TAGGED(WLPKTTAG(txlbuf))) {
				(void)map_pkts_cb(ctx, (void*)PKTLOCAL(dev->osh, txlbuf));
			} else {
				(void)map_pkts_cb(ctx, (void*)txlbuf);
			}
			txlbuf = (hwa_pp_lbuf_t *)PKTLINK(txlbuf);
		}
next:
		// Next.
		rd_idx = (rd_idx + 1) % depth;
	}
}

void
hwa_pktpgr_ring_map_pkts(struct hwa_dev *dev, void *cb, void *ctx)
{
	// Audit pre-conditions
	HWA_AUDIT_DEV(dev);

	// 1. PageInRsp map
	hwa_pktpgr_pagein_rsp_ring_map_pkts(dev, cb, ctx);

	// 2. PageOutReq map
	hwa_pktpgr_pageout_req_ring_map_pkts(dev, cb, ctx);
}

void
hwa_pktpgr_rxfill_d11b_recycle_wait_to_finish(hwa_dev_t *dev)
{
	hwa_rx_regs_t *rx_regs;
	uint32 core;

	if (!HWA_D11B_RECYCLE_HW_RPH()) {
		return;
	}

	// Change reserve_count to old value after
	// HWA1b use rph from free_rph ring to refill rx descriptor.
	FOREACH_ACTIVE_HWA_RX_CORE(dev, core) {
#ifdef HWA_MLO_BUILD
		// AAP only use core 0
		if ((dev->mlo_role == MLC_ROLE_AAP) && (core > 0)) {
			break;
		}
#endif /* HWA_MLO_BUILD */

		// Wait 80 us to let HWA1b to do rx fifo refilling.
		OSL_DELAY(80);
		// Descriptors threshold for FIFO refilling is half of rx fifo depth.
		// Check avail count of free_rph ring to make sure HWA1b finish refilling.
		if (!hwa_pktpgr_req_ring_wait_for_avail(dev, hwa_pktpgr_freerph_req_ring,
			(dev->rxfill.fifo_depth[0][0] / 2), TRUE)) {
			HWA_ASSERT(0);
		}

		// Single RxPost serving both cores, presently.
		// HWA_RPH_RESERVE_COUNT can be 0 in PKTPGR mode.
		rx_regs = dev->rx_regs[core];
		HWA_WR_REG_ADDR(HWA1b, &rx_regs->rph_reserve_cfg,
			HWA_RPH_RESERVE_COUNT(dev->corerev));
	}
}

/**
 * +--------------------------------------------------------------------------+
 *  HWAPP D2H Txstatus HPKTQ Push/Pull  Function
 * +--------------------------------------------------------------------------+
 */

#ifdef HWA_PKTPGR_PCIEDEV_D2H_TXS_USE_PSPL
// Push pkts to the HDBM due to low DDBM resource
void
hwa_pktpgr_pciedev_d2h_txs_push_to_host(struct hwa_dev *dev,
	struct spktq *pkt_list, hwa_pp_pqc_t *pqc)
{
	hwa_pktpgr_push_pkts_to_host(dev, HWA_PP_PCIEDEV_D2H_TXS_PQCID, pkt_list, pqc);
}

// Pull pkts from HDBM for later page out process
bool
hwa_pktpgr_pciedev_d2h_txs_pull_from_host(struct hwa_dev *dev,
	struct spktq *pkt_list, hwa_pp_pqc_t *pqc)
{
	return hwa_pktpgr_pull_pkts_from_host(dev, HWA_PP_PCIEDEV_D2H_TXS_PQCID, pkt_list,
		pqc, FALSE);
}

void
hwa_pktpgr_pciedev_d2h_txs_pktflag_reset(struct hwa_dev *dev, void* pkt)
{
	if (PKTISTXSFRAG(dev->osh, pkt)) {
		PKTCLRTXFRAG(dev->osh, pkt);
		PKTSETTXPFRAG(dev->osh, pkt);
		// D2H txs packet should not have next pointer.
		ASSERT(PKTNEXT(dev->osh, pkt) == NULL);
		/* DBMs allocated through txstatus pagein will be queued to
		 * D2H txs queue when TXCPL ring full. And then push to HDBM.
		 * Adjust the packet accounting to reflect the same.
		 * Move active count from TXS source to TXP source.
		 */
		wlc_spp_sched_ctr_decr(dev->wlc, SPP_SCHED_SRC_TXS,
			SPP_CTR_ACTIVE,  1);
		wlc_spp_sched_ctr_incr(dev->wlc, SPP_SCHED_SRC_TXP_LOCAL,
			SPP_CTR_ACTIVE,  1);
	}
}
#endif /* HWA_PKTPGR_PCIEDEV_D2H_TXS_USE_PSPL */

#ifdef HWA_PKTPGR_RXCPLE_CWI_USE_PSPL
// Push rch_host_pktid to the HDBM due to RXCPL ring is out of resource.
void
hwa_pktpgr_rxcple_wi_push_to_host(hwa_dev_t *dev,
	struct spktq *pkt_list, hwa_pp_pqc_t *pqc)
{
	hwa_pktpgr_push_pkts_to_host(dev, HWA_PP_RXCPL_RCH_PQCID, pkt_list, pqc);
}

// Pull rch_host_pktid from HDBM for later adding WI to RXCPL ring
bool
hwa_pktpgr_rxcple_wi_pull_from_host(hwa_dev_t *dev,
	struct spktq *pkt_list, hwa_pp_pqc_t *pqc)
{
	return hwa_pktpgr_pull_pkts_from_host(dev, HWA_PP_RXCPL_RCH_PQCID, pkt_list,
		pqc, TRUE);
}

// Free pulled pkts to release DDBM resource
void
hwa_pktpgr_rxcple_wi_free_pulled_pkts(hwa_dev_t *dev,
	struct spktq *pkt_list,	hwa_pp_pqc_t *pqc)
{
	hwa_pktpgr_free_pulled_pkts(dev, HWA_PP_RXCPL_RCH_PQCID, pkt_list, pqc);
}
#endif /* HWA_PKTPGR_RXCPLE_CWI_USE_PSPL */

#if defined(UTXD_POOL) || defined(TAB_POOL)
static void
hwa_pktpgr_pktpool_empty_cb(pktpool_t *pool, void *arg)
{
	hwa_dev_t *dev = (hwa_dev_t *)arg;

	hwa_pktpgr_pageout_wait_to_finish(dev);
}
#endif /* UTXD_POOL || TAB_POOL */
