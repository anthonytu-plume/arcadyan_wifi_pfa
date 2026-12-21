/*
 * WBD socket utility for both client and server (Linux)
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
 * $Id: wbd_sock_utility.c 877558 2026-08-18 12:50:30Z $
 */
#include <fcntl.h>

#include "wbd.h"
#include "wbd_sock_utility.h"
#include "wbd_shared.h"

/* Closes the socket */
void
wbd_close_socket(int *sockfd)
{
	if (*sockfd == INVALID_SOCKET)
		return;

	close(*sockfd);
	*sockfd = INVALID_SOCKET;
}

/* Connects to the server given the IP address and port number */
int
wbd_connect_to_server(char* straddrs, unsigned int nport)
{
	struct sockaddr_in server_addr;
	int res, valopt;
	long arg;
	fd_set readfds;
	struct timeval tv;
	socklen_t lon;
	int sockfd;
	WBD_ENTER();

	sockfd = INVALID_SOCKET;
	bzero(&server_addr, sizeof(server_addr));

	if ((sockfd = socket(AF_INET, SOCK_STREAM, 0)) == -1) {
		WBD_ERROR("Socket call failed for ip[%s] port=%d Error[%s]\n", straddrs,
			nport, strerror(errno));
		goto error;
	}

	/* Set nonblock on the socket so we can timeout */
	if ((arg = fcntl(sockfd, F_GETFL, NULL)) < 0 ||
		fcntl(sockfd, F_SETFL, arg | O_NONBLOCK) < 0) {
			WBD_ERROR("fcntl call failed for ip[%s] port=%d Error[%s]\n",
				straddrs, nport, strerror(errno));
			goto error;
	}
	server_addr.sin_family = AF_INET;
	server_addr.sin_port = htons(nport);
	server_addr.sin_addr.s_addr = inet_addr(straddrs);

	res = connect(sockfd, (struct sockaddr*)&server_addr, sizeof(struct sockaddr));
	if (res < 0) {
		if (errno == EINPROGRESS) {
			tv.tv_sec = WBD_TM_SOCKET;
			tv.tv_usec = 0;
			FD_ZERO(&readfds);
			FD_SET(sockfd, &readfds);
			if (select(sockfd+1, NULL, &readfds, NULL, &tv) > 0) {
				lon = sizeof(int);
				getsockopt(sockfd, SOL_SOCKET, SO_ERROR,
					(void*)(&valopt), &lon);
				if (valopt) {
					WBD_ERROR("getsockopt call failed for ip[%s] port=%d. "
						"valopt=%d Error[%s]\n", straddrs, nport,
						valopt, strerror(valopt));
					goto error;
				}
			} else {
				WBD_ERROR("Select timeout/error for ip[%s] port=%d Error[%s]\n",
					straddrs, nport, strerror(errno));
				goto error;
			}
		} else {
			WBD_ERROR("Connect failed For ip[%s] port=%d. Error[%s]\n",
				straddrs, nport, strerror(errno));
			goto error;
		}
	}
	WBD_DEBUG("Connect Successfull: ip[%s] port=%d sockfd=%d\n", straddrs, nport, sockfd);

	WBD_EXIT();
	return sockfd;

	/* Error Handling */
error:
	if (sockfd != INVALID_SOCKET)
		wbd_close_socket(&sockfd);
	WBD_EXIT();
	return INVALID_SOCKET;
}

/* Sends the data to socket */
unsigned int
wbd_socket_send_data(int sockfd, char *data, unsigned int len)
{
	int ret = 0, nret = 0;
	unsigned int totalsize = len, totalsent = 0;
	WBD_ENTER();

	/* Loop till all the data sent */
	while (totalsent < totalsize) {
		fd_set WriteFDs;
		struct timeval tv;

		FD_ZERO(&WriteFDs);

		if (sockfd == INVALID_SOCKET) {
			WBD_ERROR("Invalid socket. sockfd=%d\n", sockfd);
			goto error;
		}

		FD_SET(sockfd, &WriteFDs);

		tv.tv_sec = WBD_TM_SOCKET;
		tv.tv_usec = 0;
		if ((ret = select(sockfd+1, NULL, &WriteFDs, NULL, &tv)) > 0) {
			if (FD_ISSET(sockfd, &WriteFDs)) {
				;
			} else {
				WBD_ERROR("Exception occured. sockfd=%d\n", sockfd);
				goto error;
			}
		} else {
			if (ret == 0) {
				WBD_WARNING("Select timeout after %d sec. sockfd=%d\n",
						WBD_TM_SOCKET, sockfd);
			} else {
				WBD_ERROR("Send error [%s]. sockfd=%d\n", strerror(errno), sockfd);
			}
			goto error;
		}

		nret = send(sockfd, &(data[totalsent]), len, 0);
		if (nret < 0) {
			WBD_ERROR("Send failed [%s]. sockfd=%d\n", strerror(errno), sockfd);
			goto error;
		}
		totalsent += nret;
		len -= nret;
		nret = 0;
	}

	WBD_DEBUG("Send %d bytes of %d. sockfd=%d\n", totalsent, len, sockfd);
	WBD_EXIT();
	return totalsent;
error:
	WBD_EXIT();
	return 0;
}

