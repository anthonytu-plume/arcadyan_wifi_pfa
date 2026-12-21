/*
 * WBD Higher Layer Data (HLD) library. Provides functions that can be used by other applications
 * for sending and receiving HLD across different MAP entities (MAP Controller / MAP Agents). Refer
 * to the sample application (wbd_hld.c in the same directory) that uses these functions for
 * sending and receiving HLD.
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
 * $Id: wbd_hld_control.c 821275 2023-02-07 05:38:38Z $
 */

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>
#include <unistd.h>
#include <fcntl.h>
#include <security_ipc.h>
#include <bcmutils.h>
#include <arpa/inet.h>
#include "wbd_hld_control.h"
#include <json.h>

#define HLD_MAC_ADDR_LEN	6u
#define JSON_TAG_CMD		"Cmd"
#define	JSON_TAG_PROTOCOL	"protocol"
#define	JSON_TAG_PORT		"port"

/* Information of the HLD command */
typedef struct wbd_hld_proto {
	uint16 port;
	uint8 protocol;
} wbd_hld_proto_t;

/* Change below HLD_DBG value to 1 to enable debug prints */
#define HLD_DBG 0

#if HLD_DBG
#define WBD_HLD_DBG(fmt, arg...) do { \
	printf("%s:%d : " fmt, __FUNCTION__, __LINE__, ##arg); \
} while (0)
#else
#define WBD_HLD_DBG(fmt, arg...)
#endif

/* Data structure for sending an HLD */
typedef struct wbd_higher_layer_data_send {
	uint32 tag;		/* HLD tag. Its value must be I5_API_CMD_HLE_SEND_HL_DATA (44)
				 * in little endian format
				 */
	uint32 length;		/* Length : Total Length of all the fields in this structure,
				 * which is =  4 (tag) + 4 (length) + 6 (dst_al_mac) + 1 (protocol)
				 * + payload length (variable) in little endian format.
				 */
	uint8 dst_al_mac[HLD_MAC_ADDR_LEN]; /* HLD receiver's ALMAC address */
	uint8 protocol;		/* Higher Layer Protocol of HLD */
	uint8* payload;		/* HLD payload to be sent */
} __attribute__ ((__packed__)) wbd_higher_layer_data_send_t;

/* Data structure for receiving an HLD */
typedef struct wbd_higher_layer_data_recv {
	uint32 tag;		/* HLD tag. Its value will be I5_API_CMD_HLE_SEND_HL_DATA (44)
				 * in little endian format
				 */
	uint32 length;		/* Length : Total Length of all the fields of this structure,
				 * which is = 4 (tag) + 4 (length) + 6 (src_al_mac) + 1 (protocol)
				 * + 1 (ieee1905_header_length) + 22 (*ieee1905_header) + paylaod
				 * length (variable), in little endian format
				 */
	uint8 src_al_mac[HLD_MAC_ADDR_LEN]; /* ALMAC address of sender of HLD */
	uint8 protocol;		/* Higher Layer Protocol of HLD */
	uint8 ieee1905_header_length;	/* Length of IEEE1905 header, typically 22, which is equal
					 * to Ethernet frame header length (14) + 1905.1 CMDU
					 * header length (8)
					 */
	uint8* ieee1905_header;	/* Contains the whole Ethernet frame header (14 bytes) and 1905.1
				 * CMDU header (8 bytes)
				 */
	uint8* payload;		/* HLD payload received */
} __attribute__ ((__packed__)) wbd_higher_layer_data_recv_t;

/* Convert Ethernet address string representation to binary data */
int
wbd_ether_atoe(const char *a, struct ether_addr *n)
{
	char *c = NULL;
	int i = 0;

	bzero(n, ETHER_ADDR_LEN);
	for (;;) {
		n->octet[i++] = (uint8)strtoul(a, &c, 16);
		if (!*c++ || i == ETHER_ADDR_LEN)
			break;
		a = c;
	}
	return (i == ETHER_ADDR_LEN);
}

/* Convert binary data to Ethernet address string representation */
char *
wbd_ether_etoa(const unsigned char *e, char *a)
{
	char *c = a;
	int i;

	for (i = 0; i < ETHER_ADDR_LEN; i++) {
		if (i)
			*c++ = ':';
		c += sprintf(c, "%02X", e[i] & 0xff);
	}
	return a;
}

