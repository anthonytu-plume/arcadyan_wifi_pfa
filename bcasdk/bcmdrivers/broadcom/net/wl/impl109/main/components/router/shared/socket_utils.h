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
 * $Id: socket_utils.h 764230 2018-05-24 08:40:37Z $
 */

#ifndef _SOCKET_UTILS_H_
#define _SOCKET_UTILS_H_

/* Closes the socket */
void
sockutils_close_socket(int *sockfd);

/* Connects to the server given the IP address and port number */
int
sockutils_connect_to_server(char* straddrs, unsigned int nport);

/* Sends the data to socket */
unsigned int
sockutils_send_data(int sockfd, char *data, unsigned int len);

/* Read "length" bytes of "data" from non-blocking socket */
unsigned int
sockutils_recv_data(int sockfd, unsigned char *data, unsigned int length);

#endif /* _SOCKET_UTILS_H_ */