/* to recieve data till the null character. caller should free the memory */
int
wbd_socket_recv_data(int sockfd, char **data)
{
	unsigned int totalread = 0, cursize = 0;
	int nbytes = 0;
	struct timeval tv;
	fd_set ReadFDs, ExceptFDs;
	char *buffer = NULL;
	int ret = 0;
	WBD_ENTER();

	/* Read till the null character or error */
	while (1) {
		FD_ZERO(&ReadFDs);
		FD_ZERO(&ExceptFDs);
		FD_SET(sockfd, &ReadFDs);
		FD_SET(sockfd, &ExceptFDs);
		tv.tv_sec = WBD_TM_SOCKET;
		tv.tv_usec = 0;

		/* Allocate memory for the buffer */
		if (totalread >= cursize) {
			char *tmp;

			cursize += MAX_READ_BUFFER;
			tmp = (char*)realloc(buffer, cursize);
			if (tmp == NULL) {
				WBD_ERROR("Failed to allocate memory for read. sockfd=%d.\n",
						sockfd);
				goto error;
			}
			buffer = tmp;
		}
		if ((ret = select(sockfd+1, &ReadFDs, NULL, &ExceptFDs, &tv)) > 0) {
			if (FD_ISSET(sockfd, &ReadFDs)) {
				/* fprintf(stdout, "SOCKET : Data is ready to read\n"); */;
			} else {
				WBD_ERROR("Exception occured. sockfd=%d\n", sockfd);
				goto error;
			}
		} else {
			if (ret == 0) {
				WBD_WARNING("Select timeout after %d sec. sockfd=%d\n",
						WBD_TM_SOCKET, sockfd);
			} else {
				WBD_ERROR("Recv error [%s]. sockfd=%d\n", strerror(errno), sockfd);
			}
			goto error;
		}

		nbytes = read(sockfd, buffer+totalread, (cursize - totalread));

		if (nbytes < 0) {
			WBD_ERROR("Read error [%s]. sockfd=%d nbytes=%d\n", strerror(errno),
					sockfd, nbytes);
			goto error;

		} else if (nbytes == 0) {
			WBD_DEBUG("Closing sockfd[%d]\n", sockfd);
			buffer[totalread] = '\0';
			break;
		}
		totalread += nbytes;

		/* Check the last byte for NULL termination */
		if (buffer[totalread-1] == '\0') {
			break;
		}
	}

	*data = buffer;

	WBD_DEBUG("Read %d bytes. sockfd=%d\n", totalread, sockfd);
	WBD_EXIT();
	return totalread;

error:
	if (buffer)
		free(buffer);
	WBD_EXIT();
	return INVALID_SOCKET;
}

/* recieve the data of particular length from socket */
int
wbd_socket_recv_bindata(int sockfd, char *data, unsigned int dlen)
{
	int nbytes;

	nbytes = read(sockfd, data, dlen);

	if (nbytes < 0) {
		WBD_ERROR("Read error [%s]. sockfd=%d nbytes=%d\n", strerror(errno),
				sockfd, nbytes);
		return INVALID_SOCKET;

	} else if (nbytes == 0) {
		WBD_DEBUG("Closing sockfd[%d]\n", sockfd);
	}

	return nbytes;
}