/* Read an expected length of data from socket */
static int
hle_sock_recvdata(int childfd, unsigned char *read_buf, unsigned int buf_length)
{
	int ret = 0, nbytes = 0;
	unsigned int totalread = 0;
	struct timeval tv;
	fd_set ReadFDs, ExceptFDs;

	WBD_HLD_DBG("Going to read %d bytes of data on sockfd %d\n", buf_length, childfd);

	/* Loop till expected length is fully read */
	while (totalread < (buf_length)) {
		FD_ZERO(&ReadFDs);
		FD_ZERO(&ExceptFDs);
		FD_SET(childfd, &ReadFDs);
		FD_SET(childfd, &ExceptFDs);

		/* Do not wait for data. Return immediately if data is not available */
		tv.tv_sec = 2;
		tv.tv_usec = 0;

		/* check if data is available on the socket */
		if ((ret = select(childfd + 1, &ReadFDs, NULL, &ExceptFDs, &tv)) <= 0) {
			WBD_HLD_DBG("select() returned %d on sockfd %d. Error (%s)\n", ret, childfd,
					strerror(errno));
			ret = -1;
			goto end;
		}

		/* Data is available. Read it */
		nbytes = read(childfd, &(read_buf[totalread]), (buf_length - totalread));
		if (nbytes < 0) {
			WBD_HLD_DBG("read() failed on sockfd %d nbytes %d. Error (%s)\n", childfd,
					nbytes, strerror(errno));
			ret = -1;
			goto end;

		} else if (nbytes == 0) {
			WBD_HLD_DBG("Closing sockfd[%d]\n", childfd);
			break;
		}

		totalread += nbytes;
		WBD_HLD_DBG("Read %d bytes on sockfd %d. %d/%d bytes read so far. Remaining %d\n",
				nbytes, childfd, totalread, buf_length, buf_length - totalread);
	}
	ret = totalread;
end:
	return ret;
}

