/******************************************************************************
 *
 * <:copyright-BRCM:2025:proprietary:standard
 *
 *    Copyright (c) 2025 Broadcom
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
#ifndef _UTIL_H
#define _UTIL_H

#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <pthread.h>
#include <list.h>
#include <hashtable.h>

#define DEFINE_LIST(_name) \
	struct list _name = { \
		.head	= LIST_HEAD_INIT(_name.head), \
		.lock	= PTHREAD_RECURSIVE_MUTEX_INITIALIZER_NP, \
	}
#define DECLARE_LIST(_name)	struct list _name
#define FREE_LIST(_list, _type) \
	do { \
		_type *entry, *tmp; \
		pthread_mutex_lock(&_list.lock); \
		list_for_each_entry_safe(entry, tmp, &_list.head, node) { \
			list_del(&entry->node); \
			free(entry); \
		} \
		pthread_mutex_unlock(&_list.lock); \
	} while (0)

#define DEFINE_TABLE(_name, _bits) \
	static DECLARE_HASHTABLE(_name##_table, _bits); \
	struct table _name = { \
		.table		= _name##_table, \
		.bits		= _bits, \
		.lock		= PTHREAD_RECURSIVE_MUTEX_INITIALIZER_NP, \
	}
#define DECLARE_TABLE(_name)	struct table _name
#define FREE_TABLE(_table, _type)	\
	do { \
		int _bkt; \
		_type *entry; \
		struct hlist_node *tmp; \
		pthread_mutex_lock(&_table.lock); \
		table_for_each_entry_safe(_table, _bkt, entry, tmp, node) { \
			hash_del(&entry->node); \
			free(entry); \
		} \
		pthread_mutex_unlock(&_table.lock); \
	} while (0)

#define table_add(_node, _key, _table) \
	hlist_add_head(_node, &_table.table[hash_min(_key, _table.bits)])

#define table_for_each_entry(name, bkt, obj, member) \
	for ((bkt) = 0, obj = NULL; obj == NULL && (bkt) < (1 << name.bits); \
			(bkt)++)\
		hlist_for_each_entry(obj, &name.table[bkt], member)
#define table_for_each_possible(_table, _obj, _member, _key) \
	hlist_for_each_entry(_obj, &_table.table[hash_min(_key, _table.bits)],\
			     _member)
#define table_for_each_entry_safe(name, bkt, obj, tmp, member) \
	for ((bkt) = 0, obj = NULL; obj == NULL && (bkt) < (1 << name.bits); \
			(bkt)++)\
		hlist_for_each_entry_safe(obj, tmp, &name.table[bkt], member)
#define table_empty(_table)	__hash_empty(_table.table, (1 << _table.bits))

struct list {
	struct list_head	head;
	unsigned long		size;
	pthread_mutex_t		lock;
};

struct table {
	struct hlist_head	*table;
	unsigned long		size;
	unsigned int		bits;
	pthread_mutex_t		lock;
};

static inline int strcmp_nulls(const char *a, const char *b)
{
	if (a == b)
		return 0;
	if (!a)
		return -1;
	if (!b)
		return 1;

	return strcmp(a, b);
}

static inline int memcmp_nulls(const void *a, const void *b, size_t size)
{
	if (!a && b)
		return -1;
	if (a && !b)
		return 1;
	if (!a && !b)
		return 0;

	return memcmp(a, b, size);
}

static inline int ip6_zero_addr(void *addr)
{
	u64 *a = addr;

	return !a[0] && !a[1];
}

static inline int ip6_addr_equal(void *_a, void *_b)
{
	u64 *a = _a, *b = _b;

	return a[0] == b[0] && a[1] == b[1];
}

static inline int ip_zero_addr(void *addr)
{
	return *((u32 *)addr) == 0;
}

static inline int ip_addr_equal(void *a, void *b)
{
	return *((u32 *)a) == *((u32 *)b);
}

static inline bool ether_addr_equal(const u8 *addr1, const u8 *addr2)
{
	u32 fold = ((*(const u32 *)addr1) ^ (*(const u32 *)addr2)) |
		   ((*(const u16 *)(addr1 + 4)) ^ (*(const u16 *)(addr2 + 4)));

	return fold == 0;
}

static const u8 empty_mac[6] = {0};

static inline bool is_zero_ether_addr(const u8 *addr)
{
	return ether_addr_equal(addr, empty_mac);
}

static inline int ptomac(const char *str, u8 *m)
{
	if (sscanf(str, "%02hhx:%02hhx:%02hhx:%02hhx:%02hhx:%02hhx",
		   &m[0], &m[1], &m[2], &m[3], &m[4], &m[5]) != 6)
		return -EINVAL;

	return 0;
}

static inline const char *mactop(const u8 *m, char *str, int len)
{
	if (!str) {
		str = zalloc(18 * sizeof(*str));
		len = 18;
	}

	snprintf(str, len, "%02hhx:%02hhx:%02hhx:%02hhx:%02hhx:%02hhx",
		 m[0], m[1], m[2], m[3], m[4], m[5]);
	return str;
}

static inline char *format_mac(const u8 *mac)
{
	static char __thread buf[18];

	if (!mac)
		mac = empty_mac;

	mactop(mac, buf, sizeof(buf));

	return buf;
}

#endif /* _UTIL_H */
