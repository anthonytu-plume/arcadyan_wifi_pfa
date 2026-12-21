/*
 * FWSPC (Firmware SPC) TXPOST offload  D3/BUS-facing implementation.
 *
 * Offloads HWSPC block 3a (TXPOST aggregation) into Crossbow firmware
 * instead of the SOUP software worklet. Only the D3-facing (host/bus)
 * side is handled here; D11-facing blocks remain on HWSPC/SOUP.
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

#include <typedefs.h>
#include <osl.h>
#include <bcmutils.h>
#include <bcmendian.h>
#include <bcmmsgbuf.h>
#include <fwspc.h>
#include <wlc.h>
#include <wlc_hw_priv.h>
#include <wlc_amsdu.h>
#include <wl_linux.h>
/* The FWSPC NPO abstraction. Only depends on WL_FWSPC; it does NOT pull in
 * npo_ipc_helper.h / the Archer/Crossbow kernel headers (those are an
 * implementation detail confined to wl_npo_ipc.c).
 */
#include <wl_npo_ipc.h>
#if defined(HWSPC_SOUP_BUILD)
#include <hwspc_soup.h>
#endif

/*
 * FWSPC-DBG runtime debug bitmask (WLAN module side). Declared extern in
 * fwspc.h and shared with wl_npo_ipc.c. See fwspc.h for the bit layout and
 * the "fwspc_dbg" iovar (hwspc_d11.c) used to toggle it. Default 0 (off);
 * zero overhead unless turned on.
 *
 * Controlled via iovar rather than a module_param (unlike an insmod-time-only
 * msglevel-style knob, this needs to be live-toggleable without reloading
 * wl.ko - reloading would tear down the radio link this knob exists to
 * debug) - same convention as the physical-HWSPC "hwspc_dbg" iovar.
 */
int fwspc_dbg = 0x0;

/*
 * =============================================================================
 * Section: fwspc_attach / fwspc_detach
 * =============================================================================
 */
bool // Check for FWSPC dependencies to enable the Feature
BCMATTACHFN(fwspc_supported)(wlc_info_t *wlc)
{
	/* Enable FWSPC only if virt-HWSPC is not set for D3 blocks */
	if (WL_MSGBUF_ENAB(wlc->wl) && HWSPC_ENAB(wlc->pub) &&
		((wlc->hw->hwspc_config.virt_blk_cfg & HWSPC_BLOCK_ID_D3_MASK) == 0)) {
		ASSERT(HWSPC_CORE_STATE_IS_ACTIVE(wlc->hw->hwspc_config.core_state));
		return TRUE;
	}

	return FALSE;
}

fwspc_dev_t *
BCMATTACHFN(fwspc_attach)(wlc_info_t *wlc, wl_info_t *wl, osl_t *osh)
{
	fwspc_dev_t *dev;

	dev = (fwspc_dev_t *)MALLOCZ(osh, sizeof(*dev));
	if (dev == NULL) {
		WL_ERROR(("wl%d: %s: MALLOCZ failed, size %zu\n",
			wlc->pub->unit, __FUNCTION__, sizeof(*dev)));
		return NULL;
	}

	dev->wlc       = wlc;
	dev->wl        = wl;
	dev->osh       = osh;
	dev->radio_idx = wlc->pub->unit;
	dev->inited    = FALSE;

	dev->frc_table = (hwspc_txpost_frc_t *)MALLOCZ(osh,
		HWSPC_TXPOST_FLOWRINGS_MAX * sizeof(hwspc_txpost_frc_t));
	if (dev->frc_table == NULL) {
		WL_ERROR(("wl%d: %s: frc_table MALLOCZ failed\n",
			wlc->pub->unit, __FUNCTION__));
		MFREE(osh, dev, sizeof(*dev));
		return NULL;
	}

	fwspc_dump_register(dev);

	WL_PRINT(("wl%d: FWSPC attached: dev %p radio_idx %d frc_table %p "
		"(%u flowrings)\n", wlc->pub->unit, dev, dev->radio_idx,
		dev->frc_table, (unsigned)HWSPC_TXPOST_FLOWRINGS_MAX));

	return dev;
}

