/*
 * WBD utility functions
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
 * $Id: wbd_utils.c 842759 2024-07-25 11:04:47Z $
 */

#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <ctype.h>

#include "wbd.h"
#include "wbd_shared.h"
#include "wbd_sock_utility.h"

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

/* Returns current local time in YYYY:MM:DD HH:MM:SS format. */
char*
wbd_get_formated_local_time(char* buf, int size)
{
	struct timeval tv;
	struct tm *tm_info;

	gettimeofday(&tv, NULL);
	tm_info = localtime(&(tv.tv_sec));
	strftime(buf, size, WBD_DATE_TIME_FORMAT, tm_info);

	return buf;
}

/* Returns Hexdump in ASCII formatted output */
void wbd_hexdump_ascii(const char *title, const unsigned char *buf, unsigned int len)
{
	unsigned int i, llen, num_line = 0;
	const unsigned char *pos = buf;
	const unsigned int line_len = 16;

	printf("%s - (data len=%lu):\n", title, (unsigned long) len);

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

/* Escape space by \x20 and \ by \\ */
int wbd_escape_space(char *buf, unsigned int buf_len)
{
	char *p = buf;
	int room = buf_len - strlen(buf) - 1;

	while (*p) {
		if (*p == ' ') {
			if (room < 3) {
				return -1;
			}
			memmove(p + 4, p + 1, strlen(p)); /* include 0-termination */
			memcpy(p, "\\x20", 4);
			p += 3;
			room -= 3;
		} else if (*p == '\\') {
			if (room < 1) {
				return -1;
			}
			memmove(p + 2, p + 1, strlen(p)); /* include 0-termination */
			memcpy(p, "\\\\", 2);
			p++;
			room--;
		}
		p++;
	}

	return 0;
}

/* Unescape \x20 and \\ */
void wbd_unescape_space(char *buf)
{
	char *p = buf;

	while (*p) {
		if (!memcmp(p, "\\x20", 4)) {
			*p = ' ';
			memmove(p + 1, p + 4, strlen(p) - 3); /* include 0-termination */
		} else if (!memcmp(p, "\\\\", 2)) {
			*p = '\\';
			memmove(p + 1, p + 2, strlen(p) - 1); /* include 0-termination */
		}
		p++;
	}
}

static const char b64_url_tbl[] =
	"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";

static const char b64_table[] =
	"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

/* Base 64 Encoding with URL and Filename Safe Alphabet */
char*
wbd_base64_url_enc(const char *p, size_t in_len, size_t *out_len)

{
	char *out_buf, *pos;
	const char *input;
	size_t len, i;

	len = (((in_len * 4) / 3) + 4);
	len++; /* \0 */

	out_buf = (char*)wbd_malloc(len, NULL);
	if (out_buf == NULL) {
		return NULL;
	}

	input = p;
	pos = out_buf;
	for (i = 0; i < (in_len < 2 ? 0 : in_len - 2); i += 3) {
		*pos++ = b64_url_tbl[(input[i] >> 2) & 0x3f];
		*pos++ = b64_url_tbl[(((input[i] & 0x03) << 4) | (input[i + 1] >> 4)) & 0x3f];
		*pos++ = b64_url_tbl[(((input[i + 1] & 0x0f) << 2) | (input[i + 2] >> 6)) & 0x3f];
		*pos++ = b64_url_tbl[input[i + 2] & 0x3f];
	}

	if (i < in_len) {
		*pos++ = b64_url_tbl[(input[i] >> 2) & 0x3f];
		if (i == (len - 1)) {
			*pos++ = b64_url_tbl[((input[i] & 0x03) << 4) & 0x3f];
		} else {
			*pos++ = b64_url_tbl[(((input[i] & 0x03) << 4) |
					(input[i + 1] >> 4)) & 0x3f];
			*pos++ = b64_url_tbl[((input[i + 1] & 0x0f) << 2) & 0x3f];
		}
	}

	*pos = '\0';
	if (out_len) {
		*out_len = pos - out_buf;
	}

	return out_buf;
}

/* Base 64 Decoding with URL and Filename Safe Alphabet */
static char*
wbd_base64_common_dec(const char *p, size_t in_len, size_t *out_len, const char *in_b64_table)
{
	char decoding_table[WBD_MAX_BUF_256], block[4];
	char *out_buf, *pos, tmp;
	size_t i, count, len, pad_cnt;
	int pad = 0;

	memset(decoding_table, 0x80, sizeof(decoding_table));
	for (i = 0; i < sizeof(b64_url_tbl) - 1; i++) {
		decoding_table[(unsigned char) in_b64_table[i]] = (unsigned char) i;
	}
	decoding_table['='] = 0;

	count = 0;
	for (i = 0; i < in_len; i++) {
		if (decoding_table[(unsigned char) p[i]] != 0x80) {
			count++;
		}
	}

	if (count == 0) {
		return NULL;
	}

	pad_cnt = (4 - count % 4) % 4;

	len = (count + pad_cnt) / 4 * 3;
	pos = out_buf = (char*)wbd_malloc(len, NULL);
	if (out_buf == NULL) {
		return NULL;
	}

	count = 0;
	for (i = 0; i < in_len + pad_cnt; i++) {
		unsigned char val;

		if (i >= in_len) {
			val = '=';
		} else {
			val = p[i];
		}
		tmp = decoding_table[val];
		if (tmp == 0x80) {
			continue;
		}

		if (val == '=') {
			pad++;
		}
		block[count] = tmp;
		count++;
		if (count == 4) {
			*pos++ = (block[0] << 2) | (block[1] >> 4);
			*pos++ = (block[1] << 4) | (block[2] >> 2);
			*pos++ = (block[2] << 6) | block[3];
			count = 0;
			if (pad) {
				if (pad == 1) {
					pos--;
				} else if (pad == 2) {
					pos -= 2;
				} else {
					free(out_buf);
					return NULL;
				}
				break;
			}
		}
	}

	if (out_len) {
		*out_len = pos - out_buf;
	}

	return out_buf;
}

/* Base 64 Decoding with URL and Filename Safe Alphabet */
char* wbd_base64_url_dec(const char *p, size_t in_len, size_t *out_len)
{
	return wbd_base64_common_dec(p, in_len, out_len, b64_url_tbl);
}

/* Base 64 Decoding with URL and Filename Safe Alphabet */
char* wbd_base64_dec(const char *p, size_t in_len, size_t *out_len)
{
	return wbd_base64_common_dec(p, in_len, out_len, b64_table);
}
