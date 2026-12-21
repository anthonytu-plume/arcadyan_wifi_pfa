/*
 * Application-specific portion of EAPD
 * (Event Callback to handle assoc/deauth/disassoc event)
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
 * <<Broadcom-WL-IPTag/Proprietary>>
 *
 * $Id: ecbd_eap.c $
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <net/if.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <typedefs.h>
#include <bcmutils.h>
#include <ethernet.h>
#include <eapol.h>
#include <eap.h>
#include <bcmendian.h>
#include <wlutils.h>
#include <eapd.h>
#include <shutils.h>
#include <security_ipc.h>
#include <bcmnvram.h>
#include <ctype.h>
#include <wlif_utils.h>
#include <bcmparams.h>
#include <bcmnvram.h>

void
ecbd_app_recv_handler(eapd_wksp_t *nwksp, eapd_cb_t *from, uint8 *pData,
	int *pLen)
{
	EAPD_INFO("Do nothing for eapd-ecbd receiver currently.\n");
}

void
ecbd_app_set_eventmask(eapd_app_t *app)
{
	memset(app->bitvec, 0, sizeof(app->bitvec));

	//setbit(app->bitvec, WLC_E_PROBREQ_MSG);
	setbit(app->bitvec, WLC_E_PROBREQ_MSG_RX);
	setbit(app->bitvec, WLC_E_ASSOC_IND);
	setbit(app->bitvec, WLC_E_AUTH_IND);
	setbit(app->bitvec, WLC_E_REASSOC_IND);
	setbit(app->bitvec, WLC_E_DISASSOC_IND);
	setbit(app->bitvec, WLC_E_DISASSOC);
	setbit(app->bitvec, WLC_E_DEAUTH);
	setbit(app->bitvec, WLC_E_DEAUTH_IND);
	setbit(app->bitvec, WLC_E_MIC_ERROR);
	setbit(app->bitvec, WLC_E_ACTION_FRAME);
	setbit(app->bitvec, WLC_E_RRM);
	setbit(app->bitvec, WLC_E_BSSTRANS_RESP);
	setbit(app->bitvec, WLC_E_BSSTRANS_REQ);
	setbit(app->bitvec, WLC_E_BSSTRANS_QUERY);
	setbit(app->bitvec, WLC_E_AUTHORIZED);
	setbit(app->bitvec, WLC_E_PRUNE);
	setbit(app->bitvec, WLC_E_AUTH_REQ);
	setbit(app->bitvec, WLC_E_AP_CHAN_CHANGE);
	setbit(app->bitvec, WLC_E_RADAR_DETECTED);
	setbit(app->bitvec, WLC_E_ASSOC_FAIL);
	setbit(app->bitvec, WLC_E_REASSOC_FAIL);
	setbit(app->bitvec, WLC_E_CAC_STATE_CHANGE);
	return;
}

int
ecbd_app_init(eapd_wksp_t *nwksp)
{
	int reuse = 1;
	eapd_ecbd_t *ecbd;
	eapd_cb_t *cb;
	struct sockaddr_in addr;

	if (nwksp == NULL)
		return -1;

	ecbd = &nwksp->ecbd;
	ecbd->appSocket = -1;

	cb = ecbd->cb;
	if (cb == NULL) {
		EAPD_INFO("No any ecbd application need to run.\n");
		return 0;
	}

	while (cb) {
		EAPD_INFO("ecbd: init brcm interface %s \n", cb->ifname);
		cb->brcmSocket = eapd_add_brcm(nwksp, cb->ifname);
		if (!cb->brcmSocket)
			return -1;
		/* set this brcmSocket have ecbd capability */
		cb->brcmSocket->flag |= EAPD_CAP_ECBD;
		cb = cb->next;
	}

	/* appSocket for ecbd */
	ecbd->appSocket = socket(AF_INET, SOCK_DGRAM, 0);
	if (ecbd->appSocket < 0) {
		EAPD_ERROR("UDP Open failed.\n");
		return -1;
	}

	if (setsockopt(ecbd->appSocket, SOL_SOCKET, SO_REUSEADDR, (char*)&reuse,
		sizeof(reuse)) < 0) {
		EAPD_ERROR("UDP setsockopt failed.\n");
		close(ecbd->appSocket);
		ecbd->appSocket = -1;
		return -1;
	}

	memset(&addr, 0, sizeof(struct sockaddr_in));
	addr.sin_family = AF_INET;
	addr.sin_addr.s_addr = EAPD_UDP_SIN_ADDR(nwksp);
	addr.sin_port = htons(EAPD_WKSP_ECBD_UDP_RPORT);
	if (bind(ecbd->appSocket, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
		EAPD_ERROR("UDP Bind failed, close ecbd appSocket %d\n", ecbd->appSocket);
		close(ecbd->appSocket);
		ecbd->appSocket = -1;
		return -1;
	}

	ecbd->app_mode = EAPD_APP_ECBD;
	ecbd->tstamp_evt = time(NULL);

	EAPD_INFO("ecbd appSocket %d opened\n", ecbd->appSocket);

	return 0;
}

