/******************************************************************************
 *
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
#ifndef _UTIL_H
#define _UTIL_H

#include <stdlib.h>
#include <pthread.h>
#include <list.h>
#include <hashtable.h>
#include <locks.h>

struct field_printer {
	char *cur;
	char *sep_start;
	char *separator;
	char *fields_start;
	char *fields_end;
	char *buf;
};

/* exported functions */
ssize_t random_bytes(void *dst, size_t bytes);
void list_sort(struct list_head *head,
	       int (*cmp)(struct list_head *a, struct list_head *b));
int ptomac(const char *str, u8 *m);
const char *mactop(u8 *m, char *str, int len);
u64 ts_to_msec(struct timespec *ts);

#define DEFINE_FIELD_PRINTER(__name, __size, __separator) \
	char __##__name##_buf[__size]; \
	struct field_printer __name = { \
		.cur = __##__name##_buf, \
		.sep_start = __##__name##_buf, \
		.separator = __separator, \
		.fields_start = __##__name##_buf, \
		.fields_end = __##__name##_buf, \
		.buf = __##__name##_buf, \
	}

static inline void field_init(struct field_printer *printer)
{
	printer->cur = printer->buf;
	printer->sep_start = printer->buf;
}

static inline void field_restart_separator(struct field_printer *printer)
{
	printer->sep_start = printer->cur;
}

#define field_start(__printer, __fmt, ...) \
	do { \
		field_init(__printer); \
		field_sprintf(__printer, __fmt, ##__VA_ARGS__); \
		field_restart_separator(__printer); \
		(__printer)->fields_start = (__printer)->cur; \
		(__printer)->fields_end = (__printer)->cur; \
	} while (0)

#define field_end(__printer, __fmt, ...) \
	do { \
		(__printer)->fields_end = (__printer)->cur; \
		field_restart_separator(__printer); \
		field_sprintf(__printer, __fmt, ##__VA_ARGS__); \
	} while (0)

static inline void field_set_separator(struct field_printer *printer,
				       char *separator)
{
	printer->separator = separator;
}

static inline char *field_str(struct field_printer *printer)
{
	return printer->buf;
}

static inline int field_is_empty(struct field_printer *printer)
{
	return printer->fields_start == printer->fields_end;
}

void field_sprintf(struct field_printer *printer, char *fmt, ...);
void __field(char **pcur, const char *start, const char *sep, char *fmt, ...);

#define DEFINE_LIST(_name) \
	struct list _name = { \
		.head	= LIST_HEAD_INIT(_name.head), \
		.lock	= {.mutex = PTHREAD_RECURSIVE_MUTEX_INITIALIZER_NP}, \
	}
#define DECLARE_LIST(_name)	struct list _name
#define DEFINE_LIST_RWLOCK(_name) \
	struct list_rwlock _name = { \
		.head	= LIST_HEAD_INIT(_name.head), \
		.lock	= PTHREAD_RWLOCK_INITIALIZER, \
	}
#define DECLARE_LIST_RWLOCK(_name)	struct list_rwlock _name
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
#define FREE_LIST_RWLOCK(_list, _type) \
	do { \
		_type *entry, *tmp; \
		pthread_rwlock_wrlock(&_list.lock); \
		list_for_each_entry_safe(entry, tmp, &_list.head, node) { \
			list_del(&entry->node); \
			free(entry); \
		} \
		pthread_rwlock_unlock(&_list.lock); \
	} while (0)

#define DEFINE_TABLE(_name, _bits) \
	static DECLARE_HASHTABLE(_name##_table, _bits); \
	struct table _name = { \
		.table		= _name##_table, \
		.bits		= _bits, \
		.lock		= {.mutex = PTHREAD_RECURSIVE_MUTEX_INITIALIZER_NP}, \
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

struct list_rwlock {
	struct list_head	head;
	unsigned long		size;
	pthread_rwlock_t	lock;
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

static inline char *format_mac(u8 *mac)
{
	static char __thread buf[18];

	mactop(mac, buf, sizeof(buf));

	return buf;
}

static inline int is_zero_ts(struct timespec *ts)
{
	return !ts->tv_sec && !ts->tv_nsec;
}

static inline void tscpy(struct timespec *dst, struct timespec *src)
{
	memcpy(dst, src, sizeof(*src));
}

/* is the current time >= start + sec */
static inline int
is_after_sec(struct timespec *start, struct timespec *cur, int sec)
{
	if (cur->tv_sec < start->tv_sec + sec)
		return 0;
	else if (cur->tv_sec > start->tv_sec + sec)
		return 1;
	else if (cur->tv_nsec >= start->tv_nsec)
		return 1;
	else
		return 0;
}

#define file_for_each_line(__file, __line, __len, __ret) \
	for (__line = NULL, __ret = getline(&(__line), &(__len), __file); \
	     __ret >= 0 && line; \
	     __ret = getline(&(__line), &(__len), __file))

int kernel_module_is_loaded(const char *name);

#define atomic_read(p)		__atomic_load_n(p, __ATOMIC_ACQUIRE)
#define atomic_set(p, val)	__atomic_store_n(p, val, __ATOMIC_RELEASE)
#define atomic_add(p, val)	__atomic_add_fetch(p, val, __ATOMIC_RELEASE)
#define atomic_sub(p, val)	__atomic_sub_fetch(p, val, __ATOMIC_RELEASE)
#define atomic_inc(p)		__atomic_add_fetch(p, 1, __ATOMIC_RELEASE)
#define atomic_dec(p)		__atomic_sub_fetch(p, 1, __ATOMIC_RELEASE)
#define atomic_sync()		__atomic_thread_fence(__ATOMIC_RELEASE)
#define atomic_sync_signal()	__atomic_signal_fence(__ATOMIC_RELEASE)

#endif /* _UTIL_H */
