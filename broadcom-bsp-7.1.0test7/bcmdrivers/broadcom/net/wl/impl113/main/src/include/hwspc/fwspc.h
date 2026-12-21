/*
 * FWSPC (Firmware SPC) library routines for Crossbow TXPOST offload.
 *
 * FWSPC offloads HWSPC block 3a (TXPOST aggregation) from the SOUP worklet
 * into Crossbow firmware. This file contains the public interface exposed
 * to the rest of the WLAN driver.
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

#ifndef _FWSPC_H
#define _FWSPC_H

#include <typedefs.h>
#include <osl.h>
#include <hwspc_defs.h>
#include <hwspc_lib.h>

/* Forward declarations */
typedef struct fwspc_dev fwspc_dev_t;
typedef struct wlc_info wlc_info_t;
typedef struct wl_info wl_info_t;

#define FWSPC_RESP_BATCH	16

/*
 * Max PDUs (leader WKBs) the host will place in a single SPC_OUT cple request.
 *
 * The cple accumulator deliberately lets a sublist grow well past this: its
 * normal cap is (ring_depth/2)-1 SDUs - 511 on a 1024-deep completion ring -
 * which at max_sdu_num=8 is already >=64 PDUs, and once the free-sublist pool
 * is exhausted hwspc_cple_pkt_add() falls back to the current active_sublist
 * and appends with no cap on pdu_count or sdu_count at all. The sender is
 * therefore the only place a hard bound can be enforced;
 * hwspc_cple_fwspc_request() chunks anything larger through its existing
 * partial-send path, so the host can never emit a pdu_count above this
 * regardless of how large a sublist has grown.
 *
 * Value matches RDP_DRV_DHD_FWSPC_MAX_CHAIN in
 * rdp/drivers/rdp_drv/rdp_drv_fwspc.c - the chain length fwspc_debug_mode's
 * OUT_REQ validator is willing to walk. Runner's own firmware has no such
 * limit (fwspc_out_process_request() just loops over pdu_count), so this is
 * about keeping debug mode usable, not a hardware constraint.
 */
#define FWSPC_MAX_PDU_PER_REQ	64

/*
 * fwspc_dev_t::fw_caps  per-block capability bitmap returned by the NPO layer
 * from wl_npo_fwspc_radio_register(). Advertises which HWSPC D3 blocks the
 * offload backend is actually able to take over on this build/chip;
 * fwspc_link_ipc() flips the matching wlc_pub_t enable bit for each one it
 * sees. A backend that implements only some blocks (or whose firmware support
 * for a block lands later) simply withholds that bit, and the block keeps
 * running on HWSPC/SOUP with no WL-driver change needed to stage it.
 */
#define FWSPC_FW_CAP_TXPOST	0x00000001	/* blk 3a: TxPost  */
#define FWSPC_FW_CAP_TXCPLE	0x00000002	/* blk 4b: TxCple  */
#define FWSPC_FW_CAP_RXCPLE	0x00000004	/* blk 2b: RxCple  */

/*
 * fwspc_txpost_rqst_t  WLAN-side TXPOST SPC_IN request descriptor.
 *
 * Mirrors hwspc_in_rqst_d3_txpost_t (the fields blk3a needs), flattened so
 * the WLAN driver can build a self-contained request without referencing the
 * crossbow helper types. The NPO layer (wl_npo_fwspc_txpost_request) maps this
 * 1:1 onto crossbow_fwspc_txpost_request_t and fills radio_idx + trans_id.
 */
typedef struct fwspc_txpost_rqst {
	uint16	pdu_bound;		/* max LDR-WKBs to construct */
	uint16	sdu_threshold;		/* max TxPost WIs (SDUs) to consume */
	uint16	assist_enables;		/* hwspc_assist_enables_t */
	uint16	max_pdu_length;		/* max octets aggregated into a PDU */
	uint8	max_sdu_num;		/* max SDUs (frags) packed in a PDU */
	uint8	ifid;			/* TxPost WI::ifid */
	uint16	sched_flags;		/* sqs_client / SW WAR (trans_arg16) */
	uint16	flow_id;		/* SCB flow_id */
	uint16	fifo_id;		/* TxPost flowring ID */
	uint16	fifo_wi_index;		/* WI read index into the flowring */
	uint16	fifo_depth;		/* flowring depth (WI count) */
	dma_addr64_t fifo_base_paddr64;	/* PhyAddr of the TxPost flowring */
} fwspc_txpost_rqst_t;