/* Receive HLD from WBD */
static int
hle_recv_hld_data(int childfd, unsigned char *out_src_al_mac_str, unsigned char *out_protocol,
	unsigned char *out_ieee1905_header, unsigned int *out_ieee1905_header_len,
	unsigned char **out_payload, unsigned int *out_payload_len)
{
	int ret = 0;
	unsigned int payload_length = 0, payload_offset = 0, hld_header_buf_len;
	unsigned char *read_buf = NULL;
	wbd_higher_layer_data_recv_t *hl_data = NULL;
	unsigned int rcv_length = 0, totalread = 0;
	unsigned char *hld_header_buf = NULL;

	/* We will read the HLD in chunks. This is because we don't know how much data is sent from
	 * the other MAP entity. So, we will read the header first, which will have the payload
	 * length. Based on that we can read the rest.
	 *
	 * First Pass : Read the fixed part of HLD receive structure (upto ieee1905_header).
	 */
	hld_header_buf_len = OFFSETOF(wbd_higher_layer_data_recv_t, ieee1905_header);
	hld_header_buf = (unsigned char *)calloc(1, hld_header_buf_len);
	if (!hld_header_buf) {
		WBD_HLD_DBG("calloc of %d bytes failed for hld_header_buf\n", hld_header_buf_len);
		goto error;
	}

	ret = hle_sock_recvdata(childfd, hld_header_buf, hld_header_buf_len);
	if (ret == -1) {
		WBD_HLD_DBG("Error reading HLD header from sockfd %d\n", childfd);
		goto error;
	}
	totalread = ret;

	/* Get the full data length from header buffer, skipping first 4 bytes of tag */
	if (totalread >= hld_header_buf_len) {
		memcpy(&rcv_length, hld_header_buf + OFFSETOF(wbd_higher_layer_data_recv_t, length),
				sizeof(rcv_length));
		WBD_HLD_DBG("Read %u bytes header. Full data length is %u bytes\n", totalread,
				rcv_length);
	} else {
		WBD_HLD_DBG("Error: Couldn't read %u bytes of header. Only %u bytes available in "
				"sockfd %d\n", hld_header_buf_len, totalread, childfd);
		goto error;
	}

	/* If full data length is less than header size, it's an error */
	if (rcv_length < hld_header_buf_len) {
		WBD_HLD_DBG("Error: Full data length %u is less than header length %u.\n",
				rcv_length, hld_header_buf_len);
		goto error;
	}
	hl_data = (wbd_higher_layer_data_recv_t *)hld_header_buf;

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Warray-bounds"
	/* Cap against IEEE1905_HEADER_LEN too, since that's the caller's actual buffer size */
	if ((hl_data->ieee1905_header_length <= 0) ||
			(hl_data->ieee1905_header_length > IEEE1905_HEADER_LEN) ||
			(hl_data->ieee1905_header_length > hl_data->length)) {
		WBD_HLD_DBG("Error : IEEE1905 header length %u is less than 0 or greater than "
				"IEEE1905_HEADER_LEN or total bytes available to read %u\n",
				hl_data->ieee1905_header_length, hl_data->length);
		goto error;
	}

	/* Parse the HLD header and extract the fields */
	wbd_ether_etoa((unsigned char *)hl_data->src_al_mac, (char *)out_src_al_mac_str);
	*out_protocol = hl_data->protocol;
	*out_ieee1905_header_len = hl_data->ieee1905_header_length;

	/* Payload starts after the IEEE1905 header. Calculate the offset */
	payload_offset = hld_header_buf_len + hl_data->ieee1905_header_length;
	payload_length = rcv_length - payload_offset;

	WBD_HLD_DBG("HLD Header. Source ALMAC: (%s), protocol: %d, IEEE1905 header len : %d "
			"HLD len : %d\n", out_src_al_mac_str, hl_data->protocol,
			hl_data->ieee1905_header_length, payload_length);

	if ((payload_length <= 0) || (payload_length > hl_data->length)) {
		WBD_HLD_DBG("HLD payload length %u is less than 0 or greater than total available "
				"bytes to read %u\n ", payload_length, hl_data->length);
		goto error;
	}

	/* Second Pass : Read next ieee1905_header_length bytes, which will have IEEE 1905 header */
	ret = hle_sock_recvdata(childfd, out_ieee1905_header, hl_data->ieee1905_header_length);
	if (ret == -1) {
		WBD_HLD_DBG("Error reading IEEE1905 header from sockfd %d\n", childfd);
		goto error;
	}

#pragma GCC diagnostic pop
	/* Allocate buffer to read the actual payload */
	read_buf = (unsigned char *)calloc(1, payload_length);
	if (!read_buf) {
		WBD_HLD_DBG("calloc of %d bytes failed for payload\n", payload_length);
		goto error;
	}

	/* Third Pass : Read the next payload_length bytes, which will be the actual HLD payload */
	ret = hle_sock_recvdata(childfd, read_buf, payload_length);
	if (ret == -1) {
		WBD_HLD_DBG("Error reading HLD payload from sockfd %d\n", childfd);
		goto error;
	}

	*out_payload_len = payload_length;
	*out_payload = read_buf;
	ret = 0;
	goto end;

error:
	/* In error case, free the allocated payload buffer as well. In success case, the caller "
	 * has to free it
	 */
	ret = -1;
	if (read_buf) {
		free(read_buf);
		read_buf = NULL;
	}

end:
	/* Free other locally allocated buffers */
	if (hld_header_buf) {
		free(hld_header_buf);
		hld_header_buf = NULL;
	}
	return ret;
}

/* Receive HLD from WBD. An application can call this function in a loop to receive multiple HLDs
 * sent at different time
 */
int
hle_recv_hld(int sockfd, unsigned char **out_payload, unsigned int *out_payload_len,
	unsigned char *out_src_al_mac_str, unsigned char *out_protocol,
	unsigned char *out_ieee1905_header, unsigned int *out_ieee1905_header_len)
{
	int childfd = HLD_INVALID_SOCKET, ret = 0;
	long arg;
	socklen_t clientlen;
	struct sockaddr_in clientaddr;
	struct timeval tv;
	fd_set ReadFDs, ExceptFDs;

	FD_ZERO(&ReadFDs);
	FD_ZERO(&ExceptFDs);
	FD_SET(sockfd, &ReadFDs);
	FD_SET(sockfd, &ExceptFDs);

	/* Do not wait on the socket for data. Return immediately if data is not available */
	tv.tv_sec = 2;
	tv.tv_usec = 0;

	/* validate the sockfd and out_ieee1905_header */
	if ((sockfd == HLD_INVALID_SOCKET) || (!out_ieee1905_header)) {
		WBD_HLD_DBG("sockfd %d is invalid or ieee1905_header buffer %p is null\n", sockfd,
				out_ieee1905_header);
		ret = -1;
		goto end;
	}

	/* check if HLD is available on the sockets */
	if ((ret = select(sockfd+1, &ReadFDs, NULL, &ExceptFDs, &tv)) <= 0) {
		WBD_HLD_DBG("select() returned %d on sockfd %d. Error (%s)\n", ret, sockfd,
				strerror(errno));
		ret = HLD_INVALID_SOCKET;
		goto end;
	}

	/* Accept the connection from WBD */
	clientlen = sizeof(clientaddr);
	if ((childfd = accept(sockfd, (struct sockaddr *)&clientaddr, &clientlen)) < 0) {
		WBD_HLD_DBG("accept() failed on sockfd %d. Error (%s)\n", sockfd, strerror(errno));
		ret = -1;
		goto end;
	}

	/* Set nonblock on the socket so we can timeout */
	if ((arg = fcntl(childfd, F_GETFL, NULL)) < 0 ||
		fcntl(childfd, F_SETFL, arg | O_NONBLOCK) < 0) {
		WBD_HLD_DBG("fcntl() failed on childfd %d. Error (%s)\n", childfd, strerror(errno));
		ret = -1;
		goto end;
	}

	/* Finally receive HLD from WBD. */
	ret = hle_recv_hld_data(childfd, out_src_al_mac_str, out_protocol, out_ieee1905_header,
			out_ieee1905_header_len, out_payload, out_payload_len);

end:
	if (childfd != HLD_INVALID_SOCKET) {
		close(childfd);
		childfd = HLD_INVALID_SOCKET;
	}
	return ret;
}

