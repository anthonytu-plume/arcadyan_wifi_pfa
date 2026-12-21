/*
 * This file implements the RPC infrastructure for the TAF Delegate module.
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
 * $Id: wlc_taf_delegate_rpc.c 879349 2026-09-21 08:19:32Z $
 */

#include <wlc_cfg.h>

#if defined(WLTAF_DELEGATE) && defined(WL_MLO)

#define TAF_MODULE
#include <wlc_taf_cmn.h>	/* We get TAF_ENABLE_DELEGATE from here */

#include <wlc.h>
#include <wlc_dump.h>
#include <wlc_scb.h>
#include <wlc_nar.h>		/* wlc_scb_nar_n_pkts() */
#include <wlc_mlo_mlc.h>
#include <wlc_taf_delegate_rpc.h>

#if TAF_ENABLE_DELEGATE

#define TAF_DELEGATE_MODULE
#include <wlc_taf_delegate_priv.h>

/***************************************************************************************************
 *
 * SYNC requests
 *
 */
enum {
	taf_sync_req_param_req_type = 0,
	taf_sync_req_param_byte_1,
	taf_sync_req_param_byte_2
};

/*
 * Debug stuff
 *
 */
#if TAF_DELEGATE_DEBUG_ENABLED
const char *wlc_taf_delegate_rpc_state_name(taf_delegate_rpc_state_t t)
{
#define MAGIC(word) [taf_delegate_rpc_state_##word] = #word

	static const char *names[] = {
			MAGIC(unknown),
			MAGIC(disabled),
			MAGIC(up)
	};

	STATIC_ASSERT(ARRAYSIZE(names) == taf_delegate_rpc_state_count);

	return (t < taf_delegate_rpc_state_count) ? names[t] : "?";

#undef MAGIC
}

const char *wlc_taf_delegate_rpc_peer_name(mlo_link_id_t lid)
{
	static const char *names[] = {
		"MAP", "AAP1", "AAP2",
#if TAF_ENABLE_DELEGATE_MAXMLO
		"AAP3"
#endif
	};

	STATIC_ASSERT(ARRAYSIZE(names) == TAF_DELEGATE_MAX_LINKS);

	if (lid < TAF_DELEGATE_MAX_LINKS) {
		return names[lid];
	}
	return "?";
}
#endif /* TAF_DELEGATE_DEBUG_ENABLED */

/**************************************************************************************************
 *
 * Async requests.
 */

void BCMFASTPATH
taf_delegate_rpc_async_header_setup(void *req, uint8 type, uint16 index)
{
	taf_delegate_rpc_async_req_header_t *header = req;

	bzero(header, sizeof(*header));
	header->type = type;
	header->sched_index = index;
}

/*
 * RPC server side (AAP only, unless we also want the AAP to be able to send async reqs to MAP?).
 *
 * Unfortunately the mlc subsystem does not allow dynamically registering callbacks, these need
 * to be patched into the mlc sources switch/case statements - and thus published in our header
 * files.
 */
static int BCMFASTPATH
taf_delegate_rpc_process_async_message(wlc_info_t *wlc, wlc_bsscfg_t *cfg, uint8 *msg,
		int msglen, uint32 sender_linkid)
{
	taf_delegate_rpc_async_req_header_t *header;
	wlc_taf_delegate_info_t *tdi = TDI_FROM_WLC(wlc);

	if (msglen < sizeof(taf_delegate_rpc_async_req_header_t)) {
		return BCME_BADLEN;
	}

	header = (taf_delegate_rpc_async_req_header_t *)msg;

	ASSERT(sender_linkid < TAF_DELEGATE_MAX_LINKS);

	if (sender_linkid < TAF_DELEGATE_MAX_LINKS) {

		wlc_taf_delegate_rpc_info_t *tdli;

		tdli = TAF_DELEGATE_LINK_INFO_P(tdi, sender_linkid);
		if (tdli) {

			TAF_LINK_DEBUG(tdli, "(type 0x%02x, msglen %u) from %s (idx 0x%x)\n",
					header->type, msglen,
					wlc_taf_delegate_rpc_peer_name(sender_linkid),
					header->sched_index);

			if (tdli->async_msg_handler_fn) {
				return tdli->async_msg_handler_fn(tdli, header->type,
						msg, msglen);
			}

		} else {
			TAF_DELEGATE_ERROR(tdi, "no link for info !\n");
		}
	}

	return BCME_UNSUPPORTED;
}