/*
 * fwspc_txpost_resp_t  WLAN-side TXPOST SPC_IN response descriptor.
 *
 * Mirrors hwspc_in_resp_d3_txpost_t. The NPO layer maps the crossbow response
 * onto this so the WLAN driver stays decoupled from the crossbow helper types.
 */
typedef struct fwspc_txpost_resp {
	uint8	trans_id;		/* echoes request trans_id */
	uint8	eot;			/* end-of-transaction */
	uint8	ifid;			/* TxPost WI::ifid */
	uint16	pdu_count;		/* number of LDR-WKBs */
	uint16	sdu_count;		/* number of frags */
	uint16	octet_count;		/* total octets in PktLIST */
	uint64	pktlist_head_paddr64;	/* host-domain VA of PktLIST head LDR-WKB */
	uint64	pktlist_tail_paddr64;	/* host-domain VA of PktLIST tail LDR-WKB */
} fwspc_txpost_resp_t;

/*
 * fwspc_txpost_trans_ctx_t  per-transaction request context.
 *
 * The SPC_IN response (fwspc_txpost_resp_t) only echoes trans_id + counts +
 * pktlist addresses; it does NOT carry the flowring/flow identifiers that
 * hwspc_txpost_sendup() needs (ringid==fifo_id, flow_id, sqs_client). Those
 * live only in the request, so we cache them per trans_id at request time and
 * recover them when the matching response is drained.
 *
 * trans_id is a uint8 allocated by the NPO layer (1..255, wraps), so a 256-
 * entry direct-mapped table indexed by trans_id is sufficient and lock-free
 * for the single-threaded request/drain worklet model.
 */
#define FWSPC_TRANS_CTX_MAX	256	/* trans_id is uint8 */

typedef struct fwspc_txpost_trans_ctx {
	bool	valid;
	uint16	fifo_id;		/* TxPost flowring ID (== ringid) */
	uint16	flow_id;		/* SCB flow_id */
	uint16	trans_arg16;		/* sqs_client / SW WAR */
	uint16	assist_enables;		/* hwspc_assist_enables_t from request */
	uint16	max_pdu_length;
	uint8	max_sdu_num;
	uint8	ifid;
} fwspc_txpost_trans_ctx_t;

/*
 * fwspc_dev_t  per-radio FWSPC TXPOST state.
 *
 * Allocated in fwspc_attach(), freed in fwspc_detach().
 * Stored in wlc->fwspc_dev when WL_FWSPC is defined.
 */
struct fwspc_dev {
	bool			inited;
	uint			radio_idx;
	wlc_info_t		*wlc;
	wl_info_t		*wl;
	osl_t			*osh;

	/* TXPOST shadow FRC table  mirrored to FW via bcmFun API. */
	hwspc_txpost_frc_t	*frc_table;	/* HWSPC_TXPOST_FLOWRINGS_MAX entries */

	/* Per-transaction request context, indexed by trans_id. Populated at
	 * request time, consumed when the response is drained.
	 */
	fwspc_txpost_trans_ctx_t trans_ctx[FWSPC_TRANS_CTX_MAX];

	/* Negotiated FW capability. */
	uint32			fw_caps;

	/* Counters */
	uint32			tx_post_rqst;
	uint32			tx_post_resp;
	uint32			tx_post_wkb_count;
	uint32			tx_post_resp_no_ctx;	/* drained resp w/o cached ctx */
	uint32			tx_post_resp_null_pkt;	/* drained resp w/ NULL head/tail */
	uint32			tx_post_sendup;		/* responses fed to hwspc_txpost_in_rsp */
	uint32			tx_post_eot;		/* responses with EOT set */
	uint32			tx_post_drain;
	uint32			tx_post_pending;	/* live count of valid trans_ctx */
	uint32			tx_post_pending_hwm;	/* high-water mark since last clear */