void
BCMATTACHFN(fwspc_detach)(fwspc_dev_t *dev)
{
	if (dev == NULL)
		return;

	if (dev->frc_table != NULL) {
		MFREE(dev->osh, dev->frc_table,
			HWSPC_TXPOST_FLOWRINGS_MAX * sizeof(hwspc_txpost_frc_t));
		dev->frc_table = NULL;
	}

	WL_PRINT(("wl%d: FWSPC detached\n", dev->radio_idx));

	MFREE(dev->osh, dev, sizeof(*dev));
}

/*
 * =============================================================================
 * Section: fwspc_link_ipc
 *
 * Called after hwspc_link_ipc during the link phase (wl_link_ipc).
 * Registers the radio with the offload backend and takes over each D3 block
 * the backend advertised in fw_caps.
 *
 * Per-block claim, driven entirely by fw_caps (see NPO_FWSPC_ADVERTISED_CAPS
 * in wl_npo_ipc.c, which is the staging control):
 *   FWSPC_FW_CAP_TXPOST -> pub->_fwspc_txpost = TRUE, pub->_hwspc_txpost =
 *                          FALSE, SOUP blk3a model-plane bit cleared
 *   FWSPC_FW_CAP_TXCPLE -> pub->_fwspc_txcple = TRUE
 *   FWSPC_FW_CAP_RXCPLE -> pub->_fwspc_rxcple = TRUE
 * Any block whose bit is withheld keeps running on HWSPC/SOUP untouched, so
 * blocks can be staged in independently.
 *
 * On failure: FWSPC remains inactive; SOUP/HWSPC path stays as-is.
 * =============================================================================
 */

