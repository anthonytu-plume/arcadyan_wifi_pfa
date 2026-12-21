/**
 * utility functions for dump collection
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
 * $Id: bcm_dump.c 879014 2026-09-15 12:13:04Z $
 */
#define pr_fmt(_fmt)	"[%s] %s: " _fmt, KBUILD_MODNAME, __FUNCTION__

#include <linux/printk.h>
#include <linux/string.h>
#include <linux/slab.h>
#include <bcm_tkcore.h>
#include <bcm_dump.h>
#include <bcm_context.h>
#include <bcmutils.h>
#if defined(BCM_ROUTER) && !defined(CMWIFI)
#include <flash_common.h>
#endif

#define UBOOT_DUMP_BLACKLIST		"wlan_dump_blacklist"
#define UBOOT_PANIC_DUMP_BLACKLIST	"wlan_panicdump_blacklist"
#define UBOOT_BLACKLIST_LENGTH		(128)

#define MAX_DUMP_NAME_LENGTH		(50)
#define BCM_DUMP_BUFSZ			(1024 * 1024)
#define BCM_DUMP_MULTIPART_LIMIT	(50)

struct bcm_dump_iter {
	struct bcm_dump_context dump;
	osl_t *osh;
	uint orig_bufsz;
	uint8 level;
	void *drv;
	uint cur_item;
	uint n_items;
	const struct bcm_dump_cb_item *items;
	ulong *dump_disabled;
};

static void bcm_dump_uboot_blacklist_apply(struct bcm_dump_iter *iter, const char *blacklist_name)
{
#if defined(BCM_ROUTER) && !defined(CMWIFI)
	char blacklist[UBOOT_BLACKLIST_LENGTH] = { 0 };
	char *dumpname;
	char *delim;
	int res;

	if (in_panic(iter->osh))
		res = eNvramGet((char *)blacklist_name, blacklist, sizeof(blacklist));
	else
		res = eNvramGetLocked((char *)blacklist_name, blacklist, sizeof(blacklist));
	if (res < 0) {
		pr_err("can not blacklist: res=%d\n", res);
		blacklist[UBOOT_BLACKLIST_LENGTH - 1] = '\0';
	}
	if (blacklist[0] == '\0') {
		pr_debug("no blacklist specified\n");
		return;
	}
	pr_info("blacklist=%s\n", blacklist);
	dumpname = &blacklist[0];
	delim = strchr(dumpname, ',');
	while (delim) {
		*delim = '\0';
		if (dumpname[0] != '\0' && bcm_dump_disable(iter, dumpname) != BCME_OK) {
			pr_err("unknown dump %s in blacklist\n", dumpname);
		}
		dumpname = delim + 1;
		delim = strchr(dumpname, ',');
	}
	if (dumpname[0] != '\0' && bcm_dump_disable(iter, dumpname) != BCME_OK) {
		pr_err("unknown dump %s in blacklist\n", dumpname);
	}
#endif /* BCM_ROUTER && !CMWIFI */
}

struct bcm_dump_iter *bcm_dump_alloc_iter(osl_t *osh, void *drv,
		uint n_items, const struct bcm_dump_cb_item *items)
{
	struct bcm_dump_iter *iter;

	iter = MALLOCZ(osh, sizeof(*iter));
	if (!iter) {
		return NULL;
	}
	iter->dump_disabled = MALLOCZ(osh, DIV_ROUND_UP(n_items, NBITS(ulong)) * sizeof(ulong));
	if (!iter->dump_disabled) {
		MFREE(osh, iter, sizeof(*iter));
		return NULL;
	}

	iter->osh = osh;
	iter->drv = drv;
	iter->cur_item = (uint)-1;
	iter->n_items = n_items;
	iter->items = items;
	bcm_dump_uboot_blacklist_apply(iter, UBOOT_DUMP_BLACKLIST);

	return iter;
}