	/* fwspc_txpost_drain_and_recycle (wlc_down) counters */
	uint32			down_drain_calls;	/* invocations */
	uint32			down_drain_outstanding;	/* cumulative pending at entry */
	uint32			down_drain_timeout;	/* bailed out on timeout */
	uint32			down_drain_last_waited;	/* us waited in last call */

	/* TXCPLE counters */
	uint32			tx_cple_pkt;		/* packets added to accumulator */
	uint32			tx_cple_rqst;		/* SPC_OUT TXCPLE requests sent */
	uint32			tx_cple_resched;	/* commits that asked to retry */
	uint32			tx_cple_fail;		/* request-ring-full / NPO failures */

	/* RXCPLE counters (mirror of the TXCPLE set) */
	uint32			rx_cple_pkt;		/* packets added to accumulator */
	uint32			rx_cple_rqst;		/* SPC_OUT RXCPLE requests sent */
	uint32			rx_cple_resched;	/* commits that asked to retry */
	uint32			rx_cple_fail;		/* request-ring-full / NPO failures */
};

/* Lifecycle */
bool BCMATTACHFN(fwspc_supported)(wlc_info_t *wlc);
fwspc_dev_t *BCMATTACHFN(fwspc_attach)(wlc_info_t *wlc, wl_info_t *wl,
	osl_t *osh);
void BCMATTACHFN(fwspc_detach)(fwspc_dev_t *dev);

/* IPC link/delink */
int fwspc_link_ipc(fwspc_dev_t *dev);
void fwspc_delink_ipc(fwspc_dev_t *dev);

/* TXPOST request path */
int fwspc_txpost_schedcmd_request(fwspc_dev_t *dev, uint flowring_id,
	uint16 rd_idx, uint16 transfer_count, uint8 sched_flags);

/* TXPOST FRC table config (mirrors hwspc_txpost_frc_table_config). Called from
 * the flowring create/delete and AMSDU update sites when FWSPC owns TXPOST.
 */
int fwspc_txpost_frc_table_config(fwspc_dev_t *dev, uint16 scb_flowid, uint8 tid,
	uint16 ring_id, uint8 ifid, uint16 ring_size, dma_addr64_t *paddr64);
void fwspc_txpost_frc_table_config_update(fwspc_dev_t *dev, uint16 scb_flowid,
	uint8 tid, uint16 ring_id);

/* TXPOST response drain (called from npo_cpuq_worklet_fn) */
void fwspc_spc_response_drain(fwspc_dev_t *dev);

/* Drain all outstanding TXPOST requests from the NP and tx-complete
 * them immediately (FWSPC twin of hwspc_txpost_flowid_spc_cleanup).
 */
void fwspc_txpost_drain_and_recycle(fwspc_dev_t *dev);

/* TXCPLE recycle path (HWSPC block 4b offloaded to Crossbow).
 * flush sublists to Crossbow as SPC_OUT requests and returns TRUE if it should
 * be rescheduled (request-ring-full backpressure). Mirror of hwspc_txcple_commit
 */
bool fwspc_txcple_commit(fwspc_dev_t *dev);

/* RXCPLE completion path (HWSPC block 2b offloaded).
 * fwspc_rxcple_commit pops accumulated sublists and forwards them as
 * SPC_OUT RXCPLE requests, returning TRUE if it should be rescheduled
 * (request-ring-full backpressure).
 */
bool fwspc_rxcple_commit(fwspc_dev_t *dev);

/* Debug / dump (fwspc_dbg.c) */
void fwspc_dump_register(fwspc_dev_t *dev);

/*
 * fwspc_dbg_stats_t  "wl dump fwspc" NPO + Runner-side counters.
 *
 * WL-driver-native mirror of rdpa_fwspc_stat_t (same pattern as
 * fwspc_txpost_rqst_t mirroring hwspc_in_rqst_d3_txpost_t) so wl_npo_ipc.h's
 * public API stays free of RDPA type dependencies - only wl_npo_ipc.c's
 * implementation of wl_npo_fwspc_dbg_stats_get() needs to know about
 * rdpa_fwspc_stat_t. All fields read 0 when the backend is Crossbow, or when
 * Runner is not (yet, or no longer) active for this radio.
 */