int
fwspc_link_ipc(fwspc_dev_t *dev)
{
	wlc_info_t *wlc = dev->wlc;
	wlc_pub_t *pub = wlc->pub;
	int rc;

	if (dev->inited) {
		return BCME_OK;
	}

	/* NPO layer returns BCME_UNSUPPORTED when the offload capability is
	 * absent, in which case FWSPC simply stays inactive.
	 */
	rc = wl_npo_fwspc_radio_register(dev->wl, &dev->fw_caps);
	if (rc != 0) {
		WL_ERROR(("wl%d: %s: radio_register failed rc=%d\n",
			pub->unit, __FUNCTION__, rc));
		return BCME_ERROR;
	}

	/* Claim each block only when the backend advertised it, so blocks can be
	 * staged in independently; a withheld block stays on HWSPC/SOUP.
	 */
	if (dev->fw_caps & FWSPC_FW_CAP_TXPOST) {
#if defined(HWSPC_SOUP_BUILD)
		/* Claiming TXPOST for FWSPC without also clearing the SOUP
		 * model's blk3a-enable bit would leave both planes feeding
		 * block 3a at once, not just risk a NULL deref below - so a
		 * missing hwspc_dev has to abort the whole claim, same as
		 * every other accumulator entry point in this file
		 * (hwspc_txcple_pkt_add() et al.) treats it.
		 */
		if (wlc->hwspc_dev == NULL) {
			WL_ERROR(("wl%d: %s: FWSPC_FW_CAP_TXPOST advertised but "
				"wlc->hwspc_dev is NULL - cannot clear the SOUP "
				"blk3a model plane, staying on HWSPC/SOUP for "
				"TXPOST\n", pub->unit, __FUNCTION__));
		} else {
			soup_t *soup = HWSPC_DEV_SOUP(wlc->hwspc_dev);

			pub->_fwspc_txpost = TRUE;
			pub->_hwspc_txpost = FALSE;

			/* Only 3a needs its SOUP model plane disabled: the
			 * page-in handler feeds it directly. Blocks 2b/4b are
			 * diverted at the accumulator instead
			 * (hwspc_rxcple_pkt_add / hwspc_rxcple_pktlist_flush /
			 * wl_flush_queues), so their SOUP planes simply stop
			 * receiving SPC_OUT requests.
			 */
			SOUP_MODEL_CLEAR_BLK_ENAB(soup, HWSPC_TXPOST_ID);
		}
#else /* ! HWSPC_SOUP_BUILD */
		pub->_fwspc_txpost = TRUE;
		pub->_hwspc_txpost = FALSE;
#endif /* ! HWSPC_SOUP_BUILD */
	}

#if defined(HWSPC_TXCPLE_BUILD)
	/* FWSPC also owns the TXCPLE (block 4b) recycle: finished TX WKBs are
	 * handed to the offload backend to recycle internally instead of HWSPC
	 * writing the D2H TXCMPL ring. The accumulator/packing is borrowed from
	 * hwspc_dev.
	 */
	if (dev->fw_caps & FWSPC_FW_CAP_TXCPLE) {
		pub->_fwspc_txcple = TRUE;
	}
#endif /* HWSPC_TXCPLE_BUILD */

#if defined(HWSPC_RXCPLE_BUILD)
	/* RXCPLE (block 2b): same opt-in treatment as 4b above. */
	if (dev->fw_caps & FWSPC_FW_CAP_RXCPLE) {
		pub->_fwspc_rxcple = TRUE;
	}
#endif /* HWSPC_RXCPLE_BUILD */

	dev->inited = TRUE;

	WL_PRINT(("wl%d: FWSPC linked (fw_caps 0x%x): "
		"blk3a TXPOST=%s blk4b TXCPLE=%s blk2b RXCPLE=%s\n",
		pub->unit, dev->fw_caps,
		pub->_fwspc_txpost ? "N/W Processor" : "HWSPC/SOUP",
		pub->_fwspc_txcple ? "N/W Processor" : "HWSPC/SOUP",
		pub->_fwspc_rxcple ? "N/W Processor" : "HWSPC/SOUP"));

	return BCME_OK;
}

/* Called after wlc_down() has drained FWSPC work, before NPO resources are released.
 * A MAC down/up or HWSPC reinit keeps the IPC registration alive: RX/TX reclaim
 * still needs the D3 completion backend during those operations.
 */
void
fwspc_delink_ipc(fwspc_dev_t *dev)
{
	wlc_pub_t *pub;
	int rc;

	if (dev == NULL || !dev->inited) {
		return;
	}

	rc = wl_npo_fwspc_radio_unregister(dev->wl);
	if (rc != BCME_OK) {
		WL_ERROR(("wl%d: %s: radio_unregister failed rc=%d\n",
			dev->radio_idx, __FUNCTION__, rc));
		return;
	}

	pub = dev->wlc->pub;
	pub->_fwspc_txpost = FALSE;
	pub->_fwspc_txcple = FALSE;
	pub->_fwspc_rxcple = FALSE;
	dev->inited = FALSE;
	dev->fw_caps = 0;

	WL_PRINT(("wl%d: FWSPC unlinked\n", dev->radio_idx));
}

/*
 * =============================================================================
 * Section: fwspc_txpost_schedcmd_request
 *
 * Called from sqs_v2r_request_fwspc() (SPP context, under WL_LOCK).
 * Forwards the TXPOST schedule command to the Crossbow FW via the NPO/bcmFun
 * hook chain.
 * =============================================================================
 */

