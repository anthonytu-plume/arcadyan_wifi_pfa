/** \file bcm_uaf.c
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
#include <bcm_san.h>
#include <bcmutils.h>
#include <bcmdefs.h>
#include <rte_heap.h>
#include <bcmstdlib_s.h>

#define noasan ATTRIBUTE_NO_SANITIZE_ADDRESS

/* Log buffer configuration */
#define UAF_LOG_BUFFER_SIZE 32

/* Static log buffer */
static uaf_log_entry_t uaf_log_buffer[UAF_LOG_BUFFER_SIZE];
static uint32 uaf_log_index = 0;
static uint32 uaf_log_count = 0;

/* Function to get the last caught UAF error */
uaf_log_entry_t *
uaf_get_last_error(void)
{
	if (uaf_log_count == 0) {
		return NULL;
	}

	/* Get the most recent entry */
	uint32 last_index = (uaf_log_index + UAF_LOG_BUFFER_SIZE - 1) % UAF_LOG_BUFFER_SIZE;
	return &uaf_log_buffer[last_index];
}

/* Function to get error count */
uint32
uaf_get_error_count(void)
{
	return uaf_log_count;
}

/* Function to get log buffer (for debugging) */
uaf_log_entry_t *
uaf_get_log_buffer(uint32 *count)
{
	if (count) {
		*count = uaf_log_count;
	}
	return uaf_log_buffer;
}

/*
 * Developers can define to avoid crashing and instead get a report from the
 * sanitizer. If BCM_SANITIZER_REPORT_ONLY is defined, we will just log the error and continue.
 * Otherwise, we will assert when UBSAN is detected. Use HND_DIE so it can work
 * with both release and internal builds.
 */
/* TODO: unify with bcm_ubsan.c */
#if defined(BCM_SANITIZER_REPORT_ONLY)
#define MAYBE_DIE()
#else
#define MAYBE_DIE() HND_DIE()
#endif

/* Helper function to find an existing log entry */
static inline uaf_log_entry_t * noasan
uaf_find_existing_entry(uptr address, size_t size, uaf_op_type_t op_type, void *caller)
{
	uaf_log_entry_t *entry;
	uint32 i;

	for (i = 0; i < uaf_log_count; i++) {
		entry = &uaf_log_buffer[i];
		if (entry->address == address && entry->size == size &&
		    entry->op_type == op_type && entry->caller == caller) {
			return entry;
		}
	}
	return NULL;
}

/* Helper function to log UAF errors to the buffer */
static inline void noasan
uaf_log_error(uptr address, size_t size, uaf_op_type_t op_type, void *caller)
{
	uaf_log_entry_t *entry;

	/* Check if we already have an entry for this address/size/op_type/caller */
	entry = uaf_find_existing_entry(address, size, op_type, caller);
	if (entry) {
		/* Found existing entry, increment count */
		entry->count++;
		/* Don't print for repeated entries */
		return;
	}

	/* No existing entry found, create a new one */
	/* Get the next log entry (circular buffer) */
	entry = &uaf_log_buffer[uaf_log_index];
	uaf_log_index = (uaf_log_index + 1) % UAF_LOG_BUFFER_SIZE;
	if (uaf_log_count < UAF_LOG_BUFFER_SIZE) {
		uaf_log_count++;
	}

	/* Clear the entry */
	bzero(entry, sizeof(uaf_log_entry_t));

	/* Store error details */
	entry->address = address;
	entry->size = size;
	entry->op_type = op_type;
	entry->caller = caller;
	entry->count = 1;

	/* Print debug output for new entries only */
	printf("UAF detected at 0x%lx, size: %lu, op: %s, from %p\n",
	       address, size, (op_type == uaf_op_load) ? "load" : "store", caller);
}

/*
 * Standard ASAN API, in the __asan namespace
 */
#define __ASAN_FUNC(type, sz)                                 \
	void noasan __asan_report_##type##sz(uptr p)              \
	{                                                         \
		uaf_report(p, sz, uaf_op_##type,                      \
		           __builtin_return_address(0));              \
	}                                                         \
	void noasan __asan_##type##sz(uptr p)                     \
	{                                                         \
		uaf_report(p, sz, uaf_op_##type,                      \
		           __builtin_return_address(0));              \
	}

static inline void noasan
uaf_report(uptr p, size_t sz, uaf_op_type_t op_type, void *caller)
{
	if (!shadow_access_ok(p, sz)) {
		uaf_log_error(p, sz, op_type, caller);
		MAYBE_DIE();
	}
}

__ASAN_FUNC(load, 1);
__ASAN_FUNC(load, 2);
__ASAN_FUNC(load, 4);
__ASAN_FUNC(load, 8);
__ASAN_FUNC(load, 16);
__ASAN_FUNC(store, 1);
__ASAN_FUNC(store, 2);
__ASAN_FUNC(store, 4);
__ASAN_FUNC(store, 8);
__ASAN_FUNC(store, 16);

void noasan __asan_report_load_n(uptr p, size_t sz)
{
	uaf_report(p, sz, uaf_op_load, __builtin_return_address(0));
}

void noasan __asan_report_store_n(uptr p, size_t sz)
{
	uaf_report(p, sz, uaf_op_store, __builtin_return_address(0));
}

void noasan __asan_loadN(uptr p, size_t sz)
{
	uaf_report(p, sz, uaf_op_load, __builtin_return_address(0));
}

void noasan __asan_storeN(uptr p, size_t sz)
{
	uaf_report(p, sz, uaf_op_store, __builtin_return_address(0));
}

void noasan __aeabi_unwind_cpp_pr0() {}
void noasan __aeabi_unwind_cpp_pr1() {}
void noasan __asan_init() {}
void noasan __asan_version_mismatch_check_v8() {}
