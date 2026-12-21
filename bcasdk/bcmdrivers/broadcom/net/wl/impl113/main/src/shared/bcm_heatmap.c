/** \file bcm_heatmap.c
 *
 * DRF via Address Sanitization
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
 * $Id$
 */
#include <bcm_heatmap.h>
#include <bcmutils.h>
#include <bcmdefs.h>

#ifndef BCM_HEATMAP_LIST
#if defined(DONGLEBUILD)
#define BCM_HEATMAP_LIST "scb", "scb_sec", "bsscfg", "txflow", "rxflow", "bsscfg_sec"
#else /* DONGLEBUILD */
#define BCM_HEATMAP_LIST "scb", "scb_sec", "bsscfg", "txflow", "rxflow", \
			"wkb", "skb", "bsscfg_sec"
#endif /* DONGLEBUILD */
#endif /* !BCM_HEATMAP_LIST */

#define noasan ATTRIBUTE_NO_SANITIZE_ADDRESS

/*
 * tracked_data points to blocks of memory that contain instances of the tracked
 * structure type. For example, if you are tracking SCBs, these will have the
 * base and the end address of various "struct scb" pointers in memory. The name
 * is set during registration and used as a key. namelen is the length of the
 * name, including the terminating null character.
 */
typedef struct {
	uptr base;
	uptr end;
	const char *name;
	uint16 namelen;
	bool occupied;
	bool st_chk;
} tracked_data;

typedef struct {
	uint16 off;
	uint16 sz;
	const char *name;
	uint16 namelen;
} bucket_member;

#define MAX_TRACKED_MEMBERS 64
/*
 * When a unique data structure (denoted by 'name') is registered for the first
 * time, we create a heatmap_bucket and allocate 8 bytes for each byte of the
 * tracked data structure. These 8 bytes, 'stats', correspond to load and store
 * stats of each byte of the data structure itself. The loads and stores
 * alternate in stats. So the layout is:
 * MSB ... store[2] load[2] store[1] load[1] store[0] load[0] (load[0] is LSB)
 */
typedef struct {
	const char *name;
	uint32 len;
	bucket_member members[MAX_TRACKED_MEMBERS];
	uint16 member_count;
	uint32 *stats;
} heatmap_bucket;

/*
 * At most MAX_TRACKED number of instances of any data structure kind is
 * tracked. This is to limit overhead and processing/looping.
 */
#define MAX_TRACKED 80

/*
 * You can track at most MAX_REGISTERED number of unique data structures. In
 * most cases, we will need 1 or 2. For example "scb primaries" and "scb
 * secondaries".
 */
#define MAX_REGISTERED 12

typedef struct {
	tracked_data tracked[MAX_TRACKED];
	heatmap_bucket bucket[MAX_REGISTERED];
	uint16 tracked_cnt;
	uint16 registered_name_cnt;
	bool enabled;
	/*
	 * Using the BCM_HEATMAP_LIST env/make variable, passed to us as a
	 * macro, you can designate which type of things you want to track.
	 */
	const char *allowed[];
} heatmap_info;

/* global context for heatmap accounting */
heatmap_info d = { .allowed = { BCM_HEATMAP_LIST, 0 } };

static heatmap_bucket * noasan find_bucket(const char *name, uint16 len)
{
	uint16 i = 0;
	for (; i < d.registered_name_cnt; i++) {
		if (!strncmp(d.bucket[i].name, name, len)) {
			return &d.bucket[i];
		}
	}
	return NULL;
}

#define STATS_INDEX(off, t) (HEATMAP_MAX_TYPES * (off) + (t))

static void noasan update_bucket(heatmap_bucket *b, uint32 offset, heatmap_type t)
{
	if (b->stats) {
		b->stats[STATS_INDEX(offset, t)]++;
	}
}

static void noasan heatmap_report(uptr p, heatmap_type t)
{
	uint16 i = 0;
	if (!d.enabled) {
		return;
	}
	for (i = 0; i < MAX_TRACKED; i++) {
		if (!d.tracked[i].occupied) {
			continue;
		}
		if (p >= d.tracked[i].base && p < d.tracked[i].end) {
			heatmap_bucket *b = find_bucket(d.tracked[i].name, d.tracked[i].namelen);
			if (b) {
				update_bucket(b, p - d.tracked[i].base, t);
				if (d.tracked[i].st_chk && (t ==  HEATMAP_STORE)) {
					OSL_SYS_HALT();
				}
			}
			return;
		}
	}
}

static inline bool noasan registration_limit_reached(void)
{
	return d.registered_name_cnt == MAX_REGISTERED;
}