int
fwspc_txpost_schedcmd_request(fwspc_dev_t *dev, uint flowring_id,
	uint16 rd_idx, uint16 transfer_count, uint8 sched_flags)
{
	hwspc_txpost_frc_t *frc;
	fwspc_txpost_rqst_t rqst;
	uint32 frc_id;
	uint8 trans_id;
	int rc;

	if (!dev || !dev->inited) {
		FWSPC_DBG_PR(FWSPC_DBG_TXPOST_ERR,
			"flowring_id %u: not ready (dev %p inited %d)",
			flowring_id, dev, dev ? dev->inited : -1);
		return BCME_NOTREADY;
	}

	/* Build a self-contained SPC_IN request from the shadow FRC table,
	 * mirroring hwspc_txpost_schedcmd_request().
	 */
	frc_id = HWSPC_TXPOST_FLOWRINGID_2_FRCID(flowring_id);
	frc = dev->frc_table + frc_id;

	memset(&rqst, 0, sizeof(rqst));
	rqst.sched_flags     = sched_flags;
	rqst.assist_enables  = HWSPC_ASSIST_EN_CPU_FORMAT;
	rqst.pdu_bound       = transfer_count;
	rqst.sdu_threshold   = transfer_count;
	rqst.max_pdu_length  = frc->max_pdu_length;
	rqst.max_sdu_num     = frc->max_sdu_num;
	rqst.ifid            = frc->ifid;
	rqst.flow_id         = frc->flow_id;
	rqst.fifo_id         = frc->fifo_id;
	rqst.fifo_wi_index   = rd_idx;
	frc->fifo_wi_index   = rd_idx;
	rqst.fifo_depth      = frc->fifo_depth;
	rqst.fifo_base_paddr64 = frc->fifo_base_paddr64;

	/* PDU should have minimum 1 MSDU */
	ASSERT(rqst.max_sdu_num && rqst.max_pdu_length);
	ASSERT(AMSDU_TX_ENAB(dev->wlc->pub) || (rqst.max_sdu_num == 1));

	rc = wl_npo_fwspc_txpost_request(dev->wl, &rqst, &trans_id);
	if (rc != BCME_OK) {
		FWSPC_DBG_PR(FWSPC_DBG_TXPOST_ERR,
			"wl%u: flowring_id %u: wl_npo_fwspc_txpost_request FAILED "
			"rc=%d", dev->radio_idx, flowring_id, rc);
		return rc;
	}

	/* Cache the per-transaction request context. The SPC_IN response does
	 * not carry the flowring/flow identifiers, so hwspc_txpost_sendup()
	 * needs them recovered here when the response is drained. Indexed by
	 * the NPO-allocated trans_id.
	 * TODO: Just cache the request instead.
	 */
	{
		fwspc_txpost_trans_ctx_t *ctx = &dev->trans_ctx[trans_id];

		/* trans_id cannot be reused before it's consumed */
		ASSERT(!ctx->valid);

		ctx->fifo_id        = rqst.fifo_id;
		ctx->flow_id        = rqst.flow_id;
		ctx->trans_arg16    = rqst.sched_flags;
		ctx->assist_enables = rqst.assist_enables;
		ctx->max_pdu_length = rqst.max_pdu_length;
		ctx->max_sdu_num    = rqst.max_sdu_num;
		ctx->ifid           = rqst.ifid;
		ctx->valid          = TRUE;

		dev->tx_post_pending++;
		if (dev->tx_post_pending > dev->tx_post_pending_hwm)
			dev->tx_post_pending_hwm = dev->tx_post_pending;
	}

	FWSPC_DBG_PR(FWSPC_DBG_TXPOST_REQ,
		"wl%u: TXPOST req trans_id %u flowid %u frc_id %u flow_id %u "
		"wi_idx %u xfer %u",
		dev->radio_idx, trans_id, flowring_id, frc_id, frc->flow_id,
		rd_idx, transfer_count);

	FWSPC_DBG_PR(FWSPC_DBG_TXPOST_REQ,
		"wl%u: TXPOST req trans_id %u fifo_depth %u max_pdu %u "
		"max_sdu %u ifid %u sched_flags 0x%x",
		dev->radio_idx, trans_id, frc->fifo_depth, frc->max_pdu_length,
		frc->max_sdu_num, frc->ifid, sched_flags);

	dev->tx_post_rqst++;
	return (int)trans_id;
}

