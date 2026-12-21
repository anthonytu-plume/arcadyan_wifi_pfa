/****************************************************************************** *
 * <:copyright-BRCM:2024:proprietary:standard
 *
 *    Copyright (c) 2024 Broadcom
 *    All Rights Reserved
 *
 *  This program is the proprietary software of Broadcom and/or its
 *  licensors, and may only be used, duplicated, modified or distributed pursuant
 *  to the terms and conditions of a separate, written license agreement executed
 *  between you and Broadcom (an "Authorized License").  Except as set forth in
 *  an Authorized License, Broadcom grants no license (express or implied), right
 *  to use, or waiver of any kind with respect to the Software, and Broadcom
 *  expressly reserves all rights in and to the Software and all intellectual
 *  property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 *  NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 *  BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
 *
 *  Except as expressly set forth in the Authorized License,
 *
 *  1. This program, including its structure, sequence and organization,
 *     constitutes the valuable trade secrets of Broadcom, and you shall use
 *     all reasonable efforts to protect the confidentiality thereof, and to
 *     use this information only in connection with your use of Broadcom
 *     integrated circuit products.
 *
 *  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
 *     AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
 *     WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
 *     RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
 *     ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
 *     FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
 *     COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
 *     TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
 *     PERFORMANCE OF THE SOFTWARE.
 *
 *  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
 *     ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
 *     INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
 *     WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
 *     IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
 *     OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
 *     SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
 *     SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
 *     LIMITED REMEDY.
 * :>
 *
 *****************************************************************************/
#include <stdarg.h>
#include <stdio.h>
#include <errno.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>

#include <netlink/types.h>

#include <qoed_local.h>
#include <list.h>
#include <tables.h>

#define MAX_LIST_SPLITS		15

/* ----- functions ----- */
ssize_t random_bytes(void *dst, size_t bytes)
{
	int fd = open("/dev/urandom", O_RDONLY);
	ssize_t count = 0;

	if (fd >= 0) {
		count = read(fd, dst, bytes);
		close(fd);
	}

	if (count != bytes)
		err("failed to read %zu bytes from /dev/urandom\n", bytes);

	return count;
}

static struct list_head *merge(int (*cmp)(struct list_head *a,
					  struct list_head *b),
			       struct list_head *a, struct list_head *b)
{
	struct list_head head;
	struct list_head *tail = &head;

	while (a && b) {
		if (cmp(a, b) <= 0) {
			tail->next = a;
			a = a->next;
		} else {
			tail->next = b;
			b = b->next;
		}

		tail = tail->next;
	}
	tail->next = a ? a : b;
	return head.next;
}

static void resolve_tails(struct list_head *head)
{
	struct list_head *tail = head;

	while (tail->next) {
		tail->next->prev = tail;
		tail = tail->next;
	}

	tail->next = head;
	head->prev = tail;
}

void list_sort(struct list_head *head,
	       int (*cmp)(struct list_head *a, struct list_head *b))
{
	struct list_head *split[MAX_LIST_SPLITS] = {};
	struct list_head *cur, *next;
	int max_split = 0;
	int i;

	head->prev->next = NULL;
	cur = head->next;

	while (cur) {
		next = cur->next;
		cur->next = NULL;

		for (i = 0; split[i]; i++) {
			cur = merge(cmp, split[i], cur);
			split[i] = NULL;
		}

		i		= MIN(i, ARRAY_SIZE(split) - 2);
		max_split	= MAX(i, max_split);
		split[i]	= cur;

		cur = next;
	}

	for (i = 0; i <= max_split; i++)
		if (split[i])
			cur = merge(cmp, split[i], cur);

	/* merge the last split and restore back pointers */
	head->next = cur;
	resolve_tails(head);
}

int ptomac(const char *str, u8 *m)
{
	if (sscanf(str, "%02hhx:%02hhx:%02hhx:%02hhx:%02hhx:%02hhx",
		   &m[0], &m[1], &m[2], &m[3], &m[4], &m[5]) != 6)
		return -EINVAL;

	return 0;
}

const char *mactop(u8 *m, char *str, int len)
{
	if (!str) {
		str = zalloc(18 * sizeof(*str));
		len = 18;
	}
	snprintf(str, len, "%02hhx:%02hhx:%02hhx:%02hhx:%02hhx:%02hhx",
		 m[0], m[1], m[2], m[3], m[4], m[5]);
	return str;
}

u64 ts_to_msec(struct timespec *ts)
{
	return (ts->tv_sec * 1000ULL) + (ts->tv_nsec / 1000000);
}

void field_sprintf(struct field_printer *printer, char *fmt, ...)
{
	va_list args;

	va_start(args, fmt);

	if (printer->sep_start != printer->cur)
		printer->cur += sprintf(printer->cur, "%s",
					printer->separator);
	printer->cur += vsprintf(printer->cur, fmt, args);

	va_end(args);
}

void __field(char **pcur, const char *start, const char *sep, char *fmt, ...)
{
	va_list args;

	va_start(args, fmt);

	if (start != *pcur)
		*pcur += sprintf(*pcur, "%s", sep);
	*pcur += vsprintf(*pcur, fmt, args);

	va_end(args);
}

int kernel_module_is_loaded(const char *name)
{
	FILE *fp;
	char *line = NULL;
	size_t len = 0;
	ssize_t ret;
	int loaded = 0;

	fp = fopen("/proc/modules", "r");
	if (!fp)
		return 0;

	file_for_each_line(fp, line, len, ret) {
		if (strstr(line, name)) {
			loaded = 1;
			break;
		}
	}

	if (line)
		free(line);
	fclose(fp);

	return loaded;
}
