/*
 * Home Hotspot Manager - Radius Support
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
 * <<Broadcom-WL-IPTag/Proprietary:>>
 *
 * $Id: homehotspot_radius.c 875106 2026-06-25 01:28:28Z $
 */

/* This file includes Radius support for Home Hotspot Manager */

#include "homehotspot.h"
#include "homehotspot_radius.h"
#include "radius.h"
#include <shutils.h>
#include <md5.h>

#define RADIUS_TRIES	5
#define RADIUS_SLEEP	5	/* in seconds */
#define UNK_FILE_DESC  -1

void
hhs_sleep_ms(uint ms)
{
	usleep(1000*ms);
}

/* establish connection to radius server */
int
hhs_radius_open(hhs_wksp_t *hwksp, hhs_ssid_t *ssid)
{
	radius_acc_t *radius = &ssid->radius;
	int n, i;

	/*
	* Prevent a descriptor leak in case the connection was broken by
	* the server and some one tries to re-establish the connection
	* with the server.
	*/
	if (radius->wan != UNK_FILE_DESC) {
		HHSDBG("%s: close radius socket %d\n", ssid->interface, radius->wan);
		close(radius->wan);
		radius->wan = UNK_FILE_DESC;
	}

	/* Connect to server */
	if ((radius->wan = socket(radius->server.ss_family, SOCK_DGRAM, IPPROTO_UDP)) < 0) {
		HHSDBG("%s: Unable to create radius socket\n", ssid->interface);
		goto exit0;
	}

	/* Give the RADIUS server a little time in case it's on
	 * the WAN.  It could be opened on demand later, but it's
	 * good to get an open descriptor now if possible.
	 */
	for (i = 0; i < RADIUS_TRIES; i ++) {
		if (connect(radius->wan, (struct sockaddr *)&radius->server, sizeof(radius->server)) < 0) {
			HHSDBG("%s: Unable to connect radius socket %d\n", ssid->interface,
			       radius->wan);
			hhs_sleep_ms(RADIUS_SLEEP*1000);
			continue;
		}
		n = sizeof(radius->client);
		getsockname(radius->wan, (struct sockaddr *)&radius->client, (socklen_t *)&n);
		/* Send Radius Accounting ON Message */
		radius_forward(RADIUS_ACC_ON, RADIUS_ACC_TERM_NAS_REBOOT, ssid, 0);
		HHSDBG("%s: opened radius socket %d\n", ssid->interface, radius->wan);
		return 0;
	}

	/* It should never come to here - error! */
	close(radius->wan);
exit0:
	HHSDBG("%s: failed to open radius socket\n", ssid->interface);
	radius->wan = UNK_FILE_DESC;
	return errno;
}

/* close the connection to radius server */
void
hhs_radius_close(hhs_wksp_t *hwksp, hhs_ssid_t *ssid)
{
	radius_acc_t *radius = &ssid->radius;
	if (radius->wan != UNK_FILE_DESC) {
		/* Send Radius Accounting OFF Message */
		radius_forward(RADIUS_ACC_OFF, RADIUS_ACC_TERM_ADMIN_RESET, ssid, 0);
		HHSDBG("%s: close radius socket %d\n", ssid->interface, radius->wan);
		close(radius->wan);
		radius->wan = UNK_FILE_DESC;
	}
}

/* establish connection to radius server for each interface */
int
hhs_wksp_open_radius(hhs_wksp_t *hwksp)
{
	hhs_ssid_t *ssid;
	int i;

	for (i = 0; i < hwksp->nssid; i ++) {
		ssid = hwksp->ssid[i];
		assert(ssid);
		/* open connection to radius server */
		hhs_radius_open(hwksp, ssid);
	}
	return 0;
}

/* close connection to radius server for each interface */
void
hhs_wksp_close_radius(hhs_wksp_t *hwksp)
{
	hhs_ssid_t *ssid;
	int i;

	for (i = 0; i < hwksp->nssid; i ++) {
		ssid = hwksp->ssid[i];
		assert(ssid);
		hhs_radius_close(hwksp, ssid);
	}
}