/* open a UDP packet to event dispatcher for receiving/sending data */
int wbd_open_eventfd(int portno)
{
	int reuse = 1;
	struct sockaddr_in sockaddr;
	int sockfd = INVALID_SOCKET;

	/* open loopback socket to communicate with event dispatcher */
	bzero(&sockaddr, sizeof(sockaddr));
	sockaddr.sin_family = AF_INET;
	sockaddr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	sockaddr.sin_port = htons(portno);

	if ((sockfd = socket(PF_INET, SOCK_DGRAM, IPPROTO_UDP)) < 0) {
		WBD_ERROR("Unable to create loopback socket. portno=%d. Error[%s] \n", portno,
				strerror(errno));
		goto error;
	}

	if (fcntl(sockfd, F_SETFD, FD_CLOEXEC) == -1) {
		WBD_ERROR("Unable to set fd close on exec \n");
		goto error;
	}

	if (setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, (char*)&reuse, sizeof(reuse)) < 0) {
		WBD_ERROR("Unable to setsockopt to loopback socket. portno=%d. sockfd=%d. "
				"Error[%s]\n", portno, sockfd, strerror(errno));
		goto error;
	}

	if (bind(sockfd, (struct sockaddr *)&sockaddr, sizeof(sockaddr)) < 0) {
		WBD_ERROR("Unable to bind to loopback socket. portno=%d sockfd=%d Error[%s]\n",
				portno, sockfd, strerror(errno));
		goto error;
	}

	WBD_DEBUG("Opened loopback socket %d\n", sockfd);
	return sockfd;
	/* error handling */
error:
	if (sockfd != INVALID_SOCKET)
		wbd_close_socket(&sockfd);

	return INVALID_SOCKET;
}

/* Open a TCP socket for getting requests from client */
int
wbd_open_server_fd(int portno)
{
	int sockfd = INVALID_SOCKET, optval = 1;
	struct sockaddr_in sockaddr;

	bzero(&sockaddr, sizeof(sockaddr));
	sockaddr.sin_family = AF_INET;
	sockaddr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	sockaddr.sin_port = htons(portno);

	if ((sockfd = socket(AF_INET, SOCK_STREAM, 0)) == -1) {
		WBD_ERROR("Socket call failed for port=%d Error[%s]\n", portno, strerror(errno));
		goto error;
	}

	if (fcntl(sockfd, F_SETFD, FD_CLOEXEC) == -1) {
		WBD_ERROR("Unable to set fd close on exec \n");
		goto error;
	}

	if (setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &optval, sizeof(optval)) < 0) {
		WBD_ERROR("Unable to setsockopt. portno=%d. sockfd=%d. Error[%s]\n", portno,
				sockfd, strerror(errno));
		goto error;
	}

	if (bind(sockfd, (struct sockaddr *) &sockaddr, sizeof(sockaddr)) < 0) {
		WBD_ERROR("Unable to bind to socket. portno=%d sockfd=%d Error[%s]\n", portno,
				sockfd, strerror(errno));
		goto error;
	}

	if (listen(sockfd, 10) < 0) {
		WBD_ERROR("Socket listen error. portno=%d sockfd=%d Error[%s]\n", portno, sockfd,
			strerror(errno));
		goto error;
	}

	WBD_DEBUG("Opened listen socket %d\n", sockfd);
	return sockfd;

error:
	if (sockfd != INVALID_SOCKET)
		wbd_close_socket(&sockfd);

	return INVALID_SOCKET;
}

/* Accept the connection from the client */
int
wbd_accept_connection(int server_fd)
{
	int childfd = INVALID_SOCKET;
	socklen_t clientlen;
	struct sockaddr_in clientaddr;

	clientlen = sizeof(clientaddr);
	childfd = accept(server_fd, (struct sockaddr *)&clientaddr, &clientlen);
	if (childfd < 0) {
		WBD_ERROR("Client accept error [%s]. server_fd=%d childfd=%d\n", strerror(errno),
				server_fd, childfd);
		return INVALID_SOCKET;
	}

	WBD_DEBUG("Opened childfd %d\n", childfd);
	return childfd;
}