/*
 * =============================================================================
 * Section: FRC table config (T9)
 *
 * Mirrors hwspc_txpost_frc_table_config(). Maintains the FWSPC shadow FRC
 * table (used by fwspc_txpost_schedcmd_request to build self-contained SPC_IN
 * requests) and mirrors each entry to Crossbow via the NPO/bcmFun hook chain.
 * =============================================================================
 */

int
fwspc_txpost_frc_table_config(fwspc_dev_t *dev, uint16 scb_flowid, uint8 tid,
	uint16 ring_id, uint8 ifid, uint16 ring_size, dma_addr64_t *paddr64)
{
	uint32 frc_id;
	hwspc_txpost_frc_t *frc;
	uint16 max_pdu_length;
	uint8 max_sdu_num;

	if (dev == NULL)
		return BCME_ERROR;

	frc_id = HWSPC_TXPOST_FLOWRINGID_2_FRCID(ring_id);
	frc = dev->frc_table + frc_id;

	frc->ifid = ifid;
	frc->fifo_id = ring_id;
	frc->fifo_depth = ring_size;
	frc->fifo_base_paddr64.loaddr = paddr64->loaddr;
	frc->fifo_base_paddr64.hiaddr = paddr64->hiaddr;
	frc->flow_id = scb_flowid;

	if (scb_flowid == HWSPC_TXPOST_FLOWID_INVALID) {
		max_sdu_num = 1;
		max_pdu_length = AMSDU_ETHER_MAX_LEN;
	} else {
		wlc_amsdu_scb_flowid_agg_params(dev->wlc, scb_flowid, tid,
			&max_sdu_num, &max_pdu_length);
	}

	ASSERT(max_sdu_num && max_pdu_length);

	frc->max_sdu_num = max_sdu_num;
	frc->max_pdu_length = max_pdu_length;

	return ring_id;
}

void
fwspc_txpost_frc_table_config_update(fwspc_dev_t *dev, uint16 scb_flowid,
	uint8 tid, uint16 ring_id)
{
	uint32 frc_id;
	hwspc_txpost_frc_t *frc;
	uint16 max_pdu_length;
	uint8 max_sdu_num;

	if (dev == NULL) {
		return;
	}

	frc_id = HWSPC_TXPOST_FLOWRINGID_2_FRCID(ring_id);
	frc = dev->frc_table + frc_id;

	ASSERT(frc->flow_id == scb_flowid);
	wlc_amsdu_scb_flowid_agg_params(dev->wlc, scb_flowid, tid,
		&max_sdu_num, &max_pdu_length);

	ASSERT(max_sdu_num && max_pdu_length);

	frc->max_sdu_num = max_sdu_num;
	frc->max_pdu_length = max_pdu_length;
}

/*
 * =============================================================================
 * Section: fwspc_spc_response_drain[_ex]
 *
 * Called from npo_cpuq_worklet_fn() (worklet context, under WL_LOCK).
 * Polls for completed TXPOST responses from Crossbow and feeds them into
 * hwspc_txpost_in_rsp() for pktlist accumulation and sendup.
 * The common function can also be called during wl_down to drain the response
 * queue and immediately recycle.
 * =============================================================================
 */
