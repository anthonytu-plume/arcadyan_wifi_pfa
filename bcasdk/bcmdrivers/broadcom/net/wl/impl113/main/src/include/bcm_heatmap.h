/** \file bcm_heatmap.h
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
#ifndef __bcm_heatmap_h__
#define __bcm_heatmap_h__
#include <typedefs.h>
#include <bcmutils.h>

typedef unsigned long uptr;
typedef struct __asan_global {
	uptr beg;			// The address of the global.
	uptr size;			// The original size of the global.
	uptr size_with_redzone;		// The size with the redzone.
	const char *name;		// Name as a C string.
	const char *module_name;	// Module name as a C string. This pointer is a
					// unique identifier of a module.
	uptr has_dynamic_init;		// Non-zero if the global has dynamic initializer.
} __asan_global;

typedef enum {
	HEATMAP_LOAD = 0,
	HEATMAP_STORE = 1,
	HEATMAP_MAX_TYPES
} heatmap_type;

#ifdef BCM_HEATMAP
void __aeabi_unwind_cpp_pr0(void);
void __aeabi_unwind_cpp_pr1(void);
void __asan_init(void);
extern int __asan_option_detect_stack_use_after_return;
void __asan_poison_stack_memory(uptr addr, uptr size);
void __asan_register_globals(__asan_global *globals, uptr n);
void __asan_unregister_globals(uptr a, uptr b);
void __asan_version_mismatch_check_v8(void);
void __asan_version_mismatch_check_v8(void);

void __asan_load1(uptr p);
void __asan_load2(uptr p);
void __asan_load4(uptr p);
void __asan_load8(uptr p);
void __asan_load16(uptr p);
void __asan_loadN(uptr p, size_t sz);

void __asan_store1(uptr p);
void __asan_store2(uptr p);
void __asan_store4(uptr p);
void __asan_store8(uptr p);
void __asan_store16(uptr p);
void __asan_storeN(uptr p, size_t sz);

void __asan_report_load1(uptr p);
void __asan_report_load2(uptr p);
void __asan_report_load4(uptr p);
void __asan_report_load8(uptr p);
void __asan_report_load16(uptr p);
void __asan_report_load_n(uptr p, size_t sz);

void __asan_report_store1(uptr p);
void __asan_report_store2(uptr p);
void __asan_report_store4(uptr p);
void __asan_report_store8(uptr p);
void __asan_report_store16(uptr p);
void __asan_report_store_n(uptr p, size_t sz);

void __asan_stack_free_0(uptr, size_t);
void __asan_stack_free_1(uptr, size_t);
void __asan_stack_free_2(uptr, size_t);
void __asan_stack_free_3(uptr, size_t);
void __asan_stack_free_4(uptr, size_t);
void __asan_stack_free_5(uptr, size_t);
void __asan_stack_free_6(uptr, size_t);
void __asan_stack_free_7(uptr, size_t);

uptr __asan_stack_malloc_0(size_t);
uptr __asan_stack_malloc_1(size_t);
uptr __asan_stack_malloc_2(size_t);
uptr __asan_stack_malloc_3(size_t);
uptr __asan_stack_malloc_4(size_t);
uptr __asan_stack_malloc_5(size_t);
uptr __asan_stack_malloc_6(size_t);
uptr __asan_stack_malloc_7(size_t);

void __asan_unpoison_stack_memory(uptr addr, size_t size);
void __asan_allocas_unpoison(void *, size_t);
void __asan_alloca_poison(void *, size_t);
void __asan_handle_no_return(void);

/* public API */
void heatmap_register(uptr base, size_t len, const char *name, uint16 namelen);
void heatmap_register_st(uptr base, size_t len, const char *name, uint16 namelen);
void heatmap_unregister(uptr base);
void heatmap_mark_offset(uint16 off, uint16 sz, const char *name, uint16 namelen,
		const char *mark, uint16 marklen);
int heatmap_dump(struct bcmstrbuf *b, char *name, uint16 namelen, heatmap_type t);
void heatmap_dump_info(struct bcmstrbuf *b);
void heatmap_set(bool enable);
void heatmap_clr(char *name, uint16 namelen);
#else /* BCM_HEATMAP */
static inline void heatmap_register(uptr base, size_t len, const char *name, uint16 namelen) {}
static inline void heatmap_register_st(uptr base, size_t len, const char *name, uint16 namelen) {}
static inline void heatmap_unregister(uptr base) {}
static inline void heatmap_mark_offset(uint16 off, uint16 sz, const char *name, uint16 namelen,
		const char *mark, uint16 marklen) {}
static inline int heatmap_dump(struct bcmstrbuf *b, char *name, uint16 namelen, heatmap_type t)
{ return 0; }
static inline void heatmap_dump_info(struct bcmstrbuf *b) {}
static inline void heatmap_set(bool enable) {}
static inline void heatmap_clr(char *name, uint16 namelen) {}
#endif /* __bcm_heatmap_h__ */
#endif /* BCM_HEATMAP */