int bcm_dump_reset_iter(struct bcm_dump_iter *iter, uint8 level, bool panic,
	void *buf, uint bufsz)
{
	if (panic) {
		bcm_dump_uboot_blacklist_apply(iter, UBOOT_PANIC_DUMP_BLACKLIST);
	}
	iter->cur_item = (uint)-1;
	iter->level = level;
	iter->dump.offset = 0;
	iter->dump.panic = panic;
	if (!buf) {
		if (!iter->dump.buf || !iter->orig_bufsz) {
			pr_err("no valid buffer setup\n");
			return BCME_BADARG;
		}
		iter->dump.bufsz = iter->orig_bufsz;
	} else {
		iter->dump.buf = buf;
		iter->dump.bufsz = iter->orig_bufsz = bufsz;
	}
	pr_debug("level %u bufsz %u", level, iter->orig_bufsz);
	return BCME_OK;
}

void bcm_dump_free_iter(struct bcm_dump_iter *iter)
{
	osl_t *osh;

	if (!iter) {
		return;
	}
	osh = iter->osh;
	MFREE(osh, iter->dump_disabled, DIV_ROUND_UP(iter->n_items, NBITS(ulong)) * sizeof(ulong));
	MFREE(osh, iter, sizeof(*iter));
}

static const struct bcm_dump_cb_item *
bcm_dump_lookup_item(struct bcm_dump_iter *iter, const char *name)
{
	const struct bcm_dump_cb_item *item = &iter->items[0];
	int i;

	for (i = 0; i < iter->n_items; i++, item++) {
		if (!strncmp(item->name, name, MAX_DUMP_NAME_LENGTH)) {
			return item;
		}
	}
	return NULL;
}

static struct bcm_dump_context *
bcm_dump_collect_data(struct bcm_dump_iter *iter, const struct bcm_dump_cb_item *item)
{
	bool text_dump = iter->dump.type == BCM_DUMPTYPE_TEXT;
	ulong dump_offset = iter->dump.offset;
	int res;

	if (text_dump) {
		bcm_binit(&iter->dump.strbuf, iter->dump.buf, iter->orig_bufsz);
	}
	iter->dump.bufsz = iter->orig_bufsz;
	pr_debug("call %s dump callback (offset=%lu)\n", item->name, iter->dump.offset);
	res = item->callback(iter->drv, item->name, &iter->dump);
	/* callback should not update the dump offset */
	ASSERT(iter->dump.offset == dump_offset);
	if (res != BCME_OK) {
		pr_err("%s failed %s dump (err=%d)\n",
			iter->dump.more ? "truncate" : "skip", item->name, res);
		iter->dump.bufsz = 0;
		iter->dump.more = FALSE;
	} else if (text_dump) {
		iter->dump.bufsz = strnlen(iter->dump.buf, iter->orig_bufsz);
	}
	iter->dump.count++;
	ASSERT(iter->dump.count <= BCM_DUMP_MULTIPART_LIMIT);
	if (iter->dump.count > BCM_DUMP_MULTIPART_LIMIT) {
		pr_warn("abort excessive %s dump\n", item->name);
		iter->dump.more = FALSE;
	}
	iter->dump.offset = dump_offset + iter->dump.bufsz;
	return &iter->dump;
}

int bcm_dump_list(struct bcm_dump_iter *iter, bcmstrbuf_t *b, const char *name)
{
	const struct bcm_dump_cb_item *item;
	uint i, disabled;

	if (name[0] != 0) {
		item = bcm_dump_lookup_item(iter, name);
		if (!item) {
			return BCME_NOTFOUND;
		}
		i = item - &iter->items[0];
		disabled = test_bit(i, iter->dump_disabled);
		bcm_bprintf(b, "%-25s level=%-6u state=%s\n", item->name, item->level,
			disabled ? "OFF" : "ON");
		return BCME_OK;
	}
	for (i = 0, item = &iter->items[0]; i < iter->n_items; i++, item++) {
		disabled = test_bit(i, iter->dump_disabled);
		bcm_bprintf(b, "%-25s level=%-6u state=%s\n", item->name, item->level,
			disabled ? "OFF" : "ON");
	}
	if (!b->size) {
		return BCME_BUFTOOSHORT;
	}
	return BCME_OK;
}