static inline bool noasan tracked_limit_reached(void)
{
	return d.tracked_cnt == MAX_TRACKED;
}

static inline bool noasan max_members_marked(heatmap_bucket *b)
{
	return b->member_count == MAX_TRACKED_MEMBERS;
}

static void noasan alloc_stats(heatmap_bucket *b, size_t len)
{
	b->stats = MALLOCZ(NULL, HEATMAP_MAX_TYPES * len * sizeof(*(b->stats)));
	ASSERT(b->stats);
	b->len = len;
}

static heatmap_bucket * noasan register_name(const char *name, size_t len)
{
	heatmap_bucket *b = &d.bucket[d.registered_name_cnt];

	if (len) {
		alloc_stats(b, len);
	}
	b->name = name;
	d.registered_name_cnt++;
	return b;
}

/* Return the number of rows printed, 0 or 1 */
static uint16 noasan dump_row(struct bcmstrbuf *b, const char *container,
		const char *name, uint16 reloffset,
		uint16 offset, uint32 val, char *access)
{
	if (val) {
		bcm_bprintf(b, "%10s | %24s | %2s | %5u | %5u | %10u\n",
				container, name, access, reloffset, offset, val);
		return 1;
	}
	return 0;
}

static const char * noasan get_name(heatmap_bucket *b, uint16 i, uint16 *normalized_offset)
{
	/* if there is an offset at this offset, print its name */
	int16 j = 0;
	for (; j < b->member_count; j++) {
		bucket_member *m = &b->members[j];

		if ((m->off <= i) && ((m->off + m->sz) > i)) {
			*normalized_offset = i - m->off;
			return m->name;
		}
	}
	*normalized_offset = i;
	return b->name;
}

static uint16 noasan dump_bucket(struct bcmstrbuf *b, heatmap_bucket *bkt, heatmap_type t,
		uint16 max_printable)
{
	static uint16 i = 0;
	uint16 j = 0, printed = 0;

	for (; i < bkt->len; i++) {
		const char *n;
		j = i;
		n = get_name(bkt, i, &j);
		if ((t == HEATMAP_LOAD) || (t == HEATMAP_MAX_TYPES)) {
			printed += dump_row(b, bkt->name, n, j, i,
					bkt->stats[STATS_INDEX(i, HEATMAP_LOAD)], "ld");
		}
		if ((t == HEATMAP_STORE) || (t == HEATMAP_MAX_TYPES)) {
			printed += dump_row(b, bkt->name, n, j, i,
					bkt->stats[STATS_INDEX(i, HEATMAP_STORE)], "st");
		}
		if (printed >= max_printable) {
			i++;
			return printed;
		}
	}
	/* reset the index if we printed everything we wanted to */
	i = 0;
	return printed;
}

static bool noasan already_marked(heatmap_bucket *b, const char *mark, uint16 marklen, uint16 off)
{
	int16 j = 0;
	for (; j < b->member_count; j++) {
		bucket_member *m = &b->members[j];

		if (marklen != m->namelen) {
			continue;
		}
		if (!strncmp(m->name, mark, marklen) && m->off == off) {
			return TRUE;
		}
	}
	return FALSE;
}

static bool noasan name_allowed(const char *n, uint16 nl)
{
	uint8 i = 0;

	/* command line supplied names start with user_ */
	if (!strncmp(n, "user_", sizeof("user_") - 1)) {
		return TRUE;
	}

	for (i = 0; d.allowed[i]; i++) {
		if (!strncmp(d.allowed[i], n, nl)) {
			return TRUE;
		}
	}
	return FALSE;
}

static void noasan print_separator(struct bcmstrbuf *b)
{
	int i = 0;
	for (; i < 72; i++) {
		bcm_bprintf(b, "-");
	}
	bcm_bprintf(b, "\n");
}

static void noasan print_tracked(struct bcmstrbuf *b)
{
	uint16 i = 0;

	print_separator(b);
	bcm_bprintf(b, "%16s |   %8s |   %8s|   %s\n",
			"tracked: name", "base", "end", "st_chk");
	print_separator(b);

	for (i = 0; i < MAX_TRACKED; i++) {
		if (!d.tracked[i].occupied) {
			continue;
		}
		bcm_bprintf(b, "%16s | 0x%08x | 0x%08x | %d\n",
				d.tracked[i].name,
				d.tracked[i].base,
				d.tracked[i].end,
				d.tracked[i].st_chk);
	}
}

