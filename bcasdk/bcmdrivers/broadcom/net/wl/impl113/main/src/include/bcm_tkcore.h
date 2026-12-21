/*
 * Interface to tiny kernel coredump facility available on some platforms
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
 * $Id: bcm_tkcore.h 877173 2026-08-10 18:25:07Z $
 */

#ifndef __BCM_TKCORE_H
#define __BCM_TKCORE_H

#define TKCORE_API_SELECT	(3)

#if defined(CONFIG_BCM_TINY_KCORE)
#include <linux/tiny_kcore.h>
#if (TKCORE_REGDUMP_VERSION == 1)
#error "TKCORE_REGDUMP V1 is not supported on this branch"
#endif /* TKCORE_REGDUMP_VERSION == 1 */
#if (TKCORE_API_VERSION == 3)
/*
 * size parameter was added in TKCORE_API_VERSION(4) which
 * can not be mapped to the old version as it would capture
 * the full nbuff payload which will increase the coredump
 * to not so tiny proportions. Hence we make it a NOP and
 * the function is only usable when SDK provides version 4.
 * */
static inline void tkcore_add_nbuff_nop(void *nb, size_t size) {}
static inline void tkcore_remove_nbuff_nop(void *nb, size_t size) {}
#define tkcore_add_nbuff	tkcore_add_nbuff_nop
#define tkcore_remove_nbuff	tkcore_remove_nbuff_nop
#endif /* TKCORE_API_VERSION == 3 */
#else
struct tkcore_alloc_entry;
struct tkcore_regdump_info;
struct tkcore_alloc_iter_info;
struct module;
struct task_struct;

static inline void tkcore_save_all_cpu_state(void) {}
static inline void tkcore_add_module(struct module *mod) {}
static inline void tkcore_remove_module(struct module *mod) {}
static inline void tkcore_add_task(struct task_struct *tsk) {}
static inline void tkcore_remove_task(struct task_struct *tsk) {}
static inline void tkcore_add_alloc_iterator(struct tkcore_alloc_iter_info *aii) {}
static inline void tkcore_remove_alloc_iterator(void *ctx) {}
static inline void tkcore_add_dev_register_dumper(void *ctx,
	size_t dump_buf_size, unsigned char inst_id,
	int (*dev_regdump_fn)(void *ctx, uint iter, struct tkcore_regdump_info *rdi)) {}
static inline void tkcore_remove_dev_register_dumper(void *ctx) {}
static inline void tkcore_add_mem_entry(const void *addr, size_t size) {}
static inline void tkcore_remove_mem_entry(const void *addr, size_t size) {}
static inline void tkcore_add_nbuff(void *nb, size_t size) {}
static inline void tkcore_remove_nbuff(void *nb, size_t size) {}
#endif /* CONFIG_BCM_TINY_KCORE */

#endif /* __BCM_TKCORE_H */