static int
fwspc_spc_response_drain_ex(fwspc_dev_t *dev, bool recycle)
{
	fwspc_txpost_resp_t batch[FWSPC_RESP_BATCH];
	int n, i;
	int total = 0;

	if (!dev || !dev->inited) {
		return 0;
	}

	dev->tx_post_drain++;

	while ((n = wl_npo_fwspc_txpost_response_get(dev->wl, batch,
			FWSPC_RESP_BATCH)) > 0) {

		total += n;

		FWSPC_DBG_PR(FWSPC_DBG_TXPOST_RESP,
			"wl%u: drained %d response(s)", dev->radio_idx, n);

		for (i = 0; i < n; i++) {
			hwspc_in_rqst_d3_txpost_t rqst;
			hwspc_in_resp_d3_txpost_t resp;
			fwspc_txpost_trans_ctx_t *ctx;
			void *pktlist_head;
			void *pktlist_tail;

			memset(&rqst, 0, sizeof(rqst));
			memset(&resp, 0, sizeof(resp));

			/* Recover the request context cached at request time. The
			 * response does not carry fifo_id/flow_id/sqs_client, but
			 * hwspc_txpost_sendup() needs them (ringid, CFP, V2R
			 * dequeue, flowring rdptr update). Without this, sendup would
			 * use ringid 0 and advance the wrong flowring's read pointer,
			 * so the NPO keeps re-presenting the same work items.
			 */
			ctx = &dev->trans_ctx[batch[i].trans_id];

			rqst.trans_cmd      = HWSPC_TRANS_CMD_TXPOST;
			rqst.trans_id       = batch[i].trans_id;
			rqst.sdu_threshold  = batch[i].sdu_count;

			if (ctx->valid) {
				rqst.fifo_id        = ctx->fifo_id;
				rqst.flow_id        = ctx->flow_id;
				rqst.trans_arg16    = ctx->trans_arg16;
				rqst.max_pdu_length = ctx->max_pdu_length;
				rqst.max_sdu_num    = ctx->max_sdu_num;
				rqst.ifid           = ctx->ifid;
				if (ctx->assist_enables & HWSPC_ASSIST_EN_CPU_FORMAT)
					resp.reason_code |= HWSPC_ASSIST_RC_CPU_FORMAT;
				/* one-shot: consume the cached context */
				ctx->valid = FALSE;
				dev->tx_post_pending--;
			} else {
				rqst.max_sdu_num    = 1;
				rqst.max_pdu_length = AMSDU_ETHER_MAX_LEN;
				dev->tx_post_resp_no_ctx++;
				WL_ERROR(("wl%u: %s: no cached ctx: trans_id %u\n",
					dev->radio_idx, __FUNCTION__,
					batch[i].trans_id));

				WL_ERROR(("wl%u: %s: resp trans_id %u eot %u ifid %u "
					"pdu_count %u sdu_count %u "
					"head_pa 0x%llx tail_pa 0x%llx\n",
					dev->radio_idx, __FUNCTION__,
					batch[i].trans_id, batch[i].eot, batch[i].ifid,
					batch[i].pdu_count, batch[i].sdu_count,
					(unsigned long long)batch[i].pktlist_head_paddr64,
					(unsigned long long)batch[i].pktlist_tail_paddr64));

				/* TODO: set resp.reason_code to ERR and clean up? */
				resp.reason_code = HWSPC_ASSIST_RC_ERR;
			}

			resp.trans_cmd   = HWSPC_TRANS_CMD_TXPOST;
			resp.trans_id    = batch[i].trans_id;
			resp.pdu_count   = batch[i].pdu_count;
			resp.sdu_count   = batch[i].sdu_count;
			resp.reason_code |= batch[i].eot ?
				HWSPC_ASSIST_RC_EOT : 0;
			resp.reason_code |= recycle ? HWSPC_ASSIST_RC_ERR : 0;

			PHYSADDR64LOSET(resp.pktlist_head_paddr64,
				U64_TO_LO32(batch[i].pktlist_head_paddr64));
			PHYSADDR64HISET(resp.pktlist_head_paddr64,
				U64_TO_HI32(batch[i].pktlist_head_paddr64));
			PHYSADDR64LOSET(resp.pktlist_tail_paddr64,
				U64_TO_LO32(batch[i].pktlist_tail_paddr64));
			PHYSADDR64HISET(resp.pktlist_tail_paddr64,
				U64_TO_HI32(batch[i].pktlist_tail_paddr64));

			/* The Crossbow/CM7 (and the host-software model) build the
			 * PktLIST leader WKBs in DDR and return their virtual
			 * addresses in the response. Since they are already virtual
			 * addresses, we just need to tag them as WKBUFF_PTR pNBuff.
			 */
			if (batch[i].pktlist_head_paddr64 == 0 ||
				batch[i].pktlist_tail_paddr64 == 0) {
				dev->tx_post_resp_null_pkt++;
				WL_ERROR(("wl%u: %s: NULL pktlist "
					"head/tail (head_va 0x%llx tail_va 0x%llx), "
					"dropping response trans_id %u\n",
					dev->radio_idx, __FUNCTION__,
					(unsigned long long)batch[i].pktlist_head_paddr64,
					(unsigned long long)batch[i].pktlist_tail_paddr64,
					batch[i].trans_id));
				continue;
			}

			/* TODO: Have xbow already set PNBUFFs for head/tail */
			pktlist_head = WKBUFF_2_PNBUFF((wkbuff_t *)
					(unsigned long)batch[i].pktlist_head_paddr64);
			pktlist_tail = WKBUFF_2_PNBUFF((wkbuff_t *)
					(unsigned long)batch[i].pktlist_tail_paddr64);

			hwspc_txpost_in_rsp(dev->wlc->hwspc_dev,
				&rqst, &resp, pktlist_head, pktlist_tail);
			dev->tx_post_resp++;
			dev->tx_post_sendup++;
			if (batch[i].eot)
				dev->tx_post_eot++;
			dev->tx_post_wkb_count += batch[i].pdu_count;
		}
		if (n < FWSPC_RESP_BATCH)
			break;
	}

	return total;
}