int
ecbd_app_deinit(eapd_wksp_t *nwksp)
{
	eapd_ecbd_t *ecbd;
	eapd_cb_t *cb, *tmp_cb;

	if (nwksp == NULL) {
		EAPD_ERROR("Wrong argument...\n");
		return -1;
	}

	ecbd = &nwksp->ecbd;
	cb = ecbd->cb;
	while (cb) {
		/* close  brcm drvSocket */
		if (cb->brcmSocket) {
			EAPD_INFO("close ecbd brcmSocket %d\n", cb->brcmSocket->drvSocket);
			eapd_del_brcm(nwksp, cb->brcmSocket);
		}

		tmp_cb = cb;
		cb = cb->next;
		free(tmp_cb);
	}

	/* close  appSocke */
	if (ecbd->appSocket >= 0) {
		EAPD_INFO("close ecbd appSocket %d\n", ecbd->appSocket);
		close(ecbd->appSocket);
		ecbd->appSocket = -1;
	}

	return 0;
}

int
ecbd_app_sendup(eapd_wksp_t *nwksp, uint8 *pData, int pLen, char *from)
{
	eapd_ecbd_t *ecbd;

	if (nwksp == NULL) {
		EAPD_ERROR("Wrong argument...\n");
		return -1;
	}

	ecbd = &nwksp->ecbd;
	if (ecbd->appSocket >= 0) {
		/* send to ecbd */
		int sentBytes = 0;
		struct sockaddr_in to;

		to.sin_addr.s_addr = inet_addr(EAPD_WKSP_UDP_ADDR);
		to.sin_family = AF_INET;
		to.sin_port = htons(EAPD_WKSP_ECBD_UDP_SPORT);

		sentBytes = sendto(ecbd->appSocket, pData, pLen, 0,
			(struct sockaddr *)&to, sizeof(struct sockaddr_in));

		eapd_print_app_sendup_events(pData, ecbd, pLen, sentBytes);
	}
	else {
		EAPD_ERROR("ecbd appSocket not created\n");
	}
	return 0;
}

#if EAPD_WKSP_AUTO_CONFIG
int
ecbd_app_enabled(char *name)
{
	if (!eapd_is_bss_enabled(name))
		return 0;

	/* if come to here return enabled */
	return 1;
}
#endif /* EAPD_WKSP_AUTO_CONFIG */

int
ecbd_app_handle_event(eapd_wksp_t *nwksp, uint8 *pData, int Len, char *from)
{
	uint32 type;
	eapd_ecbd_t *ecbd;
	eapd_cb_t *cb;
	bcm_event_t *dpkt = (bcm_event_t *) pData;
	wl_event_msg_t *event = &(dpkt->event);

	type = ntohl(event->event_type);
	if (!EAPD_WL_EVENT_TYPE_VALID(type)) {
		EAPD_ERROR("ecbd: invalid event_type %u\n", type);
		return -1;
	}

	ecbd = &nwksp->ecbd;
	cb = ecbd->cb;
	while (cb) {
		if (!strcmp(cb->ifname, from)) {
			if (isset(ecbd->bitvec, type)) {
				/* prepend ifname,  we reserved IFNAMSIZ length already */
				pData -= IFNAMSIZ;
				Len += IFNAMSIZ;
				memcpy(pData, event->ifname, IFNAMSIZ);

				/* send to ecbd use cb->ifname */
				ecbd_app_sendup(nwksp, pData, Len, cb->ifname);
			}
			break;
		}
		cb = cb->next;
	}

	return 0;
}