typedef struct fwspc_dbg_stats {
	/* npo layer: Runner response ISR/worklet dispatch counts. Raw lifetime
	 * counters - not gated on "is Runner active right now", so they keep
	 * their totals across a radio unregister/re-register (e.g. an MLO
	 * bounce). isr_count is incremented by the ISR itself and cannot be
	 * less than worklet_count, since every ISR unconditionally schedules
	 * the worklet.
	 */
	uint32	isr_count;
	uint32	worklet_count;

	/* Runner-side fwspc_stat (rdpa_fwspc_stat_t mirror) - SRAM counters
	 * Runner increments directly while processing SPC_IN/SPC_OUT, read back
	 * independently of anything the host itself observed. Comparing these
	 * against the host-side spc_in_rqst/spc_in_resp counters in "wl dump
	 * fwspc" isolates which side of the request/response hand-off a
	 * discrepancy is on.
	 */
	uint32	in_pdu;
	uint32	in_sdu;
	uint32	in_octet;
	uint32	out_pdu;
	uint32	out_sdu;
	uint32	in_ring_full;
	uint32	out_ring_full;
	uint32	in_blocked;
	uint32	out_blocked;
	uint32	err_cnf_full;
	uint32	frag_ovfl;
	uint32	err_link_null;
	uint32	next_nonzero;
} fwspc_dbg_stats_t;

/*
 * ---------------------------------------------------------------------------
 * FWSPC-DBG: runtime debug instrumentation (WLAN module side).
 *
 * Controlled by the "fwspc_dbg" iovar (int bitmask), defined in fwspc_d3.c
 * and shared with wl_npo_ipc.c via this extern; get/set handled in
 * hwspc_d11.c's hwspc_doiovar(), same convention as the physical-HWSPC
 * "hwspc_dbg" iovar. Live-settable at runtime, independently of the
 * archer/crossbow module's own fwspc_dbg knob:
 *
 *   wl fwspc_dbg 0x17
 *
 * (omit the value to read the current mask: "wl fwspc_dbg")
 *
 * Bit layout: one bit per datapath x direction, so each can be isolated
 * independently (e.g. TxPost response traffic without TxCple noise).
 *   0x01  FWSPC_DBG_TXPOST_REQ    SQS/V2R -> schedcmd -> NPO request submit
 *   0x02  FWSPC_DBG_TXPOST_RESP   drain loop + NPO response_get
 *   0x04  FWSPC_DBG_TXCPL_REQ     txcple pkt_add/commit + NPO cple_request (tx)
 *   0x08  FWSPC_DBG_TXCPL_RESP    reserved: TXCPLE is need_resp=NOT_REQD today
 *   0x10  FWSPC_DBG_RXCPL_REQ     rxcple pkt_add/commit + NPO cple_request (rx)
 *   0x20  FWSPC_DBG_RXCPL_RESP    reserved: RXCPLE is need_resp=NOT_REQD today
 *   0x40  FWSPC_DBG_INTR          reserved for future ISR/worklet-dispatch tracing
 *   0x80  FWSPC_DBG_TXPOST_ERR    TXPOST unexpected/error conditions
 *
 * 0x17 (TXPOST_REQ|TXPOST_RESP|TXCPL_REQ|RXCPL_REQ) is "everything live" today.
 *
 * All prints carry the literal "FWSPC-DBG" marker for easy grep.
 * ---------------------------------------------------------------------------
 */
#define FWSPC_DBG_TXPOST_REQ	0x01
#define FWSPC_DBG_TXPOST_RESP	0x02
#define FWSPC_DBG_TXCPL_REQ	0x04
#define FWSPC_DBG_TXCPL_RESP	0x08
#define FWSPC_DBG_RXCPL_REQ	0x10
#define FWSPC_DBG_RXCPL_RESP	0x20
#define FWSPC_DBG_INTR		0x40
#define FWSPC_DBG_TXPOST_ERR	0x80

extern int fwspc_dbg;

#define FWSPC_DBG_ON(_bit)	((fwspc_dbg) & (_bit))

#define FWSPC_DBG_PR(_bit, fmt, ...) \
	do { \
		if (FWSPC_DBG_ON(_bit)) \
			printf("FWSPC-DBG [%s:%d] " fmt "\n", \
				__FUNCTION__, __LINE__, ##__VA_ARGS__); \
	} while (0)

#endif /* _FWSPC_H */
