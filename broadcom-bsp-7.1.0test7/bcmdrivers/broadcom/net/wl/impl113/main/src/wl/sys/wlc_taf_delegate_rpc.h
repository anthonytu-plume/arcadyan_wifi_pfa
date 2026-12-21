/*
 * This file declares the external API to the TAF Delegate RPC module.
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
 * $Id: wlc_taf_delegate_rpc.h 871597 2026-04-28 12:14:34Z $
 */

#ifndef _WLC_TAF_DELEGATE_RPC_H_
#define _WLC_TAF_DELEGATE_RPC_H_

#if defined(WLTAF_DELEGATE)

#include <wlc_mlo.h>

typedef struct {
	struct {
		uint8 __reserved_param_0__;	/* reserved for wlc_mlc request type */
		uint8 __reserved_param_1__;	/* reserved for taf rpc request type */
		uint8 param_byte_1;
		uint8 param_byte_2;
	} rqst0;
	uint32 rqst1;
	uint32 rqst2;
} taf_delegate_rpc_sync_request_t;

STATIC_ASSERT(sizeof(taf_delegate_rpc_sync_request_t) == (sizeof(uint32) * 3));

typedef struct {
	uint32 resp[3];	/* wlc_mlo_mlc.h states max 3 words in response */
} taf_delegate_rpc_sync_results_t;

STATIC_ASSERT(sizeof(taf_delegate_rpc_sync_results_t) == (sizeof(uint32) * 3));

typedef void * wlc_taf_delegate_rpc_handle_t;	/* opaque handle, NULL on error */

typedef int (*wlc_taf_delegate_rpc_sync_request_handler_t)(wlc_taf_delegate_rpc_handle_t,
		uint8 req_type,
		taf_delegate_rpc_sync_request_t *request,
		taf_delegate_rpc_sync_results_t *results);

typedef int (*wlc_taf_delegate_rpc_async_msg_handler_t)(wlc_taf_delegate_rpc_handle_t,
		uint8 msg_type, void *msgptr, unsigned msglen);

/*
 * Send a sync request, optionally waiting for results.
 */
int wlc_taf_delegate_rpc_sync_request(wlc_taf_delegate_rpc_handle_t h, uint8 req_type,
	taf_delegate_rpc_sync_request_t *request, taf_delegate_rpc_sync_results_t *results);

/*
 * Send an async response.
 */
int
wlc_taf_delegate_rpc_send_async(wlc_taf_delegate_rpc_handle_t h, void *data, unsigned len);

/*
 * Set up the async request header.
 */
void taf_delegate_rpc_async_header_setup(void *req, uint8 req_type, uint16 index);

/*
 * Peer mem addr 4 byte write.
 */
int
wlc_taf_delegate_rpc_peer_mem_wr(wlc_taf_delegate_rpc_handle_t h,
	haddr64_t peer_haddr64, uint32 val);

/*
 *  Peer memory dma read, arbitrary number of bytes.
 */
int wlc_taf_delegate_rpc_peer_dma_rd(wlc_taf_delegate_rpc_handle_t h, haddr64_t peer_haddr64,
	uint32 count, void *local_address);

#ifdef WL_MLO

/*
 * Request handlers. These should ideally be registered with the lower MLC layers, but right
 * now everything is hardcoded down there. This is not to be called from application code !
 */
int wlc_taf_delegate_rpc_process_sync_request(wlc_info_t *wlc, uint8 source,
		wlc_mlc_sync_msg_t *msg);

int wlc_taf_delegate_rpc_process_async_resp(wlc_info_t *wlc, wlc_bsscfg_t *cfg, uint8 *param,
	int param_len, uint32 sender_linkid, uint32 info_link_id);

#endif /* WL_MLO */

#endif /* WLTAF_DELEGATE */

#endif /* _WLC_TAF_DELEGATE_RPC_H_ */
