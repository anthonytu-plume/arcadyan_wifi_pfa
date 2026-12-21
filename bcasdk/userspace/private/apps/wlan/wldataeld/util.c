/***********************************************************************
 *
 *  Copyright (c) 2020  Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2020:proprietary:standard

 This program is the proprietary software of Broadcom and/or its
 licensors, and may only be used, duplicated, modified or distributed pursuant
 to the terms and conditions of a separate, written license agreement executed
 between you and Broadcom (an "Authorized License").  Except as set forth in
 an Authorized License, Broadcom grants no license (express or implied), right
 to use, or waiver of any kind with respect to the Software, and Broadcom
 expressly reserves all rights in and to the Software and all intellectual
 property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.

 Except as expressly set forth in the Authorized License,

 1. This program, including its structure, sequence and organization,
    constitutes the valuable trade secrets of Broadcom, and you shall use
    all reasonable efforts to protect the confidentiality thereof, and to
    use this information only in connection with your use of Broadcom
    integrated circuit products.

 2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
    AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
    WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
    RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
    ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
    FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
    COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
    TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
    PERFORMANCE OF THE SOFTWARE.

 3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
    ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
    INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
    WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
    IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
    OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
    SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
    SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
    LIMITED REMEDY.
:>
 *
************************************************************************/

#include <unistd.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/time.h>
#include <fcntl.h>
#include <errno.h>
#include <net/if.h>
#include <arpa/inet.h>
#include <sys/syscall.h>
#include "util.h"
#include "genutil_bcmstdlib_s.h"

int util_gettid(void)
{
	return (syscall(SYS_gettid));
}

int util_runcli(char *cli_cmd_input, void *outbuf, int outbuf_len)
{
	int ret = RET_FAIL;
	FILE *fp = NULL;
	size_t line_sz = 0;
	char *line_str = NULL;
	ssize_t nread = 0;
	char *cli_cmd = NULL;
	char cli_buf[BUFLEN_128] = {0};

	if (cli_cmd_input)
	{
		if (verbose_mode == 0)
		{
			/* Append 2>/dev/null on input CLI */
			cli_cmd = cli_buf;
			snprintf(cli_cmd, sizeof(cli_buf), "%s 2>/dev/null", cli_cmd_input);
		} else {
			cli_cmd = cli_cmd_input;
		}

		if (outbuf)
		{
			NOTICE("CLI:%s", cli_cmd);
			fp = popen(cli_cmd, "r");
			if (fp != NULL)
			{
				unsigned char *curr_ptr = NULL;
				unsigned int curr_len = 0;

				memset(outbuf, 0, outbuf_len);

				while ((nread = getline(&line_str, &line_sz, fp)) != (-1))
				{
					if (line_str)
					{
						/* reserved 1 byte for null */
						if ((curr_len + nread) <= outbuf_len - 1)
						{
							(void)strlcat(outbuf, line_str, outbuf_len);
							curr_ptr += nread;
						}
						else
						{
							/* output will be truncated */
							ret = RET_FAIL;
							break;
						}
					}
				}

				if (line_str)
					free(line_str);

				ret = RET_OK;
			}
		}
	}

	if (fp != NULL)
		pclose(fp);

	return ret;
}


/* Returns current local time in RFC3339 YYYY-MM-DDTHH:MM:SS.XXXXXXZ format. */
void util_get_curr_timestamp(char* buf, int size)
{
	struct timeval tv;
	struct tm *tm_info;
	int len = 0;

	if (buf)
	{
		gettimeofday(&tv, NULL);
		tm_info = localtime(&(tv.tv_sec));
		len = strftime(buf, size, "%Y-%m-%dT%H:%M:%S", tm_info);
		if (len < size)
			snprintf(buf+len, size-len, ".%06ldZ", (long)tv.tv_usec);
	}

	return;
}


int util_etoa(char *str, const unsigned char *n)
{
	snprintf(str, MAC_STR_LEN + 1,
		"%02X:%02X:%02X:%02X:%02X:%02X",
		*(n+0),
		*(n+1),
		*(n+2),
		*(n+3),
		*(n+4),
		*(n+5));

	return 1;
}

// Below four socket functions are copied from wbd_sock_utility.c.
// We make a duplicate of them instead of linking the whole libwbdshared.
/* Closes the socket */
void
util_close_socket(int *sockfd)
{
	if (*sockfd == INVALID_SOCKET)
		return;

	close(*sockfd);
	*sockfd = INVALID_SOCKET;
}