void
hhs_wksp_select_radius(hhs_wksp_t *hwksp, fd_set *fdset, int *max_fd)
{
	radius_acc_t *radius;
	hhs_ssid_t *ssid;
	int i;

	for (i = 0; i < hwksp->nssid; i ++) {
		ssid = hwksp->ssid[i];
		radius = &ssid->radius;
		if (radius->wan != UNK_FILE_DESC) {
			FD_SET(radius->wan, fdset);
			if (radius->wan > *max_fd)
				*max_fd = radius->wan;
		}
	}
}
/* send radius packet to radius server */
int
hhs_radius_send_packet(hhs_ssid_t *ssid, radius_header_t *packet, int length)
{
	int ret;
	radius_acc_t *radius = &ssid->radius;
	HHSDBG("%s: sending packet to radius socket %d\n", ssid->interface, radius->wan);
	if ((ret = send(radius->wan, (char *)packet, length, 0)) < 0) {
		HHSDBG("%s: send error %d to radius socket %d\n", ssid->interface, errno, radius->wan);
		/* Try re-opening it once before giving up. */
		/* This could happen if the peer has been reset */
		if (errno == EBADF) {
			if (!hhs_radius_open(ssid->hwksp, ssid)) {
				HHSDBG("%s: resending packet to radius socket %d\n", ssid->interface,
				       radius->wan);
				ret = send(radius->wan, (char *)packet, length, 0);
				if (ret < 0)
					HHSDBG("%s: resend error %d to radius socket %d\n",
					       ssid->interface, errno, radius->wan);
			}
		}
	}
	return ret;
}

/* Add an attribute value pair */
static void
radius_add(radius_header_t *packet, unsigned char type, unsigned char *buf, unsigned char length)
{
	unsigned char *cur;

	if ((ntohs(packet->length) + 2 + length) <= RADIUS_MAX_LEN) {
		cur = (unsigned char *) packet + ntohs(packet->length);
		*cur++ = type;
		*cur++ = 2 + length;
		memcpy(cur, buf, length);
		packet->length = htons(ntohs(packet->length) + 2 + length);
	}
}

void
radius_dispatch(hhs_ssid_t *ssid, radius_header_t *response)
{
	int i, d, resp_len;
	hhs_sta_t *sta = NULL;
	radius_header_t *request = NULL;
	unsigned char saved_vector[16], digest[16];
	ssid->radius.packet_rcvd++;

	resp_len = ntohs(response->length);
	if (resp_len < RADIUS_HEADER_LEN || resp_len > RADIUS_MAX_LEN) {
		HHSDBG("%s: bad RADIUS accounting response length %d\n", ssid->interface, resp_len);
		return;
	}
	memcpy(saved_vector, response->vector, 16);
	if (ssid->request && (ssid->request->id == response->id)) {
		/* Common Accouting ON/OFF response */
		request = ssid->request;
	} else {
		for (i = 0; i < MAX_SUPPLICANTS && !request; i++) {
			for (sta = ssid->sta_hashed[i]; sta; sta = sta->next) {
				if (sta->acct.request && (sta->acct.request->id == response->id)) {
					HHSDBG("Sta: Response rcvd match for previous packet id %d\n",
						response->id);
					request = sta->acct.request;
					break;
				}
			}
		}
	}
	if (!request)
		return;

	/* RFC2866 Response Authenticator = MD5(code|id|len|ReqAuth|attrs|secret) */
	memcpy(response->vector, request->vector, 16);
	md5_key((unsigned char *)response, resp_len, (unsigned char *)ssid->radius.secret,
		strlen(ssid->radius.secret), digest);
	memcpy(response->vector, saved_vector, 16);
	for (d = 0, i = 0; i < 16; i++)
		d |= digest[i] ^ saved_vector[i];
	if (d) {
		HHSDBG("%s: RADIUS Response-Authenticator mismatch, dropping id %d\n",
			ssid->interface, response->id);
		return;
	}

	if (request == ssid->request)
		ssid->request = NULL;
	else if (sta)
		sta->acct.request = NULL;
	free(request);

	return;
}

void md5_key(unsigned char* text, int text_len, unsigned char *key,
	     int key_len, unsigned char*digest)
{
	MD5_CTX context;
	MD5Init(&context);
	MD5Update(&context, text, text_len);
	MD5Update(&context, key, key_len);
	MD5Final(digest, &context);
}