static void noasan print_registered(struct bcmstrbuf *b)
{
	uint16 i = 0;

	print_separator(b);
	bcm_bprintf(b, "%16s | %10s | %10s | %10s\n",
			"registered: name", "len", "members", "tracking?");
	print_separator(b);

	for (i = 0; i < d.registered_name_cnt; i++) {
		bcm_bprintf(b, "%16s | %10u | %10u | %10s\n",
				d.bucket[i].name,
				d.bucket[i].len,
				d.bucket[i].member_count,
				d.bucket[i].stats ? "yes" : "no");
	}
}

static void noasan print_members(struct bcmstrbuf *b)
{
	uint16 i = 0, j = 0;

	for (i = 0; i < d.registered_name_cnt; i++) {
		if (!d.bucket[i].member_count) {
			continue;
		}
		print_separator(b);
		bcm_bprintf(b, "%16s | %30s | %8s | %8s\n",
				"member:name", "name", "offset", "size");
		print_separator(b);

		for (j = 0; j < d.bucket[i].member_count; j++) {
			bcm_bprintf(b, "%16s | %30s | %8u | %8u\n",
					d.bucket[i].name,
					d.bucket[i].members[j].name,
					d.bucket[i].members[j].off,
					d.bucket[i].members[j].sz);
		}
	}
}

static uint16 noasan first_free_index(void)
{
	uint16 i = 0;

	for (i = 0; i < MAX_TRACKED && d.tracked[i].occupied; i++) {
	}
	return i;
}

/*
 * Public API: When an SCB is initialized in sysmem, register it with the DASAN
 * system.
 */
static void noasan _heatmap_register(uptr base, size_t len, const char *name,
		uint16 namelen, bool st_chk)
{
	heatmap_bucket *b;
	uint16 t;

	if (tracked_limit_reached() || !name_allowed(name, namelen)) {
		return;
	}

	if (!(b = find_bucket(name, namelen))) {
		if (registration_limit_reached()) {
			return;
		}
		register_name(name, len);
	} else {
		/*
		 * if offsets have been marked before any instance has been
		 * registered, we will have a name, but no length. So even when
		 * we find an initialized bucket, put down the length of the
		 * structure on an actual instance registration.
		 */
		if (!b->stats) {
			alloc_stats(b, len);
		}
	}

	t = first_free_index();

	d.tracked[t].base = base;
	d.tracked[t].end = base + len;
	d.tracked[t].name = name;
	d.tracked[t].occupied = TRUE;
	d.tracked[t].st_chk = st_chk;
	d.tracked[t].namelen = namelen;
	d.tracked_cnt++;
}

void noasan heatmap_register(uptr base, size_t len, const char *name, uint16 namelen)
{
	_heatmap_register(base, len, name, namelen, FALSE);
}

void noasan heatmap_unregister(uptr base)
{
	uint16 i = 0;

	for (i = 0; i < MAX_TRACKED; i++) {
		if (!d.tracked[i].occupied) {
			continue;
		}
		if (d.tracked[i].base == base) {
			 d.tracked[i].occupied = FALSE;
			 d.tracked_cnt--;
			 return;
		}
	}
}

void noasan heatmap_mark_offset(uint16 off, uint16 sz, const char *name, uint16 namelen,
		const char *mark, uint16 marklen)
{
	heatmap_bucket *b;

	if (!name_allowed(name, namelen)) {
		return;
	}

	if (!(b = find_bucket(name, namelen))) {
		if (registration_limit_reached()) {
			return;
		}
		/*
		 * you're allowed to mark offset before any instances have been
		 * registered.
		 */
		b = register_name(name, 0);
	}
	if (max_members_marked(b)) {
		return;
	}
	if (!already_marked(b, mark, marklen, off)) {
		b->members[b->member_count].off = off;
		b->members[b->member_count].sz = sz;
		b->members[b->member_count].name = mark;
		b->members[b->member_count].namelen = marklen;
		b->member_count++;
	}
}

void noasan heatmap_set(bool enable)
{
	d.enabled = enable;
}

void noasan heatmap_clr(char *name, uint16 namelen)
{
	uint16 i = 0;
	for (; i < d.registered_name_cnt; i++) {
		if (((name && !strncmp(d.bucket[i].name, name, namelen)) ||
			(!name && d.bucket[i].len)) && d.bucket[i].stats) {
			bzero(d.bucket[i].stats, HEATMAP_MAX_TYPES * d.bucket[i].len *
					sizeof(*(d.bucket[i].stats)));
		}
	}
}

void noasan heatmap_dump_info(struct bcmstrbuf *b)
{
	bcm_bprintf(b, "Status: %s\n", d.enabled ? "enabled" : "disabled");

	if (d.tracked_cnt) {
		print_tracked(b);
	}

	if (d.registered_name_cnt) {
		print_registered(b);
		print_members(b);
	}
}

