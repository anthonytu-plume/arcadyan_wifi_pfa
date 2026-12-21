/*
 * Broadcom Home Gateway Reference Design
 * Broadcom Socket utility for both client and server (Linux)
 *
 * Copyright (C) 2026, Broadcom. All Rights Reserved.
 *
 * Permission to use, copy, modify, and/or distribute this software for any
 * purpose with or without fee is hereby granted, provided that the above
 * copyright notice and this permission notice appear in all copies.
 *
 * THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
 * WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF
 * MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR ANY
 * SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
 * WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN ACTION
 * OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF OR IN
 * CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.
 *
 *
 * <<Broadcom-WL-IPTag/Dual:>>
 *
 * $Id: socket_utils.c 764858 2018-06-06 13:27:56Z $
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <ctype.h>
#include <unistd.h>
#include <net/if.h>
#include <fcntl.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#include <typedefs.h>

#include "socket_utils.h"

/* Timeout for Socket's read and write */
#define SOCK_UTIL_TM_SOCKET		10

#ifdef SOCK_UTIL_PRINT_ENB
#define SOCK_UTIL_PRINT(fmt, arg...) \
	printf("SOCK_UTIL-SHARED >> %s(%d) : "fmt, __FUNCTION__, __LINE__, ##arg)
#else
#define SOCK_UTIL_PRINT(fmt, arg...)
#endif /* SOCK_UTIL_PRINT_ENB */

/* Closes the socket */
void
sockutils_close_socket(int *sockfd)
{
	if (*sockfd == -1) {
		return;
	}

	close(*sockfd);
	*sockfd = -1;
}

/* Connects to the server given the IP address and port number */
int
sockutils_connect_to_server(char* straddrs, unsigned int nport)
{
	struct sockaddr_in server_addr;
	int res, valopt;
	long arg;
	fd_set readfds;
	struct timeval tv;
	socklen_t lon;
	int sockfd;

	sockfd = -1;
	memset(&server_addr, 0, sizeof(server_addr));

	if ((sockfd = socket(AF_INET, SOCK_STREAM, 0)) == -1) {
		SOCK_UTIL_PRINT("Socket call failed for ip[%s] port=%d Error[%s]\n",
			straddrs, nport, strerror(errno));
		goto error;
	}

	/* Set nonblock on the socket so we can timeout */
	if ((arg = fcntl(sockfd, F_GETFL, NULL)) < 0 ||
		fcntl(sockfd, F_SETFL, arg | O_NONBLOCK) < 0) {
			SOCK_UTIL_PRINT("fcntl call failed for ip[%s] port=%d Error[%s]\n",
				straddrs, nport, strerror(errno));
			goto error;
	}
	server_addr.sin_family = AF_INET;
	server_addr.sin_port = htons(nport);
	server_addr.sin_addr.s_addr = inet_addr(straddrs);

	res = connect(sockfd, (struct sockaddr*)&server_addr, sizeof(struct sockaddr));
	if (res < 0) {
		if (errno == EINPROGRESS) {
			tv.tv_sec = SOCK_UTIL_TM_SOCKET;
			tv.tv_usec = 0;
			FD_ZERO(&readfds);
			FD_SET(sockfd, &readfds);
			if (select(sockfd+1, NULL, &readfds, NULL, &tv) > 0) {
				lon = sizeof(int);
				getsockopt(sockfd, SOL_SOCKET, SO_ERROR,
					(void*)(&valopt), &lon);
				if (valopt) {
					SOCK_UTIL_PRINT("getsockopt call failed for ip[%s] "
						"port=%d. valopt=%d Error[%s]\n", straddrs,
						nport, valopt, strerror(valopt));
					goto error;
				}
			} else {
				SOCK_UTIL_PRINT("Select timeout/error for ip[%s] port=%d "
					"Error[%s]\n", straddrs, nport, strerror(errno));
				goto error;
			}
		} else {
			SOCK_UTIL_PRINT("Connect failed For ip[%s] port=%d. Error[%s]\n",
				straddrs, nport, strerror(errno));
			goto error;
		}
	}

	return sockfd;

	/* Error Handling */
error:
	if (sockfd != -1) {
		sockutils_close_socket(&sockfd);
	}
	return -1;
}

/* Sends the data to socket */
unsigned int
sockutils_send_data(int sockfd, char *data, unsigned int len)
{
	int ret = 0, nret = 0;
	unsigned int totalsize = len, totalsent = 0;

	/* Loop till all the data sent */
	while (totalsent < totalsize) {
		fd_set WriteFDs;
		struct timeval tv;

		FD_ZERO(&WriteFDs);

		if (sockfd == -1) {
			SOCK_UTIL_PRINT("Invalid socket. sockfd=%d\n", sockfd);
			goto error;
		}

		FD_SET(sockfd, &WriteFDs);

		tv.tv_sec = SOCK_UTIL_TM_SOCKET;
		tv.tv_usec = 0;
		if ((ret = select(sockfd+1, NULL, &WriteFDs, NULL, &tv)) > 0) {
			if (!FD_ISSET(sockfd, &WriteFDs)) {
				SOCK_UTIL_PRINT("Exception occured. sockfd=%d\n", sockfd);
				goto error;
			}
		} else {
			if (ret == 0) {
				SOCK_UTIL_PRINT("Select timeout after %d sec. sockfd=%d\n",
					SOCK_UTIL_TM_SOCKET, sockfd);
			} else {
				SOCK_UTIL_PRINT("Send error [%s]. sockfd=%d\n",
					strerror(errno), sockfd);
			}
			goto error;
		}

		nret = send(sockfd, &(data[totalsent]), len, 0);
		if (nret < 0) {
			SOCK_UTIL_PRINT("Send failed [%s]. sockfd=%d\n",
				strerror(errno), sockfd);
			goto error;
		}
		totalsent += nret;
		len -= nret;
		nret = 0;
	}

	return totalsent;
error:
	return 0;
}

/* Read "length" bytes of "data" from non-blocking socket */
unsigned int
sockutils_recv_data(int sockfd, unsigned char *data, unsigned int length)
{
	int ret = 0, nbytes = 0;
	unsigned int totalread = 0;
	struct timeval tv;
	fd_set ReadFDs, ExceptFDs;

	/* Keep on Reading, untill Total Read Bytes is less than length */
	while (totalread < length) {

		FD_ZERO(&ReadFDs);
		FD_ZERO(&ExceptFDs);
		FD_SET(sockfd, &ReadFDs);
		FD_SET(sockfd, &ExceptFDs);
		tv.tv_sec = SOCK_UTIL_TM_SOCKET;
		tv.tv_usec = 0;

		if ((ret = select(sockfd + 1, &ReadFDs, NULL, &ExceptFDs, &tv)) > 0) {
			if (!FD_ISSET(sockfd, &ReadFDs)) {
				SOCK_UTIL_PRINT("Exception occured. sockfd=%d\n", sockfd);
				goto error;
			}
		} else {
			if (ret == 0) {
				SOCK_UTIL_PRINT("Select timeout after %d sec. sockfd=%d\n",
					SOCK_UTIL_TM_SOCKET, sockfd);
			} else {
				SOCK_UTIL_PRINT("Read error [%s]. sockfd=%d\n",
					strerror(errno), sockfd);
			}
			goto error;
		}

		nbytes = read(sockfd, &(data[totalread]), (length - totalread));

		if (nbytes < 0) {
			SOCK_UTIL_PRINT("Read error [%s]. sockfd=%d nbytes=%d\n",
				strerror(errno), sockfd, nbytes);
			goto error;

		} else if (nbytes == 0) {
			SOCK_UTIL_PRINT("Closing sockfd[%d]\n", sockfd);
			break;
		}

		totalread += nbytes;
	}

	return totalread;

error:
	return 0;
}