/* Initialize server socket with WBD for receiving HLD and create socket file descriptor (sockfd).
 * An application must call this function only once
 */
int
hld_recv_server_init(uint16 port)
{
	int sockfd = HLD_INVALID_SOCKET, optval = 1, ret = 0;
	struct sockaddr_in sockaddr;

	bzero(&sockaddr, sizeof(sockaddr));
	sockaddr.sin_family = AF_INET;
	sockaddr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	sockaddr.sin_port = htons(port);

	/* Open a TCP Socket */
	if ((sockfd = socket(AF_INET, SOCK_STREAM, 0)) == -1) {
		WBD_HLD_DBG("socket() failed for port %d. Error (%s)\n", port, strerror(errno));
		ret = HLD_INVALID_SOCKET;
		goto end;
	}

	/* Set Socket options */
	if (setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &optval, sizeof(optval)) < 0) {
		WBD_HLD_DBG("setsockopt() failed for loopback socket. port %d sockfd %d. "
				"Error (%s)\n", port, sockfd, strerror(errno));
		ret = HLD_INVALID_SOCKET;
		goto end;
	}

	/* bind socket and assign it a local address */
	if (bind(sockfd, (struct sockaddr *) &sockaddr, sizeof(sockaddr)) < 0) {
		WBD_HLD_DBG("bind() to socket failed. port %d sockfd %d. Error (%s)\n", port,
				sockfd, strerror(errno));
		ret = HLD_INVALID_SOCKET;
		goto end;
	}

	/* listen for connections on a socket */
	if (listen(sockfd, 10) < 0) {
		WBD_HLD_DBG("listen() on socket failed. port %d sockfd %d. Error (%s)\n", port,
				sockfd, strerror(errno));
		ret = HLD_INVALID_SOCKET;
		goto end;
	}

	WBD_HLD_DBG("Initialized server socket %d for receiving HLD on port %d\n", sockfd, port);
	ret = sockfd;
	return ret;

end:
	if (sockfd != HLD_INVALID_SOCKET) {
		close(sockfd);
		sockfd = HLD_INVALID_SOCKET;
	}
	return ret;
}

/* Send HLD via WBD to another MAP entity. */
static int
hle_send_hld_data(int sockfd, unsigned char *data, int data_len)
{
	int nret = 0, ret = 0;
	unsigned int totalsize = data_len, totalsent = 0;

	/* Loop till all the data sent */
	while (totalsent < totalsize) {
		fd_set WriteFDs;
		struct timeval tv;
		FD_ZERO(&WriteFDs);
		FD_SET(sockfd, &WriteFDs);

		tv.tv_sec = 2;
		tv.tv_usec = 0;

		/* Select on sockfd */
		if ((ret = select(sockfd+1, NULL, &WriteFDs, NULL, &tv)) <= 0) {
			WBD_HLD_DBG("select() returned %d on sockfd %d. Error (%s)\n", ret,
					sockfd + 1, strerror(errno));
			ret = -1;
			goto end;
		}

		/* Send HLD to socket */
		nret = send(sockfd, &(data[totalsent]), data_len, 0);
		if (nret < 0) {
			WBD_HLD_DBG("send() failed on sockfd %d. Error (%s)\n", sockfd,
					strerror(errno));
			ret = -1;
			goto end;
		}

		/* Full data might not be sent. Offset to the remaining data and continue */
		totalsent += nret;
		data_len -= nret;
		WBD_HLD_DBG("Sent %d bytes on sockfd %d. %d/%d bytes sent so far. Remaining %d\n",
			nret, sockfd, totalsent, totalsize, data_len);
		nret = 0;
	}
	return totalsent;
end:
	return ret;

}

