/** \file bcm_san.h
 *
 * Some sanitizers for the dongle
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

#ifndef __bcm_san_h__
#define __bcm_san_h__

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

#if defined(BCM_UAF)
/* UAF operation types */
typedef enum {
	uaf_op_load = 0,
	uaf_op_store = 1
} uaf_op_type_t;

/* UAF log entry structure */
typedef struct uaf_log_entry {
	uptr address;              /* Address of the access */
	size_t size;               /* Size of the access */
	uaf_op_type_t op_type;     /* Load or store */
	void *caller;              /* Caller address (builtin_return_address) */
	char function[64];         /* Function name for readability */
	uint32 count;              /* Number of times this error occurred */
} uaf_log_entry_t;

void __aeabi_unwind_cpp_pr0(void);
void __aeabi_unwind_cpp_pr1(void);
void __asan_version_mismatch_check_v8(void);
void __asan_init(void);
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

/* UAF log buffer access functions */
uaf_log_entry_t *uaf_get_last_error(void);
uint32 uaf_get_error_count(void);
uaf_log_entry_t *uaf_get_log_buffer(uint32 *count);

#endif /* BCM_UAF */

#endif /* __bcm_san_h__ */
