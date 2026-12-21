/*
 * Application-specific portion of EAPD
 * (qosmgmt)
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
 * $Id: qosmgmt_eap.c $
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

void
qosmgmt_app_recv_handler(eapd_wksp_t *nwksp, eapd_cb_t *from, uint8 *pData,
	int *pLen)
{
	EAPD_INFO("Do nothing for eapd-qosmgmt receiver currently.\n");
}

void
qosmgmt_app_set_eventmask(eapd_app_t *app)
{
	memset(app->bitvec, 0, sizeof(app->bitvec));

	setbit(app->bitvec, WLC_E_AUTH);
	setbit(app->bitvec, WLC_E_IF);
	setbit(app->bitvec, WLC_E_LINK);
	setbit(app->bitvec, WLC_E_QOS_MGMT);
	setbit(app->bitvec, WLC_E_DISASSOC);
	setbit(app->bitvec, WLC_E_DISASSOC_IND);
	setbit(app->bitvec, WLC_E_DEAUTH);
	setbit(app->bitvec, WLC_E_DEAUTH_IND);
	setbit(app->bitvec, WLC_E_ACTION_FRAME_COMPLETE);
	return;
}

int
qosmgmt_app_init(eapd_wksp_t *nwksp)
{
	int reuse = 1;
	eapd_qosmgmt_t *qosmgmt;
	eapd_cb_t *cb;
	struct sockaddr_in addr;

	if (nwksp == NULL)
		return -1;

	qosmgmt = &nwksp->qosmgmt;
	qosmgmt->appSocket = -1;

	cb = qosmgmt->cb;
	if (cb == NULL) {
		EAPD_INFO("QOSMGMT application needs to run.\n");
		return 0;
	}

	while (cb) {
		EAPD_INFO("qosmgmt: init brcm interface %s \n", cb->ifname);
		cb->brcmSocket = eapd_add_brcm(nwksp, cb->ifname);
		if (!cb->brcmSocket)
			return -1;
		/* set this brcmSocket have QOSMGMT capability */
		cb->brcmSocket->flag |= EAPD_CAP_QOSMGMT;

		cb = cb->next;
	}

	/* appSocket for qosmgmt */
	qosmgmt->appSocket = socket(AF_INET, SOCK_DGRAM, 0);
	if (qosmgmt->appSocket < 0) {
		EAPD_ERROR("UDP Open failed.\n");
		return -1;
	}

	if (setsockopt(qosmgmt->appSocket, SOL_SOCKET, SO_REUSEADDR, (char*)&reuse,
		sizeof(reuse)) < 0) {
		EAPD_ERROR("UDP setsockopt failed.\n");
		close(qosmgmt->appSocket);
		qosmgmt->appSocket = -1;
		return -1;
	}

	memset(&addr, 0, sizeof(struct sockaddr_in));
	addr.sin_family = AF_INET;
	addr.sin_addr.s_addr = EAPD_UDP_SIN_ADDR(nwksp);
	addr.sin_port = htons(EAPD_WKSP_QOSMGMT_UDP_RPORT);
	if (bind(qosmgmt->appSocket, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
		EAPD_ERROR("UDP Bind failed, close qosmgmt appSocket %d\n", qosmgmt->appSocket);
		close(qosmgmt->appSocket);
		qosmgmt->appSocket = -1;
		return -1;
	}

	qosmgmt->app_mode = EAPD_APP_QOSMGMT;
	qosmgmt->tstamp_evt = time(NULL);

	EAPD_INFO("QOSMGMT appSocket %d opened\n", qosmgmt->appSocket);

	return 0;
}

int
qosmgmt_app_deinit(eapd_wksp_t *nwksp)
{
	eapd_qosmgmt_t *qosmgmt;
	eapd_cb_t *cb, *tmp_cb;

	if (nwksp == NULL) {
		EAPD_ERROR("Wrong argument...\n");
		return -1;
	}

	qosmgmt = &nwksp->qosmgmt;
	cb = qosmgmt->cb;
	while (cb) {
		/* close  brcm drvSocket */
		if (cb->brcmSocket) {
			EAPD_INFO("close qosmgmt brcmSocket %d\n", cb->brcmSocket->drvSocket);
			eapd_del_brcm(nwksp, cb->brcmSocket);
		}

		tmp_cb = cb;
		cb = cb->next;
		free(tmp_cb);
	}

	/* close  appSocke */
	if (qosmgmt->appSocket >= 0) {
		EAPD_INFO("close qosmgmt appSocket %d\n", qosmgmt->appSocket);
		close(qosmgmt->appSocket);
		qosmgmt->appSocket = -1;
	}

	return 0;
}

