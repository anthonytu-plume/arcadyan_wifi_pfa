/*
 * 802.11be Multi-Link Communication.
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
 * $Id: wlc_mlo_mlc.h 876058 2026-07-13 06:49:27Z $
 */

#ifndef _wlc_mlo_mlc_h_
#define _wlc_mlo_mlc_h_

#include <mlc_export.h>

#define MLC_IPC_PREFIX	IN_CYAN"[MLC::IPC] "
#define MLC_IPC_POSTFIX	IN_NORMAL"\n"

/* WLAN MLC exposed functions */
int wlc_mlc_init(wlc_info_t *wlc);

/**
 * --------------------------------------------------------------------
 * SECTION: WLAN MLC IPC (SYNC/ACCESS) communication
 * --------------------------------------------------------------------
 */

/* WLAN MLC SYNC service commands */
typedef enum wlc_mlc_sync_cmd {
	WLC_MLC_SYNC_CMD_MLO_UNSPECIFIED = 0,
	WLC_MLC_SYNC_CMD_MLO_ACTIVE,
	WLC_MLC_SYNC_CMD_MLO_SUSPEND_FLUSH,
	WLC_MLC_SYNC_CMD_MLO_FLUSH_TXFIFOS,
	WLC_MLC_SYNC_CMD_MLO_ENABLE_TXFIFOS,
	WLC_MLC_SYNC_CMD_MLO_SUSPEND_PUQS,
	WLC_MLC_SYNC_CMD_MLO_RESUME_PUQS,
	WLC_MLC_SYNC_CMD_MLO_MAC_SUSPEND,
	WLC_MLC_SYNC_CMD_MLO_MAC_ENABLE,
	WLC_MLC_SYNC_CMD_MLO_IPC_TEST_RTT,
	WLC_MLC_SYNC_CMD_MLO_DUMMY_LINKMEM,
	WLC_MLC_SYNC_CMD_MLO_SYNC_PUQ,
	WLC_MLC_SYNC_CMD_MLO_MACX_SUSPEND,
	WLC_MLC_SYNC_CMD_MLO_MACX_ENABLE,
	WLC_MLC_SYNC_CMD_MLO_GROUP_SYNC,
	WLC_MLC_SYNC_CMD_TAF_DELEGATE_REQ,	/* TAF delegate specific requests and responses */
	WLC_MLC_SYNC_CMD_TAF_DELEGATE_SAF,	/* TAF delegate specific, send-and-forget */
	WLC_MLC_SYNC_CMD_MLO_FREE_PUQ,
#ifdef HWA_FATAL_REINIT_BUILD
	WLC_MLC_SYNC_CMD_MLO_HWA_REINIT,	/* HWA fatal reinit: MLO DMA reset+reinit on AAP */
#endif /* HWA_FATAL_REINIT_BUILD */
	WLC_MLC_SYNC_CMD_MAX
} wlc_mlc_sync_cmd_t;

/* Command and params in MLC SYNC Request and Response */
typedef union wlc_mlc_sync_msg
{
	mlc_sync_msg_t	sync_msg;

	struct {
		/* Maximum 3 WORDS in Request */
		struct {			/* Request WORD 0 */
			uint8	sync_cmd;
			uint8	param[3];	/* Command specific data */
		} rqst0;
		uint32	rqst1;
		uint32	rqst2;

		/* Maximum 3 WORDS in Response */
		uint32	resp0;
		uint32	resp1;
		uint32	resp2;
	};

} wlc_mlc_sync_msg_t;

/* WLAN MLO MLC exposed functions */
int wlc_mlc_sync_send(wlc_info_t *wlc, uint16 peer_unit, wlc_mlc_sync_msg_t * wlc_mlc_sync_msg);
void wlc_mlc_sync_done(wlc_info_t *wlc, uint16 peer_unit);
void wlc_mlc_sync_send_and_done(wlc_info_t * wlc, uint16 peer_unit, wlc_mlc_sync_msg_t *sync_msg);

#if defined(WLTAF_DELEGATE)
int
wlc_mlc_taf_delegate_async_message_send(wlc_info_t *wlc, uint dest_link, void *data, uint32 len);
#endif /* WLTAF_DELEGATE */

#endif /* _wlc_mlo_mlc_h_ */