/* connect to WBD to send HLD to other MAP entity */
static int
wbd_hld_connect_to_server(int port)
{
	int sockfd = HLD_INVALID_SOCKET, res, valopt, ret = 0;
	struct sockaddr_in server_addr;
	struct timeval tv;
	fd_set writefds;
	long arg;
	socklen_t lon;

	/* Create a TCP Socket */
	if ((sockfd = socket(AF_INET, SOCK_STREAM, 0)) == -1) {
		WBD_HLD_DBG("socket() failed for port %d. Error (%s)\n", port, strerror(errno));
		ret = HLD_INVALID_SOCKET;
		goto end;
	}

	/* Set nonblock on the socket so we can timeout */
	if ((arg = fcntl(sockfd, F_GETFL, NULL)) < 0 ||
			fcntl(sockfd, F_SETFL, arg | O_NONBLOCK) < 0) {
		WBD_HLD_DBG("fcntl() failed for port %d. Error (%s)\n", port, strerror(errno));
		ret = HLD_INVALID_SOCKET;
		goto end;
	}
	server_addr.sin_family = AF_INET;
	server_addr.sin_port = htons(port);
	server_addr.sin_addr.s_addr = inet_addr("127.0.0.1");

	/* Connect to the server */
	res = connect(sockfd, (struct sockaddr*)&server_addr, sizeof(struct sockaddr));
	if (res < 0) {
		if (errno == EINPROGRESS) {
			tv.tv_sec = 2;
			tv.tv_usec = 0;
			FD_ZERO(&writefds);
			FD_SET(sockfd, &writefds);

			if (select(sockfd+1, NULL, &writefds, NULL, &tv) > 0) {
				lon = sizeof(int);
				getsockopt(sockfd, SOL_SOCKET, SO_ERROR, (void*)(&valopt), &lon);
				if (valopt) {
					WBD_HLD_DBG("getsockopt() failed for port %d valopt=%d. "
							"Error (%s)\n", port, valopt,
							strerror(errno));
					ret = HLD_INVALID_SOCKET;
					goto end;
				}
			} else {
				WBD_HLD_DBG("select() failed on sockfd %d port %d. Error (%s)\n",
					sockfd, port, strerror(errno));
				ret = HLD_INVALID_SOCKET;
				goto end;
			}
		} else {
			WBD_HLD_DBG("connect() failed for port=%d. Error (%s)\n", port,
					strerror(errno));
			ret = HLD_INVALID_SOCKET;
			goto end;
		}
	}
	ret = sockfd;
	return ret;
end:
	if (sockfd != HLD_INVALID_SOCKET) {
		close(sockfd);
		sockfd = HLD_INVALID_SOCKET;
	}
	return ret;
}