void
radius_packet_fill(radius_header_t *request, int type, int term, hhs_ssid_t *ssid, hhs_sta_t *sta)
{
	radius_acc_t *radius = &ssid->radius;
	char *mac_format_str = "%02x%02x%02x%02x%02x%02x";
	unsigned char buf[64];
	long val;

	/* Fill header */
	request->code = RADIUS_ACCOUNTING_REQUEST;
	request->id = radius->packet_id++;
	request->length = htons(RADIUS_HEADER_LEN);

	/* Fill Request Authenticator with Zeros */
	memset(request->vector, 0, 16);

	/* Fill attributes */

	/* MAC format string */
	if (ssid->mode == MODE_L2OGRE)
	{
		mac_format_str = "%02X-%02X-%02X-%02X-%02X-%02X";
	}

	/* Status Type */
	val = htonl(type);
	radius_add(request, RD_TP_ACCT_STATUS_TYPE, (unsigned char *) &val, sizeof(val));

	/* NAS IP Address */
	unsigned char *ip;
	int ipLength;
	struct sockaddr_in *sockaddr;
	struct sockaddr_in6 *sockaddr6;
	struct sockaddr_storage *sockaddrNas;
	sockaddrNas = &radius->client;

	if ( sockaddrNas->ss_family == AF_INET )
	{
		sockaddr = (struct sockaddr_in *)sockaddrNas;
		ip = (unsigned char *)&sockaddr->sin_addr.s_addr;
		ipLength = sizeof(sockaddr->sin_addr.s_addr);

		radius_add(request, RD_TP_NAS_IP_ADDRESS, ip, ipLength);
	}
	else if ( sockaddrNas->ss_family == AF_INET6 )
	{
		sockaddr6 = (struct sockaddr_in6 *)sockaddrNas;
		ip = (unsigned char *)&sockaddr6->sin6_addr.s6_addr;
		ipLength = sizeof(sockaddr6->sin6_addr.s6_addr);

		radius_add(request, RD_TP_NAS_IPv6_ADDRESS, ip, ipLength);
	}

	/* Called Station Id */
	if (ssid->mode == MODE_L2OGRE && strlen(radius->called_sta_id))
	{
		snprintf((char *)buf, sizeof(buf), "%.*s:%.*s",
			MAX_CALLED_STA_ID_LEN, radius->called_sta_id, DOT11_MAX_SSID_LEN, ssid->ssid);
	}
	else
	{
		snprintf((char *)buf, sizeof(buf), mac_format_str,
		         ((unsigned char *) &ssid->ea)[0], ((unsigned char *) &ssid->ea)[1],
		         ((unsigned char *) &ssid->ea)[2],
		         ((unsigned char *) &ssid->ea)[3], ((unsigned char *) &ssid->ea)[4],
		         ((unsigned char *) &ssid->ea)[5]);
	}
	radius_add(request, RD_TP_CALLED_STATION_ID, buf, strlen((char *)buf));

	/* NAS identifier */
	if (strlen(radius->nas_id))
		radius_add(request, RD_TP_NAS_IDENTIFIER, (unsigned char *)radius->nas_id,
		           strlen(radius->nas_id));
	else if (strlen(radius->called_sta_id)) {
		radius_add(request, RD_TP_NAS_IDENTIFIER, (unsigned char *) radius->called_sta_id,
		           strlen(radius->called_sta_id));
	}
	else {
		snprintf((char *)buf, sizeof(buf), mac_format_str,
		         ((unsigned char *) &ssid->ea)[0], ((unsigned char *) &ssid->ea)[1],
		         ((unsigned char *) &ssid->ea)[2],
		         ((unsigned char *) &ssid->ea)[3], ((unsigned char *) &ssid->ea)[4],
		         ((unsigned char *) &ssid->ea)[5]);
		radius_add(request, RD_TP_NAS_IDENTIFIER, buf, strlen((char *)buf));
	}

	if ((type == RADIUS_ACC_ON) || (type == RADIUS_ACC_OFF)) {
		/* Termination Cause */
		val = htonl(term);
		radius_add(request, RD_TP_ACCT_TERMINATE_CAUSE, (unsigned char *) &val, sizeof(val));

	} else if (sta) {

		/* Calling Station Id */
		snprintf((char *)buf, sizeof(buf), mac_format_str,
				 ((unsigned char *) &sta->ea)[0], ((unsigned char *) &sta->ea)[1],
				 ((unsigned char *) &sta->ea)[2],
				 ((unsigned char *) &sta->ea)[3], ((unsigned char *) &sta->ea)[4],
				 ((unsigned char *) &sta->ea)[5]);
		radius_add(request, RD_TP_CALLING_STATION_ID, buf, strlen((char *)buf));

		if (type == RADIUS_ACC_STOP) {
			/* Session Time */
			val = htonl(sta->sess_timer.value);
			radius_add(request, RD_TP_ACCT_SESSION_TIME, (unsigned char *) &val, sizeof(val));
			/* Termination Casue */
			val = htonl(term);
			radius_add(request, RD_TP_ACCT_TERMINATE_CAUSE, (unsigned char *) &val, sizeof(val));
		}

		if (type == RADIUS_ACC_UPDATE) {
			/* Session Time */
			val = htonl(sta->sess_timer.value);
			radius_add(request, RD_TP_ACCT_SESSION_TIME, (unsigned char *) &val, sizeof(val));
		}

		/* NAS Port */
		val = htonl((long) hhs_hash(&sta->ea));
		radius_add(request, RD_TP_NAS_PORT, (unsigned char *) &val, sizeof(val));

		/* NAS Port Type */
		val = htonl((long) radius->nas_type);
		radius_add(request, RD_TP_NAS_PORT_TYPE, (unsigned char *) &val, sizeof(val));

		/* Session ID */
		radius_add(request, RD_TP_ACCT_SESSION_ID, sta->acct.id, MAX_ACCT_ID_LEN);
	}

	/* Calculate HMAC-MD5 checksum with null signature */
	md5_key((unsigned char *) request, ntohs(request->length),
		radius->secret.data, radius->secret.length, request->vector);
}