int BCMFASTPATH
wlc_taf_delegate_rpc_send_async(wlc_taf_delegate_rpc_handle_t h, void *data, unsigned len)
{
	wlc_taf_delegate_rpc_info_t *tdli = h;

	if (!tdli || tdli->link_state == taf_delegate_rpc_state_disabled) {
		return BCME_DISABLED;
	}

	return wlc_mlc_taf_delegate_async_message_send(tdli->delegate_info->wlc, tdli->link_id,
		data, len);
}

/**************************************************************************************************
 * Sync RPC client side
 */
int BCMFASTPATH
wlc_taf_delegate_rpc_sync_request(wlc_taf_delegate_rpc_handle_t h, uint8 req_type,
	taf_delegate_rpc_sync_request_t *request, taf_delegate_rpc_sync_results_t *results)
{
	wlc_taf_delegate_rpc_info_t *tdli = h;
	wlc_info_t *wlc;
	wlc_mlc_sync_msg_t msg = {};
	int rc = BCME_DISABLED;

	ASSERT(tdli);
	if (!tdli) {
		return BCME_BADARG;
	}

	if ((tdli->link_state == taf_delegate_rpc_state_disabled) ||
		((rc = wlc_taf_sched_state(tdli->taf_info, SCB_FLOWID_INVALID, ALLPRIO,
			TRUE, TAF_DELEGATE1, TAF_SCHED_STATE_REMOTE_IS_BLOCKED)) != BCME_OK)) {

		TAF_DELEGATE_ERROR(tdli->delegate_info, "rpc link error (%d), msg not sent\n", rc);
		return rc;
	}

	wlc = tdli->delegate_info->wlc;

	/*
	 * If no results return pointer is provided, the caller does not care. Rather
	 * than waiting for a response from the peer, use a send-and-forget sync message.
	 */
	msg.rqst0.sync_cmd = (results) ? WLC_MLC_SYNC_CMD_TAF_DELEGATE_REQ
			: WLC_MLC_SYNC_CMD_TAF_DELEGATE_SAF;

	msg.rqst0.param[taf_sync_req_param_req_type] = req_type;

	/*
	 * Copy eventual request parameters
	 */
	if (request) {
		msg.rqst0.param[taf_sync_req_param_byte_1] = request->rqst0.param_byte_1;
		msg.rqst0.param[taf_sync_req_param_byte_2] = request->rqst0.param_byte_2;
		msg.rqst1 = request->rqst1;
		msg.rqst2 = request->rqst2;
	}

	rc = wlc_mlc_sync_send(wlc, tdli->link_id, &msg);

	if (rc != BCME_OK) {
		/* block TAF remote traffic (delegate) traffic temporarily */
		wlc_taf_sched_state(tdli->taf_info, SCB_FLOWID_INVALID, ALLPRIO, TRUE,
			TAF_DELEGATE1, TAF_SCHED_STATE_REMOTE_BLOCK);
	}
	else if (results) {
		results->resp[0] = msg.resp0;
		results->resp[1] = msg.resp1;
		results->resp[2] = msg.resp2;
	}

	return rc;
}

/*
 * Called from the MLC code when receiving a WLC_MLC_SYNC_CMD_TAF_DELEGATE_MSG or a
 * WLC_MLC_SYNC_CMD_TAF_DELEGATE_SAF (send-and-forget) message.
 *
 * We further dispatch based on our internal request type.
 *
 */