void
fwspc_spc_response_drain(fwspc_dev_t *dev)
{
	(void)fwspc_spc_response_drain_ex(dev, FALSE);
}

/*
 * =============================================================================
 * Section: fwspc_txpost_drain_and_recycle
 *
 * Called from wlc_down() (under WL_LOCK) before SQS is reset. FWSPC twin of
 * hwspc_txpost_flowid_spc_cleanup(), which is a no-op when FWSPC owns blk3a.
 *
 * Polls the NP until every outstanding SPC_IN TXPOST request (valid trans_ctx)
 * has been responded to, and tx-completes each returned pktlist immediately.
 * =============================================================================
 */

#define FWSPC_DOWN_DRAIN_POLL_US	10
#define FWSPC_DOWN_DRAIN_TIMEOUT_US	100000

void
fwspc_txpost_drain_and_recycle(fwspc_dev_t *dev)
{
	uint32 outstanding;
	uint32 waited = 0;
	int drained = 0;
	int n;

	if (!dev || !dev->inited) {
		return;
	}

	outstanding = dev->tx_post_pending;

	dev->down_drain_calls++;
	dev->down_drain_outstanding += outstanding;
	dev->down_drain_last_waited = 0;

	if (!outstanding) {
		return;
	}

	while (dev->tx_post_pending) {
		n = fwspc_spc_response_drain_ex(dev, TRUE);

		if (n) {
			drained += n;
			continue;
		}

		if (waited >= FWSPC_DOWN_DRAIN_TIMEOUT_US) {
			WL_ERROR(("wl%u: %s: timeout after %u us, "
				"outstanding %u (was %u) drained %d\n",
				dev->radio_idx, __FUNCTION__, waited,
				dev->tx_post_pending, outstanding, drained));
			dev->down_drain_timeout++;
			break;
		}

		OSL_DELAY(FWSPC_DOWN_DRAIN_POLL_US);
		/* note: doesn't have to be wall-clock-accurate */
		waited += FWSPC_DOWN_DRAIN_POLL_US;
	}

	/* Hand the recycled pktlists to the NP now rather than waiting for the
	 * next DPC, which may never come once wl is down.
	 */
	if (FWSPC_TXCPLE_ENAB(dev->wlc->pub)) {
		while (fwspc_txcple_commit(dev) &&
			waited < FWSPC_DOWN_DRAIN_TIMEOUT_US) {
			OSL_DELAY(FWSPC_DOWN_DRAIN_POLL_US);
			waited += FWSPC_DOWN_DRAIN_POLL_US;
		}
	}

	dev->down_drain_last_waited = waited;
}

