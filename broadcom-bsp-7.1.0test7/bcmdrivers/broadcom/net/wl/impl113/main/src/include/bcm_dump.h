#ifndef __BCM_DUMP_H
#define __BCM_DUMP_H
/**
 * utility functions for dump collection in linux host driver.
 *
 * This aims to support both dump collection to file and dump
 * collection for tiny coredump.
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
 * <<Broadcom-WL-IPTag/Open:>>
 *
 * $Id: bcm_dump.h 852820 2025-02-28 16:40:59Z $
 */

/*
 * The bcm_dump helper functions are intended to be used
 * in host driver only and use linux api functions hence
 * we raise a build error here if used in another context
 * like firmware build.
 */
#ifndef BCMDRIVER
#error "bcm-dump utilities are only for driver code"
#endif
#ifdef DONGLEBUILD
#error "bcm-dump utilities not to be used for dongle firmware"
#endif

#include <typedefs.h>
#include <bcmutils.h>

/**
 * enum bcm_dump_type - type of data in dump
 *
 * @BCM_DUMPTYPE_TEXT: human-readable dump.
 * @BCM_DUMPTYPE_BINARY: binary dump data.
 */
enum bcm_dump_type {
	BCM_DUMPTYPE_TEXT,
	BCM_DUMPTYPE_BINARY
};

/**
 * struct bcm_dump_context - dump context shared between caller and callback.
 *
 * @type: type of data in dump.
 * @count: indicates number of times callback has been called before.
 * @strbuf: bcmstrbuf instance initialized for text dumps.
 * @buf: buffer provided by caller.
 * @bufsz: caller sets size of provided buffer; callback sets actual dump size.
 * @offset: offset used in multi-part dump (not to be modified by callback).
 * @more: callback can indicate it has more dump data.
 * @panic: dump collection executing in panic context.
 */
struct bcm_dump_context {
	enum bcm_dump_type type;
	uint count;
	bcmstrbuf_t strbuf;
	void *buf;
	uint bufsz;
	ulong offset;
	bool more;
	bool panic;
};

typedef int (*bcm_dump_collect_t)(void *drv, const char *name, struct bcm_dump_context *dump);
typedef int (*bcm_dump_store_t)(void *drv, const char *name, struct bcm_dump_context *dump);

/**
 * struct bcm_dump_cb_item - dump callback entry used in dump helpers
 *
 * @name: name of the dump.
 * @type: text or binary dump.
 * @callback: callback function providing the dump.
 * @level: dump level required to execute this dump.
 */
struct bcm_dump_cb_item {
	const char *name;
	enum bcm_dump_type type;
	bcm_dump_collect_t callback;
	uint8 level;
};

struct bcm_dump_iter;
struct tkcore_regdump_info;

struct bcm_dump_iter *bcm_dump_alloc_iter(osl_t *osh, void *drv,
		uint n_items, const struct bcm_dump_cb_item *items);
int bcm_dump_reset_iter(struct bcm_dump_iter *iter, uint8 level, bool panic,
	void *buf, uint bufsz);
void bcm_dump_free_iter(struct bcm_dump_iter *iter);
int bcm_dump_list(struct bcm_dump_iter *iter, bcmstrbuf_t *b, const char *name);
int bcm_dump_enable(struct bcm_dump_iter *iter, const char *name);
int bcm_dump_disable(struct bcm_dump_iter *iter, const char *name);
struct bcm_dump_context *bcm_dump_collect_next(struct bcm_dump_iter *iter);
int bcm_dump_store(struct bcm_dump_iter *iter, uint8 level, bcm_dump_store_t store_fn);
#ifdef CONFIG_BCM_TINY_KCORE
int bcm_dump_tkcore_next(struct bcm_dump_iter *iter,
		struct tkcore_regdump_info *rdi);
#else
static inline int bcm_dump_tkcore_next(struct bcm_dump_iter *iter,
		struct tkcore_regdump_info *rdi)
{
	return -ENOENT;
}
#endif

#endif /* __BCM_DUMP_H */