/* Connects to the server given the IP address and port number */
int
util_connect_to_server(char* straddrs, unsigned int nport)
{
	struct sockaddr_in server_addr;
	int res, valopt;
	long arg;
	fd_set readfds;
	struct timeval tv;
	socklen_t lon;
	int sockfd;

	sockfd = INVALID_SOCKET;
	memset(&server_addr, 0, sizeof(server_addr));

	if ((sockfd = socket(AF_INET, SOCK_STREAM, 0)) == -1) {
		printf("Socket call failed for ip[%s] port=%d Error[%s]\n", straddrs,
			nport, strerror(errno));
		goto error;
	}

	/* Set nonblock on the socket so we can timeout */
	if ((arg = fcntl(sockfd, F_GETFL, NULL)) < 0 ||
		fcntl(sockfd, F_SETFL, arg | O_NONBLOCK) < 0) {
			printf("fcntl call failed for ip[%s] port=%d Error[%s]\n",
				straddrs, nport, strerror(errno));
			goto error;
	}
	server_addr.sin_family = AF_INET;
	server_addr.sin_port = htons(nport);
	server_addr.sin_addr.s_addr = inet_addr(straddrs);

	res = connect(sockfd, (struct sockaddr*)&server_addr, sizeof(struct sockaddr));
	if (res < 0) {
		if (errno == EINPROGRESS) {
			tv.tv_sec = SOCKET_TIMEOUT;
			tv.tv_usec = 0;
			FD_ZERO(&readfds);
			FD_SET(sockfd, &readfds);
			if (select(sockfd+1, NULL, &readfds, NULL, &tv) > 0) {
				lon = sizeof(int);
				getsockopt(sockfd, SOL_SOCKET, SO_ERROR,
					(void*)(&valopt), &lon);
				if (valopt) {
					printf("getsockopt call failed for ip[%s] port=%d. "
						"valopt=%d Error[%s]\n", straddrs, nport,
						valopt, strerror(valopt));
					goto error;
				}
			} else {
				printf("Select timeout/error for ip[%s] port=%d Error[%s]\n",
					straddrs, nport, strerror(errno));
				goto error;
			}
		} else {
			printf("Connect failed For ip[%s] port=%d. Error[%s]\n",
				straddrs, nport, strerror(errno));
			goto error;
		}
	}
	printf("Connect Successfull: ip[%s] port=%d sockfd=%d\n", straddrs, nport, sockfd);

	return sockfd;

	/* Error Handling */
error:
	if (sockfd != INVALID_SOCKET)
		util_close_socket(&sockfd);
	return INVALID_SOCKET;
}

/* Sends the data to socket */
unsigned int
util_socket_send_data(int sockfd, char *data, unsigned int len)
{
	int ret = 0, nret = 0;
	unsigned int totalsize = len, totalsent = 0;

	/* Loop till all the data sent */
	while (totalsent < totalsize) {
		fd_set WriteFDs;
		struct timeval tv;

		FD_ZERO(&WriteFDs);

		if (sockfd == INVALID_SOCKET) {
			printf("Invalid socket. sockfd=%d\n", sockfd);
			goto error;
		}

		FD_SET(sockfd, &WriteFDs);

		tv.tv_sec = SOCKET_TIMEOUT;
		tv.tv_usec = 0;
		if ((ret = select(sockfd+1, NULL, &WriteFDs, NULL, &tv)) > 0) {
			if (FD_ISSET(sockfd, &WriteFDs)) {
				;
			} else {
				printf("Exception occured. sockfd=%d\n", sockfd);
				goto error;
			}
		} else {
			if (ret == 0) {
				printf("Select timeout after %d sec. sockfd=%d\n",
						SOCKET_TIMEOUT, sockfd);
			} else {
				printf("Send error [%s]. sockfd=%d\n", strerror(errno), sockfd);
			}
			goto error;
		}

		nret = send(sockfd, &(data[totalsent]), len, 0);
		if (nret < 0) {
			printf("Send failed [%s]. sockfd=%d\n", strerror(errno), sockfd);
			goto error;
		}
		totalsent += nret;
		len -= nret;
		nret = 0;
	}

	printf("Send %d bytes of %d. sockfd=%d\n", totalsent, len, sockfd);
	return totalsent;
error:
	return 0;
}

/* to recieve data till the null character. caller should free the memory */
int
util_socket_recv_data(int sockfd, char **data)
{
	int nbytes;
	unsigned int totalread = 0, cursize = 0;
	struct timeval tv;
	fd_set ReadFDs, ExceptFDs;
	char *buffer = NULL;
	int ret = 0;

	/* Read till the null character or error */
	while (1) {
		FD_ZERO(&ReadFDs);
		FD_ZERO(&ExceptFDs);
		FD_SET(sockfd, &ReadFDs);
		FD_SET(sockfd, &ExceptFDs);
		tv.tv_sec = SOCKET_TIMEOUT;
		tv.tv_usec = 0;

		/* Allocate memory for the buffer */
		if (totalread >= cursize) {
			char *tmp;

			cursize += MAX_READ_BUFFER;
			tmp = (char*)realloc(buffer, cursize);
			if (tmp == NULL) {
				printf("Failed to allocate memory for read. sockfd=%d.\n",
						sockfd);
				goto error;
			}
			buffer = tmp;
		}
		if ((ret = select(sockfd+1, &ReadFDs, NULL, &ExceptFDs, &tv)) > 0) {
			if (FD_ISSET(sockfd, &ReadFDs)) {
				/* fprintf(stdout, "SOCKET : Data is ready to read\n"); */;
			} else {
				printf("Exception occured. sockfd=%d\n", sockfd);
				goto error;
			}
		} else {
			if (ret == 0) {
				printf("Select timeout after %d sec. sockfd=%d\n",
						SOCKET_TIMEOUT, sockfd);
			} else {
				printf("Recv error [%s]. sockfd=%d\n", strerror(errno), sockfd);
			}
			goto error;
		}

		nbytes = read(sockfd, buffer+totalread, (cursize - totalread));
		if (nbytes <= 0) {
			printf("Read error [%s]. sockfd=%d nbytes=%d\n", strerror(errno),
					sockfd, nbytes);
			goto error;
		}
		totalread += nbytes;

		/* Check the last byte for NULL termination */
		if (buffer[totalread-1] == '\0') {
			break;
		}
	}

	*data = buffer;

	printf("Read %d bytes. sockfd=%d\n", totalread, sockfd);
	return totalread;

error:
	if (buffer)
		free(buffer);
	return INVALID_SOCKET;
}
