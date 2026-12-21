/*
 * Application-specific portion of EAPD
 * (locpold)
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
 * $Id$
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
#include <errno.h>

/**
 * Receive data from locpold app, currently does nothing
 *
 * @param[in] nwksp    unused
 * @param[in] wlifname unused
 * @param[in] from     unused
 * @param[in] pData    unused
 * @param[in] pLen     unused
 * @param[in] ap_ea    unused
 */
void
locpold_app_recv_handler(eapd_wksp_t *nwksp, char *wlifname, eapd_cb_t *from,
	uint8 *pData, int *pLen, struct ether_addr *ap_ea)
{
	EAPD_INFO("LOCPOLD: Do nothing for eapd-locpold receiver.\n");
	return;
}

/**
 * Set the event mask, see bcmevent.h for events
 *
 * @param[in] app pointer to locpold app info
 */
void
locpold_app_set_eventmask(eapd_app_t *app)
{
	bzero(app->bitvec, sizeof(app->bitvec));

	setbit(app->bitvec, WLC_E_ASSOC_IND);
	setbit(app->bitvec, WLC_E_REASSOC_IND);
	setbit(app->bitvec, WLC_E_DISASSOC_IND);
}

/**
 * Initialize the locpold app for receiving events
 *
 * @param[in] nwksp pointer to eapd info struct
 *
 * @return 0 on success, otherwise -1
 */