/*
 * How many rows can we print before we exhaust the dongle's 16K buffer?
 * Assume we don't exceed 80 characters per row because we're good citizens.
 * So the math is:
 * 16383 / 80 = 204
 * Reserve a couple of lines for bad math and the continuation character,
 * we have 202
 */
#define MAX_ROWS_PRINTABLE 202
int noasan heatmap_dump(struct bcmstrbuf *b, char *name, uint16 namelen, heatmap_type t)
{
	static uint16 i = 0;
	uint16 printed = 0;
	for (; i < d.registered_name_cnt; i++) {
		if (!namelen || !strncmp(d.bucket[i].name, name, namelen)) {
			printed += dump_bucket(b, &d.bucket[i], t, MAX_ROWS_PRINTABLE - printed);

			if (printed >= MAX_ROWS_PRINTABLE) {
				bcm_bprintf(b, "%c", 0xff);
				return 0;
			}
		}
	}

	i = 0;
	return 0;
}

/*
 * Standard ASAN API, in the __asan namespace
 */
#define __ASAN_FUNC(type, sz, TYPE)                           \
	void noasan __asan_report_##type##sz(uptr p)                 \
	{                                                     \
		heatmap_report(p, HEATMAP_##TYPE);                \
	}                                                     \
	void noasan __asan_##type##sz(uptr p)                        \
	{                                                     \
		heatmap_report(p, HEATMAP_##TYPE);                \
	}

__ASAN_FUNC(load, 1, LOAD);
__ASAN_FUNC(load, 2, LOAD);
__ASAN_FUNC(load, 4, LOAD);
__ASAN_FUNC(load, 8, LOAD);
__ASAN_FUNC(load, 16, LOAD);
__ASAN_FUNC(store, 1, STORE);
__ASAN_FUNC(store, 2, STORE);
__ASAN_FUNC(store, 4, STORE);
__ASAN_FUNC(store, 8, STORE);
__ASAN_FUNC(store, 16, STORE);

void noasan __asan_report_load_n(uptr p, size_t sz)
{
	heatmap_report(p, HEATMAP_LOAD);
}

void noasan __asan_report_store_n(uptr p, size_t sz)
{
	heatmap_report(p, HEATMAP_STORE);
}

void noasan __asan_loadN(uptr p, size_t sz)
{
	heatmap_report(p, HEATMAP_LOAD);
}

void noasan __asan_storeN(uptr p, size_t sz)
{
	heatmap_report(p, HEATMAP_STORE);
}

/* Stubs for unused __asan interface */
void noasan __asan_stack_free_0(uptr u, size_t sz) {}
void noasan __asan_stack_free_1(uptr u, size_t sz) {}
void noasan __asan_stack_free_2(uptr u, size_t sz) {}
void noasan __asan_stack_free_3(uptr u, size_t sz) {}
void noasan __asan_stack_free_4(uptr u, size_t sz) {}
void noasan __asan_stack_free_5(uptr u, size_t sz) {}
void noasan __asan_stack_free_6(uptr u, size_t sz) {}
void noasan __asan_stack_free_7(uptr u, size_t sz) {}
uptr noasan __asan_stack_malloc_0(size_t sz) { return 0; }
uptr noasan __asan_stack_malloc_1(size_t sz) { return 0; }
uptr noasan __asan_stack_malloc_2(size_t sz) { return 0; }
uptr noasan __asan_stack_malloc_3(size_t sz) { return 0; }
uptr noasan __asan_stack_malloc_4(size_t sz) { return 0; }
uptr noasan __asan_stack_malloc_5(size_t sz) { return 0; }
uptr noasan __asan_stack_malloc_6(size_t sz) { return 0; }
uptr noasan __asan_stack_malloc_7(size_t sz) { return 0; }
void noasan __asan_unpoison_stack_memory(uptr addr, size_t size) {}
void noasan __asan_version_mismatch_check_v8() {}
int __asan_option_detect_stack_use_after_return;
void noasan __aeabi_unwind_cpp_pr0() {}
void noasan __aeabi_unwind_cpp_pr1() {}
void noasan __asan_init() {}
void noasan __asan_poison_stack_memory(uptr addr, uptr size) {}
void noasan __asan_register_globals(__asan_global *globals, uptr n) {}
void noasan __asan_unregister_globals(uptr a, uptr b) {}
void noasan __asan_handle_no_return(void) {}
void noasan __asan_allocas_unpoison(void * a, size_t b) {}
void noasan __asan_alloca_poison(void * a, size_t b) {}