int
qosmgmt_app_sendup(eapd_wksp_t *nwksp, uint8 *pData, int pLen, char *from)
{
	eapd_qosmgmt_t *qosmgmt;

	if (nwksp == NULL) {
		EAPD_ERROR("Wrong argument...\n");
		return -1;
	}

	qosmgmt = &nwksp->qosmgmt;
	if (qosmgmt->appSocket >= 0) {
		/* send to qosmgmt */
		int sentBytes = 0;
		struct sockaddr_in to;

		to.sin_addr.s_addr = inet_addr(EAPD_WKSP_UDP_ADDR);
		to.sin_family = AF_INET;
		to.sin_port = htons(EAPD_WKSP_QOSMGMT_UDP_SPORT);

		sentBytes = sendto(qosmgmt->appSocket, pData, pLen, 0,
			(struct sockaddr *)&to, sizeof(struct sockaddr_in));

		eapd_print_app_sendup_events(pData, qosmgmt, pLen, sentBytes);
	}
	else {
		EAPD_ERROR("qosmgmt appSocket not created\n");
	}
	return 0;
}

#if EAPD_WKSP_AUTO_CONFIG
int
qosmgmt_app_enabled(char *name)
{
	char value[128], comb[32],  prefix[8];
	char os_name[IFNAMSIZ];
	int unit;

	EAPD_INFO("qosmgmt_app_enabled...\n");
	memset(os_name, 0, sizeof(os_name));

	if (nvifname_to_osifname(name, os_name, sizeof(os_name)))
		return 0;
	if (wl_probe(os_name) ||
		wl_ioctl(os_name, WLC_GET_INSTANCE, &unit, sizeof(unit)))
		return 0;
	if (osifname_to_nvifname(name, prefix, sizeof(prefix)))
		return 0;

	strcat(prefix, "_");
	/* ignore if disabled */
	eapd_safe_get_conf(value, sizeof(value), strcat_r(prefix, "radio", comb));
	if (atoi(value) == 0) {
		EAPD_INFO("QOSMGMT:ignored interface %s. radio disabled\n", os_name);
		return 0;
	}

	/* ignore if BSS is disabled */
	eapd_safe_get_conf(value, sizeof(value), strcat_r(prefix, "bss_enabled", comb));
	if (atoi(value) == 0) {
		EAPD_INFO("QOSMGMT: ignored interface %s, %s is disabled \n", os_name, comb);
		return 0;
	}

	/* if come to here return enabled */
	EAPD_INFO("return enabled:%s\n", name);
	return 1;
}
#endif /* EAPD_WKSP_AUTO_CONFIG */

int
qosmgmt_app_handle_event(eapd_wksp_t *nwksp, uint8 *pData, int Len, char *from)
{
	uint32 type;
	eapd_qosmgmt_t *qosmgmt;
	eapd_cb_t *cb;
	bcm_event_t *dpkt = (bcm_event_t *) pData;
	wl_event_msg_t *event = &(dpkt->event);

	type = ntohl(event->event_type);
	if (!EAPD_WL_EVENT_TYPE_VALID(type)) {
		EAPD_ERROR("qosmgmt: unsupported event_type %u\n", type);
		return -1;
	}
	qosmgmt = &nwksp->qosmgmt;
	cb = qosmgmt->cb;
	while (cb) {
		if (isset(qosmgmt->bitvec, type) &&
			!strcmp(cb->ifname, from)) {

			/* prepend ifname,  we reserved IFNAMSIZ length already */
			pData -= IFNAMSIZ;
			Len += IFNAMSIZ;
			memcpy(pData, event->ifname, IFNAMSIZ);

			/* send to qosmgmt use cb->ifname */
			qosmgmt_app_sendup(nwksp, pData, Len, cb->ifname);
			break;
		}
		cb = cb->next;
	}

	return 0;
}