/* Read "length" bytes of "data" from non-blocking socket */
unsigned int
wbd_sock_recvdata(int sockfd, unsigned char *data, unsigned int length)
{
	int ret = 0;
	unsigned int totalread = 0;
	int nbytes = 0;
	struct timeval tv;
	fd_set ReadFDs, ExceptFDs;

	/* Keep on Reading, untill Total Read Bytes is less than length */
	while (totalread < length) {

		FD_ZERO(&ReadFDs);
		FD_ZERO(&ExceptFDs);
		FD_SET(sockfd, &ReadFDs);
		FD_SET(sockfd, &ExceptFDs);
		tv.tv_sec = WBD_TM_SOCKET;
		tv.tv_usec = 0;

		if ((ret = select(sockfd + 1, &ReadFDs, NULL, &ExceptFDs, &tv)) > 0) {
			if (!FD_ISSET(sockfd, &ReadFDs)) {
				WBD_ERROR("Exception occured. sockfd=%d\n", sockfd);
				goto error;
			}
		} else {

			if (ret == 0) {
				WBD_WARNING("Select timeout after %d sec. sockfd=%d\n",
						WBD_TM_SOCKET, sockfd);
			} else {
				WBD_ERROR("Read error [%s]. sockfd=%d\n", strerror(errno), sockfd);
			}
			goto error;

		}

		nbytes = read(sockfd, &(data[totalread]), (length - totalread));

		if (nbytes < 0) {
			WBD_ERROR("Read error [%s]. sockfd=%d nbytes=%d\n", strerror(errno),
					sockfd, nbytes);
			goto error;

		} else if (nbytes == 0) {
			WBD_DEBUG("Closing sockfd[%d]\n", sockfd);
			break;
		}

		totalread += nbytes;
	}
	WBD_DEBUG("Received %d bytes. sockfd=%d\n", totalread, sockfd);

	return totalread;

error:
	return 0;
}

/* Open a TCP socket for getting requests from hostapd client for DPP over TCP */
int
wbd_dpp_create_server(int portno)
{
	int sockfd = INVALID_SOCKET, optval = 1;
	struct sockaddr_in sockaddr;

	bzero(&sockaddr, sizeof(sockaddr));
	sockaddr.sin_family = AF_INET;
	sockaddr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	sockaddr.sin_port = htons(portno);

	WBD_INFO("Open server socket on port %d to recieve DPP TCP message from Hostapd\n", portno);

	if ((sockfd = socket(AF_INET, SOCK_STREAM, 0)) == -1) {
		WBD_ERROR("Socket call failed for port=%d Error[%s]\n", portno, strerror(errno));
		goto error;
	}

	if (setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &optval, sizeof(optval)) < 0) {
		WBD_ERROR("Unable to setsockopt. portno=%d. sockfd=%d. Error[%s]\n", portno,
			sockfd, strerror(errno));
		goto error;
	}

	if (fcntl(sockfd, F_SETFL, O_NONBLOCK) == -1) {
		WBD_ERROR("Unable to set O_NONBLOCK\n");
		goto error;
	}

	if (fcntl(sockfd, F_SETFD, FD_CLOEXEC) == -1) {
		WBD_ERROR("Unable to set fd close on exec\n");
		goto error;
	}

	if (bind(sockfd, (struct sockaddr *) &sockaddr, sizeof(sockaddr)) < 0) {
		WBD_ERROR("Unable to bind to socket. portno=%d sockfd=%d Error[%s]\n", portno,
				sockfd, strerror(errno));
		goto error;
	}

	if (listen(sockfd, 10) < 0) {
		WBD_ERROR("Socket listen error. portno=%d sockfd=%d Error[%s]\n", portno, sockfd,
			strerror(errno));
		goto error;
	}

	WBD_INFO("Opened server socket %d on port %d to recieve DPP TCP message from Hostapd\n",
		sockfd, portno);
	return sockfd;

error:
	if (sockfd != INVALID_SOCKET)
		wbd_close_socket(&sockfd);

	return INVALID_SOCKET;
}

/* Set O_NONBLOCK on socket */
int wbd_sock_set_nonblock(int sockfd)
{
	return fcntl(sockfd, F_SETFL, O_NONBLOCK);
}

/* Create DPP TCP message and send it to Hostapd */
int
wbd_sock_send_dpp_tcp_message(int sockfd, uint8 *buf, uint32 buf_len)
{
	int ret = WBDE_OK;
	uint8 *data = NULL;
	uint32 data_len;

	data_len = buf_len + 4;
	data = (uint8*)wbd_malloc(data_len, &ret);
	WBD_ASSERT_MSG("%s of %u bytes to send DPP TCP message\n", wbderrorstr(ret), data_len);

	*((unsigned int *)data) = ntohl(buf_len);
	memcpy(data+4, buf, buf_len);
	WBD_INFO("Send DPP TCP message of size %u on socket %d to Hostapd\n", data_len, sockfd);
	if (WBD_MSGLEVL_DEBUG_ENAB) {
		prhex("Sending DPP TCP message", data, data_len);
	}

	/* Send the payload */
	if (wbd_socket_send_data(sockfd, (char*)data, data_len) <= 0) {
		WBD_ERROR("Failed to send data. sockfd[%d]\n", sockfd);
		ret = WBDE_SOCK_ERROR;
		goto end;
	}

end:
	if (data) {
		free(data);
	}
	return ret;
}
