/*
 * wbd_hld_demo is a sample application to demonstrate sending and receiving Higher Layer Data (HLD)
 * between wbd agents and wbd controller. An agent in the network can send the data to another
 * agent or to the controller. The controller can send the data to an agent. This application
 * makes use of the functions defined in the library libwbdhld.so. Other applications can also
 * link with the same library and make use of the functions called from this app. The purpose of
 * this application is to show how to call the library functions for sending and receiving data.
 *
 *   +------------------------------+           +----------------------------------+
 *   |                              |           |                                  |
 *   |               +----------+   |           |                                  |
 *   |               |Controller|   |           |                                  |
 *   |               +--------^-+   |           |                                  |
 *   | +--------+    Ctrl Port|     |           | +-------------+                  |
 *   | |wbd_hld +-------------+     |           | | Destination |        +-------+ |
 *   | |  (Tx)  |                   +-----------> | (Controller +-------->wbd_hld| |
 *   | |        +-------------+     | IEEE 1905 | |   or Agent) |wbd_hld |  (Rx) | |
 *   | +--------+   Agent Port|     |           | +-------------+  port  +-------+ |
 *   |               +--------v-+   |           |                                  |
 *   |               |  Agent   |   |           |                                  |
 *   |               +----------+   |           |                                  |
 *   |                              |           |                                  |
 *   |        Device-1 (Tx)         |           |         Device-2 (Rx)            |
 *   +------------------------------+           +----------------------------------+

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
 * $Id: wbd_hld.c 821275 2023-02-07 05:38:38Z $
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <ctype.h>
#include <bcmstdlib_s.h>
#include "wbd_hld_control.h"

#define HLD_MAX_BUF_SIZE	4096u  /* Maximum limit of buffer size */
#define HLD_ETHER_ADDR_STR_LEN	18u
#define IEEE1905_HEADER_LEN	22u  /* Ethernet frame Header Length(14 octets) +
				     * 1905.1 CMDU header Length (8 octets)
				     */

/* WBD HLD Hanlder Function Declarations */
static int wbd_hld_send(int argc, char *argv[]);
static int wbd_hld_recv(int argc, char *argv[]);

/* Print data in ASCII formatted output */
static void
wbd_hexdump_ascii(const char *title, const unsigned char *buf, unsigned int len)
{
	unsigned int i, llen, num_line = 0;
	const unsigned char *pos = buf;
	const unsigned int line_len = 16;

	printf("%s (len=%lu):\n", title, (unsigned long) len);

	while (len) {
		llen = len > line_len ? line_len : len;
		printf("    ");

		for (i = 0; i < llen; i++) {
			printf(" %02x", pos[i]);
		}
		for (i = llen; i < line_len; i++) {
			printf("   ");
		}
		printf("   ");

		for (i = 0; i < llen; i++) {
			if (isprint(pos[i])) {
				printf("%c", pos[i]);
			} else {
				printf("*");
			}
		}
		for (i = llen; i < line_len; i++) {
			printf(" ");
		}
		printf("\n");

		num_line++;

		if ((num_line % 10) == 0) {
			printf("\t\t\t\t\t\t\t\t\t\tLines = %u\n", num_line);
		}

		pos += llen;
		len -= llen;
	}
}

static void
wbd_hld_show_usage(char *prog_name)
{
	printf("%s : demo application to send / receive higher layer data between wbd agents and "
			"controller\n", prog_name);
	printf("\nUsage: %s <send | recv> <options>\n", prog_name);
	printf("\nsend - Sends higher layer data to the controller or another agent\n"
		"send <agent|controller> <destination ALMAC> <protocol> <payload> <payload_size>\n"
		"    First option indicates whether the payload should be sent by the controller "
		"or by the agent running on this device\n"
		"        Ex : %s send agent 02:90:4C:2C:CC:A7 254 \"test data 254\"  13\n"
		"        This will ask the agent to send the string \"test data 254\" to the "
		"ALMAC 02:90:4C:2C:CC:A7. The ALMAC could be that of another agent or "
		"the controller\n"
		"\nrecv - Receives higher layer data sent by the controller or another agent\n"
		"recv <agent|controller> <port number> <list of protocols>\n"
		"    Ex : %s recv controller 50266 251 252 254\n"
		"    This will register higher layer protocols 251, 252 and 254 with wbd and "
		"controller receive the data that is matching those protocols on port 50266\n",
		prog_name, prog_name);
}