void
radius_forward(int type, int term, hhs_ssid_t *ssid, hhs_sta_t *sta)
{
	radius_header_t *request;
	radius_acc_t *radius = &ssid->radius;
	char hostBuf[INET6_ADDRSTRLEN] = {0};

	if (!radius->nas_type)
		return;

	/* Allocate packet */
	if (!(request = malloc(RADIUS_MAX_LEN))) {
		perror("malloc");
		return;
	}

	/* Fill Packet */
	radius_packet_fill(request, type, term, ssid, sta);

	/* Send packet */
	if (hhs_radius_send_packet(ssid, request, ntohs(request->length)) < 0) {
		if (hhs_getAddr(&radius->server, hostBuf, sizeof(hostBuf)))
		{
			perror(hostBuf);
		}
		free(request);
		request = NULL;
	}

	if (sta) {
		/* Save original request packet */
		if (sta->acct.request) {
			HHSDBG("Sta: Error response not rcvd for previous packet id %d\n",
			       sta->acct.request->id);
			free(sta->acct.request);
		}
		sta->acct.request = request;
	} else {
		if (ssid->request) {
			HHSDBG("Error response not rcvd for previous packet %d\n",
			       sta->acct.request->id);
			free(ssid->request);
		}
		ssid->request = request;
	}
	ssid->radius.packet_sent++;
}

void
hhs_wksp_dispatch_radius(hhs_wksp_t *hwksp, fd_set *fdset)
{
	radius_acc_t *radius;
	hhs_ssid_t *ssid;
	uint8 *pkt;
	int i, len;

	pkt = hwksp->packet;
	len = sizeof(hwksp->packet);

	for (i = 0; i < hwksp->nssid; i ++) {
		ssid = hwksp->ssid[i];
		radius = &ssid->radius;
		if ((radius->wan != UNK_FILE_DESC) &&
		    FD_ISSET(radius->wan, fdset)) {
			if (recv(radius->wan, pkt, len, 0) <= 0) {
				HHSMSG("%s: recv radius error %d from socket %d\n",
				       ssid->interface, errno, radius->wan);
				continue; /* Skip this attempt */
			}
			HHSDBG("%s: recv radius packet from socket %d\n",
			       ssid->interface, radius->wan);
			radius_dispatch(ssid, (void *)pkt);
		}
	}
}