int bcm_dump_enable(struct bcm_dump_iter *iter, const char *name)
{
	const struct bcm_dump_cb_item *item;
	int index;

	item = bcm_dump_lookup_item(iter, name);
	if (!item) {
		return BCME_NOTFOUND;
	}
	index = item - &iter->items[0];
	clear_bit(index, iter->dump_disabled);
	return BCME_OK;
}

int bcm_dump_disable(struct bcm_dump_iter *iter, const char *name)
{
	const struct bcm_dump_cb_item *item;
	int index;

	item = bcm_dump_lookup_item(iter, name);
	if (!item) {
		return BCME_NOTFOUND;
	}
	index = item - &iter->items[0];
	set_bit(index, iter->dump_disabled);
	return BCME_OK;
}

static const struct bcm_dump_cb_item *
bcm_dump_next_item(struct bcm_dump_iter *iter)
{
	const struct bcm_dump_cb_item *item;
	bool skip;

	if (!iter->dump.buf || !iter->orig_bufsz) {
		pr_err("no valid buffer setup\n");
		return NULL;
	}
	if (iter->dump.more == TRUE) {
		return &iter->items[iter->cur_item];
	}

	/* traverse to next enabled dump item */
	do {
		skip = FALSE;

		iter->cur_item++;
		if (iter->cur_item >= iter->n_items) {
			return NULL;
		}
		item = &iter->items[iter->cur_item];
		if (test_bit(iter->cur_item, iter->dump_disabled)) {
			pr_debug("skip disabled dump %s\n", item->name);
			skip = TRUE;
		} else if (item->level > iter->level) {
			pr_debug("dump %s level %u skipped: req=%u\n",
				item->name, item->level, iter->level);
			skip = TRUE;
		}
	} while (skip);

	/* reset offset for next dump */
	iter->dump.count = 0;
	iter->dump.offset = 0;
	iter->dump.type = item->type;
	return item;
}

struct bcm_dump_context *bcm_dump_collect_next(struct bcm_dump_iter *iter)
{
	const struct bcm_dump_cb_item *item;

	item = bcm_dump_next_item(iter);
	if (!item) {
		pr_debug("done\n");
		return NULL;
	}
	return bcm_dump_collect_data(iter, item);
}

int bcm_dump_store(struct bcm_dump_iter *iter, uint8 level, bcm_dump_store_t store_fn)
{
	struct bcm_dump_context *ctx;
	void *buf = kzalloc(BCM_DUMP_BUFSZ, GFP_KERNEL);
	int res = BCME_OK;

	if (!buf) {
		pr_err("failed to allocate dump buffer\n");
		return BCME_NOMEM;
	}

	res = bcm_dump_reset_iter(iter, level, FALSE, buf, BCM_DUMP_BUFSZ);
	if (res != BCME_OK) {
		kfree(buf);
		return res;
	}

	while (res == BCME_OK) {
		ctx = bcm_dump_collect_next(iter);
		if (!ctx) {
			break;
		}
		if (!ctx->bufsz) {
			continue;
		}
		res = store_fn(iter->drv, iter->items[iter->cur_item].name, ctx);
	}

	/* clear dump buffer in iterator */
	iter->dump.buf = NULL;
	iter->dump.bufsz = 0;
	kfree(buf);
	return 0;
}

#ifdef CONFIG_BCM_TINY_KCORE
int bcm_dump_tkcore_next(struct bcm_dump_iter *iter,
		struct tkcore_regdump_info *rdi)
{
	const struct bcm_dump_cb_item *item;
	struct bcm_dump_context *dump;

	item = bcm_dump_next_item(iter);
	if (!item) {
		pr_debug("done\n");
		return -ENOENT;
	}
	dump = bcm_dump_collect_data(iter, item);
	rdi->id = item->name;
	rdi->type = (enum tkcore_regdump_type)dump->type;
	rdi->more = dump->more;
	rdi->bufsz = dump->bufsz;
	/* ignore offset from dump context */
	rdi->offset += rdi->bufsz;
	return 0;
}
#endif /* CONFIG_BCM_TINY_KCORE */