int
locpold_app_init(eapd_wksp_t *nwksp)
{
	const int reuse = 1;
	eapd_locpold_t *locpold = NULL;
	eapd_cb_t *cb;
	struct sockaddr_in addr;
	int ret = 0;

	if (nwksp == NULL) {
		ret = -1;
		goto done;
	}

	locpold = &nwksp->locpold;
	locpold->appSocket = -1;

	cb = locpold->cb;
	if (cb == NULL) {
		EAPD_INFO("LOCPOLD: No locpold app running.\n");
		goto done;
	}

	while (cb) {
		EAPD_INFO("LOCPOLD: Init brcm interface %s\n", cb->ifname);
		cb->brcmSocket = eapd_add_brcm(nwksp, cb->ifname);
		if (!cb->brcmSocket) {
			ret = -1;
			goto done;
		}
		cb->brcmSocket->flag |= EAPD_CAP_LOCPOLD;

		cb = cb->next;
	}

	locpold->appSocket = socket(AF_INET, SOCK_DGRAM, 0);
	if (locpold->appSocket < 0) {
		EAPD_ERROR("LOCPOLD: Failed to get socket\n");
		ret = -1;
		goto done;
	}

	if (setsockopt(locpold->appSocket, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) < 0) {
		EAPD_ERROR("LOCPOLD: Failed setsockopt, %s\n", strerror(errno));
		ret = -1;
		goto done;
	}

	bzero(&addr, sizeof(addr));
	addr.sin_family = AF_INET;
	addr.sin_addr.s_addr = EAPD_UDP_SIN_ADDR(nwksp);
	addr.sin_port = htons(EAPD_WKSP_LOCPOLD_UDP_RPORT);
	if (bind(locpold->appSocket, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
		EAPD_ERROR("LOCPOLD: Bind failed, %s\n", strerror(errno));
		ret = -1;
		goto done;
	}
	EAPD_INFO("LOCPOLD: locpold appSocket %d ready\n", locpold->appSocket);

	locpold->app_mode = EAPD_APP_LOCPOLD;
	locpold->tstamp_evt = time(NULL);

done:
	if (ret == -1) {
		if (locpold && locpold->appSocket != -1) {
			close(locpold->appSocket);
			locpold->appSocket = -1;
		}
	}
	return ret;
}

/**
 * Clean up and close the sockets for locpold app
 *
 * @param[in] nwksp pointer to eapd info struct
 *
 * @return 0 on success, otherwise -1
 */
int
locpold_app_deinit(eapd_wksp_t *nwksp)
{
	eapd_locpold_t *locpold;
	eapd_cb_t *cb, *prev_cb;

	if (nwksp == NULL) {
		EAPD_ERROR("LOCPOLD: Invalid argument...\n");
		return -1;
	}

	locpold = &nwksp->locpold;
	cb = locpold->cb;
	while (cb) {
		if (cb->brcmSocket) {
			EAPD_INFO("LOCPOLD: closing locpold brcmSocket %d\n",
				cb->brcmSocket->drvSocket);
			eapd_del_brcm(nwksp, cb->brcmSocket);
		}

		prev_cb = cb;
		cb = cb->next;
		free(prev_cb);
	}

	if (locpold->appSocket > 0) {
		EAPD_INFO("LOCPOLD: close locpold appSocket %d\n", locpold->appSocket);
		close(locpold->appSocket);
		locpold->appSocket = -1;
	}

	return 0;
}
#if EAPD_WKSP_AUTO_CONFIG
/**
 * Check that the locpold app is running on an interface
 *
 * @param[in] name interface name
 *
 * @return 1 if running, otherwise 0
 */
int
locpold_app_enabled(char *name)
{
	if (!eapd_is_bss_enabled(name)) {
		return 0;
	}
	return 1;
}
#endif /* EAPD_WKSP_AUTO_CONFIG */

/**
 * Send event data to the locpold app socket
 *
 * @param[in] nwksp pointer to eapd info struct
 * @param[in] pData pointer to data to send
 * @param[in] pLen  length of data
 * @param[in] from  unused
 *
 * @return -1 if no nwksp, otherwise 0
 */
int
locpold_app_sendup(eapd_wksp_t *nwksp, uint8 *pData, int pLen, char *from)
{
	eapd_locpold_t *locpold;
	int sent_bytes = 0;
	struct sockaddr_in to;

	if (nwksp == NULL) {
		EAPD_ERROR("LOCPOLD: Invalid argument...\n");
		return -1;
	}

	locpold = &nwksp->locpold;
	if (locpold->appSocket >= 0) {
		to.sin_addr.s_addr = inet_addr(EAPD_WKSP_UDP_ADDR);
		to.sin_family = AF_INET;
		to.sin_port = htons(EAPD_WKSP_LOCPOLD_UDP_SPORT);

		sent_bytes = sendto(locpold->appSocket, pData, pLen, 0,
			(struct sockaddr *)&to, sizeof(to));

		eapd_print_app_sendup_events(pData, locpold, pLen, sent_bytes);
	} else {
		EAPD_ERROR("LOCPOLD: locpold appSocket not created\n");
	}

	return 0;
}

/**
 * Handle the event received from the driver
 *
 * @param[in] nwksp pointer to eapd info struct
 * @param[in] pData pointer to data to send
 * @param[in] Len   length of data
 * @param[in] from  interface of received data
 *
 * @return -1 if no nwksp, otherwise 0
 */
int
locpold_app_handle_event(eapd_wksp_t *nwksp, uint8 *pData, int Len, char *from)
{
	uint32 type;
	eapd_locpold_t *locpold;
	eapd_cb_t *cb;
	bcm_event_t *dpkt = (bcm_event_t *)pData;
	wl_event_msg_t *event = &(dpkt->event);

	if (nwksp == NULL) {
		return -1;
	}

	type = ntohl(event->event_type);
	if (!EAPD_WL_EVENT_TYPE_VALID(type)) {
		EAPD_ERROR("locpold: unsupported event_type %u\n", type);
		return -1;
	}

	locpold = &nwksp->locpold;
	cb = locpold->cb;

	while (cb) {
		if (isset(locpold->bitvec, type) &&
				!strncmp(cb->ifname, from, sizeof(cb->ifname))) {
			pData -= IFNAMSIZ;
			Len += IFNAMSIZ;
			memcpy(pData, event->ifname, IFNAMSIZ);

			locpold_app_sendup(nwksp, pData, Len, cb->ifname);
			break;
		}
		cb = cb->next;
	}

	return 0;
}