/* Send HLD to a another MAP entity in the network via WBD */
int
hle_send_hld(wbd_hld_sender_t sender, char *in_dst_al_mac_str, unsigned char in_protocol,
	unsigned char *in_payload, unsigned int in_payload_length)
{
	int sockfd = HLD_INVALID_SOCKET, ret = 0;
	struct ether_addr dst_al_mac;
	unsigned int data_len = 0, payload_offset = 0, port = 0;
	unsigned char *data = NULL;
	wbd_higher_layer_data_send_t *hl_data = NULL;

	/* validate the destination MAC and payload */
	if ((!in_dst_al_mac_str) || (!in_payload)) {
		WBD_HLD_DBG("Error. Destination ALMAC %p or payload %p is NULL\n",
				in_dst_al_mac_str, in_payload);
		ret = -1;
		goto end;
	}

	/* Allocate buffer for sending header + payload */
	payload_offset = OFFSETOF(wbd_higher_layer_data_send_t, payload);
	data_len = payload_offset + in_payload_length;
	data = (unsigned char*)calloc(1, data_len);
	if (!data) {
		WBD_HLD_DBG("calloc of %d bytes failed for data\n", data_len);
		ret = -1;
		goto end;
	}

	/* Depending on the sender, choose the correct port to send data */
	if (sender == WBD_HLD_CONTROLLER) {
		port = EAPD_WKSP_WBD_CTRLCLI_PORT;
	} else if (sender == WBD_HLD_AGENT) {
		port = EAPD_WKSP_WBD_AGENTCLI_PORT;
	} else {
		ret = -1;
		goto end;
	}

	/* Fill the header and payload into data */
	hl_data = (wbd_higher_layer_data_send_t*)data;

	/* Fill HLD tag. Its value must be I5_API_CMD_HLE_SEND_HL_DATA (44) */
	hl_data->tag = 44;

	/* Length : Total Length of header + payload */
	hl_data->length = data_len;

	/* Convert the string MAC address to Ethernet structure */
	if (!wbd_ether_atoe(in_dst_al_mac_str, &dst_al_mac)) {
		WBD_HLD_DBG("Invalid destination ALMAC (%s)\n", in_dst_al_mac_str);
		ret = -1;
		goto end;
	}

	/* Destination ALMAC Address */
	eacopy((unsigned char *)&dst_al_mac, hl_data->dst_al_mac);

	/* Higher Layer Protocol id */
	hl_data->protocol = in_protocol;

	/* Copy actual payload */
	if (in_payload_length > 0) {
		memcpy(&data[payload_offset], in_payload, in_payload_length);
	}

	/* connect to WBD for sending HLD */
	sockfd = wbd_hld_connect_to_server(port);
	if (sockfd == HLD_INVALID_SOCKET) {
		WBD_HLD_DBG("Failed to connect to WBD server. portno %d\n", port);
		ret = -1;
		goto end;
	}

	/* Send HLD via WBD to the other MAP entity */
	ret = hle_send_hld_data(sockfd, data, data_len);

end:
	/* Free data & close the socket */
	if (data) {
		free(data);
	}
	if (sockfd != HLD_INVALID_SOCKET) {
		close(sockfd);
		sockfd = HLD_INVALID_SOCKET;
	}
	return ret;
}

/* WBD HLD TCP Client */
static int
wbd_hld_send_data(char *hlddata, uint16 portno)
{
	int ret = 0;
	int sockfd = HLD_INVALID_SOCKET;

	/* Connect to the server */
	sockfd = wbd_hld_connect_to_server(portno);
	if (sockfd == HLD_INVALID_SOCKET) {
		WBD_HLD_DBG("Failed to connect to WBD TCP server portno[%d]\n", portno);
		return -1;
	}

	/* Send the data */
	if (hle_send_hld_data(sockfd, (unsigned char *)hlddata, strlen(hlddata)+1) <= 0) {;
		ret = -1;
		WBD_HLD_DBG("Failed to send data to WBD server. portno[%d]\n", portno);
		goto end;
	}
end:
	if (sockfd != HLD_INVALID_SOCKET) {
		close(sockfd);
		sockfd = HLD_INVALID_SOCKET;
	}
	return ret;
}

/* Gets the JSON string from JSON object and retruns the strrdup string */
static char*
hld_json_get_jsonstring_fm_object(json_object **object, bool free_object)
{
	char* data = NULL;
	const char* strdata = NULL;

	strdata = json_object_to_json_string(*object);

	if (strdata) {
		data = strdup(strdata);
	}
	if (free_object)
		json_object_put(*object);

	return data;
}

/* Registered the received port and protocol for HLE */
int hle_register_protocol_recv(wbd_hld_receiver_t receiver, uint16 port, uint8 protocol)
{
	int ret = 0;
	wbd_hld_proto_t hlddata;
	char *data = NULL;
	json_object *object;

	bzero(&hlddata, sizeof(hlddata));
	hlddata.protocol = protocol;
	hlddata.port = port;
	object = json_object_new_object();

	json_object_object_add(object, JSON_TAG_CMD, json_object_new_string("hld"));
	json_object_object_add(object, JSON_TAG_PROTOCOL, json_object_new_int(hlddata.protocol));
	json_object_object_add(object, JSON_TAG_PORT, json_object_new_int(hlddata.port));

	data = hld_json_get_jsonstring_fm_object(&object, TRUE);
	if (data) {
		/* Depending on the Receiver, choose the correct port to Receive data */
		if (receiver == WBD_HLD_RCV_CONTROLLER) {
			ret = wbd_hld_send_data(data, EAPD_WKSP_WBD_TCP_MASTERCLI_PORT);
		} else if (receiver == WBD_HLD_RCV_AGENT) {
			ret = wbd_hld_send_data(data, EAPD_WKSP_WBD_TCP_SLAVECLI_PORT);
		} else {
			ret = -1;
		}
		free(data);
	}
	return ret;
}