static int BCMFASTPATH
taf_delegate_rpc_process_sync_request(wlc_info_t *wlc, uint8 peer, wlc_mlc_sync_msg_t *msg)
{
	taf_delegate_sync_req_type_t req;
	wlc_taf_delegate_rpc_info_t *tdli = TAF_DELEGATE_LINK_INFO_P(TDI_FROM_WLC(wlc), peer);
	int rc = BCME_ERROR;

	ASSERT(tdli);
	ASSERT(msg);

	if (!msg) {
		return BCME_BADARG;
	}

	ASSERT((msg->rqst0.sync_cmd == WLC_MLC_SYNC_CMD_TAF_DELEGATE_REQ) ||
		(msg->rqst0.sync_cmd == WLC_MLC_SYNC_CMD_TAF_DELEGATE_SAF));

	if ((msg->rqst0.sync_cmd != WLC_MLC_SYNC_CMD_TAF_DELEGATE_REQ) &&
		(msg->rqst0.sync_cmd != WLC_MLC_SYNC_CMD_TAF_DELEGATE_SAF)) {
		return BCME_BADARG;
	}

	if (!tdli) {
		TAF_DELEGATE_ERROR(tdli->delegate_info, "no link info for peer %u\n", peer);
		return BCME_BADADDR;
	}

	req = msg->rqst0.param[taf_sync_req_param_req_type];

	TAF_LINK_DEBUG(tdli, "handler for request %u [%02x,%02x] %08x %08x\n", req,
			msg->rqst0.param[taf_sync_req_param_byte_1],
			msg->rqst0.param[taf_sync_req_param_byte_2],
			msg->rqst1,
			msg->rqst2);

	taf_delegate_rpc_sync_request_t request = {};
	taf_delegate_rpc_sync_results_t results = {};
	request.rqst0.param_byte_1 = msg->rqst0.param[taf_sync_req_param_byte_1];
	request.rqst0.param_byte_2 = msg->rqst0.param[taf_sync_req_param_byte_2];
	request.rqst1 = msg->rqst1;
	request.rqst2 = msg->rqst2;

	// Call handler for sync requests.
	if (tdli->sync_handler_fn) {
		rc = tdli->sync_handler_fn(tdli, req, &request,
				(msg->rqst0.sync_cmd == WLC_MLC_SYNC_CMD_TAF_DELEGATE_REQ) ?
				&results : NULL);
	}
	TAF_LINK_DEBUG(tdli, "handler for request %u returned %u [%08x %08x %08x]\n", req,
			rc, results.resp[0], results.resp[1], results.resp[2]);

	if (msg->rqst0.sync_cmd == WLC_MLC_SYNC_CMD_TAF_DELEGATE_REQ) {
		msg->resp0 = results.resp[0];
		msg->resp1 = results.resp[1];
		msg->resp2 = results.resp[2];
	}

	return rc;
}

static void BCMFASTPATH
taf_delegate_rpc_state_set(wlc_taf_delegate_rpc_info_t *tdli, taf_delegate_rpc_state_t newstate)
{
	ASSERT(tdli);
	ASSERT(newstate < taf_delegate_rpc_state_count);

	if (tdli->link_state != newstate) {
		TAF_LINK_DEBUG(tdli, "changing link state from %s to %s\n",
				wlc_taf_delegate_rpc_state_name(tdli->link_state),
				wlc_taf_delegate_rpc_state_name(newstate));
		tdli->link_state = newstate;
	}
}

void BCMFASTPATH
wlc_taf_delegate_rpc_state_set(wlc_taf_delegate_rpc_handle_t h, taf_delegate_rpc_state_t newstate)
{
	wlc_taf_delegate_rpc_info_t *tdli = h;
	if (!tdli) {
		return;
	}

	taf_delegate_rpc_state_set(tdli, newstate);
}

/***************************************************************************************************
 *
 *
 * Utility functions
 *
 *
 */
#endif /* TAF_ENABLE_DELEGATE */

#if defined(WL_MLO)
/*
 * Since we cannot dynamically register our callbacks with mlc and need to hardcode them in
 * the mlc module, we provide wrapper functions here, only calling the actual handlers when
 * TAF_ENABLE_DELEGATE is true. If we _do_ get called by mlc, this is an error since nobody
 * should have sent a taf delegate request if TAF_ENABLE_DELEGATE is false.
 */

/*
 * Function called by mlc when an async response arrives on the client side.
 */
int BCMFASTPATH
wlc_taf_delegate_rpc_process_async_resp(wlc_info_t *wlc, wlc_bsscfg_t *cfg, uint8 *param,
	int param_len, uint32 sender_linkid, uint32 info_link_id)
{
#if TAF_ENABLE_DELEGATE
	return taf_delegate_rpc_process_async_message(wlc, cfg, param, param_len, sender_linkid);
#else
	WL_ERROR(("%s() is not implemented\n", __FUNCTION__));
	ASSERT(0);
	return BCME_UNSUPPORTED;
#endif
}