/* Function to show how to send a higher layer data payload to another MAP entity */
static int
wbd_hld_send(int argc, char *argv[])
{
	int ret = 0;
	wbd_hld_sender_t sender;
	char dst_al_mac_str[HLD_ETHER_ADDR_STR_LEN];
	unsigned char protocol;
	unsigned int payload_length;
	unsigned char* payload = NULL;

	if (argc < 7) {
		printf("Wrong arguments for send command.\n");
		wbd_hld_show_usage(argv[0]);
		return -1;
	}

	/* This device could be running only the agent (in case of a repeater) or both controller
	   and agent (in case of root AP). This HLD can be sent by the controller or the agent.
	   argv[2] indicates who should send this HLD.
	 */
	if (!strcmp(argv[2], "controller")) {
		sender = WBD_HLD_CONTROLLER;
	} else if (!strcmp(argv[2], "agent")) {
		sender = WBD_HLD_AGENT;
	} else {
		printf("Incorrect sender \"%s\"\n", argv[2]);
		wbd_hld_show_usage(argv[0]);
		return -1;
	}

	/* argv[3] is the destination ALMAC. This could be the ALMAC of the controller or the ALMAC
	   of another Agent
	*/
	strlcpy(dst_al_mac_str, argv[3], sizeof(dst_al_mac_str));

	/* argv[4] is the Higher Layer Protocol. */
	protocol = atoi(argv[4]);

	/* argv[6] is length of the data to be sent */
	payload_length = atoi(argv[6]);

	/* Below length check is a limitation by the application due to its command line interface
	 * for passing the payload and not a limitation by the HLD library
	 */
	if ((!payload_length) || (payload_length > HLD_MAX_BUF_SIZE)) {
		printf("Payload length %u is zero or greater than the maximum allowed length %u\n",
			payload_length, HLD_MAX_BUF_SIZE);
		ret = -1;
		goto end;
	}

	/* argv[5] is actual data (payload) to be sent */
	payload = (unsigned char*)calloc(1, payload_length);
	if (!payload) {
		printf("calloc of %d bytes failed for payload\n", payload_length);
		ret = -1;
		goto end;
	}
	memcpy(payload, argv[5], payload_length);

	printf("Sending HLD to ALMAC %s via %s protocol = %d payload_len = %d payload = [%s]\n",
			dst_al_mac_str, argv[2], protocol, payload_length, payload);

	/* Call library function to send HLD to destination ALMAC */
	ret = hle_send_hld(sender, dst_al_mac_str, protocol, payload, payload_length);
	if (ret < 0) {
		printf("Error sending HLD. err=%d\n", ret);
		goto end;
	}

end:
	/* Free HLD payload */
	if (payload) {
		free(payload);
		payload = NULL;
	}
	return ret;
}

/* Function to keep listening on the receive port for any HLD. This function checks his
 * listen port every 1 second for any incoming data and sleeps
 */
