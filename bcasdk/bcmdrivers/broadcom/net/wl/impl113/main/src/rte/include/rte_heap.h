/*
 * HND heap management.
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
 * $Id: rte_heap.h 877374 2026-08-13 08:25:12Z $
 */

#ifndef	_RTE_HEAP_H
#define	_RTE_HEAP_H

#include <typedefs.h>
#include <rte_ioctl.h>

/* malloc, free - always include call_site parameter */
extern void *_hnd_malloc_align_boundary(uint size, uint16 alignbits,
	uint boundarybits, bool persist, void *call_site);

#define hnd_malloc_align_boundary(size, alignbits, boundarybits, call_site) \
	_hnd_malloc_align_boundary(size, alignbits, boundarybits, FALSE, call_site)
#define hnd_malloc_align(size, alignbits, call_site) \
	_hnd_malloc_align_boundary(size, alignbits, 0, FALSE, call_site)
#define hnd_malloc(size) \
	_hnd_malloc_align_boundary(size, 0, 0, FALSE, CALL_SITE)
#define hnd_malloc_persist_align(size, alignbits, call_site) \
	_hnd_malloc_align_boundary(size, alignbits, 0, TRUE, call_site)
#define hnd_malloc_persist_attach_align(size, alignbits, call_site) \
	_hnd_malloc_align_boundary(size, alignbits, 0, TRUE, call_site)

extern int hnd_free_persist(void *ptr);
extern void *hnd_realloc(void *ptr, uint size);
extern int hnd_free(void *ptr);
extern int hnd_free_callsite(void *ptr, void *callsite);
extern uint hnd_memavail(void);

extern uint hnd_arena_add(uint32 base, uint size);

#ifndef BCM_BOOTLOADER
#if defined(RTE_CONS)
extern int hnd_get_heapuse(memuse_info_t *hu);
#endif /* RTE_CONS */
#endif /* BCM_BOOTLOADER */

#ifdef MEM_ALLOC_STATS
void hnd_update_mem_alloc_stats(memuse_info_t *mu);
#endif

#ifdef DBG_HEAP_SEC_TEST
/* Check that every free block is zeroed; only checks the sysmem heap buffer. */
extern void check_free_block_is_zero(void);
/* Periodically check the heap metadata. */
extern void hnd_heap_healthcheck(uint32 ms);
extern bool heap_healthcheck_enabled;
#else
#define hnd_heap_healthcheck(ms)
#endif /* DBG_HEAP_SEC_TEST */

#ifdef HEAPMT_OFFLOAD
extern int heapmt_offload_init(void);
extern int heapmt_offload_setup(void);
extern uint32 heapmt_get_hme_bytes(void);
#endif /* HEAPMT_OFFLOAD */

#if defined(BCM_UAF)
extern bool shadow_access_ok(uintptr p, uint32 sz);
#endif /* BCM_UAF */
#endif	/* _RTE_HEAP_H */
