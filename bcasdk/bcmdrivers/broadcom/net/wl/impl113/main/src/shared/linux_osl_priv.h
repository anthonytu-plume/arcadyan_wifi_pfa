/*
 * Private header file for Linux OS Independent Layer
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
 * $Id: linux_osl_priv.h 877665 2026-08-19 16:02:38Z $
 */

#ifndef _LINUX_OSL_PRIV_H_
#define _LINUX_OSL_PRIV_H_

#define OS_HANDLE_MAGIC		0x1234abcd	/* Magic # to recognize osh */
#define BCM_MEM_FILENAME_LEN	24		/* Mem. filename length */
#define BCM_MEM_FUNCTION_LEN	48		/* Mem. function name length */

/* TODO: linux aligns to size. While this still breaks that contract when the mem_t metadata is
 * appended to the actual structure, it is at least compatible with both 64 and 32-bit pointer
 * alignment requirements.
 */
#ifndef DONGLEBUILD
#define ATTR_MEM_T_MIN_ALIGNMENT __attribute__((aligned(8)))
#else
#define ATTR_MEM_T_MIN_ALIGNMENT
#endif

typedef struct bcm_mem_link {
	struct bcm_mem_link *prev;
	struct bcm_mem_link *next;
	uint	size;
#ifdef BCMDBG_MEM
	int	line;
	void	*osh;
	char	file[BCM_MEM_FILENAME_LEN];
	char	func[BCM_MEM_FUNCTION_LEN];
#endif
} ATTR_MEM_T_MIN_ALIGNMENT bcm_mem_link_t;

struct osl_cmn_info {
	atomic_t malloced;
	atomic_t pktalloced;    /* Number of allocated packet buffers */
	atomic_t persistently;	/* Number of allocated packet buffers persistently */
	spinlock_t dbgmem_lock;
#ifdef CONFIG_BCM_TINY_KCORE
	unsigned long dbgmem_flags;
	bcm_mem_link_t *pending_freelist;
	bool use_pending_freelist;
	ulong pending_free_count;
#endif
	bcm_mem_link_t *dbgmem_list;
	bcm_mem_link_t *dbgvmem_list;
#ifdef BCMDBG_DMAMEM
	bcm_mem_link_t *dbgdma_consistent_mem_list;	/**< tracks osl_dma_alloc_consistent() */
	bcm_mem_link_t *dbgdma_contiguous_mem_list;	/**< tracks osl_dma_alloc_contiguous() */
#endif /* BCMDBG_DMAMEM */
	uint dma_alloc_consistent_bytes;
	uint dma_alloc_contiguous_bytes;
	spinlock_t pktalloc_lock;
};
typedef struct osl_cmn_info osl_cmn_t;

#if defined(BCM_NBUFF)
#include <dhd_nic_common.h>
#endif

#if defined(BCM_DMA_MALLOC)
typedef struct dma_mem_s dma_mem_t;
struct dma_mem_s {
	dll_t node;
	uint32 size;
	uint32 arena;
	void *buf;
	dma_addr_t buf_pa;
};

#define DMA_MEMT_BANK_NUM	8
#define DMA_MEMT_PER_BANK	1024

typedef struct dma_arena_s dma_arena_t;
struct dma_arena_s {
	uint size;
	void *base;
	dma_addr_t base_pa;
};

#define	DMA_MEM_ARENA_NUM	32
#define	DMA_ARENA_BLOCK_SIZE	(2*1024*1024)

/* Minimum alignment is 64B on cacheline boundaries */
#define DMA_MIN_ALIGN_BITS	6
#define DMA_MAX_ALIGN_BITS	20
#define DMA_MIN_ALIGN		(1 << DMA_MIN_ALIGN_BITS)

#ifndef ALIGN_DOWN
#define	ALIGN_DOWN(ad, al)	((ad) & ~((al) - 1))
#endif

void dma_memt_bank_init(osl_t *osh);
void dma_memt_bank_deinit(osl_t *osh);
void dma_memt_bank_add(osl_t *osh);
dma_mem_t *dma_memt_alloc(osl_t *osh);
void dma_arena_init(osl_t *osh);
void dma_arena_deinit(osl_t *osh);
int dma_arena_add(osl_t *osh);

#endif /* BCM_DMA_MALLOC */

struct osl_info {
#ifdef BCM_NBUFF
	osl_pubinfo_nbuff_t pub;
#else
	osl_pubinfo_t pub;
#endif
	uint32  flags;		/* If specific cases to be handled in the OSL */
	uint magic;
	void *pdev;
	uint failed;
	enum bustype_e bustype;
	osl_cmn_t *cmn; /* Common OSL related data shred between two OSH's */

	uint unit;
	void *bus_handle;
#if defined(DSLCPE_DELAY)
	shared_osl_t *oshsh;		/* osh shared */
#endif
#ifdef BCMDBG_CTRACE
	spinlock_t ctrace_lock;
	struct list_head ctrace_list;
	int ctrace_num;
#endif /* BCMDBG_CTRACE */

	void *bar_info;
	void *timers_context;

#if defined(BCM_DMA_MALLOC)
	dma_mem_t *dma_memt_bank[DMA_MEMT_BANK_NUM];
	int dma_memt_bank_count;

	dll_t dma_memt_pool;
	dll_t dma_memfree;
	dll_t dma_meminuse;

	dma_arena_t dma_arena[DMA_MEM_ARENA_NUM];
	int dma_arena_count;
#endif /* BCM_DMA_ALLOC */
	uint slice;		/* Interface slice number */
#if defined(BCM_WKB_LITE)
	void *wkblite_pool;
#endif /* BCM_WKB_LITE */
};

#define OSH_PUB(osh)  (*(osl_pubinfo_t *)(osh))

#endif /* _LINUX_OSL_PRIV_H_ */