/*
 * Called from the MLC code when receiving a WLC_MLC_SYNC_CMD_TAF_DELEGATE_MSG or a
 * WLC_MLC_SYNC_CMD_TAF_DELEGATE_SAF (send-and-forget) message.
 *
 */
int wlc_taf_delegate_rpc_process_sync_request(wlc_info_t *wlc, uint8 source,
		wlc_mlc_sync_msg_t *msg)
{
#if TAF_ENABLE_DELEGATE
	return taf_delegate_rpc_process_sync_request(wlc, source, msg);
#else
	WL_ERROR(("%s() is not implemented\n", __FUNCTION__));
	ASSERT(0);
	return BCME_UNSUPPORTED;
#endif
}

int BCMFASTPATH
wlc_taf_delegate_rpc_peer_mem_wr(
	wlc_taf_delegate_rpc_handle_t h, haddr64_t peer_haddr64, uint32 val)
{
#if TAF_ENABLE_DELEGATE
	wlc_taf_delegate_rpc_info_t *tdli = h;
	int rc;

	if (HADDR64_IS_ZERO(peer_haddr64)) {
		WL_ERROR(("wl%d %s: memwr peer(%d) address shall not be zero\n",
			tdli->delegate_info->wlc->pub->unit,  __FUNCTION__,
			tdli->link_id));
		return BCME_BADADDR;
	}

	rc = mlc_access(tdli->delegate_info->wlc->mlc_dev, tdli->link_id,
		mlc_access_wr_e, mlc_addr_mem_e, peer_haddr64, &val, 0);

	if (rc != BCME_OK) {
		WL_ERROR(("wl%d %s: memwr peer(%d) address 0x%x 0x%x failed\n",
			tdli->delegate_info->wlc->pub->unit,  __FUNCTION__,
			tdli->link_id, peer_haddr64.hi, peer_haddr64.lo));
	}

	return rc;
#else
	WL_ERROR(("%s() is not implemented\n", __FUNCTION__));
	ASSERT(0);
	return BCME_UNSUPPORTED;
#endif /* TAF_ENABLE_DELEGATE */
}

int BCMFASTPATH
wlc_taf_delegate_rpc_peer_dma_rd(wlc_taf_delegate_rpc_handle_t h, haddr64_t peer_haddr64,
	uint32 count, void *local_address)
{
#if TAF_ENABLE_DELEGATE
	wlc_taf_delegate_rpc_info_t *tdli = h;
	wlc_info_t *wlc = tdli->delegate_info->wlc;
	uint64 peer_address;
	int rc;

	if (HADDR64_IS_ZERO(peer_haddr64)) {
		WL_ERROR(("wl%d %s: peer %u, dma address is zero\n",
			tdli->delegate_info->wlc->pub->unit,  __FUNCTION__, tdli->link_id));
		return BCME_BADADDR;
	}

	HADDR64_TO_U64(peer_haddr64, peer_address);
	uint8 *buffer = local_address;

	while (count) {

		unsigned len;

		if (count < MLC_ACCESS_DMA_MAX) {
			len = count;
			count = 0;
		} else {
			len = MLC_ACCESS_DMA_MAX;
			count -= MLC_ACCESS_DMA_MAX;
		}

		HADDR64_FROM_U64(peer_haddr64, peer_address);

		rc = mlc_access(wlc->mlc_dev, tdli->link_id, mlc_access_rd_e,
			mlc_addr_dma_e, peer_haddr64, buffer, len);

		if (rc != BCME_OK) {
			break;
		}

		peer_address += len;
		buffer += len;
	}

	if (rc != BCME_OK) {
		WL_ERROR(("wl%d %s: mlc_access dma_rd link from link %u address "
			HADDR64_FMT" failed\n",
			tdli->delegate_info->wlc->pub->unit,  __FUNCTION__,
			tdli->link_id,
			HADDR64_VAL(peer_haddr64)));
	}

	return rc;
#else
	WL_ERROR(("%s() is not implemented\n", __FUNCTION__));
	ASSERT(0);
	return BCME_UNSUPPORTED;
#endif /* TAF_ENABLE_DELEGATE */
}

#endif /* WL_MLO */

#endif /* defined(WLTAF_DELEGATE) */