static int
hld_recv_hld_hlpr(uint16 port)
{
	int ret = 0;
	unsigned char protocol = 0;
	char src_al_mac_str[HLD_ETHER_ADDR_STR_LEN] = {0};
	unsigned char ieee1905_header[IEEE1905_HEADER_LEN] = {0}, *payload = NULL;
	unsigned int ieee1905_header_length = 0, payload_length = 0;
	int sockfd = HLD_INVALID_SOCKET;

	/* Call library function to initialize the receive port. This is a one time job */
	sockfd = hld_recv_server_init(port);
	if (sockfd == HLD_INVALID_SOCKET) {
		printf("Failed to create Server socket on port = %d\n", port);
		ret = -1;
		goto end;
	}

	/* The while(1) loop will keep asking the library for data forever. If some other MAP
	 * entity has sent an HLD, then hle_recv_hld() function will give the HLD. Otherwise
	 * wait for sometime and call the function again.
	 */
	while (1) {
		/* Call library function to receive the HLD. If there is any data to be received,
		   then the function will allocate memory needed for the payload. The caller
		   needs to free that memory. The function passes back the payload, its length,
		   ALMAC of the MAP entity (sender), HLD protocol, header and header length. If
		   there was no data to be received, the function returns immediately and the
		   return value will be negative. In such case, sleep for one second and retry
		   read again.
		 */
		ret = hle_recv_hld(sockfd, &payload, &payload_length,
			(unsigned char*)src_al_mac_str, &protocol, ieee1905_header,
			&ieee1905_header_length);
		if (ret >= 0) {
			/* Some data is received. */
			printf("Higher Layer Data with protocol %u received from %s on port %d "
				"ieee905 header len %d payload len %d\n", protocol,
				src_al_mac_str, port, ieee1905_header_length, payload_length);
			wbd_hexdump_ascii("IEEE1905 Header", ieee1905_header,
				ieee1905_header_length);
			if (payload_length > 0) {
				wbd_hexdump_ascii("Payload", payload, payload_length);
			}

			/* payload is allocated from the library. We need to free it */
			if (payload) {
				free(payload);
				payload = NULL;
			}
		}
		/* Sleep for sometime before checking the port again for HLD */
		sleep(1);
	}

end:
	/* Cleanup - Free payload and close the sockets */
	if (payload) {
		free(payload);
		payload = NULL;
	}
	if (sockfd != HLD_INVALID_SOCKET) {
		close(sockfd);
		sockfd = HLD_INVALID_SOCKET;
	}
	return ret;
}

/* Function to show how to receive a higher layer data payload from another MAP entity */
static int
wbd_hld_recv(int argc, char *argv[])
{
	uint16 port, i;
	wbd_hld_receiver_t receiver;

	if (argc < 4) {
		printf("Wrong arguments for recv command.\n");
		wbd_hld_show_usage(argv[0]);
		return -1;
	}

	if (!strncmp(argv[2], "controller", sizeof("controller"))) {
		receiver = WBD_HLD_RCV_CONTROLLER;
	} else if (!strncmp(argv[2], "agent", sizeof("agent"))) {
		receiver = WBD_HLD_RCV_AGENT;
	} else {
		printf("Incorrect receiver \"%s\"\n", argv[2]);
		wbd_hld_show_usage(argv[0]);
		return -1;
	}

	/* argv[3] is port to receive the data. */
	port = atoi(argv[3]);

	/* argv[4] onwards are protocols this application is interested to receive.
	 * Register each protocol with wbd
	 */
	for (i = 4; i < argc; i++) {
		hle_register_protocol_recv(receiver, port, atoi(argv[i]));
	}

	printf("Receiving HLD via port %d\n", port);

	/* Call local helper function to receive HLD */
	hld_recv_hld_hlpr(port);

	return 0;
}

int
main(int argc, char *argv[])
{
	int ret = 0;

	if (argc < 2) {
		wbd_hld_show_usage(argv[0]);
		return -1;
	}

	if (!strcmp(argv[1], "send")) {
		ret = wbd_hld_send(argc, argv);
	} else if (!strcmp(argv[1], "recv")) {
		ret = wbd_hld_recv(argc, argv);
	} else {
		printf("Unknown command \"%s\"\n", argv[1]);
		wbd_hld_show_usage(argv[0]);
		ret = -1;
	}

	return ret;
}