/*
 * =============================================================================
 * Section: TXCPLE recycle (HWSPC block 4b offloaded to Crossbow)
 *
 * fwspc_txcple_commit just drives hwspc_cple_fwspc_request() (hwspc_d3.c),
 * which is the structural twin of hwspc_cple_request() used by the
 * non-offloaded path: it owns the D2H completion-ring room check, the
 * partial send, the shadow write-index advance and the sublist release, and
 * consumes nothing unless the SPC_OUT submit was accepted. Fire-and-forget:
 * the backend walks the WKB list and recycles the host buffers itself, there
 * is no response.
 * =============================================================================
 */

bool
fwspc_txcple_commit(fwspc_dev_t *dev)
{
#if defined(HWSPC_TXCPLE_BUILD)
	bool reschedule = FALSE;

	if (!dev || !dev->inited || dev->wlc->hwspc_dev == NULL) {
		return FALSE;
	}

	/* Drain sublists one at a time. hwspc_cple_fwspc_request() owns all of
	 * the ring accounting - completion-ring room, partial send, shadow
	 * write-index advance, sublist release - and consumes nothing unless
	 * the submit was accepted, so there is no popped-but-unsent state to
	 * hold on to here.
	 */
	for (;;) {
		int rc = hwspc_cple_fwspc_request(dev->wlc->hwspc_dev,
			HWSPC_CPLENG_TX);

		if (rc > 0) {
			dev->tx_cple_rqst++;
			continue;	/* sent - see if more is queued */
		}

		if (rc < 0) {
			/* Completion ring or SPC_OUT request ring full. */
			dev->tx_cple_fail++;
			reschedule = TRUE;
		}

		break;			/* drained, or blocked */
	}

	if (reschedule) {
		dev->tx_cple_resched++;
	}

	return reschedule;
#else
	BCM_REFERENCE(dev);
	return FALSE;
#endif /* HWSPC_TXCPLE_BUILD */
}

/*
 * =============================================================================
 * Section: RXCPLE completion (HWSPC block 2b offloaded)
 *
 * Drive hwspc_cple_fwspc_request() against the RxCple accumulator. The backend
 * unfolds each PktLIST into D2H RxCmpl work items starting at the supplied
 * fifo_wr_idx, publishes the advanced write index and wakes the host RxComplete
 * path itself.
 * =============================================================================
 */

bool
fwspc_rxcple_commit(fwspc_dev_t *dev)
{
#if defined(HWSPC_RXCPLE_BUILD)
	bool reschedule = FALSE;

	if (!dev || !dev->inited || dev->wlc->hwspc_dev == NULL) {
		return FALSE;
	}

	/* RX mirror of fwspc_txcple_commit(); see the note there. */
	for (;;) {
		int rc = hwspc_cple_fwspc_request(dev->wlc->hwspc_dev,
			HWSPC_CPLENG_RX);

		if (rc > 0) {
			dev->rx_cple_rqst++;
			continue;
		}

		if (rc < 0) {
			dev->rx_cple_fail++;
			reschedule = TRUE;
		}

		break;
	}

	if (reschedule) {
		dev->rx_cple_resched++;
	}

	return reschedule;
#else
	BCM_REFERENCE(dev);
	return FALSE;
#endif /* HWSPC_RXCPLE_BUILD */
}
